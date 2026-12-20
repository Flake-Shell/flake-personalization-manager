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
 * Implementation of the GTK theme manager.
 */

#include "src/gtk_theme_manager/gtk_theme_manager.h"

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
#include <system_error>
#include <vector>

#include "absl/log/absl_log.h"

#include "src/config_manager/config_manager.h"

namespace flake {
namespace personalization {
namespace manager {

namespace fs = std::filesystem;

namespace {
constexpr char KGSettingsSchema[] = "org.gnome.desktop.interface";
constexpr char KGtkThemeKey[] = "gtk-theme";
constexpr char KColorSchemeKey[] = "color-scheme";
constexpr char KDarkModeValue[] = "prefer-dark";
constexpr char KConfigGroup[] = "gtk";
constexpr char KLightThemeKey[] = "light_theme";
constexpr char KDarkThemeKey[] = "dark_theme";
constexpr char KGtkSettingsGroup[] = "Settings";
constexpr char KGtkSettingsThemeKey[] = "gtk-theme-name";
constexpr char KWlcomThemeService[] = "top.gxde.Wlcom.Theme";
constexpr char KWlcomThemeObjectPath[] = "/top/gxde/Wlcom/Theme";
constexpr char KWlcomThemeInterface[] = "top.gxde.Wlcom.Theme";
constexpr uint64_t KCallTimeoutUsec = 1000000;

// Returns the user configuration base directory.
std::string GetConfigBaseDir() {
  const char* xdg_config_home = std::getenv("XDG_CONFIG_HOME");
  if (xdg_config_home != nullptr) {
    std::string xdg_dir(xdg_config_home);
    if (!xdg_dir.empty()) {
      return xdg_dir;
    }
  }

  const char* home = std::getenv("HOME");
  if (home != nullptr) {
    std::string home_dir(home);
    if (!home_dir.empty()) {
      return home_dir + "/.config";
    }
  }

  return "";
}

// Writes a string value to an INI key file, preserving existing keys.
bool WriteKeyFileValue(const std::string& path, const std::string& group,
                       const std::string& key, const std::string& value) {
  if (path.empty()) {
    return false;
  }

  GKeyFile* key_file = g_key_file_new();
  if (fs::exists(path)) {
    GError* load_error = nullptr;
    g_key_file_load_from_file(key_file, path.c_str(), G_KEY_FILE_KEEP_COMMENTS,
                              &load_error);
    if (load_error != nullptr) {
      g_error_free(load_error);
    }
  }

  g_key_file_set_string(key_file, group.c_str(), key.c_str(), value.c_str());

  fs::path file_path(path);
  std::error_code error_code;
  fs::create_directories(file_path.parent_path(), error_code);
  if (error_code) {
    g_key_file_free(key_file);
    return false;
  }

  GError* save_error = nullptr;
  gboolean saved = g_key_file_save_to_file(key_file, path.c_str(), &save_error);
  if (save_error != nullptr) {
    g_error_free(save_error);
  }
  g_key_file_free(key_file);
  return saved != FALSE;
}

// Updates gtk-theme-name in gtk-3.0 and gtk-4.0 settings.ini files.
bool WriteGtkSettingsFiles(const std::string& theme_name) {
  std::string base = GetConfigBaseDir();
  if (base.empty()) {
    return false;
  }
  bool gtk3_ok = WriteKeyFileValue(base + "/gtk-3.0/settings.ini",
                                   KGtkSettingsGroup, KGtkSettingsThemeKey,
                                   theme_name);
  bool gtk4_ok = WriteKeyFileValue(base + "/gtk-4.0/settings.ini",
                                   KGtkSettingsGroup, KGtkSettingsThemeKey,
                                   theme_name);
  return gtk3_ok && gtk4_ok;
}

// Notifies FlakeWM of the active GTK theme via top.gxde.Wlcom.Theme.SetGTK.
void SyncGtkThemeToFlakeWm(const std::string& theme_name) {
  sd_bus* bus = nullptr;
  int result = sd_bus_open_user(&bus);
  if (result < 0) {
    ABSL_LOG(INFO) << "Failed to open session bus for FlakeWM GTK sync: "
                   << std::strerror(-result);
    return;
  }
  (void)sd_bus_set_method_call_timeout(bus, KCallTimeoutUsec);

  sd_bus_error error = SD_BUS_ERROR_NULL;
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
  result = sd_bus_call_method(bus, KWlcomThemeService, KWlcomThemeObjectPath,
                              KWlcomThemeInterface, "SetGTK", &error, nullptr,
                              "s", theme_name.c_str());
  if (result < 0) {
    ABSL_LOG(INFO) << "FlakeWM Theme.SetGTK is not available: "
                   << (error.message != nullptr ? error.message
                                                : std::strerror(-result));
  }
  sd_bus_error_free(&error);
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

// Common directories where GTK themes are installed.
std::vector<fs::path> GetThemeDirectories() {
  std::vector<fs::path> dirs;

  // System-wide themes.
  dirs.emplace_back("/usr/share/themes");
  dirs.emplace_back("/usr/local/share/themes");

  // User-specific themes.
  const char* home = std::getenv("HOME");
  if (home != nullptr) {
    dirs.emplace_back(std::string(home) + "/.themes");
    dirs.emplace_back(std::string(home) + "/.local/share/themes");
  }

  return dirs;
}

// Checks if a directory contains a valid GTK theme.
bool IsValidThemeDirectory(const fs::path& dir) {
  // A valid GTK theme directory typically contains gtk-2.0, gtk-3.0,
  // or gtk-4.0.
  if (fs::exists(dir / "gtk-2.0")) {
    return true;
  }
  if (fs::exists(dir / "gtk-3.0")) {
    return true;
  }
  if (fs::exists(dir / "gtk-4.0")) {
    return true;
  }
  return false;
}
}  // namespace

GtkThemeManager::GtkThemeManager(ConfigManager* config) : config_(config) {}

bool GtkThemeManager::Initialize() {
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

std::vector<std::string> GtkThemeManager::GetInstalledThemes() const {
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

std::string GtkThemeManager::GetCurrentTheme() const {
  return ReadSetting(KGtkThemeKey, "Adwaita");
}

bool GtkThemeManager::SetThemes(const std::string& light_theme,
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

bool GtkThemeManager::SetLightModeTheme(const std::string& theme_name) {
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

bool GtkThemeManager::SetDarkModeTheme(const std::string& theme_name) {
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

std::string GtkThemeManager::GetLightModeTheme() const {
  return light_mode_theme_;
}

std::string GtkThemeManager::GetDarkModeTheme() const {
  return dark_mode_theme_;
}

bool GtkThemeManager::ApplyActiveTheme() const {
  if (IsDarkMode()) {
    return ApplyTheme(dark_mode_theme_);
  }
  return ApplyTheme(light_mode_theme_);
}

bool GtkThemeManager::IsDarkMode() const {
  return ReadSetting(KColorSchemeKey, "") == KDarkModeValue;
}

bool GtkThemeManager::ApplyTheme(const std::string& theme_name) const {
  bool gsettings_ok = WriteSetting(KGtkThemeKey, theme_name);
  bool files_ok = WriteGtkSettingsFiles(theme_name);
  SyncGtkThemeToFlakeWm(theme_name);
  return gsettings_ok && files_ok;
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
