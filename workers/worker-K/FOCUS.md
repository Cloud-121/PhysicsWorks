# Worker K focus: asset streaming/loading & disk I/O (LIGHT worker, no Ghidra)

You are one of several parallel workers. Your job: texture/mesh/voxel-chunk streaming and
loading, workshop content download/validation (the generic pipeline, not Lua-script validation
specifically — that's worker G's), save-file read (not write/serialize — that's worker A's) and
general disk I/O patterns (synchronous reads on a hot path are a classic stutter cause). A/B/C/D/
E/F/G/H/I/J cover other areas, don't duplicate.

You do NOT have Ghidra/REA tools (disabled, this is a lightweight worker). Use radare2 directly
via shell commands instead (just run `aaa` fresh each session, it costs a few minutes of CPU but
works reliably — a project-reuse shortcut was tried and doesn't work on this r2 build, don't
re-attempt it). Also useful: objdump, strings, nm on the same binary (read-only). Search imports
for "ReadFile", "CreateFileA/W", "fread", "ifstream", and strings for "loading", "workshop",
".vxl"/".mesh"/texture-extension-like literals.

Read `/root/stormworks-re/GOAL.md` first for shared standing rules (read-only, no patching,
evidence-backed claims with addresses). Then read
`/root/stormworks-re/game/stormworks64_rea_analysis.md` for prior findings, and
`/root/stormworks-re/PROGRESS-K.md` if it exists (your own prior sessions).

Write findings to `/root/stormworks-re/PROGRESS-K.md` (create if missing), dated entries, same
format GOAL.md describes. Don't touch any other PROGRESS*.md. Save any new scratch files under
`/root/stormworks-re/worker-K/`, never `/tmp` (not durable between sessions).

You run back-to-back in a loop 24/7 with nobody watching live. Be efficient and evidence-based.
