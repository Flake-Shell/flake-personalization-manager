# D-Bus Interface Instructions
- Service name: `org.flake.PersonalizationManager`
- Object path: `/org/flake/PersonalizationManager`
- Interface: `org.flake.PersonalizationManager`

## Singleton

The service is a singleton enforced by the D-Bus well-known name. If another
instance already owns `org.flake.PersonalizationManager`, the new instance
prints a message and exits with code 0.

## Methods

| Method | Signature | Description |
| --- | --- | --- |
| `GetInstalledGtkThemes` | `() -> as` | Return installed GTK theme names. |
| `GetCurrentGtkTheme` | `() -> s` | Return the active GTK theme name. |
| `SetGtkTheme` | `(ss) -> b` | Set light and dark GTK themes. The theme for the current color scheme is applied. |
| `GetInstalledIconThemes` | `() -> as` | Return installed icon theme names. |
| `GetCurrentIconTheme` | `() -> s` | Return the active icon theme name. |
| `SetIconTheme` | `(ss) -> b` | Set light and dark icon themes. The theme for the current color scheme is applied. |
| `GetInstalledCursorThemes` | `() -> as` | Return installed cursor theme names. |
| `GetCurrentCursorTheme` | `() -> s` | Return the active cursor theme name. |
| `SetCursorTheme` | `(ss) -> b` | Set light and dark cursor themes. The theme for the current color scheme is applied. |
| `GetInstalledQtWidgetThemes` | `() -> as` | Return installed QWidget style names. |
| `GetCurrentQtWidgetTheme` | `() -> s` | Return the active QWidget style name. |
| `SetQtWidgetTheme` | `(ss) -> b` | Set light and dark QWidget styles. The style for the current color scheme is applied. |
| `GetInstalledQtQuickThemes` | `() -> as` | Return installed QtQuick style names. |
| `GetCurrentQtQuickTheme` | `() -> s` | Return the active QtQuick style name. |
| `SetQtQuickTheme` | `(ss) -> b` | Set light and dark QtQuick styles. The style for the current color scheme is applied. |
| `GetInstalledKvantumThemes` | `() -> as` | Return installed Kvantum theme names. |
| `GetCurrentKvantumTheme` | `() -> s` | Return the active Kvantum theme name. |
| `SetKvantumTheme` | `(ss) -> b` | Set light and dark Kvantum themes. The theme for the current color scheme is applied. |
| `GetMode` | `() -> s` | Return the current mode, `light` or `dark`. |
| `SetMode` | `(s) -> b` | Set the system mode to `light` or `dark` and apply matching themes. |
| `GetAutoToggleEnabled` | `() -> b` | Return whether automatic toggling is enabled. |
| `SetAutoToggleEnabled` | `(b) -> b` | Enable or disable automatic light/dark toggling. |
| `GetLightTime` | `() -> i` | Return the light mode start time in `HHMM` 24-hour format. |
| `GetDarkTime` | `() -> i` | Return the dark mode start time in `HHMM` 24-hour format. |
| `SetAutoToggleSchedule` | `(ii) -> b` | Set the light and dark mode start times in `HHMM` 24-hour format. |
| `SetWallpaper` | `(s) -> b` | Extract a seed color from a wallpaper image and store it. Emits `SeedChanged` if the seed changes. |
| `GetSeedColor` | `() -> s` | Return the stored seed color as `#RRGGBB`. |
| `SetVariant` | `(s) -> b` | Set the Material color scheme variant. Emits `VariantChanged` if the variant changes. |
| `GetVariant` | `() -> s` | Return the configured Material color scheme variant. |

## Properties

| Property | Type | Access | Description |
| --- | --- | --- | --- |
| `CurrentGtkTheme` | `s` | read-only | Currently active GTK theme. |
| `LightGtkTheme` | `s` | read-write | GTK theme configured for light mode. |
| `DarkGtkTheme` | `s` | read-write | GTK theme configured for dark mode. |
| `CurrentIconTheme` | `s` | read-only | Currently active icon theme. |
| `LightIconTheme` | `s` | read-write | Icon theme configured for light mode. |
| `DarkIconTheme` | `s` | read-write | Icon theme configured for dark mode. |
| `CurrentCursorTheme` | `s` | read-only | Currently active cursor theme. |
| `LightCursorTheme` | `s` | read-write | Cursor theme configured for light mode. |
| `DarkCursorTheme` | `s` | read-write | Cursor theme configured for dark mode. |
| `CurrentQtWidgetTheme` | `s` | read-only | Currently active QWidget style. |
| `LightQtWidgetTheme` | `s` | read-write | QWidget style configured for light mode. |
| `DarkQtWidgetTheme` | `s` | read-write | QWidget style configured for dark mode. |
| `CurrentQtQuickTheme` | `s` | read-only | Currently active QtQuick style. |
| `LightQtQuickTheme` | `s` | read-write | QtQuick style configured for light mode. |
| `DarkQtQuickTheme` | `s` | read-write | QtQuick style configured for dark mode. |
| `CurrentKvantumTheme` | `s` | read-only | Currently active Kvantum theme. |
| `LightKvantumTheme` | `s` | read-write | Kvantum theme configured for light mode. |
| `DarkKvantumTheme` | `s` | read-write | Kvantum theme configured for dark mode. |
| `CurrentMode` | `s` | read-only | Current mode, `light` or `dark`. |
| `AutoToggleEnabled` | `b` | read-write | Whether automatic toggling is enabled. |
| `LightTime` | `i` | read-only | Configured light mode start time in `HHMM` format. |
| `DarkTime` | `i` | read-only | Configured dark mode start time in `HHMM` format. |
| `SeedColor` | `s` | read-only | Stored seed color as `#RRGGBB`. |
| `Variant` | `s` | read-write | Material color scheme variant. |

## Signals

| Signal | Signature | Description |
| --- | --- | --- |
| `SeedChanged` | `(s)` | Emitted with the new seed color when `SetWallpaper` changes the stored seed. |
| `VariantChanged` | `(s)` | Emitted with the new variant when `SetVariant` changes the variant. |

Property changes also emit the standard `org.freedesktop.DBus.Properties`
`PropertiesChanged` signal for `SeedColor` and `Variant`.

## Synchronization

The service is D-Bus activatable through
`/usr/share/dbus-1/services/org.flake.PersonalizationManager.service`. Clients
that start before the service should:

1. Subscribe to `PropertiesChanged` (and optionally `SeedChanged` and
   `VariantChanged`).
2. Call `org.freedesktop.DBus.Properties.GetAll` on the service interface to
   fetch the current `SeedColor` and `Variant`. This also starts the service if
   it is not running.
3. Apply the returned values, then keep applying subsequent property changes.

When the service starts, it emits `PropertiesChanged` for `SeedColor` and
`Variant` so clients that subscribed earlier also receive the current state.

Changes to `SeedColor` or `Variant` are also pushed to flake-wm's Material
Shell theme interface (`cc.charofstring.FlakeWM.MaterialTheme`,
`/cc/charofstring/FlakeWM/MaterialTheme`) via `SetTheme`, using the existing
flake-wm mode (`auto`, `light`, or `dark`). A seed-only change keeps
flake-wm's current variant, and a variant-only change keeps flake-wm's
current seed. At startup both saved seed and variant are sent once.

## Auto-toggling

When auto-toggling is enabled, the service installs standard user cron jobs
that call `SetMode` at the configured light and dark times. Times use integer
24-hour `HHMM` format, for example `700` means `07:00` and `1700` means
`17:00`.

## Examples

```bash
# List installed GTK themes
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager GetInstalledGtkThemes

# Set light and dark GTK themes
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager SetGtkTheme ss "adw-gtk3" "adw-gtk3-dark"

# Read the configured light theme
busctl --user get-property org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager LightGtkTheme

# List installed icon themes
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager GetInstalledIconThemes

# Set light and dark icon themes
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager SetIconTheme ss "gxde" "gxde-dark"

# Read the configured dark icon theme
busctl --user get-property org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager DarkIconTheme

# List installed cursor themes
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager GetInstalledCursorThemes

# Set light and dark cursor themes
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager SetCursorTheme ss "Adwaita" "Breeze_Light"

# Read the configured light cursor theme
busctl --user get-property org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager LightCursorTheme

# List installed QWidget and QtQuick styles
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager GetInstalledQtWidgetThemes
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager GetInstalledQtQuickThemes

# Set light and dark QWidget and QtQuick themes
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager SetQtWidgetTheme ss "Breeze" "Darkly"
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager SetQtQuickTheme ss "Basic" "Material"

# List installed Kvantum themes
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager GetInstalledKvantumThemes

# Set light and dark Kvantum themes
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager SetKvantumTheme ss "KvArc" "KvArcDark"

# Set system mode to dark or light
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager SetMode s "dark"

# Configure the auto-toggle schedule
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager SetAutoToggleSchedule ii 700 1900

# Enable automatic toggling
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager SetAutoToggleEnabled b true

# Compute and store a seed color from a wallpaper image
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager SetWallpaper s "/path/to/wallpaper.jpg"

# Read the stored seed color
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager GetSeedColor

# Set and query the Material color scheme variant
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager SetVariant s "expressive"
busctl --user call org.flake.PersonalizationManager \
  /org/flake/PersonalizationManager \
  org.flake.PersonalizationManager GetVariant
```
