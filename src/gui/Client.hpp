#pragma once

#include "../common/Memory.hpp"
#include "../common/Usage.hpp"

#include <filesystem>
#include <functional>
#include <vector>

namespace Hyprwire {
    class IClientSocket;
}

class CCHyprwbCoreImpl;
class CCHyprwbCoreManagerObject;
class CCHyprwbUsageObject;

/*
    Talks to hyprwbd over hyprwb_core.
*/
class CClient {
  public:
    using UsageFn = std::function<void(UsageDays&&)>;

    CClient();
    ~CClient();

    // false if hyprwbd isn't there
    bool connect(const std::filesystem::path& path);
    bool connected() const;

    // to dispatch when it's readable
    int fd() const;
    // false once hyprwbd is gone
    bool dispatch();

    // done gets the days from from to to, inclusive, that have any usage
    void getUsage(const std::chrono::year_month_day& from, const std::chrono::year_month_day& to, UsageFn&& done);

  private:
    struct SRequest {
        SP<CCHyprwbUsageObject> object;
        UsageDays               days;
        UsageFn                 done;
    };

    void                          disconnect();
    void                          forget();

    SP<Hyprwire::IClientSocket>   m_socket;
    SP<CCHyprwbCoreImpl>          m_impl;
    SP<CCHyprwbCoreManagerObject> m_manager;

    std::vector<SP<SRequest>>     m_requests;
};
