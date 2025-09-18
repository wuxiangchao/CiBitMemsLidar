// DataProcessor.cpp

#include <core/DataProcessor.h>
#include <utils/AngleFinder.h>

// Qt and C++ STL
#include <QDebug>
#include <QVector3D>
#include <QColor>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <sstream>

// PCL
#include <pcl/filters/voxel_grid.h>
#include <pcl/kdtree/kdtree_flann.h>
#include <pcl/segmentation/extract_clusters.h>
#include <pcl/surface/mls.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

DataProcessor::DataProcessor(QObject *parent) : QObject(parent) {
    m_rawCloud = pcl::make_shared<PointCloudT>();
    m_processedCloud = pcl::make_shared<PointCloudT>();
}

DataProcessor::~DataProcessor() = default;

// 初始化函数：现在会同时准备 AngleFinder 和用于插值的向量
void DataProcessor::initialize(const QString& calibrationFilePath) {
    bool angleFinderReady = false;
    bool interpolationReady = false;

    // 初始化 AngleFinder (用于快速精确查找)
    try {
        m_angleFinder = std::make_unique<AngleFinder>(calibrationFilePath.toStdString());
        angleFinderReady = true;
    } catch (const std::exception& e) {
        m_angleFinder.reset();
        qWarning() << "AngleFinder 初始化失败: " << e.what();
    }

    // 初始化用于线性插值的向量 (作为备用)
    if(std::ifstream file(calibrationFilePath.toStdString()); file.is_open()) {
        m_slowVoltageLUT.clear(); m_slowAngleLUT.clear();
        m_fastVoltageLUT.clear(); m_fastAngleLUT.clear();
        std::string line;
        std::getline(file, line); // Skip header
        while (std::getline(file, line)) {
            std::stringstream ss(line);
            std::string cell;
            std::vector<float> rowValues;
            //
            while (std::getline(ss, cell, ',')) {
                try { rowValues.push_back(std::stof(cell)); } catch (const std::exception&) {}
            }
            // 假设解析到 rowValues
            if (rowValues.size() >= 4) {
                 m_slowVoltageLUT.push_back(rowValues[0]); m_slowAngleLUT.push_back(rowValues[1]);
                 m_fastVoltageLUT.push_back(rowValues[2]); m_fastAngleLUT.push_back(rowValues[3]);
            }
        }
        if (!m_slowVoltageLUT.empty()) {
            interpolationReady = true;
        }
    }

    if (angleFinderReady) {
        emit initializationFinished(true, "标定文件加载成功，混合查找器已就绪。");
    } else {
        emit initializationFinished(false, QString("加载标定文件失败，无法初始化查找器。"));
    }
}

// 实现混合查找逻辑
void DataProcessor::processDatagram(const QByteArray& datagram) {
    if (!m_angleFinder) return;

    const int bytesPerPoint = 5;
    if (datagram.size() % bytesPerPoint != 0) return;

    auto cloud = pcl::make_shared<PointCloudT>();
    cloud->reserve(datagram.size() / bytesPerPoint);
    const unsigned char* data = reinterpret_cast<const unsigned char*>(datagram.constData());

    for (int i = 0; i < datagram.size(); i += bytesPerPoint) {
        uint16_t slow_v_raw = (data[i + 0] << 8) | data[i + 1];
        uint16_t fast_v_raw = (data[i + 2] << 8) | data[i + 3];
        uint8_t tof_raw = data[i + 4];

        float v_u3 = (static_cast<float>(slow_v_raw) / 65535.0f) * 10.0f;
        float v_u4 = (static_cast<float>(fast_v_raw) / 65535.0f) * 10.0f;

        float slow_angle, fast_angle;

        // 尝试使用快速的 AngleFinder 进行精确查找
        auto result = m_angleFinder->findAngles(v_u3, v_u4);

        if (result.has_value()) {
            // 快速路径：精确找到，直接使用结果
            slow_angle = result->horizontal_angle;
            fast_angle = result->vertical_angle;
        } else {
            // 备用路径：未找到精确值，回退到线性插值
            slow_angle = linear_interpolate(m_slowVoltageLUT, m_slowAngleLUT, v_u3);
            fast_angle = linear_interpolate(m_fastVoltageLUT, m_fastAngleLUT, v_u4);
        }

        // 后续的点云重建逻辑对于两种路径是通用的
        const float DISTANCE_PER_TOF_UNIT = 0.375f;
        float distance = static_cast<float>(tof_raw) * DISTANCE_PER_TOF_UNIT;

        if (distance < 0.1f || distance > 100.0f) continue;

        float azimuth_rad = slow_angle * M_PI / 180.0f;
        float elevation_rad = fast_angle * M_PI / 180.0f;

        PointT p;
        p.x = distance * std::cos(elevation_rad) * std::sin(azimuth_rad);
        p.y = distance * std::sin(elevation_rad);
        p.z = distance * std::cos(elevation_rad) * std::cos(azimuth_rad);
        cloud->points.push_back(p);
    }

    cloud->width = cloud->points.size();
    cloud->height = 1;
    cloud->is_dense = true;

    auto cloud_filtered = pcl::make_shared<PointCloudT>();
    pcl::VoxelGrid<PointT> sor;
    sor.setInputCloud(cloud);
    sor.setLeafSize(0.05f, 0.05f, 0.05f);
    sor.filter(*cloud_filtered);

    m_rawCloud = cloud_filtered;
    resetToRawCloud();
}

float DataProcessor::linear_interpolate(const std::vector<float>& x_lut, const std::vector<float>& y_lut, float x_new) {
    if (x_lut.empty()) return 0.0f;

    // std::lower_bound 进行二分查找，找到第一个不小于 x_new 的元素
    auto it = std::lower_bound(x_lut.begin(), x_lut.end(), x_new);

    // 处理边界情况
    if (it == x_lut.begin()) return y_lut.front();
    if (it == x_lut.end()) return y_lut.back();

    // 获取插值所需的两个点
    int idx2 = std::distance(x_lut.begin(), it);
    int idx1 = idx2 - 1;

    float x1 = x_lut[idx1], y1 = y_lut[idx1];
    float x2 = x_lut[idx2], y2 = y_lut[idx2];

    // 防止除以零
    if (x2 == x1) return y1;

    // 执行线性插值
    return y1 + (y2 - y1) * (x_new - x1) / (x2 - x1);
}

void DataProcessor::resetToRawCloud() {
    if (!m_rawCloud || m_rawCloud->empty()) {
        emit detectionResultTextReady("无点云数据，无法恢复");
        return;
    }
    m_processedCloud = m_rawCloud;
    emit detectionResultTextReady("无检测结果");
    QVariant points_var, colors_var;
    convertPclToQVariant(m_processedCloud, points_var, colors_var);
    emit pointCloudReady(points_var, colors_var);
}

void DataProcessor::performClustering(double tolerance, int min_size) {
    if (!m_rawCloud || m_rawCloud->empty()) {
        emit detectionResultTextReady("无点云数据，无法检测");
        return;
    }
    pcl::search::KdTree<PointT>::Ptr tree(new pcl::search::KdTree<PointT>);
    tree->setInputCloud(m_rawCloud);
    std::vector<pcl::PointIndices> cluster_indices;
    pcl::EuclideanClusterExtraction<PointT> ec;
    ec.setClusterTolerance(tolerance);
    ec.setMinClusterSize(min_size);
    ec.setMaxClusterSize(25000);
    ec.setSearchMethod(tree);
    ec.setInputCloud(m_rawCloud);
    ec.extract(cluster_indices);
    emit detectionResultTextReady(QString("检测到 %1 个目标").arg(cluster_indices.size()));
    QVariant points_var, colors_var;
    convertPclToQVariant(cluster_indices, m_rawCloud, points_var, colors_var);
    emit pointCloudReady(points_var, colors_var);
}

void DataProcessor::performUpsampling(double search_radius) {
    if (!m_rawCloud || m_rawCloud->empty()) {
        emit detectionResultTextReady("无点云数据，无法稠密化");
        return;
    }
    m_processedCloud = pcl::make_shared<PointCloudT>();
    pcl::MovingLeastSquares<PointT, PointT> mls;
    pcl::search::KdTree<PointT>::Ptr tree(new pcl::search::KdTree<PointT>);
    mls.setInputCloud(m_rawCloud);
    mls.setPolynomialOrder(2);
    mls.setSearchMethod(tree);
    mls.setSearchRadius(search_radius);
    mls.process(*m_processedCloud);
    emit detectionResultTextReady(QString("MLS 稠密化完成，共 %1 个点").arg(m_processedCloud->size()));
    QVariant points_var, colors_var;
    convertPclToQVariant(m_processedCloud, points_var, colors_var);
    emit pointCloudReady(points_var, colors_var);
}

void DataProcessor::convertPclToQVariant(const PointCloudT::Ptr& cloud, QVariant& points_var, QVariant& colors_var) {
    if (!cloud) return;
    QVector<QVector3D> points;
    QVector<QColor> colors;
    points.reserve(cloud->size());
    colors.reserve(cloud->size());
    const QColor default_color(Qt::green);
    for (const auto& p : cloud->points) {
        points.append(QVector3D(p.x, p.y, p.z));
        colors.append(default_color);
    }
    points_var = QVariant::fromValue(points);
    colors_var = QVariant::fromValue(colors);
}

void DataProcessor::convertPclToQVariant(const std::vector<pcl::PointIndices>& clusters, const PointCloudT::Ptr& original_cloud, QVariant& points_var, QVariant& colors_var) {
    QVector<QVector3D> points;
    QVector<QColor> colors;
    QVector<QColor> cluster_colors = {
        Qt::red, Qt::yellow, Qt::blue, Qt::cyan, Qt::magenta, QColor("orange")
    };
    int color_index = 0;
    for (const auto& indices : clusters) {
        const QColor& current_color = cluster_colors[color_index % cluster_colors.size()];
        for (int index : indices.indices) {
            const auto& p = original_cloud->points[index];
            points.append(QVector3D(p.x, p.y, p.z));
            colors.append(current_color);
        }
        color_index++;
    }
    points_var = QVariant::fromValue(points);
    colors_var = QVariant::fromValue(colors);
}