#!/bin/sh
# Public release build: original bank, ARM64 module, Schwung tarball in dist/.
set -eu
cd "$(dirname "$0")/.."
SCHWUNG=${SCHWUNG:-$HOME/schwung}
CC=${CC:-"python3 -m ziglang cc -target aarch64-linux-gnu.2.31"}
python3 public_bank.py
python3 shapes.py
python3 remote.py
rm -rf dist
mkdir -p dist/le-yoto
cp le-yoto/module.json le-yoto/help.json le-yoto/web_ui.html dist/le-yoto/
$CC -O3 -s -shared -fPIC -DPUBLIC_BANK -I"$SCHWUNG/src/host" voice.c -lm -o dist/le-yoto/dsp.so
tar -czf dist/le-yoto-module.tar.gz -C dist le-yoto
