#pragma once

#include <filesystem>
#include <optional>

namespace Paths {
    // where the usage is kept, $XDG_STATE_HOME/hyprwb/usage
    std::optional<std::filesystem::path> usage();
}
