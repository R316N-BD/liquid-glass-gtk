# Work Log

Chronological history moved out of `WORK_PROGRESS.md` to keep it lean. Newest entries first.

---

## 2026-12-16 17:12:00 -03 — Shexli 0.2.1 & GNOME Review Guidelines fixes
- Refactored `modules/gtkThemeSync.js` to use asynchronous `Gio.File` APIs (`query_info_async`, `make_directory_async`, `load_contents_async`, `copy_async`, `move_async`, `delete_async`), added generation + `Gio.Cancellable` concurrency control (`cancelPendingGtkThemeSync()`), and made backup restoration idempotent.
- Migrated `modules/gdmSync.js` from synchronous `GLib.mkdir_with_parents` / `GLib.file_set_contents` to `ensureDirAsync()` and `replace_contents_async` with `Gio.Cancellable` cleanup in `disable()`.
- Updated `extension.js` with `_enableGeneration` guard around `_loadNativeEffect()` and added the `unlock-dialog` JSDoc comment above `disable()` (`EGO-M-008`).
- Moved translation sources out of the extension directory to `po/` at the repository root and updated `install.sh` to compile `po/*.po` into `locale/*/LC_MESSAGES/liquid-glass.mo` (`EGO-P-006`).
- Updated `metadata.json` (removed deprecated `version`, added `url`, kept `"51"` in `shell-version`) and translated `docs/VIDRO-LIQUIDO.md` to English.
- Re-ran `shexli 0.2.1`: `0` warnings, `1` error (`EGO-M-004` known false positive for GNOME 51).

---

## 2026-12-12 20:53:43 -03 — GNOME Shell 51 CSS transparency fixes & AppFolderDialog [T]
- Confirmed `AppFolderDialog` (`Sistema` opened folder) rendering native `LiquidGlassEffect` cleanly (`[T]`).
- Updated `stylesheet.css`: `.calendar-day`/`.calendar-day-heading`/`.calendar-month-label`, GNOME 51 `.overview-tile` & `.app-folder`, and `.quick-toggle-menu` (`rgba(255, 255, 255, 0.08)`). `pt_check=clean`.

---

## 2026-12-12 20:36:06 -03 — Phase 16.7 live video audit, panel/folder fixes & [T] promotions
- Analyzed live recording (`Gravação_de_tela_de_2026-12-12_20-20-30.mp4`) and `DateMenu` / `#panel` screenshots.
- Promoted `[T]` for `DateMenu` (B1–B3 resolved), `Dash`, and `App Grid / Search` in `COVERAGE_MATRIX.md`, `ROADMAP.md`, and `KNOWN_ISSUES.md`.
- Added `flatGlass` option (`effectFactory.js`, `surfaceRegistry.js`, `shellSurfaces.js`) for `Main.panel` to eliminate the top-edge white bevel/refraction band.
- Added `overviewGroup` watcher (`_inspectOverviewGroupChild`) in `shellSurfaces.js` for `AppFolderDialog`.
- `js_syntax=ok`, `pt_check=clean`.

---

## 2026-12-12 20:16:13 -03 — Overview wallpaper backdrop for Dash/Search/Folders Liquid Glass
- `modules/shellSurfaces.js`: added `Meta.BackgroundGroup` + per-monitor `Background.BackgroundManager` at index 0 of `Main.layoutManager.overviewGroup` (cleaned on `disable()` and rebuilt on `monitors-changed`).
- `stylesheet.css`: made `#overviewGroup` transparent and refined `#dash .dash-background` alpha (`0.08`).
- `js_syntax=ok`, `pt_check=clean`.

---

## 2026-12-12 20:11:44 -03 — Phase 16.7 live-test fixes (GTK popups, panel invalidation, Overview close/submenu)
- `modules/windowTracker.js`: enabled `POPUP_MENU` / `DROPDOWN_MENU` with `SurfaceProfile.POPOVER` (`12px`); `gtk-4.0/gtk.css` `popover_bg_color` set to `0.56`.
- `modules/shellSurfaces.js`: added `_watchBackgroundChanges()` to invalidate `#panel` / `#dash` on overview, workspace, focus, and window state transitions.
- `stylesheet.css`: added translucent glass styling for `.popup-sub-menu` and `.window-close`.
- Static checks: `js_syntax=ok`, `gtk4_parse_errors=0`, `css_geo_check=clean`, `pt_check=clean`.

---

## 2026-12-12 19:54:09 -03 — Shared CoglPipeline templates & COVERAGE_MATRIX sync
- Shared `s_ds_template`, `s_us_template` (`lg-blur.c`), and `s_final_template` (`liquid-glass-effect.c`) per `CoglContext` via `cogl_pipeline_copy()`.
- Rebuilt (`build_exit=0`, `0` warnings), `meson test` (`2/2` passed), `LiquidGlass-1.0.typelib` (`gir=ok`), `pt_check=clean`.
- Updated `docs/COVERAGE_MATRIX.md` (Section 4) and added Decision 12 to `docs/DECISIONS.md`.

---

## 2026-12-12 19:46:38 -03 — GNOME HIG audit & Phase 17 roadmap update
- Audited `/home/john/Documentos/GNOME-HIG/fonte/source` (55 `.rst` files, 3,415 lines).
- Added **Phase 17 (GNOME HIG Fidelity & Adwaita Pattern Alignment)** to `docs/ROADMAP.md` (`0b` in Recommended Execution Order, after Step `16.7` live validation).
- Docs-only change; no source code modified.

---

## 2026-12-12 19:31:07 -03 — Phase 16 review fixes (5 bugs resolved)
- `lg-capture.{h,c}`: capped `LG_CAPTURE_DEFER` to 1 retry with 2px tolerance (`defer_count`) and handled `OffscreenRedirect` + `redraw_clip == NULL` cache reuse.
- `liquid-glass-effect.c`: `set_blur_radius()` releases only `LgBlurContext` targets instead of invalidating background capture.
- `modules/shellSurfaces.js`: removed `Main.screenShield?._dialog` and added `_connectTemporary()` with `destroy` cleanup.
- Rebuilt (`build_exit=0`, `0` warnings), `meson test` (`2/2` passed), `node --check` (`js_ok`), `pt_check=clean`.

---

## 2026-12-12 19:25:41 -03 — Phase 16 Steps 16.0–16.6 implemented
- Backup created at `.backups/pre-phase16/`.
- Native engine modularized into `lg-target.{h,c}`, `lg-blur.{h,c}`, `lg-capture.{h,c}`, `lg-shaders.h`, and `liquid-glass-effect.{h,c}` with `LiquidGlassProfile`, `view_fb` capture for `OffscreenRedirect.ALWAYS` actors, stage-view scale, non-stretching `u_bg_xform`, clip-aware caching + `LG_CAPTURE_DEFER`, premultiplied alpha output, and `release_resources()`.
- Extension modularized into `modules/{effectFactory,surfaceRegistry,windowTracker,shellSurfaces,pointerTracker,gtkThemeSync}.js` and `extension.js` refactored cleanly.
- CSS aligned in `stylesheet.css` and `gtk-4.0/gtk.css`.
- Build (`build_exit=0`, 0 warnings), `meson test` (`2/2` passed), GJS GIR check, `node --check`, `Gtk.CssProvider` (`0` errors), schema/JSON/geo/accent checks all passed. Live session Part D validation pending logout/login.

---

## 2026-12-11 17:32 -03 — Phase 16 audit & documentation
- Rendering bugs B1–B12 catalogued from user screenshots (`docs/evidence/2026-12-10/`) and code review.
- Created `docs/RENDERING_FIX_PLAN.md`, added Phase 16 to `ROADMAP.md`, Decisions 9–10, Known Issues table, `docs/README.md` index.
- Corrected earlier verbal audit: `has_bg_cache` is already restricted to windows; the popover bug comes from popovers having **no** clip-aware cache (feedback loop), not from stale cache reuse.
- No source code changed.

---

## Snapshot of WORK_PROGRESS.md as of 2026-12-10 10:17:32 -03


**Last updated:** 2026-12-10 10:17:32 -03
**Overall status:** Native `LiquidGlassEffect` Extended to GNOME Shell Surfaces (Built & Tested `2/2`, Logout/Login to Load); Phase 09 `[x][T]`
**Current task:** Added `liquid_glass_effect_set_corner_radius()` in `native-effect/liquid-glass-effect.{h,c}` and updated `extension.js` (`_attachShellEffects`, `_applySettingsToAllActors`, `_syncStagePointerTracking`) so Quick Settings (`20px`), DateMenu/Calendar (`20px`), Dash (`24px`), Search Entry (`18px`), Screenshot UI (`20px`), and `#panel` (`0px`) use the full native `LiquidGlassEffect` (refraction, Dual Kawase blur, CA, specular, diffusion, adaptive contrast, and Touch Glow pointer tracking) with live `prefs.js` updates. Built cleanly (`build_exit=0`, `meson test 2/2`). Ready for logout/login live verification.

### Completed
- **GTK3 & GTK4/Libadwaita Themes (`gtk-3.0/gtk.css`, `gtk-3.0/gtk-dark.css`, `gtk-4.0/gtk.css`):**
  - Pure transparent glass style preserving native GNOME/Adwaita geometry (no `border-radius`, `padding`, `min-width`, or `min-height` overrides).
  - High-contrast white text (`#ffffff`) across primary and secondary labels while preserving original icon colors.
  - Broad widget coverage (windows, dialogs, popovers, lists, views, controls, `columnview`, `progressbar`, `spinner`, `banner`, `calendar`, `spinbutton`, `levelbar`, etc.).
  - Opaque `#1e1e24` background preserved for terminal windows (`terminal-window`, `vte-terminal`).
- **Native Mutter 51 C + GLSL Effect (`native-effect/`):**
  - `LiquidGlassEffect` (`ClutterEffect` subclass) using `cogl_framebuffer_blit`, Dual Kawase Blur (1/2 and 1/4 offscreen targets), rounded-SDF edge refraction, prismatic chromatic aberration, 45-degree diagonal specular highlight, saturation control, and cursor-tracking Touch Glow.
  - Window-only bounds via `meta_window_get_frame_rect()` vs `meta_window_get_buffer_rect()` (excluding CSD shadow margins) and `0.0` corner radius when maximized/fullscreen.
  - Overview/clone recursion prevented via `clutter_actor_is_in_clone_paint()`.
  - Partial `redraw_clip` intersection blit (`clutter_paint_context_get_redraw_clip()` + `mtk_region_get_extents()`) so background animations/videos keep updating smoothly.
  - Atomic `.so` and `.typelib` replacement in `native-effect/build.sh` to prevent `SIGBUS`/`SIGSEGV` in `gnome-shell`.
- **GNOME Shell 51+ Extension (`gnome-shell-extension/liquid-glass@liquidglass.local/`):**
  - `extension.js`, `prefs.js`, `stylesheet.css`, `metadata.json` (`session-modes: ["user", "unlock-dialog"]`, `gettext-domain: "liquid-glass"`).
  - Shell surfaces styled and blurred (`#panel`, Quick Settings, Calendar/Notifications with exact GNOME 51.2 selectors extracted from `gnome-shell-theme.gresource`, Dash, App Grid, Window/Workspace Switchers, Screenshot UI, Lock Screen).
  - Live GSettings preferences window in English + 20 compiled `gettext` translations (`po/*.po` -> `locale/*/LC_MESSAGES/liquid-glass.mo`).
  - Automatic GTK CSS sync on `enable()`/`disable()` and terminal window exclusion.
- **Installer & Uninstaller (`install.sh`, `uninstall.sh`):**
  - Unified install (native build, GSettings schemas, `.mo` translations, extension link, GTK CSS copy with `.bak` backup, Flatpak overrides, `gnome-extensions enable`).
  - Clean uninstall restoring backups and Flatpak overrides.

### Modified / Key Files
- `gtk-3.0/gtk.css`, `gtk-3.0/gtk-dark.css`, `gtk-4.0/gtk.css`
- `index.theme`, `install.sh`, `uninstall.sh`, `README.md`
- `native-effect/{liquid-glass-effect.h,liquid-glass-effect.c,lg-contrast.h,lg-contrast.c,lg-shaders.h,test-contrast.c,test-gpu-shader.c,meson.build,build.sh}`
- `gnome-shell-extension/liquid-glass@liquidglass.local/{extension.js,prefs.js,stylesheet.css,metadata.json,README.md}`
- `gnome-shell-extension/liquid-glass@liquidglass.local/schemas/org.gnome.shell.extensions.liquid-glass.gschema.xml`
- `gnome-shell-extension/liquid-glass@liquidglass.local/po/*.po` (20 languages)
- `tests/{phase08-gtk3-test.js,phase08-gtk4-test.js}`
- `docs/{WORK_PROGRESS.md,DECISIONS.md,KNOWN_ISSUES.md,ROADMAP.md,COVERAGE_MATRIX.md,API_INVENTORY.md,SHELL_RESOURCES_INVENTORY.md,GTK_COVERAGE_AUDIT.md,SHELL_NATIVE_AUDIT.md,PHASE13_BASELINE.md}`

### Verification & Results
- `bash -n install.sh uninstall.sh native-effect/build.sh`: passed (exit `0`).
- `python3 -m json.tool gnome-shell-extension/liquid-glass@liquidglass.local/metadata.json`: passed (exit `0`).
- `./native-effect/build.sh`: compiled `libliquidglass.so` and `LiquidGlass-1.0.typelib` cleanly (`build_exit=0`).
- `meson test -C native-effect/build --verbose`: `2/2` passed (`contrast-math` OK in `0.01s`, `gpu-shader` OK in `0.32s` on `Mesa Intel(R) HD Graphics 3000 (SNB GT2)`, `OpenGL 3.3 (Core Profile)` / `GLSL 3.30`), confirming shader compilation, `u_adaptive=0.0f` neutrality, and all 4 protection tiers (`Tier 0: 17.40`, `Tier 1: 5.11`, `Tier 2: 8.20`, `Tier 3: 11.06` >= `4.5:1`).
- `rg -n "[áéíóúãõçÁÉÍÓÚÃÕÇ]" native-effect/*.c native-effect/*.h`: `src_pt_check=1` (0 Portuguese accented characters).
- `glib-compile-schemas` and `msgfmt` (20 locales): compiled cleanly (exit `0`).
- `rg -n "border-radius|padding|min-width|min-height|transition:\s*all" gtk-3.0/gtk.css gtk-3.0/gtk-dark.css gtk-4.0/gtk.css`: `css_geo_check=1` (0 geometry overrides or `transition: all`).
- `rg -n "[áéíóúãõçÁÉÍÓÚÃÕÇ]" ...` across C, JS, CSS, and shell scripts: `src_pt_check=1` (0 Portuguese accented characters).
- Independent GJS GIRepository introspection: `Gtk 3.0` (1465 infos: 272 objects, 21 interfaces, 96 enums, 25 flags, 188 functions), `Gtk 4.0` (925 infos: 272 objects, 29 interfaces, 112 enums, 20 flags, 90 functions), `Adw 1` (237 infos: 91 objects, 1 interface, 25 enums, 1 flags, 16 functions) recorded in `docs/API_INVENTORY.md`.
- `glib-compile-schemas --strict` & `msgfmt --check` (20 locales): passed (`schema_compile=ok`, `po_compile=ok`).
- 9-key GSettings parity (`gschema.xml` ↔ `prefs.js` ↔ `extension.js`): `parity_ok=True`.
- Live GNOME Shell `51.2` (`PID 1548`): `liquid-glass@liquidglass.local` (v2) `Estado: ACTIVE`, clean `disable`/`enable` cycle (`0` errors in `journalctl`), live `prefs.js` + `pt_BR` UI verified, and `adaptive-contrast` (`0.50` / `1.00`) visually verified (`[T]`) on both dark and pure-white backgrounds (`blur-radius = 10.0`) with zero regressions on refraction/blur/CA/specular/Touch Glow.
- Live High Contrast toggle cycle (`gnome-shell[1548]`): `high-contrast=false (LiquidGlass)` → `high-contrast=true (Adwaita)` → `high-contrast=false (LiquidGlass)`, extension remained `ACTIVE` (v2).
- Live screenshot WCAG contrast measurement (`GdkPixbuf`): `white_1.00` (`bg=(57,60,66)`, `L=0.0454`, `CR=11.01:1` >= `4.5:1`), `white_0.50` (`CR=2.61:1`), `dark_0.50`/`dark_1.00` (`bg=(13,12,17)`, `L=0.0042`, `CR=19.36:1`).
- Colorful aquarium wallpaper (`GdkPixbuf`): yellow fish region `CR_white` = `2.03:1` (`0.00`) / `3.91:1` (`0.50`) / `7.99:1` (`1.00`, `CR_sec~=4.87:1`); deep blue region stayed `8.29:1` across all 3 settings.
- Phase 07 build & tests: `./native-effect/build.sh` (`build_exit=0`), `meson test -C native-effect/build --verbose` (`2/2`: `contrast-math` 0.01s, `gpu-shader` 0.15s including `Diffusion(0.22): base_r=40 -> diffused=(57,94,149)` on Intel HD 3000 OpenGL 3.3).
- `rg -n "border-radius|padding|min-width|min-height|transition:\s*all" gtk-3.0/gtk.css gtk-3.0/gtk-dark.css gtk-4.0/gtk.css`: `css_geo_check=1` (0 geometry overrides or `transition: all`); `css_pt_check=1`; `Gtk.CssProvider` (`Gtk 4.0`) `parsing-error`: `0`.
- Live recording (`Gravação_de_tela_de_2026-12-10_00-50-37.mp4`): verified Phase 07 Organic Diffusion across 4 overlapping glass windows, `Restaurar` reset, and zero regressions/ghosting.
- Live confirmation after logout/login (`01:22`): Touch Glow (`Meta.CursorTracker` `position-invalidated`) and window drag cache invalidation (`last_src_x`/`last_src_y`) confirmed working on GNOME Shell `51.2`.
- Phase 08 controlled visual validation & fixes (`09:07`):
  - Fixed `extension.js` (`global.window_manager.connect('map', ...)` + disconnect) so newly opened Wayland windows attach `LiquidGlassEffect` immediately without requiring an extension reload.
  - Fixed `gtk-3.0/gtk.css` (`button`, `frame > border`, `scale trough`, `check`/`radio` inset contours + `menubar`) and `gtk-4.0/gtk.css` (`notebook` transparent surfaces + `:indeterminate` `background-image: none` + `checkbutton > radio:indeterminate`).
  - Static validation after final CSS edit: `css_geo_check=1`, `css_pt_check=1`, `gtk3_parse_errors=0`, `gtk4_parse_errors=0`.
  - Live recordings (`08-29-02.mp4` High Contrast + `09-07-03.mp4` Liquid Glass active): verified GTK 3 & GTK 4 controls, `:disabled`, `:indeterminate`, `*:drop(active)`, `GtkDropDown`, `GtkPopoverMenuBar`, `GtkNotebook`, `.dim-label`, and focus navigation.
- Phase 09 implementation & static checks (`09:21`):
  - `gtk-3.0/gtk.css`, `gtk-4.0/gtk.css`, and `stylesheet.css`: implemented 4-level elevation & lighting hierarchy (Level 0 `:backdrop` dimming, Level 1 `.card`/`list.boxed-list`/`.message`, Level 2 `popover`/`menu`/`.popup-menu-content`/`#dash`/`.notification-banner`/`.osd-window`/switchers, Level 3 `dialog`/`alertdialog`/`sheet`/`.modal-dialog`/`.unlock-dialog`/`.end-session-dialog` + `window.modal`/`dimming`).
  - Static validation after final edit: `css_geo_check=1`, `pt_check=1`, `gtk3_parse_errors=0`, `gtk4_parse_errors=0`.
- Shell native `LiquidGlassEffect` integration (`10:17`):
  - Added `liquid_glass_effect_set_corner_radius()` (`native-effect/liquid-glass-effect.{h,c}`), compiled with `./native-effect/build.sh` (`build_exit=0`) and verified `meson test -C native-effect/build --verbose` (`2/2` passed: `contrast-math` 0.02s, `gpu-shader` 0.87s on Intel HD 3000 OpenGL 3.3).
  - Updated `extension.js`: Quick Settings, DateMenu, Dash, Search Entry, Screenshot UI, and `#panel` now use `LiquidGlassEffect` (with `Shell.BlurEffect` fallback), live GSettings updates, and pointer Touch Glow tracking (`_shellActorData`).
  - `src_pt_check=1`.
- **Not verified in this environment:** Live visual check after logout/login of `LiquidGlassEffect` + Touch Glow on GNOME Shell surfaces (`Quick Settings`, `Dash`, `DateMenu`, `#panel`), GTK `:backdrop`/modal `dimming` (`Level 3`), multi-notification collapsed pile, and objective `GdkPixbuf` WCAG `[V]` check for Phase 08.

### Pending / Next Action
1. **Logout/Login & Live Check:** Log out and back in so GNOME Shell loads the updated `LiquidGlass-1.0.typelib` and `extension.js`, then verify Quick Settings, Dash, Calendar/Notifications, `#panel`, and Touch Glow pointer tracking + live `prefs.js` sliders.
2. **Phase 10 or Phase 12:** Proceed to **Phase 10 (Adaptive Layout & Content Composition)** or **Phase 12 (Color Science & Alpha Compositing Pipeline)**.

### Exact Resume Point
- Native `LiquidGlassEffect` with configurable `corner-radius` is compiled (`2/2` tests passed) and wired to GNOME Shell panels + pointer Touch Glow in `extension.js`. Next step: logout/login and verify live visual parity across Shell surfaces.
