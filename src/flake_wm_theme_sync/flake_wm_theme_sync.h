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
 * Synchronizes Material Shell colors with the flake-wm compositor.
 */

#ifndef SRC_FLAKE_WM_THEME_SYNC_FLAKE_WM_THEME_SYNC_H_
#define SRC_FLAKE_WM_THEME_SYNC_FLAKE_WM_THEME_SYNC_H_

#include <cstdint>
#include <string>

namespace flake {
namespace personalization {
namespace manager {

/**
 * @brief Synchronizes seed color and variant with flake-wm Material Shell.
 */
class FlakeWmThemeSync {
 public:
  FlakeWmThemeSync() = default;
  ~FlakeWmThemeSync() = default;

  FlakeWmThemeSync(const FlakeWmThemeSync&) = delete;
  FlakeWmThemeSync& operator=(const FlakeWmThemeSync&) = delete;

  /**
   * @brief Updates both seed color and variant in flake-wm.
   * @param seed_color Seed color in "#RRGGBB" format.
   * @param variant Material color scheme variant name.
   * @return true on success, false if flake-wm is unavailable or rejects it.
   */
  bool SyncAll(const std::string& seed_color,
               const std::string& variant) const;

  /**
   * @brief Updates only the seed color in flake-wm.
   * @param seed_color Seed color in "#RRGGBB" format.
   * @return true on success, false if flake-wm is unavailable or rejects it.
   */
  bool SyncSeed(const std::string& seed_color) const;

  /**
   * @brief Updates only the variant in flake-wm.
   * @param variant Material color scheme variant name.
   * @return true on success, false if flake-wm is unavailable or rejects it.
   */
  bool SyncVariant(const std::string& variant) const;

 private:
  bool SyncSelected(const std::string& seed_color,
                    const std::string& variant, bool update_seed,
                    bool update_variant) const;
};

}  // namespace manager
}  // namespace personalization
}  // namespace flake

#endif  // SRC_FLAKE_WM_THEME_SYNC_FLAKE_WM_THEME_SYNC_H_
