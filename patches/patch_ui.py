#!/usr/bin/env python3
"""Graphical (and headless) front-end for the PhysicsWorks patcher.

Patches are loaded from JSON files (by default patches/hunks/*.json, the
same files apply_patch.py loads -- see patches/README.md for the schema).
Pick a stormworks64.exe, tick the hunks you want, and Apply/Revert. The
safety rules are the CLI's, because this module only drives
apply_patch.py's loader/transform/writer: byte-pattern + context
verification, verified-build hash guard, .pre-patch.bak backup, atomic
writes, and refusal to touch the read-only analysis copy.

Usage (GUI is the default with no mode flag; the same file is the CLI):
    python3 patches/patch_ui.py                       # GUI
    python3 patches/patch_ui.py /path/to/stormworks64.exe --patches-dir DIR
    python3 patches/patch_ui.py --list                # CLI: list loaded patches
    python3 patches/patch_ui.py --version             # CLI: patch-set summary
    python3 patches/patch_ui.py --exe EXE --check     # CLI: patch status
    python3 patches/patch_ui.py --exe EXE --apply [--only NAME ...]
            [--output COPY] [--allow-unknown-hash]    # CLI: apply (or --revert)
    python3 patches/patch_ui.py --find-exe            # CLI: locate stormworks64.exe in Steam libraries
    python3 patches/patch_ui.py --pull                # CLI: download latest patches from GitHub
With no --exe, the GUI's Auto-find button (and headless --check/--apply)
search standard Steam install locations; $PHYSICSWORKS_STORMWORKS_EXE
overrides the search.

Stdlib only (tkinter for the GUI). The core functions (load_patch_set,
inspect_exe, run_operation) need no display and are covered by
test_patch_ui.py.
"""
import argparse
import json
import os
import queue
import re
import sys
import tempfile
import threading
import urllib.error
import urllib.parse
import urllib.request
from dataclasses import dataclass, replace
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import apply_patch as engine  # noqa: E402


class SelectionError(engine.PatchError):
    """The requested hunk selection cannot be applied (unknown/empty/
    overlapping/mismatched). Subclasses PatchError so GUI code catches both."""


@dataclass(frozen=True)
class Feature:
    """One selectable choice in the UI/CLI: a logical fix grouping the hunks
    that belong together (a trampoline and its cave, all sites of one idea).
    Solo fallback features (id == hunk name) cover hunks no JSON feature
    claims. A hunk may be shared by several features (deduped on select)."""
    id: str
    title: str
    hunks: tuple = ()
    description: str = ""
    disabled: bool = False
    file: object = None  # engine.PatchFile | None


@dataclass(frozen=True)
class PatchSet:
    """All patch JSON files loaded (leniently) plus cross-file diagnostics."""
    files: tuple = ()          # tuple[engine.PatchFile, ...]
    hunks: tuple = ()          # flat, canonical order (engine._flat_hunks)
    features: tuple = ()       # tuple[Feature, ...] -- the selectable units
    errors: tuple = ()         # per-file load problems (those files skipped)
    warnings: tuple = ()       # e.g. overlapping hunks that can't co-select
    expected_sha256: str = engine.EXPECTED_SHA256
    declared_sha256: object = None  # str | None, as declared by the files

    @property
    def by_name(self):
        return {h.name: h for h in self.hunks}

    @property
    def by_feature(self):
        return {f.id: f for f in self.features}

    def file_for(self, hunk):
        for f in self.files:
            if any(h.name == hunk.name for h in f.hunks):
                return f
        return None

    def title_for(self, hunk):
        f = self.file_for(hunk)
        return f.title if f else (hunk.group or "?")


def _expand(paths) -> list:
    files = []
    for p in paths:
        p = Path(p)
        files.extend(sorted(p.glob("*.json")) if p.is_dir() else [p])
    return files


EMBEDDED_LABEL = "(embedded patches in executable)"


def load_patch_set(paths=None) -> PatchSet:
    """Load patch JSON files/directories leniently: a bad file is recorded in
    `errors` and skipped instead of aborting the whole set (the GUI shows
    the problems; headless mode refuses to run when errors is non-empty).
    With no paths, uses the default hunks/ directory -- or, inside the
    single-file executable, the patches embedded in the archive."""
    errors, loaded = [], []
    if paths is None and not engine.DEFAULT_PATCH_DIR.is_dir():
        try:
            loaded = list(engine.embedded_patch_files() or [])
        except engine.PatchError as e:
            errors.append(str(e))
    if not loaded and not errors:
        if paths is None:
            paths = engine.default_patch_files()
        elif isinstance(paths, (str, Path)):
            paths = [paths]
        for path in _expand(paths):
            try:
                loaded.append(engine.load_patch_file(path))
            except engine.PatchError as e:
                errors.append(str(e))
    files, seen_names, seen_idx, shas = [], {}, {}, []
    for f in loaded:
        path = f.path
        # Drop duplicate-name hunks (keep the first definition) and
        # de-index duplicate indexes, recording an error either way.
        keep_h, keep_i = [], []
        for idx, h in zip(f.indexes, f.hunks):
            if h.name in seen_names:
                errors.append(f"duplicate hunk name {h.name!r} in {seen_names[h.name]} and {path} (keeping first)")
                continue
            seen_names[h.name] = path
            if idx is not None and idx in seen_idx:
                errors.append(f"duplicate hunk index {idx} ({seen_idx[idx]}) and {path} hunk {h.name!r} (unindexed)")
                idx = None
            if idx is not None:
                seen_idx[idx] = f"{path} hunk {h.name!r}"
            keep_h.append(h)
            keep_i.append(idx)
        if keep_h:
            files.append(engine.PatchFile(path=f.path, id=f.id, title=f.title,
                                          hunks=tuple(keep_h), indexes=tuple(keep_i),
                                          description=f.description, notes=f.notes,
                                          target_sha256=f.target_sha256,
                                          features=f.features))
            if f.target_sha256 and f.target_sha256 not in shas:
                shas.append(f.target_sha256)
    if len(shas) > 1:
        errors.append(f"patch files disagree on target_sha256: {', '.join(s[:12] + '...' for s in shas)} (keeping first)")
    hunks = engine._flat_hunks(files) if files else ()
    warnings = [f"overlapping hunks cannot be selected together: {a.name} ({a.va:#x}+{len(a.old)}B) "
                f"overlaps {b.name} ({b.va:#x}+{len(b.old)}B)"
                for a, b in engine.find_overlaps(hunks)]
    return PatchSet(files=tuple(files), hunks=hunks, features=_build_features(files),
                    errors=tuple(errors), warnings=tuple(warnings),
                    expected_sha256=shas[0] if shas else engine.EXPECTED_SHA256,
                    declared_sha256=shas[0] if shas else None)


def _build_features(files) -> tuple:
    """Resolve each file's declared features to hunks, plus a solo fallback
    feature per unclaimed hunk. Ordered by first hunk within each file."""
    out = []
    for f in files:
        by_name = {h.name: h for h in f.hunks}
        order = {h.name: i for i, h in enumerate(f.hunks)}
        covered, feats = set(), []
        for fd in f.features:
            hs = tuple(by_name[n] for n in fd.hunks if n in by_name)
            if not hs:
                continue
            covered.update(fd.hunks)
            disabled = fd.disabled if fd.disabled is not None else all(h.disabled for h in hs)
            feats.append((min(order[h.name] for h in hs),
                          Feature(id=fd.id, title=fd.title, hunks=hs,
                                  description=fd.description, disabled=bool(disabled), file=f)))
        for h in f.hunks:
            if h.name not in covered:
                feats.append((order[h.name],
                              Feature(id=h.name, title=h.name, hunks=(h,),
                                      description=h.description, disabled=h.disabled, file=f)))
        feats.sort(key=lambda t: t[0])
        out.extend(ft for _, ft in feats)
    return tuple(out)


@dataclass(frozen=True)
class ExeInfo:
    path: Path
    sha256: object = None     # str | None
    size: int = 0
    overall: str = "error"    # unpatched|patched|mixed|mismatch|error
    states: dict = None       # {hunk_name: original|patched|mismatch}
    error: object = None      # str | None

    def counts(self):
        out = {"original": 0, "patched": 0, "mismatch": 0}
        for s in (self.states or {}).values():
            out[s] = out.get(s, 0) + 1
        return out


def inspect_exe(path, patchset: PatchSet, hunks=None) -> ExeInfo:
    path = Path(path)
    hunks = tuple(patchset.hunks if hunks is None else hunks)
    if not path.is_file():
        return ExeInfo(path, overall="error", error=f"no such file: {path}")
    data = path.read_bytes()
    try:
        overall, states = engine.patch_status(data, hunks)
    except engine.PatchError as e:
        return ExeInfo(path, sha256=engine.sha256_hex(data), size=len(data),
                       overall="error", error=str(e))
    return ExeInfo(path, sha256=engine.sha256_hex(data), size=len(data),
                   overall=overall, states=states)


def default_selection(patchset: PatchSet) -> set:
    """Feature ids ticked by default: features not disabled in their JSON
    (solo fallback features use their hunk's disabled flag)."""
    if patchset.features:
        return {f.id for f in patchset.features if not f.disabled}
    return {h.name for h in patchset.hunks if not h.disabled}


def filter_names(patchset: PatchSet, query: str) -> set:
    """Feature ids matching a case-insensitive substring of feature
    id/title/description or any constituent hunk's name/description/group.
    Empty query matches all features."""
    feats = patchset.features or tuple(
        Feature(id=h.name, title=h.name, hunks=(h,), description=h.description,
                disabled=h.disabled) for h in patchset.hunks)
    q = query.strip().lower()
    if not q:
        return {f.id for f in feats}
    out = set()
    for f in feats:
        hay = [f.id, f.title, f.description]
        for h in f.hunks:
            hay += [h.name, h.description, h.group, patchset.title_for(h)]
        if any(q in s.lower() for s in hay):
            out.add(f.id)
    return out


def select_hunks(patchset: PatchSet, names) -> tuple:
    """Resolve feature ids and/or hunk names to hunks (de-duplicated, flat
    order). Raises SelectionError on unknown/empty/overlapping selections."""
    names = list(names)
    if not names:
        raise SelectionError("no hunks selected")
    by_name, by_feature = patchset.by_name, patchset.by_feature
    wanted, unknown = set(), []
    for n in names:
        if n in by_feature:
            wanted.update(h.name for h in by_feature[n].hunks)
        elif n in by_name:
            wanted.add(n)
        else:
            unknown.append(n)
    if unknown:
        raise SelectionError(f"unknown hunk/feature name(s): {', '.join(unknown)}")
    selected = tuple(h for h in patchset.hunks if h.name in wanted)
    overlaps = engine.find_overlaps(selected)
    if overlaps:
        detail = "; ".join(f"{a.name} overlaps {b.name}" for a, b in overlaps)
        raise SelectionError(f"refusing overlapping hunk selection: {detail}")
    return selected


@dataclass(frozen=True)
class OperationResult:
    written: Path
    applying: bool
    selected: tuple           # hunk names, canonical order
    result_sha256: str
    changed: bool = True
    backup: object = None     # Path | None
    kept_existing_backup: bool = False
    log: tuple = ()


def run_operation(exe_path, patchset: PatchSet, selected_names, *, applying: bool,
                  output=None, allow_unknown_hash=False,
                  backup_suffix=".pre-patch.bak") -> OperationResult:
    """Apply/revert the selected hunks on exe_path (or an output copy),
    enforcing every CLI safety rule. Raises SelectionError for selection
    problems, engine.PatchError for hash-guard/commit refusals."""
    selected = select_hunks(patchset, selected_names)
    path = Path(exe_path)
    if not path.is_file():
        raise engine.PatchError(f"no such file: {path}")
    data = path.read_bytes()
    digest = engine.sha256_hex(data)
    try:
        overall, states = engine.patch_status(data, selected)
    except engine.PatchError as e:
        raise SelectionError(str(e)) from e
    mismatched = [n for n, s in states.items() if s == "mismatch"]
    if mismatched:
        raise SelectionError(f"hunk(s) in mismatch state (bytes match neither "
                             f"original nor patched): {', '.join(mismatched)}")
    names = tuple(h.name for h in selected)
    verb = "apply" if applying else "revert"
    if states and set(states.values()) == ({"patched"} if applying else {"original"}):
        return OperationResult(written=path, applying=applying, selected=names,
                               result_sha256=digest, changed=False,
                               log=(f"already {'patched' if applying else 'unpatched'}; nothing to do",))
    if applying:
        refusal = engine.hash_guard_refusal(digest, set(states.values()),
                                            patchset.expected_sha256, allow_unknown_hash)
        if refusal:
            raise engine.PatchError(refusal)
    result = engine.apply_patches(data, selected) if applying else engine.revert_patches(data, selected)
    commit = engine.commit_result(path, data, result, selected, applying=applying,
                                  output=output, backup_suffix=backup_suffix)
    log = []
    if commit.kept_existing_backup:
        log.append(f"keeping existing backup of the original exe: {commit.backup}")
    elif commit.backup is not None:
        log.append(f"backup of original exe written: {commit.backup}")
    log.append(f"{'patched' if applying else 'reverted'} copy written: {commit.written}"
               if output is not None else f"{path} {'patched' if applying else 'reverted'} in place (original exe)")
    log.append(f"result sha256: {engine.sha256_hex(result)}")
    return OperationResult(written=commit.written, applying=applying, selected=names,
                           result_sha256=engine.sha256_hex(result),
                           backup=commit.backup,
                           kept_existing_backup=commit.kept_existing_backup,
                           log=tuple(log))


def format_hunk_detail(hunk, patchset: PatchSet, *, status=None, file_offset=None) -> str:
    """Human-readable detail pane text for one hunk (pure; GUI-tested)."""
    f = patchset.file_for(hunk)
    lines = [hunk.name,
             f"group: {patchset.title_for(hunk)}" + (f"  ({f.path.name})" if f else ""),
             f"VA: {hunk.va:#x} ({len(hunk.old)} bytes)"]
    if file_offset is not None:
        lines.append(f"file offset: {file_offset:#x}")
    if status is not None:
        lines.append(f"status: {status}" + ("  (disabled in JSON; tick to include explicitly)" if hunk.disabled else ""))
    elif hunk.disabled:
        lines.append("status: disabled in JSON (tick to include explicitly)")
    lines.append(f"description: {hunk.description}" if hunk.description else "description: (none)")

    def fmt(bs):
        s = bs.hex(" ")
        return s if len(s) <= 240 else s[:240] + f" ... ({len(bs)} bytes total; see JSON)"

    lines.append(f"old: {fmt(hunk.old)}")
    lines.append(f"new: {fmt(hunk.new)}")
    for cva, cbytes in hunk.context:
        lines.append(f"context @{cva:#x}: {fmt(cbytes)}")
    return "\n".join(lines)


def feature_status(feature: Feature, info) -> str:
    """Aggregate status over a feature's hunks for an ExeInfo (or None)."""
    if info is None:
        return "—"
    states = {(info.states or {}).get(h.name, "error") for h in feature.hunks}
    if "mismatch" in states:
        return "mismatch"
    if "error" in states:
        return "error"
    if states == {"original"}:
        return "original"
    if states == {"patched"}:
        return "patched"
    return "mixed"


def format_feature_detail(feature: Feature, patchset: PatchSet, *, status=None,
                          statuses=None, file_offsets=None) -> str:
    """Detail-pane text for one feature: header, then each hunk's detail."""
    f = feature.file
    lines = [feature.title, f"feature: {feature.id}"]
    if f is not None:
        lines.append(f"group: {f.title}  ({f.path.name})")
    lines.append(f"hunks: {len(feature.hunks)}")
    if status is not None:
        lines.append(f"status: {status}" + ("  (disabled in JSON; tick to include explicitly)"
                                             if feature.disabled else ""))
    elif feature.disabled:
        lines.append("status: disabled in JSON (tick to include explicitly)")
    desc = feature.description or (feature.hunks[0].description if feature.hunks else "")
    lines.append(f"description: {desc}" if desc else "description: (none)")
    blocks = ["\n".join(lines)]
    for h in feature.hunks:
        blocks.append(format_hunk_detail(
            h, patchset,
            status=(statuses or {}).get(h.name),
            file_offset=(file_offsets or {}).get(h.name)))
    return "\n\n".join(blocks)


# ---------------------------------------------------------------------------
# Pulling patch updates from GitHub (GUI button + CLI --pull)
# ---------------------------------------------------------------------------

DEFAULT_GITHUB_REPO = "Cloud-121/PhysicsWorks"
DEFAULT_PATCH_REF = "main"
KNOWN_PATCH_FILES = ("01-lua.json", "02-render.json", "03-multiplayer.json",
                     "04-physics.json", "05-workbench.json", "06-rebrand.json",
                     "07-experimental.json")


@dataclass(frozen=True)
class PullResult:
    target_dir: Path
    written: tuple = ()       # file names installed, sorted
    n_hunks: int = 0
    n_features: int = 0
    source: str = ""          # e.g. "GitHub API" / raw fallback description


def _github_spec(repo=None, ref=None):
    """(owner, repo, ref) from args/env/defaults; env overrides are
    PHYSICSWORKS_GITHUB_REPO (owner/repo or URL) and PHYSICSWORKS_PATCH_REF."""
    repo = repo or os.environ.get("PHYSICSWORKS_GITHUB_REPO") or DEFAULT_GITHUB_REPO
    ref = ref or os.environ.get("PHYSICSWORKS_PATCH_REF") or DEFAULT_PATCH_REF
    s = repo.strip().rstrip("/").removesuffix(".git")
    if "://" in s:
        parts = [p for p in s.split("://", 1)[1].split("/") if p]
        s = "/".join(parts[1:])  # drop host (github.com)
    bits = s.split("/")
    if len(bits) < 2 or not bits[0] or not bits[1]:
        raise engine.PatchError(f"cannot parse GitHub repo {repo!r} (expected owner/repo or URL)")
    return bits[-2], bits[-1], ref


def _urlfetch(url, headers=None):
    req = urllib.request.Request(url, headers={"User-Agent": "PhysicsWorksPatcher", **(headers or {})})
    with urllib.request.urlopen(req, timeout=15) as resp:
        return resp.read()


def fetch_patches_from_github(repo=None, ref=None, *, fetcher=None, known_names=()):
    """Download patches/hunks/*.json from GitHub. Returns (files, source)
    where files is {filename: bytes}. Primary path is the GitHub contents
    API (discovers new files; $GITHUB_TOKEN honoured); on any API failure,
    falls back to raw.githubusercontent.com for the known file names."""
    owner, name, branch = _github_spec(repo, ref)
    fetcher = fetcher or _urlfetch
    headers = {"Accept": "application/vnd.github+json"}
    if os.environ.get("GITHUB_TOKEN"):
        headers["Authorization"] = f"Bearer {os.environ['GITHUB_TOKEN']}"
    api_url = (f"https://api.github.com/repos/{owner}/{name}/contents/patches/hunks"
               f"?ref={urllib.parse.quote(branch, safe='')}")
    try:
        entries = json.loads(fetcher(api_url, headers).decode("utf-8"))
        if not isinstance(entries, list):
            raise ValueError("contents API did not return a list")
        files = {}
        for e in entries:
            if isinstance(e, dict) and str(e.get("name", "")).endswith(".json") and e.get("download_url"):
                files[e["name"]] = fetcher(e["download_url"], headers)
        if not files:
            raise ValueError("contents API listing contains no .json files")
        return files, "GitHub API"
    except Exception as api_err:  # fall through to the raw fallback below
        api_error = api_err
    files, errors = {}, []
    for fname in (list(known_names) or list(KNOWN_PATCH_FILES)):
        url = f"https://raw.githubusercontent.com/{owner}/{name}/{branch}/patches/hunks/{fname}"
        try:
            files[fname] = fetcher(url, headers)
        except Exception as e:  # noqa: BLE001 - collected for the error message
            errors.append(f"{fname}: {e}")
    if files:
        return files, f"raw.githubusercontent.com fallback (API failed: {api_error})"
    raise engine.PatchError(
        f"could not fetch patches from github.com/{owner}/{name}@{branch}: "
        f"API: {api_error}; raw fallback failed ({'; '.join(errors[:3])})")


def user_patch_dir() -> Path:
    """Where pulled patches live when there is no on-disk hunks/ directory
    (embedded executable): $XDG_DATA_HOME/PhysicsWorks/patches."""
    xdg = os.environ.get("XDG_DATA_HOME")
    base = Path(xdg).expanduser() if xdg else Path.home() / ".local" / "share"
    return base / "PhysicsWorks" / "patches"


def resolve_pull_target(current=None) -> Path:
    """Directory pulled patches install into: the currently loaded patch
    dir if it is a real directory, else the on-disk hunks/ next to the
    source, else the per-user patch dir (embedded executable)."""
    if current:
        p = Path(current).expanduser()
        return p if p.is_dir() or not p.suffix else p.parent
    if engine.DEFAULT_PATCH_DIR.is_dir():
        return engine.DEFAULT_PATCH_DIR
    return user_patch_dir()


def install_patch_files(files: dict, target_dir) -> PullResult:
    """Validate a downloaded patch set as a whole (in a staging dir), then
    atomically install its files into target_dir. Nothing is installed if
    validation fails. Only JSON data is ever fetched/parsed -- no code."""
    target = Path(target_dir)
    target.parent.mkdir(parents=True, exist_ok=True)
    target.mkdir(parents=True, exist_ok=True)
    for fname in files:
        if "/" in fname or "\\" in fname or fname in ("", ".", ".."):
            raise engine.PatchError(f"unsafe patch filename from GitHub: {fname!r}")
    with tempfile.TemporaryDirectory(dir=target.parent, prefix=".pw-stage-") as td:
        staging = Path(td)
        for fname in sorted(files):
            data = files[fname]
            if isinstance(data, (bytes, bytearray)):
                try:
                    text = bytes(data).decode("utf-8")
                except UnicodeDecodeError as e:
                    raise engine.PatchError(f"{fname}: downloaded patch is not UTF-8: {e}")
            else:
                text = str(data)
            try:
                doc = json.loads(text)
            except json.JSONDecodeError as e:
                raise engine.PatchError(f"{fname}: downloaded patch is invalid JSON: {e}")
            engine._patch_file_from_doc(doc, Path(fname))  # per-file validation
            (staging / fname).write_text(text, encoding="utf-8")
        loaded = engine.load_patch_files([staging])  # whole-set validation
        flat = engine._flat_hunks(loaded)
        feats = _build_features(loaded)
        written = []
        for fname in sorted(files):
            dst = target / fname
            tmp = dst.with_name(dst.name + ".tmp-pull")
            try:
                tmp.write_bytes((staging / fname).read_bytes())
                os.replace(tmp, dst)
            except BaseException:
                tmp.unlink(missing_ok=True)
                raise
            written.append(fname)
    return PullResult(target_dir=target, written=tuple(written),
                      n_hunks=len(flat), n_features=len(feats))


def pull_patches(target_dir=None, *, fetcher=None, known_names=()) -> PullResult:
    """Fetch the latest patches from GitHub and install them into
    target_dir (resolved via resolve_pull_target when None)."""
    files, source = fetch_patches_from_github(fetcher=fetcher, known_names=known_names)
    if not files:
        raise engine.PatchError("GitHub returned no patch files")
    result = install_patch_files(files, target_dir or resolve_pull_target())
    return replace(result, source=source)


# ---------------------------------------------------------------------------
# Locating stormworks64.exe (GUI Auto-find button + CLI --find-exe)
# ---------------------------------------------------------------------------

def _steam_roots(environ, home: Path, platform: str) -> list:
    """Known Steam library *roots* (the folder containing steamapps/)."""
    roots = []

    def add(p):
        if p:
            p = Path(p).expanduser()
            if p not in roots:
                roots.append(p)

    if platform.startswith("win"):
        add(environ.get("SteamPath"))
        for var in ("ProgramFiles(x86)", "ProgramFiles"):
            if environ.get(var):
                add(Path(environ[var]) / "Steam")
        if sys.platform.startswith("win"):  # registry only on a real Windows host
            try:
                import winreg
                with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam") as k:
                    add(winreg.QueryValueEx(k, "SteamPath")[0])
            except Exception:
                pass
    elif platform == "darwin":
        add(home / "Library" / "Application Support" / "Steam")
    else:  # Linux: native, Flatpak and Snap Steam layouts
        xdg_data = Path(environ["XDG_DATA_HOME"]) if environ.get("XDG_DATA_HOME") else home / ".local" / "share"
        add(xdg_data / "Steam")
        add(home / ".steam" / "steam")
        add(home / ".steam" / "root")
        add(home / ".var" / "app" / "com.valvesoftware.Steam" / ".local" / "share" / "Steam")
        add(home / "snap" / "steam" / "common" / ".local" / "share" / "Steam")
    return roots


def _libraries_from_vdf(root: Path) -> list:
    """Library folders listed in a Steam root's libraryfolders.vdf (the root
    itself first). Tolerant regex scrape: VDF is key/value text and all we
    need are the "path" values."""
    libraries = [root]
    vdf = root / "steamapps" / "libraryfolders.vdf"
    try:
        text = vdf.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return libraries
    for m in re.finditer(r'"path"\s+"([^"]+)"', text):
        p = Path(m.group(1).replace("\\\\", "\\")).expanduser()
        if p not in libraries:
            libraries.append(p)
    return libraries


def stormworks_candidates(environ=None, platform=None) -> list:
    """Ordered candidate paths for stormworks64.exe (existing or not)."""
    environ = os.environ if environ is None else environ
    platform = sys.platform if platform is None else platform
    home = Path(environ.get("HOME") or Path.home())
    candidates = []

    def add(p):
        if p:
            p = Path(p).expanduser()
            if p not in candidates:
                candidates.append(p)

    for var in ("PHYSICSWORKS_STORMWORKS_EXE", "STORMWORKS_EXE"):
        add(environ.get(var))
    for root in _steam_roots(environ, home, platform):
        for lib in _libraries_from_vdf(root):
            add(lib / "steamapps" / "common" / "Stormworks" / "stormworks64.exe")
    return candidates


def find_stormworks_exe(environ=None, platform=None):
    """First existing stormworks64.exe among stormworks_candidates(), or None."""
    for candidate in stormworks_candidates(environ, platform):
        if candidate.is_file():
            return candidate
    return None


# ---------------------------------------------------------------------------
# Headless mode (also the smoke path when no display is available)
# ---------------------------------------------------------------------------

def _headless(args) -> int:
    paths = ([args.patches_dir] if args.patches_dir else []) + list(args.patch_file or [])
    patchset = load_patch_set(paths if paths else None)
    for e in patchset.errors:
        print(f"error: {e}", file=sys.stderr)
    for w in patchset.warnings:
        print(f"warning: {w}", file=sys.stderr)
    if patchset.errors:
        return 2
    print(f"loaded {len(patchset.files)} patch file(s), {len(patchset.features)} features "
          f"({len(patchset.hunks)} hunks, {sum(h.disabled for h in patchset.hunks)} disabled), "
          f"expected sha256 {patchset.expected_sha256[:12]}...")
    if not args.exe:
        found = find_stormworks_exe()
        if found is None:
            print(f"error: --exe is required with --check/--apply/--revert and auto-find "
                  f"found no stormworks64.exe (searched {len(stormworks_candidates())} candidate "
                  f"locations); pass --exe or set PHYSICSWORKS_STORMWORKS_EXE", file=sys.stderr)
            return 2
        args.exe = str(found)
        print(f"auto-found stormworks64.exe: {found}")
    try:
        selected = select_hunks(patchset, args.only) if args.only else patchset.hunks
    except SelectionError as e:
        print(f"error: {e}", file=sys.stderr)
        return 2
    if args.check:
        info = inspect_exe(args.exe, patchset, hunks=selected)
        if info.error:
            print(f"error: {info.error}", file=sys.stderr)
            return 2
        print(f"exe: {info.path}")
        print(f"sha256: {info.sha256}" + ("  (matches verified build)" if info.sha256 == patchset.expected_sha256
                                           else "  (NOT the verified build)"))
        for h in selected:
            print(f"  {h.name}: {info.states.get(h.name, 'error')}  VA {h.va:#x}  {h.description}")
        print(f"status: {info.overall}")
        return 2 if info.overall in ("mismatch", "error") else 0
    names = args.only or sorted(default_selection(patchset))
    try:
        result = run_operation(args.exe, patchset, names, applying=bool(args.apply),
                               output=args.output,
                               allow_unknown_hash=args.allow_unknown_hash,
                               backup_suffix=args.backup_suffix)
    except SelectionError as e:
        print(f"error: {e}", file=sys.stderr)
        return 2
    except engine.PatchError as e:
        print(f"error: {e}", file=sys.stderr)
        return 3
    for line in result.log:
        print(line)
    return 0


# ---------------------------------------------------------------------------
# GUI (tkinter; imported lazily so headless use needs no display/tk)
# ---------------------------------------------------------------------------

class PatchApp:
    def __init__(self, root, tk, ttk, filedialog, messagebox,
                 patch_paths=None, exe_path=None):
        self.tk, self.ttk = tk, ttk
        self.filedialog, self.messagebox = filedialog, messagebox
        self.root = root
        root.title("PhysicsWorks Patcher")
        root.geometry("1150x760")
        root.minsize(800, 550)

        self._embedded_default = (not patch_paths
                                  and not engine.DEFAULT_PATCH_DIR.is_dir()
                                  and engine.has_embedded_patches())
        self.patch_dir_var = tk.StringVar(value=str(patch_paths[0]) if patch_paths
                                          else EMBEDDED_LABEL if self._embedded_default
                                          else str(engine.DEFAULT_PATCH_DIR))
        self.exe_var = tk.StringVar(value=str(exe_path or ""))
        self.search_var = tk.StringVar()
        self.allow_unknown_var = tk.BooleanVar(value=False)
        self.use_copy_var = tk.BooleanVar(value=False)
        self.output_var = tk.StringVar()
        self.summary_var = tk.StringVar(value="")
        self.status_var = tk.StringVar(value="No exe loaded.")
        self.patchset = load_patch_set(patch_paths)
        self.selection = default_selection(self.patchset)
        self.info = None
        self._data = None  # exe bytes cache for file-offset display
        self._row_parity = {}  # hunk name -> 0/1 for treeview row striping
        self._pull_queue = queue.Queue()
        self._pull_pending = False

        self._setup_styles()
        self._build_widgets()
        self.search_var.trace_add("write", lambda *_: self._rebuild_tree())
        self.use_copy_var.trace_add("write", lambda *_: self._on_use_copy_toggled())
        self._show_patchset_summary()
        self._rebuild_tree()
        if not self.exe_var.get():
            found = find_stormworks_exe()
            if found is not None:
                self.exe_var.set(str(found))
                self.log_msg(f"auto-found stormworks64.exe: {found}")
        if self.exe_var.get():
            self._load_exe(self.exe_var.get(), announce=False)

    # -- construction ------------------------------------------------------
    def _setup_styles(self):
        """Palette/theme for the window (clam if available, else defaults).
        Colours are deliberately quiet: slate header, light-grey body,
        green only for the Apply action."""
        self.root.configure(bg="#e9edf2")
        style = self.ttk.Style(self.root)
        try:
            if "clam" in style.theme_names():
                style.theme_use("clam")
        except Exception:
            pass
        ink, muted = "#17202b", "#5b6b7c"
        style.configure("TFrame", background="#e9edf2")
        style.configure("TLabelframe", background="#e9edf2")
        style.configure("TLabelframe.Label", background="#e9edf2", foreground=ink,
                        font=("TkDefaultFont", 10, "bold"))
        style.configure("TLabel", background="#e9edf2", foreground=ink)
        style.configure("Muted.TLabel", background="#e9edf2", foreground=muted)
        style.configure("TButton", padding=(10, 4), background="#ffffff", foreground=ink)
        style.map("TButton", background=[("active", "#dbeafe"), ("disabled", "#e5e7eb")],
                  foreground=[("disabled", "#9aa7b4")])
        style.configure("Accent.TButton", padding=(14, 6), background="#177245",
                        foreground="#ffffff", font=("TkDefaultFont", 10, "bold"))
        style.map("Accent.TButton", background=[("active", "#0f5a35"), ("disabled", "#cbd5d1")],
                  foreground=[("disabled", "#7d8a84")])
        style.configure("Warn.TButton", padding=(12, 6), background="#fdeee7", foreground="#8f2d12")
        style.map("Warn.TButton", background=[("active", "#fbd9c8"), ("disabled", "#e5e7eb")],
                  foreground=[("disabled", "#9aa7b4")])
        style.configure("TEntry", padding=4)
        style.configure("Treeview", rowheight=26, background="#ffffff",
                        fieldbackground="#ffffff", foreground=ink,
                        font=("TkDefaultFont", 10))
        style.configure("Treeview.Heading", background="#d9e2ec", foreground=ink,
                        font=("TkDefaultFont", 10, "bold"), padding=(6, 4))
        style.map("Treeview", background=[("selected", "#bcd6f5")], foreground=[("selected", ink)])
        style.configure("TCheckbutton", background="#e9edf2", foreground=ink)

    def _build_widgets(self):
        tk, ttk = self.tk, self.ttk

        header = tk.Frame(self.root, bg="#17202b")
        header.pack(fill="x")
        tk.Label(header, text="PhysicsWorks Patcher", bg="#17202b", fg="#ffffff",
                 font=("TkDefaultFont", 16, "bold")).pack(anchor="w", padx=14, pady=(10, 0))
        tk.Label(header, text="Stormworks performance patches — tick hunks, check the exe, then Apply.",
                 bg="#17202b", fg="#aebfd1", font=("TkDefaultFont", 10)).pack(anchor="w", padx=14, pady=(0, 10))

        top = ttk.Labelframe(self.root, text="Game executable & patch files", padding=10)
        top.pack(fill="x", padx=10, pady=(10, 2))
        ttk.Label(top, text="stormworks64.exe:").grid(row=0, column=0, sticky="e", pady=2)
        ttk.Entry(top, textvariable=self.exe_var).grid(row=0, column=1, sticky="ew", pady=2)
        ttk.Button(top, text="Browse...", command=self._browse_exe).grid(row=0, column=2, padx=(6, 2), pady=2)
        ttk.Button(top, text="Auto-find", command=self._auto_find_exe).grid(row=0, column=3, padx=(0, 4), pady=2)
        ttk.Label(top, text="patch JSON dir:").grid(row=1, column=0, sticky="e", pady=2)
        ttk.Entry(top, textvariable=self.patch_dir_var).grid(row=1, column=1, sticky="ew", pady=2)
        brow = ttk.Frame(top)
        brow.grid(row=1, column=2, columnspan=2, padx=4, pady=2)
        ttk.Button(brow, text="Browse...", command=self._browse_patch_dir).pack(side="left")
        ttk.Button(brow, text="Reload", command=self._reload_patches).pack(side="left", padx=2)
        self.pull_button = ttk.Button(brow, text="Pull from GitHub", command=self._pull_patches)
        self.pull_button.pack(side="left", padx=2)
        top.columnconfigure(1, weight=1)

        ttk.Label(self.root, textvariable=self.summary_var, style="Muted.TLabel",
                  padding=(12, 2)).pack(fill="x")

        tools = ttk.Labelframe(self.root, text="Hunks", padding=8)
        tools.pack(fill="x", padx=10, pady=4)
        ttk.Label(tools, text="Search:").pack(side="left")
        ttk.Entry(tools, textvariable=self.search_var).pack(side="left", fill="x", expand=True, padx=4)
        ttk.Button(tools, text="Clear", command=lambda: self.search_var.set("")).pack(side="left", padx=2)
        ttk.Button(tools, text="Select active defaults", command=self._select_defaults).pack(side="left", padx=2)
        ttk.Button(tools, text="Select none", command=lambda: self._set_selection(set())).pack(side="left", padx=2)
        ttk.Button(tools, text="Invert visible", command=self._invert_visible).pack(side="left", padx=2)
        ttk.Label(tools, text="Tip: click the checkbox or double-click a row to toggle it.",
                  style="Muted.TLabel").pack(side="right", padx=6)

        pane = tk.PanedWindow(self.root, orient="vertical", bg="#e9edf2", sashwidth=6, borderwidth=0)
        pane.pack(fill="both", expand=True, padx=10, pady=(4, 6))
        tree_frame = ttk.Frame(pane)
        self.tree = ttk.Treeview(tree_frame, columns=("sel", "name", "hunks", "status", "desc"),
                                 show="headings", selectmode="browse")
        for col, w in (("sel", 36), ("name", 300), ("hunks", 64), ("status", 110)):
            self.tree.heading(col, text={"sel": "", "name": "feature", "hunks": "hunks", "status": "status"}[col])
            self.tree.column(col, width=w, stretch=False)
        self.tree.heading("desc", text="description")
        self.tree.column("desc", stretch=True)
        vsb = ttk.Scrollbar(tree_frame, orient="vertical", command=self.tree.yview)
        self.tree.configure(yscrollcommand=vsb.set)
        self.tree.pack(side="left", fill="both", expand=True)
        vsb.pack(side="right", fill="y")
        self.tree.tag_configure("group", font=("TkDefaultFont", 10, "bold"),
                                background="#d6e4f0", foreground="#17202b")
        self.tree.tag_configure("roweven", background="#ffffff")
        self.tree.tag_configure("rowodd", background="#f2f6fa")
        self.tree.tag_configure("patched", foreground="#177245")
        self.tree.tag_configure("mismatch", foreground="#b3261e")
        self.tree.tag_configure("disabled", foreground="#8a97a5")
        self.tree.bind("<Button-1>", self._on_tree_click)
        self.tree.bind("<Double-1>", self._on_tree_double)
        self.tree.bind("<<TreeSelect>>", lambda *_: self._show_detail())
        self.tree.bind("<space>", lambda *_: self._toggle_focused())
        pane.add(tree_frame, stretch="always", minsize=180)

        detail_frame = ttk.Labelframe(pane, text="hunk detail")
        self.detail = tk.Text(detail_frame, height=7, wrap="word", state="disabled",
                              font=("DejaVu Sans Mono", 9), bg="#ffffff", fg="#17202b",
                              relief="flat", highlightthickness=0)
        self.detail.pack(fill="both", expand=True)
        pane.add(detail_frame, stretch="never")
        log_frame = ttk.Labelframe(pane, text="log")
        self.log = tk.Text(log_frame, height=8, wrap="word", state="disabled",
                           font=("DejaVu Sans Mono", 9), bg="#141c26", fg="#dbe7f3",
                           relief="flat", highlightthickness=0)
        self.log.pack(fill="both", expand=True)
        pane.add(log_frame, stretch="never")

        opts = ttk.Labelframe(self.root, text="Options", padding=8)
        opts.pack(fill="x", padx=10, pady=4)
        ttk.Checkbutton(opts, text="Allow unknown exe hash (byte patterns must still match)",
                        variable=self.allow_unknown_var).pack(side="left")
        ttk.Checkbutton(opts, text="Write to a copy instead (default: patch the original exe in place):",
                        variable=self.use_copy_var).pack(side="left", padx=(12, 2))
        self.output_entry = ttk.Entry(opts, textvariable=self.output_var, state="disabled")
        self.output_entry.pack(side="left", fill="x", expand=True, padx=2)
        ttk.Button(opts, text="Browse...", command=self._browse_output).pack(side="left")

        actions = tk.Frame(self.root, bg="#d9e2ec")
        actions.pack(fill="x")
        tk.Label(actions, textvariable=self.status_var, bg="#d9e2ec", fg="#17202b",
                 anchor="w", justify="left").pack(side="left", fill="x", expand=True, padx=12, pady=8)
        ttk.Button(actions, text="Check status", command=self._check).pack(side="left", padx=2, pady=6)
        ttk.Button(actions, text="Revert selected", style="Warn.TButton",
                   command=lambda: self._run(False)).pack(side="left", padx=2, pady=6)
        ttk.Button(actions, text="Apply selected", style="Accent.TButton",
                   command=lambda: self._run(True)).pack(side="left", padx=(2, 10), pady=6)

    # -- logging / summary ---------------------------------------------------
    def log_msg(self, msg):
        self.log.configure(state="normal")
        self.log.insert("end", str(msg) + "\n")
        self.log.see("end")
        self.log.configure(state="disabled")

    def _show_patchset_summary(self):
        ps = self.patchset
        n_dis = sum(h.disabled for h in ps.hunks)
        self.summary_var.set(f"{len(ps.files)} patch file(s), {len(ps.features)} features "
                             f"({len(ps.hunks)} hunks, {n_dis} disabled), target sha256 {ps.expected_sha256[:12]}...")
        for e in ps.errors:
            self.log_msg(f"patch load error: {e}")
        for w in ps.warnings:
            self.log_msg(f"warning: {w}")

    # -- tree ----------------------------------------------------------------
    def _status_of(self, hunk):
        if self.info is None:
            return "—"
        return (self.info.states or {}).get(hunk.name, "error")

    def _row_tags(self, key, disabled, state):
        tags = ["rowodd" if self._row_parity.get(key, 0) else "roweven"]
        if state in ("patched", "mismatch"):
            tags.append(state)
        if disabled:
            tags.append("disabled")
        return tuple(tags)

    def _rebuild_tree(self):
        try:
            self.tree.delete(*self.tree.get_children())
        except self.tk.TclError:
            return
        visible = filter_names(self.patchset, self.search_var.get())
        self._row_parity = {}
        row = 0
        for f in self.patchset.files:
            feats = [ft for ft in self.patchset.features
                     if ft.file is f and ft.id in visible]
            if not feats:
                continue
            gid = self.tree.insert("", "end", text=f.title, tags=("group",), open=True)
            for ft in feats:
                self._row_parity[ft.id] = row % 2
                row += 1
                state = feature_status(ft, self.info)
                desc = ft.description or (ft.hunks[0].description if ft.hunks else "")
                self.tree.insert(gid, "end", iid=ft.id,
                                 tags=self._row_tags(ft.id, ft.disabled, state),
                                 values=("☑" if ft.id in self.selection else "☐",
                                         ft.title, f"{len(ft.hunks)}", state, desc))

    def _set_selection(self, names):
        all_ids = {ft.id for ft in self.patchset.features}
        self.selection = set(names) & all_ids
        for name in all_ids:
            if self.tree.exists(name):
                self.tree.set(name, "sel", "☑" if name in self.selection else "☐")

    def _set_selected(self, name, on):
        if on:
            self.selection.add(name)
        else:
            self.selection.discard(name)
        if self.tree.exists(name):
            self.tree.set(name, "sel", "☑" if on else "☐")

    def _toggle(self, name):
        self._set_selected(name, name not in self.selection)

    def _toggle_focused(self):
        sel = self.tree.selection()
        if sel and self.tree.exists(sel[0]):
            self._toggle(sel[0])
            return "break"

    def _on_tree_click(self, event):
        row = self.tree.identify_row(event.y)
        col = self.tree.identify_column(event.x)
        if col == "#1" and row and self.tree.exists(row):
            self._toggle(row)
            self.tree.selection_set(row)
            return "break"

    def _on_tree_double(self, event):
        if self.tree.identify_column(event.x) == "#1":
            return  # the single-click checkbox handler already toggled it
        row = self.tree.identify_row(event.y)
        if row and row in self.patchset.by_feature:
            self._toggle(row)
            self.tree.selection_set(row)
            return "break"

    def _select_defaults(self):
        self._set_selection(default_selection(self.patchset))

    def _invert_visible(self):
        visible = filter_names(self.patchset, self.search_var.get())
        self._set_selection(self.selection ^ visible)

    def _file_offset(self, hunk):
        if self._data is None:
            return None
        try:
            base, sections = engine.parse_pe(self._data)
            return engine.va_to_offset(hunk.va, base, sections)
        except engine.PatchError:
            return None

    def _show_detail(self):
        sel = self.tree.selection()
        self.detail.configure(state="normal")
        self.detail.delete("1.0", "end")
        if sel and sel[0] in self.patchset.by_feature:
            ft = self.patchset.by_feature[sel[0]]
            self.detail.insert("end", format_feature_detail(
                ft, self.patchset,
                status=None if self.info is None else feature_status(ft, self.info),
                statuses=(self.info.states or {}) if self.info else None,
                file_offsets={h.name: self._file_offset(h) for h in ft.hunks}))
        self.detail.configure(state="disabled")

    def _refresh_statuses(self):
        for ft in self.patchset.features:
            if self.tree.exists(ft.id):
                state = feature_status(ft, self.info)
                self.tree.set(ft.id, "status", state)
                self.tree.item(ft.id, tags=self._row_tags(ft.id, ft.disabled, state))
        self._show_detail()

    # -- actions ---------------------------------------------------------------
    def _auto_find_exe(self):
        found = find_stormworks_exe()
        if found is None:
            n = len(stormworks_candidates())
            self.log_msg(f"auto-find: stormworks64.exe not found in any of {n} candidate "
                         f"Steam library location(s); use Browse, or set PHYSICSWORKS_STORMWORKS_EXE")
            self.messagebox.showwarning(
                "PhysicsWorks Patcher",
                "Couldn't find stormworks64.exe automatically in your Steam libraries.\n\n"
                "Use Browse to pick it manually, or set the PHYSICSWORKS_STORMWORKS_EXE "
                "environment variable to its path.")
            return
        self.exe_var.set(str(found))
        self.log_msg(f"auto-found stormworks64.exe: {found}")
        self._load_exe(str(found))

    def _browse_exe(self):
        p = self.filedialog.askopenfilename(title="stormworks64.exe",
                                            filetypes=[("executable", "*.exe"), ("all files", "*.*")])
        if p:
            self.exe_var.set(p)
            self._load_exe(p)

    def _browse_patch_dir(self):
        p = self.filedialog.askdirectory(title="patch JSON directory")
        if p:
            self.patch_dir_var.set(p)
            self._reload_patches()

    def _browse_output(self):
        p = self.filedialog.asksaveasfilename(title="patched copy",
                                              defaultextension=".exe",
                                              filetypes=[("executable", "*.exe"), ("all files", "*.*")])
        if p:
            self.output_var.set(p)
            self.use_copy_var.set(True)

    def _pull_patches(self):
        """Fetch the latest patch JSON files from GitHub in a worker thread
        (window stays responsive), then reload the tree from the result."""
        if self._pull_pending:
            return
        target_var = self.patch_dir_var.get().strip()
        target = resolve_pull_target(None if target_var == EMBEDDED_LABEL else target_var)
        known = [f.path.name for f in self.patchset.files]
        owner, repo, ref = _github_spec()
        self._pull_pending = True
        self.pull_button.configure(state="disabled")
        self.log_msg(f"pulling patches from github.com/{owner}/{repo}@{ref} into {target} ...")

        def worker():
            try:
                self._pull_queue.put(("ok", pull_patches(target, known_names=known)))
            except Exception as e:  # noqa: BLE001 - reported in the GUI
                self._pull_queue.put(("error", f"{type(e).__name__}: {e}"))

        threading.Thread(target=worker, daemon=True).start()
        self.root.after(120, self._poll_pull_queue)

    def _poll_pull_queue(self):
        try:
            kind, payload = self._pull_queue.get_nowait()
        except queue.Empty:
            if self._pull_pending:
                self.root.after(120, self._poll_pull_queue)
            return
        self._pull_pending = False
        self.pull_button.configure(state="normal")
        if kind == "error":
            self.log_msg(f"pull failed: {payload}")
            self.messagebox.showerror("PhysicsWorks Patcher",
                                      f"Couldn't pull patches from GitHub:\n{payload}")
            return
        result = payload
        for name in result.written:
            self.log_msg(f"  pulled {name}")
        self.log_msg(f"pull complete: {len(result.written)} file(s), {result.n_hunks} hunks, "
                     f"{result.n_features} features from {result.source} -> {result.target_dir}")
        self.patch_dir_var.set(str(result.target_dir))
        self._reload_patches()
        self.messagebox.showinfo(
            "PhysicsWorks Patcher",
            f"Pulled {len(result.written)} patch file(s) ({result.n_hunks} hunks, "
            f"{result.n_features} features) from {result.source} into:\n{result.target_dir}")

    def _reload_patches(self):
        prev = set(self.selection)
        target = self.patch_dir_var.get().strip()
        self.patchset = load_patch_set(None if target == EMBEDDED_LABEL else [target])
        self.selection = (prev & {ft.id for ft in self.patchset.features}) if prev else default_selection(self.patchset)
        self._show_patchset_summary()
        self._rebuild_tree()
        if self.exe_var.get():
            self._load_exe(self.exe_var.get(), announce=False)
        self.log_msg("patches reloaded.")

    def _on_use_copy_toggled(self):
        """Copy mode is opt-in only: ticking it suggests a -patched output
        path and enables the entry; unticking clears it back to the default
        (patch the original exe in place, backup saved first)."""
        on = bool(self.use_copy_var.get())
        if on:
            if not self.output_var.get().strip() and self.exe_var.get().strip():
                p = Path(self.exe_var.get().strip())
                self.output_var.set(str(p.with_name(p.stem + "-patched" + p.suffix)))
        else:
            self.output_var.set("")
        entry = getattr(self, "output_entry", None)
        if entry is not None:
            try:
                entry.configure(state="normal" if on else "disabled")
            except Exception:
                pass

    def _load_exe(self, path, announce=True):
        p = Path(path)
        self._data = p.read_bytes() if p.is_file() else None
        self.info = inspect_exe(p, self.patchset)
        if self.info.error:
            self.status_var.set(f"error: {self.info.error}")
            if announce:
                self.log_msg(f"error: {self.info.error}")
        else:
            c = self.info.counts()
            match = "matches verified build" if self.info.sha256 == self.patchset.expected_sha256 else "NOT the verified build"
            self.status_var.set(f"{p}  sha256 {self.info.sha256[:12]}... ({match})  "
                                f"status {self.info.overall}: {c['original']} original, "
                                f"{c['patched']} patched, {c['mismatch']} mismatch")
            if announce:
                self._check(announce=False)
        self._refresh_statuses()

    def _check(self, announce=True):
        path = self.exe_var.get().strip()
        if not path:
            self.messagebox.showerror("PhysicsWorks Patcher", "Choose stormworks64.exe first.")
            return
        self._load_exe(path, announce=False)
        if self.info is None or self.info.error:
            self.log_msg(f"check: {self.info.error if self.info else 'failed'}")
            return
        self.log_msg(f"exe: {self.info.path}")
        self.log_msg(f"sha256: {self.info.sha256}" +
                     ("  (matches verified build)" if self.info.sha256 == self.patchset.expected_sha256
                      else "  (NOT the verified build)"))
        for h in self.patchset.hunks:
            if (self.info.states or {}).get(h.name) == "mismatch":
                self.log_msg(f"  MISMATCH {h.name} VA {h.va:#x}")
        c = self.info.counts()
        self.log_msg(f"status: {self.info.overall} ({c['original']} original, {c['patched']} patched, {c['mismatch']} mismatch)")

    def _run(self, applying):
        path = self.exe_var.get().strip()
        if not path:
            self.messagebox.showerror("PhysicsWorks Patcher", "Choose stormworks64.exe first.")
            return
        selected = [ft for ft in self.patchset.features if ft.id in self.selection]
        if not selected:
            self.messagebox.showerror("PhysicsWorks Patcher", "No features selected (tick at least one).")
            return
        output = self.output_var.get().strip() if self.use_copy_var.get() else None
        if self.use_copy_var.get() and not output:
            self.messagebox.showerror("PhysicsWorks Patcher", "Choose an output copy path, or untick 'write to copy'.")
            return
        verb = "Apply" if applying else "Revert"
        n_hunks = len({h.name for ft in selected for h in ft.hunks})
        disabled_sel = [ft.title for ft in selected if ft.disabled]
        if output is not None:
            target = f"a copy at:\n{output}\n(the original exe will be unchanged)"
        else:
            target = f"the ORIGINAL exe in place:\n{path}"
            if applying:
                backup = Path(path).with_name(Path(path).name + ".pre-patch.bak")
                target += f"\n\nFirst, a backup of the untouched original will be saved at:\n{backup}"
        summary = (f"{verb} {len(selected)} feature(s) ({n_hunks} hunks) to {target}?\n\n"
                   + "\n".join(ft.title for ft in selected[:20])
                   + (f"\n... and {len(selected) - 20} more" if len(selected) > 20 else "")
                   + (f"\n\nIncludes {len(disabled_sel)} disabled-by-default feature(s): {', '.join(disabled_sel[:5])}" if disabled_sel else ""))
        if not self.messagebox.askyesno("PhysicsWorks Patcher", summary):
            return
        try:
            result = run_operation(path, self.patchset, [ft.id for ft in selected],
                                   applying=applying, output=output,
                                   allow_unknown_hash=self.allow_unknown_var.get())
        except engine.PatchError as e:
            self.log_msg(f"error: {e}")
            self.messagebox.showerror("PhysicsWorks Patcher", str(e))
            return
        for line in result.log:
            self.log_msg(line)
        self._load_exe(path, announce=False)
        self._check(announce=False)


def run_gui(patch_paths=None, exe_path=None) -> int:
    try:
        import tkinter as tk
        from tkinter import filedialog, messagebox, ttk
    except ImportError as e:
        print(f"error: tkinter unavailable ({e}); use --check/--apply headless mode or apply_patch.py", file=sys.stderr)
        return 2
    try:
        root = tk.Tk()
    except tk.TclError as e:
        print(f"error: cannot open a display ({e}); use --check/--apply headless mode or apply_patch.py", file=sys.stderr)
        return 2
    PatchApp(root, tk, ttk, filedialog, messagebox,
             patch_paths=patch_paths, exe_path=exe_path)
    root.mainloop()
    return 0


def _cli_patch_paths(args):
    return ([args.patches_dir] if args.patches_dir else []) + list(args.patch_file or [])


def _version_or_list(args) -> int:
    """CLI --version/--list: report on the loaded patch set (no exe needed)."""
    patchset = load_patch_set(_cli_patch_paths(args) or None)
    for e in patchset.errors:
        print(f"error: {e}", file=sys.stderr)
    for w in patchset.warnings:
        print(f"warning: {w}", file=sys.stderr)
    n_disabled = sum(h.disabled for h in patchset.hunks)
    if args.version:
        print("PhysicsWorksPatcher (tkinter GUI + CLI)")
        print(f"patch set: {len(patchset.files)} file(s), {len(patchset.features)} features "
              f"({len(patchset.hunks)} hunks, {n_disabled} disabled), target sha256 {patchset.expected_sha256}")
    if args.list:
        for f in patchset.files:
            feats = [ft for ft in patchset.features if ft.file is f]
            print(f"{f.title} ({f.path.name}) — {len(feats)} features, {len(f.hunks)} hunks")
            for ft in feats:
                mark = "  [disabled]" if ft.disabled else ""
                print(f"  {ft.title} [{ft.id}] — {len(ft.hunks)} hunk(s){mark}")
                for h in ft.hunks:
                    hmark = "  [disabled]" if h.disabled else ""
                    print(f"      {h.name}  VA {h.va:#x}{hmark}  {h.description}")
        if not patchset.files:
            print("(no patches loaded)")
    return 2 if patchset.errors else 0


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description="PhysicsWorks patcher (GUI by default; CLI via --list/--version/--check/--apply/--revert; loads patch JSON files, see patches/README.md)")
    ap.add_argument("exe_pos", nargs="?", help="path to stormworks64.exe (GUI or CLI mode)")
    ap.add_argument("--exe", dest="exe_opt", help="path to stormworks64.exe")
    ap.add_argument("--patches-dir", help="directory of patch JSON files (default: hunks/ next to this file, or the set embedded in the executable)")
    ap.add_argument("--patch-file", action="append", metavar="JSON", help="patch JSON file to load (repeatable)")
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--gui", action="store_true", help="show the GUI (the default when no other mode is given)")
    mode.add_argument("--list", action="store_true", help="CLI: list the loaded patch files and hunks, then exit")
    mode.add_argument("--version", action="store_true", help="CLI: print the loaded patch-set summary, then exit")
    mode.add_argument("--pull", action="store_true", help="CLI: download the latest patches from GitHub into the patch dir (--patches-dir, else hunks/ or the per-user patch dir), then exit")
    mode.add_argument("--find-exe", action="store_true", help="CLI: print the located stormworks64.exe path (Steam libraries), then exit")
    mode.add_argument("--check", action="store_true", help="CLI: print patch status for --exe (auto-found if omitted), then exit")
    mode.add_argument("--apply", action="store_true", help="CLI: apply selected/default hunks to --exe, then exit")
    mode.add_argument("--revert", action="store_true", help="CLI: revert selected/default hunks on --exe, then exit")
    ap.add_argument("--only", action="append", metavar="NAME", help="restrict to hunk(s) with this name (repeatable)")
    ap.add_argument("--output", help="with --apply/--revert: write the result to this copy instead of modifying the exe")
    ap.add_argument("--allow-unknown-hash", action="store_true",
                    help="apply even if the exe SHA-256 differs from the verified build (byte patterns must still match)")
    ap.add_argument("--backup-suffix", default=".pre-patch.bak", help="backup suffix for in-place apply")
    args = ap.parse_args(argv)
    args.exe = args.exe_opt or args.exe_pos
    if args.pull:
        current = args.patches_dir or (str(Path(args.patch_file[0]).parent) if args.patch_file else None)
        target = resolve_pull_target(current)
        try:
            result = pull_patches(target, known_names=KNOWN_PATCH_FILES)
        except engine.PatchError as e:
            print(f"error: {e}", file=sys.stderr)
            return 2
        print(f"pulled {len(result.written)} patch file(s) from {result.source} into {result.target_dir}")
        for name in result.written:
            print(f"  {name}")
        print(f"patch set: {result.n_hunks} hunks, {result.n_features} features")
        return 0
    if args.find_exe:
        found = find_stormworks_exe()
        if found is None:
            print(f"error: stormworks64.exe not found (searched {len(stormworks_candidates())} candidate "
                  f"locations in Steam libraries); pass its path, or set PHYSICSWORKS_STORMWORKS_EXE",
                  file=sys.stderr)
            return 2
        print(found)
        return 0
    if args.version or args.list:
        return _version_or_list(args)
    if args.check or args.apply or args.revert:
        return _headless(args)
    return run_gui(patch_paths=_cli_patch_paths(args) or None, exe_path=args.exe)


if __name__ == "__main__":
    raise SystemExit(main())
