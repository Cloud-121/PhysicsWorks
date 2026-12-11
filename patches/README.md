# Stormworks performance + multiplayer patch (485 hunks: 363 active, 122 disabled, reversible)

`apply_patch.py` patches a copy of `stormworks64.exe` with in-place byte
hunks taken from this repo's findings, **relocated and re-verified against
the build they target**. It never ships a patched binary — it modifies your
own file, keeps a backup, and can revert.

**Patch definitions are JSON, not code**: the hunks live in
[`hunks/*.json`](hunks/) (one thematic file per area) and are loaded at
startup by both the CLI and the GUI in [`patch_ui.py`](patch_ui.py) — a
stdlib tkinter UI to browse hunks by group, tick which ones to apply/revert,
see each hunk's live status against your exe, and run the operation with the
CLI's safety rules (hash guard, backup, atomic write). See
[Patch JSON files and the UI](#patch-json-files-and-the-ui) below for the
schema and how to add a patch by dropping in a new JSON file.

## Why relocation was needed

The findings were written against an older build
(SHA-256 `d854d6983591…`). The installed build targeted here is different:

| | analysed build | this patch's build |
|---|---|---|
| SHA-256 | `d854d69835917fc5…` | `ef7b6b1e688d13a0…` |
| size | — | 14,841,856 bytes |

Patching the old VAs into the new exe would corrupt it (the bytes there are
unrelated code). Each site was therefore re-located by structural match and
verified instruction-by-instruction with `objdump` before being put in the
patcher. Patcher also refuses to run unless the exe hash matches the verified
build (override with `--allow-unknown-hash` after a Steam update, in which
case the exact byte patterns must still match).

## The two hunks

### 1. `argqueue_min_capacity` — Lua arg-queue first allocation 5888 B → 464 B

Source finding: `findings/PROGRESS-G.md` (sess50+), "arg-queue initial
capacity 0x1408d553d 0x20→0x04".

Old build: push_back fn `0x1408d5520` (201 bytes); `mov eax,0x20` at `…553d`;
clear fn at `…55f0` (push_back end + 7).

This build: push_back fn **`0x140936410`** (exactly 201 bytes);
`lea edx,[r8+r8]` / `mov eax,0x20` / `cmovb` at **`0x140936429`**;
clear fn at `0x1409364e0` (end + 7 again), with the same `imul …,0xb8`
stride, `elem+0xa0` string init, and container layout
(buf@+0, cap@+8, head@+0xc, count@+0x10). The resize helper it calls
(`0x14094a130`) was checked: it applies **no minimum-capacity clamp** of its
own, so the floor really is the patched immediate.

Change (file offset `0x93582e`, one byte):

```
43 8d 14 00  b8 20 00 00 00  3b d0 0f 42 d0     ; lea edx,[r8+r8]; mov eax,32; cmp/cmovb
→
43 8d 14 00  b8 04 00 00 00  3b d0 0f 42 d0     ; newcap = max(2*cap, 4)
```

Effect: first allocation is 4×0xb8=464 B instead of 32×0xb8=5888 B.
Growth still doubles, so semantics are unchanged; typical callbacks push
≤4 args (httpReply pushes 3) and see no extra realloc, while unusually
large arg lists pay a couple more doublings. This runs on every Lua
callback-queue creation, which is why the saving adds up.

### 2. `dead_aabb_call_nop` — delete a dead AABB build before the element loop

Source finding: `findings/PROGRESS-H.md` 2026-12-09 02:00, finding 3.

Old build: `render_push_elements_frustum_gated` entry `0x140830bc0`;
a call to the AABB builder `0x140185020` (1,681-byte fn) at entry+0x44
(`0x140830c04`) ran **before** the count check; its result at `rsp+0x90`
was unconditionally overwritten by a second call inside the loop
(at `0x140830c9b`, 0x97 bytes later) before `rsp+0x90` was ever read, and
the count==0 path exited without reading it.

This build: entry **`0x140891c00`** (same two-fragment .pdata shape);
dead call at entry+0x44 = **`0x140891c44`** to `0x14018d380` — also exactly
1,681 bytes; second call at `0x140891cdb` (0x97 later, kept); then the same
6-plane loop (`cmp $6` / stride-0x18 plane addressing / plane-test call at
`0x140891d0a`, kept). Between the two calls, `rsp+0x90` is only taken by
address for the second build; spills go to other stack slots.

Change (file offset `0x891044`, 5 bytes):

```
e8 37 b7 8f ff     call 0x14018d380
→
90 90 90 90 90     nop ×5
```

The argument-setup instructions before the call are left in place; they
write caller-saved registers that the count check and loop head reload
before any use. Effect: one 1,681-byte AABB-build call saved per
invocation (×10 per mission build in the editor lane, per the finding).

Patched exe SHA-256 with only hunks 1–2: `4b025557b7d69cc56416e7cbd1597ad67046aa683afd2b324c5874cd56ceaf62`
(verified: a patched copy differs from the original in exactly these 6 bytes.)

### 3+4. `p41_host_null_guard` / `p41_client_null_guard` — inverted null guard (multiplayer crash)

Source finding: `findings/PROGRESS-A.md` P41 (asm-confirmed).

`mm_network_api_process_session_objects` — relocated to fn `0x140195480` in
this build (host holder ring at api+0x108, count at +0x118; client ring at
api+0x120, count at +0x130 — both as in the finding). Both loops had:

```
test rdx,rdx        ; rdx = holder
je   PROCESS        ; BUG: null holder jumps INTO processing
cmp  [rdx+8],1      ; refcount
ja   SKIP           ; refcount >= 2 (primary holder) -> next
PROCESS: mov rdi,[rdx]   ; null deref here
```

A null slot within count is a state the create paths can produce (they
increment count and zero the slot before wrapping) and the ring-clear
helpers elsewhere explicitly tolerate. The skip path is >127 bytes away, so
`je SKIP` won't encode; instead the patch is:

```
test rdx,rdx
je   +4             ; lands on the jae below, TEST flags live (CF=0)
cmp  [rdx+8],2      ; (was 1)
jae  SKIP           ; (was ja)  SKIP = inc index; cmp count; jb loop head
PROCESS: mov rdi,[rdx]
```

Null → CF=0 → skip. Refcount ≥2 → CF=0 → skip (primary holder, unchanged).
Refcount 0/1 → CF=1 → process. For every non-null holder this is
bit-for-bit equivalent to the original (`>1` unsigned ≡ `>=2` unsigned);
only the null case changes, from a dereference of address 0 to the loop's
own continue path. 3 bytes per loop (file offsets `0x1948d6/da/dc`,
`0x1949e8/ec/ee`).

### 5+6. `hook_abort_component` / `hook_abort_playlist` — Lua 1000 ms limit now actually aborts

Source finding: `findings/PROGRESS-G.md` sess52 (exact-bytes write-up in the
old build; sizes/tails re-derived here).

The component/playlist Lua execution-limit hooks fire when a callback runs
>1000 ms. They built a message, called `OutputDebugStringA`, freed it, and
returned — whereupon the VM **resumed the runaway callback forever**. A
wedged mission/playlist script therefore hangs the host session
indefinitely. The microprocessor hook in this same build
(fn `0x140348860`) already does it correctly: set state=2, then raise via
`0x1400a01f0(L, msg_buf)`, unwinding to the pcall so the existing
state=2/error-ring handling records the failure.

Relocated tails (function sizes and dead-tail lengths are *identical* to
the old build: component fn `0x1403903c0`, 603 B, ODS call at `…05d3`,
insert `0x1403905d9` with 66 B to fn end; playlist fn `0x1405feda0`, 565 B,
ODS call at `…ef90`, insert `0x1405fef96` with 63 B to fn end). `r14` is
the script ctx (`[rcx-8]` at each hook head, callee-saved, live at the
tail); state offsets were verified in this build at each ctx's
pcall-failure writer (`movl $2,0x68(%rbx)` at `0x1403906e4` for component,
`movl $2,0x78(%rbx)` at `0x1405ff0a7` for playlist). The 29-byte insert
transplants the micro twin's raise sequence verbatim (targets recomputed
for this build: buf getter `0x140183650` = `mov (%rcx),%rax; ret`, raise
`0x1400a01f0`, the micro twin's own noreturn call site):

```
movl $2,[r14+0x68]      ; component (playlist: +0x78)
lea  rcx,[rbp-0x28]     ; msg str16 (playlist: [rbp-0x18])
call 0x140183650        ; rax = msg buf
mov  rdx,rax
mov  rcx,[r14+8]        ; L
call 0x1400a01f0        ; raise (noreturn) -> pcall -> state=2 handling
```

The overwritten frees/epilogue are unreachable after the noreturn raise
(no outside jump lands in the insert regions; epilogue jumps land past
them). Behaviour change, intended: legitimately >1000 ms
component/playlist callbacks now error once through the existing error
path instead of hanging — the same limit the microprocessor scripts
already live under. Caveat carried from the original write-up: the message
buffer itself is leaked per abort (bounded, once per abort, as with the
micro twin's shape).

Fully patched exe SHA-256 with hunks 1–6:
`c28fc0b85d51729f313f86909fc59fd3cd9d961d12d683a3e9825a6f0e3d07be`
(verified on a copy: exactly 64 bytes differ from the v1-patched exe —
6 P41 bytes + 29+29 hook bytes — and `--revert` on the copy restores the
pristine `ef7b6b1e…` hash.)

### 7+8. `fp12_template_trampoline` / `fp12_template_cave` — creature template_id bounds check

Source findings: `findings/PROGRESS-F.md` F-P12 (endorsing A's P46).

Creature spawn requests carry a peer-controlled template id. The lookup
(relocated here to `0x14056e560`: TLS guard, `imul $0x168,%rbx,%rax`,
`add table,%rax`, **no count compare**) returns `table + 360*id`, and the
spawn fn (`0x1405a5d60`) dereferences `entry+0x38`/`entry+0x48` — so any
peer that can send subtype 0x26 (also ungated, cf. F-P1) controls a
heap-index on the host: garbage read at best, unmapped-address crash at
worst. Valid ids are 0..104 (105-entry table).

The spawn fn saves the id (`mov %ebp,%r8d` at +0x1c), checks the two host
enable globals, then allocates/ctors/inserts, and only then calls the
lookup with `ecx=ebp` at +0xab (same offsets as the analysed build). The
patch trampolines the 12 bytes at the alloc site (`incl (%rcx)` +
`mov $0x5e8,%ecx` + alloc call) to a 29-byte cave in dead int3/nopw
padding at `0x140a530b1` (a 31-byte pad before the fn at `0x140a530d0`;
the cave ends before that fn and its context bytes verify it):

```
cmp  ebp,105
jae  fail_exit        ; the fn's existing xor-eax,eax exit (global-gate path)
incl (%rcx)           ; displaced originals, verbatim
mov  ecx,0x5e8
call alloc
jmp  back             ; to the instruction after the displaced alloc call
```

Failing ids return 0 through the exact same exit the host-global gates
already use, before any allocation/insertion. The accompanying scale float
is **not** checked by this patch (a NaN scale is a visual glitch, not a
crash). Fully patched exe SHA-256 with hunks 1–8:
`d104c635b77abbca2f94cb24913ab97bf6642ec2f0acbfe3b0b8b391bdd1f104`
(verified on a copy: diff is exactly the 12-byte trampoline span + the
29-byte cave, and `--revert` restores the pristine `ef7b6b1e…` hash.)

### 9–13. Tier-1 borrowed callback names (onTick ×3, onRender, onDraw)

Source findings: `findings/PROGRESS-G.md` sess59 (onTick ×3) + sess94
(onRender, onDraw), re-derived minimal-diff for this build.

Each hot resolver built its callback-name string16 per tick/frame with
reserve (malloc) + memcpy + free; onRender additionally built it a second
time into a dead temp (with a second discarded QPC). The patch replaces
only the reserve…free span at each site with a borrowed header
(`buf` = the `.rdata` literal — `onTick`@`0x140c389c4`, len preset to
6/8 before the region, `cap=0` — the free is jumped over, never executed
on the literal), followed by the resolver's own call_named setup/call/
result-save verbatim (rel32 recomputed to `0x140244280`) and a jmp to the
original join (queue-clear, or result-test where the site tests before
clearing). Queue zeroing, timestamp, state writes, error copies and
epilogues are original bytes. Sites (fn sizes/offsets match the analysed
build exactly): micro slot10 `0x1403ec950` (481 B) region `…eca4e` (81 B);
scene/comp tick `0x140390620` region `…90693` (76 B); playlist tick
`0x1405fefe0` region `…ff055` (77 B); onRender slot142 `0x14039b810`
(462 B) region `…9b90b` (157 B, incl. dead rebuild); onDraw tail in fn
`0x1407ae7f0` region `…aeb84` (83 B). No outside jump lands inside any
replaced region (checked per fn). Savings per invocation: one
reserve+memcpy+free (two of each + a QPC for onRender), at tick/frame
rate × scripts.

Fully patched exe SHA-256 with hunks 1–13:
`f5cb443cb7ed81370116a8764e54b5c9b3888d244ccec77b987d0f0d25fb1d58`
(verified on a copy: diff vs the 8-hunk exe is exactly the five regions,
470 bytes; every replacement decodes via objdump with correct literal/
call_named/join targets; `--revert` restores the pristine `ef7b6b1e…` hash.)

### 14+15. `bullet_profiler_begin_off` / `bullet_profiler_end_off` — Bullet profiler disabled

Source finding: `findings/PROGRESS-B.md` (Bullet profiler always-on;
accumulated node times have no reader in the game — the on-screen
GENERAL/[G] sections use the game's own timestamp rings).
`bt_profiler_begin_block` (relocated `0x14016b700`, 40 E8 callers here)
and `bt_profiler_end_block` (`0x14016b620`, 20 callers) are void
instrumentation-only functions bracketing every Bullet substep phase
(TLS access, per-thread node-list walk by name-pointer identity, depth
counter, QPC on 0↔1 transitions). Both entries are patched to a bare
`ret`: simulation results are bit-identical, the game's own profiler UI
is unaffected (different timers), and the per-substep TLS/walk/QPC work
disappears. Saving is microseconds per substep — a free win, honestly
not by itself the fix for a saturated 19.7 ms physics step (see the
solver/substep trade-offs that were deliberately *not* taken: cutting
solver iterations or the 1000-substep cap changes simulation behaviour,
which the same-quality constraint forbids).

Fully patched exe SHA-256 with hunks 1–15:
`d7077e5dc198262239c3bce8efde4d360a7d5b72647f3025b0d2b5b40414b2b2`
(verified on a copy: exactly 9 bytes differ from the 13-hunk exe.)

### 16–19. Substep cap 1000 → 4 + wrapper fixed dt 1/180 → 1/60 (accepted trade-off)

Source: `findings/PROGRESS-B.md` physics substep/profiler entries.
Accepted by the user 2026-12-09 ("slightly worse physics" OK): all three
`stepSimulation` call sites in this build (`mov $0x3e8,%r8d` before
`call *0x60(%rax)` — main `c_scene::update_thread_task` at `0x140646943`
and two physics-wrapper sites) now cap at 4 substeps instead of 1000, so a
hitch backlog is discarded (brief slow-motion) instead of being repaid as
up to 1000 full world steps in one call (spiral of death). Steady state
(1–3 substeps/call) is unchanged. The two wrapper sites additionally used
fixed dt = 1/180 s (3 substeps per 1/60 call); their shared `.rdata`
double at `0x140c79b18` (referenced only by those two sites, verified by
rip-relative xref scan) is now 1/60 s, so wrapper paths integrate once per
call at 60 Hz instead of three times at 180 Hz — cheaper per call, with
the usual coarser-integration trade-off (fast bodies tunnel/soften
slightly more). The main path's adaptive divisor is untouched.

Fully patched exe SHA-256 with hunks 1–19:
`35a3a7c5af84c43f847d98775313d7774e49672ce82918067069f892fee1dda3`
(verified on a copy: exactly 9 bytes differ from the 15-hunk exe —
2 per cap site + 3 in the fixed-dt double; `--revert` restores pristine.)

### 20–22. Adaptive physics divisor forced to 60 (accepted trade-off)

Source: `findings/PROGRESS-B.md` adaptive-divisor entries. The serializer
state machine (`holder+0xca0` in `r12` here, verified at
`0x1407a674a`–`0x1407a67cb` in this build) rewrites the divisor among
180/120/60.0f by segment-average thresholds every 900 passes and copies it
to the physics task (`movss [task+0xb8]` at `0x1407a67e0`); heavy mode then
integrates at 1/divisor — up to 3 substeps per 1/60 call at 180 Hz. The
ctor default (`0x1407a1bec`) and both non-60 state writes (`0x1407a679f`
180.0f, `0x1407a67bf` 120.0f; the third write already stores 60.0f) are
patched to 60.0f. These are the only imm32 stores to `holder+0xca0` in
the build (enumerated for both encodings), so every reachable value —
including the gate-frozen path, via the ctor — is 60.0f: exactly
1 substep per call at 60 Hz integration instead of up-to-3 at 180 Hz, at
the accepted coarser-integration trade-off. Light mode (constant 1/60
fixed dt) is unaffected. Fully patched exe SHA-256 with hunks 1–22:
`6f1555023938fcbed48f5654532a07574d8e9f3d27df23d7ced91714214d51c7`
(verified on a copy: 5 bytes differ from the 19-hunk exe; all three state
writes decode as `$0x42700000`; `--revert` restores pristine.)

### 23. `solver_iterations_cap7` — constraint solver iterations capped at 7 (was 5)

Found via subagent hunt (verified independently): the sequential-impulse
solver's cache-friendly iteration loop (`0x140136630`, solver vtable
`0x140ba69d8` slot 11) computed its limit as
`max([this+0x128] per-manifold override max, solverInfo.m_numIterations)`
where solverInfo is at world+0xa8 and `+0x28` defaults to 10 (ctor
`0x14013ab70`: `movl $10,0x28(%rcx)`). The 13-byte limit computation at
`0x1401366b4` is replaced by a clamp: load `m_numIterations`, and if it
exceeds 7 use 7 (values ≤7 are respected). The per-iteration tolerance
early-out is untouched. Accepted trade-off: joints/contacts are solved
with at most 7 iterations instead of 10 — slightly softer/stretchier
under load, roughly half the solver's per-step work when iterations
dominate. (Raised from 5 on 2026-12-09: in the save2 parked-plane scene
5→7 and even 5→10 measured within noise once the `phys_scan_*` hunks
below landed, so 7 buys back quality headroom for contact-heavy scenes.)
Fully patched exe SHA-256 with hunks 1–23 (at cap 5):
`8215d05c6a41f653149fd8ca66a537db5d64027dc53a9a0801a9814dd4f9716d`
(verified on a copy: 11 bytes differ from the 22-hunk exe; patched loop
head decodes as designed; `--revert` restores pristine.)

A second, non-cache-friendly iteration loop (~`0x140136580`) reads
`solverInfo+0x28` directly with no override-max, so hunk 24 also patches
the solverInfo ctor default: `movl $10,0x28(%rcx)` at `0x14013ab73`
(solverInfo at world+0xa8, field at world+0xd0; sole default store in
the creation chain, nothing overwrites it afterwards) becomes `$7`.
Fully patched exe SHA-256 with hunks 1–24 (at cap 5):
`674ce81dc8b82feab87510f3b094d129d79b9505e5c2bc3eec398d70d55de5af`
(verified on a copy: exactly 1 byte differs from the 23-hunk exe.)

### Not shipped: tile-ensure dedup (`tile_ensure_dedup_*`, disabled)

Attempted fix for the arctic-airport MP lag (`plan_attic_fix.md` F1):
dedup-scan before the unconditional `entry+0x58` append in
`tile_entry_ensure_holder_subtype1_and_notify` (`0x1405d8bb0` tail at
`0x1405d8caf`), skipping append+notify when the holder is already in
the ring. Encoding is a 5-chunk chained cave (no padding gap fits the
scan; chunks reuse the disabled integrate-skip cave gaps). **It hangs
world load**: the main thread re-enters ensure continuously
(gdb-sampled PCs in the cave), i.e. the phase-2 caller loop in
`0x1405e92a0` depends on the append side-effect (likely a ring-count
loop condition) to terminate its burst. Hunks kept disabled; revisit
via a caller-side skip using the presence flag the caller already
computes, after reading that loop's termination condition.

**2026-12-10 correction (MP-plan implementation):** that theory was
refuted by installed disassembly — all three ensure call sites already
skip the ensure call when the caller's presence scan hits, and the
loops are register-counter driven. The hang is explained by two proven
bugs in the disabled cave chain itself: cave B reloads `edx=head` every
iteration (only the head slot is ever checked → always "not found",
matching the gdb trace), and cave E's found leg skips the `r15` spill at
`0x1405d8cb6`, corrupting the broadcast fn's callee-saved host pointer
via its epilogue restore. Even fixed, in-helper pointer dedup is dead
code (sole callers guard by coordinates); the likely duplicate source
is site-2's coordinate transform creating dual holders per entry-1
cell — source-level. The hunks stay disabled unchanged; do not enable.

### 25–30 (disabled). Sleeping-body integration skip, faster sleep, retained CCD buffer

From a third subagent's step-path audit (all sites re-verified in this build):

- **25+26 `integrate_skip_sleeping_*`** — `integrateTransforms` was the only
  per-body loop that didn't skip sleeping bodies (`act==2` at `body+0x1b0`):
  velocities are zeroed on sleep entry and gravity already skips them, so
  integrating them was the identity transform at full cost (2 transcendentals
  + position integration) per body per substep. The original flags test is
  preserved verbatim; a trampoline at `0x14013e7d2` jumps to a cave in dead
  padding which consumes the live flags (`jne` skip), adds `cmp act,2 / je`
  to cave2 (world-transform check), else falls back through a `movaps` stub
  to the integrate path at `0x14013e7d7`.

  **2026-12-09 correction (why these stay disabled):** the original cave
  jumped straight back to `0x14013e7d7`, skipping the stock
  `movaps xmm1,xmm6` reload at `0x14013e7d4` that the trampoline overwrites.
  Active bodies therefore integrated with a clobbered dt (the integrate
  callees trash xmm1), which froze/glitched bodies and made editor-spawned
  vehicles despawn — the apparent ~62 FPS "win" in save2 was the physics
  effectively freezing, not a real optimisation. The cave has also been
  relocated from `0x140a8bb12` (shared with `lookup_len_cave` — the two
  corrupted each other when both applied) to `0x140a4f816`, a `movaps` stub
  added at `0x140a52bfb`, and a world-origin gate cave2 at `0x140a85609`.
  With the movaps behaviour restored the skip measures **no gain** in the
  save2 parked scene (few bodies are `act==2` there), so the hunks remain
  disabled pending a scene where sleeping bodies dominate.

### 51–53. `phys_scan_*` — hot physics-thread ring scan: early-out + div→mask

Found by gdb PC-sampling the physics thread in save2 (fn `0x14064fe10`
held ~50% of samples): per outer object it scans a pointer ring
(entries `[rbx+0x118]`, cap `[+0x120]`, head `[+0x124]`, count `[+0x128]`)
testing each entry's `+8`/`+0x10` fields against a target owner — a
containment/dedup check. The loop's only side effect is the found flag,
so `phys_scan_early_out` exits on first match (semantics-identical).
`phys_scan_div_tramp`/`_cave` replace the loop's `div r10d` index math
with `&(cap-1)` via a trampoline cave (identical iff cap is a power of
two, as with the sibling ring8-family growers; indexing stays in-bounds
even if not). Measured in save2 (parked plane, median of 5 samples):
baseline PHYSICS ~47 FPS / GENERAL ~15.3 ms → early-out alone ~50 FPS /
~14.4 ms → +div-mask ~50 FPS / ~14.1 ms. Solver 5→7 on top: still
~50 FPS / ~13.7 ms. Current exe: `9049fe4a4bb99e7ee243d3c07c932e561368f7046513fd2db8ff623a9cd22914`
(verified: full apply from pristine reproduces it; `--revert` restores
pristine `ef7b6b1e…`).
**In-air before/after (2026-12-10, F1 profiler, same save2 flight):**
patched (this exe) PHYSICS **62 FPS**, GENERAL ~9–11.4 ms; stock
(pristine, all hunks reverted) PHYSICS **55–56 FPS**, GENERAL
~11.8–12.0 ms. (Single-sample pairs seconds apart, not a matched
flight path; the parked-at-base difference is larger — patched
~50 FPS vs the pre-scan ~47 FPS baseline.) Note: one of two pristine
launches into save2 crashed ~12 s in (AV at `0x140812401`, null
ring-entry deref in a load-time consumer at `0x140812330`); the retry
loaded fine. No such crash in ~10 patched launches this session.
- **27 `sleep_timer_025`** — deactivation timer load (`0x14013cb9c`) redirected
  from the shared 2.0 double to an existing 0.25 double
  (`0x140b72f10`, verified): bodies below their velocity thresholds for
  ~15 substeps now sleep instead of 2 s, feeding hunk 25 more sleeping
  bodies. Accepted trade-off; wake paths untouched. (Caveat: a global wake
  flag at `[0x140dc050d]` read just before the load makes everything wake
  unconditionally when set — presumed 0 in normal play, unverifiable
  statically.)
- **28–30 `manifold_buffer_keep_*`** — the CCD manifold pointer array at
  `world+0x250` was freed and its size+capacity zeroed every substep
  (malloc/grow churn whenever CCD casts ran). Now the free is skipped,
  the pointer kept, and only the size zeroed; append logic reuses the
  allocation and the destructor still frees it.

Deliberately *not* shipped from that audit: sync-skip for `act==3` bodies
(risk: stale motion states in awake islands) and CCD save-scan skip
(tunnelling risk for pooled benefit) — both need population evidence
that isn't available offline.

Fully patched exe SHA-256 with hunks 1–30:
`f3f04f719298c092d1827f41b86335c5fb28f921b013edcea011725bd8e95bf8`
(verified on a copy: 61 bytes differ from the 24-hunk exe; trampoline,
cave and timer decode as designed; `--revert` restores pristine.)

**Disabled after testing (hunks 25–30):** the sleep/integration and
manifold-retention hunks above broke large-vehicle spawning in practice
(spawned plane missing with frozen parts; small spawns unaffected). They
are reverted to stock on the patched exe and marked `disabled=True` in
the patcher (excluded from default apply/revert status; usable via
`--only`). Current patched exe (26 active hunks):
`12df78305bc91df463618e244e22c114755ecc316a113caff96264fa9b07412c` —
plane spawns whole and settles normally with this set.

**Disabled after testing (hunk 33, `sync_skip_act3`):** tried skipping
`act==3` bodies in `synchronizeMotionStates` (`cmp eax,5` → `cmp eax,3`
at `0x14013c126`); reverted and disabled — no measurable step gain and
rubber-banding risk on articulated vehicles. Current exe:
`713072f779a3bfa38099abe0f9525ac2b88f3440665bafbf93d9e5fcbc546696`
(28 active hunks patched, the 7 disabled hunks stock).

**Workbench load (hunks 34–35, `lookup_len_*`):** the case-insensitive
definition lookup (`0x1404d1310`, 36 callers incl. per-component creation)
copied and lowercased *both* the entry name and the sought name — two
allocs/copies/lowercase passes/frees — for every ring entry, only then
comparing lengths. A trampoline at the entry-reserve setup now compares
lengths first (`cmp entry_len,[sought+8]` in a cave at `0x140a8bb12`,
reusing the dead pad from the disabled integrate cave); on mismatch it
jumps straight to the loop's next-iteration tail with nothing allocated,
and on match the displaced reserve runs verbatim in the cave. Equal-length
entries keep the original semantics exactly. Current exe:
`fd996b9996562ab208058ee21e90592073c1e8847abca5708362ae0c528f5066`
(verified on a copy: only the trampoline + cave bytes differ; revert
restores pristine — note `--revert` on a mixed exe reverts active hunks,
disabled hunks were already stock).

**Registry lookup length pre-check (hunks 36–37, `registry_len_*`):**
the twin case-insensitive registry lookup (`0x1402b46b0`, called per file
by the load-view bodies — O(N²) allocs over a folder of N files when
entering the editor / opening the load menu) gets the same treatment:
lengths compared first in a cave at the dead pad `0x140a8bb36` (26 B,
preceded by `jmp *mem`); mismatch jumps to the loop's miss tail (nothing
allocated yet that iteration), match runs the displaced len-store/inc
and resumes at the reserve. Current exe:
`571f9cc2ab674c93ed90ad770e5e84ed22c4135b702d1953f1cc47c0a855dcf5`.

**Rebrand display strings (hunks 38–43, `brand_*`):** six short display
strings rebranded Stormworks → Physicsworks where ≥2 pad bytes after the
NUL made the +2 length safe: "Welcome to …" (loading text), "Shirt/Hoodie
…", "Xmas … 2", "… Early Access Launching:", "… Now Released!".
Deliberately untouched: functional/path strings (AppData path,
`/Stormworks/` folder, wide user-folder component), the standalone
`Stormworks` at `0x140c61ee8` and `Stormworks Logo` (likely asset-name
keys), `Xmas Stormworks` with 0 pad, and help-sentence occurrences
(mid-string, would need tail-shift hunks). Current exe:
`55274c0d0858fe8f1a54b7168bc7e0b07a0f0c0bec9f629514e143e831d131b4`.

**Loading disclaimer (hunks 44–45, `disclaimer_*`):** localized string
id 114 — registered at `0x1402578f6`, formerly "Welcome to Stormworks" —
now reads "PhysicsWorks is a heavy reworking of Stormworks, With the end
goal of making Stormworks a more playable and enjoyable game; By the
people for the people". The text lives in trailing `.rdata` raw padding
(`0x140d88c91`, 375 zero bytes to the raw section end; the preceding
import-name terminator is preserved) and the registration `lea` is
redirected to it (disp32 only). Note the older `brand_welcome` hunk
patching the original string bytes is now superseded by this redirect
for id 114's displays. Current exe:
`4c3b2cb259c56d25d0ad727a131a159bb992cead01b4178be6558b579ea7ec1a`.
Hunk 46 (`disclaimer_redirect_loading`) additionally redirects localized
string id 0x273 ("Loading...", single display site in loading-UI
construction at `0x14068ce24`) to the same storage, so the disclaimer
reads on the loading screen itself. The photosensitivity warning
(title id 0xaa0, body id 0xaa1, footer id 0xaa2) is fully stock again —
both the aa1 body redirect and the aa2 footer redirect were reverted
at the user's request. Instead, the Geometa splash texture itself
(`rom/graphics/studio_title.txtr`, TXTR fmt3 512×512) is replaced by
`rebrand_studio.py`, so the first screen on startup shows the disclaimer
in place of the Geometa logo, followed by the intact photosensitivity
warning. The replacement stays format 3 (full-mip-chain BC3/DXT5,
encoded via ImageMagick) and mirrors the stock file layout. Empirically
the splash (state 1) draws the rainbow cube from a different texture;
this file backs only the wordmark element below it, which samples just
the texture's bottom strip (~75px of 512, where the stock "GEOMETA"
wordmark sits) and displays it flipped vertically relative to file
space — hence the disclaimer is rendered into that strip, flipped
top-bottom in file space. (Earlier centred-text variants were outside
the sampled strip and never appeared; format-2/single-mip variants also
fail the splash sampler's mipmapped min filter, `[tex+0x54]=2` →
GL_LINEAR_MIPMAP_LINEAR.) Verified by cold-launch captures: cube →
disclaimer wordmark → photosensitivity warning → menu, no crash.
Rebranded texture SHA-256:
`b230ecdec4164c62e0a7cf9045aba1b85c0b1c981d8f54e6009cefe5ef4067ec`
(original `008dbbf533ef24a44b0ec91c21e835f81adc4c80e2399bd708db739f9bcbab44`;
`--restore` copies the `.pre-physicsworks.bak` backup back).
**Splash wordmark 2x (hunks `splash_wordmark_*`):** the wordmark quad is
built in `0x140899e40` (called from the splash tick with the studio
entry): x immediates +-1.0 and y-scale consts +-0.0771484375 (`.rdata`
0x140c796a8/0x140c7a810, referenced only there, verified by scan).
Doubling both (x to +-2.0, scale to +-0.154296875) enlarges the wordmark
2x with UVs unchanged; the cube (separate setters
0x140898e00/0x140899720) is unaffected. Verified by cold-launch capture
(wordmark ~340px wide at 1280x720, cube unchanged, warning intact).
Current exe: `9049fe4a4bb99e7ee243d3c07c932e561368f7046513fd2db8ff623a9cd22914`.

**Load-view temp2 borrow (hunks 44–46, `loadview_*_borrow`):** in the
three duplicated case blocks of load-view body `0x140681430`
(tmp/backups/preset), temp1 was a basename prefix copy of temp2 that was
then copied back into temp2 and freed. The borrow stubs truncate temp2
in place instead (len := basename len, NUL at `[basename]`, `r13` :=
temp2 ptr) and jump to the merge, eliminating temp1's alloc/copy/free
per listed file. Current exe: `03f2fb8a4021692dc6da8a5732d6c6af14cb6662532f18dd731681b6e1bdffee`.

**Title logo texture (`rebrand_logo.py`):** the title/loading logo is a
texture (`rom/graphics/ui/logo_d.txtr`, TXTR v3 format 2: 25-byte header,
then raw 2048×2048 RGBA stored bottom-up). `rebrand_logo.py` flips it to
display orientation, clears only the wordmark band, redraws
"PHYSICSWORKS" (DejaVu Sans Condensed Bold, white with the original
green drop-shadow sampled from the asset), and packs it back with the
header byte-identical. Icon pixels outside the band are verified
unchanged; `--restore` copies the `.pre-physicsworks.bak` backup back.
Rebranded texture SHA-256:
`5087f8a1d1bf1afda1f81f56b08a9108598bf91142f5efbdef08698d073d058e`
(original `e8e634b90204d9123c004c72062df5cab95985adb0015f4884feaa3be4209fce`).
Steam verify/update will overwrite both the exe patches and this
texture; re-run both scripts afterwards.

**Hook threshold raised to 30 s (hunks 31–32, `hook_limit_*_30s`):** after
hunks 5–6 first shipped, the stock 1000 ms limit proved too tight on this
machine — the default `default_railroad_signals` mission script
legitimately exceeds 1 s during spawn, aborted (state=2), and spawning
broke (`max execution time exceeded (1000ms) at line 41` in the server
console). Both hook-head compares (`cmp $0x3e8,%eax` at `0x1403903f8` /
`0x1405fedd8`) now compare against 30000 ms, so defaults complete while a
truly runaway callback is still bounded (at 30 s instead of forever). The
micro hook's stock 1000 ms abort is untouched. Fully patched exe SHA-256
(all 32 hunks): `7ddfbd8d9cf84f36e5056f56b631a0d461749a3f8a6a64daaa79f91dbd25c283`
(verified on a copy: exactly 4 bytes differ from the 30-hunk exe;
`--revert` restores pristine.)

## Multiplayer plan implementation (`08-multiplayer-fixes.json`, MP-01…79)

413 hunks (310 active, 103 disabled) implementing `plan_multiplayer.md` item-by-item
against this same `ef7b6b1e…` build, plus the attic (`plan_attic_fix.md`)
and space-seat (`plan_spacefix.md`) items it references. Every site was
relocated by fingerprint from the old-build findings and re-verified
instruction-by-instruction; trampoline caves are encoded in verified
padding (chained where a logical cave exceeds one pad — each chunk is
its own hunk, grouped under one UI feature). Verification standard:
pre-patch bytes exact at every VA, displaced instructions replayed
verbatim, cave decodes checked, no overlap with any shipped hunk
(active or disabled), apply→revert restores the pristine hash
(SHA-256 with only this file's 310 active hunks applied to the pristine
build: `1d563052bdccc9fbe429c3cafa22b918a50126f99d3cdd79da9d13178b43fbba`;
with the full default set across all files — 363 active hunks —
`2e707c093d7d13f7187a4fd72e768250c28c3e8ed0892b97660b28a07e7d5690`,
re-verified 2026-12-11 against a copy of the pristine `ef7b6b1e…`
backup: apply → `2e707c09…`, revert → `ef7b6b1e…` exactly. The five
MP-55 gate features were enabled the same day — see the MP-55 row —
which is what moved these hashes from the earlier
`95e82d31…`/`daf3a89a…`; the MP-02 cave relocations (same day, see
MP-02 row) moved them again from `09261f51…`/`ecfade0c…`.)
Runtime behaviour still needs the in-game smoke tests noted per item —
several items the plan itself flags as measure-first are shipped
**disabled** with the reason in the feature description.

Per-item disposition (feature ids are selectable in the UI/`--only`):

| MP | Disposition |
|---|---|
| 01 | Subset only: `mp01_refresh_clear` (clear-on-consume ends per-tick refresh churn). Full resync request/republish is protocol work — no c2s subtype exists to patch onto. |
| 02 | `mp02_divisor_persist` (active). Correction: stock *does* copy the setting to the task divisor when nonzero; the patch persists the validated value to `holder+0xca0` and routes NaN/invalid to the stored divisor. Group with `physics_divisor_60`; setting wins when present — do not select MP-02 if you want always-60. **Crash fix 2026-12-11:** caves 2/3/4 originally sat in padding gaps whose last 1–2 bytes overlapped live function entries (cave_4 overwrote the first byte of a vtable-slot-13 function → `EXCEPTION_BREAKPOINT` at world load, crash-verified). Relocated to verified entry-free gaps (`0x1404e360f`/`0x1404ec553`/`0x1404f314f`); a full-set audit (E8 targets + `.rdata` pointers + `.pdata` begins vs every hunk interior) is now clean. |
| 03 | `mp03_packet39_set_async` (active). Toggle located in holder-apply fn `0x1407f0e20` (not the s2c dispatcher); `sete al`→`mov al,1`. |
| 04 | `mp04_accumulator_phase_reset` (**disabled**, needs runtime A/B). Bullet already discards clamped excess; cave zeroes only the remainder phase at cap events. Does not equalise discarded sim-time — MP-05 is the real gate. |
| 05 | `mp05_sim_profile_bit` (**disabled** hard gate). Spare handshake bit3 = "MP-05 hunks applied"; patched hosts reject bit3-clear clients (reason 7). Enable only bundled with the physics hunks when you want same-profile-only MP. Stock dedicated servers cannot detect patched clients. |
| 06 | No patch: authoritative repose is a 5-point protocol change; sync-grace blocked (no safe spare per-character timestamp slot found). MP-05 bit3 is the capability flag a future protocol version would use. See `plan_spacefix.md` addendum. |
| 07 | `mp07_lookup_linear_fallback` (**disabled**, Med): binary-search miss falls back to bounded linear scan. Wire reachability of unsorted rings is unproven (traced producer is a crafted disk save). Truncated-history abort assessed infeasible as a clean byte patch. |
| 08 | `mp08_delta_fail_guard` (active): applier literal-overrun → fail-clear; consumer + twin skip populate/copy-back on `temp.len==0` (no cache wipe; twin no longer flips to state 5). |
| 09 | `mp09_stream_short_guards` (active subset): truncated count → 0 in nested/outer readers; string16 oversize skip + stale-byte exit. Full error-flag redesign documented not patcher-feasible. Corrections: wire14 `+0x108` *is* written in this build (no patch); cost/int-ring counts already exit cleanly; F-P15-style per-element cave rejected (re-reads short stream). |
| 10 | No patch: this build already caps `plain_len` (`0x0fffffff` + `(in+0x3c)*0x410`), NULL-checks, and compares produced length in wrapper and both twins. |
| 11 | `mp11_seafloor_copy` (active). |
| 12 | `mp12_peer_found_flags` + `mp12_peer_flag_store` (active): found-path flag update; four s2c wire flag stores NOP'd (host sole writer via gated paths; display staleness is the cost). Disconnect-removal sub-item not relocated (wire numbering shifted) — documented. |
| 13 | `mp13_set_loaded_dedup` (active): presence scan transplanted from the admin-scan exemplar; found path sets `[rbp+0x28]` and skips the push. |
| 14 | No patch: queueing a second vehicle-load reaches destroy-old-task on a live task (UAF race). Needs a source-level pending flag. |
| 15 | `mp15_mod_recv_binary_mode` + `mp15_mod_send_binary_mode` (**disabled — crashes the client at startup**, bisected live 2026-12-10: `invalid_crt_parameter` in the `_fsopen` path at ~0.5 s uptime; lea targets verified correct, so this CRT's open path rejects the retargeted mode strings empirically. Do not enable). Empty-file creation + dropped-file logging remain source-level regardless. |
| 16 | `mp16_template_clamp` (lookup-level clamp-to-0 — NULL return proved unsafe, all 13 callers deref), `mp16_gateobj_null`, `mp16_remote_lane0..3` (active). |
| 17 | No new patch: existing 30 s hunks verified at the installed sites; per-tick slicing is source-level. |
| 18 | `mp18_lua_mem_cap` (**disabled**): 256 MiB per-VM budget cave is an assumed value and `totalbytes` lags a GC cycle — smoke-test largest workshop saves first. |
| 19 | `mp19_save_head_deadline` + `mp19_save_tail_deadline` (active): 120 s `time_ms` deadlines, abandon-on-timeout, never delete a live task (both waits). |
| 20 | `mp20_http_micro_deadline` + `mp20_http_sibling_deadline` (active): exactly 2 ring spins exist in this build; 15000-iteration bound → stock close exits. Other cited sites are already-bounded polls. |
| 21 | No patch: retry loop absent — voice receiver rewritten to single-shot Opus decode in this build. |
| 22 | `mp22_update_spin_sleep` + `mp22_tickrate_clamp` (active): spin→`Sleep(remaining)` (stock 16 ms timing preserved); publisher clamped ≤240. |
| 23 | Barrier defer-counter **not encoded** (counter storage VA unverified — a guessed BSS dword could crash; needs a real field = source). Autosave reset loops documented (no dirty flag); explosion passes already count-gated. |
| 24 | `mp24_session_tick_cap40` (active, 1 byte: cap 10→40; full-world serializer still once/tick). Estimator O(n²) is source-level. |
| 25 | Attic F1 refuted (see dedup note above — dead code + 2 cave bugs, hunks stay disabled). F2 sent-set (`attic_f2_tile_sent_set`, incl. the 2026-12-11 writer dedup-hit sent-clear pair `attic_f2_writer_hit_clear_*` — without it a re-request after unload would never re-send), F4 budget (`attic_f4_tile_budget`), F3 backoff/guard (`attic_f3_tile_resend`) encoded **disabled** pending attic §5 runtime counters. F5 source-level; F6 needs §5 tests. |
| 26 | Time-slicing still infeasible (no resume state; busy byte would strand receivers). Lock+admin gate now encoded **disabled** (`mp26_mod_dump_lock_gate`, drain head walked 2026-12-11: `r13`=peer record, admin byte `+0x19a`, deny leg `0x1408b3d52`; stock pair = no-op unless host sets `settings_menu_lock`). Needs a runtime join test before enabling (locked-host non-admin join must fail cleanly, unlocked joins unaffected). |
| 27 | `mp27_join_alloc_floor_exit` (**disabled**, provisional): do-not-shrink documented (smaller alloc truncates handshakes); NULL-wrapper callee handling unverified. |
| 28 | `mp28_prepare_ring_retain` (active, in-place); `mp28_submitter_skip_busy` (**disabled** shape — done-check destroys the new task; null-case je correctly targets the store path). |
| 29–31 | No patch: lock narrowing needs dynamic thread-ownership readouts first; Lua `onTick` remainder needs source-level `TValue*` caching. |
| 32, 34 | No patch: explicitly measure-gated in the plan (do not patch blind). |
| 33 | `mp33_http_pool_cap` (active ×2 twins): submit drops at pool depth ≥16, no alloc/spawn. |
| 35 | `mp35_reassembly_adopt` (active): adopt-on-empty cave sets `expected:=seq`. Alloc-null sub-item already safe in this build (reserve helper fails safe) — no patch. |
| 36 | `mp36_queue_cap_64mib` (active ×2, 1 byte each): 256 MiB → 64 MiB (32 MiB assessed too tight). |
| 37 | `mp37_liveness_state3_guard` (active subset). Correction: no ns/ms clock mixing exists (same ms clock end-to-end) and NOP-ing the intake stamp would self-teardown clients at 60 s — **do not** apply that variant. Completed-only stamping documented source-level (host sketch ready if harness measures it). |
| 38 | No patch: 10 div sites relocated (plan said 11); mask trampolines designed but deliberately not shipped (~0.1% core for a wrong-slot desync risk). Mutex/swap-remove fixes are source-level. |
| 39 | `mp39_enqueue_mask` (**disabled** optional): mask cave encoded; ticket lock dominates, measure first. |
| 40 | No patch: empty-flush skip already exists in both flushes in this build. Producer-side envelope minting is the remaining cost (source-level). |
| 41–43 | Documented: relay leg + copy sites pinned; delta-builder site not cheaply relocatable (311 size candidates). Source/measure-gated. |
| 44 | Already shipped before this set (`steam_ticket_pump`). |
| 45 | `mp45_peer_cap_accept_clamp` + `mp45_peer_cap_begin_host_clamp` (active). Limitation: tile-editor/restart paths that never write the cap still host with ctor default 10 — per-caller config stores are source-level. Dedicated `max_players` never reaches the handshake cap (static-closed in findings). |
| 46 | `mp46_session_key_collision` (active): advance-until-unused scan, 0 reserved. |
| 47 | No patch: network-thread `Sleep(1)` is cadence (confirmed); teardown-poll deadline cave rejected (expiry would fall into not-ready code). |
| 48 | `mp48_autosave_gate_ge1` (active, 1 byte). Interval-math clamp + player-list throttle not isolated in the merged tick fn — documented. |
| 49 | No patch: menu/texture budgets conditional on unverified caller frequency. |
| 50 | No patch: producers confirmed, **no reader found** in a bounded hunt (may hide behind vtable/indirect paths) — drain would be blind. |
| 51 | Shipped per-case where a safe transplant exists (MP-55/59 gates below); blanket fan-out rate limits need per-peer state (source). Input-replication batching documented. |
| 52 | No cap patch: no evidenced spare per-peer counter field to gate on (needs source). Finite lanes shipped under MP-53. |
| 53 | `mp53_health_finite`, `mp53_grenade_finite`, `mp53_coal_finite`, `mp53_axis64/65/66_finite` (active). Validator semantics note: stock vec3/matrix validators reject NaN only (Inf passes); f32 lanes use the stronger bitmask test. |
| 54 | `mp54_health_stamp` (active, pure stamp per plan carve-out), `mp54_recover_clamp` (active clamp-only [0,50]; flag=1 item check infeasible without inventory lookup — documented), `mp54_pickup_stamp` (**disabled**: legit producer flow not re-walked). |
| 55 | `mp55_gate_*` ×5 **enabled 2026-12-11**: the gate byte is config `settings_menu_lock` (default 0/unlocked — no ctor store; writers are the config loader by name, the settings toggle fn `0x1407fd7d0`, and the host→client sync in client dispatcher @`0x1408c4e30`). The cave pair replicates the stock gated-case pair verbatim (`lock==0 → allow; else peer+0x19a admin → allow, else deny`), with sender peer in `r12` from the dispatcher head lookup — so the gates are no-ops unless the host has locked settings, and legit non-admin flow is unaffected. 0x29 owner carve-out documented open (vehicle-owner field not in case window; insertion point pinned with r13-restore skip). |
| 56 | `mp56_meteor_count_clamp` (active, MAX=100). damage_raycast/weld/respawn limits documented (need ownership/rate state). |
| 57 | `mp57_voice_blob_cap` (**disabled**: legit frame bound unmeasured; 64 KiB conservative). Client half already mitigated in this build (gain [0,1] clamp, divisor ≥1, no retry) — no patch, and the old `+0x138` lane is *not* peer-controlled (do not "fix" it). |
| 58 | `mp58_qty_loop1_reject` + `mp58_qty_loop2_reject` (active); `mp58_wire14_destroy` (**disabled**, Med: completed destroy-cave design with slot-nulling; verify member offsets/destroy order at runtime first; ce338 site only). |
| 59 | `mp59_gate_fast_travel`, `mp59_gate_spawn_creature`, `mp59_ban_admin_immunity` (active). 0x23/0x24 already leg-2 peer-gated in this build — **no patch** (full-pair transplant would loosen bypass-mode). Chat `?`-commands already correctly gated — untouched. |
| 60 | No patch recommended: period field located (`[game+0xce7d4]`, ctor 10); global lowering worsens MP-41 O(P²). Per-subject adaptive periods are source-level. |
| 61–63, 65–77, 79 | Documented tiers (plan §13.3): snapshot interpolation, velocity-augmented sync, atomic input, lane split, prediction, interest management, acked baselines, quantized encoding, two-speed compression, sleeping-vehicle LOD, worker pool, event pooling, governor, tile prefetch bias, COW autosave, resumable mod transfer, diagnostics surfaces — all need source/protocol work + §11 measurements to tune; none is honestly byte-patchable. |
| 64 | `mp64_tick_backlog_5` (**disabled**): backlog cap 2→5 encoded pending MP-24-class measurement (catch-up cost vs slow-motion is a behaviour decision). |
| 78 | Operational: fewer players is the biggest lever (relay O(P²)); dedicated server over listen-host; `cleanup_vehicle`/`despawn_on_leave` on; same-build MP only until MP-05 lands. `physics_timestep` now actually persists via MP-02 when valid; dedicated `max_players` does not set the handshake cap (MP-45). |

Mixed-version rule (unchanged): until MP-02/04 land in the *game*, MP with
physics hunks active is same-build-only. MP-05 converts that from silent
divergence into an explicit join decision when enabled.

## Patch JSON files and the UI

### The files

`patches/hunks/` holds the whole patch set as data, one file per theme
(`01-lua.json` … `07-experimental.json`; the experimental file is the
disabled-by-default hunks). `apply_patch.py` loads them at import as
`HUNKS` (flat order fixed by each hunk's `index`), and `patch_ui.py` loads
the same files grouped by their `id`/`title`. To add a patch, write a new
JSON file (or append a hunk to an existing one) — no Python changes needed:

```json
{
  "id": "lua",
  "title": "Lua scripting",
  "notes": "See patches/README.md section 1.",
  "target_sha256": "ef7b6b1e688d13a0a8aeb70155ec972a36719deb0277d8540d4930af50e04df5",
  "features": [
    {"id": "lua_argqueue", "title": "Lua arg-queue smaller first allocation",
     "hunks": ["argqueue_min_capacity"]}
  ],
  "hunks": [
    {
      "name": "argqueue_min_capacity",
      "index": 0,
      "va": "0x140936429",
      "old": "438d1400b8200000003bd00f42d0",
      "new": "438d1400b8040000003bd00f42d0",
      "description": "Lua arg-queue first allocation 32*0xb8=5888 B -> 4*0xb8=464 B"
    }
  ]
}
```

Rules enforced by the loader (`apply_patch.load_patch_files`):

- `va` is an integer or `"0x..."` string; `old`/`new` are hex strings
  (whitespace ignored) of equal, non-zero length that differ.
- `context` spans (`{"va": ..., "bytes": "<hex>"}`) are verify-only: they
  must match in both states and are never written.
- `"disabled": true` hunks are unticked/excluded by default in the UI and
  CLI; tick/select them explicitly to use them (CLI: `--only NAME`).
- **`features`** group hunks into one selectable choice per logical fix —
  the UI shows one row per feature (86 features cover the 485 shipped hunks:
  e.g. `p41_null_guard` = both P41 hunks, `splash_wordmark_2x` = all six
  wordmark hunks, each trampoline+cave pair is one feature). A feature
  lists its hunk names (`"hunks": [...]`, same file); unclaimed hunks become
  solo features named after the hunk. A hunk may be shared by several
  features (disclaimer storage) and is de-duplicated on selection. A
  feature-level `"disabled": true` overrides the all-hunks-disabled rule.
  Feature ids work anywhere hunk names do in `patch_ui.py` selections
  (`--only p41_null_guard` applies both hunks); `apply_patch.py --only`
  remains hunk-level.
- Hunk `name`s and explicit `index`es must be unique across all loaded
  files; `index` fixes the flat ordering (give new hunks the next free
  index). Unindexed hunks sort after indexed ones, in file order.
- If files declare `target_sha256` they must all agree; that value (or
  `EXPECTED_SHA256` in `apply_patch.py` when none is declared) is the
  verified-build hash guard.
- **Overlapping hunks are refused when selected together.** A few cave
  hunks are parked in the same padding gap by different proposals (e.g.
  `integrate_skip_sleeping_cave` vs `tile_ensure_dedup_cave_a`, both at
  `0x140a4f816`); the UI warns about the pairs at load and both front-ends
  refuse a selection containing an overlap instead of letting one write
  silently win.

### The UI

```bash
python3 patches/patch_ui.py                                # GUI (tkinter, stdlib only)
python3 patches/patch_ui.py /path/to/stormworks64.exe      # GUI with exe preloaded
python3 patches/patch_ui.py --exe "$EXE" --check           # headless status
python3 patches/patch_ui.py --exe "$EXE" --apply --only argqueue_min_capacity
```

Pick your `stormworks64.exe` (or preload it — the **Auto-find** button, and
startup, locate it in your Steam libraries incl. flatpak/snap and secondary
library folders; `$PHYSICSWORKS_STORMWORKS_EXE` overrides), tick the
**features** (one row per logical fix; active ones are ticked by default,
disabled ones greyed and unticked; the detail pane lists each feature's
constituent hunks), search/filter by name or description, and use
**Check status**, **Apply selected**, or **Revert selected**. By default
Apply patches the **original exe in place**, first saving an untouched
backup of the original as `<exe>.pre-patch.bak` (the confirmation dialog
names both files); writing to a `-patched` copy happens only if you
explicitly tick *Write to a copy instead* — that path box stays
empty/disabled until then. Options mirror the CLI: allow-unknown-hash, and
write-to-copy when that box is ticked. A different patch set can be loaded by pointing the UI's
"patches dir" at it (Reload picks up JSON edits live), or on the CLI with
`--patches-dir DIR` / `--patch-file FILE` (repeatable) on either script.
With no display available, use the headless `--check`/`--apply`/`--revert`
mode above or `apply_patch.py` directly — the safety logic is shared.

**Pulling patch updates from GitHub:** the *Pull from GitHub* button (or
`patch_ui.py --pull`) downloads the latest `patches/hunks/*.json` from
[Cloud-121/PhysicsWorks](https://github.com/Cloud-121/PhysicsWorks) `main`
— no `git pull` needed to stay current. The downloaded set is fully
validated in a staging directory first (per-file schema, duplicate
names/features, one target hash) and only then installed atomically, so a
bad or partial download never touches your current patches; only JSON data
is fetched, never code. Install target: the currently loaded patch dir if
it is a real directory, otherwise `~/.local/share/PhysicsWorks/patches/`
(the embedded executable case). Override the source with
`PHYSICSWORKS_GITHUB_REPO=owner/repo` / `PHYSICSWORKS_PATCH_REF=branch`
(`GITHUB_TOKEN` is honoured for the API). Note the files must exist on
that branch — pushing `patches/hunks/` is what makes them pullable.

### Linux executable (GUI + CLI)

```bash
python3 patches/build_executable.py        # writes dist/PhysicsWorksPatcher
./dist/PhysicsWorksPatcher                 # GUI (default with no mode flag)
./patches/patch_ui.py "$EXE"               # same GUI straight from source (executable bit set)
```

The executable has a full CLI as well as the GUI — same file, mode flags
decide (exit codes mirror `apply_patch.py`: 0 ok, 2 mismatch/selection/load
errors, 3 hash-guard/write refusals):

```bash
./dist/PhysicsWorksPatcher --list                            # list features/hunks
./dist/PhysicsWorksPatcher --pull                            # download latest patches from GitHub
./dist/PhysicsWorksPatcher --version                         # patch-set summary
./dist/PhysicsWorksPatcher --exe "$EXE" --check              # status only
./dist/PhysicsWorksPatcher --exe "$EXE" --apply              # apply active hunks
./dist/PhysicsWorksPatcher --exe "$EXE" --apply --only argqueue_min_capacity
./dist/PhysicsWorksPatcher --exe "$EXE" --apply --output /tmp/copy.exe --allow-unknown-hash
./dist/PhysicsWorksPatcher --exe "$EXE" --revert             # undo
```

It's a single self-contained file (a zipapp with a
`#!/usr/bin/env python3` shebang) embedding the UI, the engine and
`hunks/*.json` — copy it anywhere, no repo checkout needed; an external
`--patches-dir`/`--patch-file` still overrides the embedded set, and in the
GUI the patch-dir field shows `(embedded patches in executable)` until you
Browse to a real directory. It needs `python3` + tkinter on PATH (same as
running from source). `dist/` is gitignored — rebuild after changing
`patches/*.py` or `patches/hunks/*.json`.

## Usage

```bash
EXE=/path/to/Steam/steamapps/common/Stormworks/stormworks64.exe

python3 patches/patch_ui.py "$EXE"                             # GUI: tick hunks, apply/revert
python3 patches/apply_patch.py "$EXE"                              # check only (read-only)
python3 patches/apply_patch.py "$EXE" --apply --output /tmp/copy.exe  # patched copy, original untouched
python3 patches/apply_patch.py "$EXE" --apply                      # patch in place; writes "$EXE.pre-patch.bak" first
python3 patches/apply_patch.py "$EXE" --revert                     # undo in place (backup file is kept)
python3 patches/apply_patch.py "$EXE" --apply --allow-unknown-hash # after a Steam update, if patterns still match
python3 patches/apply_patch.py "$EXE" --patches-dir DIR --apply    # load patch JSON files from DIR instead
```

In-place apply refuses to overwrite an existing `.pre-patch.bak`, and
refuses to modify anything under `/root/stormworks-re/game/` (the read-only
analysis copy, per `GOAL.md`). Tests (synthetic PE, no game files needed):

```bash
python3 -m unittest patches/test_apply_patch.py patches/test_patch_ui.py -v
```

## Risks / notes

- **Not runtime-tested.** The game is Steam-gated and couldn't be launched
  from the analysis environment, so verification is byte- and
  disassembly-level. Please smoke-test: launch, open a mission/character
  editor (hunk 2), and run a script using http callbacks (hunk 1). If
  anything misbehaves, `--revert` restores the original hash exactly
  (verified on a copy).
- **Steam will overwrite this** on verify-integrity / update. Re-run
  `--check` after updates; addresses will likely need re-relocation again
  (the hash guard stops you applying to the wrong build by accident).
- Hunks 1–2 are performance-only: no gameplay, networking, save-format or
  anti-cheat-visible behaviour changes. Hunk 1 changes only allocation
  sizes/growth steps; hunk 2 removes a computation whose result was
  provably overwritten before use. Hunks 3–4 (P41) are no-ops if the
  "holder slots within count are never null" invariant always holds, and
  prevent a null dereference if it doesn't. Hunks 5–6 change behaviour by
  design: >1000 ms component/playlist Lua callbacks will now
  abort with an error (previously they hung the session forever); the
  microprocessor-script path already behaves this way in the shipped game.
  Hunks 7–8 reject creature spawns with template_id ≥ 105 (previously an
  out-of-bounds read / likely host crash); legit ids 0–104 are unaffected.
- Residual uncertainty (hunk 2): this relies on the AABB builder being a
  pure function of its out-buffer/box/transform inputs (as its name and
  every other call site indicate). If it secretly mutated its inputs, the
  first loop iteration in the original code would see that mutation; the
  count==0 path cannot (it exits immediately either way).
