#!/usr/bin/env bash
# Invoke from repository root on Linux with zig 0.14.1, CMake and Ninja on PATH.
set -eu
b="$PWD/build-cross"
mkdir -p "$b"
for mode in cc c++ rc; do
    flags='-target x86_64-windows-gnu'
    if [ "$mode" = rc ]; then flags=''; fi
    printf '#!/bin/sh\nexec zig %s %s "$@"\n' "$mode" "$flags" >"$b/z$mode"
    chmod +x "$b/z$mode"
done
cat > "$b/win.cmake" <<END
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)
set(CMAKE_C_COMPILER "$b/zcc")
set(CMAKE_CXX_COMPILER "$b/zc++")
set(CMAKE_RC_COMPILER "$b/zrc")
set(CMAKE_AR "/usr/bin/ar")
set(CMAKE_RANLIB "/usr/bin/ranlib")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
END
cmake -S . -B "$b" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$b/win.cmake" -DCMAKE_BUILD_TYPE=Release "$@"
cmake --build "$b" --target HEM_CounterWave_Studio -j4
