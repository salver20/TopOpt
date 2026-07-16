#include "app/TopOptApplication.h"

#include <imgui.h>

namespace topopt
{
void TopOptApplication::drawBoundaryPanel()
{
    if (ImGui::CollapsingHeader(
            "Boundary conditions set up",
            ImGuiTreeNodeFlags_DefaultOpen))
    {
        const float padding = ImGui::GetStyle().FramePadding.x;
        const float width = ImGui::GetContentRegionAvail().x;
        drawGridSection(padding, width);
        drawSupportSection(padding, width);
        drawLoadSection(padding, width);
    }
}
}
