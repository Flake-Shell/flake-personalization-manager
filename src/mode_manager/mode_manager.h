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
 * Mode manager for light/dark mode switching and cron auto-toggling.
 */

#ifndef SRC_MODE_MANAGER_MODE_MANAGER_H_
#define SRC_MODE_MANAGER_MODE_MANAGER_H_

#include <string>

namespace flake {
namespace personalization {
namespace manager {

class ConfigManager;
class CursorThemeManager;
class GtkThemeManager;
class IconThemeManager;
class KvantumThemeManager;
class QtThemeManager;

/**
 * @brief Manages system light/dark mode and cron auto-toggling.
 *
 * This class switches the system color scheme and notifies all theme
 * managers to apply the matching light or dark theme. Automatic toggling
 * is implemented with standard user cron jobs.
 */
class ModeManager {
 public:
  /**
   * @brief Constructs a ModeManager instance.
   * @param config Pointer to the configuration manager.
   * @param gtk_manager Pointer to the GTK theme manager.
   * @param icon_manager Pointer to the icon theme manager.
   * @param cursor_manager Pointer to the cursor theme manager.
   * @param qt_manager Pointer to the Qt theme manager.
   * @param kvantum_manager Pointer to the Kvantum theme manager.
   *
   * All pointers must outlive this ModeManager instance.
   */
  ModeManager(ConfigManager* config, GtkThemeManager* gtk_manager,
              IconThemeManager* icon_manager,
              CursorThemeManager* cursor_manager,
              QtThemeManager* qt_manager,
              KvantumThemeManager* kvantum_manager = nullptr);
  ~ModeManager() = default;

  ModeManager(const ModeManager&) = delete;
  ModeManager& operator=(const ModeManager&) = delete;

  /**
   * @brief Loads mode settings, applies the system mode, and updates cron.
   * @return true on success, false on failure.
   */
  bool Initialize();

  /**
   * @brief Returns the current mode.
   * @return "light" or "dark".
   */
  std::string GetMode() const;

  /**
   * @brief Sets the system mode.
   * @param mode Mode name, "light" or "dark".
   * @return true on success, false on failure.
   */
  bool SetMode(const std::string& mode);

  /**
   * @brief Returns whether automatic toggling is enabled.
   * @return true if auto-toggling is enabled.
   */
  bool GetAutoToggleEnabled() const;

  /**
   * @brief Enables or disables automatic toggling.
   * @param enabled Whether auto-toggling should be enabled.
   * @return true on success, false on failure.
   */
  bool SetAutoToggleEnabled(bool enabled);

  /**
   * @brief Returns the configured light mode start time.
   * @return Time as an integer in HHMM 24-hour format.
   */
  int GetLightTime() const;

  /**
   * @brief Returns the configured dark mode start time.
   * @return Time as an integer in HHMM 24-hour format.
   */
  int GetDarkTime() const;

  /**
   * @brief Sets the automatic toggling schedule.
   * @param light_time Time to switch to light mode in HHMM 24-hour format.
   * @param dark_time Time to switch to dark mode in HHMM 24-hour format.
   * @return true on success, false on failure.
   */
  bool SetAutoToggleSchedule(int light_time, int dark_time);

 private:
  /**
   * @brief Applies the scheduled mode for the current time.
   * @return true on success, false on failure.
   */
  bool ApplyScheduledMode();

  /**
   * @brief Applies the active themes in all theme managers.
   * @return true on success, false on failure.
   */
  bool ApplyAllThemeManagers() const;

  ConfigManager* config_;
  GtkThemeManager* gtk_manager_;
  IconThemeManager* icon_manager_;
  CursorThemeManager* cursor_manager_;
  QtThemeManager* qt_manager_;
  KvantumThemeManager* kvantum_manager_;
  bool dark_mode_ = false;
  bool auto_toggle_enabled_ = false;
  int light_time_ = 700;
  int dark_time_ = 1900;
};

}  // namespace manager
}  // namespace personalization
}  // namespace flake

#endif  // SRC_MODE_MANAGER_MODE_MANAGER_H_
