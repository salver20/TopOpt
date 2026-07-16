#include "ui/UiLayout.h"

#include <algorithm>

namespace topopt
{
float calculateSidebarWidth(float displayWidth, float scaling)
{
    const float safeScaling = std::max(0.5f, scaling);
    const float minimumWidth = 180.0f * safeScaling;
    const float maximumWidth = 340.0f * safeScaling;
    const float preferredWidth = displayWidth * 0.20f;
    const float centerReserve = 300.0f * safeScaling;

    float width = std::max(minimumWidth, std::min(preferredWidth, maximumWidth));
    if (displayWidth > centerReserve)
    {
        width = std::min(width, (displayWidth - centerReserve) * 0.5f);
    }
    width = std::min(width, displayWidth * 0.48f);
    return std::max(1.0f, width);
}
}
