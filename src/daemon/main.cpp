#include "Daemon.hpp"

#include "../common/Logger.hpp"
#include "../common/Paths.hpp"

#include <hyprutils/cli/ArgumentParser.hpp>
#include <hyprutils/os/ProcLock.hpp>

#include <format>
#include <print>

using namespace Hyprutils::CLI;
using namespace Hyprutils::OS;

constexpr int DEFAULT_IDLE_TIMEOUT = 300;

static bool   registerOptions(CArgumentParser& parser) {
    return parser.registerStringOption("store", "s", "Where to keep the usage, default $XDG_STATE_HOME/hyprwb/usage") &&
        parser.registerStringOption("settings", "", "Where to keep the settings, default $XDG_STATE_HOME/hyprwb/settings") &&
        parser.registerIntOption("idle-timeout", "t", std::format("Seconds without input until you're away, default {}", DEFAULT_IDLE_TIMEOUT)) &&
        parser.registerBoolOption("verbose", "", "Enable more logging") && parser.registerBoolOption("help", "h", "Show the help menu");
}

static const char* procLockError(CProcLock::eProcLockObtainingError error) {
    switch (error) {
        case CProcLock::eProcLockObtainingError::ALREADY_TAKEN: return "the lock is already taken by this process";
        case CProcLock::eProcLockObtainingError::NO_ENVIRONMENT: return "XDG_RUNTIME_DIR is unset";
        case CProcLock::eProcLockObtainingError::ALREADY_RUNNING: return "hyprwbd is already running";
        case CProcLock::eProcLockObtainingError::PERMISSIONS_INSUFFICIENT: return "no permissions for the runtime lock";
        case CProcLock::eProcLockObtainingError::UNKNOWN: break;
    }

    return "unknown error";
}

int main(int argc, const char** argv) {
    CArgumentParser parser({argv, sc<size_t>(argc)});

    g_logger->setLogLevel(LOG_DEBUG);

    if (!registerOptions(parser)) {
        g_logger->log(LOG_CRIT, "Failed registering arguments");
        return 1;
    }

    if (const auto RET = parser.parse(); !RET) {
        g_logger->log(LOG_ERR, "Failed parsing arguments: {}", RET.error());
        return 1;
    }

    if (parser.getBool("help").value_or(false)) {
        std::println("{}", parser.getDescription(std::format("hyprwbd v{}", HYPRWB_VERSION)));
        return 0;
    }

    if (parser.getBool("verbose").value_or(false))
        g_logger->setLogLevel(LOG_TRACE);

    const auto IDLE_TIMEOUT = parser.getInt("idle-timeout").value_or(DEFAULT_IDLE_TIMEOUT);
    if (IDLE_TIMEOUT <= 0) {
        g_logger->log(LOG_ERR, "The idle timeout has to be more than 0 seconds");
        return 1;
    }

    const auto PATH     = [](std::string_view path) { return std::filesystem::path{path}; };
    const auto STORE    = parser.getString("store").transform(PATH).or_else(Paths::usage);
    const auto SETTINGS = parser.getString("settings").transform(PATH).or_else(Paths::settings);

    if (!STORE || !SETTINGS) {
        g_logger->log(LOG_ERR, "Nowhere to keep the usage, neither XDG_STATE_HOME nor HOME are set");
        return 1;
    }

    // screen time is the user's, not the session's, so there's one of us per user
    CProcLock lock{"hyprwbd", {}};
    if (const auto RET = lock.obtain(CProcLock::eProcLockFlags::EXCLUSIVE); !RET) {
        g_logger->log(LOG_ERR, "Can't start: {}", procLockError(RET.error()));
        return 1;
    }

    return CDaemon{{.idleTimeout = std::chrono::seconds{IDLE_TIMEOUT}, .store = *STORE, .settings = *SETTINGS}}.run();
}
