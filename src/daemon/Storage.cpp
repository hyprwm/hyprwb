#include "Storage.hpp"

#include "../common/Logger.hpp"

#include <hyprutils/state/KVStateFile.hpp>

#include <format>

using namespace Hyprutils::State;
using namespace std::chrono;

using Fields = std::unordered_map<std::string, std::string>;

/*
    A day is kept as
    a<HH> / i<HH>: active / idle seconds in the hour, missing if none
    first / last: minutes of the day, missing if unknown
*/

static std::string activeField(size_t hour) {
    return std::format("a{:02}", hour);
}

static std::string idleField(size_t hour) {
    return std::format("i{:02}", hour);
}

static Fields serialize(const SDayUsage& usage) {
    Fields fields;

    for (size_t i = 0; i < HOURS_IN_DAY; ++i) {
        if (usage.hours[i].active > 0)
            fields[activeField(i)] = std::to_string(usage.hours[i].active);

        if (usage.hours[i].idle > 0)
            fields[idleField(i)] = std::to_string(usage.hours[i].idle);
    }

    if (usage.first)
        fields["first"] = std::to_string(*usage.first);

    if (usage.last)
        fields["last"] = std::to_string(*usage.last);

    return fields;
}

static uint32_t readSeconds(const CKVStateEntry& entry, const std::string& field) {
    const auto VALUE = entry.get(field);
    if (!VALUE)
        return 0;

    return parseUInt(*VALUE).value_or(0);
}

static std::optional<uint16_t> readMinute(const CKVStateEntry& entry, const std::string& field) {
    const auto VALUE = entry.get(field);
    if (!VALUE)
        return std::nullopt;

    const auto MINUTE = parseUInt(*VALUE);
    if (!MINUTE || *MINUTE >= MINUTES_IN_DAY)
        return std::nullopt;

    return sc<uint16_t>(*MINUTE);
}

static SDayUsage deserialize(const CKVStateEntry& entry) {
    SDayUsage usage;

    for (size_t i = 0; i < HOURS_IN_DAY; ++i) {
        usage.hours[i].active = readSeconds(entry, activeField(i));
        usage.hours[i].idle   = readSeconds(entry, idleField(i));
    }

    usage.first = readMinute(entry, "first");
    usage.last  = readMinute(entry, "last");

    return usage;
}

CStorage::CStorage(const std::filesystem::path& path) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);

    if (ec)
        g_logger->log(LOG_ERR, "Couldn't create {}: {}", path.parent_path().string(), ec.message());

    m_file = makeUnique<CKVStateFile>(path);
}

CStorage::~CStorage() = default;

bool CStorage::good() const {
    return m_file->good();
}

UsageDays CStorage::range(const year_month_day& from, const year_month_day& to) const {
    UsageDays days;

    for (auto day = sys_days{from}; day <= sys_days{to}; day += std::chrono::days{1}) {
        const auto ENTRY = m_file->get(formatDate(day));
        if (!ENTRY)
            continue;

        days[day] = deserialize(*ENTRY);
    }

    return days;
}

bool CStorage::add(const UsageDays& days) {
    for (const auto& [date, usage] : days) {
        if (!add(date, usage))
            return false;
    }

    return true;
}

bool CStorage::add(const year_month_day& date, const SDayUsage& usage) {
    if (usage.empty())
        return true;

    const auto KEY   = formatDate(date);
    const auto ENTRY = m_file->get(KEY);

    if (!ENTRY)
        return m_file->insert(KEY, serialize(usage));

    auto merged = deserialize(*ENTRY);
    merged.merge(usage);

    // every change is saved on its own, so only change what's different
    for (const auto& [field, value] : serialize(merged)) {
        if (ENTRY->get(field) == value)
            continue;

        if (!ENTRY->set(field, value))
            return false;
    }

    return true;
}

void CStorage::prune() {
    if (const auto REMOVED = m_file->pruneOld(MAX_DAYS); REMOVED > 0)
        g_logger->log(LOG_DEBUG, "Forgot the oldest {} days", REMOVED);
}
