#pragma once

#include "lg-target.h"

typedef struct
{
  CoglContext *ctx;
  CoglPipeline *downsample_pipeline;
  CoglPipeline *upsample_pipeline;
  int loc_ds_halfpixel;
  int loc_us_halfpixel;

  LgRenderTarget down1;
  LgRenderTarget down2;
  LgRenderTarget down3;
  LgRenderTarget down4;
  gboolean dirty;
} LgBlurContext;

void     lg_blur_context_init       (LgBlurContext *blur);
void     lg_blur_context_invalidate (LgBlurContext *blur);
void     lg_blur_context_release_targets (LgBlurContext *blur);
void     lg_blur_context_dispose (LgBlurContext *blur);

gboolean lg_blur_run             (LgBlurContext  *blur,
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
                                  CoglTexture   **out_diff_tex);
