#pragma once

#include "../common/Memory.hpp"
#include "../common/Usage.hpp"

#include <filesystem>

namespace Hyprutils::State {
    class CKVStateFile;
}

/*
    Keeps the usage on disk, a day per entry.
*/
class CStorage {
  public:
    CStorage(const std::filesystem::path& path);
    ~CStorage();

    bool good() const;

    // the days from from to to, inclusive, that have any usage
    UsageDays range(const std::chrono::year_month_day& from, const std::chrono::year_month_day& to) const;

    // adds the usage on top of what's kept
    bool add(const UsageDays& days);

    // forgets the oldest days, past the most that are kept
    void prune();

  private:
    bool                               add(const std::chrono::year_month_day& date, const SDayUsage& usage);

    UP<Hyprutils::State::CKVStateFile> m_file;
};
