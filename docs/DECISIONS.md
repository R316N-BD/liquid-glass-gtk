# Technical Decisions

## 1. Preserve Native GNOME / Adwaita Geometry
- **Decision:** Do not override `border-radius`, `padding`, `min-width`, `min-height`, or `windowcontrols` geometry in `gtk-3.0/gtk.css` or `gtk-4.0/gtk.css`.
- **Reason:** Overrides broke native GNOME proportions (`pill`, `circular`, `.linked` buttons, and window controls). Visual glass styling is limited to colors, transparency, borders, and transitions.

## 2. Copy GTK CSS Files Instead of Symlinking `~/.config/gtk-*`
- **Decision:** `install.sh` and `extension.js` copy `gtk.css` into `~/.config/gtk-3.0/` and `~/.config/gtk-4.0/` (preserving `.bak` backups) rather than symlinking into `~/Projects/liquid-glass-gtk/`.
- **Reason:** Flatpak sandboxes with `--filesystem=xdg-config/gtk-4.0:ro` cannot resolve symlinks pointing outside `~/.config/gtk-4.0/`.

## 3. Native C + GLSL `ClutterEffect` for Mutter 51
- **Decision:** Implement `LiquidGlassEffect` in C (`native-effect/liquid-glass-effect.c`) exposed via GObject Introspection (`LiquidGlass-1.0.typelib`) instead of pure GJS `Shell.GLSLEffect` or `Shell.BlurEffect` alone.
- **Reason:** In GNOME Shell 51 (`Shell-51` / `Mutter-51`), `Shell.GLSLEffect` was removed, `Clutter.ShaderEffect` does not expose custom GLSL hooks to GJS, and `Shell.BlurEffect` does not blur `MetaWindowActor` application windows.

## 4. Dual Kawase Blur + Partial `redraw_clip` Intersection Blit
- **Decision:** Use 2-level Dual Kawase downsample (`1/2`, `1/4`) + upsample (`1/2`) and update only the `redraw_clip` intersection in the cached `bg` offscreen target.
- **Reason:** Single-pass 9-tap blur produced ghosting/echoes at higher radii; skipping `blit` entirely on partial redraws froze animations behind windows; reading outside `redraw_clip` caused streaking during window drags.

## 5. Window Bounds via `frame_rect` / `buffer_rect` and Clone-Paint Guard
- **Decision:** Restrict drawing to `meta_window_get_frame_rect()` relative to `meta_window_get_buffer_rect()`, and skip `blit` when `clutter_actor_is_in_clone_paint()` is true.
- **Reason:** Prevents the glass shader from rendering into invisible CSD shadow margins and prevents infinite mirror recursion in Overview window clones.

## 6. Atomic Replacement of `.so` / `.typelib`
- **Decision:** `native-effect/build.sh` copies build artifacts to `.tmp` and uses `mv -f`.
- **Reason:** `cp -f` overwrites the inode already `mmap`-ed by a running `gnome-shell`, causing `SIGBUS`/`SIGSEGV` crashes.

## 7. Smoked Translucent Glass for Terminals & Text Editors (Updated 2026-12-12)
- **Decision:** attach `LiquidGlassEffect` (`SurfaceProfile.WINDOW`) to terminal windows as well (removing terminal exclusion from `windowTracker.js`), keep `headerbar` pure transparent glass, and style `textview` / `sourceview` / `vte-terminal` / `terminal-screen` with dark smoked translucent glass `rgba(16, 20, 28, 0.72)` (`alpha < 1.0`) instead of solid opaque `#1e1e24`.
- **Reason:** matches the GNOME Help (`Yelp`) visual pattern requested by the user — preserving crisp text readability over a dark smoked backdrop while retaining real compositor blur behind the pane and pure Liquid Glass on the headerbar without triggering `MetaCullable` opaque culling.

## 8. English Codebase + 20 `gettext` Locales
- **Decision:** Standardize all source comments, CLI output, GSettings schemas, and `prefs.js` source strings in English, with `gettext` (`liquid-glass` domain) compiled to 20 `.mo` locales.
- **Reason:** Allows GNOME to automatically display preferences in the user's regional language while keeping the codebase in English.

## 9. Modular Rendering Architecture (Implemented — live validation pending)
- **Problem:** `liquid-glass-effect.c` (660 lines) and `extension.js` (567 lines) mixed capture, cache policy, blur, shader, lifetime, actor discovery, pointer tracking and GTK sync. A cache change meant for windows (restricting `has_bg_cache` to `META_IS_WINDOW_ACTOR`) broke Shell popovers (B1/B2), and on-demand Shell dialogs were never registered (B5/B6).
- **Alternatives considered:** (1) CSS-only masking — rejected, hides causes; (2) point fixes inside `paint()` — rejected, keeps coupling; (3) native modules only — insufficient for dynamic Shell surfaces; (4) native modules + extension surface registry — chosen, with per-surface profiles.
- **Decision:** split native code into `lg-target.{h,c}`, `lg-capture.{h,c}`, `lg-blur.{h,c}`, `lg-shaders.h`, and `liquid-glass-effect.{h,c}` with `LiquidGlassProfile` (`WINDOW`, `POPOVER`, `PANEL`, `MODAL`, `OSD`); split the extension into `modules/{surfaceRegistry,effectFactory,shellSurfaces,windowTracker,pointerTracker,gtkThemeSync}.js` leaving `lib/` exclusively for `.so`/`.typelib`.
- **Migration & Rollback:** pre-Phase 16 snapshot preserved at `.backups/pre-phase16/`.
- **Details:** [RENDERING_FIX_PLAN.md](RENDERING_FIX_PLAN.md).

## 10. Clip-Aware Background Cache for Every Surface (Implemented — live validation pending)
- **Decision:** extend Decision 4 to all actors (not only windows): never read framebuffer pixels outside `redraw_clip`; when the cache is invalid and the clip does not cover the capture rect, defer via `LG_CAPTURE_DEFER` + `g_idle_add_full` redraw instead of reading stale back-buffer content.
- **Reason:** outside the clip the back buffer holds the previous composed frame (glass + labels), which created a blur feedback loop (B1/B2).

## 11. Stage-View Framebuffer Capture for `OffscreenRedirect.ALWAYS` Actors (Implemented — live validation pending)
- **Decision:** in `lg_capture_background()`, resolve `capture_fb = view_fb ? view_fb : fb` via `clutter_paint_context_get_stage_view()` + `clutter_stage_view_get_framebuffer()`, and compute `view_origin` and `scale_x`/`scale_y` from `clutter_stage_view_get_layout()`, while drawing the final glass quad onto `fb`.
- **Reason:** GNOME Shell 51.2 `Panel` (`panel.js`), `Dash` (`dash.js`), `Dialog._dialog` (`dialog.js` — all `ModalDialog`s), `BoxPointer` (`boxpointer.js`), `MonitorWorkspaceSwitcherPopup` (`workspaceSwitcherPopup.js`), and `overviewControls._searchEntry` (`overviewControls.js`) set `Clutter.OffscreenRedirect.ALWAYS`, so `clutter_paint_context_get_framebuffer()` returns their offscreen FBO rather than the stage background. Capturing from `view_fb` preserves background blur and fade animations simultaneously.

## 12. Shared `CoglPipeline` Templates per `CoglContext` (Implemented — live validation pending)
- **Decision:** build one template `CoglPipeline` per shader role (`s_ds_template`, `s_us_template` in `lg-blur.c` and `s_final_template` in `liquid-glass-effect.c`) keyed by `CoglContext *`, and clone per-effect instances with `cogl_pipeline_copy()`.
- **Reason:** creating fresh `CoglPipeline` + `CoglSnippet` objects per effect instance broke Cogl pipeline ancestry and triggered `Over 50 separate fragment shaders/programs` warnings on Intel HD Graphics 3000 (`PHASE13_BASELINE.md`), especially with expanded Shell surface coverage.

## 13. Native `LiquidGlassEffect` vs. Mutter 51 `ext-background-effect-v1` & GTK 4.25+ `backdrop-filter`
- **Decision:** keep `native-effect/` (`LiquidGlassEffect`) as the primary compositor glass engine; do not add CSS `backdrop-filter` to `gtk-4.0/gtk.css` while the target system runs GTK `4.24.2`; synchronize `meta_compositor_set_background_blur_params()` with `prefs.js` and guard against double-blur when GTK `4.25+` (`gdksurface-wayland.c`) sends `ext-background-effect-v1` blur regions; and treat the GDM greeter (`gdm 51.0` / `gnome-shell --mode=gdm`) as out-of-scope for user extensions.
- **Reason:** Mutter's `meta-background-effect.c` / `ClutterBlurNode` only provides Gaussian blur, saturation, and noise (lacking SDF refraction, chromatic aberration, specular highlights, Touch Glow, and WCAG adaptive contrast), and GTK `4.24.2` does not parse `backdrop-filter` (introduced in GTK `4.25.2`).
