# Plan: fix space seat-detach teleport (multiplayer client) and space noclip glitch

Status: investigation only (read-only). No code or binary was modified.
This file is the plan; no fix has been applied anywhere.

## 0. TL;DR

- **Seat detach (client teleports/glitches on getting out of the seat in space):**
  the detach packet carries **no position at all**. Every peer independently
  recomputes the character's exit pose from *its own copy* of the vehicle
  matrix (`clear460`). Host and client vehicle matrices differ by sync
  latency/interpolation, so the client reposes to one spot, then the host's
  authoritative driver/transform sync snaps it to the host-computed spot.
  In space this is worst: the vehicle is moving fast (thrusters, no drag),
  there is no terrain/floor/gravity settling to absorb a small pose error,
  and if the recomputed pose lands inside the hull, Bullet depenetration
  visibly ejects ("teleports out of") the character.
- **Noclip in space (SP and MP):** `no_clip` is a world setting
  (config byte `+0x38`) and `action_noclip` is a bindable keybind action.
  The toggle/enforcement site was **not fully pinned** (candidates below),
  but the movement code clearly assumes a ground or vehicle reference frame.
  High above terrain that reference query fails, so the fallback path
  (vehicle frame / zero frame) produces jitter/pops as branches flip.
  In multiplayer the host driver sync additionally fights the client's
  local kinematic noclip drive.
- **Before fixing anything, reproduce on the stock binary.** The currently
  running exe is patched (48 hunks). Physics hunks 16–24 (forced 60 Hz
  divisor/dt, substep cap 4, solver iterations 5) increase host/client
  vehicle-matrix skew and may amplify both bugs. Separate patch
  contribution from stock-game bug first (Phase 0).

## 1. Binaries and address provenance (important)

- Findings in `findings/` and `ghidra/symbols.txt` were written against an
  older build (SHA-256 `d854d698…86e0`, 13,960,192 B). **Those VAs do not
  apply to the current build.** Do not patch by old VA.
- Addresses below are for the pristine current build:
  `stormworks64.exe.pre-patch.bak`, SHA-256 `ef7b6b1e688d13a0…`
  (14,841,856 B, image base `0x140000000`), relocated this session by
  RTTI TD→COL→vtable walks, wire-type immediates, alloc sizes, and
  jump-table/call fingerprints (same method as `patches/apply_patch.py`).
- The running `stormworks64.exe` (SHA-256 `575b6573…`) is that build plus
  the 48 patch hunks in `patches/README.md`. Patch sites are enumerated
  there; none of the seat/noclip functions below overlap a patch hunk
  except indirectly through physics timing (hunks 16–24).
- Method note: REA/Ghidra was attempted first. This session's REA server
  has only the default 330 s startup deadline and timed out importing the
  14.8 MB exe (no checkpoint env in this process — see `GOAL.md` env note).
  Analysis therefore used objdump + stdlib PE parsing (read-only), the
  same light method workers E/F used. Callers/callees cited are from
  raw E8 rel32 censuses over `.text`.

## 2. How seat attach/detach actually works (evidence map)

### 2.1 Wire protocol (unchanged from older build)

| Packet | Wire | Payload (proven) |
|---|---|---|
| c2s attach_character_to_seat | `0x0c` | 6×i32 @+0x10..+0x28 (24 B). Serializer `0x1402917f0`. Built on client from char id `[holder+0x98]`, seat fields and a 12 B vec `{qword, dword}` @+0x1c. |
| c2s detach_character_from_seat | `0x0d` | `{u16 sender, i32 char}` — **no position**. Built by local builder in giant fn `0x1407ecd70` @`0x1407ecfcd` (alloc `0x18`, stamp, enqueue to `[ctx+0x340]` queue, **enqueue only — no local unsit prediction**). |
| s2c attach_character_to_seat | `0x14` | `{i32 @+0x14, u16 sender @+0x10, i32 @+0x18, i32 @+0x1c, qword @+0x20, i32 @+0x28}` (22 B). Maker `0x14028c220`, serializer `0x14027ec60`, vt `0x140c38978`. |
| s2c detach_character_from_seat | `0x15` | `{u16 sender @+0x10, i32 char @+0x14}` (6 B). Maker `0x14028c300`, serializer `0x14027edd0`, vt `0x140c39820`. **No position, no velocity.** |
| s2c sync_creature_state | `0xab` (171) | `{id, state, flag, vec3 @+0x20, i32×4}` (alloc `0x48`). Maker `0x140290770`, slot0 `0x140285c80`, vt `0x140c0ef58`. Sent per-tick by the sit driver (below). |

### 2.2 Host side — pure relay, no authoritative repose computed

Host dispatcher giant `0x1408b7140` (JT @`0x1408bfa0c`, index wire−1):

- wire `0x0c` → `0x1408b8209`: loops the peer ring, calls attach maker
  `0x14028c220` per peer with fields copied **verbatim from the client's
  request** (sender stamped from envelope `[r13+0x10]`). No local apply,
  no position recomputation in the dispatcher.
- wire `0x0d` → `0x1408b8298`: same shape with detach maker `0x14028c300`.
  Again pure broadcast (loopback to host included; no sender skip seen).

So the host does not tell anyone where the character should end up on
detach. The only authoritative correction afterwards is the per-tick
driver sync (wire `0xab` + serializer transform sync).

### 2.3 Client side — apply helpers recompute pose locally

Client holder dispatcher giant `0x1408c09d0` (old `0x140790850`):

- s2c attach case @`0x1408c1b14` → `attach_apply_helper 0x1407dc260`
  (binary-searches char ring `[holder+0x6418]` by char id, resolves seat
  via seat-vec getter `0x14050c4b0`, calls `apply460 0x1405a04f0`, then
  sit-notify wrapper `0x140633f50`).
- s2c detach case @`0x1408c1b75` → `detach_apply_helper 0x1407dc6e0`
  (args: sender, char id, ctx ptr only). It: unsit-notifies
  (`0x140634010`), **zeroes the seat-info fields** `+0x450/+0x458/+0x460`
  and byte `+0x464`, then calls `clear460 0x1405a1280(holder+0x6568, body)`.

### 2.4 `clear460` — the repose that can disagree between peers (proven shape)

`clear460 0x1405a1280` (multi-fragment; logical body to ~`0x1405a1c7e`):

1. `link = [body+0x460]`; `vehicle = [link+0x28]`; `matrixObj = [vehicle+0x6c0]`.
   Any null → early-out (link left stale).
2. Local offset (float): `link ints [link+0x18/+0x1c/+0x20] × scale(float @0x140c797fc)`
   minus vehicle floats `[vehicle+0x6c8/+0x6cc/+0x6d0]`.
3. World offset: double matrix rows `[matrixObj+0x18..+0x68]` applied to local offset.
4. Pose set via vtable slots `+0x128`/`+0x138`; `[body+0x460] = 0`;
   physics events via `0x1401aef60` ×2 (body mode/collision re-enable shape);
   helpers `0x14056bad0`, `0x14056d050`.

Every peer runs this with **its own** `[vehicle+0x6c0]` matrix. On a client
that matrix is the replicated/interpolated vehicle pose; on the host it is
the authoritative Bullet pose at detach-process time. They are not the
same matrix, by an amount that grows with vehicle speed × sync skew.

### 2.5 Sit driver — continuous authoritative correction (the "snap")

Driver `0x1407c3a20` (10,696 B; sole caller giant tick `0x1407a2520`
@`0x1407a631f`; runs on host/SP and on MP clients for replicated creatures):

- Placement gate `0x1407c9ed0` (685 B, sole caller driver @`0x1407c4b80`):
  seat-info `[rbx+0x43c]`/`[body+0x358]` → `clear358 0x1405a3510`;
  `[rbx+0x464]`/`[body+0x460]` → `clear460`; apply legs
  `apply358 0x1405a1cd0` / `apply460 0x1405a04f0`.
- Sync loop @`0x1407c4910`: for each peer, wire-171 maker `0x140290770`
  with `{[body+0x218] id, [body+0x3c8] state, [body+0x43c] flag,
  vec [body+0x3d8..], [body+0x3d4], [body+0x3d0], [body+0x470], [body+0x488]}`.
- State machine `[body+0x3c8]` ∈ {0,3,4,5,6,7,9,10} drives pose targets
  `[body+0x68/+0x70/+0x78]` (doubles) — no ground snap in this path;
  ground/world settling happens in the character physics/pose layer.

### 2.6 What "space" is in this build (proven negatives + definitions)

- "Space Seat" (`rom/data/definitions/seat_space.xml`): `seat_pose="7"`,
  `seat_offset y=-0.5 z=0.25`, flags `8192`. Other seats: passenger 0,
  pilot 1, helm 2, bed/medical 3, harness 4, handle 6. **Pose 7 is unique
  to the space seat** — any pose-indexed branch is a suspect (see H2).
- Space suits/outfits exist (`inventory_outfit_space_suit*`), gated by
  `dlc_space` in server config (server64 layout; client exe has no
  `dlc_space` string — entitlement is checked elsewhere/Steam-side).
- Gravity is **per-body, set at build time**, not altitude-switched:
  setter `0x1401af280` (event_set_gravity vt `0x140c268e0`) is called from
  character body builder `0x14050af00` @`0x14050b958` with
  float `[obj+0x6d8]` (template field written at creation, e.g.
  creature-ctor area stores @`0x140538ea8`/`0x140538f23`), plus a config
  float (`[config+0xc0]`) via `0x1401aee00`. No per-altitude gravity
  switch was found in the traced paths. Bullet world gravity is constant.
- Atmosphere is rendering/environment (`atmosphere_radius_inner_outer`
  uniform, env layer altitude terms e.g. `(alt-8000)/27000` in audio/env
  code) — i.e. "space" = high altitude: no terrain/water below within
  sample range, air density → 0 (vehicle drag → ~0), sky/atmosphere
  shaders switch bands. This matters because nothing below absorbs
  repose error.

## 3. Root-cause hypotheses — seat detach glitch/teleport (ranked)

### H1 (primary, strongly supported): position-less detach + per-peer repose + host snap

Chain (each link proven above):

1. Client presses detach → c2s `0x0d` (no position) → host relays s2c
   `0x15` (no position) to everyone incl. host loopback.
2. Each peer runs `detach_apply_helper → clear460`, posing the character
   from its **local** vehicle matrix `[vehicle+0x6c0]`.
3. Client matrix = replicated/interpolated vehicle pose (older timestamp,
   possibly smoothed); host matrix = authoritative pose at process time.
4. Driver wire-171/transform sync from the host then overwrites the
   client's character state with host-computed values → visible snap.
5. Amplifiers in space: (a) vehicle speed high (thrusters, ~no drag) so
   matrix skew × speed = metres of error; (b) no floor/gravity settling:
   on the ground the character controller re-derives height from terrain
   and small errors vanish; in space the ballistic/driver state keeps
   the error and the snap is fully visible; (c) if the client-reposed
   pose is inside the hull (stale matrix), Bullet depenetration ejects
   the character — matches "teleported **out**".

Host/SP unaffected because host repose and host sync use the same matrix.

### H2 (secondary, unverified): pose-7-specific branch

Space seat is the only `seat_pose=7` definition. If `clear460`/`apply460`
or the driver's slot-460 leg (`[elem+0x10]==5` requirement in the old
build's gate decode) treats pose 7 differently (different offset source,
e.g. `seat_offset` vs link ints, or a missing/stale field on clients that
the host populates), divergence would be space-seat-specific even when
stationary. Discriminator: bug reproduces in a **stationary** space seat
in MP but not in a pilot seat → H2. Bug only when moving → H1.

### H3 (geometry): repose target inside collision

Independent of H1/H2: `clear460` local offset comes from link ints minus
vehicle origin floats; it does not obviously add a "step-out" clearance
along seat front/up. If the resulting capsule overlaps the vehicle,
depenetration pops it out. On the ground this reads as a small step-out;
in a sealed space vehicle it reads as a teleport through the hull.

## 4. Root-cause hypotheses — noclip glitch in space (SP + MP)

Proven pieces:

- `no_clip` = world-settings byte `+0x38` (config getter `0x1402f5f40`;
  serialize fn `0x1402f4510` @`0x1402f4adc`, name string @`0x140c18458`;
  settings UI fn `0x14060f8c0` reads/writes the same field). Mission
  defaults ship `no_clip="true"` (e.g.
  `rom/data/missions/default_mission_locations/script.lua`).
- `action_noclip` is a bindable action: settings/keybind builder fn
  `0x140272da0` @`0x140276506` (entry id field `0x73`, type `5`, label id
  `0x8ab` = localized "Noclip", registered @`0x1402648df`).
- Input translator `0x1408135e0` (11,508 B, JT @`0x1408160f4`, actions
  1..`0x72`) contains three bool-toggle cases on the sim object:
  action `0x3c` → byte `[sim+0x1b12]` (@`0x140814e62`),
  action `0x43` → byte `[sim+0x1b11]` (@`0x1408137ce`; reader
  @`0x1408c9ec4` copies it to `[[sim+0xce490]+0x1c]`),
  action `0x68` → byte `[sim+0x1b1b]` (@`0x140814666`; snapshot copy
  @`0x140810794` → `[input+0x2c08]` in fn `0x140810680`).
  **Which of these is noclip was not pinned this session** (see Phase 2
  step 1 — one dynamic watch settles it).
- Config byte `+0x4d` (name unknown; explicitly *not* `no_clip`) gates
  driver damage/attack legs @`0x1407c3f07`/`0x1407c4509` — do not
  confuse the two.

Hypotheses:

- **N1 (primary): ground/vehicle-frame assumption.** Character movement
  (driver states + pose layer) derives velocity/grounding from a spatial
  scan (terrain/vehicle below). In space that scan misses; the fallback
  (stale vehicle frame, identity frame, or zero) flips as the scan
  intermittently hits the vehicle/terrain edge (e.g. crossing the
  atmosphere band or leaving vehicle proximity) → jitter/pops. Fits
  "glitches in space in SP too".
- **N2 (MP amplifier): host sync fight.** While client noclips
  (kinematic local drive), host driver still syncs `[body+0x3d8]` vec /
  state via wire 171 and transform sync, overwriting local motion each
  tick → oscillation. In SP only N1 remains.
- **N3 (boundary): environment band switch.** Env sampling switches
  branches by altitude band (atmosphere inner/outer). If noclip motion
  inherits that branch (e.g. swim/fall state selection), crossing the
  band mid-flight pops the character. Discriminator: glitch only near a
  specific altitude vs everywhere above terrain.

## 5. Fix plan (staged; do not skip Phase 0)

### Phase 0 — Reproduce and separate stock vs patched (½ day, dynamic)

1. Boot the **stock** exe (`.pre-patch.bak`, `ef7b6b1e…`) via a copy —
   never overwrite the patched install. Repro matrix:
   MP host+client, space seat (pose 7) in a **stationary** vehicle high up;
   same in a **moving** vehicle (constant thrust); same with a pilot seat
   (pose 1); noclip SP and MP at altitude; noclip just above terrain.
2. Log per detach: client-reposed `[body+0x68/+0x70/+0x78]` (in
   `detach_apply_helper`/`clear460` on client), host-reposed same fields
   (host loopback), and first host wire-171 vec after detach. The delta
   time series distinguishes H1 (delta ∝ vehicle speed), H2 (delta at
   standstill, pose 7 only), H3 (delta small but pose inside hull —
   check overlap/depenetration velocity spikes at `0x1401aef60` events).
3. If stock is clean and patched is not, the culprit is physics hunks
   16–24; fix = relax those hunks (divisor/dt) or accept trade-off.
   Record result in this file before proceeding.

### Phase 1 — Seat detach (MP client teleport)

Preferred fix (authoritative repose, protocol-compatible if possible):

1. **Host computes, clients obey.** In host dispatcher wire-`0x0d` case
   (`0x1408b8298`), before broadcast, resolve the character's vehicle
   matrix from host state and compute exit pose with the same math as
   `clear460` (local offset from link ints − vehicle origin, matrix
   `[vehicle+0x6c0]`). Put the resulting world pos (3×double) into the
   s2c detach payload.
   - Wire change: s2c detach maker `0x14028c300` alloc `0x18`→`0x30`,
     serializer `0x14027edd0` appends 3 doubles; factory arm and client
     holder case @`0x1408c1b75` updated to pass the vec into
     `detach_apply_helper`. Old clients/hosts will misparse — gate by
     protocol version or accept same-build-only MP (existing player base
     is same-build in practice; note as breaking change).
   - Client apply: if payload vec present, repose directly to it
     (skip local `clear460` matrix math); keep `clear460` as fallback
     for legacy packets. This kills skew at the source.
2. **Depenetration guard (regardless of 1).** In `clear460`, after
   computing world pose, offset along seat front/up by capsule clearance
   (use definition `seat_offset`/`seat_front`/`seat_up` already loaded
   for the seat component) so the character spawns clear of the hull;
   keep physics body kinematic (`0x1401aef60` events) until first
   collision-free tick. Fixes H3 ejection even if H1's snap remains.
3. **Sync grace (defence in depth).** After a detach, suppress/lerp
   host wire-171 + transform-sync overwrites for the detaching character
   for ~0.25 s or blend over 3–5 ticks instead of snapping. Implement in
   client holder apply for wire `0xab` when `[body+0x3c8]` just entered
   post-detach states (9/10 transition in driver). Cheaper than (1) but
   leaves host/client permanently offset until next sync — use only if
   protocol change is rejected.
4. Pose-7 check (H2): dump `clear460`/`apply460` branches on seat pose;
   if pose is read from a field clients don't replicate (compare host vs
   client `[seatinfo+0x438..0x464]` after attach), replicate that field
   in s2c attach payload (maker `0x14028c220` has spare lanes) or derive
   pose from definition on both sides identically.

Verification: Phase 0 matrix green; detach delta (client repose vs host
sync) < 1 cm at speed; no depenetration velocity spike; stationary
space-seat detach identical MP/SP; pilot-seat detach unchanged.

### Phase 2 — Noclip in space

1. **Pin the toggle (one dynamic session).** Watch translator toggle
   cases `0x3c`/`0x43`/`0x68` (sim bytes `+0x1b12/+0x1b11/+0x1b1b`) while
   pressing the noclip keybind; the flipping byte is the noclip flag.
   Then trace its readers (start: `+0x1b11` reader @`0x1408c9ec4`,
   `+0x1b1b` snapshot @`0x140810794`) into the character movement fn and
   record the enforcement site here. Also confirm the `no_clip` config
   gate: with world `no_clip=false`, toggle must be inert (find where
   `+0x38` is consulted on that path — currently only UI/serialize
   readers are proven; the gameplay gate is part of this step).
2. **Fix the no-reference fallback (SP root cause, N1/N3).** In the
   movement fn found in step 1: when no ground/vehicle reference is
   found, retain the previous frame's reference transform (or identity
   world frame) instead of zero/stale vehicle frame; add hysteresis at
   the atmosphere/env band boundary so state selection doesn't flip
   per-tick. Ensure noclip velocity is integrated in world space from
   camera-relative input, independent of env-state branches.
3. **MP authority (N2).** While a character is noclipping (flag from
   step 1) and world `no_clip` is on, host driver must not overwrite
   its transform: skip wire-171 vec/state authority for that character
   (or echo client-reported transform as-is, like the existing `0x2f`
   client-transform report path used by teleport helpers). Client keeps
   local kinematic drive; host replicates it to other clients verbatim.
   Anti-cheat note: this trusts clients only in worlds that opted into
   `no_clip=true` — acceptable and already the setting's meaning.
4. Regression checks: noclip on/off transitions at altitude and on
   terrain; entering/exiting a vehicle while noclipping; MP observer
   view of a noclipping client (must be smooth, not rubber-banding).

### Phase 3 — Landing

- Implement as `patches/apply_patch.py` hunks following that file's
  rules: relocate by fingerprint on the `ef7b6b1e…` build, byte-pattern
  verify, `--check` clean, revert restores pristine hash. **Do not**
  reuse VAs from this plan blindly after any Steam update.
- Protocol change (Phase 1.1) needs a version bump or capability flag in
  the handshake; mixed-version MP must fall back to legacy detach
  (local repose) rather than misparse.
- Update `findings/`/`ghidra/symbols.txt` with the new-build names
  established here (driver, gate, clear/apply460, makers, dispatchers)
  so the next worker doesn't re-relocate.

## 6. Risks and open questions

- Phase 1.1 changes wire format: breaks mixed-version MP unless gated.
  Alternative grace-blend (Phase 1.3) is compat-safe but only masks skew.
- `clear460` logical body is multi-fragment (`.pdata` entry `0x1405a1280`
  is only the head chunk); any patch there must map all fragments.
- Noclip enforcement site is **unpinned** — Phase 2 step 1 is a hard
  prerequisite; do not patch the toggle candidates on guesswork.
- Unknown: exact semantics of config `+0x4d`, link-int scale float
  @`0x140c797fc`, and the two `0x1401aef60` physics events in `clear460`
  (kinematic/collision toggles assumed from context — verify before
  relying on them in a fix).
- Unknown: whether pose 7 changes `clear460` math (H2) — Phase 0
  stationary test settles it cheaply.
- The patched-exe physics hunks (16–24) may be a co-cause; if Phase 0
  shows stock-clean, fix the patch set first and re-baseline this plan.

## Appendix A — Key addresses (pristine `ef7b6b1e…` build)

| Role | VA |
|---|---|
| Host dispatcher (c2s) giant | `0x1408b7140` (JT `0x1408bfa0c`) |
| Host wire 0x0c/0x0d cases | `0x1408b8209` / `0x1408b8298` |
| s2c attach/detach makers | `0x14028c220` / `0x14028c300` |
| s2c attach/detach serializers | `0x14027ec60` / `0x14027edd0` |
| c2s attach serializer | `0x1402917f0` |
| Client holder dispatcher giant | `0x1408c09d0` |
| Client attach/detach cases | `0x1408c1b14` / `0x1408c1b75` |
| attach/detach apply helpers | `0x1407dc260` / `0x1407dc6e0` |
| clear460 / clear358 | `0x1405a1280` / `0x1405a3510` |
| apply460 / apply358 | `0x1405a04f0` / `0x1405a1cd0` |
| seat-vec getter | `0x14050c4b0` |
| placement gate (685 B) | `0x1407c9ed0` |
| sit driver (10,696 B) | `0x1407c3a20` |
| giant tick (driver caller) | `0x1407a2520` |
| wire-171 sync maker | `0x140290770` |
| local detach builder | giant `0x1407ecd70` @`0x1407ecfcd` |
| gravity setter (per-body) | `0x1401af280` |
| character body builder | `0x14050af00` |
| config getter / no_clip serialize | `0x1402f5f40` / `0x1402f4510` |
| input translator (11,508 B) | `0x1408135e0` (JT `0x1408160f4`) |
| noclip toggle candidates | actions `0x3c`/`0x43`/`0x68` → sim `+0x1b12`/`+0x1b11`/`+0x1b1b` |
| keybind/settings builder | `0x140272da0` (`action_noclip` @`0x140276506`) |
| "Noclip" label registration | `0x1402648df` (label id `0x8ab`) |

## Appendix B — Evidence standard

- **Proven** (disassembly quoted this session): wire types/payloads,
  host pure-relay cases, client apply cases, detach payload has no
  position, `clear460` math shape, driver/gate/maker relocation,
  `no_clip` = config `+0x38`, gravity is per-body creation-time,
  space seat `seat_pose=7`.
- **Inferred**: H1's skew mechanism (needs Phase 0 delta logging to
  quantify), N1/N2 for noclip (needs Phase 2 step 1 to pin enforcement).
- **Unknown**: pose-7 branching (H2), noclip enforcement site, config
  `+0x4d` name, `0x1401aef60` event semantics.

## Addendum 2026-12-10 — noclip toggle pin attempts (all negative)

Dynamic gdb watches in SP (save2, `no_clip=true`, user pressing the
**Insert** bind; noclip confirmed engaging in-game):

1. Breakpoints on translator toggle cases actions `0x3c`/`0x43`/`0x68`
   (`0x140814e62`/`0x1408137ce`/`0x140814666`, JT-verified): **never hit**.
2. Breakpoint at translator dispatch (`0x14081365d`), filtered and
   unfiltered: **zero hits** — `0x1408135e0` does not run for on-foot
   keybinds at all (vehicle/menu input layer).
3. Hardware watchpoint on config byte `no_clip` at `0x140dd78a8`
   (getter `0x1402f5f40` returns fixed global `0x140dd7870`): **no
   writes** on Insert toggle.
4. Snapshot copy watch (`0x14081079c`, `sim+0x1b1b` → `input+0x2c08`,
   ~80 samples/s): byte stayed **0** through two toggles — not the state.

Conclusion: the Insert handler is on the on-foot keybind path (bind
manager), not the translator; enforcement likely reads bind-manager
toggle state or a snapshot field written there. Next pin attempt:
breakpoint the bind-manager key handler / watch the bind entry for
`action_noclip` (builder entry at `[r14+0x2798]`, id `0x73`, type `5`).
Seat-detach Phase 0 still needs a 2-client MP repro (stationary vs
moving space seat, pilot-seat control).

Static prep (2026-12-11, installed build): the `action_noclip` string
(VA `0x140c0fbb0`) has exactly **one** xref — the builder at
`0x140276506` in fn `0x140272da0` (sole string reference in the binary,
objdump census). Entry construction there: name string init at
`[r14+0x2788]` (len 0xe), `[r14+0x2790]=0xd`, append, then
`[r14+0x2798]=0x73` (id 115) @`0x140276519`, `[r14+0x279c]=5` (type),
display label from string id `0x8ab` into `[r14+0x27a0]`. `r14` is the
builder's rcx arg (homed @`0x140272dd2`); builder callers (E8 census):
`0x140279c50` @`0x140279c91` and `0x14075bc00` @`0x14075c24a` (fragment
tails). Dynamic next step is scripted in
`scripts/noclip_watch.gdb`: break @`0x140276519`, capture the table
base, hardware-watch `[base+0x2798]` while toggling on-foot.

Further negatives (same session): unfiltered translator-dispatch
watch → zero hits on-foot (translator `0x1408135e0` never runs there;
its cases 0x3c/0x43/0x68 write `sim+0x1b12/+0x1b11/+0x1b1b` but those
bytes' only other writers are init/reset fns `0x140803320`/
`0x140802f60`). Hardware watchpoints on `sim+0x1b10/+0x1b11/+0x1b12/
+0x1b14` (sim captured at snapshot copy `0x14081079c`): no writes on
Insert toggle. JT mapping verified: actions `0x3c/0x43/0x68` →
`0x140814e62/0x1408137ce/0x140814666`; bind entry id `0x73` is a
bind-table id, not a translator action (0x73 > JT max 0x72; action
0x72 is `clear_oil_spill`).

---

## Addendum 2026-12-10 — MP-06 disposition after MP-plan implementation

All installed-build shapes in Appendix A were re-verified during the
multiplayer-plan implementation (maker `0x14028c300` alloc `0x18`,
serializers, host case `0x1408b8298`, client case `0x1408c1b75`,
`clear460` scale global). Conclusion unchanged and now firmer:

- **Phase 1.1 (host-computed authoritative repose): infeasible as
  byte hunks.** It needs five coordinated changes (host pose compute
  in the dispatcher case, s2c maker alloc/serializer widening, client
  case payload pass, per-peer capability gating, version fallback) —
  a protocol change, not a patcher feature. MP-05's handshake bit3
  (encoded disabled in `08-multiplayer-fixes.json`) is the natural
  capability flag for the extended detach payload when this is done
  at source level.
- **Phase 1.3 (sync-grace blend): blocked.** No safe spare
  per-character timestamp slot was identified (all candidate fields
  in the char struct are live); a grace window needs new state =
  source-level.
- **Phase 2 (noclip):** toggle pin attempts remain negative (see
  addendum above); no patch attempted. MP-02/03/04 work in the
  multiplayer set (divisor persistence, `0x39` set-async) removes the
  patched-exe confounders named in Phase 0, so a stock-vs-patched
  repro matrix is now cleaner to run.
