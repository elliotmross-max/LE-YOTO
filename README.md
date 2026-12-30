# LE-YOTO

An eight-voice matrix synth for Ableton Move running Schwung. Latch a chord, weave two shifting rhythms over the Move clock and pull between eight sounds. Both the hardware and browser editor use the same 48 controls.

[Interactive guide](https://elliotmross-max.github.io/LE-YOTO/) · [Manual](MANUAL.md) · [Measurements](TESTS.md)

## 0.5.0 · Experimental

Six pages of eight controls cover Voice, Variations, Arpeggiator, Rhythm, Circuit and Returns. The ARM64 DSP has been benchmarked on Move in isolation. Live host integration remains unverified.

## Inside the instrument

The audio path uses original behavioral models. These vintage parts and units are sonic references. The models have not been fitted to measurements from individual specimens.

| Section | Reference | Behavior |
|---|---|---|
| Oscillator tracking | MAT02 matched transistor pair | Shared warm-up with residual pitch tracking error |
| Filter | SSM2040 | Four feedback-coupled filter cells and a saturating input |
| Gain cell | CA3080 | Nonlinear current limiting before the envelope |
| Preamp | Telefunken ECC803S | Asymmetric transfer curve, grid cutoff and AC coupling |
| Output | GEC KT88 pair | Push-pull saturation, shared supply sag and transformer coloration |
| Stereo spring | **AKG BX 20** | A quick response followed by a dense, warm tail |
| Tape echo | **Watkins Shadow Echo** | Unevenly spaced repeats that darken and drift |
| Stereo chorus | **Roland SDD-320 Dimension D** | A wider stereo image with subtle pitch movement |
| Rotary cabinet | **Leslie Model 950** | The horn and bass drum changing speed at different rates |

## Build locally on macOS

Install Zig, Clang, Python 3.12 and the locally installed VST3 required by import_bank.py at the path shown in that script. Clone Schwung into ~/schwung for its API v2 header. From the project root run

```sh
python3.12 -m venv .venv
. .venv/bin/activate
pip install numpy pedalboard mido
python import_bank.py
python bank.py
python shapes.py
python remote.py
scratch=$(mktemp -d)
project=$PWD
(cd "$scratch" && python "$project/probe.py" && python "$project/fit.py" "$project")
sh build.sh
zip -r LE-YOTO.zip le-yoto
```

The capture step renders 30 isolated notes and can take several minutes. The importer expects the 801-program layout and parameter names from the reference version. Keep generated files local. The output folder contains module.json, web_ui.html and dsp.so.

### Verify

```sh
python test.py
clang -O3 -I "$HOME/schwung/src/host" bench.c -o "$scratch/bench"
"$scratch/bench" > "$scratch/ab.pcm"
clang -O3 -I "$HOME/schwung/src/host" performance.c -o "$scratch/performance"
"$scratch/performance" > "$scratch/performance.pcm"
clang -O3 -I "$HOME/schwung/src/host" verify.c -o "$scratch/check"
"$scratch/check" > "$scratch/peaks.csv"
```

The checks cover oscillators, selected processing routes, preset state round trips, eight field endpoints and a held-note preset change. The CSV contains program IDs and peak sample values for a middle C test. The last test writes a stereo 44.1 kHz signed 16-bit little-endian field.pcm preview. A nonzero peak does not imply a reference sound match.
