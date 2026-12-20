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

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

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
  return WriteSetting(KCursorThemeKey, theme_name);
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
