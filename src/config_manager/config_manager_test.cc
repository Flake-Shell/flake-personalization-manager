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
 * Unit tests for the configuration manager.
 */

#include <gtest/gtest.h>
#include <unistd.h>

#include <cstdlib>
#include <filesystem>
#include <string>

#include "src/config_manager/config_manager.h"

namespace flake {
namespace personalization {
namespace manager {
namespace {

/**
 * @brief Test fixture for ConfigManager tests.
 */
class ConfigManagerTest : public ::testing::Test {
 protected:
  void SetUp() override {
    const char* current = std::getenv("XDG_CONFIG_HOME");
    if (current != nullptr) {
      original_xdg_config_home_ = current;
      had_xdg_config_home_ = true;
    }
    temp_dir_ = std::filesystem::temp_directory_path() /
                ("flake_config_manager_test_" + std::to_string(getpid()));
    std::filesystem::remove_all(temp_dir_);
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

 private:
  std::filesystem::path temp_dir_;
  std::string original_xdg_config_home_;
  bool had_xdg_config_home_ = false;
};

TEST_F(ConfigManagerTest, LoadsMissingFileAsEmpty) {  // NOLINT
  ConfigManager config;
  EXPECT_TRUE(config.Load());
  EXPECT_EQ(config.GetString("gtk", "light_theme", "Adwaita"), "Adwaita");
  EXPECT_EQ(config.GetInt("mode", "light_time", 700), 700);
}

TEST_F(ConfigManagerTest, PersistsStringValues) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  ASSERT_TRUE(config.SetString("gtk", "light_theme", "adw-gtk3"));
  ASSERT_TRUE(config.SetString("gtk", "dark_theme", "adw-gtk3-dark"));

  EXPECT_EQ(config.GetString("gtk", "light_theme", ""), "adw-gtk3");
  EXPECT_EQ(config.GetString("gtk", "dark_theme", ""), "adw-gtk3-dark");

  ConfigManager reloaded;
  ASSERT_TRUE(reloaded.Load());
  EXPECT_EQ(reloaded.GetString("gtk", "light_theme", ""), "adw-gtk3");
  EXPECT_EQ(reloaded.GetString("gtk", "dark_theme", ""), "adw-gtk3-dark");
}

TEST_F(ConfigManagerTest, PersistsIntValues) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  ASSERT_TRUE(config.SetInt("mode", "light_time", 700));
  ASSERT_TRUE(config.SetInt("mode", "dark_time", 1900));
  ASSERT_TRUE(config.SetInt("mode", "zero_value", 0));

  EXPECT_EQ(config.GetInt("mode", "light_time", 0), 700);
  EXPECT_EQ(config.GetInt("mode", "dark_time", 0), 1900);
  EXPECT_EQ(config.GetInt("mode", "zero_value", -1), 0);

  ConfigManager reloaded;
  ASSERT_TRUE(reloaded.Load());
  EXPECT_EQ(reloaded.GetInt("mode", "light_time", 0), 700);
  EXPECT_EQ(reloaded.GetInt("mode", "dark_time", 0), 1900);
  EXPECT_EQ(reloaded.GetInt("mode", "zero_value", -1), 0);
}

TEST_F(ConfigManagerTest, ReturnsDefaultForMissingInt) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  EXPECT_EQ(config.GetInt("mode", "missing", 1900), 1900);
}

}  // namespace
}  // namespace manager
}  // namespace personalization
}  // namespace flake
