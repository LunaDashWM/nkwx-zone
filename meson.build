project(
    'nkwx-zone',
    'c',
    'cpp',
    version: '0.1.0',
    license: 'GPL-3.0-only',
    meson_version: '>=1.1.0',
    default_options: [
        'c_std=c11',
        'cpp_std=c++20',
        'warning_level=3',
        'default_library=static',
        'b_staticpic=true',
    ],
)

# Built into a compositor as a subproject, it installs nothing.
standalone = not meson.is_subproject()
include = include_directories('include')
nkwx_zone_lib = library(
    'nkwx-zone',
    'src/zone.c',
    include_directories: include,
    install: standalone,
)
nkwx_zone_dep = declare_dependency(link_with: nkwx_zone_lib, include_directories: include)
meson.override_dependency('nkwx-zone', nkwx_zone_dep)

if standalone
    install_headers('include/nkwx/zone.h', 'include/nkwx/zone.hpp', subdir: 'nkwx')
    import('pkgconfig').generate(
        nkwx_zone_lib,
        name: 'nkwx-zone',
        description: 'Placement of the windows that belong to other windows',
    )
    test('zone (C)', executable('zone-test', 'tests/zone-test.c', dependencies: nkwx_zone_dep))
    test('zone (C++)', executable('zone-test-cpp', 'tests/zone-test.cpp', dependencies: nkwx_zone_dep))
endif
