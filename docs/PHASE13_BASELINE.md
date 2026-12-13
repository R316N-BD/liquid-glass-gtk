# Phase 13 — Performance & Stability Baseline

**Recorded:** 2026-12-09  
**Target Hardware:** Intel Core (4 CPUs, `7806 MiB` RAM) + Intel HD Graphics 3000 (`SNB GT2`, OpenGL 3.3 / GLSL 3.30, no Vulkan / no AVX2)  
**Rule:** Strict separation between real measured data, analytical code-derived memory math, and unverified live-GUI scenarios. No code, shaders, CSS, or settings were modified.

---

## 1. Tooling Availability & Environment Limitations

| Tool / Interface | Status | Notes |
|---|---|---|
| `lscpu`, `free`, `lspci`, `journalctl`, `coredumpctl` | Available | Executed directly |
| `eglinfo` (GBM / Surfaceless / Device), `sysprof-cli` | Available | `eglinfo` succeeded on GBM/Device (`Intel HD Graphics 3000`) |
| `/sys/class/drm/card1/gt_*_freq_mhz` | Available | Read live GPU frequency bounds (`850`–`1100 MHz`) |
| `intel_gpu_top`, `perf` | Missing | Not installed; not installed in this step |
| `ps -C gnome-shell`, `gnome-extensions info`, Wayland `eglinfo` | Limited by sandbox | Terminal sandbox lacks `XDG_RUNTIME_DIR` and host PID namespace (`gnome-shell[1554]` runs on host) |

---

## 2. Real Observed System, OpenGL 3.3 & Stability Baseline

- **CPU & RAM (`lscpu`, `free -m`):**
  - `4` online CPUs (`0-3`).
  - RAM: `7806 MiB` total, `5312 MiB` used, `1056 MiB` free, `2232 MiB` buff/cache, `2493 MiB` available; Swap: `3902 MiB` total, `2421 MiB` used.
- **GPU & OpenGL (`lspci`, `eglinfo -B`, DRM sysfs):**
  - Controller: `Intel Corporation 2nd Generation Core Processor Family Integrated Graphics Controller (rev 09)`.
  - Renderer: `Mesa Intel(R) HD Graphics 3000 (SNB GT2)` (`Mesa 26.3.1-arch1.3`).
  - Supported APIs: `OpenGL 3.3 (Core & Compatibility)` / `GLSL 3.30`, `OpenGL ES 3.0` / `GLSL ES 3.00`. (Vulkan not used/required.)
  - GPU Clocks: `gt_min=850 MHz`, `gt_RPn=850 MHz`, `gt_RP1=850 MHz`, `gt_cur=850 MHz`, `gt_act=850 MHz`, `gt_max=1100 MHz`, `gt_boost=1100 MHz`.
- **GNOME Shell Stability (`journalctl -b /usr/bin/gnome-shell`, `coredumpctl`):**
  - **Key finding (`20:19:51`, `gnome-shell[1554]`):**
    - `Over 50 separate fragment shaders have been generated which is very unusual, so something is probably wrong!`
    - `Over 50 separate programs have been generated which is very unusual, so something is probably wrong!`
    - **Root cause in `native-effect/liquid-glass-effect.c`:** `ensure_pipelines()` creates 3 new `CoglPipeline` + `CoglSnippet` objects per `LiquidGlassEffect` instance instead of cloning a shared template `CoglPipeline`, causing shader/program proliferation across open windows.
  - `22:02:32`: `libinput error: event3 - HS6209 HP150 Wireless Mouse Mouse: client bug: event processing lagging behind by 23ms, your system is too slow`.
  - **Coredumps:** `0` crashes after `17:52:36` (all earlier crashes occurred prior to atomic `.so` replacement and `redraw_clip` fixes).

---

## 3. Analytical Render-Target & Blur Pass Cost (`liquid-glass-effect.c`)

- **Render Targets per Window (`LgRenderTarget`, `RGBA8` = `4` B/px):**
  - `bg` (`W × H`) + `down1` (`W/2 × H/2`) + `down2` (`W/4 × H/4`) + `up1` (`W/2 × H/2`) = `1.5625 × W × H × 4` = **`6.25 × W × H` bytes** per window.
  - Example (`1280×720`): `~5.50 MiB` per window (`~27.5 MiB` for 5 windows). Example (`1920×1080`): `~12.36 MiB` per window.
- **GPU Passes per Dirty Window Paint:**
  - `1` `cogl_framebuffer_blit` (full or partial `redraw_clip` intersection) + `2` Dual Kawase downsample passes + `1` upsample pass + `1` final SDF/refraction/CA/specular/glow pass.
  - When `redraw_clip` does not intersect the window (`bw <= 0 || bh <= 0`), Dual Kawase passes are skipped and `up1.tex` is reused.

---

## 4. Host 7-Scenario Telemetry (`phase13-live-baseline.sh`, `gnome-shell` PID `1554`)

Executed sequentially on the host (`2026-12-09 22:40:32 -03` to `22:42:18 -03`, `15` samples × `1s` per scenario = `105` samples):

| Scenario | `gnome-shell` RSS Range (KiB) | `%CPU` (ps) | `NLWP` (Threads) | `GPU_ACT_MHZ` (15 samples) | `journalctl` Errors/Warnings |
|---|---:|---:|---:|---|---|
| `1_idle` | `216,508`–`216,692` | `15.0%` | `24` | `1000` (1×), `850` (14×) | `0` |
| `2_panel_quicksettings` | `216,520`–`216,584` | `15.0%` | `21` | `1100` (1×), `900` (1×), `850` (13×) | `0` |
| `3_calendar_notifications` | `216,588`–`217,784` | `15.0%` | `21`–`24` | `1100` (1×), `900` (1×), `850` (13×) | `0` |
| `4_overview_appgrid` | `217,348`–`217,580` | `14.9%`–`15.0%` | `22`–`24` | `1100` (5×), `1000` (1×), `850` (9×) | `0` |
| `5_dock_alt_tab` | `217,376`–`217,676` | `14.9%` | `22`–`23` | `850` (15×) | `0` |
| `6_touch_glow` | `217,376` | `14.9%` | `21`–`23` | `1100` (1×), `850` (14×) | `0` |
| `7_ext_disabled` | `216,644`–`216,652` | `14.9%` | `21` | `1100` (1×), `900` (1×), `850` (13×) | `0` |

**Observations & Measurement Caveats:**
- **RSS stability:** `gnome-shell` RSS stayed tightly bounded (`~211.4–212.7 MiB`), with zero memory runaway across the `105s` run.
- **GPU boost signal:** `4_overview_appgrid` triggered the most frequent `1100 MHz` GPU boosts (`5/15` samples + `1/15` at `1000 MHz`).
- **Stability:** `0` shader/program warnings, `0` Cogl errors, and `0` libinput lag warnings occurred during the `105s` run.
- **Caveats / Still Not Verified:**
  1. All 7 commands ran sequentially back-to-back (`15s` apart); `7_ext_disabled` still requires an explicit toggle-off confirmation if it was not manually disabled in between, and `6_touch_glow` requires continuous pointer motion over a glass window to stress `set_pointer()`.
  2. `ps -o %cpu` reports process-lifetime CPU average (`14.9%`–`15.0%`), not per-second delta CPU.
  3. `gt_act_freq_mhz` measures GPU clock frequency, not GPU `%` utilization; FPS and frame-time (`sysprof-cli` / Mutter profiler) remain **Not Verified**.

## 5. Shader & `CoglPipeline` Proliferation Investigation (Static + Diagnostic)

1. **Warning Origin:** Confirmed in `/usr/lib/mutter-51/libmutter-cogl-51.so` (`Over 50 separate %s have been generated which is very unusual, so something is probably wrong`), emitted at `20:19:51` on `gnome-shell[1554]` (`0` occurrences during the `105s` stable run at `22:40–22:42`).
2. **`LiquidGlassEffect` Instances (`extension.js`):** `1` instance per eligible `Meta.WindowActor` (`NORMAL`, `DIALOG`, `MODAL_DIALOG`, excluding terminals), plus new instances on `_rebuildWindowEffects()` or `disable()`/`enable()` cycles (including lock/unlock due to `"unlock-dialog"` in `session-modes`).
3. **`CoglPipeline` & `CoglSnippet` per Instance (`liquid-glass-effect.c:213-293`):** `ensure_pipelines()` creates `3` new `CoglPipeline`s (`cogl_pipeline_new(ctx)`) and `3` new `CoglSnippet`s (`cogl_snippet_new()`) per `LiquidGlassEffect` instance.
4. **Cogl Cache & Ancestry (`/usr/include/mutter-51/cogl/cogl/cogl-pipeline.h:77-92`):** Official Cogl documentation explicitly advises `cogl_pipeline_copy()` instead of `cogl_pipeline_new()` for similar pipelines so Cogl can track pipeline ancestry and minimize GPU state changes. Creating fresh `CoglPipeline` + `CoglSnippet` objects per window breaks pipeline ancestry and accelerates Cogl's >50 shader/program cache threshold (alongside native Shell + `Shell.BlurEffect` pipelines).
5. **Decision:** Keep `liquid-glass-effect.c` frozen for now; evaluate template `CoglPipeline` sharing (`cogl_pipeline_copy()` per `CoglContext`, validating uniform locations and context lifetime) as a controlled optimization after Phase 06 or during Phase 13 optimization.

## 6. Post-Phase 16/17 Update (2026-12-13)

- **Shader/Program Proliferation Resolved (Decision 12):** Replaced per-instance `CoglPipeline` creation with `3` shared template pipelines (`s_ds_template`, `s_us_template` in `lg-blur.c` and `s_final_template` in `liquid-glass-effect.c`) cloned via `cogl_pipeline_copy()`. Live `journalctl --user -b` after Phase 16/17 rebuilds confirmed `0` `Over 50 separate fragment shaders/programs` warnings.
- **3-Level Dual Kawase Memory Delta (`lg-blur.c`):** For windows with `blur_radius >= 6.0f && w4 >= 8 && h4 >= 8`, `lg_blur_run()` adds `down3` (`W/8 × H/8`) and `up2` (`W/4 × H/4`) (`+0.078125 × W × H × 4` = `+647 KiB` at `1920×1080`, `0` new shaders).
- **Still Pending Measurement:** Re-run `./phase13-live-baseline.sh` and capture `sysprof-cli` / FPS frame-time delta on the host after Phase 17/18 changes.

See [ROADMAP.md](ROADMAP.md) (Phase `13`), [SHELL_NATIVE_AUDIT.md](SHELL_NATIVE_AUDIT.md), and [WORK_PROGRESS.md](WORK_PROGRESS.md).
