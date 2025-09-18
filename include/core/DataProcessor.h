// DataProcessor.h

#ifndef CIBITMEMSLIDAR_DATAPROCESSOR_H
#define CIBITMEMSLIDAR_DATAPROCESSOR_H

#include <QObject>
#include <QVariant>
#include <memory>
#include <vector> // 重新包含 vector

// 包含 PCL 的核心头文件
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>
#include <pcl/PointIndices.h>

// 前向声明 AngleFinder 类
class AngleFinder;

// 定义点云类型
using PointT = pcl::PointXYZ;
using PointCloudT = pcl::PointCloud<PointT>;

class DataProcessor : public QObject {
    Q_OBJECT

public:
    explicit DataProcessor(QObject *parent = nullptr);
    ~DataProcessor();

public slots:
    void initialize(const QString& calibrationFilePath);
    void processDatagram(const QByteArray& datagram);
    void resetToRawCloud();
    void performClustering(double tolerance, int min_size);
    void performUpsampling(double search_radius);

signals:
    void initializationFinished(bool success, const QString& message);
    void pointCloudReady(const QVariant& points, const QVariant& colors);
    void detectionResultTextReady(const QString& resultText);

private:
    // 内部辅助函数
    static void convertPclToQVariant(const PointCloudT::Ptr& cloud, QVariant& points_var, QVariant& colors_var);
    void convertPclToQVariant(const std::vector<pcl::PointIndices>& clusters, const PointCloudT::Ptr& original_cloud, QVariant& points_var, QVariant& colors_var);

    // RE-ADDED: 重新加入线性插值函数，作为备用方法
    static float linear_interpolate(const std::vector<float>& x_lut, const std::vector<float>& y_lut, float x_new);

    // 成员变量
    PointCloudT::Ptr m_rawCloud;
    PointCloudT::Ptr m_processedCloud;

    // AngleFinder 仍然是主要的高速查找工具
    std::unique_ptr<AngleFinder> m_angleFinder;

    // RE-ADDED: 为线性插值重新加入查找表向量
    std::vector<float> m_slowVoltageLUT;
    std::vector<float> m_slowAngleLUT;
    std::vector<float> m_fastVoltageLUT;
    std::vector<float> m_fastAngleLUT;
};

#endif //CIBITMEMSLIDAR_DATAPROCESSOR_H