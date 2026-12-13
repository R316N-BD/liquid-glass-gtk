#include "lg-gpu.h"

#include <stdlib.h>
#include <string.h>

static CoglContext *s_cached_ctx = NULL;
static LgGpuCaps s_cached_caps = { 0 };

LgGpuTier
lg_gpu_classify_drm_device (const char   *driver_name,
                            unsigned int  vendor_id G_GNUC_UNUSED,
                            unsigned int  device_id)
{
  if (!driver_name || !*driver_name)
    return LG_GPU_TIER_LOW;

  if (g_strcmp0 (driver_name, "amdgpu") == 0 ||
      g_strcmp0 (driver_name, "nvidia") == 0 ||
      g_strcmp0 (driver_name, "xe") == 0 ||
      g_strcmp0 (driver_name, "asahi") == 0 ||
      g_strcmp0 (driver_name, "panthor") == 0 ||
      g_strcmp0 (driver_name, "msm") == 0)
    return LG_GPU_TIER_HIGH;

  if (g_strcmp0 (driver_name, "i915") == 0)
    {
      /* Sandy Bridge (Gen6), Ivy Bridge (Gen7), Bay Trail / Cherryview */
      if ((device_id >= 0x0100 && device_id <= 0x012f) ||
          (device_id >= 0x0150 && device_id <= 0x016f) ||
          (device_id >= 0x0f30 && device_id <= 0x0f33) ||
          (device_id >= 0x22b0 && device_id <= 0x22b3))
        return LG_GPU_TIER_LOW;

      /* Unknown device_id defaults conservatively to LOW */
      if (device_id == 0)
        return LG_GPU_TIER_LOW;

      return LG_GPU_TIER_HIGH;
    }

  return LG_GPU_TIER_LOW;
}

static unsigned int
read_sysfs_hex (const char *path)
{
  g_autofree char *contents = NULL;

  if (!g_file_get_contents (path, &contents, NULL, NULL) || !contents)
    return 0;

  return (unsigned int) strtoul (contents, NULL, 16);
}

static LgGpuTier
detect_drm_gpu_tier (void)
{
  const char *override_env = g_getenv ("LIQUID_GLASS_GPU_TIER");

  if (override_env)
    {
      if (g_ascii_strcasecmp (override_env, "high") == 0)
        return LG_GPU_TIER_HIGH;
      if (g_ascii_strcasecmp (override_env, "low") == 0)
        return LG_GPU_TIER_LOW;
    }

  GDir *dir = g_dir_open ("/sys/class/drm", 0, NULL);
  if (!dir)
    return LG_GPU_TIER_LOW;

  LgGpuTier best_tier = LG_GPU_TIER_LOW;
  const char *name;

  while ((name = g_dir_read_name (dir)) != NULL)
    {
      /* Only GPU nodes (e.g. card0, card1), skip connectors (card1-DP-1) */
      if (!g_str_has_prefix (name, "card") || strchr (name, '-') != NULL)
        continue;

      g_autofree char *driver_link =
        g_strdup_printf ("/sys/class/drm/%s/device/driver", name);
      g_autofree char *driver_target = g_file_read_link (driver_link, NULL);
      if (!driver_target)
        continue;

      g_autofree char *driver_name = g_path_get_basename (driver_target);
      g_autofree char *vendor_path =
        g_strdup_printf ("/sys/class/drm/%s/device/vendor", name);
      g_autofree char *device_path =
        g_strdup_printf ("/sys/class/drm/%s/device/device", name);

      unsigned int vendor_id = read_sysfs_hex (vendor_path);
      unsigned int device_id = read_sysfs_hex (device_path);

      if (lg_gpu_classify_drm_device (driver_name, vendor_id, device_id) == LG_GPU_TIER_HIGH)
        {
          best_tier = LG_GPU_TIER_HIGH;
          break;
        }
    }

  g_dir_close (dir);
  return best_tier;
}

static void
populate_caps_for_context (LgGpuCaps   *caps,
                           CoglContext *ctx)
{
  LgGpuTier tier = detect_drm_gpu_tier ();
  CoglDriver *driver = ctx ? cogl_context_get_driver (ctx) : NULL;

  gboolean has_fp16 = driver ? cogl_driver_has_feature (driver, COGL_FEATURE_ID_TEXTURE_HALF_FLOAT) : FALSE;
  gboolean has_10bit = driver ? cogl_driver_has_feature (driver, COGL_FEATURE_ID_TEXTURE_RGBA1010102) : FALSE;

  caps->tier = tier;
  caps->supports_fp16 = has_fp16;
  caps->supports_10bit = has_10bit;

  if (tier == LG_GPU_TIER_HIGH)
    {
      caps->focused_throttle_us = 0;
      caps->unfocused_throttle_us = 16000;
      caps->allow_level4_blur = TRUE;
      caps->prefer_fp16_blur = has_fp16;
    }
  else
    {
      caps->focused_throttle_us = 33000;
      caps->unfocused_throttle_us = 66000;
      caps->allow_level4_blur = FALSE;
      caps->prefer_fp16_blur = FALSE;
    }
}

const LgGpuCaps *
lg_gpu_caps_get (CoglContext *ctx)
{
  if (G_UNLIKELY (s_cached_ctx != ctx || s_cached_ctx == NULL))
    {
      populate_caps_for_context (&s_cached_caps, ctx);
      s_cached_ctx = ctx;
    }

  return &s_cached_caps;
}

void
lg_gpu_caps_disable_fp16 (CoglContext *ctx)
{
  if (s_cached_ctx == ctx)
    s_cached_caps.prefer_fp16_blur = FALSE;
}
