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
 * Configuration manager for loading and saving persistent settings.
 */

#ifndef SRC_CONFIG_MANAGER_CONFIG_MANAGER_H_
#define SRC_CONFIG_MANAGER_CONFIG_MANAGER_H_

#include <glib.h>

#include <mutex>
#include <string>

namespace flake {
namespace personalization {
namespace manager {

/**
 * @brief Manages persistent configuration values.
 *
 * Configuration is stored in an INI file under the user configuration
 * directory.
 */
class ConfigManager {
 public:
  ConfigManager();
  ~ConfigManager();

  ConfigManager(const ConfigManager&) = delete;
  ConfigManager& operator=(const ConfigManager&) = delete;

  /**
   * @brief Loads the configuration file.
   * @return true on success, false on failure.
   */
  bool Load();

  /**
   * @brief Returns a string value from the configuration.
   * @param group Configuration group name.
   * @param key Configuration key name.
   * @param default_value Value returned if the key is missing.
   * @return The configured value or the default value.
   */
  std::string GetString(const std::string& group,
                        const std::string& key,
                        const std::string& default_value) const;

  /**
   * @brief Sets a string value and saves the configuration file.
   * @param group Configuration group name.
   * @param key Configuration key name.
   * @param value Value to store.
   * @return true on success, false on failure.
   */
  bool SetString(const std::string& group,
                 const std::string& key,
                 const std::string& value);

  /**
   * @brief Returns an integer value from the configuration.
   * @param group Configuration group name.
   * @param key Configuration key name.
   * @param default_value Value returned if the key is missing.
   * @return The configured value or the default value.
   */
  int GetInt(const std::string& group, const std::string& key,
             int default_value) const;

  /**
   * @brief Sets an integer value and saves the configuration file.
   * @param group Configuration group name.
   * @param key Configuration key name.
   * @param value Value to store.
   * @return true on success, false on failure.
   */
  bool SetInt(const std::string& group, const std::string& key, int value);

  /**
   * @brief Returns the configuration file path.
   * @return Path to the configuration file.
   */
  std::string GetConfigPath() const;

 private:
  /**
   * @brief Saves the configuration file. Requires the mutex to be held.
   * @return true on success, false on failure.
   */
  bool SaveLocked();

  GKeyFile* key_file_;
  std::string config_path_;
  mutable std::mutex mutex_;
};

}  // namespace manager
}  // namespace personalization
}  // namespace flake

#endif  // SRC_CONFIG_MANAGER_CONFIG_MANAGER_H_
