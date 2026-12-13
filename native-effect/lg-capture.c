#include "lg-capture.h"
#include "lg-gpu.h"
#include "lg-profiler.h"

#include <meta/meta-window-actor.h>
#include <meta/window.h>
#include <math.h>
#include <stdlib.h>

static gboolean
debug_enabled (void)
{
  static int state = -1;
  if (G_UNLIKELY (state == -1))
    state = (g_getenv ("LIQUID_GLASS_DEBUG") != NULL ||
             g_file_test ("/tmp/liquid-glass-debug", G_FILE_TEST_EXISTS)) ? 1 : 0;
  return state == 1;
}

static gboolean
blit_clip_rectangles (CoglFramebuffer *src_fb,
                      CoglFramebuffer *dst_fb,
                      const MtkRegion *region,
                      float            view_origin_x,
                      float            view_origin_y,
                      float            scale_x,
                      float            scale_y,
                      int              src_x,
                      int              src_y,
                      int              src_x2,
                      int              src_y2,
                      guint64         *out_pixels)
{
  int n = mtk_region_num_rectangles (region);
  gboolean any_ok = FALSE;
  guint64 total_px = 0;

  for (int i = 0; i < n; i++)
    {
      MtkRectangle r = mtk_region_get_rectangle (region, i);
      int rx1 = (int) floorf (((float) r.x - view_origin_x) * scale_x);
      int ry1 = (int) floorf (((float) r.y - view_origin_y) * scale_y);
      int rx2 = (int) ceilf (((float) (r.x + r.width) - view_origin_x) * scale_x);
      int ry2 = (int) ceilf (((float) (r.y + r.height) - view_origin_y) * scale_y);

      int cx1 = CLAMP (rx1, src_x, src_x2);
      int cy1 = CLAMP (ry1, src_y, src_y2);
      int cx2 = CLAMP (rx2, src_x, src_x2);
      int cy2 = CLAMP (ry2, src_y, src_y2);
      int bw = cx2 - cx1;
      int bh = cy2 - cy1;

      if (bw <= 0 || bh <= 0)
        continue;

      g_autoptr (GError) err = NULL;
      if (cogl_framebuffer_blit (src_fb, dst_fb,
                                 cx1, cy1,
                                 cx1 - src_x, cy1 - src_y,
                                 bw, bh,
                                 &err))
        {
          any_ok = TRUE;
          total_px += (guint64) bw * (guint64) bh;
        }
    }

  if (out_pixels)
    *out_pixels = total_px;
  return any_ok;
}

static CoglPixelFormat
choose_bg_pixel_format (CoglFramebuffer *capture_fb,
                        const LgGpuCaps *caps)
{
  CoglPixelFormat fb_fmt = cogl_framebuffer_get_internal_format (capture_fb);

  if (caps->supports_fp16 &&
      (fb_fmt == COGL_PIXEL_FORMAT_RGBA_FP_16161616 ||
       fb_fmt == COGL_PIXEL_FORMAT_RGBA_FP_16161616_PRE ||
       fb_fmt == COGL_PIXEL_FORMAT_BGRA_FP_16161616 ||
       fb_fmt == COGL_PIXEL_FORMAT_BGRA_FP_16161616_PRE ||
       fb_fmt == COGL_PIXEL_FORMAT_RGBX_FP_16161616 ||
       fb_fmt == COGL_PIXEL_FORMAT_BGRX_FP_16161616 ||
       fb_fmt == COGL_PIXEL_FORMAT_ARGB_FP_16161616 ||
       fb_fmt == COGL_PIXEL_FORMAT_ARGB_FP_16161616_PRE ||
       fb_fmt == COGL_PIXEL_FORMAT_ABGR_FP_16161616 ||
       fb_fmt == COGL_PIXEL_FORMAT_ABGR_FP_16161616_PRE))
    return COGL_PIXEL_FORMAT_RGBA_FP_16161616_PRE;

  if (caps->supports_10bit &&
      (fb_fmt == COGL_PIXEL_FORMAT_RGBA_1010102 ||
       fb_fmt == COGL_PIXEL_FORMAT_RGBA_1010102_PRE ||
       fb_fmt == COGL_PIXEL_FORMAT_BGRA_1010102 ||
       fb_fmt == COGL_PIXEL_FORMAT_BGRA_1010102_PRE ||
       fb_fmt == COGL_PIXEL_FORMAT_XRGB_2101010 ||
       fb_fmt == COGL_PIXEL_FORMAT_ARGB_2101010 ||
       fb_fmt == COGL_PIXEL_FORMAT_ARGB_2101010_PRE ||
       fb_fmt == COGL_PIXEL_FORMAT_XBGR_2101010 ||
       fb_fmt == COGL_PIXEL_FORMAT_ABGR_2101010 ||
       fb_fmt == COGL_PIXEL_FORMAT_ABGR_2101010_PRE))
    return COGL_PIXEL_FORMAT_RGBA_1010102_PRE;

  return COGL_PIXEL_FORMAT_ANY;
}

void
lg_capture_init (LgCaptureState *state)
{
  g_return_if_fail (state != NULL);
  *state = (LgCaptureState) { 0 };
  state->last_blit_us = 0;
  state->last_src_x = -1;
  state->last_src_y = -1;
  state->defer_count = 0;
}

void
lg_capture_invalidate (LgCaptureState *state)
{
  g_return_if_fail (state != NULL);
  state->cache_valid = FALSE;
  state->last_blit_us = 0;
  state->last_src_x = -1;
  state->last_src_y = -1;
  state->defer_count = 0;
}

void
lg_capture_release (LgCaptureState *state)
{
  g_return_if_fail (state != NULL);
  lg_render_target_release (&state->bg);
  lg_capture_invalidate (state);
}

LgCaptureStatus
lg_capture_background (LgCaptureState      *state,
                       ClutterActor        *actor,
                       ClutterPaintContext *paint_context,
                       CoglFramebuffer     *fb,
                       CoglContext         *ctx,
                       float                base_corner_radius,
                       gboolean             skip_blit,
                       LgCaptureFrame      *out_frame)
{
  graphene_rect_t extents;
  float actor_w, actor_h;
  float viewport[4];
  int fb_w, fb_h;
  g_autoptr (GError) error = NULL;

  g_return_val_if_fail (state != NULL, LG_CAPTURE_SKIP);
  g_return_val_if_fail (out_frame != NULL, LG_CAPTURE_SKIP);

  clutter_actor_get_size (actor, &actor_w, &actor_h);
  if (actor_w < 4.0f || actor_h < 4.0f)
    return LG_CAPTURE_SKIP;

  ClutterStageView *view = clutter_paint_context_get_stage_view (paint_context);
  CoglFramebuffer *view_fb = view ? clutter_stage_view_get_framebuffer (view) : NULL;
  gboolean is_offscreen_redirect = (view_fb != NULL && fb != view_fb);
  CoglFramebuffer *capture_fb = view_fb ? view_fb : fb;
  CoglContext *capture_ctx = cogl_framebuffer_get_context (capture_fb);

  if (!capture_ctx)
    return LG_CAPTURE_SKIP;

  clutter_actor_get_transformed_extents (actor, &extents);
  fb_w = cogl_framebuffer_get_width (capture_fb);
  fb_h = cogl_framebuffer_get_height (capture_fb);
  if (fb_w < 8 || fb_h < 8)
    return LG_CAPTURE_SKIP;

  MtkRectangle view_layout = { 0, 0, 0, 0 };
  float view_origin_x = 0.0f;
  float view_origin_y = 0.0f;
  float scale_x = 1.0f;
  float scale_y = 1.0f;

  if (view)
    {
      clutter_stage_view_get_layout (view, &view_layout);
      if (view_layout.width > 0 && view_layout.height > 0)
        {
          view_origin_x = (float) view_layout.x;
          view_origin_y = (float) view_layout.y;
          scale_x = (float) fb_w / (float) view_layout.width;
          scale_y = (float) fb_h / (float) view_layout.height;
        }
    }
  else
    {
      cogl_framebuffer_get_viewport4fv (capture_fb, viewport);
      view_origin_x = viewport[0];
      view_origin_y = viewport[1];
    }

  float draw_x = 0.0f;
  float draw_y = 0.0f;
  float draw_w = actor_w;
  float draw_h = actor_h;
  float stage_x = extents.origin.x;
  float stage_y = extents.origin.y;
  float stage_w = extents.size.width;
  float stage_h = extents.size.height;
  float corner_r = base_corner_radius;
  gboolean is_unfocused_window = FALSE;

  if (META_IS_WINDOW_ACTOR (actor))
    {
      MetaWindow *win = meta_window_actor_get_meta_window (META_WINDOW_ACTOR (actor));
      if (win)
        {
          is_unfocused_window = !meta_window_appears_focused (win);
          MtkRectangle frame_rect, buffer_rect;
          meta_window_get_frame_rect (win, &frame_rect);
          meta_window_get_buffer_rect (win, &buffer_rect);

          if (buffer_rect.width > 0 && buffer_rect.height > 0 &&
              frame_rect.width > 0 && frame_rect.height > 0)
            {
              float local_sx = actor_w / (float) buffer_rect.width;
              float local_sy = actor_h / (float) buffer_rect.height;
              float win_sx = extents.size.width / (float) buffer_rect.width;
              float win_sy = extents.size.height / (float) buffer_rect.height;

              draw_x = (float) (frame_rect.x - buffer_rect.x) * local_sx;
              draw_y = (float) (frame_rect.y - buffer_rect.y) * local_sy;
              draw_w = (float) frame_rect.width * local_sx;
              draw_h = (float) frame_rect.height * local_sy;

              stage_x = extents.origin.x + (float) (frame_rect.x - buffer_rect.x) * win_sx;
              stage_y = extents.origin.y + (float) (frame_rect.y - buffer_rect.y) * win_sy;
              stage_w = (float) frame_rect.width * win_sx;
              stage_h = (float) frame_rect.height * win_sy;
            }

          if (meta_window_is_maximized (win) || meta_window_is_fullscreen (win))
            corner_r = 0.0f;
        }
    }

  float fb_x = (stage_x - view_origin_x) * scale_x;
  float fb_y = (stage_y - view_origin_y) * scale_y;
  float fb_rect_w = stage_w * scale_x;
  float fb_rect_h = stage_h * scale_y;

  int raw_x = (int) floorf (fb_x);
  int raw_y = (int) floorf (fb_y);
  int raw_w = MAX (1, (int) ceilf (fb_rect_w));
  int raw_h = MAX (1, (int) ceilf (fb_rect_h));

  int src_x = CLAMP (raw_x, 0, fb_w);
  int src_y = CLAMP (raw_y, 0, fb_h);
  int src_x2 = CLAMP (raw_x + raw_w, 0, fb_w);
  int src_y2 = CLAMP (raw_y + raw_h, 0, fb_h);
  int copy_w = src_x2 - src_x;
  int copy_h = src_y2 - src_y;

  if (copy_w < 8 || copy_h < 8)
    return LG_CAPTURE_SKIP;

  /* Map actor UV [0..1] to the clipped texture region without stretching */
  float vis_u0 = (float) (src_x - raw_x) / (float) raw_w;
  float vis_v0 = (float) (src_y - raw_y) / (float) raw_h;
  float vis_uw = (float) copy_w / (float) raw_w;
  float vis_vh = (float) copy_h / (float) raw_h;

  out_frame->draw_x = draw_x;
  out_frame->draw_y = draw_y;
  out_frame->draw_w = draw_w;
  out_frame->draw_h = draw_h;
  out_frame->corner_r = corner_r;
  out_frame->bg_xform[0] = vis_u0;
  out_frame->bg_xform[1] = vis_v0;
  out_frame->bg_xform[2] = MAX (vis_uw, 0.0001f);
  out_frame->bg_xform[3] = MAX (vis_vh, 0.0001f);
  out_frame->view_scale = CLAMP (MAX (scale_x, scale_y), 1.0f, 4.0f);
  float hz = view ? clutter_stage_view_get_refresh_rate (view) : 60.0f;
  out_frame->refresh_rate = (hz > 0.0f) ? CLAMP (hz, 30.0f, 360.0f) : 60.0f;
  out_frame->copy_w = copy_w;
  out_frame->copy_h = copy_h;
  out_frame->bg_updated = FALSE;
  out_frame->needs_trailing_redraw = FALSE;

  const LgGpuCaps *caps = lg_gpu_caps_get (ctx);
  CoglPixelFormat bg_fmt = choose_bg_pixel_format (capture_fb, caps);

  gboolean prof = G_UNLIKELY (lg_profiler_is_enabled ());
  gint64 t0 = prof ? g_get_monotonic_time () : 0;

  gboolean can_reuse_cache = (state->cache_valid &&
                              state->bg.tex && state->bg.offscreen &&
                              state->bg.ctx == ctx &&
                              state->bg.w == copy_w && state->bg.h == copy_h &&
                              state->last_src_x == src_x && state->last_src_y == src_y);

  if (can_reuse_cache && skip_blit)
    {
      if (prof)
        lg_profiler_record_capture (LG_PROF_CAP_POINTER_SKIP, 0, g_get_monotonic_time () - t0);
      return LG_CAPTURE_OK;
    }

  const MtkRegion *redraw_clip = clutter_paint_context_get_redraw_clip (paint_context);

  if (can_reuse_cache && !redraw_clip && is_offscreen_redirect)
    {
      if (prof)
        lg_profiler_record_capture (LG_PROF_CAP_CACHE_HIT, 0, g_get_monotonic_time () - t0);
      return LG_CAPTURE_OK;
    }

  if (can_reuse_cache && redraw_clip)
    {
      MtkRectangle clip_rect = mtk_region_get_extents (redraw_clip);
      int clip_fb_x1 = (int) floorf (((float) clip_rect.x - view_origin_x) * scale_x);
      int clip_fb_y1 = (int) floorf (((float) clip_rect.y - view_origin_y) * scale_y);
      int clip_fb_x2 = (int) ceilf (((float) (clip_rect.x + clip_rect.width) - view_origin_x) * scale_x);
      int clip_fb_y2 = (int) ceilf (((float) (clip_rect.y + clip_rect.height) - view_origin_y) * scale_y);

      int cx1 = CLAMP (clip_fb_x1, src_x, src_x2);
      int cy1 = CLAMP (clip_fb_y1, src_y, src_y2);
      int cx2 = CLAMP (clip_fb_x2, src_x, src_x2);
      int cy2 = CLAMP (clip_fb_y2, src_y, src_y2);
      int bw = cx2 - cx1;
      int bh = cy2 - cy1;

      if (bw > 0 && bh > 0)
        {
          gint64 now_us = g_get_monotonic_time ();
          gint64 min_interval_us = is_unfocused_window
            ? caps->unfocused_throttle_us
            : caps->focused_throttle_us;
          if (min_interval_us > 0 &&
              state->last_blit_us > 0 &&
              (now_us - state->last_blit_us) < min_interval_us)
            {
              out_frame->needs_trailing_redraw = TRUE;
              if (prof)
                lg_profiler_record_capture (LG_PROF_CAP_THROTTLE_SKIP, 0, now_us - t0);
              return LG_CAPTURE_OK;
            }

          guint64 blitted_px = 0;
          if (blit_clip_rectangles (capture_fb,
                                    COGL_FRAMEBUFFER (state->bg.offscreen),
                                    redraw_clip,
                                    view_origin_x, view_origin_y,
                                    scale_x, scale_y,
                                    src_x, src_y, src_x2, src_y2,
                                    &blitted_px))
            {
              state->last_blit_us = now_us;
              out_frame->bg_updated = TRUE;
              if (prof)
                lg_profiler_record_capture (LG_PROF_CAP_PARTIAL_BLIT,
                                            blitted_px,
                                            g_get_monotonic_time () - t0);
            }
        }
      else if (prof)
        {
          lg_profiler_record_capture (LG_PROF_CAP_CACHE_HIT, 0, g_get_monotonic_time () - t0);
        }

      return LG_CAPTURE_OK;
    }

  /* Cache is invalid: NEVER read outside exact redraw_clip rectangles (prevents self-capture of foreground icons) */
  if (redraw_clip)
    {
      MtkRectangle actor_logical = {
        (int) ceilf (stage_x) + 1,
        (int) ceilf (stage_y) + 1,
        MAX (1, (int) floorf (stage_w) - 2),
        MAX (1, (int) floorf (stage_h) - 2)
      };
      gboolean partial_clip =
        (mtk_region_contains_rectangle (redraw_clip, &actor_logical) != MTK_REGION_OVERLAP_IN);

      if (partial_clip)
        {
          if (state->defer_count < 3)
            {
              state->defer_count++;
              if (debug_enabled ())
                g_debug ("[LiquidGlass] defer partial invalid cache actor=%s",
                         G_OBJECT_TYPE_NAME (actor));
              if (prof)
                lg_profiler_record_capture (LG_PROF_CAP_DEFER, 0, g_get_monotonic_time () - t0);
              return LG_CAPTURE_DEFER;
            }

          guint64 blitted_px = 0;
          if (lg_render_target_ensure_format (&state->bg, ctx, copy_w, copy_h, bg_fmt) &&
              blit_clip_rectangles (capture_fb,
                                    COGL_FRAMEBUFFER (state->bg.offscreen),
                                    redraw_clip,
                                    view_origin_x, view_origin_y,
                                    scale_x, scale_y,
                                    src_x, src_y, src_x2, src_y2,
                                    &blitted_px))
            {
              state->last_blit_us = g_get_monotonic_time ();
              state->last_src_x = src_x;
              state->last_src_y = src_y;
              out_frame->bg_updated = TRUE;
              if (prof)
                lg_profiler_record_capture (LG_PROF_CAP_PARTIAL_BLIT,
                                            blitted_px,
                                            g_get_monotonic_time () - t0);
              return LG_CAPTURE_OK;
            }

          return LG_CAPTURE_SKIP;
        }
    }

  if (lg_render_target_ensure_format (&state->bg, ctx, copy_w, copy_h, bg_fmt) &&
      cogl_framebuffer_blit (capture_fb,
                             COGL_FRAMEBUFFER (state->bg.offscreen),
                             src_x, src_y,
                             0, 0,
                             copy_w, copy_h,
                             &error))
    {
      state->last_blit_us = g_get_monotonic_time ();
      state->last_src_x = src_x;
      state->last_src_y = src_y;
      state->defer_count = 0;
      state->cache_valid = TRUE;
      out_frame->bg_updated = TRUE;
      if (prof)
        lg_profiler_record_capture (LG_PROF_CAP_FULL_BLIT,
                                    (guint64) copy_w * (guint64) copy_h,
                                    g_get_monotonic_time () - t0);
      return LG_CAPTURE_OK;
    }

  g_clear_error (&error);
  lg_capture_invalidate (state);
  return LG_CAPTURE_SKIP;
}
