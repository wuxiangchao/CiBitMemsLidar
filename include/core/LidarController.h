// LidarController.h

#ifndef CIBITMEMSLIDAR_LIDARCONTROLLER_H
#define CIBITMEMSLIDAR_LIDARCONTROLLER_H

#include <QObject>
#include <QPointer>
#include <vtkNew.h>

// 前向声明所有用到的类，以减少头文件依赖
class QThread;
class QUdpSocket;
class QTimer;
class DataProcessor;
class QQuickVTKRenderItem;
class vtkRenderer;
class vtkActor;
class vtkPolyData;
class vtkPoints;
class vtkUnsignedCharArray;
class vtkVertexGlyphFilter;
class vtkPolyDataMapper;
class vtkOrientationMarkerWidget;

class LidarController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString deviceStatus READ deviceStatus NOTIFY deviceStatusChanged)
    Q_PROPERTY(QString detectionResult READ detectionResult NOTIFY newDetectionResult)

public:
    explicit LidarController(QObject *parent = nullptr);
    ~LidarController() override;

    // 由 main 函数调用，用于初始化VTK管线并将其与QML窗口关联
    void initializeVtk(QQuickVTKRenderItem* vtkWindow);

    QString deviceStatus() const;
    QString detectionResult() const;

public slots:
    // QML 调用的接口
    Q_INVOKABLE void connectDevice(const QString& ip, int port);
    Q_INVOKABLE void disconnectDevice();
    Q_INVOKABLE void applyClustering(double tolerance, int min_size);
    Q_INVOKABLE void applyUpsampling(double radius);
    Q_INVOKABLE void resetCloud();

    // ====================== THE FIX IS HERE ======================
    // Add the missing signals section back into the header file.
signals:
    // For UI updates
    void deviceStatusChanged(const QString& status);
    void newDetectionResult(const QString& result);

    // For internal thread communication
    void datagramReceived(const QByteArray& datagram);
    void requestClustering(double tolerance, int min_size);
    void requestUpsampling(double radius);
    void requestResetCloud();
    // =============================================================

private slots:
    // 内部通信槽函数
    void onReadyRead();
    void onBufferFlushTimeout();
    void onInitializationFinished(bool success, const QString& message);
    void onDetectionResultTextReady(const QString& resultText);
    void onPointCloudReady(const QVariant& points, const QVariant& colors) const;

private:
    void processBuffer();

    // 状态和网络相关成员
    QString m_deviceStatus = "未连接";
    QString m_detectionResult = "无检测结果";
    QUdpSocket* m_udpSocket = nullptr;
    QByteArray m_udpBuffer;
    QTimer* m_bufferFlushTimer;
    static const int BUFFER_FLUSH_THRESHOLD = 50000;
    static const int BUFFER_FLUSH_INTERVAL_MS = 100;

    // 后台处理线程相关成员（使用裸指针进行手动生命周期管理）
    QThread* m_processingThread;
    DataProcessor* m_processor;

    // VTK 渲染管线核心对象
    vtkNew<vtkRenderer> m_renderer;
    vtkNew<vtkActor> m_actor;
    vtkNew<vtkPolyDataMapper> m_mapper;
    vtkNew<vtkPolyData> m_polyData;
    vtkNew<vtkPoints> m_points;
    vtkNew<vtkUnsignedCharArray> m_colors;
    vtkNew<vtkVertexGlyphFilter> m_vertexFilter;
    vtkNew<vtkOrientationMarkerWidget> m_orientationWidget;

};

#endif //CIBITMEMSLIDAR_LIDARCONTROLLER_H