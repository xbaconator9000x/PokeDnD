"""Mutation tests for the native Fighter/Goblin turn-order acceptance gate."""
import sys
import unittest
from pathlib import Path

EMERALD = Path(__file__).resolve().parents[1] / "integration/emerald"
sys.path.insert(0, str(EMERALD))
import validate_turn_order as turn  # noqa: E402


def order(active, nxt, rnd, slots=2):
    return active | nxt << 8 | rnd << 16 | slots << 24


def counts(begun, acted, regained):
    return begun | acted << 8 | regained << 16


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
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "t.csv"
            path.write_text("label,order,counts,budget,rollover,ui\ntactic-turn-before,1,1,1,1,1\n")
            with self.assertRaisesRegex(ValueError, "missing"):
                turn.turn_rows(path)


class ScriptTests(unittest.TestCase):
    def test_replay_runs_validator_with_physical_input(self):
        script = (EMERALD / "ci_field_replay.sh").read_text(encoding="utf-8")
        for needle in ("sample tactic-turn-goblin", "sample tactic-turn-fighter",
                       "validate_turn_order.py", "lcd-turn-order-manifest.csv"):
            self.assertIn(needle, script)


if __name__ == "__main__":
    unittest.main()
