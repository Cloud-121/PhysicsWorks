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
