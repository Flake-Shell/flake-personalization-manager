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

#include <iostream>
#include <memory>

#include "src/config_manager/config_manager.h"
#include "src/cursor_theme_manager/cursor_theme_manager.h"
#include "src/dbus_manager/dbus_manager.h"
#include "src/gtk_theme_manager/gtk_theme_manager.h"
#include "src/icon_theme_manager/icon_theme_manager.h"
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

  std::cout << "Flake Personalization Manager starting...\n";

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
  auto mode_manager = std::make_unique<
      flake::personalization::manager::ModeManager>(
          config.get(), gtk_manager.get(), icon_manager.get(),
          cursor_manager.get(), qt_manager.get());

  // Initialize D-Bus manager to ensure single instance before applying themes.
  auto dbus_manager = std::make_unique<
      flake::personalization::manager::DBusManager>(
          gtk_manager.get(), icon_manager.get(), cursor_manager.get(),
          qt_manager.get(), mode_manager.get());
  if (!dbus_manager->Initialize()) {
    if (dbus_manager->IsAlreadyRunning()) {
      std::cout << "Another instance is already running. Exiting.\n";
      return 0;
    }
    std::cerr << "Failed to initialize D-Bus manager\n";
    return 1;
  }
  std::cout << "D-Bus manager initialized\n";

  // Load persistent configuration.
  if (!config->Load()) {
    std::cerr << "Failed to load configuration\n";
    return 1;
  }

  // Initialize mode manager before theme managers apply their themes.
  if (!mode_manager->Initialize()) {
    std::cerr << "Failed to initialize mode manager\n";
    return 1;
  }
  std::cout << "Mode manager initialized\n";

  // Initialize GTK theme manager.
  if (!gtk_manager->Initialize()) {
    std::cerr << "Failed to initialize GTK theme manager\n";
    return 1;
  }
  std::cout << "GTK theme manager initialized\n";

  // Initialize icon theme manager.
  if (!icon_manager->Initialize()) {
    std::cerr << "Failed to initialize icon theme manager\n";
    return 1;
  }
  std::cout << "Icon theme manager initialized\n";

  // Initialize cursor theme manager.
  if (!cursor_manager->Initialize()) {
    std::cerr << "Failed to initialize cursor theme manager\n";
    return 1;
  }
  std::cout << "Cursor theme manager initialized\n";

  // Initialize Qt theme manager.
  if (!qt_manager->Initialize()) {
    std::cerr << "Failed to initialize Qt theme manager\n";
    return 1;
  }
  std::cout << "Qt theme manager initialized\n";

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
