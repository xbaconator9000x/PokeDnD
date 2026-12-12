#!/usr/bin/env python3
"""Fail-closed acceptance for the native Pokemon-free Fighter vs Goblin replay.

Authoritative only for evidence produced by ci_field_replay.sh in
fighter-goblin mode: live mGBA EWRAM samples taken after real key presses,
plus persisted LCD captures. The marker is printed only after every check.
"""
import csv
import hashlib
import importlib.util
import re
import sys
from pathlib import Path

MARKER = "PASS: native Pokemon-free Fighter vs Goblin LCD and return"
GOBLIN_LOCAL_ID = 6
NO_POKEMON = 0xFFFFFFFF
HUMAN_ROLE, ENEMY_ROLE = 0, 2
# Emerald charmap: capital letters start at 0xBB.
POKEMON_MILESTONES = 2 | 32 | 64 | 128

PROBE_COLUMNS = (
    "label", "trigger_count", "start_failure", "milestones",
    "diagnostic_state", "post_cancel_moves", "last_outcome", "last_human_hp",
    "last_enemy_hp", "outcome_acks", "impact_starts", "impact_frames",
    "natural_encounter_count", "last_natural_local_id", "natural_cleanup_status",
)
FG_COLUMNS = (
    "label", "state", "human_role", "enemy_role", "pokemon_id", "unit_count",
    "human_tag", "enemy_tag", "steps", "attacks", "enemy_attacks", "completions",
)
LCD_PREFIX = ("05-fighter-goblin-facing.png", "30-fighter-goblin-encounter.png",
              "31-fighter-goblin-action.png")
HEX = re.compile(r"[0-9a-f]{64}\Z")


def _load_module(name):
    path = Path(__file__).with_name(name + ".py")
    spec = importlib.util.spec_from_file_location(name + "_fg", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def _load_png_verifier():
    return _load_module("validate_native_lcd").verify_png


def charmap_tag(text):
    data = bytes(0xBB + ord(c) - ord("A") for c in text[:4])
    return int.from_bytes(data, "little")


def read_rows(path, columns):
    with path.open(newline="", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames is None or not set(columns) <= set(reader.fieldnames):
            raise ValueError("missing columns in " + path.name)
        rows = []
        for raw in reader:
            row = {"label": raw["label"]}
            for column in columns[1:]:
                try:
                    value = int(raw[column], 0)
                except (TypeError, ValueError) as error:
                    raise ValueError("invalid " + column + " in " + path.name) from error
                if not 0 <= value <= 0xFFFFFFFF:
                    raise ValueError("out-of-range " + column + " in " + path.name)
                row[column] = value
            rows.append(row)
    if not rows:
        raise ValueError("no live samples in " + path.name)
    return rows


def validate_state(probe_rows, fg_rows):
    probe_rows = [r for r in probe_rows if not r["label"].startswith("tactic-")]
    fg_rows = [r for r in fg_rows if not r["label"].startswith("tactic-")]
    labels = [r["label"] for r in probe_rows]
    if labels != [r["label"] for r in fg_rows] or len(set(labels)) != len(labels):
        raise ValueError("probe and Fighter/Goblin sample labels differ or repeat")
    probe = dict(zip(labels, probe_rows))
    fg = dict(zip(labels, fg_rows))
    attacks = [l for l in labels if l.startswith("fg-attack-")]
    if attacks != ["fg-attack-%d" % i for i in range(1, len(attacks) + 1)] or not attacks:
        raise ValueError("missing or noncontiguous input-driven attack samples")
    resumed = [l for l in labels if l.startswith("fg-resumed-")]
    if not resumed or not all(re.fullmatch(r"fg-resumed-(right|left|up|down)", l)
                              for l in resumed) or len(set(resumed)) != len(resumed):
        raise ValueError("missing native field-resumption samples")
    expected = ["fg-baseline", "fg-start", "fg-moved", *attacks, "fg-confirmed", *resumed]
    if labels != expected:
        raise ValueError("native Fighter vs Goblin samples missing or out of order")
    # Earlier attempts may have been blocked by scenery; only the last moved.
    if any(probe[l]["post_cancel_moves"] for l in resumed[:-1]):
        raise ValueError("movement was observed before the final resumption sample")

    base, start, moved = probe["fg-baseline"], probe["fg-start"], probe["fg-moved"]
    if (fg["fg-baseline"]["state"] or fg["fg-baseline"]["steps"] or
            fg["fg-baseline"]["attacks"] or base["trigger_count"] or
            base["natural_encounter_count"] or base["diagnostic_state"]):
        raise ValueError("encounter state existed before the facing-A input")

    # Actual enter-battle admission through the authored NPC and facing-A.
    if (start["trigger_count"] != 1 or start["natural_encounter_count"] != 1 or
            start["last_natural_local_id"] != GOBLIN_LOCAL_ID or
            start["start_failure"] or start["diagnostic_state"] != 1 or
            start["last_outcome"] != 0 or not start["milestones"] & 1):
        raise ValueError("facing-A did not enter the authored Goblin encounter")
    s = fg["fg-start"]
    if s["state"] != 1 or s["steps"] or s["attacks"] or s["completions"]:
        raise ValueError("encounter did not start in a clean entered state")

    # Named actors and no active Pokemon, read from the live adapter.
    for label in labels[1:]:
        row = fg[label]
        if (row["human_role"] != HUMAN_ROLE or row["enemy_role"] != ENEMY_ROLE or
                row["pokemon_id"] != NO_POKEMON or row["unit_count"] != 2):
            raise ValueError("encounter is not exactly one human and one enemy: " + label)
        if (row["human_tag"] != charmap_tag("FIGHTER") or
                row["enemy_tag"] != charmap_tag("GOBLIN")):
            raise ValueError("HUD actor names are not Fighter and Goblin: " + label)
        if probe[label]["milestones"] & POKEMON_MILESTONES:
            raise ValueError("a Pokemon action was recorded: " + label)
        if probe[label]["start_failure"] or probe[label]["trigger_count"] != 1:
            raise ValueError("admission failure or extra encounter: " + label)

    # Directional input moved the Fighter through the core, with no outcome yet.
    m = fg["fg-moved"]
    if (m["steps"] < 1 or m["state"] < 2 or moved["last_outcome"] != 0 or
            moved["outcome_acks"] or moved["post_cancel_moves"]):
        raise ValueError("directional input did not move the Fighter in combat")

    previous = m
    for label in attacks:
        row = fg[label]
        if (row["steps"] < previous["steps"] or row["attacks"] < previous["attacks"] or
                row["enemy_attacks"] < previous["enemy_attacks"] or
                probe[label]["outcome_acks"] or probe[label]["post_cancel_moves"]):
            raise ValueError("combat counters regressed or returned early: " + label)
        previous = row
    first = fg[attacks[0]]
    if first["attacks"] < 1 or first["state"] < 3:
        raise ValueError("first combat sample lacks a legal Fighter attack")
    for label in attacks[:-1]:
        if probe[label]["last_outcome"] != 0 or fg[label]["completions"]:
            raise ValueError("battle resolved before its final attack sample")
    final = probe[attacks[-1]]
    done = fg[attacks[-1]]
    if (final["last_outcome"] != 1 or final["last_enemy_hp"] != 0 or
            final["last_human_hp"] < 1 or done["state"] != 4 or
            done["completions"] != 1 or final["impact_starts"] < 1):
        raise ValueError("Fighter victory over Goblin not completed in the live battle")

    confirmed = probe["fg-confirmed"]
    if (fg["fg-confirmed"]["state"] != 5 or confirmed["diagnostic_state"] != 5 or
            confirmed["outcome_acks"] != 1 or not confirmed["milestones"] & 16 or
            confirmed["last_outcome"] != 1 or confirmed["natural_cleanup_status"] != 1 or
            confirmed["post_cancel_moves"]):
        raise ValueError("completed battle did not clean up and release the Goblin NPC")

    back = probe[resumed[-1]]
    if (fg[resumed[-1]]["state"] != 5 or back["post_cancel_moves"] < 1 or
            back["outcome_acks"] != 1 or back["last_outcome"] != 1):
        raise ValueError("native map movement was not observed after return")
    return resumed[-1]


def validate_lcd(directory, direction):
    verify_png = _load_png_verifier()
    with (directory / "lcd-fighter-goblin-manifest.csv").open(newline="", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != ["capture", "colors", "sha256"]:
            raise ValueError("invalid Fighter/Goblin LCD manifest schema")
        rows = list(reader)
    names = [*LCD_PREFIX, "32-fighter-goblin-returned-%s.png" % direction]
    if [row["capture"] for row in rows] != names:
        raise ValueError("LCD captures missing or out of order")
    digests = []
    for row in rows:
        if None in row or not row["colors"].isascii() or not row["colors"].isdecimal():
            raise ValueError("malformed LCD manifest row")
        if not 8 <= int(row["colors"]) <= 38400 or not HEX.fullmatch(row["sha256"]):
            raise ValueError("blank or invalid LCD manifest entry")
        data = (directory / row["capture"]).read_bytes()
        verify_png(data)
        digest = hashlib.sha256(data).hexdigest()
        if digest != row["sha256"]:
            raise ValueError("LCD frame digest mismatch")
        digests.append(digest)
    if len(set(digests)) != len(digests):
        raise ValueError("LCD frames did not change across the encounter")


def validate(directory):
    directory = Path(directory)
    _load_module("validate_runtime_resources").verify_verdict(directory)
    probe_rows = read_rows(directory / "runtime-probe.csv", PROBE_COLUMNS)
    fg_rows = read_rows(directory / "runtime-fighter-goblin.csv", FG_COLUMNS)
    direction = validate_state(probe_rows, fg_rows)[len("fg-resumed-"):]
    validate_lcd(directory, direction)
    return MARKER


def main(argv):
    if len(argv) != 1:
        raise SystemExit("usage: validate_fighter_goblin.py EVIDENCE_DIR")
    directory = Path(argv[0])
    verdict_path = directory / "fighter-goblin-verdict.txt"
    verdict_path.unlink(missing_ok=True)
    try:
        verdict = validate(directory)
    except (OSError, ValueError) as error:
        raise SystemExit("FAIL: native Fighter vs Goblin evidence: " + str(error))
    verdict_path.write_text(verdict + "\n", encoding="utf-8")
    print(verdict)


if __name__ == "__main__":
    main(sys.argv[1:])
