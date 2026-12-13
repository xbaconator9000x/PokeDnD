#!/usr/bin/env bash
# Build the real Emerald overworld slice locally from pinned upstream source.
set -euo pipefail
OUT=${1:?Usage: bash tools/build_emerald_demo.sh OUTPUT_DIRECTORY}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
PIN=4da9230cf7c1f1d7b0d47b45783b202666fffece
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
if [ -e "$OUT/upstream" ]; then
    echo "Refusing to overwrite $OUT/upstream" >&2
    exit 1
fi
git init -q "$OUT/upstream"
git -C "$OUT/upstream" remote add origin https://github.com/rh-hideout/pokeemerald-expansion.git
git -C "$OUT/upstream" fetch -q --no-tags --depth=1 origin "$PIN"
git -C "$OUT/upstream" checkout -q --detach FETCH_HEAD
test "$(git -C "$OUT/upstream" rev-parse HEAD)" = "$PIN"
python3 "$ROOT/integration/emerald/apply.py" "$OUT/upstream" --field-replay
GAME_VERSION=EMERALD COMPARE=0 UNUSED_ERROR=1 make -C "$OUT/upstream" -j4 all
ROM=$(find "$OUT/upstream" -maxdepth 1 -type f -name '*.gba' -print -quit)
test -n "$ROM" && test -s "$ROM"
cp "$ROM" "$OUT/PokeDnD-Emerald-Overworld-Demo.gba"
sha256sum "$OUT/PokeDnD-Emerald-Overworld-Demo.gba" > "$OUT/PokeDnD-Emerald-Overworld-Demo.sha256"
echo "Built $OUT/PokeDnD-Emerald-Overworld-Demo.gba"
