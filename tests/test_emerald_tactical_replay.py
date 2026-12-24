"""Mutation tests for the native tactical-menu replay acceptance gate."""
import struct
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

EMERALD = Path(__file__).resolve().parents[1] / "integration/emerald"
sys.path.insert(0, str(EMERALD))
import validate_tactical_replay as tac  # noqa: E402


def pack(menu=0, item=0, cx=0, cy=0):
    return menu | item << 8 | cx << 16 | cy << 24


def budget(move, action, x=5, y=4):
    return move | action << 8 | x << 16 | y << 24


def event(kind, move=0, action=0, roll=0):
    return kind | move << 8 | action << 16 | roll << 24


def good_rows():
    world = 10 | 20 << 16
    moved_world = 9 | 20 << 16
    return {
        "fg-start": {"menu": pack(), "budget": budget(6, 1), "event": 0, "world": world},
        "tactic-move-preview": {"menu": pack(1, 0, 4, 4), "budget": budget(6, 1),
                                "event": event(1), "world": world},
        "tactic-move-cancel": {"menu": pack(), "budget": budget(6, 1),
                               "event": event(4), "world": world},
        "tactic-move-confirm": {"menu": pack(0, 1), "budget": budget(5, 1, 4),
                                "event": event(5, 1), "world": moved_world},
        "fg-moved": {"menu": pack(0, 1), "budget": budget(3, 1, 5), "event": event(5, 1),
                     "world": moved_world},
        "tactic-strike-preview": {"menu": pack(2, 1), "budget": budget(3, 1, 5),
                                  "event": event(3), "world": moved_world},
        "tactic-strike-cancel": {"menu": pack(0, 1), "budget": budget(3, 1, 5),
                                 "event": event(4), "world": moved_world},
        "fg-attack-1": {"menu": pack(0, 3), "budget": budget(3, 0, 5),
                        "event": event(6, 0, 1, 12), "world": moved_world},
    }


def chunk(kind, payload):
    return (struct.pack(">I", len(payload)) + kind + payload
            + struct.pack(">I", zlib.crc32(kind + payload) & 0xffffffff))


def png(hud, board=0, up=False):
    pixel_rows = []
    for y in range(160):
        pixels = bytearray(b"\x20\x20\x20" * 240)
        if tac.HUD_Y <= y < tac.HUD_Y + tac.HUD_H:
            for x in range(tac.HUD_X, tac.HUD_X + tac.HUD_W):
                if (x * 7 + y * 3 + hud) % 5 == 0:
                    pixels[3 * x:3 * x + 3] = bytes((hud * 40 % 256, 200, 90))
        elif board and 52 <= y < 100:
            # A substantial terrain/actor change still cannot satisfy the HUD gate.
            pixels[30:630] = bytes((board, 1, 2)) * 200
        pixel_rows.append(bytes(pixels))
    rows, prior = [], bytes(720)
    for row in pixel_rows:
        if up:
            rows.append(b"\x02" + bytes((a - b) & 255 for a, b in zip(row, prior)))
        else:
            rows.append(b"\x00" + row)
        prior = row
    header = struct.pack(">IIBBBBB", 240, 160, 8, 2, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
            + chunk(b"IDAT", zlib.compress(b"".join(rows))) + chunk(b"IEND", b""))


def gif(frames, size=(240, 160)):
    data = b"GIF89a" + struct.pack("<HHBBB", size[0], size[1], 0x80, 0, 0) + b"\0\0\0\xff\xff\xff"
    for _ in range(frames):
        data += b"\x21\xf9\x04\x00\x05\x00\x00\x00"
        data += b"\x2c" + struct.pack("<HHHHB", 0, 0, 1, 1, 0) + b"\x02\x02\x44\x01\x00"
    return data + b"\x3b"


class TacticalStateTests(unittest.TestCase):
    def reject(self, mutate, message):
        rows = good_rows()
        mutate(rows)
        with self.assertRaisesRegex(ValueError, message):
            tac.check(rows)

    def test_accepts_menu_path(self):
        tac.check(good_rows())

    def test_cancel_must_not_spend_budget(self):
        self.reject(lambda r: r["tactic-move-cancel"].update(budget=budget(5, 1)), "changed resources")

    def test_attack_cancel_must_not_spend_action(self):
        self.reject(lambda r: r["tactic-strike-cancel"].update(budget=budget(3, 0, 5)), "changed resources")

    def test_move_must_spend_tile_not_action(self):
        self.reject(lambda r: r["tactic-move-confirm"].update(budget=budget(5, 0, 4)), "one tile")

    def test_attack_must_spend_action_and_roll(self):
        self.reject(lambda r: r["fg-attack-1"].update(event=event(6, 0, 1, 0)), "d20")

    def test_attack_preview_must_use_attack_item(self):
        self.reject(lambda r: r["tactic-strike-preview"].update(menu=pack(2, 0)), "menu items")

    def test_preview_must_enter_mode(self):
        self.reject(lambda r: r["tactic-move-preview"].update(menu=pack(0, 0, 4, 4)), "native mode")


class TacticalLcdTests(unittest.TestCase):
    def test_hud_difference_counts_changes_only_in_overlay(self):
        a, b = tac.decode_rgb(png(1)), tac.decode_rgb(png(2))
        self.assertGreaterEqual(tac.hud_difference(a, b), tac.MIN_HUD_PIXELS)
        self.assertEqual(tac.hud_difference(a, a), 0)

    def test_decoder_unfilters_up_rows(self):
        self.assertEqual(tac.decode_rgb(png(3, up=True)), tac.decode_rgb(png(3)))

    def test_gif_requires_distinct_frames(self):
        self.assertEqual(tac.gif_frame_count(gif(7)), 7)
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            (path / tac.GIF_NAME).write_bytes(gif(2))
            with self.assertRaisesRegex(ValueError, "too few"):
                tac.check_gif(path)
            (path / tac.GIF_NAME).write_bytes(gif(tac.MIN_GIF_FRAMES))
            tac.check_gif(path)

    def test_gif_rejects_wrong_size_and_truncation(self):
        with self.assertRaisesRegex(ValueError, "240x160"):
            tac.gif_frame_count(gif(7, (120, 80)))
        with self.assertRaisesRegex(ValueError, "truncated"):
            tac.gif_frame_count(gif(7)[:-6])

    def test_identical_hud_frames_are_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            names = ("30-fighter-goblin-encounter.png", "30a-fighter-goblin-move-preview.png",
                     "30c-fighter-goblin-cancel.png", "30d-fighter-goblin-target.png",
                     "31-fighter-goblin-action.png")
            for index, name in enumerate(names):
                (path / name).write_bytes(png(index + 1))
            tac.check_lcd(path)
            # Different digest but identical overlay: only the board changed.
            (path / names[1]).write_bytes(png(1, board=9))
            (path / names[0]).write_bytes(png(1))
            with self.assertRaisesRegex(ValueError, "visibly change"):
                tac.check_lcd(path)


class HudSourceTests(unittest.TestCase):
    def test_goblin_hud_uses_menu_not_debug_legend(self):
        source = (EMERALD / "pokednd_hud.c").read_text(encoding="utf-8")
        for legacy in ("START:ATTACK", "PAD:MOVE", "sTxtFgControls", "sTxtFgExtra"):
            self.assertNotIn(legacy, source)
        for label in ('"Action"', '"Bonus"', '"Move"', '"Items"', '"Inspect"',
                      '"End Turn"', '"Attack"', '"Dash"', '"Second Wind"', '" R"'):
            self.assertIn(label, source)
        self.assertIn("AppendNumber(line, u->reaction)", source)
        self.assertIn("TurnRibbon(b, ui)", source)
        # Rocket controls are preserved.
        self.assertIn("A:DEPLOY START:HIT B:END", source)


if __name__ == "__main__":
    unittest.main()
