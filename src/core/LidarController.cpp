// LidarController.cpp

#include <core/LidarController.h>
#include <core/DataProcessor.h>

// 包含所有需要的VTK和Qt头文件
#include <QQuickVTKRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkActor.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyData.h>
#include <vtkPoints.h>
#include <vtkUnsignedCharArray.h>
#include <vtkVertexGlyphFilter.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkRenderWindow.h>
#include <QQuickVTKRenderItem.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkAxesActor.h>
#include <vtkPointData.h>
#include <vtkProperty.h>

#include <QDebug>
#include <QMetaObject>
#include <QNetworkDatagram>
#include <QThread>
#include <QTimer>
#include <QUdpSocket>
#include <QVector3D>
#include <QColor>

LidarController::LidarController(QObject *parent)
    : QObject(parent),
      m_udpSocket(nullptr),
      m_bufferFlushTimer(new QTimer(this)),
      m_processingThread(new QThread()),
      m_processor(new DataProcessor())
{
    m_processor->moveToThread(m_processingThread);

    connect(this, &LidarController::datagramReceived, m_processor, &DataProcessor::processDatagram);
    connect(m_processor, &DataProcessor::pointCloudReady, this, &LidarController::onPointCloudReady);
    connect(m_processor, &DataProcessor::initializationFinished, this, &LidarController::onInitializationFinished);
    connect(this, &LidarController::requestClustering, m_processor, &DataProcessor::performClustering);
    connect(this, &LidarController::requestUpsampling, m_processor, &DataProcessor::performUpsampling);
    connect(this, &LidarController::requestResetCloud, m_processor, &DataProcessor::resetToRawCloud);
    connect(m_processor, &DataProcessor::detectionResultTextReady, this, &LidarController::onDetectionResultTextReady);

    m_bufferFlushTimer->setInterval(BUFFER_FLUSH_INTERVAL_MS);
    connect(m_bufferFlushTimer, &QTimer::timeout, this, &LidarController::onBufferFlushTimeout);

    m_processingThread->start();

    // 异步调用初始化函数，传递资源文件路径
    // 注意：确保 "resources" 文件夹被正确复制到可执行文件目录
    QMetaObject::invokeMethod(m_processor, "initialize", Qt::QueuedConnection, Q_ARG(QString, "resources/Mems_Voltage_Table.csv"));
}

LidarController::~LidarController()
{
    // 手动、安全地停止线程并清理资源
    if (m_processingThread && m_processingThread->isRunning()) {
        m_processingThread->quit();
        m_processingThread->wait(3000); // 等待最多3秒
    }

    delete m_processingThread;
    delete m_processor;
}

void LidarController::initializeVtk(QQuickVTKRenderItem* vtkItem)
{
    if (!vtkItem) {
        qWarning() << "LidarController::initializeVtk: vtkItem is null!";
        return;
    }

    // --- Data Pipeline Setup ---
    m_polyData->SetPoints(m_points);
    m_polyData->GetPointData()->SetScalars(m_colors);
    m_vertexFilter->SetInputData(m_polyData);
    m_mapper->SetInputConnection(m_vertexFilter->GetOutputPort());
    m_mapper->SetScalarModeToUsePointData();
    m_mapper->SetColorModeToMapScalars();

    // --- Actor Setup ---
    m_actor->SetMapper(m_mapper);
    m_actor->GetProperty()->SetPointSize(2);

    // --- Renderer Setup ---
    m_renderer->AddActor(m_actor);
    m_renderer->SetBackground(0.1, 0.15, 0.2);

    // --- Window and Interactor Setup ---
    vtkRenderer* ren = vtkItem->renderer();
    ren->AddActor(m_actor);
    ren->SetBackground(0.1, 0.15, 0.2);

    vtkRenderWindow* rwin = ren->GetRenderWindow();
    vtkRenderWindowInteractor* iactor = rwin->GetInteractor();
    if (!iactor) { return; }

    vtkNew<vtkInteractorStyleTrackballCamera> style;
    iactor->SetInteractorStyle(style);

    m_orientationWidget->SetOrientationMarker(vtkNew<vtkAxesActor>());
    m_orientationWidget->SetInteractor(iactor);
    m_orientationWidget->SetEnabled(1);
    m_orientationWidget->InteractiveOff();

    iactor->Initialize();
    m_renderer->ResetCamera();
}

void LidarController::onPointCloudReady(const QVariant& pointsData, const QVariant& colorsData) const
{
    const auto points = qvariant_cast<QVector<QVector3D>>(pointsData);
    const auto colors = qvariant_cast<QVector<QColor>>(colorsData);

    if (points.isEmpty() || points.size() != colors.size()) {
        m_points->Reset();
        m_colors->Reset();
    } else {
        m_points->SetNumberOfPoints(points.size());
        m_colors->SetNumberOfComponents(3);
        m_colors->SetNumberOfTuples(points.size());
        for (int i = 0; i < points.size(); ++i) {
            const auto& p = points[i];
            const auto& c = colors[i];
            unsigned char color[3] = { static_cast<unsigned char>(c.red()),
                                       static_cast<unsigned char>(c.green()),
                                       static_cast<unsigned char>(c.blue()) };
            m_points->SetPoint(i, p.x(), p.y(), p.z());
            m_colors->SetTypedTuple(i, color);
        }
    }
    m_points->Modified();
    m_colors->Modified();

    if(m_renderer) {
        m_renderer->ResetCamera();
        m_renderer->GetRenderWindow()->Render(); // Be explicit
    }
}

QString LidarController::deviceStatus() const { return m_deviceStatus; }
QString LidarController::detectionResult() const { return m_detectionResult; }

void LidarController::connectDevice(const QString& ip, int port) {
    if (m_udpSocket) {
        m_udpSocket->close();
        delete m_udpSocket;
    }
    m_udpSocket = new QUdpSocket(this);
    connect(m_udpSocket, &QUdpSocket::readyRead, this, &LidarController::onReadyRead);
    if (m_udpSocket->bind(QHostAddress::AnyIPv4, port, QUdpSocket::ShareAddress)) {
        m_deviceStatus = "已连接";
        m_bufferFlushTimer->start();
    } else {
        m_deviceStatus = "绑定失败: " + m_udpSocket->errorString();
    }
    emit deviceStatusChanged(m_deviceStatus);
}

void LidarController::disconnectDevice() {
    if (m_udpSocket) {
        m_bufferFlushTimer->stop();
        m_udpBuffer.clear();
        m_udpSocket->close();
        delete m_udpSocket;
        m_udpSocket = nullptr;
        m_deviceStatus = "未连接";
        emit deviceStatusChanged(m_deviceStatus);
    }
}

void LidarController::applyClustering(double tolerance, int min_size) { emit requestClustering(tolerance, min_size); }
void LidarController::applyUpsampling(double radius) { emit requestUpsampling(radius); }
void LidarController::resetCloud() { emit requestResetCloud(); }

void LidarController::onReadyRead() {
    while (m_udpSocket && m_udpSocket->hasPendingDatagrams()) {
        m_udpBuffer.append(m_udpSocket->receiveDatagram().data());
    }
    if (m_udpBuffer.size() >= BUFFER_FLUSH_THRESHOLD) {
        processBuffer();
    }
}

void LidarController::onBufferFlushTimeout() { processBuffer(); }

void LidarController::processBuffer() {
    if (!m_udpBuffer.isEmpty()) {
        emit datagramReceived(m_udpBuffer);
        m_udpBuffer.clear();
    }
}

void LidarController::onInitializationFinished(bool success, const QString& message) {
    qDebug() << "DataProcessor Initialization:" << (success ? "Success" : "Failed") << "-" << message;
    if (!success) {
        m_deviceStatus = "初始化失败";
        emit deviceStatusChanged(m_deviceStatus);
    }
}

void LidarController::onDetectionResultTextReady(const QString& resultText) {
    if (m_detectionResult != resultText) {
        m_detectionResult = resultText;
        emit newDetectionResult(m_detectionResult);
    }
}