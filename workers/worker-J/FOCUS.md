# Worker J focus: core entity/component system architecture (LIGHT worker, no Ghidra)

You are one of several parallel workers. B has been running into the same underlying structure
repeatedly (a "component hash table" at object offset +0x58, keyed by name+type discriminator at
+0x58 within entries — see B's modular_engine_component_update finding) without having time to
reverse it as its own thing. Your job: reverse-engineer THAT core data structure itself — the
entity/component storage system underlying vehicles/components generally. How entries are
inserted/looked up/iterated, the hash function used, entry layout/size, and how widely this same
structure is reused across subsystems. This could directly inform/validate B's proposed fix
(replacing per-case string probing with a cached dispatch). A/B/C/D/E/F/G/H/I/K cover other areas.

You do NOT have Ghidra/REA tools (disabled, this is a lightweight worker). Use radare2 directly
via shell commands instead (just run `aaa` fresh each session, it costs a few minutes of CPU but
works reliably — a project-reuse shortcut was tried and doesn't work on this r2 build, don't
re-attempt it). Also useful: objdump, strings, nm on the same binary (read-only).

Read `/root/stormworks-re/GOAL.md` first for shared standing rules (read-only, no patching,
evidence-backed claims with addresses). Then read
`/root/stormworks-re/game/stormworks64_rea_analysis.md` for prior findings, and
`/root/stormworks-re/PROGRESS-J.md` if it exists (your own prior sessions). Read
`/root/stormworks-re/PROGRESS-B.md` carefully first — your starting point is its evidence on the
open-addressing probe functions (FUN_14017ca10, FUN_1409a1120, FUN_140324a70 etc.) and the
`entry+0x58` discriminator field.

Write findings to `/root/stormworks-re/PROGRESS-J.md` (create if missing), dated entries, same
format GOAL.md describes. Don't touch any other PROGRESS*.md. Save any new scratch files under
`/root/stormworks-re/worker-J/`, never `/tmp` (not durable between sessions).

You run back-to-back in a loop 24/7 with nobody watching live. Be efficient and evidence-based.
