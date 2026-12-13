# Liquid Glass Coverage Matrix

Legend (multiple evidence markers supported):
- `[I]` Inventoried or discovered, with recorded evidence
- `[x]` Implemented in code
- `[T]` Visually tested in screenshots or recordings
- `[V]` Validated against objective acceptance criteria
- `[~]` Partially functional
- `[!]` Experimental
- `[ ]` Pending implementation or verification
- `[-]` Excluded or not applicable

---

## 1. GTK 3 Components
| Component | Blur | Refraction | Specular | Glow | Adaptive | Animations |
|---|---|---|---|---|---|---|
| `GtkWindow` / `GtkApplicationWindow` | `[x][!]` | `[x][!]` | `[x][!]` | `[x][!]` | `[ ]` | `[~]` |
| `GtkDialog` / `GtkMessageDialog` / `GtkFileChooserDialog` | `[x][!]` | `[x][!]` | `[x][!]` | `[x][!]` | `[ ]` | `[ ]` |
| `GtkPopover` / `GtkMenu` / `GtkComboBox` | `[~]` | `[-]` | `[-]` | `[-]` | `[ ]` | `[ ]` |
| Controls (`GtkButton`, `GtkEntry`, `GtkSwitch`, `GtkScale`) | `[-]` | `[-]` | `[-]` | `[-]` | `[ ]` | `[x]` |
| Residual Widgets (`toolbar`, `.app-notification`, `paned`, `expander`) | `[-]` | `[-]` | `[-]` | `[-]` | `[ ]` | `[x]` (Batch 7) |

## 2. GTK 4 Components
| Component | Blur | Refraction | Specular | Glow | Adaptive | Animations |
|---|---|---|---|---|---|---|
| `GtkWindow` / `GtkApplicationWindow` | `[x][!][T]` | `[x][!][T]` | `[x][!][T]` | `[x][!]` | `[ ]` | `[~]` |
| `GtkFileDialog` / `GtkAlertDialog` | `[x][!][T]` | `[x][!][T]` | `[x][!][T]` | `[x][!]` | `[ ]` | `[ ]` |
| `GtkFileChooserDialog` / `GtkColorDialog` / `GtkFontDialog` / `GtkPrintDialog` | `[x][!]` | `[x][!]` | `[x][!]` | `[x][!]` | `[ ]` | `[ ]` |
| `GtkPopover` / `GtkPopoverMenu` / `GtkEmojiChooser` | `[~]` | `[-]` | `[-]` | `[-]` | `[ ]` | `[ ]` |
| Views & Controls (`GtkColumnView`, `GtkListView`, `GtkButton`, `GtkSwitch`) | `[-]` | `[-]` | `[-]` | `[-]` | `[ ]` | `[x][T]` |
| Residual Dialogs & Overlays (`dialog.alert`, `window.aboutdialog/print/colorchooser`, `popover.menu`, `infobar`, `.emoji-toolbar`, `paned`, `frame`, `expander`) | `[x][!]` | `[-]` | `[-]` | `[-]` | `[ ]` | `[x]` (Batch 6) |

## 3. Libadwaita Components
| Component | Blur | Refraction | Specular | Glow | Adaptive | Animations |
|---|---|---|---|---|---|---|
| `AdwWindow` / `AdwApplicationWindow` | `[x][!][T]` | `[x][!][T]` | `[x][!][T]` | `[x][!]` | `[ ]` | `[~]` |
| `AdwPreferencesWindow` / `AdwPreferencesDialog` | `[x][!][T]` | `[x][!][T]` | `[x][!][T]` | `[x][!]` | `[ ]` | `[T]` |
| `AdwDialog` / `AdwAlertDialog` / `AdwBottomSheet` | `[x][!]` | `[x][!]` | `[x][!]` | `[x][!]` | `[ ]` | `[ ]` |
| `AdwToast` / `AdwBanner` | `[~]` | `[-]` | `[-]` | `[-]` | `[ ]` | `[ ]` |
| Navigation & Rows (`AdwHeaderBar`, `AdwNavigationSplitView`, `AdwActionRow`, `AdwSwitchRow`) | `[-]` | `[-]` | `[-]` | `[-]` | `[ ]` | `[x][T]` |
| Tab Overview & Extended Rows (`tabbox`/`tabgrid`/`tabthumbnail`, `row.{expander,combo,entry,spin,button}`) | `[-]` | `[-]` | `[-]` | `[-]` | `[ ]` | `[x]` (Batch 6; `45/45` `@define-color` tokens covered) |

## 4. GNOME Shell Components
| Component | Blur | Refraction | Specular | Glow | Adaptive | Animations |
|---|---|---|---|---|---|---|
| Top Bar (`#panel` — `flatGlass` verified 2026-12-12 screenshot) | `[x][T]` | `[-]` | `[-]` | `[x][!]` | `[ ]` | `[ ]` |
| Quick Settings & Submenus (`.quick-toggle-menu` Bluetooth verified 2026-12-12) | `[x][T]` | `[x][T]` | `[x][T]` | `[x][!]` | `[ ]` | `[ ]` |
| Calendar & Notifications (`DateMenu` + Notification Banner — 2026-12-12 screenshots) | `[x][T]` | `[x][T]` | `[x][T]` | `[x][!]` | `[ ]` | `[ ]` |
| Dock / Dash (`#dash` — 2026-12-12 video & screenshot) | `[x][T]` | `[x][T]` | `[x][T]` | `[x][!]` | `[ ]` | `[ ]` |
| App Grid, Search, `AppFolderDialog` & Workspace Thumbnails (2026-12-12 screenshots) | `[x][T]` | `[x][T]` | `[x][T]` | `[x][!]` | `[ ]` | `[ ]` |
| `Alt+Tab` / Workspace Switcher | `[x][!]` | `[x][!]` | `[x][!]` | `[x][!]` | `[ ]` | `[ ]` |
| OSD / Screenshot UI | `[x][!]` | `[x][!]` | `[x][!]` | `[x][!]` | `[ ]` | `[ ]` |
| Modal Dialogs (`AccessDialog` `[T]` 2026-12-12; `EndSessionDialog`, Polkit, Keyring, Network, Mount, Run, `CloseDialog`, `AppFolderDialog` `[T]`) | `[x][T]` | `[x][T]` | `[x][T]` | `[x][!]` | `[ ]` | `[ ]` |
| Lock Screen (`.unlock-dialog` — native `ScreenShield` blur + CSS) | `[-]` | `[-]` | `[-]` | `[-]` | `[ ]` | `[ ]` |
| Shell 51 Renamed & Residual Surfaces (`.quick-toggle-has-menu`, `.modal-dialog-button`, `.window-caption`, `.tile-preview`, `.resize-popup`, `.screenshot-ui-*`, `.media-message`, `.rename-folder-popup`, `Meta.WindowType.{UTILITY,SPLASHSCREEN,TOOLTIP,NOTIFICATION}`) | `[x][!]` | `[x][!]` | `[x][!]` | `[x][!]` | `[ ]` | `[x]` (Batches 4–5) |

## 5. Native GNOME & Mutter Effects
| Behavior / Effect | Strategy | Status | Notes |
|---|---|---|---|
| Window minimize / maximize / map / unmap | Preserve / Verify | `[ ]` | Verify interaction with `LiquidGlassEffect` partial `blit` |
| Overview window clones | Preserve native | `[-][T]` | Intentionally bypassed via `clutter_actor_is_in_clone_paint()` |
| State transitions (`hover`, `active`, `focus`) | Preserve / Tune | `[x][T]` | Explicit CSS transitions (no `transition: all`) |
| Workspace switch & window occlusion | Preserve / Verify | `[ ]` | Covered in Phase 14.D |

## 6. Visual States
| State | GTK 3 | GTK 4 / Libadwaita | GNOME Shell | Notes |
|---|---|---|---|---|
| Normal & Backdrop | `[x]` | `[x][T]` | `[x][T]` | Transparent backdrop + `rgba(255,255,255,...)` borders |
| Hover / Active / Checked | `[x]` | `[x][T]` | `[x][T]` | Explicit transitions (no `transition: all`) |
| Focus / Keyboard Nav | `[x]` | `[x]` | `[ ]` | Focus rings added for buttons, rows, switches, checks, radios, tabs |
| Disabled / Insensitive | `[x]` | `[x]` | `[ ]` | `opacity: 0.58` in `gtk-3.0`/`gtk-4.0`; Shell `:insensitive` pending |
| High Contrast / Reduced Motion | `[ ]` | `[ ]` | `[ ]` | `gnome-shell-high-contrast.css` overrides documented |

## 7. Compatibility & Preservation
| Target | Status | Notes |
|---|---|---|
| Flatpak GTK Apps | `[x][T]` | CSS copied to `~/.config/gtk-*` + `flatpak override --user` |
| Terminal Windows (`Console`, `Ptyxis`, `Alacritty`, `Kitty`) | `[x][T]` | Excluded in `extension.js` + opaque `#1e1e24` in CSS |
| Visual XDG Desktop Portals | `[~]` | Covered when backed by GTK4/GNOME portal dialogs |
| Non-GTK Apps (Firefox, Chromium, Electron, Qt) | `[x][!]` | Compositor shader behind bounds; internal UI app-controlled |
| Apps without transparency / custom backgrounds | `[ ]` | Pending audit in Phase 15 |

## 8. Acceptance Criteria & Automated Tests
| Criterion | Target | Status |
|---|---|---|
| Gaussian Blur | Visual quality, temporal stability, and measured GPU cost | `[ ]` |
| Refraction | Accurate edge distortion without border artifacts or bleeding | `[ ]` |
| Chromatic Aberration | Controlled RGB channel separation | `[ ]` |
| Specular | Edge highlight illumination without excessive clipping | `[ ]` |
| Touch Glow | Pointer-responsive illumination without unnecessary repaints | `[ ]` |
| Adaptive Transparency | Per-region measured WCAG contrast | `[ ]` |
| Spatial Depth | Consistent visual hierarchy across stacked surfaces | `[ ]` |
| Soft Light | Organic diffusion without erasing background details | `[ ]` |
| WCAG 1.4.3 Normal Text Contrast | `>= 4.5:1` per local region | `[~]` (`11.01:1` on white@1.00, `19.36:1` on dark; colorful/video/dim pending) |
| WCAG 1.4.3 Large Titles & 1.4.11 UI Components | `>= 3.0:1` for visual information required to identify UI components and their states (subject to WCAG exceptions) | `[ ]` |
| Ghosting / Streaking on Video or Drag | Zero artifacts | `[~]` |
| i5-2500K + Intel HD 3000 Stability & FPS | No crashes, zero AVX2/Vulkan assumptions | `[ ]` |

## 9. API vs. Visual Surface Classification (Discovery Separation)
Separates toolkit APIs/controllers/containers from actual styled visual surfaces:

| API / Class | Runtime Instance | Visual Surface | Rendering Owner | Liquid Glass Applicability | Limitations / Exclusions |
|---|---|---|---|---|---|
| `GtkWindow` / `AdwApplicationWindow` | Top-level window actor | Yes (CSD window frame & backdrop) | GTK CSS + Native C/Cogl (`LiquidGlassEffect`) | Full (Blur, Refraction, CA, Specular, Glow) | Terminal classes excluded (`#1e1e24` opaque) |
| `GtkFileDialog` | Async GTK 4 file-chooser API | Delegated (creates dialog/portal window) | GTK 4 / XDG Portal backend | Indirect (only on presented dialog window) | API itself is not a CSS node or surface |
| `GtkFileChooserNative` | Native/portal chooser wrapper | Delegated (system/portal dialog) | GTK / `xdg-desktop-portal-gnome` | `[~]` (portal delegation when available; fallback requires runtime verification) | Appearance controlled by portal or fallback backend |
| `GtkShortcutController` | Event controller object | No | N/A (input handling only) | Excluded (`[-]`) | Non-visual GObject controller |
| `GtkDrawingArea` | Custom canvas widget | App-drawn area | Application (Cairo / custom draw) | Partial/Excluded (`[-]` interior) | App owns pixel drawing; window backdrop may still blur behind |
| `GtkBox` | Structural layout container | Structural only (no own glass surface) | GTK CSS (inherits/hosts children) | Indirect (children/CSS nodes only) | Not a standalone glass surface |

See [ROADMAP.md](ROADMAP.md) for the full 19-phase roadmap and execution order.
