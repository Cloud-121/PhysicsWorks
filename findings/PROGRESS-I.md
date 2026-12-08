# Worker I progress (threading/concurrency). Canonical file per FOCUS.md:
# /root/stormworks-re/PROGRESS-I.md (create/append dated sessions below).

## 2026-12-08 22:44 UTC
- What I looked at: first Worker-I session. Confirmed the check-in lead (pure spin in the
  c_application_state_game update-thread task at 0x1408496c0), then swept ALL callers of
  time_ms_since_start (0x140174e40) and time_ns_qpc (0x140174d60) for the same pattern, audited
  every direct Sleep/QPC call site in the binary, and mapped the thread-creation / job-queue /
  sync-primitive code that everything hangs off. Method (no Ghidra/REA, per FOCUS): pefile E8
  call-site scan + .pdata function attribution + Capstone 5.0.9 (installed to worker-I/pylib)
  backward-branch loop sweep over every containing function; every spin/poll below was then
  hand-verified instruction-by-instruction with objdump. A full `r2 aaa` (background,
  worker-I/r2_session1.r2/.txt) completed at 22:44 UTC exit 0 and cross-checks the sweep:
  r2 `axt` for 0x140174e40 = 169 sites, identical set to the E8 scan; for 0x140174d60 r2
  reports 546 but one is spurious (0x14046e618 actually calls 0x1401ac7d0 — verified by
  objdump), so the true count is the E8 scan's 545. r2 `aflj` (13,469 functions) names
  0x1408496c0 method.c_application_state_game::update_thread.virtual_8 (272 B, indegree 0),
  0x1405e6870 method.c_scene::update_thread_task.virtual_8, 0x14049a1f0
  method.c_scene_vehicle_body::threaded_tick_task.virtual_8, 0x14017d580 indegree 13 —
  all matching the .pdata attribution. Scratch:
  worker-I/{callsites.json, emap_time_ms.json, emap_time_ns.json, spin_sweep.py/.txt,
  spin_candidates.json, loop_tails.py/.txt, r2_session1.*}.

### Timers (confirming the lead, from disassembly)
- `time_ns_qpc` @ 0x140174d60 (0x140174d60-0x140174e38): QueryPerformanceCounter via IAT
  0x140a97078, frequency via QueryPerformanceFrequency (IAT 0x140a972d8) cached at 0x140d1ee40
  under TLS guard 0x140d06950; returns QPC * 1e9 / freq as int64 ns (const 1e9 at 0x140bb4b70).
- `time_ms_since_start` @ 0x140174e40 (0x140174e40-0x140174ec6): first call (guard 0x140d1ee38)
  caches base = time_ns*magic(0x431bde82d7b634db)>>18 at 0x140cff628; every call returns
  (int32)(time_ns*magic>>18 - base). NOTE: int32 truncation — values wrap after ~24.8 days of
  uptime, and callers compare with unsigned jb/jae, so wraparound is mostly benign but a caller
  doing signed compares would break. Names/signatures already settled in overrides.txt:10-11.
- Caller counts (raw E8 scan of .text, .pdata-attributed, all sites mapped, 0 unmapped):
  time_ms: 169 sites in 98 distinct functions (lead said ~97 — matches). time_ns: 545 sites
  in 277 distinct functions. No other call form exists (no FF15/indirect calls to either;
  0x1408496c0 and 0x1408e08d0 have 0 E8 callers — both virtual/tail dispatch, see below).

### CONFIRMED pure spin (the lead) — game update thread burns a core to 16 ms
- `c_application_state_game::update_thread_task` @ 0x1408496c0 (272 B; vtable slot data ptr at
  0x140b581c0, neighbours 0x14008fce0; B's Ghidra name alias: game_thread_update_loop).
  Skeleton: esi = time_ms() @0x1408496d5; lock sync block this+0xa0 (0x14095e8d0); CV-wait
  generation loop on CV at sync+0x50 (0x14095ec38 @0x140849729, while [sync+0x98]==snapshot);
  unlock (0x14095e8f4 @0x140849739); call game_state_tick_update_main 0x14084cc80 @0x14084975f;
  relock, incl [sync+0x98], wake CV (0x14095ebc4 @0x14084978a), unlock (@0x140849793);
  THEN the spin: `0x1408497a1: call time_ms; 0x1408497a6: sub eax,esi; 0x1408497a8: cmp eax,0x10;
  0x1408497ab: jb 0x1408497a1` (12 bytes, no Sleep/yield/pause/Wait in body).
- Facts that matter: (a) bound is 16 ms from the START stamp, not from work end — if the tick
  body takes >=16 ms there is no spin, if it takes 1 ms the thread spins ~15 ms; it runs every
  tick (~60x/s) for as long as the game state exists. (b) The mutex is NOT held during the spin
  (unlocked at 0x140849793, spin at 0x1408497a1) — so this is pure CPU/power/SMT-sibling waste,
  not lock contention. (c) Each iteration is a full time_ms->time_ns->QPC chain.
- Thread: this is an mm_thread_task virtual_8 dispatched from the task queue (push side is
  0x14017d580, below), i.e. a pooled worker thread, not the main thread.

### Sweep result: every other timer loop, classified
Sweep: for all 98+277 containing functions, every backward jump whose loop range contains a
timer call: 81 records = 49 distinct loop heads. Hand-classified by loop-tail test + head:

TRUE BUSY-SPIN / BUSY-POLL (no Sleep/Wait/yield in body) — in addition to the lead item:
1. 0x1408e08d0 loop head 0x1408e0b4c — bound 100 ms (cmp eax,0x64 @0x1408e0b53, jae exit
   0x1408e0f60; start stamp ebp=time_ms @0x1408e0b45). Body per iteration: time_ms, then drain
   predicates: 0x1401b1880(obj+0x248) and queue-pop 0x1408d7e60 on 8 sub-queues at offsets
   +0xc8,+0x08,+0x68,+0x128,+0x188,+0x1e8,+0x290 (any non-empty -> jne loop head). THREAD:
   MAIN thread — 0x1408e08d0 is tail-jmp'd from 0x14089c620 @0x14089c62a, which WinMain's loop
   calls @0x14089c361/0x14089c383. So the main/render thread can burn up to 100 ms spinning to
   drain event queues in this state (A's "state 3"). Worst-placed spin in the game.
2. 0x1408e08d0 loop head 0x1408e0e40 — bound 10 ms (cmp eax,0xa @0x1408e0e5b, jb head; start
   ebx=time_ms @0x1408e0e21, plus a redundant immediate second time_ms @0x1408e0e28 whose
   result is only used for the >=10 ms skip-out test @0x1408e0e2f). Body: predicate
   0x1401b19f0([rsi+0x9a20]+8); if false exit to work @0x1408e0e65; else time check and loop.
   Also main thread. (The two counter loops in the same function @0x1408e0ad0/@0x1408e0f10 —
   [rsi+0x9a54]+=0x10 + vtable+0x28 call per iter while < ebx — do real work per iteration;
   not idle spins, excluded.)

SLEEP-POLLS with a timer deadline (Sleep present, so not spins; listed for completeness):
3. 0x14023d320 (steam_get_auth_session_ticket_blocking) head 0x14023d410: Sleep(10) @0x14023d41c,
   deadline = start+0x1388 (5000 ms) @0x14023d3ff, polls byte [rsp+0x48] (ticket buffer filled
   by the Steam vtable call just before the loop).
4. 0x14027be90 (steam_sign_in_request_builder) head 0x14027c190: SteamAPI_RunCallbacks +
   Sleep(100) @0x14027c1ad, deadline = start+0x7530 (30000 ms) @0x14027c188, polls byte
   0x140cefad0 (auth-token-received flag).
5. 0x140190180 head 0x140190324: Sleep(10) @0x1401903d4 (tail jmp back to head), deadline =
   [rbx+0xdc]+edi @0x14019033e-346; per iteration calls 0x14018f3e0; on expiry sets
   [rbx+0xe0]=2, [rbx+0xf0]=7 and appends string "timeout" (0x140b86ac8) to [rbx+0xe8].
   Function/thread identity TBD (see Next).

SLEEP(1) POLLS WITHOUT TIME DEADLINE (found by auditing all 11 direct Sleep sites + the sole
Sleep-thunk caller; all are unbounded waits on a flag):
6. 0x140741cf0 scene_load_thread_task head 0x140742082: loop { SteamAPI_RunCallbacks
   (IAT 0x140a97bb8) @0x140742082; Sleep(1) @0x14074208d; } while ([rdi+0xbb550] != -1).
   Load thread. No timeout — hangs forever if whoever sets [rdi+0xbb550]=-1 never does.
7. 0x1402e71c0 (G's c_microprocessor_lua_script.virtual_8; vtable slot 0x140b7a3c0) loop head
   0x1402e71e0, Sleep(1) @0x1402e7244: per ring item (ring at this+0x40, cap +0x48, count
   +0x50) waits until locked-flag getter 0x14017d0a0(item) is true AND [item+0xe0]!=0; index
   does not advance while sleeping. No timeout.
8. 0x140643060 loop head 0x1406432c0, Sleep(1) @0x140643395: identical template (ring item,
   0x14017d0a0 + [item+0xe0], Sleep(1), index frozen), then cleanup calls 0x1400b4fc0 etc.
   Function/class identity TBD.
9. 0x140777700 loop head 0x140777784, Sleep(1) @0x140777795: while ([r12+0x4a8] &&
   !0x14017d0a0([r12+0x4a8])) Sleep(1). Unbounded.
10. 0x140777700 loop head 0x140778440, Sleep(1) @0x14077848e: hand-rolled condition wait —
    lock mutex obj+0x10 (0x14095e8d0), read ebx=[obj+8], unlock (0x14095e8f4), if ebx==0
    Sleep(1) and retry from relock. Unbounded; exists despite a working CV in the same
    primitives library (see threading map).
11. 0x14084c850 loop head 0x14084c8b3, Sleep(r12d) @0x14084c8b6 (r12d=ebp+1, ebp starts 0, so
    Sleep(1) in practice): while (!0x14017d0a0([[this+0xce190]+0x4e0])) Sleep. Virtual method
    (slot data ptr 0x140b104b8) on a c_application_state_game-sized object (this+0xce190
    sub-object). Thread TBD. (B/H names for 0x14084c850 differ — re-derive from RTTI next.)

NOT polls (correct patterns / not spins):
- WinMain frame pacing @0x14089bf90 loop head 0x14089c330: computes remaining =
  (1000/divisor) - elapsed and calls Sleep(remaining) once via thunk 0x14017ca80
  (jmp [Sleep IAT 0x140a971b8]) @0x14089c378. This is the pattern the spins should use.
  0x14017ca80 has exactly ONE caller in the binary (this site).
- 0x1407b1fc0: single conditional Sleep(10) @0x1407b207e at function end (no loop).
- Direct-QPC audit (11 FF15 QueryPerformanceCounter sites, bypassing the timers): no spin
  loops. The one backward-jump hit (0x14016354a -> 0x1401634f3 in 0x140163430) is a shared-tail
  join, not iteration. These sites belong to a second profiling clock (below).

NOT spins — collection loops that merely sample timers per item (timer call inside a
for/ring loop; loop tail is index<count):
- Callback-dispatch family (ring of script items; per item: stamp [item+0x98]=time_ms,
  build callback-name string, dispatch 0x1401e6070(item+18, name, ctx), if dispatch returns
  false set [item+0x90]=5, push/pop record ring 0x1408d5520/0x1408d55f0): 0x1405d2c40 (four
  sequential copies), 0x1405d36b0, 0x1405d3840, 0x1405d42c0, 0x1405d4450, 0x1405d48b0,
  0x1405d4a70, 0x1405d4c10, 0x1405d4dd0, 0x1405d4f90, 0x1405d5150, 0x1405d5330, 0x1405d5510,
  0x1405d56f0, 0x1405d58a0, 0x1405d5ae0, plus same template at 0x140738d60/0x140738f50/
  0x1407391e0. Callback name strings verified: "onCreate" @0x140b9f160 (in 0x1405d36b0),
  "onCharacterPickup" @0x140b9f408 (in 0x1405d4a70) — these are Lua/script event dispatches.
- 0x1407425a0 loop @0x140743570: per-item time_ns pair @0x140743587/0x1407435ba, delta stored
  to [item+0xa0] around call 0x14059f180. Profiling overhead per item, not a spin.
- Large work loops with a timer sample inside (tails are index/state tests):
  0x1406be1b0 (22,900 B loop @0x1406bf250), 0x14085e920 (@0x14085e9a0), 0x140821660
  (@0x1408222b0), 0x1407e0530 (4 loops), 0x140584a80 (5 loops, time_ns profiling),
  0x14074e020 (@0x14074e2d0, inc/cmp [rsi+0x230]).

### Dead work in the callback-dispatch family (perf smell, verified in 2 representatives)
In 0x1405d36b0 per item: after dispatch, time_ms() @0x1405d3797 whose eax is overwritten by
`lea rax,[rbp-0x30]` @0x1405d379c before any read (result consumed nowhere), then the identical
"onCreate" string is built a second time (reserve 0x14017ca10 @0x1405d37b9, append 0x1409a1120
@0x1405d37d0) and immediately freed (0x1409b6ac0 @0x1405d37df) with no consumer. Identical
second block verified in 0x1405d4a70 (dead time_ms @0x1405d4b6c, "onCharacterPickup" rebuilt
@0x1405d4b9a and freed @0x1405d4bb4). Claim is scoped to: result-not-consumed + rebuild-and-free
in these two; the other ~17 family members share the template (same call sequence) but were
only sweep-checked, not line-verified. Likely a macro that stamps+names twice (e.g. TIMED_CALL
used for both dispatch and a discarded end-stamp); source-level fix, see Proposed fixes.

### Threading / concurrency map (partial, this session)
- Imports: CreateThread, WaitForSingleObject(Ex), CreateEventW/SetEvent/ResetEvent,
  Enter/Leave/InitializeCriticalSection(+Ex, AndSpinCount, TryEnter), SRW locks + condition
  variables (SleepConditionVariableCS/SRW, Wake(All)ConditionVariable, InitializeConditionVariable),
  SetThreadPriority, Suspend/ResumeThread, GetThreadContext/OpenThread. NO Interlocked* imports
  (atomics are inline intrinsics: `lock cmpxchg` @0x1401cc8e9, plain incl under mutex
  @0x140849780). NO SwitchToThread/Yield import anywhere — spins cannot yield except via Sleep.
- Direct CreateThread sites: only 4 FF15 sites: 0x1401cc4e8 (proc 0x1401ccb20, stack 0x80000),
  0x1401ccae2 (in 0x1401cca73, not yet dumped), 0x1401ccb7a (in 0x1401ccb20, proc 0x1401d11b0,
  stack 0x40000), 0x1409b7788 (CRT _beginthreadex helper region). Everything else is virtual
  thread-task dispatch (below), so worker count = number of queue-consumer threads, TBD.
- Job queue push: 0x14017d580(queue, task) — sets [task+0xb0]=1, locks queue mutex at
  queue+0x38, ring-pushes task (ring: buf +0x18, cap +0x20, head +0x24, count +0x28, grow via
  0x1408e2260), calls 0x14017d010(task,0), wakes CV at queue+0x90 (0x14095ebc4 @0x14017d631),
  unlocks. 13 E8 call sites in 12 functions (full list in session scratch; incl. vehicle-load
  enqueue @0x140549943, scene/vehicle tasks, and @0x1408e1271 inside 0x1408e08d0). The consumer
  pop/dispatch loop was NOT identified this session (next step).
- Virtual task entries (vtable+8 = run; slots verified by data-pointer scan):
  0x1408496c0 slot 0x140b581c0 (above); c_scene::update_thread_task 0x1405e6870 slot 0x140b8c960
  (mutex-guarded Bullet step via [scene+0xc0]+0x20 vtable+0x60, timestep logic per B — contains
  NO timer call, does not pace itself); c_scene_vehicle_body::threaded_tick_task 0x14049a1f0
  slot 0x140b4c7f8 (also no timer call). So pacing/spinning lives in the individual tasks,
  not in a shared dispatcher — each task author hand-rolled (or forgot) its wait.
- Sync primitives are MSVC STL-flavoured wrappers in 0x14095e6d0-0x14095f000 region:
  lock 0x14095e8d0 (xor edx,edx; jmp 0x14095e6d0), unlock 0x14095e8f4 (recursion [rcx+0x4c]--,
  owner [rcx+0x48]=-1, release via ops table [rcx+8]->[+0x18]), signal 0x14095ebc4, wait
  0x14095ec38; SleepConditionVariableCS FF15 sites @0x14095eb48/0x14095eb94 live inside the wait
  impl. Direct EnterCriticalSection use is confined to CRT thunks (0x14095c788/7b8/818) plus the
  thread-manager at 0x1401cc5ba (Enter @0x1401cc5d0 / Leave @0x1401cc6f0) and two game sites
  (0x14008e55f in 0x14008e33a, 0x140836d40 in 0x140836bd0). Locked-flag getter used by all the
  Sleep(1) polls: 0x14017d0a0(obj) locks obj+0x10, returns [obj+8]!=0, unlocks — i.e. every
  1 ms poll iteration also contends that object's mutex twice (lock+unlock).
- Supervisor thread proc 0x1401ccb20: WaitForSingleObject([obj+0x10], INFINITE); loop {
  call 0x1401ccbe0; SetEvent([obj+0x18]); CreateThread(proc 0x1401d11b0, stack 0x40000);
  if handle: WaitForSingleObject(handle, 0x7530=30000 ms) @0x1401ccb95; CloseHandle;
  SetEvent([obj+0x20]); WaitForSingleObject([obj+0x10], INFINITE) }. Identity of 0x1401d11b0 TBD.
- Suspicious: 0x1401cc8b0 (thread-manager singleton guard: checks [obj+0x70] started flag,
  [obj+0x6c]) does `lock cmpxchg ecx=1,[obj+0x68]`; on contention Sleep(0xea60=60000 ms)
  @0x1401cc8f5 then returns 0 — a one-shot 60-second sleep with no retry if another thread
  wins the cmpxchg. Success path @0x1401cc90d stores into [rdi+0x21dcb0]. Needs caller analysis.
- Second profiling clock (direct QPC, TLS slots): begin 0x140163430 / end 0x140163393 use a
  64-entry table at 0x140cbd320 indexed by TLS dword [gs:0x58]+8*4; per-slot recursion counter
  at +0x14, start stamp +0x10 = (QPC - [0x140cefa80]+0x10)*1e6/freq us->ms-ish, accumulated
  average at +0x0c. Threads with TLS slot -1 or >=64 silently skip profiling (js/jae early-out
  @0x140163478/481). No busy loops in either function.

### Proposed fixes (write-ups only — nothing patched, per GOAL)
- P-I1 (main one): 0x1408496c0 spin @0x1408497a1-0x1408497ab. Replace the 12-byte loop with a
  single Sleep(remaining): remaining = 16 - (time_ms()-start) computed once after unlock;
  if remaining>0 call thunk 0x14017ca80(remaining) (exactly the WinMain pattern @0x14089c378).
  Better still: timed-wait on the task's own CV (sync+0x50) with generation check — but the
  existing signal is only posted by the game thread itself, so Sleep is the low-risk fix.
  Why it helps: frees ~one core (minus tick work) continuously; removes QPC hammering.
  Risk: Sleep granularity ~1 ms (timer resolution) makes tick start jitter +-1 ms; the tick
  body already timestamps via ring buffer @this+0xce398 (per A) so drift should be tolerated.
  Does NOT change lock behaviour (mutex already released before the spin point).
- P-I2: 0x1408e08d0 polls @0x1408e0b4c (100 ms) and @0x1408e0e40 (10 ms) on the MAIN thread.
  Add Sleep(1) at loop tail (or proper CV waits on the 8 queues / predicate object — larger
  change). Sleep(1) version risks +~1 ms latency on queue drain in that state only.
  Pseudocode: do { ...existing predicates...; Sleep(1); } while (!done && elapsed<bound);
- P-I3: Sleep(1) flag polls (items 6-11): replace hand-rolled unlock+Sleep(1) at 0x140778440
  and the 0x14017d0a0 getter polls with CV waits on each object's existing mutex/CV pair
  (lock at obj+0x10 already exists; CV would need adding at +0x50-style slot per sync-block
  layout). Medium risk: setter sites must signal; getter currently takes the lock, so a CV
  version can reuse the same mutex. At minimum, raise Sleep(1)->Sleep(5..10) as a stopgap
  where latency is not critical (scene-load completion, item-ready waits).
- P-I4: 0x1401cc8b0 Sleep(60000) contention path: loop the cmpxchg with short Sleep/retry or
  return after bounded retries instead of one 60 s sleep. Risk: callers may assume 0 = "not
  mine, never will be"; needs caller audit first.
- P-I5: callback-dispatch dead work (0x1405d36b0 @0x1405d3797/37b9-37d0 and family): delete
  the second time_ms stamp and second identical name-string build/free per dispatched item.
  Saves 1 QPC + 1 string alloc/build/free per item per dispatch. Risk: if the second stamp
  was intended to record end time into [item+0x98], deleting changes that field's meaning —
  check readers of [item+0x98] before applying (the stamp at entry @0x1405d3728 is stored;
  the second is provably unread in the two verified functions).
- P-I6: 0x140741cf0 unbounded Sleep(1) completion wait @0x140742082: add the same style of
  deadline as items 3-5 (or an abort flag check) so a wedged loader thread cannot spin at
  1 kHz forever. Risk: choosing the deadline needs product knowledge (long loads are legit).

### Exact next step
1. Identify the job-queue CONSUMER (pop + vtable+8 dispatch loop) and count worker threads:
   dump 0x14017d010 (called on push), find pops of 0x1408d7e60 outside 0x1408e08d0, and dump
   the remaining CreateThread cluster 0x1401cca73 (SetEvent + 3x Wait + CreateThread) to see
   who spawns consumers and with what stack/priority. Also find queue-object constructors from
   0x14017d580 callers (e.g. 0x14059bca0 @0x14059bcf4, 0x140266330 @0x140266393).
2. Identify 0x1401d11b0 (supervisor-spawned thread proc: strings/xrefs/callees).
3. Name the TBD functions via RTTI COL pointers at vtable-8: 0x14084c850 (slot 0x140b104b8),
   0x1402e71c0 (slot 0x140b7a3c0, expected c_microprocessor_lua_script), 0x140643060 (check the
   0x140b7c028 pointer loaded @0x140643357), 0x140190180 (E8 callers + "timeout" xref context).
4. Reuse worker-I/r2_session1.txt (completed `aaa` + aflj/axt/pdf output) instead of
   rerunning analysis; if a fresh session needs it, `r2 -q -c 'aaa'` took ~5 min wall here.
   The objdump+Capstone method was sufficient for everything above regardless.
5. Readers of [script-item+0x98] (for P-I5 risk check) and callers of 0x1401cc8b0 (for P-I4).
