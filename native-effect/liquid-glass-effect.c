#include "liquid-glass-effect.h"
#include "lg-blur.h"
#include "lg-capture.h"
#include "lg-gpu.h"
#include "lg-profiler.h"
#include "lg-shaders.h"

#include <cogl/cogl.h>
#include <math.h>

struct _LiquidGlassEffect
{
  ClutterEffect parent_instance;

  CoglContext *final_ctx;
  CoglPipeline *final_pipeline;

  LgCaptureState capture;
  LgBlurContext blur;

  int loc_size;
  int loc_uv_rect;
  int loc_bg_xform;
  int loc_pointer;
  int loc_hover;
  int loc_refraction;
  int loc_ca;
  int loc_specular;
  int loc_saturation;
  int loc_glow;
  int loc_corner_r;
  int loc_adaptive;
  int loc_fg_luma;
  int loc_min_contrast;
  int loc_diffusion;

  LiquidGlassProfile profile;
  float pointer_x;
  float pointer_y;
  float hover;
  float refraction;
  float blur_radius;
  float chromatic_aberration;
  float specular_intensity;
  float saturation;
  float touch_glow;
  float adaptive_contrast;
  float fg_luminance;
  float min_contrast;
  float diffusion;
  float corner_radius;

  guint pending_redraw_id;
  guint trailing_redraw_id;
  gboolean pointer_only_repaint;
  gboolean disposed;
};

GType
liquid_glass_profile_get_type (void)
{
  static gsize gtype_id = 0;
  if (g_once_init_enter (&gtype_id))
    {
      static const GEnumValue values[] = {
        { LIQUID_GLASS_PROFILE_WINDOW,  "LIQUID_GLASS_PROFILE_WINDOW",  "window" },
        { LIQUID_GLASS_PROFILE_POPOVER, "LIQUID_GLASS_PROFILE_POPOVER", "popover" },
        { LIQUID_GLASS_PROFILE_PANEL,   "LIQUID_GLASS_PROFILE_PANEL",   "panel" },
        { LIQUID_GLASS_PROFILE_MODAL,   "LIQUID_GLASS_PROFILE_MODAL",   "modal" },
        { LIQUID_GLASS_PROFILE_OSD,     "LIQUID_GLASS_PROFILE_OSD",     "osd" },
        { 0, NULL, NULL }
      };
      GType id = g_enum_register_static (g_intern_static_string ("LiquidGlassProfile"), values);
      g_once_init_leave (&gtype_id, id);
    }
  return gtype_id;
}

G_DEFINE_FINAL_TYPE (LiquidGlassEffect, liquid_glass_effect, CLUTTER_TYPE_EFFECT)

static gboolean
on_deferred_redraw (gpointer user_data)
{
  LiquidGlassEffect *self = LIQUID_GLASS_EFFECT (user_data);
  ClutterActor *actor;

  self->pending_redraw_id = 0;
  actor = clutter_actor_meta_get_actor (CLUTTER_ACTOR_META (self));
  if (actor)
    clutter_actor_queue_redraw (actor);

  return G_SOURCE_REMOVE;
}

static void
schedule_deferred_redraw (LiquidGlassEffect *self)
{
  if (self->pending_redraw_id == 0)
    self->pending_redraw_id = g_idle_add_full (G_PRIORITY_HIGH_IDLE,
                                               on_deferred_redraw,
                                               self,
                                               NULL);
}

static void
cancel_deferred_redraw (LiquidGlassEffect *self)
{
  if (self->pending_redraw_id != 0)
    {
      g_source_remove (self->pending_redraw_id);
      self->pending_redraw_id = 0;
    }
}

static gboolean
on_trailing_redraw (gpointer user_data)
{
  LiquidGlassEffect *self = LIQUID_GLASS_EFFECT (user_data);
  ClutterActor *actor;

  self->trailing_redraw_id = 0;
  actor = clutter_actor_meta_get_actor (CLUTTER_ACTOR_META (self));
  if (actor)
    clutter_actor_queue_redraw (actor);

  return G_SOURCE_REMOVE;
}

static void
schedule_trailing_redraw (LiquidGlassEffect *self,
                          guint              delay_ms)
{
  if (self->trailing_redraw_id == 0)
    self->trailing_redraw_id = g_timeout_add (delay_ms, on_trailing_redraw, self);
}

static void
cancel_trailing_redraw (LiquidGlassEffect *self)
{
  if (self->trailing_redraw_id != 0)
    {
      g_source_remove (self->trailing_redraw_id);
      self->trailing_redraw_id = 0;
    }
}

static CoglContext *s_final_ctx = NULL;
static CoglPipeline *s_final_template = NULL;

static CoglPipeline *
create_final_template (CoglContext *ctx)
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
  cogl_pipeline_set_layer_filters (p, 1,
                                   COGL_PIPELINE_FILTER_LINEAR,
                                   COGL_PIPELINE_FILTER_LINEAR);
  cogl_pipeline_set_layer_wrap_mode (p, 1,
                                     COGL_PIPELINE_WRAP_MODE_CLAMP_TO_EDGE);

  snippet = cogl_snippet_new (COGL_SNIPPET_HOOK_FRAGMENT,
                              LIQUID_GLASS_FRAGMENT_DECL,
                              NULL);
  cogl_snippet_set_replace (snippet, LIQUID_GLASS_FRAGMENT_REPLACE);
  cogl_pipeline_add_snippet (p, snippet);
  g_object_unref (snippet);

  return p;
}

static gboolean
ensure_final_pipeline (LiquidGlassEffect *self,
                       CoglContext       *ctx)
{
  if (s_final_ctx != ctx)
    {
      g_clear_object (&s_final_template);
      s_final_ctx = ctx;
    }

  if (self->final_ctx != ctx)
    {
      g_clear_object (&self->final_pipeline);
      self->final_ctx = ctx;
    }

  if (self->final_pipeline)
    return TRUE;

  if (!s_final_template)
    s_final_template = create_final_template (ctx);
  if (!s_final_template)
    return FALSE;

  self->final_pipeline = cogl_pipeline_copy (s_final_template);
  if (!self->final_pipeline)
    return FALSE;

  self->loc_size = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_size");
  self->loc_uv_rect = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_uv_rect");
  self->loc_bg_xform = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_bg_xform");
  self->loc_pointer = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_pointer");
  self->loc_hover = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_hover");
  self->loc_refraction = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_refraction");
  self->loc_ca = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_ca");
  self->loc_specular = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_specular");
  self->loc_saturation = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_saturation");
  self->loc_glow = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_glow");
  self->loc_corner_r = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_corner_r");
  self->loc_adaptive = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_adaptive");
  self->loc_fg_luma = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_fg_luma");
  self->loc_min_contrast = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_min_contrast");
  self->loc_diffusion = cogl_pipeline_get_uniform_location (self->final_pipeline, "u_diffusion");

  return TRUE;
}

static void
liquid_glass_effect_paint (ClutterEffect           *effect,
                           ClutterPaintNode        *node G_GNUC_UNUSED,
                           ClutterPaintContext     *paint_context,
                           ClutterEffectPaintFlags  flags G_GNUC_UNUSED)
{
  LiquidGlassEffect *self = LIQUID_GLASS_EFFECT (effect);
  ClutterActor *actor = clutter_actor_meta_get_actor (CLUTTER_ACTOR_META (effect));
  CoglFramebuffer *fb;
  CoglContext *ctx;

  if (!actor)
    return;

  if (clutter_actor_is_in_clone_paint (actor))
    {
      clutter_actor_continue_paint (actor, paint_context);
      return;
    }

  fb = clutter_paint_context_get_framebuffer (paint_context);
  if (!fb)
    {
      clutter_actor_continue_paint (actor, paint_context);
      return;
    }

  ctx = cogl_framebuffer_get_context (fb);
  if (!ctx || !cogl_driver_has_feature (cogl_context_get_driver (ctx),
                                        COGL_FEATURE_ID_BLIT_FRAMEBUFFER))
    {
      clutter_actor_continue_paint (actor, paint_context);
      return;
    }

  gboolean prof = G_UNLIKELY (lg_profiler_is_enabled ());
  gint64 paint_t0 = prof ? g_get_monotonic_time () : 0;
  gboolean skip_blit = self->pointer_only_repaint;
  self->pointer_only_repaint = FALSE;

  LgCaptureFrame frame = { 0 };
  LgCaptureStatus status = lg_capture_background (&self->capture,
                                                  actor,
                                                  paint_context,
                                                  fb,
                                                  ctx,
                                                  self->corner_radius,
                                                  skip_blit,
                                                  &frame);

  if (status == LG_CAPTURE_DEFER)
    {
      schedule_deferred_redraw (self);
      if (!self->capture.bg.tex || self->capture.bg.ctx != ctx)
        {
          clutter_actor_continue_paint (actor, paint_context);
          return;
        }
      status = LG_CAPTURE_OK;
      frame.bg_updated = FALSE;
      frame.copy_w = self->capture.bg.w;
      frame.copy_h = self->capture.bg.h;
    }

  if (status == LG_CAPTURE_OK &&
      self->capture.bg.tex &&
      ensure_final_pipeline (self, ctx))
    {
      if (frame.bg_updated)
        cancel_trailing_redraw (self);
      else if (frame.needs_trailing_redraw)
        {
          const LgGpuCaps *caps = lg_gpu_caps_get (ctx);
          guint delay_ms = (caps->focused_throttle_us == 0 && frame.refresh_rate > 0.0f)
            ? (guint) CLAMP ((int) ceilf (1000.0f / frame.refresh_rate) + 4, 10, 40)
            : 40;
          schedule_trailing_redraw (self, delay_ms);
        }
      CoglTexture *final_tex = self->capture.bg.tex;
      CoglTexture *diff_tex = self->capture.bg.tex;
      int tex_w = frame.copy_w;
      int tex_h = frame.copy_h;

      if (lg_blur_run (&self->blur,
                       ctx,
                       self->capture.bg.tex,
                       frame.copy_w,
                       frame.copy_h,
                       self->blur_radius,
                       frame.view_scale,
                       frame.bg_updated,
                       &final_tex,
                       &tex_w,
                       &tex_h,
                       &diff_tex))
        {
          float size_v[2] = { frame.draw_w, frame.draw_h };
          float pointer_v[2] = { self->pointer_x - frame.draw_x, self->pointer_y - frame.draw_y };
          float uv_rect[4] = {
            0.5f / (float) tex_w,
            0.5f / (float) tex_h,
            1.0f - (0.5f / (float) tex_w),
            1.0f - (0.5f / (float) tex_h)
          };

          cogl_pipeline_set_layer_texture (self->final_pipeline, 0, final_tex);
          cogl_pipeline_set_layer_texture (self->final_pipeline, 1, diff_tex);
          cogl_pipeline_set_uniform_float (self->final_pipeline, self->loc_size, 2, 1, size_v);
          cogl_pipeline_set_uniform_float (self->final_pipeline, self->loc_uv_rect, 4, 1, uv_rect);
          cogl_pipeline_set_uniform_float (self->final_pipeline, self->loc_bg_xform, 4, 1, frame.bg_xform);
          cogl_pipeline_set_uniform_float (self->final_pipeline, self->loc_pointer, 2, 1, pointer_v);
          cogl_pipeline_set_uniform_1f (self->final_pipeline, self->loc_hover, self->hover);
          float prof_refract = (self->profile == LIQUID_GLASS_PROFILE_WINDOW) ? 1.45f : 1.0f;
          float prof_ca = (self->profile == LIQUID_GLASS_PROFILE_WINDOW) ? 1.35f : 1.0f;
          float prof_spec = (self->profile == LIQUID_GLASS_PROFILE_WINDOW) ? 1.30f : 1.0f;
          cogl_pipeline_set_uniform_1f (self->final_pipeline, self->loc_refraction, self->refraction * prof_refract);
          cogl_pipeline_set_uniform_1f (self->final_pipeline, self->loc_ca, self->chromatic_aberration * prof_ca);
          cogl_pipeline_set_uniform_1f (self->final_pipeline, self->loc_specular, self->specular_intensity * prof_spec);
          cogl_pipeline_set_uniform_1f (self->final_pipeline, self->loc_saturation, self->saturation);
          cogl_pipeline_set_uniform_1f (self->final_pipeline, self->loc_glow, self->touch_glow);
          cogl_pipeline_set_uniform_1f (self->final_pipeline, self->loc_corner_r, frame.corner_r);
          cogl_pipeline_set_uniform_1f (self->final_pipeline, self->loc_adaptive, self->adaptive_contrast);
          cogl_pipeline_set_uniform_1f (self->final_pipeline, self->loc_fg_luma, self->fg_luminance);
          cogl_pipeline_set_uniform_1f (self->final_pipeline, self->loc_min_contrast, self->min_contrast);
          cogl_pipeline_set_uniform_1f (self->final_pipeline, self->loc_diffusion, self->diffusion);

          gint64 draw_t0 = prof ? g_get_monotonic_time () : 0;
          cogl_framebuffer_draw_textured_rectangle (fb,
                                                    self->final_pipeline,
                                                    frame.draw_x, frame.draw_y,
                                                    frame.draw_x + frame.draw_w, frame.draw_y + frame.draw_h,
                                                    0.0f, 0.0f,
                                                    1.0f, 1.0f);
          if (prof)
            {
              gint64 now_us = g_get_monotonic_time ();
              lg_profiler_record_draw ((guint64) (frame.draw_w * frame.draw_h),
                                       now_us - draw_t0,
                                       now_us - paint_t0);
            }
        }
    }

  clutter_actor_continue_paint (actor, paint_context);
}

static void
liquid_glass_effect_dispose (GObject *object)
{
  LiquidGlassEffect *self = LIQUID_GLASS_EFFECT (object);

  cancel_deferred_redraw (self);
  cancel_trailing_redraw (self);
  lg_capture_release (&self->capture);
  lg_blur_context_dispose (&self->blur);
  g_clear_object (&self->final_pipeline);
  self->final_ctx = NULL;
  if (!self->disposed)
    {
      self->disposed = TRUE;
      lg_profiler_effect_destroyed ();
    }

  G_OBJECT_CLASS (liquid_glass_effect_parent_class)->dispose (object);
}

static void
liquid_glass_effect_class_init (LiquidGlassEffectClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  ClutterEffectClass *effect_class = CLUTTER_EFFECT_CLASS (klass);

  object_class->dispose = liquid_glass_effect_dispose;
  effect_class->paint = liquid_glass_effect_paint;
}

static void
liquid_glass_effect_init (LiquidGlassEffect *self)
{
  lg_capture_init (&self->capture);
  lg_blur_context_init (&self->blur);

  self->profile = LIQUID_GLASS_PROFILE_WINDOW;
  self->refraction = 24.0f;
  self->blur_radius = 10.0f;
  self->chromatic_aberration = 0.24f;
  self->specular_intensity = 0.34f;
  self->saturation = 1.18f;
  self->touch_glow = 0.09f;
  self->hover = 0.0f;
  self->adaptive_contrast = 0.0f;
  self->fg_luminance = 1.0f;
  self->min_contrast = 4.5f;
  self->diffusion = 0.22f;
  self->corner_radius = 15.0f;
  lg_profiler_effect_created ();
}

LiquidGlassEffect *
liquid_glass_effect_new (void)
{
  return g_object_new (LIQUID_GLASS_TYPE_EFFECT, NULL);
}

void
liquid_glass_effect_set_profile (LiquidGlassEffect  *self,
                                 LiquidGlassProfile  profile)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (self->profile != profile)
    {
      self->profile = profile;
      self->pointer_only_repaint = FALSE;
      lg_capture_invalidate (&self->capture);
      clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
    }
}

void
liquid_glass_effect_invalidate (LiquidGlassEffect *self)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  self->pointer_only_repaint = FALSE;
  lg_capture_invalidate (&self->capture);
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_release_resources (LiquidGlassEffect *self)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  cancel_deferred_redraw (self);
  cancel_trailing_redraw (self);
  lg_capture_release (&self->capture);
  lg_blur_context_release_targets (&self->blur);
}

void
liquid_glass_effect_set_pointer (LiquidGlassEffect *self,
                                 float              x,
                                 float              y,
                                 float              hover)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (fabsf (x - self->pointer_x) < 3.0f &&
      fabsf (y - self->pointer_y) < 3.0f &&
      fabsf (hover - self->hover) < 0.01f)
    return;

  self->pointer_x = x;
  self->pointer_y = y;
  self->hover = hover;
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_set_refraction (LiquidGlassEffect *self,
                                    float              strength)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (fabsf (self->refraction - strength) < 0.0001f)
    return;

  self->refraction = strength;
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_set_blur_radius (LiquidGlassEffect *self,
                                     float              radius)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (fabsf (self->blur_radius - radius) < 0.001f)
    return;

  self->blur_radius = radius;
  lg_blur_context_invalidate (&self->blur);
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_set_chromatic_aberration (LiquidGlassEffect *self,
                                            float              amount)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (fabsf (self->chromatic_aberration - amount) < 0.0001f)
    return;

  self->chromatic_aberration = amount;
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_set_specular_intensity (LiquidGlassEffect *self,
                                          float              intensity)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (fabsf (self->specular_intensity - intensity) < 0.0001f)
    return;

  self->specular_intensity = intensity;
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_set_saturation (LiquidGlassEffect *self,
                                  float              saturation)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (fabsf (self->saturation - saturation) < 0.0001f)
    return;

  self->saturation = saturation;
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_set_touch_glow (LiquidGlassEffect *self,
                                  float              intensity)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (fabsf (self->touch_glow - intensity) < 0.0001f)
    return;

  self->touch_glow = intensity;
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_set_adaptive_contrast (LiquidGlassEffect *self,
                                           float              strength)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (fabsf (self->adaptive_contrast - strength) < 0.0001f)
    return;

  self->adaptive_contrast = strength;
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_set_min_contrast (LiquidGlassEffect *self,
                                      float              min_contrast)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (fabsf (self->min_contrast - min_contrast) < 0.0001f)
    return;

  self->min_contrast = min_contrast;
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_set_fg_luminance (LiquidGlassEffect *self,
                                      float              fg_luminance)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (fabsf (self->fg_luminance - fg_luminance) < 0.0001f)
    return;

  self->fg_luminance = fg_luminance;
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_set_diffusion (LiquidGlassEffect *self,
                                   float              diffusion)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  if (fabsf (self->diffusion - diffusion) < 0.0001f)
    return;

  self->diffusion = diffusion;
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}

void
liquid_glass_effect_set_corner_radius (LiquidGlassEffect *self,
                                       float              radius)
{
  g_return_if_fail (LIQUID_GLASS_IS_EFFECT (self));

  float r = fmaxf (0.0f, radius);
  if (fabsf (self->corner_radius - r) < 0.0001f)
    return;

  self->corner_radius = r;
  self->pointer_only_repaint = TRUE;
  clutter_effect_queue_repaint (CLUTTER_EFFECT (self));
}
