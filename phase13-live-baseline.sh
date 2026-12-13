#!/usr/bin/env bash
set -u

CENARIO="${1:?Uso: $0 nome_do_cenario}"
DURACAO=15

echo "========================================"
echo "CENARIO: $CENARIO"
echo "DATA: $(date '+%Y-%m-%d %H:%M:%S %Z')"
echo "========================================"

PID="$(pgrep -xo gnome-shell || true)"
if [[ -z "$PID" ]]; then
    echo "ERRO: GNOME Shell não encontrado."
    exit 1
fi

echo "PID: $PID"
for i in $(seq 1 "$DURACAO"); do
    ps -p "$PID" -o pid,%cpu,%mem,rss,vsz,nlwp,stat --no-headers
    printf "GPU_ACT_MHZ="
    cat /sys/class/drm/card1/gt_act_freq_mhz 2>/dev/null || echo unavailable
    sleep 1
done

echo
echo "=== ESTABILIDADE ==="
journalctl -b _PID="$PID" --since "20 seconds ago" --no-pager 2>/dev/null | \
    grep -iE 'shader|program|liquid|cogl|lagging|error|warning' || true

echo
echo "=== FIM: $CENARIO ==="
