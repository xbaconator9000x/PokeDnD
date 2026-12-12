"""Mutation tests for the native Pokemon-free Fighter vs Goblin acceptance gate."""
import csv
import hashlib
import importlib.util
import struct
import tempfile
import unittest
import zlib
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
EMERALD = ROOT / "integration/emerald"
spec = importlib.util.spec_from_file_location("validate_fighter_goblin", EMERALD / "validate_fighter_goblin.py")
fg = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fg)
apply_spec = importlib.util.spec_from_file_location("apply_fg", EMERALD / "apply.py")
apply = importlib.util.module_from_spec(apply_spec)
apply_spec.loader.exec_module(apply)


def png_chunk(kind, payload):
    return (struct.pack(">I", len(payload)) + kind + payload
            + struct.pack(">I", zlib.crc32(kind + payload) & 0xffffffff))


def png_frame(index):
    scanlines = (b"\x00" + bytes((index, 0, 0)) * 240) * 160
    ihdr = struct.pack(">IIBBBBB", 240, 160, 8, 2, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", ihdr)
            + png_chunk(b"IDAT", zlib.compress(scanlines)) + png_chunk(b"IEND", b""))


PROBE = dict.fromkeys(fg.PROBE_COLUMNS[1:], 0)
FG = dict.fromkeys(fg.FG_COLUMNS[1:], 0)
LABELS = ("fg-baseline", "fg-start", "fg-moved", "fg-attack-1", "fg-confirmed", "fg-resumed-right")


def good_rows():
    probe, rows = [], []
    for label in LABELS:
        p = dict(PROBE, label=label)
        f = dict(FG, label=label)
        if label != "fg-baseline":
            p.update(trigger_count=1, natural_encounter_count=1, last_natural_local_id=6,
                     diagnostic_state=1, milestones=1)
            f.update(state=1, human_role=0, enemy_role=2, pokemon_id=0xFFFFFFFF, unit_count=2,
                     human_tag=fg.charmap_tag("FIGHTER"), enemy_tag=fg.charmap_tag("GOBLIN"))
        if label in LABELS[2:]:
            f.update(state=2, steps=1)
        if label in LABELS[3:]:
            f.update(state=4, steps=1, attacks=1, completions=1)
            p.update(last_outcome=1, last_enemy_hp=0, last_human_hp=20, impact_starts=1)
        if label in LABELS[4:]:
            f.update(state=5)
            p.update(diagnostic_state=5, milestones=17, outcome_acks=1, natural_cleanup_status=1)
        if label == LABELS[5]:
            p.update(post_cancel_moves=1)
        probe.append(p)
        rows.append(f)
    return probe, rows


class FighterGoblinStateTests(unittest.TestCase):
    def check(self, mutate, message):
        probe, rows = good_rows()
        mutate(probe, rows)
        with self.assertRaisesRegex(ValueError, message):
            fg.validate_state(probe, rows)

    def test_accepts_complete_live_trace(self):
        self.assertEqual(fg.validate_state(*good_rows()), "fg-resumed-right")

    def test_rejects_pokemon_present(self):
        self.check(lambda p, f: f[2].update(pokemon_id=0), "exactly one human")

    def test_rejects_extra_unit(self):
        self.check(lambda p, f: f[3].update(unit_count=3), "exactly one human")

    def test_rejects_unnamed_actors(self):
        self.check(lambda p, f: f[1].update(enemy_tag=fg.charmap_tag("ROCK")), "Fighter and Goblin")

    def test_rejects_wrong_npc(self):
        self.check(lambda p, f: p[1].update(last_natural_local_id=5), "authored Goblin")

    def test_rejects_no_directional_movement(self):
        self.check(lambda p, f: f[2].update(steps=0), "move the Fighter")

    def test_rejects_no_attack(self):
        self.check(lambda p, f: f[3].update(attacks=0), "legal Fighter attack")

    def test_rejects_incomplete_battle(self):
        self.check(lambda p, f: p[3].update(last_outcome=0), "victory")

    def test_rejects_defeat(self):
        self.check(lambda p, f: p[3].update(last_outcome=2), "victory")

    def test_rejects_living_goblin(self):
        self.check(lambda p, f: p[3].update(last_enemy_hp=1), "victory")

    def test_rejects_no_return_movement(self):
        self.check(lambda p, f: p[5].update(post_cancel_moves=0), "after return")

    def test_rejects_no_cleanup(self):
        self.check(lambda p, f: p[4].update(natural_cleanup_status=0), "release the Goblin")

    def test_rejects_pokemon_milestone(self):
        self.check(lambda p, f: p[3].update(milestones=33), "Pokemon action")

    def test_rejects_preexisting_encounter(self):
        self.check(lambda p, f: f[0].update(state=1), "before the facing-A")

    def test_rejects_missing_attack_sample(self):
        probe, rows = good_rows()
        del probe[3], rows[3]
        with self.assertRaisesRegex(ValueError, "attack"):
            fg.validate_state(probe, rows)


class FighterGoblinEvidenceTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        probe, rows = good_rows()
        for name, columns, data in (("runtime-probe.csv", fg.PROBE_COLUMNS, probe),
                                    ("runtime-fighter-goblin.csv", fg.FG_COLUMNS, rows)):
            with (self.root / name).open("w", newline="") as stream:
                writer = csv.writer(stream)
                writer.writerow(columns)
                writer.writerows([[row[c] for c in columns] for row in data])
        self.write_lcd(["05-fighter-goblin-facing.png", "30-fighter-goblin-encounter.png",
                        "31-fighter-goblin-action.png", "32-fighter-goblin-returned-right.png"],
                       [1, 2, 3, 4])
        resources = SimpleNamespace(verify_verdict=lambda directory: {})
        real = fg._load_module
        patcher = mock.patch.object(
            fg, "_load_module",
            lambda name: resources if name == "validate_runtime_resources" else real(name))
        patcher.start()
        self.addCleanup(patcher.stop)

    def write_lcd(self, names, frames):
        with (self.root / "lcd-fighter-goblin-manifest.csv").open("w", newline="") as stream:
            writer = csv.writer(stream)
            writer.writerow(("capture", "colors", "sha256"))
            for name, frame in zip(names, frames):
                data = png_frame(frame)
                (self.root / name).write_bytes(data)
                writer.writerow((name, 12, hashlib.sha256(data).hexdigest()))

    def test_marker_only_after_all_evidence(self):
        self.assertEqual(fg.validate(self.root),
                         "PASS: native Pokemon-free Fighter vs Goblin LCD and return")

    def test_main_prints_exact_marker(self):
        with mock.patch("builtins.print") as printed:
            fg.main([str(self.root)])
        printed.assert_called_once_with("PASS: native Pokemon-free Fighter vs Goblin LCD and return")

    def test_identical_lcd_frames_fail_closed(self):
        self.write_lcd(["05-fighter-goblin-facing.png", "30-fighter-goblin-encounter.png",
                        "31-fighter-goblin-action.png", "32-fighter-goblin-returned-right.png"],
                       [1, 2, 2, 4])
        with self.assertRaises(SystemExit) as raised:
            fg.main([str(self.root)])
        self.assertTrue(str(raised.exception).startswith("FAIL:"))
        self.assertFalse((self.root / "fighter-goblin-verdict.txt").exists())

    def test_missing_lcd_manifest_fails_closed(self):
        (self.root / "lcd-fighter-goblin-manifest.csv").unlink()
        with self.assertRaises(SystemExit):
            fg.main([str(self.root)])

    def test_tampered_png_fails_closed(self):
        (self.root / "31-fighter-goblin-action.png").write_bytes(png_frame(9))
        with self.assertRaises(SystemExit):
            fg.main([str(self.root)])

    def test_host_only_evidence_without_samples_fails(self):
        (self.root / "runtime-fighter-goblin.csv").write_text(",".join(fg.FG_COLUMNS) + "\n")
        with self.assertRaises(SystemExit):
            fg.main([str(self.root)])


class FighterGoblinBuildTests(unittest.TestCase):
    def objects(self):
        return [{"x": i, "y": 1} for i in range(4)] + [
            {"x": 10, "y": 13, "graphics_id": "OBJ_EVENT_GFX_ROCKET_M"}]

    def doc(self, **extra):
        data = {"id": "MAP_OLDALE_TOWN", "object_events": self.objects(),
                "warp_events": [], "coord_events": [], "bg_events": []}
        data.update(extra)
        return __import__("json").dumps(data)

    def test_goblin_becomes_local_id_six_after_rocket(self):
        data = __import__("json").loads(apply.authored_fighter_goblin_map(self.doc()))
        self.assertEqual(len(data["object_events"]), 6)
        self.assertEqual(data["object_events"][4]["graphics_id"], "OBJ_EVENT_GFX_ROCKET_M")
        goblin = data["object_events"][5]
        self.assertEqual((goblin["x"], goblin["y"]), (10, 11))
        self.assertEqual(goblin["graphics_id"], "OBJ_EVENT_GFX_BUG_CATCHER")

    def test_conflicting_event_rejected(self):
        with self.assertRaisesRegex(RuntimeError, "conflicts"):
            apply.authored_fighter_goblin_map(self.doc(bg_events=[{"x": 10, "y": 11}]))

    def test_requires_rocket_first(self):
        data = __import__("json").loads(self.doc())
        data["object_events"].pop()
        with self.assertRaisesRegex(RuntimeError, "Rocket"):
            apply.authored_fighter_goblin_map(__import__("json").dumps(data))

    def test_native_workflow_runs_separate_fighter_goblin_and_validates_it(self):
        text = (ROOT / ".github/workflows/emerald-field-replay.yml").read_text()
        self.assertIn('ci_field_replay.sh "$ROM" evidence/fighter-goblin fighter-goblin', text)
        self.assertIn('test "$fighter_goblin_status" = 0', text)
        self.assertIn('validate_fighter_goblin.py evidence/fighter-goblin', text)
        self.assertIn('validate_tactical_replay.py evidence/fighter-goblin', text)
        self.assertNotIn(fg.MARKER, text)

    def test_replay_script_uses_real_inputs_and_validator(self):
        script = (EMERALD / "ci_field_replay.sh").read_text()
        block = script.split('if [ "${3:-debug}" = "fighter-goblin" ]; then', 1)[1].split(
            'if [ "${3:-debug}" = "natural" ]; then', 1)[0]
        for text in ("key Up", "key x", "key Left", "key Right", "key z",
                     "sample tactic-move-cancel", "sample tactic-strike-cancel",
                     "snap 30-fighter-goblin-encounter", "snap 31-fighter-goblin-action",
                     "validate_fighter_goblin.py", "validate_tactical_replay.py", "validate_runtime_resources.py"):
            self.assertIn(text, block)
        self.assertNotIn("key x; key x", block)
        self.assertIn("key x\n    sleep 0.20\n    key x", block)
        self.assertIn("native Fighter Attack confirmation not received", block)
        self.assertNotIn("PASS: native Pokemon-free", script)


if __name__ == "__main__":
    unittest.main()
