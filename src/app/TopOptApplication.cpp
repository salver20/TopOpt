#include "app/TopOptApplication.h"

#include "geometry/GeometryUtils.h"
#include "ui/UiLayout.h"
#include "viewer/ViewerUtils.h"

#include <imgui.h>
#include <algorithm>
#include <cstdlib>
#include <exception>
#include <iostream>

namespace topopt
{
TopOptApplication::TopOptApplication()
    : min_text(formatVector3(min)),
      max_text(formatVector3(max)),
      range_text(formatVector3(range))
{
    imguiPlugin.widgets.push_back(&menu);
    viewer.plugins.push_back(&imguiPlugin);
    configureCallbacks();
}

int TopOptApplication::run()
{
    viewer.launch();
    return EXIT_SUCCESS;
}

void TopOptApplication::configureCallbacks()
{
    menu.callback_draw_viewer_menu = [this]() { drawViewerMenu(); };
    menu.callback_draw_custom_window = [this]() { drawDesignerWindow(); };
}

void TopOptApplication::appendTask(const std::string &message)
{
    constexpr std::size_t maximumLogSize = 32768U;
    current_task += message;
    if (current_task.size() > maximumLogSize)
    {
        const std::size_t eraseThrough =
            current_task.find('\n', current_task.size() - maximumLogSize);
        current_task.erase(
            0,
            eraseThrough == std::string::npos
                ? current_task.size() - maximumLogSize
                : eraseThrough + 1U);
    }
}

void TopOptApplication::reportError(
    const std::string &context,
    const std::string &message)
{
    ui_error = context + ": " + message;
    appendTask(">>> ERROR: " + ui_error + "\n");
    std::cerr << ui_error << std::endl;
}

void TopOptApplication::restoreOriginalMesh()
{
    if (V.rows() == 0 || F.rows() == 0)
    {
        return;
    }

    const bool restoreGrid = gridOn && v1.rows() > 0 && v2.rows() == v1.rows();
    viewer.data().clear();
    viewer.data().set_mesh(V, F);
    C = Eigen::MatrixXd::Constant(F.rows(), 3, 1.0);
    viewer.data().set_colors(C);
    viewer.data().show_faces = true;
    viewer.data().show_lines = true;
    if (restoreGrid)
    {
        viewer.data().add_edges(v1, v2, Eigen::RowVector3d(0, 0, 0));
    }
    drawAxis(viewer, range);
}

void TopOptApplication::drawViewerMenu()
{
    const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    const float sidebarWidth =
        calculateSidebarWidth(displaySize.x, menu.menu_scaling());
    ImGui::SetWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetWindowSize(
        ImVec2(sidebarWidth, std::max(1.0f, displaySize.y)),
        ImGuiCond_Always);

    try
    {
        menu.draw_viewer_menu();
        ImGui::Separator();
        ImGui::TextUnformatted("Task log");
        ImGui::BeginChild(
            "TaskLog",
            ImVec2(0.0f, 140.0f * menu.menu_scaling()),
            true);
        ImGui::TextWrapped(
            "%s",
            current_task.empty() ? "No operation yet." : current_task.c_str());
        ImGui::EndChild();
    }
    catch (const std::exception &exception)
    {
        reportError("Viewer menu", exception.what());
    }
    catch (...)
    {
        reportError("Viewer menu", "Unknown exception.");
    }
}

void TopOptApplication::drawDesignerWindow()
{
    const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    const float sidebarWidth =
        calculateSidebarWidth(displaySize.x, menu.menu_scaling());
    ImGui::SetNextWindowPos(
        ImVec2(std::max(0.0f, displaySize.x - sidebarWidth), 0.0f),
        ImGuiCond_Always);
    ImGui::SetNextWindowSize(
        ImVec2(sidebarWidth, std::max(1.0f, displaySize.y)),
        ImGuiCond_Always);
    ImGui::Begin(
        "Designer",
        nullptr,
        ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse);

    try
    {
        if (!ui_error.empty())
        {
            ImGui::TextWrapped("Error: %s", ui_error.c_str());
            if (ImGui::Button("Dismiss error", ImVec2(-1.0f, 0.0f)))
            {
                ui_error.clear();
            }
            ImGui::Separator();
        }

        drawMeshPanel();
        drawModelInformationPanel();
        drawBoundaryPanel();
        drawUndesignedDomainPanel();
        drawOptimizationPanel();
    }
    catch (const std::exception &exception)
    {
        reportError("Designer menu", exception.what());
    }
    catch (...)
    {
        reportError("Designer menu", "Unknown exception.");
    }

    ImGui::End();
}
}
