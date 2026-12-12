# Software bill of materials (0.4.0)

| Component | Version | License | Use |
|---|---|---|---|
| HEM CounterWave first-party code | 0.4.0 | All rights reserved by Hybrid Elite Mafia (no open-source license chosen yet) | everything in this repo |
| C++ standard library | toolchain | toolchain | runtime |
| miniaudio | 0.11.26 (git tag) | Public domain (Unlicense) or MIT-0 | studio: WAV/MP3/FLAC decoding, audio output (WASAPI on Windows) |
| Dear ImGui | v1.91.9b (git tag) | MIT | studio window |
| Roboto Medium font (ships with Dear ImGui) | from Dear ImGui v1.91.9b | Apache 2.0 | studio text, compiled into the program |
| GLFW | 3.4 (git tag) | zlib | studio window, OpenGL context, drag and drop |
| OpenGL | system driver | system | studio drawing |

The core library (`cw_core`), the command-line tool and `counterwave_tests` use no third-party code.
The studio libraries are downloaded once by CMake `FetchContent` at configure time from the pinned tags above.
Nothing is downloaded or contacted when the programs run. Build with `-DCW_BUILD_STUDIO=OFF` to skip them.
The optional reference check uses Python 3, NumPy and SciPy at test time only. They are not shipped.

Research build 0.4.0 uses Zig 0.14.1 as a Clang 19.1.7 Windows GNU cross toolchain, LLVM libc++, MinGW-w64 and system UCRT. CMake 4.5.1 and Ninja 1.13.2 configured the build. See packaging for dependency revisions and notices. The ASIO SDK, ML runtimes and external datasets are excluded. No commercial rights conclusion is made.
