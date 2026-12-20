#!/usr/bin/env bash
# End-to-end checks for the fourth review round on install.sh.
# Runs the real installer/uninstaller against a throwaway HOME with stubbed
# gsettings / gnome-extensions. Counts checks and prints a summary.
set -uo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "${TMP}"' EXIT
PASS=0
FAIL=0
ok()   { PASS=$((PASS + 1)); printf 'ok   %s\n' "$1"; }
bad()  { FAIL=$((FAIL + 1)); printf 'FAIL %s\n' "$1"; }
check(){ if [ "$2" = "$3" ]; then ok "$1"; else bad "$1 (want [$3] got [$2])"; fi; }

stub_env() {
  local home="$1" shim="$1/shim"
  mkdir -p "${shim}" "${home}/.config" "${home}/.local/state"
  cat > "${shim}/gsettings" <<'SH'
#!/bin/sh
db="$HOME/.fake-theme"
if [ "$1" = "get" ]; then
  cat "$db" 2>/dev/null || printf "'Adwaita'\n"
  exit 0
fi
if [ "$1" = "set" ]; then
  if [ -n "${GSETTINGS_SET_FAIL:-}" ]; then exit 1; fi
  printf '%s\n' "$4" > "$db"
  exit 0
fi
exit 0
SH
  cat > "${shim}/gnome-extensions" <<'SH'
#!/bin/sh
exit 0
SH
  chmod 755 "${shim}/gsettings" "${shim}/gnome-extensions"
}

# --- A: stderr is not swallowed by taking the lock -------------------------
home="${TMP}/a"
stub_env "${home}"
mkdir -p "${home}/.config/gtk-3.0"
printf 'user css\n' > "${home}/.config/gtk-3.0/gtk.css"
printf 'older\n' > "${home}/.config/gtk-3.0/gtk.css.bak"
printf "'Yaru-dark'\n" > "${home}/.fake-theme"
out="$(HOME="${home}" XDG_STATE_HOME="${home}/.local/state" \
      PATH="${home}/shim:${PATH}" bash "${REPO}/install.sh" 2>&1)"
rc=$?
check "A1 collision fails the install" "${rc}" "1"
case "${out}" in
  *"Refusing to overwrite existing backup"*) ok "A2 collision message reaches stderr" ;;
  *) bad "A2 collision message reaches stderr (got: ${out})" ;;
esac
check "A3 user css untouched" "$(cat "${home}/.config/gtk-3.0/gtk.css")" "user css"

# --- B: unreadable live theme keeps the other checkout's record -----------
home="${TMP}/b"
stub_env "${home}"
state="${home}/.local/state/liquid-glass-gtk"
mkdir -p "${state}" "${home}/.config/gtk-3.0" "${home}/.config/gtk-4.0"
printf "'Yaru-dark'\n" > "${state}/gtk-theme"
printf '/old/checkout\n' > "${state}/gtk-theme.install"
# gsettings get fails -> empty read, which must not be read as "stale".
cat > "${home}/shim/gsettings" <<'SH'
#!/bin/sh
[ "$1" = "get" ] && exit 1
exit 0
SH
chmod 755 "${home}/shim/gsettings"
out="$(HOME="${home}" XDG_STATE_HOME="${home}/.local/state" \
      PATH="${home}/shim:${PATH}" bash "${REPO}/install.sh" 2>&1)"
rc=$?
check "B1 install stops on an unreadable theme" "${rc}" "1"
check "B2 saved preference kept" "$(cat "${state}/gtk-theme")" "'Yaru-dark'"
check "B3 other checkout's tag kept" "$(cat "${state}/gtk-theme.install")" "/old/checkout"

# --- B4: a known change still drops the stale record and its marker -------
home="${TMP}/b2"
stub_env "${home}"
state="${home}/.local/state/liquid-glass-gtk"
mkdir -p "${state}" "${home}/.config/gtk-3.0" "${home}/.config/gtk-4.0"
printf "'Yaru-dark'\n" > "${state}/gtk-theme"
printf '/old/checkout\n' > "${state}/gtk-theme.install"
: > "${state}/gtk-theme.pending"
printf "'Adwaita'\n" > "${home}/.fake-theme"
HOME="${home}" XDG_STATE_HOME="${home}/.local/state" \
  PATH="${home}/shim:${PATH}" bash "${REPO}/install.sh" >/dev/null 2>&1
check "B4 stale record replaced" "$(cat "${state}/gtk-theme")" "'Adwaita'"
check "B5 superseded marker dropped" "$([ -e "${state}/gtk-theme.pending" ] && echo present || echo gone)" "gone"
check "B6 theme selected" "$(cat "${home}/.fake-theme")" "LiquidGlass"
check "B7 new record captured" "$(cat "${state}/gtk-theme")" "'Adwaita'"
check "B8 record tagged with this checkout" "$(cat "${state}/gtk-theme.install")" "${REPO}"

# --- C: the owed restore leaves a marker naming this checkout -------------
home="${TMP}/c"
stub_env "${home}"
state="${home}/.local/state/liquid-glass-gtk"
mkdir -p "${state}" "${home}/.config/gtk-3.0" "${home}/.config/gtk-4.0"
printf "'Yaru-dark'\n" > "${state}/gtk-theme"
printf '%s\n' "${REPO}" > "${state}/gtk-theme.install"
printf "'LiquidGlass'\n" > "${home}/.fake-theme"
out="$(HOME="${home}" XDG_STATE_HOME="${home}/.local/state" \
      GSETTINGS_SET_FAIL=1 PATH="${home}/shim:${PATH}" \
      bash "${REPO}/install.sh" --uninstall 2>&1)"
check "C1 uninstall reports the pending restore" \
  "$(printf '%s' "${out}" | grep -c 'Could not select')" "1"
check "C2 marker names this checkout" "$(cat "${state}/gtk-theme.pending" 2>/dev/null)" "${REPO}"
check "C3 saved preference kept" "$(cat "${state}/gtk-theme")" "'Yaru-dark'"

# --- D: a successful uninstall applies and clears the record --------------
home="${TMP}/d"
stub_env "${home}"
state="${home}/.local/state/liquid-glass-gtk"
mkdir -p "${state}" "${home}/.config/gtk-3.0" "${home}/.config/gtk-4.0"
printf "'Yaru-dark'\n" > "${state}/gtk-theme"
printf '%s\n' "${REPO}" > "${state}/gtk-theme.install"
printf "'LiquidGlass'\n" > "${home}/.fake-theme"
HOME="${home}" XDG_STATE_HOME="${home}/.local/state" \
  PATH="${home}/shim:${PATH}" bash "${REPO}/install.sh" --uninstall >/dev/null 2>&1
check "D1 previous theme restored" "$(cat "${home}/.fake-theme")" "'Yaru-dark'"
check "D2 record cleared" "$([ -e "${state}/gtk-theme" ] && echo present || echo gone)" "gone"
check "D3 marker cleared" "$([ -e "${state}/gtk-theme.pending" ] && echo present || echo gone)" "gone"

# --- E: another checkout's marker is left alone ----------------------------
home="${TMP}/e"
stub_env "${home}"
state="${home}/.local/state/liquid-glass-gtk"
mkdir -p "${state}" "${home}/.config/gtk-3.0" "${home}/.config/gtk-4.0"
printf "'Yaru-dark'\n" > "${state}/gtk-theme"
printf '%s\n' "${REPO}" > "${state}/gtk-theme.install"
printf '/old/checkout\n' > "${state}/gtk-theme.pending"
printf "'LiquidGlass'\n" > "${home}/.fake-theme"
out="$(HOME="${home}" XDG_STATE_HOME="${home}/.local/state" \
      PATH="${home}/shim:${PATH}" bash "${REPO}/install.sh" --uninstall 2>&1)"
check "E1 foreign marker survives" "$(cat "${state}/gtk-theme.pending")" "/old/checkout"
check "E2 no retry driven by the foreign marker" \
  "$(printf '%s' "${out}" | grep -c 'Leaving the restore marker of another checkout')" "1"

printf '\n%d passed, %d failed\n' "${PASS}" "${FAIL}"
[ "${FAIL}" -eq 0 ]
