# GNOME Shell & Native C/Cogl Engine Audit (Phases 04–05)

> [!NOTE]
> Historical snapshot (2026-12-09). Line counts, attached actors and `Shell.BlurEffect` usage below are outdated: the extension now uses `LiquidGlassEffect` on Shell surfaces. Current bugs and plan: [RENDERING_FIX_PLAN.md](RENDERING_FIX_PLAN.md).

**Recorded:** 2026-12-09  
**Scope:** Static audit of `native-effect/liquid-glass-effect.c`, `native-effect/meson.build`, `native-effect/build.sh`, `extension.js`, `prefs.js`, `org.gnome.shell.extensions.liquid-glass.gschema.xml`, `install.sh`, and `uninstall.sh`.  
**Rule:** Audit-only artifact. No source code, shaders, or CSS modified; no `[T]` or `[V]` markers promoted.

---

## 1. Native C / Clutter / Cogl Engine (`native-effect/`)

- **Class & Pipeline (`liquid-glass-effect.c`, 665 lines):**
  - `LiquidGlassEffect` subclasses `ClutterEffect` (`G_DEFINE_FINAL_TYPE`), creating 3 `CoglPipeline`s (`downsample_pipeline`, `upsample_pipeline`, `final_pipeline`) with Cogl fragment snippets (`KAWASE_DOWNSAMPLE_REPLACE`, `KAWASE_UPSAMPLE_REPLACE`, `LIQUID_GLASS_FRAGMENT_REPLACE`).
  - GLSL uses `texture2D`, `cogl_sampler0`, and `cogl_color_out` — compatible with OpenGL 3.3 / Intel HD Graphics 3000 (no AVX2 or Vulkan assumptions).
- **Render Targets & Memory Lifecycle:**
  - Allocates 4 per-effect `LgRenderTarget`s (`bg`, `down1` at 1/2, `down2` at 1/4, `up1` at 1/2) lazily via `ensure_target()`.
  - Releases all targets (`release_all_targets`) and pipelines via `g_clear_object()` in `liquid_glass_effect_dispose()`.
- **Bounds, Clones & Partial Redraw:**
  - `clutter_actor_is_in_clone_paint()` skips Overview clones cleanly (`clutter_actor_continue_paint`).
  - `META_IS_WINDOW_ACTOR` computes `frame_rect` vs `buffer_rect` to exclude CSD shadow margins; `corner_r` is `15.0f` (`0.0f` when maximized/fullscreen).
  - `clutter_paint_context_get_redraw_clip()` + `mtk_region_get_extents()` blits only the dirty intersection and reuses `self->up1.tex` when `bw <= 0 || bh <= 0`.
- **Identified Gaps & Risks:**
  1. **No `CoglContext` change / GPU context-loss check:** cached pipelines/targets are not invalidated if `ctx` changes.
  2. **Per-window offscreen allocation:** no shared render-target pool or per-frame GPU budget yet (Phase 13).
  3. **Hardcoded `corner_r = 15.0f`:** not derived from window/theme corner radius.
  4. **Mutter 51 lock-in in `meson.build`:** hardcodes `mutter-clutter-51`, `mutter-cogl-51`, `libmutter-51`, `Clutter-51`, `Cogl-51`, whereas `metadata.json` lists `shell-version` `45`–`51` (GNOME 45–50 fall back to `Shell.BlurEffect`).
  5. **Minor code hygiene:** `liquid-glass-effect.c:147` still contains one Portuguese comment (`// Touch Glow dinâmico neutro seguindo o cursor`).

---

## 2. GNOME Shell Integration (`extension.js`, 377 lines)

- **Lifecycle (`enable()` / `disable()`):**
  - Guards async `_loadNativeEffect()` with `if (!this._isEnabled) return;`.
  - Disconnects `_settingsChangedId`, `_windowCreatedId`, and per-actor `motionId`/`leaveId`/`destroyId` in `_cleanupActor()` / `disable()`.
  - Gates `motion-event` on `this._touchGlowEnabled` (`> 0.001`) and `leave-event` on `actorData.hasPointer`.
- **Window Eligibility (`_isEligibleWindow()`):**
  - Applies `LiquidGlassEffect` (or `Shell.BlurEffect` fallback) only to `NORMAL`, `DIALOG`, and `MODAL_DIALOG` window types, excluding `13` `TERMINAL_PATTERNS`.
- **Actual Shell Blur vs. CSS Styling (Code vs. Active Execution):**
  - `_attachShellEffects()` attaches `Shell.BlurEffect` (`Shell.BlurMode.BACKGROUND`, `brightness: 0.85`) to **8 actors**: `Main.panel`, `quickSettings.menu.box`, `dateMenu.menu.box`, `overview.dash._background`, `overview.dash._dashContainer`, `overview.searchEntry`, `overview._overview._controls._appDisplay`, and `Main.screenshotUI._panel`.
  - Other Shell overlays styled in `stylesheet.css` (`.unlock-dialog`, `.switcher-list`, `.workspace-switcher`, `.osd-window`, `.modal-dialog`, `.run-dialog`, `#LookingGlassDialog`) do **not** currently get `Shell.BlurEffect` attached dynamically.
  - Because `metadata.json` includes `"unlock-dialog"` in `session-modes`, lock/unlock transitions re-run `disable()`/`enable()` and trigger `_syncGtkTheme(false)`/`_syncGtkTheme(true)` unnecessarily.

---

## 3. Settings & Preferences Parity (`gschema.xml` ↔ `prefs.js` ↔ `extension.js`)

All **8 GSettings keys** match identically across `org.gnome.shell.extensions.liquid-glass.gschema.xml`, `prefs.js`, and `extension.js`:
- `refraction` (`0.0`–`45.0`, default `24.0`)
- `blur-radius` (`0.0`–`24.0`, default `10.0`)
- `chromatic-aberration` (`0.0`–`0.60`, default `0.24`)
- `specular-intensity` (`0.0`–`0.60`, default `0.34`)
- `saturation` (`0.80`–`1.60`, default `1.18`)
- `touch-glow` (`0.0`–`0.30`, default `0.09`)
- `manage-gtk-theme` (`bool`, default `true`)
- `use-experimental-refraction` (`bool`, default `true`)

`prefs.js` implements bidirectional slider sync with a re-entrancy guard (`updating`), `Gio.SettingsBindFlags.DEFAULT` switches, and `Reset` across all 6 optical keys.

---

## 4. Build & Installation (`build.sh`, `install.sh`, `uninstall.sh`)

- `build.sh` replaces `libliquidglass.so` and `LiquidGlass-1.0.typelib` atomically (`cp` to `.tmp` + `mv -f`) to prevent `SIGBUS` on mapped memory in `gnome-shell`.
- `install.sh` backs up non-LiquidGlass `gtk.css` and `~/.themes/LiquidGlass` to `.bak`, compiles schemas and 20 `.po` locales, configures Flatpak overrides, and restores backups cleanly on `--uninstall` (`uninstall.sh`).
- **Gap:** `install.sh` checks `g-ir-scanner` and `meson`, but does not pre-check `libmutter-51` `pkg-config` availability before invoking `build.sh`.

See [ROADMAP.md](ROADMAP.md) (Phases `04`–`05`), [SHELL_RESOURCES_INVENTORY.md](SHELL_RESOURCES_INVENTORY.md), and [WORK_PROGRESS.md](WORK_PROGRESS.md).
