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
