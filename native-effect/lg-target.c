#include "lg-target.h"

void
lg_render_target_release (LgRenderTarget *target)
{
  g_return_if_fail (target != NULL);

  g_clear_object (&target->offscreen);
  g_clear_object (&target->tex);
  target->ctx = NULL;
  target->format = COGL_PIXEL_FORMAT_ANY;
  target->w = 0;
  target->h = 0;
}

static gboolean
allocate_target (LgRenderTarget  *target,
                 CoglContext     *ctx,
                 int              width,
                 int              height,
                 CoglPixelFormat  format)
{
  g_autoptr (GError) error = NULL;

  target->tex = (format != COGL_PIXEL_FORMAT_ANY)
    ? cogl_texture_2d_new_with_format (ctx, width, height, format)
    : cogl_texture_2d_new_with_size (ctx, width, height);
  if (!target->tex)
    return FALSE;

  target->offscreen = cogl_offscreen_new_with_texture (target->tex);
  if (!target->offscreen)
    {
      lg_render_target_release (target);
      return FALSE;
    }

  if (!cogl_framebuffer_allocate (COGL_FRAMEBUFFER (target->offscreen), &error))
    {
      lg_render_target_release (target);
      return FALSE;
    }

  cogl_framebuffer_orthographic (COGL_FRAMEBUFFER (target->offscreen),
                                 0.0f, 0.0f,
                                 (float) width, (float) height,
                                 -1.0f, 1.0f);

  target->ctx = ctx;
  target->format = format;
  target->w = width;
  target->h = height;
  return TRUE;
}

gboolean
lg_render_target_ensure_format (LgRenderTarget  *target,
                                CoglContext     *ctx,
                                int              width,
                                int              height,
                                CoglPixelFormat  format)
{
  g_return_val_if_fail (target != NULL, FALSE);
  g_return_val_if_fail (ctx != NULL, FALSE);

  if (width < 1 || height < 1)
    return FALSE;

  if (target->tex && target->offscreen &&
      target->ctx == ctx &&
      target->w == width && target->h == height &&
      target->format == format)
    return TRUE;

  lg_render_target_release (target);

  if (allocate_target (target, ctx, width, height, format))
    return TRUE;

  if (format != COGL_PIXEL_FORMAT_ANY)
    return allocate_target (target, ctx, width, height, COGL_PIXEL_FORMAT_ANY);

  return FALSE;
}

gboolean
lg_render_target_ensure (LgRenderTarget *target,
                         CoglContext    *ctx,
                         int             width,
                         int             height)
{
  return lg_render_target_ensure_format (target, ctx, width, height, COGL_PIXEL_FORMAT_ANY);
}
