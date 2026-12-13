#pragma once

#include <clutter/clutter.h>

G_BEGIN_DECLS

typedef enum
{
  LIQUID_GLASS_PROFILE_WINDOW = 0,
  LIQUID_GLASS_PROFILE_POPOVER = 1,
  LIQUID_GLASS_PROFILE_PANEL = 2,
  LIQUID_GLASS_PROFILE_MODAL = 3,
  LIQUID_GLASS_PROFILE_OSD = 4
} LiquidGlassProfile;

#define LIQUID_GLASS_TYPE_PROFILE (liquid_glass_profile_get_type ())
GType liquid_glass_profile_get_type (void) G_GNUC_CONST;

#define LIQUID_GLASS_TYPE_EFFECT (liquid_glass_effect_get_type ())

G_DECLARE_FINAL_TYPE (LiquidGlassEffect,
                      liquid_glass_effect,
                      LIQUID_GLASS,
                      EFFECT,
                      ClutterEffect)

LiquidGlassEffect *liquid_glass_effect_new (void);

void liquid_glass_effect_set_profile (LiquidGlassEffect  *self,
                                      LiquidGlassProfile  profile);

void liquid_glass_effect_invalidate (LiquidGlassEffect *self);

void liquid_glass_effect_release_resources (LiquidGlassEffect *self);

void liquid_glass_effect_set_pointer (LiquidGlassEffect *self,
                                      float              x,
                                      float              y,
                                      float              hover);

void liquid_glass_effect_set_refraction (LiquidGlassEffect *self,
                                         float              strength);

void liquid_glass_effect_set_blur_radius (LiquidGlassEffect *self,
                                          float              radius);

void liquid_glass_effect_set_chromatic_aberration (LiquidGlassEffect *self,
                                                   float              amount);

void liquid_glass_effect_set_specular_intensity (LiquidGlassEffect *self,
                                                 float              intensity);

void liquid_glass_effect_set_saturation (LiquidGlassEffect *self,
                                         float              saturation);

void liquid_glass_effect_set_touch_glow (LiquidGlassEffect *self,
                                         float              intensity);

void liquid_glass_effect_set_adaptive_contrast (LiquidGlassEffect *self,
                                                float              strength);

void liquid_glass_effect_set_min_contrast (LiquidGlassEffect *self,
                                           float              min_contrast);

void liquid_glass_effect_set_fg_luminance (LiquidGlassEffect *self,
                                           float              fg_luminance);

void liquid_glass_effect_set_diffusion (LiquidGlassEffect *self,
                                        float              diffusion);

void liquid_glass_effect_set_corner_radius (LiquidGlassEffect *self,
                                            float              radius);

G_END_DECLS
