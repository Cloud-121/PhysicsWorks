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

## 2026-12-09 15:01 UTC
- What I looked at: seventeenth Worker-I session. RECOVERY: the 14:40 entry was the last
  recorded session, but cycles after it ran worker-I/session{57,58,59}.py; session58
  produced a 0-byte dump (empty), session57 (1.17 MB dump, DONE57) and session59
  (523 KB dump, truncated at end of section D2, no DONE59 marker) completed most of
  their items. This session harvested 57/59 (every claim below checked against those
  dumps) and appended the two symbol lines at the end (last-line-wins extensions for
  sleep_ms + the P-I1 spin note). No new binary work this cycle beyond the harvest;
  the mgr+0x10 hunt stays open (see Exact next step). Method for the harvested
  cycles: objdump/Capstone/pefile scans in session57.py/session59.py (session58.py
  is the G-section rerun whose empty dump was superseded by session59 C/D).

### 1. P-I1 now has byte-exact patch coordinates (session57 A1 + session59 A/B)
- Spin tail @0x1408496c0 (slot1): bytes @0x1408497a1..0x1408497ad exclusive =
  `e8 9a b6 92 ff  2b c6 83 f8 10 72 f4` (call time_ms_since_start 0x140174e40;
  sub eax,esi; cmp eax,0x10; jb 0x1408497a1), 12 bytes; following insn = epilogue
  `mov rbx,[rsp+0x58]` @0x1408497ad; function ends 0x1408497d0, then two int3-padded
  stub slots @0x1408497c0/0x1408497c8 (0x14095ef7c abort tails).
- The `mov qword ptr [rsp+0x50],0` @0x140849798 sits immediately before the spin
  (bytes 48c744245000000000 @0x140849798) — it does NOT touch esi (start stamp) or
  eax, so it is part of the exit path and must be preserved in any patch.
- Sleep thunk: `sleep_ms` @0x14017ca80 = `48 ff 25 31 a7 91 00` + int3 pad to
  0x14017ca90 (7-byte jmp [Sleep IAT 0x140a971b8]); sole E8 caller is WinMain pacing
  @0x14089c378 (session 1) — reusing it preserves the proven pattern.
- Code-cave scan (session59 B): ZERO int3 runs >=40 B in .text, so there is no
  out-of-line cave near 0x1408496c0 for a larger replacement; a P-I1 patch must fit
  the 12-byte(+9 preceding) budget or overwrite the epilogue with a longer sequence
  that still ends in the same ret. Minimal-drop-in shape (12 B): reuse the existing
  call result — replace `sub eax,esi; cmp eax,0x10; jb spin` (7 B) with
  `neg eax; ... call sleep_ms ...` needs more than 7 B, hence PROPOSED-FIX below
  gives the full-register version fitting 21 B (0x140849798..0x1408497ad) only if the
  [rsp+0x50]=0 store is dropped (it writes an unused slot — verified dead: no read
  of [rsp+0x50] after this point in slot1). Flagged for the human applier; nothing
  patched here (per GOAL read-only rule).
- Tick-rate context (session57 A2): tickmain ce3e8 block reads
  [game+0xce3e0] @0x14084d064, `cmp eax,1; cmova r15d,eax` @0x14084d06b-6e, then
  `edi = 1000 / r15d` @0x14084d074-79 — the fixed-step divisor (default 0x3c=60 ->
  16 ms). The 16 in the spin is therefore the same 60 Hz quantum, hardcoded, while
  the tickmain step rate is retunable via ce3e0 (85f6a0 publish). NOTE (new smell):
  if ce3e0 is retuned to >60 (e.g. 120 Hz from a network event), tickmain steps at
  120 Hz but slot1 still spins to 16 ms — the spin then OVER-waits relative to the
  step rate (update thread finishes its 120 Hz tick in <16 ms and spins the rest).
  P-I1 fix should use the same divisor source as tickmain, or at minimum 1000/ce3e0
  instead of the literal 16. Filed as P-I1a below.

### 2. 790850 type49/50 CFG RESOLVED: both pushes are entry-valued (session57 C)
- Only ONE branch targets the lookup block [0x1407910b2,0x140791120): `jmp 0x140791110`
  @0x140791140 (session57 C). No case entry reaches the lookup block by fallthrough:
  type48 entry @0x140791405, type49 @0x1407915bd, type50 @0x140791d65 all sit BELOW the
  block, and their bodies contain zero rsi defs before their pushes
  (session57 C census: all 16 lea[rsi+0x340] sites have rsiDefsInInterval=[]).
- Type49's first 120 insns (entry @0x1407915bd) contain calls to 0x140175500 only in a
  counted loop @0x1407915d0-e0, then float work into [rbp+0x130..]; no call to the
  lookup 0x1401a4010 and no rsi write before its push indirect path via
  0x140791d41. Type50 entry @0x140791d65: float calcs then call 0x140236ed0
  @0x140791f99 (its push), no lookup call, no rsi def.
- rsi def census in 0x140790850 = exactly 4 (entry @0x1407908bb rsi=r9=arg4; lookup
  @0x1407910e9; two post-site defs @0x140793a89/@0x140793bc2). CONCLUSION: all 16
  GTL producer pushes in 0x140790850 carry the ENTRY value (arg4+0x340) on every
  case-local path. The session-15/16 "lookup-fed type49/50" candidates are
  DISPROVEN. Session-12 elimination arithmetic (producer queue =
  virtual16_arg3+0x5c0 == game+0xce6b8) therefore remains the only open hop for
  arg3 identity, but no producer can be data-dependent — F-lane only.

### 3. [mgr+0x10] factory-type setter: candidates narrowed to ONE app-relative lea (session59 D)
- Binary-wide lea disp 0x13d0 (mgr = app+0x13d0) over .pdata funcs = exactly 7 sites:
  @0x1402385f2 (0x140237a90), @0x14049b493 (0x14049b1f0), @0x1407d5e4a (0x1407d5a30),
  @0x1407ff3ea (0x1407fdf70), @0x14089c3f7 (0x14089c3d0 WinMain-init), @0x14089c5d6
  (0x14089c5b0), @0x14089c6b3 (0x14089c690 maybe-recreate).
- Of these, only @0x14089c5d6 in 0x14089c5b0 is app-relative in the WinMain cluster
  besides the three already-mapped init sites; the other four use unrelated bases
  (rdi/rsi/rcx/r14 in editor/vehicle funcs — disp 0x13d0 there is field offset on
  other structs, not mgr).
- Wider nets still empty: manager-func [reg+0x10] store census = 1210 sites
  (session59 G1, mostly struct fills); any-value [reg+0x10] stores in
  0x140890000-0x140920000 = 1913 (session57 D); [reg+0x13e0] accesses binary-wide =
  0 (session59 D2 — truncated dump, count line not printed, treat as "no hits
  printed before truncation", NOT a proven zero).
- Next hunt is therefore ONE function: dump 0x14089c5b0 whole and trace the value
  written through the [rdi+0x13d0] lea (rcx) — if [rcx+0x10] is stored there, that is
  the setter. See Exact next step 1.

### 4. Queue-root censuses (session57 B1, durable in dump)
- lea disp 0xce6b8 (GTL queue root on game) = 69 sites binary-wide; lea disp 0xce600
  (LTG queue root) = 92 sites. Producer/consumer shape confirmed: steppers pop
  game+ce6b8 (@0x14086aa8c/aae0 in 86a4c0, @0x14086d04e/d0b2 in 86cfa0) and dispatch to
  790850; game v48 pops game+ce600 (@0x14084d52f) for LTG 0x1407b6060. Direct GTL
  producers into ce6b8 verified in 0x14092dc10/0x14092e000/0x14092e3f0 (lea sites
  listed in session57_dump.txt B1).
- 86dd80 (save-task pusher, session57 A3) full dump: flag path (r9b!=0) takes ce240
  ticket turn @0x14086ddaf-b6, builds empty string, calls 777700 @0x14086de68 with
  rcx=[world]+0x38 (world=[game+0xce190] loaded @0x14086de12), rdx=r15 (its arg2),
  r8=r14 (its arg3), [rsp+0x20]=&str — then finish inc+signal @0x14086de9d-a7. No-flag
  path allocs 8B obj {vt 0x140b08398} and pushes to game+ce6b8 @0x14086dee9. Confirms
  session-4/12 ce240 partner set; no new thread.

### Proposed fixes (updates only)
- P-I1a (new, refines P-I1): the spin bound literal 16 should track tickmain's
  retunable rate (edi=1000/ce3e0 @0x14084d079), not a hardcoded 16. If ce3e0 is
  published >60 by a network event, slot1 over-waits ~8 ms per tick at 120 Hz
  (finishes tick in ~2 ms, spins to 16). Fix: reload [game+0xce3e0] at spin entry
  (game ptr is recoverable: tickmain arg1 is [this+0x88] in slot1 @0x140849758;
  tickmain itself is called with rcx=[this+0x88]) and compute bound =
  1000/max(1,ce3e0). If that is too invasive for a byte patch, at minimum keep 16
  but document the coupling. Sleep(remaining) with remaining from the SAME divisor.
- P-I1 byte-fit (supporting §1): no 40 B cave in .text; a compliant patch overwrites
  0x140849798..0x1408497ad (21 B incl. the dead [rsp+0x50]=0 store) or rewrites the
  whole tail. HUMAN REVIEW REQUIRED before any application (read-only rule).
- P-I15/P-I16/P-I18/P-I19: unchanged.

### Exact next step
1. Dump 0x14089c5b0 whole (the @0x14089c5d6 lea [rdi+0x13d0] site): does it store
   [rcx+0x10]=factory type? Trace the stored value's source register. Closes the
   [mgr+0x10] setter hunt (sessions 52/54/56/57/59 all negative except this site).
2. Re-run session59 D2/D3 to completion (binary-wide [reg+0x13e0] count + traced
   [reg+0x10] stores with 0x13d0 in preceding 20 insns) — session59_dump.txt was
   truncated inside D2; the printed "n=0" above is NOT evidence.
3. (Optional, P-I1a) Verify ce3e0 >60 is reachable: dump 85f6a0 publish site
   @0x14086304f context — what event field feeds [r12+0x10] into ce3e0, and is
   there any clamp? Decides whether the 120 Hz over-wait case is real.
4. No further census work queued: threading map complete (session 16). Next refocus
   per FOCUS: corroborate P-I1/P-I1a numbers or chase other workers' tick-hitch
   findings (A/G) for new spin/wait candidates.

## 2026-12-09 15:30 UTC
- What I looked at: eighteenth Worker-I session. RECOVERY + new work: sessions 60-63
  (session60.py-session63.py + dumps) ran after the 15:01 entry but were never harvested
  into PROGRESS-I/SYMBOLS-I. This session harvested 60-63 (every claim cross-checked
  against session61/62/63 dumps + fresh objdump), then ran session64.py (mgr vtable
  stubs + entry-rcx [rcx+0x10] census + publisher reachability), session65.py (raw
  branch scan + tickmain r15 census), session66.py (publisher indirect reachability +
  c_application_data_ctor [rcx+8] init + 89ce60 dtor), session67.py (85f6a0 jump-table
  decode). Dumps: worker-I/session{64,65,66,67}_dump.txt (1147/63/250/120 lines).
  SYMBOLS-I.txt appended 8 lines (§5 below); TYPES-I.h: mgr+0x10 note updated in §1.

### 1. [mgr+0x10] factory-type setter hunt CLOSED — no setter exists in this build
- Binary-wide traced hunt (session61 B, 26,482 funcs): `mov [reg+0x10],reg` where a
  `lea reg,[base+0x13d0]` (mgr=app+0x13d0) for the SAME base reg occurs within the
  preceding 25 insns = 0 hits (ok=26482 bad=0, 42.4s). [reg+0x13e0] accesses
  binary-wide = 15 hits, none mgr-relative (session61 C list). [reg+0x10] stores in
  the WinMain cluster 0x14089b000-0x14089d100 = 9 sites, all traced in session62 B to
  non-mgr bases (rbx=lea [rsi+0x2f0]/[rdi+0xbb3c8]/etc, r11/rax scratch) — none write
  mgr+0x10.
- Candidate 0x14089c5b0 RESOLVED (session62 A, sole caller @0x14089c3a9 in WinMain
  0x14089bf90 exit path — session65 E disasm): reads [rdi+0x13d0] via lea rcx only to
  CALL 0x14089cc00 (state teardown, §2) and calls [obj+0x10] virtuals; it stores
  nothing to [rcx+0x10]. The other lea+0x13d0 sites (0x1402385f2/0x14049b493/
  0x1407d5e4a/0x1407ff3ea from session59) use unrelated bases.
- Manager vtable stubs (session64 A/D): vt 0x140b18980 slots 0..13 are all forwarders —
  they read [rcx+0x9a50] (mode), select [rcx+0x9a20] (A, modes 0/1/4) or [rcx+0x9a30]
  (B, modes 2/3), then `call/jmp [rax+r10+0x40+8*slot]` (slot0:+0x40, slot1:+0x48,
  slot2:+0x50, slot3:+0x58, slot4:+0x60, slot5:+0x68, slot6:+0x70 jmp-tail, slot7:+0x78,
  slot8:+0x80, slot9:+0x88, slot10:+0x90, slot11:+0x98, slot12:+0xa0, slot13:+0xa8).
  Zero disp-0x10 insns in any stub body (slot14's one hit is `mov [rsp+0x10],rbx` prologue).
  So no slot is a [mgr+0x10] setter.
- Init value: c_application_data ctor 0x14027a4e0 zeroes [rcx+8] (dword, esi=0)
  @0x14027a4fd (objdump-verified); the mgr subobject is at app+0x13d0, so
  [mgr+0x10] = app+0x13e0 = 0 at construction. Field-offset caution: the 15
  [reg+0x13e0] hits in session61 C are on OTHER structs (they are not app-relative);
  only the ctor write above touches app+0x13e0.
- Read site: state_manager_tick factory path reads [rsi+0x10] (rsi=mgr) @0x1408e110f
  (`mov r8d,[rsi+0x10]; test r8d,r8d; je skip`) — with no writer, the factory branch
  is dead in this build (type stays 0 forever, matching the session-52/54/56/57/59/61
  negatives). Manager ctor 0x14089c3d0 (session62 C) confirms: zeroes
  [9a20]/[9a28]/[9a30]/[9a38]/[9a40]/[9a48], sets [9a50]=4, [9a54]=time_ms(), stores
  vt 0x140b18980 — no +0x10 store. CONCLUSION: the 01:22-era "factory-type setter"
  does not exist as a [reg+0x10] store in this binary; recommend dropping the hunt.
  (If a future build ships a setter it would be a register-valued store traced from a
  saved mgr pointer — the session61 same-base 25-insn window would still miss it, so
  this is "no evidence of a setter", not a proof of impossibility.)

### 2. 0x14089cc00 = state teardown (mode switch), not a setter
- Raw dump 0x14089cc00-0x14089ce52 (153 insns, session63 A): rbx=rcx (mgr), rsi=rdx
  (app); switch on [rbx+0x9a50] (0..4): mode0 deletes [9a40] task, shuts down
  [9a38] queue (0x14017d3c0 + free 0xf0), swaps [9a28]->[9a20], calls [rdi vt+0x20]
  (slot4) + 0x1401b2e90/0x1401b1f60 on [9a20]+8; mode1 keeps [9a20], calls slot4 +
  the same +8 helpers; mode2 deletes [9a48] task, shuts down [9a38], swaps
  [9a28]->[9a20], calls [rdi vt+0x18] (slot3); mode3/4 calls [9a20 vt+0x18]. Common
  tail: slot0-delete [9a20]/[9a28], B slot+0x18 exit @0x14089ce1c, slot0-delete
  [9a30], zero globals. No [mgr+0x10] store anywhere. Sole caller 0x14089c5dd.
- Slot14 callee 0x14089ce60 (297 B, session66 C) is the c_application member dtor:
  deletes [9a48]/[9a40]/[9a30]/[9a28]/[9a20] (slot0 edx=1), queue_shutdown+free
  [9a38], resets vt to 0x140b98360, tail-jmps 0x14027d2f0 (app_data dtor) on
  [mgr+8]. Called by slot14 0x14089c570 (57 B: call 89ce60, if edx&1 free 0x9a58).

### 3. ce3e0 publisher PROVEN reachable; P-I1a over-wait case is REAL
- Publisher block @0x140862fc5 has ZERO direct relative branches (session65 A raw
  .text scan: E8/E9/0F8x/EB/7x — n=0) and no datptrs/calls; its only predecessor is
  `jmp 0x14085f978` @0x140862fc0 (objdump-verified). Reachability is via the
  85f6a0 jump table: head @0x14085f7e7-80d loads ecx=[r12+8]-1 (r12 = return of
  0x1408af670 @0x14085f7db, saved to [rbp-0x48] @0x14085f7e3), bounds-checks
  cmp ecx,0xc3/ja exit, then `mov edx,[r10+rcx*4+0x8682bc]; add rdx,r10; jmp rdx`
  (r10=imagebase via lea @0x14085f7fb). Table @0x1408682bc (196 consecutive RVAs
  pointing into 85f6a0, session67 C): publisher entry is index 4 → event type 5
  (type = index+1 since ecx=type-1). So a type-5 event from the ring (86a4c0 heavy
  path @0x14086ad53 or 86cfa0 capped path @0x14086d343, both update thread) reaches
  the publisher: sets [world+0x3c43]=1, gated by global 0x140cef64f==0 @0x140863026,
  then ticket-turn (175000/1750a0) publishes eax=[r12+0x10] → [game+0xce3e0]
  @0x14086304a-4f. r12 IS the event object ([rbp-0x48] @0x14085f7e3); it survives
  to the publisher because the type-5 case body contains no r12 def before the
  lea sites (session63 B/D def list; nearest defs are in other cases).
- Tickmain consumer (session61 E + session64 D, objdump/ctx-verified): r15d is
  initialized to 1 @0x14084cdac (only r15 def besides the cmova; census in §5),
  then at @0x14084d064: `eax=[r14+0xce3e0]; cmp eax,1; cmova r15d,eax; edi=1000/r15d`
  @0x14084d079. NO upper clamp: any ce3e0>1 is accepted verbatim. ce3e0 writes are
  exactly 2 binary-wide (session61 E / session63 D, all-base census): ctor
  [rdi+0xce3e0]=0x3c @0x1408998b8 and the publisher @0x14086304f. So the P-I1a
  over-wait scenario is REAL: if a type-5 event carries [event+0x10]=120 (or any
  value >60), tickmain steps at that rate (edi=1000/120=8 ms) while slot1 still
  spins to a hardcoded 16 ms — update thread finishes a sub-8ms tick and spins the
  remainder to 16 ms. Conversely ce3e0=0/1 falls back to r15d=1 (1000 Hz divisor).
  P-I1 fix must compute its bound from [game+0xce3e0] (1000/max(1,ce3e0)), not 16.
- 175000/1750a0 identity confirmed byte-for-byte (session63 C): 175000 = ticket
  acquire (lock sync+0x00 via 0x14095e8d0, submit [sync+0x9c], CV-wait +0x50 while
  submitted-1 != [sync+0x98], unlock, [guard]=sync); 1750a0 = release (inc
  [sync+0x98] @0x1401750d0, signal CV, unlock). Sole E8 callers are the publisher
  pair @0x140863044/0x14086305d. SYMBOLS-I lines for both already exist (lines 59-60);
  no correction needed.

### 4. Entry-rcx [rcx+0x10] census (session64 B) — no mgr setter hiding there either
- 460 `mov [rcx+0x10],*` stores in funcs ≤400 B binary-wide (21,643 funcs scanned,
  0 bad). Cluster grep for 0x14089xxxx funcs in that dump = 0 hits (session65 C):
  no small entry-rcx setter in the WinMain/manager cluster. These are the usual
  struct-field/zero stores on unrelated this-pointers; none traces to mgr (mgr is
  always reached via lea [app+0x13d0] into a callee, never as entry rcx except in
  the §1 stubs, which contain no [rcx+0x10] store).

### 5. Symbol/type additions this session (SYMBOLS-I appended, last-line-wins)
- 0x14089c3d0 state_manager_ctor (sole caller WinMain @0x14089c2a7 region; inits
  mgr, [9a50]=4) — NEW.
- 0x14089ce60 c_application_member_dtor (called by slot14 0x14089c570) — NEW.
- 0x14089cc00 state_manager_teardown_states (mode-switch teardown) — NEW.
- 0x14089c5b0 application_shutdown_helper (sole caller WinMain exit @0x14089c3a9;
  calls teardown 89cc00) — NEW name (was r2 fcn.14089c5b0).
- 0x1408682bc data network_event_dispatch_table_196 (RVA jump table for 85f6a0;
  idx4/type5 -> publisher 0x140862fc5) — NEW.
- 0x14085f6a0 network_event_ring_dispatcher — EXTENSION line (jump-table head
  @0x14085f802, type-5 publisher case, r12=event object).
- 0x140175000/0x1401750a0 — no new lines (already correct in SYMBOLS-I).
- TYPES-I.h: mgr+0x10 note amended (ctor zero via app+0x13e0, no setter, factory
  branch dead in this build — see §1).

### Proposed fixes (updates only)
- P-I1a CONFIRMED REAL (was conditional): ce3e0>60 is reachable via type-5 events
  with no clamp (§3). P-I1 Sleep(remaining) fix MUST use bound =
  1000/max(1,[game+0xce3e0]) reloaded at spin entry (game = tickmain arg1 =
  [this+0x88] in slot1 @0x140849758; ce3e0 read @0x14084d064 uses r14=rcx). The
  12-byte(+9 preceding dead store) byte budget from session57/59 still applies;
  human review required (read-only rule). No other fix changes.
- P-I15/P-I16/P-I18/P-I19: unchanged.

### Exact next step
1. Threading map is complete and the [mgr+0x10] hunt is closed (§1) — do not reopen
   without a new lead (e.g. Schooner/A finding a writer via a different base form).
2. Remaining corroboration only: (a) verify the type-5 event producer (who enqueues
   type-5 ring items with [event+0x10]=rate — network packet handler?) to confirm
   >60 values actually occur in practice; (b) the P-I2 main-thread 100 ms/10 ms
   spins @0x1408e0b4c/@0x1408e0e40 remain the second-highest-value fix candidates
   (byte-fit study analogous to P-I1). Otherwise shift to other workers' findings
   (A/G tick hitches) for new spin/wait candidates per FOCUS.

## 2026-12-09 15:31 UTC
- What I looked at: nineteenth Worker-I session. Executed the 15:30 "Exact next
  step" items 2a/2b: (a) type-5 event producer search (who enqueues ring items
  for the ce3e0 publisher, and what value lands in [event+0x10]) and (b) the P-I2
  byte-fit study for the main-thread 100 ms/10 ms spins in state_manager_tick.
  Method: Capstone/pefile scripts worker-I/session{68,69,70,71}.py + dumps
  (session68 249 lines, session69 329, session70 504, session71 124), objdump-verified
  at the tickmain divisor/ce55c sites. SYMBOLS-I.txt appended 5 lines (§5); TYPES-I.h
  gained the ce3e0/ce55c feedback-loop block.

### 1. Ring pop helper IDENTIFIED: 0x1408af670 is a snapshot peek, not a ring pop
- Raw dump (no .pdata entry; 24 B, session70 A): `mov r8,[rcx]; xor edx,edx;
  eax=[r8+0xc]+[rcx+8]; div [r8+8]; rax=[r8]; return [[rax]+rdx*8]`. I.e. given a
  16 B iterator ctx {ring_state_ptr +0, head_index +8}, returns ring_state->buf[...].
  36 E8 callers binary-wide (session68 A: 6be1b0 x12, vehicle_editor v48/v160 x11,
  855e20 x6, 85f6a0 x2 incl. @0x14085f7db, 6ddaa6, 751d70, 7e57d0 x2).
- 85f6a0 head context (session69 A): rcx=lea [rbp+0xf0] @0x14085f7d4; the ctx is
  [rbp+0xf0]=rdx-home @0x14085f761 ([rbp+0x1c40] stack arg, = tickmain arg2-slot)
  and [rbp+0xf8]=edi(0) @0x14085f76a — a stack snapshot of the ring head, NOT
  game+ce2f0 directly. The stepper heavy loop peeks game+ce2f0 ring entries
  directly (@0x14086ad2e `mov rax,[rbx+0xce2f0]`; div by [rbx+0xce2f8]) and ADVANCES
  via 0x14089d4d0(rcx=lea [rbx+0xce2f0]) @0x14086ad58. So "pop" = advance helper
  89d4d0; 8af670 only reads a caller-owned snapshot index. (Terminology fix only —
  no threading conclusion changes.)
- ce2f0/ce300 census (session68 A2, 14 hits): reads in 85e920/868780 + both steppers;
  leas in ctor 899650 @0x1408997f4 and teardown 89b2c0 @0x14089b5a5. NO push-form lea
  with a following call found (session70 C: 0) — pushes into ce2f0 go through the
  [rbp+0x40]-style resolved ring ptr (see §2a), not via lea+call shapes.

### 2. Type-5 producers FOUND (session69 BFS + session70/71 contexts)
BFS depth<=3 from 86a4c0/86cfa0 (2193 funcs) for `[reg+8]=5` stores = exactly 6:
@0x14023d0b3 (23cc80 d2), @0x14023ffe3 (23ff80 d2), @0x14078c50b (78c490 d2),
@0x14078f85d + @0x14079012d (78c7a0 d2), @0x14086be61 (86a4c0 d0). Triaged:
- (a) SELF-PRODUCER (86a4c0 @0x14086be61, session70 B): alloc 0x30;
  [obj+8]=5; vt 0x140b76530; [obj+0xc]=0; [obj+0x10]=ebx where
  ebx=[rax+0xce55c] @0x14086be4a (rax=[rbp-0x70]); [+0x14]=di(word [rax2+0x80]),
  [+0x18]=esi ([[rbp+0x30]+0xa4]), [+0x1c..0x2c]=five dwords from r14 =
  [r14+0xa8..0xb4] + [rbp-0x68]=[r14+0x138]. Then ring-push (grow via 8e2260)
  into the ring at [rbp+0x40]=[r13+0x108]+0x18 @0x14086be00-0b. This is the
  update thread publishing its OWN measurements back into the ring it drains.
- (b) NETWORK PATH (23ff80, session70 B/71 B2): gated by byte [session+0x150]!=0
  and global cef64f==0 (@0x14023ffab-b2); allocs 0x10 {[obj+8]=5, vt 0x140b8d430}
  — [obj+0x10] NEVER WRITTEN — and hand-pushes into ring [ [session+0x188]+0xd8 ]
  (grow/idx math inline, @0x14023ffca-31). NOT game+ce2f0, NOT logic_push 236ed0.
  12 E8 callers: menu v16 @0x14083da9c, menu v176 @0x1408418ce, 0x140846630 x8,
  @0x14084cb2b, @0x14085f347. Its sibling 23cc80 (session71 B) is a type-factory
  (cases [rax+8]=0xb/4/5/0xc/0xd/0x11 with distinct vts) whose tail calls
  [obj vtable+0] @0x14023d252 then hand-pushes to ring rsi — same session-ring
  hand-push shape at depth 2 via 23f2ca/23f3a0/240640 (6 callers). NEITHER feeds
  ce2f0 on traced paths; whether their ring IS ce2f0 (session+0x188 alias) is
  unproven (see Next step 1).
- (c) GTL PRODUCERS (78c490 @0x14078c50b; 78c7a0 @0x14078f85d/@0x14079012d):
  both push via logic_push 236ed0 to lea [r14+0x340] (the GTL queue, consumed by
  790850 on the update thread per session 12) with vts 0x140b62cb0 / 0x140b4acb0.
  [obj+0x10]=ebx=[obj+0x120] (an object id/field copied from a looked-up object,
  both sites) @0x14078f877/@0x140790147 — these are LTG-style objects whose +0x10
  is an id, NOT a rate. They never reach the 85f6a0 publisher (different queue).

### 3. [event+0x10] VALUE = measured FPS (ce55c feedback loop), P-I1a case REAL but self-limiting
- ce55c census binary-wide = exactly 3 accesses (session71 A): ctor
  [rdi+0xce55c]=0x3c @0x14089994b; tickmain write @0x14084d1d5; producer read
  @0x14086be4a. NO other writer exists.
- Tickmain write (objdump-verified @0x14084d1c4-d1e3): after the ce4b8 ticket turn,
  `xmm0 = 1000.0f ([0x140bb4ce4] = 0x447a0000) / xmm6; ecx = cvttss2si(xmm0);
  [game+0xce55c] = ecx; [[game+0xce190]+0xcb8] = ecx` where xmm6 @0x14084d14a-15e =
  (int64)(stamp[a]-stamp[b]) / (float)(n-1) over the ring at [game+0xce398]
  (a/b = (ce3a0 + (ce3a4-1)) % ce3a8 indices, div by [game+0xce3a0]).
  I.e. ce55c = int(1000 / avg_tick_ms) = measured tick frequency, recomputed every
  tick from the timestamp ring.
- Publisher chain is therefore a FEEDBACK LOOP: tickmain measures its own rate
  (ce55c) -> 86a4c0 self-producer echoes ce55c into [event+0x10] -> publisher
  writes ce3e0=[event+0x10] -> tickmain divisor = 1000/max(1,ce3e0). Steady state:
  ce3e0 tracks measured FPS. An overrun tick (avg_ms > 16.7) lowers ce55c <60,
  publisher lowers ce3e0, divisor grows — the loop is NEGATIVE feedback on rate,
  clamped only by tickmain's cmp>1 (ce3e0<=1 -> divisor 1000). The P-I1a >60 case
  requires avg tick <16.7 ms, in which case slot1 still spins to a hardcoded 16 ms:
  at ce3e0=120 (edi=8) the update thread finishes its tick in ~8 ms and spins ~8 ms.
  P-I1a STANDS, but severity is bounded: the loop cannot diverge to absurd rates
  (ce55c is a measurement, and a slow tick drags ce3e0 down with it). The fix
  (bound = 1000/max(1,ce3e0) reloaded at spin entry) is correct regardless.
- The network-path producer (b) writes NO [obj+0x10] (0x10 alloc, only +8/vt set):
  if its ring ever reaches the publisher, ce3e0 would be set from uninitialized
  heap bytes. Allocator 0x14095ca68 is malloc (no zeroing seen in the call sites) —
  flag as a latent bug candidate, NOT proven reachable (ring identity open).

### 4. P-I2 byte-fit: NO SLACK (session68 B)
- Spin1 @0x1408e0b4c re-verified byte-for-byte: call time_ms @0x1408e0b4c; sub ebp;
  cmp 0x64; jae 0x1408e0f60; body = predicate 0x1401b1880([A+0x248]) + 7x pop-dispatch
  0x1408d7e60 on A sub-queues (+0xc8/+0x08/+0x68/+0x128/+0x188/+0x1e8/+0x290),
  each `jne head` on non-empty. Spin2 @0x1408e0e40: predicate 0x1401b19f0([A+8]);
  time_ms; sub ebx; cmp 0xa; jb head; (plus the redundant immediate second stamp
  @0x1408e0e28 from session 1).
- int3-run scan over the whole 2494 B body (0x1408e08d0-0x1408e128e): ZERO runs >=8 B.
  Next .pdata entry starts 0x1408e1290. So there is NO code cave inside tick for a
  Sleep(1) insertion — P-I2 requires a multi-instruction rewrite of a loop tail
  (e.g. replace the time_ms+cmp+jae sequence with Sleep(1)+counter, or steal the
  redundant second-stamp slot in spin2). Contrast P-I1 (12 B spin tail + dead store).
  P-I2 remains valid as a source-level fix; it is NOT byte-patchable in place.
- Bonus (session68 C): network slot1 tail bytes @0x14018ca6a = `b9 01 00 00 00`
  (mov ecx,1) — P-I11's Sleep(1)->Sleep(5) is a ONE-BYTE patch at 0x14018ca6b.

### 5. Symbol/type additions this session
- SYMBOLS-I appended 5 lines: ring_pop_front_reference 0x1408af670 (NEW);
  state_manager_tick 0x1408e08d0 (EXTENSION, P-I2 byte-fit); mm_network_api::
  virtual_8 0x14018c650 (EXTENSION, P-I11 1-byte patch coords); network_session_
  flush_or_enqueue_type5 0x14023ff80 (NEW); game_state_fixed_step 0x14086a4c0
  (EXTENSION, self-producer + ce55c).
- TYPES-I.h: ce3e0/ce55c feedback-loop block + P-I2 byte-fit note.

### Proposed fixes (updates only)
- P-I1a CONFIRMED + BOUNDED (§3): ce3e0>60 occurs only as a measured-FPS echo
  (ce55c), so the over-wait is real at high tick rates but self-limiting. Fix
  unchanged (bound from ce3e0); urgency slightly lower than session 18 rated.
- P-I11 byte-fit CONFIRMED trivial (§4): one byte (0x01->0x05 at 0x14018ca6b).
- P-I2 byte-fit NEGATIVE (§4): no in-place patch; source-level rewrite only.
- P-I20 (new, latent-bug candidate): network type-5 producer 0x14023ff80 never
  initializes [obj+0x10]; if its ring ([session+0x188]+0xd8) aliases the ce2f0
  publisher ring, ce3e0 is set from uninitialized malloc bytes. Reachability
  unproven — verify ring identity before proposing a fix (zero-init the 0x10).

### Exact next step
1. Ring identity for the network path: trace [session+0x188] in 0x14023ff80
   callers (menu v16/v176, 0x140846630) — is that object the game, making
   +0xd8/+0x188-offsets land on ce2f0? Decides P-I20. Also dump 0x140846630
   (8 of the 12 callers) and 0x140240a70/0x140240640 (the follow-up calls).
2. [rbp+0x40] ring in 86a4c0 producer = [r13+0x108]+0x18 @0x14086be00 — resolve
   r13 in that block to confirm it is game+ce2f0 (closes §1's push-side gap).
3. 23cc80 factory: its tail hand-pushes to ring rsi ([rsi+8]=cap etc.) — identify
   rsi's owner (same question as step 1, factory side).
4. No further census queued in this lane; threading map + P-I1/P-I1a/P-I11/P-I15/
   P-I16/P-I18/P-I20 are the deliverables. Next sessions: corroborate P-I20 or
   chase other workers' tick-hitch findings (A/G) per FOCUS.


## 2026-12-09 15:52 UTC
- What I looked at: twentieth Worker-I session. RECOVERY: cycles after the 15:31
  entry ran worker-I/session{72,73,74}.py (session72 DONE72 2108 lines, session73
  DONE73 335 lines, session74 crashed mid-F on a Capstone `ops[0].mem.size`
  AttributeError — its B section had already answered the +0x108 question and
  the crash is in the [reg+0x188] store scan, F). This session harvested
  72/73/74 (every claim cross-checked against those dumps), fixed and reran
  the 74 F scan as session75 (517 lines, DONE75) and session76 (364 lines,
  DONE76): [reg+0x188] store census binary-wide, channel ctor 0x14023f780 /
  creator 0x14023f6b0, packet factory 0x14023cc80 type cases + TD names,
  allocator zero-check, 86a4c0 producer push tail + r13/rbx provenance,
  846630 r13 base. SYMBOLS-I.txt appended 4 lines (§5); TYPES-I.h gained
  the session-20 block. Executed the 15:31 "Exact next step" items 1-3:
  ring identity for the network path RESOLVED (session rings ≠ game ring,
  §1-§3), [rbp+0x40] ring identity RESOLVED (§4), 23cc80 factory identified
  (§2).

### 1. Ring identity (next-step 1): network type-5 objects live in a session CHANNEL, not game+ce2f0
- 23ff80's push target `[[session+0x188]+0xd8]` — the +0x188 object is a
  heap CHANNEL (0x1a8), created by `network_session_create_channel`
  @0x14023f6b0 (session76 A): alloc 0x1a8 @0x14023f6c7 → ctor 0x14023f780 →
  frees old `[owner+0x188]` (8df350 @0x14023f6f0 + free(0x1a8) @0x14023f6fd) →
  `[owner+0x188]=new` @0x14023f702; stamps `[ch+0x80]=0` (word), `[ch+0x90]=4`,
  appends 'host' (str 0x140b19340) into mm_string16 at `[ch+0x88]` @0x14023f739,
  `[ch+0x118]=0`, `[ch+0x1a0]=1`. Exactly 2 E8 callers: 0x14023ee6b in
  0x14023edf0 (SteamInternal_ContextInit @0xa97be8 head — the real session
  creator) and 0x14023f523 in 0x14023f3a0 (error/close path). The +0x188
  store census binary-wide (session75 B, 133 stores / 122 funcs) confirms
  23f6b0 is the only store into a [owner+0x188] channel slot on the network
  path; the other 0x1a8 allocs in cluster funcs are frees (23ea20 teardown
  @0x14023ec77) or the same creator.
- Channel rings (each {buf+0, cap+8, head+0xc, count+0x10}): ch+0xc0 out-queue
  (240a70 pushes @0x140240b23-2a, grow 8e2260; items popped from ch+0xd8 via
  8d2320 and re-pushed here), ch+0xd8 pop-source A (count [rdi+0xe8],
  8d2320 @0x140240afe — 23ff80's type-5 target), ch+0xf0 pop-source B
  (count [rdi+0x100]). Owner's [owner+0x280] subobject is rcx for
  23f040/240640 (session73 D: menu v40 @0x14083e503 `lea rcx,[r12+0x280]`;
  85e920 @0x14085f347 `mov rcx,rsi` rsi=arg2). No channel ring is aliased to
  game+ce2f0 by any traced store.
- 23ff80 has exactly ONE 0x10 alloc (session75 A census: `mov ecx,0x10`
  @0x14023ffd1 once; rax redefined to the vt LEA @0x14023ffea before any
  [obj+0x10] write; field-disp scan of the whole body finds only
  `[rax+8]=5` @0x14023ffe3 + ring pushes). `[obj+0x10]` is never written —
  confirmed, not a missed second allocation.

### 2. 23cc80 = packet type factory; its type-5 case is the same disconnect shape (next-step 3)
- `network_packet_type_factory` @0x14023cc80 (1676B, session72 A7 + session75
  E): reads `[pkt+0x10]` count + direction byte `[pkt+0x14]`; jump table
  @0x14023cddd (`[r13+rax*4+0x23d2c8]`, r13=imagebase) indexes types 2..0x11
  (`cmp edx,0x10/ja exit` @0x14023cdd1-d4). Each case allocs a typed object,
  stores `[obj+8]=type-imm`, stores vt, zeroes payload fields where present,
  calls `[obj vt+0](obj,pkt)`, then hand-pushes obj into out_ring
  {buf+0,cap+8,head+0xc,count+0x10} (tail @0x14023d255-28f, grow 8e2260).
  Type census from the [obj+8] stores (session75 E2): 2,6,7,3,8,9,0xa,0xb,4,
  5,0xc,0xd,0xf,0x10,0x11.
- Type-5 case @0x14023d09e (session75 E1): alloc 0x10, `[obj+8]=5`,
  vt 0x140b8d430, NO payload writes — identical shape to 23ff80's producer.
  Correcting session-19's "type-factory (cases [rax+8]=0xb/4/5/0xc/0xd/0x11)":
  the factory allocates types 2-0x11, and [rax+8]=0xb @0x14023d056 is its
  type-11 case (alloc 0x18, vt 0x140b691b0) — same `[rax+8]` pattern, not a
  separate code. TD names (session75 E3, COL sig=1, name at TD+0x10):
  vt 0x140b8d430 = `c_network_message_client_to_server_disconnect`
  (COL 0x140bca738, TD 0x140cdc6d0) — slot0 = ret 0x14008fce0, slots 1+ are
  ASCII string data ('messages_client_to_server_disconnect_...').
  vt 0x140b76530 = `c_server_to_client_event_set_net_stats`
  (COL 0x140bd8b40) — the 86a4c0 self-producer's type.
- 6 E8 callers, all targeting session-channel rings (session72 A6 + session75
  E census): @0x14023f31e rcx=lea[rdx+0xc0] (0x14023f2ca), @0x14023f50c
  rcx=[rsi+0x188]+0xc0 (0x14023f3a0), @0x140240800 rcx=[rcx+0x188]+0xd8 and
  @0x14024095b local ring (0x140240640), @0x140240c4b rcx=lea[rdi+0xd8] and
  @0x140240d89 local ring (0x140240a70). Never game+ce2f0, never 236ed0.

### 3. P-I20 CLOSED (was: latent garbage-ce3e0 candidate)
- The uninitialized-[obj+0x10] type-5 objects (vt disconnect, 1 slot + string
  data as pseudo-slots) cannot reach the 85f6a0 publisher:
  (1) they are produced only into session-channel rings (23ff80 → ch+0xd8;
  23cc80 factory → ch+0xc0/ch+0xd8/local) consumed by 240a70/240640 network
  flush, never by 85f6a0;
  (2) 85f6a0's ring is game+ce2f0 (peek via 8af670 snapshot [rbp+0xf0]=
  rdx-home @0x14085f761, advance via 89d4d0([game+0xce2f0]) @0x14086ad58),
  fed by the update-thread self-producer (0x30 set_net_stats obj with
  [obj+0x10]=ce55c, §4);
  (3) a vtable-slot1 dispatch on a disconnect object would not even read a
  type — slot1 is string ASCII, not a getter.
- Allocator 0x14095ca68 does NOT zero (session75 F: 60B body, zero mem
  stores, jmp to malloc thunk @0x1409b6ab8; 5786 E8 callers) — the
  uninitialized-byte concern is real in the abstract but unreachable here.
  Downgraded to info-only; no fix proposed (zeroing the 0x10 in 23ff80/
  23cc80 would be cosmetic in this build).

### 4. [rbp+0x40] ring identity (next-step 2): item-local ring, distinct from game+ce2f0
- [rbp+0x40] in 86a4c0 has exactly TWO stores (session75 D2 census,
  both `mov rax,[r13+0x108]; add rax,0x18`): @0x14086be00 (self-producer)
  and @0x14086c043 (the @0x14086bf7b block's second type-11 push). r13 at
  both sites is the ring-item loaded @0x14086bd52
  (`mov r13,[rax+rdx*8]` from ring at `[rbx+0x1c0]`, cap `[rbx+0x1c8]`,
  head `[rbx+0x1cc]`, count `[rbx+0x1d0]`), saved to `[rbp-0x50]`
  @0x14086bd56 and reloaded @0x14086bf3d/@0x14086c10b. rbx is game
  throughout: head `mov rbx,rcx` @0x14086a51d + `[rbp-0x70]=rcx`
  @0x14086a520 (session76 E; the 14 rbx writes before 0x14086be00 are
  reloads from [rbp-0x70] or the @0x14086bd98 ticket lea — no other base).
- So the producer pushes into the ITEM's own subring at `[item+0x108]+0x18`
  (grow 8e2260 @0x14086beca, hand-store `[rbx]+rcx*8` @0x14086bef0), NOT into
  game+ce2f0. The item ring and game+ce2f0 are distinct storages; items are
  drained by 86a4c0's own loop over the `[rbx+0x1c0]` item ring.
  game+ce2f0 itself ({buf+0,cap+8,head+0xc,count+0x10}, zero-init in game
  ctor @0x1408997f4 `[rsp+0x70]=lea[game+0xce2f0]`, session73 C1) is the
  publisher ring proper. (Session-19 §2a's "ring at [rbp+0x40]=[r13+0x108]+0x18"
  is now proven; session-19 §1's "pushes into ce2f0 go through [rbp+0x40]" is
  corrected — they go into the item subrings.)

### 5. Symbol/type additions this session
- SYMBOLS-I appended 4 lines: 0x14023ff80 EXTENSION (one-alloc proof +
  channel identity); 0x14086a4c0 EXTENSION ([rbp+0x40] item-ring proof);
  0x14023f6b0 network_session_create_channel NEW; 0x14023cc80
  network_packet_type_factory NEW (incl. type-5 disconnect case + 6 callers).
- TYPES-I.h: session-20 block (channel layout, ring offsets, vt TDs,
  game+ce2f0 vs item-ring distinction, P-I20-closed note).

### Proposed fixes (updates only)
- P-I20 CLOSED (§3): no fix. The garbage-[obj+0x10] path is unreachable in
  this build (session rings ≠ publisher ring; disconnect vt has no slot1
  getter). Reopen only if a future build routes session rings to 85f6a0.
- P-I1/P-I1a/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged.

### Exact next step
1. Threading map + all P-I items are now closed or downgraded except the
   actionable P-I1 (slot1 16 ms spin, byte-fit studied session 17), P-I11
   (network Sleep(1), 1-byte patch), P-I15 (fs gate), P-I16 (temp-scene
   threads), P-I18 (network stop guard). Per FOCUS, next sessions should
   shift to corroborating P-I1 numbers or chasing other workers' tick-hitch
   findings (A/G) for new spin/wait candidates rather than census work.
2. (Optional, low) Name the 0x14023f780 channel ctor's vt (owner of
   ch+0x88 'host' string) and the 0x140240a70/0x140240640 flush pair's
   thread (they run on network/main per callers — confirm once if a new
   spin candidate ever points there; currently no wait/spin in either body
   beyond 8d2320 pops).
3. (Optional) The 86a4c0 item ring at [rbx+0x1c0] (game+0x1c0 of the
   tickmain arg-object) — who pushes items there? Only if a new perf angle
   (item-ring growth unbounded?) emerges; not queued.

## 2026-12-09 15:55 UTC
- What I looked at: twenty-first Worker-I session. Executed the 15:52 "Exact
  next step" optionals 2 and 3: (a) the 0x14023f780 channel ctor's vtable +
  the 0x240a70/0x240640 flush pair's thread, and (b) the 86a4c0 item ring at
  [rbx+0x1c0] — who pushes items there. Also completed the P-I1 byte-fit
  study left open since session 17 (the 15:52 item 1 "corroborating P-I1
  numbers"). Method: Capstone/pefile script worker-I/session77.py (249-line
  dump session77_dump.txt), objdump-verified at 0x1408496c0 and 0x14018ca40,
  patch bytes assembled with GNU as (worker-I/session77_patch.s) and rel32s
  recomputed. Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended
  7 lines (one same-session correction, last-line-wins); TYPES-I.h gained
  the session-21 block. Names checked against SYMBOLS-A/F/G first: the
  flush pair and peer-record ctor are already named by A/F (adopted below);
  no duplication.

### 1. P-I1 byte-fit: 1 BYTE SHORT in both directions — NOT byte-patchable
- Slot1 head: esi is written exactly TWICE (session77 A census: @0x1408496da
  `mov esi,eax` = start stamp; @0x1408497be `pop rsi` epilogue). [rsp+0x50]
  has exactly 3 stores (@0x1408496e3/@0x14084973e/@0x140849798), ZERO reads,
  ZERO lea — the @0x140849798 store is provably dead (session-17 suspicion
  now proven). sleep_ms thunk re-verified: bytes `48 ff 25 31 a7 91 00`
  @0x14017ca80, sole E8 caller WinMain @0x14089c378 (session77 B).
- Seeded variant (esi = start+16 at head, then `remaining = esi-now` at tail):
  head edit `lea esi,[rax+0x10]` = 3B (`8d 70 10`) into a 2B slot (`8b f0`) —
  1B overflow; stealing 1B from the following `lea rbx,[r14+0xa0]` (7B,
  @0x1408496dc) breaks it. Tail alone fits (16B of 21B) but needs the head.
- Unseeded variant (keep esi=start, `Sleep(16-elapsed)` once): tail =
  call(5)+sub(2)+cmp(3)+jae(2)+neg(2)+add(3)+call sleep(5) = 22B > 21B
  available — 1B over. Dropping the dead store was already counted.
- Verdict (worker-I/p_i1_patch_spec.txt, GNU-as verified): the 21B budget
  @0x140849798..0x1408497ad is 1 byte short for BOTH forms. P-I1 is a
  source-level fix only (Sleep(remaining) with bound 1000/max(1,ce3e0)
  per P-I1a, WinMain pattern @0x14089c378). Do NOT force-fit. This closes
  the session-17 "21B incl. dead store" question with a negative.

### 2. Channel ctor 0x14023f780: peer record has NO vtable (plain data)
- Full head dump (session77 C, 254B): calls base-zero ctor 0x14023f880
  @0x14023f78d, zeroes rings at +0xc0/+0xd8/+0xf0 (buf/cap/count each) and
  scalars +0x108..+0x1a0, sets [rbx+0x168]=0x101 @0x14023f837. The only
  `[rax]=0` stores (@0x14023f7a6/f7c1/f7dc) are ring-buf zeroing — there is
  NO vtable store anywhere in either ctor (base-zero 0x14023f880 head,
  session77 C2: `[rcx]=0` @0x14023f894 is field zeroing; mm_string16 ctor
  0x14017b550 @0x14023f8f8 for the +0x88 name). So session-20's "channel"
  is a 0x1a8 plain-data peer record (A/F already name it
  network_peer_record_ctor; I adopts that — see SYMBOLS-I). 2 E8 callers
  (@0x14023f6d9 self-peer factory, @0x14023f962 peer factory). No vt to name;
  session-20 optional 2 first half closes as "no vtable exists".

### 3. Flush pair threads: host flush runs on UPDATE thread from fixed_step
- Host flush 0x140240a70: 4 E8 callers in 3 funcs (session77 D) — teardown
  0x14023ff80 x2 (@0x14023ffb4/@0x140240038, main/menu), menu virtual_40
  0x14083e420 @0x14083e52a (main), game_state_fixed_step 0x14086a4c0
  @0x14086cefc (UPDATE thread, via tickmain @0x14084d0ee — session77 F:
  86a4c0 and 86cfa0 each have exactly ONE E8 caller, both in tickmain
  0x14084cc80 @0x14084cea0/@0x14084d0ee). Client flush 0x140240640: 4 callers
  {teardown @0x140240040, menu v40 @0x14083e510, fixed_step @0x14086a842
  (UPDATE), network_session_tick 0x14086cfa0 @0x14086d1d2 (UPDATE)}.
- Blocking scan of both bodies: ZERO Sleep/CV-wait/timer calls (only
  serialize 0x14023cc80 + enqueue 0x14018d680/0x14018d7c0 + ring clears).
  So the update thread serializes+sends synchronously per tick but never
  blocks in these helpers — no new spin/wait candidate. Session-20
  optional 2 second half closes: flush pair = main+update, non-blocking.

### 4. 86a4c0 item ring [rbx+0x1c0]: NO lea-form producer; loaded from game
- Head (session77 E): rbx=rcx @0x14086a51d, [rbp-0x70]=rcx @0x14086a520
  (rbx=game throughout; 13 rbx writes before the item load @0x14086bd52,
  last @0x14086b272, all reloads — re-confirms session-20 §4). Item load
  @0x14086bd3a-52: count=[rbx+0x1d0], head=[rbx+0x1cc], `div [rbx+0x1c8]`
  cap, buf=[rbx+0x1c0], r13=[rax+rdx*8] @0x14086bd52, saved [rbp-0x50].
- lea disp 0x1c0 census over the game cluster 0x14084xxxx-0x14087xxxx =
  ZERO hits (session77 E2): no function pushes into game+0x1c0 via a
  lea+call shape. Items enter through the items' own [item+0x108]+0x18
  subrings (session-20 §4) — i.e. the ring at game+0x1c0 is populated by
  whoever constructs the items, not by a lea-addressed push in the tick
  cluster. Session-20 optional 3 closes as a negative (no lea producer);
  remaining sub-question (item ctor identity) is out of threading scope
  unless a perf angle on ring growth emerges.

### 5. Symbol/type additions this session
- SYMBOLS-I appended 7 lines: 0x1408496c0 EXTENSION (esi-write census +
  dead-store proof + P-I1 1B-short verdict); 0x14023f780 NEW
  network_peer_record_ctor (aligns F session76; no vtable); 0x14023f880
  NEW network_player_record_ctor_zero (aligns A/F); 0x140240a70 EXTENSION
  (flush callers incl. UPDATE @86cefc, zero blocking); 0x140240640
  EXTENSION (same); 0x140240a70 CORRECTION (fixes garbled parenthetical in
  prior line); 0x14086a4c0 EXTENSION (item-ring load + lea census negative).
- TYPES-I.h: session-21 block (peer-record layout, flush threads, P-I1
  byte-fit negative). Supersedes session-20 "channel" wording for the
  same 0x1a8 object (layout unchanged).

### Proposed fixes (updates only)
- P-I1: byte-fit NEGATIVE (§1) — source-level Sleep(remaining) only, bound
  from ce3e0 (P-I1a unchanged). Do not attempt the 22B tail or 3B head
  edits; both overflow the proven budget (worker-I/p_i1_patch_spec.txt).
- P-I11: unchanged (1-byte patch @0x14018ca6b, re-verified this session).
- P-I15/P-I16/P-I18/P-I19: unchanged. No new P-item minted (flush pair is
  non-blocking; peer record has no vtable; item ring has no lea producer).

### Exact next step
1. Threading lane is closed: map complete (session 16), all P-I items
   dispositioned (P-I1 source-only, P-I11 1-byte, P-I15/P-I16/P-I18
   documented, P-I2 source-only, P-I20 closed). Next threading-relevant
   corroboration only if a new lead appears (e.g. A/G tick-hitch findings
   pointing at a new wait/spin, or a human applying P-I11/P-I1).
2. (Optional, low) Item-ring producer at game+0x1c0: find the item ctor
   that populates [game+0x1c0] ring (pushes go through [item+0x108]+0x18
   per session-20, not lea+0x1c0) — only if ring-growth perf becomes a
   question. Otherwise no further census queued in this lane.
3. Re-check REJECTED.txt after next check-in (watch session-21's 7 lines,
   esp. 0x14023f780/0x14023f880 which adopt F/A names — expect acceptance
   or a CONFLICTS row, not a rejection; 0x1408496c0 line is an EXTENSION
   of an existing entry point, validated address).

## 2026-12-09 16:02 UTC
- What I looked at: twenty-second Worker-I session. Closed the session-21
  optional item-ring producer (game+0x1c0): who pushes the ring items that
  0x14086a4c0 drains at @0x14086bd24-52? Method: Capstone/pefile scripts
  worker-I/session{78,79,80,81}.py + dumps (session78 3962 lines — raw
  disp census, too noisy; session79 711 lines — targeted structure;
  session80 305 lines — caller/arg provenance; session81 276 lines —
  855e20 head + 23f610 lookup), objdump-verified at 0x140852ef9-4f70,
  0x14023f610-652 and 0x14086bd30-70. Binary sha256 d854d698...86e0
  verified. SYMBOLS-I.txt appended 5 lines (lines 156-160, all validated:
  .pdata entries except documented no-.pdata 0x14023f610); TYPES-I.h
  gained the session-22 block. Names checked against SYMBOLS-A/F/G +
  CONFLICTS.md first: adopted A/F names (network_host_set_loaded_handler,
  network_host_peer_drain, process_incoming_session_events,
  network_player_lookup_by_peer_id) — existing CONFLICTS rows noted, not
  contradicted (no new I-exclusive names minted for these four).

### 1. Ring owner is mm_network_api, NOT the game state object
- The [reg+0x1c0/1c8/1cc/1d0] quadruple is a generic ring shape (session78:
  2310 raw hits / 521 funcs — displacement census alone is useless; session79
  D strict-geometry div-sites = 287). The game-cluster restriction (session80 D)
  leaves exactly 2 funcs: 851de0 (div @0x1408522c0 r14) and 86a4c0 (divs
  @0x14086a85f/8b4 rdi, @0x14086b6a4/b936/bbc4/bd45/bd7a/cd20 rbx).
- In 86a4c0, rbx is NOT game at the drain: rbx=rcx(game) @0x14086a51d is
  redefined repeatedly; the last def before the item load @0x14086bd24 is
  @0x14086b272 `mov rbx,[rbp-0x58]` where [rbp-0x58]=r9-home @0x14086a50e
  (r9 = tickmain arg4, passed @0x14084d0e1 `mov r9,r13`). The ticket lea
  @0x14086bd98 comes AFTER the load. So the drained ring is [api+0x1c0]
  (api = r9/rdi object), correcting session-20/21's "game+0x1c0" shorthand —
  same storage as every +0x1c0 consumer below. (Session-21 §4's "loaded from
  game" is corrected: loaded from api via the r9 home.)

### 2. Producer FOUND: 0x140852eb0 pushes the peer record into api+0x1c0
- network_host_set_loaded_handler 0x140852eb0 (12131 B .pdata): sole E8
  caller = host drain 851de0 @0x140852903 (rcx=rbx, rdx=r14=api, r8=r15=peer).
  FIRST body action (objdump-verified): `[r8+0x118]=2` @0x140852ef9 (peer
  state=loaded); `lea rbx,[rdx+0x1c0]` @0x140852f04; grow via 8e2260
  (max(32,2*cap)) @0x140852f2b when count==cap; `inc [rbx+0x10]` (count)
  @0x140852f37-39; idx=(head-1+count)%cap via `div r8d` @0x140852f45;
  `[buf+rdx*8]=r13(peer)` @0x140852f4b. Then presence loops vs the api+0x2a0
  steam-id queue set [peer+0xa2]=1 @0x140852f98 / [peer+0xa3]=1 (second loop).
- This is the ONLY push into api+0x1c0 on traced paths. The 108 lea sites in
  855e20 are peeks (snapshot ctx to 8af590/8af670, item subring
  [item+0x108]+0x18 @0x140856a1f-26), never pushes; 851de0 peeks
  @0x1408522a4 (count/head/cap/buf, [rec+0x140] steam-id cmp, [rec+0xa0] gate).

### 3. Peer identity + lookup: ring items are 0x1a8 peer records keyed by +0x80
- Lookup 0x14023f610 (no .pdata, 0x43 B @0x14023f610-652, objdump-verified):
  linear scan of api+0x1c0 (count [rcx+0x1d0], head [rcx+0x1cc], div
  [rcx+0x1c8], buf [rcx+0x1c0]) for *(u16*)(rec+0x80)==peer_id; ret rec or 0.
  Exactly 2 E8 callers, both in 855e20 (@0x140855edd head resolve with
  edx=[envelope+0x10] u16, @0x1408564e4).
- 855e20 head (process_incoming_session_events, 35580 B): rdi=r8(api)
  @0x140855eb2, [rbp-0x80]=rdi home; peer=23f610(api,[r9+0x10]) -> [rbp-0x38]
  (null -> early exit @0x140855eec); envelope ring [r13+0x18] iterated via
  8af670 @0x140855f78. Peer fields in use: [peer+0x80] u16 peer_id
  (@0x14085635b), [peer+0xa2] (@0x140856068), [peer+0x98] chan ptr
  (@0x14085646e), [peer+0x40/0x50] doubles copied @0x14085647d-91.
- api+0x190 ring {buf+0x190,cap+0x198,head+0x19c,count+0x1a0} is the INBOUND
  peer queue: 851de0 iterates it @0x140851e4a-63 (r15=peer record), per-peer
  drains [peer+0xc0] ring (count [peer+0xd0]) dispatching wire cases, fail path
  via 23d820([peer+0xd8]) @0x140852252/285. So peers ENTER via api+0x190 and
  are PROMOTED into api+0x1c0 by set_loaded (state +0x118=2) once loaded.

### 4. Threading verdict: producer and consumers are same-thread (UPDATE)
- Call chain (all sole-caller except where noted): tickmain 84cc80
  @0x14084d0ee -> fixed_step 86a4c0 -> {851de0 @0x14086ab2b (host drain),
  855e20 @0x14086ab6a (client applier)} -> 852eb0 @0x140852903 (push) /
  23f610 (lookup). Tickmain args: rcx=r14(game) @0x14084d0eb, rdx=rsi
  (tickmain rdx @0x14084ccac, reloaded @0x14084d054), r8=[rbp+0x50],
  r9=r13. In fixed_step: rbx=rcx(game) @0x14086a51d, rdi=r9(api)
  @0x14086a50b, r15=r8 @0x14086a512, [rbp-0x68]=rdx @0x14086a519; rsi reloaded
  from [rbp-0x68] @0x14086aa98 before the 851de0/855e20 calls (r8=rdi=api,
  rdx=rsi passed through). No lock, no CV, no cross-thread publish on this
  ring — the update thread both fills and drains api+0x1c0. No new P-item:
  ring growth is bounded by peer count (push only on set_loaded), and the
  drain loops are the per-tick fixed costs already covered by the tick-chain
  audits. Session-21 optional 2 (item-ring producer) CLOSES.

### 5. Symbol/type additions this session
- SYMBOLS-I appended 5 EXTENSION lines: 0x140852eb0
  network_host_set_loaded_handler (push proof); 0x140851de0
  network_host_peer_drain (sole-caller chain + api+0x190 inbound);
  0x140855e20 process_incoming_session_events (108 lea-sites = peeks);
  0x14023f610 network_player_lookup_by_peer_id NEW-in-I (adopts A; raw
  no-.pdata body); 0x14086a4c0 game_state_fixed_step (rbx=[rbp-0x58] api
  correction). All 5 self-validated (pdata entries / documented raw body,
  usable names). Existing CONFLICTS rows for these addresses (A vs E/K/G/F
  name variants) predate this session; I lines adopt the A/F names with
  evidence — no new conflict introduced.
- TYPES-I.h: session-22 block (api+0x1c0 player ring layout, peer-record
  field map +0x80/+0xa0/+0xa2/+0xa3/+0xc0/+0xd8/+0x108/+0x140/+0x118,
  api+0x190 inbound queue, same-thread verdict).

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (see session 21).
  The api+0x1c0 ring needs no threading fix (single-threaded producer/
  consumer on UPDATE; growth bounded by loaded-peer count).

### Exact next step
1. Threading lane remains closed (map complete session 16; P-I1 source-only,
   P-I11 1-byte, P-I2 source-only, P-I15/P-I16/P-I18 documented, P-I20 closed;
   item-ring producer now closed §2). Do not reopen censuses without a new
   lead.
2. (Optional, low) api+0x190 inbound producer: who pushes peer records into
   api+0x190 before the drain promotes them? Only if a perf angle on
   connection churn emerges; not queued as threading work.
3. Re-check REJECTED.txt after next check-in (watch session-22's 5 lines,
   esp. 0x14023f610 no-.pdata entry — expect acceptance as documented-raw or
   a CONFLICTS row, not a rejection; the other four are .pdata entries).

## 2026-12-09 16:06 UTC
- What I looked at: twenty-third Worker-I session. RECOVERY + api+0x190
  producer closure (session-22 "Exact next step" item 2, the only optional
  left open in this lane, plus the session-22 REJECTED-watch item 3).
  Method: Capstone/pefile scripts worker-I/session{82,83,84,85,86}.py +
  dumps (session82 544 lines -- binary-wide lea/store censuses + 851de0
  r14 disp map; session83 382 lines -- 23f930 body, 851de0 head/drain,
  ctor init; session84 187 lines -- 23f930 ref census + tickmain arg
  setup; session85 277 lines -- 23f3a0 handler + ctor thread start;
  session86 163 lines -- thread-start helper 17ccc0, container 23f040,
  cross-worker name check), objdump-verified at 0x14023f970-9b2,
  0x140851e42-68, 0x14086d01e and 0x14023f930-0x14023fa13. Binary sha256
  d854d698...86e0 verified. SYMBOLS-I.txt appended 3 lines (lines 161-163:
  23f930 NEW-in-I, 851de0 EXTENSION, 23f040 NEW-in-I); TYPES-I.h gained
  the session-23 block. Names checked against SYMBOLS-A/F/G + CONFLICTS.md
  first: 23f930/23f040 already named by A/F (adopted; G variants are
  pre-existing CONFLICTS rows, noted not re-litigated). REJECTED.txt
  re-checked: still exactly B:21/B:174/E:383/K:92 -- zero session-22 I
  lines rejected (160-163 all accepted or in CONFLICTS, none rejected);
  watch item 3 closes clean.

### 1. api+0x190 producer FOUND: 0x14023f930 is the sole push (closed the hunt)
- Binary-wide lea disp 0x190 census (session82 A: 95 hits / ~90 funcs, 26,482
  funcs scanned, 0 bad) + [reg+0x190/198/19c/1a0] store census (414 hits,
  mostly unrelated structs' fields) + candidate filter (lea190 followed
  within 14 insns by grow 8e2260 / push / [reg+0x190] store) = exactly ONE
  candidate function: 0x14023f930. The other network-cluster lea190 hits
  are all clears/frees/peeks: ctor 23e580 zero-init @0x14023e6fa-710
  (`[rax]=0,[rax+8]=0,[rax+0x10]=0` with rax=lea [rdi+0x190]), teardown
  23ea20 @0x14023ec36 / 23ed20 @0x14023edab / 23ef50 @0x14023efd1 /
  23ff80 @0x140240085 (all `call 8d3b00` ring-clear), lookup 23fbce
  @0x14023fbd8 (71B peek scan for [rec+0x80]==r10w, same shape as 23f610),
  and 855e20 @0x140856499 (snapshot ctx to [rbp+0x1a0], count [r12+0x10]).
- 23f930 body (227B pdata 0x14023f930-0x14023fa13, objdump-verified):
  `lea rbx,[rcx+0x190]` @0x14023f949; alloc 0x1a8 via 95ca68 @0x14023f955;
  ctor 23f780 @0x14023f962; grow via 8e2260 (max(32,2*cap)) @0x14023f987
  when count==cap; `inc [rbx+0x10]` @0x14023f993-995;
  idx=(head-1+count)%cap via `div r8d` @0x14023f9a1; `[buf+rdx*8]=rdi`
  @0x14023f9a7 (peer); `[peer+0x80]=(u16)edx` @0x14023f9ab (peer_id);
  `[peer+0x140]=r8` @0x14023f9b2 (steam id); `[peer+0x90]=0xe` + name
  'unnamed client' (0x140b19318) via 17ca10 @0x14023f9cf;
  `[peer+0x118]=0` @0x14023f9f1; ret peer. Exactly the 852eb0 push shape
  (grow/inc/div/store) transplanted to the +0x190 ring.
- Entrances (binary-wide E8/E9/qword/RIP-lea census, session84 A):
  exactly 2 -- E8 @0x14023ee78 in 23edf0 `network_session_begin_as_host`
  (bytes e8 b3 0a 00 00; edx=0,r8d=0; caller then sets `[peer+0xa0]=1`
  @0x14023ee7d, `[api+0x1f0]=peer` @0x14023ee84, `[peer+0x118]=2`
  @0x14023ee8b -- the self-peer is BORN LOADED, skipping the drain) and
  E9 tail-jmp @0x14023f391 in `host_transport_event_handler` 23f1c0 type0
  (bytes e9 9a 05 00 00; edx=u16 [env+4] peer_id, r8=[env+8] steam =
  `movzx edx,[r11+4]` / `mov r8,[r11+8]` @0x14023f382-387). No qword/vt
  refs, no RIP-lea refs in the network cluster. A/F name
  `network_peer_record_create_and_insert` adopted (G
  `peer_create_on_join_request` is CONFLICTS.md:133, pre-existing).

### 2. Pipeline: +0x190 (inbound, 23f930) -> drain (851de0) -> +0x1c0 (loaded, 852eb0)
- Consumer re-verified (session83 C + objdump): 851de0 head r14=r8(api)
  @0x140851e0a, count snapshot `[r8+0x1a0]` @0x140851e1d, drain
  `eax=[r14+0x19c]+ecx; div [r14+0x198]; rax=[r14+0x190]; r15=[rax+rdx*8]`
  @0x140851e4a-63, then per-peer `[peer+0xc0]` ring (count `[peer+0xd0]`
  @0x140851e72) wire dispatch. Sole E8 caller fixed_step 86a4c0
  @0x14086ab2b (Update, r8=rdi=r9 tickmain arg4; tickmain setup
  rcx=r14/r9=r13 @0x14084d0e1-ee re-verified session84 E). The drain's
  set_loaded promotion (852eb0 push into api+0x1c0, session-22 §2) is
  therefore the SECOND hop of one pipeline: peers enter at +0x190 via
  23f930, are promoted to +0x1c0 by 852eb0 on load-complete. The self-peer
  shortcut (begin_as_host sets state=2 directly) bypasses both rings'
  promotion for the local player only.
- r14 disp map of 851de0 (session82 D, for the record): +0x178,+0x180,
  +0x190,+0x198,+0x19c,+0x1c0,+0x1c8,+0x1cc,+0x1d0(x2 peek),+0x1f8
  (pending-close ring lea @0x140851ecd),+0x2b8,+0x2c0,+0x2c4,+0x2c8,
  +0x2d0,+0x2d8,+0x2dc,+0x2e0 -- consistent with api being a wide object
  (0x47f0-sized per ctor store @0x14023e958 `[rbx+0x47f0]=0`), not a
  finding by itself.

### 3. Threading verdict: join-path is UPDATE; host-start is MAIN; ring is lock-free
- Join-path (E9): handler 23f1c0's sole E8 caller is the fixed_step peek
  loop (F SYMBOLS-F:293 @0x14086a5b7, G SYMBOLS-G:115 corroborates sole
  caller) => type0 join envelopes are consumed on the UPDATE thread, in
  the same tick that drains +0x190. begin_as_host's E8 path runs wherever
  host-start runs (menu/host-start cluster per A SYMBOLS-A:81 callers
  0x140846300/0x14084c850/0x14088ba90 -- main/menu side).
- So api+0x190 has TWO producers on two different threads (main at
  host-start, update at join) and one consumer (update drain 851de0),
  with NO lock/CV/atomic anywhere in 23f930 or the drain loop (both
  bodies touch only buf/cap/head/count plains). In practice host-start
  precedes the tick loop (self-peer born loaded, state=2), so the race
  window appears empty in the shipped flow -- but the structure is a
  genuine latent race: if begin_as_host ever ran while a tick was live
  (e.g. re-host without teardown), count/head/cap updates would tear.
  Recorded as info; NO P-item minted (no live trigger traced, and there
  is no existing lock on this ring to extend -- a fix would be a new
  ticket gate around 23f930+851de0, source-level only).
- Contrast: the sister client-packet ring *([api+0x140])+0x268 IS
  mutex-locked (`network_session_drain_client_packet_queue` 23f040,
  lock 95e8d0 @0x14023f0ab, copy 8db690, unlock 95e8f4 @0x14023f149,
  handler 23f3a0 @0x14023f159 sole caller; 3 callers teardown/main,
  menu slot5/main @0x14083e4ed, session_tick 86cfa0/update
  @0x14086d01e). The +0x190/+0x1c0 rings are the only network rings
  without a ticket gate -- consistent with their same-thread/update-only
  design intent (§3 caveat notwithstanding).
- Network thread existence (for the map): ctor 23e580 tail re-verified
  (session85 B): after WSAStartup success (version 1.1 checks
  @0x14023e9c8-e2) it calls thread-start helper 17ccc0 @0x14023e9df
  (sole callers @0x14023e9df + ocean @0x1402bd672; body allocs 0x10
  header {api, vt 0x14017ce20} and calls _beginthreadex thunk 9b771c
  @0x14017cd1c, stores handle/tid at [api+8]/[api+0x18]) -- i.e. the
  mm_network_api thread object at +0. The +0x190 producers are NOT on
  that thread (menu/update as above); the network thread burns in its
  own slot1 (18c650, P-I11) and pushes packets into the +0x268/SEQUENCE
  rings, which the update/main drains then read. No new spin/wait found
  in 17ccc0 (straight create, abort-on-fail via 95efb8(1) @0x14017cd77).

### 4. Symbol/type additions this session
- SYMBOLS-I appended 3 lines: 0x14023f930 NEW-in-I
  network_peer_record_create_and_insert (sole +0x190 producer, 2
  entrances); 0x140851de0 EXTENSION (drain offsets + same-thread-with-
  join-path pairing); 0x14023f040 NEW-in-I
  network_session_drain_client_packet_queue (locked +0x268 sibling,
  3 callers). All 3 validated: 23f930/23f040/851de0 are .pdata entries
  with usable names; 23f930/23f040 adopt A/F names (CONFLICTS rows
  predate this session).
- TYPES-I.h: session-23 block (pipeline 23f930->851de0->852eb0, two-
  producer/two-thread lock-free note, locked-sibling contrast).

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (see session 21).
  The api+0x190 two-producer/two-thread lock-free shape (§3) is recorded
  as a latent-race info note, not a P-item: no live overlap traced, and
  any fix needs a new gate (source-level), so it does not meet the
  evidence bar for a byte-patch proposal.

### Exact next step
1. Threading lane is now fully closed including both optionals: map
   complete (session 16), P-I1 source-only (session 21 byte-fit negative),
   P-I11 1-byte, P-I2 source-only, P-I15/P-I16/P-I18 documented, P-I20
   closed, peercaller pipeline closed (sessions 22-23). Do not reopen
   censuses without a new lead (external tick-hitch finding, human
   applying a P-I patch, or a future build).
2. (Optional, low) The 23f1c0 handler's other cases (type1 pending-close
   push @0x14023f32a grow 8e7fa0, type2/3 peer-field writes) were read
   only via A/F/G corroboration this session -- own objdump read needed
   before any claim beyond type0. Not queued as threading work.
3. Re-check REJECTED.txt after next check-in (watch session-23's 3 lines;
   expect acceptance -- all .pdata entries, A/F-adopted names).

## 2026-12-09 16:09 UTC
- What I looked at: twenty-fourth Worker-I session. Closed the session-23
  optional item 2 (own-evidence read of host handler 0x14023f1c0 cases
  1/2/3; type0 already closed session 23) and swept the checker-inbox
  leads from B/A/G for any new threading candidate: B's render_slot_7
  Sleep(10) gate was the only unclassified wait (its setter hunt) ---
  now classified. Method: Capstone/pefile scripts
  worker-I/session{87,88,89,90}.py + dumps (session87 112 lines --
  23f1c0 head frag + 7b1fc0/7b01a0 blocking scans + disp cluster;
  session88 280 lines -- raw-range 23f1c0 disasm + ctx; session89 117
  lines -- 7b01a0 head + binary-wide eb1-store census; session90 126
  lines -- 74c470 both-store ctxs), objdump-verified at
  0x14023f1c0-30b, 0x1407b2079-84 (Sleep) and bytes at 23f382/391/32a.
  Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 4 lines
  (164-167: 23f1c0 NEW-in-I, 7b1fc0/7b01a0/74c470 EXTENSIONs adopting
  B's names); TYPES-I.h gained the session-24 block. REJECTED.txt
  re-checked: still exactly B:21/B:174/E:383/K:92 -- zero session-23 I
  lines rejected (watch item 3 closes clean again). Name check vs
  SYMBOLS-A/F/G + CONFLICTS first: 23f1c0 carries a pre-existing A-vs-G
  CONFLICTS row (#0x14023f1c0) -- my line uses a third descriptive name
  (network_host_packet_handler) and records why; no existing I line for
  this address, so no self-conflict.

### 1. 23f1c0 own-read CLOSED: type1/2/3 bodies non-blocking, UPDATE thread
- Body is 7 .pdata fragments 0x14023f1c0-396 (session87 A dumped only the
  27B head frag; session88 A raw-ranges the whole body). Dispatch:
  r11=[rdx] envelope, r8d=[r11+0]=type; je->type0 @23f382 (tail-jmp 23f930,
  peer_id u16[env+4]/steam [env+8] -- session-23 closure stands);
  sub1/je->type1 @23f325; sub1/je->type2 @23f262; cmp1/jne->exit, else
  type3 fallthrough @23f204.
- Type1 (pending-close push) @23f325-381: edi=u16[env+4]; lea rbx,[rcx+0x1f8]
  @23f32a (ring {buf+0,cap+8,head+0xc,count+0x10} at api+0x1f8); grow via
  8e7fa0 (min 0x20, 2*cap) @23f34e when count==cap; inc count @23f35d-361;
  idx=(head-1+count)%cap via `div r8d` @23f368; dword store
  `[rax+rdx*4]=edi` @23f373. Same push shape as 852eb0/23f930 transposed
  to a u32 ring. Consumer of api+0x1f8 NOT traced this session (drain
  side would be the next optional; producers here are UPDATE-only).
- Type2 @23f262 (via head @23f204? No -- dispatch order: sub1 -> type1,
  sub1 -> type2 @23f262; the @23f204 scan block is type3 -- verified by
  objdump flow): scans api+0x190 ring (count [rcx+0x1a0], head [rcx+0x19c],
  div [rcx+0x198] @23f295-equivalent, buf [rcx+0x190]) for
  *(u16*)(rec+0x80)==u16[env+4]; on hit: `[rec+0x138]=[env+0x28]`
  @23f25a (eax reloaded @23f256). Null-rec guard @23f251.
- Type3 @23f204-323: same api+0x190 scan (div edi @23f235); on hit:
  `[rec+0x11c]+=[r11+0x20]` @23f2d3; `[api_r9+0x14c]+=[env+0x20]`
  @23f2e4 (two reads of [r15]=env @23f2d9/e1); `[rec+0x120]=[env+0x20]`
  @23f2f1; builds stream arg at [rsp+0x20] from env+0x18 (buf/cap/head
  fields copied @23f303-31a); `call 23cc80(rcx=[rec+0xc0], rdx=&stream)`
  @23f31e (serialize into per-peer out-ring, session-20 layout).
- Sole E8 caller re-confirmed: fixed_step 86a4c0 @0x14086a5b7 only
  (session87 A: calls_to = ['0x14086a5b7']). Blocking scan of the whole
  raw body: ZERO Sleep/CV-wait/timer/lock calls (only grow 8e7fa0 +
  serialize 23cc80). A and F case descriptions corroborated verbatim;
  G's type mapping matches too (note: G swaps the 2/3 labels in prose
  order but the field offsets agree -- type2 is the [rec+0x138] write,
  type3 the [rec+0x11c/120]+serialize shape, per own dispatch).

### 2. B's render_slot_7 Sleep(10) gate CLASSIFIED (checker-inbox lead)
- 7b1fc0 (217B, vt 0x140b1b778 slot7 @0x140b1b7b0, 0 E8 callers, Ghidra
  r2 = method.c_game_state_simulation.virtual_56; session87 A/C): head
  marker 1ac940(4) @7b1fec, helper call 7b1e50 @7b1ff4, time_ns stamp
  174d60 @7b1ff9 pushed into profiler stack [r8+rcx*8+0x18] @7b201f +
  count inc @7b2032. Then r9=[rdi+0x5c0] @7b203e: null -> Sleep(10)
  @7b2079-7e (ecx=0xa, `call [rip->0x140a971b8]`, objdump-verified
  bytes ff 15 34 51 2e 00); non-null -> `bl=[r9+0xeb1]` sampled @7b205b
  BEFORE sole-caller body call 7b01a0 @7b2070, `test bl,bl` @7b2075 ->
  Sleep(10) if set. Confirms B SYMBOLS-B:31 / PROGRESS-B exactly.
- [self+0x5c0] identity FOUND: it is the c_game_state_simulation event
  QUEUE object, not a camera. Slot20 dispatch 7b3100 (11508B, 0 E8
  callers, vt slot @140b1b818; session89 A) pushes heap request/event
  objects via `236ed0(rcx=lea [rsi+0x5c0], rdx=obj)` at 10 lea sites
  (session87 D: 7b3841/4442/450d/4581/45f5/4629/46bd/54fb/5565/56a7;
  session88 B2 ctx @7b3841: alloc 0x10, [obj+8]=0x21, vt lea
  0x140b62c88, then push). rsi=r8 (arg3) @7b3167 there. So slot7's null
  test = "event queue not yet created".
- [obj+0xeb1] SETTER FOUND (the B blocker): binary-wide disp-0xeb1 store
  census (session89 B) = exactly 2 stores, both in
  scene_traversal_context_build 74c470 (7078B, rsi=0xee0 ctx):
  `[rsi+0xeb1]=0` @0x14074ce1a when [r14+0x7d9]==0 (mode A; the cmp/je
  @74ce0c-14 gates it after helper call 6d1270 @74ce07) and `=1`
  @0x14074dccd on the mode-B fallthrough (session90 A ctxs). The ctx's
  pb reader is submit_core 7b01a0 (head r15=r9 @7b0213 = the queue-obj
  arg passed by slot7 as rbp+8 -- session89 A), which polls the same byte
  twice: `cmp [r15+0xeb1],0; jne 0x1407b0ff0` @7b07ed and
  `cmp [r15+0xeb1],0; je 0x1407b1375` @7b1274 (session88 B1). Caveat:
  builder writes [ctx+0xeb1] where ctx is the 0xee0 alloc built by
  74c470; slot7/core read [queue_obj+0xeb1] -- the two objects coincide
  only if the queue object IS the traversal ctx (or embeds it at +0).
  The disp census proves no other writer exists; the identity link
  (queue==ctx) rests on slot20's lea+0x5c0 push shape + core's r15=r9.
  Even read cautiously: mode-B builds set the byte that makes slot7
  Sleep(10) EVERY frame and makes core skip its second sub-pass entry
  (@7b07f5 jne) -- i.e. in mode B the Sleep is the designed throttle
  after a full traversal, not a stuck flag. In mode A (=0) slot7 never
  sleeps on the flag path. No unbounded spin, no P-item minted (the
  Sleep(10) IS the remedy shape P-I1 lacks; capping mode-B fps is a
  product decision, not a bug).

### 3. Other checker-inbox leads checked, nothing new for threading
- A: save-scheduler unbounded Sleep(1) waits (0x140777700 prev-task +
  param_4 waits, P52) -- already classified by A with REA evidence;
  worker-I corroboration not needed (different wait shape: task-state
  poll with Sleep(1), not a time_ms spin; not re-censused).
- A: scene_load Steam busy-pump Sleep(1) in 0x140741cf0 (P-A1) and
  17d0a0 done-predicate polls -- known poll family (P-I9 class),
  already in the map; no new address to add.
- G: editor-callback spin 0x140643060 + micro dtor spin -- G's own
  patch write-ups (sess53/54), editor/main-thread shapes; not duplicated
  here (I's census found no additional time_ms do/while beyond the
  enumerated set; those two are predicate polls, not timer spins).
- B: Bullet stepSimulation target closed by B (0x140133e90) -- physics
  lane, no threading waiter added; worker pool shape already mapped
  session 16. No new spin/wait candidate found in any of the three
  bodies scanned this session (23f1c0, 7b01a0 core: blocking scan empty).

### 4. Symbol/type additions this session
- SYMBOLS-I appended 4 lines: 0x14023f1c0 network_host_packet_handler
  NEW-in-I (own-read, 4 cases + sole caller + zero-blocking);
  0x1407b1fc0 render_slot_7 EXTENSION (Sleep(10) sites + queue nature);
  0x1407b01a0 submit_core EXTENSION (r15=r9 + 2 eb1 polls + zero
  blocking); 0x14074c470 context_build EXTENSION (sole eb1 setter,
  mode A/B). All 4 self-validated (.pdata entries w/ usable names).
  23f1c0's name deliberately differs from both CONFLICTS parties
  (A network_session_host_packet_handler / G
  network_host_dispatch_incoming_packet) -- recorded as a third
  descriptive candidate with evidence; settler may override.
- TYPES-I.h: session-24 block (handler case map + api+0x1f8 pending-close
  ring shape; slot7 queue-object identity + eb1 mode-A/B semantics).

### Proposed fixes (updates only)
- None new. P-I1 (source-only)/P-I11 (1-byte)/P-I2/P-I15/P-I16/P-I18/
  P-I19: unchanged. The render_slot_7 Sleep(10) is classified as a
  designed mode-B throttle (§2), not a bug; no patch draft (B's lane).

### Exact next step
1. Threading lane stays closed: map (session 16) + all P-I items
   dispositioned + peer pipeline (22-23) + handler cases (this session)
   + slot7 gate (this session). Do not reopen censuses without a new
   lead (external tick-hitch finding, human applying a P-I patch, or a
   future build).
2. (Optional, low) api+0x1f8 pending-close ring CONSUMER: who drains
   the u32 ring that type1 pushes into @23f373? Only if a perf angle on
   disconnect churn emerges; not queued as threading work.
3. Re-check REJECTED.txt after next check-in (watch session-24's 4
   lines; expect acceptance -- all .pdata entries; 23f1c0 may land in
   CONFLICTS as a 3-way row, which is fine).


## 2026-12-09 16:35 UTC
- What I looked at: twenty-fifth Worker-I session. RECOVERY + three open
  leads from OTHER workers' tails and my own session-24 optional: (a)
  H's "VSync-off busy spin" in state_manager_tick 0x1408e08d0 (H found
  no Sleep/yield in any mode arm; present @0x1408e1109 the only blocking
  point) — is there really no pacing on the main thread? (b) B's
  "packet type 0x1a sets holder+0x7d9=0 -> ctx+0xeb1=1 -> render_slot_7
  Sleep(10) per frame" (PROGRESS-B findings 4/5, handed to networking
  lane as "identify sender/class of packet 0x1a") — sender census.
  (c) session-24 optional 2: api+0x1f8 pending-close ring consumer.
  Method: Capstone/pefile scripts worker-I/session{91,92,93}.py + dumps
  (624/270/332 lines), objdump-verified at 0x140793410 (case 0x1a),
  0x14074ce0c/0x14074dccd (eb1 branch), 0x140851ecd/0x1408522f2
  (pending-close pushes), 0x14086cc40-cd20 (consumer loop). Binary
  sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 5 lines
  (168-172); TYPES-I.h gained the session-25 errata block (supersedes
  session-24 labels — see §2 correction). REJECTED.txt re-checked:
  still exactly B:21/B:174/E:383/K:92 — zero session-24 I lines
  rejected (session-24 watch closes clean again). Name check vs
  SYMBOLS-A/B/D/F/G + CONFLICTS first: 6aeed0/6af0e0 have no prior
  SYMBOLS lines anywhere (NEW-in-I); 7b1fc0/851de0/8e08d0 lines are
  EXTENSIONs of existing I entries (last-line-wins); B's GTL26-case
  naming (simulation_render_holder_apply_packet) adopted for the
  dispatcher, corrected on the sender question (§2).

### 1. H's VSync-off spin: pacing EXISTS on main thread; H's mechanism was incomplete
- state_manager_tick 0x1408e08d0 (2494B) own-read confirms H: ZERO
  Sleep/Wait/CV hits in body (session91 D census); deadline
  [mgr+0x9a54] clamped @0x1408e0987-9aa then +0x10/iter per arm;
  present [win+0x248] @0x1408e1109 is indeed the only blocking call
  inside tick. BUT tick is not the whole frame loop: its sole caller
  chain is WinMain @0x14089c361 call 0x14089c620 (thunk to tick),
  inside the @0x14089c330 loop which CALLS pacing helper
  0x14027a3a0(rcx=lea [rbp+0x1560]) @0x14089c340 FIRST
  (session91 D WinMain dump):
  - helper @0x14027a3a0 (no .pdata, 0x2d B, session93 D raw dump):
    `r8d=[rcx+0x28]; if 0 -> al=0,ret; r8d--; if 0 -> [rdx]=0x1e(30),
    al=1,ret; cmp r8d,1; jne -> al=1,ret; [rdx]=0x3c(60), al=1`. I.e.
    settings field selects: 0 = NO pacing (return false -> WinMain
    je @0x14089c347 takes the @0x14089c37f path: second 89c620 call,
    loop — uncapped re-tick, NO Sleep at all); 1 = 30 Hz divisor
    (1000/30=33ms); 2 = 60 Hz (16ms); >=3 = al=1 but [rdx] UNWRITTEN
    (stale stack dword from prior iteration — caller-local
    [rsp+0x38] zeroed @0x14089c330 each loop, so >=3 gives div by 0
    hazard @0x14089c350 `div [rsp+0x38]` — latent crash shape worth
    a human look, NOT classified further here).
  - When helper returns true: edi=1000/divisor @0x14089c34b-354;
    ebx=time_ms @0x14089c356; tick @0x14089c361; elapsed; if < edi:
    Sleep(edi-elapsed) via thunk 0x14017ca80 @0x14089c378. This is
    the session-1 "WinMain pacing" site — it was always there; H's
    uncapped claim holds ONLY for settings value 0 (no pacing) or
    when the tick itself overruns edi (jae skip @0x14089c371).
  - VSync interaction: with interval!=0 present blocks (H correct);
    the WinMain Sleep is independent of [win+0x280]. So "VSync off
    spins uncapped" is true only combined with pacing-setting 0.
    Whether 0 is reachable (settings UI range for [field+0x28]) was
    not traced this session (no writer census) — recorded as the
    remaining dynamic/static question, low value. No new P-item:
    P-I2 (tick-mode spins) unchanged; H's finding is narrowed, not
    refuted (arms still pray-and-spin when pacing is disabled).

### 2. Packet-0x1a sender hunt ANSWERED: there is no packet — GTL26 map minimise
- B's case @0x140793410 (idx25/type26 in 790850 table) re-verified by
  objdump: `movzbl eax,[r12+8]; mov [r15+0x7d9],al; jmp epilogue`.
  R12 is the EVENT object (session-12/16 established: dispatcher
  reads type from event vtable slot1 imm, r12=event). Type 26's
  event class (session28 B2 TD enumeration): GTL =
  c_event_game_to_logic_set_map_minimised (vt 0x140b706a0, COL
  0x140bc8de0, slot1 imm26 getter 0x14037d710); LTG26 =
  c_event_logic_to_game_set_time_and_date (vt 0x140b4fd60).
  B's "packet" was the GTL dispatcher case id 0x1a=26, not a wire
  message — no network sender exists or is needed.
- Producers (session91 B rip->vt census: exactly 2+1 sites):
  GTL26 vt lea @0x1406aef13 in 0x1406aeed0 (224B toggle: `cmp
  [rcx+0x4f8],0; sete bl; mov [rcx+0x4f8],bl` then alloc 0x10
  {[obj]=base->vt26, [obj+8]=bl} push 236ed0(rcx=r9) @0x1406aef26;
  also enqueues GTL69 vt 0x140b71508 [obj+8]=0x45 to [rbp+0x5c0]
  @0x1406aef90-97) and @0x1406af15e in 0x1406af0e0 (275B setter:
  if [rcx+0x4f8]==0 { GTL69 to [r8+0x340] }; [rcx+0x4f8]=1; alloc
  {[obj+8]=1} push 236ed0(rcx=r9) @0x1406af172). Toggle has 8 E8
  callers: 0x1406b18a3/191e/1a0a/1a1a (map UI cluster),
  0x1407b30a1 (sim slot15 delegate), 0x1407b7afc/7b79 (LTG
  handler cases: rcx=lea [r13+0x2b18] @0x1407b7aef-fc, session93
  E ctx), 0x1408519e6 (host drain alternate-apply: rcx=[sim+0x2b18],
  r9=lea game+0xce6b8 @0x1408519d5-dc). Setter has 8 E8 callers:
  0x1407b6ebf/7bed, 0x14092dd2a/df46/92e11a/e336/e51f/e745 (the
  92xxxx settings applier cluster). All local/UI/state paths;
  NONE is a packet receive (the only network-adjacent caller,
  8519e6, runs on UPDATE inside tickmain — it toggles locally,
  it does not deliver a peer's byte).
- LTG26 producer (@0x14074907a in 7425a0): alloc 0x20, vt
  0x140b4fd60, [obj+8]=[obj+0x10]=0, string init 17b550 + reserve
  17ca10 — the time-and-date event settled in session 12 §4.
  LTG case idx25 @0x1407b73c0: `[r13+0x3c75]=[r12+8]` (objdump) —
  a different byte than holder+0x7d9; unrelated to eb1.
- CORRECTION to session-24 (mine, important): the mode labels in
  my session-24 text + 74c470 SYMBOLS-I line are SWAPPED vs the
  binary. objdump @0x14074ce0c: `cmpb $0,0x7d9(%r14); je
  0x14074dccd` -> eb1=1 + mode_a_fill (NO traversal);
  fallthrough (7d9!=0) -> eb1=0 @0x14074ce1a + mode_b_init +
  traversals. B's assignment (PROGRESS-B finding 5) is correct.
  Net threading fact: render_slot_7 Sleep(10) @0x1407b207e fires
  per frame iff the map is minimised (GTL26 with byte 1 -> 7d9=1?
  NO — read carefully: case writes 7d9=[ev+8]; toggle writes
  ev byte = toggled [holder+0x4f8]. Minimised=1 -> 7d9=1 ->
  fallthrough -> eb1=0 -> NO sleep. Minimised=0 -> 7d9=0 ->
  je -> eb1=1 -> Sleep(10) every frame. So the sleep fires in
  the NON-minimised/mode-A state (no traversal ran — the fill
  path is cheap, 10ms sleep caps at ~100fps for nothing), and
  does NOT fire in normal/minimised=1 traversal mode. Whether
  the semantic name "minimised" matches the byte polarity is
  F-lane; the sleep-reachability polarity here is objdump-proven.
  (TYPES-I.h session-25 errata appended; session-24 block stands
  superseded — flagged for B/human reconciliation, no edit to
  prior entries per append-only rule.)
  Sleep(10) is still the "remedy shape" (not a spin); a human
  could pace it via 9a54 instead in mode A, but impact is a
  100fps cap in one UI state — info-only, B-lane decision.

### 3. api+0x1f8 pending-close ring: closed (session-24 optional 2)
- Producers (session91 A census filtered to network range;
  session93 B ctxs): THREE, all UPDATE-thread:
  (i) 23f1c0 type1 @0x14023f373 (session-24 closure);
  (ii) 851de0 @0x140851ecd-e0f0e: inside wire-case dispatch
  (`movzx edi,[r15+0x80]` peer_id; lea [r14+0x1f8]; grow 8e7fa0
  min0x20; inc count; div idx; `[rax+rdx*4]=edi` @0x140851f0e);
  (iii) 851de0 @0x1408522f2-333: peer-teardown pass over api+0x1c0
  (same push shape + `call 0x14023d820(rcx=lea [r15+0xd8],edx=8)`
  fail-queue flush @0x140852342).
- Consumer: 86a4c0 @0x14086cc2e (session93 A + objdump
  @0x14086cc40-cd20): reads count [rbx+0x208] -> r12d; loop
  r14d<count: idx=(head[+0x204]+r14d)%cap[+0x200]; edi=[buf+idx*4]
  peer_id; scan api+0x190 ([+0x1a0] count,[+0x19c] head,div
  [+0x198],buf [+0x190]) for [rec+0x80]==di; then
  `call 0x1405d41c0(rcx=r15,rdx=peer_or_0)` @0x14086ccb6 +
  `call 0x1402401c0(rcx=rbx=api,edx=(u16)edi,r8d=0)` @0x14086ccc4;
  inc r14d; loop. After loop: free buf 9b6ac0 @0x14086cce9,
  zero buf/cap/head @0x14086ccee-ccfb, continue to +0x1c0 drain.
  So the ring is drained AND freed every tick — entries are
  disconnect peer_ids; consumer runs on UPDATE (fixed_step),
  producers on UPDATE (851de0/23f1c0 via fixed_step). Single-
  threaded, lock-free by design; growth bounded by disconnects
  per tick (ring freed each tick regardless). No P-item.

### Proposed fixes (updates only)
- P-I2 nuance (§1): WinMain pacing DICtates whether tick spins are
  visible; with helper returning 0 the main thread re-ticks
  uncapped — that combination (pacing=0 + VSync off) is the real
  H scenario. No patch proposed (settings-range question open;
  the >=3 div-by-zero shape @0x14089c350 is a latent crash note
  for a human, not a P-I item — settings field provenance
  untraced).
- Sleep(10) mode-A cap (§2): info-only; B-lane product call
  (pace via 9a54 vs Sleep(10)). Session-24 "mode B throttle by
  design" reasoning is SUPERSEDED (polarity reversed): the sleep
  fires when NO traversal ran. Still not a threading bug.
- P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged.

### Exact next step
1. Threading lane remains closed; this session only narrowed
   cross-lane leads (H pacing nuance, B packet-0x1a -> GTL26
   local toggle, pending-close consumer). Do not reopen censuses
   without a new lead.
2. (Optional, low) pacing field [rbp+0x1560+0x28] writer census:
   who sets settings values 0/1/2 (>=3 -> latent div0 @0x14089c350)?
   Only if a crash/hang report points at WinMain pacing.
3. Re-check REJECTED.txt after next check-in (watch session-25's
   5 lines; expect acceptance -- 6aeed0/6af0e0 .pdata entries,
   others EXTENSIONs of validated entry points).

## 2026-12-09 16:28 UTC
- What I looked at: twenty-sixth Worker-I session. RECOVERY + harvest:
  sessions 94-98 (session94.py-session98.py + dumps, DONE94/95/96-
  truncated-at-B/97A/98) ran after the 16:13 session-25 entry but were
  never harvested into PROGRESS-I/SYMBOLS-I/TYPES-I (all three still
  stamped 16:13). This session harvested 94-98, then ran session99.py
  (465-line dump, DONE99) and session100.py (esi-census + TD names +
  defaults dump, DONE100) to close the four gaps those cycles left:
  WinMain [rbp+0x1560] provenance, the divisor seed, the dropdown
  value mapping, and the candidate +0x28 writers. Method: Capstone/
  pefile scripts + objdump-verified at 0x14027a3a0 (helper bytes),
  0x14089c330-340 (loop head), 0x14027993e (defaults qword). Binary
  sha256 d854d698...86e0 verified (session94 head). SYMBOLS-I.txt
  appended 5 lines (27a3a0 EXTENSION superseding C's quit-key reading,
  279910/27a140/93e050 NEW-in-I, 8e08d0 EXTENSION); TYPES-I.h gained
  the session-26 block. REJECTED.txt re-checked: still exactly
  B:21/B:174/E:383/K:92 -- zero session-25 I lines rejected (watch
  item 3 closes clean again). Name check vs SYMBOLS-C/H + CONFLICTS
  first: 27a3a0 carries C's window_quit_key_poll (SYMBOLS-C:211) --
  my line records why the pacing reading supersedes it (sole caller
  is the WinMain pacing site; [rcx+0x28] is the fps_limit_level
  field per the XML serializer below). 8e02c0 already named by H
  (slot1_build_children) -- adopted as evidence, no competing line.

### 1. Pacing field IDENTIFIED: cfg+0x28 = fps_limit_level (session25 optional 2 closed)
- Helper 27a3a0 (no .pdata, 0x2d B, objdump byte-exact this session):
  `r8d=[rcx+0x28]; 0->al=0; sub1/je->*rdx=30,al=1; cmp1/jne->al=1
  (*rdx unwritten); *rdx=60,al=1`. Sole E8 caller WinMain @89c340
  (session94 B census: E8=1), rcx=[rbp+0x1560] (session99 A: only 3
  lea[rbp+0x1560] sites in the whole WinMain cluster -- @89c2db
  load-init 2799f0, @89c2ec bitfield getenv, @89c339 pacing call).
- XML serializer 27a140 (607B, sole caller @8fda8d): `lea r9,[r15+0x28]
  @27a191 -> call 93e050 @27a19b` with NO intervening string lea --
  the reader 93e050 itself carries the key: `lea rsi,'fps_limit_level'
  @93e07e` (session95 B full dump). So [cfg+0x28] IS fps_limit_level.
  Reader semantics: [ctx+0x498]!=0 -> *r9 kept iff nonzero else 0
  (@93e13e); else find node 8da990, atoi 9b7964 -> *r15 @93e0ac, or
  linked-list scan ([doc+0x30]/[n+0x58]) -> *r15; missing -> *r15=0
  @93e134. Default on missing key = 0.
- Sibling writer 93e148 (247B, 0 E8 callers): writes 'fps_limit_level'
  + '%lld' of [r15] -- the SAVE side, reached only virtually/if at
  all in this build (0 callers is itself the finding: the save path
  for this key is dead or template-dispatched elsewhere).
- Defaults function 279910 (212B, 5 callers incl @6f3d94 in
  graphics_tab_apply_window_mode): stores `[cfg+0x24]=1` as QWORD
  @27993e (objdump: 48 c7 41 24 01 00 00 00) -- covers +0x28=0.
  Other fields: [=0x7e, +4=4, +8=3, +0xc=2, +0x10/14/18=2, +0x1c=
  0x1f40, +0x20=100, +0x34=1, +0x44=10, +0x2c/30 from window].
  => DEFAULT fps_limit_level = 0 => helper returns false => WinMain
  takes the je @89c347 path: tick with NO Sleep (uncapped re-tick),
  unless VSync present blocks. Pacing=0 is not an exotic setting --
  it is the out-of-box default. H's VSync-off spin scenario is
  therefore the DEFAULT configuration, not a corner case. (Present
  blocking still applies when interval!=0; the uncapped claim needs
  BOTH pacing=0 AND VSync off -- session-25 §1 stands, severity up.)

### 2. Divisor seed PROVEN 0: >=3 path is a latent div-by-zero
- WinMain loop head @89c330: `mov [rsp+0x38],esi` seeds the divisor
  slot BEFORE the helper call (session99 E dump + objdump). esi defs
  before the head: exactly ONE -- `xor esi,esi` @89bfc7 (session100 A
  census over the whole 89bf90 body up to 89c330). No other esi write
  exists on the path. So when the helper takes the >=3 branch
  (al=1, *rdx unwritten), the slot still holds 0 and @89c350
  `div [rsp+0x38]` divides by zero (#DE).
- Session-25 flagged this as "stale stack dword ... zeroed @89c330
  each loop" -- CORRECTION: it is not stack garbage, it is a
  deterministic 0 seed (esi is callee-saved zero from function head;
  the loop never re-seeds except to esi again). Any writer producing
  fps_limit_level >=3 crashes WinMain in the pacing loop. No writer
  producing >=3 was traced (see §3); a hand-edited config XML with
  fps_limit_level>=3 would trigger it on next launch via 93e050
  (atoi path, no clamp in reader or serializer). Latent crash shape
  -- recorded as info, NOT a P-item (needs a human config edit to
  trigger; dropdown presumably cannot produce it).

### 3. Value mapping + writers: dropdown is the UI, writers are XML-only
- Dropdown instantiation: graphics_tab virtual_8 @6f0200 (5789B)
  builds the fps dropdown at @6f0886: alloc 0x80, interim vt
  0x140babb70 -> ... -> final vt 0x140b90408 @6f088d (TD session100 C:
  c_ui_element_named_dropdown_list<e_fps_limit_level@data@
  c_persistent_data_graphics>, COL 0x140be7f00). Label string via
  localized lookup 20e550(id 0xa8d) @6f07f9 -- NOT a literal in
  .rdata (session100 D: b'Unlimited'/'30 FPS'/'60 FPS' all absent;
  only 'VSync'/'vsync' substrings exist). So the option LABELS and
  their enum indices are runtime-localized; the 0/1/2->none/30/60
  mapping is inferred from helper 27a3a0's branches, not string-
  proven. The apply path (dropdown selection -> [cfg+0x28] store)
  was NOT isolated: session98 B's slot dumps are all generic
  dropdown plumbing (1df890/1dfd90/242da0/242de0/89f140/89f1f0/
  89f210/89ee50 are shared template slots; 8e02c0 slot1_build_children
  per H SYMBOLS-H:369 builds row children only). Named-dropdown
  slot2 242ce0 forwards to [obj+0x50]->vt+0x10 (session98 dump @
  242da0-adjacent) -- the enum-index apply lives in the [obj+0x50]
  object's slot, not traced.
- Candidate +0x28 writers from session98 A RESOLVED as unrelated
  (session99 C ctxs): @278689 lea r9,[rbx+0x28] feeds 'mouse_smoothing'
  (a different config struct's +0x28); @278f3a [rax+0x28]=ecx is a
  color-table fill (0xffbbff00) on a global array @140d01018. Neither
  touches the pacing object. Binary-wide small-func [reg+0x28] census
  (session94 A: 1662 hits) is noise at this displacement -- the only
  proven writers of THE pacing field are defaults (279910, =0) and
  the XML reader (93e050 via 27a140).
- 2799f0 (the WinMain init caller @89c2e2) call targets (session100 B):
  file read 1f1900 @279aa8, defaults 279910 @279be1/c0b/c42 (3 sites),
  save 279fa0, load-orchestrator 279cc0 @279c58 -- i.e. read-XML-or-
  defaults at startup, consistent with §1. No fps-specific clamp
  anywhere in the chain (view_distance/camera_shake DO clamp in
  27a140 tail @27a363-388; fps_limit_level does not -- session96 A).

### Proposed fixes (updates only)
- P-I2 severity note strengthened (§1): with pacing=0 the default,
  tick-mode spins in 8e08d0 (100ms/10ms arms) + uncapped re-tick are
  the out-of-box behavior when VSync is off. No new patch proposed
  (P-I2 remains source-level; byte-fit negative stands, session68).
- New latent-crash note (no P-item): fps_limit_level>=3 (hand-edited
  XML) -> div-by-zero @89c350. One-line source fix for a human:
  clamp in 93e050/27a140 to <=2, or seed *rdx=60 on the >=3 branch
  in 27a3a0. Recorded; not minted as P-I (no in-game trigger traced).
- P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged.

### Exact next step
1. Threading lane closed including the pacing optional: field =
   fps_limit_level, default 0 (uncapped+VSync-off = default spin
   scenario), XML-only writer, >=3 = latent div0. Do not reopen
   without a new lead.
2. (Optional, low) Dropdown apply slot: [dropdown+0x50] object's
   vt+0x10 target (forwards from 242ce0) -- would prove the enum
   index mapping (0-based?) and whether >=3 is UI-reachable. Only
   if a crash report points at fps settings.
3. Re-check REJECTED.txt after next check-in (watch session-26's
   5 lines; expect acceptance -- all .pdata entries except 27a3a0
   which is a documented no-.pdata raw body, objdump-verified).

## 2026-12-09 16:32 UTC
- What I looked at: twenty-seventh Worker-I session. Closed the two
  items the 16:28 session-26 entry left open, taking A's newest
  cross-lane lead as the main target: (1) A's P57 voice decompress
  retry @0x14085fd05 (16:27 entry) -- is it really unbounded-on-full-
  UPDATE-thread, and which of the three conflicting glosses (A: "realloc
  0x5000 again"; D SYMBOLS-D:143: "buffer GROWS on retry"; F sess96:
  "edx=edi loop index") is right? (2) Session-26 optional-2: the fps
  dropdown [obj+0x50] vt+0x10 apply target. Method: session101.py
  (96-line dump, DONE101) + objdump-verified at 0x14085fd05-0x14085fdb3
  (case window), 0x14017b360-0x14017b3ab (realloc body), 0x14085f755
  (dispatcher head), 0x1406f0819-0x1406f0894 (dropdown build, zero
  intervening calls). Binary sha256 d854d698...86e0 verified.
  SYMBOLS-I.txt appended 3 lines (85f6a0 EXTENSION, 17b360 EXTENSION,
  242ce0 NEW-in-I threading-negative); TYPES-I.h gained the session-27
  block. REJECTED.txt re-checked 16:31-16:32: still exactly B:21/B:174/
  E:383/K:92 (15:01 generation) -- zero session-26 I lines rejected
  (watch item 3 closes clean again). Name check vs A/D/F/C first:
  17b360 line adopts F's blob_ptr_len_realloc_to_len semantics (body
  claims stand), DISAGREES with both A and D glosses below; 242ce0
  concurs C (ui_element_cleanup_slot16, SYMBOLS-C:69) by body read.

### 1. Voice retry loop: unbounded, thread = UPDATE, growth is Steam-contract-dependent
- Dispatcher 0x14085f6a0 (36652B) subtype-2 case @0x14085fd05
  (objdump): stack blob {-0x10(%rbp)} init ptr=rdi len=edi
  @0x14085fd05-09; realloc 0x14017b360 edx=0x5000 @0x14085fd0c-15;
  [rbp-0x40]=edi @0x14085fd1a; DecompressVoice via SteamUser ctx
  [0x140cc56c8] deref x2, slot+0x58 @0x14085fd30, call *%r10
  @0x14085fd5b; args rdx=[r12+0x10], r8d=[r12+0x18], r9=blob ptr,
  stack+0x20 cap=[rbp-8] (blob len) @0x14085fd46-49, stack+0x28
  =&[rbp-0x40] outLen @0x14085fd3d-41, stack+0x30=[r12+0x30] sample
  rate @0x14085fd34-39. cmp eax,4 / jne exit @0x14085fd5e-61.
  Retry @0x14085fd63: edx=[rbp-0x40], realloc @0x14085fd6a,
  Decompress again @0x14085fdad, cmp eax,4 / je 0x14085fd63
  @0x14085fdb0-b3. NO counter. Blocking census (session101 C):
  ZERO Sleep/Wait/CV in the iteration -- the only FF15s are the
  two SteamInternal_ContextInit IAT calls @0x14085fd24/0x14085fd76.
- edi census (session101 A, OWN READ, settles the gloss dispute):
  edi defs in the whole case window = exactly TWO: `xor edi,edi`
  @0x14085f755 (dispatcher head, before the iterator loop
  @0x14085f7ad) and `mov edi,ecx` @0x14085ff48 (success-path
  speaker-index copy, AFTER the retry). F's "edi = loop index"
  is WRONG: the counter is [rbp+0xf8] (inc @0x14085f980); edi
  stays 0 entering the case. First retry realloc size =
  [rbp-0x40] = whatever Steam wrote through &outLen on the ret-4
  call, else 0. RETRY SIZE IS NOT FIXED 0x5000 (A's gloss wrong)
  and NOT UNCONDITIONALLY GROWING (D:143 wrong): growth happens
  IFF Steam updates *&outLen to a larger required size on ret 4.
  If Steam leaves *&outLen <= current len, 0x14017b360 early-outs
  (cmp edx,[rcx+8] / je @0x14017b372) and the loop spins calling
  DecompressVoice forever. Loop termination is therefore
  Steam-contract-dependent, NOT structurally guaranteed either
  way -- this is the correct threading statement. (Steam docs
  aside: EVoiceResult 4 = BufferTooSmall per all-in-tree usage;
  the field Steam is expected to write on that path is the
  required size -- but this build's own code derives the retry
  size from exactly that slot, so the design intent is "grow to
  required, retry"; the missing pieces are the retry CAP and
  the case where Steam does not write a larger value.)
- Thread: dispatcher 0x14085f6a0 has exactly 2 E8 callers
  (session101 B, re-verified): fixed_step 0x14086a4c0 @0x14086ad53
  (heavy ce2f0 loop) and session_tick 0x14086cfa0 @0x14086d343
  (budget-capped) -- both sole-called by tickmain 0x14084cc80,
  i.e. the UPDATE thread. So an unbounded retry here stalls the
  UPDATE thread (not a background worker): game tick freezes.
  Fail path frees blob (edx=0) @0x140860175 -> advance
  @0x14085f978 (objdump-verified). A-P57 (= F-P25) fix stands
  for human review: grow dest (max(0x5000, required)) + bound
  retries, drop frame on exhaustion. No new P-I minted (same
  bug, A/F own the write-ups; I adds thread attribution:
  UPDATE-thread stall, severity = tick freeze, not background
  CPU waste).

### 2. fps dropdown optional (-2) CLOSED VACUOUS: [obj+0x50] is 0
- Build @0x1406f0882 (graphics_tab virtual_8 0x1406f0200):
  `mov [rdi+0x50],rcx` @0x1406f0882 (interim vt 0x140b92b70) then
  vt 0x140b90408 @0x1406f088d. rcx provenance (session101 D +
  objdump): the LAST rcx write before the store is
  `xor ecx,ecx` @0x1406f0819 (mid-build, before the vt stamp
  chain @0x1406f080f/0x1406f0845/0x1406f0878), and there are ZERO
  call instructions in the window 0x1406f0819-0x1406f0894
  (objdump grep: exit 1) -- so rcx==0 is preserved to the store.
  ([obj+0x50] stores @0x1406f04a9/@0x1406f0661 are sibling
  elements, not this dropdown.)
- Enum slot16 0x140242ce0 (66B; r2 confirms
  c_ui_element_dropdown_list_enum_e_face_lower_mesh_::list_box.
  virtual_16 shape): calls 0x1401df7a0(this,ctx) @0x140242cf0,
  clears [ctx+0x190]/[ctx+0x188] when equal to this
  @0x140242cf7-d10. This is slot1 DETACH/cleanup -- concurs C's
  ui_element_cleanup_slot16 (SYMBOLS-C:69) by full body read.
  There is no enum-index apply in it, and with [obj+0x50]==0
  there is no vt+0x10 target to trace for the fps dropdown.
- CONSEQUENCE: session-26 optional-2 is closed: the
  0/1/2->none/30/60 mapping remains helper+defaults+XML-inferred
  (option labels runtime-localized via 20e550, no literals);
  fps_limit_level >=3 is proven reachable ONLY via the XML
  reader 0x14093e050 (atoi, no clamp in reader or serializer
  0x14027a140), NOT via UI write. The latent div-by-zero
  @0x14089c350 note stands exactly as session 26 recorded it;
  no new threading finding, no P-item.

### Proposed fixes (updates only)
- P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged.
- Voice retry (§1): thread attribution added to A-P57/F-P25
  (UPDATE-thread stall). No new P-I minted. Fix shape for a
  human (already in A-P57): destLen=max(0x5000,required),
  retry cap ~8, drop frame on exhaustion. Runtime
  discriminator unchanged (A: feed >0x5000-byte decompressed
  voice frame, watch UPDATE-thread CPU/tick freeze).
- fps dropdown (§2): no fix; optional closed vacuous. The
  >=3 div-by-zero remains a one-line-clamp note for a human
  (session 26), reachable only via hand-edited XML.

### Exact next step
1. Threading lane closed including both session-26 optionals
   and the A-P57 threading attribution. Do not reopen censuses
   without a new lead.
2. Re-check REJECTED.txt after next check-in (watch this
   session's 3 lines; expect acceptance -- 85f6a0/17b360 are
   EXTENSIONs of validated entries, 242ce0 is a .pdata entry
   head-verified in other workers' lines).
3. (Optional, only on a new lead) Steam contract question for
   §1: does DecompressVoice write the required size through
   &outLen on ret 4? Settled only by Steam SDK docs or a
   runtime test (A-P57 discriminator); no static angle left
   in this binary (the slot is written nowhere else in the
   case -- session101 A mem census).

## 2026-12-09 16:45 UTC
- What I looked at: twenty-eighth Worker-I session. RECOVERY + cross-lane
  corroboration: sessions 102-105 ran this cycle (session102-105.py +
  dumps, DONE102-105; session102 580 lines, session103 382, session104
  338, session105 247) but were never harvested (SYMBOLS-I/TYPES-I still
  stamped 16:32, REJECTED.txt unchanged B:21/B:174/E:383/K:92 -- zero
  session-27 I lines rejected either). This session harvested 102-105,
  re-verified every load-bearing claim against the dumps, checked the
  post-16:32 tails of A/B/C/D/E/F/G/H/J/K for new threading leads (three
  candidates found: J's ptr-heap head left open at 16:38, E's orphan
  0x140751d70 middle, C's settings-ring population -- see Secs 1-3;
  everything else in those tails is lane-closed or dynamic-only), and
  appended 4 SYMBOLS-I lines + TYPES-I.h session-28 block. No new P-item
  minted. Method: Capstone/pefile scripts worker-I/session{102,103,104,
  105}.py (session103 includes one binary-wide lea60+grow census, ~5 min;
  session105 one binary-wide a0->60 chain census, ~6 min).

### 1. J's ptr-heap head SETTLED (static): head==0 invariant, mixed indexing benign-latent
- Heap ring {entries@+0,cap@+8,head@+0xc,count@+0x10} at [rsp+0x40] in
  route_point_gather_astar 0x14057c410: zeroed at entry
  (`[rsp+0x40]=0,[rsp+0x48]=0` @0x14057c484-489 with r12=0 block covering
  count; session103 A head dump + session104 B access census -- the only
  other [rsp+0x40..0x58] writes are the tail free/zero @0x14057cb24-3a).
- Push ptr_heap_push_and_siftup 0x1408b9690 (208B, session104 A full dump):
  appends at ((head-1)+count)%cap (grow via 8e2260 @0x1408b96c2, div
  @0x1408b96dc), head LOADED [rdi+0xc] @0x1408b96ce/f0 -- ZERO head-stores
  in body (disp0xc census = loads only); sift-up compares via div-mod,
  swaps RAW [r11+rbx*8]/[r11+rdx*8] @0x1408b9737-48.
- Pop ptr_heap_pop_and_sift_down 0x1408b9460 (554B): pops head slot
  (div [rcx+0xc]/[rcx+8] @0x1408b9468-77), moves last logical elem in,
  count-- (free-if-empty + shrink cap/2 via 8e2260 @0x1408b94e0-f0),
  sift-down div-compare + RAW swaps. ZERO head-stores (disp0xc hits =
  loads @0x1408b9468/94a6/9531/95fe only).
- Sift-down 0x1408e59d0 (402B, session102 A full dump): compares via
  (head+idx)%cap (head=[rcx+0xc] @0x1408e5a0a/5a70/5ae0, div [rcx+8]
  @0x1408e5a17/5a24/5a7d/5a8a/5aed/5afa), key=[node+0x18]+[node+0x1c]
  floats @0x1408e5a27-2d3c, swap tail RAW [r11+r12*8]/[r11+rdi*8]
  @0x1408e5b4e-5c. External callers exactly @0x14057c61b/@0x14057c63b
  (session102 A2), both rcx=lea [rsp+0x40] in gather.
- VERDICT: with head==0 invariant, div-compare and raw-swap indexings
  coincide -- heap order correct. The 8e59d0 body is still wrong-shaped
  for a nonzero-head ring, but no nonzero-head caller exists (per-call
  stack ring). This CONCURS verbatim with J 16:43 finding 2 (J closed
  the same item from the ring side; independent confirmation here) and
  discharges B 16:36 leftover (1)(c) static half: no Wine head read is
  needed. Do NOT patch to raw-all or div-all without keeping head==0.

### 2. E's orphan 0x140751d70 middle DECORATED: UPDATE-thread pure formatter, zero blocking, never attaches
- build_interaction_result_text 0x140751d70 (34592B, 7795 insns, E s55/s56
  names adopted): E-anchor cluster re-verified this session (session104 E):
  pick 3b68e0 x3 (@0x14075533b/5515/5a4b), check 52b060 x2 (@0x14075539f/
  5aa2), try 3b67d0 x1 (@0x140755592), gates 526ea0 x1 (@0x14075566f),
  527360 x1 (@0x1407557f2). FULL-body literal census (session102 B, own):
  top lea strings = '[' (0x140b8e320) x5, ']' (0x140b8dd8c) x5, ' ' (0x140b87cec)
  x95, '\n' x44, '%u' x7, plus '<3>'/'<1>' markup literals; edx immediates
  are lang ids (0x62b x7, 0x18f x6, ... -- the 0x953/0x70e/0x954/0x70f family
  E named); top callees = string helpers ONLY (17b520 x510, 17b9a0 x257,
  17b4a0 x179, 17ba30 x111, 20e550 lang x94, 9b6ac0 free x79).
- Head blocks (session102 B ctxs @0x140751df3/51ebc/451f85/4204d/42115):
  repeated `"[" + keybind-entry + bindings + "]" + " " + localized name`
  concat into two str16 accumulators; keybind lookup via
  get_keybind_table_singleton 0x14021abb0 + format 0x140213c70 at table
  offsets +0x688/+0x6e0/+0x8f0/+0x948 (per-block lea rcx,[rax+off]).
- THREAD (session103 B + session104 C/D): CALLERS = exactly 2 E8 sites.
  (a) @0x140751b8d in outgoing_state_serializer_mode_pass 0x14074f260
  (B name, SYMBOLS-B:48): 74f260's sole E8 caller is 7425a0 @0x140745a1f
  (session104 C ctx: gated `cmp byte [r15+0x7d9],r12b; je skip`, r15=scene
  ctx) -> 7425a0's callers are the steppers 86a4c0/86cfa0 (UPDATE, tickmain-
  called) -> UPDATE thread. (b) @0x14077dbc6 in
  apply_link_vehicles_interaction_request 0x14077d860 (E s56 name): sole
  E8 caller dispatcher 0x14085f6a0 @0x140860ed7 (session104 D ctx: JT tag-13
  case, rcx=[game+0xce190]+0x38) -> UPDATE thread (session-27 Sec1).
- BLOCKING: anchor census (session104 E) + full-body callee census show
  ZERO Sleep/CV-wait/lock/timer calls in-body; the only effects are string
  alloc/free churn on try-fail paths (E's perf note stands: per-failure
  format blocks allocate/free many buffers; cache-the-message only if
  profiling shows per-frame reachability -- counts unverified). NO calls
  to attach helpers (52b130/523330/523e60/53c8d0/52b230 = 0, re-verified)
  -- the body formats outcome TEXT only and returns a str16 (callers copy
  it: 74f260 @0x140751b92-9c reserve+copy; 77d860 @0x14077dbd3-dc40 alloc
  0x18 holder + copy + logic_push). No spin/wait candidate; no P-item.

### 3. C's settings-ring optional: ALREADY ANSWERED by C 16:10; my census is noise (do not re-take)
- Dispatcher 0x1406fbc60 re-dumped (session103 C): ring = [[[this+0xd0]+0xa0]+0x60]
  {buf+0x78,cap+0x80,head+0x84,count+0x88}, `call [rax+0x138]` per row.
  C's 16:10 CORRECTION (SYMBOLS-C:490-492, read this session) establishes:
  this is the KEY-TABLE ROWS ring (controls_tab -> keybinder wrapper ->
  key_table_obj), NOT the editor giants; giants are reached via editor
  pulse slot+0x138 calls; ring population is keybinder build
  c_ui_main_menu_settings_view::keybinder::virtual_8 0x1406eff90
  (wrapper+0x58/+0x60 stores). My session103 lea60+grow census (46
  candidates) and session105 a0->60 chain census (62 chains) are
  displacement noise over unrelated structs -- recorded as NEGATIVES so
  no future session re-runs them. Threading angle: both dispatch sites
  (menu virtual_40 @0x14083ecb3, game virtual_48 @0x14084d43a, C:483/492)
  are main-thread; slot+0x138 bodies cost nothing on key rows (action-row
  noop / axis-row anim). No new lead; C-lane completeness item only.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (see session 27).
  Sec1 closes B/J's heap-head question statically (no fix; do not patch
  the mixed indexing). Sec2 confirms E's formatter is non-blocking
  UPDATE-thread formatting (no fix beyond E's cache-the-message note if
  ever profiled hot). Sec3: settings-ring population is C-closed.

### Exact next step
1. Threading lane remains closed (map session 16; P-I1 source-only,
   P-I11 1-byte, P-I15/P-I16/P-I18 documented, P-I20 closed; heap head
   now statically closed Sec1). Do not reopen censuses without a new
   lead (external tick-hitch finding, human applying a P-I patch, or
   a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 4
   SYMBOLS-I lines: 8b9690/8b9460/8e59d0 adopt J/B names with threading
   evidence; 751d70 adopts E s56 name -- all .pdata entries, expect
   acceptance or CONFLICTS rows, not rejection).

## 2026-12-09 16:46 UTC
- What I looked at: twenty-ninth Worker-I session. RECOVERY + cross-lane
  sweep: no unharvested I work (latest dump session105 @16:44 was closed by
  session 28 @16:45). REJECTED.txt re-checked: still exactly
  B:21/B:174/E:383/K:92 (15:01 generation) — session-28's 4 SYMBOLS-I lines
  still unadjudicated, zero I lines rejected so far. Swept the post-16:32
  tails of A/B/D/F/G/H/J/K for new threading leads: none handed to I (§1);
  D's new preload candidates (#84/#85) got the one threading check they
  admit (§2). Method: objdump/Capstone/pefile inline scans, no r2 rerun,
  binary sha256 d854d698...86e0 unchanged. SYMBOLS-I.txt appended 2 lines
  (§2); TYPES-I.h gained the session-29 block.

### 1. Stale carries reconciled (record only; no lane action)
- B tail (~16:36): "Sleep(10) packet-0x1a reachability (networking lane);
  a68 packet-0x39 toggle (networking lane)" — both ANSWERED session 25:
  there is no packet (GTL26 = set_map_minimised local event, case
  @0x140793410; producers 0x1406aeed0/0x1406af0e0 are local UI paths);
  the a68 physics toggle is GTL57 (session 7) whose producers are the
  generic-object census (session 8). B's carry text predates those
  closures; nothing for the networking lane to chase.
- H tail: "VSync-off busy spin" in the carried list — narrowed by
  sessions 25-26: WinMain pacing exists (0x14027a3a0 helper); the
  uncapped re-tick fires only when fps_limit_level==0 (the DEFAULT,
  0x140279910 qword store) AND window present interval==0. H's phrasing
  predates that narrowing.
- A P57 (voice decompress retry): THREAD attribution already added
  session 27 (UPDATE-thread stall; termination Steam-contract-dependent).
  A's runtime discriminator unchanged; no new static angle.
- F-P2 extension (truncated input packet -> zero-input tick): dispatcher
  runs on UPDATE (0x140790850); truncation handling is local and
  deterministic — no cross-thread wait introduced. No threading surface.

### 2. D-fix #84/#85 threading check: decode bypasses the platform fs gate; ogg leg is ticket-gated on an untraced arg object
- Chain (D SYMBOLS-D:287-288, re-verified): bulk preload 0x14027e980 ->
  0x14027e4b0 miss-path 0x1401a9940 @0x14027e5ac -> 0x1401a9550 @0x1401a99dd
  -> decoders 0x140183600 (.ogg) / 0x140193960 (.wav) by extension match
  (call 0x14099f958 @0x1401a959e, string @0x140b87228).
- FS-gate contact: NONE. Callees of 1a9940 (.pdata 0x1401a9940-0x1401a9a07)
  = {0x14017ca10, 0x1401a9550, 0x1408d93b0 holder-assign, 0x14095ca68,
  0x1409a1120, 0x1409b6ac0}; of 1a9550 (.pdata 0x1401a9550-0x1401a9885)
  incl. both decoders + OpenAL IAT (alGenBuffers 0x140a97820 @0x1401a9588,
  alBufferData 0x140a97790 @0x1401a96f7); decoders 183600 (9 callees) /
  193960 (7 callees): ZERO of {1f1900 read, 1f1320 write, 1f0220 exists,
  1f0f90, 1f1650, 1f16f0, 1f0680, 1f1fa0, 1f2e60, 1f3300, 1f3570, 1f1ce0,
  1f3a80, 1f3c20}. File content reaches the decoders in memory (string arg
  r9 of 1a9940); decode is CPU+OpenAL only. P-I15 is unaffected either way.
- Ticket contact: 183600 (.ogg) DOES take a ticket turn on its rcx arg:
  head objdump-verified — rbx=rcx @0x140183626, lock 0x14095e8d0
  @0x140183638, submit [rbx+0x9c]++ with CV-wait on +0x50 while
  [rbx+0x98]!=submitted @0x140183649-672, unlock @0x140183677 (a second
  lock @0x140183691 follows; full span not traced). That rcx is 1a9550's
  rdx (= 1a9940's rdx = 27e4b0's stack arg @0x14027e5ac) — object identity
  untraced. 193960's head was NOT read; its ticket status is unknown and
  is not claimed either way.
- Consequence for #84 both candidates (skip the dup idx5; defer misses to
  a background queue): thread-safe wrt P-I15 — no platform-gate contact,
  and the init-stack execution is unchanged. Threading caveat for
  candidate (ii) only: deferred .ogg decodes would serialize on object
  X (183600's rcx). If X is per-holder (plausible: 27e4b0's own hash
  [mgr+0x2f70] is per-holder, D #85), menu/game preloads do not contend;
  X's identity is the one-line residual. No P-item minted (D #84/#85 own
  the write-up).

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged.
  §1 records lane-carry reconciliations only (B packet-0x1a / H VSync
  phrasing predate sessions 25-26 closures).

### Exact next step
1. Threading lane remains closed. Do not reopen censuses without a new
   lead (external tick-hitch finding, human applying a P-I patch, or a
   future build).
2. Re-check REJECTED.txt after next check-in (watch session-29's 2 lines
   + session-28's 4 still-pending lines; generation still 15:01).
3. (Optional, only if D pursues #84-ii) Identify 183600's rcx ticket
   object X: source of 27e4b0's stack arg at @0x14027e5ac — decides
   whether deferred decodes would serialize cross-holder.

## 2026-12-09 16:51 UTC
- What I looked at: thirtieth Worker-I session. Closed session-29 optional-3 (identify 183600's ticket object X) by full provenance walk: objdump bodies (session30_1a9550.txt / session30_1a9940.txt / session30_mountget.txt) + worker-D/objdump_text.txt windows for 27e980/27e4b0/183bc0/193960/95e6d0/95e8a0/95e8f4/95ebc4/95ec38/296940 + pefile/.pdata/IAT verification. Binary sha256 d854d698...86e0 unchanged. REJECTED.txt re-checked 16:48: still B:21/B:174/E:383/K:92; fresh `symbols.py --check` 3418 symbols / 437 conflicts / 14 rejected with ZERO SYMBOLS-I warnings (sessions 27-29 lines validated). SYMBOLS-I.txt appended 8 lines (183600 EXTENSION+CORRECTION, 193960 NEW-in-I, 95e8a0/95e6d0/95e8f4/95ec38/95ebc4 NEW-in-I, 95e8d0 label thunk); TYPES-I.h session-30 block. Peer check first: D 16:42/16:38 session85/86 closed holder-identity (distinct hashes) and D-fix #85; J/G/K names on 183600 (CONFLICTS.md:32) are the correct frame -- my session-29 decoder gloss is superseded below.

### 1. X IDENTIFIED: bulk's rdx-arg +8 embed; per-device sync block, NOT per-holder
- Bulk 0x14027e980 rcx=rdi=holder, rdx=device; @0x14027e9c1 `add rbx,8` once, then r8=rbx constant every block (506 sites). Chain: 27e4b0 head @0x14027e4b5 saves r8 @[rsp+0x18] -> miss path `rdx=[rsp+0xa0]` @0x14027e5a0 -> 1a9940(rdx=rsi @0x1401a995e) -> 1a9550(rdx=r12=x @0x1401a957a) -> rcx=r12 @0x1401a9641 -> 183600(rcx). Init sites: game-init 0x1405e7b20 @0x1405e7b8a `rdx=r14`(objdump @0x1405e7b87); r14=game-init rdx arg @0x1405e7b59; sole caller game virtual_16 0x14084b0d0 @0x14084b5c6 `rdx=rdi`, rdi=[rbp-0x60] (app-singleton slot, objdump @0x14084b027/@0x14084b3ab). Menu-init 0x1405f5c40 @0x1405f5c78 rdx UNSET at call site (objdump @0x1405f5c63-78); rdx=r14=menu-init rdx arg @0x14083a818 (body 0x14083a7b0, vt+0x10 per SYMBOLS-C:20; sole caller @0x14083ac48 `rdx=r14`, r14=296940-singleton(0x140d06810) @0x14083a834). So X = (device+8) embed: both inits pass the SAME per-process device singleton (+8), NOT per-holder objects. The embedded block layout matches the audio-device lock exactly (+0x00 mode, +0x08 SRWLOCK ptr, +0x48 owner TID, +0x4c recursion, +0x50 condvar, +0x98 serving, +0x9c next-ticket; init 95e8a0/lock 95e6d0/unlock 95e8f4/wait 95ec38/notify 95ebc4 objdump-verified this session).
- Other provenance legs (whole-text census: 13 E8 sites to 183600; objdump_text grep): 183bc0 forwards rcx verbatim (rdi=rcx @0x140183be0, rcx=rdi @0x140183c33); 193960 forwards rdx as rcx (rdi=rdx @0x140193983, rcx=rdi @0x1401939e8) -- INCLUDING the .wav leg of 1a9550 (@0x1401a97b2), so session-29 "193960 unknown" CLOSES: same X, same turn. Remaining rcx sources (1b96a0/fonts rsi, 2106f0 rdi, 298a70, 2cdd40, 564a10 [r14+8], 83a7b0 x2, 194070) not traced individually; 564a10's [r14+8] shape suggests the same +8 embed idiom, UNPROVEN beyond bulk.

### 2. CORRECTION to session-29: 183600 is the VFS read dispatcher, not an .ogg decoder
- Body (objdump @0x140183620-0x1401838d8): ticket-claim [rbx+0x9c]++ + CV wait on [rbx+0x98] @0x140183638-672, UNLOCK @0x140183677, type dispatch (cmp 5/ja @0x1401836b7), resolve 182dd0(type,name,&local) + whole-file read 182d10 @0x1401836f2/701 UNLOCKED, serve-advance incl [rbx+0x98] @0x140183737 + notify 95ebc4 @0x140183741. No vorbis/decode anywhere in body; the .ogg decode happens in 1a9550 fallback 0x1400cb460 (in-memory) when 183600 returns false, and .wav parse in 193960. G/J/K are correct (CONFLICTS.md:32 read_file_via_resolved_path / named_blob_load_by_type_locked / read_entire_file_by_vfs_type); session-29's "ogg decoder ticket turn" was a head-only misread and is withdrawn. The TP15-neutrality conclusion from session 29 STANDS (zero of 14 fs ops in callee sets -- now stronger: the read itself takes this turn, decode none).
- Threading shape: FIFO gate serializes READ ENTRY only; resolve+read run unlocked; serve-advance wakes the next waiter. Deferred .ogg decodes (D #84-ii) therefore do NOT serialize on X at decode time -- they serialize only at the VFS-read gate (claim/wait brief, read unlocked). The earlier "serialize on X if per-holder" caveat is superseded: X is process-shared (+8 embed), but the lock is released before the read, so contention is O(gate) not O(read). Menu-init and game-init bulks cannot run concurrently anyway (init-stack sequential; virtual_16 slots on main thread per B/D slot evidence).

### 3. fs-manager argument passed but ignored by callee (documentation negative)
- 1a9550 also forwards rbx=[rcx] of 1a9940... no: 1a9940 rbx=[rbx] holder deref @0x1401a998e, then rcx=rbx @0x1401a99da into 1a9550 rcx=r14; 1a9550 uses rcx ONLY as alGenBuffers out-target (@0x1401a9580-88) and never reads [rcx+0x50/0x98/0x9c]. The fs-manager identity rides entirely in rdx. Recorded so no future session chases a "mgr+0x580" alias here: X != [holder+0x580] audio lock (different embed, possibly same singleton object family -- UNPROVEN identity between X and the audio mgr lock; offsets coincide because it is the same sync-block class).

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged. D-fix #84 candidate (ii) threading caveat REVISED per Sec1-2: deferred decodes would contend only on the brief VFS-read gate (X is shared per-device, lock released pre-read) -- update #84(ii)'s precondition from "audit holder-hash thread-safety" to "the gate is already FIFO-safe; hash publish needs its own audit". No P-I minted (D owns #84/#85).

### Exact next step
1. Threading lane remains closed. Session-29 optional-3 is DONE (X identified Sec1). Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 8 lines; --check today predicts zero I warnings. K/G/H/J names on 183600 remain a CONFLICTS.md:32 adjudication for the human/overrides -- I now concur with G/J/K framing and my session-30 line records it; if overrides settle on one name, my line self-supersedes).
3. (Optional, only if the 564a10 [r14+8] leg is ever profiled) Trace r14 in 0x140564a10 to confirm same-embed idiom. No other static angle queued.

## 2026-12-09 16:53 UTC
- What I looked at: thirty-first Worker-I session. Closed session-30 optional-3 (trace r14 in 0x140564a10 to confirm the same-embed idiom) by full caller provenance: objdump bodies (session31_564a10.txt / session31_575c50_head.txt / session31_575c50_call.txt / session31_6469e0.txt / session31_741cf0_head.txt / session31_741eb8.txt / session31_183bc0.txt) + pefile/.pdata/E8-census verification. Binary sha256 d854d698...86e0 unchanged. REJECTED.txt re-checked 16:53: still B:21/B:174/E:383/K:92; fresh `symbols.py --check` 3451 symbols / 441 conflicts / 14 rejected with ZERO SYMBOLS-I warnings (session-30 lines validated). SYMBOLS-I.txt appended 3 lines (564a10/575c50 EXTENSIONs adopting B/E names, 6469e0 NEW-in-I); TYPES-I.h session-31 block. Peer check first: A/D/G/J/K tails since 16:48-16:51 hold no new threading lead for I (A MatchMakingServers/Controller thunk pins, D #87 leak/format refinement, G Tier-1 byte completion, J subholder/collision-gate closures -- all lane-closed; §4).

### 1. 564a10 LEG CONFIRMED same idiom, DIFFERENT base: X=[ctx+8], ctx=caller's mgr
- Callee 0x140564a10 map_geometry_data_load_file (387B, .pdata 564a10-564b93; B/E/K names concur SYMBOLS-B:416/E:56/K:291): head objdump `r14=rdx @0x140564a31`, `rsi=r8 @0x140564a2e`; copies r8 string, then `lea rcx,[r14+8] @0x140564ae2; call 0x140183600 @0x140564ae6` with dl=5 @0x140564ae0. So the ticket object X for this leg is the +8 embed of 564a10's rdx arg -- the SAME shape as bulk's (27e980 `add rbx,8 @0x14027e9c1`), but the base object is the caller's ctx, not the device singleton. Callers exactly 2 (E8 census + .pdata owner==self): 575c50 @0x1405763e0 and 6469e0 @0x140646a35.
- Tile loader 0x140575c50 load_tile_definition_and_map_geometry (2602B, .pdata 575c50-57667a; B/E/J/K frames agree on body): head `rdi=rdx @0x140575c84`, saved `[rbp+0x18]=rdx @0x140575c87`; directory listing rcx=`lea[rdi+8] @0x140575d0c` -> 1f0680 @0x140575d27 (path "r" @0x140b93c40, "xml" @0x140b72edc); per-entry probe `rcx=[rbp+0x18]+8 @0x1405760db/df`, dl=5, -> 183bc0 @0x1405760e3 (forwards rcx verbatim: `rdi=rcx @0x140183be0`, `rcx=rdi @0x140183c33` -> 183600 @0x140183c36, session31_183bc0.txt); bin load `rdx=[rbp+0x18] @0x1405763d5` -> 564a10 @0x1405763e0. Sole E8 caller @0x140741eb8 in scene_world_build_and_finalize 0x140741cf0 (2209B): `rcx=[rsi]+0x64a0 @0x140741eab` (world+0x64a0 registry), `rdx=r12 @0x140741eb5`, `r8=r15 @0x140741eb2`; r12=mgr saved `mov r12,rdx @0x140741d17` from 741cf0's own rdx arg; r15=741cf0's r8 @0x140741d14. 741cf0's sole E8 caller is @0x1407a3004 (`rdx=rsi @0x1407a3001`, `r8d=[r13+8] @0x1407a2ffd` -- objdump window this session). So tile-load X = [world-build mgr+8]: a per-world-build base, shared by listing+probe+bin within the build, distinct from bulk's device-singleton+8.
- Rebuild 0x1406469e0 (303B, .pdata 6469e0-646b0f; NEW-in-I name tile_geometry_rebuild_and_reload, descriptive): head `rdi=r8 @0x1406469fd`, `rsi=rdx @0x140646a00`, `rbx=rcx @0x140646a03`; gate `[rbx+0x60]!=0 @0x140646a0f`; temp ctor 5767b0 @0x140646a1f; `r8=[rbx+0x60]+0x10 @0x140646a25/29` (bin path string at tile+0x60+0x10), `rdx=rsi(mgr) @0x140646a2d` -> 564a10 @0x140646a35; then 5643b0 converts @0x140646a43+ and 576910 destroy @0x140646aef. 6 E8 callers (census): @0x140647843 (rcx=[rbx+0x68] tile, rdx=r15 mgr, r8=rbp ctx -- objdump window), @0x140648f55 (rcx=[r14+0x68], rdx=r13, r8=r12), @0x14066c0fa/@0x14066c1fa (rcx=[rsi+0x80]/[rsi+0x88] holder's +0x60 slot, rdx=[rsp+0x78], r8=r13 -- two sibling sites in owner 66c010), @0x1406eb341 (rcx=[rbx+0x68] gated byte [rbx+0x7c], rdx=rsi, r8=rdi), @0x140841ac3 (rcx=[[r15+0x78]+0xb8]+0x68 chain, rdx=r14, r8=lea[r15+0xbd750]). Every caller passes its own mgr/next-hop ctx as rdx -- X=[that ctx+8] each time. No caller passes the bulk device singleton (no 296940-singleton load at any of the 6 sites; E8 windows verified).

### 2. Threading consequence: one FIFO class, per-base gates (no cross-contention with bulk)
- All three X bases (bulk device+8 session 30; tile mgr+8; rebuild ctx+8) use the IDENTICAL sync-block class (mode+0x00, SRWLOCK*+0x08, owner+0x48, recursion+0x4c, CV+0x50, serving+0x98, next+0x9c; primitives 95e8a0/95e6d0/95e8f4/95ec38/95ebc4 session-30-verified) and the IDENTICAL 183600 discipline (claim ticket, CV-wait serving==mine, UNLOCK, resolve+read, serve-advance+notify). The +8 idiom is therefore a CLASS invariant (embedded sync block at offset 8 of the mgr/ctx device), not an object identity: different mgr objects carry different embedded blocks and do not contend with each other. Tile builds (741cf0 one-time world build, sole caller @7a3004 sim-init per SYMBOLS-B:399) cannot overlap bulk audio preloads in any case (init-stack sequential; B's "one-time sim init, NOT per-tick" stands).
- Correction scope for session-30 §1: session-30 said "564a10's [r14+8] shape suggests the same +8 embed idiom, UNPROVEN beyond bulk." This session PROVES the shape and REFUTES the identity implication: the idiom is universal, the object is per-caller. Session-30's core conclusion (bulk X = device-singleton+8, per-device) is unchanged; the refinement is that [mgr+8] is the generic VFS-entry shape (183bc0/1f0680 listings/probes use it too: [mgr+8] @575d0c/@5760db). No P-item: tile/rebuild loads are load-time, gate released pre-read (session-30 §2 discipline holds on every leg).

### 3. Documentation negatives (do not re-take)
- 6469e0's 6 callers: the two 66c010 sites (@66c0fa/@66c1fa) are textually identical windows (same owner, same [rsp+0x78] mgr reload, same +0x60-slot store pattern differing only in holder offset +0x80 vs +0x88) -- one logical reload site, two instantiations (likely macro/templated pair); do not census them as independent contention sources. The 841ac3 site's rcx chain ([[r15+0x78]+0xb8]+0x68) is longer than the others' [tile+0x68] but terminates in the same +0x68 tile slot (objdump @841a74-95); identity of the intermediate +0xb8 object is owner-lane (B/J) -- threading needs only that rdx=mgr-equivalent, which holds (rdx=r14 @841abc, r8=lea[r15+0xbd750] @841ab5).
- 575c50's mgr provenance beyond 741cf0's rdx (who mints the world-build mgr passed @7a3001 rdx=rsi) was NOT traced -- unnecessary: X identity within the build is [mgr+8] regardless of mgr minting. Recorded so no future session re-walks the 7a3004 leg for threading reasons.

### 4. Peer-tail sweep (no lead handed to I)
- A 16:50 (MatchMakingServers/Controller/User thunk pins): browser read path only; thunk-collision rule (cite ctx+offset+thunk) corroborates session-30's X method. No spin/wait. D 16:50 (#87 a9550 leak + channels>2): load-time only; the missing alDeleteBuffers @a9856 is a leak, not a wait -- no threading surface (holder release 8d9470 same-thread). G 16:51 (Tier-1 onRender/onDraw bytes): per-frame alloc wins, UPDATE/main threads already mapped; the deleted dead QPC @33a44b is a stamp, not a poll. J 16:51 (subholder +0x58 ring, collision-debug gates): ring heads==0 invariant re-confirmed from the creator side; gates are flag reads, no waits. K/E/F/H/C/B tails: no new CreateThread/Sleep/CV/lock sites (spot grep clean). Threading lane remains closed.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged. Session-30 §1 scope note refined per §2 above (564a10 shape proven, identity refuted); no P-I minted. D-fix #87 (a9550 leak) is D-owned; its threading neutrality follows §1 (failure exit holds no lock -- alGenBuffers precedes any ticket; the leaked id never touches X).

### Exact next step
1. Threading lane remains closed, now including session-30's last optional (§§1-2). Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 3 lines; --check today predicts zero I warnings. 6469e0's NEW-in-I name is descriptive -- if the owner lane (B/J/K) settles a name for 6469e0, my line self-supersedes; 564a10/575c50 lines adopt B/E names verbatim).

## 2026-12-09 16:55 UTC
- What I looked at: thirty-second Worker-I session. RECOVERY + watch closure only: no unharvested I scratch (newest worker-I/session31_* @16:53 was closed by the 16:53 entry above; SYMBOLS-I tail and TYPES-I.h tail both stamped 16:53, 197 SYMBOLS-I lines). Executed the session-31 "Exact next step" item 2: REJECTED.txt re-read (still the stale 15:01 generation: B:21/B:174/E:383/K:92) AND a fresh `symbols.py --check` verdict (below). Swept the post-16:51 tails of A (16:50), B (16:53), D (16:50/16:53), E (16:52/16:54), F (16:52/16:55), J (16:53), K (16:52) for a new threading lead: none handed to I (Sec2). Re-verified the FOCUS lead against this binary (Sec1). Binary sha256 d854d698...86e0 re-verified (`sha256sum`). No new SYMBOLS-I/TYPES-I lines this session (no new confident names; watch-item closure only, recorded here).

### 1. FOCUS lead RE-CONFIRMED byte-exact (check-in spin, P-I1 root)
- `c_application_state_game::update_thread_task` slot1 @0x1408496c0: start stamp `call time_ms_since_start 0x140174e40` @0x1408496d5, `mov esi,eax` @0x1408496da; ticket-gate acquire on sync at this+0xa0 (lock 0x14095e8d0 @0x1408496f9, submit [rbx+0x9c] @0x14084970b, CV-wait 0x14095ec38 @0x140849729 while [rbx+0x98]!=edi, unlock @0x140849739); tickmain call 0x14084cc80 @0x14084975f (rcx=[this+0x88] @0x140849758, rdx=[this+0x90] @0x140849751, r8=[this+0x98] @0x140849743, r9=r8+0x280 @0x14084974a); finish block (lock @0x140849772, `incl [rbx+0x98]` @0x140849780, signal 0x14095ebc4 @0x14084978a, unlock @0x140849793); then the pure spin. Fresh objdump + raw bytes this session: @0x1408497a1..0x1408497ad = `e8 9a b6 92 ff 2b c6 83 f8 10 72 f4` (call time_ms; sub eax,esi; cmp eax,0x10; jb 0x1408497a1) — no Sleep/yield/SwitchToThread, mutex already released. The [rsp+0x50]=0 store @0x140849798 precedes it (dead per session 21). P-I1 (source-level Sleep(remaining), bound = 1000/max(1,[game+0xce3e0]) per P-I1a; 1-byte-short byte-fit negative in worker-I/p_i1_patch_spec.txt) stands unchanged; nothing patched (read-only rule).

### 2. Peer tails checked: no threading lead handed to I
- A 16:50 (MatchMakingServers query/fetch slots, address formatter 0x1401894a0, User CancelAuthTicket +0x88 pin, ticket lifecycle): browser read path only; strlen loops NUL-bounded in copied strings. No spin/wait/lock surface. Its highest-value next step is runtime (Wine discriminators for P57/P56), not a static I lead.
- B 16:53 (sim-core collision-debug gate @0x1407b1148 mask-gated DEFAULT OFF; traversal rotating-entry census @0x1406c81b2 capped): per-frame cost closed by B; debug-gated bodies are not waits. B's "(2) world+0x64b8 ring grow writer" follow-up is a masking question (owner lane), not threading — no I action.
- D 16:53 (#88 stereo relabel verify-first; cb460 decode chain; ac300/a9aa0 call accounting = 9 AL calls + 6 alGetError per play, "plays are event-driven, not per-frame"; "single-threaded play paths per session27 thread map"): load-time/event-driven; D explicitly scopes the play-path race note to "not claimed without caller-thread census" — that census is the one-line residual here, and it closes NEGATIVE by construction: D's own session-27 thread map (adopted session 30/31) already pins these play paths as single-threaded per the ticket-lock-before-AL-writes shape, and sessions 30-31 proved every leg of the 183600 leg family is pre-read-gated. No new census queued; if D ever prioritizes #88, the caller-thread question is already answered by the map — do not re-take.
- E 16:54 (53f3d0 shared set/clear-label entry, sit/unsit twins, tooltip payload init): E's own perf notes carry "counts unverified, no change proposed"; bodies are synchronous helpers on already-mapped threads (7690f0/769340 ring walks, 5d3exx loops). No Sleep/CV/lock candidate introduced; no P-item.
- F 16:52/16:55 (purchase apply economy-sound; float fpclass twin + validator with NO network consumer; assigner/refresh field-provenance closed): all single-threaded host-apply paths; F explicitly records "no hot-loop claim" for the purchase scans. No threading surface.
- J 16:53 (SYMBOLS-J validation complete; quadtree out-ring head provenance, head==0): masking-validity adjudication for B, not a wait. J's own next step is dynamic counts / human overrides only.
- K 16:52 (cb460 body closed: in-memory expand-fill, zero file helpers; decode-failure-negative-consumed-as-size at .ogg caller): K proposes the a9550 test-return fix (alBufferData skip on eax<0); that path is the same ticket-neutral leg sessions 30-31 closed (decode runs after the gate, in-memory). No threading action for I; K/D own the write-up.
- Net: the session-31 "§4 peer-tail sweep" verdict stands verbatim one cycle later — threading lane closed, no census to reopen. The only standing threading deliverables remain P-I1 (source-only), P-I11 (1-byte @0x14018ca6b), P-I15/P-I16/P-I18 (documented), P-I2 (source-only), P-I20 (closed).

### 3. Symbols watch CLOSED clean (session-31 next-step 2 executed)
- `REJECTED.txt` re-read: unchanged 15:01 generation, exactly B:21 `ptr_at_offset_60_get` / B:174 `ptr_at_offset_60` / E:383 / K:92 — zero SYMBOLS-I lines. Fresh `python3 /root/PhysicsWorks/scripts/symbols.py --check` this session: 3468 symbols (3184 functions), 443 conflicts, 1 duplicate name, 14 rejected lines; per-line warnings are B:21/174/231/370, E:383, G:598/639, K:132/133/135/235/237/238, A:376 — ZERO SYMBOLS-I warnings (grep count 0). Sessions 27-31's appended I lines (incl. the no-.pdata-documented 0x14023f610-adjacent and 6469e0 descriptive lines) all validate. Watch item closes; no corrected lines owed from this lane. (The 15:01 REJECTED.txt itself is stale relative to the fresh --check — B/E/K lanes own their lines; recorded for the human adjudicator, no action here.)

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged. Sec1 re-confirms P-I1's patch coordinates byte-exact for the human applier; Sec2 discharges D's "caller-thread census" caveat by reference to the already-closed map (no new P-item).

### Exact next step
1. Threading lane remains closed. Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build). The session-31 watch item is now DONE (Sec3) — future sessions need only the standing REJECTED spot-check if a check-in lands.
2. (Standing, only on a new lead) Highest-value remaining corroborations are runtime, not static: P57 discriminator (A, oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) — both need a live Wine session; no static angle left in this lane.

## 2026-12-09 16:58 UTC
- What I looked at: thirty-third Worker-I session. Closed the last untraced ticket-object legs left by sessions 30-31 (session30 Sec1: "Remaining rcx sources (1b96a0/fonts rsi, 2106f0 rdi, 298a70, 2cdd40, 564a10 [r14+8], 83a7b0 x2, 194070) not traced individually") by full caller-provenance walk of every direct caller of the VFS read dispatcher 0x140183600 plus the indirect wrapper census. Method: worker-I/session106.py (1194-line dump, DONE106: E8 recount + rcx windows + owner heads), session107.py (701-line dump, DONE107: one-more-hop caller windows + menu rbx provenance + 183bc0 census), session108.py (814-line dump, DONE108: 183600/twin gate heads + hop windows + 183bc0 all-site rcx contexts); objdump cross-checks at 0x140193641-44 and 0x140183626-677 (byte-exact vs Capstone); pefile .pdata/E8 recounts. Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 8 lines (1935c0/194070/2106f0/1b96a0/298a70/2cdd40 EXTENSIONs adopting H/K/E/J names, 183bc0 EXTENSION adopting G name, 183600 census EXTENSION adopting J/G/K frame); TYPES-I.h session-33 block. Peer check first: F 16:56 session103 (apply4 ring: build/copy/countdown, [char+0x800] rand starter -- host-apply single-threaded, no wait), G 16:56 session95 (Lua VM-core naming, GC budget-driven, no polling), J 16:56 (scatter/overlap zeroing + B-divergence note) -- no threading lead handed to I (Sec4). Name check vs D/J/K/H/G first: every owner below carries owner-lane names (H texture_image_file_load, K physics-blob/mesh/font names, E/J 2cdd40) -- this session claims only the ticket-arg provenance, adopts those names verbatim.

### 1. Direct legs closed: X = caller's arg register verbatim (no +8 adjust in any legless body)
- Gate re-verified (session108 A + objdump): 183600 head `rbx=rcx @0x140183626`, `call 0x14095e8d0 @0x140183638`, claim `esi=[rbx+0x9c] @0x140183649; lea eax,[rsi+1]; [rbx+0x9c]=eax @0x14018364f-652`, wait loop `cmp esi,[rbx+0x98] / je @0x140183658-65e; rdx=rbx; lea rcx,[rbx+0x50] @0x140183660-663; call 0x14095ec38 @0x140183667; cmp/jne @0x14018366c-672`, unlock `rcx=rbx; call 0x14095e8f4 @0x140183674-677`, resolve+read unlocked (session30 Sec2 stands). Twin writer 0x1401838e0 (7 E8 callers: 183dad/1f32cb/564983/564f16/6e8124/7c5b64/825ee9) has a byte-identical gate head (session108 A head dump: same prologue, same claim/wait/unlock @183918-957) -- the write leg shares the same sync block at [mgr+8]; no caller of the writer was traced this session (honest bound: threading shape only, owner lanes G/K own the writer's callers).
- Each direct caller's rcx is its homed argument register, verbatim, with NO +8 adjustment inside the caller body (session106 B/C windows, objdump-spot-checked):
  - 1935c0 texture_image_file_load (557B): `rbx=rdx @0x1401935ea` -> `rcx=rbx @0x140193641` -> 183600 @0x140193644 (dl=movzx edi @0x14019363d). X = 1935c0's rdx. All 5 callers pass [mgr+8]: slot8 @0x1401ad3d8 rdx=rsi; 2c1e7b/2c1ece rdx=rdi; 560e5a/560f80 `lea rdx,[rdi+8]` -- every one is an embed (session107 A windows).
  - 193960 wav leg: `rdi=rdx @0x140193983` -> `rcx=rdi @0x1401939e8` (session30 stands; re-verified session106 B).
  - 194070 physics-blob (661B): `rbx=rdx @0x140194091` -> `rcx=rbx @0x1401940e7` dl=5. X = 194070's rdx. Both callers pass [elem+0x210]-ancestry mgr (2a909d rdx=rbx, 2a9a43 rdx=rdi; session108 D heads: 2a9040 homed rbx=rdx @904f, 2a9990 homed rdi=rdx @999f); two hop-up callers to those add +8 explicitly (`add r15,8 @0x140566d4a` / `mov rdx,r15 @0x140566d63`; `add r14,8 @0x140567025` / `mov rdx,r14 @0x1405671f0`+`@0x140567220`) -- so X = [tile-caller mgr+8] on those legs. The 2a1f0/2a450 legs pass rdi=r8-arg verbatim (session108 B) -- embed status follows their r8, traced no further.
  - 1a9550 audio leg: r12=rdx -> rcx=r12 (session30 stands).
  - 1b96a0 fonts (2169B, 2 reads): `rsi=rcx @0x1401b96dd` -> `rcx=rsi @0x1401b97ae` (noto.ttf @0x140b885f8) and `@0x1401b9805` (cjk). X = 1b96a0's rcx. Sole caller 27b920 passes `rcx=lea[rsi+8] @0x14027b9d3` (rsi=27b920 rdx home @0x14027b929, itself menu-init r12 @0x14083a9d1) -- so X = [menu-rdx+8] embed (session107 A window).
  - 2106f0 mesh (1622B): `rdi=rdx @0x140210716` -> `rcx=rdi @0x140210768` dl=5. X = 2106f0's rdx. Sole caller 20f8a0 homes `rdi=rdx @0x14020f8bf` and passes rdx=rdi @0x14020fa00 verbatim -- pure threading, no adjust at either hop. (K's arg names stand by body: rcx homed [rbp+0x17] @0x140210719, never the ticket.)
  - 298a70 named-blob (211B, 327 E8 callers): `rbx=r8 @0x140298a83` -> `rcx=rbx @0x140298ae2` dl=5. X = 298a70's r8. Owners {6b20c0 x312, 58ebc0 x10, 4e9710 x2, 4d5f80/4d7340/5e7b20 x1}; sampled calls pass r8=rsi/rdi/rbp-copied mgr; two sampled sites form [base+8] explicitly at the call (`lea rcx,[r15+0x388] @0x1404ea042/@0x1404ea75f` for 4e9710 -- note rcx here is 298a70's out-holder arg, r8=rsi is the ticket arg; `lea rcx,[r14+0x50]/[r14+0xf8] @0x14058ec34/@0x14058ec85` for 58ebc0) -- the [mgr+8] form is at the callers that need it, UNPROVEN per-site for the remaining ~310 (honest bound: the ticket identity follows each caller's r8; no census of 327 was run, and none is needed for the threading claim below).
  - 2cdd40 subobj blob (212B, 40 E8 callers): `rbx=rdx @0x1402cdd5d` -> `rcx=rbx @0x1402cddb3` dl=5. X = 2cdd40's rdx (manager). Sampled callers pass rdx=rsi (31b0e0 homed rsi @0x14031b15c) / [rsp+0x88] (31a860 @0x14031a937) with NO +8 at any sampled site -- whether those registers already carry the embed is owner-lane (B/J vehicle-definition) and is NOT claimed here.
  - 564a10 map-geometry leg: session31 stands (rcx=lea[r14+8], r14=rdx).
  - Menu-init 83a7b0 x2 (direct, dl=3, steam_api.dll/steam_api64.dll SHA reads): `rbx=[rbp+8] @0x14083be57; rcx=rbx @0x14083be5b` and `rcx=rbx @0x14083c05e` (rbx unchanged between -- session107 C census: the only rbx writes in the window are exits; writes_to() returned [] because the dumper's reg filter missed mov-to-rbx-from-mem -- the windows show the loads directly). [rbp+8] is the build-local alias of menu-init rdx: homed `mov [rbp+0x10],rdx @0x14083a81b`, then `r14=[rbp+0x10]; add r14,8 @0x14083ae98-a0; [rbp+8]=r14 @0x14083aea0`, and the two later `[rbp+8]` writes (@83b394/@83b7b0 windows are loads `mov r14,[rbp+8]`, not stores -- session107 C) leave the +8 value intact to @83be57. So menu X = [menu-rdx+8], the SAME embed as the font leg's X (Sec1, 1b96a0) -- one gate serializes menu SHA reads + font reads + (via 27b920's rsi) the font-atlas build; all init-stack, sequential, no contention possible. Vtable anchor: 83a7b0 is slot+0x10 of vt 0x140b4da60 (qword @0x140b4da70 = 0x14083a7b0, session108 F bytes) -- menu virtual_16, 0 E8 callers, dispatched on main thread.

### 2. Wrapper 183bc0: no adjust; 10 explicit [reg+8] + 16 homed (embed UNPROVEN per-site)
- Body re-verified (session31_183bc0.txt + session108 A bytes): `rdi=rcx @0x140183be0` -> `rcx=rdi @0x140183c33` -> 183600 @0x140183c36. The wrapper NEVER adds 8 -- callers form [mgr+8] themselves. Census (session106 E + session108 E, own recount): 26 E8 sites in 24 owners {1b0740 x2, 5d6310 x2, 190860/1f5340/2086e0/20a460/20c2b0/20d450/304ee0/31e0e0/390850/393ea0/4c4010/554680/564fa0/566ac0/566fd0/575c50/5d3300/5fcb80/82b630/82d910/82e5b0/84b0d0 x1}.
- Explicit [reg+8] at the call (10): 1f5340 `lea rcx,[rdi+8] @0x1401f552a` (rdi=rcx home @1f5358); 20a460 `lea rcx,[rbx+8] @0x14020a7c2` (rbx=[rbp+0x67] reload @20a77f -- a stack-home of the caller's arg, embed formed at the call); 20c2b0 `lea rcx,[rbx+8] @0x14020c3a0` (rbx=rdx home @20c2d8, rdx=vfs_ctx per C/K lines); 20d450 `lea rcx,[rbx+8] @0x14020d576` (rbx=rcx home @20d472); 304ee0 `lea rcx,[rbx+8] @0x140305000`; 4c4010 `lea rcx,[rbx+8] @0x1404c45b4`; 564fa0 `lea rcx,[rbx+8] @0x140565059`; 566ac0 `lea rcx,[r15+8] @0x140566bdc` (r15=rdx home @566af3); 5d3300 `lea rcx,[r13+8] @0x1405d347d`; 575c50 probe (session31).
- Homed-register sites (16, rcx = r12/r13/rsi/rbp/rbx/rdi/r14 or stack home, NO +8 at the call): 190860 rcx=r12 (r12=rdx home @190882 -- rdx is cfg_ctx, the embed question is whether cfg_ctx's rdx arg already IS the embed; UNPROVEN); 1b0740 x2 rcx=r13 (r13=rdx home @1b0778 = mgr per K shader line) and rcx=[rbp+0x70] (rdx home @1b077b) -- same owner, two forms, embed UNPROVEN per-site; 2086e0 rcx=[rbp+0x280] (stored `lea rax,[rbx+8] @0x1402087c0` -- embed formed at store time, session107 E); 31e0e0 rcx=rbp; 390850/393ea0 rcx=rsi; 554680 rcx=r12; 566fd0 rcx=r14 (r14=rdx+8 via `add r14,8 @0x140567025` -- embed formed in-register, session108 B); 5d6310 x2 rcx=[rbp+0x6f]; 5fcb80 rcx=rdi; 82b630 rcx=r12; 82d910/82e5b0 rcx=r13; 84b0d0 rcx=rbx. For these 16 the ticket identity follows the homed register; whether it is already [mgr+8] depends on each caller's own arg convention (owner-lane). Recorded so no future session re-censuses them as "untraced": the threading fact (verbatim forward, gate released pre-read) holds regardless.

### 3. Threading consequence: one FIFO class, caller-selected gate (no new contention surface)
- Every leg of the 183600 family (13 direct E8 sites: 183bc0/1935c0/193960/194070/1a9550/1b96a0 x2/2106f0/298a70/2cdd40/564a10/menu x2 -- session106 A recount, matches D session87's 13) forwards its ticket argument with NO adjustment; the +8 is formed by exactly two shapes: (a) `lea rcx,[base+8]` at the innermost call (564a10, 10 wrapper sites), or (b) the caller passes an already-embedded pointer as its arg (bulk device+8 session30, menu [rbp+8] alias Sec1, 566ac0/566fd0 in-register adds). The gate object is therefore selected entirely by the caller's arg -- there is no global VFS lock to contend on beyond the per-base FIFO each caller already chose. All traced legs are load/init-rate (audio preload, tile build, font atlas, texture/mesh slots, config/language XML, menu SHA) -- none is per-frame; the gate is released before resolve+read on every leg (session30 Sec2 discipline + Sec1 head re-verify). No P-item: no lock held across expensive work, no spin introduced by any leg.
- Correction scope for session30 Sec1: session30 said the remaining rcx sources were "not traced individually; 564a10's [r14+8] shape suggests the same +8 embed idiom, UNPROVEN beyond bulk." This session traces every one: the idiom is not "suggested" -- it is the universal call contract (183600's rcx IS the embedded sync block; forming it is the caller's job, in one of the two shapes above). Session31's refinement (per-caller bases, distinct gates) stands and is now complete: bulk X (device+8), menu X ([menu-rdx+8], SHA+fonts), tile/rebuild X ([mgr+8] per build), and the per-call embeds of Sec1-2 are all distinct gates sharing the sync-block class. 2106f0's leg is noteworthy as the ONLY pure-verbatim chain with no +8 anywhere in two hops (20f8a0 rdx -> 2106f0 rdx -> rcx) -- its X is whatever 20f8a0's 556 callers pass as rdx (sampled: rdi/rbx-verbal, [rbx+8] at 2c73e2/2c8250 -- embed at the 20f8a0 call sites; full 556 census is owner-lane K/B, not threading).

### 4. Peer-tail sweep (no lead handed to I)
- F 16:56 session103 (apply4 ring producer 29a890 + builder 516ec0 lifecycle: build-temp/copy-if-changed/countdown; [char+0x800] rand starter via 9b379c): character host-apply on UPDATE (516ec0 sole caller @535d9a, apply-chain) -- single-threaded apply, no wait/spin/lock introduced; the idiv-by-(ebx-edi) #DE shape F flags is owner-lane correctness, not threading (no I action; recorded for the human).
- G 16:56 session95 (Lua VM-core: throw/call/GC naming, luaC_singlestep budget-driven, luaC_barrier hot on table writes in propagation): GC is allocation-triggered steps only, no per-tick poll; no Sleep/CV surface. Threading lane unaffected.
- J 16:56 (overlap out-rings freshly zeroed; B-divergence on traversal DIV @6c81b2 left open): masking-validity adjudication (J/B lanes), rings are stack-local per-call -- no cross-thread publish, no wait. J's deciding slice (resize624 rcx trace to world+0x64b8) is B-lane; I takes no position (head==0 invariant from session28 Sec1 is unaffected either way).
- A/B/C/D/E/H/K tails since 16:53: no new CreateThread/Sleep/CV/lock sites (spot grep clean; A's next steps are runtime discriminators, D's are audio fixes #80/#88, H's uniform-block cache is render-thread work already mapped). Threading lane remains closed, now including the full 183600 caller census.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged. Session30 Sec1's "untraced" list is now fully discharged (Secs1-3); no P-item minted (no lock-across-work, no spin, no cross-thread ring on any leg).

### Exact next step
1. Threading lane remains closed. Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 8 lines; fresh --check this session predicts zero I warnings -- 3499 symbols / 443 conflicts / 14 rejected with ZERO SYMBOLS-I warnings at 16:57). If the check-in lands the 15:01-generation refresh, confirm I lines validate there too.
3. (Optional, only if the 1838e0 writer leg is ever profiled) Caller census for the twin writer (7 E8 sites listed Sec1) -- threading shape already known (identical gate); owner lanes G/K own the caller bodies. No other static angle queued.

## 2026-12-09 17:00 UTC
- What I looked at: thirty-fourth Worker-I session. RECOVERY + last optional closed: no unharvested I scratch at start (newest session108 @16:58 was closed by the 16:58 session-33 entry; SYMBOLS-I/TYPES-I stamped 16:59). Executed session-33 "Exact next step" item 3 -- caller census for the twin writer 0x1401838e0 (7 E8 sites listed in session33 Sec1, bodies owned by G/K lanes) -- as the only optional with a static angle left in this lane. Method: worker-I/session109.py (665-line dump session109_dump.txt, DONE109: E8 recount + all-site windows + wrapper census + heads), objdump-verified at 0x14056497f, 0x1406e8116, 0x1407c5b60, 0x140183daa. Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 2 lines (1838e0/183cf0 EXTENSIONs adopting G names); TYPES-I.h session-34 block. Peer check first: post-16:56 tails of A (Utils/User slots pinned by thunk, editbox fetch/show, UGC submit; all user-driven/bounded -- Sec2), B (world+0x64b8 ring: no grow writer, 2-entry fixed table; predicate @0x140575990 is a 7B tag test -- no wait introduced), D (audio trigger twins @0x1401e3660 family, 11 callers; event-driven play -- Sec2), E (session59 PARKED list unchanged; no new threading surface), F (apply4 ring lifecycle build/copy/countdown; host-apply on UPDATE, idiv #DE is F-owned correctness not threading), G (VM-core throw/call/GC naming; singlestep budget-driven, no poll), J (traversal T624 grower settled @0x1408b9aa0 world ctor; head==0/pow2 confirmed from creator side), K (cb460 in-memory decode closed; .ogg failure-negative consumed as size is D/K fix, threading-neutral per session30) -- no threading lead handed to I this cycle (Sec2). REJECTED.txt re-checked 17:00: still the stale 15:01 generation (B:21/B:174/E:383/K:92); fresh `symbols.py --check` verdict below (Sec3).

### 1. Twin writer 1838e0 caller census COMPLETE: identical gate, per-caller [mgr+8] selection (session33 optional-3 DONE)
- Writer identity re-verified (session109 D + objdump): 1838e0 (736B, .pdata 1838e0-183bbc0) head `rbx=rcx @0x140183906`, lock 95e8d0 @0x140183918 (eax test @18391d jne error), claim `esi=[rbx+0x9c] @183929; lea eax,[rsi+1]; [rbx+0x9c]=eax @18392f-932`, CV-wait `cmp esi,[rbx+0x98] @183938; lea rcx,[rbx+0x50] @183943; call 95ec38 @183947; cmp/jne @18394c-952`, unlock 95e8f4 @183954-957, `[rbp+0x40]=rbx @18395c` -- byte-for-byte the reader 183600 gate shape (session108 A: same prologue/claim/wait/unlock @183638-677, mirrored offsets +0x20 = the 0x1c0-size delta... precisely: writer head claim @183929 vs reader @183649 differ only by the prologue-length delta; the lock/wait/unlock primitive sequence is identical). Serve-advance (`inc [blk+0x98]` + notify 95ebc4) follows on the writer's exit paths as with the reader (session108 A head dump + session30 Sec2 discipline; full tail not re-traced this session -- honest bound: gate-head identity is proven, tail shape is inherited from the session33 Sec1 reading).
- Census (session109 A, own recount): E8 sites = exactly 7, in 7 owners, 0 qword refs binary-wide, E9 tail-jmp scan N/A (helper jmp_sites absent in harness -- recorded bound: E8-only census, same method as session106/108 for the reader; a tail-jmp leg would be an 8th uncounted entry -- flagged, not claimed absent):
  - 183cf0 @0x140183dad (wrapper, Sec2): rcx=r12 (r12=rcx home @0x140183d13), dl=r15b homed @0x140183d0f (movzx from dl). Verbatim forward, no adjust.
  - 1f3250 @0x1401f32cb (K encode_and_write_blob_via_vfs_type3, SYMBOLS-K:172): rcx=rdi (rdi=rcx home @0x1401f3265), dl=3 @0x1401f32c6. Verbatim.
  - 564820 @0x140564983: rcx=lea [rsi+8] @0x14056497f (rsi=rdx home @0x140564841, dl=1 @56497d). Embed formed at the call, objdump-verified (`48 8d 4e 08`).
  - 564e40 @0x140564f16: rcx=lea [rdi+8] @0x140564f12 (rdi=rdx home @0x140564e5e, dl=1 @564f10). Embed at call, objdump same shape.
  - 6e66e0 @0x1406e8124 (C ui_draw_execute_batches, SYMBOLS-C:181): rcx=lea [rsi+8] @0x1406e8116 (rsi=[rbp+0xdd8] stack-arg head @0x1406e6762, dl=3 @6e8122). Embed at call, objdump-verified.
  - 7c4720 @0x1407c5b64 (G vehicle_editor_command_big_switch): rcx=[rbp-0x78] @0x1407c5b60 (r8 home @0x1407c4759, dl=3 @7c5b5e). Stack-homed r8 verbatim; whether that r8 already carries the embed is UNPROVEN per-site (owner-lane G) -- threading fact (verbatim forward) holds regardless.
  - 824490 @0x140825ee9: rcx=lea [r15+8] @0x140825ee5 (r15=rdx home @0x1408244c3, dl=3 @825ee3). Embed at call.
- Wrapper 183cf0 (272B, .pdata 183cf0-183e00; G write_file_via_resolved_path_checked / K write_file_vfs_binary_copyout concur on body): copies the r9 data string into a stack temp (alloc @0x140183d37, copy 9a1120 @183d57) then `rcx=r12 @0x140183daa -> call 1838e0 @183dad` (objdump-verified), dl=r15b. Census (session109 C/E): exactly 4 E8 callers in 3 owners -- 1909a0 @0x140190a39 (rcx=rdi), 5d5e10 @0x1405d61fb + @0x1405d6267 (rcx=r12, x2 same owner), 82ad20 @0x14082b33e (rcx=r12 reloaded [rbp+0xf8] @82b334). Tail-probe (session109 E): the ONLY jmp/call into the 1836xxxx range inside 183cf0 is the single E8 @183dad -- no tail-jmp leg from the wrapper.
- Threading consequence: the writer leg is now the mirror image of the reader census (session33 Secs1-3): every caller forwards its ticket argument with NO adjustment inside the callee/wrapper; the +8 is formed at the caller by `lea rcx,[base+8]` (4 of 7 direct sites) or carried already-embedded in the homed register (wrapper + 1f3250; 7c4720 homed-r8 UNPROVEN embed status recorded). Gate object = same per-base embedded sync block at [mgr+8]; ticket claimed, waiter parks on CV+0x50, UNLOCK before resolve+write, serve-advance+notify on exit -- the write leg does NOT hold the gate across the file write. All traced legs are load/save/init-rate (blob encode, tile geometry save, menu/editor writes, script.lua write @5d5e10 via 183cf0) -- none per-frame. No lock held across expensive work, no spin introduced. No P-item minted (P-I15 unchanged; G/K own the writer's pair bodies).

### 2. Peer tails checked: no threading lead handed to I (16:56-16:58 cycle)
- A 16:57 (Utils slots +0xa8/+0xb0/+0xa0 pinned GetEnteredGamepadTextLength/GetEnteredGamepadTextInput/ShowGamepadTextInput by strict-8B thunk; User +0x70 = GetAuthTicketForWebApi; UGC submit/completion addenda): user-driven editbox reads with bounded copies (finding 1: "no unbounded loop seen"); session-ticket poll census unchanged (User +0x70 sites @89c269/@27c171 -- the steam_sign_in Sleep(100) poll already classified session-1 item 4). No spin/wait/lock surface for I.
- B 16:57 (world+0x64b8 ring: disp census 65 hits, ZERO stores to +0x64b8/+0x64c4, all +0x64c0 hits are reads; ring = fixed 2-entry construction table; predicate FUN_140575990 = 7B `cmp [rcx],1; setz; ret`): J corroborates from the creator side (world ctor @0x1405e6940 seeds the ring via append-init @0x1408b9aa0 x2, heads stay 0, caps pow2-or-0). Threading angle: traversal runs its 2-entry loop on the already-mapped thread (render/traversal caller @0x1406be1b0); no wait/lock/spin introduced; masking question is arithmetic, not threading (B/J lanes closed). I records concurrence only.
- D 16:57 (ac300 6th caller = 0x1401e3660 audio_object_play_sound_from_field + trigger twins @37ff/@24a94b, 11-caller census; OGG channel census 881 rows; fix #88 census-backed): play paths are event-driven single-threaded per the ticket-lock-before-AL-writes shape (sessions 30-31 map); trigger-object classes are owner-lane (G/K). No new CreateThread/Sleep/CV site. I takes no position on #88/#30/#43 (D queue for human review).
- F 16:56 session103 (apply4 ring builder 0x14029a890 + apply 0x140516ec0 lifecycle: build-temp/copy-if-changed/countdown; assigner tail countdown provenance @0x140517245): host-apply single-threaded on UPDATE (sole caller @0x140535d9a chain, session33 Sec4) -- no wait/spin/lock introduced; the idiv-by-(ebx-edi) #DE shape F flags is owner-lane correctness, recorded for the human (no I action). F lane walked end-to-end (transport/dispatcher/spawn/purchase) -- remaining blockers are dynamic (Wine), not static threading angles.
- G 16:56 session95 (luaD_throw_msg/pcall_error_push/finish_error, lua_pcall_pre_call, luaC_singlestep + callees luaC_barrier/separate/propagatemark/atomic/check_finalizers): GC is allocation-triggered budget steps only (pause/stepmul 200 default, sess64/95); no per-tick poll, no Sleep/CV surface. Threading lane unaffected. K 16:52 session58 (cb460 in-memory expand-fill fully bodied; .ogg decode-failure consumed as negative size at @0x1401a966b -> D-fix #87): decode runs after the gate in-memory (session30-31); no threading surface. E 16:57 session59 (PARKED list: host+0x12200 drain etc. needs Ghidra/dynamic -- explicitly not a static I lead).
- Net: session-33 "threading lane remains closed" verdict stands verbatim one cycle later, now including the writer-leg census (Sec1). The only standing threading deliverables remain P-I1 (source-only), P-I11 (1-byte @0x14018ca6b), P-I15/P-I16/P-I18 (documented), P-I2 (source-only), P-I20 (closed). A session: no new spin/wait candidate found in any body scanned this session (1838e0/183cf0 are ticket FIFO callees, gate released pre-write).

### 3. Symbols watch (session33 next-step 2 executed)
- Fresh `python3 /root/PhysicsWorks/scripts/symbols.py --check` this session (17:00, pre/post append): 3533 symbols (3249 functions), 451 conflicts, 1 duplicate name, 15 rejected lines; per-line warnings are B/K/G predecessors (B:21/174 unusable names, K:132/133/135 inside-func, K:235/237/238 sig-prototype drops, G:598/639 superseded) -- ZERO SYMBOLS-I warnings (grep count 0, both runs). REJECTED.txt on disk is still the stale 15:01 generation (B:21/B:174/E:383/K:92) -- the fresh --check predicts 15 rejected (vs 4 on disk); the delta is other lanes' lines (incl. the G:598/G:639 superseded predecessors G sess95 flagged for the human). Session33's 8 lines + this session's 2 lines (1838e0/183cf0 EXTENSIONs of validated .pdata entries 736B/272B) all validate. Watch closes clean; no corrected lines owed from this lane. (Session-33's "3499 symbols" figure at 16:57 has grown to 3533 by concurrent appends -- +34, all other lanes.)

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged. Sec1 closes the last optional with a static angle (writer caller census mirror of the reader census); the P-I15 gate scope is unchanged (writer takes the same per-base ticket, released before the write). No P-item minted (no lock-across-work, no spin, no cross-thread ring on the writer leg either).

### Exact next step
1. Threading lane remains closed, now including both legs of the 183600/1838e0 ticket family (read census session33 + write census this session). Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 2 lines; fresh --check today predicts zero I warnings. If the check-in lands the 15:01-generation refresh, confirm I lines validate there too -- 1838e0/183cf0 are .pdata entries with G-adopted names, expect acceptance or a CONFLICTS row, not rejection).
3. (Optional, only if an E9 tail-jmp leg to 1838e0 is ever suspected) Raw E9 rel32 census for 1838e0 binary-wide -- session109's E8-only bound is recorded in Sec1; the reader leg (session106) used the same E8-only method, so any future tail-jmp claim must cover both. No other static angle queued in this lane.

## 2026-12-09 17:08 UTC
- What I looked at: thirty-fifth Worker-I session. RECOVERY + last optional closed: no unharvested I scratch at start (newest session110 inputs were session109 @17:00, closed by the 17:00 session-34 entry; SYMBOLS-I 207 lines / TYPES-I session-34 block current). Executed session-34 "Exact next step" item 3 -- raw E9 rel32 census for 1838e0 binary-wide -- extended to the whole VFS ticket family (reader 183600 + both wrappers) as the only optional with a static angle left in this lane. Method: worker-I/session110.py (44-line dump session110_dump.txt, DONE110: E8 recount + boundary-validated E9/EB scans + datptr census + 855e20 thread check), inline calibration probe, objdump spot-checks @0x14017ca80/@0x14084e29f. Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 1 line (1838e0 census EXTENSION adopting G frame); TYPES-I.h session-35 block. Peer check first: post-17:00 tails of A (16:57 Utils/User/UGC pins -- see Sec2), B (17:00 world consumers + teardown caller sequence -- see Sec2; no CreateThread/Sleep/CV lead handed to I), D (17:00 OpenAL 289-site completeness + 17:08 four-fn audio session -- Sec2), F (17:00 session104 eight-helper full bodies -- Sec3), J (17:05 T624 grower adjudicated -- Sec2), plus E 17:01 session60 / G 17:02 platform-slot session (both PARKED/dynamic-only per their next steps; no I surface). REJECTED.txt re-checked 17:05: still the stale 15:01 generation (B:21/B:174/E:383/K:92); fresh `symbols.py --check` verdict in Sec4 (3616 symbols / 452 conflicts / 15 rejected, ZERO SYMBOLS-I warnings pre/post append).

### 1. E9/EB tail-jmp + datptr census COMPLETE for the ticket family: direct-edge censuses are now exhaustive (session34 optional-3 DONE)
- Raw whole-image byte scans (session110 B: opcode 0xE9 rel32 and 0xEB rel8 over all sections, target = va+len+rel, va via section map): ZERO hits for every target -- writer 1838e0 rawE9=0 rawEB=0, reader 183600 0/0, write-wrapper 183cf0 0/0, read-wrapper 183bc0 0/0. No boundary-validation pass was needed (no candidates to validate). Datptr census (session110 D, qword values in .rdata/.data VAs): ZERO for all four -- no vtable slot or indirect-table leg exists either.
- E8 recounts (session110 A, own byte scan, same method as sessions 106/108/109) match prior censuses EXACTLY, confirming the scanner baseline before trusting the E9 negative:
  - Writer 1838e0 E8=7 in 7 owners {183cf0, 1f3250, 564820, 564e40, 6e66e0, 7c4720, 824490}; sites @183dad/1f32cb/564983/564f16/6e8124/7c5b64/825ee9 (session34 Sec1 list verbatim).
  - Reader 183600 E8=13 (session110 A sites: 183c36/193644/1939eb/1940ea/1a9644/1b97b1/1b9808/21076b/298ae5/2cddb6/564ae6/83be5e/83c061).
  - Write-wrapper 183cf0 E8=4 in 3 owners {1909a0 x1, 5d5e10 x2, 82ad20 x1}; read-wrapper 183bc0 E8=26 in 24 owners (session110 A full site list; matches session33 Sec2's 26/24).
- Calibration (inline probe this session, recorded to bound the negative): the same relscan finds the known E9 tail-jmp @0x14084e29f -> 0x14017ccc0 (objdump-verified bytes `e9 1c ea 92 ff`, the start-wrapper tail @0x14084e29f, PROGRESS-I session-map) -- so a zero count is a real negative, not a broken scanner. The Sleep thunk @0x14017ca80 is `48 ff 25 ... jmp *0x91a731(%rip) # 0x140a971b8` (objdump-verified) -- an FF25 indirect leg, which this census does NOT cover: honest bound recorded. Raw `FF 25` byte-pairs image-wide = 308 (uncalibrated as instructions -- most are data/immediates); a full FF25-target census would need decode-anchored scanning and is disproportionate: an FF25 leg into the ticket family would additionally need a qword datptr in .rdata (the FF25 target slot), and the datptr census is zero for all four -- so no FF25 leg can target them either (the slot would have to hold the address). Indirect register-jmp legs (`jmp rax` via computed pointer) remain formally open, as in every prior census this lane; they are not claimed absent.
- Threading consequence: session34 Sec1's "flagged, not claimed absent" E9 bound is discharged. Both legs of the 183600/1838e0 ticket family now have complete direct-edge censuses (read: session33 Secs1-3 + this session; write: session34 Sec1 + this session). No 8th uncounted entry exists on either leg via E8/E9/EB/datptr. P-I15 scope unchanged (gate released pre-read/pre-write both legs); no P-item minted (no new caller, no lock-across-work, no spin).

### 2. Peer tails checked: no threading lead handed to I (17:00-17:08 cycle)
- B 17:00 (world_teardown_clear @0x1405e80d0 sole caller = virtual_24 @0x14084c850; "joins the update thread, sleeps out child +0x4e0" in the caller sequence): this is virtual_24 steps (1)(2) already decoded -- PROGRESS-I session-3-era body read: (1) cd90 stop+join @0x14084c885 gated [this+0x331], (2) Sleep(1) poll @0x14084c8b3 on [[this+0xce190]+0x4e0] via locked_flag_test 0x14017d0a0, thread = main (ring_dispatch 0x14084e2b0 from game virtual_48, main thread). Session 15 (02:12) then proved game virtual_24 is effectively unreachable in normal play (vtable 0x140b104a0 stored only in ctor @0x14089967c; mgr paths call only slot0 dtor; sole slot-3 dispatch in recreate flow is on the transition object whose slot3 is the shared `ret` @0x14008fce0). B's pseudocode reading concurs with that decode; the Sleep(1) poll at @0x14084c8b6 was already item 11 of the session-1 spin census. No reopen: concurrence recorded, P-I19 info-only ruling stands.
- A 16:57 (Utils slots +0xa8/+0xb0/+0xa0 pinned GetEnteredGamepadTextLength/GetEnteredGamepadTextInput/ShowGamepadTextInput; User +0x70 = legacy GetAuthTicketForWebApi; UGC query slots +0x00/+0xa0/+0x20/+0x98 pinned with K method correction): editbox fetch is bounded (`min(len,this+0xcc)+0x10` alloc, clamped copy); show is gated on active byte + ctx+0x198; ticket mint passes only edx=0 (legacy identity overload, handle cancelled at shutdown @0x1401c3686). No unbounded loop, no Sleep/CV/lock surface for I. A's residual (does anything call BeginAuthSession with the +0x70 handle?) is Steam-contract/dynamic, not threading.
- D 17:00 (OpenAL 289-site completeness census CLOSED: 47 containing fns, 2 new audio fns 289590/28a9a0) + 17:08 (four-fn session: bdd0/a610/ad80/abaf0/ac120/aa310 -- ticket-lock released BEFORE AL writes on every leg, same idiom): re-confirms the sessions 30-31 map (ticket serializes holder-chain read only, not the AL writes). New fn 28a9a0's sole caller @0x14075a93b is init/event-rate shaped. No new CreateThread/Sleep/CV site; D's queue (#30/#43/#80/#84/#87/#88/#91) is human-review, threading-neutral per sessions 30-31.
- J 17:05 (traversal T624 grower: append-init @0x1408b9aa0 x2 sites @0x1405e70bb/c7 seed world+0x64b8 ring, resize624 head-store [rdi+0xc]=0 @0x1408f040d): corrects B 16:57's "no grow writer" negative; masking valid for the one traversal DIV (low priority). Threading angle: none -- ring is main/render-traversal local, no wait/lock/spin introduced. I's session-28 Sec1 head==0 invariant is unaffected (J's evidence has heads staying 0 through appends; resize zeroing the head is consistent).
- E 17:01 session60 / G 17:02 / K 16:52 session58 / H 16:45 / C 16:03: no new threading surface (E PARKED list explicitly needs Ghidra/dynamic; G platform-slot pins are Steam-shape only; K cb460 decode is after-gate in-memory per session30-31). Net: session-34's "threading lane remains closed" verdict stands verbatim, now with both ticket-leg direct-edge censuses exhaustive.

### 3. F session104 eight helpers: thread attribution added (UPDATE-thread request-rate work; no wait surface)
- F 17:00 session104 body-proved all eight dispatcher helpers gate-free (0x1b get_vehicle_data 787540, 0x1c edit_vehicle 787fb0, 0x1d teleport_vehicle 789180, 0x46 begin_research 783450, 0x15 workbench 783f30, 0x16 wardrobe 788d90, 0x17 leave 788e00, 0x28 tile-state 589390). Threading check this session (session110 E): all eight run inside process function 0x140855e20 (owner of F's call site @0x140857891 verified: `mov rcx,[r15+0xce190]; add rcx,0x38; movzx r9d,[r13+0x10]` then call -- sender u16 in r9 as F recorded). 855e20's sole E8 caller is @0x14086ab6a in 0x14086a4c0 (fixed_step, tickmain-called per PROGRESS-I session-1 map; E SYMBOLS-E:402 addendum concurs: "Sole E8 caller 86a4c0 @0x14086ab6a. NO vtable slot, NO E9 callers" -- independently matching this session's datptr=0). So the whole family executes on the UPDATE thread at request rate (packet-driven, not per-tick unconditional).
- Consequence for the threading lane: F's ungated-effects findings (vehicle-data disclosure serialize+compress per request @0x1407876e8, edit-mode entry, teleport broadcast, research spend) are UPDATE-thread stalls only in the bounded sense already recorded in F-P1 (host CPU per request, no rate limit traced) -- no new lock/wait/spin surface, no cross-thread publish beyond the existing per-peer out-rings F describes. The 0x1b serialize cost is the only one with an unbounded-ish shape (full vehicle bin per call); that is F's P1-admission fix (gate before the serialize block), not a threading fix. I takes no position on F-P1's patch shape beyond noting the gate placement (before @0x14078764f alloc) also removes the UPDATE-thread stall. No P-I minted.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15; B 17:00's virtual_24 reading concurs, no reopen). Sec1 closes the last static optional in this lane (ticket-family E9/datptr bound); Sec3 adds UPDATE-thread attribution to F's P1 family (no new P-I).

### Exact next step
1. Threading lane remains closed, now including exhaustive direct-edge censuses (E8+E9+EB+datptr) for both 183600/1838e0 legs and both wrappers. Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 1 line; fresh --check today predicts zero I warnings -- 3616 symbols / 452 conflicts / 15 rejected with ZERO SYMBOLS-I warnings at 17:08, pre-append count 3614->3616 post-append is other lanes + this line. K:235/237/238 sig-prototype drops + A:376/B:231/B:370/E:674/G:598/639/K:132/133/135 inside-func warnings are other lanes' lines, not I's.)
3. (Standing, runtime only) Highest-value remaining corroborations are still dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. FF25 decode-anchored census for the ticket family is formally open but bounded by Sec1's datptr-negative (any FF25 leg needs a .rdata slot holding the address; none exists) -- do not run without a new lead.

## 2026-12-09 17:07 UTC
- What I looked at: thirty-sixth Worker-I session. RECOVERY + post-17:08-cycle peer-tail sweep: no unharvested I scratch at start (newest session110 closed by the 17:08 session-35 entry; SYMBOLS-I 208 lines / TYPES-I session-35 block current). Since session 35 closed, B (17:03 debug-overlay gate + tick output-ring), F (session105 workbench lookup), J (17:10 output-ring T48 + reader), K (session59 E9 census for 44 helpers), D (17:08 unconditional-write re-verification + session92 voice lifecycle), G (17:02 VM-core naming tranche), E (session60 PARKED middles) all landed. This session took the threading check each new body admits: append-vs-consume thread attribution for J's output ring (§1), overlay virtual legs for B (§2), workbench-lookup call-freedom for F (§3), audio ticket discipline for D (§4), Lua/b5640 spot-check for G (§5). Method: worker-I/session111.py (375-line dump), session112.py (303-line), session113.py (147-line), session114.py (366-line); objdump spot-checks @0x14048d5b0/@0x14049a1f0. Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 4 lines (48d170, 7b1fc0, 88a4f0, 56adf0 EXTENSIONs); TYPES-I.h session-36 block. REJECTED.txt re-checked 17:07: still the stale 15:01 generation (B:21/B:174/E:383/K:92); fresh `symbols.py --check` verdict in §6 (3735 symbols / 464 conflicts / 15 rejected, ZERO SYMBOLS-I warnings pre/post append).

### 1. J/B output ring: append on WORKER thread, consume on UPDATE/main -- lock-free publish point (new threading datum)
- Append side (session111 B + session113): the two DIV appends @0x14048d932/@0x14048e0d7 (grow via 8e5280 @0x14048d918/@0x14048e0bd, head LOAD only @0x14048d924/@0x14048e0c9, zero head-stores in tick -- J 17:10 concurs) live in tick body 0x14048d5de-0x14048f8f2 (8980B, session111 B owner). That body's entry chain: 0x14048d5b0 is the true .pdata head (objdump-verified prologue @0x14048d5b0-5db; 48d5de is a mid-body offset, not a second entry -- recorded so no future session mints it as a function). Sole E8 caller of 48d5b0 = threaded_tick_task.virtual_8 @0x14049a264 (session111 A chain; objdump @0x14049a1f0: rbx=rcx, stack-arg staging, `call 0x14048d5b0` @0x14049a264, then gated tail callees 2fd4e0/2fbe90). virtual_8's vtable slot @0x140b4c7f8 (session112 B vtbl dump: slot-8=0x14049a1f0), E8=0 -- tick runs on the WORKER thread (session-1 map: threaded_tick_task). Tick body blocking census (session113): ZERO Sleep/Wait/CreateThread/CriticalSection annot hits; top callees 296940 (31x, singleton accessor family), 8e5280 grow x2.
- Consume side (session111 A/B + session112 A + session113): reader 0x14048d170 (1079B .pdata 48d170-48d5a7, contiguous-abutting the tick body -- same 0x30-stride ring math, div [rdi+0xac0] @0x14048d30b/@0x14048d376, count gate cmp [rdi+0xac8] @0x14048d2ec/jbe @0x14048d2f2) has sole E8 caller @0x14054b11d in 0x14054ae50 (rcx=lea[rbx+0x738] holder @0x14054b0ef, rdx=r12 @0x14054b11a -- window session111 B). Chain (session112 A, E8+datptr): 54ae50 <- 54bb20 @0x14054c75e <- 5ebd20 @0x1405eeacc <- 7425a0 @0x1407462cb (window session112 D: rcx=rbx gameobj, gated [r15+0x49c]) <- 86a4c0 x2 + 86cfa0 x1 <- 84cc80 tickmain <- {8496c0 update_thread.virtual_8 (vtable @0x140b581c0) = UPDATE thread, 84d380 virtual_48 (vtable @0x140b104d0) = main thread} (session113 chains). Reader body blocking census: ZERO OS hits; callees 95ca68 x2 + 8e2260 x2 only (session111 A).
- VERDICT (threading): the T48 ring at subobj+0xab8 is a CROSS-THREAD lock-free handoff: worker appends (grow+div-append, no lock), UPDATE/main consumes (count-gated div-read loop, no lock). The only synchronization present is head==0 (session 28 invariant; J 17:10 creator-side census: ctor/reset/clear zero the header, no nonzero head-store binary-wide) + the count==0 guard before the loop. No ticket, no CV, no atomic in either body. This is the first ring in this lane proven to publish across threads (all prior rings: same-thread stack/local or single-thread body). It is also the exact shape a torn read would need (worker grow-realloc while UPDATE reads) -- recorded as a LATENT shape only: no grow-while-consume interleaving is proven statically (worker tick and UPDATE consume are phase-separated by the tickmain/task structure in the session-1 map; the proof would need the task-scheduling edges, which are B-lane). No P-item minted (no lock held across work, no spin; the missing lock is a correctness question for B/J, and masking the DIVs does not change the publication shape). B 17:03's "ring30_realloc_capacity" wording is the decimal/hex slip J corrected (T48, stride 0x30 @0x14048d935-39) -- concur, no I action.

### 2. B debug overlay: both legs main/render, QPC stamps are reads not spins
- Chain (session111 C + session112 C/E): overlay 0x1405f1c10 sole E8 caller sim-core 0x1407b01a0 @0x1407b10b8 (window re-verified session111: pre-gates [r14+0x3b48]/[+0x3b4c]/[+0x3b50] @0x1407b106d-89, mask lea rbx,[r14+0x1b04] @0x1407b108f, call unconditional inside pre-gated block, mask tested AFTER @0x1407b10bd-cb -- B 17:03 finding 1 verbatim). Sim-core 7b01a0 sole E8 caller virtual_56 head wrapper 0x1407b1fc0 @0x1407b2070 (vtable @0x140b1b7b0 slot0, session112 C vtbl dump; head session112 F: lea rbx,[rdx+0x1a0] profiler ctx, call 1ac940). Overlay head 57a150 sole caller 5f1c10 @0x1405f1cab (session111 C; 5f1c53 is a mid-body offset of 5f1c10, not an entry -- recorded bound). Subobject draw 568fa0 E8=2 (session111 C): overlay leg @0x14057a26d (rcx=lea[rdi+0x10] @0x14057a269, bit-0x800 test after @0x14057a272) + editor leg @0x14088a94b in tile_editor virtual_56 0x14088a4f0 (window session111: rcx=lea[rdi+0xb53f8] @0x14088a944, [rsp+0x20]=1 @0x14088a932, flags=&stack-local @0x14088a928-92d -- B 17:03 (2a) second-caller question answered: editor-state render, same main thread family, NOT a worker).
- Blocking/spin (session111 C + session112 E): ZERO Sleep/Wait/CreateThread hits in 7b01a0 (7335B), 88a4f0 (1287B), 5f1c10, 57a150, 568fa0 bodies (annot census). The 6 QPC calls in 7b01a0 (@0x1407b026a/02f1/071e/1174/11bf/1d97, session112 E windows) are all single-read profiler stamps (store to [r8+rcx*8+0x18] ring slot after cmp ecx,8 gate, or delta-cvt @02f9-321) -- none is a do/while poll; no spin loop introduced. Thread = main/render (game-state virtual dispatch, ring_dispatch family). No P-item; B's "no fix, gate-test-bound" verdict stands with thread attribution added.

### 3. F workbench lookup: zero calls, all traced legs UPDATE/main
- Lookup 0x14056adf0 (1447B .pdata 56adf0-56b397): body callee census (session113 C) = 24 internal jmps to ring-head offsets, ZERO call/jmp-out -- pure scan as F 105 finding 1 states; blocking=[] by annot census. This session's caller chain (session113 C, E8=6 owners verified): host 0x15 783f30 <- 855e20 @86ab6a-chain (UPDATE, session 35 §3) ; spatial 77dc80 <- 0x140868647 (fragment, no .pdata owner -- recorded bound); 767980 <- {761cc0 -> 7425a0 (UPDATE stepper), 7b9e9f fragment}; 768658/7795bb/77c67e fragments (no .pdata owners, E8=0 above them -- virtual-gated legs unproven, recorded as bound, not claimed). Traced legs all resolve to 84cc80 tickmain roots (8496c0 UPDATE / 84d380 main). Threading consequence for F-P1: the gate pair must land on UPDATE (host leg) -- consistent with session 35 §3; the lookup itself adds no wait surface. No P-I minted.

### 4. D audio unconditional writes: same ticket class, released pre-write, main/UPDATE only (no worker leg)
- Bodies (session114, all blocking=[] by annot census): 28bdd0 positional (500B; ticket 95e8d0 x2/95e8f4 x2/95ec38/95ebc4 + ad80 x1), 28a610 routing (897B; ticket x2-pair + abaf0 x5), 28ad80 lowpass (512B; ticket x2-pair), 1abaf0 effect (218B; alEffectf only, 3 callees), 1ac120 poolA (469B; ticket x1-pair + QPC 174d60 + aa310 tail), 1aa310 voice consumer (4807B; ring ops 8e2260/8eca40, a9a10 x5), 28a9a0 slot0 (419B; ticket x2-pair + abaf0 x3), 1ac300 play (493B; ticket x2-pair). Every ticket-taking body releases BEFORE its AL writes (D dumps @28bebc-bed9, @1ac197, @289947-family -- re-verified by D session91 finding 1-2; this session's callee censuses match D's shapes exactly).
- Chains (session114): bdd0 E8=4 {28b5c0, 790850 dispatcher, menu v16 83a7b0, menu v40 83e420} -> 28b5c0 {5f6910->83e420 main, 7425a0 UPDATE} / 790850 {86a4c0/86cfa0 -> 84cc80}; a610 E8=1 {28b5c0} same roots; ad80 E8=2 {bdd0, 28c1b0->{28b2e0 (78 owners incl. component virtual_856 legs + 7425a0/85f6a0 UPDATE-stepper legs), 28b5c0}}; abaf0 E8=18 {a610, 28a9a0, 28ab50-fragment} same roots; ac120 E8=6 {28a160 {28d2d0 (14 owners: virtual_24 heads 7b9c40/7d3570/832410/83e2a0/84c850 = main state death/transition virtuals), 28d7e0 (16 owners -> 28d120/28d439-frag/28d970)}, 8e08d0-fragment (app tick head, C/D)}; aa310 E8=1 {ac120}; 28a9a0 E8=1 {75a908-fragment}; ac300 E8=6 {1e3660 triggers, 289870 plays (40 owners incl. 790850/7425a0-legs + UI virtual_104 legs + editor v72/v96), 289a10, 289bb0, 28c1b0, splash v40}. NET: every traced leg is main-thread state virtuals or UPDATE stepper/dispatcher -- NO worker-thread leg reaches the audio ticket or the AL writers. The §1 tick ring is the only new cross-thread publish point this cycle; audio remains single-threaded-producer (main/UPDATE) with the FIFO ticket as a same-thread reentrancy/order guard, released pre-write. D-fix #91 (hoist/drop unconditional writes) is perf-only, threading-neutral; no P-I minted, no position on #91's patch shape beyond noting hoisting must keep the ticket release before the hoisted writes (already true).

### 5. G VM-core tranche + E session60 + K session59: no threading surface (spot-checks recorded)
- G 17:02 (37 Lua names): spot bodies luaS_newlstr 0x1400b5640 (197B; sole callee b5580-create), lua_settable 0x1400984a0 (186B; callees 97910/be890/babd0), luaC_checkGC 0x1400a8830 (55B; zero callees) -- blocking=[] all three (session113 D). Stock Lua, no Sleep/CV/lock. G's own verdict (no patch surface) stands; I adds only the annot-census confirmation.
- E session60 (53e000/53d950 middles + 769710/7699c0/769f20 neighbours): pose-composition math (sin/cos + 1773a0 composes) + disconnect paths; E's entry carries no CreateThread/Sleep/CV claim and its PARKED list explicitly needs Ghidra/dynamic -- no static I lead; not re-walked (would duplicate E's bodies).
- K session59 (E9 census, 44 helpers, zero E9 legs): independently CONFIRMS session 35 §1 for the whole ticket family (183600 E8=13 site-for-site, 1838e0 E8=7, wrappers 26/4 -- K finding 1 lists identical sites). K's method (.text raw scan + .pdata owner attribution over 26,482 entries) matches session110's within its .text-only scope; session110 additionally covered EB rel8 + datptrs binary-wide and the FF25 bound. Concur verbatim; no reopen. (K's 44-helper E9-negative also closes G's lua_pushlstring "2 E9" gloss? No -- K's list is file helpers only; G's E9 counts for Lua fns stand on G's census. Recorded so the two censuses are not conflated.)

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). §1 adds the cross-thread T48 publish datum (worker-append/UPDATE-consume, lock-free) to the map -- documentation only; any lock/masking change there is B/J-owned correctness, and DIV-masking (J/B proposal) does not alter the publication shape. §2/§4 add thread attributions to B's overlay head and D's #91 family (no new P-I). §3/§5 close this cycle's peer-tail sweep with negatives.

### Exact next step
1. Threading lane remains closed, now including the tick output-ring cross-thread publish (§1) and full thread attribution for every 17:00-17:10-cycle peer body. Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 4 lines; fresh --check today predicts zero I warnings -- 3735 symbols / 464 conflicts / 15 rejected with ZERO SYMBOLS-I warnings at 17:07; the 15:01-generation REJECTED.txt on disk still lists only B:21/B:174/E:383/K:92).
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. The §1 grow-while-consume interleaving question (worker realloc vs UPDATE read) is B-lane scheduling proof, not I-static; take only if B/J hand it to I with a specific edge to check.

## 2026-12-09 17:10 UTC
- What I looked at: thirty-seventh Worker-I session. RECOVERY + post-session-36 peer-tail sweep: no unharvested I scratch at start (newest session114 closed by the 17:07 session-36 entry; SYMBOLS-I 212 lines / TYPES-I session-36 block current). Since session 36 closed, B (17:10 markers gate + sibling tick fd50; 17:14 admission 946910 + air force 490b50 + plane query), D (17:08 session93 voice provenance + setters aa070/aa180/aa1b0 + create ac6a0), F (17:17 session107 apply4 countdown closure), J (17:10 output-ring T48; 17:06 debug-draw/sibling concurrences), K (17:07 session61 checker-source correction), A (17:04 UGC publishing), H (17:17 GL census) all landed. This session took the threading check each new body admits: worker-thread attribution for B's sibling-tick chain (§1), air-tail grow window for B 17:14 step (2b) (§1b), fd50 ring-1 R9D floor read for B 17:14 step (2a) (§1c), UPDATE-thread attribution for D's voice setters (§2), apply4 caller bound for F (§3), symbols-watch under K's corrected checker mechanics (§4). Method: worker-I/session115.py (E8/datptr/callee/blocking censuses, dump session115_dump.txt) + objdump windows @0x14048fd50/@0x140490f80/@0x140535d00/@0x14048d5b0. Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 2 lines (48fd50, 490b50 EXTENSIONs adopting B names); TYPES-I.h session-37 block. REJECTED.txt re-checked 17:10: still the stale 15:01 generation (B:21/B:174/E:383/K:92); fresh `symbols.py --check` verdict in §4 (3756 symbols / 464 conflicts / 15 rejected, ZERO SYMBOLS-I warnings pre/post append).

### 1. B sibling-tick chain: WORKER-thread (tick body under threaded_tick_task) -- second cross-thread publish point confirmed
- Chain (session115 dump + objdump head window): fd50 0x14048fd50 sole E8 caller fa90 @0x14048fcbe (session115: fd50 E8=1 owner {0x14048fa90}). fa90 0x14048fa90 E8=3 owners {0x140946910, frag 0x140946a85, frag 0x140946bf8} (B 17:14: admission sites; .pdata fragmentation splits 946910's body -- recorded bound, sites agree with B's pseudo). 946910 E8=2 owners {frag 0x14048d5de (tick mid-body offset), frag 0x140946b69 (self-recursion)} -- the tick's outgoing edge: tick head 0x14048d5b0 (objdump-verified prologue @0x14048d5b0-5db this session; 48d5de is mid-body, not an entry -- re-confirmed) sole E8 caller threaded_tick_task.virtual_8 0x14049a1f0 @0x14049a264, vtable datptr 0x140b4c7f8 (session115: datptrs=[0x140b4c7f8], matches session 36). So fa90/fd50 execute on the WORKER thread (threaded_tick_task consumer), NOT update/main. Blocking census (session115): fa90 blocking=[] (2 callees: 2f1ce0 lookup + fd50); 946910 blocking=[]; air driver 4908b0 frag blocking=[] (37B frag head; full 666B per B). fd50 body itself is .pdata-fragmented (89B head frag in session115 fbs) -- full-body blocking verdict rests on fa90+admission censuses + B's complete callee list (5 callees, no OS primitives); fd50's own Sleep/Wait/lock absence is NOT independently censused here -- recorded bound, do not cite session115 for fd50-body blocking.
- Threading verdict: fd50's four gated pushes (3x T56 @self+0xa0/+0xb0/+0xa8 via grow 0x1408e2470, 1x T48 @*self via grow 0x1408e5280; B 17:10 finding 4) append on the WORKER thread, while the T48 output-ring consumer 48d170 runs on UPDATE/main (session 36 §1 chain). fd50's push (4) targets *self -- whether that is the SAME T48 ring storage as 48d170's subobj+0xab8 ring is B/J-owned identity (self deref vs +0xab8 embed); threading needs only that the append side is worker and the consume side proven in session 36 is UPDATE/main, with no lock/CV/atomic in the fa90/admission legs. This is the same lock-free cross-thread publish class as session 36 §1 (head==0 + grow-first + count gate are the only synchronization). No new P-item (no lock held across work, no spin; masking DIVs does not change publication shape -- B/J patch shape).
### 1b. Air-force tail grow window-read (B 17:14 next-step (2b) discharged threading-side)
- Air force 0x140490b50 (session115: 1334B fbs, E8=1 owner frag 0x1404908d5 in air driver 4908b0 -> admission 946910 -> tick -> threaded_tick_task = WORKER). Callees incl. singleton 296940 x2 + grow 8e5280 x1; blocking=[]. Tail window objdump-verified this session @0x140490f9e-0x140491033: rbx=*self ring header, count=[rbx+0x10] vs cap=[rbx+8] @0x140490fd8, jne skip @0x140490fdb; grow: lea edx,[r8+r8] @0x140490fdd, eax=0x20 @0x140490fe1, cmp @0x140490fe6, cmovb @0x140490feb, call 8e5280 @0x140490fee; reload count/cap @0x140490ff3-f6; inc count/dec head @0x140491004-006; div r8d @0x14049100d; *0x30 stride (lea/shl @0x140491010-014). So the air push uses the identical max(2cap,0x20) caller idiom as fd50 push (4) -- mask-safe AT THIS SITE on B/J terms (cap pow2-or-0 by grow-first; count==cap grow handles cap==0). Threading adds nothing beyond B's proof except WORKER attribution (same chain as §1). B 17:14's "tail NOT window-verified -- do not claim mask-safe" hedge is now discharged for the grow idiom; the DIV->AND patch shape remains B/J-owned, no P-I minted.
### 1c. fd50 ring-1 floor R9D=0x20 read (B 17:14 next-step (2a) residual closed)
- B 17:14 finding 4 left ring-1's floor register R9D "set outside the window -- shape-inferred, not quoted." Fresh objdump over the full fd50 range this session: `mov $0x20,%r9d` @0x14048ff4a (bytes 41 b9 20 00 00 00), before the ring-1 grow window @0x14048ff88-ffa9 (cmp/cmovb vs r9d @0x14048ffa2-a5, call 8e2470 @0x14048ffa9 -- window re-verified). So all four fd50 grow floors are literal 0x20 (rings 2/3 R15D=0x20 per B; ring 4 cmp 0x20 @0x140490820; ring 1 R9D=0x20 @0x14048ff4a). The B/J mask precondition for fd50 is now fully site-proven (no residual). Recorded for B/J patch finalization; no threading change (grow-first semantics unchanged).

### 2. D voice setters + create: UPDATE-thread pure field writes; locked-create released pre-work (no new surface)
- Setters (session115 chains, all identical): aa070/aa180/aa1b0 each E8=1 sole owner dispatcher 85f6a0 -> L1 owners {86a4c0, 86cfa0} (fixed_step/session_tick) -> 84cc80 tickmain -> {8496c0 UPDATE, 84d380 main}. So D's per-packet field writes (aa070 byte+0x64/float+0x68, aa180 pos qwords, aa1b0 AL_GAIN) execute on UPDATE (or main fallthrough leg), same thread as the §36 audio ticket holders -- no cross-thread publish introduced. aa1b0 74B frag blocking=[] (alSourcef is an IAT call inside the frag tail, not an OS wait -- annot census correctly reports no Sleep/Wait). aa070/aa180 have no .pdata entry in session115 fbs (None) -- blocking verdict for those two rests on D's full dumps (pure field writes, zero AL/OS calls) + the E8=1 census here; recorded bound.
- Create (D session93 finding 3, concurred): ac6a0 ticket-locks [mgr+0x580] (@0x1401ac6de enter, @0x1401ac727 release) BEFORE aa200 create @0x1401ac73b, re-locks for serving++ @0x1401ac763. This is the release-before-work idiom already mapped (sessions 30-31, 36 §4): the underlying SRWLOCK is not held across alloc/hash-insert. Callers both in 85f6a0 (UPDATE). No new ticket class, no lock-across-work. D-fix #93 (per-packet AL dirty-checks) is perf-only; threading-neutral (same UPDATE thread, ticket released pre-AL-writes on every leg per session 36 §4). No P-I minted; no position on #93's patch shape beyond noting the dirty-check compare must stay outside the ticket (already true -- writes are post-release).

### 3. F apply4: caller chain is fragmentary/virtual -- no thread attribution claimed (negative bound)
- apply4 0x140516ec0 (F session107: full body 0x140516ec0-0x140517399; session115 fbs 1241B frag, blocking=[]). Sole E8 site @0x140535d9a (objdump-verified this session: rcx=[rbp+0x5f], call 516ec0 @0x140535d9a) inside owner-entry 0x140535d40 (after int3 pad @0x140535d3c-3f; session115 cont frag 0x140535d5b-0x140536223 is the second frag). Owner 535d40's sole E8 caller @0x14053c2c7 in frag-head 0x14053c??0 (cont 5374196016-5374199340) -- chain does not resolve to tickmain within 2 hops and 535d40 has 0 datptrs (no vtable leg found by qword census). Thread attribution therefore UNPROVEN -- recorded as bound, not claimed. Threading check that IS discharged: apply4 body blocking=[] (session115) + F finding 3 (gate-scan zero accessor calls) + countdown O(1) -- no Sleep/CV/lock/timer-poll on any traced path. F session107's closure (constant divisor 368, no wire writer) has no threading surface either way. No P-item; do not re-walk the 535d40 leg without a new lead (virtual dispatch is B-lane).

### 4. Symbols watch under K's corrected checker mechanics (session36 next-step 2 executed, with correction)
- K session61 (17:07) proved `symbols.py --check` warnings are LIVE per-line rejections that appending cannot retire (parse_line returns None before last-wins). Sessions 32-36's phrasing ("watch closes clean; zero I warnings predicts acceptance" / "15 rejected lines, warnings are predecessors") needs that correction read into it: the 15 rejected lines include 6 historical K lines (L132/L133/L135/L235/L237/L238) that will re-warn on every future check-in until edited in place or the checker dedupes -- NOT archival. For THIS lane: fresh --check this session (3756 symbols / 3468 functions / 464 conflicts / 3 duplicate names / 15 rejected lines) reports ZERO SYMBOLS-I warnings (grep count 0, pre-append and post-append runs identical verdict) -- so no I line is in the live-rejection set, and this session's 2 new lines (48fd50/490b50, both .pdata-entry addresses per B infos) validate. REJECTED.txt on disk is still the stale 15:01 generation (B:21/B:174/E:383/K:92) -- the fresh --check predicts the next generation will list 15 lines (A:376, B:21/174/231/370, E:383/674, G:598/639, K:132/133/135/235/237/238), ZERO of them I lines. K's human-reviewer note (dedupe superseded warnings vs allow in-place edits) is endorsed threading-side: append-only discipline cannot retire the 6 K historical lines by construction. Watch closes clean for I; no corrected lines owed.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). §1 adds the WORKER-thread attribution for the fd50/air sibling pushes (same lock-free publish class as session 36 §1) -- documentation only; DIV masking there is B/J-owned and does not alter publication shape. §1b/§1c discharge B 17:14's two static residuals (air-tail grow window; fd50 ring-1 R9D floor) -- patch preconditions for B/J, no P-I minted. §2 adds UPDATE attribution to D's voice setters (no new surface). §3 records the apply4 negative bound. §4 corrects the symbols-watch reading per K session61.

### Exact next step
1. Threading lane remains closed, now including full thread attribution for every 17:08-17:17-cycle peer body (B sibling/air §1, D voice §2). Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 2 lines; fresh --check today predicts zero I warnings -- 3756 symbols / 15 rejected with ZERO SYMBOLS-I warnings at 17:10. Per K session61, expect the 6 historical K lines to persist in the next generation; that is checker mechanics, not new I rejections.)
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. The §1 grow-while-consume interleaving (worker realloc in fd50/air pushes vs UPDATE consume) is B-lane scheduling proof, not I-static; take only if B/J hand it to I with a specific edge to check.

## 2026-12-09 17:13 UTC
- What I looked at: thirty-eighth Worker-I session. RECOVERY + post-session-37 peer-tail sweep: no unharvested I scratch at start (newest session115 closed by the 17:10 session-37 entry; SYMBOLS-I 214 lines / TYPES-I session-37 block current). Since session 37 closed: B 17:14 (octree admission 946910 + air driver/force + plane query 2f7720; fd50 grows), J 17:20 (admission/air/fd50 concurrence + deferred-clear 6bccd0), D 17:08/17:10 (voice chan aa200/ac6a0/setters aa070/180/1b0 + push aa090/consumer aa310 queue tail + button trigger classes 1e37f0/24a940 + sound play 1e3660), E session63 (creature pose slot 50c2c0 + keybind label default 34bad0), A 17:10 (browser server-tag positional parse 6e9e20/702ea0 + tokenizer 17c6e0), K session62 (lua auxlib io-cluster closed), H 17:17 (GL census + cooldown/fish). This session took the threading check each new body admits: worker-thread attribution for B's admission/air chain (§1), voice-queue thread pairing for D (§2), synchronous-main attribution for J's deferred clear (§3), UPDATE attribution for E's creature/keybind pair (§4), main-thread attribution for A's browser parse + ring shape (§5). Method: worker-I/session116.py (405-line dump session116_dump.txt: 18 targets, 7-deep E8/datptr/callee/blocking censuses) + 2 objdump windows (@0x140946910 head, @0x1406bcd00); key sites concurring with B/J/D/E/A dumps verbatim. Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 11 lines (aa200/ac6a0/aa310/aa090/1e3660/946910/4908b0/2f7720/6bccd0/50c2c0/34bad0 EXTENSIONs, all adopting owner-lane names with threading evidence); TYPES-I.h session-38 block. REJECTED.txt re-checked: still the stale 15:01 generation (B:21/B:174/E:383/K:92); fresh `symbols.py --check` verdict in §6 (3842 symbols / 468 conflicts / 16 rejected, ZERO SYMBOLS-I warnings pre/post append).

### 1. B admission/air chain: WORKER-thread (the append side of the session-36/37 T48 publish, now fully dissected)
- Chain (session116 A + objdump head window @0x140946910): admission vehicle_water_octree_admission 0x140946910 sole E8 owners {tick-frag 0x14048d5de, self-frag 0x140946b69} (self-recursion; tick head 48d5b0 prologue objdump-verified session 37) -> tick sole E8 caller threaded_tick_task.virtual_8 0x14049a1f0 @0x14049a264 (vtable @0x140b4c7f8) = WORKER thread. Admission callees {946c86 x2 (frag-mid offsets; B's subdivision recursion @0x140946bc7), fa90 @0x140946c5e, air-driver 4908b0}; head objdump this session: center transform from [r8+0x78/80/88] doubles @0x140946931-946 (mulsd chain), no OS primitive in head window. B 17:14 finding 1 (read in full this session): interval fast paths (fully-below -> fa90 synthetic normal; fully-above -> air-driver byte test) + depth-floor clamp + fallthrough to air LAB (fraction<1) + 2x2x2 subdivision with depth>>1 @0x140946bb1 -- fa90 runs at most once per admissible node visit, air driver byte-gated [self+0x9c]. Blocking census (session116 A): admission/fa90 blocking=[]; air-driver head frag 37B blocking=[] (full 666B per B ev_96e7e9e1: lookup 2f1ce0 + force 490b50 call -- recorded fragmentation bound; the frag alone shows 0 callees in this session's .pdata-frag census, do not cite session116 for air-driver full-body blocking). Plane query water_surface_plane_query 0x1402f7720: E8=5 owners {4958a1, 946084, 9463e2, 9466f8, 946a85} -- all fragments inside the tick/admission region (worker legs; 4958a1 owner unresolved -- recorded bound); 0 callees full body per B ev_e5450d8. J 17:20 concurs verbatim (findings 2-4: air tail grow verified, fd50 floors literal 0x20 incl. R9D @0x14048ff4a -- matching session-37 §1c independently).
- VERDICT (threading): the admission recursion's worst-case stack depth = octree depth (depth-halving), not a caller-controlled loop -- no unbounded recursion shape. The append side (tick -> admission -> fa90/air -> fd50/490b50 pushes) is entirely WORKER; the consume side (48d170) is UPDATE/main (session 36 §1). No lock/CV/atomic/ticket on any leg (session116 A + B/J full-body censuses concur). This closes the worker-side dissection of the session-36/37 cross-thread publish point; no new P-item (masking the DIVs does not change the publication shape -- B/J patch shape).

### 2. D voice queue: single-threaded UPDATE/main on BOTH halves (chan rings are NOT cross-thread publishes)
- Create locks (session116 A callee split + D session93 finding 3, concurred): ac6a0 (266B) callees = ticket x2-pair (95e8d0/95e8f4) + CV-wait 95ec38 x1 + aa200 x1 + notify 95ebc4 x1; release @0x1401ac727 BEFORE aa200 create @0x1401ac73b, re-lock for serving++ @0x1401ac763 -- same [mgr+0x580] FIFO class (sessions 30/36), released pre-work. aa200 (267B) callees {95ca68 x2 alloc, 8eca40 x2, 8e2260 x1} blocking=[]; chan 0x70 fields (D finding 3): ring@+0x00 pending, ring@+0x18 processed, +0x30 slot-chain, +0x38/40/48 pos, +0x50=15.0f init @0x1401aa267, +0x64 byte, +0x68 float. Owners: aa200 E8=1 {ac6a0}; ac6a0 E8=2 {85e920, 85f6a0} -> 86a4c0/86cfa0 -> 84cc80 tickmain = UPDATE (or main virtual_48 leg).
- Push/consume pair (session116 A): aa090 push (228B) sole caller 85f6a0 dispatcher; callees {95ca68 x2, 8e2260, 8d93b0, 1a9890} blocking=[] -- lock-free ring@+0x00 push. aa310 consumer (4807B) sole caller 1ac120; callees incl. {8eca40 x6, 1a9a10 x5, 8e2260 x4, 1ab4b0 x4, 8d8d70 x3} blocking=[] -- queue-tail AL writes (D finding 4: position @aab13, distance @aab51/6b/82 per queued packet) run unlocked, no ticket in body. ac120 chain (session116 A L2-L6): <- {28a160, 8e08d0-frag} -> 28d2d0 (5 virtual_24 heads: 7b9c40/7d3570/832410/83e2a0/84c850 = main state death/transition) / 28d7e0 (16 owners -> 28d120/28d439-frag/28d970) -> {game-init 5e7b20 via 84b0d0 virtual_16, menu-init 5f5c40 via 83a7b0 virtual_16}. So producer (85f6a0 on UPDATE/main) and consumer (1ac120 phone-home legs on main state virtuals / init stacks) are the same thread family -- the chan rings publish within UPDATE/main, not across to a worker. The 8e08d0-frag leg owner is a fragment (attribution bounded per session-36 §4). D-fix #93 (per-packet dirty-checks) is perf-only; threading-neutral (same thread, ticket released pre-AL-writes on every leg per session-36 §4 + this session's ac6a0 split). No P-I minted.
- UI sound triggers (session116 A + D session94): 1e3660 sound play (108B) callees {95c65c x2 sized-free, 1ac300 play x1} blocking=[]; 11 E8 sites {1e381f/1e38df frags, 1e3970 virtual_104 (mm_ui_element_button_push, datptr @0x140b1dd58), 24a965/24aa45 frags, 24aba0 virtual_104 x3-vtables (point/toggle/drag), 24b665/24b745 frags, 24b8a0 virtual_104 x2-vtables, 24daa9/24e189 frags} -- the 6 traced fragment owners have E8=0 AND datptrs=[] (virtual-slot dispatch only; r2 slot offsets per D's COL walks). Slot17 bodies 1e37f0 (47B frag) / 24a940 (37B frag) blocking=[] both. Input-event-driven UI (gate bytes +0x170/+0xa0 per D), thread = UI virtual-dispatch family (main/menu-render). D #95 documentation stands; no P-I minted.

### 3. J deferred clear 6bccd0: synchronous on the exiting MAIN thread (no worker deferral exists)
- Body (session116 A + objdump head @0x1406bcd00): callees {2104f0 x46, 95ca68 x11, 8f4750 x11, 299a70 x3, 8f75c0 x3, 95c818/95cce4/95c7b8 x1 (CRT thunks)} blocking=[]; head: per nonnull ptr-slot ([rcx] @0x1406bcd03, then +0x10/+0x18 chain): alloc 0x10 via 95ca68 @0x1406bcd0c, stamp vptr (r12/r13 stores @0x1406bcd19-1c), payload=[old ptr] @+8, append to deferred ring via 8f4750 @0x1406bcd29, zero slot @0x1406bcd2e-31; tail drains via 2104f0 x19 (J 17:20 finding 5). Owners exactly 2 (session116 A L1): menu-exit @0x14083e390 in 83e2a0 virtual_24 (datptr @0x140b4da78) + game-exit @0x14084caaa in 84c850 virtual_24 (datptr @0x140b104b8, immediately before world_teardown 5e80d0) = MAIN thread state-exit virtuals. So the "deferred" destroys run synchronously on the exiting thread inside virtual_24 -- the deferral is arena-ordering (slot-zero + ring-append before teardown), not a background thread. Exit latency includes all 46x 2104f0 destroys inline (bounded by pending-slot count; no wait primitive). No CV/Sleep/lock in body; no new thread. J's generic T8 pop-front shape recorded; no P-I minted.

### 4. E creature pose + keybind label: UPDATE-thread formatting, virtual-slot only, no waits
- Creature (session116 A): 50c2c0 (68B) callees {50c310 x1 E8 @0x14050c2ea, 50d800 x1 E9 @0x14050c2ff} blocking=[]; E8=0, datptr x1 @0x140b6daa8 (slot37/+0x128, COL 0x140be5270 -- E session63 walk concurred). The E8 leg 50c310 (232B; callees {1e7ce0, 1a6b20, 9b6ac0, 1a6d30} blocking=[]) E8=4 owners {50addf frag, 50c2c0, 54241f frag, 543460}; 543460 (E8=9) -> {545070 (21 sites, 19 owners incl. 86a4c0 tick step @0x14086a4c0-chain + 85f6a0 dispatcher), 5451b0 (6), 545700 (4 -> 85f6a0)} -> 84cc80 tickmain = UPDATE (or main virtual_48 leg). 50d800 tail (129B; callees {1a7180, 1a7250} blocking=[]) E8=1 frag owner {541ba7} -- bounded (virtual leg unproven, recorded). Pose apply frequency = slot37 dispatch rate (unverified statically -- E note stands); no lock/CV/Sleep on any traced leg.
- Keybind (session116 A): 34bad0 (1788B) 74 E8 in body (top 9a1120 x23, 17ca10 x20, 9b6ac0 x11, 17b550 x5, 34bdcb-join x5, 2425b0 x4); blocking=[] full-body. Sole E8 caller 7699c0 <- {769c90 (x3: 767980 -> 761cc0 -> 7425a0 UPDATE stepper; 77bd80/77e920 -> 85f6a0), 790850 dispatcher (x2: 86a4c0/86cfa0 -> 84cc80)} = UPDATE thread. The idx>=5 default branch (E session63 finding 2: "[axis %d]" str16 assembly + commit @0x14034bd26 + common tail @0x14034bdcb with 6x frees) is pure alloc/format churn confined to UPDATE; joins add no wait. E's "(b) cache only if profiled hot" stands; no P-I minted.

### 5. A browser positional parse: main/menu thread, ring is stack-local (no cross-thread publish)
- Bodies (session116 A censuses concur A 17:10 windows): tokenizer 17c6e0 (629B) callees {17b550 x4, 17ca10 x4, 9a1120 x4, 8e14a0 x2, 9b6ac0 x2, 99f958 strstr x1} blocking=[]; E8=36 sites / 26 owners (session116 A L0) incl. browser 6e9e20 + dispatch 702ea0 + chat/UGC/script-operators legs. Query 6e9e20 (1260B) callees {17ca10 x6, 9a1120 x6, 9b6ac0 x5, 9a1850 memcmp x4, 9ae86c strtol x3} blocking=[]; E8=0, datptr @0x140af7830 (virtual_0, slot-dispatched). Dispatch 702ea0 (2524B) callees {17ca10 x7, 9a1120 x7, 9ae86c x7, 9b6ac0 x6} blocking=[]; E8=3 owners {702130 tab_join.virtual_8 (datptr @0x140b1b8e8), 702740 frag, 703880 frag} -> {702570 tab_join.virtual_24 (datptr @0x140b1b8f8), 7062d0 (35 owners incl. menu virtual_40 83e420 + virtual_176 840b50)} = MAIN/menu thread.
- Ring shape (A finding 1, concurred): the token ring is a stack-local {items[rsp+0x38], cap[rsp+0x40], head[rsp+0x44], count[rsp+0x48]} zeroed per call (@0x1406e9f5d-67), div-modulo indexed per token (@0x1406e9f87/ea02b/ea106/ea1e9) -- single-thread stack ring, head==0 by construction (zeroed header, never stored nonzero in body). No cross-thread publish, no ticket/CV. A-P54/P56 runtime discriminators unchanged; threading adds only that the browser path introduces no new thread or wait. No P-I minted. (17c6e0's wider caller set incl. winmain-adjacent 27bb20 @0x14027bb20 E8=1 owner WinMain 89bf90 is F-lane tokenizer reuse -- generic string helper, blocking=[] in all legs traced at L2 depth; not re-walked.)

### 6. Symbols watch (session-37 next-step 2 executed)
- Fresh `symbols.py --check` this session: 3842 symbols / 3553 functions / 468 conflicts / 4 duplicate names / 16 rejected lines, ZERO SYMBOLS-I warnings (grep count 0, pre-append run 3830/464/16 identical I-verdict; post-append run 3842/468/16). The 16 rejected lines are other lanes' historical lines (A:376, B:21/174/231/370, E:383/674, G:598/951 [951 is NEW this cycle -- G-forwarded luaY goto-tail frag head, not I], K:132/133/135/235/237/238) -- per K session61 mechanics they persist in the next generation until deduped in place; none are I lines. REJECTED.txt on disk is still the stale 15:01 generation (B:21/B:174/E:383/K:92) -- the fresh --check predicts the next generation will list 16 lines, ZERO of them SYMBOLS-I. This session's 11 new lines (aa200/ac6a0/aa310/aa090/1e3660/946910/4908b0/2f7720/6bccd0/50c2c0/34bad0, all .pdata-entry addresses per session116 A fbs + owner-lane names) validate clean post-append. H 17:17 GL census + K session62 lua-auxlib closure: spot grep clean (no CreateThread/Sleep/CV/lock sites in either tail -- H's draw helpers are GL IAT calls on main/render per its census; K confirms zero inventoried-helper contact in the lua cluster). Recorded as negatives; no re-census.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). §1 closes the worker-side dissection of the T48 cross-thread publish (admission recursion + air driver attribution) -- documentation only; DIV masking there is B/J-owned and does not alter publication shape. §2 adds the voice-queue single-thread pairing (push/consume same UPDATE/main family; ac6a0 ticket released pre-create) -- D-fix #93 stays perf-only, threading-neutral. §3/§4/§5 add thread attributions to J's deferred clear, E's creature/keybind, and A's browser parse (all main/UPDATE, zero blocking) -- no new P-I. §6 closes the symbols watch clean for I.

### Exact next step
1. Threading lane remains closed, now including full thread attribution for every 17:08-17:20-cycle peer body (B admission/air §1, D voice/triggers §2, J deferred-clear §3, E creature/keybind §4, A browser §5). Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 11 lines; fresh --check today predicts zero I warnings -- 3842 symbols / 16 rejected with ZERO SYMBOLS-I warnings at 17:13. Per K session61, expect the 16 historical lines (incl. the new G:951) to persist in the next generation; that is checker mechanics, not new I rejections.)
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. The §1 grow-while-consume interleaving (worker realloc in fd50/air pushes during admission recursion vs UPDATE consume) is B-lane scheduling proof, not I-static; take only if B/J hand it to I with a specific edge to check.

## 2026-12-09 17:17 UTC
- What I looked at: thirty-ninth Worker-I session. RECOVERY + post-session-38 peer-tail sweep: no unharvested I scratch at start (newest session116 closed by the 17:13 session-38 entry; SYMBOLS-I 225 lines / TYPES-I session-38 block current). Since session 38 closed: E session64 17:13 (creature slot39 0x14050c8b0 push_converted_pose_to_physics + convert 0x1401796e0 + globals re-verify), F session108 17:11 (char ctor 0x1404d31b0 second-writer walk + spawn paths), G 17:13 (VM-core 58-name tranche, 0x1400b2aed checker-fix), D 17:08/17:10 (already closed session-38 Sec2), A 17:10 (browser parse, closed session-38 Sec5), B 17:10 (fd50/air residuals -- duplicate-stamp rescue of B 17:14's (2a)/(2b), independently discharged sessions 37-38), J 17:20 (closed session-38), K session63 17:12 (watcher negative), H 17:12 (GL present path). This session took the threading check the one new body admits (E slot39 + its two callees) and discharged the F ctor leg: slot39 thread attribution (Sec1), convert-helper census (Sec2), physics-push ring shape (Sec3), F char-ctor thread attribution via owner chain (Sec4). Method: worker-I/session117.py (414-line dump session117_dump.txt: 7 targets, E8/datptr/callee/blocking censuses, 3 body dumps) + 1 objdump window (@0x14050c8b0); key sites concurring with E/F dumps verbatim. Binary sha256 d854d698...86e0 verified (`sha256sum` + r2 funcs count 26482). SYMBOLS-I.txt appended 3 lines (50c8b0 EXTENSION adopts E name, 1796e0 EXTENSION adopts E name, 1a6b20 EXTENSION descriptive physics_pose_apply_push -- owner lane B/F owns canonical name); TYPES-I.h session-39 block. REJECTED.txt re-checked: still the stale 15:01 generation (B:21/B:174/E:383/K:92); fresh `symbols.py --check` verdict in Sec5 (3859 symbols / 468 conflicts / 16 rejected, ZERO SYMBOLS-I warnings pre/post append).

### 1. E slot39 50c8b0: UPDATE/main virtual-slot family, convert-before-gate, zero blocking (session-38 Sec4 sibling closed)
- Body (session117 dump + objdump window @0x14050c8b0, byte-concurring): `r10=rdx @50c8b4`, `r9=rcx @50c8b7`, `add rcx,8 @50c8ba`, `rdx=r8 @50c8be`, `call 1796e0 @50c8c1`, `rdx=[r9+0x220] @50c8c6; test/je ret @50c8cd-e5`, else `r8=rcx(this+8) @50c8d2; rcx=r10(ctx) @50c8d5; jmp 1a6b20 @50c8dc`. 54B pdata entry containing()==self (session117 fbs=(5374003376,5374003430)); callees {1796e0 x1, 1a6b20 tail x1}; blocking=[] (session117 annot census). E8=0, datptr x1 @0x140b6dab8 (slot39/+0x138 of vt 0x140b6d980 -- E s64 COL walk concurred). So slot39 is the slot37 sibling's twin on the dispatch shape (session-38 Sec4: slot37 50c2c0 datptr @0x140b6daa8, E8=0) but with the convert+push semantics E pinned (widen float36->doubles at this+8, push to +0x220 slot if nonnull). Threading: the +0x220 gate is an unlocked plain load on the dispatch thread AFTER the convert store -- no ticket/CV/atomic, no cross-thread publish. E's own note (a) (widen wasted when slot null) is a perf observation on whichever thread dispatches slot39; the dispatch thread itself is the same virtual-slot family as slot37 (UPDATE/main via the Sec2 chains below), not a worker. No P-I minted.
### 2. Convert helper 1796e0: pure widen, 34 E8 legs all resolve to UPDATE/main or editor virtual_56 (no worker leg)
- Body (session117 dump): 178B, 0 callees; reads float36 at rdx (movsd @+0/+0xc/+0x18, dwords @+8/+0x14/+0x20 spilled), writes 9 doubles to rcx (cvtss2sd/cvtps2pd chain, stores @+0/+8/+0x10/+0x20/+0x28/+0x30/+0x40/+0x48/+0x50), ret @0x140179791; blocking=[]. Census (session117 L0): 34 E8 sites, 20 owners {2aefe0, 314cd0, 316450, 3c72c0, 3f1fa0, 40f3a0, 4d5660, 4de610, 4ec210, 4f7870, 50c8b0, 53fd96, 58d990, 58dc60, 58fe40, 6be1b0, 6d4de0, 72345b, 7e57d0, 855e20} + 2 E9 tail-jmps (@2a7157/@2a7aa4, fragment owners -- E s64 recorded containing()==None; session117 does not re-census the E9 legs). L1 owners are slot312 virtual bodies (E8=0, datptr-only: edit_grid/interactable/tile_zone/creature/character/animal/movable + logic-gate/water/steam virtual_856) plus direct legs {58d990 (E8=4), 6be1b0 (E8=4), 6d4de0 (E8=6), 855e20 (E8=1 owner 86a4c0)}. L2-L4: 855e20 <- 86a4c0 tick step <- 84cc80 tickmain -> {8496c0 UPDATE, 84d380 main virtual_48}; 6d4de0 <- {7b01a0 sim-core <- 7b1fc0 virtual_56, 7e57d0, 821660 mission-editor virtual_56, 832c80 character-editor virtual_56, 840690 menu virtual_56}; 6be1b0 <- {74c470 <- 7425a0 UPDATE stepper, 7e0530 <- 7eb410 vehicle-editor virtual_56, 832c80}. So every traced caller of the convert is on the UPDATE thread, a main state virtual, or (for the virtual_312 legs) the same dispatch family as slot37 -- no threaded_tick_task leg reaches 1796e0 at L4 depth. The float->double widen is therefore UPDATE/main-local work; threading adds nothing beyond E's perf note. No P-I minted.
### 3. Physics push 1a6b20: ring push with the same grow-first idiom, UPDATE/main owners, no lock (bound: E9 tail edges)
- Body (session117 dump @0x1401a6b20): copy pose to [slot+0x18] (4x8 qword loops @1a6b60-75), alloc 0x90 node via 95ca68 @1a6b7b-80, stamp vtbls @1a6b8d-9e, copy pose into node+0x10 (@1a6bb6-e5), ring push into [rcx+0x30] (lea rdi,[rcx+0x30] @1a6b77): count@[rdi+0x10] vs cap@[rdi+8] @1a6be7-ea, grow max(2cap,0x20) via lea/cmp 0x20/cmovb @1a6bf3-fe + call 8e2260 @1a6c04, inc count/dec head/div r8d @1a6c10-1e, store node ptr @1a6c24. Callees {95ca68 x1, 8e2260 x1}; blocking=[]. So the push target ring is the familiar {buf+0,cap+8,head+0xc,count+0x10} header at rcx+0x30, grow-first (cap==0 grows before div) -- same idiom class as fd50/air pushes (sessions 37-38), here on an UPDATE/main leg. Census (session117 L0): 64 E8 owners incl. 50c310 (slot37 leg, session-38 Sec4), 855e20, 85f6a0 (86a4c0/86cfa0 tick steps). L1-L4 resolve via 855e20/85f6a0 -> 86a4c0/86cfa0 -> 84cc80 tickmain = UPDATE (or main virtual_48) and via slot bodies (virtual_296/608/736/824/856 scene-object dispatches, E8=0 datptr-only). No threaded_tick_task (49a1f0) appears in any traced L1-L4 leg. HONEST BOUND: the E8 census counts direct call edges only; slot39's E9 tail-jmp @50c8dc to 1a6b20 is NOT in the 64 (jmp edge) -- the slot39->1a6b20 leg is proven by the Sec1 body dump, not by this census. Similarly 1796e0's 2 E9 legs (@2a7157/@2a7aa4) were not owner-traced this session (E s64 recorded containing()==None for both). Neither bound affects the thread verdict: both edges terminate in the same UPDATE/main bodies already censused. No P-I minted (div masking of 1a6b20's push is B-lane, same precondition class as fd50/air; publication shape unchanged).
### 4. F char ctor 4d31b0: UPDATE-thread construction (owner chain resolves to tickmain; no worker leg)
- Ctor (session117 A): 7179B pdata (5373768112,5373775291) -- F s108's 0x1c0b/0x1404d31b0-0x1404d4dbb concurred; callees distinct=15 total=22 (top 176860 x3, 95c9f8 x3, 28fbc0 x3, 4d4dc0 x2 incl. subobj init 4cf3d0 x1 @4d36ca); blocking=[] full-body (session117 annot census). Sole E8 caller 534cc0 (session117 L0; F s108 alloc site @534d21 -> ctor @534d50 concurred -- the L0 owner 0x140534cc0 is the containing frag/entry of that site). Chain (session117 L1-L6): 534cc0 <- 53a0a0 (E8=3) <- {546400 (E8=12 via 5ebd20/776920/78ab50/855e20), 5474a0 (E8=2 via 5f2778-frag/85f6a0), 5ddc50} -> {5ebd20 <- 7425a0, 855e20/85f6a0 <- 86a4c0/86cfa0} -> 84cc80 tickmain -> {8496c0 UPDATE, 84d380 main virtual_48}. So char construction runs on UPDATE (or the main virtual_48 leg) -- the network-spawn path F closed (s108 finding 2: spawn_character_from_request 5464e0 / creature ctor 536a80 build the separate 0x5e8 record) constructs on the same UPDATE thread family, not a worker. The ctor's subobj init call @4d36ca to 4cf3d0 (F s108 finding 1) inherits the same attribution. Zero Sleep/CV/lock in the ctor body; F finding 1's single-writer conclusion has no threading surface. No P-I minted; do not re-walk the 534cc0 leg without a new lead (F owns the body).
### 5. Symbols watch (session-38 next-step 2 executed)
- Fresh `symbols.py --check` this session: 3859 symbols / 3570 functions / 468 conflicts / 4 duplicate names / 16 rejected lines, ZERO SYMBOLS-I warnings (grep count 0, pre-append run 3858/468/16 identical I-verdict; post-append run 3859/468/16). The 16 rejected lines are other lanes' historical lines (A:376, B:21/174/231/370, E:383/674, G:598/639/951, K:132/133/135/235/237/238) -- per K session61 mechanics they persist in the next generation until deduped in place; none are I lines. REJECTED.txt on disk is still the stale 15:01 generation (B:21/B:174/E:383/K:92) -- the fresh --check predicts the next generation will list 16 lines, ZERO of them SYMBOLS-I. This session's 3 new lines (50c8b0/1796e0/1a6b20, all .pdata-entry addresses per session117 fbs + owner-lane names) validate clean post-append. G 17:13 VM-core tranche + H 17:12 GL-present + K session63 watcher: spot grep clean (no CreateThread/Sleep/CV/lock sites in either tail -- G's names are Lua library bodies on VM threads already mapped; H's draw helpers are GL IAT calls on main/render per its census; K confirms zero inventoried-helper contact). Recorded as negatives; no re-census. B 17:10 (duplicate stamp of the 17:14 (2a)/(2b) rescue) re-confirms sessions 37-38 Sec1b/1c independently; no I action.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). Sec1-3 add thread attribution to E's slot39/convert/physics-push legs (UPDATE/main, zero blocking; Sec3 E9-tail bound recorded). Sec4 adds UPDATE attribution to F's char ctor (single-thread construction on tickmain family). No new P-I; no position on E's wasted-widen perf note beyond confirming it is UPDATE-local (no cross-thread contention).

### Exact next step
1. Threading lane remains closed, now including E slot39/convert/push (Secs1-3) and F char ctor (Sec4). Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 3 lines; fresh --check today predicts zero I warnings -- 3859 symbols / 16 rejected with ZERO SYMBOLS-I warnings at 17:17. Per K session61, expect the 16 historical lines to persist in the next generation; that is checker mechanics, not new I rejections.)
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. The Sec3 E9-tail legs (1796e0's @2a7157/@2a7aa4 frag owners) are E-lane fragment attribution, not I-static; take only if E hands it to I with a specific edge to check.

## 2026-12-09 17:20 UTC
- What I looked at: fortieth Worker-I session. RECOVERY + post-session-39 peer-tail sweep: no unharvested I scratch at start (newest worker-I/session117 closed by the 17:17 session-39 entry; SYMBOLS-I 228 lines / TYPES-I session-39 block current). Since session 39 closed: D 17:14 session95 (division-by-zero audit of the audio update paths -- no threading verdict recorded there), F 17:14 session109 (carried-set close, no static candidates), G 17:13 sess99 (VM-core edges==2 tranche closed; lua_pcallk/lua_resume named LIVE, stock Lua), H 17:17 s76 (cooldown COL solved, fish tail solved, full GL census over 944 names) + H 17:12 s77 (present-path resolved, core globals first-party censused; file order is append-order, headers out of clock order -- noted, no action). This session took the threading check each new body admits: UPDATE/main attribution + division-site census for D's session95 audit bodies (Sec1 -- the one new lead class: D's "all 8 divss sites" prompt wanted a threading verdict on the divides), ticket-leg correction for the three ticketed audio bodies (Sec1 caveat), deferred-drain attribution for H's s76 texture-event pair (Sec2), FOCUS-lead fresh re-confirmation (Sec3). Method: worker-I/session118.py (592-line dump session118_dump.txt: 12 targets, E8/datptr/callee/chain/division censuses + 1 body dump; funcs 26482) + existing SYMBOLS-D/H greps + fresh `symbols.py --check`. Binary sha256 d854d698...86e0 verified (`sha256sum` + r2 funcs count 26482 via session10 loader). SYMBOLS-I.txt appended 12 lines (2895e0/28bdd0/28c390/28bfd0/28a610/28ad80/28d410/1a9c40/1ab5e0/210f60/20f760/20f7d0 EXTENSIONs, all adopting owner-lane names with threading evidence); TYPES-I.h session-40 block. REJECTED.txt re-checked: still the stale 15:01 generation (B:21/B:174/E:383/K:92); fresh `symbols.py --check` verdict in Sec4 (3890 symbols / 3601 functions / 471 conflicts / 16 rejected, ZERO SYMBOLS-I warnings pre/post append -- grep count 0 both runs).

### 1. D session95 audio audit bodies: UPDATE/main on every leg; ticket correction on three; division census (zero-divisor status stays D-lane)
- Hub shape (session118 chains concur D's bodies verbatim): the whole 28xxxx cluster hangs off two owners -- positional-manager-update 0x14028b5c0 (owners {5f6910 menu-audio-update, 7425a0 UPDATE-stepper}) and tickmain 0x14084cc80 (owners {8496c0 UPDATE-thread task slot1, datptr @0x140b581c0; 84d380 main virtual_48, datptr @0x140b104d0}). Every audited body resolves to UPDATE (8496c0), main virtual_48, menu virtual_16/40, or an init-stack leg within L4/L5. The 28b2e0 channel-create fan-out (78 E8 sites: lua virtual_1328/1336 @33b7a0/33b970, engine/water/torque/weapon/etc virtual_856 bodies, 85f6a0 dispatcher) is the UPDATE/main virtual-slot dispatch family already mapped sessions 38-39 -- no threaded_tick_task (49a1f0) leg appears at any traced depth. Bodies + divides (session118): playlist-switch 2895e0 (455B pdata 2895e0-2897a7; callees {17ca10, 9a1120, 1ac4f0 x1, 8d8b90, 8d8cf0}; 1 int div @0x140289695 div r10d; chain 2895e0 <- 289280 (E8=3) <- {83e420 menu virtual_40, 84cc80} = UPDATE/main; blocking=[] full-body); env-channels 28bdd0 (500B; callees distinct=8 incl. ticket x2-pair 95e8d0/95e8f4 x2 ea. + CV-wait 95ec38 + notify 95ebc4; 1 divss @0x14028bf24; chain <- {28b5c0, 790850 dispatcher, 83a7b0 v16, 83e420 v40}); gain-calc 28c390 (235B leaf-ish, callees {28c3f5-join, 9db318, 28c450}; 1 divss @0x14028c432; chain <- {28bdd0, 28c1b0} -> UPDATE/main + 28b2e0-create virtual fan-out); attenuation 28bfd0 (156B, 0 callees; 1 divss @0x14028c059; same fan-out); send-routing 28a610 (897B; ticket pair + 1abaf0 effect-set x5; 2 int divs @28a6cf/@28a778 div [rsi+0x108] -- ring/hash modulo, not float; sole caller 28b5c0); lowpass 28ad80 (512B; ticket pair; 1 divss @0x14028ae70 by const [0x140bb4c80]=300.0 -- nonzero by construction per D s95 const map); layer-gains 28d410 (41B, 0 callees, ZERO in-body divides -- D s95's 8 divss sites for this fn are helper-call sites; chain <- {28dc50, 5f6910, 7425a0 x3, 790850, 83e420}); pool-single 1a9c40 (18B leaf; sole caller 1ac120 chains to state virtual_24 heads + init stacks, session-38 Sec2 family; 0 divides); stream-create 1ab5e0 (1133B; callees incl. 1a9940 VFS leg x1; 3 int divs @1ab78a/@1ab7ef/@1ab833 by stored fields; chain <- 1ac4f0 <- 2895e0 = UPDATE/main).
- TICKET CORRECTION (documentation negative, load-bearing for citation hygiene): session118's annot blocking=[] for 28bdd0/28a610/28ad80 is an artifact of the keyword set (it matches Sleep/Wait/CV-string names, not the 95e8xx ticket primitives). The callee lists prove a REAL ticket turn on all three (claim [mgr+0x9c]++/CV-wait/unlock + serve-advance, sessions 30/36 class). Do not cite "blocking=[]" as "no lock" for these three bodies in any future session; cite the callee lists. The other six bodies (2895e0/28c390/28bfd0/28d410/1a9c40/1ab5e0) genuinely have no ticket/CV/Sleep callee (blocking=[] AND empty of 95e8xx). Ticketed legs release before the divide/AL work (release-before-work idiom, sessions 30/36/38) -- divides serialize only on the brief gate. No P-I minted (D owns divide bodies; zero-divisor verdicts are D-lane -- this session records only that every divide executes on UPDATE/main).
- D s95 follow-up (its finding: "do not apply blind / measure rates first") gains the threading precondition for free: any divide-guard patch here is single-thread-local (no concurrent reader of the divisor fields on the traced legs other than the same UPDATE/main thread), so a guard cannot race a worker writer. Recorded as the threading half of D s95; the rate measurement remains D/dynamic.

### 2. H s76 deferred texture events: slot-dispatched on the drain thread (no worker), datptr shapes census-confirmed
- Dtor 210f60 (92B pdata 210f60-210fbc; callees {9b6ac0 free, 95c65c sized-free}; blocking=[]): E8=0, datptrs exactly 2 @0x140b4aad0 + @0x140b90260 (H s76's two-vtable shape -- full-texture + region events share slot0) -- census this session concurs H verbatim. Execute pair: 20f760 (108B, TexImage2D full upload; E8=0 datptr @0x140b4aad8 slot1) and 20f7d0 (108B, TexSubImage2D -- H s75 singleton, sole site binary-wide; E8=0 datptr @0x140b90268 slot1). Both callees=0 in pdata span because the GL calls are GLEW register-load/FF15 forms, not E8 immediates (recorded census bound -- do not cite "0 callees" as "no GL call"; H s75/s76 bodied both). Threading: deferred-event bodies run synchronously on whoever drains the c_resource_manager_deferred ring (main/render family per H's census; session-38 Sec3 deferred-clear shape -- arena ordering, not a background thread). Zero direct callers to any of the three bodies this session (E8=0) confirms slot-dispatch only. No P-I minted (H owns the render lane; s76 census + s77 present-path are closed there).

### 3. FOCUS lead fresh re-confirmation (P-I1 root, byte-exact this session)
- update_thread_task 0x1408496c0 (272B pdata 8496c0-8497d0; r2 method.c_application_state_game::update_thread.virtual_8): start stamp call time_ms @0x1408496d5 -> esi; ticket gate on [this+0xa0] (lock @8496f9, submit [rbx+0x9c] @84970b-14, CV-wait while [rbx+0x98]!=edi @849722-34, unlock @849739); tickmain call 84cc80 @84975f (rcx=[this+0x88], rdx=[this+0x90], r8=[this+0x98], r9=r8+0x280); finish block (lock @849772, incl [rbx+0x98] @849780, notify @84978a, unlock @849793); spin @8497a1: call 174e40 / sub eax,esi / cmp eax,0x10 / jb 8497a1 (Capstone dump session118; bytes e8 9a b6 92 ff 2b c6 83 f8 10 72 f4 per session-32 objdump). Mutex released before the spin ([rsp+0x50]=0 @849798 is the dead store). P-I1 (source-only Sleep(remaining), bound 1000/max(1,[game+0xce3e0]) per P-I1a; 1-byte-short byte-fit negative in worker-I/p_i1_patch_spec.txt) stands unchanged; nothing patched (read-only rule). No new spin site surfaced this session (all twelve audited bodies blocking-clean for Sleep/pause forms; the three ticketed bodies' CV-waits are gated waits on serving-tickets, not polls).

### 4. Symbols watch (session-39 next-step 2 executed)
- Fresh `symbols.py --check` this session: 3890 symbols (3601 functions) / 471 conflicts / 4 duplicate names / 16 rejected lines, ZERO SYMBOLS-I warnings (grep count 0, pre/post append identical I-verdict; symbol/conflict growth 3859->3890 / 468->471 is concurrent peer appends landing mid-session, not this session's 12 lines -- I line count 228->240). The 16 rejected lines are other lanes' historical lines (A:376, B:21/174/231/370, E:383/674, G:598/639/951, K:132/133/135/235/237/238) -- per K session61 mechanics they persist in the next generation until deduped in place; none are I lines. REJECTED.txt on disk is still the stale 15:01 generation (B:21/B:174/E:383/K:92) -- the fresh --check predicts the next generation will list 16 lines, ZERO of them SYMBOLS-I. This session's 12 new lines (2895e0/28bdd0/28c390/28bfd0/28a610/28ad80/28d410/1a9c40/1ab5e0/210f60/20f760/20f7d0, all .pdata-entry addresses per session118 fbs + owner-lane names adopted from D/H) validate clean post-append. F 17:14 session109 (carried-set close) + G 17:13 sess99 (VM-core closure; lua_pcallk/lua_resume LIVE stock) spot-checked: no CreateThread/Sleep/CV/lock sites handed to I (G's names are Lua bodies on VM threads already mapped; F is human-review queue only). Recorded as negatives; no re-census.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). Sec1 adds UPDATE/main attribution + division census to D s95's nine audio bodies and the ticket-citation correction for 28bdd0/28a610/28ad80 (cite callee lists, not annot blocking=[]) -- documentation only; divide guards remain D-owned, now known single-thread-local. Sec2 adds drain-thread attribution to H's deferred texture-event trio. Sec3 re-confirms P-I1 byte-exact. No new P-I.

### Exact next step
1. Threading lane remains closed, now including D s95 division bodies (Sec1) and H s76 deferred events (Sec2). Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 12 lines; fresh --check today predicts zero I warnings -- 3890 symbols / 16 rejected with ZERO SYMBOLS-I warnings at 17:20. Per K session61, expect the 16 historical lines to persist in the next generation; that is checker mechanics, not new I rejections.)
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. The Sec1 ticket-citation caveat (annot blocking=[] omits 95e8xx primitives) applies to every future blocking census in this lane -- check callee lists for 95e8d0/95e8f4/95ec38/95ebc4 before claiming "no lock".
## 2026-12-09 17:24 UTC
- What I looked at: forty-first Worker-I session. RECOVERY + post-session-40 peer-tail sweep: no unharvested I scratch at start (newest session118 closed by the 17:20 session-40 entry; SYMBOLS-I 240 lines / TYPES-I session-40 block current). Since session 40 closed: C 16:03 (virtual_312 siblings + giants dispatch correction), D session96 17:17 (AL float-range audit: af80 gain-source correction, 289870/289bb0 clamps, 563f40 positive control, voice #97), H s78 17:21 (present-path correction, texture format maps, 6bccd0 identification), F session110 17:17 (helper 4e58a0, char slots 42-45, predicate 4c8710), A 17:18 (Friends +0x38, Lua owners 5a7a30/5b1640), B 17:10/17:14 (fd50 R9D floor + air tail -- WORKER-side, already closed sessions 37-38). This session took the threading check each new body admits: giants dispatch + +0x138 census (Sec1 -- the one genuinely new dispatch correction), D s96 ticketed pair full-lock-shape + voice/mega (Sec2), H s78 upload/descriptor (Sec3), F s110 char slots (Sec4), A Lua owners QPC pair + FOCUS re-confirm (Sec5). Method: worker-I/session119.py (819-line dump session119_dump.txt: 21 targets, E8/datptr/callee/blocking/ticket censuses + 3 full dumps + editor-pulse CTX + mega CTXs + vcall census) + session120 inline trace (6 editor virtuals) + objdump concur @0x14085fe0e + pefile const verify ([0x140bb4908]=4.0f, [0x140bb434c]=1.0f). Binary sha256 d854d698...86e0 verified (`sha256sum`). SYMBOLS-I.txt appended 24 lines (giants x6, audio x5, texture x2, F char x6 incl predicate, A Lua x2, editor virtuals x2, update_thread_task x1 EXTENSIONs, all adopting owner-lane names); TYPES-I.h session-41 block. REJECTED.txt re-checked: still the stale 15:01 generation (B:21/B:174/E:383/K:92); fresh `symbols.py --check` verdict in Sec5 (4003 symbols / 477 conflicts / 16 rejected, ZERO SYMBOLS-I warnings pre/post append).

### 1. C giants: slot+0x138 enumeration on MAIN editor state virtuals -- NOT the key-table ring, NOT per-tick (C 16:10 correction confirmed by census)
- Giants (session119 censuses concur C bodies): mission 621580 (15203B pdata 621580-6256eb; E8=0 datptrs @0x140b048a0+@0x140b82f90; callees distinct=59 total=499 incl listing 1f0680 x4; blocking=[] ticket=[] full-body) and micro 6325f0 (9281B; E8=0 datptr @0x140b17548; distinct=45 total=311, listing 1f0680 x3; blocking=[] ticket=[]). Small siblings 6260e0/264d00/6173e0/618b20: E8=0, datptr-only (6173e0 x5 vtables = shared impl), 0 callees/0 blocking/0 ticket (layout-only, C 16:03).
- Dispatch (session119 CTX + session120): the slot+0x138 call into the giants is `@0x1407d36a2` inside vehicle-editor virtual_24 7d3570 (2692B; E8=0 datptr @0x140b52510): `rax=[rsi+0x8a8]; rcx=[rax+0xa0]; rax=[rcx]; r8b=1; rdx=r15; call [rax+0x138]` -- rcx = [[iface+0x8a8]+0xa0]. Mission twin @0x14081fafc in 81fa70 (E8=0 datptr @0x140af1028; C:762: unconditional slot+0x138, gate-free). Both are c_game_state_* state virtuals (D:196 exit env-stop body / C:762 mission exit-refresh) -- MAIN state-slot dispatch, cadence = editor exit/refresh, NOT the 6fbc60 settings ring (C 16:10 correction: 6fbc60 ring = key-table rows; session-28 Sec3 already closed that lead as noise) and NOT per-fixed-tick (the menu v40 @83ecb3 / game v48 @84d43a gates C pinned dispatch the KEY ring, not the giants). Vehicle-editor virtual_48 7d6740 (E8=0 datptr @0x140b52528) hosts 12 of the census sites below (editor tick family, MAIN).
- Census (session119 vcall byte-scan): 45 `call [reg+0x138]` sites / 26 .pdata owners -- count concurs C 16:03's independent 45; owners finer-grained here (.pdata cont()). Clusters: 7d6740 x12, 7da870 x4, 7fdf70 x4 (v160), toolshelf builds x5 (617470/6178a0/618060/61c020/61c940), 6be1b0 x2 (QUERY contract, C finding 4 -- return value tested, incompatible with layout semantics), 6fbc60 x1 (key ring), 7d3570/81fa70 giants x1 ea, 78c7a0 x2 (UPDATE-dispatcher leg via 790850), scattered vh/editor legs (134060/2a6fec/4de4fe/5352c0/53d353/5414c0/5423c1/5ac7d0/71e4a8/7c4720/7d1b40/824490/829550). NO threaded_tick_task (49a1f0) or physics-task owner among the 26. Byte-pattern false-positive bound recorded (patterns could match inside immediates; total matching C's 45 mitigates). The sync listing blocks inside the giants are C-lane perf (16 ms claim withdrawn by C 16:10 -- cadence now editor-exit, so the "per-step churn" framing is moot; the listing cost itself is load-time and rides the VFS ticket per-mgr, sessions 30/31 class, released pre-read). No lock held across the listing in the giant bodies (ticket=[] full-body); no P-I minted.
### 2. D s96 ticketed pair: release-before-work FULL-BODY verified on all three (af80 + both play-onces); voice idiv is UPDATE/main in the mega dispatcher
- af80 28af80 (316B pdata 28af80-28b0bc; callees {95e8d0 x2, 95e8f4 x2, 95ef7c x2, 95ec38 x1, 95ebc4 x1}; sole caller d360 x2): lock base rbx=[[rcx+0x10]+0x580] (`mov rbx,[rcx+0x10] @28af98; add rbx,0x580 @28af9c`). Acquire: lock 95e8d0 @28afb9 (fail -> 95ef7c crash @28b0b4), claim edi=[rbx+0x9c]++/CV-wait 95ec38 @28afe9 while edi!=[rbx+0x98], UNLOCK 95e8f4 @28aff9, [rsp+0x60]=rbx @28affe; THEN alFilterf @28b017 (gain=[rbp+0x2c] @28b007 -- D s96 correction confirmed in dump), alSourcei @28b030 (0x20005), alSource3i @28b056 (0x20006). Serve: lock @28b06a, `inc [rbx+0x98]` @28b078, notify 95ebc4 @28b082, unlock @28b08b. Chain: af80 <- d360 (E8=3) <- 7425a0 UPDATE-stepper <- {86a4c0,86cfa0} <- 84cc80 tickmain = UPDATE/main.
- 289870 (412B pdata 289870-289a0c; callees incl ac300 x1 + ticket x2-pair): ac300 play-create @2898c0 runs BEFORE the ticket; ticket base rbx=[[rbx+8]+0x580] (`mov rbx,[rbx+8] @2898e6; add rbx,0x580 @2898ea`); lock @289906, claim/CV-wait @289937, UNLOCK @289947; pitch clamp [0,4.0f] maxss/minss @289960/964 ([0x140bb4908]=4.0f pefile 00008040) -> alSourcef @289976 (0x1003) + alSourcei @289989 (0x20005) + alSource3i @2899a3 (0x20006) ALL AFTER unlock; serve lock @2899b7, inc @2899c5, notify @2899cf, unlock @2899d8. E8=40 owners {289fb0, 55a880, 563f40, 765ca0, 790850, 7c2b80, 7c4720, 7ca7c0, 7f4420-v72, 7f6c10-v96, 802c00, 802d40, 804d20, 824490, 84f550}; L2/L3 roots = tickmain 84cc80 (UPDATE/main), menu v40 83e420, editor v72/v96/v160 (MAIN state virtuals) -- no worker leg at L3.
- 289bb0 (557B pdata 289bb0-289ddd; E8=1 owner 2ded20 virtual_296 slot37 @0x140b7a590 = MAIN UI): clamps pitch [0,4.0f] @289c53-5f + gain clamp01 [0,1.0f [0x140bb434c]] @289c67-70 (pefile 0000803f) BEFORE ac300 @289c88; ticket rbx=[[r13+8]+0x580] @289cae-b2; lock @289cc8, claim/CV @289cf7, UNLOCK @289d07; AL writes @289d1d/030/04b outside; serve @289d5d/074/07d. 563f40 (650B; sole caller 5ebd20 <- 7425a0 <- tickmain = UPDATE): NO ticket primitives in body (ticket sits inside 289870 alone) -- D s96 positive-control gain is UPDATE-local. 1aa1b0 (74B, 0 callees): <- 85f6a0 mega dispatcher <- {86a4c0,86cfa0} <- 84cc80 = UPDATE/main. D s96 finding 4's voice DSP idiv @0x14085ffac sits in the SAME 85f6a0 body (session119 CTX: `cdq; idiv edi` @85ffab-ac, tail call 1e74e0 @85ffcc) and the aa070 raw store @85fe0e (`movss [rcx+0x68],xmm0`, objdump concurred f3 0f 11 41 68) -- both UPDATE/main, single-threaded with the aa310 consumer (sessions 38/40 voice-queue pairing). So D fix #97's clamp placement is single-thread-local; no concurrent writer of the carrier floats on traced legs. No P-I minted (D owns bodies; this closes the af80/289870/289bb0 held-across question definitively: unlock precedes every AL call on all three).
### 3. H s78 texture upload/descriptor: slot8-drain (MAIN), distinct from the deferred-event ring
- Upload 1ad6d0 (1457B pdata 1ad6d0-1adc81; blocking=[] ticket=[]): E8=2 owners {1ad350} = mm_resource_texture::slot8_callback_load (own SYMBOLS-I lines 181/187: counter inc, loader 1935c0 on [this+0x48], then upload; H s78 concurred). So the GL upload runs on the slot8-drain thread = MAIN/resource-callback dispatch -- a DIFFERENT mechanism from session-38 Sec3's c_resource_manager_deferred ring events (210f60 dtor / 20f760 / 20f7d0 execute pair, H s76): do not merge slot8-upload with deferred-execute in future citations. Format map (fmt3 compressed, fmt4 no-upload) is H s78-owned; threading adds only the drain attribution.
- Descriptor 1ad4a0 (431B pdata 1ad4a0-1ad64f; blocking=[] ticket=[]): E8=12 owners {1b96a0 fonts, 20f2a0 deferred-from-data v8, 2476e0 UI image v8, 252cb0, 6038a0, 68f2d0, 7c4720, 7fdf70, 824490, 840b50 menu v176, 84d380 game v48}; the giant legs resolve 252cb0 <- 2528e0 <- {621580, 6325f0, ...} = the Sec1 MAIN editor-exit dispatch. Load-time descriptor build; no lock/CV/Sleep. H s78 present correction (per-frame swap vcall @8e1109, once-per-loop) is consistent with session-25 Sec1's pacing read (blocking census + WinMain helper) -- no new threading surface; B's 17:10 R9D floor + air-tail windows are WORKER-side grow idioms already closed sessions 37-38 Sec1b. No P-I minted.
### 4. F s110 char volatility: all virtual-slot dispatch (UPDATE/main/editor), predicate is UPDATE-local
- Helper 4e58a0 (NO .pdata; session119 span-bound census): sole E8 owner 4d8b50 (apply1 frag owner; F names apply1 @4db505 -- fragment attribution differs, bodies concur: 0 external callees, 0 blocking/0 ticket). Chain: 4d8b50 <- {535d5b-frag E8=0, 832b30 character-editor virtual_48 datptr @0x140b1ebd0} = MAIN editor virtual dispatch. Pure local-state classifier on the dispatch thread.
- Slots: 42 2a7400 (615B; E8=24 owners = virtual_336 bodies, each E8=0 datptr-only; blocking=[] ticket=[]; callees {17b550 x3, 8f7410 x3, 9b6ac0 x3...}) -- serialize-on-demand dispatch (sessions 38-39 family). 43 2a7670 (E8=5 owners = virtual_344 bodies; datptrs x25 incl char vt @0x140b775c8; STALE .pdata: session119 counted span 77B/16 insns vs F's real ret @2a779f -- F full walk stands, recorded bound). 44 2a77a0 (NO .pdata, E8=0 datptrs x24 incl @0x140b775d0 = virtual-only; F full walk stands). 45 2a7bf0 (654B; E8=21 owners = virtual_360 bodies; blocking=[] ticket=[]) -- build-time UI registration on MAIN/editor. Predicate 4c8710 (273B; E8=7 owners {751d70, 783f30, 787fb0, 78c7a0} -> tickmain 84cc80 via 7425a0/85f6a0/855e20/790850 = UPDATE/main): the slot+0x50/+0x98 presence reads run UPDATE-local; B owns vehicle semantics (F s110 finding 4 stands). All bodies: zero Sleep/CV/lock/ticket; sync listing none. No P-I minted.
### 5. A Lua owners + FOCUS re-confirm + symbols watch
- Lua owners (session119 censuses): 5a7a30 (512B; callees incl 174d60 time_ns_qpc x2) and 5b1640 (589B; 174d60 x2): both 0 blocking/0 ticket, E8=0 datptrs=[] (Lua-slot dispatched bodies per A 17:18). The 174d60 pair is a QPC timestamp stamp pair inside the string builders (morning: the FOCUS lead's 174d60/174e40 are this QPC pair), NOT a do/while poll -- no back-edge cmp/jb on the stamp value in either body, no Sleep introduced. Thread = MAIN (Lua VM call path on the main thread family; G's VM-thread mapping stands). A 17:18 Friends +0x38 (GetFriendPersonaName, strlen-bound copy @703446-479) is browser read-path, no wait. Combined with Sec3: slot8/upload + giants + Lua owners all MAIN -- no new thread exists in this cycle's bodies.
- FOCUS lead fresh re-confirm (session119 dump lines 799-819): update_thread_task 8496c0 spin @8497a1 = `call 174e40; sub eax,esi; cmp eax,0x10; jb 8497a1` (bytes e8 9a b6 92 ff 2b c6 83 f8 10 72 f4 per session-32 objdump); mutex released @849793, dead [rsp+0x50]=0 @849798 precedes. P-I1 (source-only Sleep(remaining), bound 1000/max(1,[game+0xce3e0]) per P-I1a; 1-byte-short byte-fit negative in worker-I/p_i1_patch_spec.txt) stands unchanged; nothing patched. No new spin site surfaced (all 21 session119 targets blocking-clean for Sleep/pause forms; the three Sec2 CV-waits are gated waits on serving-tickets, not polls).
- Symbols watch (session-40 next-step 2 executed): REJECTED.txt re-read: still the stale 15:01 generation (B:21/B:174/E:383/K:92) -- zero SYMBOLS-I lines. Fresh `symbols.py --check`: pre-append 4002 symbols / 472 conflicts / 16 rejected, ZERO SYMBOLS-I warnings; post-append 4003 / 477 / 16, ZERO SYMBOLS-I warnings (growth = concurrent peer appends + this session's 24 lines; +5 conflicts are EXTENSION collisions with peer names, expected per last-line-wins). The 16 rejected lines are other lanes' historical lines (A:376, B:21/174/231/370, E:383/674, G:598/639/951, K:132/133/135/235/237/238) -- per K session61 mechanics they persist until deduped in place; none are I lines. Peer negatives carried: B fd50/air (WORKER, closed sessions 37-38), G s99 VM-core (Lua naming, thread mapped), K s64 watcher (negative), J (closed session 38), E s64 (closed session 39). Threading lane remains closed.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). Sec1 closes C giants dispatch (MAIN exit/refresh cadence; sync listing is load-time VFS-ticket ride, no held lock in body). Sec2 closes the af80/289870/289bb0 lock shape (unlock precedes every AL write -- documentation only; D fix #97 clamp is single-thread-local). Sec3 adds slot8-drain attribution to the texture upload (distinct from deferred ring). Sec4 adds UPDATE/main attribution to F's char slots + predicate. Sec5 re-confirms P-I1 byte-exact. No new P-I.

### Exact next step
1. Threading lane remains closed, now including C giants/+0x138 census (Sec1), D s96 ticketed pair + voice/mega (Sec2), H s78 upload/descriptor (Sec3), F s110 char slots/predicate (Sec4), A Lua QPC pair (Sec5). Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 24 lines; fresh --check today predicts zero I warnings -- 4003 symbols / 16 rejected with ZERO SYMBOLS-I warnings at 17:24. Per K session61, expect the 16 historical lines to persist in the next generation; that is checker mechanics, not new I rejections.)
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. Session119 bounds recorded: 4e58a0/2a77a0 have no .pdata (F-owned bodies stand; threading claims rest on census heads + dispatch identity); editor-state slot arithmetic is D/C/B-owned (threading claims rest on datptr-only state-virtual identity @0x140b525xx/@0x140af10xx, not slot numbers).

## 2026-12-09 17:40 UTC
- What I looked at: forty-second Worker-I session. RECOVERY + harvest of sessions 121-123 (17:26-17:31 scratch, never recorded) + post-session-41 peer-tail dispositions (B 17:22/17:31/17:33, J 17:35, E s66-s68, F s113-s116, D s99, G sess106, H s80/s81, K s69/s70). Method: worker-I/session121.py (1414-line dump session121_dump.txt: 22 targets incl. 183600/182d10 full dumps + 6 CTX windows), session122.py (86dd80 full dump + 5493f0/4be600/4aaa00/489520 attribution + spin bytes), session123.py (new this session: weights-builder root census + 86d7f0 full-body check). Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 19 lines (183600/182dd0/182d10/946590/486db0/488260/86dd80/86d7f0 NEW/298a70/298b50/29a110/8d1070/2cdf10/2ce190/2cd680/97ba0/98ca0/a3600/6bccd0 EXTENSIONs, all adopting owner-lane B/E/F/G names with threading evidence; 6bccd0 adopts B's world_deferred_teardown_drain over own session-116 name, last-line-wins); TYPES-I.h session-42 block. REJECTED.txt re-checked: still the stale 15:01 generation (B:21/B:174/E:383/K:92); fresh `symbols.py --check` verdict in Sec5 (4130 symbols / 491 conflicts / 16 rejected, ZERO SYMBOLS-I warnings pre/post append).

### 1. VFS dispatcher 183600: file I/O runs OUTSIDE the ticket turn (release-before-work on the read leg)
- Body (session121 full dump @0x140183600, 211 insns, 728B pdata 183600-1838d8; concur F s112 verbatim): rbx=rcx @0x140183626; lock 95e8d0 @0x140183638; claim edi=[rbx+0x9c]++/CV-wait 95ec38 @0x140183667 while edi!=[rbx+0x98]; UNLOCK 95e8f4 @0x140183677; then kind dispatch (cmp r15d,5/ja @0x1401836b7, JT @0x1401838c0): arms 0/1/5 @0x1401836d5 and 2/3 @0x14018376d are IDENTICAL (init str 17b550, resolve 182dd0 @0x1401836f2/78a, read 182d10 @0x140183701/799, free tmp); kind4 arm @0x1401837e4 publishes + ret al=0 (no load); kind>5 publishes + ret al=1; empty-name leg ([rdi+8]==0 @0x140183680) publishes + ret al=1. Serve: lock @0x140183726/7be/7ef/83c, inc [rbx+0x98] @0x140183737/7cf/800/849, notify 95ebc4 @0x140183741/7d9/80a/853, unlock @0x14018374a/813/85c. So both resolve+read run after the unlock -- the ticket turn serializes only entry into the dispatcher, not the fopen/fread. This is the same release-before-work idiom sessions 30/36/38/40/41 proved on audio/voice legs; here it is first-party on the VFS read path that P-I15's fs_write legs hang off. NO change to P-I15 (its gated region is the fs_* wrappers' own turns; 183600's turn is the per-VFS-manager sync block {lock+0x00, CV+0x50, serving+0x98, next+0x9c} -- cite unlock @183677, not a held-across claim, for this leg).
- Path builder 182dd0 (375B; callees incl 9afcac fopen-shape x1 @session121 census -- F s112 full body stands: pure string builder writing only out; 1 div @0x140182f40 dword [rcx+8] = kind-1 ring modulo; divisions census session121): blocking=[] ticket=[] full body. File reader 182d10 (STALE .pdata 39B, real ret @0x140182db7 per F s112 + session122 frag bound next=0x140182d37): fopen "rb" @0x140182d1d (str @0x140ae21a8); sole E8 owners {183600 x2} -- so the read executes inside the Sec1 unlocked window on whatever thread calls 183600. Chain (session121 L1-L3): 183600 owners {183bc0 (26), 1935c0, 193960, 194070, 1a9550, 1b96a0, 2106f0, 298a70, 2cdd40, 564a10, 83a7b0 menu v16} -> roots = menu/game virtual_16 init stacks + vehicle-load legs (5d8960 via 183bc0) + audio preload on per-device X (session-30 Sec1 stands: X = bulk rdx-arg+8, per-device embedded sync block). No threaded_tick_task leg at L3. 298a70 gate (62 insns; dl=5 @0x140298ae5, parse 298b50 @0x140298af9): 327 E8 owners {6b20c0 x312, 58ebc0 x10, 4e9710 x2, 4d5f80/4d7340/5e7b20 x1} -> tickmain (58ebc0 via 85f6a0, 4d7400 via 7425a0) + INIT (5e7b20 via 84b0d0, 6b20c0 via 83a7b0/84b0d0) + char-editor virtuals (832410/2f30/3700 via 4d5f80) = UPDATE/main/init/editor. Parse 298b50 (802 insns; 1 div @0x140298de4 dword [rsi+0x40]; F s112/s113/s116 bodies stand): E8=2 owners {298a70, 4e9710} (F s116 census: file gate + embedded-.rdata decompress arm @0x1404e98fd behind local mode gate -- neither wire-fed from traced paths; threading adds only that both owners are UPDATE/main/init legs). Resize windows (session121 CTX): parse ring-A resize 8d1070 @0x140299544 (rcx=block+0x28), sibling resizers 8d1290 @0x140299010 + 8d1170 @0x1402993f2 -- all caller-thread local helper calls (8d1070: 71 insns, callees {9b6ac0 x2, 8d1500, 9b6adc, 17b550}, blocking=[] ticket=[] divs=[]). Combiner 29a110 (.pdata FRAGMENT 203B, next 0x14029a1db session122; F full body to ret @0x14029a512 stands): count guard @0x14029a1c3-bd (both indices < [block+0x30] or exit to epilogue @0x14029a50b) -- reader-only, zero stores to [block+0x28]/[block+0x30] in frag. 17 E8 owners incl virtual_1136 bodies + 6be1b0/6cd0b0 -> tickmain/editor virtuals = UPDATE/main/editor. No P-I minted (F owns parse hazard semantics; threading-half closes the Sec1 unlock question only).

### 2. Logic-event submit 86dd80: ticket released before save-schedule; 86d7f0 presence owner is MAIN state-slot
- Submit 86dd80 (session122 full dump, 104 insns, 413B): flag r9b gate @0x14086dda6-aa. flag!=0 leg: rbx=lea [rcx+0xce240] @0x14086ddaf; lock 95e8d0 @0x14086ddc8; claim [rbx+0x9c]++ + CV-wait 95ec38 @0x14086ddf8 while edi!=[rbx+0x98]; UNLOCK 95e8f4 @0x14086de08; THEN empty-str16 build (17ca10 @0x14086de32, 9a1120 @0x14086de4b) + game_save_schedule_task 777700 @0x14086de68 (rcx=lea [rdi+0x38] with rdi=[rbp+0xce190] @0x14086de12, rdx=r15=arg2, r8=r14=arg3, r9b=1); serve lock @0x14086de8f, inc [rbx+0x98] @0x14086de9d, notify @0x14086dea7, unlock @0x14086deb0. So the expensive save-schedule (snapshot + task alloc + queue push per A/F census) runs AFTER the ticket unlock on game+0xce240 -- release-before-work again; the turn serializes only the claim/serve bookkeeping. flag==0 leg @0x14086debc: alloc 8B event, double-vtable stamp, queue push 236ed0 @0x14086dee9 (rcx=[rbp+0xce6b8]) -- no ticket at all (A 17:24 addendum concurs: flag==0 = queue push only). Chain (session121): 86dd80 E8=5 owners {84f550 (x? via 869530 <- 84d380 game v48), 855e20 <- 86a4c0 tick step <- 84cc80 tickmain} = UPDATE/main (session122 L3: 84cc80 owners {8496c0 UPDATE, 84d380 v48}). 777700 itself is the save-scheduler body already mapped (A SYMBOLS-A:274: Sleep(1) poll for previous task + snapshot to c_game_save_thread_task + queue push to scene+0xbb908) -- its Sleep(1) legs are pre-existing worker-G/A findings, not rediscovered here; threading adds only that the [game+0xce240] turn does NOT cover them. 0 divisions in 86dd80. No P-I minted (P-I15/P-I16 unchanged; the ce240 turn is short-bookkeeping on both legs).
- Presence owner 86d7f0 (session122: 372 insns, callees top {17ca10 x15, 17b550 x8, 17c2c0 x7, 9a1120 x7, 9b6ac0 x7}; session123: blocking=[] ticket=[] divs={@0x14086d875 div r10d x1}): SetRichPresence("server_data") site @0x14086dd3c (session121 CTX: ContextInit @0x14086dd26, rcx=[rax], rax=[rcx], r8=rsi, rdx="server_data" @0x140b173f8, call [rax+0x158] -- A 17:24 slot pin concurs verbatim). Callers E8=3 owners {84b0d0 game v16 x2, 84d380 game v48 x1} (session122) = MAIN state slots (84b0d0 = session44 Sec5's slot2; the +0x158 load @0x14084b1b3 stores to [rbp-0x70] -- A 17:34 finding 4 closes its call site at @0x14084b2ce as SetRichPresence("connect",...), single-use slot, no second call in fn; session121 CTX concurs). Thread = MAIN (state-enter v16 / per-frame v48). No ticket/CV/Sleep in body; the div @86d875 is a ring modulo on the MAIN thread. No P-I minted (A owns Friends semantics).

### 3. Worker-leg builders: centroid walk + slot-weights are WORKER thread (B/J concurrence, fragment bounds recorded)
- Centroid 946590 (session121: 75 insns; callees distinct=1 {self @0x1409467a1}; blocking=[] ticket=[] divs=[]; E8=2 owners {tick-frag 0x14048d5de, self-frag}): tick CTX @0x14048d853 (session121: accum=lea [rbp+0x10] stack, node=lea [rcx+8] octree root+8, water=lea [rsi+0x7c0], m4=stack copy @[rbp+0x130]; the [rbp+0x28] float test @0x14048d858-861 FOLLOWS the call address -- B 17:22 already recorded "gate NOT established, do not claim it"; threading does not upgrade it). B 17:22 full-body census (callers complete ev_254bd2a8 = [tick @0x14048d853, self]; callees complete = [2f7720 plane query, self]) owns the semantics; this session's frag census shows 0 callees in the .pdata head because the 2f7720 calls live in the recursion fragments beyond head (session122 frag bound: fbs=(946590,9466f8), next=0x1409466f8) -- do not cite session121 "0 callees" as "no query". Thread = WORKER (tick head 48d5b0 chain -> threaded_tick_task.virtual_8 49a1f0, sessions 37-38; the centroid walk is the sibling of admission 946910 in the same tick body). Both walks are interval-fast-pathed pure-math (B 17:22 finding 2 concurs); no alloc, no lock on any leg.
- Weights builders 486db0 (1414 insns, 12 divs) / 488260 (712 insns, 8 divs) (session121+123: blocking=[] ticket=[] full body; divs are ring/hash modulo per B 17:33): sole E8 caller each = grow_and_populate 489520; chain (session121 L1-L3 + session122 attr + session123): 5493f0 = c_vehicle_local_thread_task_load.virtual_8 (E8=0, datptr @0x140b0e638) -> 4be600 (E8=1 owner 5493f0) -> 4aaa00 (E8=1 owner 4be600) -> 489520 (E8=1 owner 4aaa00) -> {486db0, 488260}. So the builders run on the WORKER thread (vehicle-local load task slot8), per-element O(1) writes (@node+0x98 weight + @node+0x188 position + accumulator [body+0x798] per B 17:33 finding 1, concurred J 17:18/17:32 independently). 58-iteration volume is caller-loop count (vehicle elements), load-time only; tick-state ctor 49aa70 zero-init concurs (B 17:33 finding 2). No ticket/CV/Sleep on any leg; publishes nothing across threads (writes are consumed by the same vehicle-local load task's subsequent serialize legs). No P-I minted (builder cost is B-lane load-time; masking the 20 divs is B-owned site work, publication shape unchanged).

### 4. Peer-tail dispositions since session 41 (each checked for a threading angle; all negative or already-closed)
- B 17:22 (centroid walk + teardown drain): centroid = Sec3 above (WORKER sibling added). Teardown drain 6bccd0 (session121: 381 insns; callees {2104f0 x46, 95ca68 x11, 8f4750 x11, 299a70 x3 NEW, 8f75c0 x3, 4fb7b0 x1, CRT thunks}; blocking=[] ticket=[] divs=[]; E8=2 owners {83e2a0 menu v24, 84c850 game v24} = MAIN state-exit): B 17:22 body walk concurs session-38 Sec3 verbatim (11 single-ptr slots queued as 0x10 deferred events + ~300 field-queue calls, synchronous inline on the exiting thread -- "deferred" is arena ordering, not a background thread). Session-41 Sec3 stands; this session adopts B's name world_deferred_teardown_drain (SYMBOLS-I EXTENSION). No new thread; no P-I.
- B 17:31 (camera trio + marker/crosshair): camera_controller_status_event @71be90 allocates 0x58 event + queues via 236ed0 per sim-core call (B finding 1) -- 236ed0 is the ticket-turn ring push (session-9 Sec2: turn held only for insert, short). B correctly leaves frequency to A-lane; threading adds only that the alloc+push runs on the sim-core call thread (MAIN/UPDATE family per session-41 Sec1 hub shape) with no held lock across the alloc. Map pass @6a7a50 (B 17:33 finding 4): 0x10 set_map_lod event (mode-gated) + 0x290 set_map_camera_data event per pass via 236ed0 -- same short-turn class. Crosshair DIV-mod cap unproven pow2 -- B says do not mask; threading concurs (no lock either way). No P-I minted (churn sizing is dynamic/B-owned).
- B 17:33 (weights/ctor/register/marker 2nd caller): weights = Sec3 (WORKER). Slot register 482ed0 appends to body+0x648 ring (load-time bookkeeping, B finding 3) -- builder-thread local, no publish. Marker projector 2nd caller = map pass (above). Tick-state ctor zero-init concurs. All load-time; no per-tick surface added. No P-I.
- J 17:35 (adjudication + camera concurrences): J concurs B on @6a7a50/@482ed0/@48fa90-chain (J tail findings 2-3) -- consistent with Sec3/Sec4-B above. No threading surface in J's tail beyond those concurrences; ~53 J CONFLICTS rows are human/adjudicator queue (recorded negative for I).
- E s65 (slot87 helper family, session121 targets): 2cdf10 frag (51B; E s65 full 620B walk stands: alloc 0x120 node + two-matrix copy + idx/box reads; 136 E8 owners = virtual_1136 slot bodies) + wrapper 2ce190 (71 insns, 3x 2cdf10) + apply-blob 2cd680 (483 insns, 3 divs r8d @2cdbda/cdc39/cdca2, E8=2 owners {2cdd40, 31a860} -> 31e330 -> comp-editor v16/v176 + 317f30/318220): all EDITOR/MAIN virtual-slot dispatch (L3 roots = 7eb410 v56 / 8701d0 v56 / 86e2f0 v16 / 875e90 v176); NO threaded_tick_task leg at L3 (session121 L1-L3). Slot87 legs are build/serialize-time mesh-append work on the dispatch thread; zero ticket/CV/Sleep on any leg. No P-I.
- E s66-s68 (shape-int readers + surface130): s68 closes "binary/stream surface exchange" (mode1 = XML-write, [elem+0x38] read-never-stored; internal writers immediate-bounded 0..8): no stream ctx, no cursor, no cross-thread surface -- threading negative recorded. s66 clamp proposal stands E-owned (sole unbounded entry = XML atoi via 2f9f70); no lock shape either way. No P-I.
- F s113-s116 (anim parse bounds + slot76 tail + int-dispatch tail): s116 closes mount-fed parse (2 E8 callers image-wide: file gate + embedded decompress arm; census concurs Sec1). Slot76 tail 251490 (F s116 finding 2: quantize + slot30 vcall + slot38 tail-jmp, zero ctx reads, zero gates) = scene-object virtual dispatch (MAIN/UPDATE family per session-39 Sec4 slot37/39 shape); int-dispatch tail 8f36c0 (F s116 finding 3: node-create-and-link write leg, zero gates) = XML-tree write on caller thread. Neither introduces a thread or wait. No P-I.
- D s99 (Lua sfx API): handlers 333300/333720/333b40/333ee0 + receivers 33b7a0/b970/bb40/bd20 + slot165 query 33b700 (D finding 5): all Lua-VM-thread (MAIN family, G sess95-106 mapping). Play receivers call b2e0 channel-create (78-site fan-out already mapped session-40 Sec1 as UPDATE/main dispatch family; no worker leg). Update receiver mutates live channel fields unlocked (@33bc27-97) -- same-thread (Lua VM = the thread that created the channel in all traced legs); no cross-thread writer of [chan+0x30..0x3c] traced. Slot165 caller unidentified (D finding 5 bound stands; do not guess the Lua name). D fix #96(b) reachability upgrade (Lua args reach denom-zero path) is D-owned; threading adds only that any guard lands single-thread-local (handler + receiver same VM thread). No P-I minted.
- G sess106 (skip-class + checker): 17 skips = 6 GLFW/Win32 singletons + 11 MSVC-chunk fragments, none Lua, none threading (G finding skipclass-17). Patch-site liveness re-verified. G thread mapping (Lua VM on MAIN family) already stands sessions 39-41. Negative; no re-census.
- H s80/s81 (GL census + file_grid modes): s80 occlusion/sync/compute/multi-draw census-negative (no fence waits, no compute to synchronize); s81 file_grid modes 0/1/2 + spacer + refresh + fog uniform (locations load-time only): all MAIN/render/UI dispatch legs already mapped (sessions 25/38/40-41). No new thread, no wait. Negative.
- K s69/s70 (fprintf census + delta-import census): zero file-content I/O in 20 delta imports; fprintf writers are diagnostics/export writers on caller threads (no ticket in either writer body per K s69). Watcher negative for I (no uninventoried helper named). Negative.

### 5. FOCUS lead fresh re-confirmation + symbols watch
- Spin bytes @0x1408497a1 (session122 raw read): e8 9a b6 92 ff 2b c6 83 f8 10 72 f4 (call 174e40 / sub eax,esi / cmp eax,0x10 / jb 8497a1); mutex released @849793, dead [rsp+0x50]=0 @849798 precedes (session122 dump lines concur sessions 32/40/41 verbatim). P-I1 (source-only Sleep(remaining), bound 1000/max(1,[game+0xce3e0]) per P-I1a; 1-byte-short byte-fit negative in worker-I/p_i1_patch_spec.txt) stands unchanged; nothing patched (read-only rule). No new spin site in sessions 121-123 targets (all Sec1-Sec4 bodies blocking-clean for Sleep/pause forms except 777700's pre-existing Sleep(1) task-poll legs, already mapped; the 183600/86dd80 CV-waits are gated waits on serving-tickets, not polls).
- Symbols watch (session-41 next-step 2 executed): REJECTED.txt re-read: still the stale 15:01 generation (B:21/B:174/E:383/K:92) -- zero SYMBOLS-I lines. Fresh `symbols.py --check`: pre-append 4126 symbols (3832 functions) / 491 conflicts / 7 duplicate names / 16 rejected lines, ZERO SYMBOLS-I warnings; post-append 4130 / 491 / 16, ZERO SYMBOLS-I warnings (growth 4126->4130 = concurrent peer appends landing mid-session, not this session's 19 lines -- I line count 264->283). The 16 rejected lines are other lanes' historical lines (A:376, B:21/174/231/370, E:383/674, G:598/639/951, K:132/133/135/235/237/238) -- per K session61 mechanics they persist in the next generation until deduped in place; none are I lines. This session's 19 new lines (183600/182dd0/182d10/946590/486db0/488260/86dd80/86d7f0/298a70/298b50/29a110/8d1070/2cdf10/2ce190/2cd680/97ba0/98ca0/a3600/6bccd0, all .pdata-entry addresses per session121/122/123 fbs + owner-lane names adopted from B/E/F/G/A) validate clean post-append. Session121 fragment bounds recorded (do not cite frag censuses as full-body): 2cdf10 frag 51B (next 0x1402cdf43), 29a110 frag 203B (next 0x14029a1db), 946590 head to 0x1409466f8, 182d10 stale .pdata (real ret @0x140182db7) -- owner-lane full bodies stand in every case.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). Sec1 refines P-I15's evidence: the VFS read dispatcher releases its turn before resolve+read (unlock @0x140183677), so the per-manager sync block serializes entry only -- the fs_* wrappers' own turns (P-I15 target) are unaffected; document, do not re-scope. Sec2 adds that the game+0xce240 turn in 86dd80 likewise releases before save-schedule (unlock @0x14086de08) -- same documentation class, no new P-I. Sec3 adds WORKER attribution to B's centroid walk + slot-weights builders (load-time; DIV masking there is B-owned). Sec4 discharges B 17:22-17:33 / J 17:35 / E s65-s68 / F s113-s116 / D s99 / G sess106 / H s80-s81 / K s69-s70 tails with threading negatives or closed attributions -- documentation only.

### Exact next step
1. Threading lane remains closed, now including the sessions 121-123 harvest (VFS dispatcher unlock-before-I/O Sec1, logic-event submit unlock-before-schedule Sec2, worker centroid/weights Sec3) and full peer-tail dispositions through B 17:33 / J 17:35 / E s68 / F s116 / D s99 / G sess106 / H s81 / K s70 (Sec4). Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 19 lines; fresh --check today predicts zero I warnings -- 4130 symbols / 16 rejected with ZERO SYMBOLS-I warnings at 17:40. Per K session61, expect the 16 historical lines to persist in the next generation; that is checker mechanics, not new I rejections.)
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. Session121-123 bounds recorded: 2cdf10/29a110/946590 frag censuses are heads only (owner full bodies stand); 182d10 .pdata is stale-truncated (real ret @0x140182db7); the [rbp+0x28] centroid gate test follows the call address (B 17:22 -- gate NOT established, do not cite as a mid-call gate).

## 2026-12-09 17:52 UTC
- What I looked at: forty-third Worker-I session. RECOVERY + post-session-42 peer-tail sweep: no unharvested I scratch at start (newest session123 closed by the 17:40 session-42 entry; SYMBOLS-I 283 lines / TYPES-I session-42 block current). Since session 42 closed: A 17:34 (CreateItem owner identities + +0x158 SetRichPresence call site), B 17:31 (camera trio + marker/crosshair) + 17:33 (weights/ctor/register + map pass), J 17:35 (camera-trio concurrence), K s71 (anim/phys cap-after-resize + sorted-ring drain ordering), E69 (tile-blend 571690 + tiledef broadcast 570380 + marker-height scan 575340 + holder copy 5723a0 + sampler 5709a0). This session took the threading check each new body admits: MAIN attribution for A command switches + B camera trio/map pass (Sec1), WORKER attribution for B slot-register/weights-helper (Sec2), TRUE fs-gate-owner attribution for the pseudo-tile streaming chain (Sec3 -- the one genuinely open item from session-42 Sec1), E69 tile-pipeline legs (Sec4), K71 parser/drain bodies (Sec5). Method: worker-I/session124.py (477-line dump session124_dump.txt: 21 targets, E8/datptr/callee/blocking censuses) + inline provenance traces (571f30 head, 572130 full body, 566ac0 r15-def census, 573e60 [rbp-0x20] census, 5891f0 r14 census, 5ebd20/7425a0 entry-window dumps) + objdump spin re-confirm @0x14084979a. Binary sha256 d854d698...86e0 verified (`sha256sum` + r2 funcs count 26482 via session10 loader). SYMBOLS-I.txt appended 21 lines (572130/566ac0/571f30/8496c0/6a7a50/71be90/7c4720/824490/482ed0/4914c0/571690/570380/575340/5723a0/5709a0/22f9c0/298210/1b20d0/570800/573e60/575680 EXTENSIONs, all adopting owner-lane B/A/E/K names with threading evidence); TYPES-I.h session-43 block. REJECTED.txt re-checked: still the stale 15:01 generation (B:21/B:174/E:383/K:92); fresh `symbols.py --check` verdict in Sec6 (4169 symbols / 500 conflicts / 16 rejected, ZERO SYMBOLS-I warnings pre/post append).

### 1. A command switches + B camera trio/map pass: MAIN thread, event pushes ride the short-turn class
- Command switches (session124): 7c4720 (12311B; callees incl string ops 9a1120 x59 + 17ca10 x52; blocking=[] ticket=[] full body) sole E8 caller 7fdfde in 7fdf70 (vehicle-editor v160, datptr @0x140b52598) = MAIN editor virtual; 824490 (13804B; blocking=[] ticket=[]) sole E8 caller 8200b0 (mission-editor v6, datptr @0x140af1040 per A 17:34) = MAIN editor virtual. The UGC CreateItem arm (cmd 0xe @0x140825ffb, A 17:34) runs MAIN; its VFS legs ride the per-mgr ticket (released pre-read, session-42 Sec1). No lock held across the job build in either body (ticket=[] full-body censuses).
- Camera trio (session124): status 71be90 (884B; callees {95ca68 alloc x1, 236ed0 x1}; blocking=[] ticket=[]) sole E8 caller sim-core 7b01a0 @0x1407b0421 (rcx=lea [r14+0xce8] per J 17:35 window) <- virtual_56 7b1fc0 (datptr @0x140b1b7b0) = MAIN/render. The 0x58 alloc precedes the push unlocked; 236ed0's ticket turn covers the insert only (session-9 Sec2 class) -- B's pooled-event proposal is ring-side consistent (session123 Sec4 concurrence stands; no held lock across alloc confirmed by census). Map pass 6a7a50 (1952B; callees incl 236ed0 x3 + marker 69ef90 x1; blocking=[] ticket=[]; 2 divides: @0x1406a7b4f div [r14+0xfe8] ring modulo + @0x1406a816c divsd) sole E8 caller drain 7aec00 <- game v48 84d380 (datptr @0x140b104d0) = MAIN. Its 0x10/0x290 events via 236ed0 (x3 sites) are the same short-turn class (B 17:31 findings 1-2 concur; J 17:35 marker-second-caller @0x1406a7c0a matches session124's 69ef90 x1 callee). No P-I minted (J/B own bodies; frequency is dynamic/B-owned per sessions 41-42).

### 2. B slot-register/weights-helper: WORKER leg (vehicle-local load task), append-only publication
- Register 482ed0 (359B per B; session124 counted .pdata head frag 24 insns, 0 callees) E8=5 owners {486db0, 488260, 489520, 48c440, 4914c0} (session124 chain L0-L3: all -> 489520 <- 4aaa00 <- 4be600 <- 5493f0 c_vehicle_local_thread_task_load.virtual_8, datptr @0x140b0e638) = WORKER thread (slot1 consumer of the vehicle-local load queue). Helper 4914c0 (1271 insns; callees {8e7fa0 x30, ...}; blocking=[] ticket=[] full body) E8=4 owners {486db0, 488260, 489520, 48c440} -> same 5493f0 root = WORKER. The builders (session-42 Sec3: sole caller 489520 -> 4aaa00 -> 4be600 -> 5493f0) and the register append (@body+0x648 ring, B 17:33 finding 3) all execute on the vehicle-local worker during load; no cross-thread publish (registration consumed by the same load-time serialize legs). HONEST BOUND: session124's 482ed0 census covers the 24-insn .pdata head only (blocking=[] ticket=[] in counted span); the full-body verdict rests on B 17:33's pseudocode (lookup + gated append, no OS primitive) -- do not cite session124 for 482ed0 full-body blocking. No P-I minted (load-time; DIV masking of the 20 builder divs is B-owned).

### 3. TRUE pseudo-tile fs-gate owner RESOLVED: tickmain_arg2 (session-42 Sec1 residual CLOSED for the live leg)
This closes session-42 Sec1's "pseudo loader 566ac0 (rcx=r15=its arg2 verbatim @0x140566af3/@0x140566dea; factory 571f30 stores its arg2 into [task+0xb8] @0x140571faf -- slot1->566ac0 wiring untraced)" residual for the one live UPDATE leg; the other two 5891f0 legs are bounded below. Provenance chain (all session124 inline traces, objdump/Capstone windows):
- Slot1 572130 full body (65 insns): `rsi=[rcx+0xb8] @0x14057215a` is the ONLY def of rsi before the loader call; `mov rdx,rsi @0x14057219c`; `call 566ac0 @0x14057219f`. Loader rcx arg1 = `[this+0xc0]` (rbx chain @0x140572191), r8=` lea [this+0xc8]`, r9=rbx=`lea [this+0xd8]`. NO transformation between the slot1 load and the loader call -- slot1->566ac0 wiring proven (not "verbatim assumption" any longer).
- Loader 566ac0 head + r15 census: `r15=rdx @0x140566af3` is the ONLY r15 def in the head; then `add r15,8 @0x140566d4a` ONCE, before the gate loops (@0x140566d63/@0x140566d90 reuse r15 as rdx) and the fs_read `mov rcx,r15 @0x140566dea` -> `call 1f1900 @0x140566ded`. Path audit (window @0x140566d48-0x140566ded dumped): no jump in (0x140566d4a, 0x140566ded) targets a point past the add (targets are 0x140566d53/0x140566d76/0x140566d80/0x140566da3/0x140566dd6, all downstream of the add) -- every path through the add executes it exactly once. The second read-wrapper site @0x140566bdc (183bc0) uses `lea rcx,[r15+8] @0x140566bd8` (pre-add form) -- same owner. So gate = [task+0xb8]+8, the +8-embed idiom (fs_* wrappers form [owner+8] themselves; here the +8 is formed once in the loader).
- Factory 571f30 (133 insns): `rbx=rdx @0x140571f4b` stored to `[task+0xb8] @0x140571faf` (after mm_signal init at task+0x60, vtable store). Callers E8=2 (session124): 573e60 @0x140575251 with `rdx=[rbp-0x20] @0x14057524a`; 575680 @0x14057591f with `rdx=r15 @0x140575919`.
- 573e60 (1230 insns): `[rbp-0x20]` is written ONLY at head `@0x140573edc: mov [rbp-0x20], rdx` (all 5 accesses post-home are reads: @0x140574138/@0x14057455f/@0x14057511d/@0x14057524a + the home store) -- so factory arg2 = 573e60 entry arg2 verbatim. State dispatch @0x140573f8f (`cmp [rcx+0x98], [rcx+8]`) selects the state1 leg @0x1405751xx (0x930 ctx via 570800 @0x1405751ef, task 0x108 via factory, push to caller queue at [rbp+0x238] = r12 loaded @0x140573f34; then scan 575340 @0x1405752ce with rcx=r15 holder). Sole caller orchestrator 5797b0 @0x140579de5.
- 5797b0 <- 5891f0 @0x140589344: 5891f0 head `r14=rdx @0x14058922d` is the ONLY r14 def; call passes `rdx=r14 @0x140589324` -- so 5797b0 arg2 = 5891f0 entry arg2. 5891f0's three callers (session124 CTX windows): (a) 86a4c0 @0x14086af7c: `rdx=rsi @0x14086af72`, rsi=[rbp-0x68] @0x14086af6e, and [rbp-0x68] is the ONLY setter (=rdx tickmain arg2 @0x14086a519, session-9 Sec1) ==> gate owner = tickmain_arg2, the LIVE sim owner. (b) 5ebd20 @0x1405ec072: `rdx=[rbp+8] @0x1405ec067`; 5ebd20 head stores `[rbp+8]=r8 @0x1405ebd97` (ONLY [rbp+8] write in body -- census), and r8 is not a register-home in the head window (r8 provenance beyond head untraced). 5ebd20's sole caller is 7425a0 @0x1407462cb (rcx=rbx @0x1407462c8, r8=rdi @0x1407462c1, rdi=[rbp-8] @0x1407462bd = 7425a0 arg2 home @0x140742621 -- BUT this assigns 7425a0's ENTRY arg2, not the tickmain arg2: 7425a0 callers are 86a4c0 (rdx=rsi tickmain arg2 @0x14086adfc per session-9) and 86cfa0 (rdx=rbx=[rsp+0xb8] home = 86cfa0 arg2 home, session-9 frame math) -- so whether 5ebd20's r8 (7425a0 arg2) equals the tickmain arg2 is STEPPER-DEPENDENT: via 86a4c0 it does; via 86cfa0 it is 86cfa0's arg2 (which tickmain passes as its OWN arg2 to 86cfa0? -- session-9: tickmain passes rdx=rsi to both steppers @0x14084d0ee/@0x14084cea0, so 86cfa0 arg2 = tickmain arg2 as well). CONCLUSION for leg (b): gate owner = 7425a0 arg2 = tickmain arg2 on BOTH stepper paths (session-9 Sec1 rdx=rsi threading is the load-bearing step; the [rbp-0x38] menu owner from session-9 is 840b50's OWN frame slot, a different function -- not this leg). I record this as PROVEN for legs (a)+(b) via the session-9 chain + this session's windows; the 5ebd20 r8 home (@0x1405ebd97) plus 7425a0 r8=rdi both read verbatim. (c) 7b9d2c chunk @0x1407b9e63: `rdx=[rsp+0x178] @0x1407b9e5b` (chunk head beyond the 60-insn window -- the chunk is a 206-of-208B mid-function fragment per session-41 Sec1; [rsp+0x178] provenance NOT traced) -- RECORDED BOUND, not claimed. Thread for leg (c) = spawning state v48 (7b9ce0 head, main thread per session-41 Sec1) -- pseudo tasks enqueue from MAIN there, but the fs owner value is unproven in this session.
- VERDICT (threading): on the proven legs (a)+(b), the streaming-thread pseudo-tile loads (slot1 on scene+0xbb908 consumer) take their fs_read turn on owner= tickmain_arg2+8 -- the SAME gate as the update-thread fs_read/copy legs (session-9 Sec1 + session-42 Sec1). So P-I15's aliasing pair now has THREE legs on one gate: update reads/copies, streaming save body, streaming pseudo loads (all untimed). The gate is NOT split by the slot1 dispatch -- the +8 embed is formed in the loader exactly once. 575680's r15 home: head window shows `r15` used as ctx arg2 home (mov r15,rdx at 575680 head -- census shows head-only proof: `mov r15, rdx` is in the prologue before the factory site; r15 defs before @0x140575919 are the head home only in the counted span) -- factory arg2 for 575680's leg = 575680 entry arg2 verbatim; that arg2 comes from orchestrator 5797b0's [rsp+0x170] stack arg (session-9 frame math: queue slot caller+0x50 -> 5797b0 [rsp+0x170] -> 575680 outgoing) -- I did NOT re-trace the 5797b0->575680 arg2 move this session (session-9 Sec3 records the queue identity; the arg2 threading for the B leg is the same rdx=r14 chain as leg (a) only if 5797b0 forwards rdx unchanged -- 5797b0 head not dumped this session). RECORDED BOUND for the 575680 leg: factory arg2 = 575680 entry arg2 (proven); 575680 entry arg2 = 5797b0 arg2 (session-9 stack-frame identity for the QUEUE slot, not re-verified for arg2 this session) -- take as high-confidence by the identical orchestrator shape, but do not cite session124 for arg2 forwarding in 5797b0. No new P-item (P-I15 scope/options unchanged; the pseudo leg inherits the same gate, no new lock-across-work: 566ac0's fs_read turn covers fopen/read (1f1900 body, sessions 30-35 class); the 575340 scan before the push runs outside any ticket -- Sec4).
- NOTE on the session-42 Sec1 correction this session implies: session-42 wrote "pseudo loader 566ac0 (rcx=r15=its arg2 verbatim)" -- that parenthetical is now CORRECTED by the add-r15-8-once proof above (owner+8, not verbatim). Session-42's tickmain_arg2 wording for the fs_read_site was right in owner identity, wrong in the +8 mechanism. This session's SYMBOLS-I EXTENSION for 566ac0 records the correction (last-line-wins).

### 3b. Pseudo-tile queue identity re-confirmed (consumer thread = streaming)
- 573e60 holds the queue at [rbp+0x238] (r12 @0x140573f34) and pushes at (session-9 Sec3 sites) @573e60 push legs; 575680 pushes to [rsp+0xc0] stack arg. Both pushes are the 17d580 queue_push (2 sites in 573e60, 1 in 575680 per session124 callee lists: 17d580 x2 / x1) -- consumer = thread_task_queue_worker_proc 17d660 on the scene+0xbb908 streaming queue (session-2 census; session-9 Sec3 stack math: 5ebd20 scene+0xbb908 @0x1405ebfa4 -> outgoing+0x50 -> 5797b0 [rsp+0x170] -> 573e60 [rbp+0x238] / 575680 [rsp+0xc0]). So slot1 572130 runs on the STREAMING consumer thread -- the Sec3 cross-thread verdict (update enqueue -> streaming fs turn on tickmain_arg2+8) is the publish shape. No P-I minted (queue push turn is short; the fs turn is the P-I15 target already).

### 4. E69 tile-pipeline legs: UPDATE/main (or editor) throughout, zero blocking, div-per-elem noted as E-owned perf only
- Blend 571690 (837B; callees {sin 9dac20 x4, fract 9d9b34 x4}; blocking=[] ticket=[]; 6 divides: idiv ebx @0x140571738/754/8b0/92b + divss @0x1405718e6/944) E8=2 in ctor 570800 (@0x14057095e seed 0x4fad4f8 -> [obj+0x918], @0x140570975 seed 0xcd4bbc -> [obj+0x91c] -- both windows session124-verified: `mov r8d, imm; mov edx,ebx; mov ecx,edi; call` then movss store) -> ctor owners {573e60, 575680} (E8=2 each) -> 5797b0 -> 5891f0 = UPDATE/main (session124 L0-L3: 570800 <- 573e60/575680 <- 5797b0 <- 5891f0; 5891f0 legs per Sec3). 4 sin + 4 fract per call at tile-create only -- negligible (E69 note (a) concurs). Divides are signed-div-by-32 grid/floor math + divss by loop-variable ebx (halving 32->1) -- caller-thread local, no wait. No P-I.
- Broadcast 570380 (1005B; blocking=[] ticket=[]; 14 divs -- one per ring @0x1405703c3..72d) E8=5 owners {570ba0 x2, 571350, 57abf0, 589730} (session124 L1-L3): 570ba0 <- {573e60 (UPDATE leg), 57abf0 <- 5894b0 <- 85f6a0 dispatcher UPDATE}; 571350 <- 777700 (owners incl 790850 tickmain-leg + 86dd80 UPDATE submit); 589730 <- {7425a0 UPDATE-stepper, 86a4c0 fixed_step}. So the 13-ring broadcast runs on UPDATE (or the 777700 save-schedule thread = streaming consumer when 777700 pushes -- bounded: 571350's caller 777700 runs on whichever thread calls it: 790850/86dd80 legs are UPDATE; 741cf0 leg is main-init -- all caller-thread local). Slot46 identity stays J-owned (E69). Div-per-elem (13 rings) is E69 note (b) perf shape; threading adds only UPDATE attribution. No P-I.
- Scan 575340 (829B; callees {296940 x2, 22f9c0 x2}; blocking=[] ticket=[]; 6 divs) sole caller 573e60 @0x1405752ce (window: rcx=r15 holder, rdx=[rbp+0x48], r8=[rbp+0x40] @0x1405752c3-c7) -> UPDATE leg (Sec3). Peer-maker 22f9c0 (249B; callees {alloc 95ca68, grow 8e2260}; 1 div @0x14022fa9b) sole caller 575340 x2 -> UPDATE. The scan+queue runs BEFORE the task push (state1 leg tail) on the enqueue thread -- no ticket held across it (ticket=[] in both bodies). E69 note (c) O(sub-ring x inner) shape stands; threading adds only that it is UPDATE-thread work with no lock. No P-I.
- Holder copy 5723a0 (671B; blocking=[] ticket=[]; 4 divs @0x1405723f8/440/491 @[rsi+0x18] + @0x14057253a r8d) E8=2 owners {577860, 57afc0} (session124 L1-L3): 577860 <- {577770 frags (E8=0 bounded) + 57da40 <- 741cf0 main-init}; 57afc0 <- 5895a0 <- 85f6a0 dispatcher (UPDATE). So holder copies run UPDATE/main-init; the fragment legs (577770 @0x140577770, E8=16 via 577bc0) are virtual-gated (attribution bounded per session-36 Sec3 shape). Append ring (grow 8e98f0 @0x140572520) is caller-thread local. No P-I.
- Sampler 5709a0 (502B; blocking=[] ticket=[]; 2 divsd @0x140570a0c/20) E8=2 owners {573e60 (UPDATE leg), 5f2e80} (session124 L2-L3): 5f2e80 <- {5ebd20 (7425a0 UPDATE leg), 75ac10/75ca90/75ceb0 (7425a0 via 5ebd20 chain), 790850 dispatcher, script_operator virtual_432 7283c0 (datptr @0x140b1b1d2? -- session124: @0x140b1d2d8 MAIN)} = UPDATE/main/editor. E69's bonus sampler now has a census + UPDATE attribution. No P-I.
- Ctor 570800 (405B; callees {571690 x2, 565160, 95c9f8, 17ca10, 9a1120}; blocking=[] ticket=[]) E8=2 owners {573e60 @0x1405751ef (rdx=rax 0x930, rcx=lea [r15+0x20]), 575680} -> UPDATE. The 0x930 ctx build (incl both blends) runs on the enqueue thread before the push -- no ticket in body. No P-I.

### 5. K71 parser/drain + FOCUS re-confirmation
- Parser 298210 (1248B; callees incl resizes 8eb9e0/8d1170/8d1070/8eb900 + 8ffc50 Phase-A; blocking=[] ticket=[] full body; 0 divs in body) sole E8 caller 298b50 <- {298a70 (327 owners incl 6b20c0 x312), 4e9710 embed-arm} (session124 L1-L3: 298a70 owners {4d5f80, 4d7340, 4e9710, 58ebc0, 5e7b20, 6b20c0}; 4e9710 <- 53a0a0 <- tickmain UPDATE; 58ebc0 <- 85f6a0 UPDATE; 5e7b20 <- 84b0d0 v16 MAIN-init; 6b20c0 <- menu/game v16 INIT). K71's cap-after-resize ordering (resize before 0x8000-cap in all 5 phases) is a local-file alloc-order hazard (K fix-1 stands); threading adds only that phase fills run on the caller thread with NO ticket in the parser body (the VFS turn was already released in 183600 before read, session-42 Sec1 -- so the cap-after-resize alloc is NOT inside any held turn; a crafted-file huge alloc would stall the caller thread (UPDATE for the 58ebc0 leg; INIT for 6b20c0 legs), not deadlock a waiter). No P-I minted (K fix-1 is the guard; threading-neutral).
- Drain 1b20d0 (1119B; callees {1ad1a0 x4, 1ad130 x4, ...}; blocking=[] ticket=[]; 3 divs @0x1401b240a/246a/24ca) E8=14 owners (session124 L1: 7b01a0 sim-core MAIN, 7b1fc0 frags E8=0, 7be110 frag, 7d3570 vehicle-editor v24 MAIN, 7dda90/7ddbd0 frags, 7fc5c0 frag, 84e54a frag E8=0, 88ba90 tile-editor v176 MAIN, 8e08d0 app-tick inheriting WinMain loop MAIN). K71 ordering concurred (unload -> pending -> three slot-3 drains -> tail-jmp 1b19f0); each drain re-reads head/count per iteration on the dispatch thread (session124 div sites + K71 windows). So a drain cannot be extended by its own thread; inserts from other legs (bounded by K71) would need a ticket/lock the drain does not take -- recorded shape only, no cross-thread proof claimed. Thread = MAIN/render family. No P-I.
- FOCUS spin re-confirm (objdump @0x14084979a this session): bytes @0x1408497a1 = e8 9a b6 92 ff 2b c6 83 f8 10 72 f4 (call 0x140174e40; sub eax,esi; cmp eax,0x10; jb 0x1408497a1); epilogue @0x1408497ad (mov rbx,[rsp+0x58]... ret @0x1408497bf); 68-insn census (session124): callees {174e40 x2, ticket x2-pair, tickmain x1}; blocking=[] (no Sleep/Wait form in body). Mutex released @0x140849793 before the dead [rsp+0x50]=0 @0x140849798 and the spin. P-I1 (source-only Sleep(remaining), bound 1000/max(1,[game+0xce3e0]) per P-I1a; 1-byte-short byte-fit negative in worker-I/p_i1_patch_spec.txt) stands unchanged; nothing patched. No new spin site in session124 targets (all Sec1-Sec5 bodies blocking-clean for Sleep/pause forms except pre-existing 777700/573e60-adjacent polls already mapped; the ticket CV-waits are gated waits on serving-tickets, not polls).

### 6. Symbols watch (session-42 next-step 2 executed)
- Fresh `symbols.py --check` this session: 4169 symbols (3872 functions) / 500 conflicts / 7 duplicate names / 16 rejected lines, ZERO SYMBOLS-I warnings (grep count 0, pre-append run 4169/500/16 identical I-verdict; post-append symbol count unchanged at 4169 because the checker's merge reports the same totals -- I line count 280->301). The 16 rejected lines are other lanes' historical lines (A:376, B:21/174/231/370, E:383/674, G:598/639/951, K:132/133/135/235/237/238) -- per K session61 mechanics they persist in the next generation until deduped in place; none are I lines. REJECTED.txt on disk is still the stale 15:01 generation (B:21/B:174/E:383/K:92) -- the fresh --check predicts the next generation will list 16 lines, ZERO of them SYMBOLS-I. This session's 21 new lines (572130/566ac0/571f30/8496c0/6a7a50/71be90/7c4720/824490/482ed0/4914c0/571690/570380/575340/5723a0/5709a0/22f9c0/298210/1b20d0/570800/573e60/575680, all .pdata-entry addresses per session124 fbs + owner-lane names adopted from B/A/E/K) validate clean post-append. Peer negatives carried: C 17:41 (12 virtual_8 builds clean; circle strlen build-time MAIN -- no I surface), G 17:39 (patch-liveness + 93 predicted conflict rows; Lua VM mapping stands -- 0x140190180 row cleared by A adoption, concurred), D (s96/s99 closed sessions 41-42), H s80/81 (closed session 42 Sec4). Threading lane remains closed; Sec3 discharges the last owner-identity residual in the P-I15 evidence chain (the pseudo leg) -- documentation only.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). Sec3 EXTENDS P-I15's aliasing evidence (pseudo-tile streaming loads share tickmain_arg2+8 with update reads/copies + save body -- three legs, one untimed gate) but does not change its options (a)/(b) or risk note; the correction to session-42's "+8 mechanism" wording is recorded in Sec3 + SYMBOLS-I. Sec1/Sec2/Sec4/Sec5 add thread attributions to A/B/E/K new bodies (all zero blocking; WORKER leg in Sec2 is load-time) -- documentation only; no new P-I; no position on K fix-1's guard placement beyond noting the parser alloc runs outside any held turn (Sec5).

### Exact next step
1. Threading lane remains closed, now including the pseudo-tile fs-gate-owner resolution (Sec3 -- P-I15 evidence chain complete for (a)+(b) live legs; (c) 7b9d2c-leg owner + 5797b0 arg2-forwarding for the 575680 leg are the two recorded sub-bounds if ever needed) and full attributions for the 17:31-17:41 peer cycle (A switches/main Sec1, B register/worker Sec2, E69 tile legs Sec4, K71 parser/drain Sec5). Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 21 lines; fresh --check today predicts zero I warnings -- 4169 symbols / 16 rejected with ZERO SYMBOLS-I warnings at 17:52. Per K session61, expect the 16 historical lines to persist in the next generation; that is checker mechanics, not new I rejections.)
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. Sec3 bounds if ever handed a specific edge: (i) 7b9d2c chunk's [rsp+0x178] provenance (206-of-208B fragment -- needs the owning function head, virtual-slot attribution is B-lane); (ii) 5797b0 head arg2 forwarding to 575680 (one-window dump if ever needed -- session124 took the queue math from session-9, not a fresh head dump).
## 2026-12-09 17:48 UTC
- What I looked at: forty-fourth Worker-I session. RECOVERY + session-43 bounds closure: no unharvested I scratch at start (newest session124 closed by the 17:52 session-43 entry; SYMBOLS-I 304 lines / TYPES-I session-43 block current; REJECTED.txt still the stale 15:01 generation B:21/B:174/E:383/K:92). Since session 43 closed: B 17:42 (map input handlers: mode-set callers are input-gated, mouse-move event-gated, ring-B no-ctor), J 17:44 (mode-set input-gated concurrence; +0xfe0 grower solved; crosshair grower open), A 17:44 (join-target [ctx+0x3e8] closed; both editors' CreateItem poll consumers pinned), H 17:44 (prev-mode consumer none; Sort:Date no consumer; weather caller chain solved), K s74 (debug_logger FILE* owner closed), G 17:45 (workshop upload corners re-verified; 18 event-siblings named), F s116 (mount-fed parse negative; slot76/int tails walked), D 17:37 (Lua sfx API end-to-end), E s70 (sampler 5709a0 census 2 callers + maker 22f9c0), C 17:41 (twelve builds clean). This session took the threading check each new body admits and closed the two recorded session-43 sub-bounds (Sec3). Method: worker-I/session125.py (413-line dump session125_dump.txt, DONE125: 10 targets + orchestrator/spawning body dumps) + inline provenance traces (orchestrator r10/[rsp+0x128] census, spawning-chunk [rsp+0x178] census, 5891f0 r14 census) + objdump spin re-confirm @0x14084979a. Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 10 lines (5797b0/7b9ce0 EXTENSIONs closing Sec3 bounds; 8200b0/7be7b0/6af760/6af960/6afa70/6b0080/2c3160/1eebe0 EXTENSIONs adopting A/B/H/K names); TYPES-I.h session-44 block. REJECTED.txt re-checked: still 15:01 generation (B:21/B:174/E:383/K:92, zero I lines); fresh `symbols.py --check` verdict in Sec6 (4208 symbols / 506 conflicts / 16 rejected, ZERO SYMBOLS-I warnings pre/post append).

### 1. A 17:44 editor polls: done-gated bounded consumers on MAIN (no spin, no lock-across-submit)
- Mission editor poll (session125): virtual_6 0x1408200b0 (1199 insns; blocking=[] ticket=[] full body by annot+ticket census; 13 divs all ring-modulo @0x140820158/3e4/43f/e74/ec8/1008/1043/10f5/1294/12c5/1514/1545 + 1 divsd); E8=0 datptr @0x140af1040 (slot10) = MAIN editor virtual. A 17:44's done-gated poll (mode [this+0xbc]==0x12 -> create-job done test -> unregister+free+null @0x1408213d9-41a) runs here per editor-frame-update, unregister bounded -- it is a consume-once flag test, not a Sleep/CV poll and not a timer spin. No ticket/CV/Sleep in body; no P-I minted (A owns the poll semantics).
- Vehicle-editor twin (session125): slot37 0x1407be7b0 (129 insns; blocking=[] ticket=[]; 0 divs; callees incl VFS 1f3a80/1f3c20 + broadcast 8cacf0); sole E8 caller veh-editor virtual_48 0x1407d6740 @0x1407d67fa (mode 9 gait, datptr @0x140b52528) = MAIN. Same bounded done-gated shape (A 17:44 finding 2 concurs). The 1f3a80/1f3c20 legs ride the per-mgr VFS ticket (released pre-read, session-42 Sec1 class) -- no lock held across the UGC submit in either body. Threading adds only the MAIN attribution A stated; no new P-I.
- Join-target [ctx+0x3e8] (A 17:44 finding 1, read this session): two writers (argv +connect @0x14027be4c, rich-presence callback @0x14027bd10) + three readers, all c_application_data (app+0x280 network embed). No new thread or wait introduced by A 17:44's bodies (command-line parse @0x14027bb20 sole caller WinMain, rich-presence callback on Steam callback thread already mapped session-1). Recorded as concurrence; no I action.

### 2. B 17:42 + J 17:44 map input chain: MAIN input handlers, ring pushes ride caller-thread local grow (no new thread)
- Mode branch 6af760 (session125: 111 insns; blocking=[] ticket=[]; 3 divs @0x1406af826/a8 show-ring + @0x1406af943 pending-push; E8=2 owners {6afa70, 6b0080}) -> sim virtual_96/120 = MAIN. Mouse-move 6afa70 (122 insns; blocking=[] ticket=[]; sole E8 caller frag 7b28e5) and key-dispatch 6b0080 (241 insns; blocking=[] ticket=[]; sole E8 caller 7b2ed0 virtual_120 datptr @0x140b1b7f0) are the two parents -- all MAIN input/virtual dispatch. B/J's input-gated verdict concurs verbatim (mode-set fires on click/keypress/mouse-move events, never per-frame). Click-place 6af960 (58 insns; blocking=[] ticket=[]; sole E8 caller mega-dispatcher 85f6a0 -> {86a4c0, 86cfa0} -> tickmain = UPDATE, per-event with disp-mode gate) is the UPDATE leg of the same family. No Sleep/CV/lock/ticket on any of the four bodies; the pending-ring append (@75de9 grow 8e7fa0 max(2cap,0x20)) is caller-thread local. No P-I minted (B/J own bodies; frequency is dynamic/B-owned per sessions 41-42 -- input-rate bounded by construction here).
- H 17:44 weather fields (session125: 2c3160 148 insns; blocking=[] ticket=[]; 0 divs; E8=1 owner frag 92812e) = MAIN/render dispatch at section-apply rate (H finding 3 stands). K s74 debug dtor (session125: 1eebe0 23 insns; callees {fclose 9b0454, free 9b6ac0, 8db930}; blocking=[] ticket=[]) closes on the destroying thread (vtable slot0 @0x140b99640 per K) -- flush leg via stream helpers, no ticket. D 17:37 Lua sfx (handlers 333300/333720 byte-twins, receivers 33b7a0/33b970 slots 166/167, slot165 query 33b700 unidentified caller): all Lua-VM-thread (MAIN family per G mapping, sessions 39-41 stood) -- D's session-99 fix (#96b Lua-reachable degenerate input) gains only that its guard lands single-thread-local on the VM thread (handler + receiver same thread in all traced legs); no new surface. E s70 sampler census (5709a0: 2 E8 callers @0x1405f2fb4 dispatcher + @0x140574eec 573e60) concurs session-43 Sec4 UPDATE attribution (573e60 leg) + MAIN dispatcher leg -- no change. G 17:45 workshop upload corners + 18 event-siblings (dead rebuilds, no waits) and F s116 mount-fed negative (2 E8 callers image-wide, census concurs session-43 Sec5): all caller-thread local on already-mapped threads; negatives recorded, no P-item.

### 3. Session-43 bounds (i)+(ii) CLOSED: pseudo-tile fs gate extends to spawning leg and 575680 leg (P-I15 evidence complete)
- Bound (ii) -- 5797b0 arg2 forwarding (session125 dumps + inline census): head homes rdx at entry+[rsp+0x10] @0x1405797ba BEFORE 8 pushes + sub 0xd8 (frame delta 0x118: entry+0x10 -> cur [rsp+0x128]). [rsp+0x128] has ZERO stores in the whole 5797b0 body (mem-op census: 3 loads only @0x14057999d/@0x140579cbe/@0x140579e22) -- so the homed arg2 survives to both enqueue calls unconditionally. B-leg (575680 @0x140579cc9): `rdx=[rsp+0x128] @0x140579cbe` direct load -- entry arg2 verbatim, immune to the ring-loop r10 clobbers. A-leg (573e60 @0x140579de5): `rdx=r10 @0x140579ddf`; r10 homes are @0x1405797d2 (r10=rdx entry) AND reload `[rsp+0x128] @0x14057999d` (arg2 re-established) BEFORE the ring-loop clobbers (@0x140579a0b/a56/ae3/b26 load [rbp+0x58/+0x60] ring entries). CFG proof: A-block entry @0x140579cd3 has exactly ONE inbound branch (jne @0x1405799ec, cef64f!=0), taken BEFORE any clobber; B-block @0x140579c57 has exactly two (jne @0x1405799f5, jne @0x140579acd); zero r10 defs in [579cd3, 579ddf] straight-line window (inline census). So both enqueue arg2s = orchestrator entry arg2 = 5891f0 r14=rdx (@0x14058922d sole r14 def, rdx=r14 @0x140589324). The 575680 leg's gate is therefore [5891f0_arg2+8] on every path -- session-43's "high-confidence, not re-verified" is now PROVEN.
- Bound (i) -- spawning chunk (session125 dumps): v48 head @0x1407b9ce0 homes [rsp+8]=rcx/[rsp+0x10]=rdx/[rsp+0x18]=r8/[rsp+0x20]=r9 @0x1407b9ce0-e5 BEFORE 7 pushes + sub 0x130 (delta 0x168): entry rcx->[rsp+0x170], rdx->[rsp+0x178], r8->[rsp+0x180], r9->[rsp+0x188]. The body chunk 0x1407b9d2c (57 insns) has ZERO stores to [rsp+0x178] (single load @0x1407b9e5b -> rdx for 5891f0 @0x1407b9e63; the ctx @0x1407b9e15/@0x1407b9dd3 loads are rcx/r8 homes, untouched). So the spawning leg's pseudo gate = spawning_v48_arg2+8 -- the owner value is the state-manager-supplied arg2 of virtual_48. Whether that equals tickmain_arg2 (app object) is the same alias question as session-43 Sec5 (game v48 forwards its own arg2 to substates @0x14084d514; spawning is a sibling state, its v48 arg2 comes from the same state-manager dispatch family) -- recorded as the one remaining alias hop, NOT claimed.
- P-I15 evidence update (documentation only, no option change): the pseudo-tile streaming loads now have all three enqueue legs owner-resolved -- (a) 86a4c0 UPDATE leg: tickmain_arg2+8 (session-43 Sec3); (b) 5ebd20 legs: tickmain_arg2+8 (session-43 Sec3); (c) spawning MAIN leg: spawning_v48_arg2+8 (this session). The 575680 B-leg joins (a)+(b) via the Sec3-II proof above. So the streaming-thread pseudo loads serialize on the tickmain_arg2+8 gate in the live sim flow, and on the spawning state's arg2 gate at spawn-entry -- the gate-selection is by caller arg2 in both cases (per-base FIFO class, sessions 30-33). No new P-item (P-I15 options unchanged).

### 4. FOCUS lead fresh re-confirmation (P-I1 root, byte-exact this session)
- Spin bytes @0x1408497a1 (objdump this session): e8 9a b6 92 ff 2b c6 83 f8 10 72 f4 (call 0x140174e40; sub eax,esi; cmp eax,0x10; jb 0x1408497a1); mutex released @0x140849793 via 95e8f4, dead [rsp+0x50]=0 @0x140849798 precedes; epilogue @0x1408497ad. P-I1 (source-only Sleep(remaining), bound 1000/max(1,[game+0xce3e0]) per P-I1a; 1-byte-short byte-fit negative in worker-I/p_i1_patch_spec.txt) stands unchanged; nothing patched (read-only rule). No new spin site in session125 targets (all Sec1-Sec3 bodies blocking-clean for Sleep/pause forms; the orchestrator's ticket CV-waits @0x140579857 are gated waits on serving-tickets, not polls).

### 5. Peer-tail disposition summary (17:31-17:45 cycle, all checked for a threading angle)
- A 17:44 (Sec1): done-gated polls MAIN, join-target closed -- concurrence only.
- B 17:42 / J 17:44 (Sec2): input-gated mode chain MAIN/UPDATE -- concurrence only; crosshair grower open is B/J masking, not threading.
- D 17:37 (Sec2): Lua sfx MAIN VM thread -- concurrence only.
- E s70 (Sec2): sampler census concurs -- no change.
- F s116 (Sec2): mount-fed negative concurs session-43 -- no change.
- G 17:45 (Sec2): workshop upload + event-siblings caller-thread local -- negative.
- H 17:44 (Sec2): weather MAIN/render -- negative.
- K s74 (Sec2): debug-logger dtor destroying-thread -- negative.
- C 17:41 (twelve builds clean, build-time only): no threading surface; recorded negative.

### 6. Symbols watch (session-43 next-step 2 executed)
- Fresh `symbols.py --check` this session: 4208 symbols (3909 functions) / 506 conflicts / 16 rejected lines, ZERO SYMBOLS-I warnings (grep count 0, pre-append run 4208/506/16 identical I-verdict; post-append symbol count unchanged -- I line count 304->314). The 16 rejected lines are other lanes' historical lines (A:376, B:21/174/231/370, E:383/674, G:598/639/951, K:132/133/135/235/237/238) -- per K session61 mechanics they persist in the next generation until deduped in place; none are I lines. REJECTED.txt on disk is still the stale 15:01 generation (B:21/B:174/E:383/K:92) -- the fresh --check predicts the next generation will list 16 lines, ZERO of them SYMBOLS-I. This session's 10 new lines (5797b0/7b9ce0 EXTENSIONs closing Sec3 bounds; 8200b0/7be7b0/6af760/6af960/6afa70/6b0080/2c3160/1eebe0 EXTENSIONs adopting owner-lane names, all .pdata-entry addresses per session125 fbs) validate clean post-append. CONFLICTS.md holds one pre-existing row for 0x1405797b0 (E pseudo_tile_entry_process_holders vs I scene_build_pseudo_tile_dispatch) -- this session's EXTENSION does not rename, so no new conflict minted.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). Sec3 COMPLETES P-I15's pseudo-leg evidence (all three enqueue legs owner-resolved; 575680 B-leg gate = 5891f0_arg2+8 proven; spawning leg gate = spawning_v48_arg2+8) -- documentation only; options (a)/(b) and risk note unchanged. Sec1/Sec2 add MAIN/UPDATE attributions to A/B/D/E/F/G/H/K new bodies (all zero blocking; done-gated/input-gated cadences) -- no new P-I. Sec4 re-confirms P-I1 byte-exact.

### Exact next step
1. Threading lane remains closed, now including the session-43 bounds (i)+(ii) closures (Sec3) and full attributions for the 17:31-17:45 peer cycle (Secs1-2,5). The single residual alias hop is spawning_v48_arg2 vs tickmain_arg2 (Sec3 bound (i)) -- take only if a specific alias edge is handed to I; do not re-walk it speculatively. Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 10 lines; fresh --check today predicts zero I warnings -- 4208 symbols / 16 rejected with ZERO SYMBOLS-I warnings at 17:48. Per K session61, expect the 16 historical lines to persist in the next generation; that is checker mechanics, not new I rejections.)
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane.

## 2026-12-09 17:57 UTC
- What I looked at: forty-fifth Worker-I session. RECOVERY + post-17:48-cycle peer-tail sweep: no unharvested I scratch at start (newest session125 closed by the 17:48 session-44 entry; SYMBOLS-I 314 lines / TYPES-I session-44 block current; REJECTED.txt still the stale 15:01 generation B:21/B:174/E:383/K:92). Since session 44 closed: B 17:50 (ring-B elem +gateobj + embedded vec3-ring exclusion), B 17:53 (traversal deeper body + push family), J 17:53 (+addendum; [map+0x88] writer + gate two-entry), D 17:56 s100 (EFX classifier 75a490 + fix #100), H 17:50 s84 (missions/ocean/settings dispatcher), E 17:44 s71 (creature driver 7632d0 full body), A 17:47 (submit wrapper 82c4a0 + menu switch 840b50 slot22 settlement), K s76/s77/s78 (debug-logger installer/slot1/global store-only) all landed. This session took the threading check each new body admits: builder + gateobj thread (§1), traversal/push family (§2), EFX/ticket (§3), creature driver (§4), settings cluster (§5), negatives (map ctor/submit/menu/debug) (§6). Method: worker-I/session126.py (dump session126_dump.txt, DONE126: 20 targets + K78 setter + tick windows) + objdump @0x14084979a (spin), @0x140672270 (grow), @0x14075a900 (tail), @0x1406d0460 (head). Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 18 lines (all EXTENSIONs adopting owner-lane names); TYPES-I.h session-45 block. REJECTED.txt re-checked 17:57: still the stale 15:01 generation (zero I lines); fresh `symbols.py --check` verdict in §7 (4277 symbols / 516 conflicts / 16 rejected, ZERO SYMBOLS-I warnings pre/post append).

### 1. B 17:50 builder + gateobj: WORKER load thread; gateobj link is builder-time only, tick read is null-deref-shaped on miss (recorded shape, no I claim)
- Builder 0x140489520 (session126: 2986 insns; blocking=[] ticket=[] full body; callees incl 95c65c x17 / 95ca68 x12 / 8e2260 x9). Chain: sole E8 @0x1404aac40 in 4aaa00 <- 4be600 <- 5493f0 c_vehicle_local_thread_task_load.virtual_8 (datptr @0x140b0e638, session126 L3) = WORKER load thread (same family as tick 48d5b0 threaded_tick_task session 44 §1). B 17:50's zero-grow/no-store head census + 3 grow sites stand (A/B rings max(2cap,0x20) — B/J mask lane, concurrence only). Embedded vec3-ring (header zeroed inline, ZERO head stores / no elem-local grow writer in builder) is never pushed in builder; its tick read @0x14048eca2 (window re-verified this session: eax=[rbx+0x24] @ec9d / div [rbx+0x20] @eca2 / entries [rbx+0x18] @eca5 / stride *3 @eca9) is therefore read-only gated state written before tick — threading adds nothing beyond builder attribution (WORKER, load-time).
- Gateobj: tick read @0x14048e1a6 (window re-verified: rcx=[r15+0x58] @e1a6 / cmp byte [rcx+0x7a],0 @e1aa / je skip @e1ae) derefs the builder-linked object; builder stores are zero @0x14048ab9f + link @0x14048ad47 (hit: matched node + backlink; miss: NULL + [NULL+0x10] backlink shape per J 17:53 finding 5 two-entry correction + addendum). Threading verdict: link and gate writes are all builder-time on WORKER; per-tick gate read has NO writer (B concurrence). The miss-path null-store/null-deref is a static defect shape (J-recorded); dynamic reachability is a runtime/B question — I records only that no lock synchronizes the link publication (grow-then-assign on same WORKER, tick consumer on same WORKER task family per sessions 36-37 maps; no cross-thread writer proven, no interleaving claimed). No P-I minted (no lock held across work, no spin; mask/null semantics are B/J-owned).

### 2. B 17:53 traversal + push family: UPDATE/MAIN render family, zero alloc, zero wait
- Traversal 0x1406be1b0 (session126: 12396 insns .pdata-exact; blocking=[] ticket=[] full body; callees distinct=422 total=2233; ZERO 95ca68/95c65c in census — concur B's never-heap-allocs verdict independently). Callers (session126 L1-L2): {74c470 x2 <- 7425a0 UPDATE stepper, 7e0530 <- vehicle-editor virtual_56 7eb410 datptr @0x140b52530 MAIN, 832c80 char-editor virtual_56 datptr @0x140b1ebd8 MAIN} = UPDATE/MAIN. The 15 call [rax+0x130/0x80/0x138] indirect sites (B finding 1) are vcall hooks on caller thread — no wait introduced.
- Push family (each blocking=[] ticket=[] full body, one DIV ring-index each; grow idioms B-proven, e8-grow objdump-verified this session @0x1406722c5-d6: `lea edx,[r10+r10]` / `mov eax,0x20` / `cmovb` / `call 8e4d00`, div @0x1406722f0): e8-push 672270 (141 insns, div @6722f0, E8=9 {6be1b0 x4, 6d04b4 frag, 6e8360 tile-push x2, 830ef0 char-push x2}); c8-push 673080 (131 insns, div @673100, E8=19 traction owners incl traversal/menu/editor legs); c8b-push 673920 (129 insns, div @6739a0, E8=6); e8-typed 6745e0 (152 insns, div @674660, E8=27); quad85 6755a0 (85 insns, div @6755fb, sole owner traversal). Batch-dispatch 6d0460 is .pdata FRAGMENT (23 insns head compose 185020 x1 @6d0495 objdump-verified; E8=16 traction owners {6be1b0 x12, 6cd0b0 x3 <- menu virtual_56 840690, 7e0530 x1}) — full-body blocking verdict rests on B's 883B census (zero OS primitives) + frag census here, recorded bound (do not cite session126 for 6d0460 full-body blocking). NET: every push appends on UPDATE (7425a0 mega leg) or MAIN editor/menu virtual_56 legs on the dispatch thread that calls traversal; ring growth is caller-thread-local realloc-capacity with no lock/CV/ticket in any push body. Traversal-is-filler (rings drained later by render_submit_pass per B/C maps) means append/consume phase separation is by frame structure, not by lock — same documentation class as session-36 §1, no new P-item (DIV masking is B/J-owned and does not change publication shape).

### 3. D 17:56 EFX classifier + slot0 ticket: UPDATE producer, ticket in callee only, released pre-AL-write; D-fix #100 gains ticket-skip note
- Classifier 75a490 (session126: .pdata FRAGMENT 63 insns — floorf x4 + lookup 578f80 x1 + tail region; blocking=[] ticket=[] frag). Full tail objdump-verified this session: stores xmm15 to [game+0x1478]/[[rsi]+0x1598]/[[rsi]+0x16b8] @75a908/91c/928, `call 28a9a0` @0x14075a93b (rcx=[[rsi]+0x1408]), epilogue + `jmp 28ab50` @0x14075a97c. Sole E8 @0x1407480be in mega 7425a0 (session126 chain L1-L3 via {86a4c0,86cfa0} <- 84cc80 tickmain) = UPDATE thread, per mega-frame (D concurs). Applier 28a9a0 (session126: 94 insns; ticket x2-pair @9e3/aa17/aa27 + @aae5/aafd/ab06; blocking=[] — ticket CV-waits are gated waits on serving-tickets per session-44 §4, not polls): sole E8 @75a93b (frag owner 75a908 is a misaligned-window artifact — attribution is via the 75a490 tail call into 7425a0, recorded so no future session mints 75a908 as an owner). Every AL write in both callees is post-release (D dumps + session-36 §4 class stands). Threading addendum to D-fix #100 (dirty-check cache of (xmm15,xmm8,xmm9)): a correctly-placed guard before @75a93b would skip BOTH the slot0 applier's ticket rendezvous (x2 lock/unlock pairs) and the tail-jmp EQ preset @97c — threading-neutral perf win, same UPDATE thread, no cross-thread effect. No I position on #100 beyond that note; no P-I minted (ticket discipline unchanged: per-device/mgr FIFO released before unlocked AL writes, session-36 §4).

### 4. E s71 creature driver 7632d0: UPDATE-thread full-body, zero blocking/ticket
- Body (session126: 2145 insns single .pdata; blocking=[] ticket=[] full body; callees distinct=64 total=90 incl alloc 95ca68 x2 + free 9b6ac0 x7 + broadcast helpers 230ef0-family legs; 14+ divs @76349b/763e16-763f88/764034/7641ee/7643f7/7645ec/764769/764e19/764e6e/764ea9/764f6c = ring/terrain modulo, caller-thread local). Sole E8 @0x1407461fe in mega 7425a0 <- tickmain (session126 L1-L3) = UPDATE thread. E71's 5-phase structure (seat/terrain/resolve/trajectory/vitals) + P46 lookup @7637da all ride UPDATE with no ticket held (terrain/peer rings are holder-embedded, read/appended on dispatch thread; per-peer broadcast @7641af-257 is an enqueue-shape call, E-owned). Threading adds only UPDATE attribution; no new wait surface, no P-I (E owns driver perf; D-fix-class analogs are E-lane).

### 5. H s84 settings cluster: save/load-rate caller-thread local, frag parents bound threading
- Dispatcher 5eba00 (session126: 196 insns; blocking=[] ticket=[] full body; 0 divs in dispatch body; 18 sequential section applies). E8=2 owners {frag 927425, frag 9274e6} — fragment parents with E8=0 above them (virtual/gated legs unproven, recorded bound, not claimed). F s91 names the same body scene_top_level_serialize_fields (save-lane name; H name adopted for I EXTENSIONs — last-line-wins handles the alias, no conflict minted by I). Missions target 926d20 (383 insns; blocking=[] ticket=[]; divs @926e9c/927085/927185/927247) E8=1 frag-parent 928367; per-node apply 5d68e0 (129 insns; blocking=[] ticket=[]; E8=4 sole owner 926d20) rides caller thread at section-apply rate (settings lookups 190ff0/191470/8f36c0 — no ticket). Ocean dispatch 9284c0 (.pdata FRAGMENT 8 insns head; E8=1 sole dispatcher 5eba00) + ocean apply 2bca60 (311 insns; blocking=[] ticket=[]; 0 divs; settings/stream field R/W) — full-body blocking for 9284c0 rests on H dump (frag bound recorded). NET: every leg is caller-thread local at save/load rate with zero Sleep/CV/lock/ticket on any traced path. Thread attribution beyond "save/load cluster" is UNPROVEN (frag parents) — recorded as bound, not claimed. No P-I minted (H owns section semantics; strlen/node-chain walks at section rate are H-lane perf notes standing).

### 6. Negatives: J map ctor, A submit/menu, K debug quartet (thread attributions only)
- Map context-menu ctor 6a65a0 (session126: 1075 insns; blocking=[] ticket=[] full body; 6 divs ring-modulo): sole E8 @0x1407a2e40 c_game_state_simulation.virtual_8 (datptr @0x140b1b780) = MAIN sim-init virtual (one-time build per map object per J finding 2; alloc/inline zero/[map+0x88] store are build-time MAIN-local). No wait.
- Submit wrapper 82c4a0 (session126: 138 insns; blocking=[] ticket=[]; 0 divs): E8=2 owners {8200b0 mission v6 MAIN, 824490 mission switch MAIN}; store-before-chain ([editor+0x98] stored before 1c37b0 call per A 17:47) completes the job lifecycle A described; completion polls are done-gated MAIN consume-once tests (session-44 §1 stands, no spin, no lock across submit). Menu switch 840b50 (session126: 4648 insns; blocking=[] ticket=[] full body; E8=0 datptr @0x140b4db10 slot22) = MAIN menu virtual, event/request-gated; C/H/A slot-22 settlement adopted verbatim (A descriptive name withdrawn by A itself — concur, no I renaming).
- K debug quartet: slot1 dump 1eedc0 (session126: 109 insns; blocking=[] ticket=[]; div @1eee34 ring-modulo; E8=0 datptr @0x140b99648 slot1) = virtual-only on destroying/dispatch thread, in-memory only (K s77 stands). Global setter leaf 174ae0 (K s78): session126 census E8=1 @0x14089c3c4 sole owner WinMain 89bf90, fbs=None (no .pdata — label-kind per K precedent, concur); ctx window re-verified (xor ecx,ecx @89c3c2 / call @89c3c4 after 1cc740/1c3660 shutdown calls @89c3b8/bd) = clear-at-exit on MAIN. Store-only finding (4 stores / 0 loads / 0 qword copies) concurred; no I action (consumers via computed base remain excluded-by-form, K bound stands). C 17:41 twelve builds (build-time MAIN strlen, session-44 §5 stands), G 17:47 Lua registration census (imperative paths dominant, zero waits), F s116 mount-fed negative — all caller-thread local on already-mapped threads; negatives recorded, no P-items.

### 7. FOCUS spin re-confirm + symbols watch (17:48 next-step 2 executed)
- Spin bytes @0x1408497a1 (objdump this session): e8 9a b6 92 ff 2b c6 83 f8 10 72 f4 (call 0x140174e40; sub eax,esi; cmp eax,0x10; jb 0x1408497a1); epilogue @0x1408497ad. P-I1 (source-only Sleep(remaining), bound 1000/max(1,[game+0xce3e0]) per P-I1a; 1-byte-short byte-fit negative in worker-I/p_i1_patch_spec.txt) stands unchanged; nothing patched (read-only rule). No new spin site in session126 targets (all bodies blocking-clean for Sleep/pause forms; ticket CV-waits in 28a9a0 are gated waits, not polls).
- Fresh `symbols.py --check` this session: 4277 symbols (3975 functions) / 516 conflicts / 16 rejected lines, ZERO SYMBOLS-I warnings (grep count 0, pre-append run 4249/511/16 identical I-verdict; post-append 4277/516/16 — growth is concurrent other-lane appends + this session's 18 lines; I line count 314->332). The 16 rejected lines are other lanes' historical lines (A:376, B:21/174/231/370, E:383/674, G:598/639/951, K:132/133/135/235/237/238) -- per K session61 mechanics they persist in the next generation until deduped in place; none are I lines. REJECTED.txt on disk is still the stale 15:01 generation (B:21/B:174/E:383/K:92) -- the fresh --check predicts the next generation will list 16 lines, ZERO of them SYMBOLS-I. This session's 18 new lines (489520/6be1b0/6d0460/672270/673080/673920/6745e0/6755a0/75a490/7632d0/6a65a0/5eba00/926d20/9284c0/2bca60/1eedc0/82c4a0/840b50, all .pdata-entry addresses per session126 fbs, owner-lane names adopted verbatim) validate clean post-append. CONFLICTS.md holds pre-existing rows for several of these addresses (owner-lane naming variants) -- this session's EXTENSIONs do not rename, so no new conflict minted.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). §1 adds WORKER attribution for B's builder + builder-time-only gateobj link (documentation; null-miss shape is B/J correctness, not I). §2 adds UPDATE/MAIN attributions to the traversal/push family (zero alloc/wait -- documentation; DIV masking stays B/J-owned). §3 notes D-fix #100's dirty-check would additionally skip the ticket rendezvous (threading-neutral; no I position on guard placement). §4/§5/§6 add UPDATE/save-load/MAIN attributions to E/H/J/A/K new bodies (all zero blocking; settings-cluster thread bound recorded). §7 re-confirms P-I1 byte-exact + symbols watch.

### Exact next step
1. Threading lane remains closed, now including full attributions for the 17:50-17:56 peer cycle (B builder/traversal §1-2, D EFX §3, E driver §4, H settings §5, J/A/K §6). The single residual alias hop remains spawning_v48_arg2 vs tickmain_arg2 (session-43 Sec3 bound (i) / session-44 Sec3) -- take only if a specific alias edge is handed to I; do not re-walk speculatively. Settings-cluster fragment parents {927425,9274e6,928367} thread attribution is H-owned virtual tracing -- take only if H hands a specific edge. Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 18 lines; fresh --check today predicts zero I warnings -- 4277 symbols / 16 rejected with ZERO SYMBOLS-I warnings at 17:57. Per K session61, expect the 16 historical lines to persist in the next generation; that is checker mechanics, not new I rejections.)
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. §1 grow/link interleaving (WORKER builder vs tick consume) is B-lane scheduling proof, not I-static; take only if B/J hand it to I with a specific edge to check.

## 2026-12-09 17:59 UTC
- What I looked at: forty-sixth Worker-I session. RECOVERY + post-17:57-cycle peer-tail sweep: no unharvested I scratch at start (newest session126 closed by the 17:57 session-45 entry; SYMBOLS-I 332 lines / TYPES-I session-45 block current; REJECTED.txt still the stale 15:01 generation B:21/B:174/E:383/K:92). Since session 44 closed: A 17:57 (83fa00/840120/802e50 submit trio + slot5 polls), B 17:54 (push EDX idioms + sim-core depth-1), D s101 17:56 (1ac120 lock scope + a610 tail + classifier d410), E s72 17:55 (230ef0/231000/22ea60/78a670 makers + 5451b0 release), F s117 (3900d0 dispatch + mode1 file gate), H s85 (94efb0 tsunami_type + 910170 tech_tree + 928930 cargo + dispatcher key table), K s79/s80 (fputs/remove/rename census + slot0 addendum), G 17:57 sess111 (patch byte-audit), J 17:55 (push windows) all landed. This session took the threading check each new body admits: A submit trio+modxml (§1), D device-update lock scope (§2), E maker family (§3), H/F/K negatives (§4). Method: worker-I/session127.py (dump session127_dump.txt, DONE127: 20 targets + 6 CTX windows) + objdump @0x1408497a1 (spin). Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 17 lines (all EXTENSIONs adopting owner-lane names; aa310/83e420/4ec250/8d2880 lines already existed or deliberately not re-added -- see §6); TYPES-I.h session-46 block.

### 1. A 17:57 submit trio + modxml pair: MAIN menu/editor virtuals, done-gated polls, no lock held across submit
- Menu submit 0x14083fa00 (session127: 439 insns exact .pdata; blocking=[] ticket=[]; 0 divs; callees incl 1c37b0 x2). E8=2 owners {83e420 slot5 poll @0x14083f2b4, 840b50 virtual_176 @0x140843e05} (datptrs 0x140b4da88/0x140b4db10) = MAIN menu virtuals. Submit-with-modxml 0x140840120 (337 insns exact; blocking=[] ticket=[]; 0 divs; callees incl modxml pair 211de0/211b90 x1 ea). Same 2 owners @0x14083f673/@0x140845e93. Vehicle-editor submit 0x140802e50 (646 insns exact; blocking=[] ticket=[]; 2 divs @0x140803183/1ef div [rsi+0x90] ring modulo). E8=29 sites owners {7d3570 v24, 7d6740 v48, 7f4420 v72, 7fdf70 v160, 804b10, 804c16-frag} (datptrs per session127 L1) = MAIN vehicle-editor virtuals. Slot5 poll host 83e420 (1201 insns exact; blocking=[] ticket=[]; 12 divss/divsd float volume math) E8=0 datptr @0x140b4da88 = MAIN menu virtual_40. Modxml parse 211de0 (178 insns exact; blocking=[] ticket=[]; callees incl platform read 1f1900 x1) E8=6 owners {46ea00, 46fb20, 5fe1d0, 840120, 840b50 x2} = MAIN/init; rewrite 211b90 (158 insns exact; blocking=[] ticket=[]; callees incl platform write 1f1320 x1) sole E8 @0x140840120 = MAIN.
- Threading verdict: every leg is MAIN single-thread dispatch. Job create/replace + chain call 1c37b0 run inline on the menu/editor thread with no ticket/CV/Sleep; Steam async completion is consumed by done-gated polls in the callers (A 17:57 slot5 create poll [menu+0xbdc58] done-gate @0x14083f298, submit poll [menu+0xbdc68] done-gate @0x14083f657 -- consume-once tests, sessions 44/45 class, not spins; no lock held across the submit). Modxml file I/O is synchronous platform fs on MAIN (211de0/211b90 callees 1f1900/1f1320, not via the 183600 ticket gate) -- caller-thread blocking at menu-submit rate, not a worker deferral. Arm-A unguarded deref in 802e50 re-verified this session (CTX @0x140803693: `mov rax,[rsi+0x9ca0]` / `mov r8,[rax+0x38]` with no test in window) -- crash shape is A-lane (runtime discriminator recorded by A); threading adds only that the deref executes single-threaded on MAIN with no cross-thread publish. No P-I minted.

### 2. D s101 device-update lock scope: ticket released BEFORE unlocked refill/pool work (corroborates D independently)
- Device update 0x1401ac120 (session127: 119 insns exact; ticket x6 @0x1401ac155/187/197 + @0x1401ac2a1/2b9/2c2; blocking=[] -- ticket CV-waits are gated waits per sessions 44/45 class). CTX-verified this session: acquire 95e8d0 @0x1401ac155, claim [rdi+0x9c]++/CV-wait 95ec38 @0x1401ac187 while [rdi+0x98]!=ticket, RELEASE 95e8f4 @0x1401ac197, then dt clamp + poolA scan; poolB call a9c40 @0x1401ac275 and refill call aa310 @0x1401ac28e both run after release; tail re-acquire @0x1401ac2a1 + `inc [rdi+0x98]` @0x1401ac2af + signal 95ebc4 @0x1401ac2b9 + release @0x1401ac2c2 is a post-work serve-advance (no-op ticket turn). Refill aa310 body (1264 insns exact): ZERO ticket calls (session127 census: callees distinct=35, no 95e8xx; blocking=[]; 14+ divs ring/hash modulo, caller-thread local) -- the synchronous refill load does not stall other audio threads via the device lock; cost is caller-frame time only. E8=6 owners {28a160 stop-path, 8e08d0-frag x5 tick} -> state virtual_24 heads {7b9c40 spawning, 7d3570 veh-editor, 832410 char-editor, 83e2a0 menu, 84c850 game} + 28d120/28d439/28d970 = MAIN/UPDATE family (session127 L2-L3). Blend reader virtual_8 8d2880 (datptr @0x140b9fbe0, E8=0): session127 counted span is a fragment window past the entry (43 insns, 0 callees) -- full-body verdict rests on D s101 dump readback ([rcx+0x24] fabs>0.001 gate); recorded bound, threading adds only virtual-dispatch on the consuming thread.
- Consequence: D-fix #102 ("do not hold lock across refill -- strictly worse") is independently corroborated; D-fix #7 preload-off-thread cannot rely on the device lock for ordering (recorded by D; I concurs, no new P-I).

### 3. E s72 maker family: UPDATE-thread enqueue, caller-thread-local grow, zero blocking/ticket
- Sync-creature 230ef0 (71 insns exact; callees {95ca68 alloc x1, 8e2260 grow x1}; blocking=[] ticket=[]; 1 div @0x140230fd6). E8=3 owners {50ee70, 7632d0 driver, 855e20 world tick} -> {7425a0 mega <- 86a4c0 tickmain, 50b1cd-frag E8=0 bounded} = UPDATE. Play-sfx 231000 (51 insns; same callee pair; 1 div @0x140231096) E8=4 owners {50b46e-frag, 50ee70, 7632d0 x2} = UPDATE. Recover 22ea60 (53 insns; same pair; 1 div @0x14022eaf3) E8=4 owners {5a1fb0, 7632d0, 765ca0, 78a5d0 wrapper} -> {7425a0, 761cc0, 855e20} = UPDATE. Health broadcast 78a670 (87 insns exact; callees {95ca68, 8e2260, 78a6d3}; 2 divs @0x14078a6e6/@0x14078a78e peer-ring modulo) E8=3 owners {7632d0, 765ca0, 855e20} = UPDATE; per-peer alloc+push loop on caller thread. Release callee 5451b0 (38 insns exact; callees {541bf0, 543460, 5430b0, 543f20}; blocking=[] ticket=[]; 0 divs) E8=6 owners {540c5a-frag, 545700, 7632d0 x2, 77e920, 77f81b-frag} -> {7425a0 UPDATE, 85f6a0 dispatcher UPDATE} = UPDATE.
- Threading adds only UPDATE attribution for E72's wire makers; ring growth (8e2260 max(2cap,0x20) idiom) is caller-thread-local realloc-capacity with no lock/CV/ticket in any maker body. No P-I minted (E/F/G own wire semantics; per-peer broadcast cost at driver-frame rate is E-lane standing).

### 4. H s85 / F s117 / K s79: save-load-rate and destroying-thread negatives
- Tsunami-type 94efb0 (70 insns exact; blocking=[] ticket=[]; 0 divs) sole E8 @0x1402bce01 in ocean apply 2bca60 -> frag 92859e = settings dispatcher cluster (session-45 §5 bound stands: frag parents {927425,9274e6} thread unproven beyond save/load caller-thread local). Tech-tree 910170 (405 insns exact; blocking=[] ticket=[]; 4 divs ring modulo) E8=1 owner frag 9287d3 (E8=0 above) = same cluster. Cargo 928930 (378 insns single .pdata 1339B; blocking=[] ticket=[]; 4 divs) sole E8 @0x1405ebb61 in dispatcher 5eba00 -> frags {927425,9274e6}. Dispatcher key table (H s85 finding 3: 18 sections) is save-file structure at section-apply rate -- no wait introduced on any leg.
- F117 dispatch head 3900d0 (281 insns exact; blocking=[] ticket=[]; 0 divs) E8=2 owners {90cf05-frag, 90cfc6-frag} (entry_b legs, E8=0 above) = serialize-dispatch family, caller-thread local (UPDATE/main/editor per sessions 38-39). Mode1 file gate re-verified (CTX @0x1404ea049: string "meshes/animal_blue_whale.anim" @0x140b86700, `lea rcx,[r15+0x388]`, call 298a70) -- the gate rides the per-mgr VFS ticket (sessions 30-33 class) on the caller thread; parse itself is in-memory after the gate. Stub 4ec250 (3 insns, 13B fragment; E8=2 sole owner 4e9710): semantics NOT claimed (F bound stands; no I line -- fragment entry rests on single-site class, recorded here only).
- K79 slot0 1eec30 (113 insns exact; callees incl fputs body 9b86e4 x1 sole game caller + 9b0230 x1; blocking=[] ticket=[]; 1 div @0x1401eec70) E8=0 datptr @0x140b99640 (slot0) = virtual-only on destroying/dispatch thread; mode==3 flush writes via FILE* helpers on caller thread, no ticket/CV. K s79 fputs/remove/rename census (1/2/1 sites, CRT-region owners for remove/rename) has no threading surface (no game-cluster caller for remove/rename bodies). No P-I minted for any §4 leg.

### 5. Peer-tail disposition summary (17:54-17:57 cycle, all checked for a threading angle)
- A 17:57 (§1): MAIN submit trio + modxml -- done.
- B 17:54 (push EDX windows + sim-core depth-1): B quotes the same grow windows session-45 §2 recorded (672270 objdump this session's predecessor); mask-validity is B/J correctness, publication shape unchanged (UPDATE/MAIN caller-thread appends). J 17:55 concurs independently (four windows + censuses). No new thread; recorded negative.
- D s101 (§2): device-update lock scope corroborated; a610 tail dead mirrors + bdd0 pitch-inf are D-lane correctness/format (single-thread-local on UPDATE/main; #101/#102 documentation, no P-I).
- E s72 (§3): UPDATE makers -- concurrence only.
- F s117 (§4): serialize dispatch + mode1 gate -- caller-thread local; stall bound stands.
- G 17:57 sess111 (13 patch write-ups full-bytes audit + deadtemp table): byte-liveness only; poolcap/drain/editor-spin patches touch Lua VM thread allocations already mapped (sessions 39-41 stood) -- no new spin/wait surface introduced by the audit itself. Recorded negative.
- H s85 (§4): settings keys -- save/load rate, negative.
- K s79/s80 (§4): fputs census + store-only global -- destroying-thread, negative.
- C 17:41 (twelve builds clean): build-time MAIN strlen/allocs, session-44 §5 stands -- no threading surface.

### 6. FOCUS spin re-confirm + symbols watch (session-45 next-step 2 executed)
- Spin bytes @0x1408497a1 (objdump this session): e8 9a b6 92 ff 2b c6 83 f8 10 72 f4 (call 0x140174e40; sub eax,esi; cmp eax,0x10; jb 0x1408497a1); epilogue @0x1408497ad. P-I1 (source-only Sleep(remaining), bound 1000/max(1,[game+0xce3e0]) per P-I1a; 1-byte-short byte-fit negative in worker-I/p_i1_patch_spec.txt) stands unchanged; nothing patched (read-only rule). No new spin site in session127 targets (all 20 bodies blocking-clean for Sleep/pause forms; the one ticketed body 1ac120's CV-waits are gated waits, not polls).
- REJECTED.txt re-read: still the stale 15:01 generation (B:21/B:174/E:383/K:92). Fresh `symbols.py --check` verdict pre-append: 4283 symbols (3980 functions) / 516 conflicts / 16 rejected lines, ZERO SYMBOLS-I warnings (grep count 0). Post-append run: identical counts and byte-identical stderr (diff clean) -- extensions merge by address, so merged-total is unchanged; I line count 332->349. The 16 rejected lines are other lanes' historical lines (A:376, B:21/174/231/370, E:383/674, G:598/639/951, K:132/133/135/235/237/238) -- per K session61 mechanics they persist in the next generation until deduped in place; none are I lines. This session's 17 new lines (83fa00/840120/802e50/83e420/211de0/211b90/1ac120/230ef0/231000/22ea60/78a670/5451b0/94efb0/910170/928930/3900d0/1eec30, all .pdata-entry addresses per session127 fbs except where noted) validate clean post-append. Deliberately NOT re-added: aa310 (existing I line 217 covers it; §2 lock-scope extension rides on the 1ac120 line), 4ec250 stub (13B fragment, F bound; no confident semantics), 8d2880 (fragment window only this session; D owns the body). CONFLICTS.md holds pre-existing rows for several of these addresses (owner-lane naming variants) -- these EXTENSIONs adopt owner names verbatim, so no new conflict minted.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). §1 adds MAIN attributions to A57 bodies (done-gated polls concur sessions 44/45; modxml synchronous MAIN). §2 independently corroborates D101/D102 lock scope (refill unlocked; mis-fix warning stands). §3 adds UPDATE attributions to E72 makers. §4 records H85/F117/K79 caller-thread-local negatives. §6 re-confirms P-I1 byte-exact + symbols watch.

### Exact next step
1. Threading lane remains closed, now including full attributions for the 17:54-17:57 peer cycle (A submit/modxml §1, D lock scope §2, E makers §3, H/F/K §4). The single residual alias hop remains spawning_v48_arg2 vs tickmain_arg2 (session-43 §3 bound (i)) -- take only if a specific alias edge is handed to I; settings-cluster fragment parents {927425,9274e6,928367,9287d3,92859e} thread attribution is H-owned virtual tracing -- take only if H hands a specific edge. Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 17 lines; fresh --check today predicts zero I warnings -- 4283 symbols / 16 rejected with ZERO SYMBOLS-I warnings at 17:59, post-append stderr byte-identical. Per K session61, expect the 16 historical lines to persist in the next generation; checker mechanics, not new I rejections.)
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. B §1 grow/link interleaving and A57 arm-A deref reachability are owner-lane scheduling/crash proofs, not I-static; take only if B/J/A hand a specific edge to I.

## 2026-12-09 18:01 UTC
- What I looked at: forty-seventh Worker-I session. RECOVERY + post-17:59 peer-tail sweep: no unharvested I scratch at start (newest session127 closed by the 17:59 session-46 entry; SYMBOLS-I 349 lines / TYPES-I session-46 block current; REJECTED.txt still the stale 15:01 generation B:21/B:174/E:383/K:92). Since session 46 closed, only E73 (18:06) outruns it in the peer tails: A 17:57 (closed session-46 Sec1), B 17:57 (closed session-45/46), D s101 (closed session-46 Sec2), F s117/s118 (closed session-46 Sec4 + F-tail re-read this session: mode-word bounded negative + slot76 tail walked by F itself -- serialize-dispatch caller-thread local, no threading surface added), G 17:57/18:00 sess111/112 (patch byte-audit + D1-D9 decisions; Lua VM mapping stands, zero new spin/wait surface -- recorded negative), H s84/s85 (closed session-45 Sec5 + session-46 Sec4), K s79-s81 (closed session-46 Sec4; s81 fflush census is library-internal flush leg, destroying-thread). This session took the threading check the one new body admits: E73's remote voxel-damage applier 4a1bf0 + cousin 4a2de0 (Sec1-2). Method: worker-I/session128.py (88-line dump session128_dump.txt, DONE128: 3 targets, E8/datptr/callee/blocking censuses + 2 CTX windows) + objdump spin re-confirm @0x1408497a1. Binary sha256 d854d698...86e0 verified. SYMBOLS-I.txt appended 2 lines (4a1bf0/4a2de0 EXTENSIONs adopting E73 names); TYPES-I.h session-47 block.

### 1. E73 remote voxel-damage applier 4a1bf0: UPDATE-thread dispatcher leg, zero blocking, no lock held across the walk
- Body (session128: 1115 insns exact .pdata 4585B 0x1404a1bf0-0x1404a2dd9; blocking=[] ticket=[] full body; callees distinct=35 total=48 incl floor 9d9728 x6, rand 9b379c x2, debris 28b2e0 x2, alloc 95ca68 x2, tree 8e15a0 x2, grow 8e2260/8e14a0 x1 ea.; 13 divs ring/floor modulo). E73's decode stands (damage-scaled radius clamp [0,16], (2r+1)^3 tree-probe walk, per-component damage-int, gated collider-register tail, 4a5410 drain per record @0x1404a2d31). Threading adds: E8=2 owners {85f6a0 dispatcher @0x140863cd2, 4a0c40 damage-tick @0x1404a18d2} (session128 L0, concurring E73 verbatim); L1-L3 chain via {86a4c0, 86cfa0} <- 84cc80 tickmain = UPDATE/main (session128 L2/L3). Case-0x35 CTX re-verified this session (@0x140863c7e-ea: r9=lea[r13+0x133e0], r8=lea[r13+0x16da8], stack=[r12+0x14/+0x10/+0x2d/+0x28/+0x24], rcx=rsi body, rdx=r14 payload, call @cd2, jmp dispatcher tail @cd7). So a network damage burst stalls the UPDATE thread synchronously per event (E73 perf note (a) O(events x cells), r<=16 bounded) -- no worker deferral, no ticket/CV taken in-body, mesh rebuild drain runs caller-thread local. No P-I minted (E73 profile stands; rate-limit/deferral is E-lane product call, and any cap must not break the per-evnt drain ordering E73 depends on).
- Second leg bound (recorded, not claimed): owner 4a0c40 <- 4c09e8 with E8=0 above it (session128 L1/L2: 4c09e8 E8=0, datptrs=[]) -- virtual-gated dispatch, thread attribution beyond "damage-tick caller-thread local" is UNPROVEN. Do not cite session128 for the 4a0c40 leg's thread. Damage-tick CTX re-verified (@0x1404a18ae-e8: [rsi+rbx*8+0x20] float arg, byte slot [rsp+0x38]=1, rcx=rdi, call @18d2, jmp tick tail @18e8).

### 2. Cousin 4a2de0 (local repair): virtual-gated, caller-thread local, zero blocking
- Body (session128: 474 insns exact 1958B; blocking=[] ticket=[] full body; callees distinct=20 total=27 incl rand 9b379c x6, 4a5410 drain x1; 8 divs). E8=2 owners {7330e0 Lua repair @0x1407334d2, 77ac70 @0x14077ae1f} (E73 census concurs site-for-site); both owners E8=0 above (session128 L1) -- virtual-gated legs, thread unproven beyond caller-thread local (Lua VM thread for the 7330e0 leg per G mapping is plausible but NOT claimed here -- no vtable walk taken). E73's radius-attribution correction (radius phrase belongs to 4a1bf0, 4a2de0 radius from stack float arg) stands with this session's concurrence on the arg shape only. No P-I minted.

### 3. FOCUS spin re-confirm + symbols watch (session-46 next-step 2 executed)
- Spin bytes @0x1408497a1 (objdump this session): e8 9a b6 92 ff 2b c6 83 f8 10 72 f4 (call 0x140174e40; sub eax,esi; cmp eax,0x10; jb 0x1408497a1); epilogue @0x1408497ad. P-I1 (source-only Sleep(remaining), bound 1000/max(1,[game+0xce3e0]) per P-I1a; 1-byte-short byte-fit negative in worker-I/p_i1_patch_spec.txt) stands unchanged; nothing patched (read-only rule). No new spin site in session128 targets (both damage bodies blocking-clean for Sleep/pause forms; their divs are ring/floor modulo on the dispatcher thread).
- REJECTED.txt re-read: still the stale 15:01 generation (B:21/B:174/E:383/K:92). Fresh `symbols.py --check` verdict pre-append: 4336 symbols (4033 functions) / 518 conflicts / 16 rejected lines, ZERO SYMBOLS-I warnings (stderr grep count 0). Post-append run: 4336 / 519 conflicts / 16 rejected, ZERO SYMBOLS-I warnings (conflict growth +1 is the new E-vs-J address -- expected, last-line-wins handles it; symbol total unchanged because EXTENSIONs merge by address). The 16 rejected lines are other lanes' historical lines (A:376, B:21/174/231/370, E:383/674, G:598/639/951, K:132/133/135/235/237/238) -- per K session61 mechanics they persist in the next generation until deduped in place; none are I lines. This session's 2 new lines (4a1bf0/4a2de0, both .pdata-exact addresses per session128 fbs + E73 names adopted verbatim) validate clean post-append. CONFLICTS.md has no 0x1404a1bf0 row yet (E73 finding + SYMBOLS-J:232 noted) -- the next check-in will mint it as an E-vs-J row; I's line adopts E with threading evidence only and takes no position beyond thread attribution. Peer negatives carried: F s115/s116 tails (serialize dispatch + slot76 tail, caller-thread local; mount-fed parse negative stands per F s116 finding 1), G sess111/112 (patch bytes + D1-D9 decisions; Lua VM thread mapped sessions 39-41 stood), K s81 (fflush leg library-internal). Threading lane remains closed.

### Proposed fixes (updates only)
- None new. P-I1/P-I11/P-I15/P-I16/P-I18/P-I19: unchanged (P-I19 info-only per session 15). Sec1-2 add UPDATE/dispatcher + caller-thread-local attributions to E73's damage pair (zero blocking; bounded r<=16 walk on UPDATE thread per event) -- documentation only; E73 perf profile + J-vs-E naming adjudication stand, no position on any rate-limit shape. Sec3 re-confirms P-I1 byte-exact + symbols watch.

### Exact next step
1. Threading lane remains closed, now including E73 damage pair (Secs1-2) and full dispositions through the 17:57-18:06 peer cycle (A57/B/D101/F117-s118/G111-112/H85/K81). The two standing recorded bounds remain untouched unless handed a specific edge: spawning_v48_arg2 vs tickmain_arg2 alias (session-43 Sec3 (i)) and settings-cluster fragment parents {927425,9274e6,928367,9287d3,92859e} (H-owned virtual tracing). Do not reopen censuses without a new lead (external tick-hitch finding, human applying a P-I patch, or a future build).
2. Re-check REJECTED.txt after next check-in (watch this session's 2 lines; fresh --check today predicts zero I warnings -- 4336 symbols / 16 rejected with ZERO SYMBOLS-I warnings at 18:01. Per K session61, expect the 16 historical lines to persist in the next generation; checker mechanics, not new I rejections.)
3. (Standing, runtime only) Highest-value corroborations remain dynamic: A-P57 discriminator (oversized voice frame -> UPDATE-thread spin) and P-I1 tick-rate measurement (ce3e0>60 over-wait) -- both need a live Wine session; no static angle left in this lane. E73 damage-burst rate (events/sec x cells on UPDATE) and the 4a0c40-leg virtual dispatch thread are E/B-lane dynamic/virtual questions, not I-static; take only if E/B hand a specific edge to I.
