# Clip Rebuild • experimental • v1

Open a file, click Analyze Song and review the left panel. Clip Rebuild appears only for eligible peaks. Enable Keep individual corrections to audition and export CLIP. Reduce monitor volume before listening. Restored samples can exceed 0 dBFS and clip downstream. Float export retains these peaks. Both Light and Deep use the same estimator. No limiter, automatic gain or dither is applied.

## Model and limits

Assume hard saturation at a known rail. After sign alignment, reliable samples must be unchanged and restored samples must be at least the observed plateau amplitude. The detector requires 2–12 equal samples between 0.99996 and 1 inclusive in absolute value. Each channel is evaluated separately. This can mistake deliberate distortion for saturation. It misses single samples, most clipped music peaks, lower thresholds, long runs and soft clipping. All estimates are provenance C. There is no calibrated probability or held-out validation.

Let L and R be reliable neighbors at t=0 and t=D. Define m=(R−L)/D. The interpolant q(t)=L+mt+bt(D−t) passes through both anchors. Fit b by minimizing the sum of squared errors at t=−1 and D+1. With inward differences dl and dr the solution is (dl+dr)/(2(D+1)). The next outer pair at t=−2 and D+2 is withheld for local consistency. Reject non-monotone shoulders, poor fits and estimates outside [rail,rail+0.08]. The tolerances in Clip.cpp are experimental engineering choices. This is an independent local fit. No sparse or neural solver is used.

Scan cost is linear in input length with one record per candidate. Up to three neighboring samples on each side are needed. The offline render checks the neighborhood again, avoids click conflicts and stores signed deltas. Other approved spectral stages can change samples outside these masks. Scan JSON uses zero-based channel, start and length in samples. Mask bit 32 selects this repair.

## Reproduction

Build the Linux targets as described in README. Run the following in Bash from the repository root with NumPy and SciPy installed.

    python3 reference_python/clip_trial.py build/cw_trial trial06
    for i in clean mild medium severe high square mixture
    do
        build/cw_clip_arena trial06/$i-reference.wav trial06/$i-input.wav
    done

Use a new trial directory. Test signals can exceed full scale. Keep playback volume low. The 48 kHz stereo fixtures are synthetic development examples. See reports/clip06 for measured values. The arena compares unprocessed input, the independent clip module and the earlier LSAR routine at strength 1 and maximum length 12, with each detector intact. It measures errors against the known float reference, including untouched samples. The legacy method reduced mean squared error more on the mixture but altered 200 undamaged samples. The new method changed none outside the known mask across these seven fixtures. It abstained on severe and high-frequency clipping. These results do not establish perceptual superiority or broad effectiveness on songs.
