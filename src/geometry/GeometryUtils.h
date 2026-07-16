#pragma once

#include "core/Types.h"

#include <Eigen/Core>
#include <Eigen/Geometry>
#include <string>
#include <vector>

namespace topopt
{
inline constexpr double kEpsilon = 1e-12;
inline constexpr double kSurfaceNormalThreshold = 0.9;

std::string formatVector3(const Eigen::Vector3d &value);
Eigen::MatrixXd toPointMatrix(const std::vector<Eigen::Vector3d> &points);
bool hasValidGridDimensions(const int elements[3]) noexcept;

void getSurface(
    MyMesh &mesh,
    const Eigen::MatrixXi &faces,
    const Eigen::MatrixXd &faceNormals,
    int faceId,
    std::vector<int> &selectedFaceIds);

void getGrid(
    int elementsX,
    int elementsY,
    int elementsZ,
    const Eigen::MatrixXd &vertices,
    Eigen::MatrixXd &lineStarts,
    Eigen::MatrixXd &lineEnds);

double triangleArea(
    double x1, double y1, double z1,
    double x2, double y2, double z2,
    double x3, double y3, double z3) noexcept;

double pointToSegmentDistance(
    double x1, double y1, double z1,
    double x2, double y2, double z2,
    double x, double y, double z) noexcept;
}
