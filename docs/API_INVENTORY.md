# System & Toolkit API Inventory (Phase 00.1)

**Recorded:** 2026-12-09 (Arch Linux host)  
**Scope:** Prerequisite API discovery via `pkg-config` and independent GJS `GIRepository` (`dup_default()`) processes.  
**Rule:** `API Available` is a prerequisite only and is never counted as visual coverage.

---

## 1. Host System & Toolkit Versions
| Component | Observed Version | Source |
|---|---|---|
| GNOME Shell | `51.2` | `gnome-shell --version` |
| Mutter (`libmutter-51`) | `51.2` | `pkg-config --modversion libmutter-51` |
| GJS | `1.90.2` | `gjs --version` |
| GLib (`glib-2.0`) | `2.90.2` | `pkg-config --modversion glib-2.0` |
| GTK 3 (`gtk+-3.0`) | `3.24.52` | `pkg-config --modversion gtk+-3.0` |
| GTK 4 (`gtk4`) | `4.24.2` | `pkg-config --modversion gtk4` |
| Libadwaita (`libadwaita-1`) | `1.10.0` | `pkg-config --modversion libadwaita-1` |
| Extension `shell-version` | `45`–`51` | `gnome-shell-extension/liquid-glass@liquidglass.local/metadata.json` |

---

## 2. Independent GJS GIRepository Summary

| Namespace | GIR Version | Total Infos | Objects (`GIObjectInfo`) | Interfaces (`GIInterfaceInfo`) | Enums (`GIEnumInfo`) | Flags (`GIFlagsInfo`) | Functions (`GIFunctionInfo`) | Structs | Callbacks | Constants |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `Gtk` | `3.0` | 1465 | 272 | 21 | 96 | 25 | 188 | 538 | 63 | 262 |
| `Gtk` | `4.0` | 925 | 272 | 29 | 112 | 20 | 90 | 257 | 47 | 98 |
| `Adw` (preloaded `Gtk 4.0`) | `1` | 237 | 91 | 1 | 25 | 1 | 16 | 94 | 4 | 5 |

---

## 3. Key API Availability & Minimum Toolkit Cross-Reference

### GTK 3 (`Gtk 3.0`, installed `3.24.52`)
- **Available in `Gtk 3.0` GIR:** `Window`, `ApplicationWindow`, `Dialog`, `MessageDialog`, `AboutDialog`, `FileChooserDialog`, `FileChooserNative`, `ColorChooserDialog`, `FontChooserDialog`, `AppChooserDialog`, `RecentChooserDialog`, `Overlay`.
- **Not in `Gtk 3.0` GIR:**
  - `PasswordEntry`: `False` (GTK 4 widget, not standard GTK 3).
  - `PrintUnixDialog`: `False` in `Gtk 3.0` GIR (provided by `GtkUnixPrint` / `gtk+-unix-print-3.0`, not core `Gtk-3.0`).

### GTK 4 (`Gtk 4.0`, installed `4.24.2`)
- **Available in `Gtk 4.0` GIR:** `Window`, `ApplicationWindow`, `Dialog` (deprecated in 4.10+, still present), `AboutDialog`, `AlertDialog` (GTK 4.10+), `FileDialog` (GTK 4.10+), `ColorDialog` (GTK 4.10+), `FontDialog` (GTK 4.10+), `PrintDialog` (GTK 4.14+), `FileChooserDialog`, `FileChooserNative`, `Overlay`, `PasswordEntry`, `ShortcutController`, `DrawingArea`, `Box`.
- **Compatibility note:** Modern dialog APIs (`FileDialog`, `AlertDialog`, `ColorDialog`, `FontDialog`, `PrintDialog`) require GTK `>= 4.10` / `>= 4.14`; installed GTK `4.24.2` satisfies all of them. `GtkFileChooserNative` requires runtime verification to distinguish portal vs. fallback backend.

### Libadwaita (`Adw 1`, installed `1.10.0`)
- **Available in `Adw 1` GIR:** `Window`, `ApplicationWindow`, `Dialog` (1.5+), `AlertDialog` (1.5+), `PreferencesWindow`, `PreferencesDialog` (1.5+), `AboutWindow`, `AboutDialog` (1.5+), `ShortcutsDialog` (1.8+), `BottomSheet` (1.6+), `Flap` (deprecated in 1.4+, still present), `ToastOverlay`, `NavigationSplitView` (1.4+), `OverlaySplitView` (1.4+), `Banner` (1.3+), `Toast`.
- **Compatibility note:** Installed Libadwaita `1.10.0` exposes all listed modern dialogs (`AdwDialog`, `AdwAlertDialog`, `AdwPreferencesDialog`, `AdwAboutDialog`, `AdwBottomSheet`, `AdwShortcutsDialog`). Any deployment targeting older GNOME (`45`/`46` with Libadwaita `1.4`/`1.5`) must guard version-specific widgets (`AdwBottomSheet` >= 1.6, `AdwShortcutsDialog` >= 1.8) via CSS class fallbacks rather than assuming universal availability.

See [ROADMAP.md](ROADMAP.md) (Phase `00.1` and `00.5`) and [COVERAGE_MATRIX.md](COVERAGE_MATRIX.md).
