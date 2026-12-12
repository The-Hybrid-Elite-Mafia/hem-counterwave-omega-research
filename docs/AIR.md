# Omega Continuum 0.9.0 • AIR

Extract the full folder. Run HEM_CounterWave_Studio.exe, drop a song, select Analyze entire song and open AIR. Press Space to listen at low monitor volume. Click a listed passage to seek. The readings follow playback. Amber means steady high-band energy and cyan means a fairly constant lower level. Both can occur in music. A blank list means no passage met either rule. Leave repairs unchecked if uncertain. AIR adds no processing. See README.md for the approval and export workflow.

## Reproduce

For a WAV, run cw_scan.exe input.wav > new-scan.json from Command Prompt with a fresh output name. Keep scan files private as they identify the source. The scanner reads the entire file into memory. For development run Python with NumPy and SciPy, assertions enabled, from the repository root after building cw_scan.

    python3 reference_python/air_check.py build/cw_scan new-output-directory

An optional final argument accepts a 48 kHz float32 WAV. This saves its scan locally. The independent implementation compares source identity, frame counts, levels, spreads (90th minus 10th percentile), flatness and both review decisions. Test fixtures and their SHA-256 values are reproducible with matching dependency versions.

## Approach and limitations

This experimental rule uses complete periodic Hann spectra. At 48 kHz each quarter second restarts the 1024-point FFT grid with 512-sample stride. Pool channel observations over eight complete quarter seconds, starting three cells before the current one where possible and shifting inward at the ends. Skip incomplete final cells, rates below 36 kHz and recordings under eight cells. Adjacent decisions overlap heavily.

In each half-open band of 6–10, 10–14 and 14–18 kHz, sum squared unscaled FFT magnitudes. Multiply by two for positive frequencies and divide by N times the window energy (3N/8) for mean square. Convert to dBFS with 10 log10 and a -200 dB floor. Flatness is geometric over arithmetic mean bin power, with a 1e-30 log guard and zero for negligible total power. Use lower order statistics.

A band requires a tenth percentile level at least -65 dBFS and median flatness at least 0.35. Two qualifying bands with 90th minus 10th percentile at most 7 dB trigger steady review. Otherwise two qualifying bands with median minus 10th percentile at most 3 dB trigger floor review. Those thresholds are experimental. Floor estimates include music. Rapid changes, low levels or single-channel contamination can escape detection.

## Development observations

reports/air09/initial.json retains the steady-only experiment. The initial method missed hiss under simulated percussion. In revised.json both combined examples triggered floor review in 32 of 32 cells each. Both burst-only controls had zero hits. The same noise with a different intended purpose produced identical decisions. Intermittent noise triggered only 9 cells in a four-second injection. The first mix reused noise for the bursts, so a second mix uses independent draws. These short synthetic development cases measure rule behavior. They cannot establish listener benefit, intent or performance on unseen music. Keep this feature analysis-only.
