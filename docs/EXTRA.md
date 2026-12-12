# Extra peaks • 0.7.0 research build

Extract the ZIP and keep Omega.panel beside HEM_CounterWave_Studio.exe. Maximize Studio. Import a WAV and press Analyze Song. Selecting Clip Rebuild authorizes the original quadratic estimator. Extra peaks authorizes only additional estimates the first estimator skipped. Both are off until individually selected. The scan hides ineligible stages. Neither choice authorizes the other. Select both to compare the combined result against the input. The two render levels use the same peak estimators.

Start with reduced playback volume. Estimates can exceed 0 dBFS by up to about 1.58 dB for Extra peaks alone. The float WAV retains headroom. Downstream output devices may clip. Choose Keep individual corrections before approving to hear or export EXTENDED. Compare with the original using 1 and the chosen render using 2 or 3. If the change harms a voice or attack, return to the input. No automatic mastering or synthetic replacement is involved.

## Derivation and limits

For an exact 2–24 sample plateau near unit amplitude, fix two neighboring observations on either side. Minimize the sum of squared second differences over all stencils touching unknown samples. The gradient gives the fourth finite difference equal to zero inside the gap. The minimizer is the unique cubic interpolating the four fixed values. Curvature.cpp uses Newton divided differences. The Python reference solves the rectangular second-difference least-squares system using a pseudoinverse.

After aligning polarity, reject fits without positive rising and falling shoulders, with a decreasing-then-increasing slope pattern, with any prediction at or below the rail, or above rail + 0.20. The accepted unconstrained optimum is feasible. An infeasible optimum triggers abstention. The finite limits are development choices. The survey counts rejection reasons separately after excluding quadratic candidates. Runs shorter than two and longer than 24 share the length counter. A skipped event may still be damaged. Time is linear in sample count, with two neighbors on each side and a bounded local estimate plus the event list. Offline, provenance C, independent channels. No calibrated confidence.

This method can alter intentional clipping. It misses single samples, scaled peaks, irregular saturation, and most severe damage. The two experimental stages have disjoint masks. Spectral stages, if also approved, can modify other samples. Ground truth never enters Studio.

## Experiments

After a Linux headless build from README run these commands with fresh output directories.

    python3 reference_python/clip_trial.py build/cw_trial baseline
    python3 reference_python/clip_trial.py build/cw_trial extended --extended
    build/cw_click_audit
    python3 reference_python/music_trial.py build/cw_trial authorized.wav private-run

The last command requires authorized stereo PCM16 music at least 130 seconds long. Keep the output private. It tests controlled clipped copies of two excerpts at three gains. The untouched source supplies the reference for added clipping only. The oracle uses the true change mask, allows single samples and projects estimates onto the signed interval. It also skips adjacent corrupted context. Its gap to the ordinary render includes eligibility and projection differences. The event-wise best result uses the reference to choose between unchanged, actual and oracle, so cannot serve as production performance.

The detector audit compares raw repairable event flags on clean and corrupted fixtures, then counts actual Light click-only modifications. Of 130 false harmonic-voice events, 128 started in blocks whose analysis windows contained injected damage. Two overlapped clean-run detections. This suggests local model sensitivity and does not establish a unique cause. Only nine damaged scalar samples changed, one for the worse. No undamaged samples changed in these four runs. Low coverage remains unresolved.

See reports/clip07 for development data. No held-out qualification, native endpoint capture or human listening study is claimed.
