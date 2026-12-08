# Worker A progress log (Steam/networking/save-load/app lifecycle)

(Append dated entries below, oldest first. See GOAL.md for format.)

## 2026-12-08 18:48 UTC
- What I looked at this session
  - Opened target `/root/stormworks-re/game/stormworks64.exe` via REA/Ghidra 12.2 (checkpoint-A, SHA-256 d854d698…86e0). Reused existing Ghidra checkpoint; no re-analysis.
  - Read prior notes `stormworks64_rea_analysis.md`, `PROGRESS.md`, `FOCUS.md`, `GOAL.md`.
  - Searched defined strings for "Steam", "save", "load", "multiplayer", "network" (evidence IDs ev_1c8b…bb4d1, ev_d4fb…6bf3, ev_7d19…2a5e, ev_7531…a9a8, ev_0371…f3517).
  - Searched procedures for "save"/"load"/"network" (ev_3eb3…44eb, ev_b0e4…1741) revealing renamed helpers: steam_sign_in_request_builder, mm_network_object_host_ctor, mm_network_object_client_ctor, save_scene_with_network_sync, save_scene_vehicles_multi, game_state_save_orchestrate, autosave_manager, network_outgoing_enqueue_vehicle_load_task, scene_load_thread_task, mission_autosave_ctor.
  - Decompiled WinMain `FUN_14089bf90` (ev_9d58…5be3), `mm_network_object_host_ctor` (ev_2c58…8d6a), `mm_network_object_client_ctor` (ev_9e40…78fe), `save_scene_with_network_sync` (ev_4847…9240), `game_state_save_orchestrate` (ev_3fe5…77e4, retained, 73,898 bytes), `autosave_manager` (ev_e0a4…ee8f), `network_outgoing_enqueue_vehicle_load_task` (ev_f6c5…25ac), `scene_load_thread_task` (ev_f6e2…5c0c), `steam_sign_in_request_builder` (ev_a2ac…cedb0).
  - Resolved xrefs to `SteamAPI_RunCallbacks` (ev_e3ec…8451): 0x14027c199 (steam_sign_in_request_builder), 0x140742082 (scene_load_thread_task), 0x1408e09e8 (FUN_1408e08d0), 0x140a97bb8 (no procedure / CRT region).

- Concrete findings
  1. App entry `FUN_14089bf90` @ 0x14089bf90 (ev_9d58…5be3): CRT→WinMain; opens `log.txt` via c_debug_logger; calls `SteamAPI_Init()`, on failure shows MessageBox "Steam must be running…" and returns 1; on success `SteamInternal_ContextInit` twice (contexts at 0x140cc5678/0x140cc5660), checks Steam value 0x8bea2 → sets `DAT_140cefab8`; calls `FUN_140189400`, `FUN_14089c3d0`, `FUN_14027bb20`, `FUN_1402799f0`; main loop via `FUN_14089c630`/`FUN_14089c620` with 1000 ms tick divisor (`1000 / uVar1` ms per tick, `Sleep` if under budget); cleanup `FUN_14089c480`, `FUN_1401cc740`, `FUN_1401c3660`.
  2. Steam networking objects: `mm_network_object_host_ctor` @ 0x14018b800 (ev_2c58…8d6a) and `mm_network_object_client_ctor` @ 0x14018dde0 (ev_9e40…78fe) both register two Steam callbacks: `CCallbackImpl<136>` → `on_callback_session_request` (Steam msg 0x4e3) and `CCallbackImpl<696>` → `on_callback_session_failed` (0x4e4), via `SteamAPI_RegisterCallback`. Host ctor additionally holds mutexes and state for `DAT_140cefab8`-style auth.
  3. Save path `save_scene_with_network_sync` @ 0x140784e30 (ev_4847…9240): orchestrates scene save with network sync; computes a checksum over `param_5` bytes (memcmp against regenerated hash) to decide whether to re-upload workbench inventory; if changed, calls `network_enqueue_update_workbench_inventory` and `spatial_hash_get_or_insert`; decrements a resource counter at `*param_1+0xbbb28` by vehicle cost when `FUN_140296940()+8` char is 0. Contains an `_aligned_malloc` + `FUN_14017dd50` decompression of a blob from `param_5+0xa0`, freed after use. Note: `FUN_1409a1120` calls use `+1` length (NUL terminator) — consistent.
  4. `game_state_save_orchestrate` @ 0x14086a4c0 (ev_3fe5…77e4, retained 73,898 B): large orchestrator; writes save state, calls `SteamAPI_RunCallbacks` indirectly? (not directly in this function per pseudocode). Contains terminal-call caveat at 0x14086cf8c/0x14086cf94 to `FUN_14095ef7c` (Ghidra "Non-Returning Functions - Discovered" inference) — fallthrough excluded; if that callee returns, downstream cleanup code is missing from pseudocode. Worth re-analyzing with `REA_GHIDRA_DISABLED_ANALYZERS='Non-Returning Functions - Discovered'` if this path matters.
  5. `autosave_manager` @ 0x14080e700 (ev_e0a4…ee8f): only writes autosave files (`data/vehicles/tmp/autosave.xml`, `autosave.png`, `autosave/`) when `(iVar10+iVar8+iVar12) > 1` — i.e., sum of per-entry `+0x400` counts exceeds 1. Otherwise skips the entire vehicle serialization + PNG thumbnail render (`FUN_1407dda90`). This is a gate that may silently skip autosaves for small scenes; possible bug/UX issue. Also writes thumbnail via `FUN_1407dda90`.
  6. `scene_load_thread_task` @ 0x140741cf0 (ev_f6e2…5c0c): gated by `DAT_140cef64f` (a flag). When set, pumps Steam callbacks in a busy-wait: `while (lVar2 != -1) { SteamAPI_RunCallbacks(); Sleep(1); }` polling `*(longlong*)(base+0xbb550)`. This blocks the load thread up to completion of whatever sets that pointer to -1; `Sleep(1)` (1 ms) busy-poll. Performance smell: tight 1 ms poll loop during scene load. Also calls `FUN_1405d7b50`/`FUN_1405d6ab0` etc. Steam callback pumping on load thread.
  7. `network_outgoing_enqueue_vehicle_load_task` @ 0x140549660 (ev_f6c5…25ac): searches a slot table by `param_6`; if found with state `==1` flips to state 2 and enqueues a `c_vehicle_local_thread_task_load` (vtable at constructed object) via `FUN_14017d580`; otherwise early-returns. Swaps buffers between `lVar3+0x20` and `param_5` when `param_5[1]!=0`. Frees old buffer. Looks like a dedup/gate: if a vehicle load for that id is already in-flight, the new request is dropped rather than queued — potential cause of missing vehicle loads in multiplayer (needs verification).
  8. `steam_sign_in_request_builder` @ 0x14027be90 (ev_a2ac…cedb0): builds support sign-in URL to `https://geometa.co.uk/support_sign_in?` appending steam_auth_token, name, sid, cpu, gpu, gpumem, ram, hdd, app, version (`v1.15.27`), product "Stormworks 64-bit". Contains a blocking wait: if `DAT_140cefab8 != 0`, loops up to 30 s (`iVar2 + 30000U <= uVar3`) calling `SteamAPI_RunCallbacks()` + `Sleep(100)` until `DAT_140cefad0 != '\0'` (auth token received) or timeout. UX: up to 30 s hang on sign-in if Steam auth callback never fires. Also sanitizes Steam persona name to alphanumerics/`-_. ` (min 3 chars, else "PLAYER").
  9. `DAT_140cef64f` (byte flag at 0x140cef64f) gates a large block of Steam callback pumping + `FUN_1405d6ab0`/`FUN_1405d6f10`/`FUN_1405887f0`/`FUN_14058ef60`/`FUN_1405d7b50` during scene load; when clear, takes the else branch with `FUN_1405d6ca0` + `FUN_1405d3610`/`FUN_1405d36b0`. Likely "online/multiplayer mode" toggle. Worth confirming.

- Proposed fixes (not applied)
  - P1: scene_load_thread_task busy-wait (0x140742082): replace `Sleep(1)` poll loop with an event/signal wait on the pointer (or remove Steam callback pumping from load thread, pump on main thread). Risk: ordering of Steam callbacks vs. scene init.
  - P2: autosave_manager gate (0x14080e700): reconsider `>1` threshold; small scenes with ≤1 counted object skip autosave entirely. Either lower to `>=1` or always write. Risk: empty autosaves.
  - P3: network_outgoing_enqueue_vehicle_load_task dedup (0x140549660): if a second request for same id arrives while state==2, currently dropped; consider queueing or signaling completion. Needs runtime verification before change.
  - P4: steam_sign_in 30 s blocking wait (0x14027be90): add user-facing timeout/cancel; currently hard 30 s. Low priority (one-time).
  - P5: game_state_save_orchestrate terminal-call (0x14086cf8c): re-run analysis disabling "Non-Returning Functions - Discovered" to recover possibly-excluded fallthrough before drawing conclusions.

- Exact next step for following session
  - Decompile `FUN_14089c630`/`FUN_14089c620` (main loop tick/render) and `FUN_14089c3d0`/`FUN_14089c480` (init/cleanup) to map frame loop and Steam callback pumping on main thread.
  - Search procedures/strings for "mod_file_download", "handshake", "set_loaded" to map multiplayer handshake flow; decompile `c_network_message_*` handlers maybe via xrefs.
  - Check `mission_autosave_ctor` (0x1405d2850) and `save_vehicle_to_library_a/b` (0x1407d5580/0x1407d5a30) for save perf.
  - Re-run `game_state_save_orchestrate` with disabled non-returning analyzer if P5 pursued.
  - Keep all artifacts under /root/stormworks-re/worker-A; do not touch PROGRESS.md/PROGRESS-B.md.

- Evidence IDs referenced this session
  - ev_9d58ff46d5d6f71aa5199e70c41bdf8373440c3be5cf438f4e91c71d683f5be3 (WinMain)
  - ev_2c58892669143e1acad81905feb6b1d5cbc86c7aa8c27f3b080a92b5e4048d6a (host ctor)
  - ev_9e40732a2ed5c606898310e4481ba91653b8357e7a23c5fbeaccecf6687178fe (client ctor)
  - ev_4847066d5c94c2280a453fb5d557ac01ff1a16e2f701a01f9508826c20959240 (save_scene_with_network_sync)
  - ev_3fe56e5c88b9ce2d9bb7957abd924e4738a8ccf2039077e767cfdc941e4077e4 (game_state_save_orchestrate)
  - ev_e0a4429f2016ab765fa50ee723f481c23ee6ef540efdb1deefb3558ce4deee8f (autosave_manager)
  - ev_f6c596ef7ab4d2db0d8bd785e2cca955b25fdaeaaaf2db70f021f471cf7025ac (network_outgoing_enqueue_vehicle_load_task)
  - ev_f6e2893227ebda5b59fb61c13d352114208b221673ba928b9f67844a09db5c0c (scene_load_thread_task)
  - ev_a2aca80ea6c9298d0704b49c304e0dd72ab3aaad31891a37cae5b5398d6cedb0 (steam_sign_in_request_builder)
  - ev_e3ecc6164cd3275f13183ade8d110f26525821cb82f30abafcb846764d4b8451 (SteamAPI_RunCallbacks xrefs)
  - ev_1c8b6b0c6e7265192215f45f00236a9942d659d54773c2295639071f269bb4d1 (Steam strings)
  - ev_d4fb23acdec31180a632fffa847c6d61cf6a83e8e0015f31daf49c4024f96bf3 (save strings)
  - ev_75310f40a3de67dba739284e95c5f033153b4f3540b0842b287d0703a62ea9a8 (multiplayer strings)
  - ev_0371dd4cc29ed8bba14adb3d0143ba2757c8f140202fa4159dd20ab5ce8f3517 (network strings)
  - ev_3eb30d5f76e5147a58c4a8e18b1215d3fe4f3b88d63bb280d635e70481ee44eb (save procedures)
  - ev_b0e49412cc9239f98aee9c5f79f765abc400e54dc6fa53d5fdaee6ee34ad1741 (load procedures)
  - ev_666c4050ae1406de7a81d77c6121fdaeb1b24a9bc27f4c68378c9204883d686b (binary overview)

## 2026-12-08 18:52 UTC
- What I looked at this session
  - Reopened target `/root/stormworks-re/game/stormworks64.exe` via REA/Ghidra 12.2 checkpoint-A (SHA-256 d854d698…86e0); no re-analysis.
  - Decompiled main-loop helpers `FUN_14089c630` (ev_f1ffe…b4aec), `FUN_14089c620` (ev_0cf89…dc30), `FUN_14089c3d0` (ev_fe3c6…6665), `FUN_14089c480` (ev_eddb2…a619), and the update routine it dispatches `FUN_1408e08d0` (ev_0c79b…e07c, 66,855 UTF-16 code units).
  - Searched strings for "handshake"/"mod_file_download"/"set_loaded" (ev_c1bad…f43a, ev_24a6a…2fdc, ev_8e72f…051c) and xrefs to those string addresses (ev_51fe2…c68de, ev_5bcf3…8450f, ev_0478d…41d17); resolved containing procedure `FUN_140237a90` @ 0x140237a90 (ev_2dffc…c4bb2), decompiled its first 4,000 UTF-16 units (ev_02dfc…b3e2).
  - Decompiled `mission_autosave_ctor` @ 0x1405d2850 (ev_2bfe3…912da) and `save_vehicle_to_library_a` @ 0x1407d5580 (ev_a7996…8252).
  - Re-decompiled `game_state_save_orchestrate` @ 0x14086a4c0 (ev_ec827…e18ff, 67,270 UTF-16 code units) and paged first 4,000 units (ev_d2c86…cfd84).

- Concrete findings
  1. Main frame gate `FUN_14089c630` @ 0x14089c630 (ev_f1ffe…b4aec): returns 0 (skip frame) when param_1+0xda0 is set and `DAT_140ced670==0` after calling `FUN_14008e2b0(0x10001,0)`; also returns 0 when both param_1+0xadf0 and +0xadf8 are null. Otherwise 1. `FUN_14089c620` @ 0x14089c620 (ev_0cf89…dc30) simply calls `FUN_1408e08d0(param_1+0x13d0, param_1)` — the real per-tick update.
  2. `FUN_1408e08d0` @ 0x1408e08d0 (ev_0c79b…e07c) is a state machine over `param_1[0x134a]` (states 0–4): updates timing counters (`param_1+0x9a54`), pumps Steam callbacks via `SteamAPI_RunCallbacks()` in state 4, swaps GL buffers (`param_2[0x1b4]`), and on a state transition (param_1[2]!=0) spawns an `mm_thread_task` (`param_1[0x1348]`) via `FUN_14017d580` with vtable `mm_application<c_application_data>::thread_task_state_destroy`. State 3 busy-waits up to 100 ms polling `FUN_1401b1880`/`FUN_1408d7e60` before transitioning. Hot-path smell: state 3’s 100 ms poll loop plus `SteamAPI_RunCallbacks()` on the render thread in state 4.
  3. `FUN_14089c3d0` @ 0x14089c3d0 (ev_fe3c6…6665) constructs the platform/application object: vtables `mm_platform`, `mm_application<c_application_data>`/`c_application`, calls `c_application_data_ctor` and `FUN_14089cf90`; `FUN_14089c480` @ 0x14089c480 (ev_eddb2…a619) calls `FUN_14089ce60` + `FUN_14089c500` (cleanup).
  4. Network message registry `FUN_140237a90` @ 0x140237a90 (ev_2dffc…c4bb2 / ev_02dfc…b3e2) registers ~30 message types with name strings and lengths, including `client_to_server_handshake`, `client_to_server_set_loaded`, `client_to_server_request_mods`, `server_to_client_handshake`, `server_to_client_fail_handshake`, `server_to_client_update`, `server_to_client_set_network_tick`, `server_to_client_connected_players`, `server_to_client_player_disconnected`, `server_to_client_send_mods`, `server_to_client_downloads_complete`, `server_to_client_set_vehicle_data`, `server_to_client_use_workbench`, `client_to_server_request_spawn_vehicle`, etc. All three handshake string xrefs (ev_51fe2…c68de, ev_5bcf3…8450f, ev_0478d…41d17) resolve inside this single registration routine; no separate handler procedure named "handshake" exists in the function inventory.
  5. `mission_autosave_ctor` @ 0x1405d2850 (ev_2bfe3…912da) sets autosave path to `data/missions/autosave` (lua script vtable `c_playlist_lua_script`), supporting the prior autosave_manager (0x14080e700) finding.
  6. `save_vehicle_to_library_a` @ 0x1407d5580 (ev_a7996…8252) builds `data/vehicles/<name>` path, calls `vehicle_save_serializer` + `save_write_bin_entries` + `FUN_1407dda90` (thumbnail render) and frees multiple buffers; allocates with `_aligned_malloc(size,0x10)` then copies. Contains repeated string concatenation and at least two separate file-write passes (binary entries + thumbnail) per saved vehicle.
  7. `game_state_save_orchestrate` @ 0x14086a4c0 (ev_ec827…e18ff) is very large (67,270 UTF-16 code units) with a terminal-call caveat at 0x14086cf8c/0x14086cf94 to `FUN_14095ef7c` (Ghidra “Non-Returning Functions - Discovered” inference); first page shows a 100 ms throttle (`uVar35 = now - *(param_1+0xce48c)`, capped at 100) and calls `FUN_1401acee0(param_2+0x1a0,0,1)` plus `FUN_140189280` on a nested object before proceeding.

- Proposed fixes (not applied)
  - P6: State 3 in `FUN_1408e08d0` (0x1408e08d0) polls up to 100 ms; replace busy-wait with a condition/event on the same object (`param_1[0x1344]`) or remove polling from the render thread. Risk: state-transition ordering.
  - P7: State 4 calls `SteamAPI_RunCallbacks()` on the render/update thread (0x1408e08d0); if callback handlers touch scene state, pump on a dedicated thread or gate. Risk: reentrancy.
  - P8: `save_vehicle_to_library_a` (0x1407d5580) does two file passes + thumbnail per vehicle; consider batching/deferring thumbnail render or caching serialized bytes. Needs runtime measurement.
  - P9: `game_state_save_orchestrate` terminal-call at 0x14086cf8c should be re-analyzed with `REA_GHIDRA_DISABLED_ANALYZERS='Non-Returning Functions - Discovered'` before drawing conclusions about fallthrough cleanup (carried from P5).

- Exact next step for following session
  - Page more of `FUN_140237a90` (0x140237a90) to capture the full message-id table and field offsets; then find the dispatch site that consumes these registered names (search xrefs to `param_1+0x50`-style fields or to `FUN_1409a1120` message registrants).
  - Decompile `FUN_14089cf90` (called from `FUN_14089c3d0`) and `FUN_14089ce60`/`FUN_14089c500` (cleanup) to map init/teardown and settings load.
  - Search strings for "autosave", "quick_save", "save_game" and trace xrefs to locate save entry points beyond `game_state_save_orchestrate`.
  - Re-run `game_state_save_orchestrate` with disabled non-returning analyzer if P9 pursued.
  - Keep all artifacts under /root/stormworks-re/worker-A; do not touch PROGRESS.md/PROGRESS-B.md.

- Evidence IDs referenced this session
  - ev_f1ffe72f5f509dfec232050dcc104df30a5d3a687fb77ab131f02606c78b4aec (FUN_14089c630)
  - ev_0cf89f457a3d33c7e4ef3bf4e9d84643de15e9a36d176a40ed533e7797f5dc30 (FUN_14089c620)
  - ev_fe3c68362720a605c1a9bb49d6de9c4172017ae71d9e997b6fe8cbe3566665 (FUN_14089c3d0)
  - ev_eddb21998cb9bff58073ad2c7edbb252f34191561029c32ad716dc308115a619 (FUN_14089c480)
  - ev_0c79bfe10546ee6aa61dcc1b174a3a6d440ae2e7714f782384518d9cb424e07c (FUN_1408e08d0)
  - ev_c1bad0dfc142a3bab69c6fb000f9dc54179a9e529c0454989839cd97fb36f43a (handshake strings)
  - ev_24a6a48e77862f3ddce5916f9cdc553d8f2bbb25c9504f84e922f934b1302fdc (mod_file_download strings)
  - ev_8e72f9b457822016d79f3433390108466606c16c5f01d11290d76f8f2bda051c (set_loaded strings)
  - ev_51fe21a88fd27f4cae7114b36dc6750e1295a35619a5ebf5b2c0de15b86c68de (xref 0x140b12ea8)
  - ev_5bcf39de22886a42787159a0efe43dad7ea03ba1bdba8daf795a7246aa38450f (xref 0x140b13008)
  - ev_0478d40b911949f0e513be6df7a1180be1dcc9fbf169954202ab68ce7fd41d17 (xref 0x140b12f50)
  - ev_2dffc42259ccc2b156fa6bcf17c4e1c4dceace5ca6c458277219f7ca137c4bb2 (containing procedure 0x140237a90)
  - ev_02dfc599a2816cd60526164011b92db3112c91c7f6d19829b58fdbc6737bb3e2 (FUN_140237a90 pseudocode page)
  - ev_2bfe34caad83f3b3db7458b8f4d588c319c392c3c6f44295da3900a8ff912da2 (mission_autosave_ctor)
  - ev_a7996ef7308bdf6799f0c1ce93c644fb8f13dad7e9f233cf0be6c451154b8252 (save_vehicle_to_library_a)
  - ev_ec827c5f4a42bd38b536809b0a715c272b4ca832ba7ac0205dcce6b0459e18ff (game_state_save_orchestrate re-decompile)
  - ev_d2c86c75c95a916b7b27cfc4b259bae4d1e35df6028be6659a3ed8a8dd1cfd84 (game_state_save_orchestrate pseudocode page)

## 2026-12-08 18:55 UTC
- What I looked at this session
  - Reopened target via REA/Ghidra 12.2 checkpoint-A (no re-analysis). Decompiled init/cleanup helpers `FUN_14089cf90` (ev_4a50…ffa75 / ev_829d…976c), `FUN_14089ce60` (ev_dd7d…ae04 / ev_6413…4966), `FUN_14089c500` (ev_0bba…84a07 / ev_be38…06df05).
  - Searched strings for "autosave" (ev_f78b…39fd) and "save_game" (ev_c28f…0a0d); resolved xrefs for autosave string addresses (ev_7b3e…c0e8, ev_ab3c…0f66, ev_518d…cae90) and containing procedures `FUN_140794ef0` (ev_08fc…f5d4), `FUN_14083a7b0` (ev_1da1…236b), `FUN_14084b0d0` (ev_d501…e7a3).
  - Decompiled `FUN_140794ef0` (ev_2f2d…364e / ev_ec7d…8e58) and paged first 2,500 of 28,333 units of `FUN_14084b0d0` (ev_1cc3…9e3 / ev_8b1b…248a4).
  - Paged `FUN_140237a90` further (offset 4000/66855, ev_d822…7001) revealing more message names (set_input, end_chat_message, send_voice_message, update_voice_state, use_interactable, pickup_movable_object, collect_loot, set_throwing, repair_vehicle, use_vehicle_button, set_vehicle_button_float_input, attach/detach_character_to_seat, attach/detach_from_ladder/handle).
  - Checked analysis settings (ev_4a50… no-op): no runtime control for disabling Ghidra "Non-Returning Functions - Discovered" analyzer; P9/P5 deferred.

- Concrete findings
  1. `FUN_14089cf90` @ 0x14089cf90 (ev_4a50…ffa75): constructs `mm_application_kernel` with vtables for sections help/performance/gpu/profiler/network, inits signal/mutex (`param_1+0x933`), network section at +0x81e, calls `FUN_1408976a0` (+0x828) and `FUN_1401d73e0` (+0x885). Init-time allocation of network state.
  2. `FUN_14089ce60` @ 0x14089ce60 (ev_dd7d…ae04): destructor releases six owned objects at offsets 0x1344–0x1349 (null-checked vtable calls) plus `FUN_1408dd020(param_1+0xa02)` and terminal call `FUN_14027d2f0(param_1+1)` (ev_6413…4966 caveat: terminal call at 0x14089cf84, fallthrough excluded; if it returns, downstream cleanup is unobserved).
  3. `FUN_14089c500` @ 0x14089c500 (ev_0bba…84a07): frees a `mm_resource_buffer_type<34962>` (vtable at param_1+0xdb0), calls `FUN_1409b6ac0` if buffer present, then `FUN_1401bea60` (terminal call at 0x14089c56a).
  4. Autosave strings expanded (ev_f78b…39fd): `autosave_disabled`, `editor_autosave_slot_microprocessor`, `editor_autosave_slot_vehicle`, dedicated-server `save_name`/`autosave_server`, `Backups of the 10 most recent autosaves.`, mission autosave paths `data/missions/autosave` and `data/missions_tmp/autosave`. Xrefs: autosave.xml (0x140b10b50) only in `autosave_manager` (0x14080e700); `data/missions/autosave` (0x140ba39f8) only in `mission_autosave_ctor` (0x1405d2850); generic "autosave" (0x140b17b90) in 9 sites including `FUN_140794ef0`, `FUN_140742a36/bce/d1b`, `FUN_140794fe7`, `FUN_14083dc04`, `FUN_14084c0ee`.
  5. `FUN_140794ef0` @ 0x140794ef0 (ev_2f2d…364e): constructor of `c_game_save_thread_task` (vtable) with embedded mutex/signal; sets its task name to "autosave" (`FUN_1409a1120(...,"autosave",...)`). Confirms a dedicated save thread task type beyond autosave_manager.
  6. `FUN_14084b0d0` @ 0x14084b0d0 (ev_1cc3…9e3, 28,333 code units): large save/load orchestration; writes `param_1+0xce228/0xce230/0xce238` (self/param_2/param_3), sets `*(param_3+0x48)=1`, reads online flag `DAT_140cef64e` into `*(param_3+0x4b)` and, when clear, initializes Steam context and calls vtable +0x160; when set, calls Steam context +0x158. Sets `DAT_140cef64e`-gated Steam paths. Likely main save/load entry gated by online mode.
  7. `FUN_14083a7b0` @ 0x14083a7b0 (ev_97dc…5969, 58,823 code units): references "autosave" string; huge, not yet paged; likely the bulk save/load worker. Candidate for perf (string handling/allocation) — page later.

- Proposed fixes (not applied)
  - P10: `FUN_14089ce60` terminal call at 0x14089cf84 (ev_6413…4966) hides fallthrough cleanup; re-run with analyzer disabled or inspect `FUN_14027d2f0` directly before assuming no cleanup.
  - P11: `FUN_14084b0d0` Steam context init on save/load thread when online (DAT_140cef64e) — potential reentrancy; verify whether Steam calls are thread-safe there. Needs runtime/dynamic evidence.
  - P12: `c_game_save_thread_task` ("autosave") at 0x140794ef0 is a dedicated thread; confirm whether autosaves run on a worker or block the main thread (cross-check with autosave_manager 0x14080e700 gate).

- Exact next step for following session
  - Page `FUN_14084b0d0` further (offset 2500+) and `FUN_14083a7b0` first pages to map save/load flow and hot loops.
  - Decompile `FUN_14083dc04` and `FUN_14084c0ee` (autosave xref sites) to see save scheduling.
  - Search strings for "save_name", "server config", "autosave_server" to locate dedicated-server save path.
  - Keep artifacts under /root/stormworks-re/worker-A; do not touch PROGRESS.md/PROGRESS-B.md.

- Evidence IDs referenced this session
  - ev_4a5095283c0cd15040c203b5797385e03da49929d0cd168a5b5bd163752ffa75 (FUN_14089cf90 summary)
  - ev_829db3f862b5521885bb054ce809c5a3f4c2cddd87950c85bc49bd452e1c976c (FUN_14089cf90 pseudocode)
  - ev_dd7db574a37384117f46a8172ea1ed5af77f340e535fb0b03ae6e7548949ae04 (FUN_14089ce60 summary)
  - ev_641338d678303a034cbc8899352911bd339ddffdeb246091a28dfff351054966 (FUN_14089ce60 pseudocode)
  - ev_0bba1c60833d49d1060e458b4effb4d06dd438c2472a4d2ba9b0a0f100184a07 (FUN_14089c500 summary)
  - ev_be38bdc1ce8de249710b617b7dcdd790ea21941e20af47d9577614248d06df05 (FUN_14089c500 pseudocode)
  - ev_f78b54cfb04690a547a36eb8cf19094ebd07e0f317e5f1ef3792ff99dd7c39fd (autosave strings)
  - ev_c28fd9e3efa111da4f52b80a4edcec99879436776e2ac4ee4e907aeca88c0a0d (save_game strings)
  - ev_7b3e96976ea796c480b30df79f05fbb751b325fc599e53cba7c5e54f6545c0e8 (xref 0x140b10b50)
  - ev_ab3c3dd1ac68ca7c66087951533fbb4dd8cb674c061e5795ad8ce387c2980f66 (xref 0x140ba39f8)
  - ev_518db4c9a90382980540ce6d74d91e6dc3256c9374de75f127e8e7134b5cae90 (xref 0x140b17b90)
  - ev_08fce8ea3ec816ea0518a2f5e1ea55e6d1394e2483162e15d81d6c1ac8f5f5d4 (containing proc 0x140794fe7)
  - ev_1da1809f15ff1abae38560457afafb30a64c6f8bda6f611930ba4175673e236b (containing proc 0x14083dc04)
  - ev_d5019d6130c64fe16e7f96a42e734ff403db3b2729ca257661f8fa84eb78e7a3 (containing proc 0x14084c0ee)
  - ev_2f2d6c996b8ef09da9431d52249f79235e1770c2ac6248b2e09102340765364e (FUN_140794ef0 summary)
  - ev_ec7d82c328e0de52971343cccd62fd6d988ab35120ada75a54f9267c14188e58 (FUN_140794ef0 pseudocode)
  - ev_1cc3dbe057b8efe4a915456bb785863ce02d25cbab3f0e11d7e60a449a8dc9e3 (FUN_14084b0d0 summary)
  - ev_8b1bae18569618761fbcc82d2cfa7186ecbf19d7d69215354d8c43c7592248a4 (FUN_14084b0d0 pseudocode)
  - ev_97dc21abc90d9b2628713c5937bd370af346afbb0685a95db54f814000f65969 (FUN_14083a7b0 summary)
  - ev_d8225a5d1ddd3833204fe799ccaf273638c62b632f0e6b3ff3a170489f8b7001 (FUN_140237a90 pseudocode page)

## 2026-12-08 18:59 UTC
- What I looked at this session
  - Reopened target via REA/Ghidra 12.2 checkpoint-A (SHA-256 d854d698…86e0); no re-analysis.
  - Searched strings for "save_name"/"autosave_server"/"server config" (ev_bb50…aefb, ev_043f…e065, ev_d958…fc40) and xrefs to "autosave" string 0x140b17b90 (ev_71e0…50e7).
  - Resolved containing procedures for all 9 xref sites (ev_70ce…c60f, ev_9438…ec37, ev_2e94…2bad, ev_08fc…f5d4, ev_1da1…236b, ev_d501…e7a3, ev_aafd…4c66, ev_ac62…f1ce, ev_b11e…c3f2): network_outgoing_state_serializer_b @ 0x1407425a0, FUN_140794ef0 @ 0x140794ef0, FUN_14083a7b0 @ 0x14083a7b0, FUN_14084b0d0 @ 0x14084b0d0, FUN_140241d10 @ 0x140241d10, FUN_140621580 @ 0x140621580, FUN_1406325f0 @ 0x1406325f0.
  - Decompiled FUN_14084b0d0 (ev_1cc3…9e3 / ev_31f3…9b1d, 6,006 bytes, 87 blocks), FUN_14083a7b0 (ev_97dc…5969 / ev_fa53…4a76, 13,624 bytes, 411 blocks), FUN_140241d10 (ev_1cde…c298), FUN_140794ef0 (ev_ec7d…8e58), and first 4,000 of 152,467 UTF-16 units of network_outgoing_state_serializer_b (ev_dc14…b4ae).
  - Procedure info: FUN_14084b0d0 6,006 B / 87 blocks (ev_2a70…261cf); FUN_14083a7b0 13,624 B / 411 blocks (ev_e532…a337).

- Concrete findings
  1. Server config defaults constructor FUN_140241d10 @ 0x140241d10 (ev_1cde…c298): builds a config struct with defaults: autosave slot name "autosave", server name "Stormworks-Server", multiplayer port 0x63dc (25564), map "data/tiles/island12.xml", and a 0x63dc? wait port field at param_1+0x44 = 0x1e (30) and param_1+0x48? Actually sets *(param_1+0x44)=0x1e, param_1[9]=0x1e (max players 30), param_1[0xb]=0x17 (23?), map path length 0x17+1. Useful for dedicated-server save defaults and "autosave_server" fallback.
  2. Save/load entry FUN_14084b0d0 @ 0x14084b0d0 (ev_1cc3…9e3): sets param_1+0xce228/230/238 to self/param_2/param_3, flags param_3+0x48=1, reads online flag DAT_140cef64e into param_3+0x4b. If offline (0): SteamInternal_ContextInit + vtable +0x160. If online: builds "+connect <addr>" from param_3+1000 and calls Steam context vtable +0x158 ("connect"), then FUN_14086d7f0. Also loads "data/game_constants.xml" via FUN_140183bc0 and applies slider UI texture. Confirms DAT_140cef64e is the online/multiplayer toggle for save/load (matches prior session).
  3. Init/UI routine FUN_14083a7b0 @ 0x14083a7b0 (ev_97dc…5969): resets DAT_140cef64f=0 and DAT_140cef64e=0 (offline defaults), DAT_140cfe3a9/ab/ad from adjacent globals, calls FUN_140278ba0(param_3+0x50, param_2), FUN_14021abb0/18910, FUN_140266d00, FUN_140848490, builds main-menu UI composite (c_ui_main_menu_interface) and loads slider_bar/atlas_box_icon textures. Sets param_3+0x48=0. So offline flags are cleared at init before scene load sets them.
  4. Autosave string references (0x140b17b90) resolve into 9 sites; three are in network_outgoing_state_serializer_b @ 0x1407425a0 (at 0x140742a36, 0x140742bce, 0x140742d1b) — a 28,753-byte non-contiguous function (terminal-call caveat at 0x1407495e5/5ed to FUN_14095ef7c). Likely multiplayer outgoing-state serialization includes autosave handling. Needs paging to confirm hot loops; pseudocode is 152,467 UTF-16 code units (ev_ba66…13c2).
  5. Dedicated-server save command string at 0x140ba9e80: "?save <save_name>" with help text "Dedicated server only, lets you force the dedicated server to save. save_name parameter is optional and default uses save_name from server config (If config setting is left blank it will save to autosave_server.)" (ev_d958…fc40). Confirms dedicated-server manual save path and autosave_server fallback.
  6. FUN_140794ef0 @ 0x140794ef0 (ev_ec7d…8e58): c_game_save_thread_task constructor sets task name to "autosave" (FUN_1409a1120(...,"autosave",...)); confirms dedicated save thread task type. 307 bytes.

- Proposed fixes (not applied)
  - P13: FUN_140241d10 defaults set max players to 30 (0x1e) and port 25564; not a bug, but documents default. No change proposed.
  - P14: network_outgoing_state_serializer_b is 28,753 bytes with terminal-call caveat; page its pseudocode (offset 4000+) to look for per-vehicle serialization loops and autosave gates before proposing perf fixes.
  - P15: FUN_14084b0d0 online branch builds "+connect <addr>" and calls Steam vtable +0x158 on the save/load thread; verify Steam thread-safety (carried P11).

- Exact next step for following session
  - Page network_outgoing_state_serializer_b pseudocode (offset 4000+) focusing on the three autosave string sites (0x140742a36, 0x140742bce, 0x140742d1b) to map outgoing-state serialization and any per-entity loops.
  - Decompile FUN_140621580 (15,203 B) and FUN_1406325f0 (9,281 B) (autosave xref containers) to see save scheduling.
  - Search strings for "autosave_server" exact and "save_game"/"quick_save" to locate manual save entry points beyond game_state_save_orchestrate.
  - Keep artifacts under /root/stormworks-re/worker-A; do not touch PROGRESS.md/PROGRESS-B.md.

- Evidence IDs referenced this session
  - ev_bb50bcc21e010ecd06a69eb5d453148cdd27fc47af1ebab347bc4cc46901aefb (save_name strings)
  - ev_043f557eb5820d7e8b888124fcb151b1b7240a1a138b18ab3a3b3c9e494ee065 (autosave_server strings)
  - ev_d9587a2d8a883d76a0f8699d94073509b35209c176ef092f706ba388ab4ffc40 (server config strings)
  - ev_71e00df9df97945d338a40eb3a03377d2aed45e15d80680a63b9d37b519550e7 (xrefs 0x140b17b90)
  - ev_70ced10daf615fe5b708e399ef730731ce6f7a1661fc15ee9b3b318e4b3fc60f (containing proc 0x140742a36)
  - ev_94388fbf5d1f5817da58a6437ee2f4a347af717318f74a23a8c5460778d5ec37 (containing proc 0x140742bce)
  - ev_2e94baf2181f10b630a1cd913a00eb1dcbefbce3bb88aa871fbc3f747bc62bad (containing proc 0x140742d1b)
  - ev_08fce8ea3ec816ea0518a2f5e1ea55e6d1394e2483162e15d81d6c1ac8f5f5d4 (containing proc 0x140794fe7)
  - ev_1da1809f15ff1abae38560457afafb30a64c6f8bda6f611930ba4175673e236b (containing proc 0x14083dc04)
  - ev_d5019d6130c64fe16e7f96a42e734ff403db3b2729ca257661f8fa84eb78e7a3 (containing proc 0x14084c0ee)
  - ev_aafd14cfaee8507f6e7146297b6289b687a11c723fdc7a7b525f63146b964c66 (containing proc 0x140241d75)
  - ev_ac62b635f6dd7922732edd81408ff23eee2d484b7fc683e30941be3aaa5ff1ce (containing proc 0x140624a52)
  - ev_b11e782c861d58dec1b74e2bf00769121c1e3cf4d0190c39e08b1460c0d9c3f2 (containing proc 0x140634307)
  - ev_2a707a61aba996f9db9f1df3408113fd312388c0e4ec495bff6e99965da261cf (FUN_14084b0d0 info)
  - ev_e5325ca6fe6ef4fc3296448309b0b367b4f84432a62037724489dab4b7fca337 (FUN_14083a7b0 info)
  - ev_1cc3dbe057b8efe4a915456bb785863ce02d25cbab3f0e11d7e60a449a8dc9e3 (FUN_14084b0d0 pseudo)
  - ev_31f31bcb1e97a064d6d10a46b2a7ee4d0f77c9a6fb906aff91accdafb1489b1d (FUN_14084b0d0 pseudo page)
  - ev_97dc21abc90d9b2628713c5937bd370af346afbb0685a95db54f814000f65969 (FUN_14083a7b0 pseudo)
  - ev_fa53b68384823454184124a9044e6d3b25d6bb5651da03ec814d7e14bc44a476 (FUN_14083a7b0 pseudo page)
  - ev_1cde77623d390edf225c716802d4f452b2de739b0dac418e9302205daa9bc298 (FUN_140241d10 pseudo)
  - ev_ec7d82c328e0de52971343cccd62fd6d988ab35120ada75a54f9267c14188e58 (FUN_140794ef0 pseudo)
  - ev_ba66b885a717649abde8e2e9103fd5ce2704e733afd9e1ce877e1617570013c2 (network_outgoing_state_serializer_b pseudo)
  - ev_dc14445a93f70ef35c3c4271fb6c272f0929a5f0a6ea3ce6a2e155248538b4ae (network_outgoing_state_serializer_b pseudo page)

## 2026-12-08 19:03 UTC
- What I looked at this session
  - Reopened `/root/stormworks-re/game/stormworks64.exe` via REA/Ghidra 12.2 checkpoint-A (SHA-256 d854d698…86e0); no re-analysis.
  - Paged `network_outgoing_state_serializer_b` @ 0x1407425a0 (28,753 bytes, non-contiguous) pseudocode offsets 0–20,000 of 152,467 UTF-16 code units (ev_9650…0740, ev_8d83…dc1a, ev_6943…cbfa, ev_a3e9…e557).
  - Decompiled/paged `FUN_140621580` @ 0x140621580 (71,794 code units) offsets 0/4,000/8,000 (ev_b59a…7c2e, ev_db44…d740, ev_ea56…9efe, ev_848d…8666) and `FUN_1406325f0` @ 0x1406325f0 (42,380 code units) offsets 0/4,000/8,000 (ev_de87…1df7, ev_13d9…0aea, ev_f2d2…da22, ev_01bc…4d96).
  - Searched strings: "autosave_server" (ev_043f…e065), "save_game" (ev_c28f…0a0d), "quick_save" (ev_38a0…c3ff, no matches).

- Concrete findings
  1. `network_outgoing_state_serializer_b` @ 0x1407425a0 (ev_2bf3…a81c) is the outgoing-state serializer plus save-notification hub, not just network I/O. It holds a gate `param_1[0x96]` that, when set with `param_1[0x95]==0` and online flag `DAT_140cef64f` set, loops over `*(param_1+0x4cc0)` entries and only clears `param_1[0x96]` when every entry's `+0x10 == 5`; otherwise it jumps past the gate (LAB_140742795). This is a wait-for-all-network-objects-ready barrier before serialization.
  2. When a save handle exists (`param_1[0x95]!=0`), it checks disk space (`FUN_14017d0a0`); on failure enqueues a `c_event_logic_to_game_notification` with title "SAVE FAILED" / "SERVER SAVE FAILED" and body "You may be out of disk space." to the event queue (param_6). On the success path it compares a checksum over `*param_1+0xbbb48/0xbbb50`; if changed it calls `FUN_140694b40(param_6, *param_1+0xbbb48)` (network update of workbench inventory) and constructs an `autosave` resume-save-name event (`c_event_logic_to_game_set_resume_save_name`).
  3. When `*(param_1+0xbbba9)` is set, it clears the flag, calls `FUN_1405d6ca0`, resets per-vehicle state (`+0x90=0`, `+0x94=0`) for every entry in the vehicle table (`*param_1+0x188/0x198`) and calls `FUN_1405d3300` per vehicle with name "autosave", then `FUN_1405d36b0`. This is a per-vehicle reset/serialization loop on the save path.
  4. When `*(param_1+0xbbbaa)` is set, it builds a `"saves/autosave…"` path (writes the literal "autosave" into the path) and calls `FUN_1401f1fa0(local_8e0+8, "working", path, 4)`; on failure enqueues "SERVER SAVE FAILED" / "You may be out of disk space." When `*(param_1+0xbbbb8)!=0`, it builds a second `"saves/<name>"` path and performs another file operation. Finally it enqueues `c_event_logic_to_game_save_persistent_data`.
  5. `FUN_140621580` @ 0x140621580 and `FUN_1406325f0` @ 0x1406325f0 both enumerate `data/vehicles/tmp` and `data/microprocessors/tmp` (via `FUN_1408dcc90`/`FUN_1408dc720`), parse filenames (including a `strncmp` for "."), and repeatedly allocate/rebuild strings and paths (`FUN_14017ca10`/`FUN_1409a1120`) before calling `FUN_140254990`/`FUN_1401f0680` per entry. These look like temp-save cleanup/recovery passes that do per-file string work and I/O; potential startup/save-path overhead but no unbounded nested vehicle loop beyond directory size.
  6. String search "save_game" resolves only to RTTI name `c_ui_element_save_game_dialog` @ 0x140cdc9b0; "quick_save" has no Ghidra-defined string; "autosave_server" only appears in the dedicated-server help text at 0x140ba9e80. Manual save entry points beyond `game_state_save_orchestrate` and this serializer are not visible through strings.

- Proposed fixes (not applied)
  - P16: `network_outgoing_state_serializer_b` barrier (0x1407425a0) waits until all `+0x4cc0` entries report state 5; if a single object never reaches state 5 the gate blocks serialization indefinitely. Add a timeout/fallback or log which entry is stuck. Needs runtime capture to confirm.
  - P17: per-vehicle reset loop in the same function (0x1407425a0, "autosave" path) calls `FUN_1405d3300` for every vehicle on save; consider batching or skipping unchanged vehicles. Needs measurement; terminal-call caveat at 0x1407495e5/5ed to `FUN_14095ef7c` hides fallthrough cleanup.
  - P18: `FUN_140621580`/`FUN_1406325f0` do per-entry string allocation and path rebuilds over temp directories; could be optimized by reusing buffers, but likely low frequency (load/startup). No change proposed without profiling.

- Exact next step for following session
  - Capture runtime evidence (Wine launch + scanmem or Frida) for the network-object state values (`+0x4cc0`/`+0x10`) to verify P16, and measure save time with many vehicles to validate P17.
  - Re-run `network_outgoing_state_serializer_b` with `REA_GHIDRA_DISABLED_ANALYZERS='Non-Returning Functions - Discovered'` if fallthrough cleanup (0x1407495e5/5ed) matters.
  - Search xrefs to `c_ui_element_save_game_dialog` (0x140cdc9b0) and decompile the save-game dialog handler to find manual save entry beyond `game_state_save_orchestrate`.
  - Keep all artifacts under `/root/stormworks-re/worker-A`; do not touch `PROGRESS.md` or `PROGRESS-B.md`.

- Evidence IDs referenced this session
  - ev_2bf3cec5dfd5a034eb2d9dd80a0cf6670699c63c2814bf77495ff379c42ba81c (network_outgoing_state_serializer_b summary)
  - ev_9650142146c73fdea6e7398af7eba6becc346fedf1155e2965c30e90c9170740 (network pseudo page 4,000)
  - ev_8d835a814099cc04ebc010c5db288ab6c67c89561832fe58a8bdf3f96124dc1a (network pseudo page 8,000)
  - ev_69434eb3da9129f1fcb7f572aaf4d2a65603d5af09ecdff2af7ee444ef02cbfa (network pseudo page 12,000)
  - ev_a3e9438f6c173499074785ae987fea5236406683ee75767a2f31e95af060e557 (network pseudo page 16,000)
  - ev_b59a1845e8bb7bd37767454da933dc06eb9f03614534fbce3a5ff610871b7c2e (FUN_140621580 summary)
  - ev_db44ab3b3725c0268c9cb2c867f3146c41d7bae4cac835d53a7a57b60207d740 (FUN_140621580 page 0)
  - ev_ea564e39ebd83342fe55c0c54db4f5398c5af9286406cf1e32a8571181739efe (FUN_140621580 page 4,000)
  - ev_848d80c6f69bc83445172da4c2d198d6532464823440e81bcbac34222fd38666 (FUN_140621580 page 8,000)
  - ev_de877f3925c3d9d46fc9ab9c89d2c5caf3c64cd570b2208b0ae1e48719f21df7 (FUN_1406325f0 summary)
  - ev_13d954e13c0053615385d63032a8e7505f0a3c01649901f638e3b3583d780aea (FUN_1406325f0 page 0)
  - ev_f2d2a51bf142c5cd69d347de3c05fd479e2ebfc9158757592d85ce29532fda22 (FUN_1406325f0 page 4,000)
  - ev_01bc788325a1c8757bee153d6f092cc0675e0f1324df04aa93bace789a864d96 (FUN_1406325f0 page 8,000)
  - ev_043f557eb5820d7e8b888124fcb151b1b7240a1a138b18ab3a3b3c9e494ee065 (autosave_server strings)
  - ev_c28fd9e3efa111da4f52b80a4edcec99879436776e2ac4ee4e907aeca88c0a0d (save_game strings)
  - ev_70ced10daf615fe5b708e399ef730731ce6f7a1661fc15ee9b3b318e4b3fc60f (containing proc network 0x1407425a0)

## 2026-12-08 19:15 UTC
- What I looked at this session
  - Reopened `/root/stormworks-re/game/stormworks64.exe` via REA/Ghidra 12.2 checkpoint-A (SHA-256 d854d698…86e0); no re-analysis.
  - Resolved xrefs to `game_state_save_orchestrate` @ 0x14086a4c0: callers at 0x14084d0ee (inside `game_state_tick_update_main` @ 0x14084cc80) and 0x140d46d60 (data slot).
  - Decompiled `game_state_tick_update_main` @ 0x14084cc80 (1,776 bytes, 6 basic-block ranges; ev_07e3…34c08 / ev_18b9…bef4c).
  - Decompiled `game_state_sync_dispatch` @ 0x14084f550 (44,520 code units; ev_3753…40a19 / ev_06a9…bebc) and paged `network_event_dispatcher` @ 0x140790850 (76,072 code units) offsets 0–4,000 and 4,000–12,000 (ev_75d8…c512 / ev_5fc6…a261 / ev_f38a…0fd6).
  - Searched procedures for "dispatch" (ev_9e75…645c) and strings for "message" (ev_b9bc…8e11); confirmed `network_event_dispatcher` and `game_state_sync_dispatch` are the only app-defined dispatchers (plus CRT `DispatchMessageW`).

- Concrete findings
  1. `game_state_tick_update_main` @ 0x14084cc80 (ev_18b9…bef4c) is the multiplayer tick driver. In the offline branch (DAT_140cef64f==0) it pumps `network_session_tick` and reconciles a 0xff0000dc-flagged UI buffer (memcmp-gated). In the online branch (DAT_140cef64f!=0) it acquires the mutex at param_1+0xce3e8, bumps counters, then calls `game_state_save_orchestrate(param_1, param_2, param_3, param_4)` only when `uVar13 < iVar7 - uVar11` (i.e., when elapsed ticks exceed the measured tick-rate interval `1000/uVar13` ms, with uVar13 clamped to ≥1). It then recomputes the tick interval from a ring buffer of timestamps at param_1+0xce398 (size param_1+0xce3a0) and broadcasts a condition. Save frequency is therefore driven by this interval comparison; if the interval underflows or the ring buffer is empty (uVar13≤1), the gate changes behavior. Evidence: ev_18b9…bef4c.
  2. After the save gate, when online AND `*(char*)(*(param_1+0xce190)+0x3c43)!=0`, the function enqueues a `c_event_logic_to_game_refresh_player_list_ui` event every tick (allocates a 0x30 event, copies two string buffers from param_1+0xce3e8's ring buffer). This is per-tick allocation + event enqueue on the main thread in multiplayer — a recurring allocation in the frame path. Evidence: ev_18b9…bef4c (tail).
  3. `network_event_dispatcher` @ 0x140790850 (ev_5fc6…a261) is the client/server event dispatcher: a switch over a message-type code read from `param_7` (case 0x51 = `c_client_to_server_request_on_use_inventory_equipment`, case 0x3a = `c_client_to_server_request_spawn_rogue_wave`, case 0x04 = pilot-seat label update, case 0x0b = `FUN_14078c6a0`, etc.). Confirms the message registry in `FUN_140237a90` is consumed here by numeric code, not by name; authority gating for debug/admin messages (P19) cannot be verified from registration alone — must inspect each case's body and the server-side validation it calls. Evidence: ev_5fc6…a261, ev_f38a…0fd6.
  4. `game_state_sync_dispatch` @ 0x14084f550 (ev_06a9…bebc) is a 44,520-code-unit routine (terminal calls to FUN_14095ef7c at 0x1408516a0–0x140851708, all genuine exits per prior session) — large sync path; not yet paged for hot loops. Candidate for next session.

- Proposed fixes (not applied)
  - P24: Per-tick `c_event_logic_to_game_refresh_player_list_ui` allocation in `game_state_tick_update_main` (0x14084cc80) when online; consider throttling to only when the player list actually changed (the ring-buffer comparison is already computed above). Risk: stale UI.
  - P25: Save gate interval math in `game_state_tick_update_main` (0x14084cc80) relies on `uVar13≥1` and `iVar7 - uVar11`; add a guard/clamp so a degenerate tick rate cannot make the gate always-true (save storm) or always-false (no saves). Needs runtime measurement.
  - P26: `network_event_dispatcher` (0x140790850) debug/admin cases (debug_spawn_vehicle/character from P19) still need per-case inspection to confirm server authority; carry forward.

- Exact next step for following session
  - Page `game_state_sync_dispatch` (0x14084f550, 44,520 code units) first 8,000 units looking for per-entity loops and allocations.
  - Inspect the `network_event_dispatcher` cases for debug_spawn_vehicle/character (search the paged pseudocode for "debug_spawn" or the message codes registered in FUN_140237a90 near 0x1402386a7/6dd).
  - Consider a Wine/Frida capture of game_state_tick_update_main entry/exit timing with many players to validate P24/P25.
  - Keep all artifacts under /root/stormworks-re/worker-A; do not touch PROGRESS.md or PROGRESS-B.md.

- Evidence IDs referenced this session
  - ev_9e753e06bcd9036e4fb48c2b8bf31cfeaf23390b9671133d97a108c2d058645c (search_procedures "dispatch")
  - ev_b9bc0b6a3f2d3fb119c42cb8f24fdd3c0ea278b73471f8dc35503a4bd0d85e11 (search_strings "message")
  - ev_a903699942e81225b058ad27e339138c5ba9fd1d71c027364ba21767421bc393 (xrefs 0x14086a4c0)
  - ev_1389a88d6cbff6f89e2d503bbcbbb6ad8bc4df4938bf847633e4b225cc97d8da (network_event_dispatcher info)
  - ev_0cdaf07a92c9163723f0966602c9c53354a816069f832bbe2a887f63384d22ed (game_state_tick_update_main pseudocode)
  - ev_5960440f209211b790de8ab1581de9d0b6df547f5905b4f84bbba0c6b075913b (game_state_sync_dispatch pseudocode)
  - ev_75d85001199d6dabbeb8e2018c892a7efa2566c68cbfdd0ee16b3780b7ddc512 (network_event_dispatcher pseudocode)
  - ev_5fc6fcf118de548301f6a5154c422f2bc2fe5e420e1d2752873c9fad2ea0a261 (network_event_dispatcher page 0-4000)
  - ev_f38a60a5661138b7f9f0486154405bd507afd9ead658d515e0eace66dc980fd6 (network_event_dispatcher page 4000-12000)
  - ev_c284a5adfd6f001bef4b44904f9ab992560bf54fea10ae27dab970293007af6f (resolve containing proc 0x14084d0ee)
  - ev_18b981ac6b68cd069b076808ef643b24a016ec5f75355adfa4be7ca5c34bef4c (game_state_tick_update_main pseudocode)
  - ev_06a96e4a40150a41e2770a3d36a7f3118502635a8ba26a3b44fec245bd68bebc (game_state_sync_dispatch pseudocode)


- What I looked at this session
  - Reopened `/root/stormworks-re/game/stormworks64.exe` via REA/Ghidra 12.2 checkpoint-A (SHA-256 d854d698…86e0); no re-analysis.
  - Attempted to locate the manual save-game dialog handler: xrefs to RTTI name `c_ui_element_save_game_dialog` @ 0x140cdc9b0 returned no actionable references (ev_ea13…87cf); `search_procedures "dialog"` returned no matches (ev_eb23…1357). Manual save entry is not reachable via these static name hooks.
  - Paged `FUN_14083a7b0` @ 0x14083a7b0 (init/UI routine, 58,823 code units) first 8,000 units (ev_7824…7d6d / ev_4a23…6a1c): confirms offline defaults (`DAT_140cef64f=0`, `DAT_140cef64e=0`) and main-menu composite construction.
  - Paged `FUN_14084b0d0` @ 0x14084b0d0 (save/load entry, 28,333 code units) first 8,000 units (ev_691b…43e4 / ev_d735…4728): confirms online branch builds `+connect <addr>` and calls Steam context vtable +0x158 ("connect"), then `FUN_14086d7f0`; offline branch calls vtable +0x160.
  - Paged `network_outgoing_state_serializer_b` @ 0x1407425a0 (152,467 code units) offset 20,000–40,000 (ev_8589…346d / ev_fa7c…1cc8): per-vehicle reset loop on save path (`FUN_1405d2c40`/`FUN_14059f180` over `*param_1+0x188/0x198`), disk-space check (`FUN_14017d0a0`), `c_event_logic_to_game_set_is_saving_game` event, "Saving Game.." notification to pilot seats, and `c_client_to_server_request_attach_*` messages.
  - Paged multiplayer message registry `FUN_140237a90` @ 0x140237a90 (66,855 code units) offset 4,000–12,000 (ev_107f…4345 / ev_97c6…68e6): enumerated additional message names (set_input, end_chat_message, send_voice_message, update_voice_state, use_interactable, pickup_movable_object, collect_loot, set_throwing, repair_vehicle, use_vehicle_button, set_vehicle_button_float_input, attach/detach_character_to_seat, attach/detach_from_ladder/handle/scope, attach_character_to_character, character_follow_character, use_workbench, use_wardrobe, leave_wardrobe, teleport, purchase_islands_all, purchase_island, get_vehicle_data, edit_vehicle, teleport_vehicle, set_time_of_day, update_time_of_day, set_weather, clear_all_vehicles, fast_travel, debug_spawn_vehicle, debug_spawn_character).

- Concrete findings
  1. Manual save dialog handler is not recoverable via RTTI name xref: `c_ui_element_save_game_dialog` @ 0x140cdc9b0 has no actionable references (ev_ea13…87cf) and no procedure name contains "dialog" (ev_eb23…1357). Save entry beyond `game_state_save_orchestrate`/`network_outgoing_state_serializer_b` remains undiscovered through strings.
  2. `FUN_14083a7b0` @ 0x14083a7b0 (init) resets `DAT_140cef64f`/`DAT_140cef64e` to 0 (offline) and builds main-menu UI composite; confirms online flag is set later during save/load (FUN_14084b0d0). Evidence: ev_7824…7d6d, page ev_4a23…6a1c.
  3. `FUN_14084b0d0` @ 0x14084b0d0 online branch builds "+connect <addr>" and invokes Steam context vtable +0x158 ("connect"), then `FUN_14086d7f0`; offline branch invokes vtable +0x160. Confirms DAT_140cef64e online toggle. Evidence: ev_691b…43e4, page ev_d735…4728.
  4. `network_outgoing_state_serializer_b` @ 0x1407425a0 save path includes a per-vehicle reset loop (FUN_1405d2c40 + FUN_14059f180 over `*param_1+0x188/0x198`) when `*(param_1+0xa69)` is set, plus disk-space check and `c_event_logic_to_game_set_is_saving_game` event. Evidence: ev_8589…346d, page ev_fa7c…1cc8.
  5. Multiplayer message registry exposes debug/admin commands over the network channel: `debug_spawn_vehicle`, `debug_spawn_character`, plus `purchase_islands_all`/`purchase_island`, `clear_all_vehicles`, `fast_travel`, `teleport_vehicle`, `edit_vehicle`. These are registered in `FUN_140237a90` alongside normal gameplay messages; whether they are server-authority-gated is not visible from registration alone. Evidence: ev_107f…4345, page ev_97c6…68e6.

- Proposed fixes (not applied)
  - P19: `debug_spawn_vehicle`/`debug_spawn_character` (and `clear_all_vehicles`, `purchase_islands_all`) are registered as network messages; verify server-side authority checks before treating as safe. Needs decompilation of their handlers (message id offsets ~0x1460/0x1490 etc.) and runtime confirmation.
  - P20: Per-vehicle reset loop in `network_outgoing_state_serializer_b` (0x1407425a0) runs on every save with `*(param_1+0xa69)` set; consider batching/skipping unchanged vehicles (carried P17). Needs measurement.
  - P21: Manual save dialog handler remains undiscovered; consider tracing xrefs to `FUN_14086a4c0` (game_state_save_orchestrate) or to `c_ui_element_save_game_dialog` vtable instead of the RTTI string.

- Exact next step for following session
  - Locate handlers for `debug_spawn_vehicle`/`debug_spawn_character` network messages by finding where message id at param_1+0x1460/0x1490 is consumed (search xrefs to those offsets or to the registered name strings).
  - Search for save dialog vtable usage: find xrefs to `c_ui_element_save_game_dialog` vtable address (not the RTTI string) or inspect UI composite construction in `FUN_14083a7b0` tail.
  - Continue paging `network_outgoing_state_serializer_b` (offset 40,000+) for remaining autosave path and fallthrough; consider re-running with disabled "Non-Returning Functions - Discovered" analyzer if cleanup at 0x1407495e5 matters.
  - Keep artifacts under /root/stormworks-re/worker-A; do not touch PROGRESS.md or PROGRESS-B.md.

- Evidence IDs referenced this session
  - ev_ea138699082223205011cbf57342ceb2b37cf696ed52e24908a202e8d85487cf (xrefs to 0x140cdc9b0)
  - ev_eb23d90cad8f31aa419baee0d451b98e010399cf71a33705b98daa7600fe1357 (search_procedures "dialog")
  - ev_782401c9878d0c76fc361ab31ba6a83ed76c29fa2c3ed03d188a5e52a6567d6d (FUN_14083a7b0 pseudo parent)
  - ev_4a232314022da4c6c2da6b23c8e5cb159a2d20e8b929540a6c02101787936a1c (FUN_14083a7b0 page)
  - ev_691bfcb5beca6c5095ef59798a60b6bb965876dadc5e764f670419ef603543e4 (FUN_14084b0d0 pseudo parent)
  - ev_d735cbb243482c48a395bcd458435bdf3e67c47410ce24a251c0f640f8684728 (FUN_14084b0d0 page)
  - ev_8589d16b9619c03fa565071417300ce45d6d8e0561bc4f23002c44df1735346d (network serializer pseudo parent)
  - ev_fa7c6447ca5dce61cd07ebdb44d0825ee450b92e2575cf19ecc6b7f281d51cc8 (network serializer page 20,000)
  - ev_107fc8110d464d2f3ebe151b2559d8e738ae214e6414b406dafc27502eef4345 (FUN_140237a90 pseudo parent)
  - ev_97c63e5284e2cb3940e1bd49132d202d17be4230fc1a4afb8c70d612bac368e6 (FUN_140237a90 page 4,000)

## 2026-12-08 19:11 UTC
- What I looked at this session
  - Reopened `/root/stormworks-re/game/stormworks64.exe` via REA/Ghidra 12.2 checkpoint-A (SHA-256 d854d698…86e0); no re-analysis.
  - Searched strings for `debug_spawn_vehicle` / `debug_spawn_character` (ev_4936…33ef, ev_1450…85aa) and xrefs to those string addresses (ev_4c8e…c7f2, ev_3b15…826b); both resolve inside the message registry `network_outgoing_state_serializer_b`? No — inside `FUN_140237a90` @ 0x140237a90 (message registry), at 0x1402386a7 / 0x1402386dd. Also xref'd RTTI strings `c_client_to_server_request_debug_spawn_vehicle` (0x140cd61b0) and `..._character` (0x140ccd550): no actionable references (ev_40fc…cf95, plus character side empty).
  - Decompiled `FUN_14095ef7c` @ 0x14095ef7c (ev_fe5c…97f5) to settle the terminal-call question carried since P5/P9/P10.
  - Paged `network_outgoing_state_serializer_b` @ 0x1407425a0 pseudocode offset 40,000–60,000 of 152,467 UTF-16 code units (ev_dc2e…7046): confirms per-entity loops (camera shake from explosion list, *param_1+0x6028/0xbb2b8 ring buffers) and `DAT_140cef64f`-gated multiplayer blocks (`FUN_140589730`, `FUN_140559d90`) on the save path.
  - Searched strings for `save_game_dialog` (ev_6f65…50e6): only the RTTI name `c_ui_element_save_game_dialog` @ 0x140cdc9b0, no actionable xrefs (carried from prior session).

- Concrete findings
  1. `FUN_14095ef7c` @ 0x14095ef7c (ev_fe5c…97f5) is a real process-exit helper: `if (param_1==1||2) exit(6); if (==3) exit(0); if (==4) exit(1); else FUN_1409b1a2c()` (which itself does not return). Therefore the "Non-Returning Functions - Discovered" terminal calls at 0x14086cf8c (game_state_save_orchestrate) and 0x1407495e5/5ed (network_outgoing_state_serializer_b) are genuine process exits, not Ghidra false positives — the excluded fallthrough is truly unreachable. P5/P9/P10 can be closed as "no hidden cleanup".
  2. `debug_spawn_vehicle` / `debug_spawn_character` are registered as network message types in `FUN_140237a90` @ 0x140237a90 (strings at 0x140b13bb8 / 0x140b13b98, xrefs 0x1402386a7 / 0x1402386dd), but their RTTI classes (`c_client_to_server_request_debug_spawn_vehicle` @ 0x140cd61b0, `..._character` @ 0x140ccd550) have no actionable xrefs. Handlers are dispatched through the generic message-id table rather than a named function, so server-authority gating cannot be verified statically from names alone (carried P19).
  3. Save-path page (ev_dc2e…7046) shows `network_outgoing_state_serializer_b` keeps doing work after the per-vehicle reset loop: it iterates an explosion list (`*param_1+0x6028`, count `+0x6038`) emitting camera-shake events and writing into a ring buffer at `*param_1+0x12b8`, then a second list at `*param_1+0xbb2b8` (count `+0xbb2c8`) with another camera-shake pass. These loops scale with explosion count on every save with `DAT_140cef64f` (multiplayer) set. Candidate perf hot spot on the save path, in addition to the per-vehicle reset loop (P17/P20).
  4. `c_ui_element_save_game_dialog` RTTI (0x140cdc9b0) remains unreferenced; manual save entry point still not located via strings (carried P21).

- Proposed fixes (not applied)
  - P22: `network_outgoing_state_serializer_b` save path runs two explosion-list passes (camera-shake events + ring-buffer writes) on every save when multiplayer is on; consider skipping when explosion list is empty or deferring camera-shake to the client. Needs runtime measurement; terminal-call caveat at 0x1407495e5/5ed is a real exit (see finding 1), so no hidden cleanup is lost.
  - P23: Close P5/P9/P10/P14 as resolved — `FUN_14095ef7c` is a genuine exit helper, so terminal-call fallthrough in `game_state_save_orchestrate` (0x14086a4c0) and `network_outgoing_state_serializer_b` (0x1407425a0) is unreachable; no re-analysis with disabled analyzer needed.

- Exact next step for following session
  - Locate the generic message dispatch table that consumes the registered message IDs (search xrefs to `param_1+0x50`-style fields or to the vtable of `c_client_to_server_request_debug_spawn_vehicle`) to verify authority gating for debug/admin messages.
  - Profile/measure save time with many explosions/vehicles to validate P17/P20/P22; consider a Wine/Frida capture of `network_outgoing_state_serializer_b` entry/exit timing.
  - Search for save entry beyond `game_state_save_orchestrate` via xrefs to its address (0x14086a4c0) rather than via dialog RTTI.
  - Keep all artifacts under /root/stormworks-re/worker-A; do not touch PROGRESS.md or PROGRESS-B.md.

- Evidence IDs referenced this session
  - ev_493655ed538fc364497e0418c9ef5252969f504438daaab26a2933bd2b9d33ef (debug_spawn_vehicle strings)
  - ev_1450b6d93847aa9b24de5c483544b428b95bdc1548603b569fd1110289d85aa9 (debug_spawn_character strings)
  - ev_4c8e64a581867c451191889b8ea012550c1c08194a3e5930be8d36b90b9c7f26 (xrefs 0x140b13bb8)
  - ev_3b155914bc29386578f0a817de95ea11b9e552a8c5dbba0c4fc0cce162d826b8 (xrefs 0x140b13b98)
  - ev_40fc30371968d860c84fa5491593dabec08ff2c3d53d213b50d7700d2889cf95 (xrefs 0x140cd61b0)
  - ev_6f65120d3a33598a03132f0fd8c5c2ab96a581df746d56a6a326532df51ce006 (save_game_dialog strings)
  - ev_fe5c86447f739f124da77d9c16ca052292b8ec25b9609f997c11208fb0ea97f5 (FUN_14095ef7c pseudocode)
  - ev_dc2e9d979adf889041b0670999a0cb3e9dfb3b9ecbc030419bc7d68257037046 (network serializer pseudocode page 40,000)
  - ev_0668fd6b10ed6c430f3373269ce5c44b879b2f56b0f49ed9b331dbe1afc9dfa4 (network serializer pseudo parent)
