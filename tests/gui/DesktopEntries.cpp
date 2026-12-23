#include <gui/DesktopEntries.hpp>

#include <gtest/gtest.h>

#include <format>
#include <fstream>
#include <random>

constexpr std::string_view FIREFOX = R"([Desktop Entry]
Name=Firefox
Name[pl]=Firefoks
Icon=firefox
Exec=firefox %u

[Desktop Action new-window]
Name=New Window
)";

constexpr std::string_view DISCORD = R"(# a flatpak
[Desktop Entry]
Name = Discord
Icon=com.discordapp.Discord
StartupWMClass=discord
)";

TEST(DesktopEntries, parses) {
    const auto ENTRY = CDesktopEntries::parse(FIREFOX);

    ASSERT_TRUE(ENTRY);
    EXPECT_EQ(ENTRY->name, "Firefox");
    EXPECT_EQ(ENTRY->icon, "firefox");
    EXPECT_TRUE(ENTRY->wmClass.empty());

    const auto TRIMMED = CDesktopEntries::parse(DISCORD);
    ASSERT_TRUE(TRIMMED);
    EXPECT_EQ(TRIMMED->name, "Discord");
    EXPECT_EQ(TRIMMED->wmClass, "discord");
}

TEST(DesktopEntries, needsAName) {
    EXPECT_FALSE(CDesktopEntries::parse("[Desktop Entry]\nIcon=x\n"));
    EXPECT_FALSE(CDesktopEntries::parse("[Something Else]\nName=x\n"));
}

TEST(DesktopEntries, prettyNames) {
    EXPECT_EQ(CDesktopEntries::prettyName("org.kde.dolphin"), "Dolphin");
    EXPECT_EQ(CDesktopEntries::prettyName("kitty"), "Kitty");
    EXPECT_EQ(CDesktopEntries::prettyName("weird."), "Weird.");
    EXPECT_EQ(CDesktopEntries::prettyName(""), "Other");
}

class DesktopEntriesTest : public ::testing::Test {
  protected:
    void SetUp() override {
        m_dir = std::filesystem::temp_directory_path() / std::format("hyprwb-test-{:016x}", std::random_device{}() * 0x9E3779B97F4A7C15ULL);
        std::filesystem::create_directories(m_dir / "user");
        std::filesystem::create_directories(m_dir / "system");
    }

    void TearDown() override {
        std::filesystem::remove_all(m_dir);
    }

    void write(const std::string& dir, const std::string& file, std::string_view contents) {
        std::ofstream{m_dir / dir / file} << contents;
    }

    std::vector<std::filesystem::path> dirs() const {
        return {m_dir / "user", m_dir / "system", m_dir / "missing"};
    }

  private:
    std::filesystem::path m_dir;
};

TEST_F(DesktopEntriesTest, findsByIdAndClass) {
    write("system", "firefox.desktop", FIREFOX);
    write("system", "com.discordapp.Discord.desktop", DISCORD);
    write("system", "notes.txt", FIREFOX);

    const CDesktopEntries ENTRIES{dirs()};

    EXPECT_EQ(ENTRIES.find("firefox").name, "Firefox");
    EXPECT_EQ(ENTRIES.find("Firefox").name, "Firefox");
    EXPECT_EQ(ENTRIES.find("discord").icon, "com.discordapp.Discord");
    EXPECT_EQ(ENTRIES.find("com.discordapp.Discord").name, "Discord");
    EXPECT_EQ(ENTRIES.find("notes").name, "Notes");
}

TEST_F(DesktopEntriesTest, userWins) {
    write("user", "firefox.desktop", "[Desktop Entry]\nName=My Firefox\n");
    write("system", "firefox.desktop", FIREFOX);

    EXPECT_EQ(CDesktopEntries{dirs()}.find("firefox").name, "My Firefox");
}

TEST_F(DesktopEntriesTest, fallsBack) {
    const auto ENTRY = CDesktopEntries{dirs()}.find("org.example.Thing");

    EXPECT_EQ(ENTRY.name, "Thing");
    EXPECT_EQ(ENTRY.icon, "org.example.Thing");
    EXPECT_EQ(CDesktopEntries{dirs()}.find("").name, "Other");
}
