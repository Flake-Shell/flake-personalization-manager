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
 * Kvantum theme manager for querying and setting Kvantum themes.
 */

#ifndef SRC_KVANTUM_THEME_MANAGER_KVANTUM_THEME_MANAGER_H_
#define SRC_KVANTUM_THEME_MANAGER_KVANTUM_THEME_MANAGER_H_

#include <string>
#include <vector>

namespace flake {
namespace personalization {
namespace manager {

class ConfigManager;

/**
 * @brief Manages Kvantum theme settings.
 *
 * This class provides functionality to query installed Kvantum themes
 * and set the active theme for light and dark modes.
 */
class KvantumThemeManager {
 public:
  /**
   * @brief Constructs a KvantumThemeManager instance.
   * @param config Pointer to the configuration manager. Must outlive this
   *               KvantumThemeManager instance.
   */
  explicit KvantumThemeManager(ConfigManager* config);
  ~KvantumThemeManager() = default;

  KvantumThemeManager(const KvantumThemeManager&) = delete;
  KvantumThemeManager& operator=(const KvantumThemeManager&) = delete;

  /**
   * @brief Loads configured themes and applies the active theme.
   * @return true on success, false on failure.
   */
  bool Initialize();

  /**
   * @brief Returns a list of installed Kvantum theme names.
   * @return Vector of theme names.
   */
  std::vector<std::string> GetInstalledThemes() const;

  /**
   * @brief Returns the currently active Kvantum theme name.
   * @return Current theme name.
   */
  std::string GetCurrentTheme() const;

  /**
   * @brief Sets the Kvantum themes for light and dark modes.
   * @param light_theme Theme name to use in light mode.
   * @param dark_theme Theme name to use in dark mode.
   * @return true on success, false on failure.
   */
  bool SetThemes(const std::string& light_theme,
                 const std::string& dark_theme);

  /**
   * @brief Sets the Kvantum theme for light mode.
   * @param theme_name The theme name to set.
   * @return true on success, false on failure.
   */
  bool SetLightModeTheme(const std::string& theme_name);

  /**
   * @brief Sets the Kvantum theme for dark mode.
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

  /**
   * @brief Applies the configured theme for the current color scheme.
   * @return true on success, false on failure.
   */
  bool ApplyActiveTheme() const;

 private:
  /**
   * @brief Checks if the system is currently in dark mode.
   * @return true if dark mode is active, false otherwise.
   */
  bool IsDarkMode() const;

  /**
   * @brief Applies the given Kvantum theme to kvantum.kvconfig.
   * @param theme_name Theme name to apply.
   * @return true on success, false on failure.
   */
  bool ApplyTheme(const std::string& theme_name) const;

  ConfigManager* config_;
  std::string light_mode_theme_;
  std::string dark_mode_theme_;
};

}  // namespace manager
}  // namespace personalization
}  // namespace flake

#endif  // SRC_KVANTUM_THEME_MANAGER_KVANTUM_THEME_MANAGER_H_
