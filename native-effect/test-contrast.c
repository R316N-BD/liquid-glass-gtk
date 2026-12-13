#include "lg-contrast.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static void
assert_near (const char *label, float actual, float expected, float tol)
{
  float diff = fabsf (actual - expected);
  if (diff > tol)
    {
      fprintf (stderr,
               "FAIL [%s]: actual=%.6f expected=%.6f tol=%.6f\n",
               label, actual, expected, tol);
      assert (diff <= tol);
    }
}

static void
test_mandatory_luminance (void)
{
  float l_white = lg_relative_luminance (1.0f, 1.0f, 1.0f);
  float l_black = lg_relative_luminance (0.0f, 0.0f, 0.0f);
  float l_gray  = lg_relative_luminance (128.0f / 255.0f, 128.0f / 255.0f, 128.0f / 255.0f);
  float l_red   = lg_relative_luminance (1.0f, 0.0f, 0.0f);
  float l_green = lg_relative_luminance (0.0f, 1.0f, 0.0f);
  float l_blue  = lg_relative_luminance (0.0f, 0.0f, 1.0f);

  assert_near ("white #FFFFFF", l_white, 1.0000f, 1e-4f);
  assert_near ("black #000000", l_black, 0.0000f, 1e-4f);
  assert_near ("gray #808080",  l_gray,  0.21586f, 1e-3f);
  assert_near ("red #FF0000",   l_red,   0.21260f, 1e-4f);
  assert_near ("green #00FF00", l_green, 0.71520f, 1e-4f);
  assert_near ("blue #0000FF",  l_blue,  0.07220f, 1e-4f);

  /* sRGB linear threshold boundary (0.04045) */
  assert_near ("sRGB threshold low",  lg_srgb_channel_to_linear (0.04045f), 0.04045f / 12.92f, 1e-6f);
  assert_near ("sRGB threshold high", lg_srgb_channel_to_linear (0.04046f), powf ((0.04046f + 0.055f) / 1.055f, 2.4f), 1e-6f);
}

static void
test_mandatory_contrast (void)
{
  float l_white = lg_relative_luminance (1.0f, 1.0f, 1.0f);
  float l_black = lg_relative_luminance (0.0f, 0.0f, 0.0f);
  float l_gray  = lg_relative_luminance (128.0f / 255.0f, 128.0f / 255.0f, 128.0f / 255.0f);

  assert_near ("black on white", lg_wcag_contrast (l_black, l_white), 21.0f, 1e-3f);
  assert_near ("white on black", lg_wcag_contrast (l_white, l_black), 21.0f, 1e-3f);
  assert_near ("gray on white",  lg_wcag_contrast (l_gray, l_white),  3.95f, 0.03f);
  assert_near ("gray on black",  lg_wcag_contrast (l_gray, l_black),  5.32f, 0.03f);
}

static void
test_resolver_tiers_and_boundaries (void)
{
  LgContrastDecision d;

  /* Neutral when adaptive_strength == 0.0 even on worst-case white-on-white */
  lg_resolve_surface_contrast (1.0f, 1.0f, 4.5f, 0.0f, &d);
  assert (d.tier == LG_CONTRAST_KEEP);
  assert_near ("neutral strength=0 alpha", d.scrim_alpha, 0.0f, 1e-6f);
  assert_near ("neutral strength=0 cr",    d.resolved_contrast, 1.0f, 1e-4f);

  /* Tier 1 (KEEP): dark background behind white text already passes 4.5:1 */
  lg_resolve_surface_contrast (0.10f, 1.0f, 4.5f, 1.0f, &d);
  assert (d.tier == LG_CONTRAST_KEEP);
  assert_near ("keep alpha", d.scrim_alpha, 0.0f, 1e-6f);
  assert (d.resolved_contrast >= 4.5f);

  /* Exact 4.5:1 boundary for white fg (L_bg = (1.05 / 4.5) - 0.05 = 0.183333) */
  lg_resolve_surface_contrast (0.183334f, 1.0f, 4.5f, 1.0f, &d);
  assert (d.tier == LG_CONTRAST_KEEP);

  /* Tier 2 (ADJUST_TINT): mild deficit just above 0.183333 (e.g. #808080 L=0.21586) */
  lg_resolve_surface_contrast (0.21586f, 1.0f, 4.5f, 1.0f, &d);
  assert (d.tier == LG_CONTRAST_ADJUST_TINT);
  assert (d.scrim_alpha > 0.0f && d.scrim_alpha <= 0.35f);
  assert_near ("tier 2 meets 4.5:1", d.resolved_contrast, 4.5f, 1e-2f);

  /* Tier 3 (REINFORCE): mid-light background (L=0.45) */
  lg_resolve_surface_contrast (0.45f, 1.0f, 4.5f, 1.0f, &d);
  assert (d.tier == LG_CONTRAST_REINFORCE);
  assert (d.scrim_alpha > 0.35f && d.scrim_alpha <= 0.72f);
  assert_near ("tier 3 meets 4.5:1", d.resolved_contrast, 4.5f, 1e-2f);

  /* Tier 4 (SOLID_FALLBACK): white background behind white text (L=1.0) */
  lg_resolve_surface_contrast (1.0f, 1.0f, 4.5f, 1.0f, &d);
  assert (d.tier == LG_CONTRAST_SOLID_FALLBACK);
  assert (d.scrim_alpha > 0.72f && d.scrim_alpha <= 1.0f);
  assert_near ("tier 4 meets 4.5:1", d.resolved_contrast, 4.5f, 1e-2f);

  /* Dark text (fg=0.0) on dark background (bg=0.0) -> light scrim fallback */
  lg_resolve_surface_contrast (0.0f, 0.0f, 4.5f, 1.0f, &d);
  assert (d.tier == LG_CONTRAST_ADJUST_TINT);
  assert_near ("dark-on-dark meets 4.5:1", d.resolved_contrast, 4.5f, 1e-2f);

  /* WCAG 1.4.3 Large Text / 1.4.11 UI Components (3.0:1) */
  lg_resolve_surface_contrast (0.50f, 1.0f, 3.0f, 1.0f, &d);
  assert (d.resolved_contrast >= 3.0f - 1e-2f);
}

int
main (void)
{
  test_mandatory_luminance ();
  test_mandatory_contrast ();
  test_resolver_tiers_and_boundaries ();
  printf ("All WCAG sRGB, luminance, contrast, and 4-tier resolver tests passed.\n");
  return 0;
}
