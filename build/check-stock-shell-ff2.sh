#!/usr/bin/env bash
# Inputs are local copies. Both launchers must use the FF2 edge trim.
set -euo pipefail
ulimit -c 0
if [ "$#" != 6 ]; then
    echo "Usage: $0 previous-launcher candidate-launcher emu_nes.so FF2.nes archived-world.sv1 new-private-directory" >&2
    exit 2
fi
base=$(cd "$(dirname "$0")" && pwd)
old=$(realpath "$1")
candidate=$(realpath "$2")
core=$(realpath "$3")
game=$(realpath "$4")
world=$(realpath "$5")
umask 077
mkdir "$6"
cd "$6"
mkdir baseline current recovery faults
python3 "$base/recover-ff2-slots.py" "$world" recovery/bank
python3 - "$world" <<'PY'
from pathlib import Path
import sys, zlib
Path('world.fcs').write_bytes(zlib.decompress(Path(sys.argv[1]).read_bytes()[4:]))
PY
arm-linux-gnueabihf-gcc -std=gnu11 -O2 -Wall -Wextra -Werror -marm -mcpu=cortex-a7 \
    -I"$base" -I"$base/snes9x2005/libretro-common/include" \
    "$base/check-stock-shell-nes-viewport.c" -ldl -o check
root=$PWD
run() (
    cd "$1"
    unset D35_INPUT_REPLAY D35_POWER_SLOT D35_FF2_OVERWORLD
    if [[ "$2" != cold* ]]; then export D35_FF2_OVERWORLD="$root/world.fcs"; fi
    export D35_FF2_SLOTS_TEST=$2
    timeout 60s qemu-arm -cpu cortex-a7 -L /usr/arm-linux-gnueabihf "$root/check" \
        "${3:-$candidate}" "$core" "$game" unused 256 "$2.raw" receipt trim >"$2.log"
    grep PASS "$2.log"
)
run baseline '2!' "$old"
run baseline cold0 "$old"
run current 2
run current cold2
run current 1
cp current/bank current/confirmed
run current cancel
cmp current/bank current/confirmed
run current 3
run current 4
cmp -n 1536 current/bank current/confirmed
for slot in 1 3 4; do run current "cold$slot"; done
run recovery cold1-title
run recovery cold1
cp current/bank faults/bank
D35_REJECT_SLOT_WRITE=1 run faults '2!'
cmp current/bank faults/bank
printf 'short' >faults/bank
run faults '2!'
test "$(cat faults/bank)" = short
echo "PASS FF2 save, cold Continue, recovery, rollback and fault checks"
