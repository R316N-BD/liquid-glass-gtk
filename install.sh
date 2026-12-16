#!/usr/bin/env bash
set -euo pipefail

THEME_NAME="LiquidGlass"
STATE_DIR="${XDG_STATE_HOME:-$HOME/.local/state}/liquid-glass-gtk"
EXT_UUID="liquid-glass@liquidglass.local"
REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
THEMES_DIR="${HOME}/.themes/${THEME_NAME}"
GTK3_CONFIG_DIR="${HOME}/.config/gtk-3.0"
GTK3_TARGET="${GTK3_CONFIG_DIR}/gtk.css"
GTK3_BACKUP="${GTK3_CONFIG_DIR}/gtk.css.bak"
GTK4_CONFIG_DIR="${HOME}/.config/gtk-4.0"
GTK4_TARGET="${GTK4_CONFIG_DIR}/gtk.css"
GTK4_BACKUP="${GTK4_CONFIG_DIR}/gtk.css.bak"
EXT_SRC_DIR="${REPO_DIR}/gnome-shell-extension/${EXT_UUID}"
EXT_DEST_DIR="${HOME}/.local/share/gnome-shell/extensions/${EXT_UUID}"

link_with_backup() {
  local source_file="$1" target_file="$2" backup_file="$3"
  local staged
  if [ -e "${target_file}" ] || [ -L "${target_file}" ]; then
    if [ -L "${target_file}" ] || ! grep -q "Liquid Glass GTK" "${target_file}" 2>/dev/null; then
      if [ -e "${backup_file}" ] || [ -L "${backup_file}" ]; then
        echo "Refusing to overwrite existing backup: ${backup_file}" >&2
        return 1
      fi
      cp -a -- "${target_file}" "${backup_file}"
    fi
  fi
  staged="$(mktemp "${target_file}.XXXXXX")"
  if ! cp -- "${source_file}" "${staged}" || ! mv -fT -- "${staged}" "${target_file}"; then
    rm -f -- "${staged}"
    return 1
  fi
}

restore_backup() {
  local target_file="$1" backup_file="$2"
  if [ -L "${target_file}" ] || { [ -e "${target_file}" ] && ! grep -q "Liquid Glass GTK" "${target_file}" 2>/dev/null; }; then
    echo "Preserving user configuration: ${target_file}" >&2
    return 0
  fi
  if [ -e "${backup_file}" ] || [ -L "${backup_file}" ]; then
    mv -fT -- "${backup_file}" "${target_file}"
    echo "Backup restored: ${target_file}"
  elif [ -e "${target_file}" ]; then
    rm -f -- "${target_file}"
  fi
}

clean_build_caches() {
  echo "Cleaning build caches for a fresh rebuild..."
  rm -rf "${REPO_DIR}/native-effect/build"
  rm -f "${EXT_SRC_DIR}/schemas/gschemas.compiled"
  rm -rf "${EXT_SRC_DIR}/locale"
  rm -f "${EXT_SRC_DIR}/lib/"*.tmp
}

install_theme() {
  if command -v flock >/dev/null 2>&1; then
    exec 8>/tmp/liquid-glass-install.lock
    flock 8
  fi

  mkdir -p "${HOME}/.themes" "${GTK3_CONFIG_DIR}" "${GTK4_CONFIG_DIR}" \
           "${HOME}/.local/share/gnome-shell/extensions"

  clean_build_caches

  # 1. Build native C + GLSL module (if g-ir-scanner is available)
  if command -v g-ir-scanner >/dev/null 2>&1 && command -v meson >/dev/null 2>&1; then
    "${REPO_DIR}/native-effect/build.sh"
  else
    echo "Warning: g-ir-scanner/meson not found; extension will use blur fallback."
  fi

  # 2. Compile extension GSettings schemas and translations (.po -> .mo)
  if command -v glib-compile-schemas >/dev/null 2>&1; then
    glib-compile-schemas "${EXT_SRC_DIR}/schemas"
  fi
  if command -v msgfmt >/dev/null 2>&1 && [ -d "${EXT_SRC_DIR}/po" ]; then
    for po_file in "${EXT_SRC_DIR}/po"/*.po; do
      [ -f "${po_file}" ] || continue
      lang="$(basename "${po_file}" .po)"
      mkdir -p "${EXT_SRC_DIR}/locale/${lang}/LC_MESSAGES"
      msgfmt "${po_file}" -o "${EXT_SRC_DIR}/locale/${lang}/LC_MESSAGES/liquid-glass.mo"
    done
  fi

  # 3. Link theme inside the extension (for auto-sync via prefs) and install extension
  ln -sfn "${REPO_DIR}" "${EXT_SRC_DIR}/gtk-theme"
  ln -sfn "${EXT_SRC_DIR}" "${EXT_DEST_DIR}"

  # 4. Install GTK3 and GTK4/Libadwaita theme
  if [ -e "${THEMES_DIR}" ] && [ ! -L "${THEMES_DIR}" ]; then
    mv "${THEMES_DIR}" "${THEMES_DIR}.bak"
    echo "Backup created at: ${THEMES_DIR}.bak"
  fi
  ln -sfn "${REPO_DIR}" "${THEMES_DIR}"

  link_with_backup "${REPO_DIR}/gtk-3.0/gtk.css" "${GTK3_TARGET}" "${GTK3_BACKUP}"
  link_with_backup "${REPO_DIR}/gtk-4.0/gtk.css" "${GTK4_TARGET}" "${GTK4_BACKUP}"

  if command -v gsettings >/dev/null 2>&1; then
    mkdir -p "${STATE_DIR}"
    if [ ! -f "${STATE_DIR}/gtk-theme" ]; then
      gsettings get org.gnome.desktop.interface gtk-theme > "${STATE_DIR}/gtk-theme"
    fi
    gsettings set org.gnome.desktop.interface gtk-theme "${THEME_NAME}"
  fi

  # 5. Allow Flatpak apps to read GTK CSS
  if command -v flatpak >/dev/null 2>&1; then
    flatpak override --user \
      --filesystem=xdg-config/gtk-3.0:ro \
      --filesystem=xdg-config/gtk-4.0:ro \
      --filesystem="${HOME}/.themes:ro"
    echo "Flatpak permissions configured."
  fi

  # 6. Try enabling the extension automatically (if already discovered by session)
  if command -v gnome-extensions >/dev/null 2>&1; then
    gnome-extensions enable "${EXT_UUID}" >/dev/null 2>&1 || true
  fi

  echo ""
  echo "Liquid Glass installed successfully!"
  echo "- GNOME Shell extension: ${EXT_DEST_DIR}"
  echo "- GTK3: ${THEMES_DIR} and ${GTK3_TARGET}"
  echo "- GTK4/Libadwaita: ${GTK4_TARGET}"
  echo "If this is the first extension install, log out and log back in, then open Extension Manager to configure effects."
}

uninstall_theme() {
  if command -v gnome-extensions >/dev/null 2>&1; then
    gnome-extensions disable "${EXT_UUID}" >/dev/null 2>&1 || true
  fi

  if [ -L "${EXT_DEST_DIR}" ]; then
    rm -f "${EXT_DEST_DIR}"
  fi
  if [ -L "${EXT_SRC_DIR}/gtk-theme" ]; then
    rm -f "${EXT_SRC_DIR}/gtk-theme"
  fi

  if [ -L "${THEMES_DIR}" ]; then
    rm -f "${THEMES_DIR}"
  fi
  if [ -e "${THEMES_DIR}.bak" ]; then
    mv "${THEMES_DIR}.bak" "${THEMES_DIR}"
    echo "Backup restored: ${THEMES_DIR}"
  fi

  restore_backup "${GTK3_TARGET}" "${GTK3_BACKUP}"
  restore_backup "${GTK4_TARGET}" "${GTK4_BACKUP}"

  if command -v gsettings >/dev/null 2>&1 && [ -f "${STATE_DIR}/gtk-theme" ]; then
    if [ "$(gsettings get org.gnome.desktop.interface gtk-theme)" = "'${THEME_NAME}'" ]; then
      gsettings set org.gnome.desktop.interface gtk-theme "$(cat "${STATE_DIR}/gtk-theme")"
    fi
    rm -f "${STATE_DIR}/gtk-theme"
  fi

  local global_overrides="${HOME}/.local/share/flatpak/overrides/global"
  if [ -f "${global_overrides}" ] && command -v python3 >/dev/null 2>&1; then
    python3 - "${global_overrides}" "${HOME}/.themes:ro" <<'PY'
import pathlib, sys
path = pathlib.Path(sys.argv[1])
targets = {"xdg-config/gtk-3.0:ro", "xdg-config/gtk-4.0:ro", sys.argv[2]}
lines = []
for line in path.read_text().splitlines():
    if line.startswith("filesystems="):
        items = [x for x in line.split("=", 1)[1].split(";") if x and x not in targets]
        if items:
            lines.append("filesystems=" + ";".join(items) + ";")
    else:
        lines.append(line)
path.write_text("\n".join(lines) + ("\n" if lines else ""))
PY
    echo "Flatpak theme permissions removed."
  fi

  echo "${THEME_NAME} theme and extension removed."
}

case "${1:-}" in
  --uninstall)
    uninstall_theme
    ;;
  *)
    install_theme
    ;;
esac
