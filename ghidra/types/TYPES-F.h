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
