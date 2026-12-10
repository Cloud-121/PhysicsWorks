/* Worker G types: Lua scripting (c_lua_script and helpers). Offsets from disasm 2026-12-08. */

struct storm_lua_str_entry16 {
  char* s;              /* +0x00 string buffer (owned) */
  uint32_t len;         /* +0x08 length (pw_msvc_string size field offset) */
  uint32_t reserved_0c; /* +0x0c unused in observed reads */
};

struct storm_lua_str_ring {
  storm_lua_str_entry16* buf; /* +0x00 */
  uint32_t capacity;          /* +0x08 ring capacity (divisor in loops; power-of-two not required, div used) */
  uint32_t head;              /* +0x0c */
  uint32_t count;             /* +0x10 */
};

struct storm_lua_arg_value {
  int32_t kind;               /* +0x00: 0=number(double@+0x88) 1=int64@+0x90 2=string@+0xa0 3=bool byte@+0xb0 4=int64@+0x98 5=matrix table (doubles@+0x08) */
  uint32_t reserved_04;       /* +0x04 */
  double matrix[16];          /* +0x08..+0x88 kind5 only; push_back inits diagonal-ish entries +0x08/+0x30/+0x58/+0x80 to 1.0 */
  double number;              /* +0x88 kind0 payload (overlaps matrix end) */
  int64_t int_at_90;          /* +0x90 kind1 payload */
  int64_t int_at_98;          /* +0x98 kind4 payload */
  /* +0xa0 storm_str16 (16B total, defined below), kind2 payload.
     CORRECTED 2026-12-09: push_back 0x1408d55c7-55d5 zeroes the [+0xa0] and
     [+0xa8] qwords (=buf,len,cap all zero) then calls init 0x14017b550, which
     mallocs a 32B buffer with len=0/cap=32 -- so EVERY pushed elem pays a 32B
     string malloc even for non-string kinds. Marshal kind2 at 0x1401e61c2
     reads only buf@+0xa0 (passed to 0x140097f50); callers store the length
     as u32 at +0xa8 (e.g. dword [rsi+8] at 0x1402e7640). NOT pw_msvc_string. */
  char* str_buf;              /* +0xa0 (= storm_str16 buf) */
  uint32_t str_len;           /* +0xa8 */
  uint32_t str_cap;           /* +0xac */
  uint8_t bool_at_b0;         /* +0xb0 kind3 payload byte (marshal 0x1401e61da); push_back does NOT init +0xb0..+0xb7 for other kinds */
  uint8_t pad_b1[7];
};                            /* total 0xb8 (184) bytes */

struct storm_lua_arg_queue {
  storm_lua_arg_value* buf;   /* +0x00 */
  uint32_t capacity;          /* +0x08 */
  uint32_t head;              /* +0x0c */
  uint32_t count;             /* +0x10 */
};

struct storm_lua_script {
  void* vtable;               /* +0x00 c_lua_script_vtable 0x140b7c028 for base */
  void* lua_state;            /* +0x08 lua_State* (0 = closed) */
  storm_lua_str_ring msg_ring;/* +0x10 queued chat/error strings (16B entries) */
};                            /* size >= 0x28; derived classes add state fields after */

struct storm_str16 {          /* 16B string used by chat nodes + lua ring entries */
  char* buf;                  /* +0x00 */
  uint32_t len;               /* +0x08 byte length (memcpy count in 0x14022b6e0) */
  uint32_t cap;               /* +0x0c reserve capacity passed to 0x14017ca10 */
};                            /* total 0x10 */

struct storm_chat_message_node {
  /* CORRECTED 2026-12-08 22:47: strings are storm_str16 at +0x10/+0x20 (not
     pw_msvc_string 0x20). Evidence: alloc/init/copy in 0x14022b6e0 and
     construct in 0x140228d66; serialize slot0 0x14021dc30 exchanges both
     storm_str16 fields with the network stream via 0x1401889c0. */
  void* vtable;               /* +0x00 0x140b4d678 c_server_to_client_event_chat_message (1 slot: serialize) */
  uint64_t type_id;           /* +0x08 event type id, =1 for chat (set at alloc 0x14022b713) */
  storm_str16 text;           /* +0x10 copied from enqueue arg3 (r8) */
  storm_str16 sender;         /* +0x20 copied from enqueue arg2 (rdx) */
};                            /* total 0x30 */

struct storm_net_stream {
  /* Stream object used by 0x140228c00 / 0x1401889c0 (offsets observed). */
  void* pad_00;
  uint8_t* cursor;            /* +0x08 read/write cursor */
  uint32_t remaining;         /* +0x10 bytes remaining (decremented per u32/string) */
  uint8_t mode;               /* +0x14: 0=read, 1=write (0x140228c00 entry test cmp $1) */
};

struct storm_ptr_ring16 {     /* ring header at session+0x18 etc. (enqueue 0x14022b6e0 push) */
  void** buf;                 /* +0x00 */
  uint32_t capacity;          /* +0x08 */
  uint32_t tail;              /* +0x0c */
  uint32_t head;              /* +0x10 monotonic push counter; index=(tail-1+head)%cap stored at head-1 */
};                            /* total 0x14 */

struct storm_lua_script_ctx_scene {
  /* Subobject passed as rcx to 0x14032f0f0 (at c_scene_vehicle_component_lua+0x148).
     First 0x20 bytes are storm_lua_script (ring at +0x10). */
  storm_lua_script base;      /* +0x00 */
  uint8_t pad_20[0x48];       /* +0x20..+0x68 */
  int32_t state;              /* +0x68: 0=unresolved 2=onTick call failed 5=reset/clear pending */
  uint8_t dirty;              /* +0x6c: 0=needs broadcast pass, 1=broadcast done */
  uint8_t pad_6d[3];
  int32_t resolve_time_ms;    /* +0x70 time_ms_since_start at resolve attempt */
};

struct storm_lua_script_ctx_playlist {
  storm_lua_script base;      /* +0x00 */
  uint8_t pad_20[0x58];       /* +0x20..+0x78 */
  int32_t state;              /* +0x78: same state machine as scene ctx */
  uint8_t dirty;              /* +0x7c */
  uint8_t pad_7d[3];
  int32_t resolve_time_ms;    /* +0x80 */
};

struct storm_microprocessor_lua_script {
  /* c_microprocessor_lua_script (vtable 0x140b7a3b8, 4 slots). Own lua_State at +8
     in base storm_lua_script layout is NOT assumed here; observed fields: */
  void* vtable;               /* +0x00 */
  void* lua_state;            /* +0x08 closed via slot1 0x1402e71c0 */
  storm_lua_str_ring pool_ring;  /* +0x28: {ptr@+0x28,cap@+0x30,head@+0x34,count@+0x38} */
  void* child_buf;            /* +0x40 ring of child/script objects (ptr-sized entries) */
  uint32_t child_cap;         /* +0x48 */
  uint32_t child_head;        /* +0x4c */
  uint32_t child_count;       /* +0x50 */
  int32_t last_register_ms;   /* +0x58 time_ms stored on register in 0x1402e7250 */
};

struct storm_network_message_s2c_update {
  /* c_network_message_server_to_client_update, vtable 0x140b0f860, slot0
     0x14023c1e0 serialize wrapper (no .pdata entry). Size 0x30,
     factory 0x14023da30 sets type_id=8. */
  void* vtable;               /* +0x00 */
  uint32_t type_id;           /* +0x08 = 8 */
  uint32_t field_10;          /* +0x10 u32 exchanged with stream by slot0 */
  uint32_t field_14;          /* +0x14 u32 exchanged with stream by slot0 */
  struct storm_ptr_ring16 event_ring; /* +0x18 polymorphic event nodes (chat type_id=1 etc) */
};                            /* total 0x30 */

struct storm_lua_state_hook_offsets {
  /* Observed in slot3 install tails (e.g. 0x14032edef comp): */
  void* pad_00[4];            /* +0x00..+0x20 */
  void* ci;                   /* +0x20 CallInfo* walked by comp/playlist hooks ([ci+0x10]=next) */
  uint8_t pad_28[0x80];       /* +0x28..+0xa8 (includes [L+0x28] overwritten from global_State+0x28 in tail) */
  void* hook_fn;              /* +0xa8 per-class execution-limit hook (comp 0x14032ee90, playlist 0x14059ef40, micro 0x1402e81f0); read+called by luaD_hook 0x1400a2a80 (call *rsi at 0x1400a2b63) */
  uint8_t pad_b0[8];
  int32_t base_hookcount_bc;  /* +0xbc = 1000 at install; lua_check_hook 0x1400a2440 reloads hookcount from here when it hits 0 and mask&8 (0x1400a2472) */
  int32_t hookcount_c0;       /* +0xc0 = 1000 at install; decremented per instruction by lua_check_hook (sub [L+0xc0],1 at 0x1400a2455) */
  uint8_t pad_c4[4];
  uint8_t hookmask_c8;        /* +0xc8 = 8 at install (LUA_MASKCOUNT; bit2=4 is LUA_MASKLINE). luaV_execute 0x1400bf9a0 tests mask&0xc at 0x1400bfa3c before calling lua_check_hook */
  uint8_t pad_c9[3];
  uint8_t allowhook_cc;       /* +0xcc: luaD_hook returns immediately if 0; cleared around hook call, restored to 1 after (0x1400a2b57/0x1400a2b71) */
};

struct storm_physics_compound_shape {
  /* mm_physics_scene_object_compound_shape: vtable 0x140b71698 (slot0 0x14019bcf0),
     COL 0x140befb00, TD 0x140cd6408. Size 0x1c8 (alloc in 0x1401a5b10 at 0x1401a5b37).
     Stored at vehicle+0x718 (and +0x1048) by 0x1404ab490 at 0x1404ab77f; also refreshed
     in 0x1404d8b50 from [[comp+0xc0]+0x18]. */
  void* vtable;               /* +0x00 */
  uint8_t pad_08[0x10];
  uint8_t field_18[0x60];     /* +0x18 subobject: address passed to matrix helper 0x14017a260 in slot107 0x140339e20 (lea [obj+0x18] at 0x140339fc5) */
  uint8_t field_78[0x150];    /* +0x78 subobject base passed to 0x140491090 in tick_all proximity (add $0x78,%rdx at 0x14054bda8); extends to size 0x1c8 */
};                            /* ring headers zeroed at +0x148/+0x168/+0x180/+0x198/+0x1b0 in creator 0x1401a5b9e..; +0x160 ptr field */

struct storm_vehicle_tick_view {
  /* Partial view of vehicle object in tick_all_vehicle_components 0x14054bb20
     (worker-B lane owns full vehicle layout; only Lua-tick fields listed). */
  uint8_t pad_00[0x264];
  int32_t field_264;          /* +0x264 passed by value as slot107 stack arg13 (rsp+0x60) */
  uint8_t pad_268[0x450-0x268];
  void** comp_buf;            /* +0x450 component ring buffer */
  uint32_t comp_cap;          /* +0x458 */
  uint32_t comp_head;         /* +0x45c */
  uint32_t comp_count;        /* +0x460 */
  uint8_t pad_464[0x718-0x464];
  struct storm_physics_compound_shape* physics_shape; /* +0x718 (null-check gates slot107 loop at 0x14054c090) */
  float pos_720[3];           /* +0x720 float vec3 (address passed as slot107 arg6; components read in slot107 at [rax]/[rax+4]/[rax+8]) */
  uint8_t pad_72c[0x5d0-0x72c];
  uint8_t field_5d0[0xf8];    /* +0x5d0 address passed as slot107 arg2 (rdx) */
  int32_t field_147c;         /* +0x147c passed by value as slot107 stack arg14 (rsp+0x68) */
  uint8_t pad_1480[0x14d0-0x1480];
  int32_t vec_14d0[3];        /* +0x14d0 int vec3 (address passed as slot107 arg10; 3 int32 copied to comp this+0x330.. in slot107) */
};

/* Peer object in ring passed to broadcast_chat_message_to_playlist_scripts
   0x1405d3c30: playlist lua ctx is EMBEDDED at peer+0x18 (dispatcher rcx =
   peer+0x18, uses playlist ctx offsets state@+0x78/time@+0x80 relative to it).
   Ring header at owner: {buf@0, cap@+8, head@+0xc, count@+0x10} = storm_ptr_ring16 shape. */

/* --- appended 2026-12-08 (22:59 session) --- */

struct storm_peer_playlist_entry {
  /* Ring1 entry (lookup_peer_by_id_ring1 0x14023f610, ring at registry
     owner+0x1c0). Playlist lua ctx is EMBEDDED at +0x18 (dispatcher rcx =
     peer+0x18 in broadcast_chat_message_to_playlist_scripts 0x1405d3c30);
     ctx-relative state@+0x78 (=peer+0x90) and time@+0x80 (=peer+0x98).
     The peer-level fields below sit in the ctx tail (ctx+0x68/+0x70/+0x8a):
     they are verified at peer-relative sites, so treat the ctx as extending
     to at least +0xa4 with peer_id/name/admin at its tail. Doubles copied
     from peer+0x40 at 0x1408564f2 are ctx+0x28 area, semantics unresolved. */
  uint8_t pad_00[0x18];
  uint8_t playlist_ctx_embedded[0x68]; /* +0x18..+0x80 (ctx+0x00..+0x68) */
  uint16_t peer_id;       /* +0x80 (=ctx+0x68) u16: cmp key in both lookups (movzwl %dx) */
  uint8_t pad_82[6];
  struct storm_str16 name;/* +0x88 (=ctx+0x70) sender name (copied via 0x14017b450 in chat case of 0x140855e20) */
  uint8_t pad_98[0xa2-0x98]; /* +0x98.. contains ctx state@+0x90/time@+0x98 overlap region; see note above */
  uint8_t is_admin;       /* +0xa2: cmp at 0x14085630f gates ?reload_scripts; also passed as flag to onCustomCommand */
  uint8_t flag_a3;        /* +0xa3: second flag byte passed to dispatch_on_custom_command 0x1405bafc0 */
};

struct storm_peer_registry_owner {
  /* Session/world object owning both peer rings (lookup funcs rcx). */
  uint8_t pad_00[0x1c0];
  void** ring1_buf;    /* +0x1c0 ring of storm_peer_playlist_entry* (ptr entries) */
  uint32_t ring1_cap;  /* +0x1c8 */
  uint32_t ring1_head; /* +0x1cc */
  uint32_t ring1_count;/* +0x1d0 */
  void** ring2_buf;    /* +0x1d8 ring of other entries keyed by [entry+0x80] u16; [entry+0x98] is a ptr (0x140857aaa) - DIFFERENT struct from ring1 */
  uint32_t ring2_cap;  /* +0x1e0 */
  uint32_t ring2_head; /* +0x1e4 */
  uint32_t ring2_count;/* +0x1e8 */
};

struct storm_ticket_sync_block {
  /* Embedded at queue_owner+0x18 (logic_event_queue_push), also standalone
     at world+0xce240 (game_to_logic_event_submit flag!=0). Same layout as
     the VFS mgr sync blocks (condvar at +0x50). */
  void* mutex;        /* +0x00 locked via 0x14095e8d0/0x14095e8f4 */
  uint8_t pad_08[0x48];
  void* condvar;      /* +0x50 wait 0x14095ec38 / broadcast 0x14095ebc4 (this+0x50 addr passed) */
  uint8_t pad_58[0x40];
  uint32_t generation;/* +0x98 incremented by producer after push / by gated submitter (incl at 0x14086de9d) */
  uint32_t submitted; /* +0x9c incremented on entry; waiter waits while [+0x98] != its ticket */
};

struct storm_event_game_to_logic {
  /* c_event_game_to_logic (vtable 0x140ba3160) / derived
     c_event_game_to_logic_save_scene (vtable 0x140b08398). Heap object is
     exactly 8 bytes (alloc $8 in 0x14086dd80; sized-free 8 in dtors). */
  void* vtable; /* +0x00 slot0=deleting dtor, slot1=type getter (save_scene returns 3) */
};

/* --- appended 2026-12-08 (23:00 session, scan11) --- */

struct storm_event_logic_to_game_chat_message {
  /* c_event_logic_to_game_chat_message (derived vtable 0x140aeace0, base
     c_event_logic_to_game vtable 0x140b13308). Size 0x28 (alloc in
     0x1406945b0). Slot1 type getter 0x140159b30 returns 4; slot0 dtor
     0x140695640 frees both str16 buffers, sized-free 0x28. */
  void* vtable;                    /* +0x00 */
  struct storm_str16 sender;       /* +0x08 copied from enqueue arg2 (node+0x20 sender) */
  struct storm_str16 text;         /* +0x18 copied from enqueue arg3 (node+0x10 text) */
};                                 /* total 0x28 */

struct storm_peer_full_entry {
  /* Full peer object size 0x1a8 (alloc in peer_create_on_join_request
     0x14023f930, ctor 0x14023f780), pushed into ring at api+0x190.
     Distinct from the 0xc0 remote-player entry (ring2 at +0x1d8, no
     +0xc0 ring). Fields verified: */
  uint8_t pad_00[0x80];
  uint16_t peer_id;                /* +0x80 cmp key in lookups */
  uint8_t pad_82[6];
  struct storm_str16 name;         /* +0x88 ("unnamed client" init in 0x14023f930, len at +0x90) */
  uint8_t pad_98[8];
  uint8_t flag_a0;                 /* +0xa0 cmpb $0 gate in host drain type1 (0x140851f6d) */
  uint8_t flag_a1;                 /* +0xa1 (set in 0xc0 entry creator; here assumed same layout - unverified) */
  uint8_t is_admin;                /* +0xa2 */
  uint8_t flag_a3;                 /* +0xa3 */
  uint8_t pad_a4[0xc0-0xa4];
  /* incoming outer-message ring at +0xc0: {buf@+0xc0, cap@+0xc8, head@+0xcc, count@+0xd0}
     filled by network_message_ring_serialize read mode (0x14023cc80) at
     0x14023f31e (host) and 0x14023f50c (client local peer); drained by
     network_host_peer_drain 0x140851de0 (host) / network_state_applier
     0x14085e920 (client). Elements are 8-byte-type outer messages. */
  uint8_t field_118[4];            /* +0x118 zeroed in 0x14023f930 */
  uint32_t stat_11c;               /* +0x11c accumulated [pkt+0x20] (host type2 path 0x14023f2d3) */
  uint32_t stat_120;               /* +0x120 last [pkt+0x20] (host type2 path 0x14023f2f1) */
  uint8_t pad_124[0x138-0x124];
  uint32_t field_138;              /* +0x138 set from [pkt+0x28] in host type3 case (0x14023f25a) */
  uint8_t pad_13c[4];
  void* ptr_140;                   /* +0x140 = [join pkt+8] (0x14023f9b2); passed to 0x1401e6a80 in handshake */
};                                 /* size 0x1a8 */

struct storm_logic_queue_owner {
  /* Owner layout for ticket logic queues (push 0x140236ed0 / pop
     0x140694230): ring header at +0x00, ticket sync block at +0x18
     (storm_ticket_sync_block). Two world instances:
     logic_to_game at world+0xce600 (chat/refresh events, drained in
     app-state update 0x14084d380 via 0x1407b6060) and game_to_logic at
     world+0xce6b8 (save_scene etc., drained in both frame paths via
     0x140790850). */
  void** buf;                      /* +0x00 */
  uint32_t capacity;               /* +0x08 */
  uint32_t head;                   /* +0x0c */
  uint32_t count;                  /* +0x10 */
  struct storm_ticket_sync_block sync; /* +0x18 {mutex@+0x18, condvar@+0x68, generation@+0xb0, submitted@+0xb4} */
};

struct storm_world_s2c_queues_view {
  /* World-object fields for the client S2C update pipeline (offsets
     verified in network_state_applier 0x14085e920 and frame loops in
     0x14086a4c0/0x14086cfa0). Partial view only. */
  uint8_t pad_00[0xce2f0];
  void** s2c_update_buf;           /* +0xce2f0 type8 outer messages sorted by [node+0x10] */
  uint32_t s2c_cap;                /* +0xce2f8 */
  uint32_t s2c_head;               /* +0xce2fc */
  uint32_t s2c_count;              /* +0xce300 */
  uint8_t pad_304[0xce398-0x304];
  void* ts_buf;                    /* +0xce398 timestamp ring of 16B entries {u32 time_ms, u32 field10} */
  uint32_t ts_cap;                 /* +0xce3a0 */
  uint32_t ts_head;                /* +0xce3a4 */
  uint32_t ts_count_capped_180;    /* +0xce3a8 trimmed to <=0xb4 in 0x14085e920 */
};

struct storm_world_tick_scale_view {
  /* Sub-struct at world+0xbaeb8 (init in world ctor-reset 0x1405e6940:
     qword store 1 at 0x1405e71f8, null stores at +0xbaec0/+0xbaec8,
     zero at +0xbaed0, ring header zeroed at +0xbaed8). This int32 is
     toggled 1 <-> 100 by game_to_logic event type40 case 0x140790e3f
     in dispatch_game_to_logic_event, read via getter 0x140739a20, and
     passed by pointer to subsystem updates (0x1402b9070, 0x1402c9700,
     0x1402c2d20, 0x1402c6ba0, 0x1405e4b00 from world_tick_all_systems).
     Used as an integer multiplier for accumulator deltas at
     0x1405ed57a/0x1405ed5d1. It is the value dereferenced as the scene
     onTick kind1 queue arg (tick_all arg8 = &world+0xbaeb8), i.e. 1 or
     100 in practice - NOT a vehicle/peer id.
     CAUTION: float movd reads at +0xbaeb8 in 0x14076xxxx funcs are on
     different base registers/objects and are NOT merged here. */
  int32_t tick_scale;              /* +0xbaeb8 values {1,100} */
  uint32_t pad_baebc;              /* +0xbaebc (zeroed by qword init store) */
  void* ptr_baec0;                 /* +0xbaec0 null-init */
  void* ptr_baec8;                 /* +0xbaec8 null-init */
  int32_t field_baed0;             /* +0xbaed0 zero-init */
};

/* --- appended 2026-12-08 (23:07 session, scan12) --- */

struct storm_world_clock_view {
  /* Refined view of the object at world+0xbaeb8 from
     world_clock_tick_accumulate 0x1402b9070 (rcx = &world+0xbaeb8,
     caller lea at 0x1405ec2ec in world_tick_all_systems). The first
     field tick_scale is a MULTIPLIER on elapsed-time deltas, not a
     divisor/stagger: imul (%rcx),%edi at 0x1402b9094 where edi is
     ([arg5+0x33c] - stack_delta). Same multiplier use confirmed in
     0x1402c9700 (r8d=*(rdx) at 0x1402c972e, imul %r8d,%ecx at
     0x1402c9919) and 0x1405e4b00 (imul (%rbx),%eax at 0x1405e4bca,
     rbx=rdx=&clock). 0x1402c6ba0 also loads *(rdx) into r15d at
     0x1402c6bed (use beyond its 0x199 pdata window not traced). */
  int32_t tick_scale;              /* +0x00 values {1,100}, toggled by game_to_logic type40 case 0x140790e3f (producer not found, see PROGRESS-G) */
  int32_t accum_a;                 /* +0x04 += delta*tick_scale every call */
  int32_t accum_b;                 /* +0x08 += delta*tick_scale only if settings byte [get_settings()+0x40]==0 (jne skip at 0x1402b90a3) */
  int32_t counter;                 /* +0x0c incremented per threshold crossing: while accum_b > settings_int*3600 (imul $0xe10) counter++, accum_b -= threshold */
  int32_t month_like;              /* +0x10 cycles 0..11 (cmp $0xb) with per-month lengths 30/31/29-ish logic at 0x1402b9100-0x1402b91c3 */
  int32_t year_like;               /* +0x14 incremented on month wrap; copied with the above to out+0xa4..+0xb4 at 0x1402b91c3-0x1402b91e7 */
};

/* --- appended 2026-12-08 (23:11 session, scan13-16) --- */

struct storm_world_lua_reload_gate_view {
  /* World fields around +0xbbba8/+0xbbbaa gating the addon-Lua re-init
     loop (world_simulation_step_dispatch 0x1407425a0: test bbba9 at
     0x140742b26, clear at 0x140742b33, then per-element 0x1405d3300 loop)
     and the autosave block (test bbbaa at 0x140742c69, clear at
     0x140742c78). Init in world ctor-reset 0x1405e6940: mutex-init call
     on subobj at +0xbbb58 (0x14095e8a0, edx=2) at 0x1405e75cc, then
     movw $1 at +0xbbba8 (0x1405e75d2: bbba8=1, bbba9=0), movb $0 at
     +0xbbbaa (0x1405e75db), ptrs zeroed at +0xbbbb0/+0xbbbb8, empty
     str16 built at +0xbbbb0 (0x1405e75f5, src 0x140ae18ee=""),
     dword zeroed at +0xbbbc0 (0x1405e761f). Layout correction
     (2026-12-08 23:15, scan17-22): +0xbb4d0 is a ptr-ring HEADER
     {buf,cap@+8,head@+0xc,count@+0x10} (iterated as ring at
     world+0xbb4d0 in 0x1405e8710/0x1405e88c0), NOT a subobject base;
     the addon script ring iterated by init/onCreate/onDestroy is at
     world+0x188 (741cf0 sites 0x1407420fc/0x14074227d, gate block
     0x140742b57, teardown 0x1405e80d0 rcx+0x188). The mutex at
     +0xbbb58 (0x50 bytes) immediately precedes bbba8, so this block
     reads as {mutex@bbb58, u16 word@bbba8, u8 gate@bbba9, u8 gate@bbbaa,
     pad, str16@bbbb0, u32@bbbc0}. NO writer setting bbba9/bbbaa
     nonzero was found by any searched path (2026-12-08 23:15):
     direct disp32 (only ctor init + gate test/clear binary-wide),
     every lea/add base in [0xba000,0xbbd00] rebased disp32 write
     patterns (scan20; hits triaged to other objects/false-positive
     misaligned decodes, movw $0x100 word form only in unrelated
     ctor 0x1407418a0 at parent+0x7d8), disp8 rebased in close-base
     funcs bbb48/bbb58/bbbb0/bbbc0 (scan21: 0 hits), two-step
     lea/add+indirect-write in base funcs (scan22: 0 sites), and
     callees receiving close-base ptrs (0x140297840 bba08 game_data
     serializer - K lane, 0x1405d6ca0 bbac8, 0x140296de0 bba08 ctor,
     0x140927640 - no rebased writes). Remaining possible setters:
     pointer stored in a field (e.g. via [[holder]+0x1b0] getter
     thunks at 0x140a3a5b1/0x140a8a5ea returning &world+0xbbb58,
     no qword/E9 refs found), struct copy/memset, or the gate is
     simply never set in this build. Note +0xbbba8 word == 1 and
     bbba9 is its high byte: the gate tests (word>>8)!=0. */
  uint8_t pad_00[0xbbba8];
  uint16_t word_bbba8;        /* +0xbbba8 init 1 */
  uint8_t byte_bbba9;         /* +0xbbba9 high byte of word; gate for addon re-init loop in 0x1407425a0 */
  uint8_t byte_bbbaa;         /* +0xbbbaa gate for autosave block in 0x1407425a0 */
  uint8_t pad_bbbab[5];
  struct storm_str16 str_bbb_b0; /* +0xbbbb0 empty at init */
};

/* --- appended 2026-12-08 (23:15 session, scan17-22) --- */

struct storm_addon_script_holder {
  /* Element of the addon ptr-ring at world+0x188 (ring header
     {buf@world+0x188, cap@+0x8, head@+0xc, count@+0x10} relative to
     world). Embedded lua script object at +0x18 (its lua_State* at
     elem+0x20, msg ring at elem+0x28). Fields verified in
     dispatch_on_create 0x1405d36b0 / dispatch_on_destroy_and_close
     0x1405d3840 / addon_init 0x1405d3300 / gate clear loop in
     0x1407425a0 (0x140742b8a-0x140742ba1). */
  uint8_t pad_00[0x18];
  uint8_t script_embedded[0x40]; /* +0x18 c_lua_script-derived (vtable@+0x18, L@+0x20, msg_ring@+0x28); resolved script.lua path copy at elem+0x58 (script+0x40) per 0x1405d3300 */
  uint8_t pad_58[0x90-0x58];
  int32_t state;              /* +0x90: set 5 on onCreate/onDestroy failure; zeroed in gate clear */
  uint8_t flag_94;            /* +0x94 byte zeroed in gate clear */
  uint8_t pad_95[3];
  int32_t last_dispatch_ms;   /* +0x98 time_ms_since_start stamped before onCreate/onDestroy */
  uint8_t pad_9c[0xa8-0x9c];
  int32_t source_type;        /* +0xa8 dword: ==4 selects resolver 0x1401f1650, else 0x140183bc0 (0x1405d3300) */
  uint8_t pad_ac[4];
  struct storm_str16 source_path; /* +0xb0 addon path (joined with "/script.lua" in 0x1405d3300) */
};

/* --- appended 2026-12-08 (23:15-next session, scan23 + d_5d6ca0/d_5d6ab0/d_5d73b0/d_5d80c0/d_5d2850/d_5d39b0) --- */

struct storm_addon_registry_owner_view {
  /* Owner passed as rcx=&world+0xbb4d0 to addon_registry_rebuild (5d6ca0),
     seed+scan (5d6ab0), consume-scanned (5d7b50); offsets relative to owner. */
  void* holders110_buf;           /* +0x00 ptr ring of 0x110 registry holders {buf@+0,cap@+8,head@+0xc,count@+0x10} */
  uint8_t pad_18[0x30-0x18];
  uint8_t scanned_paths_ring[0x18]; /* +0x30 str16 ring filled by async callback 5d7100, consumed+cleared by 5d7b50 */
  uint8_t pad_48[0x48-0x48];
  uint8_t async_ctx_48[0x80-0x48]; /* +0x48 subobj passed to 0x1401f7560 in 5d6f10 */
  void* async_obj_80;             /* +0x80 deleted via singleton vcall if nonnull in 5d6f10, then =-1 */
  int32_t async_flag_88;          /* +0x88 set 1 in 5d6f10 */
  uint8_t pad_8c[0xb0-0x8c];
  uint8_t candidate_paths_ring[0x18]; /* +0xb0 str16 ring: copied from &world+0xbbac8 list (arg3), count at +0xc0 (=owner+0xc0) */
};

struct storm_addon_registry_holder_110 {
  /* Registry holder (alloc 0x110, ctor 0x1405d80c0). Ring at owner+0. */
  struct storm_str16 candidate_path; /* +0x00 candidate path str (matched in 5e8710/5e88c0) */
  int32_t source_type;            /* +0x10 default 4 (ctor at 0x1405d80fa); tried types 4/3/1 in 5d6ca0, 3 in 5d7b50, caller type in 5d73b0 */
  uint8_t pad_14[0x18-0x14];
  struct storm_str16 field_18;    /* +0x18 str16 init by ctor (0x14017b550 at 0x1405d810c) */
  uint8_t field_28[8];            /* +0x28 (8B unknown); holder+0x28 passed as stack arg to 5e9820 via 5e88c0 - fields read there at +0x28+8.. */
  uint8_t ptr_ring_30[0x18];      /* +0x30 ptr ring header {buf@+0x30,cap@+0x38,head@+0x3c,count@+0x40}: cleared by 0x1408b3e10(holder+0x30) in holder dtor 0x1405f4960 at 0x1405f498e, buf freed at 0x1405f499b; iterated in 5e9820 via r8=holder+0x28 (buf@[r8+8],cap@[r8+0x10],head@[r8+0x14],count@[r8+0x18]) - CORRECTED 2026-12-08 scan24/25: was ring@+0x28 */
  struct storm_addon_script_holder embedded_clone; /* +0x50 0xc0 clone source (ctor 0x1405d2850); 5d39b0 clones from here into world+0x188 ring */
};

struct storm_addon_selected_ring_owner_view {
  /* Base=world/scene obj in 5d39b0 (rcx=&...; ring at +0x188 at call sites). */
  uint8_t pad_00[0x188];
  uint8_t selected_ptr_ring[0x18]; /* ring header at +0x188 {buf,cap@+8,head@+0xc,count@+0x10} of 0xc0 script holders, grown min 32 */
  uint8_t pad_1a0[0x208-0x1a0];
  int32_t next_holder_id;         /* +0x208 (ring+0x80): zeroed at start of 5e8710 (0x1405e8742), id=val then incl per clone in 5d39b0 (0x1405d3a9b) */
};
/* storm_addon_script_holder (above, 0xc0) clarified this session: ctor 0x1405d2850 sets
   embedded script vtable=c_playlist_lua_script (0x140b1cec0) at +0x18, source_type@+0xa8=4,
   default path str@+0xb0="data/missions/autosave" (0x140ba39f8, len 0x16); 5d39b0 clones it
   from registry holder+0x50 copying str@+8/str@+0xb0/type, id from owner+0x80 counter. */

/* --- appended 2026-12-08 (23:20 session, scan24/25): bbac8 writer + bb5a8 ring --- */

/* world+0xbbac8 is NOT owner+0xf8 (0xbb4d0+0xf8=0xbb5c8): it is the
   active_playlists str16 ring at cfg+0xc0, cfg embedded at world+0xbba08
   (full cfg layout in TYPES-K.h: active_playlists_c0, active_mods_d8,
   unlocked_components_f0, unlocked_research_108, missions_128).
   Writers: populate 0x140296f60 (clears cfg+0xc0 at 0x14029701a, appends
   settings_ctx ring elem.str16 at +0x250 via 0x1408e14a0 at 0x140297069;
   sole caller 0x140742016 probe==0) and serializer 0x140297840 via
   exchange 0x1408fe350 (name "active_playlists" 0x140b5c9c8 / child
   "playlist_name" 0x140b5c9e0 at 0x140297cb6). Readers copy it into
   owner+0xb0 candidate ring (5d6ca0/5d6ab0). */
struct storm_world_cfg_active_playlists_view {
  uint8_t pad_00[0xbbac8];
  uint8_t active_playlists_ring[0x18]; /* +0xbbac8 cfg+0xc0 {buf,cap@+8,head@+0xc,count@+0x10}; next ring cfg+0xd8 active_mods */
};

/* Ring header at world+0xbb5a8 (owner bb4d0+0xd8): initialized in world
   ctor-reset 0x1405e6940 (lea 0xbb5a8 at 0x1405e74d7), pushed into by
   instantiate_selected_addon_into_scene 0x1405e9820 (alloc 0x1b0 ctor
   0x1405cfa20, grow 0x1408e2260) and referenced by 0x1405e8ad0
   (lea 0xbb5a8 at 0x1405e92a1/0x1405e92b4). Elements are 0x1b0 scene/env
   objects (env-name selected constants moon/arctic_ocean/arid/track). */
struct storm_world_addon_scene_ring_view {
  uint8_t pad_00[0xbb5a8];
  uint8_t addon_scene_ptr_ring[0x18]; /* +0xbb5a8 {buf@+0,cap@+8,head@+0xc,count@+0x10} */
};

/* Ring header at world+0x1a0 (= selected ring owner+0x188 + 0x18): entries
   0x38B appended by append_entry38_to_ring_at_offset18 0x1405d31d0
   {type7@+0, id_dword@+0xc, id_word@+0x10, src qwords@+0x18/+0x20/+0x28};
   sole known appender c_script_operators slot15 0x140726f30. Cleared
   per-element by 0x1405d2c40 loop in 741cf0 probe==0 tail. */
struct storm_world_spawn_entry38_ring_view {
  uint8_t pad_00[0x1a0];
  uint8_t entry38_ring[0x18]; /* +0x1a0 {buf,cap@+8,head@+0xc,count@+0x10} of 0x38 entries */
};

/* Entry38 payload (0x38B) in ring above; consumer dispatch_addon_lifecycle_
   entry38 0x1405d2c40 switches on (int32)type@+0 (movslq, cmp<=7, table
   0x1405d31b0). Producers: c_script_operators slot15 0x140726f30 (helper
   0x1405d31d0 writes type7; inline appends write type0), drained in
   741cf0 tail @0x1407421a9 and in sim-step 7425a0 @0x140743537 (before
   playlist tick, gated holder+0xa69), ring freed+zeroed after each drain.
   type0->onVehicleSpawn(entry+8,word@+0x10,transform@+0x18,id@+0xc,+0x30)
   type1->onVehicleLoad([entry+8])      type2->onVehicleUnload([entry+8])
   type3->onVehicleTeleport(entry+8 ptr,word@+0x10 ptr,transform@+0x18)
   type4->onVehicleDespawn(entry+8 ptr,word@+0x10 ptr; word 0xffff -> -1)
   type5->onObjectLoad([entry+4])       type6->onObjectUnload([entry+4])
   type7->onGroupSpawn([entry+0xc],word@+0x10,transform@+0x18,+0x30) */
struct storm_addon_lifecycle_entry38 {
  int32_t type;          /* +0x00 0..7 (written as qword 0/7 by producers) */
  int32_t arg_at_4;      /* +0x04 id for type5/6 loops; type0 entries: +8 below */
  int32_t arg_at_8;      /* +0x08 id for type0/1/2/3/4 */
  int32_t id_at_c;       /* +0x0c id for type0 (stack) / type7 (deref) */
  uint16_t word_at_10;   /* +0x10 word id (0xffff = wildcard for type4) */
  uint16_t pad_12[3];
  double transform[3];   /* +0x18,+0x20,+0x28 position-ish doubles (types 0/3/7) */
  int32_t arg_at_30;     /* +0x30 extra id passed on stack for types 0/7 */
  uint32_t _pad_34;
};

/* Save/settings ctx passed as arg4(r9) through c_game_state_simulation
   slot1 0x1407a2e40 into 741cf0 (r13 there; factory 0x14084b0d0 arg3=r8,
   r13=mov r8 at 0x14084b11b). +0x218 str16 save name (factory compares vs
   "autosave" 0x140b17b90 at 0x14084c0bb-0x14084c124; len@+0x220 gates the
   working/scene.xml probe and tree_state load in 741cf0). Selected-addon
   ring referenced at ctx+0x240 by 5e8710/5e88c0; settings active_playlists
   source ring at ctx+0x250 copied by 296f60 into cfg+0xc0. */
struct storm_save_ctx_view {
  uint8_t pad_00[0x218];
  uint8_t save_name_str16[0x10]; /* +0x218 {buf,len@+0x220,cap@+0x224} */
  uint16_t pad_228[0x90/2];     /* +0x228 dword copied from world+0x6478 in probe branch */
  uint8_t selected_ring_240[0x10]; /* +0x240 {buf,cap@+8,head@+0xc,count@+0x10} stride-0x28 entries */
  uint8_t settings_playlists_ring_250[0x18]; /* +0x250 str16 ring */
};

/* c_game_state_simulation vtable @0x140b1b778 (COL 0x140bee530 @vtable-8,
   TD .?AUc_game_state_simulation@@ @0x140ccad90). slot1 (+0x08) is the
   0x99ed-byte one-time init called from factory loop 0x14084bdd2. */
struct storm_c_game_state_simulation_vtable_view {
  uint8_t col_ptr[8];            /* vtable-8 -> COL 0x140bee530 */
  void* slot0;                   /* 0x1407b9410 */
  void* slot1_virtual_8;         /* 0x1407a2e40 giant init (741cf0 caller) */
  void* slot2;                   /* 0x1407ac830 */
};

/* appended 2026-12-08 (23:33 session, scan30-32): application-state dispatch,
   type60 spawn-test-location event, save thread task, entry38 producers */

/* c_application_state_game vtable @0x140b104a0 (COL 0x140bf4210 @vtable-8,
   TD .?AUc_application_state_game@@ @0x140cdcc60). slot2 = factory
   0x14084b0d0 (constructs all states, calls their slot1 init loop);
   slot3 = 0x14084c850 enter-dispatch (loops this+0x338 ring calling
   slot4 @+0x20 then slot2 @+0x10 with ctx=r8 passed through); slot6 =
   0x14084d380 per-frame update. Factory stores sim at this+0xce190,
   arg2 at +0xce230, ctx at +0xce238 (head 0x14084b143-0x14084b158). */
struct storm_c_application_state_game_vtable_view {
  uint8_t col_ptr[8];            /* vtable-8 -> COL 0x140bf4210 */
  void* slot0;                   /* 0x14089b260 */
  void* slot1;                   /* 0x1408497d0 */
  void* slot2_virtual_16;        /* 0x14084b0d0 factory/init */
  void* slot3_virtual_24;        /* 0x14084c850 enter dispatch */
  void* slot4;                   /* 0x14084cbc0 */
  void* slot5;                   /* 0x14008fce0 ret-0 thunk */
  void* slot6;                   /* 0x14084d380 update */
};

/* game_to_logic type60 event (0x20B): vtable 0x140b881d0
   (c_event_game_to_logic_spawn_test_location, COL 0x140be0350, TD
   0x140ce4230), slot0 dtor 0x140695ed0 frees str buf + sized-free 0x20,
   slot1 thunk 0x1403b5060 returns 60. Built by enqueue helper
   0x140695c90 (path str consumed, +0x18=4 hardcoded, +0x1c=caller id)
   and pushed via 0x140236ed0. Dispatcher 0x140790850 type60 case reads
   str16@+8 -> 0x1405e8ad0 arg5, [+0x18] -> arg6 (builder type),
   [+0x1c] -> arg7 (ring lookup id). */
struct storm_event_game_to_logic_spawn_test_location {
  void* vtable;                  /* +0x00 0x140b881d0 */
  struct storm_str16 path;       /* +0x08 {buf@+8,len@+0x10,cap@+0x14} */
  int32_t source_type;           /* +0x18 (=4 from 0x140695c90) */
  int32_t lookup_id;             /* +0x1c caller-supplied */
};

/* c_game_save_thread_task vtable @0x140af9640 (COL 0x140bce7a8, TD
   .?AUc_game_save_thread_task@@ @0x140ce1770): only 2 slots, then
   string data in .rdata. slot1 (0x1405f4c50) is the save writer
   (working/scene.xml + working/tree_state.bin via 0x1401f1320). */
struct storm_c_game_save_thread_task_vtable_view {
  uint8_t col_ptr[8];            /* vtable-8 -> COL 0x140bce7a8 */
  void* slot0;                   /* 0x140795160 */
  void* slot1_virtual_8;         /* 0x1405f4c50 save writer */
};

/* Entry38 (0x38B, consumer 0x1405d2c40) producer census completed
   2026-12-08 (scan32 narrowed census + window dumps):
   type0 onVehicleSpawn: inline in c_script_operators slot15
     0x140726f30 (mov %rcx=0) and slot16 0x140727170 @0x1407276cb.
   type1 onVehicleLoad: inline in 0x1405ddc50 @0x1405dfa20 (movq $1).
   type2 onVehicleUnload: inline 0x1405ddc50 @0x1405e0224 (movq $2)
     + helper 0x1405d3280 (sole caller 0x1405d8e11 in 0x1405d8960,
     which also calls onVehicleDespawn dispatch 0x1405d48b0 directly).
   type3 onVehicleTeleport: inline movq $3 in c_script_operators
     slot17 0x14072b970 @0x14072bb9c (ring [this+0x10]+0x1a0),
     slot18 0x14072c4c0 @0x14072cdd2, slot22 0x14072a290 @0x14072aa15.
   type4 onVehicleDespawn: inline in 0x14084f550 @0x1408514ad
     (movq $4; word@+0x10=0xffff => consumer arg2=-1; id@+8 from a
     dword ring at [r14+0x123e8]).
   type5 onObjectLoad: inline 0x1405ddc50 @0x1405ddfb6 (movl $5, arg@+4).
   type6 onObjectUnload: inline 0x1405ddc50 @0x1405dfeb0 (movl $6, arg@+4).
   type7 onGroupSpawn: helper 0x1405d31d0 (sole caller slot15) +
     inline in slot16 0x140727170 @0x1407275ee (movl $7).
   All appends: grow 0x1408e2470 (min 32), div by cap, imul $0x38. */

/* appended 2026-12-09 (00:53 session): sim slot3/4 + app state-ring owner.
   Per-state transition in 0x14084e2b0: *0x20 on old current state, *0x18 on
   new state; app-game entry 0x14084c850: *0x20 on current, *0x10 on ALL
   ring states. Sim slot2 (0x1407ac830) therefore runs per app-game entry. */
struct storm_app_state_ring_owner_view {
  uint8_t fixed_step_entered_flag_330; /* +0x330 gate for 0x14084e0f0 post-enter (84e2b0) */
  uint8_t pending_ctx_flag_331;        /* +0x331 gate for 0x14084df30 pre-exit; cleared in 84c850 */
  uint8_t pad_332[6];
  void* ring_buf_338;                  /* +0x338 state ptr ring */
  uint32_t ring_cap_340;               /* +0x340 */
  uint32_t ring_head_344;              /* +0x344 */
  uint32_t ring_count_348;             /* +0x348 */
  uint32_t pad_34c;
  void* current_state_350;             /* +0x350 */
  int32_t current_id_358;              /* +0x358 (+0x35c pending/next id) */
  int32_t pending_id_35c;              /* +0x35c */
};

/* c_game_state_simulation slots 3/4 (vtable 0x140b1b778): slot3 enter
   0x1407ac920 (zeroes +0x1a10..0x1a48, +0x1a51=0x101ff01, +0x4e8/+0x4e9
   flags, logic event to arg3+0x5c0 queue); slot4 exit 0x1407aca70
   (deletes child ptrs at +0x588 via vcall*0x110, +0x590/+0x598 via
   vcall*0x450, nulls them). c_script_operators slots 19/20/21
   (0x14072ae10/0x14072b350/0x14072ac50): slot19 single-id delta move
   over world rings +0x30/+0x4cb0 (match [elem+4]), slot20 same over a
   container's dword id list (container matched by [elem+0xc4] in
   world+0x18 ring), slot21 AABB occupancy test over world+0x30 ring
   returning 1=free/0=occupied. None append entry38 entries. */

/* appended 2026-12-09: c_application inner state slots (inner = app+0x13d0,
   c_application vtable 0x140b18980, ctor 0x14089c3d0; mode init 4).
   [9a20] splash-screen state (0xb20 obj, getter slot16 0x1408974f0) and
   doubles as CURRENT state after transitions move [9a28]->[9a20];
   [9a28] pending state created by factory slot17 0x1408978c0 from the
   frame-loop tail (0x1408e1134) when [inner+0x10]!=0 (index in r8d:
   3 = game 0xce7c0 via ctor 0x140899650); [9a30] c_application_transition
   (0xa80, vtable 0x140b15180, getter slot15 0x140897290) - pacing/render
   overlay, NOT the game object; [9a38] 0xf0 object (17d580 queue target);
   [9a40] deleted in inner mode0 branch; [9a48] 0xd0 event object
   (vtable 0x140b1e920, [event+0xc8]=[9a28] snapshot at 0x1408ef7a5);
   [9a50] mode 0..4 written by frame loop branches (2->3 move at
   0x1408e0d15, 3->4 at 0x1408e0c58, 0->1 at 0x1408e0ef1).
   Transition 0x14089cc00 (sole caller shutdown 0x14089c5b0): modes 2/3/4
   call *0x18 (slot3) on [9a20] BEFORE *0x20 (slot4); mode2 first moves
   [9a28]->[9a20] (deleting old current via slot0). */
struct storm_application_inner_state_slots_view {
  void* current_state_9a20;    /* +0x9a20 splash/current */
  void* pending_state_9a28;    /* +0x9a28 factory-created next state */
  void* transition_obj_9a30;   /* +0x9a30 c_application_transition 0xa80 */
  void* obj_f0_9a38;           /* +0x9a38 */
  void* obj_9a40;              /* +0x9a40 */
  void* event_d0_9a48;         /* +0x9a48 */
  uint32_t mode_9a50;          /* +0x9a50 0..4 */
  uint32_t deadline_ms_9a54;   /* +0x9a54 pacing deadline (time_ms base) */
};

/* client-to-server request event (single-slot vtable, e.g. type 31
   update_time_of_day at vtable 0x140aff408, COL 0x140bc4b28): type id is
   a qword PAYLOAD at +8, not a vtable getter (slot0 = 0x14008fce0 ret-0
   stub). Built/read by C2S ring processor 0x140234dd0 (alloc by type id,
   slot0 call), pushed by sim slot3 (0x1407ac920: alloc 0x10, type 0x1f,
   into queue at ctx+0x5c0 when entering sim as child id 1/2/4) and by
   app-game update 0x14084d380 (type 0x2d at 0x14084dcd0). */
struct storm_c2s_request_event_header {
  void* vtable;                /* +0x00 single-slot vtable */
  uint64_t type_id;            /* +0x08 payload type (e.g. 0x1f) */
};

/* Correction (2026-12-09): type 0x1f update_time_of_day is PAYLOAD-FREE.
   Read-mode alloc in 0x140234dd0 at 0x1402357d2: alloc 0x10, qword 0x1f
   at +8, vtable 0x140aff408, then slot0 stub (ret-0) called - nothing
   filled. Write mode (stream+0x14==1 branch at 0x140234e73) writes
   [node+8] as the id dword and calls the same stub. So on the wire a
   mode change is just the bare id; any clock value must travel in the
   outer sender field or implicitly (both peers start at scale 1). The
   ctx+0x5c0 producer queue (sim slot3 / app-game update) drain was NOT
   found this session: no 694230 try_pop caller uses it (only ce600/
   ce6b8 queues), frame funcs contain no imm32 0x5c0, and app-relative
   disp 0x12680 occurs only in unrelated func 0x140001da0 (scan48). */

/* c_script_operators Lua names pinned 2026-12-09: slot19 (0x14072ae10)
   = server.moveVehicle (wrapper 0x1405a4ee0, *0x98 site 0x1405a5092),
   slot20 (0x14072b350) = server.moveGroup (wrapper 0x1405a5160, *0xa0
   site 0x1405a5312), slot21 (0x14072ac50) = server.isLocationClear
   (wrapper 0x1405a63c0, *0xa8 site 0x1405a656c). Safe variants map to the
   same slots (5a53e0->slot19 @0x1405a5592, 5a5660->slot20 @0x1405a5812,
   census only). Wrapper operator object: rcx=[upvalue_payload+8] where
   upvalue payload is script ctx+0x28 userdata (tt7: +0x28 at 0x1405a641c);
   operators object [this+0x10] = world. */

/* C2S outer request message (vtable 0x140b8a558, COL 0x140bf73b0, TD
   .?AUc_network_message_client_to_server_request@@, SINGLE slot
   0x14023ca90): created by 0x14023d950 (alloc 0xd0, type qword 3 at +8,
   u16 id at +0x10 from dx, inner ticket ring at +0x18 zeroed, sync
   inited at +0x30) and pushed into peer send ring at peer+0xd8 by both
   frame loops (heavy 0x14086a6f9: id=[session+0x338], ring owner
   [session+0x188]+0xd8; light 0x14086d147 similarly). slot0 exchanges
   u16 ids at +0x10 with the stream, then tail-jmps inner-ring serialize
   0x140234dd0 with rcx=this+0x18 (0x14023cac3). Inner elements are
   storm_c2s_request_event_header objects (type qword at +8) built per
   frame by batch builder 0x140868780 (types 1,3,4,0x2f,0x30,0x34,0x64,
   0x65,0x66 pushed via ticket push 0x140236ed0 into the outer ring;
   heavy path builds into a stack temp ring at [rbp+0xe0] then swaps the
   0x18-byte header into outer+0x18 at 0x14086a701-0x14086a748). */
struct storm_c2s_outer_request_message {
  void* vtable;                /* +0x00 0x140b8a558 single slot */
  uint64_t type_id;            /* +0x08 = 3 in create func */
  uint16_t sender_peer_id;     /* +0x10 exchanged with stream in slot0; set from dx at create (heavy frame passes [session+0x338] u16 at 0x14086a6f2) - worker-A correction, re-verified 2026-12-09 */
  /* +0x18 ticket ring header {buf,cap@+8,head@+0xc,count@+0x10} */
  /* +0x30 ticket sync block (mutex@+0x30, condvar@+0x50 rel, counters) */
};

/* app ctx = inner+8 (c_application inner subobj at app+0x13d0; frame
   loop passes lea 0x8(%rsi) as r8/arg3 to game slot6 at 0x1408e0f95,
   which flows 0x14084d380 r14 -> 0x14084e2b0 r8 -> sim slot3
   0x1407ac920 arg3). Fields proven on THIS object: ticket queue header
   at +0x5c0 (producers: sim slot3 type 0x1f at 0x1407aca0e, app-game
   update type 0x2d at 0x14084dcec; sync at +0x5d8). Drain of this queue
   NOT found (no try_pop site, no 234dd0 rcx=ctx+0x5c0 caller; sole
   234dd0 entry is the outer slot0 tail-jmp above). Factory-ctx fields
   (save-name str16 at +0x218/len+0x220, diagnostics byte +0x233) are
   on the slot2/slot3 arg3 object; identity with inner+8 is plausible
   (same lea pattern in frame calls) but NOT proven - see
   storm_save_ctx_view. */
struct storm_app_ctx_inner8_view {
  uint8_t field_00[0x5c0];        /* +0x00..0x5bf opaque; byte +0x60 copied to sim+0x4e9 in sim slot3 */
  uint8_t queue_5c0[0x68];       /* +0x5c0 ticket ring {buf,cap@+8,head@+0xc,count@+0x10}; sync at +0x5d8 */
};

/* appended 2026-12-09: mm_http_manager_task (alloc 0xf8 in submitter
   0x1402e7090; ctor 0x1402664b0; vtable 0x140b02390, COL 0x140bc2370,
   TD .?AUmm_http_manager_task@@; slot1 execute 0x140190180).
   Pool/pending rings live on the owning c_microprocessor_lua_script
   subobj (see storm_microprocessor_lua_script above): pool ptr-ring at
   +0x28 {buf,cap@+0x30,head@+0x34,count@+0x38} (submission push
   0x1402e7100), pending ptr-ring at +0x40 {buf,cap@+0x48,head@+0x4c,
   count@+0x50} (registration gate count<4 in 0x1402e7250 @0x1402e7280;
   pool-count!=0 gate is dword [+0x38] @0x1402e7279). */
struct storm_http_manager_task {
  void* vtable;                /* +0x00 0x140b02390 (slot0 0x1402665f0, slot1 0x140190180) */
  uint32_t field_08;           /* +0x08 zeroed in ctor */
  uint8_t pad_0c[4];
  uint8_t sync_10[0xa8];       /* +0x10 mutex/sync block init via 0x14095e8a0 edx=2 in ctor; locked check 0x14017d0a0 locks at +0x10 */
  struct storm_str16 host;     /* +0xb8 submitter sets literal "127.0.0.1" (len9 @0x140b62d38 via 0x1401903f0); execute converts via pw_msvc_string assign 0x140172fb0 */
  struct storm_str16 url_or_response; /* +0xc8 Lua URL at submit; worker response thereafter (delivery copies from here, len@+0xd0) */
  int32_t request_id;          /* +0xd8 ctor default 0x50; lua async.httpGet arg1 via 0x1401903f0 */
  int32_t timeout_ms;          /* +0xdc ctor 0x2710 (10000); httpGet submitter passes 1000; execute deadline = start_ms + this */
  int32_t status;              /* +0xe0 0=pending (ctor qword store covers +0xdc/+0xe0); 2=timeout (execute 0x140190357); success value not opened */
  struct storm_str16 response2; /* +0xe8 second delivery string (len@+0xf0); execute timeout path writes "timeout" len7 @0x140b86ac8 */
};

/* appended 2026-12-09 (worker-G scan50 session): CORRECTIONS to
   storm_http_manager_task comments above - +0xc8 str16 stays the Lua URL
   for the task lifetime (execute passes [task+0xc8] as URL to 0x14018ea80
   at 0x1401902c1; delivery s1 = this URL echoed back); +0xe0 status:
   0=pending, 1=success (done cb 0x140190170 movl $1,[rdx+0xe0]), 2=timeout
   (execute 0x140190357, which also writes "timeout" into +0xe8 str16);
   +0xe8 str16 = response body, appended byte-by-byte by data cb
   0x1401900d0 (reserve 0x14017ca10 called per byte at 0x14019011a);
   delivery s2 = this body. Host at +0xb8 likewise stays host. */
struct storm_scene_sender_view {
  uint8_t pad_00_58[0x58];
  void* ctx_58;                 /* +0x58 ctx passed to fallback sender-name builder 0x14031f210 */
  uint8_t pad_60_a8[0x48];
  struct storm_str16 sender_name_a8; /* +0xa8 {buf@+0xa8, len@+0xb0, cap@+0xb4}; copied out by get_sender_name 0x14032b950 when [vt+0x2b0](this) */
};

/* --- sess52: microprocessor bridge entries + vehicle_like + editor registry --- */
struct storm_microprocessor_bridge_entry { /* factory 0x1403919b0 products, sizes 0xb8/0x1b8/0x4e8/0x108 by type 1/6/7/8 (type0 bool also 0xb8) */
  void* vtable;               /* +0x00 c_microprocessor_component_bridge_{bool,f32,composite,video,audio}_{input,output} */
  int32_t bridge_id;          /* +0x08 assigned from vehicle_like+0x70 next_id counter at 0x140391941 */
  float saved_f0c;            /* +0x0c carried over from replaced entry (xmm6 at 0x14039175f) */
  float saved_f10;            /* +0x10 carried over (xmm7) */
  void** out_buf;             /* +0x20 ring header (output logic nodes): targ for slot+0x50 arg2 in helper 0x14038f340 */
  uint32_t out_cap;           /* +0x28 (divisor in helper at 0x14038f41f) */
  uint32_t out_head;          /* +0x2c */
  uint32_t out_count;         /* +0x30 (helper gate: child+0x1c < entry+0x30) */
  void** in_buf;              /* +0x38 ring header (input logic nodes at embedded +0x50): iterated by collect/replace */
  uint32_t in_cap;            /* +0x40 */
  uint32_t in_head;           /* +0x44 */
  uint32_t in_count;          /* +0x48 */
}; /* embedded input logic node at +0x50; embedded output logic node at +0x90 (0xb8 type) / +0x110 (0x1b8 composite) / +0x2a8 (0x4e8 video) / +0xb8 (0x108 audio) per ctor dumps sess52 */
struct storm_vehicle_like_microprocessor { /* embedded at editor+0x118 and at [394840 rcx]+0x148; first arg to 0x1403916f0/0x140391620 */
  uint8_t pad_00[0x18];
  void* field_18;             /* +0x18 passed as arg2 to 0x140390ca0 after detach (null-checked 0x14039181b) */
  uint8_t pad_20[0x28];
  void** request_buf;         /* +0x48 spawn-request ring {buf@0x48,cap@0x50,head@0x54,count@0x58}; req fields: +0x30 variant, +0x34 type, +0x48 out_entry, +0x50 out_id */
  uint32_t request_cap;       /* +0x50 */
  uint32_t request_head;      /* +0x54 */
  uint32_t request_count;     /* +0x58 */
  uint8_t pad_5c[0x14];
  int32_t next_bridge_id;     /* +0x70 incl'd at replace 0x140391934, stored to new entry+8 */
  uint8_t pad_74[4];
  uint8_t registry_78[0x98];  /* +0x78 owner subobject for helper 0x14038f340: rings below are relative to +0x78 */
  /* owner+0x98 ring == vehicle_like+0x110, owner+0xb0 ring == vehicle_like+0x128 (bridge entries), owner+0xe0/+0xf8 categorized rings filled by collect 0x14038f120 */
};
struct storm_logic_node_input_f32 { /* vt 0x140b7c800, embedded at bridge+0x50 */
  void* vtable;               /* +0x00 */
  uint8_t pad_08[0x10];
  int32_t linked_bridge_id;   /* +0x18 (0 = unlinked; helper skips registry search, child idx at +0x1c) */
  int32_t output_index;       /* +0x1c */
  uint8_t pad_20[0x10];
  void* linked_output_value;  /* +0x30 set by slot10 0x140374210 (null when arg2==0) */
};

/* --- sess53 (2026-12-09): microprocessor tick graph + http ring correction --- */
struct storm_microprocessor_owner_rings_view {
  /* Owner subobject passed to evaluate_microprocessor_component_graph
     0x14038f810 (rcx=rbx). For c_scene_vehicle_component_microprocessor the
     owner is embedded at this+0x1c0. Ring headers are ptr-rings
     {buf@+0, cap@+8, head@+0xc, count@+0x10} relative to each ring base.
     Entries in rings A/B/C/D share this same layout recursively (phase5
     recurses 0x14038f810 on ring-B entries) and carry a sub-element array
     at +0x38 {buf@+0x38, mod@+0x40, off@+0x44, count@+0x48} plus a linked-out
     pointer array at +0x20 (divisor +0x28, base +0x2c). */
  uint8_t pad_00[0x98];
  void* ringA_buf;            /* +0x98 entries: slot10 (*0x50) called directly in phase4, subelems slot12 */
  uint32_t ringA_cap;         /* +0xa0 */
  uint32_t ringA_head;        /* +0xa4 */
  uint32_t ringA_count;       /* +0xa8 */
  uint8_t pad_ac[0x1c];
  void* ringB_buf;            /* +0xc8 entries: recurse 0x14038f810 (phase5); nested subelems slot12 (phase3) */
  uint32_t ringB_cap;         /* +0xd0 */
  uint32_t ringB_head;        /* +0xd4 */
  uint32_t ringB_count;       /* +0xd8 */
  uint8_t pad_dc[4];
  void* ringC_buf;            /* +0xe0 subelems: slot13 (*0x68) with linked-out arg (phase1) */
  uint32_t ringC_cap;         /* +0xe8 */
  uint32_t ringC_head;        /* +0xec */
  uint32_t ringC_count;       /* +0xf0 */
  uint8_t pad_f4[4];
  void* ringD_buf;            /* +0xf8 subelems: slot12 then slot13 (phase6) */
  uint32_t ringD_cap;         /* +0x100 */
  uint32_t ringD_head;        /* +0x104 */
  uint32_t ringD_count;       /* +0x108 */
};

struct storm_scene_microprocessor_comp_view {
  /* c_scene_vehicle_component_microprocessor (vtable 0x140b90a28), fields
     observed in slot107 tick 0x140396aa0. Total size not pinned here. */
  void* vtable;               /* +0x00 */
  int32_t mode;               /* +0x08: 1=counter/evaluate, 0= evaluate path (<=1 unsigned), >1=clear-links branch */
  uint8_t pad_0c[0x1b4];
  struct storm_microprocessor_owner_rings_view graph_owner; /* +0x1c0 embedded owner for 0x14038f810 */
  /* +0x270 ring {buf@0x270,cap@0x278,head@0x27c,count@0x280}: subelems get
     slot11 (*0x58) pre-loop and slot9 (*0x48) post-loop in tick. */
  /* +0x370/+0x3d0/+0x400/+0x430 rings: clear-link loops only when mode>1. */
  int32_t tick_counter;       /* +0x450: increments/wraps in mode==1 (period math div5 at 0x140396ac2-b06) */
  int32_t tick_period_src;    /* +0x454 */
};

/* CORRECTION to storm_microprocessor_lua_script above: the ptr-ring at
   script+0x40 {buf@+0x40, cap@+0x48, head@+0x4c, count@+0x50} is the ACTIVE
   http-task ring (mm_http_manager_task*), filled only by process
   0x1402e7250 (push at 0x1402e72f4 after submit 0x14017d580, active cap 4
   gate cmp [script+0x50],4 at 0x1402e7280) and drained in the same function
   when locked_flag [task+8]!=0 && [task+0xe0]!=0. The +0x28 ring is the
   unsubmitted pool. Destructor slot1 0x1402e71c0 waits on the +0x40 ring. */

/* appended 2026-12-09 sess55: http task lifetime / pool-drain evidence.
   Thread-task queue submit 0x14017d580 sets [task+0xb0]=1 (queued byte) then
   state-set 0x14017d010(task, state=0): under mutex +0x10, xchg state into
   [task+8], cond-signal +0x68. So POOL tasks (script+0x28 ring; never queued)
   have [task+0xb0]==0 and no worker thread: deleting dtor slot0 0x1402665f0
   (free str16 bufs +0xb8/+0xc8/+0xe8, destructor-body 0x14017cf50 whose
   cond-wait on +0xb0 returns immediately, sized free 0xf8) is safe on them.
   ACTIVE tasks (+0x40 ring, [task+0xb0]==1) must only be waited on (dtor spin),
   never synchronously deleted. vtable 0x140b02390 = {slot0 0x1402665f0,
   slot1 execute 0x140190180}; base mm_thread_task vtable 0x140b6d360.
   Queue/task field notes (+0xb0 queued byte, +0x68 cond, +0x10 mutex) are
   already in storm_http_manager_task above; this block only adds the
   pool-vs-active delete safety distinction. */

/* --- appended 2026-12-09 (sess63): Steam UGC async-enum job + addon scan --- */

/* Steam context global at 0x140cc5690 (38B stride, adjacent ctxs follow).
   +0x00 initializer fn ptr (0x1401895d0: GetHSteamUser + FindOrCreateUserInterface
   STEAMUGC_INTERFACE_VERSION017 @0x140b853f8 -> [ctx]); +0x08 interface ptr
   (0 initially, filled by SteamInternal_ContextInit pattern: lea ctx, call
   IAT 0x140a97be8, mov [rax] -> iface, then [iface vt+off] calls).
   Vtable offsets seen in addon scan/submit: +0x240 (GetItemInstallInfo-ish
   flag test bit2), +0x248 (GetItemInstallPath-ish, 0x200 buf), +0x98 (cancel),
   +0x20 (GetAPICallResult-ish), +0x00 (submit). */
struct storm_steam_ugc_context {
  void* initializer;        /* +0x00 = 0x1401895d0 */
  void* interface_ptr;      /* +0x08 lazy iface */
  uint8_t pad_10[0x18-0x10];
  uint64_t field_18;        /* +0x18 = 1 in image */
  void* field_20;           /* +0x20 = 0x140189420 in image */
  uint8_t pad_28[0x38-0x28];
  void* field_38;           /* +0x38 = 0x1401893d0 in image (next ctx) */
};

/* Async enumeration job (owner+0x48 subobj in 0x1405d6f10; generic submit
   0x1401f7560). Single-slot (no vtable): callback/ctx at +0x00/+0x08,
   CCallResult embedded at +0x10 (handle+0x20? per K: handle at +0x20,
   self ptr +0x28, Run fn +0x30=0x1401f7320), query handle at +0x38,
   page counter at +0x40 (incremented on count==50 pagination),
   filter ring at +0x48 (grown by copy 0x1401f7160). */
struct storm_steam_callresult_job {
  void* callback;           /* +0x00 user fn (ring*, ctx*) */
  void* callback_ctx;       /* +0x08 owner ptr */
  uint8_t ccresult_10[0x10]; /* +0x10 CCallResult base */
  void* ccresult_handle;    /* +0x20 APICall handle (from submit vcall) */
  void* ccresult_self;      /* +0x28 = job ptr */
  void* ccresult_run;       /* +0x30 = 0x1401f7320 trampoline */
  int64_t query_handle;     /* +0x38 = -1 when idle/cancelled */
  int32_t page_counter;     /* +0x40 pagination */
  uint8_t pad_44[0x48-0x44];
  uint8_t filter_ring[0x18]; /* +0x48 str16 ring {buf,cap@+8,head@+c,count@+10} */
};

/* --- appended 2026-12-09 (sess64): Lua 5.3 core VM fields (global_State / lua_State) ---
   lua_newstate @0x1400b5080 allocates 0x610 bytes = lua_State(0xd8) + global_State(0x538).
   lua_State* L; g = [L+0x18]. All offsets verified in d_newstate.txt. */
struct storm_global_state_view {
  void* frealloc;           /* +0x00 host allocator 0x14009b380 (l_alloc) */
  void* ud;                 /* +0x08 = 0 (ud passed to lua_newstate) */
  uint8_t pad_10[0x10-0x10];
  size_t totalbytes;        /* +0x10 running Lua heap bytes (luaC_step idle add/store @0x1400a6231/6257; luaM_realloc_ does NOT write this field -- sess68 correction) */
  uint64_t gcdebt_18;       /* +0x18 GC DEBT (luaM_realloc_ accounting add @0x1400ac011; read by luaC_step @0x1400a61d6 as budget input; written back @0x1400a6253). CORRECTION sess68: sess64 swapped +0x10/+0x18 -- this field is debt, +0x10 above is totalbytes. */
  uint8_t pad_20[0x30-0x20];
  void* registry;           /* +0x30 */
  uint8_t pad_38[0x50-0x38];
  uint64_t rand_seed;       /* +0x50 from 0x1409b652c hash of stack (%rsp xor cookie) */
  uint8_t pad_58[0xb0-0x58];
  int32_t gcstate_b0;       /* +0xb0 = 0 at create */
  int32_t gcstepmul_b4;     /* +0xb4 = 0xc8 (200) at create @0x1400b5237 — luaC_step divisor (1000/stepmul mix) */
  int32_t gcpause_b8;       /* +0xb8 = 0xc8 (200) at create @0x1400b5241 — GC pause % multiplier; NEVER retuned by engine (binary-wide movl scan finds only the create writes in the Lua range) */
  uint8_t pad_bc[0xc0-0xbc];
  void* panicfn;            /* +0xc0 = 0 initially; engine overwrites with 0x14009b3b0 at all 4 create sites */
  void* mainthread;         /* +0xc8 = L (self) @0x1400b5170 */
  void* base_globals_table; /* +0xd0 = 0x140add1a8 set by luaopen_g_tables */
};
struct storm_lua_state_core_view {
  uint8_t pad_00[0xa8];
  void* hook_fn;            /* +0xa8 per-class exec-limit hook (60B? comp 0x14032ee90 / playlist 0x14059ef40 / micro 0x1402e81f0) installed in slot3 tails; called by luaD_hook 0x1400a2a80 */
  uint8_t pad_b0[0xbc-0xb0];
  int32_t hookcount_base;   /* +0xbc: micro 100 (0x64 @0x1402e7f5d) / comp+playlist 1000 (0x3e8 @0x14032edfd/0x14059decd) — reload value when hookcount hits 0 */
  int32_t hookcount;        /* +0xc0: same initial; decremented per instruction by lua_check_hook */
  uint8_t pad_c4[4];
  uint8_t hookmask;         /* +0xc8: micro 0xa / comp+playlist 0x8 (LUA_MASKCOUNT) — bit3 set so count hooks fire */
  uint8_t pad_c9[3];
  uint8_t allowhook;        /* +0xcc = 1 at create @0x1400b5156; cleared around hook call */
};

/* --- appended 2026-12-09 (sess65): Lua stack / call-depth fields (lua_State offsets) ---
   lua_State* L fields verified in d_newstate_full.txt + d_a2790.txt + d_29f0.txt + d_3200.txt. */
struct storm_lua_state_stack_view {
  void* top;                /* +0x10 stack top pointer (TValue*); advanced by luaD_growstack wrappers */
  void* ci;                 /* +0x20 current CallInfo* (checked by luaD_growstack_to_fit walk) */
  void* stack_last;         /* +0x30 = stackbuf + (stacksize-5)*16 (set in raw realloc @0x1400a2803) */
  void* stackbuf;           /* +0x38 TValue array base (luaM_realloc_ target, slot=16B) */
  uint8_t pad_40[0xb8-0x40];
  int32_t stacksize;      /* +0xb8 current stack slots (init 0 at create @0x1400b5125; cap 0xf4240=1000000) */
  uint8_t pad_bc[0xc6-0xbc];
  int16_t nCcalls;          /* +0xc6 C call depth (inc/dec in luaD_call_c_depth_limited 0x1400a3200; init 1 @0x1400b50df as word 0x0001) */
  uint8_t allowhook2;       /* +0xcc already in storm_lua_state_core_view (byte=1 at create) */
};

/* --- appended 2026-12-09 (sess66): Lua CallInfo (lua_State base ci at L+0x60) ---
   sizeof = 0x48 (osize in luaF_free_extra_callinfos frees @0x1400b49fe). Base ci ends
   at L+0xa8 = hook_fn offset in storm_lua_state_core_view (consistency cross-check). */
struct storm_callinfo_view {
  void* func;              /* +0x00 StkId func slot; base ci = stackbuf @0x1400b4c6f */
  void* top;               /* +0x08 StkId top; base ci = stackbuf+0x150 @0x1400b4c89 */
  void* savedpc;           /* +0x10; base ci zeroed @0x1400b4c5e */
  void* previous;          /* +0x18 chain link (walked by free-extra-ci + grow-to-fit) */
  void* next;              /* +0x20; base ci self-linked @0x1400b4c85 */
  uint8_t pad_28[0x42-0x28];
  uint16_t ci_flags;       /* +0x42 word zeroed for base ci @0x1400b4c6a */
  uint8_t pad_44[0x48-0x44];
};
/* sess66 note: lua_State +0xa word counter — incw in C dispatch 0x1400a2d70
   (@0x1400a2fa4/@0x1400a3120), decremented once per extra-ci free in
   luaF_free_extra_callinfos 0x1400b49c0 @0x1400b4a03. Distinct from +0xc6 nCcalls. */

/* --- appended 2026-12-09 (sess67): luaD_hook event block (rdx=&block passed to hook fn) ---
   Built on caller stack in luaD_hook 0x1400a2a80 (sub 0xc8, lea 0x20(rsp),rdx @0x1400a2b52; event edx@[rsp+0x20],
   line r8d@[rsp+0x48]). Hooks read event (micro sess67: rbp=rdx) and line/stackpos.
   lua_check_hook count path: event=3 @0x1400a24cf, line=-1 (lea 4(rbp) with rbp=-1). */
struct storm_lua_hook_event_view {
  int32_t event;           /* +0x00: 1=call/return-yield, 2=line, 3=count (lua_check_hook @0x1400a24d2/253f) */
  uint8_t pad_04[0x28-0x04];
  int32_t line;            /* +0x28: hook line read by micro hook @0x1402e8272 (mov 0x28(%rbp)) for timeout msg */
  uint8_t pad_2c[0x48-0x2c];
  int32_t extra;           /* +0x48: r8d spill @0x1400a2af0 (line arg mirror) */
};

/* --- appended 2026-12-09 (sess68): luaM_realloc_ argument/accounting view ---
   lua_State* L (rcx), g=[L+0x18] (rdi). osize_eff derivation: cmovne @0x1400abfcd. */
struct storm_lua_realloc_view {
  void* block;              /* rdx/r15: block to realloc (NULL = fresh alloc) */
  size_t osize;             /* r8/r14: old size (ignored when block==NULL) */
  size_t nsize;             /* r9/rbx: new size (0 = free) */
  size_t osize_eff;         /* rbp: block?osize:0 -- used in accounting delta */
  size_t totalbytes;        /* [g+0x10] (see storm_global_state_view; NOT written by luaM_realloc_) */
  int64_t gcdebt;           /* [g+0x18]: += (nsize - osize_eff) on every success/free @0x1400ac011 */
  void* registry_guard;     /* [g+0xd0] = 0x140add1a8 (luaopen_g_tables @0x1400b4f22); NULL skips GC retry */
};

/* --- appended 2026-12-09 (sess69): micro slot120 collect + render/draw dispatch views ---
   Vtable 0x140b90a28 c_scene_vehicle_component_microprocessor (COL 0x140bcd928). */
struct storm_microprocessor_graph_owner_view {
  uint8_t pad_000[0x148];
  uint8_t subobj_148[0x78];    /* +0x148: resolve/collect sub-ring owner (0x140391620/0x1403921c0/0x1403923e0 in 0x140394eb0) */
  uint8_t pad_1c0[0x1c0-0x1c0];
  /* +0x1c0 embedded evaluator owner (rings +0x98/+0xb0/+0xc8/+0xe0/+0xf8 rel. to owner) -- thunk 0x140394ea0 adds 0x1c0 */
  uint8_t pad_1c0b[0x358-0x1c0];
  uint8_t src_rings_358[0x108]; /* +0x358..+0x460: 10x {buf,mod,off,count,hb} ptr-rings copied into dest ring at +0xb8 by slot120 0x140394840 */
  uint8_t pad_460[0x4];
  uint32_t hb_454;              /* +0x454: hashed/write-barrier dword written by slot3 0x140394e10 (11*a+13*b+7*c+0x7c00 mod 30) */
};
struct storm_scene_lua_render_view {
  void* argblock_340;           /* +0x340: 4x4 qword block[0] (this+0x340, copied from arg2 by 0x14033a300) */
  uint8_t blocks_340[0x100];    /* +0x340..+0x440: render arg blocks (4 blocks of 4 qwords) */
  uint8_t flags_448[6];         /* +0x448..+0x44d: 5 flag bytes + dword (stack args 0x40..0x68) */
  uint32_t state_1b0;          /* +0x1b0: 5 on onRender failure @0x14033a49d; 2 on onTick failure (sess59) */
  uint32_t stamp_1b8;           /* +0x1b8: time_ms stamp @0x14033a3e6 (hook budget base) */
};

/* --- appended 2026-12-09 (sess70): scene-comp clientside render dispatch (slot142 onRender) ---
   Vtables: lua 0x140b65110 (COL 0x140be3ad0), logic_gate 0x140b75010, flag 0x140afeae8.
   Per-element loop in 0x1404a9350 over ptr-ring at comp+0x408 (buf/mod/off/count fields). */
struct storm_scene_comp_render_ring_view {
  void* buf_408;              /* +0x408: ptr-ring buffer (divl-mod indexed @0x1404a93d9) */
  uint32_t mod_410;           /* +0x410: ring modulus */
  uint32_t off_414;           /* +0x414: ring offset */
  uint32_t count_418;         /* +0x418: element count (gate vs counter @0x1404a93c6) */
  uint8_t pad_41c[0x468-0x41c];
  /* slot beats per elem (0x1404a9350): *0x460 slot140 gate @0x1404a93f1, *0x468 slot141 @0x1404a940a,
     *0x470 slot142 = onRender (lua impl 0x14033a300) @0x1404a965e, *0x478 slot143 after. */
  void* slot142_onrender;     /* vtable byte+0x470; lua-comp impl stamps [+0x1b8], calls onRender */
};

/* sess71 (worker-G): scene-comp tick dispatch chain. tick_all_vehicle_components
   0x14054bb20 (3198B) is the sole FF/2 disp0x358 caller @0x14054c1b6;
   slot107 on vtable 0x140b65110 = 0x140339e20. No struct layout claimed. */

/* --- appended 2026-12-09 (sess78): vehicle-editor microprocessor.xml temp-write view ---
   write_microprocessor_definition_to_temp 0x1403906a0 (423B, sole E8 @0x1407c5098 in vehicle_editor_command_big_switch 0x1407c4720).
   Args: rcx=comp_owner (this+0x118), rdx=out_str16, r8=mgr-holder ([+8]=mgr), r9=&rel_path("microprocessor.xml"). */
struct storm_write_microprocessor_temp_view {
  void* comp_owner;        /* rcx/rbx: comp owner (this+0x118 at call site) */
  void* out_str16;         /* rdx/rdi: output temp-path str16 (returned in rax @0x14039082c) */
  void* mgr_holder_8;      /* r8/r14: holder whose +8 is the fs mgr passed to 0x1401f1ce0 as rdx */
  storm_str16* rel_path;   /* r9/rsi: "microprocessor.xml" built by caller @0x1407c5051-80 */
  uint8_t doc_4a0[0x4a0];  /* stack XML doc scratch (alloc 0x14095ca68 @0x1403906e8, ctor 0x140190570); mode from [rbp+0x27] selects 0x14093c3b0 serialize vs manual copy */
  uint8_t temp_data[0x28]; /* serialized data temp at [rbp-0x21]: buf/len/cap (reserve 0x14017ca10 path); written by 0x1401f1ce0 */
};
/* --- appended 2026-12-09 (sess80): microprocessor-comp slot adjacencies on vtable 0x140b90a28 ---
   COL 0x140bcd928 TD .?AUc_scene_vehicle_component_microprocessor@@. Slot3 0x140394e10
   (no .pdata entry; sole qword ref slot byte+0x18 @0x140b90a40) writes the +0x454
   dword below; slot101 0x140394e50 (no .pdata; sole ref byte+0x328 @0x140b90d50)
   is the setter for slot8_arg_44c; slot134 0x140394e60 reads it @0x140394e79.
   Slot3 hash inputs (sess80 d_394e10_tail.txt): a=[+0x18]x7, b=[+0x1c]x0xb,
   c=[+0x20]x0xd, plus 0x7c00, mod 30 via magic 0x88888889. NOTE field alias:
   storm_microprocessor_graph_owner_view calls +0x454 hb_454 and
   storm_scene_microprocessor_comp_view calls +0x454 tick_period_src (read by
   slot107 tick div5 path, sess53) -- SAME offset, two G views; slot3 is the
   writer, tick is a reader. Do not treat as two fields. */
struct storm_microprocessor_comp_slots80_view {
  uint8_t pad_000[0x44c];
  int32_t slot8_arg_44c;       /* +0x44c: slot101 setter 0x140394e50 ([rcx+0x44c]=r9d); read @0x140394e79 as arg3 to dispatch_slot8_broadcast 0x14038f630 */
  int32_t tick_counter_450;    /* +0x450: slot107 period counter (sess53; = tick_counter in scene_comp_view) */
  uint32_t hash_454;           /* +0x454: slot3 hash result @0x140394e3a; alias hb_454/tick_period_src above */
};

/* --- appended 2026-12-09 (sess88): Lua string pattern MatchState (ms) ---
   Built on stack in find/match core 0x1400b6d70 @0x1400b6fc3.. (rsp+0x40 block:
   src=arg1 str @+0x40, e1=arg1+len @+0x48, src_end=arg2+len @+0x50, L=ms @+0x58,
   level=0xc8 @+0x60 -- wait: +0x60 is the *depth* 200 constant (0xc8 @0x1400b6fda);
   the capture-level BYTE is ms+0x24, set to narg (bl) @0x1400b6ff3 storage +0x64).
   In the core, ms points at rsp+0x40; in gsub (0x1400b7720 loop) ms is the
   lua_Buffer-adjacent block. Offsets below are relative to ms base.
   Verified reads: [ms] s1 @0x1400b6c6d(sub), [ms+0x28] e1 @0x1400b6c6d,
   [ms+0x10] src_end @0x1400b63b0/d5, [ms+0x18] L @0x1400b63e4,
   [ms+0x24] uint8 level (capture count) @0x1400b6c24. Capture slots s1/e1 pairs
   live at ms+0x30 + n*16 (from match_step '(' handling @0x1400b67de: cmp -0x31).
   Stock Lua 5.3.5 MatchState ordering is (s1, e1, src, matchdepth, level,
   capture[32]); this build stores level byte at +0x24, consistent with
   capture array starting at +0x28? NO -- +0x28 is e1. The +0x30 base fits:
   +0x00..0x27 header (6 qwords + level byte in +0x24 word), captures from +0x30.
   Header word at +0x20 holds the level byte (movzbl 0x24(%rcx) @0x1400b6c24).
   Treat [ms+0x20..0x27] as uint32 level_holder with level in its top byte. */
struct storm_lua_match_state_view {
  const char* s1_00;            /* +0x00 subject start (whole-match low) */
  const char* e1_08;            /* +0x08 (unused in head reads; s1 copy base) */
  const char* src_end_10;       /* +0x10 pattern end (src_end) */
  void* lua_state_18;           /* +0x18 lua_State* L */
  uint32_t level_holder_20;     /* +0x20: capture level byte at +0x24 (movzbl) */
  const char* e1_28;            /* +0x28 subject end (whole-match high) */
  /* +0x30.. captures[32]: { const char* s1; const char* e1; } 16B each (-1/-2 sentinels for open captures) */
  uint8_t captures_30[0x200];
};

/* --- appended 2026-12-09 (sess95): global_State GC fields (corrected offsets; supersedes sess64 pad_58..pad_bc gaps in storm_global_state_view) ---
   Verified in luaC_singlestep 0x1400a5f00 / luaC_atomic 0x1400a58a0 / luaC_propagatemark_one 0x1400a53e0 / luaC_separate_weak_tables 0x1400a4c00:
   +0x54 uint8_t allocsweep_byte  (low 2 bits = current sweep color; written @0x1400a5437/571a/60fc; read in atomic @0x1400a58d1)
   +0x55 uint8_t gcstate          (phase byte: 0 propagate,1 separate,2 atomic,3 sweep tables,4 sweep strings,5 finalize,6 pause(=7 in create?),7 pause; singlestep switch cmp $7 @0x1400a5f1a, jump table @0x1400a6198; create sets [g+0x55]=0 @0x1400b5156-alt)
   +0x56 uint8_t gcstopem           ('stopped' flag; cmpb $1,0x56 @0x1400a615b/60fc gates finalizer loop in singlestep case6; checkGC_full force sets [g+0x56]=1 @0x1400a631a)
   +0x57 uint8_t _pad57            (gap; luaC_step reads [g+0x57]==0 idle path @0x1400a61e3-equiv -- recorded, offset from sess65 luaC_step read)
   +0x58 void* allgc               (all-objects list head; luaC_propagatemark_one links here @0x1400a5412)
   +0x70 void* gray_head           (gray list; separate_weak_tables pops @0x1400a4c0a; barrier links @0x1400a44f9 via [g+0x20]+0x28(size))
   +0x98 void* grayagain_head      (propagate-again list; propagatemark_one pops @0x1400a53fa)
   +0xb0 int32_t gcstopem_count    (finalizer budget counter; luaC_check_finalizers doubles @0x1400a5652 when list nonempty, written @0x1400a5622 zero on drain)
   +0x1a0 void* type_traverse[8]  (per-type traverse fn array indexed by (tag&0xf) @0x1400a5462; tags 5/7 use metatable instead)
   NOTE: +0xb4 gcstepmul / +0xb8 gcpause in storm_global_state_view stand (create writes @0x1400b5237/5241); +0x10 totalbytes / +0x18 gcdebt / +0x28 sweep_limit (singlestep case5 stores @0x1400a6063) were already recorded.
*/

/* --- appended 2026-12-09 (sess108): Steam UGC workshop upload job (CCallResult holders, 0x48) ---
   Constructed by construct_steam_result_holder_48 0x1401c36c0 (K:166): vptr 0x140b718c8,
   [obj+0x08]=0, dword 0xd4b at +0x0c, qwords +0x10/+0x18/+0x20 zeroed, word +0x28 zero.
   +0x10 SteamAPICall_t handle (stored @0x1401c3773 / @0x1401c3a18; old handle unregistered
        via IAT 0x140a97bf0 before store; RegisterCallResult IAT 0x140a97bc8 when !=0)
   +0x18 self pointer (mov rbx/@0x1401c3782, rsi/@0x1401c3a1c -- object registers itself)
   +0x20 completion fn ptr (0x1401c36f0 CreateItem arm @0x1401c377e; 0x1401c3710 SubmitItemUpdate arm @0x1401c3a27)
   +0x28 uint8 done flag (=1 in both completions @0x1401c36f0/3710); +0x29 uint8 failed (r8b)
   +0x30 result payload (CreateItem: 0x18B copied @0x1401c36fd movups+movsd; SubmitItemUpdate: 0x10B copied @0x1401c371d movups)
   +0x40 uint64 update handle echo (Submit arm only: [rsi+0x40]=[rsp+0x88] @0x1401c3a44, the StartItemUpdate handle)
   Layouts from A:427/TYPES-A 17:34 block (independent agree); G sess108 adds the Submit-twin completion
   0x1401c3710 (label) + the +0x40 echo, which A/K left unnamed for this arm. */
struct storm_steam_ugc_upload_job_view {
  void* vptr_00;              /* +0x00 0x140b718c8 (CCallResult<workshop_create_item_request,CreateItemResult_t>) */
  uint64_t _pad08;            /* +0x08 */
  uint32_t tag_0c;            /* +0x0c = 0xd4b */
  uint32_t _pad10_hi;         /* +0x10 (handle low dword at +0x10, qword handle) */
  void* self_18;              /* +0x18 = this */
  void* completion_20;        /* +0x20 completion (0x1401c36f0 / 0x1401c3710) */
  uint8_t done_28;            /* +0x28 =1 when completion ran */
  uint8_t failed_29;          /* +0x29 r8b */
  uint8_t result_30[0x18];    /* +0x30 result payload (0x10 for Submit arm) */
  uint64_t update_handle_40;   /* +0x40 SubmitItemUpdate arm only (StartItemUpdate handle echo) */
};

/* --- appended 2026-12-09 (sess114): vehicle logic-slot ring holds + slot dword vectors ---
   Read from the six vehicle-logic-slot bodies 0x1402ed2c0/0x1402ecb60/0x1402ecf20 (listen),
   0x1402ed320/0x1402eccd0/0x1402ec8b0 (clear) + vector helper 0x1402ec510. All rings share
   the {buf@+0, cap@+8, head@+0xc, count@+0x10} header shape used everywhere in this file,
   just at different offsets into the (large) slot objects:
   +0x48/+0x50/+0x54/+0x58 audio slot ring (0x1402ed2c0: divl @0x1402ed2e7, elem=[buf+idx*8],
     call *0x70([elem vt])(elem, this+0x18))
   +0xa0/+0xa8/+0xac/+0xb0 composite slot ring (0x1402ecb60: divl @0x1402ecb8a, call *0x60)
   +0x238/+0x240/+0x244/+0x248 video slot ring (0x1402ecf20: divl @0x1402ecf4a, call *0x68)
   Clear side: audio clears [this+0x18] ptr + [this+0x20] dword, zeroes +0x28/+0x30/+0x38 qwords
   +0x40 dword (0x1402ed320); composite/f32 clears run editor_connected/value finds instead
   (0x1402eccd0 @0x1402ecd01/15, 0x1402ec8b0 @0x1402ec8e1/900). */
struct storm_slot_dword_vector_view {
  uint32_t* buf_00;             /* +0x00 dword-row buffer (16B/row copies in 0x1402ec510) */
  uint32_t count_08;            /* +0x08 row count (also the size gate; zeroed on free) */
  uint32_t _pad0c;              /* +0x0c */
  uint64_t hdr_10;              /* +0x10 copied verbatim src->dst @0x1402ec585/597/59f */
  uint64_t hdr_18;              /* +0x18 */
  uint64_t hdr_20;              /* +0x20 */
  uint32_t hdr_28;              /* +0x28 */
};

/* --- appended 2026-12-09 (sess157): 0x34-stride weapon table at 0x140cc4800 (7 valid entries) ---
   Read fresh (pefile) this session: 7 dense entries (idx 0..6), then sparse non-table dwords
   (idx 7+ holds unrelated 0xa47..0xa59-range ints, NOT weapon rows -- the table is exactly 7 rows,
   matching the mode/submode selects 0..6 used by the readers). Readers (sess156 dumps):
   sub4 0x140431000 (x4 sites: @0x1404311ae/+0x10 div divisor, @0x1404313e7/+0xc==5 gate,
   @0x140431766/+0x8 ring-row index, @0x1404320be/+0x8), sub56 0x140432240 (x4 sites: @0x1404324bb/+0x10,
   @0x140432989/+0x8, @0x14043321b/+0x8, @0x140433509/+0x8), mode2 0x14042ff20 (x1: base 0x140cc4828
   = idx0+0x28, read [rcx+rax] float @0x1404304a5). All indexing is mode-constant selects, no data loop.
   Field offsets used by code: +0x08 (int, row index into a 0xa0-stride record list), +0x0c (int, ==5 gate),
   +0x10 (int, float-div divisor), +0x28 (float, scale). Remaining lanes (+0x00 id, +0x04, +0x14/+0x18
   id-pair, +0x1c, +0x20/+0x24/+0x2c/+0x30 floats) are NOT read by the three weapon helpers in the
   dumped windows -- recorded here as raw lanes, semantic names withheld (honest bound).
   Values (pefile, sess157): idx0 ints(0,6,5,5,2,2,0) f(0.25,800,0.1,0.0125,0.01);
   idx1 (1,7,5,5,4,4,0) f(0.5,1000,0.2,0.025,0.01); idx2 (2,8,5,5,1,1,30) f(1.0,1000,0.3,0.01,0.02);
   idx3 (3,9,5,5,16,16,0) f(2.0,900,0.5,0.08,0.01); idx4 (4,12,0,3,75,75,0) f(10,800,2.0,0.02,0.01);
   idx5 (5,13,1,5,250,250,0) f(15,700,4.0,0.02,0.005); idx6 (6,14,2,5,600,600,0) f(50,600,8.0,0.02,0.005).
   NOTE the preceding 64B at 0x140cc47c0 also holds dense weapon-like rows (third lane block) -- NOT
   part of this 7-row table (different base, unread by the weapon helpers); do not merge. */
struct storm_weapon_table_entry_34 {
  int32_t id_00;          /* +0x00 = idx (0..6) */
  int32_t lane_04;        /* +0x04 (6,7,8,9,12,13,14) -- unread by weapon helpers */
  int32_t ring_row_08;    /* +0x08 row index into 0xa0-stride list (code-read: movsxd [rcx+rsi+0x8]) */
  int32_t gate_0c;        /* +0x0c ==5 gate (code-read: cmp [rcx+rsi+0xc],5 @0x1404313f0) */
  int32_t id_pair_10;     /* +0x10 float-div divisor int (code-read: [rcx+rsi+0x10] cvtsi2ss divss) */
  int32_t id_pair_14;     /* +0x14 (= +0x10 in all 7 rows) -- unread */
  int32_t lane_1c;        /* +0x1c (0 except idx2=30) -- unread */
  float scale_20;         /* +0x20 (0.25/0.5/1/2/10/15/50) -- unread by weapon helpers */
  float lane_24;          /* +0x24 (800/1000/1000/900/800/700/600) -- unread */
  float scale_28;         /* +0x28 (0.1/0.2/0.3/0.5/2/4/8) -- code-read via base 0x140cc4828 @0x1404304a5 */
  float lane_2c;          /* +0x2c (0.0125/0.025/0.01/0.08/0.02/0.02/0.02) -- unread */
  float lane_30;          /* +0x30 (0.01/0.01/0.02/0.01/0.01/0.005/0.005) -- unread */
};                            /* total 0x34 (52) bytes; 7 entries at 0x140cc4800 */
