project('simplejuno', 'c',
  version: '0.1.0',
  license: 'GPL-3.0-or-later',
  meson_version: '>= 0.60.0',
  default_options: [
    'warning_level=2',
    'c_std=gnu11',
  ],
)

# Project information
project_name = 'simplejuno'
project_version = meson.project_version()

# Compiler
cc = meson.get_compiler('c')

# Dependencies
glib_dep = dependency('glib-2.0', version: '>= 2.74')
gobject_dep = dependency('gobject-2.0', version: '>= 2.74')
math_dep = cc.find_library('m', required: true)
pipewire_dep = dependency('libpipewire-0.3', version: '>= 0.3.50', required: false)

# Optional dependencies
gtk4_dep = dependency('gtk4', version: '>= 4.10', required: get_option('build_ui'))
adw_dep = dependency('libadwaita-1', version: '>= 1.3', required: get_option('build_ui'))

# Build options
build_plugins = get_option('build_plugins')
build_ui = get_option('build_ui')

# Configuration
conf = configuration_data()
conf.set_quoted('PROJECT_NAME', project_name)
conf.set_quoted('PROJECT_VERSION', project_version)
conf.set('HAVE_PIPEWIRE', pipewire_dep.found())

configure_file(
  output: 'config.h',
  configuration: conf
)

# Include directories
inc_dirs = include_directories('include')

# Subdirectories
subdir('include')
subdir('src')

if get_option('build_tests')
  subdir('tests')
endif

# Summary
summary({
    'prefix': get_option('prefix'),
    'bindir': get_option('bindir'),
    'libdir': get_option('libdir'),
  },
  section: 'Directories',
)

summary({
    'PipeWire support': pipewire_dep.found(),
    'GTK4 UI': build_ui,
    'Plugins (LV2/VST3)': build_plugins,
    'Tests': get_option('build_tests'),
  },
  section: 'Build options',
)
