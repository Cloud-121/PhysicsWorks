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

## 2026-12-08 22:43 UTC
- What I looked at this session
  - Read FOCUS.md, GOAL.md, prior PROGRESS-A.md (last entry 19:11), stormworks64_rea_analysis.md, PhysicsWorks CONFLICTS.md/overrides.txt and GHIDRA-A.txt. No SYMBOLS-A.txt or TYPES-A.h existed yet; REJECTED.txt was "(none)".
  - REA failure + fix (exact): first analyze_function call failed `provider_unavailable` — Ghidra candidate rejected `unsupported_version`, java_command=/usr/bin/java (17.0.20), java_home=/usr/lib/jvm/java-17-openjdk-amd64, "Select a 64-bit full JDK 25 or newer". The checkpoint-A REA server process had no JAVA_HOME in its environment. Added `"JAVA_HOME":"/opt/jdk25"` to worker-A/opencode.jsonc `environment` (only file outside game/ I edited, in my lane); the stale REA process (checkpoint-A) had already exited and opencode respawned it with JAVA_HOME=/opt/jdk25 (verified in /proc/<pid>/environ). REA then worked against checkpoint-A with no re-analysis. Recorded here so future sessions don't rediscover it.
  - Verified override identities via procedure_callees/callers (complete): 0x14086a4c0, 0x1407425a0, 0x14084cc80, 0x14086cfa0 (ev_8ef0a53b callees7425, ev_d2edb2d8 callers7425, ev_8f8258d5 callees86a4c0).
  - Paged full pseudocode in JS (no bulk dumps kept): network_event_dispatcher 0x140790850 (76,072 units, 10 pages), message registry 0x140237a90 (66,855 units, 9 pages), factory candidate FUN_140234dd0 (42,090 units, 6 pages); searched each locally for "debug_spawn"/"spawn_vehicle"/"admin".
  - Located RTTI vtables for debug_spawn_vehicle/character by read-only python scan (struct/pefile-style section map over the exe bytes): MSVC x64 COL stores the TypeDescriptor as a 32-bit RVA at COL+0x0c; TypeDescriptor = name_addr-0x10 (".?AUc_client_to_server_request_debug_spawn_vehicle@@" at 0x140cd61b0 / character at 0x140ccd550). COL candidates vehicle 0x140bdf7d0 -> vftable 0x140b9e5c8, character 0x140bcc4b8 -> vftable 0x140b83950; confirmed by REA xrefs (ev_937c105c character vftable refs incl. dispatcher 0x140791eed; ev_e01a0514 vehicle vftable refs in its ctor). Decompiled ctor/serialize candidates 0x1402323a0, 0x140232430, 0x140232460, 0x1402325e0, 0x1402224d0. Searched strings "admin"/"cheat" (ev_4c4b2915, ev_6d384146).

- Concrete findings
  1. CONFLICT SETTLED (evidence for A): 0x1407425a0 is NOT primarily a render list function. Its only direct callers are game_state_fixed_step 0x14086a4c0 and network_session_tick 0x14086cfa0 (ev_d2edb2d8) — both tick bodies with no render role per overrides. Its referenced strings are save/network only: "SAVE FAILED", "SERVER SAVE FAILED", "You may be out of disk space.", "Saving Game..", "autosave", "saves/", "working", "[Server]" (ev_0cb46cf4 referenced_strings facet; analyze ev_44b399ed, parent ev_63b758d0). 120 resolved callees. B's `render_component_list` name for this address is unsupported; A's `network_outgoing_state_serializer_b` stands. Recommend a human settle CONFLICTS.md in overrides.txt accordingly (I do not edit /root/PhysicsWorks).
  2. OVERRIDES VERIFIED: 0x14086a4c0 (checkpoint-A still called it game_state_save_orchestrate) callees exactly match the override claim for game_state_fixed_step: network_queue_drain 0x140868620, network_state_applier 0x14085e920, network_build_outgoing_requests 0x140868780, network_event_dispatcher 0x140790850, network_outgoing_state_serializer_a 0x14085f6a0, save_scene_with_network_sync 0x140784e30, scene_vehicle_teardown 0x140545070, 0x1407425a0; sole caller 0x14084cc80 (ev_8f8258d5). 0x14086cfa0 network_session_tick callees likewise match its override. Renamed both 0x14086a4c0->game_state_fixed_step and 0x14084f550->game_state_request_dispatch in checkpoint-A (batch ev_c8d16bc2; spot-checked readback names game_state_fixed_step @0x14086a4c0 etc.).
  3. GENERIC MESSAGE FACTORY FOUND (closes the "locate dispatch table" next-step from 19:11): FUN_140234dd0 (renamed network_message_factory_create) is a stream-driven factory/serializer switch over message type id with 112 cases and 111 distinct c_client_to_server_request_* classes. Each case allocs the class size (FUN_14095ca68), sets obj[1]=type_id, sets *obj=<class>::vftable, initializes defaults, then calls vtable[0] (serialize) — see case 0x20 set_weather, 0x21 clear_all_vehicles (0x10 alloc), 0x22 fast_travel, 0x26 spawn_creature in ev_57c96bc0 pages (parent ev_a05f695b). Stream struct (param_2): +0x08 cursor ptr, +0x10 remaining u32, +0x14 mode byte (0=read into object, !=0=write to stream).
  4. debug_spawn_vehicle (type 0x23) fully traced on the construction/serialize side: factory case 0x23 allocs 0xa0 and calls ctor FUN_1402323a0 (renamed c_client_to_server_request_debug_spawn_vehicle_ctor), which sets this[1]=0x23, *this=vftable (0x140b9e5c8 per Ghidra name; pseudocode ev_46ee17d3), and an identity 4x4-double block at +0x10; factory then calls vtable[0] FUN_140232430 (renamed ..._vehicle_serialize; body FUN_140188bb0(stream,this+0x10,this)+FUN_1401889c0(), ev_0b75abde). Character (type 0x24): factory case 0x24 allocs 0xa8 inline (same identity block + zeroed scalars), vtable[0]=FUN_140232460 serialize of +0x90 u64,+0x98 u32,+0x9c u32,+0xa0 bool,+0xa4 u32 after base FUN_140188bb0 (ev_e51c481e). Registry FUN_140237a90 (renamed network_message_registry_register) stores entries at stride 0x30: name buffer ptr +0x00, name_len u32 +0x08 (vehicle entry +0x1460 len 0x13, character +0x1490 len 0x15, animal +0x14c0) — registry parent ev_43d0c741, analyze ev_97b85767.
  5. Dispatcher side narrowed: network_event_dispatcher (0x140790850, 65 cases over local request codes) contains exactly ONE debug construction: case 0x32 computes a spawn point ~5 units ahead of the local transform, allocs 0xa8, sets type 0x24, assigns c_client_to_server_request_debug_spawn_character::vftable, stamps time_ms (FUN_140174e40), and enqueues via FUN_140236ed0(param_4+0x68,obj) (pseudocode offset 51,113; page ev_d98cabb4; analyze ev_10ee4b1c, parent ev_40f5287f). Text search of the full 76,072 units: "spawn_vehicle" appears 0 times — debug_spawn_vehicle is built only through the factory path (case 0x23), not the dispatcher switch. Its local trigger site (debug UI/console?) is still unlocated.
  6. Server-side APPLY not yet located (honest negative): network_state_applier 0x14085e920 (20,840 units, ev_290a2f4f) contains no debug_spawn class names, no "admin" text, and only cases 7,8,9,10,0xb,0xc,0xd. Vtable dumps (python, read-only) show these request classes use multi-base vtable groups: primary vtable[0]=serialize (above); secondary slots I dumped (character 0x1402224d0, vehicle 0x1402325e0) are MORE serialize-shaped functions (stream mode checks; ev_40551b96, ev_eae25d34), not apply. So apply is another slot/base I have not identified; do not treat 0x1402224d0/0x1402325e0 as apply handlers.
  7. Admin infrastructure exists as server/Lua concept: strings "Admin" 0x140af53a4, "server.addAdmin(peer_id)" 0x140af5488, "Give a player Admin." 0x140af54b8, "server.removeAdm..." 0x140af5620 (ev_4c4b2915). "cheat" (case-insensitive inventory) hits only the anti-cheat ban message at 0x140b097f0 (ev_6d384146). No string evidence yet that debug_spawn apply checks the admin list — P19 remains open, now precisely scoped to the unidentified apply slot for types 0x23/0x24 (and factory neighbours 0x20 set_weather, 0x21 clear_all_vehicles, 0x25 debug_spawn_animal).

- Proposed fixes (not applied)
  - P27: Identify the apply slot for c_client_to_server_request_debug_spawn_vehicle (0x23) / _character (0x24) via Ghidra's vtable-group structure (not raw qword dumps), then check whether apply verifies the sender against the server admin list (server.addAdmin peer ids). If apply spawns unconditionally for any connected client, that is a multiplayer griefing vector; proposed fix would be an admin check at apply ingress. STATUS: hypothesis only — apply site not yet found, no runtime evidence. Do not patch on this evidence alone.
  - P28: Settle the 0x1407425a0 conflict in /root/PhysicsWorks/ghidra/overrides.txt to network_outgoing_state_serializer_b (finding 1 evidence). Human-owned file; not edited by me.
  - P24/P25/P26/P19 carried: per-tick player-list event allocation and tick-interval gate in game_state_tick_update_main unchanged by this session; P19 narrowed to P27.

- Files written this session
  - /root/stormworks-re/symbols/SYMBOLS-A.txt (created): backfilled all 41 GHIDRA-A entries (with 0x14086a4c0->game_state_fixed_step and 0x14084f550->game_state_request_dispatch override-aligned), plus 11 new/corrected entries: 0x140234dd0 network_message_factory_create, 0x140237a90 network_message_registry_register, 0x1402323a0/0x140232430/0x140232460 debug-spawn ctor/serializes, 0x140241d10 server_config_defaults_ctor, 0x140794ef0 c_game_save_thread_task_ctor, 0x14084b0d0 game_state_save_load_entry, 0x14083a7b0 main_menu_builder, 0x14089bf90 stormworks_winmain, 0x14095ef7c process_exit_by_code. Same names also renamed in checkpoint-A via REA batch (ev_c8d16bc2).
  - /root/stormworks-re/types/TYPES-A.h (created): swa_network_stream, swa_network_message_registry_entry (stride 0x30), swa_debug_spawn_character_request (0xa8), swa_debug_spawn_vehicle_request (0xa0, +0x90/+0x94 fields medium-confidence per 0x1402325e0 linkage, flagged in comments).
  - worker-A/opencode.jsonc: added JAVA_HOME=/opt/jdk25 to REA environment (see failure+fix above).

- Exact next step for following session
  - In Ghidra, open the vtable group for c_client_to_server_request_debug_spawn_character (vftable 0x140b83950) / _vehicle (0x140b9e5c8) using Ghidra's own vtable/RTTI view (REA: analyze the COL addresses 0x140bcc4b8 / 0x140bdf7d0 or labels near the vftables) to enumerate ALL slots; identify the apply slot (non-serialize, touches world/scene state), decompile it, and check for an admin/peer check (P27).
  - Find the local trigger that enqueues type 0x23 via the factory (search callers of network_message_factory_create 0x140234dd0; procedure_callers should list the debug-console/UI path).
  - Re-derive server_config_defaults_ctor (0x140241d10) field-by-field with fresh pseudocode for TYPES-A.h (prior 18:59 note on its port/max-players fields was self-contradictory).
  - After the next check-in, read /root/stormworks-re/symbols/REJECTED.txt and fix any rejected SYMBOLS-A lines by appending corrected lines.
  - Keep artifacts under /root/stormworks-re/worker-A; do not touch PROGRESS.md or PROGRESS-B.md.

- Evidence IDs referenced this session
  - ev_c8d16bc262937fe018bf87098c61d8f90b79b012e24d06c4fcc7be37db6d52bf (REA rename batch)
  - ev_8ef0a53b0312c3523d764432e19e11a5e1732728b72978ad02f2600ac09280c7 (callees 0x1407425a0)
  - ev_d2edb2d87615137e3d5d436421be8e6ab6d8300deb8eed0ee18948bade2662d3 (callers 0x1407425a0)
  - ev_8f8258d56c1db394cd3178022d6de61b30fbca5312acf7a1a25613a08fca6807 (callees 0x14086a4c0)
  - ev_44b399ed55c928be801718909f508d6457d40babd14b572a6278480c2bd01081 (analyze 0x1407425a0)
  - ev_63b758d08a090fad02df60b62307f2cfd12df3fbe82be9fff0b751436f75d48 (analyze 0x1407425a0 parent)
  - ev_0cb46cf40e4a9ca82a43fec18f58758b4f031cbf7311090c89bd39176895d7f6 (0x1407425a0 referenced_strings)
  - ev_10ee4b1c0dcdfaa121da2d32425f03608efd0b6d9084e567c9247e3c5d35261f (analyze network_event_dispatcher)
  - ev_40f5287fe53c57ad89a5fbcf14d06a74023e4a7a472910ecd01aeb1dfda148d1 (dispatcher parent)
  - ev_d98cabb4fb930f441ebfeced39899c7f5ea56c87ebbe161126f1d0a3b6c98096 (dispatcher page offset 48000, case 0x32 debug_spawn_character)
  - ev_97b8576781730e6c5f15d21a6cfe6fe55854a6cb99acdd4dce61b9eb8a713114 (analyze registry 0x140237a90)
  - ev_43d0c7410e46726808029cf38df9506f130ae920de5cfe3cdd881575ec9186af (registry parent)
  - ev_57c96bc0b4bc4c0f80829a0bdd03f9eb4f8daf33c101474994126692b9b6b5f1 (analyze factory 0x140234dd0)
  - ev_a05f695bd5f594c3e283b59b8868e444c816784772f8a34f8ebd3b66e70671c1 (factory parent)
  - ev_46ee17d3607ba7281b3be240fdabe302fc99322541e3019f7674a038fcac5337 (debug_spawn_vehicle ctor pseudocode)
  - ev_0b75abdeb3b3ebcdd9a7955eb09e1152210d2b5566b404ad09aff3f474b4ea84 (vehicle serialize pseudocode)
  - ev_e51c481e08ab0eaabded1921a90da111a15f3fc7235bdc287de39cf195df37e5 (character serialize pseudocode)
  - ev_40551b9607113d575f743b2fe8395ae9e509bdedccce63407ebf5a6ae2a750c6 (FUN_1402224d0 pseudocode, serialize-shaped)
  - ev_eae25d34d6559cb905cfa520f8a00fddb2f3ce899f7885353c3562ee4f9dcf2f (FUN_1402325e0 pseudocode, serialize-shaped)
  - ev_937c105cd0dae9b998c8526b4815933ab38719933c70eae29d42b07bc0653f7d (xrefs character vftable)
  - ev_e01a0514c3782acf60c64cbe3e92603c438280432816b25bcd6fa42f04b6c9cd (xrefs vehicle vftable)
  - ev_290a2f4fc2aa886f441755fc8fdc8d5b0b986694a2bc853f8c23ba86a8845835 (analyze network_state_applier)
  - ev_4c4b29150404e6953218b8e077a754e51c7e75c0821454e54a3ed92aa40a6dd8 (admin strings)
  - ev_6d384146b81be4ecccf80e617b64cc546b613e27b7f492967d34205178c9606b (cheat strings)

## 2026-12-08 22:47 UTC
- What I looked at this session
  - Read FOCUS.md, GOAL.md, canonical `/root/stormworks-re/PROGRESS-A.md` (last entry 22:43; no `worker-A/PROGRESS-A.md` exists, per FOCUS the root file is canonical), `stormworks64_rea_analysis.md`, SYMBOLS-A.txt/TYPES-A.h (both exist from last session), REJECTED.txt = "(none)" so no rejected-line fixes owed.
  - REA: opened stormworks64.exe checkpoint-A (SHA-256 d854d698…86e0, no re-analysis). procedure_callers(factory)=[0x14023ca90] (ev_2183a8e8); xrefs to both debug-spawn vftables (ev_6cc7bc4f char, ev_b57d63f8 vehicle); inspect_address_context on both COLs + vftables; full pseudocode for server_config_defaults_ctor (ev_3a2dd912), envelope serialize 0x14023ca90 (ev_df09440f), outer collection 0x14023cc80 (ev_7aba307f), envelope create 0x14023d950 (ev_8a31114b), host/client packet handlers 0x14023f1c0 (ev_b14ca936)/0x14023f3a0 (ev_75e68676), send flushes 0x140240640 (ev_b8c6e55c)/0x140240a70 (ev_93a6bf2a), network_session_tick (ev_d5a1cc16), network_state_applier (ev_1754a6ab), network_queue_drain (ev_9b93b5db), network_build_outgoing_requests (ev_7afa12f7), dispatcher vehicle site (pseudo ev_4686248b + instruction ev_0065d2ef).
  - Read-only python PE scan (own shell, exe bytes only) to parse both vftable groups slot-by-slot and DAT_140ae18ee contents (see correction 1).
  - Renamed 9 functions in checkpoint-A via REA annotate (batch ev_d99983e2, ev_7a395039, ev_8a67ef94, ev_f37e6e16, ev_6fc46014, ev_2d6b2198, ev_1ac0fe72, ev_d652808a, ev_eae3f7bf); close_binary returned clean (null result, checkpoint save on normal close).

- Concrete findings
  1. **CORRECTION to 22:43 session + TYPES-A.h: debug-spawn classes have single-slot vtables; there is NO secondary apply slot on them.** Python dump: char vftable 0x140b83950 = [0x140232460] then qword 0x140bed6b8 = COL of `c_server_to_client_event_add_vehicle_damage` whose vftable at 0x140b83960 = [0x1402224d0]; vehicle vftable 0x140b9e5c8 = [0x140232430] then string data, then COL 0x140bf5510 of `c_client_to_server_request_spawn_creature` whose vftable at 0x140b9e600 = [0x1402325e0]. REA contexts confirm those COL/vftable names. So 0x1402224d0 is add_vehicle_damage serialize and 0x1402325e0 is spawn_creature serialize (transform +0x10, u32 +0x90/+0x94; factory case 0x26 alloc 0x98 in ev_c89d6bc4) — NOT extra fields of debug_spawn_character/vehicle. TYPES-A.h vehicle struct corrected accordingly (finding 2); spawn_creature struct added. P27's "find apply slot in Ghidra vtable view" is therefore closed as a wrong premise: apply cannot be virtual on these classes.
  2. **debug_spawn_vehicle request tail is a string, not u32s.** Dispatcher case 0x31 (ev_4686248b, pseudo offset ~42,946; exact call site 0x140791ca6 `CALL 0x1402323a0`, ev_0065d2ef; ctor callers exactly {factory 0x140234dd0, dispatcher 0x140790850}, ev_e57ba8f6): builds spawn transform ~5-10 units ahead of local transform, allocs 0xa0, copies 0x80-byte transform to +0x10..+0x8f, then `FUN_14017ca10(obj+0x90,len)` + copy of the name string from the dispatcher's request param into `*(char**)(obj+0x90)`, `*(u32*)(obj+0x98)=len`, enqueues via FUN_140236ed0(param_4+0x68,obj). This also corrects the 22:43 claim "debug_spawn_vehicle built only through factory, 0 occurrences in dispatcher" — that was a paging/text-search artifact; xrefs ev_5989616f (ctor refs 0x1402356a3 factory, 0x140791ca6 dispatcher) are authoritative. Character case 0x32 (prior session) is the adjacent case.
  3. **Full send path mapped.** Local events -> network_event_dispatcher (drains param_1+0xce6b8 queue in network_session_tick section 2, ev_d5a1cc16) constructs inner request objects -> FUN_140236ed0(param_4+0x68 queue) -> network_build_outgoing_requests fills one envelope's embedded queue (envelope created per tick by network_envelope_create_and_enqueue 0x14023d950 with inner type *(u16*)(param_4+0x338); tick variant ev_d5a1cc16 section 4, fixed_step variant builds to a stack buffer then copies fields, ev_64930b24 offset 5,288) -> network_session_client_send_flush 0x140240640 / host_send_flush 0x140240a70 serialize the session outgoing queue at +0xd8 via network_message_outer_collection_serialize 0x14023cc80 (mode=1), copy out, send (FUN_14018d7c0 client / FUN_14018d680 host), clear with FUN_1408d3f20 (ev_b8c6e55c, ev_93a6bf2a).
  4. **Envelope/outer protocol mapped.** Outer collection serialize 0x14023cc80 (ev_7aba307f): envelope types 1..0x11 (1=ctor FUN_14023c770 0x58, 2=set_loaded 0x10, 3=client_to_server_request envelope 0xd0, 0xc=server_to_client_set_vehicle_data, 0xd=use_workbench, 0xe=ctor FUN_14023c460 0x118, 0xf=client_to_server_request_mod_file_download, 0x10=server_to_client_mod_file_download, 0x11=downloads_complete); read mode reads u32 (sender/type slot at +8 overwritten per object), constructs, calls vtable[0] serialize, enqueues into the session incoming queue (+0xc0). Envelope serialize 0x14023ca90 (ev_df09440f, vftable 0x140b8a558 slot0, xrefs ev_a4677937): guarded u16 at +0x10 = inner type id, then factory(param+0x18 embedded queue). Envelope create 0x14023d950 (ev_8a31114b): alloc 0xd0, outer type 3, inner type = param_2, mutex init at +0x30, FUN_14095ebec(+0x80), enqueue; only callers are the two tick bodies (ev_ceb36663).
  5. **Receive path mapped; apply consumer for outer type 3 still NOT located (honest negative).** Host packet handler 0x14023f1c0 (ev_b14ca936): type 0 -> FUN_14023f930, 1 -> queue u16, 2 -> find peer by u16 at peer+0x80 in ring at param_1+0x190, deserialize into peer+0xc0 via 0x14023cc80, 3 -> peer+0x138 = piVar3[10]. Client handler 0x14023f3a0 (ev_75e68676): type 0 -> SteamInternal_ContextInit + FUN_14023d590, type 1 -> deserialize into session+0xc0 + state 2, type 2 -> connect-failure reasons (incl. "Steam P2P ports (UDP 3478, 4379, 4380)"). network_state_applier (ev_1754a6ab) drains session+0xc0 but switches ONLY on outer types 7,8,9,10,0xb,0xc,0xd (case 7 writes ctx+0x338 from envelope+0x14 — that field is a session/value id, also compared in case 0xb against *(u16*)(env+0x10)); it has no case 3 and no inner-type handling. network_queue_drain (ev_9b93b5db) is a different local queue (types 0xc/0xd at +0xce320). So the host-side consumer that switches on envelope+0x10 inner type (0x23/0x24) remains unidentified — candidates: a per-peer drain inside game_state_fixed_step's host branch (not found by text search for 0x23/case 0x23/ev_64930b24) or a handler-pointer table in the registry entries' unobserved +0x10..+0x2f fields (stride 0x30, TYPES-A.h). P27 admin-gating question remains open, now scoped to that consumer; no authority claim is made.
  6. **server_config_defaults_ctor (0x140241d10, ev_3a2dd912) fully re-derived** (supersedes the self-contradictory 18:59 note): string1 at +0x00 is EMPTY (source DAT_140ae18ee = single NUL, python-verified) with u32@+0x10=0x20 after it; string2 "autosave" len 8 at +0x18/+0x20; u32@+0x28=0x63dc (25564, port candidate by value); string3 "Stormworks-Server" len 0x11 at +0x30/+0x38; u32@0x40=0, u32@+0x44=0x1e and u64@+0x48=0x1e (two max-players=30 candidates, roles unresolved); string4 "data/tiles/island12.xml" len 0x17 at +0x50/+0x58; flag bytes +0x6d=1,+0x6e=1 (qword 0x101), +0x75..0x78 = 0,1,1,1 (u32 0x01010100 LE), +0x79=0; u32@+0x7c=20000; u8@+0x8c=1; zero stores +0x90..+0x11f; u32@+0x120=0x101; u8@+0x124=0. Several gaps (+0x0c,+0x24,+0x5c,+0x60..0x6c,+0x80) are never stored by the ctor — either FUN_14017ca10/FUN_1409a1120 set them or they are uninitialized defaults (candidate bug, unverified). Full layout in TYPES-A.h `swa_server_config` with per-field confidence.

- Proposed fixes (not applied)
  - P29: Locate the host outer-type-3/inner-type consumer (finding 5) and check for a server admin/peer check before applying types 0x20 set_weather, 0x21 clear_all_vehicles, 0x23/0x24/0x25 debug_spawn_*, 0x26 spawn_creature. If none, any connected client can invoke them — proposed fix would be an admin check at that ingress. STATUS: hypothesis only; consumer not yet found, no runtime evidence.
  - P30: server_config_defaults_ctor leaves gap fields unstated (finding 6); if a config-file reader does not overwrite them, stale/uninitialized values could leak into server behavior. Verify by decompiling the config reader that consumes 0x140241d10's output before proposing a zero-init fix.
  - Carried unchanged: P1 (scene_load Sleep(1) poll), P2 (autosave >1 gate), P6/P7 (state-machine poll/Steam pump), P16/P17/P20/P22 (serializer barrier/per-vehicle/explosion loops), P24/P25 (per-tick player-list event alloc, tick-interval gate). P27 narrowed by findings 1+5 (no virtual apply slot exists).

- Files written this session
  - `/root/stormworks-re/types/TYPES-A.h`: corrected swa_debug_spawn_vehicle_request (+0x90 char* name_buf, +0x98 name_len; +0x9c unknown); added swa_spawn_creature_request, swa_client_to_server_envelope, swa_server_config.
  - `/root/stormworks-re/symbols/SYMBOLS-A.txt`: appended 10 corrected/new lines (0x1402224d0, 0x1402325e0 ownership corrections; 0x14023ca90/0x14023cc80/0x14023d950/0x14023f1c0/0x14023f3a0/0x140240640/0x140240a70; 0x140241d10 field-map correction). Same names renamed in checkpoint-A via REA (evidence above); close_binary saved checkpoint.
  - This entry appended to `/root/stormworks-re/PROGRESS-A.md` (canonical per FOCUS.md).

- Exact next step for following session
  - Find the host consumer of incoming session+0xc0 queues for outer type 3: search functions calling FUN_1408d2320/FUN_1408d3f20 on peer objects, or referencing peer ring at ctx+0x190, or switching on *(u16*)(obj+0x10) with case 0x23 — start with FUN_14023f930 (host packet type-0 callee), FUN_14023d590 (client connect), and the host branch of game_state_fixed_step around its FUN_14023d950 call (ev_64930b24 offset 5,288 sphere).
  - Decompile the server-config file reader (callers of server_config_defaults_ctor 0x140241d10) to resolve port vs max_players_a/b roles and the unstated gap fields (P30).
  - Check registry entry tail fields (+0x10..+0x2f in FUN_140237a90, stride 0x30) for a handler-pointer table (last session only the name/len head was used in TYPES-A.h).
  - After next check-in, re-read REJECTED.txt and fix any rejected SYMBOLS-A lines by appending corrections.
  - Keep artifacts under /root/stormworks-re/worker-A; do not touch PROGRESS.md or PROGRESS-B.md.

- Evidence IDs referenced this session
  - ev_2183a8e8acdbf3d784e1204965e61171d1831a80e76687c2c5b1a8256931c762 (factory callers)
  - ev_6cc7bc4f5e7ba07c357c606389e050e3a8e4d47b0888efe85506d6f257fe5080 (xrefs char vftable)
  - ev_b57d63f89eb2c5ba214feba1dc6d05ce550b52da05313c7f8d7866b020c39623 (xrefs vehicle vftable)
  - ev_3a2dd91233ba58ff518db71227c54a3ba6bb846d258fa0a4bfd6fdbcc73e5c91 (server_config_defaults_ctor)
  - ev_df09440f2b58781e09ffabece9ba72d078a208cf7e23109d857c4e93d93aedea (envelope serialize 0x14023ca90)
  - ev_e7b601af8b81e38f3fed463dbbba121e7dd0bab7026d2dcc4a0d120ebaf85759 (add_vehicle_damage serialize 0x1402224d0)
  - ev_f029b3fbae418ee55c9bbc03cfd0b50a2c5c068fa804e9061805e92764f9cbae (spawn_creature serialize 0x1402325e0)
  - ev_ee6e917270203bb9c1771188097efc00edb039ddb46193a8e68e4d072e56d469 (vehicle serialize 0x140232430)
  - ev_8d0fc170268cb5004864c80b76675fc923e3c9a716cce102aad7ded4b8a62505 (character serialize 0x140232460)
  - ev_f188aeccb094076c17cbbe35b39e56b87cd00b66a1a8a849e4d62baf0598d5da (callers 0x14023ca90)
  - ev_a46779377e25e2db9ec3946446eec69d87a5e5035b6ebcda47982bdbf87c1504 (xrefs 0x14023ca90)
  - ev_7aba307fb4d84df41b879b8d721afaa3ee8582e9ed6758eccb20e4f6264f0bb6 (outer collection serialize 0x14023cc80)
  - ev_006e882b3b5023c1026f0523fcc6b027accd256727d7263ceedda59f1ad67e2b (callers 0x14023cc80)
  - ev_8a31114b605179703682f7fc6cf21d88f98a0c1c414fa303328f544702cc3908 (envelope create 0x14023d950)
  - ev_ceb366639b906258e8040096f4918d4a2ba4a6e24bd121807fe07b764c18f130 (callers 0x14023d950)
  - ev_b14ca936264bfd691f4c6ce50c33d2798900905d5861995a8e448753b19b835f (host packet handler 0x14023f1c0)
  - ev_75e6867610af1264e85e0c81ce9be4eafef5912f8a32c39ef26f20b9c4a928d2 (client packet handler 0x14023f3a0)
  - ev_b8c6e55c5fa2c6192bd1529bdc6bcc0f3e181a616b3039ef895baab99755d3d4 (client send flush 0x140240640)
  - ev_93a6bf2a996882379968017e5f83159056a0b3e76c01b0b8d1a27374c79ba795 (host send flush 0x140240a70)
  - ev_d5a1cc16241e1b3d8700156882f054eb2fd637ce1b9c6b26f281debe6ffbca8e (network_session_tick full)
  - ev_1754a6abaab69c5dd1c41ea89ba8fb072067a1099f838f19ee1229bc7a1bff3e (network_state_applier)
  - ev_9b93b5db67edb324594ae2709a898c50b0460290c38f3b4f0931910d2a4d33b7 (network_queue_drain)
  - ev_7afa12f7fe3a68ea4a7218c2d08c2136574e771f12350e739bf808015bc0548b (network_build_outgoing_requests)
  - ev_64930b242a082c5286543d0c63d39932a3925cd9b8d8e5ff78d46175d2e89b38 (game_state_fixed_step, envelope-create site)
  - ev_e1f133ac7f2375e44694c68ffab725e3e13453a2d46f652ff7ae60d1388731e9 (game_state_request_dispatch; no 0x23/0x24)
  - ev_c89d6bc44890df64ffaad4ca563627338166e837703fa5836e49ce05b9cf2b84 (factory cases 0x23-0x26)
  - ev_29dcea541a752fe6599eb836d37f08fa6f3927df61c6adb348f26708ba71f4dc (search client_to_server)
  - ev_00567bb201d64db46895d655fe563b62aaf220e1b1e902843ba6bd3172a901fb (search network_message)
  - ev_87f78ceb276cbe9298656d44cadea7a78e5bcfb555b161df72fc237c9395bb48 (xrefs envelope vftable)
  - ev_789e77a595a2530e0ce290334a3cbf243e368cdf1309212b5aac428e82d5184d (callers FUN_140236ed0 enqueue, 114 sites)
  - ev_d2a03c51ae95ecf29dd8269af6a032304356b327a9d097a68c01a9f839bbccf0 (0x14023cc80 info)
  - ev_0679ada5c3d7a17eaa86753334ff0b093bdd15d29f2e92c05dcd509acea30f27 (0x14023ca90 info, 60 bytes)
  - ev_e57ba8f65a534dc0bcf743600ef55eee16e311b17375c7578c5a0a5ab683049a (vehicle ctor callers)
  - ev_5989616fcd95d194386c72a8571784551664ec06af32411cde6bcbae49cc192f (xrefs vehicle ctor)
  - ev_c065e6c477914a7495bb43a537e74697ae4864a5bdf8c58b979f4b9c7a9f1238 (xrefs vehicle serialize)
  - ev_4686248bf7fef7256c7da98d3ec7fd54e8c4121fdea0c91dc5a0856c040f2222 (network_event_dispatcher full)
  - ev_0065d2ef70bef3e860daa19b29cad6b9aeb7ca9b4a50e1748ee09035a6b6dbde (instruction CALL ctor @0x140791ca6)
  - ev_d99983e23acf53504526bd47fe4995e908521049e5ad08314b7d8754ef78005f (rename batch, 9 functions)

