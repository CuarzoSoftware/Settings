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
cz_skia_dep         = dependency('cz-skia', fallback:['cz-skia', 'cz_skia_dep'], include_type: 'system')
cz_ream_dep         = dependency('cz-ream', fallback:['cz-ream', 'cz_ream_dep'])
cz_kay_dep          = dependency('cz-kay', fallback:['cz-kay', 'cz_kay_dep'])
cz_marco_dep        = dependency('cz-marco', fallback:['cz-marco', 'cz_marco_dep'])
cz_heaven_client_dep = dependency('cz-heaven-client', fallback:['cz-heaven', 'cz_heaven_client_dep']) # The menu bar
cz_services_dep     = dependency('cz-services', fallback:['cz-services', 'cz_services_dep'])
cz_xdgkit_dep       = dependency('cz-xdgkit', fallback:['cz-xdgkit', 'cz_xdgkit_dep']) # The GPUs (Displays > Graphics)
cz_asset_broker_dep = dependency('cz-asset-broker', fallback:['cz-asset-broker', 'cz_asset_broker_dep']) # Shared assets (Displays > Graphics)
systemd_dep         = dependency(['libsystemd', 'libelogind', 'basu'])

executable(
    'cz-settings',
    sources : run_command('find', './src', '-type', 'f', '-name', '*.cpp', check : false).stdout().strip().split('\n'),
    include_directories: ['./src'],
    cpp_args : ['-DAPP_VERSION="' + meson.project_version() + '"'],
    dependencies : [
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
