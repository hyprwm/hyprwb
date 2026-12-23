#include "Paths.hpp"
#include "Logger.hpp"

#include <cstdlib>
#include <ranges>
#include <vector>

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

// the directories in a list like $PATH, or the fallback if it's not set
static std::vector<std::filesystem::path> dirs(const char* name, std::string_view fallback) {
    const auto                         VALUE = env(name);
    const auto                         LIST  = VALUE ? VALUE->string() : std::string{fallback};
    std::vector<std::filesystem::path> out;

    for (const auto DIR : std::views::split(std::string_view{LIST}, ':')) {
        if (!DIR.empty())
            out.emplace_back(std::string_view{DIR});
    }

    return out;
}

std::optional<std::filesystem::path> Paths::data(const std::filesystem::path& name) {
    for (const auto& dir : dirs("XDG_DATA_DIRS", "/usr/local/share:/usr/share")) {
        std::error_code ec;
        if (std::filesystem::is_regular_file(dir / name, ec))
            return dir / name;
    }

    return std::nullopt;
}

std::optional<std::filesystem::path> Paths::executable(std::string_view name) {
    for (const auto& dir : dirs("PATH", "/usr/local/bin:/usr/bin:/bin")) {
        std::error_code ec;
        const auto      STATUS = std::filesystem::status(dir / name, ec);

        if (ec || !std::filesystem::is_regular_file(STATUS))
            continue;

        if ((STATUS.permissions() & std::filesystem::perms::others_exec) == std::filesystem::perms::none &&
            (STATUS.permissions() & std::filesystem::perms::owner_exec) == std::filesystem::perms::none)
            continue;

        return dir / name;
    }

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
