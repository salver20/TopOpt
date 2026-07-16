#include "app/TopOptApplication.h"

#include "geometry/GeometryUtils.h"
#include "viewer/ViewerUtils.h"
#include "voxelization.h"
#include "write_csv.h"

#include <igl/opengl/glfw/imgui/ImGuiHelpers.h>
#include <imgui.h>

#include <string>

namespace topopt
{
void TopOptApplication::drawGridSection(float p, float w)
{
    (void)w;
    ImGui::InputInt3("Nel-XYZ", nel);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("For the convergence of multigrid solver, please set as the number of elements as multiples of 8");

    if (ImGui::Button("Construct grid", ImVec2(-1, 0)))
    {
        if (hasValidGridDimensions(nel) && V.rows() > 0)
        {
            getGrid(nel[0], nel[1], nel[2], V, v1, v2);
            viewer.data().add_edges(v1, v2, Eigen::RowVector3d(0, 0, 0));
            gridOn = true;
            meshVoxelize(V, F, Eigen::Vector3i(nel[0], nel[1], nel[2]), vox);

            coarse_grid.setZero(3, 3);
            for (int i = 1; i < 4; i++)
            {
                for (int j = 0; j < 3; j++)
                {
                    coarse_grid(i - 1, j) = nel[j] / (1 << i);
                }
            }
            std::string a1 = ">>> The model is discretized into " +
                             std::to_string(nel[0]) + "*" + std::to_string(nel[1]) + "*" + std::to_string(nel[2]) +
                             "(" + std::to_string(vox.rows()) + ") " + "hexahedral elements \n";
            appendTask(a1);
        }
        else
        {
            ImGui::OpenPopup("Invalid grid");
        }
    }

    ImGui::SetNextWindowSize(ImVec2(240, 0), ImGuiCond_FirstUseEver);
    if (ImGui::BeginPopupModal("Invalid grid", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextWrapped("Input a file before construct grid. Check the number of elements");
        ImGui::SetCursorPosX(80);
        if (ImGui::Button("Close", ImVec2(80, 0)))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    ImGui::SetNextItemWidth(100);

    if (ImGui::Checkbox("Show grid", &showGrid))
    {
        if (showGrid)
        {
            if (gridOn == false)
            {
                viewer.data().add_edges(v1, v2, Eigen::RowVector3d(0, 0, 0));
                gridOn = true;
            }
        }
        else
        {
            viewer.data().clear_edges();
            gridOn = false;
        }
        drawAxis(viewer, range);
    }

    ImGui::SameLine(0, 30);
    ImGui::SetNextItemWidth(100);

    if (ImGui::Checkbox("Show voxel", &showVoxel))
    {
        if (showVoxel && vox.rows() > 0)
        {
            viewer.data().clear_points();
            Eigen::MatrixXd pps;
            pps.setZero(vox.sum(), 3);
            int pindex = 0;
            for (int z = 0; z < nel[2]; z++)
            {
                for (int y = 0; y < nel[1]; y++)
                {
                    for (int x = 0; x < nel[0]; x++)
                    {
                        if (vox(x + nel[0] * (y + nel[1] * z)))
                        {
                            Eigen::Vector3d p1(min(0) + (double)(x + 0.5) / (double)nel[0] * range(0), min(1) + (double)(y + 0.5) / (double)nel[1] * range(1), min(2) + (double)(z + 0.5) / (double)nel[2] * range(2));
                            pps.row(pindex++) = p1;
                        }
                    }
                }
            }
            viewer.data().add_points(pps, Eigen::RowVector3d(0, 0, 0));
            viewer.data().show_faces = false;
        }
        else
        {
            viewer.data().clear_points();
            viewer.data().show_faces = true;
        }
    }

    if (ImGui::Button("Save voxel", ImVec2(-1, 0)))
    {

        std::string fname = igl::file_dialog_save();
        if (fname.length() != 0)
        {
            elib::writeCSV(fname, vox);
        }
    }


}
}
