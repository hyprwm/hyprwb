#include "Client.hpp"

#include "../common/Logger.hpp"

#include <hyprwire/hyprwire.hpp>
#include <hyprwb_core-client.hpp>

#include <algorithm>

using namespace std::chrono;

constexpr uint32_t PROTOCOL_VERSION = 1;

CClient::CClient() : m_impl(makeShared<CCHyprwbCoreImpl>(PROTOCOL_VERSION)) {
    ;
}

CClient::~CClient() {
    disconnect();
}

bool CClient::connect(const std::filesystem::path& path) {
    disconnect();

    m_socket = Hyprwire::IClientSocket::open(path.string());
    if (!m_socket)
        return false;

    m_socket->addImplementation(SP<CCHyprwbCoreImpl>{m_impl});

    if (!m_socket->waitForHandshake() || !m_socket->getSpec(m_impl->protocol()->specName())) {
        g_logger->log(LOG_ERR, "hyprwbd doesn't talk hyprwb_core");
        m_socket.reset();
        return false;
    }

    m_manager = makeShared<CCHyprwbCoreManagerObject>(m_socket->bindProtocol(m_impl->protocol(), PROTOCOL_VERSION));
    return true;
}

bool CClient::connected() const {
    return !!m_manager;
}

int CClient::fd() const {
    return m_socket->extractLoopFD();
}

bool CClient::dispatch() {
    if (m_socket->dispatchEvents(false))
        return true;

    // there's no one to say goodbye to
    forget();
    return false;
}

void CClient::disconnect() {
    for (const auto& request : m_requests) {
        request->object->sendDestroy();
    }

    if (m_reminders)
        m_reminders->sendDestroy();

    if (m_manager)
        m_manager->sendDestroy();

    forget();
}

void CClient::forget() {
    m_requests.clear();
    m_reminders.reset();
    m_manager.reset();
    m_socket.reset();
}

static SDayUsage dayUsage(const std::vector<uint32_t>& active, const std::vector<uint32_t>& idle, int32_t first, int32_t last) {
    SDayUsage usage;

    for (size_t i = 0; i < HOURS_IN_DAY; ++i) {
        usage.hours[i].active = i < active.size() ? active[i] : 0;
        usage.hours[i].idle   = i < idle.size() ? idle[i] : 0;
    }

    if (first >= 0 && first < MINUTES_IN_DAY)
        usage.first = sc<uint16_t>(first);

    if (last >= 0 && last < MINUTES_IN_DAY)
        usage.last = sc<uint16_t>(last);

    return usage;
}

void CClient::getUsage(const year_month_day& from, const year_month_day& to, UsageFn&& done) {
    if (!m_manager)
        return;

    auto       request = m_requests.emplace_back(makeShared<SRequest>(SRequest{
        .object = makeShared<CCHyprwbUsageObject>(m_manager->sendGetUsage(formatDate(from).c_str(), formatDate(to).c_str())),
        .days   = {},
        .done   = std::move(done),
    }));

    const auto WEAK = WP<SRequest>{request};

    request->object->setDay([WEAK](const char* date, const std::vector<uint32_t>& active, const std::vector<uint32_t>& idle, int32_t first, int32_t last) {
        const auto DATE = parseDate(date);
        if (!WEAK || !DATE)
            return;

        WEAK->days[*DATE] = dayUsage(active, idle, first, last);
    });

    request->object->setApp([WEAK](const char* date, const char* appId, uint32_t active, uint32_t idle) {
        const auto DATE = parseDate(date);
        if (!WEAK || !DATE)
            return;

        WEAK->days[*DATE].apps[appId] += SAppUsage{.active = active, .idle = idle};
    });

    request->object->setDone([this, WEAK] {
        const auto REQUEST = WEAK.lock();
        if (!REQUEST)
            return;

        REQUEST->object->sendDestroy();
        std::erase(m_requests, REQUEST);

        REQUEST->done(std::move(REQUEST->days));
    });
}

void CClient::watchReminders(ReminderFn&& onReminder, WarningsFn&& onWarnings, VolumeFn&& onVolume) {
    if (!m_manager)
        return;

    m_reminders = makeShared<CCHyprwbRemindersObject>(m_manager->sendGetReminders());

    m_reminders->setReminder(
        [onReminder = std::move(onReminder)](hyprwbCoreReminderKind kind, uint32_t enabled, uint32_t interval, uint32_t duration, uint32_t sound, int32_t nextIn) {
            // a newer hyprwbd might know more kinds
            if (kind > HYPRWB_CORE_REMINDER_KIND_EYES)
                return;

            onReminder(sc<eReminderKind>(kind),
                       SReminderState{
                           .settings = {.enabled = enabled != 0, .interval = seconds{interval}, .duration = seconds{duration}, .sound = sound != 0},
                           .nextIn   = nextIn >= 0 ? std::optional{seconds{nextIn}} : std::nullopt,
                       });
        });

    m_reminders->setWarnings([onWarnings = std::move(onWarnings)](const std::vector<const char*>& warnings) { onWarnings({warnings.begin(), warnings.end()}); });
    m_reminders->setVolume([onVolume = std::move(onVolume)](uint32_t volume) { onVolume(std::min(volume, Reminders::MAX_VOLUME)); });
}

void CClient::setReminder(eReminderKind kind, const SReminderSettings& settings) {
    if (!m_reminders || !settings.valid())
        return;

    m_reminders->sendSet(sc<hyprwbCoreReminderKind>(kind), settings.enabled, sc<uint32_t>(settings.interval.count()), sc<uint32_t>(settings.duration.count()), settings.sound);
}

void CClient::testReminder(eReminderKind kind) {
    if (m_reminders)
        m_reminders->sendTest(sc<hyprwbCoreReminderKind>(kind));
}

void CClient::setVolume(uint32_t volume) {
    if (m_reminders)
        m_reminders->sendSetVolume(std::min(volume, Reminders::MAX_VOLUME));
}
