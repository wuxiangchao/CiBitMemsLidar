//
// Created by WUXIANGCHAO on 9/16/2025.
//
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <core/LidarController.h>
#include <ui/VTKPointCloudItem.h>
// #include <utils/LogOutput.h>
#include <QQuickVTKRenderItem.h>

#include <QQmlContext>


int main(int argc, char *argv[])
{

    QCoreApplication::setAttribute(Qt::AA_UseDesktopOpenGL);
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);

    qputenv("QT_QUICK_CONTROLS_STYLE", "Fusion");
    qputenv("QT_LOGGING_RULES", "qt.qml.*=true;qt.plugin.*=true");
    // Set some environment variables that can sometimes help with Qt plugin loading issues
    qputenv("QT_DEBUG_PLUGINS", "1");
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;

    engine.addImportPath(QCoreApplication::applicationDirPath() + "/qml");
    engine.addImportPath(QCoreApplication::applicationDirPath());

    LidarController lidarController;
    engine.rootContext()->setContextProperty("controller", &lidarController);
    qmlRegisterType<QQuickVTKRenderWindow>("VTK", 1, 0, "VTKRenderItem");


    const QUrl url(QStringLiteral("qrc:/MemsLidar/qml/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [&](QObject *obj, const QUrl &objUrl) { // <-- 使用 & 捕获 lidarCont
                         if (!obj && url == objUrl) {
                             QCoreApplication::exit(-1);
                         }

                         // 找到QML中的vtkView对象
                         auto* rootObject = engine.rootObjects().first();
                         auto* vtkItem = rootObject->findChild<QQuickVTKRenderItem*>("vtkView");

                         if (vtkItem) {
                             // 将窗口指针传递给controller进行初始化
                             lidarController.initializeVtk(vtkItem);
                         }

                     }, Qt::QueuedConnection);

    engine.load(url);
    return app.exec();
}
