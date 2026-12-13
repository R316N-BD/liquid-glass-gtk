#pragma once

/* Liquid Glass shaders.
 * u_refraction is the glass thickness in pixels; displacement follows Snell's law.
 * Light is mixed in linear space; sRGB only at texture input and final output.
 */

#define KAWASE_DECL \
  "uniform vec4 u_halfpixel;\n" \
  "vec4 lg_sq(vec4 s) { return vec4(s.rgb * s.rgb, s.a); }\n"

/* Blur averages in (approximate, gamma 2.0) linear light. */
#define KAWASE_DOWNSAMPLE_REPLACE \
  "vec2 uv = cogl_tex_coord0_in.st;\n" \
  "vec4 sum = lg_sq(texture2D(cogl_sampler0, uv)) * 4.0;\n" \
  "sum += lg_sq(texture2D(cogl_sampler0, clamp(uv - u_halfpixel.xy, vec2(0.0), vec2(1.0))));\n" \
  "sum += lg_sq(texture2D(cogl_sampler0, clamp(uv + u_halfpixel.xy, vec2(0.0), vec2(1.0))));\n" \
  "sum += lg_sq(texture2D(cogl_sampler0, clamp(uv + vec2(u_halfpixel.x, -u_halfpixel.y), vec2(0.0), vec2(1.0))));\n" \
  "sum += lg_sq(texture2D(cogl_sampler0, clamp(uv - vec2(u_halfpixel.x, -u_halfpixel.y), vec2(0.0), vec2(1.0))));\n" \
  "sum /= 8.0;\n" \
  "cogl_color_out = vec4(sqrt(sum.rgb), sum.a);\n"

#define KAWASE_UPSAMPLE_REPLACE \
  "vec2 uv = cogl_tex_coord0_in.st;\n" \
  "vec4 sum = lg_sq(texture2D(cogl_sampler0, clamp(uv + vec2(-u_halfpixel.x * 2.0, 0.0), vec2(0.0), vec2(1.0))));\n" \
  "sum += lg_sq(texture2D(cogl_sampler0, clamp(uv + vec2(-u_halfpixel.x, u_halfpixel.y), vec2(0.0), vec2(1.0)))) * 2.0;\n" \
  "sum += lg_sq(texture2D(cogl_sampler0, clamp(uv + vec2(0.0, u_halfpixel.y * 2.0), vec2(0.0), vec2(1.0))));\n" \
  "sum += lg_sq(texture2D(cogl_sampler0, clamp(uv + vec2(u_halfpixel.x, u_halfpixel.y), vec2(0.0), vec2(1.0)))) * 2.0;\n" \
  "sum += lg_sq(texture2D(cogl_sampler0, clamp(uv + vec2(u_halfpixel.x * 2.0, 0.0), vec2(0.0), vec2(1.0))));\n" \
  "sum += lg_sq(texture2D(cogl_sampler0, clamp(uv + vec2(u_halfpixel.x, -u_halfpixel.y), vec2(0.0), vec2(1.0)))) * 2.0;\n" \
  "sum += lg_sq(texture2D(cogl_sampler0, clamp(uv + vec2(0.0, -u_halfpixel.y * 2.0), vec2(0.0), vec2(1.0))));\n" \
  "sum += lg_sq(texture2D(cogl_sampler0, clamp(uv + vec2(-u_halfpixel.x, -u_halfpixel.y), vec2(0.0), vec2(1.0)))) * 2.0;\n" \
  "sum /= 12.0;\n" \
  "cogl_color_out = vec4(sqrt(sum.rgb), sum.a);\n"

#define LIQUID_GLASS_FRAGMENT_DECL \
  "uniform vec2 u_size;\n" \
  "uniform vec4 u_uv_rect;\n" \
  "uniform vec4 u_bg_xform;\n" \
  "uniform vec2 u_pointer;\n" \
  "uniform float u_hover;\n" \
  "uniform float u_refraction;\n" \
  "uniform float u_ca;\n" \
  "uniform float u_specular;\n" \
  "uniform float u_saturation;\n" \
  "uniform float u_glow;\n" \
  "uniform float u_corner_r;\n" \
  "uniform float u_adaptive;\n" \
  "uniform float u_fg_luma;\n" \
  "uniform float u_min_contrast;\n" \
  "uniform float u_diffusion;\n" \
  "\n" \
  "const float LG_IOR = 1.5;\n" \
  "\n" \
  "float lg_rounded_sdf(vec2 p, vec2 b, float r) {\n" \
  "  vec2 q = abs(p) - b + vec2(r);\n" \
  "  return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;\n" \
  "}\n" \
  "\n" \
  "vec3 lg_srgb_to_linear(vec3 c) {\n" \
  "  vec3 v = clamp(c, vec3(0.0), vec3(1.0));\n" \
  "  return mix(v / 12.92, pow((v + 0.055) / 1.055, vec3(2.4)), step(vec3(0.04045), v));\n" \
  "}\n" \
  "\n" \
  "vec3 lg_linear_to_srgb(vec3 c) {\n" \
  "  vec3 v = clamp(c, vec3(0.0), vec3(1.0));\n" \
  "  return mix(v * 12.92, 1.055 * pow(v, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), v));\n" \
  "}\n" \
  "\n" \
  "float lg_relative_luminance(vec3 srgb) {\n" \
  "  vec3 lin = lg_srgb_to_linear(srgb);\n" \
  "  return 0.2126 * lin.r + 0.7152 * lin.g + 0.0722 * lin.b;\n" \
  "}\n" \
  "\n" \
  "float lg_wcag_contrast(float l1, float l2) {\n" \
  "  float lighter = max(l1, l2);\n" \
  "  float darker = min(l1, l2);\n" \
  "  return (lighter + 0.05) / (darker + 0.05);\n" \
  "}\n" \
  "\n" \
  "vec3 lg_apply_saturation(vec3 c, float sat) {\n" \
  "  float luma = dot(c, vec3(0.299, 0.587, 0.114));\n" \
  "  return mix(vec3(luma), c, sat);\n" \
  "}\n" \
  "\n" \
  "// Edge direction. With r >= band width it is continuous across the lens band.\n" \
  "vec2 lg_edge_dir(vec2 p, vec2 b, float r) {\n" \
  "  vec2 q = abs(p) - b + vec2(r);\n" \
  "  vec2 g = (q.x > 0.0 && q.y > 0.0) ? normalize(q)\n" \
  "         : ((q.x > q.y) ? vec2(1.0, 0.0) : vec2(0.0, 1.0));\n" \
  "  return g * sign(p);\n" \
  "}\n" \
  "\n" \
  "// Convex squircle bevel, t = 0 at the edge. Returns (height, dh/dt).\n" \
  "vec2 lg_bevel_profile(float t) {\n" \
  "  float u = 1.0 - t;\n" \
  "  float u3 = u * u * u;\n" \
  "  float h = sqrt(sqrt(max(1.0 - u3 * u, 0.0001)));\n" \
  "  return vec2(h, u3 / (h * h * h));\n" \
  "}\n" \
  "\n" \
  "// Snell: lateral offset = depth * tan(theta_i - theta_t)\n" \
  "float lg_snell_offset(float slope, float depth, float ior) {\n" \
  "  float sin_t = slope / (ior * sqrt(1.0 + slope * slope));\n" \
  "  float tan_t = sin_t / sqrt(1.0 - sin_t * sin_t);\n" \
  "  return depth * (slope - tan_t) / (1.0 + slope * tan_t);\n" \
  "}\n" \
  "\n" \
  "// Schlick Fresnel\n" \
  "float lg_fresnel(float cos_i, float ior) {\n" \
  "  float f0 = (ior - 1.0) / (ior + 1.0);\n" \
  "  f0 *= f0;\n" \
  "  float m = 1.0 - clamp(cos_i, 0.0, 1.0);\n" \
  "  return f0 + (1.0 - f0) * m * m * m * m * m;\n" \
  "}\n" \
  "\n" \
  "// Volume scattering: mixes in linear light and adds no energy\n" \
  "vec3 lg_soft_light_diffusion(vec3 base_col, vec3 wide_col, vec2 uv, float strength) {\n" \
  "  if (strength <= 0.001) {\n" \
  "    return base_col;\n" \
  "  }\n" \
  "  float grad = 0.75 + 0.25 * smoothstep(0.0, 1.0, (1.0 - uv.x) * 0.55 + (1.0 - uv.y) * 0.45);\n" \
  "  float scattered = (1.0 - exp(-0.5 * strength)) * grad;\n" \
  "  return lg_linear_to_srgb(mix(lg_srgb_to_linear(base_col), lg_srgb_to_linear(wide_col), scattered));\n" \
  "}\n" \
  "\n" \
  "// Scrim colors (0.08, 0.09, 0.12) and (0.95, 0.96, 0.98), already linear\n" \
  "vec3 lg_scrim_linear(float fg_luma) {\n" \
  "  return (fg_luma >= 0.5) ? vec3(0.00719, 0.00857, 0.01298)\n" \
  "                          : vec3(0.89001, 0.91140, 0.95506);\n" \
  "}\n" \
  "\n" \
  "// Alpha for a linear-light mix towards the scrim\n" \
  "float lg_resolve_scrim_alpha(float bg_luma, float fg_luma, float min_cr, float strength, out float scrim_luma) {\n" \
  "  scrim_luma = dot(lg_scrim_linear(fg_luma), vec3(0.2126, 0.7152, 0.0722));\n" \
  "  float cr = min_cr + 0.05; // headroom for 8-bit rounding\n" \
  "  if (lg_wcag_contrast(bg_luma, fg_luma) >= cr || strength <= 0.001) {\n" \
  "    return 0.0;\n" \
  "  }\n" \
  "  float target = (fg_luma >= 0.5) ? (fg_luma + 0.05) / cr - 0.05\n" \
  "                                  : (fg_luma + 0.05) * cr - 0.05;\n" \
  "  float denom = scrim_luma - bg_luma;\n" \
  "  float alpha = (abs(denom) > 0.0001) ? clamp((target - bg_luma) / denom, 0.0, 1.0) : 1.0;\n" \
  "  return clamp(alpha * strength, 0.0, 1.0);\n" \
  "}\n"

#define LIQUID_GLASS_FRAGMENT_REPLACE \
  "vec2 uv = cogl_tex_coord0_in.st;\n" \
  "vec2 size = max(u_size, vec2(1.0));\n" \
  "vec2 pos = uv * size;\n" \
  "vec2 half_size = size * 0.5;\n" \
  "float corner_r = min(u_corner_r, min(half_size.x, half_size.y));\n" \
  "vec2 centered = pos - half_size;\n" \
  "\n" \
  "float d = lg_rounded_sdf(centered, half_size, corner_r);\n" \
  "float inside = 1.0 - smoothstep(-1.0, 0.75, d);\n" \
  "if (inside <= 0.001) {\n" \
  "  cogl_color_out = vec4(0.0);\n" \
  "  return;\n" \
  "}\n" \
  "\n" \
  "// Fast-path interior (~85% of pixels) vs curved lens border band (~15%)\n" \
  "float min_dim = min(size.x, size.y);\n" \
  "float band_w = min(clamp(min_dim * 0.075, 8.0, 52.0), min_dim * 0.32);\n" \
  "vec2 bg_scale = max(u_bg_xform.zw, vec2(0.0001));\n" \
  "vec2 bg_uv = (uv - u_bg_xform.xy) / bg_scale;\n" \
  "vec2 uv_g = clamp(bg_uv, u_uv_rect.xy, u_uv_rect.zw);\n" \
  "vec3 col;\n" \
  "float spec_add = 0.0;\n" \
  "float fresnel = 0.0;\n" \
  "\n" \
  "if (-d < band_w && (u_refraction > 0.001 || u_specular > 0.001)) {\n" \
  "  vec2 dir = lg_edge_dir(centered, half_size, max(corner_r, band_w));\n" \
  "  float t = clamp(-d / band_w, 1.0 / band_w, 1.0);\n" \
  "  vec2 prof = lg_bevel_profile(t);\n" \
  "  float thickness = u_refraction * clamp(min_dim / 120.0, 0.25, 1.0);\n" \
  "  float slope = prof.y * thickness / band_w;\n" \
  "  float depth = thickness * (1.0 + prof.x);\n" \
  "\n" \
  "  // Convex bevel: sample towards the inside of the window\n" \
  "  vec2 to_uv = -dir / (size * bg_scale);\n" \
  "  float off_g = lg_snell_offset(slope, depth, LG_IOR);\n" \
  "  uv_g = clamp(bg_uv + to_uv * off_g, u_uv_rect.xy, u_uv_rect.zw);\n" \
  "  vec3 rgb = texture2D(cogl_sampler0, uv_g).rgb;\n" \
  "\n" \
  "  // Dispersion: blue has the higher index, so it bends more than red\n" \
  "  if (u_ca > 0.001 && thickness > 0.001) {\n" \
  "    float disp = off_g * u_ca * 0.65;\n" \
  "    float off_r = max(0.0, off_g - disp);\n" \
  "    float off_b = off_g + disp;\n" \
  "    rgb.r = texture2D(cogl_sampler0, clamp(bg_uv + to_uv * off_r, u_uv_rect.xy, u_uv_rect.zw)).r;\n" \
  "    rgb.b = texture2D(cogl_sampler0, clamp(bg_uv + to_uv * off_b, u_uv_rect.xy, u_uv_rect.zw)).b;\n" \
  "  }\n" \
  "  col = lg_apply_saturation(rgb, u_saturation);\n" \
  "\n" \
  "  // Surface reflection. Keeps a minimum bevel so highlights survive refraction = 0.\n" \
  "  vec3 n = normalize(vec3(dir * max(slope, 0.5 * prof.y), 1.0));\n" \
  "  // The flat face's 4% is subtracted to avoid a veil and a step at the band limit\n" \
  "  fresnel = (lg_fresnel(n.z, LG_IOR) - lg_fresnel(1.0, LG_IOR)) * clamp(u_specular * 2.0, 0.0, 1.0);\n" \
  "  vec3 half_v = normalize(normalize(vec3(-0.707, -0.707, 0.2)) + vec3(0.0, 0.0, 1.0));\n" \
  "  vec3 half_back = vec3(-half_v.xy, half_v.z);\n" \
  "  float lobe = pow(max(dot(n, half_v), 0.0), 40.0) + 0.35 * pow(max(dot(n, half_back), 0.0), 40.0);\n" \
  "  spec_add = u_specular * lobe * (1.0 - smoothstep(0.0, 0.45, t));\n" \
  "} else {\n" \
  "  col = lg_apply_saturation(texture2D(cogl_sampler0, uv_g).rgb, u_saturation);\n" \
  "}\n" \
  "\n" \
  "// Fetch 1/4 diffusion target at most once (diffusion, contrast, reflection)\n" \
  "vec3 wide_col = vec3(0.0);\n" \
  "if (u_diffusion > 0.001 || u_adaptive > 0.001 || fresnel > 0.001) {\n" \
  "  wide_col = lg_apply_saturation(texture2D(cogl_sampler1, uv_g).rgb, u_saturation);\n" \
  "}\n" \
  "\n" \
  "// Phase 07: Organic light diffusion (1/4 target cogl_sampler1, separate from blur)\n" \
  "if (u_diffusion > 0.001) {\n" \
  "  col = lg_soft_light_diffusion(col, wide_col, uv, u_diffusion);\n" \
  "}\n" \
  "\n" \
  "vec3 lin = lg_srgb_to_linear(col);\n" \
  "\n" \
  "// Touch Glow is light inside the glass: added BEFORE the contrast scrim\n" \
  "if (u_hover > 0.001 && u_glow > 0.001) {\n" \
  "  vec2 pd = pos - u_pointer;\n" \
  "  lin += vec3(0.5 * u_glow * u_hover * exp(-dot(pd, pd) / (2.0 * 110.0 * 110.0)));\n" \
  "}\n" \
  "lin = clamp(lin, 0.0, 1.0);\n" \
  "\n" \
  "// Phase 6.3/6.4: Adaptive contrast protection over composed background\n" \
  "if (u_adaptive > 0.001) {\n" \
  "  float local_luma = dot(lin, vec3(0.2126, 0.7152, 0.0722));\n" \
  "  float wide_luma = lg_relative_luminance(wide_col);\n" \
  "  float worst_neighbor = (u_fg_luma >= 0.5)\n" \
  "    ? max(local_luma, wide_luma)\n" \
  "    : min(local_luma, wide_luma);\n" \
  "  float regional_luma = mix(local_luma, worst_neighbor, 0.65);\n" \
  "  float scrim_luma;\n" \
  "  float scrim_alpha = lg_resolve_scrim_alpha(regional_luma, u_fg_luma, u_min_contrast, u_adaptive, scrim_luma);\n" \
  "  lin = mix(lin, lg_scrim_linear(u_fg_luma), scrim_alpha);\n" \
  "}\n" \
  "\n" \
  "// Surface reflection: what is reflected is not transmitted\n" \
  "if (fresnel > 0.001) {\n" \
  "  lin = mix(lin, mix(lg_srgb_to_linear(wide_col), vec3(1.0), 0.5), fresnel);\n" \
  "}\n" \
  "lin += vec3(spec_add);\n" \
  "\n" \
  "// Premultiplied alpha output required by Cogl default blending\n" \
  "vec3 out_rgb = lg_linear_to_srgb(lin) * inside;\n" \
  "cogl_color_out = vec4(out_rgb, inside);\n"
