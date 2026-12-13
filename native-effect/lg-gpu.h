#pragma once

#include <cogl/cogl.h>

typedef enum
{
  LG_GPU_TIER_LOW = 0,
  LG_GPU_TIER_HIGH = 1
} LgGpuTier;

typedef struct
{
  LgGpuTier tier;
  gboolean supports_fp16;
  gboolean supports_10bit;
  gint64 focused_throttle_us;
  gint64 unfocused_throttle_us;
  gboolean allow_level4_blur;
  gboolean prefer_fp16_blur;
} LgGpuCaps;

LgGpuTier         lg_gpu_classify_drm_device (const char   *driver_name,
                                              unsigned int  vendor_id,
                                              unsigned int  device_id);

const LgGpuCaps  *lg_gpu_caps_get            (CoglContext  *ctx);

void              lg_gpu_caps_disable_fp16   (CoglContext  *ctx);
