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
};                            /* alloc 0x18; executor case 50 at 0x1407b8282 stores obj+8 qword into game_state+0x3c80 */
