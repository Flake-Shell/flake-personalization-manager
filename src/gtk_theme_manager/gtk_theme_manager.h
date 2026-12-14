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
 * GTK theme manager for querying and setting GTK themes.
 */

#ifndef SRC_GTK_THEME_MANAGER_GTK_THEME_MANAGER_H_
#define SRC_GTK_THEME_MANAGER_GTK_THEME_MANAGER_H_

#include <string>
#include <vector>

namespace flake {
namespace personalization {
namespace manager {

/**
 * @brief Manages GTK theme settings.
 *
 * This class provides functionality to query installed GTK themes
 * and set the active theme for light and dark modes.
 */
class GtkThemeManager {
 public:
  GtkThemeManager();
  ~GtkThemeManager();

  GtkThemeManager(const GtkThemeManager&) = delete;
  GtkThemeManager& operator=(const GtkThemeManager&) = delete;

  /**
   * @brief Initializes the GTK theme manager.
   * @return true on success, false on failure.
   */
  bool Initialize();

  /**
   * @brief Returns a list of installed GTK theme names.
   * @return Vector of theme names.
   */
  std::vector<std::string> GetInstalledThemes() const;

  /**
   * @brief Returns the currently active GTK theme name.
   * @return Current theme name.
   */
  std::string GetCurrentTheme() const;

  /**
   * @brief Sets the GTK themes for light and dark modes.
   * @param light_theme Theme name to use in light mode.
   * @param dark_theme Theme name to use in dark mode.
   * @return true on success, false on failure.
   */
  bool SetThemes(const std::string& light_theme,
                 const std::string& dark_theme);

  /**
   * @brief Sets the GTK theme for light mode.
   * @param theme_name The theme name to set.
   * @return true on success, false on failure.
   */
  bool SetLightModeTheme(const std::string& theme_name);

  /**
   * @brief Sets the GTK theme for dark mode.
   * @param theme_name The theme name to set.
   * @return true on success, false on failure.
   */
  bool SetDarkModeTheme(const std::string& theme_name);

  /**
   * @brief Returns the theme name configured for light mode.
   * @return Light mode theme name.
   */
  std::string GetLightModeTheme() const;

  /**
   * @brief Returns the theme name configured for dark mode.
   * @return Dark mode theme name.
   */
  std::string GetDarkModeTheme() const;

 private:
  struct Impl;
  Impl* impl_;
};

}  // namespace manager
}  // namespace personalization
}  // namespace flake

#endif  // SRC_GTK_THEME_MANAGER_GTK_THEME_MANAGER_H_
