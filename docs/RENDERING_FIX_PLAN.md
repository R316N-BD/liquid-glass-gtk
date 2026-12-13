# Rendering Fix & Modularization Plan (Phase 16)

**Created:** 2026-12-11 17:32 -03  
**Updated:** 2026-12-12 19:25 -03  
**Status:** Steps 16.0–16.6 implemented and statically/unit-tested; Step 16.7 (live GNOME Shell session verification) pending logout/login.  
**Scope:** `native-effect/`, `gnome-shell-extension/liquid-glass@liquidglass.local/`, `gtk-3.0/`, `gtk-4.0/`  
**Evidence:** `docs/evidence/2026-12-10/` (user screenshots, GNOME Shell 51.2, Intel HD 3000)

This document is the single source of truth for the current rendering bugs, their
causes, the target modular architecture, and the ordered steps to implement it.
Other documents link here instead of duplicating it.

Evidence labels used below:
- **Confirmed (code):** proven by reading the current source.
- **Hypothesis:** consistent with code and screenshots, must be verified at runtime before/while fixing.

---

## Part A — Bug Catalog

| ID | Surface | Symptom | Evidence | Status |
|---|---|---|---|---|
| B1 | DateMenu (Calendar + Notifications) | Horizontal white smeared blobs over the notification column | `B1-datemenu-white-smears-1031.jpg` | Open |
| B2 | DateMenu | Whole popover becomes a uniform grey "frozen" surface, wallpaper no longer visible | `B2-datemenu-frozen-grey-1033.jpg` | Open |
| B3 | DateMenu | Dark/black outline at the top corners, outside the rounded glass shape | `B2-datemenu-frozen-grey-1033.jpg` | Open |
| B4 | All glass surfaces | Slightly bright/dark fringe on anti-aliased rounded edges | Code review | Open |
| B5 | End Session dialog ("Reiniciar") and all Shell modal dialogs | No blur at all: text behind the dialog is fully readable through it | `B5-end-session-dialog-no-blur.jpg` | Open |
| B6 | Shell overlays (Polkit, Run Dialog, App Folder, Alt+Tab, Workspace Switcher, OSD, Lock Screen, panel context menus) | Only CSS tint, no native glass | Code review | Open |
| B7 | GTK popups (Wayland `xdg_popup` menus, dropdowns) | Not eligible for the compositor effect; rely on 0.82 opaque CSS | Code review | Open (decision needed) |
| B8 | GPU memory | Render targets of hidden popovers stay allocated forever | Code review | Open |
| B9 | HiDPI / fractional scaling | Capture rect assumes 1 logical px = 1 framebuffer px | Code review | Open |
| B10 | Lock / unlock | `disable()`/`enable()` rewrites `~/.config/gtk-*/gtk.css` and `gtk-theme` on every lock | Code review | Open |
| B11 | GTK4 modal | `window.modal` shares the `dimming` dark fill, possibly darkening the dialog body | Code review | Open (verify in GTK Inspector) |
| B12 | Code health | Monolithic files, duplicated attach logic, dead code | Code review | Open |

`R1-quick-settings-reference.png` shows Quick Settings rendering correctly right after
opening (reference for the expected Shell look). The Nautilus window visible behind
`B1` is the visual target for GTK windows.

### B1 + B2 — Feedback loop on partial redraws (main bug)

- **Confirmed (code):** In `native-effect/liquid-glass-effect.c` (`liquid_glass_effect_paint`),
  the partial-redraw cache (`has_bg_cache`) is restricted to `META_IS_WINDOW_ACTOR(actor)`.
  Every non-window actor (Quick Settings, DateMenu, Dash, panel, banners) blits the **full**
  capture rectangle from the framebuffer on every paint, ignoring `redraw_clip`.
- **Confirmed (code):** The note in the previous session (`B5` screenshot text) shows this
  restriction was introduced on purpose to stop "reusing the old capture". It removed the
  protection that Decision 4 (`DECISIONS.md`) gives to windows.
- **Hypothesis (strong):** When Mutter repaints only a small region (hovering a calendar day,
  focus ring, clock tick inside the popover), pixels outside `redraw_clip` in the back buffer
  are **the previous composed frame**, which already contains the glass and the menu labels.
  The effect blurs that content again and paints it back inside the clip. Repeated hovers
  converge to a uniform grey (B2), and blurred white labels/buttons become white smears (B1).
  This matches: QS correct right after opening (full redraw), DateMenu grey after interaction
  (focus ring visible on the "<" button in B2).
- **Verify:** temporarily log `redraw_clip` extents vs capture rect for non-window actors;
  reproduce by hovering calendar days; confirm grey appears only after partial redraws.

### B1 (secondary) — Painting inside an offscreen redirect during the open animation

- **Hypothesis:** During the BoxPointer fade-in (opacity < 255), Clutter may paint the menu
  into an offscreen FBO (`CLUTTER_OFFSCREEN_REDIRECT_AUTOMATIC_FOR_OPACITY`).
  `clutter_paint_context_get_framebuffer()` then returns that FBO, whose coordinate space
  and contents are not the stage background, while the code subtracts the stage `viewport`.
- **Verify:** log `COGL_IS_ONSCREEN(fb)` (or compare `fb` with the stage view framebuffer)
  during open/close; if offscreen, skip capture and reuse the last valid blur.

### B3 — Black top corners

- **Confirmed (code):** The effect is attached to `menu.box` (`.popup-menu-content`, radius 20px),
  while GNOME 51.2 uses `.datemenu-popover { border-radius: 30px }` and BoxPointer
  `-arrow-rise: 6px` around it (extracted from `gnome-shell-theme.gresource`).
- **Hypothesis:** The radius mismatch plus the BoxPointer/offscreen area outside the SDF
  leaves the dark area visible at the corners.
- **Fix direction:** read the real `border-radius` from the actor `StThemeNode`
  instead of hard-coded values; verify which actor owns the visible rounded shape.

### B4 — Non-premultiplied output

- **Confirmed (code):** `lg-shaders.h` ends with `cogl_color_out = vec4(col, inside);`.
  Cogl blends with premultiplied alpha by default, so `col` must be multiplied by `inside`.

### B5 + B6 — Missing surfaces

- **Confirmed (code):** `_attachShellEffects()` in `extension.js` uses a fixed list
  (Quick Settings, DateMenu, Dash, Search Entry, Screenshot UI, `#panel`, banner bin).
  `ModalDialog` subclasses (End Session, Polkit, Run Dialog), App Folder dialog, switchers,
  OSD, unlock dialog and panel context menus are created on demand and never registered.
- **Fix direction:** observe containers instead of a fixed list
  (`Main.layoutManager.modalDialogGroup` `child-added`, `Main.uiGroup`, `PopupMenuManager`
  menus, OSD/switcher popups) and look up the child with the matching style class
  (`.modal-dialog`, `.switcher-list`, `.osd-window`, …).

### B7 — GTK popup windows

- **Confirmed (code):** `_isEligibleWindow()` accepts only `NORMAL`, `DIALOG`, `MODAL_DIALOG`.
- **Decision needed:** attach the effect to `POPUP_MENU` / `DROPDOWN_MENU` windows (and then
  lower `popover_bg_color` alpha), or keep popovers near-opaque for legibility.

### B8 — Render target lifetime

- **Confirmed (code):** `release_all_targets()` is called only from `dispose`.
  Hidden popovers keep 4 offscreen textures (`bg`, `down1`, `down2`, `up1`).

### B9 — Scale factor

- **Confirmed (code):** capture uses `clutter_actor_get_transformed_extents()` minus `viewport`
  directly as framebuffer pixels; no stage-view scale is applied.

### B10 — Lock screen resync

- **Confirmed (code):** `metadata.json` has `session-modes: ["user", "unlock-dialog"]`;
  `enable()`/`disable()` always call `_syncGtkTheme()`.

### B11 — GTK4 modal dimming

- **Confirmed (code):** `gtk-4.0/gtk.css` applies `rgba(0,0,0,0.42)` to `window.modal, dimming`.
- **Verify:** whether GTK 4.24 / libadwaita 1.10 actually emits `.modal` on the dialog window;
  if yes, the dialog body is darkened instead of only the backdrop.

### B12 — Code structure

- **Confirmed (code):**
  - `liquid-glass-effect.c` (660 lines) mixes capture, cache policy, blur, shader uniforms and lifetime in one `paint()`.
  - `extension.js` (567 lines) mixes window tracking, Shell actors, pointer tracking and GTK theme sync.
  - `_attachToActor()` and `_attachShellActor()` duplicate effect creation/cleanup.
  - `_rebuildWindowEffects()` is never called (dead code).
  - Corner radii are hard-coded per actor (20/24/18/0/16) instead of read from the theme.
  - `diffusion` has no GSettings key (fixed 0.22).

---

## Part B — Target Modular Architecture

Split by responsibility, not one file per window.

```text
native-effect/
├── lg-target.{h,c}        # LgRenderTarget: ensure/release, size tracking, context check
├── lg-capture.{h,c}       # rect computation (window frame vs buffer, scale, viewport),
│                          # clip-aware cached capture, offscreen-FB guard, invalidation
├── lg-blur.{h,c}          # Dual Kawase passes (1/2, 1/4, up 1/2), reusable by any surface
├── lg-shaders.h           # GLSL only (premultiplied output fix)
├── lg-contrast.{h,c}      # unchanged (WCAG math + tests)
└── liquid-glass-effect.{h,c}  # thin ClutterEffect: properties, profile, calls modules
```

New public API (GObject Introspection):
- `liquid_glass_effect_set_profile (self, LiquidGlassProfile)` with
  `WINDOW`, `POPOVER`, `PANEL`, `MODAL`, `OSD`.
- `liquid_glass_effect_invalidate (self)` — drop cached capture (called on show/move/resize).
- `liquid_glass_effect_release_resources (self)` — free render targets (called on hide).

Capture policy (same for every profile, fixes B1/B2):
1. Keep a cached background texture for **all** surfaces (not only windows).
2. Update only the `redraw_clip ∩ capture rect` region from the framebuffer.
3. If the cache is invalid (first paint, moved, resized, shown) **and** the clip does not
   cover the whole capture rect: do not read outside the clip; draw nothing new and call
   `clutter_actor_queue_redraw()` so the next frame repaints the full rect.
4. If the paint framebuffer is not the stage view framebuffer (offscreen redirect),
   skip capture and reuse the last valid blur.

```text
gnome-shell-extension/liquid-glass@liquidglass.local/
├── extension.js           # orchestration only: enable/disable, wiring
└── lib/
    ├── surfaceRegistry.js # single map actor -> {effect, profile, ids}; attach/detach,
    │                      # show/hide/destroy hooks, apply settings to all
    ├── effectFactory.js   # native LiquidGlassEffect or Shell.BlurEffect fallback,
    │                      # settings -> effect mapping, radius from StThemeNode
    ├── shellSurfaces.js   # discovery of Shell actors: panel, menus/BoxPointer,
    │                      # modal dialogs, OSD, switchers, dash, screenshot UI, banners
    ├── windowTracker.js   # Meta.WindowActor eligibility (types, terminal exclusion)
    ├── pointerTracker.js  # Touch Glow via Meta.CursorTracker
    └── gtkThemeSync.js    # GTK CSS copy/backup, skip resync on lock/unlock
```

Note: `lib/` already holds `libliquidglass.so` and the typelib; JS modules go there too
(or into `src/` if mixing turns out confusing — decide in step 3.1).

GTK CSS stays a theme layer only: no attempt to hide compositor bugs with CSS.

---

## Part C — Execution Roadmap (ordered)

Each step: implement → build → test → update this file and `WORK_PROGRESS.md`.
Do not start a step before the previous one passes its acceptance check.

### Step 16.0 — Safety net
- [x] Authorized backup created at `.backups/pre-phase16/`.
- [x] Baseline screenshots recorded in `docs/evidence/2026-12-10/`.

### Step 16.1 — Root cause verification
- [x] Confirmed via GNOME Shell 51.2 `boxpointer.js` and `workspaceSwitcherPopup.js` that `BoxPointer` and `MonitorWorkspaceSwitcherPopup` set `Clutter.OffscreenRedirect.ALWAYS`; `lg-capture.c` updated to capture from `clutter_stage_view_get_framebuffer(view)`.

### Step 16.2 — Native modules
- [x] Extracted `lg-target.{h,c}`, `lg-blur.{h,c}`, and `lg-capture.{h,c}` from `liquid-glass-effect.c`.
- [x] Updated `meson.build` sources; `./native-effect/build.sh` exit 0, 0 warnings, `meson test` 2/2.

### Step 16.3 — Native fixes
- [x] Clip-aware cache for all profiles + `LG_CAPTURE_DEFER` invalid-cache rule (B1, B2).
- [x] Stage-view framebuffer (`view_fb`) capture for offscreen-redirected actors (B1 secondary).
- [x] Premultiplied output in `lg-shaders.h` (B4); verified in `test-gpu-shader.c` edge-alpha check.
- [x] Stage-view scale in capture rect + non-stretching `u_bg_xform` (B9).
- [x] `set_profile`, `invalidate`, `release_resources` API (B8).

### Step 16.4 — Extension modules
- [x] Created `modules/{surfaceRegistry,effectFactory,windowTracker,pointerTracker,gtkThemeSync}.js` (keeping `.so`/`.typelib` isolated in `lib/`).
- [x] Removed `_rebuildWindowEffects()` and duplicated attach/cleanup paths (B12); `node --check` passed on all JS files.

### Step 16.5 — Surface coverage
- [x] `modules/shellSurfaces.js`: modal dialogs via `modalDialogGroup` (B5), Polkit, Run Dialog, App Folder, switchers, OSD, unlock dialog, all panel indicator menus (B6).
- [x] Corner radius resolved from `StThemeNode` (B3).
- [x] Release resources on hide, invalidate on show (B8).
- [x] Skip GTK resync on lock/unlock via `isUnlockDialogMode()` (B10).
- [x] B7 decision: keep GTK popups CSS-backed (`popover_bg_color` 0.74) to avoid tiny tooltip/subsurface artifacts.

### Step 16.6 — CSS alignment
- [x] Split `window.modal` from `dimming` in `gtk-4.0/gtk.css` (B11) and refined `popover_bg_color` to `0.74`.
- [x] Aligned `.popup-menu-boxpointer`, `.datemenu-popover`, and `.modal-dialog` transparency in `stylesheet.css` (B3, B5); `gtk3_parse_errors=0`, `gtk4_parse_errors=0`, `css_geo_check=clean`.

### Step 16.7 — Validation (see Part D) and documentation
- [ ] Run Part D after logout/login, record results with screenshots in `docs/evidence/`.
- [ ] Promote live-verified items in `ROADMAP.md`, `COVERAGE_MATRIX.md`, `KNOWN_ISSUES.md`, `DECISIONS.md`.

---

## Part D — Test Checklist (live session after logout/login)

| # | Test | Pass criteria |
|---|---|---|
| 1 | Open/close Calendar 20× and hover all days | No grey, no smears, wallpaper visible |
| 2 | Open/close notifications with 0 and 3+ notifications | Same as 1 |
| 3 | Alternate QS ↔ DateMenu ↔ panel menus | No stale capture from the previous menu |
| 4 | End Session, Polkit, Run Dialog | Blurred background, uniform dimming, focus ring visible |
| 5 | Disable/enable extension, logout/login | All surfaces reattached, 0 journal errors |
| 6 | Open/close Nautilus secondary windows and file chooser | Effect attached, correct corners |
| 7 | Lock screen / unlock | No GTK CSS rewrite, unlock dialog correct |
| 8 | Change wallpaper / play video behind glass | Blur follows content |
| 9 | Resize/maximize windows | Corners 0 when maximized, no stretching |
| 10 | Visual sweep | No white bands, frozen images or double surfaces |
| 11 | Performance | RSS and CPU within `PHASE13_BASELINE.md` ranges |

Not verifiable by the agent in this environment: live GNOME Shell rendering
(requires the user's session). Each live result must come from user screenshots/recordings.
