# Flake Personalization Manager

## Project Overview

Flake Personalization Manager is the theme manager for Flake Shell. It runs as a singleton service with D-Bus interfaces to manage system appearance settings.

## Core Functionality

1. Query installed GTK themes
2. Set GTK theme for light/dark mode
3. Query installed icon themes
4. Set icon theme for light/dark mode
5. Query installed cursor themes
6. Set cursor theme for light/dark mode
7. Query installed Qt themes (QWidget + QtQuick)
8. Set Qt theme for light/dark mode
9. Set system light/dark mode
10. Configure automatic light/dark mode toggling (CORN)

## Architecture

The project follows a modular architecture where each theme manager is a separate component:

- **ConfigManager**: Loads and saves persistent theme configuration
- **DBusManager**: Handles D-Bus service registration and interface exposure
- **GtkThemeManager**: Manages GTK theme settings
- **IconThemeManager**: Manages icon theme settings
- **CursorThemeManager**: Manages cursor theme settings
- **QtThemeManager**: Manages Qt theme settings (QWidget + QtQuick)
- **KvantumThemeManager**: Manages Kvantum theme settings
- **MaterialColorManager**: Generates Material Design colors and seeds from images
- **FlakeWmThemeSync**: Pushes seed color and variant to flake-wm Material Shell
- **ModeManager**: Handles light/dark mode switching and cron auto-toggling

## D-Bus Interface

- Service name: `org.flake.PersonalizationManager`
- Object path: `/org/flake/PersonalizationManager`
- Interface: `org.flake.PersonalizationManager`

### Methods

- `GetInstalledGtkThemes() -> as`: Return installed GTK theme names.
- `GetCurrentGtkTheme() -> s`: Return the active GTK theme name.
- `SetGtkTheme(s light_theme, s dark_theme) -> b`: Set the GTK themes for
  light and dark modes and apply the theme for the current color scheme.
- `GetInstalledIconThemes() -> as`: Return installed icon theme names.
- `GetCurrentIconTheme() -> s`: Return the active icon theme name.
- `SetIconTheme(s light_theme, s dark_theme) -> b`: Set the icon themes for
  light and dark modes and apply the theme for the current color scheme.
- `GetInstalledCursorThemes() -> as`: Return installed cursor theme names.
- `GetCurrentCursorTheme() -> s`: Return the active cursor theme name.
- `SetCursorTheme(s light_theme, s dark_theme) -> b`: Set the cursor themes
  for light and dark modes and apply the theme for the current color scheme.
- `GetInstalledQtWidgetThemes() -> as`: Return installed QWidget style names.
- `GetCurrentQtWidgetTheme() -> s`: Return the active QWidget style name.
- `SetQtWidgetTheme(s light_theme, s dark_theme) -> b`: Set the QWidget styles
  for light and dark modes and apply the style for the current color scheme.
- `GetInstalledQtQuickThemes() -> as`: Return installed QtQuick style names.
- `GetCurrentQtQuickTheme() -> s`: Return the active QtQuick style name.
- `SetQtQuickTheme(s light_theme, s dark_theme) -> b`: Set the QtQuick styles
  for light and dark modes and apply the style for the current color scheme.
- `GetInstalledKvantumThemes() -> as`: Return installed Kvantum theme names.
- `GetCurrentKvantumTheme() -> s`: Return the active Kvantum theme name.
- `SetKvantumTheme(s light_theme, s dark_theme) -> b`: Set the Kvantum themes
  for light and dark modes and apply the theme for the current color scheme.
- `GetMode() -> s`: Return the current mode, `light` or `dark`.
- `SetMode(s mode) -> b`: Set the system mode and apply matching themes.
- `GetAutoToggleEnabled() -> b`: Return whether auto-toggling is enabled.
- `SetAutoToggleEnabled(b enabled) -> b`: Enable or disable auto-toggling.
- `GetLightTime() -> i`: Return the light mode start time in `HHMM` format.
- `GetDarkTime() -> i`: Return the dark mode start time in `HHMM` format.
- `SetAutoToggleSchedule(i light_time, i dark_time) -> b`: Set the auto-toggle
  schedule in integer 24-hour `HHMM` format.
- `SetWallpaper(s image_path) -> b`: Extract a seed color from an image,
  store it, and emit `SeedChanged` if the seed changes.
- `GetSeedColor() -> s`: Return the stored seed color as `#RRGGBB`.
- `SetVariant(s variant) -> b`: Set the Material color scheme variant and
  emit `VariantChanged` if the variant changes.
- `GetVariant() -> s`: Return the configured variant name.

### Properties

- `CurrentGtkTheme` (s, read-only): Currently active GTK theme.
- `LightGtkTheme` (s, read-write): GTK theme configured for light mode.
- `DarkGtkTheme` (s, read-write): GTK theme configured for dark mode.
- `CurrentIconTheme` (s, read-only): Currently active icon theme.
- `LightIconTheme` (s, read-write): Icon theme configured for light mode.
- `DarkIconTheme` (s, read-write): Icon theme configured for dark mode.
- `CurrentCursorTheme` (s, read-only): Currently active cursor theme.
- `LightCursorTheme` (s, read-write): Cursor theme configured for light mode.
- `DarkCursorTheme` (s, read-write): Cursor theme configured for dark mode.
- `CurrentQtWidgetTheme` (s, read-only): Currently active QWidget style.
- `LightQtWidgetTheme` (s, read-write): QWidget style configured for light mode.
- `DarkQtWidgetTheme` (s, read-write): QWidget style configured for dark mode.
- `CurrentQtQuickTheme` (s, read-only): Currently active QtQuick style.
- `LightQtQuickTheme` (s, read-write): QtQuick style configured for light mode.
- `DarkQtQuickTheme` (s, read-write): QtQuick style configured for dark mode.
- `CurrentKvantumTheme` (s, read-only): Currently active Kvantum theme.
- `LightKvantumTheme` (s, read-write): Kvantum theme configured for light mode.
- `DarkKvantumTheme` (s, read-write): Kvantum theme configured for dark mode.
- `CurrentMode` (s, read-only): Current mode, `light` or `dark`.
- `AutoToggleEnabled` (b, read-write): Whether auto-toggling is enabled.
- `LightTime` (i, read-only): Configured light mode start time in `HHMM` format.
- `DarkTime` (i, read-only): Configured dark mode start time in `HHMM` format.
- `SeedColor` (s, read-only): Stored seed color as `#RRGGBB`.
- `Variant` (s, read-write): Material color scheme variant.

### Signals

- `SeedChanged(s seed_color)`: Emitted when `SetWallpaper` changes the stored
  seed color.
- `VariantChanged(s variant)`: Emitted when `SetVariant` changes the variant.

Changes to `SeedColor` and `Variant` also emit standard
`org.freedesktop.DBus.Properties.PropertiesChanged`.

The service ships a D-Bus activation file so clients can call `GetAll` to
start it and fetch the initial state, then listen for `PropertiesChanged`.
The service also emits `PropertiesChanged` for `SeedColor` and `Variant` at
startup so earlier subscribers receive the current state.

## Code Style Guidelines

### File Organization

Each class must have its own directory:
```
src/
├── gtk_theme_manager/
│   ├── gtk_theme_manager.h
│   └── gtk_theme_manager.cc
├── icon_theme_manager/
│   ├── icon_theme_manager.h
│   └── icon_theme_manager.cc
├── main.cc  # main.cc stays in src/ root
└── ...
```

### Namespace Style

**Forbidden**: Nested namespace syntax (C++17)
```cpp
// DO NOT USE THIS
namespace flake::personalization::manager {
// code
}  // namespace flake::personalization::manager
```

**Required**: Traditional nested namespace
```cpp
namespace flake {
namespace personalization {
namespace manager {

// code starts here

}  // namespace manager
}  // namespace personalization
}  // namespace flake
```

### Conditional Statements

**Forbidden**: Inline if statements
```cpp
// DO NOT USE THIS
if (condition)
  DoSomething();
```

**Required**: Always use braces
```cpp
if (condition) {
  DoSomething();
}
```

### File Headers

Every file must have:
1. Full GPL-3.0 license boilerplate
2. Copyright line with author name and email
3. One-line description of the file's purpose

Example:
```cpp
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
 * GTK theme manager for querying and setting GTK themes.
 */
```

### Class Documentation

All classes must have Doxygen comments:
```cpp
/**
 * @brief Manages GTK theme settings.
 *
 * This class provides functionality to query installed GTK themes
 * and set the active theme for light and dark modes.
 */
class GtkThemeManager {
  // ...
};
```

### Configuration

Light and dark theme settings are persisted in
`$XDG_CONFIG_HOME/flake-personalization-manager/config.ini` (or
`~/.config/flake-personalization-manager/config.ini`). On startup, managers
load configured themes and apply the theme matching the current color scheme.
Auto-toggling is implemented with standard user cron jobs managed in the
user crontab.

### Comments

- All comments must be written in simple English
- Use Doxygen format for class and method documentation
- Keep comments concise and clear

### Documentation Updates

Update this document when:
- D-Bus interfaces change
- New features are added
- Architecture changes
- Roadmap changes

## Build System

The project uses Bazel as the build system with:
- C++17 standard
- Google C++ style guide
- Strict linting (cpplint, clang-tidy)
- Position-independent code

### Build Commands

```bash
# Build all targets
bazel build //...

# Run unit tests
bazel test //...

# Build specific target
bazel build //src/gtk_theme_manager:gtk_theme_manager

# Run linters
cpplint --recursive src/
clang-tidy src/**/*.cc -- -std=c++17 -I. \
  -Ilib/material-color-utilities -Ilib/abseil-cpp \
  -Ilib/gtest/googletest/include
```

## Dependencies

- **rules_cc**: C++ rules for Bazel
- **platforms**: Platform definitions
- **sdbus-c++**: D-Bus C++ bindings
- **glib/gio**: GSettings and system integration
- **Qt6**: Qt Widgets integration
- **Abseil**: Logging and common libraries (vendored in `lib/abseil-cpp`)
- **Google Test**: Unit testing framework (vendored in `lib/gtest`)

## Logging and Testing

- Use Abseil logging (`ABSL_LOG`) for application logging.
- Use Google Test and `cc_test` targets for unit tests.

## Development Status

Currently implemented:
- [x] Project structure
- [x] GTK theme manager
- [x] Icon theme manager
- [x] Cursor theme manager
- [x] Qt theme manager
- [x] Kvantum theme manager
- [x] Mode manager
- [x] Material color manager
- [x] Auto-toggling (CORN)
- [x] D-Bus integration

## License

GNU General Public License v3.0 or later (GPL-3.0-or-later)
