# Liquid Glass: How It Works

This document describes the effect with the fixed `lg-shaders.h`. The parts about capture, paint order, and theming come from excerpts of the other files rather than the full files.

## 1. The Light Path

```
background behind the window
  → GPU capture
  → Dual Kawase blur
  → edge lens (Snell + dispersion)
  → in-glass diffusion + cursor glow
  → contrast protection
  → surface reflection
  → window contents, painted on top
```

| File | Role |
|---|---|
| `native-effect/lg-capture.c` | Copies what is behind the window |
| `native-effect/lg-blur.c` | Runs the blur passes |
| `native-effect/lg-shaders.h` | All optics (GLSL in C macros) |
| `native-effect/liquid-glass-effect.c` | Uniforms, profiles, defaults, and paint order |
| `gtk-3.0/gtk.css`, `gtk-4.0/gtk.css` | Make backgrounds transparent |

## 2. Behind the Window

Capture uses `cogl_framebuffer_blit` and only updates the redrawn area, at most every 33 ms (focused window) or 66 ms (unfocused). It uses `frame_rect` so the glass does not leak into the shadow area. When a window is maximized or fullscreen, the corner radius becomes zero.

The blur downsamples and upsamples the image multiple times. Averaging is done in approximate linear light (square, average, square root), which avoids darkened seams between saturated colors.

## 3. The Lens

**Shape.** A rounded-rectangle signed distance function (SDF) tells how far each pixel is from the border. Only a curved band along the border acts as a lens:

`band_w = min(clamp(short_side × 0.075, 8, 52), short_side × 0.32)`

The center is flat and lets light pass straight through.

**Bevel profile.** With `t = 0` at the outer edge and `t = 1` where the flat face begins, the height is `h(t) = (1 − (1 − t)⁴)^¼`. The rise is steep at the edge and blends smoothly into the center.

**Refraction (Snell).** A ray entering the glass (index 1.5) bends, shifting the background point you see:

`offset = depth × tan(θ_in − θ_refracted)`, with `sin θ_refracted = sin θ_in / 1.5`

Thickness is `u_refraction` (scaled down on small elements), and depth is `thickness × (1 + h)`. The offset points inward toward the window interior.

Calculated offset with the window-profile defaults (34.8 px thickness):

| Distance from edge | 600×360 window | 1920×1080 window |
|---|---|---|
| 1 px | 43.7 px | 39.5 px |
| 3 px | 30.2 px | 27.6 px |
| 6 px | 17.4 px | 18.0 px |
| 12 px | 5.4 px | 9.1 px |
| 20 px | 0.5 px | 4.0 px |

**Corners.** The offset direction is computed with a radius at least equal to the band width. This makes it turn smoothly without a diagonal crease.

**Dispersion.** Blue has a higher refractive index than red and bends more. `u_ca` controls how much the indices separate around 1.5.

## 4. Inside the Glass

1. **Saturation:** restores color lost during blurring.
2. **Diffusion:** blends the image with the 1/4-resolution version in linear light without adding extra light. Slightly stronger in the top-left corner.
3. **Cursor glow:** a soft spot around the pointer, added before contrast protection.
4. **Contrast protection:** compares background luminance against text luminance (`u_fg_luma`). If contrast is insufficient, blends in only as much dark veil (for light text) or light veil (for dark text) as needed.

The WCAG contrast ratio is `(L_light + 0.05) / (L_dark + 0.05)`.

This guarantee has limits: it applies when `u_adaptive = 1`, inside the window interior, and for the reference text color. Gray or dimmed text may fall below 4.5:1.

## 5. Surface and Output

Reflection uses Schlick's Fresnel approximation: the steeper the surface angle, the more it reflects. There is a primary highlight from the top-left and a weaker one on the opposite side. Reflected light is subtracted from transmitted light. The 4% reflection on the flat face is omitted so it does not create a veil over the entire window.

The output is converted back to sRGB with premultiplied alpha, as required by Cogl.

## 6. Inside the Window

Glass is drawn first and window contents afterward (`clutter_actor_continue_paint`), so text, buttons, and icons are neither blurred nor distorted.

The GTK theme makes structural backgrounds transparent so the glass shows through. When glass overlaps glass, the upper window captures the lower window already composited with its contents.

## 7. Parameters

| In C | Current default | Suggested | Effect |
|---|---|---|---|
| `refraction` | 24 | keep | Glass thickness in px (window: ×1.45) |
| `blur_radius` | 10 | keep | Blur radius |
| `chromatic_aberration` | 0.24 | 0.08 | Color fringing (window: ×1.35) |
| `specular_intensity` | 0.34 | keep | Edge highlights (window: ×1.30) |
| `saturation` | 1.18 | keep | Color vibrancy |
| `touch_glow` | 0.09 | keep | Cursor glow |
| `adaptive_contrast` | 0.0 (off) | 1.0 | Contrast protection |
| `fg_luminance` | 1.0 | 1.0 for white text | Text luminance |
| `min_contrast` | 4.5 | keep | Minimum contrast |
| `diffusion` | 0.22 | keep | Light scattering |
| `corner_radius` | 15 | keep | Corner radius |

GNOME Shell extension controls can override these values at runtime.

## 8. What Was Fixed

| Before | Now |
|---|---|
| Red bent more than blue | Blue bends more |
| Arbitrary refraction curve | Curved bevel with Snell's law |
| Offset dropped to zero in the last 2.5 px | Drop-off removed |
| Diagonal crease in corners | Continuous direction |
| No Fresnel | Schlick Fresnel |
| Light blended in sRGB | Blended in linear light |
| Approximate conversion darkened dark tones | Exact sRGB formula |
| Dark text on black: 1.52:1 | 4.52:1 |
| White text under cursor: 3.35:1 | 4.52:1 |
| Diffusion added light | Only redistributes light |

The "Before" contrast values reproduce the original file's calculation. The "Now" values were measured in a test render with protection at maximum.

## 9. What Is Still Not Physical

- Dispersion is exaggerated: ordinary glass is close to 0.016.
- Kawase blur imitates scattering rather than simulating it.
- The background is treated as flush against the bottom face of the glass, without a second refraction.
- There is no total internal reflection or color absorption by the glass.
- Saturation and cursor glow are visual choices.

## 10. Apply and Test

1. Keep the original (a commit is enough).
2. Replace `native-effect/lg-shaders.h` with the new one. `lg-physics-fix.glsl` from the first version must not be used.
3. If you want the suggested defaults, adjust in `liquid-glass-effect.c`:

```c
self->adaptive_contrast    = 1.0f;
self->chromatic_aberration = 0.08f;
```

4. Rebuild, install as usual, and run `meson test` and `test-gpu-shader`.
5. On Wayland, log out and back in to load the updated library.

Already verified: header compilation with `gcc -Werror`, validation in GLSL 1.20 and ES 1.00, and rendering outside GNOME. Not yet tested: Mutter, project tests, and performance (there are more `pow()` calls per pixel).

## 11. Troubleshooting

| Symptom | What to check |
|---|---|
| Shader compilation error | Keep the full message with line number |
| Nothing changed on screen | Whether the library was reinstalled and the session restarted |
| Lens too weak or too strong | `refraction` |
| Color fringing | `chromatic_aberration` |
| Window too dark or too bright | `adaptive_contrast` and `fg_luminance` |
| Pixel color test fails | Expected if it uses the old visual values |
