# Work Progress

**Last updated:** 2026-12-16 17:12:00 -03
**Overall status:** Multi-GPU / HDR / 4K / High-Refresh-Rate support (`lg-gpu.{h,c}`, `lg-target.{h,c}`, `lg-capture.{h,c}`, `lg-blur.{h,c}`, `liquid-glass-effect.c`, `tools/lg-profiler.py`) built & tested (`build_exit=0`, `meson test` `3/3` passed, `py_compile=ok`); ready for `./install.sh` + logout/login and Git commit.
**Current task:** Deploy and live-verify Phase 19 + GDM panels + modularized extension.
**Current step:** Batches 4–7 implemented & statically verified; awaiting user `./install.sh` + `sudo ./gdm-glass/install-gdm.sh` + logout/login.

## Completed in this session
- **Shexli & EGO Review Guidelines Fixes (2026-12-16):**
  - Migrated `modules/gtkThemeSync.js` and `modules/gdmSync.js` to async `Gio.File` I/O with `Gio.Cancellable` and generation guards; added `_enableGeneration` and `unlock-dialog` JSDoc above `disable()` in `extension.js`.
  - Moved `po/` to the repository root, updated `install.sh` `.mo` compilation, cleaned `metadata.json` (`url` added, deprecated `version` removed), and translated `docs/VIDRO-LIQUIDO.md` to English (`shexli 0.2.1`: `0` warnings, `1` known `EGO-M-004` false positive for GNOME 51).
- **Backup (`16.0`):** Created `.backups/pre-phase16/` (`native-effect/`, `gnome-shell-extension/`, `gtk-3.0/gtk.css`, `gtk-4.0/gtk.css`).
- **Native Modularization & Fixes (`16.1`–`16.3`):**
  - Split `native-effect/liquid-glass-effect.c` into `lg-target.{h,c}`, `lg-blur.{h,c}`, `lg-capture.{h,c}`, `lg-shaders.h`, and `liquid-glass-effect.{h,c}` with `LiquidGlassProfile` (`WINDOW`, `POPOVER`, `PANEL`, `MODAL`, `OSD`), `set_profile`, `invalidate`, and `release_resources`.
  - Fixed `lg-capture.c` to capture from `clutter_stage_view_get_framebuffer(view)` (`view_fb`) for `BoxPointer` / `WorkspaceSwitcherPopup` (`OffscreenRedirect.ALWAYS`), apply `clutter_stage_view_get_layout()` scale, map non-stretching `u_bg_xform`, and use clip-aware caching + `LG_CAPTURE_DEFER` across all surface profiles.
  - Fixed premultiplied alpha output in `lg-shaders.h` and added edge-alpha assertions in `test-gpu-shader.c`.
- **Extension Modularization & Coverage (`16.4`–`16.5`):**
  - Created `gnome-shell-extension/liquid-glass@liquidglass.local/modules/{effectFactory,surfaceRegistry,windowTracker,shellSurfaces,pointerTracker,gtkThemeSync}.js`.
  - Refactored `extension.js` as a clean orchestrator (~120 lines), removing dead `_rebuildWindowEffects()`.
  - Added dynamic discovery for `modalDialogGroup` (End Session, Polkit, Run Dialog, Access/Audio dialogs), `uiGroup` (OSD, `Alt+Tab` switcher, Workspace Switcher, `BoxPointer` popups, App Folder), `bannerBin`, `panel.statusArea`, and `screenShield._dialog`, with `StThemeNode` corner radius resolution, `release_resources()` on hide, `invalidate()` on show, and lock/unlock `syncGtkTheme()` skip.
- **CSS Alignment (`16.6`):**
  - Updated `stylesheet.css` (`.popup-menu-boxpointer` `-arrow-border-width: 0px`, `.datemenu-popover` transparent, `.modal-dialog`/`.end-session-dialog` `0.36` alpha).
  - Updated `gtk-4.0/gtk.css` (split `window.modal` from `dimming`, `popover_bg_color` `0.74`).

- **Review Fixes Applied (19:31):**
  - `lg-capture.{h,c}`: added `defer_count` cap (`< 1`) with `2px` clip tolerance to prevent infinite `LG_CAPTURE_DEFER` loops under window occlusion, and reused valid cache on `OffscreenRedirect` when `redraw_clip == NULL`.
  - `liquid-glass-effect.c`: `set_blur_radius()` now releases only blur targets (`lg_blur_context_release_targets`) instead of invalidating `bg` capture.
  - `modules/shellSurfaces.js`: removed `Main.screenShield?._dialog` to prevent double blur/rounded screen corners on Lock Screen, and added `_connectTemporary()` with `destroy` cleanup for transient `ModalDialog`/`SwitcherPopup` listeners.

- **GNOME HIG Audit & Roadmap Update (19:46):**
  - Audited all 55 `.rst` files (`3,415` lines) in `/home/john/Documentos/GNOME-HIG/fonte/source` and added **Phase 17 (GNOME HIG Fidelity & Adwaita Pattern Alignment)** to [ROADMAP.md](ROADMAP.md).
  - Documented confirmed alignments (no geometry overrides, Lock Screen native blur preserved, anti-flicker fixes) and pending enhancements (`button.destructive-action`, `.osd` overlaid controls, `AdwOverlaySplitView` vs `AdwNavigationSplitView`, clean `headerbar` buttons, typography/`boxed-list`/`AdwViewSwitcherBar`, 5-point HIG accessibility checklist, and `prefs.js` Writing Style polish).

- **Shared `CoglPipeline` Templates & Coverage Sync (19:54):**
  - Updated `native-effect/lg-blur.c` and `native-effect/liquid-glass-effect.c` to share 3 template pipelines (`s_ds_template`, `s_us_template`, `s_final_template`) per `CoglContext` via `cogl_pipeline_copy()`, eliminating shader/program proliferation on Intel HD 3000 (`PHASE13_BASELINE.md` §5).
  - Updated [COVERAGE_MATRIX.md](COVERAGE_MATRIX.md) (Section 4 reflects native `LiquidGlassEffect` on Shell surfaces without premature `[T]`/`[V]`) and added Decision 12 to [DECISIONS.md](DECISIONS.md).

- **Live Session Fixes from 16.7 Screenshots (20:11):**
  - `modules/windowTracker.js`: enabled `Meta.WindowType.POPUP_MENU` and `Meta.WindowType.DROPDOWN_MENU` with `SurfaceProfile.POPOVER` (`12px` radius) and adjusted `popover_bg_color` to `0.56` in `gtk-4.0/gtk.css` (fixes unblurred Calendar/Builder header menus — B7).
  - `modules/shellSurfaces.js`: added `_watchBackgroundChanges()` to invalidate `Main.panel` (and `dash._background`) on `Main.overview` (`showing`/`shown`/`hiding`/`hidden`), `active-workspace-changed`, `notify::focus-window`, and window `map`/`destroy`/`minimize`/`unminimize`/`size-change` (fixes stale black top bar regions until mouse hover).
  - `stylesheet.css`: styled `.popup-sub-menu` and Overview `.window-close` button with translucent glass surfaces.

- **Overview Wallpaper Backdrop for Dash/Search/Folders Glass (20:16):**
  - `modules/shellSurfaces.js`: added `_setupOverviewBackdrop()` / `_teardownOverviewBackdrop()` placing a `Meta.BackgroundGroup` + `Background.BackgroundManager` per monitor (with subtle `Shell.BlurEffect` `radius: 22, brightness: 0.62`) at index `0` of `Main.layoutManager.overviewGroup`, rebuilt on `monitors-changed` and destroyed cleanly on `disable()`.
  - `stylesheet.css`: set `#overviewGroup { background-color: transparent; }` and `#dash .dash-background` `rgba(255, 255, 255, 0.08)` so Dash, Search, App Folders, and Panel render Liquid Glass over the live wallpaper instead of solid `#222226`.

- **Live Video & Screenshot Analysis + Fixes (20:36):**
  - **Visually Verified `[T]` in live session (`Gravação_de_tela_de_2026-12-12_20-20-30.mp4` + `DateMenu` screenshot):** DateMenu B1–B3 resolved (clean blur, no white smears/frozen grey/black corners), Overview/Dash/Search over wallpaper (`Meta.BackgroundGroup`), `EasyEffects` + `Extension Manager` + `prefs.js` live sliders (`0` crashes, `0` `Over 50` shader warnings).
  - **Fixed 2 bugs observed in video/screenshot:**
    1. `modules/effectFactory.js`, `modules/surfaceRegistry.js`, `modules/shellSurfaces.js`: added `flatGlass` flag for `Main.panel` (disables edge refraction/CA/specular on the 32px top bar to remove the top-edge white bevel band while keeping full blur/saturation/glow).
    2. `modules/shellSurfaces.js`: added `_inspectOverviewGroupChild()` watching `Main.layoutManager.overviewGroup` so `AppFolderDialog` (`_viewBox` `.app-folder-dialog`) receives `LiquidGlassEffect` (`MODAL`, `28px`).
  - **Docs updated:** promoted `[T]` for `DateMenu`, `Dash`, and `App Grid / Search` in [COVERAGE_MATRIX.md](COVERAGE_MATRIX.md), [ROADMAP.md](ROADMAP.md), and [KNOWN_ISSUES.md](KNOWN_ISSUES.md).

- **GNOME Shell 51 CSS Transparency Fixes & `AppFolderDialog` `[T]` (20:53):**
  - Visually confirmed `AppFolderDialog` (`Sistema` opened folder) rendering clean native `LiquidGlassEffect` (`[T]`).
  - Updated `stylesheet.css`: removed upstream `#36363a` grey fills on `.calendar-day`/`.calendar-day-heading` & `.calendar-month-label`, added GNOME 51 `.overview-tile` & `.app-folder` translucent rules for Dash/App Grid/closed folders, and lowered `.quick-toggle-menu` to `rgba(255, 255, 255, 0.08)` for Bluetooth/Wi-Fi submenus.

- **Full GNOME 51 Stack Audit & Documentation Sync (21:23):**
  - Audited all 5 repositories in `/home/john/gnome/` (`mutter 51.1`, `gnome-shell 51.1`, `gtk 4.25.2` vs. installed `4.24.2`, `libadwaita 1.11.alpha` vs. installed `1.10.0`, `gdm 51.0`).
  - Identified concrete gaps and boundaries: Libadwaita 1.5–1.10 missing `@define-color` tokens & selectors (`floating-sheet`, `bottom-sheet`, `dialog-host`, `toggle-group`, `dialog.shortcuts`), multi-monitor `WorkspaceSwitcherPopup` bug in `shellSurfaces.js`, residual Shell 51 surfaces (`#LookingGlassDialog`, `OsdMonitorLabeler`, `PadOsd`, `#keyboard`, `.workspace-thumbnails`, `.candidate-popup-content`), GTK 4.25+ `backdrop-filter` (`ext-background-effect-v1`), and GDM greeter exclusion.
  - Updated [ROADMAP.md](ROADMAP.md) (sections `00.4`, `03`, `04`, `05`), [DECISIONS.md](DECISIONS.md) (Decision 11 & Decision 13), [KNOWN_ISSUES.md](KNOWN_ISSUES.md) (Limitations 7–9), and [README.md](README.md) (`phases 00–17`, `decisions 1–13`).
  - Created [SAFE_IMPLEMENTATION_PLAN.md](SAFE_IMPLEMENTATION_PLAN.md) defining 7 safety guardrails, 3 isolated rollout batches (Batch 1: GTK 4 / Libadwaita 1.5–1.10 & GTK 3 CSS; Batch 2: Shell 51 surfaces & `meta_compositor_set_background_blur_params()` sync/restore; Batch 3 conditional: `lg-capture.c` `ceil(radius * 2)` padding), automated gates, and rollback criteria.

- **Batch 1 & Batch 2 Implemented & Statically Verified (21:30):**
  - Backed up targets to `.backups/pre-batch1/` and `.backups/pre-batch2/`.
  - **Batch 1:** added missing Libadwaita `@define-color` tokens (`@secondary_sidebar_*`, `@thumbnail_*`, `@destructive_*`, `@success/@warning/@error_*`, `*_shade_color`) and `1.5–1.10` selectors (`floating-sheet`, `dialog-host > dialog.*`, `bottom-sheet`, `toggle-group`, `dialog.shortcuts`, `.osd`, `button.destructive-action`) in `gtk-4.0/gtk.css`, plus `.osd` and `button.destructive-action` in `gtk-3.0/gtk.css` (zero `backdrop-filter`, zero geometry overrides).
  - **Batch 2:** updated `modules/shellSurfaces.js` (multi-monitor `WorkspaceSwitcherPopup`, `#LookingGlassDialog`, `.osd-monitor-label`, `.pad-osd-window`), `extension.js` (`_syncCompositorBlurParams()` / `_restoreCompositorBlurParams()` via `global.compositor` with feature detection), and `stylesheet.css` (CSS-only `#keyboard`, `.workspace-thumbnails`, `.candidate-popup-content`, `.destructive-action`, plus `.osd-monitor-label`/`.pad-osd-window`).
  - **Automated gates:** `gtk4_parse_errors=0`, `gtk3_parse_errors=0`, `css_geo_check=clean`, `js_syntax=ok`, `schema_compile=ok`, `metadata_json=ok`.

- **Live Session Verification (`16.7` + Batch 1/2) Confirmed (21:40):**
  - User ran `./install.sh` and restarted GNOME Shell (`51.2` / `mutter 51.2` Wayland).
  - `journalctl --user -b`: `0` JS/GJS errors, `0` CSS/`St` errors, `0` Cogl/`Over 50 separate fragment shaders` warnings.
  - Visually verified `[T]` via 6 live screenshots and user confirmation: Quick Settings + Bluetooth `.quick-toggle-menu`, Notification Banner, Dash, `AppFolderDialog` (`Sistema`), Overview / App Grid / Workspace Thumbnails, and Top Bar (`#panel` `flatGlass`). Batch 3 (`lg-capture.c`) deferred (not needed).

- **GNOME Shell Optical Glass Parity Tuning (21:45):**
  - Backed up targets to `.backups/pre-shell-glass-parity/`.
  - `modules/shellSurfaces.js`: reduced Overview `Meta.BackgroundGroup` `Shell.BlurEffect` from `radius: 22, brightness: 0.62` to `radius: 4, brightness: 0.88` so `Dash` and `AppFolderDialog` refract a crisp, bright backdrop matching Nautilus instead of pre-blurred/dimmed pixels.
  - `stylesheet.css`: removed opaque CSS veil and solid border overrides (`background-color: transparent; border-color: transparent; box-shadow: none;`) on native `LiquidGlassEffect` surfaces (`.popup-menu-content`, `.datemenu-popover`, `#dash .dash-background`, `.app-folder-dialog`, `.notification-banner`, `.osd-window`, `.switcher-list`, `.workspace-switcher`, `.screenshot-ui-panel`), and lightened `.quick-toggle` / `.quick-toggle-menu` so edge refraction, CA, and 45° specular highlights match Nautilus.
  - **Automated gates:** `js_syntax=ok`, `shell_css_geo_check=clean`. **Not verified in this environment:** visual result after `./install.sh` + logout/login.

- **Window Optical Boost & CSS Density Unification (21:54):**
  - Backed up targets to `.backups/pre-window-glass-boost/`.
  - `native-effect/lg-shaders.h` & `native-effect/liquid-glass-effect.c`: scaled `edge_band` (`clamp(min(size.x, size.y) * 0.075, 28.0, 56.0)`) and applied `WINDOW` profile multipliers (`1.45x` refraction, `1.35x` CA, `1.30x` specular) so large windows like Nautilus match the DateMenu's optical glass presence.
  - `gtk-4.0/gtk.css` & `stylesheet.css`: unified translucent density (`popover_bg_color` `0.34`, `floating-sheet`/`bottom-sheet`/`dialog-host` `0.34`, `.modal-dialog`/`.end-session-dialog` `0.24`, `.run-dialog`/`#LookingGlassDialog` `0.36`) and styled secondary `alertdialog` / `dialog-host > dialog` buttons (`Cancelar`) for clear glass framing alongside `button.destructive-action`.
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test -C native-effect/build --verbose` (`2/2` passed), `gtk4_parse_errors=0`, `css_geo_check=clean`. **Not verified in this environment:** live visual appearance after `./install.sh` + logout/login.

- **GTK 4 Popover Double-Border Fix & `AdwDialog` Specular Glass (21:57):**
  - `gtk-4.0/gtk.css`: set `popover > contents` and `popover > arrow` to `background-color: transparent; border-color: transparent; box-shadow: none;` so GTK 4 `POPUP_MENU`/`DROPDOWN_MENU` popovers render only the native `LiquidGlassEffect` frame without a duplicate inner CSS rectangle below the arrow slot.
  - `gtk-4.0/gtk.css`: upgraded `floating-sheet`, `dialog-host > dialog.{background,view}`, and `bottom-sheet` with a 135° diagonal specular gradient and rim-light `box-shadow` so internal `AdwDialog` sheets (like Nautilus Properties) display crisp glass reflections over the parent window blur.
  - **Automated gates:** `gtk4_parse_errors=0`, `css_geo_check=clean`. **Not verified in this environment:** live visual check after `./install.sh` + logout/login.

- **3-Level Dual Kawase Blur for Fullscreen / Maximized Windows (22:01):**
  - Backed up targets to `.backups/pre-blur-level3/`.
  - `native-effect/lg-blur.{h,c}`: added 3rd Dual Kawase pyramid level (`1/8` `down3` + `1/4` `up2`) when `blur_radius >= 6.0f && w4 >= 8 && h4 >= 8`, reusing the shared `s_ds_template` / `s_us_template` pipelines (`0` new shaders) and releasing `down3`/`up2` on hide/low-radius fallback.
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test -C native-effect/build --verbose` (`2/2` passed). **Not verified in this environment:** live visual check on maximized/fullscreen Builder & Nautilus after `./install.sh` + logout/login.

- **Smoked Translucent Glass for Text Editors, Code Views & Terminals (22:05):**
  - Backed up targets to `.backups/pre-smoked-text-terminal/`.
  - `modules/windowTracker.js`: removed terminal exclusion (`_isTerminalWindow`) so terminal windows receive `LiquidGlassEffect` (`WINDOW`) with pure glass headerbars and live compositor blur behind smoked panes.
  - `gtk-4.0/gtk.css` & `gtk-3.0/gtk.css`: replaced solid `#1e1e24` terminal background and fully transparent `textview` with smoked glass `rgba(16, 20, 28, 0.72)` on `textview`, `textview > text` / `textview text`, `sourceview`, `vte-terminal`, and `terminal-screen` (keeping `alpha < 1.0` against `MetaCullable` culling and `headerbar` transparent).
  - Updated Decision 7 in [DECISIONS.md](DECISIONS.md).
  - **Automated gates:** `gtk4_parse_errors=0`, `gtk3_parse_errors=0`, `css_geo_check=clean`, `js_syntax=ok`. **Not verified in this environment:** live visual appearance in Console/Ptyxis/Text Editor/Builder after `./install.sh` + logout/login.

- **Dash & Search Hover Layout-Shift Fix (22:08):**
  - `stylesheet.css`: replaced `border: 1px solid ...` on `:hover`/`:focus`/`:selected`/`:checked` states (`.list-search-result:hover/:focus`, `.app-folder:hover`, `.overview-tile:hover/:focus/:selected`, `#dash .dash-item-container .show-apps:hover/:checked .overview-icon`, `.app-well-app:hover/:focus/:selected .overview-icon`) with `box-shadow: inset 0 0 0 1px ...` so hovering Dash icons/App Grid tiles no longer adds `2px` to the box model or deforms the Dash pill.
  - **Automated gate:** verified via `rg -n "border:" stylesheet.css` that no dynamic hover/focus/selected rule modifies `border-width`. **Not verified in this environment:** live hover behavior after `./install.sh` + logout/login.

- **Override-Redirect / Context Menu Blur Fix (22:13):**
  - `modules/windowTracker.js`: added `Meta.WindowType.MENU` and `Meta.WindowType.COMBO` to `_isEligibleWindow()` and `POPOVER` (`12px` radius) attachment, and connected `child-added` on `global.window_group` and `global.top_window_group` so override-redirect / `xdg_popup` context menus (e.g., `Copy` popup) that bypass `window_manager::map` receive `LiquidGlassEffect`.
  - `gtk-3.0/gtk.css`: lowered `popover, menu, .menu` from `rgba(18, 22, 30, 0.82)` to `rgba(18, 22, 30, 0.28)` so the compositor blur renders clearly behind GTK 3 menus.
  - **Automated gates:** `js_syntax=ok`, `gtk3_parse_errors=0`. **Not verified in this environment:** live context menu appearance after `./install.sh` + logout/login.

- **Dash `.dash-label` & On-Demand App Grid Tile Hover Glass (22:22):**
  - `modules/shellSurfaces.js`: registered `.dash-label` in `uiGroup` with `SurfaceProfile.OSD` (`999px` pill radius, `release_resources()` on hide), and watched `Main.overview._overview.controls._appDisplay._grid` tiles via `notify::hover` to attach `LiquidGlassEffect` (`POPOVER`, `24px`) on-demand to the single hovered `.overview-tile` / `.app-well-app` and unregister immediately on leave / Overview hide / `disable()`.
  - `stylesheet.css`: made `.dash-label` transparent (removing solid black tooltip backdrop) and lightened `.overview-tile:hover` / `.app-folder:hover` to `rgba(255, 255, 255, 0.05)` with `box-shadow: inset 0 0 0 1px rgba(255, 255, 255, 0.20)` so optical glass shows cleanly under the cursor.
  - **Automated gates:** `js_syntax=ok`, zero dynamic `border:` rules in `stylesheet.css`. **Not verified in this environment:** live Dash label and App Grid tile hover appearance after `./install.sh` + logout/login.

- **App Grid Navigation Arrows Glass & `AdwDialog` Smoked Backdrop (22:25):**
  - `modules/shellSurfaces.js` & `stylesheet.css`: registered `appDisplay._nextPageArrow` and `appDisplay._prevPageArrow` (`.page-navigation-arrow`) with `LiquidGlassEffect` (`OSD`, `999px` pill/circle) and transparent CSS backdrop so `<` / `>` arrows render real glass.
  - `gtk-4.0/gtk.css`: deepened `dimming` (`rgba(8, 12, 20, 0.62)`) and set `floating-sheet` / `dialog-host > dialog.{background,view}` / `bottom-sheet` to smoked glass `rgba(16, 20, 28, 0.78)` with the 135° specular gradient + rim light (preventing sharp parent-window icons from cluttering `Propriedades`/`Preferências` text on GTK `4.24.2`, which lacks CSS `backdrop-filter`).
  - **Automated gates:** `js_syntax=ok`, `gtk4_parse_errors=0`, `css_geo_check=clean`. **Not verified in this environment:** live appearance after `./install.sh` + logout/login.

- **Top Bar (`#panel`) Calibrated Optical Glass (22:29):**
  - `modules/effectFactory.js`: replaced `flatGlass` zero-out with calibrated thin-bar scales (`0.45x` refraction, `0.55x` CA, `0.22x` specular) so `#panel` shows subtle Liquid Glass without reviving the top-edge white bevel band.
  - `stylesheet.css`: lightened `#panel` to `rgba(16, 20, 28, 0.10)` with crisp bottom rim light (`border-bottom: 1px solid rgba(255, 255, 255, 0.24)` + `box-shadow: inset 0 -1px 0 rgba(255, 255, 255, 0.16)`) and added glassy `:hover`/`:active`/`:checked` states on `#panel .panel-button` (via `box-shadow`, zero layout shift).
  - **Automated gate:** `js_syntax=ok`. **Not verified in this environment:** live `#panel` appearance after `./install.sh` + logout/login.

- **`AdwAlertDialog` / `floating-sheet` Glass Translucency Balance (22:32):**
  - `gtk-4.0/gtk.css`: balanced `dimming` (`rgba(8, 12, 20, 0.56)`) and `floating-sheet` / `dialog-host > dialog.{background,view}` / `bottom-sheet` (`rgba(22, 28, 42, 0.44)` with stronger `135deg` specular gradient and `0.42`/`0.22` rim-light `box-shadow`) so internal Libadwaita dialogs retain clear glass sheen instead of looking flat/opaque, while acknowledging GTK `4.24.2` lacks CSS `backdrop-filter` for blurring parent-window widgets behind internal sheets.
  - **Automated gates:** `gtk4_parse_errors=0`, `css_geo_check=clean`. **Not verified in this environment:** live `AdwAlertDialog` appearance after `./install.sh` + reopening Nautilus.

- **Full Warning & Authorization Dialog Coverage (22:38):**
  - Visually verified `[T]` `AccessDialog` (*Permitir que Câmera use a câmera?*) from user screenshot in [COVERAGE_MATRIX.md](COVERAGE_MATRIX.md).
  - `stylesheet.css`: unified `.modal-dialog`, `.prompt-dialog`, `.end-session-dialog`, `.access-dialog`, `.audio-device-selection-dialog`, and `.close-dialog` with crystal glass (`rgba(18, 22, 32, 0.16)`, `border-color: transparent; box-shadow: none;`) so native `LiquidGlassEffect` specular/refraction show unobstructed (keeping `.unlock-dialog` separate for Lock Screen native blur), plus `.prompt-dialog-password-entry`, `.modal-dialog-linked-button` glass states, and `StLabel` contrast.
  - `modules/windowTracker.js`: added `_watchWindowCloseDialog()` on window actors to attach `LiquidGlassEffect` (`MODAL`, `18px`) to per-window `CloseDialog` (`close-dialog` "Force Quit / Wait") overlays, with cleanup on `destroy`/`disable()`.
  - **Automated gates:** `js_syntax=ok`, zero dynamic `border:` rules in `stylesheet.css`. **Not verified in this environment:** live appearance of Polkit/Keyring/CloseDialog after `./install.sh` + logout/login.

- **Top Bar `.clock-display` Double Pill Fix & Phase 17 HIG CSS (22:51):**
  - `stylesheet.css`: fixed double hover pill on Top Bar clock by keeping `.panel-button.clock-display` transparent and styling only `.panel-button:not(.clock-display)` and `.clock-display ... .clock`.
  - Backed up GTK CSS to `.backups/pre-phase17-css/`.
  - `gtk-4.0/gtk.css` & `gtk-3.0/gtk.css`: implemented Phase 17 HIG CSS rules (`headerbar` flat regular buttons vs `.linked`/semantic actions, `overlay-split-view > .sidebar-pane` `rgba(16, 20, 28, 0.72)` overlay density, typography `.large-title`/`.title-1..4`/`.heading`/`.caption-heading`/`.body` contrast, `list.boxed-list-separate > row`, `viewswitcherbar`, and `banner > revealer > widget`).
  - Marked 3 items `[x]` in [ROADMAP.md](ROADMAP.md) Phase 17.
  - **Automated gates:** `gtk4_parse_errors=0`, `gtk3_parse_errors=0`, `css_geo_check=clean`. **Not verified in this environment:** live appearance after `./install.sh` + logout/login.

- **Clean Rebuild in `install.sh` (22:57):**
  - `install.sh`: added `clean_build_caches()` at the start of `install_theme()` to wipe `native-effect/build/`, `schemas/gschemas.compiled`, `locale/`, and `lib/*.tmp` before compiling from scratch while preserving atomic `.tmp` -> `mv -f` replacement of the live `libliquidglass.so` and `LiquidGlass-1.0.typelib`.
  - **Automated gate:** `bash -n install.sh` (`bash_syntax=ok`). **Not verified in this environment:** full `./install.sh` run on live host.

- **Phase 17 Completed: Accessibility 5-Point Checklist & `prefs.js` HIG Polish (23:05):**
  - Confirmed `journalctl --user -b` clean (`0` JS/Cogl/`Over 50` errors) after user's clean rebuild & restart.
  - `prefs.js`: added localized `tooltip_text` on sliders and Reset button, `set_activatable_widget()` on all `Adw.ActionRow`s, `Gtk.AccessibleProperty.LABEL` / `DESCRIPTION` for Screen Reader (Orca) support, and `close-request` disconnection of all `Gio.Settings` handlers.
  - `gtk-4.0/gtk.css`: expanded `:focus-visible` to `scale:focus-visible > trough`, `toggle-group > toggle:focus-visible`, `toggle-group > button:focus-visible`, and `entry:focus-visible`.
  - `stylesheet.css`: added visible `:focus` rings (via `box-shadow`, zero layout shift) on `.quick-toggle`, `.icon-button`, `.modal-dialog-linked-button`, and `#panel .panel-button`.
  - Marked the final 2 items `[x]` in [ROADMAP.md](ROADMAP.md) Phase 17.
  - **Automated gates:** `js_syntax=ok` (`prefs.js`), `gtk4_parse_errors=0`, `css_geo_check=clean`, zero dynamic `border:` rules in `stylesheet.css`. **Not verified in this environment:** live keyboard-focus navigation and `prefs.js` UI after `./install.sh`.

- **Phase 18 Added to Roadmap: GDM Login Screen (`gdm-glass/`) (00:23):**
  - Added **Phase 18 (GDM Login Screen & Authentication Interface — Independent Module `gdm-glass/`)** (`18.1`–`18.5`) to [ROADMAP.md](ROADMAP.md), explicitly distinguishing Lock Screen / Unlock Screen (user-session GNOME Shell) from the GDM greeter (`gnome-shell --mode=gdm` without user extensions) and gating any GResource edits behind mandatory backup & one-command restoration.
  - Updated [README.md](README.md) (`phases 00–18`).

- **Option A (`18.1` GDM Discovery) & Option B (Phase `06` Reduced Motion/Transparency + Phase `13` Sync) (00:32):**
  - Created [GDM_DISCOVERY.md](GDM_DISCOVERY.md) and marked `18.1` `[I]` in [ROADMAP.md](ROADMAP.md): documented `gnome-shell --mode=gdm` (`sessionMode: 'gdm'`), `/usr/share/gnome-shell/gnome-shell-theme.gresource` (`641,943` bytes, 8 resources), `_login-lock.scss` selectors, and the mandatory SHA-256 backup + TTY `restore-gdm.sh` design for `gdm-glass/`.
  - Implemented `Reduced Motion` (`org.gnome.desktop.interface` `enable-animations` monitoring in `extension.js`) and `Reduced Transparency` (new `reduced-transparency` key in `gschema.xml`, `Adw.SwitchRow` in `prefs.js`, calm high-contrast mode in `effectFactory.js`), marked `[x]` in [ROADMAP.md](ROADMAP.md) Phase 6.5.
  - Updated [PHASE13_BASELINE.md](PHASE13_BASELINE.md) (`§ 6`) with Decision 12 resolution (`0` shader warnings) and 3-level Dual Kawase memory delta (`+647 KiB` at `1920×1080`).
  - **Automated gates:** `schema_compile=ok`, `js_syntax=ok`. **Not verified in this environment:** live `reduced-transparency` / `enable-animations` toggle behavior and host `./phase13-live-baseline.sh` run.

- **Independent `gdm-glass/` Module Implemented & Dry-Run Verified (00:47):**
  - Confirmed `journalctl --user -b` clean (`0` JS/Cogl/`Over 50` errors) after user restart.
  - Created `gdm-glass/{gdm-liquid-glass.css,install-gdm.sh,restore-gdm.sh,README.md}`: pre-blurs wallpaper (`gdm-liquid-glass-bg.jpg`) via `magick`, styles `#lockDialogGroup`, `#panel.login-screen`, `.login-dialog`, user/auth cards, `.login-dialog-prompt-entry`, buttons, and `:focus` rings while leaving `gnome-shell-high-contrast.css` and PAM untouched.
  - Built-in mandatory backup (`/usr/share/gnome-shell/gnome-shell-theme.gresource.liquid-glass.bak` + `.sha256`), atomic replacement, `--dry-run`, `--wallpaper`, and TTY-ready `restore-gdm.sh`.
  - Updated [ROADMAP.md](ROADMAP.md) (`18.2`–`18.5` `[x]`, live validation kept `[ ]`).
  - **Automated gates:** `bash_syntax=ok`, `./gdm-glass/install-gdm.sh --dry-run` (`exit=0`, compiled 9 resources cleanly without modifying `/usr/share/gnome-shell/`). **Not verified in this environment:** live GDM greeter visual/auth behavior (`sudo ./gdm-glass/install-gdm.sh` not run).

- **Automatic GDM Sync Implemented (`extension.js` + `gdm-glass/`) (01:01):**
  - `extension.js`: monitors `blur-radius`, `saturation`, `reduced-transparency`, and `org.gnome.desktop.background` (`picture-uri-dark`/`picture-uri`), debouncing 3s and writing `~/.cache/liquid-glass/gdm-sync.json`.
  - `gdm-glass/install-gdm.sh`: added `--from-sync-file` with strict Python validation (numeric bounds, boolean checks, realpath/extension/size checks for `wallpaper`, never `eval`) and SHA-256 idempotency cache (`/var/cache/liquid-glass-gdm/last-sync.sha256`).
  - Created `gdm-glass/setup-auto-sync.sh` and `gdm-glass/remove-auto-sync.sh` (`systemd` `liquid-glass-gdm-sync.{path,service}`) and updated `gdm-glass/README.md`.
  - **Automated gates:** `js_syntax=ok`, `bash_syntax=ok`, `./gdm-glass/install-gdm.sh --dry-run --from-sync-file` (`exit=0`, rejected `/etc/passwd` cleanly and fell back to `adwaita-d.jxl`).

- **GDM Top-Bar Panels, Popups & Dialogs Expansion (01:13):**
  - Studied `/home/john/gnome/gnome-shell/js/ui/sessionMode.js` (`'gdm'` mode), `js/gdm/loginDialog.js`, `js/ui/status/{accessibility,system}.js`, and `gnome-shell-sass/widgets/{_popovers,_quick-settings,_calendar,_notifications,_message-list,_dialogs,_keyboard,_switches,_slider,_osd}.scss`.
  - Expanded `gdm-glass/gdm-liquid-glass.css` with smoked translucent glass styling (`rgba(18, 24, 36, 0.74-0.78)` + `inset 0 1px 0` specular rim, zero geometry overrides, zero `:hover` `border:` shifts, high-contrast CSS untouched) for:
    - Popovers & Menus (`.popup-menu-boxpointer`, `.popup-menu-content`, `.popup-menu-item`, `.popup-sub-menu`, `.popup-separator-menu-item-separator`).
    - Notifications & Calendar (`dateMenu`: `.datemenu-popover`, `.calendar*`, `.datemenu-today-button`, `.events-button`, `.world-clocks-button`, `.weather-button`, `.message-list`, `.message*`, `.notification-banner`, `.notification-button`).
    - Quick Settings, Accessibility (`A11yMenuButton` `QuickSettingsMenu`, `dwellClick`), & Power/Shutdown Panel (`.quick-settings`, `.quick-toggle`, `.quick-toggle-has-menu`, `.quick-toggle-menu`, `.quick-slider .slider`, `.icon-button`, `.toggle-switch`).
    - On-Screen Keyboard (`#keyboard`, `.keyboard-key`, `.keyboard-subkeys-boxpointer`) & OSD (`.osd-window`).
    - GDM System Dialogs (`.modal-dialog`, `.end-session-dialog`, `.prompt-dialog`, `.modal-dialog-button`, `.destructive-action`, `.prompt-dialog-password-entry`).
  - Polished `gdm-glass/install-gdm.sh` to skip empty `0`-byte sync files without emitting a warning.
  - **Automated gates:** `bash -n gdm-glass/install-gdm.sh` (`exit=0`), `./gdm-glass/install-gdm.sh --dry-run` (`exit=0`, 9 resources compiled cleanly), `rg` geometry/hover-border audit clean. **Not verified in this environment:** live GDM greeter visual rendering of these panels (requires user `sudo ./gdm-glass/install-gdm.sh` + logout/reboot).

- **Extension JS Modularization (01:17):**
  - Backed up `extension.js` and `modules/shellSurfaces.js` to `.backups/pre-modularize/`.
  - Extracted 3 modules from `extension.js` (`288` → `133` lines): `modules/accessibilityMonitor.js` (`83`L), `modules/compositorBlurSync.js` (`52`L), and `modules/gdmSync.js` (`97`L).
  - Extracted 2 modules from `modules/shellSurfaces.js` (`448` → `252` lines): `modules/overviewBackdrop.js` (`71`L) and `modules/shellInspectors.js` (`152`L).
  - Kept CSS files self-contained (avoiding `@import` splits for Flatpak/GTK/GResource safety).
  - **Automated gates:** `node --check` passed (`exit=0`) on `extension.js`, `prefs.js`, and all 10 `modules/*.js`; `rg -n "^import "` confirmed zero circular imports. **Not verified in this environment:** live GNOME Shell session reload after logout/login.

- **GNOME 51 5-Repo Deep Audit & Documentation Sync (01:23):**
  - Audited `/home/john/gnome/{gnome-shell,libadwaita,gtk,mutter,gdm}` against `gtk-4.0/gtk.css`, `gtk-3.0/gtk.css`, `stylesheet.css`, `windowTracker.js`, and `shellInspectors.js`.
  - Confirmed `45/45` Libadwaita `@define-color` tokens covered; inventoried Shell 51 renamed selectors (`.quick-toggle-has-menu .quick-toggle-menu-button`, `.modal-dialog-button`), residual Shell surfaces (`.window-caption`, `.tile-preview`, `.resize-popup`, `.screenshot-ui-*`, `.media-message`, `.rename-folder-popup`, `.unlock-dialog-*`), `Meta.WindowType.{UTILITY,SPLASHSCREEN,TOOLTIP,NOTIFICATION}`, and residual GTK 4 / GTK 3 widgets.
  - Updated [SAFE_IMPLEMENTATION_PLAN.md](SAFE_IMPLEMENTATION_PLAN.md) (added Batches 4–7), [ROADMAP.md](ROADMAP.md) (added Phase 19), and [COVERAGE_MATRIX.md](COVERAGE_MATRIX.md).

- **Phase 19 (Batches 4–7) Implemented & Statically Verified (01:25):**
  - Backed up targets to `.backups/pre-phase19/`.
  - **Batch 4 (`stylesheet.css`):** added GNOME Shell 51 renamed selectors (`.quick-toggle-has-menu .quick-toggle`, `.quick-toggle-has-menu .quick-toggle-menu-button`, `.quick-toggle-separator`, `.modal-dialog .modal-dialog-button`) and residual surfaces (`.popup-menu-item`, `.toggle-switch`, `.notification-button`, `.media-message`, `.message-media-control`, `.window-caption`, `.tile-preview`, `.resize-popup`, `.grid-search-result`, `.rename-folder-popup`, `.screenshot-ui-*`, `.unlock-dialog-*`).
  - **Batch 5 (`modules/windowTracker.js`, `modules/shellInspectors.js`):** added `Meta.WindowType.{UTILITY,SPLASHSCREEN,TOOLTIP,NOTIFICATION}` and native `LiquidGlassEffect` attachment for `.resize-popup`, `.window-caption`, `.tile-preview`, `.screenshot-ui-tooltip`, `.rename-folder-popup`.
  - **Batch 6 (`gtk-4.0/gtk.css`):** added `dialog.alert`, `window.{messagedialog,dialog.message,aboutdialog,print,pagesetup,colorchooser}`, `tabbox`/`tabgrid`/`tabthumbnail`, `row.{expander,combo,entry,spin,button}`, `popover.menu > contents`, `infobar`, `.app-notification`, `combobox`, `statusbar`, `.emoji-toolbar`, `emoji-completion-row`, `paned > separator`, `frame`, `expander`.
  - **Batch 7 (`gtk-3.0/gtk.css`):** added `toolbar`, `.app-notification`, `paned > separator`, `expander title`.
  - **Automated gates:** `node --check` (`exit=0`), `gtk4_parse_errors=0`, `gtk3_parse_errors=0`, `no_backdrop_filter=ok`. **Not verified in this environment:** live visual rendering after `./install.sh` + logout/login.

- **Intel HD 3000 GPU Shader, Blur & Release LTO Optimization (01:30):**
  - Backed up `native-effect/{lg-shaders.h,lg-blur.c,meson.build,build.sh}` to `.backups/pre-perf-opt/`.
  - `native-effect/lg-shaders.h`: added interior pixel fast-path (`-d >= band_w` skips 4x SDF edge normal, `normalize()`, `pow()`, CA R/B taps, and specular math — 1 texture fetch instead of 3), replaced `if`+`pow(..., 2.4)` sRGB-to-linear with branchless vectorized cubic polynomial, reused `cogl_sampler1` (`wide_col`) for both diffusion and adaptive contrast (eliminating 4 extra `cogl_sampler0` neighbor taps), and guarded Touch Glow (`u_hover > 0.001 && u_glow > 0.001`).
  - `native-effect/lg-blur.c`: restricted 3rd Dual Kawase level to `blur_radius >= 7.0f && src_w >= 400 && src_h >= 240` so small popups/menus/Top Bar stay on 3 passes instead of 5.
  - `native-effect/meson.build`: enabled `buildtype=release` (`-O3`) and `b_lto=true` (zero AVX2).
  - **Measured BEFORE vs AFTER (1920×1080 headless OpenGL 3.3 / GLSL 3.30 on `Mesa Intel(R) HD Graphics 3000 (SNB GT2)`):**
    - Mode A (`adaptive=0.0, hover=0`): `13.06 ms/frame (76.6 FPS)` → **`8.19 ms/frame (122.1 FPS)`** (`-37.3%`).
    - Mode B (`adaptive=1.0, hover=1`): `21.54 ms/frame (46.4 FPS)` → **`11.59 ms/frame (86.3 FPS)`** (`-46.2%`).
    - `libliquidglass.so` size: `102K` → **`55K`** (`-46%`).
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test -C native-effect/build --verbose` (`2/2` passed: `contrast-math` 0.02s, `gpu-shader` 0.63s). **Not verified in this environment:** live desktop FPS after `./install.sh` + logout/login.

- **Runtime Blit/Blur/Pointer Bottlenecks + GDM CSS Specificity Fixes (01:42):**
  - Backed up targets to `.backups/pre-perf-opt2/`.
  - `native-effect/lg-capture.{h,c}` & `liquid-glass-effect.c`: added `pointer_only_repaint` + `skip_blit` so cursor-only `set_pointer()` repaints reuse the cached blurred texture with `0` VRAM blits and `0` Dual Kawase passes; added `3px` movement threshold in `set_pointer()`.
  - `modules/pointerTracker.js`: throttled intra-actor `position-invalidated` updates to `30 Hz` (`33ms`) + `4px` deadzone while keeping immediate enter/leave updates.
  - `native-effect/lg-blur.c`: for large windows (`use_level3`), eliminated the `4.15M`-tap `up1` (`W/2`) upsample pass and output `up2` (`W/4`) directly (`4` passes instead of `5`).
  - `gdm-glass/gdm-liquid-glass.css` & `stylesheet.css`: fixed upstream specificity overrides for `.login-dialog-user-list-view .login-dialog-user-list .login-dialog-user-list-item` and `.modal-dialog .modal-dialog-button-box .modal-dialog-button`.
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`), `meson test` (`2/2` passed), `node --check` (`exit=0`), `./gdm-glass/install-gdm.sh --dry-run` (`exit=0`). **Not verified in this environment:** live desktop FPS and GDM login screen visuals after `./install.sh && sudo ./gdm-glass/install-gdm.sh` + logout/login.

- **30 Hz Stationary Re-Blur Throttle (`lg-capture.{h,c}`) (01:50):**
  - Backed up `native-effect/lg-capture.{h,c}` to `.backups/pre-blur-throttle/`.
  - Added `last_blit_us` to `LgCaptureState`: stationary partial blits (`can_reuse_cache && redraw_clip`) are throttled to `30 Hz` (`33 ms`), reusing the cached blur on intermediate frames without removing any visual effects; window moves, resizes, and invalidations bypass the throttle and update immediately.
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test -C native-effect/build --verbose` (`2/2` passed). **Not verified in this environment:** live desktop FPS after `./install.sh && sudo ./gdm-glass/install-gdm.sh` + logout/login.

- **Runtime Profiler & Bottleneck Analyzer (`lg-profiler.{h,c}` + `tools/lg-profiler.py`) (01:57):**
  - Created `native-effect/lg-profiler.{h,c}` (zero overhead when off; checks `/tmp/liquid-glass-profile` at 2 Hz or `LIQUID_GLASS_PROFILE=1`; flushes 1s JSONL windows to `/tmp/liquid-glass-profile.jsonl` capped at 5 MiB) and wired it into `meson.build`, `lg-capture.c`, `lg-blur.c`, and `liquid-glass-effect.c`.
  - Created `tools/lg-profiler.py` (live `/proc` instantaneous CPU% & RSS, Intel GPU `gt_act_freq_mhz`, `journalctl` warnings, C/Cogl stage timings, blur cache hit rate, MPix/s fill-rate, and automatic bottleneck diagnosis; also supports `--analyze <file>`).
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test` (`2/2` passed), `python3 -m py_compile tools/lg-profiler.py` (`exit=0`), `tools/lg-profiler.py --analyze` synthetic sample (`exit=0`). **Not verified in this environment:** live `gnome-shell` session profiling after `./install.sh` + logout/login.

- **Profiler-Guided Bottleneck Fixes (`lg-blur.c`, `lg-capture.c`) (02:05):**
  - First live `./tools/lg-profiler.py --duration 15` run (`PID 1752`) showed `4.1%` avg CPU, `229.4→231.6 MiB` RSS, `87.7 MPix/s` draw, `341` skipped blits/blurs (`33%` cache hit), `0` errors, and flagged a single `8488 us` paint spike + `603` 4-pass blurs (`43/s`).
  - Backed up `native-effect/{lg-blur.c,lg-capture.c}` to `.backups/pre-bottleneck-fix/`.
  - `native-effect/lg-blur.c`: quantized `w2/h2` (`32px`), `w4/h4` (`16px`), and `w8/h8` (`8px`) via `align_dim()` to eliminate per-pixel OpenGL FBO reallocations during window resizing.
  - `native-effect/lg-capture.c`: added focus-aware re-blur throttle via `meta_window_appears_focused()` (`30 Hz` / `33 ms` for focused windows & Shell UI, `15 Hz` / `66 ms` for unfocused background windows; moves/resizes/invalidations stay immediate).
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test -C native-effect/build --verbose` (`2/2` passed). **Not verified in this environment:** live post-fix `./tools/lg-profiler.py` delta after `./install.sh` + logout/login.

- **Optical & Compositor Physics Audit & Fixes (6 Bugs) (02:19):**
  - Inspected user screenshots (`Top Bar`, `Dash/Dock`) and recordings (`02-00-59.mp4`, `02-02-17.mp4`); backed up `native-effect/{lg-capture.h,lg-capture.c,lg-blur.c,lg-shaders.h,liquid-glass-effect.c}` to `.backups/pre-physics-fix/`.
  - **Bug 1 (Self-Capture / Hall-of-Mirrors on Dash & Top Bar):** `lg-capture.c` now increases defer cap to `3` on partial invalid cache and, if still occluded, blits **only** the `redraw_clip` intersection (`cx1, cy1, bw, bh`) instead of reading stale foreground icons from `view_fb`.
  - **Bug 2 (Top Bar `band_w` X-Collision):** `lg-shaders.h` caps `band_w = min(clamp(min_dim * 0.075, 8.0, 52.0), min_dim * 0.32)` so 32px Top Bar top/bottom bevels never collide.
  - **Bug 3 (Stale Backdrop After Throttle):** added `needs_trailing_redraw` (`lg-capture.h`) + 40 ms `trailing_redraw_id` (`liquid-glass-effect.c`) so throttled frames always catch up once motion stops.
  - **Bug 4 (`4×4` Mosaic Blur Blocks):** restored smooth `W/2` `up1` final output in `lg-blur.c` while keeping `align_dim()` FBO quantization.
  - **Bug 5 (`clamp` Edge Smear):** attenuated `refract_uv` / `ca_uv` over the outermost `2.5 px` (`edge_fade = smoothstep(0.0, 2.5, -d)`).
  - **Bug 6 (Tiny Surface Distortion):** scaled refraction by `clamp(min_dim / 120.0, 0.25, 1.0)`.
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test -C native-effect/build --verbose` (`2/2` passed). **Not verified in this environment:** live visual physics & `./tools/lg-profiler.py` after `./install.sh` + logout/login.

- **Snell's Law, Schlick Fresnel & Linear-Light Optical Upgrade (02:45):**
  - Backed up `native-effect/{lg-shaders.h,liquid-glass-effect.c}` to `.backups/pre-snell-physics/`.
  - Integrated `/home/john/Downloads/correção/lg-shaders.h` → `native-effect/lg-shaders.h` and `VIDRO-LIQUIDO.md` → `docs/VIDRO-LIQUIDO.md` (inspected `previa-vidro.png` from `files.zip`; skipped obsolete `lg-physics-fix.glsl`).
  - Physics upgrades: linear-light Dual Kawase blur (`lg_sq` / `sqrt`), convex squircle bevel (`lg_bevel_profile`), Snell's law refraction (`LG_IOR = 1.5`) with physically correct blue > red dispersion, continuous corner `lg_edge_dir`, Schlick Fresnel reflection (`lg_fresnel`), energy-conserving linear-light diffusion, Touch Glow added before adaptive scrim, and exact sRGB↔linear WCAG contrast resolution.
  - Updated C default `self->chromatic_aberration = 0.08f` in `native-effect/liquid-glass-effect.c` (GSettings still overrides in live extension).
  - **CA Dispersion Visibility Fix (02:56):** replaced sub-pixel IOR delta (`lg_snell_offset(LG_IOR ± half_dn)`, only `0.65–1.9 px` over blurred glass) with Snell-proportional dispersion (`disp = off_g * u_ca * 0.65`, `off_r = max(0.0, off_g - disp)`, `off_b = off_g + disp`), preserving `blue > green > red` dispersion order and removing 2 extra `lg_snell_offset()` calls; restored `self->chromatic_aberration = 0.24f` to match `gschema.xml`.
  - **Multi-Rectangle `MtkRegion` Hole Fix in `lg-capture.c` (03:08):** user screenshots showed intermittent Dash icon self-capture ("mostra e não mostra") when `redraw_clip` contained multiple disjoint rectangles (e.g. hover label + icon); `mtk_region_get_extents()` spanned the un-dirty gap holding previous-frame foreground icons. Added `blit_clip_rectangles()` (`mtk_region_num_rectangles` / `mtk_region_get_rectangle`) and `mtk_region_contains_rectangle()` check so holes between disjoint dirty rectangles are never blitted.
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test -C native-effect/build --verbose` (`2/2` passed). **Not verified in this environment:** live Dash/Top Bar visual stability after `./install.sh` + logout/login.

- **Overlapping-Window `LG_CAPTURE_DEFER` Flicker Fix (11:29):**
  - User video (`11-21-55.mp4`) showed Nautilus briefly blinking transparent when dragged over another glass window (`Extension Manager`).
  - `native-effect/liquid-glass-effect.c`: on `LG_CAPTURE_DEFER`, instead of skipping the glass pass until the deferred redraw arrives, reuses `self->capture.bg.tex` (`bg_updated = FALSE`, `copy_w = bg.w`, `copy_h = bg.h`) when valid so `lg_blur_run` draws the cached glass cleanly with zero transparent blink.
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test -C native-effect/build --verbose` (`2/2` passed). **Not verified in this environment:** live overlapping-window drag stability after `./install.sh` + logout/login.

- **Cache Audit Fixes & Ping-Pong Blur FBO Optimization (11:39):**
  - Backed up targets to `.backups/pre-cache-opt/`.
  - `native-effect/lg-blur.{h,c}`: eliminated `up1`/`up2` render targets by ping-pong upsampling back into `down2` (`W/4`) and `down1` (`W/2`) (`-2` FBOs per window) and added `blur->dirty` flag + `lg_blur_context_invalidate()`.
  - `native-effect/liquid-glass-effect.c`: added no-op guards (`fabsf(old - new) < threshold`) and uniform-only repaints (`pointer_only_repaint = TRUE`) to all setters; `set_blur_radius()` now invalidates `blur->dirty` without destroying/reallocating FBOs.
  - `native-effect/lg-capture.c`: removed `state->defer_count = 0;` from the occluded `partial_clip` fallback so permanently occluded windows don't repeat the 3-defer cycle.
  - `modules/surfaceRegistry.js`: extended `notify::visible` / `notify::mapped` `release_resources()` to `SurfaceProfile.WINDOW` so minimized or off-workspace windows free VRAM immediately.
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test -C native-effect/build --verbose` (`2/2` passed), `node --check` (`exit=0`). **Not verified in this environment:** live VRAM/RSS savings and slider smoothness after `./install.sh` + logout/login.
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test -C native-effect/build --verbose` (`2/2` passed: `contrast-math`, `gpu-shader` on OpenGL 3.3 / GLSL 3.30), GJS `LiquidGlass-1.0.typelib` (`gir=ok profiles=0,1,2,3,4`). **Not verified in this environment:** live Mutter/GNOME Shell visual rendering and `./tools/lg-profiler.py` performance delta after `./install.sh` + logout/login.

- **Modern GPU, 4K/HiDPI, High-Refresh-Rate & HDR/10-bit Support (12:00):**
  - Added `native-effect/lg-gpu.{h,c}` (`lg_gpu_classify_drm_device`, `lg_gpu_caps_get`, `lg_gpu_caps_disable_fp16`) detecting `amdgpu`, `nvidia`, `xe`, `asahi`, `panthor`, `msm`, and Intel Gen 7.5+ (`i915`) as `LG_GPU_TIER_HIGH` while keeping Intel HD 3000/4000 (`SNB`/`IVB`/`BYT`/`CHV`), `radeon`, `nouveau`, and VMs on `LG_GPU_TIER_LOW` (with `LIQUID_GLASS_GPU_TIER=low|high` env override).
  - Updated `native-effect/lg-target.{h,c}` (`lg_render_target_ensure_format`) to support `COGL_PIXEL_FORMAT_RGBA_FP_16161616_PRE` and `COGL_PIXEL_FORMAT_RGBA_1010102_PRE` with automatic fallback to `COGL_PIXEL_FORMAT_ANY`.
  - Updated `native-effect/lg-capture.{h,c}` & `native-effect/liquid-glass-effect.c`: adaptive refresh rate (`clutter_stage_view_get_refresh_rate`, `0` throttle on focused `HIGH` GPUs, `16 ms` unfocused on `HIGH` vs `33/66 ms` on `LOW`), HiDPI `view_scale`, and HDR/10-bit stage format detection via `cogl_framebuffer_get_internal_format`.
  - Updated `native-effect/lg-blur.{h,c}`: HiDPI-scaled blur radius, FP16 intermediate blur targets on `HIGH` GPUs (auto-disabling on FBO rejection), and 4-level Dual Kawase (`W/16` `down4`) for 4K/HiDPI displays while keeping `LOW` GPUs on 2/3-level 8-bit ping-pong.
  - Updated `tools/lg-profiler.py` to auto-detect Intel `i915`/`xe`, AMD `amdgpu`, and NVIDIA `nvidia-smi` sensors; added `native-effect/test-gpu-caps.c` to `meson.build`.
  - **Automated gates:** `./native-effect/build.sh` (`build_exit=0`, `0` warnings), `meson test -C native-effect/build --verbose` (`3/3` passed: `contrast-math`, `gpu-shader`, `gpu-caps`), `python3 -m py_compile tools/lg-profiler.py` (`py_compile=ok`). **Not verified in this environment:** live rendering on AMD/NVIDIA/Intel Xe/4K/120Hz/HDR hardware (host has Intel HD 3000).

## Verification & Results
- `./native-effect/build.sh`: `build_exit=0`, `0` compiler warnings.
- `meson test -C native-effect/build --verbose`: `3/3` passed (`contrast-math`, `gpu-shader` on `Mesa Intel(R) HD Graphics 3000 (SNB GT2)`, OpenGL 3.3 / GLSL 3.30, `gpu-caps`).
- `LiquidGlass-1.0.typelib` GJS introspection with `mutter-51`: `gir=ok profiles=0,1,2,3,4`.
- `node --check` on `extension.js`, `prefs.js`, `modules/*.js`: `js_syntax=ok`.
- `Gtk.CssProvider` parsing: `gtk3_parse_errors=0`, `gtk4_parse_errors=0`.
- `css_geo_check=clean`, `src_pt_check=clean`, `schema_compile=ok`, `metadata_json=ok`.
- **Live session verified (`[T]`):** `journalctl` clean (`0` errors, `0` `Over 50` shader warnings) and 6 live screenshots (Quick Settings + Bluetooth submenu, Notification Banner, Dash, `AppFolderDialog`, Overview/App Grid/Workspace Thumbnails, Top Bar `flatGlass`) confirmed working by user. Secondary dialogs (End Session, Polkit, `Alt+Tab`, Lock/Unlock, `AdwDialog`/`AdwShortcutsDialog`) remain pending dedicated `[T]` screenshots.

## Pending / Next Action
1. Run `./install.sh` (updates `~/.config/gtk-3.0/gtk.css` and `~/.config/gtk-4.0/gtk.css` + rebuilds native module/schemas) and `sudo ./gdm-glass/install-gdm.sh`, then log out/in to verify Phase 19 + GDM panels + modularized extension.
2. Run `./phase13-live-baseline.sh` on host and complete remaining `.po` translations for `adaptive-contrast` / `reduced-transparency`.

## Exact Resume Point
- **Phase 19 (Batches 4–7) implemented `[x]`** and statically verified (`gtk4_parse_errors=0`, `gtk3_parse_errors=0`, `node --check` ok); awaiting live `./install.sh` + `sudo ./gdm-glass/install-gdm.sh` + logout/login verification.
