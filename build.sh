set -eu
cd "$(dirname "$0")"
export ZIG_GLOBAL_CACHE_DIR="$PWD/../work/zig"
zig cc -target aarch64-linux-gnu -O3 -s -shared -fPIC -I"$HOME/schwung/src/host" voice.c -lm -o le-yoto/dsp.so
