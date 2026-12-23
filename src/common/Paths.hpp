#pragma once

#include <filesystem>
#include <optional>
#include <string_view>

namespace Paths {
    // where the usage is kept, $XDG_STATE_HOME/hyprwb/usage
    std::optional<std::filesystem::path> usage();

    // where the settings are kept, $XDG_STATE_HOME/hyprwb/settings
    std::optional<std::filesystem::path> settings();

    // where hyprwbd listens, $XDG_RUNTIME_DIR/hyprwb/.socket.sock
    std::optional<std::filesystem::path> socket();

    // the first file of this name in $XDG_DATA_DIRS, e.g. sounds/freedesktop/stereo/bell.oga
    std::optional<std::filesystem::path> data(const std::filesystem::path& name);

    // a program of this name in $PATH
    std::optional<std::filesystem::path> executable(std::string_view name);

    // makes the directory a file goes in, logs if it can't
    void createParent(const std::filesystem::path& file);
}
