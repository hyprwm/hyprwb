#include "Server.hpp"

#include "../common/Logger.hpp"

#include <hyprwire/hyprwire.hpp>
#include <hyprwb_core-server.hpp>

#include <algorithm>

using namespace std::chrono;

constexpr uint32_t PROTOCOL_VERSION = 1;

CServer::CServer(const std::filesystem::path& path, UsageFn&& usage) : m_usage(std::move(usage)), m_path(path) {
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

    for (const auto& [date, day] : m_usage(*FROM, *TO)) {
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
