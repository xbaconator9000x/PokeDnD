"""Verify battle-owned native input, actual map motion, and stock field return."""
import csv
import hashlib
import sys
from pathlib import Path
from validate_fighter_goblin import validate
from validate_native_lcd import verify_png

MARKER = "PASS: native Fighter Goblin tactical menu preview cancel and return"

def fields(path):
    with path.open(newline="") as f:
        rows = list(csv.DictReader(f))
    if len(rows) != len({row["label"] for row in rows}):
        raise ValueError("duplicate native tactical sample")
    result = {row["label"]: {k: int(v) for k, v in row.items() if k != "label"} for row in rows}
    if any(not 0 <= value <= 0xFFFFFFFF for row in result.values() for value in row.values()):
        raise ValueError("native tactical witness out of bounds")
    return result

def byte(n, i):
    return (n >> (i * 8)) & 255

def check(rows):
    start, preview, cancel, commit, moved, target, abort, hit = [rows[k] for k in (
        "fg-start", "tactic-move-preview", "tactic-move-cancel", "tactic-move-confirm",
        "fg-moved", "tactic-strike-preview", "tactic-strike-cancel", "fg-attack-1")]
    for before, p, c, mode in ((start, preview, cancel, 1), (moved, target, abort, 2)):
        if byte(p["menu"],0) != mode or byte(c["menu"],0) != 0 or byte(c["event"],0) != 4:
            raise ValueError("tactical preview/cancel did not enter and leave its native mode")
        if any(before[k] != row[k] for k in ("budget","world") for row in (p,c)):
            raise ValueError("tactical preview or cancellation changed resources or the player map tile")
    if (byte(preview["menu"],2) == byte(start["budget"],2)
        or byte(commit["event"],0) != 5 or byte(commit["event"],1) != 1
        or byte(start["budget"],0) != byte(commit["budget"],0) + 1
        or byte(start["budget"],1) != byte(commit["budget"],1)
        or byte(start["budget"],2) != byte(commit["budget"],2) + 1
        or (start["world"] & 0xffff) != (commit["world"] & 0xffff) + 1
        or start["world"] >> 16 != commit["world"] >> 16):
        raise ValueError("native Move confirmation did not spend one tile and move the actual player")
    if (byte(hit["event"],0) != 6 or byte(hit["event"],2) != 1
        or not 1 <= byte(hit["event"],3) <= 20
        or byte(abort["budget"],1) != byte(hit["budget"],1) + 1
        or abort["world"] != hit["world"]
        or byte(abort["budget"],0) != byte(hit["budget"],0)):
        raise ValueError("native Strike confirmation did not spend one action and roll a d20")

def main(path):
    validate(path)
    check(fields(path / "runtime-tactical.csv"))
    variants = ("30a-fighter-goblin-move-preview.png", "30c-fighter-goblin-cancel.png",
                "30d-fighter-goblin-target.png", "31-fighter-goblin-action.png")
    digests = set()
    for filename in variants:
        data = (path / filename).read_bytes()
        verify_png(data)
        digests.add(hashlib.sha256(data).hexdigest())
    if len(digests) != len(variants):
        raise ValueError("tactical preview, cancel, target and action LCD checkpoints repeat")
    print(MARKER)

if __name__ == "__main__":
    try:
        main(Path(sys.argv[1]))
    except (ValueError, KeyError, OSError) as error:
        raise SystemExit("FAIL: " + str(error)) from error
