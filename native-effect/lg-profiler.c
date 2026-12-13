#include "lg-profiler.h"

#include <stdio.h>
#include <sys/stat.h>

#define LG_PROFILE_TRIGGER_PATH "/tmp/liquid-glass-profile"
#define LG_PROFILE_LOG_PATH     "/tmp/liquid-glass-profile.jsonl"
#define LG_PROFILE_MAX_BYTES    (5 * 1024 * 1024)

typedef struct
{
  gint64 last_flush_us;
  guint32 paint_calls;
  guint32 full_blits;
  guint32 partial_blits;
  guint32 cache_hits;
  guint32 pointer_skips;
  guint32 throttle_skips;
  guint32 defers;
  guint32 blur_3pass;
  guint32 blur_4pass;
  guint32 blur_cache_hits;
  guint64 blit_pixels;
  guint64 draw_pixels;
  gint64 cpu_capture_us;
  gint64 cpu_blur_us;
  gint64 cpu_draw_us;
  gint64 max_paint_us;
} LgProfilerWindow;

static LgProfilerWindow g_win = { 0 };
static gint32 g_active_effects = 0;

gboolean
lg_profiler_is_enabled (void)
{
  static gint env_enabled = -1;
  if (G_UNLIKELY (env_enabled == -1))
    env_enabled = (g_getenv ("LIQUID_GLASS_PROFILE") != NULL) ? 1 : 0;

  if (env_enabled == 1)
    return TRUE;

  static gint64 last_check_us = 0;
  static gboolean file_enabled = FALSE;
  gint64 now_us = g_get_monotonic_time ();
  if (G_UNLIKELY (now_us - last_check_us >= 500000))
    {
      last_check_us = now_us;
      file_enabled = g_file_test (LG_PROFILE_TRIGGER_PATH, G_FILE_TEST_EXISTS);
    }
  return file_enabled;
}

void
lg_profiler_effect_created (void)
{
  g_active_effects++;
}

void
lg_profiler_effect_destroyed (void)
{
  if (g_active_effects > 0)
    g_active_effects--;
}

void
lg_profiler_record_capture (LgProfCaptureEvent ev,
                            guint64            blit_pixels,
                            gint64             elapsed_us)
{
  g_win.cpu_capture_us += MAX (0, elapsed_us);
  g_win.blit_pixels += blit_pixels;

  switch (ev)
    {
    case LG_PROF_CAP_FULL_BLIT:
      g_win.full_blits++;
      break;
    case LG_PROF_CAP_PARTIAL_BLIT:
      g_win.partial_blits++;
      break;
    case LG_PROF_CAP_CACHE_HIT:
      g_win.cache_hits++;
      break;
    case LG_PROF_CAP_POINTER_SKIP:
      g_win.pointer_skips++;
      break;
    case LG_PROF_CAP_THROTTLE_SKIP:
      g_win.throttle_skips++;
      break;
    case LG_PROF_CAP_DEFER:
      g_win.defers++;
      break;
    case LG_PROF_CAP_SKIP:
    default:
      break;
    }
}

void
lg_profiler_record_blur (LgProfBlurEvent ev,
                         gint64          elapsed_us)
{
  g_win.cpu_blur_us += MAX (0, elapsed_us);

  switch (ev)
    {
    case LG_PROF_BLUR_3PASS:
      g_win.blur_3pass++;
      break;
    case LG_PROF_BLUR_4PASS:
      g_win.blur_4pass++;
      break;
    case LG_PROF_BLUR_CACHE_HIT:
    default:
      g_win.blur_cache_hits++;
      break;
    }
}

static void
lg_profiler_flush (gint64 now_us)
{
  struct stat st;
  if (stat (LG_PROFILE_LOG_PATH, &st) == 0 && st.st_size >= LG_PROFILE_MAX_BYTES)
    {
      g_win = (LgProfilerWindow) { .last_flush_us = now_us };
      return;
    }

  FILE *fp = fopen (LG_PROFILE_LOG_PATH, "a");
  if (fp)
    {
      gint64 ts_ms = g_get_real_time () / 1000;
      fprintf (fp,
               "{\"ts_ms\":%" G_GINT64_FORMAT
               ",\"active_effects\":%d"
               ",\"paint_calls\":%u"
               ",\"full_blits\":%u"
               ",\"partial_blits\":%u"
               ",\"cache_hits\":%u"
               ",\"pointer_skips\":%u"
               ",\"throttle_skips\":%u"
               ",\"defers\":%u"
               ",\"blur_3pass\":%u"
               ",\"blur_4pass\":%u"
               ",\"blur_cache_hits\":%u"
               ",\"blit_pixels\":%" G_GUINT64_FORMAT
               ",\"draw_pixels\":%" G_GUINT64_FORMAT
               ",\"cpu_capture_us\":%" G_GINT64_FORMAT
               ",\"cpu_blur_us\":%" G_GINT64_FORMAT
               ",\"cpu_draw_us\":%" G_GINT64_FORMAT
               ",\"max_paint_us\":%" G_GINT64_FORMAT
               "}\n",
               ts_ms,
               g_active_effects,
               g_win.paint_calls,
               g_win.full_blits,
               g_win.partial_blits,
               g_win.cache_hits,
               g_win.pointer_skips,
               g_win.throttle_skips,
               g_win.defers,
               g_win.blur_3pass,
               g_win.blur_4pass,
               g_win.blur_cache_hits,
               g_win.blit_pixels,
               g_win.draw_pixels,
               g_win.cpu_capture_us,
               g_win.cpu_blur_us,
               g_win.cpu_draw_us,
               g_win.max_paint_us);
      fclose (fp);
    }

  g_win = (LgProfilerWindow) { .last_flush_us = now_us };
}

void
lg_profiler_record_draw (guint64 draw_pixels,
                         gint64  draw_us,
                         gint64  total_paint_us)
{
  g_win.paint_calls++;
  g_win.draw_pixels += draw_pixels;
  g_win.cpu_draw_us += MAX (0, draw_us);
  if (total_paint_us > g_win.max_paint_us)
    g_win.max_paint_us = total_paint_us;

  gint64 now_us = g_get_monotonic_time ();
  if (g_win.last_flush_us == 0)
    g_win.last_flush_us = now_us;
  else if (now_us - g_win.last_flush_us >= 1000000)
    lg_profiler_flush (now_us);
}
