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
 * D-Bus manager for handling D-Bus service registration and interface exposure.
 */

#ifndef SRC_DBUS_MANAGER_DBUS_MANAGER_H_
#define SRC_DBUS_MANAGER_DBUS_MANAGER_H_

#include <atomic>
#include <memory>
#include <string>
#include <vector>

namespace sdbus {
class IConnection;
class IObject;
}  // namespace sdbus

namespace flake {
namespace personalization {
namespace manager {

class CursorThemeManager;
class GtkThemeManager;
class IconThemeManager;
class KvantumThemeManager;
class MaterialColorManager;
class ModeManager;
class QtThemeManager;

/**
 * @brief Manages D-Bus service and interfaces.
 *
 * This class handles D-Bus connection, service registration, and exposes
 * interfaces for theme management operations. It delegates theme operations
 * to the provided theme manager instances.
 */
class DBusManager {
 public:
  /**
   * @brief Constructs a DBusManager instance.
   * @param gtk_manager Pointer to the GTK theme manager to delegate to.
   *                    Must outlive this DBusManager instance.
   * @param icon_manager Pointer to the icon theme manager to delegate to.
   *                     Must outlive this DBusManager instance.
   * @param cursor_manager Pointer to the cursor theme manager to delegate to.
   *                       Must outlive this DBusManager instance.
   * @param qt_manager Pointer to the Qt theme manager to delegate to.
   *                   Must outlive this DBusManager instance.
   * @param kvantum_manager Pointer to the Kvantum theme manager to delegate to.
   *                        Must outlive this DBusManager instance.
   * @param mode_manager Pointer to the mode manager to delegate to.
   *                     Must outlive this DBusManager instance.
   * @param material_color_manager Pointer to the Material color manager to
   *                               delegate to. Must outlive this DBusManager
   *                               instance.
   */
  explicit DBusManager(GtkThemeManager* gtk_manager,
                       IconThemeManager* icon_manager,
                       CursorThemeManager* cursor_manager,
                       QtThemeManager* qt_manager,
                       KvantumThemeManager* kvantum_manager,
                       ModeManager* mode_manager,
                       MaterialColorManager* material_color_manager);

  /**
   * @brief Destroys the DBusManager instance.
   */
  ~DBusManager();

  // Disable copy and move operations.
  DBusManager(const DBusManager&) = delete;
  DBusManager& operator=(const DBusManager&) = delete;
  DBusManager(DBusManager&&) = delete;
  DBusManager& operator=(DBusManager&&) = delete;

  /**
   * @brief Initializes the D-Bus connection and registers services.
   * @return true on success, false on failure.
   */
  bool Initialize();

  /**
   * @brief Checks if the D-Bus connection is active.
   * @return true if connected, false otherwise.
   */
  bool IsConnected() const;

  /**
   * @brief Checks if another instance already owns the service name.
   * @return true if another instance is running, false otherwise.
   */
  bool IsAlreadyRunning() const;

  /**
   * @brief Runs the D-Bus event loop.
   *
   * This method blocks and processes D-Bus messages until Stop() is called.
   */
  void Run();

  /**
   * @brief Stops the D-Bus event loop.
   */
  void Stop();

  /**
   * @brief Synchronizes the Material Shell palette with flake-wm.
   */
  void SyncMaterialColorToFlakeWm();

 private:
  /**
   * @brief Registers the D-Bus vtable with methods and properties.
   */
  void RegisterVTable();

  /**
   * @brief Emits PropertiesChanged for the initial Material color state.
   */
  void EmitMaterialColorProperties();

  /**
   * @brief Gets list of installed GTK themes.
   * @return Vector of theme names.
   */
  std::vector<std::string> GetInstalledGtkThemes();

  /**
   * @brief Gets the current GTK theme.
   * @return Current theme name.
   */
  std::string GetCurrentGtkTheme();

  /**
   * @brief Gets list of installed icon themes.
   * @return Vector of theme names.
   */
  std::vector<std::string> GetInstalledIconThemes();

  /**
   * @brief Gets the current icon theme.
   * @return Current theme name.
   */
  std::string GetCurrentIconTheme();

  /**
   * @brief Gets list of installed cursor themes.
   * @return Vector of theme names.
   */
  std::vector<std::string> GetInstalledCursorThemes();

  /**
   * @brief Gets the current cursor theme.
   * @return Current theme name.
   */
  std::string GetCurrentCursorTheme();

  /**
   * @brief Gets list of installed QWidget themes.
   * @return Vector of theme names.
   */
  std::vector<std::string> GetInstalledQtWidgetThemes();

  /**
   * @brief Gets the current QWidget theme.
   * @return Current theme name.
   */
  std::string GetCurrentQtWidgetTheme();

  /**
   * @brief Gets list of installed QtQuick themes.
   * @return Vector of theme names.
   */
  std::vector<std::string> GetInstalledQtQuickThemes();

  /**
   * @brief Gets the current QtQuick theme.
   * @return Current theme name.
   */
  std::string GetCurrentQtQuickTheme();

  /**
   * @brief Gets list of installed Kvantum themes.
   * @return Vector of theme names.
   */
  std::vector<std::string> GetInstalledKvantumThemes();

  /**
   * @brief Gets the current Kvantum theme.
   * @return Current theme name.
   */
  std::string GetCurrentKvantumTheme();

  /**
   * @brief Gets the current light/dark mode.
   * @return "light" or "dark".
   */
  std::string GetMode();

  /**
   * @brief Sets the light/dark mode.
   * @param mode Mode name, "light" or "dark".
   * @return true on success, false on failure.
   */
  bool SetMode(const std::string& mode);

  /**
   * @brief Gets whether automatic light/dark toggling is enabled.
   * @return true if auto-toggling is enabled.
   */
  bool GetAutoToggleEnabled();

  /**
   * @brief Enables or disables automatic light/dark toggling.
   * @param enabled Whether auto-toggling should be enabled.
   * @return true on success, false on failure.
   */
  bool SetAutoToggleEnabled(bool enabled);

  /**
   * @brief Gets the configured light mode start time.
   * @return Time as an integer in HHMM 24-hour format.
   */
  int GetLightTime();

  /**
   * @brief Gets the configured dark mode start time.
   * @return Time as an integer in HHMM 24-hour format.
   */
  int GetDarkTime();

  /**
   * @brief Sets the automatic toggling schedule.
   * @param light_time Time to switch to light mode in HHMM 24-hour format.
   * @param dark_time Time to switch to dark mode in HHMM 24-hour format.
   * @return true on success, false on failure.
   */
  bool SetAutoToggleSchedule(int light_time, int dark_time);

  /**
   * @brief Sets a wallpaper image and stores the generated seed color.
   * @param image_path Path to the wallpaper image.
   * @return true on success, false on failure.
   */
  bool SetWallpaper(const std::string& image_path);

  /**
   * @brief Gets the stored seed color.
   * @return Seed color as "#RRGGBB", or an empty string if unset.
   */
  std::string GetSeedColor();

  /**
   * @brief Sets the Material color scheme variant.
   * @param variant Variant name such as "tonal-spot", "content", or "vibrant".
   * @return true on success, false on failure.
   */
  bool SetVariant(const std::string& variant);

  /**
   * @brief Gets the configured Material color scheme variant.
   * @return Canonical variant name such as "tonal-spot".
   */
  std::string GetVariant();

  GtkThemeManager* gtk_manager_;
  IconThemeManager* icon_manager_;
  CursorThemeManager* cursor_manager_;
  QtThemeManager* qt_manager_;
  KvantumThemeManager* kvantum_manager_;
  ModeManager* mode_manager_;
  MaterialColorManager* material_color_manager_;
  std::unique_ptr<sdbus::IConnection> connection_;
  std::unique_ptr<sdbus::IObject> adaptor_;
  std::atomic<bool> running_{false};
  bool already_running_ = false;
  bool event_loop_started_ = false;
};

}  // namespace manager
}  // namespace personalization
}  // namespace flake

#endif  // SRC_DBUS_MANAGER_DBUS_MANAGER_H_
