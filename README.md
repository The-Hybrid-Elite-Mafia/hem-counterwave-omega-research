# HEM CounterWave — Omega Continuum
**Hybrid Elite Mafia Audio Sciences • Research Edition 0.11.0 • Experimental**

Independent continuation of [hem-counterwave](https://github.com/The-Hybrid-Elite-Mafia/hem-counterwave) at d1a60d9cd37dea971c8e8b7f2998f75eb8b9e3b8. Original copyright retained. This repository has a new history. Private music is excluded. Historical reports, STATUS and UPSTREAM describe earlier experiments, not release claims.

## Studio quick start

See [FIZZ](docs/FIZZ.md) for diffuse texture review and the controlled comparison.

See [MOTION](docs/MOTION.md) for narrow high-tone movement and the offline modulation study.

See [AIR](docs/AIR.md) for the experimental high-band review and read-only WAV scanner.

Read [Sparse peaks](docs/SPARSE.md) and [Extra peaks](docs/EXTRA.md) before trying the experimental estimators.

See [Hardware view](docs/HARDWARE.md) for the optional panel, controls and spectral display. [Clip Rebuild](docs/CLIP.md) estimates short clipped peaks. Reduce monitor volume before auditioning. Float peaks may exceed 0 dBFS.

1. Extract the entire Windows ZIP into a new folder and run HEM_CounterWave_Studio.exe. This unsigned x64 cross-build has not been launched on Windows by its builder. A working OpenGL driver and system audio output are required.
2. Drop a WAV, FLAC or MP3 onto Studio. Import leaves repairs off. Press Space for playback.
3. Click **Analyze entire song**. Type your concern in Report. Review the song map, whose brighter cells mean higher relative energy. Orange markers mean review, not proof of corruption. Click the map to seek. Export scan JSON for analysis alone.
4. Select only the issues you actually hear. Leave uncertain proposals unchecked. For separate repair tracks, tick **Keep individual corrections** before approving. Approve Light or Deep individually. Both use the original. Light means Gentle in filenames and reports. The spectral caps differ and isolated clicks use a higher evidence threshold in Light. Click or gap repair can abstain even when selected.
5. Press 1 for original, 2 for Light, 3 for Deep, 4 or 5 for original minus result, 6 or 7 for result minus original. Differences contain every change, including music. Start with residual boost at zero. Shift-drag a loop, L toggles it. Undo to original changes monitoring and clears selections. Rendered snapshots remain available. Reopen the song to clear them.
   With capture enabled, select HAZE, ESS (sharp S), RING, CLICK, GAP, CLIP, EXTENDED or SPARSE under the finished render to hear its contribution. Press Space to play. A silent track means the stage made no change. These are signed changes and may contain music. Each selected stage also gets its own ENGINE WAV on export.
6. The optional ABX test hides X for 10 trials. Compare A, B and X, then choose which matches X. Results save beside the song as CSV. Use a loop. This is discrimination at original levels, without loudness matching. A correct answer says nothing about preference.
7. **Export Float WAV** writes a 32-bit float candidate, both residual polarities, the scan and two processing reports beside the source. The sample rate and channel count stay unchanged. Existing output names block export. Move previous results before trying again. Always keep your source.

## Developer guide

Use CMake 3.25+, Ninja, C++23 with std::expected. On Windows use scripts/windows-release.cmd from a recent Visual Studio developer prompt with Python, NumPy and SciPy available. That native MSVC path remains unverified for this version. On Linux, scripts/cross.sh builds the Windows window with Zig. First configuration fetches dependencies. Runtime is offline.

Linux engine, media, transport and session tests without a display, using GCC 14:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCW_HEADLESS=ON
cmake --build build -j4
ctest --test-dir build --output-on-failure
python3 reference_python/continuum_lab.py build/cw_trial build/session-180 180
```

Choose a fresh trial directory. The Linux trial writes float WAV files and JSON. Its numeric mask selects haze 1, sharp consonants 2, resonances 4, isolated impulses 8, short gaps 16, Clip Rebuild 32, Extra peaks 64 and Sparse peaks 128. Add the selected values. A zero trial writes an unprocessed comparison. Private excerpt regressions activate only with authorized files listed in datasets/manifests/excerpts.sha256 under tests/data/real_suno. The legacy CLI and batch scripts use the earlier fixed chain and are not the Studio approval workflow.

Read docs/RESEARCH-EDITION.md for evidence, methods and limitations. No production qualification, human listening outcome or model access is claimed.
