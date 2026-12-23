#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

/*
    Names and icons of apps by their app id, from their .desktop files.
*/
class CDesktopEntries {
  public:
    struct SEntry {
        std::string name;
        // a theme icon name, or a path
        std::string icon;
        std::string wmClass;
    };

    // reads the applications in these, the first one wins
    CDesktopEntries(const std::vector<std::filesystem::path>& dirs);

    // the applications directories of $XDG_DATA_HOME and $XDG_DATA_DIRS
    static std::vector<std::filesystem::path> defaultDirs();

    // what's in [Desktop Entry]. Nothing without a name
    static std::optional<SEntry> parse(std::string_view contents);

    // e.g. Dolphin for org.kde.dolphin, Other for ""
    static std::string prettyName(std::string_view appId);

    // always has a name, the icon is the app id if there's nothing better
    SEntry find(std::string_view appId) const;

  private:
    // lowercase
    std::unordered_map<std::string, SEntry> m_byId, m_byWmClass;
};
