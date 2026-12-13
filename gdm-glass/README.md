# `gdm-glass/` — Liquid Glass for the GDM Login Screen

Independent module for **Phase 18** (`gnome-shell --mode=gdm`).  
Because GDM runs in an isolated greeter session where user extensions and `LiquidGlassEffect` (C/Cogl) are not loaded, `gdm-glass/` packages a pre-blurred, soft-diffused wallpaper backdrop and Liquid Glass CSS directly into `/usr/share/gnome-shell/gnome-shell-theme.gresource` while leaving `gnome-shell-high-contrast.css` and PAM authentication untouched.

## Commands

1. **Enable Automatic GDM Sync (recommended — one-time setup):**
   ```bash
   sudo ./gdm-glass/setup-auto-sync.sh
   ```
   After this one-time setup, whenever you change **blur-radius**, **saturation**, **reduce transparency**, or your **wallpaper**, the extension writes `~/.cache/liquid-glass/gdm-sync.json` (debounced 3s) and systemd automatically updates the GDM theme in the background.

2. **Test compilation safely (no `sudo`, no system files modified):**
   ```bash
   ./gdm-glass/install-gdm.sh --dry-run
   ```

3. **Manual one-shot install (creates mandatory SHA-256 backup before writing):**
   ```bash
   sudo ./gdm-glass/install-gdm.sh
   ```
   *(Optional custom wallpaper: `sudo ./gdm-glass/install-gdm.sh --wallpaper /path/to/image.jpg`)*

4. **Disable auto-sync or restore original GDM theme (works from desktop or TTY `Ctrl+Alt+F3`):**
   ```bash
   sudo ./gdm-glass/remove-auto-sync.sh
   sudo ./gdm-glass/restore-gdm.sh
   ```
   *(If the backup is ever missing on Arch Linux: `sudo pacman -S gnome-shell`.)*

## Important Notes
- **Package updates:** Updating `gnome-shell` via `pacman` overwrites `/usr/share/gnome-shell/gnome-shell-theme.gresource`. Re-run `sudo ./gdm-glass/install-gdm.sh` afterwards (or adjust any slider to trigger auto-sync).
- **High Contrast:** `gnome-shell-high-contrast.css` is preserved untouched.
