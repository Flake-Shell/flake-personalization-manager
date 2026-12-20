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
 * The main entry of the program.
 */

#include <memory>

#include "absl/log/absl_log.h"
#include "absl/log/globals.h"
#include "absl/log/initialize.h"

#include "src/config_manager/config_manager.h"
#include "src/cursor_theme_manager/cursor_theme_manager.h"
#include "src/dbus_manager/dbus_manager.h"
#include "src/gtk_theme_manager/gtk_theme_manager.h"
#include "src/icon_theme_manager/icon_theme_manager.h"
#include "src/kvantum_theme_manager/kvantum_theme_manager.h"
#include "src/material_color_manager/material_color_manager.h"
#include "src/mode_manager/mode_manager.h"
#include "src/qt_theme_manager/qt_theme_manager.h"

namespace {

/**
 * @brief Main entry point for the personalization manager.
 *
 * This program manages system themes and appearance settings for Flake Shell.
 * It provides D-Bus interfaces for querying and setting GTK, icon, cursor,
 * and Qt themes with support for light and dark modes.
 *
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return Exit code (0 for success).
 */
int Main(int argc, char* argv[]) {
  // Suppress unused parameter warnings.
  (void)argc;
  (void)argv;

  absl::InitializeLog();
  absl::SetStderrThreshold(absl::LogSeverityAtLeast::kInfo);
  ABSL_LOG(INFO) << "Flake Personalization Manager starting...";

  // Construct configuration and theme managers without side effects yet.
  auto config = std::make_unique<
      flake::personalization::manager::ConfigManager>();
  auto gtk_manager = std::make_unique<
      flake::personalization::manager::GtkThemeManager>(config.get());
  auto icon_manager = std::make_unique<
      flake::personalization::manager::IconThemeManager>(config.get());
  auto cursor_manager = std::make_unique<
      flake::personalization::manager::CursorThemeManager>(config.get());
  auto qt_manager = std::make_unique<
      flake::personalization::manager::QtThemeManager>(config.get());
  auto kvantum_manager = std::make_unique<
      flake::personalization::manager::KvantumThemeManager>(config.get());
  auto mode_manager = std::make_unique<
      flake::personalization::manager::ModeManager>(
          config.get(), gtk_manager.get(), icon_manager.get(),
          cursor_manager.get(), qt_manager.get(), kvantum_manager.get());
  auto material_color_manager = std::make_unique<
      flake::personalization::manager::MaterialColorManager>(config.get());

  // Initialize D-Bus manager to ensure single instance before applying themes.
  auto dbus_manager = std::make_unique<
      flake::personalization::manager::DBusManager>(
          gtk_manager.get(), icon_manager.get(), cursor_manager.get(),
          qt_manager.get(), kvantum_manager.get(), mode_manager.get(),
          material_color_manager.get());
  if (!dbus_manager->Initialize()) {
    if (dbus_manager->IsAlreadyRunning()) {
      ABSL_LOG(INFO) << "Another instance is already running. Exiting.";
      return 0;
    }
    ABSL_LOG(ERROR) << "Failed to initialize D-Bus manager";
    return 1;
  }
  ABSL_LOG(INFO) << "D-Bus manager initialized";

  // Load persistent configuration.
  if (!config->Load()) {
    ABSL_LOG(ERROR) << "Failed to load configuration";
    return 1;
  }

  // Initialize Material color manager.
  if (!material_color_manager->Initialize()) {
    ABSL_LOG(ERROR) << "Failed to initialize Material color manager";
    return 1;
  }
  ABSL_LOG(INFO) << "Material color manager initialized";

  // Initialize mode manager before theme managers apply their themes.
  if (!mode_manager->Initialize()) {
    ABSL_LOG(ERROR) << "Failed to initialize mode manager";
    return 1;
  }
  ABSL_LOG(INFO) << "Mode manager initialized";

  // Initialize GTK theme manager.
  if (!gtk_manager->Initialize()) {
    ABSL_LOG(ERROR) << "Failed to initialize GTK theme manager";
    return 1;
  }
  ABSL_LOG(INFO) << "GTK theme manager initialized";

  // Initialize icon theme manager.
  if (!icon_manager->Initialize()) {
    ABSL_LOG(ERROR) << "Failed to initialize icon theme manager";
    return 1;
  }
  ABSL_LOG(INFO) << "Icon theme manager initialized";

  // Initialize cursor theme manager.
  if (!cursor_manager->Initialize()) {
    ABSL_LOG(ERROR) << "Failed to initialize cursor theme manager";
    return 1;
  }
  ABSL_LOG(INFO) << "Cursor theme manager initialized";

  // Initialize Qt theme manager.
  if (!qt_manager->Initialize()) {
    ABSL_LOG(ERROR) << "Failed to initialize Qt theme manager";
    return 1;
  }
  ABSL_LOG(INFO) << "Qt theme manager initialized";

  // Initialize Kvantum theme manager.
  if (!kvantum_manager->Initialize()) {
    ABSL_LOG(ERROR) << "Failed to initialize Kvantum theme manager";
    return 1;
  }
  ABSL_LOG(INFO) << "Kvantum theme manager initialized";

  // Sync Material Shell colors with flake-wm if it is already running.
  dbus_manager->SyncMaterialColorToFlakeWm();

  // Run the main event loop.
  dbus_manager->Run();

  return 0;
}

}  // namespace

/**
 * @brief Program entry point.
 *
 * Delegates to the internal Main() function.
 *
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return Exit code from Main().
 */
int main(int argc, char* argv[]) {
  return Main(argc, argv);
}
