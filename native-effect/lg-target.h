#pragma once

#include <cogl/cogl.h>

typedef struct
{
  CoglTexture *tex;
  CoglOffscreen *offscreen;
  CoglContext *ctx;
  CoglPixelFormat format;
  int w;
  int h;
} LgRenderTarget;

void     lg_render_target_release       (LgRenderTarget  *target);

gboolean lg_render_target_ensure        (LgRenderTarget  *target,
                                         CoglContext     *ctx,
                                         int              width,
                                         int              height);

gboolean lg_render_target_ensure_format (LgRenderTarget  *target,
                                         CoglContext     *ctx,
                                         int              width,
                                         int              height,
                                         CoglPixelFormat  format);
