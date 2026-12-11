// Worker I recovered layouts (offsets observed in disassembly; sizes are minimums).
// Prefix i_ = worker-I area, to avoid collisions with base types.

// Sync block used by c_application_state_game::update_thread_task (0x1408496c0),
// where rbx = this + 0xa0. Same +0x10-lock/+0x50-CV arrangement is assumed by
// thread_task_queue_push waiters; verify before relying on CV offset elsewhere.
typedef struct i_mutex_cv_block {
    // +0x00 mutex (STL-style): owner tid at +0x48, recursion count at +0x4c,
    //                 ops-table ptr at +0x08 (unlock fn at ops+0x18). Lock 0x14095e8d0, unlock 0x14095e8f4.
    uint8_t _mutex[0x50];       // +0x00 .. +0x4f (observed fields within)
    // +0x50 condition variable: wait 0x14095ec38 (rcx=cv, rdx=mutex), signal 0x14095ebc4 (rcx=cv)
    uint8_t _cv[0x48];          // +0x50 .. +0x97 (size inferred from next field)
    uint32_t _gen_notified;     // +0x98 incremented under lock, then CV signalled (0x140849780)
    uint32_t _gen_snapshot;     // +0x9c waiter copies/notifies pattern: mov edi,[rbx+0x9c]; inc; store (0x14084970b)
} i_mutex_cv_block;

// Ring-buffer task queue passed as rcx to thread_task_queue_push (0x14017d580).
typedef struct i_thread_task_queue {
    uint8_t _pad0[0x18];
    void **ring_buf;            // +0x18 array of task pointers (grown by 0x1408e2260)
    uint32_t ring_cap;          // +0x20
    uint32_t ring_head;         // +0x24 (next write slot = (head + count) % cap, computed at push)
    uint32_t ring_count;        // +0x28
    uint8_t _pad2c[0xc];        // +0x2c .. +0x37
    // +0x38 mutex (locked at push via 0x14095e8d0 on queue+0x38); CV signalled at +0x90
    // via 0x14095ebc4 after enqueue. (mutex+0x50 == condvar+0x88-ish gap unverified; +0x90
    // is the exact address passed to the wake call at 0x14017d631.)
    uint8_t _sync[0x68];        // +0x38 .. +0x9f (contains mutex at +0x38 and CV at +0x90)
} i_thread_task_queue;

// Flagged object tested by locked_flag_test (0x14017d0a0): lock at +0x10, flag at +8.
// Also the object at [this+0xce190]+0x4e0 in 0x14084c850's Sleep(1) poll.
typedef struct i_locked_flag_obj {
    uint64_t _pad0;             // +0x00
    int32_t flag;               // +0x08 tested under lock at +0x10
    // +0x10 mutex (same STL-style block as above, passed to 0x14095e8d0/0x14095e8f4)
    uint8_t _mutex[0x50];       // +0x10 .. +0x5f (minimum)
} i_locked_flag_obj;

// --- Session 2 (2026-12-08) corrections/additions. The structs above are kept
// for history; use these refined layouts. ---

// Custom 16-byte string used for thread names (NOT pw_msvc_string/32B):
// buf ptr +0x00, size uint32 +0x08, capacity uint32 +0x0c (reserve helper
// 0x14017ca10 compares [rcx+0xc]; queue name fields in 0x14017d220/0x14017d3c0).
typedef struct i_mm_string16 {
    char *buf;                  // +0x00
    uint32_t size;              // +0x08
    uint32_t cap;               // +0x0c
} i_mm_string16;

// mm_thread_task base object, size 0xb8 (free size in scalar-deleting dtor
// 0x14017d1c0: free(0xb8); vtable 0x140b6d360 = .?AUmm_thread_task@@).
// state +0x08: 0 = not done (push clears via 0x14017d010(task,0)), 1 = done
// (consumer 0x14017d660 @0x14017d7d9), 2 = cancelled at queue shutdown
// (0x14017d3c0 @0x14017d4c0). CV wait-complete = 0x14017d120 (CV at +0x68).
typedef struct i_mm_thread_task {
    void **vtable;              // +0x00 slot0 dtor, slot1(+8) run
    int32_t state;              // +0x08
    uint8_t _pad0c[4];
    uint8_t mutex[0x50];        // +0x10 .. +0x5f lock 0x14095e8d0/unlock 0x14095e8f4
    void **signal_vtable;       // +0x60 mm_signal vtable 0x140b10258 (.?AUmm_signal@@)
    uint8_t cv[0x48];           // +0x68 CV wait 0x14095ec38 / signal 0x14095ebc4 (min size)
    uint8_t queued;             // +0xb0 set by push 0x14017d580, cleared by consumer/shutdown
} i_mm_thread_task;

// Thread-task queue object, size 0xf0 (heap alloc size at state_transition
// site 0x1408e117a; ctor 0x14017d220, consumer 0x14017d660, shutdown 0x14017d3c0).
// Supersedes i_thread_task_queue above: std::thread member at +0x00
// (handle +0x00, tid +0x08, started byte +0x10).
typedef struct i_thread_task_queue_v2 {
    void *thread_handle;        // +0x00 std::thread
    uint32_t thread_id;         // +0x08
    uint8_t thread_started;     // +0x10
    uint8_t _pad11[7];
    void **ring_buf;            // +0x18 task ptr ring (grow/shrink 0x1408e2260)
    uint32_t ring_cap;          // +0x20
    uint32_t ring_head;         // +0x24 next pop index
    uint32_t ring_count;        // +0x28
    uint8_t _pad2c[4];
    void *current_task;         // +0x30 task being dispatched (consumer)
    uint8_t _pad38[8];
    uint8_t mutex[0x50];        // +0x38 .. +0x87 (init 0x14095e8a0 edx=2 in ctor)
    void **signal_vtable;       // +0x88 mm_signal vtable 0x140b10258
    uint8_t cv[0x48];           // +0x90 CV waited by consumer @0x14017d6f7, signalled by push
    uint8_t stop_flag;          // +0xd8 set by shutdown 0x14017d3c0 @0x14017d417
    uint8_t _padtd[7];
    i_mm_string16 name;         // +0xe0 thread name (default "unnamed_thread" 0x140b84d88)
} i_thread_task_queue_v2;       // size 0xf0

// --- Session 3 (2026-12-08) addition. ---

// mm_thread_object base object (runner 0x14017ce20, start 0x14017ccc0, stop
// 0x14017cd90, base dtor 0x14017cc60). Base ctor is inlined in derived ctors.
// Vtable slots: +0x00 init-once, +0x08 idle/run (called each loop iteration),
// +0x10 stop-exit. Base vtable 0x140b115d8 = [ret 0x14008fce0, Sleep(1) thunk
// 0x14017ce10, ret]. stop_and_join sets stop_flag under mutex but signals no CV;
// CV-waiting slot1s need a bespoke stop (ocean: scene_ocean_wave_stop_and_join).
typedef struct i_mm_thread_object {
    void **vtable;              // +0x00 slot0 init, slot1(+8) run/idle, slot2(+0x10) on-stop
    void *thread_handle;        // +0x08 std::thread member (join arg = this+8)
    uint32_t thread_id;         // +0x10 (dtor aborts if thread member started)
    uint8_t thread_started;     // +0x18 set by mm_thread_object_start
    uint8_t _pad19[7];
    uint8_t mutex[0x50];        // +0x20 stop flag guarded by this; lock 0x14095e8d0
    uint8_t stop_flag;          // +0x70 set under mutex by stop 0x14017cd90 @0x14017cde1
    uint8_t _pad71[7];
    i_mm_string16 name;         // +0x78 Windows thread name (SetThreadDescription)
} i_mm_thread_object;           // derived fields begin at +0x88

// --- Session 4 (2026-12-08) additions. ---

// Ticket gate (a.k.a. mm_signal-style sequencer) embedded at e.g.
// game+0xce240 (update thread entry), game+0xce3e8 / game+0xce4b8 (tickmain
// turns), holder+0x00 in scene-build ctx. Turn protocol: lock +0x00;
// snap=[+0x9c]; [+0x9c]=snap+1; CV-wait +0x50 (untimed, 0x14095ec38) until
// [+0x98]==snap; unlock; work; lock; [+0x98]++; signal (0x14095ebc4); unlock.
// i_mutex_cv_block above is this layout; field semantics corrected here:
//   +0x98 = target/notified counter (finished turns)
//   +0x9c = submitted counter (taken turns)
// mm_network_api derived fields (base i_mm_thread_object, vtable 0x140ba2e90).
// slot1 0x14018c650 drains ring1+ring2 under mutex@+0xb8, then global ring.
typedef struct i_mm_network_api {
    void **vtable;              // +0x00 slots [ret, 0x14018c650, 0x14018cab0]
    void *thread_handle;        // +0x08 std::thread member (+0x00 base member)
    uint32_t thread_id;         // +0x10
    uint8_t thread_started;     // +0x18
    uint8_t _pad19[7];
    uint8_t mutex20[0x50];      // +0x20 base stop mutex (stop byte +0x70)
    uint8_t stop_flag;          // +0x70
    uint8_t _pad71[7];
    i_mm_string16 name;         // +0x78 "network"
    // derived begin +0x88:
    void **ring1_buf;           // +0x88 (cap +0x90, head +0x94, count +0x98)
    uint32_t ring1_cap;         // +0x90
    uint32_t ring1_head;        // +0x94
    uint32_t ring1_count;       // +0x98 (cmp target @0x14018c6c4)
    void **ring2_buf;           // +0xa0 (cap +0xa8, head +0xac, count +0xb0)
    uint32_t ring2_cap;         // +0xa8
    uint32_t ring2_head;        // +0xac
    uint32_t ring2_count;       // +0xb0 (cmp target @0x14018c7e4)
    uint8_t mutex_b8[0x50];     // +0xb8 held across all slot1 drains (P-I11)
    void *buf_10mb;             // +0x158 approx field (0xa00000 alloc in ctor; exact off unverified here)
} i_mm_network_api;

// --- Session 5 (2026-12-08) additions ---
// c_application_state_game layout facts (threading-relevant):
//   scene (c_scene) embedded inline at game+0x120c0 (scene ctor call
//   0x1405e6940 @0x140899721 in game ctor 0x140899650); therefore
//   streaming queue = game+0xcd9c8 (=0x120c0+scene+0xbb908) and physics
//   queue = game+0x18858 (=0x120c0+scene+0x6798); scene-relative slot
//   checks: game+0x16da8 = scene+0x4ce8. Scene end (~game+0xcdab8)
//   precedes update_thread_object at game+0xce1a0 — no overlap.
//   Ticket gates: +0xce240 (cross-thread main<->update), +0xce3e8 and
//   +0xce4b8 (update-thread only; partners tickmain/0x14085f6a0 guard and
//   0x14086a4c0 respectively). Gate init in ctor @0x1408998c2/@0x140899915,
//   teardown in 0x14089b2c0 @0x14089b442/@0x14089b48e.

// --- Session 6 (2026-12-08) additions ---
// Ticket-gate RAII guard storage (8 bytes on owner's stack):
//   ctor 0x140175000(guard_storage*, sync_block*): nulls storage, locks
//   sync+0x00, ticket submit+CV-wait, unlocks, stores sync ptr in storage.
//   dtor 0x1401750a0(guard_storage*): if stored ptr: lock, inc [+0x98],
//   signal CV+0x50, unlock, null storage.
typedef struct i_ticket_gate_guard {
    void *sync_block;           // +0x00 ticket gate ptr (gate layout: mutex+0x00,
                                // CV+0x50, target+0x98, submitted+0x9c), null after dtor
} i_ticket_gate_guard;          // size 8

// World/sim ctx object passed as rcx to 7425a0 and 790850 (world+0x38 subobject;
// world = [game+0xce190]). Threading-relevant fields verified this session:
//   +0x00 scene* ([ctx] dereferenced for physics push in 7425a0)
//   +0xa58..+0xa67 four dwords copied from logic-event payload in 790850
//     @0x14079343b..0x140793468 ([r12+0x280..0x28c])
//   +0xa68 physics mode byte: !=0 async (7425a0 defers wait), ==0 sync;
//     toggled (inverted) by 790850 case @0x140793474-47e. Sole byte-write
//     site binary-wide at disp 0xa68 in a sim-ctx-shaped object (global scan;
//     other disp-0xa68 hits are vehicle-component structs).
// Game-object fields: +0xce3e0 dword tick-rate divisor value (ctor 0x3c=60;
//   tickmain edi=1000/max(1,val); published by 85f6a0 @0x14086304f under
//   ce3e8 ticket guard). World obj +0x3c43 byte flag: set=1 by 85f6a0
//   @0x14086301f, cleared by 7b6060 case @0x1407b8f0d (sil=0), read as
//   second-ce3e8-turn gate by tickmain @0x14084d235. Only 3 disp-0x3c43
//   accesses exist binary-wide.

// mm mutex lock-guard member (16 B), dtor 0x1408dc680 (session 7):
//   if owned byte set, unlocks the stored mutex block. Used as embedded
//   member in objects whose EH cleanup funclets tail-jmp to 0x1408dc680
//   (378 raw E9 sites in 0x1409e0000-0x140a97000 region, no .pdata entry).
typedef struct i_mm_mutex_lock_guard {
    void *mutex_block;          // +0x00 passed as rcx to mutex_unlock 0x14095e8f4
    uint8_t owned;              // +0x08 nonzero => dtor unlocks
} i_mm_mutex_lock_guard;        // size 16 (padded)

// VFS/fs manager object (rcx arg of write_file 0x1401f1320 et al.): its
// base (+0x00) is a ticket gate with the standard layout (mutex+0x00,
// CV+0x50, target+0x98, submitted+0x9c) — file writes acquire a ticket
// turn for the WHOLE write (submit @0x1401f137c-1391, finish inc+signal
// @0x1401f15f2-15fc), so all VFS writers across threads fully serialize.

// --- Session 8 (2026-12-09) additions/corrections ---
// Ocean wave layout CORRECTED (session 3 figures were wrapper-relative
// misread as scene-relative): wrapper subobject at scene+0x68a0 (ctor
// 0x1402bc5e0), wave thread-object at wrapper+0x7f920 (= scene+0x85dc0).
// Wrapper-relative threading fields: started byte +0xb3bb8; wave mutex
// (wave+0x20) at +0x7f940; stop byte (wave+0x70) at +0x7f990; slot1 mutex
// (wave+0x34180) at +0xb3aa0; slot1 flag (wave+0x88) at +0x7f9a8; slot1 CV
// (wave+0x341d8) at +0xb3af8; thread handle (wave+8) at +0x7f928; buffer
// field (wave+0x28170) at +0xa7a90. Start func 0x1402bd5a0(wrapper,...)
// sites: scene init 0x1405e7c81 (wrapper=scene+0x68a0), 0x1405f5d69
// (wrapper=obj+0x200), mission_editor 0x140815fc7 (wrapper=state+0x4040),
// tile_editor 0x140889bd1 (wrapper=r14+0xae0).

// c_vehicle_local_container (vtable 0x140b51298, ctor 0x140549540):
//   +0x88 vehicle_save queue (0xf0), +0x178 vehicle_tick queue (0xf0),
//   +0x268 boot mm_thread_task_set_priority task (0xb8) pushed once to
//   vehicle_tick at ctor; +0x320 string16 member touched by dtor.
//   Instances: scene+0x4990 (per scene, incl temp save scene) and
//   game+0xb67b0 (game object). Dtor 0x1405f39b0.

// FS ticket-gate object (rcx of fs_write_file 0x1401f1320 et al.): gate
// struct at +0x00 (mutex+0x00, CV+0x50, target+0x98, submitted+0x9c).
// Callers pass embedded gate as owner+8 (lea [reg+8] at most sampled
// sites) or a stored pointer (save task field below). All 12 fs ops in
// 0x1401f0220..0x1401f3c20 acquire a turn at head and hold it for the
// whole operation; reads are gated exactly like writes. Whether all
// callers DO NOT share one gate: each owner embeds its own gate (session 9
// resolved). Setter trace (CORRECTED 2026-12-09 session 9): save-task
// field +0x130 = (pusher 0x140777700 r8 arg = its r15 @0x14077772b)+8,
// stored @0x14077792d/93d; at the 0x1407425a0 site r8 = rdi = 7425a0's
// rdx arg2 (mov rdi,rdx @0x14074261e; mov r8,rdi @0x140742761) — NOT
// 7425a0 arg1/rcx; at the 0x140741cf0 site r8 = r12 @0x14074223c.
// All three 7425a0 callers (0x14086adff, 0x14086b044,
// 0x14086d3fe) pass rcx = [owner+0xce190]+0x38 as arg1, and sampled fs callers
// pass lea [reg+8] where reg is their own object. Gate is therefore
// per-owner: serialization is between ops on the SAME owner only, not a
// process-wide VFS lock. P-I15 severity narrows to same-owner cross-thread
// reads (e.g. update-thread 0x140790850 vs main-thread ops).
// Save task (c_game_save_thread_task, 0x170): field +0x130 = fs gate ptr
// used by every fs call in slot1 0x1405f4c50 (9 disp-0x130 sites; rsi
// loaded from [r14+0x130] @0x1405f4efe, r14=task this).
typedef struct i_fs_ticket_gate {
    uint8_t mutex[0x50];        // +0x00 mm_mutex block (lock 0x14095e8d0)
    uint8_t cv[0x48];           // +0x50 condition variable (wait 0x14095ec38)
    uint32_t target;            // +0x98 finished-turn counter (inc on release)
    uint32_t submitted;         // +0x9c taken-turn counter
} i_fs_ticket_gate;             // size 0xa0

// ERRATA (Worker I, 2026-12-09 session 9; supersedes the "+0x130 = first arg of
// 0x1407425a0) +8" setter trace above): save-task gate owner is 7425a0 ARG2 (rdx),
// not arg1. Chain: 777700 r15=r8 @0x14077772b, [task+0x130]=lea [r15+8]
// @0x14077793d; caller 7425a0 passes r8=rdi @0x140742761 with rdi=rdx @0x140742621.
// The owner object is tickmain 0x14084cc80's arg2 (rdx, saved rsi @0x14084ccac):
// steppers 86a4c0 ([rbp-0x68]=rdx @0x14086a519 -> rsi=[rbp-0x68] @0x14086aa98) and
// 86cfa0 (r15=rdx @0x14086cfbf; [rsp+0xb8] reload of arg2 home @0x14086d335) pass it
// as 790850 arg3 (r8; 790850 r14=r8 @0x1407908be, fs_read lea [r14+8] @0x140791839)
// and as 7425a0 arg2 (copy_tree lea [r13+8], r13=[rbp-8]=rdx @0x1407430a2/a6).
// So update-thread ops and streaming save ops DO serialize on this one gate
// (sim-owner+8). scene+8 is NOT a gate (scene ctor: vt+0, dword 4 at +8
// @0x1405e6963/6966).

// SESSION 2026-12-09 (worker-I session 40-42) additions:
// Tickmain arg2 identity: slot1 0x1408496c0 loads rdx=[this+0x90] @849751,
// rcx=[this+0x88] @849758, r8=[this+0x98] @849743 (this=update_thread embed
// at game+0xce1a0; absolute game+0xce228/230/238). Setters are in
// c_application_state_game::virtual_16 0x14084b0d0: [game+0xce228]=this(game)
// @84b143, [game+0xce230]=rbx(rdx arg2) @84b14a, [game+0xce238]=r13(r8 arg3)
// @84b151; game ctor 899650 zeroes all three @8997b1/b8/bf.
// Arg2 is mm_platform_api/mm_platform_base-compatible: platform ctor
// 0x1401bc440 (sole caller WinMain-init 0x14089c3d0 @89c3e7) inits a ticket
// gate at this+8 (rbx=this+8 @1bc45b, mutex_init @1bc473, CV_init rbx+0x50
// @1bc47d, [rbx+0x98]=0 @1bc485) and a profiler subobject at this+0x1a0
// (zero +0/+8/+10/+18/+20 @1bc4e9-f7, mutex_init at +0x28 @1bc50b) matching
// tickmain/steppers' lea [arg2+0x1a0] -> 1acca0/1acee0 (mutex sub+0x28,
// ring ptr sub+0x18, count sub+0x20, entry stride 0x58). Final vtable store
// in ctor is mm_platform_api 0x140b59148 @1bc590 (base vt 0x140b87988 first).
// Platform ctor also calls subobject ctor 0x1401bbdd0 with rcx=lea
// [this+0x2c8] @1bc539, which inits a SECOND ticket gate at subobject+0x580
// (=platform+0x848): mutex_init @1bbf35, CV_init +0x50 @1bbf3f, [gate+0x98]=0
// @1bbf45. No sampled fs caller uses the +0x848 gate (all sampled use +8).
// Other fs gate owners traced this session: vehicle-load 5d8960/5ddc50 gate
// at game+0x18440 (stepper 86a4c0 passes arg5=lea [r15+0x18438] with
// r15=[rbp-0x70]=stepper rcx=game @86b1f6/@86b26d; 5ddc50 copies its arg2
// (also that lea, via 5d8960 r15 reloads [rbp+0xa8] @5d8e68/9031/9111) to
// [rbp+0xa8] @5ddcce, then lea [that+8]); autosave 80e700 gate=arg2+8
// (r13=rdx @80e724, lea [r13+8] @80e930; callers in vehicle_editor pass
// rdx=r13 / [rbp-0x50]); menu 840b50 has per-case gates incl.
// [rbp-0x38]=lea [r14+8] @844f4c (r14=rdx arg2 @840b8a) feeding r13 @8453ae,
// and lea r12,[rbx+8] @842d08 feeding 1f3a80/1f1ce0 in another case;
// pseudo-tile loader 566ac0 uses its arg2 VERBATIM as gate (r15=rdx
// @566af3, rcx=r15 @566dea), i.e. factory/enqueue arg2 is already a gate
// pointer (orchestrator 5797b0 arg2 r10=rdx @5797d2 forwarded to
// 573e60/575680), unlike the owner+8 form above.
// ERRATA (2026-12-09 session43-49): the VERBATIM claim above is WRONG.
// Loader 566ac0 has exactly two r15 defs before the fs_read site:
// mov r15,rdx @566af3 and add r15,8 @566d4a, so the fs gate is arg2+8
// there too (owner+8 form). Factory 571f30 stores arg2 verbatim into
// [task+0xb8] (rbx=rdx @571f4b, store @571faf, no add). Enqueue arg2
// provenance is closed: orchestrator 5797b0 B-path (575680) loads
// rdx=[rsp+0x128] (rdx home) @579cbe; A-path (573e60) uses r10=rdx
// @5797d2 / reload @57999d, entered only via jne @5799ec before the
// ring-loop r10 clobbers @579a56/@579b26. 5891f0 forwards rdx via
// r14 (@58922d -> @589324). Pseudo gate = tickmain_arg2+8 on the
// 86a4c0 path ([rbp-0x68]=rdx @86a519) and the 5ebd20 path
// ([rbp+8]=r8 @5ebd97; sole caller 7425a0 r8=[rbp-8]=its arg2
// @7462bd/@742621); spawning virtual_48 chunk path uses its arg2
// ([rsp+0x178]=rdx home, fallthrough from @7b9d28).

// SESSION 2026-12-09 (worker-I sessions 50-53): state manager layout.
// App object = WinMain-embedded struct (lea [rbp-0x40] in 0x14089bf90;
// platform-shaped: gate at +8, profiler subobject at +0x1a0 per ctor
// 0x1401bc440 whose sole caller is WinMain-init 0x14089c3d0 @0x14089c3e7).
// Manager subobject at app+0x13d0, vtable 0x140b18980 (18 slots 0..17;
// datptr of slot17 factory 0x1408978c0 at 0x140b18a08; slot15 create B
// 0x140897290, slot16 create A 0x1408974f0, slot17 factory-by-type).
// Manager fields (8e08d0 rsi / 897330 rdi): +0x10 factory type id
// (read @0x1408e110f, zeroed @0x1408e1120 after read), +0x5010/+0x9150
// subobjects, +0x9a20 state A ptr (0xb20 class, ctor 0x140897570,
// final vt 0x140b6c900), +0x9a28 factory-created state ptr (game =
// type3 0xce7c0 ctor 0x140899650), +0x9a30 state B ptr (0xa80 class,
// final vt 0x140b15180 slots [898030,27d580,27d600,ret,ret,27dfd0]),
// +0x9a38 state_transition queue ptr, +0x9a40 transition task ptr
// (0xd0, vt 0x140afd820, fields +0xb8=app +0xc0=mgr+8 +0xc8=A),
// +0x9a48 destroy task ptr (0xd0, vt 0x140b1e920 thread_task_state_
// destroy slot1 0x1408ee9a0, fields +0xb8=app +0xc0=mgr+8 +0xc8=[9a28]),
// +0x9a50 mode enum 0..4, +0x9a54 deadline timer.
// CORRECTION to earlier elimination (session12 sec.4): tickmain arg3 is
// NOT proven = game+0xce0f8. A/B slot2 (virtual_16 analog) receive
// (rdx=app, r8=mgr+8) directly @0x140897497/0x1408974bf; game's own
// virtual_16 dispatch site is still unpinned (transition-task slot1
// prime suspect; task fields store exactly app/mgr+8). The session12
// producer-queue elimination (arg3+0x5c0 == game+0xce6b8) therefore
// rests on an unverified rsi-survival assumption in 0x140790850.

/* --- appended session 14 (threading): c_application (state manager) substate layout --- */
/* Recovered from state_manager_tick 0x1408e08d0 and recreate flow 0x14089cdd0. */
/* mgr = c_application* (RTTI class name at TD+0x10 = c_application). */
/* Offsets relative to mgr base: */
/*   +0x9a20 : c_application_state_splash_screen* A (persistent substate) */
/*   +0x9a28 : current game/state object* (factory slot17 type3, ctor 0x140899650, */
/*              size 0xce7c0); game enter (virtual_16 0x14084b0d0) runs on the */
/*              state_transition consumer thread via thread_task_state_create */
/*              (vtable 0x140b1e920) */
/*   +0x9a30 : c_application_transition* B (persistent substate) */
/*   +0x9a38 : thread_task_queue* state_transition queue (0xf0, recreated per */
/*              transition @0x1408e1193; consumer thread named "state_transition") */
/*   +0x9a40 : thread_task_state_destroy* (destroy task for previous state) */
/*   +0x9a48 : thread_task_state_create* (create/enter task for new state) */
/*   +0x9a50 : mode dword (0..4) driving state_manager_tick switch */
/*   +0x9a54 : deadline counter, incremented by 0x10 per dispatch loop iter */
/* Recreate flow (0x14089cdd0): deletes old A/B/game via slot0 (edx=1), then */
/* installs new ones and calls B slot3 (no-op for c_application_transition) with */
/* (B, app, mgr+8) @0x14089ce1c. */
/* Game enter (virtual_16 0x14084b0d0) runs on the state_transition consumer */
/* thread via thread_task_state_create slot1; it stores tickmain args at */
/* game+0xce228 (game), +0xce230 (app), +0xce238 (mgr+8) and starts the */
/* update thread (mm_thread_object at game+0xce1a0). */

/* --- session 16 (threading): state-transition task forwarder + A/B persistent objects --- */
/* thread_task_state_create vt 0x140b1e920: slot0@0x1408f2280 wait-not-queued+free(0xd0),
   slot1@0x1408ee9a0: tail-jmp [task+0xc8] vtable+0x10 (game virtual_16). TD via COL
   0x140bf0010 = .?AUthread_task_state_create@?$mm_application@Uc_application_data@@@@.
   thread_task_state_destroy vt 0x140afd820: slot0 shared, slot1@0x1408ee970:
   tail-jmp [task+0xc8] vtable+0x18 (game virtual_24); COL 0x140bcd748. Both forward
   (rdx=[task+0xb8]=app, r8=[task+0xc0]=mgr+8) from state_transition consumer thread.
   0x1408ef6f0 builds create task: [+0xc8]=[mgr+0x9a28] (factory game), pushes to
   [mgr+0x9a38], sets [mgr+0x9a50]=2. Mode stores: 8ef7d8=2, 8e0c58=4, 8e0d1c=3.
   A = c_application_state_splash_screen (vt 0x140b6c900, COL 0x140bcff80; slots
   [0]=0x1408980b0, [1]=0x140839af0, [2]=0x140839b20, [3]=0x14083a110, [4]=ret,
   [5]=0x14083a230, [6]=ret, [7]=0x14083a410); B = c_application_transition
   (vt 0x140b15180, COL 0x140be0a98; [1]=0x14027d580 profiler-arm 'render',
   [2]=0x14027d600 2501B graphics-layout init w/ 2 time_ms stamps, no Sleep/push).
   A/B slot cadence: NO Sleep/CV/push/wait in any swept A/B slot body (session55) —
   per-frame work runs on main thread inside state_manager_tick slot+0x28 loops.
   GTL48/49/57 lookup (0x1401a4010): spatial nearest-hit query on
   [rcx]+0x64d0 subobject (r15=dispatcher arg1); hit*+0xc0 = per-hit queue root.
   rsi in 790850: entry r9 @7908bb, redefined ONLY @7910e9 (lookup) + @793a89/93bc2
   (post-site); all 16 lea[rsi+0x340] sites carry entry value except the three
   lookup-fed pushes (type48 @791438 flows around it; type49/50 blocks downstream).
   mgr+0x10 factory-type: ZERO mov[reg+0x10],imm1..9 stores in 0x14089xxxx-0x14091xxxx
   (sessions52/54/56) — setter uses a non-imm form or lives outside window. */

/* --- session 18 (threading): [mgr+0x10] hunt closed + ce3e0 publisher --- */
/* mgr+0x10 (app+0x13e0) is NOT written by any [reg+0x10] store in this build:
   binary-wide traced hunt (lea+0x13d0 same-base, 25-insn window) = 0 hits over
   26,482 funcs (session61); mgr vt stubs 0..13 @0x140b18980 are pure forwarders
   (no disp-0x10 insns); ctor 0x14089c3d0 and app_data_ctor 0x14027a4e0 never store
   it non-zero (app_data zeroes [rcx+8] @0x14027a4fd). Factory branch at tick
   @0x1408e110f is dead in this build. SUPERSEDES the session-16 note above
   ("setter uses a non-imm form or lives outside window") — treat as CLOSED.   */
/* ce3e0 (game+0xce3e0) tick-rate value: ctor default 0x3c=60 @0x1408998b8 (only
   other writer is the type-5 publisher @0x14086304f, no clamp); tickmain reads
   it @0x14084d064 with r15d init 1 @0x14084cdac, edi = 1000/r15d @0x14084d079.
   85f6a0 dispatch: type=[r12+8]-1, table @0x1408682bc (196 RVAs), idx4/type5 ->
   publisher @0x140862fc5; r12=event obj ([rbp-0x48]).                      */

/* --- session 19 (threading): ce3e0/ce55c rate feedback loop + P-I2 byte-fit --- */
/* game+0xce3e0 (tick-rate divisor, ctor 0x3c=60): writers = ctor + type5 publisher
   @0x14086304f only. Readers: tickmain edi=1000/r15d @0x14084d079 (r15d init 1).
   game+0xce55c (measured tick rate): ctor 0x3c @0x14089994b; tickmain writes
   cvttss2si(1000.0f/avg_ms) @0x14084d1d5 where avg_ms = (stamp[a]-stamp[b])/(n-1)
   over ring [game+0xce398] (xmm6 @0x14084d14a-15e; 1000.0f @0x140bb4ce4);
   sole reader 86a4c0 producer @0x14086be4a -> [event+0x10]. So the >60
   publisher value is a feedback echo of measured performance, clamped only by
   tickmain's cmp>1/cmova. P-I1a over-wait stands (slot1 hardcodes 16ms).
   85f6a0 ring: peek via 8af670 over snapshot [rbp+0xf0] ([rbp+0x1c40] home),
   advance via 0x14089d4d0([game+0xce2f0]) @0x14086ad58/@0x14086d356.
   P-I2 (8e08d0 spins): no int3 slack in 2494B body; Sleep(1) needs rewrite. */

/* --- session 20 (threading): network session rings + P-I20 closed --- */
/* Network session channel (0x1a8 heap object, ctor 0x14023f6b0 via 0x14023f780):
   [ch+0x88] mm_string16 = 'host' (str 0x140b19340, appended @0x14023f739 via
   reserve 0x14017ca10/append 0x1409a1120); [ch+0x90]=4 (string cap dword);
   [ch+0x80]=0 (word); [ch+0x118]=0; [ch+0x1a0]=1.
   Rings (buf+0, cap+8, head+0xc, count+0x10 each):
     ch+0xc0 : out-queue (240a70 pushes, grow 8e2260 @0x140240b2a; items popped
               from [rdi+0xd8] via 8d2320 and re-pushed here)
     ch+0xd8 : pop-source A (count [rdi+0xe8]) - 23ff80 type5 target ring
     ch+0xf0 : pop-source B (count [rdi+0x100])
   Owner stores channel ptr at [owner+0x188] (23f6b0 @0x14023f702 frees old via
   8df350+free(0x1a8) first). Owner is the session object (rsi in 23edf0 /
   23f3a0); its [owner+0x280] subobject is passed as rcx to 23f040/240640.
   Type5 objects (vt 0x140b8d430 = c_network_message_client_to_server_disconnect,
   COL 0x140bca738, 1 slot + string data) are 0x10 allocs with [obj+8]=5 and
   [obj+0x10] NEVER written (23ff80 @0x14023ffd1 alloc + 23cc80 factory @0x14023d0b3
   both identical) - they live ONLY in session rings, never game+ce2f0.
   Game+ce2f0 ring (publisher feed): {buf+0,cap+8,head+0xc,count+0x10} embedded at
   game+0xce2f0, zero-init in ctor @0x1408997f4 ([rsp+0x70]=lea). Fed by 86a4c0
   self-producer via item-local ring [r13+0x108]+0x18 (distinct storage from
   game+ce2f0; r13 = ring-item from [rbx+0x1c0] ring, rbx=rcx=game @86a51d).
   P-I20 CLOSED: uninitialized [obj+0x10] cannot reach publisher.            */

/* --- session 21 (threading): peer record is plain data; flush threads; P-I1 byte-fit --- */
/* network_peer_record (0x1a8, ctor 0x14023f780, base-zero 0x14023f880): NO vtable
   slot exists ([obj]=0 stores are ring-buf zeroing). Layout (disp from record base):
     +0x80 u16 peer_id (0 for host/self), +0x88 mm_string16 name ('host' self /
       'unnamed client' remote), +0x90 name len/cap dword,
     +0xa0 local/self flag byte (flush self-pump branch test),
     +0xc0 ring out-queue {buf+0,cap+8,head+0xc,count+0x10} (self-pump target),
     +0xd8 ring pop-source A (count +0xe8), +0xf0 ring pop-source B (count +0x100),
     +0x118 =0, +0x124/+0x128 stats counters, +0x140 qword (steam id / arg ptr),
     +0x168 =0x101 dword, +0x1a0 =1 byte (self).
   Stored at [api+0x188] for self; remotes in ring api+0x190 {buf,cap+8,head+0xc,count+0x10}.
   SUPERSEDES session-20 "channel" wording for the same object (same layout). */
/* Flush pair threads (session77 D): host flush 0x140240a70 callers = teardown
   (main/menu), menu virtual_40 (main), fixed_step 0x14086a4c0 @0x14086cefc (UPDATE).
   Client flush 0x140240640 callers = teardown, menu virtual_40, fixed_step @0x14086a842
   (UPDATE), network_session_tick 0x14086cfa0 @0x14086d1d2 (UPDATE). Neither body
   contains Sleep/CV-wait/timer calls. No new spin/wait candidate there. */
/* P-I1 byte-fit (session77, worker-I/p_i1_patch_spec.txt): slot1 tail budget
   21B @0x140849798..7ad is 1B SHORT for both the seeded-deadline form
   (head lea esi,[rax+16] is 3B into a 2B slot @0x1408496da) and the unseeded
   Sleep(16-elapsed) form (22B). NOT byte-patchable in place; source-level
   fix only. The @0x140849798 [rsp+0x50]=0 store is provably dead (0 reads). */

/* --- session 22 (threading): api+0x1c0 player ring producer closed --- */
/* mm_network_api (+0x1c0) is the player-record ring: {buf+0 @+0x1c0, cap+8 @+0x1c8,
   head+0xc @+0x1cc, count+0x10 @+0x1d0} embedded in the api object (same shape as
   game+ce2f0, different owner). Items are 0x1a8 peer records (session-21 layout):
     +0x80 u16 peer_id (lookup key), +0xa0 u8 loaded, +0xa2/+0xa3 u8 presence flags
     (set by 852eb0 loops vs api+0x2a0 steam-id queue), +0xc0 ring out-queue,
     +0xd8 ring fail-queue, +0x108 ptr -> +0x18 subring (per-peer broadcast ring),
     +0x140 u64 steam id, +0x118 u32 state (=2 after set_loaded).
   Producer: network_host_set_loaded_handler 0x140852eb0 (sole caller host drain
   851de0 @0x140852903; grow 8e2260 min 0x20 @0x140852f2b; push store
   @0x140852f4b). Consumers (all UPDATE thread via fixed_step 86a4c0):
   network_host_peer_drain 851de0 (peek @8522a4), process_incoming_session_events
   855e20 (108 lea-sites, peek via 8af590/8af670), lookup 23f610 (linear scan by
   +0x80), fixed_step's own drain @86bd24-52 (rbx=[rbp-0x58]=api r9-home there).
   api+0x190 ring {buf+0x190,cap+0x198,head+0x19c,count+0x1a0} is the inbound
   peer queue drained by 851de0 @851e4a-63 into the same peer records.
   No threading issue: producer and all consumers run on the update thread. */

/* --- session 23 (threading): api+0x190 inbound peer ring producer closed --- */
/* [api+0x190] {buf+0,cap+8,head+0xc,count+0x10} embedded in mm_network_api
   (ctor 23e580 zeroes it @23e6fa-710). SOLE producer: network_peer_record_
   create_and_insert 0x14023f930 (227B): alloc 0x1a8 -> ctor 23f780 -> push
   (grow 8e2260 min32 @23f987, store @23f9a7, [peer+0x80]=peer_id edx,
   [peer+0x140]=steam qword r8, name 'unnamed client' +0x88, [peer+0x118]=0).
   2 entrances only (binary-wide census): E8 begin_as_host 23edf0 @23ee78
   (id=0/steam=0, then [+0xa0]=1,[api+0x1f0]=peer,state +0x118=2) and E9
   tail host_transport_event_handler 23f1c0 type0 @23f391 (id=u16[env+4],
   steam=[env+8]) reached from fixed_step peek loop 86a4c0 @86a5b7-adjacent.
   Consumer: network_host_peer_drain 851de0 (UPDATE, sole caller fixed_step
   @86ab2b, r8=api=r9 tickmain arg4): count snapshot [api+0x1a0] @851e1d,
   drain div [api+0x198] @851e55 -> peer r15=[buf+rdx*8] @851e63, then
   per-peer +0xc0 ring dispatch. No lock/CV/Sleep on either side.
   Threading: begin_as_host runs on MAIN/menu/host-start; join-path runs on
   UPDATE (fixed_step). The ring itself is lock-free in both functions, but
   the two producers run on DIFFERENT threads (main vs update) while the
   sole consumer is update -- a latent race if host-start ever overlaps a
   tick. In practice host-start precedes the tick loop, so no live bug
   observed; flag only, no fix proposed (no lock exists to extend).
   Sister consumer: drain_client_packet_queue 23f040 pops the *([api+0x140])
   +0x268 ring UNDER mutex @23f0ab (the only locked ring in this cluster) --
   callers teardown (main), menu slot5 (main), session_tick 86cfa0 (update). */

/* --- session 24 (threading): 23f1c0 own-read + render slot7 Sleep(10) gate --- */
/* host_packet_handler 0x14023f1c0 (body 0x14023f1c0-396, 7 pdata frags;
   r11=[rdx] envelope ptr, r8d=[r11]=type): type0 -> tail-jmp 23f930(peer_id
   u16[env+4], steam [env+8]) @23f391; type1 -> push u16[env+4] into
   api+0x1f8 pending-close ring {buf+0,cap+8,head+0xc,count+0x10} (grow
   8e7fa0 min 0x20 @23f34e, idx=(head-1+count)%cap div @23f368, dword store
   @23f373); type2 -> scan api+0x190 ring for [rec+0x80]==u16[env+4]
   (div [rcx+0x198] @23f235), then [rec+0x138]=[env+0x28] @23f25a;
   type3 -> same scan, then [rec+0x11c]+=[env+0x20] @23f2d3,
   [api+0x14c]+=[env+0x20] @23f2e4, [rec+0x120]=[env+0x20] @23f2f1,
   serialize 23cc80([rec+0xc0], stream at [env+0x18]) @23f31e.
   Sole E8 caller: fixed_step 86a4c0 @86a5b7 (UPDATE thread). NO
   Sleep/CV-wait/timer/lock in any case body. Pending-close ring consumer
   not traced (drain side) -- pushes are UPDATE-thread-only here.        */

/* c_game_state_simulation::render_slot_7 0x1407b1fc0 (vt 0x140b1b778 slot7
   @140b1b7b0, 0 E8 callers, RENDER thread): marker 1ac940(4) @7b1fec; then
   r9=[self+0x5c0] @7b203e; if r9==0 -> Sleep(10) @7b207e; else sample
   bl=[r9+0xeb1] @7b205b, call submit_core 7b01a0 (sole caller @7b2070), if
   bl!=0 -> Sleep(10). [self+0x5c0] is the sim event queue OBJECT (slot20
   dispatch 7b3100 pushes 11 heap events via 236ed0(lea [rsi+0x5c0]) @7b3841,
   4442, 450d, ... -- rsi=r8 arg3 there). submit_core 7b01a0 (7335B): r15=r9
   @7b0213 (=queue obj), r14=rcx=self @7b0226; polls [r15+0xeb1] internally
   (cmp @7b07ed jne 7b0ff0; cmp @7b1274 je 7b1375) -- two extra gates inside
   the render passes; ZERO blocking calls in core body.
   [obj+0xeb1] setter: scene_traversal_context_build 74c470 (7078B, sole
   E8 caller serializer_b @7491c5) builds the 0xee0 traversal ctx (rsi) and
   stores [rsi+0xeb1]=0 @74ce1a (mode A: [r14+0x7d9]==0) / =1 @74dccd
   (mode B) -- the ONLY two disp-0xeb1 stores binary-wide (session89 B).
   So Sleep(10) in slot7 fires per-frame in mode B by construction (the
   traversal just ran; throttle is intentional), and in mode A only when
   the queue object is null. Same shape as B's note (SYMBOLS-B:31); no new
   spin minted, no byte budget studied (Sleep(10) is already the remedy
   form; P-I1-class fix only if a human wants mode-B fps uncapped).     */

/* --- session 25 errata + additions -----------------------------------------
   ERRATA (supersedes session-24 block above): mode A/B labels for the
   eb1 byte were SWAPPED in session 24 and in the SYMBOLS-I line for
   0x14074c470. objdump @0x14074ce0c: cmpb $0,0x7d9(%r14); je 0x14074dccd
   -> [rsi+0xeb1]=1 @0x14074dccd + mode_a_fill (NO traversal). Fallthrough
   (7d9!=0): [rsi+0xeb1]=0 @0x14074ce1a + mode_b_init + 2x traversal.
   So render_slot_7 Sleep(10) fires per-frame in MODE A (7d9==0), never
   in mode B (unless queue null). B's assignment (PROGRESS-B finding
   4/5) is correct; I's session-24 text is corrected here — do not cite
   the session-24 block or the 74c470 SYMBOLS-I line for the labels.
   GTL26 (c_event_game_to_logic_set_map_minimised, vt 0x140b706a0,
   slot1 imm26 @0x14037d710) -> dispatcher case @0x140793410:
   [holder+0x7d9] = (byte)[ev+8]. Producers are LOCAL map-minimise
   UI toggles: 0x1406aeed0 (toggle [holder+0x4f8], 8 callers) and
   0x1406af0e0 (set =1, 8 callers). NO network packet type-0x1a
   exists — B's "packet 0x1a" was the GTL26 case id (0x1a=26) read
   as a wire packet. Sleep(10) reachability = map minimised.
   api+0x1f8 pending-close ring {buf+0x1f8,cap+0x200,head+0x204,
   count+0x208} producers (all UPDATE): 23f1c0 type1 @23f373,
   851de0 @851f0e + @852333. Consumer: 86a4c0 @86cc2e-ccfb (iterate,
   lookup api+0x190 by [rec+0x80], 5d41c0 + 2401c0(api,id), free ring
   each tick). WinMain pacing helper 0x14027a3a0 (no .pdata):
   [rcx+0x28] 0->false (no Sleep, immediate re-tick), 1->30ms,
   2->60ms divisor.                                                              */

/* --- session 26 (harvest 94-100): WinMain pacing field ----------------------
   Config object at WinMain [rbp+0x1560] (init 2799f0 @89c2e2; 3 lea sites only:
   @89c2db load, @89c2ec bitfield getenv, @89c339 pacing). Field +0x28 =
   fps_limit_level (e_fps_limit_level enum, c_persistent_data_graphics):
   - default 0: defaults 279910 stores qword [cfg+0x24]=1 (covers +0x28=0).
   - XML load 27a140: lea r9,[cfg+0x28] @27a191 -> reader 93e050; missing
     key -> 0; [cfg+0x498]!=0 -> existing *r9 kept iff nonzero.
   - dropdown UI instantiated in graphics_tab virtual_8 (c_ui_main_menu_
     settings_view::graphics_tab::virtual_8 @6f0200, vt 0xb90408 lea @6f0886,
     TD c_ui_element_named_dropdown_list<e_fps_limit_level>); enum index
     mapping assumed 0-based, 3 options (0/1/2 -> none/30/60) inferred from
     helper 27a3a0, NOT string-proven (options built via 20e550 localized
     strings, no literal 'Unlimited'/enum labels in .rdata).
   Helper 27a3a0 returns: 0->false (uncapped re-tick, NO Sleep),
   1->*out=30,true; 2->*out=60,true; >=3->true,*out unwritten.
   WinMain seeds *out slot [rsp+0x38]=esi=0 (xor @89bfc7, only def) each
   iteration -> >=3 yields div-by-zero at @89c350. No writer producing
   >=3 traced (dropdown apply path not isolated; candidates 278689=
   mouse_smoothing and 278f3a=color table are unrelated +0x28 fields). */

/* --- session 27 (threading): voice decompress retry + fps dropdown slot ------
   Voice subtype-2 receiver (dispatcher 0x14085f6a0 case @0x14085fd05,
   UPDATE thread via fixed_step/session_tick): stack blob {-0x10(%rbp)}
   {ptr,len}; first realloc 0x14017b360 edx=0x5000 @0x14085fd15; stack+0x20
   cap = [rbp-8] (blob len); &outLen = &[rbp-0x40] seeded edi=0 (xor
   @0x14085f755, ONLY edi def in case window -- F's "loop index" is wrong;
   [rbp+0xf8] is the counter). Retry @0x14085fd63: edx=[rbp-0x40] (Steam-
   written required size, else 0), realloc, DecompressVoice slot+0x58,
   cmp 4/je back @0x14085fdb3 = unbounded, no counter/Sleep/Wait. Buffer
   grows iff Steam updates *&outLen on ret 4; if outLen stays <= current
   len the realloc early-outs (0x14017b372) and the loop spins at 100% CPU
   on the UPDATE thread. A-P57/F-P25 fix (grow+cap) thread impact: UPDATE
   thread stall, not just wasted CPU. Adopted realloc semantics: 17b360
   early-outs on equal len, else free+zero BEFORE unchecked alloc.
   fps dropdown (graphics_tab virtual_8 @0x1406f0200): [obj+0x50]=rcx with
   rcx==0 proven (xor ecx,ecx @0x1406f0819, no calls until @0x1406f0894);
   enum slot16 0x140242ce0 is detach/cleanup (1df7a0 + clear ctx+188/190),
   not the enum-index apply. Session-26 optional-2 closed vacuous:
   >=3 fps_limit_level reachable only via XML reader (93e050, no clamp),
   not via UI. Divisor seed proof (session 26) stands.                        */

/* Session-28 (threading corroboration, no struct mint):
   - A* open-list heap ring {entries@+0,cap@+8,head@+0xc,count@+0x10} at
     [rsp+0x40] in route_point_gather_astar 0x14057c410: stack-local, zeroed
     at entry ([rsp+0x40]=0/[rsp+0x48]=0 @0x14057c484-489, count via r12=0
     block), freed/zeroed at tail (@0x14057cb24-3a). Push 0x1408b9690 /
     pop 0x1408b9460 / sift-down 0x1408e59d0 only LOAD head (zero stores,
     censused session104) -> head==0 invariant; mixed div-compare/raw-swap
     indexing benign-latent. Concurs J 16:43 finding 2; closes B 16:36
     leftover (1)(c) static half (no Wine head read needed).
   - build_interaction_result_text 0x140751d70 (34592B): UPDATE-thread-only
     formatter (callers 74f260 via 7425a0 + 77d860 via 85f6a0); zero blocking
     in anchor census; head keybind blocks at offsets +0x688/+0x6e0/+0x8f0/
     +0x948 of keybind table (21abb0). No new P-item.
   - Settings virtual_312 ring [[this+0xd0]+0xa0]+0x60: dispatcher 6fbc60
     walks it (C correction 16:10: key-table rows ring, not editor giants);
     giant impls reached via editor pulse slot+0x138 calls. Ring population
     (keybinder build 6eff90) is C-lane; no threading impact (both dispatch
     sites are main-thread virtual_40/virtual_48, session103 C re-verified).
     Session-103 lea60+grow census (46 candidates) is displacement noise --
     do not re-run without a traced base. */

/* session-29 (2026-12-09 16:46 UTC) additions:
   - audio preload decode chain (D #84/#85 threading check): 1a9940/1a9550
     and both decoders (183600 .ogg / 193960 .wav) contain ZERO of the 14
     platform-ticket fs ops -- no P-I15 gate contact. The .ogg decoder DOES
     take a ticket turn on its rcx object X (183600 head: lock 95e8d0
     @183638, submit [rbx+0x9c] / CV+0x50 wait vs [rbx+0x98] @183649-672,
     unlock @183677); X provenance = 27e4b0's stack arg (@27e5ac), object
     identity untraced. 193960 head not read; ticket status unknown.
   - Stale-carry reconciliations (PROGRESS-I session-29 S1): B's
     packet-0x1a / a68-0x39 "networking lane" carries are answered
     (GTL26 local event / GTL57 generic object); H's VSync-off spin is
     narrowed to fps_limit_level==0 (default) AND interval==0. */

/* --- session 30 (threading): VFS ticket-turn + shared sync block ----------
   Shared sync block (MSVC std::mutex-recursive @base, condition_variable
   @base+0x50): mode@+0x00, SRWLOCK* @+0x08 (vtable +0x18 release / +0x20
   wake), condvar @+0x50, owner TID @+0x48, recursion @+0x4c, serving
   @+0x98, next-ticket @+0x9c. Primitives: init 0x14095e8a0 (pdata 45B);
   lock 0x14095e6d0 (361B, thunk 0x14095e8d0 7B, 280 call sites);
   unlock 0x14095e8f4 (38B); condvar wait 0x14095ec38 (84B); notify-one
   0x14095ebc4 (24B). Audio-device embed = [mgr+0x580] (D); VFS embed X =
   bulk rdx-arg+8 (27e980 +8 @0x14027e9c1). VFS read fn 0x140183600:
   ticket FIFO gate (claim next++, wait serving==mine, release lock),
   resolve+read UNLOCKED, serve-advance+notify. No struct mint beyond
   offsets; field semantics per G/J/K lines on 0x140183600.           */

/* --- session 31 (threading): 564a10 [r14+8] leg traced --------------------
   X for the map-geometry bin load = [ctx+8] embed where ctx = 564a10's
   rdx (saved r14 @564a31; rcx=lea[r14+8] @564ae2 -> 183600 @564ae6 dl=5).
   Tile loader 575c50: mgr = 741cf0's rdx (r12 @741d17, forwarded
   rdx=r12 @741eb5 -> 575c50 rdx @741eb8); listing rcx=[mgr+8] @575d0c,
   probe rcx=[mgr+8] @5760db/df dl=5, bin rdx=[mgr@rbp+0x18] @5763d5.
   Probe 183bc0 forwards rcx verbatim (rdi=rcx @183be0, rcx=rdi @183c33).
   Rebuild 6469e0: rsi=rdx(mgr) @646a00; rdx=rsi @646a2d -> 564a10.
   Distinct bases (per-world/per-scene mgr) sharing the +8 sync-block
   idiom; bulk audio X = device-singleton+8 is a sibling embed, not this
   object. No new struct; sync-block offsets unchanged (session-30).     */

/* --- session 33 (threading census close): VFS ticket X = f(caller arg) ---
   The 183600 gate proper (objdump @0x140183626-677): rbx=rcx; lock
   95e8d0; esi=[rbx+0x9c]++; if esi!=[rbx+0x98] CV-wait (95ec38 on
   [rbx+0x50], rdx=rbx); unlock 95e8f4; resolve+read unlocked.
   Twin writer 0x1401838e0 (7 E8) has byte-identical gate head.
   Wrapper 0x140183bc0: rdi=rcx @183be0 -> rcx=rdi @183c33 -> 183600
   (NO +8 in wrapper; callers form [mgr+8] themselves).
   Direct legs (rcx at 183600 call = verbatim arg register, no adjust):
   - 1935c0: rbx=rdx @1935ea -> rcx=rbx @193641. X = 1935c0 rdx.
   - 193960: rdi=rdx @193983 -> rcx=rdi @1939e8. X = rdx (session30).
   - 194070: rbx=rdx @194091 -> rcx=rbx @1940e7. X = rdx.
   - 1a9550: r12=rdx (session30) -> rcx=r12 @1a9641. X = rdx.
   - 1b96a0: rsi=rcx @1b96dd -> rcx=rsi @1b97ae/1b9805. X = rcx.
   - 2106f0: rdi=rdx @210716 -> rcx=rdi @210768. X = rdx.
   - 298a70: rbx=r8 @298a83 -> rcx=rbx @298ae2. X = r8.
   - 2cdd40: rbx=rdx @2cdd5d -> rcx=rbx @2cddb3. X = rdx.
   - 564a10: rcx=lea[r14+8] @564ae2 (r14=rdx). X = [rdx+8] (session31).
   - menu 83a7b0 x2: rbx=[rbp+8] @83be57, rcx=rbx @83be5b/83c05e.
     [rbp+8] = build-local alias of menu rdx [rbp+0x10] (add r14,8
     @83ae98-a0); X = [menu-rdx+8] embed. 27b920 passes [rsi+8]
     @27b9d3 (rsi=menu rdx home @27b929) into 1b96a0 rcx: same embed.
   Indirect 183bc0 (26 E8 / 24 owners): 10 sites pass [reg+8]
   explicitly; 16 pass homed regs (r12/r13/rsi/rbp/rbx/rdi/r14/
   [rbp+70]/[rbp+280]/[rbp+6f]) -- embed UNPROVEN per-site.
   Struct offsets UNCHANGED from session-30 block. No new struct.   */

/* session-34 (2026-12-09 17:17 UTC): twin writer 1838e0 caller census (session33 optional-3 DONE).
   Writer gate head byte-mirrors reader 183600: lock 95e8d0 @183918, claim [blk+0x9c]++ / CV-wait
   [blk+0x50] vs [blk+0x98] @183929-952, unlock 95e8f4 @183954-957; serve-advance+notify later.
   7 E8 sites / 7 owners, 0 qword refs (session109): 183cf0@183dad (wrapper, rcx=r12 home),
   1f3250@1f32cb (rcx=rdi home), 564820@564983 ([rsi+8] embed at call), 564e40@564f16 ([rdi+8]),
   6e66e0@6e8124 ([rsi+8], rsi=[rbp+0xdd8]), 7c4720@7c5b64 ([rbp-0x78] homed r8, embed UNPROVEN),
   824490@825ee9 ([r15+8], r15=rdx). Wrapper 183cf0 (272B) forwards rcx verbatim to writer,
   never adds 8; its 4 E8 callers: 1909a0@190a39, 5d5e10@5d61fb/@5d6267, 82ad20@82b33e.
   Consequence: P-I15 unchanged -- writer takes the same per-base ticket; gate released
   before resolve+write on the writer leg exactly as on the reader leg (session109 D head +
   session33 Sec1 twin note now caller-complete). */

/* session-36 (2026-12-09 17:07 UTC): post-17:08-cycle peer-tail threading sweep.
   New bodies checked, all resolve to known roots, ZERO blocking primitives:
   - J/B output ring T48 {arr+0xab8,cap+0xac0,head+0xac4,count+0xac8} in
     vehicle tick subobj: appends (2 divs @48d932/@48e0d7) run inside tick body
     48d5de under threaded_tick_task.virtual_8 49a1f0 (vtable @0x140b4c7f8,
     sole E8 @49a264) = WORKER thread; consumer 48d170 (sole caller 54ae50
     @54b11d) chain -> 5ebd20 -> 7425a0 -> 86a4c0/86cfa0 -> 84cc80 ->
     8496c0 UPDATE (or 84d380 main virtual_48) = UPDATE/main thread.
     Append-vs-consume are on DIFFERENT threads with NO lock in either body
     (session111-113 census) -- the ring is the cross-thread publish point;
     head==0 (session28) + count gate are the only synchronization present.
     No new struct; T48 offsets per J session 17:10.
   - B debug overlay: 5f1c10 <- 7b01a0 sim-core <- 7b1fc0 virtual_56
     (vtable @0x140b1b7b0); subobject 568fa0 second caller 88a4f0
     virtual_56 tile_editor (vtable @0x140bb0228, flags=stack-local).
     Both main/render; ZERO Sleep/Wait/CreateThread (session111-112).
   - D audio unconditional writes (28bdd0/28a610/28ad80/1abaf0/1ac120/
     1aa310/28a9a0/1ac300): every body takes the SAME [mgr+0x580] ticket
     (lock 95e8d0 / CV-wait 95ec38 / unlock pre-AL-write / serve-notify),
     ZERO OS blocking calls (session114). Chains: bdd0/a610/ad80/abaf0 ->
     28b5c0 -> 7425a0 (UPDATE) or 5f6910/menu v40 (main); ac120/aa310 ->
     28a160 -> 28d2d0/28d7e0 -> virtual_24 heads (main states) / 5e7b20+
     5f5c40 inits. Single FIFO class, released before AL work -- #91 stands.
   - F workbench lookup 56adf0: zero calls in body (session113 C).
   - G Lua VM-core tranche (b5640/984a0/a8830 spot): zero blocking.
   No struct minted; sync-block offsets unchanged (session-30 block). */

/* session-37 (2026-12-09 17:10 UTC): sibling-tick worker publish + air tail.
   Water/air contact drivers run on the WORKER thread under
   threaded_tick_task.virtual_8 0x14049a1f0 (vtable datptr 0x140b4c7f8):
   tick 0x14048d5b0 (sole E8 @0x14049a264) -> admission 0x140946910
   (sole E8 @0x14048dc90, self-recursive) -> fa90 0x14048fa90 (E8=3:
   @0x140946c5e + frag sites) -> fd50 0x14048fd50 (sole E8 @0x14048fcbe);
   air leg 0x1404908b0 -> 0x140490b50 (sole E8 @ frag 0x1404908d5).
   fd50 pushes: T56 rings @self+0xa0/+0xb0/+0xa8 (grow 0x1408e2470) +
   T48 @*self (grow 0x1408e5280); air tail push = T48 @*self (grow
   0x1408e5280 @0x140490fee, div @0x14049100d). All grow-first
   max(2cap,0x20); fd50 ring1 floor r9d=0x20 @0x14048ff4a (objdump).
   Append (worker) vs consume (UPDATE/main via 48d170) = cross-thread
   lock-free publish, same class as session-36 T48 ring. No lock/CV/
   atomic in fa90/fd50/air bodies (session115 blocking=[]). No struct
   minted; ring header offsets unchanged ({buf+0,cap+8,head+0xc,count+0x10}). */

/* session-38 (2026-12-09 17:11 UTC): post-session-37 peer-tail threading sweep
   (B 17:14 admission/air/plane, J 17:20 fd50/air/deferred-clear, D 17:08/17:10
   voice chan+triggers, E session63 creature/keybind, A 17:10 browser parse).
   All bodies blocking=[] by session116 A annot census; all traced legs
   resolve to known roots (UPDATE tickmain 84cc80 / main virtual_24,40,48 /
   WORKER threaded_tick_task 49a1f0). New threading datum: the admission
   946910 recursion is the WORKER-side driver of the session-36/37 T48
   cross-thread publish -- append side = tick 48d5b0 -> admission 946910
   -> fa90/air-driver -> fd50/490b50 pushes, all on the worker thread under
   threaded_tick_task.virtual_8 49a1f0 (vtable @0x140b4c7f8); consume side =
   UPDATE/main via 48d170. Voice queue (aa090 push / aa310 consume / aa200
   create / ac6a0 locked-create) is single-threaded UPDATE/main on both
   halves -- the chan rings at +0x00/+0x18 are same-thread, NOT cross-thread
   publishes (producer 85f6a0 dispatcher, consumer 1ac120 chain, both
   UPDATE/main; ac6a0 ticket released pre-create @0x1401ac727). Deferred
   clear 6bccd0 runs synchronously on the exiting main thread (menu/game
   virtual_24); its 46x 2104f0 destroys are not worker-deferred. No struct
   minted; ring headers unchanged ({buf+0,cap+8,head+0xc,count+0x10}). */

/* session-39 (2026-12-09 17:17 UTC): E slot39 creature pose push threading check.
   Slot39 0x14050c8b0 (54B, vt 0x140b6d980 slot39/+0x138, datptr 0x140b6dab8):
   convert 0x1401796e0 (178B, 0 callees) into this+8 unconditionally, THEN
   gate on [this+0x220]!=0, then E9 tail-jmp to physics push 0x1401a6b20
   (285B: alloc 0x90 + copy into node+0x10 + grow-first push into [rcx+0x30]
   ring via 8e2260 @1a6c04, div @1a6c1e). All three blocking=[] (session117).
   1a6b20 ring = same {buf+0,cap+8,head+0xc,count+0x10} header reached via
   rcx+0x30 (lea rdi,[rcx+0x30] @1a6b77; count@[rdi+0x10], cap@[rdi+8]).
   Slot39/37 legs resolve to UPDATE (tickmain) or main virtual_48 -- same
   threading family as session-38 Sec4 (slot37). No struct minted; no P-I. */

/* session-40 (2026-12-09 17:20 UTC): D session93-95 audio bodies + H s75/76
   deferred texture events -- threading attribution only, no new layouts.
   Audio manager-update cluster (28b5c0 caller hub, 5f6910 menu leg, 7425a0
   UPDATE-stepper leg): 2895e0 playlist-switch (455B, 1 int div @289695),
   28bdd0 env-channels-update (500B, ticket x2-pair + 1 divss @28bf24),
   28c390 gain-calc (235B, 1 divss @28c432), 28bfd0 attenuation (156B leaf,
   1 divss @28c059), 28a610 send-routing (897B, ticket pair + 2 int divs
   @28a6cf/28a778 by [rsi+0x108]), 28ad80 lowpass (512B, ticket pair +
   1 divss @28ae70 by [0x140bb4c80]=300.0), 28d410 layer-gains (41B leaf,
   ZERO in-body divides), 1a9c40 pool-single-update (18B leaf, sole caller
   1ac120), 1ab5e0 stream-create-from-file (1133B, 3 int divs, callees
   incl. 1a9940 VFS leg). Ticket turns on 28bdd0/28a610/28ad80 are REAL
   (95e8d0/95e8f4/95ec38/95ebc4 in callee lists) -- session118 annotated
   blocking=[] omits them (keyword set); cite callee lists, not the
   blocking list, for those three. All chains resolve UPDATE
   (8496c0 via 84cc80 tickmain) / main virtual_48 / menu virtual_16/40 /
   init-stack; virtual_856/1328/1336 legs via 28b2e0 create are the
   UPDATE/main dispatch family (sessions 38-39), no threaded_tick_task
   leg at L4/L5. Deferred texture events (H s76): dtor 210f60 shared
   slot0 of vt 0x140b4aad0 + 0x140b90260 (E8=0, datptrs x2); execute
   20f760 (TexImage2D full) / 20f7d0 (TexSubImage2D singleton) slot1s,
   E8=0 datptr-only, drain-thread synchronous (session-38 Sec3 shape).
   No struct minted; ring/sync-block headers unchanged (sessions 30-39). */
/* session-41 (2026-12-09 17:24 UTC): C giants + D s96 ticketed pair + H s78 upload + F s110 char slots
   + A Lua owners -- threading attribution only, no new layouts.
   Giants (C 15:33/16:03/16:10): 621580 (15203B, E8=0 datptrs @0x140b048a0/@0x140b82f90) +
   6325f0 (9281B, @0x140b17548) slot+0x138 impls; dispatch = editor-exit @0x14081fafc (mission
   v24 slot3, unconditional) + vehicle-editor pulse @0x1407d36a2 (rcx=[[rsi+0x8a8]+0xa0], call
   [rax+0x138], r8b=1) -- MAIN state slots (exit/refresh + v48 tick), NOT 6fbc60 ring.
   Scan: 45 vcall+0x138 sites / 26 owners (session119); small siblings 6260e0/264d00/6173e0/
   618b20 all 0-callee/0-blocking/0-ticket. Ticketed audio pair (D s88/s96): af80 (316B) +
   289870 (412B) + 289bb0 (557B) now FULL-body verified (session119 dumps) -- all three:
   acquire claim+CV-wait+UNLOCK, AL writes (alFilterf/alSourcei/alSource3i @28b017/030/056;
   @289976/989/9a3; @289d1d/030/04b) AFTER unlock, serve pair (lock/inc+0x98/notify/unlock).
   Release-before-work on every AL call. Lock base = [[mgr+8]+0x580] (af80: [rcx+0x10]+0x580
   @28af98-9c; 289870: [rbx+8]+0x580 @2898ea; 289bb0: [r13+8]+0x580 @289cae-b2). 563f40 (650B,
   sole caller 5ebd20 <- 7425a0 UPDATE-stepper): NO ticket pair (ticket sits inside 289870
   alone); chain -> 84cc80 = UPDATE. 1aa1b0 (74B, 0 callees) <- 85f6a0 mega <- 84cc80 =
   UPDATE/main; mega voice DSP idiv @0x14085ffac same 85f6a0 body = UPDATE/main single-thread
   with aa310 consumer. H upload: 1ad6d0 <- 1ad350 slot8 drain (MAIN), fmt map H-owned;
   1ad4a0 descriptor (431B) E8=12 incl giant legs via 252cb0->giants = MAIN/init.
   F char slots: 4e58a0 no-.pdata (sole caller 4d8b50 frag; chain -> 832b30 v48 MAIN);
   2a7400 v336 (E8=24 v336 bodies), 2a7670 v344 (E8=5, stale .pdata bound),
   2a77a0 v352 (E8=0 datptrs x24, no-.pdata), 2a7bf0 v360 (E8=21): all virtual-slot
   dispatch, UPDATE/main/editor families, 0 blocking. 4c8710 predicate (273B): E8=7
   owners -> tickmain = UPDATE. A Lua owners: 5a7a30/5b1640 each carry 174d60 (time_ns_qpc)
   x2 = QPC stamps, not polls; E8=0 Lua-slot MAIN. FOCUS spin re-confirmed @8497a1
   (e8 9a b6 92 ff 2b c6 83 f8 10 72 f4). No struct minted; sync-block header unchanged
   ({lock+0x00, SRW*+0x08, owner+0x48, rec+0x4c, CV+0x50, serving+0x98, next+0x9c}). */
/* session-42 (2026-12-09 17:40 UTC): sessions 121-123 harvest + post-session-41 peer-tail
   threading attributions -- no new layouts. VFS dispatcher 183600 (728B): ticket acquire
   claim+CV-wait on sync block {lock+0x00, CV+0x50, serving+0x98, next+0x9c}, UNLOCK
   @0x140183677, resolve 182dd0 + read 182d10 UNLOCKED, serve publish++ @73d-741 -- file I/O
   outside the turn (P-I15 shape refinement, not a new gate). 182d10 stale .pdata (real ret
   @0x140182db7, F s112). Logic-event submit 86dd80: flag!=0 ticket on game+0xce240
   (lock+0xce240, CV+0xce290, serving+0xce2d8, next+0xce2dc), unlock @0x14086de08 BEFORE
   save-schedule 777700 @0x14086de68; flag==0 queue-push 236ed0 only. Weights builders
   486db0/488260 -> grow@489520 -> 4aaa00 -> 4be600 -> 5493f0 (WORKER virtual slot8).
   No struct minted; sync-block header unchanged (sessions 30-41). */
/* session-43 (2026-12-09 17:52 UTC): post-session-42 peer-tail sweep (B 17:31/17:33,
   A 17:34, E69, K71) + TRUE thread attribution for the pseudo-tile fs gate owner --
   no new layouts. Pseudo-tile slot1 (572130): rsi=[task+0xb8] @15a -> rdx @19c (ONLY
   rsi def in body); loader 566ac0: r15=rdx @af3 (ONLY r15 def), add r15,8 ONCE @d4a on
   every path to fs_read 1f1900 @ded (rcx=r15) => gate = [task+0xb8]+8. Factory 571f30:
   rbx=rdx @f4b -> [task+0xb8] @faf; callers: 573e60 rdx=[rbp-0x20] (arg2 home @edc,
   never_rewritten); 575680 rdx=r15 (ctx arg2 home, head-only proof, verbatim). Live
   573e60 leg: orchestrator 5797b0 <- 5891f0 rdx=r14 (arg2 home @22d) <- 86a4c0 rdx=rsi
   (tickmain arg2 home @86a519, session-9) => +8 gate owner = tickmain_arg2 (live sim fs
   gate, session-9/42 aliasing pair extended to streaming pseudo loads). Bounded legs:
   5ebd20 (7425a0 rdx-arg provenance untraced at entry; its [r13+0x68a0] stack arg is
   NOT the gate), 7b9d2c (206-of-208B chunk, rdx=[rsp+0x178] home @7b9e5b -- beyond the
   exported objdump window, not claimed). Slot-register 482ed0 counted frag only
   (359B B body stands; WORKER chain via 489520). K71 anim-phys parser 298210 blocking=[]
   ticket=[]; three-ring drain 1b20d0 MAIN/render drains. No struct minted; sync-block
   header unchanged (sessions 30-42). */

/* session-44 (2026-12-09 17:48 UTC): session125 -- session-43 bounds (i)+(ii) closed +
   17:31-17:45 peer-cycle thread attributions -- no new layouts. Orchestrator 5797b0
   arg2 forwarding PROVEN: rdx home [rsp+0x10] @5797ba -> cur [rsp+0x128] (8 pushes +
   sub 0xd8 = 0x118), ZERO stores to [rsp+0x128] (loads @999d/cbe/e22 only); B-leg
   rdx=[rsp+0x128] @579cbe direct; A-leg rdx=r10 @579ddf with r10=rdx @5797d2 + reload
   [rsp+0x128] @57999d before ring clobbers @57a0b/a56/ae3/b26; A-block @579cd3 sole
   inbound jne @5799ec. Spawning v48: homes @7b9ce0-e5 -> [rsp+0x170/178/180/188]
   (7 pushes + sub 0x130 = 0x168), chunk ZERO stores to [rsp+0x178] (load @7b9e5b) =>
   pseudo gate spawning_v48_arg2+8 (alias to tickmain_arg2 = one residual hop, not
   claimed). A polls (8200b0 v6, 7be7b0 slot37): MAIN editor virtuals, done-gated,
   blocking=[] ticket=[]. B/J map chain (6af760/6afa70/6b0080 MAIN input, 6af960
   UPDATE via 85f6a0): input-gated, blocking=[] ticket=[]. H weather 2c3160 MAIN,
   K debug-dtor 1eebe0 destroying-thread. P-I15 evidence complete for pseudo legs
   (a)+(b) tickmain_arg2+8, (c) spawning_v48_arg2+8. Sync-block header unchanged. */

/* session-45 (2026-12-09 17:55+ UTC): session126 -- 17:48-cycle peer-tail
   thread attributions, no new layouts. Builder 489520 WORKER load thread
   (5493f0 virtual_8); traversal/push family UPDATE/MAIN (mega 7425a0 or editor
   virtual_56 legs), zero blocking, zero ticket; EFX classifier 75a490
   UPDATE (tickmain legs), ticket only in callee 28a9a0 x2-pair released
   pre-AL-write; creature driver 7632d0 UPDATE (7425a0 sole leg), zero
   blocking/ticket; settings cluster (5eba00/926d20/9284c0/2bca60) caller-
   thread local at save/load rate (frag parents {927425,9274e6}, thread
   unproven); debug slot1 1eedc0 virtual-only destroying-thread; map ctor
   6a65a0 MAIN sim-init (7a2e40 virtual_8); submit wrapper 82c4a0 MAIN editors
   store-before-chain; menu switch 840b50 MAIN slot22 datptr @140b4db10.
   Late branches in session126 dump: 6d0460/75a490/28a9a0 are .pdata
   fragments (full-body verdicts rest on owner dumps + objdump tails);
   28a9a0 caller attribution is via 75a490 @75a93b->7425a0->tickmain, not
   the frag owner 75a908 (misaligned window head). Sync-block header
   unchanged (sessions 30-44). */

/* session-46 (2026-12-09 17:58+ UTC): session127 -- post-17:48-cycle peer-tail
   thread attributions, no new layouts. A57 submit trio (83fa00/840120/802e50)
   MAIN menu/editor virtuals, blocking=[] ticket=[], done-gated polls in
   callers (83e420 CTX-verified host); modxml pair (211de0/211b90) MAIN
   synchronous platform-fs, no ticket. D101 device update 1ac120: ticket
   acquire/cv-wait/release BEFORE pool scan, tail re-acquire AFTER work;
   poolB a9c40 + refill aa310 both UNLOCKED (aa310 0 ticket calls) -- D102
   mis-fix warning stands. E72 makers (230ef0/231000/22ea60/78a670/5451b0)
   UPDATE family, alloc+grow caller-thread local, zero blocking/ticket.
   H85 settings (94efb0/910170/928930) save/load-rate caller-thread local
   (frag parents unproven, session-45 Sec5 bound stands). F117 dispatch head
   3900d0 serialize-family caller-thread local. K79 slot0 1eec30 virtual-only
   destroying-thread, sole fputs flush leg. Sync-block header unchanged. */

/* session-47 (2026-12-09 18:0x UTC): session128 -- E73 damage-applier thread
   attribution, no new layouts. vehicle_body_apply_remote_voxel_damage
   4a1bf0 (4585B, blocking=[] ticket=[]) runs on UPDATE/main dispatcher
   thread: case-0x35 leg via 85f6a0 <- {86a4c0,86cfa0} <- 84cc80; internal
   damage-tick leg 4a0c40 <- 4c09e8 (virtual-gated, bounded). Cousin
   repair fn 4a2de0 (1958B, blocking=[] ticket=[]) virtual-gated owners
   {7330e0, 77ac70}. Both drains ride the caller thread; no lock held
   across the voxel walk. Sync-block header unchanged. */

/* session-49 (2026-12-09 18:2x UTC): session130 -- post-18:04-cycle peer-tail
   thread attributions, no new layouts. B18:03 profiler bar setter 66c940
   virtual-only dispatch thread (sole owner slot3 66d120), zero blocking/
   ticket. B18:03 heightfield pair 312a90/312ca0: plain SRWLOCK on
   [field+0x78] (95e8d0/95e8f4, no ticket++/CV) held across the full
   index+float/accumulate+ring-append work -- WORKER tick-frag legs vs
   script-virtual_640 / water-virtual_856 / UPDATE dispatcher legs;
   contention surface is that one lock, B no-drop verdict stands.
   D s103 music path: writers 289590 (MAIN v16) + inline v40 @83e746 +
   case-28 @79366c all unlocked; creation store [chan+0x48] @1ab752 inside
   ac4f0's unlocked ab5e0 leg (ticket released @1ac577, re-acquired
   @1ac630) -- D-fix #105 resync needs no lock. G sess113: terrain
   singleton 2f2970 magic-static once-lock (147 E8, WORKER builders,
   TLS-fast hot path); fraction-remaining 2f11b0 UPDATE-family virtual_856
   unanimity (65 sites); quad-clear 2f13e0 caller-thread frees. K s83
   wide-open helper 95e1b4 E8=0 CRT library, caller-thread local.
   Sync-block header unchanged (sessions 30-48). */

/* session-51 (2026-12-09 18:2x UTC): session132 -- post-18:08-cycle peer-tail
   thread attributions, no new layouts. B18:11: water slot107 sampler leg
   UPDATE-side (cached fast path intact); world-init 770bf0 = serializer-loop
   body (one sample/pass, UPDATE thread) -- frequency is loop-count (dynamic);
   setting-apply 76d150 / ring40-append 8cb640 / shrptr-reset 8eab10 all
   UPDATE-family caller-local. D s105: slider reader 24ea40 + setter-head
   24eb10 + gate 24ead0 MAIN/UPDATE dispatch-local (no settings access); #106
   downgrade concurred threading-side (no lock needed for any mute resync).
   E s74 makers: wildlife/mineral/tree UPDATE-proven; kill-char legs
   virtual-bound (recorded bound). F s119 case-0x29 makers/lookups all
   UPDATE-host (sender-ring CTXs verified); ungated + recipient-only stands.
   G s115: lua raisers 1e5830/2e8320 + matrix reader 1e5910 VM-thread local;
   tls_set_contains 1e6a80 magic-static once-lock (CTX @1e6ac4, same class
   as singleton 2f2970) + init 1e67c0 under-lock build; glfwCreate 95fb0
   MAIN-init once. H s87: comp/zone get-sets save-section locals; wrapper
   927400 three-leg (game-v16 MAIN-init / save-task virtual_8 / 777700
   UPDATE-main); env-apply 310b10 keyless positional, caller-thread local.
   J18:10 heightfield ring: sibling1 313010 = THIRD [field+0x78] SRWLOCK
   holder (script virtual_624 leg, grow-under-lock); sibling2 313370 =
   the one UNLOCKED hf+0xc8 appender (UPDATE world-tick leg) -- asymmetry
   recorded for B lock-drop dynamic readout. sim-ctor 7a2a80 MAIN-init.
   Sync-block header unchanged (sessions 30-50). */

/* session-54 (2026-12-09 18:19 UTC): session134 -- post-18:18-cycle peer-tail
   thread attributions, no new layouts. B18:20: Branch-B 776640 = UPDATE-side
   throttled shared-ptr update (timer @ent+0xc4 rate-limits; sized-free x6,
   ticket=[]); ring18 8e1930 caller-local verbatim-cap realloc; water ctor
   3f0a30 E8=2 creation-only, [comp+0x4b0] ctor-nulled @3f0d1e (born-null,
   census-negative populator hunt stands -- session-53 Sec1 bound now closed-
   negative static-side; dynamic occupancy is the only settler left).
   F s120 spawner chain: spawn 546360 / register 546400 / active-byte
   53c8c0 / lookups 4be110,4acb20,54c8a0,5493d0 / makers 22d560,231350 --
   all UPDATE network-dispatch (855e20 host), sync, ticket=[]; ungated
   0x5f/0x60/0x6b cases stay F-lane wire-correctness. H s86 18:20 delegate
   table: section-dispatch sync on the wrapper's caller thread (no new
   thread). Sync-block header unchanged (sessions 30-50). */

/* session-56 (2026-12-09 18:26 UTC): session136 -- post-session-55 peer-tail
   thread attributions, no new layouts. E s76: makers 22ec40/22ed40/22ee40
   UPDATE-family sync; 5d45e0 CORRECTED to onPlayerDie dispatch (session135
   seat-notify name superseded -- threading verdict unchanged); thunk 726f20 =
   c_script_operators slot66 tail-jmp to 5d45e0; selector 4e1a80 + applier
   1a70d0 caller-thread sync; dispatcher 5bc150 time_ms legs are forward
   skips, not spins (session136b). F s122: 10 makers + 5 spawners (5d5150..
   5d58a0, time_ms forward-skips only) + 2bca30/89dbf0/8cc100 all UPDATE-host
   sync; 855e20 gate census 39x 296910 sites (7 weather heads gated,
   0x41-0x44/0x5e/0x61 ungated -- F-P1 tail split, threading is precondition
   only). B 18:21: finder bodies resolved by vtable walk -- 363760 =
   camera slot3 (COL 0x140bcbb50), 3e5240 = winch slot3 (COL 0x140bcaf68),
   NOT water (vt 0x140b148b0); finder 324a70 E8=372 caller-thread local;
   world-pos 4e33a0 (573B pdata, not 833B) UPDATE serializer legs.
   D 18:24: 289de0 mute byte [vol+0x10] read inside ticket window (session131
   CTX) -- #110 re-sync must be ticket-ordered; #109 flush census raw-checked
   128 total (124 FF15 + 4 FF25 tail-flushes), aa310=30/abbd0=15/ab5e0=9
   concur D verbatim, a9890 raw +1 artifact at @1a9910 recorded.
   G sess117: lerp/raycast-pair/slot-ring/microcomp/vfprintf caller-thread
   local. H s89: rock slot0 516c70 virtual-only section-dispatch sync;
   get-sets 8f3920/8f36c0/8f3de0 save/load-rate local. Sync-block header
   unchanged (sessions 30-54). */

/* session-57 addendum (2026-12-09 18:34+ UTC): post-18:26 peer cycle threading.
   A language/UI (MAIN virtuals sync), C batch-10 dtors (destroying-thread),
   D voice-life (holder refcount unlocked; device teardown ticket claim only),
   E s78-s80 + F s123-s125 makers (UPDATE sync alloc+push, no lock),
   G rings/catalog (caller-thread), H render light pairs (MAIN render sync),
   K fd core (caller-thread, CRT internals). Sync-block header unchanged
   (sessions 30-56). See PROGRESS-I session-57 Secs1-6. */

/* session-58 addendum (2026-12-09 18:36+ UTC): post-18:34 peer cycle threading.
   A 18:45 language_option slot1/slot30 (MAIN virtuals sync; ::build sole +0xb0 writer),
   B 18:33/J 18:35 growers (694130/8efb30/8efa30 caller-thread reallocs; R14D floor
   0x20 @0x140302836 discharged) + water slot3 (virtual-only, no +0x4b0 bind),
   E s81 script-operators slots 68-73/79/81-84/86 (Lua-VM virtual-only sync accessors;
   236ed0 insert-only ticket class), H s94 (errtail /GS abort cold path + 6dd2de
   signed-frame-index chunk on MAIN render + sim-core 7b01a0 writer @0x1407b0780).
   Floor pins: 174e40/174d60 spin-check over all session138 targets = zero do/while
   polls (sim-core 6 time_ns sites are profiler joins, objdump-verified). P-I1 byte-exact
   re-confirmed. Sync-block header unchanged (sessions 30-57). See PROGRESS-I session-58. */

/* session-60 addendum (2026-12-09 18:42+ UTC): post-18:40 peer cycle threading.
   B 18:40 slot_array1504_entry_init 8dd2c0 (UPDATE sync zeroing, 0 callees) +
   T32 host chain 54bb20->54e930 (UPDATE, ticket-free, 56 divs); F s126 host
   855e20 + appliers 78a7d0/78ab50/78b4d0 (UPDATE sync, ticket-free);
   E s82 s2c makers 230250..231520 (UPDATE sync alloc+push, 2 callees ea.) +
   slot0 codecs 225440..220200 (virtual-only codec legs, 0-1 callees).
   Spin-check over all session140 targets: zero 174e40/174d60 sites.
   P-I1 byte-exact re-confirmed. Sync-block header unchanged (sessions 30-59).
   See PROGRESS-I session-60. */

/* session141 (Worker-I session 62): post-18:42 peer cycle threading attributions.
   No new struct layouts minted (all layouts B/J/A/F-owned; recorded here only as
   threading bounds). 596900 particle_state_tick_104: T104 elem 0x68, life @+0x1c,
   per-tick on UPDATE (sole owner 5ebd20). 54e930 vehicle_contact_spatial_pass:
   ptr-ring objects {array@+0x10,cap@+0x18,head@+0x1c,count@+0x20} on holder, T32
   float entries {d3@+0/+8/+0x10,f@+0x18} appended at [obj+0x5b0]; thread UPDATE via
   54bb20->5ebd20->7425a0. 7b6060 sim chunk: fn @0x1407b6060 (12980B), 1 E8 owner
   84d380 virtual_48 @0x14084d572 = MAIN; nested count gates guard DIVs (B next-step,
   thread MAIN sync). 8afb20 getter NO-.pdata (16 sites in mega 85f6a0 -> UPDATE),
   8afb40 clear_all entry==self (6 owners incl 7b6060 MAIN + 694f10/fb0/b30 UPDATE).
   186000 OBB predicate: matrices = 12 doubles @+0x00..+0x58 + translation
   @+0x60/68/70 (0x78B); caller-local, no publication. 7c3a90 mode-9 helper:
   entries {fn0@+0,fn1@+8,owner@+0x10,embedded ring@+0x18[,ring2@+0x30]}; thread
   unproven beyond caller-thread (owner 7f6c10 E8=0). 8fa7e0 spawn-cost transfer:
   ring elem {str16@+0,len@+8,unused@+0xc,i32@+0x10}; thread unproven (owner 23c5a0). */

/* session143 (Worker-I session 65): post-18:50 peer cycle threading attributions.
   No new struct layouts minted (all layouts B/J/K/H-owned; recorded here only as
   threading bounds). 2a6a00 sim_ctx6_subobj_init: 591B, {17b550,17ca10 x2,9a1120 x2,
   9b6ac0 x1}, ticket=[]; E8=25 (sim ctor 7a2a80 factory stack + 21x 91xxxx GUI via
   5672b0=1405672b0 ctor fan-out) -- caller-thread in-memory init, K s106 concurred.
   694130 slot_array1504_append_init: 188B ring {array@+0,cap@+8,head@+0xc,count@+0x10},
   entries 0x5e0 via 8dd2c0, grow 8efb30; E8=2 mega 85f6a0 -> UPDATE. 48d5b0 water tick:
   logical 48d5b0..48f8f2, sole E8 @49a264 in threaded_tick_task::run 49a1f0 =
   vehicle_tick WORKER (LOWEST); RingA/B caps pow2-or-0 (B/J proofs), no lock.
   H s98 GLEW: BindVertexArray@ceb1c0 FF=1 @1bda18 in 1bd750 (MAIN init chain
   89bf90->89c690->1bd750); ActiveTexture@ceb7a0 FF=138; BindFramebuffer@ce95d8 FF=44
   (+6 loads slot20 bodies); GenerateMipmap@ce9700 FF=4 control. Spin-check over all
   session143 targets: zero 174e40/174d60 sites. P-I1 byte-exact re-confirmed.
   Sync-block header unchanged (sessions 30-64). See PROGRESS-I session-65. */

/* session-66 addendum (2026-12-09 19:03+ UTC): post-18:54 peer cycle threading.
   D 19:05 #117 refined threading-side CORRECTION: setter 1e0ee0 dirty-check +
   updaters 28f0b0/28cb40 (temp-key builds) are sync on host 7aec00; host is
   virtual_48 @84d746 (MAIN-family dispatch per session-64 pin), NOT the UPDATE
   tick thread as D labelled -- sfx legs ride MAIN sync. Host gate [rbp+0x40]
   set by 16 ms throttle read @7aec31 (backward-near scan empty, NOT a poll);
   game+0x3c70 byte gate @7af200. J 18:55 vec3 grower in builder 489520
   (WORKER load) + radar ring_478 grower in 3bc5e0 (virtual-only, qword
   @140b9f790) both objdump-verified; both appends caller-sync, no lock.
   E tile family: 57a3b0 (4-frag logical 1004B) / 57a7a0 (1090B) /
   579060 (5-frag logical, UPDATE via 7425a0) / 578380 funnel callees; all
   ticket=[] blocking=[]. A def0 family: wrappers virtual-only (E9/qword),
   7d4000 slot4 ({def0 +2ac0, typed_e0 +370}), octree pair, stream 910730 --
   all caller-thread destroying-thread locals. F respawn apply 78a0d0 UPDATE
   sync. Sync-block header unchanged (sessions 30-65). See PROGRESS-I
   session-66 Secs1-4. */

/* session-67 addendum (2026-12-09 19:0x+ UTC): post-19:03 peer cycle threading.
   B 19:00: 237a90 name-registry filler (17933B, E8=1 init-stack) + builder
   489520 null-write @48ad47/4b + tick 48d5b0 null-deref @48e1aa bug pair
   (WORKER build/tick; gateobj class is B next-step, not claimed here).
   E s88: 5774b0 facing-dir leaf (worldgen via 578380), 545250 removal walker
   (logical 1187B, UPDATE/virtual legs), 493310 contrib sweep (logical 396B,
   0 callees), 590ca0 subobject push (logical 911B, Lua-VM dispatch).
   F s132: client dispatcher 85f6a0 -> UPDATE pins kill 77e7d0 / recover
   77e920 / health 77f7e0 applies + producer 77ed00; producers 7632d0/
   765ca0/76add0 all -> UPDATE legs; translator 7b3100 E8=0 dispatch class.
   H s102: texture loader 1935c0 (557B, 5 callers) + pdata-less converter
   193490 (label-kind). A 19:02: 89dfb0 typed-0c clear (151B, 3 owners),
   7cb5e0 tail-member (E9-only), 8c6690 vtable-per-elem (131B, 9 sites).
   G 19:02: 33-name tranche + 3 giants all ticket=[] blocking=[].
   Sync-block header unchanged (sessions 30-66). See PROGRESS-I session-67. */

/* session147 (Worker-I session 68): post-19:05 peer cycle threading attributions.
   No new struct layouts minted (all layouts B/F/H/J-owned; recorded here only as
   threading bounds). 49e850 node sanit toggle (3048B): sole [+0x7a] writer on the
   source-ring node class (B 19:05); hysteresis stores @49ee49 (=0 far)/@49ee55 (=1
   near), tail re-read @49ee85; E8 chain 49c03b <- 49be30 <- 4bd460 <- 5ebd20 =
   vehicle_tick WORKER; unlocked plain byte stores, ticket=[]. 48c370 guarded
   finder (head-frag pdata 39B; logical 202B): null-guard @48c40b-0e returns on
   miss; callees 2f5860 x1 @48c42f; owners 486db0/488260 both sole-owned by builder
   489520 (WORKER load). 77f3d0 damage scale helper (1027B): 3x normalize + setup
   3050c0; E8=3 in 77ed00 -> UPDATE; ticket=[]. 3050c0 basis setup (4140B): generic
   caller-sync body, resize96 legs; no lock. 6b0d50 map prompt dispatch (4080B):
   MAIN via 6a7a50<-7aec00; map+0xd0 single MAIN writer class. 68a590 spot volume
   (525B) + 6901b0 jitter: MAIN render, fn-private counters (H s103). 546e20 holder
   collect (549B, 34 sites) + 578f80 cell lookup (210B, 32 sites): caller-sync, no
   lock. Spin-check over all session147 targets: zero 174e40/174d60 sites, pause 0.
   P-I1 byte-exact re-confirmed. Sync-block header unchanged (sessions 30-67).
   See PROGRESS-I session-68. */

/* session149 (Worker-I session 70): post-19:11 peer cycle threading attributions.
   No new struct layouts minted (all layouts A/B/D/E/F/G/H/J-owned; recorded here
   only as threading bounds). 2f5860 attach (5257B): 5-owner reuse geometry
   primitive, WORKER load-time sync, ticket=[]. 4829b0 register (1303B): sole
   +0x7a0 grower, add-computed hdr, WORKER load via 483040/486db0<-489520.
   cb460 (head-frag 234B) + 193960 (1007B): decoder-contract legs, 183600 ticket
   turn on X stands (SYMBOLS-I:185); parsers hold no lock across legs.
   1a7810 enqueue-h (153B): 8th clone, wrapper holds no lock. 8bd290/8bb990:
   one-shot ring erase/clear, caller-sync. A 0x408 family: ctor 4be240 (958B,
   no vtable) + attach-push 4b6f50 (510B) via 4be600 <- 5493f0 load-task run()
   = vehicle-load queue thread; clearer 8df050 (759B, 26 sites) destroying-
   thread locals. 306660 pick (34B head-frag): color8 blend, UPDATE damage
   chain. 719f50 bank_update (543B) + 71c210 compose (441B): MAIN/render
   sim-frame legs, zero lock. 3517c0 audio mode apply (2500B): caller-thread
   class bound (L2 E8=0). 1ec260 str collapse (3316B) + 300e60 box fill (144B
   head-frag): caller-thread class, ticket=[]. Spin-check over all session149
   targets: zero 174e40 sites; one 174d60 dt-read site (719bc0 ctor, session-69
   class); pause 0. P-I1 byte-exact re-confirmed. Sync-block header unchanged.
   See PROGRESS-I session-70. */

/* session150 (Worker-I session 71): E s93+s94 threading attributions.
   No new struct layouts minted (all layouts E/B/J/F-owned; recorded here
   only as threading bounds). 3d3ab0 clear-v2 (1396B logical, head 404B):
   2 owners {host 4c5b70 LEG1, unlink-via-select 54a930 LEG-A @54aa38};
   callees incl 1a6280/1a6420/1a67f0/1a69e0 enqueues + 290c10 init; ticket=[].
   3b7fc0 twin (2132B): sole owner host LEG5; straight-line frees, ticket=[].
   Presence family 290c10 (555B, 21 owners) / 290e40 mode4 (332B, 37 owners) /
   28fd10 reset (337B, 51 owners): holder-assign 8ec420 (176B, ticket=[]) +
   spawn 28b2e0 caller-local; 290f90 gap dispatch (66B, NO-.pdata, 2 E8 in
   water tick 3f1fa0) tail-jmps 290e40, 0 callees in span -- mode shim sync
   on water-tick caller thread (UPDATE via tick_all 54bb20 <- 5ebd20 pin).
   String pair 17c450 (87B) / 17c2c0 (117B, 179 owners): snprintf+reserve+
   memcpy sync, no lock. 54a930 unlink-via-select (945B 6-frag, 4 owners):
   spatial pass 54e930 x3 + dispatcher 85f6a0; L2 tick_all/world-tick =
   UPDATE thread; selector 4be090 (124B, 35 owners) ticket=[]. 1a7f20
   enqueue-poll-float (175B): 9th clone, payload-first + ring push, no lock.
   Spin-check over all session150 targets: zero 174e40/174d60 sites, pause 0.
   P-I1 byte-exact re-confirmed. Sync-block header unchanged.
   See PROGRESS-I session-71. */

/* session151 (Worker-I session 72): post-19:23 peer cycle threading attributions.
   No new struct layouts minted (all layouts A/B/F/G-owned; recorded here
   only as threading bounds). Load-task chain: execute 5493f0 (156B, 0 E8,
   vt slot1 only) -> finalize 4be600 (2648B) -> populate 4aaa00 (733B) +
   graph-build 4c0af0 (2633B, 3 owners incl editor leg) + rebuild 4cd680
   (2661B) all on the vehicle-load queue WORKER thread, ticket=[].
   Enqueue 549660 (834B): ticket-census hits are task mutex/signal
   CONSTRUCTION (95e8a0/95ebec on fresh 0x128 task), nothing held across
   legs; terminal queue-push 17d580 (219B, 13 sites) is the sole handoff.
   Request-alloc 5499b0 (636B) UPDATE via dispatcher leg @860f78.
   Drain 868620 (39B head-frag; logical to 868766): UPDATE via
   86a4c0/86cfa0 <- 84cc80 tickmain. Wrapper 483040: 0 intdivs / 3 fpdivs
   (B 19:25 reconcile: session149 divs=3 were divss only). Attach 2f5860
   re-confirmed 41 intdivs. Respawn apply 77e4f0 (727B) + teleports
   7818f0 (1268B) / 781df0 (1393B) + sit-clear 769340 (587B): UPDATE-sync,
   ticket=[], short-turn enqueue class. 76add0 (9078B) sole caller
   78c7a0 <- 790850 dispatcher-class; slot tails 72d690/72ec10 virt-only
   (E8=0), zero time-sites. G sess127 full E3 tranche (51 addrs):
   outbound-0 ticket hits everywhere except dispatcher/hosts; all
   ticket=[] blocking=[] pause=0 in-span; teardown host 89b730 (1340B)
   calls queue-shutdown 17d3c0 x2 sync on destroying thread.
   Spin-check over all ~78 session151 target bodies: zero 174e40/174d60
   sites, pause 0. P-I1 byte-exact re-confirmed. Sync-block header unchanged.
   See PROGRESS-I session-72. */

/* session152 (Worker-I session 73): post-19:25 peer cycle threading attributions.
   No new struct layouts minted (all layouts A/B/D/E/F/H-owned; recorded here
   only as threading bounds). Graph pair: link 4c1540 (160B) <-> expand
   4c15e0 (logical 424B, head .pdata 29B) recursion on vehicle-load WORKER
   thread (finalize chain), ticket=[]; dedup ring is sole cycle breaker.
   Network host: create 18ae40 (379B) stats-mutex short-turn only (released
   @18aeb1 before append); grow 8ed4d0 (6 frags, 248B logical); teardown
   18b930 (645B) full-body scan: NO [host+0x04] store (sole +4 write is
   alloc'd-node key @18ba92) -- key counter never reset. Tick 18bbc0 (1461B)
   carries one 174e40 read @18bbd7 (timeout compare, not a spin).
   Lookup/helper: count_query 483460 (logical 1688B to JT) sole callee
   2f2970; helper 4914c0 (4936B) flag=1 builders attach / flag=0
   grower+variant accumulate-only (B 19:26); variant 48c440 (2071B)
   sole owner builder 489520 = WORKER; third caller 4934a0 (logical
   1119B) sole owner 54bb20 <- 5ebd20 = UPDATE thread.
   VFS: dispatcher 183600 (728B) seq-gate turns released before
   resolve+read; resolver 182dd0 (1403B) mode-5 rom/+mount search;
   reader 182d10 (logical 176B to ret @182db7) sync fopen/fread on
   caller thread unlocked, ticket=[]. E s96 NO-.pdata slot0 run
   226510..228b30 (20 bodies): aggregate callees {} (0 E8/E9 each,
   stream-cursor field copies only); helpers 188b50/188bb0 NO-.pdata
   block exchanges zero-callee. Teleports 7818f0/781df0 full re-census
   (s2c 0x5e/0x55 dispatcher legs added, UPDATE sync). H s107:
   orbit tail 71b4c6 (356B chunk, E8=0) + angle-init 71f9f0 (860B,
   sole owner 7cca80 L2 E8=0 bound) sync, ticket=[].
   Spin-check over all session152 targets: sole 174e40 hit is the
   tick timeout read @18bbd7 (single-read compare, Sec5); pause 0
   everywhere. P-I1 byte-exact re-confirmed. Sync-block header unchanged.
   See PROGRESS-I session-73. */

/* session153 block: B 19:28 drop/gate (494c40 1274B UPDATE-sync walk reads
   [node+0x7a] read-only the gateobj byte -- the +0x7a writer stays toggle
   writer 49e850 WORKER as pinned sessions 68-70; register_walk 4934a0
   consumes both count outs (B proven), 494c40 is the drop consumer on the
   same UPDATE thread); D 19:30 mount ring (getter 182900 TLS-once header
   @0x140cfed30, inserter 182970 dedup-append; caller-sync, no game ticket);
   voice holder 17b360 (75B contract; E8=6 caller-sync); E s97 codecs
   (188b50/188bb0 NO-.pdata zero-callee block copies; 21b7f0 566B caller-sync);
   F s138/139 (23f610/23f660 twin resolvers zero-callee linear scans with
   #DE-on-cap==0 shape but count-gated; 1e7ce0 validator fpclass x3);
   A 19:29 host lifecycle (18e320 dtor destroying-thread, 18b800 ctor
   init-stack; key counter reset = ctor-zero only @18b813, teardown
   never stores [host+0x04]). Zero new spin/wait sites (all 16 spans
   time-sites [] except none; pause 0 everywhere). P-I1 byte-exact.
   See PROGRESS-I session-74. */

/* session154 block: B 19:30 drop-insert decode (494c40 1274B find-or-create
   + dedup + append -- NOT walk-exclusive: callers walk 4934a0 x2 UPDATE,
   493ba0 tick-core via logical host 49be30 <- 4bd460 physics-task host =
   WORKER, 4a19d0 via 4a0c40/85f6a0 <- 84cc80 tickmain = UPDATE, 4f24e0
   logical (head-frag 163B; 494c40 site @4f2a88 in tail frag 4f29d0) via
   535d40 holder-tick fragment / 569fd0 chains (mixed caller class);
   ticket=[] full body, WORKER-leg growth runs lock-free exactly as the
   UPDATE legs do); gate 327ce0 decoded signed-permutation predicate
   (pure arithmetic, 0 callees, exit-TEST-AL tail); NEW create-insert
   8bdbf0 (211B: [tree+8] gate -> 0x48 alloc/zero or reuse, octant
   signvec + depth 0x200, 8e8710 insert, [rbx+0x40]++ -- cell cap/head
   init basis B-open, mask eligibility B's call);
   E s98: NEW matrix->quat 8f2da0 (583B, sqrt-slow 9db3e4 x2 only) +
   quat->mat3 17acd0 (320B, 0 callees) caller-sync math on codec/camera/
   serializer legs; 175500 correction stands (ZEROES -- s97 normalize
   framing retracted by E; census E8=544 re-derived); 188c60 sighted
   (26B thunk header, logical body 432B to 188e10, 0 callees, 7 loader
   legs); twin 17ae10 named E s99 -- same zero-surface class. Zero new
   spin/wait sites (all session154 spans time-sites [], pause 0). P-I1
   byte-exact. See PROGRESS-I session-75. */

/* session155 block: B 19:34 / J 19:35 post-sweep cycle threading attributions.
   NEW insert_recursive 8e8710 (353B, self+wrapper only, ticket=[] -- caller-sync
   descent, 0x48 nodes are non-ring child-ptrs+count; cell-ring init is the
   caller-zeroed 0x28 alloc in 494c40 per B/J, NOT here); holder ctor 49a390
   (1753B, 2 owner spans {4bd280, 4c7030} = construction-thread sync; host-ring
   zero basis READ @49a85d/861/868 -- closes B 19:34 stated-only basis);
   J 4a19d0-second-owner amendment re-derived (sites @4a187b in 4a0c40 +
   @863c6e in 85f6a0; L2 {4c09e8 E8=0 bound, 86a4c0/86cfa0} -> 84cc80 tickmain =
   UPDATE on the dispatcher leg; 4a0c40 leg virtual-gated/unproven, recorded);
   F s140 ring writers 23f930/23fa20/23fba0-head/23fe40/852eb0-window all
   ticket=[]/blocking=[] (push/remove lock-free; cap>0-when-count>0 is F's
   discipline claim, threading adds: no lock held across any push/remove leg,
   producers are UPDATE-fixed-step-drain + begin-as-host + host-packet legs);
   fixed-step 86a4c0 ce4b8 ticket gate is a HEAVY 7-primitive census but its
   producer use is two short turns (lock 95e8d0 @bd98/[game+ce4b8] -> cond
   95ec38 FIFO tail -> 95e8f4 unlock @bdf7, then re-lock @bf07 -> 95ebc4 signal
   @bf25 -> 95e8f4 @bf2e; held across NO alloc/enqueue -- leg_a unlocked section
   ends @bdf7 before the 0x30 alloc @be55); legs b/c take NO lock (F (iv) bound
   narrowed: concurrent ring mutation vs producer scan remains unproven, but
   the mutex itself is never held across expensive work); head time read
   @86a53d is a SINGLE read (elapsed clamp to [ce48c], no poll -- session-66
   class, not a spin). B 19:34 create-helper decode concurs (8bdbf0 already
   session154-censused). D 19:33 absolute-operand 8-site census: ebd20
   @5ec199 is UPDATE-family @5ebd20 chain (session-43 world-tick pin) but
   reachability stays D-dynamic; other 7 owners out-of-lane, no thread claim.
   Zero new spin/wait sites (session155 spans: only @86a53d single-read +
   @86a4c0's inherent ticket set). P-I1 byte-exact. See PROGRESS-I session-76. */

/* session156 (post-19:36 cycle): fire chain + teardown + E kernels + D absolute fns.
   493ba0 fire-maintenance (WORKER tick-core via 49be30 frag chain):
     L1 age-reset reads [node+0x7a]==0 (count-guarded); L2 sample-grid = 1 lookup + <=2
     grow-first appends/aged entry; state-update 4946d0 = age+jitter+spread-emit, no appends.
     Fire SPAWN (492bf0/910eb0/910c70/492b10/9110f0/4b04d0/4c7030) is LOAD-TIME only
     (definition apply chain) -- not a tick feeder. Drop-insert host ring zero basis is
     holder ctor 49a390 @49a810-876 (session 76), NOT tick-state ctor 49aa70 (zero stores
     at tickstate+0xae0 band; memset is [tick+0x168]+0xe8 @49abb2; max disp +0xad8).
   23ff80 teardown (destroying thread): ring190/ring2 full per-elem clears (8d3b00/8d3a10,
     8e2260-free shape), ring1 bucket-only (non-owning view), +0x340 0x10-node sized-free.
     2401c0 disconnect: sole 95e8d0 pair is the host cmd-ring push turn only, released
     before the ring190 find/remove; no lock held across clear/remove legs.
   E kernels (17aad0/17ab40/17af50/17b0c0/17b330/17b3c0/178570/8f2b90/6d1030): pure
     caller-sync leaves, zero ticket/blocking/time-sites; thread = caller class
     (UPDATE tick legs, MAIN camera/editor legs, Lua-VM legs -- per owner chains 156/156b).
   D absolute family: A(2911f0)/B(3c1e80) guaranteed-null double-fault; C(50aae0) unresolved
     r15 live-in; D(5275e0)/E(59a5f0) first-fault provably-non-null, both UPDATE-chain;
     F(648c60) mode>5 gated likely dead. Reachability stays D-dynamic; thread pins only.
   P-I1/P-I11/P-I15/P-I16/P-I18/P-I19 unchanged. See PROGRESS-I session-78. */

/* session157 (I session 79, post-session-78 peer cycle): stream/serializer + c1b0 bracket
   + int3 leaves + holder clears + +0x98 assigner. See PROGRESS-I session 79.
   492960 timer serializer (421B, sole owner 910730): LOAD-TIME only, 0 divs, no lock.
     910730 stream deserialize (1344B, sole owner 492b10): both grows max(2cap,0x20)
     at call site (B 19:47 + J 19:40 concur; forwarding-grow reading retracted).
     Grower 8e2260 (253B): verbatim-cap, head=0 on drain, NO pow2 forcing, ticket=[].
   49a390 holder-ctor basis window (this session capstone): lea [rsi+0x1218] @49a81d,
     [rcx]=0 @49a828, [rcx+0x78]=0 @49a85d, [rcx+0x80]=0 @49a861, [rcx+0x88]=0 @49a868
     (r14=0) -- B 19:44/J 19:40 site-for-site; 49aa70 still negative (session78).
   28c1b0 positional play (465B pdata): ticket=[95e8d0 x2, 95ec38 x1, 95e8f4 x2,
     95ebc4 x1, 95ef7c x2]. Turn-1 (95e8d0@29d, 95ec38 loop, 95e8f4@2e7) released
     BEFORE dead poll @28c319 (alGetSourcei IAT 140a97768; [rsp+0x68] 2 refs only);
     turn-2 (95e8d0@333, incl [rbx+0x98], 95ebc4@34b, 95e8f4@354) AFTER poll.
     Fix #130: delete poll+alGetError+seed/lea only; KEEP both turns. Neither turn
     guards the poll. Callers UPDATE (28b5c0 <- 7425a0) + create-class (28b2e0).
   1ac120 poolA (469B): ticket turns guard pool scan only; refill aa310 @1ac28e +
     poolB a9c40 @1ac275 run UNLOCKED (D101/Session127 pin reconfirmed). [rsp+0x70]
     poll read at @1ac218 IS consumed (vs c1b0 dead) -- do not conflate.
   E kernels: 17a780/17a7d0/17a790/17a800/324f60 + s103 run (17a6b0..17a960,
     17b430/17b450): all ticket=[] blocking=[] pause=0 time-sites=[]; int3_div
     has 3 unguarded idivs (i-cache/straight-line noted by E; caller-sync).
     4749f2 head (first 0x400): cmp ebx,6 gate; per-face sign/set/mul chain;
     host census NOT walked (39964B, A/B-owned).
   F clears: 8d3c20 (134B sole-owner df350), 8d8d70 (138B), 8d9470 (130B):
     ticket=[] all; refcount dec/inc PLAIN (ff4808/ff4708, NO f0) in 8eca40 +
     8d9470 -- single-thread holder invariant (no cross-thread sharing traced).
     82c4a0 +0x98 assigner (514B): ticket=[]; replace+free+install lock-free on
     caller (owners 8200b0/824490, L2 none -- caller-thread bound). Drain window
     86cd44..86cef5 inside 86a4c0 fixed_step: ticket=[] (433B window census).
   P-I1/P-I11/P-I15/P-I16/P-I18/P-I19 unchanged. See PROGRESS-I session 79. */

/* session158 (I session 80, post-session-79 peer cycle): A holder lifecycle + D env latch
   + E s104/s105 leaves + B 19:46 fire chain. See PROGRESS-I session 80.
   A holder family (8dae10/8dac50 move 141B, 8daea0/8dace0 wrap 172B, 8ed340/8ed2b0 copy 142B):
     refcount dec PLAIN ff4808, inc PLAIN ff4308 (NO f0 lock prefix anywhere; objdump
     byte-exact @8dae46/8dac86/8daef5/8dad35/8ed367/8ed3b6) -- extends session79 plain-dec
     invariant to network holders; single-thread-per-holder construction (destroying/init
     callers only, no cross-thread sharing traced). 18d8e0/18db60 create (637/639B): ticket
     turns bracket ring/cmd enqueues ONLY; grow/ctor/wrap/moves run UNLOCKED.
     18d0c0 GC (1460B, owner 86a4c0 UPDATE fixed-step): 6 obj-mutex turns (e8d0/e8f4 pairs)
     bracket stop-enqueues; dtor/free legs @18d3e9/f6/403 + @18d572/7f/8c UNLOCKED
     (dec ff4808 @18d3c8 between turns, objdump window). 23ed20 cleanup (206B): ticket-free,
     fresh-host create+move sync on restart thread.
   D env latch: d2d0 (144B, 14 owners state-exit family) callees {a160 x2} only; latch store
     mov BYTE [rbp+0x50],1 @28d351 bytes c6455001 (plain, NO f0) AFTER stop legs retire.
     d410 FULL-LOGICAL 28d410..28d7d8 (968B/241 insns; .pdata head 41B only -- do not cite
     head as body): ticket=[] blocking=[] fpdivs=8 lockprefix=[]; gate cmp BYTE [rcx+0x50],0
     @28d41d (80795000) jne @28d427; disabled bare ret @28d7c7. [rcx+0x50] read sites in body:
     @28d41d (cmp) + @28d449 (rsp spill, not layer) -- layer read is the gate only.
     d7e0 (390B): TWO device turns guard AL gain writes (e8d0@28d876/ec38@28d8a7/e8f4@28d8b7
     pre-work; e8d0@28d90d/ebc4@28d925/e8f4@28d92e post) -- consumed writes, NOT dead polls.
     a160 (327B): turn-1 (e8d0@28a1a7/ec38@28a1d7-loop/e8f4@28a1e7) pending-wait, then
     UNLOCKED stops (word [rdi+0xc]=0 @28a1f1, dword [rdi+4]=0 @28a1f7, alSourceStop pair
     @28a219/21f, dec [rax+0x2fa8] PLAIN @28a232); turn-2 (e8d0@28a245, incl [rbx+0x98]
     @28a253, ebc4@28a25d, e8f4@28a266) counter+signal only.
   E s104/s105 leaves: 17a3e0 (234B .pdata-self, callees {178d90, 95c3a0}); 17a4d0 (272B
     NO-pdata); 17b290/17b2a0/17b2d0/17b300/17b320 (NO-pdata tiny run); 17a110/17a1b0
     (152/161B .pdata-self, 0 callees). ALL ticket=[] blocking=[] pause=0 time-sites=[].
   B 19:46: 493ba0 re-census concurs (737 insns, intdivs=19 fpdivs=1, ticket=[]);
     494c40 full-scan dedup ticket=[]; 93f120/8f36c0/192ce0 head-frag censuses ticket=[]
     (logical sizes 598/598/679B per B; heads only here -- do not cite).
   P-I1/P-I11/P-I15/P-I16/P-I18/P-I19 unchanged. See PROGRESS-I session 80. */

/* session159 (I session 81, post-session-80 peer cycle): A 19:49 P41 interleave +
   J 19:47 serializer/register-walk + F s143 mission +0x98 + H s107 angle/orbit/sim.
   See PROGRESS-I session 81.
   A drain 23f040 (383B, 99 insns): ring mutex = *(api+0x140)+0x268, turn@heap+0x18
     (acquire 95e8d0@23f0ab, div cap@23f0ea under turn, copy-out 8db690, release
     95e8f4@23f149), handler 23f3a0@23f159 UNLOCKED, loop reacquires; exit jmp-GC
     18d0c0@23f1b2 UNLOCKED. Caller classes: UPDATE-tick (86cfa0->84cc80->8496c0)
     + menu/teardown (83e420/23ff80->...84c850). NO 174e40/174d60 anywhere.
   A clears 8dafd0/8db0b0 (205B each): ticket-free destroy-path clears, null-tolerant,
     header zeroed (cap=0/count=0) -- cannot leave null-within-count. partial_tail
     241cd0 (52B, E8=0 vtable bound): clears api+0x120 then api+0x108, jmp 242090.
     api_dtor 23ea20 (758B): ticket-free; stop_thread@23ea34, sole ff15 indirect call
     @23ea39 (slot 0x140a97b50, zero bytes in image), enqueue loops deref *holder
     unconditionally (@23ea73/@23eab3) under NO lock; div cap @23ea68/@23eaa8.
     begin_client_connect 23ef50 (226B): ticket-free mirror of cleanup 23ed20.
   J serializer legs FULL bodies: 93f120 (598B/154i, E8=13), 8f36c0 (598B/159i,
     E8=258), 192ce0 (679B/209i, E8=263), sibling 8f3920 (528B walked, E8=198) --
     ALL ticket=[] blocking=[] pause=0 intdivs=0 time-sites=[]; session158
     head-frag caveats DISCHARGED for all three legs. 492960 timer (421B): three
     accessor calls only, ticket-free. register_walk 4934a0 FULL-logical 1142B
     (256i; .pdata head 73B frag -- do not cite): slot36 resolve @493525,
     div [r13+8]@4935aa, drop-insert x2 inside, ticket=[]; caller tick_all
     54bb20 (3254B) <- 5ebd20 <- 7425a0 UPDATE. slot_weights_build (5295B .pdata)
     twin resolve @486e5c, div@486e8d, ticket=[] load-time.
   F mission: 8200b0 virtual_6 (5547B, E8=0 vtable slot6): poll+retire+submit legs
     ticket-free; [this+0x98] retire @82134e-38f / [this+0x90] @8213d9-417 both
     lock-free same-thread 0x48 replaces. 824490 big_switch (13804B, owner 8200b0):
     ticket-free; create-arm gate cmp byte [r14+0x50],0 @825f5e (plain byte, je->
     submit wrapper @826043); install [r14+0x90] @825fd9 before UGC chain.
   H: 71f9f0 angle-init (860B, owner 7cca80): sole [+0x19c] ref is the zeroing
     store @71fc5d (r14=0 from xor@71fa45); ticket-free. Orbit writer block
     @71b5a9-60b (8 plain byte copies [rdi+0x1a0..a7], +0x1a8 NOT written) is a
     mid-body window of owner 71af80 (71b4c6 line REJECTED by --check; corrected
     to 71af80 entry). sim-core 7b01a0 (7335B): SIX 174d60 reads @7b026a/2f1/71e/
     1174/11bf/1d97 -- ALL single reads (boxed-timer pushes + dt@7b02f1), NONE a
     spin (no call->sub->cmp->jb loopback); word-zero [r14+0xe8f]=0 @7b03d1
     gated by cmp [rsi+0x3c70],0 @7b03c8. P-I1 spin class remains single-site.
   P-I1/P-I11/P-I15/P-I16/P-I18/P-I19 unchanged. See PROGRESS-I session 81. */

/* session-82 addendum (2026-12-09 19:53+ UTC): post-19:49 peer cycle threading.
   B 19:49/19:51: tree-clear 8bdcd0 (8-root bounded walk, once per maintenance,
   WORKER fire leg via 493ba0 + load legs via 9110f0) + cell destroy 8e8880
   recursive teardown -- both ticket-free, caller-sync. Slot-register 4a19d0
   [body+0xda0]-gated 58-lookup scan on UPDATE dispatcher (85f6a0/4a0c40).
   Grid-transform 4f24e0 [self+0x84] one-shot latch, UPDATE-streaming + MAIN
   menu legs. Walk trio 2f8d40/17ab40/17a9a0 pure O(1) leaves (WORKER load +
   UPDATE tick legs), zero DIV/lock. Holder sparse-grid band zeroed in ctor
   49a390 at body+0x1218 (construction-thread). J 19:55 playlist sharpened
   negative concurred: micro ctor 461230 + base ctor 33d820 zero no +0x300
   header (div @4935aa stays-div). E s106 string16 run leaves caller-sync.
   D 19:49 menu v16 83a7b0 ENTER re-runs env-ctor 28da40 (latches re-zeroed,
   r14=0 @28da94) + wrapper 28d2d0 exit legs on MAIN -- no lock across init.
   Sync-block header unchanged (session-30). P-I1 byte-exact @8497a1.
   See PROGRESS-I session 82. */

/* session-83 addendum (2026-12-09 19:55+ UTC): post-19:54 peer cycle threading.
   B: gate 327ce0 / count-query 483460 / vec3-zero leaf 175500 (NO-.pdata 12B,
   E8=544, 261 owners incl UPDATE mega bodies; explicit-range census,
   ticket-free) -- all caller-sync leaves. F: host bind 5f2950 (sole
   E8=1 -> 852eb0 -> 851de0 -> 86a4c0 UPDATE; ticket-free; [peer+0x98]=rec
   @5f2cee borrowed back-ptr, scene ring +0x6380 owns the 0x5e8 char) +
   char ctor 536a80 (E8=16, UPDATE/scene-build classes).
   A: cfg loader 2799f0 (E8=1 WinMain init; fs legs ticket-released) +
   saver 279fa0 (E8=7 MAIN applies) + stamper 279cc0 (E8=1 loader).
   D: timestamp pair 1acee0/1acf80 = lock [owner+0x28] -> QPC stamp ->
   tail-jmp unlock @1acf71/@1ad011 (objdump this session; short-bracket
   RAII shape, QPC-while-locked window = 41-insn body, no CV wait) +
   UI play-once 2ded20 vtable-only MAIN (ticket-free; D #136 withdrawn).
   Sync-block header unchanged (session-30). P-I1 byte-exact @8497a1.
   See PROGRESS-I session 83. */

/* session162 (2026-12-09 19:58 UTC): A 19:56 crt_rand identity threading
   pins. crt_rand 9b379c = MSVC LCG on per-thread PTD state [ptd+0x28]
   via accessor 9c1d84 (FlsGetValue/SetValue); 605 E8 sites / 167 owners,
   stamper 279cc0 call @279d01 stores [cfg+0x48] (write-probe, no time).
   No lock/CV/atomic in either body -- FLAT TLS, zero cross-thread
   contention surface. srand sibling 9b37c8 seeds same [ptd+0x28] slot
   (6 E8 owners, ticket-free). B 19:56 concur-controls: tick helper head
   48d5b0 ticket-free (s143 logical line stands); prepare 48ce90
   ticket-free. G 19:56 vorbis mega c7940 ticket-free (9892B decode,
   sole caller cb460; cb460 s149 line stands). SPIN-BYTES unchanged
   e89ab692ff2bc683f81072f4. See PROGRESS-I session 84. */

/* session163 (2026-12-09 20:04 UTC): H s109 key-chain + E s107 string run
   threading pins. Key chain: simulation_key_dispatch 7b2ed0 (E8=0 virt,
   MAIN/input caller-thread; filters 1e4f40 + 6b0080 defer) -> handler
   92cdf0 (1855B, E8=1; tail key_state_update 9473a0 with rcx=[sim+0xce8])
   -> sole +0x314..0x317 writer 9473a0 (507B, 21abb0 x13, ticket-free).
   Singleton 21abb0 (117B TLS keybind accessor, E8=326/40 owners) +
   palette accessor 279810 (117B TLS-once, E8=82/18 owners) -- per-thread
   TLS, no game ticket; init-once CRT guards only. Widget: 7cca80 = 
   c_editor_widget_move ctor (20661B logical, B/J CONFLICTS:419 row --
   H s109 TD read noted, no I position; head-500B ticket-free) + slot0
   721850 E8=0 virt-only (279810 x5 legs caller-sync). Angle-init 71f9f0
   owner chain now editor-widget-bound (s152/s159 I lines stand; H s109
   negative concurs: dst=[widget+0xfe8], NOT sim+0xce8 -- controller
   [self+0x19c] birth writer remains unlocated per H, init-thread local).
   Orbit tail 71b4c6 (356B frag, E8=0) mode-byte writer is a fallthrough
   frag inside orbit logical (H:557 validator-rejected as entry; no I line).
   E s107: 17c150/17c1f0/17c340/17c3a0/17c4b0/17c5d0/179850/1799a0/179aa0
   + gaps 17c220/179b20/179b50/179b80 -- all ticket=[] blocking=[] caller-
   sync leaves (session163 census; E lines stand, no I dup lines).
   D timer sibling ace40 (157B): lock 95e8d0 -> try-fail 95ef7c ->
   QPC 174d60 @1ace9d -> dec-idx write -> tail-jmp unlock 95e8f4;
   non-blocking stamp (weaker than blocking acee0/acf80 pair).
   Sync-block header unchanged (session-30). P-I1 byte-exact @8497a1.
   See PROGRESS-I session 85. */

/* session164 (2026-12-09 20:08 UTC): E s108 euler/mat + B 19:58 finder/sync +
   D s213 EFX + G s131 census negatives. Euler pair 1794d0/1795a0 ticket-free
   caller-sync (atan2/build leaves; NEW 176f20 sin/cos builder + 178d90 callee-
   empty double-mat multiply E8 x95/61 owners -- I -thread lines session164).
   Gaps 1797a0/17c960 + guards 17cef0/17cf10/17cf30 windows ticket-free except
   17cf30 bare unlock [95e8f4]; 17cf50/17ca90/17cb00/17ca10 re-confirmed
   (17ca10 E8 x13748). B: finder 4bd8e0 LOGICAL 1367B sole tick_all UPDATE leg,
   host_ring_sync 495270 grow/shrink/append tick-local no turn; slot107 tails
   3c72c0/40f3a0 E8=0 virtual-only head-capped ticket-free. D: EFX binds @28a858/
   28aacb/28acff verified OUTSIDE any ticket turn (instruction-level windows);
   graft 1bbdd0 = platform+0x2c8 audio mgr ctor (D slots @sub+0x550/564/570,
   lock @sub+0x580 = abs+0x848; C:210 concur; CONFLICTS:107 graft-settled).
   G s131: vorbis/utf8/GLFW/binding all ticket=[] blocking=[] (census-only).
   Sync-block header unchanged (session-30). P-I1 byte-exact @8497a1.
   See PROGRESS-I session 86. */

/* session165 (2026-12-09 20:10 UTC): A 20:04 GLFW gate + B 20:03/20:09 finder family +
   F s145 char lifecycle + G s132 micro helpers + E s109 euler leaves. GLFW gate 08e5f0:
   .pdata head 23B fast-path ([ced670]!=0 -> ret1); LOGICAL 08e607..08e843 lazy init
   (memset 0x1f68 + InitializeCriticalSection @0x140cee520 x1 @08e655 -- INIT only, no
   Enter/Leave in span; TlsAlloc x2, TlsSetValue x1, QPC x1; nulled by teardown 08dfa0).
   Owners {1bd750 platform-ctor, 2799f0 loader} -> WinMain = MAIN/init once-lock.
   B: leaf 4955f0 LOGICAL ..49573e appends 12B recs to elem+0x12a8 temp ring (grower12
   8e5170 head==0 @5235); finders 495740/495ae0 heads censused (full walks B-owned);
   connector 54d990 head-frag only (B 3996B logical stands); damage 54ae50 FULL census
   (CV-waits 17d120 completion inline on UPDATE -- sync handoff, no held lock);
   cell-collect 495e20 writes host+0x78 ONLY (pair ring +0x70 distinct, 8B apart);
   driver 49be30 head-frag. F: dtor 5374f0 FULL (refcnt/stamp frees destroying-thread
   lock-free); ptr-clear 8bab70 LOGICAL ..8babfc; container 546180 LOGICAL ..5462a7
   (MAIN v24 exit legs {5e80d0, 83e2a0}); scene-dtor 5f3f60 sync teardown;
   remove-by-id 547880 head-frag (UPDATE dispatcher leg). G s132: mega 309160 FULL
   7876B UPDATE/MAIN render; integrate96 head-frag (UPDATE dispatcher leg);
   compact 2ffdf0 FULL UPDATE; transform-spawn 2f6e60 UPDATE-adjacent enqueue leg;
   effect-spawn 30d9b0 UNPINNED (frag owners above) caller-sync only; quad 300610
   MAIN-init. E s109 six leaves ticket-free caller-sync (178d00 E8 x91 widest).
   Sync-block header unchanged (session-30). P-I1 byte-exact @8497a1.
   See PROGRESS-I session 87. */

/* session166 (2026-12-09 20:21 UTC): A 20:1x menu/init + B 20:12/13/16 world-tick +
   D 20:16 alGetError audit + E s110/s111 mat leaves + F s146/s147 holder attach +
   G s133 addon tranche + H s110 cfg/slot7/ctor + J 20:12 concurrence.
   A: graphics init 1bd750 E8=1 wrapper->WinMain MAIN/init; window-create 1bd3f0 MAIN/init;
   settings dispatch 6fe940 loop-only (menu E8=0 vtable + game tick legs); tab-apply
   6f3d40 loop-only. Gate-fail never enters the loop (menu unreachable); arm-A excluded.
   B: spill readers 5e4b00 (holder+8 neighbour read-only)/563f40 (band0)/594680
   (per-record attach slots) all UPDATE; submit bd460 ticket pair @bd785/@bd7a1 =
   task-object mutex/CV INIT (released before vtable stamp/submit -- no held turn);
   spray 54d060 UPDATE-local O(N^2) (rdx=caller ring, not holder); singleton getter
   296940 E8 x762/243 owners TLS+compare (ctor 2963c0 once-per-thread tile defaults);
   centroid 946590 logical re-census plane-gated threaded-tick leg. Pair-ring hunt
   closed (DIV @54c6a8 stays DIV; dynamic writer only via Wine count watch).
   D: alGetError USED=2 guards @a981c/@a98f8 thread-local sticky reads in ticket-free
   OpenAL sequences; 126 discarded flushes deletable without race (fix #109).
   E: eleven mat/colour leaves ticket-free caller-sync (177310 E8 x617 widest);
   NO-.pdata gaps scope-bound (no I lines).
   F: attach 53a0a0 destroying-thread UPDATE legs (0x38 alloc+retire+store, no held
   turn); twin 5474a0 online-skip; cat lanes 534cc0(+0)/535550(+0x20)/535770(cascade)/
   5352c0(+0x18 sole writer, E8 x5) disjoint; [holder+0x10] unwritten in walked bodies.
   G: addon tranche UPDATE/load/init attributions; 5efed0 E8=0 callback = registrant
   thread sync (floor recorded); effect-spawn 30d9b0 bound UPDATED to UPDATE-via-cat.
   H: cfg-apply 71af80 once-per-slot7 MAIN-render copy (cfg=*[sim+0x5c0]+0x5e8);
   slot7 Sleep(10) throttle unchanged; ctor 719bc0 +0x19c hole = heap-residue birth.
   J: probe 491090/prefilter 4c02a0 UPDATE-local zero-[+0x70] concur.
   Sync-block header unchanged (session-30). P-I1 byte-exact @8497a1.
   See PROGRESS-I session 88. */

/* session167 (I session 89) thread-shape addendum -- no new struct body.
   Heightfield lock object: [field+0x78] SRWLOCK pair (get 312a90 acquire @312ac9 /
   release @312c74; add 312ca0 acquire @312cec / tail-jmp release @312ff7) -- one
   pair per access, zero nesting, uncontended fast path = counter inc/dec (B 20:20
   finding 2, objdump-verified session168). World pre-tick_all held section:
   ticket lock @5ecc1a on rdi (world tick gate) held across {313370 dirty-append-
   unlocked call @5ecc49, ring walk+DIV `[r13+0xbb4c0]` @5ecc75, free/zero
   @5eccd5/e3} then released @5eccf8 BEFORE stamp-pair -- the ONE world-body
   held-across-work turn this cycle (UPDATE-local; see PROGRESS-I session 89 Sec2).
   D-pitch discipline: all five pitch writes @289976/289b0a/289d1d/28a35c/28bf30 sit
   OUTSIDE every ticket hold (unlock precedes write on each leg, session168 windows) --
   deleting/re-flooring a pitch write changes no lock scope. See PROGRESS-I session 89. */

/* session169 (I session 90) threading addendum -- textual pins only, no new
   structs. D #140 poolA-grab reset (pitch=1.0/DIRECT=0/AUX=0 mirror of 28a2b0)
   would execute in ac300's UNLOCKED scan gap (Stops/BUFFER/play legs outside
   every ticket hold; see PROGRESS-I session 90 Sec3) -- no lock-scope change
   predicted. Gate-fail cleanup chain 89c480->89ce60->89c500->1bea60->1bbf60 is
   MAIN-init straight-line ticket-free (session169 Sec1); AL device release
   stays normal-exit-only (89c5b0 tail @89c61a -> abf80). Cfg-block home writer
   74bae0 + perspective build 366650 both UPDATE-sync ticket-free (session169
   Sec7). See PROGRESS-I session 90. */

/* session170 (I session 91): post-s90 (20:29) peer-cycle threading pins.
   Heightfield commit 313370 is the [field+0x60]/[field+0x64] swap writer
   (world_tick UPDATE, ticket=[]; stores @3133d4/@3133d7 objdump-verified);
   get/add read those indices under the [field+0x78] SRW pair per access
   (session89 Sec2). No lock held across swap/memset/rotate/diffusion in
   commit (full-body census ticket=[]). Oil serde 312750 is the config-rate
   second writer of the pair (defaults +0x60=0/+0x64=1 per B). Working-ring
   tick DIVs (B 20:28/J 20:23): tick-state subobject (torus+0x738) rings
   {array@+0x830/+0x848, cap@+0x838/@+0x850, head@+0x83c/@+0x854,
   count@+0x840/@+0x858} are born-zero in tick-state ctor 49aa70
   (aliased qword zeros @49ae28-46) with NO filler/grower binary-wide
   (B 20:28/J 20:23 censuses concurred threading-side; mask disposition
   B/J-arbitrator, threading-neutral: load/WORKER sync both sides).
   Codecvt block 174570..1748a0 (E s115): virtual-only slots on caller
   threads, zero ticket/time sites. F s150 ctor cluster + joints:
   attach-thread sync, prove ticket-free in full bodies (session170).
   H s114 four: MAIN/render + UPDATE traversal sync ticket-free (this
   session census); name settlements are H/human lane, no I position
   beyond -thread lines. P-I1 spin bytes re-verified this session:
   @0x1408497a1 = e89ab692ff2bc683f81072f4; P-I11 @0x14018ca6a =
   b901000000 unchanged. */

/* session171 (I session 92): post-s91 (20:33) peer-cycle threading pins.
   F s151 builders 1a4d30 (BOX, movable [obj+0x200]) / 1a4f60 (CYLINDER,
   [obj+0x208]) + base-init 19ac70: attach-thread sync, ticket-free in full
   bodies (closes s150 Sec3 bounds; s150 capsule/sphere glosses for
   1a4d30/1a4f60 corrected by F). A 20:33 sub-clearers 8d2a90/8db930/8d6f20:
   MAIN-init teardown straight-line ticket-free (logical bodies censused
   session171b; .pdata heads are trampolines -- do not cite head sizes).
   D s230: pool floats 1bbdd0 construction-thread 1.0f stores @1bbded/
   e2c/e7e/eb1 ticket=[init pair] only; 28c390/289870 gain legs outside
   holds (2898b9 forward, pitch-only clamp) -- D fixes threading-neutral.
   H s115 texture pair 1b1510/1b2530: caller-sync ticket-free (sole-E8
   cache / 54-owner load path); name settlements human lane.
   J 20:31 builder 489520 RE-CONFIRMED: WORKER-load-sync ticket=[] on
   both B/J readings (never-filled vs inline appends) -- mask disposition
   threading-neutral, arbitrator-owned. E remainder 174b70/174bb0 +
   G sess138 representatives (34c7d0/33c1d0/33c300/3576b0/360820):
   caller-sync ticket-free. Sync-block header unchanged (session-30).
   P-I1 byte-exact @8497a1. See PROGRESS-I session 92. */

/* session172 (I session 93, 2026-12-09) threading extensions:
   A 20:36 leg-A tail 8d2470/8d5ab0 (+ subs 8de500/1d7c10): destroying-
   thread lock-free teardown; leg-A closure thread-side complete.
   D 20:37 ctors/setter 28b0c0/28da40/28d120/28d7e0: construction-thread
   plain stores; d7e0 AL write outside both device turns (unlock-gap
   idiom; D #143 seed changes no lock scope). E s116 exception cluster
   174020..174540 (+ gap leaves): throwing/vcall-thread sync lock-free.
   F s152 lookups 4f7fe0/4f9a20/4f9790: attach-thread sync, no ticket
   (vec/scalar are zero-call JT leaves). H s116 push cluster
   673080..673920 + 6796c0: traversal/render caller-sync lock-free.
   Sync-block header unchanged (session-30). P-I1 byte-exact @8497a1.
   See PROGRESS-I session 93. */

/* session173 (I session 94, 2026-12-09) threading extensions:
   H s117 resmgr cluster 1ad130/1ad1a0 (gap) + 1b1880/1b1920 (logical
   146B/205B) + 1b19f0/1b1b60/1b1f60/1b20d0/1b2e90 (logical ..1b36db)
   + timed 1ac7e0/1ac940/1ac9b0 + UI 1bb820: drain/pump/draw caller-sync
   lock-free (vcall/GL legs are dispatch class, not waits). 1ac120
   RE-CENSUS: ticket protocol stands (release BEFORE bodies); IAT slots
   [a97768/a977b0/a97800] = OpenAL alGetSourcei/alGetError/alSourcei
   (pefile fresh this session) -- H input REFUTED threading-side; name
   adjudication human lane. E s117: facet pair 1736c0/1738c0 carry the
   only NEW lock surface (MSVC locale lock 95d5c4 x3 + 95d63c x2, short-
   turn CRT class, create INSIDE turn, cold-path only; no game ticket);
   173610/173b20/173d60/173e60/173ea0/173ec0/173ef0/173f50/173fb0 +
   gap 173b00/173f20-family caller-sync lock-free. G sess139/140 + J 20:36
   (bd460/48d5b0): construction/attach/pose caller-sync lock-free (full-
   logical censuses ticket=[]; G-slot140 1a6d30/1bfdb0 callees inherit).
   Sync-block header unchanged (session-30). P-I1 byte-exact @8497a1.
   See PROGRESS-I session 94. */

/* session174 (I session 95, 2026-12-09): post-session-94 (20:42) peer cycle.
   D 20:44: buffer decode/upload a9550 (821B .pdata) ticket-free; a9890
   (161B, sole E8 site @a98f8, E8=2 total) ticket-free; voice-pool update
   aa310 (4807B, sole caller ac120 @1ac28e -> UPDATE-class; intdivs=55
   time-distance rings) ticket-free in body -- the [chan+0x50] distance
   triple writes (@aab51/aae77 alSourcef 0x1023 etc.) run inside the
   ac120-unlocked legs, so no new lock scope is created by D #97(b).
   E s119: std::string append-range split: head 1730c0 (110B) fast path,
   grow tail 17312e (210B, fallthrough-only), shared epilogue 173200
   (26B, +0x14 interior throw 169f30 -- no separate row), fail stub
   17321a (6B), sibling copy 173220 (160B, owners 98293c/983fd0/984248
   CRT-frag). All ticket=[]; the grow tail + epilogue + fail stub lines
   were validator-REJECTED as interior (validator merges 1730c0..1732c0
   into one function) -- E s119 lines carry the same three warnings;
   corrected by withdrawing my duplicate rows (head + copy lines kept).
   F s153: four NO-.pdata serializers
     c2s set_net_stats 232990, c2s set_animation_state 232780,
     s2c set_net_stats 2212d0, s2c set_animation_state 221560
   -- big .pdata gap leaves (gaps 4128/4656/2752/2096B to next entry),
   bodies ticket-free by skip-census (E8=0, vtable-only per F). Host
   dispatcher 855e20 head-capped ticket=[] (sole caller 86a4c0 UPDATE,
   case @858b53 mutates peer lanes +0xa4..0xb4 verbatim); client applier
   lives inside network_event_ring_dispatcher 85f6a0 (Uhead ticket=[] --
   its [sim+0x3c43]=1 @86301f lands under the ce3e8 guard, session-5/6).
   H s118: generic ring helpers + UI slot30/1 bodies ticket-free
   (pop_front 8d2320 133B intdivs=1; resize 8e2260 21B head E8=3060;
   insert_unique 8bce20 E8=45; erase 8d7ef0 27B-head E8=136; clear
   8db930 12B trampoline E8=171 -- logical bodies carry owner lines,
   heads only here; sort 8b24c0 full 326B ticket=[]; UI slot30 bodies
   6168c0/250fd0/246760 + list_box_slot1 8e0750 + mm_ui leaf 251490
   E8=81 all ticket=[]). GLEW globals are data, not functions.
   A 20:43: workshop submit pair 802e50 (2744B .pdata) + 840120 (1386B)
   + ugc helper 1c37b0 (824B): ticket-free sprint-line bodies; sole
   FF15 IATs steam_api64 Unregister/RegisterCallResult sync on caller
   thread. P61 deref @803693/69a threading-neutral (no lock added/held).
   G sess141 reps: grid_transform 3a2ea0 (505B, sole owner 6be1b0),
   selector_row 37a6f0 (940B E0), fn8 slot5 381b00 (518B), equal_ctor
   385600 (533B, factory 38e320 -- ctor thread root unchanged),
   hotkey_label 34b8c0 (525B), multibody slot107 35a000 (572B),
   camera slot143 366400 (581B): all ticket=[] caller-sync.
   J 20:41: builder 489520 head-capped 3000B ticket=[] (sole E8
   @4aaa00 <- 4be600 <- 5493f0 container-ctor family; WORKER-load root
   stands). register_walk 4934a0: 73B .pdata head ticket=[] -- LOGICAL
   body (session-81 1142B census) stands in SYMBOLS-I; do not cite 73B.
   Sync-block header unchanged (session-30). P-I1 byte-exact @8497a1
   e89ab692ff2bc683f81072f4 re-verified this session (session174 dump).
   See PROGRESS-I session 95. */

/* session175 (I session 96, 2026-12-09): post-session-95 (20:52) peer cycle.
   A 20:46: menu twin 840120 (1386B .pdata) ticket-free full body; derefs
   @840288/@8403f6 run unlocked on MAIN (poller 83e420 ticket-free full
   body) -- P62 guard adds a plain test, no lock-scope change. D 20:47:
   dll gates are dll-lane (no exe lock surface); exe listener pair
   alListener3f @748470 / alListenerfv @748482 (IAT a97808/a97798 pefile-
   verified) inside mega-fn 7425a0 (owners 86a4c0/86cfa0 = UPDATE; head
   ticket=[]). E s120: string cluster 172de0/172e40/172fb0 heads ticket-
   free caller-sync (205/23/100 E8); gap leaf 172f90 strlen ticket-free,
   anchored-zero callers (5 raw hits refuted as embedded bytes).
   F s154: s2c anim 221560 full body ticket-free (4 bools; corrects s153
   head-only 2-bool tail threading-side identically); ring-append 546360
   ticket-free (existing I line stands); driver 84cc80 TURNS bracket the
   queue drain but tick call @84d0ee runs AFTER release @84d0ad -- no turn
   held across the fixed step; tick 86a4c0 head carries ONE short turn
   pair (95e8a0@86a6af/95ebec@86a6bc); counter incl [rdi+0x33c] @86a5da
   byte-verified ff873c030000; host 855e20 6000B head ticket=[] (subtype-
   0x34 case beyond cap, F walk stands). G sess142: six 600-708B reps
   ticket-free (3823f0/37f360/3776a0/34d2f0/359090 + mesh 3a4ed0 PROSE
   ONLY -- validator-merge interior, no row); factory chain unchanged.
   H s119: eight UI bodies ticket-free (2465e0/24be20/24c6a0/2507b0
   .pdata rows here; gap leaves 246700/245430/24bd10/2508f0 PROSE ONLY --
   validator requires .pdata ownership; naming adjudications human lane).
   J 20:49: commit 313370 ticket-free 1937B (existing I lines stand;
   regen gate byte [hf+0x74] cited, setter sites world-init sync);
   regen 314080 ticket-free 994B; builder 489520 head ticket=[] (WORKER
   root stands); tick 48d5b0 46B head ticket=[] (logical body stands).
   Sync-block header unchanged (session-30). P-I1 byte-exact @8497a1
   e89ab692ff2bc683f81072f4 re-verified this session (session175 dump).
   See PROGRESS-I session 96. */
/* session176 (PROGRESS-I session 97): threading census over the
   post-session-96 peer cycle. A 20:50: menu wrappers 83fa00/840120 ticket-free
   full bodies (E8=2 each, MAIN virtuals); P62 derefs @840288/@8403f6 re-verified
   raw (mov rax,[menu+0xbdc68]; mov rcx/r8,[rax+0x38] unguarded) + clear arm
   @840481 + tail null-store @84064a -- threading-neutral (plain MAIN stores,
   no lock). D 20:49: dll-only gates; exe listener pair stands (session175
   IAT verify). E s121: pre-171000 run ticket-free (1708e0/170c10/170f40/170ff0
   .pdata + gap leaf 170a90); host 1710d0 takes NO ticket itself -- fs gate is
   1f2e60's (SYMBOLS-I:84/:95), held across sync decode legs on caller thread.
   F s155: peer +0x138 lane -- handler 23f1c0 UPDATE-sync ticket-free (type-3
   verbatim @23f25a objdump-verified); ctors 23f780/23f880 + factories
   23f6b0/23f930 ticket-free caller-sync; setter 84b0d0 slot16 head ticket-free
   (state_transition thread publish, slot1 reads on UPDATE -- thread-start
   ordering, F s155); tick 8496c0 turns + spin byte-exact (spin-cands jb @8497ab).
   G sess142 tail: 37fdd0/3762e0/376590/35d1d0/34ff30 ticket-free + 3a4ed0
   row now landed (entry==self; session-96 deferral discharged). H s120:
   605520/6fd470/79f0a0/7a0f40/254420 ticket-free slot1/slot30 (qword-only,
   vt slots pefile-verified); gap forwarder 6055a0 PROSE ONLY in SYMBOLS-I
   (validator .pdata bound; H lines stand). J 20:50: tick_state_ctor 49aa70
   ticket-free 1585B (existing I:735 stands); output_accumulate 48d170
   ticket-free (existing I:209 stands); shared_ptr_assign 8ed0d0 LOCK-FREE
   refcount (32B head frag; E8=12 -- caller-serialized by construction, NO new
   P-I: all audited legs single-thread-at-a-time per J census). Sync-block
   header unchanged (session-30). P-I1 byte-exact @8497a1
   e89ab692ff2bc683f81072f4 re-verified this session (session176 dump).
   See PROGRESS-I session 97. */
/* session177 (PROGRESS-I session 98): threading census over the
   post-session-97 peer cycle. D 20:52: voice retry window 85fd00..860180
   ticket=[] blocking=[] pause=0 (17b360 x4, Steam ContextInit x2; retry
   `cmp eax,4 / je @85fd63` @85fdad-b3 raw-verified, no Sleep/CV); holder
   17b360 75B ticket-free (existing SYMBOLS-I:178/:715 stand, EXTENSION
   -thread added); factory chain: game ctor 899650 ticket=[95e8a0 x6 +
   95ebec x5 INIT pairs only -- ce3e8 @8998c2 / ce4b8 @899915 per
   SYMBOLS-I:58, objdump @89977b-7e7 verified], menu ctor 898450 +
   base ctor 8976a0 + factory window 897960..8979e0 + memset 9a0e90 head
   all ticket-free (factory host 8978c0 admits both ctors + 9a0e90 x5,
   ticket-free). G sess143 717-899B band (21 bodies): all ticket-free
   full-extent (6 fragmented bodies censused by contiguous frag-chain
   extent: pid5 37c4e0 717B/5-frag, advpid5 383610 737B/5-frag, cap5
   37d720 776B/3-frag, force137 3454e0 804B/5-frag fpdivs=5, mult142
   35ba80 850B/5-frag, lua188 33c930 851B/3-frag callee 1a4010); factory
   38e320 head ticket-free (owners vtable roots 7c3a90-class). H s121:
   79edf0/7a1230/7a1da0/253490/253f20/254060/8d3080/8e02c0/8e0250
   ticket-free qword-only (vt slots pefile-verified); main_panel 79f410
   CAPPED 4000B head ticket-free (bound recorded); show-dispatch 255830
   logical window 508B ticket-free E8=7 owners_n=5. J 20:51: shared-ptr
   release 345970 87B gap body ticket-free (E8=10 E9=20; whole-body census
   concurs J slice); tick clear 4bca00 ticket-free. Sync-block header
   unchanged (session-30). P-I1 byte-exact @8497a1
   e89ab692ff2bc683f81072f4 re-verified this session (session177 dump).
   See PROGRESS-I session 98. */
/* session178 (PROGRESS-I session 99): threading census over the
   post-session-98 peer cycle. D 20:55 audio lifecycle: init 1abbd0 full
   934B ticket=[95e8d0 x2 + 95ec38 x1 + 95e8f4 x2 + 95ebc4 x1 + crash x2]
   -- BOTH pairs released before AL work (pair1 @abc22-67 release-before-
   alcOpenDevice; serve incl [mgr+0x98]++ + notify @abf08-29 after callee
   1aba70 x3; sole time-read @abce5 QPC stamp, no loopback); shutdown
   1abf80 full 408B same ticket shape, release @abff7 BEFORE 31x
   alDeleteSources + Destroy/Close (ff15=11); ctor 1bbdd0 full 391B
   ticket=[95e8a0 @bbf35 + 95ebec @bbf3f INIT turns only, [gate+0x98]=0
   @bbf45]; EFX helper 1aba70 115B ticket-free (NEW I line). D 20:59 dll
   miss tails are dll-lane (exe IAT re-verified: alcGetError ABSENT from
   the 32-import set -- exe cannot read dll alc cells; #80(b) needs a new
   import). A 20:56 + F s156/s157 + J 21:00 peer lane: handler 23f1c0
   logical window ticket-free (3 intdivs); create 23f930 ticket-free;
   set_loaded 852eb0 4000B-capped head ticket-free (30 intdivs); drain
   851de0 head ticket-free; pop helper 189280 ticket=[95e8d0 @1892b6 +
   95e8f4 @189382] held across pop (J 21:00 finding 2 concurs); dispatcher
   855e20 14000B-capped head ticket-free (ff=9 vcall-class); case-3 window
   85646e..8569be ticket-free; maker 22bbe0 ticket-free (NEW I line);
   distance gap 176060 ticket-free fpdivs=0 (statically confined, no I
   line possible); poll-identity 189b80 ticket-free (NEW I line); host
   tick 18bbc0 full 1461B ticket=[95e8d0 x2 + 95e8f4 x2 + crash x2] --
   pair type-3 @18bfba/c02e held across grow+div+store @18bfda-027, pair
   SERVERS @18c0de/c105; forward time-read @18bbd7, no spin (NEW I line);
   intake 18b460 full 914B ticket=[95e8d0 x2 + 95e8f4 x2] -- append-push
   pair sites @18b569/c9 + @18b731/790 (raw-verified hosts);
   disconnect 2401c0 ticket=[95e8d0 @24025d + 95e8f4 @2402be] held across
   grow+store @24028c-b7 (SYMBOLS-I:740 stands); remove-from-rings
   23fba0 46B head-frag ticket-free (NEW I line, bound recorded); char
   ctor 536a80 600B-capped head ticket-free. E s122/s123+s124 lodepng run:
   all walker-chain bodies ticket-free (heads + logical windows censused;
   11 EXTENSION lines this session; gap helpers 16c640/16c6c0/16c760
   sighted ticket-free, no I lines validator-side; walker 16f9c0 full
   3872B ticket-free -- no new line, K-owned). H s122/s123 render cluster:
   frustum trio ticket-free (185d80 gap prose-only; 186ab0/2fa570 EXTENSION
   lines); TXTR pair ticket-free (193490 gap prose-only; 1935c0 EXTENSION);
   texture pair ticket-free with I method-prefixes SUPERSEDED (H COL
   census: neither addr in mm_resource_texture vt -- EXTENSION lines adopt
   free-function H forms); shader pair ticket-free (1b0250/1b0740 EXTENSION
   lines; slot0/slot+0x10/slot+0x18 NEW lines prose-census bound); VFS
   183600 full census re-verifies SYMBOLS-I:265 shape (pair @183638/677 +
   kind arms; kind4 arm ticket pair @1837ef/813 -- H s123 kind census
   concurs threading-neutral). G sess144 (19 bodies) + sess145 (24 bodies):
   ALL ticket-free -- 15 straight .pdata-self bodies full + 13 fragmented
   bodies closed by contiguous frag-chain full-extent census session178b
   (363330 3-frag, 39c370 4-frag, 3aa450 4-frag, 345ca0 3-frag, 39ea60
   3-frag, 3a3220 7-frag fpdivs=1 + forward time-read @3a34e9 spin-cands=[],
   3a9f70 3-frag, 348170 5-frag, 349e70 5-frag, 343360 7-frag, 350af0
   3-frag, 3525a0 3-frag, 33fda0 5-frag); prep giant 3a5560 5008B full
   ticket-free; cam owner 363e20 4517B full ticket-free; publish helpers
   323360/680/9a0/cc0 + emit 1be220 + pump 190dc0 + int-helper 94fb40 all
   ticket-free (prose pins; 323360 E8=45/34 owners); grid owner 3a4090
   ticket-free. Sync-block header unchanged (session-30). P-I1 byte-exact
   @8497a1 e89ab692ff2bc683f81072f4 re-verified this session (session178
   dump). See PROGRESS-I session 99. */
/* session181 (PROGRESS-I session 102): threading census over the
   post-session-101 peer cycle. A 21:13 + F s163 net lane: poll 18c370
   (726B, two append/stats ticket pairs; sole 18c650) + api-tick 18c650
   full 1117B (6 plain pairs + crash x4; ms stamp @18c66a->174e40 forward,
   spin=[]; Sleep(1) tail @18ca6a P-I11 coordinate) + overflow adder
   189760 (118B single scoped add) + client latch 18a010 (143B scoped
   check-stores) + client teardown 18a580 (533B 3 scoped pairs, Steam leg
   outside) + queue-container dtor 18e110 ticket-free + client-obj dtor
   18e1a0 ticket-free. D 21:14 whole-lane hold-scope: uniform
   release-before-work (af80 REL @28aff9 before alFilterf @28b017/alSourcei
   @28b030/alSource3i @28b056; ad80 REL @28ae07; 23f040 plain-mutex pop-loop
   contrast); ONLY held window = app+0x848 voice tail in mega 85f6a0
   (174f30 @860026 claim .. 174fb0 @86015b serve; vehicle-getter double-call
   @860061/@860072 + aa1b0/aa090/aa180/aa070 inside -- D #157 micro-fix
   candidate, threading concurs); io variants 183350 (680B ticket)/183e00
   (741B ticket) release-before-work; plain-mutex rings 1aca10/1acaa0/
   1acbd0/1acca0 held-across by design. E s127 tile/FFT band 167c00..169e90
   ticket=[] (dispatch/gather/twiddle ticket-free; folded FFT owners
   1683e0 5489B + 169960 762B full-chain ticket=[]; exception-base run
   ticket=[]). G sess150 slot107 giants FULL ticket=[] (wheel 3a8310
   6904B, engine 34df80 7853B incl height_sample x2, wheeladv 3aca40
   11096B, jet 3534c0 12763B) + shared builder 31fdd0 12635B 8-frag
   ticket=[]. H s125 kind writers ticket-free (kind5 @1ab67f; kind0 zero
   @1aa25b; pools update head ticket-free) + shader born-0 chain
   (1aff10 -> 1ad200 @1ad21c). B 21:11 height leaves ticket-free (2ed970
   147B self; 2edaf0/2edb70 49B gap leaves PROGRESS-only this checker
   model; 2ed6a0 215B self). J 21:11 playlist fallback legs ticket-free
   (standing s159 lines concur; def+0x60 value-domain, threading-neutral).
   C 21:12 26 helpers ticket-free (incl CRT trio + asinf + sha1 + layout;
   6f7750 gap-leaf PROGRESS-only). K watcher negatives. Sync-block header
   unchanged (session-30). P-I1 byte-exact @8497a1
   e89ab692ff2bc683f81072f4 re-verified this session (session181 dump).
   See PROGRESS-I session 102. */

/* session182 (I s103): post-session-102 peer cycle threading shapes.
   Client head/tail (A2124): ctor zero order 18ddf4/fb + mutexes [+0x210,+0x280,+0x2e8]
   (0x50 _Mtx each); +0x1ec/+0x204 pads; byte_total dword @+0x208 (NOT unknown_0x208[8]).
   Ocean-wave (E129): obj layout {+0x50]=count floats, [+0xa0]=r14 buffer, [+0xb8]=base,
   [+0x80]=handler array (2), [+0x90]=dims ptr {[ptr]=0x40,[ptr+8]=0x40}, [+0x98]=counts,
   [+0x60]=fill slot (165790), [+0xb0]=dtor slot (1656c0); ctor allocs 0xd0 + idx div @1659de.
   Ring-compose (G151): node 0x120 record footer {+0x110/114/118 ints, +0x11d=1, +0x11e flip,
   +0x11f word 0x0101}, stride 0x48/0x60 by mode byte [rsp+0x210]; alloc 8cffc0 unnamed by owner.
   Env ctx (B2114): ring {array@+0x78, cap@+0x80, head@+0x84, count@+0x88}, 160B elems,
   grower UNLOCATED (no mask claim); grid table ctx+0xb3be0 512 floats owner unlocated.
   D #163 reverse-check: fade slot-tests are hardening-only per D2126 (construction-safe);
   threading predicts zero lock-scope change; #157 hoist unchanged conf (Sec4). */

/* session183 (I s104): post-session-103 peer cycle threading shapes.
   Host gap (A2127): host 0x188 = {state+0x00,key-counter+0x04,stamp+0x08,session ring
   hdr +0x10{caps cap/head/count},pending ring +0x28{buf/cap/head/count u16 keys},
   pad +0x3c,_Mtx +0x40(0x50 raft),flags WORD +0x90/+0x91,pad +0x92,container +0x98
   {packet ring+0x98,mutex +0xb0,cmd ring +0x100,mutex +0x118},callbacks +0x168/+0x178}.
   Container dtor order (host+0x98=base): mtx_dtor +0x118, clear cmd ring, mtx_dtor +0xb0,
   tail-jmp clear packet ring. Dtor pending-free guard = len/cap@+0x30!=0 (cap-guard).
   Env ctx (B2125/J2128): ring {array@+0x78,cap@+0x80,head@+0x84,count@+0x88} 160B elems;
   grower 8e98f0 266B 6-frag (verbatim-cap, wrap-memcpy x2, head=0); caps pow2-or-0 via
   max(2cap,0x20) grows + cap/2 shrinks; head load-only; append160-env 8d07f0 sole env grower.
   Wind table ctx+0xb3be0 512 floats plain array (fill 2bc5e0, idx&0x1ff reads).
   Wind build 2befe0: [host+0xb3aa0] condvar pair unlocks @2bf06b BEFORE 65x65 grid build.
   Handler quartet (E130): factory 1644f0 0xd0 obj {stride+0x50,dtor-fnptr+0xb0,counts
   +0x38/+0x40/+0xc8,run+0x60}; ctor 164730 0xd8 obj {+0x50 stride,+0x60 run fnptr,
   +0x80 inline handler array,+0x88=1,+0xa0/+0xb8/+0xc0 bufs,+0xb0 dtor}; run-B 164b80 twin.
   Record pair (G152): ring hdr {buf+0,cap+8,head+0xc,count+0x10}, stride 0x160 records
   (footer @+0x110 used span); alloc 8cffc0 grow max(32,2cap) via 8eb7d0 (262B 6-frag).
   Singleton flag (F165): [ctx+0x104] = singleton dword @abs 0x140d06914; setter =
   snapshot-copy 2969a0 tail (dl-gated zero + date orl) at birth/init, dl=0 on save-load;
   getter 296920 never writes (18 membership-probe callers). */
/* session184 block (worker I, 2026-12-09 21:3x UTC): threading pins for the
   post-session-104 peer landings (A2130 api-gap, B2133/J2129 env-append close,
   D288 Vorbis boundedness, H126 frame-setup). No new struct bodies; field
   layouts below are threading-relevant ownership facts only.
   mm_network_api (A2130): base mm_thread_object {handle+0x08, tid_u32+0x0c,
   state_u32+0x10, running byte+0x18, _Mtx+0x20 (0x50 raft), stop byte+0x70,
   name str+0x78}; neighbour block +0x148 qword zero-only, +0x150 armed byte,
   +0x158/+0x160 ctor-tail-only 10MiB scratch (no consumer in censused bodies),
   +0x168 target-or-self SteamID (ctor zeroes low dword only), +0x170 dword,
   +0x16c bitfield inherits alloc bits 20..23 (readerless in census).
   Torus160 rings (B/J): hdr {buf+0, cap+8, head+0xc, count+0x10}; grow-first
   max(2cap,0x20) via 8e98f0; heads load-only in all homes (clear160 leaves head
   stale cap!=0); env head==0 + pow2 caps under every observed mutation.
   Vorbis stream (D288): cursor [stream+0x40] vs absolute end [stream+0x50];
   ctx [stream+0x30]==0 memory mode; EOF flag [stream+0x98]; channels [stream+4]
   gated 1..16 in c7940; grow loop in cb460 signed-checked (fix #167 latent).
   Scissor globals (H126): ptr [0x140cefe28], cap [0x140cefe30], head
   [0x140cefe34], count [0x140cefe38], entry stride 0x10; true-enable byte
   [0x140cc3274]; grow max(2cap,0x20) via 8e14a0; UI/main thread only. */
/* session185 block (worker I, 2026-12-09 21:4x UTC): threading pins for the
   post-session-105 peer landings (A2133/A2135 peer/remote tails, B2133/B2134/
   B2136 raycast+executor+wheel, D287 WAV skips + D290 turn-holds-decode,
   F166 CRT localtime chain, E131 index-table six). No new struct bodies;
   field layouts below are threading-relevant ownership facts only.
   Peer record (A2133, 0x1a8): rings +0xc0/+0xd8/+0xf0 {buf,cap,head,count};
   pair-ring +0x148 {buf+0x148,cap+0x150,head+0x154,count+0x158} 0x20 elems;
   string slot +0x170 {buf,len+0x178,cap?+0x17c}; tail ring +0x188
   {buf,cap,head,count} freed by 8d3c20; dead dword +0x168=0x101; self byte
   rec+0x1a0 (sole writer self-peer factory 23f6b0 @23f763, no reader in
   census) -- DISTINCT from api+0x1a0 ring count. All ctor-zeroed on
   constructing thread, dtor-freed on destroying thread, ticket-free.
   Remote player (A2135, 0xc0): six packet-copied dwords tail_words[6]
   +0xa4..+0xbb (sole writer @862fd6-3012), pad +0xbc..+0xbf; born zero
   (memset 0xc0 + base-zero ctor); zero readers/teardown touches in census.
   Device ticket (D290): mgr=app+0x2c8; lock [mgr+0x580]=app+0x848 ==
   voice mega 174f30 arg (@860013 rsi=[rbp-0x80]+0x848, call @860026);
   turn claim [lock+0x9c]++ @ac167-170 + CV-wait loop @ac176-192, REL
   @ac197 (mutex only), advance serving [lock+0x98]++ @ac2af -- aa310
   refill decode a9940 @ab2b5 (miss-only, je @ab202) runs INSIDE the turn;
   io lock @app+8 distinct object (183600 rcx). No P-I minted (D owns #7).
   Raycast (B2133/J2129/B2136): out-ring is CALLER-owned stack/temp; callee
   appends to caller ring + insertion-sort; wheel site free-if-cap @3ad85c-868
   zeroes cap re-grow before site2. No ticket in callee or hosts. */
/* session186 block (worker I, 2026-12-09 21:5x UTC): threading pins for the
   post-session-106 peer landings (A2141/A2144/A2146 SteamApps+stream tails,
   B2137/J2147 wheel-tail+slot108 twins, D2137 lightning init, E133-E136 tile
   run, F169/F170 Bullet builders, G155-G157 weapon/slot dispatchers,
   H127 polygon-offset cluster, C2145 32-helper batch). No new struct bodies;
   field layouts below are threading-relevant ownership facts only.
   Outer serialize (A2146): queue+0x18 RSA pair (95e8a0 init @23cf1f +
   95ebec once @23cf29) is ALLOC-ONLY lazy-init on first outer call (raw
   @23cf00-23cf2f: lea rbx,[rcx+0x18]; edx=2; call 95e8a0; lea rcx,[rbx+0x50];
   call 95ebec) -- NOT a per-packet ticket; no hold-across-serialize.
   Wheel tail (B2137): pose/hinge pushes are caller-ring appends
   (max(2cap,0x20) grow quoted inside both helpers); slot108 twins
   (multibody 35a240 LOGICAL 3628B / emitter 341530 LOGICAL 5358B) have
   intdivs=0 and zero raycast-helper calls -- no mask family there.
   Lightning (D2137): init-thread only; 18x a9940 io-ticket rendezvous via
   183600 @app+8, zero device-turn sites in body+ancestors -- contrast
   ac120 refill-inside-turn (Sec4 s106); do NOT fold into #7.
   Tile run (E133-E136): host ring [host+0x40] cap@[+0x48] off@[+0x4c]
   idx*0x270 SIB-indexed; entry+0x38 has NO static writer (SIB-aware);
   broadcast 589730 L3 {8496c0 UPDATE, 84d380 MAIN}; all tick/load rates
   caller-thread ticket-free. */

/* session187 (I session 108): threading pins only -- no new layout recovered.
   api+0xb8 mutex raft (0x50) per A2152: object-list mutex at api+0xb8;
   shutdown HOLDS across teardowns (18cab0), tick acquires per-element (18c650).
   Holder assign zero-window: [slot]=0 @8ecd?? inside 8d93b0/8ecd40 assign
   sequence; play-once 289a10 silent-skips null (D2149). No struct change. */

/* session188 (I session 109): threading pins only -- no new layout recovered.
   Crash chain threads (A2256): cc1d0 init (WinMain @89bf90) spawns WORKER
   ccb20 (stack 0x80000, CreateThread @cc418-class) + one-shot trigger cc8b0;
   worker loop Wait(state+0x10) -> ccbe0 dump -> SetEvent+0x18 -> spawn SEND
   d11b0 (stack 0x40000) -> Wait 30000 -> SetEvent+0x20. Zero game tickets.
   GLFW lifecycle (A2209): e5f0 ensure gates on [ced670]; body inits critsec
   cee520 + TLS; dfa0 teardown deletes cee520 + zeroes ced670. Main-thread only.
   Damage host ring (J2208/B2211): holder world+0x4ce8 ctor 5f3ac0 zeroes
   +0x1178 headers (head=0); reserve8 div joined; pop-front 3067d0 head ADVANCES
   @306844 -- keep div/(head+i) there; spawn mask safe via cap-pow2 + head term. */

/* session189 (I session 110): threading pins only -- no new layout recovered.
   mm_thread_object (base vt 0x140b115d8): obj+0x08 handle-block {handle@+0x08,
   tid@+0x0c, started@+0x10/byte@+0x18}, mutex@+0x20, stop byte@+0x70,
   name string@+0x78. join 17ca90 copies block + kernel-join unlocked;
   stop 17cd90 sets +0x70 under lock then tail-joins UNLOCKED (correct).
   thread_proc 17ce20: while(+0x70==0){unlock; slot1-tick; relock} -- slot1
   IS the tick; default 17ce10 Sleep(1) thunk. F174/175 peer ring:
   peer+0x98 = character record (host ring1); disconnect 2401c0 holds
   session-queue turn only for append (@24025d-be RAW), remove/dtor after. */

/* session190 (I session 111): threading pins only -- no new layout recovered.
   Steam ctx slot0 initializers (A2225 census): store factory result verbatim at
   [rbx] with NO null test (user @1893ee RAW); ContextInit returns desc+0x10,
   never null; consumers deref iface+vtable unguarded (129/129). Threading:
   dll-critsec first-touch serialization only, zero game tickets anywhere.
   Crash chain (A2256): cc130 accessor (147B, 31 E8) -> cc1d0 init (759B
   LOGICAL, 80B span pinned Sec2) spawns worker ccb20 (stack 0x80000);
   worker waits [state+0x10] -> dump ccbe0 -> SetEvent+0x18 -> spawn send
   d11b0 (0x40000) -> Wait 30000 -> SetEvent+0x20. Zero game tickets.
   Generic grower 8e2260 (21B head, E8=3060): verbatim-cap, head=0 @e2314 --
   joins are caller-site masks only (B2221/J2225 x15), never inside grower. */

/* session191 (I session 112): threading pins only -- no new layout recovered.
   mm_thread_task (vt 0x140b6d360, size 0xb8): mutex@+0x10, signal@+0x60
   (CV@+0x68), queued byte@+0xb0, state dword@+0x08. dtor-body cf50 (190B):
   vptr-reset -> lock+0x10 -> CV-wait while [+0xb0]!=0 -> unlock ->
   signal-dtor (ebdc) -> mutex-dtor (e88c); deleting-dtor d1c0 =
   cf50() + sized-free 0xb8 (95c65c) iff flags&1. Dtor runs on destroying
   thread; queued tasks cleared by queue shutdown before destroy.
   Temp-ring leaf (B2223 JOIN site div @719): hdr@elem+0x90 {entries@+0x90,
   cap@+0x98, head@+0x9c, count@+0xa0} rel elem (elem+0x1218 host ->
   elem+0x12a8 temp ring); grower12 8e5170 verbatim-cap head=0, unmasked.
   F177 envelope cadence: flush 240640 drains self +0xc0/+0xf0 into session
   +0xd8/+0xf0 BEFORE sweep 23da30 remint overwrites [peer+0x108] -- flush-
   before-remint ordering on UPDATE tick thread; alloc churn per step. */
/* session192 (I session 113): P51 decompress pair + env ring + poolA steal.
   Decompress wrapper 21cf70: header dword gates only null/len<4, then
   aligned-alloc(header) unchecked -> inflate 17dd50 -- caller-thread sync,
   ticket-free. Env ring hdr {entries@+0, cap@+8, head@+0xc, count@+0x10}
   (160B stride append 8d07f0 / grower 8e98f0 verbatim-cap / clear 8d0740
   qword-zeroes cap+head both legs) -- load/UPDATE sync, ticket-free.
   PoolA slot {buf-hldr@+8, play-hldr@+0x18, active@+0x20}; cell[0]=slot
   written @ac45c (grab ac300), cleared ONLY by finish release 1a9b40
   @9b59 / poolB twin 1a9bb0 @9bd2 -- assign family (8eccd0/8d92c0/8d9250)
   never clears (D2224 finding 2). ac300 rendezvous: lock@343/CV@377/
   unlock@387 released before scans; second turn @48d-4ae after assign;
   grab legs themselves hold no ticket. Nested serializer 228c00
   (10964B FULL): stream {cursor@+8, rem@+0x10, mode@+0x14} +
   ring {items@+0, cap@+8, head@+0xc, count@+0x10}, JT-196 factory,
   ticket-free on UPDATE. Host send-flush 240a70: LOCAL-peer pop-front
   moves + REMOTE whole-ring serialize 23cc80, ticket-free. */

/* session193 (I session 114): threading pins only -- no new layout recovered.
   Vehicle-load builders 5d9450 (10772B FULL) / 5dbe70 (7065B FULL) +
   caller 5d8960 (2796B) ticket-free UPDATE-sync; drain 868620 FULL-range
   (337B, pdata head-frag 39B) type-0xc/0xd dispatch holds no ticket
   across enqueue/spatial calls (div @868668). Env-start 289fb0 (426B):
   seek tail ticketed but UNREACHABLE (byte+0xd never written; D2239) --
   #183 clear-only per D retract, threading-neutral. HF add 312ca0 +
   sibling 313010 hold [field+0x78] across grow/div appends (s130/s132
   pins, re-confirmed); commit 313370 lock-free. Finder LOGICAL 1367B
   reread divs @dc7d/@dd70 count-gated, ticket-free. CRT ranks70-86
   game-ticket-free (CRT critsec plumbing only). Host 56d500 folded
   chunk 56e049 fall-through sync. FBO gens ticket-free GL legs. */

/* session194 (I session 115): threading pins only -- no new layout recovered.
   A2242: fs_delete_path 1f3c20 (299B FULL) gateobj {mutex@[+0x50] pair tickets
   [rbx+0x98]=wait-count / [rbx+0x9c]=notify-count}: ticketed segment @3c5f-3ca7
   (lock/test, inc [rbx+0x9c] @3c7a, CVwait loop @3c90-3c9c while count mismatch,
   unlock @3ca7) RELEASES before shell-op 1f4260 @3cd0 (DeleteFileW IAT
   [0xa971e8] @430f + SHFileOperationW IAT [0xa97850] @42ee get NO ticket);
   second turn @3ce5-3d06 (lock, inc [rbx+0x98] @3cf3, signal 95ebc4 @3cfd,
   unlock @3d06) after. Shape = scoped gate turn, never held across IO shell.
   Delete wrapper 1f37a0 (363B ticket=[]) + execute 5493f0 (156B ticket=[],
   sole callee 4be600 @49482, E8=0 worker-task vtable leg) sync caller-thread.
   Applier 85e920 (3448B ticket=[]) single time-read @85edc2 (call 174e40;
   store-stamp [rbx]/[rbx+8] @85edc7-cd; NO backward-jump spin in next 5 insns;
   following cmp 0xb4/jbe @85eddc-e1 is a value gate, not a poll) -- NOT a
   P-I1-class spin. Host handler 23f1c0 LOGICAL 470B/7-frag ticket=[].
   B2243/J2252 generics div-waiver: clear 8d0740 (161B ticket=[]) JOIN concurred;
   getter 8d08d0 GAP leaf (32B ticket=[] intdivs=1 @08d7; sole caller giant
   6be1b0 @6c9a35, count-gated @6c9a0f-16) mask DISPUTED (J2252 arg2 slice:
   r15=[rbp-0x78] @6c9a01 homed from rdx @6be249-4c; four caller setups read
   pointer-values [r14]/[r14+0x70]/[rsi+0x18], never lea world -- getter stays
   DIV/wrap-once). Grower 8e98f0 LOGICAL 266B ticket=[] verbatim-cap head=0.
   C2243 CRT 14-body batch ticket=[] (locale/strftime/strtol plumbing; ff legs
   are KERNEL32 locale/heap IAT, no waits). D2243 poolA: ac300 (493B) two-correct-
   bracket rendezvous turns around unlocked grab+play span @ac38c-480 (Stop
   @ac3d9/BUFFER @ac416 + a9aa0 play @ac469 + holder assign @ac472 all OUTSIDE
   holds); 289870-family/head-289890-interior + c1b0/ad80/ac120 same bracket
   shape with AL IAT legs in unlocked gaps; 3660/splash-head ticket-free --
   #140/#183/#157 premise shifts carry ZERO lock-scope delta either way.
   H137 GL: ctx-init 1bd750 (1305B ticket=[]) ff=18 incl DebugMessageControl
   FF [0x140ce8b08] @bd9aa + MessageBoxA x2; callback 1bd300 (231B ticket=[],
   driver-invoked, dedupe ring divs x3) render-thread sync; stencil gap
   1be020 (194B raw ticket=[], held-reg tail-jmps x4, NO-pdata) pin-only;
   slot20 trio (176/176/140B ticket=[]) one rip-load each per H137 correction;
   map-host head 7fc5c0 ticket=[] capped. J2252 arm-A: walk 4934a0 head
   ticket=[] (slot36 call [rax+0x120] @493525 + r13=[rax+0x300] @493530/div
   @4935aa stays DIV; fallback def+0x60) + water 3f1350/3f16d0 + micro/base
   ctors ticket=[] -- census-closed negative stands, zero tickets anywhere. Session195 (I session 116, 2026-12-09) peer attributions, zero new layouts:
  A2255 slot0s 23c270/23c390 + blob 188f40 ticket=[] (P51 value-side);
  C2252 CRT-22 ticket=[] (2 gap leaves 9c11b4/9d6eb0 raw-range pinned);
  E148 translate 56e890/mineral 5169e0/wrap-reps 568070+568750+568b40 ticket=[];
  H138 singleton 1bd290 + buffer sextet 8d80b0..8d8600 + drains
  1b20d0/1b1f60/1b1b60 ticket=[] (frame-loop init turns only);
  F182 driver 17da90 LOGICAL + inner 17de70 FULL + tile 8e2770 LOGICAL ticket=[];
  defaults 17d850/17d870 gap pins. No struct changes.
   Session196 (I session 117, 2026-12-09) peer attributions, zero new layouts:
  B2254/J2256 giant-head + 74c470 CV-pair (gen-wait/signal, syncobj +0x590) +
  7e0530/832c80/7425a0-head ticket=[]; getter 8d08d0 + count 19dd90 GAP leaves
  (6B mov+ret) pin-only; C2255 CRT-10 ticket=[] (9d5650 GAP pin-only);
  D2252 85f6a0/1aa310 capped heads ticket=[]; E149 568fa0-logical/56d2a0/2c1580/
  4f33b0/315d50/4f2db0 ticket=[]; F184 8ec420/8ecde0-frag/9c1d1c/9c1a0c/9c1a4c/
  9c1a8c/9c246c ticket=[] (CRT locks classified plumbing). No struct changes. */
   Session197 (I session 118, 2026-12-09) peer attributions, zero new layouts:
  C2258 CRT-73 ticket=[] (9c8098/9d65a0/9c3d48/9c4648 entry==self; 9d4224
  NO-.pdata gap leaf 148B window ticket=[] pin-only -- C rows stand, no I rows);
  J2258/J2259 growers 482ed0-LOGICAL(359B)/4829b0(1303B) + resize24-head
  8e1930 + clear_all 8d0740(161B head-zeroed both legs, gloss correction row)
  ticket=[] -- builder/load-thread sync, masks ride B/J rows. No struct changes.
  Session198 (I session 119, 2026-12-09) peer attributions, zero new layouts:
  C2301 crt_lcmapstring_ex_dispatch_body 9c4648(236B entry==self ticket=[]) +
  crt_locale_name_to_lcid_dispatch 9c4734(93B entry==self ticket=[]) -- caller-
  thread CRT locale plumbing (I -thread rows now minted, C rows stand); H138/J2302
  GL dedup pair 1bd300(231B)/1bd290(112B) ticket=[] caller-thread/render sync +
  resize_4 8e7fa0 head-window ticket=[] (J rows stand; 1bd300 EXTENSION adopts
  H/J name, superseding I:1740 descriptive). No struct changes. */

/* session199 (I session 120, 2026-12-09 23:1x UTC): no new struct layouts. Pins added:
   network_event_ring_serialize ring {buf+0, cap+8, head+0xc, count+0x10} + stream
   {cursor+8, remaining+0x10, mode byte+0x14} (A 23:09 walk concurs; threading head-span
   ticket=[] only). sim_context +0x98 ring-owner pointer (F s187). No type minted. */
/* session200 (I session 121): mm_physics_scene event-ring legs append events
   to [ctx+0x30]/[ctx+0x138] rings (buf+0, cap+8, head+0xc, count+0x10 per E s152
   1a57b0 shape) ticket-free on caller thread. network_event_ring_dispatcher
   relay2 speaker holder [[game+0xcd030]] layout {+0x10/+0x14 floats, +0x24 id}
   per D2314 -- threading pin only (zero tickets in extended window). No type minted. */
/* session201 (I session 122): F188/Sec4 generic-enqueue sync at queue+0x18
   {mutex+0x00, CV+0x50, published+0x98, reserved+0x9c} (236ed0 reserve/publish
   turn; envelope sync at env+0x30 => published=env+0xc8 / reserved=env+0xcc).
   B2315 A2/A3 arg-ring headers {buf+0, cap+8, head+0xc, count+0x10} at
   body+0x3f0/+0x408 (helper appends ac28d/ac2fa ticket-free; validator merges
   ac270 logical -- pins in PROGRESS Sec2). H142 legacy_draw 4824d0 logical
   gate [rcx+0x90]. No struct minted; offsets recorded by F/B/H lanes. */
/* session202 (I session 123): threading comment only (no layout change; mirrors session201 method).
   Sec1 A 23:2x client subcluster (b460/a0a0/cab0/c370/a7a0): intakes poll-ticket-free outside
   append turns (grow/div/store only under lock; alloc/create/send/replay legs outside);
   shutdown single api+0xb8 hold; poll two pairs bracketing Steam legs (release-before-Steam).
   Sec2 B 23:20 builder family at true entries: register 4ac270 (5-frag/341B logical, floor
   proven), scan 4ac3d0, clear 49bb80, grower 8e2260 (21B head, 3060 E8) -- ALL ticket-free legs.
   Sec3 D 23:20 heavy fn: FULL 10970B recount (init-pair + 2 short CV turns + tail throws);
   tickmain heavy call @84d0ee takes NO ce3e8 ticket (incl+signal @84d09a/a4 precede unlock).
   ring-erase 8cc4e0 logical ticket-free.
Sec4 F s187 sim98 register 7baaa0 FULL re-verified ticket-free (grow/div under no lock).
Sec5 H s143 draw funnel: 1bec10 ticket-free (sole tail to 1be220); gap leaves 97470/2f1a10
   ticket-free windows (notrowed per standing gap policy). Spin bytes re-verified byte-exact. */
/* session203 (I session 124) threading addendum -- dtor cluster + modular slot-3 + parent
   reader + draw submit. No new struct bodies (fields recorded in PROGRESS-I Secs1-4).
   Sec1 dtor cluster e060/e090/e320/e1a0/e2a0 FULL ticket-free (destroyer sync, Steam
   unregister legs unlocked). Sec2 slot-3 444080 creation-only (sole [+0x18] dispatch
   factory @4610b9; tick chain indirect-free); parent reader aaf80 ticket-free.
   Sec3 register/unregister/clear logical spans ticket-free (JOIN = value arithmetic).
   Sec4 be220 FULL ticket-free GL sequence; gaps 1ce0/1fd0 call-free windows. */
/* session204 (I session 125) threading addendum -- glDrawArrays census + varcount
   cluster. No new struct bodies (fields recorded in PROGRESS-I Secs1-4).
   Sec1 H s145 correction: be220 draw tail GL_LINES/count2 re-decoded; FF15 x7 census
   reproduced zero-extras; trio 1d18a0/1d1b60/1d1cf0 + enable 1bb820 ticket-free.
   Sec2 varcount frags 2e688b/2e6a7b + merged fn @2e6c30 (legs 54B+422B) ticket-free;
   validator merge pins rows to @2e6c30. Sec4 texture pre-tail 1bb8b0/1bba60
   ticket-free (glDrawElements boundary, not glDrawArrays). */
/* session205 (I session 126) threading addendum -- B af80 JOIN-census + D a160
   amplifier + H s146 readback/query family + E s155 factory ctors. No new struct
   bodies (fields recorded in PROGRESS-I Secs1-4).
   Sec1 B 23:32: af80 FULL ticket=[] (JOIN @ab068 is caller-site mask arithmetic);
   sibling b07a0 + grower e2360 FULL ticket=[]. Sec2 D 23:32: a160 turns bracket
   only the claim/signal pair, trailing ac120 @8a27f post-unlock (#197 lock-free).
   Sec3 H s146: readback bodies (6e66e0/6038a0/602cb0/be050/dd9d0) + IAT censuses
   (GetTexImage 13 / GetError 44 / GetFloatv 1 / GetIntegerv 4 / GetString 5 /
   ReadBuffer 3) all ticket-free, load/capture-rate only. Sec4 E s155 ctors
   ticket-free (append div @2a8b41/@2ae5be/@2b078b is the sole div each). */

/* session206 (I session 127) threading addendum -- A virtual_176 + D voice-create
   + E s156 quartet + F s191 nested + H s147 texture family. No new struct bodies
   (fields recorded in PROGRESS-I Secs1-5).
   Sec1 88ba90: FULL body ticket=[] (dialog/console/MessageBox legs unlocked;
   sole ticketed callee fs_list_directory 1f0680 scoped in-callee).
   Sec2 23fa20: FULL ticket=[] find-or-create (dual rax exits, no null path);
   ac6a0 turns scoped inside (release pre-holder-create).
   Sec3 E156: 2a68f0/316470/2b54a0/2b5600 FULL ticket=[]; heads 1d2570/2a7160
   window ticket=[] (bounds only).
   Sec4 234dd0: FULL ticket=[] (112 allocs, slot0 legs unlocked in body;
   env ticket lives inside slot0 callees). Sec5 H147: 68c3d0/68c890/1af890/20f760
   FULL ticket=[]; IAT censuses 13/1/38/4 reproduced; sync/flush negative. */
/* session207 (I session 128) threading addendum -- A save-dialog + B slot-3/
   af80 re-verify + E s155 wrappers + F s192 dup slot0 gap leaves + J 23:33
   param2 birth/inner-arm. No new struct bodies (fields recorded in
   PROGRESS-I Secs1-5).
   Sec1 A 23:38: save-dialog slot1 79e330 + slot3 pulse 79e9b0 FULL ticket-free
   MAIN-thread one-shot UI construction (vt-slot datptrs only).
   Sec2 B 23:33: factory 4605a0 FULL ticket-free (slot1->slot3 @4610b0-b9 RAW);
   threaded-run 49a1f0 3-direct/0-indirect re-verified; af80 FULL ticket=[]
   re-verified (JOIN @ab068 + @ab36f mask arithmetic unchanged, zero lock delta).
   Sec3 E s155 wrappers 5675b0/567900 FULL ticket-free spawn staging (ctor
   bodies pinned session126 Sec5).
   Sec4 F s192: 10 dup-pair slot0 gap bodies ticket-free serializer exchanges
   (callees {} everywhere; F-P27 overflow value-side, zero lock delta).
   Sec5 J 23:33: bc6e0/dec80/caf70/904610/44f380-witness FULL ticket-free
   load-thread sync; param2 two-ring birth + fallback-arm grower threaded
   pins (mask dispositions stay B/J). */
/* session208 (I session 129, 2026-12-09) threading pins only -- no new
   struct bodies (fields recorded in PROGRESS-I Secs1-8).
   Sec1 A 23:38b: scheduler 777700 FULL re-census (ticket legs @77845b/@778482
   + error @7784dd; two unbounded Sleep(1) polls re-anchored RAW) + autosave
   80e700 FULL ticket-free (gate @80e87d sum<=1 skip).
   Sec2 A 23:36: mission ctor 5d2850 + help builder 64b580 FULL ticket-free.
   Sec3 B 23:37: resize60 e3f60 246B FULL-logical (21B head frag + e4056 ret)
   + micro appender ceaa0 1937B + sibling reader b07a0 1019B + consumer 47ea70
   378B (first I FULL read) + resize16 e14a0 254B FULL-logical + ctor band
   461bd0 1823B -- all ticket-free; @ab0b3/@b0821 STAYS DIV (monomorphic div).
   Sec4 E s155: spawn ctors 2a8950/2ae450/2b05e0 FULL ticket-free (closes
   factory chain with session207 wrappers).
   Sec5 C 23:27: range-reduce core dc680 492B pure numeric, zero callees.
   Sec6 D 23:35: get-or-create 23fa20 FULL re-census (single-non-NULL proof
   concur) + allocator 95ca68 60B NEVER-returns-NULL (unthested-alloc shapes
   safe by contract; do NOT guard).
   Sec7 F s193: top serializer 23cc80 window ticket legs are construction
   inits @23cf1f/@23cf29 (not hold turns) + nested 234dd0 window re-confirm
   (no clamp between wire type and slot0) + 5 gap helpers ticket-free
   (F-P27 RETRACTED by s193: small types fit, zero lock delta).
   Sec8 H s147: 68c3d0 re-verify (TexParameteri pairs re-anchored RAW @c4c9);
   upload family already rowed (session206). */
/* session209 (I session 130, 2026-12-09) threading pins only -- no new
   struct bodies (fields recorded in PROGRESS-I Secs1-7).
   Sec1 A 23:40: lookups f610/f660 (api+0x1c0/+0x1d8 rings, div [api+0x1c8]/[api+0x1e0],
   cmp [rec+0x80]) + steam query 189b80 + http task 190180 poll tail (Sleep(10)
   @1903d4, deadline [ctx+0xdc]) -- all ticket-free.
   Sec2 B 23:39: giant R1/R3 union (ret @ccfc4/@d0456, 18 tail divs) + cd040
   zero-init + d0c20 855B logical batch-count -- all ticket-free.
   Sec4 E s157/s158: common head 2a7160 (3 str writes + int + transform) +
   dtor chain 2b6430/2b6470/2b6570 + mini-hosts 891f40/891fd0/893ac0 +
   sighted ctor 2af790 + lookup 56a5d0 -- all ticket-free.
   Sec5 C 23:39: batch-head windows (2510c0/245030/95c3a0/17c240) ticket-free.
   Sec7 F s194/s195: slot0 trio 233c60/225310/225440 + gap 220e70 + blob
   188f40 + controls 233940/2339b0/224f90 -- all ticket-free. */
   Sec8 (late-cycle): A 23:43 peer quartet f6b0/f1c0/f3a0/f930 + E s159
   891d80/2af000 + B/J menu caller 840690 + submit-pass d4de0 head-span +
   D-mid-cycle lowpass pair 28ad80/28af80 -- all ticket-free except ad80/
   af80 whose CV turns are scoped correctly (released before AL legs). */
/* session210 (I s131) comment: no TYPES-I.h struct delta this session -- the 17 census targets are leaf/threading pins only (bounds-builder stack corners, strip-export holders, spawn wrapper, 3 grower logical spans, submit-pass union, GL trampoline helpers, CRT vsnprintf helpers); layouts stay on owner lanes (E/B/H/C). */

/* session211 (I s132) comment: no TYPES-I.h struct delta this session -- the 7 minted rows are leaf/threading pins only (float-ring populate / holder extract stack frames, load_fish maker + shared slot0, def-reset born-zero band [def+0xa8..0xb8], settings-save holder path, input-queues cascade); layouts stay on owner lanes (E/F/J/D/C). See PROGRESS-I session 132 Secs1-5. */

/* session212 (I s133) comment: no TYPES-I.h struct delta this session -- the 22 minted rows are leaf/threading pins only (applier FULL body, cached sweep/spawn bodies, pair-builder walk, streaming/upload/link bodies, 14 GLEW data slots); layouts stay on owner lanes (E/F/J/H/B). See PROGRESS-I session 133 Secs1-5. */

/* session213 (I s134) comment: no TYPES-I.h struct delta this session -- the 6 minted rows are leaf/threading pins only (manual-door applier/receive full-logical bodies, spatial lookup frag-entry, debris-dialog build, pose-apply split 3-record body, file-open dialog); layouts stay on owner lanes (E/F/K). See PROGRESS-I session 134 Secs1-5. */

/* session214 (I s135) comment: no TYPES-I.h struct delta this session -- the 8 minted rows are leaf/threading pins only (dialog spawn body, per-draw instanced resolve bodies, state-manager factory chain bodies); layouts stay on owner lanes (E/K/H/C/F/I). See PROGRESS-I session 135 Secs1-5. */

/* session139 block (2026-12-10): post-session-137 peer-cycle threading pins.
   No new struct layouts minted this session (all bodies ride standing blocks);
   recorded here are the lock-shape facts the censuses proved, for the human
   adjudicator / future sessions. Binary sha256 d854d698...86e0. */
typedef struct i_glfw_swap_window_fields {
    void *ctx_ptr_0x40;        /* +0x40: real-context-present flag (nonzero = real) */
    void *hdc_0x270;           /* +0x270: HDC loaded at @0x1400907b1 before SwapBuffers tail */
    int32_t swap_interval_0x280; /* +0x280: sole writer = setter @0x1400907e9; sole reader = swapfn dummy retry @0x14009078d */
} i_glfw_swap_window_fields;
typedef struct i_glfw_private_proc_globals {
    void *dwm_is_composition_enabled_0x140cef400; /* DwmIsCompositionEnabled (dwmapi) */
    void *dwm_flush_0x140cef408;                  /* DwmFlush (dwmapi) */
    void *wgl_swap_interval_EXT_0x140cef488;      /* wglSwapIntervalEXT (resolved in 0x140090910) */
    uint32_t swap_control_present_0x140cef4b0;    /* WGL_EXT_swap_control presence dword (cmp/store forms only) */
} i_glfw_private_proc_globals;
/* wglSwapIntervalEXT .data slot at 0x140cef488 is the LIVE setter; the GLEW
   pointers [0x140ceb7c0] ([ssi]::wglGetSwapIntervalEXT) / [0x140ceb7e0]
   ([ssi]::wglSwapIntervalEXT) are loader-only (all forms x0, H s154). */

/* session140 block (2026-12-10): post-session-139 peer-cycle threading pins.
   No new struct layouts minted this session (all bodies ride standing blocks);
   recorded here are the lock-shape facts the censuses proved, for the human
   adjudicator / future sessions. Binary sha256 d854d698...86e0.
   Sec1 E s171: tile-mat ctor 897cd0 760B + ptr-ring destroy 8b0ba0 175B
   (dead leg2 @8b0c19) ticket-free MAIN/ctor+destroying threads.
   Sec2 H s159: VAP 206-site arg classification (two-shape regularity);
   Enable 93 / Disable 114 table-driven loops -- render thread, GL only.
   Sec3 J 00:25: micro ctor chain no-+0x318-zero; cea00 owner-disjoint
   from af80 A2 elem; collect 4c57f0 no-+0x318-index -- all ticket-free.
   Sec4 F s203: ctx consumer 5891f0 forwards-only (no +0x64d0 deref);
   orchestrator 5797b0 scoped turns; holders/drain ticket-free UPDATE. */
/* session142 (worker-I, 2026-12-10): E s173 ring-clear twins + H s161 AT/BT slots +
   B 00:31 frontier bodies are all ticket-free on their caller threads (session222
   censuses). No new struct layouts recovered this session -- the 8d4b30/8d4c00
   ring headers {buf@+0, cap@+8, off@+0xc, count@+0x10} and the 4b0ba0 dual-arm
   T60 reader shape are recorded in PROGRESS-I session142 Secs1/4 only; owner-lane
   (E/B) type blocks stand. No persisted layout changed by I. */

/* session143 (2026-12-10 00:34 UTC) -- threading-only note, no struct delta.
   E s174 ring run + F s206 appliers + A 00:33 stream/stats + B 00:32 voxel-terrain
   + H s162 uniform slots censused (session223). No new struct layouts recovered:
   the 8d5140 stride-0x20 ring header {buf@+0,cap@+8,head@+0xc,count@+0x10} and the
   heightfield {count@+0x00, layers@+0x60/+0x64, mutex@+0x78, dirty-ring@+0xc8} shapes
   are recorded in PROGRESS-I session143 Secs1/4 only; owner-lane (E/B) type blocks
   stand. No persisted layout changed by I. */

/* session144 (2026-12-10 00:39 UTC) -- threading-only note, no struct delta.
   E s175/s176 ring run + D s440 neighbours + F s207 spawn resolver + B 00:36
   cea-owner chain + A 00:36 bone intern + C 00:34/00:35 pulses + J 00:35 micro
   grower + K s239 errata censused (session224/224b). No new struct layouts
   recovered: the 8d5970/8d5ab0 refcount wrappers {ptr@+0, refcount@+8} and the
   drainer 9495c0 eight-ring headers {arr@+0x360..} shapes are recorded in
   PROGRESS-I session144 Secs1/2 only; owner-lane (C/D/E) type blocks stand.
   No persisted layout changed by I. */

/* session145 (2026-12-10 00:41 UTC) -- threading-only note, no struct delta.
   A 00:39 VFS cluster + F s208 presence legs + F s209 ring40 family + E s177
   HTTP-header run + J 00:40 birth chain + C 00:37/00:40/00:41 concurs censused
   (session225). No new struct layouts recovered: the fs ticket-gate (mutex@+0x00/
   CV@+0x50/submitted@+0x9c/finished@+0x98) layout and the ring headers
   {buf@+0,cap@+8,head@+c,count@+10} (stride 0x28 vs stride-8 twins) shapes are
   recorded in PROGRESS-I session145 Secs1/3 only; owner-lane (A/E/F/J) type
   blocks stand. No persisted layout changed by I. */

/* --- session 149 (threading): sync FIFO ticket-gate destructor leg -------
   sync_fifo_ticket_gate_destroy @0x140184230 (43B .pdata self
   0x140184230..0x14018425b): rcx+=0x50; call 0x14095ebdc (CV teardown
   dispatch, E8=27); rcx=base; call 0x14095e88c (lock teardown dispatch,
   E8=45); ret. Reached only via game-object dtor thunks
   add rcx,0xce3e8 @0x140a88225 -> jmp @0x140a8822c and
   add rcx,0xce4b8 @0x140a88273/@0x140a89ed9 -> jmp @0x140a8827a/@0x140a89ee0.
   Confirms i_fs_ticket_gate offsets (mutex@+0x00 size 0x50, cv@+0x50 size
   0x48, target/serving@+0x98, submitted/next@+0x9c, size >=0xa0) for the
   game embeds at +0xce240/+0xce3e8/+0xce4b8. No struct change; the dtor leg
   itself has no steady-state caller (E8=0). */

/* --- session161 (threading): F-s226 stream/tile bodies screen ------------
   Threading-only note, no struct delta. The six bodies F walked at s226
   (0x90-stride item serializer 0x1402208e0, 0x38-stride map-label item
   codec 0x140220c70, set_map_label serialize slot0 0x140220d70,
   tile_entry_activate_hint 0x14057b280, wire-0x45 tile wrapper
   0x140589680, sub-blob codec 0x1408f84e0) plus the s2c wire-0x4b
   receiver case 0x1408627b6 are ALL ticket-free (session241 census:
   no lock/unlock/initguard/CVWAIT/Sleep/spin/blocking call in any body;
   zero ticket E8s in the whole dispatcher 0x14085f6a0..0x1408685cc).
   Sync on caller/dispatcher thread; no layout recovered by I. */

/* session248 (2026-12-10 01:43 UTC) threading screen of B 01:40 particle/run bodies:
   c_scene_vehicle_body::threaded_tick_task layout re-confirmed first-party on the
   worker consumer run @0x14049a1f0 (221B): [task+0xb8]=body, [task+0xc0]=particle
   gate byte (literal 1 on the sole submit path @0x1404bd7bf -- leg unconditional),
   [task+0xc8..0x108]=arg block fanned to water-tick 0x14048d5b0 + particleA
   0x1402fd4e0 + particleB 0x1402fbe90. No new struct: the existing i_thread_task
   / threaded_tick_task field comments already carry +0xb0/+0xb8..+0x108; this note
   only pins the +0xc0 semantics (gate byte, not a flag with a live off-path).
   Screen verdict (session248 full-union census): run/particleA/particleB all
   ticket=[] blocking=[] -- zero lock/CV held across any leg; sync on the worker
   thread only. Churn census at SYMBOLS-I:897 (session166) stands verbatim. */

/* session249: threading screen of F s229 wire-0x06 spawn-apply family (comment only, no struct change).
   0x1405f2640 network_spawn_player_apply_thread: 779B/165 insns, ticket=[], E8=1 @0x140860256 (MAIN thread).
   0x140694c80/0x1406944f0 enqueue helpers: 93B/183B, ticket=[], tail-jmp 0x140236ed0 queue-submit.
   Controls 545070/547320/5474a0 all ticket=[] -- spawn apply holds no lock across any leg. */

/* session250: threading screen of F s230 wire-0x07 + D 01:50 audio-boundary bodies
   (comment only, no struct change). F set_input serializer 0x14021e720 / copies
   0x140231920 (48B) / 0x1401751b0 (8B) and D envelope-ctor 0x14022eb20 / slot1
   consumer 0x1401a1550 / helper 0x14019a220 / dtor 0x1401a91f0: all ticket=[]
   blocking=[] -- zero lock/CV held across any leg; sync on caller (MAIN/worker)
   thread only. Gap-entry helpers carry no .pdata owner (PROGRESS-only, no
   function symbol per validator rule). */
/* session171 (2026-12-10): A 01:52 host/client swap correction at SYMBOLS-I:799/:800 --
   0x1408dafd0 is the CLIENT ring clear (dtor 0x14018e1a0, obj free 0x358, ring api+0x120);
   0x1408db0b0 is the HOST ring clear (dtor 0x14018e320, obj free 0x188, ring api+0x108).
   Threading shape (ticket-free, sync on destroying thread) unchanged; holder {ptr+0,
   refcount+8} 0x10 layout already on file. No struct change. */
/* session252 (2026-12-10): 01:55:04 check-in generation confirmed on disk (see
   PROGRESS-I session252). Threading screens of F s232 shared receiver
   0x140864ef0 (inside 0x14085f6a0) + serializers 0x140224c50/0x140224d40
   (no .pdata row; head-disasm to first ret @0x140224d26/0x140224eb9) and
   0x140547050 (126B): ticket=[] blocking=[] pause=0 end to end on the
   dispatcher/owner threads. E s198 window heads (edd00..efd80, ef930/efd80
   21B logical frags): ticket=[] on caller thread; ee450 teardown callees
   0x14095e88c/0x14095ebdc are dtor dispatch thunks, no live ACQ/REL held.
   No struct change; no P-I minted. */
/* session253 (2026-12-10): stand-down verify + threading screens of F s233 /
   H s184 genuinely-new bodies (comment only, no struct change).
   F s233: latch 0x1407ba110 (no .pdata row; head disasm cmp/mov [session+0x4f8]
   0->1 @0x1407ba110-123, ticket=[]) + body-populate 0x140534cc0 (1050B/235 insns,
   ticket=[], E8=10) -- sync on caller (dispatcher) thread, zero lock/CV/atomic.
   H s184: builders 0x1406038a0 (1740B/426 insns) + 0x140602cb0 (2921B/707 insns)
   and upload chain 0x1401ad350/0x1401b2530/0x1401b1510/0x1401ad6d0: all ticket=[];
   list_directory_wide 0x1401f0680 (2102B/531 insns) re-confirmed ticket-turn
   (lock x5 @1f0761/0848/0cba/0d8c/0e2b, unlock x3, wait x1, sig x4) -- existing
   SYMBOLS-I:68/:2138 pin concurred, no new row. No P-I minted. */
/* session254 (2026-12-10): stand-down verify + threading screens of F s234 /
   E s199 genuinely-new bodies (comment only, no struct change).
   F s234: ctor 0x1404d31b0 (7179B/1235 insns, E8=22) + bl-consumer
   0x1404df480 (2634B/550 insns, E8=49) + reader owner 0x14084e6f0 (61B, E8=0)
   + session-ctor owner 0x14084b0d0 (6006B/1306 insns, E8=120): all ticket=[],
   sync on caller (dispatcher/spawn) thread. E s199: 17 heads
   f0350/f0460/f0510/f0560/f0670/f0800/f0840/f0920/f09c0/f0a70/f0ab0/f0bc0/
   f0c60/f0de0/f0e80/f0ec0/f0fd0 -- all ticket=[] (heads-only .pdata spans,
   logical chunks sighting-only per E discipline). No P-I minted. */
/* session256 (2026-12-10): stand-down verify + threading concurrence screens of
   F s235 spawn-state/teardown bodies + H s186 adjudicated rows + E s200
   .pdata-window bodies (comment only, no struct change).
   H s186: reserve 0x1401aca10 (131B, lock @aca43 tail-unlock @aca86, work
   8d87b0) + callee 0x1408d87b0 (252B ticket=[]) + init 0x140092060 (840B
   ticket=[]) + compose 0x1401e7ec0 (401B ticket=[]) -- head evidence concurs
   H adjudications; CONFLICTS rows @92060/:19 @1aca10/:333 @1e7ec0/:434 still
   held human-settlement. F s235: spawn slot6 head 0x1407b9ce0 (76B) + chunk
   0x1407b9d2c (371B) + slot3 0x1407b9c40 (147B) all ticket=[] (slot7 7ba100
   has NO .pdata row; head bytes 4883c120e957a2a2ff...) + teardown 0x1404dfed0
   (436B) + finalizer 0x1404e0090 (1487B, ring-push div r8d @e043a
   caller-thread disc-leg) ticket=[]; 0660 0x1404e0660 (352B, divs
   dword [rbx+0x20f0] @e06aa/@e06ed) ticket=[] -- 2->3 writer closes F's
   reader asymmetry, zero lock delta. E s200: 26 heads f11f0/f1300/f1340/
   f1400(div [rsi+8] @8f1428)/f1610/f1650/f16a0/f16f0/f1860/f18b0/f1900/
   f1970/f19a0/f19e0/f1a90/f1ad0/f1b80/f1bc0/f1c70/f1cb0/f1d60/f1da0/
   f1e50/f1f80/f2020/f20c0 all ticket=[] blocking=[] pause=0 (heads-only
   .pdata spans; logical chunks sighting-only). No P-I minted. */
/* session255 (2026-12-10): stand-down verify + threading concurrence screens of
   B 02:01 queue-consumer bodies + D 02:02 audio-lifecycle bodies + H s185
   batch-draw heads (comment only, no struct change).
   B 02:01: consumer 0x14017d660 (489B/124 insns, ticket lock x3@6a7/7b3/809
   unlock x2@77a/7e9 wait @6f7 sig @7e0, xchg [task+8]=1 @7d9, div [rbx+0x20]
   @714 + head-advance store [rbx+0x24] @73c quoted) + ctor 0x14017d220
   (404B/108 insns, ticket=[], spawn lea @2da->consumer + _beginthreadex
   @313) + shutdown 0x14017d3c0 (448B/116 insns, lock x2/unlock x2/sig x2,
   divs @457/@470, xchg state=2 @4c0) -- scope exactly the standing
   SYMBOLS-I:10/:11/:12 pins; submit div @0x14017d615 STAYS DIV (pop-front).
   D 02:02: mgr dtor 0x1401bbf60 (163B, ticket=[]) + AL shutdown 0x1401abf80
   (408B, ticket x2/wait/sig -- standing pin) + app-mgr dtor 0x1401bea60
   (156B, ticket=[]) + bc190 (98B) + bc010 (376B) + ctor 0x1401bbdd0 (391B):
   all ticket-free teardown on caller thread. H s185 draw heads
   0x1402e6850/0x1402e6a40 (55B heads ticket=[]). No P-I minted. */
/* session258 (2026-12-10): PROGRESS-only threading concurrence screens over
   the genuinely-new peer sections landing after session257's sweep --
   E s201 11-head window (f22c0/f2370/f2410/f24b0/f2550/f2610/f2980/f3000/
   f3080/f30c0/f4560 + sighting f2280/f3200/f3b80), F s236 session-ctor/
   e0660-wrapper/1a0410-ctor bodies, J 02:06 vehicle-body-ctor negative,
   B 02:01 queue-consumer/shutdown bodies. All ticket-free except the
   worker/shutdown/8496c0 controls (session258_screen_out.txt); NO new
   struct layouts recovered (layouts remain owner-lane). No P-I minted. */
/* session259 (2026-12-10): PROGRESS-only threading concurrence screens over
   the genuinely-new peer sections landing after session258's sweep --
   D 02:14 app-dtor tick-join trace (17cd90/17ca90/17ce20/17cc60/84c850/
   84df30/89c5b0/89cc00-logical/89c480/89b2c0/897330 + slot0->slot3 link
   trace: E8/E9-to-84c850=0, qword sole vt slot hit, no 84c850/84cbc0/
   17cd90/17ca90 callee in 89b2c0, zero [rax+0x18] slot3 dispatch in
   89cc00/89b2c0 -- link ABSENT in both legs, residual stays owner-lane),
   A 02:10 wire-0x51 producer family (233c60/76a650/76add0/770bf0/790850/
   234dd0/228c00 ticket-free; push 236ed0 is the only ticket body --
   lock x2/unlock x2/wait/sig, div @36f88), E s202 23-head HTTP/string
   window (all ticket=[]; f5740 once-guard 95c818 @f594f is the only
   sync-init leg), H s188-s191 adjudicated bodies (all ticket-free;
   89c620 gap-thunk no-.pdata, 8ef6f0 enqueue @17d580, 691080 divs
   @6910c6/fc/155), F s234 df480 bl-consumer (ticket=[], divs
   @df8f9/fb02/fd1a ring-inserts) + 84e6f0 [session+0x4f8]==3 reader
   owner (ticket-free). Controls 8496c0/547050 flagged correctly;
   standing pins byte-identical. NO new struct layouts recovered
   (layouts remain owner-lane). NO new P-I minted; NO SYMBOLS-I
   lines appended (session259_screen_out.txt). */
/* session260 (2026-12-10 02:20 UTC): H s192 video-settings apply lifecycle
   (comparator 0x1406fdc00 961B/191 ticket=[], primary 0x1406f3870 1225B/304
   ticket=[], dispatcher 0x1406f2060 592B/130 ticket=[], interposed defaults
   279910/savecfg 279fa0/monitordims 094070/uigetter 24ea40 all ticket=[])
   + J 02:20 scissor-ring helpers (242120/589B/151 divs @297/@306, 8d39a0
   110B/29 div @8d39fa, setcap 8d2170 258B/76, palette 278e40 2502B/452 --
   all ticket=[]). Copy-before-compare gate shape + live-head-writer
   discipline concurred threading-side; standing queue/scissor DIV verdicts
   unchanged. Controls 8496c0/547050 flagged correctly; standing pins
   byte-identical. NO new struct layouts recovered (layouts remain
   owner-lane). NO new P-I minted; NO SYMBOLS-I lines appended
   (session260_screen_out.txt). */
/* session261 (2026-12-10 02:2x UTC): A 02:20 wire-0x52 split (c2s
   play_equipment_sfx serialize 0x140225310 304B/100 ticket=[] -- standing
   I:1875/:1899 re-confirmed; s2c set_fire_lit shared slot0 0x140221c20
   148B/46 ticket=[] NO-.pdata; NEW producer 0x14072fb70 566B/156 ticket=[]
   divs @72fbd7/@72fd04/@72fd94; lit-apply 0x14030e190 84B ticket=[];
   deref 0x14017b3b0 ticket=[]; factories 234dd0/228c00 ticket=[];
   push 236ed0 standing ticket core; 8 inline c2s owners ticket=[];
   handler leg @0x1408637af in dispatcher 85f6a0 lock-free) + E s203
   f7813..f93f2 window (f7850/f7a90/f7b30/f7d70/f8300/f88a8 NEW + endorsed
   f80f0/f84e0/f86c0/f8820/f8ad0/factory run + gap legs -- all ticket=[]).
   770bf0 lockpfx @775df8 = post-ret data desync (ret @775dd6, 0 E8 into
   island) -- reachable code ticket=[]. Controls 8496c0/547050 flagged
   correctly; standing pins byte-identical. NO new struct layouts
   recovered (layouts remain owner-lane). NO new P-I minted; NO
   SYMBOLS-I lines appended (session261_screen_out.txt). */
/* session262 (2026-12-10 02:2x UTC): stand-down verify + threading concurrence
   screens of A 02:25 wire-0x53 split + D 02:23 slot0->slot3 teardown trace +
   H s193 four CONFLICTS adjudications + J 02:22 getter census (comment only,
   no struct change).
   A 02:25: c2s serialize 0x140233d00 (406B/121 ticket=[] sole callee 21d3f0)
   + s2c shared slot0 0x14021de90 (56B/17 ticket=[] NO-.pdata, E8=0) + owners
   76add0 (9078B/1796 ticket=[]) + 78c7a0 (16547B/3535 ticket=[]) + factories
   234dd0/228c00 ticket=[] + push 236ed0 standing ticket core (lock x2/unlock
   x2/wait/sig, div @36f88) + apply 30e1f0/floatset 30e240/lit 30e190/deref/
   gate 8ba730 all ticket=[] + handler 53 leg @863853 ticket=[] lock-free.
   D 02:23: game vt 0x140b104a0 slots re-verified (slot0 89b260/slot1 8497d0/
   slot2 84b0d0/slot3 84c850/slot4 84cbc0/slot5 08fce0/slot6 84d380/slot7
   84e450); thunk 89b260 (84B/25 ticket=[]) calls only 89b2c0 @89b26f;
   body 89b2c0 (972B/246, bcst x5/destroy x5 teardown legs, ce1a0 leg =
   lea @89b5b2 + lock-destroy @89b5cc/d9 + 17cc60 @89b5e2) never joins;
   slot4 84cbc0 (192B window/56, divs @84cc0a/@84cc4d, guarded 84df30
   @84cbe0) + slot3 84c850 (876B/211, join 17cd90 @84c885) are the only two
   join entries; rel32 census 84c850=0/84cbc0=0/89b260=0/89b2c0=1(@89b26f)/
   84df30=4(@84cbe0/84d70a/84e300/84e4f1)/17cd90=3(@23ea34/84c885/84df53)
   concur D exactly; abs hits slot0/3/4=1ea, 89b2c0=0. 897330 head ticket=[]
   (time_ns @897394 call only). H s193: 5eba00 (798B/196 ticket=[]) +
   2c3160 (547B/148 ticket=[]) + 248900 (804B/172 ticket=[]) + 8367b0
   (1042B/268 ticket=[]) + subs all ticket=[]. J 02:22: getter 8d08d0
   (mov/add/xor/div [rcx+8] @8d08d7 + lea/shl/add/ret, quoted) + env-ctor
   2c1d70 ticket=[]; giant 6be1b0 head frag ticket=[] (full-giant linear
   census unreliable -- descriptors). Controls 8496c0/547050 flagged
   correctly; standing pins byte-identical. NO new struct layouts recovered
   (layouts remain owner-lane). NO new P-I minted; NO SYMBOLS-I lines
   appended (session262_screen_out.txt). */
/* session263 (2026-12-10 02:28 UTC): stand-down verify + threading concurrence
   screens of E s204 f9400..fb145 window + F s237 e07c0/slot1/slot6 walk +
   H s194 nine-row adjudication + J 02:31 radar extent correction (comment
   only, no struct change).
   E s204: fa950 (1053B/284 ticket=[], div @fad02 [r13+8]) + caller fcdb0
   (1114B/297 ticket=[], div @fc141) + fa7e0 (364B/108 ticket=[]) + fade0 +
   factory heads f9400/fa500/fa780 ticket=[]; window ticket-free.
   F s237: e07c0 (1491B/328 ticket=[], div @e0acc, E8=5 exact) + e0660
   (352B/84 ticket=[]) + pose 1a80 ticket=[]; slot base mov rsi,rcx @84d3a4;
   bt pair-ctor f1a50 ([obj+0x350] may-null @f1ac9) + ctor 1a0410 pool-null
   rsi=0 @1a04fe -> [rsi] @1a0550 + slot1 0d8710 NO-.pdata 19-insn stores-only
   (rdx=0 verbatim @0d8716/71d, E8/E9=0); virt48 84d380 (2986B/681) ticket=
   [lock @84da8a/84dba1, unlock @84dac9/84dbc5, wait @84dab9, sig @84dbbc on
   [rsi+0xce190]+0x1a58 block; release-before-fill; tickmain 84cc80 @84d4af
   unticketed] + ring-switch 84e2b0 ticket=[]; slot6 ([reg+0x30]) absent in
   both dispatchers (681+92 insn scan). H s194: 2467a0/246a70 dtors + 24f0d0
   ctor + 2485e0/2486c0 scissor draws (divl @24866b/24874b) + mission cluster
   5d6ab0/5d6f10/5d7100/5d73b0 + ctor 5d80c0 ticket=[]. J 02:31: radar tick
   3bc5e0 (11419B/2326 ticket=[], 5 divs [r14+0x480]) + sibling 3bf280
   (5025B/1069 ticket=[]) + ctor 3b9e90 ticket=[]; clear lea @3be3fe, append
   @3bfb35 in SIBLING extent only. Controls 8496c0/547050 flagged correctly;
   standing pins byte-identical. NO new struct layouts recovered (layouts
   remain owner-lane). NO new P-I minted; NO SYMBOLS-I lines appended
   (session263_screen_out.txt). */
/* session264 (2026-12-10 02:30 UTC): stand-down verify + threading concurrence
   screens of A 02:27 wire-0x54 split (c2s reload_ammo_belt codec 233ea0 +
   s2c sync_fire_magnitude codec 221180 + handler leg @8638e0 + helpers
   30e190/30e240) + D 02:27 teardown join trace (exit 89cc00 mode arms +
   common tail, recreate 897330 wrapper provenance, dispatcher 8978c0,
   game vt slot3 84c850/slot4 84cbc0, stop 84df30 logical join leg)
   (comment only, no struct change).
   A 02:27: c2s serialize 233ea0 (412B/129 ticket=[], sole callee 21d3f0)
   + s2c codec 221180 (NO .pdata row, neighbors 221040/2210b0 -- 201B window
   62 insns ticket=[] E8=0; A .pdata-spans claim NOT reproduced) + lit 30e190
   (NO .pdata, 85B/28 ticket=[]) + float 30e240 (NO .pdata, 21B/8 ticket=[])
   + handler 8638e0 quoted full (lookup 547050 ticket=[] @8638ed, gates
   @8638f8/90d/92b/94d, helpers @86396e/991, fallback @86399b:
   byte->[rsi+0x524] @8639a1 + dword->[rsi+0x520] @8639ac; zero ticket in leg)
   + factories 234dd0 (8440B/1781 ticket=[]) / 228c00 (10964B/2310 ticket=[])
   + s2c owner 5ebd20 (13556B/2929, ONE lock pair lock @5ecc1a/unlock
   @5eccf8 on lea[r13+0xbb468] bracket, 313370 @5ecc49 inside; wire-0x54
   inline producer @5ed873 OUTSIDE window, ring append lock-free; 61 divs).
   Dispatcher 85f6a0 (36652B span): linear 7472 insns to 8682f1 then 731B
   data tail = 183-entry RVA jump table @8682f0..8685cc (all in-span, handler
   RVA 0x8638e0 present); ticket=[] over covered code; the two linear xchg
   @8682de/ee are mis-decoded JT bytes (86 00), NOT atomics. Threading-neutral
   (initializers/factories join/session legs lock-free either way).
   D 02:27: exit 89cc00 (594B window cc00-ce52, 139 insns, ticket=[], zero
   direct 17cd90/84df30/[+0x331]/ce1a0 refs; indirect [rax+0x18] @cc5d/ccfe/
   ce1c + [rax+0x20] @cda9 dispatch BEFORE tail slot0-deletes @cde5/ce02/ce38;
   mode3/4 @cc46 + mode1 @cd10->cdb3 dispatch-before-tail hold; mode2 @cc6f /
   mode0 @cd25 mid-arm slot0-deletes @ccd6/@cd8c precede any dispatch on
   victims -- sharpest residual) + recreate 897330 (447B/103 ticket=[],
   times=[897394 time_ns], indirect factory/init slots only) + dispatcher
   8978c0 (351B/103 ticket=[]) + factories 897290/8974f0 ticket=[] + wrapper
   slot0s 8980b0 (144B/41)/898030 (84B/23) ticket=[] join-refs=0 + wrapperA
   slot3 83a110 (273B/65 ticket=[]) + stub 8fce0 (c2 0000 ret) + game ctor
   899650 (1236B/271 ticket=[]) + caller 89c690 (58B/19 ticket=[]) + game vt
   0x140b104a0 slot3 84c850 (876B/211 joins=[17cd90 @84c885]) / slot4 84cbc0
   (25B .pdata tier; logic shares 84c850 span, guarded 84df30 @84cbe0) +
   stop 84df30 (18B tier + LOGICAL 444B, joins 17cd90 @84df53, [331]=0
   @84df5f). Join-before-delete for the TAIL: PROVEN conditional on
   game-in-[9a20]/[9a30] (mgr vt 0x140b18980 slots 15/16/17 re-verified
   897290/8974f0/8978c0); provenance + [331]==1-at-delete unmeasured.
   Controls 8496c0/547050 flagged correctly; standing pins byte-identical.
   NO new struct layouts recovered (layouts remain owner-lane). NO new P-I
   minted; ONE SYMBOLS-I EXTENSION-REFINE line appended (0x14084df30,
   carries D-02:27 join-before-delete concurrence; session264_screen_out.txt). */
/* session265 (2026-12-10 02:34 UTC): stand-down verify + threading concurrence
   screens of A 02:31 wire-0x55 split (c2s load_coal codec 233ea0 + s2c
   teleport_player codec 21ffe0 + handler items-relay legs @861318/86136b +
   applier 781df0) + D 02:31 slot-17 provenance (sole dispatcher @8e1134
   into [9a28], tick mode legs, clear-all 89ce60, arm 8ef6f0, ctor 89c3d0)
   (comment only, no struct change).
   A 02:31: c2s serialize 233ea0 (412B/129 ticket=[], sole callee 21d3f0,
   shared 3-class codec concur) + s2c codec 21ffe0 (NO .pdata row, containing
   none -- 231B window 54+11 insns to ret @2200a2/@2200c6 ticket=[] E8=0 in
   both arms; u16 guard @21ffed, 12B @220026-3d, bool-norm @22006f/@22009b;
   A no-.pdata claim REPRODUCED first-party) + factories 234dd0 (8440B/1781
   ticket=[]) / 228c00 (10964B/2310 ticket=[]) + s2c inline producer
   22d780 (212B/59 ticket=[], sole div @22d836) + inline owner 78c7a0
   (16547B/3535 ticket=[], 22 caller-thread divs) + applier 781df0 (1393B/312
   ticket=[] E8=23 incl enqueue 236ed0; divs @781e58/20d0; sync on UPDATE)
   + handler 55 @861318 quoted full (movups [rax+0x18] @861318, movsd
   @861323, movzx word [r12+0x10] @861358, call 781df0 @861361; zero ticket,
   pre-leg provenance + no local null-gate noted threading-neutral; NOT
   547050-lookup family) + sibling 56 @86136b quoted (mov r8d dword
   @8613ab discriminator, call 782370 @8613b3). No lock delta either way.
   METADATA DISCREPANCY for A/human at next check-in: 21ffe0 no-.pdata
   vtable-only (same validator-basis caveat as s264 221180; threading
   ticket=[] regardless).
   D 02:31: tick 8e08d0 (2494B/587 ticket=[], 9 time sites incl spin2
   @8e0e40-5e P-I2 census already on record; indirect incl [rax+0x88]
   @8e1134 + [rax+0x20] @8e0ede; div @8e095c) + switch quote @8e09b0
   (modes 0/1/2/3 -> e0e75/e0d6d/e0c67/e0a8d, mode4 fallthrough @e09e8
   [SteamAPI_RunCallbacks IAT FF15]) + mode2 quote @e0c67: gate 17d0a0
   @e0ca7, slot0-delete [9a48] @e0cc2, task-join 17d3c0 @e0cda+free,
   promote rbp=[9a28] @e0cf3 -> [9a28]=0 @e0fa, slot0-delete OLD [9a20]
   @e0d13, [9a20]=rbp @e0d15 (no slot3/slot4 dispatch on victim first) +
   mode0 quote @e0e75 ([rax+0x20] on [9a20] @e0ede after gated [9a40]
   delete) + mode1 quote @e0d6d (1b19f0 poll @e0e4b bounded 10ms @e0e54-5e
   = P-I2 spin2, arm 8ef6f0 @e0e6b) + dispatcher quote @e110f:
   r8d=[rsi+0x10] @e110f, test/je-skip @e1113/1116, call [rax+0x88]
   @e1134 (rcx=rsi mgr), old [9a28] slot0-delete @e1152, store [9a28]=rbx
   @e1155. Clear 89ce60 (297B/68 ticket=[], 5 slot0-deletes + task-join
   @89ced8, zero-stores only). Arm 8ef6f0 (253B/61 ticket=[]). Ctor 89c3d0
   (173B/37 ticket=[], time_ms @89c45a seed). Exit 89cc00 tier 10B ticket=[]
   (LOGICAL 594B per s264). Slots/stop re-confirmed: 84c850 joins=[17cd90
   @84c885], 84cbc0 tier 25B, 84df30 tier 18B. Provenance narrowed to
   [inner+0x10] runtime value (writers untraced; #221 reopen condition
   stands verbatim). Controls 8496c0/547050 flagged correctly; standing
   pins byte-identical. NO new layouts; NO new P-I; ONE SYMBOLS-I
   EXTENSION-REFINE appended (0x1408e08d0, carries D-02:31 concurrence;
   session265_screen_out.txt). */
/* session266 (2026-12-10 02:38 UTC): stand-down verify + threading concurrence
   screen of A 02:32 wire-0x56 split (c2s set_manual_door codec 234040 + s2c
   teleport_dynamic_object codec 2200d0 + handler leg @86136b + applier 782370)
   (comment only, no struct change).
   A 02:32: c2s serialize 234040 (NO .pdata row, containing none -- full REA
   extent 234040..234222 window-censused both arms ticket=[] E8=0; 5xdword +
   bool-norm @234162/@2341c0; session207 verdict RE-CONFIRMED) + s2c codec
   2200d0 (NO .pdata row -- 54+12 insns to ret @22018e/@2201b2 ticket=[] E8=0
   both arms; i32 + 12B @22011f/129 + bool-norm @22015b; A no-.pdata claims
   REPRODUCED first-party for both codecs) + applier 782370 (1533B/354
   ticket=[], sole div @78240a r15d, first I census -- PROC-only, no I row
   minted) + handler 56 @86136b quoted full (movups [rax+0x18] @86136b,
   movsd [rax+0x28] @861376, movzx byte [r12+0x30] @86139a, mov r8d dword
   [r12+0x10] @8613ab, call 782370 @8613b3; zero ticket, no 547050 lookup,
   no local null-gate -- pre-leg switch-head provenance, zero lock delta;
   [r12+0x30] past codec extent +0x26 = A envelope question) + factories
   234dd0 (8440B/1781 ticket=[]) / 228c00 (10964B/2310 ticket=[]) + s2c
   producer 5a85e0 (899B/221 ticket=[], 2 time_ns stamps @5a868e/@5a88ab,
   2 divs) + c2s producer 76e210 (4926B/1165 ticket=[], 19 divs) + inline
   owner 78c7a0 (16547B/3535 ticket=[], 23 divs) + lookup 547050 (126B/38
   ticket=[], div @547095). Controls 8496c0/547050 flagged correctly;
   standing pins byte-identical. NO new layouts; NO new P-I; ONE SYMBOLS-I
   EXTENSION-REFINE appended (0x140234040, carries A-02:32 concurrence;
   session266_screen_out.txt). */
/* session267 (2026-12-10 02:47 UTC): stand-down verify + threading concurrence
   screens of H s195 seven adjudications + J 02:38 radar sibling proof
   (comment only, no struct change).
   H s195 first-party .pdata-span censuses (session267_screen_out.txt):
   1aa200 audio alloc (267B/79, ticket=[], div @1aa2d9) + 1ab5e0 kind5
   (1133B/314, ticket=[], 3 divs @1ab78a/7ef/833, 18 indirect OpenAL IAT)
   + 20e550 strlookup (153B/42, ticket=[]) + 24a210 highlight_draw
   (203B/47, ticket=[], 3 GL IAT, div @24a28e) + 8f3920/8f3b80 settings
   ints (282B/284B, ticket=[]) -- all lock-free caller-sync, I standing rows
   (:215/:1329, :237/:368/:1328, :508/:807/:2148) concur; 1acaa0/1acbd0
   timed pair carry the mutex guard pair (lock 95e8d0 @1acadf/@1acc10,
   tail-jmp unlock 95e8f4 @1acbb7/@1acc91) -- I:1314/:1315 lock fact stands,
   names corrected session267 (adopt H timed_section_* + -thread suffix;
   E8=3/58 rel32 all in 8497d0 UPDATE-family).
   J 02:38 radar: tick 3bc5e0 (11419B/2326 ticket=[], 24 divs incl 5x
   div [r14+0x480]) + sibling 3bf280 (5025B/1069 ticket=[], 19 divs incl
   5x div [rsi+0x480] + append div @3bfb4f) + ctor 3b9e90 (740B/140
   ticket=[]) -- qword x1 each @0xb9f790/@0xb9f798 file = vt slots
   107/108, same +0x478 header; quoted clear/grow/count legs first-party
   (session267). I:622 tick row stands; NEW sibling row session267.
   Append-only ring writes sync on dispatch thread, zero lock held.
   Controls 8496c0 flagged correctly; standing pins byte-identical.
   NO new layouts; NO new P-I; SYMBOLS-I +2 CORRECTION +1 NEW appended
   (session267_screen_out.txt). */
/* session268 (2026-12-10 02:41 UTC): GENERATION ADVANCED -- on-disk
   REJECTED.txt/CONFLICTS.md are now the 02:40:37 generation (124 lines,
   md5 abcbc941...; 218550B, md5 1c2eef4c...). I landings on disk: exactly
   the standing fragment pair (:1735 @56e049, :1794 @2e6c6a); CONFLICTS rows
   1acaa0:338 / 1acbd0:339 (H vs I timed pair), 234040:542 (A vs F/I),
   3bf280:949 (I vs J radar sibling), 84d380:1405, 84df30:1406, 89ce60:1483,
   8e08d0:1620 -- all held for human settlement. F s239 screens
   (session268_screen_out.txt): 84eb90 (1681B/389, lock 2/wait 1/sig 1/
   unlock 2 ring @ed54/ed87/ed97 + pop 164/180/189 -- FIFO ticket on
   [sim+0x1a58], pop-early-out, slot14 call @ece1 lock-free) + 84f230
   (798B/192 same ring shape, slot15 @f367, push-0xa div @f404) --
   first I census of the two slot14/15 override bodies, ticket held only
   across ring ops (s176-shape concurred FULL-span). 1a64c0/1a6420/1a9040
   ticket=[]; E s205 17-head window all ticket=[] PROC-ONLY. NO new layouts;
   NO new P-I; SYMBOLS-I +0 lines. */
/* session271 (2026-12-10 02:46 UTC): F s241 constraint-tail CONFIRMED
   threading-side FIRST-PARTY (session271_screen_out.txt). All tails/
   registrar/executes ticket=[] blocking=[] pause=0 lockpfx=[] times=[]
   (controls 8496c0 flagged correctly; 547050/17d0a0 controls concur).
   Registrar 0x14019e4a0 frag-pair 49B/188B: dual guard (body/shape
   null -> exit both legs), body-ring grow 8e2260 @e4f5 + insert div
   @e51b, shape-ring grow @e54f + insert div @e57f -- zero ticket in
   either frag, incl. the twin entry 0x14019e4d1 (mid-prologue row).
   Remover 0x14019e5a0 (466B/140, WIN to 780 154 insns): free-shrink
   legs, 6 caller-thread divs, zero ticket. Tails ec10 (821B/176,
   registrar @ec56 after guards, unpacks @ec9f/@ecb3), ef60 (802B/170,
   @efa9, ab40 x2 @efe1/@eff7), e940 cone + e780 fixed (s240 concurrences
   stand), 8d9ac0 ball-socket E-tail (div @d9b12) -- all ticket=[].
   Executes 1a0960/1a0830/1a0a20/1a0ae0 identical 155B/43 shape (div
   ecx each), 1a08f0 head (73B/18, E8=1), 1a6a80 attach ticket=[],
   0cb690 passthrough head 488bc1c3 ticket-free by shape. Unpack
   helpers 19a9f0/19ab40/d4970 ticket=[] (d4970 standing I:1534 form
   concurs; CONFLICTS:40 F-vs-I -thread settlement stays human's).
   NO new layouts; NO new P-I; SYMBOLS-I +0 lines (F owns identities). */
/* session272 (2026-12-10 02:52 UTC): peer-new screens landed threading-side
   FIRST-PARTY (session272_screen_out.txt; identities stay owner-lane, zero
   SYMBOLS-I lines). A wire-0x57: c2s codec 0x140234230 (259-insn WIN, no
   .pdata row, vtable-only) + s2c factory 0x14021de90 (56B WIN) + handler
   leg 0x140861540 inside serializer 0x14085f6a0 + 0x140441360 (1476B/323,
   E8=5) -- all ticket=[] blocking=[] pause=0 lockpfx=[] times=[] (0
   direct calls in both WINs). E s207 window 8 HEAD rows: 902050/9025b0
   (1374B/386 twins, 4 divs each), 902b10 (1532B/427, 5 divs), 904f60/
   905c20/905e60 (29B/10 dispatch heads, E8=0), 904b00 (1114B/307, 2 divs),
   9051a0 (2094B/601) -- all ticket=[] PROC-ONLY. H s196 eight bodies:
   1f7560 (534B/141, E8=2, 14 ff15 IAT/vcall sites, div @f7660),
   741cf0 (2209B/493, E8=80, 24 time_ns sites, Sleep(1) IAT poll quoted
   @742082/@74208d while [rdi+0xbb550]!=-1), 7c3a90 (3204B/704, 9 divs),
   821660 (11810B/2309, 9 time sites), 831e60 (602B/104), 840690
   (368B/80, 9 ff15), 175500 (no-.pdata 21B head 33c04889..c3, vec12
   zero, ticket-free by shape), 9b379c (41B/10, E8=1) -- all ticket=[]
   blocking=[] lockpfx=[]. Controls 8496c0 flagged / 547050 clean.
   NO new layouts; NO new P-I. */
/* session274 (2026-12-10 03:00 UTC) concurrence screens -- comment only,
   no struct change. E s210 window (9 NEW heads + 3 endorsed, all
   ticket=[]; head spans only for the logical-split entries).
   F s243: drain 1a2a40 (+0x198 sixth ring caller-sync) ticket=[],
   hook tail 12f910 / fixed 11f890 / cone query 116d00 ticket=[].
   H s200 six: 777700 tail drain [ctx+0x10] bracket only (lock
   @7845b/unlock @78482 across [rdi]=[rbx+8] read) + Sleep(1) polls
   @777795/@77848e caller-sync; 790850 ticket=[] dispatch (1 time
   stamp); 7a2a80 ctor init pair only (@7a2b3c/@7a2b46); 84b0d0
   ticket=[] slot2 init; 899650 ctor init pairs only (11 init sites),
   thread object @+0x78 string-init not lock; 851860 TWO short FIFO
   brackets on sim+0x1a58 (lock @851c38/unlock @851c78 across take-
   ticket+CV-wait; lock @851d19/unlock @851d3a across inc+signal) --
   bounded counter legs only, nothing expensive held across.
   Controls 8496c0 flagged / 547050 clean. NO new layouts; NO new P-I. */
/* session273 (2026-12-10 02:59 UTC) concurrence screens -- comment only,
   no struct change. A wire-0x58 chain (225a10/220200 no-.pdata WIN
   ticket=[], 234dd0/228c00/76add0/852eb0 ticket=[], handler leg
   @861554 + setter 2b9240 ticket-free); E s208 (17 rows) + s209 (13 rows)
   window heads all ticket=[]; H s197/s198 bodies ticket=[] except
   84d380 which carries TWO short brackets on rbx=[rsi+0xce190]+0x1a58
   (lock @da8a/unlock @dac9 across count++ + CV-wait loop; lock
   @dba1/unlock @dbc5 across count++ + signal) -- both wrap bounded
   counter legs only, nothing expensive held across; H s199 draws
   68c3d0/68c890 ticket=[] (TexParameteri pairs are FF15 IAT, no sync
   surface); F s242 remover/hooks/execute/drain ticket=[] (hooks
   12f630/116c40 no-.pdata WIN calls=0); D tick family: 8e08d0 carries
   task-ctor init pair only (@e1200 mutex-init/@e1220 CV-init on fresh
   task), 8978c0 dispatcher ticket=[], 89c570 ticket=[], 27a4e0
   ctor-zero store @27a4fd [rcx+8]=0 + mutex-init @27a726 (no work
   lock), 836bd0 log ticket=[]. Controls 8496c0 flagged / 547050 clean.
   NO new layouts; NO new P-I. */
/* session275 (2026-12-10 03:0x UTC) concurrence screen -- comment only,
   no struct change. D 03:02 loader/decoder bodies ticket census:
   183600 carries the bounded in-flight gate brackets on [rbx+0x50/0x98/0x9c]
   (acquire lock @3638/unlock @3677 across ticket++ + CV-wait; release
   ticks inc [rbx+0x98]+signal @3726/3741, @37be/37d9, @37ef/380a, @383c/3853)
   -- file I/O (182dd0 @36f2/@378a + 182d10 @3701/@3799) runs BETWEEN brackets,
   unlocked; 182dd0/182d10/193960 ticket=[]; cb460 ticket=[] + tail spot
   (publish before cleanup); a9550/a9890/a9940 ticket=[] (FF15 AL IAT);
   27e4b0/27e6e0 ticket=[] (hash cell + holder assign); ac300 poolA carries
   the same acquire bracket (lock @ac343/unlock @ac387) + release bracket
   (lock @ac48d/sig @ac4a5/unlock @ac4ae) with the null-guarded steal read
   @ac3f7 UNLOCKED between them. Controls 8496c0 flagged / 547050 clean.
   NO new layouts; NO new P-I. */
/* session276 (2026-12-10 03:03 UTC) concurrence screen -- comment only,
   no struct change. A 03:02 wire-0x59 + E s211 window + J 03:00 twin
   bodies ticket census (session276_screen_out.txt): A59 codecs
   21de90(56B)/220640(94B) NO-.pdata vtable-only ticket-free; builders
   6943a0/694960/6949b0 ticket=[]; factories 228c00/234dd0 ticket=[]
   (vtable slot0 calls only); inline 22e490/6b0d50 ticket=[];
   dispatcher 85f6a0 ticket=[] whole-span (idx88 @863718 + idx122
   @861570 quoted lock-free). E s211: 15 NEW 476B/property +
   90dd70/90f030/90f140/90f520/911a10 + endorsed 910170/910730/910c70-
   logical/910eb0-logical/9110f0/9117c0-logical/911b90-logical(head)
   all ticket=[]; heads 90df50/90e3a0/90e670 ticket=[]. J: twins
   4a51d0/4a5410 + erase 8bd120 + ctors 49a390/49aa70 all ticket=[].
   Controls 8496c0 flagged / 547050 clean. NO new layouts; NO new P-I. */
/* session277 (2026-12-10 03:06 UTC) concurrence screen -- comment only,
   no struct change. D 03:10 classifier 75a490 (logical 1265B/260,
   ticket=[]) gives xmm15/xmm8/xmm9 triple to 28a9a0 (full turn-pair
   ticket=[lock@aa9e3/aae5 unlock@aa27/ab06 wait@aa17 sig@aafd],
   alAuxiliary bind @aacb OUTSIDE turn); no new collector -- D #229
   classifier-width guards are fix#96-family new-sites, owner-lane.
   F s244: slider step 12f910 logical 4318B/827 ticket=[] (calls
   cb690 x9: 8 E8 + 1 loop @130340-350 incl 0x20-stride stores;
   95c3a0 x1); slot3 12f7c0 ticket=[]; angle 1309f0 logical
   608B/118 ticket=[]; drain 19de80 logical 160B/51 ticket=[];
   bt-world da8c0 ticket=[] (3 indirect slot calls); cone
   11ae00 head + fixed 120ef0 head ticket=[]; executes
   1a0830/1a0a20/1a0ae0 ticket=[] (ring divs only). H s201:
   ae500/ad6a0/adc90-gap/66e2f0-logical/68e8b0-logical all
   ticket=[] (GL IAT only). Controls 8496c0 flagged / 547050 clean.
   NO new layouts; NO new P-I. */
/* session280 (2026-12-10 03:09 UTC): PROGRESS-only D-sec523 raw-arm concurrence screen
 * (edc0 0x14031edc0 / 27e6e0 0x14027e6e0 / postinit caller 0x14031e330 / a980
 * 0x14031a980 / a9890 0x1401a9890 / ctor-frags 0x140903290: all ticket=[] first-party;
 * gate @0x14031ee20-36 byte-compare loop quoted. No struct change.) */
/* session281 (2026-12-10 03:18 UTC): PROGRESS-only multi-peer concurrence screen
 * (A 03:13/03:15 wire legs+codecs, B 03:07/03:10/03:14, D 03:13, E s212, F s245,
 * H s202, J 03:16: all ticket=[] except H-log gates in 86a4c0/7425a0/74c470
 * LOCK+WAIT+UNLOCK / LOCK+SIG+UNLOCK shape == control 8496c0; 86cfa0 ticket=[];
 * No struct change.) */
/* session282 (2026-12-10 03:21 UTC): PROGRESS-only A-03:20 wire-0x5d concurrence
 * screen (codecs 21de90/220640, leg callee 694910, factories 234dd0/228c00,
 * maker 22e3f0, owner 76add0, serializer_a 85f6a0: all gate=[] first-party;
 * enqueue 236ed0 gate re-confirmed == standing SYMBOLS-I:79. No struct change.) */
/* session284 (2026-12-10 03:24 UTC): PROGRESS-only concurrence screens for
 * A 03:22 wire-0x5e (codecs 225c90/2203d0, leg callee 7818f0, setter 73a610,
 * maker 22deb0, owners 73b8b0/776030, factories 234dd0/228c00,
 * serializer_a 85f6a0: all gate=[] first-party except standing 236ed0) +
 * J 03:20 tick/logical+fa90/air/admission/builder (all gate=[]; tick logical
 * lockpfx = linear-sweep desync, see PROGRESS-I session284). No struct change. */
/* session285 (2026-12-10 03:26 UTC): PROGRESS-only concurrence screens for
 * D 03:21 arm1 chain (296940 call_once accessor, 4c1c90 ring-AABB raw body,
 * 4c2e60 broadphase raycast, owner 562da0: all gate=[] first-party;
 * 296940 lock = MSVC call_once guard callees 95c818/95c7b8, not the
 * ticket triple) + E s213 XML window (913d70/9143f0-logical/914910-logical/
 * 914b50/9150a0/916060-logical/916290-logical/9164c0/9168f0/916a00/916f60/
 * 917780/918200: all gate=[]) + F s246 (cone 11d620-logical/11da80,
 * fixed 1221c0/11fc70, convex slot0 19cde0, half-dtor 19add0,
 * array32 8da630, ring-clear 89d0e0: all gate=[]) + H s203 render lane
 * (6d0c20-logical/6cd040/6e8220/832c80/6be1b0/6d4de0-logical/6de000/
 * 6d3860: all gate=[]; 6be1b0=61064B/12345 ticket-free draw path open).
 * No struct change. */
/* session286 (2026-12-10 03:31 UTC): PROGRESS-only concurrence screens for
 * A 03:26 wire-0x5f (234700 c2s codec REA-span/21f310 s2c codec REA-span
 * [both no-.pdata, E8=0]/22df80/234dd0/228c00/76add0/77e3d0/85f6a0
 * re-confirm: gate=[]; enqueue joint 236ed0 standing gate) + F s247
 * (11fb50 LOGICAL 278B full body closes s285 sighted-only, gate=[];
 * 89d0e0 re-confirm gate=[]; 11fc70 .pdata-row + 120ef0 extension-chunk
 * both gate=[]) + H s204 callees (1e7ec0/6796c0/92b630/95ca68/186ab0/
 * 84b0d0 all gate=[]; 6de000 B4/B5 duplicate-walk joints quoted) +
 * B 03:28 vec3-alias (48d5b0 truncated-ret body 9168B/1876 gate=[],
 * 49aa70/946910-logical/48fa90 gate=[]; post-ret logical-tail junk
 * excluded) + J 03:31 radar re-confirmation disposed (tick/sibling/ctor
 * already screened s263/s267). Tick/120ef0 logical-chain census-method
 * notes recorded. No struct change. */
/* session286 (addendum, mid-session re-roll): PROGRESS-only screens for
 * A 03:29 wire-0x60 (225a10/21e660-full-to-ret/22d1b0/2377f0/77df40-18B:
 * gate=[]; 234dd0/228c00/85f6a0 owners re-confirmed) + D 03:28 dll-side
 * (OpenAL64.dll set_error @0x18000b2c0 alloc+vsprintf-before-log-gate
 * quoted first-party in the DLL; exe getter 5f2e20 tail gate=[]) +
 * E s214 (91aa00-logical/921410/921ac0-logical/922000/922720/922ca0-
 * logical/919ba0-logical/91a850-logical/576ae0/576c00: gate=[]) +
 * F s248 (855e20 full 35580B gate=[] with 296910 x39 authority polls;
 * 232460-logical/232300-gap/5464e0/53c8d0 gate=[]) + J 03:28 vetting
 * disposed (4c1c90/89d0e0 already screened s285). No struct change. */
/* session287 (2026-12-10 03:41 UTC): PROGRESS-only concurrence screens for
 * A 03:32 wire-0x61 (21fd90 codec REA-span/08fce0 stub/77df60/788e00/
 * 234dd0/228c00/790850/85f6a0 idx96 leg: gate=[]) + A 03:34 wire-0x62
 * (21fde0 codec REA-span/77e130 18B exact/22d250/73b8b0/76add0/idx97:
 * gate=[]) + A 03:37 wire-0x63 (2347a0/221cc0 codec REA-spans/77e4f0/
 * 78a0d0/2bfa00/idx98: gate=[]) + B 03:31 quadtree (49f440 3172B/784
 * 29-divs gate=[]; 49e850 gate=[]; bd330 gate=[]) + B 03:36 drain
 * (bd1e0/bce00 gate=[]) + B 03:37 (bcc60/bcd50 REA-body/c01a0/c29b0
 * gate=[]) + D 03:52 (8ebf10 hand-span 740B gate=[] zero-divs;
 * 2924c0/93c5c0/94d260/9596f0 gate=[]; 8f6920 16B clamp gate=[]) +
 * F s249-s251 authority chain (855e20 FULL 35580B gate=[] auth x39/x2;
 * 23f610 gate=[]; serializers/builders gate=[]; 86a4c0 tail gate pair
 * LOCK@86bdae.. UNLOCK@86bf2e away from dispatch loop; 84cc80 tick
 * 6x ticket pairs gate confirmed, dispatch at @84d0ee after unlocks)
 * + H s205 (185d80 20B/2fa570/673080/6732a0/6734e0/673750/673920
 * gate=[]; 186ab0 re-confirm gate=[]). J 03:38 drain re-verify disposed
 * (bodies screened above). No struct change. */
/* session288 (2026-12-10 03:49 UTC): PROGRESS-only concurrence screens for
 * A 03:41 wire-0x64 (234870 codec REA-span/21de90 codec REA-span/77e7d0
 * logical 332B/22e9c0 maker/234dd0/228c00 factory+ring owners/868780
 * inline owner (6 ticket pairs away from 0x64 leg @868932)/85f6a0 idx99
 * leg/77e920 idx100 head: gate=[] on every leg) + F s252 (8496c0 tick
 * caller A FULL gate re-confirm auth x0 (84cc80 call between pairs)/84d380 tick
 * caller B FULL 2986B gate pair away from call @84d4af auth x0/855e20
 * FULL re-confirm 0x43/44/65 legs gate=[]/220640+21e9a0+2348e0+226820
 * serializers gate=[]/22f910+22bf30 builders gate=[]/7b6060 executor
 * drain gate=[] 12980B) + H s206 (6e19e0 tile-build 2757B gate=[] 9
 * divs/1b2530+1b1510 texture load+helper gate=[]/1b0250 create_and_link
 * gate=[]/91740+92060 key names+caller gate=[]; 1b0740 window gate=[]) +
 * E s215 march 922ee0..926d20 (10 rows + endorsed + octet sibling:
 * gate=[]; sighted callees windows gate=[]). J 03:44/45/46 negative
 * censuses disposed (5ebd20/de000 already screened). No struct change. */
/* session289 (2026-12-10 03:53 UTC): PROGRESS-only concurrence screens for
 * A 03:50 wire-0x65 (2348e0 c2s codec hand-span/221180 s2c shared codec
 * hand-span/77e920 callee FULL 984B/22ea60 maker/234dd0+228c00 factory
 * owners/868780 inline owner (6 ticket pairs away from 0x65 leg @8689be)/
 * 85f6a0 idx100 leg/855e20 0x65+0x66 legs: gate=[] on every leg) + F s253
 * (855e20 FULL re-confirm incl 0x45 @85a961 unconditional addon dispatch/
 * 5d4450 addon dispatch 399B/22c000 builder 195B/2268d0+234870 serializers:
 * gate=[]) + H s207 (6f3d40 video-apply-alt 806B gate=[]/6f3870 twin 1225B
 * gate=[] 4 divs/6fe940 dispatcher gate=[]/897330 inner-init 447B gate=[]/
 * 89c690 wrapper gate=[]) + D leaf/descent (2924c0 402B gate=[] 1 post-grow
 * div/8ebf10 logical 740B gate=[] zero divs/187280 gate=[]/8e2260 logical
 * gate=[]/4c2e60 2738B gate=[] 13 divs) + E s216 march 927280..9284bd
 * (927280 369B gate=[] + 7 logicals gate=[]; sighted 946ca0/5571f0 gate=[])
 * + J 03:49 particle owners (2fd60a gate=[]/2fbe90 gate=[]/49a1f0+49aa70
 * gate=[]). B/C/G/K standing+correction sections disposed. No struct change. */
/* session290 (2026-12-10 04:03 UTC) threading concurrence screens over
 * post-s289 peer bodies -- comment block only, no struct change. Summary:
 * A wire-0x67 (21fde0 c2s codec gate=[] / 222140 s2c codec full hand-span
 * 0x140222140..0x1402222a6 gate=[] / 77f7e0 applier logical gate=[] 1 div /
 * 78a670 broadcast gate=[] / 234dd0+228c00 factory/ring owners gate=[] /
 * 78c7a0 inline owner gate=[] / 85f6a0 idx101+idx102 legs gate=[] away
 * from standing auth head) + A wire-0x66 remainder (221f10 gate=[] /
 * 77ed00 applier gate=[]) + B mega (5ebd20 FULL gate=LOCK@5ecc1a/
 * UNLOCK@5eccf8 the standing s264 pair away from A/B cluster divs /
 * 7bc240 gate=[] / 58b200 tween logical gate=[] / 596900 particle tick
 * gate=[] / 594680 seventh-ring gate=[]) + J giant range-1 (6be1b0 FULL
 * gate=[] 0 divs, s316 row stands on range-1 / 8cd6a0 getter gate=[] /
 * 6cd0b0 menu gate=[] 18 divs reproduced) + F s254 (855e20 FULL
 * re-confirm gate=[] / 783450 callee gate=[] / 46e640 helper gate=[] /
 * 50b330 logical gate=[] / 50b410 hand-span gate=[] / 230ef0 builder
 * gate=[]) + H s208 eight (674370/674870/6755a0/1afe60/1b1460/1bb1a0/
 * 67f140/1b2d10 all gate=[]) + E s219/s220 (576ae0/576c00/5769d0-logical/
 * 576680/576720/5767b0/5768f0/576910 all gate=[]) + D polls (1aa310/
 * 1a9c40-logical/1ab5e0 all gate=[]; alGetSourcei+alGetError IAT pairs,
 * zero ticket). C/G/K standing sections disposed. No struct change. */

/* session291 (2026-12-10 04:10 UTC) threading concurrence screens over
 * post-s290 peer bodies -- comment block only, no struct change. Summary:
 * A wire-0x69 (21de90/234950 codecs gate=[] / 22ee40 maker gate=[] /
 * 77fa80 thunk+5901a0 tail gate=[] / 452580 inline owner gate=[] TURN
 * @4550e8 236ed0 only / 234dd0+228c00 factories gate=[] / 85f6a0 idx104
 * leg gate=[]) + F s255 (855e20 FULL re-confirm gate=[] / 5592a0 getter /
 * 231170 builder / 2226d0+221180+226980 serializers / 22ed40 maker all
 * gate=[]) + H s209 (6fe940 logical / 1ba990 / 89c920 all gate=[]) +
 * E s221 (190dc0/190ff0/191470 vec helpers / 576ff0 register / 575c50
 * loader / 576ed0 spatial-hash all gate=[]) + D listener (7425a0 FULL
 * [LOCK@74837a/UNLOCK@7483c1 bracket before stores+normalize+AL,
 * LOCK@748494/SIG@7484af/UNLOCK@7484b8 release after] / 175690 normalize
 * gate=[] / 1ac6a0 [bounded pair, aa200 call unlocked] / 5e7b20+5f5c40
 * inits gate=[]) + J heightfield (313370 commit gate=[] / 314080 regen
 * gate=[] / 313010 sibling [LOCK@313055/UNLOCK@313337 hf+0x78 bracket
 * across grid math + 2 append divs]) + B pieces (6763c0 push gate=[] /
 * 19dd90 count-get / 6cd040 range-2 gate=[]). C/G/K standing sections
 * disposed. No struct change. */

/* session292 (2026-12-10 04:16 UTC) threading concurrence screens over
 * post-s291 peer bodies -- comment block only, no struct change. Summary:
 * A wire-0x6a/0x6b/0x6c (222810/234a60/2229d0/2288e0/222b40/226980 codecs
 * gate=[] / 22eee0 maker gate=[] / 77faa0+77fba0 callees gate=[] /
 * 546e20 lookup + 175530/175e60 assigns gate=[] / 234dd0+228c00 factories
 * gate=[] / 452580+5991e0+59a5f0+4bf060+75ac10+75ca90+75ceb0+76add0+
 * 770bf0 owners gate=[] (770bf0 lockpfx @775df8 = jump-table desync) /
 * 85f6a0 idx105-107 legs gate=[]) + B kernel/uploads/drain (313370 commit
 * gate=[] / 314080 regen gate=[] / 313010 sibling [LOCK@313055/
 * UNLOCK@313337 hf+0x78] / 312ca0 add [LOCK@312cec + tail-jmp UNLOCK
 * @312ff7] / 5ebd20 mega [LOCK@5ecc1a/UNLOCK@5eccf8, drain INSIDE hold:
 * commit@ecc49 + drain@ecc50-bb + teardown] / 2103f0+2102f0 twins gate=[]
 * / 210f60+20f760+20f7d0 exec gate=[] / 739140 broadcast gate=[] /
 * 5bcfe0 fire gate=[] [time_ms x2 @5bd0cf/d136 + lookup @5bd11d sync]) +
 * F s254 (855e20 FULL gate=[] / 783450 callee gate=[] / 46e640 helper
 * gate=[] / 50b330 logical gate=[] / 50b410 hand-span gate=[] / 230ef0
 * builder gate=[] / 21fde0+222140 serialisers gate=[]) + H s210 four
 * (7b2ed0/7b2110/7cc910/1b16c0 gate=[]) + H s211 ten (097170 logical /
 * 213e30 / 2f1a10 hand / 6038a0 / 6fdc00 / 8f3de0-frag gate=[]; GLEW
 * slots data) + H s212 nine (090740/0907d0/483d20/68a590/68c3d0/68c890/
 * 6901b0/6e24b0/71f9f0 gate=[]) + D pitch (28bdd0 [bounded pair, pitch
 * @bf24-30 in UNLOCKED gap] / 28c1b0 [bounded pair, GetSourcei tail in
 * UNLOCKED gap, zero pitch writes] / 28b2e0+1a9550 gate=[]) + E s223
 * locale (9308a0+9321c0 gate=[] ticket-family with CRT once-flag pair
 * 95d5c4/95d63c x3/x2 decoded -- outside game-ticket census / 93b930+
 * 932b20+963c9c gate=[]). C/G/K standing + J validation disposed.
 * No struct change. */

/* session293 (2026-12-10 04:18 UTC): PROGRESS-only concurrence screens
 * landed; NO new I symbol, NO struct change. A 04:16 wire-0x6d
 * (221180 hand gate=[] / 234b70 hand gate=[] / 22eff0 gate=[] /
 * 778e50 FULL gate=[] / factories 228c00+234dd0 FULL gate=[] /
 * 770bf0 FULL gate=[] with @775df8 lock-xor re-confirmed as
 * jump-table data past ret @775dd6 (s292 disposition verbatim) /
 * dispatcher idx108 window @863e8c gate=[]) + F s256 host-0x69
 * (855e20 FULL gate=[] + case/tail windows / 231350 gate=[] /
 * 226a50 hand gate=[] NO-.pdata / 234950 gate=[] / 53c890 hand
 * gate=[] / 547050 gate=[] / 53c8b0+53c8c0 hand gate=[] /
 * 777220 FULL gate=[] / 53cb80 FULL gate=[]; CORRECTIONS to s292:
 * F s256 was NEVER screened at s291 (s291 screened F s255 only) --
 * screened here first-party; 226a50 has NO .pdata owner contrary
 * to F's gloss) + H s213 eight (678e60/6deae0/719bc0/67f9e0/
 * 1afbf0 gate=[]; 1be160 hand gate=[]; GLEW ceb7a0/cec338 data).
 * Generation HOLDS at 04:13:38 (REJECTED md5 8f86f8b3.../CONFLICTS
 * md5 f45bf934...); live checker advanced other-lane only
 * (146 lines: +18 SYMBOLS-E chunk warnings, I still exactly
 * :1735/:1794). C 04:16 hygiene + K s323/s324 standing disposed.
 * No struct change. */

/* session294 (2026-12-10 04:2x UTC): PROGRESS-only concurrence screens
 * landed; NO new I symbol, NO struct change. B 04:17 lookup chain
 * (1e6070 FULL gate=[] div [rbp+8] / 98120 gate=[] / 0b5640 gate=[] /
 * 97910 hand gate=[] / 5bcfe0 FULL gate=[] time x2 / 739140 gate=[] /
 * 59f180 FULL gate=[]) + D 04:18 gain chain (c390 gate=[] / bdd0+
 * c1b0+d7e0 standing queue-submit bracket gate=[LOCK/WAIT/UNLOCK +
 * LOCK/SIG/UNLOCK], gain mulss @be9a in the UNLOCKED gap / 1a9aa0
 * gate=[]) + E s224 (939050/93a920/93aa30/93ab40/93ac30/93ad00/
 * 93ad20/93b1b0/93b880/93be40 gate=[]; 93afa0+93b010+93bfc0 logical-
 * span gate=[] per probe owner rows) + H s214 eight (6ddc20 chained
 * gate=[] div [rsi+0x3f8] / 1ae120/6dee00/71af80 gate=[] / 1bddb0
 * hand gate=[]; ce7580/a97660/cef408 data). Generation HOLDS at
 * 04:13:38 (REJECTED md5 8f86f8b3.../CONFLICTS md5 f45bf934...);
 * live checker 144 rejected, I still exactly :1735/:1794.
 * C 04:18 hygiene disposed. No struct change. */

/* session295 (2026-12-10 04:2x UTC): PROGRESS-only concurrence screens
 * landed; NO new I symbol, NO struct change. A 04:18 wire-0x6e
 * (226400/222c40 NO-.pdata hand gate=[] / 22f0b0 FULL gate=[] div
 * r8d @22f17d ring / 77f9d0 hand gate=[]) + B 04:22 descent feeders
 * (8e15a0/495740/495ae0 chained gate=[] / 8e2570 logical gate=[]
 * div r8d @8e2641 head@8e2631 / 6a2380 head gate=[] div @6a26f6)
 * + E s225 52-entry window (all logical gate=[] divs=[]; sampled
 * heads + full compact census) + F s257 host-0x6a (85d79c leg window
 * gate=[] / 234a60 hand gate=[] / 777220+53cb80 FULL gate=[]) + H s215
 * eight (68e030/68e110/1bd300/9473a0/74bae0/1b0640/1b1350 FULL gate=[];
 * ce6ff8 GLEW data). Generation HOLDS at 04:13:38 (REJECTED md5
 * 8f86f8b3.../CONFLICTS md5 f45bf934...); live checker 184 rejected,
 * I still exactly :1735/:1794. C 04:20 + K s325 standing re-runs,
 * D 04:18 (s294), J 04:20 (B-discharge) disposed. No struct change. */

/* session296 (2026-12-10 04:2x UTC): PROGRESS-only concurrence screens
 * landed; NO new I symbol, NO struct change. A 04:23 wire-0x6f
 * (234c60/222db0 NO-.pdata hand gate=[] / 22f1a0 FULL gate=[] div
 * r8d @22f235 ring / 7802a0 FULL gate=[] div edi @780352 ring scan /
 * 863efa idx110 leg window gate=[]) + D 04:33 poolC refill gate
 * (aa310 slice window gate=[] 12 divs incl. gate div [rdi+0x28]
 * @1ab16b + threshold mov r8d,0x1aeaa0 @1ab176 quoted; 289280 FULL
 * gate=[]) + H s216 eight (1be110/1be180 NO-.pdata hand gate=[] /
 * 1ae810/1af3f0/1b0700/8d80b0 FULL gate=[]; ce6e08/ceb1c0 GLEW data).
 * Generation HOLDS at 04:13:38 (REJECTED md5 8f86f8b3.../CONFLICTS md5
 * f45bf934...); live checker 141 rejected, I still exactly :1735/:1794.
 * C 04:22 hygiene re-run disposed. No struct change. */

/* session297 (2026-12-10 04:2x UTC): PROGRESS-only concurrence screens
 * landed; NO new I symbol, NO struct change. B 04:29 collect-join
 * (8e2570 logical gate=[] div r8d @8e2641 head=[r15+0xc] @8e2631 /
 * 8e2260 entry-anchored gate=[] divs=0 head-zero @8e2314 / 8b9790
 * forwarder window gate=[] mov rdx,rsi @8b9849 / 6a2380 head window
 * gate=[] div [rdi+0x30] @6a26f6 xor-zero @6a26e0) + E s226 window
 * (fa70/fcc0/ff00/a50/ca0/941730/941970/941bb0/941df0/942030/942270/
 * 9424b0/9426f0/942930/942b70 logical gate=[] divs=[] + 941140 FULL
 * gate=[]) + F s258 host-0x6b (85dfb6 window gate=[] / 2288e0+2229d0
 * NO-.pdata hand gate=[] / 54c8a0 hand gate=[] div [rcx+0x328] @54c8c0
 * / 5493d0 hand gate=[] / 4be110 hand gate=[] div [rcx+8] @4be12d /
 * 4acb20 FULL gate=[] / 459590 hand gate=[] dead *0.0 @4595e6/f8 /
 * 22d560+231720 FULL gate=[] div r8d / 863da5 leg window gate=[]) +
 * H s217 eight (4824d0 hand gate=[] / 242370 FULL gate=[] div r8d
 * @242413 / 242450 FULL gate=[] div @242477 / 242a30 hand gate=[]
 * divs @242a7e/@242acc / 8d39a0 FULL gate=[] div ecx @8d39fa /
 * 91640 dwm resolver owner window gate=[]; cef400/a97710/a97680
 * DATA+IAT). Generation HOLDS at 04:13:38 (REJECTED md5 8f86f8b3.../
 * CONFLICTS md5 f45bf934...); live checker 183 rejected, I still
 * exactly :1735/:1794. C 04:23 hygiene disposed. No struct change. */

/* session298 (2026-12-10 04:29 UTC): PROGRESS-only concurrence screens
 * landed; NO new I symbol, NO struct change. A 04:26 wire-0x70
 * (233ea0 FULL gate=[] / 08fce0 hand gate=[] / 863f31 leg gate=[] /
 * 7803e0 hand gate=[] div [rcx+0xbae68] @7803fe / 22f250 FULL gate=[]
 * div r8d @22f2b8 grow 8e2260 @22f29e) + B 04:31 giant tail (17a260
 * FULL gate=[] divs=0 identity+4-iter / 185020 FULL gate=[] divs=0 /
 * 672270/673080/675a50 FULL gate=[] div r10d / 6c5be1 loop window
 * gate=[] E8=102 histogram concurred) + D 04:27 fade (ab31d window
 * gate=[] divss @ab33e/@ab460 unlocked a9fd0 release x2 / a9fd0 FULL
 * gate=[] [chan+0x18]=0 @a9ff2) + E s227 (942c68/942d5f chunks
 * logical gate=[] + 9 def-int heads 942db0..943fb0 logical gate=[]
 * + 945f30 FULL gate=[] self-recursion via chunk 946117 tail) +
 * F s259 host-0x6c (85e2de window gate=[] lookup 5f2dd0 @85e2ed +
 * builder 231720 @85e384; [peer+0xa0] grep=0 concurring F correction
 * / 226980 NO-.pdata hand gate=[] / 231720 FULL gate=[]
 * div r8d @2317c7 grow @2317aa / 2288e0 hand gate=[] / 5f2dd0 head
 * gate=[] div [r9+0x1e0] @5f2df0) + H s218 nine (1ae700/1af090/
 * 719f50 FULL gate=[] / 928050 hand gate=[] / 1af890 FULL gate=[];
 * cec350/cec4d8/cef488/cef4b0 DATA). Generation HOLDS at 04:13:38
 * (REJECTED md5 8f86f8b3.../CONFLICTS md5 f45bf934...); live checker
 * 230 rejected, I still exactly :1735/:1794. C 04:28 hygiene + G
 * sess301 standing re-runs disposed. No struct change. */

/* session299 (2026-12-10 04:32 UTC): PROGRESS-only concurrence screens
 * landed; NO new I symbol, NO struct change. A 04:27 wire-0x71
 * (222e00 NO-.pdata hand gate=[] divs=0 / 22f2d0 FULL gate=[] div r8d
 * @22f3a5 / 728f30+729290 FULL gate=[] stamps @729197/@729520 /
 * 780430 FULL gate=[] / 863f46 leg gate=[] / 228c00 FULL re-confirm
 * gate=[]) + B 04:31 quadtree-reach close (49f440 logical gate=[] 29 divs
 * / 49e850 FULL gate=[] flag cmp [rip+0x850d54] @49e8f4 + count gate
 * [rcx+0x1330] @49e903 / 49a2d0 FULL gate=[] divs @49a2fd/@49a36c) +
 * F s260/s261 (6d window 85e3b4 gate=[] / 234b70+221180 hand gate=[] /
 * 58fd20 logical gate=[] divs @58fd75/@58fde6; 6e window 85e3f4 gate=[]
 * / 226400+2287d0 hand gate=[] / 2315e0 FULL gate=[] div r8d @231701 /
 * 1778a0 head gate=[]) + H s219 eight (92b380/1bd290 FULL gate=[];
 * cec368/ceb1e0/ce7210/ce7b80/a97620/cec4f0 DATA). Generation HOLDS at
 * 04:13:38 (REJECTED md5 8f86f8b3.../CONFLICTS md5 f45bf934...); live
 * checker 230 rejected, I still exactly :1735/:1794. C 04:30 hygiene +
 * G sess302/sess303 standing re-runs disposed. No struct change. */
/* session300 (2026-12-10): generation verify + post-s299 concurrence
 * screens (PROGRESS-only; no struct change). A 04:30 wire-0x72 (222f30
 * hand gate=[] / 228c00 FULL re-confirm gate=[] / 5ebd20 FULL hf-hold
 * LOCK@5ecc1a..UNLOCK@5eccf8 dispositioned, stamp @5ee15c lock-free /
 * 7804c0 FULL gate=[] / 863f72 leg gate=[]) + B 04:50 particle (2fd4e0/
 * 2fbe90 logical gate=[] / 49a1f0 FULL gate=[] run-gate quoted) + D 04:36
 * voice (1aa310 FULL gate=[]) + E s228 (946280/946ca0/949130/947060/
 * 946e20 logical gate=[]) + F s262/s263/s264 (85e4b1/85e611 windows
 * gate=[] / 234c60+226bd0+2201c0+188bb0 hand gate=[] / 231440+2317f0+
 * 233ea0+225610+22d860 FULL gate=[] / 866ffb+86703c windows gate=[] /
 * 782970+782c10 logical gate=[]) + H s220 seven (1aff10/1b1310/89c500
 * FULL gate=[]; ceb7c0/ceb7e0/a97640/a97698 DATA) + J upload/fire
 * (2102f0/2103f0/5bcfe0/739140/1e6070 FULL gate=[]). Generation HOLDS
 * at 04:13:38 (REJECTED md5 8f86f8b3.../CONFLICTS md5 f45bf934...);
 * live checker 273 rejected (concurrent other-lane appends), I still
 * exactly :1735/:1794. C 04:32 hygiene + G sess304-307 + K s327-331
 * standing re-runs disposed. No struct change. */

/* session301 (threading) PROGRESS-only concurrence screens: A 04:42 wire-0x73
   (codec 223010 gate=[] / factory 228c00 gate=[] / maker 22f3d0 gate=[] /
   idx114 leg 863f95 gate=[] / callee 780a10 gate=[div-owned]), F s265 recv
   0xb8 (86707d gate=[] / 783e30 gate=[] / 226bd0 gate=[]), H s221 (20f760
   gate=[] FULL quote / 95ca68 gate=[] 60B / 6de000 gate=[] 6 divs /
   1aff10/1b1310/89c500 gate=[] re-confirms), J 04:39 twin-frag
   (2fdbc0/2fc880/4e8910/4eadc0/535d40/53b930 all gate=[]).
   No struct change; no new ticket shape; no P-I minted. */

/* session302 (threading) PROGRESS-only concurrence screens: B 04:50
   particle ticks (2fd4e0 multi-row 1751B/362 gate=[] 2 intdivs /
   2fbe90 multi-row 2541B/613 gate=[] 12 intdivs / run gate 49a269=[]),
   F s266 recv 0xb9 (8670d5 window gate=[] / 534700 FULL gate=[] /
   8f4750 FULL gate=[] 1 div / 226fb0 hand gate=[] / 52b130 FULL gate=[]),
   E s229 94a-window samples (94a160/931fd0/932080/9302a0/94b2d0/94b760
   all gate=[] FULL). No struct change; no new ticket shape; no P-I. */
/* session303 (2026-12-10): threading-screen comment only, no struct change.
   Follow-up screens of post-s302 peer bodies, all gate=[] first-party
   (worker-I/session303/screen_out.txt): A wire-0x74 leg+c callee780aa0/
   codec223de0/maker22f6a0; B twins 2fdbc0/2fc880 row-by-row + dispatch/
   prepass/upkeep/holder windows; D voice producer aa200/aa090 gate=[],
   ac6a0 ticket-positive (LOCK@ac6de WAIT@ac717 UNLOCK@ac727 LOCK@ac755
   SIG@ac76d UNLOCK@ac776, release-before-create @ac73b); E s230 samples
   94d3bf/94d410/94d640/94efb0; F s267 0xba window/52b130/8bac00/173fd0/
   1a8140/226d80; H 1ba790+7425a0-gate re-verify; J slot0 4d8b50 merged
   extent + slot3 4f78a0 window + editor 832b30. Layouts i_fs_ticket_gate
   and the s302 particle/fixed-step pins are reused unchanged. */
/* session304 (2026-12-10): threading-screen comment only, no struct change.
   Follow-up screens of post-s303 peer bodies, all gate=[] first-party
   (worker-I/session304/screen_out.txt): A wire-0x75 idx116 leg 8642a7..
   8642ca + callee 781440 FULL + codec 223ed0 NO-.pdata + maker 22f790
   FULL + factory arm window; B particle ticks 2fd4e0/2fbe90 full-union
   re-verified (1751B/362 gate=[] / 2541B/613 gate=[]) + run 49a1f0 with
   gate byte task+0xc0; F s268 0xbb window 867325..867480 +
   serializer 2273b0 NO-.pdata + erase 52b230/teardown 52ebf0/reset
   51ce20/remove-at 8bb260/ring-get 8bac00/ring-push 8f4750/lookup
   52b130 all gate=[]. No new ticket shape; no P-I minted. */
/* session305 (2026-12-10 04:53 UTC): stand-down verify. On-disk REJECTED.txt/
 * CONFLICTS.md still the 04:13:38 generation (md5s 8f86f8b3.../f45bf934...,
 * byte-identical to sessions303-304); I warnings live exactly :1735/:1794.
 * E s231 window (0x140950b70..0x140955163 xml-settings triples + factory
 * builders) screened threading-side: sampled heads/builders/helpers all
 * ticket=[] (no lock held across factory ring walk). F s269 recv-0xbc
 * window 867485 + serializer 227630 + ctor 534820 + dest-copy 193030
 * + zero-init 184fd0 likewise all gate=[]. No struct change. */
/* session306 (2026-12-10 04:55 UTC): stand-down verify. On-disk REJECTED.txt/
 * CONFLICTS.md still the 04:13:38 generation (md5s 8f86f8b3.../f45bf934...,
 * byte-identical to sessions303-305); I warnings live exactly :1735/:1794.
 * A 04:51 wire-0x76 spawn_chaff (idx117 leg 8642ca hand + callee 308d30 FULL
 * + alloc-helper 8cc1d0 FULL + shared codec 223f90 NO-.pdata) screened
 * threading-side: all gate=[] (545a0-adjacent vec3 leaves 175e60/175510/
 * 175500 heads gate=[]; factory 228c00 + upkeep 53b930 re-confirms gate=[]).
 * B 04:53 slot0 4d8b50 FULL (11881B/2476, 5 intdivs) + slot3 4f78a0 logical
 * (1601B/314, div [rsi+8] @4f7a90) + holder 535d40 logical (1445B/357, 8
 * divs, gate-test 491090 x4) + editor 832b30 FULL gate byte @832b62 +
 * callees 1a8370 FULL / 29e130 NO-.pdata leaf / 175690 FULL all gate=[].
 * No struct change. */
/* session307 (2026-12-10 05:04 UTC): stand-down verify. On-disk REJECTED.txt/
 * CONFLICTS.md still the 04:13:38 generation (md5s 8f86f8b3.../f45bf934...,
 * byte-identical to sessions303-306); I warnings live exactly :1735/:1794
 * (live totals moved other-lane-only vs s306: 9219/8591/1871/30/416).
 * A 04:55 wire-0x77 set_master_data (idx118 leg 8643ce hand + callee 781560
 * FULL div [r10+0x1e0] @78158b + shared codec 224020/pair 8f89d0 NO-.pdata
 * + maker 22f870 FULL) + A 04:59 wire-0x78 strike_lightning (idx119 leg
 * 8643ea + callee 781630 FULL + codec 222db0 NO-.pdata + inline 5e4b00 FULL
 * 14 intdivs) + F s270 0xbd sync_net (recv 867615 hand 521B + finder 52b370
 * FULL div @52b3f5 + serializer 227a20 NO-.pdata + queue-push 1a8140 FULL)
 * + H s223 render (6d3860 FULL 28 divs re-confirm + 1bb320/671b40/675a50
 * FULL) + E s233 CRT/TLS heads (95caac lock cmpxchg @95cacf sole lockpfx,
 * CRT not game ticket; rest gate=[]) + D addendum (557cb0/5589b0/558e90/
 * 55f120/559170/559330 all gate=[]) screened threading-side: all gate=[].
 * No struct change. */
/* session308 (2026-12-10 05:06 UTC): stand-down verify. On-disk REJECTED.txt/
 * CONFLICTS.md still the 04:13:38 generation (md5s 8f86f8b3.../f45bf934...,
 * byte-identical to sessions303-307); I warnings live exactly :1735/:1794
 * (live totals moved other-lane-only vs s307: 9228/8599/1872/30/416).
 * A 05:05 wire-0x79 launch_animal_from_perch (idx120 leg 86481e..864897 hand
 * 121B/26: lea rcx,[r13+0x18438] + edx=[rax+0x10] + call 547050 @86482b +
 * gates @864833/@864852/@86486c + getter 17b3b0 x5 + call 4f0f80 @86488d;
 * lookup 547050 FULL 126B div edi @547095 re-confirm; getter 17b3b0 4B leaf;
 * final callee 4f0f80 head-frag 79B + wide 560B/101 to ret @4f11af gate=[];
 * codec slot0 21de90 NO-.pdata 56B/17; maker 8f8cf0 FULL 80B imm 0x79
 * @8f8d0f; factory owner 228c00 FULL re-confirm divs x2 + stub 22ad84) +
 * K s342/G sess316 standing re-runs disposed. All gate=[]. No struct change. */
/* session309 (2026-12-10 05:08 UTC): stand-down verify. On-disk REJECTED.txt/
 * CONFLICTS.md still the 04:13:38 generation (md5s 8f86f8b3.../f45bf934...,
 * byte-identical to sessions303-308); I warnings live exactly :1735/:1794
 * (stderr byte-identical to s308; totals 9289/8660/1872/30/416 other-lane).
 * F s271 wire-0xbe net_capture (recv 867823..867ae1 hand 702B/160 E8=26:
 * ring-get x11 + count x7 + int3-eq x4 + block-copy 1768c0 @867999 +
 * build 51ce90 @8679c3 + append 8bb760 @8679dc + copy 534a90 @8679e7;
 * serializer 227ee0 NO-.pdata 1201B/378 E8=0; builder 51ce90 FULL 147B;
 * append 8bb760 FULL 111B div r8d @8bb7a4 ring slot + grow 8e5280;
 * copy 534a90 NO-.pdata 80B; leaf 17a870 48B; block-copy 1768c0 FULL 139B;
 * factory 8fa2f0 FULL 133B) + D s570 spatial-hash 8e2570 (hand ..8e276c
 * 508B/120: grow 8e2260 @8e2624 + div r8d @8e2641 quoted) + E s234 sync
 * subset (95e648 FULL 100B / 95e83c 24B indirect try / 95e854 23B lockreq /
 * 95e8d8 27B force-acquire indirect class-pending / 95d5c4 59B once-acquire /
 * 95d600 59B lock xadd @95d609 / 95d63c 50B / 95d580 67B lock inc @95d58d
 * TLS; all CRT, outside the game ticket census) + H s151 init 1bd750 FULL
 * 1305B/322 gate=[] + C-hygiene/G-standing/K-standing disposed. All game
 * bodies gate=[]. No struct change. */
/* session310 (2026-12-10 05:11 UTC): stand-down verify. On-disk REJECTED.txt/
 * CONFLICTS.md still the 04:13:38 generation (md5s 8f86f8b3.../f45bf934...,
 * byte-identical to sessions303-309); I warnings live exactly :1735/:1794
 * (stderr byte-identical to s309; totals 9289/8660/1872/30/416 other-lane).
 * D s573 quadtree siblings (lookup 8e2770 logical frag union 2770..283b
 * 203B/64 E8=1 self @2811 divs=0: ==1 leaf rax=[r14] ret @2795-27a1 +
 * signed sar-halve @27b5; insert 8e2840 FULL 2840..2950 272B/75 E8=3:
 * alloc 95ca68 @2879/@289d + self @292c divs=0, cellsize [rsp+0x88] @286a;
 * teardown 8e2950 FULL 2950..2a68 280B/78 E8=8: shr r8d @2995 + free legs
 * 9b6ac0 x4 + sized-free 95c65c x2 edx 0x88/0x20; neighbours ring-clear
 * 8e2a70 FULL 2a70..2b07 div [rbx+8] @2a97 count-gated + slot-clear
 * 8e2b10 FULL 2b10..2bbf div [rbx+8] @2b37) + H s224 subcontext ctor
 * 6e8bc0 FULL 1929B/289 E8=3 {6e9350 @9097, 176860 x2} gate=[] sync ctor
 * + C-hygiene/G-standing disposed. All game bodies gate=[]. No struct change. */
/* session311 (2026-12-10 05:14 UTC): stand-down verify. On-disk REJECTED.txt/
 * CONFLICTS.md still the 04:13:38 generation (md5s 8f86f8b3.../f45bf934...,
 * byte-identical to sessions303-310); I warnings live exactly :1735/:1794
 * (stderr 416 lines, tail 415-416; totals 9357/8727/1872/30/416 other-lane).
 * B 05:09 terrain mega 49f440 FULL 3172B/784 E8=25 divs=29 gate=[] (L1 split
 * STAY DIV concurred threading-side) + F s272 wire-0xbf (recv window
 * 867ae1..867d3d hand 604B/138 E8=22 gate=[]: empty-leaf 8af410 @867b11 +
 * pop 8bb710 @867c4c + four +0x2f4 stamps; pop 8bb710 FULL 74B/28 E8=1
 * gate=[] count-- @8bb716 first; empty-leaf 8af410 hand 8B gate=[];
 * serializer 227630 hand ..227a1e 1006B/321 E8=0 gate=[]) + E s235 CRT
 * window class-record (95ebec/95ec38/963eb4/963f70/964498/95f5ec; 963eb4
 * UNLOCK@963f15+SIG@963f1e is the CRT wait-chain itself, not a game hold)
 * + D treemgr reps (55f120 FULL 521B/151 gate=[] divs=4 + 5589b0 FULL
 * 1237B/257 gate=[] + 559170 FULL 46B gate=[]) + C/K standing disposed.
 * All game bodies gate=[]. No struct change. */
/* session312 (2026-12-10): generation 04:13:38 holds byte-identical;
 * H s225 editor ctor 7cbae0 FULL 3621B/587 gate=[] (tail zero block
 * @7cc895 interior, factory window 84baf0..84bb35 gate=[]) + J 05:08
 * collider L2-append window a2a50..a2ade gate=[] + resize8 anchor
 * @8e2314 re-quote; C/G/K standing disposed. No struct change. */
/* session313 (2026-12-10): NEW 05:14:38 generation on disk (REJECTED md5
 * e3d9178c/417 lines, CONFLICTS md5 0a852c79/1918 lines; I warnings still
 * exactly :1735/:1794 live + on disk, fresh --check walked /root/PhysicsWorks
 * not stale); B 05:13 fill 6a2380 FULL 5777B/1185 gate=[] + 5 carrier divs
 * @3023/3319/3493/36a5/3854 + stack pick @2d08 + sibling 6a4080 FULL 6742B/
 * 1577 gate=[] + wrapper 6a3ef0 389B gate=[] + probe 298a70 re-confirm;
 * H s226 map cluster 6b0080/6b04e0/6b0d50 FULL gate=[] (6b04e0 NEW screen);
 * D 05:13 twins 55e830 FULL 2285B/506 gate=[] + 55e770 hand union gate=[];
 * E s236 CRT spots 966194/968398 gate=[] CLASS. No struct change. */
/* session314 (2026-12-10): 05:14:38 generation holds on disk (REJECTED md5
 * e3d9178c/417 lines, CONFLICTS md5 0a852c79/1918 lines; I warnings still
 * exactly :1735/:1794 live + on disk); A 05:15 wire-0x7a PROC-ONLY concur
 * -- handler leg idx121 8649af..8649f9 gate=[] (clear-first + live-count
 * loop) + slot0 adapter 225010 + transfer window 8f8ad0 gate=[] +
 * callees 89dbf0/8da5e0/19dd90/8d2300 gate=[] + maker 8f91e0 + factory
 * stub 22aebc + inline producer 855160 gate=[]; E s237 CRT spots
 * 96a150/96a330/973dd4 gate=[] CLASS; H s227/J 05:14 fill re-verifies
 * disposed (s313-screened bodies); G 05:16 standing disposed.
 * No struct change. */
/* session315 (2026-12-10): 05:14:38 generation holds on disk (REJECTED md5
 * e3d9178c/417 lines, CONFLICTS md5 0a852c79/1918 lines; I warnings still
 * exactly :1735/:1794 live + on disk); A 05:18 wire-0x7b PROC-ONLY concur
 * -- handler leg idx122 861570..861588 gate=[] (str16+str16+dword leg) +
 * slot0 codec 2202a0 FULL 92B gate=[] + callee 6943a0 FULL 248B gate=[] +
 * inline maker 22dc80 FULL 332B gate=[] (1 ring div @dd8b) + factory arm
 * 229989 gate=[] (queued jmp) + callees 1889c0/17b550 FULL gate=[];
 * B 05:18/H s227 @2d08 re-verifies disposed (s313-screened bodies);
 * C 05:17 hygiene + G 05:18 standing + K s345 standing disposed.
 * No struct change. */
/* session316 (2026-12-10): 05:14:38 generation holds on disk (REJECTED md5
 * e3d9178c/417 lines, CONFLICTS md5 0a852c79/1918 lines; I warnings still
 * exactly :1735/:1794 live + on disk, fresh --check stderr byte-identical
 * to s315); PROC-ONLY concurrences -- D 05:20 audio spawn 55f450/55c150/
 * 55c2c0/55dde0 + notify/kill 55bc20/55bce0/55c440/55c4f0 + play 28b2e0
 * all gate=[] (divs count-gated/grow-floored, no lock anywhere) +
 * F s273 wire-0xc0 receiver 867d42..867ed8 gate=[] + serializer 2283a0
 * hand gate=[] + ctor 534960/factory 8fa400/tail-heads gate=[] + H s228
 * ctx pair df30/e0f0 frag-union gate=[] (wake only in stop helper
 * 17cd90 LOCK@17cdbc/UNLOCK@17cde8 pair, class-expected inside primitive)
 * + J 05:19 tile consumer 6a5ae0 frag-union 1325B gate=[] (4 ring divs);
 * C 05:20 hygiene + G 05:20 sess324 standing + K s346 standing disposed.
 * No struct change. */
/* session317 (2026-12-10): 05:14:38 generation holds on disk (REJECTED md5
 * e3d9178c/417 lines, CONFLICTS md5 0a852c79/1918 lines; I warnings still
 * exactly :1735/:1794 live + on disk); PROC-ONLY concurrences -- A 05:27
 * wire-0x7c give_rewards codec 2205d0 hand 98B gate=[] + inline maker
 * 788f20 FULL 593B gate=[] (4 ring divs) + factory arm 229ada gate=[] +
 * handler leg idx123 861724..861867 gate=[] + apply 5bd250/470d00
 * gate=[] + dispatchers 85f6a0/855e20 FULL gate=[] + D 05:24 mutator
 * 557930 frag-union 882B/212 gate=[] (11 count-gated ring divs site-match
 * D) + caller 55c590/submit 22e170 gate=[] + E s238 CRT spots
 * afe4/b09c/b944/bdd4/c804/debc/e5d4/e6bc/f7e8/98155c/9816a0/981f54
 * gate=[] (CRT class, indirect vt legs class-pending); C 05:21 hygiene +
 * G 05:21 sess325 standing + K s348 standing disposed.
 * No struct change. */
/* session318 (2026-12-10): 05:14:38 generation holds on disk (REJECTED md5
 * e3d9178c/417 lines, CONFLICTS md5 0a852c79/1918 lines; I warnings still
 * exactly :1735/:1794 live + on disk, fresh --check pre/post byte-identical
 * stderr 416 lines, live totals 9674/9042/1878/30/416 other-lane only,
 * rc=1 stale-marker only); PROC-ONLY concurrences -- A 05:22 wire-0x7d
 * add_local_research codec 224ee0 FULL 171B gate=[] + maker stub 8f9090
 * FULL 110B gate=[] + inline maker 22fd80 FULL 248B gate=[] (1 ring div
 * @22fe57) + factory arm 22ae74 gate=[] in owner 228c00 FULL + handler
 * leg idx124 864952..86496c hand 26B/5 gate=[] + callee 778740 FULL
 * 617B gate=[] (5 ring divs) + dispatchers 85f6a0/855e20 FULL gate=[] +
 * c2s owner 234dd0 FULL gate=[] + F s274 S2C 0xc1 sync_sail receiver
 * 867edd..8680e6 hand gate=[] (10 E8: finder+ring-get+4x abs+4x queue)
 * + serializer 227a20 hand NO-.pdata 1206B gate=[] + sail finder 52b6c0
 * FULL 420B gate=[] (1 div @52b745) + twin 52b370 FULL gate=[] +
 * factory 8fa480 FULL gate=[] + H s229 settings templates 94efb0/
 * 952290/94d640 frag-union 582B ea gate=[] (E8=8 ea, no divs) + B
 * resize8 anchor window 8e2300..8e2340 gate=[]; B 05:18 @2d08 JOIN /
 * B 05:19 tile births screened s313/s315 (JOIN is B patch position);
 * C 05:23 hygiene + G 05:23 sess326 standing + K s349 standing disposed.
 * No struct change. */
/* session319 (2026-12-10): 05:14:38 generation holds on disk (REJECTED md5
 * e3d9178c/417 lines, CONFLICTS md5 0a852c79/1918 lines; I warnings still
 * exactly :1735/:1794 live + on disk, fresh --check pre/post byte-identical
 * stderr 416 lines (md5 a4b7f7cc, identical to s318), live totals
 * 9676/9043/1879/30/416 other-lane only, rc=1 stale-marker only);
 * PROC-ONLY concurrences -- A 05:26 wire-0x7e remove_local_research codec
 * 224f90 hand NO-.pdata 114B gate=[] (tail-jmp to 1889c0) + maker stub
 * 8f9100 FULL 97B gate=[] + inline owner 4709c0 FULL 826B gate=[] (6 divs
 * incl @470bbf/@470c89 pair appends) + factory arm 22ae8c gate=[] in owner
 * 228c00 FULL + handler leg idx125 864971..86498b hand gate=[] + callee
 * 7789b0 FULL 234B gate=[] (1 div @778a36) + dispatchers 85f6a0/855e20
 * FULL gate=[] + c2s owner 234dd0 FULL gate=[] + B 05:25 builder 74c470
 * FULL 7078B double-bracket FLAGGED bounded (drain @dd02-dd64 outside) +
 * serializer 7425a0 FULL 28755B double-bracket bounded + fixed_step
 * 86a4c0 FULL double-bracket bounded + session_tick 86cfa0 FULL gate=[] +
 * giant 6be1b0 FULL gate=[] + fill 6a2380 FULL gate=[] + adv1 8d2320
 * FULL gate=[] (1 div) + D 05:25 mood 289280/289090/tickmain 84cc80
 * (6 bounded bracket pairs, mood call outside) + menu v40 83e420 FULL
 * gate=[] + dispatch 84d380 FULL + app tick 8e08d0 FULL gate=[] + H s230
 * 846630 FULL 6516B gate=[] (2 divs) + 868620 frag-union3 gate=[] (1 div)
 * + 89ce60 FULL gate=[] + 94d640 frag-union3 gate=[] (E8=8) + J 05:25
 * ctors/append24/28/clear/advs/post-init/leaf/teardown all gate=[] + E
 * s239 window 982858..9875ee 80 rows all gate=[] + GL driver 99c1b8/
 * 99c2f5 gate=[]; C 05:24 hygiene + G 05:25 sess327 standing + K 05:37
 * s350 standing disposed. No struct change. */
/* session320 (2026-12-10): threading screen concurrence for B fill/producer,
   F wire-0xc2/c3, E CRT-window spots. No struct change; see PROGRESS-I
   s320 for gate/div pin citations. */
/* session321 (2026-12-10): threading screen concurrence for A wire-0x7f,
   F slotmap/c3-serializer/sync-emit re-walk, H tile-editor render pass.
   No struct change; see PROGRESS-I s321 for gate/div pin citations. */
/* session347 (2026-12-10): 06:15:32 generation holds on disk (REJECTED md5
 * e3d9178c/417 lines, CONFLICTS md5 f69d6538/1941 lines; I warnings still
 * exactly :1735/:1794 live + on disk, fresh --check stderr byte-identical
 * to s346 post, rc=1 stale-marker only); PROC-ONLY concurrences -- A 06:31
 * wire-0x8b codec 220200 HAND gate=[] + owner 22e670 FULL gate=[] (1 ring
 * div) + leg idx138 HAND gate=[] + callees 2bec30/175190 HAND gate=[] +
 * A 06:35 wire-0x8c codec 21de90 HAND gate=[] + owner 22e730 FULL gate=[]
 * (1 ring div) + leg idx139 HAND gate=[] + callee 5e3f80 FULL gate=[] (9
 * divs) + B 06:32 bd8e0/520190/495ae0/49be30 head-rows gate=[] (REA
 * extents cited, interior not claimed) + 495270/4c57f0 FULL gate=[] +
 * 4bf060/4b2280 FULL gate=[] + tickwin HAND gate=[] (54bb20 cited s140/
 * s159) + D 06:35 Lua 33bb40 union-3-rows gate=[] (E8=0) + a610 FULL
 * gate=[2 bracket pairs, blend store @a90a OUTSIDE both holds] + F s294/
 * s295 host1b/1c HAND gate=[] + callees 787540/787fb0 FULL gate=[] +
 * codec 23c390 HAND gate=[] + H s235 66d4d0/66c580/66c940 FULL gate=[] +
 * J 06:34 slot5 heads gate=[]; C 06:33/06:35 hygiene + E s252 CRT window
 * (class-disposed s346) + G sess355 standing + K s376 standing disposed.
 * No struct change. */
/* session348 (2026-12-10): 06:15:32 generation holds on disk (REJECTED md5
 * e3d9178c/417 lines, CONFLICTS md5 f69d6538/1941 lines; I warnings still
 * exactly :1735/:1794 live + on disk, fresh --check stderr byte-identical
 * to s347 post, rc=1 stale-marker only); PROC-ONLY concurrences -- A 06:38
 * wire-0x8d codec 2241b0 FULL gate=[] + delegate 22adb4 HAND gate=[] +
 * maker 8f8d90 FULL gate=[] + inline 5e1014 HAND gate=[] (1 div) + leg
 * idx140 HAND gate=[] + callee 58b5b0 FULL gate=[] (3 divs) + A 06:40
 * wire-0x8e codec 21ded0 HAND gate=[] + factory 228ed5 HAND gate=[] +
 * maker 22ba90 FULL gate=[] (1 div) + leg idx141 HAND gate=[] + lookup
 * 23f660 HAND-82B gate=[] (1 div; body not claimed) + A 06:43 wire-0x8f
 * codec 21dc70 FULL gate=[] + factory 228dfc HAND gate=[] + maker 22b820
 * FULL gate=[] (1 div) + leg idx142 HAND gate=[] + callee 6946a0 FULL
 * gate=[] + B 06:41 cf50/d7d60/d48b0/d5ae0/46360/46400/63f40 FULL gate=[] +
 * 275e0/3b930/545eb0/5a880/e4b00 HEAD120 HAND gate=[] (bodies NOT claimed) +
 * mega-idx38/idx76 HAND gate=[] (indirect legs; mega cited s264/s290/s292)
 * + B 06:36 e0da0 UNION2 gate=[] (1 div) + 1a64c0 FULL gate=[] (1 div) +
 * cc2a0 UNION3 gate=[] (4 divs) + flag HAND gate=[] + J 06:42 builder
 * 554680 HAND-FULL gate=[] (51 divs) + ctor be240 FULL gate=[] + D 06:44
 * emitter writers ctor/fd10/fe70/c10/e40 FULL gate=[] + ff10 UNION5
 * gate=[] (clamp-gain/raw-pitch quoted) + 90020 ROW3056B gate=[] (1 div;
 * refresh clamp box quoted) + f90 HAND gate=[] + F s296 host1d HAND +
 * apply 789180 FULL gate=[] (31 divs) + ser 221c20 HAND + maker 22deb0
 * FULL gate=[] (1 div) + s297 host1e HAND + s298 host1f HAND gate=[] +
 * H s236 8f4750/89da60/179da0/17a260/1ac9b0 FULL gate=[] + 8fce0 HAND;
 * C 06:38 hygiene + E s254 CRT window (class-disposed) + G sess356 standing
 * + K s378 standing disposed. No struct change. */
/* session349 (2026-12-10 06:51 UTC): queued-protocol generation verify
 * (06:15:32 holds) + bounded new-section-only threading screens, PROGRESS-only
 * (NO SYMBOLS-I lines, NO struct change): A 06:49 wire-0x90 codec 21de90 HAND
 * gate=[] + maker 22b9f0 FULL gate=[] (div @22ba67) + factory 228e5f HAND
 * gate=[] (ind=1) + leg idx143 HAND gate=[] + callee 694830 FULL gate=[] +
 * F s299 host-0x21 HAND gate=[] (296910 gate-thunk cited, pair helpers sighted)
 * + despawn 5d48b0 FULL gate=[] (div @5d48f2) + byteset 5490d0 HAND gate=[] +
 * stub 8fce0 HAND gate=[] + factory 2355ec HAND gate=[] (ind=1) +
 * H s237 vec leaves 1751b0/175b50/175e40/175e60/176060(head-to-first-ret,
 * guard tail @17609e not censused)/1763f0 HAND gate=[] + mat 1784d0 FULL
 * gate=[] + resize 8e14a0 UNION6 gate=[] + 8e4d00 UNION4 gate=[] + 8e7fa0
 * HAND300 gate=[] (union owed on handed edge; heads 21B row-only);
 * E s254 / C 06:49 / G 06:48 / K s380 disposed by class/citation. */
/* session350 (2026-12-10 07:12 UTC): queued-protocol generation verify
 * (06:15:32 holds) + bounded new-section-only threading screens, PROGRESS-only
 * (NO SYMBOLS-I lines, NO struct change): A 06:51 wire-0x91 codec 21de90 HAND
 * confirmation gate=[] + inline 228e9a HAND64 gate=[] (ind=1) + leg idx144
 * HAND gate=[] + callee 694880 FULL gate=[] + F s301 host-0x23 HAND gate=[]
 * (spawn 554680 HANDHEAD + push 5d46e0/5d4790 GAPPROBE80 window-only) +
 * ctor 2323a0 FULL gate=[] + ser 232430 FULL gate=[] + factory 235692 HAND
 * gate=[] (ind=1) + H s240 resize-eleven UNION6 (40/24/72/56/96/12/48/184/
 * 160/512/9776) gate=[] ea + J 06:53 mega-sole FULL gate=[] (5275e0 14 divs,
 * 52b230 4 divs, 52ad30 0 divs, 52ead0 1 div, 52e110 HEADROW only, 53b930
 * 9 divs, 54cf50 3 divs) + D 07:00 indicator FULL gate=[] (3e8110/406370
 * HEADROW+bounded/408000/405100; 405080/3e8de2 HANDHEAD120 window-only);
 * E s254 / C 06:53 / G 07:00 / K s382 disposed by class/citation. */
/* session351 (2026-12-10 07:12 UTC): queued-protocol generation verify
 * (06:15:32 holds) + bounded new-section-only threading screens, PROGRESS-only
 * (NO SYMBOLS-I lines, NO struct change): A 07:01 wire-0x92 codec 2257f0 HAND543
 * gate=[] (NO .pdata) + maker 8f9560 FULL gate=[] (ind=1) + inline 230600 FULL
 * gate=[] (div @2306cb) + factory stub 22af64 HANDWIN20 gate=[] + leg idx145
 * HAND gate=[] + callee 77aaf0 UNION3/HAND373 gate=[] (divs @77ab25/@77ab96,
 * ind=6; REA extent authority, .pdata fragment rows concur) + H s241 seven
 * (8e15a0 UNION3 gate=[] + 8e16d0 FULL gate=[] + 8e2570 UNION9 gate=[] (div
 * @8e2641) + 8e2770 UNION3 gate=[] + 8e2bc0 FULL gate=[] (divs @8e2c2a/@8e2c66)
 * + 8e6160 FULL gate=[] + 8e6330 head-confirm of s340 FULL gate=[] (div @8e65b5));
 * E s254 / C 07:02 / G 07:02 / J 07:03 / K s383 disposed by class/citation. */
/* session352 (2026-12-10 07:13 UTC): queued-protocol generation verify
 * (06:15:32 holds) + bounded new-section-only threading screens, PROGRESS-only
 * (NO SYMBOLS-I lines, NO struct change): A 07:10 wire-0x95 codec 21de90 HAND56-window
 * gate=[] (NO .pdata) + makerfactory 8f9a60 FULL gate=[] (ind=1) + inline 22bb40 FULL
 * gate=[] (div @22bbb7) + factory stub 22b09c HANDWIN20 gate=[] + leg idx148 HAND
 * gate=[] (ind=1) + callee 54c8a0 HAND63-probe gate=[] (div @54c8c0; NO .pdata gap,
 * head-probe only) + H s242 seven (84e450 UNION8 gate=[] (div @84e52a, ind=2) +
 * 8bc1a0 FULL gate=[] + 8bc6e0 UNION2 gate=[] + 8cb010 FULL gate=[] (div @8cb037) +
 * 8cb1c0 FULL gate=[] (div @8cb1e7) + 8cb370 UNION5 gate=[] (div @8cb397) + 8d1070
 * UNION2 gate=[]; I _thread refuted there, retirement human's) + F s305 C2S-0x27
 * (host case HAND gate=[] inside dispatcher 855e20 + maker 22ed40 FULL gate=[] (div
 * @22ee1b) + serializer 2226d0 HAND-FULL gate=[] (NO .pdata) + factory stub 235a66
 * HANDWIN59 gate=[]) + D s614/s615 (8f3de0 UNION4 gate=[] (741B; rows de0/f15/0a6/
 * 0bf, head row no-ret alone) + 3e8110 FULLROW-confirm gate=[] (single 1544B row,
 * s350 body concurs) + enqueue 1a8670/1a7810 FULLROW gate=[] (divs @1a8709/@1a788f));
 * E s255/s256/s257 CRT windows / C 07:02-04 / G sess360-362 / J 07:08-15 /
 * K s383-384 disposed by class/citation. */
/* session353 (2026-12-10 07:17 UTC): queued-protocol generation verify
 * (06:15:32 holds) + bounded new-section-only threading screens, PROGRESS-only
 * (NO SYMBOLS-I lines, NO struct change): A 07:16 wire-0x96 codec 225ae0 HAND64
 * gate=[] (NO .pdata) + makerfactory 8f9670 FULL gate=[] + inline 5b80e0 FULLROW
 * gate=[] (divs @5b82b4/@5b8371) + factory stub 22afac HANDWIN21 gate=[] + leg idx149
 * HAND gate=[] + callee 17b870 FULL gate=[]; 5571b0 HEADPROBE80 gate=[] (div
 * @5571cd; NO .pdata, head-probe only) + 54c8a0 cited s352 HAND63 (NO .pdata
 * re-confirmed) + D s617 vt1 leaves (1a22c0 HAND-to-ret gate=[] leaf 0x43B ret
 * @1a2302 + 1a1b30 HAND gate=[] ret @1a1ba9; both NO .pdata gaps) + F s306 C2S-0x28
 * (host case HAND gate=[] inside dispatcher 855e20 + apply 589390 FULL gate=[]
 * (divs @5893dd/@589415/@589479) + serializer 21fde0 HAND-FULL gate=[] (NO .pdata)
 * + factory stub 2356bc HANDWIN24 gate=[]); E s258 CRT window / C 07:14 hygiene /
 * J 07:15 validation / K s385 standing disposed by class/citation. */
/* session354 (2026-12-10 07:27 UTC): queued-protocol generation verify
 * (07:16:36 regeneration holds) + bounded new-section-only threading screens, PROGRESS-only
 * (NO SYMBOLS-I lines, NO struct change): A 07:17 wire-0x97 codec 225b20 HAND226
 * gate=[] (NO .pdata) + makerfactory 8f96d0 FULL gate=[] (ind=1) + inline 230880 FULL
 * gate=[] (div @230916) + factory stub 22afc4 HANDWIN21 gate=[] + leg idx150 HAND
 * gate=[] (200B inside dispatcher 85f6a0) + A 07:19 wire-0x98 codec 225c10 HAND126
 * gate=[] (NO .pdata) + makerfactory 8f9730 FULL gate=[] (ind=1) + inline 729a80 FULL
 * gate=[] (divs @729ac4/@729b03/@729b85) + factory stub 22afdc HANDWIN21 gate=[] +
 * leg idx151 HAND gate=[] (sole store [rax+0x160] @8654e3) + B legs (52b230 FULL-confirm
 * gate=[] (divs @52b275/2b4/2e0/308) + 52ebf0 FULL gate=[] (ind=12) + 4f1400 FULL
 * gate=[] (51 int divs) + 491090 HAND1068 gate=[] (div @4913f1; 303B no-ret head,
 * union REQUIRED) + tails 52ef40/531ec0/5903c0/594680 HEADROW gate=[]) + D s618 EFX
 * (funnel 1abaf0 FULL gate=[] (ind=2) + 28a9a0 FULL turn-pair reconfirm + 28ab50 FULL
 * turn-pair + 28af80 FULL turn-pair + 28ad80 FULL turn-pair + ctor 28b0c0 FULL gate=[]
 * + dispatch 28d360 FULL gate=[] + blend 28a610 FULL-confirm turn-pair (divs
 * @28a6cf/@28a778); 75a490 logical cited s277) + F s308/s309 (host cases 0x2a/0x2b HAND
 * gate=[] inside dispatcher 855e20 + factory stubs 23572c/235766 HANDWIN24 gate=[] +
 * shared stub 8fce0 3B gate=[]); C 07:17 / E s260-262 CRT windows / G sess364 /
 * J 07:17 validation / K s386 standing disposed by class/citation. */

/* session355 (2026-12-10 07:31 UTC, PROGRESS-only threading screens, no struct change):
 * A 07:27 wire-0x99 (codec 21fde0 HAND107 gate=[] NO-.pdata + makerfactory 8f9790 FULL
 * gate=[] + inline 230940 FULL gate=[] (div @2309c6) + factory stub 22aff4 HANDWIN
 * gate=[] (calls 8f9790 @22aff7 + 8f4750 @22b002) + leg idx152 HAND 8654ee..8655aa
 * gate=[] inside dispatcher 85f6a0; callees 54c8a0/5571b0/5493d0/4be110 NOENTRY probes
 * only + 17b3b0/4aa960 shared heads sighted via census, interiors NOT claimed) +
 * F s310 C2S-0x2c (host case 858697 HAND gate=[] inside dispatcher 855e20 + factory
 * stub 23579a HANDWIN60 gate=[] + serializer 220640 HAND94 gate=[] re-confirm +
 * maker 22e3f0 FULL gate=[] (div @22e467)) +
 * F s311 C2S-0x32 (host case 85875a HAND gate=[] inside dispatcher 855e20 + factory
 * stub 235b51 HANDWIN60 gate=[] + maker 22e490 FULL gate=[] (div @22e507);
 * serializer 220640 same 94B body cited s310) +
 * B 07:32 mega-tails FULL-confirm (52ef40 FULL 12156B gate=[] 16 int-divs +
 * 531ec0 FULL 10296B gate=[] 11 int-divs + 491090 HAND1068 gate=[] (div @4913f1;
 * 303B .pdata head truncated, HAND union REQUIRED) + megagap HAND eeb01..eeb58
 * gate=[] span-scoped); J 07:27 lane solve disposed by citation to same bodies;
 * D s618 EFX (07:25) already screened s354 -- tail unchanged, NOT re-swept;
 * C 07:25/07:27 hygiene + E s262/s263 CRT windows + G 07:25/07:29 standing /
 * K s387/s388 standing disposed by class/citation. */

/* session356 (2026-12-10, PROGRESS-only threading screens, no struct change):
 * A 07:30 wire-0x9a NO-CASE (codec 21fde0 HAND107 gate=[] re-confirm, NO-.pdata
 * 15-home shared + makerfactory 8f98f0 FULL 81B gate=[] + factory delegate stub
 * 22b03c HANDWIN21 gate=[] (calls 8f98f0 @22b03f + 8f4750 @22b04a) + common tail
 * 85f978 HAND43 gate=[] (counter-incr only, jmp loop head -- dispatcher whole
 * cited s355)) +
 * F s312 C2S-0x33 (host case 858a1a HAND308 gate=[] inside dispatcher 855e20 +
 * factory stub 235c3d HANDWIN60 gate=[] + maker 22e030 FULL gate=[] (div
 * @22e0a7); serializer 220640 same 94B body cited s355) +
 * B 07:40 lane solves (594680 REA-body HAND 7624B gate=[] 11 int-divs (arg11
 * walks; @65ba neighbour div NOT cited) + 5903c0 FULL gate=[] 13 int-divs
 * + 53b930 FULL-confirm gate=[] 9 int-divs (s350 FULL stands)) +
 * H s243 thread cluster (17ca90 FULL gate=[] + 17cc60 FULL gate=[] + 17cd90
 * FULL lockpair LOCK@cdbc/UNLOCK@cde8 + 17d0a0 FULL lockpair +
 * 17d1c0 FULL gate=[] + 17d580 FULL LOCK@d5b8/SIG@d631 (release via tail-jmp
 * @d64e, div @d615) + 17d660 FULL ticket chain LOCK@d6a7/WAIT@d6f7/UNLOCK@d77a
 * + LOCK@d7b3/SIG@d7e0/UNLOCK@d7e9 + LOCK@d809, div @d714; census-positives
 * inside the primitives themselves are class-expected, not game holds);
 * D 07:29 audio call-rate pricing + E s264 CRT window + C 07:30 hygiene +
 * G 07:30 standing + K s389 standing disposed by citation/class. */

/* session357 (2026-12-10 07:34 UTC, PROGRESS-only threading screens, no struct change):
 * A 07:32 wire-0x9b (codec 226120 HAND111 gate=[] NO-.pdata + makerfactory 8f9950
 * FULL 84B gate=[] + factory stub 22b054 HANDWIN24 gate=[] (calls 8f9950 @22b057 +
 * 8f4750 @22b062) + leg idx154 HAND341 gate=[] inside dispatcher 85f6a0 + spawn
 * 30d1e0 FULL 471B gate=[] (div @30d249) + tail 53c8b0 HAND5 gate=[] NO-.pdata +
 * inline owner 5972f0 FULL 7911B gate=[] (17 int-divs)) +
 * J 07:33 tail legs (5912a0 HAND772 gate=[] union3 REQUIRED (31B head-row) +
 * 591820 FULL 4742B gate=[] (24 divs + idiv @92098) + 5186e0 FULL 6146B gate=[]
 * (9 divs + idiv @18b8b) + 519ef0 FULL 3422B gate=[] (div @1a226) + 51aed0 FULL
 * 2233B gate=[] (div @1b0b6) + 2c3d40 HANDWIN1600 gate=[] head-scope (94B .pdata
 * head of fragmented selection body, union NOT claimed); 594680/5903c0 stand s356) +
 * D 07:47 spawn/OGG/smoother (5618d0 FULL 4462B gate=[] (divs @6239f/@623ce,
 * ind=2) + cb460 HAND512-logical gate=[] (234B .pdata head row alone is NOT the
 * body, ret @cb653) + cb3b0 FULL 175B gate=[] (sole sdiv @cb42f idiv edi) +
 * 8d27c0 FULL 168B gate=[] + 930a70 FULL 1418B gate=[]); C 07:31 hygiene +
 * E s265 CRT window + G sess368 standing + K s390 standing disposed by class/citation. */

/* session358 (2026-12-10 07:37 UTC, PROGRESS-only threading screens, no struct change):
 * B 07:34 scratch chain (535d40 HAND1445-logical gate=[] union3 REQUIRED (27B
 * .pdata head-row alone is NOT the body, ret @5362e4, 8 int-divs, ind=4) +
 * 534ae0 HAND479-NOENTRY gate=[] (float-matrix filler, discharged negative as
 * scratch consumer) + slot0 4d8b50 FULL 11881B gate=[] (5 divs, ind=9) +
 * slot1 4eadc0 FULL 2660B gate=[] (divs @4eb002/@4eb676/@4eb738) + slot2 50aae0
 * union7-chain 2110B gate=[] (64B head-row alone is NOT the body, ret @50b31d,
 * divs @50ae22/@50afd6, ind=2; B hop-2 callees NOT censused) + slot3 4f78a0
 * union6-chain 1746B gate=[] (35B head-row alone is NOT the body, rets
 * @4f7ed0/@4f7ee0, div @4f7a90)) +
 * F s313 C2S-0x2d (hostcase @858b8a HAND150-span gate=[] inside dispatcher
 * 855e20 + maker 22df80 FULL 173B gate=[] (div @22e00d) + ser 21de90 HAND56
 * gate=[] NO-.pdata + ser 21f310 HAND111 gate=[] NO-.pdata + fabstub @235806
 * HANDWIN56 gate=[] inside factory 234dd0) +
 * A 07:35 wire-0x9c (makerfactory 8f99b0 FULL 80B gate=[] + fabstub @22b06c
 * HANDWIN24 gate=[] (calls 8f99b0 @22b06f + 8f4750 @22b07a) + leg idx155
 * HAND262 gate=[] inside dispatcher 85f6a0; 21de90 stands F-s313 census) +
 * D 07:36 s623 1a8xxx exemplars (1a8090 FULL 171B gate=[] (div @1a811d) +
 * 1a8670 FULL 187B gate=[] (div @1a8709) + 1a8980 FULL 288B gate=[] (div
 * @1a8a82) + 1a8d80 FULL 288B gate=[] (div @1a8e82) + dtor 1a8ea0 FULL 43B
 * gate=[]; remaining 14 enqueues + 21 dtors by class); J 07:37 ret-slot
 * recount disposed by citation (already-censused bodies, no new body);
 * C 07:31 hygiene + E s265 CRT window + G sess368 standing + K s390 standing
 * disposed by class/citation. */

/* session360 (2026-12-10 07:41 UTC, PROGRESS-only threading screens, no struct change):
 * A 07:37 wire-0x9d (codec 225c90 HAND427-NOENTRY gate=[] + twin 225e40
 * HAND735-NOENTRY gate=[] (spawn_impact head, NOT merged per A) + maker
 * 8f97f0 FULL 108B gate=[] (ind=1 slot0) + hostmaker 2309f0 FULL 290B gate=[]
 * (div @230af4) + fabstub 22b00c HANDWIN20 gate=[] inside factory 228c00 +
 * leg idx156 @8655aa HAND237 gate=[] (E8=5 ind=2; arms A/B both lock-free) +
 * resolver 546e20 FULL 549B gate=[] (6 ring divs) + spawn 30d090 FULL 330B
 * gate=[] (div @30d0de); helpers 176200/178880 HEAD-only gate=[]) +
 * B 07:39 tick (48d5b0 UNION3 9428B/1908 insns gate=[] (19 divs union-wide;
 * 5 lockpfx in tail row @48f8f2..fa84 ALL past ret @48f97f = 770bf0-class
 * linear-desync over non-instruction bytes, NOT game atomics) + prepare
 * 48ce90 FULL 724B gate=[] + inverse 178d90 FULL 1562B gate=[]) +
 * H s244 five (672700/672990/672c50 FULL gate=[] + reserve 8b0660 FULL 148B
 * gate=[] (div @8b06a0) + resize 8e47c0 UNION6 262B gate=[] (21B head-row
 * alone is NOT the body)); J 08:38 535d40-lane recount disposed by citation
 * (slot bodies screened s358, 5121a0/4eb830 legs stay owner-lane);
 * C 07:31 hygiene + E s265 CRT window (disposed s359, unchanged) + G sess368
 * standing + K s390 standing disposed by class/citation. */

/* session361 (2026-12-10 07:51 UTC, PROGRESS-only threading screens, no struct change):
 * F s314 C2S-0x2e (hostcase @858c20 HAND14 gate=[] (inner-disp NOENTRY:
 *   2-instruction EMPTY-payload set -- store+jmp tail, E8=0, no maker/env
 *   read, runs sync on the host dispatcher thread) + factory @23583e
 *   HANDWIN47 gate=[] (ind=1 slot0 vcall; alloc 0x10 + stamp 0x2e sync on
 *   the factory caller thread) + codec 8fce0 HAND16 gate=[] (NOENTRY
 *   bare ret, zero calls) -- all lock-free, no P-I minted); A 07:37
 *   wire-0x9d + B 07:39 tick + H s244 five RE-QUOTES disposed by s360
 *   citation (no re-census); J 08:38 lane recount disposed by s360
 *   citation; D 08:15 door cluster disposed by s359 citation; C 07:43
 *   hygiene (set-identity re-proof, 0 new bodies) + E s266 CRT window
 *   (CRT-library class) + G sess369 standing + K s390 standing disposed
 *   by class/citation. */

/* session362 (2026-12-10 07:46 UTC, PROGRESS-only threading screens, no struct change):
 * A 07:41 wire-0x9e (codec 225e40 HAND735 gate=[] NO-.pdata vt-only + makerF
 *   8f9860 HEADROW129 gate=[] + stub 22b024 HANDWIN20 gate=[] + inline
 *   230b20 HEADROW351 gate=[] div @230c61 + leg idx157 86569c HANDLEG226
 *   gate=[] (E8=1 30d1e0 sync staging) + callee 30d1e0 HEADROW471 gate=[]
 *   div @30d249 -- all lock-free sync caller-thread); B 07:43/J 07:42 hop-2
 *   (5121a0 HAND1274 gate=[] div @512252 + 4eb830 HAND853 gate=[] div
 *   @4eb90a + 4cf540 HEADROW185 gate=[] divs @4cf56a/@4cf5aa); D 07:43
 *   registrar 49b1f0 HEADROW1968 gate=[] div @49b963 (tail window quoted;
 *   8 slot+0x2d8 overrides dispose by class); H s245 naming adjudications
 *   disposed by citation (694230 ticket pop stands SYMBOLS-I:2145); F s314
 *   C2S-0x2e re-quote disposed by s361 citation; C 07:45 hygiene + E s267
 *   CRT window + G sess370 standing + K s391 standing disposed by class. */
/* session363 (2026-12-10 07:55 UTC, threading): queued protocol + screens;
 * A 07:45 wire-0x9f (codec 21fde0 stands s287; makerF 8f9a00 HEADROW81B
 * gate=[]; stub 22b084 HANDWIN20 interior-to-factory span-scoped; inline
 * 230c80 HEADROW166B gate=[] div @230d06; leg idx158 HANDLEG28B gate=[] thin
 * forward; callee 775f00 HEADROW40B FRAGMENT (continuation @775f28, interior
 * NOT claimed)); B 07:53 512ae0 HEADROW329B gate=[] + 5126a0 HAND1088
 * gate=[] (273B head alone NOT the body; 5 host-ring divs STAY DIV per B);
 * D 07:54 49e850 HEADROW3048B gate=[] (open/close b2e0 legs quoted; CONFLICTS
 * :1069 settlement human's) + 49be67 HEADROW538B chained-frag head (union
 * interior NOT claimed); F s315 C2S-0x34 (host858b53 HAND gate=[] zero-call
 * four-lane write; factory235c78 HANDWIN interior-to-factory span-scoped;
 * ser232990 HAND209B NO-.pdata gate=[]; CONFLICTS:579 settlement human's);
 * H s248 be090 HEADROW282B gate=[] head-confirm + bdcd0/d0cc0/d3fa0/edff0
 * citation; H s246/s247 ten citation-disposed (1ace40 ticket pin stands
 * SYMBOLS-I:851); J 08:00 band verify citation-disposed (tick 48d5b0 UNION3
 * + prepare 48ce90 stand s360; band-clear window confirm-only); C 07:53
 * hygiene + E s267 unchanged + G sess371 + K s392 standing disposed by
 * class/citation. No struct change. */
/* session364 (2026-12-10 07:58 UTC, threading): queued protocol + screens;
 * A 07:56 wire-0xa0 (codec 8fce0 HAND3B ret-0 stub NO-.pdata gate=[]; factory-arm
 * 22a11a HANDWIN55 interior-to-factory gate=[]; leg idx159 8636cf HANDLEG29
 * gate=[] two fixed-field clears; corr 8f9a60 HEADROW80 gate=[] stamp-0x95 maker;
 * maker 22e2f0/89dbf0/8cc100 stand SYMBOLS-I:488/:494/:512 s136); F s316 C2S-0x35
 * (host 856d38 HAND224 gate=[] inline-mint pair-walk; factory 235cfa HANDWIN90;
 * ser 232a70 HAND307 NO-.pdata gate=[]; ctor 221d50 HAND64; s2cCodec 221d90
 * HEADROW377 gate=[]; item-sub 21d3f0 stands SYMBOLS-I:1852); H s249 five
 * (d4cd0 HEADROW120 gate=[]; d9250 chain101B gate=[] -- 38B head alone NOT body;
 * ec420 chain300B gate=[] div @ec4f7 -- 176B head alone NOT body; da430/eca40
 * stand SYMBOLS-I:2172/:542/:1588); B 07:53/D 07:54/J 08:00 re-quotes disposed
 * s363 citation; C 07:55 hygiene + E s267 unchanged + G sess372 + K s394
 * standing disposed by class/citation. No struct change. */
/* session365 (2026-12-10 08:0x UTC, threading): queued protocol + screens;
 * A 08:00 wire-0xa1 (codec head 21e760 HAND56B NO-.pdata gate=[] jmp tail;
 * tail 21ad20 HEADROW930B gate=[] 6x8bool+trailing; factory-inline arm 22911c
 * HANDWIN64 gate=[]; inline producer 740f81 HANDWIN160 gate=[] div @74100f;
 * leg idx160 86073f HANDLEG215B gate=[] 4-gate 48B writeback; helper 17b3b0
 * HAND4B getter gate=[]; resolver 547050 stands CTRL-); B 07:57 + J 08:10
 * hop-3 (5186e0/519ef0/51aed0 FULL gate=[] + 5126a0 HEADROW273B fragment --
 * HAND1088 stands s363, head alone NOT body; 591820 stands s357; spawn 2ff810
 * HEADROW1495B gate=[] divs @2ff918/@2ffc0f NEW census -- scratch-as-rdx-ctx
 * hop-4 window is B-queued, whole-body gate=[] here either way); D 07:57
 * dist-scale/menu/emitter (ebd20 store @5ec1ce window gate n/a span-scoped;
 * ctor 28b0c0 HEADROW222B gate=[] stands SYMBOLS-I:1011; menucaller 899440
 * HEADROW-union HANDWIN gate=[] lea+call @899619/620; scorer 562a40 LOGICAL
 * 832B/3frag gate=[] div @562bec NEW census; 5618d0 stands s357 FULL
 * citation; gain 28c390 stands SYMBOLS-I:231/:997); C 07:55 + E s267-unch +
 * F s316-unch + G sess373 + H s249-unch + K s395/s396 standing disposed by
 * class/citation. No struct change. */
/* session366 (2026-12-10 08:xx UTC, threading): queued protocol + screens;
 * F s317 C2S-0x36 (host case 859442 HANDCASE403B/83 gate=[] lookup+10-slot loop+
 * pair leg+tail; factory 235d54 HANDWIN55 gate=[] ind=1; ser 8fce0 HAND3B ret-0
 * gate=[]; lookup 5f2dd0 HANDWIN80 gate=[] div @5f2df0; accessor 26b870 HANDWIN16
 * gate=[]; vec 175500 HANDWIN12 gate=[]; helper 78ab50 HEADROW2432B gate=[] 9 divs
 * stands SYMBOLS-I:593; apply 78a0d0 HEADWIN208B gate=[] stands SYMBOLS-I:626;
 * dead 5d42c0 HEADROW390B gate=[] div @5d4308 time_ms x2 value-reads; makers
 * 22fe80 HEADROW237B + 230020 HEADROW257B gate=[] stand SYMBOLS-I:530/:516;
 * itemzero 21d3b0 HANDWIN28B gate=[]; char 546360 HEADROW158B + 546400 HEADROW219B
 * gate=[] stand SYMBOLS-I:452/:453); B 08:00 hop-4 (1a7320 HEADROW183B gate=[] NEW
 * census; 1a7810 HEADROW153B gate=[] div @1a788f stands SYMBOLS-I:664; 2fe790
 * LOGICAL3frag695B gate=[] div @2fe88a -- 70B head frag alone NOT body; 2ff810
 * stands s365 HEADROW census, probe-confirmed); A 08:00 wire-0xa1 stands s365;
 * C 07:55 + E s267-unch + G sess375 + H s249-unch + J 08:10 + K s396 standing
 * disposed by class/citation. No struct change. */
/* session367 (2026-12-10 08:06 UTC, threading): queued protocol + screens;
 * A 08:03 wire-0xa2 (maker 8f8e10 HEADROW80B gate=[] + LOGICALchain145B gate=[];
 * legcallee 58b7e0 HEADROW319B gate=[] divs @58b827/@58b8a0/@58b8aa ring-cap legs;
 * codec 21de90 HAND55B gate=[] stands s336-class; factory 22adcc DELEGATEWIN24B
 * gate=[]; inline 5e0ab1 HANDWIN524B gate=[] span-scoped only (owner 5ddc50 NOT
 * whole-body); handler leg 8648ab HAND20B gate=[]); B 08:02 hop-5 (20ff20
 * HEADROW207B gate=[] div @20ffd5 scratch-append; 8fffc0 HEADROW258B gate=[];
 * 9012e0 HEADROW258B twin gate=[]; 8d09c0 HEADROW181B gate=[]; 8ce5a0 HEADROW181B
 * gate=[] -- all NEW whole-body censuses; 2ff810 stands s365, probe-confirmed);
 * F s318 C2S-0x37 (host case 8595d9 HANDCASE46B gate=[]; lookup 5f2d80 HANDSPAN
 * 156B incl sibling 5f2dd0 head gate=[] divs @5f2da0/@5f2df0; bcast 78a4e0
 * LOGICAL237B/5frag gate=[] divs @78a545/@78a58f -- 17B head frag alone NOT body;
 * dispatch 5d45e0 HEADROW250B + invoke 5bc150 HEADROW449B + maker 22e9c0 HEADROW145B
 * gate=[] bounded re-confirmations stand SYMBOLS-I:474/:478/:387; factory 235d8b
 * HANDWIN55B gate=[] ind=1; ser 8fce0 HAND3B gate=[] stands SYMBOLS-I:1829);
 * D 08:03 (769c90 HEADROW642B gate=[] NEW; 769f20 HEADROW741B gate=[] NEW; 289280
 * HEADROW783B gate=[] NEW whole-body; 2895e0 HEADROW455B div @289695 + aa310
 * HEADROW4807B gate=[] + 1ab5e0 HEADROW1133B gate=[] bounded re-confirmations
 * stand SYMBOLS-I:229/:217/:2211; reserve 17ca10 HEADROW103B gate=[]; memcpy
 * 9a1120 HEADROW1653B gate=[] CRT-class); C 08:04 + E s267-unch + G sess376 +
 * H s249-unch + J 08:10 + K s398 standing disposed by class/citation.
 * No struct change. */
/* session368 (2026-12-10 08:09 UTC): queued generation verify (07:16:36 holds
 * byte-identical both files, I warnings still exactly :1735/:1794) + threading
 * concurrence screens in PROGRESS-I.md only (A wire-0xa3 maker/inline/codec/
 * factory/leg/thunk HEADROW/HAND gate=[] + channel 28b2e0 HEADROW721B gate=[]
 * bounded reconfirm SYMBOLS-I:360; B tick-all-22 NEW HEADROW/logical-union
 * gate=[] incl. 2c6ba0 LOGICAL1958B + 2c9700 LOGICAL3258B + 593030 HEADROW3223B
 * + 545eb0 LOGICAL718B, bounded reconfirms 5891f0/308f20/2ffdf0/55a880, 5972f0
 * HEADROW7911B row-only; F C2S-0x38 host85960b HANDCASE gate=[] + bcast/maker
 * reconfirms SYMBOLS-I:464/:342 + ser221180 HAND201B gate=[] NEW; D ac4f0
 * HEADROW430B ticket-pair (release-before-create) NEW census + ab5e0 reconfirm
 * SYMBOLS-I:2211; H s250 97910 HAND106B + 99260 HEADROW68B + 17b3b0 HAND4B
 * gate=[] NEW + 174fb0/183bc0/1b9fd0 reconfirms + 183600 HEADROW728B ticket
 * primitive class-expected); C 08:06 + E s267-unch + G sess377 + J 08:06 +
 * K s399/s400 standing disposed by class/citation. No struct change. */
/* session369 (2026-12-10 08:11 UTC): queued generation verify (07:16:36 holds
 * byte-identical both files, I warnings still exactly :1735/:1794) + threading
 * concurrence screens in PROGRESS-I.md only (B 08:08 interiors: 5972f0
 * HEADROW7911B whole-body gate=[] + 55a880 HEADROW3563B gate=[] + 3067d0
 * LOGICAL1023B gate=[] + 306d00 LOGICAL667B gate=[]; F s320 C2S-0x39:
 * host859647 HAND44B gate=[] + bcast78a670 HEADROW349B reconfirm SYMBOLS-I:343
 * + ser222140 HAND369B gate=[] NEW + factory235dff HANDWIN gate=[]; D 08:11
 * smoother: 930a70 LOGICAL2416B gate=[] + 8d27c0 HEADROW168B gate=[] +
 * 93cf20 HAND256B-head gate=[] NEW; H s251 seven rows HEADROW/HAND gate=[]
 * incl. 182900 entry112B + frag2 LOGICAL532B; J 08:10 hop-3: 5186e0
 * HEADROW6146B + 519ef0 HEADROW3422B + 51aed0 HEADROW2233B reconfirms gate=[]
 * + 5126a0 LOGICAL1076B gate=[]). No struct change. */
/* session370 (2026-12-10 08:14 UTC): queued generation verify (07:16:36 holds
 * byte-identical both files, I warnings still exactly :1735/:1794) + threading
 * concurrence screens in PROGRESS-I.md only (A 08:10 wire-0xa4: codec226310
 * HAND232B gate=[] E8=0 + maker8f9b20 HEADROW95B gate=[] + stub22b0cc HANDWIN
 * gate=[] + inline5eeea8 HANDWIN gate=[] + leg865b93 HAND243B gate=[] +
 * apply308d30-head HAND gate=[] + vec3 leaves 175510/175b50/175500 HAND gate=[];
 * B 08:17 prepare: 6d3860 HEADROW4775B whole-body gate=[] 28 divs + simcore
 * 7b01a0 HEADROW7335B gate=[] 18 divs + gate windows 7b0650/7b0426/7b0719
 * gate=[]; F s321 C2S-0x3a: host859690 HANDCASE450B gate=[] + apply5d5150
 * HEADROW480B gate=[] 1 div + maker22f0b0 HEADROW235B gate=[] 1 div +
 * ser223f90 HAND-shared128B gate=[] + factory235e3a HANDWIN gate=[] +
 * gatehelper2bca30 HAND-head gate=[] + stamp7928cb HANDWIN gate=[]); C 08:07 +
 * D 08:11 + E s267-unch + G standing + H s251 + J 08:12-validation +
 * K s402 standing disposed by class/citation. No struct change. */
/* session371 (2026-12-10 08:17 UTC): queued generation verify (07:16:36 holds
 * byte-identical both files, I warnings still exactly :1735/:1794) + threading
 * concurrence screens in PROGRESS-I.md only (B 08:20 bind: 66e2f0 UNION3 168B
 * gate=[] E8=2+ind4 0 div + adc90 HAND-head128B gate=[] NO-pdata + adf90
 * HEADROW225B gate=[] ind6 + submit-loop6d6a23 HANDWIN191B gate=[] +
 * funnel-call6e2d7b HANDWIN gate=[]; F s322 C2S-0x3b: host859857 HANDCASE301B
 * gate=[] E8=8 + ser8fce0 HAND3B gate=[] NO-pdata + factory235e75 HANDWIN
 * gate=[] + producers 5a72c1/7b54d8 HANDWIN gate=[] + siblings 22fc54/8f8f8d
 * HANDWIN gate=[] (22fc54 1 div @22fcb7); J 08:20 prepare re-verification
 * bodies stand s370, ctor window 7a2d24 HANDWIN gate=[] confirm only); A 08:10
 * stands s370 + C 08:07 + D 08:11 + E s267-unch + G standing + H s251 +
 * K standing disposed by class/citation. No struct change. */
/* session375 (2026-12-10 08:26Z) concurrency-only comment block, no struct change:
 * A 08:24 wire-0xa6 (codec 226400 HAND257 gate=[] NO-pdata + maker 8f9bd0
 * FULL87 gate=[] + leg 865cd4 HAND gate=[] with [[rdx+0x130]]+0x2938==5
 * arm to apply 42cf60 HAND gate=[]); B 08:25 depth-2 inventory (53a0a0
 * FULL6280 gate=[], 5297e0 FULL5444 gate=[]; 203 depth2-only set is set
 * arithmetic, interiors unpriced B-side); D 08:26 blend chain (b0c0 ctor
 * FULL222 gate=[] + a610 FLAGGED bounded FIFO double-bracket on
 * [rcx+0x10]+0x580 gate (+0x50/+0x98/+0x9c), work between unlocks + 8d27c0
 * FULL168 gate=[] + 930a70 head-row gate=[] HEADROW-only); F s326 C2S-0x3f
 * (host 859cd7 HAND1029 gate=[] + maker 22f2d0 FULL250 gate=[] + factory
 * 235f61 headWIN gate=[] + legit producer stamp WIN gate=[]; ser 223f90
 * NO-pdata shared codec cited s372 not re-censused). C 08:26 hygiene +
 * G 08:25 standing disposed. No struct change. */
/* session376 (2026-12-10 08:29Z) concurrency-only comment block, no struct change:
 * A 08:28 wire-0xa7 (codec 226770 HAND165 gate=[] NO-pdata E8=0 + maker 8f9c30
 * FULL88 gate=[] ind slot0 + builder 22be70 FULL181 gate=[] 1 div @22bf05 +
 * fabstub 22b114 HAND24 gate=[] + leg 86046f HAND120 gate=[] E8distinct=2
 * (lookup 23f660 HAND67 gate=[] 1 div @23f680 + getter 17b3b0 HAND4
 * 488b01c3) + hostfan WIN 85cb70..85cbbc gate=[] head-scope);
 * B 08:27 + J 08:27 53a0a0 spawn chain (53a0a0 FULL6280 stands s375 gate=[];
 * wrappers 546400 FULL219 gate=[] 1 div @5464bf + 5474a0 FULL241 gate=[]
 * 1 div @54757b (gates @5474aa/@5474c3 plain reads); buildlegs 534cc0
 * FULL1050 gate=[] 1 div + 5352c0 FULL643 gate=[] + 535550 FULL532 gate=[] +
 * 5350e0 FULL472 gate=[] + 535770 FULL454 gate=[] + 4e91e0 FULL1157 gate=[]
 * + JT-stubs 536590 HAND122/5362f0 HAND361/4fa160 HAND574 gate=[] E8=0
 * pure tag mappers); J bodies 59a5f0 FULL5800 gate=[] 19 divs + 5991e0
 * FULL5136 gate=[] 16 divs + 2bfa00 FULL3677 gate=[] 6 divs. G 08:27
 * standing disposed. No struct change. */
/* session377 (2026-12-10 08:32Z) concurrency-only comment block, no struct change:
 * F s327 C2S-0x40 (host 85a0dc HAND404 gate=[] divs=[] E8distinct=17 (gate
 * 296910 + nearest-search count-get loop + trio + apply 5d58a0 + broadcast);
 * ser 222db0 HAND74 gate=[] NO-pdata E8=0 + ser73 223010 HAND57 gate=[] NO-pdata;
 * maker 22f3d0 FULL151 gate=[] 1 div @22f44d + apply 5d58a0 FULL425 gate=[] +
 * 1 div @5d58e2 (time_ms reads @5d5947/@5d59b6, no spin) + factory 235f9c
 * HANDWIN67 gate=[]); D 08:30 aa310 FULL4807 gate=[] 55 divs (recount-
 * agrees D census; sole lock-helper @aa8a3 is sized-free 95c65c, no ticket) +
 * ab5e0 FULL1133 gate=[] 3 divs @ab78a/@ab7ef/@ab833 + a9cf2 FULL558 (owner
 * of a9e40 interior) gate=[] + 8e14a0 FULL21 head-row gate=[] (cmp edx,[rcx+8]
 * @8e14ac, je tail -- grow helper head only, never whole-body) + a610
 * FULL897 ticket FLAGGED bounded FIFO (LOCK@a65f/WAIT@a697/UNLOCK@a6a7 +
 * LOCK@a923/SIG@a93b/UNLOCK@a944 on [rcx+0x10]+0x580, stands s164) + b5c0
 * FULL2049 gate=[] 3 divs. G sess385 standing disposed. No struct change. */
/* session378 (2026-12-10 08:35Z) concurrency-only comment block, no struct change:
 * F s328 C2S-0x41 ungated verbatim fan-out (host 85a77f HAND160B gate=[] divs=[]
 * E8distinct=6 ncalls=7 (empty-pair je@85a7ba, NO admin gate, NO envelope read)
 * + ser 223de0 HAND229B gate=[] NO-pdata E8=0 (4-lane {0x18-block,dword x3})
 * + factory 23602e HANDWIN63B gate=[] (alloc 0x38 stamp 0x41 vt b72e38, fc3 leg)
 * + maker 22f6a0 FULL233B gate=[] 1 div @22f764 (alloc 0x38 stamp 0x74 vt
 * ba7d70) + producer-stamp head 79321c..793287 gate=[] (alloc 0x38 stamp 0x41
 * enqueue 236ed0 @793282) + s2cfactory head 22a933..22a972 gate=[] (alloc
 * 0x38 stamp 0x74 vt ba7d70) + collision heads 854cbd.. / 229d4a.. gate=[]
 * (alloc 0x70 stamp 0x41 vt af7820 load_env_state, distinct class));
 * B 08:44 megasole599 (5991e0 FULL5136B gate=[] 16 divs + 1 ind @599eff,
 * heavy-gated @599267; 59a5f0 FULL5800B gate=[] 19 int divs (B split 18+9fp;
 * I recount 19 div + divss4 + divsd4 -- same 27 total, int/fp split differs
 * by one site, gate=[] either way), sole caller 5972f0 both, zero-cost light
 * mode); D 08:33 a9e40 producer reopen (a9c40 LOGICALunion 865B gate=[] 1 div
 * @a9d17, a9e40 interior NOT an entry; 9596f0 FULL1208B gate=[] 2 divs
 * @959856/@959ad9 (push @95983c grow-before-count); 8e1930 LOGICAL270B gate=[]
 * divs=[] (grow, scratch realloc-helper shape, SYMBOLS-I:450 7-insn head stands
 * by citation); 94d260 LOGICAL422B gate=[] divs=[]; 8e14a0 LOGICAL255B gate=[]
 * divs=[] -- whole-logical grow helper, s377 HEADROW21B never whole-body --
 * class-disposed remainder); A 08:31 wire-0xa8 (maker 8f9c90 FULL86B gate=[]
 * divs=[] ind1 + codec 226820 HAND160B gate=[] NO-pdata E8=0 + builder 22bf30
 * FULL197B gate=[] 1 div @22bfd0 + leg 8604e7 HAND392B gate=[] E8distinct=8 +
 * stub 22b12c HANDWIN48B gate=[] (factory calls maker 8f9c90 + queue 8f4750)).
 * G sess387 standing disposed. No struct change. */
/* session379 (2026-12-10 08:37Z) concurrency-only comment block, no struct change:
 * A 08:34 wire-0xa9 (maker 8f9cf0 FULL88B gate=[] divs=[] ind1 @8f9d38 slot0
 * + codec 2268d0 HAND164B gate=[] NO-pdata E8=0 + builder 22c000 FULL195B
 * gate=[] 1 div @22c0b1 grow-if-full max(2cap,0x20) + stub 22b144 HANDWIN25B
 * gate=[] (maker 8f9cf0 + queue 8f4750 + jmp shared tail) + leg 86066f idx168
 * HAND203B gate=[] divs=[] E8distinct=3 (resolve 23f660 HEAD73B gate=[] 1 div
 * @23f680 HEAD-only + getter 17b3b0 HAND4B mov rax,[rcx];ret + vec2 copies
 * 1751b0 HAND14B; FOUR gates #1 @86067b/#2 @86068b/#3 @8606a0/#4 @8606bd, NO
 * ticket anywhere; SHARED-EXIT fourth store @86045a reachable on #3/#4 failure
 * paths (NOT all-or-nothing, threading-neutral) + exit86045a HAND17B gate=[]
 * + host caller win 85cc66..85ccff HAND153B gate=[] inside host disp 855e20
 * (tag-0x66 fan-out per-peer loop, builder call @85ccd7));
 * H s253 six (1838e0 ticket FLAG: entry-frag HEADROW 736B gate=LOCK@183918/
 * WAIT@183947/UNLOCK@183957 claim-[rbx+0x9c]-wait-[rbx+0x98] cv[rbx+0x50]
 * UNLOCK-before-I/O + settle LOCK/SIG/UNLOCK x4 @183997/@1839dc/@183aa0/
 * @183b45 (counters inc [rbx+0x98] only, SIG unlocked shape, NO I/O under
 * hold, divs=[]; row2 183bc0 = separate read-copyout body :224 NOT merged --
 * LOGICALunion 1029B quoted for row-boundary only, whole-body claim = frag1
 * per H frag discipline) + 1a9550 FULL821B gate=[] divs=[] ind7 OpenAL-IAT
 * + 1a9890 FULL161B gate=[] divs=[] ind7 + 1a9940 FULL199B gate=[] divs=[]
 * + 1f43e0 FULL387B gate=[] divs=[] ind1 SHGetFolderPathW (override-probe)
 * B 08:52/J 08:36 build-leg family screened s379 (534cc0 FULL1050B gate=[]
 * 1 div @534fd6 grow-if-full max(2cap,0x20) + 1 ind slot0 + 5352c0 FULL643B
 * gate=[] divs=[] ind2 (scatter @5354a0 overlap loop, no lock) + 535550
 * FULL532B gate=[] divs=[] + 5350e0 FULL472B gate=[] divs=[] ind1 + 535770
 * FULL454B gate=[] divs=[] + 4e91e0 FULL1157B gate=[] divs=[] + thunks
 * 536590 HAND122B / 5362f0 HAND361B / 4fa160 HAND574B all gate=[] E8=0
 * NO-.pdata tag-remap tables, zero calls) + D 08:37 poolC race #285 (latent
 * publish-before-link @ab8f0/@ab908; bodies aa310/ab5e0/ac120/ac4f0 cited
 * s377/s348, ac120 claim head LOCK@ac155/WAIT@ac187/UNLOCK@ac197 quoted
 * s379 -- no new hold, unlocked window either way).
 * + 77dc80 FULL704B gate=[] 2 divs @77dcd9/[r11+0x1e0] + @77ddc4/[rdi+0x64c0]
 * STAY DIV). G sess388 standing disposed (census388 byte-identical census387,
 * F s329 C2S-0x42 screened s379 at append (host 85a81f HAND156B gate=[]
 * divs=[] sender-stamp @85a81f-24 + empty-pair je @85a862, NO admin gate
 * in-window + factory 23606d HANDWIN59B gate=[] (alloc 0x18 stamp 0x42 fce)
 * + ser 224020 HAND16B tail-jmp head gate=[] + pairhelper 8f89d0 HAND106B
 * gate=[] (2xi32 coupled-skip exchange) + maker 22f870 FULL151B gate=[]
 * 1 div @22f8ed (alloc 0x18 stamp 0x77, ONE qword copy) + s2cfactory77
 * 22a9e8 HANDWIN59B gate=[] immediate-mode);
 * md5 bda3be5a). No struct change. */
/* session380 (2026-12-10 08:47Z) concurrency-only comment block, no struct change:
 * A 08:39 wire-0xaa (codec 21fe50 HAND308B gate=[] NO-pdata E8=0 + maker
 * 22d300 FULL218B gate=[] 1 div @22d3bc + inline factory 2296e8 HANDWIN53B
 * gate=[] inside ownr 228c00 + leg 861169 idx169 HAND77B gate=[] (ring-get
 * + get-or-insert + 5 raw stores, NO peer-resolve, NO ticket) + gate2exit
 * 85fe5d HAND9B gate=[] 2insns restore+jmp common-tail (A finding4 walk
 * concurred: blocked stray-checker never stores; s379 gate#2 store-unknown
 * now closed by A, threading-neutral either way) + ringget 8b9b10 HEAD29B
 * gate=[] 1 div @8b9b17 + getor 576ed0 FULL286B gate=[] 2 divs); B 09:12
 * 2bfa00 FULL3677B gate=[] 6 divs STAY (append @2c048e + walk
 * @2c0667/@2c0683/@2c06bd/@2c06c7/@2c079c, sole maintainer caller) + B 09:18
 * 855* window (host head 855e20 HEAD399B gate=[] + client head 85f6a0
 * HEAD366B gate=[] -- interior legs cited, NOT claimed whole; thunk 53c8c0
 * HAND5B gate=[] mov byte[rcx+5],1;ret + reg 546400 FULL219B gate=[] 1 div
 * @5464bf + gated 5474a0 FULL241B gate=[] 1 div @54757b); J 08:45 (5618d0
 * FULL4462B gate=[] 2 divs @56239f/@5623ce T8 pair + envadd 2c2b20 FULL397B
 * gate=[] divs=[] + init8d07f0 FULL215B gate=[] 1 div @8d0830); H s254 six
 * (1a7320 FULL183B gate=[] + 1a7810 FULL153B gate=[] 1 div @1a788f +
 * 192ce0 LOGICAL679B-3rows gate=[] divs=[] + 1bea60 FULL156B gate=[] +
 * wav 193d50 HAND452B/193f20 HAND320B gate=[] NO-pdata leaves E8=0);
 * F s330 C2S-0x43 (host 85a8bb HAND14B gate=[] 3insns xor/store/jmp +
 * ser 08fce0 HAND3B gate=[] ret-stub NO-pdata + factory 2360a8 HANDWIN50B
 * gate=[] ind1 inline slot0); D 08:41/08:46 thread-exit (89c5b0 FULL111B
 * gate=[] + 89c480 FULL49B gate=[] + 89b260 FULL84B gate=[] slot0 joins
 * nothing + 17ca90 join FULL97B gate=[] blocking Wait, no ticket + 17cd90
 * stop FULL120B ticket-FLAG LOCK@17cdbc/UNLOCK@17cde8 flag-set then tail-jmp
 * join, counters-only -- standing shape NO P-I + 17ce20 tramp FULL203B
 * ticket-FLAG LOCK@17ce60/UNLOCK@17ce92 waiter loop poll [rbx+0x70] between
 * ticks, UNLOCK before slot1 tick + LOCK@17ceb7/UNLOCK@17cec5, no spin
 * under hold -- standing shape NO P-I). G sess390 standing disposed. No struct change. */
/* session381 (2026-12-10 08:49 UTC): queued generation-verify + bounded
 * new-section screens. Generation HOLDS at 08:17:26 (REJECTED md5
 * e3d9178c64a55ee95179c8e1e2594009 / CONFLICTS md5 679780b565686089d50d5dba3198014f
 * on disk; live --check stderr BYTE-IDENTICAL to s380-post, md5
 * a4b7f7ccb07f2ea4478c1dc01dbe068d, 416 lines; I warnings exactly :1735/:1794 --
 * no new I warning; stdout conflicts 1967->1969 live-other-lane churn only,
 * stale list 9->10 files via TYPES-J, none I). Six standing pins byte-
 * identical (s381/screen_out.txt). ONE genuinely-new threaded screen:
 * J 08:47 predecessors (53cb80 HAND263B/57insns gate=[] divs=[] E8x4
 * {4f9a20,4f3b20,4f9790,1a7f20} -- .pdata head row 33B is a fragment,
 * HAND span to ret @53cc86 is the body; 547320 FULL383B/112insns gate=[]
 * 4 divs @547378/@5473fc/@547450/@54745f E8x5 -- both sync on the
 * 85*-dispatcher caller thread, zero ticket; controls re-fired
 * (8496c0 pos, 547050 neg, 1ac6a0 pos-expect); J finding 2 (5618d0 ring
 * birth) walks no body beyond s380's FULL census, concurred by
 * citation only. C 08:53 hygiene + K s412 standing + G sess391 standing
 * disposed by class. No struct change, no SYMBOLS-I line, no P-I. */
/* session382 (2026-12-10 08:51 UTC): queued generation-verify + bounded
 * new-section screens. Generation HOLDS at 08:17:26 (REJECTED md5
 * e3d9178c64a55ee95179c8e1e2594009 / CONFLICTS md5 679780b565686089d50d5dba3198014f
 * on disk; live --check stderr BYTE-IDENTICAL to s381-post, md5
 * a4b7f7ccb07f2ea4478c1dc01dbe068d, 416 lines; I warnings exactly :1735/:1794 --
 * no new I warning; stdout conflicts 1970->1972* live-other-lane churn only).
 * Six standing pins byte-identical (s382/screen_out.txt). FIVE genuinely-new
 * threaded screens, all concurred threading-side, zero new P-I (owner
 * semantics stay A/B/D/F/H/human's; PROGRESS-only, no SYMBOLS-I lines):
 * A 08:49 wire-0xab (codec226510 HAND433B/134insns NO-.pdata gate=[] divs=[]
 * E8=0 rets @266ac/@266c0 + maker230ef0 FULL260B gate=[] 1div @30fd6 +
 * maker8f9d50 FULL103B gate=[] + handler865d89 HAND159B/32insns gate=[]
 * E8x3 {546e20,175e60,174cb0} ind=2, dual-vslot untested-2nd shape quoted
 * first-party -- A's null-safety runtime-watch concurred threading-side,
 * no new hold minted); B 08:49 562da0 burst FULL3014B/673insns gate=[]
 * 11 intdivs listed + 12 float-divs (divssx9/divsdx3) = B's 23-div census
 * reconciled, E8x16+1ind vcall -- sync caller thread; D 08:50 worker-throttle
 * pricing (tramp17ce20 FULL203B gate LOCK@ce60/UNLOCK@ce92+LOCK@ceb7/
 * UNLOCK@cec5 bounded pre/post-tick brackets, spawner17ccc0 FULL195B
 * gate=[], timems174e40 FULL134B gate=[], timens174d60 FULL216B gate=[],
 * sleepthunk17ce10 raw b90100000048ff259ca39100 + int3 pad to 17ce20 --
 * all concur P-I1 + D #288 form (Sleep(1)-vs-event caveats are D's/human's);
 * F s331 C2S-0x44 (host85a8c9 HAND147B/27insns gate=[] E8x6, factory2360df
 * HAND64B gate=[], serC220640 HAND96B gate=[] E8=0 rets @20678/@2069d,
 * serS21e9a0 HAND96B gate=[] E8=0, maker22f910 FULL174B gate=[] 1div
 * @2f99e -- ungated fan-out shape concurred, authority stays F/human's);
 * H s255 six CONFLICTS rows (1889c0 headrow131B gate=[] + 188f40 FULL219B
 * gate=[] + 189280 FULL293B gate=[LOCK@892b6/UNLOCK@89382] 1div @892f6
 * bounded pop-hold + 2fe790 headrow70B gate=[] + 2ff810 FULL1495B gate=[]
 * 2divs + 2ffdf0 FULL2068B gate=[] 41divs -- H's I-_thread-refuted verdicts
 * concurred first-party; 1889c0/2fe790 are .pdata head rows of 3-frag
 * chains, HAND-span-scoped). Controls re-fired (8496c0 pos, 547050 neg,
 * 1ac6a0 pos-expect). C 08:50 hygiene + G sess392 standing + K s412 standing
 * disposed by class. (*1972 read at pre-check this session; conflicts live
 * count churns between runs, cf. s381's 1969->1970.) No struct change,
 * no SYMBOLS-I line, no P-I. */
/* session383 (2026-12-10 09:0x UTC): queued generation-verify + bounded
 * new-section screens. Generation HOLDS at 08:17:26 (REJECTED md5
 * e3d9178c64a55ee95179c8e1e2594009 / CONFLICTS md5 679780b565686089d50d5dba3198014f
 * on disk; live --check stderr BYTE-IDENTICAL to s382-post, md5
 * a4b7f7ccb07f2ea4478c1dc01dbe068d, 416 lines; I warnings exactly :1735/:1794 --
 * no new I warning). Six standing pins byte-identical (s383/screen_out.txt
 * PIN lines 217-222). SIX genuinely-new threaded screens concurred
 * threading-side, zero new P-I (owner semantics stay A/B/D/F/H/J/human's;
 * PROGRESS-only, no SYMBOLS-I lines): A 08:53 wire-0xac (codec2266d0 HAND155B/
 * 50insns NO-.pdata gate=[] E8=0 rets @26757/@2676a + maker8f9dc0 FULL84B
 * gate=[] ind=1 + maker231000 FULL180B gate=[] 1div @31096 +
 * lookup546e20 FULL549B gate=[] 6divs identical SYMBOLS-I:536/:652 +
 * leg865e2c HAND819B/161insns gate=[] E8x11 ind=2 dual-vslot shape quoted --
 * A's null-safety runtime-watch concurred, no new hold minted; stub22b174
 * HAND24B gate=[]); B 08:51 scorer (4f9790 HAND330B-to-last-ret gate=[]
 * E8=ind=0 pure tag tables + 4f9a20 same HAND-to-last-ret + 4f3b20 FULL136B-
 * frag/LOGICAL431B-to-ret @4f3cce gate=[] ind=2 + 175690 FULL171B gate=[]
 * 3 fdivs -- O(1) table/apply/caller-sync, zero ticket);
 * D 08:55 device-open (bd750 FULL1305B gate=[] identical SYMBOLS-I:891/:1774
 * + 89c690 FULL58B gate=[]; abbd0 FULL934B gate=[LOCK@bc22/WAIT@bc57/
 * UNLOCK@bc67 + LOCK@bf08/SIG@bf20/UNLOCK@bf29] bounded pre/post AL turns --
 * releases @bc67 before alcOpenDevice stored untested @bc7f, identical
 * first-party to SYMBOLS-I:935 s167, NO lock across OpenAL legs;
 * D #289 failure-guard stays D/human's, no P-I minted -- zero lock delta);
 * F s334 C2S-0x47 (host858c2e HAND184B/41insns gate=[] E8x4 + 19dd90 HAND3B
 * leaf + 8b0b80-class getters x3 by citation + factory235658 HAND54B gate=[]
 * ind=1 + ser232300 HAND150B-to-rets gate=[] E8=0 + helpers 8da5e0 FULL80B/
 * 8b8fa0 FULL80B gate=[] 1div ea identical SYMBOLS-I:531/:532 -- ungated
 * two-store shape concurred, authority stays F/human's);
 * H s256 six rows (851de0 headrow FULL4304B gate=[] 13divs + tail852eb0
 * FULL12131B gate=[] 59divs incl 1 fdiv, combined sender chain gate=[]
 * identical SYMBOLS-I:157 class + 8ce5a0/8d09c0 FULL181B ea gate=[] +
 * 8fffc0 FULL258B gate=[] + 8dea40 FULL135B gate=[] identical SYMBOLS-I:1211
 * + 189400 FULL25B gate=[] ind=1 -- H's render/drain adjudications concurred
 * by census where in-lane, no new hold); J 08:52 scorer-verify (8ba440
 * HAND24B 1div @8ba447 + 1a7f20 FULL175B gate=[] 1div+1fdiv identical
 * SYMBOLS-I:683 -- same bodies as B 08:51, screened once). Controls re-fired
 * (8496c0 pos, 547050 neg, 1ac6a0 pos-expect). C 08:53 hygiene + E s267
 * window + G sess398 standing + K s414 standing disposed by class/citation.
 * No struct change, no SYMBOLS-I line, no P-I. */
/* session385 (2026-12-10 09:05 UTC): queued generation-verify + bounded
 * new-section screens. Generation HOLDS at 08:17:26 (REJECTED md5
 * e3d9178c64a55ee95179c8e1e2594009 / CONFLICTS md5 679780b565686089d50d5dba3198014f
 * on disk; live --check stderr BYTE-IDENTICAL to s384-post, md5
 * a4b7f7ccb07f2ea4478c1dc01dbe068d, 416 lines; I warnings exactly :1735/:1794 --
 * no new I warning; live totals 10533/9850/1975/30/416 other-lane growth only).
 * Six standing pins byte-identical (s385/screen_out.txt PIN lines). TWO
 * genuinely-new threaded screens concurred threading-side, zero new P-I
 * (owner semantics stay B/F/human's; PROGRESS-only, no SYMBOLS-I lines):
 * F s335 C2S-0x48 dual-leg sync_creative_menu_settings (host85a270 HAND1296B/
 * 271insns gate=[] gate-head quoted call296910+cmp[a2]+jne85a5bd+cmp[+32]+je +
 * maker22f470x2 296910x19/2968f0x15 pairwalks; factory235fdf HAND79B gate=[]
 * alloc0x38+stamp0x48+jmp234fc3; codecs232bb0 HAND3464B/1044insns gate=[] E8=0
 * rets @33907/@33937 + 223050 HAND3464B/1044insns gate=[] E8=0 rets @3da7/@3dd7
 * near-clone +0x21/+0x22 swap -- sync on serializing thread; makers237370 FULL463B
 * gate=[] E8=1 + 22f470 FULL555B gate=[] 1div @2f67d identical SYMBOLS-I:529 +
 * collision220b60 FULL261B gate=[] 1div @20c27 -- ungated-leg/overwrite authority
 * stays F/human's, zero lock delta either way; 296910 is a singleton byte-test
 * thunk, never a ticket primitive, sighted as callee only);
 * B 09:04 depth-3 tick-all interiors (3067d0 LOGICAL1023B-to-ret @6bce gate=[]
 * 11divs+1fdiv E8x2 identical SYMBOLS-I:880/:1638 head-rows gate=[] alone +
 * 306d00 LOGICAL667B-to-ret @6f9a gate=[] 8divs E8x2 -- twin stride-0x60 erase
 * sync on 308f20 caller thread; 4f3ad0 FULL37B/8insns trampoline gate=[] sole
 * call4f3b20 @4f3aeb, zero direct callers per B census; 2ffdf0 FULL2068B/565insns
 * gate=[] 41divs identical SYMBOLS-I:882-class -- count-gated drain sync;
 * 303e50 FULL1736B/451insns gate=[] 20divs E8incl1a4010x1 + 495e20 FULL1887B/
 * 514insns gate=[] 20divs identical SYMBOLS-I:871 -- erase-syncs sync caller
 * thread; 2c88f0 LOGICAL437B gate=[] 0intdiv+2fdiv + 2c9700 LOGICAL3258B/663insns
 * gate=[] 5intdiv+12fdiv -- O(1) lifecycle/catchup sync; 1a4010 FULL403B gate=[]
 * 1ind @4142-only-inside + 5d7d60 FULL856B gate=[] 10divs ind=2 slots0x258/0x250
 * class-pending per discipline -- STAY-DIV/mask/receiver verdicts stay B/J/human's,
 * zero lock delta). Controls re-fired (8496c0 pos, 547050 neg, 1ac6a0 pos-expect).
 * C 09:03 hygiene + E s267 window + G sess400 standing + A-wire0xac/D-08:55/H-s256/
 * J-08:52 tails (s383-screened) + K s414 standing disposed by class/citation.
 * No struct change, no SYMBOLS-I line, no P-I. */
/* session386 (2026-12-10 09:07 UTC): queued generation-verify + bounded
 * new-section screens. Generation HOLDS at 08:17:26 (REJECTED md5
 * e3d9178c64a55ee95179c8e1e2594009 / CONFLICTS md5 679780b565686089d50d5dba3198014f
 * on disk; live --check stderr BYTE-IDENTICAL to s385-post, md5
 * a4b7f7ccb07f2ea4478c1dc01dbe068d, 416 lines; I warnings exactly :1735/:1794 --
 * no new I warning; live totals 10534/9850/1976/30/416 other-lane growth only).
 * Six standing pins byte-identical (s386/screen_out.txt PIN lines). THREE
 * genuinely-new threaded screens concurred threading-side, zero new P-I
 * (owner semantics stay A/D/H/human's; PROGRESS-only, no SYMBOLS-I lines):
 * A 09:04 wire-0xad sync_mineral_deposit (codec21f310 HAND111B/34insns gate=[]
 * E8=0 rets @21f36a/@21f37e NO-.pdata shared 4-home; makerfact8f9e20 FULL84B
 * gate=[] E8=1 + maker2310c0 FULL172B gate=[] 1div @23114c E8=2 -- alloc+stamp
 * sync caller threads; stub22b18c HAND24B gate=[] make+enqueue window ends
 * jmp @22b19f shared tail NOT in span; leg860574 HAND52B gate=[] indexed store
 * quoted call19dd90 @860580+cmp/jae+call8b0040 @86059d+mov[rax+0x8c] @8605a2 --
 * zero ticket across range-gate/getter/store, null-safety watch stays A's;
 * getters19dd90 FULL4B gate=[] + 8b0040 FULL24B gate=[] 1div @8b0047 NO-.pdata
 * ring arithmetic -- direction/null questions stay A/human's);
 * D 09:03 three-way throttle (8496c0 FULL272B sole-spinner control spin @8497a1
 * + 18c650 FULL1117B/324insns Sleep(1)-per-iteration: time_ms seed @18c66a single
 * read + 12-ticket turn set + tail-jmp Sleep @18ca86 target 0x140a971b8 +
 * 2ba880 FULL340B condvar-block LOCK@2ba8ba/WAIT@2ba8fa/SIG@2ba986+tail-jmp
 * UNLOCK @2ba9c7 -- never spins + trampoline17ce20 FULL203B ticket only across
 * stop-byte cmp [rbx+0x70] @17ce89 + spawner17ccc0 FULL195B gate=[] +
 * base-thunk17ce10 Sleep(1) mov ecx,1+jmp IAT -- whole-text Sleep=14 first-party
 * FF15/FF25 scan (11 call standing P-I3/P-I6 census + 3 jmp incl. 17ca80/17ce15/
 * 18ca86) -- #286/#287/#288/#289/#290 application stays D/human's, threading
 * concurs throttle shapes + Sleep total only, P-I1 bytes stand);
 * H s257 six steam rows RE-CONFIRMED vs standing SYMBOLS-I pins (189400 FULL25B
 * gate=[] ContextInit IAT @18940b + 1895d0 FULL39B gate=[] GetHSteamUser/
 * FindOrCreate IATs + 189630 FULL163B gate=[] TLS-once idx4 gs:0x58 + 189760
 * FULL118B LOCK@18978f+tail-jmp UNLOCK @1897c9 sole add [rax+0x58] @1897b9 inside
 * + 189b80 FULL206B gate=[] ticket-free vcall + 18a010 FULL143B
 * LOCK@18a046+tail-jmp UNLOCK @18a092 first-writer latch inside -- retire-I
 * overrides writes stay human's, threading concurs mechanisms only).
 * Controls re-fired (8496c0 pos, 547050 neg, 1ac6a0 pos-expect).
 * B-depth3/F-C2S-0x48/J-adjudications re-quotes disposed by s385/s383 citation;
 * C-hygiene + E-s267 window + G-sess401/K-s415 standing disposed by class.
 * No struct change, no SYMBOLS-I line, no P-I. */
/* session399 threading screen addendum (2026-12-10 09:42 UTC; no struct change):
 * A 09:38 wire-0xb1 (makerfact 8f9f90 FULL94B gate=[] E8={95ca68} ind=1 + queued
 * 231350 FULL228B gate=[] 1div @231416 + codec 226a50 HAND382B NO-.pdata gate=[]
 * E8=0 rets @226ba9/@226bcd + stub 22b1d4 HAND24B gate=[] + leg 866219 HAND62B
 * gate=[] E8={777220} + callee 777220 FULL109B gate=[] -- serializer/host mint
 * sync, zero-gate forward, P67/P68 stay A-owned);
 * D session723 aa310 consumer-pop FULL4807B gate=[] intdivs=55 fdivs=3
 * (@aa621/@ab33e/@ab460) lockpfx=0 pause=0 + helpers d8d70 FULL138B gate=[]
 * 1div + d2320 FULL133B gate=[] 1div + a9a10 LOGICAL131B (5 frags) gate=[] +
 * d9470 FULL130B gate=[] + a9fd0 FULL152B gate=[] + eca40/ecde0 gate=[] +
 * d8ad0 FULL161B gate=[] -- consumer thread holds NO ticket in-body; runs
 * inside ac120 ticket turn per standing :1485 (D #295 double-walk stays D's);
 * F s343 C2S-0x50 (host case 85abef HAND195B gate=[] E8={5f2dd0,8afe90,8afea0,
 * 89d1c0,89d1e0,8af590,22ff70} + factory 2363d6 HAND59B gate=[] + codec
 * 21de90 HAND56B NO-.pdata gate=[] + lookup 5f2dd0 HAND59B gate=[] 1div +
 * maker 22ff70 FULL166B gate=[] 1div + receiver-apply 7832f0 LOGICAL923B
 * 7 frags gate=[] 5divs (SYMBOLS-I:2218) + recv arm 8646a9 HANDWIN183B
 * gate=[] -- envelope ring scan sync on UPDATE, no envelope-keyed ticket);
 * H s265 six (1abf80 FULL408B LOCK@1abfb5/WAIT@1abfe7/UNLOCK@1abff7 +
 * LOCK@1ac0c7/SIG@1ac0df/UNLOCK@1ac0e8 re-confirmed vs :541 + 1bc010 FULL376B
 * gate=[] + 1c36c0 FULL48B gate=[] + 1c36f0 HAND32B NO-.pdata gate=[] +
 * 1c3730 FULL114B gate=[] + 1c37b0 FULL824B gate=[] -- retire-I writes stay
 * human's, lock shapes hold, zero delta).
 * Controls re-fired (8496c0 pos, 547050 neg, 1ac6a0 pos-expect).
 * B 09:30 + J 09:36 + C 09:41 hygiene + G 09:41 standing + K s427 standing
 * re-quotes disposed by s398 citation; E s267 unchanged.
 * No struct change; SYMBOLS-I +1 line (:2218); no P-I. */

/* session400 (threading): A 09:41 wire-0xb2 screen -- maker-factory 8f9ff0
 * FULL80B gate=[] (alloc 0x18 + stamp 0xb2 + slot0 vcall sync on caller thread)
 * + callee 777570 FULL395B gate=[] 2divs (SYMBOLS-I:2219, sole caller leg
 * 866265) + stub 22b1ec HANDWIN24B gate=[] (jmp @22b1ff; shared push tail legs
 * NOT inside census span) + handler leg 866257 HAND24B gate=[] (zero-gate
 * peer-ctx forward, 5 insns to jmp @86626a; idx178 @86626f NOT included) +
 * inline-producer window 4f2378 HANDWIN148B gate=[] 2divs (window-only inside
 * owner 4f1400; owner semantics NOT claimed) + codec 21de90 HAND56B stands
 * s399 (re-quote disposed by citation, NOT re-censused);
 * B 09:40/J 09:41 helpers -- append18 8c76c0 FULL114B gate=[] 1div + teardown
 * 8bcf90 FULL128B gate=[] 1div + drain-shape 4b7520 FULL422B gate=[] 3divs +
 * mega consumer 304520 FULL92B gate=[] 0divs + realloc18 head-row21B gate=[]
 * (row-only) + driver HEAD43B row-only (union1591B stands s398) + fire window
 * 49c120 HANDWIN400B gate=[] 5divs (re-derive (head+esi)%cap x5) + last window
 * 49c363 HANDWIN231B gate=[] 3divs + ctor 49a390 FULL1753B gate=[] (331 insns x0
 * divs, confirmation) + tick-ctor 49aa70 FULL1585B gate=[] (0divs) + post-fire
 * callee 49c470 FULL6262B gate=[] 14divs + destroy-all-rings 4bce00 FULL960B
 * gate=[] 0divs -- all sync on caller/driver thread, NO ticket held in-body.
 * Controls re-fired (8496c0 pos, 547050 neg, 1ac6a0 pos-expect).
 * C 09:41 hygiene + G sess413 standing + K s427 standing re-quotes disposed
 * by class/citation; E s267 unchanged.
 * No struct change; SYMBOLS-I +1 line (:2219); no P-I. */

/* session401 (threading): F s344 C2S-0x51 screen -- codec 233c60 FULL159B
 * gate=[] (46 insns, rets @233cdb/@233cfe, sole E8 21d3f0) + maker 230020
 * FULL257B gate=[] 1div @230103 r8d (confirmation; SYMBOLS-I:516 stands) +
 * host case 85acb2 HANDWIN347B gate=[] (inline-locate walk1 + sender-excl.
 * broadcast walk2, NO gate/lookup/[peer+0xa0]; window-only inside dispatcher
 * 855e20) + factory tail 236411 HANDWIN73B gate=[] (alloc 0x40 + stamp 0x51 +
 * vt + r14-seeds sync on factory caller thread; window-only inside factory
 * 234dd0) + S2C-0x28 receiver HEADWIN188B gate=[] (head window only inside
 * dispatcher 85f6a0; interior NOT claimed) + codec 225240 stands screened
 * (SYMBOLS-I:518; re-quote disposed by citation, NOT re-censused);
 * J 09:45 -- c_scene_ctor 5e6940 FULL3321B gate=[] 0divs (SYMBOLS-I:2220;
 * sole time_ms @5e6b89 is a one-shot stamp-store, NOT a poll) + driver
 * indirect window 49bf20 HANDWIN1224B gate=[] 9divs/5ind (window-only inside
 * union1591B stands s398; J's 5 indirect slots + direct callees concur);
 * D s724 -- detach 8d8ad0 FULL161B gate=[] (43 insns, 4 indirect AL IAT legs,
 * targeted single-slot stop+sever @8d8b44; SYMBOLS-I:1644 stands) + grab
 * window aac30..aacca HANDWIN154B gate=[] (Stop-only @aac71 + sever @aacaa
 * before eca40 rebind @aacba; window-only inside aa310 stands s116-class).
 * Controls re-fired (8496c0 pos, 547050 neg, 1ac6a0 pos-expect).
 * C 09:46 hygiene + G sess414 standing + K s428 standing re-quotes disposed
 * by class; E s267 unchanged.
 * No struct change; SYMBOLS-I +1 line (:2220); no P-I. */

/* session402 (threading): A 09:47 wire-0xb3 screen -- codec 220200 HAND157B
 * NO-.pdata gate=[] (50 insns, rets @220288/@22029c, shared 3xi32; stands
 * s401-class, no SYMBOLS-I row -- CONFLICTS:510 row; A/E/F own naming) +
 * maker-fact 8fa550 FULL84B gate=[] + queued 231520 FULL184B gate=[] 1div
 * @2315b5 (SYMBOLS-I:2223; callers @774927 in 770bf0 + @777088 in 776920
 * gate=[] windows) + fact-stub 22b309 HANDWIN18B gate=[] (maker call + queue
 * push + jmp tail; window-only) + leg idx178 86626f HANDWIN54B gate=[]
 * (resolve-null gate #1 before stores @86628f/@86629a; FULL leg) + resolver
 * 547050 FULL126B gate=[] 1div @547095 (CONTROL-NEG; no SYMBOLS-I row);
 * B 09:47 sim-core tail -- tracker 1d75e0 FULL252B gate=[] (SYMBOLS-I:2221;
 * tail-jmp exit @76d5) + ring-walk 1d2780 UNION344B gate=[] 1div @27df ind=1
 * (head-row33B only would falsely report div-free; probe-to-B-end 287B same
 * shape; no SYMBOLS-I row -- head entry inside continuation rows) + resolver
 * 1be9e0 HAND84B NO-.pdata gate=[] (SYMBOLS-I:2222) + upload-c 2e6c30
 * LOGICAL567B gate=[] 1div @6c7d (merged fn stands :1796/:2027; bind IAT
 * @6c72 confirmed) + giant 73c080 FULL22548B gate=[] 19divs/44fdivs
 * (4359 insns; gate-shape only, 32-callee inventory is B's) + unbind head
 * 1bb820 HANDWIN138B gate=[] (head window only; :1045 stands);
 * D s725 dll-half -- poolC window ab860 HANDWIN320B gate=[] (inside 1ab5e0
 * stands :237/:2211; BUFFER=0-clear @ab923 + set @ab8e4 both in-window) +
 * poolB 8d90c0 HANDWIN288B gate=[] (inside 8d9070 stands :951) + poolA ac3c0
 * HANDWIN192B gate=[] (inside ac300 stands :949) + a9aa0 FULL111B gate=[]
 * (confirmation; :950 stands) -- dll Stop/Queue/Unqueue bodies are D-lane,
 * NOT censused here.
 * Controls re-fired (8496c0 pos, 547050 neg, 1ac6a0 pos-expect).
 * C 09:48 hygiene + G sess414 standing re-quotes disposed by class;
 * E s267 unchanged.
 * No struct change; SYMBOLS-I +3 lines (:2221/:2222/:2223); no P-I. */

/* session403 (threading): A 09:50 wire-0xb4 screen -- codec 2287d0 HAND268B
 * NO-.pdata gate=[] (83 insns, 5xi32 lanes +64B tail-jmp @2288d7 -> block64;
 * CONFLICTS:558 E-vs-F row, A/E/F own naming; no SYMBOLS-I row -- validator
 * gap class, framing stands in PROGRESS) + block64 188b50 HAND96B NO-.pdata
 * gate=[] 0 calls (27 insns, rets @188b87/@188baf; E:1103 net_stream_block_
 * copy_40 stands, no new row) + maker-fact 8fa5b0 FULL139B gate=[] (E:580
 * factory_make_hook_fish stands; no row) + queued 2315e0 FULL319B gate=[] 1div
 * @231701 (SYMBOLS-I:2224; callers host @85e484 + cluster @519a41/@519ade
 * gate=[] windows; REA callers misses host site) + fact-stub 22b31e HANDWIN
 * gate=[] jmp @22b331 (window-only) + leg idx179 8662a5 HANDWIN2487B gate=[]
 * (505 insns, 24 callees, 6 pre-gates verbatim @866302..86634a -> 85f96c
 * restore; unchecked-intermediate shape is A-lane runtime-watch, zero-ticket
 * holds; FULL leg to @866c5b incl lane-3 join @866c3d) + lookups 590370
 * FULL80B gate=[] 1div @590399 + cleanup 543fc0 FULL131B gate=[] (edge pins);
 * F s345 C2S-0x52 -- host case 85ae0d HANDCASE179B gate=[] (35 insns, first
 * insn pair-walk lea, zero gate/identity compares; NO sender exclusion)
 * + factory 23645f HANDWIN68B gate=[] jmp @2364a2 fc3-leg (window-only,
 * tail NOT claimed; F:455 owns _f home) + codec 225310 FULL304B gate=[]
 * (confirmation; I:519/:1875 stand) + maker 230130 FULL280B gate=[] 1div
 * @230227 (confirmation; I:517 stands) + str16 helper 1889c0 FULL131B gate=[]
 * (confirmation; I rows at :496-class stand; CONFLICTS:237 row, human's)
 * + S2C-0x29 recv head 8647b1 HANDWIN69B gate=[] + S2C-0x52 collision head
 * 8637af HANDWIN164B gate=[] (heads only; SYMBOLS-A:942 stands) +
 * set_fire_lit factory head 22a33f HANDWIN gate=[] (window-only) +
 * E COL/TD discrepancy for vt 0x140b93350 recorded F-side (cite pefile
 * COL 0x140bd0600/TD 0x140ccb440; thread-neutral, no entry here);
 * J 09:52 arm-A trace -- water fn 3f16d0 FULL1092B gate=[] 14divs
 * (SYMBOLS-I:2225; lea [rsi+0x300] @3f1aa5 is VALUE-store @3f1ab0 field
 * write, NOT a grow -- arm-A STAYS DIV is J/B's disposition, threading
 * concurs zero-hold only) + rebuild 394840-window HAND1474B gate=[] 23divs
 * (FULL row to ret @394e01; B/E/G names stand, no row) + micro ctor
 * 461230-window gate=[] (:825/:2031 stand) + base ctor 33d820-window
 * gate=[] (:826/:2032 stand).
 * Controls re-fired (8496c0 pos, 547050 neg, 1ac6a0 pos-expect).
 * C 09:50 hygiene re-quote disposed by citation; B 09:47 / D s725 / G
 * sess414 / H s265 / K s428 / E s267 tails unchanged since s402.
 * No struct change; SYMBOLS-I +2 lines (:2224/:2225); no P-I. */

/* session411 (threading): A 09:53 wire-0xb5 screen -- codec 2288e0 HAND192B
 * NO-.pdata gate=[] (67 insns, i32+i32+12B lanes, rets @228973/@228992,
 * int3 pad to next body @2289a0; CONFLICTS:559 shared-codec naming, A/E/F
 * own naming; no SYMBOLS-I row -- validator gap class, framing stands in
 * PROGRESS) + maker-fact 8fa640 FULL87B gate=[] (E s48 factory_make_
 * set_fishing_state stands; no row) + queued 231720 FULL197B gate=[] 1div
 * @2317c7 (SYMBOLS-I:2226; caller host @85e384 gate=[] window) + fact-stub
 * 22b333 HANDWIN gate=[] jmp @22b346 (window-only) + leg idx180 866c5c
 * HANDWIN927B gate=[] (196 insns, 14 callees, 8 ind; gates #1/#2 + mode-1
 * + dual gate + ring loop with per-pass count re-read; unchecked-third-
 * vcall shape is A-lane runtime-watch, zero-ticket holds; FULL leg to
 * @866ff6 jmp/restore) -- A-lane perf note (dual-apply verbatim dup +
 * ring push) recorded owner-side, threading concurs zero-hold only;
 * F s346 C2S-0x53 -- host case 85aec0 HANDCASE256B gate=[] (47 insns,
 * first insn pair-walk lea, envelope-u16 load @85af8a as maker id lane,
 * NO sender exclusion -- sender queue receives mint) + factory 2364a7
 * HANDWIN94B gate=[] jmp @236500 fc3-leg (window-only) + codecs 233d00
 * FULL406B gate=[] (confirmation; F:458 stands, CONFLICTS:594 A-vs-F
 * row human's, no row) + 225440 FULL460B gate=[] (confirmation;
 * I:1874/:1898 stand) + maker 230250 FULL327B gate=[] 1div @230379
 * (confirmation; I:595/E:850 stand) + S2C-0x22 recv head 864425
 * HANDWIN168B gate=[] (head only; callee 779630 interior NOT claimed,
 * F:463 stands); B 09:52 FULL extensions -- 1bb820 FULL140B gate=[]
 * (s402 head-window extension; :1045 stands) + twin 1bb320 FULL125B
 * gate=[] (CONFLICTS:399 B-vs-C/H row human's, no row) + creator 1b0250
 * FULL998B gate=[] (confirmation; :1157/:1946 stand) -- GL program-bind
 * bodies hold zero game tickets (driver calls are ind=[rip], not locks);
 * J 10:00 ring bodies -- layout_owner_ctor 1d73e0 FULL218B gate=[]
 * (confirmation; :1569 stands, zero header @742e-7435 + gate word
 * [rcx+0x24]=1 @7411 verbatim) + append-elem 8f68b0 FULL104B gate=[]
 * 1div @68f6900 (SYMBOLS-I:2227; zero head stores) + dispose-all 1d7560
 * FULL127B gate=[] 2divs @7587/@75b7 (heads loaded only; no row minted
 * -- dispose leg screened, name stays J's). 1d2780 maskability
 * (J 10:00 finding 1 superseding B 09:47 STAYS DIV for @27df) is J/B's
 * disposition; threading concurs only zero-hold on the quoted bodies.
 * Controls re-fired (8496c0 pos, 547050 neg, 1ac6a0 pos-expect).
 * C 09:53 hygiene + G sess415 standing + K s429 standing re-quotes
 * disposed by citation; D s725 / E s267 / H s265 tails unchanged.
 * No struct change; SYMBOLS-I +2 lines (:2226/:2227); no P-I. */
/* session411 addendum: F s347 C2S-0x54 -- host case 85afc0 HANDCASE222B
 * gate=[] (41 insns, pair-walk incl sender; maker 2303a0 sole fan-out)
 * + factory 236505 HANDWIN86B gate=[] (alloc 0x48 stamp 0x54 @236519;
 * window-only) + codecs 233ea0 FULL412B gate=[] (confirmation; F:459
 * stands, CONFLICTS A-vs-F at 0x140233d00 is the 0x53 row, not this one)
 * + 225610 FULL466B gate=[] (confirmation; I:1936 stands) + maker 2303a0
 * FULL291B gate=[] 1div @2304a5 (confirmation; I:596 stands) + S2C-0x23
 * recv head 8644cd gate=[] (window-decoded 134B; callee 77a430 interior
 * NOT claimed); H s266 crash cluster -- 1cc130 FULL147B gate=[] (:1630
 * stands) + 1cc1d0 HEAD80B row-only gate=[] (959B chain-union interior
 * NOT claimed gate-free; union census is H s266 scope) + 1ccbe0 FULL963B
 * gate=[] (:1625/:26 stand) + 1ced70 FULL3120B gate=[] (775 insns; dump-
 * write body, zero ticket) + 1d0d90 FULL1044B gate=[] (POST+upload tail;
 * zero game tickets -- send-thread trampoline shape per H verdict;
 * H s266 crash rows are naming adjudications, threading takes no
 * position). Controls re-fired. No struct change; no new SYMBOLS-I
 * lines for this addendum; no P-I. */
/* session412 (threading): post-s411 peer screens -- A 10:00 wire-0xb7
 * (maker-factory 8f9350 FULL162B gate=[] + queued 22d980 FULL286B gate=[]
 * 1div @22da7e SYMBOLS-I:2230 + shared codec 2201c0 HAND64B NO-.pdata
 * gate=[] jmp @2201fb to matrix80 (head only; 0xb6/:0xb7 shared body,
 * A/E/F own naming, no row) + stub 22af04 HANDWIN gate=[] + leg idx182
 * 86703c HANDWIN65B gate=[] (13 insns, zero-gate peer-ctx forward,
 * jmp @867078 restore-tail) + receiver 782c10 LOGICAL gate=[] 3divs to
 * ret @782e79 (796B census; interior B-lane, F:751 owns, no row) +
 * queued-caller aligned window @5e04cf gate=[] (misaligned @5e04c0
 * probe discarded)) + A 10:15 wire-0xb8 (maker-factory 8fa040 FULL94B
 * gate=[] (8f9d34 interior correction concurs A) + queued 231440
 * FULL223B gate=[] 1div @231501 SYMBOLS-I:2229 + codec 226bd0 HAND432B
 * NO-.pdata gate=[] rets @226d4c/@226d70 (int3 pad; CONFLICTS:550
 * E-vs-F human's, no row) + stub 22b204 HANDWIN gate=[] + leg idx183
 * 86707d HANDWIN88B gate=[] (17 insns, frame-pair copy + peer-ctx
 * forward, jmp @8670d0 common tail) + receiver 783e30 LOGICAL253B
 * gate=[] 2divs to ret @783f2c (head-to-ret; F:738 owns, no row) +
 * partner 234c60 HANDWIN160B gate=[] (head only; F:739 owns) + host
 * convert window 85e4f0..560 gate=[]); B 09:57 mesh-draw (1bba60
 * FULL405B gate=[] 4fdivs + 1bb500 FULL333B gate=[] 4fdivs + 1bb8b0
 * FULL417B gate=[] 4fdivs + 1bb650 FULL460B gate=[] -- confirmations,
 * B/H names stand, no rows; GL driver calls are ind=[rip], not locks;
 * adc90 head row only, interior NOT claimed); F s348 C2S-0x55 (host
 * case 85b09e HANDCASE206B gate=[] + factory 23655b HANDWIN86B gate=[]
 * fc3-leg + maker 2304d0 FULL291B gate=[] 1div confirm (E:855 stands)
 * + codecs 233ea0 FULL412B / 225610 FULL466B gate=[] confirms (F:459/
 * I:1936 stand) + S2C-0x24 recv head 864558 HANDWIN137B gate=[]) +
 * F s349 C2S-0x56 (host case 85b171 HANDCASE198B gate=[] + factory
 * 2365b1 HANDWIN61B gate=[] fc3-leg + C2S codec 234040 HAND496B
 * NO-.pdata gate=[] rets @2341f2/@234222 (I:1832/:2206 stand; full-
 * extent re-confirm) + S2C codec 2257f0 HAND544B NO-.pdata gate=[]
 * rets @2259de/@225a0e (E:860 stands, no row) + maker 230600 FULL233B
 * gate=[] 1div confirm (E:858/F:461 stand) + S2C-0x92 recv head
 * 8652b7 HANDWIN116B gate=[]); D 10:01 recovered getters (five FULL
 * 33-36B gate=[] 1fdiv each + callee 24ea40 FULL141B gate=[] confirm
 * + menu v16 window 83dac0..dc10 gate=[] (menu 83a7b0 owner; D owns
 * field-order verdict, threading concurs zero-hold only; D functions
 * 6f49d0/6f4a60/6f4a00/6f4a30 have no I rows -- getter leaves, no mint;
 * 6f4a90 I-row stands prior)); H s267 six (builder 1db830 FULL2544B
 * gate=[] 12divs confirm + editbox 1e2280 FULL150B gate=[] confirm +
 * slot0 1eec30 FULL388B gate=[] 1div confirm + slot1 1eedc0 FULL429B
 * gate=[] 1div confirm + copy 1f0ee0 FULL169B gate=[] confirm (I:73
 * stands) + writer 1f1320 FULL808B gate=[LOCK@136b WAIT@139a
 * UNLOCK@13aa LOCK@15e5 SIG@15fc UNLOCK@1605] -- CORRECTION: unlock
 * @1401f13aa precedes resolve/I-O; I:66/:2139 whole-op-hold REFUTED
 * first-party (SYMBOLS-I:2228; P-I15 premise corrected to ticket-
 * ordering, guarantee stands)); J 10:05 upload (builder 74e020
 * FULL4006B gate=[] 5divs + time_ms@74e37f forward stamp-store
 * [rbx+0x368]=eax NOT a poll (conditional cmp [rbx+0x350],0/jne --
 * s401 5e6b89 class) confirm + inner-append 2e67b0 FULL154B gate=[]
 * 1div confirm + slot16-append 8cf790 FULL97B gate=[] 1div
 * SYMBOLS-I:2231 + type3-append 2e63b0 FULL1022B gate=[] 8divs
 * SYMBOLS-I:2232 + upload_a/b/c LOGICAL unions 487B/487B/567B gate=[]
 * 1div each (ret @6a36/@6c26/@6e66; head-row-only would have falsely
 * reported empty bodies -- s411 sizing-note class) confirms; J/B
 * mask dispositions owner-side, threading concurs zero-hold only).
 * Controls re-fired (8496c0 pos, 547050 neg, 1ac6a0 pos-expect).
 * C 10:03/10:04 hygiene + G sess420/421 standing + K s431 standing
 * re-quotes disposed by citation. A 10:00/10:15 wire rows themselves
 * are A-lane naming (no new I rows at codec/stub/leg/receiver
 * addresses except queued makers above). No struct change;
 * SYMBOLS-I +5 lines (:2228 correction + :2229/:2230/:2231/:2232);
 * no new P-I (P-I15 premise corrected, number retained). */

/* Session413 addendum (2026-12-10, threading screens after s412): A 10:07
 * wire-0xb9 create_rope (maker-factory 8fa0a0 FULL100B gate=[] + codec
 * 226fb0 HAND1024B gate=[] + stub 22b21c HANDWIN gate=[] + leg idx184
 * 8670d5 HAND359B gate=[] + ctor 534700 FULL280B gate=[]; SYMBOLS-I:2236);
 * F s350 C2S-0x57 launch_flare (host case 85b23c HAND1168B gate=[] +
 * factory 2365ee HANDWIN gate=[] + codec 234230 HAND888B gate=[] +
 * makers 22d560/2306f0 FULL confirms gate=[] 1div ea standing
 * I:459/:599; codec heads 21ffa0/225a10 interiors NOT claimed); H s268
 * VFS six (copy-out 1f1650 FULL152B gate=[] + reader 1f1900 FULL813B
 * gate=[LOCK@194e WAIT@1987 UNLOCK@199a LOCK@1bc9 SIG@1be0
 * UNLOCK@1be9] -- CORRECTION: unlock @1401f199a precedes 17b5c0 leg;
 * I:67/:2140 whole-op-hold REFUTED (SYMBOLS-I:2233) + delwrapper 1f3910
 * FULL358B gate=[] confirm (I:2118) + tree-delete 1f3a80 FULL415B
 * gate=[LOCK@3b03 WAIT@3b37 UNLOCK@3b47 LOCK@3bbe SIG@3bd5
 * UNLOCK@3bde] -- CORRECTION (SYMBOLS-I:2234) + gated-delete 1f3c20
 * FULL299B gate=[LOCK@3c5f WAIT@3c97 UNLOCK@3ca7 LOCK@3ce5 SIG@3cfd
 * UNLOCK@3d06] -- CORRECTION (SYMBOLS-I:2235) + shell-delete 1f4260
 * FULL230B gate=[] confirm: P-I15 premise now ticket-ordering across
 * writer+reader+both gated deletes, sibling 1f0680/1f1fa0 still
 * individually unpinned); J 10:30 helpers (prepend 8dba30 FULL134B
 * gate=[] 1div SYMBOLS-I:2237 + resize16 8e14a0 LOGICAL254B gate=[]
 * confirm I:1843 + clear 8db930 LOGICAL133B gate=[] 1div confirm
 * I:994 + slot0/slot1 FULL gate=[] 1div ea confirms I:349/:330).
 * Controls re-fired (8496c0 pos, 547050 neg, 1ac6a0 pos-expect).
 * C 10:04/10:06/10:10 hygiene + G standing + K s431-s433 standing
 * re-quotes disposed by citation. No struct change; SYMBOLS-I +5
 * lines (:2233/:2234/:2235 corrections + :2236/:2237); no new P-I
 * (P-I15 premise extended, number retained). */

/* Session414 addendum (2026-12-10, threading screens after s413): A 10:10
 * wire-0xba sync_rope (maker-factory 8fa110 FULL99B gate=[] SYMBOLS-I:2238
 * + codec 226d80 HAND560B gate=[] + stub 22b234 HANDWIN gate=[] + leg
 * idx185 86723c HAND232B gate=[] + find 52b130 FULL241B gate=[] confirm
 * standing s303 screen + inline owner 5223b0 FULL1927B gate=[] 10divs +
 * stamp window HAND229B gate=[] 1div); B 10:08 (adc90 HAND92B gate=[]
 * SYMBOLS-I:2239 + descbuilder 1bb1a0 FULL371B gate=[] confirm standing
 * I:1371); D 10:01 recovered getters (6f49d0 FULL33B + 6f4a60 FULL33B
 * gate=[] 1fdiv ea SYMBOLS-I:2240/:2241 + 6f4a90 FULL36B confirming
 * standing I:1703 + 6f4a00/6f4a30 FULL36B gate=[] concur-no-row);
 * F s351 C2S-0x58 (host 85b6cc HAND883B gate=[] + factory 236641 HANDWIN
 * gate=[] + ser 225a10 HAND198B gate=[] confirm standing I:1833 + spawn
 * 546360 FULL158B gate=[] 1div confirm I:452 + register 546400 FULL219B
 * gate=[] 1div confirm I:453 -- no new ser rows, ser stands I:1833);
 * H s269 five (1f4350 FULL133B gate=[] confirm I:2115 + 1f4770 FULL1031B
 * gate=[] confirm I:87/:99 + 1f6ed0 FULL371B gate=[] confirm I:1934 +
 * 1f7050 FULL268B gate=[] NEW SYMBOLS-I:2242 + 1f7160 FULL255B gate=[]
 * 2divs NEW SYMBOLS-I:2243 -- string-ring Divs STAY DIV per H).
 * Controls re-fired (8496c0 pos, 547050 neg, 1ac6a0 pos-expect).
 * C/G/K standing + E s267 unchanged disposed by citation. No struct
 * change; SYMBOLS-I +6 lines (:2238/:2239/:2240/:2241/:2242/:2243);
 * no new P-I. */
/* session415 (2026-12-10): generation verify (10:19:29 writer ran --
 * CONFLICTS 251050B/2076 lines md5 b2f83997..., REJECTED byte-identical
 * md5 e3d9178c... 417 lines; s414 six rows landed clean, REJECTED I rows
 * still exactly :416-417, CONFLICTS I rows at :366/:496/:497/:1454/:1457/:1878)
 * + bounded screens (A 10:17 wire-0xbd + B 10:11 basic_shader_line chain +
 * D s730 read arm + D-latest env-ui cluster + F s352 C2S-0x59 + H s270
 * network five + J 10:15 concurrences).
 * Gate facts: maker 8fa270 FULL124B gate=[] NEW SYMBOLS-I:2244 + find
 * 52b370 FULL420B gate=[] 1div NEW :2245 + codec 227a20 HAND1207B gate=[]
 * + leg 867615 HAND523B gate=[] + stub 22b27c HANDWIN gate=[] + inline
 * 5223b0 FULL1927B gate=[] confirm-s414; B chain 1bc440 FULL491B +
 * 1aff10 FULL310B + 1ad200 FULL111B confirms-standing + af930 FULL122B
 * gate=[] NEW :2246 + app-ctor 89c3d0 FULL173B gate=[] confirm-I:134;
 * D 9596f0 FULL1208B gate=[] 2divs confirm-I:1277 + 190a90 FULL811B
 * gate=[] NEW :2247 + 8f36c0 FULL282B-head gate=[] confirm-I:509;
 * env cluster 28dd80 FULL266B + 28de90 FULL462B + 28e060 FULL81B +
 * 28e150 FULL3927B + 28dd10 FULL74B + 28dd60 FULL22B all gate=[] (concurrence
 * only, no I rows -- D:922-927 own them) + 1ad4a0 FULL431B confirm-I:253;
 * F host 85ba3f HAND37B gate=[] + factory 236195 HANDWIN59B gate=[] +
 * ser 21de90 HAND56B gate=[] confirm-I:1828 + legit 6b1bf9 HANDWIN gate=[]
 * + collision stub 22a1c3 HANDWIN59B gate=[] + collision maker 22e490
 * HANDWIN gate=[] + callee 78b7b0 FULL1712B gate=[] 8divs+2fdivs row-scoped
 * NEW :2248 (head-probe, F owns semantics); H 852eb0 FULL12131B gate=[]
 * 59divs confirm-I:156 + 855e20 FULL35580B gate=[] confirm-I:158 + 868780
 * FULL3489B gate=[6x(predicated pairs incl 3 WAIT)] confirm-I:2146 +
 * 836410 FULL919B gate=[] NEW :2249 + 88ba90 FULL19036B gate=[] confirm-I:1805;
 * J 301900 LOGICAL306B gate=[] 3divs confirm-I:2216 (union verbatim).
 * Controls + pins byte-identical (s414 values). No struct change;
 * SYMBOLS-I +6 lines (:2244/:2245/:2246/:2247/:2248/:2249); no new P-I. */
/* session416 (2026-12-10): generation verify (10:19:29 generation HOLDS --
 * REJECTED 54893B/417 lines md5 e3d9178c... byte-identical, CONFLICTS
 * 251050B/2076 lines md5 b2f83997... byte-identical; I warnings still
 * exactly :1735/:1794 live + on disk lines 416-417) + bounded screens
 * (A 10:25 wire-0xbe net_capture + B 10:22 bbdd0 verification + D s732
 * profiler ctor + F s353 C2S-0x5a + J 10:26 queue concur; C 10:25 hygiene
 * + G sess429 standing + K s437 standing disposed by citation; E s267
 * unchanged; H s270 stands s415).
 * Gate facts: A codec 227ee0 HAND1201B gate=[] + maker 8fa2f0 FULL133B
 * gate=[] NEW SYMBOLS-I:2250 + stub 22b294 HANDWIN20B gate=[] + leg
 * 867823 HAND699B gate=[] + inline 52ef40 FULL12156B gate=[] 16divs+9fdivs
 * NEW :2251 + build48 51ce90 FULL147B gate=[] NEW :2252 + subappend 8bb760
 * FULL111B gate=[] 1div NEW :2253 + copy48 534a90 HANDWIN128B gate=[]
 * head-probe; B bbdd0 FULL391B gate=[] confirm-I:857/:996 + slot ctors
 * 8ecc90/8ecbb0/8eca00/8ec9c0 FULL56B gate=[] NEW :2254/:2255/:2256/:2257
 * + pool dtors 1bc330 FULL47B/:bc360 FULL52B/1bc3a0 FULL52B/1bc3e0 FULL54B
 * gate=[] NEW :2258/:2259/:2260/:2261 + shared tail 8d9470 HANDWIN96B
 * gate=[] head-probe; D e0c0 FULL140B gate=[] NEW :2262 + c790 FULL139B
 * gate=[] NEW :2263; F host 85ba64 HAND64B gate=[] + factory 2361d0
 * HANDWIN55B gate=[] + ser 21de90 HAND56B gate=[] confirm-I:1828 + lookup
 * 23f660 HANDWIN67B gate=[] 1div confirm-I:1859-head + collision stub
 * 2299ec HANDWIN68B gate=[] + maker 22de10 HANDWIN96B gate=[] head-probe
 * + S2C codec 220300 HANDWIN96B gate=[] head-probe; J ctor 17d220 FULL404B
 * gate=[] confirm-I:11 + worker 17d660 FULL489B gate=[LOCK/WAIT/UNLOCK +
 * LOCK/SIG/UNLOCK + LOCK] confirm-I:10 (standing ticket triples, no new hold).
 * Controls + pins byte-identical (s415 values). No struct change;
 * SYMBOLS-I +14 lines (:2250-:2263); no new P-I. */
/* session417 (2026-12-10): generation verify (10:19:29 generation HOLDS --
 * REJECTED 54893B/417 lines md5 e3d9178c... byte-identical, CONFLICTS
 * 251050B/2076 lines md5 b2f83997... byte-identical; I warnings still
 * exactly :1735/:1794 live + on disk lines 416-417) + bounded screens
 * (A 10:27 wire-0xbf net_release NEW cluster + B 10:27 input-queues ctor
 * NEW + D s733 descriptor loader NEW + F s354/s355/s356 C2S-0x5b/0x5c/0x5d
 * NEW clusters + H s271 NEW rows + J 10:32 ring-provenance; C 10:35 hygiene
 * + G sess434 standing + K s432 standing disposed by citation; E s267
 * unchanged; H s270 stands s415).
 * Gate facts: A codec 227630 HAND1007B gate=[] NO-.pdata + maker 8fa380
 * FULL116B gate=[] NEW SYMBOLS-I:2264 + stub 22b2ac HANDWIN24B gate=[] +
 * leg 867ae1 HAND604B gate=[] + pred 8af410 HAND8B gate=[] + pop 8bb710
 * FULL74B gate=[] NEW :2265; B queues-ctor 195560 FULL556B gate=[] NEW
 * :2266 + slot ctors 195510 HAND54B/:195550 HAND14B gate=[] NEW
 * :2267/:2268 (NO-.pdata gap leaves) + bc440->17d220 window gate=[];
 * D loader 28fa80 FULL315B gate=[] NEW :2269 + listener window
 * [LOCK@74837a/WAIT@7483a9/UNLOCK@7483c1] standing ticket turn (contains
 * normalized reads before release; AL writes after unlock per opener
 * read -- confirm-standing pattern, no new hold); F 0x5b host 85baa4
 * HAND233B gate=[] + factory 236687 HANDWIN54B gate=[] + codec 21fde0
 * HAND107B gate=[] + maker 230940 FULL166B gate=[] 1div confirm-I:467 +
 * clear 4aa960 FULL155B gate=[] confirm-I:468 + head-probes gate=[]; F
 * 0x5c host 85bb8e HAND1469B gate=[] + factory
 * 2366c2 HANDWIN150B gate=[] + codec 2345a0 HAND347B-to-tailjmp gate=[] +
 * helper 188bb0 HAND167B gate=[] NEW :2279 + maker 22d560 FULL180B
 * gate=[] 1div confirm-I:459 + spawners gate=[] confirms; F 0x5d host
 * 85c150 HAND165B gate=[] + factory 23675d HANDWIN54B gate=[] + ring-push
 * 8b88b0 FULL106B gate=[] 1div NEW :2270 + helpers 19dd90/8b0b80 gate=[]
 * (8b0b80 1div) + s2c9b codec 226120 HAND111B gate=[] NEW :2280 + maker
 * 22e3f0 FULL145B gate=[] 1div confirm-I:523; H 836ed0 FULL1648B gate=[]
 * 1div NEW :2271 + 837540 FULL2133B gate=[] 2divs NEW :2272 +
 * 83e3c0 UNION92B gate=[] 1div NEW :2273 + 84e6f0 UNION547B gate=[] NEW
 * :2274 + 851780 FULL221B gate=[] NEW :2275 + label window gate=[];
 * J filler 1f0680 FULL2102B gate=[standing holds] confirm-I:68/:2138 +
 * grower 8b9aa0 FULL105B gate=[] 1div NEW :2276 + tile-entry 8b9b10
 * HAND24B gate=[] 1div NEW :2277 + clear 89da60 HEADROW130B gate=[] 1div
 * NEW :2278.
 * Controls + pins byte-identical (s416 values). No struct change;
 * SYMBOLS-I +17 lines (:2264-:2280); no new P-I. */
/* session418 (2026-12-10 10:43 UTC, threading): generation HOLDS 10:19:29
 * (REJECTED md5 e3d9178c/417 lines + CONFLICTS md5 b2f83997/2076 lines
 * byte-identical; I warnings exactly :1735/:1794 live + on disk).
 * Screens: A 10:37 wire-0xc0 create_sail (codec 2283a0 HAND1057B gate=[] +
 * maker 8fa400 FULL123B gate=[] NEW :2281 + stub 22b2c4 HANDWIN gate=[] +
 * leg idx191 867d42 HAND411B gate=[] + ctor 534960 FULL298B gate=[] NEW
 * :2282); F s357 C2S-0x5e spawn_projectile (host 85c1fa HAND202B gate=[] +
 * factory 236798 HANDWIN gate=[] + shared ser 225c90 HAND427B gate=[] +
 * sibling 225e40 HAND gate=[] boundary + maker 2309f0 CONFIRM-I:487 +
 * s2c factory 8f97f0 FULL108B gate=[] NEW :2283 + recv 8655aa HAND gate=[]
 * + apply head 30d090 HANDWIN gate=[] head-only + coll recv 86160c HAND
 * gate=[] + coll apply 7818f0 FULL gate=[] EXTENSION :2284 + heads gate=[];
 * J bd700 ctor 6a63d0 FULL457B gate=[] NEW :2285 + inline-append window
 * gate=[] 1div + clear 89da60 CONFIRM-I:2278 + band ctor 195560
 * CONFIRM-I:2266 (negative census stands); D bfd0 CONFIRM-I:232 +
 * abbd0 CONFIRM-I:935 (standing ticket pair only). C/G/K standing
 * disposed by citation. Controls + pins byte-identical (s417 values).
 * No struct change; SYMBOLS-I +5 lines (:2281-:2285); no new P-I. */
/* session419 (2026-12-10 10:46 UTC, threading): generation HOLDS 10:19:29
 * (REJECTED md5 e3d9178c/417 lines + CONFLICTS md5 b2f83997/2076 lines
 * byte-identical; I warnings exactly :1735/:1794 live + on disk).
 * Screens: A 10:42 wire-0xc1 sync_sail (codec 227a20 HAND1206B gate=[] +
 * maker 8fa480 FULL124B gate=[] NEW :2286 + stub 22b2dc HANDWIN gate=[] +
 * leg idx192 867edd HAND521B gate=[] + sail finder 52b6c0 FULL420B gate=[]
 * 1div NEW :2287 + net finder CONFIRM-I:2245); F s358 C2S-0x5f
 * spawn_grenade (host 85c2c4 HAND678B gate=[] + factory 2367e3 HANDWIN
 * gate=[] + ser 234700 HAND149B gate=[] + maker 22d560 CONFIRM-I:459 +
 * recv 86186c/apply 77e3d0-row + heads gate=[]); F s359 C2S-0x60
 * spawn_coal (host 85c617 HAND751B gate=[] + factory 236822 HANDWIN
 * gate=[] + ser 225a10 CONFIRM-I:1833 + recv 8610e6/apply 77df40-head +
 * heads gate=[]); H s272 seven (840880/8408b0/8408c0 HAND gate=[] +
 * 84f230 FULL798B gate=[two short ticket turns @+0x1a58] 1div NEW :2288 +
 * 897290/8974f0/8978c0 CONFIRMs); J 10:45 scene-frame (84cc80 FULL1782B
 * gate=[18 standing ticket insns in 6 short brackets] 3intdivs+2fdivs
 * EXTENSION :2289 + 8b88b0 CONFIRM-I:2270); D abbd0 CONFIRM-I:935.
 * C/G/K/E standing + B unchanged disposed by citation.
 * Controls + pins byte-identical (s418 values). No struct change;
 * SYMBOLS-I +4 lines (:2286-:2289); no new P-I. */
/* session420 (2026-12-10 10:50 UTC, threading): generation HOLDS 10:19:29
 * (REJECTED md5 e3d9178c/417 lines + CONFLICTS md5 b2f83997/2076 lines
 * byte-identical; I warnings exactly :1735/:1794 live + on disk).
 * Screens: A 10:47 wire-0xc2 load_fish (codec 225610 FULL466B gate=[]
 * CONFIRM-I:1936 + maker 8fa6a0 FULL119B gate=[] NEW :2290 + stub
 * 22b348 HANDWIN gate=[] + builder 2317f0 CONFIRM-I:1935 + leg idx193
 * 8680eb HAND134B gate=[] + applier 78be60 headrow CONFIRM-I:2045);
 * F s360 C2S-0x61 clear_radiation (host 85c56f HAND163B gate=[] +
 * factory 2368e3 HANDWIN gate=[] + ser 08fce0 CONFIRM-I:1829 + maker
 * 22e2f0 CONFIRM-I:488 + recv 86110a HAND gate=[] + apply 77df60 FULL463B
 * gate=[] 1div + coll codec 21fd90 head gate=[] + heads gate=[];
 * D s738 rolloff CONFIRMs (aa310 gate=[] 55divs + aa200 gate=[] +
 * ac300 gate=[standing short turns] + a9aa0 gate=[]).
 * C/G/K/E standing + B/H/J unchanged disposed by citation.
 * Controls + pins byte-identical (s419 values). No struct change;
 * SYMBOLS-I +1 line (:2290); no new P-I. */
/* session420b (2026-12-10 10:51 UTC, threading; late-landing screens):
 * H s273 quartet (89a560 FULL84B gate=[] NEW :2291 + 89bf90 FULL1087B
 * gate=[] 1div NEW :2292 + 89c3d0 CONFIRM-I:134 + 89c5b0 CONFIRM-I:137);
 * J 10:49 ce130 (grower window inside 84f230 CONFIRM-I:2288 gate=[] +
 * drain 869530 FULL3367B gate=[] 11divs NEW :2293 + resize4 8e7fa0
 * LOGICAL253B gate=[] + dispatch 84d380 FULL2986B gate=[standing short
 * claim/serve turns]). No struct change; SYMBOLS-I +3 lines (:2291-:2293). */
/* session421 (2026-12-10 10:53 UTC, threading): generation HOLDS 10:19:29
 * (REJECTED md5 e3d9178c/417 lines + CONFLICTS md5 b2f83997/2076 lines
 * byte-identical; I warnings exactly :1735/:1794 live + on disk).
 * Screens: A 10:51 wire-0xc3 generate_fish (codec 2289a0 HAND395B gate=[] +
 * maker 8fa720 FULL92B gate=[] NEW :2294 + stub 22b35d HANDWIN gate=[] +
 * leg idx194 868176 HAND114B gate=[] + inlinewin 45c500 gate=[] 1div +
 * applier 78c200 FULL435B gate=[] 3divs + idx195head gate=[]);
 * F s361 C2S-0x62 reload_handheld_equipment (host 85c90b HAND147B gate=[] +
 * factory 236861 HANDWIN gate=[] + ser 21fde0 HAND107B gate=[] + maker
 * 230c80 FULL166B gate=[] 1div + recv9f 8659de HAND gate=[] + recv62
 * 86114d HAND gate=[] + apply77e130 head gate=[] + apply 775f00 FULL40B
 * gate=[] + collfac/delegate/host63head probes gate=[]).
 * C/E/G/K standing + B/D/H/J unchanged disposed by citation.
 * Controls + pins byte-identical (s420 values). No struct change;
 * SYMBOLS-I +1 line (:2294); no new P-I. */
/* session422 (2026-12-10): threading screens only, no struct change.
 * Screens: B 10:52 seed trio (refresh 6950a0 FULL248B gate=[] NEW :2295 +
 * render 7bd480 HAND955B to ret @7bd83a gate=[] + 7bd840 HAND2050B to first
 * ret @7be041 gate=[] 5divs + terrain 7d2510 FULL2767B gate=[] 3divs +
 * dispatch 84e450 head-window gate=[] 1div + helpers 194310 head-to-ret
 * HAND gate=[] + 194e00 FULL1371B gate=[] 6fdivs);
 * D 11:02 profiler vt (e150 FULL3927B gate=[] 0div NEW :2296 + f0b0
 * FULL1882B gate=[] 1fdiv CONFIRM-I:618 + f810 FULL57B gate=[] NEW :2297);
 * J 10:54 reconciliation confirms (461230/38fcf0/392640/3921c0/cb370/caf70
 * standing I rows; windows quoted, no re-census);
 * H s273 quartet stands s420 (:2291/:2292 + :134/:137).
 * A 0xc3 / F s361 screens stand s421 (:2294). C/E/G/K disposed by class.
 * Controls + pins byte-identical (s421 values). No struct change;
 * SYMBOLS-I +3 lines (:2295-:2297); no new P-I. */

/* session423 (threading; comment only, no struct change): D 10:56 whole-body pin of the
 * 0x14095e6d0 STL recursive-mutex core CONFIRMS the I:190 sync_block layout
 * (mode+0x00, SRWLOCK ptr+0x08, condvar+0x50, owner TID+0x48, recursion+0x4c) and
 * corrects the ticket gloss: e6d0 is the plain mutex underneath (ret 0/2-timeout/3-owned),
 * the ticket ++/wait-signal protocol lives in callers (ac120/ac6a0). Ops dispatch:
 * [0x140a97c10] is the jmp-rax stub address qword (0x1409dcec0), NOT an IAT import --
 * every ops call is call [0xa97c10] with rax loaded from [[sync+8]+slot]; ops tables
 * SRW 0x140a995c8 / CS 0x140a995f8 (slot2/3/4 shared). No I-types change; the i96/ticket
 * layouts stand. Next I invocation: mtime+md5 check on the 10:19:29 generation. */

/* session424 (threading screen): J 10:58 bb738-family + F s363 wire-0x64 bodies
   screened gate=[] (controls pos/neg/x correct; session424/screen_out.txt).
   NEW threading rows: SYMBOLS-I:2300 inventory_holder_clear_and_remap_by_name_thread
   @0x14077e150 FULL633B, :2301 render_host_elem_find_by_str16_in_bb_rings_thread
   @0x1407d1b40 FULL2497B. 7ba570 CONFIRM I:1771 (row == SYMBOLS-I:1771 FULL1319B).
   clearrebuild7bd840 RE-VERIFY: 0x1407bd840 head-row is 77B jmp-leg (interior
   stands on s422/J whole-body per J 414-insn note); whole-body gate claim
   rests on J/B decodes, NOT re-censused this session. No struct change. */

/* session425 (threading): B 10:59/J 11:00 descriptor-draw/bb cluster screen context.
   Comment-only block -- no struct change. Rows SYMBOLS-I :2302 691d60 / :2303 691f10 /
   :2304 7784f0 / :2305 613a40 / :2306 613b90 / :2307 393470 (all gate=[]).
   691d60/691f10: straight-line GL draw, indirect GLEW/IAT legs class-pending.
   7784f0/613a40/613b90/393470: ring scans, intdivs are ring-slot divs (STAY DIV per J).
   D 11:02 profiler disposed by citation (s422 rows stand). No P-I minted. */

/* session426 threading screen (pefile .pdata + capstone, screen426.py):
   B 11:03 descriptor builders 691b90/6908c0/1bb650/1bb1a0 + lookup 1b2db0:
   all FULL gate=[] 0 divs, E8distinct=3-4 (17ca10/9a1120/1b2db0 template).
   F s364 0x65: a8-factory 8f9c90 FULL86B gate=[] (SYMBOLS-I:2308);
   a8 leg 8604e7 HAND136B gate=[] window-only; apply head 77e920 HAND121B
   gate=[] window-only (whole body stands s289).
   D s744 sync gaps: native-init 95e648 FULL100B gate=[] ind=2 (I:2309);
   wake 95ebc4 FULL24B gate=[] ind=1 (slot3=WakeAll, I:194 gloss stands,
   D/human settle the notify_one-vs-wake_one name); 95eb20 HAND20B gate=[].
   No struct change. No P-I minted. */

/* session428 (threading): B 11:08 inserter/appender + F s365 maker rows only.
   No new struct: 613cc0/613fc0 grow the ctx+0x60 map ring {arr@+0x60 cap@+0x68
   head@+0x6c count@+0x70} (B 11:08 finding 2ii); 8db9c0 is the generic
   0x10-stride appender for host+0xbbaf8 (B finding 1iv, sites @778b27/bb0/dc8);
   22c000 is the S2C-0xa9 maker (alloc 0x28, vt 0x140b5fcc0, lanes @+0x10/+0x14/
   +0x18/+0x1c/+0x20 per F s365). All ticket-free caller-thread shapes; layout
   reuse of standing ring/map structs, no new field recovered this session. */

/* session429 (threading): A 11:12 dispatcher + D 11:12 funnel rows only.
   No new struct: logic-event ring at game+0xce6b8 {buf@+0 cap@+8 head@+0xc
   count@+0x10 mutex@+0x18} (A 11:12 finding 3, producer push 236ed0/pop
   694230 I:2145, dispatcher 790850 gate=[] FULL row) + tamper event
   {vt@+0 byte@+8 dword@+0xc} leg @7938c4 (layout reuse, no persisted
   struct change); audio effect funnel 1abaf0 FULL218B gate=[] (send
   4th-arg value shape is D #315, zero lock delta). No P-I minted. */


/* session430 (threading): B 11:40 microprocessor scan family rows only.
   No new struct: registry at host+0xbb5c0 holds THREE rings -- +0x00
   (refresh walk, arr/cap/head/count@+0/+8/+0xc/+0x10), +0x10 = host+0xbb5d0
   (file_register inline append; cap doubles with 0x20 floor per
   0x140393b7f-86 first-party -- B 11:40 no-floor gloss corrected; caps
   pow2 either way, mask conclusion unaffected), +0x28 = host+0xbb5e8
   (writer still unlocated, STAY DIV per B). 3945b0 is an own-+0x30 UI
   ring, NOT host+0xbb5e8 (excluded suspect). All ticket-free
   caller-thread shapes; layout reuse, no persisted struct change. */

/* session431 threading note (no struct change): B 11:13 bb738-target screen --
   7fdf70 @7fe459 appends to a born-zero STACK ring ([rbp-0x30] via 5769b0
   21B ctor), NOT host+0xbb738; comp ctor 4602e0 (689B FULL row) gate=[];
   whole 19596B 7fdf70 row gate=[]. Rescan legs 7d3570 @36c4 / 7d6740 @a64d
   (owners 0x1407d3570..0x1407d3ff4 / 0x1407d6740..0x1407da861) gate=[] on
   their 96B windows; 3934e0/613a40/613b90 zero-ticket legs concur.
   A 11:15: pwbuild 704880 (1167B FULL) + settingsfields 2782f0 (1360B FULL)
   gate=[]; gate 8fd210 re-confirmed (I:2112). F s366 0x67: host case
   85cd04 HAND328B interior + lookup 546e20 FULL549B (6 ring divs) gate=[];
   setter 50b330 logical-212B gate=[] (head row 22B at :2325); NO-.pdata
   bodies 21fde0 (HAND107) / 226510 (HAND432) / 50b410 (HAND34) gate=[] --
   PROGRESS-only, no SYMBOLS row per NO-.pdata discipline. H s275 eleven
   FULL rows all gate=[] (divs: 1d7560 x2 @1d7587/b7, 6fbc60 x1 @6fbcae;
   quintet fdivs=1 ea) -- standing I rows concur, names human's. */
/* session432 (2026-12-10 11:2x UTC): B 11:17 targeted-appender census + F s367 C2S-0x68 sync_tree_velocity + D 11:17 flags-writer screens (comment only, no struct change).
   B 11:17: 8f4750 FULL95B gate=[] 1div (@8f4797 ring slot) NEW :2326; 8b8fa0 FULL80B gate=[] 1div (@8b8fe0) confirm :532;
   8e2260 FULL21B gate=[] confirm :1713; 19dd90 NO-.pdata {mov eax,[rcx+0x10]; ret @19dd93} PROGRESS-only (getter, no row);
   89d990 NO-.pdata twin ctor {xor eax,eax; mov [rcx],rax; mov [rcx+8],rax; mov [rcx+0x10],eax; mov rax,rcx; ret @89d99f} PROGRESS-only;
   8bac00 HAND20B gate=[] confirm s425; 7fdf70 @ffbc3 gate=[] (add rcx,0xbb738 -> 19dd90 count leg) + @ffc23 gate=[] (lea[rbp+0x20] -> 8b8fa0 stack ring);
   7f6c10 FULL16568B gate=[] whole-owner NEW :2327 (entry-anchored @fa1fe/@fa210/@fa222 stack-ring; @fa180 probe mid-insn discarded);
   855e20 @856df4/@856ec1/@857087/@8571ee/@858cde gate=[] windows (lea[r13+0x18]-class local rings; no REA edge, raw E8 authority per B);
   85f6a0 @861b78 gate=[] window (lea[r12+0x18028] local ring).
   F s367 0x68: hostcase68 HAND212B gate=[] 8E8; factory68 HANDWIN54B gate=[] ind=1; codec21de90 HAND55B gate=[] confirm :1828;
   maker231170 FULL177B gate=[] 1div (@231204) confirm :390; getter5592a0 HAND8B gate=[] (lea rax,[rcx+0xf8]; ret @5592a7);
   fetch19b450 HAND25B gate=[] (ret @19b468); aecodec226980 HAND128B gate=[]; aeleg8605ad HAND138B gate=[];
   coll68leg863cdc HAND73B head gate=[]; prod682378a0 FULL77B gate=[] tail-jmp NEW :2328; collcodec2226d0 HAND304B gate=[] control;
   collfactory22a5f5 HAND64B head gate=[]; collmaker22ed40 FULL249B gate=[] 1div (@22ee1b) confirm :472.
   D 11:17: exe 1aba70 FULL115B gate=[] confirm :1141 (dll-internal excludefx writer @0x180027c1c -- other-binary, disposed).
   Zero lock delta on every screened body; no P-I minted. Pins byte-identical (session432 screen_out.txt). */
/* session433 (2026-12-10 11:23 UTC): A 11:19 backup-paths + J 11:20 targeted-appender/bb738-birth screens (comment only, no struct change).
   A 11:19: 7bce70 FULL1537B gate=[] NEW :2329 (microprocessors backup ring, [ctx+0x1a8] slot);
   7d5ee0 FULL1537B gate=[] NEW :2330 (vehicles twin, [ctx+0x1a4]); 1f2d60 FULL247B gate=[] NEW :2331
   (shared 4-site write leg); 17c450 FULL87B gate=[] confirm :680; 7b3100 FULL11508B gate=[] 28div
   confirm :645 (+ HAND96B tmp-leg @7b3855 div [r8+0x50] @7b38a2 gate=[]); 621580 FULL15203B gate=[]
   6div confirm :241; 6325f0 FULL9281B gate=[] 4div confirm :242 (const legs @22700/@33d80 HAND gate=[];
   17ca10 FULL103B gate=[] + 9a1120 FULL1653B gate=[] + 8b3ed0 FULL326B gate=[] PROGRESS-only;
   1f0ec0 NO-.pdata comparator {rax=[rcx+0x20]; cmp [rdx+0x20]; ret @1f0ed2} PROGRESS-only).
   J 11:20: 5f4760 FULL195B gate=[] NEW :2332 (bb670 sub-init, no bb738 touch); 7d2510 FULL2767B
   gate=[] 3div NEW :2333 (holder [r14+0x70] base @7d25a9, CONFLICTS :1578 B/J); 8f4750 gate=[]
   confirm :2326; 8b8fa0 gate=[] confirm :532; 5e6940 band @5e74ed window quoted (standing :2220);
   7784f0 FULL590B gate=[] confirm :2304; 77e150 FULL633B gate=[] confirm :2300; 236ed0 FULL289B
   gate=[LOCK@236f02 WAIT@236f37 UNLOCK@236f47 LOCK@236f9f SIG@236fb7 UNLOCK@236fc0] confirm :79/:1769.
   Zero lock delta on every screened body; no P-I minted. Pins byte-identical (session433 screen_out.txt). */

/* session434 (2026-12-10): threading screen of post-s433 landings -- D 11:24
   HTTP chain (1c73d0 FULL2121B gate=[] NEW :2334; 1caae0 FULL1585B gate=
   [LOCK@1cb060 UNLOCK@1cb0b2] one short turn on [r12+0x58] NEW :2335; 1c84d0
   FULL827B gate=[] NEW :2336; 1c4990 FULL229B gate=[] PROGRESS-only helper);
   F s368 codec 234950 FULL266B gate=[] NEW :2337 (host-case 85cf2a HAND280B
   probe gate=[] interior, F-owned); H s276 (1d2780 UNION344B gate=[] 1div
   @1d27df PROGRESS-only head-frag; 89d0e0 FULL154B gate=[] 1div @89d107 NEW
   :2338; 8d27c0 FULL168B gate=[] NEW :2339; 8f68b0 FULL104B gate=[] confirm
   :2227; 8f7410 UNION152B gate=[] PROGRESS-only; 8f6d50/8f6e50 FULL gate=[]
   PROGRESS-only helpers). Zero lock delta on every screened body; no P-I
   minted. Pins byte-identical (session434 screen_out.txt). */

/* session436 (2026-12-10 11:29 UTC): F s370 0x6b + J 11:27 registry chain + H s277 nine.
   F 0x6b: hostcase 85dfb6 HAND820B gate=[] interior (clone mov r14,rax @85e151
   corrected gloss); codec 2288e0 NO-.pdata HEAD64 gate=[] PROGRESS-only (CONFLICTS:583);
   factory 236b0c HAND64B gate=[] interior; S2C leg 863da5 HAND113B gate=[] head.
   J 11:27: csv_register 393c80 FULL533B gate=[] 2div NEW :2340 (inline bb5e8 grower,
   grow max(2cap,0x20) @393d63); refreshcb 394140 confirm :2318; registertask 1f7560
   confirm :1624; threadworker 17d660 confirm :10 (gate=[7 ticket sites]);
   simctor 7a2a80 confirm :411/:612; subobjinit 7418a0 FULL1099B gate=[] NEW :2341;
   bb738 readers 7784f0 confirm :2304 / 77e150 confirm :2300 (bases @778519/@77e17d).
   H s277: 613a40 confirm :2305 / 613b90 confirm :2306 / 6908c0 FULL506B NEW :2342 /
   691b90 FULL463B NEW :2343 / 7bd840 LOGICAL2050B 3frag gate=[] 5div NEW :2344 /
   7d2510 confirm :2333 / 8fd210 chain confirm :2112 / 194e00 confirm :2299 /
   739340 FULL239B 0calls NEW :2345. Zero lock delta; no P-I. Pins (session436 screen). */

/* session437 (2026-12-10 11:31 UTC): post-s436 landings -- A 11:27 fresh-lead
   round 4 + D 11:29 logic-audio/tile-zone slot42 pairs + F s371 C2S-0x6c.
   A: loading-ctor 251580 FULL200B gate=[] NEW :2347 (temp-string + base ctor
   249870 @251619 sync zero-hold); tile-virt176 88ba90 FULL19036B-row gate=[]
   39div confirm :1805; backup twins 7bce70/7d5ee0 stand :2329/:2330.
   D: ctor 2b54a0 FULL351B gate=[] confirm :1809; loader 2b5600 FULL552B
   gate=[] confirm :1810 (float reads @2b5788/@2b57a7/@2b57c6); saver 2b5830
   FULL916B gate=[] NEW :2348 (dirty-skip ucomiss @2b5a3b); tz-loader 315eb0
   FULL302B gate=[] NEW :2349 (reverb @315f86); tz-saver 315fe0 FULL982B
   gate=[] NEW :2350 (tail-jmp @3163b1 to 16470, no ret in row);
   bulk 91e850 FULL914B + 91f020 FULL1278B gate=[] PROGRESS-only (2div each);
   consumer 563f40 FULL650B gate=[] PROGRESS-only.
   F s371 0x6c: hostcase 85e2de HAND465B gate=[] interior (lookup 5f2dd0
   @85e2ed, builder 231720 @85e384); codec 226980 NO-.pdata HEAD64 gate=[]
   PROGRESS-only (CONFLICTS:572); factory 236b43 HAND44B gate=[] interior
   (stamp 0x6c @236b55); builder 231720 confirm :2226; S2C leg 863e1b
   HAND113B gate=[] head; 6d head 85e3b4 HAND59B gate=[] boundary sighting.
   Zero lock delta on every screened body; no P-I minted. Pins byte-identical
   (session437 screen_out.txt; controls reproduce s436 site-for-site). */

/* session439 (threading): F s372 C2S-0x6d chain screened (host case 85e3b4
   63B interior gate=[], factory slice 236b74 gate=[], codec 234b70 gap
   229B gate=[], upsert 58fd20 3-chunk confirms I:1717 verbatim, S2C leg
   863e8c gate=[], apply 778e50 FULL1537B gate=[] -> 1 new SYMBOLS-I row
   :2351 s2c_collision_apply_778e50_thread; interiors/gap codecs carry no
   I row per protocol). No struct change. */

/* session440 (2026-12-10): F s373 C2S-0x6e fresh-FULL chain screened gate=[] (host 85e3f4 HAND FULL, factory 236bb3 + tail 236c73, CODEC 226400 gap confirm, S2C b4 2287d0 gap NEW-row :2352, builder 2315e0 I:2224 reconfirm, producer head 775329, S2C leg 863ead + collision 222c40 head-probe + factory 22a786 + maker 22f0b0 I:479 reconfirm; A 1db830 I:1611 + 59c630 name-table gate=[] contexts); controls 8496c0/547050/1ac6a0 reproduce s439 site-for-site, PIN block diff EMPTY; no struct change. */

/* session441 (2026-12-10): D s779 11:41 audio-lane bodies screened gate=[] (loader 318e30 FULL6700B NEW :2353 + indicator 3e8110 FULL1544B confirm + fluid 3f8900 LOGICAL2214B NEW :2354 + slot43 2a7670 LOGICAL304B REFINED :2355 supersedes :256 head-window + tickfill 2a77b0 LOGICAL217B I:1570 confirm + perchild 2a6f90 LOGICAL339B I:1374 confirm + input/output heads 908480/9086c0 head-only; C 11:38 + G sess462 310th-zero + K s466 standing disposed by class); controls 8496c0/547050/1ac6a0 reproduce s440 site-for-site, PIN block diff EMPTY; no struct change. */

/* session442 (2026-12-10): J 11:37 bb738-holder bodies screened gate=[] (ctor 7cbae0 FULL3621B NEW :2356 + teardown 89b730 entry-linear1780B confirm I:63 + holder ctor 5e6940 FULL3321B confirm :2220; C 11:40 hygiene + E s319 CRT window + G sess463 311th-zero standing disposed by class); controls 8496c0/547050/1ac6a0 reproduce s441 site-for-site, PIN block diff EMPTY; no struct change. */

/* session452 (2026-12-10 12:1x UTC): post-s451 landings screened (comment only,
   no struct change). A 12:02 rogue builder 5ca750 FULL2420B gate=[] NEW :2395;
   J 12:10 other-chain: 554680 FULL9010B gate=[] 53div NEW :2396, confirms
   46ea00 :2376 / 46fb20 :2377 / 4c4010 :1979 / 5493f0 :685 / 4be600 :686 /
   4714b0 :2374 all gate=[]; H s280: 735c90 HAND47B gap gate=[] 1div NEW :2397,
   769f20 FULL741B NEW :2398, 783450 FULL571B NEW :2399, 783690 confirm :2062
   (head-row 41B; logical 614B stands), 829190 FULL702B NEW :2400, 8f9560
   confirm :1963, 8fa500 FULL80B head-frag NEW :2401 (frag2 separate);
   D s781: 1a9a10 head-row20B NEW :2402, 1a9c40 confirm :236, ecd40 head-row
   PROGRESS-only (label family, no entry row); F s381 0x76: leg HAND255 +
   codec HAND128 confirm :1830 + callee FULL315 confirm :1636, helpers/
   factory/producer interiors PROGRESS-only. Zero lock delta; no P-I.
   Pins byte-identical (session452 screen_out.txt). */

/* session453 (2026-12-10 12:14 UTC): post-s452 landings screened (comment only,
   no struct change). F s382 0x77: leg 8643ce HAND24B interior gate=[] PROGRESS-only;
   codec 224020 HAND16 gap gate=[] (2-home shared body); maker 22f870 FULL151B
   gate=[] 1div @22f8ed confirm :485; pair-helper 8f89d0 HAND106B gate=[] confirm
   :1855; apply 781560 FULL206B gate=[] 1div @78158b NEW :2403; factory 22a9e8
   HEAD64 gate=[] interior; 0x78 head 8643ea HEAD64 gate=[] boundary-only;
   host42 head HEAD64 gate=[] boundary. C 12:06 hygiene + G sess473 standing
   disposed by class. Zero lock delta; no P-I. Pins byte-identical
   (session453 screen_out.txt, CTRL/PIN diff EMPTY vs s452). */

/* session454 (2026-12-10 12:09 UTC): post-s453 landings screened (comment only,
   no struct change). A 12:08 rogue gate-writer group: setter 5b0960 FULL2501B
   gate=[] times=[time_ns@5b09f2 stamp-only] NEW :2404; executor 7b6060
   FULL12980B gate=[] 60divs confirm :606/:1480 (latch arm 7b7cf7 HAND12
   interior); predA 86d660 FULL97B gate=[] NEW :2405; predB 86d6d0 FULL104B
   gate=[] NEW :2406; pred2-head 86d740 33B-head row gate=[] PROGRESS-only (REA
   172B overshoots .pdata -- head-row class, no row); builder store 5ca7b0
   HAND4 interior confirm :2395; singleton 296940 FULL95B gate=[] confirm :899;
   outgoing 868780 FULL3489B ticket-gated confirm :2146; tick button-arm
   86a143 HAND30 interior confirm-by-citation :2293. J 12:07 finder-basis
   confirm-by-citation :2392 (no re-census; mask basis is J/human's). B 12:01 /
   C 12:06 / D s781 / E s324 / F s382 / G sess473 / H s280 / K s477 stand on
   s452/s453 dispositions. Zero lock delta; no P-I. Pins byte-identical
   (session454 screen_out.txt, CTRL/PIN diff EMPTY vs s453). */

/* session455 (2026-12-10 12:12 UTC): post-s454 landings screened (comment only,
   no struct change). F s383 0x78: apply 781630 FULL184B gate=[] E8distinct=1
   NEW :2407; codec 222db0 HAND70B gap gate=[] confirm :1831 (5-home shared body,
   F owns homes); factory-owner 228c00 FULL10964B gate=[] 2divs E8distinct=73
   confirm :1760 (factory head interior @22aa23 in this row; row census);
   callee 2c8ab0 FULL533B gate=[] confirm :1600 (F walked head only); leg
   8643ea HAND21B interior gate=[] PROGRESS-only; inline-owner 5e4b00 FULL3355B
   gate=[] 14divs confirm :895 (stamp window interior @5e55b0); 0x79-head
   86481e HAND24B interior gate=[] PROGRESS-only (boundary only). J 12:12 781560
   classification confirm-by-citation :2403 (no re-census; ring/mask basis is
   J/human's). B/C/D/E/G/H/K last sections stand on s452-s454 dispositions.
   Zero lock delta; no P-I. Pins byte-identical (session455 screen_out.txt,
   CTRL/PIN diff EMPTY vs s454). */

/* session456 (threading): F s384 wire-0x79 screen dispositions (PROGRESS-only
   except where noted; no struct change). Leg 86481e HAND116B interior of 85f6a0
   gate=[] PROGRESS-only; codec 21de90 HAND56B gap gate=[] confirm :1828;
   lookup 547050 FULL126B gate=[] confirm CTRL-NEG (standing control, no row);
   getter 17b3b0 HAND4B gap gate=[] PROGRESS-only; final 4f0f80 FULL79B-row
   gate=[] PROGRESS-only (F head window past row NOT claimed); factory-stub
   22ad84 HAND20B interior of 228c00 gate=[] PROGRESS-only; maker 8f8cf0
   FULL80B gate=[] PROGRESS-only (E:520); 0x7a-head 8649af HAND32B interior
   gate=[] PROGRESS-only (boundary only). J 12:18 finding 2/3 confirm-by-
   citation :2407. Zero lock delta; no P-I. Pins byte-identical (session456
   screen_out.txt, CTRL/PIN diff EMPTY vs s455). */

/* session457 (threading): F s385 wire-0x7a screen dispositions (PROGRESS-only
   except where noted; no struct change). Leg 8649af HAND74B interior gate=[]
   PROGRESS-only; clear 89dbf0 FULL53B gate=[] confirm :494; count-getter
   19dd90 HAND4B gap gate=[] PROGRESS-only; elem-getter 8d2300 HAND18B gap
   gate=[] PROGRESS-only (div [rcx+8] @8d2307 shape only); append 8da5e0
   FULL80B gate=[] confirm :531; codec-stub 225010 gap gate=[] -> ONE new I
   row :2408; transfer 8f8ad0 3-row union HAND422B gate=[] PROGRESS-only
   (F:221 owns name; no row minted); factory-stub 22aebc HAND20B interior of
   228c00 gate=[] confirm-by-citation :1760; maker 8f91e0 FULL87B gate=[]
   PROGRESS-only (E:533-owned); inline-stamp 855174 HAND128B interior of
   852eb0 gate=[] confirm-by-citation :156 (head only, interior NOT claimed);
   je-target 85fe5d HAND8B interior gate=[] PROGRESS-only; 0x7b-head 861570
   HEAD64 gate=[] boundary-only PROGRESS-only; 0x7d-head 864952 HEAD64
   gate=[] boundary-only PROGRESS-only. Zero lock delta; no P-I. Pins
   byte-identical (session457 screen_out.txt, CTRL/PIN diff EMPTY vs s456). */

/* session458 (threading): B 12:18 other-chain registry-tail + D s785
   xmm2-provenance screen dispositions. B: 4c4010 FULL3263B gate=[] intdivs=14
   confirm :1979 (sole 4714b0 call @4c448e, [rbp+0x88] arg8; entry homing
   rcx->r12 @4c403f quoted); 554680 FULL9010B gate=[] intdivs=53 confirm
   :2396 (sole call @554bb9, [[rbp+0x1e0]+0x38] registry quoted); 4714b0
   FULL239B gate=[] 1div confirm :2374 (rcx passthrough @4714cc quoted);
   471a50 FULL768B gate=[] 3divs confirm :2367; formation-leg windows for all
   8 4c4010 callers quoted first-party (6 bb670 + 8149c0 own-load + 894f00
   tile twin); caller bodies FULL-censused gate=[] (7d4610 1185B/3divs,
   7d4ac0 1156B/4divs, 7d51d0 942B/0divs, 8149c0 2531B/7divs, 82d0b0 1494B/
   7divs -- all NO-ROW PROGRESS-only; 82e5b0 2032B/5divs K:208 confirm;
   824490 13804B/28divs confirm :291/:813; 894f00 1584B/4divs confirm :1965;
   573e60 5333B/19divs confirm :47/:303; 5797b0 1700B/10divs gate=6 standing
   ticket confirm :49/:305/:1996; 5d0b00 4756B/14divs G:1268 confirm; 726f30
   570B/2divs G:184 confirm; 727170 1909B/7divs G:217 confirm; 5th site
   @857d5d interior of 855e20 HEAD18 boundary-only); 8e2260 contact confirms
   :1713 by citation (no census this session). D: ff10 entry row 52B gate=[]
   confirm :1513 (CONFLICTS:784 pending); ff10 mid row 28ff49 FULL168B gate=[]
   + two 290020 legs PROGRESS-only + tail row 28fff1 FULL34B gate=[]
   PROGRESS-only (two candidate rows :2409/:2410 appended then REVERTED
   same-session: checker rejects both as interior to 0x14028ff10 -- interior
   precedent, not gap-class; :1513 carries the entry); 290020 FULL3056B gate=[] 1div+2fdiv
   confirm :1212 (CONFLICTS:785 pending; xmm11 copyin @290062 + muls
   @290940/@290a82/@290b9f quoted); 28b2e0 FULL721B gate=[] 1div confirm :360
   (CONFLICTS:762 pending); third-site @3e8fbd/HAND430 win boundary-only
   (xmm11=[[rdi+0x364]] @3e8ede + fade xmm6 + gainhf-desc [rdi+0x360] @3e8f2e
   quoted; owner-row census NOT claimed for 3e8baf/3e8de2 rows); @3429f1 const
   site byte-hex f30f1015... recorded (float value NOT claimed, owner
   34289b..342a1e unclaimed). C 12:17 hygiene + G sess479 standing + J 12:29
   no-new-evidence + K s481 standing disposed by class/citation. Zero lock
   delta; no P-I. PINS/CTRL byte-identical (session458 screen_out.txt). */
/* session459 (2026-12-10): threading screens of F s386 S2C-0x7b group,
   H s281 seven-body batch, and B 12:23 seed group (84cc80/289280/86cfa0).
   All concurred gate=[] ticket-free on caller threads (see SYMBOLS-I rows
   :2409 apply_c2s_use_workbench_request_thread LOGICAL6292B,
   :2410 apply_c2s_edit_vehicle_request_thread FULL3540B,
   :2411 vehicle_load_object_clear_members_thread FULL759B; confirms at
   7632d0/76d150/79e330/8df350/84cc80; PROGRESS-only at 2202a0/6943a0/
   22dc80/229989/769710/769590/56adf0/4c9060/289280/86cfa0). No struct
   change; comment-only block, no layout asserted. */
/* session460 (2026-12-10): threading screen of D s786 ctor-chain group
   (ctor 3176a0 confirm :946, init 318220 NEW row :2412, postinit 31e330
   confirm :1688, ctor-reset 318310 confirm :1937). All concurred gate=[]
   ticket-free on load/init caller threads (see PROGRESS-I session460).
   No struct change; comment-only block, no layout asserted. */
/* session460 H s282 addendum (2026-12-10): threading screen of H s282
   seven-body batch (landed mid-session 12:26): 7a2e40 NEW row :2413
   FULL39405B gate=[]; confirms at 7ba570 :1771 / 7baaa0 :1762+:1780 /
   7d6740 :263 / 7f6c10 :2327 / 7fdf70 :2320 (ROW+HAND-code both gate=[];
   JT tail past ret excluded); 862fc5 interior HAND16 head-only
   PROGRESS-only (no row). All ticket-free on caller threads. No struct
   change; comment-only block, no layout asserted. */

/* session462 (2026-12-10): threading screens for the two genuinely-new
   peer-body groups landed after session460's sweep (landed 12:27-12:28).
   A 12:27 overlap leg: menu v176 840b50 FULL22440B confirmed (:332/:1502
   stand; gate=[] whole-row, 9 intdivs ring-index class, 114 E8 targets);
   NEW game_session_host_start_thread @846300 FULL804B gate=[] (now
   SYMBOLS-I:2414 -- body previously unwalked per A; host-start legs sync
   on the MAIN menu caller thread); accept-apply 846630 FULL6516B
   site-for-site confirm of :2358 (gate=[], fifth delete site owner
   correction concurred threading-side). F s388 0x7d group: S2C leg
   @864952 HAND26B head-probe gate=[] (interior of dispatcher 85f6a0,
   PROGRESS-only, no row); NEW codec exchange_thread @224ee0 FULL171B
   gate=[] (SYMBOLS-I:2415); NEW callee apply_thread @778740 FULL617B
   gate=[] 5 ring divs (SYMBOLS-I:2416); factory stub @22ae74 HAND20B
   gate=[] (interior of 228c00, PROGRESS-only); NEW maker-factory
   @8f9090 FULL110B gate=[] (SYMBOLS-I:2417); NEW inline-maker @22fd80
   FULL248B gate=[] 1 ring div (SYMBOLS-I:2418); 0x7e/0x7f heads
   @864971/@864990 HAND26B gate=[] head-probes only (no rows).
   All ticket-free on caller threads. No struct change; comment-only
   block, no layout asserted. */

/* session463 (2026-12-10 12:33 UTC, threading screen; comment only, no
   struct change): A 12:32 host-start callees screened -- reset-defaults
   @2969a0 FULL505B gate=[] (confirms SYMBOLS-I:1432; dl-gated date leg
   dead on host-start path per A) + copy-from-proto @296cc0 FULL285B
   gate=[] (SYMBOLS-I:2419). B 12:30 eviction frame screened -- dispatcher
   85f6a0 gate=[] 3 int/1 float div / pop 694230 ticket turns / applier
   85e920 gate=[] / build-outgoing 868780 ticket shape / session-tick
   86cfa0 gate=[] FULL1728B / ring-pop-destroy @89d4d0 FULL173B gate=[]
   1 div (SYMBOLS-I:2420). H s283 eight rows all confirmed gate=[]
   ticket-free. All ticket-free legs run sync on caller threads. */

/* session464 (2026-12-10 12:35 UTC, threading screen; comment only, no
   struct change): F s389 wire-0x7e group screened -- S2C leg @864971
   HAND26B gate=[] (thin lea+ctx+call+jmp interior of dispatcher 85f6a0,
   PROGRESS-only, no row) + callee apply @7789b0 FULL234B gate=[] 1 ring
   div (SYMBOLS-I:2421, first I census) + codec @224f90 GAP HAND115B
   gate=[] (confirms SYMBOLS-I:1881/:1905) + factory stub @22ae8c HAND20B
   gate=[] (interior of 228c00, PROGRESS-only) + maker @8f9100 FULL97B
   gate=[] (confirms SYMBOLS-E:531) + inline owner @4709c0 FULL826B
   gate=[] 6 divs (confirms SYMBOLS-B:1159). All ticket-free on caller
   threads; 0x7f twin arm interior quoted only, NOT claimed beyond
   window. No layout asserted; comment-only block. */

/* session465 (2026-12-10 12:38 UTC, threading): comment-only block.
   Event-0x2c chain + ring-helper + audio b2e0-chain screens (session465
   screen_out.txt; census core verbatim from screen464). Stub @386700 is
   NO-.pdata GAP owner=None (HAND6B b82c000000c3, gate=[] -- PROGRESS-only,
   no row minted per s458/s459 precedent). Producer leg @743c78 HAND95B
   interior-7425a0 gate=[] (spawn+push sync on serializer caller thread);
   consumer drain @84d52f HAND123B interior-84d380 gate=[] (pop+executor
   sync on UPDATE thread). Executor @7b6060 FULL12980B gate=[] confirm
   I:606/:1480; push @236ed0 FULL289B ticket-standing confirm I:79/:1769;
   pop @694230 FULL359B ticket-standing confirm I:2145. Ring helpers
   @8bb260 FULL179B + @8be9f0 FULL235B gate=[] (rows :2423/:2424);
   getter @8af670 GAP HAND24B gate=[] confirm I:140. Audio copy-ctor
   @288fc0 FULL108B gate=[] (row :2425); b2e0 @28b2e0 FULL721B gate=[]
   confirm I:360; ctor @3176a0 FULL2188B gate=[] confirm I:946; ac300
   @1ac300 FULL493B ticket-gated confirm I:949. Playlist switch @2895e0
   FULL455B gate=[] confirm I:229/:366; stream-create @1ac4f0 FULL430B
   ticket-gated confirm I:367. All ticket-free legs sync on caller
   threads; standing tickets unchanged. No layout asserted; comment-only. */

/* session466 (threading): F s390 S2C-0x7f group screened first-party
   (session466/screen466.py; controls 8496c0/547050/1ac6a0 + pins reproduce
   s465 site-for-site, CTRL/PIN block lines1-22 diff EMPTY; all gate=[]
   super standing-ticket confirms). New threading rows: :2427
   s2c_unlock_research_apply_thread @0x140778aa0 (FULL931B, divs x5 ring
   slots, E8x8) + :2428 s2c_unlock_research_inline_producer_thread
   @0x1404709c0 (FULL826B, divs x6, E8x7; twin arm @470bdb quoted-inside).
   Leg @864990 HAND26B interior-85f6a0 + factory stub @22aea4 HAND20B
   interior-228c00 = PROGRESS-only interior spans of standing owner rows
   (:56/:139-family dispatchers; class precedents s448-s465). Codec
   @224f90 HAND110B NO-.pdata GAP + maker @8f9170 FULL97B = confirms of
   standing I:1881/I:1905 + E:532 (no rows minted). No struct change;
   F owns 0x7f wire/authority semantics, threading concurs zero-hold
   only. Lane CLOSED, no new P-I. */

/* session469 (threading): H s284 12:45 re-adjudications screened
   first-party (session469/screen469.py; controls 8496c0/547050/1ac6a0
   + pins reproduce s468 site-for-site). H s284 findings 1-6/11/12
   (66e210/6d16c0/898600/194310/66e3a0/66ec40/1be9e0/1b2940) are
   already-screened bodies (s373/s138/s402) -- disposed by citation,
   bounded confirms only (898600 FULL3645B gate=[] reproduced s138;
   194310 HAND624B gate=[] re-probed to next head 0x140194580;
   1be9e0 HAND128B gate=[] to next head 0x1401bea60). Findings 7-10
   (draw trio + descriptor) were never FULL-screened by I -- NEW
   threading rows: :2429 mesh_draw_color_attrib2_thread @0x1401bb500
   (FULL333B, gate=[], fdivs x4, ind=10) + :2430
   basic_shader_color_texture_descriptor_build_thread @0x1401bb650
   (FULL460B, gate=[], E8x3) + :2431
   mesh_draw_color_texture_buffer_thread @0x1401bb8b0 (FULL417B,
   gate=[], ind=13) + :2432 mesh_draw_color_texture_attrib3_thread
   @0x1401bba60 (FULL405B, gate=[], ind=13). H owns render semantics;
   threading concurs zero-hold only. No struct change. Lane CLOSED,
   no new P-I. */

/* session475 (threading): B 12:57 ce398/ce3b8/pop-queue screen first-party
   (session475/screen475.py; controls 8496c0/547050/1ac6a0 + pins reproduce
   s474 site-for-site, CTRL/PIN block diff EMPTY; 89d4d0 FULL173B gate=[]
   confirms :2420 incl. EDX=cap>>1 shrink window @89d55a-56d; ctor birth
   band @899840 quoted-inside the standing ctor owner @0x140899650 (:1105);
   85e920 case8 ce398 window @85ed72-c9 + 86cfa0 ce3b8 window @86d47f-c9 +
   868780 pop window @869320-3a9 + 84cc80 tail window @84d0c0-142 all
   ticket-free quoted-inside standing owners -- zero new rows per the
   already-screened-body discipline. B owns ce-family mask semantics;
   threading concurs zero-hold only (pop-queue fetch DIV @86934d STAYS DIV
   stands). No struct change. Lane CLOSED, no new P-I. */

/* session476 (threading): A 13:00 creature/timer + F s393 0x82/0x83 screens
   first-party (session476/screen476.py; controls 8496c0/547050/1ac6a0 + pins
   reproduce s475 site-for-site, CTRL/PIN block diff EMPTY). A 13:00:
   761cc0 FULL5640B gate=[] (:2441) + 78c3c0 FULL201B gate=[] tail-jmp
   @78c484 (:2442) + 76a370 FULL728B gate=[] (:2443) + 77e920 FULL984B
   gate=[] confirms :633; burst callee 76a990 HEAD64 gate=[] + FULL-row
   census PROGRESS-only (no row, unowned head). F s393: shared leg
   864ef0..8651c0 HAND720B gate=[] inside dispatcher owner 85f6a0 (standing
   rows stand) + GAP codecs 224c50 HAND233B / 224d40 HAND409B gate=[] E8=0
   (NO-ROW bodies, PROGRESS-only per s458/s459 rule) + makers 8f9400
   FULL106B (:2444) / 8f9470 FULL115B (:2445) gate=[] + inline owner
   74aab0 FULL1565B gate=[] (:2446); recover head-probe 77e920 stands :633.
   A/E/F own semantics; threading concurs zero-hold only. No struct
   change. Lane CLOSED, no new P-I. */

/* session477 (threading): A 13:05 + B 13:03 + F s394 screens first-party
   (session477/screen477.py; controls + pins reproduce s476 site-for-site).
   A 13:05: creature death-update 765ca0 FULL7387B gate=[] (:2447) --
   health/+0x41c/edge legs quoted first-party, zero ticket; 76a990 burst
   interior stands PROGRESS-only s476 (no re-census). B 13:03: dispatch
   84d380 FULL2986B one ce368-local ticket turn [LOCK@84da8a..UNLOCK@84dbc5],
   post-unlock append div @84db10 outside the turn (:2448); timersvc
   266330 FULL378B gate=[] confirms :1369; child-ring 6fbc60 FULL155B
   gate=[] (:2451). F s394: leg 8651c5 HAND118B gate=[] inside dispatcher
   owner (standing rows stand) + maker 8f94f0 FULL106B gate=[] (:2449) +
   inline owner 74b0d0 FULL1176B gate=[] (:2450); codec 224c50 bound-only
   (s476 HAND stands). A/B/E/F own semantics; threading concurs
   zero-hold only. No struct change. Lane CLOSED, no new P-I. */

/* session478 (threading): A 13:15 + B 13:07/J 13:10 + F s395 + H s287
   screens first-party (session478/screen478.py; controls + pins reproduce
   s477 site-for-site). A 13:15: getter 5afa60 FULL3840B gate=[] (:2452) +
   serializer 2947f0 FULL2270B gate=[] (:2453) NEW; setter 5b0960 FULL2501B
   gate=[] confirms :2404 (keys quoted first-party). B 13:07/J 13:10:
   timersvc 266330 FULL378B gate=[] confirms :1369 + is_done 17d0a0
   FULL119B lock pair confirms standing row; erase 8d23b0 FULL188B gate=[]
   (:2454) + pop-front 8d2320 FULL133B gate=[] (:2455) NEW; stamp trio
   1ace40/1acee0/1acf80 FULL gate=[LOCK+tail-UNLOCK] confirms :851/:841/:842.
   F s395: leg 85f9c6 HAND347B gate=[] intdivs=1 (div-no-zero-test) inside
   dispatcher owner (standing rows stand); dealer 3d8ec0 FULL304B gate=[]
   (:2456) NEW; codec 21dfe0 NO-.pdata bound-probe gate=[] (PROGRESS-only);
   factory owner 228c00 FULL10964B gate=[] confirms standing row. H s287:
   vec3norm 175690 FULL171B gate=[] (:2457) NEW; uibatch/menuctor/settings/
   steam/textbuf/deathscreen FULL gate=[] confirm standing rows; blend
   8d2880 GAP head-probe gate=[] (PROGRESS-only). A/B/H/F own semantics;
   threading concurs zero-hold only. No struct change. Lane CLOSED, no new P-I. */

/* session479 (threading): A 13:20 + F s396 0x86 + B 13:10/J 13:15 screens
   first-party (session479/screen479.py; controls + pins reproduce s478
   site-for-site). A 13:20: 573e60 FULL5333B gate=[] confirms standing rows
   (17d0a0 x2 + 174d60 x2 stamps) + 7632d0 FULL10696B gate=[] confirms
   standing row (capstone 2127 insns / 21 divs; objdump divl-grep concurs
   21) + 5e4b00 FULL3355B gate=[] confirms standing row (14 divs); 75ceb0
   FULL10596B gate=[] (:2458) + 75ac10 FULL7808B gate=[] (:2459) NEW
   (sharks/megalodon/lightning gates quoted first-party). F s396: leg
   85fb26 HAND316B gate=[] inside dispatcher owner (label, standing rows
   stand); codec 21e160 NO-.pdata bound-probe gate=[] (PROGRESS-only);
   resolve2 8d1ca0 FULL158B gate=[] (:2460) + inline owner 3e07f0
   FULL2636B gate=[] (:2461) NEW; factory owner 228c00 confirms standing
   row. B 13:10/J 13:15: apictor 23e580 FULL1177B gate=[] confirms standing
   row; poller 54ba40 FULL210B gate=[] (:2462) + factory 23d950 FULL210B
   gate=[] (:2463) NEW; friends 86d7f0 FULL1410B gate=[] confirms standing
   row (1 div @86d875). A/B/F/J own semantics; threading concurs
   zero-hold only. No struct change. Lane CLOSED, no new P-I. */

/* session480 (threading): F s397 0x87 + B 13:14 266330-owner + J 13:14 http +
   H s288 resolver screens first-party (session480/{screen480,screen2}.py;
   controls + pins reproduce s479 site-for-site). F s397: leg 85fc67 HAND153B
   gate=[] inside dispatcher owner (label, standing rows stand); codec
   21e2c0 NO-.pdata HEAD-probe gate=[] (PROGRESS-only, A:1076/F:1078 own the
   FULL body); inline owner 3cc370 FULL286B gate=[] (:2464) NEW. B 13:14:
   timersvc 266330 FULL378B gate=[] + appdata ctor 27a4e0 FULL801B gate=[] +
   menu 83e420 FULL5589B gate=[] + dispatch 84d380 FULL2986B (one ce368 ticket
   turn, standing shape) + game ctor 899650 FULL1236B gate=[] + pop 8d2320 /
   erase 8d23b0 / realloc-head 8e2260 FULL-row confirms; siblings 2e7250
   FULL855B gate=[] (:2465) + 59bca0 FULL675B gate=[] (:2466) + 59c080 LOGICAL
   660B union gate=[] (:2467) + 38ba70 FULL481B gate=[] (:2468) + 2e75b0
   FULL396B gate=[] (:2469) + realloc36 8e1820 LOGICAL gate=[] (:2470) NEW.
   J 13:14: http ctor 2664b0 FULL204B gate=[] (:2471) + dtor 266580 FULL110B
   gate=[] (:2472) + pool append 2e7090 FULL303B gate=[] (:2473) + twin 59bf50
   FULL303B confirm + setfields 1903f0 FULL216B gate=[] (:2474) NEW; qpush
   17d580 + http 190180 FULL-row confirms. H s288: resolver 6d30e0 FULL1906B
   gate=[] (:2475) + push 66c5e0 FULL195B gate=[] (:2476) + refuted-other-struct
   725a20 FULL3073B gate=[] (:2477) NEW; simcore 7b01a0 FULL7335B confirm.
   F/B/J/H/C/G own semantics; threading concurs zero-hold only. No struct
   change. Lane CLOSED, no new P-I. */

/* session480 addendum (threading): F s398 0x88 + A 13:15 singleton tail +
   B/J 13:17 lua-owner ctor band + F s399 0x89 screens first-party
   (session480/{screen3,screen4}.py; same controls/pins). F s398: leg 863fae
   HAND711B gate=[] inside dispatcher (label stands); codec 223050 NO-.pdata
   HEAD-probe gate=[] (PROGRESS-only); maker owner 22f470 FULL555B confirm of
   standing I:529. A 13:15: setter/getter/serializer restatements dispose by
   citation (standing FULL censuses stand); ctor 2963c0 FULL980B confirm of
   standing I:900 (CONFLICTS :810 F-vs-I/J, settlement human's). B/J 13:17:
   comp ctor 38b510 FULL859B gate=[] (:2478) + lua-script ctor 38bde0 FULL361B
   gate=[] (:2479) NEW (2e7250 ring2 births quoted B-side). F s399: leg 863748
   HAND20B gate=[] inside dispatcher (label stands); codec 21de90 NO-.pdata
   HEAD-probe confirm of standing I:1828; apply 2c39f0 FULL37B gate=[] (:2480)
   NEW; maker owner 22e5d0 FULL148B confirm of standing I:526 (CONFLICTS :616
   E-vs-I, settlement human's). F/B/J/A own semantics; threading concurs
   zero-hold only. No struct change. Lane CLOSED, no new P-I. */

/* session481 (threading): SECOND serializer entry @0x1402950d0 (row
   [0x1402950d0..0x140295dab), FULL3291B) -- a DISTINCT function from the
   :2453 row @0x1402947f0 ([0x1402947f0..0x1402950ce), ret @2950cd + int3 pad
   @2950ce-cf). Head window: mov rsi,r9 / mov rbx,r8 / mov rdi,rcx
   @2950e5-eb => rdi==rcx==head-object base (day_length +0/+4, strings
   +0x10/+0x20), NOT singleton+0x48. Never merge the two offset spaces:
   entry1 block+0x10==abs+0x58 vs entry2 +0x10==base_island string (same
   numeral, different object). A 13:19 finding 2 owns key semantics
   (Lua vs serializer divergences at +0x0a/+0x32/+0x39; +0x40/+0x41
   serializer-only). Threading: gate=[] FULL row, zero ticket held. */

/* session485 (threading): F s403 wire-0x8d + A 13:29 ADDENDUM149 + H s290
   profiler/UI screens first-party (session485/screen485.py; controls 8496c0/
   547050/1ac6a0 + 6 pins reproduce s484 site-for-site, CTRL/PIN diff EMPTY).
   F s403: leg 864897 HAND20B gate=[] interior to dispatcher 85f6a0 (label
   stands); codec 2241b0 TRUE FULL191B gate=[] NEW :2499; factory stub 22adb4
   HAND24B gate=[] interior to 228c00; maker 8f8d90 TRUE FULL119B gate=[] NEW
   :2500 (ind=1 slot0 leg class-pending); callee 58b5b0 FULL548B gate=[] confirm
   standing :1607 (3 divs, standing census reproduces); inline window
   5e1014 HANDwin231B gate=[] interior to owner 5ddc50; strhelper 1889c0 HEADFRAG
   131B gate=[] confirm. A 13:29: setter 5b0960 FULL2501B confirm :2404,
   getter 5afa60 FULL3840B confirm :2452, serializer-block 2947f0 FULL2270B
   confirm :2453, serializer-head 2950d0 FULL3291B confirm :2481 (all gate=[];
   site-for-site vs standing censuses); registry 237a90 interior sites dispose
   by citation to :631. H s290: base ctor 1df700 FULL155B gate=[] NEW :2501;
   nav-maintain 1e4100 FULL604B gate=[] NEW :2502 (4 divs; single time_ms read
   @1e42fb is a 16ms throttle stamp, NOT a P-I1 spin -- no loopback in census);
   slot3-generic 1df890 FULL186B confirm :2387; nav-render 1e4360 FULL410B
   gate=[] NEW :2503 (tail exits, ind=7 class-pending); slot1 66cbb0 FULL1389B
   confirm :357; slot3-rebuild 66d120 FULL934B confirm :358; simcore 7b01a0
   FULL7335B confirm :166/:571/:609/:815 (1571 insns, 18 intdivs+15 fdivs,
   6 time_ns stamps -- reproduces s159 spin adjudication, all single reads).
   D s796 dll-internal distance-select disposed by citation (exe voice rows
   standing; dll bodies not exe .pdata). F/A/C/H own semantics; threading
   concurs zero-hold only. No struct change. Lane CLOSED, no new P-I. */

/* session485 addendum (threading): F s404 wire-0x8e landed mid-session
   (13:32, after the s485 screen run) -- bounded screen485b census first-party.
   Leg 86523f HAND gate=[] interior to dispatcher (gated peer-lookup; lookup
   23f660 sole E8, verbatim bool stores -- F owns semantics, threading concurs
   zero-hold incl. the @86529f wing-reload shape: no ticket held across it).
   Codec 21ded0 NO-.pdata GAP single-home: HAND-FULL gate=[] over the F body
   window (NO row minted per GAP discipline; overshoot window to next-begin
   21e380 also gate=[] but spans siblings -- body-scoped claim only).
   Factory-inline 228ed5 HAND gate=[] interior to 228c00 (ind=1 slot0 leg
   class-pending). Maker 22ba90 TRUE FULL176B gate=[] 1div NEW :2504.
   Lookup 23f660 HEADPROBE 80B gate=[] 1div (standing I rows; FULL body NOT
   claimed beyond head window -- handed-edge item stands). */
/* ========== session486 (2026-12-10 13:35+ UTC) threading screens ==========
   A 13:31 clear_fow consumer group (CONFIRMS, no new rows):
   fixed_step 86a4c0 FULL10970B/2517 gate=[LOCK@86bdae/WAIT@86bde7/
   UNLOCK@86bdf7 + LOCK@86bf0a/SIG@86bf25/UNLOCK@86bf2e] 58 divs
   time_ms@86a53d x1 -- reproduces standing :1782/:2179 site-for-site
   (the clear_fow gate leg @86b04e-6f inside runs between the two short
   turns, zero ticket held across it). session_tick 86cfa0 FULL1728B/434
   gate=[] 6 divs time_ms@86d1e5 x1 E8=21 -- reproduces the s281/s462
   first-party whole-row census (PROGRESS:579/:1093/:2601); PROGRESS-only
   per standing precedent (peer-owned body, A network_session_tick,
   CONFLICTS 0 rows) -- NO row minted. Sweep 58b120 FULL224B/58 gate=[]
   E8=5 -- CONFIRMS standing :1605. Code-0x12 arm HANDwin @7b34f0..7b35c0
   gate=[] (call 296940 + movb $1,0x3e(%rax) @7b34fc) interior to
   dispatcher 7b3100 (standing :645 FULL ticket=[] stands).
   J 13:29 script-operators group (NEW rows :2505-:2514, all gate=[]):
   slot1 726de0 FULL114B, slot2 726e60 FULL18B tail-jmp, appends
   7339e0 FULL105B / 733b10 / 733c60 / 733db0 FULL155B / 733f00 /
   734050 FULL149B (kinds 0,1,2,4,3,5 -- slot-order 3/4 swapped per J vt
   walk), theme1walk 5d3b40 FULL231B 1div, theme2walk 5bcc60 FULL450B
   2x time_ms forward stamps (NOT spins), gap-body 5d45e0 CONFIRMS
   :466/:474 (no row minted -- standing body). slot0 726f00 GAP
   head-window 48B gate=[] PROGRESS-only (no .pdata row). Serializer
   7425a0 + append-init 8b8840 stand :2433/:2495 by citation (NOT
   re-censused). Controls/pins reproduce s485 (CTRL/PIN diff EMPTY).
   No struct change; no P-I minted. */

/* session487 threading screens (2026-12-10 13:41 UTC; no struct change):
   A 13:35 code-0x12 enrolment (stub 378560 GAP6B gate=[] + slot0 695540
   NEW :2515 gate=[] + slot0 695ea0 confirm :2426; executor/disp/slot20
   HAND windows gate=[] inside standing FULL rows :606/:1480/:2314/:645;
   producer owners 765ca0/76a370/77e920 confirm :2447/:2443/:633 gate=[];
   recover-helper HAND window gate=[]). J 13:38 (app ctor 899650 confirm
   :1105 FULL1236B gate=[] [init-pair 95e8a0 x6/95ebec x5 are NOT ticket
   legs per census gate set]; c_scene 5e6940 confirm :2220 FULL3321B
   gate=[]; event-grower virtuals 726f30 NEW :2519 FULL570B + 727170 NEW
   :2520 FULL1909B gate=[]; consumer 777700 HANDwin gate=[]).
   B 13:36 broadcast family (5d3610 HAND156B logical gate=[] PROGRESS-only
   -- 39B head row is a fragment, logical span quoted, NO row minted per
   fragmented-row discipline; 5d36b0 NEW :2521 + 5d48b0 NEW :2522 +
   5d4c10 NEW :2523 + 5d4dd0 NEW :2524 FULL gate=[] + 5d5510/5d56f0
   confirm :491/:492 gate=[]; 2x time_ms forward stamps per broadcast
   body are NOT spins -- no loopback in census shape). F s405 0x8f
   (leg HAND gate=[] interior to 85f6a0 standing row; codec 21dc70 NEW
   :2516 FULL541B + maker 22b820 NEW :2517 FULL450B + convert 6946a0 NEW
   :2518 FULL387B + copy-helper 17b450 NEW :2526 FULL70B-row + factory
   HAND gate=[] interior to 228c00). H s291 (1bd750/6e8bc0/1b2d10
   confirms gate=[]; 6e9350 + 1ad130 + 1ad1a0 GAP windows gate=[]
   PROGRESS-only, NO rows; 1ac9b0 pop NEW :2525 FULL82B gate=[] +
   1ac940 confirm :1044 gate=[]). Controls/pins reproduce s486
   (CTRL/PIN diff EMPTY). No P-I minted. */
/* session488 (threading screens of post-s487 peer sections; no struct change,
   comment block only): F s406 0x90 group (leg 85f9a4 HAND gate=[] interior
   to 85f6a0 standing row, jmp-exit @85f9b3; codec 21de90 GAP gate=[] bound-
   probe confirms standing innocuous row :1828, NO mint; callee 694830 NEW
   :2527 FULL74B gate=[] tail-jmp row + maker 22b9f0 NEW :2528 FULL145B
   gate=[] QUEUED-move + factory @228e5f HANDwin gate=[] interior to 228c00
   standing row). H s292 (sibling 1ad1a0 GAPwin96B gate=[] confirms standing
   :1035; holder 7418a0 FULL1099B gate=[] confirms :2341; block5e8 6e9350
   GAPwin gate=[] confirms s487). B 13:41 ctor-band (899650/5e6940 dispose
   by citation to s487 catches -- app/c_scene CONFIRMs stand; slot 84b0d0
   FULL6006B gate=[] confirms :100/:1091; 777700/1ace40/7a2a80 inside
   standing owned rows by citation). A 13:42 sibling burst (slot20
   7b3100 + dispatcher 790850 HANDhead windows gate=[] confirm standing
   FULL rows :645/:2314; slot0 twins 695e70 NEW :2529 FULL47B gate=[] +
   695f90 NEW :2530 FULL47B gate=[] + 695ea0 confirm :2426; seven GAP
   stubs owner=None gate=[] PROGRESS-only). Controls/pins reproduce s487
   site-for-site. No P-I minted. */
/* session489 (threading screens of post-s488 peer sections; no struct change,
   comment block only): D s799 tile handlers (setTileInventory 5a58e0 NEW
   :2531 FULL725B gate=[] + getTileInventory 5a5bc0 NEW :2532 FULL555B
   gate=[] -- Lua-call-rate shims, two single time_ns stamps each NOT spins,
   sole +0x2a0/+0x298 vslot calls indirect; music-tile/audio-relevance is
   D-lane). J 13:45 event growers (virtual_136 72b970 NEW :2533 FULL2892B
   gate=[] + virtual_144 72c4c0 NEW :2534 FULL3167B gate=[] + virtual_176
   72a290 NEW :2535 FULL2493B gate=[] -- six-site census sites 4/5/6; virtual_
   120/128 + slot952 + append36 confirms standing :2519/:2520/:2507/:2495;
   [this+0x10] falsifier + T8/world+0x4cb0 growers stay J/B-dynamic). A 13:45
   clear_keypad twin (slot20 code4 @7b463a HANDwin131B gate=[] + code5
   @7b46bd HANDwin128B gate=[] + executor idx0x11 @7b6c48 HANDwin128B gate=[]
   + idx0x12 @7b6dff HANDwin128B gate=[] + sync apply @85095d HANDwin489B
   gate=[] interior to standing FULL rows :645/:606/:1480/:447; clear stub
   37cff0 GAP gate=[] PROGRESS-only; clear/apply vt slot0 qwords concurred
   first-party). Controls/pins reproduce s488 site-for-site. No P-I minted. */
/* session490 (threading screens of post-s489 peer sections; no struct change,
   comment block only): F s407 S2C 0x91 create_popup (callee 694880 NEW :2536
   FULL74B gate=[] -- thin convert, alloc 0x10 + derived-vt overwrite + tail-jmp
   queue-push, sole E8 caller leg @85f9bf; leg @85f9b5 HANDwin17B gate=[] +
   factory case @228e9a HANDwin54B gate=[] interior to standing FULL rows
   :1767/:1760; codec 21de90 GAPhand gate=[] 0 calls, standing I:1828 by
   citation, NO re-mint). A 13:46 apply_settings entry head (caller drain
   @86964d HANDwin125B gate=[] div @86967b guarded + sync head @84f579
   HANDwin128B gate=[] + code8 arm @850b69 HANDwin386B gate=[6 ticket ops:
   LOCK@850c31 WAIT@850c67 UNLOCK@850c77 LOCK@850cbe SIG@850cd9 UNLOCK@850ce2]
   interior to standing :447 -- PAIRED ticket structure, A 'parenled lockwork'
   concurred first-party, NO P-I, semantics A-lane; callees 695dd0 NEW :2537
   FULL146B gate=[] + 6fe730 NEW :2538 FRAGMENT132B gate=[] row-scoped only
   [screen 'FULL-row' label is row-scoped -- A walked 524B body, interior
   modes NOT censused here]). B 13:47 ring-A pusher census (hp3116b0 confirm
   :1522 FULL685B gate=[] + seabed5842b0 confirm :1520 FULL1991B gate=[] +
   virt176_88ba90 confirm :1805 FULL19036B gate=[] (43 indirect calls --
   class-pending per CRT-wrapper precedent, gate=[] stands) + dots3945b0
   confirm :2319 FULL556B gate=[]; compctor3dff00 NEW :2539 FULL381B gate=[]
   -- B finding 3 concurrence: band-zero ctor stamp, NOT a ring-A pusher;
   ring-A/C STAY DIV per B incl R9==holder residual). C 13:48 hygiene +
   G sess517 / K s509 standing re-runs + E s345 CRT-window continuation
   disposed by class/citation. Controls/pins reproduce s489 site-for-site. No
   P-I minted. */
/* session491 (threading screens of post-s490 peer sections; comment block only,
   no struct change): A 13:49 head+0x20 serializer-key negative (serializer1
   2947f0 confirm :2453 FULL2270B gate=[] + serializer2 2950d0 confirm :2481
   FULL3291B gate=[] -- sole 8f7410 string call @295326, no lea [rdi+0x20] leg
   per A own census, concurred FULL-row; defaults 296ba0 confirm :1577
   FULL195B + copy 2969a0 confirm :1432 FULL505B + dtor 296c70 NEW :2541
   FULL67B gate=[] (free [rcx+0x20] then [rbx+0x10], null-gated x2);
   string helper 8f7410 NEW :2540 at true entry -- FRAGMENT row 44B, HAND-FULL
   133B span to ret @8f7494 gate=[] (F SYMBOLS-F:219 body walk; 112 E8 sites
   first-party)). H s293 ring/gadget/program (672270 confirm :318 FULL603B
   div @6722f0 + 6745e0 confirm :321 FULL651B div @674660 + 6d0460 confirm
   :317 FRAGMENT84B row-scoped + 1ad200 confirm :1332 FULL111B + dispatchers
   6fe940 confirm :893 FULL140B / 6fe730 confirm :2538 FRAGMENT132B row-scoped;
   gadget pair 685010 NEW :2542 FULL248B gate=[] ind=7 + 685110 NEW :2543
   FULL264B gate=[] ind=9 (GL-deref indirect class-pending); vsync apply
   6f2060 NEW :2544 FULL592B gate=[] intdivs=5 (STAY-DIV family, no mask
   position)). J 13:49 scriptops setter falsifier (sim 7a2a80 confirm :612
   FULL953B + 726f30 confirm :2519 FULL570B + 5d2c40 confirm :2482 FULL1424B
   + 5d3b40 confirm :2513 FULL231B; sibling ctor 831e60 NEW :2545 FULL602B
   gate=[] ([rcx+0x10]=r8 @831e8a concur J pattern); broadcast 5d3610 NEW
   :2546 at true entry -- FRAGMENT row 39B, HAND-FULL 156B span to ret
   @5d36ab gate=[] div @5d365d (B/J walked body); slot heads 726f00 GAP
   HEAD64 gate=[] + 726e14/726e8a HANDwin32 interior gate=[] -- conditional
   mask disposition stands J/human's, no THREADING position). D s800
   streaming (aa310 confirm :1485 FULL4807B gate=[] ind=63 OpenAL-IAT class +
   ab5e0 confirm :2211 FULL1133B gate=[] + 2895e0 confirm :229 FULL455B +
   a9c40 HAND-FULL 865B span to ret @1a9fa0 gate=[] div @1a9d17 (poolB
   read/erase-only per D session800 -- logical body, 18B stub row); PAIRED
   ticket turns re-confirmed: ac4f0 confirm :367 FULL430B gate=[paired x6] +
   abbd0 confirm :935 FULL934B gate=[paired x6] + ac120 confirm :1484 FULL469B
   gate=[paired x6] -- standing structures, NO new P-I). B 13:47 remainder
   (hp3116b0 confirm :1522 FULL685B gate=[] one pass; 3fc930/402630/34cd50/
   44fae0 disposed by citation -- census-evidence bodies, no handed span).
   C 13:50 hygiene + E s345 CRT-window + G sess517 / K s509 standing re-runs
   disposed by class/citation. Controls/pins reproduce s490 site-for-site.
   No P-I minted. */
/* session492 (threading screens of post-s491 peer sections; comment block only,
   no struct change): A 13:54 ring producer + A 13:57 override +0x40/+0x41
   (drain 869530 confirm :2293 FULL3367B gate=[] + dispatch 84d380 confirm
   :2448 FULL2986B gate=[paired x6] + slot15 84f230 confirm :2288 FULL798B
   gate=[paired x6] incl inline ce130 push div @84f404 + slot9 84e6f0 confirm
   :2274 HEADROW61B gate=[] (LOGICAL-UNION stands); NEW 84e670 :2547 FULL117B
   gate=[] ind=2 + 84ea00 :2548 FULL191B gate=[] ind=3 + detach 851860 :2549
   FULL1293B gate=[paired x6 @851c38/d19, detach legs ALL outside brackets];
   enqueue wind 6949b0 confirm :2486 FULL75B gate=[] + NEW 694960 :2550
   FULL75B gate=[] + serializer_b 7425a0 confirm :2433 FULL28755B
   gate=[paired x6 @74837a/494] + sync owner 852eb0 confirm :156 FULL12131B
   gate=[] (A gates @8534da/f6 interior by citation); NEW world-clock 2b9070
   :2551 FULL400B gate=[] + NEW ui-write 79c4a0 :2552 FULL3655B gate=[] +
   NEW ui-read 79bae0 :2553 FULL314B gate=[]; stubs 376180/376580 GAP 6B
   HANDtin gate=[] PROGRESS-only; weather-tail 2c3910 FRAGMENT59B row-scoped
   gate=[] only). B 13:53 r9prov+hp6568 (741cf0 confirm :38 FULL2209B gate=[]
   + 7a2e40 confirm :2413 FULL39405B gate=[] + 5e6940 confirm :2220 FULL3321B
   gate=[] + 7418a0 confirm :2341 FULL1099B gate=[] + 3116b0 confirm :1522 +
   5842b0 confirm :1520 + 8b9aa0 confirm :2276; NEW subobj 545b10 :2554
   FULL220B gate=[] -- B-vs-J birth CONTRADICTION flagged first-party, NO
   mask position + NEW homonym 5ef420 :2555 FULL1860B gate=[]). F s408 0x92
   + s409 0x93 (maker 230600 confirm :598 FULL233B gate=[] + mkfact 8f9560
   confirm :1963 FULL95B gate=[] + applier 77aaf0 confirm :1962 HAND-FULL372B
   gate=[] + lookup 4aca40 confirm :1964 HAND-FULL208B gate=[]; NEW applier
   780f50 :2556 FULL1249B gate=[] + NEW mkfact 8f95c0 :2557 FULL96B gate=[];
   legs 8652b7/865330 HANDwin gate=[] interior to dispatcher :1767; codecs
   2257f0 GAP HAND-FULL542B gate=[] PROGRESS-only + 225a10 confirm :1833
   HANDwin gate=[]; stubs 22af64/22af7c HANDtin gate=[]). H s294/s295
   (ring318 673080 confirm :1027 FULL538B gate=[] + prepass 6d3860 confirm :986
   FULL4775B gate=[] intdivs=28 site-for-site vs H table; NEW ring pushes
   673b30 :2558 FULL514B + 673d40 :2559 FULL514B + 673f50 :2560 FULL518B +
   674160 :2561 FULL514B + 6763c0 :2562 FULL258B gate=[] intdivs=0 + 671b40
   :2563 FULL639B + 674370 :2564 FULL622B + 674870 :2565 FULL621B -- all
   gate=[] 1-div STAY-DIV except 6763c0, no mask position). J 13:58 (sim
   7a2a80 confirm :612 FULL953B gate=[] + slot952 7339e4 HANDwin32 gate=[]).
   D s801/s802 (refill aa310 confirm :1485 FULL4807B gate=[] + exe slot pins
   28a9a0/28ab50/28a610 confirms :859/:860/:858 gate=[paired x6] each;
   OpenAL64.dll bodies dispositioned out-of-scope, NOT censused here).
   B 57da40/84b0d0-factory-heads + E s346/s347 CRT-window + C/G/K standing
   re-runs disposed by class/citation. Controls/pins reproduce s491
   site-for-site. No P-I minted. */
/* session492 mid-session addenda (sections landed 13:56-14:05 during this
   session, head-read first-hand at close): F s410 S2C 0x94 (maker 2307e0
   confirm :600 FULL145B gate=[] + applier 6af960 confirm :310 FULL269B
   gate=[] div @6afa42 + leg @8659fa HANDwin26B gate=[] interior dispatcher
   + codec 21de90 GAP HANDwin64 gate=[] standing :1828 by citation; NEW
   mkfact 8f9620 :2566 FULL80B gate=[] ind=1). B 14:05 dispatch census
   (790850 confirm :2314 FULL15644B gate=[] intdivs=19 ind=19 -- event-rate
   dispatch, B cost table concurred window-scoped, STAY DIV). J 14:01
   hp-birth CORRECTION (545b10 does NOT birth world+0x6568 -- J 13:58 and
   B 13:53 landings both wrong, threading takes NO birth position; NEW
   ladder ctor 1a2850 :2567 FULL494B gate=[] E8=0). C 13:59 + G sess522 +
   K s514 standing re-runs disposed by citation. */

/* session493 (2026-12-10 14:04 UTC / threading): +0x3f enqueue + legit bodies
   screened gate=[] (comments only, no struct change). Enqueue-weather maker
   @0x140694910: 75B TRUE .pdata row ..69495b, alloc 0x10 @694920, vt restamp
   @694939 (vt 0x140ba96b8 slot0 0x140695540), payload byte @+8, tail-jmp enqueue
   0x140236ed0 -- sync ticket-free on dispatcher thread; sole E8 caller leg
   @86370e. Maker-95 @0x14022bb40 / mkfact-95 @0x1408f9a60 pair: alloc 0x18,
   stamp 0x95, vt 0x140b82028 (slot0 0x14021de90 shared 38-home GAP codec);
   maker QUEUED-move (no slot0 call), mkfact SERIALIZED-immediately (slot0
   *(r8) ind leg class-pending). H s296 bodies: packet @6a4080 (6742B, 12 divs
   STAY DIV), tile @6a5ae0 (1299B logical over 2 rows, 4 divs STAY DIV),
   overlay @6a9930 (1803B, 11 divs + 2x time_ns stamps), tilectx @6df570
   (8580B, 0 divs), ring558 @675a50 (354B, 1 div), aabb @6d10f0 (379B, 0 divs),
   contour @1b9f20 (57B EH dtor) -- all ticket-free on caller threads.
   Serializer_b @7425a0 paired ticket reproduced site-for-site (standing
   :2433; +0x3f gates @748e4a/edc run ticket-free outside both brackets). */

/* session494 (2026-12-10) threading/concurrency screens -- comment block
   only, no struct change. Bounded new-section-only peer-tail scan +
   controls/pins reproduction at the 12:50:44/12:51:10 generation hold.
   (i) B slot107 first-pricing census: fish 145a690 FULL1748B gate=[],
   pump 3ff670 logical-FULL1000B gate=[], heater 3f01f0 FULL961B gate=[],
   gyro 3b4410 logical-FULL1689B gate=[], scope 45e340 GAP18B gate=[] --
   all slot107 virtuals, direct-E8 census (indirect vcall legs class-
   pending); B owns cost/STAY-DIV semantics, threading concurs zero-hold.
   (ii) F s412 S2C-0x96: codec 225ae0 GAP64B gate=[], mkfact 8f9670
   FULL96B gate=[], leg 86538c HANDwin gate=[], helpers confirm
   (5571b0 GAP-window gate=[] / 17b870 :827 / 1889c0 head-row).
   (iii) A 14:05 bulk-packet wx88: leg 863fae HANDwin gate=[] (33 thunk/
   accessor stores + notify), singleton thunks confirm, notify 8cf800
   logical253B gate=[], makers 22f470/237370 confirms.
   (iv) H s297 confirms: 1b96a0 font FULL2169B gate=[], 6a4080 :2572,
   6df570 :2575 -- all gate=[] whole-row.
   (v) J 14:07 ring births: 5e6940 :2220 + 8f0350 resize624 FULL21B
   gate=[] confirms; 8b9aa0/545b10/1a2850 by citation (standing rows).
   D s804 exe legs by citation (standing rows :1141/:935/:858/:860,
   paired ticket at 28a610 reproduced by citation only, no re-census);
   dll bodies 0x180... are NOT this exe (no exe census owed/possible;
   D session805 rows 0x180047560/7660/5aa50 at SYMBOLS-D:1056-1058 are
   outside-.text validator rejections this session -- D/human's to fix
   by appended correction (e.g. data/label class or PROGRESS-only)). */

/* session496 (threading): F s414 0x98 + H s298 mode-2 bundle thread shapes.
   No struct change; offsets reused from standing layouts. Notes only:
   - 0x140729a80 host_set_vehicle_team_broadcast_thread: local vehicle scan ring
     @r10 {[r10+0x30] buf, [r10+0x38] cap, [r10+0x3c] head, [r10+0x40] count} +
     peer fan-out ring @[r15+0x1c0] {buf+0x1c0, cap+0x1c8, head+0x1cc, count+0x1d0};
     local apply [elem+0x160]=team (hit-only), per-peer queue ring [peer+0x108].
   - 0x1406fee10 copy_key_table_bindings_thread: 135 x 0x58-stride entries,
     entry = {str16@-0x20, str16@-0x08, dwords -0x18..+0x2c (14), bytes +0x30..+0x33 (4)}.
   - 0x1406f5460 ui_settings_controls_rows_refresh_thread: settings values
     [rdx+0x7c]=slider0 (x100 to widget, cached raw), [rdx+0x80]=slider1 raw;
     checkbox bits [rbx+0x50]&1 / bit1, byte [rbx+0x78], segmented [rbx+0x120].
   - 0x1401b27c0 mm_resource_target_mipmapped_factory_thread: obj 0x58,
     [+0x48]=0, [+0x4c]=8 (mips), [+0x50]=stack5 flag; vt 0x140b079a0.
   - 0x14066e2f0 render_target_subview_bind_and_viewport_thread: target
     {[+0x28] fbo, [+0x2c] w, [+0x30] h}; logical 168B 3-frag chain. */

/* session497 (threading): B 14:12 subpass depth-1 + A 14:15 +0x35 census
   thread shapes. No struct change; offsets reused from standing layouts.
   Notes only:
   - 0x1406ae440 render_subpass_tile_height_draw_thread: logical 1225B
     3-row chain (6ae440..6ae64b + ..6ae820 + ..6ae909), sqdist>1.0 gate
     inside row2; callees place/inverse-place + 1bba60 draws.
   - 0x1406b0740 render_subpass_matrix_place_thread: ctx+0x4f8 offset-mode
     byte (same field subpass head tests); 1e7ac0 clamp leg on ==0 mode.
   - 0x1406b0b10 render_subpass_matrix_place_inverse_thread: 1779c0
     float_mat4x4_inverse leaf (1569B, 1/det @177d2e, no singular guard).
   - 0x140692300 mesh_draw_attrib_uniforms_thread: head-row 400B claim,
     chain continues ..69265c (row2 probe PROGRESS-only).
   - 0x140420410/0x14044bef0 slot107_height_apply_like_thread: +0x35&&+0x4a
     conjunctive latch gates (A ADDENDUM162); owner FULL-row ticket-free.
   - 0x14079d5b0 ui_settings_toggle_engine_overheating_thread: 51B
     flip+republish tail-jmp, same shape as third_person toggles. */
   (s497 mid-session addendum: F s415 0x99 -- codec 21fde0 GAP107B
    HAND-FULL gate=[] PROGRESS-only; leg 8654ee HANDwin gate=[]; maker
    230940 :467 confirm gate=[] div @2309c6 recorded-only; mkfact
    8f9790 E:546 confirm gate=[] ind=1; lookup 4be110 HAND-FULL gate=[]
    div @4be12d recorded-only confirms :455 window; clear 4aa960 :468
    confirm gate=[].) */
/* session498 (threading screens for H s299 + A 14:18; no struct change --
   comment block only): H s299 twin-6fe730 LOGICAL524B (3-row chain
   6fe730..6fe7b4 + ..6fe90e + ..6fe93c) gate=[] intdivs=4 confirms :2538
   FRAGMENT157B row-scoped claim superseded to logical extent (mint declined;
   mode2 ring-div sites @6fe7d8/@80f/@884/@8ae shape-recorded only, NO mask
   position); rows-6eec20 NEW :2601 gate=[] div @6eec50 recorded-only;
   slot10-1af7d0 NEW :2602 gate=[] (GLEW ind class); slot8-1af6a0 NEW :2603
   gate=[] ind=6 (corrects :1469 slot8-gen gloss PROGRESS-side); slot20
   -1af800 NEW :2604 gate=[] ind=3; gen-1af3f0 confirm :1469 gate=[];
   grower-8e1290 by citation :605/:2121. A 14:18 +0x0a census: gate windows
   inside standing FULL rows (7aec00 :620 / 7b3100 :645 / 86d6d0 :2406 /
   86d740 :2488 / 2969a0 :1432 / 5b0960 :2404 / 5afa60 :2452) disposed by
   citation, zero new rows; republish owner 79d9f0..79dd8b no-I-row interior
   window only. */
/* session498b mid-session addendum (B 14:18 slot107-remaining x11 + F s416
   0x9b group + J 14:17 clear family + D s807 0x1d windows; comment only):
   B1418 eleven gate=[] intdivs=0 except friction-3b26e0 intdivs=2
   @3b2a55/@3b2b14 STAY-DIV recorded-only -> NEW :2605-:2615; F416 codec
   226120 GAP111B confirm :2280 gate=[] + leg9b HAND337B gate=[] +
   inline HANDwin gate=[] intdivs=3 recorded-only + lookup 547050 confirm
   CTRL-NEG body gate=[] + spawn-30d1e0 NEW :2616 gate=[] div @30d249
   recorded-only + mkfact-8f9950 NEW :2617 gate=[] ind=1 + setter
   53c8b0 GAP5B HAND gate=[] + stub HANDwin gate=[]; J1417 clear family
   NEW :2618-:2622 gate=[] (fill-6a2380 NEW :2623 gate=[] intdivs=10 incl
   carriers recorded-only); D807 sizefn GAP5B gate=[] + arm HANDwin
   gate=[] + callee-77ba30 NEW :2624 gate=[] intdivs=2 recorded-only
   (OpenAL leg NOT claimed). */
/* session498c second addendum (B 14:21 indicator+rope_hook + A 14:27 +0x39
   census; comment only): indicator-3e8720 NEW :2625 HEADROW284B gate=[] +
   HAND REA-2848B gate=[] intdivs=1 [idiv @3e8ed9 recorded-only] (claim =
   HAND span matching B priced extent, .pdata frag head-only); rope_hook
   -3b8850 NEW :2626 FULL1423B gate=[]; A164 +0x39 owners by citation
   (6980e0 standing + toggle-79d8f0 :2491 + 79bc20 mirror GAP-head owner
   probe [79bc20..79bc26) + frag [79c343..79c496) interior windows only). */
/* session498d third addendum (F s417 0x9c group; comment only): codec
   21de90 GAP56B HAND-FULL gate=[] corroborates shared-body row (no I row,
   shared-38 class); leg9c HAND263B gate=[] + helpers GAP HAND-FULL
   175500/175510/178880 gate=[] + inline9c HANDwin gate=[] intdivs=2
   recorded-only + lookup confirm CTRL-NEG + mkfact-8f99b0 NEW :2627
   gate=[] ind=1. */
/* session498e fourth addendum (H s300 single-target vt chain; comment
   only): slot0-shared-1ae7b0 NEW :2628 gate=[] + slot0-multi-1af390 NEW
   :2629 gate=[] (0x60 delta, do NOT merge) + slot8-1ae530 NEW :2630
   gate=[] (row overlaps JT table, boundary delta recorded) + slot10
   -1ae680 NEW :2631 gate=[] + slot20-frag1-1ae700 confirm :1741 gate=[]
   (frag2 = slot0 dtor body, chained by contiguity only) + factory
   -1b2630 NEW :2632 gate=[] (CONFLICTS:400 history stands). */
/* session499 (D s808 quintet + callees; comment only, no struct change):
   apply1d-77ba30 FULL264B gate=[] intdivs=2 [div @77ba65/@77bad1
   recorded-only] CONFIRMS :2624 one-pass (no new row); NEW :2633
   producer1b-77b430 FULL858B gate=[] intdivs=2 recorded-only +
   :2634 apply1c-77b790 LOGICAL660B 3-row chain gate=[] intdivs=2
   recorded-only + :2635 apply1f-77bb40 FULL344B gate=[] intdivs=2
   recorded-only + :2636 apply1e-77bca0 FULL222B gate=[] intdivs=2
   recorded-only (all four sync on dispatcher thread, zero ticket;
   D owns ring/field semantics incl. no-AL conclusion, threading
   concurs ticket-free shapes only, NO mask position); lookup-4aca40
   LOGICAL209B confirm standing row gate=[]; octree-8e15a0 LOGICAL300B
   confirm standing row gate=[]; enqueue-236ed0 FULL289B paired ticket
   CONFIRMS standing push rows (correct bracket shape, push leg runs
   unlocked -- ticket recorded, PROGRESS-only); peek-8af670 GAP 24B
   head-probe confirms :140 head shape only (mint declined). */
/* session499c third addendum (F s418 0x9d group; comment only): leg9d
   HAND237B gate=[] interior dispatcher (PROGRESS-only); codec-225c90
   GAP HAND426B gate=[] shared-2 body (PROGRESS-only, CONFLICTS:581
   history stands); lookup-546e20 FULL549B gate=[] intdivs=6
   recorded-only CONFIRMS standing rows; spawn-30d090 NEW :2637
   FULL330B gate=[] div @30d0de recorded-only (G:1441 peer row noted);
   vecadd-176200 GAP49B HAND gate=[] PROGRESS-only (E:1284 row stands);
   mkfact-8f97f0 FULL108B gate=[] ind=1 CONFIRMS :2283; hostmaker
   -2309f0 FULL290B gate=[] div @230af4 recorded-only CONFIRMS :487;
   inline9d HANDwin gate=[] intdivs=2 recorded-only (owner row NOT
   censused). */
/* session499d fourth addendum (H s301 multiple/multisample vt slots;
   comment only): multi-slot0-1af010 NEW :2638 gate=[] + slot8-1aec00
   NEW :2639 gate=[] div @1aec55 recorded-only (JT tail bytes in row,
   boundary delta recorded) + slot10-1aedd0 NEW :2640 gate=[] div
   @1aee01 recorded-only + slot20-1aeef0 NEW :2641 HEADROW176B gate=[]
   (row abuts @1aefa0 sibling, interior beyond row end NOT claimed) +
   multisample-slot8-1af2a0 NEW :2642 gate=[] (class correction per H,
   supersedes H:305 wrong-class name) + slot10-1af340 NEW :2643 gate=[]
   (no counter-block shape per H). B 14:31 290020 re-price disposed by
   citation to standing :1212 (same body J walked 14:26, NOT
   re-censused). */
/* session499e fifth addendum (D s809 pool dtor table; comment only):
   dtorA-D bc330/bc360/bc3a0/bc3e0 CONFIRM :2258-:2261 gate=[] (47-54B
   table-driven, field-call shapes concur); NEW :2644 holderA-ad270
   FULL87B gate=[] + :2645 holderB-d91d0 FULL118B gate=[] + :2646
   holderC-d8cf0 FULL128B gate=[] (all teardown-thread, zero ticket;
   D owns free shapes incl. #30/#43 helper pin); fieldD-eca40 confirm
   :542/:1588 gate=[] + tail-d9470 confirm :769 gate=[] (shared tail
   alDeleteBuffers leg is D-recorded, threading concurs ticket facts
   only) + ctorC/D confirm :2256/:2257 gate=[]. */
/* session500 (A 14:29 ringprod + E s352; comment only):
   menu-v120-8409d0 NEW :2647 LOGICAL375B gate=[] div @840b2b recorded-only
   (2-row frag union, 0x1e push in row2); slot15-84f230/detach-851860/drain-
   869530/fwd-84e670/fwd-84ea00 CONFIRMS standing :2288/:2549/:2293/:2547/:2548
   gate-shaped as rowed (slot15+detach paired tickets reproduced site-for-
   site); fwd-84e6f0 LOGICAL547B confirm :2274 gate=[]; grow-8e7fa0 HEADROW21B
   confirm :1758 gate=[] (head-window only). E352: clear-1f68e0 NEW :2648
   FULL660B gate=[] divs x6 recorded-only + elemset-1f7b30 NEW :2649 FULL89B
   gate=[] + elemdtor-1addb0 NEW :2650 FULL39B gate=[] + volcanoX-55ff50
   NEW :2651 FULL740B gate=[] + hmapset-55fe30 NEW :2652 FULL253B gate=[] +
   ashsetup-693520 NEW :2653 FULL794B gate=[] + init-1f7a20 NEW :2654 FULL263B
   gate=[] (TLS once-lock class, no game ticket); thunk-95e88c probe + shim-
   9b6ac0 FULL27B gate=[] PROGRESS-only (CRT class, no rows). No struct change. */
/* session500b second addendum (J 14:30 mgr-ring family; comment only):
   tier confirms :360/:1011/:425/:232/:2425/:1843(head-row)/:2339 gate=[]
   (confirm-form; 28b5c0 intdivs x3 + 28b2e0 div @28b559 recorded-only);
   NEW :2655 stop_all-28b1a0 FULL97B gate=[] + :2656 holder-assign-8ec420
   FULL176B gate=[] (8ec420 CONFLICTS:1962 D-vs-F-vs-H stands) + :2657
   hashclear-8ec4d0 FULL132B gate=[] div @8ec4f7 recorded-only + :2658
   slot16clear-8d1ea0 FULL130B gate=[] div @8d1ec7 recorded-only + :2659
   strcopy-28a570 FULL105B gate=[] (all sister-thread, zero ticket; J/B/D/E
   own mgr/div semantics, threading NO mask position). C 14:30 hygiene by
   citation. No struct change. */

/* session501 (threading) -- E s353 / J 14:33 / F s419 / H s302 screens.
   Comment block only, no struct change. Ticket facts recorded threading-side:
   - E353 wrappers 2a5750/2a5870/2a5990/2a6080 (287B twins, gate=[]) + ctor
     29ead0 confirm standing :1276 -- 6 real calls each (95ca68 alloc /
     17ca10+9a1120 str16 copy / ctor / 8e2260 grow / 9b6ac0 free); the 7th
     raw-E8 hit per wrapper is the disp32 phantom of the 9b6ac0 call's own
     rel32 field (E s353 finding 1) -- capstone decode resolves it, concurred.
   - J1433 gap @625360: owner_of == (0x140625360..0x140625742) TRUE .pdata
     row (994B) but NO afl entry (J declines to symbol -- gap dispatch class,
     E8 callers of entry = 0). Window census 625360..62555b (507B/128 insns)
     gate=[] divs @6253d1/[rcx+8] + @625524, ind=4 -- PROGRESS-only per
     no-row discipline, interior beyond window NOT claimed. The row existing
     does NOT make it mintable: minting would add a miss-line distinct addr
     (J PROGRESS) and the entry is reached by fallthrough/vtable/gap dispatch.
   - F419 codec 225e40: owner=None (NO-.pdata GAP, prev row ..2257e2 /
     next BEGIN 228c00 per F s419) -- HAND-FULL window 225e40..22611e (734B/
     212 insns) gate=[] E8=0 ind=0, rets=[2260ff] (capstone linear-sweep
     stops at first ret; F objdump reads rets @2260ff/read-arm +
     @22611e/write-arm -- window claim is ticket facts only, body semantics
     stay F's). Sibling head 226120 outside window, NOT claimed as interior.
   - H302 texmulti 1ae810: census E8distinct includes 0x12914ebf4x1 -- JT-table
     bytes @1aebd4 mis-decoded as code (H s302 recorded artifact; bogus target
     < image base, NOT a call) -- never quoted as a call site. GL/IAT indirect
     legs (ind=23) are class-pending, not game negatives (CRT-wrapper precedent).
*/

/* session502 (threading) -- A 14:31 / B 14:33 / J 14:35 / F s420 screens.
   Comment block only, no struct change. Ticket facts recorded threading-side:
   - A1431 menu forwards: slot9 840800 TRUE .pdata (66B, gate=[], ind=1
     indirect *[r10+0xa0] @840835 -- class-pending, NEW :2670). slot8
     840880 + slot10 840850 owner=None (NO .pdata, prev row ends 840842 /
     next BEGIN 8408d0 per A) -- HAND windows 40B each gate=[] ind=1
     (tail-jmp *[rax+0x98] / *[rax+0xb8]) PROGRESS-only, no row minted.
   - J1435 dispatch 290f90 owner=None (NO .pdata row; J 67B afl-exact) --
     HAND window 67B/23 insns gate=[] E8=0 ind=0 PROGRESS-only per fragment
     discipline (J's presence_query_dispatch_mode4_or_mark line stands;
     threading mints nothing at a no-owner address).
   - F420 codec 21fde0 owner=None (NO-.pdata GAP shared-15-home per F s420)
     -- HAND-FULL window 21fde0..21fe4a (107B/34 insns) gate=[] E8=0 ind=0,
     rets=[21fe36, 21fe4a]; sibling head 21fe50 outside window, NOT claimed.
   - F420 applier 775f00 head-frag row (..775f28) but F-walked body runs to
     ret @77602a: HAND-FULL window 299B gate=[] intdivs=1 [div edi
     @775f65] PROGRESS-only (head-row-only census would undercount the div,
     8409d0-class precedent). Leg 8659de interior window gate=[] PROGRESS-only.
   - B1433/J1435 presence confirms: 290e40 div @290eb8 sole-guard shape +
     290c10 divs @290c94/@290d5d (STAY DIV, B/J/human's) -- gate=[] whole-row
     throughout; r8 contract settlement is J-side semantics, threading
     records only zero-hold. No P-I minted (all divs stay B/J/human's).
*/

/* session503 (threading) -- A 14:37 / E s354 / H s303 / J 14:38 screens.
   Comment block only, no struct change. Ticket facts recorded threading-side:
   - A1437 menu slot6 83e3c0 head .pdata row is 24B (7 insns, rets=[]) --
     the 92B REA/afl body continues past the row end; gate=[] is HEADROW-only
     here, interior (div @83e3eb etc.) NOT claimed gate-free (86d740
     headrow-capped precedent). Standing :2273 name stands; mint declined.
   - H303 marker 69ef90 head .pdata row 496B (92 insns, rets=[]) of the
     982B 3-frag chain to 69f3a6: NEW :2676 gate=[] head-row-scoped; chain
     interior NOT claimed. Same class as 692300 frag2 (standing :2596
     HEADROW confirm -- frag2 builder fragment NOT merged, NOT censused).
   - E354 ctor twins 2a1570/2a05e0: FULL rows 2335B/2332B, both gate=[],
     12 intdivs each (ring-push slot math, identical E8distinct=9 shape) --
     2a1570 NEW :2675 minted; 2a05e0 endorsed-inside only (E owns variant
     semantics; CONFLICTS prose mention :2219, no row minted -- minting a
     second twin would add a pool row with zero ticket delta).
   - A1437 drain 8d2080 standing :1614: FULL147B gate=[] intdiv=1
     [div [rbx+8] @8d20ba cap-divide] ind=1 (slot+0xb0 indirect dispatch,
     class-pending). Div shape recorded only; masking stays A/human's.
*/

/* session504 (threading) -- A 14:39 / B 14:42 / D s812 / E s356 / F s421 / J 14:40 screens.
   Comment block only, no struct change. Ticket facts recorded threading-side:
   - A1439 gate helpers 86fd20/889e60: NO-.pdata head-probes only (32B
     windows, gate=[] intdivs=0 E8=0; owner=None, next_begin = the slot5
     bodies 86fd90/889ee0). Head shape only -- byte-fold bodies NOT censused
     whole (112B/126B per A ev_ff785449/ev_c82dec31); no row minted (no-row
     discipline; helpers are internal callees with 0 qword/vt presence).
   - B1442 sole caller 2b63a0: head-window probe capped at the 131B REA
     entry inside the 831B owner row [2b63a0..2b6423]--131B window is the
     full REA body per B ev_1ec2bbe6 (28 insns incl. ret @2b6422,
     gate=[] E8={2911f0x1, 2a77b0x1}). Window probe PROGRESS-only; owner
     row interior beyond 131B NOT claimed (no I row at 2b63a0).
   - D812 voicering aa310: standing :1485 census is CAPPED at 4000B of the
     4807B row this session (1066-insn linear sweep; gate=[] intdivs=55
     incl. [r11+0x20] @aa7e6 / [r8+0x20] @aa842 / r8d @aa87f + [r8+8]
     @aaa0a/@aacf3 -- D s812 sites concurred by address; shape recorded
     only, NO #DE/mask position). Tail 807B beyond cap NOT claimed here;
     standing :1485 LOGICAL-FULL intdivs=55 already prices the whole row.
   - E356 oilbuild 311960: HEADROW 101B only (NEW :2679-row); the 696B
     continuation @3119c5 (divl [r15+0x1f8] + named-field pushes per E s356)
     is interior NOT claimed gate-free. Head-row-capped precedent
     (83e3c0 s503 / 692300 s497 family).
   - F421 leg 8636cf: WINDOW24B interior probe inside dispatcher row
     [85f6a0..8685cc] (4 insns, gate=[] E8={89dbf0x1, 8cc100x1} -- the two
     field-clear legs; exit jmp @8636e7 to tail 85f978 per F s421). Interior
     window PROGRESS-only (F leg label stands; fragmented-row discipline).
   - F421 thunk 8cc100: GAP head-probe 8B (mov rdx,rcx; jmp 8ea440) --
     confirms standing :512 shape site-for-site; NO row minted here (the
     :512 window-bound census stands; E8=2 owners per F s421 concurred).
*/

/* session505 (threading) -- A 14:43 / B 14:42-second / D s813 / E s357 /
   F s422 / H s304 / J 14:43 screens. Comment block only, no struct change.
   Ticket facts recorded threading-side:
   - B1442b giant 88ba90: standing :1805 row [88ba90..8904ec) 19036B -- giant
     interior NOT re-censused this session (out-of-lane depth per B); B's
     cef-store window @88f9df/e6 cited only, no gate claim made here.
   - F422 codec 21e760: GAP head-probe 51B F-walked span (owner=None,
     next_begin 21f920; gate=[] E8=0 rets=[] -- tail-jmp to blob 21ad20 by
     construction, E8=0 by shape). No row minted (no-row class; F _f row
     + A serialize row stand). Resolver 547050 FULL-row gate=[] confirmed
     via CTRL-NEG this session (SYMBOLS-F:147 stands).
   - F422 inline 740f81: WINDOW160B inside owner [73c080..741894] (gate=[]
     intdivs=1 [div r8d @74100f ring-push -- F shape concurred, recorded
     only] E8={8e2260x1, 95ca68x1}). Window probe PROGRESS-only; owner
     interior beyond window NOT claimed (no I row at 73c080).
   - F422 factory 22911c: WINDOW59B inside factory owner [228c00..22b6d4]
     (gate=[] intdivs=0 E8={95ca68x1}). Window probe PROGRESS-only;
     factory queued-tail junction interior NOT claimed here (standing
     :1760 factory row owns whole-row claim).
   - H304 legend 69d390: CHAIN span 1210B (head 602B + frag 602B + tail 6B);
     NEW :2685-row claims gate=[] over the full logical span (271 insns,
     both rets) -- head-row-only census would undercount by construction.
   - H304 holderpkt 6a4080: standing :2572 FULL6742B row re-censused
     site-for-site (1577 insns, gate=[] intdivs=12 fdivs=16); CONFIRM row
     appended this session as :2689 -- evidence extension, name unchanged.
*/

/* session506 (threading) -- E s358 / D s814 / J 14:46 / C 14:47+14:49 /
   G sess542 screens. Comment block only, no struct change.
   Ticket facts recorded threading-side:
   - E358 ring128/140/d0/40 factories: four TRUE .pdata rows (417B/532B/
     494B/109B), gate=[] whole-row throughout (:2690-:2693). Intdiv slot
     math recorded only (2/2/2/0) -- STAY DIV, no mask position.
   - D814 pitch/ratio/emitter cluster: standing rows confirmed one-pass
     (bdd0 paired ticket site-for-site :230/:359; 290020 gate=[] FULL3056B
     :1212; 290c10 gate=[] FULL555B :677/:2119; 290e40 gate=[] FULL332B
     :678/:1512/:2120; d410 HEADROW 41B only -- interior NOT claimed).
     Float-div dispositions are D's (#354 documentation); threading
     records zero-hold facts only, incl. the bdd0 AL_PITCH-unclamped
     write sitting OUTSIDE both ticket holds (release-before-work).
   - J1446 peer-ring: ctor/base-zero/selfpeer/serialize/dtor/clear
     standing rows confirmed one-pass (23f780 :1087, 23f880 :1088,
     23f6b0 :1906, 23cc80 :1851, 8df350 :1695/:744, 8d3f20 :743);
     23ff80 :739 gate=[] FULL571B confirmed. Serialize carries one
     unpaired INIT pair (95e8a0/95ebec) -- construction-class, no hold.
     Mask-eligibility instance-scoping is J/B/human surface; threading
     takes NO mask position (div shapes recorded only).
*/
/* session507: F s424 0xa3 windows -- head-frag/GAP window scopes recorded (codec 226190
 * GAP383B HAND-FULL window, calc 288f30 GAP12B HAND-FULL window, leg 865aff WINDOW148B
 * inside dispatcher 85f6a0, stub 22b0b4 WINDOW24B inside factory owner 228c00);
 * producer FULL rows 8f9ab0/230d30 + flush 28c490 FULL20B row-scoped;
 * chan-create 28b2e0/chan-init 288fc0 standing confirms mint-declined. Comment only,
 * no struct change. */
/* session508: E s359 interactable windows -- TRUE-.pdata FULL rows 314930/314b20/
 * 314be0/314cd0/314db0/314e60/315360 row-scoped gate=[] (NEW :2697-:2703);
 * leaves 314e10..314e60 GAP80B window + frag 55f3a8 WINDOW142B + bufctor
 * 3126e0 FULL107B probe + logbuf 3129f0 WINDOW157B PROGRESS-only;
 * B 14:55 ctor confirms 5e6940/7418a0/7a2a80/84b0d0 mint-declined + drainwin
 * 743500 WINDOW240B inside serializer_b 7425a0. Comment only, no struct change. */
/* session509: E s360 handed pair -- TRUE-.pdata rows 3126e0 FULL107B + 3129f0
 * HEADROW31B (logical 157B window PROGRESS-scope) NEW :2704/:2705 gate=[];
 * 312750 FULL661B confirm standing :968/:2078 mint-declined. Comment only,
 * no struct change. */
/* session510: F s425 0xa4 group -- leg 865b93 WINDOW248B inside dispatcher 85f6a0
 * + codec 226310 GAP HAND233B PROGRESS-only (E:1081/F:1133 stand); helpers
 * 175510/175500/175b50 GAP-head probes owner=None; confirms 308d30 :1636 /
 * 8cdf80 :1633 / 8ce210 :1634 / 3050c0 :1635 mint-declined; maker 8f9b20
 * FULL95B NEW :2706 gate=[] ind=1; A 14:56 pause group -- mode4callee
 * 264af0 FULL318B NEW :2707 gate=[] ind=2; slot0 7a2480 FULL57B NEW :2708
 * gate=[]; hover 1e5190 FULL221B NEW :2709 gate=[] ind=2; slot30stub
 * 6055a0 owner=None probe; applytail WINDOW526B gate=[] interior-scope;
 * handed-bonus pushhelper 1a7980 FULL410B NEW :2710 gate=[] fdivs=3.
 * Comment only, no struct change. */
/* session511: F s426 0xa5 group -- leg 865c8b WINDOW68B inside dispatcher
 * 85f6a0 (bool-change-gated enable/disable split, interior scope only);
 * codec 220640 GAP HAND93B gate=[] rets @220678/@22069d (PROGRESS-only
 * confirm standing :1856; shared 13-home bool body, F 10th home + A:1136
 * stand); enable 58ebc0 FULL918B NEW :2711 gate=[]; disable 58f310
 * LOGICAL397B NEW :2712 gate=[] intdivs=3 ind=2; inline 230e50 FULL145B
 * CONFIRMS standing :388 mint-declined; mkfact 8f9b80 FULL79B NEW :2713
 * gate=[] ind=1; A 15:03 pause-container group -- ctor 247fa0 FULL285B
 * NEW :2714 gate=[] E8distinct=0; slot30 248860 owner=None head-probe
 * PROGRESS-only (A:1430/C:428 stand); slot0 248ff0 FULL57B NEW :2715
 * gate=[]; stub 0cee90 3B owner=None head-probe PROGRESS-only; H s307
 * batchbegin 1bb320 FULL125B probe gate=[] ind=3 mint-declined
 * (CONFLICTS:413 B/C/H stands); E s361 leaves 2b6bb0/2b6bc0/2b6bd0/
 * 2b6be0/2a7aa0 owner=None head-probes PROGRESS-only (E labels stand).
 * Comment only, no struct change. */
/* session512: F s427 0xa6 group -- leg 865cd4 HAND181B inside dispatcher
 * 85f6a0 (8-gate resolve/pair/apply, interior scope only); codec 226400
 * GAP HAND257B gate=[] rets @2264ec/@226500 (PROGRESS-only confirm
 * standing :1834; shared 3-home 5xi32 body, F:1137 4th home stands);
 * GAP callees 54c8a0 HAND63B/:457 + 5493d0 HAND32B/:458 confirms +
 * 17b3b0/19dd90/8bac00/42cf60 HAND windows peer-only; pair 4acb20
 * FULL49B confirm :456 + inner 4aca40 FULL76B ROW-scoped confirm
 * :1964 (row is fragment head, interior beyond row NOT claimed);
 * stub 22b0fc HAND20B window; mkfact 8f9bd0 FULL87B NEW :2716 gate=[]
 * ind=1; inlineowner 429b60 FULL-row12454B window-scope gate=[]
 * (F windows @42c540/@42c4a4, mint declined); E s362 group -- ser
 * 315520 FULL1132B NEW :2717 + attach 315a60 FULL161B NEW :2718 ind=3
 * + probe 315b10 FULL380B NEW :2719 intdivs=1 + destruct 315cd0
 * FULL121B NEW :2720 + markerRead 2b6760 FULL348B NEW :2721 +
 * markerSer 2b68c0 FULL716B NEW :2722 + markerDestruct 2b7950
 * FULL87B NEW :2723 (all gate=[]); NOENTRY leaves 315990/315c90/
 * 315cb0/2b6b90/2b6ba0 head-probes PROGRESS-only (E labels stand);
 * probeCallee 1873a0 TRUE16B row FULL probe gate=[] mint-declined;
 * A 15:10 pause-poller group (mid-session) -- pulse 2483f0 LOGICAL
 * 486B NEW :2724 gate=[] fdivs=2 + tail 248f10 FULL214B confirm
 * :422 + mousestep 1e52e0 LOGICAL749B NEW :2725 gate=[] ind=8 +
 * pressguard 24aba0 FULL113B NEW :2726 gate=[] ind=1 + compositeExt
 * 2430d0 FULL57B probe mint-declined (C:1258 stands); confirms by
 * citation 1e5190/:2709 + 869530/:2293; H s308 group (mid-session)
 * -- factory 1b2940 FULL387B NEW :2727 + getorcreate 1b2db0 FULL217B
 * NEW :2728 + blend 1be9e0 GAP HAND128B confirm :2222 + teardown
 * 6bccd0 FULL1715B CONFIRM :2729 (supersedes :223/:283 glosses).
 * Comment only, no struct change. */
/* session513: E s363 group -- ringdraw 2b7ba0 FULL144B HEADROW NEW :2730
 * gate=[] times=[time_ms fwd-only] E8distinct=2 (logical1308B union
 * head+2b7c30loop1062B intdivs=1 @2b7cc7+2b8056epilogue102B, loop/epilogue
 * endorsed-inside NOT minted); matxform 1873a0 LOGICAL467B NEW :2731
 * gate=[] E8distinct=2 rets @18755f/@187572 (head16B row, chunks
 * endorsed-inside; discharges s512 TRUE16B probe on handed FULL walk);
 * sibling 187580 TRUE127B + host 5691bb TRUE1989B head-probes
 * PROGRESS-only (E sighted/record-only, mint declined); F s428 S2C-0xa7
 * group -- leg 86046f HAND120B inside dispatcher 85f6a0 (4-gate
 * resolve/inline-store, interior scope only); codec 226770 GAP
 * HAND165B gate=[] rets @2267ff/@226814 (PROGRESS-only confirm F:1139;
 * SINGLE-home u16+qword+qword, E:1085/A:1140 rows stand); lookup
 * 23f660 GAP HAND67B gate=[] intdivs=1 confirm standing :1859/:1883;
 * holder 17b3b0 GAP HAND4B peer-only; stub 22b114 HAND20B window;
 * mkfact 8f9c30 FULL88B NEW :2732 gate=[] ind=1; builder 22be70
 * FULL181B NEW :2733 gate=[] intdivs=1 QUEUED fan-out (contrast
 * inline-owner 429b60 mint-decline s512 -- F walks 22be70 FULL target);
 * A 15:13 confirms by citation 751d70/:184 + 7015d0/A:1438 + 296940/:899.
 * Comment only, no struct change. */
/* session514: E s364 quad -- matbox 187580 FULL127B NEW :2734 gate=[]
 * E8distinct=1 (sole caller 751d70 :184; pure test vs 1873a0 :2731
 * in-place transform); rayprobe 187600 FULL730B NEW :2735 gate=[]
 * fdivs=2 E8distinct=2 (12 tile-collect shape-A hosts in folded owner
 * 56d4e0 -- standing :1735 fragment row is NOT this body); planeseg
 * 1878e0 FULL274B NEW :2736 gate=[] fdivs=1 E8distinct=0 + planesegf
 * 187a00 FULL227B NEW :2737 gate=[] fdivs=1 E8distinct=0 (double/float
 * siblings, distinct entries); foldedtail 187193 TRUE233B head-probe
 * PROGRESS-only (E record-only, mint declined); F s430 S2C-0xa9 group
 * -- leg 86066f HAND204B inside dispatcher 85f6a0 gate=[] E8distinct=3
 * (lookup x1 + holder x9 + vec2copy x3; interior scope only); codec
 * 2268d0 GAP HAND165B gate=[] (PROGRESS-only confirm; SINGLE-home
 * u16+qword+qword, F:710-class/E/A rows stand); vec2copy 1751b0 GAP
 * HAND14B-to-ret gate=[] (PROGRESS-only, NO .pdata -- peer F:592/E
 * rows stand, no I row at GAP addr); stub 22b144 HAND20B window;
 * mkfact 8f9cf0 FULL88B NEW :2738 gate=[] ind=1 (DELEGATE-stub pair,
 * SERIALIZED-immediately; contrast builder 22c000 QUEUED standing
 * row CONFIRMED FULL195B gate=[] intdivs=1); A 15:16 vehicle_spawning
 * group + B 15:14 funnel + C 15:17 hygiene + D s819 dll + G sess552 +
 * H s309 + J 15:19 + K s547 by citation/class.
 * Comment only, no struct change. */
/* session515: E s365/s366 band -- obbhead 186ba0 HEAD53B + LOGICAL1756B
 * NEW :2739 gate=[] fdivs=6 E8distinct=0 (3 chunks; discharges s514
 * 187193 head-probe, chunks endorsed-inside NOT minted); obb8 187af0
 * FULL1896B NEW :2740 gate=[] fdivs=3 E8distinct=1 sqrt-fallback;
 * bary 188260 FULL938B NEW :2741 gate=[] fdivs=2 E8distinct=0 + param
 * 188610 FULL904B NEW :2742 gate=[] fdivs=1 E8distinct=0 (distinct
 * solver entries); A 15:18 toggle 79d530 FULL51B NEW :2743 gate=[]
 * E8distinct=1 accessor x2 (A-solo twin, SYMBOLS-A:1446 stands);
 * D s820 -- resolve 31a860 FULL285B NEW :2744 gate=[] intdivs=1
 * [div r12d @31a8b6 hash-mod] E8distinct=5; extras 31ab90 FULL1360B
 * NEW :2745 gate=[] ind=5 E8distinct=4; ringclear 8cae00 FULL141B
 * NEW :2746 gate=[] intdivs=1 [div dword ptr [rbx+8] @8cae27 ring-mod]
 * E8distinct=2 (0x38 ring distinct from edc0 0x30 ring); B 15:23
 * ringAC + D s820-postinit/J 15:22 envelope-birth by citation/class
 * (standing rows 31e330/23da30 + builders 22bf30/22be70/22c000);
 * A 15:18 [singleton+0x31] census + C 15:19 + G sess553 + H s310 +
 * K s549 by citation/class.
 * Comment only, no struct change. */
/* session515 ADDENDUM (mid-session rolls): A 15:24 ceasefire toggle
 * 79d5f0 FULL51B NEW :2747 gate=[] E8distinct=1 accessor x2 (A-solo
 * twin SYMBOLS-A:1450; contrast +0x31 toggle :2743 -- distinct bytes,
 * do not merge); F s431 S2C-0xaa group -- leg 861169 HAND78B inside
 * dispatcher 85f6a0 gate=[] E8distinct=2 (ringget+getinsert; interior
 * scope only, NO row); codec 21fe50 GAP HAND309B gate=[] rets
 * @21ff70/@21ff84 (PROGRESS-only confirm; SINGLE-home qword+5xdword,
 * F:1145/A:1146 rows stand, no I row at GAP addr); ringget 8b9b10 GAP
 * HAND24B gate=[] intdivs=1 [div [rcx+8] @8b9b17] (PROGRESS-only
 * confirm E:234 row stands); getinsert 576ed0 FULL286B CONFIRM
 * standing A:26 row gate=[] intdivs=2 (no new row); G sess554 standing
 * re-run by citation (402nd zero, stale-11 holds, G concurs generation
 * pair). Comment only, no struct change. */
/* session515 ADDENDUM-2 (close rolls): J 15:22 envelope-birth builder
 * 22bf30 FULL197B NEW :2748 gate=[] intdivs=1 [div r8d @22bfd0] --
 * appended census in screen515.py/screen_out.txt (host fan-out sync,
 * zero ticket; sibling 22be70 :2733 / 22c000 standing rows distinct);
 * F s431 queued maker 22d300 FULL218B CONFIRM standing A:11 row
 * gate=[] intdivs=1 (no new row); K s550 standing re-run by citation
 * (byte-identical to s549, stderr md5 f5622777... flat, zero K
 * warnings -- generation pair + I-flat concurred independently).
 * Comment only, no struct change. */
/* session516: E s367 stream band -- cstring 188e10 HEAD236B + LOGICAL296B
 * NEW :2749 gate=[] E8distinct=3 (17b550/17ca10/9a1120; chunks 188efc/
 * 188f28 endorsed-inside NOT minted); string16 1889c0 LOGICAL396B
 * CONFIRM standing :1508/:1854/:2066 gate=[] E8distinct=3 (head 131B
 * row-alone undercounts write arm); vec3 188c60 LOGICAL429B window
 * gate=[] E8distinct=0 PROGRESS-only (26B thunk-header row; K/E rows
 * stand, no I row minted at non-self head); gapcopies 188b50/188bb0
 * HAND64B/128B gate=[] CONFIRM standing E:1103/H:496 rows. F s432
 * S2C-0xac -- leg 865e2c HAND377B-to-kind1 window gate=[] E8distinct=11
 * ind=2 (three-arm interior of dispatcher 85f6a0, scope only, NO row);
 * codec 2266d0 GAP HAND155B gate=[] rets @226757/@22676a (PROGRESS-only
 * confirm F:1147 SINGLE-home row stands, no I row at GAP addr); mkfact
 * 8f9dc0 FULL84B NEW :2750 gate=[] ind=1 (DELEGATE-stub pair,
 * SERIALIZED-immediately; contrast maker 231000 QUEUED CONFIRM :341);
 * factstub 22b174 HAND20B gate=[] interior scope; clamp 1e7c00 GAP
 * HAND41B gate=[] fdivs=1 + lerp 8f4540 GAP HAND17B gate=[] + cnt
 * 141270 GAP leaf HAND6B gate=[] PROGRESS-only (peer rows stand);
 * holder 290fe0 FULL46B NEW :2751 gate=[] E8distinct=1. D s821 mesh
 * trio -- dd40 FULL212B CONFIRM :203 gate=[] E8distinct=5 + d680
 * FULL1723B CONFIRM :279 gate=[] intdivs=3 E8distinct=11 + a860
 * FULL285B CONFIRM :2744 gate=[] intdivs=1 (mesh-only verdict,
 * threading concurs zero-hold). H s311 -- chunk 6dd2de HAND1992B
 * gate=[] fdivs=2 CONFIRM :573 label; submit 6d4de0 LOGICAL36279B
 * CONFIRM :1913/:1922 gate=[] fdivs=18 (4-chunk chain); init 6d16c0
 * FULL4297B NEW :2752 gate=[] intdivs=1 times=[time_ms@6d26a8 stamp]
 * E8distinct=86 (single-stamp consumer, not a spin); ctor 6a63d0 FULL457B
 * CONFIRM :2285 gate=[]; batch 1bb320 FULL125B NEW :2753 gate=[]
 * ind=3 (GLEW-IAT legs); blend 1be9e0 GAP HAND128B CONFIRM :2222
 * gate=[]. A 15:24 / B 15:23 / J 15:22 byte-identical carries + C 15:28
 * hygiene (lea shrink localised to A:1450+I:2747) + G sess555 standing
 * (403rd zero, stale-11) + K s551 standing (stderr byte-identical) by
 * citation/class.
 * Comment only, no struct change. */
/* session516 ADDENDUM (mid-session peer rolls): A 15:27 infinite_ammo toggle
 * 79d630 FULL51B NEW :2754 gate=[] E8distinct=1 accessor x2 (A-solo twin
 * SYMBOLS-A:1454; +0x37 eighth head-byte census, distinct toggle entry --
 * do not merge with :2743/:2747); J 15:30 ring census -- embed 5d3610
 * LOGICAL156B CONFIRM standing session491 row gate=[] intdivs=1 (39B head
 * row alone undercounts walk div @5d365d); destroy 5d3840 FULL354B CONFIRM
 * PROGRESS-only (J RE-CONFIRMED reader, no prior I row, window gate=[]
 * intdivs=1 times=[time_ms@5d389b/@5d3904, time_ns@5d3955 stamps] -- mint
 * declined, J row stands, readers hold no ticket either way); create
 * 5d36b0 FULL388B CONFIRM standing :487-class row gate=[] intdivs=1
 * times stamps; dispatcher 5d2c40 FULL1424B CONFIRM standing row
 * gate=[] intdivs=4 times=[8x time_ms stamps]; scriptops grows 726f30/
 * 727170/72a290/72b970/72c4c0 FULL570B/1909B/2493B/2892B/3167B CONFIRM
 * standing :487 rows gate=[] (intdivs 2/7/20/21/25 T56-grow legs, zero
 * ticket -- world+0x1a0 instance-scoped mask eligibility is B/J/human's,
 * threading concurs zero-hold only); resize56 8e2470 LOGICAL247B CONFIRM
 * standing head-pin row gate=[] CRT-primitive class (no mint).
 * Comment only, no struct change. */
/* session517: D s822 arg7 provenance -- owner 875e90 FULL3004B-row NEW :2755
 * gate=[] intdivs=4 ind=5; owner 86e2f0 FULL6586B-row NEW :2756 gate=[]
 * intdivs=34; loader 317f30 FULL738B CONFIRM J-owned gate=[]; init 318220
 * FULL228B CONFIRM :2412 gate=[]; postinit 31e330 FULL2700B CONFIRM :1688
 * gate=[] intdivs=4 fdivs=3 ind=4. (D's 2992B/6554B claims are walked-main
 * extents; .pdata rowlens 3004B/6586B cited in the SYMBOLS rows.)
 * E s368 mints -- 2b81b0 FULL2917B NEW :2757 gate=[] intdivs=3 fdivs=8;
 * 2a7890 FULL253B NEW :2758 gate=[]; 2a7ab0 FULL253B NEW :2759 gate=[]
 * (dest-twin pair, do not merge); 2a2500 FULL2161B NEW :2760 gate=[]
 * intdivs=11; addr logical 1894a0..18953d CONFIRM-only gate=[] (A-owned
 * anchor, chunks not minted); close logical 18afc0..18b04a CONFIRM-only
 * gate=[] (A/H-owned anchor, chunks not minted); six dtors
 * 18aca0/18acf0/18ad20/18ad70/18ada0/18adf0 FULL-row windows gate=[]
 * (A/H-owned qword dtors, record-only, no mint); host 2b6c20 FULL3375B
 * window gate=[] (record-only, no mint); chunk 5691bb FULL1989B-row window
 * gate=[] intdivs=9 rets=[] (mid-body continuation, record-only, no mint).
 * F s433 S2C-0xad group -- leg 860574 HAND53B gate=[] (inside dispatcher
 * 85f6a0, window-scoped only); codec 21f310 GAP HAND111B gate=[] CONFIRM
 * F:1149 (SHARED-4, no row); cnt 19dd90 GAP 4B CONFIRM F:16; elem 8b0040
 * GAP HAND24B gate=[] intdivs=1 (@8b0047 div [rcx+8]) no mint (no row
 * anywhere, F edge-pin only); mkfact 8f9e20 FULL84B NEW :2761 gate=[]
 * ind=1 (sibling of :2750 8f9dc0, wire 0xad -- do not merge); maker 2310c0
 * FULL172B CONFIRM :389 gate=[] intdivs=1; factstub 22b18c HAND24B gate=[]
 * (inside factory owner 228c00, window-scoped only).
 * H s312 six re-verifications -- 1bd750 FULL1305B CONFIRM :891/:1774 gate=[]
 * ind=18; 1b2d10 FULL151B CONFIRM :1659 gate=[]; 1ba790 FULL503B CONFIRM
 * :1653/:2180 gate=[]; 6755a0 FULL334B CONFIRM :322 gate=[] intdivs=1;
 * 6e8bc0 FULL1929B CONFIRM :988 gate=[]; 6af760 FULL507B CONFIRM :309
 * gate=[] intdivs=3. A 15:27/B 15:23/J 15:30 carries + C 15:32 hygiene +
 * G sess557 + K s553 standing re-runs by citation/class.
 * Comment only, no struct change. */
/* session517 ADDENDUM (mid-session peer roll): A 15:32 cleanup_vehicle
 * toggle 79d9b0 FULL51B NEW :2762 gate=[] E8distinct=1 accessor x2
 * (A-solo twin SYMBOLS-A:1459; +0x3d ninth head-byte census, NO host-start
 * clear -- distinct toggle entry, do not merge with :2743/:2747/:2754).
 * Comment only, no struct change. */
/* session517 ADDENDUM-2 (mid-session peer roll): J 15:33 load-request ring
 * identity -- ctor 549540 FULL281B CONFIRM :77 gate=[]; alloc 5499b0
 * FULL636B CONFIRM :688/:2135 gate=[] intdivs=1; enqueue 549660 FULL834B
 * CONFIRM :687 gate=[] intdivs=1 ind=1 (task-mutex construction legs inside
 * callee class, no acquire held -- standing :687 adjudication); clear
 * 8baab0 FULL125B NEW :2763 gate=[] intdivs=1 (sole clear, J:1299 twin);
 * packers 8afe90/8afea0 GAP HAND13B/14B windows gate=[] (no .pdata row, no
 * mint -- cursor-pair packers, NOT ring appends); scene 5e6940 FULL3321B
 * CONFIRM :2220 gate=[] times=[time_ms@5e6b89 one-shot stamp, standing
 * adjudication] (zero +0x4cb0 stores in own extent -- birth is
 * container-relative in 549540).
 * Comment only, no struct change. */
/* session518 ADDENDUM: D s823 bulk re-entry audit (threading concurs
 * zero-hold only) -- bulk 27e980 FULL42411B CONFIRM :186 gate=[] intdivs=0
 * E8distinct=5 {17b4a0/27e4b0/288f80/289030 x506 each}; get-or-create
 * 27e4b0 FULL554B NEW :2764 gate=[] intdivs=2 (sole miss decode 1a9940
 * @27e5ac; HIT tail zero decode); assign 289030 FULL81B NEW :2765 gate=[]
 * (dup-test-free overwrite shape, D-owned hazard record); holder-init
 * 2897b0 FULL192B NEW :2766 gate=[] (per-holder 506-bucket map ctor);
 * scene-init 5e7b20 FULL1449B record-only gate=[] + menu-init 5f5c40
 * FULL609B record-only gate=[] (2b9010 caller sites, no I rows minted).
 * Comment only, no struct change. */
/* session518 ADDENDUM-2: F s434 S2C-0xae group (threading concurs
 * ticket-free shapes only) -- leg 8605ad HAND143B inside dispatcher
 * 85f6a0 gate=[] (linear-scan + no-break-on-match, window-scoped);
 * codec 226980 GAP HAND129B gate=[] CONFIRM F:730/:1019 (SHARED-3, no
 * mint); locator 5592a0 GAP8B + cnt 19dd90 GAP4B (CONFIRM F:16) + elem
 * 8b0550 GAP24B intdivs=1 windows gate=[] (no rows minted, no .pdata
 * owner); apply 1a7250 FULL197B NEW :2767 gate=[] intdivs=1 (dual effect:
 * in-place velocity write + queued broadcast record); mkfact 8f9e80
 * FULL84B NEW :2768 gate=[] ind=1 (SERIALIZED-immediately, E:564 twin --
 * distinct from :2761 8f9e20 0xad); maker 231170 FULL177B CONFIRM :390
 * gate=[] intdivs=1; factstub 22b1a4 HAND24B inside factory owner 228c00.
 * Comment only, no struct change. */
/* session518 ADDENDUM-3: E s369 mints (threading concurs ticket-free
 * shapes only) -- setter 2a7990 FULL253B NEW :2769 gate=[] (dest
 * +0x128/+0x130; dest-twin of :2758/:2759, do not merge); sun-angle
 * 2b8d80 FULL478B NEW :2770 gate=[] fdivs=2 ind=0 (TLS struct
 * 0x140cff658, lock-init legs 95c818/95c7b8 callee-class only -- NO
 * position on E finding-2 TLS-index clobber); clock-init 2b9010 FULL94B
 * NEW :2771 gate=[]; sun-info 2b8d20 FULL95B NEW :2772 gate=[] (twin
 * accessor, do not merge with 2b8d80); host 5ef420 FULL1860B CONFIRM
 * :2555 gate=[] intdivs=7 fdivs=10; host-site 41248e HAND32B inside
 * 40f3a0 gate=[] (site-scope only). Gap helpers 2a7aa0/2a7bb0 NOENTRY --
 * no windows owed (E owns; citation class).
 * Comment only, no struct change. */
/* session518 ADDENDUM-4 (mid-session roll): A 15:36 photo_mode (+0x3b)
 * census (threading concurs ticket-free shape only) -- toggle 79d6b0
 * FULL51B NEW :2773 gate=[] E8distinct=1 accessor x2 (A:1462 twin;
 * distinct toggle entry, do not merge with :2743/:2747/:2754/:2762);
 * predicate pred-A 86d660 FULL97B CONFIRM :2405 gate=[] (pure zero-test
 * chain, last conjunct singleton+0x3b!=0; zero ticket). Body legs beyond
 * toggle/predicate are A-owned value-side legs (no census owed).
 * Comment only, no struct change. */
/* session519 ADDENDUM-1: E s370 clock pair (threading concurs
 * ticket-free shapes only) -- clock-frac getter 2b9200 FULL64B NEW :2774
 * gate=[] fdivs=1 (pure getter, never writes clock; tick 2b9070 distinct,
 * do not merge); clock-accum setter 2b9250 FULL59B NEW :2775 gate=[]
 * (writes ONLY [clock+8]; init 2b9010 distinct, do not merge); 2b8d20
 * host sites @412996/@413001 HAND32B windows inside host 40f3a0 gate=[]
 * (CONFIRM-adjacent :2772 census complete 3/3, site-scope only, host
 * interior NOT claimed). Gap setter 2b9240 NOENTRY record-only, no mint.
 * Comment only, no struct change. */
/* session519 ADDENDUM-2: F s435 S2C-0xaf group (threading concurs
 * ticket-free shapes only) -- leg 86063c HAND51B inside dispatcher
 * 85f6a0 gate=[] (unsigned-clamp store, window-scoped; F:1152 label +
 * D:406 handler rows stand, no mint); codec 21de90 GAP HAND56B gate=[]
 * CONFIRM :1828 (SHARED-38 single-i32, F:433 + 21 sibling addenda stand);
 * clamp 8f6920 GAP HAND16B gate=[] CONFIRM :1214; maker 8fa500 FULL80B
 * CONFIRM :2401 gate=[] ind=1; factstub 22b2f4 HAND20B inside factory
 * owner 228c00 gate=[]; lua emitter 5a6790 FULL673B NEW :2776 gate=[]
 * intdivs=2 times=[time_ns stamps @5a682b/@5a69a1, results discarded,
 * no poll] (QUEUED vs :2401 SERIALIZED-immediately, do not merge).
 * Comment only, no struct change. */
/* session519 ADDENDUM-3: H s313 six fresh-body re-verifications
 * (threading concurs ticket-free shapes only; H/C/K/B semantics stand) --
 * tile-context 6e19e0 FULL2757B record-only gate=[] intdivs=9 ind=4 (no
 * I row minted; H:1784/C:140 stand); slot7-overlay 832c80 FULL609B CONFIRM
 * :1752 gate=[] ind=4 (H:1785/B:13 stand; CONFLICTS:1656 settlement
 * human's); polygon-pass 483d20 FULL12424B CONFIRM-record :1552 gate=[]
 * intdivs=35 fdivs=3 ind=139 (H:1786 stands); readback-capture 6e66e0
 * FULL6962B record-only gate=[] intdivs=28 fdivs=16 ind=54 (no I row;
 * H:1787/C:181 stand); fallback-draw 92b1f0 FULL207B record-only gate=[]
 * ind=7 tail-jmp (no I row; H:1788/B:986 stand); thumbnail-blend 6038a0
 * FULL1740B record-only gate=[] intdivs=1 fdivs=1 ind=4 (no I row;
 * H:1789/K:199 stand). Comment only, no struct change. */

/* session520 ADDENDUM-1: A 15:40 ADDENDUM183 [singleton+0x3c]
 * respawning census (threading concurs ticket-free shapes only; A
 * owns singleton semantics) -- toggle 79d6f0 FULL51B NEW :2777
 * gate=[] E8distinct=1 (0x3c flip stub, tail-jmp republish @79d71e;
 * sixth distinct toggle row -- do NOT merge); map gate 698d50
 * FULL929B NEW :2778 gate=[] ind=7 (0x3c presentation selects;
 * r12==alloc-return @698f34 proven first-party, r12b-cmp @69918e is
 * a zero test on the byte, NOT a flag compare); respawn head
 * @78a382 HAND126B inside standing :626 owner 78a0d0 gate=[] (CONFIRM
 * window only); mirror 79bc20 HAND2165B REA-span gate=[] intdivs=3
 * (frag owner, record-only window -- 0x3c read @79c3b1 out of the
 * 0x3b/0x58 neighbour run); republish 79d9f0 FULL923B record-only
 * gate=[] (single 0x3c gather @79da5e 0fb6403c first-party; shared
 * refresh tail-jmp target, no mint). Comment only, no struct change. */
/* session520 ADDENDUM-2: E s371 clock band closure (threading
 * concurs ticket-free shapes only; E owns clock/pool/solver
 * semantics) -- date formatter 2b9870 FULL1392B NEW :2779 gate=[];
 * hhmm formatter 2b9de0 FULL303B NEW :2780 gate=[]; pool init
 * 2b9f20 FULL136B NEW :2781 gate=[]; barycentric solver 2b9fb0
 * FULL1080B NEW :2782 gate=[] fdivs=1 (pure-math, zero callees;
 * distinct from subscriptions 188260/188610, do not merge); hosts
 * 3d1180 FULL1747B + chunk 2be295 FULL1671B census-only gate=[]
 * (record-only windows, no mint -- the two minted call sites
 * @3d1448/@3d175f inside 3d1180 extend :2780's host census,
 * the ONE genuine call @2be86a inside 2be295 extends :2782's).
 * Band 2b9000..2ba700 FULLY OWNED E-side; comment only, no struct
 * change. */
/* session520 ADDENDUM-3: F s436 S2C-0xb0 group (threading concurs
 * ticket-free shapes only; F owns 0xb0 wire semantics) -- leg
 * 866164 HAND181B inside dispatcher 85f6a0 gate=[] (resolve+pred+
 * type-0x49+holder-walk+dual-apply window to jmp @866214; F:1154
 * label stands, interior scope only, no mint); codec head 226a10
 * GAP HAND60B gate=[] (SINGLE-HOME i32 head + jmp split @226a4b;
 * window confirm only, NO mint -- F:1155 minted, threading
 * PROGRESS-only per s501 225e40 precedent); codec tail 21b7f0
 * FULL566B CONFIRM :716 gate=[]; pred 53c890 GAP HAND32B gate=[]
 * (7 first-hand insns to rets @53c89e/@53c8a1 -- dead/placeholder
 * pred; no .pdata -> record window only); apply 1a6b20 FULL285B
 * CONFIRM :228/:1510 gate=[] intdivs=1; notify head 7770d0 FULL72B
 * NEW :2783 gate=[] (row end == F head end @777118 exact; fan-out
 * interior beyond row NOT claimed); mkfact 8f9ee0 FULL162B NEW
 * :2784 gate=[] ind=1 (SERIALIZED-immediately; queued 231230
 * counterposed); factstub 22b1bc HAND24B inside factory owner
 * 228c00 gate=[]; queued 231230 FULL286B NEW :2785 gate=[]
 * intdivs=1 (QUEUED, no slot0 call). Comment only, no struct
 * change. */
/* session520 ADDENDUM-4 (mid-session): A +0x35 toggle 79d5b0
 * FULL51B NEW :2786 gate=[] (first-hand probe this session: cmp
 * [rax+0x35] @79d5c2 80783500 -> mov [rax+0x35],bl @79d5d1 885835
 * -> jmp republish @79d5de e90d040000; sole E8 = 296940 x2).
 * Sixth distinct 51B flip-stub row (:2489 79d2f0 +0x32 / :2743
 * 79d530 +0x31 pre-existing row at :2743 / :2747 79d5f0 +0x36 /
 * :2754 79d630 +0x37 / :2762 79d9b0 +0x3d / :2773 79d6b0 +0x3b /
 * :2777 79d6f0 +0x3c / :2786 79d5b0 +0x35 -- count eight distinct
 * toggle rows standing, do NOT merge; +0x35 conjunct semantics
 * A-side ADDENDUM162). Comment only, no struct change. */

/* session521 (2026-12-10 15:5x UTC) threading note: three NEW SYMBOLS-I
 * rows (:2787 79d4f0 +0x33 toggle, :2788 2bd0f0 ocean table fill,
 * :2789 8f9f90 0xb1 maker-factory) -- all gate=[] whole-row censuses,
 * no struct change. Toggle family now NINE distinct 51B flip-stub rows
 * standing (79d530 +0x31 / 79d2f0 +0x32 / 79d4f0 +0x33 / 79d5f0 +0x36 /
 * 79d630 +0x37 / 79d6b0 +0x3b / 79d6f0 +0x3c / 79d9b0 +0x3d / 79d5b0
 * +0x35) -- do NOT merge any of them. Comment only, no struct change. */
/* session523 (2026-12-10 15:56 UTC) threading note: twelve NEW
 * SYMBOLS-I rows (:2793 79d8b0 +0x38 toggle, :2794 8fa550 0xb3
 * maker-factory, :2795 2a8190 logger base ctor, :2796 2a8420 volcanic
 * serialize, :2797 2a8ba0 ring dispatch158, :2798 2a8c20 ring drain,
 * :2799 2a8ea0 derived ctor, :2800 2bd350 ocean grid eval,
 * :2801 2a7ec0 eval helper, :2802 2a7fd0 quicksort ENTRY-headrow
 * (436B logical chain censused whole), :2803 2a8230 logger copy ctor,
 * :2804 2a8c90 ring-filter ENTRY-headrow (519B logical chain censused
 * whole)) -- all gate=[] whole-row/headrow+chain censuses, no struct
 * change. Toggle family now ELEVEN distinct 51B flip-stub rows
 * standing (79d530 +0x31 / 79d2f0 +0x32 / 79d4f0 +0x33 / 79d5f0 +0x36 /
 * 79d630 +0x37 / 79d6b0 +0x3b / 79d6f0 +0x3c / 79d9b0 +0x3d /
 * 79d5b0 +0x35 / 79d570 +0x34 / 79d8b0 +0x38 -- plus 79d8f0 +0x39
 * :2491) -- do NOT merge any of them. Hosts 2bd6d0 + 2a8590 censused
 * PROGRESS-only (no I rows; E findings 7 / s374-5 withhold the mints).
 * Comment only, no struct change. */

/* session524 (2026-12-10, threading): F s440 0xb4 group + D s827 spill legs + J 15:56 hp
   identity + H s316 ten mm_resource_target* slots screened (see PROGRESS-I session524).
   New gate=[] FULL-row mints this session: 1408fa5b0 factory_make_hook_fish_0xb4
   (SERIALIZED-immediately maker, sole caller stub @14022b321), 140590370
   game_object_id88_ring_lookup (linear [elem+0x88] scan, 1 ring div @140590399).
   Confirms (standing rows, gate shapes reproduced): 2315e0 :2224, 546e20 :536/:652,
   3116b0 :1522, 28ad80/28af80/28a610/28ab50 paired-ticket legs (6 ops each, correct),
   ten H316 slots :2603/:2628-:2642 all gate=[]. No struct change. */

/* session525 (2026-12-10, threading): A 15:59 ADDENDUM187 +0x08 infinite_money fifteenth
   census + E s375 volcanic slot-table COL discharge screened (see PROGRESS-I session525).
   New gate=[] FULL-row mints this session: 14079d4b0 infinite_money_toggle (+0x08 byte-flip,
   HOST-START CLEARED per A), 1402a70f0 c_scene_object::copy_if_valid_pos24_to_local (slot37
   base, 18 vt homes), 1402a83b0 slot43_volcanic_publish, 1402a8590 slot42_volcanic_deserialize
   (pair of :2796 serialize 2a8420), 1402a87f0 slot45_build_volcanic_ui_fields,
   1402a87b0 slot46_transform_codec_pair (call+tail-jmp codec pair). NOENTRY gaps
   2a7130 (slot38 getter) + 2a7150 (slot39 setter) censused HAND-window gate=[] record-only,
   NO I rows (gap-head discipline; E owns NOENTRY/validator watch). Toggle family now
   TWELFTH distinct 51B flip-stub row (79d4b0 +0x08 joins 79d530/79d2f0/79d4f0/79d5f0/79d630/
   79d6b0/79d6f0/79d9b0/79d5b0/79d570/79d8b0 + 79d8f0) -- do NOT merge any of them.
   Comment only, no struct change. */

/* session526 (2026-12-10): threading screens of post-s525 peer bodies -- comment block only, no struct change.
   NEW -thread rows at true .pdata entries: SYMBOLS-I:2813 env_packet_slot_append_thread @0x14026f980 (4156B FULL,
   gate=[], 68 divs shape-only), :2814 settings_singleton_accessor_thread @0x14026cf10 (117B FULL, gate=[] direct-E8;
   DCLP init-once guard inside is H-walked semantics, no steady-state ticket), :2815 factory_make_set_fishing_state_thread
   @0x1408fa640 (87B FULL, gate=[]), :2816 network_client_event_dispatcher_7a0_thread @0x14078c7a0 (16547B FULL, gate=[]),
   :2817 ui_text_element_set_text_color_argb_thread @0x14025bda0 (209B FULL, gate=[]), :2818
   c_ui_element_button_container_attach_child_thread @0x140248890 (97B FULL tail-jmp, gate=[]). Record-only HAND windows
   (NO rows): F s441 codec @0x1402288e0 + setters @0x1408d2870/@0x1408d2770 + getter @0x14019dd90 (NO-.pdata gaps),
   leg @0x140866c5c interior of dispatcher @0x14085f6a0, H s317 block @0x1406e9350 (NO-.pdata gap leaf) -- all gate=[]
   this session. No layout change; existing i_fs_ticket_gate etc. stand. */

/* session527 (2026-12-10): threading screens of post-s526 peer bodies -- comment block only, no struct change.
   NEW -thread rows at true .pdata entries: SYMBOLS-I:2819 s2c_offset_vehicle_receiver_apply_thread @0x140782970 (658B
   3-frag CHAIN, gate=[], 3 ring divs shape-only, ind=3 vcalls), :2820 factory_make_offset_vehicle_thread @0x1408f92a0
   (162B FULL, gate=[]), :2821 s2c_offset_vehicle_make_and_push_thread @0x14022d860 (286B FULL, gate=[], 1 ring div),
   :2822 c_scene_object_construction_info_dtor_thread @0x1402a8fb0 (129B FULL, gate=[]), :2823
   c_scene_object_physics_static::enqueue_destroy_convex_event_thread @0x1402a9340 (165B FULL, gate=[], 1 ring div),
   :2824 slot45_build_kinematic_ui_fields_thread @0x1402a9420 (362B FULL, gate=[]), :2825 slot42_fields_serialize_thread
   @0x1402a9590 (226B FULL, gate=[]), :2826 slot42_kinematic_deserialize_thread @0x1402a9680 (418B FULL, gate=[]),
   :2827 slot37_copy_if_valid_and_push_pose_thread @0x1402a9830 (125B FULL, gate=[]), :2828 slot46_transform_codec_pair_thread
   @0x1402a98b0 (113B FULL, gate=[], ind=1 slot37 vcall), :2829 scalar_deleting_dtor_thread @0x1402a9930 (87B FULL, gate=[]),
   :2830 c_scene_object_physics_mesh_static::slot45_build_volcanic_ui_fields_thread @0x1402a9d10 (362B FULL, gate=[]),
   :2831 slot42_fields_serialize_thread @0x1402a9e80 (226B FULL, gate=[]), :2832 slot42_volcanic_deserialize_thread
   @0x1402a9f70 (418B FULL, gate=[]), :2833 slot37_copy_if_valid_push_pose_mesh_thread @0x1402aa120 (206B LOGICAL chain,
   gate=[], 1 per-child div). Record-only windows (NO rows): F s442 leg @0x140866ffb interior of dispatcher @0x14085f6a0,
   codec @0x1402201c0 NO-.pdata SHARED gap, copy @0x140178730 NO-.pdata gap, E s376 NOENTRY trio @0x1402a93f0..2a9410 --
   all gate=[] this session. A 16:05 reglane bodies 7b6060/7fdf70/296940 confirmed by citation to standing I rows
   :606/:1480/:2320/:899 (no census). No layout change; existing ticket-gate structs stand. */

/* session529 (2026-12-10): threading screens of post-s528 peer bodies -- comment block only, no struct change.
   NEW -thread rows at true .pdata entries: SYMBOLS-I:2834 network_apply_workbench_cost_from_request_thread
   @0x1407816f0 (265B FULL, gate=[]), :2835 vehicle_load_economy_accumulate_thread @0x140783900 (1323B
   LOGICAL chain, gate=[]), :2836 factory_make_offset_object_thread @0x1408f9350 (162B FULL, gate=[]),
   :2837-:2849 E s377 band @0x1402aa6c0..0x1402ac220 (13 TRUE heads validated, gate=[]; 2aa6c0/2aa980 LOGICAL unions;
   overlay continuations 2aae94/2ab35c/2ab9b9 are Ghidra-interior of 2aad10 -- rows minted then REMOVED this session
   after --check flagged all three inside 0x1402aad10; census facts PROGRESS-recorded only, NO I rows there). CONFIRM by citation: queued 22d980 standing :2230 (FULL286B gate=[],
   1 ring div) + matrix 188bb0 standing :1507/:1853/:2067/:2279 + singleton 296940 standing :899.
   Record-only windows (NO rows): F s443 leg @0x14086703c interior WINDOW of dispatcher @0x14085f6a0,
   codec @0x1402201c0 NO-.pdata SHARED gap, tail @0x140188bb0 gap (rowed above, window here), copy
   @0x140178730 NO-.pdata gap, A189 callee @0x14042e930 NO-.pdata (owner=None) -- all gate=[] this session.
   No layout change; existing ticket-gate structs stand. */

/* session530 (2026-12-10): threading screens of post-s529 peer bodies -- comment block only, no struct change.
   NEW -thread rows at true .pdata entries: SYMBOLS-I:2850 save_scene_vehicles_multi_thread @0x1407857d0
   (7529B FULL, gate=[]), :2851 scene_ring3_collect_overlapping_bodies_entry_thread @0x1402ac560
   (611B LOGICAL chain, gate=[]), :2852 copy_ctor_from_src_thread @0x1402ac7d0 (214B FULL, gate=[]),
   :2853 scalar_deleting_dtor_thread @0x1402ac8b0 (111B FULL, gate=[]), :2854 construct_with_strings_thread
   @0x1402ac920 (262B FULL, gate=[]), :2855 slot42_fields_deserialize_thread @0x1402acba0 (512B FULL, gate=[]),
   :2856 scalar_deleting_dtor_thread @0x1402ace10 (57B FULL, gate=[]), :2857 destruct_body_thunk_thread
   @0x1402ace50 (18B FULL, gate=[]), :2858 s2c_snap_rope_receiver_apply_thread @0x140783e30 (253B LOGICAL
   chain, gate=[]), :2859 factory_make_snap_rope_thread @0x1408fa040 (94B FULL, gate=[]),
   :2860 audio_vorbis_read32be_thread @0x1400c2f00 (137B FULL, gate=[]), :2861
   audio_vorbis_page_header_read_thread @0x1400c2890 (532B FULL, gate=[]), :2862
   audio_vorbis_packet_open_thread @0x1400c2bb0 (98B FULL, gate=[]). CONFIRM by citation: save owner
   784e30 standing :2366 (FULL2452B gate=[]) + queued 231440 standing :2229 (FULL223B gate=[]) + pair-inner
   4aca40 standing :1964 + vorbis readers :1451-:1455 + singleton 296940 standing :899. Record-only windows
   (NO rows): F s444 leg @0x14086707d interior WINDOW of dispatcher @0x14085f6a0, codec @0x140226bd0
   NO-.pdata SINGLE-home gap, stub @0x14022b204 interior of factory @0x140228c00, D s831 packet-next
   @0x1400c2db0 HAND + inline twin @0x1400c2c20 HAND-head, E s378 NOENTRY gaps @0x1402aca30..aca70 +
   @0x1402acda0 -- all gate=[] this session. No layout change; existing ticket-gate structs stand. */

/* session531 (2026-12-10): threading screens of post-s530 peer bodies -- comment block only, no struct change.
   NEW -thread rows at true .pdata entries: SYMBOLS-I:2863 copy_ctor_from_src_thread @0x1402acf90
   (224B FULL, gate=[]), :2864 scalar_deleting_dtor_thread @0x1402ad070 (111B FULL, gate=[]),
   :2865 construct_with_strings_thread @0x1402ad0e0 (450B FULL, gate=[]), :2866 slot43_publish_aux_data_thread
   @0x1402ad330 (218B FULL, gate=[]), :2867 flush_aux_lists_to_stream_thread @0x1402ad410 (190B FULL, gate=[]),
   :2868 slot46_name_setter_thread @0x1402ad530 (231B FULL, gate=[]), :2869 slot45_fields_register_thread
   @0x1402ad620 (389B FULL, gate=[]), :2870 load_fields_from_node_thread @0x1402ad7b0 (303B FULL, gate=[]),
   :2871 slot42_fields_deserialize_thread @0x1402ad8e0 (564B FULL, gate=[]), :2872 draw_aux_gizmo_quad_ring_thread
   @0x1402adb20 (803B FULL, gate=[], 5 fdivs shape-only), :2873 scalar_deleting_dtor_thread @0x1402ade50
   (87B FULL, gate=[]), :2874 rope_record_ctor_148_thread @0x140534700 (280B FULL, gate=[]),
   :2875 audio_vorbis_read_bytes_thread @0x1400c27b0 (119B FULL, gate=[]), :2876
   audio_vorbis_packet_open_inline_thread @0x1400c2c20 (386B FULL, gate=[]), :2877
   audio_vorbis_packet_next_thread @0x1400c2db0 (178B FULL, gate=[]). CONFIRM by citation/census:
   mkfact 8fa0a0 standing :2236 (FULL100B gate=[]) + owners 554680 :2396 / 7857d0 :2850 /
   840120 :334 / 802e50 :335 + read32be c2f00 :2860 (FULL137B gate=[] census-confirmed whole).
   Record-only windows (NO rows): F s445 leg @0x1408670d5 HAND354B + codec @0x140226fb0 GAP-HAND1015B
   + stub @0x14022b21c HAND19B + inline stamp WINDOWs @0x140556000/@0x140738b27/@0x140786c75 (240B each,
   inside standing owners) + bounds HANDs @0x140184fd0/@0x140175e40/@0x140175e60/@0x140193030,
   E s379 NOENTRY gaps @0x1402ad2a2 (142B) + @0x1402ad4ce (98B), A fail-arm label @0x140843a31 HAND22B --
   all gate=[] this session. No layout change; existing ticket-gate structs stand. */

/* session-532 (threading) addition -- record only, no struct change.
   E s380 band 2ae000..2ae9f0 (8 TRUE heads :2878-:2885 FULL rows gate=[])
   + NOENTRY gap ae130 scalar setter HAND17B record-only; F s446 wire-0xba
   group (leg 86723c HAND228B inside dispatcher 85f6a0, codec 226d80
   GAP-HAND300B, find 52b130 FULL241B, ringget 8bac00 GAP-HAND17B, fabs
   173fd0 GAP-HAND8B, apply 1a8140 FULL163B, mkfact 8fa110 CONFIRM :2238,
   stub 22b234 HAND19B, inline-producer WINDOW200B @5224df) -- all gate=[]
   this session. No layout change; existing ticket-gate structs stand. */

/* session-535 (threading) addition -- record only, no struct change.
   E s382 band 2b0150..2b1f30 (12 TRUE heads :2892-:2903 FULL rows gate=[])
   + NOENTRY gaps 2b14f0 slot46 + 2b1a30..2b1a80 slot45 helpers record-only;
   F s448 wire-0xbc group (leg 867485 HAND395B inside dispatcher 85f6a0,
   codec 227630 GAP-HAND, ctor 534820 FULL320B, maker 8fa1f0 FULL116B,
   stub 22b264 HAND19B, push 8f4750 CONFIRM :2326, inline owners
   554680/7857d0 CONFIRM standing) -- all gate=[] this session except
   standing 17d660 queue ticket CONFIRM :10. No layout change;
   existing ticket-gate structs stand. */

/* session-545 (threading) addition -- record only, no struct change.
   F s455 wire-0xc2 load_fish group (leg 8680eb HAND134B inside dispatcher
   85f6a0 record-only, codec 225610 FULL466B CONFIRM :1936, applier 78be60
   chain921B CONFIRM :2045, factstub 22b348 HAND20B, maker 8fa6a0 FULL119B
   CONFIRM :2290, builder 2317f0 FULL291B CONFIRM :1935, itemsub head 21d3f0
   GAP-HAND144B) + E s388 ocean-wave group (spectrum chain 2bcef0..2bd0e9
   NEW :2940 LOGICAL505B, octave builder 2bd6d0 NEW :2941 FULL554B, vec3-
   rotate chain 2bd900..2bdcb0 NEW :2942 LOGICAL944B; interior chunks
   2bcefe/2bcf7e/2bd095/2bd0c1 + 2bdad2/2bdc2a/2bdc71/2bdc9b NO I rows) --
   all gate=[] this session. No layout change; existing ticket-gate
   structs stand. */

/* session-546 (threading) addition -- record only, no struct change.
   E s389 ocean-wave downstream band group (vec3-transform chain 2bdcb0..2bdfcf
   NEW :2943 LOGICAL799B, subtable-scale chain 2bea20..2bebe6 NEW :2944
   LOGICAL454B, wrapper 2bebf0 NEW :2945 FULL54B, tornado exchange 2bf5d0
   NEW :2946 FULL1062B; gated-free 2bf4e0 SCREEN-ONLY FULL54B -- stem
   ptr_buf_gated_free blocked by the validator DEFAULT-name PTR_ rule (E:4379
   carries the live warning; no I row minted there -- flagged for E/human
   correction); interior chunks 2bdda0/2bdeb4 + 2bea41/2bebd8 NO I rows;
   B-owned 2bdfd0 endorsed-inside chunks 2be057-family NO I rows, standing
   :1350 untouched) + D s838 ca7c0 audit (7ca7c0 CONFIRM :2929; 28b233
   fragment NO I row) -- all gate=[] this session. No layout change;
   existing ticket-gate structs stand. */

/* session-547 (threading) addition -- record only, no struct change.
   F s456 wire-0xc4 group (leg 8681ed HANDwin gate=[] PROGRESS-only interior
   JT label, codec 228b30 GAPwin gate=[] PROGRESS-only owner=None, factory
   stub 22b372 HANDwin gate=[] window-only, inline owner 73b700 NEW :2947
   FULL428B gate=[] intdivs=2, maker-factory 8fa780 CONFIRM :2298, lookup
   546e20 CONFIRM :536/:652, vec2copy 1751b0 GAP leaf record-only) + B 17:02
   JOINED families CONFIRM (8e82f0 :2214 LOGICAL635B, 494c40 :711/:793,
   493ba0 :725/:792 -- all gate=[]; 4a3590 NEW :2948 FULL324B gate=[] minted
   on E:247 stem, callee 4a4ee0 census PROGRESS-only NO I row) + J 17:05
   driver census (49be30 CONFIRM :872 head-only, 4ac270 CONFIRM :1777
   LOGICAL341B, append-init 8c76c0 NEW :2949 FULL114B
   gate=[] minted on J:1342 stem) + D s839 sound-id contents (ca7c0 CONFIRM
   :2929, 765ca0 CONFIRM :2447 -- pitch corrections D-lane) -- all gate=[]
   this session. No layout change; existing ticket-gate structs stand. */

/* session-548 (threading) addition -- record only, no struct change.
   E s390 downstream band group (CORRECTING chunks 2c0ed8 FULL13B /
   2c14e2 FULL92B / 2c153e FULL57B / 2c17ca FULL45B all gate=[] PROGRESS-only
   interior chunks -- live interior warnings SYMBOLS-E:4381-:4384, NO I rows;
   independent NEW heads 2c1e20 NEW :2950 FULL202B gate=[], 2c1ef0 NEW :2951
   FULL780B gate=[], 2c2200 NEW :2952 FULL1345B gate=[] fdivs=3, 2c2750
   NEW :2953 FULL961B gate=[] fdivs=7, 2c3390 NEW :2954 FULL110B gate=[],
   2c35f0 NEW :2955 FULL789B gate=[] intdivs=1 [@2c363a recorded-only],
   2c3ab0 NEW :2956 FULL64B gate=[] fdivs=2; weather chunks 2c394b/2c39da/
   2c3a15 owner-lines only NO I rows) + F s457 C2S-0x31 group (leg 859388
   HANDwin182B gate=[] PROGRESS-only interior JT label in dispatcher
   855e20, codec 21de90 GAPwin56B CONFIRM :1828 gate=[], factory stub
   235b16 HANDwin55B inside factory owner 234dd0 standing :1811 window-only,
   clock-set 2b9250 CONFIRM :2775 FULL59B gate=[], maker 22dbe0 owner-line
   only NO I row) -- all gate=[] this session. No layout change;
   existing ticket-gate structs stand. */

/* session-549 (threading) addition -- record only, no struct change.
   F s458 C2S type-0x1 group (leg 8569e3 HANDwin97B gate=[] PROGRESS-only
   interior JT label in dispatcher 855e20, codec 2319a0 NEW :2957 FULL76B
   gate=[] TRUE row, shared tail 21b0d0 GAPwin732B gate=[] PROGRESS-only
   CONFIRM, reply codec 21e720 GAPwin56B gate=[] PROGRESS-only head, factory
   stub 234f35 HANDwin85B inside factory owner 234dd0 standing :1811
   window-only, inline queued producer 868a8a HANDwin282B head inside S2C
   dispatcher owner 868780 standing :2146 window-only, maker 22bd10
   owner-line only NO I row) + J 17:12 4a4ee0 other-r9 births (callee chunk
   4a4ee0..4a4ef0 HANDwin256B gate=[] PROGRESS-only CONFIRM s547 (ii),
   parent 4a4d50 NEW :2958 FULL392B gate=[] TRUE row ind=2 bbox vcalls;
   @4a4eba instance STAYS DIV per J finding 3, zero mask position) -- all
   gate=[] this session. No layout change; existing ticket-gate structs
   stand. */
/* session-549 addendum (mid-session landing): E s391 prescription band --
   chunks 2c3d9e FULL26B / 2c3db8 FULL123B / 2c3e33 FULL39B / 2c3e5a FULL267B
   intdivs=1 [@2c3e8f recorded-only] / 2c3f65 FULL8B / 2c3ffd FULL221B fdivs=2 /
   2c40da FULL176B intdivs=1 [@2c40ef recorded-only] all gate=[] PROGRESS-only
   interior chunks inside 2c3d40 (live interiors E:4392-:4398, NO I rows);
   heads 2c4190 NEW :2959 FULL134B gate=[], 2c5a70 NEW :2960 FULL309B gate=[]
   (fall-through head; chunks 2c5ba5 FULL797B ind=3 / 2c5ec2 FULL1441B fdivs=6 /
   2c6463 FULL69B ind=2 all gate=[] PROGRESS-only interiors E:4401-:4403).
   No layout change. */

/* session-550 (threading) addition -- record only, no struct change.
   F s459 C2S type-0x2 group (leg 855fb0 HANDwin1214B gate=[] intdivs=8
   PROGRESS-only interior JT label in dispatcher 855e20, codec 2319f0
   GAPwin16B gate=[] PROGRESS-only owner=None, queued builder 237000 NEW
   :2961 FULL177B gate=[], reply maker 22b6e0 census PROGRESS-only FULL313B
   gate=[] intdivs=1 CONFLICTS:666 NO I row, factory stub 234f8e HANDwin128B
   gate=[] inside factory owner 234dd0 standing :1811 window-only) + J 17:17
   timer joins (266330 CONFIRM :1369 FULL378B gate=[], 2e7250 CONFIRM
   :2465 FULL855B gate=[], 8d23b0 CONFIRM :2454 FULL188B gate=[], maker
   22dbe0 NEW :2962 FULL145B gate=[], cursor getter 8af590 GAPwin24B gate=[]
   PROGRESS-only owner=None) + F s460 C2S type-0x3 group (leg 85646e
   HANDwin1185B gate=[] PROGRESS-only interior, codec 231a00 NEW :2963
   FULL80B gate=[], factory stub 23500e HANDwin64B window-only,
   tick-drain 8691f0 HANDwin139B window-only, reply maker 22bbe0 CONFIRM
   :1163 FULL294B gate=[]) + B 17:16/17:18 + J 17:20 slot-band/octree
   (488d20 NEW :2964 HEADROW57B/LOGICAL2033B gate=[], 8e9030 NEW :2965
   HEADROW55B/LOGICAL300B gate=[], 8e8e50 NEW :2966 FULL466B gate=[],
   8be660 NEW :2967 FULL203B gate=[], 8e9410 NEW :2968 FULL392B gate=[],
   8e9200 NEW :2969 HEADROW283B/LOGICAL528B gate=[]) + D s840/s841/s842
   (lightning head 2c88f0 NEW :2970 HEADROW20B gate=[], chunks 2c8904/
   2c898b/2c8a25/2c8a3e census PROGRESS-only gate=[], 50b330 CONFIRM :2325
   by citation, aa310 CONFIRM :217/:1330/:1485 by citation) + E s392 band
   (NEW heads 2c64b0 :2974 / 2c65d0 :2975 / 2c6620 :2976 / 2c7940 :2977 /
   2c8ce0 :2978 / 2c90d0 :2979 / 2ca3c0 :2980 / 2ca540 :2981 / 2ca6a0 :2982 /
   2cae40 :2983 / 2cb040 :2984 / 2cb1a0 :2985 / 2cb300 :2986 / 2cc690 :2987
   all gate=[], standing heads 2c6ba0 NEW :2988 FULL409B gate=[] ind=1 /
   2c9700 NEW :2989 HEADROW150B gate=[], CORRECTING chunks 2c6d39/2c7314/
   2c9796/2ca39c/2cac3a/2cae00 census PROGRESS-only gate=[]) + B 17:20
   depth-2 (1e6ed0 NEW :2971 FULL1508B gate=[], 66c580 NEW :2972 FULL93B gate=[];
   five standing _thread twins CONFIRM gate=[]) + H s323/s324 (576ed0 NEW
   FULL286B gate=[], flag leaves 17b2d0 GAPwin gate=[] PROGRESS-only,
   eight thread-object CONFIRMs of standing I twins incl. LOCK/UNLOCK
   pairs at 17cd90/17ce20/17d0a0 + LOCK/SIG at 17d580 -- see PROGRESS-I
   s550 (vii)) -- all gate=[] except the eight H-confirms noted. No layout
   change; existing ticket-gate structs stand. */

/* session-551 (threading) addition -- record only, no struct change.
   F s462 C2S type-0x5 group (leg 856a45 HANDwin103B gate=[] intdivs=0
   PROGRESS-only interior JT label in dispatcher 855e20, C2S codec 221c20
   GAPwin148B gate=[] PROGRESS-only owner=None SHARED-5 qword=5, S2C reply
   codec 21e7a0 GAPwin205B gate=[] PROGRESS-only owner=None SINGLE-home,
   reply maker 22c0d0 NEW :2990 FULL192B gate=[] intdivs=1, factory stub
   23507d HANDwin57B gate=[] ind=1 window-only inside factory owner 234dd0
   standing :1811, queued windows 78f846/790103 HANDwin gate=[] window-only
   inside owner 78c7a0) + B 17:32 subpass depth-2 (grid draw 6ae910 NEW
   :2991 FULL1465B gate=[] fdivs=4, overlay draw 1be220 CONFIRM standing
   :1258/:1789/:1790 FULL605B gate=[] ind=11) + E s393 definition-mesh band
   (NEW heads 2ce470 :2992 FULL1513B gate=[] / 2cfc50 :2993 FULL85B gate=[],
   CORRECTING chunks 2cdf43/2ce17c/2ce2f6/2ce456/2ceab4/2cee95 census
   PROGRESS-only gate=[], gap bodies 2cce50/2cd4c0/184ff0 owner=None
   record-only) + J 17:29 profiler CONFIRMs (66cbb0 :357 / 66d120 :358 /
   66c5e0 :2476 / 66c940 :362 / 6a9930 :2574 all gate=[], 5f1c10 head-row
   46B gate=[] PROGRESS-only beyond head) + D s844 settings CONFIRMs
   (278050/2782f0/8fd210 gate=[]) + H s325 (ticket primitive 174fb0 CONFIRM
   standing :963 gate=[LOCK@174fc3 SIG@174fdb], math leaf 17a260 CONFIRM
   standing :1389 gate=[], GAP leaves 1751b0/176060 GAPwin gate=[]
   PROGRESS-only) -- all gate=[] except the 174fb0 ticket-pair CONFIRM
   noted. No layout change; existing ticket-gate structs stand. */

/* session-551 addendum3 (threading) addition -- record only, no struct change.
   F s463 C2S type-0x6 group (leg 856aac HANDwin134B gate=[] intdivs=0
   PROGRESS-only interior JT label in dispatcher 855e20, codec 21e870
   GAPwin289B gate=[] PROGRESS-only owner=None SHARED-2 qword=2, reply
   maker 22c190 NEW :2994 FULL211B gate=[] intdivs=1, factory stub 2350ba
   HANDwin53B gate=[] window-only inside factory owner 234dd0, queued
   windows owner-lines only inside owners 7632d0/78c7a0) -- all gate=[].
   No layout change; existing ticket-gate structs stand. */
/* session553 (threading): D s845 settings-loader + F s464 C2S-0x7 + J 17:35 crosshair screened bodies are all gate=[] (ticket-free); no new struct layout is claimed here -- settings/clock field layouts remain D/J-owned (SYMBOLS-D:1192-:1206 / SYMBOLS-J:1369-:1370). Threading rows :2995-:3004 adopt the peer stems + -thread; zero lock delta on every leg. See PROGRESS-I session553. */
/* session554 (threading): D s846 getter-reliance bodies + F s465 host-0x8 group are gate=[]
   (ticket-free; the only ticket on these paths lives in callee 236ed0 :79/:1769, pre-existing).
   Rows :3008-:3009 adopt peer stems + -thread (xml_exchange_vec2f_fields / s2c_set_throwing_make_and_push);
   reply codec 21e9a0 HAND152B gate=[] is PROGRESS-only (F:705 parachute stem vs s465 throwing decode --
   stem held for owner/human correction, ptr_buf_gated_free precedent; do NOT mint until corrected).
   No layout change; existing ticket-gate structs stand. */
/* session555 (threading): F s466 S2C-0x4 group + H s327 eight re-verifications screened.
   Enqueue 6944a0 NEW :3010 FULL76B gate=[] (ticket lives in callee 236ed0 :79/:1769, pre-existing);
   leg 860206 HAND30B gate=[], codec 21e660 GAP60B gate=[], factory stub 229050 HAND59B gate=[]
   ind=1, inline window 240477 HAND62B gate=[] -- all PROGRESS-only (interior/GAP/window class,
   no I rows by design). Remove 23fe40 CONFIRM standing :574/:1476 FULL313B gate=[] intdivs=4.
   H s327 CONFIRMs all standing rows: 182970 FULL532B gate=[], 1889c0 chain396B gate=[],
   188f40 FULL219B gate=[], 189400 FULL25B gate=[], 1895d0 FULL39B gate=[], 189630 FULL163B gate=[];
   ticket turns 189280 (LOCK@1892b6/UNLOCK@189382, div inside hold) + 189760 (LOCK@18978f,
   tail-unlock E9) reproduce standing rows site-for-site. No layout change; existing ticket-gate
   structs stand. See PROGRESS-I session555. */
/* session556 (threading): B 17:47 timing source-ring group screened.
   66d4d0 NEW :3011 FULL98B gate=[] (slot0 scalar-deleting dtor, ticket-free on
   destroying thread; B/H own semantics + CONFLICTS:1661 settlement human's).
   CONFIRMs standing rows: 66cbb0 FULL1389B gate=[] intdivs=3 (source read div
   @66ce0b + append pair @66cf3d/@66cf96), 66d120 FULL934B gate=[] intdivs=3
   (@66d180/@66d1dc/@66d21f) fdivs=2, 898600 FULL3645B gate=[] 713 insns,
   6d30e0 FULL1906B gate=[] E8 66c5e0x20, 66c5e0 FULL195B gate=[] div @66c67d,
   8b0ba0 FULL175B gate=[] div @8b0bc7, 1acca0 FULL401B LOCK@1accd8 + time_ns x2
   (standing correctly-scoped turn :1316). No layout change; existing ring/ticket
   structs stand. See PROGRESS-I session556. */

/* session557 (threading): F s467 S2C-0x3 group + E s397 heads screened.
   Codec 21e510 NEW :3012 FULL330B gate=[] (ticket inside attach 1ac6a0 :216,
   not here; F owns 0x3 semantics). Leg 860180 HAND129B gate=[], factory stub
   229007 HAND68B gate=[], sibling window 85f11f HAND118B gate=[] -- PROGRESS-only
   (interior/window class, no I rows by design). CONFIRMs standing rows:
   23fa20 FULL379B gate=[] intdivs=3, 1ac6a0 FULL266B paired ticket,
   17b450 FULL70B gate=[], 8eca40 FULL211B gate=[], 1889c0 FULL131B gate=[];
   E s397 heads 2eec20 FULL49B/2ef8a0 FULL331B/2efde0 FULL75B/2ed860 FULL26B
   head-rows gate=[] (logical extents owned by G/B/I rows, PROGRESS-only).
   No layout change; existing ticket-gate structs stand. See PROGRESS-I session557. */

/* session558 (threading stand-down screen): F s468 S2C-0x1 group + H s328
   network eight + E s398 heads screened (screen558.py). NEW TRUE-begin twins
   minted: codec 21dc30 FULL50B gate=[] E8 {1889c0x1}+E9-tail; maker 22b6e0
   FULL313B gate=[] intdiv@22b7de E8x6; close-notify 18afc0 ENTRY-row 139B
   3-frag chain gate=[] E8 {189a70x1,8db390x1}. CONFIRMs on standing rows:
   enqueue 6945b0 :2383, query 189b80, markfail 18a010, teardown 18a580,
   create 18ae40, remove 18b050, hosttick 18bbc0, mutexdtor 18c310, str16
   1889c0. HAND/record-only: leg 85f80f gate=[], factory stub 228d66.
   No struct change. */

/* session559 (2026-12-10 17:57 UTC, worker-I threading): comment-only block,
   no struct change. B 17:54 timing source-ring settler CONFIRMs standing
   :357/:358/:2475/:2476 (6d30e0 pusher FULL gate=[], 66c5e0 append
   FULL gate=[] div @66c67d, 66cbb0 read FULL gate=[] divs @66ce0b/
   cf3d/cf96, 66d120 slot3 FULL gate=[] divs @66d180/d1dc -- read divs
   JOINED mask batch by B, threading takes NO mask position; zero
   ticket held in all four bodies). F s469 S2C-0xd group: leg HAND +
   codec GAP confirm-only + factory stub HAND record-only + TWO NEW
   twins minted SYMBOLS-I :3016 (77d860 FULL gate=[], E:640 stem) +
   :3017 (22ce80 FULL gate=[], F:59 stem). No layout recovered. */

/* session560 (2026-12-10 17:59 UTC, worker-I threading): comment-only block,
   no struct change. E s399 band 2f8d40..3013c0 screened PROGRESS-only:
   8 CORRECTING chains head+legs ticket-free (screen560.py direct-E8
   census: 2fbc90/2fbe90/2fc880/2fd4e0/2fdbc0/2fe790/2fea50/300e60
   heads gate=[] whole-row + logical-union windows gate=[]; divs are
   ring-cap divisor sites recorded not joined, B owns mask semantics);
   2 NOENTRY gap windows ticket-free record-only (2f9320/2f9f20);
   D s848 vorbis 0c7940 CONFIRM standing I row (gate=[]). Zero new
   SYMBOLS-I rows (all chain heads already rowed peer/standing or
   split-continuation class per s537+ discipline). No layout recovered. */

/* session561 (2026-12-10 18:01 UTC, worker-I threading): comment-only block,
   no struct change. B 18:00 sibling-ring appenders CONFIRM standing I rows
   (8a9850 :3003 / 8a9260 :3007 FULL522B/519B gate=[]; divs @8a99d7/@8a9a15/
   @8a93e4/@8a9422 ring divisors recorded not joined -- B/J own mask terms;
   8c7760 :3002 birth CONFIRM; 8e2260 :1713 / 8e7fa0 :1758 21B stub head-rows
   CONFIRM, full-body legs ride B REA quote). H s329 network eight CONFIRM
   standing I rows (18c650 ticket-pairs reproduce on :1305/:1590/:1768;
   18dfa0/18dfc0/18e060/18e090/18e110/18e1a0/18e2a0 gate=[] -- retire-_thread
   gloss settlements are H/human's, no I row moved). J 18:02 seven makers:
   5 CONFIRM (:3017/:2990/:2994/:516/:517 gate=[]) + 2 NEW-thread twins
   minted (22cdc0/22d780 FULL, gate=[]). No layout recovered. */

/* session562 (threading): F s470 S2C-0xe apply body @0x14077d4c0 FULL913B
   whole-row censused gate=[] (direct-E8; slot+0xf0/f8 vcalls ind=11
   class-pending). No new struct claimed; layout facts ride F s470. */
/* session563: threading lane stands CLOSED; generation 15:51:56 holds on disk
   (REJECTED 8f86f8b3.../CONFLICTS f45bf934...), I warnings exactly the four
   standing lines live (:1735/:1794/:2915/:2916) + on-disk pair. E s401 band
   heads 302620/302ba0/303090/304520/304770 + H s330 four all gate=[] on
   whole-logical/head censuses (direct-E8 only; indirect legs class-pending);
   already-rowed bodies mint nothing. No struct change. */
/* session564 (threading): F s471 S2C-0xf delegate body @0x14077c490 LOGICAL
   917B censused gate=[] (direct-E8; slot vcalls ind=4 class-pending).
   No new struct claimed; layout facts ride F s471/J 18:08. */
/* session565 (threading): F s472 S2C-0x10 maker @0x14022cb70 FULL200B +
   delegate @0x14077c830 LOGICAL311B + apply-tail @0x1407690f0 FULL579B +
   H s331 cone-twist @0x1401a64c0 FULL312B all censused gate=[] (direct-E8
   only; indirect legs class-pending). No new struct claimed; layout facts
   ride F s472/J 18:14/E:643/H s331. */
/* session567 (threading): F s473 S2C-0x11 delegate body @0x14077c970 FULL770B
   censused gate=[] (direct-E8; slot vcalls ind=2 class-pending).
   No new struct claimed; layout facts ride F s473/J 18:20. */
/* session568 (threading): F s474 S2C-0x12 delegate @0x14077cc80 LOGICAL694B
   + maker @0x14022cc40 FULL210B censused gate=[] (direct-E8; slot vcall
   ind=1 class-pending). No new struct claimed; layout facts ride F s474/J:1388. */
/* session569 (threading): F s475 S2C-0x13 delegate @0x14077cf40 FULL310B
   + maker @0x14022cd20 FULL148B censused gate=[] (direct-E8; ind=0 both).
   No new struct claimed; layout facts ride F s475. */
/* session570 (threading): B 18:28 ring1 group (393c80/2e7250/394140) +
   D s852 WAV/decoder group (193960/1a9550/0cb460/27e6e0/1a9890)
   CONFIRM-censused gate=[] on standing rows. No new struct claimed. */
/* session571 (threading): F s476 S2C-0x14 delegate @0x14077bd80 FULL1141B
   + maker @0x14022c9e0 FULL218B censused gate=[] (direct-E8; delegate
   ind=5 vcalls class-pending, maker ind=0) + H s333 six CONFIRM-censused
   gate=[] on standing rows. No new struct claimed; layout facts ride
   F s476/J 18:30. */
/* session572 (threading): F s477 S2C-0x15 delegate @0x14077c200 FULL644B
   + maker @0x14022cac0 FULL173B censused gate=[] (direct-E8; delegate
   ind=3 vcalls class-pending, maker ind=0) + D s853 six CONFIRM-censused
   gate=[]/ticket-turn on standing rows + E s406 band 14 standing heads
   CONFIRM-censused gate=[] + 3 E-owned heads (314720/315d50/316bb0)
   minted gate=[]. No new struct claimed; layout facts ride F s477/D s853/E s406. */
/* session573 (threading): J 18:35 ring1-adjudication group (393c80/
   393b10/394140/38bde0/2e7250/38ba70) CONFIRM-censused gate=[] on
   standing rows + H s334 UGC cluster (1c36c0 CONFIRM standing :356
   gate=[]; 1c3730/1c37b0 minted gate=[] direct-E8, Steam fnptr legs
   class-pending; 1c36f0 LABEL no-.pdata PROGRESS-only). No new struct
   claimed; layout facts ride J 18:35/H s334. */
/* session574 (threading): F s478 wire-0x16 delegate @0x140779460 LOGICAL453B
   (3-frag 114/233/106) minted gate=[] direct-E8 (vcalls ind=4 class-pending)
   + leg 86081a HAND + codec 21e7a0 GAP HAND + factory 22915c HAND record-only
   + maker 22c0d0 CONFIRM standing :2990 gate=[] + E s407 band RECORD-ONLY
   censused gate=[] (no mint, lane call pending per E) + C 18:38 tail 637740
   HAND record-only gate=[]. No new struct claimed; layout facts ride F s478/E s407. */
/* session575 (threading): F s479 wire-0x17 delegate @0x14077d080 LOGICAL852B
   (40B head-frag; sole ret @0x14077d3d4) screen gate=[] direct-E8, intdivs=1
   {@0x14077d0f4 div esi ring-index} (vcalls ind=4 class-pending) -- screen
   PROGRESS-only, NO mint (F:173 row stands; fragment-class head) + leg 860845
   HAND + codec 21e870 GAP HAND + factory 22919c HAND + shared-tail 228dae
   HAND record-only gate=[] + maker 22c190 CONFIRM standing :2994 gate=[] +
   C 18:41 twin 666370 HAND record-only gate=[]. No new struct claimed. */
/* session576 (threading): D s854 audio group (288f40/288f80/28a530/
   28c750/28d0e0 minted gate=[] direct-E8, unrowed TRUE begins) + chunk
   rows b290/c06c/ff49 LABEL-D record-only (fallthrough tails of
   28b210/28bfd0/28ff10) + E s408 band RECORD-ONLY censused gate=[]
   (chains A-D legs + unowned singles 3239a0/323cc0/324320, no mint,
   lane call pending per E) + H s335 crash cluster CONFIRM standing
   rows gate=[] (accessor/init-union/dump/payload/send). No new struct
   claimed; layout facts ride D s854/E s408/H s335. */
/* session577 (threading): F s480 wire-0x18 delegate @0x14077d3e0 TRUE FULL215B
   minted gate=[] direct-E8 (sender-dual-search divs recorded-not-joined)
   + leg 860893 HAND + codec 21e9a0 GAP HAND + factory 2291d5 HAND record-only
   + maker 22c270 CONFIRM standing :3009 gate=[]; F s481 wire-0x19 delegate
   @0x14077ac70 LOGICAL488B (106B head-frag) minted gate=[] direct-E8
   + maker 22c320 TRUE FULL262B minted gate=[] + leg 8608b5 HAND + codec
   21ea40 GAP HAND + factory 229212 HAND + shared-tail 228dae HAND record-only;
   D s855 lifecycle CONFIRM windows gate=[]/ticket shapes (init/teardown/subchan
   carry standing rows) + chunk LABEL rows record-only; E s409 band RECORD-ONLY
   censused gate=[] (owned heads + 3253a0 + NOENTRY gaps + legs + clique, no
   mint, lane call pending per E). No new struct claimed; layout facts ride
   F s480/s481/J 18:52/D s855/E s409. */
/* session578 (threading): H s336 mm_ui_element pool horse-checked --
   df6d0 slot0 dtor CONFIRM no prior I row (gate=[] FULL43B) + df950/
   dfb20/dfd90/dfe60/dff30 CONFIRM standing :1471/:1472/:2388/:2389/:2390
   gate=[] (slot6/7/8 whole-row; slot4/5 head-window of 3-frag logicals);
   J 18:55 delegate 77ac70 ring screen CONFIRM standing :3048 gate=[]
   (all 3 divs STAY DIV per J). One SYMBOLS-I correction appended
   (:3050 dfe60 slot7 forward->reverse adjective, first-party verified;
   census facts unchanged). No new struct claimed; layout facts ride
   H s336/J 18:55. */
/* session579 (threading): F s482 S2C-0x1a group HELD-CLOSED --
   leg 86093b/codec 21ec00/factory 22925b/shared-tail 228dae
   HAND-window gate=[] record-only (JT-interior/GAP-owner class);
   delegate 77ae60 TRUE-begin LOGICAL360B gate=[] MINTED :3051 +
   maker 22c430 TRUE FULL269B gate=[] MINTED :3052; D s856
   hash-semantics group: b5c0/b210/a610/bfd0/c390 CONFIRM standing
   rows (b210 D-rowed, no I row) + erase 8d1dd0 TRUE FULL194B
   gate=[] MINTED :3053 (main-thread lock-free, no cross-thread
   remover proven). D s857 aux-slot census: no new bodies (standing
   :935/:1141 rows). No new struct claimed; layout facts ride
   F s482/D s856/D s857. */
/* session580 (threading): J 18:56 ring-side discharge screened --
   ctor 28b0c0 CONFIRM standing :1011 FULL222B gate=[] + create-tail
   grower window in 28b2e0 CONFIRM standing :360 gate=[] + clear
   8d1ea0 CONFIRM standing :2658 FULL130B gate=[] + resize 8e14a0
   CONFIRM standing :1843 HEADROW21B gate=[]; remove 28b210 TRUE-begin
   LOGICAL206B gate=[] MINTED :3054 (interior frag heads record-only);
   erase 8d1dd0 CONFIRM standing :3053 FULL194B gate=[] + CORRECTION
   :3055 (two E8 callers @28b2b9/@28bd77, first-party verified);
   update 28b5c0 CONFIRM :425 FULL2049B gate=[]; bfd0 CONFIRM :232
   (HEADROW156B + LOGICAL476B gate=[] intdiv @28c0b4 recorded);
   routing 28a610 CONFIRM :233/:858 FULL897B ticket-window;
   H s336 pool df6d0/df950/dfb20/dfd90/dfe60/dff30 CONFIRM per s578
   (children-ring divs recorded-not-joined per J). No new struct
   claimed; layout facts (positional header ctor-zero + max(2cap,0x20)
   grower + clear-to-empty) ride J 18:56 (2b)/D s856. */

/* session581 (threading): F s483 S2C-0x1b group screened -- maker
   22c540 gate=[] FULL234B (mint :3056, adopts E:932 stem + -thread;
   div @22c60c recorded-not-joined); delegate 77b430 CONFIRM :2633
   FULL858B gate=[] (divs @77b495/@77b4f4 recorded-not-joined);
   leg 860a4c HAND106 + codec 21ee90 GAPwin410 owner=None + factory
   2292a4 HAND56 + shared-tail 228dae HAND114 + ctor 21ee60 GAPwin43
   all gate=[] roster-only (interior/GAP classes carry NO I rows).
   H s337 five bodies CONFIRM standing (:2814/:2501/:2393-:2394/
   :2387); 1e0200 :2391 overlay->search CORRECTION :3057 first-party
   verified (ascending inc/jb walk, no descending loop). No new
   struct claimed; carrier layouts ride F s483/E:932/H s337 rows. */

/* session582 (threading): F s484 S2C-0x1c group screened -- maker
   22c630 gate=[] FULL236B (mint :3058, adopts E:934 stem + -thread;
   div @22c6fc recorded-not-joined); delegate 77b790 CONFIRM :2634
   LOGICAL660B gate=[] (divs @77b7bb/@77b82c recorded-not-joined);
   leg 860abb HAND106 + codec 21ee90 GAPwin410 owner=None + factory
   2292e1 HAND56 + shared-tail 228dae HAND114 all gate=[] roster-only
   (interior/GAP classes carry NO I rows). E s411 band spot bodies
   32af10/32b0a0/32b570/32b800 all gate=[] RECORD-ONLY (no I rows
   by E record-only discipline). No new struct claimed; carrier
   layouts ride F s484/E:934/J 19:08 rows. */

/* session583 (threading): no new struct -- J 19:10/B 19:05 5618d0
   particle_spawner_leg gate=[] FULL4462B ticket-screen (CONFIRM-only,
   peer-rowed head, NO I row minted per s582 (3) discipline; standing
   I :250 audio_ring_emitter_update @563f40 untouched). Ring layout
   owned by B/J rows. No layout change. */

/* session584 (threading): F s485 S2C-0x1d group screened -- maker
   22c720 gate=[] FULL242B (mint :3059, adopts E:936 stem + -thread;
   div @22c7f2 recorded-not-joined); delegate 77ba30 CONFIRM :2624
   FULL264B gate=[] (divs @77ba65/@77bad1 recorded-not-joined);
   leg 860b2a HAND104 + codec 21ee90 GAPwin410 owner=None + factory
   22931e HAND56 + shared-tail 228dae HAND114 all gate=[] roster-only
   (interior/GAP classes carry NO I rows). H s338 six bodies CONFIRM
   standing (:617/:1503/:1504/:219/:2502) + 1e0f70 head-census only
   (NO I row, C/H-vs-D pool row). E s412 five spot heads gate=[]
   RECORD-ONLY (no I rows by E record-only discipline). No new
   struct claimed; carrier layouts ride F s485/E:936/J 19:12 rows. */

/* session585 (2026-12-10 19:14 UTC): queued s584 stand-down protocol discharged.
   REJECTED.txt/CONFLICTS.md still the 18:49:13 generation byte-identical (md5s a70f7a48.../e4e36609...);
   live stderr 561 lines (12 new SYMBOLS-D outside-.text dll lines, zero I delta).
   Bounded peer-tail scan: A 19:12 + J 21:14 genuinely new (screened below); C 19:11/G 19:11/K s640
   hygiene/standing carries disposed by fresh reads; B 19:05/D s859/E s412/F s485/H s338 byte-identical
   carries per s584. A-19:12 six addresses (4c1d20/1689f0/097a10/6ac620/6b0c60/60ac90) are ALL
   interior-frag heads of owned .pdata parents (4c1cd0/168893/097a00/6aa040/6b0b10/60ac80) -- gate=[]
   on every HEADROW head-window census, ZERO I rows (interior discipline, s529/s537 precedents);
   J-21:14 vec3/tick re-reads carry no new ring body (J owns verdicts). ZERO new SYMBOLS-I rows;
   threading lane stays CLOSED. */

/* session586 (2026-12-10 ~19:2x UTC): queued s585 stand-down protocol discharged.
   REJECTED.txt/CONFLICTS.md still the 18:49:13 generation byte-identical (md5s a70f7a48.../e4e36609...);
   live stderr 591 lines (D s861 30 dll rows vs s585's 561, zero I delta; I warnings exactly
   :1735/:1794/:2915/:2916). Bounded peer-tail scan: F s486 + B 19:13 + E s413 genuinely new
   (screened below); C 19:14 hygiene (queue set-identical) + G 19:11/K s641 standing disposed
   by fresh reads; A 18:58/19:12, D s859/s861, H s338, J 21:14 carries per s585. F s486
   S2C-0x1f group (leg 860b97 HAND93 + codec 21f030 GAPwin360 owner=None + factory 22935b HAND52
   + shared-tail 228dae HAND114 all gate=[] roster-only -- interior/GAP classes carry NO I
   rows; delegate 77bb40 CONFIRM standing :2635 + sibling-head 77bca0 CONFIRM :2636 head-window,
   both gate=[]; maker 22c900 TRUE FULL220B gate=[] MINTED SYMBOLS-I:3060 adopting E:940).
   B 19:13 helper heads 5e5820 (2101B gate=[]) + 5641d0 (136B gate=[]) screened, zero lane call;
   563f40 standing :250 by citation. E s413 spots 32d300 (12B)/32d380/32d590 gate=[]
   RECORD-ONLY (NOENTRY 32d490 not censused). No new struct claimed; carrier layouts ride
   F s486/E:940 rows. Threading lane stays CLOSED. */

/* session587 (2026-12-10 ~19:35 UTC): queued s586 stand-down protocol discharged.
   REJECTED.txt/CONFLICTS.md still the 18:49:13 generation byte-identical (md5s a70f7a48.../e4e36609...);
   live stderr 591 lines byte-identical to s586 post (md5 900a6f6c... both runs via --check);
   I warnings exactly :1735/:1794/:2915/:2916. Bounded peer-tail scan: F s487 + H s339
   genuinely new (screened below); A 19:17 (server64-only, 0 SYMBOLS-A appends) + C 19:16
   (31,729,745-byte entry, 0 rows) + G 19:16 (0 G appends; its "stale-9 go-away" verdict
   DISAGREES first-hand: fresh --check this session still stale-9 (symbols.txt +
   CONFLICTS.md + TYPES-A/B/D/E/F/H/I.h) and on-disk generation byte-identical -- zero I
   weight either way, G lane check artifact not chased) + K s642 standing + D s861
   (dll-export batch, outside-.text class, zero I weight) disposed by fresh reads/citation.
   F s487 S2C-0x1e group (leg 860bf9 HAND97 + codec 21f030 GAPwin360 owner=None + factory
   229394 HAND52 + shared-tail 228dae HAND114 all gate=[] roster-only -- interior/GAP classes
   carry NO I rows; delegate 77bca0 CONFIRM standing :2636 FULL222B gate=[];
   maker 22c820 TRUE FULL224B gate=[] screened PROGRESS-only -- zero I rows: already-rowed
   by E:938 as s2c_set_vehicle_battery_level_make_and_push (maker CARRIER adoption is
   E-owned here; 22c900/22c630/22c720 mint precedents do NOT transfer -- screen classes
   differ: 22c820's only pre-existing row is its owner's own stem, gun/battery/gun-twin
   mates already have I twins, battery maker has none by this session's recorded call;
   reopen only on a handed whole-row join/ticket site). H s339 six bodies CONFIRM-by-citation
   only (1e4360 :2503 / 1e5190 :2709 / 1e52e0 :2725 / 1e6ed0 :2971 standing _thread rows
   concurred by H's fresh sync verdicts retiring the suffixes; 1e55d0 + 1e74e0 zero-I-row by
   H's fresh verdicts, no ticket site handed -- mint nothing). ZERO new SYMBOLS-I rows
   minted this session; threading lane stays CLOSED. Carried note (s585 carry, unchanged):
   live exported TYPES-I.h byte-identity check skipped this session (G 19:16 measured
   461520/455031 DIFF at its window, stale regardless). */

/* session588 (2026-12-10 ~19:22 UTC): queued s587 stand-down protocol discharged.
   REJECTED.txt/CONFLICTS.md still the 18:49:13 generation byte-identical (md5s a70f7a48.../e4e36609...);
   live stderr 591 lines byte-identical to s587 post (md5 900a6f6c... both runs via --check);
   I warnings exactly :1735/:1794/:2915/:2916. Bounded peer-tail scan: E s414 genuinely
   new (screened below); B 19:24 idle-dynamic (checkpoint readbacks + sweep parity,
   0 appends) + C 19:19 hygiene (578=578 set-identical, 0 C rows) + G 19:19 sess631
   standing (0 G appends; 18:49:13 fold + stale-9 reconfirmed there, concurring s587
   first-hand -- the s587 G-verdict-conflict note is now CORROBORATED, zero I weight) +
   K s643 standing (rolled I s587 zero-row session explicitly) disposed by fresh
   reads/citation. A 19:17 / D s861 / F s487 / H s339 / J 19:13 tails byte-identical
   carries per s587 citations. E s414 band 32d888..32deb0 RECORD-ONLY screened
   PROGRESS-only, zero mints: legs 32d888 (508B)/32da84 (23B) are interior spans of the
   owned 32d700 body (NEVER mint interiors); TRUE heads 32daa0 (502B)/32dca0 (520B)/
   32deb0 (1306B) carry zero I rows, no lane claim, no handed ticket site -- all five
   whole-row censuses gate=[] (direct-E8; indirect legs class-pending); divs @32d9d0/
   @32dae6/@32dbd4 recorded-not-joined (E/J/human masking call). Census caveats (linear
   capstone sweep class): 32daa0 ret @32dc74 IS in-span (epilogue @32dc64; E s414's
   "no ret in span" is its grep phrasing -- the census ret stands, no gate change);
   32deb0 E8 0x140097910x9 in the linear sweep are immediate-byte phantoms per E s414
   dump-walk, do NOT cite as calls. ZERO new SYMBOLS-I rows minted; threading lane
   stays CLOSED. Carried note (s585 carry, unchanged): live exported TYPES-I.h
   byte-identity check skipped (stale regardless). */

/* session589 (2026-12-10 ~19:25 UTC): queued s588 stand-down protocol discharged.
   REJECTED.txt/CONFLICTS.md still the 18:49:13 generation byte-identical (md5s a70f7a48.../e4e36609...);
   live stderr 591 lines byte-identical to s588 post (md5 900a6f6c... both); I warnings
   exactly :1735/:1794/:2915/:2916. Bounded peer-tail scan: F s488 + E s415 genuinely
   new (screened below); H s340 six CONFIRM-only (all six already standing-I-rowed);
   A 19:21 server64 env+0x668 / B 19:26 idle-dynamic / C 19:21 hygiene / D s863 #30/#43
   housing / G 19:19 sess631 carry / J 19:19 grower-negative / K s645 standing disposed
   by fresh reads/citation. F s488 wire-0x20 group PROGRESS-only/record-only: delegate
   77afd0 (1113B TRUE, gate=[], divs @77b025/@77b085/@77b0e4 recorded-not-joined) +
   leg 8609c3 HANDwin interior of dispatcher 85f6a0 + codec 221d90 (377B TRUE-owner,
   gate=[], helper 21d3f0x1) + helper 21d3f0 (standing I :1852 owns the head -- NO new
   row; :1852 "_thread" suffix is a naming carry, census facts stand) + ctor 221d50
   GAP-entry + factory 22a3e2 stub interiors -- zero I rows minted (no handed ticket
   site; HAND/GAP roster-only + delegate-join classes). E s415 band 33b34a..33cc90
   RECORD-ONLY screened PROGRESS-only, zero mints: 11 sampled legs of owned bodies
   33b300/33b480/33b700/33bb40/33c1d0/33c930 (NEVER mint interiors; gate=[] throughout,
   direct-E8) + 2 NOENTRY gap spot-checks 33b620/33c190 -- divs @33b375/@33b513/529/
   53e/57f/@33b727/@33b632 recorded-not-joined (E/J/human masking call; census caveat:
   linear sweep shows 4 div edi in 33b4cf leg vs E s415's 3 named -- +1 @33b53e
   recorded, E owns the gloss, no gate change). H s340 pool CONFIRM-only: 1e7ce0
   (:717) / 1e7ec0 (:501/:1661) / 1ec260 (:673) / 1eec30 (:349) / 1eedc0 (:330) /
   1f0220 (:80/:91) all gate/div censuses reproduced first-party (1f0220 three-ticket
   gate stands; _thread suffix retirements are owner-lane naming calls, facts
   unchanged). ZERO new SYMBOLS-I rows minted; threading lane stays CLOSED. Carried
   note (s585 carry, unchanged): live exported TYPES-I.h byte-identity check skipped
   (stale regardless). */

/* session590 (2026-12-10 ~19:26 UTC): queued s589 stand-down protocol discharged.
   REJECTED.txt/CONFLICTS.md still the 18:49:13 generation byte-identical (md5s a70f7a48.../e4e36609...);
   live stderr 591 lines md5 900a6f6c...; I warnings exactly :1735/:1794/:2915/:2916 (live + on-disk).
   Bounded peer-tail scan: NO genuinely-new stormworks64 body landed since s589's sweep.
   B 19:25 idle-dynamic duplicate (out-of-order append after B 19:26; checkpoint readbacks x12
   identical + sweep parity 1515/1301/812 identical, 0 appends -- fresh read, nothing censused);
   C 19:25 hygiene re-run (queue set-identical 577=577 vs 19:22 snapshot modulo seven union-header
   +2 lines localised to F/J 19:23/19:22 appends; 0 SYMBOLS-C rows -- fresh read, nothing censused);
   D s864 crash.dmp parse (build-mismatched Wine AV-read: dump exe ts 0x69f06d34/size 0xd89000 !=
   shipped ts 0x6b0b0b98/SizeOfImage 0xd8f000, Information[1]=-1, zero OpenAL returns on fault
   thread -- NOT cited as evidence for/against any fix; shipped audio integrity clean 887 files
   786 stereo/95 mono; SYMBOLS-D unchanged 1307 lines, fault owner 0x14074c470 deliberately NOT
   minted by D -- threading records no position, mints nothing); G 19:24 sess632 standing (c)
   re-check (still stale-10, counters 11166/10302/2769/32/591, 480th census zero, patch-liveness
   byte-identical -- fresh read, nothing censused). A 19:21 / E s415 / F s488 / H s340 / J 19:19 /
   K s645 byte-identical carries per s589 (no new body section). Pins+controls reproduce s589
   site-for-site (CTRL/PIN 18-line block byte-identical, verified programmatically). ZERO new
   SYMBOLS-I rows minted; threading lane stays CLOSED. Carried note (s585 carry, unchanged):
   live exported TYPES-I.h byte-identity check skipped (stale regardless). */

/* session591 (2026-12-10 ~19:31 UTC): queued s590 protocol discharged with ONE warranted
   screen group (F s489 + J 19:28 wire-0x21 delegate first-party) + E s416 band record-only.
   REJECTED.txt/CONFLICTS.md still the 18:49:13 generation byte-identical (md5s a70f7a48.../e4e36609...);
   live stderr 591 lines md5 900a6f6c...; I warnings exactly :1735/:1794/:2915/:2916 (live + on-disk);
   NEW :3061 row (781800 delegate TRUE FULL230B gate=[]) introduces zero new I warnings (post stderr
   byte-identical, conflicts 2769->2770 = J-vs-I twin formalizing). F s489 wire-0x21 group: leg 864403
   HAND30B interior gate=[] roster-only + codec 21e9a0 GAPwin152B SHARED-2 gate=[] roster-only +
   factory stub 22aa66 HAND60B interior gate=[] roster-only (ind=1) + delegate 781800 TRUE FULL230B
   gate=[] intdivs=1 {@781835 div [r11+0x1e0]} MINTED :3061 (first-I-census, J:1408 stem + -thread;
   sole E8 @86441b; sender-ring prev-byte/state+tail-store) + maker 22f910 CONFIRM standing :486
   FULL174B gate=[] intdivs=1 {@22f99e div r8d} + shared-tail head 228dae HAND114B gate=[] roster-only
   (intdivs=1 {@228ded div r8d}; ind=1). J 19:28 findings 1-3 concurred (validation 1374/1404 on-afl +
   30 .pdata-gap exact; delegate/maker rings STAY-KNOWN, no position). E s416 band 33cc90..33d330
   RECORD-ONLY: heads 33cc90/33cd70/33cf20 whole-row CONFIRM-only (peer-rowed G:1920/:2035/:1980,
   gate=[] each, zero I rows) + legs 33ccb5/33cd5e/33cda8/33cf15/33cf55/33d02b HAND gate=[] NEVER mint
   (33cf55 calls 178d90 x1 standing :I-double_mat3x4_multiply_thread-class; sighted only) + closes
   33d050 CONFIRM standing :1112 FULL735B gate=[] intdivs=1 {@33d226 div r8d} + 33d330 CONFIRM
   peer-rowed G:1998 FULL348B gate=[] fdivs=1 {@33d45f divss} + 33d490 CONFIRM peer-rowed G:1921
   FULL171B gate=[] + NOENTRY stubs 33d540/33d570/33d5a0 HAND33B gate=[] record-only (tail-jmp to
   E-owned s208 907380/9074f0/907660; G-table handoff). B 19:28 / C 19:28 / K s646 disposed by
   fresh-read citation (zero stormworks64 threading bodies). Pins+controls reproduce s590
   site-for-site (CTRL/PIN 15-line block byte-identical, verified programmatically). ONE new
   SYMBOLS-I row minted (:3061 delegate-781800); threading lane stays CLOSED. Carried note
   (s585 carry, unchanged): live exported TYPES-I.h byte-identity check skipped (stale regardless). */

// session592 (threading lane spot-check, 2026-12-10): generation still 18:49:13
// (REJECTED a70f7a48/CONFLICTS e4e36609 held at open, screen, and close; live stderr
// 591 lines md5 900a6f6c byte-identical pre==post). Two own-row CORRECTION appends only
// (SYMBOLS-I :3062 fs_list_directory_thread hold-shape refutation + :3063 fs_read_bin_file
// 184de0->17dd50 inflate-leg refutation; both H s341-flagged, first-party verified via
// address-ordered call listing in session592/screen592.py). Zero new bodies minted:
// F s490 delegate 77a9d0 censused PROGRESS-only (FULL277B gate=[]) absent a J/F delegate
// mint (s589 (1) no-join class); E s417 legs/gaps RECORD-ONLY. No struct change.
// session593 (threading lane spot-check, 2026-12-10): generation still 18:49:13
// (REJECTED a70f7a48/CONFLICTS e4e36609 held at open, screen, and close; live stderr
// 591 lines md5 900a6f6c byte-identical pre==post). ZERO SYMBOLS-I appends this session:
// F s491 codec 225020 censused PROGRESS-only roster (TRUE FULL212B gate=[], E:609 carrier
// + F:1265 landed, s589 (1) TRUE-codec class -- no twin mint); delegate 782f80 CONFIRM
// standing :2046 + maker 22fe80 CONFIRM standing :530; E s418 band legs/gaps RECORD-ONLY,
// head 33fda0 CONFIRM standing :1208 logical1612B, close 340410 CONFIRM peer-rowed G:2001.
// No struct change.
// session594 (threading lane spot-check, 2026-12-10): generation still 18:49:13
// (REJECTED a70f7a48/CONFLICTS e4e36609 held at open, screen, and close; live stderr
// 591 lines md5 900a6f6c byte-identical pre==post). ZERO SYMBOLS-I appends this session:
// B/C/G/K/J/D post-s593 sections disposed by fresh-read citation (zero new threading
// bodies); D s866/s867 exe targets 1a9550/193960 already CONFIRMed gate=[] s572 (2).
// Controls/pins reproduce s593 site-for-site (16-line CTRL/PIN block byte-identical).
// No struct change.
// session595 (threading lane screen, 2026-12-10): F s492 wire-0x27 FULL walk
// screened HAND/FULL (leg 8646a9 HAND66B gate=[], delegate 7832f0 LOGICAL290B
// gate=[] intdiv @783365, codec 21fde0 HAND107B gate=[], factory stub
// 22ac88 HAND54B gate=[], maker 22ff70 FULL166B gate=[]); E s419 band
// 340920..341530 legs RECORD-ONLY gate=[], close 341530 FULL92B gate=[].
// ZERO SYMBOLS-I appends (standing :2218/:1516 rows consulted; mints held per
// owner discipline). No struct change.
// session596 (threading lane screen, 2026-12-10): F s493 wire-0x28 FULL walk
// screened (leg 8646f0 HAND188B gate=[], codec 225240 FULL193B gate=[],
// delegate 783420 FULL39B gate=[], maker 230020 FULL257B gate=[] div
// @230103, factory 22acc3 HAND77B gate=[], shared-tail 228dae HAND114B
// gate=[] div @228ded); E s420 band 341530..342a20 (head FULL92B gate=[],
// legs 34158c FULL4879B + 34289b FULL387B RECORD-ONLY gate=[], close 342a20
// FULL2368B gate=[]). FIVE SYMBOLS-I CORRECTION appends only (:3064-:3068,
// H s342 short-turn refutations at 1f1ce0/1f1fa0/1f2d60/1f2e60/1f3300,
// :3062-precedent class; names kept as filing history, no struct change).
// session597 (threading lane screen, 2026-12-10): queued s596 protocol
// discharged at the 18:49:13 generation hold (REJECTED a70f7a48/CONFLICTS
// e4e36609 held at open, screen, and close). ONE SYMBOLS-I CORRECTION
// append (:3069, H s343 short-turn refutation at 1f3570; I:82 buffer-form
// refuted, I:93 name kept filing history, :3062-precedent class). H s343
// fs pool :552-:557 remainder CONFIRMed standing rows first-party (1f37a0
// gate=[], 1f3910 gate=[], 1f3a80/1f3c20 short-turn :2234/:2235 stand,
// 1f3e90 gate=[] ind=1 IAT leg). Controls/pins reproduce s596 site-for-site
// (19-line CTRL/PIN prefix byte-identical). No struct change.
// session598 (threading lane screen, 2026-12-10): F s494 wire-0x29 FULL walk
// screened HAND/FULL (leg 8647b1 HAND73B gate=[] ind=0, codec 225310 FULL304B
// gate=[] intdivs=0, maker 230130 FULL280B gate=[] div @230227, delegate
// 783690 HEAD41B + UNION614B gate=[] intdivs @783705/@7837a9/@7837c9,
// factory stub 22ad15 HAND87B gate=[] ind=1 slot0 vcall). E s421 band
// 343360..343930 legs RECORD-ONLY (no I rows, no mint). ZERO SYMBOLS-I
// appends (standing :2062/:517/:519/:1875 rows CONFIRMed site-for-site;
// no contradiction, no correction). Controls/pins reproduce s597
// site-for-site (19-line CTRL/PIN prefix byte-identical). No struct change.

/* session600 (threading): F s495 wire-0x2a delegate mint at 0x1407831a0
   (TRUE frag-head begin; LOGICAL 328B to ret @0x1407832e7). gate=[] shape
   only; holder-ring divisor @0x140783209 (div ebp) recorded-not-joined --
   J/B/human masking call owns any grouping. F:492 s205 name disputed by
   F s495 RTTI decode (vt 0x140b71130 set_character_data vs 0x29 sibling
   0x140783690); settlement is the human's. No struct change. */

/* session604 (threading stand-down verify + F s497 delegate logical
   census): comment-only. Delegate 0x14054a5f0 logical span
   0x14054a5f0..0x14054a92b (827B; TRUE .pdata head-row190
   [0x14054a5f0..0x14054a6ae) + tail to ret @0x14054a92a) is gate=[]
   whole-logical first-party (divs [rcx+0x328] @54a617/@54a651
   recorded-not-joined; E8distinct=4 {3d4050x1, 3ddbc0x1, 421630x1,
   4be090x2}; ind=18 vcall/test-pair slots). NO I row minted:
   F did not mint owner-side AND no ticket site/whole-row join
   claim was handed to I naming it (s603 (3) recorded call stands;
   mint ONLY if the owner lane or the human names it). Slot76
   0x140345ca0..0x14034611c (1148B) CONFIRMs standing :1178
   whole-logical gate=[] (legs interior class). No struct change. */

/* session605 (2026-12-10 20:13 UTC): zero struct change. F s498 wire-0x31
   delegate 54a930 whole-logical HAND CONFIRM of standing :682 (gate=[]),
   leg/codec/factory roster-only; J 20:09 + H s346 spot-checks CONFIRM
   standing rows (no mint, no correction). Layout facts ride F/J/H lanes. */

/* session606 (2026-12-10 20:16 UTC): zero struct change. H s346 landed pool
   (1f7b30/20c2b0/20e550/20efe0/20f1c0/20f8a0) + E s426 head 346170 + D s874
   factories/leaf + J water 3f16d0 + F s499 wire-0x32 group all gate=[]
   CONFIRM/roster-only (zero SYMBOLS-I appends; standing rows CONFIRMed
   site-for-site, no contradiction, no correction). Layout facts ride
   owner lanes (H/E/D/J/F). */

/* session607 (2026-12-10 20:18 UTC): zero struct change. D s875 type-180
   hook_fish group (factory 8fa5b0 / creator 2315e0 / serializer 2287d0 GAP
   + blob tail 188b50 + recv case 22b31e) all gate=[] CONFIRM standing rows
   :2805/:2224/:2352 site-for-site (zero SYMBOLS-I appends). Layout facts
   ride D lane (TYPES-D session875 block). */

/* session608 (2026-12-10 20:20 UTC): zero struct change. E s427 slot142
   logical run 346830..346ed8 (head 346830 FULL239B + legs 34691f/346bb7/
   346bdd/346eaf + whole-logical 1704B) all gate=[] CONFIRM standing :1225
   site-for-site (zero SYMBOLS-I appends). Layout facts ride E/G lanes
   (sess146/TYPES-E s427 blocks). */

/* session609 (2026-12-10 20:22 UTC): zero struct change. F s500 wire-0x33
   group screened first-party (leg 86348a HAND102B gate=[], codec 221b20
   HAND255B owner=None gate=[], delegate 54acf0 FULL191B gate=[] divs
   @54ad24/@54ad58 recorded-not-joined, factory stub 22a06c HAND55B
   gate=[], maker window 761320 HAND257B gate=[] divs @761335/@76140e
   roster-only) -- zero SYMBOLS-I appends (no handed ticket site; F owns
   wire semantics). Layout facts ride F lane (TYPES-F session500 block). */

/* session610 (2026-12-10 20:2x UTC): zero struct change. D s877 hook_fish
   blob downstream screened first-party (convert 179f20 HAND210B gate=[],
   vec3add 175e80 HAND46B gate=[], vec3copy 175e60 HAND26B gate=[],
   transformcopy 178730 HAND56B+2B to ret @17876a gate=[], tailoff 178880
   HAND5B gate=[], blobread 8663f4 HAND25B gate=[] label-in-mega -- all
   RECORD-ONLY no-.pdata/interior; pushA 1a6b20 FULL285B gate=[] div
   @1a6c1e CONFIRM standing I :228/:1510; pushB 1a6d30 FULL222B gate=[]
   div @1a6dee first-I-census RECORD-ONLY no mint) + H s347 pool :576-:581
   screened (20ff20 FULL207B gate=[] div @20ffd5 + 2104f0 FULL504B gate=[]
   divs x5 -- TRUE-begin unrowed-in-I, RECORD-ONLY zero mints per
   no-ticket-site rule; 210d80/211690/212050/213e30 FULL CONFIRM standing
   I rows) -- zero SYMBOLS-I appends (HAND/GAP + no-ticket + CONFIRM
   classes; D/H own semantics). Layout facts ride D/H lanes. */

/* session611 (2026-12-10 20:2x UTC): zero struct change. F s501 wire-0x34
   screened first-party (leg 863b69 HAND146B gate=[] in mega 85f6a0,
   codec 2222b0 HAND535B owner=None gate=[], lookup 54c8a0 HAND63B
   div @54c8c0 + gate 5493d0 HAND32B + tiny deref/count + elem 8bac00
   HAND18B div @8bac07 -- CONFIRM/RECORD; apply 4a36e0 FULL218B gate=[]
   div @4a3745 first-I-census RECORD-ONLY no mint; factory 22a56d
   HAND71B + maker 22eb20 FULL283B div @22ec1d CONFIRM standing I:2198
   + inline 59a0b7 HAND272B div @59a1a7) + E s428 seat band screened
   (gap bodies 347b50/347b80/348130 HAND owner=None gate=[] RECORD-ONLY
   pending owner-lane call; slot92 head 348170 FULL69B + joint
   348170..348687 1303B gate=[] CONFIRM standing I:1205) -- zero
   SYMBOLS-I appends (HAND/GAP + no-ticket + CONFIRM classes; F/E/G own
   semantics). Layout facts ride F/E lanes. */

/* session619 (2026-12-10 20:5x UTC): zero struct change. F s506 wire-0x39
   group screened first-party (leg 8648ee HAND16B gate=[], codec 224840
   GAP182B owner=None gate=[], callee 58c220 logical-to-ret192B gate=[]
   div @58c256 CONFIRM standing :1650 LOGICAL383B span, stub 22ae5c
   HAND20B gate=[], helper 8f9020 FULL98B gate=[], inline 5e1c27 HAND207B
   gate=[] div @5e1ce6) + E s433 350190 run screened (head 350190 FULL89B
   gate=[] CONFIRM :1231 + whole-logical 1974B gate=[] single-ret +
   6 legs interior gate=[] + 350950 FULL411B gate=[] + 350af0 logical
   1492B gate=[] CONFIRM :1194 + gaps 3510d0/351180 gate=[]) + H s350 pool
   screened (21e510 CONFIRM :3012 + GAPs 21e660/21e760/21ea40/21f310
   gate=[] + 21f920 FULL gate=[]) + D s881 spot CONFIRM standing --
   zero SYMBOLS-I appends (HAND/GAP + no-ticket + CONFIRM classes;
   F/E/H/D own semantics). Layout facts ride F/E/H/D lanes. */

/* session620 (2026-12-10 20:51 UTC): zero struct change. F s507 wire-0x3a
   group screened first-party (leg 864902 HAND16B gate=[] roster-only in
   dispatcher 85f6a0, codec 2244e0 FULL558B gate=[], callee 58bc10 FULL407B
   gate=[] div @58bcd3 recorded-not-joined, stub 22ade4 HAND20B gate=[]
   roster-only in factory 228c00, helper 8f8e60 FULL65B gate=[], ctor
   224450 FULL133B gate=[], ctor-caller 22fac0 FULL384B gate=[] div
   @22fbff recorded-not-joined) -- zero SYMBOLS-I appends (HAND-interior +
   no-ticket-site + TRUE-begin-record classes; F own semantics). Carrier
   layouts ride F lane rows (s507 leg label / codec function). */

/* session621 (2026-12-10 20:53 UTC): zero struct change. F s508 wire-0x3b
   group screened first-party (leg 864916 HAND16B gate=[], codec 21de90
   GAP56B owner=None gate=[] CONFIRM standing :1828, callee 58bfd0
   FULL319B gate=[] divs @58c017/@58c08e/@58c098 recorded-not-joined,
   stub 22ae2c HAND20B gate=[], helper 8f8f80 FULL80B gate=[] ind=1,
   inline-caller 22fc40 window148B gate=[] div @22fcb7) + H s351 pool
   :600-:605 screened (GAPs fde0/fe50/ff90/201c0/20200 gate=[], 202a0
   FULL92B gate=[]) + E s434 3525a0 run screened (head 3525a0 FULL212B
   gate=[] CONFIRM :1195 + legs 352674/352adb gate=[] + gaps
   352b80/352b90 gate=[] + 3516d0/3517c0/352190/352ba0/352c60
   census-confirm gate=[]) + D s882 owner 1abbd0 spot CONFIRM standing
   :935 -- zero SYMBOLS-I appends (HAND/GAP + no-ticket + CONFIRM
   classes; F/H/E/D own semantics). Carrier layouts ride F/H lanes. */

/* session626 (2026-12-10 21:09 UTC): zero struct change. H s353 pool
   :612-:617 screened first-party (thunk 220e70 GAP10B gate=[] CONFIRM
   :1877/:1901, codecs 221180 GAP201B / 221250 GAP127B / 221470 GAP237B
   gate=[] RECORD no-I-row, 2212d0 GAP411B gate=[] CONFIRM :1061,
   221560 GAP579B gate=[] CONFIRM-head :1062 + CORRECTION SYMBOLS-I:3071
   bool gloss u16x3+4bools sete @22161e/@221680/@2216eb/@22174b) + F s512
   wire-0x3f FULL group (leg 862abd HAND217B gate=[], codec 220e80
   GAP263B gate=[], lookup 559990 FULL137B gate=[], apply123 55be40
   logical330B gate=[] div @55bf25, sub55c150 FULL367B gate=[] divs
   @55c1bd/@55c204, sub55bc20 logical187B gate=[] div @55bc73, apply0
   55c0c0 FULL133B gate=[], fn2378a0 FULL77B gate=[], factory 229cd0
   HAND55B gate=[], maker 22e170 FULL204B gate=[] div @22e21e) + F s513
   wire-0x40 group (leg 862b9b HAND47B gate=[], codec 220f90 GAP160B
   gate=[], callee 55bf90 GAP99B gate=[] div @55bfbc, maker 55bce0
   FULL348B gate=[] divs @55bd34/@55bd5f/@55be07, factory 229d0c HAND66B
   gate=[] ind=1) + E s438 35ba80 run (head 35ba80 FULL116B gate=[]
   CONFIRM :1124-head + legs 35baf4/35bb38/35bb96/35bdb4 FULL gate=[] +
   logical850B union gate=[] + gaps 35bde0/35be30 gate=[]) -- one
   CORRECTION append only (SYMBOLS-I:3071, 221560 bool gloss; census
   stands). Carrier layouts ride F/H/E lanes. */

/* session650 (2026-12-10 22:11 UTC): zero struct change. Queued s649 protocol discharged:
   generation holds at 21:45:38 (REJECTED/CONFLICTS byte-identical); bounded new-section scan
   found only C 22:08 / D s914 / J 22:09 successors -- J 22:09 ring-screen concurrences ride
   the s649 (2)/(3) censuses (37ac80 run + A2207 derived-proxy), no new ticket site, no layout
   delta. Any census stands PROGRESS-only; no mint. */

/* session651 (2026-12-10 22:14 UTC): zero struct change. Queued s650 protocol discharged:
   generation holds at 21:45:38 (REJECTED/CONFLICTS byte-identical); bounded new-section scan
   vs session650 extracts found genuinely-new F s532 / E s452 / H s362 / A 22:14 / J 22:12 /
   C 22:11 / D s916 / K s708 successors -- all screened gate=[] first-party (screen651.py),
   zero ticket site handed, no layout delta. Census stands PROGRESS-only; no mint. */

/* session652 (2026-12-10 22:15 UTC): zero struct change. Queued s651 protocol discharged:
   generation holds at 21:45:38 (REJECTED/CONFLICTS byte-identical); bounded new-section scan
   vs session651 extracts found genuinely-new F s533 successor (A/C/E/H byte-identical
   carries; B/D/G/J/K successors are standing re-runs / screens concurring s651 censuses) --
   F s533 screened gate=[] first-party (screen652.py), zero ticket site handed, no layout
   delta. Census stands PROGRESS-only; no mint. */

/* session653 (2026-12-10 22:18 UTC): zero struct change. Queued s652 protocol discharged:
   generation holds at 21:45:38 (REJECTED/CONFLICTS byte-identical); bounded new-section scan
   vs session652 extracts found genuinely-new A 22:15 / E s453 successors (B/D/F/G/H
   byte-identical carries; C/J/K successors are standing re-runs / concurring screens) --
   A2215 + E453 screened first-party (screen653.py), zero ticket site handed, no layout
   delta. Census stands PROGRESS-only; no mint. */
