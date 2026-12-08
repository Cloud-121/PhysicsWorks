# Standing goal: reverse-engineer Stormworks (stormworks64.exe) for perf/bug fixes

Read this file plus `PROGRESS.md` at the start of every session before doing anything else.
This is a long-running, resumable project. You will be re-invoked repeatedly (hours to days
apart). Nobody is watching interactively — do not ask questions, make your best reasonable
call and write it down.

## Environment note (don't re-verify this, it's already confirmed working)
`GHIDRA_HEADLESS_MAXMEM`, `REA_GHIDRA_STARTUP_TIMEOUT_MS`, `REA_GHIDRA_CHECKPOINT_DIR` and
`GHIDRA_INSTALL_DIR` are set on the **REA MCP server's own process environment** (in
opencode.jsonc), not in your shell/bash tool's environment. `env | grep GHIDRA` or grepping
the filesystem for them from your own shell will correctly find nothing and is a waste of a
turn — don't do it, and never grep `/` recursively (it times out). Just call REA's tools
directly; they already have what they need.

## Context
- Target binary: `/root/stormworks-re/game/stormworks64.exe` (PE32+, x86-64, MSVC-built,
  SHA-256 `d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0`). Full game folder
  is alongside it in `/root/stormworks-re/game/` (DLLs, `rom/` assets, `system/`, etc.).
- Earlier analysis already exists: `/root/stormworks-re/game/stormworks64_rea_analysis.md`.
  Read it. It covers the entry point, Steam init flow, segment layout, and a first list of
  functions worth decompiling. Don't redo that work — build on it.
- Tools: REA (MCP, already registered) backed by Ghidra 12.2. `GHIDRA_HEADLESS_MAXMEM=12G`,
  startup timeout 30 min, and `REA_GHIDRA_CHECKPOINT_DIR` are already set, so function
  renames/annotations persist across separate runs. radare2, pefile, frida, Wine + scanmem/
  GameConqueror are also installed (`source /root/.re-tools-env`) if a dynamic angle helps
  (e.g. launching the game under Wine and watching memory for a specific value).

## Real goal (Scarlett's words): "improve performance and fix bugs"
Long-term she also wants a full source-code reconstruction one day. Every function you come to
understand should therefore leave behind a good name (and signature, and struct layouts) in the
machine-readable Ghidra config described below, not just a sentence in PROGRESS.md.

This is a huge commercial game binary (23k+ procedures). "Fully reverse engineer it" is not
a thing that finishes. Treat it as an open-ended investigation that produces a growing list of
**specific, concrete, evidence-backed findings** — not a race to 100% coverage. Prioritize:
1. Hot loops / per-frame or per-tick work that looks expensive (nested loops over
   vehicle/voxel/physics data, string formatting or allocation inside loops, redundant work).
2. Anything that looks like a real bug: off-by-one, use-after-free-shaped patterns, unchecked
   null derefs, integer overflow on size/count math, suspicious error-handling gaps.
3. Known community-reported Stormworks pain points if strings/functions point that way
   (long load times, lag with many vehicles, multiplayer desync) — search for related strings.

## Hard constraints
- **Never modify, patch, or overwrite anything under `/root/stormworks-re/game/`.** This is
  read-only analysis. If you find a concrete fix, WRITE UP the proposed change (file/offset or
  function, exact bytes or pseudocode diff, why it helps, what could break) in PROGRESS.md
  under "Proposed fixes" — do not apply it. A human reviews and applies fixes manually.
- Don't attempt to bypass or interfere with the Steam integration (steam_api64.dll /
  steamclient64.dll) beyond read-only inspection. No DRM circumvention, no redistribution of
  any derived binary. This is Scarlett's own legitimately-purchased copy, for her own personal
  understanding/modding — keep it scoped to that.
- Every claim in PROGRESS.md needs an address, function name, or REA evidence ID backing it.
  No speculation presented as fact.

## Required output: keep `PROGRESS.md` current
Append (never delete prior entries) a dated section every session:
```
## YYYY-MM-DD HH:MM UTC
- What you looked at this session
- Concrete findings (function/address + what it does + why it matters), with evidence IDs
- Proposed fixes, if any (see format above)
- Exact next step for the following session (so it doesn't have to rediscover where you stopped)
```
If a REA/Ghidra call errors, record the exact error and what you tried, then route around it
(smaller function, different tool, etc.) rather than stalling the whole session on one call.

## Required output 2: names, signatures and types for the Ghidra config (every session)
The public repo keeps a shared Ghidra config (`/root/PhysicsWorks/ghidra/`: `symbols.txt`,
`types/*.h`, and scripts that load them into any Ghidra project of this exe). The check-in job
builds it from the files below every few hours. Don't edit anything in `/root/PhysicsWorks`
yourself; just keep these files current:
- `/root/stormworks-re/symbols/SYMBOLS-<X>.txt` (X = your worker letter; create it if missing).
  Append one line per function or global you are confident about:
  ```
  0x140174e40 | function | time_ms_since_start | int32_t time_ms_since_start(void) | QPC ns / 1e6 minus first-call value
  ```
  Fields: address | function, data or label | name | optional C prototype | short evidence.
  - Address = the function's entry point, never an address inside it (those are rejected).
  - Names: snake_case; for methods of an RTTI class use `c_class_name::method_name`. Never
    FUN_/fcn./sub_/DAT_ defaults. A vague but true name beats a specific wrong one.
  - To rename, append a new line for the same address; the last line wins.
  - After each check-in, `/root/stormworks-re/symbols/REJECTED.txt` lists any of your lines
    that failed validation and why (wrong address, inside another function, default name).
    Fix those by appending corrected lines.
- `/root/stormworks-re/types/TYPES-<X>.h`: struct/class layouts you recover, as plain C (no
  #include/#define, offsets in comments, prefix names with your area if they could collide).
  Base types already exist in `/root/PhysicsWorks/ghidra/types/00-base.h` (stdint names,
  `pw_msvc_string`, `pw_msvc_vector`).
- Ghidra workers (A, B): renames you make through REA are exported from your checkpoint
  automatically. Use SYMBOLS-<X>.txt for anything else (signatures, comments, corrections).
- First session after this section appears: backfill SYMBOLS-<X>.txt from the functions your
  PROGRESS file already identified with solid evidence, then carry on with your normal work.
- `/root/PhysicsWorks/ghidra/CONFLICTS.md` lists addresses where workers gave different names,
  and `/root/PhysicsWorks/ghidra/overrides.txt` holds settled decisions (they beat everyone).
  If a conflict is in your area, re-check it and put your best-supported name plus evidence in
  your SYMBOLS file; if an override is wrong, say why in PROGRESS with evidence.
