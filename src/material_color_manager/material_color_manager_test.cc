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
 * Unit tests for the Material Design color manager.
 */

#include <QColor>
#include <QImage>
#include <QString>
#include <gtest/gtest.h>
#include <unistd.h>

#include <cstdlib>
#include <filesystem>
#include <string>

#include "src/config_manager/config_manager.h"
#include "src/material_color_manager/material_color_manager.h"

namespace flake {
namespace personalization {
namespace manager {
namespace {

/**
 * @brief Test fixture for MaterialColorManager tests.
 */
class MaterialColorManagerTest : public ::testing::Test {
 protected:
  void SetUp() override {
    const char* current = std::getenv("XDG_CONFIG_HOME");
    if (current != nullptr) {
      original_xdg_config_home_ = current;
      had_xdg_config_home_ = true;
    }
    temp_dir_ = std::filesystem::temp_directory_path() /
                ("flake_material_color_test_" + std::to_string(getpid()));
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

std::string MakeTempImagePath(const std::string& name) {
  std::filesystem::path path =
      std::filesystem::temp_directory_path() /
      ("flake_material_color_test_" + std::to_string(getpid()) + "_" + name);
  return path.string();
}

TEST_F(MaterialColorManagerTest, ExtractsSeedColorFromSolidImage) {  // NOLINT
  std::string path = MakeTempImagePath("solid.png");
  QImage image(32, 32, QImage::Format_ARGB32);
  image.fill(QColor(0x33, 0x66, 0x99));
  ASSERT_TRUE(image.save(QString::fromStdString(path), "PNG"));

  MaterialColorManager manager;
  EXPECT_EQ(manager.GetSeedColorFromImage(path), "#336699");
  std::filesystem::remove(path);
}

TEST_F(MaterialColorManagerTest, ExtractsDominantColorFromImage) {  // NOLINT
  std::string path = MakeTempImagePath("dominant.png");
  QImage image(32, 32, QImage::Format_ARGB32);
  image.fill(QColor(0x80, 0x80, 0x80));
  for (int y = 0; y < 24; ++y) {
    for (int x = 0; x < 24; ++x) {
      image.setPixelColor(x, y, QColor(0x33, 0x66, 0x99));
    }
  }
  ASSERT_TRUE(image.save(QString::fromStdString(path), "PNG"));

  MaterialColorManager manager;
  EXPECT_EQ(manager.GetSeedColorFromImage(path), "#336699");
  std::filesystem::remove(path);
}

TEST_F(MaterialColorManagerTest, ReturnsFallbackForMissingImage) {  // NOLINT
  MaterialColorManager manager;
  EXPECT_EQ(manager.GetSeedColorFromImage("/nonexistent/flake-image.png"),
            "#2196F3");
}

TEST_F(MaterialColorManagerTest, ReturnsFallbackForEmptyPath) {  // NOLINT
  MaterialColorManager manager;
  EXPECT_EQ(manager.GetSeedColorFromImage(""), "#2196F3");
}

TEST_F(MaterialColorManagerTest, SetSeedFromImagePersistsSeed) {  // NOLINT
  std::string path = MakeTempImagePath("persist.png");
  QImage image(32, 32, QImage::Format_ARGB32);
  image.fill(QColor(0x33, 0x66, 0x99));
  ASSERT_TRUE(image.save(QString::fromStdString(path), "PNG"));

  ConfigManager config;
  ASSERT_TRUE(config.Load());
  MaterialColorManager manager(&config);
  ASSERT_TRUE(manager.Initialize());
  EXPECT_TRUE(manager.SetSeedFromImage(path));
  EXPECT_EQ(manager.GetSeedColor(), "#336699");

  ConfigManager reloaded_config;
  ASSERT_TRUE(reloaded_config.Load());
  MaterialColorManager reloaded(&reloaded_config);
  ASSERT_TRUE(reloaded.Initialize());
  EXPECT_EQ(reloaded.GetSeedColor(), "#336699");
  std::filesystem::remove(path);
}

TEST_F(MaterialColorManagerTest, SetSeedFromImageFailsForMissingImage) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  MaterialColorManager manager(&config);
  ASSERT_TRUE(manager.Initialize());
  EXPECT_FALSE(manager.SetSeedFromImage("/nonexistent/flake-image.png"));
  EXPECT_EQ(manager.GetSeedColor(), "");
}

TEST_F(MaterialColorManagerTest, DefaultVariantIsTonalSpot) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  MaterialColorManager manager(&config);
  ASSERT_TRUE(manager.Initialize());
  EXPECT_EQ(manager.GetVariant(), "tonal-spot");

  ConfigManager reloaded_config;
  ASSERT_TRUE(reloaded_config.Load());
  EXPECT_EQ(reloaded_config.GetString("material_color", "variant", ""),
            "tonal-spot");
}

TEST_F(MaterialColorManagerTest,
       InitializePersistsCanonicalVariant) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  ASSERT_TRUE(config.SetString("material_color", "variant", "invalid"));

  MaterialColorManager manager(&config);
  ASSERT_TRUE(manager.Initialize());
  EXPECT_EQ(manager.GetVariant(), "tonal-spot");

  ConfigManager reloaded_config;
  ASSERT_TRUE(reloaded_config.Load());
  EXPECT_EQ(reloaded_config.GetString("material_color", "variant", ""),
            "tonal-spot");
}

TEST_F(MaterialColorManagerTest, SetVariantPersistsAndCanonicalizes) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  MaterialColorManager manager(&config);
  ASSERT_TRUE(manager.Initialize());
  EXPECT_TRUE(manager.SetVariant("FruitSalad"));
  EXPECT_EQ(manager.GetVariant(), "fruit-salad");

  ConfigManager reloaded_config;
  ASSERT_TRUE(reloaded_config.Load());
  MaterialColorManager reloaded(&reloaded_config);
  ASSERT_TRUE(reloaded.Initialize());
  EXPECT_EQ(reloaded.GetVariant(), "fruit-salad");
}

TEST_F(MaterialColorManagerTest, RejectsInvalidVariant) {  // NOLINT
  ConfigManager config;
  ASSERT_TRUE(config.Load());
  MaterialColorManager manager(&config);
  ASSERT_TRUE(manager.Initialize());
  EXPECT_TRUE(manager.SetVariant("content"));
  EXPECT_FALSE(manager.SetVariant("invalid"));
  EXPECT_EQ(manager.GetVariant(), "content");
}

}  // namespace
}  // namespace manager
}  // namespace personalization
}  // namespace flake
