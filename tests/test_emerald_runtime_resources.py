import importlib.util
from pathlib import Path
import tempfile
import unittest

spec = importlib.util.spec_from_file_location("resources", Path(__file__).resolve().parents[1] / "integration/emerald/validate_runtime_resources.py")
resources = importlib.util.module_from_spec(spec)
spec.loader.exec_module(resources)


class ResourceTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.write("runtime-probe.csv", "label,trigger_count,start_failure,milestones,diagnostic_state,post_cancel_moves,last_outcome,last_human_hp,last_enemy_hp,outcome_acks,impact_starts,impact_frames,dash_count,last_dash_movement,natural_encounter_count,last_natural_local_id,natural_cleanup_status,replay_fixture_status,replay_fixture_lock_count,replay_natural_lock_count,replay_fixture_attempt_count\na,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0\nb,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0\n")
        self.write("runtime-oam.csv", "label,enabled_oam_entries,display_mode,obj_enabled\na,12,0,1\nb,40,0,1\n")
        self.write("runtime-stack.csv", "label,sp,bytes_above_iwram_base\na,50364412,32764\nb,50364408,32760\n")
        self.write("runtime-heap.csv", "label,current,peak,failures,capacity,epoch\na,200,300,0,1000,1\nb,100,400,0,1000,1\n")
        self.write("runtime-stack-samples.csv", "label,low,top,peak,samples,invalid\na,50362432,50363968,256,1,0\nb,50362432,50363968,512,2,0\n")
        self.write("runtime-video.csv", "label,dispcnt,dispstat,vcount,bg0cnt,bg1cnt,bg2cnt,bg3cnt\na,4352,0,12,7168,0,0,0\nb,4352,1,170,7168,0,0,0\n")

    def write(self, name, contents):
        (self.root / name).write_text(contents)

    def test_persisted_verdict_revalidation(self):
        resources.main([str(self.root)])
        report = resources.verify_verdict(self.root)
        self.assertEqual(report["vblank_acceptance"], "not_measured")
        heap = self.root / "runtime-heap.csv"
        heap.write_text(heap.read_text().replace("b,100,400", "b,100,401"))
        with self.assertRaisesRegex(ValueError, "stale or modified"):
            resources.verify_verdict(self.root)

    def test_verdict_rejects_missing_evidence_and_tampered_budget(self):
        import json
        resources.main([str(self.root)])
        path = self.root / "runtime-resource-verdict.json"
        report = json.loads(path.read_text())
        report["heap_peak_bytes"] = 0
        path.write_text(json.dumps(report))
        with self.assertRaisesRegex(ValueError, "inconsistent resource verdict"):
            resources.verify_verdict(self.root)
        resources.main([str(self.root)])
        (self.root / "runtime-stack-samples.csv").unlink()
        with self.assertRaises(FileNotFoundError):
            resources.verify_verdict(self.root)

    def test_verdict_rejects_forged_measurement_status(self):
        import json
        resources.main([str(self.root)])
        path = self.root / "runtime-resource-verdict.json"
        report = json.loads(path.read_text())
        report["stack_acceptance"] = "full_high_water"
        path.write_text(json.dumps(report))
        with self.assertRaisesRegex(ValueError, "stack measurement status"):
            resources.verify_verdict(self.root)

    def test_verdict_binds_exact_replay_evidence(self):
        import hashlib
        import json
        original = self.root / "runtime-heap.csv"
        resources.main([str(self.root)])
        verdict = json.loads((self.root / "runtime-resource-verdict.json").read_text())
        expected = {
            "runtime-probe.csv", "runtime-oam.csv", "runtime-stack.csv",
            "runtime-heap.csv", "runtime-stack-samples.csv", "runtime-video.csv"
        }
        self.assertEqual(set(verdict["evidence_sha256"]), expected)
        for name, digest in verdict["evidence_sha256"].items():
            self.assertEqual(digest, hashlib.sha256((self.root / name).read_bytes()).hexdigest())
        original.write_text(original.read_text().replace("b,100,400", "b,100,401"))
        self.assertNotEqual(verdict["evidence_sha256"]["runtime-heap.csv"],
                            hashlib.sha256(original.read_bytes()).hexdigest())
        resources.main([str(self.root)])
        updated = json.loads((self.root / "runtime-resource-verdict.json").read_text())
        self.assertEqual(updated["evidence_sha256"]["runtime-heap.csv"],
                         hashlib.sha256(original.read_bytes()).hexdigest())

    def test_valid(self):
        result = resources.validate(self.root)
        self.assertEqual(result["checkpoints"], 2)
        self.assertEqual(result["max_sampled_oam_entries"], 40)
        self.assertEqual(result["min_sampled_sp"], 50364408)

    def test_baseline_trace_schema_fail_closed(self):
        original = {
            "runtime-probe.csv": "label,trigger_count,start_failure,milestones,diagnostic_state,post_cancel_moves,last_outcome,last_human_hp,last_enemy_hp,outcome_acks,impact_starts,impact_frames,dash_count,last_dash_movement,natural_encounter_count,last_natural_local_id,natural_cleanup_status,replay_fixture_status,replay_fixture_lock_count,replay_natural_lock_count,replay_fixture_attempt_count\na,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0\nb,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0\n",
            "runtime-oam.csv": "label,enabled_oam_entries,display_mode,obj_enabled\na,12,0,1\nb,40,0,1\n",
            "runtime-stack.csv": "label,sp,bytes_above_iwram_base\na,50364412,32764\nb,50364408,32760\n",
        }
        cases = (
            ("runtime-probe.csv", "label,state,unexpected\na,0,1\nb,1,1\n"),
            ("runtime-oam.csv", "label,enabled_oam_entries,display_mode,obj_enabled,extra\na,12,0,1,0\nb,40,0,1,0\n"),
            ("runtime-stack.csv", "label,sp,bytes_above_iwram_base,extra\na,50364412,32764,0\nb,50364408,32760,0\n"),
            ("runtime-oam.csv", "label,enabled_oam_entries,display_mode,obj_enabled\na,+12,0,1\nb,40,0,1\n"),
            ("runtime-stack.csv", "label,sp,bytes_above_iwram_base\na,50364412,32764\nb,50364408,3.0\n"),
        )
        for filename, invalid in cases:
            with self.subTest(filename=filename, invalid=invalid):
                for name, content in original.items():
                    self.write(name, content)
                self.write(filename, invalid)
                with self.assertRaisesRegex(ValueError, "counter|columns"):
                    resources.validate(self.root)

    def test_video_trace_schema_fail_closed(self):
        good = ("label,dispcnt,dispstat,vcount,bg0cnt,bg1cnt,bg2cnt,bg3cnt\n"
                "a,4352,0,12,7168,0,0,0\nb,4352,1,170,7168,0,0,0\n")
        for invalid in (good.replace("bg3cnt", "bg3cnt,extra").replace("0,0,0\n", "0,0,0,0\n"),
                        good.replace("4352,1,170", "+4352,1,170"),
                        good.replace("bg3cnt", "bg3cnt,extra")):
            with self.subTest(invalid=invalid):
                self.write("runtime-video.csv", invalid)
                with self.assertRaises(ValueError):
                    resources.validate(self.root, require_video=True)

    def test_missing(self):
        (self.root / "runtime-stack.csv").unlink()
        with self.assertRaises(FileNotFoundError):
            resources.validate(self.root)

    def test_duplicate_csv_header_rejected(self):
        self.write("runtime-oam.csv",
                   "label,enabled_oam_entries,display_mode,obj_enabled,obj_enabled\n"
                   "a,12,0,1,1\nb,40,0,1,1\n")
        with self.assertRaisesRegex(ValueError, "duplicate CSV headers"):
            resources.validate(self.root)

    def test_surplus_csv_fields_rejected(self):
        self.write("runtime-stack.csv",
                   "label,sp,bytes_above_iwram_base\n"
                   "a,50364412,32764,unexpected\nb,50364408,32760\n")
        with self.assertRaisesRegex(ValueError, "surplus checkpoint"):
            resources.validate(self.root)

    def test_missing_csv_field_rejected(self):
        self.write("runtime-oam.csv",
                   "label,enabled_oam_entries,display_mode,obj_enabled\n"
                   "a,12,0,1\nb,40,0\n")
        with self.assertRaisesRegex(ValueError, "incomplete"):
            resources.validate(self.root)

    def test_duplicate(self):
        self.write("runtime-probe.csv", "label,state\na,0\na,1\n")
        with self.assertRaises(ValueError):
            resources.validate(self.root)

    def test_order(self):
        self.write("runtime-probe.csv", "label,state\nb,0\na,1\n")
        with self.assertRaises(ValueError):
            resources.validate(self.root)

    def test_invalid_stack(self):
        self.write("runtime-stack.csv", "label,sp,bytes_above_iwram_base\na,50364412,0\nb,50364408,32760\n")
        with self.assertRaises(ValueError):
            resources.validate(self.root)

    def test_invalid_oam(self):
        self.write("runtime-oam.csv", "label,enabled_oam_entries,display_mode,obj_enabled\na,129,0,1\nb,40,0,1\n")
        with self.assertRaises(ValueError):
            resources.validate(self.root)

    def test_heap_peak_survives_free(self):
        self.write("runtime-heap.csv", "label,current,peak,failures,capacity,epoch\na,200,300,0,1000,1\nb,100,400,0,1000,1\n")
        report = resources.validate(self.root, require_heap=True)
        self.assertEqual(report["heap_peak_bytes"], 400)
        self.assertEqual(report["heap_remaining_at_peak"], 600)

    def test_heap_invalid(self):
        for row in ("b,100,200,0,1000,1", "b,400,300,0,1000,1",
                    "b,100,300,1,1000,1", "b,100,300,0,1000,2",
                    "b,100,1001,0,1000,1"):
            self.write("runtime-heap.csv", "label,current,peak,failures,capacity,epoch\na,200,300,0,1000,1\n" + row + "\n")
            with self.subTest(row=row), self.assertRaises(ValueError):
                resources.validate(self.root, require_heap=True)

    def test_heap_epoch_terminal_and_overflow_rejected(self):
        for epoch in (0, 0xFFFFFFFF, 0x100000000):
            self.write("runtime-heap.csv",
                       "label,current,peak,failures,capacity,epoch\n"
                       f"a,200,300,0,1000,{epoch}\n"
                       f"b,100,400,0,1000,{epoch}\n")
            with self.subTest(epoch=epoch), self.assertRaisesRegex(
                    ValueError, "invalid heap accounting"):
                resources.validate(self.root, require_heap=True)

    def test_heap_required(self):
        (self.root / "runtime-heap.csv").unlink()
        with self.assertRaises(FileNotFoundError):
            resources.validate(self.root, require_heap=True)

    def test_watermark_peak_retained(self):
        self.write("runtime-watermark.csv", "label,low,top,used,untouched\na,50362432,50363968,256,1280\nb,50362432,50363968,512,1024\n")
        report = resources.validate(self.root, require_watermark=True)
        self.assertEqual(report["system_stack_peak_written_bytes"], 512)
        self.assertEqual(report["system_stack_min_untouched_bytes"], 1024)

    def test_watermark_invalid(self):
        for row in ("b,50362432,50363968,1408,128",
                    "b,50362436,50363968,512,1020",
                    "b,50362432,50363968,513,1023",
                    "b,50362432,50363968,512,1000",
                    "c,50362432,50363968,512,1024"):
            self.write("runtime-watermark.csv", "label,low,top,used,untouched\na,50362432,50363968,512,1024\n" + row + "\n")
            with self.subTest(row=row), self.assertRaises(ValueError):
                resources.validate(self.root, require_watermark=True)

    def test_watermark_required(self):
        with self.assertRaises(FileNotFoundError):
            resources.validate(self.root, require_watermark=True)

    def irq_trace(self, second):
        self.write("runtime-irq.csv",
                   "label,low,top,used,untouched\n"
                   f"a,{0x03007E40},{0x03007FA0},192,160\n" + second + "\n")

    def test_irq_peak_retained(self):
        self.irq_trace(f"b,{0x03007E40},{0x03007FA0},224,128")
        report = resources.validate(self.root, require_irq=True)
        self.assertEqual(report["irq_stack_peak_written_bytes"], 224)
        self.assertEqual(report["irq_stack_min_untouched_bytes"], 128)

    def test_system_stack_watermark_regression_rejected(self):
        self.write("runtime-watermark.csv",
                   "label,low,top,used,untouched\na,50362432,50363968,512,1024\nb,50362432,50363968,256,1280\n")
        with self.assertRaisesRegex(ValueError, "regressed"):
            resources.validate(self.root, require_watermark=True)

    def test_irq_watermark_regression_rejected(self):
        self.irq_trace(f"b,{0x03007E40},{0x03007FA0},128,224")
        with self.assertRaisesRegex(ValueError, "regressed"):
            resources.validate(self.root, require_irq=True)

    def test_irq_budget_boundary(self):
        self.irq_trace(f"b,{0x03007E40},{0x03007FA0},320,32")
        self.assertEqual(resources.validate(self.root, require_irq=True)["irq_stack_min_untouched_bytes"], 32)

    def test_irq_invalid(self):
        for label, low, top, used, untouched in (
            ("b", 0x03007E40, 0x03007FA0, 324, 28),
            ("b", 0x03007E44, 0x03007FA0, 192, 160),
            ("b", 0x03007E40, 0x03007FA4, 192, 160),
            ("b", 0x03007E40, 0x03007FA0, 193, 159),
            ("b", 0x03007E40, 0x03007FA0, 192, 156),
            ("c", 0x03007E40, 0x03007FA0, 192, 160),
        ):
            self.irq_trace(f"{label},{low},{top},{used},{untouched}")
            with self.subTest(label=label, low=low, top=top, used=used, untouched=untouched):
                with self.assertRaises(ValueError):
                    resources.validate(self.root, require_irq=True)

    def test_irq_required(self):
        with self.assertRaises(FileNotFoundError):
            resources.validate(self.root, require_irq=True)

    def test_irq_no_writes_rejected(self):
        self.write("runtime-irq.csv", "label,low,top,used,untouched\n" +
                   "".join(f"{label},{0x03007E40},{0x03007FA0},0,352\n" for label in ("a", "b")))
        with self.assertRaises(ValueError):
            resources.validate(self.root, require_irq=True)

    def test_heap_reserve_boundary(self):
        for peak in (744, 745):
            self.write("runtime-heap.csv",
                       "label,current,peak,failures,capacity,epoch\n"
                       f"a,100,{peak},0,1000,1\nb,100,{peak},0,1000,1\n")
            if peak == 744:
                self.assertEqual(resources.validate(self.root, require_heap=True)["heap_remaining_at_peak"], 256)
            else:
                with self.assertRaisesRegex(ValueError, "heap reserve"):
                    resources.validate(self.root, require_heap=True)


    def test_video_checkpoints(self):
        self.write("runtime-video.csv", "label,dispcnt,dispstat,vcount,bg0cnt,bg1cnt,bg2cnt,bg3cnt\na,4352,0,12,7168,0,0,0\nb,4352,1,170,7168,0,0,0\n")
        report = resources.validate(self.root, require_video=True)
        self.assertEqual(report["video_checkpoints"], 2)
        self.assertEqual(report["text_bg_layouts"][0]["screen_base"], 28)

    def test_bitmap_modes_without_bg_enable_fail_closed(self):
        # Bitmap framebuffers occupy VRAM regardless of BG enable bits.
        # Mode 1/2 affine layouts are also outside the text-BG model.
        for mode in range(1, 6):
            self.write("runtime-video.csv",
                       "label,dispcnt,dispstat,vcount,bg0cnt,bg1cnt,bg2cnt,bg3cnt\n"
                       f"a,{mode | 0x1000},0,12,0,0,0,0\n"
                       f"b,{mode | 0x1000},0,24,0,0,0,0\n")
            self.write("runtime-oam.csv",
                       "label,enabled_oam_entries,display_mode,obj_enabled\n"
                       f"a,12,{mode},1\nb,40,{mode},1\n")
            with self.subTest(mode=mode), self.assertRaisesRegex(
                    ValueError, "unsupported GBA display mode"):
                resources.validate(self.root, require_video=True)

    def test_video_shared_screen_blocks(self):
        self.write("runtime-video.csv", "label,dispcnt,dispstat,vcount,bg0cnt,bg1cnt,bg2cnt,bg3cnt\na,4864,0,12,7168,7168,0,0\nb,4864,1,170,7168,7424,0,0\n")
        report = resources.validate(self.root, require_video=True)
        self.assertEqual(report["peak_sampled_text_screen_bytes"], 4096)

    def test_video_character_span_union(self):
        # Both BGs reference char block 3 and screen blocks inside it.
        # Second checkpoint adds char block 0 without double-counting screen maps.
        self.write("runtime-video.csv", "label,dispcnt,dispstat,vcount,bg0cnt,bg1cnt,bg2cnt,bg3cnt\na,4864,0,12,7180,7180,0,0\nb,4864,1,170,7180,7424,0,0\n")
        report = resources.validate(self.root, require_video=True)
        self.assertEqual(report["peak_sampled_text_char_base_span_bytes"], 32768)
        self.assertEqual(report["peak_sampled_text_base_union_bytes"], 32768)
        self.assertEqual(report["peak_sampled_text_screen_bytes"], 4096)

    def test_video_invalid(self):
        for value in ("b,4352,0,228,7168,0,0,0", "b,0,0,10,0,0,0,0",
                      "b,4352,0,10,65280,0,0,0"):
            self.write("runtime-video.csv", "label,dispcnt,dispstat,vcount,bg0cnt,bg1cnt,bg2cnt,bg3cnt\na,4352,0,12,7168,0,0,0\n" + value + "\n")
            with self.subTest(value=value), self.assertRaises(ValueError):
                resources.validate(self.root, require_video=True)

    def test_video_unsupported_bg_modes_fail_closed(self):
        # Mode 1/2 affine and mode 3 bitmap BG layouts are not text maps.
        # They must not silently produce a zero-byte VRAM verdict.
        for mode, enabled in ((1, 0x0400), (2, 0x0400), (3, 0x0400)):
            control = mode | enabled | 0x1000
            self.write("runtime-video.csv",
                       "label,dispcnt,dispstat,vcount,bg0cnt,bg1cnt,bg2cnt,bg3cnt\n"
                       f"a,{control},0,12,0,0,0,0\n"
                       f"b,{control},0,24,0,0,0,0\n")
            self.write("runtime-oam.csv",
                       "label,enabled_oam_entries,display_mode,obj_enabled\n"
                       f"a,12,{mode},1\nb,40,{mode},1\n")
            with self.subTest(mode=mode), self.assertRaisesRegex(ValueError, "unsupported GBA display mode"):
                resources.validate(self.root, require_video=True)

    def test_video_missing(self):
        (self.root / "runtime-video.csv").unlink()
        with self.assertRaises(FileNotFoundError):
            resources.validate(self.root, require_video=True)


    def test_vblank_timer_budget_and_peak(self):
        self.write("runtime-vblank.csv",
                   "label,elapsed_ticks,peak_ticks,budget_ticks,epoch\n"
                   "a,12,20,100,1\n"
                   "b,10,30,100,1\n")
        report = resources.validate(self.root, require_vblank=True)
        self.assertEqual(report["vblank_peak_timer_ticks"], 30)
        self.assertEqual(report["vblank_timer_remaining_ticks"], 70)

    def test_vblank_timer_missing_fails_closed(self):
        with self.assertRaises(FileNotFoundError):
            resources.validate(self.root, require_vblank=True)

    def test_vblank_timer_invalid_evidence(self):
        for second in ("b,101,101,100,1", "b,10,19,100,1",
                       "b,10,30,100,2", "b,10,30,99,1",
                       "b,10,30,100,0", "c,10,30,100,1"):
            self.write("runtime-vblank.csv",
                       "label,elapsed_ticks,peak_ticks,budget_ticks,epoch\n"
                       "a,12,20,100,1\n" + second + "\n")
            with self.subTest(second=second), self.assertRaises(ValueError):
                resources.validate(self.root, require_vblank=True)


    def test_cli_vblank_evidence_is_opt_in_and_labelled(self):
        from unittest.mock import patch
        with patch.object(resources, "validate", return_value={"checkpoints": 2}) as check:
            report = resources.main([str(self.root)])
            self.assertEqual(report["vblank_acceptance"], "not_measured")
            self.assertFalse(check.call_args.kwargs["require_vblank"])
            self.assertIn('"vblank_acceptance": "not_measured"',
                          (self.root / "runtime-resource-verdict.json").read_text())
        self.write("runtime-vblank.csv", "label,elapsed_ticks,peak_ticks,budget_ticks,epoch\\na,12,20,100,1\\nb,25,25,100,1\\n")
        with patch.object(resources, "validate", return_value={"vblank_peak_timer_ticks": 25}) as check:
            report = resources.main([str(self.root), "--require-vblank"])
            self.assertEqual(report["vblank_acceptance"], "measured")
            self.assertTrue(check.call_args.kwargs["require_vblank"])

    def test_failed_replay_invalidates_prior_success_verdict(self):
        # A previous run must never masquerade as acceptance of a later
        # malformed or missing native replay.
        from unittest.mock import patch
        verdict = self.root / "runtime-resource-verdict.json"
        verdict.write_text('{"vblank_acceptance": "measured"}\n')
        with patch.object(resources, "validate", side_effect=FileNotFoundError("runtime-vblank.csv")):
            with self.assertRaises(FileNotFoundError):
                resources.main([str(self.root), "--require-vblank"])
        self.assertFalse(verdict.exists())

    def test_duplicate_required_vblank_flag_rejected(self):
        with self.assertRaises(SystemExit):
            resources.main([str(self.root), "--require-vblank", "--require-vblank"])

    def test_cli_required_vblank_propagates_missing_native_trace(self):
        from unittest.mock import patch
        with patch.object(resources, "validate", side_effect=FileNotFoundError("runtime-vblank.csv")):
            with self.assertRaises(FileNotFoundError):
                resources.main([str(self.root), "--require-vblank"])
        with self.assertRaises(SystemExit):
            resources.main([str(self.root), "--unknown"])



class HudAllocationTests(unittest.TestCase):
    def test_native_window_guard(self):
        import subprocess
        source = (Path(__file__).resolve().parents[1] /
                  "integration/emerald/pokednd_hud.c").read_text()
        guard = source.split("static bool8 HudWindowOwnsTiles", 1)[1].split(
            "bool8 PokeDnD_HudOpen", 1)[0]
        harness = r"""
#include <stddef.h>
#include <assert.h>
typedef unsigned int u32;
typedef unsigned char bool8;
#define FALSE 0
#define TRUE 1
#define WINDOWS_MAX 32
struct WindowTemplate {
    unsigned bg, tilemapLeft, tilemapTop, width, height, baseBlock;
};
struct Window { struct WindowTemplate window; void *tileData; };
static struct Window gWindows[WINDOWS_MAX];
static bool8 HudWindowOwnsTiles
""" + guard + r"""
int main(void) {
    unsigned i;
    for (i=0; i<WINDOWS_MAX; ++i) gWindows[i].window.bg=255;
    gWindows[0].window=(struct WindowTemplate){0,1,0,28,6,64};
    gWindows[0].tileData=&gWindows[0];
    gWindows[1].window=(struct WindowTemplate){0,2,15,27,4,404};
    assert(HudWindowOwnsTiles(0));
    gWindows[1].window.baseBlock=231;
    assert(!HudWindowOwnsTiles(0));
    gWindows[1].window.baseBlock=232;
    assert(HudWindowOwnsTiles(0));
    gWindows[1].window.tilemapTop=5;
    assert(!HudWindowOwnsTiles(0));
    gWindows[1].window.bg=1;
    assert(HudWindowOwnsTiles(0));
    gWindows[0].window.baseBlock=857;
    assert(!HudWindowOwnsTiles(0));
    gWindows[0].window.baseBlock=856;
    assert(HudWindowOwnsTiles(0));
    assert(!HudWindowOwnsTiles(WINDOWS_MAX));
    gWindows[0].window.tilemapLeft=5;
    assert(!HudWindowOwnsTiles(0));
    gWindows[0].window.tilemapLeft=4;
    assert(HudWindowOwnsTiles(0));
    gWindows[0].window.tilemapTop=27;
    assert(!HudWindowOwnsTiles(0));
    gWindows[0].window.tilemapTop=26;
    assert(HudWindowOwnsTiles(0));
    gWindows[0].window.height=0;
    assert(!HudWindowOwnsTiles(0));
    gWindows[0].window.height=6;
    gWindows[0].window.width=0;
    assert(!HudWindowOwnsTiles(0));
    gWindows[0].window.width=28;
    gWindows[0].tileData=NULL;
    assert(!HudWindowOwnsTiles(0));
    return 0;
}
"""
        with tempfile.TemporaryDirectory() as directory:
            src = Path(directory) / "guard.c"
            exe = Path(directory) / "guard"
            src.write_text(harness)
            subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", "-Werror",
                            str(src), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)

    def test_trainer_action_and_bonus_hud_flags(self):
        """Compile the actual HUD formatter; guard all four resource states."""
        import subprocess
        source = (Path(__file__).resolve().parents[1] /
                  "integration/emerald/pokednd_hud.c").read_text()
        self.assertIn('sTxtTrainer[]   = _("L:ACT R:BON L+START:DASH B:END")', source)
        self.assertIn('if (d20_current(battle) == sHumanId)\n'
                      '        AppendTrainerBudget(line, human);', source)
        self.assertIn('.width = 28', source)
        self.assertIn('.height = 6', source)
        formatter = source.split("static void AppendTrainerBudget", 1)[1].split(
            "void PokeDnD_HudRedraw", 1)[0]
        harness = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char u8;
typedef struct { u8 action, bonus; } D20Unit;
static const u8 sTxtActionBudget[] = " A";
static const u8 sTxtBonusBudget[]  = " B";
static void StringAppend(u8 *dest, const u8 *src)
{
    strcat((char *)dest, (const char *)src);
}
static void AppendNumber(u8 *dest, int value)
{
    char digits[12];
    snprintf(digits, sizeof(digits), "%d", value);
    strcat((char *)dest, digits);
}
static void AppendTrainerBudget
""" + formatter + r"""
static void verify(u8 action, u8 bonus, const char *expected)
{
    D20Unit human = {action, bonus};
    u8 line[64] = "TURN";
    AppendTrainerBudget(line, &human);
    assert(strcmp((char *)line, expected) == 0);
}
int main(void)
{
    verify(1, 1, "TURN A1 B1");
    verify(0, 1, "TURN A0 B1");
    verify(1, 0, "TURN A1 B0");
    verify(0, 0, "TURN A0 B0");
    verify(2, 9, "TURN A1 B1");
    return 0;
}
"""
        with tempfile.TemporaryDirectory() as directory:
            src = Path(directory) / "hud_budget.c"
            exe = Path(directory) / "hud_budget"
            src.write_text(harness)
            subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", "-Werror",
                            str(src), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)

