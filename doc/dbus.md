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
```
