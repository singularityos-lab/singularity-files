project('singularity-files', 'c',
  version: '0.1.0',
  meson_version: '>= 0.59.0',
)

i18n = import('i18n')
add_project_arguments('-DGETTEXT_PACKAGE="singularity-files"', language: 'c')
subdir('po')

foundation_binary = get_option('foundation_binary')

if get_option('legacy_vala')
  add_languages('vala', native: false)

  gnome = import('gnome')

  # Dependencies
  gtk_dep = dependency('sit-1')
  gee_dep = dependency('gee-0.8')
  libarchive_dep = dependency('libarchive', version: '>= 3.4')
  posix_dep = meson.get_compiler('vala').find_library('posix')
  archive_sources = files(
    'legacy/src/archive/libarchive-lowlevel.vapi',
    'legacy/src/archive/archive_format.vala',
    'legacy/src/archive/archive_paths.vala',
    'legacy/src/archive/archive_ops.vala',
  )

  # libsingularity dependency
  if meson.is_subproject()
    libsingularity_subproj = subproject('libsingularity')
    libsingularity_dep = libsingularity_subproj.get_variable('libsingularity_dep')
  else
    libsingularity_dep = dependency('singularity-1.0')
  endif

  # Compile .vetro to .ui in the ui/ subdirectory
  subdir('legacy/ui')

  # Resources
  resources = gnome.compile_resources(
    'singularity-files-resources',
    'legacy/resources/dev.sinty.files.gresource.xml',
    source_dir: [meson.current_source_dir() / 'legacy', meson.current_build_dir() / 'legacy'],
    dependencies: [main_ui, picker_ui]
  )

  sources = files(
    'legacy/src/main.vala',
    'legacy/src/window.vala',
    'legacy/src/app.vala',
    'legacy/src/agent_intents.vala',
    'legacy/src/connect_server_dialog.vala',
    'legacy/src/portal_service.vala',
    'legacy/src/file_ops_manager.vala',
    'legacy/src/conflict_dialog.vala',
    'legacy/src/files_plugin_manager.vala',
    'legacy/src/thumbnail_frame.vala',
    'legacy/src/cloud_locations.vala',
    'legacy/src/cloud_view.vala',
    'legacy/src/cloud_mount_actions.vala',
    'legacy/src/folder_templates.vala',
    'legacy/src/system_folders.vala',
    'legacy/src/new_folder_dialog.vala',
    'legacy/src/archive/archive_dialogs.vala',
    'legacy/src/collab.vala',
  ) + archive_sources

  executable('singularity-files',
    sources: sources + [resources],
    dependencies: [
      gtk_dep, 
      gee_dep, 
      libsingularity_dep,
      dependency('libpeas-2'),
      dependency('json-glib-1.0'),
      libarchive_dep,
      posix_dep,
      dependency('sit-1-wayland'),
    ],
    install: true
  )

  shared_module('singularity-files-card',
    files('legacy/agent_card.vala'),
    dependencies: [gtk_dep, gee_dep, dependency('json-glib-1.0'), libsingularity_dep],
    install: true,
    install_dir: get_option('libdir') / 'singularity' / 'cards'
  )

  archive_test = executable('archive-test',
    archive_sources + files('legacy/tests/archive_test.vala'),
    dependencies: [dependency('glib-2.0'), dependency('gobject-2.0'), dependency('gio-2.0'), libarchive_dep, posix_dep],
    c_args: ['-DGETTEXT_PACKAGE="singularity-files"'],
  )
  test('archive', archive_test, timeout: 120)

  folder_templates_test = executable('folder-templates-test',
    files('legacy/src/folder_templates.vala', 'legacy/tests/folder_templates_test.vala'),
    dependencies: [dependency('glib-2.0'), dependency('gio-2.0'), dependency('json-glib-1.0')],
  )
  system_folders_test = executable('system-folders-test',
    files('legacy/src/system_folders.vala', 'legacy/tests/system_folders_test.vala'),
    dependencies: [dependency('glib-2.0')],
  )
  test('system-folders', system_folders_test)

  test('folder-templates', folder_templates_test,
    env: ['FOLDER_TEMPLATES_JSON=' + meson.current_source_dir() / 'data' / 'folder-templates.json'],
  )
  shared_module('video-thumbnails',
    'legacy/video_thumbnails.vala',
    dependencies: [gtk_dep, libsingularity_dep, dependency('libpeas-2'), dependency('gio-unix-2.0')],
    install: true,
    install_dir: get_option('libdir') / 'singularity' / 'plugins' / 'video-thumbnails'
  )
elif foundation_binary == ''
  foundationc = find_program('foundationc')
  run_command('foundation', 'package', 'prepare', meson.current_source_dir() / 'singularity-files', check: true)
  custom_target('singularity-files',
    output: 'singularity-files',
    command: [foundationc, 'build', meson.current_source_dir() / 'singularity-files',
              '--backend', 'llvm', '-o', '@OUTPUT@'],
    build_always_stale: true,
    build_by_default: true,
    install: true,
    install_dir: get_option('bindir')
  )
else
  install_data(foundation_binary,
    rename: 'singularity-files',
    install_mode: 'rwxr-xr-x',
    install_dir: get_option('bindir')
  )
endif

foundation_card = get_option('foundation_card')

if not get_option('legacy_vala') and foundation_card == ''
  run_command('foundation', 'package', 'prepare', meson.current_source_dir() / 'card', check: true)
  card_bundle = custom_target('card-bundle',
    output: 'card-bundle',
    command: [find_program('foundationc'), 'build-library', meson.current_source_dir() / 'card',
              '--backend', 'llvm', '--kind', 'shared', '--abi', 'fn', '-o', '@OUTPUT@'],
    build_always_stale: true
  )
  custom_target('card-module',
    input: card_bundle,
    output: 'libsingularity-files-card.so',
    command: ['cp', '@INPUT@' / 'lib' / 'libfilescard.so', '@OUTPUT@'],
    build_by_default: true,
    install: true,
    install_dir: get_option('libdir') / 'singularity' / 'cards'
  )
elif not get_option('legacy_vala')
  install_data(foundation_card,
    rename: 'libsingularity-files-card.so',
    install_mode: 'rwxr-xr-x',
    install_dir: get_option('libdir') / 'singularity' / 'cards'
  )
endif

foundation_video_thumbnails = get_option('foundation_video_thumbnails')

if not get_option('legacy_vala') and foundation_video_thumbnails == ''
  run_command('foundation', 'package', 'prepare', meson.current_source_dir() / 'plugins' / 'video-thumbnails', check: true)
  video_thumbnails_bundle = custom_target('video_thumbnails-bundle',
    output: 'video_thumbnails-bundle',
    command: [find_program('foundationc'), 'build-library', meson.current_source_dir() / 'plugins' / 'video-thumbnails',
              '--backend', 'llvm', '--kind', 'shared', '--abi', 'fn', '-o', '@OUTPUT@'],
    build_always_stale: true
  )
  custom_target('video_thumbnails-module',
    input: video_thumbnails_bundle,
    output: 'libvideo-thumbnails.so',
    command: ['cp', '@INPUT@' / 'lib' / 'libvideothumbnails.so', '@OUTPUT@'],
    build_by_default: true,
    install: true,
    install_dir: get_option('libdir') / 'singularity' / 'plugins' / 'video-thumbnails'
  )
elif not get_option('legacy_vala')
  install_data(foundation_video_thumbnails,
    rename: 'libvideo-thumbnails.so',
    install_mode: 'rwxr-xr-x',
    install_dir: get_option('libdir') / 'singularity' / 'plugins' / 'video-thumbnails'
  )
endif

install_data('card/dev.sinty.files.card',
  install_dir: get_option('datadir') / 'singularity' / 'cards'
)
install_data('plugins/video-thumbnails/video-thumbnails.plugin',
  install_dir: get_option('libdir') / 'singularity' / 'plugins' / 'video-thumbnails'
)
test('folder-templates-strings', find_program('python3'),
  args: [
    files('data/folder-templates-strings.py'),
    '--check',
    meson.current_source_dir() / 'data' / 'folder-templates.json',
    meson.current_source_dir() / 'data' / 'folder-templates.json.h',
  ],
)

# Data files
service_conf = configuration_data()
service_conf.set('bindir', get_option('prefix') / get_option('bindir'))
configure_file(
  input: 'data/dev.sinty.files.Collab.service.in',
  output: 'dev.sinty.files.Collab.service',
  configuration: service_conf,
  install: true,
  install_dir: get_option('datadir') / 'dbus-1' / 'services'
)

install_data('data/capabilities/dev.sinty.Collab.Folder1.ini',
  install_dir: get_option('datadir') / 'singularity' / 'capabilities'
)

install_data('data/dev.sinty.files.desktop',
  install_dir: get_option('datadir') / 'applications'
)

install_data('data/dev.sinty.files.gschema.xml',
  install_dir: get_option('datadir') / 'glib-2.0' / 'schemas'
)

install_data('data/folder-templates.json',
  install_dir: get_option('datadir') / 'singularity-files'
)

install_data('data/dev.sinty.files.json',
  install_dir: get_option('datadir') / 'singularity' / 'app-settings'
)

install_data('data/icons/dev.sinty.files.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
)

iride = find_program('iride', required: get_option('iride'))
if iride.found()
  custom_target('iride-icon',
    input: 'data/icons/iride/iride.json',
    output: 'dev.sinty.files.iride',
    depend_files: files(
      'data/icons/iride/layers/dorso.svg',
      'data/icons/iride/layers/fronte.svg',
      'data/icons/iride/layers/luce-interna.svg',
      'data/icons/iride/layers/riflesso.svg',
    ),
    command: [iride, 'build', meson.current_source_dir() / 'data' / 'icons' / 'iride', '@OUTPUT@'],
    install: true,
    install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
  )
endif

install_data('data/icons/ush-penguin.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
)

if iride.found()
  custom_target('iride-icon-ush-penguin',
    input: 'data/icons/iride/ush-penguin/iride.json',
    output: 'ush-penguin.iride',
    depend_files: files(
      'data/icons/iride/ush-penguin/layers/000.svg',
      'data/icons/iride/ush-penguin/layers/001.svg',
      'data/icons/iride/ush-penguin/layers/002.svg',
      'data/icons/iride/ush-penguin/layers/003.svg',
      'data/icons/iride/ush-penguin/layers/004.svg',
      'data/icons/iride/ush-penguin/layers/005.svg',
      'data/icons/iride/ush-penguin/layers/006.svg',
      'data/icons/iride/ush-penguin/layers/007.svg',
      'data/icons/iride/ush-penguin/layers/008.svg',
      'data/icons/iride/ush-penguin/layers/009.svg',
      'data/icons/iride/ush-penguin/layers/010.svg',
      'data/icons/iride/ush-penguin/layers/011.svg',
    ),
    command: [iride, 'build', meson.current_source_dir() / 'data' / 'icons' / 'iride' / 'ush-penguin', '@OUTPUT@'],
    install: true,
    install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
  )
endif

install_data('data/icons/ush-penguin-symbolic.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
)

install_subdir('guide/C',
  install_dir: get_option('datadir') / 'singularity' / 'help'
)
