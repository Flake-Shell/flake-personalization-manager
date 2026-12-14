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

#include <memory>
#include <string>
#include <vector>

namespace flake {
namespace personalization {
namespace manager {

class GtkThemeManager;

/**
 * @brief Manages D-Bus service and interfaces.
 *
 * This class handles D-Bus connection, service registration, and exposes
 * interfaces for theme management operations. It delegates theme operations
 * to the provided GtkThemeManager instance.
 */
class DBusManager {
 public:
  /**
   * @brief Constructs a DBusManager instance.
   * @param gtk_theme_manager Pointer to the GTK theme manager to delegate to.
   *                          Must outlive this DBusManager instance.
   */
  explicit DBusManager(GtkThemeManager* gtk_theme_manager);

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

 private:
  class Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace manager
}  // namespace personalization
}  // namespace flake

#endif  // SRC_DBUS_MANAGER_DBUS_MANAGER_H_
