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

#include <filesystem>
#include <string>

#include "src/material_color_manager/material_color_manager.h"

namespace flake {
namespace personalization {
namespace manager {
namespace {

std::string MakeTempImagePath(const std::string& name) {
  std::filesystem::path path =
      std::filesystem::temp_directory_path() /
      ("flake_material_color_test_" + std::to_string(getpid()) + "_" + name);
  return path.string();
}

TEST(MaterialColorManagerTest, ExtractsSeedColorFromSolidImage) {  // NOLINT
  std::string path = MakeTempImagePath("solid.png");
  QImage image(32, 32, QImage::Format_ARGB32);
  image.fill(QColor(0x33, 0x66, 0x99));
  ASSERT_TRUE(image.save(QString::fromStdString(path), "PNG"));

  MaterialColorManager manager;
  EXPECT_EQ(manager.GetSeedColorFromImage(path), "#336699");
  std::filesystem::remove(path);
}

TEST(MaterialColorManagerTest, ExtractsDominantColorFromImage) {  // NOLINT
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

TEST(MaterialColorManagerTest, ReturnsEmptyForMissingImage) {  // NOLINT
  MaterialColorManager manager;
  EXPECT_EQ(manager.GetSeedColorFromImage("/nonexistent/flake-image.png"), "");
}

TEST(MaterialColorManagerTest, ReturnsEmptyForEmptyPath) {  // NOLINT
  MaterialColorManager manager;
  EXPECT_EQ(manager.GetSeedColorFromImage(""), "");
}

}  // namespace
}  // namespace manager
}  // namespace personalization
}  // namespace flake
