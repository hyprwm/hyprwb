#include <daemon/Settings.hpp>

#include <hyprutils/state/KVStateFile.hpp>

#include <gtest/gtest.h>

#include <format>
#include <random>

using namespace std::chrono_literals;

class SettingsTest : public ::testing::Test {
  protected:
    void SetUp() override {
        m_dir = std::filesystem::temp_directory_path() / std::format("hyprwb-test-{:016x}", std::random_device{}() * 0x9E3779B97F4A7C15ULL);
    }

    void TearDown() override {
        std::filesystem::remove_all(m_dir);
    }

    std::filesystem::path path() const {
        return m_dir / "settings";
    }

  private:
    std::filesystem::path m_dir;
};

TEST_F(SettingsTest, defaultsWhenEmpty) {
    CSettings settings{path()};

    ASSERT_TRUE(settings.good());
    EXPECT_EQ(settings.reminder(REMINDER_BREAK), Reminders::defaults(REMINDER_BREAK));
    EXPECT_EQ(settings.reminder(REMINDER_EYES), Reminders::defaults(REMINDER_EYES));
}

TEST_F(SettingsTest, keepsRemindersAcrossRestarts) {
    const auto EYES = SReminderSettings{.enabled = true, .interval = 30min, .duration = 30s, .sound = true};

    {
        CSettings settings{path()};
        EXPECT_TRUE(settings.setReminder(REMINDER_EYES, EYES));
        EXPECT_TRUE(settings.setReminder(REMINDER_EYES, SReminderSettings{EYES}));
    }

    CSettings settings{path()};
    EXPECT_EQ(settings.reminder(REMINDER_EYES), EYES);
    EXPECT_EQ(settings.reminder(REMINDER_BREAK), Reminders::defaults(REMINDER_BREAK));
}

TEST_F(SettingsTest, rejectsInvalid) {
    CSettings settings{path()};

    EXPECT_FALSE(settings.setReminder(REMINDER_BREAK, {.enabled = true, .interval = 1min, .duration = 20s, .sound = false}));
    EXPECT_FALSE(settings.setReminder(REMINDER_BREAK, {.enabled = true, .interval = 30min, .duration = 30min, .sound = false}));
    EXPECT_EQ(settings.reminder(REMINDER_BREAK), Reminders::defaults(REMINDER_BREAK));
}

TEST_F(SettingsTest, brokenValuesAreDefaults) {
    {
        Hyprutils::State::CKVStateFile file{path()};
        file.insert("reminder.break", {{"enabled", "1"}, {"interval", "nope"}, {"duration", "1"}});
    }

    EXPECT_EQ(CSettings{path()}.reminder(REMINDER_BREAK), Reminders::defaults(REMINDER_BREAK));
}

TEST_F(SettingsTest, keepsTheVolume) {
    {
        CSettings settings{path()};
        EXPECT_EQ(settings.volume(), Reminders::DEFAULT_VOLUME);
        EXPECT_FALSE(settings.setVolume(101));
        EXPECT_TRUE(settings.setVolume(20));
        EXPECT_TRUE(settings.setVolume(25));
    }

    EXPECT_EQ(CSettings{path()}.volume(), 25U);
}
