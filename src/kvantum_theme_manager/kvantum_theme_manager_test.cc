/* Copyright (C) 2026 CharOfString <root@charofstring.cc>
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <https://www.gnu.org/licenses/>.
 * ----------------------------------------------------------------------------
 * Unit tests for the Kvantum theme manager.
 */

#include <gtest/gtest.h>
#include <unistd.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "src/config_manager/config_manager.h"
#include "src/kvantum_theme_manager/kvantum_theme_manager.h"

namespace flake {
namespace personalization {
namespace manager {
namespace {

/**
 * @brief Test fixture for KvantumThemeManager tests.
 */
class KvantumThemeManagerTest : public ::testing::Test {
 protected:
  void SetUp() override {
    const char* current = std::getenv("XDG_CONFIG_HOME");
    if (current != nullptr) {
      original_xdg_config_home_ = current;
      had_xdg_config_home_ = true;
    }
    temp_dir_ = std::filesystem::temp_directory_path() /
                ("flake_kvantum_theme_test_" + std::to_string(getpid()));
    std::filesystem::remove_all(temp_dir_);
    std::filesystem::create_directories(temp_dir_);
    setenv("XDG_CONFIG_HOME", temp_dir_.c_str(), 1);
  }

  void TearDown() override {
    if (had_xdg_config_home_) {
      setenv("XDG_CONFIG_HOME", original_xdg_config_home_.c_str(), 1);
    } else {
      unsetenv("XDG_CONFIG_HOME");
    }
    std::filesystem::remove_all(temp_dir_);
  }

  std::filesystem::path temp_dir_;

 private:
  std::string original_xdg_config_home_;
  bool had_xdg_config_home_ = false;
};

TEST_F(KvantumThemeManagerTest, FindsInstalledUserTheme) {  // NOLINT
  std::filesystem::path theme_dir = temp_dir_ / "Kvantum" / "TestKvTheme";
  std::filesystem::create_directories(theme_dir);
  std::ofstream config_file(theme_dir / "TestKvTheme.kvconfig");
  config_file << "[General]\n";
  config_file.close();

  std::filesystem::path invalid_dir = temp_dir_ / "Kvantum" / "NotATheme";
  std::filesystem::create_directories(invalid_dir);

  ConfigManager config;
  ASSERT_TRUE(config.Load());
  KvantumThemeManager manager(&config);
  std::vector<std::string> themes = manager.GetInstalledThemes();

  EXPECT_NE(std::find(themes.begin(), themes.end(), "TestKvTheme"),
            themes.end());
  EXPECT_EQ(std::find(themes.begin(), themes.end(), "NotATheme"),
            themes.end());
}

TEST_F(KvantumThemeManagerTest, InitializePersistsDefaults) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  KvantumThemeManager manager(&config);
  ASSERT_TRUE(manager.Initialize());

  EXPECT_EQ(manager.GetLightModeTheme(), "Default");
  EXPECT_EQ(manager.GetDarkModeTheme(), "Default");
  EXPECT_EQ(manager.GetCurrentTheme(), "Default");

  ConfigManager reloaded;
  ASSERT_TRUE(reloaded.Load());
  EXPECT_EQ(reloaded.GetString("kvantum", "light_theme", ""), "Default");
  EXPECT_EQ(reloaded.GetString("kvantum", "dark_theme", ""), "Default");
}

TEST_F(KvantumThemeManagerTest, SetThemesPersistsAndReadsBack) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  KvantumThemeManager manager(&config);
  ASSERT_TRUE(manager.Initialize());

  ASSERT_TRUE(manager.SetThemes("KvArc", "KvArcDark"));
  EXPECT_EQ(manager.GetLightModeTheme(), "KvArc");
  EXPECT_EQ(manager.GetDarkModeTheme(), "KvArcDark");

  ConfigManager reloaded;
  ASSERT_TRUE(reloaded.Load());
  EXPECT_EQ(reloaded.GetString("kvantum", "light_theme", ""), "KvArc");
  EXPECT_EQ(reloaded.GetString("kvantum", "dark_theme", ""), "KvArcDark");

  std::string current = manager.GetCurrentTheme();
  EXPECT_TRUE(current == "KvArc" || current == "KvArcDark");
}

}  // namespace
}  // namespace manager
}  // namespace personalization
}  // namespace flake
