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
 * Implementation of the Qt theme manager.
 */

#include "src/qt_theme_manager/qt_theme_manager.h"

#include <QDir>
#include <QLibraryInfo>
#include <QStyleFactory>
#include <QStringList>

#include <gio/gio.h>
#include <glib-object.h>
#include <glib.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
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
constexpr char KWidgetConfigGroup[] = "qt_widget";
constexpr char KQuickConfigGroup[] = "qt_quick";
constexpr char KLightThemeKey[] = "light_theme";
constexpr char KDarkThemeKey[] = "dark_theme";
constexpr char KQtQuickStyleGroup[] = "Controls";
constexpr char KQtQuickStyleKey[] = "Style";
constexpr char KQtCtStyleGroup[] = "Appearance";
constexpr char KQtCtStyleKey[] = "style";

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

// Returns a path under the user configuration base directory.
std::string GetConfigPath(const std::string& relative_path) {
  std::string base = GetConfigBaseDir();
  if (base.empty()) {
    return "";
  }
  return base + "/" + relative_path;
}

// Returns an environment variable value as a string.
std::string GetEnvString(const char* name) {
  const char* value = std::getenv(name);
  if (value == nullptr) {
    return "";
  }
  return {value};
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

// Writes text content to a file.
bool WriteTextFile(const std::string& path, const std::string& content) {
  if (path.empty()) {
    return false;
  }

  fs::path file_path(path);
  std::error_code error_code;
  fs::create_directories(file_path.parent_path(), error_code);
  if (error_code) {
    return false;
  }

  std::ofstream output(path);
  if (!output.is_open()) {
    return false;
  }
  output << content;
  return output.good();
}

// Returns the QtQuick Controls style directory.
std::string GetQtQuickControlsDir() {
  QString qml_path = QLibraryInfo::path(QLibraryInfo::QmlImportsPath);
  if (qml_path.isEmpty()) {
    return "";
  }
  return (QDir(qml_path).filePath("QtQuick/Controls")).toStdString();
}

// Returns the qt6ct configuration file path.
std::string GetQt6CtConfigPath() {
  return GetConfigPath("qt6ct/qt6ct.conf");
}

// Returns the qt5ct configuration file path.
std::string GetQt5CtConfigPath() {
  return GetConfigPath("qt5ct/qt5ct.conf");
}

// Returns the QtQuick configuration file path.
std::string GetQtQuickConfigPath() {
  return GetConfigPath("QtProject/qtquickcontrols2.conf");
}

// Returns the KDE configuration file path.
std::string GetKdeGlobalsPath() {
  return GetConfigPath("kdeglobals");
}

// Returns the environment configuration file path.
std::string GetEnvironmentConfigPath() {
  return GetConfigPath("environment.d/60-flake-personalization-manager.conf");
}

// Checks if a directory is a valid QtQuick style.
bool IsValidQuickThemeDirectory(const fs::path& dir) {
  std::string name = dir.filename().string();
  if (name == "impl" || name == "designer") {
    return false;
  }
  return fs::exists(dir / "qmldir");
}
}  // namespace

QtThemeManager::QtThemeManager(ConfigManager* config) : config_(config) {}

bool QtThemeManager::Initialize() {
  if (config_ == nullptr) {
    return false;
  }

  // Load configured themes or keep the current themes as the defaults.
  std::string current_widget = GetCurrentWidgetTheme();
  std::string current_quick = GetCurrentQuickTheme();
  light_widget_theme_ = config_->GetString(KWidgetConfigGroup, KLightThemeKey,
                                           current_widget);
  dark_widget_theme_ = config_->GetString(KWidgetConfigGroup, KDarkThemeKey,
                                          current_widget);
  light_quick_theme_ = config_->GetString(KQuickConfigGroup, KLightThemeKey,
                                          current_quick);
  dark_quick_theme_ = config_->GetString(KQuickConfigGroup, KDarkThemeKey,
                                         current_quick);

  // Persist defaults so the configuration file is created.
  bool light_widget_saved = config_->SetString(
      KWidgetConfigGroup, KLightThemeKey, light_widget_theme_);
  bool dark_widget_saved = config_->SetString(
      KWidgetConfigGroup, KDarkThemeKey, dark_widget_theme_);
  bool light_quick_saved = config_->SetString(
      KQuickConfigGroup, KLightThemeKey, light_quick_theme_);
  bool dark_quick_saved = config_->SetString(
      KQuickConfigGroup, KDarkThemeKey, dark_quick_theme_);
  if (!light_widget_saved || !dark_widget_saved || !light_quick_saved ||
      !dark_quick_saved) {
    return false;
  }

  // Apply the themes for the current color scheme on startup.
  return ApplyActiveThemes();
}

std::vector<std::string> QtThemeManager::GetInstalledWidgetThemes() const {
  std::vector<std::string> themes;
  for (const QString& style : QStyleFactory::keys()) {
    themes.push_back(style.toStdString());
  }

  std::sort(themes.begin(), themes.end());
  themes.erase(std::unique(themes.begin(), themes.end()), themes.end());
  return themes;
}

std::vector<std::string> QtThemeManager::GetInstalledQuickThemes() const {
  std::vector<std::string> themes;
  std::vector<fs::path> dirs;

  std::string qt_dir = GetQtQuickControlsDir();
  if (!qt_dir.empty()) {
    dirs.emplace_back(qt_dir);
  }
  dirs.emplace_back("/usr/lib/qt6/qml/QtQuick/Controls");
  dirs.emplace_back("/usr/lib/qt5/qml/QtQuick/Controls.2");

  for (const auto& dir : dirs) {
    if (!fs::exists(dir)) {
      continue;
    }

    try {
      for (const auto& entry : fs::directory_iterator(dir)) {
        if (entry.is_directory() &&
            IsValidQuickThemeDirectory(entry.path())) {
          themes.push_back(entry.path().filename().string());
        }
      }
    } catch (const fs::filesystem_error&) {
      // Skip directories we cannot read.
    }
  }

  std::sort(themes.begin(), themes.end());
  themes.erase(std::unique(themes.begin(), themes.end()), themes.end());
  return themes;
}

std::string QtThemeManager::GetCurrentWidgetTheme() const {
  std::string env_style = GetEnvString("QT_STYLE_OVERRIDE");
  if (!env_style.empty()) {
    return env_style;
  }

  std::string qt6ct_style = ReadKeyFileValue(
      GetQt6CtConfigPath(), KQtCtStyleGroup, KQtCtStyleKey, "");
  if (!qt6ct_style.empty()) {
    return qt6ct_style;
  }

  std::string qt5ct_style = ReadKeyFileValue(
      GetQt5CtConfigPath(), KQtCtStyleGroup, KQtCtStyleKey, "");
  if (!qt5ct_style.empty()) {
    return qt5ct_style;
  }

  std::string kde_style = ReadKeyFileValue(
      GetKdeGlobalsPath(), "KDE", "widgetStyle", "");
  if (!kde_style.empty()) {
    return kde_style;
  }

  return "Fusion";
}

std::string QtThemeManager::GetCurrentQuickTheme() const {
  std::string env_style = GetEnvString("QT_QUICK_CONTROLS_STYLE");
  if (!env_style.empty()) {
    return env_style;
  }

  std::string quick_style = ReadKeyFileValue(
      GetQtQuickConfigPath(), KQtQuickStyleGroup, KQtQuickStyleKey, "");
  if (!quick_style.empty()) {
    return quick_style;
  }

  return "Basic";
}

bool QtThemeManager::SetWidgetThemes(const std::string& light_theme,
                                     const std::string& dark_theme) {
  light_widget_theme_ = light_theme;
  dark_widget_theme_ = dark_theme;

  if (config_ == nullptr) {
    return false;
  }
  bool light_saved = config_->SetString(KWidgetConfigGroup, KLightThemeKey,
                                        light_theme);
  bool dark_saved = config_->SetString(KWidgetConfigGroup, KDarkThemeKey,
                                       dark_theme);
  if (!light_saved || !dark_saved) {
    return false;
  }
  return ApplyActiveThemes();
}

bool QtThemeManager::SetQuickThemes(const std::string& light_theme,
                                    const std::string& dark_theme) {
  light_quick_theme_ = light_theme;
  dark_quick_theme_ = dark_theme;

  if (config_ == nullptr) {
    return false;
  }
  bool light_saved = config_->SetString(KQuickConfigGroup, KLightThemeKey,
                                        light_theme);
  bool dark_saved = config_->SetString(KQuickConfigGroup, KDarkThemeKey,
                                       dark_theme);
  if (!light_saved || !dark_saved) {
    return false;
  }
  return ApplyActiveThemes();
}

bool QtThemeManager::SetLightWidgetTheme(const std::string& theme_name) {
  light_widget_theme_ = theme_name;

  if (config_ == nullptr) {
    return false;
  }
  if (!config_->SetString(KWidgetConfigGroup, KLightThemeKey, theme_name)) {
    return false;
  }
  if (IsDarkMode()) {
    return true;
  }
  return ApplyActiveThemes();
}

bool QtThemeManager::SetDarkWidgetTheme(const std::string& theme_name) {
  dark_widget_theme_ = theme_name;

  if (config_ == nullptr) {
    return false;
  }
  if (!config_->SetString(KWidgetConfigGroup, KDarkThemeKey, theme_name)) {
    return false;
  }
  if (!IsDarkMode()) {
    return true;
  }
  return ApplyActiveThemes();
}

bool QtThemeManager::SetLightQuickTheme(const std::string& theme_name) {
  light_quick_theme_ = theme_name;

  if (config_ == nullptr) {
    return false;
  }
  if (!config_->SetString(KQuickConfigGroup, KLightThemeKey, theme_name)) {
    return false;
  }
  if (IsDarkMode()) {
    return true;
  }
  return ApplyActiveThemes();
}

bool QtThemeManager::SetDarkQuickTheme(const std::string& theme_name) {
  dark_quick_theme_ = theme_name;

  if (config_ == nullptr) {
    return false;
  }
  if (!config_->SetString(KQuickConfigGroup, KDarkThemeKey, theme_name)) {
    return false;
  }
  if (!IsDarkMode()) {
    return true;
  }
  return ApplyActiveThemes();
}

std::string QtThemeManager::GetLightWidgetTheme() const {
  return light_widget_theme_;
}

std::string QtThemeManager::GetDarkWidgetTheme() const {
  return dark_widget_theme_;
}

std::string QtThemeManager::GetLightQuickTheme() const {
  return light_quick_theme_;
}

std::string QtThemeManager::GetDarkQuickTheme() const {
  return dark_quick_theme_;
}

bool QtThemeManager::IsDarkMode() const {
  return ReadSetting(KColorSchemeKey, "") == KDarkModeValue;
}

bool QtThemeManager::ApplyActiveThemes() const {
  if (IsDarkMode()) {
    return ApplyThemes(dark_widget_theme_, dark_quick_theme_);
  }
  return ApplyThemes(light_widget_theme_, light_quick_theme_);
}

bool QtThemeManager::ApplyThemes(const std::string& widget_theme,
                                 const std::string& quick_theme) const {
  bool qt6ct_saved = WriteKeyFileValue(
      GetQt6CtConfigPath(), KQtCtStyleGroup, KQtCtStyleKey, widget_theme);
  bool qt5ct_saved = WriteKeyFileValue(
      GetQt5CtConfigPath(), KQtCtStyleGroup, KQtCtStyleKey, widget_theme);
  bool kde_saved = WriteKeyFileValue(
      GetKdeGlobalsPath(), "KDE", "widgetStyle", widget_theme);
  bool quick_saved = WriteKeyFileValue(
      GetQtQuickConfigPath(), KQtQuickStyleGroup, KQtQuickStyleKey,
      quick_theme);

  std::string content;
  content += "QT_STYLE_OVERRIDE=" + widget_theme + "\n";
  content += "QT_QUICK_CONTROLS_STYLE=" + quick_theme + "\n";
  content += "QT_QUICK_CONTROLS_CONF=" + GetQtQuickConfigPath() + "\n";
  bool env_saved = WriteTextFile(GetEnvironmentConfigPath(), content);

  return qt6ct_saved && qt5ct_saved && kde_saved && quick_saved && env_saved;
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
