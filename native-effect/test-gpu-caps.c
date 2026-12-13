#include "lg-gpu.h"
#include <assert.h>

int
main (void)
{
  /* Legacy Intel HD 3000 / Ivy Bridge / Bay Trail -> LOW */
  assert (lg_gpu_classify_drm_device ("i915", 0x8086, 0x0112) == LG_GPU_TIER_LOW);
  assert (lg_gpu_classify_drm_device ("i915", 0x8086, 0x0166) == LG_GPU_TIER_LOW);
  assert (lg_gpu_classify_drm_device ("i915", 0x8086, 0x0f31) == LG_GPU_TIER_LOW);
  assert (lg_gpu_classify_drm_device ("i915", 0x8086, 0x0000) == LG_GPU_TIER_LOW);

  /* Modern Intel Iris Xe / Arc (i915 & xe) -> HIGH */
  assert (lg_gpu_classify_drm_device ("i915", 0x8086, 0x9a49) == LG_GPU_TIER_HIGH);
  assert (lg_gpu_classify_drm_device ("xe",   0x8086, 0x56a0) == LG_GPU_TIER_HIGH);

  /* AMD, NVIDIA, Apple Silicon, Adreno -> HIGH */
  assert (lg_gpu_classify_drm_device ("amdgpu", 0x1002, 0x744c) == LG_GPU_TIER_HIGH);
  assert (lg_gpu_classify_drm_device ("nvidia", 0x10de, 0x2684) == LG_GPU_TIER_HIGH);
  assert (lg_gpu_classify_drm_device ("asahi",  0x0000, 0x0000) == LG_GPU_TIER_HIGH);

  /* Legacy / VM / Unknown -> LOW */
  assert (lg_gpu_classify_drm_device ("vmwgfx", 0x15ad, 0x0405) == LG_GPU_TIER_LOW);
  assert (lg_gpu_classify_drm_device ("radeon", 0x1002, 0x6779) == LG_GPU_TIER_LOW);
  assert (lg_gpu_classify_drm_device (NULL,     0x0000, 0x0000) == LG_GPU_TIER_LOW);

  return 0;
}
