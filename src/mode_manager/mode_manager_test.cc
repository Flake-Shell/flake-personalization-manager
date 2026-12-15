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
 * Unit tests for the mode manager.
 */

#include <gtest/gtest.h>
#include <unistd.h>

#include <cstdlib>
#include <filesystem>
#include <string>

#include "src/config_manager/config_manager.h"
#include "src/mode_manager/mode_manager.h"

namespace flake {
namespace personalization {
namespace manager {
namespace {

/**
 * @brief Test fixture for ModeManager tests.
 */
class ModeManagerTest : public ::testing::Test {
 protected:
  void SetUp() override {
    const char* current = std::getenv("XDG_CONFIG_HOME");
    if (current != nullptr) {
      original_xdg_config_home_ = current;
      had_xdg_config_home_ = true;
    }
    temp_dir_ = std::filesystem::temp_directory_path() /
                ("flake_mode_manager_test_" + std::to_string(getpid()));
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

TEST_F(ModeManagerTest, RejectsInvalidMode) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  ModeManager mode(&config, nullptr, nullptr, nullptr, nullptr);
  EXPECT_FALSE(mode.SetMode("invalid"));
  EXPECT_EQ(mode.GetMode(), "light");
}

TEST_F(ModeManagerTest, SetsAndValidatesSchedule) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  ModeManager mode(&config, nullptr, nullptr, nullptr, nullptr);

  EXPECT_EQ(mode.GetLightTime(), 700);
  EXPECT_EQ(mode.GetDarkTime(), 1900);

  EXPECT_TRUE(mode.SetAutoToggleSchedule(700, 1900));
  EXPECT_EQ(mode.GetLightTime(), 700);
  EXPECT_EQ(mode.GetDarkTime(), 1900);

  EXPECT_TRUE(mode.SetAutoToggleSchedule(12, 1700));
  EXPECT_EQ(mode.GetLightTime(), 12);
  EXPECT_EQ(mode.GetDarkTime(), 1700);

  EXPECT_FALSE(mode.SetAutoToggleSchedule(2400, 1900));
  EXPECT_FALSE(mode.SetAutoToggleSchedule(1260, 1900));
  EXPECT_FALSE(mode.SetAutoToggleSchedule(-1, 1900));
  EXPECT_EQ(mode.GetLightTime(), 12);
  EXPECT_EQ(mode.GetDarkTime(), 1700);
}

}  // namespace
}  // namespace manager
}  // namespace personalization
}  // namespace flake
