#include "Usage.hpp"
#include "Memory.hpp"

#include <algorithm>
#include <charconv>
#include <format>
#include <numeric>

uint32_t SHourUsage::screenTime() const {
    return active + idle;
}

SHourUsage& SHourUsage::operator+=(const SHourUsage& other) {
    active += other.active;
    idle += other.idle;
    return *this;
}

uint32_t SDayUsage::active() const {
    return std::accumulate(hours.begin(), hours.end(), 0U, [](uint32_t sum, const SHourUsage& h) { return sum + h.active; });
}

uint32_t SDayUsage::idle() const {
    return std::accumulate(hours.begin(), hours.end(), 0U, [](uint32_t sum, const SHourUsage& h) { return sum + h.idle; });
}

uint32_t SDayUsage::screenTime() const {
    return active() + idle();
}

bool SDayUsage::empty() const {
    return screenTime() == 0 && !first && !last && apps.empty();
}

static std::optional<uint16_t> pick(std::optional<uint16_t> a, std::optional<uint16_t> b, const auto& better) {
    if (!a || !b)
        return a ? a : b;

    return better(*a, *b);
}

void SDayUsage::merge(const SDayUsage& other) {
    for (size_t i = 0; i < HOURS_IN_DAY; ++i) {
        hours[i] += other.hours[i];
    }

    for (const auto& [app, usage] : other.apps) {
        apps[app] += usage;
    }

    first = pick(first, other.first, [](uint16_t a, uint16_t b) { return std::min(a, b); });
    last  = pick(last, other.last, [](uint16_t a, uint16_t b) { return std::max(a, b); });
}

void mergeDays(UsageDays& into, const UsageDays& from) {
    for (const auto& [date, usage] : from) {
        into[date].merge(usage);
    }
}

std::string formatDate(const std::chrono::year_month_day& date) {
    return std::format("{:%F}", date);
}

std::optional<uint32_t> parseUInt(std::string_view str) {
    uint32_t   out    = 0;
    const auto RESULT = std::from_chars(str.data(), str.data() + str.size(), out);

    if (RESULT.ec != std::errc{} || RESULT.ptr != str.data() + str.size())
        return std::nullopt;

    return out;
}

std::optional<std::chrono::year_month_day> parseDate(std::string_view date) {
    // YYYY-MM-DD
    if (date.size() != 10 || date[4] != '-' || date[7] != '-')
        return std::nullopt;

    const auto YEAR  = parseUInt(date.substr(0, 4));
    const auto MONTH = parseUInt(date.substr(5, 2));
    const auto DAY   = parseUInt(date.substr(8, 2));

    if (!YEAR || !MONTH || !DAY)
        return std::nullopt;

    const auto YMD = std::chrono::year_month_day{std::chrono::year{sc<int>(*YEAR)}, std::chrono::month{*MONTH}, std::chrono::day{*DAY}};

    if (!YMD.ok())
        return std::nullopt;

    return YMD;
}
