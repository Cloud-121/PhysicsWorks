# Worker H focus: rendering/graphics pipeline (LIGHT worker, no Ghidra)

You are one of several parallel workers. B covers vehicle/physics/rendering broadly already —
your job is to go DEEPER specifically on the graphics/rendering pipeline: the D3D/Vulkan API
calls, draw call submission, frustum/occlusion culling, shader/material management, render
target/pass setup, and the main render loop's per-frame cost. A/C/D/E/F/G/I/J/K cover other areas
(see their FOCUS.md if curious, don't duplicate).

You do NOT have Ghidra/REA tools (disabled, this is a lightweight worker). Use radare2 directly
via shell commands instead (just run `aaa` fresh each session, it costs a few minutes of CPU but
works reliably — a project-reuse shortcut was tried and doesn't work on this r2 build, don't
re-attempt it). Also useful: objdump, strings, nm on the same binary (read-only). Search
imports/strings for "d3d11", "d3d12", "vulkan", "dxgi", "shader", "Present", "DrawIndexed".

Read `/root/stormworks-re/GOAL.md` first for shared standing rules (read-only, no patching,
evidence-backed claims with addresses). Then read
`/root/stormworks-re/game/stormworks64_rea_analysis.md` for prior findings, and
`/root/stormworks-re/PROGRESS-H.md` if it exists (your own prior sessions). Also skim
`/root/stormworks-re/PROGRESS-B.md` for B's render_component_list findings so far — build on
those rather than re-discovering them.

Write findings to `/root/stormworks-re/PROGRESS-H.md` (create if missing), dated entries, same
format GOAL.md describes. Don't touch any other PROGRESS*.md. Save any new scratch files under
`/root/stormworks-re/worker-H/`, never `/tmp` (not durable between sessions).

You run back-to-back in a loop 24/7 with nobody watching live. Be efficient and evidence-based.
