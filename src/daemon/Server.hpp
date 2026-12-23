#pragma once

#include "../common/Memory.hpp"
#include "../common/Usage.hpp"

#include <filesystem>
#include <functional>
#include <vector>

namespace Hyprwire {
    class IServerSocket;
}

class CHyprwbCoreImpl;
class CHyprwbCoreManagerObject;
class CHyprwbUsageObject;

/*
    Serves hyprwb_core, for hyprwb to get the usage from.
*/
class CServer {
  public:
    // the days from from to to, inclusive, that have any usage
    using UsageFn = std::function<UsageDays(const std::chrono::year_month_day& from, const std::chrono::year_month_day& to)>;

    CServer(const std::filesystem::path& path, UsageFn&& usage);
    ~CServer();

    bool good() const;

    // to dispatch when it's readable
    int  fd() const;
    void dispatch();

  private:
    void                                      bind(SP<CHyprwbCoreManagerObject> manager);
    void                                      sendUsage(const SP<CHyprwbCoreManagerObject>& manager, uint32_t seq, const char* from, const char* to);

    SP<Hyprwire::IServerSocket>               m_socket;
    SP<CHyprwbCoreImpl>                       m_impl;

    std::vector<SP<CHyprwbCoreManagerObject>> m_managers;
    std::vector<SP<CHyprwbUsageObject>>       m_usages;

    UsageFn                                   m_usage;
    std::filesystem::path                     m_path;
};
