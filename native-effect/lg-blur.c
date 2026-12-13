#include "lg-blur.h"
#include "lg-gpu.h"
#include "lg-profiler.h"
#include "lg-shaders.h"

static CoglContext *s_kawase_ctx = NULL;
static CoglPipeline *s_ds_template = NULL;
static CoglPipeline *s_us_template = NULL;

static CoglPipeline *
create_kawase_template (CoglContext *ctx,
                        const char  *replace_code)
{
  CoglPipeline *p = cogl_pipeline_new (ctx);
  CoglSnippet *snippet;

  if (!p)
    return NULL;

  cogl_pipeline_set_layer_filters (p, 0,
                                   COGL_PIPELINE_FILTER_LINEAR,
                                   COGL_PIPELINE_FILTER_LINEAR);
  cogl_pipeline_set_layer_wrap_mode (p, 0,
                                     COGL_PIPELINE_WRAP_MODE_CLAMP_TO_EDGE);

  snippet = cogl_snippet_new (COGL_SNIPPET_HOOK_FRAGMENT, KAWASE_DECL, NULL);
  cogl_snippet_set_replace (snippet, replace_code);
  cogl_pipeline_add_snippet (p, snippet);
  g_object_unref (snippet);

  return p;
}

static gboolean
ensure_blur_pipelines (LgBlurContext *blur,
                       CoglContext   *ctx)
{
  if (s_kawase_ctx != ctx)
    {
      g_clear_object (&s_ds_template);
      g_clear_object (&s_us_template);
      s_kawase_ctx = ctx;
    }

  if (blur->ctx != ctx)
    {
      g_clear_object (&blur->downsample_pipeline);
      g_clear_object (&blur->upsample_pipeline);
      lg_blur_context_release_targets (blur);
      blur->ctx = ctx;
    }

  if (!blur->downsample_pipeline)
    {
      if (!s_ds_template)
        s_ds_template = create_kawase_template (ctx, KAWASE_DOWNSAMPLE_REPLACE);
      if (!s_ds_template)
        return FALSE;

      blur->downsample_pipeline = cogl_pipeline_copy (s_ds_template);
      if (!blur->downsample_pipeline)
        return FALSE;

      blur->loc_ds_halfpixel =
        cogl_pipeline_get_uniform_location (blur->downsample_pipeline, "u_halfpixel");
    }

  if (!blur->upsample_pipeline)
    {
      if (!s_us_template)
        s_us_template = create_kawase_template (ctx, KAWASE_UPSAMPLE_REPLACE);
      if (!s_us_template)
        return FALSE;

      blur->upsample_pipeline = cogl_pipeline_copy (s_us_template);
      if (!blur->upsample_pipeline)
        return FALSE;

      blur->loc_us_halfpixel =
        cogl_pipeline_get_uniform_location (blur->upsample_pipeline, "u_halfpixel");
    }

  return TRUE;
}

static void
run_kawase_pass (CoglPipeline   *pipeline,
                 int             loc_halfpixel,
                 CoglTexture    *src_tex,
                 LgRenderTarget *dst,
                 float           offset)
{
  float halfpixel[4] = {
    (0.5f / (float) dst->w) * offset,
    (0.5f / (float) dst->h) * offset,
    0.0f,
    0.0f
  };

  cogl_pipeline_set_layer_texture (pipeline, 0, src_tex);
  cogl_pipeline_set_uniform_float (pipeline, loc_halfpixel, 4, 1, halfpixel);
  cogl_framebuffer_draw_textured_rectangle (COGL_FRAMEBUFFER (dst->offscreen),
                                            pipeline,
                                            0.0f, 0.0f,
                                            (float) dst->w, (float) dst->h,
                                            0.0f, 0.0f,
                                            1.0f, 1.0f);
}

void
lg_blur_context_init (LgBlurContext *blur)
{
  g_return_if_fail (blur != NULL);
  *blur = (LgBlurContext) { 0 };
  blur->dirty = TRUE;
}

void
lg_blur_context_invalidate (LgBlurContext *blur)
{
  g_return_if_fail (blur != NULL);
  blur->dirty = TRUE;
}

void
lg_blur_context_release_targets (LgBlurContext *blur)
{
  g_return_if_fail (blur != NULL);

  lg_render_target_release (&blur->down4);
  lg_render_target_release (&blur->down3);
  lg_render_target_release (&blur->down2);
  lg_render_target_release (&blur->down1);
  blur->dirty = TRUE;
}

void
lg_blur_context_dispose (LgBlurContext *blur)
{
  g_return_if_fail (blur != NULL);

  lg_blur_context_release_targets (blur);
  g_clear_object (&blur->downsample_pipeline);
  g_clear_object (&blur->upsample_pipeline);
  blur->ctx = NULL;
}

static int
align_dim (int val, int step)
{
  if (val < step * 2)
    return MAX (2, val);
  return ((val + step - 1) / step) * step;
}

gboolean
lg_blur_run (LgBlurContext  *blur,
             CoglContext    *ctx,
             CoglTexture    *src_tex,
             int             src_w,
             int             src_h,
             float           blur_radius,
             float           view_scale,
             gboolean        bg_updated,
             CoglTexture   **out_final_tex,
             int            *out_tex_w,
             int            *out_tex_h,
             CoglTexture   **out_diff_tex)
{
  g_return_val_if_fail (blur != NULL, FALSE);
  g_return_val_if_fail (src_tex != NULL, FALSE);

  *out_final_tex = src_tex;
  *out_tex_w = src_w;
  *out_tex_h = src_h;
  *out_diff_tex = src_tex;

  gboolean prof = G_UNLIKELY (lg_profiler_is_enabled ());
  gint64 t0 = prof ? g_get_monotonic_time () : 0;

  if (blur_radius <= 0.25f)
    return TRUE;

  if (!ensure_blur_pipelines (blur, ctx))
    return FALSE;

  const LgGpuCaps *caps = lg_gpu_caps_get (ctx);
  float scale = CLAMP (view_scale, 1.0f, 3.0f);
  float eff_radius = blur_radius * scale;
  float kawase_offset = MIN (0.65f + eff_radius * 0.22f, 4.5f);

  int w2 = align_dim (MAX (2, src_w / 2), 32);
  int h2 = align_dim (MAX (2, src_h / 2), 32);
  int w4 = align_dim (MAX (2, w2 / 2), 16);
  int h4 = align_dim (MAX (2, h2 / 2), 16);
  int w8 = align_dim (MAX (2, w4 / 2), 8);
  int h8 = align_dim (MAX (2, h4 / 2), 8);
  int w16 = align_dim (MAX (2, w8 / 2), 8);
  int h16 = align_dim (MAX (2, h8 / 2), 8);

  gboolean use_level4 = (caps->allow_level4_blur &&
                         eff_radius >= 12.0f &&
                         src_w >= 1600 && src_h >= 900 &&
                         w8 >= 8 && h8 >= 8);
  gboolean use_level3 = (!use_level4 &&
                         eff_radius >= 7.0f &&
                         src_w >= 400 && src_h >= 240 &&
                         w4 >= 8 && h4 >= 8);

  CoglPixelFormat blur_fmt = caps->prefer_fp16_blur
    ? COGL_PIXEL_FORMAT_RGBA_FP_16161616_PRE
    : COGL_PIXEL_FORMAT_ANY;
  gboolean need_run = (bg_updated || blur->dirty);

  if (use_level4)
    {
      if (!need_run && blur->down1.tex && blur->down1.ctx == ctx &&
          blur->down1.w == w2 && blur->down1.h == h2 &&
          blur->down4.tex && blur->down4.ctx == ctx)
        {
          *out_final_tex = blur->down1.tex;
          *out_tex_w = w2;
          *out_tex_h = h2;
          *out_diff_tex = blur->down4.tex;
          if (prof)
            lg_profiler_record_blur (LG_PROF_BLUR_CACHE_HIT, g_get_monotonic_time () - t0);
          return TRUE;
        }

      if (!lg_render_target_ensure_format (&blur->down1, ctx, w2, h2, blur_fmt) ||
          !lg_render_target_ensure_format (&blur->down2, ctx, w4, h4, blur_fmt) ||
          !lg_render_target_ensure_format (&blur->down3, ctx, w8, h8, blur_fmt) ||
          !lg_render_target_ensure_format (&blur->down4, ctx, w16, h16, blur_fmt))
        return FALSE;

      if (blur_fmt != COGL_PIXEL_FORMAT_ANY && blur->down1.format != blur_fmt)
        lg_gpu_caps_disable_fp16 (ctx);

      run_kawase_pass (blur->downsample_pipeline,
                       blur->loc_ds_halfpixel,
                       src_tex,
                       &blur->down1,
                       kawase_offset);
      run_kawase_pass (blur->downsample_pipeline,
                       blur->loc_ds_halfpixel,
                       blur->down1.tex,
                       &blur->down2,
                       kawase_offset);
      run_kawase_pass (blur->downsample_pipeline,
                       blur->loc_ds_halfpixel,
                       blur->down2.tex,
                       &blur->down3,
                       kawase_offset);
      run_kawase_pass (blur->downsample_pipeline,
                       blur->loc_ds_halfpixel,
                       blur->down3.tex,
                       &blur->down4,
                       kawase_offset);
      /* Ping-pong upsample back into down3 (W/8) -> down2 (W/4) -> down1 (W/2) */
      run_kawase_pass (blur->upsample_pipeline,
                       blur->loc_us_halfpixel,
                       blur->down4.tex,
                       &blur->down3,
                       kawase_offset);
      run_kawase_pass (blur->upsample_pipeline,
                       blur->loc_us_halfpixel,
                       blur->down3.tex,
                       &blur->down2,
                       kawase_offset);
      run_kawase_pass (blur->upsample_pipeline,
                       blur->loc_us_halfpixel,
                       blur->down2.tex,
                       &blur->down1,
                       kawase_offset);

      blur->dirty = FALSE;
      *out_final_tex = blur->down1.tex;
      *out_tex_w = w2;
      *out_tex_h = h2;
      *out_diff_tex = blur->down4.tex ? blur->down4.tex : blur->down1.tex;
      if (prof)
        lg_profiler_record_blur (LG_PROF_BLUR_4PASS, g_get_monotonic_time () - t0);
      return TRUE;
    }

  lg_render_target_release (&blur->down4);

  if (use_level3)
    {
      if (!need_run && blur->down1.tex && blur->down1.ctx == ctx &&
          blur->down1.w == w2 && blur->down1.h == h2 &&
          blur->down3.tex && blur->down3.ctx == ctx)
        {
          *out_final_tex = blur->down1.tex;
          *out_tex_w = w2;
          *out_tex_h = h2;
          *out_diff_tex = blur->down3.tex;
          if (prof)
            lg_profiler_record_blur (LG_PROF_BLUR_CACHE_HIT, g_get_monotonic_time () - t0);
          return TRUE;
        }

      if (!lg_render_target_ensure_format (&blur->down1, ctx, w2, h2, blur_fmt) ||
          !lg_render_target_ensure_format (&blur->down2, ctx, w4, h4, blur_fmt) ||
          !lg_render_target_ensure_format (&blur->down3, ctx, w8, h8, blur_fmt))
        return FALSE;

      if (blur_fmt != COGL_PIXEL_FORMAT_ANY && blur->down1.format != blur_fmt)
        lg_gpu_caps_disable_fp16 (ctx);

      run_kawase_pass (blur->downsample_pipeline,
                       blur->loc_ds_halfpixel,
                       src_tex,
                       &blur->down1,
                       kawase_offset);
      run_kawase_pass (blur->downsample_pipeline,
                       blur->loc_ds_halfpixel,
                       blur->down1.tex,
                       &blur->down2,
                       kawase_offset);
      run_kawase_pass (blur->downsample_pipeline,
                       blur->loc_ds_halfpixel,
                       blur->down2.tex,
                       &blur->down3,
                       kawase_offset);
      /* Ping-pong upsample back into down2 (W/4) and down1 (W/2), saving 2 FBOs per window */
      run_kawase_pass (blur->upsample_pipeline,
                       blur->loc_us_halfpixel,
                       blur->down3.tex,
                       &blur->down2,
                       kawase_offset);
      run_kawase_pass (blur->upsample_pipeline,
                       blur->loc_us_halfpixel,
                       blur->down2.tex,
                       &blur->down1,
                       kawase_offset);

      blur->dirty = FALSE;
      *out_final_tex = blur->down1.tex;
      *out_tex_w = w2;
      *out_tex_h = h2;
      *out_diff_tex = blur->down3.tex ? blur->down3.tex : blur->down1.tex;
      if (prof)
        lg_profiler_record_blur (LG_PROF_BLUR_4PASS, g_get_monotonic_time () - t0);
      return TRUE;
    }

  if (!need_run && blur->down1.tex && blur->down1.ctx == ctx &&
      blur->down1.w == w2 && blur->down1.h == h2 &&
      blur->down2.tex && blur->down2.ctx == ctx)
    {
      *out_final_tex = blur->down1.tex;
      *out_tex_w = w2;
      *out_tex_h = h2;
      *out_diff_tex = blur->down2.tex;
      if (prof)
        lg_profiler_record_blur (LG_PROF_BLUR_CACHE_HIT, g_get_monotonic_time () - t0);
      return TRUE;
    }

  lg_render_target_release (&blur->down3);

  if (!lg_render_target_ensure_format (&blur->down1, ctx, w2, h2, blur_fmt) ||
      !lg_render_target_ensure_format (&blur->down2, ctx, w4, h4, blur_fmt))
    return FALSE;

  if (blur_fmt != COGL_PIXEL_FORMAT_ANY && blur->down1.format != blur_fmt)
    lg_gpu_caps_disable_fp16 (ctx);

  run_kawase_pass (blur->downsample_pipeline,
                   blur->loc_ds_halfpixel,
                   src_tex,
                   &blur->down1,
                   kawase_offset);
  run_kawase_pass (blur->downsample_pipeline,
                   blur->loc_ds_halfpixel,
                   blur->down1.tex,
                   &blur->down2,
                   kawase_offset);
  run_kawase_pass (blur->upsample_pipeline,
                   blur->loc_us_halfpixel,
                   blur->down2.tex,
                   &blur->down1,
                   kawase_offset);

  blur->dirty = FALSE;
  *out_final_tex = blur->down1.tex;
  *out_tex_w = w2;
  *out_tex_h = h2;
  *out_diff_tex = blur->down2.tex ? blur->down2.tex : blur->down1.tex;
  if (prof)
    lg_profiler_record_blur (LG_PROF_BLUR_3PASS, g_get_monotonic_time () - t0);
  return TRUE;
}
