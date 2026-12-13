#!/usr/bin/env bash
set -euo pipefail

if [ "${EUID}" -ne 0 ]; then
  echo "Error: run with sudo to remove systemd auto-sync units." >&2
  exit 1
fi

systemctl disable --now liquid-glass-gdm-sync.path 2>/dev/null || true
systemctl stop liquid-glass-gdm-sync.service 2>/dev/null || true

rm -f /etc/systemd/system/liquid-glass-gdm-sync.path \
      /etc/systemd/system/liquid-glass-gdm-sync.service
rm -rf /var/cache/liquid-glass-gdm

systemctl daemon-reload

echo "Automatic GDM sync removed."
echo "To also restore the stock GDM theme: sudo $(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/restore-gdm.sh"
