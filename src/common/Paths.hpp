#pragma once

#include <filesystem>
#include <optional>

namespace Paths {
    // where the usage is kept, $XDG_STATE_HOME/hyprwb/usage
    std::optional<std::filesystem::path> usage();

    // where hyprwbd listens, $XDG_RUNTIME_DIR/hyprwb/.socket.sock
    std::optional<std::filesystem::path> socket();
}
