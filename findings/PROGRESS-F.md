# Worker F progress (multiplayer netcode)

## 2026-12-08 18:53 UTC
- What looked at: Shared r2 project `/root/stormworks-re/shared-r2-project/storm` (loaded via `r2 -p`; ~100s load). Searched strings (`strings.txt`) and function list (`afl.txt`) for multiplayer/netcode terms; ran `axt`/`pdf` on candidate addresses. Built on Worker A's Steam/network findings (0x140189400 context init, save-failure 0x1407425a0, etc.).
- Concrete findings:
  - Steam networking interface: `SteamNetworkingMessages002` string at `0x140b857a8` is referenced at `0x140189611` (Steam init path); Steam context init helper `fcn.140189400` calls `SteamInternal_ContextInit` at `0x14018940b`. P2P transport documented by string at `0x140b19180` (UDP 3478/4379/4380).
  - Network message/event type table: `fcn.140237a90` (17,933 bytes) registers message type names/IDs including `client_to_server_handshake` (`0x140b12ea8`), `client_to_server_set_loaded` (`0x140b12f50`), `client_to_server_set_controlling_peer` (`0x140b12fc0`), `client_to_server_request` (`0x140b12f10`), `client_to_server_request_mods`, `client_to_server_request_spawn_vehicle`, and `server_to_client_handshake`/`server_to_client_fail_handshake`. This is the central message-type registry/serializer.
  - Server->client update path: `method.c_network_message_server_to_client_update.virtual_0` at `0x14023c1e0` (10,287 bytes) performs buffer management/serialization for the update message (uses byte flag at `[rsi+0x14]`, pointer/size fields at `+0x08/+0x10`).
  - Desync handling/UI: `fcn.140796b40` (2,118 bytes) references `str.desynced` at `0x140b081a8`; called from `fcn.1407b6060` at `0x1407b8f08`. Also "desynced" RTTI/string at `0x140b081a8`.
  - Peer/UI networking: `method.mm_application_kernel_section_network.virtual_8` at `0x1401db830` (2,544 bytes) builds the NETWORK/PEERS UI (`str._1_PEERS:__0_0` at `0x140b91bf8`, `str.NETWORK` at `0x140b91b50`).
  - RTTI classes confirm architecture: `c_server_to_client_event_*` (large enum of sync events: vehicle/physics/objects/characters/fish/rope/net capture-release, etc.) and `c_client_to_server_request_*` (input/actions); `c_network_message_*`, `c_network_packet_logger` (`0x14023c0a0`), `mm_network_api` (`0x14018c650`/`0x14018cab0`), `mm_network_object_client/host` Steam session callbacks.
  - Multiplayer entry strings: `0x140b936b0` "LOAD MULTIPLAYER GAME", `0x140b936d8` "NEW MULTIPLAYER GAME", `0x140b937c8` "Server is not open to multiplayer", `0x140ba0d18` "Host a server that your Steam friends can join. Up to 32 friends...", `0x140b19180` connection-failure help (firewall/P2P ports).
- Proposed fixes: None applied (read-only). Observations for human review:
  - `fcn.140237a90` (17.9 KB) is a large single function centralizing all message-type registration/IDs; splitting/optimizing dispatch could reduce per-packet overhead, but needs care (IDs must stay stable).
  - `method.c_network_message_server_to_client_update.virtual_0` (10.3 KB) is a hot serialization candidate; inspect its inner loop for repeated allocations/copies before proposing changes.
  - Desync path (`fcn.140796b40`) is UI-facing; verify whether it only reports or also resets state.
- Exact next step: Decompile `fcn.140237a90` and `0x14023c1e0` with r2 (`pdr`) to map message ID->handler and identify per-tick/per-packet hot loops; then xref `mm_network_api` vtable methods (`0x14018c650`, `0x14018cab0`) and Steam session callbacks to locate join/leave and packet send/receive.
EOF
echo done