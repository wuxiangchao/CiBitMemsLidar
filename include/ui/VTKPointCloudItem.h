// VTKPointCloudItem.h

#ifndef CIBITMEMSLIDAR_UIPOINTCLOUDITEM_H
#define CIBITMEMSLIDAR_UIPOINTCLOUDITEM_H

#include <QQuickVTKRenderItem.h>
#include <vtkNew.h>

// Include the full definitions for all VTK classes used as members.
// This resolves the "undefined type" error.
#include <vtkActor.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyData.h>
#include <vtkPoints.h>
#include <vtkUnsignedCharArray.h>
#include <vtkVertexGlyphFilter.h>
#include <vtkOrientationMarkerWidget.h>

class VTKPointCloudItem : public QQuickVTKRenderItem {
    Q_OBJECT

public:
    explicit VTKPointCloudItem(QQuickItem* parent = nullptr);
    ~VTKPointCloudItem() override = default;

    void componentComplete() override;

public slots:
    void updatePointCloud(const QVariant& points, const QVariant& colors);
    Q_INVOKABLE void resetCamera();
    Q_INVOKABLE void setPointSize(int size);

private:
    void setupVTKPipeline();

    // We do not need our own window or renderer members.
    // We will get them from the base class.
    vtkNew<vtkActor> m_actor;
    vtkNew<vtkPolyDataMapper> m_mapper;
    vtkNew<vtkPolyData> m_polyData;
    vtkNew<vtkPoints> m_points;
    vtkNew<vtkUnsignedCharArray> m_colors;
    vtkNew<vtkVertexGlyphFilter> m_vertexFilter;
    vtkNew<vtkOrientationMarkerWidget> m_orientationWidget;
};

#endif //CIBITMEMSLIDAR_UIPOINTCLOUDITEM_H