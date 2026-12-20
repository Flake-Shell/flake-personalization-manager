# Flake Personalization Manager
## Introduction
> **NOTE**: Your settings will be saved into a configuration file and the 
> program will override your theme settings according to that configuration 
> file when it is started.

Flake Personalization Manager is the theme manager for Flake Shell. It starts
as a singleton service and owns D-Bus interfaces to manage system appearance
settings.

The planned functionalities are:

1. Query installed GTK themes.
2. Set GTK themes for light and dark mode.
3. Query installed icon themes.
4. Set icon themes for light and dark mode.
5. Query installed cursor themes.
6. Set cursor themes for light and dark mode.
7. Query installed Qt themes (QWidget + QtQuick).
8. Set Qt themes for light and dark mode.
9. Set the system to light or dark mode.
10. Configure CORN automatic light/dark mode toggling.

## Builds With
- C++17.
- Bazel 9.

## Dependencies
- Bazel.
- `sdbus-c++` (D-Bus C++ bindings).
- `glib-2.0`, `gio-2.0`, and `gobject-2.0` development files.
- Qt6 Widgets development files.
- Optional linters: `cpplint` and `clang-tidy`.

## Build the Project
Build all targets:

```bash
bazel build //...
```

Run unit tests:

```bash
bazel test //...
```

Run the service:

```bash
./bazel-bin/src/flake_personalization_manager
```

Run code checks:

```bash
cpplint --recursive src/
clang-tidy src/*/*.cc src/main.cc -- -std=c++17 -I. \
  -Ilib/material-color-utilities -Ilib/abseil-cpp \
  -Ilib/gtest/googletest/include \
  -I/usr/include/glib-2.0 -I/usr/lib/glib-2.0/include \
  -I/usr/include/qt6 -I/usr/include/qt6/QtCore -I/usr/include/qt6/QtGui \
  -I/usr/include/qt6/QtWidgets -DQT_NO_KEYWORDS
```

Install from a Bazel build:

```bash
bazel run //:install -- --prefix=/usr --destdir=DIR
```

## Packaging

### Arch Linux

Build the package from the `arch` directory:

```bash
cd arch
makepkg
```

### Debian / Ubuntu

Build a Debian package from the repository root:

```bash
dpkg-buildpackage -us -uc -b
```

A recent `bazel` must be available on `PATH`; Debian and Ubuntu do not
package a recent enough version.

## Configuration
Theme settings are saved in:

- `$XDG_CONFIG_HOME/flake-personalization-manager/config.ini`
- or `~/.config/flake-personalization-manager/config.ini` if
  `XDG_CONFIG_HOME` is not set.

Example configuration:

```ini
[gtk]
light_theme=adw-gtk3
dark_theme=adw-gtk3-dark

[icon]
light_theme=gxde
dark_theme=gxde-dark

[cursor]
light_theme=Adwaita
dark_theme=Breeze_Light

[qt_widget]
light_theme=Breeze
dark_theme=Darkly

[qt_quick]
light_theme=Basic
dark_theme=Material

[kvantum]
light_theme=KvArc
dark_theme=KvArcDark

[mode]
mode=light
auto_toggle=false
light_time=700
dark_time=1900

[material_color]
seed_color=#2196F3
variant=tonal-spot
```

Passing a wallpaper image path to the `SetWallpaper` D-Bus method computes a
seed color with Material Color Utilities, stores it in `[material_color]`, and
emits `SeedChanged` when the seed changes. The color scheme variant can be set
with `SetVariant`; valid variants are `tonal-spot`, `content`, `expressive`,
`fidelity`, `fruit-salad`, `monochrome`, `neutral`, `vibrant`, and `rainbow`.

When the seed color or variant changes, the service also synchronizes the
Material Shell palette in flake-wm through its `SetTheme` D-Bus method
(`cc.charofstring.FlakeWM.MaterialTheme`), preserving flake-wm's current mode.
Seed-only updates preserve flake-wm's current variant, and variant-only
updates preserve flake-wm's current seed. At startup both saved seed and
variant are sent to flake-wm once.

The program applies the configured theme for the current system color scheme
when it starts. Qt settings are also written to `qt6ct/qt6ct.conf`,
`qt5ct/qt5ct.conf`, `QtProject/qtquickcontrols2.conf`, and
`environment.d/60-flake-personalization-manager.conf` in the configuration
directory. Kvantum theme settings are written to `Kvantum/kvantum.kvconfig`.

Auto-toggling is implemented with standard user cron jobs. When it is enabled,
the service installs a managed block in the user crontab that calls
`SetMode` at `light_time` and `dark_time`. Disabling auto-toggling removes
only that managed block and keeps existing user cron jobs.

Times use integer **24-hour** `HHMM` format and are zero-padded automatically:
`0` means `00:00`, `12` means `00:12`, `700` means `07:00`, and `1700` means
`17:00`. Wrap-around schedules such as `light_time=2000` and
`dark_time=600` are also supported.

## D-Bus Interface
Please refer to [doc/dbus.md](./doc/dbus.md).

## Roadmap
- GTK theme.
  - [x] Query installed GTK theme.
  - [x] Set GTK theme for light/dark mode.
- Icon & cursors.
  - [x] Query installed icon theme.
  - [x] Set installed icon theme for light/dark mode.
  - [x] Query installed cursor theme.
  - [x] Set installed cursor theme for light/dark mode.
- Qt theming.
  - [x] Query installed Qt theme (QWidget + QtQuick).
  - [x] Set installed Qt theme for light/dark mode.
- Light/dark mode.
  - [x] Set system in light mode/dark mode.
  - [x] Setup light mode/dark mode CORN auto-toggling.

## COPYING
The project is licensed under GNU GENERAL PUBLIC LICENSE Version 3, or (at
your opinion) any later version of GPL. You may obtain a copy of the license
[here](./COPYING). Third-party notices are listed in [NOTICE](./NOTICE).
