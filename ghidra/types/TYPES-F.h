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
