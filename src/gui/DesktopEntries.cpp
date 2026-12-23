#include "DesktopEntries.hpp"

#include "../common/Memory.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <ranges>
#include <sstream>

static std::string lowercase(std::string_view str) {
    std::string out{str};
    std::ranges::transform(out, out.begin(), [](unsigned char c) { return std::tolower(c); });
    return out;
}

static std::string_view trim(std::string_view str) {
    const auto START = str.find_first_not_of(" \t\r");
    if (START == std::string_view::npos)
        return {};

    return str.substr(START, str.find_last_not_of(" \t\r") - START + 1);
}

CDesktopEntries::CDesktopEntries(const std::vector<std::filesystem::path>& dirs) {
    for (const auto& dir : dirs) {
        std::error_code ec;
        for (const auto& file : std::filesystem::directory_iterator(dir, ec)) {
            if (file.path().extension() != ".desktop")
                continue;

            std::ifstream     stream(file.path());
            std::stringstream contents;
            contents << stream.rdbuf();

            const auto ENTRY = parse(contents.str());
            if (!ENTRY)
                continue;

            // earlier directories win
            m_byId.try_emplace(lowercase(file.path().stem().string()), *ENTRY);

            if (!ENTRY->wmClass.empty())
                m_byWmClass.try_emplace(lowercase(ENTRY->wmClass), *ENTRY);
        }
    }
}

std::vector<std::filesystem::path> CDesktopEntries::defaultDirs() {
    std::vector<std::filesystem::path> dirs;

    if (const auto DATA_HOME = getenv("XDG_DATA_HOME"); DATA_HOME && DATA_HOME[0] != '\0')
        dirs.emplace_back(std::filesystem::path{DATA_HOME} / "applications");
    else if (const auto HOME = getenv("HOME"); HOME && HOME[0] != '\0')
        dirs.emplace_back(std::filesystem::path{HOME} / ".local" / "share" / "applications");

    const auto  DATA_DIRS = getenv("XDG_DATA_DIRS");
    const auto* dataDirs  = DATA_DIRS && DATA_DIRS[0] != '\0' ? DATA_DIRS : "/usr/local/share:/usr/share";

    for (const auto DIR : std::views::split(std::string_view{dataDirs}, ':')) {
        if (DIR.empty())
            continue;

        dirs.emplace_back(std::filesystem::path{std::string_view{DIR}} / "applications");
    }

    return dirs;
}

std::optional<CDesktopEntries::SEntry> CDesktopEntries::parse(std::string_view contents) {
    SEntry entry;
    bool   inEntry = false;

    for (const auto LINE_RANGE : std::views::split(contents, '\n')) {
        const auto LINE = trim(std::string_view{LINE_RANGE});

        if (LINE.starts_with('[')) {
            inEntry = LINE == "[Desktop Entry]";
            continue;
        }

        if (!inEntry || LINE.starts_with('#'))
            continue;

        const auto EQUALS = LINE.find('=');
        if (EQUALS == std::string_view::npos)
            continue;

        // localized keys, e.g. Name[pl], don't match
        const auto KEY   = trim(LINE.substr(0, EQUALS));
        const auto VALUE = std::string{trim(LINE.substr(EQUALS + 1))};

        if (KEY == "Name")
            entry.name = VALUE;
        else if (KEY == "Icon")
            entry.icon = VALUE;
        else if (KEY == "StartupWMClass")
            entry.wmClass = VALUE;
    }

    if (entry.name.empty())
        return std::nullopt;

    return entry;
}

std::string CDesktopEntries::prettyName(std::string_view appId) {
    if (appId.empty())
        return "Other";

    // the last part of a reverse-DNS one
    if (const auto DOT = appId.rfind('.'); DOT != std::string_view::npos && DOT + 1 < appId.size())
        appId = appId.substr(DOT + 1);

    auto name = std::string{appId};
    name[0]   = sc<char>(std::toupper(sc<unsigned char>(name[0])));
    return name;
}

CDesktopEntries::SEntry CDesktopEntries::find(std::string_view appId) const {
    const auto ID = lowercase(appId);

    if (!ID.empty()) {
        if (const auto IT = m_byId.find(ID); IT != m_byId.end())
            return IT->second;

        if (const auto IT = m_byWmClass.find(ID); IT != m_byWmClass.end())
            return IT->second;
    }

    return {.name = prettyName(appId), .icon = std::string{appId}, .wmClass = {}};
}
