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

#include <chrono>
#include <string>
#include <thread>
#include <vector>

#include "absl/log/absl_log.h"

#include "src/cursor_theme_manager/cursor_theme_manager.h"
#include "src/flake_wm_theme_sync/flake_wm_theme_sync.h"
#include "src/gtk_theme_manager/gtk_theme_manager.h"
#include "src/icon_theme_manager/icon_theme_manager.h"
#include "src/kvantum_theme_manager/kvantum_theme_manager.h"
#include "src/material_color_manager/material_color_manager.h"
#include "src/mode_manager/mode_manager.h"
#include "src/qt_theme_manager/qt_theme_manager.h"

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

DBusManager::DBusManager(GtkThemeManager* gtk,
                         IconThemeManager* icon,
                         CursorThemeManager* cursor, QtThemeManager* qt,
                         KvantumThemeManager* kvantum,
                         ModeManager* mode, MaterialColorManager* material)
    : gtk_manager_(gtk), icon_manager_(icon), cursor_manager_(cursor),
      qt_manager_(qt), kvantum_manager_(kvantum), mode_manager_(mode),
      material_color_manager_(material) {}  // NOLINT

DBusManager::~DBusManager() {
  Stop();
}

bool DBusManager::Initialize() {
  try {
    connection_ = sdbus::createSessionBusConnection(GetDBusServiceName());
    adaptor_ = sdbus::createObject(*connection_, GetDBusObjectPath());

    RegisterVTable();

    return true;
  } catch (const sdbus::Error& e) {
    if (e.getName() == "org.freedesktop.DBus.Error.FileExists") {
      already_running_ = true;
      return false;
    }
    ABSL_LOG(ERROR) << "D-Bus initialization failed: " << e.getMessage();
    return false;
  }
}

bool DBusManager::IsConnected() const { return connection_ != nullptr; }

bool DBusManager::IsAlreadyRunning() const { return already_running_; }

void DBusManager::Run() {
  running_ = true;
  if (connection_) {
    connection_->enterEventLoopAsync();
    event_loop_started_ = true;
    EmitMaterialColorProperties();
  }
  while (running_) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
}

void DBusManager::Stop() {
  running_ = false;
  if (connection_ && event_loop_started_) {
    connection_->leaveEventLoop();
    event_loop_started_ = false;
  }
}

void DBusManager::RegisterVTable() {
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
            return gtk_manager_->SetThemes(light_theme, dark_theme);
          })
          .withInputParamNames("light_theme", "dark_theme")
          .withOutputParamNames("success"),
      sdbus::registerProperty("CurrentGtkTheme")
          .withGetter([this] { return GetCurrentGtkTheme(); }),
      sdbus::registerProperty("LightGtkTheme")
          .withGetter([this] {
            return gtk_manager_->GetLightModeTheme();
          })
          .withSetter([this](const std::string& theme) {
            gtk_manager_->SetLightModeTheme(theme);
          }),
      sdbus::registerProperty("DarkGtkTheme")
          .withGetter([this] {
            return gtk_manager_->GetDarkModeTheme();
          })
          .withSetter([this](const std::string& theme) {
            gtk_manager_->SetDarkModeTheme(theme);
          }),
      sdbus::registerMethod("GetInstalledIconThemes")
          .implementedAs([this] { return GetInstalledIconThemes(); })
          .withOutputParamNames("themes"),
      sdbus::registerMethod("GetCurrentIconTheme")
          .implementedAs([this] { return GetCurrentIconTheme(); })
          .withOutputParamNames("theme"),
      sdbus::registerMethod("SetIconTheme")
          .implementedAs([this](const std::string& light_theme,
                                const std::string& dark_theme) {
            return icon_manager_->SetThemes(light_theme, dark_theme);
          })
          .withInputParamNames("light_theme", "dark_theme")
          .withOutputParamNames("success"),
      sdbus::registerProperty("CurrentIconTheme")
          .withGetter([this] { return GetCurrentIconTheme(); }),
      sdbus::registerProperty("LightIconTheme")
          .withGetter([this] {
            return icon_manager_->GetLightModeTheme();
          })
          .withSetter([this](const std::string& theme) {
            icon_manager_->SetLightModeTheme(theme);
          }),
      sdbus::registerProperty("DarkIconTheme")
          .withGetter([this] {
            return icon_manager_->GetDarkModeTheme();
          })
          .withSetter([this](const std::string& theme) {
            icon_manager_->SetDarkModeTheme(theme);
          }),
      sdbus::registerMethod("GetInstalledCursorThemes")
          .implementedAs([this] { return GetInstalledCursorThemes(); })
          .withOutputParamNames("themes"),
      sdbus::registerMethod("GetCurrentCursorTheme")
          .implementedAs([this] { return GetCurrentCursorTheme(); })
          .withOutputParamNames("theme"),
      sdbus::registerMethod("SetCursorTheme")
          .implementedAs([this](const std::string& light_theme,
                                const std::string& dark_theme) {
            return cursor_manager_->SetThemes(light_theme, dark_theme);
          })
          .withInputParamNames("light_theme", "dark_theme")
          .withOutputParamNames("success"),
      sdbus::registerProperty("CurrentCursorTheme")
          .withGetter([this] { return GetCurrentCursorTheme(); }),
      sdbus::registerProperty("LightCursorTheme")
          .withGetter([this] {
            return cursor_manager_->GetLightModeTheme();
          })
          .withSetter([this](const std::string& theme) {
            cursor_manager_->SetLightModeTheme(theme);
          }),
      sdbus::registerProperty("DarkCursorTheme")
          .withGetter([this] {
            return cursor_manager_->GetDarkModeTheme();
          })
          .withSetter([this](const std::string& theme) {
            cursor_manager_->SetDarkModeTheme(theme);
          }),
      sdbus::registerMethod("GetInstalledQtWidgetThemes")
          .implementedAs([this] { return GetInstalledQtWidgetThemes(); })
          .withOutputParamNames("themes"),
      sdbus::registerMethod("GetCurrentQtWidgetTheme")
          .implementedAs([this] { return GetCurrentQtWidgetTheme(); })
          .withOutputParamNames("theme"),
      sdbus::registerMethod("SetQtWidgetTheme")
          .implementedAs([this](const std::string& light_theme,
                                const std::string& dark_theme) {
            return qt_manager_->SetWidgetThemes(light_theme, dark_theme);
          })
          .withInputParamNames("light_theme", "dark_theme")
          .withOutputParamNames("success"),
      sdbus::registerProperty("CurrentQtWidgetTheme")
          .withGetter([this] { return GetCurrentQtWidgetTheme(); }),
      sdbus::registerProperty("LightQtWidgetTheme")
          .withGetter([this] { return qt_manager_->GetLightWidgetTheme(); })
          .withSetter([this](const std::string& theme) {
            qt_manager_->SetLightWidgetTheme(theme);
          }),
      sdbus::registerProperty("DarkQtWidgetTheme")
          .withGetter([this] { return qt_manager_->GetDarkWidgetTheme(); })
          .withSetter([this](const std::string& theme) {
            qt_manager_->SetDarkWidgetTheme(theme);
          }),
      sdbus::registerMethod("GetInstalledQtQuickThemes")
          .implementedAs([this] { return GetInstalledQtQuickThemes(); })
          .withOutputParamNames("themes"),
      sdbus::registerMethod("GetCurrentQtQuickTheme")
          .implementedAs([this] { return GetCurrentQtQuickTheme(); })
          .withOutputParamNames("theme"),
      sdbus::registerMethod("SetQtQuickTheme")
          .implementedAs([this](const std::string& light_theme,
                                const std::string& dark_theme) {
            return qt_manager_->SetQuickThemes(light_theme, dark_theme);
          })
          .withInputParamNames("light_theme", "dark_theme")
          .withOutputParamNames("success"),
      sdbus::registerProperty("CurrentQtQuickTheme")
          .withGetter([this] { return GetCurrentQtQuickTheme(); }),
      sdbus::registerProperty("LightQtQuickTheme")
          .withGetter([this] { return qt_manager_->GetLightQuickTheme(); })
          .withSetter([this](const std::string& theme) {
            qt_manager_->SetLightQuickTheme(theme);
          }),
      sdbus::registerProperty("DarkQtQuickTheme")
          .withGetter([this] { return qt_manager_->GetDarkQuickTheme(); })
          .withSetter([this](const std::string& theme) {
            qt_manager_->SetDarkQuickTheme(theme);
          }),
      sdbus::registerMethod("GetInstalledKvantumThemes")
          .implementedAs([this] { return GetInstalledKvantumThemes(); })
          .withOutputParamNames("themes"),
      sdbus::registerMethod("GetCurrentKvantumTheme")
          .implementedAs([this] { return GetCurrentKvantumTheme(); })
          .withOutputParamNames("theme"),
      sdbus::registerMethod("SetKvantumTheme")
          .implementedAs([this](const std::string& light_theme,
                                const std::string& dark_theme) {
            return kvantum_manager_->SetThemes(light_theme, dark_theme);
          })
          .withInputParamNames("light_theme", "dark_theme")
          .withOutputParamNames("success"),
      sdbus::registerProperty("CurrentKvantumTheme")
          .withGetter([this] { return GetCurrentKvantumTheme(); }),
      sdbus::registerProperty("LightKvantumTheme")
          .withGetter([this] {
            return kvantum_manager_->GetLightModeTheme();
          })
          .withSetter([this](const std::string& theme) {
            kvantum_manager_->SetLightModeTheme(theme);
          }),
      sdbus::registerProperty("DarkKvantumTheme")
          .withGetter([this] {
            return kvantum_manager_->GetDarkModeTheme();
          })
          .withSetter([this](const std::string& theme) {
            kvantum_manager_->SetDarkModeTheme(theme);
          }),
      sdbus::registerMethod("GetMode")
          .implementedAs([this] { return GetMode(); })
          .withOutputParamNames("mode"),
      sdbus::registerMethod("SetMode")
          .implementedAs([this](const std::string& mode) {
            return SetMode(mode);
          })
          .withInputParamNames("mode")
          .withOutputParamNames("success"),
      sdbus::registerMethod("GetAutoToggleEnabled")
          .implementedAs([this] { return GetAutoToggleEnabled(); })
          .withOutputParamNames("enabled"),
      sdbus::registerMethod("SetAutoToggleEnabled")
          .implementedAs([this](bool enabled) {
            return SetAutoToggleEnabled(enabled);
          })
          .withInputParamNames("enabled")
          .withOutputParamNames("success"),
      sdbus::registerMethod("GetLightTime")
          .implementedAs([this] { return GetLightTime(); })
          .withOutputParamNames("time"),
      sdbus::registerMethod("GetDarkTime")
          .implementedAs([this] { return GetDarkTime(); })
          .withOutputParamNames("time"),
      sdbus::registerMethod("SetAutoToggleSchedule")
          .implementedAs([this](int light_time, int dark_time) {
            return SetAutoToggleSchedule(light_time, dark_time);
          })
          .withInputParamNames("light_time", "dark_time")
          .withOutputParamNames("success"),
      sdbus::registerProperty("CurrentMode")
          .withGetter([this] { return GetMode(); }),
      sdbus::registerProperty("AutoToggleEnabled")
          .withGetter([this] { return GetAutoToggleEnabled(); })
          .withSetter([this](bool enabled) {
            SetAutoToggleEnabled(enabled);
          }),
      sdbus::registerProperty("LightTime")
          .withGetter([this] { return GetLightTime(); }),
      sdbus::registerProperty("DarkTime")
          .withGetter([this] { return GetDarkTime(); }),
      sdbus::registerMethod("SetWallpaper")
          .implementedAs([this](const std::string& image_path) {
            return SetWallpaper(image_path);
          })
          .withInputParamNames("image_path")
          .withOutputParamNames("success"),
      sdbus::registerMethod("GetSeedColor")
          .implementedAs([this] { return GetSeedColor(); })
          .withOutputParamNames("seed_color"),
      sdbus::registerProperty("SeedColor")
          .withGetter([this] { return GetSeedColor(); }),
      sdbus::registerSignal("SeedChanged")
          .withParameters<std::string>("seed_color"),
      sdbus::registerMethod("SetVariant")
          .implementedAs([this](const std::string& variant) {
            return SetVariant(variant);
          })
          .withInputParamNames("variant")
          .withOutputParamNames("success"),
      sdbus::registerMethod("GetVariant")
          .implementedAs([this] { return GetVariant(); })
          .withOutputParamNames("variant"),
      sdbus::registerProperty("Variant")
          .withGetter([this] { return GetVariant(); })
          .withSetter([this](const std::string& variant) {
            SetVariant(variant);
          }),
      sdbus::registerSignal("VariantChanged")
          .withParameters<std::string>("variant"),
  }).forInterface(DBusInterface);
}

void DBusManager::EmitMaterialColorProperties() {
  if (!adaptor_) {
    return;
  }
  std::vector<sdbus::PropertyName> changed_properties;
  changed_properties.emplace_back("SeedColor");
  changed_properties.emplace_back("Variant");
  adaptor_->emitPropertiesChangedSignal(DBusInterface, changed_properties);
}

std::vector<std::string> DBusManager::GetInstalledGtkThemes() {
  return gtk_manager_->GetInstalledThemes();
}

std::string DBusManager::GetCurrentGtkTheme() {
  return gtk_manager_->GetCurrentTheme();
}

std::vector<std::string> DBusManager::GetInstalledIconThemes() {
  return icon_manager_->GetInstalledThemes();
}

std::string DBusManager::GetCurrentIconTheme() {
  return icon_manager_->GetCurrentTheme();
}

std::vector<std::string> DBusManager::GetInstalledCursorThemes() {
  return cursor_manager_->GetInstalledThemes();
}

std::string DBusManager::GetCurrentCursorTheme() {
  return cursor_manager_->GetCurrentTheme();
}

std::vector<std::string> DBusManager::GetInstalledQtWidgetThemes() {
  return qt_manager_->GetInstalledWidgetThemes();
}

std::string DBusManager::GetCurrentQtWidgetTheme() {
  return qt_manager_->GetCurrentWidgetTheme();
}

std::vector<std::string> DBusManager::GetInstalledQtQuickThemes() {
  return qt_manager_->GetInstalledQuickThemes();
}

std::string DBusManager::GetCurrentQtQuickTheme() {
  return qt_manager_->GetCurrentQuickTheme();
}

std::vector<std::string> DBusManager::GetInstalledKvantumThemes() {
  return kvantum_manager_->GetInstalledThemes();
}

std::string DBusManager::GetCurrentKvantumTheme() {
  return kvantum_manager_->GetCurrentTheme();
}

std::string DBusManager::GetMode() { return mode_manager_->GetMode(); }

bool DBusManager::SetMode(const std::string& mode) {
  return mode_manager_->SetMode(mode);
}

bool DBusManager::GetAutoToggleEnabled() {
  return mode_manager_->GetAutoToggleEnabled();
}

bool DBusManager::SetAutoToggleEnabled(bool enabled) {
  return mode_manager_->SetAutoToggleEnabled(enabled);
}

int DBusManager::GetLightTime() {
  return mode_manager_->GetLightTime();
}

int DBusManager::GetDarkTime() {
  return mode_manager_->GetDarkTime();
}

bool DBusManager::SetAutoToggleSchedule(int light_time, int dark_time) {
  return mode_manager_->SetAutoToggleSchedule(light_time, dark_time);
}

bool DBusManager::SetWallpaper(const std::string& image_path) {
  std::string previous_seed = material_color_manager_->GetSeedColor();
  if (!material_color_manager_->SetSeedFromImage(image_path)) {
    return false;
  }
  std::string seed_color = material_color_manager_->GetSeedColor();
  if (seed_color != previous_seed) {
    adaptor_->emitSignal("SeedChanged")
        .onInterface(DBusInterface)
        .withArguments(seed_color);
    std::vector<sdbus::PropertyName> changed_properties;
    changed_properties.emplace_back("SeedColor");
    adaptor_->emitPropertiesChangedSignal(DBusInterface, changed_properties);
    FlakeWmThemeSync sync;
    sync.SyncSeed(seed_color);
  }
  return true;
}

std::string DBusManager::GetSeedColor() {
  return material_color_manager_->GetSeedColor();
}

bool DBusManager::SetVariant(const std::string& variant) {
  std::string previous_variant = material_color_manager_->GetVariant();
  if (!material_color_manager_->SetVariant(variant)) {
    return false;
  }
  std::string current_variant = material_color_manager_->GetVariant();
  if (current_variant != previous_variant) {
    adaptor_->emitSignal("VariantChanged")
        .onInterface(DBusInterface)
        .withArguments(current_variant);
    std::vector<sdbus::PropertyName> changed_properties;
    changed_properties.emplace_back("Variant");
    adaptor_->emitPropertiesChangedSignal(DBusInterface, changed_properties);
    FlakeWmThemeSync sync;
    sync.SyncVariant(current_variant);
  }
  return true;
}

std::string DBusManager::GetVariant() {
  return material_color_manager_->GetVariant();
}

void DBusManager::SyncMaterialColorToFlakeWm() {
  FlakeWmThemeSync sync;
  sync.SyncAll(material_color_manager_->GetSeedColor(),
               material_color_manager_->GetVariant());
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
