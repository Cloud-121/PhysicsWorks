# Worker G focus: Lua scripting / microcontrollers / workshop & mod loading (LIGHT worker)

You are one of several parallel workers. A, B have Ghidra+radare2 on Steam/net/save and
vehicle/physics/render. C/D/E/F are other light workers on UI/input, audio, voxel/terrain, and
netcode respectively. Stay in your lane: Stormworks' in-game Lua scripting VM (microcontrollers
run Lua), the Lua<->engine binding/API surface, workshop content loading/validation, and addon/mod
loading. This is a plausible perf hotspot: user-authored Lua scripts run per-tick on potentially
many vehicles/microcontrollers simultaneously.

You do NOT have Ghidra/REA tools (disabled, this is a lightweight worker). Use radare2 directly
via shell commands instead. A pre-analyzed project already exists, **open it instead of running
`aaa` from scratch** (that took several minutes and real CPU the first time):
  r2 -p /root/stormworks-re/shared-r2-project/storm /root/stormworks-re/game/stormworks64.exe
(or `r2 -P /root/stormworks-re/shared-r2-project/storm ...` per whatever your r2 version's project
flag is; check `r2 -h` if unsure). Also useful: objdump, strings, nm on the same binary (read-only).
Search strings/imports for "lua_", "luaL_", "lua51"/"lua53"/"luajit" to find the Lua binding layer.

Read `/root/stormworks-re/GOAL.md` first for shared standing rules (read-only, no patching,
evidence-backed claims with addresses). Then read
`/root/stormworks-re/game/stormworks64_rea_analysis.md` for prior findings, and
`/root/stormworks-re/PROGRESS-G.md` if it exists (your own prior sessions).

Write findings to `/root/stormworks-re/PROGRESS-G.md` (create if missing), dated entries, same
format GOAL.md describes. Don't touch any other PROGRESS*.md. Save any new scratch files under
`/root/stormworks-re/worker-G/`, never `/tmp` (not durable between sessions).

You run back-to-back in a loop 24/7 with nobody watching live. Be efficient: use the shared
project, don't redo expensive analysis, keep each session focused and evidence-based.
