#include "viewer/ViewerUtils.h"
#include "geometry/GeometryUtils.h"

#include <igl/opengl/glfw/Viewer.h>
#include <algorithm>

namespace topopt
{
void drawAxis(
    igl::opengl::glfw::Viewer &activeViewer,
    const Eigen::Vector3d &extent)
{
    if (!extent.allFinite() || extent.maxCoeff() <= kEpsilon)
    {
        return;
    }

    Eigen::Vector3d axisOrigin(
        -0.5 * extent.x(), -0.5 * extent.y(), -0.5 * extent.z());
    axisOrigin *= 1.1;
    const double axisLength = std::max(extent.maxCoeff() / 5.0, kEpsilon);
    const Eigen::Vector3d axisX(
        axisOrigin.x() + axisLength, axisOrigin.y(), axisOrigin.z());
    const Eigen::Vector3d axisY(
        axisOrigin.x(), axisOrigin.y() + axisLength, axisOrigin.z());
    const Eigen::Vector3d axisZ(
        axisOrigin.x(), axisOrigin.y(), axisOrigin.z() + axisLength);

    activeViewer.data().add_edges(
        axisOrigin.transpose(), axisX.transpose(), Eigen::RowVector3d(1, 0, 0));
    activeViewer.data().add_edges(
        axisOrigin.transpose(), axisY.transpose(), Eigen::RowVector3d(0, 1, 0));
    activeViewer.data().add_edges(
        axisOrigin.transpose(), axisZ.transpose(), Eigen::RowVector3d(0, 0, 1));
    activeViewer.data().add_label(axisX, "x");
    activeViewer.data().add_label(axisY, "y");
    activeViewer.data().add_label(axisZ, "z");
    activeViewer.data().show_custom_labels = true;
}
}
