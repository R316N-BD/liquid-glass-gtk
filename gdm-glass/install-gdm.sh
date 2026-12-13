#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
SCHEMA_DIR="${REPO_DIR}/gnome-shell-extension/liquid-glass@liquidglass.local/schemas"
CSS_APPEND="${SCRIPT_DIR}/gdm-liquid-glass.css"
GRESOURCE_TARGET="/usr/share/gnome-shell/gnome-shell-theme.gresource"
GRESOURCE_BACKUP="${GRESOURCE_TARGET}.liquid-glass.bak"
GRESOURCE_SHA="${GRESOURCE_BACKUP}.sha256"
CACHE_DIR="/var/cache/liquid-glass-gdm"
LAST_SYNC_SHA="${CACHE_DIR}/last-sync.sha256"

DRY_RUN=0
WALLPAPER_PATH=""
SYNC_FILE=""

usage() {
  cat <<EOF
Usage: $0 [--dry-run] [--wallpaper /path/to/image] [--from-sync-file /path/to/gdm-sync.json]

Options:
  --dry-run                 Extract, build, and validate the GDM GResource in /tmp without modifying the system.
  --wallpaper <path>        Custom wallpaper to pre-blur & diffuse for the GDM login backdrop.
  --from-sync-file <path>   Read blur_radius, saturation, reduced_transparency, and wallpaper from JSON.
  -h, --help                Show this help message.
EOF
}

while [ $# -gt 0 ]; do
  case "$1" in
    --dry-run)
      DRY_RUN=1
      shift
      ;;
    --wallpaper)
      [ $# -ge 2 ] || { echo "Error: --wallpaper requires a path." >&2; exit 1; }
      WALLPAPER_PATH="$2"
      shift 2
      ;;
    --from-sync-file)
      [ $# -ge 2 ] || { echo "Error: --from-sync-file requires a path." >&2; exit 1; }
      SYNC_FILE="$2"
      shift 2
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "Unknown option: $1" >&2
      usage
      exit 1
      ;;
  esac
done

for cmd in gresource glib-compile-resources sha256sum magick python3; do
  if ! command -v "$cmd" >/dev/null 2>&1; then
    echo "Error: required tool '$cmd' not found." >&2
    exit 1
  fi
done

if [ ! -f "${CSS_APPEND}" ]; then
  echo "Error: missing ${CSS_APPEND}" >&2
  exit 1
fi

if [ "${DRY_RUN}" -eq 0 ] && [ "${EUID}" -ne 0 ]; then
  echo "Error: run with sudo to update ${GRESOURCE_TARGET} (or pass --dry-run to test safely)." >&2
  exit 1
fi

read_ext_setting() {
  local key="$1"
  local fallback="$2"
  local val=""

  if [ -d "${SCHEMA_DIR}" ] && command -v gsettings >/dev/null 2>&1; then
    if [ -n "${SUDO_USER:-}" ]; then
      val="$(sudo -u "${SUDO_USER}" gsettings --schemadir "${SCHEMA_DIR}" get org.gnome.shell.extensions.liquid-glass "${key}" 2>/dev/null || true)"
    else
      val="$(gsettings --schemadir "${SCHEMA_DIR}" get org.gnome.shell.extensions.liquid-glass "${key}" 2>/dev/null || true)"
    fi
  fi

  if [ -n "${val}" ]; then
    printf '%s\n' "${val}"
  else
    printf '%s\n' "${fallback}"
  fi
}

resolve_gsettings_wallpaper() {
  local uri=""
  if [ -n "${SUDO_USER:-}" ] && command -v gsettings >/dev/null 2>&1; then
    uri="$(sudo -u "${SUDO_USER}" gsettings get org.gnome.desktop.background picture-uri-dark 2>/dev/null || true)"
    if [ -z "${uri}" ] || [ "${uri}" = "''" ]; then
      uri="$(sudo -u "${SUDO_USER}" gsettings get org.gnome.desktop.background picture-uri 2>/dev/null || true)"
    fi
  elif command -v gsettings >/dev/null 2>&1; then
    uri="$(gsettings get org.gnome.desktop.background picture-uri-dark 2>/dev/null || true)"
    if [ -z "${uri}" ] || [ "${uri}" = "''" ]; then
      uri="$(gsettings get org.gnome.desktop.background picture-uri 2>/dev/null || true)"
    fi
  fi

  uri="${uri#\'}"
  uri="${uri%\'}"
  uri="${uri#file://}"
  printf '%s\n' "${uri}"
}

RAW_BLUR="$(read_ext_setting blur-radius 12.0)"
RAW_SAT="$(read_ext_setting saturation 1.18)"
RAW_REDUCED="$(read_ext_setting reduced-transparency false)"
RAW_WP="${WALLPAPER_PATH}"
if [ -z "${RAW_WP}" ]; then
  RAW_WP="$(resolve_gsettings_wallpaper)"
fi

# Strictly validate all parameters (and optional sync JSON) via Python — never eval untrusted input
mapfile -t RESOLVED < <(python3 - "${SYNC_FILE}" "${WALLPAPER_PATH}" "${RAW_BLUR}" "${RAW_SAT}" "${RAW_REDUCED}" "${RAW_WP}" <<'PY'
import json, os, sys

sync_file, cli_wp, raw_blur, raw_sat, raw_reduced, raw_wp = sys.argv[1:7]

def clamp(v, lo, hi):
    return max(lo, min(hi, v))

def valid_image(path):
    if not path or not os.path.isabs(path):
        return ""
    real = os.path.realpath(path)
    if not os.path.isfile(real):
        return ""
    ext = os.path.splitext(real)[1].lower()
    if ext not in {".jpg", ".jpeg", ".png", ".webp", ".jxl"}:
        return ""
    try:
        if os.path.getsize(real) > 52428800:
            return ""
    except OSError:
        return ""
    return real

blur_radius = 12.0
saturation = 1.18
reduced = False
wp = valid_image(raw_wp)

try:
    blur_radius = clamp(float(raw_blur), 0.0, 24.0)
except Exception:
    pass
try:
    saturation = clamp(float(raw_sat), 0.80, 1.60)
except Exception:
    pass
if str(raw_reduced).strip().lower() == "true":
    reduced = True

if sync_file and os.path.isfile(sync_file) and os.path.getsize(sync_file) > 0:
    try:
        with open(sync_file, "r", encoding="utf-8") as fh:
            data = json.load(fh)
        if isinstance(data, dict):
            if "blur_radius" in data and isinstance(data["blur_radius"], (int, float)) and not isinstance(data["blur_radius"], bool):
                blur_radius = clamp(float(data["blur_radius"]), 0.0, 24.0)
            if "saturation" in data and isinstance(data["saturation"], (int, float)) and not isinstance(data["saturation"], bool):
                saturation = clamp(float(data["saturation"]), 0.80, 1.60)
            if "reduced_transparency" in data and isinstance(data["reduced_transparency"], bool):
                reduced = data["reduced_transparency"]
            if not cli_wp and isinstance(data.get("wallpaper"), str):
                candidate = valid_image(data["wallpaper"])
                if candidate:
                    wp = candidate
                else:
                    wp = valid_image(raw_wp)
    except Exception as exc:
        print(f"Warning: ignoring invalid sync file ({exc})", file=sys.stderr)

blur_sigma = round(max(0.0, blur_radius * 2.2), 2)
sat_pct = int(round(saturation * 100.0))
bright_pct = 68 if reduced else 82

print(f"{blur_radius:.2f}")
print(f"{saturation:.2f}")
print("true" if reduced else "false")
print(f"{blur_sigma:.2f}")
print(f"{sat_pct}")
print(f"{bright_pct}")
print(wp)
PY
)

BLUR_RADIUS="${RESOLVED[0]}"
SATURATION="${RESOLVED[1]}"
REDUCED_TRANSP="${RESOLVED[2]}"
BLUR_SIGMA="${RESOLVED[3]}"
SAT_PCT="${RESOLVED[4]}"
BRIGHT_PCT="${RESOLVED[5]}"
VALID_WP="${RESOLVED[6]}"

echo "Syncing GDM backdrop: blur-radius=${BLUR_RADIUS} (sigma=${BLUR_SIGMA}), saturation=${SATURATION} (${SAT_PCT}%), reduced-transparency=${REDUCED_TRANSP} (bright=${BRIGHT_PCT}%)"

# Idempotency check (skip heavy rebuild if nothing changed)
CSS_SHA="$(sha256sum "${CSS_APPEND}" | awk '{print $1}')"
WP_SHA="fallback"
if [ -n "${VALID_WP}" ]; then
  WP_SHA="$(sha256sum "${VALID_WP}" | awk '{print $1}')"
fi
STATE_HASH="$(printf '%s\n' "${BLUR_SIGMA}|${SAT_PCT}|${BRIGHT_PCT}|${WP_SHA}|${CSS_SHA}" | sha256sum | awk '{print $1}')"

if [ "${DRY_RUN}" -eq 0 ] && [ -f "${LAST_SYNC_SHA}" ]; then
  PREV_HASH="$(cat "${LAST_SYNC_SHA}" 2>/dev/null || true)"
  if [ "${PREV_HASH}" = "${STATE_HASH}" ] && [ -f "${GRESOURCE_BACKUP}" ]; then
    echo "GDM theme already up to date (hash=${STATE_HASH:0:12}); skipping rebuild."
    exit 0
  fi
fi

SOURCE_GRESOURCE="${GRESOURCE_TARGET}"
if [ -f "${GRESOURCE_BACKUP}" ]; then
  SOURCE_GRESOURCE="${GRESOURCE_BACKUP}"
fi

if [ ! -f "${SOURCE_GRESOURCE}" ]; then
  echo "Error: ${SOURCE_GRESOURCE} not found." >&2
  exit 1
fi

WORK_DIR="$(mktemp -d /tmp/gdm-glass-XXXXXX)"
trap 'rm -rf "${WORK_DIR}"' EXIT

THEME_DIR="${WORK_DIR}/theme"
mkdir -p "${THEME_DIR}"

# 1. Extract all original resources from the pristine backup (or current GResource)
mapfile -t RESOURCE_PATHS < <(gresource list "${SOURCE_GRESOURCE}")
if [ "${#RESOURCE_PATHS[@]}" -eq 0 ]; then
  echo "Error: no resources listed in ${SOURCE_GRESOURCE}." >&2
  exit 1
fi

for res_path in "${RESOURCE_PATHS[@]}"; do
  rel_name="${res_path#/org/gnome/shell/theme/}"
  mkdir -p "${THEME_DIR}/$(dirname "${rel_name}")"
  gresource extract "${SOURCE_GRESOURCE}" "${res_path}" > "${THEME_DIR}/${rel_name}"
done

# 2. Generate pre-blurred & calibrated wallpaper
BG_OUT="${THEME_DIR}/gdm-liquid-glass-bg.jpg"
if [ -n "${VALID_WP}" ]; then
  echo "Using wallpaper: ${VALID_WP}"
  magick "${VALID_WP}" \
    -resize "1920x1080^" -gravity center -extent 1920x1080 \
    -blur "0x${BLUR_SIGMA}" -modulate "${BRIGHT_PCT},${SAT_PCT},100" -quality 90 "${BG_OUT}"
else
  echo "No valid wallpaper found; generating soft dark glass gradient backdrop."
  magick -size 1920x1080 radial-gradient:"#1e2b42-#0d111a" \
    -blur 0x18 -quality 90 "${BG_OUT}"
fi

# 3. Append Liquid Glass GDM styles to dark & light stylesheets (leave high-contrast untouched)
for css_name in gnome-shell-dark.css gnome-shell-light.css; do
  if [ -f "${THEME_DIR}/${css_name}" ]; then
    printf '\n' >> "${THEME_DIR}/${css_name}"
    cat "${CSS_APPEND}" >> "${THEME_DIR}/${css_name}"
  fi
done

# 4. Write gnome-shell-theme.gresource.xml and compile
XML_FILE="${THEME_DIR}/gnome-shell-theme.gresource.xml"
{
  echo '<?xml version="1.0" encoding="UTF-8"?>'
  echo '<gresources>'
  echo '  <gresource prefix="/org/gnome/shell/theme">'
  for res_path in "${RESOURCE_PATHS[@]}"; do
    rel_name="${res_path#/org/gnome/shell/theme/}"
    echo "    <file>${rel_name}</file>"
  done
  echo '    <file>gdm-liquid-glass-bg.jpg</file>'
  echo '  </gresource>'
  echo '</gresources>'
} > "${XML_FILE}"

OUT_GRESOURCE="${WORK_DIR}/gnome-shell-theme.gresource"
glib-compile-resources --sourcedir="${THEME_DIR}" --target="${OUT_GRESOURCE}" "${XML_FILE}"

echo "Compiled resources:"
gresource list "${OUT_GRESOURCE}"

if [ "${DRY_RUN}" -eq 1 ]; then
  echo ""
  echo "Dry-run succeeded! System GResource was NOT modified."
  exit 0
fi

# 5. Mandatory backup (never overwrite existing pristine backup)
if [ ! -f "${GRESOURCE_BACKUP}" ]; then
  cp -p "${GRESOURCE_TARGET}" "${GRESOURCE_BACKUP}"
  sha256sum "${GRESOURCE_BACKUP}" > "${GRESOURCE_SHA}"
  echo "Pristine backup saved: ${GRESOURCE_BACKUP}"
else
  echo "Existing backup preserved: ${GRESOURCE_BACKUP}"
fi

# 6. Atomic replacement & state hash update
TMP_INSTALL="${GRESOURCE_TARGET}.tmp.$$"
cp "${OUT_GRESOURCE}" "${TMP_INSTALL}"
chmod 0644 "${TMP_INSTALL}"
mv -f "${TMP_INSTALL}" "${GRESOURCE_TARGET}"

mkdir -p "${CACHE_DIR}"
printf '%s\n' "${STATE_HASH}" > "${LAST_SYNC_SHA}"

echo ""
echo "GDM Liquid Glass installed to ${GRESOURCE_TARGET}."
echo "To verify: log out or reboot to the GDM login screen."
echo "To restore from desktop or TTY (Ctrl+Alt+F3): sudo ${SCRIPT_DIR}/restore-gdm.sh"
