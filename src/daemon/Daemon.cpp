#include "Daemon.hpp"
#include "Tracker.hpp"

#include "../common/Logger.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/core/Timer.hpp>

#include <csignal>
#include <sys/signalfd.h>
#include <unistd.h>

using namespace Hyprtoolkit;
using namespace std::chrono_literals;

// counting is cheap, this only bounds how late hours and suspends are noticed
constexpr auto MARK_INTERVAL = 1min;

CDaemon::CDaemon(std::chrono::seconds idleTimeout) : m_idleTimeout(idleTimeout) {
    ;
}

CDaemon::~CDaemon() = default;

int CDaemon::run() {
    // before the backend, its threads have to block them too
    if (!blockSignals()) {
        g_logger->log(LOG_CRIT, "Couldn't listen for signals");
        return 1;
    }

    auto data           = IBackend::SBackendCreationData();
    data.pLogConnection = makeShared<Hyprutils::CLI::CLoggerConnection>(*g_logger);
    data.pLogConnection->setName("hyprtoolkit");

    m_backend = IBackend::createWithData(data);
    if (!m_backend) {
        g_logger->log(LOG_CRIT, "Couldn't create a backend");
        return 1;
    }

    watchSignals();
    m_tracker = makeUnique<CTracker>(std::chrono::current_zone(), m_idleTimeout, SNow::current());

    watchIdle();

    m_markTimer = m_backend->addRepeatingTimer(MARK_INTERVAL, [this] { m_tracker->mark(SNow::current()); });

    m_backend->enterLoop();

    // the user was here until the end, e.g. logging out
    m_tracker->markAll(SNow::current());

    return 0;
}

void CDaemon::watchIdle() {
    auto idle = m_backend->createIdleNotification(m_idleTimeout);
    if (!idle) {
        g_logger->log(LOG_WARN, "The compositor can't tell when you're idle, all screen time will be active");
        return;
    }

    m_idle = *idle;

    m_idle->m_events.idled.listenStatic([this] {
        g_logger->log(LOG_DEBUG, "Away");
        m_tracker->onIdled(SNow::current());
    });

    m_idle->m_events.resumed.listenStatic([this] {
        g_logger->log(LOG_DEBUG, "Back");
        m_tracker->onResumed(SNow::current());
    });
}

bool CDaemon::blockSignals() {
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGTERM);
    sigaddset(&mask, SIGINT);

    if (sigprocmask(SIG_BLOCK, &mask, nullptr) != 0)
        return false;

    m_signalFd = Hyprutils::OS::CFileDescriptor{signalfd(-1, &mask, SFD_CLOEXEC | SFD_NONBLOCK)};
    return m_signalFd.isValid();
}

void CDaemon::watchSignals() {
    m_backend->addFd(m_signalFd.get(), [this] {
        signalfd_siginfo info = {};
        while (read(m_signalFd.get(), &info, sizeof(info)) == sizeof(info)) {
            ;
        }

        g_logger->log(LOG_DEBUG, "Got signal {}, quitting", info.ssi_signo);
        quit();
    });
}

void CDaemon::quit() {
    // not from a handler, whatever is calling us might get destroyed
    m_backend->addIdle([this] {
        m_markTimer->cancel();
        m_idle.reset();
        m_backend->removeFd(m_signalFd.get());
        m_backend->destroy();
    });
}
