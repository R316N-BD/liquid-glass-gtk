project('liquid-glass-effect', 'c',
  version: '1.0',
  default_options: ['warning_level=2', 'c_std=gnu11', 'buildtype=release', 'b_lto=true']
)

gnome = import('gnome')

clutter_dep = dependency('mutter-clutter-51')
cogl_dep = dependency('mutter-cogl-51')
mutter_dep = dependency('libmutter-51')
m_dep = meson.get_compiler('c').find_library('m', required: false)

lib = shared_library('liquidglass',
  [
    'lg-target.c',
    'lg-gpu.c',
    'lg-blur.c',
    'lg-capture.c',
    'lg-profiler.c',
    'liquid-glass-effect.c',
  ],
  dependencies: [clutter_dep, cogl_dep, mutter_dep, m_dep],
  install: true,
  install_dir: get_option('libdir')
)

epoxy_dep = dependency('epoxy')

test_contrast = executable('test-contrast',
  ['test-contrast.c', 'lg-contrast.c'],
  dependencies: [m_dep],
  install: false
)
test('contrast-math', test_contrast)

test_gpu_shader = executable('test-gpu-shader',
  ['test-gpu-shader.c', 'lg-contrast.c'],
  dependencies: [epoxy_dep, m_dep],
  install: false
)
test('gpu-shader', test_gpu_shader)

test_gpu_caps = executable('test-gpu-caps',
  ['test-gpu-caps.c', 'lg-gpu.c'],
  dependencies: [cogl_dep],
  install: false
)
test('gpu-caps', test_gpu_caps)

gnome.generate_gir(lib,
  sources: ['liquid-glass-effect.c', 'liquid-glass-effect.h'],
  namespace: 'LiquidGlass',
  nsversion: '1.0',
  identifier_prefix: 'LiquidGlass',
  symbol_prefix: 'liquid_glass',
  includes: ['Clutter-51', 'Cogl-51'],
  extra_args: [
    '--add-include-path=/usr/lib/mutter-51',
  ],
  install: true,
  install_gir: false,
  install_typelib: true,
  install_dir_typelib: get_option('libdir')
)
