# Known Issues & Technical Limitations

## Active Rendering Bugs (Phase 16)

Full catalog, causes and fix steps: [RENDERING_FIX_PLAN.md](RENDERING_FIX_PLAN.md). Summary:

| ID | Surface | Symptom | Status |
|---|---|---|---|
| B1/B2 | DateMenu (Calendar + Notifications) | White smears and uniform frozen grey after interaction (feedback loop on partial redraws) | Fixed & visually verified `[T]` (2026-12-12 screenshot over colorful wallpaper) |
| B3 | DateMenu | Black top corners outside the rounded glass | Fixed & visually verified `[T]` (2026-12-12 screenshot, clean rounded corners) |
| B4 | All glass surfaces | Edge fringe (non-premultiplied shader output) | Implemented & tested in `test-gpu-shader.c` (`lg-shaders.h`) |
| B5/B6 | Shell modal dialogs (End Session, Polkit, Run), App Folder, switchers, OSD, Lock Screen | No native blur, CSS tint only | Implemented (`shellSurfaces.js`) — awaiting live verification |
| B7 | GTK popup windows | Not eligible for compositor effect | Implemented (`POPUP_MENU` / `DROPDOWN_MENU` in `windowTracker.js` + `popover_bg_color` `0.56`) — awaiting live verification |
| B8 | Hidden popovers | GPU render targets never released | Implemented (`release_resources()` on `notify::visible`/`mapped`) — awaiting live verification |
| B9 | HiDPI / fractional scaling | Capture rect ignores scale | Implemented (`clutter_stage_view_get_layout` scale in `lg-capture.c`) — awaiting live verification |
| B10 | Lock / unlock | GTK CSS rewritten every time | Implemented (`isUnlockDialogMode()` guard in `gtkThemeSync.js`) — awaiting live verification |
| B11 | GTK4 modal | `window.modal` shares `dimming` fill | Implemented (`window.modal` split from `dimming` in `gtk-4.0/gtk.css`) — awaiting live verification |
| B12 | Code health | Monolithic files, duplicated logic, dead code | Fixed (modular C + 6 GJS modules, dead `_rebuildWindowEffects` removed) |

## Limitations

1. **Running GTK Apps Do Not Hot-Reload `gtk.css`:**
   - When toggling the extension or `manage-gtk-theme` off/on, the compositor effect (`LiquidGlassEffect` / `Shell.BlurEffect`) updates immediately, but already-running GTK3/GTK4 applications keep their loaded CSS in memory until closed and reopened.

2. **Per-Window Refraction vs. Per-Widget Refraction:**
   - Mutter operates on `MetaWindowActor` (whole windows), not individual GTK widgets inside an app. Optical refraction and chromatic aberration occur along the outer window frame, while internal cards/buttons use GTK CSS styling.

3. **Non-GTK Applications (Firefox, Chromium, Electron, Qt):**
   - `gtk-3.0/gtk.css` and `gtk-4.0/gtk.css` only affect GTK3/GTK4/Libadwaita apps. Non-GTK apps still receive the compositor effect behind their window bounds if their own window background is translucent, but their internal UI remains app-controlled.

4. **Overview Window Clones:**
   - Overview thumbnails (`ClutterClone`) intentionally bypass `LiquidGlassEffect` via `clutter_actor_is_in_clone_paint()` to avoid recursive mirror artifacts.

5. **GNOME Shell Update Check Log:**
   - Because the UUID is local (`liquid-glass@liquidglass.local`), GNOME Shell logs `Error while downloading update for extension liquid-glass@liquidglass.local: (Unexpected response: Not Found)` when checking `extensions.gnome.org`. This is harmless.

6. **Live Visual Audit Pending:**
   - Secondary GTK dialogs (Print, Color, Font, Shortcuts) and partial-blit behavior over video playback still require visual verification on the live GNOME 51.2 session. Shell surfaces (Polkit, `Alt+Tab`, Lock Screen) are tracked as B5/B6 above.

7. **Multi-Monitor `WorkspaceSwitcherPopup` (`shellSurfaces.js`):**
   - `workspaceSwitcherPopup.js` creates one `MonitorWorkspaceSwitcherPopup` per monitor; `shellSurfaces.js` now iterates all `.workspace-switcher` descendants (implemented in Batch 2, awaiting live multi-monitor verification).

8. **GDM Login Screen Greeter (`gdm 51.0`):**
   - Runs `gnome-shell --mode=gdm` in an isolated session where user extensions are not loaded.

9. **GTK `4.24.2` vs. GTK `4.25+` `backdrop-filter`:**
   - GTK `4.25.2` (`gdksurface-wayland.c`) adds CSS `backdrop-filter` backed by `ext-background-effect-v1`, whereas the target system runs GTK `4.24.2`; `gtk-4.0/gtk.css` must not use `backdrop-filter` until the system upgrades to GTK `4.25+`.
