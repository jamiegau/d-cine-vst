#!/bin/bash
# SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
# macOS with CMake, Ninja and Zig 0.14.1. Invoke from the checkout root.
set -eu
zig="${ZIG:-$(command -v zig)}"
mkdir -p build
for pair in Windows:x86_64-windows-gnu Linux:x86_64-linux-gnu.2.28; do
  platform=${pair%:*}
  compiler="$PWD/build/cxx-$platform"
  printf '#!/bin/sh\nexec "%s" c++ -target %s "$@"\n' "$zig" "${pair#*:}" > "$compiler"
  chmod +x "$compiler"
  cmake -G Ninja -S . -B "build/$platform" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_SYSTEM_NAME="$platform" -DCMAKE_CXX_COMPILER="$compiler" \
    -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DBUILD_TESTING=OFF
  cmake --build "build/$platform" -j 4
done
