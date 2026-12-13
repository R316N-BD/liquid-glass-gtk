#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
INSTALL_SCRIPT="${SCRIPT_DIR}/install-gdm.sh"
TARGET_USER="${SUDO_USER:-}"

if [ "${1:-}" = "--user" ] && [ $# -ge 2 ]; then
  TARGET_USER="$2"
fi

if [ "${EUID}" -ne 0 ]; then
  echo "Error: run with sudo to install systemd auto-sync units." >&2
  exit 1
fi

if [ -z "${TARGET_USER}" ] || [ "${TARGET_USER}" = "root" ]; then
  echo "Error: could not determine target desktop user. Pass --user <username>." >&2
  exit 1
fi

USER_HOME="$(getent passwd "${TARGET_USER}" | cut -d: -f6)"
if [ -z "${USER_HOME}" ] || [ ! -d "${USER_HOME}" ]; then
  echo "Error: home directory for '${TARGET_USER}' not found." >&2
  exit 1
fi

SYNC_DIR="${USER_HOME}/.cache/liquid-glass"
SYNC_FILE="${SYNC_DIR}/gdm-sync.json"

sudo -u "${TARGET_USER}" mkdir -p "${SYNC_DIR}"
if [ ! -f "${SYNC_FILE}" ]; then
  sudo -u "${TARGET_USER}" touch "${SYNC_FILE}"
fi

cat > /etc/systemd/system/liquid-glass-gdm-sync.service <<EOF
[Unit]
Description=Liquid Glass GDM Theme Auto-Sync
After=local-fs.target

[Service]
Type=oneshot
Nice=15
IOSchedulingClass=idle
NoNewPrivileges=yes
ExecStart=${INSTALL_SCRIPT} --from-sync-file ${SYNC_FILE}
EOF

cat > /etc/systemd/system/liquid-glass-gdm-sync.path <<EOF
[Unit]
Description=Watch Liquid Glass settings & wallpaper for GDM Auto-Sync

[Path]
PathModified=${SYNC_FILE}

[Install]
WantedBy=multi-user.target
EOF

chmod 0644 /etc/systemd/system/liquid-glass-gdm-sync.service \
           /etc/systemd/system/liquid-glass-gdm-sync.path

systemctl daemon-reload
systemctl enable --now liquid-glass-gdm-sync.path

# Run initial sync immediately (with SUDO_USER preserved)
SUDO_USER="${TARGET_USER}" "${INSTALL_SCRIPT}" --from-sync-file "${SYNC_FILE}"

echo ""
echo "Automatic GDM sync enabled!"
echo "Watching: ${SYNC_FILE}"
echo "Whenever you change blur, saturation, reduced-transparency, or wallpaper, GDM will update automatically in ~3s."
echo "To remove auto-sync: sudo ${SCRIPT_DIR}/remove-auto-sync.sh"
