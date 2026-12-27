#!/bin/bash

cmake -B build_uwp \
    --log-level=VERBOSE \
    -DCMAKE_SYSTEM_NAME=WindowsStore \
    -DCMAKE_SYSTEM_VERSION=10.0.26100 \
    -DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake \
    -DVCPKG_OVERLAY_PORTS=$(pwd)/overlays
