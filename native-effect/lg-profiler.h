#pragma once

#include <glib.h>

typedef enum
{
  LG_PROF_CAP_FULL_BLIT = 0,
  LG_PROF_CAP_PARTIAL_BLIT,
  LG_PROF_CAP_CACHE_HIT,
  LG_PROF_CAP_POINTER_SKIP,
  LG_PROF_CAP_THROTTLE_SKIP,
  LG_PROF_CAP_DEFER,
  LG_PROF_CAP_SKIP
} LgProfCaptureEvent;

typedef enum
{
  LG_PROF_BLUR_3PASS = 0,
  LG_PROF_BLUR_4PASS,
  LG_PROF_BLUR_CACHE_HIT
} LgProfBlurEvent;

gboolean lg_profiler_is_enabled      (void);
void     lg_profiler_effect_created  (void);
void     lg_profiler_effect_destroyed (void);
void     lg_profiler_record_capture  (LgProfCaptureEvent ev,
                                      guint64            blit_pixels,
                                      gint64             elapsed_us);
void     lg_profiler_record_blur     (LgProfBlurEvent    ev,
                                      gint64             elapsed_us);
void     lg_profiler_record_draw     (guint64            draw_pixels,
                                      gint64             draw_us,
                                      gint64             total_paint_us);
