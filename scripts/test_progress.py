#!/usr/bin/env python3
"""Tests for scripts/progress.py. Run: python3 -m unittest scripts/test_progress.py -v

Uses a tiny synthetic PE32+ image, so no game files are needed.
"""
import contextlib
import importlib.util
import io
import struct
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

# Load scripts/progress.py by path: an unrelated installed package named "progress" must not
# shadow it.
_spec = importlib.util.spec_from_file_location(
    "pw_progress", Path(__file__).resolve().parent / "progress.py")
assert _spec is not None and _spec.loader is not None
progress = importlib.util.module_from_spec(_spec)
sys.modules["pw_progress"] = progress
_spec.loader.exec_module(progress)

BASE = 0x140000000


def build_pe() -> bytes:
    """PE32+ with .text 0x1000-0x4000, unwind info in .rdata, three .pdata entries.

    f1: 0x1000-0x1100. f2: 0x1200-0x1300 plus a chained chunk 0x2000-0x2080.
    0x3000+ is code with no unwind info (a leaf function region).
    """
    img = bytearray(0x3800)
    img[0:2] = b"MZ"
    struct.pack_into("<I", img, 0x3C, 0x40)
    img[0x40:0x44] = b"PE\0\0"
    coff = 0x44
    struct.pack_into("<HHIIIHH", img, coff, 0x8664, 3, 0, 0, 0, 240, 0x22)
    opt = coff + 20
    struct.pack_into("<H", img, opt, 0x20B)
    struct.pack_into("<Q", img, opt + 24, BASE)
    struct.pack_into("<I", img, opt + 56, 0x6000)  # SizeOfImage
    struct.pack_into("<I", img, opt + 108, 16)
    struct.pack_into("<II", img, opt + 112 + 8 * 3, 0x5000, 36)  # exception directory
    sections = [
        (b".text", 0x3000, 0x1000, 0x3000, 0x400, 0x60000020),
        (b".rdata", 0x200, 0x4000, 0x200, 0x3400, 0x40000040),
        (b".pdata", 36, 0x5000, 0x200, 0x3600, 0x40000040),
    ]
    table = opt + 240
    for i, (name, vsize, va, rsize, rptr, ch) in enumerate(sections):
        struct.pack_into("<8sIIIIIIHHI", img, table + 40 * i, name, vsize, va, rsize, rptr,
                         0, 0, 0, 0, ch)
    rdata = 0x3400
    img[rdata:rdata + 4] = bytes([0x01, 0, 0, 0])               # U1 @ 0x4000
    img[rdata + 0x10:rdata + 0x14] = bytes([0x01, 0, 0, 0])     # U2 @ 0x4010
    img[rdata + 0x20:rdata + 0x24] = bytes([0x01 | (0x4 << 3), 0, 0, 0])  # U3 chained
    struct.pack_into("<III", img, rdata + 0x24, 0x1200, 0x1300, 0x4010)    # -> f2
    pdata = 0x3600
    for i, entry in enumerate([(0x1000, 0x1100, 0x4000), (0x1200, 0x1300, 0x4010),
                               (0x2000, 0x2080, 0x4020)]):
        struct.pack_into("<III", img, pdata + 12 * i, *entry)
    return bytes(img)


README = """# Test

<!-- badges:start -->
<!-- badges:end -->

## Progress

<!-- progress:start -->
<!-- progress:end -->

## Current focus areas

| Worker | Focus |
|---|---|
| A | Area alpha |
| B | Area beta |
| C | Area gamma |
"""

PROGRESS_A = """# Worker A
## 2026-12-08 10:00 UTC
- `first_fn` @ 0x140001010 does a thing; also calls FUN_140003000.
- Evidence ev_aa140001200bb and sha d854d698 must not count. Global DAT at 0x140004010.
## 2026-12-08 11:30 UTC
- Bare code address 0x140003500 with no function context is ignored.
"""

PROGRESS_B = """# Worker B
## 2026-12-08 12:45 UTC
- Chunk address 0x140002050 belongs to f2; `fcn.140001000` is f1.
"""

OVERVIEW = "# Overview\n- Procedure count: 10\n"


def make_repo(root: Path) -> Path:
    (root / "findings").mkdir(parents=True)
    (root / "README.md").write_text(README, encoding="utf-8")
    (root / "findings" / "PROGRESS-A.md").write_text(PROGRESS_A, encoding="utf-8")
    (root / "findings" / "PROGRESS-B.md").write_text(PROGRESS_B, encoding="utf-8")
    (root / "findings" / "00-binary-overview.md").write_text(OVERVIEW, encoding="utf-8")
    return root


def run_main(args):
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        code = progress.main(args)
    return code, out.getvalue(), err.getvalue()


class PeParsing(unittest.TestCase):
    def setUp(self):
        self.fmap = progress.parse_pe(build_pe())

    def test_functions_and_chained_chunks(self):
        self.assertEqual(self.fmap.function_count, 2)
        self.assertEqual(self.fmap.size_of(BASE + 0x1000), 0x100)
        self.assertEqual(self.fmap.size_of(BASE + 0x1200), 0x100 + 0x80)
        self.assertEqual(self.fmap.containing(BASE + 0x2050), BASE + 0x1200)
        self.assertEqual(self.fmap.containing(BASE + 0x10FF), BASE + 0x1000)
        self.assertIsNone(self.fmap.containing(BASE + 0x1100))
        self.assertIsNone(self.fmap.containing(BASE + 0x3000))

    def test_text_range(self):
        self.assertEqual(self.fmap.text_va, BASE + 0x1000)
        self.assertEqual(self.fmap.text_size, 0x3000)
        self.assertTrue(self.fmap.in_text(BASE + 0x3FFF))
        self.assertFalse(self.fmap.in_text(BASE + 0x4010))

    def test_rejects_non_pe(self):
        with self.assertRaises(ValueError):
            progress.parse_pe(b"\0" * 256)


class FindingsParsing(unittest.TestCase):
    def setUp(self):
        self.fmap = progress.parse_pe(build_pe())

    def test_mapped_functions(self):
        found = progress.mapped_functions(PROGRESS_A, self.fmap)
        # f1 via 0x140001010, leaf via FUN_140003000; ev_ id, data and bare leaf address ignored
        self.assertEqual(found, {BASE + 0x1000, BASE + 0x3000})

    def test_at_context_counts_leaf(self):
        found = progress.mapped_functions("`leaf_fn` @ 0x140003800", self.fmap)
        self.assertEqual(found, {BASE + 0x3800})

    def test_sessions(self):
        self.assertEqual(progress.sessions_in(PROGRESS_A), ["2026-12-08 10:00", "2026-12-08 11:30"])

    def test_focus_labels(self):
        self.assertEqual(progress.focus_labels(README),
                         {"A": "Area alpha", "B": "Area beta", "C": "Area gamma"})

    def test_short_label(self):
        self.assertEqual(progress.short_label("Multiplayer netcode (deep dive beyond A's survey)"),
                         "Multiplayer netcode")
        self.assertEqual(progress.short_label("Steam integration, networking, save/load"),
                         "Steam integration")
        self.assertEqual(progress.short_label("Lua scripting (microcontrollers), workshop/mod loading"),
                         "Lua scripting")
        self.assertEqual(progress.short_label("Audio engine"), "Audio engine")


class Stats(unittest.TestCase):
    def test_compute_stats(self):
        with tempfile.TemporaryDirectory() as tmp:
            repo = make_repo(Path(tmp))
            stats = progress.compute_stats(repo, progress.parse_pe(build_pe()))
        self.assertEqual(stats.functions_mapped, 3)  # f1, f2, leaf 0x3000
        self.assertEqual(stats.functions_total, 10)
        self.assertEqual(stats.functions_total_source, "Ghidra procedure count")
        self.assertAlmostEqual(stats.functions_pct, 30.0)
        self.assertEqual(stats.code_bytes, 0x100 + 0x180)
        self.assertEqual(stats.text_bytes, 0x3000)
        self.assertEqual(stats.sessions, 3)
        self.assertEqual(stats.last_session, "2026-12-08 12:45")
        areas = {a.letter: a for a in stats.areas}
        self.assertEqual((areas["A"].sessions, areas["A"].functions, areas["A"].code_bytes),
                         (2, 2, 0x100))
        self.assertEqual((areas["B"].sessions, areas["B"].functions, areas["B"].code_bytes),
                         (1, 2, 0x280))
        self.assertEqual((areas["C"].sessions, areas["C"].functions), (0, 0))
        self.assertEqual(stats.active_areas, 2)

    def test_total_override_and_floor(self):
        with tempfile.TemporaryDirectory() as tmp:
            repo = make_repo(Path(tmp))
            stats = progress.compute_stats(repo, progress.parse_pe(build_pe()), total_override=2)
        self.assertEqual(stats.functions_total, 3)  # never below the mapped count
        self.assertLessEqual(stats.functions_pct, 100.0)


class Rendering(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.repo = make_repo(Path(self.tmp.name))
        self.binary = Path(self.tmp.name) / "game.exe"
        self.binary.write_bytes(build_pe())

    def tearDown(self):
        self.tmp.cleanup()

    def test_outputs_and_determinism(self):
        fmap = progress.parse_pe(build_pe())
        stats = progress.compute_stats(self.repo, fmap)
        first = progress.render(self.repo, stats)
        second = progress.render(self.repo, progress.compute_stats(self.repo, fmap))
        self.assertEqual(first, second)
        for name in ("progress/progress.svg", "progress/badge-functions.svg",
                     "progress/badge-named.svg", "progress/badge-code.svg"):
            ET.fromstring(first[name])  # well-formed XML
        self.assertIn("30.00%", first["progress/badge-functions.svg"])
        readme = first["README.md"]
        self.assertIn("| A | Area alpha | 2 | 2 (20.00%) | 0 (0.00%) | 256 |", readme)
        self.assertIn("| C | Area gamma | - | - | - | - |", readme)
        self.assertIn("**3 / 10 (30.00%)**", readme)
        self.assertIn("Last findings: 2026-12-08 12:45 UTC.", readme)
        self.assertNotIn("\u2014", readme)

    def test_named_functions_from_symbols(self):
        (self.repo / "ghidra").mkdir()
        (self.repo / "ghidra" / "symbols.txt").write_text(
            "# sha256: x\n"
            "0x140001000 | function | first_fn |  | [A] does a thing\n"
            "0x140001200 | function | second_fn | void second_fn(void) | [B/ghidra]\n"
            "0x140004010 | data | g_table |  | [A]\n", encoding="utf-8")
        stats = progress.compute_stats(self.repo, progress.parse_pe(build_pe()))
        self.assertEqual(stats.functions_named, 2)
        self.assertAlmostEqual(stats.named_pct, 20.0)
        areas = {a.letter: a for a in stats.areas}
        self.assertEqual((areas["A"].named, areas["B"].named, areas["C"].named), (1, 1, 0))
        out = progress.render(self.repo, stats)
        self.assertIn("20.00%", out["progress/badge-named.svg"])
        self.assertIn("| A | Area alpha | 2 | 2 (20.00%) | 1 (10.00%) | 256 |", out["README.md"])

    def test_main_writes_then_is_idempotent(self):
        args = ["--binary", str(self.binary), "--repo", str(self.repo)]
        code, out, _ = run_main(args)
        self.assertEqual(code, 0)
        self.assertIn("updated:", out)
        self.assertTrue((self.repo / "progress" / "progress.json").exists())
        code, out, _ = run_main(args)
        self.assertEqual((code, out.split(" |")[0]), (0, "no changes"))
        self.assertEqual(run_main(args + ["--check"])[0], 0)
        with open(self.repo / "findings" / "PROGRESS-B.md", "a", encoding="utf-8") as fh:
            fh.write("## 2026-12-08 13:00 UTC\n- `leaf2` @ 0x140003900\n")
        code, out, _ = run_main(args + ["--check"])
        self.assertEqual(code, 1)
        self.assertIn("stale:", out)

    def test_missing_markers_is_an_error(self):
        (self.repo / "README.md").write_text("# no markers\n", encoding="utf-8")
        code, _, err = run_main(["--binary", str(self.binary), "--repo", str(self.repo)])
        self.assertEqual(code, 2)
        self.assertIn("markers", err)

    def test_missing_binary_is_an_error(self):
        code, _, err = run_main(["--binary", str(self.binary) + ".nope", "--repo", str(self.repo)])
        self.assertEqual(code, 2)
        self.assertIn("cannot read binary", err)


if __name__ == "__main__":
    unittest.main()
