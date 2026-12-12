# Sparse peaks • experimental • 0.8.0

Extract the entire archive and keep Omega.panel beside HEM_CounterWave_Studio.exe. Maximize the window. Import a song and choose Analyze Song. The left panel only offers Sparse peaks if the detector finds eligible runs. Clip Rebuild, Extra peaks and Sparse peaks target disjoint sets. Approve all three to reproduce the combined test configuration. For an isolated audition, choose only Sparse peaks, enable Keep individual corrections and approve Light. Scroll down to SPARSE to hear the signed difference. Both render levels use the same sparse settings.

Lower the monitor before listening. The float output can exceed 0 dBFS. A sparse estimate can add up to 0.25 full scale to an individual clipped sample, yielding approximately +1.94 dBFS before other stages. Leave uncertain repairs off. Intentional distortion can be changed. There is no automatic normalization, mastering or neural inference.

## Mathematics

Adapted from the analysis method in Algorithm 2, Záviška et al., [Revisiting Synthesis Model of Sparse Audio Declipper](https://arxiv.org/abs/1807.03612). This is a bounded variant. No author code is included.

Only equal near-unit plateaus of 2–48 samples with rising and falling shoulders are considered. The original quadratic and extra curvature candidates are excluded even when those stages are bypassed. The model assumes a hard rail. Isolated samples, softer clipping and scaled rails are outside this detector's scope.

For each channel use a 256-point sine window and 128-sample hop, including zero-padded edge blocks. Let A be the unscaled DFT. Start from windowed observations v with dual u zero. Sparsify Ax+u by keeping the k largest nonnegative-frequency magnitudes and their conjugates. Compute the inverse DFT of z−u and project to the observation box. Reliable samples are fixed. Eligible values move only outward by at most 0.25 times the local window. This minimizes squared transform error for fixed z because A* A = 256 I. Accumulate Ax−z in u. Start with four frequency groups and add four every three iterations. Stop after 24 iterations or squared time-domain consistency residual below 1e−12. This iteration limit does not guarantee convergence.

Only corrections are overlap-added, using the same sine window. Its two squared weights sum to one. Reject non-finite or out-of-bound estimates. Use zero latency offset for the offline render. Work scales with input length plus active frames times iterations times N log N, N=256. The workspace per active frame is bounded. The whole application still retains audio, scan records and optional channel residuals in memory.

## Reproduction

After the Linux build in README, run in Bash using fresh output directories.

    python3 reference_python/clip_trial.py build/cw_trial tones --sparse
    python3 reference_python/music_trial.py build/cw_trial authorized.wav experiment --sparse
    python3 reference_python/music_trial.py build/cw_trial authorized.wav extra --sparse --fresh
    python3 reference_python/sparse_check.py experiment/{60,120}-{2.5,3.5,5.0} extra/180-{2.5,3.5,5.0}

The music experiment assumes a stereo PCM16 recording long enough for the selected excerpts. The last command requires nonempty sparse candidates in each run. The NumPy check uses the exported mask to isolate solver behavior. Mask quality is evaluated separately against controlled hard clipping. The oracle in the music report is a projected curvature comparator. It does not bound the quality of other estimators. All private audio remains outside the public repository.

See reports/clip08/synthetic.json for seven development cases. High-frequency clipping was missed. Lower mean squared error can coexist with worse individual samples. No perceptual, cross-song or production qualification is claimed.
