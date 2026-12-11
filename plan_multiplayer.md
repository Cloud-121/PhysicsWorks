# Plan: multiplayer desync, lag and delay — full fix list

**Date:** 2026-12-10
**Status:** read-only investigation. Nothing was patched or modified except this file.
**Scope:** everything in `findings/PROGRESS-F.md` (netcode), plus the multiplayer-relevant
parts of A (Steam/transport/save), B (physics replication), E (tile streaming),
G (Lua), I (threading), J (entity/gateobj), K (asset/mod streaming), and the two
existing special plans (`plan_attic_fix.md`, `plan_spacefix.md`) and the patcher
(`patches/`). Workers C/D/H were checked: no additional MP lag/desync lanes
(one-shot UI builds only).

---

## 0. Provenance — read this before using any address

- Almost all findings were written against the **old build**
  `d854d69835917fc5…86e0`. Its VAs (e.g. host dispatcher `0x140855e20`) do
  **not** apply to the installed build.
- The patcher and the two earlier plans target the **installed build**
  `ef7b6b1e688d13a0…` (14,841,856 B) with relocated VAs. Do not mix the two
  sets; relocate by fingerprint the way `patches/apply_patch.py` does.
- Evidence standard inherited from the findings: most items are **static**
  (disassembly-proven shapes); dynamic confirmation is repeatedly blocked on
  one Wine/crafted-envelope harness that has never been run. Where a claim
  was later walked again and corrected/withdrawn, this plan follows the
  later version and §10 lists the traps.
- Severity tags: `[DESYNC]`, `[LAG]`-host-tick, `[DELAY]`-throughput ceiling,
  `[JOIN]`, each H/M/L. "Fix" = the shape already proposed in the cited
  finding unless marked *(plan-derived)*.

## 1. TL;DR — why MP feels desynced and laggy, ranked

1. **There is no determinism guarantee and no repair path.** Physics rate is
   per-machine adaptive (60/120/180 Hz divisor, MP-02), a single network
   packet can toggle physics sync↔async mid-session (MP-03), the stock
   substep cap is 1000 (MP-04), and when (if ever) state diverges the game
   only *labels* the peer "desynced" — no reset, no resync, no error (MP-01).
   Everything else below feeds divergence into that missing repair path.
2. **Silent corruption is the default error handling.** Short reads skip
   fields and apply factory-zero defaults (F-P2 family, MP-09); a failed
   vehicle delta *wipes the cached state to {0,0}* and keeps applying
   against the empty base (MP-08); decompression ignores the produced
   length, so uninitialised allocator tail bytes are interpreted as state
   (MP-10). Each is a one-way desync that persists until a full sync happens
   to republish.
3. **Host-tick stalls make the whole session lag.** Synchronous full-mount
   mod dump on any client's type-15 request (MP-26), runaway Lua callbacks
   (patched, but now allowed 30 s each — MP-18), unbounded `Sleep(1)` waits
   in the save scheduler and http destructors (MP-19/20), an infinite voice
   decompress retry (MP-21), the tile-ensure duplicate-append growth in
   `plan_attic_fix.md` (MP-25), and per-vehicle/per-save serializer loops
   (MP-23).
4. **Throughput ceilings turn bursts into permanent delay.** Session-tick
   dispatch is capped at ~10 batches/events (MP-24), tile streaming at 2
   entries/call (MP-25), a whole outer packet is serialized per peer per
   flush even when empty (MP-40), and the transport drops whole messages
   on a single lost chunk while queues silently grow to 256 MiB/peer
   before teardown (MP-35/36).
5. **Joining is slow and fragile:** 5 s auth-ticket poll that never pumps
   callbacks (MP-44), a 15 MiB snapshot allocation on the tick thread
   (MP-27), an unclamped/stale peer cap that a hostile host can stamp into
   your next listen-host (MP-45), and a duplicate-`set_loaded` dangling
   pointer (MP-13).
6. **Any client can make the host work arbitrarily hard** — ungated
   per-peer fan-out, uncapped world spawns, and serialize-on-demand
   requests with no rate limit (MP-56…62). Several fixes proposed naïvely
   (blanket admin gates / ID stamps) would break legitimate flows; the
   findings pin the exact carve-outs.
7. **The existing patch set helps single-player and silently diverges
   multiplayer.** Physics hunks 16–24 change integration per machine with
   no version gate: mixed patched/stock peers simulate differently from
   tick one (§9). This must be separated from stock-game bugs first
   (Phase 0), exactly as `plan_spacefix.md` warned.

## 2. Architecture map (60-second version)

- Transport: SteamNetworkingMessages (`SteamNetworkingMessages002`,
  `0x140189600`); app-level chunking ≤`0x7fc00` B with 8-byte
  `{total_len, seq}` headers, strict-sequence reassembly, 32 MiB cap
  (`0x1401898f0`/`0x140189d80`/`0x140189c50`); a dedicated network-api
  thread (`mm_thread_object` proc `0x14017ce20` → slot1
  `tick_process_peer_rings 0x14018c650`).
- Wire: batched ring-buffer envelopes, not one-object packets. Seg0 =
  17 outer types (`0x14023cc80`), seg1 = 112 c2s request subtypes
  (host dispatcher `process_incoming_session_events 0x140855e20`),
  seg2 = 197 s2c event subtypes (client dispatcher
  `network_event_ring_dispatcher 0x14085f6a0`). Serializers are per-object
  virtuals over a `{cursor, remaining, mode}` stream.
- Vehicle replication: full-state sync blob wire `0x2f`
  (`vehicle_sync_physics_apply_blob 0x14054a300`), RLE delta wire `0x2e`
  over full-state blobs (`0x14021d040` build / `0x14021d260` apply,
  consumer `0x14054a120`), motion-state history wires `0x82`/`0x83`
  (`set_dynamic_motion_state[_grounded_vehicle]`, shared case
  `0x140864ef0`, history rings `+0x318/+0x328`).
- Host tick: `network_outgoing_state_serializer_b 0x1407425a0` →
  `world_tick_all_systems 0x1405ebd20` → per-vehicle component tick
  (slot107) + Bullet `stepSimulation` (cap 1000 stock). Tile streaming
  pass `0x140589730` runs twice per MP tick (serializer + fixed-step).
- There is **no snapshot/interpolation buffer** in the B/G/I/J lanes:
  remote motion comes from the `0x82/0x83` history writes + Bullet's own
  remainder interpolation (`synchronizeMotionStates`).

---

## 3. Determinism and resync (fix first — everything else is noise until these land)

### MP-01 [DESYNC:H] Desync is label-only; no repair, reset or resync request exists
- **Mechanism:** `network_peer_set_desynced_label 0x140796b40` (sole caller
  executor case58 @`0x1407b8f08`) only writes the `"desynced"` string +
  colour to a peer subobject, gated on a counter `<50`
  (`cmp $0x32` @`0x14079720d`). No simulation reset, no state repair, no
  error propagation. The `[world+0x3c43]` lifecycle flag clears only when
  a refresh event with a non-zero byte arrives, so the label can also
  stick (`findings/PROGRESS-F.md:776`).
- **Fix:** add a real resync path: on delta-apply failure / cache wipe
  (MP-08), on repeated seq drops (MP-07/36), or on demand, client requests
  a full-state snapshot for the affected vehicle/character set and host
  republishes (wire `0x2f` full sync already exists per vehicle; a
  "request full sync" c2s + host-side forced republish is the missing
  half). Until then every silent-default bug below is permanent.
- **Verify:** inject one corrupted delta (byte-flip), observe recovery to
  equality within one snapshot instead of permanent divergence.

### MP-02 [DESYNC:H] Physics tick rate is per-machine adaptive; the `physics_timestep` setting is a placebo
- **Mechanism:** heavy-mode fixed dt = `1/divisor`; divisor starts 180 and
  adapts 180↔120↔60 on segment averages (one step/900 passes; stores
  `60.0f@0x140746664 / 180.0f@0x140746678 / 120.0f@0x140746697`, ctor
  `180.0f@0x140741ccc`). Light mode is hard 1/60. The user setting
  (`gate+0x90`) only *freezes* adaptation at the cached value — it is
  never copied to the divisor (complete disp32 censuses, no
  `gate+0x90 → holder+0xca0` copy). So host vs client, or light vs heavy,
  run 1 vs 2 vs 3 substeps/tick → different integration *and* different
  Bullet interpolation phase (`findings/PROGRESS-B.md:371,383,394-395,446,462-464,519`).
- **Fix:** host-authoritative fixed dt for MP: wire the validated setting
  (exactly 60/120/180) into `holder+0xca0` at `@0x14074646f` when
  `gate+0x90 != 0`, or delete the placebo and pin one rate for all peers;
  better, negotiate the rate in the handshake and refuse/fallback on
  mismatch. Do not let load-average hysteresis differ per client.
- **Risk:** changing the setting's meaning; needs the mixed-peer matrix in
  Phase 0.

### MP-03 [DESYNC:H] Packet `0x39` toggles physics sync↔async mid-session (payload-less)
- **Mechanism:** `holder+0xa68` defaults to 1 (async; ctor
  `mov word [holder+0xa68],1 @0x140741be6`). The sole other writer is
  `simulation_render_holder_apply_packet 0x140790850` case `0x39`
  (@`0x140793474-481`, JT idx56): a payload-less **toggle**. Async submits
  the physics task and consumes the *previous* pass's task next pass;
  toggling between submit and consume makes segment-A skip consumption
  for the in-flight task and segment-B re-submit the same embedded task
  instance (`findings/PROGRESS-B.md:394,409-411,447,453,463`).
- **Fix:** replace toggle with explicit set (or ignore in MP), make
  segment-A consume whenever `scene+0x6888` is set regardless of `a68`
  (exactly-once wait + post-calls before any re-submit), and gate the
  packet sender in the networking lane.

### MP-04 [DESYNC:H][LAG:H] Substep cap: stock 1000 = spiral-of-death; patched cap-4 = per-machine time discard
- **Mechanism (stock):** `R8D=1000 @0x1405e68f3` into `stepSimulation`;
  accumulator (`world+0x200`) fed 1/60 per call, so a hitch bunches calls
  and Bullet runs up to 1000 full steps in one tick (each scanning all
  collision objects + `synchronizeMotionStates`). A hitching host spirals
  while clients don't → rubber-band snap on recovery
  (`findings/PROGRESS-B.md:371-374,395,430`).
- **Mechanism (patched):** hunks 16–19 cap at 4 and switch wrapper dt to
  1/60 (`patches/README.md:267-287`). Backlog is *discarded* per machine
  by hitch timing → host/client sim-time divergence. Steady state
  (1–3 substeps) is unchanged, which is why this only bites under load.
- **Fix:** cap substeps (5–10) **and** reset the accumulator when capped,
  identically on all peers; for the patched build, gate MP on
  same-profile peers (§9) or accept and document the trade-off. Cache the
  CCD-flagged subset instead of the full-array scan per substep.

### MP-05 [DESYNC:M] Patched-exe-only simulation knobs diverge silently in mixed MP
- Solver iterations 10→7 (hunks 23+24), wrapper dt 1/180→1/60 (hunk 19),
  divisor forced 60 (hunks 20–22): all change trajectories, none changes
  a wire byte, and there is no protocol/version hunk in the patcher
  (`patches/README.md:289-337`; `plan_spacefix.md:26-30,42-45` — note that
  plan's "solver iterations 5" is stale, the patcher now uses 7).
- `phys_scan_div_tramp` (hunks 51–53) is semantics-identical **iff** ring
  cap is a power of two; otherwise it reads wrong-but-in-bounds slots on
  the patched machine only (`patches/apply_patch.py:513-555`).
- **Fix:** carry a sim-profile word in the handshake compat field
  (c2s handshake `+0x50` compat int / s2c mask exist already) and log or
  refuse mixed profiles; at minimum print a loud warning when joining MP
  with physics hunks active. *Plan-derived:* this is the cheapest large
  desync win for patched installs.

### MP-06 [DESYNC:H] Seat detach is position-less; noclip fights host sync *(from `plan_spacefix.md`)*
- Detach wire `0x0d`/`0x15` carries **no position**; every peer recomputes
  the exit pose (`clear460 0x1405a1280`) from its own `[vehicle+0x6c0]`
  matrix, then host driver sync (wire `0xab`) snaps the client to the
  host-computed pose. Error ∝ vehicle speed × sync skew — worst in space
  (no drag, no settling, possible hull-interior depenetration ejection).
  Full evidence, H1–H3/N1–N3 hypotheses and the staged fix (host-computed
  authoritative repose in the s2c payload, depenetration clearance, sync
  grace blend) are in `plan_spacefix.md:8-30,152-172,255-325` — land Phase
  0 of that plan (stock vs patched repro matrix) before touching either
  bug; physics hunks 16–24 are a confounder.
- **Fix summary:** host computes exit pose and sends it (protocol change,
  version-gated); client applies verbatim; keep `clear460` as legacy
  fallback; suppress/lerp host overwrite for ~0.25 s after detach as
  defence in depth.

### MP-07 [DESYNC:H] Motion-state history (`0x82/0x83`): truncated packets write zero transforms; sorted search can silently miss forever
- **Mechanism:** serializers `0x140224c50/0x140224d40` silent-skip short
  fields; the shared case @`0x140864ef0` then writes factory-zeroed
  transform/block into history rings `owner+0x318/+0x328` (up to two
  writes per event). Seq gate is **per-ring** (`esi <= stored` dropped
  per ring), so a truncated packet with a fresh seq still lands. Object
  lookup `0x140547050` is a binary search assuming the ring is sorted by
  `[elem+0x98]` with **no linear fallback**; tail-append spawners keep
  sortedness only via counter monotonicity, while the serializer
  `0x140537690` can rewrite `+0x98` post-create (@`0x1405377ba`) with no
  re-sort on those paths → subsequent `0x82/0x83`/`0x2f` events for that
  id silently miss (`findings/PROGRESS-F.md:1121,1126,1144,1170-1175`).
- **Fix:** the MP-09 error flag (abort the case on short stream — never
  write history from a truncated packet); make `0x140547050` fall back to
  a linear scan on miss (bounded, miss-path only) **or** re-sort after any
  read-mode `0x140537690` apply; widen the seq gate to one global
  per-object seq. Harness discriminator: crafted low-id deserialize after
  high ids exist, then a motion update for the low id.
- **Nuances:** the get-or-create path `0x140547320` bubble-sorts the whole
  ring per create-miss (O(n²), `findings/PROGRESS-F.md:1170-1176`) — the
  linear-fallback fix should not make that path hotter. The one traced
  producer of out-of-order keys is a **disk save** (`working/scene.xml`
  dynamics section → `0x140546910` → zero-id ctor → serializer rewrite →
  tail-append, no re-sort), corrected from an earlier wire suspicion
  (`findings/PROGRESS-F.md:1274-1306`) — so this is a crafted-save /
  local-desync hazard on traced paths, wire reachability unproven; fix
  only if the harness confirms (then: re-sort at the deserialize-apply
  sites `@0x140546b4d` family).

### MP-08 [DESYNC:H] Failed vehicle delta wipes cached state and poisons all later deltas
- **Mechanism:** `vehicle_delta_update_apply_blob 0x14054a120` calls the
  RLE applier `0x14021d260` into a stack temp (@`0x14054a19f`), **ignores
  the result**, populates named fields from the (zeroed-on-failure) temp
  (`populate_vehicle_state_named_fields 0x1404c7990`), then copies the
  temp back over `entry+0x20` cache (`@0x14054a254-284`). After any
  malformed/truncated delta the cache is `{0,0}`; later deltas diff
  against an empty base and keep failing — desync persists until a full
  sync republishes (`findings/PROGRESS-F.md:250,1123`). The applier
  itself additionally skips the literal copy but still advances `pos`
  and reparses following bytes as run headers on literal overrun
  (`@0x14021d311`) — silent re-sync corruption instead of failure.
  (The originally claimed 32-bit `pos` wrap memory-corruption primitive
  is **withdrawn** — every advance is bounds-gated before dispatch,
  `findings/PROGRESS-F.md:568`.)
- **Fix:** applier returns status; literal overrun = hard failure;
  consumer must not populate from, or copy back over, a failed temp —
  and must trigger MP-01's full-sync republish.

---

## 4. Silent-corruption family (F-P2 and friends) — one fix shape, many sites

### MP-09 [DESYNC:H] Short reads silently apply defaults everywhere; no error flag exists
- **Mechanism:** the net-buffer `{cursor+8, remaining+0x10, mode+0x14}`
  helpers `jb ret` on short stream with no flag (`0x140234a60` family,
  envelope loop `0x140228c32`): truncated packets deserialize with
  factory defaults (zeroed fields, identity `1.0` doubles). Concrete
  sites beyond the generic loops:
  - `net_stream_exchange_string16 0x1401889c0`: oversize-len bail leaves
    the cursor mid-payload → **all following fields misalign**; short
    stream appends the *stale previous byte* (`@0x140188a59`).
  - Nested serializer `0x140228c00` read: truncated count silently
    **reuses the host ring count** `r15d` — iterates stale-count items.
  - Outer reader `0x14023cc80`: silent-0 count/type; write-mode stamps
    the remaining count as the subtype on short stream.
  - Shared slot-0 codecs (19 types: two-i32 `0x14021fde0` ×15 classes
    incl. `set_network_tick`; u16+i32 `0x14021f310` ×4 incl.
    `player_disconnected`; `{i32,i32,bool}` `0x140221180` ×6 incl.
    `add_tile` — truncated read still rewrites the bool from stale `cl`).
  - Wire14 ctor `0x14023c460` gap: `+0x108` never written by the ctor;
    on a short stream the host receives uninitialised heap contents.
  - Cost/int-ring counts: truncated count read in
    `spawn_cost_ring_transfer 0x1408fa7e0` falls back to an
    **uninitialised stack slot** (`0x30(%rsp)` @`0x1408fa84d`), validated
    only `(count-1) <= 0x7fff` — garbage in 1..32768 allocates up to
    32768 zeroed entries (~768 KiB) and loops them through exchanges +
    spawn-apply lookups, per crafted/truncated wire14. Same pattern in
    int-ring transfer `0x1408f8ad0 @0x1408f8b36`
    (`findings/PROGRESS-F.md:454-460`).
  - Input serializers (`0x140234870`/`0x1402348e0`/`0x140232680`/
    `0x14021b0d0`): truncated per-tick input zeroing is the same family —
    but see the fix caveat below before dropping input packets.
  - Sync/delta consumers populate from zeroed temps on failure
    (MP-08, and `vehicle_sync_physics_apply_blob 0x14054a300` same shape).
  (`findings/PROGRESS-F.md:28,280,1014,1016,1126,3512,3530`;
  `findings/PROGRESS-A.md:5685-5689`; `findings/PROGRESS-E.md:5415-5443`.)
- **Fix (receiver-local, no wire change):** add an error flag to the
  stream struct, set by every `jb`-skip helper; envelope readers
  (`0x140228c00`, `0x140234dd0`, `0x14023cc80`) abort the packet on flag;
  string16 bail must skip the announced length or fail the packet (and
  reserve the announced length once instead of per-byte resize);
  zero-init the wire14 `+0x108` gap; initialise cost/int-ring counts to
  0 before the exchange and reject when the count read itself was short.
  Drop + log the packet — never apply a partial object. Regression risk
  is rejecting legitimately truncated batches, which are currently
  applied wrong anyway.
- **Input caveat (findings' own warning):** for per-tick *input*
  replication, decide drop-packet vs accept-zero-input deliberately —
  do not blindly drop per-tick input; a dropped tick's inputs are
  superseded by the next tick anyway, whereas a zeroed stale input
  applied late is what actually desyncs
  (`findings/PROGRESS-F.md:1515-1520`).

### MP-10 [DESYNC:H][LAG:H] Decompression trusts the peer-supplied length header; produced length is never read back
- **Mechanism:** `decompress_data_with_orig_len_header 0x14021cf70` reads
  u32 `plain_len` from blob+0 and `_aligned_malloc`s it **unchecked**
  (no cap vs input, NULL stored and passed as inflate dst — core
  `0x14017dd50` has no dst-null check). On core success the wrapper
  never reads back the produced length (`[rsp+0x40]`), so `out.len`
  stays the announced length and the tail is whatever the allocator
  returned — nondeterministic garbage interpreted as state. All 5
  callers pass peer/server blobs and ignore the return value:
  vehicle-load `0x1405496f0`, vehicle-sync `0x14054a382`, spatial
  `0x14077de42`, spawn BranchB `0x1407853bc`, mod-accept `0x140846a78`;
  plus two inline twins (vehicle-load blob2 @`0x1405497a1`, spatial)
  with the same uncapped shape (`findings/PROGRESS-F.md:251,253,277,496,1043,1049`;
  `findings/PROGRESS-A.md:5457-5464`).
- **Fix:** reject before alloc if `plain_len` exceeds a bound derived
  from the compressor (`orig*110/100 + slack`, measured) or an absolute
  cap (reassembly uses `0x1ffffff`); NULL-check the allocation; copy
  back the produced length or zero-fill the tail; propagate failure to
  all callers (abort apply). Site list for the null-check family also
  includes `0x140188f40` (blob transfer), reassembly
  (`0x1401899b4`), client pre-establishment append (`0x14018a393`),
  voice realloc `0x14017b360`, and the join-snapshot scratch
  (`0x1408523b6` halving-retry floor stores a null buffer into the
  handshake wrapper).

### MP-11 [DESYNC:M] Sea-floor height never copied on the tile activation path
- **Mechanism:** `tile_entry_activate_holder_subtype1 0x14057abf0` copies
  5 of 6 tail scalars (`+0x288→+0xbc, +0x289→+0xbd, +0x290→+0xc8,
  +0x294→+0xcc, +0x298→+0xd0`) but skips `sea_floor_height`
  (`large+0x28c → holder+0xc4`); the placement builder `0x140572640`
  copies it correctly, so only runtime-activated island holders carry
  the ctor default `-6.0f`, which the type-67 producer then syncs to
  every client (`findings/PROGRESS-E.md:14-59,3835-3839`).
- **Fix:** insert the missing `movss` pair after the `+0x289→+0xbd` store
  (~`0x14057adae` old build; relocate on installed). Low risk, exact
  byte-level proposal already written in the finding.

### MP-12 [DESYNC:M] Peer name/privilege flags are create-only and client-writable
- **Mechanism:** client `network_remote_player_get_or_create 0x14023fa20`
  found-path returns the existing record **without updating** name
  (`+0x88/+0x90`) or flag bytes `+0xa1/+0xa2/+0xa3` — renames/flag changes
  for a live peer never propagate; type-11 other-peer disconnect also
  never removes the peer from ring `+0x1d8` nor clears `+0xa1/a2/a3`/
  `+0x98`. Worse, the s2c `0x8e update_peer_data` case (@`0x14086523f`)
  overwrites found-peer `+0xa2/+0xa3` from wire bytes (and mirrors to
  self-peer) with only a peer-existence check — no host-authority check —
  while an *unknown*-peer `0x8e` is silently dropped (no create) and
  `+0xa1` is never refreshed, so an `0x8e`-before-type10 race loses the
  update until re-broadcast. (Correction: earlier attribution of these
  stores to the `0x82/0x83` case was wrong — those wires are motion-state
  history writes, MP-07.) Net: stale/sticky privilege view across
  rejoins (`findings/PROGRESS-F.md:322-325,344-345,352,855-862,1120`;
  `findings/PROGRESS-A.md:592,5026`).
- **Fix:** update name/flags on the found path; clear `+0xa2/+0xa3` (+
  stale `+0x98` subobject, remove from `+0x1d8`) on other-peer removal;
  do not apply s2c-supplied privilege bytes without a host-authority
  check (or drop that write — host is sole writer via the gated paths);
  create-or-queue unknown-peer `0x8e` instead of dropping. Verify with a
  2-client join/leave/rejoin capture.

### MP-13 [DESYNC:H] Duplicate `set_loaded` pushes the same peer pointer twice → dangling ring entry
- **Mechanism:** `network_host_set_loaded_handler 0x140852eb0` pushes the
  peer ptr into player ring `api+0x1c0` **unconditionally** (no presence
  scan; push @`0x140852f4b`). A duplicate type-2 appends it twice
  (double-count, duplicate broadcasts); `network_remove_peer_record_from_rings
  0x14023fba0` removes only the first occurrence and frees → the second
  entry dangles and every later ring walk dereferences freed memory
  (`findings/PROGRESS-A.md:4610,4615,4650`; push shape corroborated
  `findings/PROGRESS-F.md:1070`).
- **Fix:** presence scan before push at `0x140852f04` (the scan pattern
  already exists in the same function for admin/auth rings,
  `@0x140852f5f`/`0x140853028`).

### MP-14 [DESYNC:M] Second vehicle-load request while one is in-flight is dropped, not queued
- **Mechanism:** `network_outgoing_enqueue_vehicle_load_task 0x140549660`
  requires entry state `==1` else early-return, flips to 2
  (`@0x1405496da`); a second request for the same id while state==2 is
  silently dropped (`findings/PROGRESS-A.md:28,3816`;
  `findings/PROGRESS-F.md:1042-1043`).
- **Fix:** queue the second request or signal completion so the caller
  re-requests; needs runtime verification of the legit re-request flow
  first (which UI path re-asks, and when).

### MP-15 [DESYNC:H] Mod transfer uses text mode for binary files — silent drops and CRLF corruption, terminator still sent
- **Mechanism:** sender reads `"r"` (`0x140852cc3`), receiver writes
  `"w"` (`0x140846aa6`); admitted extensions include `.mesh/.bin/.png/.ogg`.
  CRLF content fails the `fread_s` exact-length check → file silently
  skipped (no log anywhere in case 15); `\n` bytes are CRLF-expanded on
  disk. The receiver still gets terminator `0x11`, clears its busy byte
  and proceeds with a **silently incomplete mod set**. Same text-mode
  defect in directory-copy helper `0x1401f1fa0` (save working-copy +
  vehicle accessories; empty files also never created)
  (`findings/PROGRESS-K.md:1085-1087,1125-1133,1257-1266,2233-2242`).
- **Fix:** binary `"rb"/"wb"` at those sites (keep text mode for
  XML/script callers of the shared helpers); create empty dst files;
  log every dropped file; longer-term, include a file count/hash in the
  terminator so the receiver can detect incompleteness instead of
  succeeding silently.

### MP-16 Misc receiver robustness (crash = stall for that client)
- **Remote-state null lanes:** character lanes `+0x100..+0x118` are NULL
  after ctor until lazy builder `0x14029aaa0` runs (gated on
  `[char+0xea0]!=0`, spawn default 0); receiver assigner `0x14029e0c0`
  derefs them unguarded — a 2-packet sequence (key=3 then key=4 against
  a never-apply1-ticked char) crashes the receiver. Fix: null-test each
  lane, mirroring sibling `0x14029dca0 @0x14029dccd`
  (`findings/PROGRESS-F.md:1766-1771`).
- **Creature template, second site:** creature ctor `0x14050a5e0` passes
  `[char+0x580]`-derived template to lookup `0x14050eda0` with no bounds
  check (105-entry table); the patched FP12 hunk guards only the
  `0x26`-spawn call site. Fix at the lookup itself (`template < 105`
  before `table + 0x168*id`) so both callers are covered
  (`findings/PROGRESS-F.md:2786-2794`).
- **Gateobj null:** builder writes NULL into `[elem+0x58]` on
  source-ring miss; the tick derefs `[gate+0x7a]` unguarded
  (@`0x14048e1aa`) — load-outcome-dependent crash/skip differs per peer.
  Fix: guard the derefs (`findings/PROGRESS-J.md:11198-11237`).

---

## 5. Host-tick stalls and freezes (one bad event lags everyone)

### MP-17 Lua execution limits — patched, but the window is now 30 s
- Stock component/playlist hooks logged and *resumed* runaway callbacks
  forever (host session hang). Hunks 5+6 transplant the micro twin's
  raise (state=2 + noreturn raise), and hunks 31+32 raise the limit
  1000 ms → **30000 ms** because stock aborted a legit long callback
  (`patches/README.md:127-175,538-549`). Net effect: a wedged script now
  stalls the host tick for up to 30 s per callback instead of forever.
- **Fix (remaining):** per-VM time *slicing* on the host tick (budget per
  tick, resume next tick) instead of one 30 s allowance; plus MP-18.

### MP-18 No Lua memory cap; untuned GC on the tick thread
- Allocator host `0x14009b380` is a pure passthrough (no counting);
  `luaM_realloc_` retries once after a GC step then throws only at OS
  exhaustion; GC defaults pause/stepmul 200/200, allocation-triggered
  steps only. An allocating loop in a component callback hits neither
  the time hook (MP-17 window) nor any cap → host OOM/stall
  (`findings/PROGRESS-G.md:490-493`).
- **Fix:** per-VM budget checked in `luaM_realloc_` against
  `[g+0x10]` totalbytes → memerr throw; tune GC per VM class only with
  profiling.

### MP-19 Unbounded `Sleep(1)` completion waits in the save scheduler
- **Mechanism:** `game_save_schedule_task 0x140777700` waits indefinitely
  for the previous save task (`Sleep(1)` re-read spin @`0x140777784-795`,
  no deadline) and again for its own completion (@`0x140778440-49f`);
  callers run on main/tick/load threads, and a wedged save worker
  (`c_game_save_thread_task::execute 0x1405f4c50`) freezes the next saver
  forever. Snapshot blobs are also built on the *calling* thread before
  push (`findings/PROGRESS-A.md:2032-2037,6128`).
- **Fix:** deadline both waits (clock `0x140174e40`, generous bound);
  on timeout log + abandon the enqueue (never delete a live task).

### MP-20 Unbounded `Sleep(1)` destructor spins on http-task rings
- **Mechanism:** 5 sites (micro @`0x1402e71c0` `Sleep(1) @0x1402e7244` +
  4 siblings) scan a ring requiring `locked_flag && [child+0xe0]!=0`; on
  not-ready they `Sleep(1)` and restart the scan at i=0, no deadline;
  each poll also takes the task mutex twice (`0x14017d0a0`). Reachable
  on vehicle delete / script reset / slot8 re-init — one hung http task
  wedges the thread (`findings/PROGRESS-G.md:182-184,200,253`;
  `findings/PROGRESS-I.md:92-108`).
- **Fix:** deadline loop (5000–15000 ms via `0x140174e40`), log, break to
  close; drain/cancel the http pool ring (`+0x28`) before `lua_close`
  (see also MP-33).

### MP-21 Voice decompress retry spins forever (100% CPU on the dispatcher)
- **Mechanism:** subtype-2 consumer @`0x14085fd05`: dest `0x5000` via
  `0x14017b360`; SteamUser slot `+0x58` is proven `DecompressVoice`
  (against the shipped `steam_api64.dll` thunk). On result 4
  (too-small) it retries at `@0x14085fd63/@0x14085fdb3` — no counter, no
  escape. Refinement over the first trace: the out-length slot
  (`[rbp-0x40]`) is **never initialised by the caller** (only seeded
  with the dispatcher loop index `edi` @`0x14085fd1a`), so the retry
  size is either whatever Steam writes through the pointer
  (grow-unbounded into an unchecked allocation) or never grows
  (infinite spin) — either shape wedges on any frame decompressing to
  >`0x5000` (~0.46 s @22050 Hz — inside a normal loud utterance, and
  reachable from a malicious host). The host upload lock
  (`[app+0x848]`) is also held across the DSP/upload tail. After a
  successful decode, the per-sample DSP loop itself (gain, falloff,
  `rand`+`idiv` warp, value-noise crackle = 2×floor + 8×sin + 8×fmod
  per sample, ~10k noise evals per 20 KiB frame) runs on the
  dispatcher/update thread — a measurement candidate for busy servers,
  no defect claimed in the helper itself (all 7 call sites use
  compile-time constant scales)
  (`findings/PROGRESS-A.md:2792`; `findings/PROGRESS-F.md:727,1436-1444,1463-1469,1495`;
  `findings/PROGRESS-I.md:4108-4109`).
- **Fix:** init the out-length slot to `0x5000` before the first call;
  on ret-4 grow to `max(0x5000, required)` with a hard ceiling
  (~`0x100000`), retry ≤4 (≤8 discussed), then fall through to the
  existing fail path @`0x14085fdb5`; null-check the realloc
  (`0x14017b39a`); move the retry (and ideally the DSP) off the UPDATE
  dispatcher onto a worker queue. Same bug as **F-P24(b)/F-P25**.
  Runtime discriminator required: spin vs realloc-growth vs clean
  success on a >20 KiB frame.

### MP-22 UPDATE thread busy-spins to a hardcoded 16 ms every tick
- **Mechanism:** `update_thread::tick 0x1408496c0` ends with a 12-byte QPC
  spin (`cmp eax,0x10; jb` @`0x1408497a1-ab`) while the tickmain divisor
  is `1000/[game+0xce3e0]`, and `ce3e0` is network-publishable with no
  upper clamp (publisher `0x14086304f`). I's later correction bounds the
  damage: `ce55c` is a measurement and the loop is negative-feedback, so
  it cannot diverge to absurd rates — but at `ce3e0=120` the thread
  finishes in ~8 ms and spins ~8 ms, burning a core and jittering
  tick start (`findings/PROGRESS-I.md:195-203,2698-2728,3017-3025`;
  spin also `findings/PROGRESS-F.md:779`).
- **Fix:** replace the spin with `Sleep(remaining)` (thunk pattern already
  used at WinMain `@0x14089c378`); bound = `1000/max(1,ce3e0)` reloaded at
  spin entry; clamp the `ce3e0` publisher.

### MP-23 Serializer/save-path loops that scale with world size, every save
- **State-5 barrier (A-P16):** `network_outgoing_state_serializer_b
  0x1407425a0` gate `param_1[0x96]` clears only when *every*
  `+0x4cc0` entry reports state 5. Correction to the early claim: it
  does not spin in place — it jumps past the gate, so one stuck object
  **repeatedly defers** serialisation (replication stalls while any
  object lags). Fix: timeout/fallback + log which entry is stuck.
- **Per-vehicle reset loop (A-P17≡P20):** on autosave, resets and calls
  `FUN_1405d3300(vehicle,"autosave")` for *every* vehicle. Fix: batch /
  skip unchanged vehicles.
- **Explosion passes (A-P22):** two explosion-list camera-shake passes
  (lists `+0x6028`, `+0xbb2b8`) on every MP save. Fix: skip when empty;
  defer camera-shake to clients (they can shake locally from the
  explosion event).
- **Workbench inventory (A-P-A3):** per-entry spatial-hash lookup +
  `0xaa` event alloc per changed workbench on save (`0x140784e30` tail).
  Fix: batch/throttle.
  (`findings/PROGRESS-A.md:217-226,310,336-346,1474-1475`.)

### MP-24 [DELAY:M-H] Replication throughput ceilings: ~10 batches/tick
- **Mechanism:** `network_session_tick 0x14086cfa0` sends up to a computed
  batch count **capped at 10** serializer batches per tick
  (`uVar15`, `do…while(param_1+0xce300!=0)`); the light path's consumer
  of the type-8 tick estimate (`game+0xce3b0`, sole reader
  @`0x14086d237`) likewise caps per-tick dispatch at
  `min(10, backlog/budget)`. In large worlds these caps are hit every
  frame → replication permanently lags simulation, and burst catch-up
  is throttled to 10 events/tick after any hitch
  (`findings/PROGRESS-A.md:1478`; `findings/PROGRESS-F.md:321,777`).
- **Fix:** budget by *time* (e.g. ms slice) not count; measure batch
  demand vs cap first; if raised, keep the tick-time guard that made the
  cap necessary. Related: the type-8 estimator itself is recomputed
  O(n²) per arrival (bubble + insertion sort, n≤180, `div` per compare,
  **F-P10**) — make it incremental (running trimmed mean over the ring
  `game+0xce398`) instead of re-sorting per packet.

### MP-25 Tile streaming — see `plan_attic_fix.md` (do not duplicate the work)
- The Tajin/arctic-airport lag is fully diagnosed there: ensure-holder
  duplicate append + unconditional `add_tile` notify (attic **F1**,
  primary), phase-3 unconditional 1 MiB tiledef re-serialize (**F2**),
  client re-request legs (**F3**), per-call serialize budget (**F4**),
  buffer/copy trim (**F5**), entry-1 settle mismatch (**F6**). Status:
  **F1 is now implemented in the patcher as disabled hunks**
  `tile_ensure_dedup_tramp` + `tile_ensure_dedup_cave_a..e`
  (trampoline at installed `0x1405d8caf` into a 5-chunk chained cave
  scan; caves A/B deliberately reuse the integrate-skip cave gaps —
  applying both sets pattern-refuses on the shared bytes, do not enable
  both; tests in `patches/test_apply_patch.py` chain-check the jumps).
  It is **not yet documented in `patches/README.md`** and stays disabled
  pending attic §5's counter tests (entry+0x58 growth,
  serialize/activate rates). F2–F6 remain proposed-only. Additions from
  the wider sweep:
  - Baseline cost even without duplicates: the 3-phase pass itself
    (owner-ring walks, `divl` per elem) runs **twice per MP tick**
    (serializer + fixed-step callers) — consider calling once per tick
    with both phases (attic §8 Q7: pin the phase-1 gate byte first).
  - The tick consumer processes exactly **2 tile entries per call**
    (`ebx<2 @0x14058934b`, `findings/PROGRESS-F.md:4073,4081`) — a second
    throughput ceiling compounding MP-24; measure backlog before raising.
  - `initialise_map_data` (wire 72/`0x48`) serialize+apply is
    O(tiles × string_bytes) with `div`-per-elem on both sides, and
    apply-path elems outside coord gates are silently skipped from the
    wire form — join-time lag plus a potential presence-desync to
    confirm (`findings/PROGRESS-E.md:4431-4446,4598-4611,4825-4830`).
  - One cross-source conflict to settle before F2: s34 says
    `entry+0x178` has *no reader*; s133/attic say phase-3 consumes+erases
    triples from it. F2's sent-set design depends on which decode is
    right.

### MP-26 [LAG:H][JOIN] Type-15 mod dump: whole mount tree read+compressed synchronously in one host tick, triggerable by any peer
- **Mechanism:** host-drain case `0xf` @`0x140852a58` recursive-collects
  **every** mounted file (`0x1401f04a0`), reads (`0x1401f1900`), compresses
  (`0x14021ce40 @0x140852ce4` — freshly compressed on every request, no
  cache) and enqueues, all inline in `game_state_fixed_step` before the
  applier loop. The request payload is never read: any connected client
  triggers a full dump to itself (security half = A-P48; stall half =
  A-P49 = F-P13's missing blob cache)
  (`findings/PROGRESS-F.md:1072`; `findings/PROGRESS-A.md:1803,1808-1809`;
  `findings/PROGRESS-K.md:1267-1273,1333-1345`).
- **Fix:** time-slice (bounded files/mount per tick, sender state kept,
  terminator `0x11` only at end — receiver tolerates interleave) or move
  to the thread-task queue; cache compressed blobs per mount entry;
  gate to admin + one-shot-per-peer rate limit (see MP-51).

### MP-27 [JOIN:M-H] Join snapshot serializes singleton state into a 15 MiB scratch on the tick thread
- **Mechanism:** host-drain type-1 @`0x140852395` allocates `0xf00000`
  (15,728,640 B) with halving-retry (floor `0x100000`) per join entry to
  build the handshake blob; on total alloc failure a null buffer is
  stored into the wrapper unchecked (`findings/PROGRESS-K.md:1453-1462,1677-1681`;
  `findings/PROGRESS-F.md:1074`).
- **Fix:** size from actual state / keep a reusable buffer on the queue
  object; null-check the retry floor; fold into the MP-26 time-slicing
  (case work on the tick is the recurring shape).

### MP-28 Per-vehicle threaded tick: depth-1 destroy-wait blocks UPDATE; fresh task alloc/free per vehicle per pass
- **Mechanism:** submitter destroys the previous task at `body+0x14b0`
  (dtor waits while `+0xb0!=0`) before submitting the new one — if the
  WORKER tick still runs, UPDATE blocks mid-world-tick (consumer thread
  is lowest priority). Plus `0x110` task alloc/free and output-ring
  free+clear per vehicle per serializer pass
  (`findings/PROGRESS-B.md:586,593`; `findings/PROGRESS-I.md:794-798`).
- **Fix:** skip-if-busy instead of destroy-wait (or pool one task per
  vehicle, reset+resubmit); keep the output ring allocated (clear count,
  grow-only) in `vehicle_body_tick_prepare @0x14048ce90`.

### MP-29 Heightfield mutex held across whole get/add; commit runs under the world-tick mutex
- **Mechanism:** `get @0x140312a90` holds `hf+0x78` across the grid read;
  `add @0x140312ca0` holds it across both dirty-ring appends (incl.
  grows). Callers span vehicle WORKER tick, serializer UPDATE pass,
  water slot107 and the Lua shim — ≤4 lock pairs per vehicle per tick,
  one mutex. Separately the heightfield commit (8×8 diffusion/erosion +
  texture pack) runs inside the `bb468` world-tick lock section
  (`world_tick_all_systems @0x1405ebd20`, commit E8 `@0x1405ecc49`)
  (`findings/PROGRESS-B.md:568-576`; `findings/PROGRESS-J.md:9270-9297,9387-9428,14594-14597`).
- **Fix:** needs a dynamic thread-ownership readout first; then
  per-access granularity (lock cell + append, not grow), split
  dirty-ring lock from grid lock, move commit outside `bb468` keeping
  only the pointer swap under lock.

### MP-30 Lock-free cross-thread registries (WORKER↔UPDATE) — duplicates and 1-tick divergence
- **Mechanism:** (a) `register_walk @0x140494c40` + drop-insert
  cell/host rings: find-or-create+dedup+append with **no mutex on any of
  5 sites**; WORKER tick-core creates cells the UPDATE walk dedups later
  — stale dedup reads create duplicates, occupancy feeds physics
  queries differently per peer/timing. (b) Gateobj toggle byte `+0x7a`
  written on the WORKER vehicle tick, read on UPDATE — plain byte, no
  publication protocol; stale read takes the wrong branch for one tick.
  (`findings/PROGRESS-I.md:4821,4848,5819-5821,5845-5858`;
  `findings/PROGRESS-J.md:11198-11237`.)
- **Fix:** single-writer ownership (creates only on the WORKER leg,
  UPDATE read-mostly) or a fine lock around find-or-create with the
  dedup re-check in the same turn as the append; publish `+0x7a` under
  the tick-queue handoff (atomic/sequence) or make consumers idempotent
  and document the 1-tick staleness.

### MP-31 Per-tick Lua `onTick` resolution still allocates (post-tier-1 remainder)
- Tier-1 hunks (9–13) cache the callback *names* and hunk 1 shrinks the
  arg-queue floor, but per tick still: scene slot107 builds the sender
  name (alloc/free, pricier fallback builder) even on ticks where the
  broadcast is skipped; micro evaluator does an unconditional 0x21eB
  block copy (152 stores) + dedup scan *before* the state check
  (`findings/PROGRESS-G.md:22,27,149,178-179,254,281,349,400,595`).
- **Fix:** gate sender build on the dirty/state flag that the broadcast
  actually consumes; lazy/small-buffer copy in the micro slot10 leg.
  Tier-2 (source): cache resolved `TValue*` + generation invalidation.

### MP-32 Wheel height-apply: 2× all-hits raycasts + insertion sort per tick per wheel — *conditional*
- `slot107_height_apply @0x1403aca40` calls `physics_raycast_all_hits_sorted`
  twice (sites `@0x1403ad596/@0x1403ad88f`); each appends every hit then
  insertion-sorts O(h²), caller frees the temp ring each time. Only fix
  if dynamic hit counts are large: closest-hit callback at the two sites
  (site2 already gates on site1 dist2) (`findings/PROGRESS-B.md:2040,2055-2057`).
- **Do not patch blind** — flagged as measurement-gated like MP-34/35.

### MP-33 `async.httpGet` pool unbounded, drained 1/tick
- Submission (`0x1402e7090`) pushes to the pool ring `+0x28` with no cap;
  processing moves ≤1/tick while active <4; orphan tasks are never
  waited/drained after close (see MP-20). A flooding script accumulates
  tasks and stalls the slot10 tail (`findings/PROGRESS-G.md:22,182,349`).
- **Fix:** bound pool at 16 in submit (patch-ready in G sess53–55);
  single-copy the `httpReply` triple-copy; drain/cancel in close path.

### MP-34 Serializer traversal-context build: 3808 B alloc + double traversal per invocation
- `scene_traversal_context_build` sole caller is the serializer itself
  (E8 @`0x1407491c5`); per call allocates a `0xee0` ctx + `0x988` subctx
  and traverses twice (`findings/PROGRESS-B.md:274,279`).
- **Fix:** pool/reuse the ctx (the promote-under-mutex pattern already
  exists at holder `sim+0x5c0`); confirm per-pass call count dynamically
  before patching.

---

## 6. Transport, queues and liveness (the "delayed" half)

### MP-35 [DESYNC:M-H][DELAY:M] Reassembly: one lost chunk kills the whole message (and the rest of its chunks)
- **Mechanism:** sender chunks ≤`0x7fc00` B, seq per message
  (`0x140189d80`); receiver `0x1401898f0` requires exact next seq —
  mismatch resets `{buf,cap,filled}` and **drops the chunk unless
  seq==0**, so after one loss every remaining chunk of that message is
  also dropped until the sender's next message starts at seq 0. Mid-
  message total/cap mismatches free+drop. The alloc result is stored
  unchecked before the memcpy (`@0x1401899b4`). No drop counter/log on
  any branch (`findings/PROGRESS-F.md:100,105,627,631`;
  `findings/PROGRESS-A.md:877`).
- **Fix:** adopt a mismatching chunk as a fresh start when `filled==0`
  (keep the total≤32 MiB and cap-match checks) so one loss costs one
  message; null-check the alloc; add drop counters/log at seq-mismatch
  and oversize branches (you cannot tune what you cannot see). Needs the
  chunk-drop harness (drop chunk 1 of 3, observe).

### MP-36 [LAG:H] Would-block flush silently queues to 256 MiB/peer, then abrupt teardown
- **Mechanism:** flush treats Steam result `0x19` (would-block) as
  non-fatal stop — data stays queued. `queued_total` is only acted on
  at `>0x10000000` (host @`0x14018beb0`, client twin `obj+0x1e8`):
  overflow stat + close_notify. There is no backpressure to the
  serializer: MP-24's batch loop keeps producing into a stalled peer
  until memory (up to 256 MiB × peers) or the cliff
  (`findings/PROGRESS-A.md:875-878,4784`; bound re-derived
  `findings/PROGRESS-F.md:3039-3045,3140-3143`).
- **Fix:** surface `queued_total` + would-block stops to
  `network_session_tick`'s budget (produce less for stalled peers);
  lower the per-peer cap and/or drop-oldest for state updates (state is
  superseding by nature); log overflow teardowns with peer id. Whether
  the stats-add repeats every tick while over threshold before teardown
  completes is an open harness discriminator.

### MP-37 [DESYNC:M] Liveness clocks: any fragment refreshes the 60 s timer; client `+0x04` mixes two clocks
- **Mechanism:** (a) host/client intake stamps the 60 s liveness clock
  (`entry+0x10` / `client+0x04`) on *every polled message*, so a peer
  dripping one fragment per <60 s keeps a half-open session "alive"
  indefinitely, holding its slot and queues. (b) Client lane pollution:
  intake stores the poll param5 (QPC-ns low dword) into `client+0x04`
  @`0x14018a0c8`, while tick compares **ms-since-start** against `+0x04`
  in three arms (`>0xea60`, @`0x14018a862/970/aa83`) — a poll delivered
  between the state-1 create stamp and the next tick's compare produces
  a garbage delta → spurious reason-4 teardown or a delayed timeout.
  Reachability is construction-plausible but runtime-unproven
  (`findings/PROGRESS-F.md:3161-3168`; `findings/PROGRESS-A.md:4750,4784-4788`).
- **Fix:** stamp liveness only on *completed* packets; pick one clock
  for `client+0x04` (drop the intake store — tick's ms stamps cover all
  three arms). Instrument teardown reasons 4/5/6 either way.
- Related smaller items: 1 s session-query failure removes a peer
  immediately (transient Steam hiccup = disconnect) — add a small retry
  count before removal; close path ignores the Steam pending count
  (`entry+0x1c` write-only, handler closes unconditionally) — defer
  queue-clear while pending>0 *(optional; Steam pending semantics
  unverified, findings explicitly do not propose it today)*
  (`findings/PROGRESS-A.md:4818-4823`).

### MP-38 Peer-ring tick costs: O(P²) removal, O(F·P·S) reconciliation, `div` per access, mutex held across drains
- `tick_process_peer_rings 0x14018c650` runs on the dedicated network
  thread (resolved session65 — so its `Sleep(1)` tail is thread cadence
  ~1 kHz wakeups, CPU only, **not** a frame stall; F-P23 stays
  conditional accordingly). Real costs:
  - removal is shift-remove per peer → O(P²) on mass disconnect
    (**F-P21**, refined: server teardown is deferred one tick, bounding
    per-tick removals);
  - failed-session reconciliation is O(F×P×S) (**F-P22**): for each
    failed entry × each peer × 0x200-slot scan, `div`-indexed;
  - 11 `div` ring-index sites + repeated singleton getter calls in loops,
    mutex `+0xb8` re-acquired per removal;
  - the drain mutex is held across all three ring drains incl. per-item
    processing calls (**P-I11**) — UPDATE-side enqueues stall behind a
    full drain;
  - `remove_session_entry 0x14018b050` copies the full 0x200 entry twice
    via a stack temp per removal (**A-P42**).
  (`findings/PROGRESS-F.md:30,532-534,567,624,626`;
  `findings/PROGRESS-I.md:787-793`; `findings/PROGRESS-A.md:884`.)
- **Fix:** swap-and-pop or mark-and-compact-once-per-tick (preserve
  head/cap invariants); index reconciliation by peer pointer/remote id
  (stamp the match at insert); incremental wrap instead of `div`
  (heads are monotonic — `if idx>=cap idx-=cap`); snapshot item under
  lock, process unlocked, relock+revalidate; destroy removed slot in
  place instead of double-copy. Same fix shape as **F-P3**.
- Poll routing (same function family, low): poll `0x14018c370` tries
  channels `0xf,0..7` (max `0x40`/channel), div-scans the client ring
  per message, else tries *each* host with the same message until one
  accepts (`@0x14018c560`) — negligible with one host, wasteful with
  several; implied fix is a steam-id→host index
  (`findings/PROGRESS-F.md:626`).

### MP-39 Event-queue enqueue: ticket cond-wait + `div` per object (F-P5)
- `0x140236ed0` (379 E8 + 39 E9 sites): mutex ×2, cond-wait check, and a
  `div` ring index per event even uncontended. It multiplies every
  fan-out in §8.
- **Fix:** batch publish (signal once per drain batch), incremental ring
  index. Measure first (the finding's own caveat).

### MP-40 Per-step envelope mint + whole-ring serialize per flush (~1 packet/peer/step even when empty)
- Sweep mints a fresh `0x30` envelope per peer per fixed-step
  (`0x14023da30`, unconditional self-push) and `0x14023d950` mints a
  fresh `0xd0` envelope every tick even when the drain enqueues zero;
  host flush `0x140240a70` serializes chan0's **whole ring** per peer
  per flush → ~1 outer packet/peer/step on the wire regardless of
  content (`findings/PROGRESS-F.md:3459,3490,3509-3513,3552-3557`).
- **Fix:** pool/reuse envelopes and skip empty flushes **iff** profiling
  shows pressure — the findings explicitly say do not cite this as a bug
  today. Recorded as a measurement candidate, not a defect claim.
- Per-peer flush copy-alloc (related): `network_session_host_send_flush
  0x140240a70` loops the peer ring, serializes both out-queues per
  remote peer into scratch `api+0x158`, then **copy-allocs**
  (`0x1409b6adc`+memcpy @`0x140240c81`) before enqueue — alloc+copy ∝
  peers × batch per flush, from teardown/menu/fixed-step callers
  (`findings/PROGRESS-F.md:988-990,1005`). Implied fix: reuse scratch /
  zero-copy handoff; measure first (no fix proposed in findings).

### MP-41 Peer-transform relay is O(P²) per firing step
- Producer inside fixed-step `0x14086a4c0 @0x14086bfb0`: nested ring1
  loops, 3 allocs + 3 pushes per ordered pair, per-peer linear resolvers
  (`0x14023f610/660`). Cadence corrected: leg_a every 16th step
  (~3.75 Hz @60 Hz), leg_b/c every 10th (~6 Hz) — still ~870 ordered
  pairs per firing step at 30 peers (`findings/PROGRESS-F.md:2537-2543,2562-2569`).
- **Fix:** none minted in findings; *(plan-derived)* aggregate per-peer
  into one packet build (targets are the same data re-based per
  recipient — if the payload is recipient-relative this needs a
  format decision, measure first).

### MP-42 Chunk/flush copying overhead on large blobs
- `send_chunk 0x140189d80` copies each ≤512 KiB piece into the owner
  scratch (`min(remaining,0x7fc00)` + memcpy) per send; reassembly
  allocs+memcpys per chunk. Vehicle-load and tiledef blobs are many
  chunks, so large-state replication pays 2 copies per chunk plus
  head-of-line blocking behind the per-peer queue (`findings/PROGRESS-F.md:100`).
- **Fix:** measure first; *(plan-derived)* zero-copy slice sends if the
  Steam API shape allows, else copy straight from the queue entry
  without the owner scratch bounce.

### MP-43 Delta/sync producer churn: fresh `0x28` event + blob copy per vehicle per build (F-P8)
- With many vehicles this is per-tick heap churn on the host
  (`0x1405e31ad`, `0x14022d4a0` via `0x14085809b`), each with a `div`
  ring push (`findings/PROGRESS-F.md:233`).
- **Fix:** reuse per-vehicle event/blob buffers; skip the build entirely
  when the new-state blob hash equals the cached base (no-op vehicles
  currently pay full delta construction).

---

## 7. Join, leave and session lifecycle

### MP-44 [JOIN:H] Auth-ticket poll burns the full 5 s and never pumps callbacks
- **Mechanism:** `steam_get_auth_session_ticket_blocking 0x14023d320`
  registers callback 163 then `Sleep(10)`-polls a flag only set by Steam
  callback dispatch — with **zero `SteamAPI_RunCallbacks` in the loop**
  (only 3 pump sites exist binary-wide, none in this chain). All three
  enqueuer callers pass a non-null auth arg, so every client connect
  pays it; on the drain/tick path it always times out at 5 s and sends
  an empty ticket. Listen-host never reads the ticket (accepts anyway),
  but **server64 validates it → reason-9 reject**, so "just skip the
  fetch" is only safe for listen-host targets
  (`findings/PROGRESS-F.md:700-701,706`; `findings/PROGRESS-A.md:1479,1555,1610,1652-1653,1694`).
- **Fix:** pump `RunCallbacks()` inside the poll (pattern already used
  @`0x14027c199`/`0x140742082`) and/or skip only for known listen/self
  hosts. Runtime-verify empty-vs-real ticket acceptance per host type
  before shipping.
- Related join gating (documented semantics, no fix proposed in
  findings — recorded because it dominates perceived join latency): a
  peer is invisible/unregistered until wire2 `set_loaded` arrives
  (handler stamps `[peer+0x118]=2 @0x140852ef9`, pushes `api+0x1c0
  @0x140852f4b`; client sends it once-only gated by `game+0xce384`), so
  a client stuck in mod download (MP-26) never appears in the player
  list. Client-side, data arriving pre-establishment is buffered
  (queue `client+0x1f0`, cap `≤0x2000000` @`0x14018a2e4`); overflow
  clears the queue and marks failed(4) → a rejoin loop under early
  burst. The MP-35/36 counters should cover this fail path too
  (`findings/PROGRESS-F.md:368,378,649,654`).

### MP-45 [JOIN:H] Peer cap is stale, unclamped, and stamped into your future host
- Three compounding defects: (i) api ctor defaults `api+0x174=10`; the
  embedded `max_players=32` is never copied into it (client side), and
  server64 clamps config to [1,32] into `config+0x10` but likewise never
  copies it to `api+0x174`. (ii) Tile-editor host paths (cases
  `0x2c/0x2d`) and teardown-restart call `begin_as_host 0x14023edf0`
  **without writing** `container+0x3f4` (=`api+0x174`) — only
  `game_session_host_start 0x140846300` writes it, so those flows host
  with a stale/default cap. (iii) Host stamps `api+0x174` into type-7
  `msg+0x1c`; client accept stores it @`0x140846e3e` with **no clamp** —
  `0xFFFFFFFF` wraps the cap test to reject-all for that client's future
  listen-hosts, large values disable the cap, and the value persists in
  the process-lifetime embedded api object
  (`findings/PROGRESS-F.md:702,707`; `findings/PROGRESS-A.md:518,594,600,741,1508-1516,1612`).
- **Fix:** write the cap centrally in `begin_as_host` (or at the two
  missing writers, mirroring `0x140846300`); clamp the accepted type-7
  limit (≤32 or config max) before the store @`0x140846e3e`; server64:
  copy `config+0x10 → api+0x174` after parse. (Early "cap effectively
  11" claim is superseded by the ctor-10/widget model.)

### MP-46 [DESYNC:M-H] Host session-entry u16 key wraps after 65 536 creates
- `mm_network_object_host_create_session_entry 0x14018ae40`:
  `INC [host+0x04]` @`0x14018af84`, word store @`0x14018af8a` — no
  collision scan, no zero reservation, counter reset only by host-object
  destruction. Tick/remove address entries by this u16 alone, so a
  wrapped key closes/flushes/removes the *wrong* entry; two clients can
  both believe they own key K while the host attributes both to the
  first record (`findings/PROGRESS-A.md:3886-3892,3972,4680`).
- **Fix:** at create, advance the counter until `(u16)` key is unused
  among live entries before the store @`0x14018af8a`. Do **not** add a
  teardown reset (moot — fresh object zeroes).

### MP-47 Polling-loop family on load/render/teardown threads
- Scene-load thread `Sleep(1)`+pump spin for the whole load
  (@`0x140742082`, **A-P1**); state-machine state-3 poll up to 100 ms and
  state-4 `SteamAPI_RunCallbacks` on the render/update thread
  (`0x1408e08d0`, **A-P6/P7** — reentrancy risk if handlers touch scene
  state); session teardown/restart head `Sleep(1)` poll (`0x14084c850`,
  **A-P37**). Nuance: the network-api thread's `Sleep(1)` is dedicated-
  thread cadence, not this family (MP-38)
  (`findings/PROGRESS-A.md:20,26,68,76-77,597-602,871-887`).
- **Fix:** event/CV waits; pump Steam callbacks on a dedicated thread or
  gate them off the render thread. Low-medium, mostly CPU/latency quanta.

### MP-48 Autosave/save-gate correctness (data-loss desync class)
- **Gate `>1` (A-P2):** `autosave_manager 0x14080e700` writes only if the
  summed field `>1` — single-vehicle scenes never autosave; a host crash
  loses the session's only vehicle with no recovery point.
- **Interval math (A-P25):** the save gate in
  `game_state_tick_update_main 0x14084cc80` relies on `uVar13≥1` and
  `iVar7-uVar11`; a degenerate tick rate makes it always-true (save
  storm — each save is MP-23's full cost) or always-false (no saves).
- **Per-tick player-list event (A-P24):** allocates a
  `refresh_player_list_ui` event (0x30 + 2 string copies) **every tick**
  while online, although the ring memcmp above already computed whether
  anything changed (and the desync-label flag clears through this same
  path, MP-01).
- **Fix:** `>=1` or always-write (configurable); clamp the interval
  math; throttle the UI event to actual list changes (stale-UI risk is
  the documented trade-off).

### MP-49 Menu/transition drains are unbudgeted; texture slot-1 may re-read files per call *(conditional)*
- Menu-mode tick calls full unload + all pending slot-1 loads
  unconditionally (`0x1401b1f60`/`0x1401b1b60` @`0x1408e09f9`), and the
  app deferred flush full-drains 4 rings at state transitions — while
  the in-game sel1 path is wall-budgeted ≈10 ms/tick. Join-adjacent
  host/menu transitions hitch accordingly (`findings/PROGRESS-K.md:2153-2182,2323-2332,3192-3199`).
- Texture slot1 (`0x1401ad350`) path branch calls `load_txtr` + GL upload
  but never clears `[obj+0x48]` — repeat calls re-read unless an
  external guard prevents it; caller frequency is K's open question.
- **Fix:** cap per-tick work reusing the sel1 one-step/10 ms pattern
  (flush-before-dtor ordering must complete or drop-and-log); clear the
  path flag after successful texture upload, with GL-context-reset
  invalidation owned by the texture lifecycle. Verify caller frequency
  dynamically before patching the texture leg.

### MP-50 [DESYNC:M] `?kick`/`?ban` disconnect ring `api+0x1f8` has producers but no located reader *(unverified candidate)*
- Kick/ban paths and host-drain type5 push peer ids into ring
  `api+0x1f8`; a census found **no reader** that disconnects them
  (`findings/PROGRESS-F.md:1045,1050,1077`). If true at runtime,
  kicked/banned peers stay connected (player-list desync + host load),
  while fail-handshake reason 6 still blocks *rejoin*.
- **Fix:** confirm dynamically (kick a client, watch whether the session
  actually drops); if write-only, drain the ring in tick phase 3
  (close-notify per id). Do not patch on static evidence alone — the
  reader may live behind a vtable/indirect path the censuses missed.

---

## 8. Host hardening: lag-amplification from ordinary or malicious clients

*All items in this section are static-evidence; exploitability has never
been dynamically demonstrated (the repeatedly deferred Wine/crafted-
envelope harness, §11). The fixes are shaped to preserve legitimate
flows — the findings are explicit about which naïve gates break them.*

### MP-51 [LAG:H] Ungated per-peer fan-out relays — 1 request → N allocations + enqueues
- Host dispatcher `0x140855e20` cases walk the peer ring allocating one
  maker object per recipient with **zero gate pair**
  (`singleton+0x32` / sender `+0xa2`, the pattern present on gated
  neighbours `0x1e,0x21,0x25,0x2a-0x2c,0x31,0x32,0x3a-0x40,0x48,0x49-0x4b`),
  zero finite-validation, no rate limit. Families: relays
  `0x05,08,09,0a,0c,0d,0f,11,12,14`; `0x41,42,44,61,5e`; all-peer
  `0x52–0x56` (incl. sender); `0x62,64,65,66`; `0x67–0x70` (ex-`0x6d`);
  `0x44,4c`; verbatim item-sub relays `0x53/54/55/70 → s2c 0x22/23/24/c2`
  and `0x56 → s2c 0x92` (`findings/PROGRESS-F.md:1990,2097,2121-2123,2147-2152,2176-2181,2211,3910-4086`).
- **Fix:** per-case, not blanket: envelope-stamp actor fields (MP-54),
  sender==owner/possession checks where a legit producer exists,
  finite-validation (MP-53), and per-peer rate limits on fan-out cases.
  The gated control group proves the placement pattern
  (`findings/PROGRESS-F.md:2094,2179-2180`).
- **Input replication (highest-frequency traffic class):** host relays
  split/full input verbatim per recipient (subtype 1 maker
  `0x14022bd10` inputblock copy with no clamp/mask
  `@0x14022bd81-f6`; splits `0x64/0x65/0x66` via makers
  `0x14022be70/bf30/c000` — also the MP-53 finite-validation targets),
  and the client axis producer (@`0x140868970`) allocs one `0x18` object
  **per set bit per tick** (8 bits → 8 allocs/tick/peer). Severity
  Low-Medium (alloc/bandwidth ∝ peers on the most frequent packets);
  findings propose only measurement, implied fix = batch axis bits /
  reuse objects (`findings/PROGRESS-F.md:1516-1521`). Do not "fix" this
  by dropping input packets (MP-09 caveat).

### MP-52 [LAG:H] World spawns per request, no count cap — persistent physics objects accumulate
- `0x5f` grenade, `0x60` coal, `0x6b` drill-rod storage, `0x5c`
  place_bomb, `0x57` launch_flare, `0x58` launch_glowstick, `0x6a`
  unweld-spawn: each request allocates a `0x5e8` host object +
  scene-create + per-recipient maker; objects persist and must be
  simulated/synced by everyone. No cap in any case body. (Excluded by
  evidence: `0x5d` detonate is owner-word filtered; weather spawns
  `0x3a–0x40` already gated.) (`findings/PROGRESS-F.md:2040-2048,2069-2074,2149,2212,2235`.)
- **Fix:** inventory-possession check **or** rate + live-count caps per
  peer (a bare admin gate would break legit gameplay — the carve-out is
  load-bearing), plus finite-validation of the position lanes (`0x5f`
  copy @`0x14085c2e3`, `0x60` @`0x14085c636`).

### MP-53 [DESYNC:H] Missing finite-validation on broadcast lanes → NaN/Inf poison every client
- A validator exists (`0x1401e7ce0` vec3 / `0x1401e7d70` 16-double
  finite gate) but relay makers copy lanes verbatim with zero calls to
  it. Worst lanes: `0x39` health floats + `+0x1c` (client applies
  verbatim — NaN health reaches every client, `0x14077f8e8-906`),
  `0x64/65/66` axis/move floats, spawner position lanes
  (`findings/PROGRESS-F.md:1990,2041,2123,2365-2371,2514`).
- **Fix:** finite-validate before the makers (drop the packet on
  failure — same error-flag shape as MP-09). Cheap, no legit-flow risk:
  no legit producer emits non-finite values.

### MP-54 [DESYNC:M] Request-ID forwarded as actor ID (impersonation-shaped desync)
- `0x06` pickup: maker stores request dword `[rsi+0x10]` as the s2c
  actor id (receivers binary-search by it) — the only tail case not
  envelope-stamped. `0x07` collect_loot applies by request id, sender
  never compared. `0x62` both ids request-supplied. `0x67` pet apply
  stores request id unconditionally. `0x52` does not stamp (`edx`)
  (`findings/PROGRESS-F.md:1989-1995,2121,2156,2215`).
- **Fix:** verify `request_id == sender-resolved id` (or stamp the
  envelope sender) per case. **Refinements that must not be flattened:**
  - `0x39` health: pure stamp is *safe* — sole legit builder emits own
    id only (`findings/PROGRESS-F.md:2365,2371`).
  - `0x38` recover: pure stamp **breaks** the legit item-revive leg
    (medic item names `[target+0x98]` with 30.0/50.0 constants,
    `0x14076add0`). Correct shape: flag=1 revive requires sender==target
    **or sender holds the item** (inventory check, *not* proximity — no
    range gate exists legit-side), and clamp flag=0 amounts to
    `[0, max−current]` headroom (`findings/PROGRESS-F.md:2371,2396`).

### MP-55 [LAG:H] Serialize-on-demand requests are polling-amplifiable CPU
- `0x1b` get_vehicle_data: serialize+compress per request.
  `0x29` get_vehicle_state: **two** full serializes (mode-2 + mode-1,
  delta-build + compress) + per-component fan-out per request.
  `0x15` use_workbench: key lookup `0x14056adf0` scans 24 tile rings
  `divl`-per-element, O(total tile objects) per lookup, then serializes.
  Any peer can poll these at request rate (`findings/PROGRESS-F.md:1638-1673,2016-2022`).
- **Fix:** `0x1b`/`0x15`: gate pair at case head (@`0x140857891` /
  @`0x140857778`) before any serialize. `0x29`: bare gate breaks the
  legit vehicle-loading poller — use **vehicle-owner == sender**
  carve-out or rate/size limit, placed before the lookup
  (@`0x140857e64`). Longer-term: cache serialized vehicle blobs with a
  dirty counter (same shape as attic F2) and index the workbench lookup.
- Same ungated-expensive family (full-body walks, session104):
  `0x1d` teleport_vehicle (`0x140789180`: per-element
  transform/tile/island scans + per-peer teleport broadcast),
  `0x1c` edit_vehicle (`0x140787fb0`: unconditional `+0x558/+0x560`
  clears *before* any check, per-peer makers), `0x46` begin_research
  (`0x140783450`: task alloc + per-peer research+currency broadcast).
  Fix shape: verbatim gate pair at the heads (`0x1d @0x1408578f3`,
  `0x1c @0x1408578b6` before the clears, `0x46 @0x14085a997` preserving
  the signed affordability check) (`findings/PROGRESS-F.md:1637-1647`).
  Explicitly **no gate needed**: `0x16`/`0x17` (cosmetic presence) and
  `0x28` (append-only registry).

### MP-56 Counted/expensive per-request host applies, no rate limit
- `0x3f` meteor (gated peers only): count from
  `cvttss2si([req+0x28]*xmm8)` @`0x140859eed`, loop does transform chain
  + per-peer maker per iteration plus 2 full peer walks — clamp count
  to a sane max before the loop.
- `0x63` damage_raycast @`0x14085c99e`: full physics raycast per request,
  damage float unvalidated — sender-must-own-hit-vehicle + rate limit.
- `0x69/0x6a` weld/unweld: constraint-ring walks + transform chains +
  2-leg fan-outs (`0x6a` also spawns, MP-52) — sender==occupant/owner.
- `0x59` map_vehicle_pressed: `0x14078b7b0` does 2 div-ring scans + OBB
  predicate (~200 FP ops/vehicle) per request — legit producer sends
  only own `[map+0xd0]`, so sender-owns-vehicle before the scans is
  safe (pinned `findings/PROGRESS-F.md:2313-2323`). Client s2c `0x94`
  receive is proven benign compare-only — cost is host-side only.
- `0x36` respawn: up to 10 discard applies + 11-slot loop + 2 tile scans
  + per-peer alloc per request — rate limit.
  (`findings/PROGRESS-F.md:2095-2102,2122-2127,2149-2156,2236-2269,2294,2338-2345`.)

### MP-57 Voice relay amplification + DSP lane validation (F-P24/25/26)
- Host `0x03` send_voice_message @`0x14085646e` is an ungated verbatim
  relay: 1 inbound blob → N outbound subtype-2 events, each deep-copying
  the blob (`0x14017b3c0` @`0x14022bc5d`, alloc `0x50`), with a
  per-target linear peer resolve + distance computation
  (@`0x1408564e4`). No blob-size bound (send side has only a `>0x100`
  floor @`0x14084d954`); the int32 `node+0x20` forwards verbatim to s2c
  `+0x30`. Receiver retry loop is MP-21.
  (`findings/PROGRESS-F.md:725,730,1436-1440`; `findings/PROGRESS-A.md:2792`.)
- **F-P26 gain `#DE` (precise mechanism):** per sample, warp depth
  `edi = 2*sext16(cvttss2si(gain*1920+128))` (`@0x14085ff12-48`) is the
  `idiv %edi` divisor (`@0x14085ffac`); `edi==0` iff the low 16 bits of
  the conversion are 0 — gain band around `−1/15` (incl. exact f32
  `−1/15`), NaN, ±Inf — raising `#DE` on the first spatial sample. Gain
  `[obj+0x48]` is stored verbatim from wire (`@0x14085fe01`) with no
  finite/range check. (The neighbouring crackle `/3` is a magic-multiply
  and cannot fault; session97's "cosmetic only" scope for the whole loop
  is superseded.) **Not legit-client reachable today:** the host relay
  synthesizes gain as constant `15.0f` (`xmm5 @0x140bb4b24`, maker
  `0x14022bbe0`; legit gain gives `edi=57856`) and c2s voice carries no
  gain field — so this needs a hostile/forged s2c sender
  (`findings/PROGRESS-F.md:1488-1494`).
- **Fix:** cap relayed blob length at a measured voice-frame bound
  (measure the legit mic-flush sizes first — legit clients do originate
  subtype 3 via `game+0xce368`, so do not drop it); sanitize the
  forwarded int32 to the blob's length category; guard the divisor
  (`if (edi==0) edi=1;` after `@0x14085ff48`) and/or validate gain
  finite `0..2` at the holder store `@0x14085fe01` — defence in depth,
  both are one-liners.
  *(Superseded trap: the s2c net-stats lane `+0x138/+0x2c` is **not**
  peer-controlled int32 — it is the Steam poll-identity result
  (`findings/PROGRESS-F.md:2962-2968`). Do not "fix" it as an injection.)*

### MP-58 Wire14 vehicle-spawn requests: negative-qty mint (F-P16) + per-request heap leak (F-P15)
- **F-P16:** host cost loops in `0x140784e30` trust a peer-signed qty —
  loop2 subs signed products with no sign/range/overflow check, so a
  negative qty *mints* balance. Legit UI builders already filter
  `qty>0` (`cmp/jle` skips at `0x1407fff8f`/`0x140800313`), so a
  host-side reject has no legit-compat risk (`findings/PROGRESS-F.md:563,571`).
  Fix: reject `qty<=0`, accumulate in int64 with saturation.
- **F-P15:** the `ce338` drain pops each `0x118` request via
  `ring_queue_pop_front_free16` (sized-delete `edx=0x10`, shell only) —
  member buffers/blobs/strings/cost-ring items leak per spawn request;
  a spamming client grows host heap unboundedly over a session. (The
  same helper is *correct* at the `ce320` site — fix only the `ce338`
  call site: proper destroy (`spawn_cost_ring_clear 0x14089dc50` + free
  blobs/strings + delete at true size `0x118` or via vtable dtor), do
  **not** edit the shared helper (`findings/PROGRESS-F.md:564,572,1019-1021`).)
- Also in MP-09's family: the wire14 ctor `+0x108` gap, and the
  cost/int-ring uninitialised-count fallback (up to 32768 entries
  allocated+looped per truncated wire14 — initialise count, reject on
  short count read; MP-09 bullet).

### MP-59 Debug/admin spawn family (F-P1) — counted here only for its lag effect
- Subtypes `0x22` fast_travel, `0x23` debug_spawn_vehicle, `0x24`
  debug_spawn_character, `0x26` spawn_creature, plus `0x47` ban, have no
  sender gate at any inspected layer (dispatcher, translator, drainer,
  executor all walked; event objects carry no sender identity, so the
  gate belongs in `process_incoming_session_events 0x140855e20` case
  heads, mirroring gated neighbours). Lag relevance: each is a
  host-side world-mutation + broadcast primitive (spawn cost = MP-52
  without even gameplay cover).
- **Fix:** the verbatim gate pair at the four case heads
  (`0x140857a91`, `0x140857cd4`, `0x140858ceb`, `0x1408591f2`), host/local
  peer allowed. For `0x47` also restore the admin-immunity scan
  (`api+0x2a0`) before the ban-ring write. Template-id bounds for `0x26`
  are already patched (FP12, §9) — the remaining `0x26` issue is the
  missing sender gate + the second lookup site (MP-16)
  (`findings/PROGRESS-F.md:247,255,285,1022,1048`).
- **Do-not-break list:** chat `?`-commands are already correctly
  `+0xa2`-gated with *no* master bypass (`findings/PROGRESS-F.md:752`) —
  do not "fix" them. `?reload_scripts` path (mutex wait + Lua reload)
  is admin-gated too; its cost under an admin is legitimate.

---

## 9. Already patched — and what still bites

| Hunks | What | MP-relevant caveat |
|---|---|---|
| 3+4 `p41_*_null_guard` | inverted null guard, session-object holders | Bit-identical for non-null holders; later downgraded to defensive-only (turn-taking makes the race structural­ly impossible) — keep, don't prioritise (`patches/README.md:91-125`) |
| 5+6 hook aborts, 31+32 limits | Lua runaway now raises instead of resuming forever | Limit raised to **30 s** — see MP-17 (`patches/README.md:127-175,538-549`) |
| 7+8 `fp12_template_*` | creature `template_id < 105` before alloc/insert on the `0x26` path | Only that call site; lookup-level guard still wanted (MP-16) (`patches/README.md:177-212`) |
| 1, 9–13 tier-1 | arg-queue floor 32→4; borrowed `onTick/onRender/onDraw` names | Semantics-preserving; remainders in MP-31 (`patches/README.md:27-55,214-244`) |
| 14+15 profiler off | Bullet profiler → bare `ret` ×2 | Explicitly bit-identical sim (`patches/README.md:245-266`) |
| 16–19 substep cap 4 + wrapper dt 1/60 | spiral-of-death contribution removed | **MP-04/05:** per-machine discard diverges mixed peers |
| 20–22 divisor forced 60 | heavy mode 1 substep/call @60 Hz | **MP-02/05:** biggest single-hunk pose-error contributor vs stock peers |
| 23+24 solver cap 7 (ctor + clamp) | ~half solver work when iteration-bound | Load-dependent effective iterations → drift-then-snap vs stock (`plan_spacefix.md`'s "5" is stale) |
| 51–53 `phys_scan_*` | early-out + div→mask in physics ring scan | Correct iff cap is pow2 (likely); nonzero conditional risk (MP-05) |
| `tile_ensure_dedup_*` (×6, **disabled**) | attic F1 dedup scan trampoline+caves | Shares cave gaps with disabled integrate-skip hunks — never enable both; undocumented in README yet; attic §5 tests gate enabling (MP-25) |
| 25–30, `sync_skip_act3` | sleeping-skip, fast sleep, CCD buffer, act3 sync-skip | **Disabled** — broke spawning/froze bodies; do not attribute current MP lag to these unless `--only` was used (`patches/README.md:339-431`) |

**Almost no hunk touches the netcode proper:** the wire serializers,
the peer tick, and the dispatchers are untouched; the one exception is
the new disabled `tile_ensure_dedup_*` set against the tile pass
(attic F1 — see table). Attic F2–F6 and §4/§6/§8 above are entirely
unpatched territory.

**Mixed-version rule (plan-derived, highest-value process fix):** until
MP-02/04 land in source, MP with physics hunks active should be treated
as same-build-only. The handshake already carries a compat int and a
DLC mask; adding a sim-profile bit there (MP-05) is a small, contained
change that converts silent divergence into an explicit join decision.

---

## 10. Open questions and superseded claims (do not reintroduce)

**Open (block specific fixes):**
1. Attic §8 items: `entry+0x178` reader/eraser decode conflict (MP-25);
   `entry+0x38` has no static writer; phase-1 pair-tree erase lifecycle;
   `tile_type` (`holder+0xc8==0` on arctic purchasables) consumption;
   tiledef mutation sites (gates attic F2); phase-1 gate-byte semantics.
2. `api+0x1f8` kick-ring reader (MP-50; update 2026-12-11: two more
   *producer* sites in drain fn `0x1408b3160` @`0x1408b3253`/
   `0x1408b36cd` append peer-id u16s from `[peer+0x178]` — reader still
   unfound); texture slot-1 call frequency
   (MP-49); wrapper `+0x04` pollution reachability (MP-37); queued_total
   stats-add repetition while over threshold (MP-36).
3. The `sim+0x64d0/+0x30` physics-event drain site (979 `call *0x8`
   sites, not isolated) — deferred-effect records are enqueued
   unvalidated (`event_set_activate` lane) but their drain semantics are
   unproven; do not claim the `0x92` lane's effect beyond the walked
   slot1 body.
4. No dynamic confirmation exists for F-P1/F-P12/F-P14/F-P15/F-P16/
   F-P24-26, ticket/peer-cap, or any §8 item. "No check in code" is
   proven; "remotely exploitable at rate X" is not.

**Withdrawn/superseded — explicitly do not put these in a fix:**
- F-P19 32-bit delta `pos`-wrap memory corruption — **refuted**
  (bounds check precedes dispatch; invariant `pos<=out_len`)
  (`findings/PROGRESS-F.md:568`). The valid delta bugs are MP-08's.
- F-P27 nested-alloc overflow (types 31/51/59 etc.) — **retracted**
  (distinct smaller bodies fit) (`findings/PROGRESS-F.md:3839-3864`).
- Apply4 countdown `idiv #DE` crash — **retracted** (constants give
  divisor 368, no wire writer) (`findings/PROGRESS-F.md:1717-1743`).
- Env `+0x28` / peer `+0x138` as peer-controlled int32 — **withdrawn**
  (Steam poll-identity value) (`findings/PROGRESS-F.md:2962-2968`).
- s2c `0x94` forged-count client crash — **withdrawn** (benign compare;
  host-side cost only, MP-56) (`findings/PROGRESS-F.md:2294`).
- Sweep-envelope orphan/leak — **refuted** (flush-before-remint; events
  survive) (`findings/PROGRESS-F.md:3483-3489`).
- `0x66` particle unbounded alloc — **refuted** (bounded ~31 records,
  velocity skip) (`findings/PROGRESS-F.md:2415-2445`).
- Tick-epoch (`game+0xccf7c`) mismatch desync — **closed negative**
  (exactly 2 sites; nothing reads it to offset ticks)
  (`findings/PROGRESS-F.md:703`; `findings/PROGRESS-A.md:1556-1559`).
- A-P16 "serializer barrier blocks indefinitely" — **overstated**
  (defers, doesn't spin; MP-23).
- A-P41 as a live race — **downgraded** to defensive hardening (§9).
- Packet logger write path — **closed negative:** slots 2–4 of
  `c_network_packet_logger` are generic UI widget-container methods;
  zero refs to the store offsets; no packet-log write path exists.
  The embedded-instance sized-delete concern is also closed safe
  (`findings/PROGRESS-F.md:804-810`).
- Poll-identity `al==1 / *out==0` — **benign at both callers** (client
  ignores `*out`; server stamps 0 as last-seen). No fix
  (`findings/PROGRESS-F.md:704`).
- Emote index — **closed:** host relays verbatim, client table-selects
  with a default clamp (`idx>8` arm); worst case is a wrong emote on the
  sender's own record, no OOB (`findings/PROGRESS-F.md:1411-1416`).
- Mod-download "sender is client" (K session-4) — **superseded**
  (terminator is s2c `downloads_complete`; sender is host-side)
  (`findings/PROGRESS-K.md:1198-1204`).
- Global ticket removal (`param_5=0`) as join fix — **restricted**
  (listen-host only; dedicated rejects with reason 9, MP-44).

---

## 11. Verification harness (one setup settles most of the above)

Every worker lane converged on the same missing piece: a single
Wine + crafted-envelope harness. Build it once; it discriminates
nearly every MP item above. Minimum matrix:

1. **Stock vs patched, host + 2 clients:** identical scripted flight/
   drive; log per-vehicle `[body]` transforms host-side vs client-side
   at 1 Hz. Settles MP-02/04/05 (divergence growth patched-vs-stock and
   patched-vs-patched) and `plan_spacefix.md` Phase 0 (seat detach delta
   vs vehicle speed, stationary pose-7 space seat control).
2. **Corruption set:** truncated `0x82/0x83`, `0x2e` (bad literal run),
   `0x2f` (short blob / NaN lane), string16 oversize, outer type15 from
   a non-admin, chunk 1-of-3 drop. Expected-current: zeroed history
   write, cache wipe, misalignment cascade, whole-dump stall, message
   loss until next seq-0. Expected-after-fix: packet dropped + logged,
   state intact, full-sync republish (MP-01/07/08/09/26/35).
3. **Spam set (measure host tick ms + queued_total + heap):** type15
   repeat, `0x29` poll loop, `0x5f/0x60` spawn loop, voice frames at
   >0x5000 decompressed size, wire14 repeats (heap growth ⇒ F-P15),
   negative-qty wire14 (balance), non-admin `0x23/0x24/0x26` + template
   104/105/huge, `0x47` ban + rejoin attempt. Settles §8 rates and
   MP-50 (kick actually disconnects?).
4. **Join set:** time-to-loaded distribution (ticket 5 s?), peer cap
   after join→host and tile-editor host (MP-45), duplicate `set_loaded`
   then disconnect (MP-13 crash check), mod-set hash equality
   host-vs-client after a CRLF-containing binary mod (MP-15).
5. **Loiter counters:** attic §5 test 3 verbatim (entry+0x58 count,
   ensure hit rate, phase-3 serializes/s, tag-0x47 activations/s,
   instantiate-all calls) at Tajin vs a mainland control island —
   settles MP-25 priorities and whether F2/F3 are needed after F1.
6. **Profiler samples:** 30 s host-tick sample during (a) final
   approach, (b) 30-peer transform-relay firing steps, (c) save with
   many vehicles/explosions. Settles MP-32/34/40/41/42 and the
   MP-05-instrumented queue behaviour.

Acceptance for the plan as a whole: in (1) patched-vs-patched and
stock-vs-stock transform deltas stay bounded (no secular drift);
corruption set produces drops+logs, never silent state change;
spam set shows bounded host tick time and heap; join p50 drops by the
ticket-poll amount on clients that currently burn 5 s.

---

## 12. Landing order

**Phase 0 — measure (no patches):** §11 items 1–2 + attic §5 test 3.
Decide the patched-vs-stock divergence budget (MP-05) before anything
physics-shaped.

**Phase 1 — receiver-local, low-risk byte patches** (patcher-style,
relocated + fingerprint-verified; none changes wire format):
MP-11 (sea-floor copy), MP-16 (lookup-level template guard, gateobj
null guard, remote-lane null tests), MP-13 (set_loaded presence scan),
MP-45 (cap clamp at accept), MP-10 (decompress cap + null checks +
produced-length), MP-08 (delta status check — may need a cave if the
guard doesn't encode), MP-21 (voice retry bound/grow), MP-54's `0x39`
stamp, MP-53 finite-validation insertions where a `test`+branch fits,
MP-58 F-P15 proper destroy at the `ce338` site, MP-58 F-P16 qty reject.

**Phase 2 — stream-layer correctness (still receiver-local):** MP-09
error flag across `0x140228c00`/`0x140234dd0`/`0x14023cc80` + string16
+ shared codecs (19 types); MP-07 history-write abort + lookup linear
fallback; MP-35 reassembly adopt-on-empty + alloc null-check +
counters; MP-37 single-clock liveness. Needs crafted-packet regression
tests from §11.2 before shipping (stricter rejection is the point).

**Phase 3 — host tick relief:** MP-26 time-sliced mod dump + blob
cache, MP-24 time-based budgets, MP-25 attic F1→F4, MP-23 serializer
trims, MP-28/29/30 lock narrowing (after their dynamic readouts),
MP-19/20 deadlines, MP-22 sleep-not-spin, MP-43 producer reuse,
MP-38/39 queue/index work, MP-44 ticket pump.

**Phase 4 — determinism + resync (source-level, protocol-touching):**
MP-02 host-authoritative dt + handshake sim-profile (MP-05),
MP-03 exactly-once task consumption, MP-04 uniform substep policy,
MP-01 full-sync request/republish, MP-06 authoritative seat detach
(`plan_spacefix.md` Phase 1). Mixed-version fallback rules required for
each wire-visible change.

**Phase 5 — hardening:** MP-51/52/55/56/57 rate/ownership limits with
the §8 carve-outs, MP-14 vehicle-load queueing, MP-48 save-gate fixes,
MP-46 key-wrap skip, MP-12 flag lifecycle, MP-50 if confirmed.

**Phase 6 — scaling polish (measure-gated):** MP-31/32/33/34/40/41/42,
attic F5, MP-49 texture/menu budgets.

---

## 13. Additional optimizations (added 2026-12-10 follow-up)

*MP-60+ are mostly plan-derived extensions/sharpenings of MP-01…59 rather
than new defects. None is patcher-ready by default; effort/protocol notes
are per item and summarised in §13.3.*

### 13.1 Formation flying: delay-specific items

#### MP-60 Adaptive peer-transform relay period (replaces fixed every-10th-step)
- **Mechanism:** peer-transform (`0xb`) and anim-state (`0xc`) relay legs
  fire every 10th fixed-step at the `ce574` counter default of 10
  (~6 Hz at 60 Hz; net-stats every 16th) (`findings/PROGRESS-F.md:2562,2569`).
  At aircraft speeds that is metres between remote updates.
- **Change:** choose the period per subject by distance/velocity —
  near/fast subjects every 2–3 steps, far/static every 10–20. The counter
  exists; lowering it globally would worsen MP-41's O(P²) cost, so
  prioritisation is the point. Also use the measured tick interval
  (`ce3b0` estimator) instead of assuming 60 Hz when reasoning about rates.

#### MP-61 Snapshot interpolation buffer for remote motion (new subsystem, local)
- **Mechanism:** no network snapshot/interpolation buffer was found in any
  lane; the only interpolation is Bullet's local substep remainder
  (`findings/PROGRESS-B.md:374`), which does not smooth network jitter.
- **Change:** render *remote* vehicles/peers from snapshots delayed
  ~100–150 ms (slerp attitude), adapting the delay to measured jitter.
  Own vehicle/character must **not** take this path — pilots need
  responsiveness, observers need smoothness. Gating investigation: the
  consumer(s) of the `0x82/0x83` history rings (`+0x318/+0x328`) were not
  located by the findings, so the insertion point needs a walk first.

#### MP-62 Velocity-augmented motion sync for turns
- **Mechanism:** `0x82/0x83` payloads carry a transform24 plus a 16-byte
  block whose velocity content is unproven (`findings/PROGRESS-F.md:1121,1124`).
  Position-only extrapolation overshoots in constant-rate turns — exactly
  formation flying.
- **Change:** verify, and if absent add, linear + angular velocity (and
  packet dt) to motion sync; receiver interpolates Hermite-style or dead-
  reckons with constant turn rate between updates. Protocol-visible:
  serializer/maker/history-element change, version-gated.

#### MP-63 Atomic tick-stamped input snapshots (sharpens MP-51's input item)
- **Mechanism:** controls travel as separate split packets
  (`0x64` buttons / `0x65` axis per-set-bit allocs / `0x66` move, plus full
  `set_input` wire 1), produced from dirty flags in the fixed-step
  outgoing build and relayed verbatim per recipient
  (`findings/PROGRESS-F.md:1514-1521,2123`).
- **Change:** one atomic full-input snapshot per tick with a sequence
  stamp; receiver applies whole and drops stale sequences; batch axis
  bits into the single packet. Optional host-side 1-tick input alignment
  (apply all pilots' inputs on the same tick) trades a fixed ~16 ms for
  lower variance — playtest-gated, per MP-09's input caveat.

#### MP-64 Tick-driver backlog cap (2 steps) is a separate ceiling from MP-24
- **Mechanism:** the online tick driver computes interval `1000/ce3e0`
  with **backlog cap 2 steps** (`ce488`) around the fixed-step call
  (`findings/PROGRESS-F.md:3484`) — under load the sim slows (`slow-mo`)
  instead of catching up, so remote aircraft arrive in bursts.
- **Change:** raise/time-base the backlog budget together with MP-24's
  dispatch budget; measure step demand first. Behaviour decision needed:
  catch-up cost vs permanent slow-motion under sustained overload.

#### MP-65 Separate lanes for motion/input vs bulk state
- **Mechanism:** everything rides the channel-0 outer envelope, serialized
  whole-ring per flush (MP-40); small motion updates queue behind large
  vehicle/tile blobs (head-of-line blocking).
- **Change:** motion/input on a sequenced, drop-stale lane (channels exist;
  prio 8 vs reliable prio 9 shape already in the chunker,
  `findings/PROGRESS-F.md:100,627`); bulk serializes stay reliable.
  Possibly no wire-format change — lane assignment only. Also coalesce
  non-urgent flushes on a short timer instead of flushing per call site.

#### MP-66 Own-vehicle prediction with smoothed reconciliation
- **Mechanism:** the pilot's view is host-simulated: input → host tick →
  physics → sync back, with host corrections applied as snaps (seat case
  MP-06 is the character instance of the same shape).
- **Change:** client dead-reckons its own vehicle between authoritative
  corrections (last velocity/angular velocity), blends corrections over
  several ticks under an error threshold instead of snapping, and only
  hard-resyncs on large error. *Plan-derived; needs the §11 formation
  harness to tune thresholds — too-aggressive smoothing causes rubber-band
  oscillation.*

### 13.2 General optimizations beyond defect fixes

#### MP-67 Interest management / relevance-based update rates
- Nothing in the findings shows distance/relevance culling in vehicle or
  creature sync (tile streaming's ±2-cell box is the exception). Serializer
  and broadcast exchange walk all containers per peer.
- **Change:** per-peer relevance by distance, relative velocity, and
  activity: full rate near/fast, reduced rate mid, heartbeat-only for
  static/distant. Largest single bandwidth+CPU lever for big worlds;
  multiplies MP-41/43 savings. *Plan-derived.*

#### MP-68 Acked delta baselines + periodic keyframes (protocol)
- Deltas diff against the previous blob regardless of receipt (MP-08).
- **Change:** host tracks last-acked baseline per (peer, vehicle); deltas
  reference acked state; periodic keyframes bound loss recovery time.
  Turns packet loss into a slightly larger next packet instead of
  persistent desync. Needs an ack leg (new subtype or the existing
  control-channel mark lane) — version-gated.

#### MP-69 Quantized transform encoding (protocol)
- Byte-wise RLE over double-heavy state blobs is a poor fit: most bytes
  churn every tick in steady flight.
- **Change:** anchor-relative positions at ~cm precision, quaternion
  smallest-three, half-float velocities, then delta/RLE on top. Shrinks
  per-tick state before compression. Version-gated; precision must be
  validated against formation-flight tolerances (MP-61/62).

#### MP-70 Two-speed compression (measure first)
- One zlib-style compressor serves per-tick blobs and one-time loads.
- **Change:** fast/low-ratio for per-tick motion, high-ratio for
  spawn/load/mod payloads — only if profiling shows compress CPU is
  material against the bandwidth saved.

#### MP-71 Sleeping-vehicle tick skipping + component LOD (measure-gated)
- Every vehicle pays threaded tick submission + slot-107 component tick
  per pass (MP-28/31/32). Parked/sleeping vehicles could skip
  water/terrain/wheel/Lua legs and wake on interaction; distant vehicles
  could tick cosmetic components (particles, water) at lower rate.
  Precedent caution: the disabled integrate-skip hunks measured no gain
  in a parked scene — size per scene type dynamically first.

#### MP-72 Worker pool for compression/serialization
- Compression and per-peer serialization run on the host tick thread.
- **Change:** offload to a small pool (extend the existing per-vehicle
  task system), preserving deterministic apply order. Source-level change;
  not a byte patch.

#### MP-73 Network event-object pooling (measure-gated)
- Per-event allocs occur at every fan-out site (MP-39/40/43/51/58).
  A slab allocator for common sizes (0x18–0x118) cuts allocator churn and
  lock contention on the tick thread *if* profiling shows alloc pressure.

#### MP-74 Adaptive quality governor (instead of hard caps)
- Overload handling today is cliffs: substep discard (MP-04), 2-step
  backlog (MP-64), 10-event dispatch (MP-24).
- **Change:** a governor driven by the existing tick-time estimator sheds
  optional work first — far-peer relay rates (MP-60), Lua budgets, particle/
  water detail, tile-serialize bursts — before touching physics timing.
  Policy is host-local; no wire change.

#### MP-75 Velocity-biased tile prefetch (extends MP-25)
- The ensure box is a symmetric ±2 cells. Biasing it along velocity
  prefetches the tiles a fast aircraft is about to enter, reducing
  arrival pop-in stalls. Interacts with attic F1/F3 — land after MP-25.

#### MP-76 Copy-on-write async autosave, dirty-only serialization
- Snapshot blobs are built on the calling thread (MP-19); every vehicle
  is reset/serialized on save (MP-23).
- **Change:** COW snapshot at save request (tick thread), serialize dirty
  vehicles only on the save thread. Removes most save hitches in large
  worlds; host-local, no wire change.

#### MP-77 Parallel, resumable mod transfer (extends MP-26)
- File-by-file synchronous dump/decompress/write.
- **Change:** parallel file processing, per-file ack, resume incomplete
  files on rejoin instead of restarting the whole set.

#### MP-78 Operational/config tuning (no code)
- `server64.exe` config already exposes `max_players` (default 32 —
  relay cost is O(P²), so this is a bandwidth knob), `cleanup_vehicle`,
  `despawn_on_leave`, `autosave_server`, and `physics_timestep`
  (`findings/PROGRESS-A.md:1153`).
- **Change:** document sane values for large servers (lower player cap,
  cleanup despawn on) alongside MP-45's cap fixes. Note MP-02: verify
  whether the server64 `physics_timestep` reader actually drives the
  divisor there before relying on it.

#### MP-79 Diagnostics for tuning (enablement, not a fix)
- The packet-logger class has no located write path (§10), and net-stats
  counters are gauges/UI-only. MP-35/36 counters help, but tuning MP-60/
  67/74 needs per-peer update-age, queue-total, and host-tick-ms surfaces.
  **Change:** expose existing counters (queued totals, drop branches,
  tick estimator) in the network UI/log. Cheap; do before Phase 6 tuning.

### 13.3 Rewrite assessment — how much of the stack would this touch?

**No wholesale rewrite is required.** The envelope/dispatcher/transport
architecture, delta+full-sync vehicle replication, Steam chunking layer,
and host-tick structure can all stay. The items fall into three tiers:

| Tier | Items | What changes |
|---|---|---|
| **Local policy only** (no wire format change) | MP-60 (period choice), MP-64 (backlog budget), MP-65 lane assignment + flush coalescing, MP-71 (skip/LOD tick legs), MP-74 (governor policy), MP-75 (prefetch bias), MP-76 (save threading), MP-78 (config) | Producer/consumer policy inside existing functions. Mostly source-level edits; a few are constant/counter changes. |
| **New local subsystem** (no wire change, but real new code) | MP-61 (snapshot interpolation buffer), MP-66 (own-vehicle prediction/reconciliation), MP-72 (worker pool), MP-73 (pooling) | New client/host components beside the existing apply paths. MP-61's insertion point is gated on locating the history-ring consumer (§10). |
| **Protocol-visible** (version-gated, both builds) | MP-62 (velocity lanes in `0x82/0x83`), MP-63 (atomic stamped input — or reuse full `set_input` wire 1 unchanged), MP-68 (ack leg + baseline tracking), MP-69 (quantized encoding) | Serializer/maker/dispatcher changes on both ends. Mixed-version fallback required, same rule as MP-05. |

The genuinely large items are MP-61, MP-67 (interest management inside the
serializer/producers), and MP-68 — each is a subsystem, not a stack
replacement. For this repo's byte-patcher workflow, Tier-1 items are the
only ones realistically patchable as hunks; Tiers 2–3 presuppose the
source reconstruction the project tracks long-term (`GOAL.md`). Sequencing
advice unchanged: Phase 0 measurement (§11) first — MP-60's period,
MP-67's radii, and MP-61's buffer delay all need the formation-flight
harness numbers before values can be chosen responsibly.

---

## Appendix A — Finding-number index (disposition in this plan)

**Worker F:** F-P1 debug-spawn gate → MP-59. F-P2 silent short-read →
MP-09 (+MP-07/08/10 extensions). F-P3 peer-tick perf → MP-38. F-P4
registry strings → noted, startup-only, skip. F-P5 queue ticket → MP-39.
F-P6 stats mutexes (6 separate lock acquisitions per UI update; bytes
arriving between read and reset are zeroed uncharted — counter loss) →
low, fold into MP-38 polish. F-P7 div-per-push →
MP-38 (mask/incremental). F-P8 producer allocs → MP-43. F-P9 creative-
settings accessor ×33/peer → hoist getter (trivial, add to Phase 3).
F-P10 tick-estimator O(n²) → MP-24. F-P11 peer `+0xa2` lifecycle →
MP-12. F-P12 template bounds → patched (§9) + MP-16. F-P13 wire15
recompress → MP-26. (Label collision: a second "F-P13" at 01:45 covers
dropped `set_controlling_peer` seg0 type 4 — payload-less, dropped at
drain `0x1408528b3`; remove client send if obsolete. Refer to them as
01:10-F-P13 vs 01:45-F-P13, `findings/PROGRESS-F.md:414,462`.) F-P14 wire16 relpath (join-helper escape) →
verify with MP-15 harness leg; A-side verdict: traversal guards
coherent, residual is the `mod.xml`-contains ring pollution (A-P50,
low). F-P15 → MP-58. F-P16 → MP-58. F-P17 (price-loop companion) →
folded into MP-58. F-P18 → MP-10. F-P19 → **withdrawn** (§10), valid
remainder in MP-08. F-P20 → MP-08/10. F-P21/F-P22/F-P23 → MP-38.
F-P24/F-P25/F-P26 → MP-57 (+MP-21 receiver half). F-P27 → **retracted**.

**Worker A:** P1/P6/P37 → MP-47. P2 → MP-48. P3 → MP-14. P16/P17/P20/
P22 → MP-23. P24/P25 → MP-48. P33 (=F-P1 family incl. purchase
`0x19/1a`) → MP-59/51. P35+P38 → MP-45. P41 → patched (§9). P42 →
MP-38. P46 → patched (FP12) + MP-16. P48/P49 → MP-26. P50 → low,
with MP-15. P51 → MP-10. P52 → MP-19/20. P57 → MP-21. P59-key → MP-46.
P63b → MP-13. Ticket/peer-limit items → MP-44/45.

**Workers B/G/I/J/K/E:** B divisor/`0x39`/substep → MP-02/03/04;
B profiler → patched; B traversal ctx → MP-34; B wheel → MP-32.
G hooks → patched/MP-17; G memory/GC → MP-18; G http pool → MP-33;
G onTick → MP-31. I spin/`ce3e0` → MP-22; I drain mutex → MP-38;
I heightfield/gateobj/register-walk → MP-29/30/16; I FS gate
(per-owner, qualified) → shorten gate to mount-table mutation
(Phase 6). J gateobj → MP-16/30. K text-mode → MP-15; K join snapshot
→ MP-27; K menu/texture → MP-49. E tile → MP-25 (+attic plan);
E sea-floor → MP-11; E wire-72 → MP-25.

## Appendix B — Already-patched summary (see §9 for caveats)

Active MP-relevant hunks: `p41_host/client_null_guard`,
`fp12_template_trampoline/cave`, `hook_abort_component/playlist` +
`hook_limit_*_30s`, `argqueue_min_capacity`, `tier1_on*` ×5,
`bullet_profiler_*_off`, `substep_cap_*` ×3, `wrapper_fixed_dt_60hz`,
`divisor_*_60` ×3, `solver_iterations_*7` ×2, `phys_scan_*` ×3.
Disabled (do not enable, do not blame): `integrate_skip_sleeping_*`,
`sleep_timer_025`, `manifold_buffer_keep_*`, `sync_skip_act3`,
`disclaimer_redirect_footer/warning`, and `tile_ensure_dedup_*`
(attic F1 — cave gaps shared with integrate-skip, mutually exclusive).
Everything else in §3–§8 of this plan is unpatched.

---

## 14. Implementation status (2026-12-10 addendum)

Implemented as patcher hunks in `patches/hunks/08-multiplayer-fixes.json`
(411 hunks / 63 features; 280 active, 131 disabled), relocated to the
installed `ef7b6b1e…` build and verified byte-exact with apply→revert
round-trip (SHA-256 with only this file's active hunks applied to the
pristine build:
`95e82d31f0b4633f929dcf9a1ccc24e4b25f98181b08616f9293497866ead812`;
with the full default set across all files — 333 active hunks —
`daf3a89aab2f76ac9fa948fce13855f42b946b680bb2dbbe6c3ccdf5026fb990`).
**Superseded 2026-12-11 (later same day):** file grew to 413 hunks
(attic F2hit-clear pair) and the five MP-55 gate features (30 hunks)
were enabled after the singleton+0x32 semantics were walked
(config `settings_menu_lock`, default unlocked — see the correction
paragraph below). Current: 310 active in this file (103 disabled);
all-files default 363 active → SHA-256
`2e707c093d7d13f7187a4fd72e768250c28c3e8ed0892b97660b28a07e7d5690`
(file-only: `1d563052bdccc9fbe429c3cafa22b918a50126f99d3cdd79da9d13178b43fbba`;
superseding the same-day MP-55-only hashes `ecfade0c…`/`09261f51…`
after the MP-02 cave relocations below),
recomputed from the pristine backup with exact revert.

**Correction (2026-12-11):** the counts above supersede the original
addendum's "282 active, 129 disabled" and its fully-patched hash
`7ccb478932eb28ea0f22ab248b5ebbc19e6feb37757e64c6e2026cceae9d6790`.
The delta is exactly the MP-15 pair (`mp15_mod_recv_binary_mode` +
`mp15_mod_send_binary_mode`), disabled after the live bisect showed a
startup crash (`invalid_crt_parameter` in the `_fsopen` path — see
`patches/README.md` MP-15 row). `7ccb4789…` was the all-files default
apply (335 hunks) with MP-15 still active; it is no longer reachable
by default. All hashes above were recomputed 2026-12-11 from a copy
of the pristine `ef7b6b1e…` backup; revert restores `ef7b6b1e…`
exactly. Note the live Steam exe currently carries texture-only
diffs vs that backup (193 bytes, outside every hunk), so its hash
(`31dbc93f…`, 2026-12-11) matches neither patched hash — the patcher
hash guard correctly refuses it without `--allow-unknown-hash`.
Per-item detail is in `patches/README.md` ("Multiplayer plan
implementation"). Summary by landing phase:

- **Phase 1 (receiver-local):** MP-11, MP-16 (all three lanes), MP-13,
  MP-45 (clamps), MP-08, MP-54 (`0x39` stamp + `0x38` clamp), MP-53
  (6 lanes), MP-58 (F-P16 ×2; F-P15 destroy encoded disabled).
  MP-10 needed **no patch** (caps already present in this build).
  MP-21 needed **no patch** (receiver rewritten to single-shot Opus).
- **Phase 2 (stream layer):** MP-09 subset (count-zero ×2, string16
  skip + stale-byte; full error flag documented not patcher-feasible),
  MP-07 lookup fallback (**disabled**), MP-35 adopt-on-empty, MP-37
  state-3 guard (the ns/ms mixing premise is refuted; the naive
  stamp-NOP is unsafe and must not be applied).
- **Phase 3 (host tick):** MP-19 deadlines, MP-20 deadlines (2 sites),
  MP-22 sleep+clamp, MP-24 cap 40, MP-28a ring retention, MP-33 pool
  cap, MP-36 queue cap 64 MiB, MP-44 (previously shipped). MP-26
  slicing infeasible (no resume state); lock+admin gate at the drain
  head encoded **disabled** 2026-12-11 (peer admin byte walked:
  `r13+0x19a`, deny leg `0x1408b3d52`; pending runtime join test);
  MP-23 barrier counter not
  encoded (storage VA unverified); MP-25 attic F2/F3/F4 encoded
  **disabled** pending §5 counters, F1 refuted (see attic addendum).
- **Phase 4 (determinism/resync):** MP-02 validated persist (active;
  stock already copies gate→task, caveat in README), MP-03 set-async
  (active), MP-04 phase reset (**disabled**, needs runtime A/B),
  MP-01 clear-on-consume subset (active; full resync is protocol
  work), MP-05 sim-profile bit (**disabled** hard gate), MP-06 no
  patch (protocol; grace blocked on spare-slot census).
- **Phase 5 (hardening):** MP-59 remaining gates (0x22/0x26 + ban
  immunity; 0x23/0x24 already gated installed — do not loosen),
  MP-54 stamps/clamp, MP-56 meteor clamp, MP-57 host cap (**disabled**;
  client half already mitigated), MP-46 key scan, MP-48 gate.
  MP-55 gates encoded **disabled** pending singleton+0x32 writer
  semantics — **resolved 2026-12-11: byte = config
  `settings_menu_lock` (default 0; writers walked: config loader
  @`0x140610e35`, toggle fn `0x1407fd7d0`, host→client sync
  @`0x1408c4e30`); stock pair replicated verbatim, gates enabled**.
  MP-51/52 rate/count caps need per-peer state (source);
  MP-14 unsafe to patch (documented); MP-50 no reader found.
- **Phase 6 / §13:** MP-39 mask cave (**disabled** optional),
  MP-64 backlog (**disabled**). MP-60/61/62/63/65–77/79 documented
  per §13.3 tiers. MP-32/34/40/41/42 remain measure-gated;
  MP-38 div masks deliberately not shipped.

Corrections to this plan established against the installed build:
MP-02 (setting reaches task divisor in stock; **2026-12-11 crash fix:
caves 2/3/4 relocated — original gaps overlapped live function entries
by 1–2 bytes, cave_4 corrupting a vtable-slot-13 function and causing
an `EXCEPTION_BREAKPOINT` at world load; full-set entry audit now
clean**), MP-03 (toggle fn is
`0x1407f0e20`, not the s2c dispatcher), MP-10 (already capped),
MP-21 (no retry loop), MP-37 (single clock; stamp-NOP unsafe),
MP-40 (empty-skip already exists), MP-53 (stock validators are
NaN-only), MP-57 client half (already clamped), MP-59 (0x23/0x24/0x47
already peer-gated), MP-09 wire14 `+0x108` (is written; only
`+0x102..103` padding unwritten/unread). §11 harness remains the
acceptance gate for all disabled items and for MP-02/04/05 divergence.
