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
- Optional linters: `cpplint` and `clang-tidy`.

## Build the Project
Build all targets:

```bash
bazel build //...
```

Run the service:

```bash
./bazel-bin/src/flake_personalization_manager
```

Run code checks:

```bash
cpplint --recursive src/
clang-tidy src/*/*.cc src/main.cc -- -std=c++17 -I. \
  -I/usr/include/glib-2.0 -I/usr/lib/glib-2.0/include
```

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
```

The program applies the configured theme for the current system color scheme
when it starts.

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
  - [ ] Query installed Qt theme (QWidget + QtQuick).
  - [ ] Set installed Qt theme for light/dark mode.
- Light/dark mode.
  - [ ] Set system in light mode/dark mode.
  - [ ] Setup light mode/dark mode CORN auto-toggling.

## COPYING
The project is licensed under GNU GENERAL PUBLIC LICENSE Version 3, or (at
your opinion) any later version of GPL. You may obtain a copy of the license
[here](./COPYING).
