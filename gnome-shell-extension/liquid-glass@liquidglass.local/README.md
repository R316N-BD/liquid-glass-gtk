# Liquid Glass — GNOME Shell 51+ Extension

GNOME Shell extension (`liquid-glass@liquidglass.local`) combining:
1. **`LiquidGlassEffect` (`native-effect/`):** native `ClutterEffect` + GLSL shader with Dual Kawase blur, rounded-SDF edge refraction, chromatic aberration, diagonal specular highlights, and cursor-tracking Touch Glow.
2. **GNOME Shell UI (`stylesheet.css` + `Shell.BlurEffect`):** glass styling for Top Bar, Quick Settings, Calendar/Notifications, Dash, App Grid, Switchers, Screenshot UI, and Lock Screen.
3. **Live Preferences (`prefs.js`):** real-time sliders and toggles in English + 20 `gettext` translations (`po/*.po` -> `locale/*/LC_MESSAGES/liquid-glass.mo`).

## Install
Run the unified installer from the repository root:
```bash
cd ../..
./install.sh
```
Then log out and log back in, and open **Extension Manager** to adjust effect parameters.
