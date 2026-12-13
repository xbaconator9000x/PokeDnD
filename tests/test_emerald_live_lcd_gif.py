"""Ensure a recorded LCD GIF retains actual color values and sampled timing."""
import importlib.util
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

try:
    import PIL
except ImportError:
    PIL = None


@unittest.skipIf(PIL is None, "Pillow is required for native GIF capture")
class NativeLcdGifTests(unittest.TestCase):
    def setUp(self):
        script = Path(__file__).resolve().parents[1] / "integration/emerald/encode_live_lcd_gif.py"
        spec = importlib.util.spec_from_file_location("live_gif", script)
        self.gif = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.gif)
        scratch = TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.output = Path(scratch.name) / "native.gif"

    def test_preserves_color_and_dwell_of_a_continuous_clip(self):
        first = bytes((32, 17, 0)) * (240 * 160)
        second = bytes((32, 18, 0)) * (240 * 160)
        third = bytes((31, 18, 0)) * (240 * 160)
        self.assertEqual(self.gif.encode([first] * 4 + [second] * 7 + [third] * 3,
                                         self.output), (14, 3))
        with self.gif.Image.open(self.output) as decoded:
            for index, (expected, delay) in enumerate(zip(
                    (first, second, third), (330, 590, 250))):
                decoded.seek(index)
                self.assertEqual(decoded.convert("RGB").tobytes(), expected)
                self.assertEqual(decoded.info["duration"], delay)

    def test_fails_closed_on_a_frame_requiring_quantization(self):
        self.output.write_text("stale")
        colors = bytes(n for i in range(257) for n in (i % 256, i // 256, 0))
        frame = (colors * (240 * 160 // 257 + 1))[:self.gif.FRAME_BYTES]
        with self.assertRaisesRegex(ValueError, "cannot be represented exactly"):
            self.gif.encode([frame] * 12, self.output)
        self.assertFalse(self.output.exists())

    def test_rejects_static_recordings(self):
        with self.assertRaisesRegex(ValueError, "static"):
            self.gif.encode([bytes(self.gif.FRAME_BYTES)] * 60, self.output)
        self.assertFalse(self.output.exists())


if __name__ == "__main__":
    unittest.main()
