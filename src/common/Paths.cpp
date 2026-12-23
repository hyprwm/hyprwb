#include "Paths.hpp"

#include <cstdlib>

static std::optional<std::filesystem::path> env(const char* name) {
    const auto VALUE = getenv(name);
    if (!VALUE || VALUE[0] == '\0')
        return std::nullopt;

    return std::filesystem::path{VALUE};
}

std::optional<std::filesystem::path> Paths::usage() {
    if (const auto STATE = env("XDG_STATE_HOME"))
        return *STATE / "hyprwb" / "usage";

    if (const auto HOME = env("HOME"))
        return *HOME / ".local" / "state" / "hyprwb" / "usage";

    return std::nullopt;
}

std::optional<std::filesystem::path> Paths::socket() {
    if (const auto RUNTIME = env("XDG_RUNTIME_DIR"))
        return *RUNTIME / "hyprwb" / ".socket.sock";

    return std::nullopt;
}
