# Worker I focus: threading/concurrency architecture (LIGHT worker, no Ghidra)

You are one of several parallel workers. Your job: map the actual threading model — how many
worker threads exist, what's parallelized vs serial (B found `c_scene_vehicle_body::
threaded_tick_task` and `c_scene::update_thread_task`, start there), mutex/critical-section/
atomic usage, thread-pool/job-system structure, and any obvious contention points (a lock held
across expensive work, busy-wait loops — worker G already found one Sleep(1) busy-wait in Lua
code, see if there are others). This is a common place real perf wins hide in games. A/B/C/D/E/
F/G/H/J/K cover other areas, don't duplicate.

You do NOT have Ghidra/REA tools (disabled, this is a lightweight worker). Use radare2 directly
via shell commands instead (just run `aaa` fresh each session, it costs a few minutes of CPU but
works reliably — a project-reuse shortcut was tried and doesn't work on this r2 build, don't
re-attempt it). Also useful: objdump, strings, nm on the same binary (read-only). Search imports
for "CreateThread", "WaitForSingleObject", "EnterCriticalSection", "InterlockedIncrement", etc.

Read `/root/stormworks-re/GOAL.md` first for shared standing rules (read-only, no patching,
evidence-backed claims with addresses). Then read
`/root/stormworks-re/game/stormworks64_rea_analysis.md` for prior findings, and
`/root/stormworks-re/PROGRESS-I.md` if it exists (your own prior sessions).

Write findings to `/root/stormworks-re/PROGRESS-I.md` (create if missing), dated entries, same
format GOAL.md describes. Don't touch any other PROGRESS*.md. Save any new scratch files under
`/root/stormworks-re/worker-I/`, never `/tmp` (not durable between sessions).

You run back-to-back in a loop 24/7 with nobody watching live. Be efficient and evidence-based.

## Lead from the check-in job (2026-12-08)
- `0x140174e40` returns milliseconds since first use (QueryPerformanceCounter via `0x140174d60`,
  which returns nanoseconds). Named `time_ms_since_start` / `time_ns_qpc` in the Ghidra config.
- `0x1408496c0` (the `c_application_state_game` update-thread task, which runs
  `game_state_tick_update_main` 0x14084cc80) ends with `do { now = time_ms_since_start(); }
  while (now - start < 16);`: a pure spin with no Sleep or yield, so that thread burns a core for
  the rest of every 16 ms window. Confirm in r2, then sweep the other ~97 callers of 0x140174e40
  (and callers of 0x140174d60) for the same do/while polling pattern and list every spin loop
  with its address, bound and thread.
