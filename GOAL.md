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
