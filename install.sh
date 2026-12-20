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
LOCK_FILE="${STATE_DIR}/install.lock"

# Serialize install and uninstall for this user only. The lock lives in the
# per-user state directory instead of the shared temporary directory: another
# account's lock file must never be able to make a command fail before it has
# done any work. Failing to take the lock is not fatal for the same reason.
take_lock() {
  command -v flock >/dev/null 2>&1 || return 0
  mkdir -p "${STATE_DIR}" 2>/dev/null || return 0
  # Open the descriptor inside a group: a redirection on a bare `exec` stays in
  # effect for the rest of the script, which would hide every later diagnostic.
  { exec 8>"${LOCK_FILE}"; } 2>/dev/null || return 0
  flock 8 2>/dev/null || true
  return 0
}

# True when installing over target_file would need a backup that already exists.
backup_collides() {
  local target_file="$1" backup_file="$2"
  if [ -e "${target_file}" ] || [ -L "${target_file}" ]; then
    if [ -L "${target_file}" ] || ! grep -q "Liquid Glass GTK" "${target_file}" 2>/dev/null; then
      if [ -e "${backup_file}" ] || [ -L "${backup_file}" ]; then
        return 0
      fi
    fi
  fi
  return 1
}

# Refuse when any TARGET BACKUP pair would collide, before touching anything.
# Paths are passed positionally: joining them with a delimiter breaks on a HOME
# that contains the delimiter character itself.
preflight_backups() {
  while [ "$#" -ge 2 ]; do
    if backup_collides "$1" "$2"; then
      echo "Refusing to overwrite existing backup: $2" >&2
      echo "Move or delete that backup, then run the installer again." >&2
      return 1
    fi
    shift 2
  done
  return 0
}

# Publish a state file atomically and report a failed write or rename, so an
# install can stop before selecting a theme it has no way to restore.
write_state_file() {
  local path="$1" value="$2"
  if ! printf '%s\n' "${value}" > "${path}.tmp"; then
    rm -f -- "${path}.tmp"
    echo "Could not write ${path}" >&2
    return 1
  fi
  if ! mv -fT -- "${path}.tmp" "${path}"; then
    rm -f -- "${path}.tmp"
    echo "Could not publish ${path}" >&2
    return 1
  fi
}

link_with_backup() {
  local source_file="$1" target_file="$2" backup_file="$3"
  local staged="" created_backup=0
  if backup_collides "${target_file}" "${backup_file}"; then
    echo "Refusing to overwrite existing backup: ${backup_file}" >&2
    return 1
  fi
  # Stage the replacement before touching the target: a failed staging step
  # cannot leave a backup behind that would block a retry.
  if ! staged="$(mktemp "${target_file}.XXXXXX")" || [ -z "${staged}" ]; then
    echo "Could not create a staging file beside ${target_file}" >&2
    return 1
  fi
  if ! cp -- "${source_file}" "${staged}"; then
    rm -f -- "${staged}"
    return 1
  fi
  if [ -e "${target_file}" ] || [ -L "${target_file}" ]; then
    if [ -L "${target_file}" ] || ! grep -q "Liquid Glass GTK" "${target_file}" 2>/dev/null; then
      # Move the original instead of copying it: a process that still has the
      # file open keeps writing into the backup, so its edits survive here.
      if ! mv -fT -- "${target_file}" "${backup_file}"; then
        rm -f -- "${staged}"
        return 1
      fi
      created_backup=1
    fi
  fi
  if ! mv -fT -- "${staged}" "${target_file}"; then
    rm -f -- "${staged}"
    # The backup is now the only copy of the user's original CSS, so a failed
    # restore must keep it and say where it went: deleting it would lose edits a
    # writer made into the moved inode, and no later install could recover them.
    if [ "${created_backup}" = "1" ]; then
      if ! mv -fT -- "${backup_file}" "${target_file}" 2>/dev/null; then
        echo "Could not restore ${target_file}; your original CSS is at ${backup_file}" >&2
        echo "Move it back into place yourself, then run the installer again." >&2
      fi
    fi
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

# Decide which GTK theme uninstall should select.
#   before:  value read before the extension was disabled
#   saved:   contents of the saved-theme record (may be empty/garbage)
#   after:   value read after the extension was disabled (empty when unreadable)
#   name:    the theme name this installer owns, without quotes
#   pending: "1" when an earlier uninstall still owes this restore
# Prints the theme to select, or nothing when the user's choice must be kept.
theme_restore_target() {
  local before="$1" saved="$2" after="$3" name="$4" pending="${5:-0}"
  local blank="${saved//[[:space:]]/}"
  # Use the stripped copy only to decide whether the record holds anything: the
  # value handed back to gsettings must keep spaces inside a quoted theme name.
  saved="${saved%"${saved##*[![:space:]]}"}"
  if [ -n "${blank}" ]; then
    # Restore when the session still had our theme, when it fell back to Adwaita
    # because the extension was disabled, or when the live value is unreadable.
    if [ "${before}" = "'${name}'" ] || [ "${after}" = "'${name}'" ] || [ -z "${after}" ]; then
      printf '%s\n' "${saved}"
      return 0
    fi
    # A previous uninstall owed this restore and was interrupted or failed. Retry
    # it while the session is still on Adwaita, but not when the user has since
    # selected another theme.
    if [ "${pending}" = "1" ] \
       && { [ "${before}" = "'Adwaita'" ] || [ -z "${before}" ]; } \
       && { [ "${after}" = "'Adwaita'" ] || [ -z "${after}" ]; }; then
      printf '%s\n' "${saved}"
    fi
    return 0
  fi
  # No record (legacy install): clear our theme instead of leaving it selected.
  if [ "${before}" = "'${name}'" ] || [ "${after}" = "'${name}'" ]; then
    printf '%s\n' "Adwaita"
  fi
  return 0
}

# True when the saved record was written by this checkout, not by another one
# that happens to share the same state directory.
record_matches_install() {
  local record="$1" install_record="$2" install_dir="$3"
  [ -s "${record}" ] || return 1
  [ "$(cat "${install_record}" 2>/dev/null || true)" = "${install_dir}" ]
}

# True when this checkout may act on the saved record: it is tagged with our
# directory, or it predates tagging. A record tagged for another checkout
# belongs to an installation that is still using it.
record_is_ours() {
  local record="$1" install_record="$2" install_dir="$3"
  if [ -s "${record}" ] && [ -e "${install_record}" ]; then
    record_matches_install "${record}" "${install_record}" "${install_dir}"
    return
  fi
  return 0
}

# True when the pending-restore marker was written by this checkout. An empty
# marker predates ownership tagging, so it is treated as ours; a marker naming
# another checkout authorizes that checkout's retry, not ours.
marker_is_ours() {
  local pending="$1" install_dir="$2"
  [ -e "${pending}" ] || return 1
  local owner
  owner="$(cat "${pending}" 2>/dev/null || true)"
  [ -z "${owner}" ] || [ "${owner}" = "${install_dir}" ]
}

clean_build_caches() {
  echo "Cleaning build caches for a fresh rebuild..."
  rm -rf "${REPO_DIR}/native-effect/build"
  rm -f "${EXT_SRC_DIR}/schemas/gschemas.compiled"
  rm -rf "${EXT_SRC_DIR}/locale"
  rm -f "${EXT_SRC_DIR}/lib/"*.tmp
}

install_theme() {
  take_lock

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
  # Refuse before touching anything when either GTK config would collide with an
  # existing backup, so a rejected backup can never leave a half-installed theme.
  preflight_backups "${GTK3_TARGET}" "${GTK3_BACKUP}" "${GTK4_TARGET}" "${GTK4_BACKUP}"
  if [ -e "${THEMES_DIR}" ] && [ ! -L "${THEMES_DIR}" ]; then
    mv "${THEMES_DIR}" "${THEMES_DIR}.bak"
    echo "Backup created at: ${THEMES_DIR}.bak"
  fi
  ln -sfn "${REPO_DIR}" "${THEMES_DIR}"

  link_with_backup "${REPO_DIR}/gtk-3.0/gtk.css" "${GTK3_TARGET}" "${GTK3_BACKUP}"
  link_with_backup "${REPO_DIR}/gtk-4.0/gtk.css" "${GTK4_TARGET}" "${GTK4_BACKUP}"

  if command -v gsettings >/dev/null 2>&1; then
    mkdir -p "${STATE_DIR}"
    local record="${STATE_DIR}/gtk-theme" install_record="${STATE_DIR}/gtk-theme.install"
    local current_theme="" live_theme=""
    # A record left by a different checkout must not be reused: the uninstall of
    # this installation would otherwise select that installation's previous theme.
    if [ -s "${record}" ] && ! record_matches_install "${record}" "${install_record}" "${REPO_DIR}"; then
      if [ -e "${install_record}" ]; then
        # Tagged for another checkout. While our theme is still the selected one
        # that installation is the active one and its saved preference is the
        # only copy of the user's earlier choice, so adopt the record instead of
        # deleting it. Once another theme is selected the record is stale.
        live_theme="$(gsettings get org.gnome.desktop.interface gtk-theme 2>/dev/null || true)"
        if [ -z "${live_theme}" ]; then
          # An unreadable selection is not evidence that the record is stale.
          # Deleting it would drop the only copy of the user's earlier choice, so
          # stop before selecting our theme instead of guessing.
          echo "Could not read the current GTK theme; keeping ${record} and ${install_record}" >&2
          return 1
        fi
        if [ "${live_theme}" = "'${THEME_NAME}'" ]; then
          write_state_file "${install_record}" "${REPO_DIR}" || return 1
        else
          rm -f "${record}" "${install_record}" "${STATE_DIR}/gtk-theme.pending"
        fi
      else
        # Record written before installations were tracked: adopt it instead of
        # dropping the user's captured theme.
        write_state_file "${install_record}" "${REPO_DIR}" || return 1
      fi
    fi
    # Only a readable, non-empty record counts; a truncated capture is replaced
    # rather than reused as if it held the user's previous theme.
    if [ ! -s "${record}" ]; then
      current_theme="$(gsettings get org.gnome.desktop.interface gtk-theme 2>/dev/null || true)"
      if [ -n "${current_theme}" ] && [ "${current_theme}" != "'${THEME_NAME}'" ]; then
        # Stop before selecting our theme when the capture cannot be published:
        # installing anyway would leave the user's choice with nothing to
        # restore it in uninstall.
        write_state_file "${record}" "${current_theme}" || return 1
        write_state_file "${install_record}" "${REPO_DIR}" || return 1
        # A marker from an interrupted uninstall authorized the record this
        # capture replaced. Keeping it would let a later uninstall apply the new
        # value over a deliberate choice, so it goes with the old record.
        rm -f "${STATE_DIR}/gtk-theme.pending"
      fi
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
  take_lock

  # Read the live selection before disabling the extension: its own disable
  # handler resets the theme to Adwaita, which must not look like a user change.
  local before_theme="" saved_theme="" live_theme="" target_theme=""
  local record="${STATE_DIR}/gtk-theme" pending="${STATE_DIR}/gtk-theme.pending"
  local install_record="${STATE_DIR}/gtk-theme.install" owns_record=1
  if command -v gsettings >/dev/null 2>&1; then
    before_theme="$(gsettings get org.gnome.desktop.interface gtk-theme 2>/dev/null || true)"
  fi

  # A record tagged for another checkout belongs to an installation still in
  # use: leave it alone rather than restoring or deleting its preference.
  if ! record_is_ours "${record}" "${install_record}" "${REPO_DIR}"; then
    owns_record=0
  fi

  # Mark that this uninstall still owes a theme restore, so a run interrupted
  # after the disable handler fired can retry instead of reading the Adwaita
  # reset as a deliberate user choice. Only when our theme is actually selected:
  # a user who already picked Adwaita is owed nothing. The marker names the
  # checkout it belongs to; one left by another checkout is not ours to reuse.
  if [ "${owns_record}" = "1" ] && [ -s "${record}" ] \
     && { [ "${before_theme}" = "'${THEME_NAME}'" ] || [ -z "${before_theme}" ]; }; then
    if [ -e "${pending}" ] && ! marker_is_ours "${pending}" "${REPO_DIR}"; then
      echo "Leaving the restore marker of another checkout untouched in ${pending}" >&2
    else
      mkdir -p "${STATE_DIR}" || true
      write_state_file "${pending}" "${REPO_DIR}" || true
    fi
  fi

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

  if command -v gsettings >/dev/null 2>&1; then
    if [ "${owns_record}" = "0" ]; then
      # The saved preference belongs to another checkout's installation; it is
      # neither ours to apply nor ours to delete.
      echo "Leaving the saved theme of another checkout untouched in ${record}"
    elif [ -s "${record}" ]; then
      saved_theme="$(cat "${record}" 2>/dev/null || true)"
    else
      # An empty or unreadable record cannot hold a previous theme; drop it so a
      # later install does not treat it as a valid capture.
      if [ -e "${record}" ]; then
        rm -f "${record}"
      fi
      if marker_is_ours "${pending}" "${REPO_DIR}"; then
        rm -f "${pending}"
      fi
    fi
    live_theme="$(gsettings get org.gnome.desktop.interface gtk-theme 2>/dev/null || true)"
    local pending_flag=0
    if marker_is_ours "${pending}" "${REPO_DIR}"; then pending_flag=1; fi
    target_theme="$(theme_restore_target "${before_theme}" "${saved_theme}" "${live_theme}" "${THEME_NAME}" "${pending_flag}")"
    if [ -n "${target_theme}" ]; then
      if gsettings set org.gnome.desktop.interface gtk-theme "${target_theme}"; then
        echo "GTK theme selected: ${target_theme}"
        if [ -n "${saved_theme}" ]; then
          rm -f "${record}"
        fi
        if marker_is_ours "${pending}" "${REPO_DIR}"; then
          rm -f "${pending}"
        fi
      else
        # Keep record and marker: the restore is still owed, so a retry can apply
        # it without guessing whether the change was the user's.
        echo "Could not select ${target_theme}; saved preference kept in ${record}" >&2
      fi
    elif [ -s "${record}" ]; then
      # The user picked another theme; keep the record instead of discarding it,
      # and stop treating the restore as owed.
      echo "Keeping the theme you selected; saved preference kept in ${record}"
      if marker_is_ours "${pending}" "${REPO_DIR}"; then
        rm -f "${pending}"
      fi
    fi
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
