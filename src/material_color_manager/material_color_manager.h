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
 * Color theme manager for querying material design colors.
 */

#ifndef SRC_MATERIAL_COLOR_MANAGER_MATERIAL_COLOR_MANAGER_H_
#define SRC_MATERIAL_COLOR_MANAGER_MATERIAL_COLOR_MANAGER_H_

#include <string>

namespace flake {
namespace personalization {
namespace manager {

enum class MaterialColorVariants {
  KTonalSpot = 0,
  kContent = 1,
  kExpressive = 2,
  kFidelity = 3,
  kFruitSalad = 4,
  kMonochrome = 5,
  kNeutral = 6,
  kVibrant = 7,
  kRainbow = 8,
};

class MaterialColorManager {
 public:
  /**
   * The default constructor of material color manager.
   */
  explicit MaterialColorManager() = default;

  /**
   * The default destructor of material color manager.
   */
  virtual ~MaterialColorManager() = default;

  /**
   * Generates seed color from an image.
   * @return The generated seed color.
   */
  std::string GetSeedColorFromImage(std::string image_path);
};

}  // namespace manager
}  // namespace personalization
}  // namespace flake

#endif  // SRC_MATERIAL_COLOR_MANAGER_MATERIAL_COLOR_MANAGER_H_
