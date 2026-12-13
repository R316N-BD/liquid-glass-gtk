#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
  LG_CONTRAST_KEEP = 0,
  LG_CONTRAST_ADJUST_TINT = 1,
  LG_CONTRAST_REINFORCE = 2,
  LG_CONTRAST_SOLID_FALLBACK = 3
} LgContrastTier;

typedef struct
{
  LgContrastTier tier;
  float          initial_contrast;
  float          scrim_alpha;
  float          scrim_luma;
  float          effective_bg_luma;
  float          resolved_contrast;
} LgContrastDecision;

float lg_srgb_channel_to_linear (float c);
float lg_relative_luminance (float r_srgb, float g_srgb, float b_srgb);
float lg_wcag_contrast (float luma_a, float luma_b);

void lg_resolve_surface_contrast (float               bg_luma,
                                  float               fg_luma,
                                  float               min_contrast,
                                  float               adaptive_strength,
                                  LgContrastDecision *out);

#ifdef __cplusplus
}
#endif
