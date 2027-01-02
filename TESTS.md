# Performance notes • 0.7.0

## Variation morph (0.7.1)

The native check confirms that tuning, FM amount and keyboard tracking equal the base sound at every corner, and that no other route reaches oscillator pitch while a variation is engaged. Across 100 personal-bank sounds and all eight pulls, none of 800 morphs fell near silent and 703 changed level or brightness by more than 2 dB.

## Output stage, off-device

Measured on a Linux x86 machine with test tones and the public or a personal bank, not on Move.

- Saturator, 1 kHz at -18 dBFS: second and third harmonic were 3.3% and 1.5% at Drive 2, 6.7% and 4.2% at Drive 4, and 10% and 13% at Drive 8. Output level moved less than 2 dB across the range.
- Aliasing at Drive 8 sat 81 dB below a 1 kHz tone and 40 dB below a 5 kHz tone.
- Compressor at Squash 5: gain reduction was 1.8, 5.5, 9.9 and 14.6 dB for inputs of -18, -12, -6 and 0 dBFS.
- Across a personal 800-sound bank, median single-note RMS rose from -18.7 to -9.1 dBFS and the spread between the 10th and 90th percentile narrowed from 18 to 10 dB. Peaks stop at -0.4 dBFS.
- An eight-voice render with returns took about 11% longer per block than 0.6.0. The Move figures below predate this change.

# Earlier notes • 0.6.0

## Public bank, off-device

These checks ran on a Linux x86 machine, not on Move.

- All 800 public programs produced sound on a middle C. Peaks ranged from −31.7 to −6.5 dBFS with a median of −15.0 dBFS. None reached the integer rails.
- The eight-voice render with returns peaked at −3.28 dBFS (RMS −17.79 dBFS) with no rail samples. In a one-second window of the left channel, energy above 2 kHz was more than 50 dB below the total.
- The performance harness ran clean under address and undefined-behavior sanitizers, and the routing and oscillator checks passed.
- The ARM64 module cross-compiles. It has not been loaded or timed on Move. The engine source is unchanged apart from the choice of bank, but that does not replace a timing run.

## Remote editor

The panel was tested in Chromium at nine viewport sizes from 320 to 1440 points wide, inside a frame driven by Schwung's own bridge script. No horizontal overflow, controls under 44 points or overlapping field labels were found. Simulated touch covered buttons, slider drag and the XY field with a second finger. Safari on a physical iPad has not been tested.

# Earlier measurements • 0.5.0

## Move benchmark

The temporary timing.c executable ran at reduced priority on the Move CPU. Each of six cases rendered 1,024 blocks of 128 stereo frames at 44.1 kHz. Schwung’s plugin_api_v1.h estimates about 2,370 µs of shared work time per block. That allowance covers the entire host workload. It is not reserved for LE-YOTO.

[Raw timing results](docs/timing.csv)

The initial build reached 1,174.60 µs of thread CPU time and had three elapsed-time overruns. After bypassing unused return processing, skipping muted waveform lookups and reducing redundant control calculations, the second run reached 988.48 µs of CPU and 1,719.06 µs of elapsed time. Zero of the 6,144 measured blocks exceeded 2,370 µs in that run. The highest case mean was 874.00 µs.

The test used scripted beat positions and a separate process. The figures do not establish a guaranteed ceiling or exclude scheduling stalls, crashes, or overload from concurrent modules. No device files were installed.

## Audio

Desktop renders used the native C engine at 44.1 kHz, signed 16-bit stereo. The post-mix limiter approaches 0.70 full scale. The single-note check produced nonzero audio for all 800 sounds and silence for INIT. No preset test reached the integer rails.

| Render | Peak dBFS | RMS dBFS | 4× estimated peak dBFS | Strongest FFT bin, Hz |
|---|---:|---:|---:|---:|
| Low sweep dry | −7.83 | −17.68 | −7.83 | 154.87 |
| Low sweep processed | −4.31 | −16.49 | −4.31 | 154.62 |
| Eight voices with returns | −3.35 | −18.75 | −3.35 | 110.12 |

measure.py uses the louder channel and a Blackman-Harris window from 0.25 to 1.25 seconds. RMS covers both channels for the whole render. The 4× estimate uses Fourier interpolation with silence padding. The processed take is louder and harmonically altered. These tests do not imply distortion-free operation. The circuit and return stages intentionally saturate.

## Functional tests

The native harness checks preset recall, previous-state decoding, all waveform selectors, polyphonic note allocation, latched chords, switching between held and arpeggiated notes, 7/8 collisions, transport stop and restart, and a simulated 120 BPM clock. Address and undefined-behavior sanitizer runs reported no errors. Browser tests used a simulated Schwung connection.
