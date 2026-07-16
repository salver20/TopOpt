#include "platform/CompatibleImGuiPlugin.h"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>

namespace topopt
{
bool CompatibleImGuiPlugin::mouse_move(int mouseX, int mouseY)
{
    if (viewer == nullptr || viewer->window == nullptr ||
        ImGui::GetCurrentContext() == nullptr)
    {
        return false;
    }

    double cursorX = 0.0;
    double cursorY = 0.0;
    glfwGetCursorPos(viewer->window, &cursorX, &cursorY);
    ImGui_ImplGlfw_CursorPosCallback(viewer->window, cursorX, cursorY);

    if (ImGui::GetIO().WantCaptureMouse)
    {
        return true;
    }

    for (auto *widget : widgets)
    {
        if (widget != nullptr && widget->mouse_move(mouseX, mouseY))
        {
            return true;
        }
    }
    return false;
}

bool CompatibleImGuiPlugin::mouse_up(int button, int modifiers)
{
    if (viewer == nullptr || viewer->window == nullptr ||
        ImGui::GetCurrentContext() == nullptr)
    {
        return false;
    }

    ImGui_ImplGlfw_MouseButtonCallback(
        viewer->window, button, GLFW_RELEASE, modifiers);

    for (auto *widget : widgets)
    {
        if (widget != nullptr)
        {
            widget->mouse_up(button, modifiers);
        }
    }

    // Do not capture release events; libigl must also finish its interaction state.
    return false;
}

bool CompatibleImGuiPlugin::key_pressed(unsigned int codepoint, int modifiers)
{
    if (viewer == nullptr || viewer->window == nullptr ||
        ImGui::GetCurrentContext() == nullptr)
    {
        return false;
    }

    // libigl 2.6 passes nullptr here. Newer ImGui GLFW backends require
    // the real window in order to resolve backend/context data correctly.
    ImGui_ImplGlfw_CharCallback(viewer->window, codepoint);

    if (ImGui::GetIO().WantCaptureKeyboard)
    {
        return true;
    }

    for (auto *widget : widgets)
    {
        if (widget != nullptr && widget->key_pressed(codepoint, modifiers))
        {
            return true;
        }
    }
    return false;
}
}
