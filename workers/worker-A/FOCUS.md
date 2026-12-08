# Worker A focus: Steam/networking/save-load domain

You are one of two parallel workers investigating the same binary (worker B is covering
vehicle/physics/rendering separately, at the same time, in a different checkpoint/output).
To avoid duplicate work, **stay in your lane**: Steam integration, multiplayer/networking,
save/load, and general app lifecycle (init, settings, UI menus). If you stumble onto
vehicle/physics/rendering code, note the address in passing and move on, don't go deep there.

Read `/root/stormworks-re/GOAL.md` first for the full standing rules (read-only, no patching,
evidence-backed claims, etc.) — everything there applies to you too. Then read
`/root/stormworks-re/game/stormworks64_rea_analysis.md` for prior findings.

Target binary: `/root/stormworks-re/game/stormworks64.exe` (same file worker B is reading;
read-only, concurrent reads are fine).

Write your findings to `/root/stormworks-re/PROGRESS-A.md` (create it if missing), same dated
-entry format as GOAL.md describes. Do not touch PROGRESS.md or PROGRESS-B.md.

You are run back-to-back in a loop, 24/7, with no human checking each session live. Save any
r2 project / disassembly dumps / scratch artifacts under `/root/stormworks-re/worker-A/` (e.g.
`r2-project/`), never under `/tmp` — /tmp is not durable between sessions. Before finishing,
check whether your r2 project from last session already exists there and reopen it (`r2 -p`)
instead of re-running `aaa` from scratch every time, that analysis pass is expensive and its
results don't need to be redone each cycle.
