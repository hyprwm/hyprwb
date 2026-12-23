#pragma once

#include <hyprutils/math/Vector2D.hpp>

namespace Layout {
    constexpr Hyprutils::Math::Vector2D WINDOW_SIZE     = {560, 600};
    constexpr Hyprutils::Math::Vector2D MIN_WINDOW_SIZE = {400, 520};

    // around everything
    constexpr double MARGIN = 20;
    // between the parts
    constexpr double GAP       = 16;
    constexpr double SMALL_GAP = 6;

    constexpr double TOP_BAR_HEIGHT = 30;
    constexpr double NAV_WIDTH      = 36;

    constexpr double CHART_HEIGHT = 180;
    constexpr double BAR_ROUNDING = 4;
}
