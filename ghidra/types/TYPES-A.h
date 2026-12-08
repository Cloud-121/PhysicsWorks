/*
 * Worker A types (Steam/networking/save-load). Plain C, offsets in comments.
 * Base types (stdint names, pw_msvc_string/vector) come from 00-base.h.
 * Recovered 2026-12-08 (22:43 UTC session) from Ghidra pseudocode cited per struct.
 */

/* Byte-stream cursor passed to every network message serialize method.
 * Mode byte at +0x14: 0 = read (stream -> object fields), nonzero = write
 * (object fields -> stream). Evidence: serialize bodies of
 * c_client_to_server_request_debug_spawn_character_serialize (0x140232460,
 * ev_e51c481e) and vehicle serialize (0x140232430, ev_0b75abde), and the
 * factory head FUN_140234dd0 (ev_57c96bc0). Total size beyond +0x15 unknown. */
typedef struct swa_network_stream {
    uint64_t unknown_0x00;   /* 0x00 untouched in observed serialize code */
    uint8_t *cursor;         /* 0x08 current read/write position */
    uint32_t remaining;      /* 0x10 bytes left; decremented per field */
    uint8_t mode;            /* 0x14 0=deserialize, !=0=serialize */
    uint8_t unknown_0x15[3]; /* 0x15 padding/tail, not observed */
} swa_network_stream;

/* One entry of the network message-name registry built by
 * network_message_registry_register (0x140237a90, ev_97b85767).
 * Entries are strided 0x30 (e.g. debug_spawn_vehicle at entry offset 0x1460,
 * debug_spawn_character at 0x1490 within the registry object).
 * FUN_1409a1120(*(uint64_t *)entry, name, len+1) copies the name into the
 * buffer allocation returned at +0x00. Bytes +0x0c..+0x2f unobserved. */
typedef struct swa_network_message_registry_entry {
    char *name_buf;          /* 0x00 heap buffer holding the message name */
    uint32_t name_len;       /* 0x08 strlen(name), e.g. 0x13 debug_spawn_vehicle */
    uint32_t unknown_0x0c;   /* 0x0c unobserved */
    uint64_t unknown_0x10;   /* 0x10 unobserved */
    uint64_t unknown_0x18;   /* 0x18 unobserved */
    uint64_t unknown_0x20;   /* 0x20 unobserved */
    uint64_t unknown_0x28;   /* 0x28 unobserved; entry size is 0x30 */
} swa_network_message_registry_entry;

/* c_client_to_server_request_debug_spawn_character, alloc size 0xa8.
 * Type id 0x24 at +0x08 (ev_40551b96 factory case 0x24 in FUN_140234dd0).
 * +0x10..0x8f identity-initialized 4x4 double matrix (ctor-default pattern
 * qword 0x3ff0000000000000 on diagonal at indices 2,7,12,17).
 * Extra fields from serialize 0x140232460 (ev_e51c481e). */
typedef struct swa_debug_spawn_character_request {
    void *vftable;           /* 0x00 c_client_to_server_request_debug_spawn_character::vftable (0x140b83950) */
    uint32_t type_id;        /* 0x08 = 0x24 */
    uint32_t unknown_0x0c;   /* 0x0c padding */
    double transform[16];    /* 0x10 base-serialized by FUN_140188bb0(stream, this+0x10) */
    uint64_t field_0x90;     /* 0x90 serialize width 8; dispatcher writes FUN_140174e40-derived value here in case 0x32 */
    uint32_t field_0x98;     /* 0x98 serialize width 4 */
    uint32_t field_0x9c;     /* 0x9c serialize width 4; dispatcher writes time_ms_since_start() result */
    uint8_t field_0xa0;      /* 0xa0 bool */
    uint8_t unknown_0xa1[3]; /* 0xa1 padding */
    uint32_t field_0xa4;     /* 0xa4 serialize width 4 */
} swa_debug_spawn_character_request;

/* c_client_to_server_request_debug_spawn_vehicle, alloc size 0xa0.
 * Type id 0x23 at +0x08 (ctor 0x1402323a0, ev_46ee17d3). Same identity
 * transform block at +0x10, serialized by 0x140232430 (ev_ee6e9172).
 * CORRECTION (2026-12-08 22:47 session): +0x90 is NOT a u32 field. In
 * network_event_dispatcher case 0x31 (ev_4686248b, pseudo offset ~42,946;
 * ctor call site 0x140791ca6, ev_0065d2ef) the built object gets a string
 * at +0x90: FUN_14017ca10(obj+0x90, len) inits it, FUN_1409a1120 copies the
 * name string (from the dispatcher request at param_7) into *(char**)(obj+0x90),
 * and *(uint32_t*)(obj+0x98) = name length. The earlier u32-at-+0x90/+0x94
 * reading came from 0x1402325e0, which is spawn_creature's serialize (below),
 * not this class's: this class's vftable (0x140b9e5c8) has a single slot
 * (0x140232430); the following COL/vftable in .rdata belongs to
 * c_client_to_server_request_spawn_creature (COL 0x140bf5510 and vftable
 * 0x140b9e600 confirmed by REA inspect_address_context names, 22:47
 * session). +0x9c within the 0xa0 alloc still unobserved
 * (likely string capacity, by analogy with swa_server_config strings). */
typedef struct swa_debug_spawn_vehicle_request {
    void *vftable;           /* 0x00 ::vftable (0x140b9e5c8), single slot = serialize 0x140232430 */
    uint32_t type_id;        /* 0x08 = 0x23 */
    uint32_t unknown_0x0c;   /* 0x0c padding */
    double transform[16];    /* 0x10..0x8f; dispatcher case 0x31 overwrites all 16 qwords */
    char *name_buf;          /* 0x90 heap buffer of the name string (dispatcher case 0x31) */
    uint32_t name_len;       /* 0x98 strlen(name) */
    uint32_t unknown_0x9c;   /* 0x9c unobserved (string capacity candidate) */
} swa_debug_spawn_vehicle_request;

/* c_client_to_server_request_spawn_creature, alloc size 0x98.
 * Factory case 0x26 (FUN_140234dd0, ev_c89d6bc4): alloc 0x98, [1]=0x26,
 * same identity-transform init, goto common serialize tail.
 * Serialize 0x1402325e0 (ev_f029b3fb): FUN_140188bb0(stream,this+0x10),
 * then u32 at +0x90 and u32 at +0x94 (each stream-guarded, width 4). */
typedef struct swa_spawn_creature_request {
    void *vftable;           /* 0x00 c_client_to_server_request_spawn_creature::vftable (0x140b9e600), single slot */
    uint32_t type_id;        /* 0x08 = 0x26 */
    uint32_t unknown_0x0c;   /* 0x0c padding */
    double transform[16];    /* 0x10..0x8f */
    uint32_t field_0x90;     /* 0x90 serialize width 4 (0x1402325e0) */
    uint32_t field_0x94;     /* 0x94 serialize width 4 (0x1402325e0) */
} swa_spawn_creature_request;

/* c_network_message_client_to_server_request (envelope, outer type 3).
 * Alloc 0xd0 in network_envelope_create_and_enqueue (0x14023d950,
 * ev_8a31114b) and in outer-collection case 3 (0x14023cc80, ev_7aba307f):
 * [1]=3 (outer type at +0x08), *obj=vftable (0x140b8a558),
 * *(uint16_t*)(obj+0x10)=inner type id (param_2 of the create helper;
 * serialize 0x14023ca90 ev_df09440f read/write-guards this u16 first),
 * embedded queue struct at +0x18 (buf ptr +0x18, capacity +0x20,
 * head +0x24, count +0x28 by analogy with the session queues;
 * FUN_140236ed0 enqueues inner request objects into it, see
 * network_build_outgoing_requests ev_7afa12f7), mutex inited at +0x30
 * (_Mtx_init_in_situ), FUN_14095ebec(+0x80) one-time init, +0xc8 = 0.
 * Serialize (0x14023ca90) then calls network_message_factory_create
 * on the embedded queue at +0x18. Total alloc 0xd0; tail beyond +0x88
 * only partially observed (+0xc8 zeroed in ctor). */
typedef struct swa_client_to_server_envelope {
    void *vftable;           /* 0x00 ::vftable (0x140b8a558), single slot = serialize 0x14023ca90 */
    uint32_t outer_type;     /* 0x08 = 3 */
    uint32_t unknown_0x0c;   /* 0x0c */
    uint16_t inner_type;     /* 0x10 inner c_client_to_server_request_* type id (0x23 debug_spawn_vehicle etc.) */
    uint16_t unknown_0x12;   /* 0x12 */
    uint32_t unknown_0x14;   /* 0x14 */
    void *inner_queue_buf;   /* 0x18 embedded queue buffer ptr */
    uint32_t inner_queue_cap;/* 0x20 */
    uint32_t inner_queue_head;/* 0x24 */
    uint32_t inner_queue_count;/* 0x28 (offsets by ring-queue analogy; count/cap order medium confidence) */
    uint8_t unknown_0x2c[4]; /* 0x2c */
    uint8_t mutex_0x30[0x50];/* 0x30 _Mtx_init_in_situ; extent guessed to FUN_14095ebec arg at +0x80 */
    uint8_t unknown_0x80[0x48];/* 0x80 FUN_14095ebec subject; +0xc8 zeroed by ctor */
} swa_client_to_server_envelope;

/* Dedicated-server config defaults, built by server_config_defaults_ctor
 * (0x140241d10, ev_3a2dd912). String objects here are 0x18-byte slots
 * (buf ptr +0x00, len u32 +0x08, cap u32 at +0x10 for the first string)
 * BUT scalar fields are interleaved between them, so the offsets below
 * are taken literally from the ctor stores; string-slot stride semantics
 * (cap field position for strings 2-4) remain medium confidence.
 * First string is EMPTY: source DAT_140ae18ee is a single NUL byte
 * (verified by direct exe read) -> blank save_name falls back to
 * "autosave_server" per the "?save" help text at 0x140ba9e80.
 * FUN_14017ca10(str_obj, cap) inits each string; FUN_1409a1120 copies
 * len+1 bytes. Fields the ctor never stores (e.g. +0x0c, +0x24, +0x60)
 * are listed only where observed; gaps may be uninitialized in the
 * ctor (candidate bug, needs a config-file reader cross-check). */
typedef struct swa_server_config {
    char *save_name_buf;     /* 0x00 "" (empty) */
    uint32_t save_name_len;  /* 0x08 = 0 */
    uint32_t unknown_0x0c;   /* 0x0c not stored by ctor */
    uint32_t field_0x10;     /* 0x10 = 0x20 (32; cap of string 1 OR scalar - unresolved) */
    uint32_t unknown_0x14;   /* 0x14 */
    char *autosave_buf;      /* 0x18 "autosave" */
    uint32_t autosave_len;   /* 0x20 = 8 */
    uint32_t unknown_0x24;   /* 0x24 not stored by ctor */
    uint32_t port;           /* 0x28 = 0x63dc (25564) - by value; Steam P2P default candidate */
    uint32_t unknown_0x2c;   /* 0x2c */
    char *server_name_buf;   /* 0x30 "Stormworks-Server" */
    uint32_t server_name_len;/* 0x38 = 0x11 (17) */
    uint32_t field_0x40;     /* 0x40 = 0 */
    uint32_t max_players_a;  /* 0x44 = 0x1e (30) - max-players candidate A */
    uint32_t max_players_b;  /* 0x48 = 0x1e (30) - max-players candidate B (duplicate value, role unresolved) */
    char *map_buf;           /* 0x50 "data/tiles/island12.xml" */
    uint32_t map_len;        /* 0x58 = 0x17 (23) */
    uint32_t unknown_0x5c;   /* 0x5c not stored by ctor */
    uint64_t unknown_0x60;   /* 0x60 not stored by ctor (cap?) */
    uint8_t flags_0x68[5];   /* 0x68..0x6c not stored by ctor */
    uint8_t flag_0x6d;       /* 0x6d = 1 (qword 0x101 at +0x6d, LE) */
    uint8_t flag_0x6e;       /* 0x6e = 1 */
    uint8_t flags_0x6f[6];   /* 0x6f..0x74 = 0 (qword 0x101) */
    uint8_t flag_0x75;       /* 0x75 = 0 (u32 0x01010100 at +0x75, LE bytes 00 01 01 01) */
    uint8_t flag_0x76;       /* 0x76 = 1 */
    uint8_t flag_0x77;       /* 0x77 = 1 */
    uint8_t flag_0x78;       /* 0x78 = 1 */
    uint8_t flag_0x79;       /* 0x79 = 0 */
    uint8_t unknown_0x7a[2]; /* 0x7a..0x7b */
    uint32_t field_0x7c;     /* 0x7c = 20000 (role unresolved) */
    uint64_t unknown_0x80;   /* 0x80 not stored (gap before 0x84 store) */
    uint64_t zero_0x84;      /* 0x84 = 0 (u64 store) - overlaps 0x80 slot partially; see ctor */
    uint8_t flag_0x8c;       /* 0x8c = 1 */
    uint8_t unknown_0x8d[0x93];/* 0x8d..0x11f zeroed by ctor (qword/u32 stores) */
    uint32_t field_0x120;    /* 0x120 = 0x101 (same flag-pair pattern as +0x6d) */
    uint8_t flag_0x124;      /* 0x124 = 0 */
    uint8_t unknown_0x125[3];/* 0x125 tail; struct extent >= 0x128 */
} swa_server_config;
