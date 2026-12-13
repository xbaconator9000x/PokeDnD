"""Verify native Fighter/Goblin turn order and resource rollover from live state and LCD."""
import csv
import hashlib
import sys
from pathlib import Path
from validate_fighter_goblin import validate
from validate_tactical_replay import decode_rgb, fields, hud_difference
from validate_native_lcd import verify_png

MARKER = "PASS: native Fighter Goblin turn order and resource rollover"
ROLE_HUMAN, ROLE_ENEMY, ROLE_NONE = 0, 2, 0xFF
PAGE_COMMANDS, PAGE_ACTION = 0, 1
LABELS = ("tactic-turn-before", "tactic-turn-goblin", "tactic-turn-fighter",
          "tactic-turn-command", "tactic-turn-back")
GOBLIN_PNG = "33-fighter-goblin-turn-order-goblin.png"
FIGHTER_PNG = "34-fighter-goblin-turn-order-fighter.png"
OPENING_PNG = "35-fighter-goblin-opening-turn.png"
MIN_DIFF_PIXELS = 64
RIBBON_ROWS = range(0, 48)


def byte(n, i):
    return (n >> (i * 8)) & 255


def turn_rows(path):
    with path.open(newline="") as f:
        rows = list(csv.DictReader(f))
    if len(rows) != len({row["label"] for row in rows}):
        raise ValueError("duplicate native turn-order sample")
    result = {row["label"]: {k: int(v) for k, v in row.items() if k != "label"} for row in rows}
    if any(not 0 <= v <= 0xFFFFFFFF for row in result.values() for v in row.values()):
        raise ValueError("native turn-order witness out of bounds")
    for label in LABELS:
        if label not in result:
            raise ValueError("missing native turn-order sample " + label)
    return result


def check_opening(turn):
    opening, ready = (turn[k] for k in ("tactic-turn-opening", "fg-start"))
    if (byte(opening["order"], 0) != ROLE_ENEMY or byte(opening["order"], 1) != ROLE_HUMAN
        or byte(opening["order"], 3) != 2 or opening["counts"] != 0x01000001
        or byte(ready["order"], 0) != ROLE_HUMAN or byte(ready["order"], 1) != ROLE_ENEMY
        or byte(ready["order"], 2) != byte(opening["order"], 2)
        or byte(ready["order"], 3) != 2 or ready["counts"] != 0x01010101
        or ready["ui"] & 0xFF0000FF or ready["budget"] != ready["rollover"]):
        raise ValueError("opening Goblin turn did not finish before the Fighter's first menu input")


def check(turn, tactical):
    before, goblin, fighter, command, back = (turn[k] for k in LABELS)
    if any(label not in tactical for label in LABELS):
        raise ValueError("turn-order samples missing from tactical replay")
    # Fighter has spent movement and Action but has not ended the turn.
    limit = byte(before["budget"], 3)
    if (byte(before["order"], 0) != ROLE_HUMAN or byte(before["order"], 1) != ROLE_ENEMY
        or not 1 <= limit <= 12 or byte(before["budget"], 0) >= limit
        or byte(before["budget"], 1) != 0 or byte(before["order"], 3) < 2):
        raise ValueError("Fighter was not the active actor with spent movement and Action before End Turn")
    # The initiative leader can be either actor. Across this complete
    # Fighter→Goblin→Fighter cycle exactly one scheduler round must elapse.
    rounds = tuple(byte(row["order"], 2) for row in (before, goblin, fighter))
    if rounds[2] != rounds[0] + 1 or not rounds[0] <= rounds[1] <= rounds[2]:
        raise ValueError("native scheduler did not advance exactly one round")
    # Goblin takes the scheduler exactly once, visibly, before acting.
    if (byte(goblin["order"], 0) != ROLE_ENEMY or byte(goblin["order"], 1) != ROLE_HUMAN
        or byte(goblin["counts"], 3) != byte(before["counts"], 3) + 1
        or byte(goblin["counts"], 0) != byte(before["counts"], 0) + 1
        or byte(goblin["counts"], 1) != byte(before["counts"], 1)
        or byte(goblin["counts"], 2) != byte(before["counts"], 2)):
        raise ValueError("native scheduler did not hand the turn to the Goblin exactly once")
    # Fighter regains control after the real Goblin AI acted.
    if (byte(fighter["order"], 0) != ROLE_HUMAN or byte(fighter["order"], 1) != ROLE_ENEMY
        or byte(fighter["counts"], 3) != byte(goblin["counts"], 3)
        or byte(fighter["counts"], 0) != byte(goblin["counts"], 0)
        or byte(fighter["counts"], 1) != byte(goblin["counts"], 1) + 1
        or byte(fighter["counts"], 2) != byte(goblin["counts"], 2) + 1):
        raise ValueError("Goblin did not act exactly once before the Fighter became active again")
    live = fighter["budget"]
    if (byte(live, 3) != limit or byte(live, 0) != limit or byte(live, 1) != 1 or byte(live, 2) != 1
        or fighter["rollover"] != live):
        raise ValueError("Fighter movement, Action and Bonus Action were not refreshed on return")
    # The returned Fighter can enter a native command and cancel without spending anything.
    if (byte(command["ui"], 0) != PAGE_ACTION or command["budget"] != live
        or byte(command["order"], 0) != ROLE_HUMAN):
        raise ValueError("Fighter could not enter a native command after the Goblin turn")
    if (byte(back["ui"], 0) != PAGE_COMMANDS or back["budget"] != live
        or back["order"] != fighter["order"] or back["counts"] != fighter["counts"]):
        raise ValueError("cancelling the native command changed turn order or resources")
    if (tactical["tactic-turn-command"]["budget"] != tactical["tactic-turn-back"]["budget"]
        or tactical["tactic-turn-fighter"]["budget"] != tactical["tactic-turn-command"]["budget"]):
        raise ValueError("native tactical budget changed across command cancel")


def check_lcd(path):
    manifest = {}
    with (path / "lcd-turn-order-manifest.csv").open(newline="") as f:
        for row in csv.DictReader(f):
            manifest[row["capture"]] = row["sha256"]
    frames, digests = {}, set()
    for name in (GOBLIN_PNG, FIGHTER_PNG, OPENING_PNG):
        data = (path / name).read_bytes()
        verify_png(data)
        digest = hashlib.sha256(data).hexdigest()
        if manifest.get(name) != digest:
            raise ValueError("turn-order LCD manifest does not match capture " + name)
        digests.add(digest)
        frames[name] = decode_rgb(data)
    if len(digests) != 3:
        raise ValueError("opening turn, Goblin-turn and Fighter-return LCD frames repeat")
    first, second = frames[GOBLIN_PNG], frames[FIGHTER_PNG]
    ribbon = sum(1 for y in RIBBON_ROWS for x in range(240)
                 if first[y][3 * x:3 * x + 3] != second[y][3 * x:3 * x + 3])
    if ribbon < MIN_DIFF_PIXELS or hud_difference(first, second) < MIN_DIFF_PIXELS:
        raise ValueError("turn-order ribbon and command panel did not visibly change on the LCD")
    menu = (path / "30-fighter-goblin-encounter.png").read_bytes()
    if hud_difference(frames[OPENING_PNG], decode_rgb(menu)) < MIN_DIFF_PIXELS:
        raise ValueError("opening Goblin turn and first Fighter menu did not visibly differ")
    for name in ("30-fighter-goblin-encounter.png", "31-fighter-goblin-action.png"):
        if hashlib.sha256((path / name).read_bytes()).hexdigest() in digests:
            raise ValueError("turn-order LCD evidence reuses an earlier screenshot")


def main(path):
    validate(path)
    turn = turn_rows(path / "runtime-turnorder.csv")
    check_opening(turn)
    check(turn, fields(path / "runtime-tactical.csv"))
    check_lcd(path)
    print(MARKER)


if __name__ == "__main__":
    try:
        main(Path(sys.argv[1]))
    except (ValueError, KeyError, OSError) as error:
        raise SystemExit("FAIL: " + str(error)) from error
