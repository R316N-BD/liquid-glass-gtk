#pragma once

#include "lg-target.h"
#include <clutter/clutter.h>

typedef enum
{
  LG_CAPTURE_SKIP = 0,
  LG_CAPTURE_DEFER = 1,
  LG_CAPTURE_OK = 2
} LgCaptureStatus;

typedef struct
{
  LgRenderTarget bg;
  gint64 last_blit_us;
  int last_src_x;
  int last_src_y;
  int defer_count;
  gboolean cache_valid;
} LgCaptureState;

typedef struct
{
  float draw_x;
  float draw_y;
  float draw_w;
  float draw_h;
  float corner_r;
  float bg_xform[4]; /* offset_x, offset_y, scale_x, scale_y */
  float view_scale;
  float refresh_rate;
  int copy_w;
  int copy_h;
  gboolean bg_updated;
  gboolean needs_trailing_redraw;
} LgCaptureFrame;

void            lg_capture_init       (LgCaptureState *state);
void            lg_capture_invalidate (LgCaptureState *state);
void            lg_capture_release    (LgCaptureState *state);

LgCaptureStatus lg_capture_background (LgCaptureState      *state,
                                       ClutterActor        *actor,
                                       ClutterPaintContext *paint_context,
                                       CoglFramebuffer     *fb,
                                       CoglContext         *ctx,
                                       float                base_corner_radius,
                                       gboolean             skip_blit,
                                       LgCaptureFrame      *out_frame);
