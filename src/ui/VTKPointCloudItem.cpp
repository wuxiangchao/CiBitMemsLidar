// VTKPointCloudItem.cpp

#include "ui/VTKPointCloudItem.h"

// Include all necessary implementation headers
#include <vtkAxesActor.h>
#include <vtkPointData.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>

#include <QColor>
#include <QDebug>
#include <QVariant>
#include <QVector>
#include <QVector3D>

VTKPointCloudItem::VTKPointCloudItem(QQuickItem* parent) : QQuickVTKRenderItem(parent) {
    // Constructor is minimal. Setup is deferred to componentComplete.
}

void VTKPointCloudItem::componentComplete() {
    QQuickVTKRenderItem::componentComplete();
    setupVTKPipeline();
}

void VTKPointCloudItem::setupVTKPipeline() {
    setAcceptedMouseButtons(Qt::AllButtons);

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

    // --- Accessing the managed VTK objects from the base class ---
    // 1. Get the renderer. This is the simplest, most direct way.
    vtkRenderer* ren = renderer();
    if (!ren) {
        qWarning() << "renderer() returned null!";
        return;
    }
    ren->AddActor(m_actor);
    ren->SetBackground(0.1, 0.15, 0.2);

    // 2. Get the render window from the renderer
    vtkRenderWindow* rwin = ren->GetRenderWindow();
    if (!rwin) {
        qWarning() << "GetRenderWindow() returned null!";
        return;
    }

    // 3. Get the interactor from the render window
    vtkRenderWindowInteractor* iactor = rwin->GetInteractor();
    if (!iactor) {
        qWarning() << "GetInteractor() returned null!";
        return;
    }

    // --- Interactor and Widget Setup ---
    vtkNew<vtkInteractorStyleTrackballCamera> style;
    iactor->SetInteractorStyle(style);

    m_orientationWidget->SetOutlineColor(0.9300, 0.5700, 0.1300);
    m_orientationWidget->SetOrientationMarker(vtkNew<vtkAxesActor>());
    m_orientationWidget->SetInteractor(iactor);
    m_orientationWidget->SetViewport(0.8, 0.0, 1.0, 0.2);
    m_orientationWidget->SetEnabled(1);
    m_orientationWidget->InteractiveOff();

    // 4. Initialize after all configuration is complete
    // iactor->Initialize();
    ren->ResetCamera();
}

void VTKPointCloudItem::updatePointCloud(const QVariant& pointsData, const QVariant& colorsData) {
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
    renderer()->ResetCamera();
    update();
}

void VTKPointCloudItem::resetCamera() {
    renderer()->ResetCamera();
    update();
}

void VTKPointCloudItem::setPointSize(int size) {
    if (size > 0 && m_actor) {
        m_actor->GetProperty()->SetPointSize(size);
        update();
    }
}