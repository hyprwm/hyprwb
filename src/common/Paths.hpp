#pragma once

#include <filesystem>
#include <optional>

namespace Paths {
    // where the usage is kept, $XDG_STATE_HOME/hyprwb/usage
    std::optional<std::filesystem::path> usage();

    // where the settings are kept, $XDG_STATE_HOME/hyprwb/settings
    std::optional<std::filesystem::path> settings();

    // where hyprwbd listens, $XDG_RUNTIME_DIR/hyprwb/.socket.sock
    std::optional<std::filesystem::path> socket();

    // makes the directory a file goes in, logs if it can't
    void createParent(const std::filesystem::path& file);
}
