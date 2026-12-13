# GTK 3, GTK 4 & Libadwaita CSS Coverage Audit (Phases 01–03)

**Recorded:** 2026-12-09  
**Scope:** Static audit of `gtk-3.0/gtk.css`, `gtk-3.0/gtk-dark.css`, and `gtk-4.0/gtk.css` against `docs/API_INVENTORY.md`, `docs/ROADMAP.md` (Phases 01–03), and `docs/COVERAGE_MATRIX.md`.  
**Rule:** Audit-only artifact. No CSS or source code modified; API availability is not treated as visual coverage.

---

## 1. Summary Metrics

| Stylesheet | Lines | Unique Selectors | `@define-color` | Explicit `transition:` | Geometry Overrides |
|---|---:|---:|---:|---:|---|
| `gtk-3.0/gtk.css` | 277 | 79 | 7 | 6 (no `transition: all`) | 0 (`border-radius`/`padding`/`min-width`/`min-height`) |
| `gtk-3.0/gtk-dark.css` | 1 | 0 (`@import url("gtk.css");`) | 0 | 0 | 0 |
| `gtk-4.0/gtk.css` | 357 | 100 | 24 | 6 (no `transition: all`) | 0 (`border-radius`/`padding`/`min-width`/`min-height`) |

---

## 2. Widget State Coverage Comparison

| Pseudo-class / State | `gtk-3.0/gtk.css` | `gtk-4.0/gtk.css` | Audit Finding |
|---|---:|---:|---|
| `:hover` | 4 | 6 | Covered on `button`, `button.flat`, `menuitem` / `popover modelbutton`, `scrollbar slider`, `row` (GTK4) |
| `:active` | 1 | 1 | `button:active` only |
| `:focus` / `:focus-within` | 1 (`entry:focus`) | 1 (`entry:focus-within`) | Gap: no explicit focus ring on `button`, `row`, `switch`, `checkbutton`, `radiobutton` |
| `:checked` | 5 | 4 | Covered on `button`, `checkbutton check`, `radiobutton radio`, `switch`, `notebook > header tab` (GTK3) |
| `:selected` | 2 | 1 | `row:selected` (GTK3/4), `treeview.view:selected` (GTK3) |
| `:backdrop` | 4 | 4 | `window.background`, `window.csd`, `headerbar`, `.titlebar` (GTK3) / `window.unified` (GTK4) |
| `:disabled` / `:insensitive` | 0 | 0 | **Gap:** no dedicated disabled-state visual rules in either CSS |
| `:indeterminate` | 0 | 0 | **Gap:** no indeterminate state rules (`checkbutton`, `progressbar`) |
| `:drop(active)` | 0 | 0 | **Gap:** no drag-and-drop target highlight rules |

---

## 3. Phase 01 — GTK 3 (`gtk-3.0/gtk.css`, GTK `3.24.52`)

- **Covered (`[x]`):**
  - Windows/dialogs: `window`, `window.background`, `window.csd`, `dialog`, `messagedialog`, `assistant`, `filechooser`, `shortcuts-window`.
  - Header/navigation: `headerbar`, `.titlebar`, `searchbar`, `actionbar`, `infobar`, `statusbar`, `pathbar`, `placessidebar`, `.sidebar`.
  - Controls/indicators: `button`, `button.flat`, `entry`, `spinbutton`, `combobox button`, `checkbutton check`, `radiobutton radio`, `switch`, `scale`, `progressbar`, `levelbar`, `spinner`, `calendar`, `.keycap`.
  - Popovers/menus/views: `popover`, `menu`, `.menu`, `menuitem`, `tooltip`, `scrolledwindow`, `viewport`, `scrollbar slider`, `notebook`, `treeview`, `iconview`, `textview`, `row`, `stack`, `.view`.
  - Exclusions (`[-]`): `.terminal-window`, `terminal-window`, `vte-terminal` (`#1e1e24` opaque).
- **Gaps:**
  - `GtkAboutDialog`, `GtkColorChooserDialog`, `GtkFontChooserDialog`, `GtkAppChooserDialog`, `GtkRecentChooserDialog`, `GtkPrintUnixDialog` rely on generic `dialog`/`window` inheritance (no dedicated CSS nodes).
  - `GtkOverlay` standardized as `[-]` structural container (effects apply to eligible child surfaces).
  - `GtkRevealer`, `GtkDragIcon`, `:disabled`, `:indeterminate`, `:drop(active)` lack dedicated CSS rules.

---

## 4. Phase 02 — GTK 4 (`gtk-4.0/gtk.css`, GTK `4.24.2`)

- **Covered (`[x]`):**
  - Windows/dialogs: `window`, `window.background`, `window.csd`, `window.unified`, `window.modal`, `dialog`, `alertdialog` (`GtkAlertDialog`), `filechooser` (`GtkFileDialog`/`GtkFileChooserDialog`), `shortcuts-window`.
  - Popovers/bars/views/controls: `popover`, `popover > contents`, `popover modelbutton`, `emoji-picker`, `tooltip`, `dimming`, `headerbar`, `actionbar > revealer > box`, `searchbar > revealer > box`, `pathbar`, `placessidebar`, `scrolledwindow`, `viewport`, `scrollbar slider`, `listview`, `gridview`, `columnview` (`> header > button`, `> listview`), `textview > text`, `button`, `button.flat`, `button.suggested-action`, `entry`, `spinbutton`, `checkbutton check`, `radiobutton radio`, `switch`, `scale`, `progressbar`, `levelbar`, `spinner`, `calendar`.
- **Gaps & Architectural Boundaries:**
  - `GtkDropDown` (`dropdown`) and `GtkPopoverMenuBar` (`menubar`) have no dedicated selectors (marked `[~]`, inherit `button` + `popover`).
  - `GtkColorDialog`, `GtkFontDialog`, `GtkPrintDialog`, `GtkPasswordEntry` rely on `dialog`/`window`/`entry` inheritance.
  - `GtkFileChooserNative` (`[~]`): portal delegation vs. fallback backend requires runtime verification.
  - `GtkBox`, `GtkGrid`, `GtkOverlay`, `GtkRevealer`, `GtkDrawingArea`, `GtkShortcutController` are `[-]` (structural/app-drawn/non-visual).

---

## 5. Phase 03 — Libadwaita (`gtk-4.0/gtk.css`, Libadwaita `1.10.0`)

- **Covered (`[x]` via `@define-color` + CSS nodes):**
  - Palette: 24 `@define-color` tokens (`accent_*`, `window_*`, `view_*`, `sidebar_*`, `headerbar_*`, `card_*`, `dialog_*`, `popover_*`, `shade_color`, `scrollbar_outline_color`).
  - Nodes: `toolbarview`, `navigation-view`, `navigation-split-view`, `overlay-split-view`, `.navigation-sidebar`, `sidebar-pane`, `leaflet`, `flap`, `tabbar`, `tabview`, `taboverview`, `viewswitcher`, `statuspage`, `preferencespage`, `list.boxed-list`, `.card`, `row` (`.title`, `.subtitle`), `banner > revealer > box`, `toast`, `sheet` (`AdwBottomSheet`), `carousel`.
- **Gaps:**
  - No dedicated selectors for `AdwAvatar`, `AdwBadge`, `AdwToastOverlay`, `AdwViewSwitcherBar`, `AdwViewSwitcherTitle`, `AdwCarouselIndicatorDots`, `AdwCarouselIndicatorLines`, `AdwWindowTitle` (`windowtitle`, covered via `.title`/`.subtitle`), or `AdwSpinner` (covered via `spinner`).
  - `AdwDialog`, `AdwAboutDialog`, `AdwShortcutsDialog`, `AdwBottomSheet`, and `AdwTabOverview` require live GTK Inspector / visual testing (`[T]`) across narrow/wide breakpoints.

---

## 6. Key Toolkit Differences (GTK 3 vs. GTK 4 vs. Libadwaita)

| Aspect | GTK 3 (`3.24.52`) | GTK 4 (`4.24.2`) | Libadwaita (`1.10.0`) |
|---|---|---|---|
| Theme Variables | 7 `@define-color theme_*` | 24 `@define-color` Adwaita tokens | Consumes Adwaita `@define-color` tokens |
| Window / CSD | `window.csd`, `.titlebar` | `window.csd`, `window.unified`, `window.modal` | `AdwWindow` / `AdwApplicationWindow` |
| Bars & Popovers | `searchbar`, `actionbar`, `menu`, `popover` | `searchbar > revealer > box`, `popover > contents` | `toolbarview`, `banner > revealer > box`, `toast`, `sheet` |
| Lists & Tables | `treeview`, `iconview`, `row` | `listview`, `gridview`, `columnview` | `list.boxed-list`, `preferencespage`, `.card`, `row` |
| Focus / Native Blur | `entry:focus`; blur via `LiquidGlassEffect` | `entry:focus-within`; blur via `LiquidGlassEffect` | Same Mutter/Cogl `LiquidGlassEffect` backdrop |

See [ROADMAP.md](ROADMAP.md) (Phases `01`–`03`), [API_INVENTORY.md](API_INVENTORY.md), and [COVERAGE_MATRIX.md](COVERAGE_MATRIX.md).
