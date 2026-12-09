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
