# DSP sources
dsp_sources = files(
  'dsp/oscillator.c',
  'dsp/filter.c',
  'dsp/envelope.c',
  'dsp/lfo.c',
  'dsp/vca.c',
  'dsp/chorus.c',
)

# Engine sources
engine_sources = files(
  'engine/engine.c',
  'engine/voice.c',
  'engine/midi.c',
  'engine/params.c',
)

# Audio backend sources
audio_sources = files(
  'audio/audio_thread.c',
)

# Add PipeWire backend if available
if pipewire_dep.found()
  audio_sources += files('audio/pipewire.c', 'audio/pipewire_midi.c')
endif

# All library sources
lib_sources = dsp_sources + engine_sources + audio_sources

# Build shared library
libsimplejuno = shared_library('simplejuno',
  lib_sources,
  include_directories: inc_dirs,
  dependencies: [glib_dep, gobject_dep, math_dep, pipewire_dep],
  install: true,
  version: meson.project_version(),
  soversion: '0',
)

# Dependency object for internal use
libsimplejuno_dep = declare_dependency(
  link_with: libsimplejuno,
  include_directories: inc_dirs,
  dependencies: [glib_dep, gobject_dep],
)

# Build C UI if requested
if build_ui
  subdir('ui')
endif

# Build plugins if requested
if build_plugins
  subdir('plugins')
endif

# Build test programs if PipeWire is available
if pipewire_dep.found()
  test_synth = executable('test_synth',
    'test_synth.c',
    dependencies: [libsimplejuno_dep, pipewire_dep],
    install: false,
  )

  test_sine = executable('test_sine',
    'test_sine.c',
    dependencies: [pipewire_dep, math_dep],
    install: false,
  )

  test_phase2 = executable('test_phase2',
    'test_phase2.c',
    dependencies: [libsimplejuno_dep, pipewire_dep],
    install: false,
  )

  test_simple = executable('test_simple',
    'test_simple.c',
    dependencies: [libsimplejuno_dep, pipewire_dep],
    install: false,
  )

  test_midi = executable('test_midi',
    'test_midi.c',
    dependencies: [libsimplejuno_dep, pipewire_dep],
    install: false,
  )
endif
