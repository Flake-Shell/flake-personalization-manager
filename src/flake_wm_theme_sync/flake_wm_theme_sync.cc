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

#include <sdbus-c++/sdbus-c++.h>

#include <chrono>
#include <cstdint>
#include <memory>
#include <string>

#include "absl/log/absl_log.h"

namespace flake {
namespace personalization {
namespace manager {

namespace {
constexpr char KServiceName[] = "cc.charofstring.FlakeWM.MaterialTheme";
constexpr char KObjectPath[] = "/cc/charofstring/FlakeWM/MaterialTheme";
constexpr char KInterfaceName[] = "cc.charofstring.FlakeWM.MaterialTheme";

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
  try {
    std::unique_ptr<sdbus::IProxy> proxy =
        sdbus::createLightWeightProxy(sdbus::ServiceName(KServiceName),
                                      sdbus::ObjectPath(KObjectPath));

    uint32_t current_primary = 0;
    std::string current_variant;
    std::string current_mode;
    bool current_dark = false;
    bool has_current = false;
    try {
      proxy->callMethod("GetTheme")
          .onInterface(KInterfaceName)
          .withTimeout(std::chrono::milliseconds(500))
          .storeResultsTo(current_primary, current_variant, current_mode,
                          current_dark);
      has_current = true;
    } catch (const sdbus::Error& e) {
      ABSL_LOG(INFO) << "flake-wm Material theme is not available: "
                     << e.getMessage();
    }

    uint32_t primary = current_primary;
    bool has_primary = has_current;
    if (update_seed && !seed_color.empty()) {
      if (!ParseSeedColor(seed_color, &primary)) {
        return false;
      }
      has_primary = true;
    }
    if (!has_primary) {
      return false;
    }

    std::string selected_variant = current_variant;
    if (update_variant) {
      if (variant.empty()) {
        return false;
      }
      selected_variant = variant;
    }
    if (selected_variant.empty()) {
      return false;
    }

    std::string mode =
        (has_current && IsValidMode(current_mode)) ? current_mode : "auto";
    proxy->callMethod("SetTheme")
        .onInterface(KInterfaceName)
        .withTimeout(std::chrono::milliseconds(1000))
        .withArguments(primary, selected_variant, mode);
    return true;
  } catch (const sdbus::Error& e) {
    ABSL_LOG(WARNING) << "Failed to sync flake-wm Material Shell theme: "
                      << e.getMessage();
    return false;
  }
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
