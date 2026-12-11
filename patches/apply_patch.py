#!/usr/bin/env python3
"""Apply/revert the PhysicsWorks performance patches for stormworks64.exe.

Patch definitions are data: hunks/*.json next to this file (loaded at import
as HUNKS; see the loader section below and patches/README.md). Each hunk was
relocated and re-verified against the build it targets (SHA-256
EXPECTED_SHA256 / the files' target_sha256); see patches/README.md for the
evidence mapping. patch_ui.py is a GUI front-end over the same loader.

Usage:
    python3 patches/apply_patch.py <stormworks64.exe>                 # check only
    python3 patches/apply_patch.py <stormworks64.exe> --apply         # patch in place (makes .pre-patch.bak)
    python3 patches/apply_patch.py <stormworks64.exe> --apply --output <copy>
    python3 patches/apply_patch.py <stormworks64.exe> --revert        # undo, in place
    python3 patches/apply_patch.py <exe> --patches-dir DIR --apply    # load patches from elsewhere

Exit codes: 0 ok / already in desired state, 2 byte-pattern mismatch,
3 refusing (unknown hash without --allow-unknown-hash, or read-only target).
"""
import argparse
import hashlib
import json
import os
import struct
import sys
import zipfile
from dataclasses import dataclass
from pathlib import Path

# Build the shipped hunks were relocated and verified against (2026-12-09
# install). Patch JSON files declare the same hash as target_sha256; when a
# custom set declares one, that value is the hash guard instead.
EXPECTED_SHA256 = "ef7b6b1e688d13a0a8aeb70155ec972a36719deb0277d8540d4930af50e04df5"

# GOAL.md hard constraint: the read-only analysis copy is never modified in place.
READONLY_PREFIX = "/root/stormworks-re/game"


class PatchError(Exception):
    pass


@dataclass(frozen=True)
class Hunk:
    """One byte replacement at a VA. `context` spans are verify-only (must match
    in both states); they are never written."""
    name: str
    va: int
    old: bytes
    new: bytes
    description: str
    context: tuple = ()  # tuple[tuple[int, bytes], ...]
    disabled: bool = False  # excluded from default apply/revert; still usable via --only
    group: str = ""  # id of the JSON file this hunk came from ("" when built in code)

    def __post_init__(self):
        if len(self.old) != len(self.new) or self.old == self.new:
            raise PatchError(f"hunk {self.name}: old/new must be equal-length and differ")


# ---------------------------------------------------------------------------
# Patch definitions are data, not code: they live in hunks/*.json next to
# this file and are loaded at import time (HUNKS below). Add a patch by
# dropping a new JSON file in that directory -- no Python changes needed;
# patch_ui.py (and --patches-dir/--patch-file here) pick it up.
#
# File schema (one JSON object per file):
#   {"id": "lua", "title": "Lua scripting", "description": "...",
#    "notes": "...", "target_sha256": "<64 hex, optional>",
#    "features": [{"id": "lua_argqueue", "title": "Arg-queue ...",
#                  "hunks": ["argqueue_min_capacity"]}],
#    "hunks": [{"name": "argqueue_min_capacity", "index": 0,
#               "va": "0x140936429", "old": "<hex>", "new": "<hex>",
#               "description": "...", "disabled": false,
#               "context": [{"va": "0x...", "bytes": "<hex>"}, ...]}]}
# `va` may be an int or a "0x..." string; `index` (optional) fixes the flat
# HUNKS ordering across files. See patches/README.md ("Patch JSON files").
# ---------------------------------------------------------------------------

def _default_patch_dir() -> Path:
    frozen_dir = getattr(sys, "_MEIPASS", None)  # PyInstaller onefile extraction dir
    if frozen_dir:
        return Path(frozen_dir) / "hunks"
    return Path(__file__).resolve().parent / "hunks"


DEFAULT_PATCH_DIR = _default_patch_dir()
# Note: inside the single-file zipapp executable (patches/build_executable.py)
# __file__ is a pseudo-path inside the archive and DEFAULT_PATCH_DIR does not
# exist on disk; embedded_patch_files() below loads hunks/*.json from there.


@dataclass(frozen=True)
class FeatureDef:
    """A selectable feature: hunks that belong together (e.g. a trampoline
    and its cave) presented as one choice in the UI/CLI. `hunks` are hunk
    names in the same file; a hunk may be shared by several features (the
    disclaimer storage is shared by both disclaimer features) and is
    de-duplicated when a selection is resolved. `disabled=None` means
    "disabled iff every hunk is disabled"."""
    id: str
    title: str
    hunks: tuple = ()
    description: str = ""
    disabled: object = None  # bool | None


@dataclass(frozen=True)
class PatchFile:
    """One loaded JSON patch file: its hunks plus display metadata.
    `indexes` is parallel to `hunks` (explicit JSON index or None)."""
    path: Path
    id: str
    title: str
    hunks: tuple = ()
    indexes: tuple = ()
    description: str = ""
    notes: str = ""
    target_sha256: object = None  # str | None
    features: tuple = ()  # tuple[FeatureDef, ...] as declared in the JSON


def _parse_int(value, what: str) -> int:
    if isinstance(value, bool):
        raise PatchError(f"{what}: expected an integer address, got {value!r}")
    if isinstance(value, int):
        return value
    if isinstance(value, str):
        s = value.strip()
        try:
            return int(s, 16) if s.lower().startswith("0x") else int(s, 10)
        except ValueError:
            pass
    raise PatchError(f"{what}: expected an integer or '0x...' string, got {value!r}")


def _parse_hex(value, what: str) -> bytes:
    if not isinstance(value, str):
        raise PatchError(f"{what}: expected a hex string, got {type(value).__name__}")
    s = "".join(value.split())
    if s.lower().startswith("0x"):
        s = s[2:]
    try:
        out = bytes.fromhex(s)
    except ValueError as e:
        raise PatchError(f"{what}: invalid hex: {e}")
    if not out:
        raise PatchError(f"{what}: empty byte string")
    return out


def _context_from_json(raw, what: str) -> tuple:
    if raw is None:
        return ()
    if not isinstance(raw, list):
        raise PatchError(f"{what}: 'context' must be a list")
    out = []
    for i, entry in enumerate(raw):
        if isinstance(entry, dict):
            cva = _parse_int(entry.get("va"), f"{what} context[{i}] va")
            cbytes = _parse_hex(entry.get("bytes", entry.get("bytes_hex", entry.get("hex"))),
                                f"{what} context[{i}] bytes")
        elif isinstance(entry, (list, tuple)) and len(entry) == 2:
            cva = _parse_int(entry[0], f"{what} context[{i}] va")
            cbytes = _parse_hex(entry[1], f"{what} context[{i}] bytes")
        else:
            raise PatchError(f"{what} context[{i}]: expected {{'va': ..., 'bytes': ...}} or [va, hex]")
        out.append((cva, cbytes))
    return tuple(out)


def _hunk_from_json(entry, group: str, what: str) -> Hunk:
    if not isinstance(entry, dict):
        raise PatchError(f"{what}: hunk must be an object")
    name = entry.get("name")
    if not isinstance(name, str) or not name:
        raise PatchError(f"{what}: hunk needs a non-empty 'name'")
    what = f"{what} hunk {name!r}"
    for field in ("va", "old", "new"):
        if field not in entry:
            raise PatchError(f"{what}: missing {field!r}")
    disabled = entry.get("disabled", False)
    if not isinstance(disabled, bool):
        raise PatchError(f"{what}: 'disabled' must be true/false")
    return Hunk(
        name=name,
        va=_parse_int(entry["va"], f"{what} va"),
        old=_parse_hex(entry["old"], f"{what} old"),
        new=_parse_hex(entry["new"], f"{what} new"),
        description=str(entry.get("description", "")),
        context=_context_from_json(entry.get("context"), what),
        disabled=disabled,
        group=group,
    )


def _patch_file_from_doc(doc, path) -> PatchFile:
    """Validate one parsed patch JSON document. Raises PatchError."""
    path = Path(path)
    what = f"{path}"
    if not isinstance(doc, dict) or not isinstance(doc.get("hunks"), list) or not doc["hunks"]:
        raise PatchError(f"{what}: expected an object with a non-empty 'hunks' list")
    gid = str(doc.get("id") or path.stem)
    sha = doc.get("target_sha256")
    if sha is not None:
        sha = str(sha).lower()
        if len(sha) != 64 or any(c not in "0123456789abcdef" for c in sha):
            raise PatchError(f"{what}: 'target_sha256' must be 64 hex chars")
    indexed = []
    for i, entry in enumerate(doc["hunks"]):
        hunk = _hunk_from_json(entry, gid, f"{what} hunks[{i}]")
        idx = entry.get("index") if isinstance(entry, dict) else None
        if idx is not None and (isinstance(idx, bool) or not isinstance(idx, int)):
            raise PatchError(f"{what} hunk {hunk.name!r}: 'index' must be an integer")
        indexed.append((idx, i, hunk))
    indexed.sort(key=lambda t: (t[0] is None, t[0] if t[0] is not None else 0, t[1]))
    hunks = tuple(h for _, _, h in indexed)
    features = _features_from_json(doc.get("features"), {h.name for h in hunks}, what)
    return PatchFile(path=path, id=gid, title=str(doc.get("title") or gid),
                     hunks=hunks,
                     indexes=tuple(idx for idx, _, _ in indexed),
                     description=str(doc.get("description", "")),
                     notes=str(doc.get("notes", "")), target_sha256=sha,
                     features=features)


def _features_from_json(raw, hunk_names, what: str) -> tuple:
    if raw is None:
        return ()
    if not isinstance(raw, list):
        raise PatchError(f"{what}: 'features' must be a list")
    out, seen_ids = [], set()
    for i, entry in enumerate(raw):
        fwhat = f"{what} features[{i}]"
        if not isinstance(entry, dict):
            raise PatchError(f"{fwhat}: feature must be an object")
        fid = entry.get("id")
        if not isinstance(fid, str) or not fid:
            raise PatchError(f"{fwhat}: feature needs a non-empty 'id'")
        if fid in seen_ids:
            raise PatchError(f"{fwhat}: duplicate feature id {fid!r}")
        seen_ids.add(fid)
        fwhat = f"{what} feature {fid!r}"
        names = entry.get("hunks")
        if not isinstance(names, list) or not names or not all(isinstance(n, str) for n in names):
            raise PatchError(f"{fwhat}: 'hunks' must be a non-empty list of hunk names")
        if len(names) != len(set(names)):
            raise PatchError(f"{fwhat}: duplicate hunk names in feature")
        unknown = [n for n in names if n not in hunk_names]
        if unknown:
            raise PatchError(f"{fwhat}: unknown hunk(s) in same file: {', '.join(unknown)}")
        disabled = entry.get("disabled")
        if disabled is not None and not isinstance(disabled, bool):
            raise PatchError(f"{fwhat}: 'disabled' must be true/false")
        out.append(FeatureDef(id=fid, title=str(entry.get("title") or fid),
                              hunks=tuple(names),
                              description=str(entry.get("description", "")),
                              disabled=disabled))
    return tuple(out)


def load_patch_file(path) -> PatchFile:
    """Load and validate one patch JSON file. Raises PatchError."""
    path = Path(path)
    try:
        doc = json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        raise PatchError(f"{path}: no such file")
    except json.JSONDecodeError as e:
        raise PatchError(f"{path}: invalid JSON: {e}")
    return _patch_file_from_doc(doc, path)


def _find_archive(anchor):
    """If `anchor` (a module __file__) lives inside a zip archive (the
    single-file executable), return (archive_path, in-archive dir prefix)."""
    anchor = Path(anchor).resolve()
    for parent in anchor.parents:
        if parent.is_file() and zipfile.is_zipfile(parent):
            inside = anchor.parent.relative_to(parent)
            prefix = "" if str(inside) == "." else inside.as_posix() + "/"
            return parent, prefix
    return None


def _embedded_names(zf, prefix):
    base = prefix + "hunks/"
    return sorted(n for n in zf.namelist()
                  if n.startswith(base) and n.endswith(".json") and "/" not in n[len(base):])


def has_embedded_patches(anchor=None) -> bool:
    found = _find_archive(anchor or __file__)
    if not found:
        return False
    archive, prefix = found
    with zipfile.ZipFile(archive) as zf:
        return bool(_embedded_names(zf, prefix))


def embedded_patch_files(anchor=None):
    """Patch files embedded as hunks/*.json in the archive containing this
    module (zipapp executable), or None when not running from an archive.
    Raises PatchError if an embedded file is malformed."""
    found = _find_archive(anchor or __file__)
    if not found:
        return None
    archive, prefix = found
    files = []
    with zipfile.ZipFile(archive) as zf:
        for name in _embedded_names(zf, prefix):
            what = f"{archive}:{name}"
            try:
                doc = json.loads(zf.read(name).decode("utf-8"))
            except (json.JSONDecodeError, UnicodeDecodeError) as e:
                raise PatchError(f"{what}: invalid JSON: {e}")
            files.append(_patch_file_from_doc(doc, Path(what)))
    return tuple(files) if files else None


def _expand_patch_paths(paths) -> list:
    files = []
    for p in paths:
        p = Path(p)
        if p.is_dir():
            files.extend(sorted(p.glob("*.json")))
        else:
            files.append(p)
    return files


def _check_patch_files(files) -> None:
    """Cross-file invariants: unique hunk names/indexes/feature ids, one
    target hash."""
    seen_names, seen_idx, seen_features, shas = {}, {}, {}, {}
    for f in files:
        if f.target_sha256:
            shas.setdefault(f.target_sha256, []).append(f.path)
        for feat in f.features:
            if feat.id in seen_features:
                raise PatchError(f"duplicate feature id {feat.id!r} in {seen_features[feat.id]} and {f.path}")
            seen_features[feat.id] = f.path
        for h, idx in zip(f.hunks, f.indexes):
            if h.name in seen_names:
                raise PatchError(f"duplicate hunk name {h.name!r} in {seen_names[h.name]} and {f.path}")
            seen_names[h.name] = f.path
            if idx is not None:
                if idx in seen_idx:
                    raise PatchError(f"duplicate hunk index {idx} ({seen_idx[idx]}) and {f.path} hunk {h.name!r}")
                seen_idx[idx] = f"{f.path} hunk {h.name!r}"
    if len(shas) > 1:
        detail = "; ".join(f"{sha[:12]}... in {[str(p) for p in ps]}" for sha, ps in shas.items())
        raise PatchError(f"patch files disagree on target_sha256: {detail}")


def load_patch_files(paths=None) -> tuple:
    """Load patch files (files and/or directories), enforcing the cross-file
    invariants. With no paths, loads DEFAULT_PATCH_DIR -- or, inside the
    single-file executable where that directory is not on disk, the patches
    embedded in the archive (see build_executable.py)."""
    if paths is None and not DEFAULT_PATCH_DIR.is_dir():
        embedded = embedded_patch_files()
        if embedded:
            _check_patch_files(embedded)
            return embedded
        paths = [DEFAULT_PATCH_DIR]
    elif paths is None:
        paths = [DEFAULT_PATCH_DIR]
    elif isinstance(paths, (str, Path)):
        paths = [paths]
    files = tuple(load_patch_file(p) for p in _expand_patch_paths(paths))
    if not files:
        raise PatchError(f"no patch JSON files found in {list(paths)}")
    _check_patch_files(files)
    return files


def _flat_hunks(files) -> tuple:
    """All hunks in canonical flat order: by JSON `index` (unindexed last, in
    file order) -- the historical HUNKS ordering tests/README refer to."""
    flat = []
    for fi, f in enumerate(files):
        for pos, (idx, h) in enumerate(zip(f.indexes, f.hunks)):
            flat.append(((idx is None, idx if idx is not None else 0, fi, pos), h))
    flat.sort(key=lambda t: t[0])
    return tuple(h for _, h in flat)


def load_hunks(paths=None) -> tuple:
    return _flat_hunks(load_patch_files(paths))


def default_patch_files() -> list:
    return sorted(DEFAULT_PATCH_DIR.glob("*.json"))


def declared_sha256(files):
    """The single target_sha256 declared by the files, or None."""
    for f in files:
        if f.target_sha256:
            return f.target_sha256
    return None


def find_overlaps(hunks) -> list:
    """Pairs of hunks whose replaced spans overlap. Applying both would make
    the later write silently win (each state check runs against the original
    bytes), so callers must refuse such a selection. Cave hunks parked in the
    same padding gap by different proposals trip this on purpose."""
    ordered = sorted(hunks, key=lambda h: h.va)
    pairs = []
    for a, b in zip(ordered, ordered[1:]):
        if b.va < a.va + len(a.old):
            pairs.append((a, b))
    return pairs


# Loaded at import: the shipped set in hunks/*.json next to this file.
HUNKS = load_hunks()



@dataclass(frozen=True)
class Section:
    name: str
    va: int        # RVA
    vsize: int
    rawsize: int
    rawptr: int


def parse_pe(data: bytes):
    """Return (imagebase, [Section]) for a PE32+ image, or raise PatchError."""
    if len(data) < 0x40 or data[0:2] != b"MZ":
        raise PatchError("not an MZ/PE file")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise PatchError("missing PE signature")
    numsec = struct.unpack_from("<H", data, pe + 6)[0]
    optsize = struct.unpack_from("<H", data, pe + 20)[0]
    opt = pe + 24
    if struct.unpack_from("<H", data, opt)[0] != 0x20B:
        raise PatchError("expected PE32+ (optional magic 0x20b)")
    imagebase = struct.unpack_from("<Q", data, opt + 24)[0]
    sections = []
    for i in range(numsec):
        off = opt + optsize + 40 * i
        name = data[off:off + 8].rstrip(b"\0").decode("ascii", "replace")
        vsize, va, rawsize, rawptr = struct.unpack_from("<IIII", data, off + 8)
        sections.append(Section(name, va, vsize, rawsize, rawptr))
    return imagebase, sections


def va_to_offset(va: int, imagebase: int, sections) -> int:
    rva = va - imagebase
    for s in sections:
        if s.va <= rva < s.va + s.rawsize:
            return s.rawptr + (rva - s.va)
    raise PatchError(f"VA {va:#x} is not in any section's raw data")


def read_at(data: bytes, va: int, length: int, imagebase: int, sections) -> bytes:
    off = va_to_offset(va, imagebase, sections)
    return data[off:off + length]


def hunk_state(data: bytes, hunk: Hunk, imagebase: int, sections) -> str:
    try:
        cur = read_at(data, hunk.va, len(hunk.old), imagebase, sections)
        if cur != hunk.old and cur != hunk.new:
            return "mismatch"
        for cva, cbytes in hunk.context:
            if read_at(data, cva, len(cbytes), imagebase, sections) != cbytes:
                return "mismatch"
    except PatchError:
        return "mismatch"  # VA (or a context VA) is outside the image sections
    return "original" if cur == hunk.old else "patched"


def patch_status(data: bytes, hunks=HUNKS):
    """Return (overall, {hunk_name: state}); overall is unpatched|patched|mixed|mismatch|error."""
    try:
        imagebase, sections = parse_pe(data)
    except PatchError:
        return "error", {}
    states = {h.name: hunk_state(data, h, imagebase, sections) for h in hunks}
    vals = set(states.values())
    if "mismatch" in vals:
        overall = "mismatch"
    elif vals == {"original"}:
        overall = "unpatched"
    elif vals == {"patched"}:
        overall = "patched"
    else:
        overall = "mixed"
    return overall, states


def _transform(data: bytes, hunks, from_state: str, verb: str) -> bytes:
    """Move every hunk from from_state to the other state. Hunks already in the
    target state are left alone, so a partially patched exe (e.g. v1 hunks
    applied, v2 hunks not yet) can be completed/reverted incrementally.
    Any hunk in an unexpected state (mismatch) aborts the whole transform."""
    imagebase, sections = parse_pe(data)
    out = bytearray(data)
    for h in hunks:
        state = hunk_state(data, h, imagebase, sections)
        if state == from_state:
            off = va_to_offset(h.va, imagebase, sections)
            replacement = h.new if from_state == "original" else h.old
            out[off:off + len(replacement)] = replacement
        elif state not in ("original", "patched"):
            raise PatchError(f"{verb}: hunk {h.name} is {state!r} (bytes at {h.va:#x}: {read_at(data, h.va, len(h.old), imagebase, sections).hex(' ')})")
    return bytes(out)


def apply_patches(data: bytes, hunks=HUNKS) -> bytes:
    return _transform(data, hunks, "original", "apply")


def revert_patches(data: bytes, hunks=HUNKS) -> bytes:
    return _transform(data, hunks, "patched", "revert")


def sha256_hex(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _refuse_readonly(path: Path) -> bool:
    resolved = str(path.resolve())
    return resolved == READONLY_PREFIX or resolved.startswith(READONLY_PREFIX + "/")


def _write_atomic(path: Path, payload: bytes, mode: int) -> None:
    tmp = path.with_name(path.name + ".tmp-patch")
    try:
        tmp.write_bytes(payload)
        os.chmod(tmp, mode)
        os.replace(tmp, path)
    except BaseException:
        if tmp.exists():
            tmp.unlink()
        raise


@dataclass(frozen=True)
class CommitResult:
    written: Path
    backup: object = None  # Path | None (in-place apply only)
    kept_existing_backup: bool = False


def hash_guard_refusal(digest: str, vals, expected_sha256: str, allow_unknown_hash: bool):
    """Refusal message for applying to a pristine exe of an unverified build,
    or None. On a partially patched exe the exact byte patterns + contexts
    are the guard (the hash necessarily differs once any hunk is applied)."""
    if vals == {"original"} and digest != expected_sha256 and not allow_unknown_hash:
        return (f"sha256 {digest} != verified build {expected_sha256}.\n"
                "Pass --allow-unknown-hash only if you have confirmed the byte patterns "
                "above still match your build (e.g. after a Steam update).")
    return None


def commit_result(path, data: bytes, result: bytes, hunks, *, applying: bool,
                  output=None, backup_suffix=".pre-patch.bak") -> CommitResult:
    """Write `result` to an output copy or in place over `path` (with the
    .pre-patch.bak backup guard for in-place apply). Shared by main() and
    patch_ui.py so both enforce identical safety rules. Raises PatchError."""
    path = Path(path)
    src_mode = path.stat().st_mode & 0o7777
    if output is not None:
        out = Path(output)
        if out.resolve() == path.resolve():
            raise PatchError("--output must differ from the exe path (in-place apply with --apply only)")
        _write_atomic(out, result, src_mode)
        return CommitResult(out)
    if _refuse_readonly(path):
        raise PatchError(f"refusing to modify anything under {READONLY_PREFIX} (read-only analysis copy, GOAL.md)")
    backup, kept = None, False
    if applying:
        backup = path.with_name(path.name + backup_suffix)
        if backup.exists():
            # A pre-existing backup is only kept if it is itself a fully
            # unpatched copy (exactly what an earlier partial apply leaves
            # behind), so --revert can still restore the original.
            backup_overall, _ = patch_status(backup.read_bytes(), hunks)
            if backup_overall != "unpatched":
                raise PatchError(f"backup exists but is not a clean unpatched copy (status {backup_overall!r}); "
                                 f"refusing to overwrite: {backup}\nRevert first (--revert), or move/delete that backup yourself.")
            kept = True
        else:
            backup.write_bytes(data)
    _write_atomic(path, result, src_mode)
    return CommitResult(path, backup, kept)


def main(argv=None, hunks=None) -> int:
    ap = argparse.ArgumentParser(description="PhysicsWorks stormworks64.exe patcher (see patches/README.md)")
    ap.add_argument("exe", help="path to stormworks64.exe")
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--apply", action="store_true", help="apply the patch")
    mode.add_argument("--revert", action="store_true", help="remove the patch")
    ap.add_argument("--output", help="with --apply/--revert: write the result to this copy instead of modifying EXE in place")
    ap.add_argument("--only", action="append", metavar="NAME",
                    help="restrict to hunk(s) with this name (repeatable); default: all hunks")
    ap.add_argument("--allow-unknown-hash", action="store_true",
                    help="apply even if the exe SHA-256 differs from the verified build (byte patterns must still match exactly)")
    ap.add_argument("--backup-suffix", default=".pre-patch.bak", help="backup suffix for in-place apply (default .pre-patch.bak)")
    ap.add_argument("--patches-dir", help="directory of patch JSON files (default: hunks/ next to apply_patch.py)")
    ap.add_argument("--patch-file", action="append", metavar="JSON",
                    help="patch JSON file to load (repeatable); combined with --patches-dir if both given")
    args = ap.parse_args(argv)

    expected = EXPECTED_SHA256
    if args.patches_dir or args.patch_file:
        paths = ([args.patches_dir] if args.patches_dir else []) + list(args.patch_file or [])
        try:
            files = load_patch_files(paths)
        except PatchError as e:
            print(f"error: {e}", file=sys.stderr)
            return 2
        hunks = _flat_hunks(files)
        expected = declared_sha256(files) or EXPECTED_SHA256
        print(f"loaded {len(hunks)} hunks from {', '.join(str(f.path) for f in files)}")
    elif hunks is None:
        hunks = HUNKS
    if args.only:
        known = {h.name for h in hunks}
        unknown = [n for n in args.only if n not in known]
        if unknown:
            print(f"error: unknown hunk name(s): {', '.join(unknown)} (known: {', '.join(sorted(known))})", file=sys.stderr)
            return 2
        hunks = tuple(h for h in hunks if h.name in args.only)
        print(f"--only: restricting to {', '.join(h.name for h in hunks)}")
    else:
        skipped = [h.name for h in hunks if h.disabled]
        if skipped:
            print(f"skipping disabled hunks: {', '.join(skipped)} (use --only to apply them explicitly)")
        hunks = tuple(h for h in hunks if not h.disabled)

    overlaps = find_overlaps(hunks)
    if overlaps:
        detail = "; ".join(f"{a.name} ({a.va:#x}+{len(a.old)}B) overlaps {b.name} ({b.va:#x}+{len(b.old)}B)"
                            for a, b in overlaps)
        print(f"error: refusing overlapping hunk selection: {detail}", file=sys.stderr)
        return 2

    path = Path(args.exe)
    if not path.is_file():
        print(f"error: no such file: {path}", file=sys.stderr)
        return 2
    data = path.read_bytes()
    try:
        imagebase, sections = parse_pe(data)
    except PatchError as e:
        print(f"error: {e}", file=sys.stderr)
        return 2
    overall, states = patch_status(data, hunks)
    digest = sha256_hex(data)
    print(f"exe: {path}")
    print(f"sha256: {digest}" + ("  (matches verified build)" if digest == expected else "  (NOT the verified build)"))
    for h in hunks:
        try:
            off = va_to_offset(h.va, imagebase, sections)
            offs = f"file offset {off:#x}"
        except PatchError:
            offs = "file offset n/a"
        print(f"  {h.name}: {states.get(h.name, 'error')}  VA {h.va:#x} ({offs})  {h.description}")

    vals = set(states.values())
    if not args.apply and not args.revert:
        bad = overall in ("mismatch", "error")
        print(f"status: {overall}" + ("  <- pattern mismatch, will not patch" if bad else ""))
        return 2 if bad else 0

    if "mismatch" in vals or "error" in vals:
        print(f"error: patch status is {overall!r} (states={states}); refusing to {'apply' if args.apply else 'revert'}", file=sys.stderr)
        return 2
    if args.apply and vals == {"patched"}:
        print("already patched; nothing to do")
        return 0
    if args.revert and vals == {"original"}:
        print("already unpatched; nothing to do")
        return 0

    if args.apply:
        refusal = hash_guard_refusal(digest, vals, expected, args.allow_unknown_hash)
        if refusal:
            print(f"error: {refusal}", file=sys.stderr)
            return 3

    result = apply_patches(data, hunks) if args.apply else revert_patches(data, hunks)
    try:
        commit = commit_result(path, data, result, hunks, applying=args.apply,
                               output=args.output, backup_suffix=args.backup_suffix)
    except PatchError as e:
        print(f"error: {e}", file=sys.stderr)
        return 3
    if args.output:
        print(f"{'patched' if args.apply else 'reverted'} copy written: {commit.written}")
    else:
        if commit.kept_existing_backup:
            print(f"keeping existing backup of the original exe: {commit.backup}")
        elif commit.backup is not None:
            print(f"backup of original exe written: {commit.backup}")
        print(f"{path} {'patched' if args.apply else 'reverted'} in place (original exe)")
    print(f"result sha256: {sha256_hex(result)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
