@echo off
setlocal
cd /d "%~dp0.."
cmake -S . -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release -DCW_ENABLE_AVX2=OFF || exit /b 1
cmake --build build-win || exit /b 1
ctest --test-dir build-win --output-on-failure || exit /b 1
