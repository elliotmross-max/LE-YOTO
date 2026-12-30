# LE-YOTO

A monophonic matrix synth for Ableton Move running Schwung. Play three oscillators, steer a resonant filter between low-pass, band-pass and high-pass, and interpolate eight sounds on a two-row XY field.

[Interactive field guide](https://elliotmross-max.github.io/LE-YOTO/) · [Player manual](MANUAL.md)

## 0.3.0 · Experimental

Tested with a native C harness. The ARM64 Linux build has not been tested on Move. This independent study uses measurements from KNS Synth-E. It uses an original DSP implementation and does not bundle the commercial plug-in or its factory data.

### Build locally on macOS

Install Zig, Clang, Python 3.12 and your copy of KNS Synth-E at the default VST3 location. Clone Schwung into ~/schwung for its API v2 header. From the project root run

```sh
python3.12 -m venv .venv
. .venv/bin/activate
pip install numpy pedalboard mido
python import_bank.py
python bank.py
python controls.py
scratch=$(mktemp -d)
project=$PWD
(cd "$scratch" && python "$project/probe.py" && python "$project/fit.py" "$project")
sh build.sh
zip -r LE-YOTO.zip le-yoto
```

The capture step renders 30 isolated notes and can take several minutes. The importer expects the 801-program layout and parameter names from the reference version. Keep generated files local. The output folder contains module.json and dsp.so.

### Verify

```sh
python test.py
clang -O3 -I "$HOME/schwung/src/host" verify.c -o "$scratch/check"
"$scratch/check" > "$scratch/peaks.csv"
```

The checks cover oscillators, selected processing routes, preset state round trips, eight field endpoints and a held-note preset change. The CSV contains program IDs and peak sample values for a middle C test. The last test writes a stereo 44.1 kHz signed 16-bit little-endian field.pcm preview. A nonzero peak does not imply a reference sound match.
