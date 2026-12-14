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

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

namespace flake {
namespace personalization {
namespace manager {

namespace fs = std::filesystem;

namespace {
constexpr char KGSettingsSchema[] = "org.gnome.desktop.interface";
constexpr char KGtkThemeKey[] = "gtk-theme";
constexpr char KColorSchemeKey[] = "color-scheme";
constexpr char KDarkModeValue[] = "prefer-dark";
}  // namespace

struct GtkThemeManager::Impl {
  std::string light_mode_theme;
  std::string dark_mode_theme;
  GSettings* settings = nullptr;

  Impl() : settings(g_settings_new(KGSettingsSchema)) {}

  ~Impl() {
    if (settings != nullptr) {
      g_object_unref(settings);
    }
  }

  // Returns true if the system is currently in dark mode.
  bool IsDarkMode() const {
    if (settings == nullptr) {
      return false;
    }

    gchar* scheme = g_settings_get_string(settings, KColorSchemeKey);
    bool is_dark = (scheme != nullptr) &&
                   (std::string(scheme) == KDarkModeValue);
    g_free(scheme);
    return is_dark;
  }

  // Applies the given theme using gsettings.
  bool ApplyTheme(const std::string& theme_name) const {
    if (settings == nullptr) {
      return false;
    }

    gboolean success = g_settings_set_string(
        settings, KGtkThemeKey, theme_name.c_str());
    return success != FALSE;
  }

  // Common directories where GTK themes are installed.
  static std::vector<fs::path> GetThemeDirectories() {
    std::vector<fs::path> dirs;

    // System-wide themes
    dirs.emplace_back("/usr/share/themes");
    dirs.emplace_back("/usr/local/share/themes");

    // User-specific themes
    const char* home = std::getenv("HOME");
    if (home != nullptr) {
      dirs.emplace_back(std::string(home) + "/.themes");
      dirs.emplace_back(std::string(home) + "/.local/share/themes");
    }

    return dirs;
  }

  // Checks if a directory contains a valid GTK theme.
  static bool IsValidThemeDirectory(const fs::path& dir) {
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
};

GtkThemeManager::GtkThemeManager() : impl_(new Impl()) {}

GtkThemeManager::~GtkThemeManager() {
  delete impl_;
}

bool GtkThemeManager::Initialize() {
  // Start with the currently active theme for both modes.
  std::string current_theme = GetCurrentTheme();
  impl_->light_mode_theme = current_theme;
  impl_->dark_mode_theme = current_theme;
  return true;
}

std::vector<std::string> GtkThemeManager::GetInstalledThemes() const {
  std::vector<std::string> themes;
  auto dirs = Impl::GetThemeDirectories();

  for (const auto& dir : dirs) {
    if (!fs::exists(dir)) {
      continue;
    }

    try {
      for (const auto& entry : fs::directory_iterator(dir)) {
        if (entry.is_directory() &&
            Impl::IsValidThemeDirectory(entry.path())) {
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
  if (impl_->settings == nullptr) {
    return "Adwaita";
  }

  gchar* theme = g_settings_get_string(impl_->settings, KGtkThemeKey);
  std::string result(theme);
  g_free(theme);
  return result;
}

bool GtkThemeManager::SetThemes(const std::string& light_theme,
                                const std::string& dark_theme) {
  impl_->light_mode_theme = light_theme;
  impl_->dark_mode_theme = dark_theme;

  if (impl_->IsDarkMode()) {
    return impl_->ApplyTheme(dark_theme);
  }
  return impl_->ApplyTheme(light_theme);
}

bool GtkThemeManager::SetLightModeTheme(const std::string& theme_name) {
  impl_->light_mode_theme = theme_name;
  if (impl_->IsDarkMode()) {
    return true;
  }
  return impl_->ApplyTheme(theme_name);
}

bool GtkThemeManager::SetDarkModeTheme(const std::string& theme_name) {
  impl_->dark_mode_theme = theme_name;
  if (!impl_->IsDarkMode()) {
    return true;
  }
  return impl_->ApplyTheme(theme_name);
}

std::string GtkThemeManager::GetLightModeTheme() const {
  return impl_->light_mode_theme;
}

std::string GtkThemeManager::GetDarkModeTheme() const {
  return impl_->dark_mode_theme;
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
