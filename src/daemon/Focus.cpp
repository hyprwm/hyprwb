#include "Focus.hpp"

#include "../common/Logger.hpp"

#include <hyprtoolkit/core/Backend.hpp>

using namespace Hyprtoolkit;

CFocus::CFocus(const SP<IBackend>& backend) {
    auto watcher = backend->createForeignToplevelWatcher();
    if (!watcher)
        return;

    m_watcher = *watcher;
    m_watcher->m_events.added.listenStatic([this](const SP<IForeignToplevel>& toplevel) { onAdded(toplevel); });
}

CFocus::~CFocus() = default;

bool CFocus::good() const {
    return !!m_watcher;
}

const std::string& CFocus::appId() const {
    return m_appId;
}

void CFocus::onAdded(const SP<IForeignToplevel>& toplevel) {
    const auto WEAK = WP<IForeignToplevel>{toplevel};

    toplevel->m_events.changed.listenStatic([this, WEAK] {
        if (const auto TOPLEVEL = WEAK.lock())
            onChanged(TOPLEVEL);
    });

    toplevel->m_events.closed.listenStatic([this, WEAK] {
        if (const auto TOPLEVEL = WEAK.lock())
            onClosed(TOPLEVEL);
    });

    // it can be focused already
    onChanged(toplevel);
}

void CFocus::onChanged(const SP<IForeignToplevel>& toplevel) {
    if (toplevel->activated())
        m_focused = toplevel;
    else if (m_focused.lock() == toplevel)
        m_focused.reset();

    update();
}

void CFocus::onClosed(const SP<IForeignToplevel>& toplevel) {
    if (m_focused.lock() == toplevel)
        m_focused.reset();

    update();
}

void CFocus::update() {
    const auto FOCUSED = m_focused.lock();
    auto       appId   = FOCUSED ? std::string{FOCUSED->appId()} : std::string{};

    if (appId == m_appId)
        return;

    m_appId = std::move(appId);
    g_logger->log(LOG_DEBUG, "Focused {}", m_appId.empty() ? "nothing" : m_appId);

    m_events.changed.emit(m_appId);
}
