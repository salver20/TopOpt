#include "geometry/GeometryUtils.h"

#include <Eigen/Geometry>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <queue>
#include <sstream>
#include <stdexcept>

namespace topopt
{
std::string formatVector3(const Eigen::Vector3d &value)
{
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2)
           << value.x() << ", " << value.y() << ", " << value.z();
    return stream.str();
}

Eigen::MatrixXd toPointMatrix(const std::vector<Eigen::Vector3d> &points)
{
    Eigen::MatrixXd matrix(static_cast<Eigen::Index>(points.size()), 3);
    for (Eigen::Index row = 0; row < matrix.rows(); ++row)
    {
        matrix.row(row) = points[static_cast<std::size_t>(row)];
    }
    return matrix;
}

bool hasValidGridDimensions(const int elements[3]) noexcept
{
    return elements[0] >= 8 && elements[1] >= 8 && elements[2] >= 8 &&
           elements[0] % 8 == 0 && elements[1] % 8 == 0 && elements[2] % 8 == 0;
}



void getSurface(
    MyMesh &mesh,
    const Eigen::MatrixXi &faces,
    const Eigen::MatrixXd &faceNormals,
    int faceId,
    std::vector<int> &selectedFaceIds)
{
    if (faceId < 0 || faceId >= faces.rows())
    {
        throw std::out_of_range("Selected face index is outside the mesh.");
    }
    if (faceNormals.rows() != faces.rows() || faceNormals.cols() != 3)
    {
        throw std::invalid_argument("Face normals are missing or inconsistent with the mesh.");
    }

    selectedFaceIds.clear();
    selectedFaceIds.reserve(64);

    std::vector<unsigned char> visited(static_cast<std::size_t>(faces.rows()), 0U);
    std::queue<int> pendingFaces;
    visited[static_cast<std::size_t>(faceId)] = 1U;
    pendingFaces.push(faceId);

    while (!pendingFaces.empty())
    {
        const int currentFaceId = pendingFaces.front();
        pendingFaces.pop();
        selectedFaceIds.push_back(currentFaceId);

        const MyMesh::FaceHandle currentFace = *(mesh.faces_begin() + currentFaceId);
        const Eigen::RowVector3d currentNormal = faceNormals.row(currentFaceId);

        for (MyMesh::FaceFaceIter iterator = mesh.ff_iter(currentFace); iterator.is_valid(); ++iterator)
        {
            const int neighbourFaceId = iterator->idx();
            if (neighbourFaceId < 0 || neighbourFaceId >= faces.rows())
            {
                continue;
            }

            auto &wasVisited = visited[static_cast<std::size_t>(neighbourFaceId)];
            if (wasVisited != 0U)
            {
                continue;
            }
            wasVisited = 1U;

            const double normalSimilarity = currentNormal.dot(faceNormals.row(neighbourFaceId));
            if (std::isfinite(normalSimilarity) && std::abs(normalSimilarity) > kSurfaceNormalThreshold)
            {
                pendingFaces.push(neighbourFaceId);
            }
        }
    }
}

void getGrid(
    int elementsX,
    int elementsY,
    int elementsZ,
    const Eigen::MatrixXd &vertices,
    Eigen::MatrixXd &lineStarts,
    Eigen::MatrixXd &lineEnds)
{
    if (elementsX <= 0 || elementsY <= 0 || elementsZ <= 0)
    {
        throw std::invalid_argument("Grid dimensions must all be positive.");
    }
    if (vertices.rows() == 0 || vertices.cols() != 3)
    {
        throw std::invalid_argument("A valid 3D mesh is required before constructing a grid.");
    }

    const Eigen::Vector3d maximum = vertices.colwise().maxCoeff();
    const Eigen::Vector3d minimum = vertices.colwise().minCoeff();
    const Eigen::Vector3d extent = maximum - minimum;
    if (!extent.allFinite() || (extent.array() <= kEpsilon).any())
    {
        throw std::invalid_argument("The mesh bounding box must have a positive size on all three axes.");
    }

    const Eigen::Index lineCount =
        static_cast<Eigen::Index>(elementsZ + 1) * (elementsX + elementsY + 2) +
        static_cast<Eigen::Index>(elementsY + 1) * (elementsX + 1);

    lineStarts.resize(lineCount, 3);
    lineEnds.resize(lineCount, 3);

    Eigen::Index lineIndex = 0;
    for (int z = 0; z <= elementsZ; ++z)
    {
        const double zPosition = minimum.z() + static_cast<double>(z) * extent.z() / elementsZ;
        for (int x = 0; x <= elementsX; ++x)
        {
            const double xPosition = minimum.x() + static_cast<double>(x) * extent.x() / elementsX;
            lineStarts.row(lineIndex) = Eigen::RowVector3d(xPosition, minimum.y(), zPosition);
            lineEnds.row(lineIndex++) = Eigen::RowVector3d(xPosition, maximum.y(), zPosition);
        }
        for (int y = 0; y <= elementsY; ++y)
        {
            const double yPosition = minimum.y() + static_cast<double>(y) * extent.y() / elementsY;
            lineStarts.row(lineIndex) = Eigen::RowVector3d(minimum.x(), yPosition, zPosition);
            lineEnds.row(lineIndex++) = Eigen::RowVector3d(maximum.x(), yPosition, zPosition);
        }
    }

    for (int y = 0; y <= elementsY; ++y)
    {
        const double yPosition = minimum.y() + static_cast<double>(y) * extent.y() / elementsY;
        for (int x = 0; x <= elementsX; ++x)
        {
            const double xPosition = minimum.x() + static_cast<double>(x) * extent.x() / elementsX;
            lineStarts.row(lineIndex) = Eigen::RowVector3d(xPosition, yPosition, minimum.z());
            lineEnds.row(lineIndex++) = Eigen::RowVector3d(xPosition, yPosition, maximum.z());
        }
    }
}

double triangleArea(
    double x1, double y1, double z1,
    double x2, double y2, double z2,
    double x3, double y3, double z3) noexcept
{
    const Eigen::Vector3d first(x1, y1, z1);
    const Eigen::Vector3d second(x2, y2, z2);
    const Eigen::Vector3d third(x3, y3, z3);
    return 0.5 * (second - first).cross(third - first).norm();
}

double pointToSegmentDistance(
    double x1, double y1, double z1,
    double x2, double y2, double z2,
    double x, double y, double z) noexcept
{
    const Eigen::Vector3d start(x1, y1, z1);
    const Eigen::Vector3d end(x2, y2, z2);
    const Eigen::Vector3d point(x, y, z);
    const Eigen::Vector3d segment = end - start;
    const double squaredLength = segment.squaredNorm();

    if (squaredLength <= kEpsilon)
    {
        return (point - start).norm();
    }

    const double projection = std::max(0.0, std::min(1.0, (point - start).dot(segment) / squaredLength));
    return (point - (start + projection * segment)).norm();
}
}
