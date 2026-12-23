#include "Notifier.hpp"

#include "../common/Logger.hpp"
#include "../common/Paths.hpp"
#include "../common/Usage.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprutils/os/Process.hpp>

#include <algorithm>
#include <cerrno>
#include <fcntl.h>
#include <format>
#include <ranges>
#include <unistd.h>

using namespace Hyprtoolkit;
using namespace Hyprutils::OS;

constexpr const char* ICON   = "preferences-system-time";
constexpr const char* SNOOZE = "snooze";

struct SText {
    std::string title, body;
};

static SText textFor(eReminderKind kind, const SReminderSettings& settings) {
    switch (kind) {
        case REMINDER_BREAK: return {"Time for a break", std::format("Step away from your computer for {}.", Reminders::describe(settings.duration))};
        case REMINDER_EYES: return {"Rest your eyes", std::format("Look at something far away for {}.", Reminders::describe(settings.duration))};
    }

    return {};
}

CNotifier::CNotifier(const SP<IBackend>& backend) : m_backend(backend), m_notifySend(Paths::executable("notify-send")) {
    if (!m_notifySend)
        g_logger->log(LOG_WARN, "There's no notify-send, reminders can't be shown");
}

CNotifier::~CNotifier() {
    const auto BACKEND = m_backend.lock();

    for (const auto& shown : m_shown) {
        if (BACKEND)
            BACKEND->removeFd(shown->out.get());
    }
}

bool CNotifier::available() const {
    return m_notifySend.has_value();
}

void CNotifier::notify(eReminderKind kind, const SReminderSettings& settings, std::function<void()>&& onSnooze) {
    if (!m_notifySend)
        return;

    const auto TEXT = textFor(kind, settings);

    // the id first, then the action the user picks, if any
    std::vector<std::string> args = {"-a", "hyprwb", "-i", ICON, "-u", "normal", "-p", "-A", std::format("{}=Snooze {}", SNOOZE, Reminders::describe(Reminders::snooze(kind)))};

    if (const auto LAST = m_lastIds[kind]) {
        args.emplace_back("-r");
        args.emplace_back(std::to_string(*LAST));
    }

    args.emplace_back(TEXT.title);
    args.emplace_back(TEXT.body);

    int fds[2] = {-1, -1};
    if (pipe2(fds, O_CLOEXEC) != 0) {
        g_logger->log(LOG_ERR, "Couldn't make a pipe for notify-send");
        return;
    }

    CFileDescriptor read{fds[0]}, write{fds[1]};

    CProcess        process{m_notifySend->string(), args};
    process.setStdoutFD(write.get());

    if (!process.runAsync()) {
        g_logger->log(LOG_ERR, "Couldn't start notify-send");
        return;
    }

    auto shown = makeShared<SShown>(SShown{.out = std::move(read), .output = {}, .kind = kind, .onSnooze = std::move(onSnooze)});
    m_shown.emplace_back(shown);

    m_backend->addFd(shown->out.get(), [this, weak = WP<SShown>{shown}] {
        if (const auto SHOWN = weak.lock())
            onReadable(SHOWN);
    });
}

void CNotifier::onReadable(const SP<SShown>& shown) {
    std::array<char, 256> buffer = {};
    const auto            READ   = read(shown->out.get(), buffer.data(), buffer.size());

    if (READ > 0) {
        shown->output.append(buffer.data(), READ);

        // as soon as it's known, the next one replaces this one
        if (const auto OUTPUT = parseOutput(shown->output); OUTPUT.id)
            m_lastIds[shown->kind] = OUTPUT.id;

        return;
    }

    if (READ < 0 && errno == EINTR)
        return;

    // it's gone, closed or answered
    m_backend->removeFd(shown->out.get());
    std::erase(m_shown, shown);

    if (parseOutput(shown->output).snoozed && shown->onSnooze)
        shown->onSnooze();
}

CNotifier::SOutput CNotifier::parseOutput(std::string_view output) {
    SOutput out;
    bool    first = true;

    for (const auto LINE_RANGE : std::views::split(output, '\n')) {
        const auto LINE = std::string_view{LINE_RANGE};

        if (first) {
            first = false;

            // a line isn't whole until its newline
            if (output.find('\n') != std::string_view::npos)
                out.id = parseUInt(LINE);

            continue;
        }

        if (LINE == SNOOZE)
            out.snoozed = true;
    }

    return out;
}
