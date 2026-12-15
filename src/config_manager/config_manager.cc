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
 * Implementation of the configuration manager.
 */

#include "src/config_manager/config_manager.h"

#include <glib.h>

#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <string>
#include <system_error>

namespace flake {
namespace personalization {
namespace manager {

namespace {
// Returns the default configuration file path.
std::string GetDefaultConfigPath() {
  const char* xdg_config_home = std::getenv("XDG_CONFIG_HOME");
  if (xdg_config_home != nullptr) {
    std::string xdg_dir(xdg_config_home);
    if (!xdg_dir.empty()) {
      return xdg_dir + "/flake-personalization-manager/config.ini";
    }
  }

  const char* home = std::getenv("HOME");
  if (home != nullptr) {
    std::string home_dir(home);
    if (!home_dir.empty()) {
      return home_dir +
             "/.config/flake-personalization-manager/config.ini";
    }
  }

  return "";
}
}  // namespace

ConfigManager::ConfigManager()
    : key_file_(g_key_file_new()), config_path_(GetDefaultConfigPath()) {}

ConfigManager::~ConfigManager() {
  if (key_file_ != nullptr) {
    g_key_file_free(key_file_);
  }
}

bool ConfigManager::Load() {
  std::scoped_lock lock(mutex_);
  if (config_path_.empty()) {
    return false;
  }

  if (!std::filesystem::exists(config_path_)) {
    return true;
  }

  GError* error = nullptr;
  gboolean loaded = g_key_file_load_from_file(
      key_file_, config_path_.c_str(), G_KEY_FILE_NONE, &error);
  if (error != nullptr) {
    g_error_free(error);
    return false;
  }
  return loaded != FALSE;
}

std::string ConfigManager::GetString(
    const std::string& group, const std::string& key,
    const std::string& default_value) const {
  std::scoped_lock lock(mutex_);
  if (key_file_ == nullptr) {
    return default_value;
  }

  GError* error = nullptr;
  gchar* value = g_key_file_get_string(
      key_file_, group.c_str(), key.c_str(), &error);
  if (error != nullptr) {
    g_error_free(error);
    return default_value;
  }
  if (value == nullptr) {
    return default_value;
  }

  std::string result(value);
  g_free(value);
  return result;
}

bool ConfigManager::SetString(const std::string& group,
                              const std::string& key,
                              const std::string& value) {
  std::scoped_lock lock(mutex_);
  if (key_file_ == nullptr || config_path_.empty()) {
    return false;
  }

  g_key_file_set_string(key_file_, group.c_str(), key.c_str(), value.c_str());
  return SaveLocked();
}

int ConfigManager::GetInt(const std::string& group, const std::string& key,
                          int default_value) const {
  std::scoped_lock lock(mutex_);
  if (key_file_ == nullptr) {
    return default_value;
  }

  GError* error = nullptr;
  gint value = g_key_file_get_integer(
      key_file_, group.c_str(), key.c_str(), &error);
  if (error != nullptr) {
    g_error_free(error);
    return default_value;
  }
  return value;
}

bool ConfigManager::SetInt(const std::string& group, const std::string& key,
                           int value) {
  std::scoped_lock lock(mutex_);
  if (key_file_ == nullptr || config_path_.empty()) {
    return false;
  }

  g_key_file_set_integer(key_file_, group.c_str(), key.c_str(), value);
  return SaveLocked();
}

bool ConfigManager::SaveLocked() {
  if (config_path_.empty()) {
    return false;
  }

  std::filesystem::path path(config_path_);
  std::error_code error_code;
  std::filesystem::create_directories(path.parent_path(), error_code);
  if (error_code) {
    return false;
  }

  GError* error = nullptr;
  gboolean saved = g_key_file_save_to_file(
      key_file_, config_path_.c_str(), &error);
  if (error != nullptr) {
    g_error_free(error);
    return false;
  }
  return saved != FALSE;
}

std::string ConfigManager::GetConfigPath() const {
  return config_path_;
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
