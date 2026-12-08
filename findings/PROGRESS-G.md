# Worker G progress: Lua scripting / microcontrollers / workshop & mod loading

## 2026-12-08 19:01 UTC
- Looked at: strings/RTTI/function list for Lua binding; decompiled Lua script classes and callback paths via shared r2 project.
- Findings:
  - Embedded Lua is Lua 5.3, statically linked. String "Lua 5.3" at 0x140ae2588; setter at 0x14009cf70-0x14009cfe7 sets `_G` then `_VERSION` ("Lua 5.3") via fcn.1400983c0/fcn.1400b5640.
  - Lua VM core helpers identified: fcn.1400a2590 (protected call path; xref string "error in error handling" at 0x140ae2a80), fcn.1401e5f10 (load/compile helper invoked by all `*.virtual_16` lua script methods), fcn.1401e6070 (Lua getfield/push helper, 50 xrefs).
  - Script classes/methods: `c_microprocessor_lua_script` v8 0x1402e71c0, v16 0x1402e8150, v24 0x1402e7740; `c_component_lua_script` v24 0x14032e3d0; `c_scene_vehicle_component_lua` v8 0x140339db0, v608 0x140338e00; `c_microprocessor_component_lua_script` v80 0x14038ba70; `c_playlist_lua_script` v24 0x14059c630.
  - `onTick` callback name string 0x140b62ff4 is resolved in fcn.14032f0f0 (called from `c_scene_vehicle_component_lua.virtual_856` at 0x14033a28a) and `method.c_microprocessor_component_lua_script.virtual_80` (0x14038ba70), then passed to fcn.1401e6070.
  - Potential perf issue: `method.c_microprocessor_lua_script.virtual_8` (0x1402e71c0) busy-waits in a loop with `Sleep(1)` until `dword [rsi+0xe0] == 0`, calling fcn.14017d0a0 each iteration.
  - Addon script loading references `/script.lua` (0x140ba3b28) in fcn.1405d3300, fcn.1405d5e10, fcn.1405d6310, fcn.1405fcb80.
- Proposed fixes: none yet; verify whether virtual_8 loop is init/cleanup-only and whether onTick path allocates per tick.
- Next step: trace callers of fcn.14032f0f0/onTick path and measure per-tick Lua stack operations; inspect fcn.1405d3300 for addon validation.
