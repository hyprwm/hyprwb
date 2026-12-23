#include <daemon/Storage.hpp>

#include <gtest/gtest.h>

#include <format>
#include <random>

using namespace std::chrono;

constexpr auto DAY  = 2026y / December / 23d;
constexpr auto NEXT = 2026y / December / 24d;

class StorageTest : public ::testing::Test {
  protected:
    void SetUp() override {
        m_dir = std::filesystem::temp_directory_path() / std::format("hyprwb-test-{:016x}", std::random_device{}() * 0x9E3779B97F4A7C15ULL);
        std::filesystem::create_directories(m_dir);
    }

    void TearDown() override {
        std::filesystem::remove_all(m_dir);
    }

    std::filesystem::path path() const {
        // a directory that's not there yet
        return m_dir / "state" / "usage";
    }

    static SDayUsage usage(size_t hour, uint32_t active, uint32_t idle, uint16_t first, uint16_t last) {
        SDayUsage u;
        u.hours[hour] = {.active = active, .idle = idle};
        u.first       = first;
        u.last        = last;
        return u;
    }

  private:
    std::filesystem::path m_dir;
};

TEST_F(StorageTest, keepsDaysAcrossRestarts) {
    const auto DAYS = UsageDays{{DAY, usage(10, 300, 60, 600, 650)}, {NEXT, usage(0, 5, 0, 1, 1)}};

    {
        CStorage storage{path()};
        ASSERT_TRUE(storage.good());
        EXPECT_TRUE(storage.add(DAYS));
    }

    CStorage storage{path()};
    ASSERT_TRUE(storage.good());
    EXPECT_EQ(storage.range(DAY, NEXT), DAYS);
}

TEST_F(StorageTest, addsOnTop) {
    CStorage storage{path()};

    EXPECT_TRUE(storage.add({{DAY, usage(10, 300, 60, 600, 650)}}));
    EXPECT_TRUE(storage.add({{DAY, usage(10, 100, 0, 620, 700)}}));
    EXPECT_TRUE(storage.add({{DAY, usage(9, 50, 0, 590, 599)}}));

    const auto STORED = storage.range(DAY, DAY).at(DAY);
    EXPECT_EQ(STORED.hours[9], (SHourUsage{.active = 50, .idle = 0}));
    EXPECT_EQ(STORED.hours[10], (SHourUsage{.active = 400, .idle = 60}));
    EXPECT_EQ(STORED.first, 590);
    EXPECT_EQ(STORED.last, 700);
}

TEST_F(StorageTest, rangeOnlyHasUsedDays) {
    CStorage storage{path()};

    EXPECT_TRUE(storage.add({{DAY, usage(10, 300, 0, 600, 604)}, {NEXT, {}}}));

    EXPECT_EQ(storage.range(2026y / December / 1d, 2026y / December / 31d).size(), 1U);
    EXPECT_TRUE(storage.range(NEXT, NEXT).empty());
}
