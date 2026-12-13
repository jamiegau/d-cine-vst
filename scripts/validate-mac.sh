#!/bin/bash
# SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
# Standalone Steinberg validator. Uses the Apple Command Line Tools with Ninja.
set -eu
sdk=build/deps/vst3sdk
git -C "$sdk" submodule update --init cmake
export XCODE_VERSION="${XCODE_VERSION:-$(xcrun --show-sdk-version)}"
cmake -G Ninja -S "$sdk" -B build/sdk -DXCODE_VERSION="$XCODE_VERSION" \
    -DCMAKE_CXX_COMPILER=/usr/bin/clang++ -DCMAKE_MAKE_PROGRAM="$(command -v ninja)" \
    -DCMAKE_BUILD_TYPE=Release -DSMTG_ENABLE_VSTGUI_SUPPORT=OFF \
    -DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF -DSMTG_CREATE_PLUGIN_LINK=OFF \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build build/sdk --target validator -j 4
for bundle in "$PWD"/build/mac/plugins/*.vst3; do
    build/sdk/bin/Release/validator "$bundle"
done
