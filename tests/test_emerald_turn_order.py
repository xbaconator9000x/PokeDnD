"""Mutation tests for the native Fighter/Goblin turn-order acceptance gate."""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

EMERALD = Path(__file__).resolve().parents[1] / "integration/emerald"
sys.path.insert(0, str(EMERALD))
import validate_turn_order as turn  # noqa: E402


def order(active, nxt, rnd, slots=2):
    return active | nxt << 8 | rnd << 16 | slots << 24


def counts(begun, acted, regained, draws=None):
    return begun | acted << 8 | regained << 16 | (begun if draws is None else draws) << 24


def budget(move, action, bonus, speed=6):
    return move | action << 8 | bonus << 16 | speed << 24


def ui(page):
    return page


def good():
    fresh = budget(6, 1, 1)
    rows = {
        "tactic-turn-before": dict(order=order(0, 2, 1), counts=counts(0, 0, 0), budget=budget(3, 0, 1),
                                   rollover=0, ui=ui(0)),
        "tactic-turn-goblin": dict(order=order(2, 0, 1), counts=counts(1, 0, 0), budget=budget(3, 0, 1),
                                   rollover=0, ui=ui(0)),
        "tactic-turn-fighter": dict(order=order(0, 2, 2), counts=counts(1, 1, 1), budget=fresh,
                                    rollover=fresh, ui=ui(0)),
        "tactic-turn-command": dict(order=order(0, 2, 2), counts=counts(1, 1, 1), budget=fresh,
                                    rollover=fresh, ui=ui(1)),
        "tactic-turn-back": dict(order=order(0, 2, 2), counts=counts(1, 1, 1), budget=fresh,
                                 rollover=fresh, ui=ui(0)),
    }
    tactical = {k: dict(budget=v["budget"]) for k, v in rows.items()}
    return rows, tactical


class TurnOrderTests(unittest.TestCase):
    def reject(self, mutate, message):
        rows, tactical = good()
        mutate(rows, tactical)
        with self.assertRaisesRegex(ValueError, message):
            turn.check(rows, tactical)

    def test_accepts_scheduler_round_trip(self):
        turn.check(*good())

    def test_accepts_round_wrap_at_goblin_with_goblin_first(self):
        rows, tactical = good()
        rows["tactic-turn-goblin"].update(order=order(2, 0, 2))
        turn.check(rows, tactical)

    def test_rejects_round_not_advancing(self):
        def mutate(r, t):
            for label in ("tactic-turn-fighter", "tactic-turn-command", "tactic-turn-back"):
                r[label].update(order=order(0, 2, 1))
        self.reject(mutate, "exactly one round")

    def test_rejects_goblin_turn_without_a_draw(self):
        self.reject(lambda r, t: r["tactic-turn-goblin"].update(counts=counts(1, 0, 0, 0)),
                    "exactly once")

    def test_initial_goblin_turn_must_complete_before_first_menu(self):
        fresh = budget(6, 1, 1)
        opening = dict(order=order(2, 0, 1), counts=counts(1, 0, 0))
        ready = dict(order=order(0, 2, 1), counts=counts(1, 1, 1),
                     ui=ui(0), budget=fresh, rollover=fresh)
        rows = {"tactic-turn-opening": opening, "fg-start": ready}
        turn.check_opening(rows)
        ready["counts"] = opening["counts"]
        with self.assertRaisesRegex(ValueError, "opening Goblin turn"):
            turn.check_opening(rows)

    def test_goblin_must_be_active_and_next_is_fighter(self):
        self.reject(lambda r, t: r["tactic-turn-goblin"].update(order=order(0, 2, 1)), "exactly once")

    def test_goblin_must_begin_exactly_once(self):
        self.reject(lambda r, t: r["tactic-turn-goblin"].update(counts=counts(2, 0, 0)), "exactly once")

    def test_goblin_must_act_exactly_once(self):
        self.reject(lambda r, t: r["tactic-turn-fighter"].update(counts=counts(1, 2, 1)), "exactly once")

    def test_resources_must_refresh(self):
        def mutate(r, t):
            stale = budget(3, 0, 1)
            r["tactic-turn-fighter"].update(budget=stale, rollover=stale)
        self.reject(mutate, "refreshed")

    def test_rollover_must_match_live_budget(self):
        self.reject(lambda r, t: r["tactic-turn-fighter"].update(rollover=budget(6, 1, 0)), "refreshed")

    def test_before_must_have_spent_resources(self):
        self.reject(lambda r, t: r["tactic-turn-before"].update(budget=budget(6, 1, 1)), "spent")

    def test_command_must_open_native_page(self):
        self.reject(lambda r, t: r["tactic-turn-command"].update(ui=ui(0)), "native command")

    def test_cancel_must_not_spend(self):
        self.reject(lambda r, t: r["tactic-turn-back"].update(budget=budget(5, 1, 1)), "cancelling")

    def test_missing_sample_is_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "t.csv"
            path.write_text("label,order,counts,budget,rollover,ui\ntactic-turn-before,1,1,1,1,1\n")
            with self.assertRaisesRegex(ValueError, "missing"):
                turn.turn_rows(path)


class ScriptTests(unittest.TestCase):
    def test_native_movement_budget_uses_core_tiles_without_reconverting(self):
        hud = (EMERALD / "pokednd_hud.c").read_text(encoding="utf-8")
        adapter = (EMERALD / "pokednd_overworld.c").read_text(encoding="utf-8")
        self.assertIn("AppendNumber(line, target->speed);", hud)
        self.assertIn("AppendNumber(line, actor->speed);", hud)
        self.assertIn("((u32)u->speed << 24)", adapter)
        self.assertNotIn("d20_speed_tiles(", hud)
        self.assertNotIn("d20_speed_tiles(u->speed)", adapter)

    def test_readiness_gives_guest_frames_before_stopping_for_gdb(self):
        script = (EMERALD / "ci_field_replay.sh").read_text(encoding="utf-8")
        helper = script[script.index("  fg_wait_for_fighter() {"):]
        helper = helper[:helper.index("\n  }") + len("\n  }")]
        # Hosted failure 49034903013 remained on this Goblin witness for
        # all eight polls. A sample pauses GBA time even though wall time
        # continues. Permit a real settled Fighter witness only after one
        # uninterrupted interval longer than the 150-frame phase.
        harness = r"""
set -eu
OUT="$1"
expected="$2"
guest_interval=0
sleep() { guest_interval="$1"; }
sample() {
    label="$1"
    if awk -v elapsed="$guest_interval" 'BEGIN {exit !(elapsed >= 3.0)}'; then
        if [ "$expected" = ready ]; then
            # The matching live Fighter row: Human, next Goblin, page/mode idle.
            active=33620480
            ui=512
        elif [ "$expected" = preview ]; then
            # Ownership alone must not count while the Move preview is open.
            active=33620480
            ui=16777728
        else
            active=33619970
            ui=512
        fi
    else
        active=33619970
        ui=512
    fi
    guest_interval=0
    printf 'label,order,ui\n%s,%s,%s\n' "$label" "$active" "$ui" > "$OUT/runtime-turnorder.csv"
    printf '%s,%s,%s\n' "$label" "$active" "$ui" >> "$OUT/polls"
}
"""
        for scenario in ("ready", "goblin", "preview"):
            with self.subTest(scenario=scenario), tempfile.TemporaryDirectory() as tmp:
                result = subprocess.run(
                    ["bash", "-c", harness + helper + "\nfg_wait_for_fighter opening\n",
                     "probe-test", tmp, scenario], capture_output=True, text=True, check=False
                )
                polls = (Path(tmp) / "polls").read_text().splitlines()
                if scenario == "ready":
                    self.assertEqual(result.returncode, 0, result.stderr)
                    self.assertEqual(polls, ["tactic-wait-opening-1,33620480,512"])
                else:
                    self.assertEqual(result.returncode, 1, result.stderr)
                    self.assertEqual(len(polls), 8)
                    self.assertIn("command menu did not become ready", result.stderr)

    def test_replay_runs_validator_with_physical_input(self):
        script = (EMERALD / "ci_field_replay.sh").read_text(encoding="utf-8")
        for needle in ("sample tactic-turn-goblin", "sample tactic-turn-fighter",
                       "sample tactic-turn-opening", "fg_wait_for_fighter opening",
                       "fg_wait_for_fighter rollover", "validate_turn_order.py",
                       "lcd-turn-order-manifest.csv"):
            self.assertIn(needle, script)


if __name__ == "__main__":
    unittest.main()
