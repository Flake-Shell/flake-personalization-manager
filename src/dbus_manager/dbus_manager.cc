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
 * Implementation of the D-Bus manager.
 */

#include "src/dbus_manager/dbus_manager.h"

#include <sdbus-c++/sdbus-c++.h>
#include <sdbus-c++/VTableItems.h>

#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "src/gtk_theme_manager/gtk_theme_manager.h"

namespace flake {
namespace personalization {
namespace manager {

namespace {
const sdbus::ServiceName& GetDBusServiceName() {
  static const sdbus::ServiceName ServiceNameInstance(
      "org.flake.PersonalizationManager");
  return ServiceNameInstance;
}

const sdbus::ObjectPath& GetDBusObjectPath() {
  static const sdbus::ObjectPath ObjectPathInstance(
      "/org/flake/PersonalizationManager");
  return ObjectPathInstance;
}

constexpr char DBusInterface[] = "org.flake.PersonalizationManager";
}  // namespace

/**
 * @brief Implementation details for DBusManager.
 */
class DBusManager::Impl {
 public:
  explicit Impl(GtkThemeManager* gtk_theme_manager)
      : gtk_theme_manager_(gtk_theme_manager), running_(false) {}

  /**
   * @brief Initializes the D-Bus connection.
   * @return true on success, false on failure.
   */
  bool Initialize() {
    try {
      connection_ = sdbus::createSessionBusConnection(GetDBusServiceName());
      adaptor_ = sdbus::createObject(*connection_, GetDBusObjectPath());

      RegisterVTable();

      connection_->enterEventLoopAsync();
      return true;
    } catch (const sdbus::Error& e) {
      if (e.getName() == "org.freedesktop.DBus.Error.FileExists") {
        already_running_ = true;
        return false;
      }
      std::cerr << "D-Bus initialization failed: " << e.getMessage()
                << '\n';
      return false;
    }
  }

  /**
   * @brief Checks if connected to D-Bus.
   * @return true if connected, false otherwise.
   */
  bool IsConnected() const { return connection_ != nullptr; }

  /**
   * @brief Checks if another instance already owns the service name.
   * @return true if another instance is running, false otherwise.
   */
  bool IsAlreadyRunning() const { return already_running_; }

  /**
   * @brief Runs the D-Bus event loop (blocking).
   */
  void Run() {
    running_ = true;
    while (running_) {
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
  }

  /**
   * @brief Stops the D-Bus event loop.
   */
  void Stop() {
    running_ = false;
    if (connection_) {
      connection_->leaveEventLoop();
    }
  }

 private:
  /**
   * @brief Registers the D-Bus vtable with methods and properties.
   */
  void RegisterVTable() {
    adaptor_->addVTable({
        sdbus::registerMethod("GetInstalledGtkThemes")
            .implementedAs([this] { return GetInstalledGtkThemes(); })
            .withOutputParamNames("themes"),
        sdbus::registerMethod("GetCurrentGtkTheme")
            .implementedAs([this] { return GetCurrentGtkTheme(); })
            .withOutputParamNames("theme"),
        sdbus::registerMethod("SetGtkTheme")
            .implementedAs([this](const std::string& light_theme,
                                  const std::string& dark_theme) {
              return gtk_theme_manager_->SetThemes(light_theme, dark_theme);
            })
            .withInputParamNames("light_theme", "dark_theme")
            .withOutputParamNames("success"),
        sdbus::registerProperty("CurrentGtkTheme")
            .withGetter([this] { return GetCurrentGtkTheme(); }),
        sdbus::registerProperty("LightGtkTheme")
            .withGetter([this] {
              return gtk_theme_manager_->GetLightModeTheme();
            })
            .withSetter([this](const std::string& theme) {
              gtk_theme_manager_->SetLightModeTheme(theme);
            }),
        sdbus::registerProperty("DarkGtkTheme")
            .withGetter([this] {
              return gtk_theme_manager_->GetDarkModeTheme();
            })
            .withSetter([this](const std::string& theme) {
              gtk_theme_manager_->SetDarkModeTheme(theme);
            }),
    }).forInterface(DBusInterface);
  }

  /**
   * @brief Gets list of installed GTK themes.
   * @return Vector of theme names.
   */
  std::vector<std::string> GetInstalledGtkThemes() {
    return gtk_theme_manager_->GetInstalledThemes();
  }

  /**
   * @brief Gets the current GTK theme.
   * @return Current theme name.
   */
  std::string GetCurrentGtkTheme() {
    return gtk_theme_manager_->GetCurrentTheme();
  }

  GtkThemeManager* gtk_theme_manager_;
  std::unique_ptr<sdbus::IConnection> connection_;
  std::unique_ptr<sdbus::IObject> adaptor_;
  std::atomic<bool> running_;
  bool already_running_ = false;
};

DBusManager::DBusManager(GtkThemeManager* gtk_theme_manager)
    : impl_(std::make_unique<Impl>(gtk_theme_manager)) {}

DBusManager::~DBusManager() {
  if (impl_) {
    impl_->Stop();
  }
}

bool DBusManager::Initialize() { return impl_->Initialize(); }

bool DBusManager::IsConnected() const { return impl_->IsConnected(); }

bool DBusManager::IsAlreadyRunning() const {
  return impl_->IsAlreadyRunning();
}

void DBusManager::Run() { impl_->Run(); }

void DBusManager::Stop() { impl_->Stop(); }

}  // namespace manager
}  // namespace personalization
}  // namespace flake
