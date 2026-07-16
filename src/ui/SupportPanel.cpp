#include "app/TopOptApplication.h"

#include "geometry/GeometryUtils.h"
#include "viewer/ViewerUtils.h"
#include "write_csv.h"

#include <igl/opengl/glfw/imgui/ImGuiHelpers.h>
#include <igl/unproject_onto_mesh.h>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace topopt
{
void TopOptApplication::drawSupportSection(float p, float w)
{
    ImGui::TextWrapped("Set support");
                        if (ImGui::Button("Select support area", ImVec2((w - p) / 2.f, 0)))
                        {
                            restoreOriginalMesh();
                            viewer.callback_mouse_down =
                                [this](igl::opengl::glfw::Viewer &viewer, int, int) -> bool
                            {
                                try
                                {
                                    int fid;
                                    Eigen::Vector3f bc;
                                    // Cast a ray in the view direction starting from the mouse position
                                    double x = viewer.current_mouse_x;
                                    double y = viewer.core().viewport(3) - viewer.current_mouse_y;
                                    if (igl::unproject_onto_mesh(Eigen::Vector2f(x, y), viewer.core().view,
                                                                 viewer.core().proj, viewer.core().viewport, V, F, fid, bc))
                                    {
                                        std::vector<int> sfids;
                                        getSurface(mesh, F, face_normals, fid, sfids);

                                        // paint hit red
                                        if (C(fid, 0) == 1 && C(fid, 1) == 0 && C(fid, 2) == 0)
                                        {
                                            for (int i = 0; i < sfids.size(); i++)
                                            {
                                                C.row(sfids[i]) << 1, 1, 1;
                                            }
                                        }
                                        else
                                        {
                                            for (int i = 0; i < sfids.size(); i++)
                                            {
                                                C.row(sfids[i]) << 1, 0, 0;
                                            }
                                        }
                                        viewer.data().set_colors(C);
                                        return true;
                                    }
                                    return false;
                                }
                                catch (const std::exception &exception)
                                {
                                    reportError("Select support area", exception.what());
                                }
                                catch (...)
                                {
                                    reportError("Select support area", "Unknown exception.");
                                }
                                return false;
                            };
                        }
                        ImGui::SameLine(0, p);

                        if (ImGui::Button("Select point support", ImVec2((w - p) / 2.f, 0)))
                        {
                            restoreOriginalMesh();
                            viewer.callback_mouse_down =
                                [this](igl::opengl::glfw::Viewer &viewer, int, int) -> bool
                            {
                                try
                                {
                                    int fid;
                                    Eigen::Vector3f bc;
                                    // Cast a ray in the view direction starting from the mouse position
                                    double x = viewer.current_mouse_x;
                                    double y = viewer.core().viewport(3) - viewer.current_mouse_y;
                                    if (igl::unproject_onto_mesh(Eigen::Vector2f(x, y), viewer.core().view,
                                                                 viewer.core().proj, viewer.core().viewport, V, F, fid, bc))
                                    {

                                        // paint hit red
                                        if (C(fid, 0) == 1 && C(fid, 1) == 0 && C(fid, 2) == 0)
                                        {
                                            C.row(fid) << 1, 1, 1;
                                        }
                                        else
                                        {
                                            C.row(fid) << 1, 0, 0;
                                        }
                                        viewer.data().set_colors(C);
                                        return true;
                                    }
                                    return false;
                                }
                                catch (const std::exception &exception)
                                {
                                    reportError("Select point support", exception.what());
                                }
                                catch (...)
                                {
                                    reportError("Select point support", "Unknown exception.");
                                }
                                return false;
                            };
                        }

                        if (ImGui::Button("Apply support", ImVec2(-1, 0)))
                        {
                            if (NV.rows() > 0 && vox.rows() > 0)
                            {
                                viewer.data().clear_points();
                                support_fids.clear();
                                support_coors.clear();
                                support_indexes.clear();
                                coarse_support_coors.clear();

                                double element_size = (range(0) / (double)nel[0] + range(1) / (double)nel[1] + range(2) / (double)nel[2]) / 3.;

                                for (int i = 0; i < C.rows(); ++i)
                                {
                                    if (C(i, 0) == 1 && C(i, 1) == 0 && C(i, 2) == 0)
                                    {
                                        support_fids.push_back(i);
                                    }
                                }
                                if (support_fids.empty())
                                {
                                    throw std::runtime_error("Select at least one support face before applying supports.");
                                }
                                Eigen::VectorXi supportids;
                                supportids.setZero((nel[0] + 1) * (nel[1] + 1) * (nel[2] + 1));

                                double dist = 0.6 * element_size;

                                Eigen::VectorXi isSelected;
                                isSelected.setZero((nel[0] + 1) * (nel[1] + 1) * (nel[2] + 1));
                                std::vector<Eigen::Vector3d> supportDisplayPoints;
    #pragma omp parallel for
                                for (int z = 0; z <= nel[2]; z++)
                                {
                                    for (int y = 0; y <= nel[1]; y++)
                                    {
                                        for (int x = 0; x <= nel[0]; x++)
                                        {
                                            double px = min(0) + (double)x / (double)nel[0] * range(0);
                                            double py = min(1) + (double)y / (double)nel[1] * range(1);
                                            double pz = min(2) + (double)z / (double)nel[2] * range(2);

                                            double mindis2 = std::numeric_limits<double>::infinity();

                                            for (int i = 0; i < support_fids.size(); i++)
                                            {
                                                double ptdis = 0;
                                                double x1 = NV(F(support_fids[i], 0), 0);
                                                double y1 = NV(F(support_fids[i], 0), 1);
                                                double z1 = NV(F(support_fids[i], 0), 2);
                                                double x2 = NV(F(support_fids[i], 1), 0);
                                                double y2 = NV(F(support_fids[i], 1), 1);
                                                double z2 = NV(F(support_fids[i], 1), 2);
                                                double x3 = NV(F(support_fids[i], 2), 0);
                                                double y3 = NV(F(support_fids[i], 2), 1);
                                                double z3 = NV(F(support_fids[i], 2), 2);

                                                double l = (y2 - y1) * (z3 - z1) - (y3 - y1) * (z2 - z1);
                                                double m = (z2 - z1) * (x3 - x1) - (z3 - z1) * (x2 - x1);
                                                double n = (x2 - x1) * (y3 - y1) - (x3 - x1) * (y2 - y1);

                                                const double normalSquared = l * l + m * m + n * n;
                                                if (normalSquared <= kEpsilon)
                                                {
                                                    continue;
                                                }
                                                const double pt = (l * (x1 - px) + m * (y1 - py) + n * (z1 - pz)) / normalSquared;

                                                double qx = px + pt * l;
                                                double qy = py + pt * m;
                                                double qz = pz + pt * n;

                                                double sabp = triangleArea(x1, y1, z1, x2, y2, z2, qx, qy, qz);
                                                double sbcp = triangleArea(x2, y2, z2, x3, y3, z3, qx, qy, qz);
                                                double sacp = triangleArea(x1, y1, z1, x3, y3, z3, qx, qy, qz);
                                                double sabc = triangleArea(x1, y1, z1, x2, y2, z2, x3, y3, z3);

                                                if (sabp + sbcp + sacp <= sabc + 1e-5)
                                                {
                                                    ptdis = std::sqrt((qx - px) * (qx - px) + (qy - py) * (qy - py) + (qz - pz) * (qz - pz));
                                                }
                                                else
                                                {
                                                    double dpab = pointToSegmentDistance(x1, y1, z1, x2, y2, z2, px, py, pz);
                                                    double dpac = pointToSegmentDistance(x1, y1, z1, x3, y3, z3, px, py, pz);
                                                    double dpbc = pointToSegmentDistance(x3, y3, z3, x2, y2, z2, px, py, pz);

                                                    double min1 = std::min(dpab, dpac);
                                                    double min2 = std::min(min1, dpbc);

                                                    ptdis = min2;
                                                }
                                                mindis2 = std::min(mindis2, ptdis);
                                                if (mindis2 < dist)
                                                {
                                                    break;
                                                }
                                            }

                                            if (mindis2 < dist)
                                            {
                                                bool isValid = false;
                                                for (int zz = 0; zz < 2 && !isValid; ++zz)
                                                {
                                                    for (int yy = 0; yy < 2 && !isValid; ++yy)
                                                    {
                                                        for (int xx = 0; xx < 2 && !isValid; ++xx)
                                                        {
                                                            int voxx = x - xx;
                                                            int voxy = y - yy;
                                                            int voxz = z - zz;
                                                            if (x == 0)
                                                            {
                                                                voxx = x;
                                                            }
                                                            else if (x == nel[0])
                                                            {
                                                                voxx = x - 1;
                                                            }
                                                            if (y == 0)
                                                            {
                                                                voxy = y;
                                                            }
                                                            else if (y == nel[1])
                                                            {
                                                                voxy = y - 1;
                                                            }
                                                            if (z == 0)
                                                            {
                                                                voxz = z;
                                                            }
                                                            else if (z == nel[2])
                                                            {
                                                                voxz = z - 1;
                                                            }
                                                            int vindex = voxx + nel[0] * (voxy + nel[1] * voxz);
                                                            if (vox[vindex] == 1)
                                                            {
                                                                isValid = true;
                                                                break;
                                                            }
                                                        }
                                                    }
                                                }
                                                if (isValid)
                                                {
                                                    isSelected[x + (nel[0] + 1) * (y + (nel[1] + 1) * z)] = 1;
                                                }
                                            }
                                        }
                                    }
                                }

                                supportDisplayPoints.reserve(static_cast<std::size_t>(isSelected.sum()));
                                for (int z = 0; z <= nel[2]; z++)
                                {
                                    for (int y = 0; y <= nel[1]; y++)
                                    {
                                        for (int x = 0; x <= nel[0]; x++)
                                        {
                                            if (isSelected[x + (nel[0] + 1) * (y + (nel[1] + 1) * z)] == 1)
                                            {
                                                support_coors.push_back(Eigen::Vector3i(x, y, z));
                                                supportids(x + (nel[0] + 1) * (y + (nel[1] + 1) * z)) = 1;
                                                supportDisplayPoints.emplace_back(
                                                    min(0) + static_cast<double>(x) / nel[0] * range(0),
                                                    min(1) + static_cast<double>(y) / nel[1] * range(1),
                                                    min(2) + static_cast<double>(z) / nel[2] * range(2));
                                            }
                                        }
                                    }
                                }
                                if (!supportDisplayPoints.empty())
                                {
                                    viewer.data().add_points(
                                        toPointMatrix(supportDisplayPoints),
                                        Eigen::RowVector3d(237. / 255., 98. / 255., 29. / 255.));
                                }
                                std::string a1 = ">>> " + std::to_string(support_coors.size()) + " support nodes are selected \n";
                                appendTask(a1);
                                coarse_support_coors.push_back(support_coors);
                                for (int j = 0; j < 3; j++)
                                {
                                    support_coors.clear();

                                    double element_size_coarse = (range(0) / (double)coarse_grid(j, 0) + range(1) / (double)coarse_grid(j, 1) + range(2) / (double)coarse_grid(j, 2)) / 3.;

                                    double dist_coarse = 0.6 * element_size_coarse;

                                    isSelected.setZero((coarse_grid(j, 0) + 1) * (coarse_grid(j, 1) + 1) * (coarse_grid(j, 2) + 1));

    #pragma omp parallel for
                                    for (int z = 0; z <= coarse_grid(j, 2); z++)
                                    {
                                        for (int y = 0; y <= coarse_grid(j, 1); y++)
                                        {
                                            for (int x = 0; x <= coarse_grid(j, 0); x++)
                                            {
                                                double px = min(0) + (double)x / (double)coarse_grid(j, 0) * range(0);
                                                double py = min(1) + (double)y / (double)coarse_grid(j, 1) * range(1);
                                                double pz = min(2) + (double)z / (double)coarse_grid(j, 2) * range(2);

                                                double mindis2 = std::numeric_limits<double>::infinity();

                                                for (int i = 0; i < support_fids.size(); i++)
                                                {
                                                    double ptdis = 0;
                                                    double x1 = NV(F(support_fids[i], 0), 0);
                                                    double y1 = NV(F(support_fids[i], 0), 1);
                                                    double z1 = NV(F(support_fids[i], 0), 2);
                                                    double x2 = NV(F(support_fids[i], 1), 0);
                                                    double y2 = NV(F(support_fids[i], 1), 1);
                                                    double z2 = NV(F(support_fids[i], 1), 2);
                                                    double x3 = NV(F(support_fids[i], 2), 0);
                                                    double y3 = NV(F(support_fids[i], 2), 1);
                                                    double z3 = NV(F(support_fids[i], 2), 2);

                                                    double l = (y2 - y1) * (z3 - z1) - (y3 - y1) * (z2 - z1);
                                                    double m = (z2 - z1) * (x3 - x1) - (z3 - z1) * (x2 - x1);
                                                    double n = (x2 - x1) * (y3 - y1) - (x3 - x1) * (y2 - y1);

                                                    const double normalSquared = l * l + m * m + n * n;
                                                    if (normalSquared <= kEpsilon)
                                                    {
                                                        continue;
                                                    }
                                                    const double pt = (l * (x1 - px) + m * (y1 - py) + n * (z1 - pz)) / normalSquared;

                                                    double qx = px + pt * l;
                                                    double qy = py + pt * m;
                                                    double qz = pz + pt * n;

                                                    double sabp = triangleArea(x1, y1, z1, x2, y2, z2, qx, qy, qz);
                                                    double sbcp = triangleArea(x2, y2, z2, x3, y3, z3, qx, qy, qz);
                                                    double sacp = triangleArea(x1, y1, z1, x3, y3, z3, qx, qy, qz);
                                                    double sabc = triangleArea(x1, y1, z1, x2, y2, z2, x3, y3, z3);

                                                    if (sabp + sbcp + sacp <= sabc + 1e-5)
                                                    {
                                                        ptdis = std::sqrt((qx - px) * (qx - px) + (qy - py) * (qy - py) + (qz - pz) * (qz - pz));
                                                    }
                                                    else
                                                    {
                                                        double dpab = pointToSegmentDistance(x1, y1, z1, x2, y2, z2, px, py, pz);
                                                        double dpac = pointToSegmentDistance(x1, y1, z1, x3, y3, z3, px, py, pz);
                                                        double dpbc = pointToSegmentDistance(x3, y3, z3, x2, y2, z2, px, py, pz);

                                                        double min1 = std::min(dpab, dpac);
                                                        double min2 = std::min(min1, dpbc);

                                                        ptdis = min2;
                                                    }
                                                    mindis2 = std::min(mindis2, ptdis);
                                                    if (mindis2 < dist_coarse)
                                                    {
                                                        break;
                                                    }
                                                }
                                                if (mindis2 < dist_coarse)
                                                {
                                                    isSelected(x + (coarse_grid(j, 0) + 1) * (y + (coarse_grid(j, 1) + 1) * z)) = 1;
                                                }
                                            }
                                        }
                                    }
                                    for (int z = 0; z <= coarse_grid(j, 2); z++)
                                    {
                                        for (int y = 0; y <= coarse_grid(j, 1); y++)
                                        {
                                            for (int x = 0; x <= coarse_grid(j, 0); x++)
                                            {
                                                if (isSelected(x + (coarse_grid(j, 0) + 1) * (y + (coarse_grid(j, 1) + 1) * z)) == 1)
                                                {
                                                    support_coors.push_back(Eigen::Vector3i(x, y, z));
                                                }
                                            }
                                        }
                                    }
                                    coarse_support_coors.push_back(support_coors);
                                }

                                for (int i = 0; i < supportids.rows(); i++)
                                {
                                    if (supportids(i) == 1)
                                    {
                                        support_indexes.push_back(i);
                                    }
                                }
                                viewer.callback_mouse_down = nullptr;
                            }
                            else
                            {
                                ImGui::OpenPopup("Warning apply");
                            }
                        }

                        ImGui::SetNextWindowSize(ImVec2(240, 0), ImGuiCond_FirstUseEver);
                        if (ImGui::BeginPopupModal("Warning apply", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
                        {
                            ImGui::TextWrapped("Please construct grid before apply boundary conditions!");
                            ImGui::SetCursorPosX(80);
                            if (ImGui::Button("Close", ImVec2(80, 0)))
                                ImGui::CloseCurrentPopup();
                            ImGui::EndPopup();
                        }

                        if (ImGui::Button("Reset support", ImVec2((w - p) / 2.f, 0)))
                        {
                            coarse_support_coors.clear();
                            support_fids.clear();
                            support_coors.clear();
                            support_indexes.clear();
                            restoreOriginalMesh();
                            viewer.callback_mouse_down = nullptr;
                        }
                        ImGui::SameLine(0, p);
                        if (ImGui::Button("Save support", ImVec2((w - p) / 2.f, 0)))
                        {
                            Eigen::VectorXi sindex;
                            sindex.setZero(support_indexes.size());
                            for (int i = 0; i < sindex.rows(); i++)
                            {
                                sindex(i) = support_indexes[i];
                            }
                            std::string fname = igl::file_dialog_save();
                            if (fname.length() != 0)
                            {
                                elib::writeCSV(fname, sindex);
                            }
                        }

                    
}
}
