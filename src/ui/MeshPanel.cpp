#include "app/TopOptApplication.h"

#include "geometry/GeometryUtils.h"
#include "viewer/ViewerUtils.h"

#include <OpenMesh/Core/IO/MeshIO.hh>
#include <igl/per_face_normals.h>
#include <igl/read_triangle_mesh.h>
#include <imgui.h>

#include <cmath>
#include <exception>
#include <stdexcept>
#include <utility>

namespace topopt
{
void TopOptApplication::drawMeshPanel()
{
    if (ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen))
    {
        float w = ImGui::GetContentRegionAvail().x;
        float p = ImGui::GetStyle().FramePadding.x;

        if (ImGui::Button("Load##Mesh", ImVec2((w - p) / 2.f, 0)))
        {
            try
            {
                const std::string fileName = igl::file_dialog_open();
                if (!fileName.empty())
                {
                    Eigen::MatrixXd loadedVertices;
                    Eigen::MatrixXi loadedFaces;
                    MyMesh loadedMesh;

                    const bool geometryLoaded = igl::read_triangle_mesh(fileName, loadedVertices, loadedFaces);
                    const bool topologyLoaded = OpenMesh::IO::read_mesh(loadedMesh, fileName);
                    const bool mappingIsValid =
                        geometryLoaded && topologyLoaded &&
                        loadedVertices.cols() == 3 && loadedFaces.cols() == 3 &&
                        static_cast<Eigen::Index>(loadedMesh.n_faces()) == loadedFaces.rows();

                    if (!mappingIsValid)
                    {
                        ImGui::OpenPopup("Invalid input");
                    }
                    else
                    {
                        V = std::move(loadedVertices);
                        F = std::move(loadedFaces);
                        mesh = std::move(loadedMesh);

                        const Eigen::Vector3d originalMaximum = V.colwise().maxCoeff();
                        const Eigen::Vector3d originalMinimum = V.colwise().minCoeff();
                        const Eigen::Vector3d center = (originalMaximum + originalMinimum) * 0.5;
                        V.rowwise() -= center.transpose();

                        max = V.colwise().maxCoeff();
                        min = V.colwise().minCoeff();
                        range = max - min;
                        NV = V;
                        igl::per_face_normals(V, F, face_normals);
                        min_text = formatVector3(min);
                        max_text = formatVector3(max);
                        range_text = formatVector3(range);

                        // Reset all mesh-dependent state to avoid stale indices after reloading.
                        vox.resize(0);
                        density.resize(0);
                        v1.resize(0, 3);
                        v2.resize(0, 3);
                        gridOn = false;
                        support_fids.clear();
                        support_coors.clear();
                        support_indexes.clear();
                        coarse_support_coors.clear();
                        load_fids.clear();
                        load_coors.clear();
                        load_indexes.clear();
                        fixed_fids.clear();
                        fixed_coors.clear();
                        fixed_coors_list.clear();
                        fixed_indexes.clear();
                        offset_fids.clear();
                        viewer.callback_mouse_down = nullptr;

                        C = Eigen::MatrixXd::Constant(F.rows(), 3, 1.0);
                        viewer.data().clear();
                        viewer.data().set_mesh(V, F);
                        viewer.data().set_colors(C);
                        viewer.data().show_lines = true;
                        viewer.core().align_camera_center(V, F);
                        drawAxis(viewer, range);

                        if ((range.array() >= 10.0).all())
                        {
                            nel[0] = static_cast<int>(8.0 * std::round(range.x() / 8.0));
                            nel[1] = static_cast<int>(8.0 * std::round(range.y() / 8.0));
                            nel[2] = static_cast<int>(8.0 * std::round(range.z() / 8.0));
                        }
                        appendTask(">>> Open mesh in " + fileName + "\n");
                    }
                }
            }
            catch (const std::exception &exception)
            {
                reportError("Load mesh", exception.what());
            }
            catch (...)
            {
                reportError("Load mesh", "Unknown exception.");
            }
        }

        ImGui::SetNextWindowSize(ImVec2(240, 0), ImGuiCond_FirstUseEver);
        if (ImGui::BeginPopupModal("Invalid input", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextWrapped("Unable to load a triangular OBJ, STL, or OFF mesh.");
            ImGui::SetCursorPosX(80);
            if (ImGui::Button("Close", ImVec2(80, 0)))
                ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        ImGui::SameLine(0, p);
        if (ImGui::Button("Save##Mesh", ImVec2((w - p) / 2.f, 0)))
        {
            try
            {
                if (V.rows() == 0 || F.rows() == 0)
                {
                    throw std::runtime_error("No mesh is available to save.");
                }
                viewer.open_dialog_save_mesh();
            }
            catch (const std::exception &exception)
            {
                reportError("Save mesh", exception.what());
            }
        }
    }
}

void TopOptApplication::drawModelInformationPanel()
{
    if (ImGui::CollapsingHeader("Model information", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Text("Min:  %s", min_text.c_str());
        ImGui::Text("Max:  %s", max_text.c_str());
        ImGui::Text("Size: %s", range_text.c_str());
    }
}
}
