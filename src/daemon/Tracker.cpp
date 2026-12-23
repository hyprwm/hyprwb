#include "Tracker.hpp"

#include "../common/Memory.hpp"

#include <algorithm>

using namespace std::chrono;

SNow SNow::current() {
    return SNow{
        .steady = floor<seconds>(steady_clock::now()),
        .wall   = floor<seconds>(system_clock::now()),
    };
}

CTracker::CTracker(const time_zone* zone, seconds idleTimeout, const SNow& now) : m_zone(zone), m_timeout(idleTimeout), m_counted(now.steady) {
    ;
}

void CTracker::charge(UsageDays& into, SteadyTime from, SteadyTime to, bool idle, const SNow& now) const {
    // steady time doesn't go on while suspended, so it's placed back from now
    auto       wall = now.wall - (now.steady - from);
    const auto END  = now.wall - (now.steady - to);

    while (wall < END) {
        const auto LOCAL      = m_zone->to_local(wall);
        const auto DAY        = floor<days>(LOCAL);
        const auto HOUR_START = floor<hours>(LOCAL);
        const auto PIECE_END  = std::min(END, wall + (HOUR_START + hours{1} - LOCAL));
        const auto HOUR       = sc<size_t>((HOUR_START - DAY).count());

        auto&      usage = into[year_month_day{DAY}];
        auto&      hour  = usage.hours[HOUR];
        const auto SECS  = sc<uint32_t>((PIECE_END - wall).count());

        if (idle)
            hour.idle += SECS;
        else {
            hour.active += SECS;

            const auto FIRST = sc<uint16_t>(floor<minutes>(LOCAL - DAY).count());
            const auto LAST  = sc<uint16_t>(floor<minutes>(LOCAL + (PIECE_END - wall) - seconds{1} - DAY).count());

            usage.first = std::min(usage.first.value_or(FIRST), FIRST);
            usage.last  = std::max(usage.last.value_or(LAST), LAST);
        }

        wall = PIECE_END;
    }
}

void CTracker::mark(const SNow& now) {
    if (m_away)
        return;

    const auto SURE = now.steady - m_timeout;
    if (SURE <= m_counted)
        return;

    charge(m_pending, m_counted, SURE, false, now);
    m_counted = SURE;
}

void CTracker::onIdled(const SNow& now) {
    if (m_away)
        return;

    // the user was last active a timeout ago
    const auto LAST_ACTIVE = std::max(m_counted, now.steady - m_timeout);

    charge(m_pending, m_counted, LAST_ACTIVE, false, now);
    charge(m_pending, LAST_ACTIVE, now.steady, true, now);

    m_counted = now.steady;
    m_away    = true;
}

void CTracker::onResumed(const SNow& now) {
    if (!m_away)
        return;

    m_counted = now.steady;
    m_away    = false;
}

void CTracker::markAll(const SNow& now) {
    if (m_away || now.steady <= m_counted)
        return;

    charge(m_pending, m_counted, now.steady, false, now);
    m_counted = now.steady;
}

UsageDays CTracker::takePending() {
    return std::exchange(m_pending, {});
}

UsageDays CTracker::snapshot(const SNow& now) const {
    auto usage = m_pending;

    if (!m_away && now.steady > m_counted)
        charge(usage, m_counted, now.steady, false, now);

    return usage;
}

bool CTracker::away() const {
    return m_away;
}
