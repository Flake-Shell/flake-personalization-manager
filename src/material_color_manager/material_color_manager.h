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
 * Color theme manager for generating Material Design color schemes.
 */

#ifndef SRC_MATERIAL_COLOR_MANAGER_MATERIAL_COLOR_MANAGER_H_
#define SRC_MATERIAL_COLOR_MANAGER_MATERIAL_COLOR_MANAGER_H_

#include <cstdint>
#include <string>

namespace flake {
namespace personalization {
namespace manager {

/**
 * @brief Material Design color scheme variants.
 */
enum class MaterialColorVariants : std::uint8_t {
  KTonalSpot = 0,
  KContent = 1,
  KExpressive = 2,
  KFidelity = 3,
  KFruitSalad = 4,
  KMonochrome = 5,
  KNeutral = 6,
  KVibrant = 7,
  KRainbow = 8,
};

/**
 * @brief Manages Material Design color scheme generation.
 */
class MaterialColorManager {
 public:
  /**
   * @brief Constructs a MaterialColorManager instance.
   */
  explicit MaterialColorManager() = default;

  /**
   * @brief Destroys the MaterialColorManager instance.
   */
  virtual ~MaterialColorManager() = default;

  /**
   * @brief Generates a seed color from an image.
   * @param image_path Path to the image file.
   * @return Seed color as an uppercase "#RRGGBB" string, or an empty string
   *         on failure.
   */
  std::string GetSeedColorFromImage(std::string image_path);
};

}  // namespace manager
}  // namespace personalization
}  // namespace flake

#endif  // SRC_MATERIAL_COLOR_MANAGER_MATERIAL_COLOR_MANAGER_H_
