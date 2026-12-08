#!/usr/bin/env python3
"""Tests for scripts/symbols.py. Run: python3 -m unittest scripts/test_symbols.py -v

Uses the synthetic PE from test_progress.py, so no game files are needed.
f1 = 0x140001000-0x140001100, f2 = 0x140001200 (+ chained chunk 0x140002000), leaf code at
0x140003000+, .rdata at 0x140004000.
"""
import contextlib
import importlib.util
import io
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from test_progress import BASE, build_pe  # noqa: E402

_spec = importlib.util.spec_from_file_location("pw_symbols", HERE / "symbols.py")
assert _spec is not None and _spec.loader is not None
symbols = importlib.util.module_from_spec(_spec)
sys.modules["pw_symbols"] = symbols
_spec.loader.exec_module(symbols)
progress = symbols.progress


def run_main(args):
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        code = symbols.main(args)
    return code, out.getvalue(), err.getvalue()


class Names(unittest.TestCase):
    def test_normalize(self):
        self.assertEqual(symbols.normalize_name("method.c_foo.virtual_16"), "c_foo::virtual_16")
        self.assertEqual(symbols.normalize_name("c_a::task.virtual_8"), "c_a::task::virtual_8")
        self.assertEqual(symbols.normalize_name("sym.do_thing"), "do_thing")
        self.assertEqual(symbols.normalize_name(" `autosave_manager` "), "autosave_manager")
        self.assertEqual(symbols.normalize_name("fcn.140237a90"), "fcn.140237a90")


class ParseLine(unittest.TestCase):
    def setUp(self):
        self.fmap = progress.parse_pe(build_pe())
        self.warnings = []

    def parse(self, line):
        return symbols.parse_line(line, "A", 1, self.fmap, "t", self.warnings)

    def test_valid_function_with_signature(self):
        e = self.parse("0x140001000 | function | first_fn | int first_fn(void *p) | [old] note")
        self.assertEqual((e.va, e.kind, e.name, e.signature, e.comment),
                         (BASE + 0x1000, "function", "first_fn", "int first_fn(void *p)", "note"))

    def test_rejections(self):
        bad = [
            "0x140002050 | function | in_the_middle |  |",      # inside f2's chained chunk
            "0x140001010 | function | call_site |  |",          # inside f1
            "0x140001000 | function | FUN_140001000 |  |",      # default name
            "0x140001000 | function | fcn.140001000 |  |",      # radare2 default name
            "0x140001000 | function | bad name! |  |",          # not an identifier
            "0x140001000 | thing | first_fn |  |",              # unknown kind
            "zz | function | first_fn |  |",                    # bad address
            "0x140004010 | function | not_code |  |",           # function outside .text
            "0x140009000 | data | beyond_image |  |",           # outside SizeOfImage
        ]
        for line in bad:
            self.assertIsNone(self.parse(line), line)
        self.assertEqual(len(self.warnings), len(bad))

    def test_leaf_and_data_accepted(self):
        self.assertEqual(self.parse("0x140003000 | function | leaf_fn |  |").name, "leaf_fn")
        e = self.parse("0x140004010 | vtable | c_foo::vftable | ignored | x")
        self.assertEqual((e.kind, e.name, e.signature), ("data", "c_foo::vftable", ""))

    def test_non_prototype_signature_dropped(self):
        e = self.parse("0x140001000 | function | first_fn | int | note")
        self.assertEqual(e.signature, "")
        self.assertEqual(len(self.warnings), 1)

    def test_comments_and_blank_lines(self):
        self.assertIsNone(self.parse("# comment"))
        self.assertIsNone(self.parse("   "))
        self.assertEqual(self.warnings, [])


class Merge(unittest.TestCase):
    def E(self, va, name, source, rank, sig="", comment=""):
        return symbols.Entry(BASE + va, "function", name, sig, comment, source, rank)

    def test_priority_conflicts_and_fill(self):
        maps = [
            {BASE + 0x1000: self.E(0x1000, "decided", "override", 0)},
            {BASE + 0x1000: self.E(0x1000, "worker_a", "A", 1),
             BASE + 0x1200: self.E(0x1200, "second_fn", "A", 1)},
            {BASE + 0x1200: self.E(0x1200, "second_fn", "A/ghidra", 2, sig="void second_fn(void)"),
             BASE + 0x3000: self.E(0x3000, "leaf_a", "A/ghidra", 2)},
            {BASE + 0x3000: self.E(0x3000, "leaf_b", "B/ghidra", 2)},
        ]
        result = symbols.merge(maps)
        got = {e.va - BASE: (e.name, e.source, e.signature) for e in result.entries}
        self.assertEqual(got[0x1000], ("decided", "override", ""))        # override wins quietly
        self.assertEqual(got[0x1200], ("second_fn", "A", "void second_fn(void)"))  # sig filled
        self.assertEqual(got[0x3000], ("leaf_a", "A/ghidra", ""))         # tie: A before B
        self.assertEqual([(w.va - BASE, [o.name for o in others]) for w, others in result.conflicts],
                         [(0x3000, ["leaf_b"])])

    def test_same_worker_rename_is_not_a_conflict(self):
        maps = [{BASE + 0x1000: self.E(0x1000, "new_name", "A", 1)},
                {BASE + 0x1000: self.E(0x1000, "old_name", "A/ghidra", 2)}]
        result = symbols.merge(maps)
        self.assertEqual(result.entries[0].name, "new_name")
        self.assertEqual(result.conflicts, [])

    def test_duplicate_names_reported(self):
        maps = [{BASE + 0x1000: self.E(0x1000, "render_list", "A", 1),
                 BASE + 0x1200: self.E(0x1200, "unique_fn", "A", 1)},
                {BASE + 0x3000: self.E(0x3000, "render_list", "B/ghidra", 2)}]
        result = symbols.merge(maps)
        dups = result.duplicate_names()
        self.assertEqual([(n, [e.va - BASE for e in es]) for n, es in dups],
                         [("render_list", [0x1000, 0x3000])])
        text = symbols.render_conflicts(result)
        self.assertIn("No conflicts right now.", text)
        self.assertIn("| `render_list` | 0x140001000 (A), 0x140003000 (B/ghidra) |", text)


class EndToEnd(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        root = Path(self.tmp.name)
        self.repo, self.work = root / "repo", root / "work"
        (self.repo / "ghidra").mkdir(parents=True)
        (self.work / "symbols").mkdir(parents=True)
        (self.work / "types").mkdir()
        self.binary = root / "game.exe"
        self.binary.write_bytes(build_pe())
        (self.repo / "ghidra" / "overrides.txt").write_text("# overrides\n", encoding="utf-8")
        (self.work / "symbols" / "SYMBOLS-A.txt").write_text(
            "0x140001000 | function | first_try |  |\n"
            "0x140001000 | function | first_fn | int first_fn(void) | counts things\n"
            "0x140001010 | function | call_site |  |\n", encoding="utf-8")
        (self.work / "symbols" / "GHIDRA-B.txt").write_text(
            "# sha256: whatever\n0x140001000 | function | other_name |  |\n"
            "0x140001200 | function | second_fn |  |\n", encoding="utf-8")
        (self.work / "types" / "TYPES-A.h").write_text("struct pw_a { int x; };\n",
                                                       encoding="utf-8")
        (self.work / "types" / "notes.txt").write_text("ignored", encoding="utf-8")
        self.args = ["--work", str(self.work), "--repo", str(self.repo),
                     "--binary", str(self.binary)]

    def tearDown(self):
        self.tmp.cleanup()

    def test_outputs(self):
        code, out, err = run_main(self.args)
        self.assertEqual(code, 0)
        self.assertIn("2 symbols (2 functions), 1 conflicts, 0 duplicate names, 1 rejected lines",
                      out)
        self.assertIn("call_site", err)
        text = (self.repo / "ghidra" / "symbols.txt").read_text(encoding="utf-8")
        self.assertIn("# sha256: " + symbols.hashlib.sha256(build_pe()).hexdigest(), text)
        self.assertIn("0x140001000 | function | first_fn | int first_fn(void) | [A] counts things",
                      text)
        self.assertIn("0x140001200 | function | second_fn |  | [B/ghidra]", text)
        conflicts = (self.repo / "ghidra" / "CONFLICTS.md").read_text(encoding="utf-8")
        self.assertIn("| 0x140001000 | `first_fn` (A) | `other_name` (B/ghidra) |", conflicts)
        self.assertTrue((self.repo / "ghidra" / "types" / "TYPES-A.h").exists())
        self.assertFalse((self.repo / "ghidra" / "types" / "notes.txt").exists())
        # progress.py reads the merged file back, tags included
        named = progress.named_functions(text)
        self.assertEqual(named, {BASE + 0x1000: "A", BASE + 0x1200: "B"})
        rejected = (self.work / "symbols" / "REJECTED.txt").read_text(encoding="utf-8")
        self.assertIn("SYMBOLS-A.txt:3: call_site: 0x140001010 is inside the function", rejected)

    def test_idempotent_and_check(self):
        self.assertEqual(run_main(self.args)[0], 0)
        code, out, _ = run_main(self.args)
        self.assertEqual((code, out.split(" |")[0]), (0, "no changes"))
        self.assertEqual(run_main(self.args + ["--check"])[0], 0)
        with open(self.repo / "ghidra" / "overrides.txt", "a", encoding="utf-8") as fh:
            fh.write("0x140001000 | function | settled_name |  | picked after review\n")
        self.assertEqual(run_main(self.args + ["--check"])[0], 1)
        run_main(self.args)
        conflicts = (self.repo / "ghidra" / "CONFLICTS.md").read_text(encoding="utf-8")
        self.assertIn("No conflicts right now.", conflicts)

    def test_missing_binary(self):
        code, _, err = run_main(["--work", str(self.work), "--repo", str(self.repo),
                                 "--binary", str(self.binary) + ".nope"])
        self.assertEqual(code, 2)
        self.assertIn("symbols.py:", err)


if __name__ == "__main__":
    unittest.main()
