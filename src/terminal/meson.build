# Stillo Terminal ships as its own package (stillo-terminal); see packaging/arch/PKGBUILD.
terminal_icons = get_option('datadir') / 'stillo-terminal' / 'icons'
schema = custom_target('terminal-schema', input: 'org.stillo.terminal.gschema.xml', output: 'gschemas.compiled',
  command: [find_program('glib-compile-schemas'), '--strict', '--targetdir', '@OUTDIR@', meson.current_source_dir()])
resources = import('gnome').compile_resources('terminal-assets', 'terminal.gresource.xml',
  source_dir: [meson.current_build_dir(), meson.current_source_dir()], dependencies: schema)
executable('stillo-terminal', resources, '../settings/app-preferences.c', '../settings/rows.c', '../settings/terminal.c',
  ['terminal.c', 'window.c', 'pane.c', 'layout.c', 'overlays.c', 'actions.c', 'themes.c', 'style.c',
   'clipboard-provider.c', '../settings/clipboard.c'],
  dependencies: [dependency('gtk+-3.0'), dependency('vte-2.91', version: '>=0.76'), dependency('gio-unix-2.0'),
                 dependency('wayland-client'), dependency('fontconfig')],
  c_args: ['-DSTILLO_APP_PREFERENCES', '-DSTILLO_TERMINAL_ICONS="' + (get_option('prefix') / terminal_icons) + '"'],
  install: true)
install_data('org.stillo.Terminal.desktop', install_dir: get_option('datadir') / 'applications')
install_data('org.stillo.Terminal.svg', install_dir: get_option('datadir') / 'icons/hicolor/scalable/apps')
install_data('org.stillo.terminal.gschema.xml', install_dir: get_option('datadir') / 'glib-2.0' / 'schemas')
install_data('stillo-terminal-branch-symbolic.svg',
             install_dir: terminal_icons / 'hicolor' / 'scalable' / 'actions')
provider_test = executable('test-clipboard-provider', ['provider-test.c', 'clipboard-provider.c'],
  dependencies: [dependency('gtk+-3.0'), dependency('gio-unix-2.0')], build_by_default: false)
test('clipboard provider selection and argv', provider_test)
prefs_test = executable('test-terminal-preferences', resources, '../settings/preferences-test.c',
  '../settings/app-preferences.c', '../settings/rows.c',
  dependencies: [dependency('gtk+-3.0')], build_by_default: false)
test('terminal: standalone and Stillo settings stay separate', prefs_test,
     args: ['org.stillo.terminal', 'font', 'terminal'])
