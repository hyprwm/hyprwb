#include "App.hpp"

#include "../common/Logger.hpp"

#include <hyprutils/cli/ArgumentParser.hpp>

#include <array>
#include <format>
#include <optional>
#include <print>
#include <string_view>

using namespace Hyprutils::CLI;

static bool registerOptions(CArgumentParser& parser) {
    return parser.registerStringOption("view", "", "Start in a view: day, week or reminders") && parser.registerBoolOption("verbose", "", "Enable more logging") &&
        parser.registerBoolOption("help", "h", "Show the help menu");
}

// in the order of eView
constexpr std::array<std::string_view, 3> VIEW_NAMES = {"day", "week", "reminders"};

static std::optional<eView>               viewNamed(std::string_view name) {
    for (size_t i = 0; i < VIEW_NAMES.size(); ++i) {
        if (VIEW_NAMES[i] == name)
            return sc<eView>(i);
    }

    return std::nullopt;
}

int main(int argc, const char** argv) {
    CArgumentParser parser({argv, sc<size_t>(argc)});

    g_logger->setLogLevel(LOG_WARN);

    if (!registerOptions(parser)) {
        g_logger->log(LOG_CRIT, "Failed registering arguments");
        return 1;
    }

    if (const auto RET = parser.parse(); !RET) {
        g_logger->log(LOG_ERR, "Failed parsing arguments: {}", RET.error());
        return 1;
    }

    if (parser.getBool("help").value_or(false)) {
        std::println("{}", parser.getDescription(std::format("hyprwb v{}", HYPRWB_VERSION)));
        return 0;
    }

    if (parser.getBool("verbose").value_or(false))
        g_logger->setLogLevel(LOG_TRACE);

    const auto NAME = parser.getString("view").value_or("day");
    const auto VIEW = viewNamed(NAME);

    if (!VIEW) {
        g_logger->log(LOG_ERR, "There's no view named {}, it can be day, week or reminders", NAME);
        return 1;
    }

    return CApp{*VIEW}.run();
}
