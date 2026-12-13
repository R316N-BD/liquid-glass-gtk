#!/usr/bin/env python3
"""
Liquid Glass Runtime Profiler & Bottleneck Analyzer.
Collects real-time C/Cogl pipeline telemetry (/tmp/liquid-glass-profile.jsonl),
instantaneous gnome-shell CPU%/RSS from /proc, Intel GPU clock from sysfs,
and journalctl stability logs.
"""

import argparse
import json
import os
import signal
import subprocess
import sys
import time
from pathlib import Path

TRIGGER_PATH = Path("/tmp/liquid-glass-profile")
LOG_PATH = Path("/tmp/liquid-glass-profile.jsonl")


def detect_gpu_sensor():
    """Auto-detect GPU clock/busy sensor across Intel (i915/xe), AMD (amdgpu), and NVIDIA."""
    drm_root = Path("/sys/class/drm")
    if drm_root.is_dir():
        for card in sorted(drm_root.glob("card*")):
            if "-" in card.name:
                continue
            driver_link = card / "device" / "driver"
            try:
                driver = driver_link.resolve().name
            except Exception:
                driver = ""

            i915_freq = card / "gt_act_freq_mhz"
            if i915_freq.is_file():
                return {"label": f"Intel {driver or 'i915'}", "kind": "mhz_file", "path": i915_freq}

            xe_freq = card / "device" / "tile0" / "gt0" / "freq0" / "act_freq"
            if xe_freq.is_file():
                return {"label": "Intel Xe", "kind": "mhz_file", "path": xe_freq}

            if driver == "amdgpu":
                hwmon_freqs = sorted((card / "device" / "hwmon").glob("hwmon*/freq1_input"))
                busy_path = card / "device" / "gpu_busy_percent"
                if hwmon_freqs or busy_path.is_file():
                    return {
                        "label": "AMD Radeon (amdgpu)",
                        "kind": "amdgpu",
                        "freq_path": hwmon_freqs[0] if hwmon_freqs else None,
                        "busy_path": busy_path if busy_path.is_file() else None,
                    }

    try:
        out = subprocess.check_output(
            ["nvidia-smi", "--query-gpu=clocks.gr,utilization.gpu", "--format=csv,noheader,nounits"],
            text=True,
            stderr=subprocess.DEVNULL,
            timeout=1.0,
        ).strip()
        if out:
            return {"label": "NVIDIA", "kind": "nvidia"}
    except Exception:
        pass

    return {"label": "GPU", "kind": "none"}


def read_gpu_metrics(sensor):
    kind = sensor.get("kind")
    if kind == "mhz_file":
        try:
            return int(sensor["path"].read_text(encoding="utf-8").strip()), None
        except Exception:
            return None, None
    if kind == "amdgpu":
        mhz = None
        busy = None
        try:
            if sensor.get("freq_path"):
                mhz = int(int(sensor["freq_path"].read_text(encoding="utf-8").strip()) / 1_000_000)
        except Exception:
            pass
        try:
            if sensor.get("busy_path"):
                busy = int(sensor["busy_path"].read_text(encoding="utf-8").strip())
        except Exception:
            pass
        return mhz, busy
    if kind == "nvidia":
        try:
            out = subprocess.check_output(
                ["nvidia-smi", "--query-gpu=clocks.gr,utilization.gpu", "--format=csv,noheader,nounits"],
                text=True,
                stderr=subprocess.DEVNULL,
                timeout=1.0,
            ).strip().splitlines()[0]
            parts = [p.strip() for p in out.split(",")]
            return int(float(parts[0])), int(float(parts[1])) if len(parts) > 1 else None
        except Exception:
            return None, None
    return None, None


def find_gnome_shell_pid():
    try:
        out = subprocess.check_output(["pgrep", "-xo", "gnome-shell"], text=True).strip()
        return int(out) if out else None
    except Exception:
        return None


def read_proc_cpu_ticks(pid):
    try:
        data = Path(f"/proc/{pid}/stat").read_text(encoding="utf-8")
        rparen = data.rfind(")")
        fields = data[rparen + 2 :].split()
        # utime = field[11], stime = field[12] after state
        return int(fields[11]) + int(fields[12])
    except Exception:
        return None


def read_proc_rss_kb(pid):
    try:
        for line in Path(f"/proc/{pid}/status").read_text(encoding="utf-8").splitlines():
            if line.startswith("VmRSS:"):
                return int(line.split()[1])
    except Exception:
        pass
    return None


def read_journal_warnings(pid, seconds):
    if not pid:
        return []
    try:
        out = subprocess.check_output(
            [
                "journalctl",
                "-b",
                f"_PID={pid}",
                "--since",
                f"{seconds + 2} seconds ago",
                "--no-pager",
            ],
            text=True,
            stderr=subprocess.DEVNULL,
        )
        lines = []
        for line in out.splitlines():
            low = line.lower()
            if any(k in low for k in ("over 50", "cogl", "js error", "lagging", "critical")):
                lines.append(line)
        return lines
    except Exception:
        return []


def analyze_and_report(jsonl_path, sys_samples=None, journal_lines=None, gpu_label="GPU"):
    rows = []
    if Path(jsonl_path).is_file():
        for raw in Path(jsonl_path).read_text(encoding="utf-8", errors="ignore").splitlines():
            raw = raw.strip()
            if not raw:
                continue
            try:
                rows.append(json.loads(raw))
            except json.JSONDecodeError:
                continue

    print("\n============================================================")
    print("  RELATORIO DE DEPURACAO & GARGALOS — LIQUID GLASS")
    print("============================================================")

    if sys_samples:
        cpus = [s["cpu_pct"] for s in sys_samples if s["cpu_pct"] is not None]
        rss_vals = [s["rss_kb"] for s in sys_samples if s["rss_kb"] is not None]
        gpus = [s["gpu_mhz"] for s in sys_samples if s["gpu_mhz"] is not None]
        busys = [s["gpu_busy"] for s in sys_samples if s.get("gpu_busy") is not None]

        print(f"\n[1] Sistema (gnome-shell + {gpu_label})")
        if cpus:
            print(f"  CPU% instantanea : media {sum(cpus)/len(cpus):.1f}% | pico {max(cpus):.1f}%")
        if rss_vals:
            delta_mb = (rss_vals[-1] - rss_vals[0]) / 1024.0
            print(
                f"  Memoria RSS      : {rss_vals[0]/1024:.1f} MiB -> {rss_vals[-1]/1024:.1f} MiB "
                f"(delta {delta_mb:+.2f} MiB)"
            )
        if gpus:
            print(f"  GPU Clock        : media {sum(gpus)/len(gpus):.0f} MHz | pico {max(gpus)} MHz")
        if busys:
            print(f"  GPU Uso          : media {sum(busys)/len(busys):.0f}% | pico {max(busys)}%")
        j_count = len(journal_lines) if journal_lines else 0
        print(f"  Erros/Avisos Log : {j_count}")
        if journal_lines:
            for line in journal_lines[:5]:
                print(f"    ! {line}")

    if not rows:
        print("\n[2] Telemetria C/Cogl: nenhum dado coletado.")
        print("  Dica: certifique-se de rodar ./install.sh e fazer logout/login antes de perfilar,")
        print("  e mova janelas / abra menus durante a coleta para gerar frames.")
        return 0

    n = len(rows)
    tot_paints = sum(r.get("paint_calls", 0) for r in rows)
    tot_full = sum(r.get("full_blits", 0) for r in rows)
    tot_part = sum(r.get("partial_blits", 0) for r in rows)
    tot_cache = sum(r.get("cache_hits", 0) for r in rows)
    tot_ptr_skip = sum(r.get("pointer_skips", 0) for r in rows)
    tot_thr_skip = sum(r.get("throttle_skips", 0) for r in rows)
    tot_defers = sum(r.get("defers", 0) for r in rows)

    tot_b3 = sum(r.get("blur_3pass", 0) for r in rows)
    tot_b4 = sum(r.get("blur_4pass", 0) for r in rows)
    tot_bhit = sum(r.get("blur_cache_hits", 0) for r in rows)

    tot_blit_px = sum(r.get("blit_pixels", 0) for r in rows)
    tot_draw_px = sum(r.get("draw_pixels", 0) for r in rows)
    tot_cap_us = sum(r.get("cpu_capture_us", 0) for r in rows)
    tot_blur_us = sum(r.get("cpu_blur_us", 0) for r in rows)
    tot_draw_us = sum(r.get("cpu_draw_us", 0) for r in rows)
    max_paint_us = max(r.get("max_paint_us", 0) for r in rows)
    avg_effects = sum(r.get("active_effects", 0) for r in rows) / n

    blur_total = tot_b3 + tot_b4 + tot_bhit
    blur_hit_rate = (100.0 * tot_bhit / blur_total) if blur_total > 0 else 0.0
    blit_mpix_s = (tot_blit_px / 1e6) / n
    draw_mpix_s = (tot_draw_px / 1e6) / n

    print(f"\n[2] Pipeline C/Cogl ({n}s coletados | media {avg_effects:.1f} efeitos ativos)")
    print(f"  Paints/s         : {tot_paints/n:.1f}/s (total {tot_paints})")
    if tot_paints > 0:
        print(
            f"  CPU por paint    : capture {tot_cap_us/tot_paints:.1f} us | "
            f"blur {tot_blur_us/tot_paints:.1f} us | draw {tot_draw_us/tot_paints:.1f} us "
            f"| pico {max_paint_us} us"
        )

    print("\n[3] Eficiencia de Cache & Otimizacoes")
    print(f"  Blur cache hits  : {blur_hit_rate:.1f}% ({tot_bhit}/{blur_total} reutilizados)")
    print(f"  Blur passes      : 3-pass={tot_b3} | 4-pass={tot_b4}")
    print(
        f"  Blits/s          : full={tot_full/n:.1f}/s | partial={tot_part/n:.1f}/s | "
        f"cache_hits={tot_cache/n:.1f}/s"
    )
    print(
        f"  Skips/Defers     : pointer_skips={tot_ptr_skip} | throttle_skips={tot_thr_skip} | "
        f"defers={tot_defers}"
    )

    print(f"\n[4] Fill-Rate GPU ({gpu_label})")
    print(f"  Blit throughput  : {blit_mpix_s:.1f} MPix/s")
    print(f"  Draw throughput  : {draw_mpix_s:.1f} MPix/s")

    print("\n[5] Diagnostico Automatico de Gargalos")
    issues = []
    if draw_mpix_s > 150.0:
        issues.append(
            f"ALTO FILL-RATE GPU ({draw_mpix_s:.1f} MPix/s): muitas janelas grandes visiveis simultaneamente "
            "pressionam a largura de banda da GPU."
        )
    if (tot_full / n) > 10.0:
        issues.append(
            f"MUITOS FULL BLITS ({tot_full/n:.1f}/s): janelas movendo/redimensionando ou invalidacoes frequentes."
        )
    if (tot_defers / n) > 5.0:
        issues.append(
            f"MUITOS DEFERS ({tot_defers/n:.1f}/s): oclusao/redraw_clip parcial forcando repaints extras."
        )
    if max_paint_us > 8000:
        issues.append(
            f"PICO DE CPU NO PAINT ({max_paint_us} us): travamento pontual na thread do compositor."
        )
    if sys_samples:
        rss_vals = [s["rss_kb"] for s in sys_samples if s["rss_kb"] is not None]
        if len(rss_vals) >= 2 and ((rss_vals[-1] - rss_vals[0]) / 1024.0) > 15.0:
            issues.append("CRESCIMENTO DE RSS > 15 MiB na janela: verificar alocacao/vazamento de FBOs.")

    if not issues:
        print("  OK: Nenhum gargalo critico detectado na janela medida.")
    else:
        for item in issues:
            print(f"  - {item}")
    print("")
    return 0


def main():
    parser = argparse.ArgumentParser(description="Liquid Glass Runtime Profiler & Bottleneck Analyzer")
    parser.add_argument("--duration", type=int, default=15, help="Duracao da coleta ao vivo em segundos (padrao: 15)")
    parser.add_argument("--analyze", type=str, default="", help="Analisa um arquivo .jsonl existente sem coleta ao vivo")
    parser.add_argument("--keep-log", action="store_true", help="Mantem /tmp/liquid-glass-profile.jsonl apos finalizar")
    args = parser.parse_args()

    if args.analyze:
        return analyze_and_report(args.analyze)

    pid = find_gnome_shell_pid()
    if not pid:
        print("ERRO: processo gnome-shell nao encontrado.", file=sys.stderr)
        return 1

    clk_tck = os.sysconf("SC_CLK_TCK")
    num_cpus = os.cpu_count() or 1
    gpu_sensor = detect_gpu_sensor()
    sys_samples = []

    def cleanup(*_args):
        try:
            TRIGGER_PATH.unlink(missing_ok=True)
        except Exception:
            pass

    signal.signal(signal.SIGINT, cleanup)
    signal.signal(signal.SIGTERM, cleanup)

    try:
        LOG_PATH.unlink(missing_ok=True)
        TRIGGER_PATH.write_text("1\n", encoding="utf-8")
        print(f"Perfilando gnome-shell (PID {pid}) por {args.duration}s... Interaja com janelas/menus agora.")

        prev_ticks = read_proc_cpu_ticks(pid)
        prev_time = time.monotonic()

        for sec in range(args.duration):
            time.sleep(1.0)
            now_ticks = read_proc_cpu_ticks(pid)
            now_time = time.monotonic()
            cpu_pct = None
            if prev_ticks is not None and now_ticks is not None and now_time > prev_time:
                dt_ticks = now_ticks - prev_ticks
                dt_sec = now_time - prev_time
                cpu_pct = (dt_ticks / clk_tck) / (dt_sec * num_cpus) * 100.0
            prev_ticks = now_ticks
            prev_time = now_time

            rss_kb = read_proc_rss_kb(pid)
            gpu_mhz, gpu_busy = read_gpu_metrics(gpu_sensor)
            sys_samples.append({
                "cpu_pct": cpu_pct,
                "rss_kb": rss_kb,
                "gpu_mhz": gpu_mhz,
                "gpu_busy": gpu_busy,
            })
            cpu_str = f"{cpu_pct:.1f}%" if cpu_pct is not None else "n/a"
            rss_str = f"{rss_kb/1024:.1f} MiB" if rss_kb is not None else "n/a"
            gpu_str = f"{gpu_mhz} MHz" if gpu_mhz is not None else "n/a"
            if gpu_busy is not None:
                gpu_str = f"{gpu_str} ({gpu_busy}%)"
            print(f"  [{sec + 1:2d}/{args.duration}] CPU={cpu_str} | RSS={rss_str} | GPU={gpu_str}")
    finally:
        cleanup()

    journal_lines = read_journal_warnings(pid, args.duration)
    rc = analyze_and_report(
        LOG_PATH,
        sys_samples=sys_samples,
        journal_lines=journal_lines,
        gpu_label=gpu_sensor.get("label", "GPU"),
    )
    if not args.keep_log:
        try:
            LOG_PATH.unlink(missing_ok=True)
        except Exception:
            pass
    return rc


if __name__ == "__main__":
    sys.exit(main())
