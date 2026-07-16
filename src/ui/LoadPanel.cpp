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
void TopOptApplication::drawLoadSection(float p, float w)
{
    ImGui::TextWrapped("Set loads");

                        if (ImGui::Button("Select loads area", ImVec2((w - p) / 2.f, 0)))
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
                                        if (C(fid, 0) == 0 && C(fid, 1) == 0 && C(fid, 2) == 1)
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
                                                C.row(sfids[i]) << 0, 0, 1;
                                            }
                                        }
                                        viewer.data().set_colors(C);
                                        return true;
                                    }
                                    return false;
                                }
                                catch (const std::exception &exception)
                                {
                                    reportError("Select load area", exception.what());
                                }
                                catch (...)
                                {
                                    reportError("Select load area", "Unknown exception.");
                                }
                                return false;
                            };
                        }
                        ImGui::SameLine(0, p);

                        if (ImGui::Button("Select point load", ImVec2((w - p) / 2.f, 0)))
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
                                        if (C(fid, 0) == 0 && C(fid, 1) == 0 && C(fid, 2) == 1)
                                        {
                                            C.row(fid) << 1, 1, 1;
                                        }
                                        else
                                        {
                                            C.row(fid) << 0, 0, 1;
                                        }
                                        viewer.data().set_colors(C);
                                        return true;
                                    }
                                    return false;
                                }
                                catch (const std::exception &exception)
                                {
                                    reportError("Select point load", exception.what());
                                }
                                catch (...)
                                {
                                    reportError("Select point load", "Unknown exception.");
                                }
                                return false;
                            };
                        }

                        ImGui::InputInt("Load direction", &load_direction);
                        if (ImGui::IsItemHovered())
                            ImGui::SetTooltip("0:x 1:y 2:z");

                        if (ImGui::Button("Apply load", ImVec2(-1, 0)))
                        {
                            if (NV.rows() > 0 && vox.rows() > 0)
                            {
                                load_fids.clear();
                                load_coors.clear();
                                load_indexes.clear();
                                viewer.data().clear_points();
                                for (int i = 0; i < C.rows(); ++i)
                                {
                                    if (C(i, 0) == 0 && C(i, 1) == 0 && C(i, 2) == 1)
                                    {
                                        load_fids.push_back(i);
                                    }
                                }
                                if (load_fids.empty())
                                {
                                    throw std::runtime_error("Select at least one load face before applying loads.");
                                }

                                double element_size = (range(0) / (double)nel[0] + range(1) / (double)nel[1] + range(2) / (double)nel[2]) / 3.;

                                double dist = 0.6 * element_size;

                                Eigen::VectorXi isSelected;
                                isSelected.setZero((nel[0] + 1) * (nel[1] + 1) * (nel[2] + 1));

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

                                            double mindis2 = 10000;
                                            for (int i = 0; i < load_fids.size(); i++)
                                            {
                                                double ptdis = 0;
                                                double x1 = NV(F(load_fids[i], 0), 0);
                                                double y1 = NV(F(load_fids[i], 0), 1);
                                                double z1 = NV(F(load_fids[i], 0), 2);
                                                double x2 = NV(F(load_fids[i], 1), 0);
                                                double y2 = NV(F(load_fids[i], 1), 1);
                                                double z2 = NV(F(load_fids[i], 1), 2);
                                                double x3 = NV(F(load_fids[i], 2), 0);
                                                double y3 = NV(F(load_fids[i], 2), 1);
                                                double z3 = NV(F(load_fids[i], 2), 2);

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

                                                if (sabp + sbcp + sacp <= sabc + 1e-8)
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
                                                if (ptdis < mindis2)
                                                {
                                                    mindis2 = ptdis;
                                                    if (mindis2 < dist)
                                                    {
                                                        break;
                                                    }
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

                                std::vector<Eigen::Vector3d> loadDisplayPoints;
                                loadDisplayPoints.reserve(static_cast<std::size_t>(isSelected.sum()));
                                for (int z = 0; z <= nel[2]; z++)
                                {
                                    for (int y = 0; y <= nel[1]; y++)
                                    {
                                        for (int x = 0; x <= nel[0]; x++)
                                        {
                                            if (isSelected[x + (nel[0] + 1) * (y + (nel[1] + 1) * z)] == 1)
                                            {
                                                load_coors.push_back(Eigen::Vector3i(x, y, z));
                                                load_indexes.push_back(x + (nel[0] + 1) * (y + (nel[1] + 1) * z));
                                                loadDisplayPoints.emplace_back(
                                                    min(0) + static_cast<double>(x) / nel[0] * range(0),
                                                    min(1) + static_cast<double>(y) / nel[1] * range(1),
                                                    min(2) + static_cast<double>(z) / nel[2] * range(2));
                                            }
                                        }
                                    }
                                }
                                if (!loadDisplayPoints.empty())
                                {
                                    viewer.data().add_points(
                                        toPointMatrix(loadDisplayPoints),
                                        Eigen::RowVector3d(74. / 255., 165. / 255., 240. / 255.));
                                }
                                std::string a1 = ">>> " + std::to_string(load_coors.size()) + " load nodes are selected \n";
                                appendTask(a1);
                                viewer.callback_mouse_down = nullptr;
                            }
                            else
                            {
                                ImGui::OpenPopup("Warning apply");
                            }
                        }

                        if (ImGui::Button("Reset load", ImVec2((w - p) / 2.f, 0)))
                        {
                            load_fids.clear();
                            load_coors.clear();
                            load_indexes.clear();
                            restoreOriginalMesh();
                            viewer.callback_mouse_down = nullptr;
                        }
                        ImGui::SameLine(0, p);

                        if (ImGui::Button("Save load", ImVec2((w - p) / 2.f, 0)))
                        {
                            Eigen::VectorXi sindex;
                            sindex.setZero(load_indexes.size());
                            for (int i = 0; i < sindex.rows(); i++)
                            {
                                sindex(i) = load_indexes[i];
                            }

                            std::string fname = igl::file_dialog_save();
                            if (fname.length() != 0)
                            {
                                elib::writeCSV(fname, sindex);
                            }
                        }
                
}
}
