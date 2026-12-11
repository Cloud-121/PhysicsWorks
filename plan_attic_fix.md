# Arctic airport multiplayer lag — investigation and fix plan

**Date:** 2026-12-09
**Status:** read-only investigation. Nothing was patched or modified except this file.
**Symptom (as reported):** in multiplayer, flying from the main island to the
arctic, the game starts lagging badly as you get near the arctic airport and
keeps lagging the entire time, making landing very hard. Single-player is fine.

---

## 1. Executive summary

The "airport" is **Tajin Airstrip** — the runway of the purchasable island
tile `arctic_island_playerbase`
(`rom/data/tiles/arctic_island_playerbase.xml`, marker `tile_marker25`,
`marker_type="13"`, `string_data="Tajin Airstrip"`, line 786).

The lag is not the runway mesh or the lights. It is the **multiplayer
tile-streaming machinery** in `tile_world_broadcast_and_ensure_holders`
(old build `0x140589730`), which runs on the host serializer tick and the
fixed-step tick. That function has a concrete defect, proven from the
disassembly of the installed build:

> **The ensure-holder helper appends the holder pointer to the entry's
> active-holder ring (`entry+0x58`) and notifies every peer with an
> `add_tile` event on *every* call — including calls where the holder
> already exists and is already in the ring. There is no dedup.**

Phase 2 of the broadcast pass calls that helper **unconditionally for every
cell of a 5×5 grid box** (25 calls per burst, twice over — once per peer,
once per holder), and bursts re-fire every time the aircraft moves more
than 550 m from its cached grid cell. So while you fly the approach:

- `entry+0x58` accumulates duplicate pointers (25 per burst),
- every peer's outgoing queue gets an `add_tile` alloc per ensure call,
- the per-tick scans over `entry+0x58` (phase 1 unload scan, phase 2
  holder-presence scan) grow linearly with the accumulated duplicates —
  i.e. **the longer you loiter near the airport, the worse the tick gets,
  and it stays bad for as long as you are there**, which matches the report
  exactly ("lags the entire time", "really hard to land": you are slow and
  low, inside the hysteresis band, with a bloated ring being scanned every
  serializer tick).

Secondary contributors, in decreasing order:

1. **Phase 3 unconditional tiledef serialize.** Every registered
   `(peer, gx, gy)` triple that resolves to an active holder pays a 1 MiB
   aligned allocation, a full tile-definition exchange over all 17
   containers (`0x140570380`), two extra full copies of the blob, and a
   `tag 0x47` event — with **no sent/dirty check**. Triples are erased
   after sending, so a re-request re-pays the whole serialize. Tajin is
   the largest purchasable-island payload in the arctic (83 omni lights,
   21 meshes, 21 physics meshes, 45 logic nodes), so each cycle is most
   expensive exactly there.
2. **Client re-request legs.** The threaded holder processor
   (`0x140575680`) re-sends the c2s `update_tile_state` request every
   300 ticks while a holder sits in state 6, and its state-1 leg
   re-runs "instantiate all objects" (`0x140569fd0`) on every processor
   pass. If the airport holder does not settle into a steady state on
   the client, these legs keep the round-trip (and the host serialize
   bill) alive indefinitely.
3. **Burst triggers are flight-shaped.** Phase-2 loops run when a peer's
   near-flag byte changes, its dirty byte is set, or it moves >550 m
   from its cached grid. A long fast approach generates burst after
   burst; spawning at a mainland base (inside the box, stationary)
   generates almost none — which is why this presents as an
   "arctic approach" problem rather than a general one.

Confidence: the duplicate-append defect and the unconditional serialize
are **proven from disassembly** (installed build, addresses in §7). The
exact holder state/gate that fails to settle at Tajin specifically
(entry-1 bounds/row-adjust, `tile_type` absence, tree mismatch) is
**not yet proven** — §5 is the discriminating test plan to run before
patching, and §6 gives fixes ordered so the first one is safe regardless
of which settle-gate turns out to be responsible.

---

## 2. How multiplayer tile streaming works (the round-trip)

Understanding the bug needs the whole loop. All of this is host-driven;
single-player never runs most of it.

```
HOST (listen-host or dedicated)                          CLIENT
-------------------------------                          ------
589730 phase2 (per peer elem, ±2 cells):
  probe entry+0x138 pair tree
  miss -> insert pair, reveal_tile (tag 0x49)  ------->
  ensure holder subtype1 (5794a0)  [BUG: see §3]
    create-or-lookup holder, append entry+0x58,
    add_tile (tag 0x45, purchased byte) ----------->  applier case 69:
                                                        ensure subtype4 holder
589730 phase1 (unload):                                   threaded processor
  no peer within ±3 cells / Y-window:                     state0+subtype4:
    subtype <- 0, remove_tile (tag 0x46) ------------>   alloc large tile 0x930
    erase from entry+0x58                                 + file-load task
                                                          task ready -> state5:
host applier case 0x28 (update_tile_state):               c2s update_tile_state
  589390: dedup-append (sender, gx, gy)                   (type 0x28, gx, gy) -->
  to entry+0x178 ring
589730 phase3 (consume entry+0x178):
  holder state==1 && large!=0 ?
    alloc 1 MiB, serialize tiledef (570380)
    -> tag 0x47 update_tile_state (blob) ------------>  applier case 71:
    erase triple from entry+0x178                         activate subtype1
                                                          (570ba0 build patches)
```

Key pieces, with evidence:

- **589730 is called twice per tick in MP**: from the network serializer
  (`0x1407425a0`, call site `0x140746e6e`) and from `game_state_fixed_step`
  (`0x14086a4c0`, `0x14086ae9b`). Findings: `findings/PROGRESS-E.md`
  lines 24871–24907 (s133 decode).
- **Phase 1 (unload)** is gated on a caller-supplied frame byte
  (`[rbp+0x130]` in the callee frame; `0x1405897a4` in the old build).
  Per entry it walks the `entry+0x58` active-holder ring; if no owner
  element is within ±3 grid cells and inside the Y-window
  (`entry+0x38 + 8200.0`), it clears the holder's subtype
  (`[holder+4] = 0`), sends `remove_tile` (tag `0x46`) to every peer,
  and erases the holder from `entry+0x58`.
- **Phase 2 (ensure)** walks the owner ring (`owner+0x1c0`, elements with
  position doubles at `+0x40/+0x48/+0x50`, cached grid pair at
  `+0x270/+0x274`, near byte `+0x278`, dirty byte `+0x279`), filters
  `[elem+0x228]==2 && [elem+0x190]!=0`, quantizes to a grid cell, picks
  the tile entry by the row-adjust rule `gx*1000 > 156000.0f -> head+1`,
  and computes near/far Y-window flags against `entry+0x38 + 8000.0` /
  `+ 40000.0`. The ±2-cell loops only run when the near flag changed,
  the dirty byte is set, or the element moved >550 m from its cached
  grid (`550.0f` constant; verified in the installed build at
  `0x140c7a544`). On a pair-tree miss it inserts the pair into the
  `entry+0x138` tree and sends `reveal_tile` (tag `0x49`) to all peers.
  A second phase-2 loop repeats the same ±2 ensure box per holder in
  the world holder ring.
- **Registry (`entry+0x178`)**: the c2s `update_tile_state` request
  (type `0x28`, payload two int32: gx, gy) is applied by
  `tile_entry_register_grid_triple_178 0x140589390`: dedup-linear scan
  of 12-byte triples `(u16 key, gx, gy)`, append only on miss.
  (`findings/PROGRESS-F.md` line 1643; note F's "no reader found" is
  superseded — the reader is phase 3 below, which is also the eraser.)
- **Phase 3 (serialize-and-send)**: for each triple, resolve the owner
  element by the u16 key and the holder by grid lookup; gates are only
  `owner found`, `holder != NULL`, `[holder]==1` (state),
  `[holder+0x20]!=0` (large tile). Then, unconditionally:
  `_aligned_malloc(0x100000, 0x10)`, `570380` tiledef broadcast-exchange
  into the 1 MiB stream, exact-size alloc + `memcpy`, wrap in a
  `0x28`-byte tag-`0x47` event (`c_server_to_client_event_update_tile_state`,
  vt old `0x140b74b88`), payload reserve + second `memcpy`, push onto
  the owner's outgoing ring, erase the triple
  (shift-remove `0x1408b9bb0`-family). Out-of-bounds triples are erased
  without sending; triples whose holder is not yet state-1 are *kept*
  and retried next tick.
- **Client activation**: dispatcher case 71 → 
  `tile_entry_activate_holder_subtype1 0x14057abf0` (gates
  `state==5 && subtype!=1`), which calls
  `large_tile_build_patch_records 0x140570ba0` (two 1 MiB stream
  temporaries, `0x140570c70/7f` old), copies tiledef tail scalars
  (note: the known sea-floor `+0x28c -> +0xc4` omission, s13 — a desync,
  not this lag), copies type-5 markers, sets subtype 1, appends to
  `entry+0x58`.
- **Client request legs** (`pseudo_tile_holder_process_threaded
  0x140575680`, installed build `0x1405d4d30`):
  - state 5 + load task ready → destroy task, send **one**
    c2s `update_tile_state(gx, gy)` (installed build
    `0x1405d4e62`–`0x1405d4f27`; maker alloc `0x18`, tag `0x28` at `+8`,
    payload at `+0x10/+0x14`, push onto session outgoing ring
    `[arg]+0x340` via `0x140296750`);
  - state 6 with subtype ∉ {1, 6} → `[holder+8]++` every processor
    pass; at 300, reset and **re-send** the same request
    (`0x1405d4e40`–`0x1405d4e8a`);
  - state 1 → `tile_definition_instantiate_all_objects 0x140569fd0`
    plus the marker height scan `0x140575340` (which itself queues
    height events to **every** peer) — with no state store after the
    instantiate call in the threaded state-1 leg, so frequency depends
    entirely on how often the processor is driven for that holder
    (budget: `pseudo_tile_process_two_entries 0x1405891f0` walks 2 ring
    entries per call from `0x1405ebd20` / `0x14086a4c0` / `0x1407b9d2c`).

---

## 3. Root cause

### 3.1 Primary (proven): ensure-holder appends duplicates and re-notifies on hit

`tile_entry_ensure_holder_subtype1_and_notify 0x1405794a0`
(installed build `0x1405d8bb0`) does, in order:

1. bounds check vs entry `+0x28..+0x34`;
2. quadtree lookup (`0x1408e2770` family) for a holder at (gx, gy);
3. on miss: allocate holder (`0x140579670` → installed `0x1405d8d80`),
   insert into quadtree;
4. **common tail (hit *and* miss): append holder pointer to the
   `entry+0x58` ring, set `[holder+4] = 1`, loop over all owner/peer
   elements and queue an `add_tile` (tag `0x45`) event to each peer
   whose gate byte is clear** (`queue_event_tag69_add_tile 0x14022e240`,
   installed `0x14028dac0`; gate `[peer+0x198]==0` installed /
   `[peer+0xa0]==0` old).

There is **no presence scan of `entry+0x58`** in the helper. The only
presence scan is in the phase-2 caller (the `cl` found-flag over the
`entry+0x58` ring), and the loop-tail ensure call is reached on *every*
path — found, probe-hit, ensure-just-created — for every cell.

Consequences per burst (5×5 box, per peer loop + per holder loop):

- 25 ensure calls per peer-loop burst and up to 25 more per holder;
- each call on an existing holder appends another duplicate pointer to
  `entry+0x58` and allocates+queues one `add_tile` event per peer;
- `entry+0x58` is scanned (a) by phase 1 every gated pass — with a
  `divl` modulo per element per owner probe — and (b) by the phase-2
  presence scan, 25 times (once per cell) per burst. Both are
  `O(count × peers)` and `O(25 × count)` respectively, with integer
  divides in the inner loop — the worst possible shape for a tick
  budget, and it grows without bound while the player stays in range,
  because phase 1 only erases holders it *unloads* (no owner within
  ±3 cells), which never happens while you are sitting at the airport.

This also explains the *feel* of the bug: it does not hitch once on
arrival and recover; it gets steadily worse the longer you are near
the airport, and it is worst exactly during the slow, low final
approach/landing where you can least afford dropped ticks.

Note the contrast with the two neighbouring registries, which *do*
dedup: the triple registry `0x140589390` (scan-then-append) and the
committed-island register `0x1405776a0` (scan-then-append). The
`entry+0x58` append is the odd one out.

### 3.2 Secondary (proven): phase-3 serialize has no sent/dirty dedup

Phase 3 erases each triple after sending, so the *only* thing
preventing a re-serialize is the client not re-requesting. The client
re-request legs (§2) fire on every state-5 task-ready transition and
every 300 ticks in state 6. Each redeemed triple costs, on the host:
1 MiB aligned alloc/free, a full `570380` exchange (13 ring walks,
virtual exchange call per element — for Tajin that is 21 meshes +
21 physics meshes + 83 omni + 8 spot + 16 tube lights + 45 logic
nodes + markers/zones/interactables), an exact-size alloc + memcpy,
an event alloc + reserve + memcpy, and (if you are the listen-host
player) the matching deserialize + `570ba0` activate cost on your own
machine. It also puts a 50–200 KB reliable-channel blob on the wire
per cycle (sender chunks at ≤`0x7fc00` bytes, findings
`PROGRESS-A.md` line 877), so a cycle period of a few seconds is
enough to keep both CPU and bandwidth saturated.

### 3.3 Why the arctic approach, specifically

- **Burst economics.** Bursts fire on the >550 m stale-grid exit and
  on near-flag/dirty transitions. A 40 km approach at ~200 m/s
  generates a burst roughly every 3 s for three minutes; spawning at
  a mainland base generates essentially one. By the time you arrive,
  `entry+0x58` already carries on the order of 25 × (bursts) duplicates
  per entry, and every subsequent tick pays the scans.
- **Entry 1.** All arctic tiles live east of the `156000` row-adjust
  split, i.e. in the second `0x270` ring entry. Any entry-1-specific
  mismatch (bounds `+0x28..+0x34`, origin `+0x30/+0x34`, `entry+0x38`
  Y-offset, tree membership) between the placement-created holder and
  the ensure/lookup paths would make the airport holder the one that
  never settles — the §5 tests check this explicitly. (Mainland
  entry-0 islands are the control group.)
- **`tile_type` absence.** `arctic_island_playerbase.xml` (like
  `arctic_tile_12_oilrig.xml` and `arctic_tile_22.xml`) has
  `is_purchasable="true"` but **no `tile_type` attribute**, whereas
  mainland/arid purchasables carry `tile_type="1"/"2"`. Authored
  absence → tiledef `+0x280` = 0 → holder `+0xc8` = 0 after
  `0x140572640` (old `@0x1405727d5` copy) / `0x14057abf0`.
  Whether any gate keys on `+0xc8==0` to skip a settle step is an open
  question (§8) — listed because it is a clean arctic-only difference
  that a §5 comparison flight (arctic_tile_22 vs island_43) can
  confirm or kill in one run.
- **Payload size.** Tajin's tiledef is the biggest arctic purchasable
  (54 KB XML, 200 KB map geometry, 107 lights). Any per-cycle
  serialize cost peaks there.

### 3.4 What this is probably *not*

- **Lights/render halos** (107 lights, all `is_render_halo="true"`):
  would hurt in single-player too, and would not worsen with loiter
  time. Ruled out by the SP-vs-MP comparison in §5 (test 1) if SP is
  smooth at the same spot.
- **Creature spawn pass** (`0x1405887f0`): load-time only, gated by the
  heavy flag in scene build (s135). Wildlife tick
  (`0x14058caa0` via the playlist scan `0x140591820`) is per-tick but
  is not airport-specific and not MP-gated; §5 test 4 counts creatures
  near Tajin to close this out.
- **Heightfield/pseudo-tile streaming thread contention** (the shared
  fs gate, P-I15): affects tile *load* latency, is not
  serialize-shaped, and does not grow with loiter time.

---

## 4. Evidence map

All old-build addresses are from the analysed build
`d854d69835917fc5…` (findings in this repo). Installed-build addresses
were derived by structural matching (constant pools, `.pdata` sizes,
caller sites) against the pristine installed exe
(`ef7b6b1e688d13a0…`, the patcher's verified build); see §7.

| Piece | Old build | Installed build | Evidence |
|---|---|---|---|
| Broadcast+ensure pass | `0x140589730` | `0x1405e92a0` (6003 B) | `PROGRESS-E.md:24871`; consts 8000.0@`0x140c7a1f8`, 8200.0@`0x140c7a208`, 40000.0@`0x140c7a250`, 550.0f@`0x140c7a544`, 156000.0f@`0x140c7a6a8` |
| Callers | `0x1407425a0` @`…46e6e`, `0x14086a4c0` @`…6ae9b` | `0x1407a2520` @`0x1407a6f9a`, `0x1408cada0` @`0x1408cb75b` | E8 census, both builds |
| Ensure subtype1+notify | `0x1405794a0` | `0x1405d8bb0` | hit path falls into append+notify (installed `0x1405d8c94`→`0x1405d8caf`, append `0x1405d8cde`, notify loop `0x1405d8d10`) |
| add_tile maker (tag 0x45) | `0x14022e240` | `0x14028dac0` | vt old `0x140ba3640`; TD-verified |
| reveal_tile maker (tag 0x49) | (in `0x140575340` cluster) | `0x14028d3c0` | vt installed `0x140ba7f70` → TD `c_server_to_client_event_reveal_tile` |
| remove_tile (tag 0x46), inline phase-1 | alloc @`0x140589c3c` area | `0x1405e9799` (vt `0x140c26b18`) | TD-verified `...remove_tile` |
| Triple register | `0x140589390` | *relocate (TODO, §7)* | `PROGRESS-F.md:1643`; dedup scan 12 B triples |
| Phase-3 serialize | `0x140570380` @`0x14058abc8` | `0x1405cfa60` @`0x1405ea731` | 1 MiB alloc @installed `0x1405ea6dc`; erase triple @`0x1405ea8df` |
| Ring erase (+0x178 / +0x58) | `0x1408b9bb0` family | `0x14091aab0` / `0x14091af40` | shift-remove bodies, verified |
| Threaded holder processor | `0x140575680` | `0x1405d4d30` | c2s maker leg @installed `0x1405d4e62`, state-6 resend @`0x1405d4e40`, state-1 instantiate @`0x1405d4f5a` |
| Instantiate all objects | `0x140569fd0` | `0x1405c97b0` (call site) | 17-container slot-44 fan-out (`symbols.txt:4455`) |
| Activate subtype1 | `0x14057abf0` | *relocate (TODO, §7)* | gates state==5 (`PROGRESS-E.md:14` area) |
| Large-tile build patches | `0x140570ba0` | *relocate (TODO, §7)* | 1 MiB stream temps @old `0x140570c70/7f` |

REDA note: REA/Ghidra on the installed exe timed out on cold import
(330 s startup deadline) during this investigation; installed-build
addresses above come from local `objdump` + `.pdata` walks on the
pristine `.pre-patch.bak`, cross-checked against the findings'
constant pools and function sizes. Treat the two TODO relocations as
unverified until §8's relocation pass is done.

---

## 5. Verification plan (run these before patching anything)

Goal: prove which cycle is actually spinning at Tajin, and at what
rate. All tests are read-only observation (breakpoints/logs/profiler);
no binary changes.

**Test 1 — role matrix (localises the cost).**
Same flight, four configurations: (a) single-player, (b) listen-host
MP, (c) client of a dedicated `server64.exe`, (d) dedicated server +
client where the *other* player flies. Record tick time/FPS against
distance-to-airport.
- Lag only in (b) → host-side (phase 1/2 scans + phase-3 serialize).
- Lag in (b) and (c) → round-trip (serialize + activate).
- Lag in (d) on the observing player too → host serialize is visible
  session-wide (expected if the host tick stalls).

**Test 2 — comparison islands (localises entry-1 / tile_type).**
Identical approach procedure to: island_3 (mainland, `tile_type=1`),
`island_43_multiplayer_base` (purchasable, mainland), `arctic_tile_22`
(purchasable, no `tile_type`, entry 1), `arctic_island_oil_refinery`
(named, non-purchasable, entry 1). Lag only on entry-1 tiles → §3.3
entry-1 bullet. Lag only on no-`tile_type` tiles → §8 Q3. Lag on all
→ the duplicate-append defect alone is sufficient explanation.

**Test 3 — counters at Tajin (proves the cycle and its period).**
Breakpoint/log counts per second, stationary on the runway for 60 s
after landing:
1. ensure calls (`0x1405d8bb0` installed) and hit-vs-miss split;
2. `entry+0x58` ring count for the airport entry (watch
   `[entry+0x68]`), and duplicate-pointer census;
3. `add_tile` (tag 0x45) allocations on the host;
4. c2s `update_tile_state` sends (maker legs above) by direction;
5. phase-3 serializes (`0x1405cfa60` calls) and blob lengths;
6. tag-0x47 activations (`0x14057abf0` old) for the airport grid;
7. airport holder `[holder]` state / `[holder+4]` subtype transitions
   (log on write), `holder+0xc/+0x10` grid, `+0xbc/+0xc8/+0xcd`;
8. instantiate-all-objects calls (`0x140569fd0` old) for that holder.
Expected signatures: (2) grows monotonically → §3.1 confirmed;
(5)+(6) repeating at ~300-tick period → §3.2/state-6 leg; (8) per-tick
→ processor-frequency problem (§2, last bullet).

**Test 4 — static state dump.**
Entry ring: cap `[host+0x48]`, both entries' bounds `+0x28..+0x34`,
`entry+0x38`, `entry+0x178` count, `entry+0x138` tree membership for
the airport grid vs `entry+0x08` tree membership. This settles
§8 Q1/Q2 (entry-1 mismatch / tree mismatch) without any flight.

**Test 5 — profiler sample.**
Sample the host tick thread for 30 s during final approach. Expect
589730 phases + `570380` exchange + allocator time at the top; if
Bullet/rendering dominates instead, §3.4 needs revisiting.

---

## 6. Fix plan (ordered by risk)

All fixes are for the installed build (`ef7b6b1e…`), applied with the
repo patcher (`patches/apply_patch.py` style: structural relocation,
byte-pattern verification, backup + `--revert`). Do **not** port
old-build VAs directly — `patches/README.md` documents why. Each fix
is independently revertible; land F1 first, re-run §5 test 3, then
decide if F2/F3 are needed.

### F1 — dedup the `entry+0x58` append in ensure (primary fix)

- **Site:** `tile_entry_ensure_holder_subtype1_and_notify`
  (old `0x1405794a0`, installed `0x1405d8bb0`), common tail after the
  quadtree lookup (installed `0x1405d8caf` onward).
- **Change:** on the hit path, scan `entry+0x58` for the holder pointer
  first; append + `add_tile` notify **only if absent**. Always set
  `[holder+4]=1`. On the miss path, append+notify as today.
  Pseudocode:
  ```
  holder = lookup(entry, gx, gy)
  created = false
  if (!holder) { holder = alloc_insert(entry, gx, gy); created = true; }
  holder->subtype = 1;
  if (created || !ring_contains(entry->active58, holder)) {
      ring_push(entry->active58, holder);
      for (peer : peers) if (!peer->gate198) queue_add_tile(peer, gx, gy, holder->purchased_cd);
  }
  ```
- **Why safe:** phase 1's unload already erases from `entry+0x58` and
  clears subtype via the quadtree holder, so a later re-ensure finds
  the holder *absent* from the ring and re-appends — reload semantics
  preserved. The scan replaces an unconditional append+alloc-flood
  with an O(N) pointer scan that early-exits on first hit (in the
  steady state the holder was appended recently, so this is short).
  Optionally gate the scan behind the caller-supplied presence flag
  phase 2 already computes, but centralising in the helper is correct
  for all callers (sole callers are the phase-2 legs).
- **Risk:** low. Behaviour change is only the removal of duplicate
  ring entries and duplicate `add_tile` events. Watch for any consumer
  that counts `entry+0x58` entries expecting duplicates (none found;
  phase 1 treats entries independently and would unload a duplicated
  holder repeatedly — another symptom this fixes).
- **Verify:** §5 test 3 items 1–3 flat-line after landing; §5 test 2
  shows no pop-in regression at other islands.

### F2 — don't re-serialize an unchanged tiledef (phase-3 dedup)

- **Site:** phase 3 of `0x140589730` (installed `0x1405e92a0`,
  serialize leg `0x1405ea6c1`–`0x1405ea8df`).
- **Change (preferred):** stop erasing the triple on send. Mark it
  sent (the triple is 12 B `(u16, gx, gy)`; add a sent/set bit by
  widening the ring element in the same TU — internal-only layout,
  both writer `0x140589390` and reader phase 3 are in this binary),
  and erase only on phase-1 unload of that grid or holder removal.
  Gate phase 3 on `!sent`.
- **Change (alternative, if layout must not move):** keep a per-entry
  sent-set ring keyed by the same triple (same dedup idiom as
  `0x140589390`), checked before the 1 MiB alloc.
- **Why:** the tiledef payload does not mutate after activation
  (`570ba0`/`565420` shift runs once at build; purchase state travels
  in the tag-0x45 byte `holder+0xcd`, not the blob). Re-sends are
  therefore pure waste *unless* a runtime tiledef mutation site is
  found (§8 Q4) — if one exists, bump a per-holder dirty counter there
  and include it in the sent key instead.
- **Risk:** medium-low. Main risk is a missed mutation path serving
  stale tiles after an edit/purchase in MP. Mitigate with the dirty
  counter; test purchase + edit-vehicle flows in MP after applying.

### F3 — client request backoff + subtype guard

- **Site:** threaded processor (old `0x140575680`, installed
  `0x1405d4d30`): state-6 resend leg (`0x1405d4e40`) and state-5 leg
  (`0x1405d4e8f`).
- **Change:** (a) exponential backoff on the 300-tick resend
  (300 → 600 → 1200 … capped, reset on tag-0x47 receipt for that
  holder); (b) in the state-5 leg, skip the send if
  `[holder+4]==1` already (activated) — activation sets subtype via
  `0x14057abf0` without changing `[holder]` state, so double-sends
  after a late/duplicate tag-0x47 are currently possible.
- **Risk:** low. Worst case is slower first tile appearance after a
  genuinely failed load; cap the backoff at a few thousand ticks.

### F4 — phase-3 budget (tick-starvation guard)

- **Site:** phase 3 loop (installed `0x1405e92a0`, loop head
  `0x1405ea500`).
- **Change:** serialize at most N triples per call (start with N=2,
  mirroring the 2-entry budget ethos of `0x1405891f0`); leave the rest
  queued for the next tick. Combined with F2 this should rarely bind;
  it exists so a legitimate burst (25 new cells) cannot stall a tick.
- **Risk:** low. Tile appearance at spawn-in gets marginally lazier.

### F5 — buffer/copy trim in phase 3 (only if profiling still shows serialize cost)

- **Site:** same leg. Reuse a per-thread pooled 1 MiB buffer instead
  of `_aligned_malloc(0x100000)`+free per serialize; serialize
  directly into the event payload's reserved buffer to drop one of
  the two `memcpy`s (installed `0x1405ea7ba` exact-size copy and
  `0x1405ea85c` payload copy).
- **Risk:** low-medium (lifetime/aliasing audit needed). Defer unless
  §5 test 5 still flags the allocator.

### F6 — entry-1 settle fix (only if §5 tests 2/4 indict it)

- **Sites (candidates):** entry bounds/origin init in
  `build_tile_placement_table 0x14057da40` scatter legs for arctic
  tiles; the `+0x138` pair-tree probe/insert (`0x140946ab0` /
  `0x14091ab60` installed) vs the `entry+0x08` holder tree
  (`0x140942fc0` installed) lifecycle — specifically whether phase-1
  unload erases the pair from the `+0x138` tree (if it does not, a
  re-approach probe-hits and skips ensure while the holder is
  unloaded, which would *also* spin the client request legs).
- **Change:** fix the specific mismatch found; no speculative change
  here. This is deliberately last because F1+F2+F3 should make the
  loop harmless (bounded) even if a settle-gate mismatch remains —
  and §5 test 4 will name the exact field.

### Workarounds (no patch)

- Use a **dedicated `server64.exe`** instead of a listen-host: moves
  phase-3 serialize + host scans off the flying player's machine
  (client still pays activate costs; F1 helps both sides).
- Teleport/spawn a vehicle at Tajin instead of flying the last
  stretch: avoids accumulating bursts *en route* (does not fix the
  loiter-time growth once you are there).

---

## 7. Address relocation table (old → installed) and notes

Verified by `.pdata` size + constant pools + caller census on the
pristine installed exe (`ef7b6b1e688d13a0…`, 14,841,856 B). The
currently installed `stormworks64.exe` hash differs again
(`575b6573…`) because the repo patcher has been applied to it; all
installed-build VAs below are for the pristine build — re-verify
byte patterns against whatever build you patch.

| Old (d854…) | Installed (ef7b…) | Size check |
|---|---|---|
| `0x140589730` broadcast/ensure | `0x1405e92a0` | 5918 B → 6003 B |
| `0x1407425a0` serializer_b | `0x1407a2520` | call @`0x1407a6f9a` |
| `0x14086a4c0` fixed_step | `0x1408cada0` | call @`0x1408cb75b` |
| `0x1405794a0` ensure+notify | `0x1405d8bb0` | hit→append fall-through |
| `0x140579670` alloc+insert holder | `0x1405d8d80` | alloc `0xe8`, ctor call |
| `0x140572260` holder ctor | `0x1405d18f0` (call site) | — |
| `0x140570380` broadcast exchange | `0x1405cfa60` | 1005 B exact |
| `0x140575680` threaded processor | `0x1405d4d30` | 865 B this build |
| `0x140569fd0` instantiate all | `0x1405c97b0` (call site) | — |
| `0x140570800` large tile ctor | `0x1405cfea0` (call site) | alloc `0x930` |
| `0x140571f30` load-task ctor | `0x1405d15c0` (call site) | alloc `0x108` |
| `0x14022e240` add_tile maker | `0x14028dac0` | tag `0x45`, vt `0x140c4fd88` |
| (reveal_tile maker) | `0x14028d3c0` | tag `0x49`, vt `0x140ba7f70` |
| (tag 0x47 vt) | `0x140c2c608` | TD `...update_tile_state` |
| (c2s 0x28 vt) | `0x140c53a58` | TD `c_client_to_server_request_update_tile_state` |
| `0x140589390` triple register | **TODO relocate** | pattern: 12 B triple dedup scan + grow |
| `0x14057abf0` activate subtype1 | **TODO relocate** | pattern: `state==5 && subtype!=1` gates |
| `0x140570ba0` build patch records | **TODO relocate** | pattern: two `0x100000` allocs |
| `0x1405891f0` process two entries | **TODO relocate** | pattern: 2-iteration ring walk → `5797b0` |
| `0x1405797b0` process holders | **TODO relocate** | pattern: subtype-6 queue drain |

Constants (installed build, all verified by byte reads):
8000.0 @`0x140c7a1f8`, 8200.0 @`0x140c7a208`, 40000.0 @`0x140c7a250`,
550.0f @`0x140c7a544`, 156000.0f @`0x140c7a6a8`, 114000.0 @`0x140c7a2c0`,
200000.0 @`0x140c7a2f8` (all f64 except the two f32 noted).

---

## 8. Open questions (for the §5 test pass)

1. **Entry array facts:** *(answered 2026-12-11: builder relocated;
   `entry+0x38` has no static writer in builder/broadcast/serializer —
   see final addendum)* cap of the `0x270` ring, bounds
   `+0x28..+0x34` and `entry+0x38` for *both* entries (no static
   writer for `entry+0x38` was ever found — s133 bounded negative; a
   watchpoint settles it). If entry-1 `+0x38` is not 0, the Y-window
   flags in phase 2 are not what §2 assumes.
2. **Tree lifecycle:** *(answered 2026-12-11: no — see final addendum)*
   does phase-1 unload remove the grid pair from
   the `entry+0x138` tree, or only from `entry+0x58`? A stale pair
   makes phase 2 skip ensure forever after the first unload.
3. **`tile_type` consumption:** *(answered 2026-12-11: no gate reads
   holder+0xc8 in this build — see final addendum)* does any gate read holder `+0xc8`
   (from tiledef `+0x280`) in a way that `0` (arctic purchasables)
   changes settle behaviour? Census `[reg+0xc8]` reads in the
   tile-range functions.
4. **Tiledef mutation sites:** *(status 2026-12-11: no post-activation
   writer found; F2 stays disabled pending §5 counters — see final
   addendum)* who writes tiledef containers after
   activation (beyond `570ba0`/`565420` build-time shift)? Needed
   before F2 can be declared safe; if any exist, F2 needs the dirty
   counter variant.
5. **Owner-ring identity:** *(answered 2026-12-11: the peer ring —
   see final addendum)* phase 2's owner elements (type field
   `+0x228==2`, session ptr `+0x218`, pos `+0x40`, cached grid
   `+0x270`) are treated here as peer/vehicle elems; confirm exact
   class (affects how many times the burst loops run per tick in a
   big MP session).
6. **Processor frequency:** how often is the threaded processor
   (`0x140575680`) driven per holder per tick — i.e. how hot is the
   state-1 instantiate leg really? §5 test 3 item 8 answers this.
7. **Phase-1 gate byte:** *(answered 2026-12-11 — see final addendum)*
   the caller-supplied byte at callee-frame
   `[rbp+0x130]` (stack arg13-equivalent at both callsites) — confirm
   semantics in the serializer (installed `0x1407a2520` staging
   `0x1407a6f63`–`0x1407a6f9a`) so we know how often phase 1 runs.

---

## 9. Acceptance criteria for the fix

- §5 test 3 at Tajin (landed, 60 s stationary, listen-host MP):
  `entry+0x58` count flat; ensure hit-rate high with **zero**
  re-append/notify on hits; phase-3 serializes ≤ 1 per peer per tile
  per approach; tag-0x47 activations ≤ 1 per tile.
- §5 test 1 matrix: no measurable tick-time slope vs loiter time at
  any island in MP; SP unchanged.
- §5 test 2: no tile pop-in regression at island_3 / island_43 /
  arctic_tile_22 (visual + holder-state spot checks).
- MP purchase flow at a purchasable island still works end-to-end
  (tag-0x45 `+0xcd` byte, balance debit, commit register
  `0x1405776a0`) — F1/F2 must not strand the purchased flag.
- Dedicated-server + 2-client soak at Tajin: no growth in
  `entry+0x58`/`entry+0x178` counts over 10 minutes of loiter.

## Addendum 2026-12-10 — F1 implementation attempt: hangs load

F1 implemented as `tile_ensure_dedup_*` hunks in
`patches/apply_patch.py` (disabled): trampoline at the ensure common
tail (`0x1405d8caf`) into a 5-chunk chained-cave ring scan (found →
`[holder+4]=1`, jmp epilogue `0x1405d8d5f`; absent → append tail).
Encoding verified by objdump + unit tests (one REX.B bug caught:
`mov r10d,[rdi+0x68]` needs `44 8b 57 68`, not `45…`).

**Result: world load hangs** ("Spawning…" forever; main thread 100%
CPU, gdb PCs cycling ensure → cave A → not-found). The phase-2 caller
loop in `0x1405e92a0` apparently depends on the append side-effect
(likely a ring-count loop condition) to terminate its burst — skipping
append+notify on found makes it re-burst forever. §3.1's "no consumer
expects duplicates" assumption is therefore wrong for the *caller loop
itself* (phase-1 consumers may still be fine).

Revised next step: read the phase-2 loop termination condition around
the three ensure call sites (`0x1405e9d13`, `0x1405e9f56`,
`0x1405ea487`) and skip the ensure **call** caller-side using the
presence flag the caller already computes pre-call — or gate the
dedup on that same flag being passed in. Do not re-enable the current
hunks as-is.

---

## Addendum 2026-12-10 (second) — F1 refuted; F2/F3/F4 encoded disabled

Installed-build disassembly (cluster G) refutes the F1 framing above:

- All three ensure call sites (`0x1405e9d13`, `0x1405e9f56`,
  `0x1405ea487`) **already skip the ensure call** when the caller's
  `entry+0x58` presence scan hits; the loops are register-counter
  driven (independent of the append side-effect). In-helper dedup is
  therefore dead code, and the load hang of the disabled
  `tile_ensure_dedup_*` hunks is explained by two proven cave bugs:
  cave B reloads `edx=head` every iteration (only the head slot is
  ever checked), and cave E's found-leg skips the `r15` spill at
  `0x1405d8cb6`, corrupting the broadcast fn's callee-saved host
  pointer. The hunks stay disabled unchanged (see patches/README.md).
- Likely real duplicate source: site-2's coordinate transform
  (gx+30/gx/gx−34) vs sites 1/3 raw coordinates creating dual holders
  per entry-1 cell — source-level, needs §5 test 4 (entry bounds).
- **F2** is feasible without layout change: triple bytes +2/+3 are
  never written/read by stock code — `attic_f2_tile_sent_set` hunks
  (writer zero + mark-instead-of-erase) are encoded **disabled**
  pending §5 test 3 counters and the tiledef-mutation question (§8 Q4,
  still open). Phase-3 confirmed sole reader/eraser of `entry+0x178`.
- **F3**: threshold is `cmp [rbx+8],0x12c` @`0x1405d4e43` —
  `attic_f3_tile_resend_1800` (300→1800) encoded **disabled** pending
  processor-frequency measurement; subtype guard cave encoded with it
  (insertion after cleanup @`0x1405d4edc`, not at leg entry).
- **F4**: `attic_f4_tile_budget` encoded **disabled** (budget 2/call
  in verified-dead `[rbp+0x118]` slot, combined with the F2 sent-check
  in one serialize-leg cave).
- MP-25 extras: phase-1 gate byte controls phase 1 only (NOP-ing a
  broadcast call not recommended); process-two located at
  `0x1405e8d60` (`cmp ebx,2` @`0x1405e8ebb`) — raising it is a no-op
  or harmful if the entry cap is 2, do not raise without a runtime
  cap check. F5 remains source-level; F6 still needs §5 tests.

---

## Addendum 2026-12-11 — §7 relocations completed; §8 Q3 answered (negative)

Static pass on a copy of the pristine `ef7b6b1e…` backup (Capstone
instruction census over `.pdata` boundaries + raw E8 rel32 caller
census; sole-caller chains below are E8-proven):

- **Process holders** (old `0x1405797b0`) = **`0x1405d8ec0`**: sole
  caller process-two `0x1405e8d60` @`0x1405e8eb4`. Per holder it calls
  the activate/build giant, then derives the next
  `[rbp+0x1a8]` state from the holder's `[rsi]` state + its own
  `ebx` leg byte (`mov [rbp+0x1a8],5` @`0x1405d9447`).
- **Activate subtype1 + build patches** (old `0x14057abf0` /
  `0x140570ba0`) both live in the per-holder giant **`0x1405d34f0`**
  (sole caller `0x1405d8ec0` @`0x1405d942e`): tail leg gates
  `cmp [r15+4],1` / `mov [r15],2` (subtype→state), allocates the
  `0x930` large tile via ctor `0x1405cfea0` (gx=[holder+0x10],
  gy=[holder+0x14]) and the `0x108` load task via `0x1405d15c0`
  (stored `[holder+0x28]`), then the state==1 leg calls
  instantiate-all `0x1405c97b0`. (`.pdata` fragments interleave the
  legs; treat sub-addresses per-leg, not as one linear body.)
- **§8 Q3 (`tile_type` / holder+0xc8): closed negative for this
  build.** Census of disp `0xc8`/`0xbc`/`0xcd` operands in every
  function above (broadcast pass, all ensure fragments, alloc+insert
  `0x1405d8d80`, threaded processor `0x1405d4d30`, tiledef exchange
  `0x1405cfa60`, process-two/holders/activate chain): **no read of
  holder+0xc8 anywhere**, and no tiledef→holder copy of it. The only
  holder+0xc8 writes are zero-inits in the holder ctor `0x1405d18f0`
  (`mov [rcx+0xc8],eax` with eax=0; also +0xbc word, +0xc4=`0xc0c00000`).
  Look-alike `[reg+0xc8]` hits in the activate giant and load-task
  ctor are subobject string fields (`lea [rsi+0xc8]` / `[r15+0xc8]`
  on the new `0x108` task / `[holder+0x30]` object), not the holder
  field. The activate leg's real holder gate near the top is
  `cmp byte [r15+0xcd],0` @`0x1405d37d5` (purchased byte → extra
  container loop over the large tile). So `tile_type==0` on arctic
  purchasables cannot stall settling via holder+0xc8; §5 test 2's
  tile_type variable is eliminated — remaining settle suspects are
  the entry-1 geometry/tree items (Q1/Q2) and the (now refuted) F1
  framing. Caveat: census keys on literal disp `0xc8` with a base
  register; arithmetic-pointer publication of the field would be
  missed, but no such `lea holder+0xc8` exists in these functions.
- §7 table updates: triple-register row stays TODO-relocate (the F2
  writer-zero tramp is already sited @`0x1405e8ff3` in
  `08-multiplayer-fixes.json`); activate/build/process-holders rows
  are now located as above.
- **§8 Q7 (phase-1 gate byte): answered.** It is broadcast arg 13
  (stack slot `[rsp+0x60]` at both call sites), computed identically
  in shape at both: `cmp dword ptr [world+FIELD],0` + `sete al`.
  Serializer site (`0x1407a6f23`/`0x1407a6f2b`, byte stored
  @`0x1407a6f5f`): FIELD = `+0xd0` on `r14=[r12]` (serializer ctx
  first qword). Fixed-step site (`0x1408cb70f`/`0x1408cb716`):
  FIELD = `+0x12130` on that fn's `rbx` world base (bases are
  different subobjects; do not equate the offsets). So phase 1 runs
  iff that world dword is zero. The serializer site additionally
  gates the whole broadcast call on a global byte
  (`cmp byte [0x140dc0575],0; je` skip @`0x1407a6f0b` — identity of
  the global unconfirmed). Arg map at the serializer site:
  rcx=[r14+0x6510], rdx=[rbp-0x10], r8=[rbp-0x48], r9=[r14+0x6568],
  stack args 5-13 = r14, [r14+0xbb0f0], [r14+0x6ac0], [r14+0xbbc20],
  [r14+0xbbb20], [r14+0x1840], [r14+0x1440], [r14+0x4a28], gate byte.

---

## Addendum 2026-12-11 (second) — §8 Q2 answered; triple-register relocated

Same static method (Capstone census of broadcast pass `0x1405e92a0`
+ raw E8 caller census, pristine `ef7b6b1e…` copy):

- **Triple register** (old `0x140589390`, §7 TODO) =
  **`0x1405e8f00`** (283 B): dedup scan, grow via `0x140945aa0`,
  ring-index `div`, writes the 12 B triple
  `{u16 sender=r14w, i32 gx=edi, i32 gy=esi}` into the
  `entry+0x178` ring @`0x1405e8ff3`–`0x1405e8ffc`. Sole E8 caller:
  host dispatcher `0x1408b7140` @`0x1408b91f0` — the c2s
  `update_tile_state` (0x28) case, as predicted. This closes the
  last §7 TODO row (F2's writer-zero tramp @`0x1405e8ff3` sits on
  the first triple store).
- **§8 Q2 (pair-tree lifecycle): phase 1 does NOT erase the grid
  pair from `entry+0x138`.** Full call census of the broadcast
  pass: the only `[entry+0x138]` references are the three phase-2
  probe+insert pairs (`lea rcx,[entry+0x138]` →
  `0x140946ab0` probe, `0x14091ab60` insert @`0x1405e9c52`,
  `0x1405e9eac`, `0x1405ea3d5`). Phase 1's only erase is the
  `entry+0x58` ring erase `0x14091af40` @`0x1405e984f`
  (rcx computed arithmetically: `entry*0x270 + [host+0x40]+0x58`,
  edx = ring index). Its other calls are the `entry+0x08` tree
  lookup `0x140942fc0` @`0x1405e96fd` (rcx=rdi tree ptr, result
  null-tested) and the `entry+0x18` ring grow `0x140942a80`
  @`0x1405e97ef`. So after a phase-1 unload + subtype clear, a
  re-approach probe-hits the stale `+0x138` pair and **skips the
  insert leg** — but the ensure call is separately gated by the
  caller's own `entry+0x58` presence scan (addendum 2), so the
  stale pair alone does not strand loading; it only suppresses
  re-insert. Whether the pair is ever erased elsewhere (holder
  destroy path) was not censused — phase 1 in the broadcast pass
  is proven clean. F6's "stale pair skips ensure forever" worry
  is therefore downgraded: ensure still runs on presence-scan
  miss. (Second `entry+0x178` erase @`0x1405ea9a2`, edx=triple
  index in the phase-3 prune loop, is unrelated.)

---

## Addendum 2026-12-11 (third) — §8 Q4 status: no post-activation writer found

- Tiledef exchange `0x1405cfa60` E8 callers (installed build,
  raw-rel32 census): broadcast phase 3 @`0x1405ea731`, plus
  `0x1405d0240` ×2 (@`0x1405d0361`, @`0x1405d03d6`), `0x1405d09d0`
  @`0x1405d0a82`, `0x1405da230` @`0x1405da56b` — build/load-path
  functions, not per-tick legs. The activate giant calls
  `0x1405d0240` @`0x1405d37d0` with rcx=[holder+0x20] (large tile)
  *before* its purchased-byte container loop — build-time work.
- Neither the exchange fn nor the activate giant contains a literal
  disp `0x280` field access (the giant's sole `0x280` hit is the
  stack arg `[rbp+0x280]` @`0x1405d3601`), consistent with Q3: the
  old-build "tiledef+0x280 → holder+0xc8" copy has no literal-disp
  counterpart in these installed functions.
- **Disposition:** Q4 remains open in the strict sense (container
  writes via blob/memcpy paths in the build legs above were not
  instruction-audited), but there is still no evidence of a
  post-activation tiledef mutation site. F2/F3/F4 therefore stay
  encoded-**disabled** exactly as shipped; §5 test 3 counters
  remain the gate. Q1 (`entry+0x38` writer; needs installed-build
  relocation of `build_tile_placement_table`) and Q5/Q6 (dynamic)
  are unchanged.

---

## Addendum 2026-12-11 (fourth) — Q1/Q5 closed; F2 lifecycle bug found+fixed; F3 legs decoded

Static pass (Capstone + raw E8 census, pristine `ef7b6b1e…` copy):

- **Q1:** `build_tile_placement_table` (old `0x14057da40`) relocated
  to **`0x1405dd5b0`** (exact 26,726 B; `moon_surface_`/`island_33_tile_*`
  string order; 17× `imul 0x270`; sole E8 caller `0x1407a1c20`
  @`0x1407a1e84`). It contains **zero** stores to `[reg+0x38]`
  (non-stack) and only float-const stores to a temp's `+0x30` — no
  entry bounds/origin/`+0x38` initialisation. Broadcast reads
  `entry+0x38` (double) ×5 (`movsd`, phase-1 window + both phase-2
  legs); caller fn has no `+0x38` entry store either (its
  `div [rdi+0x38]` is a different object's dword cap). Consistent
  with worker E's SIB-aware bounded negative (old build, s133):
  `entry+0x38` is session-constant 0.0 (zero-initialised entry
  array); Y-windows are absolute. Runtime dump (§5 test 4) remains
  the only confirmer — no static writer exists to find.
- **Q5:** the owner ring (`owner+0x1c0`, cap `+0x1c8`, head `+0x1cc`,
  count `+0x1d0`) **is the peer ring**: same elements carry
  `[elem]==peer_id` u16 @`+0x80`, queue @`[elem+0x108]+0x18`,
  banned/gate byte @`+0xa0` (old-build F findings, three fan-out
  windows), plus position doubles @`+0x40` and the phase-2 type/
  session/grid-cache fields (offsets shifted vs old build:
  type `+0x228`, session `+0x218`, grid `+0x270`, near `+0x278`,
  dirty `+0x279` installed). Phase-2 bursts therefore scale with
  peer count exactly as §3.1 assumes.
- **F2 audit — lifecycle bug found and fixed in the hunks.**
  Decoding the encoded caves (all old-bytes match pristine):
  mark-sent replaces the phase-3 erase, and the phase-3 prune leg
  (@`0x1405ea998`) only erases *out-of-bounds* triples
  (`gx` vs `entry+0x34` window @`0x1405ea600`). Sent triples would
  persist forever, and the writer's dedup-hit leg (`je` epilogue
  @`0x1405e8f9f`) does not re-append — so after a phase-1 unload +
  re-approach, the client's re-request would hit the sent flag and
  the tiledef would **never re-send**. Fix (new hunks, still
  disabled with the feature): `attic_f2_writer_hit_clear_tramp/cave`
  clear the sent byte on dedup-hit (`mov byte [r9+rax*4+2],0` at
  the hit, element ptr in `r9+rax*4` there). Round-trip verified
  on a pristine copy (F2+F3+F4 features apply → revert → pristine
  hash). F2/F3/F4 stay disabled pending §5 counters — now with
  the reload wedge removed from the design.
- **F3/Q6 static decode:** threaded processor `0x1405d4d30` fully
  mapped (sole caller process-holders `0x1405d8ec0` @`0x1405d92fe`;
  process-two callers: fixed-step @`0x1408cb83c` + `0x14064bc90` +
  `0x14081a21c`). Legs: state0+subtype4 → alloc large+task, state=4;
  state4 task-ready (`0x140185360`) → destroy task, state=5, send
  request; state5: subtype6→cleanup, subtype1→state=1, else
  `[holder+8]++` vs `0x12c` (300) → reset+resend (F3a threshold
  site verified @`0x1405d4e43`); state1 → instantiate-all
  (`0x1405c97b0`) with **no state store** (subtype6 diverts to the
  cleanup leg first) — so a settled state-1/subtype-1 holder
  re-instantiates on every processor pass indefinitely. Pass
  cadence is process-two's 2-entries-per-call rotation from the
  fixed-step tick, i.e. each holder is visited every
  ~ceil(holders/2) ticks in the worst rotation — the dynamic
  counter (§5 test 3 item 8) still owns the exact rate. F3b guard
  cave verified: `cmp [rbx+4],1` at @`0x1405d4edc` (rbx still the
  holder there; state already :=5, state5 leg then promotes to
  state1) — sound as encoded.
- **F4 verified:** budget-init cave @loop head `0x1405ea500`
  (replay + `mov [rbp+0x118],2` on first entry), gate cave chain
  (sent-check → budget dec → replay displaced
  `mov [rsp+0x68],0` @`0x1405ea6c1`) decodes clean; no overlaps
  with shipped hunks.
