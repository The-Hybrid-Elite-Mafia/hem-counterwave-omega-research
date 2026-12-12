# CounterWave • Omega Continuum 0.11.0

Extract everything into a new folder. Run HEM_CounterWave_Studio.exe. Drop a song, click Analyze song, then FIZZ. Select a time range in seconds, press Space and listen at low volume. Selecting a run seeks half a second before it. The tab appears alongside AIR for songs with at least two seconds of context at 36 kHz or above. Import leaves processing off. The two research candidates have no connection to Light or Deep. No new repair is authorized by scanning.

## How to interpret the result

Every full FFT frame on each channel gets three measurements as defined in AIR.md. Count an observation when two of the three bands have mean-square level at least -58 dBFS and spectral flatness at least 0.40. Count observations across channels. List runs of two or more complete quarter-second cells with at least 75% qualifying observations in each. A partial tail has no run verdict. AIR measures steadiness while FIZZ allows rapidly varying levels. Both are experimental. A persistent cymbal wash can qualify. Quiet or narrow artifacts can be missed. No detector identifies intent or estimates a probability of damage.

## Research comparison

Only the companion cw_fizz tool renders these estimates. It takes an explicit request, a mono or stereo 48 kHz WAV up to 10 seconds and a fresh output folder. It creates two float32 WAVs at the original rate. Use test fixtures. This is a short-clip research limit. Do not concatenate processed clips.

    cw_fizz --render-fixture example.wav new-directory
    python reference_python/fizz_arena.py build/cw_fizz new-experiment
    python reference_python/fizz_verify.py original.wav scan.json

The last command independently recomputes counts for 48 kHz float32 WAV scans from cw_scan with NumPy. Python tools require NumPy and SciPy. Run with assertions enabled.

For estimation use a 1024-point periodic Hann at hop 256. Require diffuse texture on every channel, then weight by the fraction of qualifying frames within ±20 hops, ramping from zero at 55% to full at 90%. Protect frames from two hops before to six after high-band power jumps exceeding a factor of 2.5. Pool channel powers. Suppress the cut near strong spectral peaks using clamp(2 - P/M, 0, 1) where P is bin power and M its 11-bin mean. Taper over 12 bins inside each 6 and 18 kHz boundary. Retain original phase and apply identical gains to both channels. Synthesize only the signed correction with weighted overlap-add. A zero strength returns input samples exactly.

* Power estimates per-bin interference B as the minimum total high-band power in that temporal neighborhood divided by 256 bins. Raw cut is 1 - sqrt(max(0.49, 1 - 0.6 B/P)). This is a bounded power subtraction experiment. For background see S. F. Boll, Suppression of acoustic noise in speech using spectral subtraction (1979), https://doi.org/10.1109/TASSP.1979.1163209. Its speech evidence does not validate these music heuristics.
* Local applies a shrinkage cut of 0.30 M/(M+T) where T is temporal mean bin power over that neighborhood. Persistent narrow peaks tend to have higher T. Both implementations guard divisions with 1e-20. Maximum raw amplitude cut is 30%. Neither estimator can identify the actual noise waveform.

## Decision

See reports/fizz11/results.md and results.json. All 35 cases use synthetic tones and/or noise, with five noise seeds and repeated controls. Attacks are the first 25 ms of each 250 ms pulse. The high and texture inputs are deliberately identical. Only the reference intent changes. Both candidates alter legitimate sustained noise. Both change some percussion controls. Neither passes a strict clean-preservation gate. Keep both restricted to research. A decrease in sample error is insufficient evidence of listener benefit. There was no blinded listener panel, independent held-out evaluation or real-song restoration using these methods.
