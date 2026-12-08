# PhysicsWorks

A reverse-engineering effort on Stormworks: Build and Rescue's main executable, aimed at
understanding performance bottlenecks and possible bugs well enough to document concrete,
evidence-backed fixes.

## What's in this repo (and what isn't)

This repo holds **our own written analysis notes, findings, and automation scripts only**.

It deliberately does **not** contain:
- The game executable or any extracted game assets
- Raw disassembly/decompilation dumps
- Ghidra project files or radare2 project databases

Those are all derived directly from a commercial binary we don't have rights to redistribute.
If you want to reproduce or extend this analysis, you'll need your own legally-obtained copy of
the game. Everything here is commentary *about* the binary (addresses, function sizes, behavior
descriptions, proposed fixes), not a copy of it.

## How this is being done

Analysis runs continuously via [OpenCode](https://opencode.ai) agents (currently the free
`beam-contributor` / Reflection Beam 1.0 model) using [REA](https://github.com/morluto/rea) +
Ghidra for two deep-analysis workers, and radare2 directly for several lighter-weight workers
covering narrower areas in parallel. See `GOAL.md` for the standing rules every session follows.

**Findings here are leads, not verified fact.** They're written by an AI reading disassembly
with real tool access (addresses, cross-references, string tables), which has produced genuinely
specific and useful results so far, but everything should be spot-checked before anyone treats a
"fix" as safe to apply.

## Layout

- `GOAL.md` — shared standing rules/instructions every worker session reads first.
- `findings/` — dated progress logs, one per focus area (PROGRESS-A.md etc.), plus the initial
  binary-overview analysis doc.
- `workers/` — the focus/task definition each worker was given (what to look at, what to avoid
  duplicating with other workers).
- `scripts/` — the loop scripts that keep each worker running back-to-back.

## Current focus areas

| Worker | Focus |
|---|---|
| A | Steam integration, networking, save/load, app lifecycle |
| B | Vehicle simulation, physics (Bullet), rendering, per-tick update loops |
| C | UI, menus, settings, input handling |
| D | Audio engine |
| E | Voxel/terrain generation and destruction |
| F | Multiplayer netcode (deep dive beyond A's survey-level findings) |
| G | Lua scripting (microcontrollers), workshop/mod loading |
| H | Rendering/graphics pipeline (deep dive beyond B's survey-level findings) |
| I | Threading/concurrency architecture, lock contention |
| J | Core entity/component system (the hash table B kept running into) |
| K | Asset streaming/loading, disk I/O |
