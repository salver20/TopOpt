#include "app/TopOptApplication.h"

#include "geometry/GeometryUtils.h"
#include "viewer/ViewerUtils.h"
#include "write_csv.h"

#include <igl/opengl/glfw/imgui/ImGuiHelpers.h>
#include <igl/per_face_normals.h>
#include <igl/unproject_onto_mesh.h>
#include <imgui.h>

#include <cmath>
#include <exception>
#include <stdexcept>
#include <string>
#include <vector>

namespace topopt
{
void TopOptApplication::drawUndesignedDomainPanel()
{
    if (ImGui::CollapsingHeader("Set undesigned domain", ImGuiTreeNodeFlags_DefaultOpen))
                    {
                        float p = ImGui::GetStyle().FramePadding.x;
                        float w = ImGui::GetContentRegionAvail().x;

                        if (ImGui::Button("Select surface", ImVec2((w - p) / 2.f, 0)))
                        {
                            restoreOriginalMesh();
                            viewer.data().clear_points();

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
                                        if (C(fid, 0) == 0 && C(fid, 1) == 1 && C(fid, 2) == 0)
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
                                                C.row(sfids[i]) << 0, 1, 0;
                                            }
                                        }
                                        viewer.data().set_colors(C);
                                        return true;
                                    }
                                    return false;
                                }
                                catch (const std::exception &exception)
                                {
                                    reportError("Select undesigned-domain surface", exception.what());
                                }
                                catch (...)
                                {
                                    reportError("Select undesigned-domain surface", "Unknown exception.");
                                }
                                return false;
                            };
                        }
                        ImGui::SameLine(0, p);
                        ImGui::SetNextItemWidth(80);
                        ImGui::InputDouble("Offset", &offset);

                        if (ImGui::Button("Set domain", ImVec2((w - p) / 2.f, 0)))
                        {
                            fixed_fids.clear();
                            offset_fids.clear();

                            Eigen::MatrixXd N_face;
                            igl::per_face_normals(V, F, N_face);

                            Eigen::MatrixXd N_vertexF;
                            Eigen::VectorXi nvf;
                            nvf.setZero(V.rows());
                            N_vertexF.setZero(V.rows(), 3);

                            Eigen::VectorXi usedv(V.rows());
                            usedv.setZero();
                            Eigen::MatrixXd offsetV;
                            Eigen::MatrixXi offsetF;
                            std::vector<Eigen::Vector3i> fs;
                            for (int i = 0; i < C.rows(); ++i)
                            {
                                if (C(i, 0) == 0 && C(i, 1) == 1 && C(i, 2) == 0)
                                {
                                    fs.push_back(F.row(i));
                                    fixed_fids.push_back(i);
                                    for (int j = 0; j < 3; ++j)
                                    {
                                        int cvindex = F(i, j);
                                        usedv(cvindex) = 1;
                                        N_vertexF.row(cvindex) += N_face.row(i);
                                        nvf(cvindex) += 1;
                                    }
                                }
                            }
                            if (fixed_fids.empty())
                            {
                                throw std::runtime_error("Select at least one surface before creating an undesigned domain.");
                            }
                            if (std::abs(offset) <= kEpsilon)
                            {
                                throw std::invalid_argument("Offset must be non-zero.");
                            }
                            offsetV.setZero(usedv.sum(), 3);
                            int vindex1 = 0;
                            for (int j = 0; j < usedv.size(); j++)
                            {
                                if (usedv(j) == 1)
                                {
                                    Eigen::Vector3d a = V.row(j);
                                    Eigen::Vector3d n1 = -1 * N_vertexF.row(j) / nvf(j);
                                    Eigen::Vector3d b = a + offset * n1;
                                    offsetV.row(vindex1) = b;
                                    usedv(j) = vindex1; // index projection
                                    vindex1++;
                                }
                            }
                            offsetF.setZero(fs.size(), 3);
                            for (int j = 0; j < fs.size(); j++)
                            {
                                for (int k = 0; k < 3; k++)
                                {
                                    offsetF(j, k) = usedv(fs[j](k));
                                }
                            }

                            MergeV = V;
                            MergeF = F;
                            MergeC = C;
                            MergeV.conservativeResize(V.rows() + offsetV.rows(), 3);
                            MergeV.block(V.rows(), 0, offsetV.rows(), 3) = offsetV;
                            MergeF.conservativeResize(F.rows() + offsetF.rows(), 3);
                            MergeF.block(F.rows(), 0, offsetF.rows(), 3) = offsetF;
                            MergeC.conservativeResize(F.rows() + offsetF.rows(), 3);
                            for (int i = F.rows(); i < MergeF.rows(); i++)
                            {
                                offset_fids.push_back(i);
                                for (int j = 0; j < 3; j++)
                                {
                                    MergeF(i, j) += V.rows();
                                }
                                MergeC.row(i) = Eigen::Vector3d(1, 1, 0);
                            }
                            viewer.data().clear();
                            viewer.data().set_mesh(MergeV, MergeF);
                            viewer.data().set_colors(MergeC);
                            viewer.callback_mouse_down = nullptr;
                        }
                        ImGui::SameLine(0, p);
                        if (ImGui::Button("Apply", ImVec2((w - p) / 2.f, 0)))
                        {
                            fixed_coors.clear();
                            fixed_indexes.clear();
                            viewer.data().clear_points();

                            const Eigen::MatrixXd &mNV = MergeV;
                            if (fixed_fids.empty() || fixed_fids.size() != offset_fids.size() || vox.rows() == 0)
                            {
                                throw std::runtime_error("Create an offset domain and construct the voxel grid before applying it.");
                            }

                            std::vector<int> base_fids;
                            std::vector<int> reference_fids;
                            base_fids.reserve(fixed_fids.size());
                            reference_fids.reserve(fixed_fids.size());
                            for (std::size_t i = 0; i < fixed_fids.size(); ++i)
                            {
                                double sabc1 = triangleArea(mNV(MergeF(fixed_fids[i], 0), 0), mNV(MergeF(fixed_fids[i], 0), 1), mNV(MergeF(fixed_fids[i], 0), 2),
                                                            mNV(MergeF(fixed_fids[i], 1), 0), mNV(MergeF(fixed_fids[i], 1), 1), mNV(MergeF(fixed_fids[i], 1), 2),
                                                            mNV(MergeF(fixed_fids[i], 2), 0), mNV(MergeF(fixed_fids[i], 2), 1), mNV(MergeF(fixed_fids[i], 2), 2));

                                double sabc2 = triangleArea(mNV(MergeF(offset_fids[i], 0), 0), mNV(MergeF(offset_fids[i], 0), 1), mNV(MergeF(offset_fids[i], 0), 2),
                                                            mNV(MergeF(offset_fids[i], 1), 0), mNV(MergeF(offset_fids[i], 1), 1), mNV(MergeF(offset_fids[i], 1), 2),
                                                            mNV(MergeF(offset_fids[i], 2), 0), mNV(MergeF(offset_fids[i], 2), 1), mNV(MergeF(offset_fids[i], 2), 2));
                                if (sabc1 > sabc2)
                                {
                                    base_fids.push_back(fixed_fids[i]);
                                    reference_fids.push_back(offset_fids[i]);
                                }
                                else
                                {
                                    base_fids.push_back(offset_fids[i]);
                                    reference_fids.push_back(fixed_fids[i]);
                                }
                            }

                            Eigen::VectorXi isSelected;
                            isSelected.setZero((nel[0]) * (nel[1]) * (nel[2]));
    #pragma omp parallel for
                            for (int z = 0; z < nel[2]; z++)
                            {
                                for (int y = 0; y < nel[1]; y++)
                                {
                                    for (int x = 0; x < nel[0]; x++)
                                    {
                                        double px = min(0) + (double)(x + 0.5) / (double)nel[0] * range(0);
                                        double py = min(1) + (double)(y + 0.5) / (double)nel[1] * range(1);
                                        double pz = min(2) + (double)(z + 0.5) / (double)nel[2] * range(2);

                                        for (int i = 0; i < base_fids.size(); i++)
                                        {
                                            double x1 = mNV(MergeF(base_fids[i], 0), 0);
                                            double y1 = mNV(MergeF(base_fids[i], 0), 1);
                                            double z1 = mNV(MergeF(base_fids[i], 0), 2);
                                            double x2 = mNV(MergeF(base_fids[i], 1), 0);
                                            double y2 = mNV(MergeF(base_fids[i], 1), 1);
                                            double z2 = mNV(MergeF(base_fids[i], 1), 2);
                                            double x3 = mNV(MergeF(base_fids[i], 2), 0);
                                            double y3 = mNV(MergeF(base_fids[i], 2), 1);
                                            double z3 = mNV(MergeF(base_fids[i], 2), 2);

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
                                                Eigen::Vector3d p1(px, py, pz);
                                                Eigen::Vector3d q(qx, qy, qz);
                                                Eigen::Vector3d t2 = mNV.row(MergeF(reference_fids[i], 0));
                                                const Eigen::Vector3d a1 = q - p1;
                                                const Eigen::Vector3d a2 = t2 - p1;
                                                const double normProduct = a1.norm() * a2.norm();
                                                if (normProduct > kEpsilon && a1.dot(a2) / normProduct < 0.0)
                                                {
                                                    int vindex = x + nel[0] * (y + nel[1] * z);
                                                    if (vox[vindex] == 1)
                                                    {
                                                        isSelected[x + (nel[0]) * (y + (nel[1]) * z)] = 1;
                                                        break;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            viewer.data().clear();
                            C = Eigen::MatrixXd::Constant(F.rows(), 3, 1);
                            viewer.data().set_mesh(V, F);
                            viewer.data().set_colors(C);
                            std::vector<Eigen::Vector3d> fixedDisplayPoints;
                            fixedDisplayPoints.reserve(static_cast<std::size_t>(isSelected.sum()));
                            for (int z = 0; z < nel[2]; z++)
                            {
                                for (int y = 0; y < nel[1]; y++)
                                {
                                    for (int x = 0; x < nel[0]; x++)
                                    {
                                        if (isSelected[x + (nel[0]) * (y + (nel[1]) * z)] == 1)
                                        {
                                            int vindex = x + nel[0] * (y + nel[1] * z);
                                            fixed_coors.push_back(Eigen::Vector3i(x, y, z));
                                            fixed_indexes.push_back(vindex);

                                            fixedDisplayPoints.emplace_back(
                                                min(0) + (x + 0.5) / nel[0] * range(0),
                                                min(1) + (y + 0.5) / nel[1] * range(1),
                                                min(2) + (z + 0.5) / nel[2] * range(2));
                                        }
                                    }
                                }
                            }
                            if (!fixedDisplayPoints.empty())
                            {
                                viewer.data().add_points(
                                    toPointMatrix(fixedDisplayPoints),
                                    Eigen::RowVector3d(1.0, 1.0, 0.0));
                            }
                            std::string a1 = ">>> " + std::to_string(fixed_coors.size()) + " undesigned elements are selected \n";
                            appendTask(a1);
                            fixed_coors_list.push_back(fixed_coors);
                        }

                        if (ImGui::Button("Reset", ImVec2((w - p) / 2.f, 0)))
                        {
                            fixed_coors_list.clear();
                            fixed_fids.clear();
                            offset_fids.clear();
                            fixed_coors.clear();
                            fixed_indexes.clear();
                            restoreOriginalMesh();
                            offset = 0;
                            viewer.callback_mouse_down = nullptr;
                        }
                        ImGui::SameLine(0, p);

                        if (ImGui::Button("Save fixed ids", ImVec2((w - p) / 2.f, 0)))
                        {
                            Eigen::VectorXi sindex;
                            sindex.setZero(fixed_indexes.size());
                            for (int i = 0; i < sindex.rows(); i++)
                            {
                                sindex(i) = fixed_indexes[i];
                            }
                            std::string fname = igl::file_dialog_save();
                            if (fname.length() != 0)
                            {
                                elib::writeCSV(fname, sindex);
                            }
                        }
                    }
}
}
