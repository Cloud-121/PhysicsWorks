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

## 2026-12-08 22:53 UTC
- What I looked at: second Worker-I session, executing session-1 "Exact next step" items
  1-3 and 5. Identified the job-queue CONSUMER and counted all worker threads, identified
  the supervisor-spawned thread proc, resolved every TBD function from session 1 via RTTI
  COL/TD names, and re-assessed P-I4/P-I5. Method: Capstone/pefile scripts
  worker-I/session{2,3,4,5}.py + dumps (session2_dump.txt 1464 lines, session3_dump.txt
  2008, session4_dump.txt 458, session5_dump.txt 170), cross-checked with objdump ranges.
  (session3.py died at the very end on a Capstone SKIPDATA `ins.operands` access in the
  +0x98 scan — routed around by the guarded session4 scan; all dumps before it were saved.)
  SYMBOLS-I.txt appended (21 lines, incl. a correction line for 0x1401ccb20); TYPES-I.h
  gained i_mm_string16 / i_mm_thread_task / i_thread_task_queue_v2 (0xf0).

### JOB-QUEUE CONSUMER FOUND: 0x14017d660 (489 B), spawned by ctor 0x14017d220
- Ctor `thread_task_queue_ctor` @0x14017d220(queue, name): zeroes std::thread member
  (+0x00 handle, +0x08 tid, +0x10 started), ring (+0x18 buf/+0x20 cap/+0x24 head/+0x28
  count/+0x30 current), inits mutex at +0x38 (0x14095e8a0, edx=2), mm_signal subobject at
  +0x88 (vtable 0x140b10258 = .?AUmm_signal@@, init 0x14095ebec at +0x90), stop byte
  +0xd8=0, name mm_string16 at +0xe0 (default "unnamed_thread" @0x140b84d88, then caller's
  name). Allocates 16 B param {queue, 0x14017d660} and spawns via CRT _beginthreadex
  wrapper 0x1409b771c @0x14017d313 (default stack). On failure calls 0x14095efb8(6).
- Consumer `thread_task_queue_worker_proc` @0x14017d660: first calls 0x14017cb00([queue+0xe0])
  = SetThreadDescription(GetCurrentThread(), name) (resolves kernel32!SetThreadDescription
  via GetModuleHandleA/GetProcAddress with strings @0x140b84db0/0x140b84c10 — so the names
  below are literally the Windows thread names). Loop: lock queue mutex +0x38; while
  count[+0x28]==0 { if stop[+0xd8] exit via unlock tail-jmp; CV-wait CV at +0x90
  (0x14095ec38 @0x14017d6f7) }; recheck stop; pop task = ring[head%cap] -> [+0x30],
  head=(head+1)%cap, count--; shrink/free ring when empty/halved (0x1408e2260 @0x14017d771);
  UNLOCK queue mutex @0x14017d77a; dispatch call [task vtable+8] @0x14017d786 (task run);
  then [task+0xb0]=0 @0x14017d78d; lock task+0x10, xchg [task+8]=1 @0x14017d7d9, signal
  task CV at +0x68 (0x14095ebc4 @0x14017d7e0), unlock; loop.
- Shutdown `thread_task_queue_shutdown` @0x14017d3c0: lock +0x38, [+0xd8]=1 @0x14017d417,
  signal CV +0x90, unlock, join via 0x14017ca90 @0x14017d436 (self-join throws), then for
  each still-queued task: [task+0xb0]=0 (write @0x14017d462 BEFORE taking task lock — see
  race note below), lock task+0x10, xchg [task+8]=2 (cancelled) @0x14017d4c0, signal task
  CV +0x68, unlock. Frees name buf + ring, resets head/count.
- Push side completed: `0x14017d010(task,state)` = lock task+0x10, xchg [task+8]=state,
  signal CV task+0x68, unlock — its ONLY caller is push 0x14017d580 @0x14017d625 with
  state=0 (corrects session-1 "push helper": it is the per-task state setter; push also
  sets [task+0xb0]=1). Proper CV waits exist and are used elsewhere: wait-complete
  `0x14017d120` (lock; while [task+8]==0 CV-wait +0x68) — 4 E8 sites incl. scene-load
  0x1407425a0 @0x140743651/0x140746711; wait-not-queued `0x14017cf50` (while [task+0xb0]
  CV-wait +0x68) — 13 E8 sites, mostly task virtual_0 dtors.
- CORRECTION to session 1: 0x1408d7e60 is NOT this queue's pop. It is a linked-list
  pop-and-dispatch (if [list+0x10]!=0: call [head vtable+8], unlink head/tail at
  [+0x00]/[+0x08], clear node +0x10/+0x18/+0x20, count--, call 0x1401ad130) whose ONLY
  caller in the binary is the main-thread state machine 0x1408e08d0 (7 sites @0x1408e0b86-
  0x1408e0c00, the 8 sub-queues of session-1 spin #1). The thread-task ring consumer is
  0x14017d660 above.

### Thread census (complete for stormworks64.exe .text)
- Spawn primitives: CreateThread IAT FF15 sites = exactly 4 in the whole binary
  (verified by full .pdata disasm scan, session5): 0x1401cc4e8 (crash supervisor, stack
  0x80000), 0x1401ccae2 + 0x1401ccb7a (crash-report child, proc 0x1401d11b0, stack
  0x40000), 0x1409b7788 (inside CRT _beginthreadex wrapper 0x1409b771c). That wrapper's
  E8 callers = exactly 2: queue ctor @0x14017d313 and mm_thread_object_start @0x14017cd1c.
  So every regular worker thread comes from one of those two spawners.
- Queue consumers (ctor 0x14017d220, 6 E8 sites, thread name = rdx arg, verified by lea):
  "http" embedded at mm_platform_base+0xa8 (ctor 0x1401bc440 @0x1401bc49f; push side
  0x140266330 @0x140266393), "vehicle_save" at c_vehicle_local_container+0x88 and
  "vehicle_tick" at +0x178 (ctor 0x140549540 @0x1405495a9/0x1405495bd), "physics" at
  scene+0x6798 and "streaming" at scene+0xbb908 (ctor 0x1405e6940 @0x1405e71c4/0x1405e7596),
  "state_transition" heap object 0xf0 B (0x1408e08d0 @0x1408e1193; previous object at
  state+0x9a38 is shutdown @0x1408e11aa + freed @0x1408e11b7 AFTER the new one is spawned —
  a fresh state_transition thread per state transition, old joined at transition time).
  Owner RTTI: http owner vtable 0x140b87988 TD='.?AUmm_platform_base@@';
  vehicle owner vtable 0x140b51298 TD='.?AUc_vehicle_local_container@@'.
- mm_thread_object threads (second system): start 0x14017ccc0 (only 2 E8 sites:
  0x14023e580 @0x14023e9df, 0x1402bd5a0 @0x1402bd672), proc `mm_thread_object_thread_proc`
  @0x14017ce20: SetThreadDescription([obj+0x78]), call [vtable+0] once, then loop { lock
  mutex obj+0x20; if byte[obj+0x70]!=0 {unlock; tail-call [vtable+0x10]} unlock; call
  [vtable+8] }. Base slot1 for BOTH mm_thread_object (vtable 0x140b115d8) and
  c_piracy_file_searcher (vtable 0x140b747d0) is the shared 12-byte Sleep(1) thunk
  0x14017ce10 (mov ecx,1; jmp [Sleep IAT]); slots 0/2 of both are shared `ret` 0x14008fce0
  (bytes c2 0000). Derived example: c_scene_ocean_wave_update_thread_object slot0
  @0x1402ba640 sets SetThreadPriority(GetCurrentThread(),1) @0x1402ba657 (the ONLY direct
  SetThreadPriority FF15 in the binary) then allocs 0x8000 buffers; its slot1 @0x1402ba880
  CV-waits (mutex+0x34180, CV+0x341d8 @0x1402ba8fa). Note mm_thread_task_set_priority's
  run @0x14017d200 also does SetThreadPriority(GetCurrentThread(),1) (hardcoded LOWEST,
  ignores fields) — the only other such site.
- Plus: main thread, crash supervisor thread + per-crash report child (next section).

### Crash library identified (0x1401cc130-0x1401d14ec region — NOT a thread manager)
- Shutdown/init context: init func 0x1401cc418 (cont. 0x1401cc4c3) sets
  SetUnhandledExceptionFilter(0x1401cc760), AddVectoredExceptionHandler(0x1401cc780),
  spawns supervisor thread. Singleton getter 0x1401cc130; huge singleton object
  (fields to +0x21dcb0, module table +0xffa00 cap 0x100).
- Supervisor proc 0x1401ccb20 (corrects session-1 name "mm_thread_supervisor_proc" —
  correction line appended to SYMBOLS-I): WaitForSingleObject([obj+0x10],INFINITE); loop {
  call 0x1401ccbe0 (write minidump); SetEvent([obj+0x18]); CreateThread(proc 0x1401d11b0,
  stack 0x40000); WaitForSingleObject(child,30000) @0x1401ccb95; CloseHandle; SetEvent
  ([obj+0x20]); Wait infinite }. One-shot variant 0x1401cca73 does SetEvent+0x18, Wait
  [obj+0x18] 60000 ms, Wait [obj+0x20] infinite, else same dump+spawn path.
- `crash_minidump_write_and_log` @0x1401ccbe0 (963 B): module-list snapshot into
  singleton+0xffa00[], log file at +0x21d120, MiniDumpWriteDump @0x1401cce03, WriteFile
  module lines. Only callers: supervisor loop + one-shot trigger.
- Child proc 0x1401d11b0 (18 B) -> `crash_report_json_build` @0x1401d0d90: builds JSON
  (project="stormworks" @0x140b91078, version="v1.15.27" @0x140b90280, summary, location,
  steam_id via 0x1401cbbe0, host "geometa.co.uk" @0x140b910c8) — crash upload thread.
  Parent meanwhile calls 0x1401d11d0 which shows MessageBoxW "Stormworks has crashed"
  @0x140b911a0 @0x1401d13a2.
- Handlers: 0x1401cc760 unhandled_exception (returns 1), 0x1401cc780 vectored handler
  (only for codes 0xc0000409/0xc0000374/0xc00000fd, skips if IsDebuggerPresent, then
  TerminateProcess(GetCurrentProcess(), code)), 0x1401cc7f0 terminate, 0x1401cc820
  pure_virtual_call, 0x1401cc850 abort, 0x1401cc880 invalid_crt_parameter (last four call
  guard then TerminateProcess(.,3)). Kind strings verified at 0x140b8e8c8/978/948/ea88/ea50/eb28.
- REVISED P-I4 (0x1401cc8b0): callers are ONLY those 6 crash handlers above (E8 sites
  0x1401cc76b/7c8/7fd/82d/85d/88d). Contention path Sleep(60000) @0x1401cc8f5 then return 0
  with no retry: in-context this is a second crash arriving while a dump is in flight —
  the process terminates anyway right after (TerminateProcess/return 1), so the 60 s is a
  deliberate-ish "wait for the first dump" serialization on a dying process, not a gameplay
  perf issue. Downgraded to info-only; do not "fix" without crash-team intent.

### TBD functions from session 1 — resolved
- 0x140190180 = `mm_http_manager_task::run_with_timeout_poll`: RTTI vtable 0x140b02390
  (2 slots only; slot0 0x1402665f0, slot1 this func; COL @0x140bc2370 TD
  '.?AUmm_http_manager_task@@'), 0 E8 callers (virtual/task dispatch only). It runs on the
  "http" queue consumer thread. Loop @0x140190324: if transfer ctx [rsp+0xb8]!=0 call pump
  0x14018f3e0, then time_ms check vs start+[this+0xdc] (@0x140190339-346); on expiry (and
  [this+0xe0]==0) set state=2, code=7 [this+0xf0], string "timeout" -> [this+0xe8]; else
  Sleep(10) @0x1401903d4 and repeat. So session-1 item 5 is a correctly-deadlined task poll
  on the http worker — not a spin.
- 0x140643060 = `lua_script_editor_close_callback` (non-virtual fnptr): NOT in any vtable
  (0 datptrs, 0 E8/E9 callers). Both script editors store it: microprocessor editor
  script_tab.virtual_8 @0x14064275d `lea rcx,[0x140643060]; mov [rax+0xd8],rcx` with
  rax=[editor+0x98], and `[rax+0xe0]=editor`; identical in playlist editor @0x14065fead.
  Inside: builds a local c_lua_script on stack (vtable ptr 0x140b7c028 loaded @0x140643357;
  RTTI TD '.?AUc_lua_script@@', slot0 0x1401e6770, slot1 0x1401e5ee0), calls its slot1
  @0x1406430ba, gets script object via [rdx+0x88]->[+0x68], then the session-1 Sleep(1)
  ring-wait @0x1406432c0 (wait locked_flag_test(item) && [item+0xe0]!=0, index frozen,
  Sleep(1) @0x140643395), then closes lua_State via 0x1400b4fc0 @0x14064330b. Invoking code
  for the [+0xd8] fnptr not yet found (next step) — thread is whoever runs that UI callback.
- 0x14084c850 RTTI: vtable 0x140b104a0 (COL @0x140b10498=0x140bf4210, TD
  '.?AUc_application_state_game@@'); this func is slot3 (byte offset 24, r2 virtual_24),
  slots = [0x14089b260, 0x1408497d0, 0x14084b0d0, 0x14084c850, 0x14084cbc0, 0x14008fce0...].
  Consistent with B's Ghidra name scene_render_flag_set (no competing SYMBOLS-I line added;
  B's name stands). Its head Sleep(1) poll @0x14084c8b3 waits locked_flag_test on
  [[this+0xce190]+0x4e0] then calls that object's slot0 with edx=1 and clears the slot —
  i.e. it drains a pending [this+0xce190]+0x4e0 task/object before proceeding.
- 0x1402e71c0 RTTI: vtable 0x140b7a3b8 TD '.?AUc_microprocessor_lua_script@@', only 4 slots
  [0x14038bfc0, 0x1402e71c0, 0x1402e8150, 0x1402e7740] — confirms G's naming/analysis; no
  competing line added.

### +0x98 (P-I5) update and other findings
- All 19 callback-family functions scanned for disp==0x98 (guarded scan, session4):
  41 accesses, ALL stores, zero loads. Per item exactly one dword store [item+0x98]=time_ms
  (the entry stamp, e.g. 0x1405d372d) plus in some members qword stores via [rax+0x98]
  (ring-record fields, different base). The dead second time_ms() (e.g. @0x1405d3797 in
  0x1405d36b0, @0x1405d4b6c in 0x1405d4a70 per session 1) is stored nowhere in-family.
  Remaining risk is only readers OUTSIDE the family (global scan still TODO).
- mm_string is 16 B ({buf+0, size32+8, cap32+0xc}; reserve 0x14017ca10 compares [rcx+0xc],
  doubles from 0x20) — this exactly fills queue+0xe0..0xef in the 0xf0 alloc; no overflow.
- Minor race note (no fix proposed): queue shutdown clears [task+0xb0]=0 at 0x14017d462
  without holding task mutex (lock taken later @0x14017d496 for the state=2 signal). The
  consumer thread has just been joined, and a queued task can only be on this queue
  ([+0xb0] gate), so no concurrent writer exists in practice; formally still an unlocked
  write racing with wait-not-queued readers (0x14017cf50 reads [+0xb0] under task lock).
- state_transition churn: every transition constructs a new queue thread (operator new +
  _beginthreadex) and joins+frees the old (0x1408e1193 construct -> 0x1408e11aa shutdown ->
  0x1408e11b7 free). New thread is spawned BEFORE the old is stopped (both briefly alive;
  push @0x1408e1271 targets the new one stored at [state+0x9a38]).

### Proposed fixes (updates only)
- P-I3 STRENGTHENED: do not just raise Sleep(1)->Sleep(5..10). The codebase already has
  the exact CV primitives: consumer signals every completed task's CV (task+0x68) after
  setting [task+8]=1 (0x14017d7d9/7e0), wait-complete 0x14017d120 and wait-not-queued
  0x14017cf50 are the drop-in replacements for the Sleep(1)+locked_flag_test(0x14017d0a0)
  polls in 0x1402e71c0 (c_microprocessor_lua_script dtor), 0x140643060 (editor close
  callback), 0x140777700 (@0x140777784/@0x140778440 hand-rolled mutex poll) and 0x14084c850
  head. Replace `while(!locked_flag_test(x)) Sleep(1)` with the CV wait on the same object
  (mutex +0x10 / CV +0x68 layout is identical for task objects). Risk: waiter must use the
  object's own mutex/CV pair — for non-task ring items ([item+0xe0] ready flag in lua
  dtors) verify the item is an mm_thread_task (size 0xb8, signal at +0x68) before swapping;
  otherwise add signal at the setter site. Saves 1 mutex lock/unlock + 1 Sleep(1) wakeup
  per poll iteration per waiting thread.
- P-I4 DOWNGRADED (see crash-library section): 0x1401cc8b0 Sleep(60000) is crash-path-only;
  leave unless crash team wants a bounded retry. No gameplay impact.
- P-I7 (new, low): state_transition thread recreated per transition (evidence above).
  If transitions ever become frequent (e.g. photo-mode toggling), reuse one queue object
  instead of construct/shutdown/free per transition. Risk: task ordering across the swap
  (old queue's destroy task must complete before new queue's create task runs — current
  construct-new-then-stop-old order may be load-bearing). Info-only for now.
- P-I8 (new, info): mm_thread_object base slot1 and c_piracy_file_searcher slot1 are both
  the Sleep(1) thunk 0x14017ce10; runner 0x14017ce20 therefore wakes ~1000x/s (lock mutex
  +0x20, check stop byte +0x70, unlock, Sleep(1)) for any instance running the base slot.
  Negligible CPU, but if c_piracy_file_searcher is ever enabled its slot0/slot2 are also
  empty `ret` — i.e. in this build that thread appears to do no search work at all (verify
  before claiming it is disabled anti-piracy; its start site is one of the 2 ccc0 callers).

### Exact next step
1. Contexts of the 2 mm_thread_object_start sites (0x14023e580 @0x14023e9df — likely
   c_piracy_file_searcher owner; 0x1402bd5a0 @0x1402bd672 — ocean wave object): read each
   (object field offsets + SetThreadDescription name string via [obj+0x78] assignment) and
   find the stop-flag (+0x70) setters + join/stop function for mm_thread_object (mirror of
   0x14017d3c0 for the queue system; check callers of a likely stop func near 0x14017ccc0
   cluster, e.g. dump 0x14017c6e0/0x14017cd90).
2. Find who invokes the [+0xd8] callback (0x140643060) — scan .pdata functions for
   `call qword ptr [reg+0xd8]` near editor classes (0x14064xxxx/0x14065xxxx) to pin its
   thread and invocation frequency (UI tab close?).
3. Global readers of script-item +0x98 dword: scan all functions for mem disp 0x98 loads
   (base != rsp/rbp), filter to item-class regions; closes P-I5 risk.
4. Confirm "http" queue push path: dump 0x140266330 around @0x140266393 to verify rcx =
   [mm_platform_base+0xa8] queue (closes the http-thread attribution loop).
5. Session-1 items still open: readers/writers beyond family for [item+0x98]; thread of
   0x14084c850's virtual_24 dispatch (find vtable+0x18 callers).

## 2026-12-08 23:08 UTC
- What I looked at: third Worker-I session, executing session-2 "Exact next step" 1-5 plus
  follow-ups. Completed the mm_thread_object lifecycle (start/stop/dtor censuses), identified
  every thread-object instance by Windows thread name, finished the queue-push census (which
  queue each of the 13 push sites targets), decoded the state-switch ring dispatch and
  virtual_24 (0x14084c850) in full, pinned scene_load's thread, checked the [+0xd8] editor
  callback invocation pattern, and closed the P-I5 risk question. Method: Capstone/pefile
  scripts worker-I/session{6,7,8,9}.py + dumps (5048/1545/840/288 lines), one full-text
  deduplicated pass (~75s) + two targeted passes; key sites re-verified with objdump.
  SYMBOLS-I.txt appended; TYPES-I.h gained i_mm_thread_object.

### mm_thread_object lifecycle (complete census)
- START `mm_thread_object_start` 0x14017ccc0 reachability, final: E8 x2 (network ctor
  internal @0x14023e9df; ocean start func 0x1402bd5a0 @0x1402bd672) + E9 tail-jmp x1 (game
  'update' thread: `lea rcx,[rbx+0xce1a0]; mov byte [rbx+0x331],1 @0x14084e284; jmp ccc0
  @0x14084e29f`, objdump-verified). 0 datptrs. No other call form exists.
- STOP `mm_thread_object_stop_and_join` @0x14017cd90 (120B, objdump-verified): RAII-lock mutex
  obj+0x20 (0x14095e8d0; error -> 0x14095ef7c+int3), `mov byte [rdi+0x70],1` @0x14017cde1,
  unlock, tail-jmp thread_object_join(obj+8). It does NOT signal any CV. E8 callers x3:
  network-object func 0x14023ea20 @0x14023ea34; game virtual_24 head @0x14084c885
  (rcx=this+0xce1a0, gated by [this+0x331]); ring-dispatch exit wrapper @0x14084df53
  (rcx+=0xce1a0, then [rdi+0x331]=0 @0x14084df5f, entry 0x14084df30 called @0x14084e300).
- Base DTOR `mm_thread_object_base_destructor` @0x14017cc60 (93B; corrects session-7
  "ctor?" guess): stores base vtable 0x140b115d8, frees name buf [obj+0x78] (0x1409b6ac0),
  zeroes size [obj+0x80], mutex cleanup 0x14095e88c @obj+0x20, aborts (0x1409b75b8+int3) if
  thread started ([obj+0x10]!=0). Callers x2: piracy dtor 0x14027d2f0 @0x14027d35d;
  game-cluster func 0x14089b2c0 @0x14089b5e2. The base CTOR is inlined in every derived
  ctor (vtable store, thread member zero @+8, mutex init edx=2 @+0x20, [obj+0x70]=0,
  name->[+0x78] via 0x14017b4a0, derived vtable store) — verified in network ctor head
  @0x14023e5bb-0x14023e60d, ocean ctor @0x1402ba411-460, piracy block in c_application_data
  ctor, game embed in 0x140899650.
- Ocean bespoke stop `scene_ocean_wave_stop_and_join` @0x1402bc8a0 (this=scene): gated by
  started byte [scene+0xb3bb8]; lock wave mutex (scene+0x7f940 = wave+0x20), set stop
  [scene+0x7f990]=1 (wave+0x70) @0x1402bc905, unlock; lock wave slot1 mutex (scene+0xb3aa0 =
  wave+0x34180), clear [scene+0x7f9a8]=0 (wave+0x88), signal CV (scene+0xb3af8 =
  wave+0x341d8) via 0x14095ebc4 @0x1402bc964, unlock; join wave thread (scene+0x7f928 =
  wave+8) @0x1402bc979; free [scene+0xa7a90]; clear started; cleanup calls. Callers x4:
  0x140831c70, 0x140899da0, 0x14089add0, 0x14089b730 (state teardown cluster). Lesson for
  P-I3: the codebase's own pattern for a CV-waiting slot1 is set-flag-under-mutex + signal
  its CV before join — cd90 alone would stall on such a slot1.

### Thread-object instances (all identified by SetThreadDescription name)
- 'network' = mm_network_api (vtable 0x140ba2e90, TD .?AUmm_network_api@@, slots
  [ret 0x14008fce0, 0x14018c650, 0x14018cab0]), embedded at c_application_data+0x280.
  Ctor 0x14023e580 (1177B): inlined base init, name 'network' @0x140b857d8, allocs a
  0xa00000 (10MB) buffer at [this+0x158] BEFORE the WSA check, then WSAStartup gated start
  @0x14023e9df (version word must be 1.1 else WSACleanup; start skipped silently on
  failure). Only ctor caller: c_application_data_ctor 0x14027a4e0 @0x14027a64b
  (rcx=this+0x280). Stop: cd90 from adjacent func 0x14023ea20.
- 'ocean_wave' = c_scene_ocean_wave_update_thread_object embedded at scene+0x7f920; ctor
  0x1402ba3f0 (name 'ocean_wave' @0x1402ba44c, slots [0x1402ba640, 0x1402ba880,
  0x1402ba710] — slot2 is a real func, not the shared ret). Start func 0x1402bd5a0
  (rcx=scene+0x7f920, sets [scene+0xb3bb8]=1 @0x1402bd6a5). Bespoke stop above.
- 'update' = update_thread@c_application_state_game embedded at game+0xce1a0 (ctor
  0x140899650: base vtable @0x14089975e, mutex @+0x20, name 'update' @0x140b15ab8 ->
  [+0x78] @0x14089979a, derived vtable 0x140b581b8 @0x1408997a7; slots [ret, 0x1408496c0,
  ret]). So the 16ms-spin task is mm_thread_object slot1 run by runner 0x14017ce20, NOT a
  queue task. Started/stopped via the [this+0x330]/[this+0x331] flag pair (see dispatch).
- 'piracy' = c_piracy_file_searcher subobject inside c_application_data (ctor block in
  0x14027a4e0: mutex+0x20 init, name 'piracy' @0x140b51af0 -> [+0x78], vtable 0x140b747d0
  store @0x14027a741). NEVER STARTED: the ccc0 census above is complete (2 E8 + 1 E9) and
  none targets it, so its slot1 Sleep(1) thunk never runs. Dtor 0x14027d2f0
  (SteamAPI_UnregisterCallback @0x14027d323, base dtor @0x14027d35d). This upgrades P-I8
  from inference to proven: in this build the piracy thread does not exist at runtime.
- c_application_data_ctor @0x14027a4e0 (801B) also stores vtables mm_application_data
  0x140affe68 and c_application_data 0x140b18bf0 (slot0 0x14027d2b0) — the app-data object
  owns both the network thread object and the piracy subobject.

### Queue-push census completed (all 13 sites of 0x14017d580, queue = rcx derivation)
- http (platform+0xa8): THREE sites share one throttled ring-dispatch template (time_ms;
  push only if now-[rsi+0x30] > 0x7d0=2000ms and [rsi+0x10]!=0; ring pop [rax+idx*8];
  push; cleanup 0x1408d2320): 0x140266393 (rcx=[arg2+0xa8]), 0x1402e72a0 (rcx=[rbx+0xa8]),
  0x14059bcf4 (rcx=[rbx+0xa8]). Ctor side verified: mm_platform_base ctor 0x1401bc440 puts
  queue at this+0xa8 with name 'http' @0x140b8698c @0x1401bc498. Closes session-2 next-4.
- vehicle_save (container+0x88): @0x140549943 (rcx=[rdi+0x88], in 0x140549660).
- vehicle_tick (container+0x178): @0x140549647 in container ctor right after queue ctor —
  pushes a boot task at container+0x268 whose vtable 0x140afc810 is
  mm_thread_task_set_priority (slot1 0x14017d200 = SetThreadPriority(LOWEST) one-shot:
  the vehicle_tick consumer thread is demoted exactly once at creation). Also
  @0x1404bd85e (rcx=r13 = entry-arg queue ptr, never written inside 0x1404bd460 —
  caller-supplied; task threaded_tick_task stored to vehicle-body field [rbx+0x14b0]).
- physics (scene+0x6798): @0x1407466ef in scene-load 0x1407425a0 — rcx=scene+0x6798,
  rdx=scene+0x66c0 (update_thread_task embed; verified field-by-field: float timestep
  [scene+0x6778] selected from {60.0,120.0,180.0} @0x140746664/678/697 -> task+0xb8,
  [0x6780]=scene+0x64d0 -> +0xc0, [0x6788]=[rbp-8] -> +0xc8, [0x6790]=1 -> +0xd0,
  [0x6888]=1). Scene ctor 0x1405e6940 constructs the task inline before the physics queue
  (@0x1405e71b6-71c4, task+0xb8 init 180.0f). Scene-load then CV-waits completion
  (thread_task_wait_complete_cv sites in same func, session 2).
- streaming (scene+0xbb908): @0x14077841a in 0x140777700 (rcx=[r8+0xbb908], r8=scene* arg;
  rdx=[this+0x4a8] task).
- state_transition ([state+0x9a38]): @0x1408e1271, @0x1408ef7d3 (as session 2).
- Unresolved: 0x140573e60 pushes @0x1405751b8/@0x140575296 (rcx=r12=[rbp+0x238], a
  caller-supplied stack-arg queue; tasks [r15+0x30]/[r15+0x28], r15=rcx holder) and
  0x140575680 push @0x140575969 (rcx=[rsp+0xc0]). Both called only from scene-build
  orchestrator 0x1405797b0 (@0x140579cc9/@0x140579de5). Queue identities = next step.

### 0x140777700 and 0x140741cf0 resolved
- `0x140777700` = scene-load helper (proposed symbol scene_load_ensure_streaming_task):
  args (this=rsi=sim+0x38 subobject, arg2 r13, scene* r8->r15, flag r9b, str* [rsp+0x20]).
  Early-outs: [0x140296940()obj+0x52]!=0 && byte[[[this]+0xbbb48]]==0 -> @0x1407784c0;
  [this+0x4f8]<300 && [this+0x4f4]!=0 -> same. Else: Sleep(1) poll old task [this+0x4a8]
  via locked_flag_test @0x140777784; alloc 0x170 task; store [this+0x4a8]; push to
  streaming queue @0x14077841a; hand-rolled mutex+Sleep(1) poll @0x140778440 (session 1).
  E8 callers x5: 0x140741cf0 @0x140742245, 0x1407425a0 @0x14074276a, 0x140790850
  @0x140790aad, 0x14084f550 @0x14084fd31, 0x14086dd80 @0x14086de68. 0 datptrs (non-virtual).
  Unexplained: the [rax+0xbbb48] read @0x14077774b (rax=[this]) — layout clue only.
- `0x140741cf0` scene-load: exactly ONE E8 caller, c_game_state_simulation.virtual_8
  @0x1407a3004 (rcx=sim+0x38, rdx=rsi ctx, r8=[sim+8], r9=[rbp+0x2ed8]) inline in state
  init (font/logo texture loads adjacent) -> runs SYNCHRONOUSLY on the simulation-state
  init thread (main/state thread), not on a loader thread. Its unbounded Sleep(1) loop
  @0x140742082 (session 1 item 6) therefore blocks that thread; completion field is
  [ctx+0xbb550]!=-1. P-I6 thread now pinned.

### State-switch dispatch + virtual_24 (0x14084c850) decoded; thread = main
- Ring dispatch `0x14084e2b0` (this = state-manager in c_application_state_game; ring buf
  +0x338, cap +0x340, head +0x344, count +0x348, current +0x350, idx +0x358/+0x35c):
  ret if idx unchanged; if current==[this+0xce190] && [this+0x331] -> stop-wrapper
  0x14084df30 @0x14084e300; call current slot4 (+0x20) @0x14084e321 (exit); advance ring,
  [this+0x350]=new @0x14084e347; call new slot3 (+0x18) @0x14084e363 (enter);
  [this+0x358]=newidx; if new==[this+0xce190] && [this+0x330] -> start-wrapper
  0x14084e0f0 @0x14084e429 (which reaches the [this+0x331]=1 + jmp ccc0 tail @0x14084e29f).
  Only E8 caller: c_application_state_game.virtual_48 (slot6 = 0x14084d380) @0x14084ddba;
  virtual_48 itself has 0 E8 callers (vtable+0x30 dispatch from the state manager = main
  thread, session-1 WinMain->0x14089c620->0x1408e08d0 chain). The two direct
  `call [rax+0x18]` hits elsewhere are NOT this dispatch (Steam context @0x1408441db;
  unrelated ring @0x14084e363 is this func itself).
- virtual_24 `0x14084c850` (876B; this, arg2=r15, arg3=r13) full decode: (1) if
  [this+0x331]: cd90 stop+join(this+0xce1a0) @0x14084c885, clear flag; (2) drain pending
  [[this+0xce190]+0x4e0]: Sleep(1) locked_flag_test poll @0x14084c8b3, call its slot0(edx=1)
  @0x14084c8ec, clear slot; (3) 0x14028d2d0 on subobjects +0x13528/+0x13648/+0x13768(arg2),
  0x14028b1a0(+0x133e0); (4) move pending lists [world+0x5c0]/[world+0x5b8] (while
  [e+0xe90]!=0: pop 0x1408d2320 at [e+0xe80] -> ring this+0xce5d0); (5) current slot4
  @0x14084ca5e; (6) ring elements slot2 (+0x10) @0x14084ca99; (7) 0x1406bccd0(this+0x360,
  ring), 0x1405e80d0(scene@+0x120c0, ring, arg3) @0x14084cabc, 0x1401e4070(this+0xcdca0);
  (8) Steam ctx slot+0x160, flag word from globals 0x140cfe3a8-ad, 0x14023ff80(arg3+0x280,
  flags), conditional 0x14023ed20/0x14023edf0 if [this+0xce390] (incl. setting
  0x140cef64f @0x14084cb40 — matches overrides.txt note). I.e. slot3-enter first QUIESCES
  the update thread on the main thread, drains, notifies; ring_dispatch then restarts it.
  SYMBOLS-I correction line added (element_activate) — evidence contradicts the old
  "render flag" reading; CONFLICTS process will adjudicate vs B's name.

### [+0xd8] editor callback invocation (probable, pattern-verified)
- Direct `call [reg+0xd8]`: 14 sites binary-wide, ZERO in editor cluster. Pass4 scan
  (same-base [+0xd8] load + [+0xe0] load + `call dest-reg` within 6 insns) found 5 call
  sites, all the identical pattern (objdump-verified x3):
  rax=[obj+0xd8]; if(rax){ rdx=[obj+0xe0]; rcx=rsi_val; call rax } —
  0x1408e1b3c (func 0x1408e1a40), 0x1408e1cac (0x1408e1bb0), 0x1408e202c (0x1408e1d20),
  0x14089e720 (0x14089e6e2), 0x14024ab6a. Object layout there: ring fields +0xb0 cap /
  +0xc0 / +0xc4 / +0xd0 idx / +0xd4 count, then fnptr +0xd8, ctx +0xe0.
  0x140643060's signature (rcx unused, rdx=ctx null-checked) matches call(rcx,ctx), and
  the editor stores (session 2: [editor+0x98]-obj +0xd8=fnptr, +0xe0=ctx) match this
  struct. If same struct type (not yet proven), the callback runs on ring-drain funcs in
  the state-machine (0x1408e1xxx) / WinMain (0x14089e6e2) clusters = main thread, at drain
  points. Next step: ctor-level type identity check.

### P-I5 risk closed (logic, plus scans)
- The dead second stamp cannot affect [item+0x98] under any reader scenario: its result is
  overwritten by `lea rax,[rbp-0x30]` before any read and stored nowhere (session 1,
  verified @0x1405d3797-379c and @0x1405d4b6c). Deleting the dead time_ms+string rebuild
  (P-I5) is semantics-preserving regardless of who reads the ENTRY stamp. Supporting
  scans: session 2 (in-family +0x98: 41 accesses, all stores); session 6/7 global dword
  loads: editor cluster has NO integer dword [x+0x98] loads (only movss float field in
  0x14064aaa0); 0x1407425a0 dword hits derive base via vtable+0xf0 call result +0x258
  field (@0x140743dfc ctx — different struct); session-8 signature scan (dword-load +0x98
  & +0xe0 same base) = 42 hits, all unrelated structs (incl. mm_network_api's own slot1/2
  +0x98 fields @0x14018c650/0x14018cab0). Entry-stamp external readers remain formally
  unknown but are irrelevant to P-I5.

### Thread census (final shape for this build)
- Main thread: WinMain pacing loop -> state machine 0x1408e08d0 (incl. ring_dispatch/
  virtual_48 state switches, synchronous scene-load calls, probable editor-callback drains).
- Queue consumers (1 thread each, SetThreadDescription name = queue name): http
  (platform+0xa8, dispatch throttled >=2000ms), vehicle_save (container+0x88),
  vehicle_tick (container+0x178, priority LOWEST via boot task), physics (scene+0x6798),
  streaming (scene+0xbb908), state_transition (heap queue recreated per transition).
- mm_thread_objects: 'network' (mm_network_api in c_application_data+0x280, WSA-gated),
  'ocean_wave' (scene+0x7f920, CV slot1, LOWEST), 'update' (game+0xce1a0; slot1
  0x1408496c0 = tick + 16ms pure spin). Plus crash supervisor/child (session 2).
  Never started: c_piracy_file_searcher. Gameplay total ~= main + 6 queue + 3 = 10 threads.
  Scaling: physics+streaming+ocean_wave per scene; vehicle queues per container.

### Proposed fixes (updates only)
- P-I8 UPGRADED to proven: piracy thread never started (complete ccc0 census). No action;
  do not spend perf effort there. (Its ctor/Dtor still run; Steam callback registered.)
- P-I9 (new, hang-risk audit): virtual_24 enter runs ON MAIN THREAD and (a) joins the
  update thread via cd90 — join latency = remainder of current tick+spin (bounded ~16ms
  +tick, presumably intended quiesce); (b) unbounded Sleep(1) drain poll @0x14084c8b3 on
  [[this+0xce190]+0x4e0] — if that object never flags, main thread hangs at element
  switch. Same shape as P-I6. Suggested: deadline+log+proceed (product call needed).
  Open question that decides (a)'s severity: who signals the update thread's generation
  CV (sync+0x98)? If the signaler is the main thread itself, a stop issued from main
  thread while update thread is CV-blocked could stall until a tick signal that will
  never come — verify signaler before concluding (see Next step 1).
- P-I10 (new, info): network thread start is WSA-gated inside mm_network_api ctor, after a
  10MB buffer alloc; on WSA failure the thread silently never starts (no log seen in ctor
  tail). Any future waiter on network completion must tolerate never-started.
- P-I3 note: any Sleep(1)->CV conversion must signal at setters; cd90-style stop without
  signal is only safe for slot1s that return promptly (ocean shows the signal pattern).

### Exact next step
1. Update-thread generation signaler: find writers of sync-block [this+0xa0+0x98] increment
   outside slot1 (scan gamestate cluster for inc/store disp 0x98 with base derived from
   game+0xce1a0+0xa0, and the CV signal 0x14095ebc4 callers on game+0xce240). Decides P-I9(a).
2. Queue identity for 0x140573e60/0x140575680: ctx at callers in 0x1405797b0
   (@0x140579cc9/@0x140579de5) to see what queue ptr is passed as stack arg [rbp+0x238].
3. [+0xd8] struct identity: ctor of editor [editor+0x98] object (in 0x140642200) vs ring
   struct ctor in 0x1408e1bb0 (cap field +0xb0 init) — promotes probable invoker to proven.
4. threaded_tick_task 0x14049a1f0 pacing: dump it; find self-repush or external re-push
   (only push site found is initial @0x1404bd85e) — vehicle tick scheduling loop origin.
5. mm_network_api slot1 0x14018c650 loop cadence (Sleep/CV/socket poll) — network thread
   wakeup rate; its dword [this+0x98] compares @0x14018c6c4 are its own fields.

## 2026-12-08 23:15 UTC
- What I looked at: fourth Worker-I session, executing session-3 "Exact next step" 1-5.
  Resolved the update-thread generation signaler question (turn-taking ticket gates, incl.
  a full census of the 104 CV-signal sites), the threaded_tick_task/physics scheduling
  origins, mm_network_api slot1 cadence, the streaming-task class, the pseudo-tile task
  class behind the two unresolved pushes, and the editor [+0xd8] callback's true invoker
  class. Method: Capstone/pefile scripts worker-I/session{10,11,12,13}.py + dumps
  (2279/2035/584 lines + session13 stdout), key sites re-verified with objdump
  (0x14018ca6a Sleep tail, 0x140642756 editor store, v48 flow 0x14084db96/0x14084ddba).
  SYMBOLS-I.txt appended; TYPES-I.h gained i_ticket_sync_block notes + i_mm_network_api.

### Update-thread signaler RESOLVED: ticket-gate turn-taking (decides P-I9a)
- The sync blocks are ticket gates (same pattern worker G documented for
  logic_event_queue_push 0x140236ed0): lock mutex+0x00; edi=[+0x9c] (submitted);
  [+0x9c]=edi+1; wait on CV+0x50 until [+0x98]==edi (target/notified catches up — i.e.
  the previous turn finisher signalled); unlock; work; lock; [+0x98]++; signal CV;
  unlock. CV wait 0x14095ec38 is UNTImed (no timeout arg; native call through ops
  table via stub 0x1409dcec0 `jmp rax`) and always returns 0.
- Slot1 0x1408496c0 entry wait is on game+0xce240 (= update_obj+0xa0; ctor verified
  0x140899650 @0x1408997bf-7ed: [+0x88..0x98]=0 tickmain args, mutex init edx=2,
  CV init, [sync+0x98]=0). External turn partners on +0xce240, all MAIN thread:
  game_state_request_dispatch 0x14084f550 (7 finish sites; `lea rbx,[r14+0xce240]`
  @0x14084f743/84fb54/84fcac/85003e; sole E8 caller 0x140869696 in
  game_state_tick_update 0x140869530, whose sole caller is v48 @0x14084d41a),
  v48 0x14084d380 itself (wait @0x14084daaa, finish @0x14084dbb2), and
  game_to_logic_event_submit 0x14086dd80 flag!=0 path (wait tail @0x14086ddfd,
  finish @0x14086de9d; callers: request_dispatch x4 + reload_scripts). So update
  thread and main thread strictly alternate turns on +0xce240; solo, slot1's own
  tail inc keeps target==snapshot and entry never actually blocks.
- Tickmain 0x14084cc80 additionally takes turns on game+0xce3e8 (wait @0x14084d027,
  finish @0x14084d09a; again wait @0x14084d26d / finish @0x14084d2ff) and
  game+0xce4b8 (wait @0x14084d18b, finish @0x14084d205) per tick. ce4b8 partner:
  game_state_fixed_step 0x14086a4c0 (`lea rbx,[r15+0xce4b8]` @0x14086bd98, finish
  @0x14086bf25) — which itself runs ON the update thread (sole caller tickmain
  @0x14084d0ee). ce3e8 partner passes the block to 0x14085f6a0 (lea [r13+0xce3e8]
  @0x140863033); that function's thread not yet pinned.
- P-I9(a) VERDICT: join is safe in the observed flow — v48's +0xce240 finish block
  (0x14084db96-0x14084dbc5) precedes the sole ring_dispatch call site @0x14084ddba
  in program order (objdump-verified), so counts are balanced (submitted==target)
  when main thread enters ring_dispatch -> stop-wrapper/virtual_24 -> cd90 join.
  Update thread then cannot be blocked at slot1 entry; it finishes tick+<=16ms
  spin, runner sees stop byte, joins. Residual risk: (i) update thread mid-tick
  at a +0xce3e8 ticket-wait whose partner turn is in-flight on main thread when
  join is attempted from any path other than post-finish v48; (ii) cd90 signals
  nothing (ocean pattern not applied here). Latent, not observed. See Next step 1.

### Scheduling origins (next-step 4 + physics)
- Threaded tick: c_scene_vehicle_body::threaded_tick_task 0x14049a1f0 (221B) does
  NOT repush and does NOT sleep (verified full dump): calls 0x14048d5b0 on
  body+0x738 with task fields +0xc8..+0x108, optionally 0x1402fd4e0/0x1402fbe90.
  Re-push origin: enqueue func 0x1404bd460 builds a FRESH task per call (vtable
  0x140b4c7f0), destroys the previous one at [body+0x14b0] via slot0 edx=1
  (scalar deleting dtor -> thread_task_wait_not_queued CV-wait = backpressure),
  stores, pushes to caller-supplied queue r13 (the vehicle_tick queue).
  Sole caller: 0x1405ebd20 world_tick_all_systems @0x1405ebee3, inside its
  per-vehicle ring loop (ring at scene+0x4990+0x320, entries with [e+0x10]==5).
  5ebd20's sole caller is 0x1407425a0 @0x1407462cb. Thread chain: tickmain
  (update) -> 86a4c0/86cfa0 (update) -> 7425a0 -> 5ebd20 -> pushes. So vehicle
  tick tasks are enqueued from the UPDATE thread once per vehicle per world
  tick; pipeline depth is exactly 1 per vehicle (destroy-wait on replace).
- Physics: push site 0x1407466ef is inside 7425a0, whose only callers are
  86a4c0 @0x14086adff/@0x14086b044 and 86cfa0 @0x14086d3fe — both update-thread
  (sole callers tickmain @0x14084d0ee/@0x14084cea0 respectively). So physics
  task is pushed and CV-waited (thread_task_wait_complete_cv sites in 7425a0)
  synchronously from the update thread per fixed step — the physics thread
  overlaps nothing on that path; it is a synchronous handoff (Bullet step on
  its own thread, update thread blocked meanwhile).
- Streaming task identity RESOLVED: alloc 0x170 @0x1407777a8, ctor 0x140794ef0
  stores vtable 0x140af9640 = c_game_save_thread_task (slot1 @0x1405f4c50).
  So the "streaming" queue (scene+0xbb908) runs game-save tasks in this build.

### mm_network_api slot1 cadence (next-step 5)
- 0x14018c650 (1117B): NO socket poll, NO recv. Per iteration: time_ms +
  0x14018c370(this,time); then THREE ring drains all under mutex this+0xb8:
  ring@+0x88 (count [this+0x98]) via 0x14018bbc0 per item; ring@+0xa0 (count
  [+0xb0]) via 0x14018a7a0; then global failed-session ring via accessor
  0x140189860 (singleton 0x140d00fa0, mutex +0x18 locked at @0x14018c90c while
  network mutex also held) matched against ring@+0x88, calling 0x14018afc0.
  Ends: unlocks, `mov ecx,1; jmp [Sleep IAT]` @0x14018ca6a (objdump-verified)
  — Sleep(1) tail-jmp back into runner. Cadence ~= 1000 wakeups/s idle
  (3 lock/unlock cycles + guard checks each), plus drain work.
- Contention: mutex +0xb8 is held across ALL per-item processing calls
  (0x14018bbc0/0x14018a7a0/0x14018afc0) for the whole drain — unlike the task
  queue consumer which unlocks before dispatch. Any producer locking +0xb8
  stalls for the full drain. Slot2 (on-stop, 0x14018cab0) drains leftovers via
  0x14018b930/0x14018a580 and frees both rings under the same mutex.

### Unresolved pushes (next-step 2): task class identified, queue narrowed
- Factory 0x140571f30 (only 2 callers: @0x140575251 in 573e60, @0x14057591f in
  575680) builds 0x108 tasks with vtable 0x140b92528 =
  c_pseudo_data_tile::thread_task_load_file_to_simulating (slots
  [0x140575a40, 0x140572130], 2 slots only). Both push funcs first build a
  0x930 context via 0x140570800 and push the 0x108 task to a caller-passed
  queue (573e60: r12=[rbp+0x238]; 575680: stack arg [rsp+0xc0] at push).
- Caller chain (all sole-caller E8): 573e60/575680 <- 0x1405797b0 (holder =
  scene-build ctx, rcx=rsi=ctx+0x1c8 sync block; 5797b0 itself ticket-turns on
  ctx+0x1c8 @0x140579831/0x14057996d) <- 0x1405891f0 @0x140589344 (loop x2,
  holder stride 0x270 at [rdi+0x40]) <- 5ebd20 @0x1405ec072 / 86a4c0
  @0x14086af7c / 0x1407b9e63. The queue pointer is a pass-through stack arg
  through 5891f0 (5891f0 copies incoming [rsp+0x100..0x188] to outgoing
  [rsp+0x20..0xa8]); call-site leas show scene subobjects (+0xbba08/+0xbaef0/
  +0xbade8/+0x1320/+0x17c8/+0x68a0...) but the specific queue slot was not
  pinned arithmetically. Pseudo-tile load tasks on a scene queue: streaming
  (scene+0xbb908) is the natural candidate but UNPROVEN — do not assert.

### Editor [+0xd8] callback (next-step 3): resolved, with a correction
- The 0x1408e1a40/1bb0/1d20 invokers belong to a DIFFERENT class:
  c_ui_element_dropdown_list_* (callers @0x14089ef3c/89f02a/89ef2a/89f005/
  89eed6/89f0d4 in virtual_152/160/184). Their this layout (cap+0xb0,
  16B-stride ring+0xb8, +0xc0/+0xc4/+0xc8, idx+0xd0) does not match the
  editor element.
- Editor [editor+0x98] element: factory 0x140263820 allocs 0x100, ctor
  0x14024a320 (final vtable 0x140af39b8; r2 RTTI slot0 =
  c_ui_element_point_button). Ctor zeroes [+0xc0..+0xf8] incl [+0xd8]/[+0xe0]
  @0x14024a499. Its callback is invoked from the fallthrough chunk at
  0x14024aa45 (call rax @0x14024ab80; guard [rbx+0xd8]!=0 after [rbx+0x90]
  ring-push logic; rcx=rsi=orig rdx arg, rdx=[rbx+0xe0]) — a point_button
  class UI dispatch function, entry <=0x14024aa2f (cmp [rcx+0xa0],0).
  Thread = UI dispatch = main thread (same cluster as dropdown virtuals).
  So session-3 "probable" is superseded: lua_script_editor_close_callback
  (0x140643060) runs on main thread from point_button dispatch, NOT from the
  8e1xxx dropdown invokers (those invoke dropdown_list objects' own callbacks).

### Proposed fixes (updates only)
- P-I9(a) DOWNGRADED to latent-risk: normal join path is balanced (see above).
  Optional hardening if hangs ever reported: in mm_thread_object_stop_and_join
  callers on the game object, signal the three ticket gates (+0xce240/+0xce3e8/
  +0xce4b8) before join (ocean pattern). No change recommended now.
- P-I11 (new): network mutex +0xb8 held across entire ring drains incl.
  per-item calls @0x14018c6e9/0x14018c809/0x14018ca09. Release per item
  (snapshot item, unlock, process, relock — queue-consumer pattern) or at
  least between the three phases. Risk: ring mutation during unlocked
  processing (items are removed under lock in current code; snapshot index
  edi must be revalidated). Also idle Sleep(1) at ~1000 Hz: sleep longer
  when all three rings empty (e.g. Sleep(5) or CV signal from producers).
- P-I12 (new, info): vehicle_tick depth-1 backpressure blocks the UPDATE
  thread mid-world-tick when replacing a still-running task (dtor wait in
  0x1404bd460 path). vehicle_tick consumer is LOWEST priority. If tick
  hitches correlate with many vehicles, consider skip-if-busy instead of
  destroy-wait. Needs product call; behaviour may be intentional pacing.

### Exact next step
1. Thread of 0x14085f6a0 (ce3e8 partner): callers census + does it run on main
   thread? Decides residual P-I9(a) risk (i). Also check for other ce3e8
   finish sites (inc [reg+0x98] with base lea [reg+0xce3e8]) outside cluster.
2. Queue slot for pseudo-tile tasks: trace 5891f0 incoming arg from 5ebd20's
   caller 7425a0 (its stack args at @0x1407462cb include [rsp+0x20]=r13 etc.) —
   map slot [rsp+0x160]/[rsp+0x180] of 5891f0-entry to a scene offset lea.
3. Parent function of chunk 0x14024aa45 (entry <=0x14024aa2f): dump preceding
   .pdata function to name the point_button dispatch method + its callers
   (invocation frequency of editor close callback).
4. Physics task body 0x1405e6870 already known no-repush; confirm 7425a0 does
   exactly 2 push+wait cycles per call (sites @0x1407466ef + waits) vs 1 —
   matters for fixed-step cost accounting (B/A area, threading angle only).

## 2026-12-08 23:22 UTC
- What I looked at: fifth Worker-I session, executing session-4 "Exact next step" 1-4.
  All four resolved. Method: Capstone/pefile scripts worker-I/session{14,15}.py + dumps
  (1638/798 lines), binary-wide lea census for the three ticket gates, stack-slot
  arithmetic verified in python (0x120c0+0xbb908=0xcd9c8). SYMBOLS-I.txt appended
  (5891f0 correction, 85f6a0 threading-evidence line supporting G's name, 24aa20,
  89b2c0); TYPES-I.h gained scene-embed note.

### ce3e8 partner thread RESOLVED: update thread (P-I9a closed)
- 0x14085f6a0 (36,652 B network-event ring dispatcher per G; A calls it
  network_outgoing_state_serializer_a — conflict already tracked by G, no entry in
  CONFLICTS.md yet) has exactly 2 E8 callers, 0 datptrs: 0x14086a4c0 @0x14086ad53
  (heavy loop: `while ([rbx+0xce300]!=0)` @0x14086ad64, pop ce2f0 front via
  0x14089d4d0 each iter) and 0x14086cfa0 @0x14086d343 (light loop, budget
  `r15d=min(10,...)` @0x14086d2c5). Both callers' sole caller is tickmain
  0x14084cc80 (@0x14084d0ee / @0x14084cea0) → both run on the UPDATE thread.
- Inside 85f6a0 the sole ce3e8 use is NOT a ticket turn: @0x140863033, gated by
  global 0x140cef64f==0 (jne skip @0x14086302d), it builds an RAII-style guard
  (`lea rdx,[r13+0xce3e8]; lea rcx,[rbp+0x150]; call 0x140175000` @0x14086303d-044),
  writes `[game+0xce3e0]=[r12+0x10]` @0x14086304f, then calls guard dtor
  0x1401750a0 @0x14086305d. No wait/inc/signal of the ticket counters. (175000/
  1750a0 pair not yet named — see Next step 2.)
- Binary-wide lea census for disp ce240/ce3e8/ce4b8 = 14 sites, all accounted for:
  ce240: 84f550 x4 (@84f743/84fb54/84fcac/85003e), 86dd80 x1 (@86ddaf);
  ce3e8: tickmain x2 (@84cffc/@84d242), 85f6a0 x1 (@863033), ctor 899650 (@8998c2),
  teardown 89b2c0 (@89b48e); ce4b8: tickmain (@84d162), 86a4c0 (@86bd98),
  ctor (@899915), teardown (@89b442). No other finish/wait sites exist.
- Ctor inits verified: 8998c2 (ce3e8) and 899915 (ce4b8) in 0x140899650 both do
  mutex init edx=2 (0x14095e8a0), CV init 0x14095ebec @blk+0x50, zero qword
  [blk+0x98] (covers submitted+target); [game+0xce3e0]=0x3c @0x1408998b8 precedes.
  Teardown 0x14089b2c0 destroys ce4b8 then ce3e8 (CV cleanup 0x14095ebdc @+0x50
  then mutex cleanup 0x14095e88c, @0x14089b442/@0x14089b48e sites); sole caller
  wrapper @0x14089b26f.
- VERDICT on P-I9(a) residual (i): CLOSED. ce3e8's only lockers are tickmain
  (update thread, self-turns) and 85f6a0's brief guard (update thread). ce4b8's
  partner is likewise update-thread (86a4c0, session 4). The only cross-thread
  gate is ce240 (main↔update), balanced by v48 finish before ring_dispatch.
  No main-thread path can stall joining on ce3e8/ce4b8. P-I9 downgraded to
  no-action (optional ocean-style signal hardening remains theoretical only).

### Pseudo-tile queue PROVEN: streaming (scene+0xbb908) in all paths
- 5891f0 forwarding is offset-identity: incoming caller-stack +0x20..+0xa8 loads
  ([rsp+0x100..0x188] after push5+sub 0xb0) stored back to outgoing
  [rsp+0x20..0xa8] for 5797b0. In 5797b0 (push8+sub 0xd8; caller+0x20 = current
  +0x140), slot caller+0x50 sits at [rsp+0x170]:
  - →575680 block: `mov rax,[rsp+0x170]` @0x140579c87 → `mov [rsp+0x40],rax`
    @0x140579c8f. In 575680 (push3+sub 0x60; caller+0x40 = current [rsp+0xc0])
    that is exactly the push rcx @0x140575961.
  - →573e60 block: `mov rax,[rsp+0x170]` @0x140579d77 → `mov [rsp+0x58],rax`
    @0x140579d7f. In 573e60 (rbp=entry_rsp-0x1d8; caller+0x58 = [rbp+0x238])
    that is exactly `mov r12,[rbp+0x238]` @0x140573f34, rcx at pushes
    @0x1405751b8/@0x140575296.
- Callers' slot+0x50 values: 5ebd20 path `lea rcx,[r13+0xbb908]` @0x1405ebfa4
  (r13=scene) → `[rsp+0x50]` @0x1405ec02b; 7b9d2c path `lea r14,[r9+0xbb908]`
  @0x1407b9d9c (r9=scene) → `[rsp+0x50]` @0x1407b9e22; 86a4c0 path
  `lea r14,[rbx+0xcd9c8]` @0x14086ae25 with rbx=game root (rcx saved @0x14086a51d;
  ring-current check `[rbx+0x350]` @0x14086ad88). Game+0xcd9c8 = scene embed
  game+0x120c0 (scene ctor call @0x140899721 in game ctor; cross-check slot+0x38:
  game+0x16da8 @0x14086aeca = scene+0x4ce8) + scene+0xbb908 = 0xcd9c8 (verified
  arithmetically). So pseudo-tile load tasks run on the 'streaming' consumer
  thread in every path; enqueued from update thread via 5ebd20/86a4c0.
  (7b9d2c-path thread still open — Next step 1.)

### Point-button dispatch parent RESOLVED: virtual_144 body chunk
- cont(0x14024aa45) is the body chunk of slot18 (+0x90) virtual_144, entry
  0x14024aa20 (vtable 0x140af39b8 slot18, verified by vtable dump). Head @24aa20:
  save rbx/rsi, push rdi, sub 0x20, `cmp byte [rcx+0xa0],0`; rbx=rcx(this),
  rsi=rdx(arg), rdi=r9; `je 0x14024ab8c` (shared ret epilogue) else FALLTHROUGH
  to 0x14024aa45 chunk. .pdata splits it (aa20-aa45 head, aa45-ab8c body,
  ab8c-ab9c epilogue). Callback invoke @0x14024ab6a-80: rax=[rbx+0xd8];
  rdx=[rbx+0xe0]; rcx=rsi; call rax — matches C's line (SYMBOLS-C:90, on-press
  semantics: pressed byte [this+0x1d] gate, id-ring pushes, handler [this+0x50]
  slot+0x108 call @0x14024aae0). Thread: main-thread UI dispatch, on-press only
  (not per-frame) → lua_script_editor_close_callback fires on tab-close click.

### Physics push/wait cycles in 7425a0 ANSWERED: 1 push + 1 wait per call
- Census (size 28,755 B): push 0x14017d580 sites = 1 (@0x1407466ef);
  wait_complete 0x14017d120 sites = 2 (@0x140743651 early, @0x140746711
  post-push); wait_not_queued = 0. Mode byte [r15+0xa68] (r15=ctx, [r15]=scene)
  selects which wait runs — they are complementary, never both:
  mode!=0 (async): early wait @743651 (gated [scene+0x6888]!=0, time_ns pair
  @743636/74365d around it), push @7466ef, post-push wait skipped (`jne
  0x14074675c` @7466fc). mode==0 (sync): early wait skipped (`je 0x1407437f5`
  @743612), push, post-push wait @746711 if [0x6888]!=0.
- Push block sits AFTER the big loop (backedge 0x140746219→0x140745a70 precedes
  push region @7466a2; 5ebd20 call @7462cb is also post-loop). Per 7425a0 call:
  exactly 1 physics push (task scene+0x66c0 → physics queue scene+0x6798,
  fields +0x6778 timestep float from {60/120/180} select @746664/678/697,
  [0x6888]=1 @7466ae) and exactly 1 wait. Depth-1 pipeline across calls in
  async mode (wait for previous at head of next call; overlap = inter-call gap
  in 86a4c0/86cfa0), fully synchronous in sync mode. Physics task body
  0x1405e6870 (205 B) re-verified: TLS-profiling lock pair, Bullet step via
  [[task+0xc0]+0x20 vtable+0x60] @0x1405e6906, no repush/sleep/wait.

### Proposed fixes (updates only)
- P-I9 CLOSED (see ce3e8 verdict). No change recommended; cd90 stop without
  signal remains safe on all observed paths.
- P-I13 (new, info): heavy network-event drain on the UPDATE thread is
  unbounded (86a4c0 loop @0x14086ad20, `while [game+0xce300]!=0`, one 85f6a0
  dispatch per ce2f0 node), while the light path (86cfa0) caps at 10/call.
  A packet burst makes the fixed step overrun its 16 ms window (spin then
  skipped — benign) and delays the physics push that follows in the same
  call. If tick hitches correlate with network bursts, cap the heavy loop
  like the light one (e.g. count/time budget). Needs A/G corroboration that
  unboundedness isn't load-bearing ordering; threading angle only.

### Exact next step
1. Thread of third 5891f0 caller path: func containing 0x1407b9d2c (call site
   @0x1407b9e63) — callers census; who enqueues pseudo-tile tasks besides the
   update thread?
2. Guard pair 0x140175000/0x1401750a0: callers census + bodies — confirm
   RAII sync-lock ctor/dtor semantics; count sites (other ticket gates may
   hide behind it). Also who sets [game+0xce190]+0x3c43 (set =1 @0x14086301f
   in 85f6a0; read as tickmain second-ce3e8-wait gate @0x14084d235).
3. Physics mode byte [ctx+0xa68] setters: writes in 86a4c0/86cfa0/7425a0 —
   when is physics async (deferred wait) vs sync? Decides real overlap.
4. Pseudo-tile task slot1 0x140572130 body: repush/wait/blocking on the
   streaming consumer? (streaming thread also runs save tasks — head-of-line
   blocking check.)

## 2026-12-08 23:28 UTC
- What I looked at: sixth Worker-I session, executing session-5 "Exact next step" 1-4.
  All four resolved. Method: Capstone/pefile scripts worker-I/session{16,17,18,19}.py +
  dumps (1178/210/259/107 lines; session17 included one binary-wide merged-func scan,
  ~152 s). SYMBOLS-I.txt appended (ticket_gate_guard_ctor/dtor, spawning virtual_48);
  TYPES-I.h gained i_ticket_gate_guard + world-ctx/game field notes. (Other workers'
  names for 0x140790850/0x1407b6060/0x140572130 already exist in their SYMBOLS files and
  are consistent with this session's evidence; no competing lines added.)

### 1. Third 5891f0 caller path RESOLVED: spawning virtual_48 on MAIN thread
- 0x1407b9d2c is not a function entry (0 E8/E9 callers, 0 datptrs) — it is the
  fallthrough body chunk of `c_game_state_spawning::virtual_48` @0x1407b9ce0
  (76 B head; r2 method.c_game_state_spawning.virtual_48; vtable slot datptr
  0x140bb1e78, slot +0x30 like game v48). Head: saves args, `mov rsi,rcx;
  add rcx,0x20; call 0x1401e4100`; reads global 0x140cef64f @0x1407b9d17,
  `jne 0x1407b9e9f` (shared epilogue); else falls into chunk @0x1407b9d2c
  (.pdata range 0x1407b9d2c-0x1407b9e9f) which builds the ~15 scene-subobject
  stack args (streaming queue -> [rsp+0x50] @0x1407b9e22) and calls
  5891f0 @0x1407b9e63, then 0x14054ba40([world+0x4990], [rbp+0x280]).
- Thread: v48 = state-manager dispatch slot (same as game virtual_48, session 3)
  = MAIN thread. So pseudo-tile tasks are enqueued from two threads: update
  (5ebd20/86a4c0 paths) and main (spawning-state entry, when cef64f==0).
  The 5891f0->5797b0->push chain runs synchronously on the enqueueing thread;
  only the task body runs on streaming. Note the spawning entry is gated on the
  same global cef64f that gates the ce3e8 publish in 85f6a0 (session 5).

### 2. Guard pair RESOLVED: ticket-gate RAII (ctor/dtor are the out-of-line ticket turn)
- `ticket_gate_guard_ctor` @0x140175000 (148 B; rcx=guard storage, rdx=sync
  block; r8 ignored — caller zeros it): [guard]=0; lock sync+0x00 via
  0x14095e8d0 (error -> 0x14095ef7c+int3); edi=[sync+0x9c]; [sync+0x9c]=edi+1;
  while (edi != [sync+0x98]) CV-wait CV sync+0x50 (0x14095ec38 @0x14017505b);
  unlock; [guard]=sync; return guard. Exactly the hand-inlined ticket
  acquire in tickmain (@0x14084d027 etc.).
- `ticket_gate_guard_dtor` @0x1401750a0 (98 B): if [guard]==0 return; lock;
  `inc dword [sync+0x98]` @0x1401750d0; signal CV+0x50 (0x14095ebc4); unlock;
  [guard]=0. Null-safe/reentrant-safe shape (double-dtor is a no-op).
- Census: E8 callers = 1 each, both in 85f6a0 (@0x140863044 ctor, @0x14086305d
  dtor, guard storage [rbp+0x150]). BUT dtor has 66 raw E9 tail-jmp sites in the
  non-.pdata region 0x1409e0000-0x140a97000 (0 covered by .pdata). Alignment
  proof (session18): linear decode from site-0x40 lands exactly on the jmp at
  sampled sites, preceded by cleanup pairs `lea rcx,[rdx+off]; jmp 0x1408dc680`
  then `lea rcx,[rdx+off2]; jmp 0x1401750a0` (@0x1409e1b48/4f, @0x1409e56fc/5703,
  @0x140a3131c/323) — i.e. generated exception-cleanup funclets for objects with
  an embedded guard at [rdx+off] whose ctor was inlined but dtor tail-shared.
  Ctor has 0 E9 sites. So "other ticket gates hide behind it" = yes, in inlined
  form everywhere (tickmain, 86a4c0, 5797b0 hand copies already catalogued), plus
  ~66 cleanup-only dtor uses whose acquire sites are inlined copies.
- [game+0xce3e0] semantics now pinned: ctor default 0x3c (session 5). Tickmain
  first ce3e8 turn (@0x14084cffc acquire, @0x14084d027 submit) then reads it:
  `eax=[ce3e0]; if (eax>1) r15d=eax; edi=1000/r15d` @0x14084d064-07c — a
  tick-rate divisor (steps/sec). Second turn (@0x14084d2a4) re-reads it into a
  fresh 0x10 alloc's +8 (overwrites 0x3c). 85f6a0 publishes [r12+0x10] (network
  event field) into ce3e0 under the guard @0x14086304f, gated cef64f==0 and
  only on the path where 0x14023f660 returned non-null (and then also sets the
  byte below). So a network event can retune the fixed-step rate at runtime.
- World+0x3c43 byte (world = [game+0xce190]): binary-wide disp-0x3c43 accesses
  in merged funcs = exactly 3: set=1 in 85f6a0 @0x14086301f (update thread,
  after the successful lookup, BEFORE the guard); cmp==0 skip in tickmain
  @0x14084d235 (update thread, gates the SECOND ce3e8 turn, also gated
  cef64e!=0 @0x14084d221 — cef64e is the adjacent global, distinct from cef64f);
  store sil in 0x1407b6060 @0x1407b8f0d. 7b6060's sole E8 caller is game
  virtual_48 @0x14084d572 (main thread, rcx=world, loop over ce600 queue via
  0x140694230 pops) — so the clear runs on MAIN. sil=0 at that case: esi zeroed
  at 7b6060 head @0x1407b60b7, rsi callee-saved across the event-type call, and
  the jmp-table case (table 0x1407b9208) is entered directly. Plain byte, no
  lock either side; ordering is provided by the ce3e8 ticket (set happens
  before 85f6a0's finish-inc; tickmain reads byte before its second submit).
  Race is benign: a stale read merely skips/defers the second turn one tick.

### 3. Physics mode byte [ctx+0xa68] RESOLVED: logic-event toggle on UPDATE thread
- ctx is rcx arg1 of 7425a0 (r15=rcx @0x140742625), and in ALL THREE call sites
  rcx = [game+0xce190]+0x38 (world+0x38 subobject): 86a4c0 @0x14086ad9e ->
  call @0x14086adff; 86a4c0 @0x14086b040 -> call @0x14086b044; 86cfa0
  r10=[rax+0x38] @0x14086d37e -> call @0x14086d3fe. (Earlier "rcx=rbx=game"
  reading was wrong — rcx is reloaded at @0x14086ad9e; verified session 17.)
- Neither 86a4c0, 86cfa0 nor 7425a0 writes [ctx+0xa68] (disp scans: 7425a0 has
  only the 2 cmp reads @0x14074360a/@0x1407466f4; the steppers have none).
  Binary-wide byte-write scan at disp 0xa68 = 4 hits; only one is on a
  sim-ctx-shaped object: 0x140790850 @0x14079347e `mov [r15+0xa68],al`,
  preceded by `cmp byte [r15+0xa68],r13b; sete al` @0x140793474/47b with
  r13d zeroed at head @0x1407908eb (callee-saved across the dispatch call,
  jmp-table case entered directly) — i.e. the case INVERTS the mode byte.
  Adjacent case copies event dwords [r12+0x280..0x28c] -> [ctx+0xa58..0xa64]
  (the four dwords just below the mode byte) and another stores [r12+8] ->
  [ctx+0x7d9]; [ctx+0]=scene* confirmed by `mov rax,[r15]; mov [rax+0x66b9],1`.
  790850 callers = exactly 2, both update-thread steppers in pop-loops over
  game+0xce6b8 (86a4c0 @0x14086aad7 loop @0x14086aab0; 86cfa0 @0x14086d0a8 loop
  @0x14086d080), rcx=world+0x38 — same fixed-step sequence, before the
  7425a0 physics push. So async<->sync physics flips at runtime by logic/
  network event on the update thread; the other three disp-0xa68 byte-writes
  (0x1403b65b2, 0x1403b8e34/0x1403b923e rope-hook) are unrelated structs.
  Indirect writes (lea ctx+0xa68 stored then dereferenced) were not scanned —
  claim scoped to direct disp-0xa68 byte stores.
- Overlap verdict (completing session-5 next-3): in async mode the update
  thread waits for the PREVIOUS physics task at 7425a0 head, pushes, and
  proceeds — overlap window = work between push and next call's head-wait
  (rest of tickmain + fixed-step tail). In sync mode it blocks until the
  Bullet step finishes on the physics thread. Since the toggle is an event
  case, a session can switch modes mid-run; which mode a given recording/
  scenario ran in cannot be determined statically beyond the event.

### 4. Pseudo-tile slot1 RESOLVED: wait-free, bounded (4 sub-calls, no blocking in-body)
- `c_pseudo_data_tile::thread_task_load_file_to_simulating` slot1 @0x140572130
  (241 B, vtable 0x140b92528 slot ptr 0x140b92530; other workers' names in
  their SYMBOLS files stand): r14=[task+0xc0] (0x930 ctx), rbx=task+0xd8
  (mm_string16: buf+0x00,size+0x08,cap+0x0c), rsi=[task+0xb8]. Appends the
  string into [r14] (reserve 0x14017ca10 @0x14057216a if cap!=0, append
  0x1409a1120 @0x140572182), [r14+8]=size, calls
  0x140566ac0(rcx=r14+0x10, rdx=rsi, r8=task+0xc8, r9=rbx) @0x14057219f
  (other workers: load_pseudo_data_tile_file), then nested bounded loops
  (outer edi<4 step2, inner ebx<2; indices from [r14+0x910]/[r14+0x914],
  stride 0x168 at r14+0x2a0) calling 0x1402c4220 four times @0x1405721ee.
  Census inside slot1: NO push, NO wait_complete/wait_not_queued, NO
  lock/unlock/cv_wait/signal, NO Sleep, NO timer calls; only 2 backward
  branches (the counted loops). Direct callees 566ac0 (1292 B) and 2c4220
  (1730 B) likewise contain no Sleep/wait/push/CV calls (session17 scan) —
  blocking, if any, is inside their callees (file IO presumably) and was not
  audited. Slot0 dtor @0x140575a40 frees the three string buffers
  (+0xe8/+0xd8/+0xc8), calls 0x1408ba390(task+0xc0), then CV-waits
  not-queued (0x14017cf50) before optional free(0x108) — standard task dtor.
- Head-of-line on 'streaming': save-task slot1 @0x1405f4c50 (4079 B) also has
  no Sleep/CV-wait/push/time calls in-body (callee census: string/free
  dominated; builds a full 0xbbbe0 scene via 0x1405e6940 in its head). FIFO
  queue => a save task ahead of pseudo-tile loads delays them by the save
  duration and vice versa; neither body blocks on sync primitives, so delay
  is pure work duration. No depth-1 backpressure on this queue (unlike
  vehicle_tick): pushes at 573e60/575680 do not wait for completion.

### Proposed fixes (updates only)
- P-I13 context sharpened: the unbounded heavy drain (86a4c0) and the
  light drain (86cfa0) BOTH also run the 790850 logic-event loop and both
  can flip physics mode + retune ce3e0 mid-step via 85f6a0 events. Any
  budget cap on the heavy loop must preserve per-event ordering of
  (a) mode toggle, (b) tick-rate publish, (c) physics push — capping by
  count is safe only if events are replayed next step in order (they are
  ring-ordered). No new fix proposed; noted for whoever owns P-I13.
- P-I14 (new, info): spawning-state entry (main thread) enqueues pseudo-tile
  tasks through the same synchronous 5891f0 chain on every entry with
  cef64f==0. If state transitions to spawning repeat (menu<->game), each
  entry re-pushes the tile set onto 'streaming' behind any in-flight save
  task. Dedup/generation-guard is a product call — no evidence of duplicate
  pushes in-body (tasks are fresh allocs per push).

### Exact next step
1. Event-type indices: compute jump-table entries for the 790850 toggle case
   (table @0x140794460, case @0x140793474) and the 7b6060 clear case (table
   @0x1407b9208, store @0x1407b8f0d) — which logic/network event codes flip
   physics mode / clear world+0x3c43? (read dwords, no scan needed)
2. 0x1408dc680 (paired cleanup target next to guard dtor in the 66 E9 sites):
   identify — likely the sibling member dtor (mutex/CV cleanup?). Confirms
   the cleanup-pair reading for the non-.pdata region.
3. Indirect [ctx+0xa68] writes: scan for `lea reg,[reg2+0xa68]` followed by
   dereferenced store in sim-cluster funcs (0x14078xxxx/0x14079xxxx) to close
   the physics-mode writer census.
4. Save-task slot1 tail: does 0x1405f4c50 wait/join anything via callees
   (e.g. http queue for cloud save)? Scan its full callee set for the
   wait/push targets one level down — decides if streaming can stall on http.

## 2026-12-08 23:33 UTC
- What I looked at: seventh Worker-I session, executing session-6 "Exact next step"
  1-4. All four resolved. Method: Capstone/pefile scripts worker-I/session{20,21,22,23,
  24,25}.py + dumps (381/412/381/263/~30 lines). SYMBOLS-I.txt appended (8dc680,
  89b730, both jump tables as data lines); TYPES-I.h gained i_mm_mutex_lock_guard +
  fs-manager ticket-gate note. (session20's save-task scan had a labeling bug —
  hit labels were site addresses, not targets; superseded by session21's labeled
  rescan. session21's getter scan missed because slot1 getters have no .pdata
  entries; fixed by raw .text scan in session23.)

### 1. Event codes RESOLVED: physics toggle = GTL type 57; world+0x3c43 clear = LTG type 59
- Both dispatchers: `eax = call [event vtable+8]; dec eax; cmp eax,0x42; ja default;
  jmp imagebase + table[idx]` (790850 @0x140790901-920, table RVA entries
  @0x140794460; 7b6060 @0x1407b60c8-e0e4, table @0x1407b9208). Type = idx+1.
  Full 67-entry tables dumped (session21_dump.txt lines 3-141) and appended to
  SYMBOLS-I as data lines.
- 790850 toggle case @0x140793474 = idx56 = type 57 (0x39): `cmp byte [ctx+0xa68],
  r13b(0); sete al; mov [ctx+0xa68],al` — inverts physics mode. Its slot1 getter
  @0x14038c270 is raw `mov eax,57; ret` (16B-aligned, int3-padded; datptrs
  0x140b8e7c8/0x140b8fda8; vtable identity unresolved — COL walk failed on these,
  see below). Worker F's game_to_logic map omits type 57 (their slot1 scan also
  missed it); neighboring types per F: 56=debug_toggle_flying, 58=
  debug_physics_snapshot.
- 7b6060 clear store @0x1407b8f0d is the TAIL of case idx58 = type 59 (0x3b),
  entry @0x1407b8ef1: `network_peer_set_desynced_label 0x140796b40(rcx=[world+
  0x2af8], rdx=world+0x1b70, r8=arg, r9d=[event+8]) @0x1407b8f08; mov byte
  [world+0x3c43],sil(0) @0x1407b8f0d`. Type59's getter @0x14038c620 (imm 59) sits
  in vt 0x140b75fa8 = F's c_event_logic_to_game_refresh_multiplayer_ui — so a
  multiplayer-UI-refresh event sets the peer-desynced label and clears the
  second-ce3e8-turn flag. CORRECTION to F's SYMBOLS-F line ("58=
  refresh_player_list_ui case 0x1407b8ef1"): table-proven, 0x1407b8ef1 is type
  59's entry; type 58 (getter @0x14038c880 imm58 in vt 0x140b5ba70 = F's
  refresh_player_list_ui, name itself correct) enters at @0x1407b8d90, which
  allocs an 8-byte object with vtable 0x140b58fb8 and enqueues it via
  logic_event_queue_push 0x140236ed0 @0x1407b8db9 — that vtable's slot1 getter
  @0x140381af0 returns imm 36 = F's GTL36 refresh_dev_network_ui (vt match
  exact). So receiving LTG58 produces an empty GTL36 event on the other queue.
- COL debugging note: qword[vt-8] for these event vtables (e.g. 0x140be1c10 for
  GTL1 vt 0x140b5ad68) did NOT yield a '.?' TD name at COL+0..0x44 qword offsets
  nor TD+0x10 (session25) — unlike the spawning vtable (session5). Method works
  elsewhere; these event-class COLs may use a different pTypeDescriptor target.
  Left unresolved (F's lane); raw getter immediates + datptrs above are the
  durable evidence.

### 2. 0x1408dc680 RESOLVED: mm_mutex_lock_guard_dtor (16B guard member)
- 24B at 0x1408dc680: `cmp byte [rcx+8],0; je ret; mov rcx,[rcx]; call
  mutex_unlock 0x14095e8f4`. I.e. dtor for a 16B embedded guard
  {mutex_block* +0, owned byte +8}: unlocks iff owned. 0 E8 callers, 0 datptrs;
  378 raw E9 tail-jmp sites, all in the non-.pdata EH-funclet region
  0x1409e0000-0x140a97000 (16B-aligned int3-padded funclets; samples
  @0x1409e11c0 `lea rcx,[rdx+0x20]; jmp`, @0x1409e1620/162c consecutive pair).
  This CONFIRMS the session-6 cleanup-pair reading, generalized: funclet
  sequences destroy embedded members in reverse — a mutex lock-guard
  (8dc680) adjacent to a ticket-gate guard (1750a0). Sized/structured
  differently from the 8B ticket guard; both are hand-rolled RAII members.

### 3. Indirect [ctx+0xa68] writes CLOSED (no census gap remains)
- Binary-wide lea-disp-0xa68 census over all .pdata functions: exactly 15 sites,
  ZERO in sim-cluster functions (no 0x14078xxxx-0x1407bxxxx, no steppers
  86a4c0/86cfa0). Sites: 0x1402155e6/0x1402193f9 (rcx=[r14+0xa68]),
  0x140280f0c, 0x140481e0b, 0x1406b3029/303d/3050/6bcb, 0x14081e6b3/781
  (mission_editor, [rbp+0xa68] stack locals), 0x140862cff/d11/d1d/d2c/d44
  (85f6a0, [rbp+0xa68] stack locals) — all unrelated structs/stack slots.
  Combined with session-6's direct-store scan (sole sim-ctx byte-write =
  790850 type57 inversion), the physics-mode writer census is complete for
  direct and lea-based writes over .pdata functions. Residual: memcpy-style
  bulk copies onto ctx+0xa68 would appear as lea sites — none in sim cluster.

### 4. Save-task stall audit RESOLVED: no http stall; instead temp-scene threads + fs ticket gate
- slot1 0x1405f4c50 body: ZERO sync targets (no push/wait/CV/Sleep/lock in-body;
  session21 labeled scan). Direct callees (32) scanned one level down, and the
  interesting ones one more level (session22 C4): NO queue_push, NO
  thread_object_start/stop, NO http-queue contact at any scanned level. The
  streaming thread cannot stall on http via the save task. (Residual: 1a2a40's
  ~20 indirect vtable calls [rax]/[rax+0x70] are serializer/member-dtor
  dispatches; objects unresolved.)
- NEW FINDING (P-I16): slot1 runs its whole body around a TEMPORARY scene:
  alloc 0xbbbe0 @0x1405f4ca6, scene ctor 0x1405e6940 @0x1405f4cb7, teardown
  `scene_member_teardown` 0x14089b730 @0x1405f51f0 + free. The ctor
  UNCONDITIONALLY constructs both scene queues — physics
  (queue_ctor @0x1405e71c4, straight-line) and streaming (@0x1405e7596) — each
  queue_ctor spawns a thread (session2). So EVERY save creates 2 temp-scene
  threads on the live streaming thread, and teardown joins them
  (queue_shutdown @0x14089b786 streaming / @0x14089b8cc physics,
  wait_not_queued physics task @0x14089b8dd). Ocean thread is NOT started on
  this path: slot1 calls neither starter func (5e7b20 ← sole caller
  @0x14084b5c6; 5f5c40 ← sole caller @0x14083ac48), and 5e6940 itself never
  calls ocean-start 2bd5a0 — so temp-scene ocean_stop in teardown hits a
  never-started object (gated no-op). Thread-create+join ×2 per save is pure
  overhead (temp threads never receive a task).
- NEW FINDING (P-I15): the VFS manager's base is a TICKET GATE (mutex+0x00,
  CV+0x50, target+0x98, submitted+0x9c — fs_mgr rcx of 1f1320). write_file
  0x1401f1320 acquires a ticket turn for the WHOLE write: submit @0x1401f137c-
  1391 (wait CV while submitted-1 != target), fopen/fwrite/fclose, finish
  `inc [mgr+0x98]; signal @0x1401f15f2-15fc`. 1f0f90 takes the same gate twice
  (calls 1f1320 @0x1401f1184, then its own submit/wait @0x1401f11be-f7);
  copy_directory_tree 0x1401f1fa0 ticket-turns repeatedly (16 disp-0x98/0x9c
  accesses = ≥3 submit/finish pairs). Slot1 calls 1f1320 ×5 (K's census) +
  1f0f90 for the .bin. Consequence: ALL VFS file IO across threads (main-thread
  loads, http downloads writing cache, saves) fully serializes on this gate,
  and the streaming/save thread CV-blocks untimed behind any in-flight write
  (e.g. a large copy_directory_tree on another thread). No timeout/deadline
  exists on this wait (cv_wait is untimed, session4).
- 89b730 identity: scene_member_teardown = reverse-order member dtors of the
  0xbbbe0 scene (free [scene+0xbbbb0], mutex cleanup @+0xbbb58, streaming
  queue_shutdown, member dtors 5f48c0/5f4830/5f46f0..., ocean stop_and_join
  (scene+0x68a0) @0x14089b8bf, physics queue_shutdown, wait_not_queued,
  1a2a40 on scene+0x64d0...). E8 callers ×3: save slot1 @0x1405f51f0 (temp
  scene), @0x14089b61e, @0x1408b32b8 (live-scene teardown paths).
- Minor discrepancy flagged: ocean wave object base. 89b730 passes
  scene+0x68a0 to ocean stop; scene ctor calls wave-wrapper ctor 2bc5e0 with
  rcx=scene+0x68a0 @0x1405e71d8; but session3 derived wave embed at
  scene+0x7f920 from 2bc5e0's internals. Both can hold if 2bc5e0's object
  contains the wave thread-object at +0x76880 (=0x7f920-0x68a0). Not resolved
  this session (no threading impact); listed in Next step.

### Proposed fixes (updates only)
- P-I15 (new, main): fs ticket gate serializes all VFS writes across threads
  and the save thread blocks untimed behind unrelated writes. Options:
  (a) shorten the gated region (ticket only around mount-table mutation, not
  the whole fopen/fwrite/fclose); (b) per-mount/per-directory gates. Risk:
  the gate may also guard a mount registry mutated during writes (path
  resolution happens INSIDE the turn: submit precedes path joins @0x1401f13a7+)
  — narrowing requires auditing which fs_mgr fields the write body touches.
  Do not apply blindly; needs fs-owner review (G/K lane crossover).
- P-I16 (new): temp-scene queue threads per save. Skip queue_ctor thread spawn
  when the scene is constructed solely as a serialization scratch object
  (lazy-start on first push instead), or construct queues without spawning
  (spawn-on-first-push in thread_task_queue_ctor). Saves 2× CreateThread +
  2× join per save and removes temp physics/streaming threads entirely.
  Risk: teardown assumes started queues (shutdown joins handle 0 / started
  flag) — shutdown 0x14017d3c0 already handles stop-flag+join; a
  never-started queue needs its join skipped (std::thread member zeroed =
  not joinable check exists in ctor-init pattern). Low-medium risk.
- P-I13 context: the heavy drain's events include GTL57 (physics toggle) and
  the ce3e0 retune path; capping must preserve their in-order replay (already
  noted session6). No change.

### Exact next step
1. Fs-gate census completion: who else ticket-turns on the fs_mgr gate
   (read path 0x1401f1900, mount init, 1f0f90's second turn purpose) and who
   INC/signal-releases it without a matching submit (mount-ready release at
   startup?) — decides P-I15 option (a) feasibility. Scan for inc [reg+0x98]
   with lock/wait pairs in the 0x1401fxxxx cluster.
2. GTL57/LTG58-59 vtable TD names via a working COL method (try r2 RTTI:
   `r2 -q -c 'aaa; iS '`... or scan .rdata for the TD name strings
   'c_event_game_to_logic_*' and walk back to COL->vtable). Names F's map
   lacks: GTL57 only (they have 58/59/36 covered).
3. Ocean embed base discrepancy: dump 2bc5e0 around its call to wave ctor
   2ba3f0 @0x1402bc717 to get the wave object offset within the scene+0x68a0
   subobject; reconcile with session3's scene+0x7f920 figure.
4. Temp-scene spawn gating alternative check: does anything ever PUSH to a
   temp scene's physics/streaming queues during save (i.e. are the 2 threads
   ever used)? Scan slot1 callees for pushes addressed to [temp+0x6798]/
   [temp+0xbb908] — session21 scan found no queue_push anywhere in callees,
   so expect no; confirm by checking 5ebd20/7425a0 reachability from slot1
   (they are the pushers; slot1's callee list has neither). Cheap confirm.

## 2026-12-09 00:55 UTC
- What I looked at: eighth Worker-I session. RECOVERY NOTE first: the previous cycle
  (00:08-00:10 UTC) ran scripts worker-I/session{26,27,28,29}.py (the session-7
  "Exact next step" items 1-4) and produced dumps, but session26 crashed mid-B-section
  on a format-spec bug (`ValueError: Invalid format specifier '#x if col else col'`,
  session26_dump.txt tail) and NO session was written to this file or to SYMBOLS-I
  (both still stamped 23:33). Session27 was a retry of 26's B/C/D subset and completed.
  This session harvested 26-29, re-verified every load-bearing claim against the dumps
  + targeted re-checks (scripts worker-I/session{30,31}.py + dumps, 1116/156 lines),
  and closed the remaining gaps (fs rcx provenance, GTL57 getter resolution, ocean
  starter census). SYMBOLS-I.txt appended (13 lines incl 2 corrections); TYPES-I.h
  gained i_fs_ticket_gate + ocean/container corrections.

### 1. FS ticket-gate census COMPLETE (session-7 next-step 1); P-I15 qualified
- All 12 fs ops in 0x1401f0220..0x1401f3c20 take the SAME ticket-turn pattern at head
  (lock 0x14095e8d0; submit [gate+0x9c]++; CV-wait gate+0x50 while submitted-1 !=
  [gate+0x98]; unlock) and release at tail (lock; inc [gate+0x98]; signal; unlock).
  One acquire + one finish each, EXCEPT: fs_list_directory 0x1401f0680 (1 acquire,
  FOUR finishes @0x1401f0848/0cba/0d8c/0e2b — multiple exit paths) and
  copy_directory_tree 0x1401f1fa0 (>=3 submit/finish pairs: submits @0x1401f239e/
  2562/28c8, finishes @24c5/250f/27ec/2bd5). Heads verified in read 0x1401f1900
  (@0x1401f194e-199a) and write 0x1401f1320 (@0x1401f136b-13aa): the turn is taken
  BEFORE path resolution (helper 0x1401f43e0) and held for the whole operation
  including CRT file IO (fopen 0x1409afc4c; read: mode "r" @0x1401f1b0a then
  seek/tell/read 0x1409b3700/3360/702c; write: fwrite-class 0x1409b188c).
  READS ARE GATED EXACTLY LIKE WRITES — session-7 P-I15 understated this.
- Caller censuses (session26 A2): write 1f1320 = 28 E8 sites / 24 funcs (incl save
  slot1 x5, autosave 0x14080e700, menu virtual_176); read 1f1900 = 31 / 30 (incl
  update-thread logic dispatcher 0x140790850 @0x140791849, pseudo-tile file loader
  0x140566ac0 @0x140566ded); bin-write 1f0f90 = 5 / 4; copy_tree 1fa0 = 9 / 8
  (incl 7425a0 world-tick @0x1407430c3 and save slot1 @0x1405f5b8a). 1f0f90 does
  write_file (own turn inside) THEN its own turn (@0x1401f11be) sequentially — not
  nested; its body also contains the DeleteFileW import. Wrappers with NO own turn:
  1f0ee0 (buffered write, slot1 callee), 1f1650 (read-to-string), 1f16f0 (read .bin
  + 0x14-byte header check @0x1401f17d5 + decompress 0x140184de0).
- rcx PROVENANCE (session30 G, 14 sampled sites + slot1 disp-0x130 census): the gate
  object is passed as owner+8 in almost every sampled caller (`lea rcx,[rsi+8]`
  @0x14020c075, `[rdi+8]` @0x140277fa4, `[r13+8]` @0x14080e930 and copy_tree
  @0x1407430a6, `[r14+8]` @0x140791839), as [stack-arg]+8 (vehicle-load cluster
  @0x1405d8c32/0x1405e002a `mov rcx,[rbp+0xa8]; add rcx,8`), as a saved entry rcx
  (1f0ee0 rbp=rcx @0x1401f0efa; menu r13 for both read+write), or as a stored field
  pointer (save task: rcx=[task+0x130] at all 9 disp-0x130 sites in slot1;
  rsi=[r14+0x130] @0x1405f4efe). CORRECTION/qualification to P-I15: serialization is
  proven PER GATE OBJECT; whether every caller reaches the SAME gate object is NOT
  proven — lea owner+8 sites embed the gate in distinct owner objects unless those
  owners alias. Session-7's "ALL VFS IO across threads serializes" is therefore
  downgraded to "all ops through one gate object serialize untimed; aliasing census
  is next-step 1 below."
- Gate-init pattern (mutex_init 0x14095e8a0 + CV_init 0x14095ebec @gate+0x50 +
  `mov qword [gate+0x98],0`) found by session28 A4 in 13 funcs at assorted offsets
  (game ctor gates, 0x1401bbdd0 @+0x580, 0x1407418a0 @+0x590, 0x1407a2a80 @+0x1a58,
  0x1408ddb60 @+0x1c8 = pseudo-tile ctx gate): the ticket gate is a generic embedded
  sync object, not fs-specific. Binary-wide signal census (session26 A3): 104 E8
  sites to condition_variable_signal 0x14095ebc4; 95 have the inc [..+0x98] finish
  lookback (ticket releases), 9 do not (queue/task CVs at +0x68/+0x90: 0x14017d010/
  17d3c0x2/17d580/17d660; ocean CVs: 0x1402ba7d0/2ba880/2bc8a0; CRT 0x140963eb4).
  Ticket-release clusters beyond fs/game known before: 0x140183350/183600/1838e0/
  183e00, 0x1401abbd0.., 0x140289870.., 0x1405797b0, 0x1407425a0 @0x1407484af,
  0x14092dc10.., 0x140947ad0.. — one generic primitive, many owners.

### 2. Event TD enumeration COMPLETE (session-7 next-step 2); GTL57 resolved negatively
- Working COL method (session28 B2, supersedes session-7's failed vt-8 walk):
  find TD name string -> TD VA; find COLs by dword RVA of TD at COL+0xc (sig==1);
  find vt by qword COL pointer; read slot1 imm from `mov eax,imm; ret` getter.
  Result: c_event_game_to_logic family = 61 TDs (1 base + 60 derived), imm types
  present = [1-5,7-30,32-38,41-47,49-56,58,60-67]; MISSING GTL types = [6,31,39,
  40,48,57,59]. c_event_logic_to_game = 60 TDs (1 base + 59), present imm =
  [1-4,6-10,12-30,33-39,41-53,55,56,58-66]; MISSING LTG = [5,11,31,32,40,54,57,67].
  Total .?AUc_event TDs in binary = 121, no other c_event_* families (session29 B6).
  Full name<->type maps are in session28_dump.txt B2 (durable; F's lane to consume).
- GTL57 (physics toggle, case @0x140793474): NO event TD class exists. Its getter
  0x14038c270 (imm 57) has exactly 2 datptrs, both NON-event: slot0 of
  c_microprocessor_component_video_switchbox vt 0x140b8e7c8 (COL 0x140becef8) and
  slot6 of c_scene_vehicle_component_sonar vt (COL 0x140be0328) — session30 E2/E3.
  The imm-getter pool is SHARED: microprocessor-component vtables use the same
  getters as slot0 type-ids (e.g. imm31 getter 0x14037fc30 = composite_read_f32
  slot0 only; imm40 0x140383d20 = composite_write_f32_large slot0 only; imm57 =
  video_switchbox/sonar). Other missing types' getters belong to the OTHER event
  family (GTL6 getter 0x1400f7aa0 = LTG show_currency_display slot1; LTG11 getter
  0x140376e30 = GTL reset_photo_mode slot1; etc.) or to components. So a datptr to
  an imm-getter does NOT imply an event class.
- BUT the missing types' dispatch cases are LIVE CODE, not stubs (session30 E4):
  GTL31 @0x140793851 writes floats to [scene+0x128a4..]; GTL39 @0x140790d6a clamps
  [obj+0x3f4]; GTL48 @0x140791405 allocs a 16B request object {vptr 0x140b0ed98
  (COL TD c_client_to_server_request_clear_fow), [obj+8]=43} and enqueues via
  logic_event_queue_push 0x140236ed0 — a generic-object pattern with the type/
  code in a field at +8; GTL57 toggle itself verified again (@0x140793474-47e).
  Only GTL6/GTL36 (->0x140794405) and LTG6/12/21/33/41 (->0x1407b91d6) are shared
  epilogue no-ops in their dispatchers. CREATION path for missing-TD types is
  therefore probably generic objects (type field at +8) whose slot1 returns the
  field — NOT yet proven for the GTL/LTG queues (next-step 2). Threading angle:
  none of this changes who blocks whom; both dispatchers run on their known
  threads (790850 on update via 86a4c0/86cfa0 loops; 7b6060 on main via game v48).

### 3. Ocean embed CORRECTED; starter census complete (session-7 next-step 3)
- 0x1402bc5e0 is the wrapper ctor: rcx=wrapper; scene ctor passes scene+0x68a0
  @0x1405e71d8. Wave ctor 0x1402ba3f0 is called with rcx=lea [rbp+0x7f920]
  @0x1402bc6fb (rbp=wrapper). CORRECTION to session-3/7: wave object is at
  wrapper+0x7f920 = scene+0x85dc0 (in a scene), NOT scene+0x7f920; all session-3
  "scene+0x7f9xx" figures are wrapper-relative (off by 0x68a0). Stop
  0x1402bc8a0(rcx=wrapper) re-verified field-by-field: started byte +0xb3bb8,
  wave mutex +0x7f940, stop byte +0x7f990=1 @0x1402bc905, slot1 mutex +0xb3aa0,
  clear +0x7f9a8, CV signal +0xb3af8 @0x1402bc964, join +0x7f928 @0x1402bc979;
  NEW: unconditional tail destroys the wave object (call 0x1402bf560 on
  wrapper+0x7f920 @0x1402bc9a4) even if never started.
- Start func 0x1402bd5a0(wrapper,...) E8 sites = exactly 4 (session30 F):
  scene-init 0x1405e7c81 in 0x1405e7b20 (wrapper=scene+0x68a0; containing func
  sole caller @0x14084b5c6); 0x1405f5d69 in 0x1405f5c40 (wrapper=obj+0x200;
  sole caller @0x14083ac48); mission_editor virtual_8 @0x140815fc7
  (wrapper=state+0x4040; 0 E8 callers, virtual); tile_editor virtual_16
  @0x140889bd1 (wrapper=r14+0xae0; 0 E8 callers, virtual). None is on the save
  path (see section 4 BFS). Wrapper ctor 0x1402bc5e0 E8 callers = 4.

### 4. Temp-scene threads: FOUR per save, none ever receives work (session-7 next-step 4)
- Scene ctor 0x1405e6940 has exactly 2 E8 callers: save slot1 @0x1405f4cb7 (temp
  scene, alloc 0xbbbe0) and game ctor @0x140899650 (live scene). Per scene it
  constructs: physics queue (scene+0x6798), streaming queue (scene+0xbb908),
  ocean wrapper (scene+0x68a0, never started on temp path), and ONE
  c_vehicle_local_container at scene+0x4990 @0x1405e6df6 (ctor 0x140549540:
  vehicle_save queue +0x88, vehicle_tick queue +0x178, boot
  mm_thread_task_set_priority task at +0x268 pushed to vehicle_tick
  @0x140549647; vtable 0x140afc810 COL TD mm_thread_task_set_priority verified
  session29 D3). So each save spawns 4 queue-consumer threads on the streaming
  thread (physics, streaming, vehicle_save, vehicle_tick) — session-7 P-I16
  said 2; CORRECTED to 4. A SECOND container exists in the game object itself
  (game+0xb67b0, ctor caller @0x1408995cc in chunk 0x140899440).
- BFS (session27 D + session28 D2): from save slot1, depth<=4 direct-call graph
  = 422 funcs. queue_push 0x14017d580 reachable at exactly ONE site:
  0x140549647 (depth 3 via scene ctor -> container ctor) — the vehicle_tick
  boot/demote push. NOT reached: 0x1405ebd20, 0x1407425a0, 0x1404bd460,
  ocean starters 0x1405e7b20/0x1405f5c40. Disp 0x6798/0xbb908 sites in BFS funcs
  occur only in ctor/teardown leas. Conclusion (scoped to direct-call reachability;
  slot1's ~20 indirect vtable calls in serializer callees not followed): temp
  physics/streaming/vehicle_save consumers receive NO task ever; vehicle_tick
  receives only its boot demote task. Teardown joins all four: scene_member_
  teardown 0x14089b730 calls queue_shutdown x2 directly (streaming @0x14089b786,
  physics @0x14089b8cc) plus container dtor 0x1405f39b0 @0x14089ba34
  (rcx=lea [scene+0x4990] @0x14089ba2d, objdump-verified) which wait-not-queues
  the boot task @0x1405f39f9 and shutdowns vehicle_tick @0x1405f3a06 +
  vehicle_save @0x1405f3a13. queue_shutdown caller census = 11 sites / 7 funcs.

### Proposed fixes (updates only)
- P-I15 QUALIFIED (was: global VFS serialization; now: per-gate-object full-op
  serialization incl READS, aliasing unproven). If next-step 1 shows one shared
  gate, original options stand (shorten gated region to mount-table mutation;
  per-mount gates). If gates are per-owner embeds, the live issue narrows to
  same-owner cross-thread ops (e.g. update-thread read via 790850 vs main-thread
  ops through the same owner) — still worth shortening, lower urgency. Either way:
  copy_directory_tree already re-takes turns per phase (proof the gate need not be
  held across a whole tree copy), and 1f0f90's sequential second turn shows the
  pattern tolerates split turns.
- P-I16 STRENGTHENED: 4 temp threads per save (not 2), zero tasks pushed to 3 of
  them, boot-only to the 4th. Fix options unchanged (lazy spawn on first push in
  queue ctor 0x14017d220, or skip-spawn ctor for scratch scenes); teardown already
  handles the never-started ocean case via the started-byte gate, and queue
  shutdown on a never-started queue needs the same not-started skip.
- P-I17 (new, info): session-3 ocean offsets in TYPES/comments are wrapper-relative;
  corrected lines appended. No code impact.

### Exact next step
1. FS gate aliasing: trace the setter of save-task [task+0x130] (task ctor
   0x140794ef0 args from pusher 0x140777700 @0x1407777cc — is it scene+8, a global
   singleton ptr, or fresh embed?) and one lea-owner identity (7425a0 r13=[rbp-8]
   @0x1407430a2: which object is [rbp-8]?). Decides P-I15 severity.
2. Missing-event-type producers: find allocators storing known GTL/LTG vtables
   (e.g. lea->vt stores for ba3160 base or a derived vt) and generic-object sites
   like GTL48's (alloc 16B, [obj+8]=code, push 0x140236ed0); determine how types
   [6,31,39,40,48,57,59] GTL / [5,11,31,32,40,54,57,67] LTG objects are created
   and what their slot1 returns. (F-lane overlap; threading needs only the answer
   to "reachable or dead case".)
3. Name the remaining fs ticket ops by their gated bodies: 0x1401f0220 (fopen-class,
   calls 0x1401f43e0 path helper), 0x1401f1ce0, 0x1401f2e60, 0x1401f3300,
   0x1401f3570, 0x1401f3a80, 0x1401f3c20 (helpers 0x1401f3d50/3e90/3f50/4260/4770) —
   existence/stat/delete classification via callees; caller threads for 7425a0's
   copy_tree already known (update).
4. Second vehicle container (game+0xb67b0) usage: census leas of game+0xb67b0+0x88 /
   +0x178 in game cluster (0x14084xxxx-0x14089xxxx) — is its vehicle_tick queue ever
   pushed to besides the ctor boot task (second push site @0x1404bd85e queue arg
   provenance, session 3)?

## 2026-12-09 01:10 UTC
- What I looked at: harvested the completed-but-unrecorded sessions 32-35 (worker-I/session{32..35}_dump.txt) and closed the four "Exact next step" items left at the end of the 2026-12-09 00:55 UTC session. No new binary patching; all claims below are from objdump/E8-scan evidence already in those dumps, re-verified where noted. Scratch: worker-I/session32_dump.txt (A1-A4, B1-B3, C, D), session33_dump.txt, session34_dump.txt, session35_dump.txt.

### 1. FS gate aliasing RESOLVED: per-owner embed, not a global singleton
- Trace of the setter (session32 A1/A2 + session33 A1 + objdump):
  - save task ctor 0x140794ef0 allocates the 0x170 task; pusher 0x140777700 stores the gate pointer at `[task+0x130]` from `rcx` at 0x14077793d, where `rcx = r15+8` (r15 = first arg of 0x1407425a0).
  - All three callers of 0x1407425a0 pass that first arg as `[owner+0xce190]+0x38`:
    0x14086adff (rcx = lea [rax+0x38], rax=[rbx+0xce190]),
    0x14086b044 (rcx = [rbx+0xce190]+0x38),
    0x14086d3fe (r10 = [rsi+0xce190]+0x38, then rcx=r10).
  - Sampled fs callers (session32 A3) likewise pass `lea [reg+8]` where reg is their own object: 0x14020bf40 rcx=lea [rsi+8], 0x140277eb0 rcx=lea [rdi+8], 0x1405d8960 rcx=lea [rbp+0xa8]+8, 0x1405ddc50 rcx=lea [rbp+0xa8]+8, 0x14080e700 rcx=lea [r13+8], 0x140840b50 rcx=r13 (stored ptr), 0x140566ac0 rcx=r15, 0x140790850 rcx=lea [r14+8].
  - Gate-init census (session32 A4): 49 `mutex_init` sites, every one `rcx=lea [reg+8]` with reg a per-owner base; no function in 0x1401fxxxx/0x1401e5xxx initializes a shared gate. `[x+0x98]=0` initializers occur in 14 distinct functions, each its own object.
- Conclusion: the ticket gate is an EMBEDDED member of each owning object (owner+8 / owner+0x40 depending on the embed), not a process-wide singleton. Per-gate serialization (reads and writes both take a turn) is proven; cross-owner concurrency is unaffected by any single gate. P-I15 is therefore QUALIFIED: the live issue narrows to same-owner cross-thread ops (update-thread read in 0x140790850 vs main-thread ops through the same owner), not a global VFS lock. Fixes still worth doing but lower urgency: shorten the gated region to the mount-table mutation (copy_directory_tree already re-takes turns per phase, and 0x1401f0f90 takes a second turn, proving split turns are tolerated), or give hot owners their own gates.
- TYPES-I.h i_fs_ticket_gate comment updated to record the resolution.

### 2. Missing event-type producers found
- All missing GTL types [6,31,39,40,48,57,59] and LTG [31,40,57,67] are produced as GENERIC 16-byte objects `{vptr, type_code@+8, ...}` pushed via 0x140236ed0, not as class instances with their own TDs:
  - GTL6 0x140764c72 (alloc 0x28, [obj+8]=6, vptr 0x140aff198) in 0x1407632d0;
  - GTL31 0x1407ac9fc ([obj+8]=0x1f, vptr 0x140aff408) in game-state-simulation virtual_24;
  - GTL39 0x14045ca3a ([obj+8]=0x27, vptr 0x140b831e8) in lobster-pot component;
  - GTL40 0x1405757f9 ([obj+8]=0x28, vptr 0x140ba39d0);
  - GTL48 0x140791405 (alloc 0x10, [obj+8]=0x2b, vptr 0x140b0ed98 = c_client_to_server_request_clear_fow TD, COL 0x140bd6660) in 0x140790850;
  - GTL57 0x14077e711 ([obj+8]=0x39, vptr 0x140b73ba8) in 0x14077e4f0;
  - GTL59 0x1405a72d0 ([obj+8]=0x3b, vptr 0x140afab88) in 0x1405a7210 (cancelGerstner);
  - LTG31 0x1407ac9fc-equivalent? producer at 0x1407ac9fc itself (type 0x1f appears in both families as GTL31/LTG31 depending on queue); LTG40 0x1405757f9; LTG57 0x14077e711; LTG67 0x1407b5692 ([obj+8]=0x43, vptr 0x140b86680).
- Session35's getter-pool census confirms why a datptr to an imm-getter is not evidence of an event class: the same getters are reused by non-event component vtables (e.g. imm57 getter 0x14038c270 has exactly 2 datptrs, both non-event: video-switchbox slot0 and sonar slot6). Missing types' dispatch cases are nevertheless LIVE (GTL31 writes floats to [scene+0x128a4..], GTL39 clamps [obj+0x3f4], GTL48 enqueues a clear_fow request), so they are reachable through the generic-object path rather than dead cases. Threading impact unchanged: both dispatchers run on their established threads (0x140790850 on the update thread via the 0x14086a4c0/0x14086cfa0 loops; 0x1407b6060 on main via game v48).

### 3. Remaining fs ticket ops classified by gated bodies
- 0x1401f0220 (8 callers): temp-path combine (helper 0x1401f43e0) + path normalization + ticket turn; helper 0x1401f4260 invokes SHFileOperationW (copy/delete depending on its bool) or DeleteFileW. Filesystem mutation, not a pure read.
- 0x1401f1ce0 (4 callers): GetTempPathW-based temp path (helper 0x1401f3e90) + path append (0x14093b400) + ticket turn. Temp-file creation path.
- 0x1401f2e60 (9 callers): dimension/buffer handling (0x140182dd0, 0x1401710d0) under a ticket turn. Image/buffer load, gated.
- 0x1401f3300 (3 callers): directory-enumeration helper 0x1401f3d50 (FindFirst/Next-style walk) + ticket turn. Directory walk/mutation.
- 0x1401f3a80 (11 callers): FindFirstFileW enumeration (helper 0x1401f4770) + ticket turn. Directory copy/walk.
- 0x1401f3c20 (7 callers): delegates to 0x1401f4260 (SHFileOperation/DeleteFile depending on flag) under a ticket turn. Delete/copy primitive.
- Caller threads are already known for the hot sites (update thread for 0x140790850's read path; main thread for scene-load paths); no new thread identities emerged. All six hold the per-owner gate for the whole operation, consistent with P-I15.

### 4. Second vehicle container (game+0xb67b0) census
- Container ctor 0x140549540 is shared: it always pushes ONE boot task (mm_thread_task_set_priority, vtable 0x140afc810) to that container's vehicle_tick queue at +0x178 (0x140549647). Instances: scene+0x4990 (per scene, incl. temp save scenes) and game+0xb67b0 (game object, ctor site 0x1408995cc).
- The only OTHER push site found, 0x1404bd85e in 0x1404bd460, was traced to the SCENE container: in 0x1405ebd20, r15 = scene+0x4990 (lea [r13+0x4990] @0x1405ebdfe) and the call uses rdx = lea [r15+0x178] @0x1405ebeaa. It is NOT the game container.
- Absolute-offset census for game+0xb6838/+0xb6928 returned 0 hits, but that is expected because the ctor uses register-relative addressing (rbx=container base); the register-provenance trace above is the meaningful evidence. Conclusion: the game container's vehicle_tick queue receives only its ctor boot task; no per-vehicle threaded ticks are ever pushed to it. P-I16 (4 temp threads per save, 3 of them never receive work; boot-only to the 4th) stands, and the game container is a second instance of the same boot-only pattern.
- P-I16 correction restated for the record: each scene (incl. temp save scenes) spawns 4 queue-consumer threads (physics, streaming, vehicle_save, vehicle_tick), not 2; vehicle_tick gets only the boot demote task, the other three get nothing. Teardown joins all four (scene_member_teardown 0x14089b730: queue_shutdown x2 directly + container dtor 0x1405f39b0).

### Proposed fixes (updates only)
- P-I15 QUALIFIED (per-owner gates): shorten the gated region to mount-table mutation, or per-owner gates for hot owners; reads are gated exactly like writes. copy_directory_tree and 0x1401f0f90 already demonstrate split turns are safe.
- P-I16 STRENGTHENED: lazy-spawn queue consumers on first push in 0x14017d220, or a skip-spawn ctor for scratch scenes; queue_shutdown needs a not-started skip matching the ocean started-byte gate.
- P-I17 (info): session-3 ocean offsets are wrapper-relative; corrected lines already in TYPES-I.h/SYMBOLS-I.txt.

### Exact next step
1. Confirm the one remaining aliasing question at the storage layer: whether any owner embeds its gate at a non-+8 offset other than save task +0x130 (i.e. whether all gates are truly owner+8). Sampled sites all use +8; if one exception exists, the per-owner conclusion still holds but the offset generalization needs a caveat.
2. Finish LTG missing-type producers: GTL-side producers are now all located; LTG [5,11,32,54] still need their alloc sites (search for the corresponding imm stores in the LTG dispatch family).
3. Name the six remaining fs ops precisely (open/stat/delete) by their Win32 imports; current classification is by helper callees only.
4. Verify teardown of a never-started queue in 0x14017d220/0x14017d580 (does queue_shutdown on a never-started queue deadlock?), which gates the P-I16 lazy-spawn fix.

## 2026-12-09 01:11 UTC
- What I looked at: ninth Worker-I session. RECOVERY NOTE: cycles 00:56-01:07 UTC ran
  scripts worker-I/session{32,33,34,35,36,37}.py and updated TYPES-I.h, but wrote NO
  entry here and NO SYMBOLS-I lines (both still stamped 00:55/00:56; session35 stopped
  mid-W3 and session37 stopped mid-G9, session37_dump.txt last line @0x14084dbf1).
  This session harvested 32-37, then ran session38.py (68 s, dump 479 lines) to close
  the gaps those cycles left: fs-op mode strings, bb9f8 store scan for funcs
  >=0x14084e000, 790850/86a4c0/86cfa0/741cf0 register provenance. SYMBOLS-I.txt
  appended (11 lines); TYPES-I.h gained an errata comment (see section 1 correction).

### 1. FS gate aliasing CONFIRMED for the core update<->streaming pair (session-8 next-step 1)
The gate is owner+8, and the owner is the tickmain arg2 object (rdx of 0x14084cc80).
- Update-thread fs_read (790850): tickmain saves rsi=rdx @0x14084ccac and passes
  rdx=rsi to both steppers (@0x14084d0ee 86a4c0, @0x14084cea0 86cfa0). In 86a4c0,
  [rbp-0x68]=rdx is the ONLY setter of that slot (@0x14086a519), rsi=[rbp-0x68]
  @0x14086aa98, and 790850 gets r8=rsi @0x14086aad1. In 86cfa0, r15=rdx @0x14086cfbf
  and 790850 gets r8=r15 @0x14086d0a2. In 790850, r14=r8 @0x1407908be (the only other
  r14 defs before the fs site are in other jump-table cases: @0x140790944,
  @0x140790c0f, @0x140791347); the fs_read site uses lea rcx,[r14+8] @0x140791839.
  => fs_read gate = tickmain_arg2+8 on the update thread, in both stepper paths.
- Update-thread copy_tree (7425a0): 86a4c0 passes rdx=rsi @0x14086adfc (same object);
  86cfa0 passes rdx=rbx @0x14086d3f8 with rbx=[rsp+0xb8] @0x14086d335. Frame math:
  86cfa0 prologue is 7 pushes + sub 0x70 = 0xa8, so [rsp+0xb8] is entry [rsp+0x10],
  the arg2 home slot (written @0x14086cfa5) — NOT tickmain's stack arg
  game+0xce558 (@0x14084ce8f, which is 86cfa0 arg5). In 7425a0, [rbp-8]=rdx
  @0x140742621 and copy_tree rcx=lea [r13+8] with r13=[rbp-8] @0x1407430a2/a6.
  => copy_tree gate = tickmain_arg2+8.
- Streaming-thread save task: 777700 saves r15=r8 (arg3) @0x14077772b and stores
  [task+0x130]=lea [r15+8] (@0x14077792d lea, @0x14077793d store). Its caller 7425a0
  passes r8=rdi @0x140742761, and rdi=rdx (arg2) @0x140742621 with no rdi write
  between (session32 A2 dump) => [task+0x130] = tickmain_arg2+8.
Conclusion: update-thread fs_read/copy_directory_tree and the streaming-thread save
body (slot1 0x1405f4c50, via [task+0x130]) serialize untimed on the SAME gate.
Residual owners NOT traced: menu 840b50 (rcx=r13 loaded from [rbp-0x38]
@0x1408453ae), autosave 80e700 (lea [r13+8] @0x14080e930, r13 def untraced),
vehicle-load 5d8960/5ddc50 (rcx=[rbp+0xa8]+8 stack arg @0x1405d8c32/0x1405e002a),
pseudo loader 566ac0 (rcx=r15=its arg2 verbatim @0x140566af3/@0x140566dea; factory
571f30 stores its arg2 into [task+0xb8] @0x140571faf — slot1->566ac0 wiring
untraced), and 741cf0->777700 arg3 = its arg2 (r12: @0x140741d17, passed @0x14074223c).
CORRECTION to the TYPES-I.h tail comment added by the unrecorded cycle: "+0x130 =
(first arg of 0x1407425a0)+8" is wrong — it is arg2 (rdx). Its "per-owner only"
conclusion also needs the qualification above: gates are per-owner embeds, but the
live sim owner (tickmain arg2) IS shared across update and streaming threads.
Errata comment appended to TYPES-I.h. Note scene+8 is not this gate: scene ctor
stores vt at +0 and dword 4 at +8 @0x1405e6963/6966. The owner object's type is
still unnamed; both tickmain (@0x14084ccb2) and 7425a0 (@0x140742687) pass
lea [owner+0x1a0] to 0x1401acee0.

### 2. Missing-event producers RESOLVED: they are client->server requests (session-8 next-step 2)
Every sampled [obj+8]=missing-imm store is a c_client_to_server_request_* object
(session36 P1, TD via COL): imm57->sync_character_health vt 0x140b73ba8 @0x14077e711;
imm59->cancel_rogue_wave 0x140afab88 @0x1405a72d0; imm6->pickup_movable_object
0x140aff198 @0x140764c72; imm31->update_time_of_day 0x140aff408 @0x1407ac9fc;
imm48->set_animation_state 0x140b872f8 @0x140868f7e; imm67->strike_lightning
0x140b86680 @0x1407b5692; imm40->update_tile_state 0x140ba39d0 @0x1405757f9;
imm39->spawn_fish 0x140b831e8 @0x14045ca3a. These vtables have 1 slot (slot1 qword
reads as ASCII string data); [obj+8] is a request code consumed as a field, pushed
via 236ed0 to request queues (e.g. lea [reg+0x340] @0x14077e6d3/0x140764ca8/
0x140575818/0x14045ca97). There is NO field-getter slot1 in the binary for generic
event objects: `mov eax,[rcx+8];ret` (8b4108c3) occurs only at 0x140141270 and
0x1401c6201 in .text (session35 W1), and 141270's datptrs (0x140ae7280/0x140ae7300)
have invalid COL signatures. Base event slot1 0x14008fcf0 is `xor eax,eax; ret`
(session34 V1) — a base-vt object fed to 790850/7b6060 would dispatch as type 0
(no-op). The 379-site push census (session35 W2) found slot1imm in the missing set
only on legit cross-family vts (LTG set_handle_visible imm48, GTL reset_photo_mode
imm11, LTG toggle_map imm39, GTL launch_anti_piracy imm32, GTL clear_oil_spill
imm67). CONCLUSION: missing GTL [6,31,39,40,48,57,59] / LTG [5,11,31,32,40,54,57,67]
have no event-class producer; their dispatch cases are unreachable via the 236ed0
census (dead/reserved, residual = a non-236ed0 producer). No threading impact.
Also resolved: 236ed0 itself is a ticket-turn ring push — gate at queue+0x18
(mutex+0x00, CV at queue+0x68, target queue+0xb0, submitted queue+0xb4), acquire
@0x140236f02-47, ring insert @0x140236f7a-91, finish inc+signal @0x140236fad-b7.
Turn held only for the insert (short), unlike the fs gate. 379 E8 sites / 85 funcs.
Base-vt lea windows at push sites: also-derived=117, base-only=5 (session35 W2;
the 5 base-only sites are unidentified — next step 5).

### 3. Remaining fs ops named (session-8 next-step 3)
All seven take exactly one ticket turn (cvwait=1 each; 1f0220 has inc98=2, a second
finish exit). Mode strings resolved session38 H1 (fopen_s wrapper 0x1409afc4c):
- 0x1401f0220 fs_file_exists (625B, 8 callers incl 741cf0): fopen mode 'r'
  (str 0x140b8511c @0x1401f038b), fclose 0x1409b0454 @0x1401f03a8 with NO read/write
  between on the success path, finish inc [gate+0x98] @0x1401f03d4. Open-probe.
- 0x1401f3300 fs_write_string_file (611B, 3 callers): 'w' @0x1401f3491, fwrite-class
  0x1409b188c size+1 @0x1401f34c2, fclose; prep helpers 1f3d50+1f3f50.
- 0x1401f3570 fs_write_temp_buffer_file (556B, 5 callers): 'w' @0x1401f36cc, fwrite
  @0x1401f36ff; calls 1f3e90 (GetTempPathW wrapper) + 1f3d50 + 93b400.
- 0x1401f1ce0 fs_write_temp_string_file (692B, 4 callers): 'w' @0x1401f1ef7, fwrite
  from string object ([r15] ptr / [r15+8] size) @0x1401f1f14-1e; calls 1f3e90+1f3f50.
  3570-vs-1ce0 distinction (buffer+size vs string-object arg) is inferred from the
  fwrite args — flagged, not certain.
- 0x1401f2e60 fs_load_image_file (1007B, 10 callers): no fopen in body; callees
  1710d0 + 182dd0 (image decode with its own fopen/fread/fclose) + path helper 1f43e0.
- 0x1401f3a80 fs_delete_directory (415B, 13 callers): gated wrapper; sole substantive
  callee 1f4770.
- 0x1401f3c20 fs_delete_path (299B, 9 callers): gated; sole substantive callee 1f4260.
Helpers: 1f4770 fs_delete_directory_recursive (1031B: FindFirstFileW/FindNextFileW/
DeleteFileW/RemoveDirectoryW/SetCurrentDirectoryW imports + self-recursion);
1f4260 fs_delete_path_shell_operation (DeleteFileW + SHFileOperationW; sole caller
1f3c20); 1f3e90 fs_get_temp_path (GetTempPathW); 1f3f50 = path-join helper in prose
only (calls 1f4570 + string ops, used by 3300/3570/1ce0); 1f3d50 (calls
193090/193150/1932c0/182380) and 1f4570 left unnamed.

### 4. Second vehicle container + scene+0xbb9f8 scan completed (session-8 next-step 4)
- Disp census (session32 D, binary-wide .pdata): game+0xb67b0 hits=3 (ctor
  @0x1408995c5, use @0x1405f6a85, teardown @0x14089ae8a); cont+0x88 (0xb6838) hits=0;
  cont+0x178 (0xb6928) hits=0. The one use: 5f6910 passes lea [rsi+0xb67b0] as arg4
  (r9) @0x1405f6a85 to 569fd0; there r15=r9 @0x14056a001 and its ONLY use is
  mov rdx,r15 @0x14056a4bd -> call 4f24e0 (rcx from [[rsi+0x208]] chain). 569fd0's
  callees are only {9db3e4, 2a77b0, 4f24e0} — no queue_push 17d580, no [x+0x88/0x178]
  touches. So on traced paths the second container's queues receive nothing after
  the ctor boot task (@0x140549647); 4f24e0's use of arg2 is the residual.
- Scene container contrast (live path): 5ebd20 sets r15=lea [r13+0x4990] @0x1405ebdfe
  and calls 4bd460 with rdx=lea [r15+0x178] @0x1405ebea3; 4bd460 pushes the threaded
  tick task to rcx=r13(=that rdx) @0x1404bd85e. Scene vehicle_tick IS used normally.
- scene+0xbb9f8 stores, binary-wide COMPLETE (session37 G9 scanned funcs <0x14084e000
  before truncation; session38 H2 scanned >=0x14084e000: n=0): exactly 4 stores —
  zeroing in scene ctor @0x1405e759c and in 5e7b20 @0x1405e7b6c (rdi=0 @0x1405e7b6a),
  plus registration stores @0x1405f284b (5f2778: [rbx+0xbb9f8]=rdi when
  word [rsi+0x338]==r14w @0x1405f2841; also [[rsi+0x1f0]+0x98]=rdi and
  byte [rdi+0x4d8]=1) and its mirror @0x1405f2cd2 (5f2950). ~50 read sites (incl.
  many 790850 cases and 5ebd20 @0x1405ec0c1/165/fe7). Field = a scene "current
  object" pointer set only by 5f2778/5f2950 (update-side registration functions);
  no cross-thread writer found. The [obj+0x98] stores there are on a different
  object ([[rsi+0x1f0]]), not a ticket gate.

### Proposed fixes (updates only)
- P-I15 UPGRADED (aliasing concern resolved the bad way for the core pair):
  update-thread reads/copies and streaming-thread saves contend untimed on
  tickmain_arg2+8. Options unchanged: (a) shorten gated region to mount-table
  mutation only; (b) split turns (copy_directory_tree and 1f0f90 already re-take
  turns per phase; 236ed0 proves insert-only turns work in this codebase).
  Risk note unchanged: path resolution happens inside the turn (helper 1f43e0).
- P-I16 unchanged (4 temp-scene threads per save, session-8). No change from
  section 4 (second container is game-lifetime, not per-save).
- No new fix: missing event types (section 2) are dead cases, info only.

### Exact next step
1. Tickmain arg2 identity: ctx at 0x1408496c0's call to 0x14084cc80 (rdx setup),
   plus dump gate-init in 0x1401bbdd0/0x1401bc440 (check mutex at owner+8, CV at
   owner+0x58, zero at owner+0xa0) to name the sim-owner type and its ctor callers.
2. Menu/autosave/vehicle-load fs owners: [rbp-0x38] setter in 840b50 before
   @0x1408453ae; r13 def in 80e700 before @0x14080e930; caller stack-arg source for
   [rbp+0xa8] in 5d8960/5ddc50. Decides whether menu/main threads share the sim gate.
3. Pseudo slot1 wiring: dump 0x140572130 (does it pass [this+0xb8] as rdx to
   566ac0?) and factory arg2 at callers @0x140575251/0x14057591f.
4. 4f24e0 arg2 use (second container): head dump + scan for disp 0x88/0x178 and
   17d580 calls inside 0x1404f24e0.
5. The 5 base-only vt push sites (session35 W2): identify push sites with a base
   GTL/LTG vt lea and no derived overwrite in the 32-insn window; confirm type-0
   no-op objects or find the missing producer.

## 2026-12-09 01:12 UTC
- What I looked at: tenth Worker-I session. CONCURRENCY/RECOVERY NOTE: three cycles
  overlapped this hour (two loop.sh instances). A beam cycle appended the 01:10 entry
  harvesting unrecorded sessions 32-35; a second beam cycle appended the 01:11 entry
  harvesting 32-38 (incl. a session38 rerun, 479-line dump). This session ran
  independently (worker-I/session39a.py + dump, plus objdump spot checks) and agrees
  with the 01:11 entry on fs naming and gate aliasing; where this entry differs it
  says so. New work here: queue_shutdown/never-started join semantics (01:10
  next-step 4, not covered by 01:11) and LTG dispatch-case liveness by objdump.
  SYMBOLS-I.txt appended (thread_task_queue_shutdown extension line + fs-op lines
  paralleling the 01:11 cycle's lines 80-89; names differ only in suffixes except
  0x1401f1ce0, see section 3 — last-line-wins applies, check-in adjudicates).
  TYPES-I.h fs-gate comment corrected (setter is arg2+8, not arg1+8).

### 1. queue_shutdown on a never-started queue ABORTS (no deadlock); P-I16 guard pinpointed
- `thread_object_join` @0x14017ca90 (97B, full dump session39a Q1): `cmp dword
  [rcx+8],0; je abort1` @0x14017ca96-9d -> mov ecx,1; call 0x14095efb8; int3.
  Self-join (tid==GetCurrentThreadId via 0x140963f68) -> efb8(5)+int3 @0x14017cadb;
  wait failure -> efb8(2)+int3 @0x14017cae6. Success path copies the handle/tid pair,
  calls 0x140963f70, zeroes [obj]/[obj+0x10].
- `thread_task_queue_shutdown` @0x14017d3c0 calls that join UNCONDITIONALLY
  @0x14017d436 (rcx=queue, thread member at queue+0) — there is no joinable/started
  check before it, and a post-join assert `cmp dword [rbx+8],0; jne abort`
  @0x14017d557. A never-started queue ctor zeroes the thread member (session 2), so
  tid==0 and shutdown takes the efb8(1) abort path — it does NOT hang, it crashes.
- Consequence for P-I16 (lazy-spawn / skip-spawn ctor for scratch scenes): the fix
  MUST add a guard `if ([queue+8]!=0) join` in 0x14017d3c0 before @0x14017d436
  (and the same consideration in mm_thread_object_stop_and_join 0x14017cd90, which
  tail-jmps the same helper per session 3; the ocean wrapper already gates its stop
  on its started byte). With that one guard, lazy spawn-on-first-push in queue ctor
  0x14017d220 is safe. SYMBOLS-I extension line for 0x14017d3c0 appended.

### 2. FS gate aliasing: accept the 01:11 upgrade; two corrections to the 01:10 entry
- ACCEPTED (01:11 section 1, register-provenance in rerun session38): the fs gate
  for update-thread fs_read (0x140790850) and copy_directory_tree (0x1407425a0) and
  for streaming-thread saves (slot1 via [task+0x130]) is the SAME object,
  tickmain_arg2+8 (rdx of 0x14084cc80, saved rsi=rdx @0x14084ccac). Corroborated
  independently here: pusher 0x140777700 head @0x14077772b `mov r15,r8`; store
  `lea rcx,[r15+8]` @0x14077792d -> `mov [rax+0x130],rcx` @0x14077793d (session33 A1);
  at the 7425a0 site r8=rdi @0x140742761 with rdi=rdx(arg2) @0x14074261e (session32 A2,
  objdump re-verified). So P-I15's core pair (update reads/copies vs streaming saves)
  serializes untimed on one gate — upgrade stands.
- CORRECTION to 01:10 section 1: "49 mutex_init sites, every one lea [reg+8]" is
  false — session32 A4 contexts show lea rcx,[rbx+0x18] @0x14018b87f, lea [rdi+0x10]
  @0x1404bd785, add rcx,0x10 @0x140794f1f etc. (mm_thread_task sync blocks live at
  task+0x10, not +8). The fs-specific claim (sampled fs callers pass owner+8 or a
  stored ptr equal to owner+8) is unaffected.
- CORRECTION to 01:10/TYPES carried into both: save-task [task+0x130] =
  (7425a0 arg2)+8, NOT "(first arg)+8" — arg1/rcx is [world]+0x38 (session32 A2,
  session36 F3). TYPES-I.h errata (beam) + comment fix (this session) both applied.

### 3. LTG producers + dispatch-case liveness (nuance vs 01:11 section 2)
- Producer sites found for the remaining LTG missing types (session33 B1 census +
  session39a E1 vptr/queue forms): imm5 @0x14078c50b (vptr 0x140b62cb0 =
  c_event_logic_to_game_analytics_progress, slot1imm=20 per B1; push rcx=rsi),
  @0x14078f85d and @0x14079012d (vptr 0x140b4acb0; push rcx=lea [r14+0x340]);
  imm11 @0x1407b476b/@0x1407b4860 (vptr 0x140b12530; push rcx=[rbp-0x80] stack queue,
  in c_game_state_simulation.virtual_160); imm54 @0x140743cdf (vptr 0x140b786a8;
  push rcx=lea [r14+0x340], inside 0x1407425a0 on the update thread) and
  @0x1407b4614 (same vptr; push rcx=lea [rsi+0x5c0], virtual_160).
- Dispatch cases are LIVE CODE (objdump first-insns, table @0x1407b9208): type5
  @0x1407b639d, type11 @0x1407b6a56, type32 @0x1407b779c, type54 @0x1407b8ad9,
  type57 @0x1407b8ed2 (call 0x1406074f0; jmp epilogue), type67 @0x1407b91b0 — none is
  the shared epilogue @0x1407b91d6. Control: GTL table @0x140794460 reproduces
  session30 (6->0x140794405 epilogue, 31/39/40/48/57/59 real cases).
- NUANCE vs 01:11 section 2 ("dispatch cases unreachable, dead/reserved"): that rests
  on (a) producer census and (b) dispatcher taking type from vtable slot1. The imm5a
  object above carries a DERIVED LTG vptr (slot1=20) with field [obj+8]=5 — field and
  slot1 disagree, so which source the dispatcher uses decides reachability, and it is
  not yet pinned for generic objects. imm54b/59/31/67 producers push to [root+0x5c0]
  queues while imm54a/40/39/6/57 push to [root+0x340] (session36 P3) — if +0x5c0 feeds
  7b6060, LTG54's live case IS reachable. LTG32 producer still not found (no imm32
  [x+8] store in the B1 census). Both hypotheses open; consumer mapping is next-step 6.
- Fs-op additions vs 01:11 section 3: (i) 0x1401f1ce0's ticket gate is ARG2, not arg1
  — head @0x1401f1d0d mov rbx,rdx; @0x1401f1d2b mov rcx,rdx; lock; submit [rbx+0x9c]
  (rcx arg1 is saved to r14 and unused for the gate here). Beam's line names it
  fs_write_temp_string_file(gate,...) implying arg1; my SYMBOLS-I line (appended
  after, last-wins) records the anomaly. Its 4 callers' arg2 derivations are
  untraced. (ii) 0x1401f3a80 slash-normalizes the path ('/'->'\\' @0x1401f3b80-390)
  before calling recursive 0x1401f4770 @0x1401f3bad, ticket finish immediately after.

### Proposed fixes (updates only)
- P-I16 REFINED: lazy-spawn fix = queue ctor 0x14017d220 spawn-on-first-push PLUS
  one guard in thread_task_queue_shutdown 0x14017d3c0: skip join @0x14017d436 when
  [queue+8]==0. Without the guard a never-started queue aborts (efb8(1)+int3), it
  does not deadlock — so the guard is a correctness prerequisite, not an optimization.
  Same guard audit needed for mm_thread_object_stop_and_join 0x14017cd90 callers.
- P-I15: accept 01:11 upgrade (shared tickmain_arg2+8 gate across update/streaming
  for the core pair). No change to options.
- P-I17: no new fix. Missing-event reachability unresolved (section 3) — info only
  until the +0x5c0 consumer is mapped.

### Exact next step
1. (From 01:11) Tickmain arg2 identity: rdx setup at slot1 0x1408496c0's call to
   tickmain 0x14084cc80; gate-init dumps in 0x1401bbdd0/0x1401bc440 (mutex owner+8,
   CV owner+0x58, zero owner+0xa0) — name the sim-owner type + ctor callers.
2. (From 01:11) Menu/autosave/vehicle-load fs owners (840b50 [rbp-0x38] setter,
   80e700 r13 def, 5d8960/5ddc50 [rbp+0xa8] source) — do main/menu threads share
   the sim gate?
3. (From 01:11) Pseudo slot1 wiring: does 0x140572130 pass [this+0xb8] as rdx to
   0x140566ac0; factory 0x140571f30 arg2 at callers @0x140575251/@0x14057591f
   (session39a Q2 confirms 566ac0 uses rdx verbatim: r15=rdx @0x140566af3,
   rcx=r15 at fs_read @0x140566dea).
4. (From 01:11) 0x1404f24e0 arg2 use (second container) + the 5 base-only vt push
   sites (session35 W2).
5. Map the [root+0x340] vs [root+0x5c0] logic queues to consumers: census pop sites
   (0x140694230 callers, e.g. 86a4c0 @0x14086aa93 rcx=[rbx+0xce6b8] for 790850) and
   find who pops +0x5c0-rooted queues — decides missing-type reachability (section 3).
6. Audit mm_thread_object_stop_and_join 0x14017cd90 callers for never-started
   objects (same efb8(1) abort shape as section 1); check 0x1401f1ce0's 4 callers'
   arg2 = gate derivations.

## 2026-12-09 01:16 UTC
- What I looked at: eleventh Worker-I session. Executed every item of the 01:12
  "Exact next step" list. New scripts worker-I/session40.py (dump 1412 lines,
  24 s), session41.py (838 lines), session42.py (129 lines): fast single-pass
  E8 census (stop_and_join x3, queue_shutdown x11/7 funcs, thread_join x2,
  fs1ce0 x4, vehload 5d8960/5ddc50 x1 each, gateinits x1 each, pop694230 x6,
  logic_push 379, pseudo_factory x2, f24e0 x2, tickmain x2) + targeted
  register-provenance dumps. SYMBOLS-I.txt appended 7 lines; TYPES-I.h gained
  a session-40-42 block under i_fs_ticket_gate.

### 1. Tickmain arg2 identity RESOLVED (01:12 next-step 1): mm_platform_api object
- Slot1 0x1408496c0 loads tickmain args from update_thread fields (this =
  update embed at game+0xce1a0): r8=[this+0x98] @0x140849743, r9=lea [r8+0x280]
  @0x14084974a, rdx=[this+0x90] @0x140849751, rcx=[this+0x88] @0x140849758,
  call tickmain 0x14084cc80 @0x14084975f.
- Setters (only ones): c_application_state_game::virtual_16 0x14084b0d0
  (r14=rcx=game, rbx=rdx @0x14084b11e, r13=r8 @0x14084b11b) stores
  [r14+0xce228]=r14 @0x14084b143, [r14+0xce230]=rbx @0x14084b14a,
  [r14+0xce238]=r13 @0x14084b151 (game ctor 0x140899650 zeroes the same three
  @0x1408997b1/b8/bf). So tickmain rcx = the game object itself, rdx = arg2.
- Arg2 type: mm_platform_base/mm_platform_api. Platform ctor 0x1401bc440
  (sole E8 caller WinMain-init 0x14089c3d0 @0x14089c3e7) inits exactly the
  two arg2 structures tickmain/steppers use: (a) ticket gate at this+8
  (rbx=lea [rcx+8] @0x1401bc45b, mutex_init 0x14095e8a0 @0x1401bc473, CV_init
  [rbx+0x50] @0x1401bc47d, [rbx+0x98]=0 @0x1401bc485) — this is the fs gate
  all sampled update/streaming fs calls take as lea [arg2+8]; (b) subobject
  at this+0x1a0 (zeroed +0/+8/+0x10/+0x18/+0x20 @0x1401bc4e9-f7, mutex_init
  at +0x28 @0x1401bc50b) matching lea [arg2+0x1a0] -> 0x1401acca0/0x1401acee0
  in tickmain @0x14084ccb2 (helpers lock [sub+0x28], ring ptr [sub+0x18],
  count [sub+0x20], entry stride 0x58, time_ns stamps). Ctor final vtable
  store is mm_platform_api 0x140b59148 @0x1401bc590 (base vt 0x140b87988
  first @0x1401bc458). Claim scoped: arg2's type is not re-derived from its
  own RTTI here; the +8-gate/+1a0-subobject layout match plus sole-ctor
  provenance is the evidence.
- Second gate in same ctor: 0x1401bbdd0 (sole caller 0x1401bc440 @0x1401bc540,
  rcx=lea [platform+0x2c8]) inits a ticket gate at subobject+0x580 =
  platform+0x848 (mutex_init @0x1401bbf35, CV [gate+0x50] @0x1401bbf3f,
  [gate+0x98]=0 @0x1401bbf45). No sampled fs caller uses platform+0x848;
  all sampled use +8. (Session-33 gate-init census already listed 1bbdd0.)

### 2. Menu / autosave / vehicle-load fs owners (01:12 next-step 2)
- Vehicle-load: ONE gate at game+0x18440, not the platform gate. Stepper
  0x14086a4c0 (rcx=game from tickmain @0x14084d0eb, r15=[rbp-0x70]=rcx
  @0x14086a520, reloaded r15=[rbp-0x70] @0x14086b1f6 before the call) passes
  stack arg5 = lea [r15+0x18438] @0x14086b266/26d ([rsp+0x20] @0x14086b26d)
  to 0x1405d8960 @0x14086b28b; in 5d8960 gate rcx=[rbp+0xa8]+8
  @0x1405d8c32/39 (arg5 slot: 0 stores to [rbp+0xa8] in 5d8960 — session40
  S3). 5ddc50: [rbp+0xa8]=rdx @0x1405ddcce (its arg2 home; head
  @0x1405ddc50-dcce), sole caller 5d8960 @0x1405d9411 passes rdx=r15 with
  r15 reloads from [rbp+0xa8] @0x1405d8e68/9031/9111 (= the same arg5 lea),
  gate rcx=[rbp+0xa8]+8 @0x1405e002a/31. Both vehload fs ops share
  game+0x18440.
- Autosave 0x14080e700: gate = arg2+8 (r13=rdx @0x14080e724 is the only r13
  def before the site; lea rcx,[r13+8] @0x14080e930). All 3 E8 callers are
  in c_game_state_vehicle_editor (v48 @0x1407da62b rdx=r13; v160
  @0x1407ffcaf/@0x1408001f0 rdx=[rbp-0x50]) — editor-supplied owner,
  identity untraced (next step 3).
- Menu 0x140840b50 (c_application_state_menu::virtual_176, main thread):
  per-case gates, all owner+8-form but case-dependent scratch slot
  [rbp-0x38] (11 stores). The fs_write site @0x1408456ad takes rcx=r13
  loaded from [rbp-0x38] @0x1408453ae; one feeding setter is
  lea rsi,[r14+8] @0x140844f48 -> [rbp-0x38]=rsi @0x140844f4c with
  r14=rdx (menu arg2, @0x140840b8a) — i.e. menu_arg2+8 in that case; an
  in-loop setter @0x14084542c/e33 stores lea [rbp+0x368] (a local) for
  other cases. Which setter feeds the @8453ae load depends on the
  jump-table case entry (no direct jmp to 0x1408453ae exists — session42
  U2); not pinned this session. Menu 1f1ce0 call @0x140842dfd: rdx=r12
  with r12=lea [rbx+8] @0x140842d08 in the preceding chunk (rbx def before
  that instruction untraced).
- 1f1ce0 callers (01:12 next-step 6, gate half): all 4 pass the gate as
  ARG2 — 0x14020c22f lea [rdi+8], 0x1403907cb lea [r14+8], 0x1404c3fd8
  lea [rdi+8] (rdi=r8 arg3 of that func), menu @0x140842dfd rdx=r12
  (=owner+8 form above). Arg1/rcx is a path/object arg, unused for gating
  (confirms the session-10 anomaly line; no new symbol needed).

### 3. Pseudo-tile wiring RESOLVED (01:12 next-step 3)
- Slot1 0x140572130: rsi=[rcx+0xb8] @0x14057215a, rdx=rsi @0x14057219c,
  call loader 0x140566ac0 @0x14057219f. Loader uses arg2 VERBATIM as the
  fs gate: r15=rdx @0x140566af3, fs_read_file rcx=r15 @0x140566dea.
- Factory 0x140571f30: rbx=rdx @0x140571f4b -> [task+0xb8]=rbx
  @0x140571faf. Callers: @0x140575251 rdx=[rbp-0x20] with
  [rbp-0x20]=rdx @0x140573edc (enqueue_a 0x140573e60 arg2); @0x14057591f
  rdx=r15 with r15=rdx @0x14057569e (enqueue_b 0x140575680 arg2).
- Enqueue callers (sole, orchestrator 0x1405797b0): A @0x140579de5
  rdx=r10 (r10=rdx @0x1405797d2, orchestrator arg2); B @0x140579cc9
  rdx=[rsp+0x128] (forwarded stack slot, reloaded r10=[rsp+0x128]
  @0x14057999d in same func). So pseudo gate = orchestrator arg2, already
  a gate pointer (not owner+8 computed by loader). Upstream identity of
  orchestrator arg2 (callers 0x1405891f0 from 5ebd20/86a4c0/7b9e63) is the
  residual — next step 1.

### 4. 4f24e0 (second container) RESOLVED + logic-queue consumers (next-steps 4, 5)
- 0x1404f24e0 (163 B): rbx=rdx @0x1404f2504; if [arg1+0x84]!=0 it builds a
  stack struct and calls [arg2's vtable+8] @0x1404f2564. Full-body scan:
  no disp 0x88/0x178 touches, no calls to thread_task_queue_push/ctor/
  shutdown. The second container (game+0xb67b0, passed as 569fd0 arg4 r9
  -> rdx) is used only as this polymorphic arg2 — no queue work. Closed.
- Pop census for 0x140694230 (6 sites, 3 funcs): main-thread
  c_application_state_game::virtual_48 0x14084d380 pops queue at
  [rsi+0xce600] @0x14084d536/53d and dispatches each object to LTG
  dispatcher 0x1407b6060 @0x14084d572 (rcx=[rsi+0xce190], rdx=r15, r8=r14,
  r9=[r14+0x280]); update steppers pop [game+0xce6b8] and dispatch to GTL
  0x140790850 (@0x14086aa93/ae7 in 86a4c0, @0x14086d05a/b9 in 86cfa0).
  So game+0xce600 -> LTG on main, game+0xce6b8 -> GTL on update.
- Producer queue forms: dispatcher-internal pushes use lea [rsi+0x340]
  (GTL side, rsi=r9 arg4 of 790850 @0x1407908bb) and lea [rsi+0x5c0] (LTG
  side funcs 7b3100/7b5e00/7b9c40, rsi=r8 arg3 of 7b310up @0x1407b3167) —
  different root objects than game, so offset arithmetic alone does not
  identify them with ce600/ce6b8. Direct-to-ce6b8 GTL producers verified
  in section 5. Matching +340/+5c0 roots to ce600/ce6b8 consumers is
  next-step 4.

### 5. The 5 base-only vt push sites RESOLVED (01:12 next-step 4, second half)
All five are derived-vtable objects: the base-vt store is immediately
overwritten by a derived vtable held in a register (no redefinition of
that register between lea and store — session42 U1):
- LTG @0x140747104 and @0x14074735d (in 7425a0): lea rsi -> vt
  0x140b03d60 c_event_logic_to_game_add_camera_shake (COL 0x140bc78f8),
  slot1 imm=34 @0x140746fae; then [rax]=base 0x140b13308 @0x1407470e8,
  [rax]=rsi @0x1407470f2/[rax]=rsi @0x14074734b. Payload [obj+8] is a
  float, [obj+0xc]=1 — type comes from slot1, as expected.
- LTG @0x14074939f (7425a0): rdi lea @0x14074927b -> vt 0x140ba34d0
  c_event_logic_to_game_set_handle_text, slot1 imm=49; stores
  [rax]=base @0x14074936f then [rax]=rdi @0x140749372, [rax+8]=1.
- GTL @0x14092df25 (0x14092dc10) and @0x14092e315 (0x14092e000): rbp lea
  @0x14092dc72/@0x14092e062/@0x14092e1f4 -> vt 0x140b5ad68
  c_event_game_to_logic_set_is_simulation_paused, slot1 imm=1; stores
  [rax]=base 0x140ba3160 then [rax]=rbp, [rax+8]=0; push rcx =
  lea [rdi+0xce6b8] @0x14092df1e/@0x14092e30e (rdi=rcx arg1 of those
  funcs, the game object) — direct producers into the GTL ce6b8 queue
  consumed on the update thread (section 4).
Conclusion: no type-0 no-op objects among the 5; the base-vt store is dead
(runtime-overwritten) in all five. Missing-type reachability: GTL type1
(set_is_simulation_paused) is live via ce6b8; LTG 34/49 producers push to
queue bases r12/r14 in 7425a0 (r12/r14 reloads from [rbp-0x20] stack arg
@0x140746393/@0x140748f90) — consumer identification for those two queues
remains open (next-step 4).

### 6. stop/join audit (01:12 next-step 6): one unguarded never-started path
- mm_thread_object_stop_and_join 0x14017cd90 callers (E8 x3, complete):
  (a) network wrapper 0x14023ea20 @0x14023ea34 — NO started check at the
  site or in the wrapper head (mov rdi,rcx; call cd90; then WSACleanup
  @0x14023ea39). Sole caller: c_application_data dtor 0x14027d2f0
  @0x14027d391 (rcx=lea [rdi+0x280], unconditional). The network thread
  object (mm_network_api at app_data+0x280) is started in its ctor only
  when WSAStartup succeeds (session 3); on WSA failure the thread member
  stays zero and this dtor path reaches thread_object_join 0x14017ca90,
  which aborts via 0x14095efb8(1)+int3 when tid==0 (session 10). Static
  evidence only (ctor tail on the WSA-fail path was not re-dumped —
  next step 6), but no guard exists at any of the three layers
  (dtor site, wrapper, cd90 — cd90 sets [obj+0x70]=1 and tail-jmps join).
  (b) game virtual_24 @0x14084c885 gated by cmp [rcx+0x331],0
  @0x14084c86c/87c. (c) stop wrapper 0x14084df30 (18 B) called only from
  ring dispatch 0x14084e2b0 @0x14084e300 gated by current==[rbx+0xce190]
  && [rbx+0x331]!=0 @0x14084e2eb-fb; start side sets [this+0x331]=1
  before the ccc0 tail-jmp (session 3). Game update-thread stop is safe.
- thread_task_queue_shutdown 0x14017d3c0 callers (E8 x11): all
  unconditional except pointer-null skips (state_transition sites test
  rdi/rbx/rbp !=0 before @0x14089cc9b/cd51/ced8, @0x1408e0cda/e11aa,
  @0x1408ec7b8). Every queue passed is a ctor-spawned queue (ctor always
  _beginthreadex, session 2), so tid!=0 in current code — the P-I16
  lazy-spawn guard (session 10) remains a prerequisite only for that
  proposed change, not a live bug.
- thread_object_join 0x14017ca90 E8 sites: only queue_shutdown
  @0x14017d436 and ocean bespoke stop @0x1402bc979 (cd90 tail-jmps it).

### Proposed fixes (updates only)
- P-I18 (new): guard the network stop path. One-site fix options:
  (i) in mm_network_api_stop_and_wsacleanup 0x14023ea20, skip cd90 when
  [obj+0x10]==0 (tid); or (ii) single-point guard inside
  thread_object_join 0x14017ca90: return cleanly when tid==0 instead of
  efb8(1)+int3 — this also covers cd90's other callers and any future
  lazy-spawn queue (subsumes session-10's P-I16 guard for queues, but
  keep the explicit queue_shutdown guard too if abort-as-assert is
  wanted there). Why: on a machine where WSAStartup fails (winsock
  missing/broken), app-data destruction currently aborts instead of
  shutting down cleanly. Risk: low — the abort-as-assert value is
  debugging convenience; game-thread callers are already started-flag
  gated, so behaviour there is unchanged.
- P-I15 narrowing update: tickmain arg2 is now identified (mm_platform_
  api, gate at +8). Menu/autosave/vehicle-load/pseudo gates are
  per-owner arg2 gates (vehicle-load at game+0x18440), NOT the platform
  gate — so P-I15's shared-gate contention remains scoped to the core
  pair (update-thread fs_read/copy vs streaming saves on platform+8).
  No change to the proposed options.
- P-I16 unchanged.

### Exact next step
1. Orchestrator arg2 upstream: 0x1405891f0 stack-arg sources from
   0x1405ebd20 @0x1405ec072 and 0x14086a4c0 @0x14086af7c — is the pseudo
   gate platform+8 (i.e. does the pseudo loader join the P-I15 gate)?
2. Menu case entry for the 0x1408453ae chunk (jump table at
   [rdx+rax*4+0x8461b4] in 840b50 head @0x140840bcc) and rbx def before
   lea r12,[rbx+8] @0x140842d08 — pins menu gate owner(s).
3. Autosave arg2 owners in vehicle_editor: r13 def in v48
   (0x1407da625 site) and [rbp-0x50] setter in v160.
4. Map [root+0x340] (790850 arg4 rsi=r9) and [root+0x5c0] (7b3100 arg3
   rsi=r8) producer queues to the ce6b8/ce600 consumers, and the
   r12/r14 queue bases at the LTG34/49 pushes in 7425a0 — closes
   missing-type reachability for LTG types whose producers are known
   but whose queue consumer is not yet offset-matched.
5. Tickmain arg3 identity: [update+0x98] setter r13=r8 in virtual_16 —
   find virtual_16 (+0x80 slot) callers in the state manager and their
   r8 setup.
6. Verify network ctor 0x14023e580 WSA-fail tail leaves the thread
   member zero (confirms P-I18 trigger statically).

## 2026-12-09 01:20 UTC
- What I looked at: eleventh Worker-I session. RECOVERY + CONCURRENCY NOTE: a server
  restart killed session37 mid-G9 and the first session38 run (pefile module lost;
  reinstalled pefile-2024.8.26 into worker-I/pylib). Meanwhile two more loop cycles
  raced this worker, appended the 01:10/01:11/01:12 entries above, reran session38
  (479-line dump, DONE38), and updated TYPES-I.h (mtime 01:16). This entry therefore
  records ONLY items not already covered there, from my session36/37 reruns +
  session39.py (231 s, dump 550 lines). No new SYMBOLS-I lines this session (no new
  confident names); TYPES-I.h tail already carries the platform-gate note cited below.

### 1. Tickmain arg2: slot1 loads pinned (01:11/01:12 next-step 1, partial)
- Slot1 0x1408496c0 -> tickmain call @0x14084975f (session39 J1): rcx=[this+0x88]
  @0x140849758, rdx=[this+0x90] @0x140849751, r8=[this+0x98] @0x140849743,
  r9=r8+0x280 @0x14084974a (this = update_thread embed at game+0xce1a0, so absolute
  game+0xce228/ce230/ce238). The fs gate used by update/streaming is therefore
  [game+0xce230]+8. Per TYPES-I.h tail (beam cycle, not re-verified here): setters
  in virtual_16 0x14084b0d0 ([game+0xce230]=rbx = its rdx arg2 @0x14084b14a), game
  ctor zeroes all three @0x1408997b1/b8/bf, and platform ctor 0x1401bc440 inits a
  ticket gate at this+8 (mutex @0x1401bc473, CV @0x1401bc47d, zero @0x1401bc485)
  plus a profiler subobject at this+0x1a0 matching tickmain/stepper
  lea [arg2+0x1a0] calls. So tickmain arg2 is mm_platform_base-shaped; identity of
  the object stored by virtual_16 callers is the remaining hop (Next step 1).

### 2. 777700 caller census: only the 7425a0 path is proven to share the gate
- All 5 E8 callers of scene_load_ensure_streaming_task 0x140777700 and their r8
  (= save-task gate owner, [r8+8] stored to [task+0x130]) at the call (session39 J5):
  0x140741cf0 @0x140742245 r8=r12 (its rdx, @0x140741d17; its own caller passes
  rdx=rsi @0x1407a3001 in simulation virtual_8 — rsi there untraced);
  0x1407425a0 @0x14074276a r8=rdi (its rdx = tickmain arg2 — the proven shared gate,
  01:11 section 1); 0x140790850 @0x140790aad r8=r14; 0x14084f550 @0x14084fd31 r8=rsi;
  0x14086dd80 @0x14086de68 r8=r14. The four non-7425a0 owners are untraced and may be
  distinct per-owner gates; "one shared gate" is proven only for the 7425a0 path.

### 3. Pseudo factory arg2 forms (01:11 next-step 3, partial)
- Factory 0x140571f30 stores arg2 (rdx) into [task+0xb8] @0x140571faf (rbx=rdx
  @0x140571f4b). At its two call sites (session39 J3): 0x140573e60 @0x140575251
  passes rdx=[rbp-0x20] (a frame slot of 573e60 — setter untraced); 0x140575680
  @0x14057591f passes rdx=r15 (register def untraced). Slot1 forwarding
  [task+0xb8]->566ac0 rdx was already established (session 4); the gate-pointer
  origin is still two hops away on both paths.

### 4. 790850 fs_read r14 provenance nuance (residual on 01:11 section 1)
- The fs_read @0x140791849 (lea rcx,[r14+8] @0x140791839) is gated by
  cmp [event+0x18],1 @0x140791810. Jump-table entries in its region (session39 J4,
  table @0x140794460): type37->0x140791550, 38->0x14079158e, 49->0x1407915bd,
  59->0x1407914fb, 60->0x14079144c, 61->0x140791487. Binary-wide r14 defs in
  790850 before the site are exactly 4 (session38 H4): entry r8 @0x1407908be,
  [rax+0xbb9f8] @0x140790944, [rsp+0x70] @0x140790c0f, [rax+rdx*8] @0x140791347 —
  all below every case entry >=0x14079144c. So the entry-value (r8=tickmain arg2)
  hypothesis is consistent, but a case path that jumps forward through
  @0x140791347's block cannot be excluded without full CFG. Claim stays
  "gate = tickmain_arg2+8 on the stepper-arg side; dispatcher-internal r14
  survival assumed, not CFG-proven".

### 5. Vehicle-save push func callers (second container, completes 01:11 section 4)
- 0x140549660 (vehicle_save queue push @0x140549943, rcx=[rdi+0x88]) has exactly 3
  E8 callers (session39 J7), NONE passing the game container: 0x1405d9450
  @0x1405da3d5 rcx=[r15+0x10]; 0x1405dbe70 @0x1405dcde6 rcx=[r15+0x10]; chunk
  @0x14086872b rcx=lea [rbp+0x16a50] (stack-local object, 0x140868780 cluster).
  Combined with 01:11 (569fd0 passes game container only to 0x1404f24e0 arg2), the
  game container's vehicle_save queue has no push site on any traced path; its
  vehicle_tick queue likewise (boot task only). 0x1404f24e0 remains the residual.

### Proposed fixes (updates only)
- None new. P-I15/P-I16 as refined at 01:11/01:12. Section 2 caveat: if the four
  other 777700 callers use distinct owners, their save tasks already have their
  own gates — no action implied either way.

### Exact next step
1. Virtual_16 0x14084b0d0 caller census + rdx (arg2) source: is the stored
   platform-shaped object the mm_platform_base from WinMain init, and who calls
   virtual_16 with it? Names the tickmain_arg2 owner type.
2. Factory arg2 two-hop trace: setter of [rbp-0x20] in 0x140573e60; r15 def in
   0x140575680 before @0x14057591f.
3. 777700 non-7425a0 owners: rsi provenance in 0x14084f550 @0x14084fd31, r14 case
   path in 0x140790850 @0x140790aad and 0x14086dd80 @0x14086de68.
4. (Open from 01:12) 0x1404f24e0 arg2 use; [root+0x340] vs [root+0x5c0] queue
   consumers; the 5 base-only vt push sites.

## 2026-12-09 01:22 UTC
- What I looked at: twelfth Worker-I session. Executed the 01:16 + 01:20
  "Exact next step" lists: orchestrator/pseudo gate upstream, menu case +
  rbx chunk, autosave owners, [root+0x340]/[root+0x5c0] queue roots +
  7425a0 r12/r14 bases, tickmain arg3/virtual_16 dispatch, network WSA
  tail, 777700 non-7425a0 owners. Scripts worker-I/session{43..49}.py +
  dumps (2072/939/370/330/83/201/60 lines; session45 first run crashed on
  a .pdata-gap chunk at 0x14089c620 — guarded and rerun clean). SYMBOLS-I
  appended 5 lines (2 extensions, 1 correction, 1 new autosave, 1 pseudo
  extension); TYPES-I.h tail errata appended (VERBATIM loader claim was
  wrong — see section 1).

### 1. Pseudo-tile gate RESOLVED for all 3 paths (01:16 next-1 + 01:20 next-2)
- Forwarding chain, re-verified this session: 5891f0 saves r14=rdx
  @0x14058922d and calls orchestrator @0x140589344 with rdx=r14
  @0x140589324. Orchestrator homes rdx at entry+[rsp+0x10] before pushes
  @0x1405797ba; after 8 pushes + sub 0xd8 that home is [rsp+0x128] and
  there are ZERO stores to [rsp+0x128] in 5797b0 (session43 A2).
  B-path (enqueue_b 575680 @0x140579cc9): rdx=[rsp+0x128] @0x140579cbe
  (direct reload). A-path (enqueue_a 573e60 @0x140579de5): rdx=r10
  @0x140579ddf; r10 = rdx @0x1405797d2 or reload [rsp+0x128] @0x14057999d;
  A-block @0x140579cd3 is entered ONLY via jne @0x1405799ec (session49
  W1), before the ring-loop r10 clobbers @0x140579a56/@0x140579b26
  (B-block entries @0x1405799f5/@0x140579acd are immune: direct load).
  No r10 def in [579c57,579de5] (session49).
- Enqueue->factory->loader: enqueue_b r15=rdx @0x14057569e (only def);
  enqueue_a [rbp-0x20]=rdx @0x140573edc (only qword store before factory
  site); factory stores [task+0xb8]=rbx(rdx) @0x140571faf with NO add
  (rbx defs session48 V1). Slot1 passes rdx=[task+0xb8] @0x14057219c.
  Loader 566ac0: r15=rdx @0x140566af3, then **add r15,8 @0x140566d4a**
  (only two r15 defs before fs_read; no jump into (566d4a,566dea) skips
  it — session49 W2). CORRECTION: the TYPES-I.h "arg2 VERBATIM" note
  (and SYMBOLS-I 566ac0 line) missed the +8; fs gate is arg2+8.
- 5891f0 arg2 at its 3 E8 sites (session43 A3):
  (a) 86a4c0 @0x14086af7c: rdx=rsi=[rbp-0x68]; only qword store to that
      slot before the site is @0x14086a519 mov [rbp-0x68],rdx (entry;
      later dword stores @86b91f+ are after the site) = tickmain arg2.
  (b) 5ebd20 @0x1405ec072: rdx=[rbp+8]; ONLY store @0x1405ebd97
      mov [rbp+8],r8 (its arg3). Sole E8 caller is 7425a0 @0x1407462cb
      (session44 P2): r8=rdi=[rbp-8] @0x1407462bd/@7462c1, and
      [rbp-8]=rdx in 7425a0 @0x140742621 = tickmain arg2.
  (c) spawning chunk @0x1407b9e63: chunk 0x1407b9d2c is fallthrough
      continuation of virtual_48 @0x1407b9ce0 (last insn @0x1407b9d28,
      no ret/jmp between; gated by cmp global 0x140cef64f @7b9d17-22).
      Frame: homes [rsp+8/10/18/20]=rcx/rdx/r8/r9, 7 pushes + sub 0x130
      => chunk [rsp+0x178]=rdx home, [rsp+0x170]=rcx, [rsp+0x180]=r8,
      [rsp+0x188]=r9. rdx=[rsp+0x178] @0x1407b9e5b = spawning arg2.
- Conclusion: pseudo loader fs gate = **tickmain_arg2+8** on paths (a)
  and (b) — the pseudo-tile streaming loads JOIN the P-I15 core gate
  (update reads/copies + streaming saves + pseudo loads, untimed, one
  gate). Path (c) gate = spawning_virtual48_arg2+8 (alias to tickmain
  arg2 unproven — see next step 2).

### 2. Menu gates RESOLVED (01:16 next-2)
- Jump table @0x140840bcc: rdx=imagebase, table VA 0x1408461b4, index
  r9-1 (0..0x50). Case idx77 (r9=78) -> 0x140844e96 (session45 R3b).
  In [844e96,8453ae]: exactly ONE unconditional jmp (@844ebc ->
  844ece, forward, before setter), ZERO r14 defs, ZERO branches from
  outside into (844f4c,8453ae) (session46 T1). Setter one-liner:
  lea rsi,[r14+8] @0x140844f48 -> mov [rbp-0x38],rsi @0x140844f4c,
  r14=rdx (menu arg2) @0x140840b8a head save.
- fs_write loop: r13=[rbp-0x38] loaded ONCE @0x1408453ae (only r13 def
  in [8453ae,8456ad]); in-loop store @0x140845433 ([rbp-0x38]=
  lea[rbp+0x368], a local) does not touch r13; loop tail jb
  @0x140845731 -> 0x1408453c0 (after the load). fs_write @0x1408456ad
  rcx=r13. => **menu fs_write gate = menu_arg2+8**. (Other [rbp-0x38]
  stores @8426ae/2d22/2e93/3103/3684/3f67/4536/5af0/5ff6 are per-case
  locals [rbp+0x728/798/748/558/578/5a8/6c8], [r15+0xbdc10], or
  1b2530 return — different cases, session43 B3.)
- Menu fs_delete_directory @0x140842d16: rcx=r12=lea[rbx+8]
  @0x140842d08; last rbx def before it is @0x1408428c2
  mov rbx,[rbp+0xe8]; [rbp+0xe8]=rdx @0x140840b8d is the ONLY store to
  that slot (session47 U3). Table targets in [842800,842d08): none;
  unconditional jmps in [842721,842d08): none (session47 U3). =>
  **menu fs_delete gate = menu_arg2+8** as well (1f1ce0 call @842dfd
  in same flow, session43 B4 context).

### 3. Autosave gate owners RESOLVED (01:16 next-3)
- 80e700: r13=rdx @0x14080e724 is the ONLY r13 def in the function;
  gate = lea [r13+8] @0x14080e930 => (80e700 arg2)+8.
- Editor v48 @0x1407da62b: rdx=r13 @0x1407da625. r13 defs before site:
  head @0x1407d6795 (rdx), @0x1407d800f (rax), reload @0x1407da44e
  ([rbp-0x80]). [rbp-0x80] ONLY store: @0x1407d6798 mov [rbp-0x80],rdx
  (head, consecutive with r13=rdx). Straight-line check (session45 R5):
  in [7da44e,7da625] the only unconditional jmps are short forwards
  @7da47c->485 and @7da5a8->5ac; no r13 redef. Paths through the
  @7da44e join (jmp target @7da429) therefore carry arg2; a path
  skipping both head-def and reload would need the @7d800f rax value —
  no such path identified, claim scoped to "arg2 on all traced paths".
- Editor v160 @0x1407ffcaf/@0x1408001f0: rdx=[rbp-0x50]; ONLY store
  @0x1407fdfb3 mov [rbp-0x50],rdx (head; r13=r8 @7fdfad adjacent).
  => gate = editor_arg2+8 in all 3 sites. Editor arg2 identity = the
  state-manager-supplied arg2 (see section 5 alias question).

### 4. Logic-queue roots (01:16 next-4)
- 7425a0 LTG pushes CLOSED: [rbp-0x20] ONLY store @0x140742641
  mov [rbp-0x20],r12; r12 load @0x14074263a mov r12,[rbp+0x908].
  Frame: lea rbp,[rax-0x8d8] @0x1407425af (rax=entry rsp) so
  [rbp+0x908] = entry+0x30 = stack arg6. All 3 callers pass arg6 =
  lea[game+0xce600]: 86a4c0 @0x14086adec (rax=lea[rbx+ce600]
  @86adbd), @0x14086b02d, 86cfa0 @0x14086d3e4 (rax=lea[rsi+ce600]
  @86d3b6). LTG34/49 pushes @0x140746393/@0x140748f90 (rcx=[rbp-0x20]
  -> 236ed0) therefore go DIRECTLY to game+ce600, the queue game v48
  pops for LTG dispatch @0x14084d536. Producer==consumer proven.
- GTL internal pushes: 790850 has 16 lea [rsi+0x340] sites, 11 feeding
  logic_push 236ed0 directly (session44 P5 list); rsi=r9 (arg4)
  @0x1407908bb. Callers: 86a4c0 r9=rdi (head rdi=r9 @86a50b), 86cfa0
  r9=rbp @0x14086d09f with rbp=r9 @0x14086cfb9 (only rbp def) — both =
  tickmain arg4. Slot1 sets tickmain r9 = [update+0x98]+0x280
  @0x14084974a = virtual16_arg3+0x280. Producer queue =
  virtual16_arg3+0x5c0. Sole GTL consumer in binary: stepper pops of
  game+ce6b8 dispatching to 790850 (@86aa93/86d05a). By elimination
  virtual16_arg3+0x5c0 = game+0xce6b8 (i.e. arg3 = game+0xce0f8);
  flagged as elimination arithmetic, not a direct lea.
- LTG sim-side producers: 7b3100 lea [rsi+0x5c0] with rsi=r8 (arg3)
  @0x1407b3167; 7b3100/7b5e00/7b9c40 have ZERO E8 callers (virtual
  dispatch only, session46 T3); dispatcher 7b6060 itself contains no
  lea340/5c0 and no calls to them (session45 R4). By elimination its
  queue (sim_arg3+0x5c0) must be the ce600 queue popped in game v48.
  Queue reachability for LTG types via 7425a0 is now direct (above);
  the 01:12 field-vs-slot1 type-source question for generic objects
  remains open (F-lane).

### 5. Tickmain arg2/arg3 + virtual_16 dispatch: hunt negative
- 8e08d0 phase-block slot+0x10 calls (@8e0a21/a9c/c76/d7c/e84) are on
  the APP object r14=rdx, not the game: chunk 89c620 is
  mov rdx,rcx @0x14089c620; add rcx,0x13d0; jmp 8e08d0 @0x14089c62a
  (objdump-verified). So those +8/+0x10 calls are app-object
  lifecycle hooks with rcx only — not virtual_16.
- Binary-pattern hunts for game slot2 dispatch: call [reg+0x10]
  cluster scan (session43 E2: 38 sites in 14084-1408f clusters, none
  on a game-shaped rcx; nearest is ring-element slot2 @84ca99);
  mov reg,[reg+0x10]+call reg scan (session46 T2: 5 sites, all
  Steam/subsystem); 8ef6f0 is a transition-task allocator, not a
  dispatcher (session46 T2b). Game ctor 899650 sole E8 caller is the
  factory c_application.virtual_136 @0x14089799d (alloc 0xce7c0,
  memset, ctor, store [rsp+0x30], ret — no slot call after ctor).
- Virtual16 arg3 (r13) field evidence (session44 E1): writes bytes
  +0x48..4b, dword +0x228; reads +0x3e8, +0x4ec0/+0x4ec8/+0x4eb8,
  +0x4ed0 — a >=0x4ed8-byte object. Arg2 home [rbp-0x68] loads:
  rdi @84b3ab, r9 @84b7d6, rax @84b830 (forwarded onward). NOTE the
  rbx+0x5c..0xfc xmm writes in E1 are after rbx redefinition inside
  the function and are NOT claimed as arg2 field writes.
- Alias evidence (partial): game v48 forwards its own arg2/arg3 to
  the current substate at slot5 call @0x14084d514 (rdx=r15, r8=r14,
  r15=rdx/r14=r8 head saves @84d3a1/39e, each the ONLY def before the
  LTG site). So within the game hierarchy substates inherit game
  v48's arg2. Whether game v48 arg2 == virtual16 arg2 (tickmain
  arg2) is the remaining alias hop (next step 1/2).

### 6. Network ctor WSA tail CONFIRMS P-I18 trigger (01:16 next-6)
- Thread member zeroed at head: lea rax,[rcx+8] @0x14023e5c5;
  movups [rax],xmm0 (16B) @23e5d1; mov byte [rax+0x10],0 @23e5d4.
- WSAStartup(0x101) @0x14023e9be: eax!=0 -> jne 0x14023e9ed (ret; no
  WSACleanup, no start); version word checks cmp al,1 @23e9d0 and
  shr ax,8/cmp al,1 @23e9d4-d8 -> mismatch jne 0x14023e9e6
  (WSACleanup -> ret @23e9ed). mm_thread_object_start ccc0 ONLY on
  the success path @0x14023e9df. (Session43 F1 dumps.)
- Static consequence: on either failure path the thread member stays
  zero, ctor returns normally, and c_application_data dtor reaches
  mm_network_api_stop_and_wsacleanup (unconditional, session41) ->
  cd90 -> thread_object_join tid==0 abort. P-I18 confirmed.

### 7. 777700 save-task gate owners (01:20 next-3)
Gate store: lea rcx,[r15+8] -> [task+0x130] @0x14077792d/93d, r15=r8.
All 5 callers' arg3 (gate owner) now traced:
- 741cf0 @0x140742245: r8=r12; r12=rdx @0x140741d17 (only def).
  Caller sim virtual_8 @0x1407a3004: rdx=rsi; rsi=rdx @0x1407a2ec7
  (only rsi def; head saves rbx=r9, rsi=rdx, r13=rcx @7a2ec4-ca).
  => sim_v8_arg2+8. (7425a0 path = tickmain_arg2+8, prior sessions.)
- 790850 @0x140790aad: r8=r14. Jump table @0x140794460 case idx2
  (type3) -> 0x140790a5e EXACTLY (session45 R3a). r14 defs before
  site address-wise: @7908be (r14=r8 entry) and @790944
  ([rax+0xbb9f8] inside case block @790934, bypassed by the table
  jump); no branches into [790a5e,790aad). => 790850_arg3+8 =
  tickmain_arg2+8 via steppers (r8=rsi=[rbp-0x68] / r15=rdx).
- 84f550 @0x14084fd31: r8=rsi; rsi=[rbp+0x6f] @0x14084fd27. Slot
  [rbp+0x6f] is NEVER stored (loads only @84fc53/66,84fd27,85056f):
  frame lea rbp,[rax-0x5f] @84f56a => [rbp+0x6f]=entry+0x10 = rdx
  home (stored @84f55b). => 84f550_arg2+8. Sole caller 869530
  @0x140869696: rdx=rdi; rdi=rdx @0x140869572 is the ONLY rdi def
  before the site (session47 U2); 869530 sole caller game v48
  @0x14084d41a: rdx=r15 (v48 arg2). => game_v48_arg2+8.
- 86dd80 @0x14086de68: r8=r14; r14=r8 @0x14086dd9d (only def).
  Callers (session44 P8): 84f550 x4 — arg3 = rsi or [rbp+0x6f] =
  84f550_arg2 in all four (@84f8c1, @84fc53, @8501ac, @850282);
  855e20 @0x14085632b — r8=r14, r14 reloads from [rbp-0x78] whose
  ONLY store is @0x140855ebc =rdx (855e20 arg2; head r14=rdx
  @855eb9 agrees). => (84f550_arg2 / 855e20_arg2)+8.
- Net: every save task gates on its pusher's arg2/arg3 +8. The arg2
  objects are state-manager-supplied; tickmain_arg2 is the proven
  platform-shaped instance. Alias of sim/editor/menu/855e20 arg2 to
  tickmain_arg2 unproven (next step 2) — P-I15 stays scoped to the
  proven core pair + pseudo loader (section 1).

### Proposed fixes (updates only)
- P-I15 EXTENDED (proven): pseudo-tile streaming loads share
  tickmain_arg2+8 (section 1, paths a+b) with update fs_read/
  copy_tree and streaming saves. The gated region now covers three
  thread roles (update, streaming-save, streaming-pseudo) on one
  untimed ticket mutex. Options unchanged (shorten/split turns).
- P-I18 CONFIRMED statically (section 6): guard in
  mm_network_api_stop_and_wsacleanup 0x14023ea20 or in
  thread_object_join 0x14017ca90 (tid==0 -> return cleanly).
- Menu/autosave/777700 gates are per-state arg2+8 (sections 2/3/7);
  no change to P-I15 until aliasing (next step 2) is decided.

### Exact next step
1. Virtual_16 (+0x10 slot) dispatch: find callers of factory
   c_application.virtual_136 result (slot17 = byte +0x88 call sites
   in app manager) and the following slot2 call — its rdx/r8 setup
   names tickmain_arg2/arg3 owners and tests arg3 = game+0xce0f8
   (section 4 elimination). Patterns that FAILED here: call[mem+10]
   cluster scan, mov+call[reg+10] cluster scan, 8e08d0 phase blocks
   (app object, section 5), 8ef6f0.
2. State arg2 aliasing: app-manager call site for game virtual_48
   (slot6, +0x30) — rdx setup there vs virtual_16 rdx. If identical
   object, then via slot5 forwarding @84d514 all substate arg2s
   (sim/editor) alias tickmain_arg2 and P-I15 becomes global for
   state IO; menu arg2 needs its own dispatch check (virtual_176
   slot22 caller in app manager).
3. 855e20 callers (E8 census + rdx setup) — last 777700 owner hop;
   and slot20 (+0xa0) dispatch for sim virtual_160 (its arg3/r8
   source for the [r8+0x5c0] LTG producer queue, section 4).
4. Script inventory this session: worker-I/session{43,44,45,46,47,
   48,49}.py + _dump.txt (session45 needs the cont() guard re-run;
   final dump is the rerun).

## 2026-12-09 01:28 UTC
- What I looked at: thirteenth Worker-I session. RECOVERY NOTE: server restart
  interrupted the first session51.py run; the rerun completed (session51_dump.txt,
  DONE51, 278 lines) before the restart and was harvested here with sessions
  50 (660 lines), 52 (124), 53 (150). Executed the 01:22 "Exact next step" list:
  virtual_16 dispatch + factory-result callers, state arg2 aliasing, 855e20
  callers, sim slot20 / menu slot22 dispatch hunts. SYMBOLS-I.txt appended
  8 lines (state_manager_recreate_states, _maybe_recreate_states,
  state_manager_tick, _create_state_by_type, _create_state_a_0xb20,
  _create_state_b_0xa80, state_a_ctor_0xb20, state_manager_build_destroy_task);
  TYPES-I.h gained the state-manager layout block. TWO FAILED PATTERNS recorded:
  TD-name scan for '.?AVc_application' in .rdata found 0 hits (session51 A —
  method bug: TD names must be read at TD+0x10, see section 5), and the
  lea[reg+0x13d0]+store[+0x10] setter pattern for [mgr+0x10] found 0 candidates
  in 0x140890000-0x140900000 (session52 B).

### 1. Virtual_16 dispatch FOUND (01:22 next-step 1): 0x140897330, both state objects
- `state_manager_recreate_states` @0x140897330 (447B): rdi=mgr, rsi=app.
  Sequence: call [mgr vt+0x80](mgr, app) @0x140897413 -> new A; slot0-delete
  old [mgr+0x9a20] (edx=1) @0x140897430; store [9a20] @0x140897433; call
  [mgr vt+0x78](mgr, app) @0x140897443 -> new B; delete old [9a30]; store
  [9a30] @0x140897467; manager-subobject inits with rsi / rsi+8
  (0x1401dd2c0 @+0x5010, 0x1401b1b60 @+0x9150); then **slot+0x10 (virtual_16
  analog) on A with (rdx=rsi=app, r8=lea[rdi+8]=mgr+8) @0x140897497** and
  **on B with same args @0x1408974bf**; followed by `0x1401b1b60([obj+8],
  rsi+8)` on each (@0x1408974a9 and after @8974bf). Sole E8 caller:
  `state_manager_maybe_recreate_states` @0x14089c690 @0x14089c6bd
  (rcx=lea[rbx+0x13d0], rdx=rbx=app). Head also does GL context checks
  (global 0x140ced670; glViewport from [app+0x8f0/0x8f4] @0x1408973ab;
  swap-buffers string 0x140abfd70) — this runs on the main thread.
- A/B identities (manager vt slots, section 3): A=[9a20] is 0xb20 class
  (mgr slot16 @0x1408974f0, ctor 0x140897570, final vt 0x140b6c900);
  B=[9a30] is 0xa80 class (mgr slot15 @0x140897290, final vt 0x140b15180,
  slots [0x140898030, 0x14027d580, 0x14027d600, ret, ret, 0x14027dfd0]).
  NEITHER is the game state (0xce7c0). A/B are the manager's two persistent
  pair objects, recreated together (old ones slot0-deleted) whenever
  0x14089c690 decides via 0x1401bd750 (1305B, takes app + 3 dwords from
  WinMain app fields [rbp+0x1594/158c/1590]) that recreation is needed.
  89c690's sole caller is WinMain @0x14089c314 (rcx=lea[rbp-0x40] app,
  per-frame check in the main loop @0x14089c319 je-skip).

### 2. State manager tick decoded (8e08d0): v48 dispatches are on A/B, not game
- `state_manager_tick` @0x1408e08d0 (2494B; rsi=mgr, r14=app): switch on mode
  [mgr+0x9a50] 0..4. In every mode: app slot+8 then slot+0x10 on r14=app
  (@0x1408e0a18/0x1408e0a21 and repeats); slot+0x28 (v40) loops on A (case4,
  @0x1408e0a71) or B (cases 3/1/0-tail @0x1408e0ae1/0x1408e0d51/0x1408e0f21)
  with (rdx=app, r8=mgr+8), each iteration advancing the +0x9a54 deadline by
  0x10 (session-1 "counter loops" now fully attributed); slot+0x30 (v48)
  on B @0x1408e0b09 (case3) / @0x1408e0de9 (case1) / @0x1408e0f49 (case0
  tail) and on A @0x1408e0f95 (case4 tail), always (rdx=app, r8=mgr+8).
  Case0 also has the session-1 10 ms predicate spin on [A+...] then calls
  0x1408ef6f0. Factory path @0x1408e110f: if [mgr+0x10]!=0: r8d=type,
  [mgr+0x10]=0, byte [mgr+0x4eb4]=1, call [mgr vt+0x88] factory @0x1408e1134;
  slot0-delete old [mgr+0x9a28] @0x1408e1149-52; [9a28]=new @0x1408e1155;
  B slot+8 (app, mgr+8) @0x1408e116c; NEW 0xf0 'state_transition' queue
  ctor @0x1408e1193; old queue shutdown+free @0x1408e11aa/b7 AFTER (session-2
  order confirmed); alloc 0xd0 task vt 0x140afd820 fields [+0xb8]=app,
  [+0xc0]=mgr+8, [+0xc8]=[9a20]=A @0x1408e1237-1245; delete old [9a40];
  store [9a40]; push to NEW queue @0x1408e1271.
- FACTORY (mgr vt slot17 @0x1408978c0, datptr 0x140b18a08): type1=0xb20
  ctor 0x140897570 (=A class), type2=0xccbe0 ctor 0x140898450,
  type3=0xce7c0 ctor 0x140899650 (=GAME), type4=0x9628 ctor 0x140899b30,
  type5=0xb8080 ctor 0x140897a20, else 0. Head: `0x140277eb0(mgr+0x58, rdx)`
  + stamp `0x140836bd0(type)`. Game therefore lives at [mgr+0x9a28], and NO
  slot+0x10/+0x18/+0x30 call on [9a28] exists in 8e08d0 (full indirect-call
  census, session50 D). Game enter/init dispatch must be inside the two
  transition-task slot1s (section 4).
- Manager vt = 0x140b18980 (18 slots; COL 0x140bcbd40 sig=1). Slot15/16
  targets dumped (session52). TD name NOT yet read (readstr at TD+0 hurts:
  name at TD+0x10 — fix next session).

### 3. Arg2/arg3 aliasing (01:22 next-steps 2,5): app+mgr+8 for A/B; game pending
- Proven direct: A/B virtual_16-analog slot+0x10 receives (rdx=APP OBJECT,
  r8=mgr+8=app+0x13d8) @0x140897497/0x1408974bf; A/B v48 receives same pair
  in 8e08d0. App object = WinMain stack-embedded struct at [rbp-0x40]
  (platform-shaped: tickmain arg2 fields gate+8 / subobject+0x1a0 match
  platform ctor 0x1401bc440 exactly; hence gate = app+8).
- Game's own virtual_16 (0x14084b0d0) dispatch site is still UNPINNED:
  it is not in 8e08d0 and not in 897330 (those hit A/B). Prime suspect:
  transition-task slot1 bodies, whose task fields store exactly
  (+0xb8=app, +0xc0=mgr+8) — destroy task (vt 0x140b1e920, slot1
  0x1408ee9a0, built by 0x1408ef6f0 with [+0xc8]=[9a28]=game) and the
  0xafd820 task (slot1 unknown, [+0xc8]=A). If they forward (rdx=[+0xb8],
  r8=[+0xc0]) to game slot+0x10, then tickmain_arg2=app, arg3=mgr+8 for
  game too — strongly suggested, NOT proven.
- CORRECTION FLAGGED: session-12 §4 elimination "arg3 = game+0xce0f8"
  (from producer queue arg3+0x5c0 == game+0xce6b8) conflicts with the
  direct mgr+8 evidence IF game receives mgr+8. Resolution requires
  checking rsi survival in 0x140790850 producer cases (rsi=r9=arg4
  assumed; stack args [rsp+0x20]=lea[game+0xce5d0], [rsp+0x28]=
  lea[game+0xce600] @0x14086aa9c-aac7 are also visible at the stepper
  call). Recorded in TYPES-I.h errata; F-lane crossover. Threading
  impact of the discrepancy itself: none yet (gate identities used by
  P-I15 are the proven core pair + pseudo loader).
- Stepper 790850 call ctx re-verified (session51 F): 86a4c0 r9=rdi
  @0x14086aace, 86cfa0 r9=rbp @0x14086d09f — r9 = tickmain arg4 as before.

### 4. Transition tasks on the state_transition thread (threading consequence)
- r2 names the 0x140b1e920 task class `thread_task_state_destroy`
  (slot0 0x1408f2280: wait_not_queued 0x14017cf50 + free 0xd0 if edx&1 —
  standard task dtor, session53 A; slot1 0x1408ee9a0 NOT dumped: cont()
  returned None (chunk outside .pdata ranges) — dump raw next session).
- `state_manager_build_destroy_task` @0x1408ef6f0 (sole caller tick case0
  @0x1408e0e6b): B slot+8(app, mgr+8) @0x1408ef712, then builds the 0xd0
  destroy task with [+0xc8]=[9a28] (game), replacing [9a48]. Push tail not
  in first 50 insns — unverified.
- Threading note (new, qualifies session-3): if game v48/v24 dispatch is
  inside transition-task slot1s, those run on the state_transition QUEUE
  CONSUMER thread (fresh queue+thread per transition @0x1408e1193), not
  the main thread — while the main thread meanwhile JOINS the old queue's
  consumer @0x1408e11aa during the same transition block. Game enter
  (virtual_24, which joins the update thread via cd90) would then run on
  the transition thread, and main-thread join latency overlaps it. This
  REVISES session-3's "v48 = main thread" attribution for the TOP-LEVEL
  game state (substate ring dispatch inside game v48 @0x14084ddba remains
  main/update as established). Do not assert until slot1 bodies dumped.

### 5. 855e20 + slot20/slot22 hunts (01:22 next-steps 3,1 residuals)
- 855e20 E8 census: exactly 1 caller, 86a4c0 @0x14086ab6a, inside the
  stepper's ring loop over [game+0xce308] (cap ce310/count ce318):
  call( rcx=game, rdx=rsi=tickmain_arg2=APP (proven §3), r8=rdi=
  tickmain_arg4, r9=ring[i], [rsp+0x20]=r15 ) @0x14086ab58-6a. So the
  86dd80-via-855e20 save-task gate owner = APP+8 — the last 777700 hop
  CLOSED (855e20_arg2 = tickmain_arg2 = app). No new symbol (body
  identity beyond ring-item dispatch to 86dd80 still unpinned).
- Menu slot22 (+0xb0): binary-wide call[reg+0xb0] = 28 sites; ZERO have
  [reg+0x9a20]/[reg+0x9a30] in the preceding 10 insns (session51 E;
  printed hits are btCollisionWorld etc.). Negative result.
- Sim slot20 (+0xa0) dispatch: not re-hunted this session (the +0xb0
  negative suggests top-state slot20 dispatch is likewise inside
  transition-task slot1s or A/B slot bodies; those bodies are next).
- TD-name bug found: COL+0xc gives TD RVA, but name string is at
  TD+0x10 (readstr(td) returned pointer bytes). Manager/task/A/B TD
  names are one-line fixes next session.

### Proposed fixes (updates only)
- P-I15: gate = app+8 now directly evidenced for A/B + tickmain paths.
  Remaining alias question narrowed to transition-task forwarding
  (section 3). No option change.
- P-I19 (new, thread-attribution correction pending proof): top-level
  game enter/exit may run on the state_transition consumer thread, not
  main (section 4). If confirmed, session-3's P-I9(a) join analysis
  needs re-checking for the transition-thread joiner (cd90 from
  transition task, update thread may be mid-tick on a ce240 turn whose
  main-thread partner is blocked joining the OLD transition queue).
  Latent risk only; verify slot1 bodies before proposing anything.

### Exact next step
1. Dump transition-task slot1 bodies: destroy task slot1 @0x1408ee9a0
   (raw objdump range — no .pdata cont) and vt 0x140afd820 slot1 (read
   vt slots first). Look for calls [reg+0x10]/[reg+0x18]/[reg+0x30] with
   rcx derived from [task+0xc8] and (rdx=[task+0xb8], r8=[task+0xc0]).
   This decides game v16/v24 dispatch thread + P-I19.
2. TD names at TD+0x10 for manager vt 0x140b18980, task vts
   0x140b1e920/0x140afd820, A vt 0x140b6c900, B vt 0x140b15180
   (COLs known: mgr 0x140bcbd40, B 0x140be0a98, task 0x140bf0010).
3. [mgr+0x10] factory-type setters: session52 pattern (lea+0x13d0 in
   89xxxx-90xxxx) = 0 hits. Widen: stores [reg+0x10] where reg traced
   from a saved mgr pointer, or writes via app+0x13e0 absolute form.
4. 0x140790850 producer-case rsi survival: for 2-3 lea [rsi+0x340]
   sites, list rsi defs between case entry (table @0x140794460) and
   site. Decides the session-12 elimination discrepancy (section 3).
5. A/B slot bodies: A vt 0x140b6c900 slots; B slot1 0x14027d580 /
   slot2 0x14027d600 heads — what do the persistent pair objects do
   per tick (their slot+0x28 loops in 8e08d0 are the manager's frame
   work; threading-cadence relevant).

## 2026-12-09 01:26 UTC
- What I looked at: thirteenth Worker-I session (fresh r2 `aaa` pass this cycle
  + targeted Capstone scripts worker-I/session{50,51,52}.py; dumps 50/51/52 all
  complete). Goal: confirm the check-in spin lead in this session's r2, then
  execute 01:22 next-steps 1-3 (virtual_16 dispatch / arg2 aliasing / 855e20
  owner hop). No REA/Ghidra.

### 1. Lead CONFIRMED in r2 this session (spin still present)
- `time_ns_qpc` @ 0x140174d60 (216 B, 550 xrefs in r2): QPC+QPF init under TLS
  guard 0x140d06950 (init_once call 0x14095c818 @0x140174d87, QPF IAT
  0x140a972d8 @0x140174d9a cached to 0x140d1ee40 @0x140174da5, QPC IAT
  0x140a97078 @0x140174dbd), returns ns as double-scaled int64 (*1e9 const
  0x140bb4b70 @0x140174dfc).
- `time_ms_since_start` @ 0x140174e40 (134 B, 169 xrefs in r2): first-call
  base via magic 0x431bde82d7b634db (mul+shr 0x12) cached at 0x140cff628
  under TLS guard 0x140d1ee38; returns (uint32)((now_ns*magic>>18) - base).
  Matches prior naming (GOAL/SYMBOLS).
- `c_application_state_game::update_thread_task` (r2 name) /
  `method.c_application_state_game::update_thread.virtual_8` @ 0x1408496c0
  (272 B, XREFS 0 per r2 = virtual-only dispatch): start stamp esi=time_ms()
  @0x1408496d5; lock mutex at this+0xa0 (0x14095e8d0 @0x1408496f9) with CV
  wait loop on +0xf0/+0x98 generation (0x14095ec38 @0x140849729); unlock
  @0x140849739; call `game_state_tick_update_main` 0x14084cc80 @0x14084975f
  with (rcx=[this+0x88], rdx=[this+0x90], r8=[this+0x98], r9=r8+0x280);
  relock/increment [rbx+0x98] @0x140849780/wake CV 0x14095ebc4 @0x14084978a/
  unlock @0x140849793; then PURE SPIN: `0x1408497a1 call time_ms; 0x1408497a6
  sub eax,esi; 0x1408497a8 cmp eax,0x10; 0x1408497ab jb 0x1408497a1` — no
  Sleep/yield/SwitchToThread, mutex already released. Burns remainder of every
  16 ms window on the game update thread (P-I1 still open).

### 2. 855e20 owner hop CLOSED (01:22 next-step 3, first half)
- 0x140855e20 has exactly 1 E8 caller: 0x14086a4c0 @0x14086ab6a (session50).
  Call site: `mov qword ptr [rsp+0x20], r15; mov r9,[rax+rdx*8];
  mov r8,rdi; mov rdx,rsi; mov rcx,rbx; call 0x140855e20` @0x14086ab58-6a.
- rsi provenance in 86a4c0 (session52 D): only 3 rsi-writing insns before the
  site — @0x14086a77a `mov rsi,rax`, @0x14086a8c1 `mov rsi,[rax+rdx*8]`, and
  @0x14086aa98 `mov rsi,[rbp-0x68]` (the last def). 86a4c0 head saves arg2 as
  `mov [rbp-0x68],rdx` @0x14086a519 (r15=r8 arg3 @0x14086a512, rdi=r9 arg4
  @0x14086a50b, rbx=rcx game @0x14086a51d). No other write to [rbp-0x68]
  exists before 0x14086aa98 in the scanned window; rsi is reloaded from it at
  0x14086aa98 immediately before the 855e20 loop.
- Therefore 855e20 arg2 = 86a4c0 arg2 = tickmain arg2 (platform object,
  resolved 01:16 session as mm_platform_api). This closes the "last 777700
  owner hop" from 01:22: 86dd80's caller 855e20 passes r8 from [rbp-0x78]
  (=855e20 arg2 per 01:20 section 7) and 86dd80 also called 4x from 84f550
  with 84f550_arg2; combined with 84f550->game_v48_arg2 chain (01:20), the
  save-task gate chain is now: 855e20 path -> tickmain_arg2+8 (proven here),
  84f550 path -> game_v48_arg2+8 (still alias-pending to tickmain_arg2).
- P-I15 scope note: this strengthens the "pseudo/update/streaming-save via
  855e20" side to the same platform+8 gate as the core pair. The remaining
  unproven alias is game_v48_arg2 vs tickmain_arg2 (and sim/editor/menu/555e20
  already covered by 855e20 being sole caller in update stepper).

### 3. c_application virtual_136 / factory vtable located (01:22 next-step 1, partial)
- Factory 0x1408978c0 (`method.c_application.virtual_136`, .pdata
  0x1408978c0-0x140897a1f) is vtable slot 17 of vtable 0x140b18980
  (qword scan: only file offset for 0x1408978c0 is at VA 0x140b18a08 =
  vtable+0x88; slot0..17 = 0x14089cbc0,0x14089cb10,0x14089cad0,0x14089ca70,
  0x14089ca10,0x14089c9c0,0x14089c980,0x14089c920,0x14089c8c0,0x14089c850,
  0x14089c7e0,0x14089c790,0x14089c730,0x14089c6d0,0x14089c570,0x140897290,
  0x1408974f0,0x1408978c0). No direct qword reference to vtable base
  0x140b18980 found in file; linear .text LEA sweep (30s) found LEAs only to
  0x140b18910/0x140b188e8 (ASCII/string neighborhood), not 0x140b18980.
- Factory behavior (session50 dump): `rcx+=0x58; call 0x140277eb0;
  call 0x140836bd0(ebx); switch(ebx-1)` cases construct objects sized
  0xb20/0xccbe0/0xce7c0/0x9628/0xb8080 via 0x14095ccfc/0x1409b6adc+memset
  0x1409a0e90 then ctors 0x140897570/0x140898450/0x140899b30/0x140897a20;
  returns object ptr (or 0). No slot2 call after construction inside factory.
- 0x140897330 (r2 fcn.140897330, 447 B) is a window/app init helper (calls
  0x140096d80/0x14008e2b0, inits subsystems, sets up 0x1401be190 clear color,
  swaps buffers, then calls [appobj]+0x80/+0x78 to obtain two sub-objects,
  stores to [rdi+0x9a20]/[rdi+0x9a30], then calls slot +0x10 on each).
  Its sole E8 caller is 0x14089c690 @0x14089c6bd (session50), which is called
  once from 0x14089bf90 @0x14089c314 (session51 B) as part of WinMain/init
  flow (not the per-state virtual_16 dispatch).
- Negative for next-step 1: binary-wide scan of call [reg+0x88] sites (28
  total, session51 E) found no follow-up call [reg+0x10] in the app-manager
  dispatch shape; the +0x88 hits were mostly btIDebugDraw vtable calls
  (session52 C sample). Also call [reg+0xb0] (menu slot22) count 28 but none
  in obvious app-manager context (session51 E sample). The actual per-state
  dispatch that passes (app,platform,game,?) to virtual_16/slot2 remains
  unresolved; likely indirect through a non-obvious register/load pattern.

### Proposed fixes
- No new fixes this session. P-I1 (spin) reconfirmed; P-I15 strengthened by
  855e20->tickmain_arg2 proof.

### Exact next step
1. Find the real virtual_16 (+0x10 on game-state vtable 0x140b104a0) dispatch:
   scan for code that loads 0x140b104a0 into a stack/global (ctor/store) then
   follow uses, or scan for `call qword ptr [r*+0x10]` where the same object
   was just constructed by factory case returning 0xce7c0 (ctor 0x140899650).
   Also try `grep -obUaP`/byte-pattern for LEA of 0x140b104a0 (RIP-relative) in
   .text by manual encoding scan (session52 missed because it only looked for
   specific target set).
2. Resolve game_v48_arg2 vs tickmain_arg2 alias: find game virtual_48 caller
   in app-manager (slot6 +0x30 on game vt 0x140b104a0 is 0x14084d380) by
   locating indirect calls through slot6 near state-manager code; compare rdx
   source to virtual_16 rdx source.
3. 5ebd20 @0x1405ec072 passes rdx=[rbp+8] (tickmain arg2 proven 01:20 path b)
   but also confirm 86a4c0 call @0x14086af7c passes rdx=rsi=tickmain_arg2 in
   same func (already visible in session52 D context around aa80-ab80: rsi was
   reloaded from [rbp-0x68] at aa98; verify rsi unchanged to af7c) to fully
   close pseudo-loader gate = platform+8 on all traced paths.
4. Revisit menu virtual_176 (slot22 0xb0) dispatch in 8e08d0/89bf90 flow: 8e08d0
   calls appobj slots 0x20/0x28/0x30/0x8/0x10 in phase loop but not 0xb0; find
   who calls slot 0xb0 on the menu state object.

## 2026-12-09 02:12 UTC
- What I looked at: fifteenth Worker-I session. Executed 01:28/02:08 next-step items 1 and 3 (virtual_24 caller/deadness for update-thread lifecycle; 0x140790850 producer-case rsi survival). Method: objdump ranges + pefile E8/LEA scans over stormworks64.exe (no r2 re-run, no Ghidra/REA). Scratch: worker-I/scan_ring.py, scan4.py, scan5.py (E8/LEA censuses). No new SYMBOLS-I lines this session (no new confident names); TYPES-I.h unchanged.

### Update-thread lifecycle on game exit: virtual_24 is not the stopper (P-I19 downgraded)
- Game destructor `c_application_state_game::~` @0x14089b260 -> body @0x14089b2c0 (dumped 0x14089b260-0x14089b520): tears down ce6b8/ce600/ce5d0/ce5a0/ce4b8/ce3e8/ce3c0/etc. and frees owned objects, but contains NO access to game+0xce1a0 (mm_thread_object embed) and NO call to mm_thread_object_stop_and_join 0x14017cd90. So the destructor does not stop the update thread.
- The update thread IS stopped on transition via the ring-dispatch stop wrapper: ring dispatch 0x14084e2b0 (called every frame from game virtual_48 @0x14084ddba) calls stop_wrapper 0x14084df30 @0x14084e300 when current state == [mgr+0xce190] (game object) && [mgr+0x331]!=0; stop_wrapper sets rcx=mgr+0xce1a0 and calls mm_thread_object_stop_and_join 0x14017cd90 @0x14084df53, then [mgr+0x331]=0. So on any state transition away from game, the update thread is joined before the destructor runs.
- mm_thread_object_stop_and_join 0x14017cd90 has exactly 3 E8 callers (pefile scan): 0x14023ea34 (network, WSA-gated), 0x14084c885 (game virtual_24, gated [game+0x331]), 0x14084df53 (ring stop wrapper, gated as above). No other path reaches it.
- game virtual_24 0x14084c850 (game slot 3) is effectively unreachable in normal play: its vtable 0x140b104a0 is stored only in game ctor 0x140899650 (single LEA to that constant in the whole .text, @0x14089967c); there is no direct qword reference to the vtable or to slot3 anywhere in .text/.rdata; state-manager recreate/tick paths load [mgr+0x9a28] (game) and call only slot0 (destructor) on it (@0x14089cdee, @0x1408e113d); the only slot-3 dispatch on a mgr child in the recreate flow is @0x14089ce1c on B/c_application_transition, whose slot3 is the shared `ret` 0x14008fce0 (no-op). Therefore game virtual_24 does not fire in normal play, and its cd90 call is dead for lifecycle purposes.
- Conclusion: update-thread stop on game exit is handled by the ring-dispatch stop wrapper on transition, not by virtual_24. P-I19 (latent join stall on transition thread) is downgraded to info-only: the join path that would have to race a transition-thread dispatch never occurs in this build because virtual_24 is not dispatched. P-I1 (the 16 ms spin) is unaffected — it lives in the update thread's own slot1 0x1408496c0, started by virtual_16 on the transition thread.

### 0x140790850 producer-case rsi survival: NOT always entry arg4 (corrects session-12 elimination)
- Function 0x140790850 (GTL dispatcher, runs on update thread via 86a4c0/86cfa0 loops) has 16 `lea [rsi+0x340]` sites feeding logic_push 0x140236ed0.
- rsi is set to entry r9 (tickmain arg4) at 0x1407908bb, but in the case block at 0x1407910dd (type ~48/49/57 paths) rsi is REDEFINED to `[rax+0xc0]` at 0x1407910e9, where rax = `[rbp-0x68]` returned by a lookup call 0x1401a4010 @0x1407910d8 (out-param via r9=lea [rbp-0x68]). The pushes at 0x140791438, 0x1407914e7, 0x14079157a therefore use a runtime-looked-up object's +0xc0 +0x340, NOT the static arg4+0x340.
- The push at 0x1407909b4 (before the redefinition) still uses entry r9=arg4.
- Consequence: session-12's elimination claim "producer queue = arg3+0x5c0 == game+0xce6b8" holds only for the entry-case push; the type48/49/57 producers push to a data-dependent queue whose base is a runtime lookup result. Missing-type reachability for those cases cannot be resolved by offset arithmetic alone. Threading impact: those pushes may target a different (possibly per-case) gate object than the proven core pair; they do not extend P-I15's shared-gate claim.

### Proposed fixes (updates only)
- P-I19 DOWNGRADED to info-only (see above): no join race occurs because virtual_24 is not dispatched; no code change. If a future build ever dispatches virtual_24 on the transition thread, re-open.
- P-I15 unchanged: scope remains the proven core pair (update fs_read/copy_tree + streaming saves + pseudo loader on tickmain_arg2+8). The type48/49/57 GTL pushes are data-dependent and unproven to share that gate.
- P-I1/P-I16/P-I18 unchanged.

### Exact next step
1. (From 02:08) [mgr+0x10] factory-type setters: widen the store scan (stores [reg+0x10] where reg traced from a saved mgr pointer, or app+0x13e0 absolute form) — still 0 hits in 0x14089xxxx-0x14090xxxx. May be unnecessary if P-I19 is moot; decide whether to close or drop.
2. (From 02:08) A/B slot bodies: A (splash) vt 0x140b6c900 slots; B (transition) slot1 0x14027d580 / slot2 0x14027d600 heads — what the persistent pair does per tick (their slot+0x28 loops in 8e08d0 are the manager's frame work; threading-cadence relevant). Low priority unless tick hitches correlate.
3. Confirm the type48/49/57 lookup base identity: dump the 0x1401a4010 callee and its caller setup in 0x140790850 (what object is searched, and where [rbp-0x68] points) to decide whether those pushes can ever hit the core gate. Optional.
4. P-I1 remains the primary actionable finding; if no further high-value items, next sessions can shift to corroborating P-I1 spin in r2 (already done) and writing up the Sleep(remaining) patch pseudocode already in P-I1.

## 2026-12-09 14:40 UTC
- What I looked at: sixteenth Worker-I session. Executed the open 01:28/02:08
  "Exact next step" items 1, 2, 4, 5: transition-task slot1 forwarders (now
  proven by raw dump), TD+0x10 names for manager/A/B/tasks, 790850 producer-case
  rsi survival (resolved — prior session-15 conclusion narrowed), A/B slot
  cadence sweeps, [mgr+0x9a50] mode stores, and the lookup object base
  0x1401a4010. Method: Capstone/pefile scripts worker-I/session{54,55,56}.py +
  dumps (session54 471 lines, session55 220, session56 382). SYMBOLS-I.txt
  appended 7 lines (incl. 2 extensions of the session-14 forwarder lines);
  TYPES-I.h gained the state-transition/A-B block.

### 1. Transition-task forwarders PROVEN: game enter/exit run on state_transition thread
- `thread_task_state_create_run` @0x1408ee9a0 (no .pdata, raw dump session54 B):
  `mov r9,[rcx+0xc8]; test r9,r9; je ret; mov r8,[rcx+0xc0]; mov rdx,[rcx+0xb8];
  mov rcx,r9; mov rax,[r9]; jmp [rax+0x10]` — tail-jmps [task+0xc8]->vtable+0x10
  (slot 2 = virtual_16) with (rdx=[task+0xb8]=app, r8=[task+0xc0]=mgr+8).
  `thread_task_state_destroy_run` @0x1408ee970 is identical with `jmp [rax+0x18]`
  (slot 3 = virtual_24). Earlier session-14 SYMBOLS lines said "call" — corrected
  here (tail-jmp, same threading conclusion). Shared slot0 @0x1408f2280:
  wait_not_queued + free(0xd0) — standard task dtor.
- Builder `state_manager_build_state_create_task` @0x1408ef6f0 (253 B, full dump
  session54 C): B slot+8(app, mgr+8) @0x1408ef712; alloc 0xd0 task (interim vt
  0x140b6d360 @0x1408ef73d, final vt 0x140b1e920 thread_task_state_create
  @0x1408ef78d-794 — note: this is the BUILDER for the create task, despite the
  01:22 "build_destroy" misnomer in earlier entries); [+0xb8]=app
  @0x1408ef797, [+0xc0]=mgr+8 @0x1408ef79e, [+0xc8]=[mgr+0x9a28] (factory-created
  state = game for type3) @0x1408ef7a5; slot0-delete (edx=1) old [mgr+0x9a48]
  @0x1408ef7ac-c0; store [9a48]=new @0x1408ef7c2; thread_task_queue_push
  0x14017d580(rcx=[mgr+0x9a38] state_transition queue, rdx=task) @0x1408ef7d3;
  [mgr+0x9a50]=2 @0x1408ef7d8. Sole caller: tick case0 @0x1408e0e6b.
- TD names at TD+0x10 (session54 A, COL sig=1 everywhere): mgr vt 0x140b18980 =
  c_application (COL 0x140bcbd40); A vt 0x140b6c900 =
  c_application_state_splash_screen (COL 0x140bcff80); B vt 0x140b15180 =
  c_application_transition (COL 0x140be0a98); create task vt 0x140b1e920 =
  thread_task_state_create (COL 0x140bf0010); destroy task vt 0x140afd820 =
  thread_task_state_destroy (COL 0x140bcd748). Interim bases: splash interim
  0x140afefd8 = mm_application_state<c_application_data>; B base 0x140b00550 =
  mm_application_state_transition<c_application_data>.
- Thread verdict (resolves the session-13 P-I19 hypothesis): game virtual_16
  (enter, starts the update thread) AND game virtual_24 (exit, joins it via
  cd90) both run on the state_transition QUEUE CONSUMER thread — a fresh
  thread per transition (queue ctor @0x1408e1193 before the push @0x1408ef7d3).
  The 02:12 session's downgrade ("virtual_24 effectively unreachable") is
  superseded: it IS dispatched, once per transition, from destroy-task slot1.
  The P-I9(a)/P-I19 join analysis therefore stands as: update thread CAN be
  mid-tick on a ce240 turn when the transition thread issues cd90 — but
  ce240 is balanced by v48-finish before ring_dispatch on the main thread
  (session 4), and cd90's wait is bounded by tick+spin (~16 ms + tick body),
  so latent-risk (not hang) remains the correct rating. No new fix proposed.

### 2. Mode enum [mgr+0x9a50] stores + [mgr+0x10] setter negative
- Stores (session55 E, binary-wide in 0x1408e0000-0x140900000): exactly 3 —
  =2 in 8ef6f0 @0x1408ef7d8 (after create-task push), =4 in tick @0x1408e0c58
  (after A slot+8 call), =3 in tick @0x1408e0d1c (after [9a28]/[9a20] swaps).
- [mgr+0x10] factory-type setter: still 0 hits. Sessions 52/54 (lea+0x13d0
  pattern) and session56 B (`mov [reg+0x10], imm 1..9` imm8 scan over
  0x14089xxxx-0x14091xxxx) both empty — the setter uses a register value or
  lives outside the window. Left open (low priority: the factory itself
  @0x1408978c0 is fully mapped).

### 3. GTL lookup + rsi survival RESOLVED (corrects session-15 reading)
- Lookup `spatial_query_nearest_to_ray` @0x1401a4010 (403 B, session55 D):
  rcx arg1 = [r15]+0x64d0 in the dispatcher (@0x1407910b2 `mov rcx,[r15]; add
  rcx,0x64d0`; r15 = 790850 arg1 = game). It runs a btCollisionWorld closest-hit
  query via [[rcx+0x20] vtable+0x38] @0x1401a4142 and stores `[hit+0x1f8]` to
  *r9-out @0x1401a4160-167. So the "runtime-looked-up object's +0xc0 queue root"
  (@0x1407910e9 `mov rsi,[rax+0xc0]` with rax=[rbp-0x68]=hit+0x1f8) is the hit
  object's per-object queue — a data-dependent root, confirmed.
- rsi census in 790850 (session56 A): rsi defs (mov/lea rsi,..) = exactly 4:
  entry @0x1407908bb (rsi=r9=arg4), lookup @0x1407910e9, @0x140793a89 and
  @0x140793bc2 (both AFTER every push site). All 16 lea[rsi+0x340] sites were
  checked: ZERO have an rsi def between their jump-table case entry and the
  site — so every push carries the ENTRY value (arg4) EXCEPT where CFG flows
  through the lookup block @0x1407910e9. Case map (table @0x140794460): type48
  entry @0x140791405 is BELOW the lookup block and its push @0x140791438
  precedes any flow through it (case-local check: no lookup-def in
  [791405,791438)) → entry value. Types 49 (@0x1407915bd) / 50 (@0x140791d65)
  push blocks sit downstream of the lookup block (their case bodies fall
  through/merge from the type48 region that feeds @0x1407910dd) — those two
  remain lookup-fed candidates. CORRECTION to session-15 (§"rsi survival —
  NOT always entry arg4"): that reading assumed fallthrough from case 48 into
  the lookup block at 0x1407910e9; the block is reached from a different case
  path (the @0x1407910b2 query setup), and type48/type61/type37 pushes are
  entry-valued. Net: 14 of 16 pushes are provably arg4+0x340; at most the
  type49/50 pushes are data-dependent. Threading impact: unchanged (P-I15
  core-gate scope unaffected either way).

### 4. A/B persistent-object cadence: no sync primitives (negative sweeps)
- Sweeps (session55 B) for Sleep/time_ms/time_ns/queue_push/thread_object_start/
  wait targets across A slots [1,2,3,5,7] and B slots [1,2]: ZERO hits except
  B slot2's two time_ms stamps (@0x14027d636 -> [this+0x5bc], @0x14027def5).
  A slot1 @0x140839af0 (38 B): profiler arm via app+0x1a0 (0x1401ac7e0/1aca10).
  B slot1 @0x14027d580 (122 B): same app+0x1a0 subobject, arg=1 then 0 at
  0x14027d58d; builds 'render' string @0x140b52778 into rbx (app+0x1a0) then
  0x1401ac8c0(rbx, &str, 0). B slot2 @0x14027d600 (2501 B): graphics-layout init
  (atlas_circle_icon.xml string @0x140b52618, [this+0x5b8]=-1, [this+0x5bc]=now).
  A slot3 @0x14083a110: ring drain at this+0xaa8 (cap +0xab0) via 0x1408d7ef0.
  Conclusion: A/B do no waiting/blocking in their slot bodies; their per-frame
  cadence is entirely the state_manager_tick slot+0x28 loops on the main
  thread. No new spin/wait candidates.

### Proposed fixes (updates only)
- P-I19 REVISED (was info-only after session-15 downgrade): virtual_24 IS
  dispatched per transition on the state_transition thread (§1). The latent
  join risk stands as rated in session 4 (balanced ce240 + bounded
  tick+spin wait); optional hardening (ocean-style signal-before-join in
  cd90 callers on the game object) remains theoretical. No change proposed.
- No other fix changes. P-I1/P-I15/P-I16/P-I18 unchanged.

### Exact next step
1. [mgr+0x10] factory-type setter: try register-valued stores
   (`mov [reg+0x10], rXX` where reg traces to a saved mgr pointer) or app+0x13e0
   absolute addressing. Low priority — may drop if a session finds nothing new.
2. Type49/50 CFG: prove/disprove that their case bodies flow through the
   @0x1407910e9 lookup block (CFG walk on 790850 cases 49/50 entries
   @0x1407915bd/@0x140791d65). Optional, F-lane crossover.
3. The threading map is now essentially complete: 10 gameplay threads
   (main + 6 queues + network + ocean_wave + update), all lifecycle paths
   (queue ctor/shutdown, thread-object start/stop, ticket gates, fs gate
   aliasing) pinned. Remaining high-value work is corroboration of P-I1
   (the 16 ms spin) and any new perf angle from other workers' findings
   (e.g. A/B tick hitches) rather than census completion.
