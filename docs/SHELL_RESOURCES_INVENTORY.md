# GNOME Shell Resource Inventory (Phase 00.2)

**Recorded:** 2026-12-09  
**Source GResource:** `/usr/share/gnome-shell/gnome-shell-theme.gresource` (GNOME Shell `51.2`)  
**Temporary Audit Directory:** `/home/john/.gemini/antigravity/brain/5a0798c3-c326-4936-8702-cb3606fb480e/scratch/gnome-shell-theme/`  
**Rule:** Audit-only artifact. No upstream or project source files were modified, and resource presence does not imply Liquid Glass visual coverage.

---

## 1. Extracted Resources & Integrity Verification

All 8 resources (`652K` total) were extracted with `gresource extract` and verified non-empty:

| Resource Path | Extracted File | Size | Lines | Unique Selectors / Root |
|---|---|---:|---:|---|
| `/org/gnome/shell/theme/gnome-shell-dark.css` | `gnome-shell-dark.css` | 197K | 3614 | 2181 unique selectors |
| `/org/gnome/shell/theme/gnome-shell-light.css` | `gnome-shell-light.css` | 195K | 3615 | 2181 unique selectors |
| `/org/gnome/shell/theme/gnome-shell-high-contrast.css` | `gnome-shell-high-contrast.css` | 217K | 3977 | 2182 unique selectors |
| `/org/gnome/shell/theme/pad-osd.css` | `pad-osd.css` | 504 B | 29 | 6 unique selectors |
| `/org/gnome/shell/theme/calendar-today.svg` | `calendar-today.svg` | 727 B | 0 (1-line) | Valid SVG (`32x32`) |
| `/org/gnome/shell/theme/calendar-today-light.svg` | `calendar-today-light.svg` | 718 B | 0 (1-line) | Valid SVG (`32x32`) |
| `/org/gnome/shell/theme/gnome-shell-start.svg` | `gnome-shell-start.svg` | 13K | 343 | Valid SVG (`600x400`) |
| `/org/gnome/shell/theme/workspace-placeholder.svg` | `workspace-placeholder.svg` | 4.2K | 119 | Valid SVG (`27x76`) |

---

## 2. CSS Comparison: Dark, Light, High-Contrast, Pad OSD vs. `stylesheet.css`

- **Dark vs. Light (`gnome-shell-dark.css` vs. `gnome-shell-light.css`):**
  - Identical selector set (`2181` selectors; `dark - light = 0`, `light - dark = 0`).
  - Differences are purely palette, alpha, and border color values.
- **High-Contrast vs. Dark (`gnome-shell-high-contrast.css` vs. `gnome-shell-dark.css`):**
  - Adds 1 exclusive selector (`.window-icon`) and `+363` lines of high-contrast border/background overrides.
- **`pad-osd.css`:**
  - Isolated 6-selector stylesheet for Wacom/tablet pad OSD overlays: `.Button`, `.Label`, `.Leader`, `.Ring`, `.TouchRing`, `.TouchStrip`.
- **Project `gnome-shell-extension/liquid-glass@liquidglass.local/stylesheet.css` (`91` unique selectors):**
  - `60 / 91` selectors match upstream `gnome-shell-dark.css` verbatim.
  - `31 / 91` are composite/descendant selectors (mostly `StLabel` contrast rules).
  - **Non-existent / legacy tokens in GNOME Shell `51.2` upstream CSS** (candidate cleanup during Phase 04): `.events-section-title`, `.quick-menu-toggle`, `.quick-toggle-arrow`.
  - **Upstream Shell surfaces present in `gnome-shell-dark.css` not yet styled in `stylesheet.css`:** `.login-dialog`, `.end-session-dialog`, `.access-dialog`, `.audio-device-selection-dialog`, `.candidate-popup-boxpointer`, `.keyboard-key`, `pad-osd`.

---

## 3. SVG Resource Inspection

| File | Dimensions | `viewBox` | Elements | Visual Purpose |
|---|---|---|---|---|
| `calendar-today.svg` | `32` × `32` | `None` | `1 svg`, `1 circle` | Today indicator dot/circle in dark Calendar widget |
| `calendar-today-light.svg` | `32` × `32` | `None` | `1 svg`, `1 circle` | Today indicator dot/circle in light Calendar widget |
| `gnome-shell-start.svg` | `600` × `400` | `0 0 600 400` | `11 path`, `1 circle`, `10 linearGradient`, `4 radialGradient`, `6 g` | GNOME Shell startup/tour splash illustration |
| `workspace-placeholder.svg` | `27` × `76` | `None` | `1 rect`, `2 path`, `2 radialGradient`, `2 linearGradient`, `2 g` | Empty workspace edge placeholder graphic |

## 4. Other Installed GNOME Shell GResources & Portal Backends (Phase 00.2 / 00.4)

| GResource File | Resource Count | Contents Summary |
|---|---|---|
| `gnome-shell-dbus-interfaces.gresource` | 56 | DBus XML interface definitions (`org.freedesktop.*`, `org.Gtk.MountOperationHandler`, `net.reactivated.Fprint`) |
| `gnome-shell-icons.gresource` | 70 | Symbolic SVG icons (`scalable/actions/*-symbolic.svg`, `color-pick.svg`) |
| `gnome-shell-osk-layouts.gresource` | 68 | On-screen keyboard layout JSON files (`*.json`) |
| `gnome-shell-theme.gresource` | 8 | Shell CSS (`dark`, `light`, `high-contrast`, `pad-osd`) and 4 SVGs (fully extracted & inspected above) |
| `org.gnome.ScreenSaver.src.gresource` | 6 | JS DBus service (`screenSaverService.js`, `dbusService.js`, helpers) |
| `org.gnome.Shell.Extensions.src.gresource` | 13 | JS extension prefs service (`extensionPrefsDialog.js`, `extensionsService.js`, `extension-error-page.ui`) |
| `org.gnome.Shell.Notifications.src.gresource` | 6 | JS notification daemon (`notificationDaemon.js`, `dbusService.js`) |
| `org.gnome.Shell.Screencast.src.gresource` | 8 | JS screencast service (`screencastService.js`, `dbusService.js`) |

**XDG Desktop Portal Backends (`/usr/share/xdg-desktop-portal/portals/`):**
- `gnome.portal` (`org.freedesktop.impl.portal.desktop.gnome`, `UseIn=gnome`): `Access`, `Account`, `AppChooser`, `Background`, `Clipboard`, `DynamicLauncher`, `FileChooser`, `GlobalShortcuts`, `InputCapture`, `Lockdown`, `Notification`, `Print`, `RemoteDesktop`, `ScreenCast`, `Screenshot`, `Settings`, `Usb`, `Wallpaper`.
- `gtk.portal` (`org.freedesktop.impl.portal.desktop.gtk`, `UseIn=gnome`): `FileChooser`, `AppChooser`, `Print`, `Notification`, `Inhibit`, `Access`, `Account`, `Email`, `DynamicLauncher`, `Lockdown`, `Settings`.

---

## 5. Original GNOME Shell 51.2 Styles, States & High-Contrast Overrides (Phase 00.2)

Measured across extracted upstream stylesheets (`gnome-shell-dark.css`, `gnome-shell-light.css`, `gnome-shell-high-contrast.css`):

- **Blur & Transparency:** `backdrop-filter` / `backdrop` rules = `0` in all three stylesheets. GNOME Shell does **not** perform blur via CSS; real background blur is applied in Clutter/Cogl via `Shell.BlurEffect` (or native `ClutterEffect` / `LiquidGlassEffect`). Translucent tints use `rgba()` (`177` in dark, `181` in light, `419` in high-contrast).
- **Shadows & Elevation:** `box-shadow` = `122` (dark), `123` (light), `404` (high-contrast); `text-shadow` = `0` across all three.
- **Transitions & Animations:** `28` transition declarations (`100ms`, `150ms`, `200ms`, `250ms`, `400ms`, `500ms all ease`, and `border-width 300ms` / `box-shadow 300ms`).
- **High-Contrast Overrides (`gnome-shell-high-contrast.css`):** `+363` lines over dark (`3977` vs `3614`), adding `.window-icon`, `3.3x` more `box-shadow` rules (`404` vs `122`), and more explicit `border` (`264` vs `206`) and `rgba()` (`419` vs `177`) rules for focus/contrast boundaries.
- **Interaction States (`gnome-shell-dark.css`):** `:hover` (`636`), `:active` (`586`), `:focus` (`432`), `:checked` (`334`), `:selected` (`131`), `:insensitive` (`127`). Note: St CSS uses `:insensitive` rather than `:disabled` (`0`), and `:outlined` (`0`) does not exist in upstream Shell 51.2 CSS.

---

## 6. Surface Catalog, Rendering Ownership & Integration Boundaries (Phase 00.2 / 00.4)

| Surface Group | Identified Selectors / Actors | Primary Rendering Owner | Associated Resources | Integration Limitations / Capability Boundary |
|---|---|---|---|---|
| **Top Bar & Quick Settings** | `#panel`, `.quick-settings`, `.quick-toggle`, `.quick-toggle-menu`, `.quick-slider`; `Main.panel`, `quickSettings.menu.box` | **GJS / St** (layout/CSS) + **Clutter / Cogl** (`Shell.BlurEffect`) | `gnome-shell-dark/light/hc.css`, `gnome-shell-icons.gresource` | `extension.js` attaches `Shell.BlurEffect`; `.quick-menu-toggle` & `.quick-toggle-arrow` absent in Shell 51.2 upstream CSS |
| **Calendar & Notifications** | `#calendarArea`, `.calendar`, `.calendar-day-with-events`, `.datemenu-displays-box`, `.message`, `.notification-banner`; `dateMenu.menu.box` | **GJS / St** + **Clutter / Cogl** (`Shell.BlurEffect`) | `gnome-shell-dark/light/hc.css`, `calendar-today*.svg`, `org.gnome.Shell.Notifications.src.gresource` | `.events-section-title` absent in Shell 51.2 upstream CSS; notification daemon runs via DBus/Shell |
| **Overview & App Grid** | `#overview`, `.search-entry`, `.app-folder-dialog`, `.overview-icon`; `overview.searchEntry`, `_appDisplay` | **GJS / St** + **Clutter / Mutter** (window clones) | `gnome-shell-dark/light/hc.css`, `workspace-placeholder.svg` | Window clones skipped in `LiquidGlassEffect` (`clutter_actor_is_in_clone_paint()`) to prevent mirror-tunnel recursion |
| **Dock / Dash** | `#dash .dash-background`; `overview.dash._background`, `_dashContainer` | **GJS / St** + **Clutter / Cogl** (`Shell.BlurEffect`) | `gnome-shell-dark/light/hc.css` | Extension hooks internal Dash actors (`_background`, `_dashContainer`); subject to upstream Shell actor renames |
| **Lock Screen** | `.unlock-dialog`; `session-modes: ["user", "unlock-dialog"]` | **GJS / St** + **Mutter / Clutter** | `gnome-shell-dark/light/hc.css`, `org.gnome.ScreenSaver.src.gresource` | Upstream `.unlock-dialog` background is already transparent over Shell wallpaper blur; requires `unlock-dialog` session mode |
| **OSD (Volume / Brightness / Screenshot)** | `.osd-window`, `.screenshot-ui-panel`; `Main.screenshotUI._panel` | **GJS / St** + **Clutter / Cogl** | `gnome-shell-dark/light/hc.css`, `gnome-shell-icons.gresource` | Transient overlays; `.osd-window` uses `border-radius: 999px` and `#2e2e33` upstream |
| **Login & Session Dialogs** | `.login-dialog`, `.end-session-dialog`, `.modal-dialog`, `.access-dialog`, `.audio-device-selection-dialog` | **GJS / St** + **Mutter / GDM** | `gnome-shell-dark/light/hc.css`, `gnome-shell-start.svg` | `.login-dialog` runs in GDM greeter session (outside user extension unless enabled system-wide); others not yet styled in `stylesheet.css` |
| **OSK & Pad OSD** | `.keyboard-key`, `.candidate-popup-boxpointer`, `pad-osd` (`.Button`, `.Ring`, `.TouchRing`, `.TouchStrip`) | **GJS / St** + **Clutter / IBus** | `pad-osd.css`, `gnome-shell-osk-layouts.gresource` (68 JSONs) | Not styled in `stylesheet.css`; IBus/Fcitx external IME popups and Pad OSD are isolated overlays |
| **XDG Portals & App Windows** | `FileChooser`, `Print`, `AppChooser`, `Settings`, `GtkWindow` / `AdwWindow` | **XDG Portal** (`gnome.portal` / `gtk.portal`) + **GTK** (contents) + **Mutter / Cogl** (`LiquidGlassEffect` backdrop) | `gtk-3.0/gtk.css`, `gtk-4.0/gtk.css` | Portal-presented windows are owned by the portal backend (`xdg-desktop-portal-gnome` / `-gtk`), not the calling app's CSS; non-GTK app interiors (Firefox/Chromium/Electron/Qt), SSD, and `org.freedesktop.portal.Settings` DBus cannot be themed by GTK CSS or extension |

**Extension vs. Mutter Capability Boundary:**
- **Extension-accessible (GJS + `LiquidGlassEffect`):** `StWidget` CSS (`stylesheet.css`), attaching `Shell.BlurEffect` to Shell UI actors, attaching `LiquidGlassEffect` (`ClutterEffect`) to `Meta.WindowActor`s, `frame_rect` vs `buffer_rect` bounds, `redraw_clip` partial blit, and `touch-glow` pointer tracking.
- **Mutter-internal (outside extension):** Window stacking/occlusion policy, compositor damage tracking internals, workspace/minimize/maximize animations, monitor hotplug/fractional scaling transforms, and SSD frames.

See [ROADMAP.md](ROADMAP.md) (Phase `00.2`, `00.4`, and `04`) and [COVERAGE_MATRIX.md](COVERAGE_MATRIX.md).
