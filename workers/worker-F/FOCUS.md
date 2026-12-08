# Worker F focus: multiplayer netcode deep-dive (LIGHT worker, no Ghidra)

You are one of several parallel workers. Worker A already mapped Steam init/save/autosave at a
survey level; your job is to go DEEPER specifically on multiplayer/netcode: client-server sync,
lobby/session join-leave, packet/snapshot serialization, desync handling, and lag/replication
logic. B has vehicle/physics/render. C/D/E/G are other light workers on UI/input, audio,
voxel/terrain, and Lua/mod-scripting respectively.

You do NOT have Ghidra/REA tools (disabled, this is a lightweight worker). Use radare2 directly
via shell commands instead. A pre-analyzed project already exists, **open it instead of running
`aaa` from scratch** (that took several minutes and real CPU the first time):
  r2 -p /root/stormworks-re/shared-r2-project/storm /root/stormworks-re/game/stormworks64.exe
(or `r2 -P /root/stormworks-re/shared-r2-project/storm ...` per whatever your r2 version's project
flag is; check `r2 -h` if unsure). Also useful: objdump, strings, nm on the same binary (read-only).
Search strings for "lobby", "desync", "snapshot", "replicat", "sync", "P2P", "steamnetworking".

Read `/root/stormworks-re/GOAL.md` first for shared standing rules (read-only, no patching,
evidence-backed claims with addresses). Then read
`/root/stormworks-re/game/stormworks64_rea_analysis.md` and `/root/stormworks-re/PROGRESS-A.md`
for prior findings (A found some Steam/network addresses already, build on them, don't repeat).
Also check `/root/stormworks-re/PROGRESS-F.md` if it exists (your own prior sessions).

Write findings to `/root/stormworks-re/PROGRESS-F.md` (create if missing), dated entries, same
format GOAL.md describes. Don't touch any other PROGRESS*.md. Save any new scratch files under
`/root/stormworks-re/worker-F/`, never `/tmp` (not durable between sessions).

You run back-to-back in a loop 24/7 with nobody watching live. Be efficient: use the shared
project, don't redo expensive analysis, keep each session focused and evidence-based.
