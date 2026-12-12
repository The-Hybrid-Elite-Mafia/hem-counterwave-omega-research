# HEM CounterWave • Omega Continuum 0.10.0

Extract everything into a fresh folder. Run HEM_CounterWave_Studio.exe. Drop a song and choose Analyze song. Open MOTION, click a passage to seek and press Space at low monitor volume. Leave uncertain repairs unchecked. The tab is available when AIR has enough context (two seconds at 36 kHz or higher). Motion analysis never processes audio. See README.md for the monitoring and export controls.

## Listening decisions

Sweep indicates a moving high tone without an adequate lower reference. Drift indicates a change in the pitch ratio. A human voice, synthesizer or overlapping notes can trigger either. With no reliable lower reference, the software cannot evaluate harmonic stability. Even when a reference exists, the two tones may belong to different instruments. Zero entries can mean insufficient usable peaks. This method does not resolve broadband fizz.

## Experimental model

For each channel and complete quarter-second cell use the existing Hann spectra. Fit a parabola through a local maximum and its two neighbors in log power. With left, middle and right ordinates L,M,R the vertex offset is (L-R)/(2(L-2M+R)). See Julius O. Smith III, [Quadratic Interpolation of Spectral Peaks](https://www.dsprelated.com/freebooks/sasp/quadratic_interpolation_spectral_peaks.html). Hann peaks are approximate. HEM selection thresholds below are development heuristics.

Require the largest 6–18 kHz bin to contain at least 12% of the band and normalized one-sided bin power at least 1e-6. The lower reference uses the strongest peak at 300–1200 Hz plus another within 12 Hz of twice that estimate, searched within ±65 Hz. Require 25% concentration in each lower search. These tests do not establish a fundamental frequency. Pool the accepted estimates in each cell. Range is the lower-order 90th minus 10th percentile. Require at least 16 frames, 80% high coverage and no successive accepted high jumps above 180 Hz. With at least 80% paired frames require a range of 35 cents in 1200 log2(high/low) for drift. A high range of 125 Hz triggers movement unless a sufficient reference indicates shared motion. For stereo retain the channel with drift first, then movement, then most high observations, ties left. JSON channel is zero based. Frequencies and ranges are zero when absent. See tracked and paired counts.

## Reproduction

Run with assertions enabled and NumPy and SciPy installed. Use fresh output paths.

    python reference_python/motion_check.py build/cw_scan new-fixtures
    python reference_python/modulation.py input.wav new-map.csv
    python reference_python/listen_motion.py input.wav new-private-folder

The first command generates 60 synthetic development cases at six rates. See reports/motion10/results.json. The same independently moving signal labeled as deliberate synthesis triggers the same decisions. Modulated noisy bursts provide a negative result for sensitivity to diffuse changes. These cases cannot measure musical quality.

The other commands are separate offline research tools for 48 kHz float32 WAV. Keep their outputs private. Measure 6–18 kHz and 300 Hz–4 kHz power in 20 ms Hann frames every 10 ms. In two seconds of frames every half second, remove the weighted mean of each dB trajectory, apply a second Hann and compute single-sided sinusoidal amplitudes. Pick the largest high-minus-low modulation component from 4 through 15 Hz in half-Hz steps. Report both bands at that same rate. A control checks common gain cancellation and a known 7 Hz, 6 dB modulation within 0.05 dB. Select up to four nonoverlapping passages by high amplitude, contrast, then high amplitude twice. The HTML contains source audio. Use the separate float WAVs if browser decoding is unavailable. Selections rank changes in brightness, with no inference about defects or their origin.
