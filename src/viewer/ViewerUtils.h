#pragma once

#include <Eigen/Core>

namespace igl::opengl::glfw
{
class Viewer;
}

namespace topopt
{
void drawAxis(
    igl::opengl::glfw::Viewer &viewer,
    const Eigen::Vector3d &extent);
}
