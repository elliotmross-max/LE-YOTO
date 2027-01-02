# Performance notes • 0.6.0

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
