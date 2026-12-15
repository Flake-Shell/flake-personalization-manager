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

class ConfigManager;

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
   * @param config Pointer to the configuration manager. May be null in tests.
   */
  explicit MaterialColorManager(ConfigManager* config = nullptr);

  /**
   * @brief Destroys the MaterialColorManager instance.
   */
  virtual ~MaterialColorManager() = default;

  /**
   * @brief Loads the stored seed color from configuration.
   * @return true on success, false on failure.
   */
  bool Initialize();

  /**
   * @brief Generates a seed color from an image.
   * @param image_path Path to the image file.
   * @return Seed color as an uppercase "#RRGGBB" string, or "#2196F3" as
   *         fallback on failure.
   */
  std::string GetSeedColorFromImage(std::string image_path);

  /**
   * @brief Generates and stores a seed color from an image.
   * @param image_path Path to the image file.
   * @return true on success, false on failure.
   */
  bool SetSeedFromImage(std::string image_path);

  /**
   * @brief Returns the stored seed color.
   * @return Stored seed color as "#RRGGBB", or an empty string if unset.
   */
  std::string GetSeedColor() const;

  /**
   * @brief Sets the Material color scheme variant.
   * @param variant Variant name such as "tonal-spot", "content", or "vibrant".
   * @return true on success, false on failure.
   */
  bool SetVariant(const std::string& variant);

  /**
   * @brief Returns the configured Material color scheme variant.
   * @return Canonical variant name such as "tonal-spot".
   */
  std::string GetVariant() const;

 private:
  ConfigManager* config_;
  std::string seed_color_;
  std::string variant_ = "tonal-spot";
};

}  // namespace manager
}  // namespace personalization
}  // namespace flake

#endif  // SRC_MATERIAL_COLOR_MANAGER_MATERIAL_COLOR_MANAGER_H_
