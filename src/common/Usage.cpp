#include "Usage.hpp"
#include "Memory.hpp"

#include <algorithm>
#include <charconv>
#include <format>
#include <numeric>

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
    return screenTime() == 0 && !first && !last;
}

static std::optional<uint16_t> pick(std::optional<uint16_t> a, std::optional<uint16_t> b, const auto& better) {
    if (!a || !b)
        return a ? a : b;

    return better(*a, *b);
}

void SDayUsage::merge(const SDayUsage& other) {
    for (size_t i = 0; i < HOURS_IN_DAY; ++i) {
        hours[i].active += other.hours[i].active;
        hours[i].idle += other.hours[i].idle;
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

static std::optional<int> parseNumber(std::string_view str) {
    int        out    = 0;
    const auto RESULT = std::from_chars(str.data(), str.data() + str.size(), out);

    if (RESULT.ec != std::errc{} || RESULT.ptr != str.data() + str.size())
        return std::nullopt;

    return out;
}

std::optional<std::chrono::year_month_day> parseDate(std::string_view date) {
    // YYYY-MM-DD
    if (date.size() != 10 || date[4] != '-' || date[7] != '-')
        return std::nullopt;

    const auto YEAR  = parseNumber(date.substr(0, 4));
    const auto MONTH = parseNumber(date.substr(5, 2));
    const auto DAY   = parseNumber(date.substr(8, 2));

    if (!YEAR || !MONTH || !DAY)
        return std::nullopt;

    const auto YMD = std::chrono::year_month_day{std::chrono::year{*YEAR}, std::chrono::month{sc<unsigned>(*MONTH)}, std::chrono::day{sc<unsigned>(*DAY)}};

    if (!YMD.ok())
        return std::nullopt;

    return YMD;
}
