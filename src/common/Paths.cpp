#include "Paths.hpp"
#include "Logger.hpp"

#include <cstdlib>

static std::optional<std::filesystem::path> env(const char* name) {
    const auto VALUE = getenv(name);
    if (!VALUE || VALUE[0] == '\0')
        return std::nullopt;

    return std::filesystem::path{VALUE};
}

static std::optional<std::filesystem::path> stateDir() {
    if (const auto STATE = env("XDG_STATE_HOME"))
        return *STATE / "hyprwb";

    if (const auto HOME = env("HOME"))
        return *HOME / ".local" / "state" / "hyprwb";

    return std::nullopt;
}

std::optional<std::filesystem::path> Paths::usage() {
    return stateDir().transform([](const auto& dir) { return dir / "usage"; });
}

std::optional<std::filesystem::path> Paths::settings() {
    return stateDir().transform([](const auto& dir) { return dir / "settings"; });
}

std::optional<std::filesystem::path> Paths::socket() {
    if (const auto RUNTIME = env("XDG_RUNTIME_DIR"))
        return *RUNTIME / "hyprwb" / ".socket.sock";

    return std::nullopt;
}

void Paths::createParent(const std::filesystem::path& file) {
    // a bare file name is in the current directory
    const auto PARENT = file.parent_path();
    if (PARENT.empty())
        return;

    std::error_code ec;
    std::filesystem::create_directories(PARENT, ec);

    if (ec)
        g_logger->log(LOG_ERR, "Couldn't create {}: {}", PARENT.string(), ec.message());
}
