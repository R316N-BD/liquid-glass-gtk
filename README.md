# Liquid Glass GTK & GNOME Shell — v2.0.0-beta

> [!WARNING]
> **Beta Software (`v2.0.0-beta`):** This project is in active **Beta** development. Visual glitches, performance bottlenecks on older GPUs, or breakages across GNOME Shell / GTK / Libadwaita updates may occur. Contributions, bug reports, GPU/display test results, and Pull Requests are very welcome!

A unified **Liquid Glass** visual theme for GNOME Shell, GTK 3, GTK 4 / Libadwaita, and GDM, featuring a custom native C / GLSL 3.30 compositor effect for Mutter 51+ with real-time refraction, chromatic dispersion, linear-light Dual Kawase blur, adaptive WCAG contrast, and Touch Glow.

---

## Screenshots

| Nautilus (Files) — Liquid Glass | Calendar & Notifications Popover |
| :---: | :---: |
| ![Nautilus Liquid Glass](assets/screenshots/nautilus-glass.jpg) | ![Calendar and Notifications Liquid Glass](assets/screenshots/calendar-notifications.jpg) |

| GNOME Overview, Search & Dock | GNOME Help — Smoked Translucent Glass |
| :---: | :---: |
| ![GNOME Overview and Dock](assets/screenshots/overview-dock.png) | ![GNOME Help Smoked Glass](assets/screenshots/gnome-help-smoked.jpg) |

<p align="center">
  <img src="assets/screenshots/app-grid-glass.jpg" alt="App Grid, Folders and Hover Liquid Glass"><br>
  <em>App Grid, Folders &amp; Hover Liquid Glass</em>
</p>

---

## Features

- **Native Mutter 51+ Compositor Effect (`native-effect/`):**
  - Custom `Clutter.Effect` written in C and GLSL 3.30 (`lg-effect.c`, `lg-capture.c`, `lg-blur.c`).
  - Physically inspired **Snell refraction**, **blue > red chromatic dispersion**, **Schlick Fresnel** edge highlights, **linear-light ping-pong Dual Kawase blur**, **WCAG adaptive contrast**, and **Touch Glow** pointer interactions.
  - Background blur caching, partial redraw clipping, and 30 Hz motion throttling to reduce GPU load while keeping animations smooth.
- **Modular GNOME Shell Extension (`gnome-shell-extension/liquid-glass@liquidglass.local/`):**
  - Covers Panel, DateMenu & Notifications, Quick Settings, Dash/Dock, Overview, Search, AppGrid, App Folders, OSD, Window/Workspace Switchers, Modal/Polkit/Prompt Dialogs, and Lock Screen (`unlock-dialog`).
  - **20 languages** supported via gettext (`po/`) and `prefs.js` live calibration.
  - Respects GNOME accessibility settings (**Reduced Motion** / `enable-animations` and **Reduced Transparency**).
- **GTK 3, GTK 4 & Libadwaita 1.10 (`gtk-3.0/`, `gtk-4.0/`):**
  - Translucent smoked-glass styling, headerbars, sidebars, popovers, OSDs, destructive/accent buttons, and automatic Flatpak override setup.
- **Optional GDM Login Screen (`gdm-glass/`):**
  - Separate GResource integration for `gnome-shell --mode=gdm` with pristine backup, TTY-safe restoration (`restore-gdm.sh`), and optional `systemd` auto-sync (`setup-auto-sync.sh`).
- **Runtime Profiler (`tools/lg-profiler.py`):**
  - Collects CPU, RSS memory, multi-GPU clock/utilization (Intel `i915`/`xe`, AMD `amdgpu`, NVIDIA), Cogl paint timings, blur cache hit rate, and bottleneck diagnostics.

---

## Requirements & GPU Scaling

Tested on **Arch Linux** with **GNOME Shell 51+ (51.2 / Mutter 51)**, **GTK 3 & GTK 4 / Libadwaita 1.10**, and **OpenGL 3.3 / GLSL 3.30** (tested on Intel HD Graphics 3000).

Automatic GPU tier & display adaptation (`native-effect/lg-gpu.c`):
- **Modern GPUs (`LG_GPU_TIER_HIGH`):** AMD (`amdgpu`), NVIDIA (`nvidia`), Intel Iris/Xe/Arc (`i915` Gen 7.5+ & `xe`), Apple Silicon (`asahi`), `panthor`, `msm`. Unlocks native refresh rate updates (`60/120/144/240 Hz`), `60 Hz` unfocused window updates, FP16/10-bit HDR render targets when supported by the stage/driver, HiDPI-scaled 4-level Dual Kawase blur (`W/16`) for 4K/HiDPI displays, and automatic fallback to 8-bit if a driver rejects FP16 FBOs.
- **Legacy / Integrated GPUs (`LG_GPU_TIER_LOW`):** Intel HD 3000/4000 (`i915` SNB/IVB), `radeon`, `nouveau`, `vmwgfx`. Preserves `30 Hz`/`15 Hz` re-blur throttling and 2/3-level 8-bit ping-pong Dual Kawase blur.
- **Manual override:** set `LIQUID_GLASS_GPU_TIER=low` or `LIQUID_GLASS_GPU_TIER=high` in the environment if needed.

Build dependencies:
- `meson`
- `ninja`
- `gcc`
- `pkgconf`
- `gobject-introspection`
- `gettext`
- `libmutter-51` / `mutter-clutter-51` / `mutter-cogl-51` / `epoxy` development headers

---

## Install & Uninstall

```bash
./install.sh
```

`install.sh` cleans build caches, compiles the native C/GLSL module, compiles extension schemas and translations, installs the GNOME Shell extension, links GTK 3/4 themes, and configures Flatpak permissions. Log out and log back in after the first install, then enable/configure **Liquid Glass** in Extension Manager.

To uninstall:

```bash
./uninstall.sh
```

---

## Optional: GDM Login Screen

> [!CAUTION]
> GDM runs in a separate `gnome-shell --mode=gdm` instance and modifies `/usr/share/gnome-shell/gnome-shell-theme.gresource` (a pristine `.liquid-glass.bak` backup is created automatically).

```bash
# One-time install
sudo ./gdm-glass/install-gdm.sh

# Or enable automatic sync when blur/saturation/wallpaper changes
sudo ./gdm-glass/setup-auto-sync.sh

# Restore original GDM theme anytime (including from TTY Ctrl+Alt+F3)
sudo ./gdm-glass/restore-gdm.sh
```

---

## Profiler & Debugging

Measure live compositor performance and inspect shader/cache bottlenecks:

```bash
./tools/lg-profiler.py --duration 15
```

Check GNOME Shell logs:

```bash
journalctl --user -b --no-pager | grep -iE 'liquid|cogl|JS ERROR' | tail -n 30
```

---

## Changelog & Notable Improvements

### `v2.0.0-beta` (Current)
- **Optical Physics & Shader Engine:** Snell's law refraction (`IOR = 1.5`), blue > red chromatic dispersion, Schlick Fresnel reflections, convex squircle bevels, linear-light 3-level Dual Kawase blur, energy-conserving diffusion, Touch Glow, and WCAG adaptive contrast.
- **Performance, VRAM & Multi-GPU Scaling:** Interior pixel fast-path (measured `-37.3%` to `-46.2%` frame-time reduction on Intel HD Graphics 3000: `13.06 ms → 8.19 ms` and `21.54 ms → 11.59 ms`), ping-pong blur FBO reuse (`-2` FBOs per window), shared `CoglPipeline` templates (`0` shader-proliferation warnings), quantized FBO allocation, automatic GPU tier detection (`lg-gpu.c`: native refresh rate `60–240 Hz`, FP16/10-bit HDR capture/blur, and 4K/HiDPI 4-level Dual Kawase on modern AMD/NVIDIA/Intel Iris/Xe/Arc/Asahi GPUs, while preserving `30 Hz`/`15 Hz` throttling on legacy GPUs), pointer-only repaint cache reuse, and automatic VRAM release when windows are hidden/minimized.
- **Compositor & Visual Bug Fixes:** Fixed multi-rectangle `MtkRegion` self-capture on Dash/Top Bar, eliminated overlapping-window drag flicker (`LG_CAPTURE_DEFER` cache reuse), fixed Top Bar double clock pill and Dash hover layout shifts, fixed GTK 4 popover double borders, and added smoked translucent glass for code/text editors and terminals.
- **GNOME 51+, Libadwaita 1.10 & HIG Accessibility:** Full `45/45` Libadwaita `@define-color` tokens, GNOME Shell 51 surfaces (Overview wallpaper backdrop, `AppFolderDialog`, `AccessDialog`, `CloseDialog`, Quick Settings, OSD, switchers, popups), GNOME HIG focus rings & screen-reader metadata, Reduced Motion (`enable-animations`) & Reduced Transparency toggles, and 20-language localization.
- **Modular Architecture, GDM & Diagnostics:** Split native C effect and GNOME Shell extension into focused modules (`native-effect/lg-*.c`, `modules/*.js`), added independent `gdm-glass/` login screen integration (pristine backup, TTY restore, `systemd` auto-sync), added `./tools/lg-profiler.py` live bottleneck profiler, and added clean cache rebuilds in `./install.sh`.

### `v1.0.0` (Initial Foundation)
- Initial native Mutter `Clutter.Effect`, GTK 3/4 translucent themes, Flatpak overrides, and `prefs.js` real-time configuration.

---

## Contributing (Help Wanted!)

Because this project is in **Beta**, community help is especially appreciated:
- **Bug reports:** Open an issue with your distro, GNOME Shell/Mutter version, GPU driver, and `journalctl` / `lg-profiler.py` output.
- **Fixes & PRs:** Pull Requests for shader optimizations, multi-GPU / multi-monitor fixes, GTK/Libadwaita widget coverage, translations, or GNOME Shell compatibility are very welcome!

---

## Documentation

- [Coverage Matrix](docs/COVERAGE_MATRIX.md)
- [Architecture & Liquid Glass Spec](docs/VIDRO-LIQUIDO.md)
- [Roadmap](docs/ROADMAP.md)
- [Technical Decisions](docs/DECISIONS.md)
- [Known Issues](docs/KNOWN_ISSUES.md)
- [Work Progress](docs/WORK_PROGRESS.md)
