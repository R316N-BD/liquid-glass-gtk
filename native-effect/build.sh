#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
EXT_LIB_DIR="${REPO_DIR}/gnome-shell-extension/liquid-glass@liquidglass.local/lib"

if command -v flock >/dev/null 2>&1; then
  exec 9>/tmp/liquid-glass-build.lock
  flock 9
fi

meson setup "${BUILD_DIR}" "${SCRIPT_DIR}" --wipe 2>/dev/null || meson setup "${BUILD_DIR}" "${SCRIPT_DIR}"
ninja -C "${BUILD_DIR}"

mkdir -p "${EXT_LIB_DIR}"
# Atomic replacement (new inode) to avoid corrupting the .so mapped in gnome-shell memory
cp -f "${BUILD_DIR}/libliquidglass.so" "${EXT_LIB_DIR}/libliquidglass.so.tmp"
mv -f "${EXT_LIB_DIR}/libliquidglass.so.tmp" "${EXT_LIB_DIR}/libliquidglass.so"
cp -f "${BUILD_DIR}/LiquidGlass-1.0.typelib" "${EXT_LIB_DIR}/LiquidGlass-1.0.typelib.tmp"
mv -f "${EXT_LIB_DIR}/LiquidGlass-1.0.typelib.tmp" "${EXT_LIB_DIR}/LiquidGlass-1.0.typelib"

echo "Native module built in: ${EXT_LIB_DIR}"
