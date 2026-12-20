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
 * Implementation of the cursor theme manager.
 */

#include "src/cursor_theme_manager/cursor_theme_manager.h"

#include <gio/gio.h>
#include <glib-object.h>
#include <glib.h>
#include <systemd/sd-bus.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "absl/log/absl_log.h"

#include "src/config_manager/config_manager.h"

namespace flake {
namespace personalization {
namespace manager {

namespace fs = std::filesystem;

namespace {
constexpr char KGSettingsSchema[] = "org.gnome.desktop.interface";
constexpr char KCursorThemeKey[] = "cursor-theme";
constexpr char KColorSchemeKey[] = "color-scheme";
constexpr char KDarkModeValue[] = "prefer-dark";
constexpr char KConfigGroup[] = "cursor";
constexpr char KLightThemeKey[] = "light_theme";
constexpr char KDarkThemeKey[] = "dark_theme";
constexpr char KCursorSizeKey[] = "cursor-size";
constexpr uint32_t KDefaultCursorSize = 24;
constexpr char KWlcomServiceName[] = "com.kylin.Wlcom";
constexpr char KWlcomSeatObjectPath[] = "/com/kylin/Wlcom/Seat";
constexpr char KWlcomSeatInterface[] = "com.kylin.Wlcom.Seat";
constexpr uint64_t KCallTimeoutUsec = 1000000;

// Reads the configured cursor size from gsettings.
uint32_t ReadCursorSize() {
  GSettings* settings = g_settings_new(KGSettingsSchema);
  gint size = g_settings_get_int(settings, KCursorSizeKey);
  g_object_unref(settings);

  if (size <= 0) {
    return KDefaultCursorSize;
  }
  return static_cast<uint32_t>(size);
}

// Applies the cursor theme to all FlakeWM seats via com.kylin.Wlcom.Seat.
void SyncCursorToFlakeWm(const std::string& theme_name, uint32_t size) {
  sd_bus* bus = nullptr;
  int result = sd_bus_open_user(&bus);
  if (result < 0) {
    ABSL_LOG(INFO) << "Failed to open session bus: "
                   << std::strerror(-result);
    return;
  }

  (void)sd_bus_set_method_call_timeout(bus, KCallTimeoutUsec);
  sd_bus_error error = SD_BUS_ERROR_NULL;
  sd_bus_message* reply = nullptr;

  result = sd_bus_call_method(bus, KWlcomServiceName, KWlcomSeatObjectPath,
                              KWlcomSeatInterface, "ListAllSeats", &error,
                              &reply, "");
  if (result < 0) {
    ABSL_LOG(INFO) << "FlakeWM Seat interface is not available: "
                   << (error.message != nullptr ? error.message
                                                : std::strerror(-result));
    sd_bus_error_free(&error);
    sd_bus_unref(bus);
    return;
  }
  sd_bus_error_free(&error);

  std::vector<std::string> seats;
  result = sd_bus_message_enter_container(reply, 'a', "(ss)");
  if (result >= 0) {
    while ((result = sd_bus_message_enter_container(reply, 'r', "ss")) > 0) {
      const char* seat_name = nullptr;
      const char* seat_json = nullptr;
      if (sd_bus_message_read(reply, "ss", &seat_name, &seat_json) >= 0 &&
          seat_name != nullptr && seat_name[0] != '\0') {
        seats.emplace_back(seat_name);
      }
      sd_bus_message_exit_container(reply);
    }
    sd_bus_message_exit_container(reply);
  }
  sd_bus_message_unref(reply);

  for (const std::string& seat : seats) {
    sd_bus_error set_error = SD_BUS_ERROR_NULL;
    result = sd_bus_call_method(bus, KWlcomServiceName, KWlcomSeatObjectPath,
                                KWlcomSeatInterface, "SetCursor", &set_error,
                                nullptr, "ssu", seat.c_str(),
                                theme_name.c_str(), size);
    if (result < 0) {
      ABSL_LOG(WARNING) << "Failed to set FlakeWM cursor for seat " << seat
                        << ": "
                        << (set_error.message != nullptr
                                ? set_error.message
                                : std::strerror(-result));
    }
    sd_bus_error_free(&set_error);
  }

  sd_bus_unref(bus);
}

// Reads a string value from gsettings.
std::string ReadSetting(const char* key, const char* fallback) {
  GSettings* settings = g_settings_new(KGSettingsSchema);
  gchar* value = g_settings_get_string(settings, key);
  std::string result = fallback;
  if (value != nullptr) {
    result = value;
  }
  g_free(value);
  g_object_unref(settings);
  return result;
}

// Writes a string value to gsettings.
bool WriteSetting(const char* key, const std::string& value) {
  GSettings* settings = g_settings_new(KGSettingsSchema);
  gboolean success = g_settings_set_string(settings, key, value.c_str());
  if (success != FALSE) {
    g_settings_apply(settings);

    // Sync GTK theme immediately.
    g_settings_sync();
  }
  g_object_unref(settings);
  return success != FALSE;
}

// Common directories where cursor themes are installed.
std::vector<fs::path> GetThemeDirectories() {
  std::vector<fs::path> dirs;

  // System-wide themes.
  dirs.emplace_back("/usr/share/icons");
  dirs.emplace_back("/usr/local/share/icons");
  dirs.emplace_back("/usr/share/cursors/xcursor");
  dirs.emplace_back("/usr/local/share/cursors/xcursor");

  // User-specific themes.
  const char* home = std::getenv("HOME");
  if (home != nullptr) {
    std::string home_dir(home);
    if (!home_dir.empty()) {
      dirs.emplace_back(home_dir + "/.icons");
      dirs.emplace_back(home_dir + "/.local/share/icons");
      dirs.emplace_back(home_dir + "/.local/share/cursors/xcursor");
    }
  }

  return dirs;
}

// Checks if a directory is a valid cursor theme.
bool IsValidThemeDirectory(const fs::path& dir) {
  // A valid cursor theme contains a cursors directory.
  return fs::is_directory(dir / "cursors");
}
}  // namespace

CursorThemeManager::CursorThemeManager(ConfigManager* config)
    : config_(config) {}

bool CursorThemeManager::Initialize() {
  if (config_ == nullptr) {
    return false;
  }

  // Load configured themes or keep the current theme as the default.
  std::string current_theme = GetCurrentTheme();
  light_mode_theme_ = config_->GetString(KConfigGroup, KLightThemeKey,
                                         current_theme);
  dark_mode_theme_ = config_->GetString(KConfigGroup, KDarkThemeKey,
                                        current_theme);

  // Persist defaults so the configuration file is created.
  bool light_saved = config_->SetString(KConfigGroup, KLightThemeKey,
                                        light_mode_theme_);
  bool dark_saved = config_->SetString(KConfigGroup, KDarkThemeKey,
                                       dark_mode_theme_);
  if (!light_saved || !dark_saved) {
    return false;
  }

  // Apply the theme for the current color scheme on startup.
  return ApplyActiveTheme();
}

std::vector<std::string> CursorThemeManager::GetInstalledThemes() const {
  std::vector<std::string> themes;
  auto dirs = GetThemeDirectories();

  for (const auto& dir : dirs) {
    if (!fs::exists(dir)) {
      continue;
    }

    try {
      for (const auto& entry : fs::directory_iterator(dir)) {
        if (entry.is_directory() &&
            IsValidThemeDirectory(entry.path())) {
          themes.push_back(entry.path().filename().string());
        }
      }
    } catch (const fs::filesystem_error&) {
      // Skip directories we cannot read.
    }
  }

  // Remove duplicates and sort.
  std::sort(themes.begin(), themes.end());
  themes.erase(std::unique(themes.begin(), themes.end()), themes.end());

  return themes;
}

std::string CursorThemeManager::GetCurrentTheme() const {
  return ReadSetting(KCursorThemeKey, "default");
}

bool CursorThemeManager::SetThemes(const std::string& light_theme,
                                   const std::string& dark_theme) {
  light_mode_theme_ = light_theme;
  dark_mode_theme_ = dark_theme;

  if (config_ == nullptr) {
    return false;
  }

  bool light_saved = config_->SetString(KConfigGroup, KLightThemeKey,
                                        light_theme);
  bool dark_saved = config_->SetString(KConfigGroup, KDarkThemeKey,
                                       dark_theme);
  if (!light_saved || !dark_saved) {
    return false;
  }

  if (IsDarkMode()) {
    return ApplyTheme(dark_theme);
  }
  return ApplyTheme(light_theme);
}

bool CursorThemeManager::SetLightModeTheme(const std::string& theme_name) {
  light_mode_theme_ = theme_name;

  if (config_ == nullptr) {
    return false;
  }
  if (!config_->SetString(KConfigGroup, KLightThemeKey, theme_name)) {
    return false;
  }

  if (IsDarkMode()) {
    return true;
  }
  return ApplyTheme(theme_name);
}

bool CursorThemeManager::SetDarkModeTheme(const std::string& theme_name) {
  dark_mode_theme_ = theme_name;

  if (config_ == nullptr) {
    return false;
  }
  if (!config_->SetString(KConfigGroup, KDarkThemeKey, theme_name)) {
    return false;
  }

  if (!IsDarkMode()) {
    return true;
  }
  return ApplyTheme(theme_name);
}

std::string CursorThemeManager::GetLightModeTheme() const {
  return light_mode_theme_;
}

std::string CursorThemeManager::GetDarkModeTheme() const {
  return dark_mode_theme_;
}

bool CursorThemeManager::ApplyActiveTheme() const {
  if (IsDarkMode()) {
    return ApplyTheme(dark_mode_theme_);
  }
  return ApplyTheme(light_mode_theme_);
}

bool CursorThemeManager::IsDarkMode() const {
  return ReadSetting(KColorSchemeKey, "") == KDarkModeValue;
}

bool CursorThemeManager::ApplyTheme(const std::string& theme_name) const {
  bool gsettings_ok = WriteSetting(KCursorThemeKey, theme_name);
  SyncCursorToFlakeWm(theme_name, ReadCursorSize());
  return gsettings_ok;
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
