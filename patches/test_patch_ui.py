#!/usr/bin/env python3
"""Tests for patches/patch_ui.py (JSON loading, selection, operations, GUI
smoke). Run: python3 -m unittest patches/test_patch_ui.py -v

Uses the same tiny synthetic PE32+ shape as test_apply_patch.py, so no game
files are needed. The Tk smoke test skips when no display is available.
"""
import contextlib
import importlib.util
import io
import json
import os
import struct
import subprocess
import sys
import tempfile
import time
import unittest
import urllib.error
import zipfile
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
_spec = importlib.util.spec_from_file_location("pw_patch_ui", HERE / "patch_ui.py")
assert _spec is not None and _spec.loader is not None
ui = importlib.util.module_from_spec(_spec)
sys.modules["pw_patch_ui"] = ui
_spec.loader.exec_module(ui)
engine = ui.engine

_bspec = importlib.util.spec_from_file_location("pw_build_executable", HERE / "build_executable.py")
assert _bspec is not None and _bspec.loader is not None
builder = importlib.util.module_from_spec(_bspec)
sys.modules["pw_build_executable"] = builder
_bspec.loader.exec_module(builder)

BASE = 0x140000000


def build_pe() -> bytes:
    img = bytearray(0x3800)
    img[0:2] = b"MZ"
    struct.pack_into("<I", img, 0x3C, 0x40)
    img[0x40:0x44] = b"PE\0\0"
    coff = 0x44
    struct.pack_into("<HHIIIHH", img, coff, 0x8664, 1, 0, 0, 0, 240, 0x22)
    opt = coff + 20
    struct.pack_into("<H", img, opt, 0x20B)
    struct.pack_into("<Q", img, opt + 24, BASE)
    struct.pack_into("<I", img, opt + 56, 0x6000)
    struct.pack_into("<I", img, opt + 108, 16)
    table = opt + 240
    struct.pack_into("<8sIIIIIIHHI", img, table, b".text", 0x3000, 0x1000, 0x3000, 0x400, 0, 0, 0, 0, 0x60000020)
    return bytes(img)


def put(data: bytes, rva: int, payload: bytes) -> bytes:
    img = bytearray(data)
    off = 0x400 + (rva - 0x1000)
    img[off:off + len(payload)] = payload
    return bytes(img)


def hunk_json(name, rva, old, new, **kw):
    doc = {"name": name, "va": f"0x{BASE + rva:x}", "old": old.hex(), "new": new.hex(),
           "description": kw.pop("description", f"test {name}")}
    doc.update(kw)
    return doc


def write_set(dirpath: Path, files: dict) -> Path:
    """files: {filename: [hunk_json, ...]} -> dirpath"""
    dirpath.mkdir(parents=True, exist_ok=True)
    for fname, hunks in files.items():
        (dirpath / fname).write_text(json.dumps(
            {"id": fname[:-5], "title": fname, "hunks": hunks}))
    return dirpath


# h1 at RVA 0x1010 (active), h2 at 0x1020 (disabled), h3 overlaps h1.
H1 = hunk_json("h1", 0x1010, b"\xb8\x20\x00\x00\x00", b"\xb8\x04\x00\x00\x00")
H2 = hunk_json("h2", 0x1020, bytes.fromhex("e837b78fff"), b"\x90" * 5, disabled=True,
               context=[{"va": f"0x{BASE + 0x1030:x}", "bytes": "e8a0b68fff"}])
H3 = hunk_json("h3", 0x1012, b"\x00\x00\x00", b"\x01\x01\x01")


def synthetic() -> bytes:
    data = build_pe()
    data = put(data, 0x1010, b"\xb8\x20\x00\x00\x00")
    data = put(data, 0x1020, bytes.fromhex("e837b78fff"))
    data = put(data, 0x1030, bytes.fromhex("e8a0b68fff"))
    return data


class ShippedSet(unittest.TestCase):
    def test_loads_all_shipped_json(self):
        ps = ui.load_patch_set()
        self.assertEqual(ps.errors, ())
        self.assertEqual(len(ps.files), 8)
        self.assertEqual(len(ps.hunks), 481)
        self.assertEqual(sum(h.disabled for h in ps.hunks), 148)
        self.assertEqual(ps.expected_sha256, engine.EXPECTED_SHA256)
        self.assertEqual(ps.declared_sha256, engine.EXPECTED_SHA256)
        # Flat order is the historical HUNKS order (index field in the JSON).
        self.assertEqual([h.name for h in ps.hunks], [h.name for h in engine.HUNKS])
        self.assertEqual(ps.hunks[0].name, "argqueue_min_capacity")
        self.assertEqual(ps.hunks[1].name, "dead_aabb_call_nop")
        # The 3 known shared-cave conflicts are warnings, not errors.
        self.assertEqual(len(ps.warnings), 3)
        self.assertTrue(any("steam_ticket_pump_cave" in w for w in ps.warnings))
        # Active defaults never overlap, so a default apply is legal.
        self.assertEqual(engine.find_overlaps([h for h in ps.hunks if not h.disabled]), [])
        self.assertEqual(ui.default_selection(ps) & {h.name for h in ps.hunks if h.disabled}, set())

    def test_features_group_hunks_one_per_feature(self):
        ps = ui.load_patch_set()
        self.assertEqual(len(ps.features), 85)
        self.assertEqual(len({f.id for f in ps.features}), 85)
        # Every hunk is claimed by at least one feature; no feature overlaps itself.
        covered = {h.name for f in ps.features for h in f.hunks}
        self.assertEqual(covered, {h.name for h in ps.hunks})
        for f in ps.features:
            self.assertEqual(engine.find_overlaps(f.hunks), [], f.id)
        # One tick expands to the whole feature.
        p41 = ui.select_hunks(ps, ["p41_null_guard"])
        self.assertEqual([h.name for h in p41], ["p41_host_null_guard", "p41_client_null_guard"])
        # Shared disclaimer storage dedupes across the two disclaimer features.
        both = ui.select_hunks(ps, ["loading_disclaimer", "photosensitivity_disclaimer"])
        self.assertEqual(len(both), 5)
        self.assertEqual(len({h.name for h in both}), 5)
        # Defaults: active features on, disabled-by-default features off.
        sel = ui.default_selection(ps)
        self.assertIn("loading_disclaimer", sel)
        self.assertIn("p41_null_guard", sel)
        self.assertNotIn("photosensitivity_disclaimer", sel)
        self.assertNotIn("integrate_skip_sleeping", sel)
        self.assertNotIn("tile_ensure_dedup", sel)
        # Hunk names still resolve directly (CLI --only compatibility).
        self.assertEqual([h.name for h in ui.select_hunks(ps, ["argqueue_min_capacity"])],
                         ["argqueue_min_capacity"])

    def test_engine_default_load_matches_json(self):
        # apply_patch.HUNKS itself now comes from the same JSON files.
        files = engine.load_patch_files()
        self.assertEqual(engine._flat_hunks(files), engine.HUNKS)
        self.assertEqual(engine.declared_sha256(files), engine.EXPECTED_SHA256)


class LenientLoading(unittest.TestCase):
    def test_bad_file_skipped_good_file_loaded(self):
        with tempfile.TemporaryDirectory() as td:
            d = Path(td)
            write_set(d, {"a.json": [H1]})
            (d / "b.json").write_text("{not json")
            ps = ui.load_patch_set([d])
            self.assertEqual([h.name for h in ps.hunks], ["h1"])
            self.assertEqual(len(ps.errors), 1)
            self.assertIn("b.json", ps.errors[0])

    def test_duplicate_name_keeps_first(self):
        dup = hunk_json("h1", 0x1040, b"\xaa", b"\xbb")
        with tempfile.TemporaryDirectory() as td:
            d = write_set(Path(td), {"a.json": [H1], "b.json": [dup]})
            ps = ui.load_patch_set([d])
            self.assertEqual([h.name for h in ps.hunks], ["h1"])
            self.assertEqual(ps.by_name["h1"].va, BASE + 0x1010)
            self.assertTrue(any("duplicate hunk name" in e for e in ps.errors))

    def test_strict_engine_loader_rejects_bad_json(self):
        with tempfile.TemporaryDirectory() as td:
            d = Path(td)
            (d / "bad.json").write_text(json.dumps({"hunks": [{"name": "x"}]}))
            with self.assertRaises(engine.PatchError):
                engine.load_patch_file(d / "bad.json")
            dup = write_set(d / "sub", {"a.json": [H1], "b.json": [H1]})
            with self.assertRaises(engine.PatchError):
                engine.load_patch_files([dup])


class Operations(unittest.TestCase):
    def setUp(self):
        self.td = tempfile.TemporaryDirectory()
        self.addCleanup(self.td.cleanup)
        self.dir = Path(self.td.name)
        write_set(self.dir / "patches", {"a.json": [H1, H2, H3]})
        self.ps = ui.load_patch_set([self.dir / "patches"])
        self.exe = self.dir / "stormworks64.exe"
        self.exe.write_bytes(synthetic())

    def test_default_selection_excludes_disabled_and_overlapper_not_default(self):
        sel = ui.default_selection(self.ps)
        self.assertIn("h1", sel)
        self.assertNotIn("h2", sel)  # disabled
        self.assertIn("h3", sel)     # enabled in JSON, but see overlap test

    def test_apply_default_then_revert_restores(self):
        # h3 overlaps h1, so applying the JSON defaults together must refuse.
        with self.assertRaises(ui.SelectionError):
            ui.run_operation(self.exe, self.ps,
                             sorted(ui.default_selection(self.ps)),
                             applying=True, allow_unknown_hash=True)
        result = ui.run_operation(self.exe, self.ps, ["h1"], applying=True,
                                  allow_unknown_hash=True)
        self.assertTrue(result.changed)
        self.assertTrue(Path(str(self.exe) + ".pre-patch.bak").is_file())
        self.assertEqual(Path(str(self.exe) + ".pre-patch.bak").read_bytes(), synthetic())
        info = ui.inspect_exe(self.exe, self.ps, hunks=[self.ps.by_name["h1"]])
        self.assertEqual(info.states, {"h1": "patched"})
        back = ui.run_operation(self.exe, self.ps, ["h1"], applying=False)
        self.assertEqual(self.exe.read_bytes(), synthetic())
        _ = back

    def test_disabled_hunk_applies_when_explicitly_selected(self):
        ui.run_operation(self.exe, self.ps, ["h2"], applying=True, allow_unknown_hash=True)
        info = ui.inspect_exe(self.exe, self.ps, hunks=[self.ps.by_name["h2"]])
        self.assertEqual(info.states["h2"], "patched")

    def test_hash_guard_refuses_without_flag(self):
        with self.assertRaises(engine.PatchError) as cm:
            ui.run_operation(self.exe, self.ps, ["h1"], applying=True)
        self.assertIn("verified build", str(cm.exception))
        self.assertEqual(self.exe.read_bytes(), synthetic())

    def test_mismatch_and_unknown_selection_refused(self):
        self.exe.write_bytes(put(synthetic(), 0x1010, b"\xb8\x99\x00\x00\x00"))
        with self.assertRaises(ui.SelectionError):
            ui.run_operation(self.exe, self.ps, ["h1"], applying=True, allow_unknown_hash=True)
        with self.assertRaises(ui.SelectionError):
            ui.select_hunks(self.ps, ["nosuchhunk"])
        with self.assertRaises(ui.SelectionError):
            ui.select_hunks(self.ps, [])

    def test_output_copy_leaves_source_alone(self):
        out = self.dir / "copy.exe"
        ui.run_operation(self.exe, self.ps, ["h1"], applying=True,
                         output=out, allow_unknown_hash=True)
        self.assertEqual(self.exe.read_bytes(), synthetic())
        self.assertEqual(ui.inspect_exe(out, self.ps, hunks=[self.ps.by_name["h1"]]).states,
                         {"h1": "patched"})

    def test_already_patched_is_noop(self):
        r1 = ui.run_operation(self.exe, self.ps, ["h1"], applying=True, allow_unknown_hash=True)
        r2 = ui.run_operation(self.exe, self.ps, ["h1"], applying=True, allow_unknown_hash=True)
        self.assertTrue(r1.changed)
        self.assertFalse(r2.changed)
        self.assertEqual(r1.result_sha256, r2.result_sha256)

    def test_va_outside_sections_is_mismatch_not_crash(self):
        far = hunk_json("far", 0x9000, b"\xaa\xbb", b"\xcc\xdd")
        write_set(self.dir / "far", {"far.json": [far]})
        ps = ui.load_patch_set([self.dir / "far"])
        info = ui.inspect_exe(self.exe, ps)
        self.assertEqual(info.overall, "mismatch")
        self.assertEqual(info.states, {"far": "mismatch"})
        with self.assertRaises(ui.SelectionError):
            ui.run_operation(self.exe, ps, ["far"], applying=True, allow_unknown_hash=True)
        # The CLI check on the full shipped set vs a tiny synthetic PE must
        # also report mismatch (exit 2), not traceback.
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            code = engine.main([str(self.exe)], hunks=engine.HUNKS)
        self.assertEqual(code, 2, out.getvalue())

    def test_filter_and_detail(self):
        self.assertEqual(ui.filter_names(self.ps, ""), {"h1", "h2", "h3"})
        self.assertEqual(ui.filter_names(self.ps, "H2"), {"h2"})
        self.assertEqual(ui.filter_names(self.ps, "test h1"), {"h1"})
        text = ui.format_hunk_detail(self.ps.by_name["h2"], self.ps, status="original")
        self.assertIn("h2", text)
        self.assertIn(f"{BASE + 0x1020:#x}", text)
        self.assertIn("disabled", text)
        self.assertIn("e8a0b68fff", text.replace(" ", ""))


class HeadlessMain(unittest.TestCase):
    def run_main(self, args):
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            code = ui.main(args)
        return code, out.getvalue(), err.getvalue()

    def test_find_exe_cli_and_check_autofallback(self):
        with tempfile.TemporaryDirectory() as td:
            d = Path(td)
            exe = d / "stormworks64.exe"
            exe.write_bytes(synthetic())
            custom = write_set(d / "patches", {"a.json": [H1]}) / "a.json"
            with mock.patch.object(ui, "find_stormworks_exe", return_value=exe):
                code, out, _ = self.run_main(["--find-exe"])
                self.assertEqual(code, 0, out)
                self.assertIn(str(exe), out)
                # --check with no --exe falls back to the located exe.
                code, out, _ = self.run_main(["--check", "--patch-file", str(custom)])
                self.assertEqual(code, 0, out)
                self.assertIn(f"auto-found stormworks64.exe: {exe}", out)
                self.assertIn("status: unpatched", out)
            with mock.patch.object(ui, "find_stormworks_exe", return_value=None):
                code, out, err = self.run_main(["--find-exe"])
                self.assertEqual(code, 2, out + err)
                self.assertIn("not found", err)

    def test_pull_cli(self):
        with tempfile.TemporaryDirectory() as td:
            target = Path(td) / "patches"
            fake_result = ui.PullResult(target_dir=target, written=("a.json",),
                                        n_hunks=7, n_features=3, source="GitHub API")
            with mock.patch.object(ui, "pull_patches", return_value=fake_result) as m:
                code, out, err = self.run_main(["--pull", "--patches-dir", str(target)])
            self.assertEqual(code, 0, out + err)
            self.assertIn("pulled 1 patch file(s)", out)
            self.assertIn("7 hunks, 3 features", out)
            self.assertEqual(m.call_args[0][0], target)
            with mock.patch.object(ui, "pull_patches",
                                   side_effect=engine.PatchError("network down")):
                code, out, err = self.run_main(["--pull", "--patches-dir", str(target)])
            self.assertEqual(code, 2, out + err)
            self.assertIn("network down", err)

    def test_version_and_list_cli(self):
        code, out, _ = self.run_main(["--version"])
        self.assertEqual(code, 0, out)
        self.assertIn("85 features", out)
        self.assertIn("481 hunks", out)
        self.assertIn("target sha256", out)
        code, out, _ = self.run_main(["--list"])
        self.assertEqual(code, 0, out)
        self.assertIn("Lua scripting", out)
        self.assertIn("P41 null-holder guards (host + client) [p41_null_guard]", out)
        self.assertIn("argqueue_min_capacity", out)
        self.assertIn("[disabled]", out)

    def test_check_apply_revert_via_patch_file(self):
        with tempfile.TemporaryDirectory() as td:
            d = Path(td)
            pset = write_set(d / "patches", {"a.json": [H1]})
            exe = d / "stormworks64.exe"
            exe.write_bytes(synthetic())
            code, out, err = self.run_main(["--exe", str(exe), "--check",
                                            "--patch-file", str(pset / "a.json")])
            self.assertEqual(code, 0, out + err)
            self.assertIn("status: unpatched", out)
            code, out, err = self.run_main(["--exe", str(exe), "--apply",
                                            "--patch-file", str(pset / "a.json"),
                                            "--allow-unknown-hash"])
            self.assertEqual(code, 0, out + err)
            code, out, _ = self.run_main(["--exe", str(exe), "--check",
                                          "--patch-file", str(pset / "a.json")])
            self.assertEqual(code, 0, out)
            self.assertIn("status: patched", out)
            code, out, err = self.run_main(["--exe", str(exe), "--revert",
                                            "--patch-file", str(pset / "a.json")])
            self.assertEqual(code, 0, out + err)
            self.assertEqual(exe.read_bytes(), synthetic())


class EmbeddedAndExecutable(unittest.TestCase):
    def test_embedded_patches_in_zip(self):
        with tempfile.TemporaryDirectory() as td:
            archive = Path(td) / "app.pyz"
            with zipfile.ZipFile(archive, "w") as zf:
                zf.writestr("apply_patch.py", "# stub\n")
                zf.writestr("hunks/a.json", json.dumps({"id": "a", "title": "A", "hunks": [H1]}))
                zf.writestr("hunks/nested/b.json", json.dumps({"id": "b", "hunks": [H2]}))
            anchor = archive / "apply_patch.py"  # pseudo-path inside the archive
            self.assertTrue(engine.has_embedded_patches(anchor))
            files = engine.embedded_patch_files(anchor)
            self.assertEqual(len(files), 1)  # nested dirs are not globbed
            self.assertEqual([h.name for h in files[0].hunks], ["h1"])
            self.assertEqual(files[0].hunks[0].va, BASE + 0x1010)
        # From the real filesystem there is no embedded archive.
        self.assertFalse(engine.has_embedded_patches())
        self.assertIsNone(engine.embedded_patch_files())

    def test_build_executable_runs(self):
        with tempfile.TemporaryDirectory() as td:
            out = builder.build(Path(td) / "PhysicsWorksPatcher")
            self.assertTrue(out.is_file())
            self.assertTrue(os.access(out, os.X_OK), "built file must be executable")
            self.assertTrue(out.read_bytes().startswith(b"#!/usr/bin/env python3"))
            exe = Path(td) / "stormworks64.exe"
            exe.write_bytes(synthetic())
            r = subprocess.run([str(out), "--help"], capture_output=True, text=True, timeout=30)
            self.assertEqual(r.returncode, 0, r.stderr)
            # Embedded shipped patches load (70 hunks); synthetic PE patterns
            # mismatch, so --check reports mismatch (exit 2), no traceback.
            r = subprocess.run([str(out), "--exe", str(exe), "--check"],
                               capture_output=True, text=True, timeout=30)
            self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
            self.assertIn("481 hunks", r.stdout)
            self.assertNotIn("Traceback", r.stderr)
            # CLI discovery modes need no exe.
            r = subprocess.run([str(out), "--version"], capture_output=True, text=True, timeout=30)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn("481 hunks", r.stdout)
            r = subprocess.run([str(out), "--list"], capture_output=True, text=True, timeout=30)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn("argqueue_min_capacity", r.stdout)
            self.assertIn("[disabled]", r.stdout)
            # --find-exe from the built binary: found on dev machines (0),
            # clean "not found" (2) elsewhere; never a traceback either way.
            r = subprocess.run([str(out), "--find-exe"], capture_output=True, text=True, timeout=30)
            self.assertIn(r.returncode, (0, 2), r.stdout + r.stderr)
            self.assertNotIn("Traceback", r.stderr)
            if r.returncode == 0:
                self.assertTrue(r.stdout.strip().endswith("stormworks64.exe"))
            # CLI apply -> check -> revert round-trip via an external JSON set
            # whose patterns match the synthetic exe.
            custom = write_set(Path(td) / "custom", {"a.json": [H1]}) / "a.json"
            r = subprocess.run([str(out), "--exe", str(exe), "--apply",
                                "--patch-file", str(custom), "--allow-unknown-hash"],
                               capture_output=True, text=True, timeout=30)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn("patched in place", r.stdout)
            self.assertTrue(Path(str(exe) + ".pre-patch.bak").is_file())
            r = subprocess.run([str(out), "--exe", str(exe), "--check",
                                "--patch-file", str(custom)],
                               capture_output=True, text=True, timeout=30)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn("status: patched", r.stdout)
            r = subprocess.run([str(out), "--exe", str(exe), "--revert",
                                "--patch-file", str(custom)],
                               capture_output=True, text=True, timeout=30)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertEqual(exe.read_bytes(), synthetic())
            if not os.environ.get("DISPLAY"):
                self.skipTest("no DISPLAY for GUI-from-executable smoke")
            with self.assertRaises(subprocess.TimeoutExpired):
                subprocess.run([str(out)], capture_output=True, timeout=3)


class FindExe(unittest.TestCase):
    def fake_game(self, library_root: Path) -> Path:
        exe = library_root / "steamapps" / "common" / "Stormworks" / "stormworks64.exe"
        exe.parent.mkdir(parents=True, exist_ok=True)
        exe.write_bytes(b"MZ")
        return exe

    def test_default_steam_tree(self):
        with tempfile.TemporaryDirectory() as td:
            home = Path(td)
            exe = self.fake_game(home / ".local" / "share" / "Steam")
            self.assertEqual(ui.find_stormworks_exe({"HOME": str(home)}), exe)

    def test_libraryfolders_external_library(self):
        with tempfile.TemporaryDirectory() as td:
            home = Path(td)
            main_root = home / ".local" / "share" / "Steam"
            (main_root / "steamapps").mkdir(parents=True)
            external = home / "otherlib"
            exe = self.fake_game(external)
            vdf = ('"libraryfolders"\n{\n  "0"\n  {\n    "path"\t\t"%s"\n  }\n'
                   '  "1"\n  {\n    "path"\t\t"%s"\n  }\n}\n' % (external, main_root))
            (main_root / "steamapps" / "libraryfolders.vdf").write_text(vdf)
            self.assertEqual(ui.find_stormworks_exe({"HOME": str(home)}), exe)

    def test_flatpak_tree(self):
        with tempfile.TemporaryDirectory() as td:
            home = Path(td)
            exe = self.fake_game(home / ".var" / "app" / "com.valvesoftware.Steam"
                                 / ".local" / "share" / "Steam")
            self.assertEqual(ui.find_stormworks_exe({"HOME": str(home)}), exe)

    def test_env_override_wins_and_not_found(self):
        with tempfile.TemporaryDirectory() as td:
            home = Path(td)
            self.fake_game(home / ".local" / "share" / "Steam")
            override = home / "elsewhere" / "stormworks64.exe"
            override.parent.mkdir(parents=True)
            override.write_bytes(b"MZ")
            env = {"HOME": str(home), "PHYSICSWORKS_STORMWORKS_EXE": str(override)}
            self.assertEqual(ui.find_stormworks_exe(env), override)
            self.assertIsNone(ui.find_stormworks_exe({"HOME": str(home / "nohome")}))
            cands = ui.stormworks_candidates(env)
            self.assertEqual(cands[0], override)
            self.assertEqual(len(cands), len(set(cands)))  # deduped

    def test_windows_candidates_from_env(self):
        env = {"HOME": "C:/Users/x", "ProgramFiles(x86)": "C:/Program Files (x86)"}
        cands = [str(c) for c in ui.stormworks_candidates(env, platform="win32")]
        self.assertTrue(any("Program Files (x86)/Steam/steamapps/common/Stormworks/stormworks64.exe" in c
                            for c in cands), cands)


def fake_api_fetcher(files):
    """Fetcher serving a GitHub contents-API listing + per-file downloads."""
    def fetch(url, headers=None):
        if "api.github.com" in url:
            entries = [{"name": n, "download_url": f"https://dl.example/{n}"} for n in files]
            return json.dumps(entries).encode()
        for n, b in files.items():
            if url.endswith("/" + n):
                return b
        raise urllib.error.URLError(f"404 {url}")
    return fetch


def patch_doc_bytes(hunks):
    return json.dumps({"id": "a", "title": "A", "hunks": hunks}).encode()


class PullFromGithub(unittest.TestCase):
    def test_parse_repo_specs(self):
        self.assertEqual(ui._github_spec("Cloud-121/PhysicsWorks", "main"),
                         ("Cloud-121", "PhysicsWorks", "main"))
        self.assertEqual(ui._github_spec("https://github.com/Cloud-121/PhysicsWorks.git", "dev"),
                         ("Cloud-121", "PhysicsWorks", "dev"))
        with mock.patch.dict("os.environ", {"PHYSICSWORKS_GITHUB_REPO": "me/fork",
                                            "PHYSICSWORKS_PATCH_REF": "beta"}):
            self.assertEqual(ui._github_spec(), ("me", "fork", "beta"))

    def test_pull_via_api_installs_validated_set(self):
        with tempfile.TemporaryDirectory() as td:
            target = Path(td) / "patches"
            target.mkdir()
            (target / "a.json").write_text("OLD")
            files = {"a.json": patch_doc_bytes([H1]), "b.json": patch_doc_bytes([H2])}
            result = ui.pull_patches(target, fetcher=fake_api_fetcher(files))
            self.assertEqual(result.source, "GitHub API")
            self.assertEqual(result.written, ("a.json", "b.json"))
            self.assertEqual((result.n_hunks, result.n_features), (2, 2))
            self.assertEqual((target / "a.json").read_bytes(), files["a.json"])
            ps = ui.load_patch_set([target])
            self.assertEqual({h.name for h in ps.hunks}, {"h1", "h2"})

    def test_fetch_raw_fallback_when_api_fails(self):
        def fetch(url, headers=None):
            if "api.github.com" in url:
                raise urllib.error.URLError("api down")
            if url.endswith("/a.json"):
                return patch_doc_bytes([H1])
            raise urllib.error.URLError(f"404 {url}")
        files, source = ui.fetch_patches_from_github(fetcher=fetch, known_names=("a.json", "b.json"))
        self.assertEqual(list(files), ["a.json"])
        self.assertIn("fallback", source)

    def test_invalid_remote_aborts_and_leaves_target_untouched(self):
        with tempfile.TemporaryDirectory() as td:
            target = Path(td) / "patches"
            target.mkdir()
            (target / "a.json").write_text("ORIGINAL")
            files = {"a.json": b"{not json", "b.json": patch_doc_bytes([H2])}
            with self.assertRaises(engine.PatchError):
                ui.pull_patches(target, fetcher=fake_api_fetcher(files))
            self.assertEqual((target / "a.json").read_text(), "ORIGINAL")
            self.assertFalse((target / "b.json").exists())
            self.assertEqual(list(target.glob("*.tmp-pull")), [])

    def test_resolve_pull_target(self):
        with tempfile.TemporaryDirectory() as td:
            d = Path(td)
            self.assertEqual(ui.resolve_pull_target(str(d)), d)
            self.assertEqual(ui.resolve_pull_target(str(d / "a.json")), d)
            with mock.patch.object(ui.engine, "DEFAULT_PATCH_DIR", d / "nope"), \
                    mock.patch.dict("os.environ", {"XDG_DATA_HOME": str(d / "xdg")}):
                self.assertEqual(ui.resolve_pull_target(None),
                                 d / "xdg" / "PhysicsWorks" / "patches")


class GuiSmoke(unittest.TestCase):
    def test_app_builds_and_toggles(self):
        try:
            import tkinter as tk
            from tkinter import filedialog, messagebox, ttk
            root = tk.Tk()
        except Exception as e:  # no display / no tk in this environment
            self.skipTest(f"tk unavailable: {e}")
        try:
            with tempfile.TemporaryDirectory() as td:
                pset = write_set(Path(td) / "patches", {"a.json": [H1, H2]})
                exe = Path(td) / "stormworks64.exe"
                exe.write_bytes(synthetic())
                app = ui.PatchApp(root, tk, ttk, filedialog, messagebox,
                                  patch_paths=[str(pset)], exe_path=str(exe))
                root.update_idletasks()
                # Tree has the group + both hunks; defaults tick only h1.
                self.assertEqual(app.selection, {"h1"})
                self.assertTrue(app.tree.exists("h1"))
                self.assertTrue(app.tree.exists("h2"))
                self.assertEqual(app.tree.set("h2", "status"), "original")
                app._toggle("h2")
                self.assertEqual(app.selection, {"h1", "h2"})
                app._set_selection(set())
                self.assertEqual(app.selection, set())
                app._select_defaults()
                self.assertEqual(app.selection, {"h1"})
                app.tree.selection_set("h1")
                app._show_detail()
                detail = app.detail.get("1.0", "end")
                self.assertIn("h1", detail)
                # Row striping tags alternate by visible order.
                self.assertIn("roweven", app.tree.item("h1")["tags"])
                self.assertIn("rowodd", app.tree.item("h2")["tags"])
        finally:
            root.destroy()

    def _make_root(self):
        try:
            import tkinter as tk
            from tkinter import filedialog, messagebox, ttk
            return tk.Tk(), tk, ttk, filedialog, messagebox
        except Exception as e:
            self.skipTest(f"tk unavailable: {e}")

    def test_shipped_tree_one_row_per_feature(self):
        root, tk, ttk, filedialog, messagebox = self._make_root()
        try:
            with tempfile.TemporaryDirectory() as td:
                exe = Path(td) / "stormworks64.exe"
                exe.write_bytes(synthetic())
                app = ui.PatchApp(root, tk, ttk, filedialog, messagebox,
                                  patch_paths=None, exe_path=str(exe))
                root.update_idletasks()
                groups = app.tree.get_children()
                rows = sum(len(app.tree.get_children(g)) for g in groups)
                self.assertEqual(len(groups), 8)
                self.assertEqual(rows, 85)
                self.assertEqual(len(app.patchset.features), 85)
                self.assertTrue(app.tree.exists("p41_null_guard"))
                self.assertFalse(app.tree.exists("p41_host_null_guard"))
                self.assertIn("p41_null_guard", app.selection)
                self.assertNotIn("photosensitivity_disclaimer", app.selection)
                # Feature detail lists constituent hunks.
                app.tree.selection_set("p41_null_guard")
                app._show_detail()
                detail = app.detail.get("1.0", "end")
                self.assertIn("p41_host_null_guard", detail)
                self.assertIn("p41_client_null_guard", detail)
                self.assertIn("2 hunks", detail.replace("hunks: 2", "2 hunks"))
        finally:
            root.destroy()

    def test_run_defaults_to_patching_original_with_backup(self):
        class FakeMessagebox:
            def __init__(self):
                self.summary = None
                self.errors = []

            def askyesno(self, title, msg):
                self.summary = msg
                return True

            def showerror(self, title, msg):
                self.errors.append(msg)

            def showwarning(self, title, msg):
                self.errors.append(msg)

            def showinfo(self, title, msg):
                pass

        root, tk, ttk, filedialog, _real_msg = self._make_root()
        fake = FakeMessagebox()
        try:
            with tempfile.TemporaryDirectory() as td:
                pset = write_set(Path(td) / "patches", {"a.json": [H1]})
                exe = Path(td) / "stormworks64.exe"
                exe.write_bytes(synthetic())
                app = ui.PatchApp(root, tk, ttk, filedialog, fake,
                                  patch_paths=[str(pset)], exe_path=str(exe))
                root.update_idletasks()
                # Default is in-place: copy mode off, no prefilled -patched path.
                self.assertFalse(app.use_copy_var.get())
                self.assertEqual(app.output_var.get(), "")
                app.allow_unknown_var.set(True)
                app._run(True)
                self.assertEqual(fake.errors, [])
                self.assertIn("ORIGINAL exe in place", fake.summary)
                self.assertIn(str(exe) + ".pre-patch.bak", fake.summary)
                # The original exe itself is patched; no -patched copy created.
                self.assertEqual(ui.inspect_exe(exe, app.patchset).overall, "patched")
                patched_copy = exe.with_name(exe.stem + "-patched" + exe.suffix)
                self.assertFalse(patched_copy.exists())
                # Backup is the untouched original bytes.
                self.assertEqual(Path(str(exe) + ".pre-patch.bak").read_bytes(), synthetic())
                # Ticking copy mode suggests -patched; unticking clears it.
                app.use_copy_var.set(True)
                self.assertTrue(app.output_var.get().endswith("-patched.exe"))
                app.use_copy_var.set(False)
                self.assertEqual(app.output_var.get(), "")
        finally:
            root.destroy()

    def test_pull_button_installs_and_reloads(self):
        class FakeMessagebox:
            def __init__(self):
                self.infos, self.errors = [], []

            def showinfo(self, title, msg):
                self.infos.append(msg)

            def showerror(self, title, msg):
                self.errors.append(msg)

            def showwarning(self, title, msg):
                self.errors.append(msg)

            def askyesno(self, title, msg):
                return True

        root, tk, ttk, filedialog, _real_msg = self._make_root()
        fake = FakeMessagebox()
        try:
            with tempfile.TemporaryDirectory() as td:
                start = write_set(Path(td) / "start", {"a.json": [H1]})
                pulled = Path(td) / "pulled"

                def fake_pull(target_dir, known_names=()):
                    pulled.mkdir(parents=True, exist_ok=True)
                    (pulled / "a.json").write_text(
                        json.dumps({"id": "a", "title": "A", "hunks": [H1]}))
                    return ui.PullResult(pulled, ("a.json",), 1, 1, "fake source")

                exe = Path(td) / "stormworks64.exe"
                exe.write_bytes(synthetic())
                app = ui.PatchApp(root, tk, ttk, filedialog, fake,
                                  patch_paths=[str(start)], exe_path=str(exe))
                root.update_idletasks()
                with mock.patch.object(ui, "pull_patches", side_effect=fake_pull):
                    app._pull_patches()
                    for _ in range(60):
                        root.update()
                        if not app._pull_pending:
                            break
                        time.sleep(0.05)
                self.assertFalse(app._pull_pending)
                self.assertEqual(fake.errors, [])
                self.assertEqual(len(fake.infos), 1)
                self.assertEqual(app.patch_dir_var.get(), str(pulled))
                self.assertTrue(app.tree.exists("h1"))
        finally:
            root.destroy()

    def test_startup_autofind_and_button(self):
        root, tk, ttk, filedialog, messagebox = self._make_root()
        try:
            with tempfile.TemporaryDirectory() as td:
                pset = write_set(Path(td) / "patches", {"a.json": [H1, H2]})
                exe = Path(td) / "stormworks64.exe"
                exe.write_bytes(synthetic())
                # Startup: no exe given -> auto-find populates the entry.
                with mock.patch.object(ui, "find_stormworks_exe", return_value=exe):
                    app = ui.PatchApp(root, tk, ttk, filedialog, messagebox,
                                      patch_paths=[str(pset)])
                    root.update_idletasks()
                    self.assertEqual(app.exe_var.get(), str(exe))
                    self.assertIsNotNone(app.info)
                # Button handler re-runs the search and switches to the hit.
                other = Path(td) / "other.exe"
                other.write_bytes(synthetic())
                with mock.patch.object(ui, "find_stormworks_exe", return_value=other):
                    app._auto_find_exe()
                self.assertEqual(app.exe_var.get(), str(other))
        finally:
            root.destroy()


if __name__ == "__main__":
    unittest.main()
