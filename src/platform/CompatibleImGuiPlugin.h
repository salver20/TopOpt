#pragma once

#include <igl/opengl/glfw/imgui/ImGuiPlugin.h>

namespace topopt
{
class CompatibleImGuiPlugin final
    : public igl::opengl::glfw::imgui::ImGuiPlugin
{
public:
    bool mouse_move(int mouseX, int mouseY) override;
    bool mouse_up(int button, int modifiers) override;
    bool key_pressed(unsigned int codepoint, int modifiers) override;
};
}
