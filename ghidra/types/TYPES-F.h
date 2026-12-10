/* Worker F (multiplayer/netcode) recovered layouts. Offsets in comments.
   Plain C, no includes. All packet objects share: vtable +0x00, subtype id (uint64/int32) +0x08. */

struct pw_f_net_buffer {
    uint8_t  _pad_00[0x08];
    uint8_t* cursor;          /* +0x08: read/write cursor into packet bytes */
    uint32_t remaining;       /* +0x10: bytes remaining; checked < size -> silently skipped */
    uint8_t  mode;            /* +0x14: 0 = read (deserialize), 1 = write (serialize) */
    uint8_t  _pad_15[0x03];
};                            /* size >= 0x18 */

struct pw_f_ptr_ring {
    void**   items;           /* +0x00 */
    uint32_t capacity;        /* +0x08 */
    uint32_t head;            /* +0x0c */
    uint32_t count;           /* +0x10: index wraps via (head+i) % capacity (div) */
};                            /* size 0x18; used at envelope+0x00 and mm_network_api +0x88/+0xa0 */

struct pw_f_named_message_slot {
    char*    text;            /* +0x00: buffer ptr (SSO/heap handled by 0x14017ca10/0x1409a1120) */
    uint32_t length;          /* +0x08 */
    uint32_t capacity;        /* +0x0c */
    uint8_t  _rest[0x20];     /* +0x10..+0x2f: other fields of containing message object */
};                            /* stride 0x30 in registry built by 0x140237a90 */

struct pw_f_mm_network_api {
    uint8_t  _pad_00[0x88];
    struct pw_f_ptr_ring ring_peers_in;   /* +0x88: items+0x88 cap+0x90 head+0x94 count+0x98 */
    struct pw_f_ptr_ring ring_peers_out;  /* +0xa0: items+0xa0 cap+0xa8 head+0xac count+0xb0 */
    uint8_t  mutex_b8[0x18];              /* +0xb8: CRITICAL_SECTION-ish, lock 0x14095e8d0 / unlock 0x14095e8f4 */
};
/* tick_process_peer_rings (0x14018c650) predicates: ring_peers_in -> 0x14018bbc0(obj),
   ring_peers_out -> 0x14018a7a0(obj); removes element (and shrinks, min cap 0x20) when predicate false. */

struct pw_f_c2s_debug_spawn_character {
    void*    vtable;          /* +0x00: 0x140b83950, serialize virtual_0 = 0x140232460 */
    uint64_t subtype;         /* +0x08: 0x24 (36) */
    uint64_t f10;             /* +0x10: default 1.0 (0x3ff0000000000000) */
    uint64_t f18; uint64_t f20; uint64_t f28; uint64_t f30;   /* +0x18..+0x37: 0 */
    uint64_t f38;             /* +0x38: default 1.0 */
    uint64_t f40; uint64_t f48; uint64_t f50; uint64_t f58;   /* +0x40..+0x5f: 0 */
    uint64_t f60;             /* +0x60: default 1.0 */
    uint64_t f68; uint64_t f70; uint64_t f78; uint64_t f80;   /* +0x68..+0x87: 0 */
    uint64_t f88;             /* +0x88: default 1.0 */
    uint64_t f90; uint64_t f98;                               /* +0x90,+0x98: 0 */
    uint8_t  f_a0;            /* +0xa0: 0 */
    uint32_t f_a4;            /* +0xa4: 0 */
};                            /* alloc size 0xa8; defaults from factory block at 0x1402358d4 / dispatcher case at 0x140791ed3 */

struct pw_f_global_failed_session_queue {
    void**   items;           /* +0x00 (global object at 0x140d00fa0, getter 0x140189860) */
    uint32_t capacity;        /* +0x08 */
    uint32_t head;            /* +0x0c */
    uint32_t count;           /* +0x10 */
    uint8_t  _pad_14[0x04];
    uint8_t  mutex_18[0x18];  /* +0x18: lock 0x14095e8d0 / unlock 0x14095e8f4; entry stride 0x10: {owner+0, remote_id+8} */
};

struct pw_f_event_queue {
    struct pw_f_ptr_ring ring;      /* +0x00: event objects */
    uint8_t  sync_18[0x50];         /* +0x18: mutex object (lock 0x14095e8d0) */
    uint8_t  cond_68[0x48];         /* +0x68: cond var (wait 0x14095ec38 / signal 0x14095ebc4), = sync_18+0x50 */
    uint32_t publish_ticket;        /* +0xb0 (= sync_18+0x98): incremented after insert, then signal */
    uint32_t reserve_ticket;        /* +0xb4 (= sync_18+0x9c): incremented before insert; waiter spins until reserve-1 == publish */
};
/* enqueue at 0x140236ed0: lock sync, reserve_ticket++, cond-wait while reserve-1 != publish_ticket,
   grow ring x2 (min 0x20), insert at (head+count-1)%capacity via div, publish_ticket++, signal, unlock. */

struct pw_f_game_to_logic_debug_spawn_character {
    void*    vtable;          /* +0x00: 0x140aebe58; v0 dtor 0x140695f60, v1 get_event_code 0x140389cc0 returns 50 */
    uint8_t  type_byte;       /* +0x08: from request (1->1, 2->0 mapping in translator 0x1407b3100 case22) */
    uint8_t  _pad_09[0x03];
    int32_t  field_0c;        /* +0x0c: ring lookup value (translator) */
    int32_t  field_10;        /* +0x10: ring lookup value (translator) */
};                            /* alloc 0x18. NOTE correction: executor 0x1407b6060 case 50 is NOT this class (see below) */

/* Two adjacent event queues embedded in game_state manager at +0xce600 (each pw_f_event_queue, size 0xb8):
   +0xce600 = c_event_logic_to_game queue, drained by executor 0x1407b6060 (sole caller 0x14084d572);
   +0xce6b8 = c_event_game_to_logic queue, drained by dispatcher 0x140790850 (caller in fixed_step 0x14086aad7). */
struct pw_f_logic_to_game_set_map_render_data_event {
    void*    vtable;          /* +0x00: 0x140ba7a38; slot1 get_code returns 50 */
    void*    render_data;     /* +0x08: owned ptr; executor 0x1407b6060 case 50 @0x1407b8282 moves it to game_state+0x3c80 (freeing old, size 0x18) and stamps ring stride 0x5e0 entries */
};

struct pw_f_failed_session_singleton {
    struct pw_f_ptr_ring ring;    /* +0x00 at static 0x140d00fa0; entries stride 0x10 {owner+0, remote_steam_id+8} */
    uint8_t  mutex_18[0x18];      /* +0x18 */
};

struct pw_f_peer_conn_subentry {
    uint8_t  _pad_00[0x08];
    void*    conn;            /* +0x08: passed to steam send helper 0x140189a70 */
    uint8_t  _pad_10[0x08];
    uint32_t last_mark_tick;  /* +0x18: stamped by 0x14018afc0 from tick time */
    uint8_t  sent_flag;       /* +0x20: 0 = not yet marked, set to 1 by 0x14018afc0 */
    uint8_t  _pad_21[0xc7];
    uint8_t  channel_rings[8][0x20]; /* +0xe8: 8 sub-rings cleared by 0x1408db390 from 0x14018afc0; dword at entry+0xf8 also zeroed there */
};                            /* stride 0x200 in peer ring at peer+0x10 (items+0x10, cap+0x18, head+0x1c, count+0x20) */

/* Worker F session 2026-12-08 (later): SteamNetworkingMessages + stats + sim vtable. */

struct pw_f_steam_identity_struct {
    uint32_t size_10;           /* +0x00: always 0x10 */
    uint32_t field_8;           /* +0x04: always 8 */
    void*    conn_or_steamid;   /* +0x08: peer conn ptr / expected host steamid qword */
    uint8_t  _pad_10[0x10];
    uint32_t field_9;           /* +0x20: always 9 */
};                              /* size 0x28; passed by ptr as rdx to ISteamNetworkingMessages002 slots 0/3/5; context global at 0x140cc5728, initializer fn 0x140189600 -> FindOrCreateUserInterface("SteamNetworkingMessages002") */

struct pw_f_network_global_stats {
    uint8_t  mutex_00[0x18];    /* +0x00: CRITICAL_SECTION-ish (init 0x14095e8a0 spin2; lock 0x14095e8d0). Static object at 0x140d06780 (getter 0x140189630, guard 0x140d1cda8). */
    uint8_t  _pad_18[0x38];     /* +0x18..+0x4f: unknown (zeroed by CRT static init; atexit 0x140a95970 only destroys mutex) */
    int32_t  counter_50;        /* +0x50: += [msg+8] cbData per message enqueued to a per-channel ring (0x140189c50 add at 0x140189cdb; also [owner+0x110]+= at 0x140189c85). Second NETWORK panel reads it at 0x1401dd06d; main panel RECV is +0x60, so +0x50 is a distinct recv-path byte counter (channel-ring path) */
    int32_t  counter_54;        /* +0x54: += reassembled message length (0x1401896e0; callers 0x14018a44d/0x14018b6b9 after 0x1401898f0) */
    int32_t  counter_58;        /* +0x58: LOSS bytes (UI label at 0x1401dcd72, read 0x1401dcdc8): += peer[entry+0x1f8] when >0x10000000 pre-disconnect (0x140189760; sites 0x14018a93e/0x14018bebf) */
    int32_t  counter_5c;        /* +0x5c: SEND bytes (UI label 0x1401dc830, read 0x1401dc884): bytes sent via Messages slot0 (0x1401897e0 from send_chunk 0x140189d80; +1 inline in send_mark 0x140189a70) */
    int32_t  counter_60;        /* +0x60: RECV bytes (UI label 0x1401dcad0, read 0x1401dcb24): += SteamNetworkingMessage cbData [+8] on receive (add at 0x14018c4b4 in 0x14018c310) */
    int32_t  counter_64;        /* +0x64: CLIENTS count (UI label 0x1401dc282, read 0x1401dc2d6): incl 0x14018ab86 in 0x14018a7a0, decl 0x14018a5e7 in 0x14018a580; not zeroed by UI reset block */
    int32_t  counter_68;        /* +0x68: SERVERS count (UI label 0x1401dc46d, read 0x1401dc4c1): incl 0x14018c0ff in 0x14018bbc0, decl 0x14018b991 in 0x14018b930 */
    int32_t  counter_6c;        /* +0x6c: PEERS count (UI label 0x1401dc64e, read 0x1401dc6a2): incl 0x14018aeab in 0x14018ae40, decl 0x14018b10d in 0x14018b050 and 0x14018b9f0 in 0x14018b930 */
};                              /* UI at 0x1401dc... formats each as %d under the same mutex */

struct pw_f_reassembly_state {
    uint8_t* buf;               /* +0x00 */
    int32_t  capacity;          /* +0x08: declared total message length (checked <=0x1ffffff in append) */
    int32_t  filled;            /* +0x10: payload bytes copied so far (qword in some paths) */
    int32_t  seq;               /* +0x14: expected chunk seq, inc per accepted chunk */
};                              /* append fn 0x1401898f0(state, chunk{seq+0,...}+8 payload, chunk_size>=8, out{ptr+0,len+8}) */

struct pw_f_c2s_debug_spawn_vehicle {
    void*    vtable;            /* +0x00: 0x140b9e5c8 (ctor 0x1402323a0) */
    uint64_t subtype;           /* +0x08: 0x23 (35) */
    uint64_t f10;               /* +0x10: identity 1.0 */
    uint64_t f18; uint64_t f20; uint64_t f28; uint64_t f30;   /* +0x18..+0x37: 0 */
    uint64_t f38;               /* +0x38: identity 1.0 */
    uint64_t f40; uint64_t f48; uint64_t f50; uint64_t f58;   /* +0x40..+0x5f: 0 */
    uint64_t f60;               /* +0x60: identity 1.0 */
    uint64_t f68; uint64_t f70; uint64_t f78; uint64_t f80;   /* +0x68..+0x87: 0 */
    uint64_t f88;               /* +0x88: identity 1.0 */
    uint8_t  name_str[0x18];    /* +0x90: std::string-ish (init 0x14017b550 in ctor); dispatcher case49 fills from event [r12+8]/len [r12+0x10] */
};                              /* alloc 0xa0 in dispatcher case49 else-branch (0x140791c94) */

/* c_game_state_simulation vtable at 0x140b1b778 (COL 0x140bee530, TD .?AUc_game_state_simulation@@ at 0x140ccad90):
   slot8 (+0x40)=0x1407b20a0 dispatch_try_subobjects (code=arg6), slot9 (+0x48)=0x1407b2110 dispatch_via_subobjects,
   slot20 (+0xa0)=0x1407b3100 translator, slot21=0x1407b5eb0.
   Ctor 0x1407a2a80 (sole caller 0x14084baa4 allocs 0x3f00, stored at game+0xce190): stores rdx@+8 (=lea game+0xce5a0
   at caller), r8@+0x10 (=lea game+8), zeroes +0x18/+0x20/+0x28, constructs subobject at +0x38 via
   0x1407418a0(rcx=sim+0x38, rdx=r9=lea game+0x120c0) -- this +0x38 ptr is dispatcher arg1 at fixed_step 0x14086aad7.
   Caller stack arg5 ([[ [game+0xce150]+0x68 ]+0x160]) not observed stored in ctor head (first ~0x60 bytes). */

/* c_application_state_game vtable at 0x140b104a0 (COL 0x140bf4210 at vtable-8, TD .?AUc_application_state_game@@
   at 0x140cdcc60): slot2=0x14084b0d0 save/load entry, slot8 (+0x40)=0x14084e670 dispatch_to_current_state,
   slot9 (+0x48)=0x14084e6f0 dispatch_via_cde80_object. Game object fields (this=rcx):
   +0x338 ring {items+0x338,cap+0x340,head+0x344,count+0x348} of state objects, +0x350 = current/selected state ptr
   (recomputed from ring at 0x14084e347, compared against sim at game+0xce190 at 0x14084e2eb), +0x358 = shared ctx
   dword/struct passed as r9 to state slot 0x18/0x20/0x40 calls. Objects at game+0xcde78/+0xcde80 are a separate
   ctx-interface pair (embedded ctx structs at game+0xcdcf0 and game+0xce130; teardown nulls them at 0x14085197f-0x1408519be). */

/* Worker F session 2026-12-08 23:06 UTC: translator caller chain + stats charts. */

struct pw_f_int_code_ring {
    int32_t* items;           /* +0x00: int32 codes (drainer indexes (%rax,%rdx,4) at 0x14073a566) */
    uint32_t capacity;        /* +0x08 */
    uint32_t head;            /* +0x0c */
    uint32_t count;           /* +0x10 */
};                            /* same ring header as pw_f_ptr_ring but int32 elements; drainer 0x14073a500 frees items and zeroes items/capacity/count (head left stale on the free path at 0x14073a5b5, zeroed only on the capacity==0 path at 0x14073a5c5) */

/* c_game_state_simulation (alloc 0x3f00 at 0x14084baa4, stored game+0xce190) embedded code rings drained by 0x1407aec00:
   +0x1fb0 pw_f_int_code_ring drained at 0x1407af280, +0x2850 pw_f_int_code_ring drained at 0x1407af2af.
   Between them 0x1407aec00 calls [sim+0x2328] vtable slot 0x70 at 0x1407af28f. Who pushes codes into these rings was NOT found (lea-population searches hit unrelated frame structs). */

/* Translator 0x1407b3100 (sim vtable slot20 +0xa0) real caller chain, all verified this session:
   game slot6 0x14084d380 (only when [game+0x350]==[game+0xce190], cmp 0x14084d6e6)
     -> sim_drain_request_code_rings 0x1407aec00 (call at 0x14084d746; rcx=sim, r9=lea game+0x358, stack20=lea game+0xce6b8)
       -> int_code_ring_drain_via_slot20 0x14073a500 (calls at 0x1407af280/0x1407af2af; stack20=queue r13, stack28=ring ptr)
         -> [sim vtable+0xa0] = translator 0x1407b3100 per code (call *0xa0(%r10) at 0x14073a578)
   Translator jump-table decode (table 0x1407b5c14): code16=clear_all_vehicles (case 0x1407b3821, enqueues to [session_ctx+0x5c0]),
   21=debug_spawn_vehicle (0x1407b3855), 22=debug_spawn_character (0x1407b3a89), 23-31=debug dynamic/animal/creature/fish cases;
   codes 32/63/74/94 map to exit 0x1407b5bba (no-ops). Session ctx = game slot6's r8 arg (saved r14 at 0x14084d739, becomes r15 in 0x1407aec00, then r8 in drainer/translator); its concrete class is still unidentified. */

/* NETWORK stats charts (mm_application_kernel_section_network container):
   +0x38 send chart, +0x40 recv chart, +0x48 loss chart (built by 0x1401db830: label strings
   "send"@0x140b91c5c / "recv"@0x140b91c8c / "loss"@0x140b91c70, each + unit "KBs"@0x140b91c48, via 0x1408d67e0).
   Updated by 0x1401dc220: feed pairs (counter_5c,counter_50)->send, (counter_60,counter_54)->recv, (0,counter_58)->loss
   via ui_chart_feed_pair_values 0x1408d5b20, then zeroes counters +0x50/+0x54/+0x58/+0x5c/+0x60 (0x1401dd1fe-0x1401dd222).
   Correction to pw_f_network_global_stats comments above: +0x50/+0x54/+0x58/+0x5c/+0x60 are therefore per-update-interval
   deltas as displayed (zeroed by the UI updater on every call), not lifetime cumulative totals. */
struct pw_f_ui_chart {
    uint8_t  _pad_00[0x100];
    int32_t* series1;         /* +0x100: first series ring/array (shifted in 0x1408d5b20) */
    uint32_t count_or_cap1;   /* +0x108: decremented and used as append index at 0x1408d5c26 */
    uint8_t  _pad_10c[0x04];
    int32_t* series2;         /* +0x110: second series array */
    uint32_t count_or_cap2;   /* +0x118: decremented/append index at 0x1408d5c53 */
    uint8_t  _pad_11c[0x10];
    uint32_t max_value;       /* +0x12c: max(appended values) tracked with cmova at 0x1408d5c40/0x1408d5c6b */
    uint32_t series_count;    /* +0x130: ==1 skips the shift loop (je 0x1408d5ba4) */
};

/* Worker F session 2026-12-08 23:10 UTC: embedded request-code context struct + ring pushers.
   Correction to the note at line ~170 above ("Who pushes codes ... NOT found"): superseded below.
   Inline int-ring push pattern (identical at every pusher): if count==cap grow via
   int_code_ring_grow 0x1408e7fa0 (newcap=max(cap*2,0x20)); count++; idx=(head-1+count_new)%cap
   via div; items[idx]=code. Grow helper: entry after int3 pad, allocs newcap<<2 align 0x10
   (0x1409b6adc at 0x1408e7fcd), wrapped memcpy copy. */
struct pw_f_request_code_context {
    uint8_t  _pad_000[0x199];
    uint8_t  flag_199;        /* +0x199: byte gate (sim: byte[sim+0x1d09] at 0x1407b3015) */
    uint8_t  _pad_19a[0x06];
    void*    ptr_1a0;         /* +0x1a0: qword gate (sim: qword[sim+0x1d10]==0 at 0x1407b3022) */
    uint8_t  _pad_1a8[0x298];
    struct pw_f_int_code_ring ring; /* +0x440: {items+0,cap+8,head+0xc,count+0x10} */
};                            /* size >= 0x454 */
/* Instances (base -> ring): sim+0x1b70 -> sim+0x1fb0 ring (pusher: sim slot15 0x1407b2ed0 pushes
   imm87 at 0x1407b307d under flag/qword gates + byte[sim+0x3c70]!=0 + settings pair +0x140/0x148
   + arg8==1); game+0xcdcf0 -> game+0xce130 ring (imm10 push at 0x14084f40a);
   game+0xbd750 -> game+0xbdb90 ring (imm30 push at 0x140840b31, same +0x199/+0x1a0 gates);
   unknown-obj+0x448 -> +0x888 ring (imm33 at 0x1407f4f88, imm34 at 0x1407fad57);
   unknown-obj+0xba0 -> +0xfe0 ring (imm27 at 0x1406af949; switch fn 0x1406b04e0 on [obj+0xb30]).
   Only sim+0x1fb0/sim+0x2850 rings feed the translator 0x1407b3100 (via sim_drain 0x1407aec00);
   other instances are drained by their owner's slot20 (generic drainer 0x14073a500) - numeric
   code overlap does NOT imply translator semantics. Pushers of translator codes 16/21-31 into
   sim rings still NOT located (candidates: [sim+0x1d00] slot0xb8 handler via sim slot10
   0x1407b2440, [sim+0x25b0] slots 0x48/0x50 via sim slot8/9 - classes unidentified; sim ctor
   0x1407a2a80..0x1407a2e40 has zero refs to +0x1d00/+0x25b0/+0x1fb0/+0x2850).
   Translator case identities added this session (jump table 0x1407b5c14, index=code-1):
   code87 -> 0x1407b4dbc event vtable 0x140b879b8 = c_event_game_to_logic_set_is_photo_mode
   (TD-verified, alloc 0x10, byte+8=0, enqueue [rbp+0xc0] queue);
   codes33/34 -> 0x1407b43f8/0x1407b4453 event vtable 0x140b0f4c8 =
   c_client_to_server_request_set_time_of_day (TD-verified, subtype qword+8=0x1e, enqueue
   [session_ctx+0x5c0], payload float from 0x140296940()*0xe10*const).
   Frame-struct ruling: giant fn 0x1407a2e40 lea 0x1fb0(%rbp)/0x2850(%rbp) hits are a stack
   frame struct (%rbp = lea -0x2e78(%rsp) at 0x1407a2e60, ~0x2fc8 frame), 0x10-spaced local
   strings registered by id - NOT sim rings. Same builder pattern at 0x140286f30/0x1406b7fdc.
   Game slot6 session ctx: r14 = arg3 (mov %r8,%r14 at 0x14084d39e); fields int+0x5bc
   (read 0x14084d43f), substruct+0x280 (lea r9 at 0x14084d49f), queue+0x5c0 - class unidentified. */

/* Worker F session 2026-12-08 23:15 UTC: ctx handler-object pair + slot15 chain.
   Correction/addition to pw_f_request_code_context above: ctx has TWO handler-object
   pointers before the gates: ptr_188 at +0x188 (slot0x70 handler) and ptr_190 at +0x190
   (slot0x80/0x98/0xa0/0xb8 handler). Instances: sim ctx at sim+0x1b70 -> ptrs at
   sim+0x1cf8 / sim+0x1d00, gates byte+0x199 (sim+0x1d09) / qword+0x1a0 (sim+0x1d10),
   ring+0x440 (sim+0x1fb0); game ctx at game+0xcdcf0 -> ptrs at game+0xcde78 / game+0xcde80,
   gates byte+0x199 (game+0xcde89) / qword+0x1a0 (game+0xcde90), ring+0x440 (game+0xce130).
   Settings handlers 0x14092bf50/0x14092c6a0/0x14092cdf0 detach both: call [ptr188 slot0x70]
   and [ptr190 slot0x80] with rdx=ctx, zero byte[obj+0x1d], null both ptrs (sim sites
   0x14092c45d/0x14092c48e/0x14092c46e/0x14092c49f; game teardown mirror at
   0x14085197f-0x1408519be calls slots 0x70/0x80 with ctxs game+0xcdcf0/game+0xce130 ring).
   Sim slot8 (0x1407b20a0): try [sim+0x25b0] slot0x48(ring2850, code) else [sim+0x1d00]
   slot0x98(ctx1b70, ring1fb0, code). Sim slot9 (0x1407b2110): try [0x25b0] slot0x50(ring2850,
   code_a, code_b) else [0x1d00] slot0xa0(arg2, ctx, ring, code_a, code_b) else settings
   handler 0x14092bf50. Sim slot10 (0x1407b2440): [0x1d00] slot0xb8(ctx, ring, code) tail-jmp.
   [sim+0x25b0] is the ctx2 (ring at sim+0x2850) analogue ptr, exact ctx2 base (+0x1a0 field
   implies base sim+0x2410 if layout matches ctx1) NOT proven - do not cite base.
   Game slot15 chain: app slot7 forwarder 0x14089c920 (c_application vt 0x140b18980 slot7;
   subobject at app+0x13d0, state dword +0x9a50 init 4, ptrs +0x9a20/+0x9a30 zeroed in init
   0x14089c3d0) -> [substate slot0x78] -> game slot15 0x14084f230 (vt 0x140b104a0 slot15)
   -> current-state slot15 via mov 0x78(%rax),%r10/call *%r10 at 0x14084f367 (sim slot15
   0x1407b2ed0 when current state is sim) OR inline imm10 push to game ring at 0x14084f40a.
   Sim and game vtables dumped this session: sim vt 0x140b1b778 has 22 slots (slot22 is a
   string), game vt 0x140b104a0 has 23 slots (slot23 is a string) - slots beyond are data. */
struct pw_f_request_code_context_handlers {
    uint8_t  _pad_000[0x188];
    void*    handler_188;       /* +0x188: slot0x70 (sim+0x1cf8 / game+0xcde78) */
    void*    handler_190;       /* +0x190: slot0x80/0x98/0xa0/0xb8 (sim+0x1d00 / game+0xcde80) */
    uint8_t  _pad_198[0x01];
    uint8_t  flag_199;          /* +0x199: byte gate */
    uint8_t  _pad_19a[0x06];
    void*    ptr_1a0;           /* +0x1a0: qword gate (==0 required at push sites) */
    uint8_t  _pad_1a8[0x298];
    struct pw_f_int_code_ring ring; /* +0x440 */
};                              /* size >= 0x454; same struct as pw_f_request_code_context with handler ptrs made explicit */

/* Worker F session 2026-12-08 23:21 UTC: reserve helpers, net int-ring transfer, app subobject.
   int_code_ring_reserve_slot 0x1408da5e0(ring)->&items[idx]: grow via int_code_ring_grow
   0x1408e7fa0 if count==cap, count++ at +0x10, idx=(head-1+count_new)%cap via div, returns
   slot ptr UNINITIALIZED (caller stores: mov %ebx,(%rax) at 0x140758726 et al.). Variant
   0x1408d22a0 additionally stores -1 into the slot (color-list builders only). Only 3+31+27
   direct call sites image-wide; NONE push into sim+0x1fb0/+0x2850 rings (callers push into
   frame ring at rbp+0x200, ring at r12+0x1f8, game+0xcdbd0 ring, editor+0x20d8 color ring).
   net_buffer_transfer_int_code_ring 0x1408f8ad0(stream,ring): stream+0x14 mode byte;
   read path reads u16 count (<=0x7fff validated), loops reserve+read int32 with silent
   jb-skip on short stream (same pattern as F-P2); write path writes u16 count + int32s.
   Adapter 0x140225010(owner,stream) tail-jmps it with ring=owner+0x10.
   c_application subobject embedded at mm_platform+0x13d0 (init 0x14089c3d0: subobject vtable
   mm_application 0x140b98360 then c_application 0x140b18980; mm_platform vtable 0x140b65068
   at platform+0x0). Created/replaced by c_application::replace_substates_from_data
   0x140897330 (sole caller mm_platform::ensure_application_substates 0x14089c690). */
struct pw_f_c_application_subobject {
    void*    vtable;            /* +0x0: c_application 0x140b18980 (mm_application overrides slot15/16/17 with empty 0x14008fcf0) */
    uint8_t  _pad_008[0x9a18];
    void*    splash_screen;     /* +0x9a20: c_application_state_splash_screen (slot16 factory 0x1408974f0, vt 0x140b6c900) */
    void*    _field_9a28;       /* +0x9a28: zeroed in init, never written elsewhere found */
    void*    transition;        /* +0x9a30: c_application_transition (slot15 factory 0x140897290, vt 0x140b15180) */
    uint8_t  _pad_9a38[0x18];
    int32_t  state;             /* +0x9a50: init 4; slot7 forwarder: 2/3 -> transition slot15, else splash slot15 */
    int32_t  state_time;        /* +0x9a54: time_ms_since_start stored at init 0x14089c45f */
};
/* Event classes enqueued directly by game slot15 tail/settings appliers (bypass int rings):
   c_event_game_to_logic_set_is_simulation_paused (vt 0x140b5ad68, slot1 get_code=1 at
   0x1400e7cc0, payload byte at +8) and c_event_game_to_logic_set_is_photo_mode (vt
   0x140b879b8, slot1 get_code=8 at 0x1400f7ab0, payload byte at +8); both alloc 0x10,
   enqueued via 0x140236ed0 to game+0xce6b8 queue. Handler-slot search this session:
   no vtable (838 COL-enumerated) has slot9/10 or 16+19/20/23 funcs that inline-push,
   reserve, grow, or load ring fields [rdx/r8/r9+8..0x10] in their heads (thunk-resolved
   included) - [sim+0x1d00]/[sim+0x25b0] handler classes still unidentified. */

/* Worker F session 2026-12-08 23:26 UTC: s2c id+blob events (delta/sync/add_object family)
   and game+0xcdbd0 staging int ring.
   Layout (alloc 0x28 in factory 0x140228c00 cases for subtypes 0x2e/0x2f and in producers
   0x1405e31ad / 0x14022d4a0): vtable+0 (single slot0 only; slot1 qwords are string data -
   vtables delta 0x140b51318 / sync 0x140b94718 have exactly one function pointer),
   subtype qword+8, int32 id+0x10, pad+0x14, blob{char* ptr+0x18, uint32 len+0x20}, pad+0x24.
   Serialize slot0 0x14021ffa0: int32 at +0x10 then blob via net_buffer_transfer_blob_ptr_len
   0x140188f40 (u32 len prefix + bytes, silent short-stream skips both directions).
   Blob assign helper 0x14017b3c0 fills {ptr,len} (realloc-on-len-change + memcpy).
   Consumer: network_event_ring_dispatcher 0x14085f6a0 switch ([obj+8]-1<=0xc3, table
   0x1408682bc): subtype 0x2e -> 0x140863131 (calls vehicle_delta_update_apply_blob
   0x14054a120 with id+blob), 0x2f -> 0x14086315f (sync case, tail 0x140863285 calls
   vehicle_sync_physics_apply_blob 0x14054a300). Distinct layout: set_unlocked_research
   (vt 0x140b0dd28, factory subtype 0x7a) has int_code_ring at +0x10 (not blob) via adapter
   0x140225010; set_inventory (vt 0x140b57920, subtype 0x80) has embedded blob at +0x10
   via adapter 0x14021ff90 -> 0x1408f80f0.
   game+0xcdbd0 staging int_code_ring {items+0xcdbd0, cap+0xcdbd8, head+0xcdbdc,
   count+0xcdbe0}: filled by consumer case subtype 0x7a at 0x1408649af (clear via
   0x14089dbf0 then reserve-push each event ring int) and copied back out by producer
   in 0x140855e20 at 0x1408551f0-0x140855246 into a new set_unlocked_research event.
   Registry-name ordinals vs factory subtype fields differ by 1 (delta) to 2
   (set_inventory) - subtype field values above are factory/producer-proven; do not
   cite registry ordinals as wire values (cause unresolved; seg2 has duplicate name
   attach_to_handle). */
struct pw_f_blob_ptr_len {
    char*    ptr;             /* +0x00 */
    uint32_t len;             /* +0x08 */
    uint32_t _pad_0c;         /* +0x0c (unused in transfers; assign copies only ptr/len) */
};
struct pw_f_s2c_id_blob_event {
    void*    vtable;          /* +0x00: single-slot vtable, slot0 = 0x14021ffa0 */
    uint64_t subtype;         /* +0x08: wire subtype field (0x2e delta, 0x2f sync) */
    int32_t  id;              /* +0x10: vehicle/entity id */
    uint32_t _pad_14;         /* +0x14 */
    struct struct pw_f_blob_ptr_len blob; /* +0x18 */
};                            /* size 0x28 */

/* Worker F session 2026-12-08 23:30 UTC: delta RLE wire format, sync compressed
   blob wrapper, sender peer entry (ring1) and gate singleton partial layouts.
   Delta blob (built 0x14021d040 from old/new full-state blobs, applied 0x14021d260
   onto cached blob copy): sequence of runs while >=5 bytes remain per run header:
   u8 flag; u32 count (absent/0 if <4 bytes remain after flag); if flag==1 then
   count literal bytes copied into output at pos, pos+=count; if flag==0 output
   bytes at pos skipped (old cached bytes retained), pos+=count; any other flag
   fails whole apply (temp freed, out zeroed). Run count bounds-checked against
   output remaining (0x14021d302) but literal-run count vs delta remaining is only
   a copy-skip check (0x14021d311): overrun literals are skipped yet pos advances
   and following bytes are re-parsed as new run headers.
   Sync blob: u32 plain_len prefix + compressed payload (compressor 0x14017d880 /
   decompressor 0x14017dd50 via wrappers 0x14021ce40/0x14021cf70). Decompressor
   wrapper reallocs out to the peer/host-supplied u32 plain_len with no cap. */
struct pw_f_delta_rle_run_wire {
    uint8_t  flag;            /* wire: 1=literal run follows, 0=skip run */
    uint32_t count;           /* wire: byte count (packed, unaligned, no pad) */
    /* uint8_t literals[count]; present only when flag==1 */
};
struct pw_f_sync_compressed_blob_wire {
    uint32_t plain_len;       /* +0x00 wire: decompressed size (0x14021cf24 store) */
    uint8_t  payload[];       /* +0x04 wire: compressed payload */
};
/* Sender peer entry in ring1 at peer_ring_owner+0x1c0 (lookup 0x14023f610 by
   u16 peer_id; ring2 twin lookup 0x14023f660 entries differ: +0x98 ptr/+0xa0 byte).
   Only offsets actually read in process_incoming_session_events 0x140855e20: */
struct pw_f_sender_peer_entry {
    uint8_t  _pad_000[0x80];
    uint16_t peer_id;         /* +0x80: cmp key (movzwl at 0x14085854e) */
    uint8_t  _pad_082[6];
    /* +0x88: sender name string object (lea+copy at chat case 0x140855fb0 via 0x14017b450) */
    uint8_t  name_str[0x18];  /* +0x88..+0x9f (size inferred bound, not proven) */
    uint8_t  _pad_0a0[2];
    uint8_t  is_privileged;   /* +0xa2: gate byte -- case passes when !=0 if master byte set (name is inference) */
};
/* Function-local static singleton at 0x140d06810 (getter thunk 0x140296910 ->
   accessor 0x140296940, ctor 0x1402963c0). Only observed offsets: */
struct pw_f_global_singleton_d06810 {
    uint8_t  _pad_00[0x0a];
    uint8_t  byte_0a;         /* +0x0a: read at 0x14085a2f3 (case 0x48 fallthrough block) */
    uint8_t  _pad_0b[0x27];
    uint8_t  gate_master;     /* +0x32: ==0 bypasses privileged check in all gated cases (0x140857929 etc.) */
    uint8_t  _pad_33[9];
    uint8_t  byte_3c;         /* +0x3c..+0x41: consecutive bytes read at 0x14085a2f3-0x14085a323 */
    uint8_t  byte_3d;
    uint8_t  byte_3e;
    uint8_t  byte_3f;
    uint8_t  byte_40;
    uint8_t  byte_41;
};                            /* partial, size >= 0x42; strings at +0x10/+0x20 per copy func 0x1402969a0 overlap pad -- do not rely on pad layout */

/* Worker F session 2026-12-09 00:57 UTC: network cstring16, top-level handshake
   messages (seg0 types 1/6/7), singleton +0x48/+0x104 subobjects, and the
   SteamApps ownership/effective byte block at 0x140cfe3a8..ad.
   net_cstring16 (storm_str16 per Workers E/G): always heap-backed; reset
   (0x14017b550) allocs a 0x20-byte buffer, cap+0xc=0x20, len+8=0. Wire form
   (0x1401889c0): u16 length prefix, then raw bytes; read validates
   len-1 <= 0x1fff, on violation returns with the field left empty-initialized
   and the stream advanced only past the u16. */
struct pw_f_net_cstring16 {
    char*    ptr;             /* +0x00 heap buffer (min 0x20 alloc) */
    uint32_t len;             /* +0x08 */
    uint32_t cap;             /* +0x0c: 0x20 after reset 0x14017b550 */
};                            /* size 0x10 */
/* c_network_message_client_to_server_handshake: alloc 0x58, subtype dword+8=1,
   vtable 0x140b5fc78 slot0 0x14023c7f0. Created by ctor 0x14023c770 and by
   network_enqueue_client_handshake 0x14023d590 (name=arg2 string, version
   literal "v1.15.27"@0x140b90280, server=arg3 string, optional arg5 string
   via helper 0x14023d320, compat int from r9d). */
struct pw_f_c2s_handshake_msg {
    void*    vtable;          /* +0x00 */
    uint32_t subtype;         /* +0x08: 1 */
    uint32_t _pad_0c;         /* +0x0c */
    struct pw_f_net_cstring16 name;    /* +0x10 */
    struct pw_f_net_cstring16 version; /* +0x20 */
    struct pw_f_net_cstring16 server;  /* +0x30 */
    struct pw_f_net_cstring16 auth;    /* +0x40: only filled when arg5 non-null */
    int32_t  compat_bits;     /* +0x50: host compares vs effective globals a9/ab/ad */
    uint32_t _pad_54;         /* +0x54 */
};                            /* size 0x58 */
/* c_network_message_server_to_client_fail_handshake: alloc 0x28, subtype+8=6,
   vtable 0x140b97180 slot0 0x14023c870. Maker network_enqueue_fail_handshake
   0x14023d820(reason_edx). */
struct pw_f_s2c_fail_handshake_msg {
    void*    vtable;          /* +0x00 */
    uint32_t subtype;         /* +0x08: 6 */
    uint32_t _pad_0c;         /* +0x0c */
    int32_t  reason;          /* +0x10: codes 0..8 observed at drain callers */
    uint32_t _pad_14;         /* +0x14 */
    struct pw_f_net_cstring16 version; /* +0x18: "v1.15.27", len at +0x20 */
};                            /* size 0x28 */
/* c_network_message_server_to_client_handshake: alloc 0x40, subtype+8=7,
   vtable 0x140b797e8 slot0 0x14023c8d0. Host producer in drain fn at
   0x1408526ae; client consumer network_state_applier type7 at 0x14085e9d3
   uses +0x10/+0x14/+0x20 and blob via 0x1401f7050 (continuation untraced). */
struct pw_f_s2c_handshake_msg {
    void*    vtable;          /* +0x00 */
    uint32_t subtype;         /* +0x08: 7 */
    uint32_t _pad_0c;         /* +0x0c */
    int32_t  field_10;        /* +0x10: producer = [session_ctx+0x18538]; client stores back there */
    int32_t  field_14;        /* +0x14: producer zero-extends a u16 read at [obj+0x80]; client stores u16 to target+0x338 */
    int32_t  field_18;        /* +0x18: producer = [session_ctx+0xcdac8] */
    int32_t  field_1c;        /* +0x1c: producer = [r14+0x174] */
    int32_t  app_mask;        /* +0x20: bits 1/2/4 for apps 1542360/2124750/2383250, built from raw&&effective pairs */
    uint32_t _pad_24;         /* +0x24 */
    struct struct pw_f_blob_ptr_len blob; /* +0x28: via blob assign 0x14017b3c0 / transfer 0x140188f40 */
    uint8_t  flag_38;         /* +0x38: default 0 (word 0x0100 pre-stored); producer overwrites from [rbp+0x128] */
    uint8_t  flag_39;         /* +0x39: default 1 */
    uint8_t  _pad_3a[6];      /* +0x3a */
};                            /* size 0x40 */
/* Singleton at 0x140d06810 (accessor 0x140296940) subobjects read in case 0x48
   fail path and state_applier type7 continuation: +0x48 via accessor
   0x1402968f0 (add $0x48), +0x104 via accessor 0x140296920 (add $0x104).
   Only byte arrays actually read are listed; semantics of individual bytes
   beyond the creative-settings gather order are not proven. */
struct pw_f_global_singleton_d06810_ext {
    uint8_t  _pad_42[6];
    uint8_t  sub48[0x14];     /* +0x48..+0x5b: offsets 0x00..0x13 read at 0x14085a35a-0x14085a458 via accessor+0x48, and directly (+0x48..+0x5b) at 0x140855b8b-0x140855c03 */
    uint8_t  _pad_5c[0xa8];
    uint8_t  sub104[0x04];    /* +0x104: dword compared/stored in type7 continuation at 0x14085eb2e-0x14085eb40 (via lea +0x104) -- size beyond 4 unproven */
};                            /* partial, do not trust size */
/* SteamApps ownership/effective bytes (globals, not a struct): three pairs at
   0x140cfe3a8..ad. Raw byte = SteamApps008 vtable+0x38 call with
   edx=appid in fn 0x14027a810 (base 1542360 -> a8, 2124750 -> aa, 2383250 -> ac;
   exact slot API name not proven). Effective byte starts as copy of raw, then
   setters compute effective = raw && session-mask-bit (bit1/bit2/bit4 resp.):
   mask sources traced: settings-object bytes (0x140841032), [obj+0x20] dword
   (0x140846e44, 0x14085ea00 type7), world+0xbbbc0 dword (0x1405eb376). Reset
   site 0x140840d68 zeroes all three effective bytes once (guard byte).
   Host drain builds the wire mask the other way: bit set iff raw&&effective
   for that pair (0x140852672-0x1408526ab). Readers typically test raw and
   effective as a pair (e.g. creature spawn 0x1405467e5/0x1405467f2). */
/* Named-field stream ctx (stack struct in network_state_applier type7 case
   at rsp+0x48, built at 0x14085ea51-0x14085ea6a): passed to blob transfer
   0x1401f7050 and named-field applies 0x1408fded0/0x1408fe110/0x1408f36c0/
   0x140192ce0. In the type7 trace ptr/len/obj are NULL (r14d=0 from head
   0x14085e950), mode=1 constant (r11d=lea 1(%r14) at 0x14085e990), bool=0. */
struct pw_f_named_ctx {
    void*    ptr;             /* +0x00: blob buffer (ctx flavour dependent) */
    uint32_t len;             /* +0x08 */
    uint32_t _pad_0c;         /* +0x0c */
    void*    stream_wrapper;  /* +0x10: 0x18 alloc mirroring {&ctx,ptr,len,bool} after setup */
    void*    obj;             /* +0x18: mode0 blob target obj (string at +0x488, len +0x490) */
    int32_t  mode;            /* +0x20: 0=apply-from-tree, 1=stream-exchange */
    uint8_t  flag_24;         /* +0x24: setter unlocated on type7 path (always 0 there) */
};                            /* size 0x28 */
/* Client-side remote-peer object (alloc 0xc0 in network_remote_player_
   get_or_create 0x14023fa20, ctor 0x14023f880; ring at session owner
   +0x1d8 {items+0x1d8,cap+0x1e0,head+0x1e4,count+0x1e8}). Flag bytes are
   set ONLY on the create path and from connected_players entry bytes
   +0x18/+0x19/+0x1a; the found path (0x14023fb86) updates nothing.
   Host-side peers get word 0x0101 stored at +0xa2 in drain success
   (0x1408527ef: a2=1,a3=1) and byte a2=1 at 0x140852f98. */
struct pw_f_remote_peer {
    uint8_t  _pad_00[0x78];
    void*    refstr_78;       /* +0x78: refcounted string handle ptr, assigned via 0x1408eca40 on EVERY type10 announce (incl. found path) */
    uint16_t peer_id;         /* +0x80: lookup key */
    uint8_t  _pad_82[6];
    void*    name_buf;        /* +0x88: plain string16 {ptr+0x88,len+0x90} set on create */
    uint32_t name_len;        /* +0x90 */
    uint32_t _pad_94;         /* +0x94 */
    void*    sub_98;          /* +0x98: controlled-object holder; +0x90 -> object, +0x128 dword, +0x240/+0x24c transform */
    uint8_t  flag_a1;         /* +0xa1: entry byte+0x18 (create only); type11 other-peer notification suppressed when !=0 */
    uint8_t  privilege_a2;    /* +0xa2: entry byte+0x19 (create only); admin-gate sender byte on host side */
    uint8_t  flag_a3;         /* +0xa3: entry byte+0x1a (create only) */
};                            /* partial, alloc 0xc0 */
/* server_to_client_player_disconnected message (seg0 type11, alloc via
   factory; serialize 0x14021f310). Consumer network_state_applier case
   at 0x14085f19a: id match -> session +0x41c=4, localized reason string to
   string16 at session+0x420 (len +0x428), then network_session_teardown
   0x14023ff80 with app mask built from globals a8/ad. Other-peer path at
   0x14085f351 resets the found peer's sub-objects but does NOT remove the
   peer from the +0x1d8 ring nor clear +0xa1/+0xa2/+0xa3. */
struct pw_f_s2c_player_disconnected_msg {
    void*    vtable;          /* +0x00: 0x140b691b0 */
    uint32_t subtype;         /* +0x08: 11 */
    uint32_t _pad_0c;         /* +0x0c */
    uint16_t peer_id;         /* +0x10 */
    uint16_t _pad_12;         /* +0x12 */
    int32_t  reason;          /* +0x14: 3->loc 0x861, 4->loc 0x862, else loc 0x8aa */
};                            /* size 0x18 */
/* Tick-estimate ring entries (game+0xce398 ring, stride 0x10): pushed by
   network_state_applier type8 case per update object at 0x14085edba;
   trimmed to 180 entries (count field at game+0xce3a8 == ring+0x10);
   trimmed-mean delta stored as float at game+0xce3b0. */
struct pw_f_tick_sample {
    int32_t  local_time_ms;   /* +0x00: time_ms_since_start 0x140174e40 at push */
    uint32_t _pad_04;         /* +0x04 */
    int64_t  key_10;          /* +0x08: qword from update object +0x10 (its tick/key field) */
};                            /* size 0x10 */
/* server_to_client_event_update_peer_data (s2c seg2 subtype 0x8e/142,
   alloc 0x18; factory case at 0x140228ed5, maker 0x14022ba90, serialize
   0x14021ded0). Consumer dispatcher 0x14085f6a0 case 0x8e @0x14086523f:
   lookup in remote-peer ring +0x1d8 via 0x14023f660 by id at +0x10; if
   found, peer+0xa2 = byte+0x12 and peer+0xa3 = byte+0x13 (FULL overwrite,
   unlike type10 create-only), then if session self-peer at +0x1f0 has the
   same +0x80 id, self+0xa2/+0xa3 get the same bytes. Unknown peer id ->
   silent drop (no create). flag_a1 is never touched by this event. */
struct pw_f_s2c_update_peer_data_event {
    void*    vtable;          /* +0x00: 0x140b7b340 */
    uint64_t subtype;         /* +0x08: 0x8e */
    uint16_t peer_id;         /* +0x10 */
    uint8_t  admin_a2;        /* +0x12: -> peer+0xa2 */
    uint8_t  auth_a3;         /* +0x13: -> peer+0xa3 */
    uint8_t  _pad_14[4];
};                            /* size 0x18 */
/* client_to_server_request_spawn_creature (c2s seg1 subtype 0x26,
   alloc 0x98 per factory; serialize 0x1402325e0). Read path copies u32
   template_id -> +0x90 and u32 scale bits -> +0x94 with silent short-stream
   skips and NO range validation. Host applier case 0x26 passes +0x90 as
   int32 template_id to spawn_creature_from_request 0x1405467c0, which after
   alloc/ctor/ring-insert calls creature_template_lookup_by_index
   0x14050eda0 (unchecked index*0x168, valid 0..104 per Worker A table init)
   and reads entry+0x38 (float) and entry+0x48 (flags) -- see F-P12. */
struct pw_f_c2s_spawn_creature_request {
    void*    vtable;          /* +0x00 */
    uint64_t subtype;         /* +0x08: 0x26 */
    uint8_t  transform_10[0x80]; /* +0x10: transferred by 0x140188bb0 */
    uint32_t template_id;     /* +0x90: peer-controlled, unchecked */
    float    scale;           /* +0x94: peer-controlled float bits */
};                            /* size 0x98 */
/* c_network_message_client_to_server_request_mod_file_download
   (seg0 wire 15, alloc 0x18; factory imm 0xf at 0x14023d1aa, vtable
   0x140b1cc68, serialize 0x140221c20). Host wire15 case in
   network_host_peer_drain (0x140852a58) never reads +0x10/+0x14 (verified:
   zero hits for the object slot in the case range). The only traced client
   producer (inline at 0x140847230) always writes {0,false}. */
struct pw_f_c2s_request_mod_file_download {
    void*    vtable;          /* +0x00: 0x140b1cc68 */
    uint32_t subtype;         /* +0x08: 15 */
    uint32_t field_10;        /* +0x10: int32, silent short-read skip */
    uint8_t  field_14_bool;   /* +0x14: normalized sete-vs-1 on read */
    uint8_t  _pad_15[3];
};                            /* size 0x18 */
/* net string16 (handshake/mod-download fields; transfer
   net_stream_exchange_string16 0x1401889c0: u16 len prefix on wire, per-byte
   append via 0x14017ca10, reset via pw_str_reset_empty 0x14017b550 which
   keeps cap>=0x20 heap buffer). */
struct pw_f_net_string16 {
    char*    ptr;             /* +0x00 */
    uint32_t len;             /* +0x08 (u16 on wire in 0x1401889c0 read path) */
    uint32_t cap;             /* +0x0c */
};
/* c_network_message_server_to_client_mod_file_download
   (seg0 wire 16, alloc 0x40; factory imm 0x10 at 0x14023d1dc, vtable
   0x140b72ee8, serialize 0x14023cc40). Maker enqueue_mod_file_download_
   message 0x14023de40 swaps blob ptr/len with the caller temp but neither
   swaps nor initialises the cap fields (Worker K). Client consumer =
   network_client_session_accept_apply 0x140846630 subtype-16 case at
   0x14084672a (see PROGRESS-F 2026-12-09 01:13): gated by container
   byte+0x690 (set in same fn at 0x14084709f, cleared by wire17 case);
   name_10 (mount index) must be 1..4 digit chars, path_20 len 2..200,
   first byte '/' or '\\', no byte <=0x3f in mask 0xd4000404ffffffff
   (control chars, '"', '*', ':', '<', '>', '?'), no '|', no ".."
   substring (0x140ae2e38), must contain "." (0x140ae1f54); then blob_30
   decompressed via 0x14021cf70 and written under
   "working/mods_temp/<name_10><path_20>" via file-write helper
   0x1401f1320; if path contains "mod.xml" the mount is pushed via
   0x140182970. NOTE: not verified whether the join helper 0x14017b9a0
   treats a leading '/' in path_20 as absolute (would escape mods_temp). */
struct pw_f_s2c_mod_file_download {
    void*    vtable;          /* +0x00: 0x140b72ee8 */
    uint32_t subtype;         /* +0x08: 16 */
    uint32_t _pad_0c;
    struct pw_f_net_string16 name_10;  /* +0x10 (per TYPES-F string16 layout) */
    struct pw_f_net_string16 path_20;  /* +0x20 */
    struct pw_f_blob_ptr_len blob_30;  /* +0x30 */
};                            /* size 0x40 */
/* c_network_message_client_to_server_request_spawn_vehicle (seg0 wire
   14, alloc 0x118; ctor 0x14023c460, vtable 0x140b608c0, serialize
   0x14023c5a0). Serialize order (note string at +0xc0 is transferred
   AFTER the u16 at +0x100, i.e. wire order != memory order):
   transfer 0x14021b7f0 at +0x10 (transform block), blob at +0x90,
   blob at +0xa0, string16 at +0xb0, inline 24 bytes at +0xd0,
   transfer 0x1408fa7e0 at +0xe8 (internals not walked), u16 at +0x100,
   string16 at +0xc0, int32s at +0x104/+0x108/+0x10c/+0x110. All inline
   fields silent-skip on short stream (F-P2 family). Host drain stages
   wire14 objects into game+0xce338 (remove-at at 0x140852a24); final
   consumer of that staging ring not traced this session. */
struct pw_f_c2s_request_spawn_vehicle {
    void*    vtable;          /* +0x00: 0x140b608c0 */
    uint32_t subtype;         /* +0x08: 14 */
    uint32_t _pad_0c;
    uint8_t  transform_10[0x80]; /* +0x10: via 0x14021b7f0 (identity 1.0 doubles preset in ctor) */
    struct pw_f_blob_ptr_len blob_90;  /* +0x90 */
    struct pw_f_blob_ptr_len blob_a0;  /* +0xa0 */
    struct pw_f_net_string16 str_b0;   /* +0xb0 */
    struct pw_f_net_string16 str_c0;   /* +0xc0 (wire order after +0x100) */
    uint8_t  field_d0[0x18];  /* +0xd0: inline 24-byte transfer */
    uint8_t  field_e8[0x18];  /* +0xe8: via 0x1408fa7e0, not walked */
    uint16_t field_100;       /* +0x100 */
    uint16_t _pad_102;
    int32_t  field_104;       /* +0x104 */
    int32_t  field_108;       /* +0x108 */
    int32_t  field_10c;       /* +0x10c */
    int32_t  field_110;       /* +0x110 */
};                            /* size 0x118 (0x114 used) */
/* SESSION45 CORRECTION/EXTENSION to pw_f_c2s_request_spawn_vehicle above:
   field_e8 is NOT opaque -- it is an embedded cost ring header
   {items+0xe8, cap+0xf0, head+0xf4, count+0xf8} (exactly 24 bytes, before
   field_100). Host consumer network_host_apply_request_spawn_vehicle
   0x140784e30 (sole caller: game_state_fixed_step ce338 loop at
   0x14086abe8, subtype==0xe only) iterates entries stride 0x18, looks each
   up via 0x140471180(container=[game]+0xbb670, &entry), reads entry+0x10
   (int32 cost factor) * lookup+0x2b4, eligibility byte lookup+0x270 and
   type lookup+0x2ac (==0x25 exempts the eligibility flag). Final consumer
   of ce338 staging ring is now traced (was "not traced" above). NOTE leak
   caveat (F-P15): after apply, ce338 loop pops via ring_queue_pop_front_
   free16 0x1408d3fa0 (sized-delete edx=0x10, no member cleanup traced in
   0x140784e30: zero mov-stores to req fields, no frees of blob_90/blob_a0/
   str_b0/str_c0/ring items) -- member buffers may leak per request. */
struct pw_f_spawn_vehicle_cost_ring_entry {
    uint8_t  field_00[0x10];  /* +0x00: entry key block passed by ref to 0x140471180, internals not walked */
    int32_t  cost_factor;     /* +0x10: multiplied by lookup+0x2b4 into currency cost */
    uint32_t field_14;        /* +0x14 */
};                            /* size 0x18 (stride verified by lea (idx*3)*8) */

/* SESSION46 CORRECTION/EXTENSION (supersedes the SESSION45 note above
   where they differ): cost-ring entry key block at +0x00 is a string16
   {ptr+0x00, len+0x08} (0x140471180 reads len at entry+8, ptr at entry+0;
   reserve 0x1408d4110 zeroes ptr/len/qty then string-resets). Transfer
   0x1408fa7e0 read path clears via 0x14089dc50, reads u16 count (silent
   short-stream fallback = uninitialized stack slot, see PROGRESS-F
   session46 finding 4), validates 1..32768, reserves per entry.
   Entry qty at +0x10 is a peer-controlled int32 with NO sign check in
   the host spawn-apply loops (F-P16). */
struct pw_f_spawn_vehicle_cost_ring_entry_v2 {
    struct pw_f_net_string16 key_00; /* +0x00: ptr+0x00 len+0x08 (cap field, if any, not used at +0x10 boundary) */
    int32_t  qty_10;                 /* +0x10: peer int32 multiplier vs def unit cost */
    uint32_t field_14;               /* +0x14 */
};                            /* size 0x18 */
/* Component definition object returned by 0x140471180 / loaded via
   0x1404714b0->0x140471a50. Only fields traced/verifiable this session;
   total size NOT proven (do not cite a sizeof). */
struct pw_f_component_definition_partial {
    uint8_t  _pad_000[0x270];
    uint8_t  listed_flag_270;        /* +0x270: name-list membership, set 0/1 only by 0x140470dd0 (stores at 0x140470f9e/0x140470fa7) */
    uint8_t  _pad_271[0x288 - 0x271];
    struct pw_f_net_string16 name_288; /* +0x288: ptr+0x288 len+0x290 (0x140471180, 0x140470dd0) */
    uint8_t  _pad_298[0x2ac - 0x298];
    int32_t  type_2ac;               /* +0x2ac: ==0x25 exempts spawn eligibility abort (0x140784efb) */
    int32_t  unit_cost_2b4;          /* +0x2b4: multiplied by entry qty into currency cost (0x140784f34/0x140785007) */
    uint64_t flags_2b8;              /* +0x2b8: bits 0x80/0x800 tested in 0x1404714b0 (0x140471523/0x14047152b); semantics beyond bit tests not proven */
    uint8_t  _pad_2c0[0x2e0 - 0x2c0];
    int32_t  id_2e0;                 /* +0x2e0: copied from registry entry [entry+0x38] at 0x140471576 */
};                            /* size not proven; fields above are offset-verified only */

/* Worker F session 2026-12-09 14:36 UTC (session58) corrections:
   1. pw_f_c2s_request_spawn_vehicle.field_e8 is the embedded cost ring
      {items+0xe8,cap+0xf0,head+0xf4,count+0xf8} stride 0x18 (already noted in
      SESSION45/46 blocks above); entries {string16 key+0x00, int32 qty+0x10}
      per pw_f_spawn_vehicle_cost_ring_entry_v2.
   2. pw_f_c2s_spawn_creature_request.template_id (+0x90) flow CONFIRMED in
      spawn_creature_from_request 0x1405467c0: ebp = r8d template id stored to
      the request at 0x1405468?? no -- ebp is the helper's r8 arg (applier case
      0x26 passes [node+0x90]); helper calls creature_template_lookup_by_index
      0x14050eda0 with ecx=ebp at 0x14054686b AFTER ring insert at 0x140546865,
      then reads entry+0x38 float (*100*scale -> obj+0x3f4/f8/fc, scale from
      xmm6 = helper r9 arg) and entry+0x48 flags (obj+0x3d0 type 0x1d/0x1c/0x1b);
      template_id stored verbatim at obj+0x580, scale at obj+0x584, no finite/
      range check. Global gates 0x140cfe3aa/ab are RAW bytes (a8/aa pair per
      00:57: aa raw = app-owned 2124750) -- helper tests aa/ab raw copies, not
      the effective a9/ab/ad mask (corrects earlier "raw&&effective" phrasing
      for this helper only; effective semantics elsewhere unchanged).
   3. delta_blob_apply_rle_runs 0x14021d260: pos(32-bit) advance is bounded by
      the unsigned count<=out_len-pos check at 0x14021d302 on EVERY run
      (flag0 and flag1 alike), so pos can never exceed out_len and the
      32-bit wrap claimed 02:30 is unreachable; remaining defect is the
      semantic silent-skip+reparse at 0x14021d311/0x14021d32d (see F-P2).
   4. blob_decompress_payload core chain: 0x14017dd50 -> inflate_process_stream
      0x14017de70 (sole 2 callers, both inside decompress path); inner fn's
      only (%r14) store zeroes *out_len_io on the failure epilogue
      (0x14017f4f8); the compressed src passed to the wrapper is read-only as
      traced (all buffer writes go through the 0xab10 stream struct).
   5. mm_network_api vtable at 0x140ba2e90 (COL 0x140bca910, TD
      .?AUmm_network_api@@ at 0x140ce3838): exactly 3 slots --
      slot0 empty 0x14008fce0, slot1 tick_process_peer_rings 0x14018c650,
      slot2 teardown 0x14018cab0; following qwords are string data. */

/* Worker F session 2026-12-09 14:44 UTC (session59-64): mm_network_api embedding,
   app-data callback, peer state machines, frame-loop placement of tick.
   mm_network_api (ctor 0x14023e580, entry after int3 pad 0x14023e575-7f, ret
   0x14023ea18): base vtable 0x140b115d8 at +0x00 then derived 0x140ba2e90
   (.?AUmm_network_api@@) at 0x14023e606; "network" string16 @0x140b857d8 at
   +0x78 (0x14017b4a0 at 0x14023e600); mutex at +0x68 (spin rule edx=2) and
   +0xb8 (ring_guard_maker via 0x14095e8a0 edx=2); peer rings +0x88/+0xa0;
   server-config subobject at +0x210 (ctor 0x140241d10 at 0x14023e776,
   defaults: name "Stormworks-Server" port 25564 maxplayers 30 per Worker A);
   scratch 0xa00000 buf at +0x158/+0x160 (0x14023e99b); WSAStartup(0x101)
   once at 0x14023e9be (on 0x1/0x1 version match calls 0x14017ccc0, else
   WSACleanup); message registry 0x140237a90(rcx=this) at 0x14023e961.
   Embedded at c_application_data+0x280 (ctor 0x14027a4e0, sole caller
   mm_platform init 0x14089c411 with rcx=platform+0x13d0; vtables
   0x140affe68 mm_application_data then 0x140b18bf0 c_application_data, each
   exactly 1 text slot + string data). App-data callback subobject at
   +0x4fe8 (owner at +0x10, fn 0x14027bd10 at +0x18, SteamAPI id 0x151):
   0x14027bd10 parses C-string arg, requires "+connect " prefix
   (@0x140b52288 via 0x14099f958 at 0x14027bd9c), strips 9 bytes, calls
   0x1409ae920(data,&str,10) -> stored qword at data+0x3e8, byte 1 at
   data+0x22f. Session object embedded at game? (not proven; +0x280 in
   game tick handlers is session ctx, NOT this api object).
   Peer entries: state dword+0x00 (server 0/1/2, client 0/1/2/3), tick
   fields +0x04/+0x08/+0x0c/+0x10(stale-load)+0x14(conn-since)/+0x18(slot
   stamp); slot ring {items+0x10,cap+0x18,head+0x1c,count+0x20} stride
   0x200 (u16 id at +0x00, conn ptr at +0x08, flag byte+0x20); server
   u16-id ring {items+0x28,cap+0x30,head+0x34,count+0x38}; server rx ring
   at peer+0x98 {items+0x98,cap+0xa0,head+0xa4,count+0xa8} popped by
   peer_ring_pop_front_refcounted 0x140189150 (mutex peer+0x68); client
   poll ring at peer+0x268 (0x140189020), send ring at peer+0xd8
   (0x140189d80), guards +0x210 (fail record) / +0x1c8 (server rx push).
   Timeouts (ms vs time_ms_since_start 0x140174e40): 0x3e8 keepalive/poll,
   0xea60 conn-liveness, both unsigned. Tick dispatch for mm_network_api
   slot1 remains unlocated (zero direct calls; vtable-only; candidate
   callers ruled out: game ce5d0/ce5a0 ring slot+8 pair, session-ctx
   +0x280 leas in game tick, UI-framework reg-form hits) -- thread claim
   for F-P23 stays conditional. Frame thread proven for the NETWORK UI
   path: application_frame_loop_and_present 0x1408e08d0 (thunk 0x14089c620
   from WinMain loop per Workers H/I) calls network-section update
   0x1401dd770 at 0x1408e0918 every frame (charts throttled 1000ms).
   Timer helper 0x140174d60 (TLS guard 0x140d06950, 545 direct callers)
   feeds frame pacing at 0x1408e08e7 -- exact QPC semantics not proven. */
struct pw_f_mm_network_api_embedded { /* embedded at c_application_data+0x280; size >= 0x4800 (scratched field +0x47f0 at 0x14023e958) */
    void*    vtable;            /* +0x00: 0x140ba2e90, 3 slots (0 empty 0x14008fce0, 1 tick_process_peer_rings, 2 teardown) */
    uint8_t  _pad_008[0x60];
    void*    mutex_68[0x18/8];  /* +0x68: CRITICAL_SECTION-ish (init 0x14095e8a0 edx=2) */
    uint8_t  state_70;          /* +0x70: byte 0 at ctor 0x14023e5f1 */
    uint8_t  _pad_71[7];
    struct pw_f_net_string16 name_78; /* +0x78: "network" */
    struct pw_f_ptr_ring ring_peers_in;  /* +0x88 (see pw_f_mm_network_api) */
    struct pw_f_ptr_ring ring_peers_out; /* +0xa0 */
    uint8_t  mutex_b8[0x18];    /* +0xb8 */
    uint8_t  _pad_d0[0x80];
    void*    scratch_buf_158;   /* +0x158: 0xa00000 alloc */
    uint32_t scratch_len_160;   /* +0x160 */
    uint32_t _pad_164;          /* +0x164 */
    uint8_t  _pad_168[0xa8];
    uint8_t  server_config_210[0x128]; /* +0x210: subobject via 0x140241d10 (bounds inferred from +0x338 word store) */
    uint16_t flag_338;          /* +0x338: bp word store at 0x14023e77c */
    int32_t  field_33c;         /* +0x33c */
    /* ... rings/buffers +0x340..+0x47f0 (registry tables built by 0x140237a90 at this+0) ... */
};
struct pw_f_c_application_data { /* alloc size >= 0x4ff8; ctor 0x14027a4e0 */
    void*    vtable;            /* +0x00: 0x140b18bf0 */
    uint8_t  _pad_008[0x224];
    uint8_t  connect_ok_22f;    /* +0x22f: set 1 by connect-command callback 0x14027bd53 */
    uint8_t  _pad_230[0x4c];
    uint8_t  mm_network_api_280[0x4c88]; /* +0x280 embedded mm_network_api (size bound from data+0x4fe8 callback - 0x280) */
    void*    callback_owner_4ff8; /* +0x4ff8 (= +0x4fe8+0x10): owner==this at 0x14027a7d8 */
    void*    callback_fn_5000;    /* +0x5000 (= +0x4fe8+0x18): 0x14027bd10 */
    /* NOTE CORRECTED session64: no field at data+0x3e8 in this struct -- that offset is inside mm_network_api_280 (api+0x168). The rich-presence callback stores rax at data+0x3e8 (i.e. into the api subobject) and byte 1 at data+0x22f (connect_ok_22f above, a genuine app-data field). */
};

/* Worker F session 2026-12-09 14:44+ UTC (session65, appended after session59-64
   entry; date in PROGRESS-F): mm_network_api thread dispatch + poll/reassembly.
   mm_thread_object_thread_proc 0x14017ce20 (entry after int3 pad
   0x14017ce1c-1f): rbx=obj(rcx); slot0 call *(%rbx) at 0x14017ce41 locks? no --
   calls 0x14017cb00([obj+0x78]) first at 0x14017ce36, then slot0; loop locks
   mutex at obj+0x20 (0x14095e8d0 at 0x14017ce60), checks stop byte obj+0x70
   (cmpb at 0x14017ce89, jne -> slot2 tail-jmp *0x10(%rax) at 0x14017cedf),
   unlocks (0x14095e8f4), calls slot1 *0x8(%rax) at 0x14017ce9d. For
   mm_network_api (vtable 0x140ba2e90 pefile-verified: slot0 0x14008fce0 empty,
   slot1 0x14018c650 tick_process_peer_rings, slot2 0x14018cab0 teardown;
   following qwords are string bytes) this is the ONLY dispatch: zero direct
   calls to 0x14018c650 or 0x14017ce20 image-wide. Start:
   mm_thread_object_start_thread 0x14017ccc0 (3 call sites: api ctor
   0x14023e9df rcx=rdi, 0x1402bd672 rcx=lea [rsi+0x7f920], tail-jmp 0x14084e29f)
   clears stop byte +0x70, allocs 0x10 closure {obj, proc} (proc lea
   0x14017cce7), spawns via 0x1409b771c at 0x14017cd1c (start fn 0x140956750),
   stores handle at +8/+0x10, sets started byte +0x18=1. Base class default
   tick mm_thread_object_default_tick 0x14017ce10 = {mov $1,%ecx; jmp *Sleep}
   (vtable 0x140b115d8 slot1) -- the api tick's Sleep(1) tail at 0x14018ca6a
   mirrors base cadence but runs on this dedicated thread, NOT the frame/main
   thread: F-P23 re-scoped to "dedicated network thread spins ~1kHz even idle"
   (poll early-out at 0x14018c3ea-f8 skips Steam poll when both ring counts
   [api+0x98]/[api+0xb0] are zero, then tick still Sleeps).
   Poll mm_network_api_poll_steam_messages 0x14018c370: locks api mutex +0xb8,
   Steam ctx 0x140cc5728 slot1 with (channel 0xf default / arg2-1, msgs
   rsp+0x80, max 0x40), credits [msg+8] to stats +0x60, routes by steam-id
   ([msg] vs client [elem+0x10] scan -> client intake 0x14018a0a0 at
   0x14018c62c; else host scan -> host intake 0x14018b460 at 0x14018c560;
   sole callers). Reassembly network_message_reassembly_append 0x1401898f0
   CORRECTION: on seq mismatch it resets state and DROPS the chunk unless
   seq==0 (test ebp at 0x140189977 jne 0x140189a17 ret al=0) -- a single lost
   chunk therefore also loses the resync chunk that follows it (it becomes the
   new expected-0 mismatch and is dropped too); recovery requires a fresh
   seq==0 chunk from the sender's next message. Sender flush
   mm_network_channel_queues_flush 0x140189d80 numbers chunks seq=0,1,2...
   per message (incl 0x4 at 0x140189f23) with chunk<=0x7fc00, prio 9/8.
   Lobby: NO Steam lobby API in this binary -- pefile imports from
   steam_api64.dll are only the 11 generic Init/Context/Callback exports;
   string search finds 0 hits for CreateLobby/JoinLobby/LobbyCreated/
   SteamNetworkingSockets (SteamMatchmakingServers002 at 0x140cd2c3d is an
   RTTI/interface name only; SteamNetworkingMessages002 at 0x140b857a8 is the
   P2P path; GameRichPresenceJoinRequested is the invite-join callback). */

/* session66: Steam poll intake / control-channel layout (offsets verified in objdump) */
typedef struct pw_f_client_poll_object {
    uint32_t state;        /* +0x00: 1=pre-establishment(buffer), 2=established */
    int32_t  param5;       /* +0x04: stored from poll stack20 at intake entry */
    /* +0x08..+0x17 unused by intake */
    /* inbound reassembly states: slot(channel) = +0x30 + channel*0x18, channel 0..7 (8 slots) */
    uint8_t  pad_18[0x18]; /* +0x18 slot -1 base (client+0x18+(ch+1)*0x18) */
    /* pre-establishment fragment queue at +0x1f0: stride 0x18 {ptr+0, len+8, channel_byte+0x10} */
    uint8_t  pad_1f0;      /* marker: queue header +0x1f0 {items+0x1f0, cap+0x1f8, head+0x1fc, count+0x200} */
    // total bytes stored at +0x208 (cap check (total+len)<=0x2000000)
    // packet ring at +0x268 {items,cap,head,count}, mutex at +0x280 (ring+0x18); elements 0x20 type0/type1 cmds
    // fail-record: mutex +0x210, once-flag byte+0x262, reason dword+0x264 (0x14018a010)
} pw_f_client_poll_object;
typedef struct pw_f_host_session_entry {
    uint16_t key;          /* +0x00: (u16)++host+4 assigned at create */
    uint64_t steam_id;     /* +0x08 */
    uint32_t param6;       /* +0x10: last poll param6 (channel/len echo), also +0x14 at create */
    uint32_t param6b;      /* +0x14 */
    uint32_t last_tick;    /* +0x18 */
    uint8_t  disconnected; /* +0x20 */
    /* inbound reassembly slots at +0x28 + channel*0x18 (8 slots to +0xe8); outbound channel queues at +0xe8 stride 0x20 */
} pw_f_host_session_entry;

/* session67: SteamNetworkingMessages002 message descriptor (poll array element).
   Poll array at rsp+0x80 holds POINTERS (mov 0x80(%rsp,%rbp,8) at 0x14018c460);
   each message struct fields read in poll body 0x14018c370:
   +0x00 data ptr (r15=[msg], forwarded as r8/r9 to intakes; NOT copied by poll)
   +0x08 size/len i32 (esi=[msg+8] credited to stats+0x60; r14d re-read as len arg)
   +0x10 identity kind u32 (==0x10 => id form, else id treated as 0)
   +0x18 identity id u64 (rsi, compared vs client elem+0x10 / host entry+8)
   +0xb8 free vfn ptr (rax=[msg+0xb8]; call *%rax at 0x14018c582 releases msg)
   Poll channel order per pass: 0xf (control) then 0..7 (counter 0..8,
   channel = counter==0 ? 0xf : counter-1); per-channel drain cap 0x40 ptrs,
   one refill poll if count==0x40 (replaces count). msg+0x08 len is TRUSTED
   by intakes (memcpy lengths) -- poll itself never validates vs any bound. */
struct pw_f_steam_poll_msg {
    void*    data;        /* +0x00 */
    int32_t  size;        /* +0x08 */
    uint32_t _pad_0c;
    uint32_t id_kind;     /* +0x10: 0x10 = steamid form */
    uint32_t _pad_14;
    uint64_t id;          /* +0x18 */
    uint8_t  _pad_20[0x98];
    void*    free_fn;     /* +0xb8: called after routing (call *%rax) */
};
/* session67: identity descriptor built by control-send 0x140189a70 (rsp+0x50)
   and poll-identity 0x140189b80 (rsp+0x20). Steam CSteamID-ish wrapper:
   {u32 0x10, u32 8, u64 id}. Mark-send passes channel 0xf, nLen 1,
   nFlags 9 ([rsp+0x20]=9), data=&mark byte (1 byte at pre-prologue rsp+0x10);
   success iff slot0 result eax==1 (then stats+0x5c++ under lock). */
struct pw_f_steam_identity_desc {
    uint32_t kind;   /* +0x00: 0x10 */
    uint32_t size;   /* +0x04: 8 */
    uint64_t id;     /* +0x08 */
};

/* session68 (2026-12-09): handshake ticket + peer-limit adoption.
   Client handshake (seg0 wire1, alloc 0x58): {name+0x10, version+0x20
   "v1.15.27", server+0x30, ticket+0x40, compat+0x50}; string16s
   {buf+0, len+8, cap+0xc}. Ticket fetched via 0x14023d320 (5s
   Sleep(10) poll, no RunCallbacks pump in loop; flag set by
   0x14023d310) when enqueuer auth arg ([rsp+0x90]) non-null -- all
   three enqueuer callers pass non-null (0x14023ef12/0x14023f5db/
   0x140844566 lea stores). Listen-host drain 0x140851de0 case1:
   reads compat+0x50, version+0x20, server+0x30, peer cap -- ZERO
   reads of ticket buf+0x40/len+0x48 in case region (F-verified
   scan); empty/garbage/missing ticket accepted identically.
   Dedicated server64 (Worker A) hex-decodes +0x40 and validates
   via gameserver interface -> reason 9 on failure: fix must NOT
   globally skip ticket fetch.
   Peer limit api+0x174: ctor default 10 (0x14023e6d5 movl $0xa).
   Host gate: active < [api+0x174]+1 unsigned (inc at 0x1408520fc,
   cmp/jb pass at 0x140852105, fail reason3 at 0x14085210e);
   stamp verbatim to type7 msg+0x1c (r15d=[api+0x174] at
   0x1408526ae). Client accept 0x140846630: mov eax,[r15+0x1c] at
   0x140846e3a; mov [rdi+0x174],eax at 0x140846e3e -- NO clamp in
   surrounding window (F-verified). 0xFFFFFFFF wraps cap test to
   active<0 (reject-all when later listen-hosting); persists in
   process-lifetime api object. Tick epoch game+0xccf7c: exactly
   2 disp32 sites (write 0x14085ecb0 applier case9, read
   0x140853123 set_loaded handler) -- echoed, never consumed.
   Poll-identity 0x140189b80 al==1/*out==0 benign at both callers:
   client 0x14018a960 tests al only (false->teardown edx=6;
   true->60s liveness, *out unused), server 0x14018bf3f tests al
   only (false->teardown-by-id 0x14018b050; true->stores *out==0
   to slot+0x1c and enqueues type3 keepalive event). */

/* session69 voice/chat replication (offsets verified in serializers/factories) */
struct pw_f_c2s_send_chat_message { /* alloc 0x18, subtype qword 2, vtable 0x140b7c3a0 */
  void *vtable;              /* +0x00 */
  uint64_t subtype;          /* +0x08 = 2 */
  struct pw_f_net_cstring16 text;           /* +0x10 string16 */
};
struct pw_f_c2s_send_voice_message { /* alloc 0x28, subtype qword 3, vtable 0x140b61de8 */
  void *vtable;              /* +0x00 */
  uint64_t subtype;          /* +0x08 = 3 */
  struct pw_f_blob_ptr_len blob;    /* +0x10 peer audio bytes (ptr+0x10,len+0x18) */
  int32_t field_20;          /* +0x20 int32 (peer-controlled, silent-skip if short) */
};
struct pw_f_c2s_update_voice_state { /* alloc 0x18, subtype qword 4, vtable 0x140b61670 */
  void *vtable;              /* +0x00 */
  uint64_t subtype;          /* +0x08 = 4 */
  uint8_t flag;              /* +0x10 bool, sete-normalized */
};
struct pw_f_s2c_chat_message { /* alloc 0x30, subtype qword 1, vtable 0x140b4d678 */
  void *vtable;              /* +0x00 */
  uint64_t subtype;          /* +0x08 = 1 */
  struct pw_f_net_cstring16 str_a;          /* +0x10 string16 */
  struct pw_f_net_cstring16 str_b;          /* +0x20 string16 */
};
struct pw_f_s2c_voice_message { /* alloc 0x50, subtype qword 2, vtable 0x140b51ac0 */
  void *vtable;              /* +0x00 */
  uint64_t subtype;          /* +0x08 = 2 */
  struct pw_f_blob_ptr_len blob;    /* +0x10 audio bytes */
  struct pw_f_net_cstring16 name;           /* +0x20 string16 */
  int32_t field_30;          /* +0x30 */
  int32_t field_34;          /* +0x34 peer id u16 used by consumer */
  float field_38;            /* +0x38 */
  double field_3c;           /* +0x3c */
  int32_t field_44;          /* +0x44 */
  int32_t field_48;          /* +0x48 */
  uint8_t flag_4c;           /* +0x4c bool, sete-normalized */
};

/* session70: '?' chat interpreter (process_incoming_session_events subtype2,
   0x140855fb0). Keywords are INLINE NUL-terminated ASCII in .rdata (NOT a
   pointer table -- 0x140b16ab0 region is interleaved string storage):
   ?ban@0x140b16ab0 (memcmp len5), ?kick@0x140b16af8 (memcmp len6),
   ?remove_admin@0x140b16b18, ?add_admin@0x140b16b40,
   ?remove_auth@0x140b16b68, ?add_auth@0x140b16ba8 (strcmp 0x1409db4a0),
   ?reload_scripts@0x140ba97b8 (single-token path).
   Tokenizer 0x14017c6e0(text, sep=" "@0x140b87cec, out_vec) -> vec
   {items@+0x80, cap@+0x88, count@+0x90} string16s. count==2: six admin
   cmds, each gated ONLY on sender peer byte+0xa2!=0 (8 hits in
   0x140855fb0..0x140856380; 0 hits on singleton byte+0x32; 0 calls to
   0x140296910) then strtol(token1,0,10) via 0x1409ae86c -> handler.
   count==1 token0==?reload_scripts: gate byte+0xa2!=0 at 0x14085630f ->
   0x14086dd80(game,rbx,r14,0) sets byte [game+0xcdc69]=1 at 0x140856317.
   Other counts (0,>=3 and unknown single tokens): fallthrough
   0x14085633a -> 0x1405d3b40(peer_ring=game+0x12248, msg, vec,
   peer_id=[sender+0x80], flags={a2,a3}) -> per-peer 0x1405bafc0
   (onCustomCommand) -- Lua/custom-command dispatch, ungated by design
   (handlers re-gate commands that touch host state).
   Peer flags: +0xa2 admin, +0xa3 auth (set/cleared by add/remove handlers). */
/* session70 SteamUser021 slot census (ctx 0x140cc56c8, 29 lea refs):
   slot +0x58 (idx11) appears ONLY in voice consumer subtype2
   (mov 0x58(%rax),%r10 at 0x14085fd30/82, call *%r10 at
   0x14085fd5b/ad) -- zero other near-ctx sites. Shape = DecompressVoice:
   (this, data=MOV rdx=[node+0x10] blob ptr (NOT steam-id), len r8d,
   outbuf r9, rate edi-from-dispatcher-head (xor edi,edi at
   0x14085f755; inner edi provenance not walked -- do not cite a value),
   &outlen stack28, [node+0x30] stack30); eax==0 ok, eax==4 buffer-too-
   small (retry loop), else drop. Exact Steam name NOT proven from binary
   alone (no ISteamUser RTTI/vtable in exe) -- cite as
   steamuser_voice_decompress_shape. Other ctx slots: +0x10 GetSteamID
   shape (16 sites), +0x68 GetAuthSessionTicket shape (ticket fn),
   +0x70 InitiateGameConnectionRcvTicket-shaped (sign-in). */

/* session71: desync label + tick estimate + packet logger store + thread objects */
struct pw_f_desynced_label_target { /* peer subobject at [rbx+0x88] in 0x140796b40 (<50 gate) */
  uint8_t pad_00[0x58];
  struct pw_f_net_cstring16 label;   /* +0x58 string16 (len at +0x60, compared vs r14d at 0x140797269); "desynced" assigned when counter<50 */
  uint32_t colour;                   /* +0x68 packed RGBA bytes compared/stored (0x1407972f4..) */
};
struct pw_f_packet_logger_store { /* embedded at mm_network_api+0x430 (rbx in ctor), alloc-size free 0x47f8 */
  void *vtable;              /* +0x00 vtable 0x140af9830 (COL 0x140bd7cc0, TD .?AUc_network_packet_logger@@) */
  uint8_t pad_08[0x48];
  uint8_t slots[0x47d8];     /* 6 string16 slots at +0x50/+0x3b0/+0x710/+0xa70/+0xdd0/+0x2300 (ctor idx via 0x14095c9f8; dtor via 0x14095c928 + 0x14023c1b0) */
  /* +0x47f0 dword zeroed in ctor (0x14023e958) */
};
struct pw_f_game_thread_object { /* embedded update thread at game+0xce1a0 (vtable 0x140b581b8) */
  void *vtable;              /* +0x00 [empty, tick 0x1408496c0, empty] */
  uint8_t pad_08[0x80];
  void *field_088;           /* +0x88 -> tickmain arg1 at 0x140849758 */
  void *field_090;           /* +0x90 -> tickmain arg2 */
  void *field_098;           /* +0x98 -> tickmain arg3; r9 = field_098+0x280 (api) */
  uint8_t pad_a0[0x18];
  uint8_t ticket_mutex[0x98];/* +0xa0 mutex (spin) + CV +0xf0 through +0x137; tickets at +0x138/+0x13c are done/requested counters used by tick 0x1408496c0 (mutex-relative +0x98/+0x9c locks in tick body) */
  /* name string16 at +0x78 = "update" (ctor 0x14089979a, str @0x140b15ab8) */
};
struct pw_f_ocean_wave_thread_object { /* embedded at wrapper+0x7f920 (vtable 0x140b65cd0) */
  void *vtable;              /* +0x00 slots [0x1402ba640, 0x1402ba880 tick, 0x1402ba710] */
  /* name string16 at +0x78 = "ocean_wave" (@0x140b5ff70); mutex +0x34180, CV +0x341d8; handles +0x280a0.. */
};
/* Tick estimate: game+0xce3b0 float init 16.0 (0x41800000 @ ctor 0x14089988d);
   writer applier type8 trimmed-mean (0x14085f076); readers: session_tick
   budget cvttss2si at 0x14086d237 (clamped >=1, cmova) ONLY disp32 consumer;
   game+0xce55c int init 60 (ctor 0x14089994b), writer computed rate 1000/avg
   at fixed_step 0x14084d1d5 ([sim+0xcb8] mirror), reader 0x14086be4a (config
   object alloc size? in 0x14086a4c0 fixed_step -- context head only). */
/* Desync event path: executor case58 (0x1407b8ef1) -> label fn 0x140796b40
   -> on <50 assigns "desynced" to [+0x58] slot of peer subobject; then
   [world+0x3c43]=event byte+8 (0x1407b8f0d). 3c43 census = 3 sites:
   clear (label path), read at gate 0x14084d235 (refresh_player_list_ui
   enqueue gated by 0x140cef64e && 3c43 at 0x14084d221/235), set=1 at
   refresh handler 0x14086301f. No simulation reset in label fn. */

/* session72: packet-logger widget + ocean tick buffers.
   Logger vtable 0x140af9830 slots 2-4 = SHARED mm_ui_widget_container fns
   (0x1401df7a0 in 12 vtables, 0x1401df890 in 172, 0x1401df950 in 344 --
   qword census). All three touch ONLY the small header fields:
     +0x10/+0x14 floats (positions), +0x20 parent ptr, +0x30 items,
     +0x38 cap, +0x3c head, +0x40 count, child byte +0x1c enabled,
     +0x48/+0x49 dirty flags, +0x4a int, +0x4d layout gate.
   ZERO refs to the logger store fields +0x50..+0x47f0 (6 string16 slots)
   in any of the three bodies. Conclusion: c_network_packet_logger derives
   from the generic widget container; slots 2-4 are inherited UI layout/
   broadcast, NOT packet logging. The 6-slot store at +0x50.. has NO writer
   traced this session (ctor zero-inits via 0x14095c9f8 idx
   0x12/0x12/0x12/0x12/0x71/0xc5; dtor via 0x14095c928; embedded destroy at
   stop 0x14023ea20+0x430). Logger ctor also runs base-init vtable stores
   0x140b93570 then 0x140babb70 then derived 0x140af9830 (0x14023e831-88f),
   header dword+0x18=4, word+0x1c=1, float+0x28=1.0f, then calls the message
   registry fn 0x140237a90(this) at 0x14023e961 (same registration routine
   Worker A decompiled -- embedded logger is the registry owner).
   Ocean tick buffers (embedded wave thread object):
     +0x8c float dt (written by wake 0x1402ba830, read by tick work call),
     +0x88 byte ready-flag (POLARITY: wake stores 0, tick CV-waits while==0,
       tick sets 1 after buffer copy -- inverted vs +0x28178 same polarity),
     +0x28168 src base ptr (copied FROM), +0x28170 dst buf ptr (0x73870 =
       472432 B; aligned_malloc unchecked store at tick 0x1402ba955),
     +0x28178 byte done-flag (tick sets 1; readers at work fn 0x1402bb964/
       0x1402bbd98 cmpb $0),
     +0x34270 wake arg ptr (r8 stored by wake), +0x34278 helper ctx ptr
     (ctor store 0x1402ba591, tick rbp load -- tick helpers
     0x1401acca0/acee0/acf80/ace40 take [ctx+0x1a0]),
     +0x34180 mutex, +0x341d8 CV (wake signal), +0x34228 CV (tick signals
       after copy), +0x280e0..+0x28160 FFT buffer ptrs freed by slot2. */

/* session73: full 112-case head-gate audit of process_incoming_session_events
   @0x140855e20 (see PROGRESS-F 2026-12-09 session73 for evidence).
   Gate = call singleton accessor 0x140296910; cmpb $0,0x32(rax) [+master
   pass]; cmpb $0,0xa2(r12) [sender peer at head 0x140855edd]. HEAD-GATED
   (both compares in contiguous case head): 0x1e,0x21,0x25,0x2a,0x2b,0x2c,
   0x31,0x32,0x3a,0x3b,0x3c,0x3d,0x3e,0x3f,0x40,0x48,reversed,0x49,0x4a,0x4b.
   Boundary conditional (singleton+0x08 only, NO sender check):
   0x19 purchase_islands_all, 0x1a purchase_island (sets singleton+0x09=1
   at 0x14085746b; +0x09 read only in 0x48 pack at 0x14085a36b as data).
   Ungated privileged-looking: 0x47 ban_steam_id, 0x18 teleport,
   0x1f update_time_of_day (host-state broadcast, no request field read),
   0x27 spawn_fish, spawn trio 0x22/0x23/0x24/0x26 (F-P1 sites).
   Thin-head helpers gate-free (no 0x32/0xa2 cmp): 0x140783f30 (0x15),
   0x140788d90 (0x16), 0x140788e00 (0x17), 0x140787540 (0x1b),
   0x140787fb0 (0x1c), 0x140789180 (0x1d), 0x140589390 (0x28),
   0x140783450 (0x46 begin_research). */

/* session75: mm_network_api admission rings (embedded api object; arg3 of
   process_incoming_session_events 0x140855e20). Ring header shape for all:
   {void *items+0, int32 cap+8, int32 head+0xc, int32 count+0x10}.
   ctor 0x14023e580 zeroed: mov %rbp(0),0x1c0(%rdi) @0x14023e727,
   mov %rbp,0x1f8(%rdi) @0x14023e75b; 0x2b8 items ptr zeroed by %rbp stores
   in ctor region (ring is zero-init; growers allocate on first push).
     +0x1c0 peer object ring (elem = peer ptr, 8B stride).
       peer fields: +0x80 u16 peer id, +0x140 qword steam_id,
       +0xa0 byte local flag, +0xa2/+0xa3 privilege, +0x108 subobj ptr.
     +0x1f8 pending-close u32 ring (elem = peer id, 4B stride).
       Writers (all inline push, min cap 0x20 via 0x1408e7fa0):
         ?kick 0x140240e80 @0x140240f70, ?ban 0x1402410a0 @0x140241194,
         0x47 case @0x140858cb0 (via reserve 0x1408da5e0),
         host-drain rejoin @0x140851f0e / @0x140852333,
         transport handler 0x14023f1c0 type1 @0x14023f373.
       NO reader found this session (see PROGRESS-F session75 finding 5).
     +0x2a0 admin u64 ring (immunity list; scanned @0x140240f18/0x14024113c).
     +0x2b8 ban steam-id u64 ring (elem = steam_id, 8B stride).
       Writers: ?ban @0x1402411dd, 0x47 case @0x140858ce3 (reserve
       0x1408b8fa0). Reader: host-drain case1 @0x1408521f2 (fail reason 6).
     +0x2d0 allow u64 ring (count +0x2e0; reader @0x140852183, reason 5).
   Sibling global ring (NOT api): singleton 0x140d00fa0 +0x18, elem 0x10
   {host@+0, remote@+8}; writer host-failed 0x14018c1b0 only; tick phase3
   drain 0x14018c8f3 -> mark_disconnected 0x14018afc0 @0x14018ca09. */

/* session76: transport envelope queue + peer-object factory.
   Envelope queue (popped by 0x140189280, drained loop in fixed_step
   0x14086a4c0 at 0x14086a5a5/0x14086a5d1): header at queue base
   {void *items+0, int32 cap+8, int32 head+0xc, int32 count+0x10,
   mutex +0x18}. Queue base = [[api+0x138]] + 0x98 in fixed_step
   (api+0x138 = transport/session-object ptr; +0x98 = queue offset).
   Elements: 0x30-byte heap records {uint32 type+0, uint16 peer_id+4,
   uint64 steam_id+8, ... type-specific payload}. Pop frees the stale
   *out record (payload ptr at +0x18 gated by dword+0x20, then the
   record itself) before overwriting *out.
   Handler 0x14023f1c0 dispatch on [env]+0 type:
     0 -> peer create (0x14023f930, edx=u16[env+4], r8=[env+8]).
     1 -> push u16[env+4] into api+0x1f8 (no reader; see findings).
     2 -> [peer+0x138]=[env+0x28] after api+0x190-ring scan by [peer+0x80].
     3 -> [peer+0x11c]+=[env+0x20], [peer+0x120]=[env+0x20],
          [api+0x14c]+=[env+0x20], peer+0xc0 ring append via 0x14023cc80.
   Peer object (0x1a8, ctor 0x14023f780 -> base 0x14023f880):
     +0x80 uint16 peer_id, +0x88 pw_msvc_string name (ptr; len dword+0x90),
     +0xa0 byte local/self flag, +0xa1/+0xa2/+0xa3 privilege bytes
     (remote-player 0xc0 variant only), +0xc0 out-ring {items,cap,head,count},
     +0x118 dword state (0 fresh / 2 self-host), +0x138 dword,
     +0x140 uint64 steam_id, +0x168 dword 0x101,
     +0x1a0 byte (self-peer marker, set by 0x14023f6b0).
   api+0x1f8 pending-close ring (session76: ZERO readers in lea/add/load
   forms; only ctor zero-init 0x14023e75b and stop-path free+clear
   0x14023eb97 (gated cmp dword[api+0x200]!=0 at 0x14023eb8e) touch it
   besides the six push sites -- see PROGRESS-F session76 finding 2). */

/* session77: transport envelope queue PRODUCERS + holder/creator chain.
   Closes session76 finding 6 (enqueuer unknown). Two DISTINCT host queues:
     Ring A (envelope queue, popped by 0x140189280 in fixed_step):
       header at [host+0x98] {items,cap,head,count}, mutex [host+0xb0],
       elem = 0x30 heap record {u32 type+0, u16 key/peer_id+4, u64 steam_id+8,
       payload ptr+0x18, u32 flag+0x20, u32 pending+0x28}.
       Producers (all alloc 0x30 via 0x14095ca68 + inline push grow
       0x1408e2260 min 0x20, div-index store, under +0xb0 mutex):
         type0: host intake 0x14018b460 byte0-new-session path
           (alloc at 0x14018b517, type store 0x14018b53b movl $0,(%r14),
            key=[entry] u16 at 0x14018b53e, steam_id at 0x14018b543,
            push at 0x14018b5c2) -- peer-join record for handler.
         type1: remove-by-key 0x14018b050 tail (alloc at 0x14018b362,
           type=1 store 0x14018b38e, key at 0x14018b394, push
           0x14018b41f) -- ONLY producer (image-wide alloc30+type1 scan);
           handler type1 pushes key into api+0x1f8 (no reader).
         type2: host intake data-complete path (alloc at 0x14018b6be,
           type=2 store 0x14018b6e7, key at 0x14018b6ee,
           data ptr/len at +0x18/+0x20, push 0x14018b789).
         type3: host tick 0x14018bbc0 per-entry maintenance (alloc at
           0x14018bf64, type=3 store 0x14018bf8b, key at 0x14018bf93,
           session_query pending u32 at +0x28, push 0x14018c027) --
           self-enqueued deferred close; next tick type3 case calls
           mark_disconnected 0x14018afc0 at 0x14018bcfe. Corroborates
           Worker A SYMBOLS-A:194.
         type4: host teardown 0x14018b930 (alloc at 0x14018ba81,
           type=4 store 0x14018baa7, edx arg at +0x10, push 0x14018bb2b);
           handler 0x14023f1c0 has NO type4 case (falls through to
           epilogue ret at 0x14023f2b4) -- type4 records are consumed
           and silently dropped by the handler after pop frees them.
       Consumer: fixed_step pop loop 0x140189280 (queue
       [[api+0x138]]+0x98) -> host_transport_event_handler 0x14023f1c0.
     Ring B (host cmd queue, popped by host tick 0x14018bbc0 via
     0x140189150): header at [host+0x100] {items,cap,head,count},
     mutex [host+0x118]. Sole producer found: creator 0x14018d8e0
     type0 cmd (alloc 0x20 at 0x14018d982, key 0 at +4, steam_id slot 0
     at +8, push 0x14018da24). tick state0 type0 -> counter++ state=1;
     state0 type1 -> dead. Do NOT merge rings A/B (different offsets,
     mutexes, pop helpers, element sizes 0x30 vs 0x20).
     Client mirror: packet ring at [client+0x268] (header mutex +0x18),
     sole producer deliver helper 0x14018a3f0 type1 packet (0x20);
     consumer drain 0x14023f040 -> handler 0x14023f3a0.
   Holder pattern (api+0x138 host / api+0x140 client): 0x10 holder
   {obj ptr+0, refcount dword+8}. Creators alloc obj (host 0x188 /
   client 0x358), wrap via 0x1408daea0/0x1408dace0, push holder into
   api rings +0x108/+0x120 and raw obj into api lists +0x88/+0xa0
   under api mutex +0xb8, return holder copy. Release paths
   (decl holder+8, at zero run dtor 0x14018e320/0x14018e1a0 + free
   obj/holder) at begin wrappers 0x14023ed56/0x14023ef90 and in
   teardown 0x1402400f9/0x14024014f. Queue access always derefs the
   holder: [[api+0x138]]+0x98 (host envelopes), *([api+0x140])+0x268
   (client packets). */

/* session78 CORRECTION to the session77 block above: the "Ring A"/"Ring B"
   split is ONE host queue read at two bases. Pop helper 0x140189150 adds
   +0x68 internally (lea 0x68(%rcx) at 0x140189165), so tick calls with
   rcx=lea host+0x98 resolve to header host+0x100 (mutex host+0x118) --
   the SAME queue creator 0x14018d8e0 (add $0x100 at 0x14018d9a9), stop
   enqueuer 0x14018ced0 (add $0x100 at 0x14018cf1c) and data enqueuer
   0x14018d680 (add $0x100 at 0x14018d708) write (0x20 cmds). Fixed_step
   pop 0x140189280 takes the header directly (mutex +0xb0 at 0x140189298,
   rcx=[[api+0x138]]+0x98) -- header host+0x98 (0x30 envelopes). Net:
   host+0x98 (0x30, mutex +0xb0, game-thread consumer 0x14023f1c0) and
   host+0x100 (0x20, mutex +0x118, api-thread consumer host tick) are two
   ADJACENT headers in one object, consumed on different threads; there
   is no second 0x20 queue. Client mirror: packet ring client+0x268
   (0x20 elements, mutex +0x280, drain consumer) and cmd queue
   client+0x2d0 (0x28 elements, mutex +0x2e8, client-tick consumer via
   0x140189020 base client+0x268 + internal +0x68). Supersedes session77
   finding 2's two-queue framing; session77 finding 1's five 0x30
   envelope producers (host+0x98) stand. */

/* session79: api send-flush path (closes session78's open enqueuer-caller item).
   Host flush network_session_host_send_flush @0x140240a70 (adopt Worker A name):
   per peer in api+0x190 ring. Remote ([peer+0xa0]==0): serialize peer out-queues
   (+0xd8 chan0, +0xf0 chan1; nonzero-count fields +0xe8/+0x100) via
   0x14023cc80 mode=1 into api+0x158 scratch stream, copy out, stats
   [peer+0x124]+=[api+0x148]+=len / [peer+0x128]=len, enqueue via
   mm_network_host_object_enqueue_data_cmd @0x14018d680 (holder api+0x138,
   key=(u16)[peer+0x80], chan byte r9b 0/1) -> host cmd queue host+0x100,
   then clear source queue (0x1408d3f20 + conditional free). Self/local
   ([peer+0xa0]!=0): pump both queues element-by-element (0x1408d2320) into
   self record [api+0x188]+0xc0 ring; no serialize/enqueue.
   Client mirror: network_session_client_send_flush @0x140240640 serializes
   SELF queues [api+0x188]+0xd8/+0xf0 the same way and enqueues via NEW
   mm_network_client_enqueue_data_cmd @0x14018d7c0 (0x28 type=1 cmd
   {ptr@+0x10,len@+0x18,chan byte@+0x20}, holder api+0x140 -> client+0x2d0,
   mutex +0x2e8; r8b=0 at 0x140240879, r8b=1 at 0x1402409ea).
   Keepalive network_session_keepalive_enqueue @0x140240510: 5s throttle vs
   [api+0x418], 0x28 type=3 cmd into client+0x2d0. Teardown
   network_session_teardown @0x14023ff80: [api+0x150] gate, cef64f branch
   (host-flush-only online; type5 disconnect + both flushes offline), drain,
   ring clears @0x140240056/06c. Host flag ritual: byte[host+0x90] ctor-zero
   (0x14018b844), GC 0->1 set (0x14018d1c1, sole writer), GC read+stop;
   byte[host+0x91] teardown-only set (0x14018bb6a under host+0x40 mutex,
   sole writer), GC read-gated removal (0x14018d36e). Client mirror:
   byte[client+0x260] ctor-zero (0x14018dea2), GC set (0x14018d2d9);
   byte[client+0x261] client teardown sets (0x14018a746 under client+0x210
   mutex, sole writer), GC read (0x14018d4f7). Corroborates Worker A
   SYMBOLS-A:62/63/82/101/176/177 + CONFLICTS A-vs-G rows (A names adopted). */

/* session80: outer collection + wire14 lifecycle (closes session79
   flush-stream note and session45/58 F-P15 sizing question).
   Outer collection network_message_outer_collection_serialize
   @0x14023cc80 (adopt Worker A name; CONFLICTS A-vs-G stands):
   queue {items+0, cap+8, head+0xc, count+0x10} of 8-byte object
   pointers; stream {buf+8, cursor+8 rel, remaining+0x10, mode+0x14
   (0=read,1=write)} -- flush builds a STACK COPY of the api+0x158
   scratch stream (zero-init at 0x140240c1e-c40: buf base from
   [api+0x158], len field -0x10(%rbp)=stream+8 minus dequeue offset,
   mode byte 1 at -0xc(%rbp); scratch itself untouched here).
   Read mode: count u32 (silent 0 if remaining<4), per item type u32
   (silent 0), (type-1)<=0x10 else ABORT remaining items (0x14023cdd1-d4);
   jump table 0x14023d2c8 decoded pefile: 1=ctor0x14023c770/0x58,
   2=0x10/subtype2/vt0x140b12468(empty), 3=0xd0/envelope(inline-push),
   4=0x10/subtype4/vt0x140b091f0(empty), 5=0x10/subtype5/vt0x140b8d430(empty),
   6=0x28/subtype6, 7=0x40/subtype7(word0x100@+0x38),
   8=0x30/subtype8 server_to_client_update vt0x140b0f860 slot0 0x14023c1e0,
   9=0x18/subtype9 set_network_tick, 10=0x28/subtype0xa,
   11=0x18/subtype0xb, 12=0x50/subtype0xc, 13=0x48/subtype0xd,
   14=0x118/subtype0xe request_spawn_vehicle ctor0x14023c460,
   15=0x18/subtype0xf request_mod_file, 16=0x40/subtype0x10
   mod_file_download, 17=0x10/subtype0x11 vt0x140b0d100(empty).
   ebp is zeroed once (0x14023cd85) and NEVER incremented in the body
   (415-line regscan): every rbp-zeroed inherited field stays 0
   regardless of item index. Case-3 inline push (0x14023cf41-7b) grows
   only on its own full-check then jmp 0x14023d293 (r15d--) skipping
   the shared 0x14023d255 full-check -- still correct (both paths grow
   iff count==cap before ++; no gap). Write-mode sender quirk:
   remaining<4 stamps remaining itself into obj+8 (0x14023ccf0/f6)
   instead of leaving the object's type -- desync-only, do not cite as
   a sender-spoof primitive without the dynamic harness.
   Wire14 ctor 0x14023c460 (subtype 0xe, vtable 0x140b608c0 slot0
   serialize 0x14023c5a0): identity block +0x10..0x90 (1.0 at
   +0x10/+0x38/+0x60/+0x88), str_b0 flex-init at +0xb0, str_c0 name
   len5@+0xc8 reserve+memcpy from 0x140b17290 (literal unread -- do
   not cite contents), tag field +0xc8=5, zeroes +0xd0..+0xf8 and
   +0x100/+0x104/+0x10c with GAP +0x108 unwritten (allocator garbage
   until serialize-exchange at 0x14023c6cd). Alloc 0x118 exact.
   Constructor has exactly 2 refs (outer case14 + builder 0x14023dbd0).
   Host staging ring game+0xce338 {items+0xce338, cap+0xce340,
   head+0xce344, count+0xce348} holds 8-byte POINTERS to full 0x118
   wire14 objects: push mov %rdi,(%rax,%rdx,8) at 0x140852a14 after
   remove_at 0x1408bb260 at 0x140852a24; drain pop mov (%rax,%rdx,8),%rdx
   at 0x14086abc5, subtype cmp 0x8(%rdx)==0xe at 0x14086abc9 else silent
   pop (BOTH paths pop via 0x1408d3fa0 at 0x14086abf4 -- non-0xe staged
   objects are freed with the same wrong size/no-cleanup, not retained).
   Apply network_host_apply_request_spawn_vehicle @0x140784e30:
   singleton+0x31 head gate (0x140784e9f/a4, jne skip loop2/entry),
   loop1 eligibility (singleton+0x31 skip, def+0x2ac==0x25 exempt),
   loop2 negative-qty mint (F-P16, unchanged); body has zero
   0x14089dc50 clears and zero req-field stores/frees.
   Free sized_delete_thunk @0x14095c65c -> 0x14015a780 -> 0x1409aa8a4
   (CRT): ring_queue_pop_front_free16 @0x1408d3fa0 passes edx=0x10 for
   the 0x118 req (wrong size; correct on ce320 0x10-class elems) with
   NO vtable dtor call and NO member cleanup (F-P15 sizing/layout now
   closed statically; leak consequence still needs the harness).
   Mirror for the fix: ce308 clear 0x14089d3a0 per-element cleanup.
   Corroborates Worker A SYMBOLS-A:58/227/251 (outer cases) by
   independent F body read; F-P15/F-P16 unchanged. */
/* session81: ce320 staging ring + outer wire 0xc/0xd + host-drain case1.
   Ring game+0xce320 {items+0xce320,cap+0xce328,head+0xce32c,count+0xce330}
   holds POINTERS to outer wire objects (0x50 type0xc / 0x48 type0xd):
   sole lea-displacement pusher is applier type11-peer block
   (lea 0xce320(%r12) at 0x14085f5d4, remove_at 0x1408bb260 at
   0x14085f5cc, grow 0x1408e2260, div-index store at 0x14085f61a);
   drainer network_queue_drain_ce320 @0x140868620 pops via
   ring_queue_pop_front_free16 (edx=0x10 CORRECT here -- elems are
   0x50/0x48-class, unlike ce338 wire14 0x118 where F-P15 applies;
   no blobs leaked by the pop itself as both callees swap blobs out).
   Wire 0xc c_network_message_server_to_client_set_vehicle_data
   (vt 0x140b73c50, serialize 0x14023c270): {vt+0, subtype+8=0xc,
   id int32+0x10, bool+0x48, bool+0x49, blob+0x18, blob+0x28,
   blob+0x38} alloc 0x50. Consumed host-side by
   network_outgoing_enqueue_vehicle_load_task @0x140549660 via
   ce320 subtype 0xc (blobs at +0x18->blob1 wrapper decompress,
   +0x28->blob2 core decompress; id at [obj+0x10] selects ring entry).
   Wire 0xd c_network_message_server_to_client_use_workbench
   (vt 0x140b8fd68, serialize 0x14023c390): {vt+0, subtype+8=0xd,
   peer u16+0x10, transform 0x18@[obj+0x18] (doubles), field
   int32+0x30, blob+0x38} alloc 0x48. Consumed host-side by
   network_outgoing_spatial_state_update @0x14077dc80 via ce320
   subtype 0xd (peer u16 selects peer ring entry; transform grid-
   mapped *0.001+0.5 round *1000/1000 to tile; blob decompressed
   swapped into ctx+0xeec8; field->[subobj] lookup).
   Host drain (network_host_peer_drain @0x140851de0) outer switch
   ([obj+8]-1)<=14 table 0x140852e74: 1=handshake @0x140851f16,
   2->0x1408528fa, 3->0x1408529c2 (stages game+0xce308),
   4/6-13->0x1408528b3 shared next-item tail, 5->0x140851ec5
   (push u16 id to api+0x1f8 ring), 14->0x140852a1f (stages
   game+0xce338), 15->0x140852a58 (global string-ring dump).
   Case1 fail codes via network_enqueue_fail_handshake
   0x14023d820: 0 compat-len, 1 compat-str, 2 version-str,
   3 peer-count, 4 offline id>1, 5 allowlist api+0x2d0,
   6 ban api+0x2b8, 7 DLC-mask, 8 duplicate-SteamID (+api+0x1f8 push).
   Workbench self-match stub workbench_peer_self_match_set_mode2
   @0x14077df40 (after ret 0x14077df3f, sole caller 0x140861100):
   cmp %r9w,0x338(%rdx) -> movl $2,0x4(%r8). */

/* session82: host-drain type2 (set_loaded) callee + type15 mod-dump + case1 blob.
   network_host_set_loaded_handler @0x140852eb0 (sole caller wire2 @0x140852903;
   12131 B per E; F walked 3099 insns targeted from entry -- the objdump_all.txt
   linear sweep desyncs over jump table 0x140852e74 so this entry has no line
   there; use targeted objdump from 0x140852eb0 instead):
     head: dword[peer+0x118]=2 @0x140852ef9; push peer ptr into api+0x1c0 ring
     {items+0x1c0,cap+0x1c8,head+0x1cc,count+0x1d0} grow 0x1408e2260 min 0x20,
     div-index store @0x140852f4b.
     presence: steam-id qword [peer+0x140] vs api+0x2a0 ring {items+0x2a0,
     cap+0x2a8,head+0x2ac,count+0x2b0} -> byte[peer+0xa2]=1 @0x140852f98;
     vs api+0x318 ring {items+0x318,cap+0x320,head+0x324,count+0x328} ->
     byte[peer+0xa3]=1 @0x140853028. (Second loop tests SAME ring twice in
     binary -- rbx reloads +0x2a0 then +0x318 with same count regs reused;
     verified two distinct rings, not a copy-paste artifact.)
     record: 0x1405f2950(rcx=ctx+0x120c0, rdx=lea ctx+0xce5d0, r8=api,
     r9w=[peer+0x80], stack20=&ctx-ce580-copy, stack28=[peer+0x140]) ->
     [peer+0x98] @0x140853076; name string [peer+0x88] copied into [rec+0x4c8]
     via 0x14017ca10/0x1409a1120 @0x140853091/a9; [rec+0x70/+0x78/+0x80] ->
     peer+0x18/+0x20/+0x28 AND peer+0x40/+0x48/+0x50 @0x1408530bb-f4.
     event: 0x1406944f0(rcx=lea ctx+0xce600, rdx=peername, r8w=[peer+0x80],
     r9b=([peer+0x80]!=[api+0x338])) @0x140853117.
     tick: alloc 0x18 subtype 9 vt 0x140b7df70 @0x140853145, +0x10=[api+0x33c]-1
     @0x14085312a/15a, +0x14=[ctx+0xccf7c], push peer+0xd8.
     broadcast: 0x14023da30(peer+0xd8, edx=[api+0x33c]-1?, r8d=[ctx+0xccf7c])
     alloc 0x30 subtype 8 vt 0x140b0f860 fields +0x10/+0x14 @0x14023da86/8a;
     0x14022d250 type62 @0x1408531e5; then type-10 connected_players.
     tail gated [peer+0xa0]==0 (cmpb @0x140853577/94a/f0a/f9e/41de/4f87):
     local peer (+0xa0!=0) SKIPS island-position/notify block entirely.
     chat: keys %u @0x140b915f8, fish_uid @0x140b995a0, authorize-suffix
     @0x140b16a38, "[Server]" @0x140b19360; live block reuses chat send
     0x14022b6e0 @0x1408559d5 gated cmpb 0xa2(rsi) @0x14085580d.
   Type15 case block @0x140852a58 (INSIDE host drain 0x140851de0, label kind
   only -- Worker K SYMBOLS-K:92 REJECTED as function, lines 163/221/328
   label corrections stand; F does not re-file as function):
     mount ring global {items 0x140cfed30, cap 0x140cfed38, head 0x140cfed3c,
     count 0x140cfed40} (TLS-guarded static init @0x140852a70-aab);
     per mount: collect 0x1401f04a0(lea rdi+8,root, out ring) ret-count gate
     @0x140852c03 (jbe skip-mount @0x140852da2); per file: path build
     0x1408dcc90 + prefix-strip 0x14017bc40(r9=-1 @0x140852c4e) + copy
     0x14017c4b0; ext gate 0x140212050 @0x140852ca1 (al==0 -> skip
     @0x140852d65); read 0x1401f1900 flag=1 @0x140852cc3 (al==0 or len==0 ->
     skip @0x140852d46); compress 0x14021ce40 @0x140852ce4; mount-idx "%u"
     string 0x140b915f8 via 0x14017c450; enqueue
     network_enqueue_mod_file_download_message @0x140852d0f (peer+0xf0,
     idx, relpath, blob-desc). After last mount: alloc 0x10 subtype 0x11
     vt 0x140b0d100 @0x140852dd7/de6 push peer+0xf0 @0x140852e3c, jmp shared
     exit 0x14085289a. ZERO +0x32/+0xa2 compares in block (only lea 0xa0(%rbp)
     frame slots) -- request payload ignored, any peer triggers full dump
     (Worker A P48/P49 family; F corroborates from own walk).
   Case1 blob setup @0x140852368-0x1408526ae (pre-success-build):
     stack ctx {buf@+0x40,len@+0x48,cap/flag bytes +0x50/+0x58, mode dword
     +0x60=r12d compat, byte +0x64=1}; scratch alloc 0xf00000 halving-retry
     (shr @0x1408523be, floor 0x100000 @0x1408523b6, grow-helper 0x1409b6adc
     align 0x10 @0x1408523a1/e9); wrapper alloc 0x18 {lea ctx->+0, buf->+8,
     len->+0x10, modebyte->+0x14} @0x140852408-42c, sized-delete old via
     0x14095c65c(0x18) @0x14085243e when present.
     Applies: named-field roots via singleton 0x140296940()+0x48 ->
     0x1408fded0 @0x140852479 (r9="" @0x140ae18ee empty -- pefile-verified
     empty literal this session, do not cite a key name) and
     0x1408fe110 @0x1408524a2 (same empty r9); int32 exchange vs singleton
     +0x104 (cmp je @0x1408524be / exchange 0x1408f36c0 @0x1408524e5 /
     in-stream @0x140852502-08); byte exchange vs singleton +0x108
     (cmp @0x140852544, sete @0x14085257d, exchange 0x140192ce0
     @0x14085256b); finalize 0x1401f6ed0 @0x1408525ec into frame desc;
     mount-count bool -> frame+0x128 @0x140852662 (seta on count!=0);
     compat mask build: r12b bit1 (cmovne @0x140852680 when globals a8!=0
     && a9!=0), bit2 or when aa!=0 && ab!=0 @0x140852696, bit4 or when
     ac!=0 && ad!=0 @0x1408526ab -> ebx (success-build mask at +0x20,
     session81). All exchanges are singleton-config fields (no key strings
     in blob path -- keys live in the serializer descriptors, not here).
   ce308 staging ring {items+0xce308,cap+0xce310,head+0xce314,count+0xce318}:
   sole producer host-drain type3 staged push; sole consumer fixed_step loop
   @0x14086ab40-79 (div-index elem load @0x14086ab5d, call c2s applier
   0x140855e20 @0x14086ab6a) then clear 0x14089d3a0 @0x14086ab82 (correct
   per-element cleanup -- F-P15 mirror), immediately before ce320 drain
   0x140868620 @0x14086ab9a. NOTE correction to session81 wording: ce308
   elems go to 0x140855e20, ce320 elems go to 0x140868620; do not merge. */

/* session83: peer record get-or-create + lookups (closes session82 fresh angles).
   network_peer_record_get_or_create @0x1405f2950 (sole caller set_loaded
   handler @0x140853071; entry after int3 pad, ret 0x1405f2d75, 211 insns
   targeted):
     args (MSVC): rcx=scene+0x120c0, rdx=scene+0xce5d0 (deferred ring owner),
     r8=api, r9w=peer_id u16, stack20=&16B copy {ctx+0xce580,qword+0xce590}
     (=[rbp+0x77]), stack28=steamid qword (=[rbp+0x7f]).
     (1) div-scan api+0x1c0 ring {items+0x1c0,cap+0x1c8,head+0x1cc,count+0x1d0}
     for [elem+0x80]==peer_id -> peer rdi (miss -> rdi=0).
     (2) reuse scan scene+0x6380 ring {items+0x6380,cap+0x6388,head+0x638c,
     count+0x6390}: [elem+8]==1 && key match ([elem+0x128]==steamid when
     global cef64e!=0 else ==0) -> existing rec rbx; miss -> spawn_character
     0x1405464e0(scene+0x6378,&local-transform,a3=0,r9d=0,stack20=2,stack28=0)
     + init 0x140266a40(rec+0x240) + [rec+0x430]=steamid.
     (3) [rec+0x42c]=peer_id (u16).
     (4) cef64e!=0 branch: zero rec+0x438..+0x4c4 transform/string block;
     teardown 0x140545070(scene+0x64d0, [rec+0x90]-owner) chain-guarded;
     if [[rec+0x90]+0x288]==1: [obj+0x23a8]=peer_id, install
     0x1404d75b0(obj,scene+0x1320,scene+0x17c8), if id!=0xffff enqueue
     0x14020fff0(ce5d0,0x100,0x100,0,cell=obj+0x278); then [rec+0x128]=0,
     [obj+0x288]=0 if present.
     (5) self: if peer_id==[api+0x338]: [scene+0xbb9f8]=rec,
     [[api+0x1f0]+0x98]=rec, byte[rec+0x4d8]=1.
     (6) [peer+0x98]=rec; name str16 peer+0x88(len+0x90) -> rec+0x4c8;
     if byte[peer+0xa1]!=0: dword[rec+0x4e8]=0. Returns rec.
     Local transform: [0x140bb5630]={1.0,0,1.6,0}, [0x140bb60c0]={0,1.0,0.3,1.0},
     16B copy from stack20 copyptr, tail double 1.0 @0x140bb4640.
     Zero 0x32/0xa2/0xa3 compares (host builder).
   Lookups (same file, immediately following):
     0x1405f2d80 host-ring (+0x1c0) by-id -> [elem+0x98] (1 caller 0x1408595ef).
     0x1405f2dd0 client-ring (+0x1d8) by-id -> [elem+0x98] (3 callers in
     applier cluster). 0x1405f2e20 current-char deref (worker-D name kept).
     0x1405f2e50 scene current record = [scene+0xbb9f8] (1 caller 0x1406bef36).
   Peer-record offsets used here: +0x80 peer_id u16, +0x88 name str16 ptr,
   +0x90 name len, +0x98 record ptr, +0xa1 init flag byte, +0xa2/+0xa3
   privilege bytes (NOT read/written in 0x1405f2950); record: +0x128 reuse key
   (steamid/0), +0x240 init block, +0x288 obj flag (on [[rec+0x90]]),
   +0x42c peer_id, +0x430 steamid, +0x438..+0x4c4 zero block, +0x4c8 name
   str16, +0x4d8 self byte, +0x4e8 clear-on-init dword. */

/* session84: snapshot/motion-state event layouts + history ring helpers
   (closes session74 finding-2 detail; wire identities by TD, NOT csv ordinal).
   Wire 0x2f sync case @0x14086315f (dispatcher 0x14085f6a0):
     event obj: +0x10 vehicle id (int32), +0x18 blob {ptr,len} (via 0x14054a300).
     This-record match uses [rec+0x2438] (primary), [rec+0x243c] (alt),
     [rec+0x258] holder {+0x468,+0x46c,+0x450,+0x454} member words; flags at
     rbp-0x60 (mirror-valid), -0x5d/+0x2438-match, -0x5e/+0x450-match,
     -0x5f/+0x468-match. Mirrors via [game+0x16a50] vtable slot0 may replace esi.
   Wire 0x82 set_dynamic_motion_state (vt 0x140b70810, serialize 0x140224c50,
   alloc 0x40): +0x10 id int32, +0x14 seq int32, +0x18 transform 24B,
   +0x30 block 16B, +0x38 dword (0 float 1.0 pre-stored), +0x3c = 0x3f800000.
   Wire 0x83 set_dynamic_motion_state_grounded_vehicle (vt 0x140b87118,
   serialize 0x140224d40, alloc 0x58): same prefix + +0x40/+0x44 int32s,
   +0x48 double, +0x50 dword (12B tail guarded as a whole).
   History ring element (0xA0, stride from 0x1408d0d80 lea/shl $5):
     {seq+0, q24@+8 (from temp+0xd8), copy12@+0x90 (0x83 tail / 0 for 0x82),
      saved_ints +0x88/+0x8c (0x83 +0x40/+0x44; 0x82 = edi default),
      copy24@+0x60 (from event transform via 0x140175e60 into +0x60 getter)}.
   Ring helpers: 0x1408af410 ring_queue_is_empty (count+0x10==0);
   0x1408d0d80 ring_queue_last_element_addr ((head+count-1)%cap * 0xA0);
   0x1408d0cc0 ring_queue_push_back_init_a0 (grow x2 min 0x20, 1.0 doubles
   at +8/+0x30/+0x58/+0x80). Lookup 0x140547050 binary-searches ring
   {items+8,cap+0x10,head+0x14,count+0x18} on key [elem+0x98]. */

/* session85: 0x2f BranchA/B callees + lookup ring + dispatcher exits.
   Binary-search lookup 0x140547050 ring (owner): {items+8, cap+0x10,
   head+0x14, count+0x18}; probe key [elem+0x98]. r8b ignored.
   Character apply bodies (rec = peer record rbx):
     rec+0x68/+0x78 vec3 store (BranchB finite-gated copy / sibling-add
     unconditional add), rec+0x478 ctx ptr, rec+0x480/+0x488/+0x490/
     +0x498/+0x4a0 accumulator slots, rec+0x41c blend float,
     rec+0x448/+0x450/+0x458 anim-id triple (deref or 0), rec+0xe70
     skeleton subobj (rest stride 0x188, count +0x10, tracks +0x28/+0x30),
     rec+0x20e8 peer-ring base, +0x20f0 cap, +0x20f4 head, +0x20f8 count,
     rec+0x2448 skip-byte (nonzero -> skip peer tail).
   BranchB transform24: {double x,y,z} 24B at r8 (finite-gated).
   BranchA transform136: 16 doubles + tail at r8 (16-double finite gate
   0x1401e7d70; +0x60/+0x70 sub-vec3 funneled to BranchB).
   Helpers: 0x1401e7ce0 vec3 finite (3 doubles + isnan), 0x1401e7d70
   mat/16-double finite (4x4), 0x1401a6b20 copy-push (alloc 0x90),
   0x1401a6e10 sibling copy-push variant, 0x1401a6c40/0x1401a6f30
   add-push (alloc 0x28, adds vec3 into slot+0x78/+0x80/+0x88).
   Dispatcher exits: 0x14085f978 advance, 0x14085f96c case-exit,
   0x14085f974 tail-restore, 0x14086824e null-drop, 0x140868257 loop-end. */

/* session86: game+0x18438 object ring {counter+0x00, items+0x08, cap+0x10,
   head+0x14, count+0x18} + second ring {items+0x20, cap+0x28, head+0x2c,
   count+0x30} sharing owner+0x00. Elements are 0x5e8 character/creature
   objects (ctors 0x140536a80 id-stamping / 0x140536fc0 zero-id): key
   [elem+0x98] int32, type/category [elem+0x08] ([elem+0x00]=state word,
   [elem+0x90]=subobj ptr). Spawners (0x140546360/0x140546680/0x1405464e0/
   0x1405467c0) incl counter then tail-append with NO sort (sortedness =
   counter monotonicity). Get-or-create 0x140547320 tail-appends a zero-id
   elem then bubble-sorts the whole ring ascending by +0x98. Removal
   0x140547880 + helper 0x1408ba040 shift-remove (order-preserving, no
   renumber). Serializer 0x140537690 exchanges +0x98 post-create (read-mode
   store at 0x1405377ba) -- the only traced +0x98 rewrite besides ctors;
   sortedness after deserialize is NOT re-established by tail-append paths. */

/* session87: network_event_ring_dispatcher @0x14085f6a0 loop invariants.
   Anchors at loop entry (0x14085f7ad): r14=arg4(r9) saved [rbp-0x78],
   r15=arg3(r8) saved [rbp-0x70], rbx=arg2(rdx) saved [rbp-0x80],
   r13=arg1(rcx)/game saved [rbp-0x28] (restored only at 0x14085f968).
   Loop head (0x14085f7ad-0x14085f80f) writes r12 only (pop 0x1408af670).
   Exit restores: advance 0x14085f978 (none, jumps), case-exit 0x14085f96c
   (r15+r14 then rbx @0x14085f974), tail 0x14085f974 (rbx), null-drop
   0x14086824e (r15, jmp tail: rbx restored, r14 NOT restored).
   Null-drop predecessors: 0x82/0x83 @0x140864fbb (r14 written @0x140864fc1),
   0x95 @0x140865a53 (r14 written @0x140865a59), 0xac @0x140865ebf/ee0
   (no r14 write -- leaves stale r14 for the next event).
   12 r14-input cases (read r14 before write, linear walk): 0x06,0x2c,0x35,
   0x43,0x46,0x49,0x4f,0x5c,0x6f,0xb6,0xb7,0xbb. rbx/r15 input-reads are
   restored on every exit path and are safe by construction. */

/* session88: game_object_register_spatial_node @0x140545bf0(owner,obj).
   Owner layout used: +0x00 id counter, +0x08/+0x10/+0x14/+0x18 ring1
   (id98 binary-search, session85/86), +0x20/+0x28/+0x2c/+0x30 ring2
   (id98 linear-scan, session86), +0x38/+0x40/+0x44/+0x48 ring3
   (spatial member ring appended by this fn only -- no id search traced),
   +0x50 spatial index object (passed as rcx to 0x1408ba970; its +0x98
   lea'd as key arg, +0xa4/+0xa8 float scale/clamp fields).
   Obj layout used: +0x70/+0x78/+0x80 transform translation doubles
   (box = pos +/- 10.0), +0xa8 spatial handle (rax return of
   0x1408ba970/0x1408e70f0 stored at 0x140545ccf). Node = 8B {obj*}.
   Remove path 0x140547880 does NOT call this fn or unlink ring3;
   teardown of ring3/spatial node on remove was not traced (freed via
   [elem+0x90] teardown 0x140535940 path instead -- do not cite ring3
   as cleaned unless verified). */

/* session89: ring3/spatial cleanup on remove -- OWNER + SPATIAL HANDLE MODEL.
   Owner (game+0x18438 / scene+0x6378): +0x38/+0x40/+0x44/+0x48 ring3
   (ptr ring of spawned objs, appended by register 0x140545bf0),
   +0x50 spatial root/index object (0x98-byte nodes, octree).
   Register 0x140545bf0: ring3 append + 8B node {obj*} alloc
   (0x14095ca68 retry allocator) + spatial_register_box 0x1408ba970
   (packs center/bounds, tail spatial_insert 0x1408e70f0) ->
   [obj+0xa8] = rax (insert leftover, NOT a stable handle -- see
   SYMBOLS-F 0x1408e70f0 note; stable identity is node ptr).
   Unregister 0x140545cf0(owner,obj): linear scan ring3 for obj;
   miss = no-op ret; hit: if [obj+0xa8]!=0 spatial_remove_handle
   0x1408bac60(handle) then [obj+0xa8]=0, shift-remove ring3 elem.
   spatial_remove_handle(handle_entry): leaf=[entry+0x30]; scan
   leaf items ring {+0x78/+0x80/+0x84/+0x88} for entry ptr; free
   [entry+0x38] node (edx=8) + entry (edx=0x40); shift-remove;
   rebuild leaf (0x1408e73a0), prune empty parents upward
   (free leaf edx=0x98, rebuild parent via 0x1408f0920).
   2nd caller 0x140735ded: reposition (remove old, fresh node +
   register). Remove_by_id98 0x140547880 calls unregister ONLY
   when [elem+0x00]!=4 (@0x1405478f3 jne 0x140547a91); ==4 path
   skips it (ring3/spatial entry persists -- see PROGRESS-F
   session89 finding 3 caveat; do not cite as proven leak).
   Teardown 0x140535940([elem+0x90] subobj chain) has ZERO ring3/
   spatial refs -- spatial cleanup is unregister-only. */

/* session90: ring2 lifecycle completion.
   0x140545e00 bulk-invalidate(owner): for each ring2 elem, for subfields
   [elem+0x90]+{0x18,0x00,0x08,0x10} (skips nulls): sub+0x1f0=0, sub+0x1f8=-1.
   Sole caller 0x140749185 rcx=scene+0x6378. Consumer: scene_objects_holder_tick
   @0x140535d40 slot loop sets +0x1f0=1/+0x1f8=hit per tick (vtable+0x130 getter,
   ring arg6+0x60, test 0x140491090). Clear-then-set cycle per tick.
   0x140546400 ring2-append(owner,obj,...): forwards to 0x14053a0a0 (builds
   [obj+0x90] 0x38 wrapper, switch [obj+0x08] 1/0x3a/0x39/0x3e), tail-appends
   ring2 {+0x20/+0x28/+0x2c/+0x30}, stamps [obj+0x00]=4. NO register (0x140545bf0),
   NO +0x98 write -- explains session89 [elem+0x00]==4 unregister skip:
   ring2-created elems are born state-4 and (as traced) never ring3-registered.
   0x140546910 deserialize pseudo_data into ring1: mode0 read path walks holder
   rb-tree ([holder+0x30] 0x60 nodes keyed by strings @0x140b91c40/50 @0x140b91c08),
   allocs 0x5e8 + zero-id ctor 0x140536fc0 + serializer 0x140537690, tail-appends
   ring1 {+8/+0x10/+0x14/+0x18}, loops via 0x1408daa40. NO re-sort. Write path
   appends tree nodes + serializes ring1 elems (skip [obj+0x4]!=0 / type 0x3d).
   2 callers 0x140927edb/927fa0 (+ tail-jmp 0x140928043). */

/* session91 (Worker F): pseudo_data stream-source chain + ring2 apply callees.
   0x140927400 keyed "scene"@0x140ba4a44 (4 callers: 0x1405eb2b0 factory
   working/scene.xml probe, 0x1405f4d5c/dc2, 0x140777a5d)
   -> 0x1405eba00 (gate [scene+0x8]==4)
   -> 0x140927c00 "vehicles"@0x140b92498 (scene+0x10 -> 0x1405571f0)
   -> 0x140927e30 "dynamics"@0x140ba4d38 (scene+0x6378 -> 0x140546910)
   -> 0x140546910 pseudo_data@0x140b91c50 / object@0x140b91c40 read loop.
   Stream ctx: {mode+0x20 (0=named-field XML, 1=binary stream), root ptr +0x18,
   byte +0x24 (0=read existing tree, !=0=create), stream {cursor +0x8,
   remaining +0x10, modeflag +0x14} via [ctx+0x10] when mode==1}.
   Load entry: 0x1405eb350 <- 0x140741e2b (scene_load_thread_task, disk
   working/scene.xml probe). Mode-1 binary twin: 0x1409164c0 (same append,
   byte[ctx+0x24]!=0 creates empty-name nodes; read consumes [ctx+0x30] tree).
   Ring2 apply callees: 0x140544870 (vehicle, ring scan [entry+0x147c]==key,
   [entry+0x718] matrix) + 0x140544ca0 (character, subobj +0x18/+0x478/+0x230
   chains); each 2 callers (ring2-apply 0x1405460bf/0x14054613e + dispatcher
   0x14085c033/0x14085c077). Dispatcher 0x140544ca0 gate is binary-search
   0x140547050 hit -- sortedness-dependent (sessions85/86). */

/* session92 (Worker F): ce350/ce368 chat+voice send rings + dispatch code21.
   game+0xce350 ring {items+0x00,cap+0x08,head+0x0c,count+0x10} stride 0x20:
   elem {+0x00 stripped typed text str16, +0x10 sender-name str16 copy}.
   Written ONLY by dispatch code21 @0x140850cf0 (strip 0x20 chars, name from
   [game+0xce560]/[game+0xce568]); drained by game_state_tick_update
   @0x140869148 which forwards elem+0x00 ONLY via 0x140237000 (subtype2 chat,
   vt 0x140b7c3a0, serializer string16 at +0x10) and frees elem+0x10 unread
   in clear 0x14089d2f0. game+0xce368 ring stride 0x28:
   elem {+0x00 blob desc, +0x10 zeroed, +0x20 u32}; drained @0x1408691f0 to
   subtype3 voice (vt 0x140b61de8) with +0x20 forwarded verbatim. */

/* session93 (Worker F): ce350 producer defect + ce368 voice producer.
   Correction to session92 block above (supersedes its producer half):
   code21 record elem+0x00 is filled from rsi = RAW unfiltered buffer
   (rbp-0x51 str16, memcpy @0x140850f49), NOT from the stripped temp
   (rbp-0x41 str16, buffer r15 freed unused @0x140850dfd). elem+0x08 =
   unfiltered len r13d. Consumer forwards elem+0x00 (session92 correct
   vs Worker A 16:12), so spaces survive on the wire as traced; the
   strip loop output is discarded. Name str16 elem+0x10 from
   [game+0xce560]/[game+0xce568] (ctor init "Player"@0x140bb2088;
   slot2 builder @0x14084b379 rewrites from SteamUser slot0 shape).
   Voice: producer inside game slot6 0x14084d380 @0x14084d929-db92;
   globals g_voice_buf@0x140d06770 / g_voice_len@0x140d06778
   (TLS-guarded, guard 0x140cff574, atexit 0x140a961a0); slot+0x48
   out-len, >0x100 gate, slot+0x50 send chatter, slot+0x60 -> elem+0x20;
   elem+0x00 blob copy from globals, +0x20 verbatim. Voice serializer
   0x140231a00: blob+0x10 then int32+0x20 silent-skip if remaining<4. */

/* session94 (Worker F): slot6 tail 0x14084dbd6-df19 + emote setter.
   Emote gate (all must hold to call setter dl=1 @0x14084dc83):
   byte[sim+0x1afa]!=0; p=[[sim+0x38]+0xbb9f8] nonnull && dword[p+0]==4;
   rax=[p+0x90] deref nonnull; [rax+0x458]==0; float[rax+0x60c]==0.0f
   (ucomiss jp also exits); byte[rax+0x709]!=0; bytes[rax+0x261]==0 &&
   [rax+0x260]==0; !(byte[rax+0x23b0]&0x40); edx=[rax+0x28c]<=7 &&
   (0xad>>edx)&1; byte[[sim+0x2ad8]+0x1c]==0. Else-exit @0x14084dc8d calls
   setter dl=0 when byte[[sim+0x2ad8]+0x1c]!=0.
   Emote setter 0x140259450(player, dl): dl!=0 -> byte+0x1c=1, stack
   dword 0x64000000, call 0x1401e6d50(player+0xa8,&stack), target 1.0f;
   dl==0 -> stack dword 0, same call, target 0.0. Fade: if |target-
   [+0x208]|>0.1f [+0x210]=0; [+0x218]=[+0x20c]; [+0x208]=target;
   [+0x21c]=target-[old +0x20c]. dl!=0 tail: [+0x230]=-1,[+0x22c]=0,
   [+0x228]=0. Consts pefile: 0x140bb434c=1.0f, 0x140bb3f50=0.1f,
   0x140bb6310 abs-mask.
   Wire send (only in dl=0 exit path @0x14084dcbc-dcf3): if
   byte[[sim+0x2ad8]+0x22c]!=0 alloc 0x18, subtype qword 0x2d (=45) @+8,
   vtable 0x140b07558 (TD c_client_to_server_request_play_emote_index,
   slot0 0x14021de90 shared dword codec -- J SYMBOLS-J:295), dword+0x10=
   [obj+0x230], enqueue to [r14+0x5c0]. NOTE: seg1 registry seq63 is
   ALSO play_emote_index (registry_names.csv) -- wire value 0x2d vs
   seq 63 discrepancy is the standing seg1 note (23:27 finding 8);
   factory imm 0x2d here is authoritative for this producer.
   Post-send float block @0x14084dcff-dd71 mirrors setter fade with
   target 0.0. Rest of tail dd71-df19 NOT semantically claimed
   (field-write shapes in session94_out only). */

/* session95 (Worker F): play_emote_index full wire path (c2s 0x2d -> s2c 0x5f).
   C2S obj (0x18B): +0x00 vt 0x140b07558 (TD c_client_to_server_request_play_
   emote_index @0x140cd48f0, COL 0x140bd90e0, slot0 0x14021de90), +0x08 subtype
   qword 0x2d, +0x10 int32 emote index (serializer dword codec, silent skip
   if remaining<4 -- J SYMBOLS-J:295 shared body).
   S2C obj (0x18B): +0x00 vt 0x140b6a450 (TD c_server_to_client_event_play_
   emote_index @0x140cdf660, COL 0x140beb5b0, slot0 0x14021f310 shared with
   player-disconnected vt 0x140b691b0), +0x08 subtype qword 0x5f (=95),
   +0x10 u16 sender peer id, +0x14 int32 emote index verbatim.
   Host case 0x2d @0x140858b8a: per-recipient maker 0x14022df80, index
   [node+0x10] forwarded RAW, sender id from envelope [env+0x10]; no gate.
   Client case 0x5f @0x14086186c: -> 0x14077e3d0(world=[game+0xce190]+0x38
   ignored, api=r15 arg3, peer=u16[obj+0x10], index=[obj+0x14]):
   ring api+0x1d8 scan [entry+0x80]==peer; chain [entry+0x98]->[+0x90]->
   deref->+0x290 subobj; JT 0x14077e4c0 idx=index (0:+0x20,1:+0x38,2:+0x40,
   3:+0x50,4:+0x30,5:+0x58,6:+0x48,7:+0x18,8:+0x60, >8:+0x20 default) ->
   0x14029e0c0(sub, field): [sub+0x1c8]=field, word[field+0x18]=0,
   lane-compare vs [sub+0x100/108/110/118] (+[0x1b8/1c0]=[0x70] on miss).
   Subobj fade 0x1401e6d50(sub, uint8_t bytes[4]): 4 blocks targets
   +0x18/+0x40/+0x68/+0x90 with {cur,prev,delta} at +0/+2/+0xe.. (16-bit);
   |arg-target|>0.1f zeroes timer +0x1c/+0x44/+0x6c/+0x94.
   Picker: character-editor slot20 0x140833700 case7 (input 7):
   rand 0x1409b379c %7, 3->7 remap, alloc 0x11 subtype 0x2d. */

/* session95 CORRECTION to block above: picker alloc is 0x18B (lea 0x11(%rax)
   with rax=7 @0x140833779 -> 24), not 0x11B. Fade byte order: arg bytes
   {b0,b1,b2,b3} -> targets +0x18/+0x40/+0x68/+0x90; setter dword 0x64000000
   drives ONLY +0x90 to 100. */

/* session96 (Worker F): s2c voice_message receiver (dispatcher subtype 2).
   Wire obj 0x50B (vt 0x140b51ac0 slot0 0x14021e380, TD c_server_to_client_
   event_voice_message): +0x00 vt, +0x08 subtype qword 2, +0x10 blob
   {ptr,len@+0x18} compressed voice (0x140188f40), +0x20 second struct/blob
   (0x1401889c0; maker zero-inits +0x20..+0x2f), +0x30 int32 sample rate,
   +0x34 u16 sender peer id (zero-extended), +0x38 float (dist/gain),
   +0x3c double +0x44 int32 coord-ish pair, +0x48 float, +0x4c bool byte.
   Serializer: all fields silent-skip on short remaining (F-P2 family).
   Receiver case @0x14085fd05: DecompressVoice(slot+0x58) into stack blob
   {-0x10} realloc'd to 0x5000 by 0x14017b360; out-len slot {-0x40} is
   seeded from edi (loop index) and never stored-to in case (reads at
   fd63/fe6d/fe9c/ffef/600c0) -- retry realloc edx=[-0x40] is therefore
   the index value, and with the equal-size early-out @0x14017b372 the
   ret-4 retry loop @0x14085fd63/fdb3 never grows (F-P25).
   Success upload: 0x1401aa090(peer_field, &blob, len=[-0x40], rate=[obj+0x30]). */

/* session97 (Worker F): 0x1401e74e0 value-noise -- voice-receiver use walked.
   Signature: float f(const int32_t* desc /*[scaleX,scaleY]*/, float x, float y,
   int32_t unused /*r9d: spilled @entry, never read*/).
   int32 desc[2] at [rcx+0]/[rcx+4] = lattice scales; call sites:
   terrain fill {32,32}/{16,16}/{4,4}, render {8,8}, 0x14077353e {0x80,0x80},
   voice receiver {4,4} @rbp+0xe8 (x=float(sample_idx), y=1.0f).
   Callees: 0x1409d97d8 floorf (D SYMBOLS-D:145), 0x1409dac20 sinf-shape (8x),
   0x1409d9b34 fmodf (8x, divisor xmm1=1.0f -- fract(), NOT smoothstep).
   Hash dots: (78.233@0x140bb4c00, 12.9898@0x140bb4b08),
   (137.315@0x140bb4c48, 7.693@0x140bb4a58); *43758.546875@0x140bb4da4 -> fract.
   Falloff: (6.0@0x140bb49c0*u-15.0@0x140bb4b24+10.0@0x140bb4ad4) shape.
   Voice gate: comiss xmm7(=const 0.1f? xmm7 loaded @0x14085fee7 from xmm13
   chain -- value not pinned this session, call-shape only) vs xmm0 @0x14085ffd1;
   jbe skip crackle divide @0x14085ffd6-ffe8 (sample /3 via magic 0x2aaaaaab).
   Name dispute CONFLICTS.md:90 D math_value_noise_eval vs E value_noise_2d --
   F line uses voice_receiver_use suffix, does not settle the dispute. */
/* session97 CORRECTION to block above: voice gate threshold xmm7 is
   (1.0f - gain_field)*10.0f @0x14085fee7-ff0 (gain = s2c obj+0x48 -> [holder+0x68]
   verbatim @0x14085fe01), not a pinned constant; comiss @0x14085ffd1, jbe skip
   divide iff noise <= threshold. 0x1409d9b34 is fmodf (fract), not smoothstep. */

/* session98 (Worker F): s2c voice spatial-DSP + crackle warp divisor (dispatcher subtype 2).
   Head consts (.pdata owner 0x14085f6a0-0x1408685cc; pefile this session):
   xmm13=1.0f @0x14085f778 [0x140bb434c], xmm14=500.0f @0x14085f781 [0x140bb4cb8],
   xmm15=0.0f xorps @0x14085f78a, xmm9=2.0f @0x14085f78e [0x140bb4698],
   xmm12=1000.0f @0x14085f797 [0x140bb4ce4]; save @0x14085f708 / restore @0x140868299.
   Distance gain (only when holder byte+0x64==1, @0x14085feb2 gate;
   holder+0x64 = s2c [obj+0x4c] byte stored verbatim @0x14085fdf5-fe):
     gain_dist = (clamp(([obj+0x38]-15.0f)/500.0f, 0.0f, 2.0f) + 1.0f) * 1.5f
     float consts: 15.0 [0x140bb4b24], 1.5 [0x140bb44b0]; maxss @0x14085fed0,
     minss @0x14085fed5, addss xmm13 @0x14085feda, mulss @0x14085fedf.
     [obj+0x38] is the HOST-computed distance float (maker stack arg ->
     obj+0x38 @0x14022bc70), NOT a c2s wire field (c2s has no distance field;
     host subtype-3 computes it from peer positions, session98).
   Crackle (per sample, loop @0x14085ff60, bound [-0x40]>>1):
     threshold xmm7 = (1.0f - holder+0x68) * 10.0f [0x140bb4ad4] @0x14085fee7-ff0,
     holder+0x68 = s2c [obj+0x48] gain stored verbatim @0x14085fe01-0e;
     noise 0x1401e74e0 @0x14085ffcc, comiss/jbe @0x14085ffd1-d4 (session97).
     depth ecx = cvttss2si(holder+0x68*1920.0f[0x140bb4cf8] + 128.0f[0x140bb4c40])
       @0x14085ff12-27; r15w = -ecx(u16) @0x14085ff37-3b;
       edi = sext16(cx) - sext16(r15w) @0x14085ff43-48 (== 2*sext16(cx));
       rand 0x1409b379c @0x14085ffa6; idiv %edi @0x14085ffac (edx:eax/edi, dx=rem;
       dx += r15w @0x14085ffae-b2 -> sample[esi] += dx).
     F-P26: edi==0 iff low16(cvttss2si(...))==0 (gain ~ -1/15 band, NaN, +/-Inf)
       -> #DE divide fault on first spatial sample. NOT cosmetic (corrects
       session97 finding 3's "sample divided by 3, no other effect" for the
       random-add term; the /3 divide itself has no fault path).
   Host-relay provenance (process_incoming_session_events subtype 3 @0x14085646e):
     [obj+0x48] gain (maker stack @0x14022bc98) = xmm5 = 15.0f const
     [0x140bb4b24] reloaded @0x14085651b/@0x14085666d (movss stack20 @0x140856796/
     e0 @0x140856842 for the self case) -- a constant, never a peer field.
     [obj+0x4c] flag (maker stack @0x14022bca6) = 0/1 per-recipient literals
     @0x14085677f/@0x140856825/@0x1408568c9 (not c2s-transferred either).
     [obj+0x38] distance = clamp-derived host float (xmm0/xmm4 paths, session98).
     => all three receiver-trusted voice floats are host-authored today; F-P26
     reachability needs a forged s2c frame (host-spoof) or a future relay change. */
/* session98 (Worker F): character-editor slot20 @0x140833700 full census.
   .pdata 0x140833700-0x140834f68; input stack [rsp+0x78] @0x140833723,
   dec+cmp $0x24 @0x140833727-72c, JT 0x140834ed4 (37 targets pefile-decoded).
   Only inputs 1,2,7 emit wire objects (alloc 0x14095ca68 + subtype qword @+8
   + enqueue 0x140236ed0(session+0x5c0)): 1/2 subtype 0x17 (23) vt 0x140b4d3e8
   TD c_client_to_server_request_leave_wardrobe (COL 0x140bda3e8), alloc 0x20;
   7 subtype 0x2d emote (session95). Inputs 3,4,5,6,8-37 are local editor
   applies (0x1404dxxxx/0x140707xxx/0x140834f70-family helpers, zero alloc/enqueue).
   No 0x140296910 call and no 0x32(/0xa2( compare in the whole function. */

/* Worker F session99 (2026-12-09 16:39 UTC): c2s/s2c input-replication family.
   Wire subtypes are FACTORY/Maker-proven (not csv ordinals): c2s set_input=1
   (factory 0x140234f49, vt 0x140b58de8 TD .?AUc_client_to_server_request_set_input@@
   @0x140cd75f8, ser 0x1402319a0 = inputblock 0x14021b0d0 at +0x10 then int32 +0x58);
   buttons=0x64 (0x14023692c, vt 0x140b5fd48, ser 0x140234870: qword+0x10,qword+0x18);
   axis=0x65 (0x14023696a, vt 0x140b64618, ser 0x1402348e0: byte+0x10,int32+0x14);
   move=0x66 (0x1402369a7, vt 0x140b0f618, ser SHARES 0x140234870 qwords @+0x10/+0x18);
   auth_transform=0x2f (factory 0x140235abf producer sel, vt 0x140af19f8, ser
   0x140232680: quat24+0x10, quat24+0x28, int32+0x40,+0x44; alloc 0x48).
   Host-relay s2c makers (0x14022bd10 etc.): set_input subtype 7 0x14022bd40
   vt 0x140b07dc0 (TD s2c set_input @0x140cd7e88, ser 0x14021e720 tail-jmp
   inputblock-ad20 at +0x18); buttons subtype 0xa7 0x14022bea0; axis 0xa8
   0x14022bf69 (vt 0x140ba83c8 TD s2c set_input_axis @0x140ccd058, ser
   0x140226820: u16+0x10,byte+0x12,int32+0x14); move 0xa9 0x14022c02a;
   auth/peertr subtype 0xb 0x14022a0bb vt 0x140b4b478 (TD s2c set_peer_transform
   @0x140ce1e00, ser 0x140221470: u16+0x28, quat+0x10, int32+0x2c,+0x30).
   Input-block (0x14021b0d0 at obj+0x10 / 0x14021ad20 at obj+0x18): byte flags
   bit0-5 + 8-byte lanes + int32 fields, all silent-skip on short stream.
   Client producers in fixed_step build_outgoing region (0x140868916 buttons
   0x64 from sim+0x1a10, 0x14086899c axis 0x65 gated byte[sim+0x1a52] bitmask
   shr per axis, 0x140868a0c move 0x66 from sim+0x1a40, 0x140868a9c set_input 1
   from sim+0x1a10/1a20/1a30/1a40 broadcast, 0x140868e32 auth 0x2f from
   stack-frame transform); host 0x2f apply @0x1408592c6 self-checks
   [r12+0x118]==2 && [r12+0x98]!=0 && [r12+0x38]==0 then 0x1401e7ce0 finite
   (fpclass 0x1409cc2c4==1 -> drop) + ucomisd NaN check per lane, copies to
   peer+0x10/+0x28, ints +0x30/+0x34, byte[peer+0x58]=1 (session73 finding6
   re-verified verbatim). Client s2c subtype-7 receiver @0x140860333:
   lookup 0x14023f660 by u16+0x10, [peer+0x98] chain 0x14017b3b0 null-drop,
   self-id cmp [r15+0x338] vs [obj+0x10] selects sub-id block, applies
   0x140231920(obj+0x23b0, obj+0x18) + 0x1401751b0(obj+0x2400, obj+0x50).
   S2c subtype-0xb peertr receiver @0x1408634f4: lookup by u16+0x28, chain
   null-drop, 0x1401e7ce0 finite check on obj+0x10 quat -> drop if fail,
   else 0x140739e90/0x140175e60 copy to subobj+0x238, ints +0x250/+0x254,
   tick stamps +0x2428/+0x242c (edi, [game+0xce574]). Peertr producer
   0x14086bfb0: alloc 0x38 subtype 0xb vt 0x140b4b478 from r14 fields
   (+0x80 u16, +0x00/+0x08/+0x10 qwords, +0x30/+0x34 ints), push ring
   [r12+0x18] -- NO finite check producer-side. NOTE 0x1401e7ce0 checks
   fpclass==1 (zero?) OR NaN-unordered -> al=0; zero-lane quats are DROPPED
   (fail-closed for zero, host-spoofed truncation -> drop, not stealth move). */
struct pw_f_input_block_b0d0 {
    uint64_t lane_00;          /* +0x00 verbose lane0 (obj+0x10 in c2s set_input) */
    uint64_t lane_08;          /* +0x08 */
    uint64_t lane_30;          /* +0x30 (after gap +0x10..+0x2f per 0x14021b15f stores) */
    uint64_t lane_38;          /* +0x38 */
    uint8_t  flag_40;          /* +0x40 normalized bool (sete vs 1) */
    uint8_t  _pad_41[3];
    int32_t  int_10;           /* relative +0x10 (obj+0x20) NOTE offsets are block-relative in 0x14021b0d0: fields +0x10/+0x14/+0x18/+0x1c/+0x20/+0x24/+0x28/+0x2c int32s */
};                            /* wire: 8B,8B,8B,8B,1B,4B*8 -- all silent-skip */
struct pw_f_c2s_set_input {
    void*    vtable;          /* +0x00 0x140b58de8 */
    uint64_t subtype;         /* +0x08 = 1 */
    struct pw_f_input_block_b0d0 block_10; /* +0x10 via 0x14021b0d0 */
    int32_t  field_58;        /* +0x58 trailing int32 (0x1402319c2) */
};                            /* alloc 0x60 */
struct pw_f_c2s_set_input_buttons {
    void*    vtable;          /* +0x00 0x140b5fd48 (move: 0x140b0f618 shares ser) */
    uint64_t subtype;         /* +0x08: 0x64 buttons / 0x66 move */
    uint64_t qword_10;        /* +0x10 */
    uint64_t qword_18;        /* +0x18 */
};                            /* ser 0x140234870 shared; alloc 0x20 */

/* Worker F session100 (2026-12-09 16:40 UTC): finite-validate + fpclass semantics.
   fpclass_double_wrap 0x1409cc2c4 (.pdata -2dd) -> fpclass_double_core 0x1409cd3e8
   (ret 448): returns 1 iff lane is +/-0.0 OR +/-Inf; 2 iff NaN; -1 normal,
   -2 denormal. Validators transform_finite_validate 0x1401e7ce0 (3 lanes,
   .pdata -d61) and transform_matrix_finite_validate 0x1401e7d70 (16 lanes,
   .pdata -e0d) FAIL a lane iff fpclass==1 OR ucomisd-self NaN (setp).
   Net gate: reject zero/Inf/NaN lanes; pass normal AND denormal lanes.
   Both host 0x2f apply and client peertr/subtype-0xb/vm receivers inherit
   this -- Inf transforms are DROPPED, never stored/rebroadcast (settled). */
struct pw_f_transform24 {
    double lane_00; /* +0x00 */
    double lane_08; /* +0x08 */
    double lane_10; /* +0x10 -- validate: each must be normal-or-denormal, non-zero */
};
struct pw_f_transform128 {
    double m[4][4]; /* +0x00 row-major 4x4, validated by 0x1401e7d70 same rule */
};

/* Worker F session101 (2026-12-09 16:52 UTC): island purchase apply + float fpclass.
   purchase_apply_try (0x1406a3dc0, .pdata -3ee5): (world=r8/rdi, unused rdx,
   target_tile=r9/r11, free_flag=stack20 byte sil) -> al success.
   World: ring{items+0x64b8,cap+0x64c0,head+0x64c4} stride 0x270 tiles;
   tile: count+0x80, head+0x7c, cap+0x78, items+0x70 (8B entry ptrs);
   entry: price+0xd0 (int32), owned+0xcd (byte), key lo+0xc, hi+0x10;
   balance int32 world+0xbbb28 (shared with spawn cost sessions45-46).
   affordable = (balance >= price) signed jge @0x1406a3e49; sil!=0 bypasses.
   commit: owned=1, register keypair via 0x1405776a0, if sil==0 balance-=price.
   register_committed (0x1405776a0, .pdata -77762): dedup + tail-append qword
   key into entry ring{items+0x160,cap+0x168,head+0x16c,count+0x170}.
   fpclass float core 0x1409cd44c (no .pdata; ret @0x1409cd494) + wrap
   0x1409d6f30 (.pdata -6f49): net 1=+/-0/Inf, 2=NaN, -1/-2=normal/denormal
   -- IDENTICAL rule to double core 0x1409cd3e8. Single-lane validator
   float_finite_lane_validate 0x1401e7ca0 returns lane in xmm0 on pass,
   0.0f on fail -- same reject-zero/Inf/NaN, pass-denormal rule. */
/* entry offsets as dereferenced via rbx in purchase apply -- sparse
   projection only (full object is larger; _pad fills to owned at +0xcd) */
struct pw_f_island_tile_entry {
    uint8_t  _pad_000[0x0c];
    uint32_t key_lo;   /* +0x0c */
    uint32_t key_hi;   /* +0x10 */
    uint8_t  _pad_014[0xcd - 0x14];
    uint8_t  owned;    /* +0xcd */
    uint8_t  _pad_0ce[0xd0 - 0xce];
    int32_t  price;    /* +0xd0 */
};

/* Worker F session102 (2026-12-09): character subobj field-assign pair.
   sub = character-object + 0x290 (embedded subobject; every caller forms it
   by lea/add 0x290 from the character obj -- emote apply 0x14077e3d0 chain
   entry+0x98->+0x90->deref->+0x290, apply1 rsi=0x290(%rdi) @0x1404d9eef,
   apply2 r10=0x290(%rcx) @0x1404dd0d9, apply3/4 lea 0x290 @0x1404e55d1/
   @0x140517352, char-apply setters add 0x290 @0x14076d255/@0x1407818b5).
   Slot ptrs (qwords, derefed UNGUARDED by assigner 0x14029e0c0 -- null
   lane crashes @0x14029e0c5-fe0 before field write):
     prof0 +0x100, prof1 +0x108, prof2 +0x110, prof3 +0x118
     (assigner ID-compare lanes; character-apply callers pass [sub+0x108]
     or [sub+0x110] selected by dword[sub+0x1d8]==0; apply3 passes +0x118/
     +0x100 too -- all four lanes are live profiles, not emote-only.)
   Default/fallback ptr: +0x70 ([sub+0x70] copied to +0x1b8/+0x1c0 on
   assigner miss-all @0x14029e0f8; refresh state-0/4 arm loads it too).
   Current ptrs: +0x1b8 (prev/default), +0x1c0 (refresh writes),
   +0x1c8 (assigner writes = chosen field; nulled when rdx==0).
   State/flag fields (refresh 0x14029e130 + setters 0x14029dee0/df00/df20+
   apply2 0x1404dd0c0): dword +0x1d8 (0..3 profile/state), dword +0x1dc
   (0..15 JT index in refresh), bytes +0x1e4/+0x1e5 (flag selects),
   byte +0x1e6 (arms refresh; set 1 by setter-tail @0x14029dc51).
   Refresh writes on change: qword +0x18c=0, dword +0x188=1.0f bits,
   dword +0x198=0, dword +0x19c=1.0f bits (@0x14029e2a4-2bc).
   Profile field objects (slot values): dword +0x00 = ID compared by
   assigner/sibling; word +0x18 = tick cleared on assign/refresh;
   dword +0x28 = limit vs counter in sibling 0x14029dca0 advance.
   Emote slots on sub (remote-player emote apply only, NOT the ID lanes):
   {+0x18,+0x20,+0x30,+0x38,+0x40,+0x48,+0x50,+0x58,+0x60} by index 0..8
   (session95 map); apply4 ring ptrs at character+0x7e8 (elem 8B,
   count +0x7f8, div by +0x7f0) -- element type unproven. */

/* Worker F session103 (2026-12-09 16:56 UTC): apply4 anim/emote ring producer.
   char_apply4 @0x140516ec0 (.pdata -17399), sole caller @0x140535d9a.
   Per-character fields (rsi=char): dword +0x288 (apply gate 1..2),
   +0x28c (state 0..7), floats +0x78c/+0x790 -> +0x2400/+0x2404 lerp,
   counters +0x760/+0x764/+0x768, +0x76c/+0x770, wrap +0x77c/+0x780,
   countdown u16 +0x784/+0x786/+0x788, float +0x60c, bytes +0x709/
   +0x260/+0x261, flag byte +0x794, dword +0x470, qword +0x458.
   Persistent emote ring at char+0x7e8: {items+0x7e8, cap+0x7f0,
   head+0x7f4, count+0x7f8} (8B qword elems), counter +0x800.
   sub = char+0x290. Ring builder 0x14029a890 (.pdata -8e1): clears
   out temp {items+0,cap+8,head+0xc,count+0x10}; if dword[sub+0x1d8]==0
   && dword[sub+0x1dc]==4: by dword[sub+0x1e0]: 1->{[sub+0x168],
   [sub+0x170],[sub+0x158],[sub+0x160]}, 0->{[sub+0x20],[sub+0x168],
   [sub+0x150]}, else/other combos -> empty. Elements are verbatim
   subobj slot qwords copied only -- never wire/stack values. apply4
   copies temp->persistent ring only when counts differ; assigner
   tail passes [sub+0x28] or ring elem (([+0x7f4]+[+0x800])%[+0x7f0]). */

/* Worker F session104 (2026-12-09 17:00 UTC): session73 tail helpers full bodies.
   Host apply helpers (sole callers in process_incoming_session_events @0x140855e20):
   0x15->0x140783f30 (.pdata 0x140783f30-0x140784e30), 0x16->0x140788d90 (-dff),
   0x17->0x140788e00 (-f16), 0x1b->0x140787540 (-faf), 0x1c->0x140787fb0 (-d84),
   0x1d->0x140789180 (-a0c5), 0x28->0x140589390 (-94ab), 0x46->0x140783450 (-368b).
   All bodies: zero cmpb 0x32(reg)/0xa2(reg), zero accessor 0x140296910 calls
   (grep-verified session104). Sender identity (envelope+0x10 u16) is used only
   as recipient filter (0x1b: cmp [peer+0x80]==sender @0x140787ba7) or event stamp
   (makers), never as privilege compare. Vehicle rings: A {items+0x4cb0,
   cap+0x4cb8, head+0x4cbc, count+0x4cc0} key dword+4; B {items+0x30,
   cap+0x38, head+0x3c, count+0x40} key dword+4; peer ring {items+0x1c0,
   cap+0x1c8, head+0x1cc, count+0x1d0} key u16+0x80, out-ring peer+0x108+0x18.
   s2c subtypes built here: 0x61 leave_wardrobe (obj 0x28), 0xc set_vehicle_data
   (obj field +0x10 id, +0x48/+0x49 bytes verbatim veh+0xd1/+0xd4), 0xd
   use_workbench (obj 0x48: +0x10 sender u16, +0x18/20/28 transform doubles),
   0xbb destroy_rope-family teleport events (obj 0x40, vt 0x140b8a218).
   Divisors in all bodies are ring caps (host state), never wire fields. */

/* Worker F session105 (2026-12-09 17:02 UTC): workbench ctx helper + 0x15 tail close.
   tile lookup 0x14056adf0 (.pdata 0x14056adf0-0x14056b397): 24 pointer rings in
   tile_obj {base+0x10 items,cap base,head base+4,count base+8} bases
   0x10,0x70,0x88,0xa0,0xd0,0xe8,0x108,0x120,0x150,0x138,0x168,0xb8,0x40,0x28,
   0x58,0x180,0x198,0x1e0,0x210,0x1b0,0x1c8,0x1f8,0x228,0x240; hit test
   dword[obj+0x120]==key (edx->r9d), miss -> NULL. Twin assigner
   0x14056b3a0 (no .pdata): dword[tile+8]=0 then sequential [obj+0x120]=++counter
   over same rings -- +0x120 is a tile-local sequential id, not owner/peer.
   0x15 tail (0x140784103-e2f): vcall slot+0x30 ctx getter, identity block,
   serialize/apply/inventory passes, currency maker 0x14022d250 per live peer,
   subtype-0xd maker 0x14023dae0 to sender only (cmp [peer+0x80]==stack28).
   Zero 0x32(/0xa2( compares + zero accessor calls in helper and tail. */

/* Worker F session106 (2026-12-09): research mode-1 lookup + c_c8710 predicate close.
   research registry ring at world+0xbb670 {items+0xbb6a0,cap+0xbb6a8,
   head+0xbb6ac,count+0xbb6b0} (head-relative: items=base+0x30, cap=base+0x38,
   head=base+0x3c, count=base+0x40). Lookup 0x14046e640 (.pdata -6e4):
   hit iff dword[entry+0x44]==1 AND memcmp([entry+0x8], key, [entry+0x10])==0
   (key = lea req+0x18 in host 0x46 mode-1; str16 {ptr+0,len+8} shape by
   callers). Vehicle-def predicate 0x1404c8710 (.pdata -8821): ring-rcx
   {items+0,cap+8,head+0xc,count+0x10}, inner {+0x408/+0x410/+0x414/+0x418};
   hit iff slot+0x50 -> [rax+0x148]/[rax+0x150] nonzero, or slot+0x98 ->
   [rax+0xb8]->dword+0x78 > 0. No peer/owner/privilege field in either body. */

/* Worker F session107 (2026-12-09 17:17 UTC): apply4 countdown range provenance closes.
   char ctor 0x1404d31b0 (D name c_scene_object_character::ctor, SYMBOLS-D:265) on the
   0x4c20 alloc @0x140534d21: subobj 0x1404cf3d0(ctor at char+0x728) inits
   words +0x784=400/+0x786=768 as fixed constants (dword 0x03200190 at sub+0x5c,
   @0x1404cf42c) and countdown word +0x788 to 400+rand%400 in [400,800).
   apply4 countdown reset @0x14051725f: new = lo + (rand % (hi-lo)) (idiv at
   0x140517279, divisor r8d = 768-400 = 368 constant,
   #DE unreachable (constant nonzero divisor; rand word in [0,0x7fff])). Both fields signed/word at char+0x784/+0x786,
   countdown word +0x788; zero stores elsewhere are a different 0x790 class
   (0x14074e020). No wire writer: every +0x784/+0x786 site is local ctor/rand. */

/* Worker F session108 (2026-12-09): char-ctor second-writer exclusion (closes
   session107 finding-4 caveat). c_scene_object_character vt 0x140b77470
   (COL 0x140be4ef8, TD .?AUc_scene_object_character@@): slot0 dtor 0x1404e5a70
   frees 0x4c20; ctor 0x1404d31b0 (.pdata -4dbb) sole E8 caller @0x140534d50
   installs vt @0x1404d3278; sole subobj-728 init call @0x1404d36ca ->
   0x1404cf3d0 (.pdata -531) writes words char+0x784=400/+0x786=768 (dword
   0x03200190 at sub+0x5c) and countdown char+0x788=400+rand%400. Full ctor
   body (0x1c0b) contains no other +0x784/+0x785/+0x786/+0x788 store and no
   bulk copy; post-ctor inits and char slots checked range-clean. No
   deserialize-path writer: char serialize-family slots are no-op stubs or
   transform-only; creature/request spawn path (0x5e8 class) does not touch
   these offsets. Apply4 #DE remains unreachable on every traced path. */

/* Worker F session109 (2026-12-09): subobj lane construction closes session102
   finding-2. Char ctor 0x1404d31b0 zeroes the +0x290 subobj inline (lanes
   +0x100..+0x118 = 0 @0x1404d33df-f4, r15=0). Sole lane writer is the lazy
   builder 0x14029aaa0 (.pdata -dc7c), called once per char from apply1
   @0x1404d9f71 gated byte[char+0x2449]==0 (cleared by post-ctor init
   0x1404d5f80 tail @0x1404d6580) && dword[char+0xea0]!=0, latch set
   @0x1404d9f76. Builder allocs 44 field objects (dword+0=ID sequential from
   0, float+4=rate, word+0x18=tick, word+0x28=limit) into all subobj slots;
   lanes +0x100/+0x108/+0x110/+0x118 hold the 8th/9th/10th/11th built objects.
   Subobj fields: dword +0x1d8 state, +0x1dc profile/state (JT idx), bytes
   +0x1e4/+0x1e5 flags, byte +0x1e6 built-armed (set 1 by builder tail
   @0x14029dc51; sibling advance 0x14029dca0 gates on it + null-tests lane).
   Remote-state receiver (fn 0x14085f6a0-0x1408685cc) calls setters
   0x14029dee0/df40/dc80/df00/df20 with wire bytes r12+0x12..0x19 before any
   built check -- assigner 0x14029e0c0 derefs lanes unguarded, so a
   first-packet state==4&&prev==3 on an unbuilt char reaches cmp (%rax=0).
   Local-robustness shape only; no remote lane writer (builder keys are
   literals, IDs local sequential). */

/* Worker F session110 (2026-12-09): closes session109 finding-4i (helper
   0x1404e58a0), session108 finding-4 (char vtable extent), session106
   finding-5 (0x1404c8710 vcall targets).
   - Helper 0x1404e58a0 (NO .pdata; sole caller apply1 @0x1404db505): returns
     state int 0..15 from dword[char+0x28c] + float[char+0x60c] + byte[char+0x709]
     + byte[char+0x476] + ptrs [char+0x390]/[char+0x458]/[char+0x448] +
     dword[char+0x46c]/[char+0x24fc]/[char+0x5d8]/[char+0x2168] +
     JT-table {[char+0x2100]+0x58}+0x7f8 -> {0,1,9..15}. ==4 sources:
     [28c]==4 outright @0x1404e58ab, or fallthrough defaults at @0x1404e59ef
     where byte476==0 / [390]==0 / chain-mismatch and NOT(@5a2b 2-arm taken
     i.e. dword[5d8]<=0x1e && r10==0 && [60c]==0). Apply1 assigner fires iff
     new==4 && prev[sub+0x1dc]==3 (@0x1404db518-521); builder runs EARLIER in
     same pass (@0x1404d9f71) when latch0 && [char+0xea0]!=0, so null-lane
     crash in apply1 needs [ea0]==0 persisting. JT verified this session:
     @0x1404e5a40 base 0x140000000 {0,1,2,3,4,5,6,7,8}->{0,1(@8e5),9(@8eb),
     10(@8f1),11(@8f7),12(@8fd),13(@903),14(@909),15(@90f)}.
   - Char vtable 0x140b77470: COL @vt-8 = VA 0x140be4ef8 (qword f84ebe40...),
     sig1 off0 cd0 TD RVA 0xce2b40 -> ".?AUc_scene_object_character@@" @0x140ce2b50.
     Extent = 47 slots (0..46); slot47 bytes are ASCII "f_mi..." .rdata, NOT a
     function pointer -- vtable terminates at slot46. Slots 40/41/46 = ret-0 stub
     0x14008fce0; slot42 0x1402a7400 serialize; slot43 0x1402a7670 attach (.pdata
     STALE: claims -76bd, real ret @779f); slot44 0x1402a77a0 recursive seed (no
     .pdata); slot45 0x1402a7bf0 UI-fields builder.
   - 0x1404c8710 (B-lane close): slot+0x50 on elem -> rax; [rax+0x148]/[rax+0x150]
     nonzero => attached. Else slot+0x98 (called 3x per elem @0x1404c87b4/c5/db)
     -> [rax+0xb8] nonzero && dword[[rax+0xb8]+0x78]>0 => attached. No peer/
     owner/privilege field read in any arm. */

/* Worker F session111 (2026-12-09): [char+0xea0] writers census (closes
   session110 finding-5i bound as far as static evidence allows).
   - Char holds an ARRAY of 0xa8-byte anim blocks at char+0x888/0x930/0x9d8/
     0xa80/0xb28/0xbd0/0xc78/0xd20/0xdc8/0xe70/0xf18/0xfc0/0x1068/0x1110/
     0x11b8/0x1260/0x1308/0x13b0/0x1458 (+0x1500 colour block), each zeroed
     inline by char ctor 0x1404d31b0 (e.g. e70 block @0x1404d3b36: fields
     +0x00 byte,+0x08 qword,+0x10 dword,+0x18 qword,+0x20 dword,+0x28 qword,
     +0x30 dword,+0x38 qword,+0x40 qword,+0x48 dword,+0x50 sub,+0x68 qword,
     +0x70 dword,+0x78..+0xa0 qwords; stride 0xa8 to next block).
   - Block sub-rings (all offsets block-relative): A {items+0x28 (0x20-stride
     MSVC-string elems {char*+0,len+8}), count+0x30} -- char+0xea0 for the
     e70 block, the apply1 builder gate @0x1404d9f56; B {items+0x38,cap+0x40,
     head+0x44,count+0x48} 8B colour elems {key4,val4} (char+0xeb8);
     C {items+0x50,cap+0x58,head+0x5c,count+0x60} bone-name objs (char+0xed0);
     D-array {items+0x68,count+0x70} stride 0x48 flush elems + 0x188-stride
     anim entries written by file-parse 0x140298b50 into [block+0x68] base
     (readers 0x14029a110/0x14029a530 use [block+0x08]/[block+0x10] -- base
     aliasing NOT fully reconciled this session, do not merge).
   - Spawn path (fn 0x140534cc0): ctor -> post-ctor 0x1404d5f80 (flush D,
     8 colour upserts into e70-B, file-load 0x140298a70(e70), 15 bone pushes
     into e70-C, latch byte[char+0x2449]=0) -> 0x1404d7400 (10 per-block
     loaders for blocks 888..1458, e70 NOT among them; B-upsert block+0x1500;
     D-flush tail incl e70) -> 0x1404df480 -> 0x1404d0ba0 x2 (writes
     char+0x4780/0x49d0, reads e70 only as [rdx+8] source). NO traced store
     to ring-A count (any block) on this path; grep: 0xea0( hits in spawn
     dumps are other-class floats (0x140326230 etc.) + the apply1 gate read.
   - Other 0xea0 writers (all other-class, verified NOT char): zeroing ctor
     0x1403176a0 (mov rsi,0xea0(%rdi) in a long zero run, 5 callers);
     vehicle/editor fns 0x1407d3570 (cvttsd2si->0xea0(%rsi) tile lane),
     0x1407cca80 (mov r13d,0xea0(%r14) editor init, SYMBOLS-F:83 context),
     0x1407f6167 (cvttsd2si->0xea0(%r14)), 0x140803a20 (cvttsd2si->0xea0(%rdi)),
     float scale 0x140326230 (mulss 0xea0(%rbx)). None writes a char.
   - HONEST BOUND: ring-A writer (push into [block+0x28]/count[block+0x30])
     NOT located static this session (candidates 298a70 file-success path /
     183600 / inline pushes at 128 lea+0x28-grow sites -- none traced to an
     e70-block store). So [char+0xea0]!=0 persistence before first apply1
     tick is REFINED (spawn path leaves it 0; gate live only after an
     untraced A-fill) but session110's ea0==0 conjunction is NOT closed --
     it is now the expected state at spawn, pending the A-filler walk or
     the dynamic harness. Builder tail loop bound [rbp+0x58] (saved rbx?)
     also flagged, not resolved. */

/* session112 (F): ring-A filler located in the anim file-parse tail.
   0x140183600 vfs_named_blob_try_load_by_kind (.pdata -0x1401838d8):
   ticketed queue {cond+0x50,publish+0x98,reserve+0x9c}; empty name ->
   al=1; switch kind dl 0..5 via JT @0x1401838c0: kinds 0/1/5 and 2/3
   arms identical (resolve 0x140182dd0 + read 0x140182d10 -> al=r14b),
   kind4 -> al=0 no-load, kind>5 -> al=1. 0x140182dd0 builds the
   path string only (system/ rom/ verbatim + leaf); 0x140182d10
   fopen/fread into out {ptr,len} with INVERTED-looking polarity:
   open-fail al=1, read al=0 -- caller gate 0x140298a70 jne-skips
   parse on al=1, so successful read RUNS parse 0x140298b50.
   Parse tail @0x140299538: lea block+0x28 -> r15, edx=[rbp-0x68]
   (file-derived count), call string_array_resize_count 0x1408d1070
   (sets [arr+8]=count @0x1408d10e2, frees+reallocs 0x20-stride
   array, inits elems) -- THIS sets [block+0x30] = ring-A count,
   then fills 0x20-stride name strings @0x140299551-81b.
   Ring-A writer = file parse only; spawn path with no readable
   anim file leaves count 0 (builder gate off). Combiner 0x14029a110
   only READS [block+0x30]/[block+0x28] (guard both idx<count).
   [block+0x08] vs [block+0x68] bases remain distinct arrays. */

/* session113 (F): stream-temp -> block copy map + builder bound closed.
   Temp parse object on stack at rsp+0x60 (entry rsp+0; rbp=rsp-0x10
   after 7 pushes, so rbp-0x68 == rsp+0x68, rbp-0x70 == rsp+0x60+0x10):
     +0x00 track items ptr (rsp+0x60), +0x08 track count (rsp+0x68 dword)
     +0x10 PhaseB items (rsp+0x70), +0x18 PhaseB count (rsp+0x78)
     +0x20 PhaseC array (rbp-0x80), +0x28 count (rbp-0x78 == rsp+0x70 view)
     +0x30 PhaseD array (rbp-0x70), +0x38 count (rbp-0x68 == rsp+0x68)
     +0x40 PhaseE array (rbp-0x60), +0x48 count (rbp-0x58)
   NOTE rsp+0x68 is SHARED: PhaseA track count view overlaps PhaseD
   count view via different rbp/rsp bases -- both name the same stack
   dword; do NOT treat as separate fields (frame-aliasing hazard).
   stream_parse 0x140298210 fills temp from file blob (4B magic skip,
   phases A-E, each: resize(0), read u32 count, resize(count),
   cmp 0x8000 ja skip-fill, per-elem loop). Counts are FILE u32s;
   cap checked AFTER resize, so >0x8000 still allocs count-sized
   array (0x20-stride via 0x1408d1070 shl5, 0x8c via 0x1408eb900)
   then skips fill -- block copy then resizes to same uncapped count.
   Parse 0x140298b50 copies: [block+0x68] D from track count,
   [block+0x08] from PhaseB count (rsp+0x78 @0x140299010, 0188-stride),
   [block+0x18] from PhaseC count (rbp-0x78 @0x1402993f2),
   [block+0x28] ring-A from PhaseD count (rbp-0x68 @0x140299544) --
   ring-A count [block+0x30] therefore file-derived, bounded only
   by alloc success, NOT by the 0x8000 fill cap.
   Builder 0x14029aaa0 tail bound [rbp+0x58]: LOCAL temp-ring count
   snapshot ([sub+0x10] @0x14029da66), stored once/read once -- NOT
   a caller stack arg (closes session111 finding-5ii).
   Sibling combiner 0x14029a530 (+ helper 0x14029a660 recursive):
   reads [block+0x08] 0x188-stride only, zero [block+0x28]/[+0x30]
   stores -- reader-only like 0x14029a110; [block+0x08] vs [block+0x68]
   remain distinct-base reads, aliasing NOT settled. */

/* session114 (F): slot42 serialize ctx + dispatch (closes s112 candidate (b)).
   Ctx (passed as arg2/r8 to every slot42 wrapper; embedded at game+0x3b8
   in 0x14080d520/0x14080e0d0/0x14080e2ed, standalone in 0x14032ae20/
   0x140391530 pairs):
     +0x00..+0x0f unknown (not walked)
     +0x10 stream ptr {buf+0, cur+8, remaining+0x10, dirflag+0x14}
       dirflag 0 = read (stream->obj), 1 = write (obj->stream)
     +0x18 tree ptr (XML node root; node chain +0x30/+0x38/+0x58)
     +0x20 mode dword: 0 = tree walk, 1 = binary stream walk
     +0x24 flag byte: 0 = fresh-write/read mode, 1 = dedup-check mode
       (paired calls: flag1 pass first, then flag0 pass; equal values
       skip emit in flag1, still emit in flag0 -- observed in all 5
       walked construction owners)
   Mode0 callees (rcx=[ctx+0x18]): 0x1408f7410 string (dedup memcmp
     @f7448), 0x1408f36c0 int (lookup/atoi/default @f36db+),
     0x140192430 matrix (16-lane ucomisd equal-skip in caller
     0x1408ffe60 @ffe7a).
   Mode1 callees (rcx=[ctx+0x10]): 0x1401889c0 u16-string (read
     @1889f5 / write @188a11 by stream+0x14, skip if remaining<2),
     0x140188bb0 0x80B matrix raw copy (skip if remaining<0x80
     @188bb0 jb; read @188bc7 / write @188c0f by stream+0x14),
     inline 4B int (read @7563 / write @7571 in slot42, skip if <4).
   NO finite-validate on the serialize path (no call to
   0x1401e7ce0/0x1401e7d70 in any walked body) -- contrast host 0x2f
   apply gate (sessions100-101). A NaN/Inf transform loaded from a
   mode1 stream is copied verbatim into the object.
   Dispatch: slot42 (vt+0x150) has NO direct indirect caller
   (raw-byte census: 8 `call *0x150` sites all other interfaces).
   Reached via per-class wrappers (24 E8 sites calling 0x1402a7400
   first, then own-field same-ctx handling) and via entry walkers
   0x1409117c0 (*0x260 slot76), 0x14090cee0 (->0x1403900d0),
   0x14090c4c0 (*0x28 slot5). Slot76 targets are per-class
   (base 0x140251370, vehicle-component 0x140328750) -- do not cite
   a base target as the serialize method without the per-class walk.
   Mode-word construction (who stores 1 to [ctx+0x20]) NOT located:
   all 9 literal movl-$1 sites are other structs; register stores
   (509 sites) not traced to a single ctor. Flag/stream-flag
   construction IS located (see PROGRESS-F session114 finding 3). */

/* session115 (2026-12-09): slot42 ctx mode-word + slot76 chain (addendum to
   the session114 ctx block above; last-wins scope is this block only).
   Mode word [ctx+0x20] writer: NOT LOCATED on any traced path and now
   bounded: zero [ctx+0x20] stores in all 28 entry-walker caller windows
   (45 lines each, session115.py census empty); the 9 image-wide
   movl-$1-to-+0x20 sites are all other-struct fields; the sole
   movl-$1-to-+0x3d8(%rbp) (@0x14071515d) is a stack-frame string count,
   not the embedded game-ctx mode (game+0x3b8+0x20=game+0x3d8). Every
   walked construction (embedded game+0x3b8, heap [owner+0x74b8],
   standalone r8, direct rbx) sets ONLY byte[ctx+0x24] +
   byte[[ctx+0x10]+0x14] (paired flag1/flag0 passes, 11 sites re-verified
   session115) and READS [ctx+0x20]. So a mode1 ctx is built by an
   untraced register store/ctor -- do NOT cite a ctor address.
   Heap ctx provenance: owner field +0x74b8 has exactly ONE store in the
   image (@0x1407ba9de in container ctor 0x1407ba570, sole caller
   0x1407cc88f passing lea game+0x3b8 as stack20) -- the [owner+0x74b8]
   ctx IS the embedded game ctx {+0x10 stream,+0x18 tree,+0x20 mode,
   +0x24 flag} forwarded by ptr. Owners @0x1407c78c8/0x1407cb197 reload
   [owner+0x74b8] per call (mov 0x74b8(%reg),%r10) and run the same
   paired passes into entry_c 0x14090c4c0 / entry_a 0x1409117c0.
   Slot76 chain (entry_a *0x260, 8 raw-byte call sites image-wide: 4 in
   @0x14008c8xx + 2 in @0x1404bb1xx (other interfaces, return-tested) +
   2 in entry_a @11188b/@111953): base bodies consume ctx in r8 and
   split on [ctx+0x20] exactly like slot42 (vehicle_component_base
   0x140328750: cmp byte[ctx+0x24] @879c, mode0->tree 0x140192820 @87fd,
   mode1->stream 0x80B copy @819/837 gated remaining<0x24; further
   sections test [ctx+0x20] @88ff/8956/898b with tree 0x140191e10 /
   stream 4B legs). scene_object base 0x140251370 lerps +0x60/64/68
   then tail-jmps @0x140251490 (NOT walked -- do not cite past the jmp).
   Per-class slot76 overrides NOT walked; slot42 wrappers (call
   0x1402a7400 first) remain the only walked direct slot42 callers.
   Still no network path to a mode1 stream traced (all constructions
   are local save/scene/editor paths via game+0x3b8 / owner+0x74b8). */

/* session116 (2026-12-09): mount-fed parse + slot76 tail + int-tail closes
   (addenda to session112-115 blocks; last-wins scope is this block only).
   Parse callers (2 E8 image-wide, census session116): file gate
   @0x140298af9 (VFS bytes via 0x140183600 dl=5) and embedded-blob arm in
   0x1404e9710 @0x1404e98fd (decompressed .rdata via 0x14017dd50
   @0x1404e98d6, then parse into block at self+0x388). No network or
   mount-dump feeder traced -- s113 cap-after-resize stays local-file and
   embedded-image only, explicitly not a network defect.
   Slot76 scene tail @0x140251490 (after lerp head 0x140251370): quantizes
   float at obj+0x60 by 255.0, sets bytes +0x75/+0x80, calls slot30
   (offset 0xf0) on the subobj at obj+0x58 then tail-jmps slot38
   (offset 0x130) on obj itself -- no ctx/mode read, no slot42 call.
   Int dispatch tail @0x1408f37c6 onward: flag1 differ leg creates a tree
   node (alloc/copy/format %lld/link @0x1408f38ab) -- write-side only,
   converges at ret @0x1408f3915; sibling fn @0x1408f3920 is separate. */

/* session117 (2026-12-09): entry_b stack-ctx field walk + mode1 arm +
   mode1 bulk-copy census closes (addenda to session114-116 blocks;
   last-wins scope is this block only).
   entry_b @0x14090cee0 mode = dword[ctx+0x20] @0x14090ceee; flag =
   byte[ctx+0x24] @0x14090cf0a. Every stack-temp builder stores
   mode=0/flag=1 (zeroed temp + movb $1 at temp+0x24-equivalent);
   the movl $5 builds the separate node-dict arg, NOT the mode word
   -- session115 mode-5 gloss refuted. Passthrough caller
   @0x140395660 stores neither field (caller-supplied ctx).
   fn 0x1404e9710 mode1 arm @0x1404e9fe6: 0x1404ec250 stub call,
   "meshes/animal_blue_whale.anim" build, file gate 0x140298a70
   @0x1404ea049 -- no direct parse; session116 2-caller census stands.
   Bulk-copy census: movups->+0x20 = 499, mov %e?->+0x20(!rsp) = 509,
   movl $1->+0x20(!rsp) = 9 (other-struct) -- none traced to a
   mode1 ctx ctor; mode-word writer remains unlocated. */

/* session118 (2026-12-09): session73 tail relays (c2s 0x05-0x14, 0x35, 0x07,
   0x06) -- wire identities factory/TD-proven; sender stamping envelope except
   0x06. Layouts are field-visit orders from host heads + maker stores only. */
typedef struct pw_f_c2s_pickup_movable_object {
    void* vtable;              /* +0x00 vt 0x140aff198, slot0 0x14021e870 */
    uint64_t subtype;          /* +0x08 = 6 */
    int32_t peer_or_obj_id;    /* +0x10 request field (host forwards verbatim to s2c +0x10) */
    int32_t item_id;           /* +0x14 */
    uint8_t flag;              /* +0x18 */
    int32_t pad1c;             /* +0x1c */
    double pos_x;              /* +0x1c.. hmm factory zeroes qwords +0x10/+0x1c; see below */
    int32_t tail24;            /* +0x24 */
} pw_f_c2s_pickup_movable_object;
/* NOTE: s2c 0x17 maker stores edx->[+0x10], edi->[+0x14], sil->[+0x18],
   stack triple -> [+0x1c/+0x20] dword pair and +0x24 dword (0x14022c1f6-206);
   c2s serializer 0x14021e870 exchanges dwords +0x10/+0x14, byte +0x18
   sete-normalized, then 0xc-byte block (double + dword) at +0x1c/+0x24. */
typedef struct pw_f_s2c_pickup_movable_object {
    void* vtable;              /* +0x00 vt 0x140b93070, slot0 same 0x14021e870 */
    uint64_t subtype;          /* +0x08 = 0x17 */
    int32_t peer_or_obj_id;    /* +0x10 = maker edx (request +0x10 verbatim; NOT envelope) */
    int32_t item_id;           /* +0x14 = maker edi (request +0x14) */
    uint8_t flag;              /* +0x18 = maker sil (request byte +0x18) */
    double block;              /* +0x1c double (request +0x1c) */
    int32_t tail24;            /* +0x24 dword (request +0x24) */
} pw_f_s2c_pickup_movable_object;
typedef struct pw_f_c2s_collect_loot_head {
    void* vtable;              /* +0x00 */
    uint64_t subtype;          /* +0x08 = 7 */
    int32_t loot_id;           /* +0x10 binary-search key @0x140788f8d */
} pw_f_c2s_collect_loot_head;

/* session119 (2026-12-09): host c2s 0x29 get_vehicle_state -- full case
   @0x140857e5a walked. Request is a single dword vehicle id; response is
   recipient-only (sender out-ring [r12+0x108]+0x18). No gate pair in case. */
typedef struct pw_f_c2s_request_get_vehicle_state {
    void* vtable;              /* +0x00 vt 0x140b66be0, slot0 0x14021de90 */
    uint64_t subtype;          /* +0x08 = 0x29 (alloc 0x18, factory @0x140235705) */
    int32_t vehicle_id;        /* +0x10 dword stream io; host lookup key @0x140857e61 */
} pw_f_c2s_request_get_vehicle_state;
typedef struct pw_f_s2c_set_initial_vehicle_state {
    void* vtable;              /* +0x00 vt 0x140b79bc8 TD c_server_to_client_event_set_initial_vehicle_state */
    uint64_t subtype;          /* +0x08 = 0x2d */
    int32_t vehicle_id;        /* +0x10 = [veh+0xe0]+4 */
    struct pw_f_blob_ptr_len blob; /* +0x18 uncompressed serialize (0x1404c7990 output) */
} pw_f_s2c_set_initial_vehicle_state;
typedef struct pw_f_s2c_sync_vehicle_physics {
    void* vtable;              /* +0x00 vt 0x140b94718 TD c_server_to_client_event_sync_vehicle_physics */
    uint64_t subtype;          /* +0x08 = 0x2f */
    int32_t vehicle_id;        /* +0x10 = [veh+0xe0]+4 */
    struct pw_f_blob_ptr_len blob; /* +0x18 compressed serialize (0x14021ce40 output) */
} pw_f_s2c_sync_vehicle_physics;
/* session119 note: 0x29 fan-out makers 0x14022e7d0 (s2c 0x30 create_connection,
   alloc 0x30) / 0x14022e8b0 (s2c 0x32 set_train_connector_state, alloc 0x48)
   push to the SAME [r12+0x108]+0x18 ring; edx stamp = movzwl [r12+0x80]
   @0x14085847f (sender peer id word). Layouts in SYMBOLS-F session119 lines. */

/* session120 (2026-12-09): host c2s spawner cases 0x5f/0x60/0x6b walked to
   exits. Request pos pair flows unvalidated into spawner; broadcast is
   s2c 0x4d add_object to byte+0xa0==0 peers (+ 0xb1 for 0x6b to all). */
typedef struct pw_f_c2s_request_spawn_grenade {
    void* vtable;              /* +0x00 vt 0x140afd178, slot0 0x140234700 */
    uint64_t subtype;          /* +0x08 = 0x5f (alloc 0x38, factory @0x1402367f7) */
    double blk10[3];           /* +0x10 0x18-byte pos block (host copies @0x14085c2e3) */
    double pos28;              /* +0x28 double -> stack @0x14085c2e8 */
    int32_t tail30;            /* +0x30 dword -> stack @0x14085c2f5 */
} pw_f_c2s_request_spawn_grenade;
typedef struct pw_f_c2s_request_spawn_coal {
    void* vtable;              /* +0x00 vt 0x140b05db0, slot0 0x140225a10 */
    uint64_t subtype;          /* +0x08 = 0x60 (alloc 0x38, factory @0x140236836) */
    double blk10[3];           /* +0x10 0x18-byte pos block @0x14085c636 */
    int32_t tail34;            /* +0x34 dword -> obj+0xc8 @0x14085c6f5 and ->0x14021daf0 -> obj+0x428 @0x14085c70f */
} pw_f_c2s_request_spawn_coal;
typedef struct pw_f_c2s_request_spawn_drill_rod_storage {
    void* vtable;              /* +0x00 vt 0x140b9bab0, slot0 0x1402288e0 */
    uint64_t subtype;          /* +0x08 = 0x6b (alloc 0x28, factory @0x140236b20) */
    int32_t vehicle_id10;      /* +0x10 -> vehicle lookup key @0x14085dfbd; also s2c 0xb1 key @0x14085e29c */
    int32_t field14;           /* +0x14 -> component key ptr @0x14085dfea (lea [rsi+0x14]) */
    double pos18;              /* +0x18 pair head -> probe 0x1404acb20 @0x14085e005 */
} pw_f_c2s_request_spawn_drill_rod_storage;
typedef struct pw_f_s2c_add_object_event {
    void* vtable;              /* +0x00 vt 0x140b9d320 TD c_server_to_client_event_add_object */
    uint64_t subtype;          /* +0x08 = 0x4d (alloc 0x28) */
    int32_t object_id;         /* +0x10 = [spawned obj+0x98] host counter id */
    struct pw_f_blob_ptr_len blob; /* +0x18 verbatim spawn blob (0x140927280 outbound-copy) */
} pw_f_s2c_add_object_event;
typedef struct pw_f_s2c_drill_rod_constraint_event {
    void* vtable;              /* +0x00 vt 0x140b8b550 TD c_server_to_client_event_component_drill_rod_constraint */
    uint64_t subtype;          /* +0x08 = 0xb1 (alloc 0x30) */
    int32_t flag10;            /* +0x10 = maker edx (0x6b caller passes 0) */
    int32_t object_id14;       /* +0x14 = maker r8d ([obj+0x98]) */
    int32_t sender_or_key18;   /* +0x18 = maker r9w ([req+0x10] low16 in 0x6b) */
    int32_t key1c;             /* +0x1c = stack20 dword ([req+0x10] in 0x6b) */
    double pair20;             /* +0x20 pair (from [r13] block) */
    int32_t pair28;            /* +0x28 pair tail dword */
    uint8_t flag2c;            /* +0x2c byte (0 in 0x6b) */
} pw_f_s2c_drill_rod_constraint_event;

/* session121: host bomb cases 0x5b extinguish / 0x5c place_bomb / 0x5d detonate_bomb */
typedef struct pw_f_c2s_request_extinguish_vehicle_body_fire {
    void* vtable;              /* +0x00 vt 0x140b162b0 TD c_client_to_server_request_extinguish_vehicle_body_fire */
    uint64_t subtype;          /* +0x08 = 0x5b (alloc 0x18) */
    int32_t vehicle_id10;      /* +0x10 selector -> lookup 0x1405571b0 + s2c 0x99 edx @0x14085bb5e */
    int32_t comp_key14;        /* +0x14 comp key -> lookup 0x1404be110 + s2c 0x99 r8d @0x14085bb5a */
} pw_f_c2s_request_extinguish_vehicle_body_fire;
typedef struct pw_f_s2c_extinguish_vehicle_body_fire {
    void* vtable;              /* +0x00 vt 0x140b83aa0 TD c_server_to_client_event_extinguish_vehicle_body_fire */
    uint64_t subtype;          /* +0x08 = 0x99 (alloc 0x18) */
    int32_t vehicle_id10;      /* +0x10 = maker edx ([req+0x10] verbatim) */
    int32_t comp_key14;        /* +0x14 = maker r8d ([req+0x14] verbatim) */
} pw_f_s2c_extinguish_vehicle_body_fire;
typedef struct pw_f_c2s_request_place_bomb {
    void* vtable;              /* +0x00 vt 0x140b58670 TD c_client_to_server_request_place_bomb */
    uint64_t subtype;          /* +0x08 = 0x5c (alloc 0xb0) */
    int32_t vehicle_id10;      /* +0x10 vehicle selector (lookup + -1 sentinel @0x14085bb95) */
    int32_t comp_key14;        /* +0x14 comp key (-1 sentinel @0x14085bba1) + -> obj+0xec @0x14085bef5 */
    struct pw_f_pos_pair pos18;/* +0x18 pair head -> probe 0x1404acb20 (flag!=0 arm) + -> obj+0x104 @0x14085bf0a */
    int32_t field20;           /* +0x20 -> obj+0x10c @0x14085bf18 */
    uint8_t attach_flag24;     /* +0x24 pos-source flag (0->[comp+0x718], !=0->probe) @0x14085bbfc */
    int32_t object_id28;       /* +0x28 fallback selector -> lookup 0x140547050 @0x14085bcfd */
    struct pw_f_pos_pair pos30;/* +0x30 pair -> spawner rdx (all--1 arm) @0x14085be23 */
} pw_f_c2s_request_place_bomb;
typedef struct pw_f_c2s_request_detonate_bomb {
    void* vtable;              /* +0x00 vt 0x140b96148 TD c_client_to_server_request_detonate_bomb */
    uint64_t subtype;          /* +0x08 = 0x5d (alloc 0x18) */
    int32_t field10;           /* +0x10 factory zero dword (unused in host case window -- 0x5d reads only envelope) */
} pw_f_c2s_request_detonate_bomb;
typedef struct pw_f_bomb_obj_fields {
    int32_t owner_word42c;     /* +0x42c (u16) envelope sender stamped @0x14085bf34; detonate match @0x14085c19d */
    int32_t vehicle_id_e8;     /* +0xe8 = [req+0x10] @0x14085beeb */
    int32_t comp_key_ec;       /* +0xec = [req+0x14] @0x14085bef5 */
    int32_t object_id_f0;      /* +0xf0 = [req+0x28] @0x14085bf22 */
} pw_f_bomb_obj_fields;

/* session122: c2s weather/world requests (host cases 0x3a-0x44) + 0x5e/0x61 */
typedef struct pw_f_c2s_request_weather_state {
    void* vtable;              /* +0x00 vt per subtype (see SYMBOLS-F session122 lines) */
    uint64_t subtype;          /* +0x08 = 0x3a/0x3b/0x3c (factory alloc 0x30/0x10/0x30) */
    struct pw_f_pos_pair pos10;/* +0x10 triple -> host spawner + s2c 0x6e state block (0x3a/0x3c) */
    float magnitude28;         /* +0x28 host-spawn xmm2 + 0x1402bca30 finite-check (0x3a/0x3c); unused by 0x3b */
} pw_f_c2s_request_weather_state;
typedef struct pw_f_c2s_request_spawn_emp {
    void* vtable;              /* +0x00 vt 0x140b72e38 */
    uint64_t subtype;          /* +0x08 = 0x41 (alloc 0x38) */
    struct pw_f_pos_pair pos10;/* +0x10 -> s2c 0x74 maker rdx @0x14085a7ee */
    int32_t field28;           /* +0x28 -> s2c r8d @0x14085a7ea */
    float fy2c;                /* +0x2c -> s2c xmm3 @0x14085a7e5 */
    float fz30;                /* +0x30 -> s2c stack20 @0x14085a7da */
} pw_f_c2s_request_spawn_emp;
typedef struct pw_f_c2s_request_set_master_data {
    void* vtable;              /* +0x00 vt 0x140b91850 */
    uint64_t subtype;          /* +0x08 = 0x42 (alloc 0x18) */
    uint16_t peer_word10;      /* +0x10 OVERWRITTEN host-side with (u16)envelope sender @0x14085a824 before s2c 0x77 */
    uint16_t pad12;
} pw_f_c2s_request_set_master_data;
typedef struct pw_f_c2s_request_spawn_projectile {
    void* vtable;              /* +0x00 vt 0x140b099a0 slot0 0x140225c90 */
    uint64_t subtype;          /* +0x08 = 0x5e (alloc 0x50) */
    int32_t id10;              /* +0x10 -> s2c 0x9d edx @0x14085c294 */
    int32_t field14;           /* +0x14 -> s2c r8d @0x14085c290 */
    struct pw_f_pos_pair pos18;/* +0x18 -> s2c r9 ptr @0x14085c265 */
    struct pw_f_pos_pair pair30;/* +0x30 -> s2c stack20 ptr @0x14085c261 */
    struct pw_f_pos_pair pair3c;/* +0x3c -> s2c stack28 ptr @0x14085c25d */
    float f48;                 /* +0x48 -> s2c stack30 @0x14085c27b */
    int32_t i4c;               /* +0x4c -> s2c stack38 @0x14085c274 */
} pw_f_c2s_request_spawn_projectile;
typedef struct pw_f_s2c_spawn_projectile {
    void* vtable;              /* +0x00 vt 0x140b61d88 slot0 0x140225c90 (shared) */
    uint64_t subtype;          /* +0x08 = 0x9d (alloc 0x50) */
    int32_t id10;              /* +0x10 = edx */
    int32_t field14;           /* +0x14 = r8d */
    uint64_t pos18[3];         /* +0x18 3 qwords copied from r9 ptr */
    int32_t pair30[3];         /* +0x30 3 dwords from stack20 ptr */
    int32_t pair3c[3];         /* +0x3c 3 dwords from stack28 ptr */
    float f48;                 /* +0x48 */
    int32_t i4c;               /* +0x4c */
} pw_f_s2c_spawn_projectile;
typedef struct pw_f_world_weather_state {
    float amp_cc524;           /* game+0xcc524 (host weather state block base cc51c) */
    float mag_cc528;           /* game+0xcc528 */
    uint64_t stamp_cc530;      /* game+0xcc530 = 0x4650 on spawn (0x3a/0x3c) */
    int32_t phase_cc534;       /* game+0xcc534 (0x3b sets 0/2) */
    int32_t seq_cc538;         /* game+0xcc538 = [game+0x98214] */
    int32_t kind_cc53c;        /* game+0xcc53c (0x3a=0, 0x3c=1) */
} pw_f_world_weather_state;

/* session123: c2s 0x62 reload + 0x63 damage_raycast + 0x64-0x66 set_input_* */
typedef struct pw_f_c2s_request_reload_handheld {
    void* vtable;              /* +0x00 vt 0x140b667d0 slot0 0x14021fde0 */
    uint64_t subtype;          /* +0x08 = 0x62 (alloc 0x18) */
    int32_t id10;              /* +0x10 -> s2c 0x9f edx @0x14085c96e */
    int32_t id14;              /* +0x14 -> s2c 0x9f r8d @0x14085c96a */
} pw_f_c2s_request_reload_handheld;
typedef struct pw_f_c2s_request_damage_raycast {
    void* vtable;              /* +0x00 vt 0x140b4a0e8 slot0 0x1402347a0 */
    uint64_t subtype;          /* +0x08 = 0x63 (alloc 0x48, factory zeroes +0x10..+0x40d) */
    struct pw_f_pos_pair seg10;/* +0x10 doubled block A -> 0x140184ff0 rdx */
    struct pw_f_pos_pair seg28;/* +0x28 doubled block B -> 0x140184ff0 r8 */
    float dmg40;               /* +0x40 damage lane -> min(dmg/2000,4) record @0x14085caa4-ce3 */
} pw_f_c2s_request_damage_raycast;
typedef struct pw_f_c2s_request_set_input_buttons {
    void* vtable;              /* +0x00 vt 0x140b5fd48 slot0 0x140234870 */
    uint64_t subtype;          /* +0x08 = 0x64 (alloc r8 from factory) */
    uint16_t shape10;          /* +0x10 16B copied to stack -> s2c 0xa7 r8 @0x14085cb92 */
} pw_f_c2s_request_set_input_buttons;
typedef struct pw_f_c2s_request_set_input_axis {
    void* vtable;              /* +0x00 vt 0x140b64618 slot0 0x1402348e0 */
    uint64_t subtype;          /* +0x08 = 0x65 (alloc 0x18) */
    uint8_t button10;          /* +0x10 -> s2c 0xa8 r8b @0x14085cc2f */
    float axis14;              /* +0x14 -> s2c 0xa8 xmm3 @0x14085cc2a */
} pw_f_c2s_request_set_input_axis;
typedef struct pw_f_c2s_request_set_input_move {
    void* vtable;              /* +0x00 vt 0x140b0f618 slot0 0x140234870 */
    uint64_t subtype;          /* +0x08 = 0x66 (alloc r8 from factory) */
    uint64_t qword10;          /* +0x10 -> s2c 0xa9 r8 @0x14085ccce */
    uint64_t qword18;          /* +0x18 -> s2c 0xa9 r9 @0x14085ccca */
} pw_f_c2s_request_set_input_move;
typedef struct pw_f_s2c_reload_handheld {
    void* vtable;              /* +0x00 vt 0x140b12160 slot0 0x14021fde0 (shared) */
    uint64_t subtype;          /* +0x08 = 0x9f (alloc 0x18) */
    int32_t a10;
    int32_t b14;
} pw_f_s2c_reload_handheld;
typedef struct pw_f_s2c_set_input_buttons {
    void* vtable;              /* +0x00 vt 0x140b4c9e8 slot0 0x140226770 */
    uint64_t subtype;          /* +0x08 = 0xa7 (alloc 0x28) */
    uint16_t peer10;           /* +0x10 (u16) envelope sender */
    uint16_t pad12;
    uint64_t shape18[2];       /* +0x18 16B from stack pair */
} pw_f_s2c_set_input_buttons;
typedef struct pw_f_s2c_set_input_axis {
    void* vtable;              /* +0x00 vt 0x140ba83c8 slot0 0x140226820 */
    uint64_t subtype;          /* +0x08 = 0xa8 (alloc 0x18) */
    uint16_t peer10;           /* +0x10 */
    uint8_t button12;          /* +0x12 */
    float axis14;              /* +0x14 */
} pw_f_s2c_set_input_axis;
typedef struct pw_f_s2c_set_input_move {
    void* vtable;              /* +0x00 vt 0x140b5fcc0 slot0 0x1402268d0 */
    uint64_t subtype;          /* +0x08 = 0xa9 (alloc 0x28) */
    uint16_t peer10;           /* +0x10 (=bx); maker zeroes +0x10..+0x23 first */
    uint16_t pad12;
    float f14;                 /* +0x14 first f32 of r8 pair */
    float f18;                 /* +0x18 second f32 of r8 pair */
    float f1c;                 /* +0x1c first f32 of r9 pair */
    float f20;                 /* +0x20 second f32 of r9 pair */
} pw_f_s2c_set_input_move;
typedef struct pw_f_damage_record {
    uint32_t zero0;            /* +0x00 zeroed by 0x1408b37a0 */
    float dmg0c;               /* +0x0c min([req+0x40]/2000,4) @0x14085cac3 */
    float raw10;               /* +0x10 [req+0x40] verbatim @0x14085caa9 */
    uint64_t tf14[2];          /* +0x14 transform tail via 0x140175530 copy */
    int32_t id04;              /* +0x04 = [r14+4] where r14=[hitobj+0xc0] */
    int32_t idx08;             /* +0x08 = [r14+8] */
} pw_f_damage_record;

/* session124: c2s 0x67 pet + 0x68 sync_tree + 0x69/0x6a weld/unweld + 0x6c-0x70 fishing/rope */
typedef struct pw_f_c2s_request_pet_creature {
    void* vtable;              /* +0x00 vt 0x140b00538 slot0 0x14021fde0 (shared) */
    uint64_t subtype;          /* +0x08 = 0x67 (alloc 0x18) */
    int32_t id10;              /* +0x10 -> 0x14050b410(rdi_subobj, id10) @0x14085cd50; no fan-out use */
    int32_t id14;              /* +0x14 -> lookup 0x140546e20 @0x14085cd0b + s2c edx @0x14085ce1a */
} pw_f_c2s_request_pet_creature;
typedef struct pw_f_c2s_request_sync_tree_velocity {
    void* vtable;              /* +0x00 vt 0x140b5ff68 slot0 0x14021de90 (single-dword io) */
    uint64_t subtype;          /* +0x08 = 0x68 (alloc 0x18) */
    int32_t id10;              /* +0x10 -> tree scan cmp @0x14085ceaf + s2c edx @0x14085cf1d */
} pw_f_c2s_request_sync_tree_velocity;
typedef struct pw_f_c2s_request_weld_drill_rods {
    void* vtable;              /* +0x00 vt 0x140b6e318 slot0 0x140234950 */
    uint64_t subtype;          /* +0x08 = 0x69 (alloc 0xa0, factory sets +0x10 = 1.0 double @0x140236a62) */
    double magic10;            /* +0x10 = 0x3ff0000000000000 factory default; host reads [rax+0x90] id (rax=rdi-ring obj) @0x14085cf2d */
    uint64_t id18;             /* +0x18 (second id via r14 store @0x140236a70) */
    int32_t id90;              /* +0x90 -> binary search 0x140547050 (first object) */
    int32_t id94;              /* +0x94 -> binary search 0x140547050 (second object) @0x14085cf49 */
} pw_f_c2s_request_weld_drill_rods;
typedef struct pw_f_c2s_request_unweld_drill_rods {
    void* vtable;              /* +0x00 vt 0x140b50d58 slot0 0x140234a60 */
    uint64_t subtype;          /* +0x08 = 0x6a (alloc 0x18) */
    int32_t id10;              /* +0x10 -> binary search 0x140547050 @0x14085d7a6 */
    uint16_t w14;              /* +0x14 cmpb == al @0x14085d867; byte +0x14 tests @0x14085d919/dacf */
    uint8_t  b15;              /* +0x15 -> xmm lane (x10.0 @0x140bb4ad4) @0x14085d886 et al */
    uint8_t  b16;              /* +0x16 -> cvtsi2sd lane @0x14085dae3 + 0x14053cb80 arg */
} pw_f_c2s_request_unweld_drill_rods;
typedef struct pw_f_c2s_request_set_fishing_state {
    void* vtable;              /* +0x00 vt 0x140b81778 slot0 0x140226980 (shared tree-velocity serializer) */
    uint64_t subtype;          /* +0x08 = 0x6c (alloc r8 from factory) */
    uint64_t qword10;          /* +0x10 -> movsd source stored to stack pair @0x14085e352 + r8d @0x14085e37a */
    int32_t id1c;              /* +0x1c -> stack pair dword @0x14085e35f */
} pw_f_c2s_request_set_fishing_state;
typedef struct pw_f_c2s_request_update_fishing_lure {
    void* vtable;              /* +0x00 vt 0x140afa5b8 slot0 0x140234b70 */
    uint64_t subtype;          /* +0x08 = 0x6d (alloc 0x38) */
    int32_t id10;              /* +0x10 -> 0x14058fd20 edx @0x14085e3e7 */
    int32_t id14;              /* +0x14 -> r8d @0x14085e3e3 */
    int32_t id18;              /* +0x18 -> r9d @0x14085e3df */
    uint64_t pair20[2];        /* +0x20/+0x28 -> movups/movsd to stack block -> stack20 @0x14085e3b4 */
} pw_f_c2s_request_update_fishing_lure;
typedef struct pw_f_c2s_request_hook_fish {
    void* vtable;              /* +0x00 vt 0x140b77ce0 slot0 0x140226400 */
    uint64_t subtype;          /* +0x08 = 0x6e (alloc 0x28) */
    int32_t id10;              /* +0x10 -> maker edx @0x14085e47d */
    int32_t id14;              /* +0x14 -> r8d @0x14085e479 */
    int32_t id18;              /* +0x18 -> r9d @0x14085e475 */
    int32_t id1c;              /* +0x1c -> stack20 @0x14085e46e */
    int32_t id20;              /* +0x20 -> stack28 @0x14085e467 */
} pw_f_c2s_request_hook_fish;
typedef struct pw_f_c2s_request_snap_rope {
    void* vtable;              /* +0x00 vt 0x140b5dec8 slot0 0x140234c60 */
    uint64_t subtype;          /* +0x08 = 0x6f (alloc 0x28) */
    int32_t id10;              /* +0x10 -> vehicle lookup 0x14054c8a0 @0x14085e57a + maker r8d @0x14085e538 */
    int32_t id14;              /* +0x14 -> bound check vs count @0x14085e5af + maker r9d @0x14085e534 */
    uint64_t pair18;           /* +0x18 double -> stack pair @0x14085e4ff + value copy via 0x1404acb20 @0x14085e5d3 */
    int32_t id20;              /* +0x20 -> stack pair dword @0x14085e50c */
    uint8_t  b24;              /* +0x24 -> stack byte @0x14085e524 + apply gate cmpb $0 @0x14085e569 (local-apply flag) */
} pw_f_c2s_request_snap_rope;
typedef struct pw_f_c2s_request_load_fish {
    void* vtable;              /* +0x00 vt 0x140b5c5d8 slot0 0x140233ea0 */
    uint64_t subtype;          /* +0x08 = 0x70 (alloc 0x48) */
    int32_t id10;              /* +0x10 -> maker r8d @0x14085e6b4 */
    int32_t id14;              /* +0x14 -> maker r9d @0x14085e6b0 */
    uint64_t pair18;           /* +0x18 double -> stack pair @0x14085e66f */
    int32_t id20;              /* +0x20 -> stack pair dword @0x14085e67c */
    int32_t id24;              /* +0x24 -> stack30 dword @0x14085e69d (rbx = lea [req+0x28] is stack28 ptr) */
    uint8_t  b44;              /* +0x44 -> stack38 byte @0x14085e690 */
} pw_f_c2s_request_load_fish;
typedef struct pw_f_s2c_sync_creature_state {
    void* vtable;              /* +0x00 vt 0x140b608f0 slot0 0x140226510 */
    uint64_t subtype;          /* +0x08 = 0xab (alloc 0x48) */
    int32_t id10;              /* +0x10 = req[+0x14] @0x14085ce1a */
    int32_t id14;              /* +0x14 = [rdi+0x3c8] @0x14085ce13 */
    int32_t id18;              /* +0x18 = [rdi+0x43c] @0x14085ce0c */
    uint64_t block20[3];       /* +0x20 0x18B from stack @0x14085cdaf; +0x38..+0x44 stack dwords */
} pw_f_s2c_sync_creature_state;
typedef struct pw_f_s2c_sync_tree_velocity {
    void* vtable;              /* +0x00 vt 0x140b99678 slot0 0x140226980 (shared) */
    uint64_t subtype;          /* +0x08 = 0xae (alloc 0x20) */
    int32_t id10;              /* +0x10 = req[+0x10] */
    uint64_t pair18;           /* +0x18 from 0x14019b450 copy (src [match+0x98]) */
} pw_f_s2c_sync_tree_velocity;
typedef struct pw_f_s2c_update_object {
    void* vtable;              /* +0x00 vt 0x140b938d8 slot0 0x14021ffa0 (shared) */
    uint64_t subtype;          /* +0x08 = 0x4e (alloc 0x28) */
} pw_f_s2c_update_object;
typedef struct pw_f_s2c_update_drill_rod_constraints {
    void* vtable;              /* +0x00 vt 0x140b10fd0 slot0 0x140226a10 */
    uint64_t subtype;          /* +0x08 = 0xb0 (alloc 0x28) */
} pw_f_s2c_update_drill_rod_constraints;
typedef struct pw_f_s2c_snap_rope {
    void* vtable;              /* +0x00 vt 0x140b06640 slot0 0x140226bd0 */
    uint64_t subtype;          /* +0x08 = 0xb8 (alloc 0x30) */
    uint16_t peer10;           /* +0x10 (u16) envelope sender @0x14085e53c */
    int32_t id14;              /* +0x14 = req[+0x10] @0x14085e538 */
    int32_t id18;              /* +0x18 = req[+0x14] @0x14085e534 */
    uint64_t pair20;           /* +0x20 stack pair ptr block (pair from req+0x18/+0x20) */
    uint8_t  b28;              /* stack byte from req[+0x24] @0x14085e520 */
} pw_f_s2c_snap_rope;
typedef struct pw_f_s2c_hook_fish {
    void* vtable;              /* +0x00 vt 0x140ba4b90 slot0 0x1402287d0 */
    uint64_t subtype;          /* +0x08 = 0xb4 (alloc 0x30) */
    int32_t id10;              /* +0x10 (maker edx = req[+0x10]) */
    int32_t id14;              /* +0x14 (r8d = req[+0x14]) */
    int32_t id18;              /* +0x18 (r9d = req[+0x18]) */
} pw_f_s2c_hook_fish;
typedef struct pw_f_s2c_set_fishing_state {
    void* vtable;              /* +0x00 vt 0x140b627b0 slot0 0x1402288e0 (shared) */
    uint64_t subtype;          /* +0x08 = 0xb5 (alloc 0x20) */
    int32_t id10;              /* +0x10 (edx = [rdi+0x98] resolved object id) */
    int32_t id14;              /* +0x14 (r8d = req[+0x10]) */
} pw_f_s2c_set_fishing_state;
typedef struct pw_f_s2c_load_fish {
    void* vtable;              /* +0x00 vt 0x140b6e838 slot0 0x140225610 */
    uint64_t subtype;          /* +0x08 = 0xc2 (alloc 0x48) */
    uint16_t peer10;           /* +0x10 (u16) envelope sender @0x14085e6b8 */
    int32_t id14;              /* +0x14 = req[+0x10] */
    int32_t id18;              /* +0x18 = req[+0x14] */
} pw_f_s2c_load_fish;
typedef struct pw_f_0x69_constraint_elem {
    double  d0;                /* constraint elem +0x00 (0x18B block via 0x1408cc230) */
    int32_t c04;               /* +0x04 = [r14+4] in 0x63 record (adopted shape) */
    double  d8;                /* +0x08 stretched-copy lane in 0x69 @0x14085d3dc */
    int32_t i10;               /* +0x10 wid field (i10 in 0x69 @0x14085d3ee) */
    uint8_t b14;               /* +0x14 flag byte (0/1 via comisd branches @0x14085d505/510) */
} pw_f_0x69_constraint_elem;

/* session125: host dispatcher 0x44-0x4c run (s2c shapes; c2s wire in PROGRESS-F s125) */
typedef struct pw_f_s2c_set_parachute_open {
    void* vtable;              /* +0x00 vt 0x140b5d080 slot0 0x14021e9a0 */
    uint64_t subtype;          /* +0x08 = 0x21 (alloc 0x18) */
    uint16_t peer10;           /* +0x10 (u16) envelope sender @0x14085a92f */
    uint8_t flag12;            /* +0x12 byte[req+0x10] @0x14085a92a */
} pw_f_s2c_set_parachute_open;
typedef struct pw_f_s2c_set_wind_direction_stepping {
    void* vtable;              /* +0x00 vt 0x140b8cbd8 slot0 0x140220640 (shared w/ c2s 0x4a) */
    uint64_t subtype;          /* +0x08 = 0x8a (alloc 0x18) */
    uint8_t flag10;            /* +0x10 byte[req+0x10] @0x14085888a */
} pw_f_s2c_set_wind_direction_stepping;
typedef struct pw_f_s2c_set_wind_direction {
    void* vtable;              /* +0x00 vt 0x140b4e500 slot0 0x14021de90 (shared w/ c2s 0x49) */
    uint64_t subtype;          /* +0x08 = 0x89 */
    float dir10;               /* +0x10 float[req+0x10] @0x14085893a (verbatim, no clamp) */
} pw_f_s2c_set_wind_direction;
typedef struct pw_f_s2c_set_daylight_hours {
    void* vtable;              /* +0x00 vt 0x140b6d2d8 slot0 0x14021de90 (shared w/ c2s 0x4b) */
    uint64_t subtype;          /* +0x08 = 0x8c (alloc 0x18) */
    int32_t hours10;           /* +0x10 dword[req+0x10] @0x1408589ea */
} pw_f_s2c_set_daylight_hours;
typedef struct pw_f_s2c_sync_creative_menu_settings {
    void* vtable;              /* +0x00 vt 0x140b11278 slot0 0x140223050 */
    uint64_t subtype;          /* +0x08 = 0x88 (alloc, zero qwords +0x10..+0x28, byte +0x30) */
    uint8_t b10;               /* +0x10 (edx byte lane) */
    uint8_t b18;               /* +0x18 (r8/stack byte lane) */
    uint8_t b20;               /* +0x20 (r9/stack byte lane) */
} pw_f_s2c_sync_creative_menu_settings;
typedef struct pw_f_s2c_set_inventory_item {
    void* vtable;              /* +0x00 vt 0x140b76548 slot0 0x140225020 */
    uint64_t subtype;          /* +0x08 = 0x26 (alloc 0x38; defaults dword[+0x24]=0xffffff00, byte[+0x28]=0xff) */
    int32_t item10;            /* +0x10 = req[+0x10] */
    int32_t slot14;            /* +0x14 = req[+0x14] */
    /* +0x18: 0x18B pair from &req[+0x18] (maker 0x14022fe80) */
} pw_f_s2c_set_inventory_item;
/* session126: host dispatcher 0x4d-0x58 run (s2c shapes; c2s wire in PROGRESS-F s126) */
typedef struct pw_f_s2c_set_active_inventory_slot {
    void* vtable;              /* +0x00 vt 0x140b5dc28 slot0 0x14021fde0 */
    uint64_t subtype;          /* +0x08 = 0x27 (alloc 0x18, maker 0x14022ff70) */
    int32_t id10;              /* +0x10 edx = [obj+0x98] in host case 0x50 */
    int32_t slot14;            /* +0x14 r8d = [req+0x10] */
} pw_f_s2c_set_active_inventory_slot;
typedef struct pw_f_s2c_use_rope_hook {
    void* vtable;              /* +0x00 vt 0x140b7ec50 slot0 0x140225440 */
    uint64_t subtype;          /* +0x08 = 0x22 (alloc 0x58, maker 0x140230250) */
    uint16_t env10;            /* +0x10 edx = (u16)envelope word */
    int32_t id14;              /* +0x14 r8d */
    int32_t id18;              /* +0x18 r9d */
    double pos1c;              /* +0x1c pair1 +0x00 */
    int32_t x24;               /* +0x24 pair1 +0x08 */
    int32_t m28;               /* +0x28 stack dword */
    /* +0x2c: pair2 0x18B (movups/movsd/dword from stack30 ptr) */
    /* +0x38 default 0xffffff00, +0x3c default 0xff (then overwritten by pair2 tail) */
    /* +0x44 dword, +0x48 byte, +0x4c..+0x54 floats triple from stack40 ptr */
} pw_f_s2c_use_rope_hook;
typedef struct pw_f_s2c_reload_ammo_belt {
    void* vtable;              /* +0x00 vt 0x140b6b558 slot0 0x140225610 */
    uint64_t subtype;          /* +0x08 = 0x23 (alloc 0x50, maker 0x1402303a0) */
    uint16_t env10;            /* +0x10 edx = (u16)envelope word */
    int32_t id14;              /* +0x14 r8d */
    int32_t id18;              /* +0x18 r9d */
    double pos1c;              /* +0x1c pair1 +0x00 */
    int32_t x24;               /* +0x24 pair1 +0x08 */
    int32_t m28;               /* +0x28 stack dword */
    /* +0x2c: pair2 0x18B, +0x38 default 0xffffff00, +0x3c default 0xff, +0x44 dword, +0x48 byte */
} pw_f_s2c_reload_ammo_belt;
typedef struct pw_f_s2c_load_coal {
    void* vtable;              /* +0x00 vt 0x140bae8b0 slot0 0x140225610 */
    uint64_t subtype;          /* +0x08 = 0x24 (alloc 0x50, maker 0x1402304d0) */
    uint16_t env10;            /* +0x10 edx = (u16)envelope word */
    int32_t id14;              /* +0x14 r8d */
    int32_t id18;              /* +0x18 r9d */
    double pos1c;              /* +0x1c pair1 +0x00 */
    int32_t x24;               /* +0x24 pair1 +0x08 */
    int32_t m28;               /* +0x28 stack dword */
    /* +0x2c: pair2 0x18B, +0x38 default 0xffffff00, +0x3c default 0xff, +0x44 dword, +0x48 byte */
} pw_f_s2c_load_coal;
typedef struct pw_f_s2c_set_manual_door {
    void* vtable;              /* +0x00 vt 0x140b823a0 slot0 0x1402257f0 */
    uint64_t subtype;          /* +0x08 = 0x92 (alloc 0x30, maker 0x140230600) */
    uint16_t env10;            /* +0x10 edx = (u16)envelope word */
    int32_t id14;              /* +0x14 r8d */
    int32_t id18;              /* +0x18 r9d */
    double pos1c;              /* +0x1c pair1 +0x00 */
    int32_t x24;               /* +0x24 pair1 +0x08 */
    uint16_t b28;              /* +0x28 byte stack28 (u16 store, high byte zero-init) */
    uint8_t b29;             /* +0x29 byte stack30 */
} pw_f_s2c_set_manual_door;
typedef struct pw_f_s2c_launch_flare {
    void* vtable;              /* +0x00 vt 0x140ba36a0 slot0 0x140225a10 */
    uint64_t subtype;          /* +0x08 = 0x93 (alloc 0x38, maker 0x1402306f0) */
    double pos10;              /* +0x10 pair_rdx +0x00 */
    double pos18;              /* +0x18 pair_rdx +0x08 */
    double pos20;              /* +0x20 pair_rdx +0x10 */
    int32_t x28;               /* +0x28 triple_r8 +0x00 */
    int32_t x2c;               /* +0x2c triple_r8 +0x04 */
    int32_t x30;               /* +0x30 triple_r8 +0x08 */
    float f34;                 /* +0x34 xmm3 (host 0x57 float[req+0x34]) @0x14023077b */
} pw_f_s2c_launch_flare;

/* session127: host dispatcher 0x59/0x5a gap closed (c2s wire + s2c shape) */
typedef struct pw_f_c2s_map_vehicle_pressed {
    void* vtable;              /* +0x00 0x140b91748, slot0 0x14021de90 */
    int64_t subtype;           /* +0x08 = 0x59 */
    int32_t vehicle_id;        /* +0x10 request vehicle id (fn78b7b0 reads [req+0x10]; pair @+0x18, doubles @+0x28/+0x38 tile transform) */
} pw_f_c2s_map_vehicle_pressed;

typedef struct pw_f_c2s_damage_player {
    void* vtable;              /* +0x00 0x140ba9e48, slot0 0x14021de90 */
    int64_t subtype;           /* +0x08 = 0x5a */
    float damage;              /* +0x10 float subtracted from sender record [rec+0x3f4] @0x14085ba92 */
} pw_f_c2s_damage_player;

typedef struct pw_f_s2c_set_map_vehicle_popup {
    void* vtable;              /* +0x00 0x140b6c840, slot0 0x14021de90 */
    int64_t subtype;           /* +0x08 = 0x94 */
    int32_t count;             /* +0x10 collected popup-vehicle count (maker edx verbatim); 0 = clear leg */
} pw_f_s2c_set_map_vehicle_popup;

/* session128: 0x59 validity helper 0x140186000 (OBB overlap test) */
typedef struct pw_f_transform_matrix_3x4d {
    double m[12];              /* +0x00..+0x58 rotation/scale doubles (3 vec3 rows) */
    double tx;                 /* +0x60 translation x */
    double ty;                 /* +0x68 translation y */
    double tz;                 /* +0x70 translation z */
} pw_f_transform_matrix_3x4d;
typedef struct pw_f_obb_axis_test_ctx {
    float* prime0;             /* +0x00 primed A X axis (ctx-0x30 build @0x14018633e) */
    float* prime1;             /* +0x08 primed A Y axis */
    struct pw_f_transform_matrix_3x4d* mat_a; /* +0x10 rcx matrix A */
    float* prime3;             /* +0x18 primed A Z axis */
    float* prime4;             /* +0x20 primed B X axis */
    float* prime5;             /* +0x28 primed B Y axis */
    struct pw_f_transform_matrix_3x4d* mat_b; /* +0x30 rdx matrix B */
    float* prime7;             /* +0x38 primed B Z axis */
    float* prime8;             /* +0x40 primed B W / extra axis */
} pw_f_obb_axis_test_ctx;

/* session129: client receive of s2c 0x94 + bounds accumulator 0x1404c1c90 */
typedef struct pw_f_stream_single_int32 {
    void* buf;                 /* +0x00 (unused by 0x14021de90 read) */
    void* cursor;              /* +0x08 advanced +-4 */
    uint32_t remaining;        /* +0x10 read/write guard <4 */
    uint8_t pad14;             /* +0x14 dirflag: 0=read stream->obj, !=0=write obj->stream */
} pw_f_stream_single_int32;
typedef struct pw_f_bounds3d_accum {
    double mn[3];              /* +0x00/+0x08/+0x10 seeded +DBL_MAX */
    double mx[3];              /* +0x18/+0x20/+0x28 seeded -DBL_MAX */
} pw_f_bounds3d_accum;

/* session130: OBB corner transform bounds (0x140185020) + map pending-code producer (0x1406b0d50 leg idx26) */
typedef struct pw_f_bounds3d_corners_input {
    double mn[3];              /* +0x00/+0x08/+0x10 extents min x/y/z (r8 arg) */
    double mx[3];              /* +0x18/+0x20/+0x28 extents max x/y/z */
} pw_f_bounds3d_corners_input;
/* pw_f_bounds3d_accum (session129) is the output shape: mn[3]@+0x00, mx[3]@+0x18. */
/* c2s 0x59 legit producer (0x1406b0d50 idx26 @0x1406b1bf2): alloc 0x18, subtype 0x59,
   vt 0x140b91748, +0x10 = dword [map_obj+0xd0] verbatim; +0x18/+0x28/+0x38 lanes
   never written by legit producer (factory zero per session127). No pw_f_c2s_0x59
   struct minted (single-dword payload; codec 0x14021de90 session129). */

/* session131: respawn_player / character-health host cases 0x36-0x39 (0x140855e20) */
typedef struct pw_f_c2s_respawn_player {
    void* vtable;              /* +0x00 0x140b786a8, slot0 0x14008fce0 (ret-only, payloadless) */
    int64_t subtype;           /* +0x08 = 0x36; no payload fields (alloc 0x10) */
} pw_f_c2s_respawn_player;
typedef struct pw_f_c2s_notify_dead {
    void* vtable;              /* +0x00 0x140b07e40, slot0 0x14008fce0 (ret-only, payloadless) */
    int64_t subtype;           /* +0x08 = 0x37; no payload fields (alloc 0x10) */
} pw_f_c2s_notify_dead;
typedef struct pw_f_c2s_recover_character {
    void* vtable;              /* +0x00 0x140b64af0, slot0 0x140221180 */
    int64_t subtype;           /* +0x08 = 0x38 */
    int32_t character_id;      /* +0x10 [req+0x10] -> broadcast stack20 @0x140859630 */
    float amount;              /* +0x14 [req+0x14] -> broadcast stack28 @0x140859625 */
    uint8_t flag;              /* +0x18 [rax+0x18] envelope-holder byte -> broadcast stack30 @0x14085961d */
} pw_f_c2s_recover_character;
typedef struct pw_f_c2s_sync_character_health {
    void* vtable;              /* +0x00 0x140b73ba8, slot0 0x140222140 */
    int64_t subtype;           /* +0x08 = 0x39 */
    int32_t character_id;      /* +0x10 [req+0x10] -> broadcast r8d @0x14085967f */
    uint8_t flag;              /* +0x14 [req+0x14] -> broadcast r9b @0x14085967a */
    float f18;                 /* +0x18 [req+0x18] -> stack20 @0x14085966f */
    int32_t item;              /* +0x1c [rax+0x1c] -> stack28 @0x140859668 */
    float f20;                 /* +0x20 [rax+0x20] -> stack30 @0x14085965d */
    float f24;                 /* +0x24 [rax+0x24] -> stack38 @0x140859652 */
} pw_f_c2s_sync_character_health;
/* host apply 0x14078a0d0 (0x36 tail): sender peer record [peer+0x98] receives
   best spawn point doubles at +0x70/+0x78/+0x80; peer obj +0x18/+0x20/+0x28
   mirror + dword +0x38 = 0x3c. s2c fan-out subtype 0x63 alloc 0x30 (E s53). */

/* session132: c2s 0x36-0x39 legit producers + s2c 0x63-0x67 clients.
   Wire sizes: c2s 0x36/0x37 payloadless alloc 0x10 slot0 ret-only;
   c2s 0x38 alloc 0x20 payload 9B ({i32@+0x10,f32@+0x14,u8@+0x18});
   c2s 0x39 alloc 0x28 payload 0x18 ({i32@+0x10,u8@+0x14,f32@+0x18,
   i32@+0x1c,f32@+0x20,f32@+0x24}, slot0 0x140222140 -- NOTE shared
   slot0 body with s2c sync_character_health vt 0x140b930c0; field
   order identical, direction distinguished by factory/dispatcher).
   s2c 0x63 respawn alloc 0x30 payload 26B ({u16@+0x10,24B@+0x18});
   s2c 0x64 kill alloc 0x18 payload 4B ({i32@+0x10});
   s2c 0x65 recover alloc 0x20 payload 9B;
   s2c 0x67 health alloc 0x28 payload 0x18. */
typedef struct pw_f_c2s_recover_character_wire {
    void* vtable;              /* +0x00 0x140b64af0, slot0 0x140221180 */
    int64_t subtype;           /* +0x08 = 0x38 */
    int32_t character_id;      /* +0x10 legit: [elem+0x98] own id (item-interaction leg @0x14076b185, amount 30.0/50.0; vitals leg maker edx=[sub+0x98]) */
    float amount;              /* +0x14 */
    uint8_t flag;              /* +0x18 */
} pw_f_c2s_recover_character_wire;
typedef struct pw_f_c2s_sync_character_health_wire {
    void* vtable;              /* +0x00 0x140b73ba8, slot0 0x140222140 */
    int64_t subtype;           /* +0x08 = 0x39 */
    int32_t character_id;      /* +0x10 legit: [elem+0x98] @0x14077f266 (sole builder) */
    uint8_t flag;              /* +0x14 legit: const 1 @0x14077f269 */
    float health;              /* +0x18 [elem+0x3f4] @0x14077f26d */
    int32_t item;              /* +0x1c legit: 0 @0x14077f272 */
    float f20;                 /* +0x20 legit: host broadcasts verbatim; sole builder leaves 0 */
    float f24;                 /* +0x24 legit: 0 */
} pw_f_c2s_sync_character_health_wire;
typedef struct pw_f_s2c_respawn_character {
    void* vtable;              /* +0x00 0x140ae9988, slot0 0x140221cc0 */
    int64_t subtype;           /* +0x08 = 0x63 */
    uint16_t peer_id;          /* +0x10 sender u16 */
    uint8_t pad0[6];           /* +0x12..0x17 (unwritten by inline producer) */
    double spawn_point[3];     /* +0x18..0x2f (24B block, slot0 guarded) */
} pw_f_s2c_respawn_character;
/* Client char record (ring elem, key [elem+0x98]) field offsets proven by
   stores in 0x14077e920/0x14077f7e0 (no full struct minted -- record is
   large/shared with host; cites only): +0x90 holder ptr, +0x98 id dword,
   +0x128 self-byte, +0x3f4 health float, +0x3f5 byte, +0x400 regen float,
   +0x404/+0x408 floats, +0x418 dword timer, +0x41c flag byte, +0x424 dword,
   +0x42c u16 peer id, +0x4d8 gate byte. */

/* session133: damage-integration legs + item-recover legit conditions +
   inventory-slot/vec3 helpers. Char record fields cited only (no full struct):
   +0x90 holder ptr, +0x98 id, +0x3f4 health f32, +0x3f5 byte,
   +0x3f8 f32 (heal-cap compare @0x14076b316), +0x400 regen f32,
   +0x404 f32 (leg C target), +0x418 timer dword, +0x4d8 gate byte.
   Holder/body fields: [body+0x258] char-logic ptr (+0x364 type dword,
   +0x128 dword), [body+0x288] dword, [body+0x2448] byte,
   [body+0x6f0]/[body+0x6f8] f32 accumulators, [body+0x208]/[body+0x228]. */
typedef struct pw_f_inventory_slot_1c {
    uint8_t pad0[0x0c];        /* +0x00..0x0b header (count/base words) */
    float x;                   /* +0x0c slot 0 vec3 lane (0x14026b870) */
    float y;                   /* +0x10 */
    float z;                   /* +0x14 */
    int32_t a;                 /* +0x18 */
    int32_t b;                 /* +0x1c (slot stride 0x1c; next slot addr) */
} pw_f_inventory_slot_1c;

/* session134: particle-spawn node + velocity-gated emitter ring (damage
   helper 0x14077f3d0 -> spawner 0x1403050c0 path). Node 0x90 allocated by
   0x14095ca68 in 0x140308c50 / 0x14077f3d0, attached via holder 0x10
   (0x1408ce210). Emitter record stride 0x60 in ring at [target+0x38]
   items / +0x40 cap / +0x44 base / +0x48 count / +0x50 accumulator /
   +0x58 counter; header [target] = emitter params (+0x14 rate, +0x20..34
   basis, +0x58/5c rand params, +0x61 gate byte, +0x64 dist float).
   Fields proven by stores in 0x1403050c0 full body (session134). */
typedef struct pw_f_particle_node_90 {
    void*    p00;              /* +0x00 zero-init */
    void*    p08;              /* +0x08 */
    void*    p10;              /* +0x10 */
    void*    p18;              /* +0x18 */
    void*    p20;              /* +0x20 */
    void*    p28;              /* +0x28 */
    void*    p30;              /* +0x30 str16 slot (free @ node+0x38 shape in release leg) */
    void*    str16_buf;        /* +0x38 */
    uint32_t str16_flags;      /* +0x40 */
    uint32_t pad44;            /* +0x44 */
    float    life;             /* +0x50 = 1.0f @0x140308cba / @0x14077f636 */
    uint8_t  pad54;            /* +0x54 */
    uint8_t  _p55[3];          /* +0x55..57 */
    int32_t  i58;              /* +0x58 */
    void*    p60;              /* +0x60 */
    void*    p68;              /* +0x68 */
    void*    p70;              /* +0x70 */
    void*    p78;              /* +0x78 */
    void*    p80;              /* +0x80 */
    void*    p88;              /* +0x88 */
};                             /* size 0x90 */
typedef struct pw_f_particle_holder_10 {
    void*    node;             /* +0x00 0x90 node ptr */
    int32_t  refcount;         /* +0x08 dec @0x1408ce25c; free on zero */
    uint32_t pad0c;            /* +0x0c */
};                             /* size 0x10 */
typedef struct pw_f_particle_emitter_rec_60 {
    double   pos[3];           /* +0x00..0x17 (0x140305328/333/33f) */
    double   off[3];           /* +0x18..0x2f vel-offset (0x1403053a9/b3/a6) */
    float    vel[3];           /* +0x38/3c/40 */
    float    life;             /* +0x44 = 1.0f */
    float    r48;              /* +0x48 rand-derived */
    float    r4c;              /* +0x4c rand-derived */
    float    r50;              /* +0x50 rand-derived */
    int32_t  pick54;           /* +0x54 via 0x140306660 */
    int32_t  pick58;           /* +0x58 via 0x140306660 */
    uint8_t  flag5c;           /* +0x5c = r13b (ring-full mark) */
    uint8_t  live5d;           /* +0x5d = 0 live / 1 expired-stamp */
    uint8_t  _p5e[2];          /* +0x5e..5f (stride pad to 0x60) */
};                             /* size 0x60 */

/* session135: pick-helper color8 + script-operators holder fields.
   pw_f_color8_pick: 4-byte RGBA written by 0x140306660 into out (r8)
   at [out+0..2] sum/clamp + [out+3]=0xff; spawner rec lanes +0x54/+0x58
   hold two such quads (first dword read @0x140305a08/1b + @0x140306075/88).
   pw_f_script_char_record fields (char records reached via holder
   [sim+0x38]+0x538 -> vcall slot0xf0/slot0xf8 -> [obj+0x258]/[obj+0x210]):
   +0x258/+0x210 char-logic ptr (health +0x3f4, cap +0x3f8, timer +0x418,
   byte +0x3f5, id +0x98 via [obj+0x98] on the rec wrapper). Holder class
   c_script_operators (vt 0x140b1d128, COL 0x140bd4cd8, TD 0x140cd4b48)
   embeds at sim+0x38 (ctor 0x1407a2a80 via 0x1407418a0); pointee at
   +0x538 class unproven -- fields below are offset-proven only. */
typedef struct pw_f_color8_pick {
    uint8_t r;                 /* +0x00 clamped sum */
    uint8_t g;                 /* +0x01 */
    uint8_t b;                 /* +0x02 */
    uint8_t a;                 /* +0x03 = 0xff */
} pw_f_color8_pick;
typedef struct pw_f_script_holder_fields {
    void*    f520;             /* +0x520 (zeroed @0x140741994; read @0x14078c8ba chain) */
    void*    f538;             /* +0x538 (zeroed @0x1407419a8; resolve holder in 0x76add0) */
    int32_t  f54c;             /* +0x54c = -1 init @0x1407419bc */
} pw_f_script_holder_fields;

/* session136: s2c 0x63 respawn apply + script-operators +0x538 holder.
   Char record (session132/133 +0x3f4 health, +0x3f8 cap, +0x400/404/408
   floats, +0x418 timer, +0x41c flag, +0x424, +0x98 id, +0x90 holder):
   0x14077e4f0 writes +0x3f4=100.0, +0x404=100.0, +0x408=15.0,
   +0x410=100.0 pair, +0x418=36000, +0x420=0. Holder c_script_operators
   (vt 0x140b1d128) +0x520/+0x538/+0x54c triple: ctor zeroes, sit-clear
   @0x140769389-97 zeroes, serializer-mode-pass assigns @0x140751629-630.
   Resolved object [obj+0x258]/[obj+0x210] both point to char records. */
typedef struct pw_f_char_record_respawn_fields {
    void*    holder90;         /* +0x90 [body] holder chain head */
    int32_t  id98;             /* +0x98 character id (binary-search key) */
    float    health3f4;        /* +0x3f4 = 100.0 @0x14077e57d */
    float    cap3f8;           /* +0x3f8 headroom cap (slot11 test) */
    float    f400;             /* +0x400 */
    float    f404;             /* +0x404 = 100.0 @0x14077e587 */
    float    f408;             /* +0x408 = 15.0 @0x14077e59c */
    void*    f410_pair;        /* +0x410 qword = 100.0 pair @0x14077e591 */
    int32_t  timer418;         /* +0x418 = 0x8ca0 (36000) @0x14077e5a6 */
    uint8_t  flag41c;          /* +0x41c (0x67 flag byte) */
    uint32_t pad420;           /* +0x420 = 0 @0x14077e576 */
    uint32_t pad424;           /* +0x424 (0x65 revive stamp sibling) */
} pw_f_char_record_respawn_fields;
typedef struct pw_f_script_holder_triple {
    void*    f520;             /* +0x520 target body (assign @0x140751629) */
    void*    f538;             /* +0x538 resolve holder (assign @0x140751630) */
    int32_t  f54c;             /* +0x54c = -1 default / assigned idx */
    void*    f540;             /* +0x540 zeroed when +0x538==0 @0x14075182e */
    int32_t  f548;             /* +0x548 zeroed with f540 @0x140751835 */
} pw_f_script_holder_triple;

/* session137: teleport helpers 0x1407818f0 (self) / 0x140781df0 (other).
   Both take point_r9 = 24B {double x,y,z} (movups+movsd @0x140781a44-54 /
   @0x140781f87-97) and copy it ABSOLUTELY (no subsd/addsd in either body)
   into slot0x128(body) + body+0x238..0x248 (other leg) / holder+0x70..0x80
   (self leg identity-matrix re-stamp @0x140781a82-b1 is self-only).
   Echo c2s 0x2f (vt 0x140af19f8, TD set_authoritative_transform, alloc
   0x48): self leg fields from holder qwords + point; other leg fields
   from point + body dwords +0x250/254. Body zero block +0x23b0..0x23ec
   + dword 0x101ff01 @+0x23f1 shared; [body+0x2448] gates echo+labels. */
typedef struct pw_f_teleport_point3d {
    double x;                  /* +0x00 ([r9+0]) */
    double y;                  /* +0x08 ([r9+8]) */
    double z;                  /* +0x10 ([r9+0x10]) */
} pw_f_teleport_point3d;
typedef struct pw_f_c2s_set_authoritative_transform_tail {
    uint64_t f10;              /* +0x10 self: holder+0x70 / other: point x bits */
    uint64_t f18;              /* +0x18 */
    uint64_t f20;              /* +0x20 */
    double   px28;             /* +0x28 point x */
    double   py30;             /* +0x30 point y (unpckhpd) */
    double   pz38;             /* +0x38 point z */
    int32_t  w40;              /* +0x40 other leg: [body+0x250]; self leg 0 */
    int32_t  w44;              /* +0x44 other leg: [body+0x254]; self leg pad */
} pw_f_c2s_set_authoritative_transform_tail;

/* session138: host c2s 0x2f set_authoritative_transform apply (closes
   session137 finding-4(vi) host-receive bound; codec/factory/validate
   adopted from F sessions99/100, host body re-walked this session).
   Dispatcher r12 = envelope sender record (0x14023f610 by [r9+0x10]
   u16); case @0x1408592c6 requires dword[r12+0x118]==2, qword[r12+0x98]
   !=0, dword[r12+0x38]==0; finite-validates request quat24 lanes
   +0x10 and +0x28 (0x1401e7ce0 DQ; fail -> shared drop @0x140856d2f);
   then copy24 request+0x10 -> sender+0x10 and +0x28 -> sender+0x18
   (0x140175e60), int32s +0x40/+0x44 -> sender+0x30/+0x34, and forces
   byte[sender+0x58]=1. No magnitude clamp; no rebroadcast in case. */
typedef struct pw_f_host_peer_authoritative_transform_58 {
    uint8_t pad00[0x10];          /* +0x00 */
    double vec0[3];               /* +0x10 authoritative vec (request +0x10) */
    double vec1[3];               /* +0x18 authoritative vec (request +0x28) */
    int32_t w30;                  /* +0x30 (request +0x40) */
    int32_t w34;                  /* +0x34 (request +0x44) */
    uint8_t pad38[0x20];          /* +0x38..0x57 (dword+0x38 gate field within) */
    uint8_t present58;            /* +0x58 forced 1 on valid 0x2f */
    uint8_t pad59[0xBF];          /* +0x59..0x117 */
    int32_t state118;             /* +0x118 must == 2 (gate @0x1408592c6) */
} pw_f_host_peer_authoritative_transform_58;

/* session139: sender-record resolvers (ring1/ring2 twins) + peer-transform
   relay producer window inside game_state_fixed_step (closes session138
   finding-4(ii)/(iii) resolver + producer-cadence bounds).
   Resolver 0x14023f610 (ring1) / 0x14023f660 (ring2): NO .pdata owner;
   linear divl scan for (u16)[elem+0x80]==key, else NULL. Producer
   @0x14086bd24-@0x14086c126 (inside .pdata owner 0x14086a4c0-0x14086cf9a):
   nested ring1 loops (outer recipient r13 / inner subject r14); subtype5
   set_net_stats (vt 0x140b76530), subtype 0xb set_peer_transform
   (vt 0x140b4b478, gated dword[subject+0x118]==2 + qword[subject+0x98]!=0
   + byte[subject+0x58]!=0), subtype 0xc set_animation_state
   (vt 0x140b4c920); all pushed only to recipient [r13+0x108]+0x18 ring;
   r9b==0 skips both relay producers. Client receivers: s2c 0xb
   @0x1408634f4 finite-validate + copy24 (session99), s2c 0xc
   @0x1408635d7 five setters (session109/132). */
typedef struct pw_f_peer_ring_header_1c0 {
    void*    items;             /* +0x00 (owner+0x1c0 ring1 / +0x1d8 ring2) */
    int32_t  cap;               /* +0x08 divisor (cap logged in divl) */
    int32_t  head;              /* +0x0c ring head index */
    int32_t  count;             /* +0x10 live count (scan bound) */
    uint8_t  _pad14[0x04];
} pw_f_peer_ring_header_1c0;
typedef struct pw_f_s2c_set_peer_transform_38 {
    void*    vtable;            /* +0x00 0x140b4b478 (COL 0x140be7a68) */
    int32_t  subtype;           /* +0x08 = 0xb */
    uint8_t  _pad0c[0x04];
    double   vec0[3];           /* +0x10 subject qwords +0/+8/+0x10 verbatim */
    uint16_t peer_id28;         /* +0x28 [subject+0x80] (wire-first field) */
    uint8_t  _pad2a[0x02];
    int32_t  w2c;               /* +0x2c [subject+0x30] */
    int32_t  w30;               /* +0x30 [subject+0x34] */
    uint8_t  _pad34[0x04];
} pw_f_s2c_set_peer_transform_38;
typedef struct pw_f_s2c_set_net_stats_30 {
    void*    vtable;            /* +0x00 0x140b76530 (COL 0x140bd8b40) */
    int32_t  subtype;           /* +0x08 = 5 */
    uint8_t  _pad0c[0x04];
    int32_t  tick10;            /* +0x10 [game+0xce55c] (ctor 0x3c / tickmain write) */
    uint16_t peer_id14;         /* +0x14 [subject+0x80] */
    uint8_t  _pad16[0x02];
    int32_t  f18;               /* +0x18 [rebuild+0xa4] */
    int32_t  f1c;               /* +0x1c [subject+0xa8] */
    int32_t  f20;               /* +0x20 [subject+0xac] */
    int32_t  f24;               /* +0x24 [subject+0xb0] */
    int32_t  f28;               /* +0x28 [subject+0xb4] */
    int32_t  f2c;               /* +0x2c [subject+0x138] (latched @0x14086be0f) */
} pw_f_s2c_set_net_stats_30;
typedef struct pw_f_s2c_set_animation_state_20 {
    void*    vtable;            /* +0x00 0x140b4c920 (COL 0x140bf6288) */
    int32_t  subtype;           /* +0x08 = 0xc */
    uint8_t  _pad0c[0x04];
    uint16_t peer_id10;         /* +0x10 [subject+0x80] */
    uint16_t f12;               /* +0x12 [rebuild+0x60] */
    uint16_t f14;               /* +0x14 [rebuild+0x62] */
    uint8_t  b16;               /* +0x16 [subject+0x64] */
    uint8_t  b17;               /* +0x17 [subject+0x65] */
    uint8_t  b18;               /* +0x18 [subject+0x66] */
    uint8_t  b19;               /* +0x19 [subject+0x67] */
    uint8_t  _pad1a[0x06];
} pw_f_s2c_set_animation_state_20;

/* session140: relay cadence flags inside game_state_fixed_step
   (0x14086a4c0) -- both LOCAL counters, NOT caller args (closes
   session139 finding-4(ii) r9b + mirror-flag bounds).
   net_stats flag: game+0xce3d4 incl per fixed-step @0x14086bcdc;
   >0xf (16th call) -> [rbp-0x7f]=1 + ce3d4=0 @0x14086bceb-f4;
   test r9b je 0x14086bf41 @0x14086bd8f-92 gates net_stats leg ONLY.
   mirror flag: game+0xce570 incl @0x14086bcff; >= game+0xce574
   (ctor 10 @0x14089999a) -> [rbp-0x80]=1 + ce570=0 @0x14086bd06-1a;
   cmp [rbp-0x80] je skip @0x14086bf4a-4e gates peer_transform +
   anim_state legs. r15 two lives: early r15=r8 arg3 @0x14086a512
   ([r15+0x4fe0] @0x14086a55d) vs late r15=game @0x14086b1f6.
   Producer subject ptr [rbp+0x30]=r14 @0x14086bd8b -- net_stats
   +0xa4 and anim +0x60/+0x62 are SUBJECT fields (session139
   rebuild gloss corrected). */
typedef struct pw_f_fixedstep_relay_cadence {
    int32_t  ce3d4_count;      /* +0xce3d4 net_stats 1-in-16 counter */
    int32_t  ce570_count;      /* +0xce570 mirror 1-in-ce574 counter */
    int32_t  ce574_period;     /* +0xce574 default 0xa (ctor @0x14089999a) */
    int32_t  ce55c_fps;        /* +0xce55c tickmain FPS echo (1000/avg-dt) */
} pw_f_fixedstep_relay_cadence;

/* session140: peer-ring maintenance (closes session139 finding-4(i)
   resolver caller-invariant bound for traced writers).
   Ring190 (api+0x190) push 0x14023f930: grow max(2cap,0x20) before
   store; remove 0x14023fba0 swap-remove + dtor/free. Ring1
   (api+0x1c0) push in 0x140852eb0 @0x140852f04-f4b (grow before
   store); remove identity shift-down in 0x14023fba0. Ring2
   (api+0x1d8) push 0x14023fa20 (count==0 allocs direct, no div);
   remove 0x14023fe40 swap-remove. All writers keep cap>0 when
   count>0 (grow-before-store, free+zero at count==0) -- resolver
   div-by-cap and producer null-elem deref unreachable via traced
   writers; invariant rests on push/remove discipline, not checks. */
typedef struct pw_f_peer_ring_headers_api {
    void*    ring190_items;    /* +0x190 api peer ring (0x14023f930) */
    int32_t  ring190_cap;      /* +0x198 */
    int32_t  ring190_head;     /* +0x19c */
    int32_t  ring190_count;    /* +0x1a0 */
    void*    ring1_items;      /* +0x1c0 loaded-peer ring (0x140852eb0) */
    int32_t  ring1_cap;        /* +0x1c8 */
    int32_t  ring1_head;       /* +0x1cc */
    int32_t  ring1_count;      /* +0x1d0 */
    void*    ring2_items;      /* +0x1d8 remote-player ring (0x14023fa20) */
    int32_t  ring2_cap;        /* +0x1e0 */
    int32_t  ring2_head;       /* +0x1e4 */
    int32_t  ring2_count;      /* +0x1e8 */
} pw_f_peer_ring_headers_api;

/* session141: teardown elem-free completeness (0x14023ff80 body) */
typedef struct pw_f_ring190_elem_1a8 {
    uint8_t  pad_00_7f[0x80];
    uint16_t peer_id;             /* +0x80 u16 key */
    uint8_t  pad_82_187[0x106];
    void*    field_188;           /* +0x188 unproven (NOT [peer+0x98]; distinct lane) */
    uint8_t  pad_190_1a7[0x20];
} pw_f_ring190_elem_1a8;         /* size 0x1a8 */

typedef struct pw_f_ring2_elem_c0 {
    uint8_t  pad_00_77[0x78];
    uint8_t  subobj_78[0x10];     /* +0x78 subobject; [elem+0x80] key lives inside it; eca40(+0x78,0) */
    void*    name_ptr;            /* +0x88 */
    void*    field_90_zeroed;     /* +0x90 zeroed on name free */
    uint8_t  pad_98_bb[0x28];
    uint8_t  flag_a1;             /* +0xa1 (session140 ring2 push) */
    uint8_t  flag_a2;             /* +0xa2 */
    uint8_t  flag_a3;             /* +0xa3 */
    uint8_t  pad_a4_bf[0x1c];
} pw_f_ring2_elem_c0;            /* size 0xc0 */

/* session142: peer-record + holder frees (0x1408df350 / 0x1408eca40) */
typedef struct __attribute__((packed)) pw_f_peer_record_teardown {
    uint8_t  pad_00_77[0x78];
    void*    holder_78;          /* +0x78 refcounted holder handle {ptr+0,refcnt+8}; eca40(rec+0x78,0) tail @0x1408df4d3 */
    uint16_t peer_id_80;         /* +0x80 u16 key (inside holder lane block; cf. ring2 elem) */
    uint8_t  pad_82_87[6];
    void*    name_ptr_88;        /* +0x88 freed by df350 @0x1408df4bb-c7 */
    void*    field_90_zeroed;    /* +0x90 zeroed on name free */
    void*    char_rec_98;        /* +0x98 NEVER referenced by df350 (zero refs, grep) -- NOT freed here */
    uint8_t  pad_a0_bf[0x20];
    void*    ring_c0_items;      /* +0xc0 ring hdr (0x8d3f20 clear + bucket free) */
    int32_t  ring_c0_cap;        /* +0xc8 */
    int32_t  ring_c0_head;       /* +0xcc (zeroed @0x1408df4b2 via +0x0c) */
    int32_t  ring_c0_count;      /* +0xd0 */
    uint8_t  pad_c0_gap[4];      /* +0xd4 gap to next ring hdr */
    void*    ring_d8_items;      /* +0xd8 ring hdr (0x8d3f20 clear + bucket free) */
    int32_t  ring_d8_cap;        /* +0xe0 */
    int32_t  ring_d8_head;       /* +0xe4 */
    int32_t  ring_d8_count;      /* +0xe8 */
    uint8_t  pad_d8_gap[4];      /* +0xec gap to next ring hdr */
    void*    ring_f0_items;      /* +0xf0 ring hdr (0x8d3f20 clear + bucket free) */
    int32_t  ring_f0_cap;        /* +0xf8 */
    int32_t  ring_f0_head;       /* +0xfc */
    int32_t  ring_f0_count;      /* +0x100 */
    uint8_t  pad_f0_gap[4];      /* +0x104 gap */
    uint8_t  pad_108_147[0x40];
    void*    ring148_items;      /* +0x148 0x20-stride queued-pair ring (df350 loop @0x1408df3b0) */
    int32_t  ring148_cap;        /* +0x150 */
    int32_t  ring148_head;       /* +0x154 */
    int32_t  ring148_count;      /* +0x158 */
    uint8_t  pad_15c_16f[0x14];
    void*    str170_ptr;         /* +0x170 string freed when cap dword[+0x178]!=0 @0x1408df373-82 */
    int32_t  str170_cap;         /* +0x178 */
    int32_t  str170_head;        /* +0x17c zeroed @0x1408df394 */
    uint8_t  pad_180_187[8];
    void*    ring188_items;      /* +0x188 0x20-stride ring cleared by 0x1408d3c20(rec+0x188) */
    int32_t  ring188_cap;        /* +0x190 */
    int32_t  ring188_head;       /* +0x194 */
    int32_t  ring188_count;      /* +0x198 (qword @0x14023f869 ctor) */
    uint8_t  pad_19c_1a7[0xc];
} pw_f_peer_record_teardown; /* size 0x1a8 (caller sized-free) */

typedef struct pw_f_holder_pair_eca40 {
    void*    obj;                /* holder+0: {0x70 obj ptr} in 0x10 holder */
    int32_t  refcnt;             /* holder+8 dec @0x1408eca6b / inc on assign @0x1408ecaff */
} pw_f_holder_pair_eca40;            /* holder alloc 0x10; obj alloc 0x70 (inside 0x8d8d70 lists) */

typedef struct pw_f_api_ring1a8_hdr {
    void*    items;              /* api+0x1a8 disconnect-vehicle ring bucket */
    int32_t  cap;                /* +0x1b0 */
    int32_t  head;               /* +0x1b4 (zeroed via 64-bit mov %rbp @0x1402400e6 over head+count) */
    int32_t  count;              /* +0x1b8 */
} pw_f_api_ring1a8_hdr;

/* session143: [peer+0x98] pointee = 0x48 CCallResult workshop-upload wrapper.
   Allocator/replacer 0x14082c4a0 frees predecessor then installs at owner+0x98.
   Only other free: explicit clear @0x140821387 (+ null store @0x14082138f).
   Peer-record dtor 0x1408df350, ring2 remove 0x14023fe40, ring2 clear
   0x1408d3a10: zero +0x98 refs (verified grep) -- correct, owner is game-object side.
   api+0x1a8 disconnect queue holds these pointers; fixed-step drain
   @0x14086cd44 stamps body @[elem+0x90] chain, bucket freed once. */
struct pw_f_ccallresult_workshop_48 {
    void* vtable;        /* +0x00 0x140bafb20 slot0 0x1408f47e0 token-guard thunk */
    int32_t tag_c;       /* +0x0c 0xd4c (assigner) / 0xd4b (sibling +0x90 assigner) */
    void* token_10;      /* +0x10 steam callresult handle (freed via IAT 0x140a97bf0) */
    void* cb_this_18;    /* +0x18 callback this (slot0 tail-jmps [this+0x18 vtable+0x20]) */
    void* handler_20;    /* +0x20 handler fn ptr */
    /* +0x28 word 0, +0x40 zero at ctor; alloc size exactly 0x48 -- fields past +0x48 in prior reads belong to adjacent objects, do not model as wrapper fields */
};

/* session144: [peer+0x98] pointee identity RESOLVED -- TWO distinct +0x98 lanes,
   do not merge. (a) PEER lane: ring1/ring190 peer records (0x1a8, ctor
   0x14023f880 zeroes [+0x98]=0 @0x14023f8fe; ring2 0xc0 same ctor) -- pointee is
   the 0x5e8 character record from spawn_character_from_request 0x1405464e0 ->
   character_creature_object_ctor 0x140536a80 ([obj+0x90]=0 @0x140536ad7,
   [obj+0x98]=id @0x140536ade, A SYMBOLS-A:195/196 adopted). Traced ONLY writer:
   host bind get_or_create_character_by_id 0x1405f2950 @0x1405f2cee (+ self
   @0x1405f2ce0); caller set_loaded 0x140852eb0 @0x140853076. Fields INSIDE the
   0x5e8 alloc: +0x50 = first qword slot AFTER the 128B transform block
   (+0x10..+0x4f, 16 doubles copied @0x140536ac0-cf) -- ctor does NOT zero/write
   +0x50 in head/tail (grep full ctor: only +0x90/+0x98 hits); the
   [peer+0x98]+0x50 read @0x1407bae7b (session136, owner sim+0x38-derived r14 --
   sim object, NOT a peer record; r14=rcx @0x1407baac2) is a SIM field, not a
   peer-char field -- do not cite as [peer+0x98]+0x50. [char+0x90] holder chain
   null at ctor, filled by body-link attach (0x140545070 family, not walked).
   (b) EDITOR lane: mission_editor [editor+0x90]=create job / [+0x98]=submit job,
   both 0x48 CCallResults (vt 0x140b718c8 create / 0x140bafb20 submit, tags
   0xd4b/0xd4c) -- session143 struct pw_f_ccallresult_workshop_48 stands for THIS
   lane only. Peer teardown (df350/ring2) correctly never frees either lane.
   Correction to session143 TYPES comment (peer=0x48): superseded by this block. */
struct pw_f_peer_char_rec_5e8 {
    uint8_t  _pad_00[0x08];
    uint32_t _field_08;        /* +0x08 category (A adopted) */
    uint8_t  _pad_0c[0x04];
    double   transform_10[16]; /* +0x10..+0x4f 128B (ctor copy @0x140536ac0) */
    void*    slot_50;          /* +0x50 first post-transform qword; ctor-unwritten head/tail (session144 grep) -- writer unproven, do not name */
    uint8_t  _pad_58[0x38];
    void*    holder_90;        /* +0x90 =0 at ctor @0x140536ad7; body-holder chain deref'd as [[rec+0x90]] */
    uint32_t id_98;            /* +0x98 ctor id @0x140536ade (lookup key [elem+0x98]) */
    /* alloc size exactly 0x5e8 (A SYMBOLS-A:195; last store u64 +0x5e0) */
};

/* session145: scene char-ring +0x6380 free completeness (closes session144
   finding-5(i)). Ring header at scene+0x6378 container base (spawner
   0x1405464e0 pushes: {items+0x08,cap+0x10,head+0x14,count+0x18} relative to
   scene+0x6378 = absolute {+0x6380,+0x6388,+0x638c,+0x6390} -- cross-checked
   against bind reuse-scan loads @0x1405f2a37-48). The 0x5e8 char dtor is
   0x1405374f0 (char_rec_dtor_5e8_f, .pdata 0x1405374f0-0x140537682; callees
   0x1408deb70 on [rec+0x90] + sized frees 0x70/0x10/0x28/0x38; the 0x5e8
   allocation itself is freed by the CALLER). Three traced free paths:
   (1) full-ring clear 0x1408bab70 (FRAGMENT .pdata; per elem dtor+sized-free
   $0x5e8; bucket free + header zero) -- reached from scene dtor
   0x1405f3f60 (lea scene+0x6378+8 @0x14089b938, E8 x2) and from
   0x140546180 (lea holder+8 @0x140546237; world-teardown call
   @0x1405e813c in 0x1405ddc50 with holder=scene+0x6378, menu-virtual24
   @0x14083e33e with holder=app+0xb8118 -- NOTE the +8 offset differs:
   546180's cleared ring is holder+8, 8 bytes past the spawner push ring;
   whether holder+8 IS the +0x6380-items ring for the scene call is
   recorded as the traced shape only, the two lea bases differ and are
   NOT claimed identical) and (2) per-id remove 0x140547880
   (game_object_remove_by_id98, F session86; dtor @0x1405479c2 + sized-free
   $0x5e8 @0x1405479cf + shift-remove via 0x1408ba040 @0x1405479d9; sole E8
   @0x14086130e client dispatcher s2c 0x4f case @0x140861290) and
   (3) unload sweep inside 0x1405ddc50 @0x1405e1f02-1b (div-load elem,
   dtor @0x1405e1f0e + sized-free $0x5e8 @0x1405e1f13-1b + 0x1408ba040
   @0x1405e1f26 -- same per-elem shape, B-owned function, window only).
   Peer teardown (df350/ring2, sessions142-144) correctly never frees
   [peer+0x98]: owner is this scene ring. No leak in traced paths. */
struct pw_f_scene_char_ring_hdr {
    void*    items;   /* +0x00 abs +0x6380 (spawner +0x08 rel scene+0x6378) */
    uint32_t cap;     /* +0x08 abs +0x6388 */
    uint32_t head;    /* +0x0c abs +0x638c */
    uint32_t count;   /* +0x10 abs +0x6390 */
};

/* session146: [char+0x90] body-holder attach + [char+0x50] transform lane
   (closes session145 finding-4(i)/(ii)). Attach site is
   scene_object_create_from_game_obj 0x14053a0a0 (.pdata
   0x14053a0a0-0x14053b928): alloc 0x38 zeroed shell @0x14053a0e9-f8,
   old retire (0x1408deb70 + sized-free $0x38 @0x14053a129-138) if
   [char+0x90]!=0, store mov %rbx,0x90(%rdi) @0x14053a13d with
   rdi=rcx char rec (arg split: rcx=char, r9=tail-call obj forwarded
   verbatim @0x14053a490-49d). E8 x3: ring2-append 0x140546400
   @0x140546482 (always), offline-twin 0x1405474a0 @0x140547538
   (gated cef64f==0 && dword[obj]==0 @0x1405474aa-c6), unload-sweep
   window 0x1405ddc50 @0x1405ddef2. Category switch on dword[char+0x08]
   @0x14053a144: cat1 tail 0x140534cc0(rcx=[char+0x90]) @0x14053a49d;
   0x3a -> 0x140535550(rcx=[char+0x90]) @0x14053a56b; 0x39/3e/3f/44 ->
   0x140535770(rcx=[char+0x90]) @0x14053a659/75d/861. Holder lanes
   +0/+8/+0x10 (body chain [[rec+0x90]]) populated by those callees;
   holder class unproven. Transform lane: char+0x10..0x8f is the 128B
   doubles matrix; +0x50..0x5f is row-3 bytes (spawner ctor
   0x140536a80 loop @0x140536ac0-d5; twin ctor 0x140536fc0 writes
   [obj+0x50]=0 @0x140537001). Reads movups [char+0x50] @0x14053a2e9 /
   [char+0x10/30/70] @0x14053a2d9-f5 are transform copies, NOT a slot
   pointer. */
struct pw_f_char_body_holder_38 {
    void* lane_00; /* +0x00 body chain head ([[rec+0x90]] deref) */
    void* lane_08; /* +0x08 chain */
    void* lane_10; /* +0x10 chain */
    void* lane_18; /* +0x18 */
    void* lane_20; /* +0x20 */
    void* lane_28; /* +0x28 */
    void* lane_30; /* +0x30 */
    /* alloc exactly 0x38, zeroed qwords @0x14053a0f8-10f */
};
struct pw_f_char_transform_128 {
    double m_00_10[2]; /* +0x10..0x1f row0 */
    double m_20_30[2]; /* +0x20..0x2f row1 (via [char+0x20] movups @0x14053a464) */
    double m_30_40[2]; /* +0x30..0x3f row2 lo */
    double m_40_50[2]; /* +0x40..0x4f row2 hi */
    double m_50_60[2]; /* +0x50..0x5f row3 lo -- NOT a pointer slot */
    double m_60_70[2]; /* +0x60..0x6f row3 hi */
    double m_70_80[2]; /* +0x70..0x7f row4 */
    double m_80_90[2]; /* +0x80..0x8f row4 hi (movups [char+0x80] @0x14053a47c) */
};

/* session147: [char+0x90] holder 0x38 lanes + 0x14053a0a0 tail cats.
   Holder shell allocated 0x38 zeroed @0x14053a0e9-f8 (session146, adopted).
   Lane writers walked this session (owner-first, class names NOT claimed):
   - holder+0x00: cat1 ctor body only. 0x140534cc0 alloc 0x4c20
     @0x140534d26, ctor 0x1404d31b0 @0x140534d50, retire-old via
     slot0(edx=1) @0x140534d63-68, store mov %rbx,(%rdi) @0x140534d6b.
     Field lanes: +0x5b0=2, +0x5c8=[+0x258], +0x23a8/+0x2448/+0x24d8,
     +0x23f8..0x2404, +0x78c/790, +0x868..874, +0x218..248 (see disjoint note).
   - holder+0x08: cat 0x3b only. alloc 0x16f8 @0x14053a995, ctor
     0x1404e91e0 @0x14053a9b1, retire via slot0 @0x14053a9c2-ca,
     store [holder+8] @0x14053a9cd; bytes +0x224/+0x225.
     Follow-up parse 0x1404e9710 @0x14053a9f7 (F-owned name, cite).
   - holder+0x10: NO writer found (disjoint from 0x535550/0x535770/
     0x534cc0) -- do not cite a writer for +0x10.
   - holder+0x18: ALL cats except 1/0x3b/0x48 via 0x1405352c0 (direct,
     jointail @0x14053b8d3, or inner-generic @0x1405358a0):
     alloc 0x3e8 @0x1405352fa, ctor 0x1404f3540 @0x1405353a5,
     retire-old via slot0 @0x1405353b6-be, store @0x1405353c1.
   - holder+0x20: 0x38-char pair subobject pointer (0x140535550):
     lea holder+0x20 @0x140535572, alloc 8 zero, 0x1408bb000 @591.
   - holder+0x28: generic pair subobject pointer (0x140535770):
     lea holder+0x28 @0x1405358c1, alloc 8 zero, 0x1408baf40 @8c5.
   - holder+0x30: cat 0x47 pair pointer: alloc 8 @0x14053b2dc,
     retire via 0x14030e130+free @0x14053b2fa-307, store @0x14053b30c. */
struct pw_f_char_holder_lanes_147 {
    void* lane_00_body_4c20;  /* +0x00 cat1 0x140534cc0 store @0x140534d6b */
    void* lane_08_blob_16f8;  /* +0x08 cat3b ctor store @0x14053a9cd */
    void* lane_10_unknown;    /* +0x10 no writer traced (negative) */
    void* lane_18_body_3e8;   /* +0x18 0x1405352c0 store @0x1405353c1 */
    void* lane_20_pair8;      /* +0x20 0x140535550 @0x14053558b-591 */
    void* lane_28_pair8;      /* +0x28 0x140535770 @0x1405358be-c5 */
    void* lane_30_pair8;      /* +0x30 cat47 @0x14053b30c */
};

/* session148: [char+0x90] holder lane +0x10 writer + tag mappers.
   +0x10 writer (CLOSES session147 finding2(c) negative): 0x1405350e0
   (cat48 callee) -- alloc 0xde0 @0x140535107, ctor 0x14050a5e0,
   retire-old [holder+0x10] via slot0(edx=1) @0x140535140-148,
   store [holder+0x10]=new @0x14053514b. Pointee = 0xde0 creature
   body (ctor: template_id @+0x200, lookup @+0x208, param @+0x210;
   body lanes +0x4a8 copy24, +0x4b8=0, +0x3f5 flag).
   Tag mappers (all pure, no .pdata, int3-preceded):
   - 0x1405362f0: cat->tag u32-JT (cat 2..0x4b; see SYMBOLS-F session148).
   - 0x140536590: idx@char+0xc8 -> tag (0..0xc seq, 0xd..0x4f->0, 0x50->0xb0).
   - 0x1404fa160: [*stack] @char+0xc0 -> tag (1..0x51 seq, 0x52..0x94->0x49,
     0x95..0x9a seq, input 0x21 special: 0x65/0x66 by [char+0xc8]<=0). */
struct pw_f_char_holder_lane10_148 {
    void* lane_10_creature_de0; /* +0x10 cat48 body, store @0x14053514b */
};

/* session149: alloc-body ctors `0x4c20` (cat1, FUN_ only by settlement),
   `0x16f8` (cat3b animal), `0x3e8` (shared movable), `0xde0` (cat48 creature).
   All four run the same head: string16 build via 0x14017ca10 + memcpy fmt
   "%s: %s" @0x140ae18f0 (pefile; 0x1405352c0 cited 0x140ae18ee = same string,
   2 bytes earlier -- cite 0x140ae18f0: bytes 25 73 3a 20 25 73 00) into a
   stack string, src 24B `[transform+0x60/70]` -> stack, base-init
   0x1402a6c50(obj, src24ptr, 0, strptr), then vtable store. Ctor arg splits:
   - animal 0x1404e91e0: rcx=obj, rdx=char, r8=transform, r9d=id02
     (`[obj+0x200]`=char, `[obj+0x208]`=id02, stats floats @+0x220/+0x278).
   - movable 0x1404f3540: rcx=obj, rdx/r8 presets, r9=char (`[obj+0x210]`=char).
   - creature 0x14050a5e0: rcx=obj, rdx=char, r8=transform, r9d=template
     (`[obj+0x200]`=template, `[obj+0x204]`=stackfloat, `[obj+0x208]`=lookup,
     `[obj+0x210]`=char, `[obj+0x218]`=-1, LCG stamps @+0x3d0/d4/43c).
   - character 0x1404d31b0: SESSION149 DID NOT RE-DUMP (107/108 full walk,
     SYMBOLS-F:469). vt 0x140b77470 re-verified this session only.
   Creature lookup 0x14050eda0: return table_base + index*0x168, stride 0x168,
   table ptr @0x140cff578, TLS init guard vs 0x140d0a8f0; NO bounds check.
   Creature anim slots 0x1404fa770: 12 records, names (pefile):
   idle/sit/walk/run/jump_idle/laydown_sit/laydown/sit_idle/swim_idle/
   picked_up/swim/idle_happy; record = 0x30 { i32 -1, f32 15.0, str16 @+8,
   len @+0x10, u16 0 @+0x18, qword 0 @+0x20, u16 -1 @+0x28 }. */
struct pw_f_scene_object_ctor_heads_149 {
    void* vtable;        /* +0x00 per-class vt (animal/movable/creature/char) */
    double transform_60; /* +0x60..0x77 src24 read site (ctor head) */
};
struct pw_f_creature_template_entry_head_149 {
    uint32_t field_04;   /* +0x04 authored idx (re-lookup key, SYMBOLS-A:212) */
    float scale_08;      /* +0x08 multiplied by [obj+0x204] in 0x50c8f0 */
    float scale_0c;      /* +0x0c ditto */
    float scale_10;      /* +0x10 ditto */
    float scale_2c;      /* +0x2c ditto */
    uint32_t coeff_4c;   /* +0x4c switch selector in 0x50c8f0 (0/1/2/3 legs) */
    /* stride 0x168; skeleton subobject at +0xc0 (lookup+4 -> +0xc0 caller) */
};
struct pw_f_creature_anim_slot_149 {
    int32_t id;          /* +0x00 init -1 */
    float blend;         /* +0x04 init 15.0f (0x41700000) */
    void* name_ptr;      /* +0x08 str16 buffer (0x14017ca10/0x1409a1120 lane) */
    uint32_t name_len;   /* +0x10 */
    uint16_t word_18;    /* +0x18 init 0 */
    uint64_t qword_20;   /* +0x20 init 0 */
    uint16_t word_28;    /* +0x28 init 0xffff */
};

/* session150: shared scene-object base 0x1402a6c50 (vt 0x140b63a30
   c_scene_object, COL 0x140bdd068 TD 0x140cdc978) + movable post-inits.
   Base installs vt @+0, identity-1.0 doubles @+8/+0x30/+0x58/+0x80/+0x88/
   +0xb0/+0xd8/+0x100 and @+0x140/+0x168/+0x190/+0x1b8 (r14 lanes),
   zeros the rest of +0..+0x1ff, str16 @+0x110 (arg r9 pair), calls
   0x14017b550(obj+0x128), src24 arg rdx -> [+0x68/70/78] and duplicate
   [+0xe8/f0/f8], frees arg r9 buffer (str-pair tail @0x1402a6ebf-c5).
   Movable postinit 0x1404fa5a0 (obj, tag edx): [obj+0x260]=tag, name
   str @+0x388/+0x390, scales @+0x364..+0x378 (mul lanes, tag 0x12/0x37
   sets byte +0x378, tag 0xa3 multiplies +0x370/+0x374 by [obj+0x3ac]).
   Movable postinit 0x1404f3760 (obj, rdx, r8, r9=ctx): writes
   [obj+0x200]/[obj+0x208]/[obj+0x238]/[obj+0x268] (capsule/sphere
   physics objects via 0x1401a4d30/0x1401a4f60), then tail-jmp
   0x14020f8a0(ctx_arg, r15, obj+0x388, obj+0x398). Joint builders
   0x1401a5340 (capsule 0x160 body vt 0x140b4f568) / 0x1401a5110
   (sphere 0x160 body vt 0x140b856f0) are the two legs; shared event
   wrapper vt 0x140b560a8 (mm_physics_scene::event). */
struct pw_f_scene_object_base_150 {
    void* vtable;        /* +0x00 0x140b63a30 c_scene_object */
    double ident_08;     /* +0x08 identity 1.0 */
    double ident_30;     /* +0x30 */
    double pos_68[3];    /* +0x68..0x7f src24 copy (doubles) */
    double ident_80;     /* +0x80 */
    double ident_88;     /* +0x88 */
    double pos_e8[3];    /* +0xe8..0xff duplicate of src24 */
    double ident_100;    /* +0x100 */
    void* name110_ptr;   /* +0x110 str16 buffer (arg r9) */
    uint32_t name110_len;/* +0x118 */
    uint32_t tag_120;    /* +0x120 arg r8d (edi) */
    /* +0x128 subobj init 0x14017b550; +0x140..+0x1ff identity/zero lanes */
    double ident_140;    /* +0x140 */
    double ident_168;    /* +0x168 */
    double ident_190;    /* +0x190 */
    double ident_1b8;    /* +0x1b8 */
    uint8_t byte_1e8;    /* +0x1e8 =1 */
    int64_t word_1f8;    /* +0x1f8 =-1 */
};
struct pw_f_movable_postinit_lanes_150 {
    /* offsets in the 0x3e8 movable body (c_scene_object_movable) */
    uint32_t tag_260;    /* +0x260 tag (0x1404fa5a0 arg edx) */
    float scale_364;     /* +0x364 base scale (ctor [rsp+0xd8]) */
    float scale_368;     /* +0x368 */
    float scale_36c;     /* +0x36c */
    float scale_370;     /* +0x370 (tag 0xa3: *= [obj+0x3ac]) */
    float scale_374;     /* +0x374 */
    uint8_t byte_378;    /* +0x378 =1 iff tag 0x12/0x37 */
    void* phys_200;      /* +0x200 capsule result (0x1401a4d30) */
    void* phys_208;      /* +0x208 sphere result (0x1401a4f60) */
    void* char_210;      /* +0x210 char ptr (ctor r9) */
    void* backptr_238;   /* +0x238 = [obj+0x210] (0x1404f3760) */
    void* body_268;      /* +0x268 physics body object */
    void* link_220;      /* +0x220 dword 3 (0x1404f3760) */
    void* name_388;      /* +0x388 str16 (0x1404fa5a0) */
    uint32_t name_390;   /* +0x390 len */
};
struct pw_f_physics_joint_event_150 {
    /* shared 0x10 holder {vt 0x140b560a8 event, body+8} + 0x160 body */
    void* holder_vt;     /* +0x00 0x140b560a8 mm_physics_scene::event */
    void* body;          /* +0x08 body ptr (capsule/sphere vt) */
    /* body capsule vt 0x140b4f568 / sphere vt 0x140b856f0; body+0x148=0,
       +0x150/+0x154 floats, +0x158/+0x159 bytes, +0x15c dword */
};

/* session151: movable physics builders corrected (box/cylinder, NOT
   capsule/sphere -- session150 COL read was of the NEIGHBOUR functions
   0x1401a5340/0x1401a5110, whose capsule/sphere TDs stand for THOSE
   entries only). 0x1401a4d30 (.pdata 0x1401a4d30-0x1401a4eb3): holder
   0x10 {vt 0x140b560a8 event -> 0x140b572f8 event_create_box, body+8},
   body 0x160 vt 0x140b1c0e0 mm_physics_scene_object_box; lanes
   +0x148=0 qword, +0x150 double [r8-vec+0], +0x158 dword [vec+8],
   +0x15c/+0x15d bytes [rsp+0xd0]/[rsp+0xd8]; ring push to [ctx+0x30].
   0x1401a4f60 (.pdata 0x1401a4f60-0x1401a5105): holder vt
   0x140b08ff0 event_create_cylinder, body vt 0x140b83a58
   mm_physics_scene_object_cylinder; lanes +0x148=0, +0x150 float
   xmm8(in xmm2), +0x154 float xmm9(in xmm3), +0x158 byte [rsp+0xe8],
   +0x159 byte 0, +0x15c dword [rsp+0xf8]. Shared base init
   0x14019ac70 (.pdata 0x14019ac70-0x14019adc9): vt 0x140b0f458
   mm_physics_scene_object, +8 float xmm2, +0xc = (xmm2>0 ? 1.0f/xmm2
   : 0) with 1.0f @0x140bb434c, +0x10 qword 0x41200000 (float 10.0f low),
   identity 1.0 doubles @+0x18/+0x40/+0x68/+0x90, src24 arg rdx ->
   [+0x78/0x80/0x88] (overwrites zero lanes), [r9]->+0xc8,
   [rsp+0x28 deref]->+0xcc. Movable postinit 0x1404f3760 lanes:
   [obj+0x200] = box body (NOT capsule), [obj+0x208] = cylinder body
   (NOT sphere). */
struct pw_f_physics_box_body_151 {
    void* holder_vt;     /* +0x00 holder 0x140b572f8 event_create_box */
    void* body;          /* +0x08 body ptr (box vt 0x140b1c0e0) */
    /* body 0x160: +0x148=0, +0x150 double [vec+0], +0x158 dword [vec+8],
       +0x15c/+0x15d bytes [rsp+0xd0]/[rsp+0xd8] (0x1401a4d30) */
};
struct pw_f_physics_cylinder_body_151 {
    void* holder_vt;     /* +0x00 holder 0x140b08ff0 event_create_cylinder */
    void* body;          /* +0x08 body ptr (cylinder vt 0x140b83a58) */
    /* body 0x160: +0x148=0, +0x150 float xmm8, +0x154 float xmm9,
       +0x158 byte [rsp+0xe8], +0x159 byte 0, +0x15c dword [rsp+0xf8] */
};
struct pw_f_physics_scene_object_base_151 {
    void* vtable;        /* +0x00 0x140b0f458 mm_physics_scene_object */
    float radius_08;     /* +0x08 xmm2 input */
    float inv_radius_0c; /* +0x0c = xmm2>0 ? 1.0f/xmm2 : 0 */
    uint64_t qword_10;   /* +0x10 = 0x41200000 (float 10.0f in low dword) */
    double ident_18;     /* +0x18 identity 1.0 */
    double ident_40;     /* +0x40 */
    double ident_68;     /* +0x68 */
    double ident_90;     /* +0x90 */
    double src_78[3];    /* +0x78..0x8f src24 arg rdx (overwrites zeros) */
    uint32_t dword_c8;   /* +0xc8 = [r9] */
    uint32_t dword_cc;   /* +0xcc = [rsp+0x28 deref] */
};
/* session152: scene-object tag lookup tables (movable postinit callees).
   0x1404f7fe0 muted 177-entry mesh path, 0x1404f9a20 59-entry scale-vec,
   0x1404f9790 33-entry scalar. Full per-tag values: session152_tagtable.txt.
   string object {ptr+0, len+8, cap+0xc}: [out+8]=strlen, alloc len+1,
   memcpy via 0x1409a1120; caller gates copy on [ret+0xc]!=0. */
struct pw_f_tag_string152 {
    char*    ptr_00;    /* +0x00 alloc'd (0x14017ca10) mesh path or 0 */
    uint64_t len_08;    /* +0x08 == strlen(mesh path) */
    uint32_t cap_0c;    /* +0x0c caller copy-gate lane (session150) */
};
struct pw_f_tag_scale_vec152 {
    float scale_00;     /* +0x00 imm0 */
    float scale_04;     /* +0x04 imm1 */
    float scale_08;     /* +0x08 imm2 */
};

/* session153: peer-record replication lanes (subject fields relayed by
   fixed-step producer legs a/b/c; writers traced this session).
   Offsets verified vs ctor 0x14023f880 zero-init @0x14023f8c2-c9/90b-919
   and host/client case stores. Lane semantic NAMES beyond wire shapes
   NOT claimed (finding 5). Padding explicit to keep offsets exact. */
struct pw_f_peer_record_replication_lanes153 {
    double  transform_00[3];     /* +0x00..0x17 verbatim relay leg_b */
    char    pad_18[0x18];        /* +0x18..0x2f */
    uint32_t motion_30;          /* +0x30 -> s2c peer_transform +0x2c */
    uint32_t motion_34;          /* +0x34 -> s2c peer_transform +0x30 */
    char    pad_38[0x20];        /* +0x38..0x57 */
    uint8_t  present_58;         /* +0x58 host 0x2f stamp (relay gate) */
    char    pad_59[0x07];        /* +0x59..0x5f */
    uint16_t anim_60;            /* +0x60 -> anim +0x12 (u16) */
    uint16_t anim_62;            /* +0x62 -> anim +0x14 (u16) */
    uint8_t  anim_64_67[4];      /* +0x64..0x67 -> anim +0x16..+0x19 bytes */
    char    pad_68[0x18];        /* +0x68..0x7f */
    uint16_t peer_id_80;         /* +0x80 ring key / wire id */
    char    pad_82[0x16];        /* +0x82..0x97 */
    uint64_t witness_98;         /* +0x98 char/body witness (relay gate) */
    char    pad_a0[0x04];        /* +0xa0..0xa3 */
    int32_t  stats_a4;           /* +0xa4 c2s 0x34 req+0x18 (@0x140858b53) */
    int32_t  stats_a8;           /* +0xa8 c2s 0x34 req+0x1c */
    int32_t  stats_ac;           /* +0xac c2s 0x34 req+0x20 */
    int32_t  stats_b0;           /* +0xb0 (producer copy only; no writer traced) */
    int32_t  stats_b4;           /* +0xb4 = [world+0x33c]-req+0x10 computed */
    int32_t  stats_b8_epilogue;  /* +0xb8 client receiver only (@0x140863012) -- host record: unproven */
    char    pad_bc[0x5c];        /* +0xbc..0x117 */
    uint32_t loaded_118;         /* +0x118 ==2 loaded-state gate */
    char    pad_11c[0x1c];       /* +0x11c..0x137 */
    int32_t  tick_138;           /* +0x138 -> net_stats +0x2c (writer NOT in this walk) */
};

/* session154 (F): peer-record +0xb0 negative + session tick counter lane.
   Peer record pw_f_peer_record_replication_lanes153 offsets are UNCHANGED
   (machine-verified session153). What changed is provenance:
   - stats_b0 (+0xb0) on the HOST record: NO writer found (negative census
     below); ctor zero @0x14023f912 (qword covering +0xac/+0xb0) is the only
     host-side store walked. The CLIENT receiver store @0x140862ffc writes
     the client ring2 copy from s2c +0x24 (session153 finding 2, stands).
   - tick_138 (+0x138) on the peer record: producer copy @0x14086be0f is
     [subject+0x138] @0x14086be61-area (session153 finding 1, stands) with
     NO writer in the tick fn 0x14086a4c0 (census: zero ,0x138( stores in
     0x14086a4c0-0x14086cf9a; only loads). The [rdi+0x138] loads in the tick
     fn @0x14086a571/590/5bc are the SESSION subobject (rdi = session+0x280
     arg), i.e. [session+0x3b8] -- a DIFFERENT object's field. Do not cite
     them as peer-record +0x138. */
struct pw_f_session_tick_counter154 {
    char     pad_0[0x280];       /* +0x000 session object base (class unproven) */
    /* subobject at +0x280 is the tick fn rdi / host case r8 object: */
    char     subobj_pad_280_3b8[0x138]; /* +0x280..0x3b7 (tick: [rdi+0x138] = [session+0x3b8] ptr lane) */
    void*    tick_ptr_3b8;       /* +0x3b8 [subobj+0x138]: dereferenced ptr; writer NOT in this walk */
    char     subobj_pad_3c0_5bc[0x1fc]; /* +0x3c0..0x5bb */
    int32_t  tick_counter_5bc;   /* +0x5bc [subobj+0x33c]: incl @0x14086a5da; host 0x34 delta base @0x140858b74 (via r8=subobj) */
};

/* session155 (F): peer-record +0x138 provenance + session subobject
   ownership. pw_f_peer_record_replication_lanes153 offsets are UNCHANGED
   (machine-verified session153); only writers/provenance below changed.
   - peer +0x138 is a 32-bit int32 lane (host_transport_event_handler
     type-3 store mov %eax,0x138(%rdx) @0x14023f25a; ctor zero-init
     mov %ecx,0x138(%rbx) @0x14023f80f in the 0x14023f780 ctor). Value =
     [env+0x28] int32 verbatim (caller's client-data dword, subject to
     the env type2 producer's peer-controlled ebx lane -- see PROGRESS
     session155 finding 3). Read side: fixed-step net_stats leg copies
     [subject+0x138] -> s2c +0x2c @0x14086be61-area (session153).
   - session subobject at +0x280 is INDEPENDENTLY owned: writer is
     c_application_state_game::update_thread_context_set 0x14084b0d0
     (game vt 0x140b104a0 slot16, qword @0x140b104b0; stores game+0xce230
     =rbx=arg2 @0x14084b14a, game+0xce238=r13=arg3 @0x14084b151) read by
     update thread tick 0x1408496c0 as [obj+0x98] @0x140849743 then
     lea [obj+0x98]+0x280 @0x14084974a. Object class NOT named (only the
     {+0x280 subobj, +0x5bc tick counter} offsets are body-pinned). */
struct pw_f_session_subobj_owner155 {
    void*   subobj_via_game_ce230; /* +0xce230 on game (arg2, rbx) */
    void*   subobj_via_game_ce238; /* +0xce238 on game (arg3, r13) */
};

/* session156 (F): transport tick-lane provenance -- env type3 +0x28 writer,
   ring1/ring2 sender resolvers, poll-identity helper. Offsets in
   pw_f_peer_record_replication_lanes153 are UNCHANGED; only provenance
   below is new. Closes session155 finding 6(i).
   - HOST intake env type3 @0x14018bf64: alloc 0x30 @0x14018bf69,
     [env+0..3]=3 @0x14018bf8b, [env+4]=u16[host_entry] @0x14018bf93,
     [env+0x28(dword)]=ebx @0x14018bf98 where ebx=[rbp+0x48] loaded
     @0x14018bf59 from *out of poll-identity helper 0x140189b80
     (call @0x14018bf3f, rcx=[slot+0x8] conn, rdx=&out). So peer+0x138
     (handler type-3 store [env+0x28] @0x14023f256) = *out verbatim.
   - poll-identity 0x140189b80: *out=0 @0x140189ba5; slot5 call
     *0x28(%rax) @0x140189c12; ONLY eax==3 && dword[outbuf+4]>0 writes
     *out=value @0x140189c22-2d. eax 4/5 -> al=0; any other eax ->
     al=1 with *out==0. Host caller stores *out to [slot+0x1c]
     @0x14018bf5c unconditionally on al==1 -> env+0x28==0 on those
     paths (harmless, peers relay 0). Client caller @0x14018a960
     discards *out entirely (no dword load of [rbp+0x30] on either leg).
   - resolvers 0x14023f610 (ring1 api+0x1c0) / 0x14023f660 (ring2
     api+0x1d8): NO .pdata; key (u16)[elem+0x80]==peer_id; ret elem/NULL.
     Host gate uses ring1 only (@0x140855edd); 0x22 fast-travel uses
     ring2 (@0x140857a99) then [peer+0x98] chain. */
struct pw_f_transport_env156 {
    int32_t  type_00;      /* +0x00 env type (3 = tick-lane) */
    uint16_t peer_id_04;   /* +0x04 ring key (host entry u16) */
    char     pad_06[0x12];
    char*    data_18;      /* +0x18 payload ptr (ctor zero) */
    int32_t  len_20;       /* +0x20 ctor zero */
    char     pad_24[0x04];
    int32_t  tick_28;      /* +0x28 = poll *out verbatim -> [peer+0x138] */
};
struct pw_f_char_record_id156 {
    char     pad_00[0x08];
    int32_t  category_08;  /* +0x08 = r9d ctor arg */
    char     pad_0c[0x84];
    int64_t  zero_90;      /* +0x90 = 0 ctor @0x140536ad7 */
    int32_t  id_98;        /* +0x98 = edx ctor arg @0x140536ade (ring key) */
    int32_t  zero_9c;      /* +0x9c = 0 */
};

/* session157: host c2s 0x03 = send_voice_message (segment-1 idx3, registry
   seq21). JT 0x14085e75c idx2 -> 0x14085646e; gate [peer+0x98]!=0 @0x14085646e.
   Relay: per ring entry of [rdi+0x190] ring (api+0x190), resolve target peer
   via ring1 0x14023f610 (key = (u16)[entry+0x80] @0x1408564da), distance via
   0x140176060 over peer +0x40 doubles vs sender +0x40 doubles, clamp vs
   [0x140bb4b24]=15.0f, then 0x14022bbe0 queues s2c subtype 2
   voice_message (vtable 0x140b51ac0) into [target+0x108]+0x18 ring.
   Legs: gated-branch flag byte 1 + xmm12-[peer+0x14] (case A),
   else flag 0 + xmm4=0 (case B); miss-leg flag 0 + 15.0 (case C @0x1408568ea).
   ZERO 0x140296910/0x32/0xa2 gate compares in case body (own grep).
   slot+0x1c note: host tick rdi = host obj (rcx); [rdi+0x1c] is the ring
   HEAD cursor (add+divl 0x18(%rdi) arithmetic), NOT a slot field -- the
   type-3 maker stores *out to [r14+0x1c] where r14 = shl9+items+0x10 elem
   (stride 0x200). Do not merge. */
struct pw_f_s2c_voice_message157 {
    void*    vtable_00;    /* +0x00 = 0x140b51ac0 */
    int64_t  subtype_08;   /* +0x08 = 2 (ctor @0x14022bc14) */
    char     blob_10[0x20]; /* +0x10 blob struct (assign 0x14017b3c0 into lea +0x10) @0x14022bc59 */
    int32_t  id_30;        /* +0x30 = r8d arg (peer id u16 from [rsi+0x20] @0x14085679c) */
    uint16_t peer_34;      /* +0x34 = r9w arg ([req+0x10] @0x14085676b) */
    char     pad_36[0x02];
    float    gain_38;      /* +0x38 float arg (stack20 xmm) */
    int32_t  vec_3c;       /* +0x3c vec dword0 */
    int32_t  vec_40;       /* +0x40 vec dword1 */
    int32_t  vec_44;       /* +0x44 vec dword2 */
    float    gain2_48;     /* +0x48 float arg (stack30 xmm) */
    uint8_t  flag_4c;      /* +0x4c gated-branch flag (0/1) */
};

/* session158: host-tick peer slot (stride 0x200 in host ring
   {items+0x10,cap+0x18,head+0x1c,count+0x20} on host obj rdi=rcx in
   0x14018bbc0). Creator 0x14018ae40 zeroes key+0x00(word)/conn+0x08/
   tick10/tick18, marked byte+0x20=0, stamps tick10=tick14=arg r8d(ebp);
   poll-pending dword+0x1c is NOT stored by the creator head (only
   +0x00/+0x08/+0x10/+0x18/+0x20 stores walked) -- do not claim zero-init.
   In host tick 0x14018bbc0 the slot lane has exactly ONE memory access:
   store [slot+0x1c]=ebx (poll *out) @0x14018bf5c, ZERO loads; the env
   +0x28 copy @0x14018bf98 uses the ebx REGISTER, bypassing the slot
   memory. The 7 [rdi+0x1c] reads in the same fn are the host-obj ring
   HEAD cursor, a different base at the same offset -- do not merge.
   Ticks: +0x14 gates 1s poll (stamped @0x14018bf30 at poll time);
   +0x18 gates 1s expiry (stamped by mark-disconnected 0x14018afc0
   @0x14018aff7); +0x10 gates 60s removal (cmp $0xea60 @0x14018c03f).
   Loss source dword+0x1f8 compared >0x10000000 @0x14018beb0. */
struct pw_f_host_peer_slot158 {
    uint16_t key_00;          /* +0x00: peer key u16 (creator mov %cx @0x14018af8a; tick cmp vs [msg+4] @0x14018bcad) */
    char pad_02[0x06];
    void* conn_08;            /* +0x08: conn ptr (send_chunk rdx=[slot+8] @0x14018be95; send_mark rcx=[entry+8] in 0x14018afc0) */
    int32_t tick_10;          /* +0x10: 60s-removal base (now-tick >0xea60 @0x14018c03f); creator = arg r8d @0x14018af91 */
    int32_t tick_14;          /* +0x14: 1s-poll gate base (now-tick >0x3e8 @0x14018bf25; stamped now @0x14018bf30) */
    int32_t tick_18;          /* +0x18: 1s-expiry base (state2 @0x14018bc15; marked-slot @0x14018be80); stamped by 0x14018afc0 @0x14018aff7 */
    int32_t poll_pending_1c;  /* +0x1c: poll *out mirror, write-only in tick (store @0x14018bf5c; env copy via register @0x14018bf98) */
    uint8_t marked_20;        /* +0x20: disconnected flag (creator 0 @0x14018af14; 0x14018afc0 sets 1 @0x14018affa) */
    char pad_21[0xc7];
    char channel_rings_e8[0x100]; /* +0xe8: 8 sub-rings stride 0x20 (creator init @0x14018af3e; cleared by 0x14018afc0) */
    char pad_1e8[0x10];
    int32_t loss_1f8;         /* +0x1f8: byte source for stats +0x58 when >0x10000000 @0x14018beb0-0x14018bebf */
    char pad_1fc[0x04];
};                            /* sizeof 0x200 */

/* session159: correction to session158 slot-init bound.
   Creator 0x14018ae40 zero-stores are QWORD-wide: mov %r15,0x10(%rdi)
   @0x14018af0c covers +0x10 AND +0x14; mov %r15,0x18(%rdi) @0x14018af10
   covers +0x18 AND +0x1c. Dword re-stamps @0x14018af91/94 then write
   tick10=tick14=arg(ebp); +0x18/+0x1c remain 0. Prior session158 grep
   for "0x1c(%rdi)" therefore missed a real store -- slot+0x1c IS
   zero-initialized upstream, and the host-tick write-only store
   @0x14018bf5c is the only subsequent writer in the walked tick body.
   Grow helper 0x1408ed4d0 allocs the ring buffer via 0x1409b6adc with
   NO zero-fill (memcpy copies only); freshness comes solely from this
   creator zeroing, not from calloc. [slot+0x1f8] = queued-total dword
   at channel-queue-base(+0xe8)+0x110: enqueue += len @0x140189c85,
   flush -= chunk @0x140189f26; zeroed @0x14018af7d. */

/* session160: host ring removal lifecycle (0x14018b050) + slot destroy
   (0x1408dea40). Removal is swap-remove over the host ring
   {items+0x10,cap+0x18,head+0x1c,count+0x20} (stride 0x200): hit slot
   is replaced by the logical-last slot via a 0x200 stack temp (3 copies
   of 128B), then the logical-last slot memory is destroyed via
   0x1408dea40 and count decremented. Slot destroy frees ONLY the
   channel-queue scratch @ slot+0x1e8/+0x1f0 (gated on len!=0 && ptr!=0)
   and clears the 8 channel sub-rings @ +0xe8 (edx=0x20,r8=8) plus the
   embedded ring @ +0x28 (edx=0x18,r8=8); key/conn/tick fields are left
   for the caller/clear. Shrink policy at removal tail: new_count==0 ->
   inline buffer free (buf=NULL,cap=0, head untouched) bypassing grow;
   new_count!=0 -> grow(cap>>1) iff new_count < (cap>>1) && cap>0x20.
   Net effect: the grow helper's new_cap==0 path has NO traced caller
   (creator passes max(2cap,0x20); removal passes cap>>1>=0x11 or
   bypasses entirely). Miss path (key not found / count==0) returns
   with zero side effects -- no PEERS decl, no close, no envelope.
   Relative queue-header offsets (base = slot+0xe8): +0x100 scratch ptr
   (= abs +0x1e8), +0x108 scratch len (= abs +0x1f0), +0x110 queued
   total (= abs +0x1f8, session159). Destroy does not reset the total. */

/* session161: embedded-ring element teardown (closes session160 finding 4(i)).
   The destroy helper is the CRT eh-vector destructor iterator, NOT a ring
   clear: 0x14095c928 walks count*stride BACKWARD from base+count*stride,
   calling elem_dtor(elem) for each (via [0x140a97c10] = 0x1409dcec0 jmp-rax
   thunk, so a plain call). It does NOT free the array storage itself.
   In host_peer_slot_destroy_f (0x1408dea40) it runs twice:
     (slot+0xe8, stride 0x20, count 8, dtor 0x14018e090) @0x1408dea9a
     (slot+0x28, stride 0x18, count 8, dtor 0x14018e060) @0x1408deab4
   Element semantics (both F-verified this session):
     - 0x14018e090 channel-queue dtor: 20B trampoline to 0x1408db390.
       Element = one 0x20 ring {buf+0,cap+8,head+0xc,count+0x10} of
       0x10 {ptr,len(u32@+8)} elems. 0x1408db390 frees each elem buf iff
       len!=0 && ptr!=0 (per-elem gate), then frees the ring buf iff
       cap!=0 (else only zeroes head). NOTE: cap!=0 leg zeroes
       buf/cap/count @0x1408db3f6-fd but NOT head; cap==0 leg zeroes
       ONLY head @0x1408db402.
     - 0x14018e060 reassembly dtor: element = {buf+0,total_len+8(u32)};
       frees buf iff total_len!=0 && ptr!=0, zeroes both inside the
       free fallthrough (same unpaired-gate shape as the slot scratch).
   Queue-header tail (base = slot+0xe8): 8 rings * 0x20 = 0x100, so
   +0x100 scratch ptr / +0x108 scratch len / +0x110 queued_total
   (= slot+0x1e8/+0x1f0/+0x1f8, session159). The queued_total (+0x110)
   is clamped/reset by callers @0x14018a283 (enqueue clamp store) and
   zeroed at creation @0x14018af7d, but is NOT touched by either dtor:
   on a removal the total dies with the slot bytes (grow-overwrite or
   buffer-free discards them, session159/160 lifecycle). No new field
   offsets; header tail layout already in pw_f_host_peer_slot158. */
struct pw_f_host_channel_ring161 {
    void*    buf_00;        /* +0x00 ring buffer (elems = 0x10 {ptr,len}) */
    int32_t  cap_08;        /* +0x08 elem cap */
    int32_t  head_0c;       /* +0x0c head cursor */
    int32_t  count_10;      /* +0x10 live elem count */
    char     pad_14[0x0c];
};                          /* sizeof 0x20 */
struct pw_f_reassembly_buf161 {
    void*    buf_00;        /* +0x00 reassembly buffer */
    int32_t  total_08;      /* +0x08 total len (free gate) */
    char     pad_0c[0x0c];
};                          /* sizeof 0x18 */

/* session162: element ctors + close-notify clear (closes session161
   finding-4(i) ctor half + finding-4(ii) close-notify half).
   Ctor 0x14018dfa0 (21B) zero-stores {+0 qword, +8 dword, +0x10 qword}
   = the 0x18 reassembly element {buf+0,total_len+8}; the +0xc dword
   high half of the +8 qword lane is NOT written by the ctor.
   Ctor 0x14018dfc0 (25B) zero-stores {+0,+8 qwords, +0x10 dword,
   +0x18 qword} = the 0x20 channel ring {buf+0,cap+8,head+0xc,
   count+0x10}; the +0x14 dword pad lane is NOT written by the ctor.
   Both are eh-vector elements only (E8/E9 census 0), registered via
   forward-ctor 0x14095c9f8 at host creator @0x14018af38/af69 and
   client ctor window @0x14018de1d/de4f.
   Close-notify 0x14018afc0 (139B, 3 .pdata frags): rcx is UNUSED
   (never read) -- contract is (entry rdx, tick r8d). Early-out iff
   byte[entry+0x20]!=0. Else: [entry+0x18]=tick @0x14018aff7,
   byte[entry+0x20]=1 @0x14018affa, Steam control {2} send via
   0x140189a70(conn=[entry+8]) @0x14018afeb (result discarded),
   8x { 0x1408db390(entry+0xe8+i*0x20) @0x14018b013; dword[ring+0x18]=0
   @0x14018b01c }, then dword[entry+0x1f8]=0 @0x14018b02f
   (queued_total) -- unlike slot-destroy 0x1408dea40. Scratch
   (+0x1e8/+0x1f0) and reassembly (+0x28) lanes are untouched.
   Per-ring +0x18 lane zeroed here is the dword at ring+0x18
   (absolute slot+0x100+i*0x20); it is NOT the queued_total. */
struct pw_f_host_channel_ring162 {
    void*    buf_00;        /* +0x00 ring buffer */
    int32_t  cap_08;        /* +0x08 */
    int32_t  head_0c;       /* +0x0c */
    int32_t  count_10;      /* +0x10 */
    char     pad_14[0x04];  /* +0x14 pad lane (ctor dword store @0x14018dfce covers +0x10 only) */
    uint32_t lane_18;       /* +0x18 zeroed by close-notify @0x14018b01c (per-ring lane) */
    char     pad_1c[0x04];
};                          /* sizeof 0x20 */

/* session163: overflow-stats callee + client close-mirror (closes
   session162 finding-5(i)/(ii)/(iv)).
   Stats adder 0x140189760 (118B): edi=ecx; getter 0x140189630 ->
   DAT_140d06780 singleton; lock; dword[sg+0x58] += edi @0x1401897b9;
   unlock tail-jmp. The +0x58 lane is the overflow counter (A:150).
   Failed-drain time (site d): 0x14018c650 stores time_ms @0x14018c66f
   to [rbp+0x40], reloads r15d @0x14018c940, r8d=r15d @0x14018ca06 --
   ONE time value feeds poll (edx @0x14018c672) AND close-notify.
   Client twin: latch 0x14018a010 (first-writer byte+0x262/reason+0x264,
   mutex +0x210) + teardown 0x14018a580 (clients--, type2 packet queued
   @client+0x268, Steam vtable+0x18 close, byte+0x261=1). NO mode2 send,
   NO ring clear, NO queued reset -- the 8-ring clear is host-slot-only.
   Client queued_total abs obj+0x1e8 (ctor zero @0x14018de62 via
   rbx=obj+0xd8+0x110; tick cmp @0x14018a930) -- NOT reset by teardown.
   Obj dtor 0x14018e1a0 clears packet/cmd queues + fragment ring +0x1f0
   + scratch +0x1d8 and eh-iterates both embedded rings (0x14095c928). */
struct pw_f_client_obj163 {
    int32_t  state_00;          /* +0x00 tick state */
    int32_t  poll_ts_04;        /* +0x04 (intake param store @0x14018a0c8) */
    char     pad_08[0x08];
    uint64_t target_10;         /* +0x10 steam target */
    char     pad_18[0x1c0];     /* +0x18..+0x1d7 (ctor +0x18 ring hdr 0x18B + +0xd8 chan base) */
    void*    scratch_ptr_1d8;   /* +0x1d8 (dtor free @0x14018e246) */
    int32_t  scratch_len_1e0;   /* +0x1e0 */
    char     pad_1e4[0x04];
    int32_t  queued_1e8;        /* +0x1e8 queued_total (cmp @0x14018a930) */
    char     pad_1ec[0x04];
    char     frag_ring_1f0[0x20]; /* +0x1f0 fragment ring (dtor 0x1408db2f0 @0x14018e21f) */
    char     mutex_210[0x50];   /* +0x210 client mutex (latch/teardown gate) */
    char     pad_260[1];
    uint8_t  torn_261;          /* +0x261 teardown flag (set @0x14018a746) */
    uint8_t  failed_262;        /* +0x262 failed latch (first-writer @0x14018a073) */
    char     pad_263[1];
    int32_t  fail_reason_264;   /* +0x264 reason (store @0x14018a07a) */
};                              /* sizeof 0x268 (obj is 0x358; tail queues beyond) */

/* session164: client holder-release chain + stats singleton + client+0x04
   stamp resolution (closes session163 finding-5(i)/(iii); supersedes A 21:10
   finding-2 tick-half "no read" bound).
   Holder {ptr+0, refcount+8} 0x10: release 0x14018e2a0 decls refcount,
   on zero calls dtor 0x14018e1a0(obj) then frees obj (0x358) + holder
   (0x10), null-stamps holder. Sites: api owner @0x14018d572, session
   teardown @0x14018dd91, subobj teardown @0x14023efad (holder-shaped
   inline), factory @0x14023ecd8 (subobj+0x140 holder embedded).
   Stats getter 0x140189630: mutex@+0x00, 8 int32 counters +0x50..+0x6c,
   TLS idx 4 = function-local-static slot (edx=4 @0x140189636).
   client+0x04 = 60s liveness anchor: tick readers compare esi(ms)-
   [+0x04] > 0xea60 @0x14018a862/a970/aa83 (reasons 0/5/4); intake stores
   QPC-ns-lo @0x14018a0c8 (pollution window -- runtime reachability unproven).
   +0x08 = 1s ping gate (@0x14018aa6b), +0x0c = 1s poll gate
   (@0x14018a947). Tick esi = time_ms_since_start @0x14018a7bc (sole dest).
   field glosses ONLY -- no offset moved vs pw_f_client_obj163. */
struct pw_f_ref_holder164 {
    void*    inner_ptr_00;     /* +0x00 holder block (0x10) */
    int32_t  refcount_08;      /* +0x08 decl/cmp0 gate (@0x14018e2bf/c5) */
    char     pad_0c[0x04];
};                             /* sizeof 0x10 */

struct pw_f_net_stats164 {
    char     mutex_00[0x50];   /* +0x00 lock (init 0x14095e8a0 edx=2 @0x140189680) */
    int32_t  queued_50;        /* +0x50 enqueue add @0x140189cdb */
    int32_t  recv_54;          /* +0x54 reassembly add @0x140189739 */
    int32_t  overflow_58;      /* +0x58 overflow add @0x1401897b9 */
    int32_t  sent_5c;          /* +0x5c send add @0x140189839 + mark incl @0x140189b55 */
    int32_t  polled_60;        /* +0x60 polled add @0x14018c4b4 */
    int32_t  clients_64;       /* +0x64 gauge incl @0x14018ab86 / decl @0x14018a5e7 */
    int32_t  hosts_68;         /* +0x68 gauge incl @0x14018c0ff / decl @0x14018b991 */
    int32_t  peers_6c;         /* +0x6c gauge incl @0x14018aeab / decl @0x14018b10d + @0x14018b9f0 */
};                             /* sizeof 0x70 */

/* session165: singleton+0x104 seasonal-flags dword (flag-2 setter trace).
   Absolute singleton object 0x140d06810 (accessor 0x140296940, ctor 0x1402963c0).
   The +0x104 dword is written ONLY by the snapshot-copy tail in
   0x1402969a0 (zero @0x140296b35 then orl $1/$2 @0x140296b69/b7a, gated dl!=0)
   and by the three handshake inline-exchange legs (client applier
   0x14085eb7c, host producer 0x140852508, save-load entry 0x140846fcc);
   ctor zeroes it @0x140296419 (abs 0x140d06914) before calling the copy fn
   with dl=1. Readers test individual bits (testb $1/$2) or the mask word
   (test %ecx,[rax+0x104] with ecx=[elem+0x1ec]). The getter 0x140296920
   (singleton+0x104 pointer) has 18 callers; every one passes the pointer
   to 0x14017b2b0 (bucket membership probe) -- no direct store via it in
   the walked windows. Field names for bits 0/1 beyond "seasonal window"
   are NOT proven (date-window body 0x1409b6258 not fully decoded). */
struct pw_f_global_singleton_d06810_ext165 {
    uint8_t _pad_00[0x104];
    int32_t seasonal_flags_104;
    uint8_t byte_108;
};

/* session166: MSVC tm layout proven by breakdown stores in 0x1409b5f84 (field names from store order + cumulative tables @0x140ab8458/0x140ab8490, pefile this session); offsets only */
struct pw_f_crt_tm_166 {
    int32_t tm_sec_00;
    int32_t tm_min_04;
    int32_t tm_hour_08;
    int32_t tm_mday_0c;
    int32_t tm_mon_10;
    int32_t tm_year_14;
    int32_t tm_wday_18;
    int32_t tm_yday_1c;
    int32_t tm_isdst_20;
    int32_t _pad_24;
};

/* session167: flag twins + CRT heap wrappers + physics event applies.
   Flag twins (NO .pdata, gap prev 0x14017b1f0-0x14017b289, next
   0x14017b330-0x14017b35a, pefile bisect): dword RMW at 0x14017b2d0
   and qword read at 0x14017b300. Shift masking is x86-cl semantics
   (5-bit for 32b bts/btr/shl, 6-bit for 64b shl) -- part of the contract.
   CRT wrappers: heap handle dword-global at 0x140ced640 (qword load
   in 0x1409c246c/0x1409c1604); TLS index dword at 0x140cbc4f0 in
   0x1409c1efc. The session166 getter cache lane [block+0x68] holds a
   HeapAlloc block, never freed by the ecx=0 calls (null-noop). */
struct pw_f_flag_twins_167 {
    uint32_t dword_flags_00;    /* 0x14017b2b0 test / 0x14017b2d0 assign */
    uint32_t _pad_04;
    uint64_t qword_flags_08;    /* 0x14017b300 test (8-byte load) */
};

/* session167: event-holder/box/cylinder apply lanes (session151 builders).
   Holder is 0x10: {ptr+0 (vt), body+8}. Apply slot1 steals body+8
   (nulls it), pushes body into scene ring (box: scene+0x48, cylinder:
   scene+0x60), then builds a derived shape object (alloc via fnptr
   [0x140cc36d8]=0x14015a790, ecx=0x80) and stores it at body+0x148
   (box path), retiring the old value via slot0 edx=1 first. */
struct pw_f_event_holder_167 {
    void *vt_00;
    void *body_08;
};
struct pw_f_phys_body_ext167 {
    uint8_t _pad_00[0x148];
    void *derived_148;
    float floats_150[3];
    uint8_t byte_15c;           /* box: [body+0x15c/0x15d] -> apply args */
    uint8_t byte_15d;
};

/* session168: capsule/sphere physics-event applies + shared applies.
   Capsule slot1 (0x14019f860, NO .pdata) is a 25B thunk: steal body+8,
   lea scene+0x90 ring, rdx=[scene+0x20], jmp capsule_push_helper
   0x1408da060. Sphere slot1 (0x14019f6e0, NO .pdata): same with ring
   scene+0x78 -> sphere_push_helper 0x1408da0e0. Helpers push body,
   build derived shape (alloc fnptr [0x140cc36d8], size 0x70+0x10),
   store at body+0x148 (retiring old via slot0 edx=1), then call shared
   apply 0x14019af00(body, [scene+0x20], derived, byte159/158 flags).
   Capsule helper delegates shape build to 0x14019b820 (clamps
   [body+0x150] to [0.01,256000] f32s, type-switch [body+0x15c] 0..3:
   ->0x1400f9a50 / 0x1400f9950 / inline btCapsuleShape 0x140ae5c10).
   Sphere helper builds inline (btSphereShape 0x140ae4ef8 chain).
   Destroy twins (0x14019f880 capsule / 0x14019f700 sphere) remove from
   rings scene+0x90/+0xa8(capsule-tree)/+0x78 via 0x1408d9f20, calling
   bt-remove 0x14019b360. Convex-mesh apply 0x14019f8e0 (ring +0xc0)
   builds via 0x14019c960 then shared apply + flags [b8+0x1a0]|=0x20. */
struct pw_f_phys_body_ext168 {
    uint8_t _pad_00[0x148];
    void *derived_148;
    float floats_150[3];
    int32_t type_15c;
    uint8_t byte_159;
    uint8_t byte_158;
    float radius_08;
};

/* session169: capsule axis sub-builders + prebuilt-mesh apply.
   Sub-builders 0x1400f9a50 (Z, [obj+0x70]=2, vt 0x140ae5aa0) and
   0x1400f9950 (X, [obj+0x70]=0, vt 0x140ae5b58) share the btCapsuleShape
   prefix (vt 0x140ae5db8->6008->4df8->5c10, type 0xa); halfExtent lanes:
   Z: radius pair [+0x40], half*0.5 [+0x50]; X: half*0.5 [+0x40],
   radius pair [+0x48]. Default inline in 0x14019b820 is axis-Y
   (vt 0x140ae5c10, [obj+0x70]=1). Prebuilt-mesh apply 0x14019fad0
   (vt 0x140aeb4c0 slot1) steals body, pushes ring scene+0xd8, calls
   shared apply with derived=[body+0x150] (no builder call), then
   [rigid+0x1a0]|=0x28. Convex destroy 0x14019f990 is steal-free
   remove on ring scene+0xc0 (bt-remove 0x14019b360 + slot0 retire).
   Shared-apply callees: transform-init 0x1401397a0 (out+0x90=derived,
   radius at +0x00), rigid-init head 0x140139900 ([rigid+0x1f0]=2,
   clamp [transform+0xc0/c8] -> [+0x4a0]), copy 0x14019ab40
   (cb690-init dst subs then 0x80B temp copy), defaults 0x1400d8780
   (btCollisionObject 0x140ae4a80 base init before btRigidBody restamp). */
struct pw_f_bt_capsule_shape169 {
    void *vt;
    int32_t type_08;
    int64_t pad_10;
    int32_t neg1_18;
    int32_t pad_1c;
    double ident_20;
    double ident_28;
    double ident_30;
    int64_t zero_38;
    double half_40;
    double radius_48;
    double half_50;
    int64_t zero_58;
    double radius_60;
    int32_t pad_68;
    int32_t pad_6c;
    int32_t axis_70;
};

/* Session170: rigid-init tail + temp builder + compound holder.
   Rigid body 0x140139900 tail walked full: clamp lanes
   [transform+0xc0]->[rigid+0x4a0], [transform+0xc8]->[rigid+0x4a8]
   (clamp [0,1]); identity/inertia lanes +0x4b0(byte)/+0x4b8..+0x4d0,
   +0x4d8/+0x4e0/+0x4e8(ptr); id lane +0x510=8, +0x514=counter
   [0x140cfd8c8]++; mass leg 0x14013a370, mass-props head 0x14013a490.
   Temp builder 0x1400d4970 (dref-lane qword copy into 0x60B temp).
   Compound holder vt 0x140b8f488 slot0 0x1401a8f70 (0x18 free),
   slot1 0x14019fcb0 (ring scene+0xf0). Base dtor 0x1401a8f40 (0x10). */
struct pw_f_rigid170 {
    char _00[0x1f0];
    int32_t f1f0;
    char _1f4[0x390-0x1f4];
    void *z390;
    void *z398;
    double f3e0;
    double f3e8;
    double f3f0;
    char _3f8[0x4a0-0x3f8];
    double clamp4a0;
    double clamp4a8;
    uint8_t b4b0;
    char _4b1[7];
    void *f4b8;
    void *f4c0;
    void *f4c8;
    void *f4d0;
    void *f4d8;
    void *f4e0;
    void *f4e8;
    char _4f0[0x510-0x4f0];
    int32_t f510;
    int32_t f514;
    char _518[0x560-0x518];
    double f560;
    double f568;
    double f570;
    void *z578;
    char _580[0x5e0-0x580];
    void *z5e0;
};
struct pw_f_xformtemp170 {
    double t00;
    double t08;
    double t10;
    double t18;
    double t20;
    double t28;
    double t30;
    double t38;
    double t40;
    double t48;
    double t50;
    double t58;
};

/* Worker F session171: NETWORK panel/chart label resolution (closes session164 finding-5(i) open item).
   Builder 0x1401db830 (.pdata 0x1401db830-0x1401dc220) stores attach-returns at container+0x38 (send),
   +0x40 (recv), +0x48 (loss). POLARITY (verified session171_builder.txt): the "send"@0x140b91c5c /
   "recv"@0x140b91c8c / "loss"@0x140b91c70 temps feed 0x88-byte holder objects (0x1401d3120) pushed into
   parent rings (send->r15+0x28 @0x1401dbf53, recv->r12+0x28 @0x1401dc07b, loss->r13+0x28 @0x1401dc191);
   the chart init 0x1408d67e0 receives the "KBs"@0x140b91c48 temp as its title arg (rdx) in all three legs
   (@0x1401dbfb5/0x1401dc0dd/0x1401dc1f3), copied to chart+0x138 (ptr@+0 zeroed @0x1408d6902, len@[+8] from
   title+8 @0x1408d690d, grow 0x14017ca10 @0x1408d6915, append 0x1409a1120 @0x1408d6927). Do NOT cite
   chart+0x138 as holding send/recv/loss. Init dword pair (r9) -> chart+0x120/+0x124 @0x1408d6930/3a;
   builder passes lea [rbp+0x40] in all legs (@0x1401dbfa2/0x1401dc0ca/0x1401dc1e0); send stores
   {0xff4080ff,0xff40ff40} @0x1401dbe9f/a6 with no intervening store to that slot before recv/loss inits
   (interval grep session171) -- pair carries over; NOT separately stored per leg.
   Feed 0x1408d5b20 writes NO title: it formats trunc(max_value*scale) with "%d"@0x140b84bdc via
   0x1400923b0 @0x1408d5ef2 into a local temp then assigns into chart+0x28 via 0x1401ba790 @0x1408d5f43
   (assign body NOT walked). Scale chart+0x128 = init xmm2 arg @0x1408d68e2; builder loads f32
   0x140bb3d74 = 0.0009765625f (1/1024) pefile this session. Title struct lanes proven: ptr+0, len(qword)+8;
   +0x10 lane NOT read in walked scope -- typed as opaque 0x18 block, NOT pw_msvc_string. */
struct pw_f_ui_chart171 {
    uint8_t  _00[0x28];
    uint8_t  vec28[0x18];     /* +0x28: ctor 0x1401b9fd0 @init (also +0x70); feed assigns max-text temp via 0x1401ba790 -- element layout NOT walked */
    uint8_t  _40[0xc0-0x40];
    void*    buf_c0;          /* +0xc0: vertex-buffer holder ([chart+0xc0]+0x30 = vertex array in feed @0x1408d5cf9) */
    uint8_t  _c8[0x100-0xc8];
    int32_t* series1;         /* +0x100 */
    uint32_t count1;          /* +0x108 */
    uint8_t  _10c[4];
    int32_t* series2;         /* +0x110 */
    uint32_t count2;          /* +0x118 */
    uint8_t  _11c[4];
    int32_t  flags120;        /* +0x120: init r9 dword0 */
    int32_t  flags124;        /* +0x124: init r9 dword1 */
    float    scale128;        /* +0x128: init xmm2 (0.0009765625f) */
    int32_t  max_value;       /* +0x12c */
    int32_t  series_count;    /* +0x130 */
    uint8_t  _134[4];
    uint8_t  title138[0x18];  /* +0x138: {char* ptr+0, uint64 len+8 (init stores), +0x10 unread in walked scope} */
};                            /* size >= 0x150; title138 offset 312 */

/* Worker F session172: chart text-vector member layout (closes session171 finding-5(i)/(ii)).
   Feed 0x1408d5b20 assigns max-text into chart+0x28 via text-rebuild 0x1401ba790
   (call @0x1408d5f43: rcx=lea chart+0x28 @0x1408d5f37, rdx=r13 arg2 @0x1408d5f40,
   r8=lea temp-string @0x1408d5f3b; rebuild body .pdata 0x1401ba790-0x1401ba987).
   Member-init 0x1401b9fd0 (.pdata 0x1401b9fd0-0x1401ba063) inits BOTH chart+0x28
   (@0x1408d6849) and chart+0x70 (@0x1408d6852) -- same 0x48-byte class:
     +0x00 qword = 1.0f,1.0f f32 pair (0x3f800000) @0x1401b9fe7
     +0x08 qword = 0 @0x1401b9ff1
     +0x10 qword = 0 @0x1401b9ff5
     +0x18 dword = 0x3f800000 (1.0f) @0x1401b9ffd
     +0x20 qword = 0 @0x1401ba007
     +0x28 qword = 0 @0x1401ba00b  <-- GEOMETRY POINTER (rebuild reads [text_obj+0x28]
                                     @0x1401ba86a, zeroes @0x1401ba882, sets @0x1401ba895)
     +0x30..+0x43: 4x 5-byte cadettes via 0x1401ba070 (dword=-1, byte+4=0) + tail
                    re-asserts @0x1401ba027-4e (stride is 5 BYTES, not 0x30 -- the
                    old "0x30-stride members" gloss in SYMBOLS-C:1706 is wrong;
                    do not propagate it).
   Rebuild 0x1401ba790: temp-str16 copy {ptr,len} via 0x14017ca10+0x1409a1120,
   scan 0x1401ba080, measure 0x1401ba420 (countout [rbp+0x77]), buffer init
   0x1408d0120 (verts count*4, idx count*6), quad build 0x1401bab30, erase-old
   0x1408d7ef0(pool+0x180) when geom!=0, create 0x1401b2d10(pool) when count!=0,
   sorted-insert x2 0x1408bce20(pool+0x1c8), field swaps + frees (0x1409b6ac0).
   Graph twin 0x1408d6340 does the identical pair: +0x28 @0x1408d65a1 and
   +0x70 @0x1408d6752 -- do NOT cite chart+0x28 as chart-only; it is the shared
   text-draw-elem class. vec28 in pw_f_ui_chart171 is this class start:
   chart+0x28 == elem+0x00, chart+0x50 == elem+0x28 (geom ptr). */
struct pw_f_ui_text_draw_elem172 {
    float    scale_pair[2];       /* +0x00: {1.0f,1.0f} pair */
    uint64_t lane08;              /* +0x08: 0 at init */
    uint64_t lane10;              /* +0x10: 0 at init */
    float    scale18;             /* +0x18: 1.0f at init */
    uint8_t  _1c[4];
    uint64_t lane20;              /* +0x20: 0 at init */
    void*    geom28;              /* +0x28: geometry ptr (rebuild-managed) */
    uint8_t  cadettes[0x14];      /* +0x30..+0x43: 4x {dword -1, byte 0} stride 5 */
};                                /* size 0x48 */

/* Worker F session173: text layout pipeline (closes session172 finding-5(i) all legs).
   Rebuild 0x1401ba790 calls: scan 0x1401ba080 @0x1401ba805, measure 0x1401ba420
   @0x1401ba832, buffer init 0x1408d0120 @0x1401ba84c, quad build 0x1401bab30
   @0x1401ba865, geometry create 0x1401b2d10 @0x1401ba88d. Second caller of
   scan/measure/quads is into-existing 0x1401ba990 @0x1401baa05/32/cc (409B,
   .pdata 0x1401ba990-0x1401bab29) -- same 3-stage pipeline, LIVE inline resize
   (cmp [rdi+8] @0x1401baaa55 before alloc) vs bufinit dead-check below.
   Text obj lanes walked (scan/meas/quad agree): +0x00 scale (total-h @0x1401babe2-ed,
   member-init pair low f32), +0x04 align mode int (table 0x1401bb08c),
   +0x08 box width f32 (member-init 0), +0x0c box/lineH-A f32 (member-init 0),
   +0x10 max line width OUT (quad @0x1401babb0, member-init 0), +0x14 total_h OUT
   (quad @0x1401bac08), +0x18 glyph scale f32 (member-init 1.0f @0x1401b9ffd),
   +0x20 font ptr (scan gate @0x1401ba0ad), +0x28 geometry ptr (session172).
   Do NOT retype pw_f_ui_text_draw_elem172 lanes: +0x00 pair splits scale0/align4;
   +0x08/+0x10 stay qword 0 in member-init (quad writes f32 at +0x10);
   +0x18 dword 1.0f == glyph scale. No existing TYPES-F offset changed. */
struct pw_f_glyph_rec173 {
    void*    fontglyph;    /* +0x00: 0x1401b9630 result, or 0 for newline slot */
    uint32_t cp;           /* +0x08: decoded codepoint */
    int16_t  advance;      /* +0x0c: 0x1401b8d90 result (short) */
    uint8_t  _0e[2];
    void*    pen;          /* +0x10: text_obj+0x30+5*depth (cadette ptr) */
    uint32_t word_idx;     /* +0x18 */
    uint8_t  _1c[4];
};                         /* size 0x20 (32B) -- setcap allocs count<<5 @0x1408d7a6e */

struct pw_f_line_rec173 {
    uint32_t start;        /* +0x00: first glyph index */
    uint32_t end;          /* +0x04: count (lines) */
    float    width;        /* +0x08: sum advance*scale */
    uint32_t word_idx;     /* +0x0c: [glyph+0x18]+1 of line start */
};                         /* size 0x10 -- div-append slot*0x10 @0x1401ba4a2 */

struct pw_f_text_buf173 {
    void*    vbuf;         /* +0x00 */
    uint32_t vcap_bytes;   /* +0x08: 24*vcount */
    uint8_t  _0c[4];
    void*    ibuf;         /* +0x10 */
    uint32_t icap_bytes;   /* +0x18: 2*icount */
    uint8_t  _1c[4];
    uint32_t vcount;       /* +0x20 */
    uint32_t icount;       /* +0x24 */
};                         /* size 0x28 (40B) -- stack temp in rebuild @[rbp+0xf] */

struct pw_f_text_obj173 {
    float    scale0;       /* +0x00: f32 pair low (member-init 1.0f) */
    int32_t  align4;       /* +0x04: mode from scale_pair high qword lane08 split */
    float    boxw8;        /* +0x08 */
    float    boxA_c;       /* +0x0c */
    float    max_line_w10; /* +0x10: OUT, quad maxss loop */
    float    total_h14;    /* +0x14: OUT, quad total-h lane */
    float    glyph_scale18;/* +0x18: member-init 1.0f */
    uint8_t  _1c[4];
    void*    font20;       /* +0x20 */
    void*    geom28;       /* +0x28 (cf. pw_f_ui_text_draw_elem172.geom28) */
};                         /* size 0x30 visible prefix of 0x48 elem */

struct pw_f_geom_obj173 {
    void*    vt;           /* +0x00: 0x140b16ac0 mm_resource_geometry final stamp */
    int32_t  refcount;     /* +0x08: 1 at create (incl @0x1401b2d8f) */
    uint8_t  _0c[4];
    uint64_t lane10;       /* +0x10: 0 at create */
    uint64_t lane18;       /* +0x18: 0 at create */
    uint64_t lane20;       /* +0x20: 0 at create */
    void*    lane28;       /* +0x28: verts-initted by rebuild field swaps (session172) */
    uint8_t  tail30[0x68-0x30];
};                         /* size 0x68 alloc @0x1401b2d19 */

/* session174 (F): [peer+0x98] record-pointer provenance (closes session157
   finding-5(ii) voice-gate semantics). Two distinct peer structs share the
   +0x98 slot name; do NOT merge:
   - HOST peer record (alloc 0x1a8, ctor 0x14023f780->0x14023f880): +0x98 is
     the CHARACTER record pointer (0x5e8 object from spawner 0x1405464e0),
     stamped ONLY by get_or_create 0x1405f2950 @0x1405f2cee (unconditional
     [elem+0x98]=rec after ring scan; NO factory/teardown clear -- teardown
     frees elem whole). Voice case-3 gate [sender+0x98]!=0 @0x14085646e is
     therefore "sender has a bound character record", NOT an admin gate.
   - CLIENT remote elem (alloc 0xc0, memset+0x14023f880): +0x98 born 0, never
     written by factory 0x14023fa20; teardown 0x14023fe40 frees whole.
   Rec lanes used by gate readers: rec+0x00 state word, +0x08 category,
   +0x90 holder ptr -> obj, +0x98 id int32 (ring1 key -- DIFFERENT object,
   do not confuse with peer+0x98), +0x128 reuse key, +0x240 init block,
   +0x288 obj flag (on [[rec+0x90]]), +0x42c peer_id, +0x430 steamid,
   +0x4c8 name str16, +0x4d8 self byte, +0x4e8 clear-on-init dword. */
struct pw_f_peer174_rec_prefix {
    uint32_t state_00;       /* +0x00: 4 = ring2-created (session89) */
    uint32_t _pad_04;
    uint32_t category_08;    /* +0x08 */
    uint8_t  _pad_0c[0x84];  /* +0x0c..0x8f */
    void*    holder_90;      /* +0x90: -> obj (obj = [holder]) */
    uint8_t  _pad_98_120[0x90]; /* +0x98..0x127 (incl int32 id_98 @+0x98) */
    uint32_t reuse_128;      /* +0x128: 0 = fresh (cleared @0x1405f2cad) */
    uint8_t  _pad_12c[0x114]; /* +0x12c..0x23f */
    uint8_t  init_240[0x10]; /* +0x240: transform-init via 0x140266a40 @0x1405f2abc */
    uint8_t  _pad_250[0x1dc]; /* +0x250..0x42b */
    uint16_t peer_id_42c;    /* +0x42c */
    uint16_t _pad_42e;
    uint64_t steamid_430;    /* +0x430 */
};                           /* prefix to +0x438 (full rec 0x5e8) */

/* session175: rec+0x240 init block (0x140266a40, NO .pdata owner -- closes
   session174 finding-5(i)). 54 stores, offsets +0x0c..+0x13c rel block,
   ZERO calls, sole caller get-or-create @0x1405f2abc (rcx=rec+0x240).
   Repeating 0x1c unit x11 (base block+0x0c): qword+0x00=0, dword+0x08=0,
   dword+0x0d=-1, byte+0x18=0. Tail specials: unit2 qword=15 then
   float[0x140cf6bb0]->+0x48rel, dword[0x140cf6ba8]->+0x4crel; unit3
   qword=6 then float[0x140cf64a8]->+0x64rel, dword[0x140cf64a0]->+0x68rel
   (rel = block-relative; abs rec+0x288/+0x28c/+0x2a0/+0x2a4 -- note +0x288
   abs collides numerically with [[rec+0x90]]+0x288 flag lane, DIFFERENT
   object, do not merge). On-disk .data bytes are image-initial only;
   runtime values not claimed. Span 0x140; +0x00..0x0b unwritten here. */
struct pw_f_rec_init240_175 {
    uint8_t head_00_0b[0x0c]; /* +0x00..0x0b rel block: unwritten by 0x140266a40 */
    uint8_t units_0c_13f[0x134]; /* +0x0c..0x13f: 11x 0x1c units (see comment) */
};

/* session176 (F): [peer+0x108] out-envelope provenance (closes the
   session157/139 [r13+0x108] ring owner class item). Host peer record
   (alloc 0x1a8, ctor 0x14023f780) field +0x108 holds a pointer to a
   0x30-byte c_network_message_server_to_client_update envelope object
   created lazily by 0x14023da30 (type 8 @+0x08, vt 0x140b0f860 COL
   0x140bd0278 TD .?AUc_network_message_server_to_client_update@@).
   Envelope layout proven in 0x14023da30 body: +0x00 vt, +0x08 type=8,
   +0x10 first dword (ctor-zeroed then a2), +0x14 second dword (a3),
   +0x18 embedded ring header {items+0x18, cap+0x20, head+0x24,
   count+0x28} -- the +0x18 ring is the per-peer s2c out-queue every
   [peer+0x108]+0x18 push targets (voice case-3 legs @0x140856774/
   67c4/6856, peertr/net_stats legs @0x14086be00/c043, host-producer
   currency leg @0x1408531d3). Peer ctor zeroes +0x108 @0x14023f7e6;
   sole writers are the two 0x14023da30 call sites (set_loaded
   @0x1408531c9, fixed-step sweep @0x14086a885). Do NOT merge with the
   0xc0 remote-elem +0x98 lane (different alloc/ring) or with
   [peer+0x98] (character-record pointer, session174). */
struct pw_f_peer108_envelope176 {
    void*    vt;           /* +0x00: 0x140b0f860 */
    uint64_t type_08;      /* +0x08: 8 */
    uint32_t field_10;     /* +0x10: a2 (ctor: [api+0x33c] / [host+0x33c]) */
    uint32_t field_14;     /* +0x14: a3 (ctor: 0 / [host+0x33c]) */
    void*    ring_items;   /* +0x18: embedded ring items */
    uint32_t ring_cap;     /* +0x20 */
    uint32_t ring_head;    /* +0x24 */
    uint32_t ring_count;   /* +0x28 */
};                         /* size 0x30 */

/* session177 (F): fixed-step sweep drain-before-remint ordering (closes
   session176 finding-5(i) sweep-overwrite bound). Game ctx -> api (r9/rdi)
   -> session subobj [api+0x188] (r8). Tick driver 0x14084cc80 gates on
   DAT_140cef64f @0x14084ce76: clear -> network_session_tick 0x14086cfa0
   @0x14084cea0; set -> accumulator loop calls fixed-step 0x14086a4c0
   @0x14084d0ee (backlog cap ce488, interval 1000/ce3e0). Inside fixed-step:
   flush 0x140240640(api) @0x14086a842 BEFORE sweep; sweep iterates
   api+0x1c0 ring and mints a fresh 0x30 envelope per peer via 0x14023da30,
   unconditional [peer+0x108]=rax @0x14086a885; host producer 0x140851de0
   @0x14086ab2b AFTER sweep pushes into the fresh envelope+0x18.
   Flush online leg moves self-peer +0xc0/+0xf0 queues into session
   +0xd8/+0xf0 via pop-front 0x1408d2320 -- it does NOT touch [peer+0x108]
   or envelope+0x18 (no 0x108 refs in flush body). So the sweep's
   unconditional store orphans only the previous envelope object (still
   queued in peer+0xd8, serialized by slot0 0x14023c1e0 -> 0x140228c00);
   queued events inside it are not lost. Peer+0x108 is a per-step
   snapshot pointer, not a stable queue owner. Do NOT merge with the
   set_loaded lazy leg @0x1408531c9 (reuse-if-nonnull) -- the sweep is
   the unconditional second writer, now ordered after the flush. */
struct pw_f_fixedstep_sweep177 {
    uint8_t  _pad_000_187[0x188]; /* +0x000..0x187: api prefix (not walked here) */
    void*    sess_188;     /* +0x188: [api+0x188] session subobj (r8 in flush) */
    void*    ring190_items;/* +0x190: api+0x190 ring items (flush self-scan) */
    uint32_t ring198_cap;  /* +0x198 */
    uint32_t ring19c_head; /* +0x19c */
    uint32_t ring1a0_count;/* +0x1a0 */
    uint8_t  _pad_1a4_1bf[0x1c]; /* +0x1a4..0x1bf */
    void*    ring1c0_items;/* +0x1c0: api+0x1c0 ring items (sweep source) */
    uint32_t ring1c8_cap;  /* +0x1c8 */
    uint32_t ring1cc_head; /* +0x1cc */
    uint32_t ring1d0_count;/* +0x1d0 */
    uint8_t  _pad_1d4_33b[0x168]; /* +0x1d4..0x33b (incl tick lanes) */
    uint32_t tick_33c;     /* +0x33c: envelope a2 stamp source [api+0x33c] */
};                         /* api prefix to +0x340 (session subobj +0xd8/+0xf0 inside [api+0x188]) */

struct pw_f_ring_hdr177 {
    void*    items;        /* +0x00 */
    uint32_t cap;          /* +0x08 */
    uint32_t head;         /* +0x0c: pop-front start % cap (0x1408d2320) */
    uint32_t count;        /* +0x10 */
};                         /* size 0x14 visible header (ring stride 8B/elem) */

/* session178 (F): nested s2c serializer + host wire-send consumer
   (closes session177 finding-5(i)/(iii) static halves).
   network_event_ring_serialize @0x140228c00 (.pdata ..0x14022b6d4):
   stream {cursor+8, remaining+0x10, mode+0x14}; ring {items+0, cap+8,
   head+0xc, count+0x10} (signatures: rcx=ring, rdx=stream).
   - mode==1 (write): count u32 written iff remaining>=4 else silent
     skip (jb @0x140228c36 -> loop still runs); per elem in ring
     iteration order: subtype dword [elem+8] written iff rem>=4
     (silent skip @0x140228caa, slot0 still called with stale type),
     then slot0 call *([elem]+0) with rdx=stream.
   - mode!=1 (read): count u32 read iff rem>=4 else 0 (silent);
     test r15d==0 -> exit @0x140228d02; per item: type edx read iff
     rem>=4 else 0; range (edx-1)<=0xc3 else exit @0x140228d51
     (remaining items dropped, partial ring kept); JT @0x14022b3c4
     (196 entries, all inside this fn); factory alloc+subtype+vt+
     slot0-call+push via 0x1408f4750; tail @0x14022b385:
     r8d=[stream+0x8]-r12(consumed cursor delta), last-elem accessor
     0x1408d4190(ring)->[+0xc]=r8d, r15d-- loop. Write-mode overflow
     note: jae @0x140228d43 consumes 4B unconditionally when rem>=4
     path taken at 0x14022b3a3 (mov r14d,(r12)).
   Host wire-send consumer network_session_host_send_flush @0x140240a70
   (.pdata ..0x140240e80): per api+0x190 peer: local ([peer+0xa0]!=0)
   pop-front peer+0xd8/+0xf0 -> session [api+0x188]+0xc0/+0xf0;
   remote: outer-serialize peer+0xd8 (chan0) / temp ring from
   peer+0xf0 (chan1) via 0x14023cc80 mode1, aligned-copy, stats
   [peer+0x124]/[api+0x148]/[peer+0x128], enqueuer 0x14018d680,
   clear source ring 0x1408d3f20. [peer+0xd8] envelopes drain HERE
   (not via [peer+0x108] slot) -- session177 drain-before-remint
   ordering stands. */
struct pw_f_nested_stream178 {
    void*    _pad_00;      /* +0x00: unobserved here */
    void*    cursor;       /* +0x08: read/write cursor */
    uint32_t remaining;    /* +0x10 */
    uint8_t  mode;         /* +0x14: 1=write, else read */
};
struct pw_f_nested_ring178 {
    void**   items;        /* +0x00 */
    uint32_t cap;          /* +0x08 */
    uint32_t head;         /* +0x0c (last-elem consumed-bytes store here) */
    uint32_t count;        /* +0x10 */
};                         /* header size 0x14 */

/* session179 (F): outer-collection serializer + offline session tick
   (closes session177 finding-5(i) outer half + session154 tick-fn half).
   network_message_outer_collection_serialize @0x14023cc80 (.pdata ..0x14023d30c, 1676B):
   queue {items+0,cap+8,head+0xc,count+0x10} (rcx->rsi), stream
   {cursor+8,remaining+0x10,mode+0x14} (rdx->rdi). mode==1 write:
   count u32 [queue+0x10] written iff remaining>=4 else silent skip
   (@0x14023ccb2 jb); per elem mode-recheck cmp bpl @0x14023ccea:
   read-side type edx=(rem>=4? [cursor] : 0) -> [elem+8] @0x14023cd11,
   write-side edx=[elem+8] written iff rem>=4 else silent @0x14023cd27,
   then slot0 call* @0x14023cd1a/3e. mode!=1: mode0 read count
   silent-0 @0x14023cd4b, mode>=2 write-out @0x14023cd67; test count==0
   exit @0x14023cd7f; per item type read silent-0 (dec/cmp 0x10 ja
   exit @0x14023cdd1 -- types 1..0x11, abort-no-rollback); JT
   @0x14023d2c8 (17 entries, all inside owner); 17 factory cases
   (alloc+subtype+vt+slot0+push; type3 alloc0xd0 INLINE push).
   Write-mode type overflow jae @0x14023cdc9 -> @0x14023d29e writes 0
   then epilogue (no dispatch). Real ret @0x14023d2c7; JT data after.
   network_session_tick @0x14086cfa0 (.pdata ..0x14086d660, 1728B;
   sole caller tick-driver @0x14084cea0 offline leg): game/rsi,
   ctx/r15=rdx, arg3/r13=r8, api/rbp=r9. compat bits globals
   0x140cfe3a8-ad -> drain 0x14023f040(api) @0x14086d01e; self
   [api+0x188]->r14; ce6b8 event loop -> dispatcher 0x140790850;
   applier 0x14085e920; r14 null skips to tail. ce384 once: set_loaded
   0x14023d7a0([r14+0xd8]); envelope 0x14023d950([r14+0xd8],(u16)
   [api+0x338]); drain 0x140868780; [api+0x408] loop pop
   0x1408d2320(api+0x3f8)->push [r14+0xf0]; flush 0x140240640(api);
   budget elapsed clamp 0x64, backlog ((n-4)^2+20)*elapsed/10,
   interval max([game+0xce3b0],1), clamp01(count/10.0f); loop
   min(10,backlog/budget): [api+0x33c]=[rbx+0x10], dispatcher
   0x14085f6a0, serializer 0x1407425a0, singleton 0x140296940+
   [rax+0x3e] gate, once 0x14058b120, pop 0x14089d4d0; epilogue
   drain 0x140868620, latency ce3b8 ring trim 100, avg->*[rsp+0xd0],
   tail vcall slot0x30. */
struct pw_f_outer_stream179 {
    void*    _pad_00;      /* +0x00: unobserved here */
    void*    cursor;       /* +0x08 */
    uint32_t remaining;    /* +0x10 */
    uint8_t  mode;         /* +0x14: 1=write, 0=read, >=2=write-out */
};
struct pw_f_outer_queue179 {
    void**   items;        /* +0x00 */
    uint32_t cap;          /* +0x08 */
    uint32_t head;         /* +0x0c */
    uint32_t count;        /* +0x10 */
};                         /* header size 0x14 */

/* session180 (2026-12-09): set_loaded/envelope/drain helpers from
   network_session_tick @0x14086cfa0 legs. set_loaded @0x14023d7a0
   (.pdata ..0x14023d81c, 124B; sole callers fixed_step @0x14086a664 +
   tick @0x14086d126): alloc 0x10, subtype dword+8=2, vtable
   0x140b12468 slot0 empty 0x14008fce0 -- payload is the subtype field
   only, NO sender field (envelope carries sender separately).
   envelope @0x14023d950 (.pdata ..0x14023da22, 210B; sole callers
   @0x14086a6f9/@0x14086d147): alloc 0xd0, outer type 3 @+8, vtable
   0x140b8a558 slot0 0x14023ca90, sender u16 @+0x10, inner ring @+0x18
   {items+0,cap+8,head+0xc,count+0x10} zeroed, sync @+0x30 mutex /
   @+0x80 condvar (offsets rel to ring ptr rbx=+0x30: mutex on ring+0,
   condvar on ring+0x50), [env+0x98]=0. drain @0x140868620 (.pdata
   head 39B misleading -- body to ret @0x140868771, 338B; sole callers
   @0x14086ab9a/@0x14086d46c): ce320 ring {items+0xce320,cap+0xce328,
   head+0xce32c,count+0xce330}, type 0xc->0x140549660, 0xd->0x14077dc80.
   build_outgoing @0x140868780 (3489B): arg2+0x340 ring drain verbatim
   pop+enqueue 0x140236ed0, no subtype gate. All layouts verified from
   true entries this session; header offsets match session179 shapes
   independently, NOT merged into one struct. */
struct pw_f_envelope180 {
    void*    vtable;        /* +0x00 */
    uint64_t outer_type;    /* +0x08: 3 */
    uint16_t sender_id;     /* +0x10 */
    uint16_t _pad12;        /* +0x12: unobserved here */
    uint32_t _pad14;        /* +0x14: unobserved here */
    void*    _pad18_ring;   /* +0x18: inner ring header */
};

/* session181 (2026-12-09): ce320 drain callees from network_queue_drain
   @0x140868620 type-0xc/0xd legs. load task @0x140549660 (.pdata
   ..0x1405499a2, 834B; callers @0x1405da3d5/@0x1405dcde6 builders +
   @0x14086872b drain): alloc 0x128, vts 0x140b6d360 (mm_thread_task)
   -> 0x140b0e630 (c_vehicle_local_thread_task_load); fields below
   verified from true entry (blob1/blob2 are VALUE swaps with locals,
   not ptr swaps). load entry @0x1405499b0 (.pdata ..0x140549c2c,
   636B; callers @0x1405da326/@0x1405dcd30/@0x140860f78): alloc 0x98,
   state +0x10 =1 (only state-1 writer walked), entry+4 = id,
   inner 0x408 obj ctor 0x1404be240. workbench ctx @0x14077dc80
   (704B): dword[ctx+4]=1, [ctx+0xeec0]=slot30 result,
   [ctx+0xeec8/+0xeed0]=blob pair (VALUE swap with stack local).
   decompress wrapper @0x14021cf70 (193B): header-trusting alloc,
   void ret, failure zeroes silently. All offsets verified from
   true entries this session (gcc probe session181_types_check). */
struct pw_f_load_entry181 {
    uint8_t  _pad00[0x10];
    uint32_t state;          /* +0x10: 1 ready -> 2 loading */
};
struct pw_f_load_task181 {
    void*    vtable;         /* +0x00 */
    uint32_t _pad08;         /* +0x08 */
    void*    _pad0c_sync;    /* +0x10 sync subobj */
    uint8_t  _pad58[0xa0];   /* +0x18..+0xb7 */
    void*    arg2_r13;       /* +0xb8 */
    void*    entry_rbx;      /* +0xc0 */
    void*    blob1_ptr;      /* +0xc8 */
    uint32_t blob1_len;      /* +0xd0 */
    void*    blob2_ptr;      /* +0xd8 */
    uint32_t blob2_len;      /* +0xe0 */
    void*    a_e8;           /* +0xe8 */
    void*    a_f0;           /* +0xf0 */
    void*    a_f8;           /* +0xf8 */
    void*    a_100;          /* +0x100 */
    void*    a_108;          /* +0x108 */
    void*    a_110;          /* +0x110 */
    uint32_t a_118;          /* +0x118 */
    uint32_t _pad11c;        /* +0x11c */
    uint32_t a_120;          /* +0x120 */
    uint8_t  flag124;        /* +0x124 */
    uint8_t  flag125;        /* +0x125 */
};                           /* size 0x128 */
struct pw_f_workbench_ctx181_tail {
    uint8_t  _pad00[0xeec0];
    void*    slot30_result;  /* +0xeec0 */
    void*    blob_ptr;       /* +0xeec8 */
    uint32_t blob_len;       /* +0xeed0 */
};
struct pw_f_load_req181 {
    uint8_t  _pad00[0x10];
    uint32_t state;          /* +0x10 =1 */
    uint8_t  _pad14[0x1c];   /* +0x14..+0x2f */
    uint32_t field30;        /* +0x30 */
    uint8_t  _pad34[0x24];   /* +0x34..+0x57 */
    void*    str58;          /* +0x58 */
    uint32_t len60;          /* +0x60 */
    void*    str68;          /* +0x68 */
    uint32_t len70;          /* +0x70 */
    void*    blob78;         /* +0x78 */
    void*    blob80;         /* +0x80 */
    void*    blob88;         /* +0x88 */
    uint8_t  byte90;         /* +0x90 */
};

/* session182 (2026-12-09): inflate core chain for the drain-leg blob
   ingress (vehicle-load type-0xc sidecar + type-0xd spatial blob via
   wrapper 0x14021cf70 -> core 0x14017dd50). Layouts verified from
   true entries: dd50 (.pdata ..0x14017de6d) stack desc {src+0@-0x60,
   len+8@-0x58, dst+0x10@-0x50, *out_len@-0x48, produced@-0x44,
   stream@-0x20, allocfn@-0x30, freefn@-0x28}; stream obj 0xab10
   (alloc via d850 tail -> 0x1409b6adc, free via d870 tail ->
   0x1409b6ac0, both NO-.pdata gap entries); da90 frag bodies
   head/mid/tail ret codes {1=done,0=progress,-2 null,-3 data,-5
   buf}; de70 (.pdata ..0x14017f600, ret @0x14017f525, JT 54 @
   0x14017f528) head derefs rbp=[rsp+0x1a8] @0x14017de99 +
   rax=[rbp] @0x14017debd with NO null test; tile-inner 0x1408e2770
   (frags ..0x1408e283b) recursion + depth-1 shortcut. Offsets below
   are stack-relative descriptors, NOT a persisted struct -- do NOT
   merge with session181 blob pairs. */
struct pw_f_inflate_desc182 {
    void*    src;            /* dd50 stack -0x60 */
    uint32_t src_len;        /* dd50 stack -0x58 */
    uint32_t _pad5c;         /* dd50 stack -0x54: zero */
    void*    dst;            /* dd50 stack -0x50 (da90 [desc+0x10]) */
    uint32_t out_len;        /* dd50 stack -0x48 (written on success only) */
    uint32_t produced;       /* dd50 stack -0x44 */
    void*    stream;         /* dd50 stack -0x38 / da90 rsi */
    void*    alloc_fn;       /* dd50 stack -0x30 (default 0x14017d850) */
    void*    free_fn;        /* dd50 stack -0x28 (default 0x14017d870) */
};
struct pw_f_inflate_stream_tail182 {
    uint8_t  _pad00[0x2af8];
    uint32_t pos;            /* +0x2af8 scratch cursor */
    uint32_t avail;          /* +0x2afc pending bytes */
    uint32_t flags;          /* +0x2b00 (1 = wide leg) */
    uint32_t flags2;         /* +0x2b04 orl 1 in da90 */
    uint32_t mode;           /* +0x2b08 =0xf at dd50 init */
    uint8_t  _pad2b0c[0x8000];
    uint32_t state;          /* +0xab0c: 1 init, -1 on wide error */
};
struct pw_f_tile_inner182 {
    void*    world;          /* rcx=rbp */
    uint64_t packed;         /* rdx=r15 qword {lo,hi} */
    void*    child_table;    /* r8: [r8] child base, stride via +rcx add */
    int32_t  stack70;        /* [rsp+0x70]: 1 = depth-1 shortcut */
};

/* session183 (2026-12-09): 0x408 vehicle-load object + CRT heap/TLS
   chain. Layouts verified from true entries: ctor408
   (.pdata ..0x1404be5fe) plain struct (no vtable stamp, [obj]=0),
   clearer (.pdata ..0x1408df347) mirror frees. HeapAlloc flags differ:
   crt_heap_alloc_checked 0x1409c158c uses edx=8, crt_heap_alloc
   0x1409c246c uses edx=0 -- do NOT merge. TLS lookup uses
   FlsGetValue/FlsSetValue thunks (NO-.pdata gap entries).
   Offsets below are obj-relative -- do NOT merge with session181
   load-req (0x98 entry) layout. */
struct pw_f_vehload408_183 {
    uint8_t  _pad00_head[0x68];   /* +0x00 ptr, +0x08 len, +0x10 cap, ... str16s to +0x60 */
    uint8_t  four_ring68[0x60];   /* +0x68 four ring headers (+0x68/80/98/b0) */
    void*    str_c8;              /* +0xc8 */
    uint32_t len_d0;              /* +0xd0 */
    uint8_t  zero_d4[8];          /* +0xd4 qword zeroed in clearer (8B, unaligned -- byte array, NOT u64) */
    uint8_t  _pad_dc[4];          /* +0xdc..+0xdf */
    uint8_t  ring_e0[0x18];       /* +0xe0 ring hdr */
    uint8_t  ring_f8[0x18];       /* +0xf8 ring hdr */
    uint8_t  ring_110[0x18];      /* +0x110 ring hdr */
    uint8_t  ring_128[0x18];      /* +0x128 ring hdr */
    uint8_t  _pad140[0x1c];       /* +0x140..+0x15b (ctor head leaves untouched) */
    uint32_t field_15c;           /* +0x15c =0 */
    uint8_t  ring_160[0x18];      /* +0x160 ring hdr (0x14089e050 clear) */
    uint8_t  _pad178[0x18];       /* +0x178 id written by allocator (session181), +0x184 */
    double   matrix190[16];       /* +0x190 4x4 copy from ctor src (+0x190..+0x20f) */
    double   ident1_210;          /* +0x210 =1.0 */
    double   _z218[4];            /* +0x218..+0x237 zero */
    double   ident1_238;          /* +0x238 =1.0 */
    double   _z240[4];            /* +0x240..+0x25f zero */
    double   ident1_260;          /* +0x260 =1.0 */
    double   _z268[4];            /* +0x268..+0x287 zero */
    double   ident1_288;          /* +0x288 =1.0 */
    double   _z290;               /* +0x290 zero */
    uint32_t field_298;           /* +0x298 =0 */
    uint16_t word_29c;            /* +0x29c from r9 (==0 post-loop) */
    uint8_t  byte_29e;            /* +0x29e */
    uint8_t  _pad29f;             /* +0x29f */
    uint32_t dword_2a0;           /* +0x2a0 =3 */
    uint8_t  byte_2a4;            /* +0x2a4 */
    uint8_t  _pad2a5[3];          /* +0x2a5..+0x2a7 */
    uint32_t field_2a8;           /* +0x2a8 =0 */
    uint32_t _pad2ac;             /* +0x2ac */
    uint64_t zero_2b0;            /* +0x2b0 =0 (ctor) */
    uint64_t zero_2b8;            /* +0x2b8 =0 */
    uint32_t field_2c0;           /* +0x2c0 =0 */
    void*    str_2c8;             /* +0x2c8 (name slot, init from rcx string lane) */
    uint32_t len_2d0;             /* +0x2d0 */
    uint32_t cap_2d4;             /* +0x2d4 */
    uint64_t zero_2d8;            /* +0x2d8 =0 */
    uint64_t zero_2e0;            /* +0x2e0 =0 */
    uint64_t zero_2e8;            /* +0x2e8 =0 */
    uint64_t zero_2f0;            /* +0x2f0 =0 */
    uint32_t field_2f8;           /* +0x2f8 =0 */
    uint32_t dword_2fc;           /* +0x2fc =2 */
    void*    str_300;             /* +0x300 */
    uint64_t len_308;             /* +0x308 =5 */
    uint8_t  byte_310;            /* +0x310 =0 */
    uint8_t  _pad311[7];          /* +0x311..+0x317 */
    uint8_t  str_318_run[0xe8];   /* +0x318..+0x3ff str16 zero runs (each {ptr,len,cap}) */
    uint32_t field_400;           /* +0x400 =0 */
};                                /* size 0x408 (allocator ecx=0x408) */
struct pw_f_crt_tlsblock183 {
    uint8_t  _pad00[0x28];
    uint32_t field_28;            /* +0x28 =1 (locale init) */
    uint8_t  _pad2c[0x5c];        /* ..+0x87 */
    void*    field_88;            /* +0x88 = lea 0x140cbc990 (locale init) */
    uint8_t  _pad90[0x2c];        /* ..+0xbb */
    uint16_t word_bc;             /* +0xbc =0x43 (locale init) */
    uint8_t  _padbe[0x104];       /* ..+0x1c2 */
    uint16_t word_1c2;            /* +0x1c2 =0x43 */
    uint8_t  _pad1c4[0x1dc];      /* ..+0x3a0 */
    uint64_t field_3a0;           /* +0x3a0 &=0 */
    uint32_t field_3a8;           /* +0x3a8 =1 */
    uint8_t  _pad3ac[0x1c];       /* ..+0x3c8 (0x3c8 block size from alloc arg) */
};
\n/* session184: holder/CRT helpers (see PROGRESS-F session184) */
struct pw_f_holder_local184 { void* ptr; int32_t refcount; uint32_t _pad8; };
struct pw_f_holder_local184b { void* ptr; int32_t refcount; uint32_t _pad8; };
struct pw_f_holder_local184c { void* subobj; int32_t refcount; uint32_t _pad8; };


/* session185 (2026-12-09): particle ring elem + CRT locale buffer.
   Layouts verified from true entries: particle elem 0x60 (8ce360 push:
   ring {items+0,cap+8,head+0xc,count+0x10}, slot=(head+count)%cap*0x60,
   zero run + -1 qword @+0x54 + word @+0x5c; 3060f0 stores doubles
   [r15+0x00..0x28], floats +0x30/+0x34/+0x38/+0x3c, dword 1.0f +0x44,
   floats +0x30/+0x34/+0x48/+0x4c/+0x50, colours +0x54/+0x58).
   CRT locale buf (9c1d1c/9d0b68/9d08dc/9d0968): refcount dword +0x10,
   6 members @+0x20 stride 0x20 (subfields +0x00 ptr, +0x08 sentinel-compared
   ptr, +0x10/+0x18 qword-compared), ptrs +0xe0/+0xe8/+0xf0/+0xf8/+0x100/
   +0x108/+0x110/+0x118, tail ptr +0x120 released via 0x1409d0b40, counter
   +0x15c (lock xadd in 0x1409d0ae0). Offsets below are full-object --
   do NOT merge with session171/183 chart/tls structs. */
struct pw_f_particle_ring_elem185 {
    double   pos[3];                /* +0x00 */
    double   pos2[3];               /* +0x18 */
    float    a30;                   /* +0x30 */
    float    a34;                   /* +0x34 */
    float    a38;                   /* +0x38 */
    float    a3c;                   /* +0x3c */
    float    a40;                   /* +0x40 */
    float    a44;                   /* +0x44 =1.0f (3060f0 @0x14030652d) */
    float    a48;                   /* +0x48 */
    float    a4c;                   /* +0x4c */
    float    a50;                   /* +0x50 */
    uint32_t color54;               /* +0x54 (=0xffffffffffffffff qword low in push @0x1408ce3d2; colour dword @3060f0) */
    uint32_t color58;               /* +0x58 */
    uint16_t tail5c;                /* +0x5c (push word @0x1408ce3da) */
    uint8_t  _pad5e[2];             /* +0x5e */
};                                  /* size 0x60 */
struct pw_f_crt_locale_member185 {
    void*    f0;                    /* +0x00 */
    void*    f8;                    /* +0x08 sentinel-compared vs [0x140cbc668] ptr in walks */
    void*    f10;                   /* +0x10 */
    void*    f18_less;              /* +0x18 (member-ptr lane; qword-compared) */
};                                  /* size 0x20 */
struct pw_f_crt_locale_buf185 {
    uint8_t  _pad00[0x10];          /* +0x00..+0x0f */
    int32_t  refcount10;            /* +0x10 ([buf+0x10]==0 gate @0x1409c1d59) */
    uint8_t  _pad14[0xc];           /* +0x14..+0x1f */
    struct pw_f_crt_locale_member185 member[6]; /* +0x20..+0xdf */
    void*    field_e0;              /* +0xe0 */
    void*    field_e8;              /* +0xe8 */
    void*    field_f0;              /* +0xf0 */
    void*    field_f8;              /* +0xf8 */
    void*    field_100;             /* +0x100 */
    void*    field_108;             /* +0x108 */
    void*    field_110;             /* +0x110 */
    void*    field_118;             /* +0x118 */
    void*    tail_120;              /* +0x120 (release via 0x1409d0b40) */
    uint8_t  _pad128[0x34];         /* +0x128..+0x15b */
    int32_t  counter_15c;           /* +0x15c (lock xadd +1 @0x1409d0af6) */
};


/* session186 (2026-12-09): particle integrate owner + embedded ring.
   Owner offsets from integrate body 0x1403067d0 (session186): call passes
   rcx=owner base, ring at owner+0x38 {items+0x38 cap+0x40 head+0x44
   count+0x48}, slot=(head+i)%cap*0x60 (lea*3 shl5). Owner: ptr +0x00
   (scale lanes [owner] @0x1403069ba-bf read [r8+0x1c/0x38/0x3c/0x40]),
   AABB doubles +0x08..+0x30 (min/max accum @0x140306aac-b6d), latched
   ptrs +0x60/+0x68/+0x70 copied to +0x78/+0x80/+0x88 at tail
   @0x140306bac-bbf. Elem (+0x60 stride): pos doubles +0x00/+8/+0x10,
   copy +0x18/+0x20/+0x28, vel floats +0x38/+0x3c/+0x40, life +0x44,
   rate +0x48 (integrate reads; push writes session185 elem185).
   Standalone ring header (8e5060/8ce360): items+0 cap+8 head+0xc count+0x10.
   Do NOT merge owner+0x38 embedded lanes with standalone header. */
struct pw_f_particle_integrate_owner186 {
    void*   f00;                    /* +0x00 */
    double  aabb08;                 /* +0x08 */
    double  aabb10;                 /* +0x10 */
    double  aabb18;                 /* +0x18 */
    double  aabb20;                 /* +0x20 */
    double  aabb28;                 /* +0x28 */
    double  aabb30;                 /* +0x30 */
    void*   ring_items;             /* +0x38 */
    int32_t ring_cap;               /* +0x40 */
    int32_t ring_head;              /* +0x44 */
    int32_t ring_count;             /* +0x48 */
    uint8_t _pad4c[0x14];           /* +0x4c..+0x5f */
    void*   latch60;                /* +0x60 */
    void*   latch68;                /* +0x68 */
    void*   latch70;                /* +0x70 */
    void*   alias78;                /* +0x78 =latch60 tail */
    void*   alias80;                /* +0x80 =latch68 tail */
    void*   alias88;                /* +0x88 =latch70 tail */
};                                  /* size 0x90 */

/* session187 (2026-12-09): sim-context +0x98 doctrine-register owner.
   Owner offsets from full body 0x1407baaa0 (session187_sim98.txt):
   rcx=owner (r14), rdx=arg2 (rbx), r8=arg3 (r13), r9=arg4.
   [owner+0x98] is a RING OWNER pointer (loads only, never stored in
   body): ring at [+0x98]+0x30 {items+0x30,cap+0x38,head+0x3c,count+0x40}
   (push @0x1407bac06, div @0x1407bac23), element backptr +0x20 ->
   [owner+0x98], register arg lea[[owner+0x98]+0x50] (@0x1407bac31/
   acf7/ad55/adff/ae82/af11/afe4/b056/b075/b093). New objs:
   objA 0x140 alloc @0x1407bab27 (vt stamps 0x140b93570/0x140babb70/
   0x140b92b70/0x140b7e9c8 pefile slot1s 0x14008fce0 x3 + 0x140643b30),
   [objA+0x120]=arg2 @0x1407babc4, [owner+0xa0]=objA @0x1407bac3f,
   [[owner+0xa0]+0xe0] ring + [[owner+0xa0]+0x78]/[+0x118] lanes;
   objB 0x58 alloc @0x1407bac69 ring-push 0x1408f4750;
   objC 0xa8 alloc @0x1407bad0a ctor 0x140247fa0 (floats
   [0x140bb3f94]=0.14f + [0x140bb40e8]=0.42f pefile) result via
   0x1408fade0 -> [owner+0xe8] @0x1407bad64, 0x140248890 init;
   objD 0x90 alloc @0x1407bad70 -> [owner+0xf0] @0x1407badf1.
   String legs: "[shift]"@0x140b0f9b0 -> 0x14020e5f0(0x620) ->
   0x140265db0 -> [owner+0x100] @0x1407bae91; "[ctrl]"@0x140b0f86c ->
   0x14020e5f0(0x614) -> 0x140265db0 -> [owner+0xf8] @0x1407baf20.
   Tail: [owner+0x7380/7388]=0, [owner+0x7390/7394]=1.0f,
   [owner+0x7170]=-1.0 (imm64), lea[owner+0x118] -> 0x140391470/
   0x14038ffb0/0x14063fb40/0x140390b60([owner+0x74a8]); head
   [owner+0x74c8]=arg4 + [owner+0x74d0]=1.0f; [owner+0x74b0] ->
   0x1407bb0d0/0x140691b90/0x1406908c0/0x1401bb650. 10-iter lookup
   @0x1407baf51-bb00d writes [objE+0x88]=r10 @0x1407baff8.
   NOT the net peer +0x98 character-record ptr (session174: different
   object, different owner) -- do NOT merge lanes. */
struct pw_f_sim98_owner187 {
    uint8_t  _pad00[0x98];
    void*    field_98;    /* +0x98 ring-owner ptr (loads only) */
    void*    field_a0;    /* +0xa0 = 0x140-alloc obj-A (stamped @0x1407bac3f) */
    uint8_t  _pad_a8[0x40];
    void*    field_e8;    /* +0xe8 (return of 0x1408fade0 @0x1407bad64) */
    void*    field_f0;    /* +0xf0 (0x90-alloc obj-D @0x1407badf1) */
    void*    field_f8;    /* +0xf8 (265db0 "[ctrl]" result @0x1407baf20) */
    void*    field_100;   /* +0x100 (265db0 "[shift]" result @0x1407bae91) */
    uint8_t  _pad108[0x10];
    void*    field_118;   /* +0x118 (lea target passed to 391470/38ffb0) */
    uint8_t  _pad120[0x7260];
    uint8_t  _pad7380_pre[0]; /* anchor (see field_7380 below) */
    void*    field_7380;   /* +0x7380 =0 @0x1407bb013 */
    void*    field_7388;   /* +0x7388 =0 @0x1407bb01a */
    float    field_7390;   /* +0x7390 =1.0f @0x1407bb021 */
    float    field_7394;   /* +0x7394 =1.0f @0x1407bb02c */
    uint8_t  _pad7398[0x110];
    void*    field_74a8;   /* +0x74a8 (r8 to 390b60 @0x1407bb097) */
    void*    field_74b0;   /* +0x74b0 (rdx to 691b90/6908c0/1bb650) */
    uint8_t  _pad74b8[0x10];
    void*    field_74c8;   /* +0x74c8 = r9 @0x1407baac5 */
    float    field_74d0;   /* +0x74d0 =1.0f @0x1407baacc */
};

/* session188: c2s envelope sync ticket lane + sim98 ring-owner writer.
   Sync struct (session188 findings 1-2, from 0x140236ed0 full body):
   mutex at S+0x00 (lock 0x14095e8d0 / unlock 0x14095e8f4, rcx=S),
   condvar at S+0x50 (wait 0x14095ec38(rcx=S+0x50,rdx=S) /
   signal 0x14095ebc4(rcx=S+0x50)), published counter S+0x98
   (incl under lock @0x140236fad; cmp vs reserved in wait loops),
   reserved counter S+0x9c (++ under lock @0x140236f14-1d).
   Envelope (alloc 0xd0 @0x14023d950): sync base S = env+0x30, so
   published = env+0xc8, reserved = env+0xcc. Init: mutex 0x14095e8a0
   (edx=2) @0x14023d9b7, condvar 0x14095ebec @0x14023d9c1,
   published=0 @0x14023d9c7 (mov %rbp(0),0x98(%rbx), rbx=env+0x30);
   reserved init NOT stored in walked body (alloc garbage until first
   enqueue takes lock -- do NOT cite zero-init for reserved).
   Users: 0x140236ed0 enqueue (rcx=ring, sync=ring+0x18) is THE
   generic publisher; envelope slot0 0x14023ca90 never touches sync.
   Sim98: [owner+0x98] writer = 0x1407ba570 @0x1407ba60a
   ([r14+0x98]=caller stack arg5, r14=rcx=owner+0x2760 subobj);
   ses187 pw_f_sim98_owner187.field_98 stands, writer now pinned. */
struct pw_f_sync_ticket188 {
    void* mutex;        /* +0x00 */
    uint8_t _pad08[0x48];
    void* condvar;      /* +0x50 */
    uint8_t _pad58[0x40];
    int32_t published;  /* +0x98 */
    int32_t reserved;   /* +0x9c */
};
struct pw_f_c2s_envelope188 {
    void* vtable;       /* +0x00 vt 0x140b8a558 */
    uint64_t subtype;   /* +0x08 =3 */
    uint16_t sender;    /* +0x10 */
    uint8_t _pad12[6];
    struct { void* items; uint64_t cap; uint32_t head; uint32_t count; } ring18; /* +0x18 */
    struct pw_f_sync_ticket188 sync30; /* +0x30 */
};

/* session189: envelope destroy + corrected ticket-counter init.
   Corrects session188 pw_f_sync_ticket188 comment: the zero store
   @0x14023d9c7 (48 89 ab 98 00 00 00, REX.W mov [rbx+0x98],rbp,
   rbp=0) is a QWORD zero over sync+0x98..+0x9f, so BOTH published
   (env+0xc8) and reserved (env+0xcc) are zero-initialized at
   envelope create -- allocator state irrelevant for these fields.
   Allocator 0x14095ca68 -> thunk 0x1409b6ab8 -> 0x1409c246c calls
   HeapAlloc(heap=[0x140ced640], flags=0, size) with NO zero-fill
   (HEAP_ZERO_MEMORY unset), so unstasted padding bytes in the 0xd0
   envelope remain heap garbage (shape only).
   Destroy 0x14023cad0 (entry rcx = env+0x18 ring subobj): order is
   condvar-destroy 0x14095ebdc(sync+0x50) @0x14023caeb, then
   mutex-destroy 0x14095e88c(sync) @0x14023caf9, then ring-clear
   0x1408d3f20(ring) @0x14023cb07; NO ticket lock taken first; tail
   cap-guarded free @0x14023cb16 unreachable after clear (cap==0 on
   both clear paths). Envelope object itself not freed here. */
struct pw_f_c2s_envelope189 {
    void* vtable;       /* +0x00 vt 0x140b8a558 */
    uint64_t subtype;   /* +0x08 =3 */
    uint16_t sender;    /* +0x10 */
    uint8_t _pad12[6];
    struct { void* items; uint64_t cap; uint32_t head; uint32_t count; } ring18; /* +0x18 (destroy entry rcx) */
    struct pw_f_sync_ticket188 sync30; /* +0x30 published+0xc8 reserved+0xcc both zeroed @0x14023d9c7 */
};

/* session190: envelope-destroy thunk owners + nested c2s wire body.
   Destroy callers are six NO-.pdata gap thunks (entries listed in
   PROGRESS-F session190 finding 1); each loads an embedded envelope
   ptr from its holder ([rdx+off] or lea [rdx+imm]) and tail-jmps
   0x14023cad0 with rcx = env+0x18 ring. Offsets: [rdx+0x28]+0x18,
   [rdx+0x60]+0x18, [rdx+0x38]+0x340, [rdx+0x70]+0x340,
   lea [rdx+0x250] (no +0x18), [rdx+0x70]+0x18. No qword/RVA/reloc
   refs to thunk entries (own censuses) -- holder classes NOT named.
   Nested body 0x140234dd0 (entry rcx=env+0x18 queue, rdx=stream):
   queue {items@+0, cap@+8, head@+0xc, count@+0x10}; stream
   {buf@+8, rem@+0x10, mode@+0x14}. Mode==1 (write): count dword,
   then per elem [elem+8] type dword + slot0(elem,stream).
   Mode!=1 (read): count dword, per elem type dword -> jump table
   @0x140236d08 (112 entries types 1..0x70, RVA-relative: target =
   0x140000000 + table[i]), alloc concrete packet, slot0-fill,
   append via div-push @0x140236cb1. Out-of-range type -> exit
   @0x140236cf1 (fn epilogue ret @0x140236d04); count==0 -> exit.
   Type 1 = set_input (alloc 0x60, vt 0x140b58de8), type 0x29 =
   get_vehicle_state (alloc 0x18, vt 0x140b66be0 slot0 0x14021de90). */
struct pw_f_nested_wire_queue190 {
    void** items;     /* +0x00 */
    uint32_t cap;     /* +0x08 */
    uint32_t head;    /* +0x0c */
    uint32_t count;   /* +0x10 */
};
struct pw_f_nested_wire_stream190 {
    uint64_t _pad00[1]; /* +0x00 (unwalked) */
    void* buf;          /* +0x08 */
    uint32_t remaining; /* +0x10 */
    uint8_t mode;       /* +0x14 (1 = write) */
};
struct pw_f_c2s_packet_hdr190 {
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 (type 1 / 0x29 walked; dword writes) */
    uint32_t field_10;  /* +0x10 (id dword for 0x29; slot0 i/o lane) */
};

/* session191: nested c2s jump-table case census (closes session190
   finding-3(iii)). 112 types (1..0x70) via RVA table @0x140236d08
   (target = 0x140000000 + entry). Every case: alloc via
   0x14095ca68 (size = imm into %ecx, or %r8=0x20 @0x140234edb for
   10 cases), type stamp [obj+8]=type (qword; ctor-mediated for
   0x23 via 0x1402323a0 stamping 0x23 + vt 0x140b9e5c8 =
   debug_spawn_vehicle), vtable stamp, zero-fill fields,
   slot0(obj,stream) fill, then shared append (grow 0x1408e2260
   min 0x20 + div-push @0x140236cb1 + byte stamp [last+0xc]).
   99 distinct vtable/TD classes; 13 classes back 2 types each
   (same TD, different alloc size -- e.g. collect_loot 0x28@type6
   and 0x18@type7 -- do NOT merge types). Vtable slot0 values
   span 50 distinct targets (0x14021de90 x19, 0x14008fce0 x12,
   0x140220640 x7, 0x14021fde0 x7, ...). Full per-type table
   (type -> target -> alloc -> vt -> TD) in PROGRESS-F
   session191 + scratch session191_cases.txt. Packet header
   shape unchanged (pw_f_c2s_packet_hdr190): vt@+0, type@+8
   qword (dword writes), field@+0x10. */
struct pw_f_nested_case191 {
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 (1..0x70; qword stamp, ctor for 0x23) */
    uint32_t field_10;  /* +0x10 zero-filled */
};

/* session192: dup-class slot0 payload walks (closes session191
   finding-4(ii)/(iii) for the 12 true dup pairs + update_tile_state
   single). Stream = pw_f_net_buffer190 {buf@+8, rem@+0x10, mode@+0x14}
   (rdx); object = rcx. Mode byte @stream+0x14: 0=read, nonzero=write
   (behavioral, per field; envelope count/mode lemmas from
   pw_f_net_buffer190 stand). Every field: remaining<width -> skip
   (no error flag; object keeps zero-fill/ctor default) -- F-P2 shape
   reconfirmed per body. Shared slot0 entry points have NO .pdata
   owner (pefile bisect, own census this session); entries are
   int3-preceded true bodies. One-slot vtables (slot1 = adjacent
   string data in .rdata, NOT a slot -- do not cite slot1). */
struct pw_f_c2s_shared_dword192 {   /* slot0 0x14021de90: collect_loot 6/7, detach 12/13, play_emote 31/45 (+16 more types) */
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 */
    uint32_t field_10;  /* +0x10 (4B wire; +0x14 end) -- type31 alloc 0x10: 4B PAST alloc (finding 3) */
};
struct pw_f_c2s_empty192 {          /* slot0 0x14008fce0 (ret 0): clear_all_vehicles 32/33 */
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 */
};
struct pw_f_c2s_anim192 {           /* slot0 0x140232780: set_animation_state 47(0x48)/48(0x18); body ..0x140232986 */
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 */
    uint16_t u16_10;    /* +0x10 2B wire */
    uint16_t u16_12;    /* +0x12 2B wire */
    uint8_t  bool_14;   /* +0x14 1B wire, ==1-normalized */
    uint8_t  bool_15;   /* +0x15 */
    uint8_t  bool_16;   /* +0x16 */
    uint8_t  bool_17;   /* +0x17 (end +0x18; fits both allocs) */
};
struct pw_f_c2s_netstats192 {       /* slot0 0x140232990: set_net_stats 51(0x18)/52(0x28) */
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 */
    uint64_t qword_10;  /* +0x10 8B wire -> end +0x18 = alloc51 end exactly */
    uint32_t dword_18;  /* +0x18 4B -- PAST alloc51 (+0x1c) */
    uint32_t dword_1c;  /* +0x1c 4B -- +0x20 */
    uint32_t dword_20;  /* +0x20 4B -- end +0x24: fits alloc52 (0x28) only */
};
struct pw_f_c2s_vec192_fields {     /* +0x10 vec3-double (0x18B wire) shared by whirlpool/volcanic/glow/coil bodies */
    double x;           /* +0x10 */
    double y;           /* +0x18 */
    double z;           /* +0x20 (end +0x28) */
};
struct pw_f_c2s_whirl192 {          /* slot0 0x140223f90: spawn_whirlpool 59(0x10)/60(0x30) */
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 */
    struct pw_f_c2s_vec192_fields vec; /* +0x10..+0x28 (PAST 0x10 alloc of type59) */
    uint32_t dword_28;  /* +0x28 4B wire (end +0x2c; fits type60 0x30 only) */
};
struct pw_f_c2s_volcanic192 {       /* slot0 0x140222db0: spawn_volcanic_eruption 63(0x30)/64(0x28) */
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 */
    struct pw_f_c2s_vec192_fields vec; /* +0x10..+0x28 (exact fit type64 alloc 0x28) */
};
struct pw_f_c2s_door192 {           /* slot0 0x140234040: set_manual_door 85(0x48)/86(0x28); body ..0x140234223 */
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 */
    uint32_t dword_10;  /* +0x10 */
    uint32_t dword_14;  /* +0x14 */
    uint32_t dword_18;  /* +0x18 */
    uint32_t dword_1c;  /* +0x1c */
    uint32_t dword_20;  /* +0x20 */
    uint8_t  bool_24;   /* +0x24 1B wire */
    uint8_t  bool_25;   /* +0x25 (end +0x26; fits both allocs) */
};
struct pw_f_c2s_glow192 {           /* slot0 0x140225a10: launch_glowstick 87(0x48)/88(0x38), spawn_coal 95/96(0x38) */
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 */
    struct pw_f_c2s_vec192_fields vec; /* +0x10..+0x28 */
    double dbl_28;      /* +0x28 8B wire (with dword_30 = 0xc group) */
    uint32_t dword_30;  /* +0x30 4B */
    uint32_t dword_34;  /* +0x34 4B (end +0x38: exact fit 0x38 allocs) */
};
struct pw_f_c2s_hook192 {           /* slot0 0x140226400: hook_fish 109(0x38)/110(0x28) */
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 */
    uint32_t dword_10;  /* +0x10 */
    uint32_t dword_14;  /* +0x14 */
    uint32_t dword_18;  /* +0x18 */
    uint32_t dword_1c;  /* +0x1c */
    uint32_t dword_20;  /* +0x20 (end +0x24; fits both allocs) */
};
struct pw_f_c2s_tile192 {           /* slot0 0x14021fde0: update_tile_state type 0x28 only (0x18) */
    void* vtable;       /* +0x00 */
    uint64_t type;      /* +0x08 */
    uint32_t dword_10;  /* +0x10 */
    uint32_t dword_14;  /* +0x14 (end +0x18: exact fit alloc 0x18) */
};

/* session193: F-P27 receiver-reachability closed static-half.
   Nested read arm 0x140234dd0 (mode!=1) + envelope slot0 0x14023ca90
   (sender u16) + top serializer 0x14023cc80 (17 types, 6 call sites).
   Read-arm cases for types 31/51/59 stamp DIFFERENT vtables than the
   session191 dup-class vts (update_time_of_day / set_sleep /
   cancel_rogue_wave) with fitting/thin slot0s -- NOT shared bodies.
   Full 112-type alloc-vs-extent census: session193_join.txt.
   Subcall helpers: 0x14021d3f0 writes 0x19B at rcx (3xI32+bool+3xI32
   lanes rel rcx+0x0..+0x18); 0x140188bb0 bulk 0x80B move if rem>=0x80
   else silent skip; 0x1401889c0/9f40 length-prefixed string (u16 len
   cap 0x1fff + bytes; heap-owned buffer, not object); 0x1408f89d0
   2xI32 at rdx (8B). */
struct pw_f_item_sub193 {          /* 0x14021d3f0 target shape (rel rcx); extent end +0x19 */
    uint32_t d0;   /* +0x00 4B */
    uint32_t d4;   /* +0x04 4B */
    uint32_t d8;   /* +0x08 4B */
    uint8_t  b_c;  /* +0x0c 1B ==1-normalized */
    uint8_t  d0d[3]; /* +0x0d..+0x10 head of unaligned dword store @0x14021d51a (covers +0x0d..+0x10) */
    uint32_t d_10; /* +0x10 4B (store @0x14021d54c) */
    uint8_t  pad_14[4]; /* +0x14..+0x18 (no stores walked) */
    uint8_t  b_18; /* +0x18 1B ==1-normalized (end +0x19) */
};
struct pw_f_c2s_uotd193 {          /* type31 vt 0x140aff408 slot0 0x14008fce0 empty; alloc 0x10 */
    void* vtable; uint64_t type; /* +0 empty payload */
};
struct pw_f_c2s_sleep193 {         /* type51 vt 0x140af5e58 slot0 0x140220640 bool@+0x10; alloc 0x18 extent 0x11 */
    void* vtable; uint64_t type; uint8_t bool_10; /* +0x10 end +0x11 */
};
struct pw_f_c2s_crw193 {           /* type59 vt 0x140afab88 slot0 0x14008fce0 empty; alloc 0x10 */
    void* vtable; uint64_t type;
};

/* session194 (2026-12-09): c2s types 23/81/82 slot0 extents (worker-F; plain C).
   Offsets absolute; extent = highest object byte touched by slot0 (read arm).
   Type 23 leave_wardrobe: slot0 0x140220e70 tail-jmps blob helper 0x140188f40
   at obj+0x10 ({ptr+0x00,len+0x08} = 0x10 bytes, end +0x20 == alloc 0x20).
   Type 81 on_use_inventory_equipment: slot0 0x140233c60: dword +0x10, item-sub
   0x14021d3f0 (0x19B) at obj+0x14 (end +0x2d), movsd+dword at +0x30/+0x38
   (end +0x3c <= alloc 0x40).
   Type 82 play_equipment_sfx: slot0 0x140225310: dword +0x10, dword +0x14,
   u16-string 0x1401889c0 at obj+0x18 ({ptr,len} end +0x30), bool +0x28,
   dword +0x2c, dword +0x30 (end +0x34 <= alloc 0x38). */
typedef struct pw_f_c2s23_leave_wardrobe194 { /* t23, alloc 0x20 */
    void* vtable;            /* +0x00 */
    int32_t type23;          /* +0x08 */
    void* blob_ptr;          /* +0x10 (blob helper subobj) */
    int32_t blob_len;        /* +0x18 */
} pw_f_c2s23_leave_wardrobe194;
typedef struct pw_f_c2s81_item_sub194 {    /* shared 0x19B item-sub (0x14021d3f0); mirrors pw_f_item_sub193 */
    int32_t f_00;            /* +0x00 */
    int32_t f_04;            /* +0x04 */
    int32_t f_08;            /* +0x08 */
    uint8_t b_0c;            /* +0x0c bool */
    uint8_t pad_0d[3];       /* +0x0d..+0x10 head of unaligned dword (store @0x14021d51a) */
    int32_t f_10;            /* +0x10 */
    uint8_t pad_14[4];       /* +0x14..+0x18 (no stores walked) */
    uint8_t b_18;            /* +0x18 bool (end +0x19) */
} pw_f_c2s81_item_sub194;
typedef struct pw_f_c2s81_equipment194 {   /* t81, alloc 0x40 */
    void* vtable;            /* +0x00 */
    int32_t type81;          /* +0x08 */
    int32_t pad_0c;          /* +0x0c */
    int32_t f_10;            /* +0x10 */
    pw_f_c2s81_item_sub194 item; /* +0x14 (ends +0x2d) */
    double f_28;             /* +0x28 gap to movsd lane (unaligned view) */
    double f_30;             /* +0x30 movsd lane (end +0x38) */
    int32_t f_38;            /* +0x38 dword lane (end +0x3c) */
} pw_f_c2s81_equipment194;
typedef struct pw_f_c2s82_sfx194 {         /* t82, alloc 0x38 */
    void* vtable;            /* +0x00 */
    int32_t type82;          /* +0x08 */
    int32_t pad_0c;          /* +0x0c */
    int32_t f_10;            /* +0x10 */
    int32_t f_14;            /* +0x14 */
    void* str_ptr;           /* +0x18 (u16-string subobj) */
    int32_t str_len;         /* +0x20 */
    uint8_t b_28;            /* +0x28 bool (=1-normalized) */
    int32_t f_2c;            /* +0x2c */
    int32_t f_30;            /* +0x30 (end +0x34) */
} pw_f_c2s82_sfx194;

/* session195 (2026-12-09): s2c use_rope_hook slot0 owner census (worker-F; plain C).
   Owner vt 0x140b7ec50 COL 0x140bdfbe8 TD .?AUc_server_to_client_event_use_rope_hook@@
   (sole qword hit for slot0 0x140225440; 1-slot vt). Maker 0x140230250 alloc 0x58,
   outer wire imm 0x22=34. Slot0 extent end +0x58 == alloc. Vec24@+0x2c (maker
   writes) aliases item-sub@+0x2c (codec reads) — see session195 finding 2. */
struct pw_f_s2c_use_rope195 {        /* alloc 0x58; slot0 0x140225440 */
    void* vtable;       /* +0x00 */
    int32_t type;       /* +0x08 outer wire imm 0x22 */
    uint16_t f_10;      /* +0x10 2B wire */
    uint8_t pad_12[2];  /* +0x12 */
    int32_t f_14;       /* +0x14 */
    int32_t f_18;       /* +0x18 */
    double vec_1c_lo;   /* +0x1c movsd lane */
    int32_t vec_24;     /* +0x24 dword lane (12B block ends +0x28) */
    int32_t f_28;       /* +0x28 */
    /* item-sub 0x19B at +0x2c (end +0x45); maker vec24 spans +0x2c..+0x48 (alias) */
    uint8_t item_2c[0x19];
    uint8_t pad_45[3];  /* +0x45..+0x48 */
    uint8_t bool_48;    /* +0x48 ==1-normalized */
    double vec_4c_lo;   /* +0x4c movsd lane */
    int32_t vec_54;     /* +0x54 dword lane (end +0x58 == alloc) */
};

/* session196 (2026-12-09): +0x2c lane producer/relay chain (worker-F; plain C).
   Host case 0x53 (0x140855e20) copies req+0x28 (24B) verbatim into maker
   0x140230250 stack70; maker stores at s2c obj+0x2c; slot0 0x140225440 reads
   item-sub 0x14021d3f0 there (+0x2c d0 / +0x30 d4 / +0x34 d8 / +0x38 b_c /
   +0x39 u32 / +0x3c d10 / +0x44 b18; bool@+0x48 follows). Source is a real
   item-sub: c2s 0x53 req+0x28 (slot0 0x140233d00). Twins 0x1402303a0/0x1402304d0
   identical store shape (verified s196); c2s 0x54 req+0x28 likewise item-sub;
   c2s 0x55 slot0 0x140234040 has NO item-sub (6 dwords + 2 bools, s192). */
struct pw_f_s2c_userope_item196 {        /* rel view at s2c obj+0x2c (0x19B) */
    int32_t d0;        /* +0x2c abs */
    int32_t d4;        /* +0x30 abs */
    int32_t d8;        /* +0x34 abs */
    uint8_t b_c;       /* +0x38 abs */
    uint8_t pad_39[3]; /* +0x39..+0x3c head of unaligned dword @+0x39 */
    int32_t d10;       /* +0x3c abs */
    uint8_t pad_40[4]; /* +0x40..+0x44 */
    uint8_t b18;       /* +0x44 abs (end +0x45 abs) */
};

/* session197 (2026-12-09): c2s load_coal slot0 census closure (worker-F; plain C).
   Shared slot0 0x140233ea0 serves vt 0x140af8a58 load_coal (type85, alloc 0x48,
   factory @0x14023655b imm 0x55), vt 0x140b4a9b8 reload_ammo_belt (type84),
   vt 0x140b5c5d8 load_fish (type112). Wire: i32+0x10, i32+0x14, 12B@+0x18..+0x24,
   i32+0x24, item-sub@+0x28 (end +0x41), bool+0x44. Extent +0x45 fits 0x48 allocs.
   Session191 cases rows 85/86 stale (vt 0x140b1ca50 pairing superseded).
   Host relay: case 0x55 (above) copies req+0x28 item-sub verbatim to s2c
   load_coal maker 0x1402304d0 (wire 0x24); case 0x56 maker 0x140230600
   (set_manual_door, wire 0x92) has NO item-sub lane. */
struct pw_f_c2s_loadcoal197 {        /* shared slot0 0x140233ea0, alloc 0x48 */
    void* vtable;       /* +0x00 */
    int32_t type;       /* +0x08 outer wire imm (0x54/0x55/0x70) */
    int32_t f_10;       /* +0x10 */
    int32_t f_14;       /* +0x14 */
    double vec_18_lo;   /* +0x18 movsd lane (12B block @+0x18..+0x24) */
    int32_t f_24;       /* +0x24 */
    uint8_t item_28[0x19]; /* +0x28 item-sub (end +0x41) */
    uint8_t bool_44;    /* +0x44 ==1-normalized (end +0x45) */
};

/* session198 (2026-12-09): c2s load_fish type 0x70 host relay closure (worker-F; plain C).
   Host dispatcher 0x140855e20 case 0x70 @0x14085e611 (JT idx 111 @0x14085e75c)
   relays req+0x28 verbatim (rbx @0x14085e652) via maker 0x1402317f0 to s2c
   load_fish (vt 0x140b6e838 COL 0x140be1aa0 TD .?AUc_server_to_client_event_load_fish@@,
   wire imm 0xc2, alloc 0x50, shared slot0 0x140225610). Source is a real
   item-sub: c2s load_fish vt 0x140b5c5d8 slot0 0x140233ea0 (session197).
   Maker stack map: caller [rsp+0x20]=pair{[req+0x18],[req+0x20]}, +0x28=[req+0x24],
   +0x30=req+0x28 ptr, +0x38=byte[req+0x44]; maker reads +0x60/+0x68/+0x70/+0x78. */
struct pw_f_s2c_loadfish198 {        /* alloc 0x50; slot0 0x140225610 */
    void* vtable;       /* +0x00 */
    int32_t type;       /* +0x08 outer wire imm 0xc2 */
    int32_t pad_0c;     /* +0x0c */
    uint16_t f_10;      /* +0x10 2B wire */
    uint8_t pad_12[2];  /* +0x12 */
    int32_t f_14;       /* +0x14 */
    int32_t f_18;       /* +0x18 */
    double vec_1c_lo;   /* +0x1c movsd lane (12B block @+0x1c..+0x28) */
    int32_t f_24;       /* +0x24 dword lane (in 12B block) */
    int32_t f_28;       /* +0x28 */
    uint8_t item_2c[0x19]; /* +0x2c item-sub (end +0x45); maker vec24 spans +0x2c..+0x48 */
    uint8_t pad_45[3];  /* +0x45..+0x48 */
    uint8_t bool_48;    /* +0x48 ==1-normalized (end +0x49 <= alloc 0x50) */
};
struct pw_f_c2s_loadfish198 {        /* shared slot0 0x140233ea0, alloc 0x48 */
    void* vtable;       /* +0x00 */
    int32_t type;       /* +0x08 outer wire imm 0x70 */
    int32_t pad_0c;     /* +0x0c */
    int32_t f_10;       /* +0x10 */
    int32_t f_14;       /* +0x14 */
    double vec_18_lo;   /* +0x18 movsd lane (12B block @+0x18..+0x24) */
    int32_t f_24;       /* +0x24 */
    uint8_t item_28[0x19]; /* +0x28 item-sub (end +0x41) */
    uint8_t bool_44;    /* +0x44 ==1-normalized (end +0x45) */
};

/* session199 (2026-12-09): s2c shared apply lane in dispatcher 0x14085f6a0 (worker-F; plain C).
   JT @0x1408682bc idx33/34/35/193 -> cases 0x140864425/0x1408644cd/0x140864558/0x1408680eb
   (wire 0x22/0x23/0x24/0xc2). Each case builds stack vec12 from ev+0x1c/+0x24,
   passes rdx=ev+0x2c (item-sub, no copy), stack u16[ev+0x10], i32[ev+0x14],
   i32[ev+0x18], i32[ev+0x28], ptr ev+0x2c, byte[ev+0x48] to its applier
   (0x22->0x140779630, 0x23->0x14077a430, 0x24->0x14077a660, 0xc2->0x14078be60),
   rcx=[game+0xce190]+0x38, rdx=r15 (arg3), r8/r9 game ce5d0/ce600 queues.
   0x22 case additionally reads vec12@ev+0x4c/+0x54 -> stack+0x510. */
struct pw_f_s2c_apply_item199 {        /* s2c apply-view; alloc 0x50 (0x22: 0x58) */
    void* vtable;       /* +0x00 */
    int32_t type;       /* +0x08 outer wire imm (0x22/0x23/0x24/0xc2) */
    int32_t pad_0c;     /* +0x0c */
    uint16_t f_10;      /* +0x10 2B (stack20/28 in cases) */
    uint8_t pad_12[2];  /* +0x12 */
    int32_t f_14;       /* +0x14 */
    int32_t f_18;       /* +0x18 */
    double vec_1c_lo;   /* +0x1c movsd lane (12B block @+0x1c..+0x28) */
    int32_t f_24;       /* +0x24 dword lane (in 12B block) */
    int32_t f_28;       /* +0x28 */
    uint8_t item_2c[0x19]; /* +0x2c item-sub ptr passed verbatim (end +0x45) */
    uint8_t pad_45[3];  /* +0x45..+0x48 */
    uint8_t bool_48;    /* +0x48 byte passed verbatim (end +0x49) */
};

/* session200 (2026-12-09): s2c set_manual_door wire 0x92 receive lane (worker-F; plain C).
   Negative control for the item-sub family (sessions196-199): slot0
   0x1402257f0 (NO .pdata, vt 0x140b823a0 COL 0x140be0cb0 TD .?AUc_server_to_client_event_set_manual_door@@),
   alloc 0x30 (maker 0x140230600 + factory 0x1408f9560), payload 24B:
   u16@+0x10, i32@+0x14, i32@+0x18, 12B@+0x1c..+0x28, byte@+0x28, byte@+0x29.
   NO item-sub (cf. pw_f_c2s_loadfish198/pw_f_s2c_apply_item199). */
struct pw_f_s2c_manualdoor200 {        /* alloc 0x30; slot0 0x1402257f0 (1-slot vt) */
    void* vtable;       /* +0x00 */
    int32_t type;       /* +0x08 outer wire imm 0x92 */
    int32_t pad_0c;     /* +0x0c */
    uint16_t f_10;      /* +0x10 2B wire */
    uint8_t pad_12[2];  /* +0x12 */
    int32_t f_14;       /* +0x14 */
    int32_t f_18;       /* +0x18 */
    double vec_1c_lo;   /* +0x1c movsd lane (12B block @+0x1c..+0x28) */
    int32_t f_24;       /* +0x24 dword lane (in 12B block) */
    uint8_t bool_28;    /* +0x28 byte, ==1-normalized */
    uint8_t bool_29;    /* +0x29 byte, ==1-normalized (end +0x2a <= alloc 0x30) */
};

/* session201 (2026-12-09): manual-door applier early-out tail lanes (worker-F; plain C).
   Applier 0x14077aaf0 door-fetch uses vcall slots 0x180 / 0x188 on the
   lookup-result holder (this = component ptr *[rax]): slot0x188 leg when
   byte [rsp+0x88] (stack48 = bool[ev+0x29]) != 0, else slot0x180 leg;
   store byte stack40 ([ev+0x28]) to [door+0x320] @0x14077abf9 / @0x14077ac32.
   Binary-wide call *0x188(%rax) x7 sites / call *0x180(%rax) x8 sites
   (objdump_all census) span unrelated this-classes incl. a singleton-
   resolved streamer (0x1401c396f/3997): the offsets are generic sampler
   slots, not a door-specific pair. Sibling byte-readers corroborate the
   +0x320 shape: cmpb $0,0x320(%rax) @0x14076eb88 (owner 0x14076e210),
   @0x14078e65b + @0x14078e7a2 (owner 0x14078c7a0), each with cmpb $0,0x1e8
   predecessor. Door-object class identity NOT claimed (finding 3).
   Common tail: rdx=[rax+0x170] @0x14077ac47, rcx=lea [rbx+0x64d0] @0x14077ac4e,
   CALL 0x1401a7810 @0x14077ac55 = blind 0x18B ring enqueue (no deref/lock/
   validation; E s92 / I s149 bodies adopted in substance). */
struct pw_f_s2c_manualdoor_tail201 {  /* applier tail arg/queue view (queue is scene+0x30 ring, not applier-owned) */
    void* door;          /* +0x00 [rax] fetch result stored at [door+0x320] */
    uint8_t byte_320;    /* +0x320 ==1-normalized bool ([ev+0x28] wire) */
    uint8_t pad_321[0x170 - 0x321 + 0x170]; /* placeholder to keep offsets honest: see byte_170 below */
    void* enqueue_obj;   /* +0x170 [rax+0x170] -> rdx of 0x1401a7810 */
};

/* session201 CORRECTION (same session): the block above mis-ordered fields
   (+0x170 precedes +0x320). Authoritative layout below; disregard above. */
struct pw_f_s2c_manualdoor_tail201b { /* door-object view (rax fetch result) */
    uint8_t pad_000[0x170];   /* +0x000 */
    void* enqueue_obj;        /* +0x170 [rax+0x170] -> rdx of 0x1401a7810 @0x14077ac47 */
    uint8_t pad_178[0x320 - 0x178]; /* +0x178 */
    uint8_t byte_320;         /* +0x320 ==1-normalized bool ([ev+0x28] wire) */
};

/* session202 (2026-12-10): physics-scene event record family behind the
   manual-door tail enqueue (worker-F; plain C).
   0x1401a7810 allocs 0x18B, dead-stores base vt 0x140b560a8 then final vt
   0x140aef448 slot0 0x1401a9160 (sized-free 0x18) slot1 0x1401a1b30 (apply).
   COL 0x140bf3a10 TD .?AUevent_set_activate@mm_physics_scene@@ (pefile);
   base COL 0x140bf6d40 TD .?AUevent@mm_physics_scene@@ slot0 0x1401a8ea0
   (sized-free 0x8) slot1 0x14008fce0 (c2 00 00 bare ret). Sibling event
   slot0 0x1401a9160 is shared by 16 event vts (qword census). */
struct pw_f_phys_event_setactivate202 { /* alloc 0x18 (0x1401a7810) */
    void* vtable;       /* +0x00 final 0x140aef448 (base 0x140b560a8 dead-store) */
    void* payload_A;    /* +0x08 rdx arg (door [door+0x170] in 0x92 lane) */
    void* payload_B;    /* +0x10 [this+0x10] leg B; 0 in 0x92 lane (0x1401a7850) */
};

/* session203 (2026-12-10): tile-streaming pseudo-tile host chain behind
   sim+0x64d0 (worker-F; plain C).
   Host ctx 0x1405891f0 host {items_array@+0x40? by shape, cap@+0x48 dword,
   head@+0x4c dword, entry stride 0x270}; entry 0x270 layout from
   0x1405797b0/0x14057abf0 walks: countdown@+0x1a8 (dec-if-nonzero),
   sync@+0x1c8 (ticket mutex block, published@+0x98/reserved@+0x9c relative),
   ring@+0x1b0 {items+0,cap+8,head+0xc,count+0x10}, holder ring@+0x70
   {items+0x70,cap+0x78,head+0x7c,count+0x80}, float@+0x38 (E SYMBOLS-E:173),
   bounds ints @+0x28/+0x2c/+0x30/+0x34 (0x14057abf0 halves).
   Holder direct/threaded legs are distinct from the physics-event ring:
   NO slot1 (call *0x8) dispatch in either walked body (session203).
   0x1401a2850 zero-init helper stores arg (0 at all sites) to obj+8 and
   ~15 ring-substruct slots incl. lea obj+0x30. */
struct pw_f_tile_host203 {
    uint8_t pad_000[0x40];
    void* entries;        /* +0x40 stride-0x270 entry array (idx*0x270) */
    int32_t cap_48;       /* +0x48 modulo divisor */
    int32_t head_4c;      /* +0x4c */
};
struct pw_f_tile_entry203 {
    uint8_t pad_000[0x28];
    int32_t bound_28;     /* +0x28 */
    int32_t bound_2c;     /* +0x2c */
    int32_t bound_30;     /* +0x30 */
    int32_t bound_34;     /* +0x34 */
    double float_38;      /* +0x38 (E cite only) */
    uint8_t pad_40[0x30]; /* +0x40..+0x70 */
    void* holders_items;  /* +0x70 holder ring items */
    int32_t holders_cap;  /* +0x78 */
    int32_t holders_head; /* +0x7c */
    int32_t holders_count;/* +0x80 */
    uint8_t pad_88[0x88 - 0x84];
    /* ctx subobject at +0x88 forwarded as stack arg (lea entry+0x88) */
    uint8_t pad_ctx[0x1a8 - 0x88 - 0x08];
    int32_t countdown_1a8;/* +0x1a8 dec-if-nonzero */
    uint8_t pad_1ac[4];
    void* ring1b0_items;  /* +0x1b0 ticket-drain ring items */
    int32_t ring1b0_cap;  /* +0x1b8 */
    int32_t ring1b0_head; /* +0x1bc */
    int32_t ring1b0_count;/* +0x1c0 */
    uint8_t pad_1c8[0x1c8 - 0x1c4];
    /* sync block at +0x1c8: mutex+0, condvar+0x50, published+0x98, reserved+0x9c (relative) */
};

/* session204: common item-interaction applier (0x23/0x24/0xc2) gate skeleton.
   All three appliers in 0x14085f6a0 dispatcher share this resolve+gate+emit shape.
   rcx=sim+0x38 (r14/r15), rdx=arg3 peer container (rbx/rdi), stack carries
   u16 peer_id, i32 sim_slot_id, i32 idx, vec12, item-sub ptr, bool byte.
   Gates (all must pass; any fail -> silent return, no world effect, no emit):
     peer resolve: ring {items+0x1d8,cap+0x1e0,head+0x1e4,count+0x1e8} by u16==[elem+0x80];
     vehicle: [peer+0x98] (veh) non-null, [veh+0x90] non-null, *[[veh+0x90]] != 0;
     sim ring: +0x4cb0/+0x4cb8/+0x4cbc/+0x4cc0 by i32==[entry+0x4], [entry+0x10]==5,
               [entry+0x8] non-null, *[entry+0x8]+0x10 non-null, [entry byte]==0,
               idx < *[entry+0x8]+0x10; spatial lookup 0x1404aca40 non-null. */
typedef struct pw_f_s2c_item_apply_inner204 {
    /* peer container (arg3) -- same ring shape as pw_f_c2s_loadfish198 arg3 */
    void*    items;            /* +0x1d8 */
    uint32_t cap;              /* +0x1e0 */
    uint32_t head;             /* +0x1e4 */
    uint32_t count;            /* +0x1e8 */
    /* vehicle (from [peer+0x98]) */
    void*    veh;              /* peer+0x98 */
    void*    veh_sub;          /* veh+0x90 */
    /* sim ring (at sim+0x4cb0 family) */
    void*    sim_ring_items;   /* sim+0x4cb0 */
    uint32_t sim_ring_cap;     /* sim+0x4cb8 */
    uint32_t sim_ring_head;    /* sim+0x4cbc */
    uint32_t sim_ring_count;   /* sim+0x4cc0 */
    /* stack-carried scalars (from s2c object) */
    uint16_t peer_id;          /* +0x10 in s2c obj -> stack28 */
    int32_t  sim_slot_id;     /* +0x14 -> stack30 (f14) */
    int32_t  idx;              /* +0x18 -> stack38 (f18) */
    /* vec12 @ stack40 (from s2c obj +0x1c/+0x24) */
    double   vec_x;            /* +0x00 */
    double   vec_y;            /* +0x08 */
    int32_t  vec_z;            /* +0x10 */
    void*    item_sub_ptr;     /* stack50 (ev+0x2c, verbatim) */
    uint8_t  bool_byte;        /* stack58 (ev+0x48) */
} pw_f_s2c_item_apply_inner204;

/* session205: shared sync emit 0x140782f80 (s2c item-apply convergence).
   Callers (E8 census pefile): appliers 0x14077a632/0x14077a99a/0x14078c1cf
   + dispatcher case 0x26 (transponder_locator_pulse) @0x140864648.
   rcx = holder whose [rcx] is scene (ring items+0x6380, cap+0x6388,
   head+0x638c, count+0x6390); rdx = arg3 peer container; r8/r9 saved
   unused in body head; stack: +0x98 id (r11d), +0xa0 idx->0x14053c8d0 edx,
   +0xa8 ptr->rbx, +0xb0 bool byte, +0x70 queue base, +0x78 peer-ring base.
   Binary-search over scene ring by [elem+0x98]==id, then 0x14053c8d0 write,
   then (bool!=0) alloc 0x38 c_client_to_server_request_play_equipment_sfx
   (wire 0x52 @+8, vt 0x140b63648 slot0 0x140225310, COL 0x140bd4d68
   TD .?AUc_client_to_server_request_play_equipment_sfx@@) + enqueue
   0x140236ed0 on ring at [rsp+0x78]+0x340; then inventory-UI 0x1406951a0. */
typedef struct pw_f_s2c_item_sync_emit205 {
    void*    scene_ring_items; /* scene+0x6380 */
    uint32_t scene_ring_cap;   /* scene+0x6388 */
    uint32_t scene_ring_head;  /* scene+0x638c */
    uint32_t scene_ring_count; /* scene+0x6390 */
    uint32_t search_id;        /* stack+0x98 (r11d) == [elem+0x98] */
    uint32_t write_idx;        /* stack+0xa0 -> edx for 0x14053c8d0 */
    void*    write_src;        /* stack+0xa8 -> rbx (vec/src) */
    uint8_t  bool_byte;        /* stack+0xb0 (==0 skips equip emit) */
    void*    queue_base;       /* stack+0x70 ([..]+0xbb9f8 check) */
    void*    peer_ring_base;   /* stack+0x78 (+0x340 enqueue target ring) */
} pw_f_s2c_item_sync_emit205;

/* session206: wire-0x29 on_use_inventory_equipment apply 0x140783690 (closes
   session205 finding 5(ii)) + forwarder target 0x14076d150 (closes session205
   finding 5(iii)) + shared write head 0x14053c8d0 idx==0xa legs (closes
   session205 finding 5(i)). Slot0 serializer 0x140225310 already walked
   session194 (finding 5(iv) stale-closed -- see PROGRESS-F session206).
   0x140783690: scene-ring binary search by [elem+0x98]==r8d, veh=[elem+0x90]
   ->[veh], global item table at 0x140cf5fe8 stride 0xc8 indexed by
   movslq r9d, spawn via 0x1403252e0, veh fields +0x4200/+0x4208/+0x4210/
   +0x4214/+0x4218/+0x4220/+0x4228/+0x4230/+0x4254, legs via 0x140290c10/
   0x140290e40, record via 0x1408cb640 on scene+0xbb268 queue.
   0x14076d150: elem r8 (null -> ret), src rec stack77 indexed [src]==item,
   write via 0x14053c8d0(elem, r9d, src), then item switch (4..0x49, JT
   byte@0x14076d9f8 targets@0x14076d9c8): queue fields +0xbc0/+0xbcf/+0xc5c/
   +0xc64/+0xc68, elem +0x3ed/+0x3f0/+0x4d8/+0x4d9, veh +0x24fc/+0x2780/
   +0x2788/+0x278c/+0x2820/+0x4098/+0x4428 ring/+0x4440/+0x46a0/+0x46a8/
   +0x46ac/+0x46b0/+0x469c LCG state, item 0x13 alloc 0x10
   c_event_logic_to_game_set_voice_chat (vt 0x140ba3ef0, COL 0x140bce3c8,
   TD .?AUc_event_logic_to_game_set_voice_chat@@) byte@+8=[src+0xc] enqueue
   0x140236ed0. No authority check besides online flag [0x140cef64f] reads
   on items 0x13/0x19/0x49 and [elem+0x4d8] UI gate (r12b). */
typedef struct pw_f_s2c_onuse_inv206 {
    void*    scene;            /* [rcx] */
    uint32_t elem_id;          /* r8d == [elem+0x98] search key */
    int32_t  item_idx;         /* movslq r9d -> global table index */
    void*    queue_base;       /* rdx saved (rsi) */
    void*    spawn_ctx;        /* stack arg -> rdx for 0x1403252e0 */
    uint8_t  use_flag;         /* stack byte (r12b==0 selects leg) */
    float    lane_a;           /* stack float (xmm2 factor) */
    float    lane_b;           /* stack float (xmm3) */
    void*    elem;             /* ring hit */
    void*    veh;              /* [elem+0x90] -> [veh] */
    void*    veh_spawn;        /* [veh+0x4208] spawn result */
    /* veh spawn fields */
    uint32_t veh_4210;         /* +0x4210 */
    uint32_t veh_4214;         /* +0x4214 */
    float    veh_4230;         /* +0x4230 */
} pw_f_s2c_onuse_inv206;

typedef struct pw_f_inventory_use_dispatch206 {
    void*    queue_rcx;        /* rcx -> rbx (restored from stack+0x20/rsp) */
    void*    ring_rdx;         /* rdx saved [rsp+0x20] -> rbx at tail */
    void*    elem_r8;          /* r13 (null -> early ret) */
    int32_t  write_idx_r9d;    /* -> edx for 0x14053c8d0 */
    void*    src_rec;          /* stack arg r14; [src+0x00]=item */
    uint8_t  src_byte_c;       /* [src+0x0c] */
    uint32_t src_dword8;       /* [src+0x08] */
    float    src_float4;       /* [src+0x04] */
    uint8_t  elem_4d8;         /* [elem+0x4d8] -> r12b (UI gate) */
    void*    veh;              /* [elem+0x90] -> [veh] -> esi/rsi */
    uint32_t item;             /* [src]-4 in 0..0x45 else default tail */
    /* item 0x13 event (alloc 0x10) */
    void*    evt_vt;           /* 0x140ba3ef0 final (0x140b13308 base store dead) */
    uint8_t  evt_byte8;        /* +0x08 = [src+0x0c] */
} pw_f_inventory_use_dispatch206;

/* 0x14053c8d0 idx==0xa leg: item=movslq [r8]; global item table stride 0xc8
   field +0x3==3 gate; JT over items 0..0x95 (byte@0x14053cae4,
   targets@0x14053caa4): 15 special items compute edx from [elem+0x140]
   flag, converge [elem+0x1a4]=edx + [elem+0x1a8]=1; default/>0x95 path
   stores mov dx,[elem+0x3ed] (edx==0 here) then same converge. */
typedef struct pw_f_slot_write_idxa206 {
    void*    slot_rcx;         /* r11 in legs */
    uint32_t idx_edx;          /* <0xb gate; ==0xa leg */
    void*    src_r8;           /* vec src; [src+0x00]=item (sign-extended) */
    int32_t  item;             /* movslq [r8] */
    uint32_t table_f3;         /* [0x140cf5fe0+item*0xc8] dword ==3 gate */
    uint8_t  elem_140_flag;    /* [elem+0x140] selects edx pair/base */
    uint32_t elem_1a4;         /* OUT: computed value (or 0 default) */
    uint8_t  elem_1a8;         /* OUT: =1 on every idx==0xa dispatch path */
    uint16_t elem_3ed;         /* OUT: default-path u16 store @0x14053ca87 */
} pw_f_slot_write_idxa206;

/* 0x1403252e0 spawn-slot lookup: ring array stride 0x38, owned by a
   container whose fields are +0x240 base, +0x248 modulus, +0x24c start
   index, +0x250 count. Matches [slot+0x08] against ctx.id ([rdx+0x8])
   and memcmp(slot, ctx, 8) (0x1409a1850); returns matched slot ptr or
   NULL. Used by vehicle/actor code (0x1403e7e90/0x1403e802d store the
   matched slot's +0x50 dword to owner+0x304) and wire-0x29 apply
   (0x140783775, result -> [veh+0x4208], null -> exit). */
typedef struct pw_f_spawn_slot207 {
    void*    base;             /* container+0x240: r15 ring base */
    uint32_t modulus;          /* container+0x248: ebp divisor */
    uint32_t start;            /* container+0x24c: r13d initial index */
    uint32_t count;            /* container+0x250: esi loop bound */
    void*    ctx;              /* rdx arg: +0x00 prefix8, +0x08 id */
    uint32_t ctx_id;           /* [ctx+0x08] == r12d target */
    /* stride 0x38 slot layout (partial, matched fields only): */
    uint64_t slot_prefix8;     /* slot+0x00, memcmp'd against ctx+0x00 (8B) */
    uint32_t slot_id;          /* slot+0x08, primary key == ctx_id */
    uint32_t slot_field_2c;    /* slot+0x2c: div/modulus source (callers use) */
    uint32_t slot_field_28;    /* slot+0x28: divisor used in caller divl */
    void*    slot_field_20;    /* slot+0x20: base for caller +0x50 lookup */
    uint32_t slot_field_50;    /* slot+0x50: stored to owner+0x304 by callers */
} pw_f_spawn_slot207;

/* session208: socket/use legs walked from wire-0x29 apply @0x140783810/871.
   dst = veh+0x41a0 area (lea @0x1407837fb/856); src = veh+0x1fc8 area (lea @...).
   init via reset 0x14028fd10 (six holder clears, [dst+0x70]=0 tail).
   container at dst+0x68: buckets+0x20, cap+0x28, count+0x2c, hdr+0x10/+0x14/+0x18/+0x1c.
   spawn via 0x14028b2e0(rcx=[dst+0x60], rdx=&stack60, r8=elem+0x30-ish).
   holder assign via 0x1408ec420 (CONFLICTS :1477 D/F row). */
typedef struct pw_f_presence_dst208 {
    void*    holder0;          /* +0x00 result holder (290e40/flag0) */
    void*    holder0_b;        /* +0x08 = [result+8] tail store */
    void*    holder20;         /* +0x20 (reset pair) */
    void*    owned28;          /* +0x28 */
    void*    holder10;         /* +0x10 (reset pair) */
    void*    owned18;          /* +0x18 */
    void*    holder30;         /* +0x30 */
    void*    owned38;          /* +0x38 */
    void*    holder40;         /* +0x40 flag!=0 result holder */
    void*    holder40_b;       /* +0x48 = [result+8] */
    void*    holder50;         /* +0x50 */
    void*    owned58;          /* +0x58 */
    void*    spawner;          /* +0x60 rcx for 0x14028b2e0 */
    void*    container;        /* +0x68 probe container (null -> early ret) */
    uint32_t mode70;           /* +0x70: 290c10 flag1=3, flag0/mode4=1 */
    uint32_t tag74;            /* +0x74: 290c10=1, 290e40=4 */
    uint64_t copy78;           /* +0x78 src qword0 */
    uint64_t copy80;           /* +0x80 src qword1 */
    uint64_t copy88;           /* +0x88 src qword2 */
    float    scaleA90;         /* +0x90 xmm2 store */
    float    scaleB94;         /* +0x94 xmm3 store */
} pw_f_presence_dst208;

/* session209: ring40 append allocator 0x1408cb640 (112B true entry) + grow
   0x1408e1290 + clear 0x1408cb6b0. Header {items+0, cap+8, head+0xc,
   count+0x10} at rcx (= ring base; wire-0x29 apply passes [rsi]+0xbb268
   with rcx=[rsi] first @0x140783876 then add $0xbb268 @0x14078388b --
   rsi = holder rcx arg alias, [rsi] = scene ptr per 0x14078369d).
   Append: count==cap -> grow(2cap, min 0x20) via 0x1408e1290;
   count++ @+0x10 BEFORE index; slot = ((head-1)+count_new) % cap via
   div @0x1408cb680 (head loaded only, never stored in append);
   elem stride 0x28: zero a/b/c then f18=f1c=1.0f (movl + movq).
   Grow 0x1408e1290: newcap==oldcap -> ret; newcap==0 -> free+zero;
   else alloc newcap*0x28 via 0x1409b6adc(align 0x10), copy wrapped
   [head, head+count) in <=2 segments via 0x1409a1120, free old via
   0x1409b6ac0, head=0 @+0xc, items/cap stored. NO lock/token/memset
   elsewhere in either body (own dump grep).
   Clear 0x1408cb6b0 walks same header calling refdrop 0x1408cb5a0
   per elem (decl [elem+8], free 0x70 inner + 0x10 node at zero),
   then frees items; wire-0x29 elem a/b/c are veh-subobject ptrs
   (+0x4218/4220/4228) with no [ptr+8] refcount store visible in
   apply -- do NOT assume clear is safe on this ring. */
typedef struct pw_f_ring40_hdr209 {
    void*    items;            /* +0x00 elem array, stride 0x28 */
    uint32_t capacity;         /* +0x08 divisor (div @0x1408cb680) */
    uint32_t head;             /* +0x0c (grow resets to 0) */
    uint32_t count;            /* +0x10 (pre-incremented in append) */
} pw_f_ring40_hdr209;
typedef struct pw_f_ring40_elem209 {
    uint64_t a;                /* +0x00 wire: veh+0x4218 */
    uint64_t b;                /* +0x08 wire: veh+0x4220 */
    uint64_t c;                /* +0x10 wire: veh+0x4228 */
    float    f18;              /* +0x18 default 1.0f; wire: [veh+0x4230]*[[veh+0x4208]+0x14] */
    float    f1c;              /* +0x1c default 1.0f; wire: f18*f18 (square store) */
    uint32_t pad20;            /* +0x20 (movq tail, unused by these writers) */
    uint32_t pad24;            /* +0x24 */
} pw_f_ring40_elem209;

/* session210: scene+0xbb268 ring40 consumer Phase A2 in 0x1407632d0
   (vehicle_creature_sit_update_driver, .pdata 0x1407632d0-0x140765c98).
   Header {items+0xbb268, cap+0xbb270, head+0xbb274, count+0xbb278} read
   @0x140763dcb-df3; 4-unrolled + remainder walk stride 0x28 (lea rdx*5*8),
   div %cap @0x140763e16 etc. Elem lanes a/b/c are DOUBLE pos components
   (movsd @0x140763e24/32/41), NOT pointers -- corrects the wire-0x29
   reading of a/b/c as veh-subobject ptrs for THIS ring (producer stores
   are qword moves of float-pair values; consumer reinterprets as double).
   f18 product is never read in consumer; gate is [elem+0x1c] radius2
   (comiss vs d2 + best). Best-pos -> [body+0x3d8/3e0/3e8] + per-peer
   s2c_sync_creature_state 0x140230ef0 @0x140764257.
   Producer twin @0x140775cdf (owner 0x140770bf0 terrain_heightfield_world_init_pass
   per B/I/J) gates on [scene+0xbb280]==0 @0x140775cbb-c2 before append;
   wire-0x29 apply @0x140783892 has NO such gate (asymmetry, finding 3). */
typedef struct pw_f_scene_ring40_hdr210 {
    void*    items;            /* +0xbb268 */
    uint32_t capacity;         /* +0xbb270 */
    uint32_t head;             /* +0xbb274 */
    uint32_t count;            /* +0xbb278 */
    uint32_t gate280;          /* +0xbb280 producer gate (775cbb) */
} pw_f_scene_ring40_hdr210;
typedef struct pw_f_scene_ring40_elem210 {
    double   x;                /* +0x00 movsd @0x140763e24 */
    double   y;                /* +0x08 movsd @0x140763e32 */
    double   z;                /* +0x10 movsd @0x140763e41 */
    float    f18;              /* +0x18 producer product (unread here) */
    float    r1c;              /* +0x1c radius2 gate */
    uint32_t pad20;            /* +0x20 */
    uint32_t pad24;            /* +0x24 */
} pw_f_scene_ring40_elem210;

/* session211: gate-writer census for the three session210 open gates.
   (a) scene+0xbb280 producer gate (cmp @0x140775cbb-c2): imm32 census over
   .text finds exactly ONE hit (the gate cmp itself); +0xbb27c/+0xbb284 = 0
   hits; no lea/add $0xbb280 form. No writer found -- treat as never-written
   (zero-init) pending computed-ptr evidence. Gate is ring-hdr +0x18.
   (b) scene+0xbaeb8/baebc/baec0/baec4/baec8/baecc config block: sole direct
   writer of +0xbaebc is 0x1405eb511 (mov r9d) copying [scene+0xbbaac..bbab0]
   sources into the +0xbaeb8 block @0x1405eb4d1-511; sole direct write to
   +0xbaeb8 qword outside init is dispatcher toggle @0x140790e55 (1<->100);
   init @0x1405e71f8 sets +0xbaeb8=1 (qword). Consumer mask reads:
   (scene+0xbaebc ^ [body+0x98]) & 0x3f @0x14076342a-43a (Phase-A skip to
   0x140764270) and & 0x3ff @0x140763580-59b (leg gate) -- same xor operand,
   different masks. +0xbaebc is a scene dword, readable as signed float via
   cvtsi2ssl @0x140744da3.
   (c) singleton (0x140d06810 via 0x140296940) byte +0x4d: byte1 of dword
   +0x4c (init 0x41200000 @0x140296827 / template 0x01000000 @0x140296b06 ->
   0x00). Writers: config-string setter 0x1405b0be8 (mov bl,0x4d(%rax) after
   call 0x140296940; key string 0x140b188c0 'sharks', 7-char match loop
   @0x1405b0bd0-e8) and toggle stub 0x14079d411 (bl = ([+0x4d]==0) then store).
   Consumer Phase-A2 gate cmp [rax+0x4d],r12b(0) @0x140763dbe-c2 (skip scan
   when 0) + second gate @0x1407637bc-c0. Byte name beyond 'sharks' key NOT
   claimed (key string is evidence, semantics not). */
typedef struct pw_f_scene_cfg211 {
    uint64_t baeb8;            /* +0xbaeb8 init=1 @0x1405e71f8; toggle 1<->100 @0x140790e55 */
    uint32_t baebc;            /* +0xbaebc sole writer @0x1405eb511; xor masks @76342a/763580 */
    uint32_t baec0;            /* +0xbaec0 copy @0x1405eb4fe */
    uint32_t baec4;            /* +0xbaec4 copy @0x1405eb4f1 */
    uint32_t baec8;            /* +0xbaec8 copy @0x1405eb504 */
    uint32_t baecc;            /* +0xbaecc copy @0x1405eb50a */
} pw_f_scene_cfg211;
typedef struct pw_f_singleton211_cfg {
    uint8_t pad00[0x30];
    uint8_t b30; uint8_t b31; uint8_t b32; uint8_t b33; uint8_t b34; uint8_t b35; uint8_t b36; uint8_t b37;
    uint8_t b38; uint8_t b39; uint8_t b3a; uint8_t b3b; uint8_t b3c; uint8_t b3d; uint8_t b3e; uint8_t b3f;
    uint8_t b40; uint8_t b41; uint8_t b42; uint8_t b43; uint8_t b44; uint8_t b45; uint8_t b46; uint8_t b47;
    uint8_t b48; uint8_t b49; uint8_t b4a; uint8_t b4b; uint8_t b4c; uint8_t gate4d; uint8_t b4e; uint8_t b4f;
    uint8_t b50; uint8_t b51; uint8_t b52; uint8_t b53; uint32_t f54; uint8_t b58; uint8_t b59; uint8_t b5a; uint8_t b5b;
} pw_f_singleton211_cfg;

/* session215: s2c wire-5 (set_net_stats) receiver + marker-label lane shapes.
   Wire-5 case @0x140862fc5 (dispatcher 0x14085f6a0 JT idx4) copies ev+0x18..0x2c
   verbatim into peer+0xa4..0xb8 (six dwords, unconditional) then sets
   [sim+0x3c43]=1. Event field map (serializer 0x1402212d0 this session):
   ev+0x10 i32 tick, ev+0x14 u16 peer_id, ev+0x18..0x2c i32 x6.
   Peer stats fields consumed by 0x140796b40: +0xa8 (synced/slow/desynced
   thresholds <5/5..9/10..49/>=50), +0xb8 (ms label + colour ratio
   ([+0xb8]-20)/180 clamp [0,1]). Producer (fixed-step @0x14086be00-0x14086bea5
   this session): ev+0x18=[rebuild+0xa4], ev+0x1c=[subject+0xa8],
   ev+0x20=[subject+0xac], ev+0x24=[subject+0xb0], ev+0x28=[subject+0xb4],
   ev+0x2c=[subject+0x138] latched -- note ev+0x2c source is +0x138, NOT
   peer+0xb8 producer-side; receiver writes it to peer+0xb8. Label object
   (+0x58 strbuf/+0x60 len/+0x68 colour dword/+0x80 text obj/+0xa8 geom ptr/
   +0xb0 shadow len/+0xb4 dirty byte) shared by 0x140246f00 (set-if-changed,
   memcmp gate) / 0x140247140 (apply -> rebuild x1/x2) / 0x140246fd0
   (colour rebuild+swap, gated [obj+0xa8]!=0). */
typedef struct pw_f_peer_stats215 {
    uint8_t  _pad00[0x80];
    uint16_t peer_id80;         /* +0x80 ring key (resolver cmp) */
    uint8_t  _pad82[0x22];
    int32_t  f_a4;              /* +0xa4 wire ev+0x18 */
    int32_t  tick_a8;           /* +0xa8 wire ev+0x1c; label thresholds this session */
    int32_t  f_ac;              /* +0xac wire ev+0x20 */
    int32_t  f_b0;              /* +0xb0 wire ev+0x24 */
    int32_t  f_b4;              /* +0xb4 wire ev+0x28 */
    int32_t  ms_b8;             /* +0xb8 wire ev+0x2c (src subject+0x138); ms label + colour ratio */
} pw_f_peer_stats215;
typedef struct pw_f_marker_label215 {
    uint8_t  _pad00[0x58];
    void*    str58;             /* +0x58 str16 buf ptr */
    int32_t  len60;             /* +0x60 str16 len (gate cmp) */
    uint32_t colour68;          /* +0x68 colour dword bytes 68..6b */
    uint8_t  _pad6c[0x10];
    uint8_t  text80[0x28];      /* +0x80 text/geometry obj (rebuild target) */
    void*    geom_a8;           /* +0xa8 geometry ptr (fd0 gate) */
    int32_t  len_b0;            /* +0xb0 shadow of +0x68 */
    uint8_t  dirty_b4;          /* +0xb4 cleared on apply */
} pw_f_marker_label215;

/* session216: wire-5 cadence bound + fresh-vs-into-existing rebuild contrast.
   Cadence (fixed-step 0x14086a4c0): [game+0xce3d4] incl @0x14086bcdc per
   fixed-step; >0xf -> [rbp-0x7f]=1 + ce3d4=0 @0x14086bceb-f4 (1-in-16).
   Inner loop gate: test r9b je 0x14086bf41 @0x14086bd8f-92; self-skip
   cmp r13,r14 je 0x14086c10f @0x14086bf41-44 (sink == subject). Inner
   inc+jmp @0x14086c10f-126 reloads r9d from [rbp-0x7f] @0x14086c11f
   (step-global). Net: <=1 wire-5 event per fixed-step (the 16th) per
   non-self subject; non-16th steps skip alloc+mutex+enqueue wholly.
   Receiver set (dispatcher wire-5 case @0x14086301f, session215) remains
   unconditional-on-hit with no dedup -- cadence bounds P24 rate, does
   not remove it. pw_f_fixedstep_relay_cadence (session140) stands.
   Rebuild contrast: 0x1401ba790 (fresh, session172) calls bufinit
   0x1408d0120 (zero-then-check, session173 dead-check); twin
   0x1401ba990 (into-existing, 409B) inlines resize: vertBytes=count*24
   cmp [buf+8] @0x1401baaa55 / idxBytes=(count*6)*2 cmp [buf+0x18]
   @0x1401baa87 before free(0x1409b6ac0)/alloc(0x1409b6adc,0x10).
   Shared scan 0x1401ba080 / measure 0x1401ba420 / quad 0x1401bab30
   have E8=2 each (sole callers 790+990, pefile this session). No new
   struct this session; pw_f_peer_stats215 + pw_f_marker_label215
   (session215) and pw_f_ui_text_draw_elem172 (session172) stand. */

/* session217: peer-transform + animation-state mirror pair (fixed-step
   1-in-ce574 leg @0x14086bf54, dispatcher wire 0x0b/0x0c).
   Cadence: [game+0xce570] incl @0x14086bcff; >= [game+0xce574] ->
   [rbp-0x80]=1 + ce570=0 @0x14086bd0d-1a. ce574 default 10 (ctor
   movl $0xa @0x14089999a); imm32 ce574 census 3 hits (gate cmp, ctor,
   receiver snapshot @0x1408635c8). Mirror guard chain (inner loop):
   cmpb $0,[rbp-0x80] je inc @0x14086bf4a-4e; cmpl $2,[subject+0x118]
   jne inc @0x14086bf54-5c; cmpq $0,[subject+0x98] je inc
   @0x14086bf62-6a; cmpb $0,[subject+0x58] je inc @0x14086bf70-75.
   Wire-0xb ev (alloc 0x38, vt 0x140b4b478, stamp 0xb @0x14086bfa3):
   ev+0x10=[subject+0], ev+0x18=[subject+8], ev+0x20=[subject+0x10]
   (24B pos/quat block as qwords), ev+0x28=(u16)[subject+0x80],
   ev+0x2c=[subject+0x30], ev+0x30=[subject+0x34]; enqueued into
   [sink+0x108]+0x18 ring (grow 0x1408e2260 @0x14086c016).
   Type-0x0c ev (alloc 0x20, vt 0x140b4c920, stamp 0xc @0x14086c087):
   ev+0x10=(u16)[sinkObj+0x80], ev+0x12=(u16)[sinkObj+0x62],
   ev+0x14=(u16)[sinkObj+0x60], ev+0x16=[subject+0x64],
   ev+0x17=[subject+0x65], ev+0x18=[subject+0x66],
   ev+0x19=[subject+0x67]; enqueued SAME sink ring+0x18
   (grow @0x14086c0e1). Both legs run back-to-back per qualifying
   (sink,subject) pair every ce574-th fixed-step; non-qualifying
   steps skip both alloc/enqueue wholly. Serializers: wire-0xb
   0x140221470 (34B, u16-first, NOT offset order), type-0x0c
   0x140221560 (10B, offset order). Receivers copy into the
   resolved peer chain (0x14017b3b0 x2/x3); wire-0xb gated by
   0x1401e7ce0 finite-check (E8=18), type-0x0c ungated. */
typedef struct pw_f_s2c_peer_transform217 {
    uint8_t  _pad00[0x10];
    uint64_t q10;               /* +0x10 from subject+0 producer / 24B block rx */
    uint64_t q18;               /* +0x18 */
    uint64_t q20;               /* +0x20 */
    uint16_t peer_id28;         /* +0x28 (u16) wire-first */
    uint32_t pad2a;
    int32_t  f2c;               /* +0x2c */
    int32_t  f30;               /* +0x30 */
} pw_f_s2c_peer_transform217;
typedef struct pw_f_s2c_anim_state217 {
    uint8_t  _pad00[0x10];
    uint16_t id10;              /* +0x10 */
    uint16_t f12;               /* +0x12 */
    uint16_t f14;               /* +0x14 */
    uint8_t  b16;               /* +0x16 */
    uint8_t  b17;               /* +0x17 */
    uint8_t  b18;               /* +0x18 */
    uint8_t  b19;               /* +0x19 */
} pw_f_s2c_anim_state217;

/* Worker F session218 (2026-12-10): anim-state receiver setters + wire-0xb
   apply pair (dispatcher 0x14085f6a0 cases type-0x0c/wire-0xb; closes
   session217 next step). Character subobj = char+0x290 (session102/103/109
   blocks stand). The five setters (all sole-E8, all on lea[char+0x290]):
     0x14029dee0 [sub+0x1d8], 0x14029df40 [sub+0x1dc] (session109 body),
     0x14029dc80 dl->sub+0x1d0=lane+0x148/0 (UNGATED, no refresh tail),
     0x14029df00 [sub+0x1e4], 0x14029df20 [sub+0x1e5].
   dee0/df00/df20/df40 are compare-gated (equal -> plain ret, no refresh);
   changed -> store (+ df40's 3->4 assigner leg) + tail-jmp refresh
   0x14029e130. dc80 is the sole exception: NO compare, NO refresh --
   writes qword [sub+0x1d0] unconditionally (dl!=0 -> [sub+0x148], else 0)
   and rets. Extra refresh tails on unchanged wire-0x0c packets therefore
   come only from dc80 calls that run before the gated four (receiver
   order: dee0, df40, dc80, df00, df20 @0x14086366a/683/695/6a7/6b9).
   Wire-0xb receiver apply (rsi = doubly-resolved peer char):
     char+0x218 = prev 32B block {24B qwords + dwords +0x18/+0x1c},
       written by 0x140739e90(rcx=+0x218, rdx=+0x238) shift BEFORE fresh copy;
     char+0x238 = current 24B (3 doubles), written by 0x140175e60
       (rcx=+0x238, rdx=ev+0x10) -- does NOT touch the ints;
     char+0x250 = ev+0x2c, char+0x254 = ev+0x30 (direct stores @0x1408635ae/b9);
     char+0x242c = edi (0, dispatcher-head xor @0x14085f755) @0x1408635bf;
     char+0x2428 = [game+0xce574] period snapshot @0x1408635cc.
   So [prev@+0x218] includes the PREVIOUS +0x250/+0x254 ints (32B shift
   copies +0x250..+0x257 relative), while current ints land separately.
   Finite gate 0x1401e7ce0 (24B, 3 lanes; E8=18) guards the whole wire-0xb
   apply @0x14086355a (fail -> shared tail @0x14085f970, skips shift+copy);
   sibling 0x1401e7d70 (16 lanes/4x4 matrix; E8=17) is NOT on this path
   (its callers are the 136B transform apply lane @0x1404de4d4 etc.).
   Type-0x0c receiver has NO finite gate (integers only, by construction). */

/* Worker F session219 (2026-12-10): host-side c2s mirror pair (dispatcher
   0x140855e20 JT @0x14085e75c type47/48; closes session218 next step).
   Peer resolved ONCE at head: rcx=r8=[rbp-0x80], edx=(u16)[ev+0x10-ish],
   call 0x14023f610 (ring1 lookup, E8=2) -> r12. rsi=event (pop via
   0x1408af670 @0x140855f7f). c2s type47 (set_authoritative_transform, wire
   0x2f, serializer 0x140232680 56B offset-order): guards [peer+0x118]==2,
   [peer+0x98]!=0, [peer+0x38]==0 (host-only); BOTH 24B lanes gated by
   0x1401e7ce0 @0x1408592f4/305 (fail -> epilogue 0x140856d2f, skip all);
   hit: 0x140175e60(peer, ev+0x10) + 0x140175e60(peer+0x18, ev+0x28) +
   [peer+0x30]=[ev+0x40] + [peer+0x34]=[ev+0x44] + [peer+0x58]=1 (byte).
   NO deref, NO prev-shift (contrast s2c wire-0xb). c2s type48
   (set_animation_state, wire 0x30, serializer 0x140232780 8B): NO guards,
   NO finite gate, DIRECT stores (u16)ev+0x12->peer+0x62,
   (u16)ev+0x10->peer+0x60, bytes ev+0x14->+0x64, ev+0x15->+0x65,
   ev+0x16->+0x66, ev+0x17->+0x67 -- SAME peer lanes the s2c producer
   reads (@0x14086c066). NO char+0x290 setters, NO refresh.
   Resolver 0x14017b3b0 = single load mov (%rcx),%rax; ret (E8=431):
   chains are free; host type47/48 have zero calls (head-resolved). */
typedef struct pw_f_c2s_auth_transform219 {
    uint8_t  _pad00[0x10];
    uint64_t block10[3];        /* +0x10 24B lane A (ce0-gated) */
    uint64_t block28[3];        /* +0x28 24B lane B (ce0-gated) */
    int32_t  f40;               /* +0x40 */
    int32_t  f44;               /* +0x44 */
} pw_f_c2s_auth_transform219;
typedef struct pw_f_c2s_anim_state219 {
    uint8_t  _pad00[0x10];
    uint16_t id10;              /* +0x10 */
    uint16_t f12;               /* +0x12 */
    uint8_t  b14;               /* +0x14 sete-normalized */
    uint8_t  b15;               /* +0x15 */
    uint8_t  b16;               /* +0x16 */
    uint8_t  b17;               /* +0x17 */
} pw_f_c2s_anim_state219;

/* Worker F session220 (2026-12-10): s2c wire-0x2f + wire-0x81 16-lane
   (d70-gated) receiver cases; closes session219 next step (remaining
   0x1401e7d70 callers @0x140863239/304 + @0x140864d98/e26).
   Dispatcher 0x14085f6a0 JT @0x1408682bc: idx46 wire 0x2f ->
   0x14086315f; idx128 wire 0x81 -> 0x1408649fe (pefile decode).
   Wire-0x2f (sync_vehicle_physics, stamp @0x140229f92 vt 0x140b94718
   slot0 0x14021ffa0): NOT a peer lookup -- rbx=0x1405f2e20 @0x140863166,
   id match vs [rbx+0x2438]/[[rbx+0x258]+0x468/+0x450]; two d70 gates
   @0x140863239 (lea[rbp+0x14f0]) + @0x140863304 (lea[rbp+0x12f0]);
   axis-byte select between 24B-stack leg (0x1404dd890 @0x140863371)
   and apply_transform136 leg (0x1404de4b0 @0x1408633a2, itself
   d70-gated session85). Zero 17b3b0/ce0/296910 in window (own census).
   Wire-0x81 (set_vehicle_body_motion_state, factory 0x1408f9240
   alloc 0x28 stamp 0x81 vt 0x140b02468 slot0 0x140224ad0): vehicle
   via 0x14054c8a0 @0x140864a08; LOOP1 validation count r14d must equal
   0x140141270 count @0x140864b27-2c else whole packet dropped
   (free @0x140864b38 -> 0x14085f970); LOOP2 type==1 copy24
   @0x140864bc4; LOOP3 type 0/1/2 blend/commit with d70 gate ONLY on
   type==2 @0x140864d98; LOOP4 type==2 double-gated
   copy24 @0x140864e1a + d70 @0x140864e26; 7 deref calls total
   (all single-load 0x14017b3b0). Serializer head: i32+0x10, i32+0x14,
   count word +0x20 vec. d70 body re-verified: 4x4 nested loop
   (row si @0x1401e7da0, col bx @0x1401e7db0, lane (row*4+col)*8),
   fpclass==1 fail @0x1401e7dc4 / setp NaN fail @0x1401e7dce,
   al=1 iff all 16 lanes pass @0x1401e7de7. */
typedef struct pw_f_s2c_sync_vehicle_physics220 {
    uint8_t  _pad00[0x10];
    int32_t  id10;              /* +0x10 vehicle id (matched vs rbx fields) */
} pw_f_s2c_sync_vehicle_physics220;
typedef struct pw_f_s2c_body_motion220 {
    uint8_t  _pad00[0x10];
    int32_t  id10;             /* +0x10 vehicle id -> 0x14054c8a0 */
    int32_t  f14;              /* +0x14 (edx to 0x1402de190 tails) */
    void*    vec18;            /* +0x18 event vec (0x140141270 count) */
    int32_t  count20;          /* +0x20 serializer count word */
} pw_f_s2c_body_motion220;
/* session221 (Worker F): s2c vehicle-state bootstrap wires 0x2d/0x2e/0x2f.
   Shared payload for all three wires (serializer 0x14021ffa0, slot0 of
   vt 0x140b79bc8 / 0x140b51318 / 0x140b94718 -- COL/TD decoded session221):
   i32 id at +0x10 (stream guard >=4 silently skips), then a length-headed
   byte-string blob at +0x18 (ptr at +0x18, len at +0x20; mixer 0x140188f40).
   Event object is 0x28 bytes (factory grid 0x140228c00 stamps 0x2d/0x2e/0x2f
   with vt + zeroed id/blob; producer 0x14022d3e0 does the same for 0x2d).
   Wire 0x2d (set_initial_vehicle_state) --> vehicle_load_request_state4_to5_finalize
   0x140549e00 (ring walk owner+0x320, [entry+4]==id, [entry+0x10]==4 -> build
   via 0x1404bf060, destroy [entry+0x18], publish, [entry+0x10]=5, per-body loop).
   Wire 0x2e (delta_update_vehicle_state) --> ..._state5_republish 0x14054a120
   (same walk, [entry+0x10]==5, republish into [entry+0x20], NO state change).
   Wire 0x2f (sync_vehicle_physics) --> tail 0x14054a300 (session220 F name
   vehicle_sync_physics_apply_blob concurs; J vehicle_load_request_state5_handler_b
   CONFLICTS.md:1016 -- no settlement) + gated axis applies (session220 finding 1).
   All three payloads are UNGATED at the dispatcher (zero ce0/d70/296910 in
   case windows, own census session221); decompress 0x14021cf70 trusts the
   blob header length (A P51). */
typedef struct pw_f_s2c_id_blob_event221 {
    void*    vt;                /* +0x00 vtable (0x140b79bc8 / 0x140b51318 / 0x140b94718) */
    int64_t  subtype;           /* +0x08 wire subtype (0x2d / 0x2e / 0x2f) */
    int32_t  id10;              /* +0x10 vehicle id (serializer guard >=4) */
    int32_t  _pad14;
    struct pw_f_blob_ptr_len* blob18; /* +0x18 {ptr,len} byte-string (mixer 0x140188f40) */
    int32_t  blob_len20;        /* +0x20 blob length */
    int32_t  _pad24;
} pw_f_s2c_id_blob_event221;
typedef struct pw_f_vehicle_ring_entry221 {
    int32_t  _pad00;
    int32_t  id04;              /* +0x04 != edx walk match */
    void*    obj08;             /* +0x08 vehicle object (0x1404c7990 rcx); ring {items,cap+8,head+0xc,count+0x10} */
    int64_t  state10;           /* +0x10 load-request state (4 -> 5 finalize; 5 republish/sync) */
    void*    task18;            /* +0x18 destroyed on finalize (vcall slot0 edx=1) */
    int64_t  blob20[0x10];      /* +0x20 {ptr,len..} republished blob slot (bytes only -- do not expand) */
} pw_f_vehicle_ring_entry221;
_Static_assert(sizeof(pw_f_s2c_id_blob_event221) == 0x28, "event size 0x28");
/* Worker F session222 (2026-12-10): host dispatcher vehicle-write producer legs
   (case 0x140857e5a) feeding wires 0x2d/0x2f, + the compress/decompress/delta
   blob trio behind them; closes session221 finding-3 next step (host legs
   0x14021d040 / 0x14021ce40 in dispatcher 0x140855e20 @0x140857f91/0x14085809b).
   JT @0x14085e75c idx40/type 0x29 -> 0x140857e5a (pefile decode this session).
   Vehicle via 0x1405571b0(edx=[ev+0x10]) @0x140857e64; [veh+0xe0]==0 -> exit.
   Serializer ctx via 0x14021d390 @0x140857eb5 (mode edx=2 @0x140857e91) +
   0x1401f6b90 @0x140857ec9; publish 0x1404c7990 @0x140857eff (dx: 0x140857e8e-9a).
   Leg A (wire 0x2d): lookup 0x14023e210(rcx=r12, edx=[veh+4]) @0x140857f0b
   (E8=1 sole; NO .pdata owner; div-scan ring {items+0x148,cap+0x150,head+0x154,
   count+0x158} stride 0x20 by [elem+0]); null -> skip to @0x140857fb1 (leg B
   still runs). Serialize new state 0x1401f6ed0 @0x140857f37; RLE builder
   0x14021d040(old=lea[rdi+8], new=&[rbp+0x2f0], out=&[rbp+0x7e8]) @0x140857f5b;
   cache assignment 0x14017b3c0 @0x140857f6b; [rdi+0x18]=1 @0x140857f70;
   maker 0x14022d3e0 @0x140857f91 (session221).
   Leg B (wire 0x2f): fresh serializer ctx + publish 0x1404c7990 @0x140858039;
   serialize 0x1401f6ed0 @0x140858059; compress 0x14021ce40 @0x140858079
   (in=&[rbp+0x808], out=&[rbp+0x7f8]); maker 0x14022d4a0 @0x14085809b.
   Zero 0x140296910 / 0x32( gate hits in case window (own grep) -- no admin/
   authority gate on either leg.
   Trio: compressor 0x14021ce40 (.pdata 0x14021ce40-0x14021cf6e, 302B; E8=13
   incl @0x140858079; bound = max(orig*0x6e/100+0x80, orig+orig/0x7c00*5+0x85)
   via mul 0x8421085 @0x14021ce73 + imul 0x6e @0x14021ce94; core 0x14017d880
   @0x14021cee0; header = u32 orig_len verbatim @0x14021cf24). Decompressor
   0x14021cf70 (.pdata 0x14021cf70-0x14021d031, 193B; E8=5): only gates are
   in-ptr null @0x14021cf98 / in-len<4 @0x14021cfa1 / header==out-len reuse;
   header dword @0x14021cfa3 trusted verbatim for aligned-alloc (NO null test
   on result @0x14021cfc9) then inflate core 0x14017dd50 @0x14021cfef -- A P51
   stands. RLE builder 0x14021d040 (.pdata 0x14021d040-0x14021d25a, 538B;
   E8=3: @0x140857f5b host leg A, @0x1405e312f vehicle_state_build_s2c_events,
   @0x14058ac37 type-0x47 wire): temp alloc 6*len+0x40 @0x14021d079, byte-
   compare loop (old=rdi, new=rsi) emitting flag1+u32count+literals for
   differing runs @0x14021d0e4-f1 and flag0+u32count for equal runs
   @0x14021d141-4e (TYPES note below corrects the old F gloss polarity).
   Serializer 0x1401f6ed0 (.pdata 0x1401f6ed0-0x1401f7043, 371B; E8=28): ctx
   mode [ctx+0x20]: 0 -> fresh extract @0x14093c3b0, 1 -> shallow copy from a
   mode-1 src blob, else no-op (mode 2 legs above no-op here: [ctx+0x20]==2
   hits jne @0x1401f6f34 / @0x1401f6fdd -- payload comes from [ctx+0x10] slice
   @0x1401f6f36-75 / @0x1401f6fe3-028). Guard asymmetry (finding 2): shared
   initial-request leg caches the delta BEFORE the initial maker; repeat leg
   recomputes delta unconditionally. */
typedef struct pw_f_delta_rle_run_wire222 {
    uint8_t  flag;            /* wire: 1=differing run (literals follow), 0=equal-skip (verified session222) */
    uint32_t count;           /* wire: byte count (packed, unaligned, no pad) */
    /* uint8_t literals[count]; present only when flag==1 */
} pw_f_delta_rle_run_wire222;
typedef struct pw_f_host_vehicle_state_write_ctx222 {
    uint8_t  _pad00[0x10];
    void*    blob10;          /* +0x10 mode-1 src slice (serializer 0x1401f6ed0 reads [ctx+0x10]) */
    void*    ptr18;           /* +0x18 fresh-mode src ptr (@0x1401f6f1c) */
    int32_t  mode20;          /* +0x20 serializer mode: 0=fresh, 1=shallow-copy, 2=no-op arm @0x1401f6f34/fdd */
} pw_f_host_vehicle_state_write_ctx222;
typedef struct pw_f_vehicle_state_cache_entry222 {
    int32_t  id00;            /* +0x00 ring1 key (0x14023e210 div-scan cmp [elem+0]) */
    int32_t  _pad04;
    struct pw_f_blob_ptr_len cache08; /* +0x08 {ptr,len} old-state cache (lea+8 = RLE old arg @0x140857f57) */
    uint8_t  primed18;        /* +0x18 ==1 after first delta cache assign (@0x140857f70; gated in @0x1405e310f) */
} pw_f_vehicle_state_cache_entry222;
_Static_assert(offsetof(pw_f_host_vehicle_state_write_ctx222, mode20) == 0x20, "ctx mode offset");
_Static_assert(offsetof(pw_f_vehicle_state_cache_entry222, cache08) == 0x08, "cache offset");
_Static_assert(offsetof(pw_f_vehicle_state_cache_entry222, primed18) == 0x18, "primed offset");

/* Worker F session223 (2026-12-10): type-0x47 wire = s2c update_tile_state,
   third 0x14021d040 RLE-delta producer (closes session222 next step).
   Producer: tile_world_broadcast_and_ensure_holders 0x140589730
   (.pdata 0x140589730-0x14058ae4e, E8=2 @0x140746e6e/@0x14086ae9b) wire-0x47
   leg @0x14058ab50-ac37: guards holder null / [holder+0]==1 / [holder+0x20]!=0
   @0x14058ab50-71; 1MB scratch alloc @0x14058ab86; serialize via
   0x140570380(rcx=[holder+0x20]+0x10) @0x14058abc8; copy-out @0x14058abef;
   RLE 0x14021d040(old=[holder+0x20]+0x268 cache, new=stack, out=stack) @0x14058ac37;
   alloc 0x28 stamp 0x47 @0x14058ac6d vt 0x140b74b88 @0x14058ac7b; grid
   [pack+4]->ev+0x10, [pack+8]->ev+0x14 @0x14058ac51-9b; blob assign
   0x14017b3c0 @0x14058aca5; ring push @0x14058acca; register {grid,blob}
   into entry+0x178 via 0x1408b9bb0 @0x14058ad20 (write side of s34 ring).
   Receiver: s2c JT idx70/wire 0x47 -> 0x14086166d -> wrapper
   0x1405894b0 (.pdata ..0x14058959a, E8=1) -> 0x14057abf0
   (.pdata ..0x14057afbf, E8=1): bounds+spatial 0x1408e2770 @0x14057acea,
   state==5 @0x14057acfb, subtype!=1 @0x14057ad04, build 0x140570ba0
   @0x14057ad8f, tiledef tail copy +0x288..+0x298 -> holder +0xbc..+0xd0,
   marker container +0x190 via 0x1408ba2b0, [holder+4]=1 @0x14057af4f,
   append entry+0x58 @0x14057af76. ZERO ce0/d70/296910 in producer window,
   receiver case window, publish body (own census this session).
   Serializer 0x140220480 (NO .pdata owner, E8=0 vtable-only, slot0 vt
   0x140b74b88 COL 0x140bd16a0 dw3 TD update_tile_state): 2xI32 (grid pair
   +0x10/+0x14, guards >=4) + blob tail-jmp 0x140188f40. Distinct from
   remove_tile slot0 0x14021fde0 (2xI32 only).
   Publish body 0x1404c7990 (.pdata 0x1404c7990-0x1404c811e, E8=9):
   "vehicle_state" node via 0x1401f6ce0; flag [ctx+0x10]&2 -> "transform"
   (identity consts 0x140bb5630/0x140bb60c0) at vehicle+0x190 via
   0x1408ffe60; flag &4 -> 7 island rings (f/t/e/m/c/p/r_island_%u) via
   per-ring helpers 0x1409128f0..0x1409136a0; tail ptr-ring {items,cap+8,
   head+0xc,count+0x10} naming "b_%u" via 0x1401f6ce0+0x1404b9c90.
   Floats (pefile): 8200.0 @0x140bb49c8, 0.001 @0x140bb4260, 0.5 @0x140bb4580,
   1000.0 @0x140bb4938, 8000.0 @0x140bb49b8, 40000.0 @0x140bb4a08 (f64);
   550.0 @0x140bb4cc0, 156000.0 @0x140bb4de0 (f32). */
typedef struct pw_f_s2c_update_tile_state_event223 {
    void*    vt;                /* +0x00 vt 0x140b74b88 */
    int64_t  subtype;           /* +0x08 wire 0x47 */
    int32_t  gx10;              /* +0x10 grid x ([pack+4] @0x14058ac55) */
    int32_t  gy14;              /* +0x14 grid y ([pack+8] @0x14058ac51) */
    struct pw_f_blob_ptr_len* blob18; /* +0x18 RLE delta blob (0x14021d040 out) */
    int32_t  blob_len20;        /* +0x20 blob length */
    int32_t  _pad24;
} pw_f_s2c_update_tile_state_event223;
typedef struct pw_f_tile_holder223 {
    int32_t  type00;            /* +0x00 ==1 gate @0x14058ab62 */
    int32_t  subtype04;         /* +0x04 !=1 gate recv @0x14057ad04; set =1 @0x14057af4f */
    int32_t  _pad08[6];
    void*    large20;           /* +0x20 tiledef holder (+0x10 stream src, +0x268 delta cache @0x14058ac26) */
} pw_f_tile_holder223;
_Static_assert(sizeof(pw_f_s2c_update_tile_state_event223) == 0x28, "event223 size 0x28");
_Static_assert(offsetof(pw_f_tile_holder223, large20) == 0x20, "holder large offset");

/* Worker F session224 (2026-12-10): wire 0x49 reveal_tile + wire 0x45 add_tile
   broadcast fan-out inside tile_world_broadcast_and_ensure_holders 0x140589730.
   Reveal maker 0x14022db40 (.pdata 0x14022db40-0x14022dbdf, 0x9f; E8=3
   @0x14058a158/@0x14058a3a8/@0x14058a8f3 owner 0x140589730, E9=0):
   alloc 0x18 via 0x14095ca68 @0x14022db5f, stamp movq $0x49,0x8(rax)
   @0x14022db6c, vt 0x140b10088 @0x14022db76-7d (COL 0x140bc9310 TD
   c_server_to_client_event_reveal_tile slot0 0x14021fde0 shared 2xI32),
   [ev+0x10]=edx @0x14022db84, [ev+0x14]=[rsp+0x3c] @0x14022db87-8b,
   ring push rcx {items,cap+8,head+0xc,count+0x10} grow 0x1408e2260
   @0x14022dbab + div insert @0x14022dbc5/cb. Factory twin stamp 0x49
   @0x1402298ea vt @0x1402298f2. Receiver s2c JT idx72/wire 0x49 ->
   0x140861524 -> 0x14058af60 (E8=2 @0x140861536/@0x140862793).
   Broadcast passes (3, owner 0x140589730): probe 0x1408e6090
   (rcx=owner+0x138, rdx=&pair, r9=&pair, [rsp+0x20]=0x80) hit (al!=0)
   skips fan-out (jne @0x14058a170/a3c0/903 exits); miss (al==0) ->
   insert-ish 0x1408b9c60 @0x14058a107/35b/8a6 then per-peer loop over
   owner+0x1c0 ring {items+0x1c0,cap+0x1c8,head+0x1cc,count+0x1d0}
   (divl @0x14058a138/388/8d0, rcx=[[elem]+0x108]+0x18 @0x14058a149)
   calling reveal maker per peer (NO [peer+0xa0] gate -- contrast
   add_tile leg). Then ensure 0x1405794a0 x3 @0x14058a1a3/a3e8/a92b
   (E adopts tile_entry_ensure_holder_subtype1_and_notify).
   Add-tile maker 0x14022e240 (.pdata ..0x14022e2f0; E8 chain via
   0x140579646): alloc 0x20, stamp 0x45 @0x14022e275, vt 0x140ba3640
   (COL 0x140bcbd80 TD add_tile slot0 0x140221180), payload grid pair
   @+0x10/+0x14 + byte @+0x18 = r8b (holder+0xcd zfill @0x140579633).
   Notify inside 0x1405794a0 @0x140579600-646: per-peer ring walk,
   gate [peer+0xa0]==0 @0x140579620 (skip nonzero @0x140579627),
   rcx=[peer+0x108]+0x18, rdx=grid packed (shl 0x20/or @0x14057963f-43).
   Reveal serializer 0x14021fde0 (NO .pdata owner, E8=0/E9=0 vtable-only,
   slot0 of 15 classes incl reveal_tile vt 0x140b10088 + remove_tile vt
   0x140b73f68 per A census SYMBOLS-A:755): 2xI32 @+0x10/+0x14 guards
   >=4 @0x14021fdec/0x14021fe18, rets @0x14021fe36/@0x14021fe4a.
   ZERO 0x140296910/0x1401e7ce0/0x1401e7d70 in broadcast+maker+receiver
   windows (own census). Consumer 0x14058af60 (.pdata ..0x14058b07d,
   E8=2): 0x8b9c60 @0x14058af9b, 16B 0xff local @0x14058afb6-cf, bounds
   2*g+0xff vs [host+0x68]-3/[host+0x6c]-3 js/jge bail @0x14058affc-b04b,
   else 0x1402103f0 @0x14058b03d with {3,3} stack args. */
typedef struct pw_f_s2c_reveal_tile_event224 {
    void*    vt;                /* +0x00 vt 0x140b10088 */
    int64_t  subtype;           /* +0x08 wire 0x49 */
    int32_t  gx10;              /* +0x10 grid x ([rsp pair] @0x14022db84) */
    int32_t  gy14;              /* +0x14 grid y ([rsp+0x3c] @0x14022db8b) */
} pw_f_s2c_reveal_tile_event224;
typedef struct pw_f_s2c_add_tile_event224 {
    void*    vt;                /* +0x00 vt 0x140ba3640 */
    int64_t  subtype;           /* +0x08 wire 0x45 */
    int32_t  gx10;              /* +0x10 grid packed lo (@0x14022e291) */
    int32_t  gy14;              /* +0x14 grid packed hi (@0x14022e295) */
    uint8_t  stamp18;           /* +0x18 holder+0xcd byte (@0x14022e29d) */
    uint8_t  _pad19[7];
} pw_f_s2c_add_tile_event224;
_Static_assert(sizeof(pw_f_s2c_reveal_tile_event224) == 0x18, "reveal224 size 0x18");
_Static_assert(sizeof(pw_f_s2c_add_tile_event224) == 0x20, "add224 size 0x20");

/* Worker F session225 (2026-12-10): closes session224 next steps -- the two
   un-walked imm-0x49 sites are NOT reveal_tile producers, and wire 0x48 is
   s2c initialise_map_data (0x40 event). Imm census movq $0x49,0x8(rax)
   (48 c7 40 08 49 00 00 00) = 4 hits: @0x1402298ea s2c factory reveal_tile
   twin (session224), @0x14022db6c reveal maker (session224), @0x140235bdb
   inside NEEDLE c2s batch 0x140234dd0 (JT @0x140236d08 idx72/type 0x49 ->
   @0x140235bc7), @0x14079d2b8 inside producer 0x14079c4a0. The latter TWO
   stamp vt 0x140ba6150 = c_client_to_server_request_set_wind_direction
   (COL 0x140bdf058, TD .?AUc_client_to_server_request_set_wind_direction@@
   @0x140cc9ba0, slot0 0x14021de90 shared single-i32; pefile COL/TD decode):
   factory case @0x140235bc7 alloc 0x18, [rbp+0x98]=obj, stamp 0x49, [ev+0x10]
   =r14d, slot0 call; producer leg @0x14079d2a9-0x14079d2dd alloc 0x18,
   [rsp+0x28]=obj, stamp 0x49, [ev+0x10]=r12d then overwritten
   movss xmm6,[ev+0x10] @0x14079d2ce (wind heading 2pi*f - pi), enqueue
   0x140236ed0(lea[r15+0x340]). So c2s type 0x49 and s2c wire 0x49 are
   DIFFERENT messages sharing a number by construction (separate direction
   tables) -- do not cite either 0x49 site as a reveal producer.
   Producer owner 0x14079c4a0 (.pdata 0x14079c4a0-0x14079d2e7, E8=1 sole
   @0x1407af1eb inside 0x1407aec00): head stores [rcx+0x309] from
   [r8+0x1f0]->+0xa2/a3 @0x14079c519-536, [rcx+0x308]=(u8)[[r8+0x1f0]+0xa2],
   gate [ [rcx+0x100]+0x70 ] @0x14079c557-565 -> r15b; transform lanes from
   stack arg r9: [r9+0x24] + pi @0x14079c594-59a / 2pi @0x14079c5a3,
   movzbl [r9+0x28] -> r12d @0x14079c5ac; vcall slot 0x128 x3 @0x14079c5d0/
   c5f4/c60b gated on (r15b && flag68). Wind leg conditional: call
   0x14024ea40 (E8=84) x2 @0x14079d25e/285, |[rsi+0x350]-[xmm0]| vs xmm11
   @0x14079d26b-277 ja skip @0x14079d282; dil gate @0x14079d279-27c
   je 0x14079d0e7-skip; else [rsi+0x350]=xmm6 @0x14079d28d, xmm6 =
   2*xmm6*pi - pi @0x14079d295-a1 (pi @0x140bb4830 = db0f4940, 2pi
   @0x140bb49d8 = 6.2831854820251465f). ZERO 296910/ce0-in-owner (own grep).
   Wire 0x48: s2c JT @0x1408682bc idx71 -> 0x140861900 (dispatcher
   0x14085f6a0). Factory stamp movq $0x48 @0x140229bfe vt 0x140ba0aa8
   (COL 0x140beea88 TD initialise_map_data slot0 0x140220b60 .pdata
   0x140220b60-0x140220c65), alloc 0x40 zeroed @0x140229c10-24; host stamp
   same pair @0x140853860/868 inside set_loaded 0x140852eb0. Receiver case
   @0x140861900: alloc 0x18 via 0x140694130 @0x140861914 (E8=2 incl
   wire-0x4b twin @0x1408627ca), 0x1408afb10 (E8=2) @0x140861921,
   0x1408f2970(ecx=2) @0x140861931 -> [rbp+0x5c], ring scan host+0x18010
   via 0x1408b9060/0x1408af900 x2 @0x140861945-95f, host+0x18028 via
   0x14089dbf0 @0x140861964, 0x14058b080 @0x140861982 (E8=1 sole), loop over
   stream at [rbp+0] = ev+0x10 (lea @0x14086198d, 16x 0x1408d4460 E8=32)
   with 0x14019dd90 (E8=242) count tests; per-elem cvt/mulss @0x1408619da-ee
   via 0x1401778a0/0x140177920. Second wire-0x48 flush leg @0x140862770-7a4
   re-calls reveal consumer 0x14058af60 per stream elem (0x1408b0b80 E8=71
   fetch of dword [rax]/[rax+4]). Wire-0x48 case window has ZERO
   ce0/d70/296910/17b3b0 (own census this session).
   Wire neighbours (pefile JT): idx68/0x45 -> 0x140862f72 (lea host+0x18538,
   movzbl [ev+0x18]->r9d, [ev+0x14]->r8d, [ev+0x10]->edx ->
   0x140589680 .pdata ..0x1405896d2 E8=1 sole @0x140862f85: grid-select tail
   jmp 0x14057b280 @0x1405896cd, 156000.0 @0x140bb4de0); idx74/0x4b ->
   0x1408627b6 (alloc 0x18 twin of wire-0x48 head). c2s type 0x48 is a
   DIFFERENT message (sync_creative_menu_settings vt 0x140b52280 slot0
   0x140232bb0, maker 0x140237370 stamp @0x1402373a4): do not merge. */
typedef struct pw_f_c2s_set_wind_direction_event225 {
    void*   vt;                 /* +0x00 vt 0x140ba6150 */
    int64_t subtype;            /* +0x08 c2s type 0x49 */
    int32_t heading10;          /* +0x10 r14d factory / f32 heading producer @0x14079d2ca-ce */
    uint8_t _pad14[4];
} pw_f_c2s_set_wind_direction_event225;
typedef struct pw_f_s2c_initialise_map_data_event225 {
    void*    vt;                /* +0x00 vt 0x140ba0aa8 */
    int64_t  subtype;           /* +0x08 s2c wire 0x48 */
    uint8_t  payload10[0x30];   /* +0x10 zeroed in factory @0x140229c10-24; host pair @0x140853872-897 */
} pw_f_s2c_initialise_map_data_event225;
_Static_assert(sizeof(pw_f_c2s_set_wind_direction_event225) == 0x18, "wind225 size 0x18");
_Static_assert(sizeof(pw_f_s2c_initialise_map_data_event225) == 0x40, "initmap225 size 0x40");
_Static_assert(offsetof(pw_f_s2c_initialise_map_data_event225, payload10) == 0x10, "initmap225 payload offset");
/* session226: s2c wire 0x4b set_map_label + initialise_map_data item codec
   + tile activator tail. Addresses are VA (image base 0x140000000).
   Offsets verified in PROGRESS-F session226 findings 1-3. */
typedef struct pw_f_s2c_set_map_label_event226 {
    void*    vt;                 /* +0x00 vt 0x140b8aa90, COL 0x140be0e30 */
    int64_t  subtype;            /* +0x08 s2c wire 0x4b */
    uint8_t  payload10[0x18];    /* +0x10 ring header at +0x10 {items+0,cap+8,head+0xc,count+0x10};
                                    factory zeroed @0x140229c53-5b, alloc 0x28 */
} pw_f_s2c_set_map_label_event226;
typedef struct pw_f_map_label_item226 { /* 0x38 stride, wire-0x4b item (receiver + serializer agree) */
    double   block0[3];          /* +0x00 24B block (movups+movsd receiver @0x1408627ff-816; serializer guard >=0x18 @0x140220c7a) */
    uint8_t  ring18[0x10];       /* +0x18 ring/string block via 0x1401889c0 @0x140220cbb-c2 (lea item+0x18) */
    int32_t  size_flags28;       /* +0x28 count/type word (receiver: 1..0x15 gate @0x14086284b-64; serializer @0x140220ceb) */
    int32_t  payload2c;          /* +0x2c (receiver -> [obj+0x50] gated / [obj+0x98] unconditional; serializer @0x140220d1e) */
    int32_t  payload30;          /* +0x30 (receiver -> [obj+0x54]; serializer @0x140220d51) */
    uint8_t  tail34[0x38 - 0x34]; /* +0x34..+0x37 */
} pw_f_map_label_item226;
typedef struct pw_f_init_map_item_090_226 { /* 0x90 stride, wire-0x48 item codec 0x1402208e0 */
    uint8_t  _pad00[0x10];
    int64_t  qword10;            /* +0x10 guard >=8 @0x140220909 */
    int32_t  dword18;            /* +0x18 guard >=4 @0x14022093d */
    int32_t  dword1c;            /* +0x1c guard >=4 @0x14022096d */
    int32_t  dword20;            /* +0x20 guard >=4 @0x140220997 */
    uint8_t  _pad24[4];
    uint8_t  subblob28[0x18];    /* +0x28 sub-blob A via 0x1408f84e0 @0x1402209c6 (u16 count + 0x30-stride triples) */
    uint8_t  subblob40[0x18];    /* +0x40 sub-blob B via 0x1408f84e0 @0x1402209d2 */
    uint8_t  ring58[0x18];       /* +0x58 ring {items+0,cap+8,head+0xc,count+0x10->+0x68} write walk @0x140220aec-b33; count u16 @item+0x68 */
    uint8_t  tail70[0x18];       /* +0x70 trailing block -> jmp 0x1408f86c0 @0x140220b50 */
    uint8_t  bool88;             /* +0x88 sete-normalized bool (cmp $1 @0x1402209d7, store @0x140220a28) */
    uint8_t  _pad89[3];
    int32_t  dword8c;            /* +0x8c guard >=4 @0x140220a39 */
} pw_f_init_map_item_090_226;
_Static_assert(sizeof(pw_f_s2c_set_map_label_event226) == 0x28, "setmaplabel226 size 0x28");
_Static_assert(sizeof(pw_f_map_label_item226) == 0x38, "maplabel item 0x38");
_Static_assert(sizeof(pw_f_init_map_item_090_226) == 0x90, "initmap item 0x90");
_Static_assert(offsetof(pw_f_map_label_item226, size_flags28) == 0x28, "maplabel type offset");
_Static_assert(offsetof(pw_f_init_map_item_090_226, qword10) == 0x10, "initmap qword offset");
_Static_assert(offsetof(pw_f_init_map_item_090_226, bool88) == 0x88, "initmap bool offset");
/* Worker F session228 (2026-12-10): head-cluster join/leave/spawn events
   + ctor-only/delegate add events. Addresses are VA (image base
   0x140000000). Offsets verified in PROGRESS-F session228 findings 1-3.
   Wire numbers are the compacted s2c subtype (JT @0x1408682bc idx=wire-1),
   NOT registry seq -- do not cite seq for wire. */
typedef struct pw_f_s2c_chat_message_event228 {
    void*    vt;                 /* +0x00 vt 0x140b4d678, COL 0x140be9878 */
    int64_t  subtype;            /* +0x08 s2c wire 0x01 */
    uint8_t  str10[0x10];        /* +0x10 str16 A via 0x1401889c0 @0x14021dc47 */
    uint8_t  str20[0x10];        /* +0x20 str16 B tail-jmp @0x14021dc5d */
} pw_f_s2c_chat_message_event228;
typedef struct pw_f_s2c_player_connected_event228 {
    void*    vt;                 /* +0x00 vt 0x140b6b6b8, COL 0x140bf4af0 */
    int64_t  subtype;            /* +0x08 s2c wire 0x03 */
    uint16_t peer_id10;          /* +0x10 guard >=2 @0x14021e51a */
    uint8_t  _pad12[6];
    uint8_t  str18[0x10];        /* +0x18 str16 via 0x1401889c0 @0x14021e554 */
    uint8_t  flag28;             /* +0x28 bool sete @0x14021e5ab */
    uint8_t  flag29;             /* +0x29 bool sete @0x14021e5fe */
    uint8_t  flag2a;             /* +0x2a bool sete @0x14021e64c */
    uint8_t  _pad2b[5];
} pw_f_s2c_player_connected_event228;
typedef struct pw_f_s2c_player_disconnected_event228 {
    void*    vt;                 /* +0x00 vt 0x140b623b8, COL 0x140bf33a0 */
    int64_t  subtype;            /* +0x08 s2c wire 0x04 */
    uint16_t peer_id10;          /* +0x10 guard >=2 @0x14021e660 */
    uint8_t  _pad12[6];
} pw_f_s2c_player_disconnected_event228;
typedef struct pw_f_s2c_spawn_player_event228 {
    void*    vt;                 /* +0x00 vt 0x140b75fe0, COL 0x140bd3f78 */
    int64_t  subtype;            /* +0x08 s2c wire 0x06 */
    uint16_t peer_id10;          /* +0x10 guard >=2 @0x14021e6b1 */
    uint8_t  _pad12[2];
    int32_t  field14;            /* +0x14 guard >=4 @0x14021e6e1 */
    uint8_t  blob18[0x10];       /* +0x18 blob via 0x140188f40 tail @0x14021e712 */
} pw_f_s2c_spawn_player_event228;
typedef struct pw_f_s2c_add_vehicle_event228 {
    void*    vt;                 /* +0x00 vt 0x140b62d30, COL 0x140be1700 */
    int64_t  subtype;            /* +0x08 s2c wire 0x2b (ctor 0x14021f920) */
    uint8_t  payload10[0xd0];    /* +0x10 ctor-zeroed (alloc 0xe0) + 1.0 doubles @+0x10/38/60/88 */
} pw_f_s2c_add_vehicle_event228;
typedef struct pw_f_s2c_add_map_vehicle_event228 {
    void*    vt;                 /* +0x00 vt 0x140b02968, COL 0x140bca150 */
    int64_t  subtype;            /* +0x08 s2c wire 0x37 (ctor 0x140224270) */
    uint8_t  payload10[0x58];    /* +0x10 ctor-zeroed (alloc 0x68) + 1.0f @+0x3c */
} pw_f_s2c_add_map_vehicle_event228;
typedef struct pw_f_s2c_add_map_object_event228 {
    void*    vt;                 /* +0x00 vt 0x140b56328, COL 0x140bd1af0 */
    int64_t  subtype;            /* +0x08 s2c wire 0x3a (ctor 0x140224450) */
    uint8_t  payload10[0x70];    /* +0x10 ctor-zeroed (alloc 0x80); -1 @+0x48, 1.0f qword @+0x78 */
} pw_f_s2c_add_map_object_event228;
_Static_assert(sizeof(pw_f_s2c_chat_message_event228) == 0x30, "chat228 size 0x30");
_Static_assert(sizeof(pw_f_s2c_player_connected_event228) == 0x30, "connected228 size 0x30");
_Static_assert(sizeof(pw_f_s2c_player_disconnected_event228) == 0x18, "disc228 size 0x18");
_Static_assert(sizeof(pw_f_s2c_spawn_player_event228) == 0x28, "spawn228 size 0x28");
_Static_assert(sizeof(pw_f_s2c_add_vehicle_event228) == 0xe0, "addveh228 size 0xe0");
_Static_assert(sizeof(pw_f_s2c_add_map_vehicle_event228) == 0x68, "addmapveh228 size 0x68");
_Static_assert(sizeof(pw_f_s2c_add_map_object_event228) == 0x80, "addmapobj228 size 0x80");
_Static_assert(offsetof(pw_f_s2c_player_connected_event228, peer_id10) == 0x10, "conn228 id offset");
_Static_assert(offsetof(pw_f_s2c_player_connected_event228, flag28) == 0x28, "conn228 flag offset");
_Static_assert(offsetof(pw_f_s2c_spawn_player_event228, field14) == 0x14, "spawn228 f14 offset");

/* session229 (2026-12-10): spawn_player_apply tail + add_vehicle receiver
   callees. spawn tail .pdata frags 0x1405f2640-26b9 / 26b9-26be /
   26be-26c3 / 26c3-2778 / 2778-28fb / 28fb-2935 / 2935-294b (pefile);
   vehicle load entry 0x1405499b0 (.pdata ..0x140549c2c) shape already in
   session181 block (pw_f_load_entry181 state@+0x10, id@+0x4) -- extended
   here with the full field map walked this session. Tile link
   0x14058c2e0 (.pdata 0x14058c2e0-0x14058c2fe head frag; body continues
   0x14058c2fe-34c / 34c-39d) -- see session229 finding 3. */
struct pw_f_load_entry229 {
    uint8_t  _pad00[0x04];
    int32_t  id;             /* +0x04: = r8d (ev+0xcc wire id) @0x140549a78 */
    void*    inner_obj;      /* +0x08: 0x408 obj, ctor 0x1404be240 @0x140549abf */
    int32_t  state;          /* +0x10: 1 = ready (only state-1 writer) @0x140549bbd */
    uint8_t  _pad14[0x0c];
    uint32_t type_a2;        /* +0x40: = edx (ev+0xc8) @0x140549bab */
    uint16_t word44;         /* +0x44: init 1 (movw $1) then = stack byte a8 @0x140549b57 */
    uint8_t  byte45;         /* +0x45: = stack byte b0 */
    uint8_t  byte46;         /* +0x46: init 0 */
    uint8_t  byte47;         /* +0x47: = stack byte c0 @0x140549b9d */
    uint8_t  byte48;         /* +0x48: = stack byte c8 @0x140549ba8 */
    uint8_t  byte49;         /* +0x49: init 1 */
    uint8_t  _pad4a[0x0e];
    /* str16 at +0x58 {ptr+0, len+8(cap wr), lenword+0xc} and +0x68 same;
       +0x60/+0x70 mirror len dwords */
    uint8_t  _pad5c[0x30];
    /* qword triple from stack88 ptr @+0x78/+0x80/+0x88 verbatim */
};
struct pw_f_add_vehicle_ev229 {
    uint8_t  _pad00[0x08];
    uint32_t wire_type;      /* +0x08: 0x2b (ctor stamp) */
    int32_t  type_a2;        /* +0xc8: -> edx -> entry+0x40 */
    int32_t  vehicle_id;     /* +0xcc: -> r8d -> entry+0x04, inner+0x178 */
    uint8_t  bytes_d0_d9[10];/* +0xd0..0xd9: stack args (d0 dword, d4..d9 bytes) */
    uint8_t  _pad_da[6];     /* +0xda..0xdf (alloc 0xe0) */
};
/* Worker F session230 (2026-12-10): wire-0x07 set_input event (s2c),
   inner 0x408 ctor fields, char-link 0x53a0a0 switch skeleton.
   Addresses are VA (image base 0x140000000). Offsets verified in
   PROGRESS-F session230 findings 1-3. Wire numbers are compacted
   s2c subtype (JT @0x1408682bc idx=wire-1), NOT registry seq. */
typedef struct pw_f_s2c_set_input_event230 {
    void*    vt;                 /* +0x00 vt 0x140b07dc0, COL 0x140bd4048 */
    int64_t  subtype;            /* +0x08 s2c wire 0x07 */
    uint16_t peer_id10;          /* +0x10 guard >=2 @0x14021e720 */
    uint8_t  _pad12[6];
    uint8_t  input_block18[0x38]; /* +0x18 block via tail 0x14021b0d0: 6 qwords +0x18..+0x3f then bool +0x40 */
    uint8_t  pad50[0x30];        /* +0x50 block (receiver reads ev+0x50 via 0x1401751b0) */
} pw_f_s2c_set_input_event230;
typedef struct pw_f_load_obj408_230 {
    uint8_t  _pad00[0x68];       /* zero run (session183 verified) */
    uint8_t  rings68[0x70];      /* +0x68 four ring headers (+0x68/+0x80/+0x98/+0xb0) */
    uint8_t  _padd8[0x08];
    uint8_t  rings_e0[0x50];     /* +0xe0 pair + +0x110 pair + head dword +0x15c=0 */
    uint8_t  _pad130[0x30];
    uint8_t  ring160[0x18];      /* +0x160 ring header */
    int32_t  dword178;           /* +0x178 = vehicle id (set by 0x1405499b0 after ctor) */
    uint8_t  _pad17c[0x14];      /* +0x17c/+0x184 zero qwords */
    double   mat190[16];         /* +0x190 4x4 copy from src[+0x190..] (ctor loop) */
    uint8_t  _pad210[0x88];      /* +0x210/+0x238/+0x260/+0x288 = 1.0, zeros between */
    uint8_t  _pad298[6];         /* +0x298 dword=0, +0x29c word=0 */
    uint8_t  byte29e;            /* +0x29e r9b (0 after mat loop) */
    uint8_t  _pad29f;            /* +0x29f */
    int32_t  dword2a0;           /* +0x2a0 = 3 @0x1404be44d */
    uint8_t  _pad2a4[0x24];      /* +0x2a4 byte=0, +0x2a8 dword=0, +0x2b0/+0x2b8 qwords, +0x2c0 dword=0 */
    uint8_t  str2c8[0x10];       /* +0x2c8 str16-ish, memmove from 0x140ae18ee */
    uint8_t  _pad2d8[0x24];
    int32_t  dword2fc;           /* +0x2fc = 2 @0x1404be4d6 (overwritten by 0x1405499b0 from owner+8) */
    uint8_t  str300[0x10];       /* +0x300 "Error" (len 5) */
    uint8_t  _pad310[0xf8];      /* +0x310 byte=0, +0x318..+0x400 zero triples */
} pw_f_load_obj408_230;
_Static_assert(sizeof(pw_f_s2c_set_input_event230) == 0x80, "setinput230 size 0x80");
_Static_assert(offsetof(pw_f_s2c_set_input_event230, peer_id10) == 0x10, "setinput230 id offset");
_Static_assert(offsetof(pw_f_s2c_set_input_event230, input_block18) == 0x18, "setinput230 blk offset");
_Static_assert(sizeof(pw_f_load_obj408_230) == 0x408, "obj408 size 0x408");
_Static_assert(offsetof(pw_f_load_obj408_230, mat190) == 0x190, "obj408 mat offset");
_Static_assert(offsetof(pw_f_load_obj408_230, dword2fc) == 0x2fc, "obj408 2fc offset");
/* Worker F session231 (2026-12-10): set_input tail block + wire-0x08 event.
   Addresses VA. Wire numbers are compacted s2c subtype (JT @0x1408682bc
   idx=wire-1), NOT registry seq. */
typedef struct pw_f_s2c_set_input_block231 {
    uint64_t qword00;          /* +0x00 guard >=8 @0x14021b0ea */
    uint64_t qword08;          /* +0x08 guard >=8 @0x14021b125 */
    int32_t  dword10;          /* +0x10 guard >=4 @0x14021b22d (obj+0x28 abs) */
    int32_t  dword14;          /* +0x14 @0x14021b25f (obj+0x2c abs) */
    int32_t  dword18;          /* +0x18 @0x14021b291 (obj+0x30 abs) */
    int32_t  dword1c;          /* +0x1c @0x14021b2c3 (obj+0x34 abs) */
    int32_t  dword20;          /* +0x20 @0x14021b2f5 (obj+0x38 abs) */
    int32_t  dword24;          /* +0x24 @0x14021b327 (obj+0x3c abs) */
    int32_t  dword28;          /* +0x28 @0x14021b359 (obj+0x40 abs) */
    int32_t  dword2c;          /* +0x2c @0x14021b38b (obj+0x44 abs) */
    uint64_t qword30;          /* +0x30 guard >=8 @0x14021b15f */
    uint64_t qword38;          /* +0x38 guard >=8 @0x14021b199 */
    uint8_t  bool40;           /* +0x40 sete-normalized @0x14021b1c0-213 */
} pw_f_s2c_set_input_block231;
typedef struct pw_f_s2c_set_camera_position231 {
    void*    vt;               /* +0x00 vt 0x140b05c30 COL 0x140bc92a8 */
    int64_t  subtype;          /* +0x08 wire 0x08 (JT idx7 -> loop-tail, NO receiver body) */
    uint64_t block08;          /* +0x10 12B: 8B +0x10 / dword +0x18, guard >=0xc @0x140221265 */
    uint32_t dword18;          /* +0x18 */
    uint8_t  block1c[0x10];    /* +0x1c 16B movups, guard >=0x10 @0x1402212ab */
} pw_f_s2c_set_camera_position231;
_Static_assert(sizeof(pw_f_s2c_set_input_block231) == 0x48, "inputblk231 size 0x48");
_Static_assert(offsetof(pw_f_s2c_set_input_block231, bool40) == 0x40, "inputblk231 bool offset");
_Static_assert(offsetof(pw_f_s2c_set_camera_position231, block1c) == 0x1c, "campos231 blk offset");
/* session233: wire-0x09 latch + 0x01-leg body fields (evidence-backed offsets only) */
struct pw_f_session_state233 {
    uint8_t  _pad0[0x4f8];    /* +0x000 */
    int32_t  ready_latch;     /* +0x4f8 0->1 one-shot @0x1407ba110; init 0 @0x14084bc67; cmp==3 @0x14084e719 */
};
struct pw_f_char_body01_233 {
    uint16_t peer_id;         /* +0x23a8 set_input/spawn lane (session230/229) */
    uint8_t  _p2448;          /* +0x2448 stack byte @0x140534d75 (semantic unclaimed) */
    /* tail lanes written @0x140534ff6-0x1405350b6: +0x23f8/+0x23fc floatpair,
       +0x2400/+0x2404 copy, +0x78c/+0x790 copy, +0x868/+0x86c/+0x870 triple,
       +0x874=1, +0x218../+0x238.. 24B pose copies -- offsets only, no struct claim */
};
_Static_assert(offsetof(struct pw_f_session_state233, ready_latch) == 0x4f8, "latch233 offset");

/* session234: [session+0x4f8] + character-body fields (offsets from static bodies only) */
struct pwf_session_state {
  uint8_t _pad0[0x4f8];
  /* +0x4f8 */ int32_t state; /* init 0 @0x14084bc67; latch 0->1 via 0x1407ba110 (wire-0x09); reader ==3 gate @0x14084e719. NO 1->2->3 writer in .pdata census this session (finding 1). */
};
struct pwf_character_body {
  /* +0x478,+0x480,+0x488 */ void* phys_shapes[3]; /* df480 shape slots -- offsets relative to body base, listed for reference; struct is sparse */
  /* +0x5a8 */ uint16_t body_flag_word; /* ctor 0x100 @0x1404d3514; df480 flag tail writes 1 @0x1404dfe0a */
};

/* ---- session235 (Worker F): [session+0x4f8] state machine + df480 thin callees ---- */
struct pw_f_session235_spawn_state {
    unsigned char _pad0[0x4e0];
    void* peer_4e0;          /* +0x4e0: [rsi+0x4e0] @0x1407b9f2e, +0x38 arg to 0x140767980 */
    unsigned char _pad4e8[0x4f4 - 0x4e8];
    int32_t countdown_4f4;   /* +0x4f4: dec @0x1407b9f71-7d (state-1 arm); =0x1e @0x1407b9c88 (slot3) */
    int32_t state_4f8;       /* +0x4f8: 0 init @0x14084bc67 -> 1 latch 0x1407ba119 -> 2 @0x1407ba0db / 3 @0x1407b9f62; ==3 read @0x14084e719 */
};
_Static_assert(sizeof(struct pw_f_session235_spawn_state) == 0x500, "235 spawn layout (1280, tail-padded to 8)");
_Static_assert(offsetof(struct pw_f_session235_spawn_state, state_4f8) == 0x4f8, "235 state off");
struct pw_f_session235_body_teardown {
    unsigned char _pad0[0x478];
    void* shape478;          /* +0x478/+0x480/+0x488 shapes, +0x490/+0x498/+0x4a0 joints (df480 s234) */
    void* shape480;
    void* shape488;
    void* joint490;
    void* joint498;
    void* joint4a0;
    void* slots4a8[32];      /* +0x4a8: 32 ptr slots released by dfed0 @0x1404e0046-6d */
};
_Static_assert(offsetof(struct pw_f_session235_body_teardown, slots4a8) == 0x4a8, "235 slots off");
/* session236 block (Worker F): c_game_state_spawning identity closed (vt stamp in session ctor,
   0x14084bc31) + e0660 elided ring header + 0x1401a0410 node ctor null-tolerance.

   c_game_state_spawning (TD .?AUc_game_state_spawning@@, vt 0x140bb1e48, COL 0x140be98b8):
   allocated 0x500 in session ctor owner 0x14084b0d0 @0x14084bbfb-0x14084bc00;
   fields stamped @0x14084bc0d-67: +0x0 vt (overwritten 0x140b6ed18->0x140bb1e48),
   +0x8 = game+0xce5a0, +0x10 = game+8, +0x18 = game+0x120c0, +0x20 subctor 0x1406a63d0,
   +0x4e0 = old [game+0xce190], +0x4e8/+0x4f0/+0x4f8 = 0 (rbx xor-zeroed @0x14084bc57);
   linked at [game+0xce198] @0x14084bc6d. Sizeof 0x500 matches session235 tail-pad assert.
   The slot6 vcall is vt+0x30; E8/E9=0, no qword refs (0), sole RIP-lea = the ctor stamp.
   Slot6 dispatch cadence / virtual dispatch site NOT traced (101 generic [reg+0x30] sites). */

struct pw_f_session236_spawn_state {
    void* vt;                /* +0x0: 0x140bb1e48 (stamped last @0x14084bc31-38) */
    void* field08;           /* +0x8: lea game+0xce5a0 @0x14084bc1e-25 */
    void* field10;           /* +0x10: lea game+8 @0x14084bc29-2d */
    void* scene_18;          /* +0x18: lea game+0x120c0 @0x14084bc3b-42 (slot6 ring scene) */
    unsigned char _pad20[0x4e0 - 0x20];
    void* peer_4e0;          /* +0x4e0: old [game+0xce190] @0x14084bc0d/50 */
    unsigned char _pad4e8[0x4f4 - 0x4e8];
    int32_t countdown_4f4;   /* +0x4f4: slot3 seed 0x1e @0x1407b9c88; state-1 dec @0x1407b9f71 */
    int32_t state_4f8;       /* +0x4f8: 0 init @0x14084bc67 -> 1 latch -> 2 @0x1407ba0db -> 3 @0x1407b9f62 */
};
_Static_assert(sizeof(struct pw_f_session236_spawn_state) == 0x500, "236 spawn layout");
_Static_assert(offsetof(struct pw_f_session236_spawn_state, scene_18) == 0x18, "236 scene off");
_Static_assert(offsetof(struct pw_f_session236_spawn_state, state_4f8) == 0x4f8, "236 state off");

/* character body elided ring (body+0x20e8): items@+0x20e8 cap@+0x20f0 head@+0x20f4 count@+0x20f8.
   e0660 ring A loop @0x1404e06a0-d7 stride 0x48 elem+0x18 (0x1401a6600); ring B loop
   @0x1404e06e0-710 stride 0x48 elem+0x10 (0x1401a54e0). Both reload count each iter.
   Teardown clears items/cap/head @0x1404e0712-33, word+0x5a8=0x100 @0x1404e0747,
   then [body+0x478]/[+0x480] resets + tail-jmp 0x1404e1a80 @0x1404e07bb. */
struct pw_f_session236_body_elided_ring {
    unsigned char _pad0[0x20e8];
    void* items_20e8;        /* +0x20e8 ring items base */
    int32_t cap_20f0;        /* +0x20f0 capacity (divisor) */
    int32_t head_20f4;       /* +0x20f4 head index */
    int32_t count_20f8;      /* +0x20f8 live count (reloaded per iter @0x1404e06cd) */
};
_Static_assert(offsetof(struct pw_f_session236_body_elided_ring, items_20e8) == 0x20e8, "236 ring items off");
_Static_assert(offsetof(struct pw_f_session236_body_elided_ring, count_20f8) == 0x20f8, "236 ring count off");

/* 0x1401a0410 physics node ctor (node_rcx, shape_rdx_rbp, r8_r15, r9_r14): shape is NEVER
   null-checked in the ctor body. node+8 = fresh 0x170 obj (vt 0x140b16170 @0x1401a04a4),
   node+0x10/0x14 = *r15/*r14 dwords @0x1401a0578-81. The emitted code NEVER derefs the
   shape pointer itself: it stores shape to [obj+0x150] @0x1401a0549, then loads vt from
   the FRESH obj ([rsi] @0x1401a0550) and calls vt+8(rsi fresh, rdx=shape) @0x1401a0553-59.
   The ctor's own pool-null path substitutes rsi=0 @0x1401a04fe, which WOULD fault at that
   vt load -- but e0090's pool-null nulls only the SHAPE (rbp), not the ctor's internal
   fresh alloc, so rbp=0 stores 0 to [obj+0x150] and passes rdx=0 to fresh-obj slot1. */
struct pw_f_session236_phys_node {
    void* vt;                /* +0x0: 0x140ba6398 (last stamp @0x1401a0439-40) */
    void* obj_08;            /* +0x8: 0x170 physics obj */
    int32_t field10;         /* +0x10: *r8 dword @0x1401a0578-7b */
    int32_t field14;         /* +0x14: *r9 dword @0x1401a057e-81 */
};
_Static_assert(offsetof(struct pw_f_session236_phys_node, obj_08) == 0x8, "236 node off");
/* session237 block (Worker F): e07c0 full teardown-rebuild wrapper + ghost-object slot1
   null-tolerance + slot6 negative pin.

   wrapper 0x1404e07c0 (.pdata 0x1404e07c0-0x1404e0d93, 1491B, E8=5): FIRST e0660 @0x1404e07fc,
   then [body+0x4a8] 32-slot drain, word[body+0x5a8]=1 (NOT 0x100), [body+0x478]/[+0x480]
   resets, DIRECT e1a80 call @0x1404e08a1, three 32x stack inits, getters/shape-id,
   a110/a660, per-elem copy, SINGLE ring push giltFIRST-elem-only into body+0x20e8,
   capsule 1a5340 shape into ring elem+0x10, float-to-double conversions, 4d53d0/17a260/1a6b20,
   setters, tail 0x1404e0da0. Distinct from e0090: 1x capsule (no 1a0410 joints),
   gate is FIRST elem byte only (no per-elem loop gate).
   Ghost slot1 0x1400d8710 (NO .pdata, vt slot1 of btCollisionObject/btGhostObject/
   btPairCachingGhostObject): incl [this+0x248]; mov [this+0x188/+0x198]=rdx;
   ret. rdx NEVER tested -- null simply stored. Resolves session236 null question on
   the callee side; remaining risk is the ctor's OWN pool-null wave (rsi=0 @0x1401a04fe
   or [obj+0x350]=0). 0x1400f1a50 ctor: [+0x350] may be 0 (null-substitute),
   slot0 dtor 0x1400f1ae0 derefs [+0x350] unguarded. */

struct pw_f_session237_body_link_ring_elem {
    unsigned char _pad0[0x10];
    void* phys_obj_10;       /* +0x10: capsule 0x1401a5340 result @0x1404e0b6b (ring elem shape) */
    void* field18;           /* +0x18: read by e0660 ring-A via 0x1401a6600 (session236) */
};
_Static_assert(offsetof(struct pw_f_session237_body_link_ring_elem, phys_obj_10) == 0x10, "237 ring elem off");

struct pw_f_session237_bt_collision_obj {
    unsigned char _pad0[0x188];
    void* pair_188;          /* +0x188: set by 0x1400d8710 @0x1400d8716 (rdx verbatim) */
    unsigned char _pad190[0x198 - 0x190];
    void* pair_198;          /* +0x198: set by 0x1400d8710 @0x1400d871d (same rdx) */
    unsigned char _pad1a0[0x248 - 0x1a0];
    int32_t counter_248;     /* +0x248: incl @0x1400d8710 (refcount-shaped, semantics unclaimed) */
};
_Static_assert(offsetof(struct pw_f_session237_bt_collision_obj, pair_188) == 0x188, "237 pair188 off");
_Static_assert(offsetof(struct pw_f_session237_bt_collision_obj, pair_198) == 0x198, "237 pair198 off");
_Static_assert(offsetof(struct pw_f_session237_bt_collision_obj, counter_248) == 0x248, "237 ctr off");

/* btPairCachingGhostObject extra fields written by 0x1400f1a50 ctor. */
struct pw_f_session237_bt_pairghost_obj {
    unsigned char _pad0[0x334];
    int32_t field334;        /* +0x334: zeroed @0x1400f1a82 */
    unsigned char _pad338[0x340 - 0x338];
    void* field340;          /* +0x340: zeroed @0x1400f1a7b */
    unsigned char _pad348[0x348 - 0x348];
    unsigned char byte348;   /* +0x348: =1 @0x1400f1a72 */
    unsigned char _pad349[0x350 - 0x349];
    void* paircache_350;     /* +0x350: 0x1400ceeb0(poolsize) or 0 @0x1400f1ac1/c9 */
};
_Static_assert(offsetof(struct pw_f_session237_bt_pairghost_obj, paircache_350) == 0x350, "237 pc350 off");
/* session238 block (Worker F): e07c0 tail callee + ghost dtor null-guard correction +
   slot6 negative extensions.

   e0da0 (.pdata frags da0-dfa/dfa-1a5d/1a5d-1a7b, E8=2: @0x1404e0d64 e07c0 tail +
   @0x1404e19cd self-recursion): prologue homes r13=body(rcx), rbx=r8(counts?),
   stack60=rdx(ctx), stack70=[rbp+0x550] caller-slot20, r9(saved stack28-frame),
   r15=index seed; gate cmp edi,[r8+0xa0] jbe exit @0x1404e0ded-f4 (count==0 early-out);
   loop @0x1404e0eb0: idx=[rbx+0x98][r12d] @0x1404e0eba, bounds cmp [body+0xe80],esi jae
   skip-step @0x1404e0ec1-c8; elem=[body+0xe78]+idx*0x188 @0x1404e0ed8-e2, gate
   byte[elem+0xa8]==0 -> jmp step @0x1404e0eea-f2 (per-elem gate, unlike e07c0's
   first-elem-only); ring body+0x20e8 grow 8e2360 @0x1404e0f19 + div insert @0x1404e0f33 +
   zero 4q @0x1404e0f4b-58 + 176860 @0x1404e0f65; 4d53d0 @0x1404e0f7b (r8d=1);
   [ringelem+0]=esi(idx) @0x1404e0f9e, [+8]=[rsp+0x70] @0x1404e0fa6; capsule 1a5340
   @0x1404e0fef (xmm2=max([elem+0x130],0.125f @0x140bb3f80), xmm3=[elem+0x134], tag
   0xfffffbdf @rsp+0x30, 0x420 @rsp+0x28, 12.5f @rsp+0x20) -> [ringelem+0x10] @0x1404e1004
   + [shape+0xc0]=lea(body+0x5b0) @0x1404e1010; 16-lane f2d conv @0x1404e1017-10fa;
   17a260 x2 @0x1404e10ff/111; 1a6b20 @0x1404e112d; setters 1a73e0/76a0/7750/7180/7810
   @0x1404e114e/16b/18c/1ac/1c5 (same 1a-family as e07c0 tail -- mirror, per-elem);
   3x 178570 matcomb @0x1404e1350/366/37c + 16-lane f2d @0x1404e1381-148c + 178d90
   @0x1404e1491 + 17a260 x2 @0x1404e14a7/ba; second f2d @0x1404e14bf-15d4 + 178d90
   @0x1404e15d9 + 17a260 x2 @0x1404e15ef/602; joint-build 1a64c0 @0x1404e1634 ->
   [ringelem+0x18] @0x1404e1651 + 1a87f0 @0x1404e1679 (xmm0=2*([elem+0x184])),
   1a88d0 @0x1404e1694 (xmm2=0.2f @0x140bb3ff0); 3x 175500 normalise loops
   (.58/.80/.30 staging, [rbp+0x558] current-elem idx @0x1404e1816) + 176bd0
   @0x1404e18ec + 1773a0 x2 @0x1404e18ff/1915 + dword copies [rdi+0x20..0x40]
   @0x1404e191f-a9 (current-elem floats from [r15] d2p @0x1404e175a-1803 + [ringelem
   elem b0..] d2p @0x1404e1846-df); STEP @0x1404e19b8: reloads r13/r9/ctx, tail
   SELF-call e0da0 @0x1404e19cd (stack20=[ringelem+0x10] unless gated-skip took the
   @0x1404e19ae rax=0 path @0x1404e19b3; stack28=esi=idx) -- recursion is the loop,
   NOT a call-site loop (loop head @0x1404e0eb0 reachable only via prologue); inc r12d
   @0x1404e19dd, cmp [rbx+0xa0] jb @0x1404e0eb0 @0x1404e19e0-e7; epilogue cookie
   @0x1404e1a5d-67 ret @0x1404e1a7a. Framing note: [rdi+0x20..0x40] writes use rdi as
   stack-frame base (rbp-relative staging promoted) -- do not cite as body offsets. */

struct pw_f_session238_body_ring_elem {
    int32_t idx_00;         /* +0x00: [rsp+0x68] idx @0x1404e0f9e (e0da0 ring insert) */
    int32_t _pad04;
    void* stack20_08;       /* +0x08: [rsp+0x70] forwarded @0x1404e0fa6 */
    void* shape_10;         /* +0x10: capsule 1a5340 result @0x1404e1004 */
    void* joint_18;         /* +0x18: 1a64c0 result @0x1404e1651 (e0da0 only) */
};
_Static_assert(offsetof(struct pw_f_session238_body_ring_elem, shape_10) == 0x10, "238 ring shape off");
_Static_assert(offsetof(struct pw_f_session238_body_ring_elem, joint_18) == 0x18, "238 ring joint off");

/* ghost dtor 0x1400f1ae0 walks [+0x350] TWICE with opposite guards (finding 2):
   first deref UNGUARDED @0x1400f1afe-0a (rcx=[this+0x350]; call [rcx]-slot0 BEFORE
   test) -- null faults here; second is null-tested @0x1400f1b0c-16 before pool-free
   via *[0x140cc36d0] @0x1400f1b1e. So [+0x350]==0 (ctor null-substitute
   @0x1400f1ac9) faults on the FIRST deref, not the free. */
struct pw_f_session238_bt_pairghost_dtor_view {
    unsigned char _pad0[0x350];
    void* paircache_350;    /* +0x350: ctor may store 0 @0x1400f1ac9; dtor derefs before testing */
};
_Static_assert(offsetof(struct pw_f_session238_bt_pairghost_dtor_view, paircache_350) == 0x350, "238 pc350 off");

/* slot6 negative-extension facts (no new struct): spawning vt 0x140bb1e48 slots =
   [0x1407ba130, 0x1407b99f0, 0x14008fce0(bare ret), 0x1407b9c40, 0x14008fce0,
    0x14008fce0, 0x1407b9ce0(slot6), 0x1407ba100]; slot6 has ZERO direct call/jmp
   [reg+0x30] dispatchers among 101 sites (all in other classes), 14->22 movcall
   idiom sites none game-state, 0 scaled/stack sites in 84xxx cluster, sole
   tail-jmp in cluster is [rax+0x98] @0x14084e69e. Slot6 cadence remains runtime-only. */

/* session239: c_application_state_game vt 0x140b104a0 (COL 0x140bf4210,
   TD .?AUc_application_state_game@@) slots 0..16 (pefile COL/TD decode
   session239): 0=0x14089b260 1=0x1408497d0 2=0x14084b0d0 3=0x14084c850
   4=0x14084cbc0 5=bare-ret 6=0x14084d380 7=0x14084e450 8=0x14084e670
   9=0x14084e6f0 10=0x14084ea00 11=0x14084e920 12=0x14084eac0 13=bare-ret
   14=0x14084eb90 15=0x14084f230 16=bare-ret. slot6 (+0x30 spawning-vt
   reading) is slot6 of the SPAWNING vt 0x140bb1e48 -- the GAME vt slot6 is
   0x14084d380, a different class. eb90 dispatches current-state [+0x70]
   (slot14), f230 [+0x78] (slot15) -- spawning slots 14/15 are bare-ret, so
   game overrides slots 14/15 to nontrivial. No struct: vt layout recorded
   here only (session238 spawning block stands for the spawning vt). */

/* session239 cone-twist payload (0x1401a64c0 factory, alloc 0x120):
   [+0]=body [+8]=shape [+0x10]=1 [+0x18]=0 [0x20..0x9f]=frameA 32q
   [0xa0..0x19f]=frameB 32q (WRITES PAST 0x120 -- see finding 3 static shape). */
struct pw_f_session239_cone_twist_payload {
    void* body_00;
    void* shape_08;
    unsigned char on_10;    /* +0x10: =1 @0x1401a64f7 */
    unsigned char _pad11[7];
    void* zero_18;          /* +0x18: =0 @0x1401a64fb */
    double frameA_20[32];   /* +0x20..0x9f: frameA copy @0x1401a6520 */
    double frameB_a0[32];   /* +0xa0..0x19f: frameB copy @0x1401a6560 (overruns 0x120 alloc) */
};
_Static_assert(offsetof(struct pw_f_session239_cone_twist_payload, frameA_20) == 0x20, "239 frameA off");
_Static_assert(offsetof(struct pw_f_session239_cone_twist_payload, frameB_a0) == 0xa0, "239 frameB off");

/* session240 correction of session239 cone-twist payload: frame copies are
   4x4 qwords = 16 doubles = 0x80 bytes each (r8d=4 outer, edx=4 inner,
   @0x1401a650a/10 and @0x1401a6546/50), ending exactly at payload+0x120
   (frameA +0x20..0x9f, frameB +0xa0..+0x11f) -- session239's "32 qwords /
   +0x19f overrun" was a miscount (32 qwords = 0x100 bytes does NOT fit
   4x4). Consumer unpack 0x14019a9f0 reads only [src+0..0x77] (0x78) per
   frame. Do not cite session239 frameB overrun. */
struct pw_f_session240_cone_twist_payload {
    void* body_00;
    void* shape_08;
    unsigned char on_10;
    unsigned char _pad11[7];
    void* zero_18;
    double frameA_20[16];   /* +0x20..0x9f: 4x4 copy @0x1401a6520 (0x80 bytes, exact-fit) */
    double frameB_a0[16];   /* +0xa0..0x11f: 4x4 copy @0x1401a6560 (ends at alloc end 0x120) */
}; /* NOTE: +0x18 (zero_18) is ALSO the install slot: tail stores built constraint to [payload+0x18] @0x14019ebc0 (alias/overlay, no extra field) */
_Static_assert(offsetof(struct pw_f_session240_cone_twist_payload, frameA_20) == 0x20, "240 frameA off");
_Static_assert(offsetof(struct pw_f_session240_cone_twist_payload, frameB_a0) == 0xa0, "240 frameB off");
_Static_assert(sizeof(struct pw_f_session240_cone_twist_payload) == 0x120, "240 payload exact-fit 0x120");

/* session241: constraint payload dual-ring + slider/hinge tails (supersedes
   session240 '19e4a0 setup unwalked' + 'owner 0x14019ec30' shorthands).
   Payload (shared factory extent 0x120, session240): +0 body ptr,
   +8 shape ptr, +0x10 byte flag, +0x18 built-constraint slot,
   +0x20 frameA (0x80), +0xa0 frameB (0x80). Registration 0x14019e4a0
   pushes the payload ptr into ring headers at body+0x118 and
   shape+0x118 ({items@+0, cap@+8, head@+0xc, count@+0x10}; body
   fields +0x118/+0x120/+0x124/+0x128). Tails: cone 0x14019e940
   (alloc 0x4e0, type 5), fixed 0x14019e780 (alloc 0xb90),
   slider 0x14019ec10 (alloc 0x900, type 7, btSliderConstraint vt
   0x140ae6cc8 over btTypedConstraint 0x140ae6910), hinge
   0x14019ef60 (alloc 0x620, type 4, btHingeConstraint vt
   0x140ae6ac8; frames via 0x14019ab40 body-copy, NOT 0x14019a9f0
   unpack; frame order swapped). All tails: null body/shape ->
   silent exit before any frame read; alloc-null still installs
   null into [payload+0x18] and calls [rax+0x68]. */
struct pw_f_constraint_payload {
    void *body;                 /* +0x00 */
    void *shape;                /* +0x08 */
    uint8_t flag10;             /* +0x10 */
    uint8_t _pad11[7];
    void *built;                /* +0x18 constraint obj or NULL */
    double frameA[16];          /* +0x20 (0x80) */
    double frameB[16];          /* +0xa0 (0x80) */
};
static_assert(sizeof(struct pw_f_constraint_payload) == 0x120, "payload122");
struct pw_f_ptr_ring_header {
    void **items;               /* +0x00 */
    uint32_t cap;               /* +0x08 */
    uint32_t head;              /* +0x0c */
    uint32_t count;             /* +0x10 */
};
/* sizeof==0x18 with alignment pad (8+4+4+4 -> 0x18); view ends at +0x14 count */
/*
session242: constraint remover + post-build default hooks + ball-socket execute.
Remover 0x14019e5a0 = session241 e4a0 dual-ring registrar's inverse: removes
payload from body ring (body+0x118) and shape ring (shape+0x118), order-
preserving shift (successors move down one slot), count--, shrink-to-half
when count < cap/2 && cap > 0x20 via 0x1408e2260, free-via-0x1409b6ac0 +
zero items/cap (head left stale) when count hits 0. Null body/shape or
empty ring skips that leg only (legs independent). Found-leg does NOT
break: scan continues to end.
Hooks (called once per build with rcx=built object only):
 slider 0x14012f630 (sole E8 @0x14019eee5): byte[+0x51]=1, limit/softness
   grid 1.0/0.7/0 pairs at +0x168..+0x240, tail word zeroes at +0x8c0..,
   then tail-jmps 0x14012f910 (sim step, unwalked).
 cone 0x140116c40 (sole E8 @0x14019eba2): word[+0x420]=0 (clears tail's
   bl stores), dampings 1.0/0.3/0.01, 1e30 trio at +0x380..+0x390,
   0.7-f32bits at +0x4d0 (distinct encoding from slider's 0.7-double).
Ball-socket execute 0x1401a08f0: ring at ctx+0x168, tail-jmp E-lane
0x1408d9ac0. Five-execute family rings: fixed +0x150, ball +0x168,
cone +0x180, slider +0x1b0, hinge +0x1c8.
*/
struct pw_f_bulletype_constraint_defaults {
    uint8_t _pad00[0x51];
    uint8_t use_frame51;        /* +0x51 slider hook =1 */
    uint8_t _pad52[0x168 - 0x52];
    double lim_lo;              /* +0x168 slider=1.0 cone n/a */
};
/*
session243: mm_physics_scene ctx drain owner + fixed ctor + cone query.
Drain 0x1401a2a40 walks ctx rings: five-execute family (+0x150 fixed,
+0x168 ball, +0x180 cone, +0x1b0 slider, +0x1c8 hinge) PLUS a sixth
ring at +0x198 with no execute counterpart, then bt-remove rings
(+0x48..+0xf0), then 0x108/0x120 element legs, then buffer frees in
reverse, then subobject holders +0x20/+0x18/+0x10/+0x8/+0x0 retire.
Fixed ctor 0x14011f890 stamps btGeneric6DofSpring2Constraint (caller
restamps btFixedConstraint); frames at +0x50 (r9) and +0xd0 (stack20).
Cone query 0x140116d00 = slot3 of btConeTwistConstraint vtable
0x140ae6968, not slot0.
*/
struct pw_f_mm_physics_scene_ctx {
    void *holder00;             /* +0x00 retire slot0 in drain phase D */
    void *holder08;             /* +0x08 */
    void *holder10;             /* +0x10 */
    void *holder18;             /* +0x18 */
    void *scene20;              /* +0x20 scene ptr, vt+0x70/+0x48 notify target */
    uint8_t _pad28[0x48 - 0x28];
    uint8_t ring_48[0x18];      /* +0x48 bt-remove ring header */
    uint8_t _pad60[0x60 - 0x60];
    uint8_t ring_60[0x18];      /* +0x60 */
    uint8_t _pad78[0x78 - 0x78];
    uint8_t ring_78[0x18];      /* +0x78 */
    uint8_t _pad90[0x90 - 0x90];
    uint8_t ring_90[0x18];      /* +0x90 (d9ea0 sweep) */
    uint8_t _pad_a8[0xa8 - 0xa8];
    uint8_t ring_a8[0x18];      /* +0xa8 (d9ea0 sweep) */
    uint8_t _pad_c0[0xc0 - 0xc0];
    uint8_t ring_c0[0x18];      /* +0xc0 */
    uint8_t _pad_d8[0xd8 - 0xd8];
    uint8_t ring_d8[0x18];      /* +0xd8 */
    uint8_t _pad_f0[0xf0 - 0xf0];
    uint8_t ring_f0[0x18];      /* +0xf0 */
    uint8_t _pad108[0x108 - 0x108];
    uint8_t ring_108[0x18];     /* +0x108 (19de80 + 8d9de0 legs) */
    uint8_t _pad120[0x120 - 0x120];
    uint8_t ring_120[0x18];     /* +0x120 (elem+0x148/+0x150 retire) */
    uint8_t _pad138[0x138 - 0x138];
    uint8_t ring_138[0x18];     /* +0x138 (8d9d10 clear) */
    uint8_t _pad150[0x150 - 0x150];
    uint8_t ring_150[0x18];     /* +0x150 fixed execute ring */
    uint8_t _pad168[0x168 - 0x168];
    uint8_t ring_168[0x18];     /* +0x168 ball-socket execute ring */
    uint8_t _pad180[0x180 - 0x180];
    uint8_t ring_180[0x18];     /* +0x180 cone execute ring */
    uint8_t _pad198[0x198 - 0x198];
    uint8_t ring_198[0x18];     /* +0x198 SIXTH ring, no execute counterpart */
    uint8_t _pad1b0[0x1b0 - 0x1b0];
    uint8_t ring_1b0[0x18];     /* +0x1b0 slider execute ring */
    uint8_t _pad1c8[0x1c8 - 0x1c8];
    uint8_t ring_1c8[0x18];     /* +0x1c8 hinge execute ring */
};
struct pw_f_bt_fixed_constraint_hdr {
    void *vt0;                  /* +0x00 btGeneric6DofSpring2 (ctor) / btFixedConstraint (caller restamp) */
    int32_t type8;              /* +0x08 =0x0c */
    int32_t flags_c;            /* +0x0c =-1 */
    int64_t uid10;              /* +0x10 =-1 */
    uint64_t mtx18;             /* +0x18 =0x7fefffffffffffff */
    uint16_t word20;            /* +0x20 =1 */
    int32_t _pad22;
    int32_t neg24;              /* +0x24 =-1 */
    void *body28;               /* +0x28 rdx */
    void *shape30;              /* +0x30 r8 */
    void *z38;                  /* +0x38 =0 */
    double damp40;              /* +0x40 =0.05 */
    void *z48;                  /* +0x48 =0 */
};
/*
session244: slider step/apply + 0x108 wrapper + constraint partners (HEAD/shape).
Slider step 0x14012f910 (contiguous frags ..0x1401309ee, ret @0x1401309ed):
 frame-transform rebuild into [slider+0x6a0..0x858], 9x cb690 calls, NO
 other calls. useFrame byte +0x160 legitimately selects the world-frame leg;
 the hook tail @0x14012f768 jcurs into this same body (not a step-after-build).
Slider apply helper 0x1401309f0 (sole E8 @0x14012f80b): angle wrap helper,
 writes [slider+0x8a8]=raw,[+0x8b0]=wrapped,[+0x249]=1 on wrap; 2pi consts.
Drain wrapper 0x14019de80: [elem]=ptr, rdx=scene; swap-removes ptr from
 [scene+0x280]/count [scene+0x274], calls 0x1400da8c0(scene,scene) [bt world
 slot9], slot0-retires [elem], zeroes [elem].
Partners HEAD-only: cone 0x14011ae00 (0x14011ae00-0x14011d61a),
 fixed 0x140120ef0 (0x140120ef0-0x14012171c) -- large matrix rebuilds;
 do NOT cite bodies beyond heads/firewall tails this session.
ctx ring +0x198: NO execute pusher exists (five executes only; see PROGRESS).
*/
struct pw_f_slider_step_io {
    uint8_t _pad00[0x50];
    uint8_t use_frame50;        /* +0x50 step/world-frame select byte */
    uint8_t _pad51[0x160 - 0x51];
    uint8_t useFrame160;        /* +0x160 slider-tail set =1; step jne target select */
    uint8_t _pad161[0x248 - 0x161];
    uint8_t hit_flag248;        /* +0x248 slot3-apply hit byte */
    uint8_t wrap_flag249;       /* +0x249 1309f0 wrap-set byte */
    uint8_t _pad24a[0x6a0 - 0x24a];
    double frame6a0[12];        /* +0x6a0..0x6ff rebuilt frame block */
    double frame700[12];        /* +0x700..0x75f if-frame copy block */
    double _pad760[8];          /* +0x760..0x79f */
    double axis7a0[4];          /* +0x7a0..0x7bf unpcklpd pair block */
    double pos7c0[4];           /* +0x7c0..0x7df first-frame pos copy */
    double pos7e0[4];           /* +0x7e0..0x7ff second-frame pos copy */
    double out800[12];          /* +0x800..0x85f delta/rotated outputs (singles at +0x840/+0x848/+0x850/+0x8a8/+0x8b0) */
};
/*
session245: cone/fixed partner mids closed + slot9 E9 family + ctx+0x198 census.
Cone partner 0x14011ae00 (0x14011ae00-0x14011d61a, ret @0x14011d619):
 full body = head gates (byte+0x460/byte+0x423 -> 0x14011be49 join) ->
 leg A (r15 bodyA frame rebuild + 0x1400d9250 @0x14011b98c) -> tail A
 normalize (0x1409db318 sqrt fallback @0x14011bdca, stores [cone+0x3a0/
 3a8/3b0], 0x1409d6f4c @0x14011be1d, byte+0x422=1 @0x14011be3d)
 -> exit 0x14011d5b8; join leg B (0x1400d9040 x4) -> 0x14011c2e9...
 0x14011d620 cone-local @0x14011c6c4 / 0x14011da80 @0x14011ce20 (sighted
 only) -> [cone+0x408] store region -> exit. 41 direct calls total.
Fixed partner 0x140120ef0 (0x140120ef0-0x14012171c, ret @0x14012171b):
 legs 1-3 are 3 sequential frame rebuilds -> [obj+0x9d0..0xa4f] /
 [obj+0xa50..0xac8] blocks (8x movups each) + tail calls 0x1401221c0 /
 0x14011fc70 (sighted only) + epsilon/ratio tail @0x14012164c-b3. 4x cb690.
Slot9 family: 0x1400da8c0 E9=5 tail-jmp wrappers at 0x1401343c6 /
 0x140134442 / 0x140159fcc / 0x14015a007 / 0x14015a036 -- all thin
 flag/scan guards jmp-ing the shared body; NO separate semantics.
ctx ring +0x198: INITIALIZED in both ctx ctors (0x1401a2850 subinit +
 0x1401a5b10 compound-shape create zero block) and DRAINED in 0x1401a2a40,
 but NO pusher found this session (lea/add+0x198 census = 105/22 hits,
 all non-ctx or init/drain legs; execute family exhaustive negative s244
 stands). Do NOT cite a pusher. Ring may be vestigial/reserved.
*/
struct pw_f_cone_partner_io {
    uint8_t _pad00[0x260];
    double frame260[8];         /* +0x260..0x29f leg-A source frame (read @0x14011aee6) */
    uint8_t _pad2a0[0x90];      /* +0x2a0..0x32f */
    double limits330[6];        /* +0x330..0x35f slot3 query stack20 target (0x140116d50) */
    double axis360;             /* +0x360 cone default 1.0 (hook 0x140116c5d) */
    uint8_t _pad368[0x30];      /* +0x368..0x397 */
    double twist398;            /* +0x398 slot3-apply compare vs +0x380/+0x388 */
    double norm3a0[3];          /* +0x3a0..0x3b7 normalized axis (tail A stores) */
    uint8_t _pad3b8[0x38];      /* +0x3b8..0x3ef */
    void *out3f0;               /* +0x3f0 head-zeroed qword */
    void *len3f8;               /* +0x3f8 head-zeroed + tail-A 2*acos store target */
    uint8_t _pad400[0x8];       /* +0x400..0x407 */
    double out408;              /* +0x408 0x14011da80 frame-A out lane */
    uint8_t _pad410[0x10];      /* +0x410..0x41f */
    uint8_t flags420[8];        /* +0x420..0x427: +0x421 word-cleared head; +0x422 tail-A set; +0x423 gate */
    uint8_t _pad428[0x38];      /* +0x428..0x45f */
    uint8_t gate460;            /* +0x460 head gate byte (hook clears =0) */
};
/*
session246: cone helpers + fixed tails + teardown heads (FULL bodies).
Cone helper A 0x14011d620 (frag1 ..0x14011d698 + frag2 ..0x14011d7d2,
 ret @0x14011d7d1): clamp acos(-[rdx+0x18]) -> [r8]; if |v|>eps copy
 [rdx+0..0x18] -> [r9+0..0x18]+zero18, normalize -> [r9], then
 [r8]=weighted sqrt term over [cone+0x380/+0x388/+0x398] @0x14011d753-a4.
Cone helper B 0x14011da80 (0x14011da80-0x14011dc33, ret @0x14011dc32):
 acos(-[rdx+0x18]) -> [r8]; if v>pi negate frame and acos again; copy
 frame xyz -> [r9+0/8/10]+pad18; if |[r8]|>eps normalize -> [r9].
Fixed tail A 0x1401221c0 (0x1401221c0-0x14012263c, ret @0x14012263b):
 [obj+0xb50/b60] = frame1-frame2 diff; frame re-orthonormalize ->
 3x cb690 @0x1401223f5; per-axis clamp legs vs limits [+0x570..] ->
 [obj+0x740..0x770] + mode dwords [+0x7a0..0x7a8] (0/3/4); copies ->
 [+0x780/+0x788/+0x790].
Fixed tail B 0x14011fc70 (0x14011fc70-0x140120ef0, ret @0x140120ebe):
 frame algebra -> [+0xad0..0xae0] trig table on [+0x9c0] (JT @0x140120ec0
 idx0 GT / idx1-3 trig clamp; JT @0x140120ed8 GT legs) + row-normalize
 of [+0xaf0..0xb40] @0x140120cdd-e61. 28 direct calls.
Teardown heads: 0x14019cde0 slot0 vt 0x140b5efb8 COL 0x140bf4738
 .?AUmm_physics_scene_object_convex_mesh@@ -- slot0-retires [+0x148],
 0x1408da630(obj+0x198,0), 0x14089d0e0(obj+0x150), 0x14019add0 half-dtor,
 sized-free 0x1a8. 0x14019add0 (0x14019add0-0x14019ae90, ret @0x14019ae8f):
 half-dtor reset vt 0x140b0f458, free pairs [+0x130] / [+0x118] / [+0xd0],
 slot0-reture [+0xb8].
*/
struct pw_f_cone_helper_io {
    uint8_t _pad00[0x380];
    double limit380;            /* +0x380 cone limit A (helper A weighted leg) */
    double limit388;            /* +0x388 cone limit B */
    double lane390;           /* +0x390 pad lane (partner compare region) */
    double lane398;           /* +0x398 partner comisd compare (s245) */
    double lane3a0;           /* +0x3a0 pad lane */
    uint8_t _pad3a8[0x60];
    double out408;              /* +0x408 helper B out lane */
    uint8_t _pad410[0x78];
    double limits488[3];        /* +0x488.. (helper A arg2 frame [-0x58..]) */
};
/*
session247: GT-dispatch trig helper + ptr-ring clear (both FULL bodies).
0x14011fb50 (int3-terminated ..0x14011fc66; .pdata head-frag
 0x14011fb50-0x14011fb7f only -- tail fragments unlisted, do not cite
 extent as .pdata): rcx = frame on caller stack (rsp+0x60 in 11fc70),
 rdx = [obj+0xad0] out-triple. Reads frame doubles +0x00/+0x08/+0x20/
 +0x28/+0x40/+0x48/+0x50; writes out [0]/[8]/[0x10]. Three legs on
 frame+0x40 vs -1.0 @0x140bb5250 / 1.0 @0x140bb4640: mid
 (asin+acos+atan2, al=1), low (atan2 with -pi/2 @0x8(rbx), al=0),
 high (atan2 with +pi/2 @0x8(rbx), al=0). Callees: 0x1409d7888
 (E8=29), 0x1409d7418 (E8=8). Returns al flag in rax (ignored by
 sole caller @0x140120123 -- caller jumps to 0x14012050d untested).
0x14089d0e0 (0x14089d0e0-0x14089d17a, rets @0x14089d165/@0x14089d179;
 C mm_dev_ui_element_children_clear SYMBOLS-C:2413 concurs on shape --
 NO settlement, F _f addendum only): ptr-ring header {buf+0, cap+8,
 head+0xc, count+0x10} (div-indexed do-while over count with
 divl cap @0x14089d107 -- #DE if cap==0<count not excluded here;
 count==0 skips loop). Per elem: if nonnull, slot0(elem, edx=1) via
 call *(%rax) @0x14089d116-11e. Tail: TWO free arms
 (cap!=0 -> free(buf) via 0x1409b6ac0 @0x14089d127-137, zero
 buf/cap/head/count; cap==0 -> zero head only @0x14089d13a-166) --
 second arm is DEAD code (fallthrough arm already zeroed cap, so
 cmp cap,0 @0x14089d13e always je 0x14089d166 when reached --
 recorded as observation, not claimed bug: compiler artifact or
 stale-cap contract; do NOT propose bytes). E8=32/E9=137 (own
 census); sighted callers incl physics dtors @0x14019bd0b..
 0x14019ce0a (s245/s246) + dev-ui dtor @0x1401d252b.
*/
struct pw_f_ptr_ring_hdr {
    void *buf;              /* +0x00 items */
    uint32_t cap;           /* +0x08 */
    uint32_t head;          /* +0x0c */
    uint32_t count;         /* +0x10 */
    uint32_t _pad14;        /* +0x14 */
};
struct pw_f_gt_trig_frame {
    double f00;             /* +0x00 (low/high atan2 arg1) */
    double f08;             /* +0x08 (low/high atan2 arg2) */
    double f10;             /* +0x10 (unread by 11fb50) */
    double f18;             /* +0x18 (unread by 11fb50) */
    double f20;             /* +0x20 (mid atan2 arg1-neg) */
    double f28;             /* +0x28 (low/high atan2 arg1) */
    double f30;             /* +0x30 (unread by 11fb50) */
    double f38;             /* +0x38 (unread by 11fb50) */
    double f40;             /* +0x40 (leg selector vs -1.0/1.0) */
    double f48;             /* +0x48 (mid atan2 arg1-neg) */
    double f50;             /* +0x50 (mid atan2 arg2) */
};
struct pw_f_gt_trig_out {
    double o00;             /* +0x00 (obj+0xad0) */
    double o08;             /* +0x08 (obj+0xad8: -pi/2 / acos / +pi/2) */
    double o10;             /* +0x10 (obj+0xae0: 0.0 low/high) */
};

/* session248: C2S host admin pair payloads (debug_spawn_character / ban_steam_id).
   debug_spawn_character layout already recorded above as pw_f_c2s_debug_spawn_character
   (alloc 0xa8; f10/f38/f60/f88 defaults 1.0; f90 qword, f98/f9c dwords, f_a0 bool, f_a4 kind) --
   serializer walk this session confirms wire order: 0x188bb0 transform block, then
   qword+0x90 (>=8), dword+0x98 (>=4), dword+0x9c (>=4), bool+0xa0 (sete), dword+0xa4 (>=4);
   host case reads [ev+0x90] as r8 (spawn arg), [ev+0x98]/[ev+0x9c] to stack20/28,
   byte[ev+0xa0] -> [obj+0x140], dword[ev+0xa4] as kind index (charset table 0x140cf5fb0+kind*0xc8).
   Do NOT duplicate the struct under a second name. ban_steam_id: qword +0x10 (steamid64),
   bool +0x18 (sete-normalized); wire = 9 bytes past header. Host case: un-banned match
   ([peer+0xa0]==0) -> append (u16)[peer+0x80] to ring r12+0x1f8; then if ev bool:
   append steamid to set r12+0x2b8. See PROGRESS-F session248 findings 1-2. */

/* session249: C2S spawn_projectile (0x5e) / spawn_grenade (0x5f) payloads.
   Shared slot0 0x140225c90: C2S vt 0x140b099a0 COL 0x140bc6290 TD
   .?AUc_client_to_server_request_spawn_projectile@@ and S2C-0x9d vt
   0x140b61d88 COL 0x140bec7c0 share the serializer body (qword=2, NO
   .pdata owner -- do not cite as two functions). Wire order (offset
   order): d10, d14, f18[3](0x18 guard), f30 double+d38 dword,
   f3c double+d44 dword, d48, d4c, bool d4e-as-u16 (sete path via
   0x140225fe0: [ev+0x4c] byte==1 -> r10b), d50, d54,
   f58 double+d60 dword. Host 0x5e never reads
   ev+0x48/4c/4e/50/54/58/60 (no spawn args use them).
   spawn_grenade (slot0 0x140234700, NO .pdata, vt 0x140afd178 COL
   0x140bf4cf0): f10[3] (guard 0x18), f28 double+d30 dword.
   Host 0x5f: builds 0x1258 transform from ev+0x10, spawns via
   0x140546360(r8d=0x43) + 0x140546400, optional 0x22d560 legs
   gated on [peer+0xa0]==0 -- no 0x140296910 gate in either case.
   See PROGRESS-F session249 findings 2-3. */
struct pw_f_c2s_spawn_projectile {
    void* vtable;               /* +0x00 0x140b099a0 (C2S) / 0x140b61d88 (S2C 0x9d) */
    uint64_t subtype;           /* +0x08 0x5e */
    uint32_t f10;               /* +0x10 */
    uint32_t f14;               /* +0x14 */
    double f18, f20, f28;       /* +0x18..+0x2f (0x18-block) */
    double f30; uint32_t f38;   /* +0x30,+0x38 */
    double f3c; uint32_t f44;   /* +0x3c,+0x44 */
    uint32_t f48;               /* +0x48 */
    uint32_t f4c;               /* +0x4c bool lane (sete-canonicalized) */
    uint16_t f4e;               /* +0x4e u16 lane */
    uint32_t f50;               /* +0x50 */
    uint32_t f54;               /* +0x54 */
    double f58; uint32_t f60;   /* +0x58,+0x60 */
    uint32_t _tailpad;          /* +0x64 (C tail pad to 8; live view ends at f60) */
};
struct pw_f_c2s_spawn_grenade {
    void* vtable;               /* +0x00 0x140afd178 */
    uint64_t subtype;           /* +0x08 0x5f */
    double f10, f18, f20;       /* +0x10..+0x27 (0x18-block) */
    double f28; uint32_t f30;   /* +0x28,+0x30 */
};
/* session250: C2S spawn_emp (0x41) / damage_raycast (0x63) payloads.
   Shared slot0 spawn_emp 0x140223de0 (NO .pdata, qword=2): C2S vt
   0x140b72e38 COL 0x140be1320 TD .?AUc_client_to_server_request_spawn_emp@@
   and S2C-0x74 vt 0x140ba7d70 COL 0x140bf5610 share the body; wire
   order = offset order (0x18-block + d28 + f2c + f30 = 0x24B past
   header). Host 0x41 reads ev+0x10 (lea, builder [rdx] triple),
   ev+0x28 (r8d), movss ev+0x2c (xmm3), movss ev+0x30 (->stack20);
   builder 0x14022f6a0 allocs 0x38, stamps subtype 0x74 + vt
   0x140ba7d70, copies triple + f28/f2c/f30.
   damage_raycast slot0 0x1402347a0 (NO .pdata, qword=1, vt
   0x140b4a0e8 COL 0x140bc5c48): two 0x18-blocks (ev+0x10, ev+0x28)
   + dword ev+0x40 = 0x34B past header (alloc 0x48). Host 0x63:
   0x184ff0(ev+0x10, ev+0x28) -> temp; raycast 0x1a4010 gates on al;
   appends 48B record (xmm0=ev+0x40) to ring r15+0x12200 via
   0x1408b37a0 + 0x1408f26c0 (f32 ev+0x40/2000.0 clamps via helper,
   4.0 @ 0x140bb4908 xmm1). E SYMBOLS-E:403 agrees (exchange_fields,
   no settlement). See PROGRESS-F session250 findings 2-3. */
struct pw_f_c2s_spawn_emp {
    void* vtable;               /* +0x00 0x140b72e38 (C2S) / 0x140ba7d70 (S2C 0x74) */
    uint64_t subtype;           /* +0x08 0x41 */
    double f10, f18, f20;       /* +0x10..+0x27 (0x18-block) */
    float f28;                  /* +0x28 (host r8d; read as dword lane) */
    float f2c;                  /* +0x2c (host xmm3) */
    float f30;                  /* +0x30 (host stack20) */
};
struct pw_f_c2s_damage_raycast {
    void* vtable;               /* +0x00 0x140b4a0e8 */
    uint64_t subtype;           /* +0x08 0x63 */
    double f10, f18, f20;       /* +0x10..+0x27 (0x18-block A) */
    double f28, f30, f38;       /* +0x28..+0x3f (0x18-block B) */
    float f40;                  /* +0x40 damage f32 */
    uint32_t _tailpad;          /* +0x44 (pad to 8; alloc 0x48) */
};
/* session251: C2S set_master_data (0x42) / set_input_buttons (0x64) payloads.
   Shared slot0 set_master_data 0x140224020 (NO .pdata, qword=2): C2S vt
   0x140b91850 COL 0x140bed610 TD .?AUc_client_to_server_request_set_master_data@@
   and S2C-0x77 vt 0x140b9dfe8 COL 0x140bc9230 TD
   .?AUc_server_to_client_event_set_master_data@@ share the body; head is a
   4-insn tail-jmp to stream_pair_i32_serialize 0x1408f89d0 (session193) with
   rdx=lea[ev+0x10]: wire = 2 x i32 (ev+0x10, ev+0x14) = 8B past header.
   Host 0x42 stamps (u16)[r13+0x10] (envelope sender id) into [ev+0x10]
   BEFORE the fan-out (session122 finding 4, re-confirmed), then builders
   copy the first dword of lea[ev+0x10] into S2C-0x77 obj+0x10.
   set_input_buttons slot0 0x140234870 (NO .pdata, qword=2): C2S vt
   0x140b5fd48 COL 0x140be5790 and set_input_move vt 0x140b0f618 COL
   0x140bf6478 share the body (session99); head exchanges qwords
   ev+0x10/ev+0x18 (guards >=8) = 0x10B past header. Host 0x64 copies
   movups[ev+0x10] (= the 0x10 qword pair) to a stack temp, passes
   lea[temp] as r8 (builder 0x14022be70 movups (%rdi) -> S2C-0xa7
   obj+0x18) and edx=(u16)[r13+0x10] -> S2C-0xa7 obj+0x10.
   See PROGRESS-F session251 findings 2-3. */
struct pw_f_c2s_set_master_data {
    void* vtable;               /* +0x00 0x140b91850 (C2S) / 0x140b9dfe8 (S2C 0x77) */
    uint64_t subtype;           /* +0x08 0x42 */
    int32_t f10;                /* +0x10 (host-overwritten with envelope sender id) */
    int32_t f14;                /* +0x14 */
};
struct pw_f_c2s_set_input_buttons {
    void* vtable;               /* +0x00 0x140b5fd48 (C2S) / 0x140b0f618 (move) */
    uint64_t subtype;           /* +0x08 0x64 */
    uint64_t f10;               /* +0x10 (host movups -> S2C-0xa7 obj+0x18) */
    uint64_t f18;               /* +0x18 */
};
/* session252: C2S set_parachute_open (0x44) / set_input_axis (0x65) payloads.
   C2S parachute slot0 0x140220640 (NO .pdata, qword=13 shared bool-stub
   family incl. C2S vt 0x140b77d78 COL 0x140bd8d10 TD
   .?AUc_client_to_server_request_set_parachute_open@@): single
   sete-normalized bool byte ev+0x10 (guard >=1) = 1B past header.
   S2C twin slot0 0x14021e9a0 (NO .pdata, qword=2: set_parachute_open vt
   0x140b5d080 COL 0x140bcab50 + set_throwing vt 0x140b7b300): u16
   ev+0x10 (guard >=2) + sete bool ev+0x12 (guard >=1) = 3B past header.
   C2S axis slot0 0x1402348e0 (NO .pdata, qword=1 vt 0x140b64618 COL
   0x140bdea98 TD .?AUc_client_to_server_request_set_input_axis@@):
   byte ev+0x10 (guard >=1) + i32 ev+0x14 (guard >=4) = 5B past header
   (ev+0x11..+0x13 pad unexchanged).
   S2C axis slot0 0x140226820 (NO .pdata, qword=1 vt 0x140ba83c8 COL
   0x140bf1338): u16 ev+0x10 (guard >=2) + byte ev+0x12 (guard >=1) +
   i32 ev+0x14 (guard >=4) = 7B past header.
   Host 0x44: edx=(u16)[r13+0x10] envelope sender, r8b=(u8)[ev+0x10]
   -> builder 0x14022f910 (S2C 0x21). Host 0x65: edx=sender,
   r8b=(u8)[ev+0x10], xmm3=ev+0x14 f32 -> builder 0x14022bf30
   (S2C 0xa8 set_input_axis).
   See PROGRESS-F session252 findings 2-3. */
struct pw_f_c2s_set_parachute_open {
    void* vtable;               /* +0x00 0x140b77d78 (C2S) */
    uint64_t subtype;           /* +0x08 0x44 */
    uint8_t f10;                /* +0x10 bool (sete-normalized) */
    uint8_t _pad[7];            /* +0x11..+0x17 (unexchanged) */
};
struct pw_f_s2c_set_parachute_open {
    void* vtable;               /* +0x00 0x140b5d080 (S2C) */
    uint64_t subtype;           /* +0x08 0x21 */
    uint16_t f10;               /* +0x10 sender id */
    uint8_t f12;                /* +0x12 bool open */
    uint8_t _pad[1];
};
struct pw_f_c2s_set_input_axis {
    void* vtable;               /* +0x00 0x140b64618 (C2S) */
    uint64_t subtype;           /* +0x08 0x65 */
    uint8_t f10;                /* +0x10 axis index byte */
    uint8_t _pad11[3];          /* +0x11..+0x13 (unexchanged) */
    float f14;                  /* +0x14 value f32 (host xmm3 -> S2C obj+0x14) */
};
struct pw_f_s2c_set_input_axis {
    void* vtable;               /* +0x00 0x140ba83c8 (S2C) */
    uint64_t subtype;           /* +0x08 0xa8 */
    uint16_t f10;               /* +0x10 sender id */
    uint8_t f12;                /* +0x12 axis index byte */
    uint8_t _pad13[1];
    float f14;                  /* +0x14 value f32 */
};

/* session253: C2S 0x45 toggle-map byte + C2S 0x66 set_input_move payloads.
   0x45: host case @0x14085a961 reads ONLY (u8)[ev+0x10] (factory stamp
   0x45 @0x140229e2c vt 0x140ba3640, alloc via r13; serializer body NOT
   walked this session -- single byte inferred from the read, do not cite
   a serializer address). Effect: if sender-peer byte+0xa0 (banned) == 0,
   byte -> [peer+0x16c]; addon dispatch 0x1405d4450 ALWAYS fires with
   (ring=game+0x12248, id=(u16)[peer+0x80], flag=byte).
   C2S 0x66 set_input_move: shared slot0 0x140234870 (qword=2: buttons vt
   0x140b5fd48 COL 0x140be5790 + move vt 0x140b0f618 COL 0x140bf6478 TD
   .?AUc_client_to_server_request_set_input_move@@): qword ev+0x10 (guard
   >=8) + qword ev+0x18 (guard >=8) = 16B past header (two f32 pairs).
   S2C twin slot0 0x1402268d0 (NO .pdata, qword=1 vt 0x140b5fcc0 COL
   0x140bc2898): u16 ev+0x10 (guard >=2) + qword ev+0x14 (guard >=8) +
   qword ev+0x1c (guard >=8) = 18B past header.
   pw_f_s2c_set_input_move already recorded (session123 block above);
   only the C2S twin is new. Host 0x66: edx=sender, r8=[ev+0x10],
   r9=[ev+0x18] -> builder 0x14022c000 (S2C 0xa9).
   See PROGRESS-F session253 findings 1-2. */
struct pw_f_c2s_toggle_map_byte {
    void* vtable;               /* +0x00 factory vt 0x140ba3640 (stamp 0x45 @0x140229e2c) */
    uint64_t subtype;           /* +0x08 0x45 */
    uint8_t f10;                /* +0x10 toggle byte (host -> [peer+0x16c] if not banned; -> 0x1405d4450 flag) */
    uint8_t _pad[7];
};
struct pw_f_c2s_set_input_move {
    void* vtable;               /* +0x00 0x140b0f618 (C2S) */
    uint64_t subtype;           /* +0x08 0x66 (factory stamp @0x14022a501 alloc 0x38) */
    float f10;                  /* +0x10 move f32 pair [0] */
    float f14;                  /* +0x14 move f32 pair [1] */
    float f18;                  /* +0x18 move f32 pair [2] */
    float f1c;                  /* +0x1c move f32 pair [3] */
};
struct pw_f_peer_toggle_fields {
    uint8_t _pad00[0x80];
    uint16_t id80;              /* +0x80 peer id u16 (0x1405d4450 edx) */
    uint8_t _pad82[0x1e];       /* +0x82..+0x9f */
    uint8_t banned_a0;          /* +0xa0 host 0x45 gate (==0 allows local store) */
    uint8_t _padA1[0xcb];       /* +0xa1..+0x16b */
    uint8_t toggle_16c;         /* +0x16c host 0x45 local store target */
};

/* session254: C2S 0x46 remove_tile request (kind=ev+0x10, grid32=ev+0x14)
   + C2S 0x67 sync_character_health (id32=ev+0x10, flag8=ev+0x14, id2=ev+0x18).
   0x46 host case @0x14085a997: NO reads of peer/ring; rcx=[game+0xce190]+0x38 (GAME+0xce1c8),
   rdx=rdi (head rdi), r8=rsi (event) -> call 0x140783450 @0x14085a9a8 (.pdata 0x140783450-0x14078368b,
   E8=1 sole this session). 0x140783450 reads kind=[ev+0x10] @0x140783475; kind==1 -> scan
   0x14046e640(lea[scene+0xbb670], lea[ev+0x00]) ring {0x30 items,0x38 cap,0x3c head,0x40 count}
   for [elem+0x44]==1 and [elem+0x10]==[ev+0x08] subtype (?), then 0x1409a1850(rcx=[elem+0x08],
   rdx=[ev+0x00] vtable?, r8=[elem+0x10]) ==0 hit; kind==0 -> linear scan ring
   {0xbb6a0 items,0xbb6a8 cap,0xbb6ac head,0xbb6b0 count} matching [elem+0x00]==[ev+0x14] and
   [elem+0x44]==0; both then gated [obj+0x48]==0, [scene+0xbb680]==0, [obj+0x3c] >= budget
   [scene+0xbbb2c] (signed jl out); then alloc 0x28, copy obj fields {44,14,10,00,04,18} into
   new elem, push (grow 0x1408e2260, div-insert), budget [scene+0xbbb2c]-=[obj+0x3c], fan-out
   builders 0x14022fd80 + 0x14022d250 per peer (peer ctx r13 @0x140783613: {1c0 items,1c8 cap,
   1cc head,1d0 count}, queue [peer+0x108]+0x18). Serializer slot0 0x14021fde0 (2x i32).
   0x67 host case @0x14085cd04: lookup 0x140546e20(lea[game+0x18438], edx=[ev+0x14] sign-extended
   flag byte) (E8=34 family, SYMBOLS-F:146) -> null drop; vslot+0xf8 @0x14085cd25 null drop;
   setters 0x14050b330(cre,8) + 0x14050b410(cre, edx=[ev+0x10] full); then peer-pair empty-test
   fan-out (ctx objects at [rbp-0x80] + 0x1c0, stack slots 0x620/0xaf0) -> builder 0x140230ef0
   (S2C 0xab sync_creature_state vt 0x140b608f0 slot0 0x140226510; alloc 0x48; cre fields
   {3d8/3e0/3e8 vec, 43c,3c8,3d0,3d4,470,488}; edx=[ev+0x14] full 32-bit).
   Serializer slot0 0x140222140: i32 ev+0x10, bool8-normalize ev+0x14, i32 ev+0x18.
   Factory stamps: 0x46 @0x140229e6b vt 0x140b73f68 (s2c remove_tile, SYMBOLS-E) alloc 0x18 /
   0x67 @0x14022a546 vt 0x140b930c0 (s2c sync_character_health) alloc 0x28 (shared serializer
   bodies this session; C2S request classes reuse the s2c wire shapes).
   See PROGRESS-F session254 findings 1-2. */
struct pw_f_c2s_case46_payload {
    void* vtable;               /* +0x00 factory vt 0x140b73f68 (stamp 0x46 @0x140229e6b, s2c remove_tile) */
    uint64_t subtype;           /* +0x08 0x46 (kind==1 second cmp vs [elem+0x10] @0x14046e694) */
    int32_t kind;               /* +0x10 0 = scan / 1 = direct lookup @0x140783475 */
    int32_t grid32;             /* +0x14 packed grid matched vs [elem+0x00] @0x1407834e1-85 (kind=0) */
};
struct pw_f_c2s_case67_payload {
    void* vtable;               /* +0x00 factory vt 0x140b930c0 (stamp 0x67 @0x14022a546, s2c sync_character_health) */
    uint64_t subtype;           /* +0x08 0x67 */
    int32_t id32;               /* +0x10 -> 0x14050b410 edx @0x14085cd50 (client id, full) */
    uint8_t flag8;              /* +0x14 bool-normalized on wire; host mov edx (full) -> key+builder @0x14085cd0b/ce1a */
    uint8_t _pad15[3];
    int32_t id2;                /* +0x18 second i32 on wire @0x1402221e9-ef (serializer only; host case does not read) */
};
struct pw_f_scene_case46_views {
    uint8_t _pad00[0xbb680];
    int32_t flag_bb680;         /* +0xbb680 ==0 gate @0x14078352b */
    uint8_t _padb684[0x1c];     /* +0xbb684..+0xbb69f */
    uint8_t* items;             /* +0xbb6a0 */
    int32_t cap;                /* +0xbb6a8 */
    int32_t head;               /* +0xbb6ac */
    int32_t count;              /* +0xbb6b0 */
    uint8_t _padb4[0x478];      /* +0xbb6b4..+0xbbb2b */
    int32_t budget_bbb2c;       /* +0xbbb2c budget cmp/sub @0x140783536/60d */
};

/* session255: C2S 0x68 spawn_fish request (host case @0x14085ce51, JT idx103)
   + s2c 0xae sync_tree_velocity builder leg + C2S 0x45 add_tile serializer body.
   0x68 host case: holder=0x1405592a0(lea[game+0xccd60]) -> lea+0xf8 getter (NO .pdata,
   E8=6 @0x1406c9155/0x14085ce58/0x1408605b6/d7/f6/26); peer pair 0x1408afea0/90
   (rcx=rbx=holder, rdx=lea[rbp+0x630]/lea[rbp+0xb00]) @0x14085ce6a/79;
   empty-test 0x14089d1c0 @0x14085ce8c je loop-tail 0x14085d772; per-peer loop
   @0x14085cea0: elem=0x1408af220(lea[rbp+0x630]) @0x14085cea7, match
   cmp [rax] vs [rsi+0x10] full @0x14085ceac-af (sender peer match);
   hit: 0x14019b450(rcx=[elem+0x98], rdx=lea[rbp+0x9d0]) @0x14085cee9, copy
   12B {movsd +8, dword+8} to [rbp+0x9e0] @0x14085ceee-cf04, unicast sender:
   rcx=[r12+0x108]+0x18 @0x14085cf0a-12, r8=lea[rbp+0x9e0] @0x14085cf16,
   edx=[rsi+0x10] @0x14085cf1d -> call builder 0x140231170 @0x14085cf20
   (.pdata ..0x140231221, E8=1 sole): alloc 0x20, stamp 0xae @0x14023119e,
   vt 0x140b99678 (TD sync_tree_velocity, slot0 0x140226980),
   [obj+0x10]=edx @0x1402311ba, [obj+0x14/18/1c]=r8[0/4/8] @0x1402311c0-cc,
   ring push into rcx (grow 0x1408e2260 @0x1402311ea, div insert @0x140231204-0a).
   Serializer slot0 0x1402226d0 (E8=0 vtable-only; vt 0x140b6adb0 TD
   spawn_fish COL 0x140bea0f8): i32 ev+0x10, i32 ev+0x14, 24B vec ev+0x18..+0x28,
   12B {f64+0x30, i32+0x38}, f32 ev+0x3c (guard >=4 @0x1402227ce-e3 @0x1402227df).
   Factory stamp 0x68 @0x14022a609 (alloc 0x40, zero +0x10..+0x38 @0x14022a61b-2f)
   / maker 0x14022ed40 (.pdata ..0x14022ee39: edx->+0x10 @0x14022ed9c,
   r8d->+0x14 @0x14022eda0, r9 24B->+0x18/20/28 @0x14022eda4-b7,
   [rsp+0x60] 12B->+0x30/34/38 @0x14022edbb-c0-dd0, [rsp+0x68] f32->+0x3c @0x14022edda).
   0x45 serializer slot0 0x140221180 (NO .pdata, E8=0, qword=6 incl vt 0x140ba3640):
   i32 ev+0x10 (guard >=4 @0x14022118d-91), i32 ev+0x14 (@0x1402211c2-c6),
   bool-normalize byte ev+0x18 (@0x1402211f1-f6 sete write-arm, read @0x140221213-20).
   See PROGRESS-F session255 findings 1-2. */
struct pw_f_c2s_case68_payload {
    void* vtable;               /* +0x00 vt 0x140b6adb0 (stamp 0x68 @0x14022a609, spawn_fish) */
    uint64_t subtype;           /* +0x08 0x68 */
    int32_t tree_id;            /* +0x10 sender-match key @0x14085ceac; builder edx @0x14085cf1d; -> s2c ev+0x10 @0x1402311ba */
    int32_t field14;            /* +0x14 i32 @0x140222719/28 (maker r8d @0x14022eda0; spine does not read) */
    double vec18[3];            /* +0x18..+0x28 24B movups+movsd @0x14022274c-56 (maker r9 @0x14022eda4-b7) */
    double vec30;               /* +0x30 f64 @0x140222799 (maker 12B @0x14022edc0-c9) */
    int32_t vec38;              /* +0x38 i32 @0x1402227a2 (maker @0x14022edd0) */
    float vec3c;                /* +0x3c f32 @0x1402227df (maker [rsp+0x68] @0x14022edda) */
};
struct __attribute__((packed)) pw_f_s2c_treevel_payload {
    void* vtable;               /* +0x00 vt 0x140b99678 (stamp 0xae @0x14023119e, sync_tree_velocity) */
    uint64_t subtype;           /* +0x08 0xae */
    int32_t tree_id;            /* +0x10 = edx @0x1402311ba (host [rsi+0x10]) */
    double pos14;               /* +0x14 f64-slot0 from [elem+0x98] fetch @0x14085cee9 -> [rbp+0x9e0] @0x14085ceee-f6; slot0 12B @0x1402269c7-d4 */
    int32_t pos1c;              /* +0x1c i32 trailing @0x1402269d1 (from [rbp+0x9e8] @0x14085cf04) */
};
struct __attribute__((packed)) pw_f_c2s_case45_payload {
    void* vtable;               /* +0x00 vt 0x140ba3640 (s2c add_tile; factory stamp @0x140229e2c) */
    uint64_t subtype;           /* +0x08 0x45 */
    int32_t gx32;               /* +0x10 i32 @0x140221199 (guard >=4 @0x14022118d) */
    int32_t gy32;               /* +0x14 i32 @0x1402211ce (guard >=4 @0x1402211c2) */
    uint8_t hint8;              /* +0x18 bool-normalize sete @0x1402211f1-f6/213-20; host movzbl -> r8d @0x14085a97f */
};

/* session256: C2S 0x69 weld_drill_rods request (host case @0x14085cf2a, JT idx104)
   + s2c 0xb1 component_drill_rod_constraint builder leg.
   0x69 host case: dual lookup edx=[rsi_owner+0x90] @0x14085cf2d +
   edx=[rsi+0x94] @0x14085cf49 -> 0x140547050(r8b=1, r8b unread) x2
   @0x14085cf3a/56 (E8=19; binary search on [elem+0x98]) -> r14=[rbp-0x60],
   r13; guards: r14==0 -> 0x140857623 loop-tail @0x14085cf61;
   0x14053c890(r14) @0x14085cf6a (returns 1 iff [obj+4]!=0 or
   [obj+8]==0x3d, body walked @0x14053c890-8a1) then [r14+8]==0x49
   jne tail @0x14085cf77-7c; resolve 0x14017b3b0 on lea[obj+0x90] x2
   (+0x90)->(+0x18) null->0x14085d766 @0x14085cf82-af; r13==0 ->
   0x14085d766 @0x14085cfb8; 0x14053c890(r13) @0x14085cfc1 +
   [r13+8]==0x49 @0x14085cfce-d3; resolve lea[r13+0x90] x2
   null->0x14085d766 @0x14085cfe0-d006; re-resolve both @0x14085d00c-041
   (r12/[-0x30] + frame [-0x18]); item walk: 0x1408ba730(lea[r13+0x118])
   @0x14085d04e null->0x14085d1eb; empty-test 0x1408af410
   @0x14085d06c jne 0x14085d1eb; count 0x14019dd90 @0x14085d089
   (count-1 -> r12d @0x14085d091, js exit @0x14085d095); per-item loop
   @0x14085d0a0: elem 0x1408cc230 x2 @0x14085d0b3/d9, [elem+0x18]==0 ->
   dec @0x14085d1d5; 32B copy via 0x1408ccad0 @0x14085d0e9 into
   [rbp-0x18] (movups @0x14085d0ee-f1); ring pair 0x1408afea0/90 on
   lea[holder+0x1c0] @0x14085d103/116; per-peer fan-out @0x14085d132:
   elem 0x1408af590 @0x14085d139, peer=[rax]; [peer+0xa0]==0 -> builder
   0x140231350(rcx=[peer+0x108]+0x18, edx=2 @0x14085d174,
   r8d=[r13+0x98] @0x14085d16d, r9d=[rdi+0xc] @0x14085d169,
   stack dword=[rdi+0x10] @0x14085d165, rdi @0x14085d15d,
   byte=[rdi+0x14] @0x14085d155) @0x14085d179 (.pdata ..0x140231434,
   E8=18); else local apply 0x140777220(rcx=lea[game+0xce190]+0x38,
   edx=2, r8d=[r13+0x98], r9d=[rdi+0xc], same stack) @0x14085d1d0;
   dec+jns @0x14085d1d5-d9 loop @0x14085d0a0; teardown 0x14053c8b0(r13)
   @0x14085d1ee + 0x14053c8c0(r13) @0x14085d1f6.
   C2S serializer slot0 0x140234950 (.pdata ..0x140234a5a, E8=0, qword=1
   vt 0x140b6e318 TD weld_drill_rods COL 0x140bc6cf8): head-callee
   0x14021b7f0 @0x140234967 then i32 ev+0x90 (guard >=4 @0x140234975),
   i32 ev+0x94, byte ev+0x98 @0x1402349ea, byte ev+0x99 @0x140234a20.
   Factory stamps subtype 0x69 @0x14022a64c (alloc 0x18, vt 0x140b11648
   despawn_fish, slot0 0x14021de90 shared dword) / @0x140236a50 + 
   @0x140455048 (alloc 0xa0, vt 0x140b6e318); maker 0x14022ee40
   (.pdata ..0x14022eed1, E8=5) for the 0x18 form.
   S2C builder 0x140231350: alloc 0x30, stamp 0xb1 @0x140231380,
   vt 0x140b8b550 (TD component_drill_rod_constraint, slot0 0x140226a50):
   [obj+0x10]=ebx @0x1402313a8, [obj+0x14]=edi @0x1402313ac,
   [obj+0x18]=esi @0x1402313b0, [obj+0x1c]=[rsp+0x60] @0x1402313b8,
   12B {f64+0x20,i32+0x28} @0x1402313c1-ce, byte [obj+0x2c] @0x1402313d7.
   See PROGRESS-F session256 finding 1. */
struct pw_f_c2s_case69_payload {
    void* vtable;               /* +0x00 vt 0x140b6e318 (stamp 0x69 @0x140236a50/@0x140455048, weld_drill_rods) */
    uint64_t subtype;           /* +0x08 0x69 */
    int32_t obj90;              /* +0x90 lookup key A @0x14085cf2d (serializer i32 @0x140234980) */
    int32_t obj94;              /* +0x94 lookup key B @0x14085cf49 (serializer i32 @0x1402349b6) */
    uint8_t flags98;            /* +0x98 byte @0x1402349ea (serializer byte, host spine does not read) */
    uint8_t flags99;            /* +0x99 byte @0x140234a20 (serializer byte, host spine does not read) */
};
struct __attribute__((packed)) pw_f_s2c_drillrod_payload {
    void* vtable;               /* +0x00 vt 0x140b8b550 (stamp 0xb1 @0x140231380, component_drill_rod_constraint) */
    uint64_t subtype;           /* +0x08 0xb1 */
    int32_t f10;                /* +0x10 = edx(2) @0x1402313a8 via ebx */
    int32_t f14;                /* +0x14 = [r13+0x98] @0x1402313ac via edi */
    int32_t f18;                /* +0x18 = [rdi+0xc] @0x1402313b0 via esi */
    int32_t f1c;                /* +0x1c = [rdi+0x10] @0x1402313b8 (stack dword) */
    double pos20;               /* +0x20 f64 from [rdi] @0x1402313c1-c5 */
    int32_t pos28;              /* +0x28 i32 from [rdi+8] @0x1402313cb-ce */
    uint8_t bool2c;             /* +0x2c bool byte = [rdi+0x14] @0x1402313d7 */
};

/* session257: C2S 0x6a unweld_drill_rods request (host case @0x14085d79c, JT idx105)
   + shared s2c 0xb1 drill-rod item + type-0x49 joint tail-store. HOST case 0x6a
   consumes the C2S 0x18 form (vt 0x140b50d58, TD unweld_drill_rods, slot0
   0x140234a60): single lookup key edx=[rax_owner+0x10] @0x14085d7a6 ->
   0x140547050(r8b=1) @0x14085d7ac (E8=19; ring {items@+0x6380,cap@+0x6388,
   head@+0x638c,count@+0x6390}, binary search on [elem+0x98]) -> r12; guards:
   r12==0 / 0x14053c890(r12)!=0 / [r12+8]!=0x49 -> loop-tail 0x14085d76e
   @0x14085d7bb/c7/cf; resolve chain 0x14017b3b0 on lea[obj+0x90] (+0x90->
   +0x18) x5 null->0x14085d76e/76a @0x14085d7d1-822; 0x14089d990(lea[rbp+0x50])
   @0x14085d82c (ring iter init); item walk: 0x1408ba730(lea[obj+0x118])
   @0x14085d83d null->0x14085da63; 0x1408ba740 -> chain @+0x40; empty-test
   0x1408af410 @0x14085d857 jne 0x14085da63; threshold gate on owner bytes:
   cmpb 0x14(%rsi) @0x14085d867 je alt-leg (xmm8 = byte15(ev+0x15)*10.0
   @0x140bb4ad4, xmm0 = [chain+0x38]*5.0 @0x140bb4960) else (xmm8 =
   [chain+0x38]*5.0, xmm0 = byte15*10.0, jmp join @0x14085d899); join
   xmm8 -= xmm0 @0x14085d8c9; count 0x14019dd90 @0x14085d8da (count-1 ->
   r14d, js tail @0x14085d8e6); per-item loop @0x14085d8f0: elem
   0x1408ba740+0x40 -> 0x1408cc230(idx=r14d) @0x14085d8ff, [elem+0x18]==0 ->
   dec @0x14085da45; item_float 0x140459590(elem->rcx) @0x14085d914 (E8=1
   sole; head @0x140459590-623: modes [state+0x2cd4] 2/5 -> [obj+0x300],
   4 -> [obj+0x308]+0x110, else 0.0); THRESHOLD (do not invert):
   cmpb 0x14(%rsi)==0 @0x14085d919 je leg-A (comiss xmm8,xmm0 @0x14085d92a
   jbe skip @0x14085da45 -- emit iff xmm0>xmm8); else leg-B (comiss
   xmm0,xmm8 @0x14085d91f ja emit @0x14085d934 -- emit iff xmm8>xmm0);
   equality skips both legs. Emit: 32B movups copy of elem -> frame
   [rbp+0x50] via 0x1408ccad0 @0x14085d953; ring pair 0x1408afea0/90 on
   lea[holder+0x1c0] @0x14085d971/984; per-peer fan-out @0x14085d9a0:
   0x1408af590 @0x14085d9a7, [peer+0xa0]==0 -> builder 0x140231350
   (rcx=[peer+0x108]+0x18, edx=2 @0x14085d9e3, r8d=[obj+0x98]
   @0x14085d9db, r9d=[elem+0xc] @0x14085d9d7, stack dword=[elem+0x10]
   @0x14085d9d0, rdi=elem @0x14085d9cb, byte=[elem+0x14] @0x14085d9c3)
   @0x14085d9e8 (s2c 0xb1); frame advance 0x14089d1e0/0x14089d1c0
   @0x14085d9f4/da07 loop; local apply 0x140777220 (rcx=[game+0xce190]+0x38
   @0x14085da10-17, edx=2 @0x14085da3b, r8d=[obj+0x98] @0x14085da33,
   r9d=[elem+0xc] @0x14085da2f, same stack) @0x14085da40; dec+jns
   @0x14085da45-49 loop @0x14085d8f0.
   Tail @0x14085da53-0x14085dfb1 (UNCONDITIONAL once resolved; not gated
   on r14d count): xmm8 = 10.0 @0x14085da5a (reset); 0x1401a7600
   (lea[game+0x18590], rdx=[rdi+0x268]) @0x14085da74; 0x14053cb80(r12,
   rdx=lea[game+0x18590], r8d=byte15 ev+0x15 @0x14085da79) @0x14085da84;
   float/chain work 0x14019b420/0x140178730/0x140175e40/0x140178d00/
   0x140176280/0x140178880/0x140175e80 @0x14085da89-dc0b (sighted only);
   mode xmm6 = [ev+0x14]==0 ? -1.0f @0x140bb50b0 @0x14085dadb : xmm12
   @0x14085dad5; bytes ev+0x16/ev+0x15 -> cvtdq2pd frame [rbp+0x748/750]
   @0x14085dae3-db03; 0x1401a6b20 @0x14085dc21; CLONE 0x140546360(r14=
   lea[game+0x18438], rdx=lea[rbp+0x13d0], r8d=0x49) @0x14085dc36 -> r14
   (E8=14, .pdata ..0x1405463fe; alloc 0x5e8 via 0x140536a80, ring push @+8);
   0x14053cb80(clone, byte16) @0x14085dc4d; LINK 0x140546400(rcx=lea[game+
   0x18438], rdx=clone, r8=...) @0x14085dcbd (E8=12, .pdata ..0x1405464db;
   head -> 0x14053a0a0 @0x140546482); pose copy 0x140175530(+0x510)
   @0x14085dcd1; 0x1401a7810/0x1401a7180 @0x14085dcf5/dd20; MIRROR fan-out
   @0x14085dd70: ring pair on lea[holder+0x1c0] @0x14085dd33/46, per-peer
   [peer+0xa0]==0 @0x14085dd7f: 0x14022d620 @0x14085ddc3 (edx=[r12+0x98]),
   0x14022d560 @0x14085ddfd (edx=[r14+0x98]), 0x140231230 @0x14085de1c,
   per-item 0x140231350 edx=1 @0x14085de9a/a3 (queue lea[[peer+0x108]+0x18]);
   local mirror 0x1407770d0 @0x14085df19 + per-item 0x140777220 edx=1
   @0x14085df97; loop-tail jmp 0x14085d761 @0x14085dfb1 (0x14089d180
   then restore @0x14085d766 -> jmp 0x140855f54 dispatcher continue).
   C2S serializer slot0 0x140234a60 (NO .pdata, E8=0/E9=0, qword=1 sole
   @vt 0x140b50d58; vt COL 0x140bc2240 TD 0x140cd7b20 unweld_drill_rods):
   dword ev+0x10 (guard >=4 @0x140234a6d) + byte ev+0x14 ==1-normalized
   bool (sete @0x140234aa7, read movzbl @0x140234abb, write-normalize
   cmp $1,sete @0x140234aee-f5) + byte ev+0x15 (@0x140234b10) + byte ev+0x16
   (@0x140234b42); wire end +0x17 <= alloc 0x18. Factory stamps subtype
   0x6a @0x140236adb (alloc 0x18, vt 0x140b50d58) + inline @0x140454a87.
   DISTINCT from s2c sync_fish 0x6a (alloc 0x38, vt 0x140b5a2b8, slot0
   0x140222810: 4x dword/float + 12B + 3x u16, end +0x32) -- do not merge.
   Local apply 0x140777220 (.pdata frags ..0x14077728d+..0x140777553,
   E8=5): lookup 0x14054c8e0 @0x140777275 -> r15; ring search [elem+0x98]==
   r14d @0x1407772ec; vcall *0x1c0 (r15) @0x140777355/384 -> r10; kind esi:
   0/1 -> 0x140457520 @0x140777422 (via [r10+0x28]+0x718/720 frame), 2 ->
   0x140458bd0 @0x1407773cb; no-vcall leg (esi<=1): push 32B item onto
   [obj+0x118] ring {items@+0x40,cap@+0x48,head@+0x4c,count@+0x50} grow
   0x1408e13a0 @0x1407774e7, div slot @0x140777501, stores @0x140777517-548;
   esi==2: linear dedup scan (32B stride, [slot+0xc]==[rsp+0xb8],
   [slot+0x10]==r12d, triple == [rdi]) -> hit 0x1408cca20 remove @0x1407774b9,
   miss -> exit @0x14077754b. Zero gates in walked body.
   Tail-store 0x14053cb80 (.pdata frags ..0x14053cba1+..0x14053cc81,
   E8=4): gate [obj+8]==0x49 else ret @0x14053cb8d; [obj+0x114]=r8d
   @0x14053cb93; [obj+0x118]->[+0]->[+0x38]=r8d @0x14053cbb3; resolve
   [obj+0x90]->[+0x18] @0x14053cbb7-cb; type [sub+0x260]==0xa3 else exit
   @0x14053cbde; [sub+0x3ac]=[obj+0x114] @0x14053cbf9; vec3 = 0x1404f9a20(
   edx=0xa3) @0x14053cbff -> frame; 0x1404f3b20 @0x14053cc34;
   0x1404f9790([sub+0x260]) @0x14053cc47 -> xmm0; [sub+0x364]*xmm0 cubed
   (mulss x3 @0x14053cc58-60) -> [sub+0x374] @0x14053cc64; if [sub+0x268]
   !=0: 0x1401a7f20(rcx=rsi_state, rdx=[sub+0x268], xmm2=cubed) @0x14053cc77.
   See PROGRESS-F session257 findings 1-3. */
struct pw_f_c2s_case6a_payload {
    void* vtable;               /* +0x00 vt 0x140b50d58 (stamp 0x6a @0x140236adb/@0x140454a87, unweld_drill_rods) */
    uint64_t subtype;           /* +0x08 0x6a */
    int32_t obj10;              /* +0x10 lookup key @0x14085d7a6 (serializer dword @0x140234a79) */
    uint8_t mode14;             /* +0x14 mode byte @0x14085d867/d919, ==1-normalized bool in serializer @0x140234aa7/aee */
    uint8_t thr15;              /* +0x15 threshold byte @0x14085d886 (x10.0 @0x140bb4ad4), tail-store r8d @0x14085da79 */
    uint8_t thr16;              /* +0x16 byte @0x14085dae3 (tail frame [rbp+0x748], clone tail-store r8d @0x14085dc42) */
};
struct pw_f_drillrod_item32 {
    uint64_t f00;               /* +0x00 movups low (elem [0..0x10)) */
    uint64_t f08;               /* +0x08 */
    int32_t f0c;                /* +0x0c builder r9d @0x14085d9d7 / dedup key [slot+0xc] @0x14077747e */
    int32_t f10;                /* +0x10 builder stack dword @0x14085d9d0 / dedup key [slot+0x10] @0x140777484 */
    uint8_t f14;                /* +0x14 builder bool @0x14085d9c3 / item byte @0x14077751d, dedup ==1 -> +0x15 sete */
    uint8_t f15;                /* +0x15 sete-bool from f14 ==1 @0x140777545-548 */
    uint8_t _pad16[0x02];       /* +0x16 */
    void* elem18;               /* +0x18 [elem+0x18] null-check @0x14085d907 / vcall obj [r10+0x18] @0x140777374 */
};
struct pw_f_type49_tailstore {
    uint32_t type08;            /* +0x08 ==0x49 gate @0x14053cb86 */
    uint8_t _pad0c[0x108];      /* +0x0c..0x114 */
    int32_t counter114;         /* +0x114 = r8d (byte15/byte16/sum) @0x14053cb93 */
    void* ring118;              /* +0x118 -> [+0x38]=counter @0x14053cbb3; item ring @+0x40/48/4c/50 */
    uint8_t _pad120[0xD0];      /* +0x120..0x1f0 (object extent not fully walked) */
};
/* session258 (2026-12-10): C2S 0x6b spawn_drill_rod_storage request (host case
   @0x14085dfb6, JT idx106) + drillrod item-float helper + ring lookup/validity
   helpers. C2S serializer slot0 0x1402288e0 SHARED with s2c set_fishing_state
   (vt 0x140b627b0 COL 0x140be51a8 TD 0x140cd1410, slot0 same; qword=2 census
   this session) -- shared body, do not cite as two functions. C2S vt
   0x140b9bab0 COL 0x140bc1010 TD 0x140cdb310
   spawn_drill_rod_storage; factory stamp 0x6b @0x140236b20 alloc 0x28.
   Serializer (FULL body, stream-mode r/w offset order): i32 ev+0x10 (guard
   >=4 @0x1402288ec store @0x1402288f7), i32 ev+0x14 (guard >=4 @0x14022891e
   store @0x140228929), 12B {f64 ev+0x18, i32 ev+0x20} (guard >=0xc
   @0x14022894a movsd @0x14022895d + dword @0x140228966). Wire past header
   20B (4+4+12) <= alloc 0x28. Host spine reads dword ev+0x10 (lookup key
   @0x14085dfbd via 0x14054c8a0), keys at lea[ev+0x14]/lea[ev+0x18]
   (0x1404be110/0x1404acb20 @0x14085dff4/e00c), dword [ev+0x20] via [r12]
   in fan-out @0x14085e294. DISTINCT from s2c damage_fish 0x6b (alloc 0x38,
   vt 0x140b5fc38 COL 0x140beef80 TD 0x140ce5c18 slot0 0x1402229d0: i32+0x10,
   i32+0x14, bool+0x18, 12B+0x1c, 12B+0x28, end +0x34) -- do not merge.
   Host case clones via 0x140546360/0x140546400 (r8d=0x49) then fans out
   S2C-0x4d (builder 0x14022d560, online-only [peer+0xa0]==0 leg) + s2c 0xb1
   kind=0 (builder 0x140231350, unconditional both legs); NO local apply
   0x140777220 in 0x6b. Item-float 0x140459590 (E8=1 sole @0x14085d914 in
   0x6a): guards [elem+0x328]/[[+0x328]] null -> 0.0; mode=[state+0x2cd4];
   effective value = ([[elem+0x300]+0x120] f32) * ([[elem+0x300]+0x30] f64)
   narrowed (modes 2/3/5; two *0.0 terms at @0x1404595e6/f8 are dead --
   xmm1 xorps-zeroed @0x1404595d3); mode4 -> [[elem+0x308]+0x110] f64;
   else 0.0. Lookup 0x14054c8a0 (E8=15): ring {items@+0x320,cap@+0x328,
   head@+0x32c,count@+0x330} scan for [elem+0x4]==edx. Validity 0x1405493d0
   (E8=19): 1 iff [obj+0x10]==5 && [obj+0x8] && [[obj+0x8]+0x10]>0 &&
   [obj+0]==0. See PROGRESS-F session258 findings 1-4. */
struct pw_f_c2s_case6b_payload {
    void* vtable;               /* +0x00 vt 0x140b9bab0 (stamp 0x6b @0x140236b20, spawn_drill_rod_storage) */
    uint64_t subtype;           /* +0x08 0x6b */
    int32_t obj10;              /* +0x10 lookup key @0x14085dfbd (serializer i32 @0x1402288f7) */
    int32_t key14;              /* +0x14 key @0x14085dfea (0x1404be110 rdx) */
    uint64_t key18_f64;         /* +0x18 12B key low (0x1404acb20 rdx @0x14085e005) */
    int32_t key20;              /* +0x20 12B key high; fan-out [r12] @0x14085e294 */
};
struct pw_f_drillrod_itemfloat_src {
    void* state58;              /* +0x58 -> [+0x2cd4] mode */
    uint8_t _pad60[0x2A0];      /* +0x60..0x300 */
    void* ptr300;               /* +0x300 -> {+0x30 f64, +0x50 f64 (dead *0.0), +0x70 f64 (dead *0.0), +0x120 f32} */
    void* ptr308;               /* +0x308 -> [+0x110] f64 (mode4 return) */
    void* chain328;             /* +0x328 -> [0] null-guard pair @0x140459590/a0 */
};
struct pw_f_ring320_by_id4 {
    void* items320;             /* +0x320 items base (qword ptrs) */
    uint32_t cap328;            /* +0x328 cap (divisor) */
    uint32_t head32c;           /* +0x32c head */
    uint32_t count330;          /* +0x330 count */
    int32_t elem04;             /* ring elem +0x04 == edx hit test @0x14054c8d1 */
};
/* session259 (2026-12-10): C2S 0x6c set_fishing_state request (host case
   @0x14085e2de, JT idx107) + S2C 0xb5 set_fishing_state builder.
   C2S vt 0x140b81778 COL 0x140bdc898 TD 0x140ccbaa0
   .?AUc_client_to_server_request_set_fishing_state@@ slot0 0x140226980
   (SHARED 3-home body: also vt 0x140b650e0 detach_from_ladder +
   vt 0x140b99678 sync_tree_velocity; qword census this session to
   re-verify -- see finding). Factory: alloc via r8 (NOT imm 0x20)
   @0x140236b43-46, stamp 0x6c @0x140236b55, vt @0x140236b5d, zeroes
   @+0x10/@+0x18 @0x140236b67-6b. Serializer (FULL body, stream-mode
   r/w offset order): i32 ev+0x10 (guard >=4 @0x14022698c/99d store
   @0x140226997), 12B {f64 ev+0x14, i32 ev+0x1c} (guard >=0xc
   @0x1402269b8 movsd @0x1402269c7/cb + dword @0x1402269d1/d4).
   Wire past header 16B (4+12), end +0x20 = codec bound (alloc via r8,
   inline producers alloc 0x20 per A SYMBOLS-A:1017 -- factory alloc
   imm NOT verified, do not cite as imm). Host spine reads: u16-key
   [r13+0x10] envelope via 0x1405f2dd0 lookup, dword ev+0x10 (r8d
   @0x14085e37a -> builder obj+0x14), qword ev+0x14/ev+0x1c copied to
   stack [rbp+0xa00] (movsd @0x14085e352 + dword @0x14085e35f ->
   builder obj+0x18/+0x1c/+0x20). Builder 0x140231720 (E8=1 sole
   @0x14085e384, .pdata 0x140231720-0x1402317e5): alloc 0x28
   @0x14023173e, stamp 0xb5 @0x140231750, vt 0x140b627b0 (s2c
   set_fishing_state COL 0x140be51a8 TD 0x140cd1410 slot0 0x1402288e0
   SHARED with C2S spawn_drill_rod_storage), [obj+0x10]=edx=[record+0x98]
   @0x140231770, [obj+0x14]=r8d=ev+0x10 dword @0x140231774, 12B from
   r9 stack @0x140231778-88 -> obj+0x18/+0x1c/+0x20, ring push
   grow/div @0x1402317aa/c7. S2C serializer slot0 0x1402288e0 (FULL
   re-walk this session): i32+0x10, i32+0x14, 12B @+0x18 (f64+0x18,
   i32+0x20), wire 20B <= alloc 0x28. DISTINCT classes sharing subtype
   namespace -- C2S 0x6c (vt 0x140b81778) vs s2c 0x6c shark_state
   (vt 0x140b95620 COL 0x140bce1c8 TD 0x140cd0d78 slot0 0x140222b40,
   alloc 0x40) vs s2c 0xb5 fishing (builder 0x140231720) -- do not merge. */
struct pw_f_c2s_case6c_payload {
    void* vtable;               /* +0x00 vt 0x140b81778 (stamp 0x6c @0x140236b55, set_fishing_state request) */
    uint64_t subtype;           /* +0x08 0x6c */
    int32_t mode10;             /* +0x10 serializer i32 @0x140226997; host r8d @0x14085e37a -> builder obj+0x14 */
    uint8_t block14_raw[12];    /* +0x14 12B {f64 @+0x14 movsd @0x1402269c7, i32 @+0x1c @0x1402269d1} -- unaligned in C, byte view only; host stack copy @0x14085e352/35f */
};
struct pw_f_s2c_caseb5_payload {
    void* vtable;               /* +0x00 vt 0x140b627b0 (stamp 0xb5 @0x140231750, set_fishing_state event) */
    uint64_t subtype;           /* +0x08 0xb5 */
    int32_t actor98;            /* +0x10 = [record+0x98] edx @0x140231770 (serializer i32 @0x1402288f7) */
    int32_t mode10_c2s;         /* +0x14 = C2S ev+0x10 r8d @0x140231774 (serializer i32 @0x140228929) */
    uint64_t block18_f64;       /* +0x18 12B low (movsd @0x14022895d); builder copy [r9+0] @0x140231778 */
    int32_t block20;            /* +0x20 12B high (@0x140228966); builder copy [r9+8] @0x140231785 */
};
/* session260 (2026-12-10): C2S 0x6d update_fishing_lure request (host case
   @0x14085e3b4, JT idx108) + s2c 0x6d set_animal_dragging contrast.
   C2S vt 0x140afa5b8 COL 0x140bd7360 TD 0x140cdb0d0
   .?AUc_client_to_server_request_update_fishing_lure@@ slot0 0x140234b70
   (qword=1 sole home @0x140afa5b8 census this session; NO .pdata;
   single-entry vt hazard: slot1 qword = ASCII texture string -- do not
   walk slot1+). Factory @0x140236b88: alloc 0x38 @0x140236b74, stamp
   0x6d @0x140236b88, vt @0x140236b90, zeroes @+0x10/+0x18/+0x20/+0x28/
   +0x30 @0x140236b9a-baa. Serializer slot0 0x140234b70 FULL body this
   session (stream-mode r/w offset order): i32 ev+0x10 (guard >=4
   @0x140234b7c/8d store @0x140234b87), i32 ev+0x14 (guard @0x140234bae/
   bbf store @0x140234bb9), i32 ev+0x18 (guard @0x140234be0/bf1 store
   @0x140234beb), 24B block ev+0x20 (one rem>=0x18 guard @0x140234c0c:
   movups @0x140234c1b/movsd @0x140234c23 read; write @0x140234c38-46;
   short-stream skips whole block to ret @0x140234c54). Wire past header
   36B (4+4+4+24), end +0x38 = alloc 0x38 exact-fit. Host spine reads
   ev+0x10 (edx @0x14085e3e7), ev+0x14 (r8d @0x14085e3e3), ev+0x18
   (r9d @0x14085e3df) -- FULL dwords -- plus 24B at ev+0x20 staged to
   [rbp+0x1000] (movups [rsi+0x20] @0x14085e3b4-3b8 lax-provenance: rax==rsi
   at JT entry per dispatcher head @0x140855f84 -- see finding; movsd
   [rsi+0x30] @0x14085e3bf-c4) as stack20 to upsert 0x14058fd20
   (E8=1 sole @0x14085e3ea; .pdata 0x14058fd20-0x14058fd5c + chunks
   0x14058fd5c-0x14058fda8 + 0x14058fda8-0x14058fe3d; E SYMBOLS-E:1557
   tile_host_6f8_ring_upsert_by_triple owner -- F sighted only, do NOT
   re-mint; CONFLICTS.md:1176 E-vs-I row stands). Upsert keys: node
   0x30-stride in host+0x6f8 ring {buckets@+0x6f8,cap@+0x700,head@+0x704,
   count@+0x708} (host=lea[game+0x12c98] @0x14085e3cc); probe ANY-field
   match on node+0x1c/+0x20/+0x24 == (edx,r8d,r9d) @0x14058fd83-8d --
   NOT triple-equality. Write leg @0x14058fdf4: node+0x00/+0x08/+0x10
   from arg5 24B @0x14058fe07-22, node+0x18 byte=0 @0x14058fe26,
   node+0x1c/+0x20/+0x24 = keys @0x14058fdfe/fe19/fe2b, node+0x28=0x5a
   @0x14058fe2f. Grow via 0x1408e5280 @0x14058fdcc (E8=71 census this
   session, .pdata 0x1408e5280-0x1408e5295 = true entry rcx=hdr only --
   grow-helper census only, do not cite as upsert owner). Host case has
   NO guards, NO peer fan-out, NO builder, NO lookup, jmp loop-tail
   @0x14085e3ef (0x14085d772). Distinct classes sharing subtype 0x6d --
   C2S update_fishing_lure (vt 0x140afa5b8 alloc 0x38) vs s2c
   set_animal_dragging (vt 0x140b65a90 COL 0x140be0d48 TD 0x140cd67b0
   slot0 0x140221180 qword=6 SHARED; factory stamp @0x14022a747 alloc
   via r13 + inline maker @0x14022f028 alloc 0x20; codec i32+0x10 +
   i32+0x14 + bool-norm byte+0x18, wire 9B, end +0x19) -- do not merge.
   Stamp census 0x6d this session: exactly 4 hits {0x14022a747 s2c
   factory, 0x14022f028 s2c inline maker, 0x140236b88 c2s factory,
   0x140775007 c2s inline} -- all real stamps, no FP. Prior F types row
   pw_f_c2s_request_update_fishing_lure (TYPES-F.h:2529) stands; this
   block adds the case6d + s2c-animaldragging + upsert-node views. */
struct pw_f_c2s_case6d_payload {
    void* vtable;               /* +0x00 vt 0x140afa5b8 (stamp 0x6d @0x140236b88, update_fishing_lure request) */
    uint64_t subtype;           /* +0x08 0x6d */
    int32_t key10;              /* +0x10 serializer i32 @0x140234b87; host edx @0x14085e3e7 -> upsert ebp node+0x1c */
    int32_t key14;              /* +0x14 serializer i32 @0x140234bb9; host r8d @0x14085e3e3 -> upsert esi node+0x20 */
    int32_t key18;              /* +0x18 serializer i32 @0x140234beb; host r9d @0x14085e3df -> upsert edi node+0x24 */
    uint32_t pad1c;             /* +0x1c 4B object hole (serializer stores the block @+0x20 -- no store @+0x1c) */
    uint8_t block20_raw[24];    /* +0x20 24B {movups @+0x20, movsd @+0x30} -- one rem>=0x18 guard @0x140234c0c; host stack copy to [rbp+0x1000] as stack20 arg5 */
};
struct pw_f_s2c_case6d_payload {
    void* vtable;               /* +0x00 vt 0x140b65a90 (stamp 0x6d @0x14022a747, set_animal_dragging event) */
    uint64_t subtype;           /* +0x08 0x6d */
    int32_t field10;            /* +0x10 serializer i32 @0x140221199 (shared 6-home body) */
    int32_t field14;            /* +0x14 serializer i32 @0x1402211ce */
    uint8_t flag18;             /* +0x18 bool-norm byte @0x1402211f1-220 (cmp $1 sete both arms); wire end +0x19 <= alloc 0x20 */
};
struct pw_f_tile6f8_upsert_node {
    uint64_t block00;           /* +0x00 arg5[0] @0x14058fe0a (24B stage from [rbp+0x1000]) */
    uint64_t block08;           /* +0x08 arg5[8] @0x14058fe11 */
    uint64_t block10;           /* +0x10 arg5[16] @0x14058fe22 */
    uint8_t reserved18;         /* +0x18 byte=0 @0x14058fe26 */
    int32_t key1c;              /* +0x1c = edx/ev+0x10 @0x14058fdfe (probe ANY-match @0x14058fd83) */
    int32_t key20;              /* +0x20 = r8d/ev+0x14 @0x14058fe19 (probe @0x14058fd88) */
    int32_t key24;              /* +0x24 = r9d/ev+0x18 @0x14058fe2b (probe @0x14058fd8d) */
    int32_t tag28;              /* +0x28 = 0x5a (90) @0x14058fe2f */
};
/* session261 (2026-12-10): C2S 0x6e hook_fish request (host case
   @0x14085e3f4, JT idx109) + S2C 0xb4 hook_fish event (builder
   0x1402315e0 fan-out). C2S vt 0x140b77ce0 COL 0x140bf0d20 TD
   0x140cd8d58 .?AUc_client_to_server_request_hook_fish@@ slot0
   0x140226400 (pefile decode this session; NO .pdata owner; qword=3
   @0x140b14710 vehicle_weapon_detonate + @0x140b567e8 attach_to_scope
   + @0x140b77ce0 hook_fish census this session -- SHARED 3-home body,
   CONFLICTS.md:519 E-vs-F/I row stands, do NOT cite as three
   functions; vt slot1 qword = 0x6c6a5f63 ASCII class-junk -- single-
   entry vt, do NOT walk slot1+). Factory @0x140236bc7 (owner
   0x140234dd0-0x140236ec8 pefile): alloc 0x28 @0x140236bb3, stamp
   movq $0x6e,0x8(rax) @0x140236bc7, vt @0x140236bcf, zeroes
   [obj+0x10]/[obj+0x18] qwords + [obj+0x20] dword @0x140236bd9-be1
   (the 5-dword payload 0x10..0x20 zeroed as 2 qwords + 1 dword).
   Serializer slot0 0x140226400 FULL re-walk this session (s192 body
   re-verified): stream-mode r/w offset order, 5x i32 with per-field
   >=4 rem guards (@0x14022640c/41d ev+0x10, @0x14022643e ev+0x14,
   @0x140226470 ev+0x18, @0x1402264a2 ev+0x1c, @0x1402264ce ev+0x20);
   header-named reads via stream+0x10 rem / stream+0x8 cursor /
   stream+0x14 mode. Wire past header = 20B (5x4), end +0x24 <= alloc
   0x28. (Registry-seq note: s191/s192 "109(0x38)/110(0x28)" are
   DECIMAL sequence numbers; wire 0x6e is seq-110 alloc 0x28 here;
   wire 0x6d seq-109 alloc 0x38 is update_fishing_lure vt
   0x140afa5b8 s260 -- do not cite seq as wire type.)
   Host case @0x14085e3f4-0x14085e4ac (JT idx109 -> 0x14085e3f4
   pefile decode this session; dispatcher .pdata
   0x140855e20-0x14085e91c single owner): peer-pair
   0x1408afea0(lea[rdi+0x1c0],lea[rbp+0x6a0]) @0x14085e402 +
   0x1408afe90(lea[rdi+0x1c0],lea[rbp+0xb70]) @0x14085e415 (E8=191
   each census s260, sighted here); empty-test 0x14089d1c0
   @0x14085e428 je loop-tail 0x14085d772 @0x14085e42f (BEFORE any
   spawn -- s249 0x5e shape). Per-peer loop @0x14085e440:
   0x1408af590 @0x14085e447 -> peer=[rax]; rbx=[peer+0x108]
   @0x14085e44f; matrix4x4-init 0x1401778a0(lea[rbp+0x1258])
   @0x14085e45d (E8=90 census this session, NO .pdata; H owns
   SYMBOLS-H matrix4x4_identity_init -- sighted only) -> stack30
   (rax) @0x14085e462; [rsi+0x20]->stack28 @0x14085e467-46a;
   [rsi+0x1c]->stack20 @0x14085e46e-471; r9d=[rsi+0x18] FULL
   @0x14085e475; r8d=[rsi+0x14] FULL @0x14085e479; edx=[rsi+0x10]
   FULL @0x14085e47d; rcx=lea[rbx+0x18] @0x14085e480 ->
   builder 0x1402315e0 @0x14085e484 (E8=3 census this session:
   @0x140519a41/@0x140519ade + @0x14085e484; only the host-case
   site walked here -- other two sighted, NOT walked). Frame
   advance 0x14089d1e0/0x14089d1c0 @0x14085e490/a3 loop
   @0x14085e440; exit jmp loop-tail 0x14085d772 @0x14085e4ac.
   NO [peer+0xa0] banned test (own grep=0), NO sender-match
   compare, NO [r13+0x10] envelope read, NO record lookup, NO
   0x140296910/0x1401e7ce0/0x1401e7d70 (own grep=0 in case +
   builder + both serializers). Builder 0x1402315e0 FULL body
   this session (.pdata 0x1402315e0-0x14023171f pefile true
   entry; ret @0x14023171e, int3 pad to @0x140231720 sibling):
   alloc 0x68 @0x140231603-08, stamp movq $0xb4,0x8(rax)
   @0x140231610, vt 0x140ba4b90 @0x14023161a-621 (COL
   0x140bf0320 TD 0x140ccdc88 .?AUc_server_to_client_event_hook_fish@@
   slot0 0x1402287d0 pefile this session); zero-first
   [obj+0x10]/[obj+0x18] qwords + [obj+0x20] dword
   @0x140231624-62c; then INLINE 4x4 identity fill at obj+0x24
   (1.0f qwords/dword @0x140231634/642/651/660, zeros elsewhere
   @0x14023163b-65d -- same stamp pattern as 0x1401778a0, inlined,
   NOT a call); then [obj+0x10]=edx (ebx) @0x140231667,
   [obj+0x14]=edi (r8d) @0x14023166b, [obj+0x18]=esi (r9d)
   @0x14023166f, [obj+0x1c]=stack20 @0x140231673-77,
   [obj+0x20]=stack28 @0x14023167b-7f; then 64B block copy
   src=arg5 (stack30 at rsp+0x80: r8=[rsp+0x80]-rcx
   @0x140231683-8b) into obj+0x24: outer 4x4 dword loop @0x1402316a0
   (edx=4) + inner 4x dword loop @0x1402316b0 -- 16 dwords
   verbatim (the builder's own identity pre-fill is OVERWRITTEN
   by the copy; host passes a fresh identity temp per peer, so
   wire block is identity in practice -- shape only, no defect
   minted); ring-push into rcx {items@+0,cap@+8,head@+0xc,
   count@+0x10}: grow 0x1408e2260 @0x1402316e4 when count==cap
   (cmp @0x1402316ce-d1, min 0x20 cmovb @0x1402316dc-de),
   div-insert @0x140231701, store @0x140231707. S2C serializer
   slot0 0x1402287d0 FULL body this session (NO .pdata; qword=1
   (@0x140ba4b90) census this session): stream-mode r/w offset
   order -- 5x i32 (ev+0x10/14/18/1c/20, per-field >=4 guards
   @0x1402287e1/814/847/87a/8a6) then 64B block tail: rdx=ev+0x24
   @0x1402288d0, jmp 0x140188b50 @0x1402288d7 (E9=2 census: this
   + @0x1409117b6 bin-settings mode1 leg -- sighted only; helper
   needs rem>=0x40 else silent no-op per E SYMBOLS-E net_stream_block_copy_40
   -- wire truncation shape recorded, no defect minted). Wire
   past header = 84B (5x4+64), end +0x64 <= alloc 0x68 (4B tail
   pad). Field exposure: C2S keys are 5 FULL dwords forwarded
   verbatim into every peer's outbound S2C-0xb4 object; the 64B
   matrix is host-synthesized identity (never client-sent) --
   recorded so the 84B S2C wire is not mistaken for client input.
   Prior F types rows pw_f_c2s_request_hook_fish (TYPES-F.h:2537)
   and pw_f_s2c_hook_fish (TYPES-F.h:2596: 0x10/0x14/0x18 only)
   and pw_f_c2s_hook192 (:4985) stand; this block adds the
   complete 5-key + 64B views (s2c row above extends to +0x20 +
   block24 -- cite this block for 0x6e/0xb4 offsets). */
struct pw_f_c2s_case6e_payload {
    void* vtable;               /* +0x00 vt 0x140b77ce0 (stamp 0x6e @0x140236bc7, hook_fish request) */
    uint64_t subtype;           /* +0x08 0x6e */
    int32_t key10;              /* +0x10 serializer i32 @0x140226417; host edx @0x14085e47d -> builder ebx -> s2c +0x10 */
    int32_t key14;              /* +0x14 serializer i32 @0x140226449; host r8d @0x14085e479 -> builder edi -> s2c +0x14 */
    int32_t key18;              /* +0x18 serializer i32 @0x14022647b; host r9d @0x14085e475 -> builder esi -> s2c +0x18 */
    int32_t key1c;              /* +0x1c serializer i32 @0x1402264ad; host stack20 @0x14085e46e -> builder -> s2c +0x1c */
    int32_t key20;              /* +0x20 serializer i32 @0x1402264df; host stack28 @0x14085e467 -> builder -> s2c +0x20 */
};
struct pw_f_s2c_caseb4_payload {
    void* vtable;               /* +0x00 vt 0x140ba4b90 (stamp 0xb4 @0x140231610, hook_fish event) */
    uint64_t subtype;           /* +0x08 0xb4 */
    int32_t key10;              /* +0x10 serializer i32 @0x1402287ec; builder edx @0x140231667 */
    int32_t key14;              /* +0x14 serializer i32 @0x14022881f; builder r8d @0x14023166b */
    int32_t key18;              /* +0x18 serializer i32 @0x140228852; builder r9d @0x14023166f */
    int32_t key1c;              /* +0x1c serializer i32 @0x140228885; builder stack20 @0x140231677 */
    int32_t key20;              /* +0x20 serializer i32 @0x1402288b8; builder stack28 @0x14023167f */
    uint8_t block24_raw[64];    /* +0x24 64B 4x4 matrix (builder identity pre-fill @0x140231634-660 overwritten by arg5 copy @0x1402316b0-be; wire via tail-jmp 0x140188b50 @0x1402288d7, end +0x64 <= alloc 0x68) */
};
/* session262 -- C2S 0x6f snap_rope pair; complete-offset views
   (supersedes s192-era pw_f_c2s_request_snap_rope / pw_f_s2c_snap_rope
    shorthand only in that those rows are re-verified with wire tails;
    do not delete the older rows -- append-only history) */
typedef struct pw_f_c2s_case6f_payload {
    void* vtable;              /* +0x00 vt 0x140b5dec8 slot0 0x140234c60 */
    uint64_t subtype;          /* +0x08 = 0x6f (alloc 0x28) */
    int32_t id10;              /* +0x10 -> builder r8d @0x14085e538 + lookup edx @0x14085e57a */
    int32_t id14;              /* +0x14 -> builder r9d @0x14085e534 + bound edx @0x14085e5c1 */
    int32_t id18;              /* +0x18 low dword of 12B pair -> stack a10 @0x14085e4ff-04 (movsd) */
    int32_t id1c;              /* +0x1c high dword of pair low half */
    int32_t id20;              /* +0x20 -> stack a18 dword @0x14085e50c-0f (pair tail) */
    uint8_t  b24;              /* +0x24 bool-byte -> stack28 @0x14085e524 + local-apply gate @0x14085e569 */
    uint8_t  pad25[3];         /* +0x25..+0x27 tail pad to alloc 0x28 */
} pw_f_c2s_case6f_payload;
typedef struct pw_f_s2c_caseb8_payload {
    void* vtable;              /* +0x00 vt 0x140b06640 slot0 0x140226bd0 */
    uint64_t subtype;          /* +0x08 = 0xb8 (alloc 0x30) */
    uint16_t peer10;           /* +0x10 (u16) = envelope sender (u16)[r13+0x10] @0x14085e53c -> builder edx */
    uint16_t pad12;            /* +0x12 pad (factory zero @0x140231485 cx store) */
    int32_t id14;              /* +0x14 = req[+0x10] @0x14085e538 -> builder r8d */
    int32_t id18;              /* +0x18 = req[+0x14] @0x14085e534 -> builder r9d */
    int32_t id1c;              /* +0x1c = pair qword low  (from stack pair [rax] @0x1402314ac-b0) */
    int32_t id20;              /* +0x20 = pair qword high (same copy) */
    int32_t id24;              /* +0x24 = pair dword [rax+8] @0x1402314b6-b9 */
    uint8_t  b28;              /* +0x28 bool-byte = req[+0x24] @0x14085e520 -> builder stack28 */
    uint8_t  pad29[7];         /* +0x29..+0x2f tail pad to alloc 0x30 */
} pw_f_s2c_caseb8_payload;
/* session263 -- C2S 0x70 load_fish / S2C 0xc2 load_fish pair; complete-offset views
   (supersedes s192-era pw_f_c2s_request_load_fish shorthand only in that those rows
    are re-verified with item-sub + tail pads; do not delete the older rows --
    append-only history. C2S slot0 0x140233ea0 is SHARED 3-home
    (load_coal/reload_ammo_belt/load_fish); S2C slot0 0x140225610 is SHARED 3-home
    (reload_ammo_belt/load_coal/load_fish S2C vts).) */
typedef struct pw_f_c2s_case70_payload {
    void* vtable;              /* +0x00 vt 0x140b5c5d8 slot0 0x140233ea0 (shared) */
    uint64_t subtype;          /* +0x08 = 0x70 (alloc 0x48) */
    int32_t id10;              /* +0x10 -> maker r8d @0x14085e6b4 */
    int32_t id14;              /* +0x14 -> maker r9d @0x14085e6b0 */
    int32_t id18;              /* +0x18 low dword of 12B pair -> stack a20 @0x14085e66f (movsd) */
    int32_t id1c;              /* +0x1c high dword of pair low half */
    int32_t id20;              /* +0x20 -> stack a28 dword @0x14085e67c (pair tail) */
    int32_t id24;              /* +0x24 -> stack28 dword @0x14085e69d */
    uint8_t  itemsub28[0x19];  /* +0x28 item-sub 0x14021d3f0 block (i32@+0/+4/+8, bool@+0xc, i32@+0xd unaligned, i32@+0x10, bool@+0x18) -> builder vec24 source ev+0x28 (28B copy incl 3B gap) */
    uint8_t  pad41[3];         /* +0x41..+0x43 gap (factory zero) */
    uint8_t  b44;              /* +0x44 bool -> stack38 byte @0x14085e690 */
    uint8_t  pad45[3];         /* +0x45..+0x47 tail pad to alloc 0x48 */
} pw_f_c2s_case70_payload;
typedef struct pw_f_s2c_casec2_payload {
    void* vtable;              /* +0x00 vt 0x140b6e838 slot0 0x140225610 (shared) */
    uint64_t subtype;          /* +0x08 = 0xc2 (alloc 0x50) */
    uint16_t peer10;           /* +0x10 (u16) = envelope sender (u16)[r13+0x10] @0x14085e6b8 */
    uint16_t pad12;            /* +0x12 pad (builder zero word @0x140231835) */
    int32_t id14;              /* +0x14 = req[+0x10] @0x14085e6b4 */
    int32_t id18;              /* +0x18 = req[+0x14] @0x14085e6b0 */
    int32_t id1c;              /* +0x1c = pair qword low  (stack pair [rax] @0x140231879-7d) */
    int32_t id20;              /* +0x20 = pair qword high (same copy) */
    int32_t id24;              /* +0x24 = pair dword [rax+8] @0x140231883-86 */
    int32_t id28;              /* +0x28 = req[+0x24] stack28 @0x14023188a-8e */
    uint8_t  itemsub2c[0x19];  /* +0x2c item-sub block via 0x14021d3f0 @0x140225778 (builder vec24 28B copy @+0x2c..+0x48 aliases it) */
    uint8_t  pad45[3];         /* +0x45..+0x47 gap */
    uint8_t  b48;              /* +0x48 bool = req[+0x44] @0x14085e690 -> builder stack38 */
    uint8_t  pad49[7];         /* +0x49..+0x4f tail pad to alloc 0x50 */
} pw_f_s2c_casec2_payload;

/* session264 -- S2C 0xb6 offset_vehicle / 0xb7 offset_object pair; complete-offset
   views (F _f lane; slot0 0x1402201c0 is SHARED 2-home: vt 0x140b85828 offset_vehicle
   + vt 0x140b10158 offset_object; factories 0x1408f92a0/0x1408f9350 are E-lane --
   sighted census only this session, do not cite as F functions).) */
typedef struct pw_f_s2c_caseb6_payload {
    void* vtable;              /* +0x00 vt 0x140b85828 slot0 0x1402201c0 (shared) */
    uint64_t subtype;          /* +0x08 = 0xb6 (alloc 0x98) */
    int32_t id10;              /* +0x10 -> receiver r9d @0x140867023 (vehicle-ring scan key) */
    uint32_t pad14;            /* +0x14 pad (builder zero @0x14022d8a3) */
    double mat18[16];          /* +0x18..+0x97 16x f64 matrix (builder identity pre-fill, overwritten by caller copy); serializer tail-jmps to 0x140188bb0 @0x1402201fb */
} pw_f_s2c_caseb6_payload;
typedef struct pw_f_s2c_caseb7_payload {
    void* vtable;              /* +0x00 vt 0x140b10158 slot0 0x1402201c0 (shared) */
    uint64_t subtype;          /* +0x08 = 0xb7 (alloc 0x98) */
    int32_t id10;              /* +0x10 -> receiver r9d @0x140867064 (object-ring binary-search key) */
    uint32_t pad14;            /* +0x14 pad (builder zero @0x14022d9c3) */
    double mat18[16];          /* +0x18..+0x97 16x f64 matrix (same shared serializer) */
} pw_f_s2c_caseb7_payload;

/* session265 -- S2C 0xb8 snap_rope receiver apply args (0x140783e30);
   complete-offset view of the case->callee stack frame. The S2C 0xb8
   object layout itself is pw_f_s2c_caseb8_payload (session262 block). */
typedef struct pw_f_s2c_snap_rope_key12 {
    double lo;                 /* key +0x00 = ev+0x1c qword (movsd @0x14086707d) */
    int32_t hi;                /* key +0x08 = ev+0x24 dword (mov @0x14086708a) */
} pw_f_s2c_snap_rope_key12;
typedef struct pw_f_s2c_snap_rope_apply_args {
    void* sim38_rcx;           /* rcx = lea[sim+0x38] @0x140867093-9a */
    void* aux_rdx;             /* rdx = r15 (dispatcher r8) @0x1408670c8 */
    uint16_t peer_r8d;         /* r8d = (u16)ev+0x10 @0x1408670c2 (envelope, forwarded only) */
    uint16_t pad_r8;           /* r8d high half (movzwl zero-extends) */
    int32_t vehicle_r9d;       /* r9d = ev+0x14 FULL @0x1408670bd (ring-4cb0 key [elem+0x4]) */
    int32_t index_stack20;     /* stack20 [rsp+0x60 in callee] = ev+0x18 @0x1408670b4 (unsigned bound < count) */
    pw_f_s2c_snap_rope_key12 key_stack28; /* stack28 [rsp+0x68] = frame staging @0x14086707d-8d */
    uint8_t bool_stack30;      /* stack30 byte [rsp+0x70] = ev+0x28 @0x14086709e-a4 (0 skips stamp) */
    uint8_t pad_stack31[7];
} pw_f_s2c_snap_rope_apply_args;

/* session266 -- S2C 0xb9 create_rope wire object + receiver-side rope record;
   complete-offset views (F _f lane; slot0 0x140226fb0 E-claimed exchange
   SYMBOLS-E:1093 -- F addendum only, re-walked here for the receiver pin;
   ctor 0x140534700 .pdata ..0x140534818 sighted heads only beyond the
   walked init stores; ring push 0x1408f4750 CONFLICTS.md:1694 C/D/E/J/K
   -- sighted call only, no settlement). The 0x148 record is the RECEIVER's
   local rope object, NOT the wire object (alloc 0x40). */
typedef struct pw_f_s2c_caseb9_payload {
    void* vtable;              /* +0x00 vt 0x140b06fc8 slot0 0x140226fb0 (pefile s266) */
    uint64_t subtype;          /* +0x08 = 0xb9 (alloc 0x40) */
    int32_t id10;              /* +0x10 -> rec+0xd0 @0x14086712b */
    int32_t id14;              /* +0x14 -> rec+0xd4 @0x140867141 */
    int32_t id18;              /* +0x18 -> rec+0xd8 movsd @0x140867159 (pair low, 8B lane) */
    int32_t id1c;              /* +0x1c pair high (serializer i32 lane; receiver copies +0x18 qword) */
    int32_t id20;              /* +0x20 -> rec+0xe0 @0x140867166 */
    int32_t id24;              /* +0x24 -> rec+0x108 @0x140867136 */
    int32_t id28;              /* +0x28 -> rec+0x10c @0x14086714c */
    int32_t id2c;              /* +0x2c -> rec+0x110 movsd @0x140867173 (pair low) */
    int32_t id30;              /* +0x30 pair high (serializer i32 lane) */
    int32_t id34;              /* +0x34 -> rec+0x118 @0x140867180 */
    int32_t id38;              /* +0x38 -> rec+0x78 @0x14086718b (float bits downstream) */
    uint8_t b3c;               /* +0x3c bool -> rec+0x7d @0x140867198 */
    uint8_t b3d;               /* +0x3d bool -> rec+0x7e @0x1408671a1 */
    uint8_t b3e;               /* +0x3e bool -> rec+0x7f @0x1408671aa */
    uint8_t b3f;               /* +0x3f bool -> rec+0x80 @0x1408671b3 */
} pw_f_s2c_caseb9_payload;
typedef struct pw_f_s2c_rope_rec148_fields {
    void* vtable;              /* +0x00 (ctor zero @0x140534707 -- no vt store in walked head) */
    uint8_t pad08[0x70];       /* +0x08..+0x77 (ctor zero fills @0x14053470a-738) */
    int32_t f78;               /* +0x78 = ev+0x38 @0x14086718b */
    uint8_t f7c;               /* +0x7c = 0 @0x14086718e */
    uint8_t f7d;               /* +0x7d = ev+0x3c @0x140867198 */
    uint8_t f7e;               /* +0x7e = ev+0x3d @0x1408671a1 */
    uint8_t f7f;               /* +0x7f = ev+0x3e @0x1408671aa */
    uint8_t f80;               /* +0x80 = ev+0x3f @0x1408671b3 (ctor zero @0x140534744 overwritten) */
    uint8_t pad81[3];          /* +0x81..+0x83 */
    float f84_035f;            /* +0x84 ctor 0x3eb33333 = 0.35f @0x14053474a */
    uint64_t f88_10;           /* +0x88 ctor movq 0x41200000 @0x140534754 (low dword 10.0f, high zero) */
    uint8_t pad90[0x40];       /* +0x90..+0xcf ctor zero */
    int32_t fd0;               /* +0xd0 = ev+0x10 @0x14086712b */
    int32_t fd4;               /* +0xd4 = ev+0x14 @0x140867141 */
    double fd8;                /* +0xd8 = ev+0x18 qword @0x140867159 */
    int32_t fe0;               /* +0xe0 = ev+0x20 @0x140867166 */
    uint8_t pad_e4[0x20];      /* +0xe4..+0x103 pad (+0x104..0x107 unwalked) */
    uint8_t pad104[4];
    int32_t f108;              /* +0x108 = ev+0x24 @0x140867136 */
    int32_t f10c;              /* +0x10c = ev+0x28 @0x14086714c */
    double f110;               /* +0x110 = ev+0x2c qword @0x140867173 */
    int32_t f118;              /* +0x118 = ev+0x34 @0x140867180 (rbx leg -- same object) */
    uint8_t pad11c[0x20];      /* +0x11c..+0x13b */
    uint8_t pad13c[4];
    uint8_t f140;              /* +0x140 = 1 @0x14086711f */
    uint8_t pad141[7];         /* +0x141..+0x147 tail pad to alloc 0x148 */
} pw_f_s2c_rope_rec148_fields;
typedef struct pw_f_s2c_create_rope_bounds {
    double lo;                 /* +0x00 = -50000.0 @0x140bb5408 (xmm3 @0x1408671f6) */
    double hi;                 /* +0x08 = 50000.0 @0x140bb4a10 (xmm10, dispatcher @0x14085f7a4) */
    double mid;                /* +0x10 = -1000.0 @0x140bb5378 (xmm2 @0x1408671fe) */
    double wide;               /* +0x18 = 1000.0 @0x140bb4938 (xmm2 @0x1408671cf) */
} pw_f_s2c_create_rope_bounds;

/* session267 -- S2C 0xba sync_rope wire object + receiver lookup keys;
   complete-offset views (F _f lane; slot0 0x140226d80 E-claimed exchange
   SYMBOLS-E:1092 -- F addendum only, re-walked here for the receiver pin;
   lookup 0x14052b130 E-claimed paired-find SYMBOLS-E:636 -- sighted full
   body here, F owns only the 0xba receiver semantics, no settlement;
   ring get 0x1408bac00 NO-.pdata gap head only -- no settlement;
   abs helper 0x140173fd0 NO-.pdata stub -- no settlement;
   queue push 0x1401a8140 .pdata head only -- sighted call, no settlement).
   The lookup key fields land on the RECEIVER's local 0x148 rope record
   (+0xd0..+0x118 per session266), NOT on the wire object (alloc 0x40). */
typedef struct pw_f_s2c_caseba_payload {
    void* vtable;              /* +0x00 vt 0x140b0c000 slot0 0x140226d80 (pefile s267) */
    uint64_t subtype;          /* +0x08 = 0xba (alloc 0x40, factory @0x1408fa110) */
    int32_t id10;              /* +0x10 -> lookup edx @0x1408672ad; rec+0xd0 match @0x14052b18c */
    int32_t id14;              /* +0x14 -> lookup r9d @0x1408672a3; rec+0xd4 match @0x14052b19d */
    int32_t id18;              /* +0x18 rec+0xd8 pair-low match @0x14052b1b4 (lookup stack28) */
    int32_t id1c;              /* +0x1c rec+0xdc match @0x14052b1be (pair-high) */
    int32_t id20;              /* +0x20 rec+0xe0 match @0x14052b1c9 */
    int32_t id24;              /* +0x24 -> lookup r8d @0x1408672a8; rec+0x108 match @0x14052b195 */
    int32_t id28;              /* +0x28 -> lookup stack20 @0x14086729f; rec+0x10c match @0x14052b1a6 */
    int32_t id2c;              /* +0x2c rec+0x110 pair-low match @0x14052b1d4 (lookup stack30) */
    int32_t id30;              /* +0x30 rec+0x114 match @0x14052b1df (pair-high) */
    int32_t id34;              /* +0x34 rec+0x118 match @0x14052b1eb */
    float f38;                 /* +0x38 delta-threshold lane -> rec+0x88 @0x140867309 (float, ungated finite) */
    uint32_t tail3c;           /* +0x3c alloc tail (serializer end +0x3c; factory zero) */
} pw_f_s2c_caseba_payload;
typedef struct pw_f_s2c_caseba_lookup_frame {
    int32_t key_a_lo;          /* +0x00 stack28 triple [0] = ev+0x18 (rec+0xd8) @0x140867270 */
    int32_t key_a_mid;         /* +0x04 stack28 triple [1] = ev+0x1c (rec+0xdc) */
    int32_t key_a_hi;          /* +0x08 stack28 triple [2] = ev+0x20 (rec+0xe0) @0x14086727c */
    int32_t key_b_lo;          /* +0x0c stack30 triple [0] = ev+0x2c (rec+0x110) @0x140867255 */
    int32_t key_b_mid;         /* +0x10 stack30 triple [1] = ev+0x30 (rec+0x114) */
    int32_t key_b_hi;          /* +0x14 stack30 triple [2] = ev+0x34 (rec+0x118) @0x140867262 */
} pw_f_s2c_caseba_lookup_frame;
/* session268 -- S2C 0xbb destroy_rope wire object + receiver erase identities;
   complete-offset views (F _f lane; slot0 0x1402273b0 E-claimed exchange
   SYMBOLS-E:1092-family (E s96) -- F addendum only, re-walked here for the
   receiver pin; erase 0x14052b230 E-claimed SYMBOLS-E:636-family -- sighted
   full body here, F owns only the 0xbb receiver semantics, no settlement;
   teardown 0x14052ebf0 E8 sole to erase -- head/full walked here, no settlement;
   reset 0x14051ce20 .pdata sole caller -- full body walked, no settlement;
   remove-at 0x1408bb260 A/G-claimed -- sighted full, no settlement;
   ring get 0x1408bac00 NO-.pdata gap head only -- no settlement;
   ring push 0x1408f4750 head only -- sighted call, no settlement).
   The lookup key fields land on the RECEIVER's local 0x148 rope record
   (+0xd0..+0x118 per session266), NOT on the wire object (alloc 0x40).
   Key-lane layout is identical to session267 caseba (same 10-lane
   lookup); only ev+0x38 differs (bool byte here vs f32 lane on 0xba). */
typedef struct pw_f_s2c_casebb_payload {
    void* vtable;              /* +0x00 vt 0x140b8a218 slot0 0x1402273b0 (pefile s268) */
    uint64_t subtype;          /* +0x08 = 0xbb (alloc 0x40, factory @0x1408fa180) */
    int32_t id10;              /* +0x10 -> lookup edx @0x140867396; rec+0xd0 match @0x14052b18c */
    int32_t id14;              /* +0x14 -> lookup r9d @0x14086738c; rec+0xd4 match @0x14052b19d */
    int32_t id18;              /* +0x18 rec+0xd8 pair-low match @0x14052b1b4 (lookup stack28) */
    int32_t id1c;              /* +0x1c rec+0xdc match @0x14052b1be (pair-high) */
    int32_t id20;              /* +0x20 rec+0xe0 match @0x14052b1c9 */
    int32_t id24;              /* +0x24 -> lookup r8d @0x140867391; rec+0x108 match @0x14052b195 */
    int32_t id28;              /* +0x28 -> lookup stack20 @0x140867388; rec+0x10c match @0x14052b1a6 */
    int32_t id2c;              /* +0x2c rec+0x110 pair-low match @0x14052b1d4 (lookup stack30) */
    int32_t id30;              /* +0x30 rec+0x114 match @0x14052b1df (pair-high) */
    int32_t id34;              /* +0x34 rec+0x118 match @0x14052b1eb */
    uint8_t flag38;            /* +0x38 sete-normalized bool -> erase branch @0x1408673ab (neq 0 = erase leg) */
    uint8_t pad39[3];          /* +0x39..+0x3b alloc tail (serializer end +0x39; factory zero) */
    uint32_t tail3c;           /* +0x3c alloc tail (factory zero qword @+0x38 covers +0x38..+0x3f) */
} pw_f_s2c_casebb_payload;
typedef struct pw_f_s2c_casebb_rope_dual_ring {
    uint64_t _pad00;           /* +0x00 (ring block header -- buf/cap/head/count at +0x08..+0x1f) */
    struct {
        void* buf;             /* +0x08 ring-A buf [rcx+8] @0x14052b265 */
        uint32_t cap;          /* +0x10 ring-A cap @0x14052b262 */
        uint32_t head;         /* +0x14 ring-A head @0x14052b268 */
        uint32_t count;        /* +0x18 ring-A count @0x14052b255 */
        uint32_t _pad1c;       /* +0x1c */
    } ring_a;                  /* +0x08 ring-A (lookup ring @+0x62c0 world offset) */
    struct {
        void* buf;             /* +0x20 ring-B buf [rcx+0x20]=[rsi] @0x14052b2a2 */
        uint32_t cap;          /* +0x28 ring-B cap @0x14052b29e */
        uint32_t head;         /* +0x2c ring-B head @0x14052b2a5 */
        uint32_t count;        /* +0x30 ring-B count @0x14052b28d */
        uint32_t _pad34;       /* +0x34 */
    } ring_b;                  /* +0x20 ring-B (sibling ring @+0x62c8 world offset) */
} pw_f_s2c_casebb_rope_dual_ring;
/* session269 -- S2C 0xbc create_net wire object + receiver record fields;
   complete-offset views (F _f lane; slot0 0x140227630 E-claimed exchange
   SYMBOLS-E:1095 -- F addendum only, re-walked here for the receiver pin
   (SHARED body qword=2 @create_net vt + @net_release vt, do NOT cite as
   two functions); ctor 0x140534820 NO prior SYMBOLS row -- F-minted
   FULL body walked here, no settlement; ring push 0x1408f4750 head only
   -- sighted call, no settlement; 0x30B dest copy shape 0x140193030
   head only -- sighted call, no settlement).
   The wire fields land on the RECEIVER's local 0x1498 net record
   (+0x50..+0x110 per the case), NOT on the wire object (alloc 0x60).
   Serializer exchanges 20x i32 (+0x10..+0x5c); the case reads them as
   dwords + movsd qwords (ev+0x18 covers +0x18/+0x1c, +0x2c covers
   +0x2c/+0x30, +0x40 covers +0x40/+0x44, +0x54 covers +0x54/+0x58);
   misaligned qwords are modelled as dword halves (C alignment). */
typedef struct pw_f_s2c_casebc_payload {
    void* vtable;              /* +0x00 vt 0x140b7a9a8 slot0 0x140227630 (pefile s269) */
    uint64_t subtype;          /* +0x08 = 0xbc (alloc 0x60, factory @0x1408fa1f0) */
    int32_t id10;              /* +0x10 -> rec+0x50 @0x1408674d4 */
    int32_t id14;              /* +0x14 -> rec+0x54 @0x1408674dc */
    int32_t lo18;              /* +0x18 movsd low -> rec+0x58 qword @0x1408674e6 (covers +0x18/+0x1c) */
    int32_t hi18;              /* +0x1c movsd high -> rec+0x5c */
    int32_t id20;              /* +0x20 -> rec+0x60 @0x1408674f0 */
    int32_t id24;              /* +0x24 -> rec+0x88 @0x1408674ff (NOTE gap: rec+0x64..+0x87 untouched by case) */
    int32_t id28;              /* +0x28 -> rec+0x8c @0x14086750a */
    int32_t lo2c;              /* +0x2c movsd low -> rec+0x90 qword @0x140867517 (covers +0x2c/+0x30) */
    int32_t hi30;              /* +0x30 movsd high -> rec+0x94 */
    int32_t id34;              /* +0x34 -> rec+0x98 @0x140867524 */
    int32_t id38;              /* +0x38 -> rec+0xc0 @0x140867536 (NOTE gap: rec+0x9c..+0xbf untouched) */
    int32_t id3c;              /* +0x3c -> rec+0xc4 @0x140867541 */
    double vec40;              /* +0x40 movsd -> rec+0xc8 @0x14086754e (covers +0x40/+0x44; aligned) */
    int32_t id48;              /* +0x48 -> rec+0xd0 @0x14086755b */
    int32_t id4c;              /* +0x4c -> rec+0xf8 @0x14086756d (NOTE gap: rec+0xd4..+0xf7 untouched) */
    int32_t id50;              /* +0x50 -> rec+0xfc @0x140867578 */
    int32_t lo54;              /* +0x54 movsd low -> rec+0x100 qword @0x140867585 (covers +0x54/+0x58) */
    int32_t hi58;              /* +0x58 movsd high -> rec+0x104 */
    int32_t id5c;              /* +0x5c -> rec+0x108 @0x140867592 (serializer end +0x60 == alloc) */
} pw_f_s2c_casebc_payload;
typedef struct pw_f_s2c_casenet_rec1498_fields {
    uint8_t pad00[0x50];       /* +0x00..+0x4f (ctor-zero/ctor-tail region, see session269 finding 3) */
    int32_t f50;               /* +0x50 = ev+0x10 @0x1408674d4 */
    int32_t f54;               /* +0x54 = ev+0x14 @0x1408674dc */
    double f58;                /* +0x58 = ev+0x18 qword @0x1408674e6 */
    int32_t f60;               /* +0x60 = ev+0x20 @0x1408674f0 */
    void* f68;                 /* +0x68 = rdi==0 @0x1408674cb (dispatcher edi=0 @0x14085f755) */
    uint8_t pad70[0x18];       /* +0x70..+0x87 (untouched by case) */
    int32_t f88;               /* +0x88 = ev+0x24 @0x1408674ff */
    int32_t f8c;               /* +0x8c = ev+0x28 @0x14086750a */
    double f90;                /* +0x90 = ev+0x2c qword @0x140867517 */
    int32_t f98;               /* +0x98 = ev+0x34 @0x140867524 */
    void* fa0;                 /* +0xa0 = rdi==0 @0x1408674f3 */
    uint8_t pad_a8[0x18];      /* +0xa8..+0xbf (untouched by case) */
    int32_t fc0;               /* +0xc0 = ev+0x38 @0x140867536 */
    int32_t fc4;               /* +0xc4 = ev+0x3c @0x140867541 */
    double fc8;                /* +0xc8 = ev+0x40 qword @0x14086754e */
    int32_t fd0;               /* +0xd0 = ev+0x48 @0x14086755b */
    void* fd8;                 /* +0xd8 = rdi==0 @0x14086752a */
    uint8_t pad_e0[0x18];      /* +0xe0..+0xf7 (untouched by case; ctor @0x140534820 has no store in +0xe0..) */
    int32_t ff8;               /* +0xf8 = ev+0x4c @0x14086756d */
    int32_t ffc;               /* +0xfc = ev+0x50 @0x140867578 */
    double f100;               /* +0x100 = ev+0x54 qword @0x140867585 */
    int32_t f108;              /* +0x108 = ev+0x5c @0x140867592 */
    void* f110;                /* +0x110 = rdi==0 @0x140867561 */
    uint8_t pad118[0x20];      /* +0x118..+0x137 */
    uint8_t pad138[4];
    uint8_t f13c_pad;          /* +0x13c pad (ctor 1.0f spans +0x140..+0x143 -- see note) */
    float f140;                /* +0x140 ctor 1.0f @0x140534872; case byte @+0x144 @0x1408674c4 is a DIFFERENT offset (record both, do not merge) */
    uint8_t pad144[4];         /* +0x144..+0x147 (ctor byte 0 @0x14053487c; case byte 1 @0x1408674c4) */
    uint8_t pad148_r[0x310];   /* +0x148..+0x457 (ctor rings @+0x198/+0xaf8 -- see session269 finding 3) */
} pw_f_s2c_casenet_rec1498_fields;
/* session270 -- S2C 0xbd sync_net wire object + receiver record fields;
   complete-offset views (F _f lane; slot0 0x140227a20 E-claimed exchange
   SYMBOLS-E:1096 -- F addendum only, re-walked here for the receiver pin
   (SHARED body qword=2 @sync_net vt 0x140b17390 + @sync_sail vt
   0x140b830c0, do NOT cite as two functions); strict finder 0x14052b370
   F-minted FULL body walked here, no settlement; delta/abs helpers
   sighted call only -- no settlement).
   Serializer exchanges 24x i32 (+0x10..+0x6c); the case reads 18 of them
   as the finder key (10 scalars + 4 verbatim triples off the wire) and
   4 of them as float deltas (ev+0x24/+0x3c/+0x54/+0x6c -> rec+0x130..);
   ev+0x68 and the ev+0x30/+0x38/+0x48/+0x50 lanes are consumed inside the
   triples (see receiver), NOT as standalone rec fields -- the 0x130 block
   is the ONLY standalone scalar write group in the case.
   Misaligned movsd qwords at ev+0x48/+0x30/+0x18/+0x60 are modelled as
   dword halves (C alignment); the case copies them as qwords so the
   halves pair exactly. */
typedef struct pw_f_s2c_casebd_payload {
    void* vtable;              /* +0x00 vt 0x140b17390 slot0 0x140227a20 (pefile s270) */
    uint64_t subtype;          /* +0x08 = 0xbd (alloc 0x70, factory @0x1408fa270) */
    int32_t key10;             /* +0x10 finder edx (plain copy @0x1408676f6) cmp rec+0x50 */
    int32_t key14;             /* +0x14 stack28 @0x1408676da cmp rec+0x54 */
    int32_t lo18;              /* +0x18 movsd low -> frame[rbp+0x2d0] -> stack48 triple[0] cmp rec+0x58 */
    int32_t hi1c;              /* +0x1c movsd high -> frame[rbp+0x2d4] triple[1] cmp rec+0x5c */
    int32_t id20;              /* +0x20 mov dword -> frame[rbp+0x2d8] triple[2] cmp rec+0x60 */
    float dt24;                /* +0x24 DELTA lane (movss @0x14086772e) -- NOT a key; rec+0x130 += gated */
    int32_t key28;             /* +0x28 r8d @0x1408676f1 cmp rec+0x88 */
    int32_t key2c;             /* +0x2c stack30 @0x1408676d1 cmp rec+0xf8 */
    int32_t lo30;              /* +0x30 movsd low -> frame[rbp+0x2c0] -> stack50 triple[0] cmp rec+0x90 */
    int32_t hi34;              /* +0x34 movsd high -> frame[rbp+0x2c4] triple[1] cmp rec+0x94 */
    int32_t id38;              /* +0x38 mov dword -> frame[rbp+0x2c8] triple[2] cmp rec+0x98 */
    float dt3c;                /* +0x3c DELTA lane (movss @0x140867747) -- NOT a key; rec+0x134 += gated */
    int32_t key40;             /* +0x40 r9d @0x1408676ec cmp rec+0xc0 */
    int32_t key44;             /* +0x44 stack38 @0x1408676c8 cmp rec+0xfc */
    int32_t lo48;              /* +0x48 movsd low -> frame[rbp+0x2b0] -> stack58 triple[0] cmp rec+0xc8 */
    int32_t hi4c;              /* +0x4c movsd high -> frame[rbp+0x2b4] triple[1] cmp rec+0xcc */
    int32_t id50;              /* +0x50 mov dword -> frame[rbp+0x2b8] triple[2] cmp rec+0xd0 */
    float dt54;                /* +0x54 DELTA lane (movss @0x140867760) -- NOT a key; rec+0x138 += gated */
    int32_t key58;             /* +0x58 stack20 @0x1408676e3 cmp rec+0xa8 (NOT rec+0xa0 -- do not cite) */
    int32_t key5c;             /* +0x5c stack40 @0x1408676bf cmp rec+0x108 */
    int32_t lo60;              /* +0x60 movsd low -> frame[rbp+0x2a0] -> stack60 triple[0] cmp rec+0x100 */
    int32_t hi64;              /* +0x64 movsd high -> frame[rbp+0x2a4] triple[1] cmp rec+0x104 */
    int32_t id68;              /* +0x68 mov dword -> frame[rbp+0x2a8] triple[2] cmp rec+0xd8 --
                                  NOTE: this is the WIRE ev+0x68, a key lane triple[2];
                                  NOT the rec+0x68 rdi==0 stamp of s269 0xbc (different wire,
                                  different case -- do not merge). */
    float dt6c;                /* +0x6c DELTA lane (movss @0x140867779) -- NOT a key; rec+0x13c += gated;
                                  serializer end +0x70 == alloc 0x70 */
} pw_f_s2c_casebd_payload;
typedef struct pw_f_s2c_casenet_rec1498_sync_fields {
    uint8_t pad00[0x50];       /* +0x00..+0x4f (ctor-zero/ctor-tail region, see session269 finding 3) */
    int32_t f50;               /* +0x50 finder key = ev+0x10 */
    int32_t f54;               /* +0x54 finder key = ev+0x14 */
    int32_t f58_lo;            /* +0x58 finder key lo = ev+0x18 (triple[0] @0x14052b465; rec field is 8B vec at +0x58 s269) */
    int32_t f5c_hi;            /* +0x5c finder key hi = ev+0x1c (s269 rec field +0x58 qword) */
    int32_t f60;               /* +0x60 finder key = ev+0x20 (s269 rec field) */
    uint8_t pad64[0x24];       /* +0x64..+0x87 (rec+0x68 here is NOT keyed by case; s269 0xbc stamped rdi==0 there --
                                  different case, do not merge; finder has no +0x68 cmp) */
    int32_t f88;               /* +0x88 finder key = ev+0x28 (r8d) */
    int32_t f8c;               /* +0x8c finder key = r13d(stack48-area=[rsp+0x80] @0x14052b3d3) cmp rec+0x8c @0x14052b442 --
                                  provenance: caller stack48 = frame triple ptr [rbp+0x2d0] whose dword[0]=ev+0x18;
                                  the finder loads it as a dword scalar (r13d), NOT the triple -- recorded verbatim,
                                  do NOT claim f8c==ev+0x18 as a semantic (the same frame[0] also feeds triple[0]);
                                  NOTE ev+0x24 (dt24) is NOT keyed here -- rec+0x8c holds r13d, see finding 1 */
    int32_t f90_lo;            /* +0x90 finder key lo = ev+0x30 (triple[0] @0x14052b47f; s269 rec +0x90 qword) */
    int32_t f94_hi;            /* +0x94 finder key hi = ev+0x34 (s269 rec +0x90) */
    int32_t f98;               /* +0x98 finder key = ev+0x38 */
    uint8_t pad9c[0x8];        /* +0x9c..+0xa3 */
    int32_t fa4;               /* +0xa4..+0xa7 (s269 gap -- finder does NOT read here) */
    int32_t fa8;               /* +0xa8 finder key = ev+0x58 (stack20); NOTE s269 fa0==0 stamp is +0xa0 --
                                  finder key is +0xa8, do not cite either for the other */
    int32_t fac;               /* +0xac..+0xaf (unread by finder) */
    int32_t fb0_pad[4];        /* +0xb0..+0xbf */
    int32_t fc0;               /* +0xc0 finder key = ev+0x40 (r9d) */
    int32_t fc4;               /* +0xc4 finder key = ev+0x44 (stack38) -- NOTE s269 fc0/fc4 are ev+0x38/+0x3c;
                                  same rec offsets, different wire lanes per case -- do not merge */
    int32_t fc8_lo;            /* +0xc8 finder key lo = ev+0x48 (triple[0]; s269 fc8 qword = ev+0x40) */
    int32_t fcc_hi;            /* +0xcc finder key hi = ev+0x4c */
    int32_t fd0;               /* +0xd0 finder key = ev+0x50 */
    int32_t fd4;               /* +0xd4 (unread by finder) */
    int32_t fd8;               /* +0xd8 finder key = ev+0x68 (triple[2] of ev+0x60 triple) -- NOTE s269 fd8==rdi==0
                                  stamp; here fd8 is a WIRE KEY, do not merge */
    uint8_t pad_dc[0x18];      /* +0xdc..+0xf3 */
    int32_t ff4_pad;           /* +0xf4..+0xf7 */
    int32_t ff8;               /* +0xf8 finder key = ev+0x2c (stack30) */
    int32_t ffc;               /* +0xfc finder key = ev+0x44 (stack38 again -- rec+0xfc is keyed by ev+0x44
                                  in BOTH s269 0xbc and s270 0xbd, verified identical) */
    int32_t f100_lo;           /* +0x100 finder key lo = ev+0x60 (triple[0]; s269 f100 qword = ev+0x54) */
    int32_t f104_hi;           /* +0x104 finder key hi = ev+0x64 */
    int32_t f108;              /* +0x108 finder key = ev+0x5c (stack40) */
    uint8_t pad10c[0x24];      /* +0x10c..+0x12f */
    float f130;                /* +0x130 DELTA target = ev+0x24 (gated store @0x14086779d) */
    float f134;                /* +0x134 DELTA target = ev+0x3c (@0x1408677a5-aa) */
    float f138;                /* +0x138 DELTA target = ev+0x54 (@0x1408677b0-b5) */
    float f13c;                /* +0x13c DELTA target = ev+0x6c (@0x1408677bb-c0) */
    uint8_t pad140[0x11c];     /* +0x140..+0x25b (ctor 1.0f etc. per s269 -- not claimed here;
                                  rec+0x30/+0x38/+0x40/+0x48 ptr queue legs @0x1408677c6-819 are
                                  further out -- see PROGRESS-F s270 finding 1) */
} pw_f_s2c_casenet_rec1498_sync_fields;

/* session271: S2C 0xbe net_capture. Payload 124B wire (129 obj? no: obj extent +0x90 == alloc 0x90).
   Wire lanes: 20 i32 +0x10..+0x60 (80B), qword +0x64 (8B), 36B block +0x6c..+0x8f (movups/movups/dword).
   Total streamed = 80+8+36 = 124B past header; obj end +0x90 == factory/builder alloc 0x90.
   Receiver keys (all four groups must match, else next ring elem):
     A: rec+0x50==ev+0x10, rec+0x54==ev+0x14, int3 rec+0x58 vs ev+0x18
     B: rec+0x88==ev+0x24, rec+0x8c==ev+0x28, int3 rec+0x90 vs ev+0x2c
     C: rec+0xc0==ev+0x38, rec+0xc4==ev+0x3c, int3 rec+0xc8 vs ev+0x40
     D: rec+0xf8==ev+0x4c, rec+0xfc==ev+0x50, int3 rec+0x100 vs ev+0x54   <-- NOTE D uses ev+0x4c/+0x50, NOT +0x44/+0x48
   Delta/count lanes consumed ONLY after a match: ev+0x60 (id -> rec48+0x00), ev+0x64/+0x68 floats -> rec48+0x04/+0x08,
     36B block @ev+0x6c via 0x1401768c0 -> rec48+0x0c.. (0x24B copied dword-wise), then 0x140534a90 verbatim 0x30 copy.
   ev+0x10/envelope lanes: ev+0x20 is NEVER read by the 0xbe receiver (gap between B's ev+0x24 and ... check:
     group B starts ev+0x24; ev+0x20 falls between A-triple end ev+0x24? No: A triple = +0x18/+0x1c/+0x20 (12B).
     So ev+0x20 IS triple[2]. Unread-by-receiver lanes: ev+0x34 (between B-triple end 0x34 and C start 0x38),
     ev+0x44/+0x48 (between C-triple end 0x48? C triple = +0x40/+0x44/+0x48 -> so +0x44/+0x48 ARE read via int3;
     D dword keys are ev+0x4c/+0x50). Unread: ev+0x34, ev+0x58 (between D-triple end (+0x54+8=0x5c) and delta id 0x60).
   The D-group dword keys (ev+0x4c/+0x50) sit AFTER the C int3 triple (ev+0x40..0x4b) -- contiguous, do not re-map.
*/
struct pw_f_s2c_casebe_payload {
    uint8_t pad00[0x10]; /* header +0x00..+0x0f (vt+subtype, not exchanged) */
    int32_t f10;   /* +0x10 key A0 -> rec+0x50 */
    int32_t f14;   /* +0x14 key A1 -> rec+0x54 */
    int32_t f18;   /* +0x18 triple A[0] */
    int32_t f1c;   /* +0x1c triple A[1] */
    int32_t f20;   /* +0x20 triple A[2] */
    int32_t f24;   /* +0x24 key B0 -> rec+0x88 */
    int32_t f28;   /* +0x28 key B1 -> rec+0x8c */
    int32_t f2c;   /* +0x2c triple B[0] */
    int32_t f30;   /* +0x30 triple B[1] */
    int32_t f34;   /* +0x34 triple B[2] */
    int32_t f38;   /* +0x38 key C0 -> rec+0xc0 */
    int32_t f3c;   /* +0x3c key C1 -> rec+0xc4 */
    int32_t f40;   /* +0x40 triple C[0] */
    int32_t f44;   /* +0x44 triple C[1] */
    int32_t f48;   /* +0x48 triple C[2] */
    int32_t f4c;   /* +0x4c key D0 -> rec+0xf8 */
    int32_t f50;   /* +0x50 key D1 -> rec+0xfc */
    int32_t f54;   /* +0x54 triple D[0] */
    int32_t f58;   /* +0x58 triple D[1] */
    int32_t f5c;   /* +0x5c triple D[2] */
    int32_t id60;  /* +0x60 id -> rec48+0x00 */
    /* +0x64 qword: low dword = floatA, high dword = floatB (movss ev+0x64/+0x68) */
    float f64;     /* +0x64 floatA -> rec48+0x04 */
    float f68;     /* +0x68 floatB -> rec48+0x08 */
    uint8_t blk6c[0x24]; /* +0x6c..+0x8f 36B block via 0x1401768c0 */
};
_Static_assert(sizeof(struct pw_f_s2c_casebe_payload) == 0x90, "be payload size");
_Static_assert((size_t)&((struct pw_f_s2c_casebe_payload*)0)->id60 == 0x60, "be id60");
_Static_assert((size_t)&((struct pw_f_s2c_casebe_payload*)0)->f64 == 0x64, "be f64");
_Static_assert((size_t)&((struct pw_f_s2c_casebe_payload*)0)->blk6c == 0x6c, "be blk6c");

/* rec48 (0x30 tail of the sub-ring elem at +0x170): laid out by 0x14051ce90 + appended verbatim by 0x140534a90.
   +0x00 id (ev+0x60), +0x04/+0x08 floats (ev+0x64/+0x68), +0x0c.. 36B block copy (0x1401768c0 dword-wise).
   0x140534a90 copies 12 dwords (0x30) from rec48 -> fresh slot verbatim @0x1408679e7 (verified byte-for-byte).
   Slot size 0x30: ring grow via 0x1408bb760 (stride 0x30: lea (rdx,rdx,2)<<4) + 0x140176860 sub-init at slot+0x0c.
   The +0x2f4 floats on FOUR endpoint holders (rbx+0x18 / r15+0xa0 / rcx+0x18 x2) are STAMPS, not rec48 fields. */
struct pw_f_s2c_casenet_sub48 {
    int32_t id0;        /* +0x00 ev+0x60 */
    float f04;          /* +0x04 ev+0x64 */
    float f08;          /* +0x08 ev+0x68 */
    uint8_t blk0c[0x24]; /* +0x0c..+0x2f 36B block */
};
_Static_assert(sizeof(struct pw_f_s2c_casenet_sub48) == 0x30, "sub48 size");
/* session272: S2C 0xbf net_release. Payload shares the 0xbc create_net serializer
   (0x140227630): 20x i32 lanes ev+0x10..+0x5c, 80B wire, end +0x60 == alloc 0x60.
   The 0xbf receiver consumes only the first 15 lanes as the four-group key:
     A: rec+0x50==ev+0x10, rec+0x54==ev+0x14, int3 rec+0x58 vs ev+0x18
     B: rec+0x88==ev+0x24, rec+0x8c==ev+0x28, int3 rec+0x90 vs ev+0x2c
     C: rec+0xc0==ev+0x38, rec+0xc4==ev+0x3c, int3 rec+0xc8 vs ev+0x40
     D: rec+0xf8==ev+0x4c, rec+0xfc==ev+0x50, int3 rec+0x100 vs ev+0x54
   ev+0x34 (B triple[2]), ev+0x44/+0x48 (C triple[1]/[2]) ARE read via int3;
   ev+0x58/+0x5c are NEVER read by the 0xbf receiver (serializer still exchanges them).
   On match (all four groups): body unchanged below; only the post-match action differs
   from s271 0xbe (0x1408bb710 pops the elem+0x170 sub-ring; see PROGRESS-F s272).
*/
struct pw_f_s2c_casebf_payload {
    uint8_t pad00[0x10]; /* header +0x00..+0x0f (vt+subtype, not exchanged) */
    int32_t f10;   /* +0x10 key A0 -> rec+0x50 */
    int32_t f14;   /* +0x14 key A1 -> rec+0x54 */
    int32_t f18;   /* +0x18 triple A[0] */
    int32_t f1c;   /* +0x1c triple A[1] */
    int32_t f20;   /* +0x20 triple A[2] */
    int32_t f24;   /* +0x24 key B0 -> rec+0x88 */
    int32_t f28;   /* +0x28 key B1 -> rec+0x8c */
    int32_t f2c;   /* +0x2c triple B[0] */
    int32_t f30;   /* +0x30 triple B[1] */
    int32_t f34;   /* +0x34 triple B[2] */
    int32_t f38;   /* +0x38 key C0 -> rec+0xc0 */
    int32_t f3c;   /* +0x3c key C1 -> rec+0xc4 */
    int32_t f40;   /* +0x40 triple C[0] */
    int32_t f44;   /* +0x44 triple C[1] */
    int32_t f48;   /* +0x48 triple C[2] */
    int32_t f4c;   /* +0x4c key D0 -> rec+0xf8 */
    int32_t f50;   /* +0x50 key D1 -> rec+0xfc */
    int32_t f54;   /* +0x54 triple D[0] */
    int32_t f58;   /* +0x58 triple D[1] -- NEVER read by 0xbf receiver */
    int32_t f5c;   /* +0x5c triple D[2] -- NEVER read by 0xbf receiver */
};
_Static_assert(sizeof(struct pw_f_s2c_casebf_payload) == 0x60, "bf payload size");
_Static_assert((size_t)&((struct pw_f_s2c_casebf_payload*)0)->f54 == 0x54, "bf f54");

/* session272: 0xbf post-match action for ONE matched elem (see PROGRESS-F s272 finding 1).
   On a full four-group match: 0x1408bb710 pops (count--) one slot from the elem+0x170
   sub-ring (shrink-or-free, no payload read); the caller then re-reads the sub-count
   four times and stamps (float)count at +0x2f4 of each non-null endpoint holder:
   [rec+0x68] (r15), [rec+0xa0] (r14), [[rec+0xc0]]+0x18-holder, [[rec+0xf8]]+0x18-holder.
   Sub-ring header (at elem+0x170): buf@+0, cap@+8, head@+0xc, count@+0x10 (0x30 stride slots).
   0x1408af410 full-test on the same header: al=1 iff count==0 (EMPTY, not >=cap -- inverted
   sense vs 0xbe's inline ebx>=cap skip; see PROGRESS-F s272 finding 1 note).
   0x1408bb710 tail: count==0-after-decrement -> free buf + zero buf/cap, head left stale.
*/
struct pw_f_s2c_casebf_subring_hdr {
    void* buf;      /* +0x00 */
    int32_t cap;    /* +0x08 */
    int32_t head;   /* +0x0c */
    int32_t count;  /* +0x10 */
    uint8_t pad14[4];
};
_Static_assert(sizeof(struct pw_f_s2c_casebf_subring_hdr) == 0x18, "bf subring hdr size");
_Static_assert((size_t)&((struct pw_f_s2c_casebf_subring_hdr*)0)->count == 0x10, "bf count off");
/* session273: S2C 0xc0 create_sail. Serializer slot0 0x1402283a0 (E owns exchange
   row SYMBOLS-E:1098): 21x i32 lanes ev+0x10..+0x60, 84B wire, end +0x64, alloc
   0x68 trailing 4B unexchanged. The 0xc0 receiver @0x140867d42 copies all 21
   lanes into a fresh 0x1498 sail record (ctor 0x140534960, ring [r13+0x18400]):
     ev+0x10->rec+0x50, ev+0x14->rec+0x54, ev+0x18(movsd)->rec+0x58,
     ev+0x20->rec+0x60, ev+0x24->rec+0x88, ev+0x28->rec+0x8c,
     ev+0x2c(movsd)->rec+0x90, ev+0x34->rec+0x98, ev+0x38->rec+0xc0,
     ev+0x3c->rec+0xc4, ev+0x40(movsd)->rec+0xc8, ev+0x48->rec+0xd0,
     ev+0x4c->rec+0xf8, ev+0x50->rec+0xfc, ev+0x54(movsd)->rec+0x100,
     ev+0x5c->rec+0x108, ev+0x60->rec+0x1480 (sail-only 21st lane;
     factory default -1 at ev+0x60, ctor default -1 at rec+0x1480).
   Same copy offsets as s269 0xbc create_net for lanes 1-20; do not merge the
   two creates (different ctor, ring, case stamp, bounds dest -- see PROGRESS-F s273).
*/
struct pw_f_s2c_casec0_payload {
    uint8_t pad00[0x10]; /* header +0x00..+0x0f (vt+subtype, not exchanged) */
    int32_t f10;   /* +0x10 -> rec+0x50 */
    int32_t f14;   /* +0x14 -> rec+0x54 */
    int32_t f18;   /* +0x18 movsd lo -> rec+0x58 */
    int32_t f1c;   /* +0x1c movsd hi -> rec+0x5c (via movsd) */
    int32_t f20;   /* +0x20 -> rec+0x60 */
    int32_t f24;   /* +0x24 -> rec+0x88 */
    int32_t f28;   /* +0x28 -> rec+0x8c */
    int32_t f2c;   /* +0x2c movsd lo -> rec+0x90 */
    int32_t f30;   /* +0x30 movsd hi -> rec+0x94 (via movsd) */
    int32_t f34;   /* +0x34 -> rec+0x98 */
    int32_t f38;   /* +0x38 -> rec+0xc0 */
    int32_t f3c;   /* +0x3c -> rec+0xc4 */
    int32_t f40;   /* +0x40 movsd lo -> rec+0xc8 */
    int32_t f44;   /* +0x44 movsd hi -> rec+0xcc (via movsd) */
    int32_t f48;   /* +0x48 -> rec+0xd0 */
    int32_t f4c;   /* +0x4c -> rec+0xf8 */
    int32_t f50;   /* +0x50 -> rec+0xfc */
    int32_t f54;   /* +0x54 movsd lo -> rec+0x100 */
    int32_t f58;   /* +0x58 movsd hi -> rec+0x104 (via movsd) */
    int32_t f5c;   /* +0x5c -> rec+0x108 */
    int32_t f60;   /* +0x60 -> rec+0x1480 (factory default -1) */
};
_Static_assert(sizeof(struct pw_f_s2c_casec0_payload) == 0x64, "c0 payload size");
_Static_assert((size_t)&((struct pw_f_s2c_casec0_payload*)0)->f60 == 0x60, "c0 f60");

/* session273: sail record (0x1498) tail region written by the 0xc0 case.
   Ctor 0x140534960 (.pdata 0x140534960-0x140534a8a): qword zeros +0x00..+0x28,
   4x init @+0x50 stride 0x38, byte 0 @+0x140, qword zeros +0x144..+0x188,
   100x init @+0x190 stride 0x18 + 100x @+0xaf0 stride 0x18,
   qword zeros +0x1450..+0x1478, dword -1 @+0x1480, qword 0 @+0x1488, dword 0 @+0x1490.
   Case then stamps byte 1 @+0x140, rdi @+0x68/+0xa0/+0xd8/+0x110 (rdi value
   recorded as-is, scoped trace only), the 21 wire lanes above, and a 0x30B
   bounds pair at rec+0x1450 via 0x140193030 from frame temps
   { {-50000,-1000,-50000}, {50000,1000,50000} } (f64 lanes as stored;
   min/max semantics NOT claimed). Bounds dest +0x1450 (vs 0xbc +0x1458).
*/
struct pw_f_sail_rec_tail {
    double lo[3];      /* +0x1450 bounds lo triple (stored via 0x140193030 copy) */
    double hi[3];      /* +0x1468 bounds hi triple (stored via 0x140193030 copy) */
    int32_t f1480;     /* +0x1480 wire lane ev+0x60 (ctor default -1) */
};
_Static_assert((size_t)&((struct pw_f_sail_rec_tail*)0)->lo == 0x0, "sail tail base");
_Static_assert((size_t)&((struct pw_f_sail_rec_tail*)0)->f1480 == 0x30, "sail f1480 rel");
/* session274: S2C 0xc1 sync_sail. Serializer slot0 0x140227a20 SHARED with
   0xbd sync_net (E owns exchange row SYMBOLS-E:1096; conflict row stands):
   24x i32 lanes ev+0x10..+0x6c, 96B wire, end +0x70 == alloc 0x70.
   The 0xc1 receiver @0x140867edd is the sail twin of s270 0xbd: same caller
   slot writes, same 18-lane strict key (finder 0x14052b6c0, sail header
   [[sim]+0x38]+0x62c0 sub-ring buf@+0x68/cap@+0x70/head@+0x74/count@+0x78,
   get header +0x6328), same 4x delta lanes ev+0x24/+0x3c/+0x54/+0x6c,
   same rec+0x130..+0x13c stores + 0x1401a8140 queue legs. Lane map below
   uses the CORRECTED stack derivation (see PROGRESS-F s274 finding 2):
   first key = edx home slot ([rsp+0x58] post-sub) vs rec+0x50;
   stack30 ([rsp+0x80]) vs rec+0x8c. Do NOT cite the s270 unkeyed-lane gloss.
   Key-vs-rec offsets are the shared rec layout (s269/s270/s273); the sail
   wire's own +0x60 lane (triple[0] vs rec+0x100) is NOT the s273 create
   lane ev+0x60->rec+0x1480 -- different wire, do not merge.
*/
struct pw_f_s2c_casec1_payload {
    uint8_t pad00[0x10]; /* header +0x00..+0x0f (vt+subtype, not exchanged) */
    int32_t f10;   /* +0x10 finder edx (home slot [+0x58]) cmp rec+0x50 */
    int32_t f14;   /* +0x14 stack28 cmp rec+0x54 */
    int32_t f18;   /* +0x18 triple[0] (frame [rbp+0x310]) cmp rec+0x58 */
    int32_t f1c;   /* +0x1c triple[1] cmp rec+0x5c */
    int32_t f20;   /* +0x20 triple[2] cmp rec+0x60 */
    float dt24;    /* +0x24 DELTA lane (movss) -- NOT a key; rec+0x130 gated store */
    int32_t f28;   /* +0x28 r8d cmp rec+0x88 */
    int32_t f2c;   /* +0x2c stack30 ([rsp+0x80]) cmp rec+0x8c */
    int32_t f30;   /* +0x30 triple[0] (frame [rbp+0x300]) cmp rec+0x90 */
    int32_t f34;   /* +0x34 triple[1] cmp rec+0x94 */
    int32_t f38;   /* +0x38 triple[2] cmp rec+0x98 */
    float dt3c;    /* +0x3c DELTA lane (movss) -- NOT a key; rec+0x134 gated store */
    int32_t f40;   /* +0x40 r9d cmp rec+0xc0 */
    int32_t f44;   /* +0x44 stack38 cmp rec+0xc4 */
    int32_t f48;   /* +0x48 triple[0] (frame [rbp+0x2f0]) cmp rec+0xc8 */
    int32_t f4c;   /* +0x4c triple[1] cmp rec+0xcc */
    int32_t f50;   /* +0x50 triple[2] cmp rec+0xd0 */
    float dt54;    /* +0x54 DELTA lane (movss) -- NOT a key; rec+0x138 gated store */
    int32_t f58;   /* +0x58 stack20 cmp rec+0xf8 */
    int32_t f5c;   /* +0x5c stack40 cmp rec+0xfc */
    int32_t f60;   /* +0x60 triple[0] (frame [rbp+0x2e0]) cmp rec+0x100 */
    int32_t f64;   /* +0x64 triple[1] cmp rec+0x104 */
    int32_t f68;   /* +0x68 triple[2] cmp rec+0x108 */
    float dt6c;    /* +0x6c DELTA lane (movss) -- NOT a key; rec+0x13c gated store */
};
_Static_assert(sizeof(struct pw_f_s2c_casec1_payload) == 0x70, "c1 payload size");
_Static_assert((size_t)&((struct pw_f_s2c_casec1_payload*)0)->f10 == 0x10, "c1 f10");
_Static_assert((size_t)&((struct pw_f_s2c_casec1_payload*)0)->dt24 == 0x24, "c1 dt24");
_Static_assert((size_t)&((struct pw_f_s2c_casec1_payload*)0)->dt6c == 0x6c, "c1 dt6c");

/* session274: sail finder header sub-ring (sail twin of s270 net sub-ring).
   Finder 0x14052b6c0 (.pdata 0x14052b6c0-0x14052b864): count@+0x78 (esi),
   cap@+0x70, head@+0x74, buf@+0x68 -- the +0x62c0 header's SAIL sub-ring,
   0x30 past the net sub-ring (buf@+0x38/cap@+0x40/head@+0x44/count@+0x48
   of s270 finder 0x14052b370). Ring-get header is +0x6328 (= +0x62c0+0x68,
   the same +0x68 offset the finder reads as its sub-ring base).
   Record element comparisons are the shared 0x1498-rec layout (s270):
   keys rec+0x50/+0x54/+0x58-triple/+0x60/+0x88/+0x8c/+0x90-triple/+0x98/
   +0xf8/+0xc0/+0xc4/+0xc8-triple/+0xd0/+0xfc/+0x100-triple/+0x104/+0x108.
*/
struct pw_f_s2c_casec1_subring_hdr {
    uint8_t pad00[0x68]; /* +0x00..+0x67 (above the sail sub-ring base) */
    void* buf;           /* +0x68 finder buf (mov 0x68(%rcx) @0x14052b72f) */
    uint32_t cap;        /* +0x70 finder cap (mov 0x70(%rcx) @0x14052b6ec) */
    uint32_t head;       /* +0x74 finder head (mov 0x74(%rcx) @0x14052b6ef) */
    uint32_t count;      /* +0x78 finder count (mov 0x78(%rcx) @0x14052b6d8) */
};
_Static_assert((size_t)&((struct pw_f_s2c_casec1_subring_hdr*)0)->buf == 0x68, "c1 subring buf");
_Static_assert((size_t)&((struct pw_f_s2c_casec1_subring_hdr*)0)->count == 0x78, "c1 subring count");
/* session275: S2C 0xc2 load_fish. Serializer slot0 0x140225610 SHARED
   3-home (reload_ammo_belt / load_coal / load_fish S2C vts; E+I rows
   stand, F _f addendum): u16 +0x10, i32 +0x14/+0x18/+0x1c/+0x20/
   +0x24/+0x28, item-sub CALL 0x14021d3f0 @+0x2c (25B), bool byte
   +0x48; obj extent +0x49 <= alloc 0x50 (7B tail pad). Receiver
   @0x1408680eb is UNCAPPED (no delta gate -- contrast 0xc1 s274,
   no strict finder -- contrast 0xba/0xbd/0xc1): wire pair staging
   from the receiver's own rax (== r12 == ev; dispatcher pop
   0x140859d7db analog @0x14085f7e0), unconditional call into
   applier 0x14078be60. Applier stack map (derived this session,
   body [rbp+K] = caller stack slot D=0x28/0x30/0x38/0x40/0x48/
   0x50/0x58 with K=D+0x27; stack20 ([rbp+0x47]) = queue arg).
   Do NOT merge with C2S 0x70 (s263 offset-shift warning stands).
   vt 0x140b6e838 slot1 = ASCII -- single-entry truncated vtable.
*/
struct pw_f_s2c_casec2_payload {
    uint8_t pad00[0x10]; /* header +0x00..+0x0f (vt+subtype, not exchanged) */
    uint16_t f10;        /* +0x10 u16 id; receiver movzwl -> stack28 -> applier first-ring [+0x80] key */
    uint8_t pad12[2];    /* +0x12..+0x13 (not exchanged) */
    int32_t f14;         /* +0x14 stack30 -> applier second-ring [+0x04] key */
    int32_t f18;         /* +0x18 stack38 -> applier slot-index vs [obj+0x10]; stored [rsp+0x40]=1 sibling at +0x18 */
    int32_t f1c;         /* +0x1c pair qword lo (movsd -> frame [rbp+0x320]) */
    int32_t f20;         /* +0x20 pair qword hi */
    int32_t f24;         /* +0x24 pair dword tail -> frame [rbp+0x328]; applier pair ptr [rbp+0x67] */
    int32_t f28;         /* +0x28 stack48 -> applier [rbp+0x6f] -> sync-emit stack30 */
    uint8_t item2c[0x1c]; /* +0x2c..+0x47 item-sub sub-struct (25B streamed; +0x45..+0x47 gap per s263) */
    uint8_t b48;         /* +0x48 bool byte (sete-normalize both legs; applier [rbp+0x7f] branch) */
    uint8_t tailpad[7];  /* +0x49..+0x4f (7B tail pad to alloc 0x50) */
};
_Static_assert(sizeof(struct pw_f_s2c_casec2_payload) == 0x50, "c2 payload size");
_Static_assert((size_t)&((struct pw_f_s2c_casec2_payload*)0)->f10 == 0x10, "c2 f10");
_Static_assert((size_t)&((struct pw_f_s2c_casec2_payload*)0)->f14 == 0x14, "c2 f14");
_Static_assert((size_t)&((struct pw_f_s2c_casec2_payload*)0)->f18 == 0x18, "c2 f18");
_Static_assert((size_t)&((struct pw_f_s2c_casec2_payload*)0)->f1c == 0x1c, "c2 f1c");
_Static_assert((size_t)&((struct pw_f_s2c_casec2_payload*)0)->f24 == 0x24, "c2 f24");
_Static_assert((size_t)&((struct pw_f_s2c_casec2_payload*)0)->f28 == 0x28, "c2 f28");
_Static_assert((size_t)&((struct pw_f_s2c_casec2_payload*)0)->item2c == 0x2c, "c2 item");
_Static_assert((size_t)&((struct pw_f_s2c_casec2_payload*)0)->b48 == 0x48, "c2 b48");

/* session275: S2C 0xc3 generate_fish. Serializer slot0 0x1402289a0
   (E row SYMBOLS-E:1101 stands; NO .pdata): u16 +0x10, i32
   +0x14/+0x18, pair {+0x1c qword, +0x24 dword}, i32 +0x28; extent
   +0x2c <= alloc 0x30. Receiver @0x140868176 is the 0xc2 twin by
   adjacency (same rax staging, same ring args minus item-sub/
   bool): unconditional call into applier 0x14078c200 (F-minted
   s275). Applier map: stack28 u16 -> [rsp+0x68] first-ring key,
   stack30 -> [rsp+0x70] second-ring key, stack38 -> [rsp+0x78]
   third-ring [+0x147c] key, stack40 pair -> [rsp+0x80], stack48
   -> [rsp+0x88] slot index into [r10+0x1a0]. No bool branch, no
   sync emit, no slot-table lookup. vt 0x140b66370 slot1 ASCII.
*/
struct pw_f_s2c_casec3_payload {
    uint8_t pad00[0x10]; /* header +0x00..+0x0f (vt+subtype, not exchanged) */
    uint16_t f10;        /* +0x10 u16 id; receiver movzwl -> stack28 -> applier first-ring [+0x80] key */
    uint8_t pad12[2];    /* +0x12..+0x13 (not exchanged) */
    int32_t f14;         /* +0x14 stack30 -> applier second-ring [+0x04] key */
    int32_t f18;         /* +0x18 stack38 -> applier third-ring [obj+0x147c] key */
    int32_t f1c;         /* +0x1c pair qword lo (movsd -> frame [rbp+0x330]) */
    int32_t f20;         /* +0x20 pair qword hi */
    int32_t f24;         /* +0x24 pair dword tail -> frame [rbp+0x338]; applier pair ptr [rsp+0x80] */
    int32_t f28;         /* +0x28 stack48 -> applier [rsp+0x88] slot index ([obj+0x1a0]) */
    uint8_t tailpad[4];  /* +0x2c..+0x2f (4B tail pad to alloc 0x30) */
};
_Static_assert(sizeof(struct pw_f_s2c_casec3_payload) == 0x30, "c3 payload size");
_Static_assert((size_t)&((struct pw_f_s2c_casec3_payload*)0)->f10 == 0x10, "c3 f10");
_Static_assert((size_t)&((struct pw_f_s2c_casec3_payload*)0)->f14 == 0x14, "c3 f14");
_Static_assert((size_t)&((struct pw_f_s2c_casec3_payload*)0)->f18 == 0x18, "c3 f18");
_Static_assert((size_t)&((struct pw_f_s2c_casec3_payload*)0)->f1c == 0x1c, "c3 f1c");
_Static_assert((size_t)&((struct pw_f_s2c_casec3_payload*)0)->f24 == 0x24, "c3 f24");
_Static_assert((size_t)&((struct pw_f_s2c_casec3_payload*)0)->f28 == 0x28, "c3 f28");

/* session276: 0xc2 bool==0 slot-map helper 0x1402dded0 + sync-emit
   0x140782f80 stack frame (F re-derivation; E/F rows stand).
   Helper: eax=[rcx] dword0; eax-=0x52 unsigned cmp 0x42 ja->0;
   JT idx0..0x42 -> ret 0..66 (input 0x52->0, 0x53..0x94->1..66,
   else 0). Caller gate in 0x14078be60 bool==0 leg: dword0-0x7d
   cmp 0x17 ja -> pass 0x7d..0x94, helper ret 43..66 (s275
   0x81..0x98 gloss CORRECTED). Always 0..66 <= 67-slot array.
   Sync-emit caller offsets in 0x14078be60 tail @0x14078c1a1:
   [rsp+0x20]=stack20 queue, [rsp+0x28]=[rsi+0x98], [rsp+0x30]=
   stack48, [rsp+0x38]=item ptr, [rsp+0x40]=1 bool. Callee frame
   (pushes rbp/rsi/rdi/r12-r15 + sub 0x30): body [rsp+0x70]=
   stack98? No: E8 call site callee [rsp+0x98]=caller stack28
   value (search id), [rsp+0xa0]=caller stack30 (write idx),
   [rsp+0xa8]=caller stack38 (vec src), [rsp+0xb0]=caller
   stack40 bool byte (pushes+sub = 0x58; 0x98-0x58=0x40 caller).
   Kept as frame note only; no new payload struct this session
   (0xc2/0xc3 payloads already in TYPES-F s275 block).
*/
struct pw_f_s2c_c2_syncemit_frame {
    void *pad00_queue_stack20; /* caller [rsp+0x20] queue ptr (callee [rsp+0x78]+0x340 enqueue base) */
    uint32_t search_id;        /* [rsi+0x98] -> callee stack98 search key ([elem+0x98] cmp) */
    uint32_t write_idx;        /* stack48 -> callee stacka0 edx -> 0x14053c8d0 idx */
    void *write_src;           /* item ptr [rbp-0x39] -> callee stacka8 r8 vec */
    uint8_t play_sfx_bool;     /* 1 -> callee stackb0 alloc 0x52 equip leg */
    uint8_t tailpad[7];
};
_Static_assert(sizeof(struct pw_f_s2c_c2_syncemit_frame) == 0x20, "syncemit frame size");
_Static_assert((size_t)&((struct pw_f_s2c_c2_syncemit_frame*)0)->search_id == 0x8, "syncemit search");
_Static_assert((size_t)&((struct pw_f_s2c_c2_syncemit_frame*)0)->write_idx == 0xc, "syncemit idx");
_Static_assert((size_t)&((struct pw_f_s2c_c2_syncemit_frame*)0)->write_src == 0x10, "syncemit src");
_Static_assert((size_t)&((struct pw_f_s2c_c2_syncemit_frame*)0)->play_sfx_bool == 0x18, "syncemit bool");

/* session277: C2S 0x09/0x0a/0x0b cluster payloads (byte-verified this session).
   Offsets are obj offsets from ev base; wire sizes past the 8B header.
   Byte-exact layouts (explicit pads; doubles are uint64 views). */
struct pw_f_c2s_case09_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 veh id (host r8d) */
    int32_t  f14;   /* +0x14 (host r9d) */
    int32_t  f18;   /* +0x18 pair dword0 */
    int32_t  f1c;   /* +0x1c pair dword1 */
    int32_t  f20;   /* +0x20 pair dword2 */
    uint8_t  blk28[0x18]; /* +0x28..+0x3f 24B block (movups+movsd) */
    int32_t  f40;   /* +0x40 */
}; /* sizeof 0x44, alloc 0x48; wire 48B (5*4 + 24 + 4) */
struct pw_f_s2c_case19_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word */
    uint8_t  pad12[2];
    int32_t  f14;   /* +0x14 (= c2s f10) */
    int32_t  f18;   /* +0x18 (= c2s f14) */
    uint8_t  f1c_q[8]; /* +0x1c pair low qword (movsd 8B view) */
    int32_t  f24;   /* +0x24 pair tail dword (= c2s f20) */
    uint8_t  blk28[0x18]; /* +0x28..+0x3f */
    int32_t  f40;   /* +0x40 */
    uint8_t  pad44[4];
}; /* sizeof 0x48, alloc 0x48; wire 50B (2 + 5*4 + 24 + 4) */
struct pw_f_c2s_case0a_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 (host r8d) */
    int32_t  f14;   /* +0x14 (host r9d) */
    uint8_t  f18_q[8]; /* +0x18 pair low qword (movsd) */
    int32_t  f20;   /* +0x20 pair tail dword */
    uint8_t  b24;   /* +0x24 bool byte */
    uint8_t  pad25[3];
    uint8_t  f28_q[8]; /* +0x28 pair2 low qword (movsd) */
    int32_t  f30;   /* +0x30 pair2 tail dword */
    uint8_t  b34;   /* +0x34 bool byte */
    uint8_t  pad35[3];
    uint8_t  str38[0x10]; /* +0x38 string16 header (via 0x1401889c0) */
}; /* wire 5*4+1+12+1+str16 */
struct pw_f_s2c_case1a_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word */
    uint8_t  pad12[2];
    int32_t  f14;   /* +0x14 (= c2s f10) */
    int32_t  f18;   /* +0x18 (= c2s f14) */
    uint8_t  f1c_q[8]; /* +0x1c pair low qword (= c2s f18_q) */
    int32_t  f24;   /* +0x24 pair tail dword (= c2s f20) */
    uint8_t  b28;   /* +0x28 bool (= c2s b24) */
    uint8_t  pad29[3];
    int32_t  f2c;   /* +0x2c triple dword0 (= c2s f28 low dword) */
    int32_t  f30;   /* +0x30 triple dword1 (= c2s f28 high dword) */
    int32_t  f34;   /* +0x34 triple dword2 (= c2s f30) */
    uint8_t  b38;   /* +0x38 bool (= c2s b34) */
    uint8_t  pad39[3];
    uint8_t  str3c[0x10]; /* +0x3c string16 header */
}; /* alloc 0x40; wire u16+5*4+1+12+1=36B (str3c unstreamed in s2c body) */
struct pw_f_c2s_case0b_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 */
    int32_t  f14;   /* +0x14 */
    uint8_t  f18_q[8]; /* +0x18 pair low qword (movsd) */
    int32_t  f20;   /* +0x20 pair tail dword */
    float    f24;   /* +0x24 f32 */
    int32_t  f28;   /* +0x28 */
}; /* wire 28B (7*4) */
struct pw_f_s2c_case1b_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word */
    uint8_t  pad12[2];
    int32_t  f14;   /* +0x14 (= c2s f10) */
    int32_t  f18;   /* +0x18 (= c2s f14) */
    uint8_t  f1c_q[8]; /* +0x1c (= c2s f18_q) */
    int32_t  f24;   /* +0x24 (= c2s f20) */
    float    f28;   /* +0x28 (= c2s f24) */
    int32_t  f2c;   /* +0x2c (= c2s f28) */
}; /* alloc 0x30; wire u16+6*4=26B; obj end +0x30 */

/* session278: C2S 0x0c / S2C 0x14 attach_character_to_seat payloads (byte-verified
   this session). Correction to session277 applied blocks (cite serializer
   offsets, do not cite the old c09 view): the C2S 0x09 body dereferences no
   [r8+0x24] lane -- its 24B block is movups+movsd at ev+0x28 (session277
   ser09 dump @0x140231b56 guard / @0x140231b62 movups / @0x140231b6c movsd)
   and its tail dword is at ev+0x40. The applied pw_f_c2s_case09_payload
   (TYPES-F.h s277 block) places blk28 at +0x24 and f40 at +0x3c -- 4B low
   (missing +0x24 pad). This block supersedes that view (append-only, last
   block wins for readers; do not edit history in place). S2C 0x19 view is
   NOT corrected: it was walked title-verbatim in s277 (block at +0x28,
   f40 at +0x40) and is consistent with this session's read.
   Wire sizes past the 8B header. */
struct pw_f_c2s_case09_payload_v2 {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 veh id (host r8d) */
    int32_t  f14;   /* +0x14 (host r9d) */
    int32_t  f18;   /* +0x18 pair dword0 */
    int32_t  f1c;   /* +0x1c pair dword1 */
    int32_t  f20;   /* +0x20 pair dword2 */
    uint8_t  pad24[4]; /* +0x24..+0x27 gap (unstreamed; obj is 4B low) */
    uint8_t  blk28[0x18]; /* +0x28..+0x3f 24B block (movups+movsd) */
    int32_t  f40;   /* +0x40 */
}; /* sizeof 0x44, alloc 0x48; wire 48B (5*4 + 24 + 4) */
struct pw_f_c2s_case0c_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 (host r8d full dword) */
    int32_t  f14;   /* +0x14 (host r9d full dword) */
    int32_t  f18;   /* +0x18 (host stack20 dword) */
    uint8_t  f1c_q[8]; /* +0x1c pair low qword (movsd; = c2s pair) */
    int32_t  f24;   /* +0x24 pair tail dword */
}; /* sizeof 0x28, alloc 0x28; wire 24B (6*4); end +0x28 */
struct pw_f_s2c_case14_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word (streamed SECOND) */
    uint8_t  pad12[2];
    int32_t  f14;   /* +0x14 (streamed FIRST; = c2s f18) */
    int32_t  f18;   /* +0x18 (= c2s f10) */
    uint8_t  f1c_q[8]; /* +0x1c pair low qword (= c2s f1c_q) */
    int32_t  f24;   /* +0x24 pair tail dword (= c2s f24) */
    int32_t  f28;   /* +0x28 tail dword (stack20 dword copy) */
    uint8_t  pad2c[4];
}; /* alloc 0x30 (4B tail pad; obj end +0x2c); wire 26B (2+6*4) */

/* session279: C2S 0x0d / S2C 0x15 detach_character_from_seat payloads (byte-verified
   this session). C2S 0x0d serializer is the SHARED single-i32 codec slot0
   0x14021de90 (qword=38 homes incl vt 0x140b8f478 this session census; see
   SYMBOLS-F:433 + finding 2 -- do NOT mint a new serializer symbol for 0x0d;
   the struct below is the wire view only). Object extent +0x14 <= alloc 0x18
   (factory @0x14023526e alloc 0x18). Wire sizes past the 8B header. */
struct pw_f_c2s_case0d_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 (host r8d full dword -> S2C f14) */
}; /* sizeof 0x14, alloc 0x18; wire 4B (1*4); end +0x14 */
struct pw_f_s2c_case15_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word (streamed FIRST) */
    uint8_t  pad12[2];
    int32_t  f14;   /* +0x14 (streamed SECOND; = c2s f10) */
}; /* sizeof 0x18, alloc 0x18; wire 6B (2+4); end +0x18 */
/* session280: C2S 0x0e / S2C 0x0f attach_to_ladder payloads (byte-verified
   this session). C2S 0x0e serializer is the SHARED 7xi32 body slot0
   0x140231e00 (qword=2 homes: vt 0x140b12530 float_input + vt 0x140b747f8
   attach_to_ladder; SYMBOLS-F:800 stands -- no new C2S serializer symbol
   minted). S2C 0x0f serializer is the SHARED u16+6xi32 body slot0
   0x14021ee90 (qword=4 homes incl vt 0x140b899d0; SYMBOLS-F:803 stands --
   F _f addendum this session on qword=4). Host 0x0e is INLINE fan-out (no
   builder): alloc 0x30 + ctor 0x14021f380 + 7 stores + ring push via
   0x1408b8fa0 (reserve-or-grow helper, .pdata 0x1408b8fa0-0x1408b8ff0).
   Object extent +0x30 == alloc 0x30 both directions. Wire sizes past the 8B
   header. f24 in C2S is streamed as raw i32 bits (float bits verbatim per
   s277; host copies movsd, no conversion -- do not cite as float apply). */
struct pw_f_c2s_case0e_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 -> S2C f14 */
    int32_t  f14;   /* +0x14 -> S2C f18 */
    int32_t  f18;   /* +0x18 -> S2C f1c */
    uint8_t  f1c_q[8]; /* +0x1c pair low qword (movsd; = c2s) */
    int32_t  f24;   /* +0x24 pair tail dword / raw f32 bits -> S2C f2c */
    int32_t  f28;   /* +0x28 -> S2C f28 (out of offset order) */
}; /* sizeof 0x2c, alloc 0x30; wire 28B (7*4); end +0x2c */
struct pw_f_s2c_case0f_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word (streamed FIRST) */
    uint8_t  pad12[2];
    int32_t  f14;   /* +0x14 (= c2s f10) */
    int32_t  f18;   /* +0x18 (= c2s f14) */
    int32_t  f1c;   /* +0x1c (= c2s f18, low dword of pair) */
    int32_t  f20;   /* +0x20 (= c2s f1c_q high dword, movsd high) */
    int32_t  f24;   /* +0x24 (= c2s f24) */
    int32_t  f28;   /* +0x28 (= c2s f28) */
    int32_t  f2c;   /* +0x2c 7th streamed lane (= c2s f28) */
}; /* sizeof 0x30, alloc 0x30; wire 30B (2+7*4: u16 + 7xi32 streamed) -- see finding 3 (s277 wire gloss undercounts the +0x2c lane) */
/* session281: C2S 0x0f detach_from_ladder / S2C 0x10 detach_ladder payloads
   (byte-verified this session). C2S 0x0f serializer is the SHARED
   i32+12B body slot0 0x140226980 (qword=3; SYMBOLS-F:730 stands -- no new
   C2S serializer symbol minted). S2C 0x10 serializer is slot0 0x14021f3b0
   (qword=1 sole @vt 0x140b924b0; single-entry truncated vtable). Host 0x0f
   is BUILDER fan-out: stack 12B pair + dword + envelope word -> builder
   0x14022cb70 (alloc 0x28 stamp 0x10 vt 0x140b924b0) + ring push inline in
   builder (grow 0x1408e2260). C2S factory stamp 0x0f alloc via r8 (bound
   +0x20). Wire sizes past the 8B header. */
struct pw_f_c2s_case0f_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 -> S2C f14 (builder edi=r8d=ev+0x10) */
    uint8_t  f14_q[8]; /* +0x14 movsd pair (host stack copy) */
    int32_t  f1c;   /* +0x1c tail dword (= S2C f20) */
}; /* sizeof 0x20, alloc via r8 (codec bound +0x20); wire 16B (4+12); end +0x20 */
struct pw_f_s2c_case10_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word (streamed FIRST) */
    uint8_t  pad12[2];
    int32_t  f14;   /* +0x14 (= c2s f10) */
    uint8_t  f18_q[8]; /* +0x18 movsd pair low (= c2s f14_q) */
    int32_t  f20;   /* +0x20 (= c2s f1c) */
}; /* sizeof 0x24, alloc 0x28 (builder @0x14022cb8f); wire 18B (2+4+12); end +0x24 */
/* session282: C2S 0x10 attach_to_handle / S2C 0x11 attach_to_handle payloads
   (byte-verified this session). Host 0x10 is INLINE fan-out (alloc 0x30 +
   ctor 0x14021f470 stamp 0x11 vt 0x140b7c8e8 + stores + reserve push via
   0x1408b8fa0 @0x1408571ee), unlike 0x0f's builder. C2S serializer is
   5xi32+3xbool @0x1402320b0 (qword=1 sole @vt 0x140ba4e90; extend s278
   F:808 sibling note). S2C serializer is u16+5xi32+3xbool @0x14021f4a0
   (qword=1 sole @vt 0x140b7c8e8). Wire sizes past the 8B header. */
struct pw_f_c2s_case10_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 */
    int32_t  f14;   /* +0x14 */
    int32_t  f18;   /* +0x18 (movsd lo in host spine) */
    int32_t  f1c;   /* +0x1c (movsd hi in host spine) */
    int32_t  f20;   /* +0x20 */
    uint8_t  b24;   /* +0x24 bool (sete ==1) */
    uint8_t  b25;   /* +0x25 bool */
    uint8_t  b26;   /* +0x26 bool */
    uint8_t  pad27;
}; /* sizeof 0x28, alloc 0x28 (factory @0x14023530f); wire 23B (5*4+3); end +0x27 */
struct pw_f_s2c_case11_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word (streamed FIRST) */
    uint8_t  pad12[2];
    int32_t  f14;   /* +0x14 */
    int32_t  f18;   /* +0x18 */
    int32_t  f1c;   /* +0x1c (movsd lo in host spine) */
    int32_t  f20;   /* +0x20 (movsd hi in host spine) */
    int32_t  f24;   /* +0x24 */
    uint8_t  b28;   /* +0x28 bool (streamed LAST) */
    uint8_t  b29;   /* +0x29 bool (streamed FIRST of the bool trio) */
    uint8_t  b2a;   /* +0x2a bool */
    uint8_t  pad2b;
}; /* sizeof 0x2c, alloc 0x30 (host inline @0x1408571ab); wire 25B (2+5*4+3); end +0x2b */
/* session283: C2S 0x11 attach_to_scope / S2C 0x12 attach_to_scope payloads
   (byte-verified this session). Host 0x11 is BUILDER fan-out
   (builder 0x14022cc40 stamp 0x12 vt 0x140b06a88 + grow/div-insert inline),
   unlike 0x10's inline alloc+ctor. C2S serializer is the SHARED 5xi32 body
   slot0 0x140226400 (qword=3; F:441/F:735 hook_fish rows stand -- no new
   C2S serializer symbol minted, _f addendum only). S2C serializer is
   u16+5xi32 @0x14021f730 (qword=1 sole @vt 0x140b06a88). Wire sizes past
   the 8B header. */
struct pw_f_c2s_case11_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 -> S2C f14 (r8d) */
    int32_t  f14;   /* +0x14 -> S2C f18 (r9d) */
    int32_t  f18;   /* +0x18 (movsd lo, stack pair) -> S2C f1c lo */
    int32_t  f1c;   /* +0x1c (movsd hi, stack pair) -> S2C f1c hi */
    int32_t  f20;   /* +0x20 -> S2C f24 */
}; /* sizeof 0x24, alloc 0x28 (factory @0x14023534e); wire 20B (5*4); end +0x24 */
struct pw_f_s2c_case12_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word (streamed FIRST) */
    uint8_t  pad12[2];
    int32_t  f14;   /* +0x14 (= c2s f10) */
    int32_t  f18;   /* +0x18 (= c2s f14) */
    int32_t  f1c;   /* +0x1c (movsd lo = c2s f18, via stack pair) */
    int32_t  f20;   /* +0x20 (movsd hi = c2s f1c, via stack pair) */
    int32_t  f24;   /* +0x24 (= c2s f20) */
}; /* sizeof 0x28, alloc 0x28 (builder @0x14022cc5f); wire 22B (2+5*4); end +0x28 */
/* session284: C2S 0x12 detach_from_scope / S2C 0x13 detach_from_scope payloads
   (byte-verified this session). Host 0x12 is BUILDER fan-out with an
   envelope-only payload (builder 0x14022cd20 stamp 0x13 vt 0x140b961e0 +
   grow/div-insert inline); no C2S payload lanes beyond the header. C2S
   serializer is the empty ret body slot0 0x14008fce0 (infinite qword family;
   slot1+ is not a codec -- do not cite a codec). S2C serializer is the
   SHARED u16-only body slot0 0x14021e660 (qword=4; F:575
   player_disconnected row stands -- no new S2C serializer symbol minted,
   _f addendum only). Wire sizes past the 8B header. */
struct pw_f_c2s_case12_payload {
    uint8_t  pad00[0x10];
}; /* sizeof 0x10, alloc 0x10 (factory @0x140235382); wire 0B (empty ret @0x14008fce0); end +0x10 */
struct pw_f_s2c_case13_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word (ONLY lane; streamed FIRST) */
    uint8_t  pad12[6];
}; /* sizeof 0x18, alloc 0x18 (builder @0x14022cd35); wire 2B (u16 only); end +0x12 */
/* session285: C2S 0x13 attach_character_to_character / S2C 0x0e
   attach_character_to_character payloads (byte-verified this session).
   Host 0x13 is a COMPOUND case: lookup-or-apply THEN builder fan-out
   (lookup 0x140547050 by [ev+0x14] in [game+0x18438] ring; miss -> loop
   tail 0x14085d772 with NO fan-out; tag [obj+8]==0x48 -> apply 0x1405d4f90
   (third arg r9d=[obj+0x580]) else apply 0x1405d4a70 (2 args); then
   unconditional per-peer builder 0x14022cdc0 fan-out). C2S serializer
   SHARED 2xI32 body slot0 0x14021fde0 (qword=15; F:372/F:442 rows stand --
   _f addendum only). S2C serializer slot0 0x14021f870 (SHARED qword=2
   with S2C 0x0d character_follow_character vt 0x140b66a90 -- body walked
   this session for the 0x0e home; 0x0d lanes NOT cited). Wire sizes
   past the 8B header. */
struct pw_f_c2s_case13_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 id A (S2C 0x0e +0x14 source); streamed FIRST */
    int32_t  f14;   /* +0x14 id B / lookup key (S2C 0x0e +0x18 source) */
}; /* sizeof 0x18, alloc 0x18 (factory @0x1402353b6); wire 8B (2xI32 @0x14021fde0); end +0x18 */
struct pw_f_s2c_case0e_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word (u16, streamed FIRST) */
    uint8_t  pad12[2];
    int32_t  f14;   /* +0x14 <- C2S f10 (builder edi=r8d=[rsi+0x10]) */
    int32_t  f18;   /* +0x18 <- C2S f14 (builder esi=r9d=[rsi+0x14]) */
    uint8_t  pad1c[4];
}; /* sizeof 0x20, alloc 0x20 (builder @0x14022cde4); wire 10B (u16+I32+I32 @0x14021f870); end +0x1c */
/* session286: C2S 0x14 character_follow_character / S2C 0x0d
   character_follow_character payloads (byte-verified this session).
   Host 0x14 is a pure per-peer builder fan-out (no lookup/apply leg;
   contrast C2S 0x13 s285 compound). C2S serializer SHARED 2xI32 body
   slot0 0x14021fde0 (qword=15; F:372/F:442/F:445/F:835 rows stand --
   _f addendum for the 0x14 home only). S2C serializer slot0
   0x14021f870 (SHARED qword=2 with S2C 0x0e attach_character_to_character
   vt 0x140b5dd28; F-minted for the 0x0e home s285 -- _f addendum for
   the 0x0d home). Wire sizes past the 8B header. */
struct pw_f_c2s_case14_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 leader id (S2C 0x0d +0x14 source); streamed FIRST */
    int32_t  f14;   /* +0x14 follower id (S2C 0x0d +0x18 source) */
}; /* sizeof 0x18, alloc 0x18 (factory @0x1402353ee); wire 8B (2xI32 @0x14021fde0); end +0x18 */
struct pw_f_s2c_case0d_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 envelope sender word (u16, streamed FIRST) */
    uint8_t  pad12[2];
    int32_t  f14;   /* +0x14 <- C2S f10 (builder edi=r8d=[rsi+0x10]) */
    int32_t  f18;   /* +0x18 <- C2S f14 (builder esi=r9d=[rsi+0x14]) */
    uint8_t  pad1c[4];
}; /* sizeof 0x20, alloc 0x20 (builder @0x14022cea4); wire 10B (u16+I32+I32 @0x14021f870); end +0x1c */
/* session287: C2S 0x15 use_workbench payload (byte-verified this
   session). Host 0x15 is a DIRECT-CALL case into
   host_apply_request_use_workbench 0x140783f30 (SYMBOLS-F:176 s105
   stands; head+tail re-walked this session, mids sighted only --
   CONFLICTS.md:1377 F-vs-K stands without settlement). C2S
   serializer is the SHARED single-i32 body slot0 0x14021de90
   (qword=38; SYMBOLS-F:433 s192 stands -- _f addendum for the 0x15
   home only; CONFLICTS.md:490 stands). S2C outer subtype-0xd
   use_workbench (vt 0x140b8fd68 slot0 0x14023c390, maker
   0x14023dae0) is a DIFFERENT direction/codec -- do not merge.
   Wire size past the 8B header. */
struct pw_f_c2s_case15_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 workbench key (callee edx=[rsi+0x10] @0x1407840d4 -> lookup 0x14056adf0); streamed ONLY lane */
    uint8_t  pad14[4];
}; /* sizeof 0x18, alloc 0x18 (factory @0x140235426); wire 4B (1xI32 @0x14021de90); end +0x14 */
/* session288: C2S 0x16 use_wardrobe payload (byte-verified this
   session). Host 0x16 is a COMPOUND callee-THEN-fan-out case:
   callee host_apply_request_use_wardrobe 0x140788d90 (SYMBOLS-F:179
   s104 stands; FULL body re-walked this session: ring broadcast,
   no sender filter) THEN case pair-key fan-out (session286_host15_head
   lines 10+). Contrast 0x15 (s287 direct-call, lookup+apply inside
   callee) and 0x14 (s286 pure fan-out): 0x16 has BOTH a callee leg
   and a case-body fan-out leg -- do not merge.
   C2S serializer slot0 is the bare-ret stub 0x14008fce0
   (qword census this session: E8=71/E9=11/qword=6386 because the
   stub address appears in .pdata/code -- F _f addendum
   c_client_to_server_request_use_wardrobe_serialize_f records the
   0x16 home only; CONFLICTS.md:12 A/F/I row for 0x14008fce0 stands
   without settlement). S2C subtype-0x60 use_wardrobe (vt
   0x140b9fc20 slot0 0x14021e660) is a DIFFERENT direction/codec
   (1xU16, qword=4; CONFLICTS.md:491 stands) -- do not merge.
   Wire size past the 8B header. */
struct pw_f_c2s_case16_payload {
    uint8_t  pad00[0x10];
}; /* sizeof 0x10, alloc 0x10 (factory @0x140235872 stub stamp @0x140235883 vt 0x140b8fcb0); wire 0B (slot0 0x14008fce0 bare ret 3B, zero lanes); end +0x10 == alloc */
struct pw_f_s2c_wardrobe_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 wardrobe-user peer id (builder bx=edx @0x14022d1bf -> [obj+0x10] @0x14022d1ef; serializer guard>=2 @0x14021e660) */
    uint8_t  pad12[6];
}; /* sizeof 0x18, alloc 0x18 (builder 0x14022d1b0 stamp 0x60 @0x14022d1d7); wire 2B (1xU16 @0x14021e660); end +0x12 */
/* session289: C2S 0x17 leave_wardrobe payload (byte-verified this
   session). Host 0x17 is a DIRECT-CALL case (contrast 0x16 compound
   callee-THEN-fan-out s288, 0x15 direct-call with gated callee s287,
   0x14 pure fan-out s286): case body 0x14085786c-0x14085788c is 9
   insns staging rcx=[[r15+0xce190]+0x38], stack20=rsi (event),
   r9w=(u16)[r13+0x10] envelope, r8=rdi, rdx=r14, call
   host_apply_request_leave_wardrobe 0x140788e00 (SYMBOLS-F:180 s104
   CORRECTED caller-site row stands; FULL body re-walked this
   session), jmp loop-tail 0x14085d772. ZERO case-body fan-out, ZERO
   case-body gates. The callee is a full-ring INLINE-alloc broadcast
   of S2C 0x61 leave_wardrobe (no sender filter, no banned test, no
   payload compare beyond a silent blob copy guard) -- do not merge
   with 0x15's gated callee (0x140783f30) or 0x16's builder-calling
   callee (0x140788d90, which never reads its stack20 event).
   C2S serializer slot0 0x140220e70 is a 10B thunk tail-jmping the
   shared blob helper 0x140188f40 (SYMBOLS-F:453 s194 F row stands;
   CONFLICTS.md:500 F-vs-I row stands without settlement; this
   session appends a re-verification addendum only). S2C 0x61
   serializer slot0 0x14021fd90 is a DIFFERENT direction/codec (u16 +
   blob tail-jmp same helper, qword=1 sole home, recorded via this
   TYPES block only -- no symbol minted this session) -- do not merge.
   Wire size past the 8B header. */
struct pw_f_c2s_case17_payload {
    uint8_t  pad00[0x10];
    void*    blob_ptr;   /* +0x10 blob ptr (thunk lea obj+0x10 @0x140220e73 -> helper 0x140188f40; factory zero-stores r14 @0x1402358c7) */
    int32_t  blob_len;   /* +0x18 blob len u32-prefixed on wire (helper remaining<4 silent skip @0x140188f67; factory zero-stores r14d @0x1402358cb) */
    uint8_t  pad1c[4];
}; /* sizeof 0x20, alloc 0x20 (factory @0x1402358a6: rcx=r8=0x20 @0x140234edb + call 0x14095ca68 @0x1402358a9, stamp 0x17 @0x1402358b5 vt 0x140b4d3e8, zero-stores @0x1402358c7/cb, NO slot0 vcall, jmp shared append 0x140234fc3); wire 4B+blob (1xU32 len + blob bytes via 0x140188f40); end +0x1c <= alloc */
struct pw_f_s2c_leave_wardrobe_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 leaving peer id (callee-inline: r15w=r9w @0x140788e21 -> [obj+0x10] @0x140788ea0; serializer guard>=2 @0x14021fd96) */
    uint8_t  pad12[6];
    void*    blob_ptr;   /* +0x18 blob ptr (serializer add $0x18,%rdx @0x14021fdc8 -> helper 0x140188f40; callee zero-stores r12 @0x140788e99) */
    int32_t  blob_len;   /* +0x20 blob len (callee zero-stores r12d @0x140788e9c; 0x14017b3c0 copy from r13+0x10 @0x140788ea5-a9) */
    uint8_t  pad24[4];
}; /* sizeof 0x28, alloc 0x28 (callee-inline: ecx=0x28 @0x140788e6c + call 0x14095ca68 @0x140788e71, stamp 0x61 @0x140788e7e vt 0x140b7d190); wire 2B+4B+blob (1xU16 + u32-prefixed blob via 0x140188f40 @0x14021fdcf); end +0x24 <= alloc */
/* session290: C2S 0x18 teleport payload (byte-verified this
   session). Host 0x18 is a COUNTED-INDEXED builder fan-out (contrast
   0x17 s289 direct-call inline broadcast, 0x16 s288 compound
   callee-THEN-fan-out, 0x11 s283 pair-walk builder fan-out): case body
   0x140857407-0x140857464 walks [rdi+0x1c0] by index (count
   [r14+0x10] @0x140857412, elem 0x1408b0b80 @0x140857423,
   SYMBOLS-F:201), copying the C2S 24B block (movups/movsd from
   [rsi+0x10] -> stack [rbp+0x1100]) and calling builder 0x14022d780
   (SYMBOLS-F:61) per peer with flag r9d=0 (constant), envelope
   (u16)[r13+0x10] as data. ZERO sender-match, ZERO banned test, ZERO
   0x140296910/0x1401e7ce0/0x1401e7d70, ZERO local apply. The C2S
   serializer slot0 0x140222db0 is the SHARED 24B-block body (qword=5
   homes incl vt 0x140b110d8 this home; SYMBOLS-F:438 F row +
   CONFLICTS.md:509 stand without settlement; this session appends an
   F-lane _f addendum for the teleport home only). S2C 0x55
   teleport_player serializer slot0 0x14021ffe0 is a DIFFERENT
   direction/codec (u16 + 24B + bool, qword=1 sole home, recorded via
   this TYPES block only -- no symbol minted this session) -- do not
   merge. Wire sizes past the 8B header. */
struct pw_f_c2s_case18_payload {
    uint8_t  pad00[0x10];
    uint8_t  vec10[0x18]; /* +0x10..+0x27 24B block only (serializer guard>=0x18 @0x140222db0, movups+movsd @0x140222dc0/cc; factory zero-stores r14 @0x140235481-89) */
}; /* sizeof 0x28, alloc 0x28 (factory @0x14023545e: ecx=0x28 @0x14023545e + call 0x14095ca68 @0x140235463, stamp 0x18 @0x14023546f vt 0x140b110d8, zero-stores [obj+0x10]..[obj+0x20] @0x140235481-89, slot0 vcall @0x140235496, jmp shared append 0x140234fce); wire 24B (1x24B block via 0x140222db0); end +0x28 == alloc exact-fit */
struct pw_f_s2c_teleport_player_payload {
    uint8_t  pad00[0x10];
    uint16_t f10;   /* +0x10 peer id (builder: ebx=movzwl %dx @0x14022d79a -> [obj+0x10] @0x14022d7db; serializer guard>=2 @0x14021ffed) */
    uint8_t  pad12[6];
    uint8_t  vec18[0x18]; /* +0x18..+0x2f 24B block (builder: [rdi]/[rdi+8]/[rdi+0x10] -> +0x18/+0x20/+0x28 @0x14022d7e0-f3; serializer guard>=0x18 @0x140220026, movups+movsd @0x140220030/3d) */
    uint8_t  flag30; /* +0x30 bool-normalized (builder: esi=movzbl %r9b @0x14022d793 -> [obj+0x30] @0x14022d7f7; host case passes r9d=0 @0x14085744e; serializer sete-normalize @0x14022006f-74) */
    uint8_t  pad31[7];
}; /* sizeof 0x38, alloc 0x38 (builder @0x14022d780: ecx=0x38 @0x14022d7a0 + call 0x14095ca68 @0x14022d7a5, stamp 0x55 @0x14022d7b2 vt 0x140b81218); wire 2B+24B+1B (1xU16 + 24B block + bool via 0x14021ffe0); end +0x31 <= alloc */
/* session291: C2S 0x19 purchase_island payload (byte-verified this
   session). Host 0x19 is a GATED LOOKUP-OR-APPLY-THEN-PAIR-WALK-FAN-OUT
   (contrast 0x18 s290 counted-indexed pure fan-out, 0x17 s289
   direct-call stub, 0x16 s288 compound callee-then-fan-out, 0x11 s283
   pair-walk builder fan-out): case body 0x14085762c-0x140857773 does
   rotating-entry 0x1408b9b10 (edx=0) + vec2-set 0x14017a6b0 + tile
   lookup 0x140578f80 (null je loop-tail 0x140856d2f), then computes
   the apply free-flag from singleton [singleton+8] (0x140296910 thunk
   -> 0x140296940 -> 0x140d06810) OR ev bool [rsi+0x18], calls apply
   0x1406a3dc0 (SYMBOLS-F:171; E8=2 sole callers 0x19+0x1a), and only
   on al!=0 does the pair-walk fan-out over [rdi+0x1c0] (helpers
   0x1408afea0/0x1408afe90/0x14089d1c0/0x1408af590/0x14089d1e0) with
   per-peer builder 0x14022daa0 (S2C 0x4a purchase_island, vt
   0x140aefce8) unconditional + builder 0x14022d250 (S2C 0x62
   set_currency, vt 0x140b5e208) gated [peer+0xa0]==0. ZERO
   envelope/sender read (r13 never touched in case body), ZERO
   sender-match, ZERO 0x1401e7ce0/0x1401e7d70. The C2S serializer
   slot0 0x140221180 is the SHARED {i32,i32,bool} body (qword=6 homes
   incl vt 0x140b74980 purchase_island this home, COL 0x140be0b10 TD
   0x140cdc540; SYMBOLS-F:716 + CONFLICTS.md:501 stand without
   settlement; this session appends an F-lane _f addendum for the
   purchase_island home only). The S2C 0x4a/0x62 builders both use the
   SHARED 2xI32 body 0x14021fde0 (qword=15; SYMBOLS-F:372/:442/:445/
   :835 stand -- no new S2C serializer symbol minted this session) --
   different direction/codecs from C2S 0x19; do not merge. Wire sizes
   past the 8B header. */
struct pw_f_c2s_case19_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 grid x (factory: [obj+0x10]=r14 qword-zero @0x1402354f3 then slot0 overwrite; serializer guard>=4 @0x14022118d store @0x140221199; host: [rsi+0x10]->edx @0x140857641 into vec2-set) */
    int32_t  f14;   /* +0x14 grid y (serializer guard>=4 @0x1402211c2 store @0x1402211ce; host: [rsi+0x14]->r8d @0x14085763d) */
    uint8_t  flag18; /* +0x18 bool-normalized ==1 (factory: movb $0,0x18 @0x1402354f7; serializer sete-normalize @0x1402211f1-f6 / read-normalize @0x140221213-220; host: cmpb $0,0x18(rsi) @0x140857679 free-flag OR-leg) */
    uint8_t  pad19[7];
}; /* sizeof 0x20, alloc r8-derived (factory @0x1402354d2: rcx=r8 -> call 0x14095ca68 @0x1402354d5, stamp 0x19 @0x1402354e1 vt 0x140b74980, [obj+0x10]=r14 @0x1402354f3, byte [obj+0x18]=0 @0x1402354f7, slot0 vcall @0x140235504, jmp shared append 0x140234fce, owner .pdata 0x140234dd0-0x140236ec8 pefile; r8 value NOT walked this session -- do NOT cite an imm alloc size); wire 9B (4+4+1 via 0x140221180); end +0x19 <= alloc */
struct pw_f_s2c_purchase_island_payload {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 grid x (builder 0x14022daa0: ebx=edx -> [obj+0x10] @0x14022dae4 after dead zero @0x14022dae0; serializer 0x14021fde0 @0x14021fdf7) */
    int32_t  f14;   /* +0x14 grid y (builder: [rsp+0x3c]->[obj+0x14] @0x14022dae7-eb; serializer @0x14021fe29) */
}; /* sizeof 0x18, alloc 0x18 (builder @0x14022daa0: ecx=0x18 @0x14022daba + call 0x14095ca68 @0x14022dabf, stamp 0x4a @0x14022dacc vt 0x140aefce8); wire 8B (2xI32 via 0x14021fde0); end +0x18 == alloc exact-fit */
struct pw_f_s2c_set_currency_payload_case19 {
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 balance (builder 0x14022d250: ebx=edx -> [obj+0x10] @0x14022d297; host passes [r15+0xcdbe8] @0x140857740) */
    int32_t  f14;   /* +0x14 second value (builder: edi=r8d -> [obj+0x14] @0x14022d29b; host passes [r15+0xcdbec] @0x140857739) */
}; /* sizeof 0x18, alloc 0x18 (builder @0x14022d250: ecx=0x18 @0x14022d26d + call 0x14095ca68 @0x14022d272, stamp 0x62 @0x14022d27f vt 0x140b5e208); wire 8B (2xI32 via 0x14021fde0); end +0x18 == alloc exact-fit. Same wire shape as purchase_island above; distinct vt/stamp/builder -- share the struct shape only, do not merge the classes. */
/* session293: C2S 0x1a purchase_islands_all payload (byte-verified
   this session). Host 0x1a is a SINGLETON-SET-THEN-ROTATING-ENTRY
   ITERATED-APPLY-THEN-PAIR-WALK-FAN-OUT (contrast 0x19 s291
   gated lookup-or-apply-then-pair-walk-fan-out, 0x18 s290
   counted-indexed pure fan-out, 0x17 s289 direct-call stub):
   case body 0x140857466-0x140857627 sets singleton byte
   [singleton+9]=1 via thunk 0x140296910 @0x140857466-6b, then
   iterates r14d=0,1 over the two rotating entries of
   [r15+0x18578] (0x1408b9b10, stride 0x270): inner pair-walk over
   [rot+0x70] (helpers 0x1408afea0/0x1408afe90/0x14089d1c0/
   0x1408af590/0x14089d1e0); per-tile gates rsi!=0, [rsi+0xcc]!=0,
   [rsi+0xcd]==0 (je/jne 0x1408575ef); apply 0x1406a3dc0
   (SYMBOLS-F:171) with stack20 flag literal 1 (movb $1,0x20(rsp)
   @0x140857514) and rdx=r13=stack[-0x78] (caller r14 home, saved/
   never-read in apply per F:171 -- do NOT cite as input); on
   al!=0 a nested pair-walk over [rdi+0x1c0] fans out builder
   0x14022daa0 (S2C 0x4a purchase_island, vt 0x140aefce8) with the
   vec2-copy result dword [rax] from helper 0x140572350 (NO .pdata,
   E8=1 sole @0x140857590; copies [rcx+0xc]->[rdx] and
   [rcx+0x10]->[rdx+4] where rcx=rsi tile, rdx=lea[rbp+0xfc8])
   UNCONDITIONAL, plus builder 0x14022d250 (S2C 0x62 set_currency,
   vt 0x140b5e208) gated [peer+0xa0]==0. Envelope r13 is read once
   @0x140857474 into the apply rdx dead slot; r13 is NOT forwarded
   to either builder (contrast 0x18 s290 envelope-forwarded fan-out).
   ZERO sender-match, ZERO 0x1401e7ce0/0x1401e7d70. The C2S
   serializer slot0 0x14008fce0 is the bare-ret stub (alloc 0x10 ==
   header, zero lanes; SYMBOLS-F:434 + CONFLICTS.md:12 stand
   without settlement; this session appends an F-lane _f addendum
   for the purchase_islands_all home only). Two consecutive
   identical 0x1a requests re-run the whole two-entry sweep (the
   [singleton+9]=1 store and the apply [tile+0xcd]=1 entries are
   idempotent on the second sweep -- recorded shapes). Wire size
   past the 8B header. */
struct pw_f_c2s_case1a_payload {
    uint8_t  pad00[0x10];
}; /* sizeof 0x10, alloc 0x10 exact (factory @0x14023549e: ecx=0x10 @0x14023549e + call 0x14095ca68 @0x1402354a3, stamp 0x1a @0x1402354af vt 0x140b145e8, slot0 vcall *(%r8) @0x1402354ca, jmp shared append 0x140234fce, owner .pdata 0x140234dd0-0x140236ec8 pefile; factory copies NOTHING into the object -- no [obj+..] store in factory body); wire 0B (bare-ret stub 0x14008fce0); end +0x10 == alloc exact-fit */
/* session294: C2S 0x1b get_vehicle_data payload (byte-verified
   this session). Host 0x1b is a DIRECT-CALL stub (contrast 0x1a
   s293 singleton-set-then-iterated-apply-then-pair-walk-fan-out,
   0x19 s291 gated lookup-or-apply-then-pair-walk-fan-out, 0x17
   s289 direct-call inline broadcast): case body
   0x140857891-0x1408578b1 (8 insns) stages rcx=[[r15+0xce190]+0x38],
   rdx=r14, r8=rdi, r9d=(u16)[r13+0x10] envelope, stack20=rsi event,
   then call apply 0x140787540 (SYMBOLS-F:177 s104 stands, FULL
   body re-walked verbatim this session; .pdata
   0x140787540-0x140787faf, E8=1 sole @0x1408578ac) and jmp
   loop-tail 0x14085d772. ZERO case-body fan-out, ZERO case-body
   gates. The callee looks up BOTH vehicle rings by the request
   vehicle id dword [req+0x10] (ring-A {items+0x4cb0,cap+0x4cb8,
   head+0x4cbc,count+0x4cc0} div-indexed, ring-B {items+0x30,
   cap+0x38,head+0x3c,count+0x40}); either null -> ret
   @0x140787f7f. It serializes the vehicle (alloc 0x4a0 + ctor
   0x140190570, serialize context {+0xbb670,+0x64d0} + dword 5,
   key string "vehicle" @0x140b858f8 via 0x140911b90, compress
   blob via 0x14021ce40), collects the per-entry file loop
   (key "bin" @0x140b8596c), then selects the recipient by
   scanning the peer ring {items+0x1c0,cap+0x1c8,head+0x1cc,
   count+0x1d0} for [peer+0x80]==sender u16 (cmp @0x140787ba7)
   -- SENDS VEHICLE DATA ONLY TO THE SENDER (no broadcast).
   On a hit it allocs a growable 0xf00000 buf, calls population
   helper 0x1404c7990, finds the sender's vehicle-state entry
   (32B-stride ring at [peer+0x148]), and builds an inline
   S2C 0xc set_vehicle_data object (alloc 0x50, stamp 0xc
   @0x140787d98, vt 0x140b73c50 slot0 0x14023c270 -- different
   direction/codec, do NOT merge with C2S 0x1b) with
   obj+0x10=[vehicle+4], bytes [vehicle+0xd1]/[vehicle+0xd4]
   -> obj+0x48/0x49, blob into ring at [sender peer+0x98]+0xf0.
   ZERO sender-vs-vehicle-owner check: any sender naming any
   loaded vehicle id receives its serialized bin (data
   disclosure recorded; see PROGRESS-F session104 finding 2 +
   this session). ZERO 0x140296910/0x1401e7ce0/0x1401e7d70 in
   case + callee + both serializers. The C2S serializer slot0
   0x14021de90 is the SHARED single-i32 codec (alloc 0x18,
   single i32 lane ev+0x10; SYMBOLS-F:433 + CONFLICTS.md:492
   stand without settlement; this session appends an F-lane _f
   addendum for the get_vehicle_data home only). Wire size past
   the 8B header. */
struct pw_f_c2s_case1b_payload {
    uint8_t  pad00[0x10];
    int32_t  vehicle_id10; /* +0x10 (factory: [obj+0x10]=r14d @0x14023552f then slot0 overwrite; serializer guard>=4 @0x14021de90 store @0x14021dea6; apply: mov 0x10(%r14),%r11d @0x14078759e dual-ring lookup key) */
    uint8_t  pad14[4];
}; /* sizeof 0x18, vehicle_id10=0x10; alloc 0x18 (factory @0x14023550c: ecx=0x18 @0x14023550c + call 0x14095ca68 @0x140235511, stamp 0x1b @0x14023551d vt 0x140b6b628 [obj+0x10]=r14d @0x14023552f slot0 vcall @0x14023553c, jmp shared append 0x140234fce, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire 4B (single i32, shared codec 0x14021de90); end +0x14 <= alloc. S2C 0xc set_vehicle_data (vt 0x140b73c50 slot0 0x14023c270, inline alloc 0x50 in apply @0x140787d86) is a different direction/codec -- do not merge */
/* session295: C2S 0x1c edit_vehicle payload (byte-verified this
   session). Host 0x1c is a DIRECT-CALL staging stub like 0x1b (s294)
   and 0x17 (s289): case body 0x1408578b6-0x1408578ee (11 insns)
   stages rcx=[[r15+0xce190]+0x38], rdx=r14, r8=rdi,
   r9=lea[r15+0xce5d0] (editor ctx), stack20=lea[r15+0xce600],
   stack28=(u16)[r13+0x10] envelope sender word, stack30=rsi event,
   then call apply 0x140787fb0 (SYMBOLS-F:178 s104 stands, FULL body
   re-walked verbatim this session; .pdata 0x140787fb0-0x140788d84,
   E8=1 sole @0x1408578e9) and jmp loop-tail 0x14085d772. The callee
   closes any prior editor session (hide_keypad_input event via
   enqueue 0x140236ed0), nulls the peer subobj ptrs world+0x558/
   +0x560 UNCONDITIONALLY, resolves the sender peer by
   [peer+0x80]==sender-u16 (cmp @0x1407880d3 -- recipient/stamp
   selection, NOT authorization), dual-ring-looks-up the request
   vehicle id dword [req+0x10] (ring-B {items+0x30,cap+0x38,
   head+0x3c,count+0x40} hit -> r15 @0x140788100, ring-A
   {items+0x4cb0,cap+0x4cb8,head+0x4cbc,count+0x4cc0} hit -> rsi
   @0x140788132), then gates: all three non-null @0x140788163/16c/175,
   state==5 dword[rsi+0x10] @0x14078817e, [rsi+8]!=0 +
   dword[that+0x10]>0 @0x140788188/195, byte[rsi]==0 @0x14078819f,
   helper 0x1404c8710([rsi+8])==0 @0x1407881ab; any fail -> exit
   0x140788d53. After proximity/tile/workbench checks it serializes
   via 0x1404c1a30 @0x14078840c and builds an INLINE S2C 0xd
   use_workbench object (alloc 0x48, stamp 0xd @0x140788b6c, vt
   0x140b8fd68 slot0 0x14023c390 -- different direction/codec, do
   NOT merge with C2S 0x1c; SYMBOLS-F:75 s81 stands) delivered to
   the SENDER's [peer+0x98]+0xf0 queue (ring push @0x140788bfb),
   while every peer with byte[peer+0xa0]==0 gets currency/teleport-
   denied maker 0x14022d250 @0x140788b2d and the sender ALSO gets
   teleport maker 0x14022d780 @0x140788c2c. ZERO sender-vs-vehicle-
   owner check: any sender naming any loaded vehicle id passing
   state==5/proximity gates enters edit mode on it (see
   PROGRESS-F session104 finding 3 + this session). ZERO
   0x140296910/0x1401e7ce0/0x1401e7d70 in case + callee + both
   serializers. The C2S serializer slot0 0x14021de90 is the SHARED
   single-i32 codec (alloc 0x18, single i32 lane ev+0x10;
   SYMBOLS-F:433 + CONFLICTS.md:492 stand without settlement; this
   session appends an F-lane _f addendum for the edit_vehicle home
   only). Wire size past the 8B header. */
struct pw_f_c2s_case1c_payload {
    uint8_t  pad00[0x10];
    int32_t  vehicle_id10; /* +0x10 (factory: [obj+0x10]=r14d @0x140235567 then slot0 overwrite; serializer guard>=4 @0x14021de90 store @0x14021dea6; apply: ring-B cmp @0x14078811a + ring-A cmp @0x140788155 both keyed by dword[rbx+0x10] with rbx=[rbp+0xf0] @0x14078800b; prior-session close cmp @0x140788025 vs [its+0x250]+0x178) */
    uint8_t  pad14[4];
}; /* sizeof 0x18, vehicle_id10=0x10; alloc 0x18 (factory @0x140235544: ecx=0x18 @0x140235544 + call 0x14095ca68 @0x140235549, stamp 0x1c @0x140235555 vt 0x140b7fc20 [obj+0x10]=r14d @0x140235567 slot0 vcall @0x140235574, jmp shared append 0x140234fce, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire 4B (single i32, shared codec 0x14021de90); end +0x14 <= alloc. S2C 0xd use_workbench (vt 0x140b8fd68 slot0 0x14023c390, inline alloc 0x48 in apply @0x140788b60) is a different direction/codec -- do not merge */
struct pw_f_s2c_case0d_payload { /* S2C 0xd use_workbench (inline-built in apply 0x140787fb0 sender leg; SYMBOLS-F:75 s81 codec stands -- walked this session head+tail into blob tail-jmp 0x140188f40) */
    uint8_t  pad00[0x10];
    uint16_t sender10;   /* +0x10 (apply: zeroed @0x140788b7f then (u16)sender -> obj+0x10 @0x140788ba3; codec: u16 exchange guard>=2 @0x14023c3a1 store @0x14023c3ad) */
    uint8_t  pad12_pad13[2];
    double   transform18[3]; /* +0x18 (apply: movsd xmm6/xmm8/xmm7 -> obj+0x18/0x20/0x28 @0x140788ba7/bb2; codec: 0x18-byte movups/movsd exchange @0x14023c3e1-ed) */
    int32_t  key30;       /* +0x30 (apply: [editor+0x120] -> obj+0x30 @0x140788bb7; codec: i32 exchange guard>=4 @0x14023c41c store @0x14023c42e) */
    uint8_t  pad34[4];
    struct pw_f_blob_ptr_len blob38; /* +0x38 (apply: zero pair @0x140788b92-99 then blob copy 0x14017b3c0 @0x140788bbe; codec: tail add $0x38,%rdx -> jmp 0x140188f40 @0x14023c446-4d; 16B {ptr,len} delta-blob struct, cf TYPES-F:332 def) */
}; /* sizeof 0x48, sender10=0x10 transform18=0x18 key30=0x30 blob38=0x38; alloc 0x48 (apply @0x140788b5b: ecx=0x48 + call 0x14095ca68 @0x140788b60, movl $0xd,0x8(rax) @0x140788b6c, vt 0x140b8fd68 @0x140788b73-7a); codec slot0 0x14023c390 (NO .pdata, qword=1 sole @vt, E8=0/E9=0 pefile this session); wire 2+0x18+4+blob past header. C2S 0x1c edit_vehicle (vt 0x140b7fc20 slot0 0x14021de90 shared single-i32, alloc 0x18) is a different direction -- do not merge */
/* session296: C2S 0x1d teleport_vehicle payload (byte-verified this session). Host 0x1d is a DIRECT-CALL staging stub (case body 0x1408578f3-0x14085791f, 9 insns): r9=lea[r15+0xce5d0], rcx=[[r15+0xce190]+0x38], stack28=rsi event, stack20=(u16)[r13+0x10] envelope sender-as-qword, r8=rdi, rdx=r14, call apply 0x140789180 (SYMBOLS-F:182 s104 stands, FULL body re-walked verbatim this session; .pdata 0x140789180-0x14078a0c5, E8=1 sole @0x14085791a) and jmp loop-tail 0x14085d772. The apply does NO sender-vs-vehicle-owner check and NEVER compares the envelope to the vehicle: the sender word ([rbp+0x1c0]) is used only as a broadcast-loop recipient stamp/filter (cmp [peer+0x80] @0x140789fcb) and, on the non-sender leg, as the S2C 0x55 edx. The payload's SECOND lane [ev+0x14] (bool) is the broadcast suppressor: when nonzero the apply exits cleanly @0x14078a066 with NO peer notifications (the teleport itself is applied before that test -- F:182). The C2S serializer slot0 0x140221c20 is the SHARED {i32,bool} codec (alloc 0x18 exact-fit; qword=5 pefile this session; SYMBOLS-F:40 stands without settlement; this session appends an F-lane _f addendum for the teleport_vehicle home only). */
struct pw_f_c2s_case1d_payload {
    uint8_t  pad00[0x10];
    int32_t  vehicle_id10; /* +0x10 (factory: [obj+0x10]=r14d @0x140235ce1 then slot0 overwrite; serializer: i32 guard>=4 @0x140221c2d store @0x140221c39; apply: [req+0x10] -> r11d @0x1407891ed, ring-B cmp @0x14078921e) */
    uint8_t  flag14;      /* +0x14 (factory: [obj+0x14]=0 @0x140235ce5; serializer: bool @0x140221c5c-0x140221caf sete-normalized; apply: [req+0x14] -> suppresses whole broadcast @0x140789f87, plus byte-sets @0x140789c15 and @0x140789f80) */
    uint8_t  pad15[3];
}; /* sizeof 0x18 exact-fit; alloc 0x18 (factory @0x140235cbb); wire 4B+1B past header (shared {i32,bool} codec 0x140221c20, qword=5; SYMBOLS-F:40 stands) */
struct pw_f_s2c_case5e_payload { /* S2C 0x5e fast_travel via maker 0x14022deb0 (SYMBOLS-F:62 s118 stands; re-walked this session -- body head + stamp/vt/fills) */
    uint8_t  pad00[0x10];
    double   transform10[3]; /* +0x10 (maker: zeroes @0x14022def5-fd then 3 qword copies from src rdx @0x14022df05-14) */
    uint8_t  flag28;         /* +0x28 (maker: r8b zeroed @0x14022df01 then stored @0x14022df1c; 0 on the 0x1d sender leg @0x14078a027) */
    uint8_t  pad29[7];
}; /* sizeof 0x30; alloc 0x30 (maker @0x14022decf); stamp 0x5e @0x14022dee1, vt 0x140b62720 fast_travel slot0 0x1402203d0 pefile this session (codec NOT walked -- do not cite lanes). Wire unverified this session. NOT the S2C 0x55 teleport_player of the 0x18 case (different class) */
struct pw_f_s2c_casebb_payload { /* S2C 0xbb (INLINE all-peers leg in apply 0x140789180; alloc 0x40; NOT walked beyond the inline build) */
    uint8_t  pad00[0x10];
    int32_t  f10;   /* +0x10 (inline: zeroed @0x140789561 then [teleport entry+0xd0] -> obj+0x10 @0x140789579) */
    int32_t  f14;   /* +0x14 (inline: zero @0x140789565 then [entry+0xd4] -> @0x14078957c) */
    double   f18;   /* +0x18 (inline: zero @0x140789569 then [entry+0xd8] movsd -> @0x14078957f) */
    int32_t  f20;   /* +0x20 (inline: zero @0x14078956d then [entry+0xe0] -> @0x140789584) */
    int32_t  f24;   /* +0x24 (inline: zero @0x14078956d+4 then [entry+0x108] -> @0x140789587) */
    int32_t  f28;   /* +0x28 (inline: zero @0x140789571 then [entry+0x10c] -> @0x14078958b) */
    double   f2c;   /* +0x2c (inline: zero @0x140789571+4 then [entry+0x110] movsd -> @0x14078958f) */
    int32_t  f34;   /* +0x34 (inline: zero @0x140789575 then [entry+0x118] -> @0x140789594) */
    uint8_t  f38;   /* +0x38 (inline: zero @0x140789575+4; second site sets 1 @0x140789886) */
    uint8_t  pad39[7];
}; /* sizeof 0x40; alloc 0x40 inline @0x14078953e stamp 0xbb @0x14078954c vt 0x140b8a218 destroy_rope slot0 0x1402273b0 pefile this session (codec NOT walked -- do not cite lanes); wire unverified this session. Two identical inline sites @0x14078954c/@0x14078983c differing only in f38 store (0 vs 1) */
/* session297: C2S 0x1e set_time_of_day payload + S2C 0x57 set_time_of_day
   payload (byte-verified this session). Host 0x1e is a GATED fan-out
   (case body 0x140857924-0x1408579c5): singleton gate
   call 0x140296910 @0x140857924 + cmpb $0,[rax+0x32] @0x140857929
   je 0x14085793e (singleton byte+0x32==0 -> fan-out unconditionally);
   else cmpb $0,[r12+0xa2] @0x14085792f je loop-tail 0x14085d772
   (r12 = sender peer resolved at dispatcher head @0x140855edd via
   0x14023f610 by envelope (u16)[r13+0x10]; +0xa2 is the sender
   admin byte per SYMBOLS-A:65's gate-pattern note -- semantics
   beyond the byte test not claimed). So the case drops ONLY when
   (singleton[+0x32]!=0 AND sender[+0xa2]==0); on every other leg
   it pair-walks [rdi+0x1c0] (0x1408afea0/0x1408afe90/0x14089d1c0,
   empty je loop-tail @0x140857979) and per peer calls maker
   0x14022dbe0(rcx=[[peer]+0x108]+0x18 @0x14085798f-96,
   edx=[rsi+0x10] @0x14085799a) @0x14085799d. NO local apply, NO
   [peer+0xa0] test, NO sender-match (every peer in the ring gets
   the build, sender included -- no envelope is ever read in the
   case; the edx is the CLIENT event dword, not the envelope).
   Both C2S (wire 0x1e, vt 0x140b0f4c8) and S2C (wire 0x57,
   vt 0x140aff548) serialize through the SAME shared single-i32
   body 0x14021de90 (qword=38); the two structs below are two
   DIRECTIONS of one wire shape -- do not merge the classes. */
struct pw_f_c2s_case1e_payload {
    uint8_t  pad00[0x10];
    int32_t  time10; /* +0x10 (factory @0x14023557c: alloc 0x18, stamp 0x1e @0x14023558d, vt 0x140b0f4c8, [obj+0x10]=r14d @0x14023559f, slot0 vcall @0x1402355ac; serializer 0x14021de90: i32 guard>=4 @0x14021de90 store @0x14021dea6; host case: edx=[rsi+0x10] @0x14085799a -> maker edx) */
    uint8_t  pad14[4];
}; /* sizeof 0x18; alloc 0x18 (factory @0x14023557c, owner .pdata 0x140234dd0-0x140236ec8); wire 4B past header (shared single-i32 codec 0x14021de90, qword=38; SYMBOLS-F:433 stands). Host case is GATED (see block comment) -- dropping requires singleton[+0x32]!=0 AND sender[+0xa2]==0. */
struct pw_f_s2c_case57_payload { /* S2C 0x57 set_time_of_day via maker 0x14022dbe0 */
    uint8_t  pad00[0x10];
    int32_t  time10; /* +0x10 (maker: dead-zero [obj+0x10]=ecx(0) @0x14022dc1a then [obj+0x10]=ebx(edx) @0x14022dc1d -- zero is DEAD; factory twin @0x140229925 alloc 0x18 stamp 0x57 vt 0x140aff548 slot0 0x14021de90 same lane) */
    uint8_t  pad14[4];
}; /* sizeof 0x18; alloc 0x18 (maker @0x14022dbf4, .pdata 0x14022dbe0-0x14022dc71 pefile true entry); stamp 0x57 @0x14022dc06, vt 0x140aff548 set_time_of_day slot0 0x14021de90 (SAME shared codec as C2S 0x1e -- direction twins, do not merge classes). Wire 4B past header */

/* session298: C2S 0x1f update_time_of_day payload + S2C 0x57 set_time_of_day
   payload note (byte-verified this session). Host 0x1f is a SENDER-ONLY
   host-time reply (case body 0x14085873d-0x140858755, 5 insns): rcx =
   [r12+0x108]+0x18 @0x14085873d-45 (r12 = envelope sender peer resolved
   at dispatcher head @0x140855edd via 0x14023f610 by envelope
   (u16)[r13+0x10], head-walked s297; [sender+0x108]+0x18 is its outbound
   queue), edx = [r15+0xccf80] @0x140858749 (HOST time dword in the game
   context -- NOT the client event dword; the case never reads [rsi+..]
   at all, own grep rsi=0 in the case body), call maker 0x14022dbe0
   @0x140858750, jmp loop-tail 0x14085d772 @0x140858755. NO gate head
   (no 0x140296910 / [rax+0x32] / [r12+0xa2] test in the case -- contrast
   0x1e s297 whose drop requires singleton[+0x32]!=0 AND sender[+0xa2]==0),
   NO pair-walk fan-out, NO local apply, NO [peer+0xa0] test, NO finite
   gate. C2S 0x1f wire is EMPTY (bare-ret stub 0x14008fce0 behind
   vt 0x140aff408 update_time_of_day, alloc 0x10) -- there is no client
   payload lane to read; S2C 0x57 wire is the shared single-i32 codec
   0x14021de90 (vt 0x140aff548, alloc 0x18 via maker 0x14022dbe0).
   The two structs below are two DIRECTIONS with DIFFERENT wires --
   do not merge the classes. */
struct pw_f_c2s_case1f_payload {
    uint8_t  pad00[0x10];
}; /* sizeof 0x10; alloc 0x10 (factory @0x1402357d2: ecx=0x10 @0x1402357d2, stamp 0x1f @0x1402357e3, vt 0x140aff408, slot0 vcall @0x1402357fe, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire 0B past header (bare-ret stub 0x14008fce0, qword=6386 family; SYMBOLS-F:434/:831/:845/:853 stands). Host case reads NO payload lane (see block comment). */
struct pw_f_s2c_case57_payload_case1f { /* S2C 0x57 set_time_of_day via maker 0x14022dbe0 (s297 FULL body stands; re-walked s298) -- renamed with _case1f suffix: the s297 block already defines pw_f_s2c_case57_payload above; this is the SAME layout recorded for the 0x1f leg, do NOT treat as a new wire shape */
    uint8_t  pad00[0x10];
    int32_t  time10; /* +0x10 (maker: dead-zero [obj+0x10]=ecx(0) @0x14022dc1a then [obj+0x10]=ebx(edx) @0x14022dc1d -- zero is DEAD; on the 0x1f leg edx=[r15+0xccf80] host time @0x140858749) */
    uint8_t  pad14[4];
}; /* sizeof 0x18; alloc 0x18 (maker @0x14022dbf4, .pdata 0x14022dbe0-0x14022dc71 pefile true entry); stamp 0x57 @0x14022dc06, vt 0x140aff548 set_time_of_day slot0 0x14021de90 (shared single-i32, qword=38; SYMBOLS-F:433 stands). Wire 4B past header. */
/* session299: C2S 0x21 clear_all_vehicles payload (byte-verified this
   session). Host 0x21 is a GATED clear-all scan (case body
   0x1408579ca-0x140857a8c): gate leg -- call 0x140296910 @0x1408579ca
   (thunk jmp 0x140296940 -> lea 0x140d06810 @0x140296993; F:91 stands) +
   cmpb $0,[rax+0x32] @0x1408579cf je 0x1408579e4 (singleton byte+0x32==0
   -> scan unconditionally); else cmpb $0,[r12+0xa2] @0x1408579d5
   je loop-tail 0x14085d772 @0x1408579de (r12 = sender peer resolved at
   dispatcher head @0x140855edd via 0x14023f610 by envelope
   (u16)[r13+0x10]; +0xa2 is the sender admin byte per SYMBOLS-A:65's
   gate-pattern note -- semantics beyond the byte test not claimed).
   So the case drops ONLY when (singleton[+0x32]!=0 AND sender[+0xa2]==0)
   -- same two-test shape as 0x1e s297. Scan leg @0x1408579e4: pair over
   [r15+0x120f0] (0x1408afea0 @0x1408579f2 / 0x1408afe90 @0x140857a05 /
   0x14089d1c0 @0x140857a18, empty je loop-tail 0x14085d772 @0x140857a1f);
   r14w=0xffff @0x140857a25; per-elem @0x140857a30: elem = 0x1408af670
   @0x140857a37 (ring peek, E8=38 census, NO .pdata gap entry);
   cmpb $0,[rax+0xd1] @0x140857a3f je skip @0x140857a69 (byte +0xd1==0 ->
   skip both callees); hit: [rbp-0x60]=r14w @0x140857a48,
   0x1405d48b0(rcx=lea[r15+0x12248] @0x140857a51,
   rdx=lea[rax+4] @0x140857a4d, r8=lea[rbp-0x60] @0x140857a58)
   @0x140857a5c (E8=14 census; .pdata 0x1405d48b0-0x1405d4a62 pefile;
   G:1089 despawn-dispatch FULL body stands, re-walked this session --
   walk over [game+0x12248] ring invoking onVehicleDespawn
   "onVehicleDespawn" @0x140b9fb98 pefile-verified; SYMBOLS-F mints NO
   new row for 0x1405d48b0 this session), then
   0x1405490d0(rcx=elem) @0x140857a64 (E8=1 sole census this session;
   NO .pdata pefile; FULL body = movb $1,(%rcx) @0x1405490d0 + ret
   @0x1405490d3, int3 pad @0x1405490d4-df to next body @0x1405490e0 --
   boundary only; F-minted row this session). Advance
   0x14089d1e0 @0x140857a70 + has-more 0x14089d1c0 @0x140857a83 jne loop
   @0x140857a8a; exit jmp 0x14085d76e @0x140857a8c (r14 restore tail,
   4B before the generic loop-tail 0x14085d772). NO local peer apply,
   NO [peer+0xa0] test, NO sender-match, NO finite gate (own grep = 0
   in case + both callees + serializer + factory), NO client payload
   read at all (own grep rsi=0 / r13=0 in the case body; the wire is
   empty) and NO S2C echo leg (no maker in the case -- own read).
   C2S 0x21 wire is EMPTY (bare-ret stub 0x14008fce0 behind
   vt 0x140b62c88 clear_all_vehicles, alloc 0x10) -- there is no client
   payload lane to read. Neighbour discipline (verified own dumps
   s299): wire 0x20 is a DIFFERENT class (factory @0x1402355b4 lea ->
   vt 0x140afcb78 set_weather slot0 0x14021de90, alloc 0x18; host JT
   idx31 -> loop-tail 0x14085d772 by construction, NO case body) --
   do NOT cite session191_cases.txt lines 32-33 for the 0x20 vt (own
   byte-verify contradicts it). The struct below records the 0x21
   direction only. */
struct pw_f_c2s_case21_payload {
    uint8_t  pad00[0x10];
}; /* sizeof 0x10; alloc 0x10 (factory @0x1402355ec: ecx=0x10 @0x1402355ec, stamp 0x21 @0x1402355fd, vt 0x140b62c88, slot0 vcall @0x140235618, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire 0B past header (bare-ret stub 0x14008fce0, qword=6386 family; SYMBOLS-F:434 stands). Host case reads NO payload lane (see block comment). */
struct pw_f_s2c_case57_payload_case21 { /* S2C 0x57 set_time_of_day via maker 0x14022dbe0 (s297 FULL body stands; NOT re-walked s299) -- NO 0x21->S2C leg exists in the walked case (own read: no maker call); this struct is recorded ONLY to keep the s298 _case1f naming chain explicit and prevent a future reader from inventing a 0x21 S2C mirror. Renamed with _case21 suffix: s297 already defines pw_f_s2c_case57_payload (identical layout). Same layout, NOT a new wire shape. */
    uint8_t  pad00[0x10];
    int32_t  time10; /* +0x10 (maker: dead-zero [obj+0x10]=ecx(0) @0x14022dc1a then [obj+0x10]=ebx(edx) @0x14022dc1d -- zero is DEAD) */
    uint8_t  pad14[4];
}; /* sizeof 0x18; alloc 0x18 (maker @0x14022dbf4, .pdata 0x14022dbe0-0x14022dc71 pefile true entry); stamp 0x57 @0x14022dc06, vt 0x140aff548 set_time_of_day slot0 0x14021de90 (shared single-i32, qword=38; SYMBOLS-F:433 stands). Wire 4B past header. NO S2C leg from 0x21 -- see block comment. */
/* session300: C2S 0x22 fast_travel payload + S2C 0x5e/0x55 legs
   (byte-verified this session). Host 0x22 is a LOOKUP+APPLY+FAN-OUT
   (case body 0x140857a91-0x140857ccf): resolve sender record by
   ENVELOPE word only -- movzwl [r13+0x10] @0x140857a91 ->
   0x14023f660(rdi api,edx) @0x140857a99 (ring2 {items+0x1d8,
   cap+0x1e0,head+0x1e4,count+0x1e8} key [elem+0x80]==peer_id;
   SYMBOLS-F:274 stands), null / [peer+0x98]==0 / resolve-null x3 ->
   fan-out head 0x140857bb7 (apply SKIPPED, fan-out STILL RUNS --
   contrast 0x21 s299 where a gate drop skips the whole case).
   Resolve chain on lea[[peer+0x98]+0x90]: 0x14017b3b0 x2 then x1
   x2 @0x140857ac1/add5/ae5/b01/b09 (deref_first_qword_f SYMBOLS-F:
   536 stands; 7 calls in case own grep). Apply legs (hit path
   only): 0x140545070(rcx=lea[r15+0x18590] @0x140857b11,
   rdx=resolve-result @0x140857b0e) @0x140857b18 (E8=21 census;
   .pdata 0x140545070-0x1405451a4 pefile; SYMBOLS-F:362
   scene_vehicle_teardown_f FULL body stands, sighted call this
   session only -- do NOT cite its legs from this case); THEN
   banned leg: cmpb $0,[rdi+0xa0] @0x140857b1d je @0x140857b4e --
   when [peer+0xa0]!=0 (the !=0 leg) it calls
   0x14076a650(rcx=[[r15+0xce190]+0x38] @0x140857b2d-34,
   rdx=[rbp-0x80] @0x140857b45, r8=lea[r15+0xce600] @0x140857b26,
   r9=[peer+0x98] @0x140857b3e, [rsp+0x20]=0 @0x140857b3a)
   @0x140857b49 (E8=7 census; .pdata 0x14076a650-0x14076a98f
   pefile; SYMBOLS-A:938 on_use_inventory_equipment_request_
   dispatch stands -- F mints NO new row; head+tail re-walked
   this session session300_fn76a650_full.txt, semantics NOT
   claimed beyond the call shape) and FALLS THROUGH to the rest
   of the apply (no drop). Local transform apply: rcx =
   0x140178880(lea[[peer+0x98]+0x10]) @0x140857b59 then
   0x140175e60(rcx, lea[rsi+0x10]) @0x140857b65 (24B copy of the
   client transform into the resolved holder); then resolve x2
   again @0x140857b78/80 and 0x1404dd890(rcx=resolve,
   rdx=lea[r15+0x18590] @0x140857ba4, r8=lea[rbp+0x1120] @
   0x140857b9d) @0x140857bae (E8=6 census; SYMBOLS-F:127
   FULL body stands, sighted call only -- it holds its OWN
   vec3 finite gate 0x1401e7ce0 @0x1404dd8cd, so a non-finite
   transform silently skips ITS stores; the case itself has NO
   0x1401e7ce0/0x1401e7d70 call -- own grep=0). r14 restore
   @0x140857bb3 then JOIN fan-out head @0x140857bb7: pair-walk
   over [rdi+0x1c0] (rdi=[rbp-0x80] @0x140857bb7; 0x1408afea0
   @0x140857bc9 / 0x1408afe90 @0x140857bdc / 0x14089d1c0
   @0x140857bef, empty je loop-tail 0x14085d772 @0x140857bf6).
   Per-peer @0x140857c00: elem=0x1408af590 @0x140857c07 ->
   peer=[rax]; sender-match cmp %dx,[rdi+0x80] @0x140857c14
   (dx re-read movzwl [r13+0x10] per peer @0x140857c0f):
   sender leg: [peer+0x38]=0x3c @0x140857c1d,
   0x140175e60(lea[peer+0x18], lea[rsi+0x10]) @0x140857c2c,
   24B stack copy @0x140857c31-48, maker 0x14022deb0
   (rcx=[peer+0x108]+0x18 @0x140857c49-50, rdx=lea-stack @
   0x140857c59, r8d=(u8)[rsi+0x28] @0x140857c54) @0x140857c60
   (S2C stamp 0x5e; SYMBOLS-F:62 stands, maker body re-walked
   this session session300_maker22deb0.txt); non-sender leg:
   cmpb $0,[rdi+0xa0] @0x140857c67 jne skip @0x140857ca4 (only
   [peer+0xa0]==0 peers get maker 0x14022d780 @0x140857c9f:
   rcx=[peer+0x108]+0x18, r8=lea-stack, r9d=(u8)[rsi+0x28] @
   0x140857c93 -- S2C stamp 0x55; SYMBOLS-F:61 stands, head
   re-verified this session). Advance 0x14089d1e0 @0x140857cab
   + has-more 0x14089d1c0 @0x140857cbe jne loop @0x140857cc5;
   exit mov [rbp-0x80],%rdi @0x140857ccb jmp loop-tail
   0x14085d772 @0x140857ccf. ZERO 0x140296910 gate head (first
   insn is the envelope movzwl -- own read), ZERO 0x1401e7ce0/
   0x1401e7d70 in case+callee-heads+makers+serializer (own grep
   =0 each; the 0x1404dd890-internal finite gate is a callee-
   internal leg, recorded separately above). The case reads
   [rsi+0x10..+0x27] (24B transform, 4 sites: lea @0x140857b61
   + movups/movsd @0x140857b85-95 apply, movups/movsd @
   0x140857c31-41 sender, movups/movsd @0x140857c70-80 other)
   + (u8)[rsi+0x28] (2 sites: sender @0x140857c54 -> r8,
   other @0x140857c93 -> r9) and NOTHING past +0x28 (own grep
   %rsi = 10 hits, all listed). C2S 0x22 wire is 24B+1B
   (serializer below, alloc 0x30). S2C legs share seed
   [obj+0x10..+0x27] (zeroed by r14 in the C2S factory vs
   3-qword copies in the S2C makers -- same bytes, different
   producers; do NOT merge the two directions' allocs). */
struct pw_f_c2s_case22_payload {
    uint8_t  pad00[0x10];
    double   transform10[3]; /* +0x10..+0x27 (factory: [obj+0x10/+0x18/+0x20]=r14 qwords @0x140235643-4b; serializer: 24B movups+movsd guard>=0x18 @0x1402203da-e0 / @0x1402203e4-f0; host: 24B copies into holder/apply/stacks -- see block comment) */
    uint8_t  flag28;         /* +0x28 (factory: movb $0,[obj+0x28] @0x14023564f; serializer: bool lane @0x14022041f-78 sete-normalized; host: (u8)[rsi+0x28] -> sender maker r8 @0x140857c54 / others maker r9 @0x140857c93) */
    uint8_t  pad29[7];
}; /* sizeof 0x30; alloc 0x30 (factory @0x140235620: ecx=0x30 @0x140235620 + call 0x14095ca68 @0x140235625, stamp 0x22 @0x140235631, vt 0x140b577d0 @0x140235639-40, [obj+0x10/+0x18/+0x20]=r14 @0x140235643-4b, [obj+0x28]=0 @0x14023564f, jmp 0x140234fc3 @0x140235653, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire 24B+1B past header (serializer 0x1402203d0 FULL body this session, qword=2 shared with S2C 0x5e fast_travel); end +0x29 <= alloc. */
struct pw_f_s2c_case5e_payload_case22 { /* S2C 0x5e fast_travel via maker 0x14022deb0 (SYMBOLS-F:62 s118 stands; body re-walked this session) -- renamed with _case22 suffix: s296 already defines pw_f_s2c_case5e_payload (identical layout). Same layout, NOT a new wire shape. */
    uint8_t  pad00[0x10];
    double   transform10[3]; /* +0x10 (maker: zeroes rcx @0x14022def5-fd then 3 qword copies from src rdx @0x14022df05-14; host sender leg: 24B stack temp lea[rbp+0x1140] @0x140857c59) */
    uint8_t  flag28;         /* +0x28 (maker: r8b zeroed via cl @0x14022df01 then stored @0x14022df1c; host sender leg: (u8)[rsi+0x28] -> r8d @0x140857c54) */
    uint8_t  pad29[7];
}; /* sizeof 0x30; alloc 0x30 (maker 0x14022deb0: ecx=0x30 @0x14022decf, stamp 0x5e @0x14022dee1, vt 0x140b62720 @0x14022deeb-f2, .pdata 0x14022deb0-0x14022df77 pefile true entry); stamp/vt fills as corrected above; wire 24B+1B past header via the SAME serializer body 0x1402203d0 (qword=2: @vt 0x140b577d0 C2S fast_travel + @vt 0x140b62720 S2C fast_travel -- ONE body, TWO classes; SYMBOLS-A:975 S2C row stands, this session's _f addendum records the C2S 0x22 home only). */
struct pw_f_s2c_case55_payload_case22 { /* S2C 0x55 teleport_player via maker 0x14022d780 (SYMBOLS-F:61 s118 stands; head re-verified this session) -- renamed with _case22 suffix: TYPES-F already defines pw_f_s2c_teleport_player_payload (superset layout with peer-id lane; this block records the 0x22 others-leg echo shape only -- the maker stamps peer id from edx (ebx=movzwl %dx @0x14022d79a -> [obj+0x10] @0x14022d7db), which on the 0x22 others leg survives in edx from the per-peer envelope re-read @0x140857c0f (r9d carries the [rsi+0x28] flag byte instead -- see below). NOT a new wire shape; layout identical to pw_f_s2c_teleport_player_payload. */
    uint8_t  pad00[0x10];
    uint16_t peer_id10; /* +0x10 (maker: ebx=movzwl %dx @0x14022d79a zero-map @0x14022d7c6-d7 then [obj+0x10]=bx @0x14022d7db; host others leg: r9d=(u8)[rsi+0x28] @0x140857c93 -- NOTE r9 is the maker FLAG arg (esi=movzbl %r9b @0x14022d793 -> [obj+0x30] @0x14022d7f7), NOT the peer id; peer id edx on this leg is the envelope sender re-read @0x140857c0f (same word as the sender-match) -- do NOT cite r9 as the peer-id source) */
    uint8_t  pad12[6];
    uint8_t  vec18[0x18]; /* +0x18..+0x2f (maker: 3 qword copies from r8 src @0x14022d7e0-f3; host others leg: 24B stack temp lea[rbp+0x1160] @0x140857c98) */
    uint8_t  flag30; /* +0x30 (maker: esi=movzbl %r9b @0x14022d793 -> [obj+0x30] @0x14022d7f7; host others leg: (u8)[rsi+0x28] -> r9d @0x140857c93) */
    uint8_t  pad31[7];
}; /* sizeof 0x38; alloc 0x38 (maker 0x14022d780: ecx=0x38 @0x14022d7a0, stamp 0x55 @0x14022d7b2, vt 0x140b81218 @0x14022d7bc-c3, .pdata 0x14022d780-0x14022d854 pefile true entry); wire 2B+24B+1B via serializer 0x14021ffe0 behind vt 0x140b81218 (NOT walked this session -- census only: TYPES-F pw_f_s2c_teleport_player_payload stands). NOT the S2C 0x5e fast_travel of the sender leg (different class/codec/alloc). */
/* session301 TYPES-F block: C2S 0x23 debug_spawn_vehicle payload.
   Host case @0x140857cd4 (JT idx34) in dispatcher 0x140855e20: UNGATED
   spawn (contrast 0x22 s300 lookup+apply+fan-out, 0x21 s299 gated scan) --
   ring-init lea[rbp+0x700] via 0x14089d990 @0x140857cdb; temp-string copy
   0x14017b450(rcx=lea[rbp+0x10a8], rdx=lea[rsi+0x90]) @0x140857cfd; spawn
   0x140554680(rcx=lea[r15+0x120d0] @0x140857d56, rdx=r14 @0x140857d53,
   r8=rdi @0x140857d50, r9=lea[r15+0x18380] @0x140857d1c,
   rsp+0x20=lea[r15+0xce5a0] @0x140857d4b, rsp+0x28=lea[r15+0xcdac8]
   @0x140857d46, rsp+0x30=lea[r15+0x138a8] @0x140857d41,
   rsp+0x38=temp-string rax @0x140857d3c, rsp+0x40=lea[rsi+0x10]
   @0x140857d37, rsp+0x48=lea[rbp+0x700] @0x140857d32, rsp+0x50=1
   @0x140857d23) @0x140857d5d (E8=5 census; SYMBOLS-A:198/A:224 stand,
   FULL head re-read this session session301_fn554680.txt -- case stack50
   literal 1 is NOT the ==4 leg there). Result r14=rax @0x140857d62.
   Vehicle-script loop (count>0 only, je @0x140857d79 -> group leg):
   r12=lea[r15+0x12248] @0x140857d7f, r13d=0 @0x140857d86, r15d=0xffff
   @0x140857d89 (r15 overwritten, restored @0x140857df1); per esi:
   edi=[r14+0xc4] @0x140857d90, elem=0x1408b0b80(lea[rbp+0x700],esi)
   @0x140857da0 x2, rbx=0x140178880([rax]+0x10) @0x140857dac,
   edx=[elemB+4] @0x140857dd4, r8d=0xffff @0x140857dc5,
   [rsp+0x28]=edi @0x140857dc8, [rsp+0x20]=r13d(0) @0x140857dcc,
   r9=rbx @0x140857dd1, call 0x1405d46e0(rcx=r12,edx,r8d,r9) @0x140857dda
   (E8=4 census; SYMBOLS-F:158 stands), esi++ + count re-read
   0x14019dd90 @0x140857de8 jb loop @0x140857def. Group leg (always):
   r9=0x140178880(lea[r14+0x40]) @0x140857e04, r8d=0xffff @0x140857e0c,
   rdx=lea[r14+0xc4] @0x140857e12, [rsp+0x20]=r12d(0) @0x140857e19,
   rcx=lea[r15+0x12248] @0x140857e1e (r15 restored), call 0x1405d4790
   @0x140857e25 (E8=4 census; SYMBOLS-F:159 stands); free 0x14089d180
   @0x140857e32; jmp loop-tail-restore 0x14085d76e @0x140857e37 (NOT the
   generic 0x14085d772). ZERO 0x140296910 gate head, ZERO envelope read
   (own grep 0x10(%r13)=0 in case; %r13 hits are the xor/restore above),
   ZERO [peer+0xa0] (own grep 0xa0 substring=0), ZERO 0x1401e7ce0/
   0x1401e7d70 (own grep=0 in case+ctor+serializer+factory+callee heads),
   NO pair-walk fan-out, NO S2C echo (no maker in case -- own read).
   Client lanes read: ONLY lea[rsi+0x90] (string source) + lea[rsi+0x10]
   (transform source) -- own grep %rsi=2. C2S 0x23 wire is 128B matrix +
   string16 (serializer below, alloc 0xa0). */
struct pw_f_c2s_case23_name16 {
    char    *ptr;    /* +0x90+0x00 (ctor: [obj+0x90]=0 @0x140232418 then 0x14017b550 init @0x14023241f; host: 0x14017b450 copy dst len inc+memcpy 0x1409a1120 @0x14017b483) */
    uint32_t len;    /* +0x90+0x08 (ctor: [obj+0x98]=0 @0x14023241b) */
    uint32_t cap;    /* +0x90+0x0c */
}; /* sizeof 0x10; embedded at ev+0x90, end +0xa0 == alloc 0xa0 */
struct pw_f_c2s_case23_payload {
    uint8_t  pad00[0x10];
    double   matrix10[16]; /* +0x10..+0x8f (0x80B; ctor: 1.0 bits 0x3ff0000000000000 @+0x10 @0x1402323cb / +0x38 @0x1402323df / +0x60 @0x1402323f3 / +0x88 @0x14023240a, zeros elsewhere step-8 @0x1402323cf-403; serializer: bulk128 0x140188bb0 guard>=0x80 silent-skip @0x140188bb0-b7 via call @0x140232441, no finite gate -- F:9/F:449 stand) */
    struct pw_f_c2s_case23_name16 name90; /* +0x90..+0x9f (serializer: tail-jmp string16 0x1401889c0 @0x140232451 -- sighted head only this session @0x1401889cf-d6, F:8/F:450 full-body gloss stands; host: lea[rsi+0x90] @0x140857cef -> 0x14017b450 temp copy) */
}; /* sizeof 0xa0; alloc 0xa0 (factory @0x140235692: ecx=0xa0 @0x140235692 + call 0x14095ca68 @0x140235697, ctor 0x1402323a0 call @0x1402356a3 (stamp 0x23 @0x1402323ad rcx-form, vt 0x140b9e5c8 @0x1402323b7-be, .pdata 0x1402323a0-0x14023242e pefile), slot0 vcall *(%r8) @0x1402356b4, jmp shared append 0x140234fce @0x1402356b7, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire 128B + string16 (u16 len + bytes, heap ptr) past header via serializer 0x140232430 (.pdata 0x140232430-0x140232456 pefile TRUE entry this session; SYMBOLS-A:13 stands, F _f addendum this session). NO S2C mirror walked -- the 0x23 host case has no maker/echo leg at all (own read). */

/* session302: C2S 0x24 factory-seq question SETTLED (closes s301 finding 3(c)).
   Factory-JT idx35/type-0x24 -> 0x1402358d4 (pefile decode this session,
   base VA 0x140236d08; re-decoded idx33-45 this session) IS the 0x24 factory:
   alloc 0xa8 (ecx=0xa8 @0x1402358d4 + call 0x14095ca68 @0x1402358d9),
   stamp movq $0x24,0x8(%rax) @0x1402358e5, vt 0x140b83950 @0x1402358ed-f4
   (slot0 0x140232460 debug_spawn_character), identity-double block drawn
   INLINE in the factory (1.0-bits 0x3ff0000000000000 stores @+0x10/+0x38/
   +0x60/+0x88, zeros step-8 elsewhere, byte[+0xa0]=0/dword[+0xa4]=0) -- NOT a
   separate ctor call (contrast 0x23 factory @0x140235692 -> ctor 0x1402323a0).
   The SEQUENTIAL block @0x1402356bc (alloc 0x18, stamp 0x28 @0x1402356cd,
   vt 0x140ba39d0 update_tile_state slot0 0x14021fde0) is factory-JT idx39/
   type-0x28 (pefile decode this session) -- NOT 0x24. Do NOT cite the 0x28
   block as a 0x24 stamp. Factory tail for 0x24 is the fc3 leg
   (jmp 0x140234fc3 @0x140235963 -> slot0 vcall @0x140234fcc -> append
   0x140234fce shared leg @0x14023500e-region sighted; fc3 leg's body now
   sighted this session, NOT a full walk). Layout pw_f_c2s_debug_spawn_character
   at TYPES-F.h:35 STANDS (alloc 0xa8; f10/f38/f60/f88 identity defaults;
   f90 qword, f98/f9c dwords, f_a0 bool, f_a4 kind) -- no second struct
   minted (s248 comment block :6836 stands; this block is the factory-seq
   correction only). Wire past header = 128B bulk128 matrix (0x140188bb0
   @0x140232471, guard>=0x80 silent-skip, NO finite gate) + qword+0x90
   (>=8) + dword+0x98 (>=4) + dword+0x9c (>=4) + bool+0xa0 (sete) +
   dword+0xa4 (>=4) = 149B + stream guards. Host case @0x140858ceb
   (JT idx35, owner .pdata 0x140855e20-0x14085e91c): ungated spawn
   0x1405464e0 @0x140858d1d BEFORE the dword[ev+0xa4]==0 kind gate
   @0x140858d32-39 (contrast gated neighbour 0x25 @0x140858dfd). */

/* session303: C2S 0x25 debug_spawn_animal payload (TYPES-F correction/addition).
   Host case @0x140858dfd (JT idx36) in dispatcher 0x140855e20: GATED two-test
   head (call 0x140296910 @0x140858dfd + cmpb $0,0x32(%rax) @0x140858e02 je
   proceed @0x140858e17 / cmpb $0,0xa2(%r12) @0x140858e08 je loop-tail
   0x14085d772 @0x140858e11 when singleton[+0x32]!=0 AND sender[+0xa2]==0 --
   same shape as 0x1e s297 / 0x21 s299; contrast 0x24 s302 UNGATED single
   spawn, NO head). Body: r14b=1 @0x140858e17, r12d=0 @0x140858e1a (r12 peer
   ptr dead past here). Scan leg (only when [ev+0x90]==0 @0x140858e1d AND
   [ev+0x94]>10.0f @0x140858e32 comiss xmm8=10.0f@0x140bb4ad4): ring
   @[r15+0x18458] via 0x14019dd90/0x1408b0b80/0x14017b3b0 x3/elem; qualifying
   elem = both name-resolves non-null AND dword[elem+0x574]==0 @0x140858ea8;
   hit clears r14b to 0 only when [elem+0x578]>10.0f (comiss+cmova
   @0x140858eca-ece); r14b==1 falls to triple-spawn. Triple-spawn @0x140858eed:
   vec 0x1401786e0 @0x140858ef4 + pi/2 scale 0x140179aa0 @0x140858f0b (movsd
   [0x140bb4678] bits 0x3ff921fb54442d18, x3 blocks) + rand offsets
   0x140174c10 x2/block (100.0f/-100.0f) + 0x140175e40 @0x140858f56 +
   0x140178880(lea[ev+0x10]) + 0x140176200/0x140175e60; spawns
   0x140546680(rcx=lea[r15+0x18438],rdx=lea[rbp+0x12a0],r8d=0) x3 @
   0x140858fa9(xmm3=0.5f)/0x140859043(1.0f)/0x1408590e1(1.5f) -- the spawn
   stores kind into [obj+0x574] and size into [obj+0x578] (FULL body
   session303_fn546680_head.txt: alloc 0x5e8, ctor 0x140536a80 r9d=0x3b).
   Multi-spawn entry @0x1408590e8 (direct when [ev+0x90]!=0 / [ev+0x94]<=10 /
   r14b==0; loads xmm7=pi/2 double): [ev+0x90]==4 test @0x1408590f0; ==4 leg
   second scan over same ring clears r14b only when qualifying elem has
   +0x574==4 (cmpl/cmoved @0x140859182-89). Final @0x14085919f: r14b==0 ->
   loop-tail-restore 0x14085d76a; kinds 0/1 rescale lea[ev+0x10] via
   0x140179aa0(pi/2) @0x1408591ca (other kinds skip); final spawn
   0x140546680(rcx=lea[r15+0x18438],rdx=rbx=lea[ev+0x10],r8d=[ev+0x90],
   xmm3=[ev+0x94] as float) @0x1408591e8. Up to FOUR spawns per gated
   message (triple x3 does NOT clear r14b -- own read). ZERO
   0x1401e7ce0/0x1401e7d70 in case (census sites @0x1408592f4/305 are the
   NEXT case 0x26 window, boundary only); ZERO envelope read past head
   (own grep %r13=0 in case). Client lanes read: dword[ev+0x90] (kind) +
   float[ev+0x94] (size) + lea[ev+0x10] transform ptr x6. Factory
   @0x140235968 (JT idx36): alloc 0x98, stamp 0x25 @0x140235979, vt
   0x140b8a268 (slot0 0x1402325e0, qword=2 shared with spawn_creature vt
   0x140b9e600), INLINE identity doubles + dword[+0x90]=r14(0), fc3 tail
   jmp 0x140234fc3 @0x1402359e2. Wire past header = 128B matrix bulk128
   (0x140188bb0 @0x1402325f1) + dword kind + float size = 136B; end +0x98
   == alloc 0x98 exactly. */
struct pw_f_c2s_debug_spawn_animal {
    void*    vtable;          /* +0x00: 0x140b8a268 (slot0 0x1402325e0, .pdata 0x1402325e0-0x140232679 pefile; qword=2 also @vt 0x140b9e600 spawn_creature -- SYMBOLS-A:56) */
    uint64_t subtype;         /* +0x08: 0x25 (37) */
    uint64_t f10;             /* +0x10: default 1.0 (0x3ff0000000000000) */
    uint64_t f18; uint64_t f20; uint64_t f28; uint64_t f30;   /* +0x18..+0x37: 0 */
    uint64_t f38;             /* +0x38: default 1.0 */
    uint64_t f40; uint64_t f48; uint64_t f50; uint64_t f58;   /* +0x40..+0x5f: 0 */
    uint64_t f60;             /* +0x60: default 1.0 */
    uint64_t f68; uint64_t f70; uint64_t f78; uint64_t f80;   /* +0x68..+0x87: 0 */
    uint64_t f88;             /* +0x88: default 1.0 */
    uint32_t kind90;          /* +0x90: factory [obj+0x90]=r14(0) @0x1402359db; serializer dword lane @0x14023260c/61e (guard>=4); host: cmp 0 @0x140858e1d / cmp 4 @0x1408590f0 / r8d spawn kind @0x1408591a8 */
    float    size94;          /* +0x94: serializer float lane @0x140232647/65d (guard>=4 re-read @0x140232635); host: comiss >10.0f @0x140858e32 / final xmm3 @0x1408591dd */
};                            /* sizeof 0x98; alloc 0x98 (factory @0x140235968: ecx=0x98 @0x140235968 + call 0x14095ca68 @0x14023596d, stamp 0x25 @0x140235979, vt 0x140b8a268 @0x140235981-88, identity block @0x14023598b-9d4 + [obj+0x90]=r14 @0x1402359db, jmp 0x140234fc3 @0x1402359e2, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire 128B+4B+4B=136B past header (serializer 0x1402325e0 FULL body this session). */
/* session304: C2S 0x26 spawn_creature payload (TYPES-F addition).
   Host case @0x1408591f2 (JT idx37) in dispatcher 0x140855e20: UNGATED
   6-insn direct-call shape -- lea rdx=[rax+0x10] @0x1408591f2 (rax=ev at
   JT entry), rcx=lea[r15+0x18438] @0x1408591f6, movss xmm3=[rax+0x94]
   @0x1408591fd, r8d=[rax+0x90] @0x140859205, call 0x1405467c0
   @0x14085920c, jmp loop-tail 0x14085d772 @0x140859211. NO gate leg, NO
   scan, NO fan-out, NO S2C echo/maker in the case (own read of
   session304_host26.txt; zero 0x140296910 / zero [peer+0xa0|0xa2] / zero
   envelope %r13 read in case, own grep=0 each). Concurs SYMBOLS-A:65
   (gate ABSENT on 0x26 spawn_creature). Contrast 0x25 s303 (GATED
   singleton+admin head @0x140858dfd, scans + up-to-4 spawns via
   0x140546680) and 0x24 s302 (ungated spawn_character + colour legs via
   0x1405464e0) -- do NOT generalize the gate finding across them.
   Callee 0x1405467c0 FULL body walked session304_fn5467c0_full.txt
   (.pdata 0x1405467c0-0x140546904 pefile; E8=2 @0x1405d167d + this-case
   @0x14085920c, E9=1, qword=0 this session; SYMBOLS-A:197/223
   spawn_creature_from_request stands, CONFLICTS.md:1127 A-vs-I stands,
   NO new F row minted for the callee): args rcx=ring @[r15+0x18438],
   rdx=lea[ev+0x10] transform, r8d=[ev+0x90] template_id, xmm3=[ev+0x94]
   scale. DLC-companion gates INSIDE the callee (not the case head):
   cmpb $0,0x140cfe3aa @0x1405467e5 je ret-0 @0x1405468e8 + cmpb
   $0,0x140cfe3ab @0x1405467f2 je ret-0 (both bytes must be nonzero else
   rax=0 @0x1405468e8, NO spawn; SYMBOLS-A:680 concurs raw-aa/ab =
   BIsDlcInstalled 2124750 (Industrial Frontier), NOT admin). Else:
   incl (%rcx) counter @0x1405467ff, alloc 0x5e8 @0x140546801-06 via
   0x14095ca68, ctor 0x140536a80(r9d=0x48, r8=transform, edx=[ring]
   post-incl) @0x14054681e (E8=16 census), ring-grow 0x1408e2260
   @0x140546844 + div-insert @0x140546855-65, template lookup
   0x14050eda0(ecx=template_id full dword) @0x14054686b (E8=14 census;
   .pdata 0x14050eda0-0x14050ee12; body NOT walked this session --
   SYMBOLS-A:202/212 stand: *(DAT)+idx*0x168, NO bounds check), result
   dereferenced WITHOUT null/bounds test in the walked body (movss
   xmm0=[rax+0x38] @0x140546873 immediately after the call -- own read);
   xmm0 *= 100.0f @0x140bb4c18 (bits 0x42c80000 pefile this session)
   @0x140546878 then *= xmm6=scale @0x140546880 -> [obj+0x3f4]
   @0x140546884 / [obj+0x3fc] @0x14054688c / [obj+0x3f8] @0x140546894
   (all three same value); dword[obj+0x580]=template_id @0x14054689c;
   movss[obj+0x584]=scale @0x1405468a2 (both verbatim, no range/finite
   gate -- own grep 0x1401e7ce0/0x1401e7d70=0 in case+callee+serializer+
   factory; SYMBOLS-A:223 addendum concurs, extends its P46 thread, NO
   new P-number minted here); dword[obj+0x3d0]=0x1d default
   @0x1405468aa, then 0x1c @0x1405468bb when template-flags
   [tmpl+0x48] bit4 set (test $0x10 @0x1405468b4-b9), then 0x1b
   @0x1405468ce when bit11 set (bt $0xb @0x1405468c8); finalizer
   0x140545bf0(ring,obj) @0x1405468de (E8=15 census, sighted call only);
   rax=obj @0x1405468e3 (case discards rax -- own read: jmp straight to
   loop-tail). Factory @0x1402359e7 (factory-JT idx37, base VA
   0x140236d08): alloc 0x98, stamp 0x26 @0x1402359f8, vt 0x140b9e600
   (slot0 0x1402325e0, qword=2 SHARED with 0x25 vt 0x140b8a268 -- same
   serializer body, DIFFERENT class), INLINE identity doubles
   (1.0-bits @+0x10/+0x38/+0x60/+0x88, zeros step-8) + dword[+0x90]=
   r14(0) @0x140235a5a, fc3 tail jmp 0x140234fc3 @0x140235a61 (slot0
   vcall + append live in fc3 tail per s302 sighting, NOT re-walked
   this session). Wire past header = 128B matrix bulk128
   (0x140188bb0 @0x1402325f1) + 4B template dword[+0x90] + 4B scale
   float[+0x94] = 136B; end +0x98 == alloc 0x98 exactly. NO S2C mirror
   walked (case has no maker/echo leg -- own read; spawned obj is
   materialized later via a different path, SYMBOLS-A:211
   create_scene_object_creature sole caller 0x14053a0a0 -- census/
   sight only this session, body NOT walked). */
struct pw_f_c2s_spawn_creature {
    void*    vtable;          /* +0x00: 0x140b9e600 (COL 0x140bf5510 TD 0x140ccce90 .?AUc_client_to_server_request_spawn_creature@@ pefile this session; slot0 0x1402325e0 .pdata 0x1402325e0-0x140232679, qword=2 also @vt 0x140b8a268 debug_spawn_animal -- SYMBOLS-A:56 + F session303 _f row stand; slot1q/slot2q/slot3q ASCII "DLC is onable de..." tail -- do NOT walk slot1+ as codec) */
    uint64_t subtype;         /* +0x08: 0x26 (38) */
    uint64_t f10;             /* +0x10: default 1.0 (0x3ff0000000000000) */
    uint64_t f18; uint64_t f20; uint64_t f28; uint64_t f30;   /* +0x18..+0x37: 0 */
    uint64_t f38;             /* +0x38: default 1.0 */
    uint64_t f40; uint64_t f48; uint64_t f50; uint64_t f58;   /* +0x40..+0x5f: 0 */
    uint64_t f60;             /* +0x60: default 1.0 */
    uint64_t f68; uint64_t f70; uint64_t f78; uint64_t f80;   /* +0x68..+0x87: 0 */
    uint64_t f88;             /* +0x88: default 1.0 */
    uint32_t template90;      /* +0x90: factory [obj+0x90]=r14(0) @0x140235a5a; serializer dword lane @0x14023260c(rd)/61e(wr) guard>=4; host r8d @0x140859205 -> callee ebp @0x1405467dc -> 0x14050eda0 lookup ecx @0x140546869 + stored verbatim [obj+0x580] @0x14054689c; NO bounds/range check in case or callee (own read) */
    float    scale94;         /* +0x94: serializer float lane @0x140232647(rd)/65d(wr) guard>=4 re-read @0x140232635; host xmm3 @0x1408591fd -> callee xmm6 @0x1405467d9 -> *100*scale into [obj+0x3f4/+0x3f8/+0x3fc] @0x140546884-94 + verbatim [obj+0x584] @0x1405468a2; NO finite/range gate in case or callee (own grep=0) */
};                            /* sizeof 0x98; alloc 0x98 (factory @0x1402359e7: ecx=0x98 @0x1402359e7 + call 0x14095ca68 @0x1402359ec, stamp 0x26 @0x1402359f8, vt 0x140b9e600 @0x140235a00-07, identity block @0x140235a0a-53 + [obj+0x90]=r14 @0x140235a5a, jmp 0x140234fc3 @0x140235a61, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire 128B+4B+4B=136B past header (serializer 0x1402325e0 FULL body re-verified this session, byte-identical to s303). */
/* session305: C2S 0x27 spawn_fish request (host case @0x140859216, JT idx38)
   + S2C 0x68 spawn_fish maker/serializer legs.
   Host 0x27 case (session305_host27.txt complete @0x140859216-0x1408592c1):
   PURE pair-walk fan-out over [rdi+0x1c0] (0x1408afea0 @0x140859224 rcx=
   lea[rdi+0x1c0] rdx=lea[rbp+0x3c0]; 0x1408afe90 @0x140859237 rdx=
   lea[rbp+0xcd0]; 0x14089d1c0 @0x14085924a test al je tail @0x14085d772
   @0x140859251 BEFORE any alloc; rbx=lea[rsi+0x30] @0x140859257);
   per-peer loop @0x140859260: elem=0x1408af590 @0x140859267 -> rcx=[rax]
   @0x14085926c -> rcx=[rcx+0x108]+0x18 @0x14085926f-76 (queue);
   movss xmm0=[rsi+0x3c] @0x14085927a -> [rsp+0x28] @0x14085927f (stack6 f32);
   [rsp+0x20]=rbx @0x140859285 (stack5 = lea[rsi+0x30], the 12B tail ptr);
   r9=lea[rsi+0x18] @0x14085928a (24B vec ptr); r8d=[rsi+0x14] @0x14085928e;
   edx=[rsi+0x10] @0x140859292; call maker 0x14022ed40 @0x140859295
   (E8=1 sole census this session; .pdata 0x14022ed40-0x14022ee39 pefile;
   E:769/I:472 s2c_spawn_fish_make_and_push stands, FULL body re-walked
   this session -- NO new F row for the maker entry); advance
   0x14089d1e0 @0x1408592a1 + has-more 0x14089d1c0 @0x1408592b4 jne loop
   @0x140859260; exit mov rdi=[rbp-0x80] @0x1408592bd jmp tail
   0x14085d772 @0x1408592c1. ZERO 0x140296910/[peer+0xa0|0xa2]/envelope
   %r13 read/finite gates in case+maker+serializer+factory (own grep=0
   each session305_host27/maker/ser/factory dumps). NO lookup, NO local
   apply, NO sender-match, NO banned test. Client lanes read:
   [rsi+0x10] dword, [rsi+0x14] dword, lea[rsi+0x18] 24B, lea[rsi+0x30]
   12B, movss[rsi+0x3c] f32 (own grep %rsi=5 sites). Contrast 0x68 host
   case @0x14085ce51 (s255: holder-pair walk + sender-match unicast via
   builder 0x140231170) -- DIFFERENT case/type/class, do NOT merge.
   Direction split (load-bearing): C2S 0x27 spawn_fish (vt 0x140b831e8
   COL 0x140bdece8 TD 0x140cd0048) vs C2S 0x68 sync_tree_velocity
   (vt 0x140b5ff68 COL 0x140be2cf0 TD 0x140cda4b0, slot0 0x14021de90
   single-i32 codec, alloc 0x18) vs S2C 0x68 spawn_fish (vt 0x140b6adb0
   COL 0x140bea0f8 TD 0x140cc9c68) -- three classes, do NOT merge.
   Maker 0x14022ed40 FULL body (session305_maker22ed40.txt; ret
   @0x14022ee38): alloc 0x40 @0x14022ed5e via 0x14095ca68 (E8=5786
   census), stamp 0x68 @0x14022ed70, vt 0x140b6adb0 @0x14022ed7a-81,
   zeroes +0x10..+0x38 (dead, overwritten): +0x10 ebx=[rsi+0x10]
   @0x14022ed9c, +0x14 edi=r8d @0x14022eda0, +0x18/20/28 = [r9],[r9+8],
   [r9+0x10] @0x14022eda4-b7, +0x30/34/38 = triple dwords from
   [rsp+0x60] ptr @0x14022edbb-dd0, +0x3c = [rsp+0x68] f32 @0x14022edd4-da;
   ring-push grow 0x1408e2260 @0x14022edfe + div-insert @0x14022ee1b-21.
   Serializer 0x1402226d0 FULL body (session305_ser2226d0.txt; rets
   @0x1402227ec/@0x140222800; NO .pdata pefile, gap entry; E8=0/E9=0/
   qword=2 census this session @vt 0x140b831e8 C2S 0x27 + @vt
   0x140b6adb0 S2C 0x68 -- SHARED body, ONE body TWO classes;
   SYMBOLS-A:1004 s2c row stands -- this session's _f line records the
   C2S 0x27 home only): i32 ev+0x10 (guard>=4, read @0x1402226e7 /
   write @0x1402226fa), i32 ev+0x14 (read @0x140222719 / write
   @0x140222728), 24B ev+0x18..+0x2f (guard>=0x18, movups+movsd
   @0x14022274c-56 / @0x140222767-75), 12B ev+0x30..+0x3b (guard>=0xc,
   movsd+dword @0x140222795-a2 / @0x1402227b1-bf), i32 ev+0x3c
   (guard>=4 @0x1402227ce, read @0x1402227df / write @0x1402227ed-f5).
   Wire past header = 4+4+24+12+4 = 48B; end +0x40 == alloc 0x40
   exactly (factory @0x140235a66 alloc 0x40, stamp 0x27 @0x140235a77,
   vt 0x140b831e8 @0x140235a7f-86, zero-stores r14 @+0x10..+0x38
   @0x140235a89-9d, jmp 0x140234fc3 @0x140235aa1, owner .pdata
   0x140234dd0-0x140236ec8 pefile). Short-stream legs skip each lane
   independently (jb to next lane) -- partial reads leave skipped
   lanes untouched; no per-lane abort. */
struct pw_f_c2s_spawn_fish {
    void* vtable;               /* +0x00 vt 0x140b831e8 (COL 0x140bdece8 TD 0x140cd0048 .?AUc_client_to_server_request_spawn_fish@@ pefile this session; slot0 0x1402226d0, qword=2 also @vt 0x140b6adb0 S2C 0x68 -- SYMBOLS-A:1004 s2c row stands; slot1q/slot2q/slot3q ASCII tail -- do NOT walk slot1+ as codec) */
    uint64_t subtype;           /* +0x08: 0x27 (39) */
    int32_t id10;               /* +0x10: factory [obj+0x10]=r14(0) @0x140235a89; serializer i32 read @0x1402226e7/write @0x1402226fa (guard>=4); host edx=[rsi+0x10] @0x140859292 -> maker ebx -> S2C +0x10 @0x14022ed9c */
    int32_t type14;             /* +0x14: serializer read @0x140222719/write @0x140222728 (guard>=4); host r8d=[rsi+0x14] @0x14085928e -> maker edi -> S2C +0x14 @0x14022eda0 */
    double vec18[3];            /* +0x18..+0x2f: 24B movups+movsd @0x14022274c-56(rd)/767-75(wr) guard>=0x18; host r9=lea[rsi+0x18] @0x14085928a -> maker [r9] triples -> S2C +0x18/20/28 @0x14022eda4-b7 */
    double triple30;            /* +0x30: 12B head f64 @0x140222795-a2(rd)/7b1-bf(wr) guard>=0xc; host stack5=lea[rsi+0x30] @0x140859257/285 -> maker triple dwords -> S2C +0x30 @0x14022edc2 */
    int32_t triple38;           /* +0x38: 12B tail dword @0x14022279f-a2(rd)/7bb-bf(wr); maker -> S2C +0x38 @0x14022edd0 */
    float f3c;                  /* +0x3c: serializer i32 lane @0x1402227df(rd)/7ed-f5(wr) guard>=4; host movss xmm0=[rsi+0x3c] @0x14085927a -> [rsp+0x28] -> maker [rsp+0x68] -> S2C +0x3c @0x14022edd4-da; NO finite gate in case/maker (own grep=0) */
};                              /* sizeof 0x40; alloc 0x40 (factory @0x140235a66); wire 48B past header (serializer 0x1402226d0 FULL body this session); end +0x40 exact-fit. */
struct pw_f_s2c_spawn_fish {
    void* vtable;               /* +0x00 vt 0x140b6adb0 (COL 0x140bea0f8 TD 0x140cc9c68 .?AUc_server_to_client_event_spawn_fish@@ pefile this session; slot0 0x1402226d0 SHARED with C2S 0x27 -- SYMBOLS-A:1004 stands) */
    uint64_t subtype;           /* +0x08: 0x68 (104) */
    int32_t id10;               /* +0x10 = maker ebx @0x14022ed9c */
    int32_t type14;             /* +0x14 = maker edi @0x14022eda0 */
    double vec18[3];            /* +0x18..+0x2f = maker triples @0x14022eda4-b7 */
    double triple30;            /* +0x30 = maker triple head @0x14022edc2 */
    int32_t triple38;           /* +0x38 = maker triple tail @0x14022edd0 */
    float f3c;                  /* +0x3c = maker [rsp+0x68] @0x14022edd4-da */
};                              /* sizeof 0x40; alloc 0x40 (maker @0x14022ed5e); wire 48B past header; end +0x40 exact-fit. */
/* session306: C2S 0x28 update_tile_state request (host case @0x140857e3c,
   JT idx39) + shared two-int32 serializer leg.
   Host 0x28 case (session306_host28.txt complete @0x140857e3c-0x140857e55,
   6 insns, jmp tail @0x140857e55): lea rcx,0x18538(%r15) @0x140857e3c
   (host tile-entry array base); r9d=[rax+0x14] @0x140857e43;
   r8d=[rax+0x10] @0x140857e47; edx=(u16)[r13+0x10] @0x140857e4b
   (envelope sender word LOW 16 bits -- forwarded as the register key,
   NOT forwarded whole); call 0x140589390 @0x140857e50 (E8=1 sole census
   this session; .pdata 0x140589390-0x1405894ab pefile TRUE entry;
   SYMBOLS-E:245 tile_entry_register_grid_triple_178 stands -- FULL body
   re-walked this session, NO new F row for the callee); jmp
   0x14085d772 @0x140857e55. ZERO 0x140296910/0x1401e7ce0/0x1401e7d70
   (own grep=0 in case+apply+serializer+factory dumps); ZERO
   [peer+0xa0]/[peer+0xa2] (own grep '0xa0'=0); ZERO fan-out (no pair
   walk, no builder/maker call in case -- own read); ZERO reply. The
   SOLE envelope read is the u16 key @0x140857e4b (own grep %r13=1);
   there is no sender-match compare and no whole-word forwarding.
   Callee 0x140589390 FULL body (session306_apply589390.txt, ret
   @0x1405894aa): entry-select eax=r8d*1000 (imul $0x3e8 @0x1405893aa),
   float test (float)r8d*1000 > 156000.0f @0x1405893cd-c3 (literal
   0x140bb4de0 = 156000.0f bits 0x48185800 pefile this session; seta
   @0x1405893d4 -> r10d 0/1 biased into bucket: eax=[rcx+0x4c]+r10d
   @0x1405893c7/da, div %[rcx+0x48] @0x1405893dd, bucket=edx%... ->
   ctx=ecx*0x270 @0x1405893e2 + base [r11+0x40] @0x1405893e9);
   count=[ctx+0x188] test @0x1405893ed-f7 (0 -> append leg
   @0x14058943b); ring {items@[ctx+0x178], cap@[ctx+0x180],
   head@[ctx+0x184], count@[ctx+0x188]} 12B elems {u16 key@+0,
   i32 gx@+4, i32 gy@+8} slot=(head+i)%cap via div %r11d @0x140589415,
   (idx*3)<<2 @0x140589418; match = key==r14w @0x14058941c &&
   gx==edi @0x140589423 && gy==esi @0x14058942a -> hit exit
   @0x140589490 (NO write -- dedup no-op). Append leg: if
   count==cap @0x140589442-4c grow max(2cap,0x20) via 0x1408e5170
   @0x14058945f (E8=80/E9=1 census; .pdata 0x1408e5170-0x1408e5185
   pefile; sighted call only); slot=(head-1+count_new)%cap div
   @0x140589479 (eax=[rbx+0xc] @0x14058946b, inc/dec/add @46e-75);
   store key/gx/gy @0x140589483/488/48c. NO local zero-test before
   the three divs (div [rcx+0x48] @0x1405893dd, div r11d=cap
   @0x140589415, div r8d=cap @0x140589479 -- own read; host-init
   invariant NOT walked, no crash defect claimed). Direction split
   (load-bearing): C2S 0x28 update_tile_state (vt 0x140ba39d0 COL
   0x140be73b0 TD 0x140cd21e0 .?AUc_client_to_server_request_
   update_tile_state@@ pefile this session, slot0 0x14021fde0
   SHARED 15-home body, alloc 0x18) vs S2C 0x47 update_tile_state
   (vt 0x140b74b88 COL 0x140bd16a0 TD 0x140cde090, slot0 0x140220480
   2xI32+blob codec, SYMBOLS-F:555 -- different class/wire/codec,
   do NOT merge; no evidence this session that 0x28 feeds the S2C
   producer 0x140589730 SYMBOLS-F:553). Serializer 0x14021fde0 FULL
   body re-walked (session306_ser21fde0.txt; rets @0x14021fe36/
   @0x14021fe4a; NO .pdata owner pefile, gap entry; E8=0/E9=0/
   qword=15 census this session -- prior F rows SYMBOLS-F:372/
   :442/:445 stand, NO new serializer symbol this session): mode
   [rdx+0x14]==0 read else write; lane1 i32 ev+0x10 guard>=4
   @0x14021fdec (short -> jb ret @0x14021fe4a, lane2 SKIPPED);
   lane2 i32 ev+0x14 guard>=4 @0x14021fe18 (short -> jb ret).
   Wire past header = 4+4 = 8B; end +0x18 == alloc 0x18 exactly
   (factory @0x1402356bc alloc 0x18, stamp 0x28 @0x1402356cd, vt
   0x140ba39d0 @0x1402356d5-dc, [obj+0x10]=r14 @0x1402356df, slot0
   vcall @0x1402356ec, jmp 0x140234fce @0x1402356ef, owner .pdata
   0x140234dd0-0x140236ec8 pefile). */
struct pw_f_c2s_update_tile_state {
    void* vtable;               /* +0x00 vt 0x140ba39d0 (COL 0x140be73b0 TD 0x140cd21e0 .?AUc_client_to_server_request_update_tile_state@@ pefile this session; slot0 0x14021fde0 SHARED 15-home body -- SYMBOLS-A:755/:230, SYMBOLS-F:372/:442/:445 stand) */
    uint64_t subtype;           /* +0x08: 0x28 (40) */
    int32_t gx10;               /* +0x10: factory [obj+0x10]=r14 @0x1402356df; serializer lane1 read @0x14021fdf7/write @0x14021fe0a (guard>=4 @0x14021fdec); host r8d=[rax+0x10] @0x140857e47 -> callee edi=r8d @0x1405893c0 -> elem +4 @0x140589488; ALSO feeds entry-select eax=r8d*1000 @0x1405893aa */
    int32_t gy14;               /* +0x14: serializer lane2 read @0x14021fe29/write @0x14021fe37 (guard>=4 @0x14021fe18); host r9d=[rax+0x14] @0x140857e43 -> callee esi=r9d @0x1405893bd -> elem +8 @0x14058948c */
};                              /* sizeof 0x18; alloc 0x18 (factory @0x1402356bc); wire 8B past header (serializer 0x14021fde0 re-walked this session); end +0x18 exact-fit. Envelope sender key = (u16)[r13+0x10] @0x140857e4b -> callee r14w @0x1405893b6 -> elem +0 @0x140589483 (NOT a payload lane -- envelope word, recorded here only). */
/* session307: C2S 0x29 get_vehicle_state request (host case @0x140857e5a,
   JT idx40) + shared single-i32 serializer leg. Host case FULLY verified
   (session307_host29_full.txt @0x140857e5a-0x1408585a4, jmp tail
   0x14085d766 @0x1408585a4; adjacent 0x2a @0x1408585a9 boundary only):
   head lookup 0x1405571b0(rcx=lea[r15+0x120d0], edx=[ev+0x10])
   @0x140857e64 -> r13 (vehicle entry), null -> 0x14085e6ee
   @0x140857e6f, [r13+0xe0]==0 -> same @0x140857e75-7d. Publish:
   ctx mode edx=2 @0x140857e91 via 0x14021d390 @0x140857eb5 +
   0x1401f6b90 @0x140857ec9; vehicle obj via 0x14017b3b0([r13+0xe0]+8)
   @0x140857eda -> rbx; publish 0x1404c7990 @0x140857eff
   (.pdata 0x1404c7990-0x1404c811e pefile; E8=9 census this session;
   SYMBOLS-F:556 stands). LEG A (wire 0x2d): cache lookup
   0x14023e210(rcx=r12, edx=[r13+4]) @0x140857f0b (E8=1 sole census;
   NO .pdata owner; SYMBOLS-F:548) -> rdi, null je 0x140857fb1
   @0x140857f16 (SKIP leg A, leg B always runs); hit: serialize
   0x1401f6ed0 @0x140857f37 (E8=28 census; .pdata 0x1401f6ed0-0x1401f7043
   pefile), RLE 0x14021d040 @0x140857f5b (E8=3; .pdata
   0x14021d040-0x14021d25a pefile), cache assign 0x14017b3c0
   @0x140857f6b, [rdi+0x18]=1 @0x140857f70, maker 0x14022d3e0
   @0x140857f91 (E8=1 sole; .pdata 0x14022d3e0-0x14022d494; vt
   0x140b79bc8 COL 0x140bf6238 TD 0x140cd6c90
   .?AUc_server_to_client_event_set_initial_vehicle_state@@ pefile
   this session, slot0 0x14021ffa0 shared id+blob codec). LEG B
   (wire 0x2f): fresh publish @0x140858039, serialize @0x140858059,
   compress 0x14021ce40 @0x140858079 (E8=13 census; .pdata
   0x14021ce40-0x14021cf6e pefile), maker 0x14022d4a0 @0x14085809b
   (E8=1 sole; .pdata 0x14022d4a0-0x14022d554; vt 0x140b94718 COL
   0x140be72b8 TD 0x140ccd770
   .?AUc_server_to_client_event_sync_vehicle_physics@@ pefile this
   session, slot0 0x14021ffa0). TAIL connector broadcast (r12 =
   sender peer resolved at dispatch head @0x140855edd): rail-1
   pair over [veh+0xe0]+8, per-body [body+0x408] index loop with
   four sub-rails -- (1) vcall *0x88 x2 -> [x+0x950] non-null ->
   maker 0x14022e7d0 @0x1408581f9 (create_connection wire 0x30,
   vt 0x140b6eaf8, E8=3 census); (2) vcall *0x128 x2 -> [x+0x190]!=0
   -> maker 0x14022e8b0 @0x140858271 (set_train_connector_state
   wire 0x32, vt 0x140b9b560, E8=7 census); (3) vcall *0xf8 x2 ->
   [x+0x300] non-null -> maker 0x14022e7d0 @0x14085832a; (4) vcall
   *0x1a8 x2 -> [x+0x4a0] non-null -> maker 0x14022e7d0 @0x1408583e3;
   rail-2 pair over [veh+0xe0]+8, per-elem 0x1402de260(rcx=elem,
   edx=(u16)[r12+0x80]) + inner pair vcall *0x330. ZERO
   0x140296910/0x1401e7ce0/0x1401e7d70/[peer+0xa0|0xa2] in case
   (own grep=0). No admin gate, no sender-match compare: the
   envelope word is read only as the 0x1402de260 data arg
   @0x14085847f/54e. Client lane read in case: dword[ev+0x10]
   ONLY. Direction split (load-bearing): C2S 0x29 get_vehicle_state
   (vt 0x140b66be0 COL 0x140bd34a8 TD 0x140ccc3d0
   .?AUc_client_to_server_request_get_vehicle_state@@ pefile this
   session, slot0 0x14021de90 SHARED 38-home single-i32 codec) vs
   S2C 0x2d set_initial_vehicle_state (vt 0x140b79bc8) vs S2C 0x2f
   sync_vehicle_physics (vt 0x140b94718) -- different classes/wires/
   codecs; do NOT merge. S2C wire 0x29 (play_equipment_sfx) is a
   different wire id. Serializer 0x14021de90 FULL body re-walked
   (session307_ser21de90.txt; rets @0x14021deb3/@0x14021dec7; int3
   pad @0x14021dec8-cf to sibling @0x14021ded0 boundary only; NO
   .pdata owner pefile, gap entry; E8=0/E9=0/qword=38 census this
   session -- prior F rows SYMBOLS-F:433 (s192) + :429 (s190 batch)
   stand; new F _f addendum records the 0x29 home only): guard
   remaining>=4 @0x14021de90 (short -> jb ret, lane untouched),
   mode [rdx+0x14]==0 read else write; lane i32 ev+0x10.
   Wire past header = 4B; end +0x14 <= alloc 0x18 (factory
   @0x1402356f4 alloc 0x18, stamp 0x29 @0x140235705, vt 0x140b66be0
   @0x14023570d-14, [obj+0x10]=r14d @0x140235717, slot0 vcall
   @0x140235724, jmp 0x140234fce @0x140235727, owner .pdata
   0x140234dd0-0x140236ec8 pefile). */
struct pw_f_c2s_get_vehicle_state {
    void* vtable;               /* +0x00 vt 0x140b66be0 (COL 0x140bd34a8 TD 0x140ccc3d0 .?AUc_client_to_server_request_get_vehicle_state@@ pefile this session; slot0 0x14021de90 SHARED 38-home single-i32 codec -- SYMBOLS-F:433/:429 stand, new _f addendum records this home) */
    uint64_t subtype;           /* +0x08: 0x29 (41) */
    int32_t vehicle_id10;       /* +0x10: factory [obj+0x10]=r14d @0x140235717; serializer read @0x14021dea6/write @0x14021debc (guard>=4 @0x14021de90); host edx=[ev+0x10] @0x140857e61 -> lookup 0x1405571b0 @0x140857e64 */
};                              /* sizeof 0x18; alloc 0x18 (factory @0x1402356f4); wire 4B past header (serializer 0x14021de90 re-walked this session); end +0x14 <= alloc (4B tail slack). Reverse legs (S2C 0x2d/0x2f, slot0 0x14021ffa0 id+blob, alloc 0x28) are different classes -- do NOT bake them into this struct. */
/* session308: C2S 0x2a set_weather_parameters request (host case @0x1408585a9,
   JT idx41) + shared 3xi32 serializer leg. Host case FULLY verified
   (session308_host2a.txt @0x1408585a9-0x1408585e7, 13 insns, jmp tail
   0x14085d772 @0x1408585e7; adjacent 0x2b @0x1408585ec boundary only):
   STANDARD ADMIN GATE at case head: call 0x140296910 (jmp thunk -> 0x140296940)
   @0x1408585a9, cmpb $0,0x32(%rax) @0x1408585ae, je 0x1408585c3 @0x1408585b2
   (singleton unset -> apply proceeds); else cmpb $0,0xa2(%r12)
   @0x1408585b4 (r12 = sender peer resolved at dispatch head
   0x14023f610 @0x140855edd), je 0x14085d772 @0x1408585bd (NOT admin -> drop
   whole case, no apply, no reply). Apply leg: rcx=lea[r15+0xccea8]
   @0x1408585c3 (weather env subobject), xmm0=[ev+0x18] -> stack20
   @0x1408585ca-cf, xmm3=[ev+0x10] @0x1408585d5, xmm2=[ev+0x14]
   @0x1408585da, rdx=rdi @0x1408585df, call 0x1402c3910 @0x1408585e2
   (E8=2 census this session: here + @0x1408615ac; E9=1; .pdata
   0x1402c3910-0x1402c394b pefile -- head fragment only, body continues
   past .pdata end (see finding 1)). NO pair walk, NO builder call in
   case body, NO sender-match compare, NO [peer+0xa0] test; ZERO
   0x1401e7ce0/0x1401e7d70 in case (own grep=0; the ONLY gate is the
   singleton/admin pair). Contrast 0x29 (s307: ungated publish, sender
   unicast), 0x28 (s306: delegate-register, no reply), 0x2b @0x1408585ec
   (same gate pair, pair-walk broadcast instead -- head sighted this
   session, boundary only): 0x2a is the GATED delegate-apply shape --
   gate lives in the CASE, apply+broadcast live in the callee.
   Apply 0x1402c3910 FULL body re-walked (session308_apply2c3910.txt
   @0x1402c3910-0x1402c39e4, ret @0x1402c39e4, int3 pad @0x1402c39e5-ef
   to sibling apply @0x1402c39f0 -- boundary only): stores first
   (agg=[rcx+0xa4]<-stack60 @0x1402c392d, [rcx+0x94]<-xmm2 @0x1402c3935,
   [rcx+0x9c]<-xmm3 @0x1402c393d), then IF online flag [+0x140cef64f]!=0
   (@0x1402c391a, je 0x1402c39da @0x1402c3945 -> epilogue) walks the
   peer ring at rdx {items+0x1c0,cap+0x1c8,head+0x1cc,count+0x1d0} and
   per peer with [peer+0xa0]==0 && [peer+0x118]==2 && [peer+0x108]!=0
   (@0x1402c397f/988/99d) pushes S2C wire 0x5a via maker 0x14022ddd0
   @0x1402c39c7 into [peer+0x108]+0x18 (4th float from
   [agg+0xa8] @0x1402c399d -- NOTE: agg+0xa8 is NOT written by THIS
   apply; it is written by sibling apply 0x1402c39f0 @0x1402c3a04).
   So the broadcast re-emits THREE request floats + ONE stale/
   sibling-owned float. Maker 0x14022ddd0 FULL body
   (session308_maker22ddd0.txt; .pdata 0x14022ddd0-0x14022dea6 pefile;
   E8=3 census: @0x1402c39c7 + @0x1402c3a8e + @0x140855dd4): alloc 0x20
   @0x14022de03, stamp 0x5a @0x14022de10, vt 0x140b0d2b0
   (COL 0x140be7c80 TD 0x140cd0fd0
   .?AUc_server_to_client_event_set_weather_parameters@@ pefile this
   session, slot0 sibling codec 0x140220300 -- do NOT cite its lanes
   for C2S 0x2a), floats xmm1->+0x10 @0x14022de2c, xmm2->+0x14
   @0x14022de31, xmm3->+0x18 @0x14022de36, stack80->+0x1c
   @0x14022de3c-45, ring-insert grow 0x1408e2260 @0x14022de62 div
   @0x14022de7c store @0x14022de82. Direction split (load-bearing):
   C2S 0x2a set_weather_parameters (vt 0x140b7a9d8 COL 0x140bf6918
   TD 0x140cd7440 .?AUc_client_to_server_request_set_weather_parameters@@
   pefile this session, slot0 0x140220200 SHARED 4-home 3xi32 codec)
   vs S2C 0x5a set_weather_parameters (vt 0x140b0d2b0, slot0
   0x140220300, maker 0x14022ddd0) -- same name, different classes/
   wires/codecs/allocs; do NOT merge. S2C controls sharing
   0x140220200 (pefile this session): set_ocean_wave_params (vt
   0x140b664e0 COL 0x140bc2c20 TD 0x140cd64e0), assign_fishing_...
   (vt 0x140b6b580 COL 0x140bde950 TD 0x140cde8d0), set_game_date
   (vt 0x140bb17b8 COL 0x140bc8350 TD 0x140ccaaf0) -- CONFLICTS.md:503
   (A set_ocean_wave_params vs E assign_fishing) stands, no
   settlement taken. Serializer 0x140220200 FULL body re-walked
   (session308_ser220200.txt @0x140220200-0x14022029c; rets
   @0x140220288/@0x14022029c; int3 pad @0x14022029d-9f to next body
   @0x1402202a0 -- boundary only, do NOT cite its lanes for 0x2a;
   NO .pdata owner pefile, gap entry; E8=0/E9=0/qword=4 census this
   session): mode cmpb $0,0x14(%rdx) @0x140220200; lane1 i32 ev+0x10
   (guard rem>=4 @0x14022020c, jb -> 0x140220238 lane2-skip tail);
   lane2 i32 ev+0x14 (guard @0x14022023e, jb -> ret @0x14022029c);
   lane3 i32 ev+0x18 (checked rem @0x14022026a, jb -> ret; note lane3
   guard loads cursor BEFORE the mode test -- recorded verbatim,
   semantics identical). Cursor +=4 / rem -=4 per lane, both arms.
   Wire past header = 12B (3xI32 as float bits); end +0x1c <= alloc
   0x20 (factory @0x14023572c alloc via r8 @0x14023572c (r8d=0x20 set
   once at @0x140234edb, batch head), stamp 0x2a @0x14023573b, vt
   0x140b7a9d8, qword seed [obj+0x10]=r14 @0x14023574d + dword seed
   [obj+0x18]=r14d @0x140235751 -- seeds are write-source on
   serialize / overwritten on read; serializer touches ev+0x10/14/18
   only), slot0 vcall @0x14023575e, jmp 0x140234fce shared append,
   owner .pdata 0x140234dd0-0x140236ec8 pefile). Host case reads
   ev+0x10/14/18 as FLOATS (movss) -- the wire lanes are bit patterns,
   no finite test anywhere (own grep: ZERO 0x1401e7ce0/0x1401e7d70 in
   case+apply+maker+serializer+factory). */
struct pw_f_c2s_set_weather_parameters {
    void* vtable;               /* +0x00 vt 0x140b7a9d8 (COL 0x140bf6918 TD 0x140cd7440 .?AUc_client_to_server_request_set_weather_parameters@@ pefile this session; slot0 0x140220200 SHARED 4-home 3xi32 codec -- CONFLICTS.md:503 stands) */
    uint64_t subtype;           /* +0x08: 0x2a (42) */
    float f10;                  /* +0x10: factory qword seed [obj+0x10]=r14 @0x14023574d; serializer lane1 read @0x140220217/write @0x140220226 (guard>=4 @0x14022020c); host xmm3=[ev+0x10] @0x1408585d5 -> apply [agg+0x9c] @0x1402c393d */
    float f14;                  /* +0x14: serializer lane2 read @0x140220249/write @0x140220258 (guard>=4 @0x14022023e); host xmm2=[ev+0x14] @0x1408585da -> apply [agg+0x94] @0x1402c3935 */
    float f18;                  /* +0x18: factory dword seed [obj+0x18]=r14d @0x140235751; serializer lane3 read @0x14022027b/write @0x140220289 (guard>=4 @0x14022026a); host xmm0=[ev+0x18] stacked20 @0x1408585ca-cf -> apply [agg+0xa4] @0x1402c392d */
};                              /* sizeof 0x20; alloc 0x20 (factory @0x14023572c via r8=0x20 @0x140234edb); wire 12B past header (serializer 0x140220200 re-walked this session); end +0x1c <= alloc (4B tail slack). Reverse leg (S2C 0x5a, slot0 0x140220300, maker 0x14022ddd0, alloc 0x20) is a different class -- do NOT bake it into this struct. */
/* session309: C2S 0x2b clear_fow request (host case @0x1408585ec,
   JT idx42) + empty-stub serializer leg. Host case FULLY verified
   (session309_host2b.txt @0x1408585ec-0x140858692, 25 insns, end
   jmp 0x14085d772 @0x140858692; adjacent 0x2c @0x140858697 boundary
   only): STANDARD ADMIN GATE at case head: call 0x140296910 (jmp
   thunk -> 0x140296940) @0x1408585ec, cmpb $0,0x32(%rax)
   @0x1408585f1, je 0x140858606 @0x1408585f5 (singleton unset ->
   fan-out proceeds); else cmpb $0,0xa2(%r12) @0x1408585f7 (r12 =
   sender peer resolved at dispatch head 0x14023f610 @0x140855edd),
   je 0x14085d772 @0x140858600 (NOT admin -> drop whole case, no
   fan-out). Fan-out leg (case body, NO sender match, NO [peer+0xa0]
   test): pair over [rdi+0x1c0] via 0x1408afea0 @0x140858614 /
   0x1408afe90 @0x140858627 / 0x14089d1c0 @0x14085863a (empty ->
   tail @0x140858641); per peer: rcx=[[elem]+0x108]+0x18
   @0x14085865c-666, call maker 0x14022e370 @0x14085866a (E8=1 SOLE
   census this session; .pdata 0x14022e370-0x14022e3ed pefile --
   TRUE entry; FULL body re-walked session309_maker22e370.txt:
   alloc 0x10 @0x14022e382, stamp 0x5c @0x14022e38f, vt
   0x140b4ca38 @0x14022e397-39e, NO payload stores (alloc ends at
   header), ring-push grow 0x1408e2260 @0x14022e3be div
   @0x14022e3d8 store @0x14022e3de, ret @0x14022e3ec), advance
   0x14089d1e0 @0x140858676 + has-more @0x140858689 jne loop
   @0x140858690. The case reads ZERO client lanes (own grep %rsi=0
   in case dump) -- payload-free admin trigger. ZERO
   0x1401e7ce0/0x1401e7d70 in case (own grep=0; the ONLY gate is
   the singleton/admin pair). Contrast 0x2a (s308: gated
   DELEGATE-APPLY, 12B float payload, broadcast in callee), 0x21
   (s299: gated scan+despawn loop, empty wire, no S2C echo leg
   walked there), 0x32 @0x14085875a (same gate pair + pair-walk,
   but maker 0x14022e490 carries a movzbl byte lane -- head sighted
   this session in wide dump, boundary only): 0x2b is the GATED
   pair-walk broadcast of an EMPTY S2C event -- gate in CASE,
   broadcast in CASE BODY via maker, nothing in between.
   Direction split (load-bearing): C2S 0x2b clear_fow (vt
   0x140b0ed98 COL 0x140bd6660 TD 0x140cda2a8
   .?AUc_client_to_server_request_clear_fow@@ pefile this session,
   slot0 0x14008fce0 bare-ret stub, alloc 0x10, wire 0B past
   header) vs S2C 0x5c clear_fow (vt 0x140b4ca38 COL 0x140bcc6d8
   TD 0x140ccc220 .?AUc_server_to_client_event_clear_fow@@ pefile
   this session, slot0 SAME stub 0x14008fce0, maker 0x14022e370,
   alloc 0x10, wire 0B past header) -- same name, different
   classes/vts, SAME empty codec body; do NOT merge. Serializer
   stub @0x14008fce0: 3B c2 00 00 (ret $0x0), int3 pad to
   neighbours -- boundary only; NO .pdata owner pefile this
   session, gap entry; E8=71/E9=11/qword=6386 census this session
   (stub addr occurrences, NOT homes); CONFLICTS.md:12 (A
   shared_void_noop_stub vs F c_client_to_server_request_clear_all_vehicles_serialize_f
   vs I c2s_empty_serialize_f_thread) stands without settlement;
   F addenda stand at SYMBOLS-F:434/:831/:845/:853/:865/:867. What
   clears fog-of-war on the client after receiving S2C 0x5c was NOT
   walked this session (the host case + maker ARE the terminus
   here) -- do NOT cite a client-side effect from this walk. */
struct pw_f_c2s_clear_fow {
    void* vtable;               /* +0x00 vt 0x140b0ed98 (COL 0x140bd6660 TD 0x140cda2a8 .?AUc_client_to_server_request_clear_fow@@ pefile this session; slot0 0x14008fce0 bare-ret stub -- CONFLICTS.md:12 stands) */
    uint64_t subtype;           /* +0x08: 0x2b (43) */
};                              /* sizeof 0x10; alloc 0x10 (factory @0x140235766 ecx=0x10 @0x140235766 + call 0x14095ca68 @0x14023576b, stamp 0x2b @0x140235777, vt 0x140b0ed98 @0x14023577f-786, NO payload stores, NO seeds, slot0 vcall @0x140235792, jmp shared append 0x140234fce @0x140235795, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire 0B past header (serializer 0x14008fce0 is a bare ret -- nothing serialized either way). Reverse leg (S2C 0x5c, vt 0x140b4ca38, slot0 SAME stub 0x14008fce0, maker 0x14022e370, alloc 0x10) is a different class -- do NOT bake it into this struct. */

/* session310: C2S 0x2c set_weather_stepping request (host case @0x140858697,
   JT idx43) + bool-codec serializer leg. Host case FULLY verified
   (session310_host2c.txt @0x140858697-0x140858738, 26 insns, end
   jmp 0x14085d772 @0x140858738; adjacent 0x1f-unicast @0x14085873d
   + 0x32 @0x14085875a boundary/site only): STANDARD ADMIN GATE at
   case head: call 0x140296910 (jmp thunk -> 0x140296940) @0x140858697,
   cmpb $0,0x32(%rax) @0x14085869c, je 0x1408586b1 @0x1408586a0
   (singleton unset -> fan-out proceeds); else cmpb $0,0xa2(%r12)
   @0x1408586a2 (r12 = sender peer resolved at dispatch head
   0x14023f610 @0x140855edd), je 0x14085d772 @0x1408586ab (NOT admin
   -> drop whole case, no fan-out). Fan-out leg (case body, NO
   sender match, NO [peer+0xa0] test): pair over [rdi+0x1c0] via
   0x1408afea0 @0x1408586bf / 0x1408afe90 @0x1408586d2 /
   0x14089d1c0 @0x1408586e5 (empty -> tail @0x1408586ec); per peer:
   elem=0x1408af590 @0x1408586f9, rcx=[[elem]+0x108]+0x18
   @0x1408586fe-08, edx=movzbl [rsi+0x10] @0x14085870c (the ONE
   client lane -- single byte read), call maker 0x14022e3f0
   @0x140858710 (E8=2 census this session: here + @0x1408534e5
   single-player producer; .pdata 0x14022e3f0-0x14022e481 pefile --
   TRUE entry; FULL body session310_maker22e3f0.txt: alloc 0x18
   @0x14022e405, stamp 0x5d @0x14022e417, vt 0x140b7a9c8 @0x14022e41f-26,
   dead zero byte @+0x10 @0x14022e429 then edx-byte -> [+0x10]
   @0x14022e42d, ring-push grow 0x1408e2260 @0x14022e44d div
   @0x14022e467 store @0x14022e46d), advance 0x14089d1e0
   @0x14085871c + has-more @0x14085872f jne loop @0x140858736. The
   case reads exactly ONE client lane ([ev+0x10] byte) -- a 1B-bool
   admin trigger. ZERO 0x1401e7ce0/0x1401e7d70 in case (own grep=0;
   the ONLY gate is the singleton/admin pair). Contrast 0x2b
   (s309: gated pair-walk broadcast of EMPTY S2C 0x5c, ZERO client
   lanes read, maker 0x14022e370 rcx-ONLY -- 0x2c differs ONLY by
   the movzbl byte lane + byte-carrying maker 0x14022e3f0), 0x2a
   (s308: gated DELEGATE-APPLY, 12B float payload, broadcast in
   callee; 3 lanes read -- 0x2c has no callee, broadcast in CASE
   BODY), 0x32 @0x14085875a (same gate pair + pair-walk, maker
   0x14022e490 carries movzbl byte lane -- head sighted in wide
   dump, boundary only): 0x2c is the GATED pair-walk broadcast of
   a 1B-bool S2C event -- gate in CASE, broadcast in CASE BODY via
   maker, nothing in between. Direction split (load-bearing):
   C2S 0x2c set_weather_stepping (vt 0x140b7b948 COL 0x140bd68a8
   TD 0x140cd8bf0 .?AUc_client_to_server_request_set_weather_stepping@@
   pefile this session, slot0 0x140220640 SHARED bool codec,
   alloc 0x18, wire 1B past header) vs S2C 0x5d set_weather_stepping
   (vt 0x140b7a9c8 COL 0x140be3470 TD 0x140ce2a80
   .?AUc_server_to_client_event_set_weather_stepping@@ pefile this
   session, slot0 SAME codec 0x140220640, maker 0x14022e3f0,
   alloc 0x18, wire 1B past header) -- same name, different
   classes/vts, SAME bool codec body; do NOT merge. Serializer
   codec @0x140220640: bool byte @ev+0x10, ==1-normalized both arms
   (cmpb $1 @0x140220640 -> sete %r9b @0x140220648; read arm
   @0x140220652-75, write arm @0x140220679-9a; rets
   @0x140220678/@0x14022069d, int3 pad to next body @0x1402206a0 --
   boundary only); NO .pdata owner pefile this session, gap entry;
   E8=0/E9=0/qword=13 census this session (codec addr occurrences,
   NOT homes); CONFLICTS.md:505 (A set_wind_direction_stepping::exchange
   vs D update_voice_state::virtual_0 vs F set_parachute_open::serialize_f
   vs I set_sleep_serialize_f_thread) stands without settlement;
   F addenda stand at SYMBOLS-F:452/:704. Factory @0x14023579a:
   ecx=0x18 @0x14023579a + call 0x14095ca68 @0x14023579f, stamp 0x2c
   @0x1402357ab, vt 0x140b7b948 @0x1402357b3-ba, byte seed
   [obj+0x10]=0 @0x1402357bd, slot0 vcall @0x1402357ca, jmp shared
   append 0x140234fce @0x1402357cd, owner .pdata
   0x140234dd0-0x140236ec8 pefile -- seed overwritten by stream
   byte on read / by [ev+0x10] on serialize; factory body stores
   NOTHING else past header. What a client does with S2C 0x5d on
   receive was NOT walked this session (the host case + maker ARE
   the terminus here) -- do NOT cite a client-side effect from
   this walk. */
struct pw_f_c2s_set_weather_stepping {
    void* vtable;               /* +0x00 vt 0x140b7b948 (COL 0x140bd68a8 TD 0x140cd8bf0 .?AUc_client_to_server_request_set_weather_stepping@@ pefile this session; slot0 0x140220640 SHARED bool codec -- CONFLICTS.md:505 stands) */
    uint64_t subtype;           /* +0x08: 0x2c (44) */
    uint8_t flag10;             /* +0x10: factory byte seed [obj+0x10]=0 @0x1402357bd; serializer bool byte (cmpb $1/sete normalize @0x140220640-48, read movzbl @0x14022065c -> sete-store @0x140220675, write mov %r9b,(%rax) @0x140220683 + store-back @0x14022069a); host edx=movzbl [rsi+0x10] @0x14085870c -> maker [obj+0x10]=bl @0x14022e42d */
};                              /* sizeof 0x18; alloc 0x18 (factory @0x14023579a ecx=0x18 @0x14023579a + call 0x14095ca68 @0x14023579f, stamp 0x2c @0x1402357ab, vt 0x140b7b948 @0x1402357b3-ba, byte seed [obj+0x10]=0 @0x1402357bd, slot0 vcall @0x1402357ca, jmp shared append 0x140234fce @0x1402357cd, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire 1B past header (serializer 0x140220640 re-walked this session); end +0x11 <= alloc (7B tail slack). Reverse leg (S2C 0x5d, vt 0x140b7a9c8, slot0 SAME codec 0x140220640, maker 0x14022e3f0, alloc 0x18) is a different class -- do NOT bake it into this struct. */
/* session311: C2S 0x32 set_time_of_day_stepping request (host case @0x14085875a,
   JT idx49) + bool-codec serializer leg. Host case FULLY verified
   (session311_host32.txt @0x14085875a-0x140858806 -- jmp tail
   0x14085d772 @0x140858806, loop-head nopw alignment @0x1408587b5-bf;
   adjacent 0x1f-unicast @0x14085873d + next case @0x14085880b
   boundary/site only in session311_host32_wide.txt): STANDARD ADMIN
   GATE at case head: call 0x140296910 (jmp thunk -> 0x140296940)
   @0x14085875a, cmpb $0,0x32(%rax) @0x14085875f, je 0x140858774
   @0x140858763 (singleton unset -> fan-out proceeds); else
   cmpb $0,0xa2(%r12) @0x140858765 (r12 = sender peer resolved at
   dispatch head 0x14023f610 @0x140855edd), je 0x14085d772
   @0x14085876e (NOT admin -> drop whole case, no fan-out).
   Fan-out leg (case body, NO sender match, NO [peer+0xa0] test):
   pair over [rdi+0x1c0] via 0x1408afea0 @0x140858782 /
   0x1408afe90 @0x140858795 / 0x14089d1c0 @0x1408587a8 (empty ->
   tail @0x1408587af); per peer: elem=0x1408af590 @0x1408587c7,
   rcx=[[elem]+0x108]+0x18 @0x1408587cc-d6, edx=movzbl
   [rsi+0x10] @0x1408587da (the ONE client lane -- single byte
   read, own grep %rsi=1 in case dump), call maker 0x14022e490
   @0x1408587de (E8=2 census this session: here + @0x140853501
   single-player producer; .pdata 0x14022e490-0x14022e521 pefile --
   TRUE entry; FULL body session311_maker22e490.txt: alloc 0x18
   @0x14022e4a5, stamp 0x59 @0x14022e4b7, vt 0x140b72480
   @0x14022e4bf-c6, dead zero byte @+0x10 @0x14022e4c9 then
   edx-byte -> [+0x10] @0x14022e4cd, ring-push grow 0x1408e2260
   @0x14022e4ed div @0x14022e507 store @0x14022e50d), advance
   0x14089d1e0 @0x1408587ea + has-more @0x1408587fd jne loop
   @0x140858804. Frame slots lea 0x350(%rbp)/0xc60(%rbp) (contrast
   0x2c s310 0x340/0xc50 -- do NOT merge slots). The case reads
   exactly ONE client lane ([ev+0x10] byte) -- a 1B-bool admin
   trigger. ZERO 0x1401e7ce0/0x1401e7d70 in case (own grep=0; the
   ONLY gate is the singleton/admin pair). Contrast 0x2c (s310:
   gated pair-walk broadcast of 1B-bool S2C 0x5d
   set_weather_stepping, maker 0x14022e3f0 -- 0x32 differs ONLY by
   type/name/maker/stamp + frame slots), 0x2b (s309: gated
   pair-walk broadcast of EMPTY S2C 0x5c, ZERO client lanes read,
   maker 0x14022e370 rcx-ONLY), 0x33 @0x140858a1a (UNGATED
   sender-state write + [peer+0x16b]-filtered fan-out, maker
   0x14022e030 -- head sighted in wide dump, boundary only):
   0x32 is the GATED pair-walk broadcast of a 1B-bool S2C event --
   gate in CASE, broadcast in CASE BODY via maker, nothing in
   between. Direction split (load-bearing): C2S 0x32
   set_time_of_day_stepping (vt 0x140b6ab40 COL 0x140bdd2c8 TD
   0x140cddde0 .?AUc_client_to_server_request_set_time_of_day_stepping@@
   pefile this session, slot0 0x140220640 SHARED bool codec,
   alloc 0x18, wire 1B past header) vs S2C 0x59
   set_time_of_day_stepping (vt 0x140b72480 COL 0x140bc4608 TD
   0x140ce0ce0 .?AUc_server_to_client_event_set_time_of_day_stepping@@
   pefile this session, slot0 SAME codec 0x140220640, maker
   0x14022e490, alloc 0x18, wire 1B past header) -- same name,
   different classes/vts, SAME bool codec body; do NOT merge.
   Serializer codec @0x140220640: bool byte @ev+0x10,
   ==1-normalized both arms (cmpb $1 @0x140220640 -> sete %r9b
   @0x140220648; read arm @0x140220652-75, write arm
   @0x140220679-9a; rets @0x140220678/@0x14022069d, int3 pad to
   next body @0x1402206a0 -- boundary only); NO .pdata owner
   pefile this session, gap entry; E8=0/E9=0/qword=13 census
   this session (codec addr occurrences, NOT homes);
   CONFLICTS.md:505 (A set_wind_direction_stepping::exchange
   vs D update_voice_state::virtual_0 vs F
   set_parachute_open::serialize_f vs I
   set_sleep_serialize_f_thread) stands without settlement;
   F addenda stand at SYMBOLS-F:452/:704/:892 (s310 0x2c home).
   Factory @0x140235b51: ecx=0x18 @0x140235b51 + call 0x14095ca68
   @0x140235b56, stamp 0x32 @0x140235b65, vt 0x140b6ab40
   @0x140235b6d-74, byte seed [obj+0x10]=0 @0x140235b77, slot0
   vcall @0x140235b84, jmp shared append 0x140234fce
   @0x140235b87, owner .pdata 0x140234dd0-0x140236ec8 pefile,
   batch slot [rbp+0x88] @0x140235b5e -- seed overwritten by
   stream byte on read / by [ev+0x10] on serialize; factory body
   stores NOTHING else past header. What a client does with S2C
   0x59 on receive was NOT walked this session (the host case +
   maker ARE the terminus here) -- do NOT cite a client-side
   effect from this walk. */
struct pw_f_c2s_set_time_of_day_stepping {
    void* vtable;               /* +0x00 vt 0x140b6ab40 (COL 0x140bdd2c8 TD 0x140cddde0 .?AUc_client_to_server_request_set_time_of_day_stepping@@ pefile this session; slot0 0x140220640 SHARED bool codec -- CONFLICTS.md:505 stands) */
    uint64_t subtype;           /* +0x08: 0x32 (50) */
    uint8_t flag10;             /* +0x10: factory byte seed [obj+0x10]=0 @0x140235b77; serializer bool byte (cmpb $1/sete normalize @0x140220640-48, read movzbl @0x14022065c -> sete-store @0x140220675, write mov %r9b,(%rax) @0x140220683 + store-back @0x14022069a); host edx=movzbl [rsi+0x10] @0x1408587da -> maker [obj+0x10]=bl @0x14022e4cd */
};                              /* sizeof 0x18; alloc 0x18 (factory @0x140235b51 ecx=0x18 @0x140235b51 + call 0x14095ca68 @0x140235b56, stamp 0x32 @0x140235b65, vt 0x140b6ab40 @0x140235b6d-74, byte seed [obj+0x10]=0 @0x140235b77, slot0 vcall @0x140235b84, jmp shared append 0x140234fce @0x140235b87, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0x88] @0x140235b5e); wire 1B past header (serializer 0x140220640 re-walked this session); end +0x11 <= alloc (7B tail slack). Reverse leg (S2C 0x59, vt 0x140b72480, slot0 SAME codec 0x140220640, maker 0x14022e490, alloc 0x18) is a different class -- do NOT bake it into this struct. */

/* session312: C2S 0x33 set_sleep. UNGATED sender-state write +
   change-gated broadcast (distinct from 0x32 gated pair-walk).
   The case stores [ev+0x10] byte -> [sender_peer+0x16b] ALWAYS
   (@0x140858a1a-1e), scans the peer ring for any [peer+0x16b]!=0
   (dil=1 seed; xor dil,dil @0x140858aad on first nonzero; empty
   ring falls through with dil STILL 1), then change-gates against
   [game+0xce387]: equal -> drop whole case (0x140856d2f); else
   store dil->[game+0xce387] and fan out THE GATE VALUE (not the
   wire byte) via maker 0x14022e030 (edx=movzbl [game+0xce387]
   @0x140858b1a). No 0x140296910 / [peer+0xa0] / sender-match /
   finite gate in case (own grep=0). S2C reply 0x0a set_sleep
   (vt 0x140b64508, slot0 SAME codec 0x140220640, maker
   0x14022e030 alloc 0x18) is a different class -- do not merge.
   [peer+0x16b] is the disable-sleep-opt-out flag per the case
   store; the game byte [game+0xce387] is the change-gated
   broadcast value (writers elsewhere NOT walked -- E:805
   single-player producer @0x140855a8b reads it sighted only).
   Namespace: pw_f_c2s_set_sleep (session312). */
struct pw_f_c2s_set_sleep {
    void* vtable;               /* +0x00 vt 0x140af5e58 (COL 0x140be18d8 TD 0x140cd9850 .?AUc_client_to_server_request_set_sleep@@ pefile this session; slot0 0x140220640 SHARED bool codec -- CONFLICTS.md:505 stands) */
    uint64_t subtype;           /* +0x08: 0x33 (51) */
    uint8_t flag10;             /* +0x10: factory byte seed [obj+0x10]=0 @0x140235c63; serializer bool byte (cmpb $1/sete normalize @0x140220640-48, read movzbl @0x14022065c -> sete-store @0x140220675, write mov %r9b,(%rax) @0x140220683 + store-back @0x14022069a); host movzbl [rax+0x10] -> [r12+0x16b] @0x140858a1a-1e (sender state write, unconditional) */
};                              /* sizeof 0x18; alloc 0x18 (factory @0x140235c3d ecx=0x18 @0x140235c3d + call 0x14095ca68 @0x140235c42, stamp 0x33 @0x140235c51, vt 0x140af5e58 @0x140235c59-60, byte seed [obj+0x10]=0 @0x140235c63, slot0 vcall @0x140235c67, jmp shared append 0x140234fce @0x140235c73, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0xa8] @0x140235c4a); wire 1B past header (serializer 0x140220640 re-walked this session); end +0x11 <= alloc (7B tail slack). Reverse leg (S2C 0x0a, vt 0x140b64508, slot0 SAME codec 0x140220640, maker 0x14022e030, alloc 0x18) is a different class -- do NOT bake it into this struct. */
/* session313: C2S 0x2d play_emote_index. UNGATED pair-walk
   broadcast of a single i32 emote index (distinct from 0x33
   ungated sender-store + change-gated broadcast of a game byte;
   distinct from 0x2c gated pair-walk of a 1B bool). The case
   reads ONE client lane ([ev+0x10] -> maker r8d @0x140858bea)
   plus the envelope sender word as DATA only (edx=(u16)
   [r13+0x10] @0x140858bee -> maker [+0x10] u16 lane), pair-walks
   [rdi+0x1c0] with NO admin gate, NO sender-match, NO
   [peer+0xa0] test, and fans out S2C 0x5f play_emote_index
   (maker 0x14022df80, alloc 0x18, stamp 0x5f @0x14022dfb0, vt
   0x140b6a450) to EVERY peer including the sender. Empty ring
   -> loop-tail 0x14085d772 @0x140858bc5 BEFORE any alloc.
   Forwarded lane canonicalization: maker zero-stores are dead;
   [obj+0x10]=di @0x14022dfd1 (u16 sender) + [obj+0x14]=ebx
   @0x14022dfcd (i32 emote) -- second stores win. S2C codec
   0x14021f310 streams u16 then i32 (silent-skip each lane).
   C2S codec 0x14021de90 streams single i32 @+0x10 (4B wire).
   Namespace: pw_f_c2s_play_emote_index (session313). */
struct pw_f_c2s_play_emote_index {
    void* vtable;               /* +0x00 vt 0x140b07558 (COL 0x140bd90e0 TD 0x140cd48f0 .?AUc_client_to_server_request_play_emote_index@@ pefile this session; slot0 0x14021de90 SHARED single-i32 codec qword=38 -- CONFLICTS.md:495/492 stand) */
    uint64_t subtype;           /* +0x08: 0x2d (45) */
    int32_t emote_index10;      /* +0x10: factory [obj+0x10]=r14d @0x140235829; serializer i32 @+0x10 (guard>=4 @0x14021de90, read @0x14021dea6 / write @0x14021deb4-bc); host r8d=[rsi+0x10] @0x140858bea -> maker [+0x14] @0x14022dfcd */
};                              /* sizeof 0x18; alloc 0x18 (factory @0x140235806 ecx=0x18 @0x140235806 + call 0x14095ca68 @0x14023580b, stamp 0x2d @0x140235817, vt 0x140b07558 @0x14023581f-26, dword seed @0x140235829, slot0 vcall @0x140235836, jmp shared append 0x140234fce @0x140235839, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0x30] @0x140235813); wire 4B past header (serializer 0x14021de90 re-walked this session); end +0x14 <= alloc (4B tail slack). Reverse leg (S2C 0x5f, vt 0x140b6a450, slot0 0x14021f310 u16+i32 codec qword=4, maker 0x14022df80 alloc 0x18) is a different class -- do NOT bake it into this struct. */
/* session314: C2S 0x2e notify_waiting_to_spawn. EMPTY-payload
   sender-state ONE-BYTE set (distinct from 0x2d ungated
   pair-walk broadcast of a 4B i32; distinct from 0x33 ungated
   sender-store + change-gated broadcast; distinct from 0x34
   sender-state 3-dword+delta write). The host case is two
   instructions: movb $1,[sender_peer+0x16a]
   @0x140858c20 + jmp loop-tail 0x14085d772 @0x140858c29.
   NO gate head, NO lookup, NO fan-out, NO maker, NO envelope
   read, NO [peer+0xa0] test, NO finite gate (own grep=0 in
   case + factory + serializer). The C2S object carries no
   lanes past the 16B header (factory alloc 0x10 stores
   nothing past header; slot0 is the bare-ret stub
   0x14008fce0, wire 0B). r12 at JT entry is the sender peer
   resolved at dispatch head 0x14023f610 @0x140855edd
   (carried; sighted this session in the s313 head note).
   [peer+0x16a] semantics beyond "byte set to 1 by 0x2e" are
   NOT claimed (readers NOT walked this session).
   Namespace: pw_f_c2s_notify_waiting_to_spawn (session314). */
struct pw_f_c2s_notify_waiting_to_spawn {
    void* vtable;               /* +0x00 vt 0x140b85378 (COL 0x140beafa8 TD 0x140cd97d0 .?AUc_client_to_server_request_notify_waiting_to_spawn@@ pefile this session -- see PROGRESS for exact TD; slot0 0x14008fce0 bare-ret stub qword=6386 -- CONFLICTS.md:12 stands) */
    uint64_t subtype;           /* +0x08: 0x2e (46) */
};                              /* sizeof 0x10; alloc 0x10 (factory @0x14023583e ecx=0x10 @0x14023583e + call 0x14095ca68 @0x140235843, stamp 0x2e @0x14023584f, vt 0x140b85378 @0x140235857, NO payload stores, slot0 vcall @0x14023586a, jmp shared append 0x140234fce @0x14023586d, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0x38] @0x14023584b); wire 0B past header (serializer 0x14008fce0 bare ret re-walked this session); end +0x10 == alloc (exact fit, no slack, no lanes). NO S2C reverse leg walked this session (the host case has no maker -- own read); do NOT mint one. */
/* session315: C2S 0x34 set_net_stats. UNGATED four-lane
   sender-state write (distinct from 0x2e two-instruction
   constant byte set; distinct from 0x33 sender-store +
   change-gated broadcast; distinct from 0x2d/0x32/0x2c
   pair-walk broadcasts). The host case is nine instructions,
   zero calls: [peer+0xa4]=[ev+0x18] @0x140858b53-56,
   [peer+0xa8]=[ev+0x1c] @0x140858b5e-61,
   [peer+0xac]=[ev+0x20] @0x140858b69-6c,
   [peer+0xb4]=[ctx+0x33c]-[ev+0x10] @0x140858b74-7d,
   jmp loop-tail 0x14085d772 @0x140858b85. NO gate head, NO
   lookup, NO fan-out, NO maker, NO envelope read, NO
   [peer+0xa0] test, NO finite gate on any lane (own grep=0
   in case + factory + serializer). r12 at JT entry is the
   sender peer resolved at 0x14023f610 @0x140855edd; rax and
   rsi both alias the deserialized client object (rax saved
   @0x140855f87, rsi from 0x1408af670 @0x140855f84 this
   session); rdi is host/session arg2 whose [+0x33c] is the
   delta base (mov %r8,%rdi @0x140855eb2). [peer+0xa4/+0xa8/
   +0xac/+0xb4] semantics beyond written-by-0x34 are NOT
   claimed (readers NOT walked this session).
   Namespace: pw_f_c2s_set_net_stats (session315). */
struct pw_f_c2s_set_net_stats {
    void* vtable;               /* +0x00 vt 0x140b8eec8 (COL 0x140bd83b8 TD 0x140ce2e98 .?AUc_client_to_server_request_set_net_stats@@ pefile this session; slot0 0x140232990 qword+3xdword codec qword=1 -- CONFLICTS.md:579 stands) */
    uint64_t subtype;           /* +0x08: 0x34 (52) */
    uint64_t netstat_qword;     /* +0x10: qword lane (factory seed [obj+0x10]=r14 @0x140235c9e; codec guard 8B @0x14023299c; host delta subtrahend [rsi+0x10] @0x140858b7a) */
    int32_t  netstat_a;         /* +0x18: dword lane (seed r14 @0x140235ca2; codec @0x1402329db; host -> [peer+0xa4] @0x140858b56) */
    int32_t  netstat_b;         /* +0x1c: dword lane (codec @0x140232a0d; host -> [peer+0xa8] @0x140858b61) */
    int32_t  netstat_c;         /* +0x20: dword lane (seed r14d @0x140235ca6; codec @0x140232a3f; host -> [peer+0xac] @0x140858b6c) */
};                              /* sizeof 0x28; alloc 0x28 (factory @0x140235c78 ecx=0x28 @0x140235c78 + call 0x14095ca68 @0x140235c7d, stamp 0x34 @0x140235c8c, vt 0x140b8eec8 @0x140235c94-9b, seeds @0x140235c9e/a2/a6, slot0 vcall @0x140235cb3, jmp shared append 0x140234fce @0x140235cb6, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0xb0] @0x140235c85); wire 20B past header (8+4+4+4, codec 0x140232990 re-walked this session); extent +0x24, 4B tail slack to alloc end +0x28. NO S2C reverse leg in this case (zero calls -- own read); do NOT mint one. Stamp 0x34 shared with S2C add_vehicle_physics_contact (vt 0x140baf030) -- per-direction namespace, do NOT merge. */
/* session316: C2S 0x35 use_vehicle_inventory (distinct from
   0x34 four-lane sender write s315; distinct from 0x2e two-insn
   set s314; distinct from 0x2d/0x32/0x2c pair-walk broadcasts
   s313/s311/s310 -- this is an inline-mint pair-walk broadcast
   with a NEW immediate-stamp S2C 0x20 leg). Host case
   @0x140856d38 (JT idx52): floor lea [rdi+0x1c0] @0x140856d38,
   pair-walk head [rbp+0x240] + count [rbp+0x248] + limit
   [rdx+0x10]->[rbp-0x60] @0x140856d4d-57, head cmp/jne/je
   @0x140856d5d-65 (je floor-done 0x14085a5b4), elem
   0x1408af590 @0x140856d72, [peer+0x108]->r13 @0x140856d7a,
   ev reads via %rsi ([ev+0x14] dword, [ev+0x18] dword,
   [ev+0x1c] double, [ev+0x24] dword) + reload rsi from
   [-0x58(%rbp)] @0x140856dd3 then [ev+0x38] 16B movups,
   [ev+0x48] double, [ev+0x50] dword; envelope via
   [-0x58(%rbp)] qword->+0x10 dword @0x140856d95 and word
   via [-0x70(%rbp)]->+0x10 @0x140856d9c; alloc 0x48
   @0x140856da0+call 0x14095ca68 @0x140856da5, ctor
   0x140221d50 @0x140856db4 (rcx-form stamp 0x20 @+8
   @0x140221d52, vt 0x140b00410 @0x140221d65, defaults
   +0x24=0xffffff00/+0x28=0xff/+0x30=0), S2C fills at
   +0x10 word, +0x14 dword, +0x18 16B, +0x28 double,
   +0x30 dword, +0x34 dword, +0x38 dword, +0x3c double,
   +0x44 dword; push 0x1408b8fa0(lea [r13+0x18]) @0x140856df4
   + store r15 @0x140856df9; counter inc @0x140856e02,
   jmp loop-head 0x140856d57 @0x140856e13. NO 0x140296910
   gate, NO 0x1401e7ce0/0x1401e7d70, NO [peer+0xa0], NO
   envelope compare (%r13 is pair peer, not envelope; own
   grep=0 in case+factory+serializer+maker). r12 at JT entry
   is the sender peer (dispatcher head 0x14023f610
   @0x140855edd, sighted session315_head; NOT read in this
   case); rdi is host/session arg2 whose [+0x1c0] is the
   pair-walk floor; [-0x70(%rbp)] envelope word source is
   dispatcher spill -- semantics beyond envelope-u16 NOT
   claimed (readers NOT walked this session).
   Namespace: pw_f_c2s_use_vehicle_inventory (session316). */
struct pw_f_c2s_use_vehicle_inventory {
    void* vtable;               /* +0x00 vt 0x140b62c70 (COL 0x140bc95b8 TD 0x140cda210 .?AUc_client_to_server_request_use_vehicle_inventory@@ pefile this session; slot0 0x140232a70 6xdword+itemsub codec qword=1) */
    uint64_t subtype;           /* +0x08: 0x35 (53) */
    int32_t  useinv_a;          /* +0x10: dword lane (factory qword seed r14 @0x140235d20; codec @0x140232a87; host -> S2C +0x14 dword @0x140856dc0 via [-0x58] reload) */
    int32_t  useinv_b;          /* +0x14: dword lane (seed r14 @0x140235d24; codec @0x140232ab9; host esi -> S2C +0x34 @0x140856dc3) */
    int32_t  useinv_c;          /* +0x18: dword lane (seed r14 @0x140235d28; codec @0x140232aeb; host r14d -> S2C +0x38 @0x140856dc6) */
    int32_t  useinv_d_lo;       /* +0x1c: low dword of double lane (codec dword @0x140232b1d; host movsd -> S2C +0x3c @0x140856dca) */
    int32_t  useinv_d_hi;       /* +0x20: high dword of double lane */
    int32_t  useinv_e;          /* +0x24: dword lane (codec dword @0x140232b81; host r12d -> S2C +0x44 @0x140856dcf) */
    uint8_t  gap28;             /* +0x28 byte 0 (factory seed 0 @0x140235d2c) -- NOT streamed */
    uint8_t  pad29[15];         /* +0x29..+0x37 unstaged bytes (gap to item-sub; NOT streamed by C2S codec head) */
    uint8_t  itemsub38[0x19];   /* +0x38 item-sub 0x14021d3f0 block (i32@+0/+4/+8, bool@+0xc, i32@+0xd unaligned, i32@+0x10, bool@+0x18; end +0x51; tail jmp @0x140232b9e) */
    uint8_t  pad51[7];          /* +0x51..+0x57 tail slack to alloc 0x58 */
};                              /* sizeof 0x58; alloc 0x58 (factory @0x140235cfa ecx=0x58 @0x140235cfa + call 0x14095ca68 @0x140235cff, stamp 0x35 @0x140235d0e, vt 0x140b62c70 @0x140235d16-1d, seeds @0x140235d20-4b, jmp shared append-tail 0x140234fc3 @0x140235d4f (slot0 vcall + append at tails, walked this session), owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0xc0] @0x140235d07); wire past header = 6x4 + 0x19 = 49B (codec 0x140232a70 re-walked this session); extent +0x51 <= alloc 0x58 (7B tail slack). */
/* session316 S2C 0x20 use_vehicle_inventory (host-minted
   reply leg, NOT a stamp collision: S2C 0x20 vs C2S 0x35,
   different subtypes/classes/vts/codecs/wires). Inline
   mint only: alloc 0x48 @0x140856da0 + ctor 0x140221d50
   @0x140856db4 (rcx-form stamp 0x20 @+8 @0x140221d52,
   vt 0x140b00410 @0x140221d65, defaults +0x24=0xffffff00
   @0x140221d73, byte+0x28=0xff @0x140221d7a, byte+0x30=0
   @0x140221d81); codec slot0 0x140221d90 (.pdata
   0x140221d90-0x140221f09, qword=1) NOT walked this
   session -- wire NOT claimed. Host fills beyond envelope
   (+0x10 word from [-0x70(%rbp)] @0x140856d9c, +0x14 dword
   from [-0x58(%rbp)] qword->+0x10 @0x140856d95) are inline
   stores only.
   Namespace: pw_f_s2c_use_vehicle_inventory (session316). */
struct pw_f_s2c_use_vehicle_inventory {
    void* vtable;               /* +0x00 vt 0x140b00410 (COL 0x140bed810 TD 0x140cdacd0 .?AUc_server_to_client_event_use_vehicle_inventory@@ pefile this session; slot0 0x140221d90) */
    uint64_t subtype;           /* +0x08: 0x20 (32) */
    uint16_t env_u16;           /* +0x10: word (host store @0x140856dbc; ctor zero @0x140221d61) */
    uint16_t pad12;             /* +0x12..+0x13 pad (no host store sighted) */
    int32_t  key_a;             /* +0x14: dword (host store @0x140856dc0; ctor zero @0x140221d6b) */
    uint8_t  pad18[16];         /* +0x18..+0x27 16B host movups @0x140856ddb (raw bytes, no lane split claimed) */
    int32_t  d28_lo;            /* +0x28: low dword of double lane (host movsd @0x140856de4) */
    int32_t  d28_hi;            /* +0x2c: high dword of double lane */
    int32_t  v30;               /* +0x30: dword (host @0x140856dec; ctor byte 0 @0x140221d81) */
    int32_t  v34;               /* +0x34: dword (host @0x140856dc3; ctor zero @0x140221d84) */
    int32_t  v38;               /* +0x38: dword (host @0x140856dc6) */
    int32_t  d3c_lo;            /* +0x3c: low dword of double lane (host movsd @0x140856dca) */
    int32_t  d3c_hi;            /* +0x40: high dword of double lane */
    int32_t  v44;               /* +0x44: dword (host @0x140856dcf; ctor 0xffffff00 @0x140221d8c) */
};                              /* sizeof 0x48; alloc 0x48 (host case @0x140856da0 ecx=0x48 + call 0x14095ca68 @0x140856da5, ctor 0x140221d50; slot0 0x140221d90 codec NOT walked this session -- extent +0x48 == alloc, tails NOT claimed). */
/* session317: C2S 0x36 respawn_player (payloadless; distinct from
   0x35 six-lane+itemsub use_vehicle_inventory s316 and from bare
   sender writes s315/s314 -- this case reads NO ev lanes; sender
   identity is envelope [r13+0x10] u16, target identity is the
   0x1405f2dd0 lookup result). Host case @0x140859442 (JT idx53):
   rcx=lea [r15+0x120c0], r8d=envelope u16, rdx=rdi, call
   0x1405f2dd0 @0x140859451; null -> 0x1408595a6 (respawn+dead
   legs skipped); slot loop esi 0..10: 0x14026b870 accessor
   (0x1c stride, pw_f_inventory_slot_1c s133 stands) -> 24B copy
   [rbx]/[rbx+0x10]/[rbx+0x18] -> [rbp+0xf20/f30/f38] -> call
   0x14078ab50 @0x1408594ef (stack20=[r14+0x98] key, stack28=esi
   slot, stack30=copy, stack38=lea [r14+0x10], stack40=vec0);
   esi==10 -> pair leg (0x1408afea0/90 build rings, 0x14089d1c0
   test, per-peer 0x14022fe80 S2C 0x26 @0x14085957e); -> tail
   0x14078a0d0 @0x1408595c0 (s2c 0x63 inline mint, head walked) +
   0x1405d42c0 @0x1408595cf (dead-marker head walked). NO
   0x140296910 gate, NO 0x1401e7ce0/0x1401e7d70, NO ev reads
   (own grep %rsi=0 for lanes in case), NO envelope COMPARE
   (envelope u16 is lookup key only). Helper 0x14078ab50 TRUE
   .pdata 0x14078ab50-0x14078b4d0 (F s126/I s140 identity stands
   elsewhere; 0x36 leg characterized here only -- binary-search
   key leg @0x14078abf1, LEG A/B/C arms, inline S2C 0x68 mint
   vt 0x140b6adb0 alloc 0x40 stamp 0x68, per-peer 0x140230020
   S2C 0x28 + 0x14022fe80 S2C 0x26; tail 0x14078b4d0 is a
   SEPARATE entry, not walked as part of 0x14078ab50).
   Namespace: pw_f_c2s_respawn_player (already minted s131 at
   TYPES-F.h:2787 -- this block is a CORRECTION/ADDENDUM pointer
   only, NO new struct). The typedef below is a CHECK-ONLY mirror
   of the s131 shape for syntax verification; delete before any
   real header merge if the name would collide. */
typedef struct pw_f_c2s_respawn_player_s317_note {
    void* vtable;               /* +0x00 vt 0x140b786a8 (COL 0x140bf1cc8 TD 0x140cd77a0 .?AUc_client_to_server_request_respawn_player@@ pefile this session; slot0 0x14008fce0 bare ret -- SHARED empty codec, NOT a per-class body) */
    uint64_t subtype;           /* +0x08: 0x36 (54) */
};                              /* sizeof 0x10 == alloc 0x10 (factory @0x140235d54 ecx=0x10 + call 0x14095ca68 @0x140235d59, stamp 0x36 @0x140235d68, vt @0x140235d70-77, inline vcall *(%r8) @0x140235d83, jmp append-tail 0x140234fce @0x140235d86, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 0B (codec re-walked this session); NO payload lanes -- do NOT cite ev fields for 0x36. Cross-ref: pw_f_c2s_respawn_player (s131 :2787) + pw_f_inventory_slot_1c (s133 :2863) + pw_f_s2c_respawn_character (s132 :2844) stand -- no duplicate struct minted. */
/* session318: C2S 0x37 notify_dead (payloadless; distinct from
   0x36 respawn_player s317s 10-slot loop -- 0x37 is a single
   lookup + single broadcast helper, NO loop in the case).
   Host case @0x1408595d9 (JT idx54): rbx=[r15+0xce190],
   rcx=lea [r15+0x120c0], r8d=(u16)[r13+0x10] envelope,
   rdx=rdi, call 0x1405f2d80 @0x1408595ef (host-ring lookup
   {items@+0x1c0,cap@+0x1c8,head@+0x1cc,count@+0x1d0} div-scan
   for [elem+0x80]==r8w -> [elem+0x98], miss 0; NO .pdata gap
   entry; F:164 stands); r9=rax, r8=r14 (dispatcher arg rdx,
   NOT the envelope), rdx=rdi, rcx=lea [rbx+0x38], call
   0x14078a4e0 @0x140859601 (TRUE .pdata 0x14078a4e0-
   0x14078a4f1 head frag; FULL body 0x14078a4e0-0x14078a5cc
   walked this session; E8=2 sole @0x140859601+@0x1407675fc;
   E/I s2c_kill_character_broadcast identity stands elsewhere,
   this session characterizes the 0x37 leg ONLY);
   jmp loop-tail 0x14085d772 @0x140859606. NO 0x140296910
   gate, NO 0x1401e7ce0/0x1401e7d70, NO ev reads (case never
   touches %rsi/rax ev lanes -- verified on the narrowed
   0x1408595d9-0x140859606 window this session), NO envelope
   COMPARE (envelope u16 is lookup key only), NO [peer+0xa0]
   test in case/helper/maker. Helper legs: null r9 -> ret;
   [r9+0x128]!=0 or [rdx+0x1a0]==0 -> skip the 0x1405d45e0
   self-check leg but STILL run the per-peer kill broadcast;
   else scan [rdx+0x190] ring for [elem+0x80]==(u16)[r9+0x42c]
   -> call 0x1405d45e0(rcx=[[rcx]+0x188], rdx=elem ptr)
   @0x14078a571 (TRUE .pdata 0x1405d45e0-0x1405d46da; E8=1+
   E9=1 census; full body walked: per-script ring walk +
   onPlayerDie dispatch via 0x1405bc150 @0x1405d46ad, string
   @0x140b9f8d8 "onPlayerDie" pefile this session; G:1095 +
   E/I dispatch_on_player_die identity stands, ranges only
   here); then per-peer loop over [rdi+0x1c0] ring @0x14078a57b
   calling S2C 0x64 maker 0x14022e9c0 @0x14078a5b1
   (TRUE .pdata 0x14022e9c0-0x14022ea51; E8=2 sole
   @0x14078a5b1+@0x1405a1f1c; alloc 0x18 stamp 0x64 vt
   0x140b582f0; A:993/E:750/I:387 kill_character maker identity
   stands). S2C 0x64 codec 0x14021de90 (single-i32, wire 4B,
   end +0x14 <= alloc 0x18; A:993 stands; body re-walked this
   session head only for the extent citation).
   Namespace: pw_f_c2s_notify_dead (already minted s131 at
   TYPES-F.h:2791 -- this block is an ADDENDUM pointer only,
   NO new struct; the typedef below is a CHECK-ONLY mirror of
   the s131 shape for syntax verification; delete before any
   real header merge if the name would collide). */
typedef struct pw_f_c2s_notify_dead_s318_note {
    void* vtable;               /* +0x00 vt 0x140b07e40 (COL 0x140bc4038 TD 0x140cd0bb8 .?AUc_client_to_server_request_notify_dead@@ pefile this session; slot0 0x14008fce0 bare ret -- SHARED empty codec, NOT a per-class body) */
    uint64_t subtype;           /* +0x08: 0x37 (55) */
};                              /* sizeof 0x10 == alloc 0x10 (factory @0x140235d8b ecx=0x10 + call 0x14095ca68 @0x140235d90, stamp 0x37 @0x140235d9f, vt 0x140b07e40 @0x140235da7-ae, inline vcall *(%r8) @0x140235dba, jmp append-tail 0x140234fce @0x140235dbd, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 0B (codec re-walked this session session318_ser_empty.txt); NO payload lanes -- do NOT cite ev fields for 0x37. Cross-ref: pw_f_c2s_notify_dead (s131 :2791) + pw_f_c2s_respawn_player (s131 :2787) stand -- no duplicate struct minted. */
/* session319: C2S 0x38 recover_character (payload-carrying,
   lookup-free stack-arg broadcast -- distinct from 0x37 s318
   payloadless lookup and from 0x36 s317 slot loop).
   Host case @0x14085960b (JT idx55, base 0x14085e75c pefile
   this session): r9=lea [r15+0xce600], rcx=[r15+0xce190]+0x38,
   movzbl [rax+0x18] -> stack30 (holder/ev byte),
   movss [rsi+0x14] -> stack28 (ev float amount),
   mov [rsi+0x10] -> stack20 (ev dword character_id),
   r8=rdi, rdx=r14, call 0x14078a5d0 @0x14085963d
   (TRUE .pdata 0x14078a5d0-0x14078a66d pefile this session;
   E8=1 SOLE census this session; FULL body walked
   session319_fn78a5d0.txt: esi=[r8+0x1d0] count,
   ebp=movzbl [rsp+0x70] flag, r14d=[rsp+0x60] id,
   xmm6=[rsp+0x68] amount; loop idx=(head+ebx)%cap
   divl [rdi+0x1c8], rcx=[items+rdx*8], edx=r14d,
   r9d=movzbl bpl, xmm2=xmm6, rcx=[rcx+0x108]+0x18,
   call 0x14022ea60 @0x14078a644; rcx/rdx caller args
   incl r9/rcx holder lea are NEVER dereffed in the
   helper body -- own read; SYMBOLS-E:764/I:464
   s2c_recover_character_broadcast identity stands).
   Maker 0x14022ea60 (TRUE .pdata 0x14022ea60-0x14022eb15
   pefile this session; E8=4 census incl @0x14078a644 +
   @0x1405a20f2 + @0x140764f94 + @0x140765f85; FULL body
   walked session319_maker22ea60.txt: alloc 0x20 stamp
   0x65 vt 0x140b77d20 (COL 0x140bc6bf0 TD 0x140cca0e0
   .?AUc_server_to_client_event_recover_character@@
   pefile this session, slot0 0x140221180 SHARED);
   edx->[obj+0x10] @0x14022eab3, xmm2->[obj+0x14]
   @0x14022eab7, r9b->[obj+0x18] @0x14022eabd; dead
   zero-stores @0x14022eaaab-af overwritten immediately;
   ring-push grow 0x1408e2260 @0x14022ead9 div
   @0x14022eaf3; SYMBOLS-E:741/I:342 identity stands).
   Codec 0x140221180 FULL body re-walked this session
   (session319_ser221180.txt; NO .pdata owner, gap
   entry prev-ends-0x14022117e/next-begins-0x140221d90
   pefile this session; E8=0/E9=0/qword=6 census):
   stream-mode r/w {i32@+0x10, i32@+0x14, bool@+0x18
   sete-normalize}; wire 9B past header, end +0x19
   <= alloc 0x20 (factory @0x140235dc2 rcx=r8 form,
   r8d=0x20 set at batch head @0x140234edb this
   session, stamp 0x38, vt 0x140b64af0 (COL
   0x140be2520 TD 0x140ccc700
   .?AUc_client_to_server_request_recover_character@@
   pefile this session, slot0 0x140221180), qword
   seed [obj+0x10]=r14, byte seed [obj+0x18]=0, slot0
   vcall @0x140235df7, jmp 0x140234fce; owner .pdata
   0x140234dd0-0x140236ec8 pefile).
   NO 0x140296910 gate, NO 0x1401e7ce0/0x1401e7d70,
   NO [peer+0xa0] test, NO envelope read, NO lookup,
   NO local apply in case+helper+maker (own grep=0
   each). Namespace: pw_f_c2s_recover_character
   (already minted s131 at TYPES-F.h:2795 and
   pw_f_c2s_recover_character_wire s132 at :2827 --
   this block is an ADDENDUM pointer only, NO new
   struct; the typedef below is a CHECK-ONLY mirror
   of the s131 shape for syntax verification;
   delete before any real header merge if the name
   would collide). */
typedef struct pw_f_c2s_recover_character_s319_note {
    void* vtable;               /* +0x00 vt 0x140b64af0 (COL 0x140be2520 TD 0x140ccc700 .?AUc_client_to_server_request_recover_character@@ pefile this session; slot0 0x140221180 SHARED {i32,i32,bool} -- NOT a per-class body) */
    uint64_t subtype;           /* +0x08: 0x38 (56) */
    int32_t character_id;       /* +0x10 client dword -> helper stack20 @0x140859630 -> S2C +0x10 */
    float amount;               /* +0x14 client float bits -> helper stack28 @0x140859625 -> S2C +0x14 (NO finite test in case/helper/maker) */
    uint8_t flag;               /* +0x18 holder/ev byte lane [rax+0x18] -> helper stack30 @0x14085961d -> S2C +0x18 (sete-normalized on serialize) */
};                              /* sizeof 0x20 == alloc 0x20 (factory @0x140235dc2 rcx=r8, r8d=0x20 @0x140234edb, stamp 0x38, vt @0x140235ddc-e3, seeds [obj+0x10]=r14 @0x140235de6 qword + [obj+0x18]=0 @0x140235dea byte, slot0 vcall @0x140235df7, jmp append 0x140234fce @0x140235dfa, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 9B (codec re-walked this session). Cross-ref: pw_f_c2s_recover_character (s131 :2795) + pw_f_c2s_recover_character_wire (s132 :2827) stand -- no duplicate struct minted. */
/* session320: C2S 0x39 sync_character_health (payload-carrying,
   lookup-free REGISTER+stack broadcast -- distinct from 0x38 s319
   pure-stack 3-lane shape, from 0x37 s318 payloadless lookup, and
   from 0x36 s317 slot loop).
   Host case @0x140859647 (JT idx56, base 0x14085e75c pefile
   this session): rcx=[r15+0xce190]+0x38 (holder -- spill-saved
   @0x14078a67f in helper, NEVER dereffed there),
   [rax+0x24] movss -> stack38, [rax+0x20] movss -> stack30,
   [rax+0x1c] mov -> stack28, [rsi+0x18] movss -> stack20,
   movzbl [rsi+0x14] -> r9d, [rsi+0x10] -> r8d, rdx=rdi,
   call 0x14078a670 @0x140859686
   (TRUE .pdata 0x14078a670-0x14078a7cd pefile this session;
   E8=3 census @0x140765bbb+@0x140767081+@0x140859686(this);
   FULL body walked session320_fn78a670.txt: r15d=movzbl r9b,
   r12d=r8d, r14=rdx, ebp=[rdx+0x1d0] count, xmm6=[rsp+0xb8]
   (caller stack38 ev+0x24), xmm7=[rsp+0xb0] (caller stack30
   ev+0x20), r13d=[rsp+0xa8] (caller stack28 ev+0x1c),
   xmm8=[rsp+0xa0] (caller stack20 ev+0x18); loop
   idx=(head+esi)%cap divl [r14+0x1c8], rcx=[items+rdx*8],
   rbx=[rcx+0x108] per-peer queue, alloc 0x28 + stamp 0x67
   @0x14078a714, vt 0x140b930c0 (COL 0x140bc3408 TD
   0x140cddec0 .?AUc_server_to_client_event_sync_character_health@@
   pefile this session, slot0 0x140222140 SHARED), zero-fill
   @+0x10/+0x14/+0x18/+0x20 then r12d->[obj+0x10],
   r15b->[obj+0x14], xmm8->[obj+0x18], r13d->[obj+0x1c],
   xmm7->[obj+0x20], xmm6->[obj+0x24]; ring-push grow
   0x1408e2260 @0x14078a774 div @0x14078a78e; INLINE builder,
   NO maker fn; SYMBOLS-E:742/I:343
   s2c_sync_character_health_broadcast identity stands).
   Codec 0x140222140 FULL body re-walked this session
   (session320_ser222140.txt; NO .pdata owner, gap entry
   prev-entry 0x140221d90-0x140221f09/next-begin 0x1402241b0
   pefile this session; E8=0/E9=0/qword=2 census):
   stream-mode r/w {i32@+0x10, bool@+0x14 sete-normalize,
   i32@+0x18, i32@+0x1c, i32@+0x20, i32@+0x24}; wire 21B past
   header (4+1+4+4+4+4), end +0x28 == alloc 0x28 exact-fit
   (factory @0x140235dff ecx=0x28 + call 0x14095ca68,
   stamp 0x39 @0x140235e13, vt 0x140b73ba8 (COL 0x140be9598
   TD 0x140cdeb40
   .?AUc_client_to_server_request_sync_character_health@@
   pefile this session, slot0 0x140222140), dword seed
   [obj+0x10]=r14d, byte seed [obj+0x14]=0, qword seeds r14
   @+0x18/+0x20, jmp 0x140234fc3 (fc3 leg) + slot0 vcall
   @0x140234fcc; owner .pdata 0x140234dd0-0x140236ec8
   pefile).
   NO 0x140296910 gate, NO 0x1401e7ce0/0x1401e7d70,
   NO [peer+0xa0] test, NO envelope read, NO lookup,
   NO local apply in case+helper+factory+serializer
   (own grep=0 each). NO finite test on the three float
   lanes in case/helper (codec is bit-transparent dwords).
   Namespace: pw_f_c2s_sync_character_health (already
   minted s131 at TYPES-F.h:2802 and
   pw_f_c2s_sync_character_health_wire s132 at :2834 --
   this block is an ADDENDUM pointer only, NO new struct;
   the typedef below is a CHECK-ONLY mirror of the s131
   shape for syntax verification; delete before any real
   header merge if the name would collide). */
typedef struct pw_f_c2s_sync_character_health_s320_note {
    void* vtable;               /* +0x00 vt 0x140b73ba8 (COL 0x140be9598 TD 0x140cdeb40 .?AUc_client_to_server_request_sync_character_health@@ pefile this session; slot0 0x140222140 SHARED {i32,bool,i32x4} -- NOT a per-class body) */
    uint64_t subtype;           /* +0x08: 0x39 (57) */
    int32_t character_id;       /* +0x10 client dword -> helper r8d @0x14085967f -> S2C +0x10 */
    uint8_t flag;               /* +0x14 client byte (sete-normalized on serialize) -> helper r9d @0x14085967a -> S2C +0x14 */
    float f18;                  /* +0x18 client float bits -> stack20 @0x14085966f -> helper xmm8 -> S2C +0x18 (NO finite test) */
    int32_t item;               /* +0x1c client dword -> stack28 @0x140859668 -> helper r13d -> S2C +0x1c */
    float f20;                  /* +0x20 client float bits -> stack30 @0x14085965d -> helper xmm7 -> S2C +0x20 (NO finite test) */
    float f24;                  /* +0x24 client float bits -> stack38 @0x140859652 -> helper xmm6 -> S2C +0x24 (NO finite test) */
};                              /* sizeof 0x28 == alloc 0x28 (factory @0x140235dff ecx=0x28, stamp 0x39 @0x140235e13, vt @0x140235e1b-22, seeds dword r14d @+0x10 @0x140235e25 + byte 0 @+0x14 @0x140235e29 + qwords r14 @+0x18 @0x140235e2d / @+0x20 @0x140235e31, jmp fc3 @0x140235e35 + slot0 vcall @0x140234fcc, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 21B (codec re-walked this session). Cross-ref: pw_f_c2s_sync_character_health (s131 :2802) + pw_f_c2s_sync_character_health_wire (s132 :2834) stand -- no duplicate struct minted. */
/* session321: C2S 0x3a spawn_rogue_wave (GATED host case @0x140859690,
   JT idx57 base 0x14085e75c pefile this session; FULL body
   @0x140859690-0x140859852 byte-identical to s122_case3a own diff
   this session -- gate singleton[+0x32]/sender[+0xa2] via
   0x140296910 @0x140859690-6a4, range gate 0x1402bca30
   (rcx=[r15+0x18960], xmm1=[rsi+0x28]) @0x1408596b6 drop
   0x14085d76e, local commit [r15+0xcc524]=0 /
   [r15+0xcc528]=[rsi+0x28] dword / stamp 0x4650 @cc530 /
   seq [r15+0x98214] @cc538 / kind 0 @cc53c, apply
   0x1405d5150 @0x14085976c (TRUE .pdata
   0x1405d5150-0x1405d5330 pefile this session; head only),
   pair-walk broadcast via maker 0x14022f0b0 @0x140859823
   (TRUE .pdata 0x14022f0b0-0x14022f19b pefile this session;
   E8=6 census; FULL body session321_maker22f0b0_clean.txt
   alloc 0x30 stamp 0x6e @0x14022f0e1 vt 0x140bb2bf8).
   Codec 0x140223f90 FULL body re-walked this session
   (session321_ser223f90.txt; NO .pdata owner, gap entry
   prev-entry 0x140221d90-0x140221f09/next-begin
   0x1402241b0 pefile this session; E8=0/E9=0/qword=4 census
   incl @vt 0x140b6aaa8 spawn_rogue_wave C2S (COL
   0x140be7818 TD 0x140ce5580
   .?AUc_client_to_server_request_spawn_rogue_wave@@
   pefile this session, slot0 this body) + spawn_meteor
   vt 0x140afa070 + S2C spawn_chaff vt 0x140b5b310 +
   spawn_whirlpool vt 0x140b97dd8 -- SHARED 4-home body;
   SYMBOLS-F:437 spawn_whirlpool line + CONFLICTS.md:522
   stand without settlement): {vec3 bulk @+0x10..+0x28
   single 0x18 guard, i32 @+0x28}; wire 28B past header,
   end +0x2c <= alloc 0x30 (factory @0x140235e3a
   ecx=0x30 + call 0x14095ca68, stamp 0x3a @0x140235e4e,
   vt 0x140b6aaa8, qword seeds r14 @+0x10/+0x18/+0x20,
   dword seed r14d @+0x28, jmp fc3 0x140234fc3 + slot0
   vcall @0x140234fcc, owner .pdata
   0x140234dd0-0x140236ec8 pefile).
   S2C 0x6e spawn_rogue_wave (vt 0x140bb2bf8 COL
   0x140bc7978 TD 0x140cddec0
   .?AUc_server_to_client_event_spawn_rogue_wave@@
   slot0 0x140222c40 DIFFERENT qword+6xdword codec,
   SYMBOLS-A pins it) -- do NOT merge.
   Gate present (contrast s320 0x39 ungated): NO
   0x1401e7ce0/0x1401e7d70, NO envelope read, sender
   peer read pre-clobber then zeroed. Block below is a
   CHECK-ONLY mirror of the s122 weather_state shape
   narrowed to 0x3a; delete before real header merge
   if the name would collide. */
typedef struct pw_f_c2s_spawn_rogue_wave_s321_note {
    void* vtable;               /* +0x00 vt 0x140b6aaa8 (COL 0x140be7818 TD 0x140ce5580 .?AUc_client_to_server_request_spawn_rogue_wave@@ pefile this session; slot0 0x140223f90 SHARED 4-home codec) */
    uint64_t subtype;           /* +0x08: 0x3a (58) */
    double pos10[3];            /* +0x10 vec3 bulk lane (0x18B single-guard codec lane; host passes [rsi+0x10] by-pointer to helpers -- bodies NOT walked) */
    int32_t magnitude28;        /* +0x28 i32 lane (host reads as float gate [rsi+0x28] + dword store [r15+0xcc528] + float apply -- bits verbatim) */
};                              /* sizeof 0x30 (natural alignment pads magnitude28 tail to 0x30; compiler check ret=48 this session -- alloc 0x30, wire end +0x2c, 4B tail slack +0x2c..+0x30 inside alloc). Cross-ref: pw_f_c2s_request_weather_state (s122 :2374) stands -- no duplicate struct minted. */
/* session322: C2S 0x3b cancel_rogue_wave (GATED host case @0x140859857,
   JT idx58 base 0x14085e75c pefile this session; FULL body
   @0x140859857-0x14085997f byte-identical to s122_case3b own diff
   this session (50-insn normalised compare) -- gate singleton[+0x32]/
   sender[+0xa2] via 0x140296910 @0x140859857-6b, committed-block
   live test movss [r15+0xcc524] comiss 0.0f (0x140bb3cb8 bits 0x0
   pefile this session) jbe drop @0x140859871-81, phase test
   [r15+0xcc534]==2 je drop @0x140859887-8f, commit [r15+0xcc530]=0
   (dword) @0x140859895-a5 + [r15+0xcc534]=2 @0x14085989e, pair-walk
   broadcast via maker 0x14022f0b0 @0x140859953 (TRUE .pdata
   0x14022f0b0-0x14022f19b pefile; FULL body s321). Case reads ZERO
   ev lanes (own grep %rsi=0/%r13=0; r12 read only @0x140859862).
   Codec = shared bare-ret stub 0x14008fce0 (NO .pdata owner,
   gap prev-entry 0x14008fc90-0x14008fcd8/next-begin
   0x14008fd00 pefile this session; bytes c20000 ret 0;
   E8=71/E9=11/qword=6386 census this session): ZERO wire bytes
   past header. Factory @0x140235e75 (ecx=0x10 + call 0x14095ca68,
   stamp 0x3b @0x140235e89, vt 0x140afab88 COL 0x140bcae78 TD
   0x140cd40e0 .?AUc_client_to_server_request_cancel_rogue_wave@@
   pefile this session, slot0 0x14008fce0, NO payload seeds,
   inline slot0 vcall @0x140235ea4 + jmp fce-append 0x140234fce,
   owner .pdata 0x140234dd0-0x140236ec8 pefile). Legit C2S
   producers @0x1405a72d0/@0x1407b54e6 (alloc 0x10 stamp 0x3b vt
   0x140afab88 no-payload + enqueue 0x140236ed0 heads walked this
   session). Stamp 0x3b rax-census = 5 hits this session incl 2
   sibling-vt remove_map_object hits (vt 0x140afab08 COL
   0x140bca610 TD 0x140ce08c0 pefile this session) -- do NOT cite
   as 0x3b cancel_rogue_wave. Gate present (contrast s320 0x39
   ungated, s321 0x3a ev-magnitude-gated): NO 0x1401e7ce0/
   0x1401e7d70, NO envelope read, NO ev read at all. Block below
   is a CHECK-ONLY header-only mirror; delete before real header
   merge if the name would collide. Cross-ref:
   pw_f_c2s_request_weather_state (s122 :2374) stands -- no
   duplicate struct minted for the 0x10 alloc. */
typedef struct pw_f_c2s_cancel_rogue_wave_s322_note {
    void* vtable;               /* +0x00 vt 0x140afab88 (COL 0x140bcae78 TD 0x140cd40e0 .?AUc_client_to_server_request_cancel_rogue_wave@@ pefile this session; slot0 0x14008fce0 shared bare-ret stub) */
    uint64_t subtype;           /* +0x08: 0x3b (59) -- LAST field; alloc 0x10 exact-fit */
};                              /* sizeof 0x10 == alloc 0x10 (factory @0x140235e75 ecx=0x10 + call 0x14095ca68, stamp 0x3b @0x140235e89, vt @0x140235e91-98, NO payload seeds, inline slot0 vcall @0x140235ea4, jmp fce 0x140234fce @0x140235ea7, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 0B (bare-ret codec). */
/* session323: C2S 0x3c spawn_whirlpool kind-1 twin (GATED host case
   @0x140859984, JT idx59 base 0x14085e75c pefile this session; FULL
   body @0x140859984-0x140859b42 byte-identical to s122_case3c own
   normalised compare this session (81-insn compare) -- gate
   singleton[+0x32]/sender[+0xa2] via 0x140296910 @0x140859984-98,
   range gate 0x1402bca30 on ev+0x28 @0x1408599aa, commit kind=1
   movl $1,[r15+0xcc53c] @0x140859a22 (contrast 0x3a kind 0 via
   r12d(0) @0x14085972e) + stamp 0x4650 @0x140859a09 + seq
   [r15+0x98214]->[r15+0xcc538] @0x140859a14-1b, apply
   0x1405d5330 @0x140859a64 (TRUE .pdata 0x1405d5330-0x1405d5510
   pefile; E8=2 census; head walked, FULL body NOT walked),
   pair-walk broadcast via maker 0x14022f0b0 @0x140859b13 (TRUE
   .pdata 0x14022f0b0-0x14022f19b pefile; E8=6 census; FULL body
   s321). Codec = SHARED 4-home body 0x140223f90 (NO .pdata owner,
   gap prev-entry 0x140221d90-0x140221f09/next-begin
   0x1402241b0 pefile this session; E8=0/E9=0/qword=4 census this
   session incl vt 0x140b97dd8 COL 0x140be45d8 TD
   0x140cdc1f0 .?AUc_client_to_server_request_spawn_whirlpool@@
   pefile this session): vec3 0x18B + i32, wire 28B past header.
   Factory @0x140235eac (ecx=0x30 + call 0x14095ca68, stamp 0x3c
   @0x140235ec0, vt 0x140b97dd8 @0x140235ec8-cf, qword seeds r14
   @+0x10/+0x18/+0x20 + dword seed r14d @+0x28 @0x140235ed2-ee,
   jmp fc3 0x140234fc3 @0x140235ee2, owner .pdata
   0x140234dd0-0x140236ec8 pefile). Legit + collision census this
   session: movq $0x3c,0x8(rax) = 4 hits (0x140235ec0 factory
   walked / 0x140792afe legit producer head walked: alloc 0x30
   @0x140792aef stamp/vt @0x140792afe-b0d seeds jmp 0x1407928ed
   shared 0x3a/0x3c fill / 0x1405ac177 + 0x1408f8ecf
   add_map_line collision heads walked: alloc 0x50 vt
   0x140b8dbe0 COL 0x140be46e0 TD 0x140ce33d8
   .?AUc_server_to_client_event_add_map_line@@ slot0 0x140224710
   qword=1 pefile this session -- do NOT cite as 0x3c); rcx-form
   = 0 hits. Gate present (contrast s320 0x39 ungated): NO
   0x1401e7ce0/0x1401e7d70, NO envelope read, sender peer read
   pre-clobber then zeroed @0x1408599c7. Block below is a
   CHECK-ONLY mirror; delete before real header merge if the
   name would collide. Cross-ref:
   pw_f_c2s_request_weather_state (s122 :2374) + s321 note stand
   -- no duplicate struct minted. */
typedef struct pw_f_c2s_spawn_whirlpool_s323_note {
    void* vtable;               /* +0x00 vt 0x140b97dd8 (COL 0x140be45d8 TD 0x140cdc1f0 .?AUc_client_to_server_request_spawn_whirlpool@@ pefile this session; slot0 0x140223f90 SHARED 4-home codec) */
    uint64_t subtype;           /* +0x08: 0x3c (60) */
    double pos10[3];            /* +0x10 vec3 bulk lane (0x18B single-guard codec lane; host passes [rsi+0x10] by-pointer to helpers -- bodies NOT walked) */
    int32_t magnitude28;        /* +0x28 i32 lane (host reads as float gate [rsi+0x28] + dword store [r15+0xcc528] + float apply -- bits verbatim) */
};                              /* sizeof 0x30 (natural alignment pads magnitude28 tail to 0x30; alloc 0x30, wire end +0x2c, 4B tail slack +0x2c..+0x30 inside alloc). */
/* session324: C2S 0x3d spawn_tornado (GATED host case @0x140859b47,
   JT idx60 base 0x14085e75c pefile this session; FULL body
   @0x140859b47-0x140859c26 byte-identical to s122_case3d own
   normalised compare this session (42-insn compare) -- gate
   singleton[+0x32]/sender[+0xa2] via 0x140296910 @0x140859b47-5b,
   vec helpers 0x1401786e0/0x140178880/0x140175e60 on ev+0x10
   @0x140859b61-80, apply 0x1405d56f0(rcx=[r15+0x12248],
   rdx=[rbp+0x1350]) @0x140859b93 (TRUE .pdata
   0x1405d56f0-0x1405d5899 pefile; E8=2 census; FULL body walked
   this session session324_apply5d56f0.txt: ring-walk + "onTornado"
   string @0x140b9fe80 pefile this session), pair-walk broadcast
   via maker 0x14022f1a0 @0x140859bfe (TRUE .pdata
   0x14022f1a0-0x14022f24f pefile; E8=2 census; FULL body walked
   this session session324_maker22f1a0.txt: alloc 0x28 stamp 0x6f
   vt 0x140b4aa00, copies [rdx]/[rdx+8]/[rdx+0x10] qwords ->
   [+0x10]/[+0x18]/[+0x20]). Codec = SHARED 5-home body
   0x140222db0 (NO .pdata owner, gap prev-entry
   0x140221d90-0x140221f09/next-begin 0x1402241b0 pefile this
   session; E8=0/E9=0/qword=5 census this session incl vt
   0x140bb0930 COL 0x140bdf3e8 TD 0x140ce0750
   .?AUc_client_to_server_request_spawn_tornado@@ pefile this
   session): single 24B vec3 block, wire 24B past header.
   Factory @0x140235ee7 (ecx=0x28 + call 0x14095ca68, stamp 0x3d
   @0x140235efb, vt 0x140bb0930 @0x140235f03-0a, qword seeds r14
   @+0x10/+0x18/+0x20 @0x140235f0d-15, inline slot0 vcall
   @0x140235f22 + jmp fce-append 0x140234fce @0x140235f25, owner
   .pdata 0x140234dd0-0x140236ec8 pefile). Stamp census this
   session: movq $0x3d,0x8(rax) = 4 hits (0x140235efb factory
   walked / 0x140792c59 legit producer head walked: alloc 0x28
   @0x140792c4a stamp/vt @0x140792c59-68 seeds movups/movsd fill
   enqueue 0x140236ed0 @0x140792c93 / 0x14022fd06 + 0x1408f8fef
   remove_map_line collision heads walked: alloc 0x18 vt
   0x140ba4fc0 COL 0x140bd8c18 TD 0x140cd0450
   .?AUc_server_to_client_event_remove_map_line@@ slot0
   0x14021de90 qword pefile this session -- do NOT cite as 0x3d);
   rcx-form = 0 hits. Gate present (contrast s320 0x39 ungated):
   NO 0x1401e7ce0/0x1401e7d70, NO 0x1402bca30 range gate, NO
   [r15+0xcc51c..] weather-block commit, NO envelope read
   (%r13 grep=0), sender peer r12 read only at gate head
   @0x140859b52 and NEVER clobbered (contrast 0x3a/0x3c xor
   clobber). Ev lanes read: ONLY by-pointer [rsi+0x10] x2
   (vec helper @0x140859b7c + maker rdx @0x140859bfa -- own grep
   %rsi=2 hits). Block below is a CHECK-ONLY mirror; delete
   before real header merge if the name would collide.
   Cross-ref: pw_f_c2s_request_weather_state (s122 :2374) stands
   -- its pos10/magnitude28 gloss is CORRECT in shape for 0x3d
   pos10-only (alloc 0x28, vec3 @+0x10, NO +0x28 lane -- codec
   ends +0x28 == alloc exact-fit, own read); s322 pos10-for-0x3b
   correction stands untouched. No duplicate struct minted. */
typedef struct pw_f_c2s_spawn_tornado_s324_note {
    void* vtable;               /* +0x00 vt 0x140bb0930 (COL 0x140bdf3e8 TD 0x140ce0750 .?AUc_client_to_server_request_spawn_tornado@@ pefile this session; slot0 0x140222db0 SHARED 5-home codec) */
    uint64_t subtype;           /* +0x08: 0x3d (61) */
    double pos10[3];            /* +0x10 vec3 single-guard codec lane (0x18B; host passes [rsi+0x10] by-pointer to vec helper + maker -- bodies of vec helpers NOT walked) */
};                              /* sizeof 0x28 == alloc 0x28 exact-fit (factory @0x140235ee7 ecx=0x28 + call 0x14095ca68, stamp 0x3d @0x140235efb, vt @0x140235f03-0a, qword seeds r14 @+0x10/+0x18/+0x20 @0x140235f0d-15, inline slot0 vcall @0x140235f22, jmp fce 0x140234fce @0x140235f25, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 24B (codec end +0x28 == alloc, ZERO tail slack -- own read). */
/* session325: C2S 0x3e despawn_tornado (GATED host case @0x140859c2b,
   JT idx61 base 0x14085e75c pefile this session; FULL body
   @0x140859c2b-0x140859cd2 byte-identical to s122_case3e own
   31-insn normalised compare this session (HOST3E_BYTE_IDENTICAL_TO_S122)
   -- gate singleton[+0x32]/sender[+0xa2] via 0x140296910
   @0x140859c2b-3f, pair-walk broadcast ONLY (scratch
   [rbp+0x430]/[rbp+0xd40]) via maker 0x14022f250 @0x140859caa
   (TRUE .pdata 0x14022f250-0x14022f2cd pefile; E8=1 census @this;
   FULL body walked this session session325_maker22f250.txt: alloc 0x10 stamp 0x70 vt 0x140afd8e0,
   NO payload fills). Case reads ZERO ev lanes (own grep %rsi=0/%r13=0;
   r12 read only @0x140859c36, never clobbered). Codec = shared
   bare-ret stub 0x14008fce0 (NO .pdata owner, gap prev-entry
   0x14008fc90-0x14008fcd8/next-begin 0x14008fd00 pefile this session;
   bytes c20000 ret 0; E8=71/E9=11/qword=6386 census this session):
   ZERO wire bytes past header. Factory @0x140235f2a (ecx=0x10 +
   call 0x14095ca68, stamp 0x3e @0x140235f3e, vt 0x140b0dba0
   COL 0x140be5208 TD 0x140cdbd40
   .?AUc_client_to_server_request_despawn_tornado@@ pefile this
   session, slot0 0x14008fce0, NO payload seeds, inline slot0 vcall
   @0x140235f59 + jmp fce-append 0x140234fce @0x140235f5c, owner
   .pdata 0x140234dd0-0x140236ec8 pefile). Legit C2S producer
   @0x1407b5550 (alloc 0x10 stamp 0x3e vt 0x140b0dba0 no-payload +
   enqueue 0x140236ed0 @0x1407b556c head walked this session,
   owner .pdata 0x1407b3100-0x1407b5df4 pefile). Stamp 0x3e
   rax-census = 4 hits this session incl 2 sibling-vt
   load_tree_states hits (vt 0x140b79a90 COL 0x140bd8008 TD
   0x140cd9f10 .?AUc_server_to_client_event_load_tree_states@@
   slot0 0x140220e70 pefile this session; allocs 0x20 @0x140229cb1/
   @0x1408542a7 heads walked) -- do NOT cite as 0x3e despawn_tornado.
   Gate present (contrast s320 0x39 ungated): NO 0x1401e7ce0/
   0x1401e7d70, NO envelope read, NO ev read at all, NO local apply,
   NO [r15+0xcc5xx] commit, NO vec helpers. Block below is a
   CHECK-ONLY header-only mirror; delete before real header merge
   if the name would collide. S2C 0x70 despawn_tornado (vt
   0x140afd8e0 COL 0x140bd1140 TD 0x140cde610 slot0 SAME stub --
   SYMBOLS-A:1029 pins it) shares ONLY the codec body + class-name
   stem; do NOT merge the two despawn_tornado classes. */
typedef struct pw_f_c2s_despawn_tornado_s325_note {
    void* vtable;               /* +0x00 vt 0x140b0dba0 (COL 0x140be5208 TD 0x140cdbd40 .?AUc_client_to_server_request_despawn_tornado@@ pefile this session; slot0 0x14008fce0 shared bare-ret stub) */
    uint64_t subtype;           /* +0x08: 0x3e (62) -- LAST field; alloc 0x10 exact-fit */
};                              /* sizeof 0x10 == alloc 0x10 (factory @0x140235f2a ecx=0x10 + call 0x14095ca68, stamp 0x3e @0x140235f3e, vt @0x140235f46-4d, NO payload seeds, inline slot0 vcall @0x140235f59, jmp fce 0x140234fce @0x140235f5c, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 0B (bare-ret codec). */
/* session326: C2S 0x3f spawn_meteor (GATED host case @0x140859cd7,
   JT idx62 base 0x14085e75c pefile this session; FULL body
   @0x140859cd7-0x14085a0d7 walked this session
   session326_host3f_clean.txt complete (45 calls own grep) --
   gate singleton[+0x32]/sender[+0xa2] via 0x140296910
   @0x140859cd7-eb, phase-A flag-1 broadcast BEFORE apply,
   apply 0x1405d5510 @0x140859ecf (TRUE .pdata
   0x1405d5510-0x1405d56f0 pefile; E8=3 census; head sighted
   only), phase-B flag-0 looped broadcast count=trunc(times)
   @0x140859eed-ef4. Case reads ev+0x10 by-pointer x3 and
   ev+0x28 float @0x140859dd0/@0x140859ec3 (own grep %rsi=5);
   envelope %r13 grep=0; sender r12 grep=1 (gate head only,
   never clobbered). NO 0x1402bca30 range gate (own grep=0,
   contrast 0x3a/0x3c), NO [r15+0xcc5xx] commit (own grep
   cc5=0). Codec = SHARED 4-home body 0x140223f90 (NO .pdata
   owner, gap prev-entry 0x140221d90-0x140221f09/next-begin
   0x1402241b0 pefile this session; E8=0/E9=0/qword=4 census
   this session incl vt 0x140afa070 COL 0x140bd7c98 TD
   0x140cdba50 .?AUc_client_to_server_request_spawn_meteor@@
   pefile this session): laneA vec3 single 0x18 guard,
   laneB i32 rem>=4 guard, wire 28B past header.
   Factory @0x140235f61 (ecx=0x30 + call 0x14095ca68, stamp
   0x3f @0x140235f75, vt 0x140afa070 @0x140235f7d-84, qword
   seeds r14 @+0x10/+0x18/+0x20 @0x140235f87-8f + dword seed
   r14d @+0x28 @0x140235f93, jmp fc3-append 0x140234fc3
   @0x140235f97 (slot0 vcall @0x140234fcc + ring-append
   @0x140234fce), owner .pdata 0x140234dd0-0x140236ec8
   pefile). Legit C2S producer @0x140792dd1 (alloc 0x30 stamp
   0x3f vt 0x140afa070 seeds+fill head walked this session
   session326_legit3f.txt). Stamp 0x3f rax-census = 4 hits
   this session incl 2 update_tree collision hits (vt
   0x140b128a0 COL 0x140be15e0 TD 0x140cca6c0
   .?AUc_server_to_client_event_update_tree@@ slot0
   0x140220e80 pefile this session; allocs 0x28 @0x140229ce4/
   @0x14022e1a0 heads sighted) -- do NOT cite as 0x3f
   spawn_meteor. Maker 0x14022f2d0 FULL body walked this
   session (alloc 0x40 stamp 0x71 vt 0x140b79ab0, TRUE .pdata
   0x14022f2d0-0x14022f3ca pefile; E8=3 census; phase-A call
   @0x140859e70 stack byte 1, phase-B call @0x14085a092 stack
   byte 0). S2C 0x71 spawn_meteor (vt 0x140b79ab0 COL
   0x140bd3548 TD 0x140cc9960 slot0 0x140222e00 DIFFERENT
   body qword=1 -- SYMBOLS-A:1031 pins it) shares ONLY the
   class-name stem; do NOT merge the two spawn_meteor
   classes. Gate present (contrast s320 0x39 ungated): NO
   0x1401e7ce0/0x1401e7d70, NO 0x1402bca30, NO envelope read,
   NO cc5 commit (own greps). Block below is a CHECK-ONLY
   header-only mirror; delete before real header merge if
   the name would collide. */
typedef struct pw_f_c2s_spawn_meteor_s326_note {
    void* vtable;               /* +0x00 vt 0x140afa070 (COL 0x140bd7c98 TD 0x140cdba50 .?AUc_client_to_server_request_spawn_meteor@@ pefile this session; slot0 0x140223f90 SHARED 4-home {vec3,i32} codec) */
    uint64_t subtype;           /* +0x08: 0x3f (63) */
    double pos10[3];            /* +0x10 vec3 (0x18B single-guard codec lane; host passes [rsi+0x10] by-pointer only -- helpers NOT walked) */
    uint32_t times28;           /* +0x28 i32/float-bits magnitude (host reads as float; phase-A xmm scale + apply arg + phase-B trunc-count source -- NO range/finite gate in case) */
};                              /* sizeof 0x2c <= alloc 0x30 (4B tail slack +0x2c..+0x30; factory @0x140235f61 ecx=0x30 + call 0x14095ca68, stamp 0x3f @0x140235f75, vt @0x140235f7d-84, qword seeds r14 @+0x10/+0x18/+0x20 @0x140235f87-8f + dword seed r14d @+0x28 @0x140235f93, jmp fc3 0x140234fc3 @0x140235f97, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 28B (codec end +0x2c <= alloc 0x30). */
/* session327: C2S 0x40 spawn_volcanic_eruption (GATED host case @0x14085a0dc,
   JT idx63 base 0x14085e75c pefile this session; FULL body
   @0x14085a0dc-0x14085a26b walked this session
   session327_host40_clean.txt complete, 20 calls own grep in case
   proper -- gate singleton[+0x32]/sender[+0xa2] via 0x140296910
   @0x14085a0dc-f0, nearest-volcano search over [r15+0xcd460]
   (count 0x14019dd90 / get 0x1408ba440 / dist 0x1401760b0,
   DBL_MAX init @0x140bb4e50 pefile this session; helper bodies
   NOT walked), winner resolve via 0x1408b9b10/0x140578f80/
   0x140575990 (bodies NOT walked), vec trio on WINNER [rdi+8]
   (contrast 0x3d raw ev), apply 0x1405d58a0 @0x14085a1d9 (TRUE
   .pdata 0x1405d58a0-0x1405d5a49 pefile; E8=2 census; head
   sighted "onVolcano" @0x140b9fe58 pefile this session, FULL
   body NOT walked), single-phase S2C 0x73 broadcast via maker
   0x14022f3d0 @0x14085a240 (TRUE .pdata 0x14022f3d0-0x14022f467
   pefile; E8=2 census; FULL body walked this session:
   alloc 0x18 stamp 0x73 vt 0x140b6e468, [rdx] first qword only
   -> [obj+0x10]). Case reads ev+0x10 by-pointer x1 as search
   target ONLY (own grep %rsi=1 in case proper); envelope %r13
   grep=0 in case proper; sender r12 grep=1 (gate head only,
   never clobbered in case proper -- the %r12d lane-store at
   @0x14085a428 is 0x48 case code @0x14085a270+, NOT 0x40).
   NO 0x1402bca30 range gate (own grep=0, contrast 0x3a/0x3c),
   NO [r15+0xcc5xx] commit (own grep cc5=0). Codec = SHARED
   5-home body 0x140222db0 (NO .pdata owner, gap prev-entry
   0x140221d90-0x140221f09/next-begin 0x1402241b0 pefile this
   session; E8=0/E9=0/qword=5 census this session incl vt
   0x140b4ad08 COL 0x140beae20 TD 0x140cdfbe0
   .?AUc_client_to_server_request_spawn_volcanic_eruption@@
   pefile this session): single 24B vec3 block, wire 24B.
   Factory @0x140235f9c (ecx=0x28 + call 0x14095ca68, stamp
   0x40 @0x140235fb0, vt 0x140b4ad08 @0x140235fb8-bf, qword
   seeds r14 @+0x10/+0x18/+0x20 @0x140235fc2-ca, inline slot0
   vcall @0x140235fd7 + jmp fce-append 0x140234fce
   @0x140235fda (contrast 0x3a/0x3c/0x3f fc3-leg), owner .pdata
   0x140234dd0-0x140236ec8 pefile). Legit C2S producer
   @0x140792e1c (alloc 0x28 stamp 0x40 vt 0x140b4ad08 seeds+
   [r15+0xa70..] fills head walked this session
   session327_legit40.txt). Stamp 0x40 rax-census = 5 hits
   this session incl 2 vt-0x140aedc60 collision hits
   (@0x140229d1e walked / @0x14055bd9f sighted) + 1 non-event
   alloc-path hit (@0x140165987 sighted) -- do NOT cite as 0x40
   spawn_volcanic_eruption. Maker 0x14022f3d0 FULL body walked
   this session. S2C 0x73 spawn_volcanic_eruption (vt
   0x140b6e468 COL 0x140bd95d8 TD 0x140cda9c0 slot0 0x140223010
   DIFFERENT body qword=1 single-qword, wire 8B end +0x18 ==
   alloc 0x18 exact-fit; slot0 head walked this session --
   SYMBOLS-A pins 0x73 lane skeleton) shares ONLY the
   class-name stem; do NOT merge the two volcano classes.
   Gate present (contrast s320 0x39 ungated): NO
   0x1401e7ce0/0x1401e7d70, NO 0x1402bca30, NO envelope read,
   NO cc5 commit (own greps in case proper). Adjacent 0x48
   @0x14085a270 sync_creative_menu_settings follows the
   0x40 exit jmp -- boundary only, NOT part of this struct.
   Block below is a CHECK-ONLY header-only mirror; delete
   before real header merge if the name would collide. */
typedef struct pw_f_c2s_spawn_volcanic_eruption_s327_note {
    void* vtable;               /* +0x00 vt 0x140b4ad08 (COL 0x140beae20 TD 0x140cdfbe0 .?AUc_client_to_server_request_spawn_volcanic_eruption@@ pefile this session; slot0 0x140222db0 SHARED 5-home single-24B-block codec) */
    uint64_t subtype;           /* +0x08: 0x40 (64) */
    double pos10[3];            /* +0x10 vec3 (0x18B single-guard codec lane; host uses [rsi+0x10] ONLY as nearest-search target -- winner entry [rdi]/[rdi+8] drives vec/apply/broadcast, NOT raw ev) */
};                              /* sizeof 0x28 == alloc 0x28 (factory @0x140235f9c ecx=0x28 + call 0x14095ca68, stamp 0x40 @0x140235fb0, vt @0x140235fb8-bf, qword seeds r14 @+0x10/+0x18/+0x20 @0x140235fc2-ca, inline slot0 vcall @0x140235fd7, jmp fce 0x140234fce @0x140235fda, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 24B (codec end +0x28 == alloc exact-fit). */
/* session328: C2S 0x41 spawn_emp (UNGATED host case @0x14085a77f,
   JT idx64 base 0x14085e75c pefile this session; FULL body
   @0x14085a77f-0x14085a81a walked this session
   session328_host41_clean.txt complete, 7 calls own grep --
   NO 0x140296910 gate (own grep=0, contrast gated 0x3a-0x40
   s321-327), NO peer-match skip, NO [peer+0xa0] banned test,
   NO 0x1402bca30 range gate, NO [r15+0xcc5xx] commit, NO
   local apply. Pair-walk on [rdi+0x1c0] scratch
   [rbp+0x490]/[rbp+0xda0]; empty-pair je drop-tail
   0x14085d772 @0x14085a7ba BEFORE any maker call; loop
   forwards ev+0x10 by-pointer + ev+0x28 r8d + ev+0x2c xmm3 +
   ev+0x30 stack20 VERBATIM via maker 0x14022f6a0
   @0x14085a7f2 (TRUE .pdata 0x14022f6a0-0x14022f789 pefile;
   E8=5 census this session; FULL body re-walked this session
   session328_maker22f6a0.txt: alloc 0x38 stamp 0x74 vt
   0x140ba7d70, [rdx] triple + r8d/xmm3/stack20 -> +0x10..+0x30).
   Case reads ev+0x10 by-pointer x1, ev+0x28 dword, ev+0x2c/
   ev+0x30 movss floats (own grep %rsi=4); envelope %r13
   grep=0 (no sender stamp -- contrast 0x42 @0x14085a81f);
   sender r12 grep=0 (no gate to read it). Codec = SHARED
   2-home body 0x140223de0 (NO .pdata owner, gap prev-entry
   0x140221d90-0x140221f09/next-begin 0x1402241b0 pefile this
   session; E8=0/E9=0/qword=2 census this session incl vt
   0x140b72e38 COL 0x140be1320 TD 0x140cd2438
   .?AUc_client_to_server_request_spawn_emp@@ pefile this
   session): 0x18-block + dword + dword + dword, wire 0x24B.
   Factory @0x14023602e (ecx=0x38 + call 0x14095ca68, stamp
   0x41 @0x140236042, vt 0x140b72e38 @0x14023604a-51, qword
   seeds r14 @+0x10/+0x18/+0x20/+0x28 @0x140236054-60 + dword
   seed @+0x30 @0x140236064, jmp fc3-append 0x140234fc3
   @0x140236068 (slot0 vcall @0x140234fcc + ring-append
   @0x140234fce), owner .pdata 0x140234dd0-0x140236ec8
   pefile). Legit C2S producer @0x14079322b (alloc 0x38 stamp
   0x41 vt 0x140b72e38 seeds+movups/movsd fills + dword consts
   0x4b0/0x42c80000/0x43480000 head walked this session). Stamp
   0x41 rax-census = 4 hits this session incl 2 load_env_state
   collision hits (@0x140229d5e/@0x140854ccc walked: alloc 0x70
   vt 0x140af7820 COL 0x140be7038 TD 0x140cd4938
   .?AUc_server_to_client_event_load_env_state@@ slot0
   0x140221040 pefile this session -- do NOT cite as 0x41
   spawn_emp). Maker 0x14022f6a0 FULL body re-walked this
   session. S2C 0x74 spawn_emp (vt 0x140ba7d70 COL
   0x140bf5610 TD 0x140cd5fa8 slot0 0x140223de0 SAME body,
   wire 0x24B end +0x34 <= alloc 0x38; SYMBOLS-A:1038 pins
   the 0x74 home) shares ONLY the codec body + class-name
   stem; do NOT merge the two spawn_emp classes. No gate
   (contrast gated 0x3a-0x40): NO 0x140296910/0x1401e7ce0/
   0x1401e7d70/0x1402bca30, NO envelope read, NO cc5 commit
   (own greps in case). Adjacent 0x42 @0x14085a81f
   set_master_data follows the 0x41 exit jmp -- boundary
   only, NOT part of this struct. Prior TYPES structs
   pw_f_c2s_request_spawn_emp (s122 :2380) +
   pw_f_c2s_spawn_emp (s250 :6903) stand verbatim -- this
   session adds ONLY this check-only mirror; delete before
   real header merge if the name would collide. */
typedef struct pw_f_c2s_spawn_emp_s328_note {
    void* vtable;               /* +0x00 vt 0x140b72e38 (COL 0x140be1320 TD 0x140cd2438 .?AUc_client_to_server_request_spawn_emp@@ pefile this session; slot0 0x140223de0 SHARED 2-home {0x18-block,dword,dword,dword} codec) */
    uint64_t subtype;           /* +0x08: 0x41 (65) */
    double pos10[3];            /* +0x10 0x18-block (host forwards lea[ev+0x10] by-pointer to maker; maker copies [rdx]/[rdx+8]/[rdx+0x10] qwords) */
    uint32_t field28;           /* +0x28 dword lane (host r8d; maker edi -> [obj+0x28] verbatim bits) */
    float f2c;                  /* +0x2c float lane (host xmm3 -> maker xmm6 -> [obj+0x2c] verbatim bits) */
    float f30;                  /* +0x30 float lane (host stack20 -> maker [obj+0x30] verbatim bits) */
};                              /* sizeof 0x38 == alloc 0x38 (wire end +0x34, 4B tail slack +0x34..+0x38 is struct tail padding to 8B alignment; factory @0x14023602e ecx=0x38 + call 0x14095ca68, stamp 0x41 @0x140236042, vt @0x14023604a-51, qword seeds r14 @+0x10/+0x18/+0x20/+0x28 @0x140236054-60 + dword seed @+0x30 @0x140236064, jmp fc3 0x140234fc3 @0x140236068, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 0x24B (codec end +0x34, alloc end +0x38). */
/* session329: C2S 0x42 set_master_data (UNGATED sender-stamped fan-out
   host case @0x14085a81f, JT idx65 base 0x14085e75c pefile this session;
   FULL body @0x14085a81f-0x14085a8b6 walked this session
   session329_host42_clean.txt complete, 7 calls own grep --
   NO 0x140296910 gate (own grep=0), NO peer-match skip, NO
   [peer+0xa0] banned test, NO 0x1401e7ce0/0x1401e7d70/0x1402bca30.
   HEAD stamps (u16)[r13+0x10] envelope sender id (zero-extended eax)
   over [ev+0x10] dword @0x14085a824 BEFORE the pair-walk on
   [rdi+0x1c0] scratch [rbp+0x4a0]/[rbp+0xdb0]; empty-pair je
   drop-tail 0x14085d772 @0x14085a862 BEFORE any maker call; loop
   forwards lea[ev+0x10] by-pointer via maker 0x14022f870
   @0x14085a88e (TRUE .pdata 0x14022f870-0x14022f907 pefile;
   E8=1 census this session sole @0x14085a88e; FULL body re-walked
   this session session329_maker22f870.txt: alloc 0x18 stamp 0x77 vt
   0x140b9dfe8, dead zero qword then [rbx] qword -> [obj+0x10] =
   {sender_id, ev+0x14} pair verbatim, ring-push). Fresh
   29-insn case-proper normalised compare byte-identical to
   session251_host42.txt prefix this session (s251 survey close
   stands). Case reads %r13 x1 (stamp source), %rsi x2
   (stamp target + lea[ev+0x10] maker arg), %r12 never (grep=0 --
   no gate exists to read it). Codec = SHARED 2-home tail-jmp head
   0x140224020 -> pair helper 0x1408f89d0 (both NO .pdata owner,
   gap entries pefile this session; head E8=0/E9=0/qword=2 census
   this session incl vt 0x140b91850 COL 0x140bed610 TD 0x140ce4cd0
   .?AUc_client_to_server_request_set_master_data@@ pefile this
   session; pair E9=1 sole tail-jmp @0x14022402a THIS head): 2xi32
   {ev+0x10, ev+0x14}, wire 8B. Factory @0x14023606d (ecx=0x18 +
   call 0x14095ca68, stamp 0x42 @0x140236081, vt 0x140b91850
   @0x140236089-90, ONE qword seed r14 -> [obj+0x10] @0x140236093
   covering BOTH i32 lanes end +0x18 == alloc exact-fit, inline
   slot0 vcall @0x1402360a0 + jmp shared-append 0x140234fce
   @0x1402360a3 (contrast 0x41 fc3 leg) -- head window
   session329_factory_head.txt), owner .pdata
   0x140234dd0-0x140236ec8 pefile). Stamp 0x42 rax-census = 3 hits
   this session incl 2 load_oil_spill_states collision heads
   (@0x140229db7 S2C factory + @0x1408543da inline, both walked:
   vt 0x140b852e0 COL 0x140bf51e0 TD 0x140cd70d0
   .?AUc_server_to_client_event_load_oil_spill_states@@ slot0
   0x140220e70 qword=3 pefile this session -- do NOT cite as 0x42
   set_master_data). Maker 0x14022f870 FULL body re-walked this
   session. S2C 0x77 set_master_data (vt 0x140b9dfe8 COL
   0x140bc9230 TD 0x140cd8b48 slot0 0x140224020 SAME body, wire 8B
   end +0x18 == alloc 0x18 exact-fit both ways; SYMBOLS-A:1044 pins
   the 0x77 home) shares ONLY the codec body + class-name stem;
   do NOT merge the two classes. No gate (contrast gated 0x3a-0x40
   s321-327): NO 0x140296910/0x1401e7ce0/0x1401e7d70/0x1402bca30,
   NO range/finite test; the ONLY authority-shaped act is the
   envelope sender-id overwrite of the wire dword with zero client
   bytes consulted (own greps in case). Adjacent 0x41
   @0x14085a77f spawn_emp precedes (ungated no-stamp shape s328) and
   0x43 @0x14085a8bb zero-store follows (s252 boundary only) --
   boundary only, NOT part of this struct. Prior TYPES structs
   pw_f_c2s_request_set_master_data (s122 :2388) +
   pw_f_c2s_set_master_data (s251 :6937) stand verbatim -- this
   session adds ONLY this check-only mirror; delete before real
   header merge if the name would collide. */
typedef struct pw_f_c2s_set_master_data_s329_note {
    void* vtable;               /* +0x00 vt 0x140b91850 (COL 0x140bed610 TD 0x140ce4cd0 .?AUc_client_to_server_request_set_master_data@@ pefile this session; slot0 0x140224020 SHARED 2-home tail-jmp head -> 0x1408f89d0 2xi32 pair codec) */
    uint64_t subtype;           /* +0x08: 0x42 (66) */
    int32_t f10;                /* +0x10 dword lane (host OVERWRITES with (u32)(u16)envelope sender id @0x14085a824 before fan-out; wire byte value NOT forwarded on this leg) */
    int32_t f14;                /* +0x14 dword lane (client wire value; forwarded verbatim inside maker's [rbx] qword -> S2C 0x77 [obj+0x14]) */
};                              /* sizeof 0x18 == alloc 0x18 (factory @0x14023606d ecx=0x18 + call 0x14095ca68, stamp 0x42 @0x140236081, vt @0x140236089-90, qword seed r14 -> [obj+0x10] @0x140236093, inline slot0 vcall @0x1402360a0 + jmp shared-append 0x140234fce @0x1402360a3, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 8B (codec end +0x18 == alloc exact-fit). */
/* session330: C2S 0x43 strike_lightning (payload-free local zero-store
   host case @0x14085a8bb, JT idx66 base 0x14085e75c pefile this session;
   FULL body @0x14085a8bb-0x14085a8c4 walked this session
   session330_host43_clean.txt complete, 3 insns / 0 calls own grep --
   xor eax,eax + [r15+0x16a34]=eax + jmp loop-tail 0x14085d772.
   NO 0x140296910 gate (own grep=0), NO peer-ring pair, NO maker,
   NO ev-payload read at all (%rsi/%r13/%r12 grep=0 in case proper),
   NO 0x1401e7ce0/0x1401e7d70/0x1402bca30. r15 = dispatcher arg1
   (rcx -> r15 @0x140855ec0 head this session; peer-existence/range
   upstream in head 0x140855edd lookup + cmp $0x6f @0x140855f90 only).
   Codec = empty ret stub 0x14008fce0 (NO .pdata owner pefile this
   session, gap entry; E8=71/E9=11/qword=6386 census this session
   incl @vt 0x140b86680 COL 0x140beecc0 TD 0x140cd3c00
   .?AUc_client_to_server_request_strike_lightning@@ pefile this
   session; slot1q 0x6465736165636564 slot3q 0x7320746f6e6e6143
   slot4q 0x6461656820646e65 slot5q 0x7265 ASCII tail -- single-entry
   truncated vtable after slot0; do NOT walk slot1+ as codec):
   0B wire past header. Factory @0x1402360a8 (ecx=0x10 +
   call 0x14095ca68, batch slot [rbp+0x138], stamp 0x43
   @0x1402360bc, vt 0x140b86680 @0x1402360c4-cb, NO payload seed
   (no store to +0x10 -- contrast 0x42's ONE qword seed s329),
   inline slot0 vcall @0x1402360d7 + jmp shared-append 0x140234fce
   @0x1402360da (fce-inline leg), owner .pdata
   0x140234dd0-0x140236ec8 pefile). Stamp 0x43 rax-census = 4 hits
   this session: factory @0x1402360bc (walked) + legit producer
   @0x1407b5692 (walked: alloc 0x10 stamp/vt @0x1407b5692-9a1,
   enqueue 0x140236ed0 rcx=lea[rsi+0x5c0] -- same vt 0x140b86680,
   head only) + 2 S2C collision heads (@0x140229bc7 factory +
   @0x1408535a0 set_loaded-commit, both walked: vt 0x140b60c00
   COL 0x140bdd7f0 TD initialise_island_positions slot0
   0x1402206a0 qword=1 pefile this session, alloc 0x28 -- do NOT
   cite as 0x43 strike_lightning). S2C strike_lightning (wire 0x78,
   vt 0x140b6d710 COL 0x140bcf428 TD 0x140ce1c10 slot0 0x140222db0
   SHARED 5-home 24B-block codec, alloc 0x28) is a DIFFERENT class
   -- do NOT merge (SYMBOLS-A:1046/1047 pin the 0x78 home; E:191
   vt line concurs on the 0x43 empty shape). [r15+0x16a34] field:
   imm32 0x16a34 raw byte-hits in .text = 1 this session (the case
   store itself, raw-not-boiled -- broader field semantics NOT
   claimed; prior F label SYMBOLS-F:701 s252 'hub scalar' gloss
   stands, no new downstream citation minted). Adjacent 0x42
   @0x14085a81f set_master_data precedes (ungated sender-stamped
   fan-out s329) and 0x44 @0x14085a8c9 parachute follows (s252
   survey close, JT-series _f close-out pending) -- boundary only,
   NOT part of this struct. Prior TYPES: no C2S 0x43 struct stands
   (s252 explicitly claimed no C2S 0x43 serializer) -- this session
   adds ONLY this check-only mirror; delete before real header
   merge if the name would collide. */
typedef struct pw_f_c2s_strike_lightning_s330_note {
    void* vtable;               /* +0x00 vt 0x140b86680 (COL 0x140beecc0 TD 0x140cd3c00 .?AUc_client_to_server_request_strike_lightning@@ pefile this session; slot0 0x14008fce0 bare ret 0 empty codec) */
    uint64_t subtype;           /* +0x08: 0x43 (67) -- no payload lane past header exists (alloc 0x10 ends here) */
};                              /* sizeof 0x10 == alloc 0x10 (factory @0x1402360a8 ecx=0x10 + call 0x14095ca68, stamp 0x43 @0x1402360bc, vt @0x1402360c4-cb, no +0x10 seed, inline slot0 vcall @0x1402360d7 + jmp shared-append 0x140234fce @0x1402360da, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 0B (empty stub, end +0x10 == alloc exact-fit). */

/* session331: C2S 0x44 set_parachute_open (UNGATED host case
   @0x14085a8c9, JT idx67 base 0x14085e75c pefile this session;
   FULL body @0x14085a8c9-0x14085a95c walked this session
   session331_host44_clean.txt complete, 7 calls own grep --
   NO 0x140296910 gate (own grep=0, contrast gated 0x3a-0x40
   s321-327), NO peer-match skip, NO [peer+0xa0] banned test,
   NO 0x1402bca30 range gate, NO local apply. Pair-walk on
   [rdi+0x1c0] scratch [rbp+0x4b0]/[rbp+0xdc0]; empty-pair je
   drop-tail 0x14085d772 @0x14085a904 BEFORE any maker call;
   loop forwards ev+0x10 r8d + envelope u16 edx into SEPARATE
   maker lanes VERBATIM via maker 0x14022f910 @0x14085a934
   (TRUE .pdata 0x14022f910-0x14022f9be pefile; E8=1 sole
   census this session; FULL body re-walked this session
   session331_maker22f910.txt: alloc 0x18 stamp 0x21 vt
   0x140b5d080, dead-zero word/byte then bx/dil stores ->
   +0x10/+0x12, ring-push grow/div). Case reads ev+0x10 byte
   x1 (own grep %rsi=1); envelope [r13+0x10] u16 x1 (own grep
   %r13=1 -- OWN lane here, contrast 0x42 OVERWRITE s329 /
   0x41 NO-lane s328); sender r12 grep=0 (never read). Codec
   = SHARED 13-home bool body 0x140220640 (NO .pdata owner,
   gap prev-entry 0x1402202a0-0x1402202fc/next-begin
   0x1402206a0 pefile this session; E8=0/E9=0/qword=13 census
   this session incl vt 0x140b77d78 COL 0x140bd8d10 TD
   0x140ce4950 .?AUc_client_to_server_request_set_parachute_open@@
   pefile this session; slot tails ASCII, do NOT walk slot1+
   as codec): 1B wire past header, end +0x11 <= alloc 0x18
   (7B tail slack). S2C reply codec = DIFFERENT body
   0x14021e9a0 (NO .pdata owner, gap prev-entry
   0x14021e510-0x14021e65a/next-begin 0x14021f920 pefile this
   session; E8=0/E9=0/qword=2 census incl vt 0x140b7b300 S2C
   set_throwing -- SHARED body two classes): u16 @+0x10 +
   bool @+0x12, 3B wire end +0x13 == alloc 0x18 exact-fit.
   Factory @0x1402360df (ecx=0x18 + call 0x14095ca68, batch
   slot [rbp+0x140], stamp 0x44 @0x1402360f3, vt 0x140b77d78
   @0x1402360fb-102, ONE byte seed [obj+0x10]=0 @0x140236105,
   inline slot0 vcall @0x140236112 + jmp shared-append
   0x140234fce @0x140236115 (fce leg inline, SAME as 0x42
   s329 + 0x43 s330; append head session331_append.txt),
   owner .pdata 0x140234dd0-0x140236ec8 pefile). Stamp 0x44
   rax-census = 6 hits this session: factory @0x1402360f3
   (walked) + 3 legit producers (@0x140763171 dead-double-zero
   + @0x14076afa1 dead0-then-1 + @0x14077142e dead-double-zero,
   all walked heads: alloc 0x18 stamp/vt 0x140b77d78,
   enqueue 0x140236ed0 rcx=lea[...+0x340] -- heads only) + 2 S2C
   collision heads (@0x140229dea factory + @0x140853983
   set_loaded-commit, both walked: vt 0x140b15010 COL
   0x140bdbd78 TD 0x140ce2c30
   .?AUc_server_to_client_event_init_tile@@ slot0 0x1402210b0
   pefile this session, alloc 0x30 -- do NOT cite as 0x44
   parachute). Stamp 0x21 rax-census = 4 hits this session:
   maker @0x14022f941 (walked) + S2C factory @0x14022aa7a
   (walked head: alloc 0x18 vt 0x140b5d080) + 2 C2S
   clear_all_vehicles collisions (@0x1402355fd factory +
   @0x1407b382f producer, both walked: vt 0x140b62c88 COL
   0x140bf04b0 TD 0x140cdb600 slot0 0x14008fce0 pefile this
   session, alloc 0x10 -- do NOT cite as 0x21 parachute).
   S2C set_parachute_open (wire 0x21, vt 0x140b5d080 COL
   0x140bcab50 TD 0x140cd1060 slot0 0x14021e9a0) is a DIFFERENT
   class/codec/wire-size -- do NOT merge with C2S 0x44
   (SYMBOLS-F:702/:704/:705 s252 stand verbatim; SYMBOLS-I:486
   maker concurs). Prior TYPES structs
   pw_f_c2s_set_parachute_open + pw_f_s2c_set_parachute_open
   (s252 :6969/:6975) stand verbatim -- this session adds ONLY
   this check-only mirror; delete before real header merge if
   the name would collide. */
typedef struct pw_f_c2s_set_parachute_open_s331_note {
    void* vtable;               /* +0x00 vt 0x140b77d78 (COL 0x140bd8d10 TD 0x140ce4950 .?AUc_client_to_server_request_set_parachute_open@@ pefile this session; slot0 0x140220640 SHARED 13-home bool codec) */
    uint64_t subtype;           /* +0x08: 0x44 (68) */
    uint8_t f10;                /* +0x10 bool lane (==1-normalized both arms; host forwards verbatim as r8d to maker; envelope sender goes to maker edx lane, NEVER overwrites this lane on this leg) */
};                              /* sizeof 0x18 == alloc 0x18 (factory @0x1402360df ecx=0x18 + call 0x14095ca68, stamp 0x44 @0x1402360f3, vt @0x1402360fb-102, byte seed [obj+0x10]=0 @0x140236105, inline slot0 vcall @0x140236112 + jmp shared-append 0x140234fce @0x140236115, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 1B (codec end +0x11, 7B tail slack to alloc 0x18). */

/* session332: C2S 0x45 set_map_state (host case @0x14085a961, JT idx68
   base 0x14085e75c pefile this session; FULL body @0x14085a961-
   0x14085a992 walked this session session332_host45_clean.txt --
   byte-identical to the s253 survey case (9-insn normalised
   compare, own compare this session) -- NO 0x140296910 gate, NO
   0x1e7ce0/0x1e7d70/0x2bca30 (own grep=0 each), NO peer-ring
   pair, NO empty-test, NO builder, NO envelope read (%r13
   grep=0). ONE banned-byte test on the SENDER peer (+0xa0)
   gates ONLY the local store (+0x16c); the addon dispatch
   0x1405d4450 fires UNCONDITIONALLY on both arms (contrast
   gated 0x3a-0x40 s321-327 which drop the whole effect on the
   singleton/admin pair). Case reads ev+0x10 byte TWICE (own
   grep: %rax x1 @0x14085a96c for the store arm -- rax==rsi==
   event at JT entry, preserved by jmp *rdx; %rsi x1
   @0x14085a97f for the dispatch flag -- own grep %rsi=1);
   sender r12 x3 (banned test @0x14085a961, store target
   @0x14085a970, id @0x14085a984 -- own grep %r12=3); envelope
   r13 grep=0 (never read -- identity is [peer+0x80] from the
   head lookup 0x14023f610 -> r12 @0x140855edd-ee2, NOT the
   envelope). Dispatcher head @0x140855e20 (this session
   session332_disp_head.txt: r13=r9 @0x140855eab, rdi=r8
   @0x140855eb2, r14=rdx @0x140855eb9, r15=rcx @0x140855ec0,
   envelope (u16)[r9+0x10] @0x140855ed5 -> lookup -> r12, ring
   pop -> rsi, subtype [rax+8]-1 cmp 0x6f/ja, jmp *rdx --
   full head stands from s321/s330). Codec = SHARED 13-home
   bool body 0x140220640 (NO .pdata owner pefile this session
   -- gap entry, prev-entry 0x1402202a0-0x1402202fc,
   next-begin 0x1402206a0 pefile this session; E8=0/E9=0/
   qword=13 census this session incl vt 0x140b71508 COL
   0x140bd6d90 TD RVA 0xccc640 -> TD 0x140ccc640
   .?AUc_client_to_server_request_set_map_state@@ slot0 this
   body pefile this session; slot1q-5q
   0x646e615f706d/0x646e616e5f706d/0x726f785f706d/
   0x6464615f706d/0x726f6e5f706d ASCII tail -- single-entry
   truncated vtable for codec purposes, do NOT walk slot1+
   as codec; FULL body re-walked this session
   session332_ser_c2s45.txt complete @0x140220640-
   0x14022069d, byte-identical to s252/s277/s310/s311/s312/
   s328/s331 walks own compare this session):
   cmpb $1,0x10(%rcx) -> sete %r9b (==1-normalised bool
   BEFORE mode test); read arm (mode 0x14==0): guard >=1,
   byte read + sete-store @+0x10; write arm (!=0): guard >=1,
   byte write + sete-store-back @+0x10. Wire 1B past header
   (bool byte @+0x10, ==1-normalised both arms), wire end
   +0x11 <= alloc 0x18 (7B tail slack -- contrast S2C add_tile
   body below, end +0x19 == maker alloc 0x20 exact-fit).
   SYMBOLS-F:452 (s193 set_sleep) + :704 (s252 parachute) +
   :892 (s310 weather-stepping) + :895 (s311 time-of-day-
   stepping) + :898 (s312 set_sleep) + :937 (s331 parachute)
   stand verbatim; CONFLICTS.md:507 (A s2c wind-direction-
   stepping vs D update_voice_state vs F set_sleep_serialize
   vs I thread) stands without settlement; this session adds
   the 0x45 home in JT-series _f discipline only, no
   settlement taken. Factory @0x14023611a (factory-JT idx68
   -> 0x14023611a pefile this session, base VA 0x140236d08;
   FULL body this session session332_factory45.txt complete
   @0x14023611a-0x140236150: ecx=0x18 @0x14023611a + call
   0x14095ca68 @0x14023611f, rsi=rax @0x140236124, batch slot
   [rbp+0x148] @0x140236127, stamp 0x45 @0x14023612e, vt
   0x140b71508 lea @0x140236136 -> [rsi] @0x14023613d, ONE
   byte seed movb $0,0x10(%rsi) @0x140236140 (covers bool
   lane only, end +0x11), inline slot0 vcall mov (%rsi),%r8
   @0x140236144 + rdx=rdi @0x140236147 + rcx=rsi @0x14023614a
   + call *(%r8) @0x14023614d + jmp shared-append
   0x140234fce @0x140236150 (fce leg inline -- SAME leg as
   0x42 s329 + 0x43 s330 + 0x44 s331, contrast 0x41 fc3 leg
   jmp 0x140234fc3 s328 -- do NOT generalise the tail across
   the batch), owner .pdata 0x140234dd0-0x140236ec8 pefile
   this session; adjacent 0x46 factory @0x140236155 (alloc
   0x28 @0x140236155 stamp 0x46 @0x140236169 vt 0x140b74b40
   @0x140236171-78, [obj+0x10]=r14 @0x14023617b boundary-
   sighted this session session332_factory46_boundary.txt
   -- boundary only, do NOT cite as walked). Stamp 0x45
   rax-census = 5 hits this session (movq $0x45,0x8(%rax)):
   factory @0x14023612e (walked FULL) + S2C-factory collision
   @0x140229e2c (head walked this session
   session332_stamp229e.txt: alloc via r13 @0x140229e1a-22
   + call 0x14095ca68 @0x140229e1d, stamp @0x140229e2c, vt
   lea 0x140ba3640 @0x140229e34 -> [rbx] @0x140229e3b,
   [obj+0x10]=r14 @0x140229e3e + movb $0,[obj+0x18]
   @0x140229e42, slot0 vcall @0x140229e4f + jmp
   0x140228db9 @0x140229e52, owner .pdata
   0x140228c00-0x14022b6d4 pefile -- S2C add_tile class,
   extents 0x20 via maker, do NOT cite as 0x45 set_map_state)
   + S2C-maker collision @0x14022e275 (head walked this
   session session332_stamp22e.txt: alloc 0x20 @0x14022e261
   + call 0x14095ca68 @0x14022e268, stamp @0x14022e275, vt
   lea 0x140ba3640 @0x14022e27f -> [r14] @0x14022e286,
   dead qword [obj+0x10]=rcx(0) @0x14022e289 + dead byte
   [obj+0x18]=cl(0) @0x14022e28d then rbx->[obj+0x10]
   @0x14022e291 + r14d->[obj+0x14] @0x14022e299 +
   dil->[obj+0x18] @0x14022e29d -- second stores win,
   SYMBOLS-F:560 s2c_add_tile_make_and_enq_f stands -- same
   S2C collision class, do NOT cite as 0x45 set_map_state) +
   2 legit-producer heads (@0x1406aef74: alloc 0x18
   @0x1406aef65 stamp @0x1406aef74 vt lea 0x140b71508
   @0x1406aef7c -> [rax] @0x1406aef83, dead0
   @0x1406aef86 then bl @0x1406aef8a (bl=sete from
   cmpb $0,[rsi+0x4f8] @0x1406aef5b-62), enqueue
   0x140236ed0 @0x1406aef97 rcx=lea[rbp+0x5c0]
   @0x1406aef90 -- head only, own entry NOT claimed /
   @0x1406af119: alloc 0x18 @0x1406af10a stamp
   @0x1406af119 vt lea 0x140b71508 @0x1406af121 -> [rax]
   @0x1406af128, dead double-zero @0x1406af12b+@
   0x1406af12f, enqueue 0x140236ed0 @0x1406af139
   rcx=rbx=lea[r8+0x340] @0x1406af103-136, gated by
   cmpb $0,[rcx+0x4f8] jne-skip @0x1406af0fa-101 then
   movb $1,[rdi+0x4f8] @0x1406af13e -- head only, own
   entry NOT claimed); movq $0x45,0x8(rcx-form) = 0 hits;
   control re-censuses this session: movq $0x44,0x8(%rax)
   = 6 hits (s331 stands verbatim), movq $0x46,0x8(%rax)
   = 3 hits (@0x140229e6b/@0x140236169 factory walked
   boundary/@0x1406b1b84 census only). S2C add_tile codec
   = DIFFERENT body 0x140221180 (NO .pdata owner pefile
   this session -- gap entry, prev-entry 0x1402210b0-
   0x14022117e, next-begin 0x140221d90 pefile this session;
   E8=0/E9=0/qword=6 census this session incl vt
   0x140ba3640 COL 0x140bcbd80 TD 0x140cd0bf8
   .?AUc_server_to_client_event_add_tile@@ slot0 0x140221180
   pefile this session; slot tails ASCII, do NOT walk
   slot1+ as codec; FULL body re-walked this session
   session332_ser_addtile_full.txt complete @0x140221180-
   0x140221248, mnemonic-prefix-identical to s255 walk own
   compare this session (objdump ragged-line artefact at
   insn#74 -- raw .byte vs jb rendering, mnemonics equal;
   recorded verbatim, do NOT claim byte-identity): i32+0x10
   (guard >=4) + i32+0x14 (guard >=4) + bool+0x18 (==
   1-normalised both arms), wire 9B past header end +0x19
   == maker alloc 0x20 exact-fit. SYMBOLS-F:716 (s255
   c2s_add_tile_serializer_f) + :851 (s291 purchase_island)
   + :913 (s319 recover_character) stand verbatim) --
   do NOT merge the two stamp-0x45 classes (C2S request
   vt 0x140b71508 set_map_state slot0 0x140220640 1B wire
   vs S2C event vt 0x140ba3640 add_tile slot0 0x140221180
   9B wire share ONLY the stamp value; codecs + wire
   sizes DIFFER -- contrast s331 0x44/0x21 DIFFER in the
   same way). Do NOT cite the s255-era TYPES gloss
   (pw_f_c2s_case45_payload s255-end + pw_f_c2s_toggle_map_byte
   s253) as a walked C2S 0x45 wire: s253 types block :7016
   + s255 block stand verbatim as history, but the s253
   "factory stamp @0x140229e2c vt 0x140ba3640" attribution
   is the COLLISION head, not the C2S factory -- this
   session's addendum supersedes that attribution only;
   prior structs stand (no deletion, per append-only).
   Addon helper 0x1405d4450 (TRUE .pdata 0x1405d4450-
   0x1405d45df pefile this session; E8=1 sole census this
   session @0x14085a98d -- SOLE caller, the case body;
   FULL body re-walked this session
   session332_fn5d4450_full.txt complete @0x1405d4450-
   0x1405d45de, normalised-prefix-identical to s253 walk
   own compare this session): ring walk over rcx
   {items@+0x00, cap@+0x08, head@+0x0c, count@+0x10} with
   divl head math @0x1405d4492, name str16 "onToggleMap"
   @0x140b9f3d0 (reserve 0x14017ca10 @0x1405d4501, memcpy
   0x1409a1120 @0x1405d451b), named dispatch 0x1401e6070
   @0x1405d452d (rcx=lea[elem+0x18], rdx=lea name,
   r8=lea args), args peer id u16 [elem+...]=r8w
   @0x1405d44c1 + flag byte [elem+0xb0]=r13b
   @0x1405d44d7 (SYMBOLS-F:708 s253 stands verbatim; G
   SYMBOLS-G:1100 dispatch_on_toggle_map_to_addon_scripts
   concurs -- F _f addendum only; CONFLICTS.md:1258
   (F addon_dispatch_on_toggle_map_f vs G
   dispatch_on_toggle_map_to_addon_scripts) stands
   without settlement -- this session characterises the
   0x45 host leg ONLY, minimises no claim on the helper
   name). Zero gates in helper (own grep=0 for
   0x296910/0x1e7ce0/0x1e7d70/0x2bca30). Prior TYPES structs
   pw_f_c2s_toggle_map_byte (s253 :7016, sizeof 24 alloc 0x18
   f10=16 -- STANDS, wire 1B re-verified by this session's
   full codec walk, but its vt/stamp comment cites the
   collision head @0x140229e2c/0x140ba3640 -- superseded
   attribution per finding above, do NOT cite that comment
   for vt) + pw_f_c2s_case45_payload (s255, sizeof 25
   alloc 0x20 -- the S2C add_tile SHAPE, do NOT cite as
   C2S 0x45) + pw_f_peer_toggle_fields (s253: id80=128
   banned_a0=160 toggle_16c=364 -- STANDS verbatim)
   stand verbatim -- this session adds ONLY this check-only
   mirror; delete before real header merge if the name
   would collide. */
typedef struct pw_f_c2s_set_map_state_s332_note {
    void* vtable;               /* +0x00 vt 0x140b71508 (COL 0x140bd6d90 TD RVA 0xccc640 -> TD 0x140ccc640 .?AUc_client_to_server_request_set_map_state@@ pefile this session; slot0 0x140220640 SHARED 13-home bool codec) */
    uint64_t subtype;           /* +0x08: 0x45 (69) */
    uint8_t f10;                /* +0x10 bool lane (==1-normalised both arms; host reads verbatim TWICE: store arm movzbl [rax+0x10] -> [r12+0x16c] @0x14085a96c-70 gated on [r12+0xa0]==0, dispatch arm movzbl [rsi+0x10] -> r8d @0x14085a97f UNCONDITIONAL) */
};                              /* sizeof 0x18 == alloc 0x18 (factory @0x14023611a ecx=0x18 + call 0x14095ca68, stamp 0x45 @0x14023612e, vt @0x140236136-13d, byte seed [obj+0x10]=0 @0x140236140, inline slot0 vcall @0x14023614d + jmp shared-append 0x140234fce @0x140236150, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 1B (codec end +0x11, 7B tail slack to alloc 0x18). */

/* session333: C2S 0x46 begin_research IDENTITY CORRECTION + close-out.
   Prior citations SUPERSEDED (append-only; do not cite for vt/codec):
   - SYMBOLS-F:711 (s254 host_case_0x46_apply_not_entry_f) "Serializer =
     C2S subtype 0x46 slot0 0x14021fde0 (2x i32)" -- WRONG slot0.
   - TYPES-F.h :7042 (s254 pw_f_c2s_case46_payload comment "Serializer
     slot0 0x14021fde0 (2x i32)" + "Factory stamps: 0x46 @0x140229e6b
     vt 0x140b73f68 (s2c remove_tile)" + struct vtable comment citing
     0x140b73f68) -- collision attribution, superseded by this walk.
   Peforce-verified this session (session333_pe_out.txt):
   - C2S factory @0x140236155: alloc 0x28, stamp 0x46 @0x140236169,
     vt 0x140b74b40, [obj+0x10]=r14 @0x14023617b, str16-init
     obj+0x18 via 0x14017b550 @0x14023618a, jmp fc3-append
     0x140234fc3 @0x140236190 (fc3 leg: slot0 vcall via
     (%rsi) @0x140234fc3-ccox + shared append @0x140234fce).
   - vt 0x140b74b40 COL 0x140bdcba0 TD RVA 0xce1f30 -> TD
     0x140ce1f30 .?AUc_client_to_server_request_begin_research@@
     slot0 0x140224f90 (NO .pdata owner -- prev entry
     0x140224ee0-0x140224f8b, next begin 0x140225020, gap entry).
   - Codec 0x140224f90 (session333_ser224f90.txt complete body
     @0x140224f90-0x140224ffe + jmp 0x1401889c0 string lane):
     laneA i32 @+0x10 (guard>=4 @0x140224fa1/a4), laneB i32
     @+0x14 (guard @0x140224fcd/d0), then str16 @+0x18 via
     tail-jmp 0x1401889c0 @0x140224ffe (read/write mode
     [stream+0x14]; 1889c0 head @0x1401889c0: cmp mode,
     read: 0x14017b550 init + UTF16 len-word + byte-copy loop
     with 0x1fff cap @0x140188a30-38, write arm @0x140188a74+).
     Wire = 4+4+2*len bytes past header; fixed part ends +0x18,
     str16 data beyond -- alloc 0x28 is the OBJECT size only.
   - qword census 0x140224f90 = 3: @vt 0x140b74b40 C2S
     begin_research (this) + @vt 0x140b0dc70 S2C
     remove_local_research + @vt 0x140b7ed00 S2C
     unlock_research (CONFLICTS.md:532 A unlock vs I
     type70_thread stands). SHARED 3-home body -- do not cite
     as 0x46-exclusive. S2C add_local_research (vt
     0x140b57778 slot0 0x140224ee0, prev pdata entry) is a
     DIFFERENT body -- do not merge.
   - S2C stamp-0x46 collision (vt 0x140b73f68 remove_tile,
     slot0 0x14021fde0 shared 2xI32 qword=15, factory
     @0x140229e6b alloc 0x18) shares ONLY the stamp value --
     different vt/codec/wire (8B fixed, no string).
   Host case @0x14085a997 (session333_host46_clean.txt
   complete, 6 insns, byte-identical to s254 own compare):
   rcx=[r15+0xce190]+0x38 @0x14085a997-9e, r8=rsi @0x14085a9a2,
   rdx=rdi @0x14085a9a5, call 0x140783450 @0x14085a9a8,
   jmp 0x14085d772 @0x14085a9ad. ZERO gate/lookup head
   (own grep 0x296910/0x1e7ce0/0x1e7d70/0x2bca30 = 0;
   %r13 = 0 in case; %rsi = 1 sole mov @0x14085a9a2).
   Helper 0x140783450 FULL body re-walked this session
   (session333_fn783450_full.txt complete @0x140783450-
   0x14078368b .pdata TRUE entry; E8=1 sole census):
   see SYMBOLS-F s333 addendum + PROGRESS-F s333 finding 1.
   E SYMBOLS-E:602 apply_begin_research_request stands;
   CONFLICTS.md:1434 (E vs F host_case_0x46_apply_via_
   scene_lookup_f) stands without settlement.
   Check-only mirror only; delete before real header merge
   if the name would collide. */
typedef struct pw_f_c2s_begin_research_s333_note {
    void* vtable;               /* +0x00 vt 0x140b74b40 (COL 0x140bdcba0 TD RVA 0xce1f30 -> TD 0x140ce1f30 .?AUc_client_to_server_request_begin_research@@ pefile this session; slot0 0x140224f90 SHARED 3-home {i32,i32,str16} codec) */
    uint64_t subtype;           /* +0x08: 0x46 (70) */
    int32_t kind;               /* +0x10: 1 = name lookup via 0x14046e640(game+0xbb670, lea ev+0x18), 0 = id scan @0x140783475-491; host NEVER validates kind range (else -> silent ret @0x1407834f3) */
    int32_t grid32;             /* +0x14: id matched vs [elem+0x00] on kind==0 leg @0x1407834e1-e5 */
    void* str_ptr;              /* +0x18 16B small-string header (NOT pw_msvc_string 32B): ptr@+0x18, size@+0x20 (dword), cap@+0x24 (dword 0x20 init) -- 0x14017b550(rcx): [rcx]=ptr, [rcx+8]=0 @0x14017b591, [rcx+0xc]=0x20 @0x14017b587, ret @0x14017b59d; codec str lane reads [str+8]=size loop @0x140188a87-a3 */
    uint32_t str_size;          /* +0x20 */
    uint32_t str_cap;           /* +0x24 */
};                              /* sizeof 0x28 == alloc 0x28 (factory @0x140236155 ecx=0x28 + call 0x14095ca68, stamp 0x46 @0x140236169, vt @0x140236171-78, [obj+0x10]=r14 @0x14023617b, str16-init obj+0x18 via 0x14017b550 @0x14023618a, jmp fc3-app 0x140234fc3 @0x140236190, owner .pdata 0x140234dd0-0x140236ec8 pefile); wire past header = 8B fixed + str16 bytes (codec str lane @+0x18 via tail-jmp 0x1401889c0). NOTE: str16 header at +0x18 is 16B {ptr@+0x18, size32@+0x20, cap32@+0x24} (0x14017b550 init verbatim) -- NOT pw_msvc_string (32B, size/cap qwords) -- reproduced; ends +0x28 == alloc 0x28 exact-fit verbatim in host helper legs (0x14017ca10/0x1409a1120 @0x1407835d9-f3) and legit producer @0x1406b1bba-d5; NOT a scalar lane -- do NOT cite sizeof 0x28 as wire size. */
/* session334: C2S 0x47 ban_steam_id JT-series close-out (s248 survey
   close stands; factory @0x140235658 was boundary-only until now).
   s248 SYMBOLS-F:678 (host_case_0x47_ban_steam_id_apply_not_entry_f)
   + SYMBOLS-F:681 (c_client_to_server_request_ban_steam_id::serialize_f)
   stand verbatim -- this session mints ONLY the JT-series _f case
   label (SYMBOLS-F s334 line below) + this check-only mirror; NO
   new serializer symbol (0x140232300 row stands); NO correction to
   s248 vt/codec claims (re-verified fresh this session).
   Verified this session (session334_pe_out.txt + objdump):
   - C2S factory @0x140235658: rcx=r8 (batch alloc arg -- NO immediate
     at the stub; contrast 0x28 @0x1402356bc ecx=0x18 immediate and
     s333 0x46 ecx=0x28 immediate) + call 0x14095ca68 @0x14023565b,
     rsi=rax, batch slot [rbp-0x10] @0x140235663 (negative slot --
     contrast 0x28 [rbp+0x00] / 0x46 [rbp+0x150]; do NOT merge batch
     slots), stamp 0x47 @0x140235667, vt 0x140b91a60 lea @0x14023566f-76,
     [obj+0x10]=r14 qword @0x140235679 (both payload qword lanes
     zeroed: steamid @+0x10 + bool-packed @+0x18 low byte), byte seed
     [obj+0x18]=0 @0x14023567d, INLINE slot0 vcall (mov (%rsi),%r8
     @0x140235681 + rdx=rdi @0x140235684 + rcx=rsi @0x140235687 +
     call *(%r8) @0x14023568a), jmp shared-append 0x140234fce
     @0x14023568d (fce leg LIKE 0x28 @0x1402356ef; contrast 0x46 fc3
     leg @0x140236190 s333; do NOT generalise the factory tail).
     Owner .pdata 0x140234dd0-0x140236ec8 pefile. Factory-JT idx70
     -> 0x140235658 (pefile this session, base VA 0x140236d08).
     Alloc SIZE comes from caller r8 (batch-head), NOT an immediate
     at the stub -- recorded verbatim; the 0x20 object size is
     corroborated by the inline producer @0x1406b1713 (ecx=0x20,
     dl... see finding) + SYMBOLS-B/H map-dispatch rows, but the
     r8 value at this stub was NOT walked this session -- do NOT
     cite 0x20 as the factory-stub immediate.
   - vt 0x140b91a60 COL 0x140bed188 TD RVA 0xcd1a20 -> TD
     0x140cd1a20 .?AUc_client_to_server_request_ban_steam_id@@
     slot0 0x140232300 (NO .pdata owner -- prev entry ends
     0x1402323a0-0x14023242e boundary, gap entry; qword=1 sole).
     slot1q-5q ASCII tail ("parent_relative_transform..." / "<1>TEXTU"
     pefile this session raw read) -- single-entry truncated
     vtable for codec purposes, do NOT walk slot1+ as codec.
   - Codec 0x140232300 (session334_ser232300.txt complete body
     @0x140232300-0x140232395, rets @0x140232371/@0x140232395,
     int3 pad @0x140232396-9f): qword steamid @+0x10 (guard>=8
     @0x14023230d-11) then bool @+0x18 (sete-normalised
     @0x14023233e-43, guard>=1 @0x14023234c-50). Wire past
     header = 9B (8+1). Object end +0x19; alloc 0x20 producer
     size gives 7B tail slack -- alloc is NOT the wire size.
   - S2C stamp-0x47 collision (vt 0x140b74b88 update_tile_state,
     slot0 0x140220480 2xI32+blob, factory @0x140229a66 alloc 0x28)
     shares ONLY the stamp value 0x47 -- different vt/codec/wire.
     CONFLICTS rows for ring helpers stand: 0x1408da5e0 @:1713
     (F int_code_ring_reserve_slot vs I game_object_ring_store)
     + 0x1408b8fa0 @:1602 (E hash_ring_append_8byte_elem vs I
     game_object_ring_append) -- no settlement taken.
   Host case @0x140858c2e (session334_host47_clean.txt complete,
   42 insns, byte-identical to s248 own compare this session):
   peer-scan loop over [r12+0x1c0] ring; steamid match
   [peer+0x140]==[ev+0x10] @0x140858c62-6d AND [peer+0xa0]==0
   @0x140858c81-88 -> append (u16)[peer+0x80] to r12+0x1f8
   int-code ring @0x140858cab-b0; tail if [ev+0x18]!=0 append
   [ev+0x10] to r12+0x2b8 qword ring @0x140858cde-e6.
   ZERO 0x140296910/0x1401e7ce0/0x1401e7d70/0x2bca30 in case
   (own grep=0); %r13 grep=0 (envelope never read); %rsi grep=3
   (all ev lanes). Check-only mirror only; delete before real
   header merge if the name would collide. */
typedef struct pw_f_c2s_ban_steam_id_s334_note {
    void* vtable;               /* +0x00 vt 0x140b91a60 (COL 0x140bed188 TD RVA 0xcd1a20 -> TD 0x140cd1a20 .?AUc_client_to_server_request_ban_steam_id@@ pefile this session; slot0 0x140232300 SOLE-home {u64,bool} codec qword=1) */
    uint64_t subtype;           /* +0x08: 0x47 (71) */
    uint64_t steamid64;         /* +0x10: client-supplied steamid; host compares [peer+0x140]==this @0x140858c66 and appends verbatim to r12+0x2b8 when bool set @0x140858ce3 */
    uint8_t ban_flag;           /* +0x18: bool lane (==1-normalised both arms in codec @0x14023233e-43; host tests !=0 @0x140858cc8 -- gated on this byte only for the +0x2b8 append, the +0x1f8 peer append is bool-independent) */
};                              /* sizeof 0x20 == producer alloc 0x20 (inline producer @0x1406b1705 ecx=0x20 + call 0x14095ca68 @0x1406b170a, stamp 0x47 @0x1406b1713, vt @0x1406b171b-22; factory @0x140235658 alloc via caller r8 @ no stub immediate); wire past header = 9B (codec @0x140232300: steamid guard>=8 @0x14023230d-11 + bool guard>=1 @0x14023234c-50), object end +0x19, 7B tail slack to 0x20. C sizeof with tail pad = 0x20 (0x18+1 rounded to 8). NOTE: +0x19..+0x1f tail pad is NOT a lane -- do NOT cite sizeof 0x20 as wire size (9B). */
/* session335: C2S 0x48 sync_creative_menu_settings JT-series
   close-out (s248 survey close stands; host case @0x14085a270 +
   factory @0x140235fdf + serializer 0x140232bb0 were boundary-only
   until now). Prior rows stand verbatim: SYMBOLS-A:1078 (S2C
   codec 0x140223050 ADDENDUM56) + SYMBOLS-E:589 / SYMBOLS-I:529
   (S2C maker 0x14022f470) -- this session mints ONLY F-owned rows
   (host case label + C2S codec + C2S maker addenda below) + this
   check-only mirror; NO correction to A/E/I prior rows.
   Verified this session (session335_pe_out.txt + objdump):
   - C2S factory @0x140235fdf: ecx=0x38 immediate @0x140235fdf +
     call 0x14095ca68 @0x140235fe4, rsi=rax, batch slot
     [rbp+0x120] @0x140235fec, stamp 0x48 @0x140235ff3, vt
     0x140b52280 @0x140235ffb-602, zero qwords @+0x10/+0x18/+0x20/
     +0x28 @0x140236005-1d + byte 0 @+0x30 @0x140236025, jmp
     0x140234fc3 @0x140236029 (fc3 leg: slot0 vcall @0x140234fcc
     + fce append @0x140234fce walked head
     session335_append_head.txt; contrast 0x47 fce leg s334 --
     do NOT generalise). Owner .pdata 0x140234dd0-0x140236ec8
     pefile. Factory-JT idx71 -> 0x140235fdf (base 0x140236d08).
   - vt 0x140b52280 COL 0x140bdae88 TD RVA 0xce2ce0 -> TD
     0x140ce2ce0 .?AUc_client_to_server_request_sync_creative_menu_settings@@
     slot0 0x140232bb0 (NO .pdata owner pefile -- gap entry,
     prev 0x1402325e0-0x140232679 / next 0x1402339b0; E8=0/E9=0/
     qword=1 sole home incl @vt). slot1-5 ASCII (+connect https:)
     -- single-entry truncated vtable, do NOT walk slot1+ as codec.
   - Codec 0x140232bb0 (session335_ser232bb0.txt complete body
     @0x140232bb0-0x140233937, rets @0x140233907/@0x140233937,
     int3 pad @0x140233938-3f): 33 bool bytes @+0x10..+0x30 in
     order (sete-normalised cmp $1 each, rem>=1 jb silent-skip
     per lane). Wire past header = 33B. Object end +0x31; alloc
     0x38 gives 7B tail slack (+0x31..+0x38) -- alloc is NOT the
     wire size. S2C codec 0x140223050 is a NEAR-CLONE body
     (qword=1, NO .pdata; first rets @0x140223da7/@0x140223dd7
     pefile this session; normalised compare this session:
     identical except lanes +0x21/+0x22 SWAPPED in wire order --
     S2C order ...+0x20,+0x22,+0x21,+0x23... vs C2S strict
     +0x10..+0x30) -- DIFFERENT bodies, do NOT merge; SYMBOLS-A:1078
     stands verbatim (independent ADDENDUM56 walk this session
     corroborates; no settlement taken on clone-vs-shared).
   - S2C stamp-0x88 reply (vt 0x140b11278 sync_creative_menu_settings,
     slot0 0x140223050, maker 0x14022f470 stamp 0x88 @0x14022f4a3
     alloc 0x38 @0x14022f491, factory @0x14022a8f8 alloc 0x38)
     shares the class-name stem + wire shape with C2S 0x48 but a
     DIFFERENT subtype/codec/maker -- do not merge. S2C stamp-0x48
     collision (initialise_map_data vt 0x140ba0aa8 slot0
     0x140220b60 alloc 0x40 factory @0x140229bfe -- s225/s563)
     shares ONLY the value 0x48. C2S maker 0x140237370 (stamp 0x48
     @0x1402373a4, .pdata 0x140237370-0x14023753f, E8=3 census
     @0x1405b12d7/@0x14079dd72/@0x1407b37ab -- client producers,
     bodies NOT walked) mirrors the S2C maker 0x14022f470 shape
     (33B stack fills) -- census/boundary only for the C2S maker
     callers.
   Host case @0x14085a270 (session335_host48_clean.txt complete,
   272 insns @0x14085a270-0x14085a77a; gated leg 183 insns +
   ungated leg 89 insns): GATED head call 0x140296910 +
   [r12+0xa2]!=0 / singleton[+0x32] tests -> GATED leg @0x14085a28e
   (pair-walk [rdi+0x1c0] scratch [rbp+0x470]/[rbp+0xd80]; payload
   OVERWRITTEN from singleton bytes [singleton+0x8..+0x41] via
   0x140296910 x18 + [subobj+0x8..+0x13] via 0x1402968f0 x15;
   edx=[singleton+0x32]; maker 0x14022f470 per peer) vs UNGATED
   leg @0x14085a5bd (pair-walk [rdi+0x1c0] scratch
   [rbp+0x480]/[rbp+0xd90]; payload = raw ev bytes [rsi+0x10..
   +0x30] verbatim; edx=[rsi+0x10]; maker 0x14022f470 per peer).
   ZERO 0x1401e7ce0/0x1401e7d70/0x1402bca30 in case (own grep=0).
   Envelope %r13 grep=2 in case proper, both template-byte @0x14085a41e/0x14085a55f (envelope never read as envelope -- sender
   identity absent; %r12 read ONLY at gate head @0x14085a275
   then reloaded as a template byte @0x14085a428 -- do NOT cite
   %r12 as sender past the gate). Check-only mirror only;
   delete before real header merge if the name would collide. */
typedef struct pw_f_c2s_sync_creative_menu_settings_s335_note {
    void* vtable;               /* +0x00 vt 0x140b52280 (COL 0x140bdae88 TD RVA 0xce2ce0 -> TD 0x140ce2ce0 .?AUc_client_to_server_request_sync_creative_menu_settings@@ pefile this session; slot0 0x140232bb0 sole-home 33xbool codec qword=1) */
    uint64_t subtype;           /* +0x08: 0x48 (72) */
    uint8_t flags[33];          /* +0x10..+0x30: 33 bool lanes in wire order (sete-normalised each; gated host leg overwrites from singleton, ungated leg forwards ev verbatim -- see finding 1) */
};                              /* sizeof 0x38 == factory/maker alloc 0x38 (factory @0x140235fdf ecx=0x38 + call 0x14095ca68 @0x140235fe4, stamp 0x48 @0x140235ff3, vt @0x140235ffb-602, zero qwords @+0x10..+0x28 + byte @+0x30, jmp fc3 0x140234fc3 @0x140236029, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0x120]); wire past header = 33B (codec end +0x31, 7B tail slack to 0x38). C sizeof with tail pad = 0x38 (0x30+1 rounded). NOTE: +0x31..+0x37 tail pad is NOT a lane -- do NOT cite sizeof 0x38 as wire size (33B). */
/* session336: C2S 0x49 set_wind_direction JT-series close-out
   (s248 survey close stands; host case @0x1408588bb + factory
   @0x140235bc7 were boundary-only until now; factory body was
   head-walked s225 session225_imm49_factorywin.txt, re-walked
   COMPLETE this session). Prior rows stand verbatim: SYMBOLS-F:561
   (factory label, s225) + SYMBOLS-F:433 (shared single-i32 codec,
   s192) + SYMBOLS-A:1080 (S2C 0x89 codec ADDENDUM57) +
   SYMBOLS-E:819/:820 (S2C maker/vt) -- this session mints ONLY
   F-owned rows (host case label + C2S codec _f addendum) + this
   check-only mirror; NO correction to A/E prior rows.
   Verified this session (session336_pe_out.txt + objdump):
   - C2S factory @0x140235bc7: ecx=0x18 immediate @0x140235bc7 +
     call 0x14095ca68 @0x140235bcc, rsi=rax, batch slot
     [rbp+0x98] @0x140235bd4, stamp 0x49 @0x140235bdb, vt
     0x140ba6150 @0x140235be3-ea, dword seed [obj+0x10]=r14d
     @0x140235bed, slot0 vcall @0x140235bfa, jmp fce-append
     0x140234fce @0x140235bfd (slot0 vcall @0x140234fcc + shared
     append @0x140234fce grow 0x1408e2260 @0x140234fec div
     @0x140235006 -- session336_append.txt; SAME fce leg as
     0x44-0x48 cluster s331-335, contrast 0x41 fc3 leg -- do NOT
     generalise). Owner .pdata 0x140234dd0-0x140236ec8 pefile.
     Factory-JT idx72 -> 0x140235bc7 (base 0x140236d08).
   - vt 0x140ba6150 COL 0x140bdf058 TD RVA 0xcc9ba0 -> TD
     0x140cc9ba0 .?AUc_client_to_server_request_set_wind_direction@@
     slot0 0x14021de90 (NO .pdata owner pefile -- gap entry,
     prev 0x14021dc70-0x14021de8d / next 0x14021e380; E8=0/E9=0/
     qword=38 census incl @vt). slot1-5 ASCII tail -- single-
     entry truncated vtable, do NOT walk slot1+ as codec.
   - Codec 0x14021de90 (session336_ser21de90.txt complete body
     @0x14021de90-0x14021dec7, rets @0x14021deb3/@0x14021dec7,
     int3 pad @0x14021dec8-cf): single i32 lane @+0x10 (guard
     rem>=4 jb ret-silent-skip @0x14021de90-97 on short stream;
     read [buf]->ev+0x10 @0x14021dea6, write ev+0x10->[buf]
     @0x14021debc; cursor+=4/rem-=4 both arms). Wire past
     header = 4B. Object end +0x14; alloc 0x18 gives 4B tail
     slack (+0x14..+0x18) -- alloc is NOT the wire size.
   - S2C 0x89 twin (vt 0x140b4e500, slot0 SAME 0x14021de90
     qword=38) shares the codec BODY but is a DIFFERENT
     class/subtype/maker: maker 0x14022e5d0 (.pdata
     0x14022e5d0-0x14022e664, E8=1 sole @0x14085893f this case)
     alloc 0x18 stamp 0x89 @0x14022e5f7 vt 0x140b4e500, dead
     zero dword @+0x10 @0x14022e60b overwritten by movss xmm6
     @0x14022e60e; factory @0x14022a24d (alloc 0x18 @0x14022a239,
     [obj+0x10]=r14d @0x14022a25f). Receiver (S2C JT base
     0x1408682bc idx136/wire-0x89 -> 0x140863748, walked head
     session336_s2c89_recv.txt): movss [ev+0x10]->xmm2
     @0x14086374f + call sibling apply 0x1402c39f0 @0x140863757
     storing [agg+0xa8]<-xmm2 @0x1402c3a04 (agg=lea[r13+0xccea8]
     @0x140863748) -- the SAME store s308 sighted head-only.
     Full apply body NOT minted this session (head+store
     sighted; qword-tail broadcast windowed only). S2C wire
     0x49 reveal_tile (vt 0x140b10088 slot0 0x14021fde0) and
     S2C 0x8a stepping (vt 0x140b8cbd8 slot0 0x140220640) are
     DIFFERENT classes -- do not merge.
   Host case @0x1408588bb (session336_host49_clean.txt complete,
   41 lines @0x1408588bb-0x140858967; adjacent 0x4a @0x14085880b
   precedes / 0x4b @0x14085896c follows -- boundary only):
   STANDARD ADMIN GATE at head: call 0x140296910 @0x1408588bb,
   cmpb $0,0x32(%rax) @0x1408588c0 je fan-out @0x1408588d5
   @0x1408588c4 (singleton+0x32==0 -> proceeds); else cmpb
   $0,0xa2(%r12) @0x1408588c6 je drop 0x14085d772 @0x1408588cf
   (r12=sender peer per dispatcher head 0x14023f610
   @0x140855edd; NOT admin -> whole case dropped). Fan-out:
   pair-walk [rdi+0x1c0] scratch [rbp+0x370]/[rbp+0xc80] (empty
   je 0x14085d772 @0x140858910 BEFORE any maker call); per-peer
   queue [[peer]+0x108]+0x18 @0x14085892f-936; xmm1=[ev+0x10]
   @0x14085893a (sole ev read, own grep %rsi=1) -> maker
   0x14022e5d0 @0x14085893f per peer incl sender (NO self-skip
   sighted); exit jmp 0x14085d772 @0x140858967. ZERO
   0x1401e7ce0/0x1401e7d70/0x1402bca30 in case (own grep=0).
   Envelope %r13 grep=0; %r12 grep=1 (gate read only);
   [peer+0xa0] never tested (queue derivation only). Contrast
   0x4a @0x14085880b (SAME gated fan-out template, edx byte ->
   maker 0x14022e530 stepping -- head walked this session
   session336 wide dump, body NOT a finding) and 0x48 s335
   (dual-leg overwrite -- 0x49 is single-leg gated pass-through).
   Check-only mirror only; delete before real header merge if
   the name would collide. */
typedef struct pw_f_c2s_set_wind_direction_s336_note {
    void* vtable;               /* +0x00 vt 0x140ba6150 (COL 0x140bdf058 TD RVA 0xcc9ba0 -> TD 0x140cc9ba0 .?AUc_client_to_server_request_set_wind_direction@@ pefile this session; slot0 0x14021de90 SHARED 38-home single-i32 codec qword=38 -- CONFLICTS.md:497 stands) */
    uint64_t subtype;           /* +0x08: 0x49 (73) */
    float f10;                  /* +0x10: factory dword seed [obj+0x10]=r14d @0x140235bed; codec lane read @0x14021dea6/write @0x14021debc; host fan-out movss xmm1=[ev+0x10] @0x14085893a -> maker 0x14022e5d0 -> S2C 0x89 -> receiver [agg+0xa8] @0x1402c3a04. NO finite gate anywhere on this lane (own grep=0). */
};                              /* sizeof 0x18 == factory/maker alloc 0x18 (factory @0x140235bc7 ecx=0x18 + call 0x14095ca68 @0x140235bcc, stamp 0x49 @0x140235bdb, vt 0x140ba6150 @0x140235be3-ea, dword seed [obj+0x10]=r14d @0x140235bed, slot0 vcall @0x140235bfa, jmp fce-append 0x140234fce @0x140235bfd, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0x98] @0x140235bd4); wire past header = 4B (codec end +0x14, 4B tail slack to 0x18). NOTE: +0x14..+0x17 tail pad is NOT a lane -- do NOT cite sizeof 0x18 as wire size (4B). */
/* session337: C2S 0x4a set_wind_direction_stepping JT-series close-out
   (s248 survey close stands; host case @0x14085880b + factory
   @0x140235b8c were boundary-only until now; factory body was
   head-sighted s336 only, walked COMPLETE this session). Prior
   rows stand verbatim: SYMBOLS-F:452 (s193 shared bool codec) +
   SYMBOLS-F:704/:892/:895/:898/:937/:939 (sibling-home _f
   addenda) + SYMBOLS-A:1082 (S2C 0x8a codec ADDENDUM58) +
   SYMBOLS-A:1083 (S2C 0x8a receiver leg) + SYMBOLS-E:204
   (C2S vt data) + SYMBOLS-E:817/:818 (S2C maker/vt) -- this
   session mints ONLY F-owned rows (host case label + C2S codec
   _f addendum) + this check-only mirror; NO correction to
   prior A/E rows.
   Verified this session (session337_pe_out.txt + objdump):
   - C2S factory @0x140235b8c: ecx=0x18 immediate @0x140235b8c +
     call 0x14095ca68 @0x140235b91, rsi=rax, batch slot
     [rbp+0x90] @0x140235b99, stamp 0x4a @0x140235ba0, vt
     0x140b75778 @0x140235ba8-af, byte seed [obj+0x10]=0
     @0x140235bb2, slot0 vcall @0x140235bbf, jmp fce-append
     0x140234fce @0x140235bc2 (slot0 vcall @0x140234fcc + shared
     append @0x140234fce grow 0x1408e2260 @0x140234fec div
     @0x140235006 -- session337_append.txt; SAME fce leg as
     0x49 s336, contrast 0x41 fc3 leg -- do NOT generalise).
     Owner .pdata 0x140234dd0-0x140236ec8 pefile.
     Factory-JT idx73 -> 0x140235b8c (base 0x140236d08).
   - vt 0x140b75778 COL 0x140bc52e0 TD RVA 0xce49d0 -> TD
     0x140ce49d0 .?AUc_client_to_server_request_set_wind_direction_stepping@@
     slot0 0x140220640 (NO .pdata owner pefile -- gap entry,
     prev 0x1402202a0-0x1402202fc / next 0x1402206a0; E8=0/E9=0/
     qword=13 census incl @vt). slot1-5 ASCII/zero tail --
     single-entry truncated vtable, do NOT walk slot1+ as codec.
   - Codec 0x140220640 (session337_ser220640.txt complete body
     @0x140220640-0x14022069d, rets @0x140220678/@0x14022069d,
     int3 pad @0x14022069e-9f): single bool lane @+0x10
     (==1-normalised both arms: read rem>=1 guard jb
     ret-silent-skip @0x140220652-56, byte read @0x14022065c,
     sete-store @0x140220675; write rem>=1 guard @0x140220679-7d,
     byte write @0x140220683, sete store-back @0x14022069a).
     Wire past header = 1B. Object end +0x11; alloc 0x18 gives
     7B tail slack (+0x11..+0x18) -- alloc is NOT the wire size.
   - S2C 0x8a twin (vt 0x140b8cbd8 COL 0x140bde498 TD RVA
     0xcd1240 -> TD 0x140cd1240
     .?AUc_server_to_client_event_set_wind_direction_stepping@@
     slot0 SAME 0x140220640 qword=13) shares the codec BODY but
     is a DIFFERENT class/subtype/maker: maker 0x14022e530
     (.pdata 0x14022e530-0x14022e5c1, E8=1 sole @0x14085888e
     this case) alloc 0x18 stamp 0x8a @0x14022e557 vt
     0x140b8cbd8, dead zero byte @+0x10 @0x14022e569 overwritten
     by bl @0x14022e56d; factory @0x14022a212 (alloc 0x18
     @0x14022a1fe, [obj+0x10]=0 @0x14022a224). Receiver (S2C JT
     base 0x1408682bc idx137/wire-0x8a -> 0x140863730, walked
     session337_s2c8a_recv.txt): cmpb $0,0x10(%rax) sete %dl
     @0x140863730-34 (INVERTED ==0 norm -- dl=(byte==0)) +
     lea rcx,[r13+0xce600] @0x140863737 + call 0x1406949b0
     @0x14086373e (FULL callee walked session337_receiver_apply.txt:
     alloc 0x10 @0x1406949c0, vt overwrite base 0x140b13308 ->
     derived 0x140b76400 set_override_wind_direction,
     bl->[rax+8] @0x1406949e3, jmp enqueue 0x140236ed0
     @0x1406949f6; SYMBOLS-A:1083 stands). S2C wire 0x4a
     purchase_island (vt 0x140aefce8 slot0 0x14021fde0) is a
     DIFFERENT class -- do not merge.
   Host case @0x14085880b (session337_host4a_clean.txt complete,
   8 calls own grep @0x14085880b-0x1408588b6; adjacent 0x32
   @0x14085875a precedes / 0x49 @0x1408588bb follows -- boundary
   only): STANDARD ADMIN GATE at head: call 0x140296910
   @0x14085880b, cmpb $0,0x32(%rax) @0x140858810 je fan-out
   @0x140858825 @0x140858814 (singleton+0x32==0 -> proceeds);
   else cmpb $0,0xa2(%r12) @0x140858816 je drop 0x14085d772
   @0x14085881f (r12=sender peer per dispatcher head
   0x14023f610 @0x140855edd; NOT admin -> whole case dropped).
   Fan-out: pair-walk [rdi+0x1c0] scratch [rbp+0x360]/[rbp+0xc70]
   (empty je 0x14085d772 @0x140858860 BEFORE any maker call);
   per-peer queue [[peer]+0x108]+0x18 @0x14085887f-886;
   edx=movzbl [ev+0x10] @0x14085888a (sole ev read, own grep
   %rsi=1) -> maker 0x14022e530 @0x14085888e per peer incl
   sender (NO self-skip sighted); exit jmp 0x14085d772
   @0x1408588b6. ZERO 0x1401e7ce0/0x1401e7d70/0x1402bca30 in
   case (own grep=0). Envelope %r13 grep=0; %r12 grep=1 (gate
   read only); [peer+0xa0] never tested (queue derivation
   only). Contrast 0x49 s336 (SAME gated fan-out template,
   float lane -> maker 0x14022e5d0 stepping-subtype 0x89 --
   0x4a differs by bool lane + maker + codec) and 0x2c s310 /
   0x32 s311 (same gated bool template, different names/
   makers/stamps/slots).
   Check-only mirror only; delete before real header merge if
   the name would collide. */
typedef struct pw_f_c2s_set_wind_direction_stepping_s337_note {
    void* vtable;               /* +0x00 vt 0x140b75778 (COL 0x140bc52e0 TD RVA 0xce49d0 -> TD 0x140ce49d0 .?AUc_client_to_server_request_set_wind_direction_stepping@@ pefile this session; slot0 0x140220640 SHARED 13-home bool codec qword=13 -- CONFLICTS.md:507 stands) */
    uint64_t subtype;           /* +0x08: 0x4a (74) */
    uint8_t f10;                /* +0x10 bool lane: factory byte seed 0 @0x140235bb2; codec ==1-norm lane read @0x140220675/write @0x140220683; host fan-out edx=movzbl [ev+0x10] @0x14085888a -> maker 0x14022e530 -> S2C 0x8a -> receiver inverted sete @0x140863730-34 -> callee 0x1406949b0 [rax+8]. NO finite/gate beyond admin pair (own grep=0). */
};                              /* sizeof 0x18 == factory/maker alloc 0x18 (factory @0x140235b8c ecx=0x18 + call 0x14095ca68 @0x140235b91, stamp 0x4a @0x140235ba0, vt 0x140b75778 @0x140235ba8-af, byte seed [obj+0x10]=0 @0x140235bb2, slot0 vcall @0x140235bbf, jmp fce-append 0x140234fce @0x140235bc2, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0x90] @0x140235b99); wire past header = 1B (codec end +0x11, 7B tail slack to 0x18). NOTE: +0x11..+0x17 tail pad is NOT a lane -- do NOT cite sizeof 0x18 as wire size (1B). */
/* session338: C2S 0x4b set_daylight_hours JT-series close-out
   (s248 survey close stands; host case @0x14085896c + factory
   @0x140235c02 were boundary-only until now; factory body was
   boundary-sighted s337 only, walked COMPLETE this session).
   Prior rows stand verbatim: SYMBOLS-F:433 (s192 shared dword
   codec) + SYMBOLS-F:948-line s336 0x49 home addendum +
   SYMBOLS-A:1086 (S2C 0x8c codec ADDENDUM60) + SYMBOLS-A:1087
   (S2C 0x8c receiver leg) + SYMBOLS-E:758/:761 (S2C maker/vt) +
   SYMBOLS-I:462 (adopts E verbatim) + SYMBOLS-F:566 (s2c
   set_map_label wire-0x4b collision) -- this session mints
   ONLY F-owned rows (host case label + C2S codec _f addendum)
   + this check-only mirror; NO correction to prior A/E/I rows.
   Verified this session (session338_pe_out.txt +
   session338_pe2_out.txt + objdump):
   - C2S factory @0x140235c02: ecx=0x18 immediate @0x140235c02 +
     call 0x14095ca68 @0x140235c07, rsi=rax, batch slot
     [rbp+0xa0] @0x140235c0f, stamp 0x4b @0x140235c16, vt
     0x140ba36f8 @0x140235c1e-25, dword seed [obj+0x10]=r14d
     @0x140235c28, slot0 vcall @0x140235c35, jmp fce-append
     0x140234fce @0x140235c38 (slot0 vcall @0x140234fcc + shared
     append @0x140234fce grow 0x1408e2260 @0x140234fec div
     @0x140235006 -- session338_append.txt; SAME fce leg as
     0x49 s336, contrast 0x41 fc3 leg -- do NOT generalise).
     Owner .pdata 0x140234dd0-0x140236ec8 pefile.
     Factory-JT idx74 -> 0x140235c02 (base 0x140236d08).
   - vt 0x140ba36f8 COL 0x140becad8 TD RVA 0xcdc290 -> TD
     0x140cdc290
     .?AUc_client_to_server_request_set_daylight_hours@@
     slot0 0x14021de90 (NO .pdata owner pefile -- gap entry,
     prev 0x14021dc70-0x14021de8d / next 0x14021e380; E8=0/E9=0/
     qword=38 census incl @vt). slot1-5 ASCII/zero tail --
     single-entry truncated vtable, do NOT walk slot1+ as codec.
   - Codec 0x14021de90 (session338_ser21de90.txt complete body
     @0x14021de90-0x14021dec7, rets @0x14021deb3/@0x14021dec7,
     int3 pad @0x14021dec8-cf): single dword lane @+0x10
     (guard rem>=4 jb ret-silent-skip @0x14021de90-97; read
     dword @0x14021dea3 store @0x14021dea6 cursor+=4/rem-=4;
     write dword @0x14021deb4 store @0x14021debc cursor+=4/
     rem-=4). Wire past header = 4B. Object end +0x14;
     alloc 0x18 gives 4B tail slack (+0x14..+0x18) -- alloc
     is NOT the wire size.
   - S2C 0x8c twin (vt 0x140b6d2d8 COL 0x140be3980 TD RVA
     0xccbe30 -> TD 0x140ccbe30
     .?AUc_server_to_client_event_set_daylight_hours@@
     slot0 SAME 0x14021de90 qword=38) shares the codec BODY
     but is a DIFFERENT class/subtype/maker: maker 0x14022e730
     (.pdata 0x14022e730-0x14022e7c1, E8=1 sole @0x1408589ed
     this case) alloc 0x18 stamp 0x8c @0x14022e756 vt
     0x140b6d2d8, dead zero dword @+0x10 @0x14022e76a
     overwritten by ebx @0x14022e76d; factory @0x14022a2c5
     (alloc 0x18 @0x14022a2b1, [obj+0x10]=r14d @0x14022a2d7).
     Receiver (S2C JT base 0x1408682bc idx139/wire-0x8c ->
     0x140863761, walked session338_s2c8c_recv.txt): mov
     ebx,[rax+0x10] @0x140863761 + call 0x140296910
     @0x140863764 + mov [rax],ebx @0x140863769 (singleton
     dword store) + lea rcx,[r13+0x16838] @0x14086376b +
     call 0x1405e3f80 @0x140863772 (head sighted
     session338_recv_apply.txt: .pdata 0x1405e3f80-0x1405e4860,
     E8=4 census incl @0x140863772 -- FULL body NOT walked;
     SYMBOLS-A:1087 stands). S2C wire 0x4b set_map_label
     (vt 0x140b8aa90 slot0 0x140220d70, alloc 0x28) is a
     DIFFERENT class -- do not merge (SYMBOLS-F:566 stands).
   Host case @0x14085896c (session338_host4b_clean.txt complete,
   8 calls own grep @0x14085896c-0x140858a15; adjacent 0x49
   exit @0x140858967 precedes / following 0x33-family head
   @0x140858a1a follows -- boundary only): STANDARD ADMIN
   GATE at head: call 0x140296910 @0x14085896c,
   cmpb $0,0x32(%rax) @0x140858971 je fan-out @0x140858986
   @0x140858975 (singleton+0x32==0 -> proceeds); else
   cmpb $0,0xa2(%r12) @0x140858977 je drop 0x14085d772
   @0x140858980 (r12=sender peer per dispatcher head
   0x14023f610 @0x140855edd; NOT admin -> whole case
   dropped). Fan-out: pair-walk [rdi+0x1c0] scratch
   [rbp+0x380]/[rbp+0xc90] (empty je 0x14085d772
   @0x1408589c1 BEFORE any maker call); per-peer queue
   [[peer]+0x108]+0x18 @0x1408589dc-9e6; edx=mov [ev+0x10]
   @0x1408589ea (sole ev read, own grep %rsi=1) -> maker
   0x14022e730 @0x1408589ed per peer incl sender (NO
   self-skip sighted); exit jmp 0x14085d772 @0x140858a15.
   ZERO 0x1401e7ce0/0x1401e7d70/0x1402bca30 in
   case (own grep=0). Envelope %r13 grep=0; %r12 grep=1
   (gate read only); [peer+0xa0] never tested (queue
   derivation only). Contrast 0x49 s336 (SAME gated fan-out
   template AND same codec body -- 0x4b differs by name/
   maker/subtype) and 0x4a s337 (same template, bool lane
   + bool codec).
   Check-only mirror only; delete before real header merge if
   the name would collide. */
typedef struct pw_f_c2s_set_daylight_hours_s338_note {
    void* vtable;               /* +0x00 vt 0x140ba36f8 (COL 0x140becad8 TD RVA 0xcdc290 -> TD 0x140cdc290 .?AUc_client_to_server_request_set_daylight_hours@@ pefile this session; slot0 0x14021de90 SHARED 38-home single-i32 codec qword=38 -- CONFLICTS.md:497 stands) */
    uint64_t subtype;           /* +0x08: 0x4b (75) */
    int32_t f10;                /* +0x10 dword lane: factory dword seed r14d @0x140235c28; codec rem>=4 guard @0x14021de90-97, read @0x14021dea3/write @0x14021deb4; host fan-out edx=mov [ev+0x10] @0x1408589ea -> maker 0x14022e730 -> S2C 0x8c -> receiver singleton store @0x140863769 + callee 0x1405e3f80. NO finite/gate beyond admin pair (own grep=0). */
};                              /* sizeof 0x18 == factory/maker alloc 0x18 (factory @0x140235c02 ecx=0x18 + call 0x14095ca68 @0x140235c07, stamp 0x4b @0x140235c16, vt 0x140ba36f8 @0x140235c1e-25, dword seed [obj+0x10]=r14d @0x140235c28, slot0 vcall @0x140235c35, jmp fce-append 0x140234fce @0x140235c38, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0xa0] @0x140235c0f); wire past header = 4B (codec end +0x14, 4B tail slack to 0x18). NOTE: +0x14..+0x17 tail pad is NOT a lane -- do NOT cite sizeof 0x18 as wire size (4B). */

/* session339: C2S 0x4c sync_item_slot JT-series close-out
   (s248 survey close stands; host case @0x14085a9b2 + factory
   @0x14023620b were boundary-only until now; factory body was
   boundary-sighted s338 only, walked COMPLETE this session).
   Prior rows stand verbatim: SYMBOLS-A:65 (host dispatcher
   0x140855e20 inventory, admin-gate pattern list -- note it
   lists 0x49-0x4b gated, 0x4c absent, consistent with this
   session's ungated read) + SYMBOLS-E/I type76 rows for the
   C2S codec (CONFLICTS.md:592 stands, no settlement) + S2C
   0x26 inventory rows where present -- this session mints
   ONLY F-owned rows (host case label + C2S codec _f addendum)
   + this check-only mirror; NO correction to prior A/E/I rows.
   Verified this session (session339_pe_out.txt +
   session339_pe2_out.txt + objdump):
   - C2S factory @0x14023620b: ecx=0x38 immediate @0x14023620b +
     call 0x14095ca68 @0x140236210, rsi=rax, batch slot
     [rbp+0x168] @0x140236218, stamp 0x4c @0x14023621f, vt
     0x140b60168 @0x140236227, seeds qword r14 @+0x10
     @0x140236231 (dead) / qword r14 @+0x1c @0x140236235
     (dead) / dword 0xffffff00 @+0x24 @0x140236239 / byte
     0xff @+0x28 @0x140236240 / dword r14d @+0x2c
     @0x140236244 / byte 0 @+0x30 @0x140236248 / dword
     r14d @+0x18 @0x14023624c, jmp fc3-append-leg
     0x140234fc3 @0x140236250 (slot0 vcall @0x140234fcc +
     shared append @0x140234fce grow 0x1408e2260
     @0x140234fec div @0x140235006 -- session339_append.txt;
     SAME fc3 leg as 0x41 s328, contrast 0x4b fce leg s338
     -- do NOT generalise).
     Owner .pdata 0x140234dd0-0x140236ec8 pefile.
     Factory-JT idx75 -> 0x14023620b (base 0x140236d08).
   - vt 0x140b60168 COL 0x140bea268 TD RVA 0xcde590 -> TD
     0x140cde590
     .?AUc_client_to_server_request_sync_item_slot@@
     slot0 0x140233940 (NO .pdata owner pefile -- gap entry,
     prev 0x1402325e0-0x140232679 / next 0x1402339b0-0x140233a6d;
     E8=0/E9=0/qword=1 census incl @vt). slot1-5 ASCII tail --
     single-entry truncated vtable, do NOT walk slot1+ as codec.
   - Codec 0x140233940 (session339_ser233940.txt complete head
     @0x140233940-0x1402339a6 + tail-jmp @0x1402339a6): lane1
     dword @+0x10 (guard rem>=4 jb tail @0x14023394c-4f; read
     @0x140233951-57 / write @0x140233962-6a cursor+=4/rem-=4
     @0x14023396c-70); lane2 dword @+0x14 (guard @0x140233975-7b
     jb tail; read @0x140233983-89 / write @0x14023398f-97
     cursor @0x140233999-9e); EITHER short-stream jb ->
     tail @0x1402339a2: lea rcx=[ev+0x18] + jmp 0x14021d3f0
     (TAIL-JMP, no return). Shared block 0x14021d3f0
     (session339_strser21d3f0_full.txt @0x14021d3f0-0x14021d5c6):
     3 dwords @field+0x18/+0x1c/+0x20 (rem>=4 guards
     @0x14021d403/0x14021d444/0x14021d47f) + ==1 bool
     @field+0x24 @0x14021d4ad-f9 + dword @field+0x25
     @0x14021d51a (UNALIGNED store) + dword @field+0x2c
     @0x14021d541-66 + ==1 bool @field+0x30 @0x14021d56d-c6.
     Wire past header from this codec = 30B (cursor count:
     4+4 lanes + 12 three-dwords + 1 bool@+0x24 + 4 dword
     @+0x25 + 4 dword@+0x2c + 1 bool@+0x30 = 30B). Object
     end = +0x31 (bool@+0x30 is 1B); alloc 0x38 gives 7B
     tail slack (+0x31..+0x38) -- alloc is NOT the wire size.
     Memory gap: block dword@rcx+0xd (field+0x25, 4B to
     +0x29) then dword@rcx+0x14 (field+0x2c): bytes
     +0x29..+0x2b are codec-untouched (memory-only gap, no
     wire bytes) -- mirror models it as an explicit gap
     field; do NOT invent a lane there.
   - S2C 0x26 twin (vt 0x140b76548 COL 0x140bde9a0 TD RVA
     0xccb560 -> TD 0x140ccb560
     .?AUc_server_to_client_event_set_inventory_item@@
     slot0 0x140225020 TRUE .pdata 0x140225020-0x1402250f4,
     E8=0/E9=0/qword=1) is a NEAR-CLONE of the C2S codec,
     NOT the same body: lanes 1-2 identical, then CALL
     0x14021d3f0 @0x14022508a (call-form, returns) + trailing
     ==1 bool @+0x34 @0x14022508f-eb (session339_ser225020.txt).
     S2C wire = 31B past header (30B shared + 1B bool@+0x34),
     end +0x35, alloc 0x38 (3B slack). Maker 0x14022fe80
     (.pdata 0x14022fe80-0x14022ff6d, E8=7 census incl
     @0x14085aa1d this case) alloc 0x38 stamp 0x26
     @0x14022feb0 vt 0x140b76548, dead zero/sentinel seeds
     @0x14022fec4-ee5 overwritten, ebx->[obj+0x10]
     @0x14022fee9, edi->[obj+0x14] @0x14022feed, block copy
     [rsi]->[obj+0x18] @0x14022fef1-ff07, byte [rsp+0x60] ->
     [obj+0x34] @0x14022ff0b-10 (the S2C-only bool lane);
     factory @0x14022ac0f (alloc 0x38 @0x14022abfb, byte 0
     @+0x34 @0x14022ac40). Receiver (S2C JT base 0x1408682bc
     idx37/wire-0x26 -> 0x140864600, head walked
     session339_s2c26_recv.txt): lea rdx=[rax+0x18]
     @0x140864600 + movzbl [rax+0x34]->[rsp+0x40] @0x140864621-25
     + [r12+0x14]->[rsp+0x30] @0x14086462e-33 +
     [r12+0x10]->[rsp+0x28] @0x140864637-3c + call 0x140782f80
     @0x140864648 (head sighted session339_recv_apply.txt:
     E8=4 census incl @0x140864648 -- FULL body NOT walked).
     S2C wire 0x4c remove_map_label (vt 0x140b1eb78 slot0
     0x14021de90, alloc 0x18) and C2S wire 0x26 spawn_creature
     (vt 0x140b9e600 slot0 0x1402325e0, alloc 0x98) are
     DIFFERENT classes -- do not merge (stamp censuses walked
     this session).
   Host case @0x14085a9b2 (session339_host4c_clean.txt complete,
   7 calls own grep @0x14085a9b2-0x14085aa45; adjacent 0x46
   exit @0x14085a9ad precedes / following 0x4d head
   @0x14085aa4a follows -- boundary only): UNGATED pair-walk
   at head -- NO 0x140296910 call (own grep=0; first insn is
   lea pair-walk @0x14085a9b2). Pair-walk [rdi+0x1c0] scratch
   [rbp+0x4c0]/[rbp+0xdd0] (empty je 0x14085d772
   @0x14085a9ed BEFORE any maker call); per-peer queue
   [[peer]+0x108]+0x18 @0x14085a9ff-aa09; lanes edx=[ev+0x10]
   @0x14085aa1a, r8d=[ev+0x14] @0x14085aa16, r9=lea [ev+0x18]
   @0x14085aa12 (by-pointer block), [rsp+0x20]=0 byte
   @0x14085aa0d -> maker 0x14022fe80 @0x14085aa1d per peer
   incl sender (NO self-skip sighted); exit jmp 0x14085d772
   @0x14085aa45. ZERO 0x1401e7ce0/0x1401e7d70/0x1402bca30 in
   case (own grep=0). Envelope %r13 grep=0; %r12 grep=0
   (sender never read -- dispatcher resolved it @0x140855ee2
   but this case never touches it); %rsi grep=3 (the three
   lane reads); [peer+0xa0] never tested (queue derivation
   only). Contrast 0x4b s338 (GATED head + single-dword lane)
   and 0x49 s336 (gated + shared dword codec): 0x4c is the
   UNGATED inventory-sync twin with a near-clone codec pair.
   Check-only mirror only; delete before real header merge if
   the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_sync_item_slot_s339_note {
    void* vtable;               /* +0x00 vt 0x140b60168 (COL 0x140bea268 TD RVA 0xcde590 -> TD 0x140cde590 .?AUc_client_to_server_request_sync_item_slot@@ pefile this session; slot0 0x140233940 NO-.pdata gap codec qword=1 -- CONFLICTS.md:592 stands) */
    uint64_t subtype;           /* +0x08: 0x4c (76) */
    int32_t f10;                /* +0x10 lane1 dword: factory qword seed r14 @0x140236231 (dead); codec guard rem>=4 jb tail @0x14023394c-4f, read @0x140233951-57 / write @0x140233962-6a; host edx=mov [ev+0x10] @0x14085aa1a -> maker 0x14022fe80 ebx store @0x14022fee9. NO finite/gate (own grep=0). */
    int32_t f14;                /* +0x14 lane2 dword: factory covered by qword seed @+0x10; codec guard @0x140233975-7b jb tail, read @0x140233983-89 / write @0x14023398f-97; host r8d=[ev+0x14] @0x14085aa16 -> maker edi store @0x14022feed. */
    int32_t f18;                /* +0x18 block dword0: factory dword seed r14d @0x14023624c (dead); shared-block lane @rcx+0 (rem>=4 guard @0x14021d403) read @0x14021d409-17 / write @0x14021d421-32. Host passes &ev+0x18 by-pointer @0x14085aa12 (maker movups copy @0x14022fef1-04). */
    int32_t f1c;                /* +0x1c block dword1: factory qword seed @+0x1c @0x140236235 (dead); block lane @rcx+4 (guard @0x14021d444) read @0x14021d44a-50 / write @0x14021d45f-6a. */
    int32_t f20;                /* +0x20 block dword2: block lane @rcx+8 (guard @0x14021d47f) read @0x14021d485-87 / write @0x14021d497-9b. Factory NO explicit seed (qword @+0x1c covers +0x1c..+0x23 -- dead). */
    uint8_t f24_bool;           /* +0x24 ==1-normalized bool @rcx+0xc: factory dword 0xffffff00 @0x140236239 (dead on sufficient streams); block sete/store @0x14021d4ad-f9. NOTE ALIGNMENT: next field is UNALIGNED. */
    int32_t f25_dword;          /* +0x25 UNALIGNED dword @rcx+0xd: block store @0x14021d51a -> [r9+0xd] (read arm) / write @0x14021d529-2d. Factory byte 0xff @+0x28 @0x140236240 seeds the SECOND byte of this dword (dead on sufficient streams). Do NOT align-pad this struct. */
    uint8_t gap29_2b[3];           /* +0x29..+0x2b codec-untouched gap (memory-only; no wire lane -- see header comment) */
    int32_t f2c;                /* +0x2c block dword @rcx+0x14: block lane (guard @0x14021d541) read @0x14021d54a-4c / write @0x14021d55b-5f. Factory dword seed r14d @0x140236244 (dead). GAP bytes +0x29..+0x2b are codec-untouched (factory zero-init only) -- recorded, do NOT invent a lane. */
    uint8_t f30_bool;           /* +0x30 ==1-normalized bool @rcx+0x18: factory byte 0 @0x140236248; block sete/store @0x14021d56d-c6. Last C2S wire byte (wire 30B past header, end +0x31). */
};                              /* __attribute__((packed)): sizeof == 0x31 (fields + gap + tail pad modeled explicitly; tail pad +0x31..+0x37 NOT a field -- alloc 0x38 != sizeof by 7B, see check output; alloc 0x38 == factory/maker alloc 0x38 (factory @0x14023620b ecx=0x38 + call 0x14095ca68 @0x140236210, stamp 0x4c @0x14023621f, vt 0x140b60168 @0x140236227, jmp fc3-append-leg 0x140234fc3 @0x140236250, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0x168] @0x140236218); wire past header = 30B (codec end +0x31, 7B tail slack +0x31..+0x38). S2C 0x26 twin adds bool @+0x34 (wire 31B, end +0x35) -- separate mirror NOT minted. NOTE: +0x31..+0x37 tail pad is NOT a lane -- do NOT cite sizeof as wire size. */
/* session340: C2S 0x4d collect_dynamic_item JT-series close-out
   (s248 survey close stands; host case @0x14085aa4a + factory
   @0x140236255 were boundary-only until now; factory body was
   boundary-sighted s339 only, walked COMPLETE this session).
   Prior rows stand verbatim: SYMBOLS-A:65 (host dispatcher
   0x140855e20 inventory, admin-gate pattern list -- note it
   lists 0x49-0x4b gated, 0x4c absent, consistent with s339
   ungated read; 0x4d absent too, but helper-validated -- prior
   SYMBOLS-A row stands, do NOT amend it from here) +
   SYMBOLS-I:592 (helper 0x14078a7d0 collect_dynamic_item_apply_
   via_inv_rings adoptive name -- FULL body walked fresh this
   session, name stands, no settlement) + SYMBOLS-I:1880/:1904
   (type77 serialize_thread control -- F s194 walk stands) +
   SYMBOLS-E:798 (S2C 0x28 maker 0x140230020) + SYMBOLS-E:608
   (S2C 0x27 maker 0x14022ff70) -- this session mints ONLY
   F-owned rows (host case label + C2S codec _f addendum) +
   this check-only mirror; NO correction to prior A/E/I rows.
   Verified this session (session340_pe_out.txt +
   session340_pe2_out.txt + objdump):
   - C2S factory @0x140236255: ecx=0x58 immediate @0x140236255 +
     call 0x14095ca68 @0x14023625a, rsi=rax, batch slot
     [rbp+0x170] @0x140236262, stamp 0x4d @0x140236269, vt
     0x140b63400 @0x140236271, seeds qword r14 @+0x10
     @0x14023627b (dead) / qword r14 @+0x18 @0x14023627f
     (dead) / dword 0xffffff00 @+0x20 @0x140236283 / byte
     0xff @+0x24 @0x14023628a / dword r14d @+0x28
     @0x14023628e / byte 0 @+0x2c @0x140236292 / qword r14
     @+0x30 @0x140236296 (dead) / qword r14 @+0x3c
     @0x14023629a (dead) / dword 0xffffff00 @+0x44
     @0x14023629e / byte 0xff @+0x48 @0x1402362a5 / dword
     r14d @+0x4c @0x1402362a9 / byte 0 @+0x50 @0x1402362ad /
     dword r14d @+0x38 @0x1402362b1, jmp fc3-append-leg
     0x140234fc3 @0x1402362b5 (slot0 vcall @0x140234fcc +
     shared append @0x140234fce grow 0x1408e2260
     @0x140234fec div @0x140235006 -- session340_append.txt;
     SAME fc3 leg as 0x4c s339, contrast 0x4b fce leg s338
     -- do NOT generalise).
     Owner .pdata 0x140234dd0-0x140236ec8 pefile.
     Factory-JT idx76 -> 0x140236255 (base 0x140236d08).
   - vt 0x140b63400 COL 0x140be5f98 TD RVA 0xce4880 -> TD
     0x140ce4880
     .?AUc_client_to_server_request_collect_dynamic_item@@
     slot0 0x1402339b0 (TRUE .pdata 0x1402339b0-0x140233a6d
     pefile this session -- NOT a gap entry, contrast 0x4c
     codec; E8=0/E9=0/qword=1 census incl @vt). slot1-5 ASCII
     tail -- single-entry truncated vtable, do NOT walk slot1+
     as codec.
   - Codec 0x1402339b0 (session340_ser2339b0.txt complete
     @0x1402339b0-0x140233a6d): lane dword @+0x10 (guard rem>=4
     jb sub-block @0x1402339bb -- jb FALLS INTO the sub-block
     call, contrast 0x4c jb-to-tail skip; read @0x1402339c3-c9 /
     write @0x1402339cf-d7 cursor @0x1402339d9-de); sub-block1
     CALL 0x14021d3f0 @0x1402339e6 with rcx=lea [ev+0x14]
     @0x1402339e2 (FIRST item-sub @field +0x14..+0x2d, 22B
     wire (25B span incl. 3B intra-sub gap): 3 dwords +
     ==1 bool + unaligned dword + dword + ==1 bool per
     s339 lane map; inter-lane gap ev+0x2d..+0x2f (3B,
     codec-untouched) before lane f30); lane dword @+0x30 (read-arm
     ecx=0-seeded @0x1402339f5, jb store-zero @0x140233a12
     unconditional -- short-stream stores ZERO here, contrast
     skip-store lanes; write-arm jb tail @0x140233a60);
     lane dword @+0x34 (guard @0x140233a33-39 jb tail); sub-
     block2 TAIL: lea rcx=[ev+0x38] @0x140233a60 + jmp
     0x14021d3f0 @0x140233a68 (TAIL-JMP; SECOND item-sub
     @field +0x38..+0x51). Wire past header = 4 + 22 + 4 + 4
     + 22 = 56B (gaps excluded: sub1-intra 3B +
     inter-lane 3B + sub2-intra 3B = 9B; span
     +0x10..+0x51 = 65B; 65-9=56). Object end = +0x51 (sub2 bool @field+0x50
     is 1B); alloc 0x58 gives 7B tail slack (+0x51..+0x58)
     -- alloc is NOT the wire size.
     Memory gaps inside each sub-block (intra-sub 3B at
     ev+0x25..+0x27 (sub1) / ev+0x45..+0x49 (sub2), plus the
     inter-lane 3B at ev+0x2d..+0x2f between sub1-end and
     lane f30) are codec-untouched (factory zero-init
     only) -- mirror models them explicitly; do NOT invent
     lanes there.
   - S2C reply legs (helper 0x14078a7d0, .pdata
     0x14078a7d0-0x14078ab44, E8=1 sole @0x14085aadb this case;
     FULL body walked session340_helper78a7d0_full.txt):
     on_use_inventory_equipment maker 0x140230020 (stamp 0x28,
     alloc 0x40, conditional [stack+0xa0]!=0); set_inventory_
     item maker 0x14022fe80 (stamp 0x26, alloc 0x38) +
     set_active_inventory_slot maker 0x14022ff70 (stamp 0x27,
     alloc 0x18) unconditional-after-gates at BOTH apply
     exits; local apply 0x1405d4c10 x2 (head walked
     session340_apply5d4c10_head.txt only). All fan-out lanes
     use SERVER-side ids ([elem+0x98]/[peer+0x98]), NOT ev
     lanes -- the helper resolves sender + object first.
     S2C wire 0x4d add_object (vt 0x140b9d320 COL 0x140bf7690
     TD RVA 0xcd6ba8 -> TD 0x140cd6ba8
     .?AUc_server_to_client_event_add_object@@ slot0
     0x14021ffa0, pefile this session) is a DIFFERENT class --
     do not merge (stamp census walked this session).
    Host case @0x14085aa4a (session340_host4d_clean.txt complete,
    1 call own grep @0x14085aa4a-0x14085aae0; adjacent 0x4c exit
    jmp @0x14085aa45 precedes / following 0x4e head
    @0x14085aae5 follows -- boundary only): HELPER-BRIDGE at
    head -- NO 0x140296910 call (own grep=0; first insn is the
    hydrated-block movups @0x14085aa4a). Scratch A [rbp+0xf00]
    = [rax+0x38..+0x4b] movups/movsd + [rax+0x50] dword (0x1cB);
    scratch B [rbp+0xee0] = [rsi+0x14..+0x27] movups/movsd +
    [rsi+0x2c] dword (0x1cB); helper 0x14078a7d0 @0x14085aadb
    with rcx=[r15+0xce190]+0x38, rdx=rdi, r8=r14, r9=lea
    [r15+0xce5d0], stack envelope-u16 [rsp+0x20]=[r13+0x10]
    @0x14085aacb-d0, lanes [rsp+0x28]=[rsi+0x30], [rsp+0x30]=
    [rsi+0x10], [rsp+0x38]=&scratchB, [rsp+0x40]=[rsi+0x34],
    [rsp+0x48]=&scratchA; exit jmp 0x14085d772 @0x14085aae0.
    ZERO 0x1401e7ce0/0x1401e7d70/0x1402bca30 in case (own
    grep=0). Envelope %r13 grep=1 (word ONLY); %r12 grep=0
    (resolved sender never read in case -- sender rides as
    r8=r14 to the helper); %rsi grep=6; %rax grep=7;
    [peer+0xa0] never tested in case (helper tests
    [peer+0x80]==u16 instead). Contrast 0x4c s339 (UNGATED
    pair-walk verbatim fan-out, NO peer/object resolution,
    tail-jmp codec) and 0x4b s338 (GATED head + single-dword
    lane): 0x4d is the HELPER-VALIDATED collect leg -- the
    case itself is ungated, but authority lives in the
    helper's peer-scan + binary-search + type/stack gates.
    Check-only mirror only; delete before real header merge if
    the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_collect_dynamic_item_s340_note {
    void* vtable;               /* +0x00 vt 0x140b63400 (COL 0x140be5f98 TD RVA 0xce4880 -> TD 0x140ce4880 .?AUc_client_to_server_request_collect_dynamic_item@@ pefile this session; slot0 0x1402339b0 TRUE-.pdata 0x1402339b0-0x140233a6d (SYMBOLS-I:1880/:1904 type77 rows stand) */
    uint64_t subtype;           /* +0x08: 0x4d (77) */
    int32_t f10;                /* +0x10 lane dword: factory qword seed r14 @0x14023627b (dead); codec guard rem>=4 jb sub-block @0x1402339bb (jb FALLS INTO sub1 -- contrast 0x4c jb-to-tail), read @0x1402339c3-c9 / write @0x1402339cf-d7. Host [rsp+0x30]=[ev+0x10] @0x14085aabd-c0 -> helper binary-search key [elem+0x98]==[rsp+0x98] @0x14078a8ac. NO finite/gate in case/codec (own grep=0). */
    int32_t b14_f14;            /* +0x14 sub1 dword0 @rcx+0: item-sub CALL @0x1402339e6 (lea [ev+0x14] @0x1402339e2); lane @0x14021d403 guard. Host scratch B built from [rsi+0x14..] @0x14085aa6b-f. */
    int32_t b14_f18;            /* +0x18 sub1 dword1 @rcx+4: factory qword @+0x18 @0x14023627f (dead); lane @0x14021d444 guard. */
    int32_t b14_f1c;            /* +0x1c sub1 dword2 @rcx+8: lane guard @0x14021d47f. */
    uint8_t b14_f20_bool;       /* +0x20 sub1 ==1 bool @rcx+0xc: factory dword 0xffffff00 @0x140236283 (dead on sufficient streams); sete @0x14021d4ad-f9. Next field UNALIGNED. */
    int32_t b14_f21_dword;      /* +0x21 sub1 UNALIGNED dword @rcx+0xd: store @0x14021d51a. Factory byte 0xff @+0x24 @0x14023628a seeds 2nd byte (dead). Do NOT align-pad. */
    uint8_t b14_gap25_27[3];    /* +0x25..+0x27 codec-untouched gap (memory-only; no wire lane -- see header comment; ev+0x29..+0x2b absolute after the +0x14 base shift -- recorded verbatim, do NOT invent a lane) */
    int32_t b14_f28;            /* +0x28 sub1 dword @rcx+0x14: factory dword seed r14d @0x14023628e (dead); lane guard @0x14021d541. */
    uint8_t b14_f2c_bool;       /* +0x2c sub1 ==1 bool @rcx+0x18: factory byte 0 @0x140236292; sete @0x14021d56d-c6. Sub1 wire = 22B (3xdword+bool+dword+dword+bool) spanning ev+0x14..+0x2d (25B span incl. intra-sub 3B gap); ends +0x2d. */
    uint8_t gap2d_2f[3];        /* +0x2d..+0x2f inter-lane gap (codec-untouched: sub1 ends +0x2d, next lane f30 @+0x30; factory qword seed @+0x30 covers +0x30.. only -- this 3B is neither factory-seeded nor codec-touched; memory-only, no wire lane) */
    int32_t f30;                /* +0x30 lane dword: factory qword seed @+0x30 @0x140236296 (dead); read-arm ecx=0-seeded jb store-zero @0x140233a12 (contrast skip-store); write-arm jb tail @0x140233a60. Host [rsp+0x28]=[ev+0x30] @0x14085aac4-c7 -> helper stack count leg. */
    int32_t f34;                /* +0x34 lane dword: codec guard @0x140233a33-39 jb tail, read @0x140233a41-47 / write @0x140233a4d-57. Factory qword @+0x30 covers +0x30..+0x37 (dead). Host [rsp+0x40]=[ev+0x34] @0x14085aaaa-ad -> helper quantity leg. */
    int32_t b38_f38;            /* +0x38 sub2 dword0 @rcx+0: TAIL-JMP @0x140233a68 (lea [ev+0x38] @0x140233a60); lane @0x14021d403 guard. Factory dword seed r14d @+0x38 @0x1402362b1 (dead). Host scratch A tail built from [rax+0x48..] -- rax-side source, derivation NOT walked beyond case. */
    int32_t b38_f3c;            /* +0x3c sub2 dword1 @rcx+4: factory qword @+0x3c @0x14023629a (dead); lane @0x14021d444 guard. */
    int32_t b38_f40;            /* +0x40 sub2 dword2 @rcx+8: lane guard @0x14021d47f. */
    uint8_t b38_f44_bool;       /* +0x44 sub2 ==1 bool @rcx+0xc: factory dword 0xffffff00 @0x14023629e (dead); sete @0x14021d4ad-f9. Next field UNALIGNED. */
    int32_t b38_f45_dword;      /* +0x45 sub2 UNALIGNED dword @rcx+0xd: store @0x14021d51a. Factory byte 0xff @+0x48 @0x1402362a5 seeds 2nd byte (dead). Do NOT align-pad. */
    uint8_t b38_gap49_4b[3];    /* +0x49..+0x4b codec-untouched gap (memory-only; ev+0x45..+0x47 relative-shift note in header -- recorded verbatim) */
    int32_t b38_f4c;            /* +0x4c sub2 dword @rcx+0x14: factory dword seed r14d @0x1402362a9 (dead); lane guard @0x14021d541. */
    uint8_t b38_f50_bool;       /* +0x50 sub2 ==1 bool @rcx+0x18: factory byte 0 @0x1402362ad; sete @0x14021d56d-c6. Last C2S wire byte (wire 56B past header, end +0x51). */
};                              /* __attribute__((packed)): sizeof == 0x51 (fields + gaps modeled explicitly; tail pad +0x51..+0x57 NOT a field -- alloc 0x58 != sizeof by 7B, see check output; alloc 0x58 == factory alloc 0x58 (factory @0x140236255 ecx=0x58 + call 0x14095ca68 @0x14023625a, stamp 0x4d @0x140236269, vt 0x140b63400 @0x140236271, jmp fc3-append-leg 0x140234fc3 @0x1402362b5, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0x170] @0x140236262); wire past header = 56B (codec end +0x51, 7B tail slack +0x51..+0x58; inter-lane gap ev+0x2d..+0x2f modeled as gap2d_2f). NOTE: each sub-block gap is 3B codec-untouched (sub1 ev+0x25..+0x27 rel. to +0x14 base at ev+0x21..+0x27 spans -- see field comments -- do NOT cite a wire lane there. */
/* NOTE on gap offsets (recorded verbatim from codec lane map): sub1 base = ev+0x14, so its three dwords land at ev+0x14/+0x18/+0x1c, bool at ev+0x20, unaligned dword at ev+0x21 (to ev+0x25), gap ev+0x25..+0x27, dword ev+0x28, bool ev+0x2c. Sub2 base = ev+0x38: dwords ev+0x38/+0x3c/+0x40, bool ev+0x44, unaligned dword ev+0x45 (to ev+0x49), gap ev+0x49..+0x4b, dword ev+0x4c, bool ev+0x50. The check TU below carries gap fields named b14_gap25_27 (ev+0x25..+0x27) and b38_gap49_4b (ev+0x49..+0x4b) to match the packed offsets exactly. */
static inline void pw_f_s340_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session341: C2S 0x4e discard_inventory_item JT-series close-out
   (s248 survey close stands; host case @0x14085aae5 + factory
   @0x1402362ba were boundary-only until now; factory body was
   boundary-sighted s339/s340 only, walked COMPLETE this session).
   Prior rows stand verbatim: SYMBOLS-A:65 (host dispatcher
   0x140855e20 inventory, admin-gate pattern list -- note it
   lists 0x49-0x4b gated, 0x4c absent, consistent with s339
   ungated read; 0x4e absent too, but helper-validated -- prior
   SYMBOLS-A row stands, do NOT amend it from here) +
   SYMBOLS-I:593 (helper 0x14078ab50 discard_inventory_item_apply_
   via_inv_rings adopts F s126 name -- FULL body walked fresh this
   session, name stands, no settlement) + SYMBOLS-F:908 (case36
   host label characterizing the 0x36 helper leg -- stands) +
   SYMBOLS-E:798 (S2C 0x28 maker 0x140230020) + SYMBOLS-E:608
   (S2C 0x27 maker 0x14022ff70, NOT used on this leg) +
   SYMBOLS-A:840 (matrix transfer 0x140188bb0 net_stream_transfer_
   matrix80 -- CONFLICTS.md:219 row stands without settlement) --
   this session mints ONLY F-owned rows (host case label + C2S
   codec _f addendum) + this check-only mirror; NO correction to
   prior A/E/F/I rows.
   Verified this session (session341_pe_out.txt +
   session341_pe2_out.txt + session341_pe3_out.txt + objdump):
   - C2S factory @0x1402362ba: ecx=0xc8 immediate @0x1402362ba +
     call 0x14095ca68 @0x1402362bf, rsi=rax, batch slot
     [rbp+0x178] @0x1402362c7, stamp 0x4e @0x1402362ce, vt
     0x140ba7028 @0x1402362d6, seeds qword r14 @+0x10
     @0x1402362e0 (dead) / qword r14 @+0x18 @0x1402362e4
     (dead) / dword 0xffffff00 @+0x20 @0x1402362e8 / byte
     0xff @+0x24 @0x1402362ef / dword r14d @+0x28
     @0x1402362f3 / byte 0 @+0x2c @0x1402362f7 / dword r14d
     @+0x30 @0x1402362fb / qword 0x3ff0000000000000 (1.0)
     @+0x38 @0x1402362ff-09 / @+0x60 @0x14023631d / @+0x88
     @0x140236334 / @+0xb0 @0x140236357 (matrix diagonal-1.0
     seeds interleaved with qword r14 zeros @+0x40/@+0x48/
     @+0x50/@+0x58/@+0x68/@+0x70/@+0x78/@+0x80/@+0x90/@+0x98/
     @+0xa0/@+0xa8/@+0xb8) / dword r14d @+0xc0 @0x140236365,
     jmp fc3-append-leg 0x140234fc3 @0x14023636c (slot0 vcall
     @0x140234fcc + shared append @0x140234fce grow
     0x1408e2260 @0x140234fec div @0x140235006 --
     session341_append.txt; SAME fc3 leg as 0x4c s339 + 0x4d
     s340, contrast 0x4b fce leg s338 -- do NOT generalise).
     Owner .pdata 0x140234dd0-0x140236ec8 pefile.
     Factory-JT idx77 -> 0x1402362ba (base 0x140236d08).
   - vt 0x140ba7028 COL 0x140bdbe08 TD RVA 0xcd4240 -> TD
     0x140cd4240
     .?AUc_client_to_server_request_discard_inventory_item@@
     slot0 0x140233a70 (TRUE .pdata 0x140233a70-0x140233b43
     pefile this session; E8=0/E9=0/qword=1 census incl @vt).
     slot1 0x140bc78d0 / slot2 0x140516ea0 real code ptrs,
     slot3+ ASCII fragment tail -- truncated/fragment vtable,
     do NOT walk slot1+ as codec.
   - Codec 0x140233a70 (session341_ser233a70.txt complete
     @0x140233a70-0x140233b42): lane dword @+0x10 (guard rem>=4
     jb sub-block @0x140233a80 -- jb FALLS INTO the sub-block
     call, same shape as s340 0x4d f10; read @0x140233a88-8e /
     write @0x140233a93-9a cursor @0x140233a9c-a1); sub-block
     CALL 0x14021d3f0 @0x140233aa9 with rcx=lea [ev+0x14]
     @0x140233aa5 (item-sub @field +0x14..+0x2d, 22B wire
     (25B span incl. 3B intra-sub gap): 3 dwords + ==1 bool +
     unaligned dword + dword + ==1 bool per s339/s340 lane
     map; inter-lane gap ev+0x2d..+0x2f (3B,
     codec-untouched) before lane f30); lane dword @+0x30
     (guard @0x140233aae-b2 jb skip-matrix-call -- SKIP-store
     shape, contrast s340 0x4d f30 store-zero; read @0x140233aba-c0 /
     write @0x140233ac5-cc cursor @0x140233ace-d3); matrix-
     block CALL 0x140188bb0 @0x140233ade with rdx=lea [ev+0x38]
     @0x140233ad7 (0x80B verbatim transfer, SYMBOLS-A:840 body
     head re-verified session341_sub188bb0_probe.txt -- needs
     rem>=0x80 else silent no-op); tail lane movsd+dword
     @+0xb8/+0xc0 (guard rem>=0xc @0x140233ae8 jb tail-skip
     -- BOTH lanes skipped together; read @0x140233af5-04 /
     write @0x140233b1a-30 cursor @0x140233b0a-0f/b33-b38).
     Wire past header = 4 + 22 + 4 + 128 + 12 = 170B (gaps
     excluded: sub-intra 3B + inter-lane 3B + pre-matrix 4B
     (ev+0x34..+0x37) = 10B; span +0x10..+0xc4 = 180B;
     180-10=170). Object end = +0xc4 (tail dword @+0xc0 is
     4B); alloc 0xc8 gives 4B tail slack (+0xc4..+0xc8)
     -- alloc is NOT the wire size.
     Memory gaps (intra-sub 3B at ev+0x25..+0x27, inter-lane
     3B at ev+0x2d..+0x2f, pre-matrix 4B at ev+0x34..+0x37)
     are codec-untouched (factory zero-init only for the
     intra gap; inter-lane + pre-matrix gaps are neither
     factory-seeded as gaps nor codec-touched -- factory
     qword seed @+0x30 covers +0x30.. only, the 1.0 seed
     @+0x38 starts the matrix) -- mirror models all three
     explicitly; do NOT invent lanes there.
   - S2C reply legs (helper 0x14078ab50, .pdata
     0x14078ab50-0x14078b4d0, E8=2 sole @0x1408594ef (0x36 case)
     + @0x14085ab4d (this case); FULL body walked
     session341_helper78ab50_full.txt): on_use_inventory_
     equipment maker 0x140230020 (stamp 0x28, alloc 0x40,
     conditional [rbp+0x98]!=0 @0x14078ac79-83, leg A only);
     spawn_fish INLINE mints stamp 0x68 vt 0x140b6adb0 COL
     0x140bea0f8 TD RVA 0xcc9c68 slot0 0x1402226d0 @0x14078ae48
     (leg A) + @0x14078b05e (leg B) -- NO maker call, inline
     alloc 0x40 + stamp + vt + slot stores; physical leg C:
     0x140546360 alloc kind 0x41 + copy slot @+0xc0/+0xd0/+0xd8
     + [obj+0x428]=0x8ca0 (@0x14078b153, 0x1c arm override via
     0x14021daf0 @0x14078b166) + 0x140546400 @0x14078b1ea +
     per-peer S2C 0x4d add_object INLINE mint vt 0x140b9d320
     stamp 0x4d @0x14078b378 (alloc 0x28) + local apply
     0x1405d4dd0 @0x14078b449 + conditional S2C 0x26
     set_inventory_item fan-out maker 0x14022fe80 @0x14078b4c7
     (stamp 0x26, flag byte 1). All fan-out lanes use
     SERVER-side ids ([elem+0x98]), NOT ev lanes -- the helper
     resolves the object first. S2C wire 0x4e update_object
     (vt 0x140b938d8 COL 0x140bd2f90 TD RVA 0xccbff8 -> TD
     0x140ccbff8 .?AUc_server_to_client_event_update_object@@
     slot0 0x14021ffa0, pefile this session) is a DIFFERENT
     class -- do not merge (stamp census walked this session).
    Host case @0x14085aae5 (session341_host4e_clean.txt complete,
    1 call own grep @0x14085aae5-0x14085ab52; adjacent 0x4d exit
    jmp @0x14085aae0 precedes / following 0x4f head
    @0x14085ab57 follows -- boundary only): HELPER-BRIDGE at
    head -- NO 0x140296910 call (own grep=0; first insn is the
    hydrated-block movups @0x14085aae5). Scratch [rbp+0xf60]
    = [rax+0x14..+0x27] movups/movsd + [rax+0x2c] dword (0x19B);
    helper 0x14078ab50 @0x14085ab4d with rcx=[r15+0xce190]+0x38,
    rdx=rdi, r8=r14, r9=lea [r15+0xce5d0], stack
    [rsp+0x20]=[rsi+0x30], [rsp+0x28]=[rsi+0x10] (search key),
    [rsp+0x30]=&scratch, [rsp+0x38]=lea [rsi+0x38] (matrix),
    [rsp+0x40]=lea [rsi+0xb8] (type block); exit jmp
    0x14085d772 @0x14085ab52. ZERO 0x1401e7ce0/0x1401e7d70/
    0x1402bca30 in case (own grep=0). Envelope %r13 grep=0
    (envelope word NEVER read -- helper identity is the
    [ev+0x10] key); %r12 grep=0 (resolved sender never read --
    sender rides as r8=r14 to the helper); %rsi grep=4;
    %rax grep=7. Contrast 0x4d s340 (HELPER-BRIDGE to
    0x14078a7d0 with envelope-u16 peer scan + type/quantity
    gates + 0x28/0x26/0x27 fan-outs): 0x4e bridges to a
    DIFFERENT helper (0x14078ab50) with NO peer scan, NO
    envelope read, [elem+0x8]==1-only gate, and three
    variant legs (0x28+0x68 / 0x68 / physical+0x4d+0x26).
    Check-only mirror only; delete before real header merge if
    the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_discard_inventory_item_s341_note {
    void* vtable;               /* +0x00 vt 0x140ba7028 (COL 0x140bdbe08 TD RVA 0xcd4240 -> TD 0x140cd4240 .?AUc_client_to_server_request_discard_inventory_item@@ pefile this session; slot0 0x140233a70 TRUE-.pdata 0x140233a70-0x140233b43 */
    uint64_t subtype;           /* +0x08: 0x4e (78) */
    int32_t f10;                /* +0x10 lane dword: factory qword seed r14 @0x1402362e0 (dead); codec guard rem>=4 jb sub-block @0x140233a80 (jb FALLS INTO sub -- same shape as s340 0x4d f10), read @0x140233a88-8e / write @0x140233a93-9a. Host [rsp+0x28]=[ev+0x10] @0x14085ab39-3c -> helper binary-search key [elem+0x98]==[rbp+0x90] @0x14078abf1. NO finite/gate in case/codec (own grep=0). */
    int32_t b14_f14;            /* +0x14 sub dword0 @rcx+0: item-sub CALL @0x140233aa9 (lea [ev+0x14] @0x140233aa5); lane @0x14021d403 guard. Host scratch built from [rax+0x14..] @0x14085aae5-9 -- rax-side source, derivation NOT walked beyond case. */
    int32_t b14_f18;            /* +0x18 sub dword1 @rcx+4: factory qword @+0x18 @0x1402362e4 (dead); lane @0x14021d444 guard. */
    int32_t b14_f1c;            /* +0x1c sub dword2 @rcx+8: lane guard @0x14021d47f. */
    uint8_t b14_f20_bool;       /* +0x20 sub ==1 bool @rcx+0xc: factory dword 0xffffff00 @0x1402362e8 (dead on sufficient streams); sete @0x14021d4ad-f9. Next field UNALIGNED. */
    int32_t b14_f21_dword;      /* +0x21 sub UNALIGNED dword @rcx+0xd: store @0x14021d51a. Factory byte 0xff @+0x24 @0x1402362ef seeds 2nd byte (dead). Do NOT align-pad. */
    uint8_t b14_gap25_27[3];    /* +0x25..+0x27 codec-untouched gap (memory-only; no wire lane) */
    int32_t b14_f28;            /* +0x28 sub dword @rcx+0x14: factory dword seed r14d @0x1402362f3 (dead); lane guard @0x14021d541. */
    uint8_t b14_f2c_bool;       /* +0x2c sub ==1 bool @rcx+0x18: factory byte 0 @0x1402362f7; sete @0x14021d56d-c6. Sub wire = 22B spanning ev+0x14..+0x2d (25B span incl. intra-sub 3B gap); ends +0x2d. */
    uint8_t gap2d_2f[3];        /* +0x2d..+0x2f inter-lane gap (codec-untouched: sub ends +0x2d, next lane f30 @+0x30; factory qword/dword seed @+0x30 covers +0x30.. only -- this 3B is neither factory-seeded nor codec-touched; memory-only, no wire lane) */
    int32_t f30;                /* +0x30 lane dword: factory dword seed r14d @0x1402362fb (dead); codec guard @0x140233aae-b2 jb skip-matrix-call -- SKIP-store shape (contrast s340 0x4d f30 store-zero). Host [rsp+0x20]=[rsi+0x30] @0x14085ab40-43 -> helper [rbp+0x98] (0x28-conditional key leg A). */
    uint8_t gap34_37[4];        /* +0x34..+0x37 pre-matrix gap (codec-untouched: f30 ends +0x34, matrix starts +0x38; factory qword 1.0 seed @+0x38 @0x1402362ff-09 starts at +0x38 -- this 4B is neither factory-seeded as a gap nor codec-touched; memory-only, no wire lane) */
    uint8_t matrix38[128];      /* +0x38..+0xb7 matrix block: factory 1.0-diagonal qword seeds @+0x38/@+0x60/@+0x88/@+0xb0 (0x3ff0000000000000) interleaved with r14 zeros (dead on sufficient streams); codec CALL 0x140188bb0 @0x140233ade (lea [ev+0x38] @0x140233ad7; needs rem>=0x80 else silent no-op ret @0x140188c56 -- head walk session341_sub188bb0_probe.txt). Host [rsp+0x38]=lea [rsi+0x38] @0x14085ab0d-28 -> helper [rbp+0xa8] (transform source legs A/B). */
    double fbc;                 /* +0xb8 tail movsd (8B): factory qword seed r14 @+0xb8 @0x14023635e (dead); codec paired 12B guard @0x140233ae3-e8 -- BOTH tail lanes skipped together on short stream; read @0x140233af5-f9 / write @0x140233b1a-26. Host [rsp+0x40]=lea [rsi+0xb8] @0x14085ab06-23 -> helper [rbp+0xa0] (sub-type word block; [[rbp+0xa0]] + [..+0xc] lanes). */
    int32_t fc0;                /* +0xc0 tail dword (4B): factory dword seed r14d @+0xc0 @0x140236365 (dead); codec read [rax+8]->[rbx+0xc0] @0x140233b01-04 / write [rbx+0xc0]->[rcx+8] @0x140233b2a-30. Last C2S wire lane (wire 170B past header, end +0xc4 <= alloc 0xc8, 4B tail slack). */
};                              /* packed: sizeof == 0xc4 (fields + gaps modeled explicitly; tail pad +0xc4..+0xc7 NOT a field -- alloc 0xc8 != sizeof by 4B, see check output; alloc 0xc8 == factory alloc 0xc8 (factory @0x1402362ba ecx=0xc8 + call 0x14095ca68 @0x1402362bf, stamp 0x4e @0x1402362ce, vt 0x140ba7028 @0x1402362d6, jmp fc3-append-leg 0x140234fc3 @0x14023636c, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0x178] @0x1402362c7); wire past header = 170B (codec end +0xc4, 4B tail slack +0xc4..+0xc8; gaps sub-intra 3B + inter-lane 3B + pre-matrix 4B modeled explicitly). NOTE: each sub-block gap is 3B codec-untouched -- do NOT cite a wire lane there. */
/* NOTE on gap offsets (recorded verbatim from codec lane map): sub base = ev+0x14, so its three dwords land at ev+0x14/+0x18/+0x1c, bool at ev+0x20, unaligned dword at ev+0x21 (to ev+0x25), gap ev+0x25..+0x27, dword ev+0x28, bool ev+0x2c. Matrix base = ev+0x38 (0x80B to ev+0xb8). Tail movsd at ev+0xb8 (8B) + dword ev+0xc0 (4B, paired 12B guard). The check TU below carries gap fields named b14_gap25_27 (ev+0x25..+0x27), gap2d_2f (ev+0x2d..+0x2f), gap34_37 (ev+0x34..+0x37) to match the packed offsets exactly. */
static inline void pw_f_s341_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */

/* session341 CORRECTION (lane-audit fix): the session341 check-only mirror above
   swaps f10/f30 roles in its field comments only (packed offsets/sizes UNCHANGED
   and correct: f10@+0x10 wire lane, f30@+0x30 wire lane, matrix@+0x38, tail
   @+0xb8/+0xc0). Corrected roles: f30 [+0x30] = binary-search key (caller
   [rsp+0x20] -> helper [rbp+0x90]); f10 [+0x10] = 0x28-conditional/0x26-gate lane
   (caller [rsp+0x28] -> helper [rbp+0x98]); scratch sub-block @[+0x14] = helper
   sub-type block (caller [rsp+0x30] -> helper [rbp+0xa0]); matrix @[+0x38] =
   helper [rbp+0xa8]; tail @[+0xb8] = leg-C copy block (caller [rsp+0x40] ->
   helper [rbp+0xb0]). Frame rbp = caller_rsp-0x70. No new struct minted; the
   session341 struct stands with these comment corrections (last note wins for
   lane roles; offsets/sizes stand verbatim). */
/* session342: C2S 0x4f collect_fish JT-series close-out
   (s248 survey close stands; host case @0x14085ab57 + factory
   @0x140236371 were boundary-only until now; helper
   @0x14078b4d0 was head-sighted s341 only, walked COMPLETE
   this session to ret @0x14078b7a9).
   Prior rows stand verbatim: SYMBOLS-I:594 (helper 0x14078b4d0
   collect_fish_apply_via_inv_rings adopts F s126 name -- FULL
   body walked fresh this session, name stands, no settlement)
   + SYMBOLS-F:908 (s317 case36 note describing function-tail
   @0x14078b4d0 as walk+0xC08 ring + strip +
   0x1405d4c10 + per-peer 0x14022fe80/0x22ff70/0x22ee40
   broadcasts -- stands, now re-verified independently) +
   SYMBOLS-E:608 (S2C 0x27 maker 0x14022ff70) + SYMBOLS-E:798
   (S2C 0x28 maker 0x140230020) + CONFLICTS.md:500 (item-sub
   0x14021d3f0 F c2s_item_subserialize_19b_f vs I thread --
   stands without settlement) --
   this session mints ONLY F-owned rows (host case label + C2S
   codec _f addendum) + this check-only mirror; NO correction
   to prior rows.
   Verified this session (session342_pe_out.txt +
   session342_pe2_out.txt + objdump):
   - C2S factory @0x140236371: ecx=0x58 immediate @0x140236371 +
     call 0x14095ca68 @0x140236376, rsi=rax, batch slot
     [rbp+0x180] @0x14023637e, stamp 0x4f @0x140236385, vt
     0x140b1dcc8 @0x14023638d, seeds qword r14 @+0x10
     @0x140236397 (dead) / qword r14 @+0x18 @0x14023639b
     (dead) / dword 0xffffff00 @+0x20 @0x14023639f / byte
     0xff @+0x24 @0x1402363a6 / dword r14d @+0x28
     @0x1402363aa / byte 0 @+0x2c @0x1402363ae / qword r14
     @+0x30 @0x1402363b2 / qword r14 @+0x38 @0x1402363b6 /
     qword r14 @+0x40 @0x1402363ba / dword 0xffffff00 @+0x48
     @0x1402363be / byte 0xff @+0x4c @0x1402363c5 / dword
     r14d @+0x50 @0x1402363c9 / byte 0 @+0x54 @0x1402363cd,
     jmp fc3-append-leg 0x140234fc3 @0x1402363d1 (slot0 vcall
     @0x140234fcc + shared append @0x140234fce grow
     0x1408e2260 @0x140234fec div @0x140235006 --
     session342_append.txt; SAME fc3 leg as 0x4c/0x4d/0x4e
     s339/s340/s341, contrast 0x4b fce leg s338 -- do NOT
     generalise). Owner .pdata 0x140234dd0-0x140236ec8 pefile.
     Factory-JT idx78 -> 0x140236371 (base 0x140236d08).
   - vt 0x140b1dcc8 COL 0x140bc46a8 TD RVA 0xcde448 -> TD
     0x140cde448
     .?AUc_client_to_server_request_collect_fish@@
     slot0 0x140233b50 (TRUE .pdata 0x140233b50-0x140233c54
     pefile this session; E8=0/E9=0/qword=1 census incl @vt).
     slot1q HeavyAu / slot2q to Ammo -- truncated/fragment
     vtable tail, do NOT walk slot1+ as codec.
   - Codec 0x140233b50 (session342_ser233b50.txt complete
     @0x140233b50-0x140233c4f+jmp): lane dword @+0x10 (guard
     rem>=4 jb sub1 @0x140233b82 -- jb SKIPS the lane store
     leaving f10 untouched short-stream, contrast 0x4d
     fall-through/store-zero shapes; read @0x140233b63-69 /
     write @0x140233b6f-77 cursor @0x140233b79-7e); sub-block1
     CALL 0x14021d3f0 @0x140233b86 with rcx=lea [ev+0x14]
     @0x140233b82 (item-sub @field +0x14..+0x2d, 22B wire
     (25B span incl. 3B intra-sub gap): 3 dwords + ==1 bool +
     unaligned dword + dword + ==1 bool per s339-s341 lane
     map; inter-lane gap ev+0x2d..+0x2f (3B,
     codec-untouched) before lane f30); lane dword @+0x30
     (guard @0x140233b9d jb store-zero @0x140233bb5 -- STORE-
     ZERO shape like s340 0x4d f30; read @0x140233b9f-b2 /
     write @0x140233bc5-d1); lane dword @+0x34 (guard
     @0x140233bde jb store-ecx @0x140233bf9 leaving
     f34 untouched-if-short-with-ecx-stale (ecx read-arm
     seed 0 @0x140233b8b, store @0x140233bf9 unconditional
     -- short-stream stores the stale ecx (0-seeded xor
     @0x140233b8b) into f34, recorded verbatim); write guard
     @0x140233c06 jb tail-sub2); lane dword @+0x38 (guard
     @0x140233c1d jb tail-sub2 @0x140233c47; read @0x140233c28-2e /
     write @0x140233c34-3c cursor @0x140233c3e-43); sub-block2
     TAIL-JMP 0x14021d3f0 @0x140233c4f with rcx=lea [ev+0x3c]
     @0x140233c47 (item-sub @field +0x3c..+0x55; tail-jmp
     RUNS as codec tail, no return -- contrast sub1 CALL).
     Wire past header = 4 (f10) + 22 (sub1) + 4 (f30) + 4
     (f34) + 4 (f38) + 22 (sub2) = 60B (gaps excluded:
     sub1-intra 3B + inter-lane 3B + sub2-intra 3B = 9B;
     span +0x10..+0x55 = 69B; 69-9=60). Object end = +0x55
     (sub2 bool @field+0x54 is 1B ending +0x55); alloc 0x58
     gives 3B tail slack (+0x55..+0x58) -- alloc is NOT the
     wire size.
     Memory gaps (sub1-intra 3B at ev+0x25..+0x27,
     inter-lane 3B at ev+0x2d..+0x2f, sub2-intra 3B at
     ev+0x4d..+0x4f) are codec-untouched (factory zero-init
     only for the intra gaps via 0xffffff00/0xff seeds;
     inter-lane gap neither factory-seeded as gap nor
     codec-touched) -- mirror models all three explicitly;
     do NOT invent lanes there.
   - S2C reply legs (helper 0x14078b4d0, .pdata fragments
     0x14078b4d0-0x14078b5d9 + 0x14078b5d9-0x14078b79b +
     0x14078b79b-0x14078b7aa epilogue stub, E8=1 sole
     @0x14085abe5 this case; FULL body walked
     session342_helper78b4d0_full.txt to ret @0x14078b7a9):
     binary search ring1 ([[rcx]+0x6390]/{638c,6388,6380}
     by [elem+0x98]==ebx=[[rsp+0xc0]]=r9 spill ([rsp+0xc0]=caller [rsp+0x18]=r9 value),
     miss -> rbp=0 @0x14078b55d then CONTINUES (recorded
     finding-2 hazard: miss still flows into ring2 scan +
     [rbp+0x98] derefs @0x14078b689/b6d4/b760/b780 on the
     hit leg -- miss leg derefs only if ring2 scan hits,
     which needs [elem2+0x88]==[ev+0x30]);
     ring2 linear scan ({c08,c00,bf8,c04}
     by [elem2+0x88]==r15d=[[rsp+0xc8]]=[ev+0x34] (caller [rsp+0x28]), miss ->
     epilogue ret @0x14078b5af-5bd);
     first-hit gates (rdx!=0 @0x14078b5be-c1);
     scratch build (table @0x140cefea8 indexed by
     ((i64)[rdx]<<8), dword->r8d, zeroed stack item @rsp+0x40,
     [rdx+4]==3 ? [rdx+0x98] : 0 into +0x48 slot);
     sub-type vacuous-clear ([[rsp+0xe8]]-=0x17<=2 else
     [[rsp+0xe8]+0xc]=0 @0x14078b626-32, same shape as
     s341 helper);
     conditional 0x28 walk ([rsp+0xd0]=[ev+0x10]!=0 ->
     per-peer maker 0x140230020 @0x14078b69f);
     quantity gate (r8d!=0 @0x14078b6b0-b3 +
     [[rsp+0xd8]]==0 @0x14078b6c1-c3 where [rsp+0xd8]=
     &scratchB (caller [rsp+0x30]), deref = scratchB
     dword0 = [ev+0x14] -- f10/[ev+0x34] values ride as
     ptr slots only, NOT as the compared value);
     local apply 0x1405d4c10 @0x14078b6e7;
     fan-out A: per-peer maker 0x14022ee40 @0x14078b723
     (edx=r15d=[ev+0x30]);
     fan-out B: per-peer makers 0x14022fe80 @0x14078b771 +
     0x14022ff70 @0x14078b78a (edx=[rbp+0x98] server id).
     All fan-out ids use SERVER-side state ([rbp+0x98],
     r15d) except walk-A r8d=[rsp+0xe0]=[ev+0x38] (client
     dword) -- recorded verbatim.
     S2C wire 0x4f remove_object (vt 0x140b4f7e8 COL
     0x140bdb518 TD RVA 0xcdabc8 -> TD 0x140cdabc8
     .?AUc_server_to_client_event_remove_object@@ slot0
     0x14021de90, pefile this session) is a DIFFERENT class
     -- do not merge (stamp census walked this session).
    Host case @0x14085ab57 (session342_host4f_clean.txt
     complete, 1 call own grep @0x14085ab57-0x14085abea;
     preceding 0x4e jmp @0x14085ab52 precedes / following
     0x50 head @0x14085abef follows -- boundary only):
     HELPER-BRIDGE at head -- NO 0x140296910 call (own
     grep=0; first insn is the hydrated-block movups
     @0x14085ab57). TWO hydrated scratch blocks: scratchA
     [rbp+0xf40] = [rax+0x3c..+0x4f] movups/movsd/dword
     @0x14085ab57-72 (0x19B; rax = dispatcher-resolved
     event ptr, derivation NOT walked beyond case);
     scratchB [rbp+0xf80] = [rsi+0x14..+0x27] movups/movsd/
     dword @0x14085ab78-93 (0x19B from the EVENT ITSELF
     -- contrast 0x4e scratch which is rax-side only; here
     the second block is ev+0x14 verbatim, the same lanes
     the codec's sub1 covers, re-copied host-side).
     Helper 0x14078b4d0 @0x14085abe5 with
     rcx=[r15+0xce190]+0x38, rdx=rdi, r8=r14,
     r9=lea [r15+0xce5d0], stack
     [rsp+0x20]=[rsi+0x30], [rsp+0x28]=[rsi+0x10],
     [rsp+0x30]=[rsi+0x34], [rsp+0x38]=&scratchB,
     [rsp+0x40]=[rsi+0x38], [rsp+0x48]=&scratchA;
     exit jmp 0x14085d772 @0x14085abea. ZERO
     0x1401e7ce0/0x1401e7d70/0x1402bca30 in case (own
     grep=0). Envelope %r13 grep=0 (envelope word NEVER
     read -- helper identity is the [ev+0x30]/[ev+0x10]
     keys); %r12 grep=0 (resolved sender never read --
     sender rides as r8=r14 to the helper); %rsi grep=7
     (sub1 block + 4 dword lanes + 2 lea... own count:
     3 scratchB loads + 4 dword loads, lea are scratch
     only -- see PROGRESS); %rax grep=6 (scratchA copy +
     2 lea). Contrast 0x4e s341 (HELPER-BRIDGE to
     0x14078ab50, single scratch, sub-type legs A/B/C +
     0x68/0x4d mints): 0x4f bridges to a DIFFERENT helper
     (0x14078b4d0) with TWO scratch blocks, ring1+ring2
     dual-key search, quantity==0 gate, local apply +
     0x28/0x22ee40/0x26/0x27 fan-outs. Check-only mirror
     only; delete before real header merge if the name
     would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_collect_fish_s342_note {
    void* vtable;               /* +0x00 vt 0x140b1dcc8 (COL 0x140bc46a8 TD RVA 0xcde448 -> TD 0x140cde448 .?AUc_client_to_server_request_collect_fish@@ pefile this session; slot0 0x140233b50 TRUE-.pdata 0x140233b50-0x140233c54 */
    uint64_t subtype;           /* +0x08: 0x4f (79) */
    int32_t f10;                /* +0x10 lane dword: factory qword seed r14 @0x140236397 (dead); codec guard rem>=4 jb sub1 @0x140233b82 -- jb SKIPS the lane store (lane untouched short-stream, contrast 0x4d fall-through). read @0x140233b63-69 / write @0x140233b6f-77. Host scratchB does NOT include f10 (starts at ev+0x14); host loads [ev+0x10] @0x14085abca -> caller [rsp+0x30]=[ev+0x10] -> helper [rsp+0xd0] VALUE (frame -0xa0); helper tests [rsp+0xd0]!=0 @0x14078b63f-42 to enable the 0x28 walk (f10 dword read as VALUE, NOT derefed). Quantity gate instead derefs &scratchB via [rsp+0xd8] (caller [rsp+0x38]). See frame map in PROGRESS finding 2. */
    int32_t b14_f14;            /* +0x14 sub1 dword0 @rcx+0: item-sub CALL @0x140233b86 (lea [ev+0x14] @0x140233b82); lane @0x14021d403 guard. Host scratchB=[ev+0x14..] @0x14085ab78-93 verbatim -> helper [rsp+0xd8] ptr (quantity-gate source, dword0=[ev+0x14]). */
    int32_t b14_f18;            /* +0x18 sub1 dword1 @rcx+4: factory qword @+0x18 @0x14023639b (dead); lane @0x14021d444 guard. */
    int32_t b14_f1c;            /* +0x1c sub1 dword2 @rcx+8: lane guard @0x14021d47f. */
    uint8_t b14_f20_bool;       /* +0x20 sub1 ==1 bool @rcx+0xc: factory dword 0xffffff00 @0x14023639f (dead on sufficient streams); sete @0x14021d4ad-f9. Next field UNALIGNED. */
    int32_t b14_f21_dword;      /* +0x21 sub1 UNALIGNED dword @rcx+0xd: store @0x14021d51a. Factory byte 0xff @+0x24 @0x1402363a6 seeds 2nd byte (dead). Do NOT align-pad. */
    uint8_t b14_gap25_27[3];    /* +0x25..+0x27 codec-untouched gap (memory-only; no wire lane) */
    int32_t b14_f28;            /* +0x28 sub1 dword @rcx+0x14: factory dword seed r14d @0x1402363aa (dead); lane guard @0x14021d541. */
    uint8_t b14_f2c_bool;       /* +0x2c sub1 ==1 bool @rcx+0x18: factory byte 0 @0x1402363ae; sete @0x14021d56d-c6. Sub1 wire = 22B spanning ev+0x14..+0x2d (25B span incl. intra-sub 3B gap); ends +0x2d. */
    uint8_t gap2d_2f[3];        /* +0x2d..+0x2f inter-lane gap (codec-untouched: sub1 ends +0x2d, next lane f30 @+0x30; factory qword seed @+0x30 covers +0x30.. only -- this 3B is neither factory-seeded nor codec-touched; memory-only, no wire lane) */
    int32_t f30;                /* +0x30 lane dword: factory qword seed r14 @0x1402363b2 (dead); codec guard @0x140233b9d jb store-zero @0x140233bb5 -- STORE-ZERO shape (same as s340 0x4d f30, contrast s341 skip-store). Host caller [rsp+0x28]=[ev+0x34] @0x14085abd4 -> helper [rsp+0xc8] ring2 key [elem2+0x88]==[ev+0x34] @0x14078b59b. (f30's own dword value [ev+0x30] rides caller [rsp+0x20] -> helper [rsp+0xc0] ring1 key [elem+0x98]==[ev+0x30] @0x14078b53d -- see f30 FIELD NOTE: the lane NAMED f30 @ev+0x30 is the ring1 key value; f34 @ev+0x34 is the ring2 key value.) */
    int32_t f34;                /* +0x34 lane dword: factory qword seed @+0x30 covers +0x30..+0x37 (dead both); codec read-arm ecx=0-seeded @0x140233b8b, guard jb store-ecx @0x140233bf9 (short-stream stores stale ecx=0 into f34). Host caller [rsp+0x28]=[ev+0x34] @0x14085abd4 -> helper [rsp+0xc8] ring2 key [elem2+0x88]==[ev+0x34] @0x14078b59b (VALUE cmp, NOT deref). Do NOT cite [ev+0x34] as the quantity-gate value (that is scratchB dword0=[ev+0x14] via [rsp+0xd8]).  +0x34 lane dword: factory qword seed @+0x30 covers +0x30..+0x37 (dead both); codec read-arm ecx=0-seeded @0x140233b8b, guard jb store-ecx @0x140233bf9 (short-stream stores stale ecx=0 into f34). Host [rsp+0x30] is &scratchB (helper [rsp+0xd8]); [ev+0x34] dword ITSELF is NOT loaded (own grep: case loads ev+0x10/+0x30/+0x38 + scratchB from ev+0x14..+0x2c; ev+0x34 byte range rides INSIDE scratchB dword at offset... scratchB = ev+0x14 0x19B ending ev+0x2c; f34 @ev+0x34 is NOT in scratchB and NOT loaded -- helper [[rsp+0xd8]] reads scratchB dword0 = [ev+0x14], NOT [ev+0x34]. See frame map: [[rsp+0xd8]]==0 gate @0x14078b6c1 compares scratchB dword0. Do NOT cite [ev+0x34] as the gate value. */
    int32_t f38;                /* +0x38 lane dword: factory qword seed r14 @0x1402363b6 (dead, covers +0x38..+0x3f); codec guard @0x140233c1d jb tail-sub2. Host caller [rsp+0x40]=[ev+0x38] VALUE @0x14085abba -> helper [rsp+0xe0] value load @0x14078b65d (0x28-walk r8d = [ev+0x38] verbatim, NOT derefed, NOT range-validated). Sub-type ptr is &scratchA via [rsp+0xe8] (caller [rsp+0x48]), NOT f38.  +0x38 lane dword: factory qword seed r14 @0x1402363b6 (dead, covers +0x38..+0x3f); codec guard @0x140233c1d jb tail-sub2. Host loads [ev+0x38] VALUE @0x14085abb7-0x14085abba -> caller [rsp+0x40] -> helper [rsp+0xe8] ptr (sub-type word [[rsp+0xe8]] @0x14078b626, vacuous-clear). The value-as-pointer shape is recorded verbatim (client dword derefed as ptr in helper); see frame audit in PROGRESS finding 2. */
    int32_t b3c_f3c;            /* +0x3c sub2 dword0 @rcx+0: item-sub TAIL-JMP @0x140233c4f (lea [ev+0x3c] @0x140233c47); lane @0x14021d403 guard. Host scratchA=[rax+0x3c..] @0x14085ab57-72 -> caller [rsp+0x48]=&scratchA -> helper [rsp+0xe8] ptr; helper derefs scratchA dword0 only ([rax+0x3c] sub-type word @0x14078b626, vacuous-clear). ScratchA lanes beyond dword0 are never derefed in helper walk (own read) -- do NOT cite them as helper-consumed. */
    int32_t b3c_f40;            /* +0x40 sub2 dword1 @rcx+4: factory qword @+0x40 @0x1402363ba (dead); lane @0x14021d444 guard. */
    int32_t b3c_f44;            /* +0x44 sub2 dword2 @rcx+8: lane guard @0x14021d47f. */
    uint8_t b3c_f48_bool;       /* +0x48 sub2 ==1 bool @rcx+0xc: factory dword 0xffffff00 @0x1402363be (dead); sete @0x14021d4ad-f9. Next field UNALIGNED. */
    int32_t b3c_f49_dword;      /* +0x49 sub2 UNALIGNED dword @rcx+0xd: store @0x14021d51a. Factory byte 0xff @+0x4c @0x1402363c5 seeds 2nd byte (dead). Do NOT align-pad. */
    uint8_t b3c_gap4d_4f[3];    /* +0x4d..+0x4f codec-untouched gap (memory-only; no wire lane) */
    int32_t b3c_f50;            /* +0x50 sub2 dword @rcx+0x14: factory dword seed r14d @0x1402363c9 (dead); lane guard @0x14021d541. */
    uint8_t b3c_f54_bool;       /* +0x54 sub2 ==1 bool @rcx+0x18: factory byte 0 @0x1402363cd; sete @0x14021d56d-c6. Sub2 wire = 22B spanning ev+0x3c..+0x55 (25B span incl. intra-sub 3B gap); ends +0x55. Last C2S wire lane (wire 60B past header, end +0x55 <= alloc 0x58, 3B tail slack). */
};                              /* packed: sizeof == 0x55 (fields + gaps modeled explicitly; tail pad +0x55..+0x57 NOT a field -- alloc 0x58 != sizeof by 3B, see check output; alloc 0x58 == factory alloc 0x58 (factory @0x140236371 ecx=0x58 + call 0x14095ca68 @0x140236376, stamp 0x4f @0x140236385, vt 0x140b1dcc8 @0x14023638d, jmp fc3-append-leg 0x140234fc3 @0x1402363d1, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0x180] @0x14023637e); wire past header = 60B (codec end +0x55, 3B tail slack +0x55..+0x58; gaps sub-intra 3B x2 + inter-lane 3B modeled explicitly). NOTE: each sub-block gap is 3B codec-untouched -- do NOT cite a wire lane there. */
static inline void pw_f_s342_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session343: C2S 0x50 set_active_inventory_slot JT-series close-out
   (s248 survey close stands; host case @0x14085abef + factory
   @0x1402363d6 were boundary-only until now; S2C maker
   @0x14022ff70 was head/body walked in s51 (SYMBOLS-E:608) --
   FULL maker body re-verified this session).
   Prior rows stand verbatim: SYMBOLS-F:165 (lookup
   0x1405f2dd0 network_peer_record_lookup_by_id_client_ring --
   full body re-walked this session, div-scan +0x1d8 ring,
   name stands, no settlement) + SYMBOLS-F:433 (s192 shared
   dword codec 0x14021de90 home) + SYMBOLS-E:608 (S2C 0x27
   maker 0x14022ff70 s2c_set_active_inventory_slot_make_and_push
   -- FULL body re-verified) + SYMBOLS-F:493 (s205 S2C 0x27
   receiver apply 0x1407832f0 s2c_set_inventory_item_apply_f --
   head+args walked this session only) + SYMBOLS-A:755
   (S2C two-int32 codec 0x14021fde0 15-class census, incl
   set_active_inventory_slot 0x140b5dc28) + CONFLICTS.md:502
   (codec 0x14021de90 A-vs-F-vs-I-vs-J -- stands without
   settlement) -- this session mints ONLY F-owned rows (host
   case label + C2S codec _f addendum) + this check-only
   mirror; NO correction to prior rows.
   Verified this session (session343_pe_out.txt +
   session343_pe2_out.txt + objdump):
   - C2S factory @0x1402363d6: ecx=0x18 immediate @0x1402363d6 +
     call 0x14095ca68 @0x1402363db, rsi=rax, batch slot
     [rbp+0x188] @0x1402363e3, stamp 0x50 @0x1402363ea, vt
     0x140b646c8 @0x1402363f2, dword seed r14d @+0x10
     @0x1402363fc (dead on sufficient streams -- overwritten
     by codec read; survives only short-stream silent-skip),
     slot0 vcall in-stub call *(%r8) @0x140236409, jmp
     fce-append-leg 0x140234fce @0x14023640c (shared append
     @0x140234fce grow 0x1408e2260 @0x140234fec div
     @0x140235006 -- session343_append.txt; SAME fce leg as
     0x49 s336 + 0x44-0x47 cluster, contrast 0x4c-0x4f fc3 leg
     s339-s342 (jmp 0x140234fc3) -- do NOT generalise).
     Owner .pdata 0x140234dd0-0x140236ec8 pefile.
     Factory-JT idx79 -> 0x1402363d6 (base 0x140236d08).
   - vt 0x140b646c8 COL 0x140bd3720 TD RVA 0xcccd70 -> TD
     0x140cccd70
     .?AUc_client_to_server_request_set_active_inventory_slot@@
     slot0 0x14021de90 (NO .pdata, GAP prev 0x14021dc70-0x14021de8d
     next 0x14021e380 pefile this session; E8=0/E9=0/qword=38
     census incl @vt). slot1q bb_physi / slot2q cs_max --
     truncated/fragment vtable tail, do NOT walk slot1+ as codec.
   - Codec 0x14021de90 (session343_ser21de90.txt complete
     @0x14021de90-0x14021dec7): guard rem>=4 jb ret
     @0x14021de90-97 (SHORT-STREAM SILENT SKIP -- lane
     untouched, no store-zero, same shape as s336 0x49/0x89
     single-dword twin; contrast s341/s342 store-zero /
     store-ecx shapes), mode cmpb $0,[rdx+0x14] @0x14021de99,
     read arm r8d=[rax] @0x14021dea3 -> [rcx+0x10]
     @0x14021dea6 ret @0x14021deb3; write arm eax=[r9+0x10]
     @0x14021deb4 -> [rcx] @0x14021debc ret @0x14021dec7.
     Wire past header = 4B (1xI32 @+0x10, slot dword).
     Object end = +0x14; alloc 0x18 gives 4B tail slack
     (+0x14..+0x18) -- alloc is NOT the wire size.
   - S2C reply legs (host case invokes maker directly;
     maker 0x14022ff70 TRUE .pdata 0x14022ff70-0x140230016,
     E8=6 incl @0x14085ac82 this case; FULL body walked
     session343_maker22ff70.txt to ret @0x140230015):
     alloc 0x18 via 0x14095ca68 @0x14022ff8d-92, stamp 0x27
     @0x14022ff9f, vt 0x140b5dc28 @0x14022ffa9, DEAD zero
     qword @+0x10 @0x14022ffb3 overwritten by edx->[+0x10]
     @0x14022ffb7 (id10 = lookup [record+0x98] server id),
     r8d->[+0x14] @0x14022ffbb (slot14 = [ev+0x10] client
     slot verbatim), ring-push grow 0x1408e2260 @0x14022ffdc
     div insert @0x14022fff6. Codec is the DIFFERENT
     two-int32 body 0x14021fde0 (SYMBOLS-A:755) -- do NOT
     cite its second lane for C2S 0x50.
     S2C 0x50 sync_object_physics (vt 0x140b83e88 COL
     0x140bf5348 TD RVA 0xcdee40 -> TD 0x140cdee40
     .?AUc_server_to_client_event_sync_object_physics@@
     slot0 0x14021ffa0, pefile this session) is a DIFFERENT
     class -- do not merge (stamp census walked).
     S2C 0x27 receiver apply 0x1407832f0 (SYMBOLS-F:493
     stands; .pdata frags 0x1407832f0-0x140783307 + 307-320 +
     320-409 pefile; E8=1 sole @0x1408646e6) -- head+args
     walked session343_s2c27_recv.txt only @0x1408646a9
     (JT idx38) + stack28=[rax+0x14] @0x1408646c6-c9.
    Host case @0x14085abef (session343_host50_clean.txt
     complete, 8 calls own grep @0x14085abef-0x14085acad;
     preceding 0x4f jmp @0x14085abea precedes / following
     0x51 head @0x14085acb2 follows -- boundary only):
     ENVELOPE-IDENTITY + pair-walk-skip-sender fan-out --
     NO 0x140296910 call (own grep=0; first insn is
     lea [r15+0x120c0] @0x14085abef). Lookup:
     rcx=lea[r15+0x120c0] @0x14085abef, r8d=(u16)[r13+0x10]
     @0x14085abf6, rdx=rdi @0x14085abfb, call 0x1405f2dd0
     @0x14085abfe (div-scan +0x1d8 ring, SYMBOLS-F:165;
     full body session343_lookup5f2dd0.txt) -> rdi=rax
     @0x14085ac03, test/je null -> 0x140856d2f
     @0x14085ac06-09 (lookup-miss tail, DISTINCT from
     success tail 0x14085d772). Pair-walk on holder
     rbx=[rbp-0x80] (NOT rdi -- lookup clobbered it):
     0x1408afea0 @0x14085ac21 + 0x1408afe90 @0x14085ac34 +
     0x14089d1c0 @0x14085ac47 je empty -> 0x14085acaa
     (success-side exit, rdi=rbx restore). Per-peer @0x14085ac50:
     elem 0x1408af590 @0x14085ac57 -> rcx=[rax]
     @0x14085ac5c; SENDER-SKIP eax=(u16)[r13+0x10]
     @0x14085ac5f cmp %ax,0x80(%rcx) @0x14085ac64 je
     advance @0x14085ac6b (sender EXCLUDED -- contrast
     0x4c/0x49 incl-sender); else rcx=[rcx+0x108]+0x18
     @0x14085ac6d-74, r8d=[rsi+0x10] @0x14085ac78 (sole ev
     read, slot dword), edx=[rdi+0x98] @0x14085ac7c
     (lookup id, server-side), call 0x14022ff70
     @0x14085ac82; advance 0x14089d1e0 @0x14085ac8e +
     has-more 0x14089d1c0 @0x14085aca1 jne loop
     @0x14085aca8; exit mov rdi,rbx @0x14085acaa + jmp
     0x14085d772 @0x14085acad. ZERO 0x1401e7ce0/
     0x1401e7d70/0x1402bca30 in case (own grep=0).
     Envelope %r13 grep=2 (lookup key + per-peer skip);
     %r12 grep=0 (sender peer never read -- envelope IS
     identity); %rsi grep=1 (slot dword only). NO
     [peer+0xa0]/[peer+0x118] filter (own grep=0).
     Contrast 0x4c s339 (UNGATED pair-walk fan-out incl
     sender, 1B bool -> maker 0x22e3f0), 0x4d s340
     (envelope-u16 peer scan + helper bridge), 0x4f s342
     (dual-scratch dual-key helper bridge): 0x50 bridges to
     NO helper -- lookup + in-case pair-walk + direct
     maker call. Check-only mirror only; delete before
     real header merge if the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_set_active_inventory_slot_s343_note {
    void* vtable;               /* +0x00 vt 0x140b646c8 (COL 0x140bd3720 TD RVA 0xcccd70 -> TD 0x140cccd70 .?AUc_client_to_server_request_set_active_inventory_slot@@ pefile this session; slot0 0x14021de90 NO-.pdata shared single-dword codec qword=38 */
    uint64_t subtype;           /* +0x08: 0x50 (80) */
    int32_t f10;                /* +0x10 lane dword (slot): factory dword seed r14d @0x1402363fc (dead on sufficient streams -- overwritten by codec read @0x14021dea6; survives only short-stream silent-skip). Codec guard rem>=4 jb ret @0x14021de90-97 (silent skip, lane untouched). read @0x14021dea3-a6 / write @0x14021deb4-bc. Host sole ev read @0x14085ac78 r8d=[rsi+0x10] -> maker slot14 verbatim (client slot, NOT range-checked host-side; legit producer gates slot<0xb client-side @0x14076a7ed-f2 only). Wire past header = 4B. Object end +0x14 <= alloc 0x18, 4B tail slack (+0x14..+0x18 -- NOTE tail pad is NOT a field; sizeof below is 0x14, alloc 0x18 differs by slack). */
};                              /* packed: sizeof == 0x14 (fields modeled explicitly; tail pad +0x14..+0x17 NOT a field -- alloc 0x18 != sizeof by 4B, see check output; alloc 0x18 == factory alloc 0x18 (factory @0x1402363d6 ecx=0x18 + call 0x14095ca68 @0x1402363db, stamp 0x50 @0x1402363ea, vt 0x140b646c8 @0x1402363f2, jmp fce-append-leg 0x140234fce @0x14023640c, owner .pdata 0x140234dd0-0x140236ec8 pefile, batch slot [rbp+0x188] @0x1402363e3); wire past header = 4B (codec end +0x14, 4B tail slack +0x14..+0x18). S2C 0x27 is a DIFFERENT class (vt 0x140b5dc28, two-int32 codec 0x14021fde0, maker 0x14022ff70, alloc 0x18, wire 8B) -- do not merge; prior TYPES-F s2c row (pw_f_s2c_set_active_inventory_slot) stands verbatim. */
static inline void pw_f_s343_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session344: C2S 0x51 on_use_inventory_equipment JT-series close-out
   (s248 survey close stands; host case @0x14085acb2 + factory
   @0x140236411 were boundary-only until now -- s343 sighted the
   0x51 head in session343_host50_wide.txt @0x14085acb2+ only;
   S2C maker @0x140230020 was walked in E s79 (SYMBOLS-E:798) --
   FULL maker body re-verified this session).
   Prior rows stand verbatim: SYMBOLS-F:454 (s194 FULL codec
   home 0x140233c60 -- re-walked this session, no settlement on
   CONFLICTS.md:593) + SYMBOLS-A:937 (codec seat) +
   SYMBOLS-E:798 (S2C maker 0x140230020 FULL body -- re-verified
   this session; COL/TD sub-claim DISCREPANCY recorded in the
   _f addendum + PROGRESS finding 3, no settlement) +
   SYMBOLS-F:494/@496 (s205/s206 S2C apply forwarder/apply --
   head+args sighted only) + TYPES-F s194 t81 block
   (pw_f_c2s81_equipment194) -- this session mints ONLY
   F-owned rows (host case label + C2S codec _f addendum) +
   this check-only mirror; NO correction to prior rows
   except the recorded F:494 gloss note (correction mint
   deferred, see PROGRESS).
   Verified this session (session344_pe_out.txt + objdump):
   - C2S factory @0x140236411: ecx=0x40 immediate @0x140236411 +
     call 0x14095ca68 @0x140236416, rsi=rax, batch slot
     [rbp+0x190] @0x14023641e, stamp 0x51 @0x140236425, vt
     0x140b55f58 @0x14023642d, qword seeds r14 @+0x10 @0x140236437 /
     @+0x18 @0x14023643b (dead), dword 0xffffff00 @+0x20
     @0x14023643f + byte 0xff @+0x24 @0x140236446 (prong seeds
     over item-sub head zone -- dead on sufficient streams),
     dword r14d @+0x28 @0x14023644a, byte 0 @+0x2c, qword r14
     @+0x30 @0x140236452 (dead), dword r14d @+0x38
     @0x140236456 (dead), jmp fc3-append-leg 0x140234fc3
     @0x14023645a (SAME fc3 leg as 0x4c-0x4f s339-s342,
     contrast 0x50 fce leg s343 -- do NOT generalise).
     Owner .pdata 0x140234dd0-0x140236ec8 pefile.
     Factory-JT idx80 -> 0x140236411 (base 0x140236d08).
   - vt 0x140b55f58 COL 0x140bd60f8 TD RVA 0xccf810 -> TD
     0x140ccf810
     .?AUc_client_to_server_request_on_use_inventory_equipment@@
     slot0 0x140233c60 (TRUE .pdata
     0x140233c60-0x140233cff pefile; prevailing prev-entry
     0x140233b50-0x140233c54 (0x4f codec s342), next-begin
     0x140233d00 use_rope_hook boundary); qword=1 census
     this session sole home. Slot1q+ are ASCII tail
     fragments -- do NOT walk slot1+ as codec.
     CONFLICTS.md:593 stands without settlement.
   - Codec 0x140233c60 FULL body @0x140233c60-0x140233cfe
     (session344_ser233c60.txt complete; int3 pad
     @0x140233cff to sibling @0x140233d00 boundary):
     lane dword @+0x10 (guard cmpl $4,[rdx+0x10] jb
     @0x140233c9f -- lane-skip only, item-sub STILL RUNS --
     contrast 0x50 ret-skip); CALL item-sub 0x14021d3f0
     @0x140233ca6 lea [ev+0x14] (wire 22B per F s193
     rows, NOT re-derived); double+dword @+0x30/+0x38
     (guard cmpl $0xc,[r11+0x10] jb ret @0x140233cb0 ->
     @0x140233cf9 -- silent-skip block; read @0x140233cbd-cc9
     / write @0x140233cdc-ec). Wire past header = 4 + 22 +
     12 = 38B (span +0x10..+0x3c, gaps codec-untouched).
     Object end +0x3c <= alloc 0x40 (4B tail slack).
   - S2C reply maker 0x140230020 FULL re-verify this
     session (session344_maker230020.txt; TRUE .pdata
     0x140230020-0x140230121 pefile; E8=4 census incl
     @0x14085addc this case): alloc 0x40, stamp 0x28
     @0x140230050, vt 0x140b0bf28 @0x14023005a, dead
     zero/prong inits @+0x10..+0x3c @0x140230064-89,
     edx->[+0x10] @0x14023008d, r8d->[+0x14] @0x140230091,
     r9 copy -> [+0x18/+0x20/+0x28/+0x30] @0x140230095-ab,
     stack-triple -> [+0x34/+0x38/+0x3c] @0x1402300b4-c4,
     ring-push grow/div/store @0x1402300e6/103/109.
     IDENTITY: pefile this session reads COL = 0x140bf74f0,
     TD = 0x140cd9690
     .?AUc_server_to_client_event_on_use_inventory_equipment@@
     slot0 0x140225240 (TRUE .pdata
     0x140225240-0x140225301, qword=1 census -- body NOT
     walked). SYMBOLS-E:798/:802 COL 0x140bffa88 / TD
     0x140ce4f10 sub-claims do NOT reproduce (slot0/stamp/
     alloc concur) -- recorded, no S2C symbol minted.
   - Host case @0x14085acb2 (session344_host51_clean.txt
     complete @0x14085acb2-0x14085ae08, 13 calls own grep;
     preceding 0x50 tail jmp @0x14085acad precedes /
     following 0x52 head @0x14085ae0d follows -- boundary
     only): INLINE-LOCATE + sender-excluding broadcast --
     NO 0x140296910 call (own grep=0; first insn is
     add $0x1c0,%rdi @0x14085acb2). Walk1 (0x1408afea0
     @0x14085acc3 + 0x1408afe90 @0x14085acd2 + has-more
     0x14089d1c0 @0x14085ace5 je empty -> drop tail
     0x140856d2f @0x14085acec); locate @0x14085acf2 elem
     0x1408af590 @0x14085acf9, cmp envelope (u16)[r13+0x10]
     @0x14085ad01 vs [peer+0x80] @0x14085ad06 je sender-hit
     @0x14085ad0d; exhausted -> jmp 0x14085d772
     @0x14085ad36 (success-tail value, distinct zero exit).
     Sender-hit: rbx=[rcx+0x98] @0x14085ad3b, null ->
     0x140856d2f @0x14085ad45. Walk2 (@0x14085ad4b, state
     %rbp+0x4f0/%rbp+0xe00) empty -> 0x140856d2f
     @0x14085ad7e. Broadcast @0x14085ad84: skip cmp
     @0x14085ad93-98 je @0x14085ad9f (sender EXCLUDED),
     else scratch [rbp+0x920] from [ev+0x30]/[ev+0x38]
     @0x14085ada1-b1, r9=lea[ev+0x14] @0x14085adb7,
     r8d=[ev+0x10] @0x14085add2, edx=[rbx+0x98]
     @0x14085add6, call maker 0x140230020 @0x14085addc;
     exit mov -0x80(%rbp),%rdi @0x14085ae04 + jmp
     0x14085d772 @0x14085ae08. ZERO 0x1401e7ce0/0x1401e7d70
     in case/codec/factory (own grep=0). Envelope %r13
     grep=2 (locate + skip); %r12 grep=0 (sender peer
     never read -- envelope IS identity); %rsi grep=4;
     [peer+0xa0] grep=0 (no filter). Contrast 0x50 s343
     (lookup-call identity, no locate walk) and 0x4c s339
     (pair-walk incl sender): 0x51 does BOTH walks
     inline. S2C 0x51 set_flare_lit (vt 0x140b0fa38) is
     a DIFFERENT class (stamp census walked).
     S2C 0x28 receiver leg @0x1408646f0 (JT idx39 pefile;
     SYMBOLS-F:494 stands; head+args walked
     session344_s2c28_recv.txt only) -- F:494 gloss calls
     @0x1408646f0 a set_active_inventory_slot head;
     JT/vt pin idx39/type-0x28 on_use distinct from
     idx38/type-0x27 set_active (@0x1408646a9 s343) --
     gloss correction deferred, address/call concur.
     Check-only mirror only; delete before real header
     merge if the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_on_use_inventory_equipment_s344_note {
    void* vtable;               /* +0x00 vt 0x140b55f58 (COL 0x140bd60f8 TD RVA 0xccf810 -> TD 0x140ccf810 .?AUc_client_to_server_request_on_use_inventory_equipment@@ pefile this session; slot0 0x140233c60 TRUE-.pdata codec qword=1 */
    uint64_t subtype;           /* +0x08: 0x51 (81) */
    int32_t f10;                /* +0x10 lane dword: factory qword seed r14 @0x140236437 (dead on sufficient streams -- overwritten by codec read; survives on short-stream lane-skip). Codec guard rem>=4 jb @0x140233c70 -> item-sub (lane-skip only, NO ret). read @0x140233c78-7e / write @0x140233c8d-94. Host read r8d=[rsi+0x10] @0x14085add2 -> maker +0x14 verbatim (no range gate host-side). Wire 4B. */
    uint8_t item_sub_14[25];    /* +0x14..+0x2c item-sub block (call @0x140233ca6 lea [ev+0x14], wire 22B per F s193/s194 rows -- full lane map stands there, NOT re-derived; block bytes copied verbatim host->S2C r9 @0x14085adb7 -> maker +0x18..+0x2f incl. top 3B of ev+0x2c dword inside the +0x28 slot, recorded shape). Factory prong seeds @+0x20 (0xffffff00)/+0x24 (0xff) are dead on sufficient streams. Extent +0x2d. */
    uint8_t gap_2d[3];          /* +0x2d..+0x2f codec-untouched (factory-reg only -- do NOT invent lanes). Host scratch does NOT copy these bytes (movsd/dword skip). */
    double f30;                 /* +0x30 lone double lane: factory qword seed r14 @0x140236452 (dead). Codec guard rem>=0xc jb ret @0x140233cab-b0 (silent-skip, untouched). read movsd @0x140233cbd-cc1 / write @0x140233cdc-e5. Host: movsd [rsi+0x30]->scratch @0x14085ada1-a6 -> maker +0x34 (low half) + +0x38 (high half) bit-verbatim. Wire 8B. */
    int32_t f38;                /* +0x38 lane dword: factory dword seed r14d @0x140236456 (dead). Codec read @0x140233cc6-c9 / write @0x140233ce9-ec (same 0xc guard/block as f30). Host: [rsi+0x38]->scratch @0x14085adae-b1 -> maker +0x3c verbatim. Wire 4B. End +0x3c <= alloc 0x40, 4B tail slack (+0x3c..+0x40 NOT a field -- sizeof below is 0x3c, alloc differs by slack). */
};                              /* packed: sizeof == 0x3c (fields modeled explicitly; tail pad +0x3c..+0x3f NOT a field -- alloc 0x40 != sizeof by 4B, see check output; wire past header = 4 + 22 + 12 = 38B (span +0x10..+0x3c = 44B, gaps 6B excluded -- codec end +0x3c, 4B tail slack +0x3c..+0x40). S2C 0x28 twin is a DIFFERENT class (vt 0x140b0bf28, maker 0x140230020, alloc 0x40) -- do not merge; prior TYPES-F s194 t81 block (pw_f_c2s81_equipment194 + pw_f_c2s81_item_sub194) stands verbatim. */
static inline void pw_f_s344_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session345: C2S 0x52 play_equipment_sfx JT-series close-out
   (s248 survey close stands; host case @0x14085ae0d + factory
   @0x14023645f were boundary-only until now -- s344 sighted the
   0x52 head only via pefile JT; S2C maker @0x140230130 walked in
   E s79 (SYMBOLS-E:799) -- FULL maker body re-verified this session).
   Prior rows stand verbatim: SYMBOLS-F:455 (s194 FULL codec
   home 0x140225310 -- re-walked this session, no settlement on
   CONFLICTS.md:540) + SYMBOLS-A:940 (codec seat + S2C twin note)
   + SYMBOLS-E:799/:801/:803 (maker/codec/vt) + SYMBOLS-F:491/
   :492/:794 (s205/s276 emit/apply) + SYMBOLS-F:496 (s206 apply
   0x140783690) -- this session mints ONLY F-owned rows (host case
   label + C2S codec _f addendum) + this check-only mirror; NO
   correction to prior rows except the recorded E:799/E:803
   COL/TD discrepancy siblings (s344-shape; no S2C symbol minted).
   Verified this session (session345_pe_out.txt + objdump):
   - C2S factory @0x14023645f: ecx=0x38 immediate @0x14023645f +
     call 0x14095ca68 @0x140236464, rsi=rax, batch slot
     [rbp+0x198] @0x14023646c, stamp 0x52 @0x140236473, vt
     0x140b63648 @0x14023647b, qword seed r14 @+0x10
     @0x140236485 (dead), str16-init via 0x14017b550 @lea[ev+0x18]
     seeds @0x140236489-94, byte 0 @+0x28 @0x14023649a (dead),
     qword r14 @+0x2c @0x14023649e (dead), jmp fc3-append-leg
     0x140234fc3 @0x1402364a2 (SAME fc3 leg as 0x4c-0x4f s339-s342
     + 0x51 s344 -- contrast 0x50 fce leg s343; do NOT generalise).
     Owner .pdata 0x140234dd0-0x140236ec8 pefile.
     Factory-JT idx81 -> 0x14023645f (base 0x140236d08).
   - vt 0x140b63648 COL 0x140bd4d68 TD RVA 0xcd3980 -> TD
     0x140cd3980
     .?AUc_client_to_server_request_play_equipment_sfx@@
     slot0 0x140225310 (TRUE .pdata
     0x140225310-0x140225440 pefile; prev-entry
     0x140225240-0x140225301 (S2C 0x28 codec s344-assoc),
     next-begin 0x140225440); qword=2 census this session
     {C2S vt 0x140b63648 + S2C vt 0x140b93350} -- SHARED body
     both directions. Slot1q+ are ASCII tail fragments -- do
     NOT walk slot1+ as codec.
     CONFLICTS.md:540 stands without settlement.
   - Codec 0x140225310 FULL body @0x140225310-0x14022543f
     (session345_ser225310.txt complete; ret @0x14022543f,
     next body @0x140225440 boundary only): dword @+0x10
     (mode-guard cmp $4 jb ret-head @0x14022537b -- both
     arms jb to str16 CALL, NOT ret), dword @+0x14 (same
     guard shape @0x140225353-56 jb str16), CALL str16
     0x1401889c0 @0x140225382 lea [ev+0x18] (u16-string
     {ptr,len} end +0x30; helper body head sighted only),
     bool @+0x28 sete-normalise @0x140225387-8e -> ==
     1-norm (read >=1 @0x140225397-b0, write @0x1402253bb),
     dword @+0x2c (guard >=4 @0x1402253e3-ff), dword @+0x30
     (guard >=4 @0x14022540a-31, end +0x34). Wire past
     header >= 4+4+1+4+4 = 17B + str16 bytes (len-prefixed
     u16-string; NOT computed beyond lanes this session).
     Object end +0x34 <= alloc 0x38 (4B tail slack).
   - S2C reply maker 0x140230130 FULL re-verify this
     session (session345_maker230130.txt; TRUE .pdata
     0x140230130-0x140230248 pefile; E8=1 SOLE census
     @0x14085ae93 this case): alloc 0x38 @0x140230151,
     stamp 0x29 @0x140230163, vt 0x140b93350 @0x14023016e,
     zero inits @+0x10/+0x18/+0x20 qwords + str16-init
     0x14017b550 @+0x18 @0x140230188 + byte 0 @+0x28 +
     dword 0 @+0x2c (ALL dead -- overwritten below),
     edx->[+0x10] @0x140230196, r8d->[+0x14] @0x14023019a,
     str16 reserve/copy from r9 (lea [ev+0x18] at this
     call site) @0x14023019e-bf len->[+0x20] @0x1402301c4-c8,
     stack byte ->[+0x28] @0x1402301cc-d1, stack floats
     ->[+0x2c]/[+0x30] @0x1402301d5-ea, ring-push grow
     0x1408e2260 @0x14023020d div @0x140230227 store
     @0x14023022d. IDENTITY: pefile this session reads
     COL = 0x140bd0600, TD = 0x140ccb440
     .?AUc_server_to_client_event_play_equipment_sfx@@
     slot0 SAME 0x140225310 (TRUE-.pdata shared body).
     SYMBOLS-E:799/:803 COL 0x140be6550 / TD 0x140ce4cd0
     sub-claims do NOT reproduce (E-claimed TD reads
     set_master_data; slot0/stamp/alloc concur) --
     recorded, no S2C symbol minted (s344-shape).
     CONFLICTS.md:581 stands without settlement.
   - Host case @0x14085ae0d (session345_host52_clean.txt
     complete @0x14085ae0d-0x14085aebb, 7 calls own grep;
     preceding 0x51 exit jmp @0x14085ae08 precedes /
     following 0x53 head @0x14085aec0 follows -- boundary
     only): UNGATED pair-walk incl sender -- NO 0x140296910
     call (own grep=0; first insn is lea [rbp+0x500] @
     0x14085ae0d). Pair-walk init @0x14085ae0d-48 (0x1408afea0
     @0x14085ae1b + 0x1408afe90 @0x14085ae2e + has-more
     0x14089d1c0 @0x14085ae41 je empty -> success tail
     0x14085d772 @0x14085ae48). Per-peer loop @0x14085ae50:
     elem 0x1408af590 @0x14085ae57, queue rcx=[elem]+0x108
     +0x18 @0x14085ae5f-66 (NO sender compare -- sender
     INCLUDES own queue, contrast 0x51 s344 skip + 0x50
     s343 lookup), floats movss [ev+0x30]->[rsp+0x30]
     @0x14085ae6a-6f + [ev+0x2c]->[rsp+0x28] @0x14085ae75-7a,
     byte movzbl [ev+0x28]->[rsp+0x20] @0x14085ae80-84,
     r9=lea[ev+0x18] @0x14085ae88, r8d=[ev+0x14] @0x14085ae8c,
     edx=[ev+0x10] @0x14085ae90, call maker 0x140230130
     @0x14085ae93 (E8=1 SOLE); advance/has-more @0x14085ae9f/
     b2 jne loop; exit jmp 0x14085d772 @0x14085aebb. ZERO
     0x140296910/0x1401e7ce0/0x1401e7d70 in case (own
     grep=0). Envelope %r13 grep=0 (never read); sender
     %r12 grep=0 (never read); %rsi grep=6 ([ev+0x30]/
     +0x2c/+0x28/+0x18/+0x14/+0x10); [peer+0xa0] grep=0
     (no filter). Contrast 0x51 s344 (inline-locate +
     skip sender, no bool-norm in flight) -- 0x52 forwards
     the bool byte RAW (codec ==1-norm is receiver-side
     only) and includes the sender. S2C 0x52 set_fire_lit
     (vt 0x140b0d268 slot0 0x140221c20) is stamp collision.
     S2C 0x29 receiver leg @0x1408647b1 head walked
     (session345_s2c29_recv.txt, JT idx40 pefile; callee
     0x140783690 SYMBOLS-F:496 stands -- NOT re-walked)
     + S2C 0x52 leg @0x1408637af full-head walked
     (session345_s2c52_recv.txt, JT idx81, A:942 stands --
     collision class, head only). Check-only mirror only;
     delete before real header merge if the name would
     collide. */
typedef struct __attribute__((packed)) pw_f_c2s_play_equipment_sfx_s345_note {
    void* vtable;               /* +0x00 vt 0x140b63648 (COL 0x140bd4d68 TD RVA 0xcd3980 -> TD 0x140cd3980 .?AUc_client_to_server_request_play_equipment_sfx@@ pefile this session; slot0 0x140225310 TRUE-.pdata SHARED codec qword=2) */
    uint64_t subtype;           /* +0x08: 0x52 (82) */
    int32_t f10;                /* +0x10 lane dword: factory qword seed r14 @0x140236485 (dead on sufficient streams -- overwritten by codec read-path store). Codec guard @0x140225329/33c jb str16 (lane-skip only, NO ret). read @0x140225332-34 / write @0x140225342-45. Host read edx=[ev+0x10] @0x14085ae90 -> maker +0x10 verbatim (no range gate host-side). Wire 4B. */
    int32_t f14;                /* +0x14 lane dword: factory str16-init seeds @+0x18 only (this dword untouched by factory beyond qword seed @+0x10 straddling). Codec guard @0x140225353-56 jb str16. read @0x140225362-64 / write @0x14022536d-70. Host read r8d=[ev+0x14] @0x14085ae8c -> maker +0x14 verbatim. Wire 4B. */
    uint8_t str16_18[16];         /* +0x18..+0x27 u16-string object head {ptr+0, cap+8, len+0xc} (factory str16-init 0x14017b550 @0x140236494; codec CALL 0x1401889c0 @0x140225382 lea [ev+0x18]. Host forwards BY-POINTER r9=lea[ev+0x18] @0x14085ae88 -> maker str16 copy. Wire len-prefixed (2B len + bytes per helper head @0x1401889c0 -- FULL helper body NOT walked; F:455 codec-object extent +0x30 spans this head + the +0x28/+0x2c lanes below -- modeled as distinct codec lanes, do NOT double-count wire). */
    uint8_t f28;                /* +0x28 bool lane (factory byte 0 @0x14023649a dead). Codec ==1-norm sete @0x140225387-8e (read >=1 / write). Host forwards RAW byte movzbl @0x14085ae80-84 -> maker +0x28 (norm is receiver/codec-side only). Wire 1B. */
    uint8_t gap_29[3];          /* +0x29..+0x2b codec-untouched gap inside the +0x18-object span (do NOT invent lanes). */
    int32_t f2c;                /* +0x2c lane dword (f32 bits host-side): factory qword seed r14 @+0x2c @0x14023649e (dead). Codec read @0x1402253ec-ee / write @0x1402253fc-ff. Host movss [ev+0x2c]->[rsp+0x28] @0x14085ae75-7a -> maker +0x2c bit-verbatim. Wire 4B. */
    int32_t f30;                /* +0x30 lane dword (f32 bits host-side): codec read @0x14022541c-1e / write @0x140225427-2a. Host movss [ev+0x30]->[rsp+0x30] @0x14085ae6a-6f -> maker +0x30 bit-verbatim. Wire 4B. End +0x34 <= alloc 0x38, 4B tail slack (+0x34..+0x38 NOT a field -- sizeof below is 0x34, alloc differs by slack). */
};                              /* packed: sizeof == 0x34 (fields modeled explicitly; tail pad +0x34..+0x37 NOT a field -- alloc 0x38 != sizeof by 4B). S2C 0x29 twin is a DIFFERENT class (vt 0x140b93350, maker 0x140230130, alloc 0x38, SAME codec body) -- do not merge; prior TYPES-F s194 blocks stand verbatim. */
static inline void pw_f_s345_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */

/* session346: C2S 0x53 use_rope_hook JT-series close-out
   (s248 survey close stands; host case @0x14085aec0 + factory
   @0x1402364a7 were boundary-only until now -- s345 sighted the
   0x53 head only via pefile JT + wide window; S2C maker
   @0x140230250 walked in E s82 (SYMBOLS-E:850) -- FULL maker body
   re-verified this session).
   Prior rows stand verbatim: SYMBOLS-F:458 (s196 FULL codec
   home 0x140233d00 -- re-walked this session, no settlement on
   CONFLICTS.md:594) + SYMBOLS-A:944 (codec seat + S2C-twin note)
   + SYMBOLS-E:850/:851/:852 (maker/vt/codec) + SYMBOLS-F:456/:457
   (s194/s195 S2C codec) + SYMBOLS-F:463 (s199 receiver leg) --
   this session mints ONLY F-owned rows (host case label + C2S
   codec _f addendum) + this check-only mirror; NO correction to
   prior rows; NO new S2C symbol minted.
   Verified this session (session346_pe_out.txt + objdump):
   - C2S factory @0x1402364a7: ecx=0x58 immediate @0x1402364a7 +
     call 0x14095ca68 @0x1402364ac, rsi=rax, batch slot
     [rbp+0x1a0] @0x1402364b4, stamp 0x53 @0x1402364bb, vt
     0x140b6d308 @0x1402364c3, qword seeds r14 @+0x10/+0x18/+0x20
     @0x1402364cd-d5 (dead) + qword r14 @+0x2c @0x1402364d9
     (dead), dword 0xffffff00 @+0x34 @0x1402364dd + byte 0xff
     @+0x38 @0x1402364e4 (prong seeds, dead), dword r14d @+0x3c
     @0x1402364e8, byte 0 @+0x40 @0x1402364ec, dword r14d @+0x28
     @0x1402364f0, byte 0 @+0x44 @0x1402364f4, qword r14 @+0x48
     @0x1402364f8, dword r14d @+0x50 @0x1402364fc, jmp
     fc3-append-leg 0x140234fc3 @0x140236500 (SAME fc3 leg as
     0x4c-0x4f s339-s342 + 0x51 s344 + 0x52 s345 -- contrast 0x50
     fce leg s343; do NOT generalise). Owner .pdata
     0x140234dd0-0x140236ec8 pefile. Factory-JT idx82 ->
     0x1402364a7 (base 0x140236d08).
   - vt 0x140b6d308 COL 0x140bcd318 TD RVA 0xcdf730 -> TD
     0x140cdf730
     .?AUc_client_to_server_request_use_rope_hook@@
     slot0 0x140233d00 (TRUE .pdata
     0x140233d00-0x140233e96 pefile; prev-entry
     0x140233c60-0x140233cff (0x51 codec s344),
     next-begin 0x140233ea0 (0x54 reload codec)); qword=1
     census this session {C2S vt 0x140b6d308}. Slot1q+ are
     ASCII tail fragments -- do NOT walk slot1+ as codec.
     CONFLICTS.md:594 stands without settlement.
   - Codec 0x140233d00 FULL body @0x140233d00-0x140233e95
     (session346_ser233d00.txt complete; rets
     @0x140233e72 read-arm / @0x140233e95 write/short,
     next body @0x140233ea0 boundary only): dword @+0x10
     (guard >=4 jb lane-skip @0x140233d13/d24 -> @0x140233d3c,
     lane untouched short-stream, next lane RUNS), dword @+0x14
     (guard >=4 jb lane-skip @0x140233d42-45 -> @0x140233d6e),
     12B block @+0x18 (movsd+dword; guard >=0xc jb pair-skip
     @0x140233d74-77 -> @0x140233db6, BOTH lanes skipped
     together), dword @+0x24 (guard >=4 jb lane-skip
     @0x140233db6-b9 -> item-sub @0x140233de0), CALL item-sub
     0x14021d3f0 @0x140233de4 lea [ev+0x28] (22B wire spanning
     25B @field +0x28..+0x41; lane map carried from s339),
     bool @+0x44 sete-normalise @0x140233de9-f1 (read >=1
     @0x140233dfb-fe, write @0x140233e20), 12B tail @+0x48
     (movsd+dword; guard >=0xc jb pair-skip+ret
     @0x140233e47-4a -> @0x140233e91, end +0x54). Wire past
     header = 4+4+12+4+22+1+12 = 59B (span +0x10..+0x54 =
     68B; 68-59 = 9B gaps: intra-sub 3B + inter-block 3B
     @ev+0x41..+0x43 + pre-tail 3B @ev+0x45..+0x47). Object
     end +0x54 <= alloc 0x58 (4B tail slack).
   - S2C reply maker 0x140230250 FULL re-verify this
     session (session346_maker230250.txt; TRUE .pdata
     0x140230250-0x140230397 pefile; E8=1 SOLE census
     @0x14085af8f this case): alloc 0x58 @0x14023026f,
     stamp 0x22 @0x140230281, vt 0x140b7ec50 @0x14023028b,
     zero/prong inits (ALL dead -- overwritten below),
     bx(edx)->[+0x10] @0x1402302cf (u16 envelope id),
     edi(r8d)->[+0x14] @0x1402302d4, esi(r9d)->[+0x18]
     @0x1402302d8, stack60 scratch12 ->[+0x1c]/[+0x24]
     @0x1402302e1-ee, stack68->[+0x28] @0x1402302f2-f6,
     stack70 item-sub 24B copy ->[+0x2c]/[+0x3c]/[+0x44]
     @0x1402302fa-315, stack78 byte->[+0x48] @0x140230319-1e,
     stack80 scratch12 x3 dwords ->[+0x4c]/[+0x50]/[+0x54]
     @0x140230322-3a, ring-push grow 0x1408e2260
     @0x14023035c div @0x140230379 store @0x14023037f.
     IDENTITY: pefile this session reads COL 0x140bdfbe8,
     TD 0x140cdd2e0
     .?AUc_server_to_client_event_use_rope_hook@@ slot0
     0x140225440 (DIFFERENT codec, TRUE .pdata
     0x140225440-0x14022560c, qword=1; u16 @+0x10, i32
     @+0x14/@+0x18, 12B @+0x1c, i32 @+0x28, item-sub CALL
     lea[ev+0x2c], bool @+0x48, 12B @+0x4c, wire 61B spans
     +0x10..+0x58). SYMBOLS-E:850/:851/:852 stands
     verbatim (COL/TD concur this session -- NO discrepancy
     of the s344/s345 shape). CONFLICTS.md:541 stands
     without settlement.
   - Host case @0x14085aec0 (session346_host53_clean.txt
     complete @0x14085aec0-0x14085afbb, 7 calls own grep;
     preceding 0x52 exit jmp @0x14085aebb / following 0x54
     head @0x14085afc0 -- boundary only): UNGATED pair-walk
     incl sender -- NO 0x140296910 call (own grep=0; first
     insn is lea [rbp+0x510] @0x14085aec0). Pair-walk init
     @0x14085aec0-fb (0x1408afea0 @0x14085aece + 0x1408afe90
     @0x14085aee1 + has-more 0x14089d1c0 @0x14085aef4 je
     empty -> success tail 0x14085d772 @0x14085aefb). rbx=
     lea[ev+0x28] hoisted @0x14085af01. Per-peer loop
     @0x14085af10: elem 0x1408af590 @0x14085af17, queue
     rcx=[elem]+0x108+0x18 @0x14085af4b-52 (NO sender
     compare -- sender INCLUDES own queue, contrast
     0x51/0x50 skips), tail scratch [rbp+0x930] from
     [ev+0x48]/[ev+0x50] @0x14085af1f-2f, head scratch
     [rbp+0x940] from [ev+0x18]/[ev+0x20] @0x14085af35-45,
     stack80=lea tail @0x14085af56-5d, byte [ev+0x44] RAW
     ->[rsp+0x38] @0x14085af62-66, stack70=rbx->[rsp+0x30]
     @0x14085af6a, [ev+0x24]->[rsp+0x28] @0x14085af6f-72,
     stack60=lea head @0x14085af76-7d, r9d=[ev+0x14]
     @0x14085af82, r8d=[ev+0x10] @0x14085af86,
     edx=movzwl envelope word @0x14085af8a, call maker
     0x140230250 @0x14085af8f (E8=1 SOLE); advance/has-more
     @0x14085af9b/ae jne loop; exit jmp 0x14085d772
     @0x14085afbb. ZERO 0x140296910/0x1401e7ce0/0x1401e7d70
     in case (own grep=0). Envelope %r13 grep=1 (id load
     @0x14085af8a ONLY, never compared); sender %r12
     grep=0 (never read); %rsi grep=9 (ev lanes); %rdi
     grep=2 (walk floors); [peer+0xa0] grep=0 (no filter).
     Contrast 0x52 s345 (CLIENT dword ids, NO envelope
     read) -- 0x53 forwards the ENVELOPE u16 as the S2C id
     word (transport-derived; packet ids +0x10/+0x14 ride
     as payload r8d/r9d instead) and includes the sender.
     S2C 0x53 set_fire_explode (vt 0x140ba3a50 slot0
     0x14021de90, alloc 0x18) is stamp collision. S2C 0x22
     receiver leg @0x140864425 head walked
     (session346_s2c22_recv.txt, JT idx33 pefile; callee
     0x140779630 E8=1 SOLE stands SYMBOLS-F:463 -- NOT
     re-walked). Check-only mirror only; delete before
     real header merge if the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_use_rope_hook_s346_note {
    void* vtable;               /* +0x00 vt 0x140b6d308 (COL 0x140bcd318 TD RVA 0xcdf730 -> TD 0x140cdf730 .?AUc_client_to_server_request_use_rope_hook@@ pefile this session; slot0 0x140233d00 TRUE-.pdata qword=1) */
    uint64_t subtype;           /* +0x08: 0x53 (83) */
    int32_t f10;                /* +0x10 lane dword: factory qword seed r14 @0x1402364cd (dead on sufficient streams -- overwritten by codec read-path store). Codec guard @0x140233d13/d24 jb lane-skip -> @0x140233d3c (lane untouched short-stream, next lane RUNS). read @0x140233d19-1b / write @0x140233d2a-2e. Host read r8d=[ev+0x10] @0x14085af86 -> maker +0x14 verbatim (no range gate host-side). Wire 4B. */
    int32_t f14;                /* +0x14 lane dword: factory qword seed @+0x18 straddles (dead). Codec guard @0x140233d42-45 jb lane-skip -> @0x140233d6e. read @0x140233d4b-4d / write @0x140233d5c-60. Host read r9d=[ev+0x14] @0x14085af82 -> maker +0x18 verbatim. Wire 4B. */
    uint8_t head12_18[12];      /* +0x18..+0x23 12B block (movsd+dword): factory qword seeds r14 @+0x18 @0x1402364d1 (dead). Codec guard >=0xc jb pair-skip @0x140233d74-77 -> @0x140233db6 (BOTH lanes skipped together short-stream). read movsd @0x140233d7d-81 + dword @0x140233d87-8a / write @0x140233d99-a7. Host scratch-copies [ev+0x18]/[ev+0x20] -> [rbp+0x940] @0x14085af35-45 -> maker stack60 -> S2C +0x1c/+0x24. Wire 12B. */
    int32_t f24;                /* +0x24 lane dword: codec guard @0x140233db6-b9 jb lane-skip -> item-sub @0x140233de0. read @0x140233dc5-c7 / write @0x140233dd1-d5. Host read [ev+0x24]->[rsp+0x28] @0x14085af6f-72 -> maker +0x28 verbatim. Wire 4B. */
    uint8_t item_sub_28[25];    /* +0x28..+0x40 item-sub block {3 dwords + ==1 bool + unaligned dword + dword + ==1 bool} (factory seeds r14 @+0x2c @0x1402364d9 + 0xffffff00 @+0x34 @0x1402364dd + 0xff @+0x38 @0x1402364e4 + r14d @+0x3c @0x1402364e8 + byte 0 @+0x40 @0x1402364ec -- ALL dead on sufficient streams). Codec CALL 0x14021d3f0 @0x140233de4 lea [ev+0x28] (22B wire spanning 25B incl 3B intra gap @field+0x35-relative; lane map carried from s339 FULL walk, body NOT re-walked as a finding). Host forwards BY-POINTER rbx=lea[ev+0x28] @0x14085af01 -> maker stack70 24B copy -> S2C +0x2c/+0x3c/+0x44. */
    uint8_t gap_41[3];          /* +0x41..+0x43 codec-untouched inter-block gap (between sub-end bool +0x40-field and +0x44 bool lane; factory seeds byte 0 @+0x40 only -- gap bytes untouched; do NOT invent lanes). */
    uint8_t f44;                /* +0x44 bool lane (factory byte 0 @0x1402364f4 dead). Codec ==1-norm sete @0x140233de9-f1 (read >=1 / write @0x140233e20). Host forwards RAW byte movzbl @0x14085af62-66 -> maker +0x48 (norm is receiver/codec-side only). Wire 1B. */
    uint8_t gap_45[3];          /* +0x45..+0x47 codec-untouched pre-tail gap (do NOT invent lanes). */
    uint8_t tail12_48[12];      /* +0x48..+0x53 12B tail block (movsd+dword): factory qword seed r14 @+0x48 @0x1402364f8 + dword r14d @+0x50 @0x1402364fc (dead). Codec guard >=0xc jb pair-skip+ret @0x140233e47-4a -> @0x140233e91 (BOTH lanes skipped + ret short-stream). read movsd @0x140233e54-58 + dword @0x140233e5e-61 / write @0x140233e79-85. Host scratch-copies [ev+0x48]/[ev+0x50] -> [rbp+0x930] @0x14085af1f-2f -> maker stack80 -> S2C +0x4c/+0x50/+0x54. Wire 12B. End +0x54 <= alloc 0x58, 4B tail slack (+0x54..+0x57 NOT a field -- sizeof below is 0x54, alloc differs by slack). */
};                              /* packed: sizeof == 0x54 (fields modeled explicitly; tail pad +0x54..+0x57 NOT a field -- alloc 0x58 != sizeof by 4B). S2C 0x22 twin is a DIFFERENT class (vt 0x140b7ec50, maker 0x140230250, alloc 0x58, DIFFERENT codec 0x140225440, wire 61B) -- do not merge; prior TYPES-F s196 blocks stand verbatim. */
static inline void pw_f_s346_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */

/* session347: C2S 0x54 reload_ammo_belt JT-series close-out
   (s248 survey close stands; host case @0x14085afc0 + factory
   @0x140236505 were boundary-only until now -- s346 sighted the
   0x54 head only via pefile JT + wide window; S2C maker
   @0x1402303a0 census-headed in s346 -- FULL maker body walked
   this session).
   Prior rows stand verbatim: SYMBOLS-F:746-ish s196/s263 codec
   homes 0x140233ea0 (C2S) + 0x140225610 (S2C) -- re-walked this
   session, no settlement on CONFLICTS.md:595 (C2S
   0x140233ea0 A load_fish vs F _f) + CONFLICTS.md:542 (S2C
   0x140225610 E vs F/I) + SYMBOLS-F:788 (s275 S2C 0xc2 load_fish
   receiver twin -- DIFFERENT wire, same S2C codec body) +
   SYMBOLS-F:791 (s275 S2C codec addendum) + SYMBOLS-A:947/
   :948/:950/:951 -- this session mints ONLY F-owned rows
   (host case label + C2S codec _f addendum) + this check-only
   mirror; NO correction to prior rows; NO new S2C symbol
   minted.
   Verified this session (own pefile + objdump):
   - C2S factory @0x140236505: ecx=0x48 immediate @0x140236505 +
     call 0x14095ca68 @0x14023650a, rsi=rax, batch slot
     [rbp+0x1a8] @0x140236512, stamp 0x54 @0x140236519, vt
     0x140b4a9b8 @0x140236521, qword seeds r14 @+0x10/+0x18/+0x20
     @0x14023652b-33 (dead) + qword r14 @+0x2c @0x140236537
     (dead), dword 0xffffff00 @+0x34 @0x14023653b + byte 0xff
     @+0x38 @0x140236542 (prong seeds, dead), dword r14d @+0x3c
     @0x140236546, byte 0 @+0x40 @0x14023654a, dword r14d @+0x28
     @0x14023654e, byte 0 @+0x44 @0x140236552, jmp
     fc3-append-leg 0x140234fc3 @0x140236556 (SAME fc3 leg as
     0x4c-0x4f s339-s342 + 0x51 s344 + 0x52 s345 + 0x53 s346 --
     contrast 0x50 fce leg s343; do NOT generalise). Owner
     .pdata 0x140234dd0-0x140236ec8 pefile. Factory-JT idx83 ->
     0x140236505 (base 0x140236d08).
   - vt 0x140b4a9b8 COL 0x140bf1ad0 TD RVA 0xce3da0 -> TD
     0x140ce3da0 .?AUc_client_to_server_request_reload_ammo_belt@@
     slot0 0x140233ea0 (TRUE .pdata 0x140233ea0-0x14023403c
     pefile; prev-entry 0x140233d00-0x140233e96 (0x53 codec
     s346), next-begin 0x140234950 -- gap, do NOT walk past
     sibling); qword=3 census this session {0x140af8a58
     load_coal C2S, 0x140b4a9b8 reload C2S, 0x140b5c5d8
     load_fish C2S} -- SHARED 3-home body, do NOT cite as
     0x54-exclusive. Slot1q+ are ASCII tail fragments --
     do NOT walk slot1+ as codec. CONFLICTS.md:595 stands
     without settlement.
   - Codec 0x140233ea0 FULL body @0x140233ea0-0x14023403b
     (session347_ser233ea0.txt complete; rets @0x140234012
     read-arm / @0x14023403b write-arm, int3 pad to sibling
     @0x140234040 boundary only): six dword lanes @+0x10/
     +0x14/+0x18/+0x1c/+0x20/+0x24 (each rem>=4 guarded --
     lanes +0x10/+0x14/+0x18/+0x1c jb lane-skip to the NEXT
     lane @0x140233edc/@0x140233f0e/@0x140233f40/@0x140233f72,
     lanes +0x20/+0x24 jb lane-skip to the item-sub tail
     @0x140233fce (lane untouched short-stream, remaining
     lanes STILL RUN except the +0x20 tail), mode cmpb
     $0,[stream+0x14] per lane), item-sub CALL 0x14021d3f0
     @0x140233fd2 lea [ev+0x28] (22B wire spanning 25B
     @field +0x28..+0x41; lane map carried from s339 FULL
     walk, body NOT re-walked as a finding), bool @+0x44
     sete-normalise @0x140233fd7-df (read >=1 guard
     @0x140233fe9-fec, write @0x14023401c). Wire past header
     = 6*4 + 22 + 1 = 47B (span +0x10..+0x45 = 53B; 53-47 =
     6B gaps: intra-sub 3B + @ev+0x41..+0x43 3B inter-block).
     Object end +0x45 <= alloc 0x48 (3B tail slack).
   - S2C reply maker 0x1402303a0 FULL body this session
     (session347_maker2303a0.txt @0x1402303a0-0x1402304c2,
     ret @0x1402304c2; TRUE .pdata 0x1402303a0-0x1402304c3
     pefile; E8=1 SOLE @0x14085b06d census this session):
     alloc 0x50 @0x1402303bf, stamp 0x23 @0x1402303d1, vt
     0x140b6b558 @0x1402303db, zero/prong inits (ALL dead --
     overwritten below), bx(edx)->[+0x10] @0x140230417 (u16
     envelope id), edi(r8d)->[+0x14] @0x14023041c,
     esi(r9d)->[+0x18] @0x140230420, stack60 scratch12
     ->[+0x1c]/[+0x24] @0x140230429-36, stack68->[+0x28]
     @0x14023043a-3e, stack70 item-sub 24B copy
     ->[+0x2c]/[+0x3c]/[+0x44] @0x140230442-5d, stack78
     byte->[+0x48] @0x140230461-66, ring-push grow
     0x1408e2260 @0x140230488 div @0x1402304a5 store
     @0x1402304ab. IDENTITY: pefile this session reads COL
     0x140bdbeb0, TD 0x140ce3ab0
     .?AUc_server_to_client_event_reload_ammo_belt@@ slot0
     0x140225610 (SHARED 3-home S2C sibling of 0x140233ea0;
     TRUE .pdata 0x140225610-0x1402257e2 pefile; u16 @+0x10,
     six i32 @+0x14..+0x28, item-sub CALL lea[ev+0x2c],
     bool @+0x48 -- FULL body re-walked this session
     session347_ser225610.txt for the lane-map split ONLY).
     NO E maker row settlement taken (no CONFLICTS row for
     maker; SYMBOLS-E:857/:582 stand for the S2C codec/factory
     twin; SYMBOLS-F:788 s275 S2C 0xc2 receiver stands for the
     load_fish wire -- SAME S2C codec body, DIFFERENT wire
     class). CONFLICTS.md:542 stands without settlement.
   - Host case @0x14085afc0 (session347_host54_clean.txt
     complete @0x14085afc0-0x14085b099, 7 calls own grep;
     preceding 0x53 exit jmp @0x14085afbb / following 0x55
     head @0x14085b09e -- boundary only): UNGATED pair-walk
     incl sender -- NO 0x140296910 call (own grep=0; first
     insn is lea [rbp+0x520] @0x14085afc0). Pair-walk init
     @0x14085afc0-ffb (0x1408afea0 @0x14085afce + 0x1408afe90
     @0x14085afe1 + has-more 0x14089d1c0 @0x14085aff4 je
     empty -> success tail 0x14085d772 @0x14085affb). rbx=
     lea[ev+0x28] hoisted @0x14085b001. Per-peer loop
     @0x14085b010: elem 0x1408af590 @0x14085b017, queue
     rcx=[elem]+0x108+0x18 @0x14085b035-3c (NO sender
     compare -- sender INCLUDES own queue, contrast
     0x51/0x50 skips), head scratch [rbp+0x950] from
     [ev+0x18]/[ev+0x20] @0x14085b01f-2f, byte [ev+0x44] RAW
     ->[rsp+0x38] @0x14085b040-44, stack30=rbx->[rsp+0x30]
     @0x14085b048, [ev+0x24]->[rsp+0x28] @0x14085b04d-50,
     stack20=lea head @0x14085b054-5b, r9d=[ev+0x14]
     @0x14085b060, r8d=[ev+0x10] @0x14085b064,
     edx=movzwl envelope word @0x14085b068, call maker
     0x1402303a0 @0x14085b06d (E8=1 SOLE); advance/has-more
     @0x14085b079/8c jne loop; exit jmp 0x14085d772
     @0x14085b099. ZERO 0x140296910/0x1401e7ce0/0x1401e7d70
     in case+factory+codecs+maker (own grep=0). Envelope
     %r13 grep=1 (id load @0x14085b068 ONLY, never compared);
     sender %r12 grep=0 (never read); %rsi grep=8 (ev lanes
     @0x14085b001/01f/02c/040/04d/060/064 + rbx spill);
     %rdi grep=2 (walk floors); [peer+0xa0] grep=0 (no
     filter). Contrast 0x53 s346 (same envelope-id shape +
     tail scratch -- 0x54 has NO tail scratch, ends @+0x45)
     and 0x52 s345 (CLIENT dword ids, NO envelope read) --
     0x54 forwards the ENVELOPE u16 as the S2C id word
     (transport-derived; packet ids +0x10/+0x14 ride as
     payload r8d/r9d instead) and includes the sender.
     S2C 0x54 sync_fire_magnitude (vt 0x140b79e10 slot0
     0x140221180, alloc 0x20) is stamp collision. S2C 0x23
     receiver leg @0x1408644cd head walked
     (session347_s2c23_recv.txt, JT idx34 pefile; callee
     0x14077a430 E8=1 SOLE census stands -- NOT re-walked).
     Check-only mirror only; delete before real header merge
     if the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_reload_ammo_belt_s347_note {
    void* vtable;               /* +0x00 vt 0x140b4a9b8 (COL 0x140bf1ad0 TD RVA 0xce3da0 -> TD 0x140ce3da0 .?AUc_client_to_server_request_reload_ammo_belt@@ pefile this session; slot0 0x140233ea0 TRUE-.pdata qword=3 SHARED) */
    uint64_t subtype;           /* +0x08: 0x54 (84) */
    int32_t f10;                /* +0x10 lane dword: factory qword seed r14 @0x14023652b (dead on sufficient streams -- overwritten by codec read-path store). Codec guard @0x140233eb0/c1 jb lane-skip -> @0x140233edc (lane untouched short-stream, next lane RUNS). read @0x140233eb9-bb / write @0x140233eca-ce. Host read r8d=[ev+0x10] @0x14085b064 -> maker +0x14 verbatim (no range gate host-side). Wire 4B. */
    int32_t f14;                /* +0x14 lane dword: factory qword seed @+0x14 (dead). Codec guard @0x140233ee2/f3 jb lane-skip -> @0x140233f0e. read @0x140233eeb-ed / write @0x140233efc-00. Host read r9d=[ev+0x14] @0x14085b060 -> maker +0x18 verbatim. Wire 4B. */
    int32_t f18;                /* +0x18 lane dword: factory qword seed @+0x18 (dead). Codec guard @0x140233f14/f25 jb lane-skip -> @0x140233f40. read @0x140233f1d-1f / write @0x140233f2e-32. Host scratch-copies [ev+0x18] (movsd low qword) -> [rbp+0x950] @0x14085b01f-24 -> maker stack20 -> S2C +0x1c/+0x20 (bit-verbatim). Wire 4B (second half of the 8B scratch qword is +0x1c below). */
    int32_t f1c;                /* +0x1c lane dword: factory qword seed @+0x1c (dead). Codec guard @0x140233f46/f57 jb lane-skip -> @0x140233f72. read @0x140233f4f-51 / write @0x140233f60-64. Host second half of the 8B scratch (mov [ev+0x20]?? NO -- +0x1c rides inside the movsd scratch qword @0x14085b01f-24 verbatim; +0x20 is the separate dword scratch store @0x14085b02c-2f). Wire 4B. */
    int32_t f20;                /* +0x20 lane dword: factory qword seed @+0x20 (dead). Codec guard_short jb -> item-sub tail @0x140233fce @0x140233f7b/f8c (lane untouched + remaining dword lane skipped). read @0x140233f81-83 / write @0x140233f92-96. Host scratch dword [ev+0x20] -> [rbp+0x958] @0x14085b02c-2f -> maker stack20 second half -> S2C +0x24. Wire 4B. */
    int32_t f24;                /* +0x24 lane dword: factory dword seed? (qword @+0x24 covers +0x24/+0x28 -- dead). Codec guard @0x140233fa4 jb -> item-sub tail @0x140233fce (lane untouched short-stream). read @0x140233fb3-b5 / write @0x140233fbf-c3. Host read [ev+0x24]->[rsp+0x28] @0x14085b04d-50 -> maker +0x28 verbatim. Wire 4B. */
    uint8_t item_sub_28[25];    /* +0x28..+0x40 item-sub block {3 dwords + ==1 bool + unaligned dword + dword + ==1 bool} (factory seeds r14 @+0x2c @0x140236537 + 0xffffff00 @+0x34 @0x14023653b + 0xff @+0x38 @0x140236542 + r14d @+0x3c @0x140236546 + byte 0 @+0x40 @0x14023654a -- ALL dead on sufficient streams). Codec CALL 0x14021d3f0 @0x140233fd2 lea [ev+0x28] (22B wire spanning 25B incl 3B intra gap @field+0x35-relative; lane map carried from s339 FULL walk, body NOT re-walked as a finding). Host forwards BY-POINTER rbx=lea[ev+0x28] @0x14085b001 -> maker stack30 24B copy -> S2C +0x2c/+0x3c/+0x44. */
    uint8_t gap_41[3];          /* +0x41..+0x43 codec-untouched inter-block gap (between sub-end bool +0x40-field and +0x44 bool lane; do NOT invent lanes). */
    uint8_t f44;                /* +0x44 bool lane (factory byte 0 @0x140236552 dead). Codec ==1-norm sete @0x140233fd7-df (read >=1 / write @0x14023401c). Host forwards RAW byte movzbl @0x14085b040-44 -> maker +0x48 (norm is receiver/codec-side only). Wire 1B. End +0x45 <= alloc 0x48, 3B tail slack (+0x45..+0x47 NOT a field -- sizeof below is 0x45, alloc differs by slack). */
};                              /* packed: sizeof == 0x45 (fields modeled explicitly; tail pad +0x45..+0x47 NOT a field -- alloc 0x48 != sizeof by 3B). S2C 0x23 twin is a DIFFERENT class (vt 0x140b6b558, maker 0x1402303a0, alloc 0x50, SHARED 3-home S2C codec 0x140225610, wire 49B) -- do not merge; prior TYPES-F s196/s263 blocks stand verbatim. */
static inline void pw_f_s347_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */

/* session348: C2S 0x55 load_coal JT-series close-out
   (s248 survey close stands; host case @0x14085b09e + factory
   @0x14023655b were boundary-only until now -- s347 sighted the
   0x55 head only via pefile JT + wide window; S2C maker
   @0x1402304d0 census-headed in s346 -- FULL maker body walked
   this session).
   Prior rows stand verbatim: SYMBOLS-F:460 s197 C2S codec home
   0x140233ea0 (load_coal_shared) + SYMBOLS-A:950 wire-0x55 pin
   + SYMBOLS-F:461/:743/:746 s263 homes + SYMBOLS-E:855 maker
   0x1402304d0 + SYMBOLS-E:856/:857 S2C vt/codec -- re-walked
   this session, no settlement on CONFLICTS.md:595 (C2S
   0x140233ea0 A load_fish vs F _f) + CONFLICTS.md:542 (S2C
   0x140225610 E vs F/I). This session mints ONLY F-owned rows
   (host case label inside 0x140855e20 + C2S codec _f addendum
   for the C2S 0x55 home) + this check-only mirror; NO new S2C
   symbol minted; NO correction to prior rows.
   Verified this session (own pefile + objdump):
   - C2S factory @0x14023655b: ecx=0x48 immediate @0x14023655b +
     call 0x14095ca68 @0x140236560, rsi=rax, batch slot
     [rbp+0x1b0] @0x140236568, stamp 0x55 @0x14023656f, vt
     0x140af8a58 @0x140236577, qword seeds r14 @+0x10/+0x18/+0x20
     @0x140236581-89 (dead) + qword r14 @+0x2c @0x14023658d
     (dead), dword 0xffffff00 @+0x34 @0x140236591 + byte 0xff
     @+0x38 @0x140236598 (prong seeds, dead), dword r14d @+0x3c
     @0x14023659c, byte 0 @+0x40 @0x1402365a0, dword r14d @+0x28
     @0x1402365a4, byte 0 @+0x44 @0x1402365a8, jmp
     fc3-append-leg 0x140234fc3 @0x1402365ac (SAME fc3 leg as
     0x4c-0x4f s339-s342 + 0x51 s344 + 0x52 s345 + 0x53 s346 +
     0x54 s347 -- contrast 0x50 fce leg s343; do NOT
     generalise). Owner .pdata 0x140234dd0-0x140236ec8 pefile.
     Factory-JT idx84 -> 0x14023655b (base 0x140236d08).
   - vt 0x140af8a58 COL 0x140bdc008 TD RVA 0xcd3168 -> TD
     0x140cd3168 .?AUc_client_to_server_request_load_coal@@
     slot0 0x140233ea0 (TRUE .pdata 0x140233ea0-0x14023403c
     pefile; prev-entry 0x140233d00-0x140233e96 (0x53 codec
     s346), next-begin 0x140234950 -- gap, do NOT walk past
     sibling); qword=3 census this session {0x140af8a58
     load_coal C2S, 0x140b4a9b8 reload C2S, 0x140b5c5d8
     load_fish C2S} -- SHARED 3-home body, do NOT cite as
     0x55-exclusive. Slot1q 0x2079616c70736944 is ASCII tail
     ("Display a...") -- do NOT walk slot1+ as codec.
     CONFLICTS.md:595 stands without settlement.
   - Codec 0x140233ea0 FULL body @0x140233ea0-0x14023403b
     (session348_ser233ea0.txt complete; rets @0x140234012
     read-arm / @0x14023403b write-arm, int3 pad to sibling
     @0x140234040 boundary only): six dword lanes @+0x10/
     +0x14/+0x18/+0x1c/+0x20/+0x24 (each rem>=4 guarded --
     lanes +0x10/+0x14/+0x18/+0x1c jb lane-skip to the NEXT
     lane @0x140233edc/@0x140233f0e/@0x140233f40/@0x140233f72,
     lanes +0x20/+0x24 jb lane-skip to the item-sub tail
     @0x140233fce (lane untouched short-stream, remaining
     lanes STILL RUN except the +0x20 tail), mode cmpb
     $0,[stream+0x14] per lane), item-sub CALL 0x14021d3f0
     @0x140233fd2 lea [ev+0x28] (22B wire spanning 25B
     @field +0x28..+0x41; lane map carried from s339 FULL
     walk, body NOT re-walked as a finding), bool @+0x44
     sete-normalise @0x140233fd7-df (read >=1 guard
     @0x140233fe9-fec, write @0x14023401c). Wire past header
     = 6*4 + 22 + 1 = 47B (span +0x10..+0x45 = 53B; 53-47 =
     6B gaps: intra-sub 3B + @ev+0x41..+0x43 3B inter-block;
     s263 superseded 53B gloss at SYMBOLS-F:743 stands
     superseded by :746 correction -- do NOT cite 53B).
     Object end +0x45 <= alloc 0x48 (3B tail slack).
   - S2C reply maker 0x1402304d0 FULL body this session
     (session348_maker2304d0.txt @0x1402304d0-0x1402305f2,
     ret @0x1402305f2; TRUE .pdata 0x1402304d0-0x1402305f3
     pefile; E8=1 SOLE @0x14085b140 census this session):
     alloc 0x50 @0x1402304ef, stamp 0x24 @0x140230501, vt
     0x140bae8b0 @0x14023050b, zero/prong inits @0x140230515-43
     (ALL dead -- overwritten below), bx(edx)->[+0x10]
     @0x140230547 (u16 envelope id), edi(r8d)->[+0x14]
     @0x14023054c, esi(r9d)->[+0x18] @0x140230550, stack60
     scratch12 ->[+0x1c]/[+0x24] @0x140230554-66, stack68->
     [+0x28] @0x14023056a-6e, stack70 item-sub 24B copy
     ->[+0x2c]/[+0x3c]/[+0x44] @0x140230572-8d, stack78
     byte->[+0x48] @0x140230591-96, ring-push grow
     0x1408e2260 @0x1402305b8 div @0x1402305d5 store
     @0x1402305db. IDENTITY: pefile this session reads COL
     0x140bdfb40, TD 0x140cd43d0
     .?AUc_server_to_client_event_load_coal@@ slot0
     0x140225610 (SHARED 3-home S2C sibling of 0x140233ea0;
     TRUE .pdata 0x140225610-0x1402257e2 pefile; u16 @+0x10,
     six i32 @+0x14..+0x28, item-sub CALL lea[ev+0x2c],
     bool @+0x48 -- FULL body re-walked this session
     session348_ser225610.txt for the lane-map split ONLY).
     SYMBOLS-E:855 (maker) + SYMBOLS-E:857 (codec) stand
     verbatim; NO E maker row settlement taken (no CONFLICTS
     row for maker; SYMBOLS-F:788 s275 S2C 0xc2 load_fish
     receiver stands for the load_fish wire -- SAME S2C codec
     body, DIFFERENT wire class). CONFLICTS.md:542 stands
     without settlement.
   - Host case @0x14085b09e (session348_host55_clean.txt
     complete @0x14085b09e-0x14085b16c, 7 calls own grep;
     preceding 0x54 exit jmp @0x14085b099 / following 0x56
     head @0x14085b171 -- boundary only): UNGATED pair-walk
     incl sender -- NO 0x140296910 call (own grep=0; first
     insn is lea [rbp+0x530] @0x14085b09e). Pair-walk init
     @0x14085b09e-0d9 (0x1408afea0 @0x14085b0ac + 0x1408afe90
     @0x14085b0bf + has-more 0x14089d1c0 @0x14085b0d2 je
     empty -> success tail 0x14085d772 @0x14085b0d9). rbx=
     lea[ev+0x28] hoisted @0x14085b0df. Per-peer loop
     @0x14085b0e3: elem 0x1408af590 @0x14085b0ea, queue
     rcx=[elem]+0x108+0x18 @0x14085b108-0f (NO sender
     compare -- sender INCLUDES own queue, contrast
     0x51/0x50 skips), head scratch [rbp+0x960] from
     [ev+0x18]/[ev+0x20] @0x14085b0f2-102, byte [ev+0x44]
     RAW ->[rsp+0x38] @0x14085b113-17, stack30=rbx->[rsp+0x30]
     @0x14085b11b, [ev+0x24]->[rsp+0x28] @0x14085b120-23,
     stack20=lea head @0x14085b127-2e, r9d=[ev+0x14]
     @0x14085b133, r8d=[ev+0x10] @0x14085b137,
     edx=movzwl envelope word @0x14085b13b, call maker
     0x1402304d0 @0x14085b140 (E8=1 SOLE); advance/has-more
     @0x14085b14c/5f jne loop; exit jmp 0x14085d772
     @0x14085b16c. ZERO 0x140296910/0x1401e7ce0/0x1401e7d70
     in case+factory+codecs+maker (own grep=0). Envelope
     %r13 grep=1 (id load @0x14085b13b ONLY, never compared);
     sender %r12 grep=0 (never read); %rsi grep=7 (ev lanes
     @0x14085b0df/0f2/0ff/113/120/133/137 -- own count this
     session; s347 glossed the identical 0x54 lane set as
     "%rsi grep=8 ... + rbx spill" counting the spill store
     as an 8th text hit, the lane reads are the same seven);
     %rdi grep=2 (walk floors); [peer+0xa0] grep=0 (no
     filter). Contrast 0x54 s347 (byte-shape twin: same
     pair-walk/envelope-id/incl-sender -- ONLY scratch slots
     [rbp+0x530]/[rbp+0xe40]/[rbp+0x960] vs 0x54's
     [rbp+0x520]/[rbp+0xe30]/[rbp+0x950], maker 0x1402304d0
     vs 0x1402303a0, reply stamp 0x24 vs 0x23, vt
     0x140bae8b0 vs 0x140b6b558 differ; 0x54 has NO tail
     scratch and neither does 0x55 -- both end @+0x45) and
     0x53 s346 (same envelope-id shape + 12B tail scratch,
     ends @+0x54) and 0x52 s345 (CLIENT dword ids, NO envelope
     read) -- 0x55 forwards the ENVELOPE u16 as the S2C id
     word (transport-derived; packet ids +0x10/+0x14 ride as
     payload r8d/r9d instead) and includes the sender.
     S2C 0x55 teleport_player (vt 0x140b81218 slot0
     0x14021ffe0, alloc 0x38) is stamp collision. S2C 0x24
     receiver leg @0x140864558 head walked
     (session348_s2c24_recv.txt, JT idx35 pefile; callee
     0x14077a660 E8=1 SOLE @0x1408645d9 census stands,
     .pdata 0x14077a660-0x14077a6c4 pefile owner head --
     FULL body NOT re-walked; SYMBOLS-F:489 s204 load_coal
     apply stands (tentative gloss -- wire semantic
     unconfirmed beyond body)). Check-only mirror only;
     delete before real header merge if the name would
     collide. */
typedef struct __attribute__((packed)) pw_f_c2s_load_coal_s348_note {
    void* vtable;               /* +0x00 vt 0x140af8a58 (COL 0x140bdc008 TD RVA 0xcd3168 -> TD 0x140cd3168 .?AUc_client_to_server_request_load_coal@@ pefile this session; slot0 0x140233ea0 TRUE-.pdata qword=3 SHARED) */
    uint64_t subtype;           /* +0x08: 0x55 (85) */
    int32_t f10;                /* +0x10 lane dword: factory qword seed r14 @0x140236581 (dead on sufficient streams -- overwritten by codec read-path store). Codec guard @0x140233eb0/c1 jb lane-skip -> @0x140233edc (lane untouched short-stream, next lane RUNS). read @0x140233eb9-bb / write @0x140233eca-ce. Host read r8d=[ev+0x10] @0x14085b137 -> maker +0x14 verbatim (no range gate host-side). Wire 4B. */
    int32_t f14;                /* +0x14 lane dword: factory qword seed @+0x14 (dead). Codec guard @0x140233ee2/f3 jb lane-skip -> @0x140233f0e. read @0x140233eeb-ed / write @0x140233efc-00. Host read r9d=[ev+0x14] @0x14085b133 -> maker +0x18 verbatim. Wire 4B. */
    int32_t f18;                /* +0x18 lane dword: factory qword seed @+0x18 (dead). Codec guard @0x140233f14/f25 jb lane-skip -> @0x140233f40. read @0x140233f1d-1f / write @0x140233f2e-32. Host scratch-copies [ev+0x18] (movsd low qword) -> [rbp+0x960] @0x14085b0f2-f7 -> maker stack20 -> S2C +0x1c/+0x20 (bit-verbatim). Wire 4B (second half of the 8B scratch qword is +0x1c below). */
    int32_t f1c;                /* +0x1c lane dword: factory qword seed @+0x1c (dead). Codec guard @0x140233f46/f57 jb lane-skip -> @0x140233f72. read @0x140233f4f-51 / write @0x140233f60-64. Host second half of the 8B scratch (movsd covers ev+0x18..+0x1f verbatim @0x14085b0f2-f7); +0x20 is the separate dword scratch store @0x14085b0ff-102. Wire 4B. */
    int32_t f20;                /* +0x20 lane dword: factory qword seed @+0x20 (dead). Codec guard_short jb -> item-sub tail @0x140233fce @0x140233f7b/f8c (lane untouched + remaining dword lane skipped). read @0x140233f81-83 / write @0x140233f92-96. Host scratch dword [ev+0x20] -> [rbp+0x968] @0x14085b0ff-102 -> maker stack20 second half -> S2C +0x24. Wire 4B. */
    int32_t f24;                /* +0x24 lane dword: factory dword seed? (qword @+0x28 sub-head dword covers +0x28 only; +0x24 covered by qword @+0x20 -- dead). Codec guard @0x140233fa4 jb -> item-sub tail @0x140233fce (lane untouched short-stream). read @0x140233fb3-b5 / write @0x140233fbf-c3. Host read [ev+0x24]->[rsp+0x28] @0x14085b120-23 -> maker +0x28 verbatim. Wire 4B. */
    uint8_t item_sub_28[25];    /* +0x28..+0x40 item-sub block {3 dwords + ==1 bool + unaligned dword + dword + ==1 bool} (factory seeds r14 @+0x2c @0x14023658d + 0xffffff00 @+0x34 @0x140236591 + 0xff @+0x38 @0x140236598 + r14d @+0x3c @0x14023659c + byte 0 @+0x40 @0x1402365a0 -- ALL dead on sufficient streams). Codec CALL 0x14021d3f0 @0x140233fd2 lea [ev+0x28] (22B wire spanning 25B incl 3B intra gap @field+0x35-relative; lane map carried from s339 FULL walk, body NOT re-walked as a finding). Host forwards BY-POINTER rbx=lea[ev+0x28] @0x14085b0df -> maker stack30 24B copy -> S2C +0x2c/+0x3c/+0x44. */
    uint8_t gap_41[3];          /* +0x41..+0x43 codec-untouched inter-block gap (between sub-end bool +0x40-field and +0x44 bool lane; do NOT invent lanes). */
    uint8_t f44;                /* +0x44 bool lane (factory byte 0 @0x1402365a8 dead). Codec ==1-norm sete @0x140233fd7-df (read >=1 / write @0x14023401c). Host forwards RAW byte movzbl @0x14085b113-17 -> maker +0x48 (norm is receiver/codec-side only). Wire 1B. End +0x45 <= alloc 0x48, 3B tail slack (+0x45..+0x47 NOT a field -- sizeof below is 0x45, alloc differs by slack). */
};                              /* packed: sizeof == 0x45 (fields modeled explicitly; tail pad +0x45..+0x47 NOT a field -- alloc 0x48 != sizeof by 3B). S2C 0x24 twin is a DIFFERENT class (vt 0x140bae8b0, maker 0x1402304d0, alloc 0x50, SHARED 3-home S2C codec 0x140225610, wire 49B) -- do not merge; prior TYPES-F s196/s263 blocks stand verbatim. */
static inline void pw_f_s348_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */

/* session349 (2026-12-10 10:02 UTC): C2S 0x56 set_manual_door object
   (worker-F; check-only mirror for syntax verification -- DELETE this
   block before any real header merge if the pw_f_c2s_set_manual_door_s349_note
   name would collide; prior TYPES-F rows stand verbatim: s192 door192
   @L4966 and s2c set_manual_door @L2702 -- do NOT merge or replace them).
   Object: vt 0x140b1ca50 (COL 0x140bd4de8 TD RVA 0xcccab0 -> TD 0x140cccab0
   .?AUc_client_to_server_request_set_manual_door@@ pefile this session,
   slot0 0x140234040 NO-.pdata gap entry qword=1 single-home @vt pefile
   this session). Host case @0x14085b171 (JT idx85, dispatcher
   0x140855e20 owner .pdata 0x140855e20-0x14085e91c) is the UNGATED
   pair-walk incl sender + ENVELOPE-u16 id: lea 0x540(%rbp) pair-walk
   init @0x14085b171, has-more je 0x14085d772 @0x14085b1ac, loop
   @0x14085b1b2 elem 0x1408af590, queue rcx=[elem+0x108]+0x18
   @0x14085b1d7-de (NO sender compare -- sender INCLUDES own queue),
   scratch [rbp+0x970] from [ev+0x18]/[ev+0x20] @0x14085b1c1-d1,
   byte [ev+0x25] RAW ->[rsp+0x30] @0x14085b1e2-e6, byte [ev+0x24]
   RAW ->[rsp+0x28] @0x14085b1ea-ee, stack20=lea scratch
   @0x14085b1f2-f9, r9d=[ev+0x14] @0x14085b1fe, r8d=[ev+0x10]
   @0x14085b202, edx=movzwl envelope @0x14085b206, call maker
   0x140230600 @0x14085b20b (E8=1 SOLE); advance/has-more
   @0x14085b217/22a jne loop; exit jmp 0x14085d772 @0x14085b237.
   ZERO 0x140296910/0x1401e7ce0/0x1401e7d70/[peer+0xa0] in
   case+factory+codecs+maker (own grep=0). Envelope %r13 grep=1
   (id load @0x14085b206 ONLY, never compared); sender %r12 grep=0
   (never read); %rsi grep=6 (ev lanes @0x14085b1c1/1ce/1e2/1ea/1fe/202
   -- own count this session); %rdi grep=2 (walk floors).
   Contrast 0x55 s348 / 0x54 s347 (same envelope-id pair-walk shape
   but item-sub + [ev+0x24] dword + [ev+0x44] bool lane set, ends
   @+0x45) and 0x53 s346 (same shape + tail scratch): 0x56 has NO
   item-sub ptr, TWO bool bytes @+0x24/+0x25, 12B scratch
   ev+0x18..+0x23, codec end +0x26. S2C 0x56 teleport_dynamic_object
   (vt 0x140bae260 COL 0x140be6d80 TD 0x140cd23a0 slot0 0x1402200d0,
   alloc 0x38) is stamp collision. S2C 0x92 receiver leg @0x1408652b7
   head walked (session349_s2c92_recv.txt, JT idx145 pefile; callee
   0x14077aaf0 E8=1 SOLE @0x140865326 census stands, .pdata frag
   0x14077aaf0-0x14077abb6 pefile owner head -- FULL body NOT
   re-walked; SYMBOLS-F s200 manualdoor apply stands). Check-only
   mirror only; delete before real header merge if the name would
   collide. */
typedef struct __attribute__((packed)) pw_f_c2s_set_manual_door_s349_note {
    void* vtable;               /* +0x00 vt 0x140b1ca50 (COL 0x140bd4de8 TD RVA 0xcccab0 -> TD 0x140cccab0 .?AUc_client_to_server_request_set_manual_door@@ pefile this session; slot0 0x140234040 NO-.pdata gap entry qword=1 single-home @vt pefile this session) */
    uint64_t subtype;           /* +0x08: 0x56 (86) */
    int32_t f10;                /* +0x10 lane dword: factory qword seed r14 @0x1402365d7 (dead on sufficient streams -- overwritten by codec read-path store). Codec guard @0x14023404d/51/66 jb lane-skip -> @0x14023407f (lane untouched short-stream, next lane RUNS). read @0x140234057-59 / write @0x14023406c-70 @0x140234040. Host read r8d=[ev+0x10] @0x14085b202 -> maker +0x14 verbatim (no range gate host-side). Wire 4B. */
    int32_t f14;                /* +0x14 lane dword: factory qword seed @+0x14 (dead). Codec guard @0x140234088/8c jb lane-skip -> @0x1402340ba. read @0x140234092-94 / write @0x1402340a4-a8. Host read r9d=[ev+0x14] @0x14085b1fe -> maker +0x18 verbatim. Wire 4B. */
    int32_t f18;                /* +0x18 lane dword: factory qword seed @+0x18 (dead). Codec guard @0x1402340c0/c4 jb lane-skip -> @0x1402340f2. read @0x1402340ca-cc / write @0x1402340dc-e0. Host scratch-copies [ev+0x18] (movsd low qword) -> [rbp+0x970] @0x14085b1c1-c6 -> maker stack60 -> S2C +0x1c (bit-verbatim). Wire 4B (second half of the 8B scratch qword is +0x1c below). */
    int32_t f1c;                /* +0x1c lane dword: factory qword seed @+0x1c (dead). Codec guard @0x1402340f8/fc jb lane-skip -> @0x14023412a. read @0x140234102-104 / write @0x140234114-18. Host second half of the 8B scratch (movsd covers ev+0x18..+0x1f verbatim @0x14085b1c1-c6); +0x20 is the separate dword scratch store @0x14085b1ce-d1. Wire 4B. */
    int32_t f20;                /* +0x20 lane dword: factory dword seed r14d @+0x20 @0x1402365df (dead). Codec guard_short jb -> bool head @0x140234162 @0x140234130/134 (lane untouched short-stream). read @0x14023413a-3c / write @0x14023414c-50. Host scratch dword [ev+0x20] -> [rbp+0x978] @0x14085b1ce-d1 -> maker stack60 second half -> S2C +0x24. Wire 4B. */
    uint8_t f24;                /* +0x24 bool lane: factory word seed 0 @+0x24 @0x1402365e3 (dead -- covers both bools). Codec ==1-norm sete @0x140234162-67 (read guard jb skip -> norm-store @0x1402341ae; write @0x140234199). Host forwards RAW byte movzbl @0x14085b1ea-ee -> maker +0x28 (norm is receiver/codec-side only). Wire 1B. */
    uint8_t f25;                /* +0x25 bool lane: factory word seed 0 @+0x24 @0x1402365e3 (dead -- high byte). Codec ==1-norm sete @0x1402341c0-c5 (read guard jb -> norm-store @0x140234217; write @0x140234207). Host forwards RAW byte movzbl @0x14085b1e2-e6 -> maker +0x29. Wire 1B. End +0x26 <= alloc 0x28, 2B tail slack (+0x26..+0x27 NOT a field -- sizeof below is 0x26, alloc differs by slack). */
};                              /* packed: sizeof == 0x26 (fields modeled explicitly; tail pad +0x26..+0x27 NOT a field -- alloc 0x28 != sizeof by 2B). S2C 0x92 twin is a DIFFERENT class (vt 0x140b823a0, maker 0x140230600, alloc 0x30, codec 0x1402257f0, wire 24B) -- do not merge; prior TYPES-F s192/s200 rows stand verbatim. */
static inline void pw_f_s349_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session350 (2026-12-10 10:15 UTC): C2S 0x57 launch_flare object
   (worker-F; check-only mirror for syntax verification -- DELETE this
   block before any real header merge if the pw_f_c2s_launch_flare_s350_note
   name would collide; prior TYPES-F rows stand verbatim -- do NOT merge
   or replace them).
   Object: vt 0x140af4310 (COL 0x140bf1d68 TD RVA 0xcda7b0 -> TD 0x140cda7b0
   .?AUc_client_to_server_request_launch_flare@@ pefile this session,
   slot0 0x140234230 NO-.pdata gap entry qword=1 single-home @vt pefile
   this session). Host case @0x14085b23c (JT idx86, dispatcher
   0x140855e20 owner .pdata 0x140855e20-0x14085e91c) is UNGATED
   lookup+spawn+defuse+double-broadcast: [r15+0x18458] count/get/
   deref scan @0x14085b246-2d6 (count 0x14019dd90, get 0x1408b0b80,
   deref 0x14017b3b0 -- r14d<-count-of-matches, r12<-first-match
   object, kept iff r14d>=0x20), cmp 0x20 %r14d @0x14085b2d8 jb
   0x14085b2eb (threshold miss -> skip defuse, spawn still proceeds),
   defuse call 0x14053c8b0(rcx=r12) @0x14085b2e6 (helper body NOT
   walked; E8=4 census), vec238 helper chain on ev+0x10 @0x14085b2f2-
   32c, kind select r8d 0x39/0x44/0x3f-calc @0x14085b37f-a6 (three
   ev bytes +0x3c/+0x41/+0x3d -- do NOT cite as envelope), spawn
   0x140546360 + register 0x140546400 + teardown 0x14053c8c0,
   [obj+0x98] test @0x14085b4b4 je 0x14085b522 (spawned-object-null
   -> skip both broadcasts' blob), broadcast A (S2C 0x4d add_object
   via maker 0x14022d560 @0x14085b5bd, E8=7 census, sender-excluded
   [peer+0xa0]!=0 skip @0x14085b57f) then broadcast B (S2C 0x93
   launch_flare via maker 0x1402306f0 @0x14085b69b, E8=1 SOLE,
   NO peer filter, gated on [ev+0x3c]!=0 @0x14085b5f6 je 0x14085d766);
   exits jmp 0x14085d766 @0x14085b5fa-jmp (three edges: je @0x14085b5fa,
   je @0x14085b633, jmp @0x14085b6c7 -- do NOT merge with 0x14085d772).
   ZERO 0x140296910/0x1401e7ce0/0x1401e7d70/0x1402bca30/envelope-read
   in case proper (own grep=0 each; %r13 grep=0; %r12 is the
   first-match OBJECT @0x14085b2c0, NOT the dispatcher sender peer
   which is clobbered @0x14085b241 -- do NOT cite r12 as sender past
   the gate-less head); [peer+0xa0] grep=1 (broadcast-A skip ONLY,
   broadcast-B unfiltered -- do NOT generalise). Check-only mirror
   only; delete before real header merge if the name would
   collide. */
typedef struct __attribute__((packed)) pw_f_c2s_launch_flare_s350_note {
    void* vtable;               /* +0x00 vt 0x140af4310 (COL 0x140bf1d68 TD RVA 0xcda7b0 -> TD 0x140cda7b0 .?AUc_client_to_server_request_launch_flare@@ pefile this session; slot0 0x140234230 NO-.pdata gap entry qword=1 single-home @vt pefile this session) */
    uint64_t subtype;           /* +0x08: 0x57 (87) */
    uint8_t blk10[24];          /* +0x10..+0x27 24B block (factory r14 seeds @+0x10/+0x18/+0x20 dead). Codec 24B movups/movsd guard rem>=0x18 @0x14023423d-53 read / @0x140234263-75 write (short-stream jb skips block, later lanes STILL RUN). Host by-pointer helper input lea [rsi+0x10] @0x14085b306 ONLY (vec238 chain, helper bodies NOT walked) + broadcast-B copy movups [ev+0x10]->[rbp+0x1180] @0x14085b665-69 -> maker [obj+0x10/+0x18/+0x20]. Wire 24B. */
    uint8_t blk28[12];          /* +0x28..+0x33 12B block {movsd + dword stride 12} (factory r14 seed @+0x28 dead qword overlap). Codec 12B guard rem>=0xc @0x140234290-a7 read / @0x1402342ad-c5 write (short-stream jb skips, later lanes RUN). Host movsd [ev+0x28]->[rbp+0xc0] @0x14085b30f-14 + dword [ev+0x30]->[rbp+0xc8] @0x14085b31c-1f (vec238 lane) AND broadcast-B copy [rbp+0x990] @0x14085b64f-5f -> maker +0x28..+0x30. Wire 12B. */
    int32_t f34;                /* +0x34 lane dword: factory r14 seed overlap @+0x30 high dword (dead). Codec guard rem>=4 @0x1402342de-ea read / @0x1402342f0-fe write (short-stream jb skips to bool head). Host movss [ev+0x34]->xmm3 @0x14085b688 -> maker [obj+0x34] float. Wire 4B. */
    int32_t f38;                /* +0x38 lane dword: factory 0xffffffff @+0x38 @0x140236628 (dead on sufficient streams). Codec guard rem>=4 @0x140234316-22 read / @0x140234328-36 write. Host [ev+0x38]->spawned [obj+0xb0] @0x14085b3bc-bf (post-spawn store, spawn bodies NOT walked). Wire 4B. */
    uint8_t f3c;                /* +0x3c bool lane: factory 0 @+0x3c @0x14023662f (dead). Codec ==1-norm sete @0x140234348-51 (read jb -> norm-store; write @0x140234381). Host cmpb @0x14085b385 (kind-select leg 1) + cmpb @0x14085b5f6 (broadcast-B gate; RAW byte, norm is codec-side). Wire 1B. */
    uint8_t f3d;                /* +0x3d bool lane: factory 0 @+0x3d (dead, word seed covers). Codec ==1-norm @0x1402343aa-b2 (norm-store; write @0x1402343ec). Host movzbl -> neg/sbb/add kind calc @0x14085b399-a2 -> r8d (spawn kind selector). Wire 1B. */
    uint8_t f3e;                /* +0x3e bool lane: factory 0 @+0x3e (dead). Codec ==1-norm @0x140234415-1a. Host movzbl [ev+0x3e]->spawned [obj+0xb4] @0x14085b3c5-c9. Wire 1B. */
    uint8_t f3f;                /* +0x3f bool lane: factory 0 @+0x3f (dead). Codec ==1-norm @0x140234475-7a. Host movzbl [ev+0x3f]->spawned [obj+0xb5] @0x14085b3cf-d3. Wire 1B. */
    uint8_t f40;                /* +0x40 bool lane: factory 0 @+0x40 hi-byte (dead). Codec ==1-norm @0x1402344d1-d8. Host movzbl [ev+0x40]->spawned [obj+0xb6] @0x14085b3d9-dd. Wire 1B. */
    uint8_t f41;                /* +0x41 bool lane: factory 0 @+0x41 (dead). Codec ==1-norm @0x14023453b-40 (read norm-store @0x140234592-99 / write @0x140234582; rets @0x14023456d/@0x14023459d). Host cmpb [ev+0x41] @0x14085b38b (kind-select leg 2; RAW). Wire 1B. End +0x42 <= alloc 0x48, 6B tail slack (+0x42..+0x47 NOT a field -- sizeof below is 0x42, alloc differs by slack). */
};                              /* packed: sizeof == 0x42 (fields modeled explicitly; tail pad +0x42..+0x47 NOT a field -- alloc 0x48 != sizeof by 6B). S2C 0x93 twin is a DIFFERENT class (vt 0x140ba36a0, maker 0x1402306f0, alloc 0x38, codec 0x140225a10, SHARED 3-home -- do not merge); S2C 0x4d broadcast-A twin is a DIFFERENT class (vt 0x140b9d320, maker 0x14022d560, alloc 0x28, codec 0x14021ffa0, SHARED 6-home -- do not merge). */
static inline void pw_f_s350_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session351 (2026-12-10 10:15 UTC): C2S 0x58 launch_glowstick object
   (worker-F; check-only mirror for syntax verification -- DELETE this
   block before any real header merge if the
   pw_f_c2s_launch_glowstick_s351_note name would collide; prior
   TYPES-F rows stand verbatim -- do NOT merge or replace them).
   Object: vt 0x140b61970 (COL 0x140bf20e8 TD RVA 0xcd6b60 -> TD
   0x140cd6b60 .?AUc_client_to_server_request_launch_glowstick@@ pefile
   this session, slot0 0x140225a10 NO-.pdata gap entry qword=3 SHARED
   codec pefile this session). Host case @0x14085b6cc (JT idx87,
   dispatcher 0x140855e20 owner .pdata 0x140855e20-0x14085e91c) is
   UNGATED lookup+spawn+defuse+SINGLE-broadcast: [r15+0x18458]
   count/get/deref scan @0x14085b6d6-766 (count 0x14019dd90, get
   0x1408b0b80, deref 0x14017b3b0 -- r14d<-count-of-matches,
   r12<-first-match object, kept iff r14d>=0x20), cmp 0x20 %r14d
   @0x14085b768 jb 0x14085b77b (threshold miss -> skip defuse, spawn
   still proceeds), defuse call 0x14053c8b0(rcx=r12) @0x14085b776
   (helper body NOT walked; E8=4 census), vec238 helper chain on
   ev+0x10 @0x14085b77b-80a, kind FIXED r8d=0x47 @0x14085b80f (NO
   ev-byte select -- contrast 0x57 s350 four-value select), spawn
   0x140546360 + register 0x140546400 + teardown 0x14053c8c0, ONE
   post-spawn store [ev+0x34]->[obj+0xb0] @0x14085b82b-2e + const
   store 0x1a5e0->[obj+0x428] @0x14085b8b3 (semantics NOT claimed),
   broadcast (S2C 0x4d add_object via maker 0x14022d560 @0x14085b9fd,
   E8=7 census, sender-excluded [peer+0xa0]!=0 skip @0x14085b9bf);
   exit jmp 0x14085d76e @0x14085ba3a after r13 restore
   @0x14085ba36 (the ONLY %r13 text hit in case proper -- envelope
   NEVER read as input; do NOT merge with 0x57's 0x14085d766).
   ZERO 0x140296910/0x1401e7ce0/0x1401e7d70/0x1402bca30 in case
   proper (own grep=0 each); %r12 is first-match @0x14085b750 then
   lea [r15+0x18590] @0x14085b834 -- NOT the dispatcher sender peer
   which is clobbered @0x14085b6d1 (do NOT cite r12 as sender);
   [peer+0xa0] grep=1 (broadcast skip ONLY). NO broadcast-B leg, NO
   [ev+0x3c] gate (contrast 0x57 s350). Check-only mirror only;
   delete before real header merge if the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_launch_glowstick_s351_note {
    void* vtable;               /* +0x00 vt 0x140b61970 (COL 0x140bf20e8 TD RVA 0xcd6b60 -> TD 0x140cd6b60 .?AUc_client_to_server_request_launch_glowstick@@ pefile this session; slot0 0x140225a10 NO-.pdata gap entry qword=3 SHARED codec pefile this session) */
    uint64_t subtype;           /* +0x08: 0x58 (88) */
    uint8_t blk10[24];          /* +0x10..+0x27 24B block (factory r14 seeds @+0x10/+0x18/+0x20 dead). Codec 24B movups/movsd guard rem>=0x18 @0x140225a1c-31 read / @0x140225a38-4d write (short-stream jb skips block, later lanes STILL RUN). Host by-pointer helper input lea [rsi+0x10] @0x14085b796 ONLY (vec238 chain, helper bodies NOT walked). Wire 24B. */
    uint8_t blk28[12];          /* +0x28..+0x33 12B block {movsd + dword stride 12} (factory r14 seed @+0x28 dead qword overlap). Codec 12B guard rem>=0xc @0x140225a64-79 read / @0x140225a7e-95 write (short-stream jb skips, later lanes RUN). Host movsd [ev+0x28]->[rbp+0xb0] @0x14085b79f-a4 + dword [ev+0x30]->[rbp+0xb8] @0x14085b7ac-af (vec238 lane) AND by-pointer lea [rsi+0x28] x2 @0x14085b913/@0x14085b955 (spawn-store + 0x1a7180 arg). Wire 12B. */
    int32_t f34;                /* +0x34 lane dword: factory 0xffffffff @+0x34 @0x14023667b (dead on sufficient streams). Codec guard rem>=4 @0x140225aa4-a7 read [rax]->[r8+0x34] @0x140225ab3-b5 / write @0x140225ac3-cb (short-stream jb -> ret @0x140225ad6). Host dword [ev+0x34]->spawned [obj+0xb0] @0x14085b82b-2e (ONLY post-spawn ev store). Wire 4B. End +0x38 == alloc 0x38 EXACT-FIT, zero slack. */
};                              /* packed: sizeof == 0x38 (0x10 header + 24B + 12B + 4B; alloc 0x38 == sizeof, NO tail slack -- contrast 0x57 alloc 0x48 vs wire end +0x42). S2C 0x93 twin is a DIFFERENT class (vt 0x140ba36a0, maker 0x1402306f0, alloc 0x38, codec 0x140225a10 SHARED 3-home -- do not merge vt; wire shapes coincide at 40B). C2S spawn_coal third home (vt 0x140b05db0) is a DIFFERENT class sharing the codec body -- do not merge. */
static inline void pw_f_s351_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session352 (2026-12-10 10:10 UTC): C2S 0x59 map_vehicle_pressed object
   (worker-F; check-only mirror for syntax verification -- DELETE this
   block before any real header merge if the
   pw_f_c2s_map_vehicle_pressed_s352_note name would collide; prior
   TYPES-F rows stand verbatim -- do NOT merge or replace them).
   Object: vt 0x140b91748 (COL 0x140be7238 TD RVA 0xce4fd0 -> TD
   0x140ce4fd0 .?AUc_client_to_server_request_map_vehicle_pressed@@ pefile
   this session, slot0 0x14021de90 NO-.pdata gap entry qword=38 SHARED
   single-i32 codec pefile this session; CONFLICTS.md:502 stands). Host
   case @0x14085ba3f (JT idx88, dispatcher 0x140855e20 owner .pdata
   0x140855e20-0x14085e91c) is an UNGATED DIRECT-CALL stub: rcx=
   [r15+0xce190]+0x38 @0x14085ba3f-46, r9d=envelope u16 [r13+0x10]
   @0x14085ba4f (sole %r13 read as DATA, never compared), r8=rdi
   @0x14085ba54, rdx=r14 @0x14085ba57, stack20=rsi(ev ptr) @0x14085ba4a,
   call 0x14078b7b0 @0x14085ba5a (E8=1 SOLE census, TRUE .pdata
   0x14078b7b0-0x14078be60 pefile -- head walked only this session,
   body NOT walked), jmp 0x14085d772 @0x14085ba5f. ZERO pair-walk,
   ZERO [peer+0xa0], ZERO 0x140296910/0x1401e7ce0/0x1401e7d70 (own
   grep=0 each); %r12 grep=0 (sender resolved @0x140855ee2 never read
   in case); NO S2C reply leg minted in case (callee fan-out NOT
   walked). Contrast 0x58 s351 (lookup+spawn+add_object broadcast, NO
   envelope read -- 0x59 has NO lookup/spawn, envelope IS forwarded).
   Factory @0x140236195 (alloc 0x18, stamp 0x59, vt 0x140b91748,
   inline slot0 vcall @0x1402361c8 + jmp 0x140234fce append -- fce leg,
   contrast fc3 legs s339-s351; do NOT generalise). Check-only mirror
   only; delete before real header merge if the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_map_vehicle_pressed_s352_note {
    void* vtable;               /* +0x00 vt 0x140b91748 (COL 0x140be7238 TD RVA 0xce4fd0 -> TD 0x140ce4fd0 .?AUc_client_to_server_request_map_vehicle_pressed@@ pefile this session; slot0 0x14021de90 NO-.pdata gap entry qword=38 SHARED single-i32 codec pefile this session) */
    uint64_t subtype;           /* +0x08: 0x59 (89) */
    int32_t f10;                /* +0x10 lane dword: factory r14d @+0x10 @0x1402361bb (dead on sufficient streams). Codec guard rem>=4 @0x14021de90-97 single jb->ret (read [rax]->[rcx+0x10] @0x14021dea3-a6 / write @0x14021deb4-bc, cursor+=4 both arms; NO next lane). Host case NEVER reads [ev+0x10] (own read of @0x14085ba3f-64: whole ev ptr goes in stack20; the dword is consumed only inside callee 0x14078b7b0, body NOT walked). Wire 4B. Object end +0x14 <= alloc 0x18 (4B tail slack). */
};                              /* packed: sizeof == 0x14 (0x10 header + 4B; alloc 0x18 != sizeof by 4B tail slack -- contrast 0x58 alloc 0x38 EXACT-FIT). S2C 0x59 collision (vt 0x140b72480 set_time_of_day_stepping, slot0 0x140220640) is a DIFFERENT class sharing ONLY the stamp value -- do not merge vt/codec. The codec body serves 37 other homes (qword=38) -- cite the vt, not the codec, for the class. */
static inline void pw_f_s352_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session353 (2026-12-10 10:20 UTC): C2S 0x5a damage_player object
   (worker-F; check-only mirror for syntax verification -- DELETE this
   block before any real header merge if the
   pw_f_c2s_damage_player_s353_note name would collide; prior
   TYPES-F rows stand verbatim -- do NOT merge or replace them).
   Object: vt 0x140ba9e48 (COL 0x140bf0cd0 TD RVA 0xcd8c38 -> TD
   0x140cd8c38 .?AUc_client_to_server_request_damage_player@@ pefile
   this session, slot0 0x14021de90 NO-.pdata gap entry qword=38 SHARED
   single-i32 codec pefile this session; CONFLICTS.md:516 stands). Host
   case @0x14085ba64 (JT idx89, dispatcher 0x140855e20 owner .pdata
   0x140855e20-0x14085e91c) is an UNGATED ENVELOPE-KEYED LOOKUP + FLOAT
   SUBTRACT: edx=envelope u16 [r13+0x10] @0x14085ba64, rcx=rdi
   @0x14085ba69, call 0x14023f660 @0x14085ba6c (E8=12 census pefile;
   lookup head @0x14023f660 walked this session: ring at rcx+0x1d8 cap
   +0x1e0 head +0x1e4 count +0x1e8, cmp [peer+0x80],dx @0x14023f691,
   null on miss), test rax,rax je 0x14085d772 @0x14085ba71-74;
   rax=[rax+0x98] @0x14085ba7a null je 0x14085d772 @0x14085ba81-84;
   xmm0=[rax+0x3f4] subss [rsi+0x10] movss->[rax+0x3f4]
   @0x14085ba8a-97 (server record float SUBTRACTED by the client dword
   bit pattern -- NO finite/range/clamp gate in case proper);
   jmp 0x14085d772 @0x14085ba9f. ZERO pair-walk, ZERO [peer+0xa0],
   ZERO 0x140296910/0x1401e7ce0/0x1401e7d70 (own grep=0 each);
   %r12 grep=0 (dispatcher sender resolved @0x140855ee2 never read in
   case); NO S2C reply leg minted in case (no maker call; the ONLY call
   is the lookup). Contrast 0x59 s352 (direct-call stub, envelope
   FORWARDED as r9d data, ev dword never read in case -- here envelope
   is the LOOKUP KEY and ev+0x10 IS read as the subtract operand),
   contrast 0x58/0x57 s351/s350 (lookup+spawn+broadcast, sender record
   untouched by packet lane -- here the packet float lands directly on
   the looked-up server record [+0x3f4]). S2C 0x5a collision
   (vt 0x140b0d2b0 set_weather_parameters, slot0 0x140220300) is a
   DIFFERENT class sharing ONLY the stamp value -- heads walked this
   session as collision controls. Factory @0x1402361d0 (alloc 0x18,
   stamp 0x5a, vt 0x140ba9e48, inline slot0 vcall @0x140236203 + jmp
   0x140234fce append -- fce leg, contrast fc3 legs s339-s351; do NOT
   generalise). Check-only mirror only; delete before real header merge
   if the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_damage_player_s353_note {
    void* vtable;               /* +0x00 vt 0x140ba9e48 (COL 0x140bf0cd0 TD RVA 0xcd8c38 -> TD 0x140cd8c38 .?AUc_client_to_server_request_damage_player@@ pefile this session; slot0 0x14021de90 NO-.pdata gap entry qword=38 SHARED single-i32 codec pefile this session) */
    uint64_t subtype;           /* +0x08: 0x5a (90) */
    int32_t f10;                /* +0x10 lane dword, host-read as float bits: factory r14d @+0x10 @0x1402361f6 (dead on sufficient streams). Codec guard rem>=4 @0x14021de90-97 single jb->ret (read [rax]->[rcx+0x10] @0x14021dea3-a6 / write @0x14021deb4-bc, cursor+=4 both arms; NO next lane). Host case READS [rsi+0x10] as the subss operand @0x14085ba92 (own read) -- the client packet float is subtracted from the looked-up server record [+0x3f4] with NO finite/range/clamp gate in case proper. Wire 4B. Object end +0x14 <= alloc 0x18 (4B tail slack). */
};                              /* packed: sizeof == 0x14 (0x10 header + 4B; alloc 0x18 != sizeof by 4B tail slack). S2C 0x5a collision (vt 0x140b0d2b0 set_weather_parameters, slot0 0x140220300) is a DIFFERENT class sharing ONLY the stamp value -- do not merge vt/codec. The codec body serves 37 other homes (qword=38) -- cite the vt, not the codec, for the class. NOTE the S2C-dispatcher idx89 leg @0x14086158d (SYMBOLS-A:966) reads [msg+0x18]/[msg+0x1c] past this 0x18 alloc -- that is the S2C-side exposure, NOT walked here; do NOT cite it as host-case behaviour. */
static inline void pw_f_s353_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session354 (2026-12-10 10:30 UTC): C2S 0x5b extinguish_vehicle_body_fire object
   (worker-F; check-only mirror for syntax verification -- DELETE this
   block before any real header merge if the
   pw_f_c2s_extinguish_vehicle_body_fire_s354_note name would collide; prior
   TYPES-F rows stand verbatim -- do NOT merge or replace them; s121 block
   pw_f_c2s_request_extinguish_vehicle_body_fire @TYPES-F:2338 stands).
   Object: vt 0x140b162b0 (COL 0x140beead8 TD RVA 0xce2680 -> TD
   0x140ce2680 .?AUc_client_to_server_request_extinguish_vehicle_body_fire@@
   pefile this session, slot0 0x14021fde0 NO-.pdata gap entry qword=15
   SHARED 2xI32 codec pefile this session; CONFLICTS.md:522 stands).
   Host case @0x14085baa4 (JT idx90, dispatcher 0x140855e20 owner .pdata
   0x140855e20-0x14085e91c) is an UNGATED HOLDER-VALIDATE + LOCAL CLEAR +
   UNCONDITIONAL PAIR-WALK BROADCAST: rcx=lea [r15+0x120d0] (vehicle
   registry) @0x14085baa4, edx=[rax+0x10] @0x14085baab (rax==rsi==event at
   JT entry), call 0x1405571b0 @0x14085baae (E8=7 census pefile; head
   walked this session: ring {items+0x20,cap+0x28,head+0x2c,count+0x30},
   cmp [elem+0x04],edx @0x1405571d8, null on miss), test je 0x14085baf9
   @0x14085bab6-b9 (miss -> pair-walk, NOT a drop tail); rcx=[rax+0xe0]
   null je pair-walk @0x14085babb-c5; call 0x1405493d0 @0x14085bac7
   (E8=19 census; FULL body walked this session: state==5 @+0x10 @0x1405493d0,
   [holder+8]!=0 @0x1405493d6-da, [[holder+8]+0x10]!=0 unsigned @0x1405493df-e3,
   byte@[holder]!=0 fails @0x1405493e5-e8; al=1 ret else al=0), test al
   je pair-walk @0x14085bacc-ce; rcx=[rbx+0xe0]+8 @0x14085bad0-d7,
   call 0x14017b3b0 @0x14085badb (E8=431 census; SYMBOLS-F:536 deref
   single-load mov (%rcx),%rax ret), rdx=lea [rsi+0x14] (comp-key BY
   POINTER) @0x14085bae0, call 0x1404be110 @0x14085bae7 (E8=8 census;
   head walked this session: ring {items+0x00,cap+0x08,head+0x0c,
   count+0x10}, cmp [elem+0x147c],eax=[ev+0x14] @0x1404be13a, null on
   miss), test je pair-walk @0x14085baec-ef; rcx=rax call 0x1404aa960
   @0x14085baf4 (E8=7 census; TRUE .pdata 0x1404aa960-0x1404aa9fb;
   FULL body walked this session: loop over [rbx+0x1220] count calling
   0x1408bdcd0(elem=[rbx+0x1218]+idx*0x68) @0x1404aa990-9d + free/zero
   @0x1404aa9ac-c7 -- LOCAL CLEAR on full chain hit ONLY). Then
   PAIR-WALK @0x14085baf9 ALWAYS (all four failure je land here + hit
   falls through; own read): find_peers 0x1408afea0/90 @0x14085bb07/1a,
   has-more 0x14089d1c0 @0x14085bb2d je 0x14085d772 (empty -> tail);
   per-peer elem 0x1408af590 @0x14085bb47, queue [[peer]+0x108]+0x18
   @0x14085bb4f-56 (NO sender compare, NO [peer+0xa0] filter -- incl
   sender), r8d=[rsi+0x14] @0x14085bb5a, edx=[rsi+0x10] @0x14085bb5e,
   call maker 0x140230940 @0x14085bb61 (S2C 0x99; E8=1 SOLE census;
   FULL body re-verified this session: alloc 0x18, stamp 0x99
   @0x14023096f, vt 0x140b83aa0, zero qword dead, ebx->[obj+0x10]
   @0x140230987, edi->[obj+0x14] @0x14023098b, ring-push grow/div/store);
   advance 0x14089d1e0/has-more @0x14085bb6d/80 loop; exit jmp
   0x14085d772 @0x14085bb89. ZERO 0x140296910/0x1401e7ce0/0x1401e7d70
   (own grep=0 each); %r12 grep=0 (dispatcher sender resolved
   @0x140855ee2 never read in case -- packet fields choose the target);
   %r13 grep=0 (envelope never read -- contrast 0x5a s353). Contrast
   0x5a (envelope-keyed subtract, miss->exit, NO broadcast), 0x59 s352
   (direct-call stub, ev consumed in callee), 0x51 s344 (sender-excluded
   + server-id re-derivation). S2C 0x5b collision (vt 0x140b7d5e0
   set_weather_gust_offset, slot0 0x140220500 swapped-lane codec) is a
   DIFFERENT class sharing ONLY the stamp value -- heads walked this
   session as collision controls. Factory @0x140236687 (alloc 0x18,
   stamp 0x5b, vt 0x140b162b0, inline slot0 vcall @0x1402366ba + jmp
   0x140234fce append -- fce leg, contrast fc3 legs s339-s351; do NOT
   generalise). Check-only mirror only; delete before real header merge
   if the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_extinguish_vehicle_body_fire_s354_note {
    void* vtable;               /* +0x00 vt 0x140b162b0 (COL 0x140beead8 TD RVA 0xce2680 -> TD 0x140ce2680 .?AUc_client_to_server_request_extinguish_vehicle_body_fire@@ pefile this session; slot0 0x14021fde0 NO-.pdata gap entry qword=15 SHARED 2xI32 codec pefile this session) */
    uint64_t subtype;           /* +0x08: 0x5b (91) */
    int32_t vehicle_id10;       /* +0x10 vehicle selector dword: factory qword r14 @+0x10 @0x1402366ad (dead on sufficient streams -- overwritten by codec lane1). Codec lane1 guard rem>=4 @0x14021fdec/fd jb->ret (read [stream+8]->[r8+0x10] @0x14021fdf1-f7 / write @0x14021fe06-0a, cursor+=4). Host case READS [rax+0x10] as the 0x1405571b0 lookup key edx @0x14085baab + forwards [rsi+0x10] as maker edx @0x14085bb5e (own reads). Wire 4B (lane1). */
    int32_t comp_key14;         /* +0x14 comp-key dword: factory qword r14 covers +0x14 (dead). Codec lane2 guard rem>=4 @0x14021fe18-1b jb->ret (read @0x14021fe23-29 / write @0x14021fe37-3f, cursor+=4; short-stream leaves lane2 untouched, lane1 kept). Host case passes lea [rsi+0x14] BY POINTER to 0x1404be110 @0x14085bae0-e7 + forwards [rsi+0x14] as maker r8d @0x14085bb5a (own reads) -- helper derefs [r11] internally @0x1404be137. Wire 4B (lane2). Object end +0x18 == alloc 0x18 EXACT-FIT, zero tail slack. */
};                              /* packed: sizeof == 0x18 (0x10 header + 4B + 4B; alloc 0x18 == sizeof, NO tail slack -- contrast 0x69-style slack; EXACT-FIT like 0x5c-adjacent s220 shapes noted only). S2C 0x99 reply (vt 0x140b83aa0, slot0 SAME 0x14021fde0, maker 0x140230940) is the SAME codec body in the other direction -- cite vt/stamp for direction, not the codec. S2C 0x5b collision (vt 0x140b7d5e0 set_weather_gust_offset, slot0 0x140220500) is a DIFFERENT class sharing ONLY the stamp -- do not merge vt/codec. The codec body serves 14 other homes (qword=15) -- cite the vt, not the codec, for the class. NOTE the S2C-dispatcher idx91 leg @0x1408636ec (lea [r13+0x17fe8], rdx=r14 -> call 0x14058b120, jmp 0x14085f978) is the S2C-side receiver for wire 0x5b COLLISION (set_weather_gust_offset), NOT the 0x99 reply receiver (idx152 @0x1408654ee dual-registry apply per SYMBOLS-A:1113, head re-walked this session for shape only); do NOT cite idx91 as the 0x5b-host reply leg. */
static inline void pw_f_s354_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session355 (2026-12-10 10:29 UTC): C2S 0x5c place_bomb object
   (worker-F; check-only mirror for syntax verification -- DELETE this
   block before any real header merge if the
   pw_f_c2s_place_bomb_s355_note name would collide; prior
   TYPES-F rows stand verbatim -- do NOT merge or replace them; s121 block
   pw_f_c2s_request_place_bomb @TYPES-F:2350 stands).
   Object: vt 0x140b58670 (COL 0x140bc2290 TD RVA 0xcdfb18 -> TD
   0x140cdfb18 .?AUc_client_to_server_request_place_bomb@@
   pefile this session, slot0 0x1402345a0 NO-.pdata gap entry qword=1
   SINGLE-home codec pefile this session). Codec wire past header =
   4+4+12+1+4+128 = 153B (own count), object end +0xa9 <= alloc 0xb0
   (7B tail slack). Host case @0x14085bb8e (JT idx91, dispatcher
   0x140855e20 owner .pdata 0x140855e20-0x14085e91c) is a SENTINEL-
   GATED HOLDER-CHAIN SPAWN + FALLBACK + DIRECT-SPAWN +
   [peer+0xa0]-FILTERED S2C 0x4d broadcast: movl $4,-0x60(%rbp)
   @0x14085bb8e, [ev+0x10]!=-1 je fallback @0x14085bb98-9b,
   [ev+0x14]!=-1 je fallback @0x14085bba1-a5, chain 0x1405571b0
   @0x14085bbb2 / holder-null / 0x1405493d0 validate @0x14085bbd3 /
   0x14017b3b0 @0x14085bbeb / 0x1404be110(lea [rsi+0x14]) @0x14085bbf7
   (all chain misses -> DROP 0x140856d2f, NOT pair-walk -- contrast
   0x5b s354); [ev+0x24] flag: !=0 probe 0x1404acb20(lea [rsi+0x18])
   @0x14085bc16 + vcall *0xb8 x2 + [rax+0x170] frame (0x14019b420
   lea+0x18 pure offset @0x14014019b420-24) + blend 0x14017a260 + spawn
   0x140546360(r8d=0x42) @0x14085bc81; ==0 [comp+0x718] frame + blend
   @0x14085bcba + spawn @0x14085bcd6; fallback arm ([ev+0x28] selector
   @0x14085bce4, -1 -> direct-spawn @0x14085be23 raw [ev+0x30] 128B
   block to 0x140546360 @0x14085be30 + movl $5 mode @0x14085be35;
   else 0x140547050 lookup @0x14085bcfd (miss -> success tail
   0x14085d772) + 3 deref-branch spawns @0x14085bd77/dc8/e1c); join
   @0x14085be3c: null obj -> tail 0x14085d76a (no broadcast);
   0x140546400(rdx=obj, 8 stack leas) @0x14085beb6 + 0x14053c8c0
   (movb $1,[obj+0x5] @0x14053c8c0-c4) + deref @0x14085beca/d3 +
   0x1401a70d0(r8d=mode, rdx=[rax+0x268]) @0x14085bee6; stamps
   [obj+0xe8]=[ev+0x10], [+0xec]=[ev+0x14], [+0x100]=[ev+0x24],
   [+0x104]=[ev+0x18] movsd, [+0x10c]=[ev+0x20], [+0xf0]=[ev+0x28],
   [+0x42c]=(u16)[envelope+0x10] sender word (via [rbp-0x70] spill,
   never compared); attach legs (e8/ec sentinel -> 0x140544870
   comp-attach @0x14085c033 (head: r9d==-1 early-out @0x1405448af-b3);
   else f0 sentinel -> 0x140547050 + 0x140544ca0 @0x14085c077);
   broadcast 0x14085c07c: pair-walk 0x1408afea0/90 + has-more
   0x14089d1c0 (empty -> stale tail 0x140857623); per-peer
   [peer+0xa0]!=0 -> SKIP mint (sole 0xa0 test @0x14085c0d0 -- own
   grep=1; contrast 0x5b incl-sender unfiltered); blob 0x140927280
   @0x14085c0f0 (head: 0xf00000 temp alloc) + maker 0x14022d560
   (S2C 0x4d, edx=[obj+0x98]) @0x14085c10e. ZERO gate head (first insn
   movl $4 @0x14085bb8e -- own read; own grep
   0x140296910/0x1401e7ce0/0x1401e7d70/0x1402bca30 = 0 in case proper);
   NO sender compare; envelope word stamped, not matched. S2C 0x5c
   collision (vt 0x140b4ca38 clear_fow, slot0 0x14008fce0, alloc
   0x10) is a DIFFERENT class sharing ONLY the stamp -- heads walked
   this session as collision controls. Factory @0x1402366c2 alloc
   0xb0 stamp 0x5c vt 0x140b58670 seeds (r14 qwords + 0x3ff0... doubles
   @+0x30/58/80/a8) jmp 0x140236c73 shared tail (THIRD tail shape,
   neither fce @0x140234fce nor fc3 @0x140234fc3 -- do NOT
   generalise). Check-only mirror only; delete before real header merge
   if the name would collide. */
typedef struct __attribute__((packed)) pw_f_c2s_place_bomb_s355_note {
    void* vtable;               /* +0x00 vt 0x140b58670 (COL 0x140bc2290 TD RVA 0xcdfb18 -> TD 0x140cdfb18 .?AUc_client_to_server_request_place_bomb@@ pefile this session; slot0 0x1402345a0 NO-.pdata GAP entry prev 0x140233ea0-0x14023403c next 0x140234950-0x140234a5a, qword=1 SINGLE-home pefile this session) */
    uint64_t subtype;           /* +0x08: 0x5c (92) */
    int32_t vehicle_id10;       /* +0x10 vehicle selector: factory qword r14 @+0x10 @0x1402366e8 (dead on sufficient streams). Codec lane1 dword guard rem>=4 @0x1402345b0-b3 jb skip (read [stream+8]->[r9+0x10] @0x1402345b5-bb / write @0x1402345c8-d0). Host sentinel cmp $-1 je fallback @0x14085bb95-9b + chain lookup key 0x1405571b0 @0x14085bbb2 + stamp [obj+0xe8] @0x14085beeb. Wire 4B. */
    int32_t comp_key14;         /* +0x14 comp key: factory r14 covers +0x14 (dead). Codec lane2 dword guard rem>=4 @0x1402345e9-ec jb skip (read @0x1402345ee-f4 / write @0x1402345ff-07). Host sentinel @0x14085bba1-a5 + by-pointer resolve 0x1404be110(lea [rsi+0x14]) @0x14085bbf0-f7 + stamp [obj+0xec] @0x14085bef5. Wire 4B. */
    uint8_t pos18_block[0x08];  /* +0x18 8B head of the 12B lane (s121 pw_f_pos_pair pos18 stands; byte-array here only so this mirror compiles standalone -- do NOT cite as a new pos-pair type): factory qword r14 @+0x18 (dead). Codec lane3 = movsd 8B @+0x18 + dword @+0x20 (12B span total, guard rem>=0xc @0x140234620-23 jb skip; read movsd @0x140234625-2d + dword @0x140234633-36 / write @0x140234641-53). Host probe 0x1404acb20(lea [rsi+0x18]) @0x14085bc0f-16 (flag!=0 arm) + stamp [obj+0x104] movsd @0x14085bf0a-0f. Wire 8B here + 4B field20 below = 12B lane. */
    int32_t field20;            /* +0x20: factory dword r14d @0x1402366f0 (dead). Codec lane3 second half (dword @+0x20 -- part of the 12B span above, counted once in wire total). Host stamp [obj+0x10c]=[ev+0x20] @0x14085bf18. (Offsets only; wire count in header comment.) */
    uint8_t attach_flag24;      /* +0x24: factory byte 0 @0x1402366f4 (dead). Codec lane4 bool ==1-norm (cmpb $1 @0x140234666 + sete @0x140234670; read guard rem>=1 jb norm-store @0x140234678-7b/b6-bd). Host flag branch cmpb $0 @0x14085bbfc (0->[comp+0x718] frame, !=0->probe) + stamp [obj+0x100] @0x14085beff. Wire 1B. */
    int32_t object_id28;        /* +0x28: factory dword r14d @0x1402366f8 (dead). Codec lane5 dword guard rem>=4 @0x1402346ca-cd jb skip-tail (read @0x1402346d3-d9 / write @0x1402346df-e7). Host fallback selector [ev+0x28] cmp $-1 @0x14085bcf1-44->direct-spawn else 0x140547050 @0x14085bcfd + stamp [obj+0xf0] @0x14085bf22. Wire 4B. */
    uint8_t raw30_block[0x80];  /* +0x30 128B raw block (s121 pw_f_pos_pair pos30 stands; byte-array here only so this mirror compiles standalone -- do NOT cite as a new pos-pair type; 128B is the codec lane, NOT a 12B pair): factory 0x3ff0... seeds @+0x30/+0x58/+0x80/+0xa8 @0x1402366fc/71a/72e/751 (dead on sufficient streams). Codec lane6 tail-jmp 0x140188bb0 @0x1402346f3-fa (guard rem>=0x80 @0x140188bb0-b7, movups x8 @0x140188bc7-c01, cursor+=0x80 @0x140188c05-0a -- helper head walked this session). Host direct-spawn rdx=lea [rsi+0x30] @0x14085be23-30 + blend r8=lea [rsi+0x30] (chain arms). Wire 128B. */
};                              /* packed: sizeof == header 0x10 + 4+4+12+1+4+128 = 0x10+153 = 0xa9 (0xa8 qword seed @+0xa8 overlaps block tail -- packed sizeof truncates to struct end; alloc 0xb0 has 7B tail slack past codec end -- own count. S2C 0x5c collision (vt 0x140b4ca38 clear_fow, slot0 0x14008fce0, alloc 0x10) is a DIFFERENT class sharing ONLY the stamp -- do not merge vt/codec. NOTE the S2C-dispatcher idx91 leg @0x1408636ec is the S2C-side receiver for wire 0x5b COLLISION (set_weather_gust_offset per s354), NOT a place_bomb leg; do NOT cite idx91 as a 0x5c receiver. */
static inline void pw_f_s355_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session356 F-type note: C2S 0x5d detonate_bomb host case + shared codec (check-only mirror).
   Prior TYPES-F s121 rows stand verbatim (pw_f_c2s_request_detonate_bomb +
   pw_f_bomb_obj_fields, TYPES-F.h near line 2361) -- this mirror exists only
   so the offsets below syntax-check standalone; delete before real header
   merge. C2S 0x5d (alloc 0x18, vt 0x140b96148 COL 0x140bdc7a0 TD RVA
   0xcdfe50 -> TD 0x140cdfe50 .?AUc_client_to_server_request_detonate_bomb@@
   pefile this session; slot0 0x14021de90 SHARED 38-home single-i32 codec,
   NO .pdata GAP prev 0x14021dc70-0x14021de8d next 0x14021e380-0x14021e503,
   qword=38 pefile this session -- SYMBOLS-F:433 s192 home + SYMBOLS-A:971
   pin stand). The host case @0x14085c150 NEVER reads [ev+0x10]/%rsi (own
   grep %rsi=0) -- authority is the envelope word (u16)[r13+0x10] matched
   against obj+0x42c (@0x14085c19d) + kind immediate 0x42 (@0x14085c181).
   Match slots in the [r15+0x182e8] ring are 12B (object_id @+0x00,
   counter @+0x04, owner_word u16 @+0x08) -- appended by 0x1408b88b0
   (TRUE .pdata 0x1408b88b0-0x1408b891a, E8=1 sole census this session,
   sentinel stores DEAD on the match path). S2C 0x9b detonate_bomb
   (vt 0x140b591f8 slot0 0x140226120 qword=1 SINGLE-home, wire i32+u16=6B
   end +0x16) is a DIFFERENT class/direction -- do not merge. S2C 0x5d
   collision set_weather_stepping (vt 0x140b7a9c8 slot0 0x140220640
   qword=13) shares ONLY the stamp -- do not merge vt/codec. */
typedef struct __attribute__((packed)) pw_f_c2s_detonate_bomb_s356_note {
    void* vtable;               /* +0x00 vt 0x140b96148 (COL 0x140bdc7a0 TD RVA 0xcdfe50 -> TD 0x140cdfe50 .?AUc_client_to_server_request_detonate_bomb@@ pefile this session; slot0 0x14021de90 SHARED 38-home, NO-.pdata GAP prev 0x14021dc70-0x14021de8d next 0x14021e380-0x14021e503, qword=38 pefile this session) */
    uint64_t subtype;           /* +0x08: 0x5d (93) */
    int32_t field10;            /* +0x10 packet dword: factory seed r14d @0x140236783 (dead on sufficient streams). Codec lane guard rem>=4 @0x14021de90-97 jb ret silent-skip (read [stream+8]->[rcx+0x10] @0x14021dea3-a6 / write @0x14021deb4-bc). Host case NEVER reads it (%rsi=0, own grep; s121 gloss "unused in host case window" CONFIRMED this session by full-body walk). Wire 4B. */
};                              /* packed: sizeof == header 0x10 + 4 = 0x14 (codec end +0x14; alloc 0x18 has 4B tail slack +0x14..+0x18 -- own count. S2C 0x9b (vt 0x140b591f8, slot0 0x140226120 qword=1, wire 6B end +0x16) and S2C 0x5d collision (vt 0x140b7a9c8, slot0 0x140220640 qword=13, header-only/bool) are DIFFERENT classes sharing only the name stem/stamp -- do not merge. */
static inline void pw_f_s356_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */
/* session357 F-type note: C2S 0x5e spawn_projectile host case + shared codec
   (check-only mirror). Prior TYPES-F rows stand verbatim (pw_f_c2s_request_
   spawn_projectile near line 2394 + session249 block near line 6848) -- this
   mirror exists only so the offsets below syntax-check standalone; delete
   before real header merge. CORRECTION to the s249 block (recorded in the
   session357 PROGRESS entry): the s249 wire tail (bool @+0x4c, u16 @+0x4e,
   dwords @+0x50/+0x54, pair @+0x58/+0x60) belongs to the SIBLING body
   0x140225e40 (spawn_impact, vt 0x140b8e370 COL 0x140bdb348 TD
   .?AUc_server_to_client_event_spawn_impact@@ pefile this session,
   qword=1), NOT to spawn_projectile. The spawn_projectile codec body
   0x140225c90 (C2S vt 0x140b099a0 COL 0x140bc6290 TD
   .?AUc_client_to_server_request_spawn_projectile@@ + S2C-0x9d vt
   0x140b61d88 COL 0x140bec7c0 TD
   .?AUc_server_to_client_event_spawn_projectile@@ pefile this session,
   qword=2 SHARED, NO .pdata GAP prev 0x140225610-0x1402257e2 next
   0x140228c00) ends at ret @0x140225e26/@0x140225e3a + int3 pad
   @0x140225e3b-3f; object end +0x50 == alloc 0x50 EXACT FIT.
   C2S 0x5e host case @0x14085c1fa is a skip-sender pair-walk fan-out
   (envelope cmp [peer+0x80]==(u16)[r13+0x10] -> advance, NO mint) to S2C
   maker 0x1402309f0 (stamp 0x9d, alloc 0x50). S2C 0x5e collision
   fast_travel (vt 0x140b62720 slot0 0x1402203d0) shares ONLY the stamp --
   do not merge. */
typedef struct __attribute__((packed)) pw_f_c2s_spawn_projectile_s357_note {
    void* vtable;               /* +0x00 vt 0x140b099a0 C2S (COL 0x140bc6290 TD RVA 0xce41b0 -> TD 0x140ce41b0 .?AUc_client_to_server_request_spawn_projectile@@ pefile this session; slot0 0x140225c90 SHARED 2-home, NO-.pdata GAP prev 0x140225610-0x1402257e2 next 0x140228c00, qword=2 pefile this session) */
    uint64_t subtype;           /* +0x08: 0x5e (94) */
    int32_t f10;                /* +0x10 dword: factory qword r14 seed @0x1402367be (dead on sufficient streams; r14 zeroed @0x140234e1c). Codec lane guard rem>=4 @0x140225c9c-a7 jb skip-next-lane. Host forwards edx=[ev+0x10] @0x14085c294 -> maker ebx -> [+0x10]. Wire 4B. */
    int32_t f14;                /* +0x14 dword: factory r14 @0x1402367c2 (dead). Codec lane guard rem>=4 @0x140225cce-d9 jb skip-next-lane @0x140225cfa. Host r8d=[ev+0x14] @0x14085c290 -> maker edi -> [+0x14]. Wire 4B. */
    double f18;                 /* +0x18 double: factory r14 @0x1402367c6 (dead). Codec 24B lane guard rem>=0x18 @0x140225d00-16 jb skip-next-lane @0x140225d46 (movups+movsd). Host r9=lea[ev+0x18] @0x14085c265 -> maker deref 3 qwords -> [+0x18/+0x20/+0x28]. Wire 8B here (24B lane total). */
    double f20;                 /* +0x20 double: as f18 (second qword of the 24B lane). */
    double f28;                 /* +0x28 double: as f18 (third qword of the 24B lane). */
    double f30;                 /* +0x30 double: factory r14 @0x1402367ce (dead). Codec pair guard rem>=0xc @0x140225d4c-62 jb skip-next-lane @0x140225d8e. Host stack20=lea[ev+0x30] @0x14085c261/28b -> maker 3 dwords -> [+0x30/+0x34/+0x38]. Wire 8B here (+4B f38 = 12B pair). */
    int32_t f38;                /* +0x38 dword: codec pair second half. */
    double f3c;                 /* +0x3c double: factory r14 @0x1402367d2 (dead). Codec pair guard rem>=0xc @0x140225d94-aa jb skip-ret @0x140225dd6. Host stack28=lea[ev+0x3c] @0x14085c25d/286 -> maker 3 dwords -> [+0x3c/+0x40/+0x44]. Wire 8B here (+4B f44 = 12B pair). */
    int32_t f44;                /* +0x44 dword: codec pair second half. */
    int32_t f48;                /* +0x48 dword: factory r14 @0x1402367da (dead). Codec lane guard rem>=4 @0x140225ddc-e7 jb ret @0x140225e3a. Host xmm0=movss[ev+0x48] @0x14085c27b -> stack30 -> maker [+0x48] (float bits verbatim). Wire 4B. */
    int32_t f4c;                /* +0x4c dword: factory covers +0x48 qword tail (dead). Codec lane guard rem>=4 @0x140225e08-19 jb ret @0x140225e3a (read/store @0x140225e19/@0x140225e2f, ret @0x140225e26 read-arm/@0x140225e3a write-arm). Host eax=[ev+0x4c] @0x14085c274 -> stack38 -> maker [+0x4c]; S2C 0x9d receiver treats -1 as miss-fallback sentinel @0x1408655aa-b0. Wire 4B. Object end +0x50 == alloc 0x50. */
};                              /* packed: sizeof == header 0x10 + 4+4+24+12+12+4+4 = 0x50 (codec end +0x50; alloc 0x50 EXACT FIT, 0B slack -- own count. Sibling body 0x140225e40 (spawn_impact, vt 0x140b8e370, qword=1, lanes past +0x4c) and S2C 0x5e collision (fast_travel vt 0x140b62720 slot0 0x1402203d0) are DIFFERENT classes -- do not merge. */
static inline void pw_f_s357_note_tail_anchor(void){} /* anchor: typedef above is closed by the semicolon on the "};" line; this line exists only so a truncated copy still parses the anchor note */

/* session358 F-type note: C2S 0x5f spawn_grenade host case + codec
   (check-only mirror). Prior TYPES-F rows stand verbatim (session249
   block near line 6848 pw_f_c2s_spawn_grenade; SYMBOLS-F:686/:688) --
   this mirror exists only so the offsets below syntax-check
   standalone; delete before real header merge. Codec body
   0x140234700 (C2S vt 0x140afd178 COL 0x140bf4cf0 TD RVA 0xcd3ea0
   -> TD 0x140cd3ea0 .?AUc_client_to_server_request_spawn_grenade@@
   pefile this session, qword=1 SINGLE-home, NO .pdata GAP prev
   0x140233ea0-0x14023403c next 0x140234950) rets
   @0x140234775/@0x140234794 + int3 pad @0x140234795-9f to sibling
   @0x1402347a0 (damage_raycast codec, NOT walked as spawn_grenade).
   Object end +0x34 <= alloc 0x38 (4B tail slack). Host 0x5f spawns
   UNCONDITIONALLY via 0x140546360(r8d=0x43) @0x14085c36c +
   0x140546400 @0x14085c3e6, then tail pair-walk @0x14085c49d
   broadcasts S2C 0x4d add_object via maker 0x14022d560 ONLY to peers
   with [peer+0xa0]==0; sender EXCLUDED via envelope cmp
   (u16)[r13+0x10] vs [peer+0x80] @0x14085c4ef-f6. S2C 0x5f
   collision play_emote_index (vt 0x140b6a450 slot0 0x14021f310,
   alloc 0x18) shares ONLY the stamp 0x5f -- do not merge. */
typedef struct __attribute__((packed)) pw_f_c2s_spawn_grenade_s358_note {
    void* vtable;               /* +0x00 vt 0x140afd178 (COL 0x140bf4cf0 TD RVA 0xcd3ea0 -> TD 0x140cd3ea0 .?AUc_client_to_server_request_spawn_grenade@@ pefile this session; slot0 0x140234700 SINGLE-home qword=1, NO-.pdata GAP prev 0x140233ea0-0x14023403c next 0x140234950) */
    uint64_t subtype;           /* +0x08: 0x5f (95) */
    double f10;                 /* +0x10 double: factory qword r14 seed @0x140236809 (dead on sufficient streams; r14 zeroed @0x140234e1c). Codec 24B lane guard rem>=0x18 @0x14023470c-21 jb lane2 @0x14023474e (movups+movsd). Host lea[ev+0x10] @0x14085c2df -> 0x140175e60 transform. Wire 8B here (24B lane total). */
    double f18;                 /* +0x18 double: factory r14 @0x14023680d (dead). Codec 24B lane second qword. Wire 8B here. */
    double f20;                 /* +0x20 double: factory r14 @0x140236811 (dead). Codec 24B lane third qword. Wire 8B here. */
    double f28;                 /* +0x28 double: factory r14 @0x140236815 (dead). Codec pair guard rem>=0xc @0x14023474e-69 jb ret @0x140234794. Host movsd [ev+0x28] @0x14085c2e8 -> [rbp+0xd0] -> 0x140175690 + lea[ev+0x28] @0x14085c448/48a -> 0x140175530/0x1401a7180. Wire 8B here (+4B f30 = 12B pair). */
    int32_t f30;                /* +0x30 dword: factory dword r14d @0x140236819 (dead). Codec pair second half. Host mov [ev+0x30] @0x14085c2f5 -> [rbp+0xd8]. Object end +0x34 <= alloc 0x38 (4B tail slack +0x34..+0x38). */
};                              /* packed: sizeof == header 0x10 + 24+12 = 0x34 (codec end +0x34; alloc 0x38, 4B slack -- own count. NOTE: packed struct sizeof rounds to 0x34; alloc 0x38 has 4B tail slack. Sibling @0x1402347a0 (damage_raycast) and S2C 0x5f collision (play_emote_index vt 0x140b6a450 slot0 0x14021f310) are DIFFERENT classes -- do not merge. */
static inline void pw_f_s358_note_tail_anchor(void){} /* anchor: typedef above is closed by the "};" line; this line exists only so a truncated copy still parses */

/* session359 F-type note: C2S 0x60 spawn_coal host case + codec
   (check-only mirror). Prior TYPES-F rows stand verbatim -- this
   mirror exists only so the offsets below syntax-check standalone;
   delete before real header merge. Codec body 0x140225a10 SHARED
   3-home (C2S spawn_coal vt 0x140b05db0 + C2S launch_glowstick vt
   0x140b61970 + S2C launch_flare vt 0x140ba36a0; NO .pdata GAP prev
   0x140225610-0x1402257e2 next 0x140228c00) -- do NOT cite per-class.
   Object end +0x38 EXACT-FIT alloc 0x38 (zero slack). Host 0x60
   spawns kind 0x41 via 0x140546360 @0x14085c6b9 with the 174c10/176f20
   euler-ish extra, 21d3d0-init blob copy to [spawn+0xc0], 21daf0(idx)
   ->[spawn+0x428], then [peer+0xa0]==0-gated 0x4d broadcast incl-sender.
   S2C 0x60 collision use_wardrobe (vt 0x140b9fc20 slot0 0x14021e660,
   alloc 0x18) shares ONLY the stamp 0x60 -- do not merge. */
typedef struct __attribute__((packed)) pw_f_c2s_spawn_coal_s359_note {
    void* vtable;               /* +0x00 vt 0x140b05db0 (COL 0x140bcbb28 TD RVA 0xcd5410 -> TD 0x140cd5410 .?AUc_client_to_server_request_spawn_coal@@ pefile this session; slot0 0x140225a10 SHARED 3-home qword=3, NO-.pdata GAP prev 0x140225610-0x1402257e2 next 0x140228c00) */
    uint64_t subtype;           /* +0x08: 0x60 (96) */
    double f10;                 /* +0x10 double: factory qword r14 seed @0x140236848 (dead on sufficient streams; r14 zeroed @0x140234e1c). Codec laneA 24B guard rem>=0x18 @0x140225a1c-31 jb laneB @0x140225a5e (movups+movsd). Host lea[ev+0x10] @0x14085c632 -> 0x140175e60 transform @0x14085c636. Wire 8B here (24B lane total). */
    double f18;                 /* +0x18 double: factory r14 @0x14023684c (dead). Codec laneA second qword. Wire 8B here. */
    double f20;                 /* +0x20 double: factory r14 @0x140236850 (dead). Codec laneA third qword. Wire 8B here. */
    double f28;                 /* +0x28 double: factory r14 @0x140236854 (dead). Codec laneB guard rem>=0xc @0x140225a64-79 jb dword-lane @0x140225aa4. Host lea[ev+0x28] @0x14085c7e2 -> 0x140175530 + lea @0x14085c824 -> 0x1401a7180. Wire 8B here (+4B f30 = 12B lane). */
    int32_t f30;                /* +0x30 dword: factory dword r14d @0x140236858 (dead). Codec laneB second half. Host: not read directly in case (feeds 175530/1a7180 via +0x28 ptr). Wire 4B here. */
    int32_t f34;                /* +0x34 dword: NO factory seed (factory seeds stop @+0x30 @0x140236858; jmp tail @0x14023685c). Codec dword lane guard rem>=4 @0x140225aa4-a7 jb ret @0x140225ad6. Host mov [ev+0x34] x2 (@0x14085c6f5 ->[spawn+0xc8], @0x14085c707 -> 0x14021daf0 ->[spawn+0x428]). Object end +0x38 EXACT-FIT alloc 0x38 (zero slack). */
};                              /* packed: sizeof == header 0x10 + 24+12+4 = 0x38 (codec end +0x38 == alloc 0x38, EXACT-FIT -- own count. Sibling codecs @0x140225ae0/@0x140225b20 and S2C 0x60 collision (use_wardrobe vt 0x140b9fc20 slot0 0x14021e660) are DIFFERENT classes -- do not merge. */
static inline void pw_f_s359_note_tail_anchor(void){} /* anchor: typedef above is closed by the "};" line; this line exists only so a truncated copy still parses */
/* session360 F-type note: C2S 0x61 clear_radiation host case + S2C 0xa0 reply
   (check-only mirror). Prior TYPES-F rows stand verbatim -- this
   mirror exists only so the offsets below syntax-check standalone;
   delete before real header merge. C2S codec is the SHARED bare-ret
   0x14008fce0 (infinite qword=6386 family; SYMBOLS-F:434/:831 stand,
   CONFLICTS.md:12) -- wire 0B, header-only object, alloc 0x10.
   Host 0x61 clears [r15+0xcd0d8]/[r15+0xcd0f0] subobjects then fans out
   S2C 0xa0 clear_radiation (vt 0x140b7d608, slot0 SAME bare-ret 0x14008fce0,
   alloc 0x10 via maker 0x14022e2f0) to EVERY peer incl sender with NO
   [peer+0xa0] test. S2C 0x61 collision leave_wardrobe (vt 0x140b7d190 slot0
   0x14021fd90 u16 @+0x10 via str16-tail 0x140188f40, alloc 0x28) shares ONLY
   the stamp 0x61 -- do not merge. Codec end +0x10 == alloc 0x10 EXACT-FIT. */
typedef struct __attribute__((packed)) pw_f_c2s_clear_radiation_s360_note {
    void* vtable;               /* +0x00 vt 0x140b04aa0 (COL 0x140be23e8 TD RVA 0xcce5c0 -> TD 0x140cce5c0 .?AUc_client_to_server_request_clear_radiation@@ pefile this session; slot0 0x14008fce0 bare-ret SHARED qword=6386 family, NO-.pdata GAP prev 0x14008fc90-0x14008fcd8 next 0x14008fd00) */
    uint64_t subtype;           /* +0x08: 0x61 (97). No fields past header: factory @0x1402368e3 stores NOTHING past vt (vcall slot0 @0x140236912 then append @0x140236c7e); inline producer @0x1407914d5 likewise header-only. */
};                              /* packed: sizeof == header 0x10 (codec end +0x10 == alloc 0x10 EXACT-FIT, wire 0B past header -- own count. S2C 0xa0 reply twin vt 0x140b7d608 slot0 0x14008fce0 and S2C 0x61 collision leave_wardrobe vt 0x140b7d190 slot0 0x14021fd90 are DIFFERENT classes -- do not merge. */
static inline void pw_f_s360_note_tail_anchor(void){} /* anchor: typedef above is closed by the "};" line; this line exists only so a truncated copy still parses */
/* session361 F-type note: C2S 0x62 reload_handheld_equipment host case
   + S2C 0x9f reply (check-only mirror). Prior TYPES-F rows stand
   verbatim -- this mirror exists only so the offsets below
   syntax-check standalone; delete before real header merge. Codec
   body 0x14021fde0 SHARED 15-home two-i32 ({0xaefce8,0xaffa10,
   0xb00538,0xb10088,0xb12160,0xb162b0,0xb5dc28,0xb5e208,0xb65a68,
   0xb667d0,0xb73f68,0xb7df70,0xb83aa0,0xba39d0,0xbadb98} vt homes;
   NO .pdata GAP prev 0x14021fa00-0x14021fd8f next 0x1402202a0;
   CONFLICTS.md:522) -- do NOT cite per-class. Wire 8B past header,
   end +0x18 EXACT-FIT alloc 0x18. Host 0x62 is UNGATED pair-walk
   verbatim fan-out via maker 0x140230c80 (S2C 0x9f reload twin,
   SAME codec+alloc) to EVERY peer incl sender with NO [peer+0xa0]
   test, NO envelope read, NO sender skip. S2C 0x62 collision
   set_currency (vt 0x140b5e208 slot0 SAME 0x14021fde0, alloc 0x18,
   maker 0x14022d250) shares stamp+codec+alloc -- do not merge. */
typedef struct __attribute__((packed)) pw_f_c2s_reload_handheld_s361_note {
    void* vtable;               /* +0x00 vt 0x140b667d0 (COL 0x140beef58 TD RVA 0xcd6230 -> TD 0x140cd6230 .?AUc_client_to_server_request_reload_handheld_equipment@@ pefile this session; slot0 0x14021fde0 SHARED 15-home qword=15, NO-.pdata GAP prev 0x14021fa00-0x14021fd8f next 0x1402202a0-0x1402202fc; CONFLICTS.md:522 stands; single-entry truncated vt tail slot1q 0x726f746e65766e69 ASCII -- do NOT walk slot1+ as codec) */
    uint64_t subtype;           /* +0x08: 0x62 (98) */
    int32_t f10;                /* +0x10 dword lane: factory qword r14 seed covers both dwords @0x140236887 (dead on sufficient streams; r14 zeroed upstream). Codec i32 laneA guard rem>=4 @0x14021fdec/f00 jb ret @0x14021fe4a (read mov [rax]->[rcx+0x10] @0x14021fdf1-f7; write reverse @0x14021fe02-0a). Host edx=[ev+0x10] @0x14085c96e -> maker ebx ->[reply+0x10]. Wire 4B here. */
    int32_t f14;                /* +0x14 dword lane: factory seed shares the +0x10 qword (dead). Codec i32 laneB guard rem>=4 @0x14021fe18-1b jb ret @0x14021fe4a (read @0x14021fe23-29; write @0x14021fe37-3f; rets @0x14021fe36/@0x14021fe4a). Host r8d=[ev+0x14] @0x14085c96a -> maker edi ->[reply+0x14]. Object end +0x18 EXACT-FIT alloc 0x18 (zero slack). */
};                              /* packed: sizeof == header 0x10 + 4+4 = 0x18 (codec end +0x18 == alloc 0x18 EXACT-FIT, wire 8B past header -- own count. S2C 0x9f reply twin vt 0x140b12160 slot0 SAME 0x14021fde0 and S2C 0x62 collision set_currency vt 0x140b5e208 slot0 SAME 0x14021fde0 (maker 0x14022d250 SYMBOLS-F:366) are DIFFERENT classes/directions -- do not merge beyond the shared codec body. */
static inline void pw_f_s361_note_tail_anchor(void){} /* anchor: typedef above is closed by the "};" line; this line exists only so a truncated copy still parses */
/* session362 F-type note: C2S 0x63 damage_raycast host case (JT-series
   _f close-out re-verify over the s250 walk; check-only mirror).
   Prior TYPES-F rows stand verbatim (pw_f_c2s_request_damage_raycast
   s123 + pw_f_c2s_damage_raycast s250 -- same offsets, do NOT
   duplicate) -- this mirror exists only so the offsets below
   syntax-check standalone; delete before real header merge. Codec
   body 0x1402347a0 SINGLE-home (qword=1 sole @vt 0x140b4a0e8;
   NO .pdata GAP prev 0x140233ea0-0x14023403c next 0x140234950;
   CONFLICTS codec row stands without settlement: A
   c_client_to_server_request_damage_raycast_serialize vs E
   ...::exchange_fields vs F ...::serialize_f) -- do NOT cite as
   shared. Wire 0x34B past header (0x18-block +0x10 + 0x18-block
   +0x28 + dword/f32 +0x40), end +0x44, alloc 0x48 (4B tail slack
   +0x44..+0x48; factory qword seeds @+0x10/+0x18/+0x20 cover
   block A -- seeds @0x1402368c2/c6/ca -- plus @+0x28/+0x30/+0x38
   cover block B -- seeds @0x1402368ce/d2/d6 -- plus dword seed
   @+0x40 @0x1402368da, all dead on sufficient streams; contrast
   s361 factory62 text which summarised the +0x28/+0x30/+0x38 seeds
   correctly but the six-qword coverage is recorded here in full).
   Host 0x63 is a RAYCAST-GATED local ring append (NO pair-walk,
   NO fan-out, NO S2C reply maker): five drop gates (raycast-miss
   @0x14085ca0d-0f je 0x14085d772; null-hit je 0x14085d76e
   @0x14085ca27; null-lookup je 0x14085d76e @0x14085ca42;
   cmpb[rax+0x48] jne drop @0x14085ca48-4c; 0x1405493d0-false je
   drop @0x14085ca5a-5c; count jae drop @0x14085ca6e-77), then a
   48B record appended via 0x1408b37a0(lea[r15+0x12200])
   @0x14085ca9c with xmm0=movss[ev+0x40] stored verbatim
   @[rec+0x10] and as clamped [rec+0xc] (divss 2000.0f
   @0x140bb4cfc dword 0x44fa0000 + 0x1408f26c0 with xmm1=4.0f
   @0x140bb4908 dword 0x40800000). ZERO 0x140296910 gate (own
   grep=0 in case+factory+codec). S2C 0x63 collision
   respawn_character (vt 0x140ae9988 slot0 0x140221cc0 u16+0x10
   then 24B @+0x18, proto end +0x30, alloc 0x30, factory inline
   @0x14022a44d + inline producer @0x14078a41e; receiver leg
   idx98 @0x1408639b7 -> apply 0x14077e4f0) shares ONLY the
   stamp 0x63 -- DIFFERENT class/direction/codec -- do not merge.
   See PROGRESS-F session362 findings 1-3 (s250 FULL walk stands;
   this session stores the JT-series _f rows + factory walk). */
typedef struct __attribute__((packed)) pw_f_c2s_damage_raycast_s362_note {
    void* vtable;               /* +0x00 vt 0x140b4a0e8 (COL 0x140bc5c48 TD RVA 0xcd6a80 -> TD 0x140cd6a80 .?AUc_client_to_server_request_damage_raycast@@ pefile this session; slot0 0x1402347a0 SINGLE-home qword=1, NO-.pdata GAP prev 0x140233ea0-0x14023403c next 0x140234950-0x140234a5a; slot1q 0x732f73656873656d ASCII tail -- single-entry truncated vtable for codec purposes, do NOT walk slot1+ as codec) */
    uint64_t subtype;           /* +0x08: 0x63 (99) */
    double f10;                 /* +0x10 double: block A head. Factory qword seed @+0x10 @0x1402368c2 (dead on sufficient streams; r14 zeroed upstream). Codec block-A guard rem>=0x18 @0x1402347ac/c8 jb laneB @0x1402347ee (read movups [rax]->[ev+0x10] @0x1402347b5-b8 + movsd [rax+0x10]->[ev+0x20] @0x1402347bc-c1; write reverse @0x1402347d1-dd; cursor +=0x18 @0x1402347e2-e7). Host lea[ev+0x10] @0x14085c9ae -> 0x140184ff0 rdx @0x14085c9b9. Wire 8B here. */
    double f18;                 /* +0x18 double: block A mid. Factory seed @+0x18 @0x1402368c6 (dead). Covered by the block-A 24B copy (end +0x28). Host: feeds 0x140184ff0 via [ev+0x10] ptr only (own read: no direct [ev+0x18] load in case proper). Wire 8B here. */
    double f20;                 /* +0x20 double: block A tail. Factory seed @+0x20 @0x1402368ca (dead). Covered by the block-A 24B copy (end +0x28). Host: feeds 0x140184ff0 via [ev+0x10] ptr only. Wire 8B here. */
    double f28;                 /* +0x28 double: block B head. Factory seed @+0x28 @0x1402368ce (dead). Codec block-B guard rem>=0x18 @0x1402347f4/810 jb dword-lane @0x140234836 (read movups [)->[ev+0x28] @0x1402347fd-800 + movsd [rax+0x10]->[ev+0x38] @0x140234804-09; write reverse @0x140234819-25; cursor @0x14023482a-33). Host lea[ev+0x28] @0x14085c9aa -> 0x140184ff0 r8 @0x14085c9b9. Wire 8B here. */
    double f30;                 /* +0x30 double: block B mid. Factory seed @+0x30 @0x1402368d2 (dead). Covered by the block-B 24B copy (end +0x40). Host: feeds 0x140184ff0 via [ev+0x28] ptr only. Wire 8B here. */
    double f38;                 /* +0x38 double: block B tail. Factory seed @+0x38 @0x1402368d6 (dead). Covered by the block-B 24B copy (end +0x40). Host: feeds 0x140184ff0 via [ev+0x28] ptr only. Wire 8B here. */
    float f40;                  /* +0x40 f32 lane (dword on wire): factory dword seed @+0x40 @0x1402368da (dead on sufficient streams). Codec dword guard rem>=4 @0x140234836-39 jb ret @0x140234868 (read mov [rax]->[ev+0x40] @0x140234845-47; write mov [ev+0x40]->[rcx] @0x140234855-5d; rets @0x140234854/@0x140234868). Host xmm0=movss[ev+0x40] @0x14085caa4 -> [rec+0x10] @0x14085caa9 verbatim + /2000.0f clamped -> [rec+0xc] @0x14085cac3. Object end +0x44; alloc 0x48 has 4B tail slack +0x44..+0x48 (own count -- no field owns the slack). */
};                              /* packed: sizeof == header 0x10 + 24+24+4 = 0x44 (codec end +0x44; alloc 0x48, 4B tail slack -- own count. S2C 0x63 collision respawn_character vt 0x140ae9988 slot0 0x140221cc0 (u16 @+0x10 then 24B @+0x18, end +0x30, alloc 0x30) is a DIFFERENT class/direction -- do not merge. */
static inline void pw_f_s362_note_tail_anchor(void){} /* anchor: typedef above is closed by the "};" line; this line exists only so a truncated copy still parses */
/* session363 F-type note: C2S 0x64 set_input_buttons host case (JT-series
   _f close-out re-verify over the s251 walk; check-only mirror).
   Prior TYPES-F rows stand verbatim (pw_f_c2s_set_input_buttons s251
   + pw_f_s2c_set_input_buttons s123/TYPES-F:2462 -- same offsets, do NOT
   duplicate) -- this mirror exists only so the offsets below
   syntax-check standalone; delete before real header merge. Codec
   body 0x140234870 SHARED 2-home (qword=2 @vt 0x140b5fd48 buttons +
   @vt 0x140b0f618 move; NO .pdata GAP prev 0x140233ea0-0x14023403c
   next 0x140234950-0x140234a5a; CONFLICTS.md:621 row A
   c_client_to_server_request_set_input_buttons_serialize vs F
   c_client_to_server_request_set_input_buttons::serialize_f stands
   without settlement) -- do NOT cite as private/single-home.
   Wire 0x10B past header (qword @+0x10 + qword @+0x18), end +0x20,
   alloc 0x20 EXACT-FIT (factory 0x14023691a takes ecx from r8 upstream
   -- value NOT read this session -- zero movups seed @+0x10
   @0x140236941 covers BOTH lanes dead on sufficient streams; inline
   slot0-vcall @0x14023694e then jmp fce-append-head @0x140234fce
   @0x140236951 -- fce-leg VALUE, contrast s362 0x63 c73-leg
   @0x1402368de jmp 0x140236c73 and s361 0x62 c7e-leg @0x140236897
   jmp 0x140236c7e; do NOT generalise across the batch).
   Host 0x64 is an ENVELOPE-STAMPED unconditional pair-walk fan-out
   (empty-test only): pair 0x1408afea0/0x1408afe90
   @0x14085cb35/48 (lea[rdi+0x1c0]), empty-test 0x14089d1c0
   @0x14085cb5b je 0x14085d772 @0x14085cb62 BEFORE fan-out, loop
   @0x14085cb70 elem 0x1408af590 + movups[ev+0x10] @0x14085cb7f ->
   movaps[rbp] @0x14085cb83 (16B stack temp = both qwords), rcx=
   [peer+0x108]+0x18 (NO [peer+0xa0] test -- own grep 0xa0(=0 in case),
   r8=lea[rbp] temp, edx=(u16)[r13+0x10] envelope @0x14085cb96 ->
   maker 0x14022be70 @0x14085cb9b (S2C 0xa7: alloc 0x28, stamp 0xa7,
   vt 0x140b4c9e8, u16->obj+0x10, movups(%rdi)->obj+0x18, ring-push
   grow @0x14022beeb div @0x14022bf05). ZERO 0x140296910 gate (own
   grep=0 in case+factory+codec+maker). S2C 0x64 collision
   kill_character (vt 0x140b582f0 slot0 0x14021de90 shared-38
   single-i32 @+0x10, alloc 0x18, factory head @0x14022a489 queued-leg
   jmp 0x140228db9, maker 0x14022e9c0, receiver leg idx99
   @0x140863a1c -> apply 0x14077e7d0) shares ONLY the stamp 0x64 --
   DIFFERENT class/direction/codec -- do not merge. S2C 0xa7 reply
   (vt 0x140b4c9e8 slot0 0x140226770 SINGLE-home u16@+0x10 +
   qword@+0x18 + qword@+0x20, end +0x28 == alloc 0x28, receiver leg
   idx166 @0x14086046f peer-resolve 0x14023f660 + chain-getter
   0x14017b3b0 + 16B store [obj+0x23b0]) is a DIFFERENT class stamped
   0xa7 -- do not merge with the C2S 0x64 codec.
   See PROGRESS-F session363 findings 1-3 (s251 FULL walks stand;
   this session stores the JT-series _f rows + factory walk). */
typedef struct __attribute__((packed)) pw_f_c2s_set_input_buttons_s363_note {
    void* vtable;               /* +0x00 vt 0x140b5fd48 (COL 0x140be5790 TD RVA 0xcd1580 -> TD 0x140cd1580 .?AUc_client_to_server_request_set_input_buttons@@ pefile this session; slot0 0x140234870 SHARED qword=2 with move vt 0x140b0f618 COL 0x140bf6478 TD RVA 0xcd2fb0 -> TD 0x140cd2fb0 .?AUc_client_to_server_request_set_input_move@@ pefile this session; NO-.pdata GAP prev 0x140233ea0-0x14023403c next 0x140234950-0x140234a5a; slot1q 0x6567617469726548 ASCII tail -- single-entry truncated vtable for codec purposes, do NOT walk slot1+ as codec) */
    uint64_t subtype;           /* +0x08: 0x64 (100) */
    uint64_t f10;               /* +0x10 qword lane 1: factory zero-seed movups @+0x10 @0x140236941 (dead on sufficient streams). Codec guard rem>=8 @0x14023487c-91 jb ret @0x1402348de (read mov ([rax]),%rcx -> [r8+0x10] @0x140234885-88; write mov [r8+0x10],%rax -> ([rcx]) @0x140234897-9b; cursor+=8/rem-=8 @0x14023489e-a2). Host movups[ev+0x10] @0x14085cb7f -> stack temp -> maker movups (%rdi) -> S2C obj+0x18 @0x14022bec6-c9. Wire 8B here. */
    uint64_t f18;               /* +0x18 qword lane 2: factory zero-seed covers @+0x18 (same movups @0x140236941 -- dead). Codec guard rem>=8 @0x1402348aa-ad jb ret @0x1402348de (read mov ([rax]),%rcx -> [r8+0x18] @0x1402348b9-bc; write mov [r8+0x18],%rax -> ([rcx]) @0x1402348ca-d2; rets @0x1402348c9 (read-arm complete) + @0x1402348de (short-stream either lane); int3 pad @0x1402348df to sibling @0x1402348e0 boundary). Host: read ONLY via the same 16B movups temp (no separate lane -- own read). Object end +0x20 == alloc 0x20 EXACT-FIT (own count -- no slack). */
};                              /* packed: sizeof == header 0x10 + 8+8 = 0x20 (codec end +0x20; alloc 0x20 EXACT-FIT, zero slack -- own count. S2C 0x64 collision kill_character vt 0x140b582f0 slot0 0x14021de90 (single i32 @+0x10, end +0x14, alloc 0x18) and S2C 0xa7 vt 0x140b4c9e8 slot0 0x140226770 (u16 @+0x10 then qwords @+0x18/@+0x20, end +0x28, alloc 0x28) are DIFFERENT classes/directions -- do not merge. */
static inline void pw_f_s363_note_tail_anchor(void){} /* anchor: typedef above is closed by the "};" line; this line exists only so a truncated copy still parses */
/* session364 F-type note: C2S 0x65 set_input_axis host case (JT-series
   _f close-out re-verify over the s252 walk; check-only mirror).
   Prior TYPES-F rows stand verbatim (s252 pw_f_c2s_set_input_axis +
   pw_f_s2c_set_input_axis -- same offsets, do NOT duplicate) -- this
   mirror exists only so the offsets below syntax-check standalone;
   delete before real header merge. Codec body 0x1402348e0
   SINGLE-home (qword=1 @vt 0x140b64618; NO .pdata GAP prev
   0x140233ea0-0x14023403c next 0x140234950-0x140234a5a;
   CONFLICTS.md:622 row A c_client_to_server_request_set_input_axis
   _serialize vs F ..::serialize_f stands without settlement) --
   do NOT cite as shared (contrast s363 0x64 SHARED-2-home).
   Wire 5B past header (byte @+0x10 + i32 @+0x14; +0x11..+0x13 pad
   unexchanged), end +0x18, alloc 0x18 EXACT-FIT (factory 0x140236956
   ecx=0x18 imm @0x140236956, byte-zero @+0x10 @0x14023697c + dword
   seed r14d @+0x14 @0x140236980 dead on sufficient streams; inline
   slot0-vcall @0x14023698d then jmp c7e-append-leg @0x140236c7e
   @0x140236990 -- c7e-leg VALUE, contrast s363 0x64 fce-leg
   @0x140236951 jmp 0x140234fce and s362 0x63 c73-leg; do NOT
   generalise across the batch).
   Host 0x65 is an ENVELOPE-STAMPED unconditional pair-walk fan-out
   (empty-test only): pair 0x1408afea0/0x1408afe90
   @0x14085cbd6/e9 (lea[rdi+0x1c0]), empty-test 0x14089d1c0
   @0x14085cbfc je 0x14085d772 @0x14085cc03 BEFORE fan-out, loop
   @0x14085cc10 elem 0x1408af590 + movss[ev+0x14] @0x14085cc2a ->
   xmm3, movzbl[ev+0x10] @0x14085cc2f -> r8d, edx=(u16)[r13+0x10]
   envelope @0x14085cc34, rcx=[peer+0x108]+0x18 (NO [peer+0xa0] test
   -- own grep 0xa0(=0 in case, NO envelope cmp/skip) -> maker
   0x14022bf30 @0x14085cc39 (S2C 0xa8: alloc 0x18, stamp 0xa8,
   vt 0x140ba83c8, u16->obj+0x10 @0x14022bf8a, byte->obj+0x12
   @0x14022bf8f, f32 xmm6->obj+0x14 @0x14022bf93, ring-push grow
   @0x14022bfb6 div @0x14022bfd0). ZERO 0x140296910 gate (own
   grep=0 in case+factory+codec+maker). S2C 0x65 collision
   recover_character (vt 0x140b77d20 slot0 0x140221180 qword/dword/
   byte end +0x19, alloc 0x20, factory head @0x14022a4b0 queued-leg
   jmp 0x140228db9, maker 0x14022ea60, receiver leg idx100
   @0x140863a3f -> apply 0x14077e920 head-only) shares ONLY the
   stamp 0x65 -- DIFFERENT class/direction/codec -- do not merge.
   S2C 0xa8 reply (vt 0x140ba83c8 slot0 0x140226820 SINGLE-home
   u16@+0x10 + byte@+0x12 + i32@+0x14, end +0x18 == alloc 0x18,
   receiver leg idx167 @0x1408604e7 peer-resolve 0x14023f660 +
   chain-getter 0x14017b3b0 + bounds cmp $8,[r12+0x12] + indexed
   store [obj+0x23c0+idx*4]) is a DIFFERENT class stamped 0xa8 --
   do not merge with the C2S 0x65 codec.
   See PROGRESS-F session364 findings 1-3 (s252 FULL walks stand;
   this session stores the JT-series _f rows + factory walk). */
typedef struct __attribute__((packed)) pw_f_c2s_set_input_axis_s364_note {
    void* vtable;               /* +0x00 vt 0x140b64618 (COL 0x140bdea98 TD RVA 0xcdb9c0 -> TD 0x140cdb9c0 .?AUc_client_to_server_request_set_input_axis@@ pefile this session; slot0 0x1402348e0 SINGLE-home qword=1; NO-.pdata GAP prev 0x140233ea0-0x14023403c next 0x140234950-0x140234a5a; slot1q 0x6c65786f76 ASCII tail -- single-entry truncated vtable for codec purposes, do NOT walk slot1+ as codec) */
    uint64_t subtype;           /* +0x08: 0x65 (101) */
    uint8_t f10;                /* +0x10 byte axis index: factory byte-zero @+0x10 @0x14023697c (dead on sufficient streams). Codec guard rem>=1 @0x1402348ec-ef jb lane2 @0x140234918 (read movzbl ([rax]) -> [r8+0x10] @0x1402348f5-f8; write reverse @0x140234907-0c; cursor+=1/rem-=1 @0x14023490e-12, reload eax @0x140234915). Host movzbl[ev+0x10] @0x14085cc2f -> r8d -> maker [obj+0x12] @0x14022bf8f (S2C). Wire 1B here. */
    uint8_t _pad11[3];          /* +0x11..+0x13 pad unexchanged (3B -- own count; factory does not seed the pad -- own read of @0x14023697c-980) */
    float f14;                  /* +0x14 f32 axis value (dword on wire): factory dword seed r14d @+0x14 @0x140236980 (dead). Codec guard rem>=4 @0x140234918-1b jb ret @0x14023494a (read mov ([rax]),%ecx -> [r8+0x14] @0x140234927-29; write reverse @0x140234937-3f; mode retest @0x14023491d-21; rets @0x140234936/@0x14023494a; int3 pad @0x14023494b-4f to sibling @0x140234950 boundary). Host movss[ev+0x14] @0x14085cc2a -> xmm3 -> maker movss %xmm6,obj+0x14 @0x14022bf93. Object end +0x18 == alloc 0x18 EXACT-FIT (own count -- no slack). */
};                              /* packed: sizeof == header 0x10 + 1+3+4 = 0x18 (codec end +0x18; alloc 0x18 EXACT-FIT, zero slack -- own count. S2C 0x65 collision recover_character vt 0x140b77d20 slot0 0x140221180 (qword@+0x10 + f32@+0x14 + byte@+0x18, end +0x19, alloc 0x20) and S2C 0xa8 vt 0x140ba83c8 slot0 0x140226820 (u16@+0x10 + byte@+0x12 + i32@+0x14, end +0x18, alloc 0x18) are DIFFERENT classes/directions -- do not merge. */
static inline void pw_f_s364_note_tail_anchor(void){} /* anchor: typedef above is closed by the "};" line; this line exists only so a truncated copy still parses */

/* session365 F-type note: C2S 0x66 set_input_move host case (JT-series
   _f close-out re-verify over the s253 walk; check-only mirror).
   Prior TYPES-F rows stand verbatim (s253 pw_f_c2s_set_input_move +
   s123 pw_f_s2c_set_input_move -- same offsets, do NOT duplicate) --
   this mirror exists only so the offsets below syntax-check standalone;
   delete before real header merge. Codec body 0x140234870
   SHARED 2-home (qword=2 @vt 0x140b5fd48 buttons + @vt 0x140b0f618
   move; NO .pdata GAP prev 0x140233ea0-0x14023403c next
   0x140234950-0x140234a5a; CONFLICTS.md:621 row A
   c_client_to_server_request_set_input_buttons_serialize vs F
   ..::serialize_f stands without settlement) -- do NOT cite as
   single-home (contrast s364 0x65 SINGLE-home qword=1; s363 0x64
   shares this SAME body from the buttons home).
   Wire 16B past header (qword @+0x10 + qword @+0x18; two f32 pairs),
   end +0x20, alloc 0x20 EXACT-FIT by producer/loop immediates
   (factory r8-sized: mov %r8,%rcx @0x140236995, size value NOT read;
   producer mov $0x20,%ecx @0x1408689fd -- factory qword seeds r14
   @+0x10/@+0x18 @0x1402369b9/bd dead on sufficient streams; jmp
   c73-append-leg @0x140236c73 @0x1402369c1 -- c73-leg VALUE (slot0
   vcall INSIDE tail @0x140236c7c; contrast s364 0x65 c7e-leg
   @0x140236990, s363 0x64 fce-leg @0x140236951; do NOT generalise
   across the batch).
   Host 0x66 is an ENVELOPE-STAMPED unconditional pair-walk fan-out
   (empty-test only): pair 0x1408afea0/0x1408afe90
   @0x14085cc74/87 (lea[rdi+0x1c0]), empty-test 0x14089d1c0
   @0x14085cc9a je 0x14085d772 @0x14085cca1 BEFORE fan-out, loop
   @0x14085ccb0 elem 0x1408af590 + r9=[ev+0x18] @0x14085ccca,
   r8=[ev+0x10] @0x14085ccce, edx=(u16)[r13+0x10] envelope
   @0x14085ccd2, rcx=[peer+0x108]+0x18 (NO [peer+0xa0] test --
   own grep 0xa0(=0 in case, NO envelope cmp/skip) -> maker
   0x14022c000 @0x14085ccd7 (S2C 0xa9: alloc 0x28, stamp 0xa9,
   vt 0x140b5fcc0, u16->obj+0x10 @0x14022c04a, f32x4 r8pair->
   obj+0x14/18 @0x14022c04e-5f + r9pair->obj+0x1c/20
   @0x14022c064-75, ring-push grow @0x14022c097 div @0x14022c0b1).
   ZERO 0x140296910 gate (own grep=0 in case+factory+codec+maker).
   S2C 0x66 collision damage_character (vt 0x140b4e8f8 slot0
   0x140221f10 single-home qword=1 GAP BODY NOT walked this session,
   alloc 0x38 factory head @0x14022a4ed queued-leg jmp 0x140228dae,
   receiver leg idx101 @0x140863a7f -> apply 0x14077ed00 head+args
   only) shares ONLY the stamp 0x66 -- DIFFERENT class/direction/
   codec -- do not merge. S2C 0xa9 reply (vt 0x140b5fcc0 slot0
   0x1402268d0 SINGLE-home u16@+0x10 + qword@+0x14 + qword@+0x1c,
   end +0x24, alloc 0x28 4B tail slack, receiver leg idx168
   @0x14086066f peer-resolve 0x14023f660 + chain-getter 0x14017b3b0
   x9 + 2f-store 0x1401751b0 x3 into [obj+0x23e0/23e8/2400]) is a
   DIFFERENT class stamped 0xa9 -- do not merge with the C2S 0x66
   codec. See PROGRESS-F session365 findings 1-3 (s253 FULL walks
   stand; this session stores the JT-series _f rows + factory walk).
   NOTE: C2S wire order is offset order (ev+0x10 then ev+0x18);
   the S2C reply wire order is u16 FIRST then the two qwords --
   do NOT cite the reply order for the request. */
typedef struct __attribute__((packed)) pw_f_c2s_set_input_move_s365_note {
    void* vtable;               /* +0x00 vt 0x140b0f618 (COL 0x140bf6478 TD RVA 0xcd2fb0 -> TD 0x140cd2fb0 .?AUc_client_to_server_request_set_input_move@@ pefile this session; slot0 0x140234870 SHARED qword=2 with buttons vt 0x140b5fd48; NO-.pdata GAP prev 0x140233ea0-0x14023403c next 0x140234950-0x140234a5a; slot1q 0x65 -- vtable has entries past slot0 (REAL entries, do NOT walk slot1+ as codec lanes) */
    uint64_t subtype;           /* +0x08: 0x66 (102) */
    uint64_t f10;               /* +0x10 qword lane 1 (f32 pair): factory qword seed r14 @+0x10 @0x1402369b9 (dead on sufficient streams). Codec guard rem>=8 @0x14023487c-91 jb ret @0x1402348de (read mov ([rax]),%rcx -> [r8+0x10] @0x140234885-88; write mov [r8+0x10],%rax -> ([rcx]) @0x140234893-9b; cursor+=8/rem-=8 @0x14023489e-a2). Host r8=[ev+0x10] @0x14085ccce -> maker stack0x50/54 movss pair -> S2C obj+0x14/18 @0x14022c04e-5f. Wire 8B here. */
    uint64_t f18;               /* +0x18 qword lane 2 (f32 pair): factory qword seed r14 @+0x18 @0x1402369bd (dead). Codec guard rem>=8 @0x1402348aa-ad jb ret @0x1402348de (read mov ([rax]),%rcx -> [r8+0x18] @0x1402348b5-bc; write mov [r8+0x18],%rax -> ([rcx]) @0x1402348ca-d2; rets @0x1402348c9 (read-arm complete) + @0x1402348de (short-stream either lane; lane1-short aborts lane2 ENTIRELY -- lane untouched, RETURN; do NOT generalise the skip target across codecs); int3 pad @0x1402348df to sibling @0x1402348e0 boundary). Host r9=[ev+0x18] @0x14085ccca -> maker stack0x20/24 -> S2C obj+0x1c/20 @0x14022c064-75. Object end +0x20 == alloc 0x20 EXACT-FIT (own count -- no slack; factory size is r8-supplied NOT read, producer imm 0x20 @0x1408689fd). */
};                              /* packed: sizeof == header 0x10 + 8+8 = 0x20 (codec end +0x20; alloc 0x20 EXACT-FIT, zero slack -- own count. S2C 0x66 collision damage_character vt 0x140b4e8f8 slot0 0x140221f10 (body NOT walked, alloc 0x38) and S2C 0xa9 vt 0x140b5fcc0 slot0 0x1402268d0 (u16 @+0x10 + qwords @+0x14/@+0x1c, end +0x24, alloc 0x28 4B slack) are DIFFERENT classes/directions -- do not merge. */
static inline void pw_f_s365_note_tail_anchor(void){} /* anchor: typedef above is closed by the "};" line; this line exists only so a truncated copy still parses */
/* session366 F-type note: C2S 0x67 pet_creature host case (JT-series
   _f close-out re-verify over the s254 walk; check-only mirror).
   Prior TYPES-F rows: s124 pw_f_c2s_request_pet_creature (CORRECT:
   i32 id10->setter + i32 id14->lookup, vt 0x140b00538 slot0
   0x14021fde0 -- stands verbatim, do NOT duplicate) + s254
   pw_f_c2s_case67_payload (SUPERSEDED by session366 pefile: claimed
   slot0 0x140222140 bool@+0x14 + alloc 0x28 vt 0x140b930c0 -- FALSE
   for C2S 0x67; that body/vt is the S2C-0x67 collision
   sync_character_health SHARED-2-home (C2S 0x39 home SYMBOLS-F:915 +
   S2C vt 0x140b930c0), 9 lanes wire 21B end +0x25 -- do NOT cite
   s254 struct for 0x67; cite s124 + this session) -- this mirror
   exists only so the offsets below syntax-check standalone;
   delete before real header merge. Codec body 0x14021fde0
   SHARED 15-home (NO .pdata GAP prev 0x14021fa00-0x14021fd8f next
   0x1402202a0-0x1402202fc; CONFLICTS.md:522 row A
   net_stream_exchange_two_int32_shared vs E
   c_server_to_client_event_purchase_island::exchange_grid_pair vs F
   c_client_to_server_request_character_follow_character_serialize_f
   stands without settlement) -- do NOT cite as single-home.
   Wire 8B past header (i32 @+0x10 + i32 @+0x14), end +0x18,
   alloc 0x18 EXACT-FIT by factory imm (mov $0x18,%ecx
   @0x1402369c6 -- factory qword seed r14 @+0x10 @0x1402369ec dead on
   sufficient streams; inline slot0 vcall @0x1402369f9 jmp
   c7e-append-leg @0x140236c7e @0x1402369fc -- c7e-leg VALUE
   (slot0 vcall INSIDE factory; contrast s365 0x66 c73-leg
   @0x14085cc?? factory @0x140236995 jmp 0x140236c73, s364 0x65
   c7e-leg SAME junction value @0x140236990; do NOT generalise
   across the batch).
   Host 0x67 is a LOOKUP+LOCAL-APPLY+PAIR-WALK FAN-OUT (creature
   lookup 0x140546e20(lea[game+0x18438], edx=[ev+0x14] key)
   @0x14085cd04-0e, null drop je 0x14085d772 @0x14085cd19;
   vslot+0xf8 x2 @0x14085cd25/@0x14085cd3a, second -> rdi cre;
   setters 0x14050b330(cre,8) @0x14085cd4b (online-only body:
   cmpb $0,0x140cef64f je ret @0x14050b336-40; edx==0 arm
   [cre+0x470]=-1/zeros @0x14050b351-69; common arm
   [cre+0x3cc]=old[+0x3c8], [+0x3c8]=edx, [+0x43c]=0, [+0x3d4]=0
   @0x14050b3ad-c5) + 0x14050b410(cre, [ev+0x10]) @0x14085cd56
   ([cre+0x470]=edx, [+0x478]=0, [+0x480]=0 @0x14050b412-1f);
   THEN pair-walk empty-test je 0x14085acaa (MID-CASE 0x49 TAIL,
   NOT loop-tail -- contrast 0x66 je 0x14085d772) @0x14085cd9a,
   loop @0x14085cda0 elem + vec24 [cre+0x3d8..3e8] + stack
   [cre+0x488/470/3d0/3d4] + r9d=[cre+0x43c] + r8d=[cre+0x3c8] +
   edx=[ev+0x14] -> maker 0x140230ef0 @0x14085ce1d (S2C 0xab:
   alloc 0x48, stamp 0xab, vt 0x140b608f0, id14->obj+0x10
   @0x140230f50, id3c8(POST-SET=8)->obj+0x14 @0x140230f54,
   id43c(POST-SET=0)->obj+0x18 @0x140230f58, vec->obj+0x20..
   @0x140230f5c-74, stack dwords->[obj+0x38..44] @0x140230f78-97,
   ring-push grow @0x140230fb9 div @0x140230fd6)). ZERO
   0x140296910 gate (own grep=0 in case+factory+codec+maker).
   NO envelope read (%r13 grep=0 -- identity is PACKET [ev+0x14]),
   NO [peer+0xa0] test (own grep 0xa0(=0), NO envelope cmp/skip --
   incl-sender fan-out to EVERY peer).
   S2C 0x67 collision sync_character_health (vt 0x140b930c0 slot0
   0x140222140 SHARED-2-home BODY walked FULL s366 as control:
   i32@+0x10 + bool-byte@+0x14 sete-normalized + i32 @+0x18/
   +0x1c/+0x20/+0x24, wire 21B end +0x25, receiver leg idx102
   @0x140863b25 -> apply 0x14077f7e0 head+args only) shares ONLY
   the stamp 0x67 -- DIFFERENT class/direction/codec -- do not
   merge. S2C 0xab reply (vt 0x140b608f0 slot0 0x140226510
   SINGLE-home qword=1: i32@+0x10/+0x14/+0x18 + vec24@+0x20 +
   i32 @+0x38/+0x3c/+0x40/+0x44, wire 52B end +0x48 alloc 0x48
   EXACT-FIT, receiver leg idx170 @0x140865d89 lookup+dual-store
   [cre+0x3c8/3cc]+vec-copy+dword-copy+stores) is a DIFFERENT
   class stamped 0xab -- do not merge with the C2S 0x67 codec.
   See PROGRESS-F session366 findings 1-4 (s124 TYPES row stands;
   s254 TYPES comment+struct SUPERSEDED -- cite s366).
   NOTE: C2S wire order is offset order (ev+0x10 client-id THEN
   ev+0x14 creature-key); the S2C reply wire order is creature-key
   FIRST (@+0x10) -- do NOT cite the reply order for the request. */
typedef struct __attribute__((packed)) pw_f_c2s_pet_creature_s366_note {
    void* vtable;               /* +0x00 vt 0x140b00538 (COL 0x140bf33e0 TD RVA 0xcd8848 -> TD 0x140cd8848 .?AUc_client_to_server_request_pet_creature@@ pefile this session; slot0 0x14021fde0 SHARED qword=15; NO-.pdata GAP prev 0x14021fa00-0x14021fd8f next 0x1402202a0-0x1402202fc; slot1q 0x3e303c20 ASCII ' <0>' tail -- do NOT walk slot1+ as codec lanes) */
    uint64_t subtype;           /* +0x08: 0x67 (103) */
    int32_t id10;               /* +0x10 client id (factory qword seed r14 @+0x10 @0x1402369ec dead on sufficient streams). Codec guard rem>=4 @0x14021fdec-ef jb ret @0x14021fe4a (read mov (%rax),%ecx -> [r8+0x10] @0x14021fdf5-f7; write mov [r8+0x10],%eax -> (%rcx) @0x14021fe06-0a; cursor+=4/rem-=4 @0x14021fe0c-15). Host edx=[ev+0x10] @0x14085cd50 -> setter 0x14050b410 -> [cre+0x470] @0x14050b412 (then read into S2C obj+0x38 via stack0x38 @0x14085cde2-e8 + maker @0x140230f7c). Wire 4B here. */
    int32_t id14;               /* +0x14 creature key (FULL dword, NOT bool -- s254 flag8 gloss SUPERSEDED). Codec guard rem>=4 @0x14021fe18 jb ret @0x14021fe4a (read mov (%rax),%ecx -> [r8+0x14] @0x14021fe27-29; write mov [r8+0x14],%eax -> (%rcx) @0x14021fe37-3f; rets @0x14021fe36 (read-arm complete) + @0x14021fe4a (short-stream either lane; lane1-short aborts lane2 ENTIRELY -- lane untouched, RETURN; do NOT generalise the skip target across codecs); int3 pad @0x14021fe4b-4f to sibling @0x14021fe50 boundary). Host edx=[ev+0x14] @0x14085ce1a + lookup key [rax+0x14] @0x14085cd0b (rax==ev per JT proof) -> lookup 0x140546e20 + maker obj+0x10 @0x140230f50. Object end +0x18 == alloc 0x18 EXACT-FIT (own count -- no slack; factory imm 0x18 @0x1402369c6). */
};                              /* packed: sizeof == header 0x10 + 4+4 = 0x18 (codec end +0x18; alloc 0x18 EXACT-FIT, zero slack -- own count. S2C 0x67 collision sync_character_health vt 0x140b930c0 slot0 0x140222140 (9 lanes wire 21B end +0x25) and S2C 0xab vt 0x140b608f0 slot0 0x140226510 (wire 52B end +0x48 alloc 0x48 EXACT-FIT) are DIFFERENT classes/directions -- do not merge. */
static inline void pw_f_s366_note_tail_anchor(void){} /* anchor: typedef above is closed by the "};" line; this line exists only so a truncated copy still parses */
/* session367 F-type note: C2S 0x68 sync_tree_velocity host case (JT-series
   _f close-out re-verify over the s255 walk; check-only mirror).
   Prior TYPES-F rows: s124 pw_f_c2s_request_sync_tree_velocity (CORRECT:
   i32 id10->tree-scan cmp + s2c edx, vt 0x140b5ff68 slot0 0x14021de90
   single-dword, alloc 0x18 -- stands verbatim, do NOT duplicate) +
   s124 pw_f_s2c_sync_tree_velocity (vt 0x140b99678 slot0 0x140226980,
   alloc 0x20, id10 + 12B block -- stands verbatim) + s255
   pw_f_c2s_case68_payload (SUPERSEDED by session367 pefile: claimed
   vt 0x140b6adb0 spawn_fish + slot0 0x1402226d0 48B wire + alloc 0x40
   -- FALSE for C2S 0x68; that vt/body/alloc is the S2C-0x68 COLLISION
   spawn_fish SHARED-2-home (C2S 0x27 home SYMBOLS-F:880 + S2C vt
   0x140b6adb0), wire 48B end +0x40 -- do NOT cite s255 struct for
   C2S 0x68; cite s124 + this session) -- this mirror exists only so
   the offsets below syntax-check standalone; delete before real
   header merge. Codec body 0x14021de90 SHARED 38-home (NO .pdata
   GAP prev 0x14021dc70-0x14021de8d next 0x14021e380-0x14021e503;
   CONFLICTS.md:516 row stands without settlement) -- do NOT cite
   as private/single-home.
   Wire 4B past header (single i32 @+0x10), end +0x14, alloc 0x18
   (4B tail slack) by factory imm (mov $0x18,%ecx @0x140236a01 --
   factory dword seed r14d @+0x10 @0x140236a27 dead on sufficient
   streams; inline slot0 vcall @0x140236a34 jmp c7e-append-leg
   @0x140236c7e @0x140236a37 -- c7e-leg VALUE (slot0 vcall INSIDE
   factory; contrast s365 0x66 c73-leg factory @0x140236995 jmp
   0x140236c73, s366 0x67 c7e-leg SAME junction value @0x1402369fc;
   do NOT generalise across the batch).
   Host 0x68 is a HOLDER-PAIR SENDER-MATCH UNICAST (getter
   0x1405592a0(lea[game+0xccd60]) -> +0xf8 @0x14085ce51-58;
   pair 0x1408afea0/90 on holder @0x14085ce6a/79; empty-test
   0x89d1c0 je 0x85d772 @0x14085ce93; loop @0x14085cea0 elem
   0x1408af220 + match cmp [rax] vs [ev+0x10] @0x14085ceac-af;
   hit: fetch 0x14019b450([elem+0x98], lea[rbp+0x9d0])
   @0x14085cee9 ([subobj+0xa4] movsd + [subobj+0xac] dword ->
   frame) + 12B copy to [rbp+0x9e0] @0x14085ceee-cf04; THEN
   unicast sender rcx=[r12+0x108]+0x18 @0x14085cf0a-12 +
   r8=lea[rbp+0x9e0] + edx=[ev+0x10] -> builder 0x140231170
   @0x14085cf20 (S2C 0xae: alloc 0x20, stamp 0xae, vt
   0x140b99678, id->obj+0x10 @0x1402311ba, 12B->[obj+0x14..
   1c] @0x1402311c0-cc, ring-push grow @0x1402311ea)). ZERO
   0x140296910 gate (own grep=0 in case+factory+codec+maker).
   NO envelope read (%r13 grep=0 -- identity is PACKET
   [ev+0x10]), NO [peer+0xa0] test (own grep 0xa0(=0), NO
   fan-out (one builder, sender queue only).
   S2C 0x68 collision spawn_fish (vt 0x140b6adb0 slot0
   0x1402226d0 SHARED-2-home BODY walked FULL s367 as control:
   i32@+0x10 + i32@+0x14 + vec24@+0x18..+0x2c + 12B@+0x30..
   +0x3c + i32@+0x3c, wire 48B end +0x40 alloc 0x40 EXACT-FIT,
   receiver leg idx103 @0x140863cdc -> apply 0x14077fa40
   head+args only) shares ONLY the stamp 0x68 -- DIFFERENT
   class/direction/codec -- do not merge. S2C 0xae reply
   (vt 0x140b99678 slot0 0x140226980 SHARED 3-home qword=3:
   i32@+0x10 + 12B@+0x14, wire 16B end +0x20 alloc 0x20
   EXACT-FIT, receiver leg idx173 @0x1408605ad holder-scan
   match + apply 0x1401a7250 call-shape only) is a DIFFERENT
   class stamped 0xae -- do not merge with the C2S 0x68 codec.
   See PROGRESS-F session367 findings 1-4 (s124 TYPES rows stand;
   s255 TYPES comment+struct SUPERSEDED -- cite s367).
   NOTE: C2S wire order is single-i32 only (ev+0x10 key); the
   S2C collision wire order is the 5-lane spawn_fish order --
   do NOT cite the collision order for the request. */
typedef struct __attribute__((packed)) pw_f_c2s_sync_tree_velocity_s367_note {
    void* vtable;               /* +0x00 vt 0x140b5ff68 (COL 0x140be2cf0 TD RVA 0xcda4b0 -> TD 0x140cda4b0 .?AUc_client_to_server_request_sync_tree_velocity@@ pefile this session; slot0 0x14021de90 SHARED qword=38; NO-.pdata GAP prev 0x14021dc70-0x14021de8d next 0x14021e380-0x14021e503; slot1q 0x61775f6e6165636f ASCII 'ocean_wa' tail -- do NOT walk slot1+ as codec lanes) */
    uint64_t subtype;           /* +0x08: 0x68 (104) */
    int32_t id10;               /* +0x10 tree-id key (factory dword seed r14d @+0x10 @0x140236a27 dead on sufficient streams). Codec guard rem>=4 @0x14021de90-97 jb ret @0x14021dec7 (read mov (%rax),%r8d -> [rcx+0x10] @0x14021dea3-a6; write mov [r9+0x10],%eax -> (%rcx) @0x14021deb4-bc; cursor+=4/rem-=4 @0x14021deaa-af/be-c3; rets @0x14021deb3/@0x14021dec7). Host ecx=[ev+0x10] FULL @0x14085ceac + cmp [rax] @0x14085ceaf je hit @0x14085cedb; builder edx=[ev+0x10] @0x14085cf1d -> maker obj+0x10 @0x1402311ba. Object end +0x14 <= alloc 0x18 (4B tail slack +0x14..+0x18 -- own count; factory imm 0x18 @0x140236a01). */
};                              /* packed: sizeof == header 0x10 + 4 = 0x14 (codec end +0x14; alloc 0x18, 4B tail slack -- own count. S2C 0x68 collision spawn_fish vt 0x140b6adb0 slot0 0x1402226d0 (5 lanes wire 48B end +0x40 alloc 0x40 EXACT-FIT) and S2C 0xae vt 0x140b99678 slot0 0x140226980 (wire 16B end +0x20 alloc 0x20 EXACT-FIT) are DIFFERENT classes/directions -- do not merge. */
static inline void pw_f_s367_note_tail_anchor(void){} /* anchor: typedef above is closed by the "};" line; this line exists only so a truncated copy still parses */

/* session368 check-only note (delete-on-merge): C2S 0x69 weld_drill_rods.
   Mirror struct for syntax verification ONLY; canonical rows are
   s121 pw_f_c2s_request_weld_drill_rods + s256 pw_f_c2s_case69_payload
   (stand verbatim). Offsets verified session368: vt 0x140b6e318 slot0
   0x140234950, alloc 0xa0, wire lanes i32@+0x90/i32@+0x94/u8@+0x98/u8@+0x99
   past the head-callee transform prefix (10B past prefix). */
struct __attribute__((packed)) pw_f_c2s_weld_drill_rods_s368_note {
    void* vtable;              /* +0x00 vt 0x140b6e318 slot0 0x140234950 */
    uint64_t subtype;          /* +0x08 = 0x69 */
    uint8_t pad10[0x80];       /* +0x10..+0x8f transform block (head-callee 0x14021b7f0) */
    int32_t obj90;             /* +0x90 lookup key A @0x14085cf2d */
    int32_t obj94;             /* +0x94 lookup key B @0x14085cf49 */
    uint8_t flags98;           /* +0x98 phase-2 sum lane @0x14085d20f */
    uint8_t flags99;           /* +0x99 phase-2 sum lane @0x14085d217 */
} pw_f_c2s_weld_drill_rods_s368_note; /* sizeof 0x9a (packed, ends +0x9a; alloc 0xa0) */

/* session386 note (check-only mirror, delete-on-merge): S2C 0x7b
   add_hud_notification. Mirror struct for syntax verification ONLY;
   canonical offsets verified session386 vs codec 0x1402202a0 (TRUE
   .pdata 0x1402202a0-0x1402202fc, qword=1 @vt 0x140bb1c38) + maker
   0x14022dc80 + callee 0x1406943a0. Layout: vt@+0x00, subtype@+0x08,
   str16#1@+0x10 {buf@+0x10,len@+0x18,cap@+0x1c}, str16#2@+0x20
   {buf@+0x20,len@+0x28,cap@+0x2c}, i32@+0x30. Alloc 0x38 (end +0x34,
   4B tail slack). Wire = str16+str16+i32 (variable by string
   contents; string exchanges run BEFORE the i32 rem>=4 guard, so a
   short stream skips only the i32 lane). Logic notification event
   (callee alloc 0x30): vt@+0x00 (0x140b6fbc8 final, base 0x140b13308
   overwritten), strA@+0x08 {buf@+0x08,len@+0x10,cap@+0x14},
   strB@+0x18 {buf@+0x18,len@+0x20,cap@+0x24}, i32@+0x28 (end +0x2c).
   Do NOT cite this note as a TYPES-F row -- prior rows stand. */
typedef struct pw_f_s2c_case7b_payload_s386_note_shim {
    void* vtable;               /* +0x00 vt 0x140bb1c38 slot0 0x1402202a0 */
    uint64_t subtype;           /* +0x08 = 0x7b (123) */
    void* s1_buf;               /* +0x10 str16#1 buf */
    uint32_t s1_len;            /* +0x18 */
    uint32_t s1_cap;            /* +0x1c */
    void* s2_buf;               /* +0x20 str16#2 buf */
    uint32_t s2_len;            /* +0x28 */
    uint32_t s2_cap;            /* +0x2c */
    int32_t tail30;             /* +0x30 i32 lane (rem>=4 guard) */
} pw_f_s2c_case7b_payload_s386_note_shim; /* sizeof 0x38 (alloc exact; codec end +0x34) */
typedef struct pw_f_logic_notification_s386_note_shim {
    void* vtable;               /* +0x00 vt 0x140b6fbc8 notification (base 0x140b13308 overwritten @0x1406943e1-eb) */
    void* sa_buf;               /* +0x08 copy of msg s1 */
    uint32_t sa_len;            /* +0x10 */
    uint32_t sa_cap;            /* +0x14 */
    void* sb_buf;               /* +0x18 copy of msg s2 */
    uint32_t sb_len;            /* +0x20 */
    uint32_t sb_cap;            /* +0x24 */
    int32_t tail28;             /* +0x28 == msg tail30 */
} pw_f_logic_notification_s386_note_shim; /* sizeof 0x30 (alloc 0x30; end +0x2c) */

/* session387 note (check-only mirror, delete-on-merge): S2C 0x7c
   give_rewards. Mirror struct for syntax verification ONLY;
   canonical offsets verified session387 vs codec 0x1402205d0 (NO
   .pdata GAP prev-end 0x1402202fc next-begin 0x1402206a0,
   qword=1 @vt 0x140b1c2d0) + ring helper 0x1408f8300 + factory
   0x140229ac6 + maker 0x140788f20. Layout: vt@+0x00, subtype@+0x08,
   bool@+0x10, ring{buf@+0x18,div@+0x20,head@+0x24,count@+0x28}.
   Alloc 0x30 (fixed end +0x2c, 4B tail slack). Wire = bool(1B) +
   u16 count + N*(str16+i32 amt+i32 type) variable-length via
   0x1408f8300 tail (read arm clears via 0x14089dc50 + appends via
   0x1408d4500; write arm streams per-entry). Wire entry (0x18
   stride): str16{buf@+0x00,len@+0x08,cap@+0x0c} + amt@+0x10 +
   type@+0x14 (end +0x18). NOTE leg-local elem DIFFERS (type@+0x00
   preseed-1/amt@+0x18/ptr@+0x20 via 0x1408b85f0) -- do not confuse.
   Logic reward event (notify-callee alloc 0x20): vt@+0x00
   (0x140ae9098 final, base 0x140b13308 overwritten), ring
   {buf@+0x08,div@+0x10,head@+0x14,count@+0x18} (end +0x1c).
   Do NOT cite this note as a TYPES-F row -- prior rows stand. */
typedef struct pw_f_s2c_case7c_payload_s387_note_shim {
    void* vtable;               /* +0x00 vt 0x140b1c2d0 slot0 0x1402205d0 */
    uint64_t subtype;           /* +0x08 = 0x7c (124) */
    uint8_t flag10;             /* +0x10 bool lane (rem>=1 guard) */
    uint8_t pad11[7];           /* +0x11..+0x17 pad */
    void* ring_buf;             /* +0x18 */
    uint32_t ring_div;          /* +0x20 */
    uint32_t ring_head;         /* +0x24 */
    uint32_t ring_cnt;          /* +0x28 (end +0x2c) */
} pw_f_s2c_case7c_payload_s387_note_shim; /* sizeof 0x30 (alloc exact) */
typedef struct pw_f_ring_entry24_s387_note_shim {
    void* sbuf;                 /* +0x00 wire-entry str16 buf */
    uint32_t slen;              /* +0x08 */
    uint32_t scap;              /* +0x0c */
    int32_t amt10;              /* +0x10 */
    int32_t type14;             /* +0x14 (end +0x18) */
} pw_f_ring_entry24_s387_note_shim; /* sizeof 0x18 (stride exact) */
typedef struct pw_f_logic_reward_s387_note_shim {
    void* vtable;               /* +0x00 vt 0x140ae9098 (base 0x140b13308 overwritten) */
    void* r_buf;                /* +0x08 */
    uint32_t r_div;             /* +0x10 */
    uint32_t r_head;            /* +0x14 */
    uint32_t r_cnt;             /* +0x18 (end +0x1c) */
} pw_f_logic_reward_s387_note_shim; /* sizeof 0x20 (alloc exact) */

/* session388 note (check-only mirror, delete-on-merge): S2C 0x7d
   add_local_research. Mirror struct for syntax verification ONLY;
   canonical offsets verified session388 vs codec 0x140224ee0 (TRUE
   .pdata 0x140224ee0-0x140224f8b, qword=1 @vt 0x140b57778) + factory
   delegate 0x14022ae74 -> maker 0x1408f9090 + inline maker
   0x14022fd80 + callee 0x140778740. Layout: vt@+0x00, subtype@+0x08,
   id@+0x10, kind@+0x14, str16{buf@+0x18,len@+0x20,cap@+0x24},
   tail@+0x28. Alloc 0x30 (fixed end +0x2c, 4B tail slack). Wire =
   i32+i32+str16+i32 variable by string (short i32 lanes skip to the
   string, do NOT abort; short tail lane rets after the string).
   Logic set_active_research wrapper (callee alloc 0x10):
   vt@+0x00 (0x140b0aa18 final, base 0x140b13308 overwritten
   @0x14077897a), entry@+0x08 -> 0x28 research entry
   {id@+0x00,kind@+0x04,str{buf@+0x08,len@+0x10,cap@+0x14},
   tail@+0x18,link@+0x20} (end +0x28). Callee ALWAYS enqueues the
   wrapper (reuse and alloc paths converge @0x14077895b).
   Do NOT cite this note as a TYPES-F row -- prior rows stand. */
typedef struct pw_f_s2c_case7d_payload_s388_note_shim {
    void* vtable;               /* +0x00 vt 0x140b57778 slot0 0x140224ee0 */
    uint64_t subtype;           /* +0x08 = 0x7d (125) */
    int32_t id10;               /* +0x10 */
    int32_t kind14;             /* +0x14 */
    void* s_buf;                /* +0x18 str16 buf */
    uint32_t s_len;             /* +0x20 */
    uint32_t s_cap;             /* +0x24 */
    int32_t tail28;             /* +0x28 (end +0x2c) */
} pw_f_s2c_case7d_payload_s388_note_shim; /* sizeof 0x30 (alloc exact) */
typedef struct pw_f_logic_set_active_research_s388_note_shim {
    void* vtable;               /* +0x00 vt 0x140b0aa18 final (base 0x140b13308 overwritten @0x14077897a) */
    void* entry;                /* +0x08 -> callee research entry (0x28 alloc) */
} pw_f_logic_set_active_research_s388_note_shim; /* sizeof 0x10 (alloc 0x10 exact) */
typedef struct pw_f_research_entry28_s388_note_shim {
    int32_t id00;               /* +0x00 == msg id10 (type switch key) */
    int32_t kind04;             /* +0x04 == msg kind14 (ring2 key) */
    void* s_buf;                /* +0x08 str16 buf */
    uint32_t s_len;             /* +0x10 */
    uint32_t s_cap;             /* +0x14 */
    int32_t tail18;             /* +0x18 == msg tail28 */
    void* link20;               /* +0x20 (type1 lookup / type0 ring2 elem / else 0) */
} pw_f_research_entry28_s388_note_shim; /* sizeof 0x28 (alloc exact) */

/* session389 (F) -- S2C 0x7e remove_local_research check-only mirror.
   DO NOT MERGE as a second row for 0x140224f90: canonical s333 row
   pw_f_c2s_begin_research_s333_note (TYPES-F.h s333 block) owns the
   SHARED 3-home codec offsets. This note exists only to pin the S2C
   0x7e struct extents for syntax verification (compiled gcc gnu11-ok
   session389, sizeof 0x28 == alloc 0x28 exact) and the callee entry
   shape shared with s388. Delete this block on merge if it collides.
   vt 0x140b0dc70 COL 0x140bf5bb0 TD VA 0x140cd1680
   .?AUc_server_to_client_event_remove_local_research@@ slot0
   0x140224f90 (NO .pdata GAP; prev 0x140224ee0-0x140224f8b next
   0x140225020 pefile s389). Wire i32+i32+str16, NO tail dword
   (contrast 0x7d +0x28 lane s388). Callee 0x1407789b0 pre-scan
   enqueues set_active_research wrapper with entry=NULL before the
   ring1 scan, then ring-remove 0x1408be9f0 on hit (s389 finding 2). */
typedef struct pw_f_s2c_case7e_payload_s389_note_shim {
    void* vtable;               /* +0x00 vt 0x140b0dc70 slot0 0x140224f90 SHARED 3-home */
    uint64_t subtype;           /* +0x08 = 0x7e */
    int32_t f10;                /* +0x10 key1 */
    int32_t f14;                /* +0x14 key2 */
    void* s_buf;                /* +0x18 str16 buf */
    uint32_t s_len;             /* +0x20 */
    uint32_t s_cap;             /* +0x24 (end +0x28 == alloc 0x28) */
} pw_f_s2c_case7e_payload_s389_note_shim; /* sizeof 0x28 (alloc exact) */
typedef struct pw_f_logic_entry28_s389_note_shim {
    int32_t id00;               /* +0x00 == msg f10 */
    int32_t kind04;             /* +0x04 == msg f14 */
    void* s_buf;                /* +0x08 */
    uint32_t s_len;             /* +0x10 */
    uint32_t s_cap;             /* +0x14 */
    int32_t tail18;             /* +0x18 */
    void* link20;               /* +0x20 (s388 entry; 0x7e removes it) */
} pw_f_logic_entry28_s389_note_shim; /* sizeof 0x28 (alloc exact) */
typedef struct pw_f_logic_set_active_research_s389_note_shim {
    void* vtable;               /* +0x00 vt 0x140b0aa18 final (0x140b13308 overwritten @0x1407789ee-f5) */
    void* entry;                /* +0x08 -- 0x7e callee stores 0 here (null-entry wrapper) */
} pw_f_logic_set_active_research_s389_note_shim; /* sizeof 0x10 (alloc exact) */

/* session390 (F) -- S2C 0x7f unlock_research check-only mirror.
   DO NOT MERGE as a second row for 0x140224f90: canonical s333 row
   pw_f_c2s_begin_research_s333_note (TYPES-F.h s333 block) owns the
   SHARED 3-home codec offsets; s389 note owns the 0x7e home. This note
   exists only to pin the S2C 0x7f struct extents for syntax verification
   (compiled gcc gnu11-ok session390, sizeof 0x28 == alloc 0x28 exact)
   and the callee wrapper shapes. Delete this block on merge if it collides.
   vt 0x140b7ed00 COL 0x140bd07a8 TD VA 0x140cd59f0
   .?AUc_server_to_client_event_unlock_research@@ slot0
   0x140224f90 (NO .pdata GAP; prev 0x140224ee0-0x140224f8b next
   0x140225020 pefile s390). Wire i32+i32+str16, NO tail dword
   (contrast 0x7d +0x28 lane s388). Callee 0x140778aa0 type-switches on
   msg+0x10: type1 set-local + bare refresh_research_ui enqueue; type0
   unlock-ringB append + item-loop creates + research_complete enqueue,
   then shared tail (s390 finding 2). */
typedef struct pw_f_s2c_case7f_payload_s390_note_shim {
    void* vtable;               /* +0x00 vt 0x140b7ed00 slot0 0x140224f90 SHARED 3-home */
    uint64_t subtype;           /* +0x08 = 0x7f */
    int32_t f10;                /* +0x10 type (callee switch key) */
    int32_t f14;                /* +0x14 id (callee unlock key) */
    void* s_buf;                /* +0x18 str16 buf */
    uint32_t s_len;             /* +0x20 */
    uint32_t s_cap;             /* +0x24 (end +0x28 == alloc 0x28) */
} pw_f_s2c_case7f_payload_s390_note_shim; /* sizeof 0x28 (alloc exact) */
typedef struct pw_f_logic_refresh_research_ui_s390_note_shim {
    void* vtable;               /* +0x00 vt 0x140b157f0 final (0x140b13308 overwritten @0x140778c1e) */
} pw_f_logic_refresh_research_ui_s390_note_shim; /* sizeof 0x8 (alloc exact, bare) */
typedef struct pw_f_logic_research_complete_s390_note_shim {
    void* vtable;               /* +0x00 vt 0x140b8a198 final (0x140b13308 overwritten @0x140778e2c) */
    void* entry;                /* +0x08 completed-entry ptr r14 */
} pw_f_logic_research_complete_s390_note_shim; /* sizeof 0x10 (alloc exact) */
/* session391 (F) -- S2C 0x80 set_inventory check-only mirror.
   DO NOT MERGE as a second row for 0x14021ff90: F SYMBOLS-F:38 generic
   stub row (embedded_blob_at_10_stream_transfer_adapter) + F:220 tail
   row (net_buffer_transfer_embedded_blob) own the shared stub/tail
   offsets. This note exists only to pin the S2C 0x80 struct extents
   for syntax verification (compiled gcc gnu11-ok session391, sizeof
   0x28 == alloc 0x28 exact) and the callee holder/elem shapes.
   Delete this block on merge if it collides.
   vt 0x140b57920 COL 0x140bc4e38 TD VA 0x140ce4908
   .?AUc_server_to_client_event_set_inventory@@ slot0
   0x14021ff90 delegating stub -> tail 0x1408f80f0 (NO .pdata GAP
   stub; tail TRUE .pdata 0x1408f80f0-0x1408f8300 pefile s391 prev
   0x14021fa00-0x14021fd8f next 0x1402202a0). Wire u16 count +
   N*(str16 + 1B flag) variable, NO fixed end offset. Callee
   0x14077e150 clear+apply-by-name+rebuild over world ring
   [world+0xbb738] (s391 findings 1+2). */
typedef struct pw_f_s2c_case80_payload_s391_note_shim {
    void* vtable;               /* +0x00 vt 0x140b57920 slot0 0x14021ff90 SINGLE-home */
    uint64_t subtype;           /* +0x08 = 0x80 */
    void* r_buf;                /* +0x10 embedded ring buf */
    uint32_t r_cap;             /* +0x18 */
    uint32_t r_head;            /* +0x1c */
    uint32_t r_cnt;             /* +0x20 (end +0x24, alloc 0x28 tail slack) */
} pw_f_s2c_case80_payload_s391_note_shim; /* sizeof 0x28 (alloc exact) */
typedef struct pw_f_inv_elem24_s391_note_shim {
    void* s_buf;                /* +0x00 str16 buf */
    uint32_t s_len;             /* +0x08 */
    uint32_t s_cap;             /* +0x0c */
    uint8_t flag10;             /* +0x10 (sete-normalized codec-side; raw byte callee-side) */
} pw_f_inv_elem24_s391_note_shim; /* sizeof 0x18 (stride exact) */
