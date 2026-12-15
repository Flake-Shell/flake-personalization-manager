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
 * Qt theme manager for querying and setting QWidget and QtQuick themes.
 */

#ifndef SRC_QT_THEME_MANAGER_QT_THEME_MANAGER_H_
#define SRC_QT_THEME_MANAGER_QT_THEME_MANAGER_H_

#include <string>
#include <vector>

namespace flake {
namespace personalization {
namespace manager {

class ConfigManager;

/**
 * @brief Manages Qt theme settings.
 *
 * This class provides functionality to query installed QWidget styles and
 * QtQuick Controls styles, and set the active themes for light and dark modes.
 */
class QtThemeManager {
 public:
  /**
   * @brief Constructs a QtThemeManager instance.
   * @param config Pointer to the configuration manager. Must outlive this
   *               QtThemeManager instance.
   */
  explicit QtThemeManager(ConfigManager* config);
  ~QtThemeManager() = default;

  QtThemeManager(const QtThemeManager&) = delete;
  QtThemeManager& operator=(const QtThemeManager&) = delete;

  /**
   * @brief Loads configured themes and applies the active themes.
   * @return true on success, false on failure.
   */
  bool Initialize();

  /**
   * @brief Returns a list of installed QWidget styles.
   * @return Vector of style names.
   */
  std::vector<std::string> GetInstalledWidgetThemes() const;

  /**
   * @brief Returns a list of installed QtQuick styles.
   * @return Vector of style names.
   */
  std::vector<std::string> GetInstalledQuickThemes() const;

  /**
   * @brief Returns the currently active QWidget style name.
   * @return Current style name.
   */
  std::string GetCurrentWidgetTheme() const;

  /**
   * @brief Returns the currently active QtQuick style name.
   * @return Current style name.
   */
  std::string GetCurrentQuickTheme() const;

  /**
   * @brief Sets the QWidget themes for light and dark modes.
   * @param light_theme Style name to use in light mode.
   * @param dark_theme Style name to use in dark mode.
   * @return true on success, false on failure.
   */
  bool SetWidgetThemes(const std::string& light_theme,
                       const std::string& dark_theme);

  /**
   * @brief Sets the QtQuick themes for light and dark modes.
   * @param light_theme Style name to use in light mode.
   * @param dark_theme Style name to use in dark mode.
   * @return true on success, false on failure.
   */
  bool SetQuickThemes(const std::string& light_theme,
                      const std::string& dark_theme);

  /**
   * @brief Sets the QWidget theme for light mode.
   * @param theme_name Style name to set.
   * @return true on success, false on failure.
   */
  bool SetLightWidgetTheme(const std::string& theme_name);

  /**
   * @brief Sets the QWidget theme for dark mode.
   * @param theme_name Style name to set.
   * @return true on success, false on failure.
   */
  bool SetDarkWidgetTheme(const std::string& theme_name);

  /**
   * @brief Sets the QtQuick theme for light mode.
   * @param theme_name Style name to set.
   * @return true on success, false on failure.
   */
  bool SetLightQuickTheme(const std::string& theme_name);

  /**
   * @brief Sets the QtQuick theme for dark mode.
   * @param theme_name Style name to set.
   * @return true on success, false on failure.
   */
  bool SetDarkQuickTheme(const std::string& theme_name);

  /**
   * @brief Returns the QWidget style configured for light mode.
   * @return Light mode style name.
   */
  std::string GetLightWidgetTheme() const;

  /**
   * @brief Returns the QWidget style configured for dark mode.
   * @return Dark mode style name.
   */
  std::string GetDarkWidgetTheme() const;

  /**
   * @brief Returns the QtQuick style configured for light mode.
   * @return Light mode style name.
   */
  std::string GetLightQuickTheme() const;

  /**
   * @brief Returns the QtQuick style configured for dark mode.
   * @return Dark mode style name.
   */
  std::string GetDarkQuickTheme() const;

  /**
   * @brief Applies the active themes for the current color scheme.
   * @return true on success, false on failure.
   */
  bool ApplyActiveThemes() const;

 private:
  /**
   * @brief Checks if the system is currently in dark mode.
   * @return true if dark mode is active, false otherwise.
   */
  bool IsDarkMode() const;

  /**
   * @brief Applies the given themes to Qt configuration files.
   * @param widget_theme QWidget style name.
   * @param quick_theme QtQuick style name.
   * @return true on success, false on failure.
   */
  bool ApplyThemes(const std::string& widget_theme,
                   const std::string& quick_theme) const;

  ConfigManager* config_;
  std::string light_widget_theme_;
  std::string dark_widget_theme_;
  std::string light_quick_theme_;
  std::string dark_quick_theme_;
};

}  // namespace manager
}  // namespace personalization
}  // namespace flake

#endif  // SRC_QT_THEME_MANAGER_QT_THEME_MANAGER_H_
