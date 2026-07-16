#include "app/TopOptApplication.h"

#include "definitions.h"
#include "geometry/GeometryUtils.h"
#include "viewer/ViewerUtils.h"

#include <igl/marching_cubes.h>
#include <imgui.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>
#include <vector>

namespace topopt
{
void TopOptApplication::drawOptimizationPanel()
{
    if (ImGui::CollapsingHeader("Topology optimization", ImGuiTreeNodeFlags_DefaultOpen))
                    {
                        float p = ImGui::GetStyle().FramePadding.x;
                        float w = ImGui::GetContentRegionAvail().x;
                        ImGui::SetNextItemWidth(100);
                        double current_volume_fraction = 0;
                        if (vox.rows() > 0)
                        {
                            current_volume_fraction = (double)vox.sum() / (double)vox.rows();
                        }
                        ImGui::Text("Current volume fraction: %f", current_volume_fraction);
                        ImGui::SetNextItemWidth(100);
                        ImGui::InputDouble("target volume fraction", &targetvol);
                        ImGui::SetNextItemWidth(100);
                        ImGui::InputInt("Maximum loops", &maxloop);

                        ImGui::SetNextWindowSize(ImVec2(240, 0), ImGuiCond_FirstUseEver);
                        if (ImGui::BeginPopupModal("Warning parameters", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
                        {
                            ImGui::TextWrapped("Wrong parameters. Please check optimization configurations ");
                            ImGui::SetCursorPosX(80);
                            if (ImGui::Button("Close", ImVec2(80, 0)))
                                ImGui::CloseCurrentPopup();
                            ImGui::EndPopup();
                        }

                        ImGui::SetNextWindowSize(ImVec2(240, 0), ImGuiCond_FirstUseEver);
                        if (ImGui::BeginPopupModal("Warning boundary conditions", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
                        {
                            ImGui::TextWrapped("Please check boundary conditions ");
                            ImGui::SetCursorPosX(80);
                            if (ImGui::Button("Close", ImVec2(80, 0)))
                                ImGui::CloseCurrentPopup();
                            ImGui::EndPopup();
                        }

                        if (ImGui::Button("Optimize", ImVec2(-1, 0)))
                        {
                            try
                            {
                                const Eigen::Index expectedVoxelCount =
                                    static_cast<Eigen::Index>(nel[0]) * nel[1] * nel[2];

                                if (targetvol <= 0.0 || targetvol >= 1.0 || rmin <= 0.0 || maxloop <= 0)
                                {
                                    ImGui::OpenPopup("Warning parameters");
                                }
                                else if (
                                    load_coors.empty() || coarse_support_coors.size() != 4U ||
                                    std::any_of(coarse_support_coors.begin(), coarse_support_coors.end(),
                                                [](const auto &nodes)
                                                { return nodes.empty(); }) ||
                                    load_direction < 0 || load_direction > 2 ||
                                    vox.rows() != expectedVoxelCount || vox.sum() <= 0)
                                {
                                    ImGui::OpenPopup("Warning boundary conditions");
                                }
                                else
                                {
                                    using OptimizationFunction = DTYPE *(*)(int, int, int, double, double, int,
                                                                            SelectedNodes, SelectedNodes *, SelectedElements, SelectedElements);

                                    struct ScopedModule
                                    {
                                        HMODULE handle = nullptr;
                                        ~ScopedModule()
                                        {
                                            if (handle != nullptr)
                                            {
                                                FreeLibrary(handle);
                                            }
                                        }
                                    };

                                    ScopedModule module;
                                    module.handle = LoadLibraryA("todll.dll");
                                    if (module.handle == nullptr)
                                    {
                                        throw std::runtime_error("Unable to load todll.dll.");
                                    }

                                    const auto optimize = reinterpret_cast<OptimizationFunction>(
                                        GetProcAddress(module.handle, "mgcgto"));
                                    if (optimize == nullptr)
                                    {
                                        throw std::runtime_error("Function mgcgto was not found in todll.dll.");
                                    }

                                    using ReleaseOptimizationResult = void (*)(DTYPE *);
                                    auto releaseOptimizationResult = reinterpret_cast<ReleaseOptimizationResult>(
                                        GetProcAddress(module.handle, "free_mgcgto_result"));
                                    if (releaseOptimizationResult == nullptr)
                                    {
                                        releaseOptimizationResult = reinterpret_cast<ReleaseOptimizationResult>(
                                            GetProcAddress(module.handle, "mgcgto_free"));
                                    }

                                    std::vector<uint_fast32_t> forceX(load_coors.size());
                                    std::vector<uint_fast32_t> forceY(load_coors.size());
                                    std::vector<uint_fast32_t> forceZ(load_coors.size());
                                    std::vector<int> forceDirection(load_coors.size(), load_direction);
                                    for (std::size_t i = 0; i < load_coors.size(); ++i)
                                    {
                                        forceX[i] = static_cast<uint_fast32_t>(load_coors[i].x());
                                        forceY[i] = static_cast<uint_fast32_t>(load_coors[i].y());
                                        forceZ[i] = static_cast<uint_fast32_t>(load_coors[i].z());
                                    }

                                    SelectedNodes force{};
                                    force.n = load_coors.size();
                                    force.ix = forceX.data();
                                    force.iy = forceY.data();
                                    force.iz = forceZ.data();
                                    force.d = forceDirection.data();

                                    std::array<SelectedNodes, 4> fixed{};
                                    std::array<std::vector<uint_fast32_t>, 4> fixedX;
                                    std::array<std::vector<uint_fast32_t>, 4> fixedY;
                                    std::array<std::vector<uint_fast32_t>, 4> fixedZ;
                                    for (std::size_t level = 0; level < fixed.size(); ++level)
                                    {
                                        const auto &coordinates = coarse_support_coors[level];
                                        fixedX[level].resize(coordinates.size());
                                        fixedY[level].resize(coordinates.size());
                                        fixedZ[level].resize(coordinates.size());
                                        for (std::size_t i = 0; i < coordinates.size(); ++i)
                                        {
                                            fixedX[level][i] = static_cast<uint_fast32_t>(coordinates[i].x());
                                            fixedY[level][i] = static_cast<uint_fast32_t>(coordinates[i].y());
                                            fixedZ[level][i] = static_cast<uint_fast32_t>(coordinates[i].z());
                                        }
                                        fixed[level].n = coordinates.size();
                                        fixed[level].ix = fixedX[level].data();
                                        fixed[level].iy = fixedY[level].data();
                                        fixed[level].iz = fixedZ[level].data();
                                    }

                                    const std::size_t initialElementCount = static_cast<std::size_t>(vox.sum());
                                    std::vector<uint_fast32_t> initialX;
                                    std::vector<uint_fast32_t> initialY;
                                    std::vector<uint_fast32_t> initialZ;
                                    initialX.reserve(initialElementCount);
                                    initialY.reserve(initialElementCount);
                                    initialZ.reserve(initialElementCount);
                                    for (int z = 0; z < nel[2]; ++z)
                                    {
                                        for (int y = 0; y < nel[1]; ++y)
                                        {
                                            for (int x = 0; x < nel[0]; ++x)
                                            {
                                                if (vox(x + nel[0] * (y + nel[1] * z)) == 1)
                                                {
                                                    initialX.push_back(static_cast<uint_fast32_t>(x));
                                                    initialY.push_back(static_cast<uint_fast32_t>(y));
                                                    initialZ.push_back(static_cast<uint_fast32_t>(z));
                                                }
                                            }
                                        }
                                    }

                                    SelectedElements initialDesign{};
                                    initialDesign.n = initialX.size();
                                    initialDesign.ix = initialX.data();
                                    initialDesign.iy = initialY.data();
                                    initialDesign.iz = initialZ.data();

                                    std::size_t undesignedElementCount = 0U;
                                    for (const auto &group : fixed_coors_list)
                                    {
                                        undesignedElementCount += group.size();
                                    }
                                    std::vector<uint_fast32_t> undesignedX;
                                    std::vector<uint_fast32_t> undesignedY;
                                    std::vector<uint_fast32_t> undesignedZ;
                                    undesignedX.reserve(undesignedElementCount);
                                    undesignedY.reserve(undesignedElementCount);
                                    undesignedZ.reserve(undesignedElementCount);
                                    for (const auto &group : fixed_coors_list)
                                    {
                                        for (const auto &coordinate : group)
                                        {
                                            undesignedX.push_back(static_cast<uint_fast32_t>(coordinate.x()));
                                            undesignedY.push_back(static_cast<uint_fast32_t>(coordinate.y()));
                                            undesignedZ.push_back(static_cast<uint_fast32_t>(coordinate.z()));
                                        }
                                    }

                                    SelectedElements undesignedElements{};
                                    undesignedElements.n = undesignedX.size();
                                    undesignedElements.ix = undesignedX.data();
                                    undesignedElements.iy = undesignedY.data();
                                    undesignedElements.iz = undesignedZ.data();

                                    const auto startTime = std::chrono::high_resolution_clock::now();
                                    DTYPE *optimizationResult = optimize(
                                        nel[0], nel[1], nel[2], targetvol, rmin, maxloop,
                                        force, fixed.data(), initialDesign, undesignedElements);
                                    const auto finishTime = std::chrono::high_resolution_clock::now();
                                    if (optimizationResult == nullptr)
                                    {
                                        throw std::runtime_error("The optimization DLL returned a null result.");
                                    }

                                    struct ScopedOptimizationResult
                                    {
                                        DTYPE *value = nullptr;
                                        ReleaseOptimizationResult release = nullptr;
                                        ~ScopedOptimizationResult()
                                        {
                                            if (value != nullptr && release != nullptr)
                                            {
                                                release(value);
                                            }
                                        }
                                    };
                                    ScopedOptimizationResult resultGuard;
                                    resultGuard.value = optimizationResult;
                                    resultGuard.release = releaseOptimizationResult;

                                    const std::chrono::duration<double> elapsed = finishTime - startTime;
                                    appendTask(">>> The optimization finished in " +
                                               std::to_string(elapsed.count()) + " s\n");

                                    density.resize(expectedVoxelCount);
                                    viewer.data().clear_points();
                                    std::vector<Eigen::Vector3d> selectedPoints;
                                    selectedPoints.reserve(static_cast<std::size_t>(expectedVoxelCount / 2));

                                    for (int z = 0; z < nel[2]; ++z)
                                    {
                                        for (int y = 0; y < nel[1]; ++y)
                                        {
                                            for (int x = 0; x < nel[0]; ++x)
                                            {
                                                const int index = x + y * nel[0] + z * nel[1] * nel[0];
                                                const double pointDensity = optimizationResult[index];
                                                density(index) = pointDensity;
                                                if (pointDensity > 0.5)
                                                {
                                                    selectedPoints.emplace_back(
                                                        min.x() + (x + 0.5) * range.x() / nel[0],
                                                        min.y() + (y + 0.5) * range.y() / nel[1],
                                                        min.z() + (z + 0.5) * range.z() / nel[2]);
                                                }
                                            }
                                        }
                                    }

                                    if (!selectedPoints.empty())
                                    {
                                        viewer.data().add_points(toPointMatrix(selectedPoints), Eigen::RowVector3d(0, 0, 0));
                                    }
                                    viewer.data().show_faces = false;
                                }
                            }
                            catch (const std::exception &exception)
                            {
                                reportError("Topology optimization", exception.what());
                            }
                            catch (...)
                            {
                                reportError("Topology optimization", "Unknown exception.");
                            }
                        }

                        ImGui::SetNextItemWidth(80);
                        ImGui::InputDouble("Cutoff", &cutoff);

                        ImGui::SameLine(0, p);
                        if (ImGui::Button("Filter density", ImVec2(-1, 0)))
                        {
                            try
                            {
                                const Eigen::Index expectedVoxelCount =
                                    static_cast<Eigen::Index>(nel[0]) * nel[1] * nel[2];
                                if (density.rows() != expectedVoxelCount || expectedVoxelCount <= 0)
                                {
                                    throw std::runtime_error("Run topology optimization before filtering density.");
                                }
                                if (cutoff < 0.0 || cutoff > 1.0)
                                {
                                    throw std::out_of_range("Density cutoff must be between 0 and 1.");
                                }

                                viewer.data().clear_points();
                                std::vector<Eigen::Vector3d> selectedPoints;
                                selectedPoints.reserve(static_cast<std::size_t>(expectedVoxelCount / 2));
                                for (int z = 0; z < nel[2]; ++z)
                                {
                                    for (int y = 0; y < nel[1]; ++y)
                                    {
                                        for (int x = 0; x < nel[0]; ++x)
                                        {
                                            const int index = x + y * nel[0] + z * nel[1] * nel[0];
                                            if (density(index) > cutoff)
                                            {
                                                selectedPoints.emplace_back(
                                                    min.x() + (x + 0.5) * range.x() / nel[0],
                                                    min.y() + (y + 0.5) * range.y() / nel[1],
                                                    min.z() + (z + 0.5) * range.z() / nel[2]);
                                            }
                                        }
                                    }
                                }

                                if (!selectedPoints.empty())
                                {
                                    viewer.data().add_points(toPointMatrix(selectedPoints), Eigen::RowVector3d(0, 0, 0));
                                }
                                viewer.data().show_faces = false;
                            }
                            catch (const std::exception &exception)
                            {
                                reportError("Filter density", exception.what());
                            }
                        }

                        if (ImGui::Button("Gen mesh", ImVec2(-1, 0)))
                        {
                            try
                            {
                                const Eigen::Index expectedVoxelCount =
                                    static_cast<Eigen::Index>(nel[0]) * nel[1] * nel[2];
                                if (expectedVoxelCount <= 0 || density.rows() != expectedVoxelCount)
                                {
                                    throw std::runtime_error("Run topology optimization before generating a surface mesh.");
                                }
                                if (cutoff < 0.0 || cutoff > 1.0)
                                {
                                    throw std::out_of_range("Density cutoff must be between 0 and 1.");
                                }

                                const Eigen::Vector3d volumeMinimum = min;
                                const Eigen::Vector3d volumeMaximum = max;
                                const int resolutionX = nel[0] + 6;
                                const int resolutionY = nel[1] + 6;
                                const int resolutionZ = nel[2] + 6;
                                const Eigen::Index gridPointCount =
                                    static_cast<Eigen::Index>(resolutionX) * resolutionY * resolutionZ;
                                if (gridPointCount <= 0)
                                {
                                    throw std::overflow_error("The requested mesh resolution is too large.");
                                }

                                Eigen::MatrixXd gridVertices(gridPointCount, 3);
                                Eigen::VectorXd scalarField = Eigen::VectorXd::Ones(gridPointCount);
                                const auto interpolate = [&](int index, int axis, int resolution) -> double
                                {
                                    return volumeMinimum(axis) + static_cast<double>(index) /
                                                                     static_cast<double>(resolution - 1) *
                                                                     (volumeMaximum(axis) - volumeMinimum(axis));
                                };

    #pragma omp parallel for
                                for (int zIndex = 0; zIndex < resolutionZ; ++zIndex)
                                {
                                    const double z = interpolate(zIndex, 2, resolutionZ);
                                    for (int yIndex = 0; yIndex < resolutionY; ++yIndex)
                                    {
                                        const double y = interpolate(yIndex, 1, resolutionY);
                                        for (int xIndex = 0; xIndex < resolutionX; ++xIndex)
                                        {
                                            const double x = interpolate(xIndex, 0, resolutionX);
                                            gridVertices.row(
                                                xIndex + resolutionX * (yIndex + resolutionY * zIndex)) =
                                                Eigen::RowVector3d(x, y, z);
                                        }
                                    }
                                }

                                for (int z = 0; z < nel[2]; ++z)
                                {
                                    for (int y = 0; y < nel[1]; ++y)
                                    {
                                        for (int x = 0; x < nel[0]; ++x)
                                        {
                                            if (density(x + y * nel[0] + z * nel[1] * nel[0]) <= cutoff)
                                            {
                                                continue;
                                            }

                                            const int gridX = x + 3;
                                            const int gridY = y + 3;
                                            const int gridZ = z + 3;
                                            const std::array<Eigen::Index, 8> nodes = {
                                                gridX + resolutionX * (gridY + resolutionY * gridZ),
                                                gridX + 1 + resolutionX * (gridY + resolutionY * gridZ),
                                                gridX + 1 + resolutionX * (gridY + 1 + resolutionY * gridZ),
                                                gridX + resolutionX * (gridY + 1 + resolutionY * gridZ),
                                                gridX + resolutionX * (gridY + resolutionY * (gridZ + 1)),
                                                gridX + 1 + resolutionX * (gridY + resolutionY * (gridZ + 1)),
                                                gridX + 1 + resolutionX * (gridY + 1 + resolutionY * (gridZ + 1)),
                                                gridX + resolutionX * (gridY + 1 + resolutionY * (gridZ + 1))};
                                            for (const Eigen::Index node : nodes)
                                            {
                                                scalarField(node) -= 1.0;
                                            }
                                        }
                                    }
                                }

                                igl::marching_cubes(
                                    scalarField,
                                    gridVertices,
                                    static_cast<unsigned int>(resolutionX),
                                    static_cast<unsigned int>(resolutionY),
                                    static_cast<unsigned int>(resolutionZ),
                                    0.0,
                                    opt_v,
                                    opt_f);

                                appendTask(std::to_string(opt_v.rows()) + " vertices and " +
                                           std::to_string(opt_f.rows()) + " faces were generated.\n");
                                viewer.data().clear();
                                viewer.data().set_mesh(opt_v, opt_f);
                                viewer.callback_mouse_down = nullptr;
                                drawAxis(viewer, range);
                            }
                            catch (const std::exception &exception)
                            {
                                reportError("Generate surface mesh", exception.what());
                            }
                        }
                    }
}
}
