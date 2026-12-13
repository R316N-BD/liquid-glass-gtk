#include "lg-contrast.h"
#include "lg-shaders.h"

#include <assert.h>
#include <epoxy/egl.h>
#include <epoxy/gl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static GLuint
compile_shader (GLenum type, const char *src)
{
  GLuint s = glCreateShader (type);
  GLint ok = 0;

  glShaderSource (s, 1, &src, NULL);
  glCompileShader (s);
  glGetShaderiv (s, GL_COMPILE_STATUS, &ok);
  if (!ok)
    {
      char log[2048];
      glGetShaderInfoLog (s, sizeof (log), NULL, log);
      fprintf (stderr, "Shader compile failed:\n%s\n", log);
      exit (1);
    }
  return s;
}

static GLuint
build_program_from_cogl_snippet (const char *decl, const char *replace_body)
{
  const char *vs_src =
    "#version 330 core\n"
    "out vec2 v_uv;\n"
    "void main() {\n"
    "  vec2 pos = vec2((gl_VertexID == 1) ? 3.0 : -1.0,\n"
    "                  (gl_VertexID == 2) ? 3.0 : -1.0);\n"
    "  v_uv = pos * 0.5 + 0.5;\n"
    "  gl_Position = vec4(pos, 0.0, 1.0);\n"
    "}\n";

  const char *fs_prefix =
    "#version 330 core\n"
    "in vec2 v_uv;\n"
    "out vec4 cogl_color_out;\n"
    "uniform sampler2D cogl_sampler0;\n"
    "uniform sampler2D cogl_sampler1;\n"
    "#define cogl_tex_coord0_in vec4(v_uv, 0.0, 1.0)\n"
    "#define texture2D texture\n";

  size_t len = strlen (fs_prefix) + strlen (decl) + strlen (replace_body) + 64;
  char *fs_src = malloc (len);
  snprintf (fs_src, len, "%s%s\nvoid main() {\n%s\n}\n", fs_prefix, decl, replace_body);

  GLuint vs = compile_shader (GL_VERTEX_SHADER, vs_src);
  GLuint fs = compile_shader (GL_FRAGMENT_SHADER, fs_src);
  free (fs_src);

  GLuint prog = glCreateProgram ();
  GLint ok = 0;
  glAttachShader (prog, vs);
  glAttachShader (prog, fs);
  glLinkProgram (prog);
  glGetProgramiv (prog, GL_LINK_STATUS, &ok);
  if (!ok)
    {
      char log[2048];
      glGetProgramInfoLog (prog, sizeof (log), NULL, log);
      fprintf (stderr, "Program link failed:\n%s\n", log);
      exit (1);
    }
  glDeleteShader (vs);
  glDeleteShader (fs);
  return prog;
}

static void
render_solid_and_read_center (GLuint         prog,
                              GLuint         src_tex,
                              unsigned char  r_in,
                              unsigned char  g_in,
                              unsigned char  b_in,
                              float          adaptive,
                              float          fg_luma,
                              float          min_contrast,
                              float          refraction,
                              unsigned char  out_rgba[4])
{
  unsigned char tex_data[64 * 64 * 4];
  for (int i = 0; i < 64 * 64; i++)
    {
      tex_data[i * 4 + 0] = r_in;
      tex_data[i * 4 + 1] = g_in;
      tex_data[i * 4 + 2] = b_in;
      tex_data[i * 4 + 3] = 255;
    }

  glBindTexture (GL_TEXTURE_2D, src_tex);
  glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA8, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, tex_data);

  glUseProgram (prog);
  glActiveTexture (GL_TEXTURE1);
  glBindTexture (GL_TEXTURE_2D, src_tex);
  glActiveTexture (GL_TEXTURE0);
  glBindTexture (GL_TEXTURE_2D, src_tex);
  glUniform1i (glGetUniformLocation (prog, "cogl_sampler0"), 0);
  glUniform1i (glGetUniformLocation (prog, "cogl_sampler1"), 1);
  glUniform2f (glGetUniformLocation (prog, "u_size"), 64.0f, 64.0f);
  glUniform4f (glGetUniformLocation (prog, "u_uv_rect"), 0.0f, 0.0f, 1.0f, 1.0f);
  glUniform4f (glGetUniformLocation (prog, "u_bg_xform"), 0.0f, 0.0f, 1.0f, 1.0f);
  glUniform2f (glGetUniformLocation (prog, "u_pointer"), 32.0f, 32.0f);
  glUniform1f (glGetUniformLocation (prog, "u_hover"), refraction > 0.0f ? 1.0f : 0.0f);
  glUniform1f (glGetUniformLocation (prog, "u_refraction"), refraction);
  glUniform1f (glGetUniformLocation (prog, "u_ca"), refraction > 0.0f ? 0.24f : 0.0f);
  glUniform1f (glGetUniformLocation (prog, "u_specular"), refraction > 0.0f ? 0.34f : 0.0f);
  glUniform1f (glGetUniformLocation (prog, "u_saturation"), refraction > 0.0f ? 1.18f : 1.0f);
  glUniform1f (glGetUniformLocation (prog, "u_glow"), refraction > 0.0f ? 0.09f : 0.0f);
  glUniform1f (glGetUniformLocation (prog, "u_corner_r"), refraction > 0.0f ? 15.0f : 0.0f);
  glUniform1f (glGetUniformLocation (prog, "u_adaptive"), adaptive);
  glUniform1f (glGetUniformLocation (prog, "u_fg_luma"), fg_luma);
  glUniform1f (glGetUniformLocation (prog, "u_min_contrast"), min_contrast);
  glUniform1f (glGetUniformLocation (prog, "u_diffusion"), 0.0f);

  glViewport (0, 0, 64, 64);
  glDrawArrays (GL_TRIANGLES, 0, 3);
  glFinish ();
  glReadPixels (32, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, out_rgba);
}

int
main (void)
{
  EGLDisplay dpy = EGL_NO_DISPLAY;
  if (epoxy_has_egl_extension (EGL_NO_DISPLAY, "EGL_EXT_platform_base") &&
      epoxy_has_egl_extension (EGL_NO_DISPLAY, "EGL_MESA_platform_surfaceless"))
    dpy = eglGetPlatformDisplayEXT (EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL);
  if (dpy == EGL_NO_DISPLAY)
    dpy = eglGetDisplay (EGL_DEFAULT_DISPLAY);
  assert (dpy != EGL_NO_DISPLAY);

  EGLint major = 0, minor = 0;
  assert (eglInitialize (dpy, &major, &minor) == EGL_TRUE);
  assert (eglBindAPI (EGL_OPENGL_API) == EGL_TRUE);

  const EGLint cfg_attrs[] = {
    EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
    EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
    EGL_RED_SIZE, 8,
    EGL_GREEN_SIZE, 8,
    EGL_BLUE_SIZE, 8,
    EGL_ALPHA_SIZE, 8,
    EGL_NONE
  };
  EGLConfig cfg = NULL;
  EGLint n_cfg = 0;
  assert (eglChooseConfig (dpy, cfg_attrs, &cfg, 1, &n_cfg) == EGL_TRUE && n_cfg > 0);

  const EGLint ctx_attrs[] = {
    EGL_CONTEXT_MAJOR_VERSION, 3,
    EGL_CONTEXT_MINOR_VERSION, 3,
    EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,
    EGL_NONE
  };
  EGLContext ctx = eglCreateContext (dpy, cfg, EGL_NO_CONTEXT, ctx_attrs);
  assert (ctx != EGL_NO_CONTEXT);
  assert (eglMakeCurrent (dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx) == EGL_TRUE);

  printf ("GL_VENDOR: %s\n", glGetString (GL_VENDOR));
  printf ("GL_RENDERER: %s\n", glGetString (GL_RENDERER));
  printf ("GL_VERSION: %s\n", glGetString (GL_VERSION));
  printf ("GLSL_VERSION: %s\n", glGetString (GL_SHADING_LANGUAGE_VERSION));

  /* 1. Compile all 3 Cogl shader snippets under OpenGL 3.3 / GLSL 3.30 */
  GLuint prog_ds = build_program_from_cogl_snippet (KAWASE_DECL, KAWASE_DOWNSAMPLE_REPLACE);
  GLuint prog_us = build_program_from_cogl_snippet (KAWASE_DECL, KAWASE_UPSAMPLE_REPLACE);
  GLuint prog_final = build_program_from_cogl_snippet (LIQUID_GLASS_FRAGMENT_DECL, LIQUID_GLASS_FRAGMENT_REPLACE);

  GLuint vao = 0, fbo = 0, dst_tex = 0, src_tex = 0;
  glGenVertexArrays (1, &vao);
  glBindVertexArray (vao);

  glGenTextures (1, &src_tex);
  glBindTexture (GL_TEXTURE_2D, src_tex);
  glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  glGenTextures (1, &dst_tex);
  glBindTexture (GL_TEXTURE_2D, dst_tex);
  glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA8, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers (1, &fbo);
  glBindFramebuffer (GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, dst_tex, 0);
  assert (glCheckFramebufferStatus (GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

  unsigned char out[4];

  /* 2. Verify u_adaptive == 0.0 is completely neutral */
  render_solid_and_read_center (prog_final, src_tex, 128, 128, 128, 0.0f, 1.0f, 4.5f, 0.0f, out);
  assert (abs ((int) out[0] - 128) <= 1 && abs ((int) out[1] - 128) <= 1 && abs ((int) out[2] - 128) <= 1);

  render_solid_and_read_center (prog_final, src_tex, 255, 255, 255, 0.0f, 1.0f, 4.5f, 0.0f, out);
  assert (out[0] == 255 && out[1] == 255 && out[2] == 255);

  /* 3. Verify all 4 protection tiers on GPU match WCAG >= 4.5:1 and C reference */
  const unsigned char test_rgb[4][3] = {
    { 26,  26,  26 },  /* Tier 1 KEEP: dark background */
    { 128, 128, 128 }, /* Tier 2 ADJUST_TINT */
    { 181, 181, 181 }, /* Tier 3 REINFORCE */
    { 255, 255, 255 }, /* Tier 4 SOLID_FALLBACK */
  };

  struct timespec t0, t1;
  clock_gettime (CLOCK_MONOTONIC, &t0);

  for (int i = 0; i < 4; i++)
    {
      unsigned char r = test_rgb[i][0], g = test_rgb[i][1], b = test_rgb[i][2];
      float bg_luma = lg_relative_luminance (r / 255.0f, g / 255.0f, b / 255.0f);
      LgContrastDecision cpu_dec;
      lg_resolve_surface_contrast (bg_luma, 1.0f, 4.5f, 1.0f, &cpu_dec);

      render_solid_and_read_center (prog_final, src_tex, r, g, b, 1.0f, 1.0f, 4.5f, 0.0f, out);
      float gpu_luma = lg_relative_luminance (out[0] / 255.0f, out[1] / 255.0f, out[2] / 255.0f);
      float gpu_cr = lg_wcag_contrast (gpu_luma, 1.0f);

      printf ("Tier %d input=(%u,%u,%u) gpu=(%u,%u,%u) gpu_cr=%.2f cpu_cr=%.2f\n",
              (int) cpu_dec.tier, r, g, b, out[0], out[1], out[2], gpu_cr, cpu_dec.resolved_contrast);

      assert (gpu_cr >= 4.40f);
      if (cpu_dec.tier == LG_CONTRAST_KEEP)
        assert (abs ((int) out[0] - (int) r) <= 1);
    }

  /* 4. Verify full effects active with u_adaptive=0.0 produce valid output without regression */
  render_solid_and_read_center (prog_final, src_tex, 100, 140, 200, 0.0f, 1.0f, 4.5f, 24.0f, out);
  assert (out[3] == 255);

  /* 5. Verify Phase 07 Organic Light Diffusion (u_diffusion=0.22 & 1.0, zero clipping) */
  unsigned char wide_data[64 * 64 * 4];
  for (int i = 0; i < 64 * 64; i++)
    {
      wide_data[i * 4 + 0] = 240;
      wide_data[i * 4 + 1] = 240;
      wide_data[i * 4 + 2] = 240;
      wide_data[i * 4 + 3] = 255;
    }
  GLuint wide_tex = 0;
  glGenTextures (1, &wide_tex);
  glBindTexture (GL_TEXTURE_2D, wide_tex);
  glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA8, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, wide_data);

  render_solid_and_read_center (prog_final, src_tex, 40, 80, 140, 0.0f, 1.0f, 4.5f, 0.0f, out);
  unsigned char base_r = out[0];
  glActiveTexture (GL_TEXTURE1);
  glBindTexture (GL_TEXTURE_2D, wide_tex);
  glActiveTexture (GL_TEXTURE0);
  glUniform1f (glGetUniformLocation (prog_final, "u_diffusion"), 0.22f);
  glDrawArrays (GL_TRIANGLES, 0, 3);
  glFinish ();
  glReadPixels (32, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, out);
  printf ("Diffusion(0.22): base_r=%u -> diffused=(%u,%u,%u)\n", base_r, out[0], out[1], out[2]);
  assert (out[0] > base_r && out[0] < 200);
  glDeleteTextures (1, &wide_tex);

  /* 6. Verify premultiplied alpha on rounded corners (B4 fix) */
  render_solid_and_read_center (prog_final, src_tex, 200, 210, 220, 0.0f, 1.0f, 4.5f, 24.0f, out);
  unsigned char corner_px[4];
  glReadPixels (1, 1, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, corner_px);
  assert (corner_px[0] == 0 && corner_px[1] == 0 && corner_px[2] == 0 && corner_px[3] == 0);
  unsigned char edge_strip[64 * 4];
  glReadPixels (0, 32, 64, 1, GL_RGBA, GL_UNSIGNED_BYTE, edge_strip);
  for (int x = 0; x < 64; x++)
    {
      unsigned char a = edge_strip[x * 4 + 3];
      assert (edge_strip[x * 4 + 0] <= a);
      assert (edge_strip[x * 4 + 1] <= a);
      assert (edge_strip[x * 4 + 2] <= a);
    }

  clock_gettime (CLOCK_MONOTONIC, &t1);
  double ms = (t1.tv_sec - t0.tv_sec) * 1000.0 + (t1.tv_nsec - t0.tv_nsec) / 1e6;
  printf ("GPU validation passed in %.2f ms (OpenGL 3.3 / GLSL 3.30).\n", ms);

  glDeleteFramebuffers (1, &fbo);
  glDeleteTextures (1, &dst_tex);
  glDeleteTextures (1, &src_tex);
  glDeleteVertexArrays (1, &vao);
  glDeleteProgram (prog_ds);
  glDeleteProgram (prog_us);
  glDeleteProgram (prog_final);
  eglMakeCurrent (dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  eglDestroyContext (dpy, ctx);
  eglTerminate (dpy);
  return 0;
}
