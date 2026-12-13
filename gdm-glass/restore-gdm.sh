#!/usr/bin/env bash
set -euo pipefail

GRESOURCE_TARGET="/usr/share/gnome-shell/gnome-shell-theme.gresource"
GRESOURCE_BACKUP="${GRESOURCE_TARGET}.liquid-glass.bak"
GRESOURCE_SHA="${GRESOURCE_BACKUP}.sha256"

if [ "${EUID}" -ne 0 ]; then
  echo "Error: run with sudo (or as root from TTY) to restore ${GRESOURCE_TARGET}." >&2
  exit 1
fi

if [ ! -f "${GRESOURCE_BACKUP}" ]; then
  echo "Error: backup not found at ${GRESOURCE_BACKUP}." >&2
  echo "On Arch Linux, you can reinstall the original file with: sudo pacman -S gnome-shell" >&2
  exit 1
fi

if [ -f "${GRESOURCE_SHA}" ]; then
  sha256sum -c "${GRESOURCE_SHA}"
fi

TMP_RESTORE="${GRESOURCE_TARGET}.restore.$$"
cp -p "${GRESOURCE_BACKUP}" "${TMP_RESTORE}"
chmod 0644 "${TMP_RESTORE}"
mv -f "${TMP_RESTORE}" "${GRESOURCE_TARGET}"

echo "Original GDM GResource restored: ${GRESOURCE_TARGET}"
echo "Restart GDM or reboot if needed: sudo systemctl restart gdm"
