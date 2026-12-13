# Safe Implementation Plan (GNOME 51 Full-Stack Coverage)

**Created:** 2026-12-12 21:26 -03  
**Updated:** 2026-12-13 01:25:29 -03  
**Status:** Batches 1–2 live-verified; Batch 3 (`lg-capture.c`) deferred / not needed; **Batches 4–7 implemented `[x]` & statically verified** (`node --check` ok, `gtk4_parse_errors=0`, `gtk3_parse_errors=0`, `no_backdrop_filter=ok`), pending live `./install.sh` + logout/login test.  
**Scope:** `gtk-4.0/gtk.css`, `gtk-3.0/gtk.css`, `gnome-shell-extension/liquid-glass@liquidglass.local/`, `native-effect/lg-capture.c`  
**Prerequisite:** Phase 16 Step `16.7` live session validation (`docs/RENDERING_FIX_PLAN.md` Part D)  
**References:** `docs/ROADMAP.md`, `docs/DECISIONS.md`, `docs/RENDERING_FIX_PLAN.md`, `docs/PHASE13_BASELINE.md`, `/home/john/gnome/`

This plan defines **how** to implement the gaps identified across the full GNOME 51 source stack (`/home/john/gnome/`: `mutter 51.1`, `gnome-shell 51.1`, `gtk 4.25.2`, `libadwaita 1.11.alpha`, `gdm 51.0`) in isolated, verifiable batches without breaking existing rendering or introducing regressions.

---

## 1. Non-Negotiable Safety Guardrails

1. **Per-Batch Backup (No Git Repo):** Before editing any batch, snapshot the target files into `.backups/pre-batch<N>/` so rollback is a single copy + `./install.sh`.
2. **Geometry Preservation (Decision 1):** Never override `border-radius`, `padding`, or `min-width` on native GTK 3, GTK 4, or Libadwaita widgets.
3. **GTK `4.24.2` Compatibility (Decision 13):** Never emit CSS `backdrop-filter` in `gtk-4.0/gtk.css` while the target OS runs GTK `4.24.2` (`backdrop-filter` was introduced in GTK `4.25.2`).
4. **`MetaCullable` / `opaque_region` Safety:** Keep all translucent GTK 3/4 glass backgrounds at `alpha < 1.0` (`transparent` or `rgba(..., a < 1.0)`) so Mutter's `subtract_opaque_region` does not cull the backdrop behind windows.
5. **Double-Blur & Clone Exclusions:** Never attach `LiquidGlassEffect` to `ScreenShield._dialog` (Lock Screen preserves native `Shell.BlurEffect`), `.workspace-thumbnails` (`ClutterClone` mirror risk), or `#keyboard` (OSK) — use CSS translucency only.
6. **Intel HD 3000 GPU Budget (Decision 12):** Never add extra FBOs or break shared `CoglPipeline` template ancestry (`s_ds_template`, `s_us_template`, `s_final_template`).
7. **Defensive Mutter API Lifecycle:** Guard `meta_compositor_set_background_blur_params()` with feature detection, capture the original Mutter values (`blur_radius`, `saturation`, `noise`) on `enable()`, and restore them on `disable()`.

---

## 2. Batch 1 — GTK 4 / Libadwaita 1.5–1.10 & GTK 3 CSS

**Target files:** `gtk-4.0/gtk.css`, `gtk-3.0/gtk.css`

### Scope
1. **Missing Libadwaita `@define-color` tokens (`gtk-4.0/gtk.css`):**
   - `@secondary_sidebar_bg_color`, `@secondary_sidebar_fg_color`, `@secondary_sidebar_backdrop_color`, `@secondary_sidebar_border_color`, `@secondary_sidebar_shade_color`
   - `@thumbnail_bg_color`, `@thumbnail_fg_color`
   - `@destructive_bg_color`, `@destructive_fg_color`, `@destructive_color`
   - `@success_bg_color`, `@success_fg_color`, `@success_color`, `@warning_bg_color`, `@warning_fg_color`, `@warning_color`, `@error_bg_color`, `@error_fg_color`, `@error_color`
   - `@headerbar_shade_color`, `@headerbar_darker_shade_color`, `@sidebar_shade_color`
2. **Missing Libadwaita 1.5–1.10 selectors (`gtk-4.0/gtk.css`):**
   - `floating-sheet` and `dialog-host > dialog.{background,view,osd}` (`AdwDialog`, 1.5+)
   - `bottom-sheet` and `dialog.bottom-sheet` (`AdwBottomSheet`, 1.6+)
   - `toggle-group` and `inline-view-switcher > toggle-group` (`AdwToggleGroup` / `AdwInlineViewSwitcher`, 1.7+)
   - `dialog.shortcuts` and `shortcut-label` (`AdwShortcutsDialog`, 1.8+)
   - `.osd` floating media/image controls and `button.destructive-action` (both `gtk-4.0/gtk.css` and `gtk-3.0/gtk.css`, matching Phase 17 HIG items).

### Verification Gates
- **Automated (must pass before Batch 2):**
  - `Gtk.CssProvider` parse check on `gtk-3.0/gtk.css` and `gtk-4.0/gtk.css` (`0` errors, `0` warnings).
  - Geometry override check (`css_geo_check=clean`: zero `border-radius`/`padding`/`min-width` overrides on native widgets).
- **Live acceptance:** inspect a 3-pane Libadwaita app (`secondary_sidebar`), `AdwDialog` / `AdwBottomSheet`, `AdwShortcutsDialog`, `.osd` overlay, and `button.destructive-action` for translucent legibility without opaque `#28282c`/`#39393d` fallbacks.
- **Rollback:** restore from `.backups/pre-batch1/` and re-run `./install.sh` (or copy to `~/.config/gtk-3.0/` and `~/.config/gtk-4.0/`).

---

## 3. Batch 2 — GNOME Shell 51 Surfaces & Mutter Blur Param Sync

**Target files:** `gnome-shell-extension/liquid-glass@liquidglass.local/modules/shellSurfaces.js`, `extension.js`, `stylesheet.css`

### Scope
1. **Fix Multi-Monitor `WorkspaceSwitcherPopup` (`modules/shellSurfaces.js`):**
   - `workspaceSwitcherPopup.js` creates one `MonitorWorkspaceSwitcherPopup` per monitor; iterate all matching `.workspace-switcher` descendants instead of attaching only to the first match.
2. **Residual GNOME Shell 51 Surfaces:**
   - Native `LiquidGlassEffect`: `#LookingGlassDialog` (created on demand in `uiGroup`), `OsdMonitorLabeler` (`.osd-monitor-label`), and `PadOsd` (`.pad-osd-window`).
   - CSS-only translucency (`stylesheet.css`, no `LiquidGlassEffect`): `#keyboard` (OSK), `.workspace-thumbnails` / `.workspace-thumbnail`, and `IbusCandidatePopup` (`.candidate-popup-content`) for text legibility.
3. **Sync `meta_compositor_set_background_blur_params()` (`extension.js`):**
   - Read current `blur_radius`, `saturation`, and `noise` via `meta_compositor_get_background_blur_params()` on `enable()` (guarded by function checks).
   - Update them when `prefs.js` blur/saturation sliders change so Wayland clients using `ext-background-effect-v1` align with Liquid Glass.
   - Restore the saved baseline values on `disable()`.

### Verification Gates
- **Automated (must pass before live test):**
  - `node --check` on `extension.js`, `prefs.js`, and all `modules/*.js` (`0` syntax errors).
  - `glib-compile-schemas` on `schemas/` and `metadata.json` validation.
- **Live acceptance:**
  - `journalctl --user -b | rg -i liquid` shows `0` JS errors, `0` GObject dispose warnings, and `0` `Over 50 separate fragment shaders` warnings.
  - Multi-monitor workspace switcher renders glass on all monitors; `#LookingGlassDialog` opens cleanly; OSK (`#keyboard`) and `.workspace-thumbnails` show zero clone/mirror artifacts; disabling extension restores Mutter's original blur params.
- **Rollback:** restore from `.backups/pre-batch2/`, run `./install.sh`, and reload the GNOME Shell session.

---

## 4. Batch 3 (Conditional) — Native Capture Sample Padding

**Target file:** `native-effect/lg-capture.c`  
**Trigger condition:** Execute **only** if Step `16.7` or multi-monitor / fractional-scaling testing reveals clipped or cold blur edges under partial `redraw_clip`.

### Scope
- Apply `meta-background-effect.c`'s `ceil(radius * 2)` sample padding to `redraw_clip` coverage checks in `lg-capture.c` without allocating extra FBOs or breaking clip-aware cache deferral (`LG_CAPTURE_DEFER`).

### Verification Gates
- **Automated:** `./native-effect/build.sh` (`0` compiler warnings), `meson test -C native-effect/build --verbose` (`2/2` passed), and GJS `LiquidGlass-1.0.typelib` load check.
- **Live acceptance:** drag/resize windows over video playback and fractional-scaled displays with zero edge smearing or black/grey flicker.
- **Rollback:** restore `native-effect/lg-capture.c` from `.backups/pre-batch3/` and re-run `./native-effect/build.sh` + `./install.sh`.

---

## 5. Batches 4–7 — Full-Stack Deep Audit Remediation (2026-12-13)

A deep automated diff against all 5 upstream repos in `/home/john/gnome/` (`gnome-shell`, `libadwaita`, `gtk`, `mutter`, `gdm`) identified remaining Shell 51 class renames, native `LiquidGlassEffect` gaps, and GTK 4 / GTK 3 widget selectors. They are queued into 4 isolated batches:

### Batch 4 — GNOME Shell 51 Class Parity (`stylesheet.css`)
- **Renamed Shell 51 classes:** `.quick-toggle-has-menu .quick-toggle`, `.quick-toggle-has-menu .quick-toggle-menu-button`, `.quick-toggle-has-menu .quick-toggle-separator`, `.modal-dialog .modal-dialog-button`.
- **Menus & controls:** `.popup-menu-item` (`:hover`, `:active`, `:checked`, `:focus`), `.popup-separator-menu-item .popup-separator-menu-item-separator`, `.toggle-switch` (`:hover`, `:checked`, `.handle`).
- **Notifications & media:** `.notification-button`, `.media-message`, `.message-media-control`.
- **Overview, tiling & search:** `.window-caption`, `.tile-preview`, `.resize-popup`, `.grid-search-result`, `.rename-folder-popup`.
- **Screenshot UI & Lock Screen:** `.screenshot-ui-tooltip`, `.screenshot-ui-capture-button`, `.screenshot-ui-close-button`, `.screenshot-ui-shot-cast-button`, `.unlock-dialog-clock`, `.unlock-dialog-notifications-container`.

### Batch 5 — Native C/Cogl Surface Expansion (`modules/windowTracker.js`, `modules/shellInspectors.js`)
- **`windowTracker.js`:** add `Meta.WindowType.UTILITY`, `SPLASHSCREEN`, `TOOLTIP`, `NOTIFICATION` (explicitly keeping `DESKTOP`, `DOCK`, `DND`, `OVERRIDE_OTHER` excluded).
- **`shellInspectors.js`:** attach `LiquidGlassEffect` to `.resize-popup` (`OSD`), `.window-caption` (`OSD`), `.tile-preview` (`PANEL`), `.screenshot-ui-tooltip` (`OSD`), `.rename-folder-popup` (`POPOVER`).

### Batch 6 — GTK 4 / Libadwaita 1.10 Widget Completion (`gtk-4.0/gtk.css`)
- Confirm `45/45` upstream `@define-color` tokens are already present.
- Add missing widgets/dialogs (zero `backdrop-filter`, zero geometry overrides): `dialog.alert`, `window.messagedialog`, `window.dialog.message`, `window.aboutdialog`, `window.print`, `window.pagesetup`, `window.colorchooser`, `tabbox`, `tabgrid`, `tabthumbnail`, `row.expander`, `row.combo`, `row.entry`, `row.spin`, `row.button`, `popover.menu`, `infobar`, `.app-notification`, `combobox`, `statusbar`, `.emoji-toolbar`, `emoji-completion-row`, `paned > separator`, `frame`, `expander`.

### Batch 7 — GTK 3 Residual Completion (`gtk-3.0/gtk.css`)
- Add `toolbar`, `.app-notification`, `paned > separator`, `expander`.

### Verification Gates & Rollback (Batches 4–7)
- **Automated:** `node --check` on `extension.js`, `prefs.js`, `modules/*.js`; `Gtk.CssProvider` parse check (`0` errors) on `gtk-3.0/gtk.css` and `gtk-4.0/gtk.css`; `css_geo_check=clean`.
- **Rollback:** snapshot targets to `.backups/pre-batch<4-7>/` before editing.

---

## 6. Stop & Rollback Criteria

Halt the active batch and roll back immediately if any of the following occurs:
- Any automated gate fails (`Gtk.CssProvider` parse error, `build.sh` warning/error, `meson test` failure, `node --check` error).
- `journalctl` logs `Over 50 separate fragment shaders/programs` or repeated `Clutter` / `Cogl` / GJS errors.
- RSS or CPU regresses significantly against `docs/PHASE13_BASELINE.md` on the target i5-2500K / Intel HD 3000 host.
- Any previously resolved Phase 16 bug (B1–B3 DateMenu smears/frozen grey/black corners, Lock Screen double-blur) reappears.
