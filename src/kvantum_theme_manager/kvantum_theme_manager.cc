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
 * Implementation of the Kvantum theme manager.
 */

#include "src/kvantum_theme_manager/kvantum_theme_manager.h"

#include <gio/gio.h>
#include <glib-object.h>
#include <glib.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include "src/config_manager/config_manager.h"

namespace flake {
namespace personalization {
namespace manager {

namespace fs = std::filesystem;

namespace {
constexpr char KGSettingsSchema[] = "org.gnome.desktop.interface";
constexpr char KColorSchemeKey[] = "color-scheme";
constexpr char KDarkModeValue[] = "prefer-dark";
constexpr char KConfigGroup[] = "kvantum";
constexpr char KLightThemeKey[] = "light_theme";
constexpr char KDarkThemeKey[] = "dark_theme";
constexpr char KKvantumGeneralGroup[] = "General";
constexpr char KKvantumThemeKey[] = "theme";
constexpr char KDefaultTheme[] = "Default";

// Reads a string value from gsettings.
std::string ReadSetting(const char* key, const char* fallback) {
  GSettingsSchemaSource* source = g_settings_schema_source_get_default();
  if (source == nullptr) {
    return fallback;
  }

  GSettingsSchema* schema =
      g_settings_schema_source_lookup(source, KGSettingsSchema, TRUE);
  if (schema == nullptr) {
    return fallback;
  }

  GSettings* settings = g_settings_new_full(schema, nullptr, nullptr);
  g_settings_schema_unref(schema);
  if (settings == nullptr) {
    return fallback;
  }
  gchar* value = g_settings_get_string(settings, key);
  std::string result = fallback;
  if (value != nullptr) {
    result = value;
  }
  g_free(value);
  g_object_unref(settings);
  return result;
}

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

// Returns the Kvantum configuration file path.
std::string GetKvantumConfigPath() {
  std::string base = GetConfigBaseDir();
  if (base.empty()) {
    return "";
  }
  return base + "/Kvantum/kvantum.kvconfig";
}

// Reads a string value from a key file.
std::string ReadKeyFileValue(const std::string& path,
                             const std::string& group,
                             const std::string& key,
                             const std::string& default_value) {
  if (path.empty() || !fs::exists(path)) {
    return default_value;
  }

  GKeyFile* key_file = g_key_file_new();
  GError* load_error = nullptr;
  gboolean loaded = g_key_file_load_from_file(
      key_file, path.c_str(), G_KEY_FILE_NONE, &load_error);
  if (load_error != nullptr) {
    g_error_free(load_error);
    g_key_file_free(key_file);
    return default_value;
  }
  if (loaded == FALSE) {
    g_key_file_free(key_file);
    return default_value;
  }

  GError* get_error = nullptr;
  gchar* value = g_key_file_get_string(
      key_file, group.c_str(), key.c_str(), &get_error);
  if (get_error != nullptr) {
    g_error_free(get_error);
    g_key_file_free(key_file);
    return default_value;
  }
  if (value == nullptr) {
    g_key_file_free(key_file);
    return default_value;
  }

  std::string result(value);
  g_free(value);
  g_key_file_free(key_file);
  if (result.empty()) {
    return default_value;
  }
  return result;
}

// Writes a string value to a key file.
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

// Common directories where Kvantum themes are installed.
std::vector<fs::path> GetThemeDirectories() {
  std::vector<fs::path> dirs;

  // System-wide themes.
  dirs.emplace_back("/usr/share/Kvantum");
  dirs.emplace_back("/usr/local/share/Kvantum");

  // User-specific themes.
  std::string config_base = GetConfigBaseDir();
  if (!config_base.empty()) {
    dirs.emplace_back(config_base + "/Kvantum");
  }

  const char* home = std::getenv("HOME");
  if (home != nullptr) {
    std::string home_dir(home);
    if (!home_dir.empty()) {
      dirs.emplace_back(home_dir + "/.local/share/Kvantum");
    }
  }

  return dirs;
}

// Checks if a directory contains a valid Kvantum theme.
bool IsValidThemeDirectory(const fs::path& dir) {
  std::string name = dir.filename().string();
  if (name.empty()) {
    return false;
  }
  return fs::exists(dir / (name + ".kvconfig"));
}
}  // namespace

KvantumThemeManager::KvantumThemeManager(ConfigManager* config)
    : config_(config) {}

bool KvantumThemeManager::Initialize() {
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

std::vector<std::string> KvantumThemeManager::GetInstalledThemes() const {
  std::vector<std::string> themes;
  auto dirs = GetThemeDirectories();

  for (const auto& dir : dirs) {
    if (!fs::exists(dir)) {
      continue;
    }

    try {
      for (const auto& entry : fs::directory_iterator(dir)) {
        if (entry.is_directory() && IsValidThemeDirectory(entry.path())) {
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

std::string KvantumThemeManager::GetCurrentTheme() const {
  return ReadKeyFileValue(GetKvantumConfigPath(), KKvantumGeneralGroup,
                          KKvantumThemeKey, KDefaultTheme);
}

bool KvantumThemeManager::SetThemes(const std::string& light_theme,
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

bool KvantumThemeManager::SetLightModeTheme(const std::string& theme_name) {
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

bool KvantumThemeManager::SetDarkModeTheme(const std::string& theme_name) {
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

std::string KvantumThemeManager::GetLightModeTheme() const {
  return light_mode_theme_;
}

std::string KvantumThemeManager::GetDarkModeTheme() const {
  return dark_mode_theme_;
}

bool KvantumThemeManager::ApplyActiveTheme() const {
  if (IsDarkMode()) {
    return ApplyTheme(dark_mode_theme_);
  }
  return ApplyTheme(light_mode_theme_);
}

bool KvantumThemeManager::IsDarkMode() const {
  return ReadSetting(KColorSchemeKey, "") == KDarkModeValue;
}

bool KvantumThemeManager::ApplyTheme(const std::string& theme_name) const {
  return WriteKeyFileValue(GetKvantumConfigPath(), KKvantumGeneralGroup,
                           KKvantumThemeKey, theme_name);
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
