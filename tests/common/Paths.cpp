#include <common/Paths.hpp>

#include <gtest/gtest.h>

#include <cstdlib>
#include <format>
#include <fstream>
#include <random>

// points an environment variable somewhere for a test
class CEnv {
  public:
    CEnv(const char* name, const std::string& value) : m_name(name) {
        if (const auto OLD = getenv(name))
            m_old = OLD;

        setenv(name, value.c_str(), 1);
    }

    ~CEnv() {
        if (m_old)
            setenv(m_name, m_old->c_str(), 1);
        else
            unsetenv(m_name);
    }

  private:
    const char*                m_name;
    std::optional<std::string> m_old;
};

class PathsTest : public ::testing::Test {
  protected:
    void SetUp() override {
        m_dir = std::filesystem::temp_directory_path() / std::format("hyprwb-test-{:016x}", std::random_device{}() * 0x9E3779B97F4A7C15ULL);
        std::filesystem::create_directories(m_dir / "a");
        std::filesystem::create_directories(m_dir / "b");
    }

    void TearDown() override {
        std::filesystem::remove_all(m_dir);
    }

    std::filesystem::path touch(const std::string& file, std::filesystem::perms perms = std::filesystem::perms::owner_read) {
        std::filesystem::create_directories((m_dir / file).parent_path());
        std::ofstream{m_dir / file} << "x";
        std::filesystem::permissions(m_dir / file, perms);
        return m_dir / file;
    }

    std::string dirs() const {
        return std::format("{}::{}", (m_dir / "a").string(), (m_dir / "b").string());
    }

  private:
    std::filesystem::path m_dir;
};

TEST_F(PathsTest, findsExecutables) {
    touch("a/tool");
    const auto TOOL = touch("b/tool", std::filesystem::perms::owner_all);

    CEnv       path{"PATH", dirs()};

    // the first one can't be run
    EXPECT_EQ(Paths::executable("tool"), TOOL);
    EXPECT_FALSE(Paths::executable("missing"));
}

TEST_F(PathsTest, findsData) {
    const auto FIRST = touch("a/sounds/x.oga");
    touch("b/sounds/x.oga");

    CEnv data{"XDG_DATA_DIRS", dirs()};

    EXPECT_EQ(Paths::data("sounds/x.oga"), FIRST);
    EXPECT_FALSE(Paths::data("sounds/y.oga"));
}
