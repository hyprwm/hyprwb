#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>

constexpr size_t   HOURS_IN_DAY   = 24;
constexpr uint16_t MINUTES_IN_DAY = 24 * 60;

// the most days that are kept, or can be asked for at once
constexpr size_t MAX_DAYS = 400;

struct SHourUsage {
    // seconds
    uint32_t active = 0;
    uint32_t idle   = 0;

    bool     operator==(const SHourUsage&) const = default;
};

struct SDayUsage {
    std::array<SHourUsage, HOURS_IN_DAY> hours = {};

    // minutes of the day the user was first and last active at
    std::optional<uint16_t> first, last;

    uint32_t                active() const;
    uint32_t                idle() const;
    uint32_t                screenTime() const;
    bool                    empty() const;

    // adds up the hours, and keeps the earliest first and the latest last
    void merge(const SDayUsage& other);

    bool operator==(const SDayUsage&) const = default;
};

using UsageDays = std::map<std::chrono::year_month_day, SDayUsage>;

void                                       mergeDays(UsageDays& into, const UsageDays& from);

std::string                                formatDate(const std::chrono::year_month_day& date);
std::optional<std::chrono::year_month_day> parseDate(std::string_view date);

// digits only, no signs or whitespace
std::optional<uint32_t> parseUInt(std::string_view str);
