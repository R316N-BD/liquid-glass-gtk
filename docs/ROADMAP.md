# Liquid Glass Coverage Tree & Roadmap

## Status Legend (Multiple Evidence Supported)
- `[I]` Inventoried or discovered, with recorded evidence
- `[x]` Implemented in code (CSS / Extension / Native C)
- `[T]` Visually tested in screenshots or recordings
- `[V]` Validated against objective acceptance criteria
- `[~]` Partially functional
- `[!]` Experimental
- `[D]` Documented architectural decision or hardware constraint
- `[ ]` Pending implementation, test, or validation
- `[-]` Excluded or not applicable

*(Note: an item may carry combined evidence, e.g. `[I][x][T]` = discovered, implemented, and visually tested, still pending `[V]` objective validation.)*

### Status Integrity Rules
- `[I]` requires a recorded discovery artifact or command output.
- `[x]` requires implementation evidence in source code.
- `[T]` requires screenshots or recordings of the actual component.
- `[V]` requires reproducible objective acceptance results.
- Never promote a status automatically from a previous stage.
- Partial coverage must remain `[~]` until all declared subcomponents are covered.

```text
liquid-glass-gtk
├── 00. Runtime Discovery, Component Inventory & Coverage Infrastructure
│   ├── 00.1 System & API Discovery
│   │   ├── [I] System Inventory: GNOME Shell, Mutter, GTK 3, GTK 4, Libadwaita, GLib, GJS, hardware and graphics capabilities
│   │   ├── [I] GNOME Extension Inventory: enabled, disabled, initialized and system extensions
│   │   ├── [I] GTK 3 API Inventory: GIR, GObject classes, interfaces, enums, flags and functions (docs/API_INVENTORY.md)
│   │   ├── [I] GTK 4 API Inventory: independent GJS introspection using Gtk namespace version 4.0 (docs/API_INVENTORY.md)
│   │   ├── [I] Libadwaita API Inventory: independent GJS process with Gtk 4.0 and Adw 1 (docs/API_INVENTORY.md)
│   │   └── [I] Cross-reference API availability against minimum supported toolkit versions (docs/API_INVENTORY.md)
│   ├── 00.2 GNOME Shell Resource Discovery
│   │   ├── [I] Identify installed GNOME Shell GResources
│   │   ├── [I] Extract and inspect gnome-shell-theme.gresource (docs/SHELL_RESOURCES_INVENTORY.md)
│   │   ├── [~] Extract and inspect CSS, SVG, UI, JS and other relevant resources (4 CSS + 4 SVGs from gnome-shell-theme.gresource inspected; remaining GResources listed in docs/SHELL_RESOURCES_INVENTORY.md, JS/UI/icon content inspection pending)
│   │   ├── [~] Identify Shell St widgets, Clutter actors, CSS nodes and internal surfaces (CSS nodes & extension-hooked actors mapped in docs/SHELL_RESOURCES_INVENTORY.md; live runtime actor tree pending)
│   │   └── [I] Map original GNOME styles and visual behavior before applying Liquid Glass (docs/SHELL_RESOURCES_INVENTORY.md)
│   ├── 00.3 Runtime Component Discovery
│   │   ├── [ ] Inspect GTK 3 widget trees using GTK Inspector
│   │   ├── [ ] Inspect GTK 4 widget trees using GTK Inspector
│   │   ├── [ ] Inspect Libadwaita component hierarchies and responsive layouts
│   │   ├── [ ] Identify instantiated widgets, CSS nodes and runtime states
│   │   ├── [ ] Identify custom widgets, Cairo drawing and GPU-rendered content
│   │   ├── [ ] Identify popup, transient, modal and overlay surfaces
│   │   └── [ ] Record visual evidence for representative components and states
│   ├── 00.4 GNOME Shell, Mutter & XDG Portal Discovery
│   │   ├── [I] Identify active GNOME Shell, Mutter and XDG Portal services
│   │   ├── [ ] Inspect Shell runtime actors and component hierarchies
│   │   ├── [I] Identify the actual rendering owner of each system surface (docs/SHELL_RESOURCES_INVENTORY.md)
│   │   ├── [I] Distinguish portal API integration, portal backend and presented window appearance (docs/SHELL_RESOURCES_INVENTORY.md, docs/COVERAGE_MATRIX.md)
│   │   ├── [I] Identify extension-accessible capabilities versus Mutter-internal capabilities (docs/SHELL_RESOURCES_INVENTORY.md)
│   │   ├── [I] Mutter 51 graphical pipeline inventory (/home/john/gnome/mutter + /usr/include/mutter-51) & full GNOME 51 source stack (/home/john/gnome/: mutter 51.1, gnome-shell 51.1, gtk 4.25.2 vs installed 4.24.2, libadwaita 1.11.alpha vs installed 1.10.0, gdm 51.0): Cogl/Clutter paint nodes (ClutterBlurNode, ClutterStageView), MetaWindowGroup/MetaWindowActor/MetaSurfaceActor, MetaCullable (opaque_region culling), MetaBackgroundContent, and native ext-background-effect-v1 + meta_compositor_set_background_blur_params()
│   │   └── [I] Record surfaces that cannot be modified by the extension (docs/SHELL_RESOURCES_INVENTORY.md)
│   ├── 00.5 Component Coverage Classification
│   │   └── [D] Track 6 stages per component (API Available is a prerequisite only, never counted as visual coverage): 1. API Available -> 2. Runtime Instantiated -> 3. Surface Identified -> 4. Effect Implemented -> 5. Visually Tested -> 6. Objectively Validated
│   └── 00.6 Discovery Artifacts
│       ├── [x] docs/COVERAGE_MATRIX.md (component × effect × state matrix)
│       ├── [I] GTK 3 / GTK 4 / Libadwaita API inventory artifact (docs/API_INVENTORY.md)
│       ├── [I] GNOME Shell resource and surface inventory artifact (docs/SHELL_RESOURCES_INVENTORY.md)
│       ├── [ ] Runtime widget and CSS node inventory artifact
│       └── [I] XDG Portal surface, rendering owner, capability boundary & exclusion registers (docs/SHELL_RESOURCES_INVENTORY.md, docs/COVERAGE_MATRIX.md)
│
├── 01. GTK 3 (gtk-3.0/gtk.css, gtk-dark.css)
│   ├── Windows & Dialogs
│   │   ├── [x] GtkWindow / GtkApplicationWindow / CSD / GtkHeaderBar / TitleBar
│   │   ├── [x] GtkDialog / GtkMessageDialog / GtkAssistant
│   │   ├── [x] GtkAboutDialog (inherits dialog + headerbar)
│   │   ├── [x] GtkFileChooserDialog / GtkFileChooserWidget / GtkFileChooserButton / filechooser / pathbar
│   │   ├── [x] GtkColorChooserDialog / GtkColorChooserWidget / GtkFontChooserDialog / GtkFontChooserWidget
│   │   ├── [x] GtkAppChooserDialog / GtkAppChooserWidget / GtkRecentChooserDialog
│   │   ├── [x] GtkPrintUnixDialog / GtkPageSetupUnixDialog / GtkShortcutsWindow / .keycap
│   │   └── [ ] Window State Coverage: Focused/Unfocused, Active/Inactive, Maximized/Unmaximized, Fullscreen/Windowed, Modal/Non-modal, Transient/Parent
│   ├── Menus, Popovers & Popup Surfaces
│   │   ├── [x] GtkPopover / GtkMenu / GtkMenuItem / GtkCheckMenuItem / GtkRadioMenuItem / GtkSeparatorMenuItem / GtkTooltip
│   │   ├── [~] GtkMenuBar / GtkToolbar / GtkPopoverMenuBar (no dedicated selector; inherits background)
│   │   ├── [x] GtkComboBox / GtkSearchBar / GtkActionBar / GtkInfoBar
│   │   └── [ ] Popup & Transient Surfaces: nested popovers, context menus, detached popovers, tooltip positioning, drag previews, popup stacking
│   ├── Controls, Fields & Widget States
│   │   ├── [x] GtkButton / GtkToggleButton / GtkCheckButton / GtkRadioButton / GtkSwitch
│   │   ├── [x] GtkEntry (including password visibility=false mode) / GtkSearchEntry / GtkSpinButton
│   │   ├── [x] GtkScale / GtkLevelBar / GtkProgressBar / GtkSpinner / GtkCalendar / GtkStatusbar
│   │   └── [x][T] Widget State Coverage: :hover, :active, :focus, :disabled, :checked, :selected, :indeterminate, :backdrop, :drop(active) (CSS rules in gtk-3.0/gtk.css; visually tested via tests/phase08-gtk3-test.js in 09-07-03.mp4 + high-contrast in 08-29-02.mp4)
│   ├── Containers, Views & Additional Components
│   │   ├── [x] GtkScrolledWindow / GtkViewport / GtkScrollbar / GtkNotebook / GtkTreeView / GtkIconView / GtkTextView / GtkListBoxRow
│   │   ├── [~] GtkFrame / GtkExpander / GtkPaned / GtkFlowBox / GtkStack / GtkStackSwitcher / GtkAspectFrame
│   │   ├── [-] GtkOverlay (structural container; glass effects applied to eligible child surfaces)
│   │   └── [ ] Additional: GtkRevealer, GtkDragIcon / drag feedback
│   ├── Exclusions
│   │   └── [-] Terminal windows (kept opaque #1e1e24 for text readability)
│   └── Component Runtime & Rendering Verification (static CSS audited in docs/GTK_COVERAGE_AUDIT.md)
│       ├── [ ] Verify actual widget instantiation independently from GIR/API availability
│       ├── [ ] Inspect widget hierarchy, CSS node hierarchy, actual visual surface & rendering owner
│       ├── [~] Inspect inherited CSS vs dedicated styling; verify normal, hover, focus, active, disabled & selected states (static CSS & state gaps audited in docs/GTK_COVERAGE_AUDIT.md; live verification pending)
│       ├── [ ] Identify custom rendering (Cairo/GSK/OpenGL/app drawing) & verify popup/modal/transient/overlay behavior
│       └── [ ] Record implementation, visual testing & objective validation separately in docs/COVERAGE_MATRIX.md
│
├── 02. GTK 4 (gtk-4.0/gtk.css — installed: 4.24.2)
│   ├── Windows & Dialogs
│   │   ├── [T] GtkWindow / GtkApplicationWindow / CSD / GtkHeaderBar
│   │   ├── [x] window.modal / dimming / GtkDialog (deprecated >= 4.10) / GtkAlertDialog (GTK 4.10+)
│   │   ├── [x] GtkAboutDialog (GTK 4 API; verify version-specific layout) / GtkAssistant / GtkAppChooserDialog (legacy)
│   │   ├── [T] GtkFileDialog (modern GTK 4.10+ async API) / filechooser / pathbar
│   │   ├── [~] GtkFileChooserDialog (legacy GTK 4 API; separate from GtkFileDialog and portal)
│   │   ├── [x] GtkColorDialog / GtkColorDialogButton / GtkFontDialog / GtkFontDialogButton / GtkPrintDialog / GtkShortcutsWindow / .keycap
│   │   └── [ ] Window State Coverage: Focused/Unfocused, Active/Inactive, Maximized/Unmaximized, Fullscreen/Windowed, Modal/Non-modal, Transient/Parent
│   ├── Menus, Popovers & Popup Surfaces
│   │   ├── [x] GtkPopover / GtkPopoverMenu / GtkTooltip / GtkEmojiChooser
│   │   ├── [x][T] GtkPopoverMenuBar / GtkDropDown / GtkMenuButton (dedicated dropdown/menubar rules + button/popover in gtk-4.0/gtk.css; visually tested via tests/phase08-gtk4-test.js)
│   │   ├── [x] GtkSearchBar / GtkActionBar
│   │   └── [ ] Popup & Transient Surfaces: nested popovers, context menus, detached popovers, tooltip positioning, drag previews, popup stacking
│   ├── Controls, Fields & Widget States
│   │   ├── [T] GtkButton / GtkSwitch / GtkScale
│   │   ├── [x] GtkToggleButton / GtkLinkButton / GtkCheckButton / GtkRadioButton
│   │   ├── [x] GtkEntry / GtkPasswordEntry / GtkSearchEntry / GtkSpinButton
│   │   ├── [x] GtkLevelBar / GtkProgressBar / GtkSpinner / GtkCalendar
│   │   ├── [~] GtkPicture / GtkVideo / GtkMediaControls (inherits transparent container)
│   │   └── [x][T] Widget State Coverage: :hover, :active, :focus, :disabled, :checked, :selected, :indeterminate, :backdrop, :drop(active) (CSS rules in gtk-4.0/gtk.css; visually tested via tests/phase08-gtk4-test.js in 08-24-45/08-51-32/09-07-03.mp4 + high-contrast in 08-29-02.mp4)
│   ├── Containers, Views & State Models
│   │   ├── [x] GtkScrolledWindow / GtkViewport / GtkScrollbar
│   │   ├── [T] GtkListView / GtkGridView / GtkListBoxRow
│   │   ├── [x] GtkColumnView (columnview, header buttons) / GtkTextView
│   │   ├── [~] GtkListItem / GtkTreeExpander / GtkFrame / GtkExpander / GtkPaned / GtkFlowBox / GtkStack / GtkStackSwitcher
│   │   └── [ ] Additional Components & Selection Models (models affect visual state): GtkCenterBox, GtkTreeListModel, GtkSingleSelection, GtkMultiSelection, GtkNoSelection, GtkColumnView row selection, GtkDragIcon
│   ├── Structural Containers (indirect glass via children)
│   │   ├── [-] GtkBox / GtkGrid / GtkRevealer
│   │   └── [-] GtkOverlay (structural container; glass effects applied to eligible child surfaces)
│   ├── Custom Drawing Areas
│   │   └── [-] GtkDrawingArea (app-drawn content)
│   ├── Non-Visual Controllers / Interfaces & Portals
│   │   ├── [-] GtkShortcutController / GtkDragSource / GtkDropTarget / GtkEditable
│   │   └── [~] GtkFileChooserNative (portal delegation when available; fallback behavior requires runtime verification)
│   ├── Exclusions
│   │   └── [-] Terminal windows (kept opaque #1e1e24 for text readability)
│   └── Component Runtime & Rendering Verification (static CSS audited in docs/GTK_COVERAGE_AUDIT.md)
│       ├── [ ] Verify actual widget instantiation independently from GIR/API availability
│       ├── [ ] Inspect widget hierarchy, CSS node hierarchy, actual visual surface & rendering owner
│       ├── [~] Inspect inherited CSS vs dedicated styling; verify normal, hover, focus, active, disabled & selected states (static CSS & state gaps audited in docs/GTK_COVERAGE_AUDIT.md; live verification pending)
│       ├── [ ] Identify custom rendering (Cairo/GSK/OpenGL/app drawing) & verify popup/modal/transient/overlay behavior
│       └── [ ] Record implementation, visual testing & objective validation separately in docs/COVERAGE_MATRIX.md
│
├── 03. Libadwaita (gtk-4.0/gtk.css — installed: 1.10.0)
│   ├── Windows, Dialogs & Sheets
│   │   ├── [T] AdwWindow / AdwApplicationWindow / AdwPreferencesWindow / AdwPreferencesDialog
│   │   ├── [x] AdwDialog / AdwAlertDialog / AdwMessageDialog / sheet
│   │   ├── [~] AdwBottomSheet (1.6+) / AdwAboutWindow / AdwAboutDialog (1.5+) / AdwShortcutsDialog (1.8+) (respect min supported Libadwaita version)
│   │   └── [x] AdwBanner / AdwToast
│   ├── Navigation, Responsive Components & Layout
│   │   ├── [T] AdwHeaderBar / AdwToolbarView / AdwNavigationView / AdwNavigationSplitView / AdwOverlaySplitView
│   │   ├── [x] AdwTabBar / AdwTabView / AdwTabOverview / AdwStatusPage / AdwCarousel / AdwViewSwitcher
│   │   ├── [ ] Additional Navigation & Visual Components: AdwFlap, AdwClamp, AdwClampScrollable, AdwViewStack, AdwViewSwitcherBar, AdwViewSwitcherTitle, AdwAvatar, AdwBadge, AdwToastOverlay, AdwWindowTitle, AdwCarouselIndicatorDots, AdwCarouselIndicatorLines
│   │   ├── [ ] Responsive Behavior: narrow layout, wide layout, breakpoint transitions, sidebar collapse/expand, navigation transitions
│   │   └── [-] AdwBreakpoint / AdwBreakpointBin (responsive layout logic / structural bin)
│   ├── Preferences Rows & Cards
│   │   ├── [T] AdwPreferencesPage / AdwPreferencesGroup (.card, list.boxed-list)
│   │   ├── [T] AdwActionRow / AdwSwitchRow / AdwSpinRow
│   │   └── [x] AdwEntryRow / AdwPasswordEntryRow / AdwComboRow / AdwExpanderRow / AdwButtonRow (covered via row/entry/button)
│   ├── Libadwaita 1.5–1.10 Token & Widget Gaps (audited against /home/john/gnome/libadwaita/src/stylesheet/)
│   │   ├── [x] Missing @define-color tokens in gtk-4.0/gtk.css: @secondary_sidebar_*, @thumbnail_*, @destructive_*, @success/@warning/@error_*, @headerbar_shade_color, @headerbar_darker_shade_color, @sidebar_shade_color
│   │   └── [x] Missing Libadwaita 1.5–1.10 selectors in gtk-4.0/gtk.css: floating-sheet, dialog-host > dialog.{background,view,osd}, bottom-sheet / dialog.bottom-sheet, toggle-group / inline-view-switcher > toggle-group, dialog.shortcuts / shortcut-label, .osd, button.destructive-action
│   └── Component Runtime & Rendering Verification (static CSS audited in docs/GTK_COVERAGE_AUDIT.md)
│       ├── [ ] Verify actual widget instantiation independently from GIR/API availability
│       ├── [ ] Inspect widget hierarchy, CSS node hierarchy, actual visual surface & rendering owner
│       ├── [~] Inspect inherited CSS vs dedicated styling; verify normal, hover, focus, active, disabled & selected states (static CSS & state gaps audited in docs/GTK_COVERAGE_AUDIT.md; live verification pending)
│       ├── [ ] Identify custom rendering (Cairo/GSK/OpenGL/app drawing) & verify popup/modal/transient/overlay behavior
│       └── [ ] Record implementation, visual testing & objective validation separately in docs/COVERAGE_MATRIX.md
│
├── 04. GNOME Shell 51+ (stylesheet.css, extension.js, metadata.json)
│   ├── Top Bar & Menus
│   │   ├── [T] Top Bar / Activities (#panel) + LiquidGlassEffect (Shell.BlurEffect fallback)
│   │   ├── [T] Quick Settings (.quick-settings, .quick-toggle, .quick-toggle-menu, .quick-slider)
│   │   └── [x][T] Calendar & Notifications (#calendarArea, .calendar-*, .datemenu-*, .world-clocks-button, .weather-button, .events-button, .message-list, .message, .notification-banner — Phase 16 B1–B3 fixed & visually verified 2026-12-12)
│   ├── Overview, Dock & System Overlays
│   │   ├── [T] Dash (#dash .dash-background) + Shell.BlurEffect
│   │   ├── [T] App Grid, Search & Folders (.app-folder, .search-entry, _appDisplay)
│   │   ├── [~] Window Switcher (Alt+Tab .switcher-list) & Workspace Switcher (.workspace-switcher) — CSS only, no native glass (Phase 16 B6)
│   │   ├── [~] Screenshot UI (.screenshot-ui-panel) native glass; OSD (.osd-window) & Modal Dialog (.modal-dialog) CSS only, no blur (Phase 16 B5/B6)
│   │   ├── [x] Run Dialog (.run-dialog) & Looking Glass (#LookingGlassDialog)
│   │   ├── [~] Lock Screen (.unlock-dialog + session-modes: ["user", "unlock-dialog"]) — CSS only; lock/unlock rewrites GTK CSS (Phase 16 B6/B10)
│   │   ├── [x] Fix multi-monitor WorkspaceSwitcherPopup in shellSurfaces.js (workspaceSwitcherPopup.js creates one MonitorWorkspaceSwitcherPopup per monitor; iterates all .workspace-switcher descendants)
│   │   └── [x] Residual Shell 51 surfaces (audited against /home/john/gnome/gnome-shell/js/ui/): #LookingGlassDialog native effect, OsdMonitorLabeler (.osd-monitor-label), PadOsd (.pad-osd-window), Keyboard/OSK (#keyboard), WorkspaceThumbnails (.workspace-thumbnails), and CSS legibility for IbusCandidatePopup (.candidate-popup-content)
│   ├── Live Visual Check Pending
│   │   └── [ ] Calendar/Notifications reload, Alt+Tab, Lock Screen, Screenshot UI, Run Dialog
│   └── GNOME Shell Runtime & Resource Discovery
│       ├── [I] Extract gnome-shell-theme.gresource & inspect CSS stylesheets (docs/SHELL_RESOURCES_INVENTORY.md; other Shell GResources listed, content inspection pending)
│       ├── [ ] Inventory Shell St widgets, Clutter actors, runtime CSS nodes & internal hierarchies (Panel, Quick Settings, Calendar, Notifications)
│       ├── [ ] Inspect Overview, App Grid, Search, Dash, Workspace Switcher, Lock Screen, OSD, Screenshot UI & modal surfaces
│       ├── [ ] Identify original GNOME blur, shadows, opacity, transitions & state indicators; map each surface to extension-accessible APIs
│       └── [ ] Verify original behavior preservation & record screenshots for representative runtime states
│
├── 05. Mutter, Native Shader & System (native-effect/, extension.js, install.sh)
│   ├── Native Shader Module (liquid-glass-effect.c — experimental C engine)
│   │   ├── [!] Dual Kawase Blur (1/2 & 1/4 offscreen targets)
│   │   ├── [!] Rounded-SDF edge refraction, prismatic chromatic aberration, 45° diagonal specular, Touch Glow
│   │   ├── [T] frame_rect vs buffer_rect bounds (no bleeding into CSD shadow margins)
│   │   ├── [x] Partial redraw_clip intersection blit (keeps animations/videos behind glass fluid)
│   │   └── [x] Atomic .so/.typelib replacement in build.sh
│   ├── GPU Resource Lifecycle & Recovery
│   │   ├── [ ] Texture allocation/release, CoglPipeline lifecycle, RenderTarget recreation
│   │   ├── [ ] Shader compilation failure handling, GPU context loss/recreation, resize resource management
│   │   └── [ ] Cache eviction, resource recovery, and graceful software/native fallback
│   ├── GNOME Shell Integration, Portals & Packaging
│   │   ├── [x] Active integration via GIRepository (LiquidGlass 1.0) with automatic Shell.BlurEffect fallback
│   │   ├── [x] Terminal exclusion & automatic GTK CSS sync on enable/disable
│   │   ├── [~] XDG Desktop Portals (distinguish portal integration vs GTK backend vs presented window appearance)
│   │   ├── [T] Flatpak CSS copy & overrides (install.sh / uninstall.sh)
│   │   └── [T] Live Preferences UI (prefs.js) in English + 20 gettext translations
│   ├── Not Applicable / Excluded
│   │   ├── [-] Overview window clones (clutter_actor_is_in_clone_paint skipped to avoid mirror tunnel)
│   │   ├── [-] Server-side decorations (SSD), Resize Handles, org.freedesktop.portal.Settings (DBus), IBus/Fcitx popups
│   │   ├── [-] Non-GTK app interiors (Firefox, Chromium, Electron, Qt)
│   │   └── [-] GDM Login Screen Greeter in user extension (gdm 51.0 runs gnome-shell --mode=gdm without user extensions — tracked separately as independent module gdm-glass/ in Phase 18)
│   ├── Rendering Ownership & Mutter Capability Boundary
│   │   ├── [I] Map each effect to its actual rendering owner (GTK CSS, GTK/GSK, Libadwaita, GJS, GNOME Shell, C/Cogl, or Mutter — docs/SHELL_NATIVE_AUDIT.md, docs/SHELL_RESOURCES_INVENTORY.md)
│   │   ├── [I] Distinguish extension-level integration from compositor-level implementation; classify Mutter interfaces (docs/SHELL_NATIVE_AUDIT.md, docs/SHELL_RESOURCES_INVENTORY.md)
│   │   ├── [~] Verify Cogl/OpenGL pipeline compatibility with GNOME Shell 51, shared render targets, lifecycle, clipping, occlusion & damage tracking (static C/Cogl & OpenGL 3.3 verified in docs/SHELL_NATIVE_AUDIT.md & docs/PHASE13_BASELINE.md; context-loss & shared pool pending)
│   │   └── [I] Document required Mutter-level changes separately from extension functionality (docs/SHELL_NATIVE_AUDIT.md, docs/SHELL_RESOURCES_INVENTORY.md)
│   └── Mutter 51 Native Compositor Findings (/home/john/gnome/mutter)
│       ├── [I][D] Native meta-background-effect.c / ClutterBlurNode provides Gaussian blur + saturation + noise only (no SDF refraction, CA, specular, Touch Glow, or WCAG contrast) — keep native-effect/ LiquidGlassEffect as primary engine
│       ├── [I][D] GTK 4.25+ backdrop-filter (gdksurface-wayland.c -> ext-background-effect-v1): do NOT use backdrop-filter in gtk-4.0/gtk.css while target OS runs GTK 4.24.2; reconcile when GTK 4.25+ arrives
│       ├── [x] Sync meta_compositor_set_background_blur_params(blur_radius, saturation, noise) from extension.js with prefs.js sliders so Wayland apps using ext-background-effect-v1 align with Liquid Glass (public API verified in /usr/include/mutter-51/meta/compositor.h; saved/restored on enable/disable)
│       ├── [ ] Evaluate meta-background-effect.c capture/clipping techniques for lg-capture.c: ceil(radius * 2) sample padding on partial redraw_clip, 2D transform scale, and ClutterClone handling
│       ├── [I] MetaCullable (meta-surface-actor.c subtract_opaque_region): keep GTK 3/4 glass backgrounds at alpha < 1.0 so Mutter does not cull the backdrop behind translucent windows
│       └── [I] MetaBackgroundContent (set_gradient, set_vignette, set_rounded_clip_radius): available for Overview wallpaper backdrop polish in modules/shellSurfaces.js
│
├── 06. Adaptive Transparency, WCAG Legibility, Accessibility & Surface Privacy (Infrastructure & Engine)
│   ├── Architecture & Optimization Policy (GPU-First, i5-2500K / HD 3000 Safe)
│   │   ├── [D] GPU-first pipeline: keep Dual Kawase Blur, SDF refraction, CA, specular, and Touch Glow on GPU
│   │   ├── [D] Hardware rule: never require AVX2 or Vulkan (target i5-2500K has SSE4.1/AVX, Intel HD 3000)
│   │   ├── [D] SIMD policy: SSE4.1 only via runtime dispatch + scalar fallback; never do synchronous full-frame GPU->CPU readback
│   │   └── [ ] Benchmark policy: record before/after CPU, GPU, RAM, and frame-time measurements per optimization
│   ├── Phase 6.1 — Visual Test Matrix & Automated Contrast Regression Baseline (Recommended First)
│   │   ├── [ ] Build visual test checklist across key dialogs and record baseline FPS/CPU/GPU
│   │   └── [ ] Add automated contrast & visual regression checks before expanding adaptive effects
│   ├── Phase 6.2 — Touch Glow Repaint Optimization
│   │   ├── [x] Skip motion-event set_pointer() / queue_repaint when touch-glow <= 0.001 (reset hover cleanly when disabled)
│   │   └── [T] Visually verify pointer state and measure CPU/GPU delta on live session (Touch Glow via Meta.CursorTracker position-invalidated + drag cache fix confirmed working by user after logout/login; CPU/GPU delta pending)
│   ├── Phase 6.3 — Local Background Luminance & WCAG Contrast (GPU)
│   │   ├── [x] Background capture + 1/2 & 1/4 Dual Kawase blur + partial redraw_clip cache (base ready)
│   │   ├── [x] Linearize sRGB -> linear RGB and compute relative luminance (L = 0.2126*R_lin + 0.7152*G_lin + 0.0722*B_lin) (GLSL + lg-contrast.c + test-contrast.c)
│   │   ├── [~] Sample local regions with conservative worst-case metric (4-tap neighborhood + local blend in final_pipeline; denser pattern comparison pending)
│   │   └── [x] Compute WCAG contrast CR = (L_lighter + 0.05) / (L_darker + 0.05) over the final composed glass surface (WCAG 1.4.3: >= 4.5:1 normal text, >= 3.0:1 large text; WCAG 1.4.11: >= 3.0:1 for visual information required to identify UI components and their states, subject to WCAG exceptions)
│   ├── Phase 6.4 — Surface Contrast Resolver, Adaptive Glass Overlay & CPU/GTK Integration
│   │   ├── [~] Pipeline: Backdrop Capture -> Local Luminance Analysis -> Surface Contrast Resolver -> GPU (Adaptive Glass Overlay) + GTK/GJS (Text & Element Styling) -> WCAG Verification (GPU math + C resolver implemented, neutral by default until GPU validation)
│   │   ├── [x] Surface Contrast Resolver: determine required contrast protection using local background luminance, glass composition, foreground style metadata & conservative per-region estimates (1. keep transparency if passing -> 2. adjust local tint -> 3. reinforce local surface -> 4. solid fallback only if required)
│   │   ├── [x] Separate background analysis from foreground styling; do not assume shader access to final GTK-drawn text colors & avoid synchronous full-frame GPU->CPU readback
│   │   ├── [x][T] GPU side: adapt glass overlay, tint & opacity per local background analysis (uniforms u_adaptive, u_fg_luma, u_min_contrast verified on Intel HD 3000 OpenGL 3.3 / GLSL 3.30 via test-gpu-shader.c and visually tested at 0.50/1.00 on white & dark backgrounds; default adaptive-contrast=0.0 preserved)
│   │   ├── [~] GTK/GJS side: adapt text, icons & interactive element styles using resolver output; verify composed output via screenshots & objective contrast checks (gschema adaptive-contrast, prefs.js slider, extension.js uniform sync wired; live visual checks pending)
│   │   └── [ ] Evaluate SSE4.1 CPU analyzer (runtime dispatch + scalar fallback) only if profiling proves a CPU bottleneck
│   ├── Phase 6.5 — Full Accessibility Support
│   │   ├── [x][T] High Contrast Theme (org.gnome.desktop.a11y.interface high-contrast — GSettings cycle verified: false/LiquidGlass -> true/Adwaita -> false/LiquidGlass with extension ACTIVE; GTK window visual appearance & [V] pending)
│   │   ├── [x] Reduced Motion & GNOME animations toggle (org.gnome.desktop.interface enable-animations — tracked in extension.js to disable Touch Glow animations)
│   │   ├── [x] Reduced Transparency (dedicated reduced-transparency gschema key + prefs.js switch + effectFactory.js high-contrast calm glass mode)
│   │   ├── [ ] Keyboard Navigation, Focus Visibility, Screen Reader Compatibility, Text Scaling, Large Fonts
│   │   ├── [ ] Color-independent State Indicators & Accessibility State Changes
│   │   └── [~] Expose accessibility & adaptive contrast controls in prefs.js + 20 gettext locales (adaptive-contrast slider + pt_BR translation compiled; remaining 19 .po strings & live UI check pending)
│   ├── Phase 6.6 — Visual Acceptance Testing
│   │   └── [~] Measure per-region legibility (worst-case local text/icon regions, not global average) across white, black, high-contrast colorful wallpapers, and video playback (GdkPixbuf WCAG CR measured: white@1.00=11.01:1, dark=19.36:1, colorful yellow-fish@0.00=2.03:1 / @0.50=3.91:1 / @1.00=7.99:1 [sec~4.87:1] while blue region stays 8.29:1; video playback & ghosting check pending)
│   └── Phase 6.7 — Surface Privacy & Security
│       ├── [ ] Protected Surface Handling, Sensitive Dialog Handling, Password Entry Preservation
│       └── [ ] Screen Capture Restrictions, Protected Content Exclusion, No Cross-Surface Content Leakage
│
├── 07. Soft Light Glass & Organic Diffusion (Implemented GPU Shader — Live Visual Check Pending)
│   ├── [x] Distinguish light diffusion pass from Gaussian/Dual Kawase blur (lg_soft_light_diffusion samples 1/4 target cogl_sampler1 separately from 1/2 blur cogl_sampler0)
│   ├── [x] Define diffusion quality criteria separately from blur (smooth color-transition damping, zero harsh glare/clipping; verified in test-gpu-shader.c on Intel HD 3000)
│   ├── [x][T] Controlled organic gradients & per-region diffusion intensity while preserving recognizable background shapes (diagonal smoothstep veil + u_diffusion=0.22f default visually verified across overlapping glass windows in live recording)
│   └── [x] Hardware guard: reuse Dual Kawase 1/2 & 1/4 targets (down2.tex bound as cogl_sampler1, zero extra FBOs, safe for i5-2500K / Intel HD 3000)
│
├── 08. Adaptive Text & Element Legibility (Visually Tested [T] — WCAG [V] Pending)
│   ├── Scope: applies the Phase 06 Surface Contrast Resolver to actual UI elements and states
│   ├── [x] Localized contrast analysis behind text/icon regions (GPU final_pipeline regional sampling + adaptive scrim)
│   ├── [x][T] Individual protection rules: normal text including secondary body text (>= 4.5:1), large titles (>= 3.0:1), and visual information required to identify UI components and their states (>= 3.0:1 per WCAG 1.4.11, subject to WCAG exceptions) (secondary/dim opacity raised to 0.88 + focus/disabled/indeterminate/drop/notebook rules fixed and visually tested in GTK 3/4 controlled apps; objective WCAG [V] measurement pending)
│   ├── [ ] Typographic scaling support (Text Scaling & Large Fonts legibility preservation)
│   ├── [ ] Adaptive glass tinting & GTK/Libadwaita text color integration (only update when background changes significantly)
│   └── [ ] WCAG AA verification across extreme light, dark, and colorful backgrounds
│
├── 09. Spatial Depth & Layer Composition (Shell Visually Tested [T] — GTK Modals/Transitions Pending)
│   ├── [x][T] Depth hierarchy, compositing order, and z-order stacking across windows, popovers, panels, and dialogs (4-tier elevation hierarchy implemented; Quick Settings over app, Dash, and DateMenu/Notifications over Overview visually tested)
│   ├── [x][T] Spatially separated cards (GTK .card / list.boxed-list, Shell .message / .calendar / DateMenu cards with Level 1 shadow + top rim light visually tested)
│   ├── [x][T] Depth-consistent shadows, occlusion, and lighting across overlapping layers (Level 1 cards over Level 2 .popup-menu-content / #dash over background/Overview visually tested; GTK modal/popover live check pending)
│   ├── [~] Visual notification stacking & expandable/collapsed pile separation (.message-notification-group.collapsed .message elevation added; single notification verified, multi-notification collapsed pile pending)
│   └── [x] Smooth layer transitions on open/close/focus changes (targeted cubic-bezier transitions on headerbar/:backdrop, popover, card, modal, message; zero transition: all)
│
├── 10. Adaptive Layout & Content Composition (Pending)
│   ├── [ ] Responsive component sizing and spacing adaptation to available space
│   ├── [ ] Responsive typographic hierarchy (titles, primary text, secondary info)
│   ├── [ ] Multi-resolution, multi-monitor, and fractional scaling composition rules
│   └── [ ] Dynamic notification/widget compact vs. expanded layout adaptation
│
├── 11. Cross-Component Visual Coverage & Automated Regression Testing
│   ├── Cross-Component Visual States
│   │   ├── [ ] Focus States, Keyboard Navigation & Disabled/Insensitive States
│   │   ├── [T] Hover / Active / Pressed States & Fullscreen / Maximized Windows
│   │   ├── [ ] Selection & Multi-Selection, Drag & Drop Feedback, Context Menus, Nested Popovers, Tooltips
│   │   ├── [ ] Loading & Progress States, Empty States, Error & Warning States
│   │   ├── [ ] Multi-Monitor, Fractional Scaling, Light/Dark/High Contrast, Reduced Motion, Dynamic Content & Video Playback
│   ├── Automated Visual & Functional Test Suites
│   │   ├── [ ] GTK 3, GTK 4, Libadwaita, and GNOME Shell surface test suites
│   │   ├── [ ] Screenshot Regression & Pixel Difference Analysis (light, dark, colorful, image, and video backgrounds)
│   │   ├── [ ] Contrast Regression, Shader Regression & Animation Regression checks
│   │   └── [ ] Resource Leak Tests & Long-Running Stability Tests
│   ├── Objective Effect Acceptance Criteria
│   │   ├── [ ] Gaussian Blur: visual quality, temporal stability, and measured GPU cost
│   │   ├── [ ] Refraction: accurate edge distortion without border artifacts or bleeding
│   │   ├── [ ] Chromatic Aberration: controlled RGB channel separation
│   │   ├── [ ] Specular: edge highlight illumination without excessive clipping
│   │   ├── [ ] Touch Glow: pointer-responsive illumination without unnecessary repaints
│   │   ├── [ ] Adaptive Transparency: per-region measured WCAG contrast
│   │   ├── [ ] Spatial Depth: consistent visual hierarchy across stacked surfaces
│   │   └── [ ] Soft Light: organic diffusion without erasing background details
│   └── Component × Effect × State Coverage Matrix (docs/COVERAGE_MATRIX.md)
│       ├── [x] Created docs/COVERAGE_MATRIX.md tracking GTK 3, GTK 4, Libadwaita & GNOME Shell components individually
│       ├── [ ] Track 6 separation fields per entry: API/Class, Runtime Instance, Visual Surface, Rendering Owner, Liquid Glass Applicability, Limitations/Exclusions
│       ├── [ ] Cross-reference every visual surface with every applicable Liquid Glass effect and state (normal, hover, focus, active, pressed, checked, selected, disabled, loading, transitions)
│       ├── [ ] Track implementation, visual testing & objective validation independently with screenshot/recording evidence
│       └── [ ] Detect toolkit/Shell/Mutter regressions without assuming undiscovered components or non-surface APIs are covered
│
├── 12. Color Science & Alpha Compositing Pipeline (Pending)
│   ├── [ ] Color Space: sRGB decoding, linear RGB processing, correct gamma handling, output color conversion
│   ├── [ ] Alpha Compositing: premultiplied alpha, alpha blending correctness, transparency accumulation, multi-layer alpha composition
│   ├── [ ] Blur & Diffusion Filtering: color preservation, gamma-correct filtering, edge sampling, clipping/banding prevention
│   ├── [ ] Output Consistency: GTK 3, GTK 4, Libadwaita, GNOME Shell, and monitor color profiles
│   └── [ ] Conditional HDR handling when supported (optional capability, not required on i5-2500K / HD 3000)
│
├── 13. Rendering Performance & Stability (Baseline Partial — docs/PHASE13_BASELINE.md)
│   ├── [ ] FPS and frame-time benchmarking (before/after per optimization)
│   ├── [~] CPU, GPU, and RAM monitoring on target hardware (i5-2500K + Intel HD Graphics 3000, no AVX2/Vulkan — 7-scenario host RSS/GPU-clock/journalctl telemetry recorded in docs/PHASE13_BASELINE.md; FPS/frame-time/% GPU still pending)
│   ├── [ ] Stress tests: window resize, resolution change, suspend/resume, workspace switching, GPU context loss recovery
│   ├── [ ] Ghosting & cache invalidation verification
│   └── Shared Rendering Budget & Multi-Surface Optimization
│       ├── [ ] Define shared GPU rendering budget per frame; track active glass surfaces & estimated cost
│       ├── [ ] Reuse blur results across compatible overlapping surfaces; avoid redundant capture & blur passes
│       ├── [ ] Prioritize visible surfaces, invalidate only dirty regions & verify cache reuse after resize/move/occlusion
│       ├── [ ] Measure GPU synchronization stalls & frame pacing; verify worst-case overlapping glass surfaces
│       └── [ ] Define progressive fallback thresholds based on measured performance
│
├── 14. GNOME Native Effects & Window/Surface Compositing (Pending)
│   ├── Capability Boundary: distinguish Extension (GJS/CSS), Native C/Cogl (`LiquidGlassEffect`), and Mutter-level changes (do not attribute Mutter-internal modifications to extension code)
│   ├── Policy: distinguish Render Effects (blur/refraction), Transitions (fade/expand), State Indicators (focus ring), System Surfaces (OSD/Lock), and Compositing Behavior (occlusion/clipping); audit to Preserve, Combine, Adapt, or Replace
│   ├── A. Surface Lifecycle & Geometry (Mutter / Compositor)
│   │   ├── [ ] Surface Lifecycle: Create/Destroy, Map/Unmap, Show/Hide, Minimize/Restore, Reparent/Transient relationships
│   │   ├── [ ] Surface Geometry: Resize, Move, Rounded corners, Shadow boundaries, CSD geometry changes
│   │   └── [ ] Display Changes: Monitor hotplug, Monitor removal, Resolution changes, Fractional scaling, Mixed-DPI monitors
│   ├── B. Compositing & Rendering Effects (Native C/Cogl, Mutter & Shell)
│   │   ├── [ ] Multiple overlapping glass surfaces, occlusion changes, transparent surface stacking
│   │   ├── [ ] Rounded masks, content clipping, damage tracking, render-target invalidation, multi-layer background blur
│   │   ├── [ ] Reconcile Mutter ext-background-effect-v1 native blur with LiquidGlassEffect (avoid double-blur on Wayland clients requesting blur_region; sync blur_radius/saturation/noise)
│   │   └── [ ] Inner/outer shadows, reflections, and ambient lighting
│   ├── C. Interactions & Transitions (GTK CSS, GTK/GJS & Shell)
│   │   ├── [ ] Menu open/close animations, widget enter/exit, expand/collapse, and scroll transitions
│   │   ├── [ ] Control toggle transitions, page/navigation transitions, and state transitions (hover, focus, active, pressed)
│   │   └── [ ] Grouped notification expand/collapse animations, loading spinners, and progress indicators
│   └── D. GNOME Shell Overlays & Mutter Workspace Compositing
│       ├── [ ] Volume/brightness/device OSD, system indicator enter/exit animations, user/session & power menus
│       ├── [ ] Overview enter/exit states, workspace previews, App Grid & search, Lock Screen & modal dialogs
│       ├── [ ] Screen-recording & screen-sharing indicators, Window/Workspace switchers, Screenshot UI
│       └── [ ] Mutter window minimize/maximize/map/unmap, workspace switching, stacking, and monitor repositioning
│
├── 15. Compatibility, Application Integration, Installation & Recovery (Pending)
│   ├── Application Integration & Theme Compatibility
│   │   ├── [~] GTK 3, GTK 4, and Libadwaita application compatibility
│   │   ├── [ ] Custom Widget Rendering (custom GTK widgets, custom CSS nodes, Cairo-rendered & GPU-rendered content)
│   │   ├── [ ] Application Backgrounds (solid, gradient, image, video, custom application surfaces)
│   │   ├── [ ] Theme Compatibility (GTK theme precedence, app-specific CSS, CSS provider conflicts, Dark/Light & runtime theme changes)
│   │   ├── [x] Terminal exclusion (#1e1e24 opaque background)
│   │   ├── [T] Flatpak CSS copy + XDG config overrides
│   │   ├── [~] Visual XDG Desktop Portals (portal integration vs GTK backend vs presented window appearance)
│   │   └── [ ] Resource sharing, render-target reuse, and graceful fallback when native effects are unavailable
│   ├── Installation, Upgrade & Recovery Lifecycle
│   │   ├── [x] Clean Installation (`install.sh`), Uninstallation (`uninstall.sh`), CSS Backup & Restoration
│   │   ├── [x] Extension Disable / Re-enable (`extension.js`) & Atomic Native Library Replacement (`build.sh`)
│   │   └── [ ] Upgrade From Previous Version, Failed Installation Recovery, Missing Dependency Handling, Configuration Migration
│   └── Application Rendering & Runtime Compatibility
│       ├── [ ] Inventory custom GTK widgets, application-specific CSS nodes, Cairo drawing & GSK/OpenGL/GPU app content
│       ├── [ ] Inspect apps with custom backgrounds (solid, gradient, image, video) & verify CSS provider precedence/conflicts
│       ├── [ ] Distinguish portal frontend, backend implementation & actual presented window; verify portal dialogs independently
│       └── [ ] Preserve protected/sensitive app rendering & record unsupported apps + explicit fallback behavior
│
├── 16. Rendering Fix & Modularization (PRIORITY — docs/RENDERING_FIX_PLAN.md)
│   ├── Bugs (Part A of the plan)
│   │   ├── [ ] B1/B2 DateMenu white smears & frozen grey (feedback loop on partial redraws; offscreen redirect during fade)
│   │   ├── [ ] B3 DateMenu black top corners (radius 20 vs .datemenu-popover 30 / BoxPointer area)
│   │   ├── [ ] B4 Non-premultiplied shader output on rounded edges
│   │   ├── [ ] B5/B6 Shell modal dialogs, Polkit, Run Dialog, App Folder, switchers, OSD, Lock Screen without native glass
│   │   ├── [ ] B7 GTK popup windows (POPUP_MENU / DROPDOWN_MENU) not eligible — decision needed
│   │   ├── [ ] B8 Render targets never released for hidden popovers
│   │   ├── [ ] B9 Capture ignores stage-view scale (HiDPI / fractional)
│   │   ├── [ ] B10 GTK CSS rewritten on every lock/unlock
│   │   ├── [ ] B11 GTK4 window.modal shares dimming fill (verify)
│   │   └── [ ] B12 Monolithic files, duplicated attach logic, dead code
│   ├── Steps (Part C of the plan)
│   │   ├── [x] 16.0 Safety net (backup at .backups/pre-phase16/, baseline screenshots)
│   │   ├── [x] 16.1 Root cause confirmation (BoxPointer OffscreenRedirect.ALWAYS + view_fb)
│   │   ├── [x] 16.2 Native modules: lg-target, lg-blur, lg-capture
│   │   ├── [x] 16.3 Native fixes: clip-aware cache for all surfaces, view_fb capture, premultiplied alpha, scale, profiles API
│   │   ├── [x] 16.4 Extension modules: surfaceRegistry, effectFactory, shellSurfaces, windowTracker, pointerTracker, gtkThemeSync
│   │   ├── [x] 16.5 Surface coverage: modal dialogs, overlays, theme radius, release on hide, lock/unlock
│   │   ├── [x] 16.6 CSS alignment (GTK modal/dimming, popovers, Shell BoxPointer rules)
│   │   └── [T] 16.7 Live validation (Part D) & final documentation promotion (journalctl 0 JS/Cogl/Over-50 errors, 6 live screenshots + user confirmation 2026-12-12)
│   └── Rule: fix the compositor/architecture first; never hide rendering bugs with CSS
│
├── 17. GNOME HIG Fidelity & Adwaita Pattern Alignment (Reference: /home/john/Documentos/GNOME-HIG)
│   ├── Confirmed Alignments (already respected)
│   │   ├── [x] Preserve native geometry (no border-radius/padding/min-width overrides — Decision 1, guidelines/ui-styling.rst)
│   │   ├── [x] Preserve Lock Screen native blur (no duplicate LiquidGlassEffect on ScreenShield._dialog — reference/backgrounds.rst)
│   │   └── [x] Prevent flicker/blinking via capture & blur-radius fixes (lg-capture.c / liquid-glass-effect.c — guidelines/ui-styling.rst)
│   └── Pending Visual & Pattern Enhancements
│       ├── [x] Semantic buttons: dedicated button.destructive-action (GNOME Palette Red 3/Red 4 translucent glass) alongside button.suggested-action in GTK 3, GTK 4, and Shell confirmation dialogs (patterns/controls/buttons.rst, patterns/feedback/dialogs.rst)
│       ├── [x] Overlaid controls: dedicated .osd glass styling for floating media/image viewer controls (patterns/controls/overlaid.rst)
│       ├── [x] Split-view hierarchy: distinguish AdwNavigationSplitView (intersecting sidebar) from AdwOverlaySplitView (overlay utility pane needing higher backdrop density in narrow widths — patterns/nav/sidebars.rst, patterns/containers/utility-panes.rst)
│       ├── [x] Clean Header Bars: keep regular headerbar buttons flat without visible border/background, reserving framing for .linked, suggested-action, and destructive-action (patterns/containers/header-bars.rst)
│       ├── [x] Typography & adaptive surfaces: verify contrast on large-title, title-1..4, heading, body, caption-heading, caption, dim-label; boxed-list row variants; AdwViewSwitcherBar (bottom narrow bar); AdwBanner vs AdwToast (guidelines/typography.rst, patterns/containers/boxed-lists.rst, patterns/nav/view-switchers.rst, patterns/feedback/{banners,toasts}.rst)
│       ├── [x] Official HIG Accessibility 5-point checklist: High Contrast Mode, Large Text Mode, Keyboard Navigation (Ctrl+W, Esc on modals/popovers, visible focus), Screen Reader, On-Screen Keyboard (OSK), and non-color-only state cues (guidelines/accessibility.rst, guidelines/ui-styling.rst)
│       └── [x] Preferences UI (prefs.js) polish: HIG Writing Style & Boxed Lists guidance (header capitalization, tooltips, Unicode … and –)
│
├── 18. GDM Login Screen & Authentication Interface (Independent Module: gdm-glass/)
    ├── Scope Boundary: distinguish Lock Screen & Unlock Screen (user-session GNOME Shell) from GDM Login Screen (separate gnome-shell --mode=gdm instance without user extensions)
    ├── 18.1 GDM Runtime Discovery (docs/GDM_DISCOVERY.md)
    │   ├── [I] Inspect GDM 51.0 greeter runtime (/home/john/gnome/gdm)
    │   ├── [I] Inspect gnome-shell --mode=gdm (js/gdm/ in /home/john/gnome/gnome-shell)
    │   ├── [I] Inventory GDM-specific GResource, CSS selectors, and actors (/usr/share/gnome-shell/gnome-shell-theme.gresource)
    │   └── [I] Identify rendering capabilities, restrictions, and whether C/Cogl shader sharing is feasible (extensions disabled in greeter; pre-blurred GResource wallpaper + CSS)
    ├── 18.2 GDM Theme Integration
    │   ├── [x] Investigate supported GDM stylesheet / GResource integration (gdm-glass/install-gdm.sh extracts & recompiles gnome-shell-theme.gresource)
    │   ├── [x] Adapt login background and visual composition (pre-blurred wallpaper gdm-liquid-glass-bg.jpg on #lockDialogGroup)
    │   ├── [x] Implement translucent login panel and Liquid Glass visual language (gdm-glass/gdm-liquid-glass.css)
    │   └── [x] Preserve native authentication, user switching, and session selection behavior (no PAM/JS changes; high-contrast CSS untouched)
    ├── 18.3 Visual Effects (Target Surface Map)
    │   ├── [x] Background: blur and organic light diffusion (pre-blurred 1920x1080 backdrop inside GResource, 0 extra GPU FBOs)
    │   ├── [x] Avatar & login card: translucent glass and subtle lighting (.login-dialog-user-list-item, .login-dialog-auth-list-item)
    │   ├── [x] Password entry: Liquid Glass with adaptive text/icon contrast (.login-dialog-prompt-entry)
    │   ├── [x] Auth button & top indicators: subtle specular highlight and transparency (.login-dialog-button, #panel.login-screen)
    │   └── [x] Focus states: specular highlight and accessible contrast (Adwaita identity)
    ├── 18.4 Authentication & Security
    │   ├── [x] Preserve password field privacy and PAM flow (CSS-only + backdrop; PAM/authPrompt untouched)
    │   ├── [x] Preserve keyboard navigation, OSK, and accessibility behavior (high-contrast CSS untouched; accessible :focus rings added)
    │   ├── [ ] Verify authentication error states and user switching
    │   └── [ ] Verify clean fallback to original GDM theme
    └── 18.5 Installation, Backup & Recovery (Mandatory Before Any GResource Edit)
        ├── [x] Independent gdm-glass/ installation (gdm-glass/install-gdm.sh with --dry-run and --wallpaper)
        ├── [x] Mandatory backup and one-command restoration of original GResource (.liquid-glass.bak + .sha256 + gdm-glass/restore-gdm.sh)
        ├── [x] Recovery strategy for failed installation or GNOME package updates overwriting GResource (TTY restore-gdm.sh + pacman -S gnome-shell documented in gdm-glass/README.md)
        └── [ ] Live visual validation (login, user switch, auth error, accessibility)

└── 19. Full-Stack Deep Audit Remediation (GNOME 51 — docs/SAFE_IMPLEMENTATION_PLAN.md Batches 4–7)
    ├── [x] 19.1 GNOME Shell 51 CSS parity (Batch 4: .quick-toggle-has-menu, .modal-dialog-button, .popup-menu-item, .toggle-switch, .window-caption, .tile-preview, .resize-popup, .screenshot-ui-*, .media-message, .unlock-dialog-*)
    ├── [x] 19.2 Native C/Cogl expansion (Batch 5: Meta.WindowType.{UTILITY,SPLASHSCREEN,TOOLTIP,NOTIFICATION} in windowTracker.js + .resize-popup/.window-caption/.tile-preview/.screenshot-ui-tooltip/.rename-folder-popup in shellInspectors.js)
    ├── [x] 19.3 GTK 4 / Libadwaita 1.10 widget completion (Batch 6: 45/45 @define-color tokens verified; add dialog.alert, tabgrid/tabthumbnail, row.*, infobar, .app-notification, .emoji-toolbar, paned/frame/expander)
    └── [x] 19.4 GTK 3 residual completion (Batch 7: toolbar, .app-notification, paned > separator, expander)
```

## Recommended Execution Order
0. **Phase 16 (current priority):** fix rendering bugs and modularize native + extension code following `docs/RENDERING_FIX_PLAN.md` before any new feature phase (Step `16.7` live validation next).
0b. **Phase 17 (implemented `[x]` — live check pending):** GNOME HIG alignments (`.destructive-action`, `.osd`, clean `headerbar` buttons, `AdwOverlaySplitView` backdrop density, typography/ViewSwitcherBar, 5-point HIG accessibility checklist, `prefs.js` polish).
0c. **Phase 18 (independent module `gdm-glass/`):** GDM Login Screen integration (`18.1`–`18.5`), decoupled from the user GNOME extension and gated on mandatory GResource backup/recovery before any system modification.
0d. **Phase 19 (implemented `[x]` — live check pending — `docs/SAFE_IMPLEMENTATION_PLAN.md` Batches 4–7):** applied remaining GNOME Shell 51 renamed classes, native `WindowType`/Shell surface actors, and GTK 4 / GTK 3 widget selectors identified in the 2026-12-13 5-repo audit.
1. **Initial Audit:** verify CSS selectors, API versions, `LiquidGlassEffect` integration, and real status markers against code.
2. **Phases 01–05:** consolidate GTK 3, GTK 4, Libadwaita, GNOME Shell, and native Mutter integration.
3. **Phase 13 (Baseline):** record FPS, frame time, CPU, GPU, and RAM before adaptive changes.
4. **Phase 06:** implement local luminance, WCAG math, `Surface Contrast Resolver`, accessibility & surface privacy.
5. **Phases 07–08:** implement organic diffusion and localized element legibility.
6. **Phases 09–12:** refine spatial depth, adaptive layout, visual states/tests, and color/alpha compositing.
7. **Phases 14–15:** complete native GNOME/Mutter effect coverage, app integration, installation recovery, and compatibility.
8. **Phase 13 (Final Validation):** run performance, stability, and regression benchmarks.
