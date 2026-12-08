# Worker B progress log (vehicle/physics/rendering)

(Append dated entries below, oldest first. See GOAL.md for format and rules.)

## 2026-12-08 16:44 UTC
- What I looked at: FOCUS.md, GOAL.md, prior analysis doc, worker-B opencode config (Ghidra 10G heap). Attempted Ghidra auto-analysis via REA; hit Java heap OOM in StackVariableAnalyzer + StringsAnalyzer (NGram) even at 10G. Raised worker-B config to 12G and disabled those two analyzers, killed REA/Ghidra, but opencode did not respawn the MCP server with new env (started_at unchanged), so REA/Ghidra remained unavailable. Pivoted to radare2 static analysis: ran `aaa`, saved project `/tmp/scratchpad/storm` (13,469 functions recovered). Extracted RTTI type names and large functions.

- Concrete findings (r2 evidence, project `/tmp/scratchpad/storm`):
  1. Simulation game-state update entry is `method.c_game_state_simulation.virtual_8` at `0x1407a2e40` (39,405 bytes). Its body contains 500 calls to `fcn.14017b4a0` (a strlen+memcpy string-append helper, 116 bytes) and 404 calls to `fcn.1401d6d70` (an open-addressing hash-map insert, 191 bytes). Building/appending strings and rehashing maps inside the per-tick simulation update is a likely hot-loop allocation/churn source. Addresses: `0x1407a2e40`, helper `0x14017b4a0`, map insert `0x1401d6d70`.
  2. `method.c_scene_vehicle_component_modular_engine.virtual_24` at `0x140444080` is 32,183 bytes and dispatches over many crankshaft sub-variant name lookups (`str.crankshaft`, `str.crankshaft_a/b/3/5` at `0x140b79ab8` etc.) — large per-component update with repeated string-keyed branching; candidate for a lookup table / enum dispatch cleanup.
  3. `method.c_game_state_vehicle_editor.virtual_8` at `0x140815f50` is 37,996 bytes (large editor update/render path).
  4. `method.c_application_state_game::update_thread.virtual_8` at `0x1408496c0` (272 bytes) is the game-state thread entry; `c_scene::update_thread_task` at `0x1405e6870` (205 bytes) is the scene update task entry. Both small dispatchers — the heavy work is in (1)-(3).
  5. RTTI confirms physics backend is Bullet (`btSimulationIslandManager` at `0x1400f4dc0` virtual_8 etc.) wrapped by `mm_physics_scene` / `mm_physics_scene_object_*`. Physics step cost will scale with island count; worth profiling `btSimulationIslandManager` virtual_8 and `mm_physics_scene` event handlers.
  6. Ghidra environment: worker-B config shipped with 10G heap vs the base 12G that the analysis doc says is required; auto-analysis OOMs. Disabled-analyzer env var did not take effect because REA MCP process was not restarted. Recommend aligning worker-B config to 12G (or higher) and restarting the opencode session before next Ghidra use.

- Proposed fixes (not applied):
  - In simulation update (`0x1407a2e40`): hoist/reuse string buffers instead of 500 per-tick appends; replace per-tick hash-map inserts (404x) with pre-sized/reused containers or direct indexing. Needs Ghidra decompilation to confirm which containers/strings; r2 alone can't show types.
  - Modular engine (`0x140444080`): replace repeated `strcmp`-style crankshaft variant branching with an enum-keyed dispatch table.
  - Re-run Ghidra with 12G+ heap and StackVariable/Strings analyzers disabled to get decompilation for the above.

- Exact next step: restore REA/Ghidra access (restart opencode session so worker-B 12G config + disabled analyzers take effect), then decompile `0x1407a2e40`, `0x140444080`, `0x140815f50` and their callees; quantify loop trip counts and allocation sites. If Ghidra still unavailable, continue r2-based xref/loop analysis on the saved project.
