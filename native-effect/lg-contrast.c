#include "lg-contrast.h"

#include <math.h>
#include <stddef.h>

static float
clamp01 (float v)
{
  if (v < 0.0f)
    return 0.0f;
  if (v > 1.0f)
    return 1.0f;
  return v;
}

/** Convert a single sRGB channel [0, 1] to linear RGB per IEC 61966-2-1 / WCAG 2.x. */
float
lg_srgb_channel_to_linear (float c)
{
  float v = clamp01 (c);
  if (v <= 0.04045f)
    return v / 12.92f;
  return powf ((v + 0.055f) / 1.055f, 2.4f);
}

/** Compute WCAG relative luminance from sRGB [0, 1] channels. */
float
lg_relative_luminance (float r_srgb, float g_srgb, float b_srgb)
{
  float r = lg_srgb_channel_to_linear (r_srgb);
  float g = lg_srgb_channel_to_linear (g_srgb);
  float b = lg_srgb_channel_to_linear (b_srgb);
  return 0.2126f * r + 0.7152f * g + 0.0722f * b;
}

/** Compute WCAG contrast ratio CR = (L_lighter + 0.05) / (L_darker + 0.05). */
float
lg_wcag_contrast (float luma_a, float luma_b)
{
  float a = clamp01 (luma_a);
  float b = clamp01 (luma_b);
  float lighter = a > b ? a : b;
  float darker = a > b ? b : a;
  return (lighter + 0.05f) / (darker + 0.05f);
}

/**
 * 4-tier Surface Contrast Resolver:
 *   1. KEEP: contrast already >= min_contrast -> alpha = 0
 *   2. ADJUST_TINT: mild deficit (required scrim <= 0.35)
 *   3. REINFORCE: moderate/high deficit (0.35 < scrim <= 0.72)
 *   4. SOLID_FALLBACK: extreme deficit (scrim > 0.72)
 */
void
lg_resolve_surface_contrast (float               bg_luma,
                                  float               fg_luma,
                                  float               min_contrast,
                                  float               adaptive_strength,
                                  LgContrastDecision *out)
{
  float bg = clamp01 (bg_luma);
  float fg = clamp01 (fg_luma);
  float target_cr = min_contrast > 1.0f ? min_contrast : 1.0f;
  float strength = clamp01 (adaptive_strength);
  float cr = lg_wcag_contrast (bg, fg);
  float scrim_luma = (fg >= 0.5f) ? 0.03f : 0.96f;
  float required_alpha = 0.0f;
  LgContrastTier tier = LG_CONTRAST_KEEP;

  if (!out)
    return;

  if (cr < target_cr && strength > 0.0f)
    {
      float target_bg;
      float denom;

      if (fg >= 0.5f)
        {
          /* Light text: darken background toward scrim_luma */
          target_bg = ((fg + 0.05f) / target_cr) - 0.05f;
          target_bg = clamp01 (target_bg);
          denom = bg - scrim_luma;
          required_alpha = (denom > 1e-4f) ? clamp01 ((bg - target_bg) / denom) : 1.0f;
        }
      else
        {
          /* Dark text: lighten background toward scrim_luma */
          target_bg = ((fg + 0.05f) * target_cr) - 0.05f;
          target_bg = clamp01 (target_bg);
          denom = scrim_luma - bg;
          required_alpha = (denom > 1e-4f) ? clamp01 ((target_bg - bg) / denom) : 1.0f;
        }

      required_alpha = clamp01 (required_alpha * strength);

      if (required_alpha <= 0.001f)
        tier = LG_CONTRAST_KEEP;
      else if (required_alpha <= 0.35f)
        tier = LG_CONTRAST_ADJUST_TINT;
      else if (required_alpha <= 0.72f)
        tier = LG_CONTRAST_REINFORCE;
      else
        tier = LG_CONTRAST_SOLID_FALLBACK;
    }

  out->tier = tier;
  out->initial_contrast = cr;
  out->scrim_alpha = required_alpha;
  out->scrim_luma = scrim_luma;
  out->effective_bg_luma = bg + (scrim_luma - bg) * required_alpha;
  out->resolved_contrast = lg_wcag_contrast (out->effective_bg_luma, fg);
}
