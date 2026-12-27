vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO libsdl-org/SDL_net
    REF "release-${VERSION}"
    SHA512 d7587b3c45f15825eb59d9b06c1d3b31849b2556399be9b105a4930cc113dab99bc65093f73d4eea22d24c4e34284da4f95c9f4efbf1f5eccdc3427f4c94ca94
    HEAD_REF main
)

# UWP showstoppers, todo patchfile?
vcpkg_replace_string("${SOURCE_PATH}/src/SDL_net.c"
    "PMIB_IPINTERFACE_ROW row, MIB_NOTIFICATION_TYPE type"
    "PVOID row, int type")

vcpkg_replace_string("${SOURCE_PATH}/src/SDL_net.c"
    "return (NotifyIpInterfaceChange(AF_UNSPEC, NetworkInterfaceChangedCallback, NULL, FALSE, &interface_change_notifications_handle) == NO_ERROR);"
    "return true;")

vcpkg_replace_string("${SOURCE_PATH}/src/SDL_net.c"
    "CancelMibChangeNotify2(interface_change_notifications_handle);"
    "")

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DCMAKE_FIND_PACKAGE_PREFER_CONFIG=OFF
        -DSDLNET_SAMPLES=OFF
)
vcpkg_cmake_install()
vcpkg_copy_pdbs()
vcpkg_fixup_pkgconfig()

if(EXISTS "${CURRENT_PACKAGES_DIR}/cmake")
    vcpkg_cmake_config_fixup(PACKAGE_NAME SDL3_net CONFIG_PATH cmake)
else()
    vcpkg_cmake_config_fixup(PACKAGE_NAME SDL3_net CONFIG_PATH lib/cmake/SDL3_net)
endif()

file(REMOVE_RECURSE
    "${CURRENT_PACKAGES_DIR}/debug/share"
    "${CURRENT_PACKAGES_DIR}/debug/include"
)

file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/usage" DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE.txt")
