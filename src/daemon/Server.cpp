#include "Server.hpp"

#include "../common/Logger.hpp"

#include <hyprwire/hyprwire.hpp>
#include <hyprwb_core-server.hpp>

#include <algorithm>
#include <format>

using namespace std::chrono;

constexpr uint32_t PROTOCOL_VERSION = 1;

CServer::CServer(const std::filesystem::path& path, SHandlers&& handlers) : m_handlers(std::move(handlers)), m_path(path) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);

    // there's only one of us, so whatever's there is left over
    std::filesystem::remove(path, ec);

    m_socket = Hyprwire::IServerSocket::open(path.string());
    if (!m_socket) {
        g_logger->log(LOG_ERR, "Couldn't open a socket at {}", path.string());
        return;
    }

    m_impl = makeShared<CHyprwbCoreImpl>(PROTOCOL_VERSION, [this](SP<Hyprwire::IObject> object) { bind(makeShared<CHyprwbCoreManagerObject>(std::move(object))); });
    m_socket->addImplementation(m_impl);
}

CServer::~CServer() {
    m_usages.clear();
    m_reminders.clear();
    m_managers.clear();
    m_socket.reset();

    std::error_code ec;
    std::filesystem::remove(m_path, ec);
}

bool CServer::good() const {
    return !!m_socket;
}

int CServer::fd() const {
    return m_socket->extractLoopFD();
}

void CServer::dispatch() {
    m_socket->dispatchEvents(false);
}

void CServer::bind(SP<CHyprwbCoreManagerObject> manager) {
    const auto REMOVE = [this, weak = WP<CHyprwbCoreManagerObject>{manager}] { std::erase(m_managers, weak.lock()); };

    manager->setDestroy(REMOVE);
    manager->setOnDestroy(REMOVE);

    manager->setGetUsage([this, weak = WP<CHyprwbCoreManagerObject>{manager}](uint32_t seq, const char* from, const char* to) {
        if (const auto MANAGER = weak.lock())
            sendUsage(MANAGER, seq, from, to);
    });

    manager->setGetReminders([this, weak = WP<CHyprwbCoreManagerObject>{manager}](uint32_t seq) {
        if (const auto MANAGER = weak.lock())
            makeReminders(MANAGER, seq);
    });

    m_managers.emplace_back(std::move(manager));
}

void CServer::sendUsage(const SP<CHyprwbCoreManagerObject>& manager, uint32_t seq, const char* from, const char* to) {
    auto       usage = makeShared<CHyprwbUsageObject>(m_socket->createObject(manager->getObject()->client(), manager->getObject(), CHyprwbUsageObject::name(), seq));

    const auto REMOVE = [this, weak = WP<CHyprwbUsageObject>{usage}] { std::erase(m_usages, weak.lock()); };

    usage->setDestroy(REMOVE);
    usage->setOnDestroy(REMOVE);

    m_usages.emplace_back(usage);

    const auto FROM = parseDate(from);
    const auto TO   = parseDate(to);

    if (!FROM || !TO || sys_days{*TO} < sys_days{*FROM} || sys_days{*TO} - sys_days{*FROM} >= days{MAX_DAYS}) {
        usage->error(HYPRWB_CORE_USAGE_ERROR_INVALID_RANGE, std::format("Can't get the usage from {} to {}", from, to));
        return;
    }

    for (const auto& [date, day] : m_handlers.usage(*FROM, *TO)) {
        std::vector<uint32_t> active, idle;
        active.reserve(HOURS_IN_DAY);
        idle.reserve(HOURS_IN_DAY);

        for (const auto& hour : day.hours) {
            active.emplace_back(hour.active);
            idle.emplace_back(hour.idle);
        }

        const auto DATE = formatDate(date);

        usage->sendDay(DATE.c_str(), active, idle, day.first ? *day.first : -1, day.last ? *day.last : -1);

        for (const auto& [app, time] : day.apps) {
            usage->sendApp(DATE.c_str(), app.c_str(), time.active, time.idle);
        }
    }

    usage->sendDone();
}

static std::optional<eReminderKind> kindOf(hyprwbCoreReminderKind kind) {
    if (kind > HYPRWB_CORE_REMINDER_KIND_EYES)
        return std::nullopt;

    return sc<eReminderKind>(kind);
}

void CServer::makeReminders(const SP<CHyprwbCoreManagerObject>& manager, uint32_t seq) {
    auto       object = makeShared<CHyprwbRemindersObject>(m_socket->createObject(manager->getObject()->client(), manager->getObject(), CHyprwbRemindersObject::name(), seq));
    const auto WEAK   = WP<CHyprwbRemindersObject>{object};

    const auto REMOVE = [this, WEAK] { std::erase(m_reminders, WEAK.lock()); };
    object->setDestroy(REMOVE);
    object->setOnDestroy(REMOVE);

    object->setSet([this, WEAK](hyprwbCoreReminderKind kind, uint32_t enabled, uint32_t interval, uint32_t duration, uint32_t sound) {
        const auto OBJECT = WEAK.lock();
        const auto KIND   = kindOf(kind);

        if (!OBJECT)
            return;

        if (!KIND) {
            OBJECT->error(HYPRWB_CORE_REMINDERS_ERROR_INVALID_KIND, std::format("There's no reminder {}", sc<uint32_t>(kind)));
            return;
        }

        const auto SETTINGS = SReminderSettings{.enabled = enabled != 0, .interval = seconds{interval}, .duration = seconds{duration}, .sound = sound != 0};
        if (!SETTINGS.valid()) {
            OBJECT->error(HYPRWB_CORE_REMINDERS_ERROR_INVALID_SETTINGS, std::format("The interval {}s and duration {}s aren't valid", interval, duration));
            return;
        }

        // everyone hears about it when it works, this one hears it didn't otherwise
        if (!m_handlers.setReminder(*KIND, SETTINGS))
            sendReminder(OBJECT, *KIND);
    });

    object->setTest([this, WEAK](hyprwbCoreReminderKind kind) {
        const auto OBJECT = WEAK.lock();
        const auto KIND   = kindOf(kind);

        if (!OBJECT)
            return;

        if (!KIND) {
            OBJECT->error(HYPRWB_CORE_REMINDERS_ERROR_INVALID_KIND, std::format("There's no reminder {}", sc<uint32_t>(kind)));
            return;
        }

        m_handlers.testReminder(*KIND);
    });

    object->setSetVolume([this, WEAK](uint32_t volume) {
        const auto OBJECT = WEAK.lock();
        if (!OBJECT)
            return;

        if (volume > Reminders::MAX_VOLUME) {
            OBJECT->error(HYPRWB_CORE_REMINDERS_ERROR_INVALID_VOLUME, std::format("The volume {} is over {}", volume, Reminders::MAX_VOLUME));
            return;
        }

        // everyone hears about it when it works, this one hears it didn't otherwise
        if (!m_handlers.setVolume(volume))
            OBJECT->sendVolume(m_handlers.volume());
    });

    m_reminders.emplace_back(object);

    for (const auto KIND : REMINDER_KINDS) {
        sendReminder(object, KIND);
    }

    object->sendVolume(m_handlers.volume());
    sendWarnings(object);
}

void CServer::sendReminder(const SP<CHyprwbRemindersObject>& object, eReminderKind kind) {
    const auto STATE = m_handlers.reminder(kind);

    object->sendReminder(sc<hyprwbCoreReminderKind>(kind), STATE.settings.enabled, sc<uint32_t>(STATE.settings.interval.count()), sc<uint32_t>(STATE.settings.duration.count()),
                         STATE.settings.sound, STATE.nextIn ? sc<int32_t>(STATE.nextIn->count()) : -1);
}

void CServer::sendWarnings(const SP<CHyprwbRemindersObject>& object) {
    const auto               WARNINGS = m_handlers.warnings();

    std::vector<const char*> strings;
    for (const auto& warning : WARNINGS) {
        strings.emplace_back(warning.c_str());
    }

    object->sendWarnings(strings);
}

void CServer::reminderChanged(eReminderKind kind) {
    for (const auto& object : m_reminders) {
        sendReminder(object, kind);
    }
}

void CServer::warningsChanged() {
    for (const auto& object : m_reminders) {
        sendWarnings(object);
    }
}

void CServer::volumeChanged() {
    const auto VOLUME = m_handlers.volume();

    for (const auto& object : m_reminders) {
        object->sendVolume(VOLUME);
    }
}
