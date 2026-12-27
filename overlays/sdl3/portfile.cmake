# SDL3-UWP replacement for standard SDL3
vcpkg_from_git(
    OUT_SOURCE_PATH SOURCE_PATH
    URL https://github.com/uwp-ports/SDL3-UWP.git
    REF eed5bd7bdfabfd0a82394124a84615381d5f37e0
    FETCH_REF uwp-always-scale
)

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DSDL_SHARED=ON
        -DSDL_STATIC=OFF
        -DSDL_TESTS=OFF
        -DSDL_EXAMPLES=OFF
)
vcpkg_cmake_install()
vcpkg_cmake_config_fixup(CONFIG_PATH cmake)
vcpkg_fixup_pkgconfig()

file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include"
                    "${CURRENT_PACKAGES_DIR}/debug/share")
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE.txt")
