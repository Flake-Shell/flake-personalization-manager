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
 * Implementation of the flake-wm Material Shell theme synchronizer.
 */

#include "src/flake_wm_theme_sync/flake_wm_theme_sync.h"

#include <systemd/sd-bus.h>

#include <cstdint>
#include <cstring>
#include <string>

#include "absl/log/absl_log.h"

namespace flake {
namespace personalization {
namespace manager {

namespace {
constexpr char KServiceName[] = "cc.charofstring.FlakeWM.MaterialTheme";
constexpr char KObjectPath[] = "/cc/charofstring/FlakeWM/MaterialTheme";
constexpr char KInterfaceName[] = "cc.charofstring.FlakeWM.MaterialTheme";
constexpr uint64_t KCallTimeoutUsec = 1000000;

// Parses "#RRGGBB" into a 24-bit RGB value.
bool ParseSeedColor(const std::string& seed_color, uint32_t* primary) {
  if (seed_color.size() != 7 || seed_color.at(0) != '#') {
    return false;
  }
  uint32_t value = 0;
  for (std::size_t i = 1; i < 7; ++i) {
    char character = seed_color.at(i);
    uint32_t digit = 0;
    if (character >= '0' && character <= '9') {
      digit = static_cast<uint32_t>(character - '0');
    } else if (character >= 'A' && character <= 'F') {
      digit = static_cast<uint32_t>((character - 'A') + 10);
    } else if (character >= 'a' && character <= 'f') {
      digit = static_cast<uint32_t>((character - 'a') + 10);
    } else {
      return false;
    }
    value = (value * 16) + digit;
  }
  *primary = value;
  return true;
}

// Checks whether the mode name is supported by flake-wm.
bool IsValidMode(const std::string& mode) {
  return mode == "auto" || mode == "light" || mode == "dark";
}
}  // namespace

bool FlakeWmThemeSync::SyncAll(const std::string& seed_color,
                               const std::string& variant) const {
  return SyncSelected(seed_color, variant, true, true);
}

bool FlakeWmThemeSync::SyncSeed(const std::string& seed_color) const {
  return SyncSelected(seed_color, "", true, false);
}

bool FlakeWmThemeSync::SyncVariant(const std::string& variant) const {
  return SyncSelected("", variant, false, true);
}

bool FlakeWmThemeSync::SyncSelected(const std::string& seed_color,
                                    const std::string& variant,
                                    bool update_seed,
                                    bool update_variant) const {
  sd_bus* bus = nullptr;
  int result = sd_bus_open_user(&bus);
  if (result < 0) {
    ABSL_LOG(INFO) << "Failed to open session bus for flake-wm sync: "
                   << std::strerror(-result);
    return false;
  }
  (void)sd_bus_set_method_call_timeout(bus, KCallTimeoutUsec);

  uint32_t current_primary = 0;
  std::string current_variant;
  std::string current_mode;
  bool has_current = false;
  sd_bus_error error = SD_BUS_ERROR_NULL;
  sd_bus_message* reply = nullptr;
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
  result = sd_bus_call_method(bus, KServiceName, KObjectPath, KInterfaceName,
                              "GetTheme", &error, &reply, "");
  if (result >= 0) {
    const char* variant_value = nullptr;
    const char* mode_value = nullptr;
    bool dark = false;
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
    result = sd_bus_message_read(reply, "ussb", &current_primary,
                                 &variant_value, &mode_value, &dark);
    if (result >= 0) {
      if (variant_value != nullptr) {
        current_variant = variant_value;
      }
      if (mode_value != nullptr) {
        current_mode = mode_value;
      }
      has_current = true;
    }
    sd_bus_message_unref(reply);
  } else {
    ABSL_LOG(INFO) << "flake-wm Material theme is not available: "
                   << (error.message != nullptr ? error.message
                                                : std::strerror(-result));
  }
  sd_bus_error_free(&error);

  uint32_t primary = current_primary;
  bool has_primary = has_current;
  if (update_seed && !seed_color.empty()) {
    if (!ParseSeedColor(seed_color, &primary)) {
      sd_bus_unref(bus);
      return false;
    }
    has_primary = true;
  }
  if (!has_primary) {
    sd_bus_unref(bus);
    return false;
  }

  std::string selected_variant = current_variant;
  if (update_variant) {
    if (variant.empty()) {
      sd_bus_unref(bus);
      return false;
    }
    selected_variant = variant;
  }
  if (selected_variant.empty()) {
    sd_bus_unref(bus);
    return false;
  }

  std::string mode =
      (has_current && IsValidMode(current_mode)) ? current_mode : "auto";
  sd_bus_error set_error = SD_BUS_ERROR_NULL;
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
  result = sd_bus_call_method(bus, KServiceName, KObjectPath, KInterfaceName,
                              "SetTheme", &set_error, nullptr, "uss", primary,
                              selected_variant.c_str(), mode.c_str());
  if (result < 0) {
    ABSL_LOG(WARNING) << "Failed to sync flake-wm Material Shell theme: "
                      << (set_error.message != nullptr
                              ? set_error.message
                              : std::strerror(-result));
  }
  sd_bus_error_free(&set_error);
  sd_bus_unref(bus);
  return result >= 0;
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
