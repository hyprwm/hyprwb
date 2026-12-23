#pragma once

#include "../../common/Memory.hpp"
#include "../../common/Usage.hpp"
#include "../DesktopEntries.hpp"

#include <map>
#include <string>
#include <vector>

namespace Hyprtoolkit {
    class IBackend;
    class IElement;
    class CColumnLayoutElement;
    class CNullElement;
    class CRectangleElement;
    class CRowLayoutElement;
    class CTextElement;
}

// the most used apps, most first
class CAppList {
  public:
    CAppList(SP<Hyprtoolkit::IBackend> backend);
    ~CAppList();

    CAppList(const CAppList&) = delete;
    CAppList(CAppList&&)      = delete;

    SP<Hyprtoolkit::IElement> element() const;

    void                      setApps(const std::map<std::string, SAppUsage>& apps);

  private:
    struct SRow {
        SP<Hyprtoolkit::CRowLayoutElement> row;
        // the icon goes in it
        SP<Hyprtoolkit::CNullElement>      icon;
        SP<Hyprtoolkit::CTextElement>      name;
        SP<Hyprtoolkit::CTextElement>      time;
        SP<Hyprtoolkit::CRectangleElement> active;
        SP<Hyprtoolkit::CRectangleElement> idle;

        // what it shows
        std::optional<std::string> appId;
    };

    SRow                                  makeRow();
    void                                  showApp(SRow& row, const std::string& appId, const SAppUsage& usage, uint32_t most);
    void                                  setIcon(SRow& row, const std::string& appId);

    WP<Hyprtoolkit::IBackend>             m_backend;
    CDesktopEntries                       m_entries;

    SP<Hyprtoolkit::CColumnLayoutElement> m_layout;
    SP<Hyprtoolkit::CTextElement>         m_more;
    SP<Hyprtoolkit::CTextElement>         m_empty;
    std::vector<SRow>                     m_rows;
};
