# LE-YOTO

An eight-voice matrix synth for Ableton Move running Schwung. Play three oscillators, steer a resonant filter between low-pass, band-pass and high-pass, and interpolate eight sounds on a two-row XY field.

[Interactive field guide](https://elliotmross-max.github.io/LE-YOTO/) · [Player manual](MANUAL.md)

## 0.4.0 · Experimental

Tested with a native C harness. The ARM64 Linux build has not been tested on Move. The module includes a Schwung browser editor, 65 additional waveform choices per oscillator, tube-style saturation, stereo spring and tape returns, chorus, vibrato and a two-speed rotary stage. Build assets are generated locally.

## Hardware references

LE-YOTO’s synth engine has its own design. Only four effects target the sound of specific hardware.

| Effect | Hardware reference | What to listen for |
|---|---|---|
| Stereo spring | **AKG BX 20** | A quick response followed by a dense, warm tail |
| Tape echo | **Watkins Shadow Echo** | Unevenly spaced repeats that darken and drift |
| Stereo chorus | **Roland SDD-320 Dimension D** | A wider stereo image with subtle pitch movement |
| Rotary cabinet | **Leslie Model 950** | The horn and bass drum changing speed at different rates |

These are digital interpretations built for LE-YOTO. They have not been calibrated against individual hardware units. The tube drive and vibrato are LE-YOTO designs.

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
clang -O3 -I "$HOME/schwung/src/host" performance.c -o "$scratch/performance"
"$scratch/performance" > "$scratch/performance.pcm"
clang -O3 -I "$HOME/schwung/src/host" verify.c -o "$scratch/check"
"$scratch/check" > "$scratch/peaks.csv"
```

The checks cover oscillators, selected processing routes, preset state round trips, eight field endpoints and a held-note preset change. The CSV contains program IDs and peak sample values for a middle C test. The last test writes a stereo 44.1 kHz signed 16-bit little-endian field.pcm preview. A nonzero peak does not imply a reference sound match.
