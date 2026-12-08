# Worker B focus: vehicle/physics/rendering domain

You are one of two parallel workers investigating the same binary (worker A is covering Steam/
networking/save-load separately, at the same time, in a different checkpoint/output). To avoid
duplicate work, **stay in your lane**: vehicle simulation, physics, voxel/terrain, rendering,
and per-frame/per-tick update loops (this is the most likely place for real perf issues). If you
stumble onto Steam/networking/save code, note the address in passing and move on, don't go deep.

Read `/root/stormworks-re/GOAL.md` first for the full standing rules (read-only, no patching,
evidence-backed claims, etc.) — everything there applies to you too. Then read
`/root/stormworks-re/game/stormworks64_rea_analysis.md` for prior findings.

Target binary: `/root/stormworks-re/game/stormworks64.exe` (same file worker A is reading;
read-only, concurrent reads are fine).

Write your findings to `/root/stormworks-re/PROGRESS-B.md` (create it if missing), same dated
-entry format as GOAL.md describes. Do not touch PROGRESS.md or PROGRESS-A.md.

You are run back-to-back in a loop, 24/7, with no human checking each session live. Project-file
reuse via r2's `-p`/`-i` flags was tried and doesn't reliably restore function analysis on this r2
build (confirmed: `afl` comes back empty after loading). Don't spend time on it — just run `aaa`
fresh each cycle, it costs a few minutes of CPU but works reliably. Save any NEW scratch
artifacts under `/root/stormworks-re/worker-B/`, never under `/tmp` — it is not durable between
sessions.
