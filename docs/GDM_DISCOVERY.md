# Phase 18.1 — GDM 51.0 Runtime Discovery (`gdm-glass/`)

**Created:** 2026-12-13 00:31 -03  
**Status:** `[I]` Inventoried (read-only discovery complete; no system GResource files modified)  
**Sources Inspected:** `/home/john/gnome/gdm/` (`51.0`), `/home/john/gnome/gnome-shell/js/gdm/`, `/home/john/gnome/gnome-shell/js/ui/sessionMode.js`, `/home/john/gnome/gnome-shell/js/ui/screenShield.js`, `/home/john/gnome/gnome-shell/data/theme/gnome-shell-sass/widgets/_login-lock.scss`, `/usr/share/gnome-shell/gnome-shell-theme.gresource`

---

## 1. Architectural Boundary: Lock/Unlock Screen vs. GDM Login Screen

| Surface | Owner / Session Mode | User Extension Loaded? | How Liquid Glass Applies |
|---|---|---|---|
| **Lock Screen / Unlock Screen** (`Super+L`) | User-session `gnome-shell` (`sessionMode: 'unlock-dialog'`) | **Yes** (`session-modes: ["user", "unlock-dialog"]`) | Native `Shell.BlurEffect` on `ScreenShield._dialog` + `.unlock-dialog` CSS in `stylesheet.css` |
| **GDM Login Screen** (boot / logout / switch user) | Isolated `gnome-shell --mode=gdm` (`sessionMode: 'gdm'`, `isGreeter: true`) | **No** (`gdm` user session disables user extensions; `LiquidGlassEffect` C/Cogl is unavailable) | Independent `gdm-glass/` module targeting the GDM theme GResource |

---

## 2. Installed GDM Theme GResource Inventory

- **File:** `/usr/share/gnome-shell/gnome-shell-theme.gresource` (`641,943` bytes)
- **Contents (`gresource list`):**
  - `/org/gnome/shell/theme/gnome-shell-dark.css`
  - `/org/gnome/shell/theme/gnome-shell-light.css`
  - `/org/gnome/shell/theme/gnome-shell-high-contrast.css`
  - `/org/gnome/shell/theme/pad-osd.css`
  - `/org/gnome/shell/theme/calendar-today-light.svg`
  - `/org/gnome/shell/theme/calendar-today.svg`
  - `/org/gnome/shell/theme/gnome-shell-start.svg`
  - `/org/gnome/shell/theme/workspace-placeholder.svg`

---

## 3. GDM Actors, Containers & CSS Selectors (`gnome-shell 51.1` + `_login-lock.scss`)

- **Session Mode (`sessionMode.js:51-65`):**
  - `isGreeter: true`, `isPrimary: true`, `unlockDialog: LoginDialog`
  - `panel: { left: [], center: ['dateMenu'], right: ['dwellClick', 'keyboard', 'quickSettings'] }`
  - `panelStyle: 'login-screen'` (`#panel.login-screen`)
- **Stage & Dialog Actors (`screenShield.js`, `loginDialog.js`, `_login-lock.scss`):**
  - Background / container: `#lockDialogGroup` (`St.Widget`, `name: 'lockDialogGroup'`)
  - Main dialog: `.login-dialog` (shares base tokens with `.unlock-dialog`)
  - User list & avatar cards: `.login-dialog-user-selection-box`, `.login-dialog-user-list-view`, `.login-dialog-user-list`, `.login-dialog-user-list-item`, `.login-dialog-not-listed-button`
  - Auth prompt & password entry: `.login-dialog-prompt-layout`, `.login-dialog-prompt-entry-area`, `.login-dialog-prompt-entry`, `.login-dialog-default-button-well`
  - Auth buttons & menus: `.login-dialog-button` (`.next-button`, `.cancel-button`, `.a11y-button`, `.switch-user-button`, `.login-dialog-session-list-button`, `.login-dialog-auth-menu-button`), `.login-dialog-auth-menu-button-popup`, `.login-dialog-auth-list-item`
  - Messages & warnings: `.caps-lock-warning-label`, `.login-dialog-message`, `.login-dialog-message-warning`, `.login-dialog-banner`

---

## 4. Safe `gdm-glass/` Design & Mandatory Recovery Requirements

1. **Zero C/Cogl Dependency in Greeter:** Because `LiquidGlassEffect` cannot be loaded by user extensions under `gnome-shell --mode=gdm`, `gdm-glass/` will embed a pre-blurred/soft-diffused wallpaper image inside the compiled `gnome-shell-theme.gresource` (`#lockDialogGroup`) paired with Liquid Glass CSS (`rgba(...)`, specular inset rim-light, high-contrast typography, and accessible `:focus` rings). This costs **0 extra GPU FBOs** on Intel HD 3000.
2. **Mandatory Backup & Verification:** Before writing `/usr/share/gnome-shell/gnome-shell-theme.gresource`, `gdm-glass/` must save the original file + SHA-256 checksum to `/usr/share/gnome-shell/gnome-shell-theme.gresource.liquid-glass.bak` (and never overwrite an existing `.bak`).
3. **One-Command TTY Recovery (`restore-gdm.sh`):** Provide a standalone root-runnable `restore-gdm.sh` script that restores `.liquid-glass.bak` (or reinstalls `gnome-shell` via `pacman`) from a TTY (`Ctrl+Alt+F3`) if authentication UI ever breaks.
4. **Package Update Behavior:** Arch Linux `gnome-shell` upgrades overwrite `/usr/share/gnome-shell/gnome-shell-theme.gresource`; `gdm-glass/` must document this and provide idempotent re-application (`gdm-glass/install-gdm.sh`).
