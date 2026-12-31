project(
    'cz-settings',
    'c', 'cpp',
    version : '0.1.0',
    meson_version: '>= 0.60.0',
    default_options: [
        'warning_level=2',
        'cpp_std=c++20',
    ]
)

cz_core_dep         = dependency('cz-core', fallback:['cz-core', 'cz_core_dep'])

# -------------- LIBRARY --------------

# The files the app writes, also for those that read them (Crystals, cz-text-input...). In a folder of
# its own, so they don't see the app's headers
VERSION_MAJOR = meson.project_version().split('.')[0]
HEADERS_INSTALL_DIR = get_option('prefix') / get_option('includedir') / 'CZ/Settings'

conf = configuration_data()
conf.set('VERSION_MAJOR', VERSION_MAJOR)
conf.set('VERSION_MINOR', meson.project_version().split('.')[1])
conf.set('VERSION_PATCH', meson.project_version().split('.')[2])
conf_file = configure_file(
    input : 'lib/CZ/Settings/CZSettingsVersion.h.in',
    output : 'CZSettingsVersion.h',
    configuration : conf)

install_data(conf_file, install_dir : HEADERS_INSTALL_DIR)
install_headers(run_command('find', './lib', '-type', 'f', '-name', '*.h', check : false).stdout().strip().split('\n'), install_dir : HEADERS_INSTALL_DIR)

cz_settings = library(
    'cz-settings',
    sources : run_command('find', './lib', '-type', 'f', '-name', '*.cpp', check : false).stdout().strip().split('\n'),
    include_directories : ['./lib'],
    dependencies : [cz_core_dep],
    soversion : VERSION_MAJOR,
    install : true)

cz_settings_dep = declare_dependency(
    include_directories : ['./lib'],
    dependencies : [cz_core_dep],
    link_with : cz_settings)

import('pkgconfig').generate(
    cz_settings,
    name : 'Settings',
    description : 'The settings files of the Cuarzo desktop, written by System Settings.',
    version : meson.project_version(),
    subdirs : ['CZ/Settings'],
    filebase : 'cz-settings')

# meson setup <builddir> -Dtests=enabled && meson test -C <builddir> --suite cz-settings
gtest_dep = dependency('gtest', required : get_option('tests'))

if gtest_dep.found()
    test('config', executable('cz-settings-config-tests', 'tests/config-tests.cpp', dependencies : [cz_settings_dep, gtest_dep], install : false),
        protocol : 'gtest')
endif

if not get_option('with_settings')
    subdir_done()
endif

# -------------- APP DEPENDENCIES --------------

cz_skia_dep         = dependency('cz-skia', fallback:['cz-skia', 'cz_skia_dep'], include_type: 'system')
cz_ream_dep         = dependency('cz-ream', fallback:['cz-ream', 'cz_ream_dep'])
cz_kay_dep          = dependency('cz-kay', fallback:['cz-kay', 'cz_kay_dep'])
cz_marco_dep        = dependency('cz-marco', fallback:['cz-marco', 'cz_marco_dep'])
cz_heaven_client_dep = dependency('cz-heaven-client', fallback:['cz-heaven', 'cz_heaven_client_dep']) # The menu bar
cz_services_dep     = dependency('cz-services', fallback:['cz-services', 'cz_services_dep'])
cz_xdgkit_dep       = dependency('cz-xdgkit', fallback:['cz-xdgkit', 'cz_xdgkit_dep']) # The GPUs (Displays > Graphics)
cz_asset_broker_dep = dependency('cz-asset-broker', fallback:['cz-asset-broker', 'cz_asset_broker_dep']) # Shared assets (Displays > Graphics)
systemd_dep         = dependency(['libsystemd', 'libelogind', 'basu'])
cz_taskd_dep        = dependency('cz-taskd', fallback:['cz-taskd', 'cz_taskd_dep'])

# -------------- SHARED --------------

# The schedule and the wallpaper folders: shared by the app and its task (so built position independent)
shared = static_library(
    'cz-settings-shared',
    sources : run_command('find', './src/Shared', '-type', 'f', '-name', '*.cpp', check : false).stdout().strip().split('\n'),
    include_directories : ['./src'],
    dependencies : [cz_core_dep, cz_xdgkit_dep],
    pic : true,
    install : false)

shared_dep = declare_dependency(
    include_directories : ['./src'],
    dependencies : [cz_core_dep, cz_xdgkit_dep],
    link_with : shared)

# -------------- TASK --------------

# Dark mode, Night Shift and the wallpaper at their times, even while the app isn't running: loaded by cz-taskd
tasks_dir = cz_taskd_dep.get_variable(pkgconfig : 'tasksdir', internal : 'tasksdir')
cpp = meson.get_compiler('cpp')

shared_module(
    'cz-settings-schedule',
    sources : ['src/Task/ScheduleTask.cpp'],
    include_directories : ['./src'],
    cpp_args : cpp.get_supported_arguments('-fno-gnu-unique'), # So cz-taskd can unload it (and load it again updated)
    dependencies : [shared_dep, cz_core_dep, cz_taskd_dep],
    name_prefix : '',
    install : true,
    install_dir : tasks_dir)

# -------------- APP --------------

executable(
    'cz-settings',
    sources : run_command('find', './src', '-type', 'f', '-name', '*.cpp', '-not', '-path', './src/Shared/*', '-not', '-path', './src/Task/*', check : false).stdout().strip().split('\n'),
    include_directories: ['./src'],
    cpp_args : ['-DAPP_VERSION="' + meson.project_version() + '"'],
    dependencies : [
        shared_dep,
        cz_settings_dep,
        cz_core_dep,
        cz_skia_dep,
        cz_ream_dep,
        cz_kay_dep,
        cz_marco_dep,
        cz_heaven_client_dep,
        cz_services_dep,
        cz_xdgkit_dep,
        cz_asset_broker_dep,
        systemd_dep
    ],
    install : true)

install_data('data/org.cuarzo.Settings.desktop', install_dir : get_option('datadir') / 'applications')
