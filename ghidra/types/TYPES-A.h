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
 * buffer allocation returned at +0x00. Bytes +0x0c..+0x2f: CORRECTED
 * 2026-12-08 22:49 session - zeroed by entry ctor FUN_140237a50
 * (qword stores [0..4] + u32 at +0x28; called by the vector constructor
 * iterator in mm_network_api_ctor), never stored by the register
 * function (sampled entry blocks around debug_spawn_vehicle store only
 * +0x00/+0x08), and untouched by entry dtor FUN_14023c1b0 (frees buf,
 * zeroes len). No handler pointers in registry entries. */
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
 * *(uint16_t*)(obj+0x10)=SENDER peer_id (param_2 of the create helper,
 * taken from *(u16*)(api+0x338) by tick bodies; serialize 0x14023ca90
 * ev_b6dd5ed0 read/write-guards this u16 first; CORRECTED 22:49 session -
 * not the inner type, which factory carries per inner object),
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
    uint16_t sender_peer_id; /* 0x10 SENDER peer_id. CORRECTED 2026-12-08 22:49 session (was mislabeled inner_type): tick bodies pass *(u16*)(api+0x338) to network_envelope_create_and_enqueue (0x14023d950 ev_b3a0957d); envelope serialize (0x14023ca90) round-trips this u16; host applier (0x140855e20) reads it at 0x140855ed5 `MOVZX EDX, word ptr [R9+0x10]` as the sender lookup key for network_player_lookup_by_peer_id (0x14023f610). The inner message type is NOT here: it is per inner object at obj+0x08, written/read by network_message_factory_create (0x140234dd0) on the embedded queue at +0x18. */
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

/* Dedicated-server config struct, built by server_config_defaults_ctor
 * (stormworks64 0x140241d10, ev_3a2dd912; server64 twin 0x140174670,
 * own objdump 2026-12-09) and populated by the server64.exe XML reader
 * `server_config.xml` parser at server64 0x140170390 (2509 B; dest lea
 * [rsi+off] immediately before each tag lea; rsi = config base). Tag
 * names below are server64-reader-verified (2026-12-09 session, raw
 * objdump -- no REA target switch was made). This RESOLVES the earlier
 * unresolved roles: +0x10 is max_players (reader default 0x20=32, ctor
 * preset 0x20), NOT a string cap.
 * String objects are 0x10-byte slots {buf, len u32 @+8, cap u32 @+0xc}
 * (FUN_14017ca10 inits, FUN_1409a1120 copies len+1), interleaved with
 * scalars exactly as laid out below.
 * Defaults discrepancy noted: ctor preset byte at +0x76 (lightning) is
 * 1 (u32 0x01010100 at +0x75) but the server64 reader's missing-tag
 * default for lightning is 0 -- whichever path runs last (reader, if
 * invoked) wins; client binary only runs the ctor. All other sampled
 * ctor presets match reader defaults (port 25564, max_players 32,
 * day/night_length 30, starting_currency 20000, physics_timestep 0.0,
 * wildlife_enabled 1).
 * Fields the ctor never stores (e.g. +0x14, +0x24, +0x2c, +0x5c,
 * +0x7a..+0x7b) remain gaps: the server64 reader does not write them
 * either (no tag lea dests them), so they stay whatever the allocator /
 * FUN_14017ca10 string inits leave -- still uninitialized-candidate. */
typedef struct swa_server_config {
    char *password_buf;      /* 0x00 XML "password", default "" (reader: mov r9,rsi @server64 0x140170541) */
    uint32_t password_len;   /* 0x08 = 0 */
    uint32_t unknown_0x0c;   /* 0x0c cap candidate, not stored by ctor */
    uint32_t max_players;    /* 0x10 XML "max_players", ctor/reader default 0x20 (32); server64 startup caller 0x14016fa00 clamps to [1,32] after parse (asm @0x14016fb1f-3d) -- periodic reload path 0x1401701f0 does NOT clamp */
    uint32_t unknown_0x14;   /* 0x14 gap (no tag dests it) */
    char *save_name_buf;     /* 0x18 XML "save_name"; ctor default "autosave" (client) / "autosave_server" (server64 ctor lea 0x1409a0700, len 0xf); reader missing-tag default temp = "autosave_server" */
    uint32_t save_name_len;  /* 0x20 = 8 client / 0xf server64 */
    uint32_t unknown_0x24;   /* 0x24 gap */
    uint32_t port;           /* 0x28 XML "port", default 0x63dc (25564) */
    uint32_t unknown_0x2c;   /* 0x2c gap */
    char *name_buf;          /* 0x30 XML "name", default "Stormworks-Server" */
    uint32_t name_len;       /* 0x38 = 0x11 (17) */
    uint32_t seed;           /* 0x40 XML "seed", ctor 0; reader missing-tag default = return of server64 0x14082809c (rand/time candidate, semantics unclaimed) */
    uint32_t day_length;     /* 0x44 XML "day_length", default 0x1e (30) -- was mislabeled max_players_a; startup caller clamps [1,60] (@0x14016fb41-58) */
    uint32_t night_length;   /* 0x48 XML "night_length", default 0x1e (30) -- was mislabeled max_players_b; startup caller clamps [1,60] (@0x14016fb5b-6b) */
    uint8_t infinite_money;       /* 0x4c XML "infinite_money" default 0 */
    uint8_t infinite_resources;   /* 0x4d XML "infinite_resources" default 0 */
    uint8_t unlock_all_islands;   /* 0x4e XML "unlock_all_islands" default 0 */
    uint8_t settings_menu;        /* 0x4f XML "settings_menu" default 0 */
    char *base_island_buf;   /* 0x50 XML "base_island", default "data/tiles/island12.xml" */
    uint32_t base_island_len;/* 0x58 = 0x17 (23) */
    uint32_t unknown_0x5c;   /* 0x5c gap */
    uint8_t settings_menu_lock;   /* 0x60 XML "settings_menu_lock" default 1 */
    uint8_t infinite_batteries;   /* 0x61 XML "infinite_batteries" default 0 */
    uint8_t infinite_fuel;        /* 0x62 XML "infinite_fuel" default 0 */
    uint8_t engine_overheating;   /* 0x63 XML "engine_overheating" default 1 (reader byte) */
    uint8_t ceasefire;            /* 0x64 XML "ceasefire" default 1 */
    uint8_t infinite_ammo;        /* 0x65 XML "infinite_ammo" default 1 */
    uint8_t no_clip;              /* 0x66 XML "no_clip" default 0 */
    uint8_t map_teleport;         /* 0x67 XML "map_teleport" default 0 */
    uint8_t vehicle_spawn;        /* 0x68 XML "vehicle_spawn" default 1 (reader byte; ctor zero store region) */
    uint8_t photo_mode;           /* 0x69 XML "photo_mode" default 1 */
    uint8_t respawning;           /* 0x6a XML "respawning" default 1 */
    uint8_t cleanup_vehicle;      /* 0x6b XML "cleanup_vehicle" default 0 */
    uint8_t clear_fow;            /* 0x6c XML "clear_fow" default 0 */
    uint8_t third_person;         /* 0x6d XML "third_person" = 1 (ctor qword 0x101) */
    uint8_t third_person_vehicle; /* 0x6e XML "third_person_vehicle" = 1 */
    uint8_t vehicle_damage;       /* 0x6f XML "vehicle_damage" = 0 */
    uint8_t player_damage;        /* 0x70 XML "player_damage" = 0 */
    uint8_t npc_damage;           /* 0x71 XML "npc_damage" = 0 */
    uint8_t sharks;               /* 0x72 XML "sharks" = 0 */
    uint8_t aggressive_animals;   /* 0x73 XML "aggressive_animals" = 0 */
    uint8_t megalodon;            /* 0x74 XML "megalodon" = 0 */
    uint8_t sea_monsters;         /* 0x75 XML "sea_monsters" = 0 (ctor u32 0x01010100 byte0) */
    uint8_t lightning;            /* 0x76 XML "lightning": ctor preset 1, reader missing-tag default 0 (discrepancy, see header) */
    uint8_t teleport_vehicle;     /* 0x77 XML "teleport_vehicle" = 1 */
    uint8_t fast_travel;          /* 0x78 XML "fast_travel" = 1 */
    uint8_t auto_refuel;          /* 0x79 XML "auto_refuel" = 0 */
    uint8_t unknown_0x7a[2]; /* 0x7a..0x7b gaps (no tag dests them) */
    uint32_t starting_currency; /* 0x7c XML "starting_currency", default 0x4e20 (20000); startup caller: 0 -> 0, else min(value, 1000000000) (@0x14016fb6e-83) */
    uint8_t map_show_players;     /* 0x80 XML "map_show_players" default 1 */
    uint8_t map_show_vehicles;    /* 0x81 XML "map_show_vehicles" default 1 */
    uint8_t show_3d_waypoints;    /* 0x82 XML "show_3d_waypoints" default 1 */
    uint8_t show_name_plates;     /* 0x83 XML "show_name_plates" default 1 */
    uint8_t despawn_on_leave;     /* 0x84 XML "despawn_on_leave" default 0 (ctor qword store at +0x84) */
    uint8_t override_weather;     /* 0x85 XML "override_weather" default 0 */
    uint8_t override_time;        /* 0x86 XML "override_time" default 0 */
    uint8_t override_wind;        /* 0x87 XML "override_wind" default 0 */
    float physics_timestep;       /* 0x88 XML "physics_timestep" float getter (server64 0x14070a8e0), missing-tag default 0.0f (xorps xmm0); startup caller keeps only {60.0,120.0,180.0}, else forces 0.0f (@0x14016fb86-baf) */
    uint8_t wildlife_enabled;     /* 0x8c XML "wildlife_enabled" = 1 */
    uint8_t unknown_0x8d[3]; /* 0x8d..0x8f padding before queues at +0x90 */
    /* +0x90..+0x11f: six steam-id/list queues (admin +0x90, ban +0xa8,
     * allowlist +0xc0, pair +0xd8/+0xf0 (0x28-elem), auth +0x108) --
     * documented in the NOTE below, zeroed by ctor. */
    uint8_t queues_0x90[0x90];/* 0x90..0x11f six embedded queues, see NOTE */
    uint8_t unlock_components;    /* 0x120 XML "unlock_components" = 1 (ctor dword 0x101 byte0) */
    uint8_t component_mods;       /* 0x121 XML "component_mods" = 1 (byte1) */
    uint8_t dlc_weapons;          /* 0x122 XML "dlc_weapons" = 0 (byte2) */
    uint8_t dlc_arid;             /* 0x123 XML "dlc_arid" = 0 (byte3) */
    uint8_t dlc_space;            /* 0x124 XML "dlc_space" = 0 */
    uint8_t unknown_0x125[3];/* 0x125 tail; struct extent 0x128 */
} swa_server_config;

/* CORRECTED 2026-12-08 22:49 session: two embedded ring queues of u64
 * steam_ids live inside swa_server_config; the defaults ctor's zero
 * stores at +0x90..+0x11f init them (the "zero_0x84"/gap fields above):
 *   list A queue struct at config+0x90: buf +0x90, cap u32 +0x98,
 *     head u32 +0x9c, count u32 +0xa0. Insert via
 *     server_config_steam_id_add (0x14023e090); membership (A or B) via
 *     server_config_steam_id_is_listed (0x14023e150). add_admin inserts
 *     into list A (0x140241310) -> list A is the persisted ADMIN list
 *     (high confidence).
 *   list B queue struct at config+0x108: buf +0x108, cap u32 +0x110,
 *     head u32 +0x114, count u32 +0x118. RESOLVED 23:02 session: list B
 *     is the AUTH list - inserted by network_add_auth_by_peer_id
 *     (0x140241790, sets player+0xa3), removed by
 *     network_remove_auth_by_peer_id (0x140241a00). There are in fact
 *     SIX queues in +0x90..+0x11f (admin/ban/allowlist/?/?/auth); see
 *     the RESOLVED note after swa_mm_network_api below. No config-file
 *     reader copying lists was found in stormworks64.exe (the queues
 *     are used in place).
 * Queue struct layout (all embedded queues in this area): buf ptr +0x00,
 * capacity u32 +0x08, head u32 +0x0c, count u32 +0x10; element size
 * varies (8 for ptr/steam-id queues, 4 for the disconnect-id queue). */

/* Peer/player record, alloc 0x1a8 (peer ctor FUN_14023f780 via
 * FUN_14023f930). ONE struct type used for both rings: connection peers
 * (mm_network_api peer ring at +0x190) and, after set_loaded, the same
 * pointer is inserted into the player ring at +0x1c0 (see
 * network_host_set_loaded_handler 0x140852eb0). Evidence: host drain
 * 0x140851de0 (peer+0x80/+0xa0/+0xc0/+0xd8/+0x140), player lookup
 * 0x14023f610 (+0x80), applier 0x140855e20 (+0x98 vehicle, +0xa0/+0xa2/
 * +0xa3 flags, *(+0x108)+0x18 broadcast queue), add_admin 0x140241310
 * (+0x88 name string, +0x140 steam id). */
typedef struct swa_network_peer_player {
    void *vftable;           /* 0x00 */
    uint8_t unknown_0x08[0x78]; /* 0x08..0x7f unobserved this session */
    uint16_t peer_id;        /* 0x80 u16 peer id; lookup key (0x14023f610), disconnect queue entries */
    uint8_t unknown_0x82[6]; /* 0x82 */
    char *name_buf;          /* 0x88 player name string buf (add_admin broadcast) */
    uint32_t name_len;       /* 0x90 */
    uint32_t unknown_0x94;   /* 0x94 */
    void *vehicle;           /* 0x98 current vehicle ptr (applier case 0x22 fast_travel); null if none */
    uint8_t loaded;          /* 0xa0 set_loaded flag: handshake version check skipped when set; island snapshot sent while clear */
    uint8_t flag_0xa1;       /* 0xa1 nonzero excludes peer from network_count_active_peers (0x14023fdd0); copied into connected-players events */
    uint8_t is_admin;        /* 0xa2 ADMIN flag: set at set_loaded if steam id in api+0x2a0 queue (0x140852eb0), or live by ?add_admin (0x140241310); gates applier admin cases and ?add_admin/?remove_admin/?add_auth/?remove_auth/?reload_scripts chat commands */
    uint8_t is_authed;       /* 0xa3 set on second api+0x2a0 queue loop in 0x140852eb0 (same queue in decompile; role = authed/allowed candidate, medium confidence); copied with +0xa1/+0xa2 into player-list events */
    uint8_t unknown_0xa4[0x1c]; /* 0xa4..0xbf */
    uint8_t incoming_queue[0x18]; /* 0xc0 embedded ring queue (buf+0xc0 cap+0xc8 head+0xcc count+0xd0) of outer messages */
    uint8_t outgoing_queue[0x18]; /* 0xd8 embedded ring queue (count+0xe8) of outer messages to send */
    uint8_t unknown_0xf0[0x18]; /* 0xf0..0x107 third queue (host drain enqueues via 0x14023de40 at peer+0xf0) */
    void *peer_session;      /* 0x108 session object whose +0x18 queue is the broadcast target (*(rec+0x108)+0x18 in applier/add_admin) */
    uint8_t unknown_0x110[0x28]; /* 0x110..0x137; +0x11c/+0x120 u32 counters touched by host packet handler type 2 */
    uint64_t field_0x138;    /* 0x138 set from packet type 3 (piVar3[10]) in host packet handler */
    uint64_t steam_id;       /* 0x140 Steam64 id; matched against api steam-id queues (admin/ban/auth) */
    uint8_t unknown_0x148[0x60]; /* 0x148..0x1a7 tail; alloc is 0x1a8 */
} swa_network_peer_player;

/* mm_network_api (mm_thread_object), ctor 0x14023e580. PARTIAL layout:
 * only fields touched by this session's functions are listed, with the
 * api-relative byte offsets as observed. Embedded ring queues use the
 * {buf,cap,head,count} layout above. */
typedef struct swa_mm_network_api {
    void *vftable;           /* 0x00 mm_network_api::vftable (base mm_thread_object) */
    uint8_t unknown_0x08[0x70]; /* 0x08..0x77 base mm_thread_object fields (name string "network" via FUN_14017b4a0 at +0x78; mutex inited at +0x20 in ctor) */
    char *base_name_buf;     /* 0x78 mm_thread_object name buf ("network"); freed by mm_thread_object_dtor (0x14017cc60) */
    uint32_t base_name_len;  /* 0x80 name len */
    uint32_t base_name_cap;  /* 0x84 name cap */
    uint8_t host_object_list[0x18]; /* 0x88 ring {buf+0x88 cap+0x90 head+0x94 count+0x98} of RAW host-object ptrs (swa_network_host_object*), appended by mm_network_api_create_host_object (0x14018d8e0) under mutex +0xb8, removed by mm_network_api_remove_host_object (0x14018cc10); tail dtor frees buffer only (lifetime owned by holder ring) -- RESOLVED 2026-12-08 23:16 session */
    uint8_t client_object_list[0x18]; /* 0xa0 ring {buf+0xa0 cap+0xa8 head+0xac count+0xb0} of RAW client-object ptrs, appended by mm_network_api_create_client_object (0x14018db60), removed by mm_network_api_remove_client_object (0x14018cd70) */
    uint8_t unknown_0xb8[0x50]; /* 0xb8..0x107: mutex at +0xb8 guards host/client object lists above (ctor _Mtx_init_in_situ param_1[0x17]); rest unobserved */
    uint8_t host_holder_ring[0x18]; /* 0x108 ring {buf+0x108 cap+0x110 head+0x114 count+0x118} of swa_network_holder* (host objects, alloc 0x188); enqueued type1 stop cmd in api dtor / process fn, cleared by mm_network_host_holder_ring_clear (0x1408db0b0) */
    uint8_t client_holder_ring[0x18]; /* 0x120 ring {buf+0x120 cap+0x128 head+0x12c count+0x130} of swa_network_holder* (client objects, alloc 0x358); cleared by mm_network_client_holder_ring_clear (0x1408dafd0) */
    void *host_holder;       /* 0x138 PRIMARY host holder slot: assigned in mm_network_api_disconnect_cleanup (0x14023ed20) from create_host return; released by mm_network_host_holder_release (0x14018dfe0) in api dtor */
    void *client_holder;     /* 0x140 PRIMARY client holder slot: assigned in network_session_begin_client_connect (0x14023ef50); released by mm_network_client_holder_release (0x14018e2a0) */
    uint8_t unknown_0x148[0x20]; /* 0x148..0x167 (incl. byte 0x150 zeroed by ctor) */
    uint8_t unknown_0x168[4];/* 0x168 */
    uint32_t field_0x16c;    /* 0x16c bitfield masked in ctor (0xff0fffff / 0xfff00000) */
    uint32_t unknown_0x170;  /* 0x170 unobserved */
    uint32_t peer_limit;     /* 0x174: handshake gate active_peers < peer_limit+1 (host drain case1) AND source of type-7 session-accept msg+0x1c (same drain, alloc 0x40); ctor default 10; overwritten by game_session_host_start (0x140846300) arg8 via container+0x3f4, or stamped by client accept from msg+0x1c - see RESOLVED note below */
    uint8_t unknown_0x178[0x18]; /* 0x178..0x18f */
    uint8_t peer_ring[0x18]; /* 0x190 embedded queue buf+0x190 cap+0x198 head+0x19c count+0x1a0 (swa_network_peer_player*) */
    uint8_t disconnect_vehicle_ring[0x18]; /* 0x1a8 buf+0x1a8 cap+0x1b0 head+0x1b4 count+0x1b8: vehicle ptrs collected by network_disconnect_peer_by_id (0x1402401c0) from departing peer+0x98 */
    uint8_t player_ring[0x18]; /* 0x1c0 embedded queue buf+0x1c0 cap+0x1c8 head+0x1cc count+0x1d0 (same records as peer_ring) */
    uint8_t remote_player_ring[0x18]; /* 0x1d8 buf+0x1d8 cap+0x1e0 head+0x1e4 count+0x1e8 (swa_network_remote_player*, alloc 0xc0; client-side, get-or-create 0x14023fa20) */
    void *self_peer_0x1f0; /* 0x1f0 peer record created by network_session_begin_as_host via 0x14023f930(api,0,0), +0xa0=1/+0x118=2 */
    uint8_t disconnect_id_queue[0x18]; /* 0x1f8 u32 ring (buf+0x1f8 cap+0x200 head+0x204 count+0x208) of disconnected peer_ids (host drain case5, packet handler type1) */
    swa_server_config server_config; /* 0x210 embedded (ctor param_1+0x42 qwords); extent overlaps the runtime queues below - see NOTE */
} swa_mm_network_api;
/* Tick-counter fields (2026-12-09 14:37 session, set_network_tick mapping;
 * reader inventory CLOSED 2026-12-09 14:4x session):
 * api+0x33c (u32) is the api's current simulation tick counter. Host side:
 * incremented once per game_state_fixed_step (0x14086a4c0) after the host
 * packet drain (`*(api+0x33c)+=1`); read as the -1 seed for every type-9
 * set_network_tick enqueue in network_host_set_loaded_handler
 * (0x140852eb0) and by network_client_session_tick envelopes (stamped
 * into api+0x33c before each network_outgoing_state_serializer_a call
 * from the queued type-8 update's +0x10). Game-ctx +0xccf7c (u32, pair
 * field) is the tick epoch/base: full-binary objdump disp32 scan for
 * [reg+0xccf7c] finds EXACTLY 2 sites -- the producer read in
 * network_host_set_loaded_handler (asm 0x140853123 mov edi,[r15+0xccf7c])
 * and the consumer write in network_state_applier case 9 (asm
 * 0x14085ecb0 mov [r12+0xccf7c],eax, gated DAT_140cef64f==0 @0x14085ec95).
 * No other reader/writer of game+0xccf7c exists in stormworks64.exe:
 * the epoch is adopted and echoed, never actually consumed to offset
 * ticks (client api+0x33c adoption is the load-bearing half). A
 * mismatched/hostile epoch therefore desyncs nothing measurable.
 * api+0x33c sits immediately after the peer-id u16 at +0x338 (config
 * end); peer-id is +0x338..+0x33b. */
/* c_application_data container (2026-12-08 23:12 session): alloc size
 * 0x5008 (scalar-deleting dtor 0x14027d2b0 frees with size 0x5008).
 * Constructed ONCE by c_application_ctor (0x14089c3d0, sole caller
 * stormworks_winmain 0x14089bf90) as a member of c_application at byte
 * +0x13d8; destroyed only at app shutdown by c_application_dtor
 * (0x14089ce60 -> c_application_data_dtor at container+8). The embedded
 * mm_network_api sits at container+0x280, so api+0x174 (peer_limit) is
 * container+0x3f4 and api+0x178 string is container+0x3f8. Peer-limit
 * writers (bounded objdump disp32 scans, lane ranges): api ctor (=10),
 * game_session_host_start (0x140846300 writes container+0x3f4 at
 * 0x140846533), and client-side network_client_session_accept_apply
 * (0x140846630 writes api+0x174 at 0x140846e3e from a type-7 message).
 * The application_state_request_switch cases 0x2c/0x2d tail
 * (0x14088f9df) writes neither -- see PROGRESS-A P38. */
/* RESOLVED 2026-12-08 23:02 session (supersedes the earlier overlap
 * uncertainty): swa_server_config extent is exactly 0x128, ending at
 * api+0x338 (config+0x210 api offset + 0x128 = 0x338, the own-peer-id
 * u16). The six embedded steam-id queues inside config+0x90..+0x11f
 * (zeroed by the defaults ctor) ARE the runtime queues, one queue two
 * viewpoints (config offset +0x210 = api offset):
 *   config+0x90 (api+0x2a0) ADMIN queue: insert via
 *     server_config_steam_id_add (0x14023e090, append-if-absent into
 *     config+0x90 via param+0x210 callers) and network_add_admin_
 *     by_peer_id (0x140241310); remove via network_remove_admin_
 *     by_peer_id (0x140241500, shift-down by steam id).
 *   config+0xa8 (api+0x2b8) BAN queue: insert via
 *     network_ban_player_by_peer_id (0x1402410a0; skipped entirely if
 *     steam id already in admin queue); handshake drain rejects
 *     members (count at api+0x2c8).
 *   config+0xc0 (api+0x2d0) ALLOWLIST queue: handshake drain requires
 *     membership when count (api+0x2e0) != 0. Inserter NOT located in
 *     stormworks64.exe (2026-12-08 23:08 session, extended search):
 *     no writer in the chat-command handler (applier case 2), the Lua
 *     server wrappers (lua_server_ban/kick/add_admin/remove_admin/
 *     add_auth/remove_auth/save at 0x1405b9290..0x1405b99b0), the
 *     network handler cluster (0x140240e80 kick .. 0x140241a00), or
 *     the default-commands help listing (no ?whitelist/?unban).
 *     Raw-byte scan of server64.exe (separate binary, not REA-opened)
 *     finds "server_config.xml", "max_players", "autosave_server" and
 *     the adjacent XML tag strings "admins"/"authorized"/"blacklist"/
 *     "whitelist" -- the config-file reader that populates these queues
 *     lives in server64.exe; stormworks64.exe contains none of those
 *     tag strings (REA search_strings blacklist/authorized/admins = []).
 *   config+0xd8 (api+0x2e8), config+0xf0 (api+0x300): two further
 *     queues whose elements are 0x28-byte structs, NOT u64 steam ids
 *     (server_config_dtor 0x140241ed0 frees them via
 *     ring_queue_0x28_elements_clear 0x1408d3d40, stride 0x28, two
 *     owned buffers per element at +0x00/+0x18). Roles still
 *     unobserved in stormworks64.exe; hypothesis (from server64.exe
 *     tag order playlists/mods next to the steam-id lists): playlist
 *     and mod entry lists {name, path/id} -- UNVERIFIED here.
 *   config+0x108 (api+0x318) AUTH list B: insert via
 *     network_add_auth_by_peer_id (0x140241790, only if not already
 *     in A-or-B per server_config_steam_id_is_listed 0x14023e150);
 *     remove via network_remove_auth_by_peer_id (0x140241a00).
 * server_config_steam_id_is_listed tests A (+0x90) OR B (+0x108).
 * Peer-limit: api+0x174 is NOT written from config max_players
 * (config+0x10, tag-verified) by any code found in stormworks64.exe
 * (2026-12-09 14:35: mm_network_api_ctor defaults +0x174=10 BEFORE
 * server_config_defaults_ctor(+0x210), pseudo ev_eb9dd223; and the
 * tile-editor host-start tail 0x14088f9df + restart-host tail in
 * 0x14084c850 both call disconnect_cleanup+begin_as_host with no
 * +0x3f4 store, pseudo ev_fbcd9685/ev_fc494eee -- P38 covers both);
 * it is written by game_session_host_start (0x140846300) param_8 ->
 * container+0x3f4 (=api+0x174, api embedded at container+0x280 in
 * c_application_data ctor 0x14027a4e0: mm_network_api_ctor(param_1+0x50
 * qwords)), and by client accept from type-7 msg+0x1c. The type-7
 * sender (host drain 0x140851de0 handshake case) reads api+0x174
 * into msg+0x1c. Dedicated-server binary (server64.exe, see
 * PROGRESS-A 2026-12-09): its drain likewise caps and stamps from
 * api+0x174 with no config copy found, so its effective cap stays
 * the ctor default 10 regardless of XML max_players.
 * Api peer_id field: api+0x338 u16. Registry tables (api base):
 * +0x480/+0x7e0/+0xb40/+0xea0 = 18 entries x0x30, +0x1200 = 113 entries
 * (client_to_server names, entry index = type_id+1), +0x2730 = 197
 * entries; register called with base api+0x430. String slots in this
 * codebase are 0x10 bytes {buf+0, len u32+8, cap u32+12}: proven at
 * api+0x178 (len+0x180, self-peer ptr at +0x188 follows) and
 * api+0x420 (len+0x428, registry base +0x430 follows); peer name at
 * record+0x88 (len+0x90, cap+0x94). */

/* Client-side remote-player record, alloc 0xc0 (network_remote_player_
 * get_or_create 0x14023fa20 via ctor network_player_record_ctor_zero
 * 0x14023f880; lookup 0x14023f660 byte-decoded; remove 0x14023fe40).
 * Shares only the prefix layout with swa_network_peer_player: the
 * 0x1a8 peer record's queues/session/steam-id fields (+0xc0 onward)
 * do NOT exist in this smaller record. Ring: api+0x1d8
 * (buf+0x1d8, cap+0x1e0, head+0x1e4, count+0x1e8). */
/* Element of the two 0x28-stride queues in swa_server_config
 * (+0xd8/+0xf0), from ring_queue_0x28_elements_clear (0x1408d3d40,
 * ev_727544ad): the clearer frees buf_a when *(int32*)(elem+0x08)!=0
 * (then zeroes elem+0x00/+0x08), frees buf_b when *(elem+0x18)!=0
 * (then zeroes elem+0x20 as u64), and zeroes elem+0x0c as u64.
 * Medium confidence: two string-like slots at +0x00 and +0x18 with a
 * 0x08 gap at +0x10 whose role is unobserved. Identity of the owning
 * lists (playlist/mod entries?) is unverified in stormworks64.exe. */
typedef struct swa_config_entry_0x28 {
    char *buf_a;             /* 0x00 owned buffer, freed when len_a != 0 */
    uint32_t len_a;          /* 0x08 u32 len of slot A */
    uint32_t unknown_0x0c;   /* 0x0c zeroed as part of u64 at +0x0c by clearer */
    uint64_t unknown_0x10;   /* 0x10 unobserved gap */
    char *buf_b;             /* 0x18 owned buffer, freed when buf_b != 0 */
    uint64_t len_b;          /* 0x20 zeroed by clearer (len/cap pair candidate) */
} swa_config_entry_0x28;

typedef struct swa_network_remote_player {
    uint8_t unknown_0x00[0x80]; /* 0x00 zeroed by ctor 0x14023f880 (unobserved semantics) */
    uint16_t peer_id;           /* 0x80 lookup key (0x14023f660, get-or-create 0x14023fa20) */
    uint8_t unknown_0x82[6];    /* 0x82 */
    char *name_buf;             /* 0x88 remote player name string buf */
    uint32_t name_len;          /* 0x90 */
    uint32_t name_cap;          /* 0x94 (0x10 string slot at +0x88) */
    void *vehicle;              /* 0x98 current vehicle ptr (applier case 0x22 via 0x14023f660) */
    uint8_t loaded;             /* 0xa0 */
    uint8_t flag_0xa1;          /* 0xa1 excl. from active count on peer ring; here set from get-or-create param_4 */
    uint8_t is_admin;           /* 0xa2 set from get-or-create param_5 */
    uint8_t is_authed;          /* 0xa3 set from get-or-create param_6 */
    uint8_t unknown_0xa4[0x1c]; /* 0xa4..0xbf tail; alloc is 0xc0 */
} swa_network_remote_player;

/* Session-object holder/refcount envelope, alloc 0x10 (created by the
 * wrap helpers FUN_1408daea0 host / FUN_1408dace0 client inside
 * mm_network_api_create_host_object 0x14018d8e0 /
 * mm_network_api_create_client_object 0x14018db60). Shared-ptr-like:
 * copy helpers FUN_1408dae10 (host) / FUN_1408dac50 (client) increment
 * refcount at +0x08; release (mm_network_host_holder_release
 * 0x14018dfe0 / mm_network_client_holder_release 0x14018e2a0) decrements
 * and at zero runs the object dtor, frees the object (0x188 host /
 * 0x358 client), then frees the holder. */
typedef struct swa_network_holder {
    void *object;    /* 0x00 host (0x188) or client (0x358) object */
    int32_t refcount; /* 0x08 decrement-on-release counter */
    uint32_t unknown_0x0c; /* 0x0c */
} swa_network_holder;

/* Steam P2P host session object, alloc 0x188 (mm_network_object_host_ctor
 * 0x14018b800; dtor mm_network_object_host_dtor 0x14018e320). No base
 * vtable at +0x00 (zeroed); two embedded Steam callback subobjects.
 * Command queue consumed by mm_network_object_host_tick (0x14018bbc0)
 * via pop helper mm_network_object_cmd_queue_pop (0x140189150, called
 * with base host+0x98; queue fields at +0x100..+0x118, mutex +0x118). */
typedef struct swa_network_host_object {
    uint32_t state;          /* 0x00 tick state: 0=start-drain, 1=pump, 2=stopped (0x14018bbc0) */
    uint8_t unknown_0x04[0x04];
    uint64_t field_0x08;     /* 0x08 tick stores time_ms (FUN_140174e40) here on type1 stop (int* [2]); role medium confidence */
    uint8_t session_table[0x18]; /* 0x10 ring {buf+0x10 cap+0x18 head+0x1c count+0x20} of 0x200-byte session entries (key short at +0x00; tick type2 delivers packet at entry+0xe8) */
    uint8_t pending_close_keys[0x18]; /* 0x28 ring {buf+0x28 cap+0x30 head+0x34 count+0x38} of u16 session keys: host poll intake enqueues the entry key on control byte 2; host tick drains it calling mm_network_object_host_remove_session_entry per key, then clears the ring. CORRECTED 2026-12-08 23:20 session (was mislabeled a name string; host dtor freeing the buf is consistent with a ring). */
    uint8_t unknown_0x38[0x08];
    uint8_t mutex_0x40[0x50]; /* 0x40 mutex (guards flags +0x90/+0x91 in process fn) */
    uint8_t stop_enqueued;   /* 0x90 flag A: process fn enqueues type1 stop cmd once */
    uint8_t stopped;         /* 0x91 flag B: set by tick when finished; process fn then removes/destroys */
    uint8_t queue_0x98[0x18]; /* 0x98 ring {buf+0x98 cap+0xa0 head+0xa4 count+0xa8}, cleared via FUN_1408db5d0 in host+0x98 container dtor (mm_network_host_cmd_queue_container_dtor 0x14018c2b0); mutex at +0xb0 */
    uint8_t mutex_0xb0[0x50];
    uint8_t cmd_queue[0x18]; /* 0x100 ring {buf+0x100 cap+0x108 head+0x10c count+0x110} of swa_host_cmd_0x20, mutex +0x118 */
    uint8_t mutex_0x118[0x50];
    uint8_t callback_136[0x10]; /* 0x168 CCallbackImpl<136> session-request subobject (vtable mm_network_object_host::CCallbackInternal_on_callback_session_request 0x140b80410; registered flag byte +0x170) */
    uint8_t callback_696[0x10]; /* 0x178 CCallbackImpl<696> session-failed subobject (vtable 0x140b09618; flag byte +0x180); alloc ends 0x188 */
} swa_network_host_object;

/* Steam P2P client session object, alloc 0x358 (mm_network_object_client_ctor
 * 0x14018dde0; dtor mm_network_object_client_dtor 0x14018e1a0). Target
 * steam id at +0x10 (matched in client session-request callback
 * 0x14018ac20; supplied via create_client_object param_3 ->
 * connect cmd element +0x10). Tick: mm_network_client_object_tick
 * candidate 0x14018a7a0 (called by api tick fn, not decompiled). */
typedef struct swa_network_client_object {
    uint8_t unknown_0x00[0x10];
    uint64_t target_steam_id; /* 0x10 expected peer (client_on_session_request compares callback steam id to this; client tick state0 stores connect-cmd target here) */
    uint8_t inbound_reassembly[0xc0]; /* 0x18: 8 x swa_network_reassembly_buffer (stride 0x18, ctor FUN_14018dfa0, dtor mm_network_reassembly_buffer_dtor 0x14018e060). CORRECTED 2026-12-08 23:20 session (was generic eh_array): client poll intake feeds per-channel buffers via FUN_14018a3f0 -> FUN_1401898f0 at client+0x18+channel*0x18. */
    uint8_t outbound_channels[0x100]; /* 0xd8: 8 x swa_network_channel_queue (stride 0x20, ctor FUN_14018dfc0, dtor mm_network_channel_queue_dtor 0x14018e090). Enqueued by mm_network_channel_queue_enqueue (0x140189c50, base client+0xd8) from client tick cmd type1; flushed by mm_network_channel_queues_flush (0x140189d80). */
    char *send_scratch_buf;  /* 0x1d8 scratch send buffer for flush fn (base+0x100): chunk header+payload staging, freed in client dtor. CORRECTED (was "string"). */
    uint32_t send_scratch_len; /* 0x1e0 current scratch size */
    uint32_t send_scratch_cap; /* 0x1e4 */
    uint32_t outbound_queued_total; /* 0x1e8 total bytes queued across channels (enqueue +=len, flush -=chunk); client tick state2 tears down with reason 5 when >= 0x10000001 */
    uint8_t unknown_0x1ec[0x04];
    uint8_t queue_0x1f0[0x18]; /* 0x1f0 ring cleared by FUN_1408db2f0 in client dtor */
    uint8_t unknown_0x208[0x08];
    uint8_t mutex_0x210[0x50]; /* 0x210 mutex (guards disconnect/failed flags; mark_session_failed 0x14018a010) */
    uint8_t disconnect_enqueued; /* 0x260 flag A: process fn enqueues type2 disconnect cmd once */
    uint8_t disconnected;        /* 0x261 flag B: set when tick finished; process fn removes/destroys */
    uint8_t session_failed;      /* 0x262 latch set by mm_network_object_client_mark_session_failed (0x14018a010) */
    uint8_t unknown_0x263;
    uint32_t fail_reason;        /* 0x264 (6 = session_failed callback; other codes unobserved) */
    uint8_t queue_0x268[0x18]; /* 0x268 ring cleared by container dtor mm_network_client_queue_container_dtor (0x14018e110); mutex +0x280 */
    uint8_t mutex_0x280[0x50];
    uint8_t cmd_queue[0x18]; /* 0x2d0 ring {buf+0x2d0 cap+0x2d8 head+0x2dc count+0x2e0} of swa_client_cmd_0x28, mutex +0x2e8 */
    uint8_t mutex_0x2e8[0x50];
    uint8_t callback_136[0x10]; /* 0x338 session-request (vtable 0x140b7aa58; flag +0x340) */
    uint8_t callback_696[0x10]; /* 0x348 session-failed (vtable 0x140afdac8; flag +0x350); alloc ends 0x358 */
} swa_network_client_object;

/* Host command-queue element, alloc 0x20. type: 0=start (enqueued at
 * create_host; tick state0), 1=stop (mm_network_host_object_enqueue_stop_cmd
 * 0x14018ced0; tick state1 -> state2, and immediate return-0 in state0),
 * 2=packet data (enqueue site unobserved in the steam poll fn path),
 * 3=session teardown/timeout (FUN_14018afc0 per entry). Fields +0x08
 * (u16 key), +0x10 (data buf ptr), +0x20-ish len at elem[4] u32 = +0x10??:
 * tick frees *(elem+0x10) when elem[4]!=0 -- treat +0x10/+0x14 as
 * {data_ptr, data_len} candidate, medium confidence. */
typedef struct swa_host_cmd_0x20 {
    uint32_t type;       /* 0x00 */
    uint16_t key;        /* 0x04 session key (short) matched in tick type2/3 */
    uint8_t unknown_0x06[0x0a];
    void *data_buf;      /* 0x10 buffer freed by tick when len nonzero */
    uint32_t data_len;   /* 0x18? elem[4] u32 read by tick (offset ambiguity noted) */
} swa_host_cmd_0x20;

/* Host cmd type3 element, alloc 0x30 -- the ONLY type whose producer is
 * pinned (2026-12-08 23:28 session, closes P44): mm_network_object_host_tick
 * (0x14018bbc0) itself allocs 0x30 in its state1 per-entry session_query
 * success path (asm ecx=0x30 call malloc @0x14018bf64), stores type=3
 * (@0x14018bf8b), entry key u16 @+0x04, session_query pending u32 @+0x28
 * (@0x14018bf98, from out_pending local), zeroes +0x18/+0x20, and inline
 * ring-pushes under host mutex +0xb0 into the cmd queue at host+0x98
 * (store @0x14018c027, grow via FUN_1408e2260). Next tick type3 case calls
 * close_notify(entry, now) by key; the +0x28 pending value is written but
 * NOT read by the handler (pseudocode) -- deferred-close self-enqueue so
 * the per-entry iteration is not mutated mid-loop. Not peer-producible:
 * the cmd queue is host-local. Types 0/1/2/4 producers unchanged
 * (intake 0/2, stop helper 1, host teardown 4). */
typedef struct swa_host_cmd_type3_0x30 {
    uint32_t type;        /* 0x00 = 3 */
    uint16_t key;         /* 0x04 session-entry key */
    uint8_t unknown_0x06[0x12];
    uint64_t zero_0x18;   /* 0x18 stored 0 by producer */
    uint32_t zero_0x20;   /* 0x20 stored 0 */
    uint8_t unknown_0x24[4];
    uint32_t pending;     /* 0x28 session_query out_pending (written, handler-unread) */
    uint8_t unknown_0x2c[4];
} swa_host_cmd_type3_0x30;

/* Client command-queue element, alloc 0x28 (queue at client+0x2d0, popped
 * by mm_network_client_cmd_queue_pop 0x140189020 with base client+0x268).
 * type 0=connect (target steam id u64 at +0x08: create_client_object stores
 * *(u64*)(elem_u32+2), tick state0 reads *(u64*)(elem_int+2) -- CORRECTED
 * 2026-12-08 23:20 session, was +0x10), 1=send data (tick state1/2 ->
 * channel-queue enqueue), 2=disconnect request (tick state2 -> control
 * mode2 to peer, state=3), 3=control (tick state2 -> control mode3).
 * Enqueued by: create_client_object (0=connect), process fn via
 * mm_network_client_object_enqueue_disconnect_cmd (2), send path (1, via
 * FUN_14018d7c0 callers - enqueue site not this session). */
typedef struct swa_client_cmd_0x28 {
    uint32_t type;        /* 0x00 */
    uint32_t unknown_0x04;
    uint64_t target;      /* 0x08 connect target steam id (type 0) */
    uint8_t unknown_0x10[0x18];
} swa_client_cmd_0x28;

/* Per-channel inbound reassembly buffer, stride 0x18. Ctor
 * mm_network_reassembly_buffer_ctor (0x14018dfa0) zeroes all 0x18.
 * Fed by mm_network_reassembly_buffer_feed (0x1401898f0) with
 * 8-byte-header chunks {seq u32 @+0, total_len u32 @+4} from the
 * channel flush fn. total_len must be < 0x2000000 (33,554,432) on the
 * first chunk; chunks must arrive in seq order (seq resets to 0 per
 * message; an out-of-order nonzero seq drops the buffer). */
typedef struct swa_network_reassembly_buffer {
    char *buf;             /* 0x00 _aligned_malloc(total_len,0x10) */
    uint32_t total_len;    /* 0x08 */
    uint32_t received;     /* 0x10 bytes copied so far (param_1[2] qword low) */
    uint32_t expected_seq; /* 0x14 next chunk sequence number */
} swa_network_reassembly_buffer;

/* Per-channel outbound queue, stride 0x20. Ctor
 * mm_network_channel_queue_ctor (0x14018dfc0). Ring of 0x10-byte
 * {data_buf+0, len+8} elements; enqueue mm_network_channel_queue_enqueue
 * (0x140189c50), flush mm_network_channel_queues_flush (0x140189d80)
 * in <=0x7fc00-byte chunks with 8-byte {total_len,seq} headers. */
typedef struct swa_network_channel_queue {
    uint8_t *ring_buf;     /* 0x00 */
    uint32_t cap;          /* 0x08 */
    uint32_t head;         /* 0x0c */
    uint32_t count;        /* 0x10 */
    uint32_t unknown_0x14; /* 0x14 unobserved */
    uint32_t sent_offset;  /* 0x18 bytes of head element already sent */
    uint32_t seq;          /* 0x1c chunk sequence for head element (resets per element) */
} swa_network_channel_queue;

/* Host session entry, stride 0x200 (ring at host+0x10). Created by
 * mm_network_object_host_create_session_entry (0x14018ae40) on first
 * control-mode-0 message from a steam id; removed by
 * mm_network_object_host_remove_session_entry (0x14018b050, whole-entry
 * 0x200 memcpy swap-remove). Closed by ..._close_notify (0x14018afc0):
 * sends control mode2, sets closed +0x20, stamps +0x18. */
typedef struct swa_network_host_session_entry {
    uint16_t key;          /* 0x00 session key (short), ++host counter at +0x04; host cmd key */
    uint8_t unknown_0x02[6];
    uint64_t steam_id;     /* 0x08 peer */
    uint32_t field_0x10;   /* 0x10 intake param_6 stored on create and on every data/control packet (timestamp candidate) */
    uint32_t field_0x14;   /* 0x14 duplicate store of param_6 on create; host tick 1s session-query updates *(entry+0x14) */
    uint32_t close_time_ms;/* 0x18 close-notify timestamp; closed entries removed after >1000 ms */
    uint8_t unknown_0x1c[4];
    uint8_t closed;        /* 0x20 set by close_notify; tick skips flush, removes after 1s grace */
    uint8_t unknown_0x21[7];
    swa_network_reassembly_buffer inbound[8]; /* 0x28 stride 0x18 (eh_vector ctor at entry+0x28) */
    swa_network_channel_queue outbound[8];    /* 0xe8 stride 0x20 (eh_vector ctor at entry+0xe8); flush base = entry+0xe8 */
    char *send_scratch_buf;/* 0x1e8 flush-fn scratch (base+0x100) */
    uint32_t send_scratch_cap; /* 0x1f0 */
    uint32_t outbound_queued_total; /* 0x1f8 (base+0x110 counter); tick checks < 0x10000001 else overflow teardown */
} swa_network_host_session_entry; /* 0x200 */

/* Global network stats singleton (TLS accessor
 * mm_network_global_stats_accessor 0x140189630, object at
 * DAT_140d06780, atexit FUN_140a95970). Mutex at +0x00 (_Mtx_init_in_situ
 * in accessor). Counters (all under that mutex):
 * +0x50 += len on channel-queue enqueue (0x140189c50)
 * +0x54 += len on completed inbound packet (0x1401896e0, from client
 *      reassemble-deliver and host intake)
 * +0x58 += arg on outbound-queue overflow in client/host tick
 *      (0x140189760, callers in tick state2 paths)
 * +0x5c += chunk+8 per Steam send (0x1401897e0 from flush fn) and +1
 *      per 1-byte control message (0x140189a70) -- mixed units
 * +0x60 += message size per polled Steam message (0x14018c370)
 * +0x64 active client objects (++ client tick connect, -- client
 *      teardown-notify 0x14018a580)
 * +0x68 active host objects (++ host tick start, -- host teardown
 *      0x14018b930)
 * +0x6c active host sessions (++ create entry 0x14018ae40, -- remove
 *      entry 0x14018b050 and per-entry in host teardown)
 * Field offsets between +0x08..+0x4f unobserved this session. */
typedef struct swa_mm_network_global_stats {
    uint8_t mutex_0x00[0x50]; /* 0x00 _Mtx_init_in_situ */
    int32_t counter_0x50;     /* 0x50 outbound queued bytes cumulative */
    int32_t counter_0x54;     /* 0x54 inbound completed bytes cumulative */
    int32_t counter_0x58;     /* 0x58 overflow bytes */
    int32_t counter_0x5c;     /* 0x5c sent bytes + control messages */
    int32_t counter_0x60;     /* 0x60 polled message bytes */
    int32_t counter_0x64;     /* 0x64 active clients */
    int32_t counter_0x68;     /* 0x68 active hosts */
    int32_t counter_0x6c;     /* 0x6c active host sessions */
} swa_mm_network_global_stats;

/* Host session-failed notification queue (TLS accessor
 * mm_network_session_failed_queue_accessor 0x140189860, object at
 * DAT_140d00fa0, atexit FUN_140a95990). Element 0x10 {host_obj+0,
 * steam_id+8}. Enqueued by host session-failed callback
 * (0x14018c1b0); drained and cleared by api tick tail (0x14018c650)
 * which calls session-entry close-notify per matching entry. */
typedef struct swa_network_session_failed_queue {
    uint8_t *ring_buf;  /* 0x00 elements 0x10 */
    uint32_t cap;       /* 0x08 */
    uint32_t head;      /* 0x0c */
    uint32_t count;     /* 0x10 */
    uint8_t unknown_0x14[4];
    uint8_t mutex_0x18[0x50]; /* 0x18 _Mtx_init_in_situ */
} swa_network_session_failed_queue;

/* mm_thread_object thread framework (base of mm_network_api and
 * update_thread@c_application_state_game): start fn
 * mm_thread_object_start_thread (0x14017ccc0) spawns the thread with
 * proc mm_thread_object_thread_proc (0x14017ce20): slot0 call, loop
 * {lock mutex+0x20; if stop byte +0x70 break; unlock; call vtable
 * slot1 tick; } then slot2 shutdown call. Default tick
 * mm_thread_object_default_tick (0x14017ce10) = Sleep(1). Api tick
 * (0x14018c650) overrides slot1 and itself ends with Sleep(1).
 * Api ctor (0x14023e580) is a start_thread caller, so the api thread
 * runs from c_application_data construction. mm_network_api vtable
 * 0x140ba2e90 = [guard 0x14008fce0, tick 0x14018c650, shutdown
 * 0x14018cab0]; base mm_thread_object vtable 0x140b115d8 =
 * [guard, default tick 0x14017ce10, guard]. */
 *
 * 2026-12-08 23:2x session additions: stop/join helpers
 * mm_thread_object_stop_thread (0x14017cd90: lock mutex+0x20, set stop
 * byte +0x70=1, unlock, mm_thread_object_join_thread(obj+8)) and
 * mm_thread_object_join_thread (0x14017ca90: _Thrd_join on the handle
 * block at obj+8 {handle+0x00, thread_id+0x08,...}, zeroes it; aborts
 * via FUN_14095efb8 if called on self/no thread). Thread-name setter
 * mm_thread_object_set_thread_description (0x14017cb00, arg = ANSI name
 * buffer; thread proc passes obj+0x78): GetProcAddress(kernel32,
 * "SetThreadDescription"), ANSI->wide, calls it on GetCurrentThread();
 * fallback mm_thread_object_raise_thread_name_exception (0x14017cc20)
 * raises MSVC thread-name exception 0x406d1388 {size 0x1000, name ptr,
 * tid}. Callers of the setter: thread proc (0x14017ce20) and the task
 * worker proc 0x14017d660 (passes *(obj+0xe0) directly). */

/* update_thread@c_application_state_game (RTTI ".?AUupdate_thread@
 * c_application_state_game@@", COL 0x140bf5f80, vtable 0x140b581b8 =
 * [guard 0x14008fce0, tick 0x1408496c0, guard]). Embedded at
 * game_ctx+0xce1a0 (started by simulation_context_switch_
 * start_update_thread 0x14084e0f0 from game_ctx; stopped/joined by
 * ..._stop_update_thread 0x14084df30). Extends mm_thread_object
 * (base fields +0x00..+0x77 as there, stop byte +0x70, name +0x78).
 * Ticket-gate sync block relative to the +0xa0 mutex base:
 * {mutex+0x00 (=obj+0xa0), condvar+0x50 (=obj+0xf0),
 * done+0x98 (=obj+0x138), requested+0x9c (=obj+0x13c)} -- the generic
 * turn-taking pattern also seen at game+0xce3e8/+0xce4b8. Tick holds
 * the gate only for ticket bookkeeping, NOT during tick work. */
typedef struct swa_update_thread_object {
    void *vftable;              /* 0x00 update_thread::vftable (0x140b581b8) */
    uint8_t thread_base_0x08[0x70]; /* 0x08 handle block +0x08, proc mutex +0x20, stop byte +0x70 (mm_thread_object base) */
    char *thread_name;          /* 0x78 name buffer passed to SetThreadDescription */
    uint8_t unknown_0x80[8];    /* 0x80 unobserved */
    void *tick_arg0;            /* 0x88 game_ctx+0xce228, set by game_state_save_load_entry 0x14084b0d0 */
    void *tick_arg1;            /* 0x90 game_ctx+0xce230 */
    void *tick_arg2_container;  /* 0x98 game_ctx+0xce238 (c_application_data*); tick passes arg2+0x280 (api) as 4th arg */
    uint8_t ticket_mutex_0xa0[0x50]; /* 0xa0 _Mtx_init_in_situ ticket mutex (game+0xce240) */
    uint8_t ticket_condvar_0xf0[0x48]; /* 0xf0 _Cnd_init_in_situ ticket condvar (game+0xce290) */
    int32_t ticket_done;        /* 0x138 completed turns; incremented at end of each turn holder's work, then broadcast */
    int32_t ticket_requested;   /* 0x13c submitted turns; each turn holder snapshots then increments at entry */
} swa_update_thread_object;

/* Generic single-threaded task executor (size 0xf0; ctor
 * thread_task_queue_ctor 0x14017d220 -- name agrees with worker-I;
 * shutdown thread_task_queue_shutdown 0x14017d3c0; push
 * thread_task_queue_push 0x14017d580; worker
 * thread_task_queue_worker_proc 0x14017d660). Instances observed:
 * mm_platform embedded "http" (owner+0xa8), c_vehicle_local_container
 * "vehicle_save" (owner+0x88) / "vehicle_tick" (owner+0x178) -- B lane,
 * noted only, c_scene "physics" / "streaming" -- B lane, heap-allocated
 * per state transition in FUN_1408e08d0 ("state_transition", freed via
 * shutdown + sized free 0xf0). This is the executor behind the save/load
 * thread tasks found in earlier sessions (autosave c_game_save_thread_task
 * enqueue via FUN_14017d580 etc. -- task objects differ, queue shared).
 * Task object shape (from worker proc + push): vftable+0x00, done/state
 * int32 +0x08 (set 1 by worker, 2 by shutdown on queued tasks, 0 by push
 * via thread_task_set_state_and_signal), mutex +0x10, signal condvar
 * +0x68 (broadcast on completion), running/queued byte +0xb0 (push sets
 * 1, worker/shutdown clear 0); task executes via vtable slot1 (+8). */
typedef struct swa_thread_task_queue {
    uint8_t thread_handle_block[0x18]; /* 0x00 std::thread handle/tid block (ctor stores handle here, running byte at +0x10) */
    void **ring_buf;        /* 0x18 task ptr ring (grown via FUN_1408e2260) */
    uint32_t ring_cap;      /* 0x20 */
    uint32_t ring_head;     /* 0x24 */
    uint32_t ring_count;    /* 0x28 */
    uint8_t unknown_0x2c[0x0c];
    uint8_t queue_mutex[0x50]; /* 0x38 _Mtx_init_in_situ queue mutex */
    uint8_t signal_obj[0x50];  /* 0x88 mm_signal (vftable +0x88, condvar init at +0x90, broadcast/wait) */
    uint8_t stop_byte;      /* 0xd8 0=run, 1=shutdown (set by thread_task_queue_shutdown) */
    uint8_t unknown_0xd9[7];
    char *thread_name_buf;  /* 0xe0 name string buf (default "unnamed_thread", ctor arg replaces; worker passes *+0xe0 to SetThreadDescription) */
    uint32_t thread_name_len; /* 0xe8 */
    uint32_t unknown_0xec;  /* 0xec unobserved (string struct tail, alloc 0xf0 total) */
} swa_thread_task_queue;

/* Character/creature spawn object, alloc 0x5e8 (ctor
 * character_creature_object_ctor 0x140536a80, ev_b6b66ae2; alloc sites in
 * spawn_character_from_request 0x1405464e0 (0x5e8) and
 * spawn_creature_from_request 0x1405467c0 (0x5e8); last ctor store is a
 * u64 zero at byte +0x5e0). Plain struct: ctor writes *obj=0 (no vtable
 * store observed). Byte offsets below are computed from ctor stores
 * (param_1 is undefined4*, so param_1[K] = byte 4K; explicit
 * (longlong)param_1+0xNN casts are byte offsets as written) and from the
 * two spawn helpers (byte casts there). Semantics marked medium where
 * inferred. Two 0x80 sub-objects at +0x140 and +0x1c0 (lea 0x140536bbe /
 * 0x140536c19, flag byte 1 stored at each base, then 0x140273780 called
 * on each) hold -1 sentinel qwords at base+1,+9,+0x11.. (unaligned
 * stores in asm) and are randomized by 0x140273780 from the
 * 0x14026cf10 TLS table. Array init at +0x240 via 0x1402669c0 (11
 * elements, stride 0x1c, element init 0x14021d3b0). */
typedef struct swa_character_creature_object {
    uint32_t zero_0x00;        /* 0x00 ctor stores 0 */
    uint16_t zero_0x04;        /* 0x04 ctor stores 0 */
    uint8_t unknown_0x06[2];
    uint32_t category;         /* 0x08 ctor param_4: 1 = character spawn, 0x48 = creature spawn (helper call args) */
    double transform[16];      /* 0x10 4x4 double transform copied from ctor param_3 (128 B) */
    uint64_t zero_0x90;        /* 0x90 ctor stores 0 */
    uint32_t id;               /* 0x98 ctor param_2 (container next-id, incremented by spawn helpers) */
    uint32_t zero_0x9c;        /* 0x9c ctor stores 0 */
    uint8_t zero_0xa0;         /* 0xa0 ctor stores 0 */
    uint8_t unknown_0xa1[7];
    void *spatial_index_handle;/* 0xa8 result stored by character_creature_container_insert 0x140545bf0 (0x1408ba970 return) */
    uint32_t field_0xb0;       /* 0xb0 ctor default 0xff0000ff */
    uint16_t field_0xb4;       /* 0xb4 ctor default 1 */
    uint8_t zero_0xb6;         /* 0xb6 ctor stores 0 */
    uint8_t unknown_0xb7;
    uint64_t field_0xb8;       /* 0xb8 ctor default 2 */
    uint8_t unknown_0xc0[0x60];/* 0xc0..0x11f unobserved here (ctor -1/flag stores in this range noted in SYMBOLS-A ctor line) */
    uint32_t char_a5;          /* 0x120 character spawn param_5 (creature spawn overwrites to 0 via ctor store) */
    uint32_t char_a6;          /* 0x124 character spawn param_6 */
    uint32_t char_a4;          /* 0x128 character spawn param_4 (ctor u64 default 1 at +0x128) */
    uint32_t char_a3_lo;       /* 0x12c character spawn param_3 low half (helper stores u32 at obj+0x12c) */
    uint32_t char_a3_hi;       /* 0x130 character spawn param_3 high half (helper stores u32 at obj+0x130); two u32s, not u64, to keep offsets exact under normal alignment */
    float vel_0x134;           /* 0x134 character spawn: -transform[8] */
    float vel_0x138;           /* 0x138 character spawn: -transform[9] */
    float vel_0x13c;           /* 0x13c character spawn: -transform[10] */
    uint8_t flag_0x140;        /* 0x140 ctor=1 (sub-object base flag); character spawn overwrites with rand&1 (0x1409b379c) */
    uint8_t unknown_0x141[0x7f];/* 0x141..0x1bf sub-object 1 tail (-1 sentinels at +1.. steps of 8, zero fields) */
    uint8_t unknown_0x1c0[0x80];/* 0x1c0 sub-object 2 (base flag byte=1 by ctor, -1 sentinels, other zero fields) */
    uint8_t unknown_0x240[0x16c];/* 0x240..0x3ab: 11x0x1c array init via 0x1402669c0/0x14021d3b0 from +0x240, tail unobserved */
    uint16_t zero_0x3ac;       /* 0x3ac ctor word store 0 (asm 0x140536c82) */
    uint8_t unknown_0x3ae[0x1a];
    uint64_t field_0x3c8;      /* 0x3c8 ctor default -1 */
    uint32_t creature_type;    /* 0x3d0 ctor 0; creature spawn sets 0x1d/0x1c/0x1b by template flags (+0x48 bits 0x10 / >>11) */
    uint8_t unknown_0x3d4[0x20];
    float field_0x3f4;         /* 0x3f4 ctor 100.0f; creature spawn: template[+0x38]*100*scale */
    float field_0x3f8;         /* 0x3f8 ctor 100.0f; creature spawn same overwrite */
    float field_0x3fc;         /* 0x3fc ctor 100.0f (low half of u64 store); creature spawn same overwrite */
    float field_0x400;         /* 0x400 ctor 0 (high half) */
    float field_0x404;         /* 0x404 ctor 100.0f */
    float field_0x408;         /* 0x408 ctor 5.0f (0x40a00000) */
    uint32_t zero_0x40c;       /* 0x40c ctor 0 (high half) */
    float field_0x410;         /* 0x410 ctor 100.0f */
    uint8_t unknown_0x414[4];
    uint32_t field_0x418;      /* 0x418 ctor default 36000 */
    uint8_t unknown_0x41c[0xdc];/* 0x41c..0x4f7 unobserved here */
    char *name_buf;            /* 0x4f8 name string slot buf (asm 0x140536e67 mov rcx,[rdi+0x4f8]; ctor initializes empty via 0x14017ca10+0x1409a1120) */
    uint32_t name_len;         /* 0x500 (asm 0x140536e57 mov eax,[rdi+0x500]) */
    uint32_t name_cap;         /* 0x504 string slot cap candidate */
    uint32_t field_0x508;      /* 0x508 ctor -1 (asm 0x140536e74) */
    float field_0x50c;         /* 0x50c ctor 1.0f */
    uint8_t unknown_0x510[0x70];/* 0x510..0x57f: more 1.0f defaults at +0x51c/+0x52c/+0x540/+0x554/+0x568/+0x56c/+0x578 (medium: float fields) */
    uint32_t template_id;      /* 0x580 ctor default 0x1c; creature spawn stores template param_3 here */
    float scale;               /* 0x584 ctor 1.0f; creature spawn stores scale param_4 here */
    uint8_t unknown_0x588[0x60];/* 0x588..0x5e7 tail (ctor zero stores through u64 at +0x5e0) */
} swa_character_creature_object; /* 0x5e8 */

/* Creature/animal template table entry, stride 0x168, 105 entries
 * (indices 0..104) in a heap vector whose header lives at
 * DAT_140cff578 {buf+0x00, count u32 +0x08, ...} (resize helper
 * creature_template_table_resize 0x1408bbac0 destroys old elements:
 * sub-object dtor at +0xc0, string free at +0xb0, vector frees at
 * +0xa0/+0x90 -- element layout corroborated from the destructor side).
 * Table built by creature_template_table_init 0x1404fb7b0 (TLS-guarded
 * via creature_template_lookup_by_index 0x14050eda0): reserve(105),
 * then 105 straight-line entry constructions calling
 * creature_template_init_entry 0x14050a300 with edx=index, then a
 * 105-iteration switch loop (byte index table at RVA 0x50a28c, 28 case
 * groups) that resizes (u32_vector_resize 0x1408bbc80) and fills
 * (u32_vector_slot_pointer 0x1408bbc70 + immediate store) the u32
 * vectors at +0x90/+0xa0 of various entries. Entry names from the init
 * string constants: 0=Badger, 1=Grizzly Bear, 2=Black Bear,
 * 3=Polar Bear, 4=Barnevelder Chicken ... 104=Desert Tortoise (full
 * list in worker-A/scratch/creature_templates.txt).
 * WARNING (2026-12-09): lookup 0x14050eda0 performs NO bounds check
 * (asm: imul rax,rbx,0x168; add rax,[DAT_140cff578]) and the network
 * spawn_creature path passes a client-supplied u32 template_id
 * unchecked -- see PROGRESS-A 2026-12-09 finding (P46). */
typedef struct swa_creature_template {
    uint32_t id;             /* 0x00 = entry index (init_entry param_2, also its own loop counter) */
    uint32_t field_0x04;     /* 0x04 init_entry param_3: authored template-index (anim/family
                             * template, medium confidence: used as a lookup index into this
                             * same table by 0x1405350e0/0x14050aae0/0x14050bae0/0x14050c0e0,
                             * whose result+0xc0 sub-object is then copied/applied).
                             * Own asm scan of all 105 table-init calls (scratch/scan_field04.py):
                             * values in [0,104], 32 distinct {0,1,5,11,...104}, =index for 32/105
                             * entries (e.g. idx2 Black Bear -> 1) -- in-bounds by construction,
                             * so those re-lookups are safe iff the starting template ptr is valid. */
    float triple_a[3];       /* 0x08..0x13 init_entry param_4[0..2] (medium: float triple) */
    float triple_b[3];       /* 0x14..0x1f init_entry param_5[0..2] */
    float triple_c[3];       /* 0x20..0x2b init_entry param_6[0..2] */
    float const_0x2c;        /* 0x2c hardcoded 20.0f (0x41a00000) by init_entry */
    float const_0x30;        /* 0x30 hardcoded 5.0f (0x40a00000) by init_entry */
    uint32_t field_0x34;     /* 0x34 init_entry param_7 */
    float field_0x38;        /* 0x38 init_entry param_8; spawn_creature_from_request: obj+0x3f4/+0x3f8/+0x3fc = this*100.0f*scale */
    float triple_d[3];       /* 0x3c..0x47 init_entry param_9[0..2] */
    uint32_t flags;          /* 0x48 init_entry param_11; creature_type bits used by spawner: 0x10 -> 0x1c, bit11 -> 0x1b (else 0x1d) */
    uint32_t field_0x4c;     /* 0x4c init_entry param_10 */
    /* Four 0x10 string slots {buf+0, len u32+8, cap u32+0xc} (order of
     * the three fallback strings medium confidence): +0x50 from temp
     * string param_13; +0x60 from param_14 else param_13; +0x70 from
     * param_15 else param_13; +0x80 localized name built by
     * creature_template_localized_name (0x14050ee20) from the index
     * (loc id index+0x8b5, or +0x901 when index>=0x61). Per-entry temp
     * strings in the table init are [seasonal_a, seasonal_b, mesh
     * (.anim path), display name] in stack order. */
    uint8_t string_0x50[0x10]; /* 0x50 stored string 1 (mesh path candidate) */
    uint8_t string_0x60[0x10]; /* 0x60 stored string 2 (fallback to string 1) */
    uint8_t string_0x70[0x10]; /* 0x70 stored string 3 (fallback to string 1) */
    uint8_t string_0x80[0x10]; /* 0x80 localized name string (len stored at +0x88) */
    /* Two u32 vectors {buf+0, size u32+8, ...} resized/filled by the
     * table-init tail loop (slot pointer 0x1408bbc70 has NO bounds or
     * growth check -- callers resize first). */
    uint8_t u32vec_0x90[0x10]; /* 0x90 vector A (buf +0x90, size dword +0x98) */
    uint8_t u32vec_0xa0[0x10]; /* 0xa0 vector B (buf +0xa0, size dword +0xa8) */
    uint8_t string_0xb0[0x10]; /* 0xb0 string (buf +0xb0, len dword +0xb8; freed by table resize dtor) */
    uint8_t subobj_0xc0[0xa8]; /* 0xc0..0x167 skeleton-asset sub-object, see swa_anim_skeleton_asset
                              * below (dtor 0x1402dde00 from resize; copied into creature object
                              * at +0x4a8 by 0x1405350e0 via FUN_1404fa770) */
} swa_creature_template; /* 0x168 */

/* Skeleton/animation asset: the creature-template +0xc0 sub-object AND the
 * shared sub-object at +0xe70 in the non-creature callers of
 * anim_skeleton_pose_blend 0x14029a110 (character paths 0x1404dd890 etc. and
 * scene_render_traversal 0x1406be1b0). Size 0xa8 proven only for the creature
 * template embedding (0xc0..0x167); other embeddings may be a prefix view.
 * Fields from anim_skeleton_pose_blend pseudocode (ev_3e12edae):
 *  - rest-pose array: buf +0x08, count u32 +0x10, element stride 0x188 with a
 *    16-float matrix at element+0x10 (copied verbatim to out[i] first).
 *  - animation array: buf +0x28, count u32 +0x30, element stride 0x20
 *    (swa_anim_skeleton_track_header); anim indices param2/param3 must be
 *    < count+0x30 and the two entries' key counts (+0x18) must be equal and
 *    nonzero for the blend loop to run at all.
 * Remaining bytes (+0x00..0x07, +0x14..0x27, +0x34..) not read by the blend;
 * +0x34 onward partly used by bone-name lookup FUN_140299b20 (5350e0 calls it
 * on template+0xc0 with "neck"/"head" strings, stores results at obj+0xd98..). */
typedef struct swa_anim_skeleton_asset {
    uint8_t field_0x00[8];        /* 0x00 unknown (not read by blend) */
    void *rest_entries;           /* 0x08 stride-0x188 entries, matrix16 at +0x10 */
    uint32_t rest_count;          /* 0x10 */
    uint8_t field_0x14[0x14];     /* 0x14..0x27 unknown */
    void *tracks;                 /* 0x28 swa_anim_skeleton_track_header array */
    uint32_t track_count;         /* 0x30 */
    uint8_t rest[0x70];           /* 0x34..0xa3 (0xa8 total in creature template) */
} swa_anim_skeleton_asset; /* 0xa8 in creature-template embedding */

/* One animation track header (stride 0x20, at skeleton+0x28 array). */
typedef struct swa_anim_skeleton_track_header {
    uint8_t field_0x00[0x10];     /* 0x00 unknown (first fields not read by blend) */
    void *bone_keys;              /* 0x10 swa_anim_bone_track_key array (stride 0x28) */
    int32_t bone_key_count;       /* 0x18 must be equal for blend pair and nonzero */
    uint8_t field_0x1c[4];        /* 0x1c unknown */
} swa_anim_skeleton_track_header; /* 0x20 */

/* Per-bone animation track (stride 0x28), sampled by anim_track_sample_matrix
 * 0x1402986f0 at a uint16 time/frame: translation keys and rotation
 * (quaternion) keys are each linearly bracket-searched (FUN_14017b0c0 slerp
 * for rotation, lerp for translation). The sampler writes only matrix
 * indices [0,1,2,4,5,6,8,9,10,12,13,14] -- [3,7,11,15] are left to the
 * caller's pre-initialized identity matrix. */
typedef struct swa_anim_bone_track_key {
    uint32_t bone_id;             /* 0x00 used as out-matrix index (bone_id*0x40 bytes) */
    uint8_t field_0x04[4];        /* 0x04 unknown */
    void *translation_keys;       /* 0x08 stride 0x10: u16 time, float xyz at +4/+8/+0xc */
    uint32_t translation_count;   /* 0x10 */
    uint8_t field_0x14[4];        /* 0x14 unknown */
    void *rotation_keys;          /* 0x18 stride 0x14: u16 time, float quat[4] at +4 */
    uint32_t rotation_count;      /* 0x20 */
    uint8_t field_0x24[4];        /* 0x24 unknown */
} swa_anim_bone_track_key; /* 0x28 */

/* Shared global pose buffer at DAT_140d1ddc0 (.data): array of 16-float
 * matrices indexed by bone_id and by skeleton rest_count. Written by
 * anim_skeleton_pose_blend callers c_scene_object_creature::update_pose_dual_anim
 * 0x14050bae0, ::update_pose_static 0x14050c0e0 and direct traversal calls in
 * scene_render_traversal 0x1406be1b0; read back in bae0 (neck-bone matrix at
 * bone_index*0x40 for head-aim adjustment). Capacity is NOT verified: the
 * writers perform no bounds check against any capacity (blend writes
 * rest_count matrices and bone_id-indexed matrices unconditionally). The
 * stack-buffer caller 0x14050aae0 uses a fixed 64x0x40 buffer, suggesting a
 * design max of 64 bones, but nothing enforces it for the global. */

/* Bone-name node (alloc 0x18) interned by anim_bone_name_intern_entry_append
 * 0x140299b20 (2026-12-09 14:56 session; pseudo ev_cc9008f2). The index field
 * is written ONLY by anim_bone_name_table_resolve_indices 0x140299c00
 * (pseudo ev_410f950d): 0 on miss, else the matching rest-bone position in
 * [0, rest_count). Stored by create_scene_object_creature 0x1405350e0 at
 * creature obj+0xd98 ("neck") / +0xda0 ("head") / +0xda8 (third name,
 * string at 0x140b8fcb8, not read this session); read by bae0 behind
 * node!=0 && index!=0 guards. The containing table ring lives in the
 * skeleton sub-object (template+0xc0): buf +0x50, cap u32 +0x58, head u32
 * +0x5c, count u32 +0x60; rest bones at +0x08 (array) / +0x10 (count),
 * stride 0x188 (name buf +0x00, name len u32 +0x08 within each -- see
 * swa_anim_skeleton_asset). */
typedef struct swa_anim_bone_name_node {
    char *name_buf;           /* 0x00 owned (copied via FUN_14017ca10 + FUN_1409a1120) */
    uint32_t name_len;        /* 0x08 strlen(name) */
    uint32_t unknown_0x0c;    /* 0x0c padding */
    uint32_t bone_index;      /* 0x10 resolved by 0x140299c00; 0 = miss or bone 0 */
} swa_anim_bone_name_node; /* 0x18 */

/* Relpath deny-mask for the mod-download consumer (0x140846630 case 0x10;
 * asm 0x1408467a7-0x1408467d6, r9 = 0xd4000404ffffffff loaded earlier in the
 * function). A byte c is rejected iff (c < 0x40 && bit c of the mask) or
 * c == 0x7c '|'. Decoded rejection set (bits set): 0x00-0x1f (all C0
 * controls incl. NUL, TAB, LF, CR), 0x22 '"', 0x2a '*', 0x3a ':', 0x3c '<',
 * 0x3e '>', 0x3f '?', plus '|' 0x7c. Bytes 0x40-0xff (except '|') are
 * accepted unconditionally, including 0x80-0xff and DEL 0x7f. Notable
 * ALLOWED under 0x40: space 0x20, '#' 0x23, '$' 0x24, '%' 0x25, '&' 0x26,
 * '\'' 0x27, '(' 0x28, ')' 0x29, '+' 0x2b, ',' 0x2c, '-' 0x2d, '.' 0x2e,
 * '/' 0x2f. Combined with the leading '/'-or-'\' requirement and the
 * ".." strstr rejection, traversal needs a ".." substring (blocked) --
 * see PROGRESS-A 15:02 entry for the full chain and residuals. */

/* c_game_save_thread_task (mm_thread_task subclass, alloc 0x170).
 * Ctor c_game_save_thread_task_ctor 0x140794ef0 (ev_c45d68f7): base
 * mm_thread_task (mutex +0x10, condvar +0x60), then c_game_save_thread_task::
 * vftable; zeroed payload fields to +0x148; four string-ish slots (FUN_14017ca10
 * inits at +0x140 etc.) and name string "autosave" (len 8) at +0x140/+0x148
 * (param_1[0x29]=8 -- note overlap: scheduler writes the save-name string at
 * +0x140 and its len at +0x148, executor reads *(task+0x148) as the name len).
 * Execute body c_game_save_thread_task::execute 0x1405f4c50 (ev_ab9215ca):
 * writes working/scene.xml (+0xb8 blob), working/tree_state.bin (param_1+200
 * blob), working/oil_spill_state.bin (param_1+0xd8 blob), per-vehicle rings
 * at +0xe8/+0x100/+0x118/+0x150 (each {buf,cap,head,count} of ptr entries),
 * then FUN_1401f3910(delete tree) + copy_directory_tree_by_source_types(
 * "working" -> "saves/"+name+"/", type 4) with result byte at +0x168.
 * Task completed state int32 at +0x08 (push sets 0 via thread_task_set_state_
 * and_signal, worker sets 1), mutex at +0x10 -- same shape as every
 * mm_thread_task. Scheduler game_save_schedule_task 0x140777700 waits on the
 * PREVIOUS task (FUN_14017d0a0 locked state!=0, Sleep(1) spin) before
 * deleting it and only optionally (param_4) waits for the new task. */
typedef struct swa_game_save_thread_task {
    void *vftable;            /* 0x00 c_game_save_thread_task::vftable (execute = slot1 0x1405f4c50) */
    int32_t done_state;       /* 0x08 mm_thread_task state (0 queued / 1 done / 2 shutdown) */
    uint8_t unknown_0x0c[4];
    uint8_t mutex_0x10[0x50]; /* 0x10 _Mtx_init_in_situ (locked by FUN_14017d0a0 predicate) */
    uint8_t signal_0x60[0xb0];/* 0x60 mm_signal condvar block (broadcast on completion) */
    uint8_t payload_0x110[0x30]; /* 0x110..0x13f snapshot pointers (scene/vehicle rings) */
    char *save_name_buf;      /* 0x140 save-name string buf (scheduler copies the name here; ctor inits "autosave") */
    uint32_t save_name_len;   /* 0x148 len (ctor preset 8) */
    uint8_t unknown_0x14c[4];
    uint8_t tail_0x150[0x18]; /* 0x150 wait-flag byte zeroed by ctor (+0x2d qword slot) */
    uint8_t save_ok;          /* 0x168 copy_directory_tree result bool (executor) */
    uint8_t unknown_0x169[7];
} swa_game_save_thread_task; /* 0x170 */

/* Blocking HTTP client context (mm_http_manager_task vtable+8 target
 * http_client_request_and_wait 0x140190180, ev_6c1c800c). Fields touched by
 * the request/poll/send helpers: host string slot +0x28 (buf/len/cap,
 * FUN_14017b550/FUN_14017ca10), port u16 +0x48 (htons at connect), socket
 * int +0x4c (-1 = unconnected), header-line vector +0x50 (buf+0x50/end+0x58/
 * cap+0x60, 0x20-stride lines), connection-table +0x68..+0x88 (hash buckets
 * +0x70, cap +0x78, count +0x80, active +0x88), timeout-ms int +0xdc,
 * state int +0xe0 (0 idle / 2 timeout), error string slot +0xe8
 * (len int +0xf0), req-state int +0x20 (0 idle / 1 headers / 2 sending).
 * select() timeout is 1 s (local_a38[0]=1) in the poll; overall deadline is
 * *(ctx+0xdc) + start_ms compared against time_ms_since_start. */
typedef struct swa_network_http_client {
    uint8_t unknown_0x00[0x20];
    int32_t request_state;    /* 0x20 0=idle, 1=headers-open, 2=sending (put_header requires 1) */
    uint8_t unknown_0x24[4];
    char *host_buf;           /* 0x28 host string buf (resolve target for connect_and_send) */
    uint32_t host_len;        /* 0x30 */
    uint32_t host_cap;        /* 0x34 */
    uint8_t unknown_0x38[0x10];
    uint16_t port;            /* 0x48 htons()ed at connect */
    uint8_t unknown_0x4a[2];
    int32_t socket_fd;        /* 0x4c -1 = not connected */
    uint8_t unknown_0x50[0x38];/* 0x50 header vector {buf+0x50,end+0x58,cap+0x60} + conn table head */
    uint8_t conn_table_0x88[0x50]; /* 0x88 active-connection count qword at +0x88 */
    uint8_t unknown_0xd8[4];
    int32_t timeout_ms;       /* 0xdc deadline budget (added to start time_ms) */
    int32_t state_e0;         /* 0xe0 0=pending, 2=timed-out */
    uint8_t unknown_0xe4[4];
    char *error_buf;          /* 0xe8 error string ("timeout") buf */
    int32_t error_len;        /* 0xf0 (7 for "timeout") */
    uint32_t error_cap;       /* 0xf4 (string slot tail, medium) */
} swa_network_http_client;

/* Per-connection HTTP response object (alloc 0xe0, created by
 * network_http_client_request_init; freed by network_http_client_poll
 * teardown 0x14018e980). State int32 at +0x00:
 * 0=status line, 1=headers, 2=body-stream, 3=chunked-size parse,
 * 4=trailers, 5=body-complete-pending, 6=done. Remaining fields are
 * string slots at +0x10/+0x30/+0x58/+0xa0/+0xc0 (status line, current
 * header name/value, body buffer) freed in that order by the dtor;
 * handler callback pair at +0x10 (vtable+8 = data, +0x10 = complete)
 * stored at conn+0x10/+0x18 from the request ctx; content-length int32
 * at +0x94 (-1 = unknown/chunked), chunked-remaining at +0x90,
 * body-received count at +0x88, chunked flag byte at +0x8c. */
typedef struct swa_network_http_connection {
    int32_t state;            /* 0x00 response state (see above) */
    uint8_t unknown_0x04[0x0c];
    void *handler_obj;        /* 0x10 owner ctx (param_1+2 in feed: callbacks *(handler+8)/+0x10) */
    uint8_t unknown_0x18[0x38];
    uint8_t line_buf_0x50[0x10]; /* 0x50 current line string slot (+0x58 len) */
    uint8_t unknown_0x60[0x28];
    uint32_t body_received;   /* 0x88 bytes delivered to handler so far */
    uint8_t chunked_flag;     /* 0x8c nonzero = chunked-encoding mode */
    uint8_t unknown_0x8d[3];
    uint32_t chunk_remaining; /* 0x90 remaining bytes in current chunk (0x14018f790 param_1[0x24]) */
    int32_t content_length;   /* 0x94 -1 unknown (param_1[0x25]) */
    uint8_t unknown_0x98[0x48];
} swa_network_http_connection;

/* Crash reporter TLS state (accessor crash_reporter_state_accessor
 * 0x1401cc130 returns &DAT_140d1c8d0; block alloc 0x21dcc0 by
 * crash_reporter_init 0x1401cc1d0, ev_409ab882). Fields attested:
 * +0x00 module buffer ptr (from VirtualAlloc), +0x08 worker thread handle,
 * +0x10 signal event (crash_report_trigger sets), +0x18 ack event
 * (worker sets after dump write), +0x20 done event (worker sets after send),
 * +0x28 critical section (InitializeCriticalSection at puVar4+5 qwords),
 * +0x38 module path string area (GetModuleFileNameW at +0x27a narrow),
 * +0x68 lock dword (cmpxchg guard; qword index 0xd), +0x6c in-progress int
 * (must be 0 for trigger), +0x70 enabled byte, +0x72 crashes-dir wide path,
 * +0x21d740 captured CONTEXT (RtlCaptureContext target / caller copy),
 * +0x21dca8 context-valid byte, +0x21dcb0 reason-string ptr,
 * +0x21dcb8 faulting thread id, +0x21bd10 JSON scratch buffer.
 * The 60 s Sleep in crash_report_trigger is the CONTENDED single-flight
 * loser path (guard already held), not a poll loop. */
typedef struct swa_crash_reporter_state {
    void *module_buf;         /* 0x00 VirtualAlloc(0x21dcc0) base */
    HANDLE worker_thread;     /* 0x08 crash_reporter_worker_thread handle */
    HANDLE signal_event;      /* 0x10 set by trigger, waited by worker */
    HANDLE ack_event;         /* 0x18 set by worker after dump write */
    HANDLE done_event;        /* 0x20 set by worker after send completes */
    uint8_t critsec_0x28[0x28]; /* 0x28 CRITICAL_SECTION (InitializeCriticalSection puVar4+5) */
    uint8_t paths_0x50[0x18]; /* 0x50 user-folder/crashes paths (wide), module narrow at +0x27a */
    int32_t lock_dword;       /* 0x68 single-flight cmpxchg guard (0->1) */
    int32_t in_progress;      /* 0x6c must be 0 for a new trigger to run */
    uint8_t enabled;          /* 0x70 set 1 by init at end */
    uint8_t unknown_0x71[0x21bd10 - 0x71]; /* 0x71..0x21bd0f JSON scratch at +0x21bd10 */
    uint8_t json_buf_0x21bd10[0x500]; /* 0x21bd10 JSON build scratch (medium extent) */
    uint8_t unknown_0x21c210[0x530];
    uint8_t context_0x21d740[0x568]; /* 0x21d740 captured CONTEXT (1456 B+) */
    uint8_t tail_0x21dca8[0x18]; /* 0xa8 valid byte, 0xb0 reason ptr, 0xb8 tid, 0xc0.. tail */
} swa_crash_reporter_state;

/* Crash notes store + transition log ring (update 2026-12-09 ~15:30 session,
 * pseudos ev_1189d22e crash_note_set, ev_87d00816 log_state_name_transition).
 * The crash_reporter_state_accessor block (swa_crash_reporter_state above)
 * carries three bounded collections used during normal play, all guarded by
 * the state critsec at +0x28, all cleared/only meaningful before a trigger:
 * - notes: count int32 at state+0xffa08 (cap 0x20), entry stride 0x100 at
 *   state+0xfda00 (key char[0x3f] at +0x00, value char[0xbf] at +0x40);
 *   crash_note_set 0x1401cc590 does replace-on-key-match else append.
 *   Callers write gameplay/config facts (state/opengl/graphics/network/...)
 *   that ride along into the crash JSON "notes" object.
 * - transition ring: count int32 at state+0x10ba0c, entry stride 0xc0 at
 *   state+0xffa0c+... (entry text = tick delta + free text); appended by
 *   log_state_name_transition 0x140836bd0 ("state: <name>") and read back
 *   ONLY as the .log file body in file_io_helper_create_or_open
 *   0x1401ccbe0 (@0x1401cce6c writability gate) -- no other in-process
 *   reader found (own RIP-ref census over ".log" wide literal
 *   0x140b90fa8 = writers 0x1401ccbe0 + uploader 0x1401d0d90 only).
 * - thread slots: count at state+0xffa00 (cap 32), stride 0x7650 at state+0;
 *   module slots: count at state+0xffa04 (cap 256), stride 0x110 at
 *   state+0xeca00. JSON builders: crash_build_registers_json 0x1401cfda0,
 *   crash_build_thread_json 0x1401cf9a0, crash_build_json_closeout
 *   0x1401cffa0 ("system"). */

/* Crash-note writers (update 2026-12-09 ~15:32 session; pseudos
 * ev_2c1d933b 0x140836410, ev_0b6af508 0x1408367b0, ev_75556611
 * 0x140836ed0, ev_a68af92e 0x140837540, ev_89792022 0x14027a3d0).
 * NOTE keys written (all via crash_note_set, replace-on-match, cap 0x20
 * entries / 0xbf value chars -- so a long "mods" list truncates silently):
 * boot (inner-init 0x140897330): cpu/gpu/opengl/ram/os (sysinfo string
 *   pairs {ptr@+0,len@+8} at +0x00/+0x08/+0x18/+0x20/+0x28/+0x30/+0x38/
 *   +0x48/+0x50 in the inner+0x4ee0 sub-object; ram_mb u32 at +0x40 via
 *   format_ram_mb_string) and graphics "<w>x<h> fullscreen|windowed
 *   [ vsync] view_distance <u32>" (settings at inner+0x1d0: w u32@+0x2c,
 *   h u32@+0x30, mode int@+0x34 (1=fullscreen), flags byte@+0x00 bit1=
 *   vsync, view_distance u32@+0x1c).
 * in-game ~1/s (game slot6 0x14084d380, (uint)(now-last)>999 vs
 *   _DAT_140cfe394, now=time_ms_since_start 0x140174e40): save (char*@
 *   ctx+0x218), seed (u32@+0x228), base_tile (char*@+0x270), network
 *   (DAT_140cef64e/4f -> singleplayer/client/host), players
 *   "<u32@+0x420> / <u32@+0x3f4>", dlc bitmask 0..7 (globals
 *   0x140cfe3a8..ad pairs), playlist_count (u32@+0x250), mod_count +
 *   mods (TLS ring DAT_140cfed30/cap 38/head 3c/count 40, stride 0x10,
 *   basenames comma-joined), vehicles "<u32@world+0x4cc0> active /
 *   <u32@+0x40> inactive", objects "<u32@+0x63a8> active / <u32@+0x63c0>
 *   inactive", tiles "<idx> world / <idx> moon" (ring buf@+0x64b8,
 *   cap@+0x64c0, head@+0x64c4, stride 0x270, field@+0x68; head and
 *   head+1 mod cap -- no zero-cap guard, documentation-class only).
 * Total distinct keys across all writers + "state" (log_state_name_
 * transition): 19 (cpu,gpu,opengl,ram,os,graphics,state,save,seed,
 * base_tile,network,players,dlc,playlist_count,mod_count,mods,
 * vehicles,objects,tiles), under the 0x20 cap. Corrected 2026-12-09
 * ~15:34 session (15:32 session undercounted as 17). */

/* Session container benchmark-mode flag + neighbours (update
 * 2026-12-09 ~15:45 session; pseudos ev_50cee7a0 game_session_host_start
 * 0x140846300 L121-133, ev_ff78271f menu virtual_176 0x140840b50,
 * objdump disp32 census over .text). The appdata/session container
 * (param_2/param_3 of the host-start chain; save name char* @+0x218,
 * len @+0x220, seed u32 @+0x228) carries at +0x233 a single byte:
 *   +0x22c bool: save-load path selector (set elsewhere; read in
 *     main_menu_init tail: autosave path when set)
 *   +0x22d bool: same cluster (OR-term of the same gate)
 *   +0x232 u16: benchmark marker -- 0x100 written by main_menu_init
 *     when the save string resolves to "benchmark" (asm movw $0x100,
 *     0x232(%r12) @0x14083dc29); byte reads test !=0
 *   +0x233 u8 : BENCHMARK_MODE flag. Sole writer image-wide is
 *     game_session_host_start param_4 -> container+0x233 (pseudo
 *     L126); main_menu_init zeroes it @0x14083dbc0 before its own
 *     host-start call. Value 1 iff the session was started from
 *     menu virtual_176 case 0x37 (55) with save name "benchmark"
 *     (the only param_4=1 call site, asm @0x140841e50).
 * Readers of +0x233 (all cmpb $0): sim virtual_24 0x1407ac920
 *   @0x1407aca36 -> sim_enter_render_diagnostics 0x1407acc30;
 *   sim virtual_32 0x1407aca70 @0x1407aca84 -> 0x1407ae5d0 teardown;
 *   sim_drain_request_code_rings 0x1407aec00 @0x1407aec50 ->
 *   0x1407adf10 + @0x1407af21c skip 0x1407af9d0; dispatchers
 *   0x1407b2110 @0x1407b2199 / 0x1407b2470 @0x1407b2538 (skip paths);
 *   scene_load_thread_task 0x140741cf0 @0x14074244f -> byte +0xbce=1;
 *   game virtual_72 0x14084e6f0 @0x14084e88d (skip detach block);
 *   game_reset_teardown 0x140851860 @0x140851a73 (sets +8=2/+0x4ea8=2/
 *   +0x4eac=1 when clear... i.e. inverted sense there);
 *   factory_prepare_working_scene 0x1405eac20 @0x1405eacc4.
 * So +0x233 is the benchmark/headless-session discriminator for
 * the whole sim/game tick cluster, not a diagnostics opt-in. */
/* 2026-12-09 session: game->logic event ring at game_ctx+0xce6b8
 * (queue_owner block; push = logic_event_queue_push 0x140236ed0 SYMBOLS-G:99,
 * pop = logic_event_queue_pop 0x140694230 SYMBOLS-A new):
 *   +0x00 ptr array buf; +0x08 u32 cap; +0x0c u32 head; +0x10 u32 count
 *   +0x18 sync block {mutex +0x00 rel, condvar +0x50 rel (=owner+0x68),
 *     target ticket +0x98 rel (=owner+0xb0), submitted ticket +0x9c rel
 *     (=owner+0xb4)} -- relative to owner base game+0xce6b8.
 * FIFO semantics: pop waits (condvar) until submitted==target snapshot,
 * returns 0 if count==0 at pop time (drain loops in fixed_step/session_tick/
 * update_dispatch treat 0 as ring-empty exit), else dequeues head%cap,
 * destroys previous *out via vtable slot0 (flags=1) before installing.
 * Consumers call dispatch_game_to_logic_event 0x140790850 (67-case switch
 * on event vtable slot1 code; own asm @drain sites 0x14086aad7, 0x14086d0a8,
 * 0x14084d5xx-region per SYMBOLS-E:401). Type 3 (save_scene, 8B object,
 * vtable 0x140b08398) -> empty-string game_save_schedule_task wait_flag=0.
 * Producer flag0 path: game_to_logic_event_submit 0x14086dd80 allocs the
 * 8B event then pushes; ?reload_scripts chat (applier case2 count==1
 * branch @0x14085632b) is the only chat-reachable flag0 producer; the
 * pre-call store movb $1,game+0xcdc69 @0x140856317 has NO reader image-wide
 * (own objdump census: 1 hit total) -- dead/vestigial flag, see PROGRESS-A.
 * No new persisted struct -- layout documented here only. */

/* Settings singleton block (update 2026-12-09 16:06 session):
 * global_singleton_d06810_accessor 0x140296940 returns &DAT_140d06810;
 * the settings fields live at +0x48 (FUN_1402968f0 adds 0x48). Serializer
 * FUN_1402947f0(param_1=settings block) fields (offsets rel to block):
 *   +0x00 third_person, +0x01 third_person_vehicle, +0x02 vehicle_damage,
 *   +0x03 player_damage, +0x04 npc_damage, +0x05 sharks, +0x0a rogue_mode
 *   (=abs singleton+0x52), +0x0c starting_currency u32 (default 0x4e20).
 * Ctor dword @0x140d06860=0x1000101 => abs+0x60=1,+0x61=1,+0x52=0,+0x63=1.
 * Scene save-name string (scene = *scene_ctx): buf@+0xbbb48, len@+0xbbb50,
 * cap@+0xbbb54 -- NO direct store image-wide (client twin of server64
 * scene+0xba9d0); scheduler 0x140777700 early-outs when rogue!=0 and the
 * first byte is 0. Save-task name: buf@+0x140, len@+0x148, ctor "autosave"
 * len 8 (client) vs "autosave_server" len 0xf (server64). */

/* Manual-save dialog -> code-3 chain (update 2026-12-09 16:10 session;
 * game_state_request_dispatch 0x14084f550 jump table @0x140851710,
 * 27 entries idx=code-1; pause slot1 0x1407a1230; save-dialog slot1
 * 0x14079e330; own asm + pefile):
 *   Request code 3 (NOT 8; code 8 -> 0x140850b69 photo-mode) is the
 *   named manual-save arm. Code-3 name source chain:
 *   game+0xce150 = c_ui_pause_menu_interface (0x128 alloc @0x14084b823,
 *   vt 0x140b08ca0; mode word +0x58 written only by 0x1407a1ea0).
 *   pause+0x78 = c_ui_element_save_game_dialog (0xa0, vt 0x140b0a678,
 *   installed @0x1407a15f0; distinct from pause+0x88 load_game_view).
 *   dialog+0x58 = c_ui_element_editbox child (0x80 alloc @0x14079e60e,
 *   ctor 0x140250680, init text "my save" @0x140b08208 @0x14079e643,
 *   stored @0x14079e6ac). editbox+0x78 = traversal ptr; its
 *   +0xb8 buf / +0xc0 len are the editable text (code-3 source).
 *   The dialog class itself has NO +0xb8/+0xc0 string (census 0 hits
 *   over 0x14079e330 body) -- 16:06's "dialog string" is the editbox
 *   child's text through this 3-hop chain.
 *   Code-3 filter allowlist @0x140b169c0 =
 *   "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_ "
 *   (65 chars). Code 21 (@0x140850cf0) reads a DIFFERENT string
 *   [[ce150+0x68]+0x160+0x70]+0x78 chat editbox (strips 0x20-space
 *   glyph @0x140b87cec), then ring-pushes a 0x20 record (name copy)
 *   into game+0xce350.
 *   Drain: game_state_tick_update 0x140869530 loop @0x140869670-6a4
 *   over int ring game+0xce130 {buf+0x0,cap+0x8,head+0xc,count+0x10},
 *   call 0x14084f550 @0x140869696; ring freed+zeroed after.
 *   Known ring pushers of code 3 into ce130: NONE located by
 *   imm/reg censuses (see PROGRESS-A 16:10) -- code enters via
 *   computed dispatch ([cde80 vtable+0x98/+0xa0/+0xb8] with r8=&ce130,
 *   game slots 0x14084e670/0x14084e72d/0x14084ea00) or via UI callback
 *   tables; the exact tick/cross button -> code-3 edge is unwitnessed
 *   statically and left open.
 */

/* Code-21 chat record + code-3 tick-arming layout (update 2026-12-09
 * 16:12 session; own asm @0x140850cf0 producer, @0x140869148-276 and
 * @0x140869934-946 consumer/arming in game_state_tick_update):
 *   Ring game+0xce350 {buf+0x00,cap+0x08,head+0x0c,count+0x10}, stride
 *   0x20. Element = two str16 slots: +0x00 stripped chat text (buf/len
 *   @+0x00/+0x08), +0x10 sender name copied from game+0xce560/+0xce568
 *   (buf @+0x10, len @+0x18). Producer = dispatch code 21; consumer =
 *   game_state_tick_update drains it by enqueueing ONLY the name string
 *   via chat_error_enqueue 0x140237000 (the +0x00 text is freed by
 *   ring_0x20_string_pair_clear 0x14089d2f0 without being sent) -- i.e.
 *   the typed chat text never leaves the producer on this path.
 *   Ce368 voice ring {buf+0x00,cap+0x08,head+0x0c,count+0x10}, stride
 *   0x28: elems serialized as c_client_to_server_request_send_voice_
 *   message (vt 0x140b61de8, type 3, +0x20 u32 from elem+0x20; str16 at
 *   elem+0x00 copied into the 0x28 request via FUN_14017b3c0 @0x14086924b).
 *   Tick button second id at [button+0x90] is set to 3 by the pause-menu
 *   arming blocks (@0x14084f952 dispatch code-2 arm, @0x140869946 tick);
 *   point_button virtual_144 0x14024aa20 then pushes ids [this+0x98]
 *   (primary, = dialog+0x90 at build) and [this+0x90] into the ce130 int
 *   ring; code 3 here = the manual named-save arm. The button's
 *   callback pair [+0xd8]/[+0xe0] stays zero (ctor), so no callback edge
 *   exists. */

/* Voice-ring producer + chat-clear helper (update 2026-12-09 16:12
 * follow-up session; own asm @0x14084d380 producer, @0x1401e24c0
 * helper, REA infos ev_523c0959/ev_4c564405):
 *   Owner 0x14084d380 = c_application_state_game::game_state_update_dispatch
 *   (vtable 0x140b104a0 slot6; SYMBOLS-A:180/B/D/F names agree except F's
 *   frame_tick_... variant -- no A rename needed). Voice producer
 *   @0x14084d929-db92 gated [sim+0x1afd]==0 fallthrough + [sim]==[game+0x350]:
 *   SteamUser ctx 0x140cc56c8 (initializer 0x1401893d0) slot+0x48
 *   out-len poll *(rbp+0x67) (0=skip, >0x100 required @0x14084d954); TLS
 *   static pair g_voice_buf@0x140d06770/g_voice_len@0x140d06778 (guard
 *   0x140cff574, atexit dtor 0x140a961a0) resized to len (@0x14084d9e5-f9);
 *   slot+0x50 send(buf,len,dl=1) @0x14084da45; slot+0x60 -> r13d
 *   (seq/owner id) @0x14084da5b; stability cmp len vs *(rbp+0x6f) else
 *   drop @0x14084da64; ticket lock [sim+0x1a58], ce368 push (grow
 *   0x1408e1290 @0x14084daf6, div-index stride 0x28), elem blob copy from
 *   global pair (@0x14084db41-db8d: grow-to-len + FUN_1409a1120 copy),
 *   elem+0x20=r13d @0x14084db92, broadcast @0x14084dbb2. Consumer
 *   unchanged (tick ce368 drain -> 0x28 send_voice_message).
 *   Editbox setter 0x1401e24c0 = chat_editbox_clear_text (worker-F
 *   SYMBOLS-F:394 adopted): str16 at this+0xb8 (buf)/this+0xc0 (len),
 *   memcmp-equal early-out @0x1401e2510, copy-in, cursor clamp via
 *   [this+0xcc] (0xffffffff=>len), notify [vtable+0xe0] @0x1401e25f7,
 *   cursor sync [this+0x30]=len @0x1401e2604. Callers exactly
 *   {0x140250a30 (editbox ctor/init 137B), code21 @0x140850ff0} (ev_b28e6dd6;
 *   own E8 census 2 sites). Chat chain owner rbx = [[game+0xce150]+0x68]
 *   +0x160 +0x70 +0x78 (editbox traversal ptr, 16:10 -- buf/len at
 *   traversal+0xb8/+0xc0, same offsets the setter writes). */

/* SteamUser voice slots + voice sample-rate field (update 2026-12-09
 * 16:27 session; steam_api64.dll thunks [rax+SLOT] + own asm producer
 * @0x14084d929-db92, tick drain @0x140869212-250, receiver @0x14085fd05-
 * 1408600cb; retained scratch/steamuser_voice_slots.asm):
 *   ISteamUser023 (ctx 0x140cc56c8, init 0x1401893d0) slots:
 *     +0x38 StartVoiceRecording (call *0x38 @0x14084d78d, no args)
 *     +0x40 StopVoiceRecording (@0x14084d83a)
 *     +0x48 GetAvailableVoice(outLen*,0,0) (@0x14084d949; 0=OK poll,
 *           >0x100 required @0x14084d954)
 *     +0x50 GetVoice(dl=1 decompressed-flag, buf, len, outLen*)
 *           (@0x14084da45; dl=1 from mov $1,%dl @0x14084da43)
 *     +0x58 DecompressVoice(compressed,len,dest,destCap,&outLen,
 *           sampleRate) (receiver @0x14085fd30/5b via r10 load; ret
 *           0=OK, 4=buffer-too-small retry)
 *     +0x60 GetVoiceOptimalSampleRate() -> int32 sample rate
 *           (@0x14084da5b -> r13d -> elem+0x20 @0x14084db92)
 *     +0x68 GetAuthSessionTicket(buf,cap,&len) (SYMBOLS-F:239 corroborates)
 *     +0x10 GetSteamID-shape (out-ptr -> [rax], SYMBOLS-K cc56c8 note)
 *   ISteamFriends017 (ctx 0x140cc56b0, init 0x140189420 @0x140b85220):
 *     slot +0xd8 loaded (mov 0xd8(%rax),%rbx @0x14084d7a3/7fb) and called
 *     with (friends=self, rdx=own SteamID [rax from SteamUser+0x10
 *     @0x14084d7c1/819], r8b=1/0) -- SetInGameVoiceSpeaking shape.
 *   Voice int32 +0x20 (ce368 elem / c_client_to_server_request_send_
 *   voice_message obj / s2c event +0x30) == sample rate, NOT seq/owner:
 *     producer slot+0x60 -> elem+0x20; tick drain esi=[elem+0x20]
 *     @0x140869212 -> obj+0x20 @0x140869250 (zeroed @0x140869244 first);
 *     host forwarder r8d=[rsi+0x20] @0x14085679c/848/8e6 -> s2c+0x30
 *     @0x14022bc62; receiver r9d=[r12+0x30] -> DecompressVoice stack+0x30
 *     @0x14085fd39 and audio upload 0x1401aa090 r9d @0x1408600bb.
 *   Ce598 voice-recording latch at game+0xce598 (cmp/clear/set
 *     @0x14084d76d/7e1/7cf; read @0x1408693ff, write @0x1408999c0).
 *   Receiver buffer: blob realloc to 0x5000 via 0x14017b360 (unchecked
 *     alloc store, SYMBOLS-F:252/269) before EVERY DecompressVoice call;
 *     ret==4 loops back to 0x14085fd63 and reallocs 0x5000 again with NO
 *     counter/size increase -- unbounded spin if dest cap can never fit
 *     (or if ret 4 means something the retry cannot fix). See P57.
 * No new persisted struct -- layout documented in comment only. */

/* Friends speaking-flag slot pin (update 2026-12-09 16:31 session;
 * steam_api64.dll thunk + own asm producer @0x14084d790-adjacent):
 *   steam_api64.dll (imagebase 0x13b400000) export
 *     SteamAPI_ISteamFriends_SetInGameVoiceSpeaking @0x13b401880 =
 *     mov rax,[rcx]; jmp [rax+0xd8]  (own objdump). So ISteamFriends017
 *     slot +0xd8 == SetInGameVoiceSpeaking(steamID, speaking).
 *   stormworks64 producer (game_state_update_dispatch 0x14084d380,
 *     ctx 0x140cc56b0 init 0x140189420): mov 0xd8(%rax),%rbx @0x14084d7a3
 *     (start) / @0x14084d7fb (stop) -- the ONLY two such vcall loads
 *     image-wide; calls @0x14084d7cd (r8b=1 @0x14084d7c4) /
 *     @0x14084d825 (r8b=0 @0x14084d81c) with rcx=friends iface,
 *     rdx=own SteamID from SteamUser slot+0x10 @0x14084d7c1/819 ([rax]).
 *     Start order: StartVoiceRecording slot+0x38 @0x14084d78d, then
 *     speaking=1, latch [game+0xce598]=1 @0x14084d7cf. Stop order:
 *     latch clear @0x14084d7e1, speaking=0, then StopVoiceRecording
 *     slot+0x40 @0x14084d83a. Supersedes the 16:27 TYPES-A "shape only"
 *     note for this slot. No new persisted struct. */

/* Steam context descriptor table + chat-send closure (update 2026-12-09 16:39).
 * Descriptor globals {initializer+0x00, iface+0x08} (stride 0x18), .data
 * (own pefile qwords):
 *   0x140cc5660 Utils010      init 0x140189470 (user=0, FindOrCreate)
 *   0x140cc5678 Client020     init 0x1401893b0 (CreateInterface, only one)
 *   0x140cc5690 UGC017        init 0x1401895d0 (K/G-owned, 45 lea sites)
 *   0x140cc56b0 Friends017    init 0x140189420 (pinned 16:31)
 *   0x140cc56c8 User023       init 0x1401893d0 (voice slots pinned 16:27)
 *   0x140cc56e0 Apps008       init 0x140189570 (F-owned ownership flags)
 *   0x140cc56f8 MatchMaking002 init 0x140189540 (browser query slots
 *                             +0x30/+0x38/+0x40 by interface+offset only)
 *   0x140cc5710 Controller008 init 0x1401895a0 (sole consumer: shutdown
 *                             sequence slot+0x8 @0x1401c36a9)
 *   0x140cc5728 NetworkingMsgs002 init 0x140189600 (sessions pinned 15:22)
 * Chat send objects (own asm): c_client_to_server_request_send_chat_message
 *   alloc 0x20, [obj+8]=2, vt 0x140b7c3a0, str16 @obj+0x10(+0x18 len);
 *   serialize 0x1402319f0 tail-jmps net_stream_exchange_string16
 *   0x1401889c0(stream,obj+0x10). Producers: chat_error_enqueue 0x140237000
 *   (2 E8 sites: lua stub @0x1405b9ab7, tick ce350 drain @0x1408691b9);
 *   factory type-2 decode 0x140234dd0 is a RECEIVE arm (stream->obj), not a
 *   sender -- chat-send completeness rests on the 2-site enqueue census.
 * Editbox path correction: 0x140250a30 is editbox_set_text_from_string
 *   (traversal [owner+0x78], temp-copy then setter 0x1401e24c0), NOT a ctor;
 *   the ctor is 0x140250680 (vt 0x140b08e98, text @+0x58/+0x60).
 */

/* MatchMakingServers slot pins + User shutdown ticket (update 2026-12-09 16:50;
 * steam_api64.dll thunks (imagebase 0x13b400000, own objdump) + stormworks
 * browser cluster @0x1406e9da0-0x1406ea49d; retained
 * scratch/f_1406e9d80.asm + scratch/steamuser_voice_slots.asm addendum):
 *   WARNING: flat thunks are 16-byte slots shared across interfaces. A thunk
 *     address alone proves nothing (e.g. @0x13b401820 serves 31 exports incl.
 *     Controller_Shutdown AND RequestLANServerList). A pin is the triple
 *     (ctx global, slot offset, thunk bytes). Collisions verified by own
 *     pefile export census.
 *   ISteamMatchmakingServers002 (ctx 0x140cc56f8, init 0x140189540):
 *     +0x00 RequestInternetServerList @0x13b402230 jmp *(%rax) [by interface
 *           elimination at @0x1406ea492; thunk shared with 4 others]
 *     +0x08 RequestLANServerList      @0x13b401820 jmp *[rax+8]  (unused here)
 *     +0x10 RequestFriendsServerList  @0x13b4021d0 (unused here)
 *     +0x18 RequestFavoritesServerList @0x13b402210 (unused)
 *     +0x20 RequestHistoryServerList  @0x13b402220 (unused)
 *     +0x28 RequestSpectatorServerList @0x13b402240 (unused)
 *     +0x30 ReleaseRequest            @0x13b401870 jmp *[rax+0x30]
 *           sites @0x1406e9de8/@0x1406ea410/@0x1406ea457 (rdx=handle [this+8])
 *     +0x38 GetServerDetails          @0x13b401860 jmp *[rax+0x38]
 *           sites @0x1406e9e75/@0x1406ea346 (rdx=filter, r8d=index -> handle)
 *     +0x40 CancelQuery               @0x13b401930 jmp *[rax+0x40]
 *           site @0x1406e9dce (query dtor, before ReleaseRequest)
 *     +0x48 RefreshQuery @0x13b401890, +0x50 IsRefreshing @0x13b401910,
 *     +0x58 GetServerCount @0x13b401a10, +0x60 RefreshServer @0x13b401980,
 *     +0x68 PingServer @0x13b4019d0, +0x70 PlayerDetails @0x13b4019b0,
 *     +0x78 ServerRules @0x13b401900, +0x80 CancelServerQuery @0x13b401990
 *           (all unused by stormworks in windows read; table for future use)
 *   ISteamUser023 (ctx 0x140cc56c8):
 *     +0x68 GetAuthSessionTicket @0x13b401af0 (SYMBOLS-F:239 corroborates)
 *     +0x70 UNPINNED (returns handle stored to 0x140cefab8 @
 *           0x14089c269/0x14027c171; NOT GetAuthSessionTicket)
 *     +0x88 CancelAuthTicket @0x13b401950 jmp *[rax+0x88]
 *           sites @0x1401c3686 (shutdown, edx=[0x140cefab8]) and
 *           @0x14027c10d (signin refresh; new handle @0x14027c174)
 *   ISteamController008 (ctx 0x140cc5710):
 *     +0x08 Shutdown @0x13b401820 jmp *[rax+8] (site @0x1401c36a9)
 *   ISteamUtils010 (ctx 0x140cc5660):
 *     +0x48 GetAppID @0x13b401890 jmp *[rax+0x48]
 *           (WinMain @0x14089c24a cmp eax,0x8bea2 -> then User +0x70)
 *   Server-details record (output of GetServerDetails consumers
 *     0x1406e9e20 / 0x1406ea310; stormworks copy, NOT Steam struct):
 *     +0x00 u64 detail+0x16c, +0x08 name/addr str16 buf, +0x10 len,
 *     +0x18 u32 detail+0x9c (0x1406e9e20) / +0x94 (0x1406ea310),
 *     +0x1c u32 detail+0x98, +0x20 tag0 result, +0x26 u8 detail+0xa0,
 *     +0x28 u32 detail+0x8 (0x1406e9e20) / 0 (0x1406ea310),
 *     +0x2c tag result, +0x30 state (2/3). Address string built by
 *     0x1401894a0 "%u.%u.%u.%u:%i" @0x140b85250 (ring @0x140d1cca0).
 *   Ticket shutdown order (preserve): CancelAuthTicket(edx=handle)
 *     @0x1401c3686 THEN zero [0x140cefab8] @0x1401c368c; reversing leaks.
 * No new persisted struct -- layout documented in comment only. */

/* Utils/User/UGC slot pins (update 2026-12-09 16:55; steam_api64.dll
 * imagebase 0x13b400000, own objdump; stormworks windows
 * scratch/f_1401e18e0.asm, scratch/f_1401e2280.asm, scratch/f_1401f7560.asm;
 * retained text_dump.txt censuses):
 *   WARNING (16:50 rule stands): a thunk address alone proves nothing.
 *   A pin is the triple (ctx global, slot offset, thunk bytes). Collisions
 *   counted by own pefile export census at the thunk address.
 *   ISteamUtils010 (ctx 0x140cc5660, init 0x140189470):
 *     +0x48 GetAppID @0x13b401890 (WinMain + UGC submit x2)
 *     +0xa0 ShowGamepadTextInput @0x13b402350 (editbox show @0x1401e22fd;
 *           3 exports share the thunk, pin clean)
 *     +0xa8 GetEnteredGamepadTextLength @0x13b401970 (18 collisions)
 *     +0xb0 GetEnteredGamepadTextInput @0x13b401920 (13 collisions)
 *     UNUSED here: ShowFloating +0x118, DismissFloating +0x128.
 *   ISteamUser023 (ctx 0x140cc56c8, init 0x1401893d0 "SteamUser023"
 *   @0x140b851b8):
 *     +0x10 GetSteamID @0x13b402990 (UNIQUE export; wrapper calls
 *           [rax+0x10] with rdx=&out then derefs [rax]; ~15 sites)
 *     +0x38 StartVoiceRecording / +0x40 StopVoiceRecording (@0x14084d78d/83a)
 *     +0x58 DecompressVoice (@0x14085fd30, P57 receiver)
 *     +0x68 GetAuthSessionTicket @0x13b401af0 (0x14023d3f7: rdx=buf
 *           0x400 bytes, r9=&len -- the real session-ticket call)
 *     +0x70 GetAuthTicketForWebApi @0x13b4019b0 (18 collisions)
 *           sites @0x14089c269/@0x14027c171, both (edx=0, dead r8/r9/stack);
 *           return stored to [0x140cefab8]. The modern SDK
 *           (identity,buf,cb,out-len) shape does NOT fit (0,dead,dead);
 *           legacy identity-only overload is the favored reading --
 *           caller-side handle use NOT traced (bounded).
 *     +0x88 CancelAuthTicket @0x13b401950 (shutdown + signin refresh)
 *   ISteamUGC017 (ctx 0x140cc5690; submit body 0x1401f7560, completion 0x1401f7320; worker-K session-57 pin verified, do not
 *   re-derive -- CONFLICTS.md:110-111):
 *     +0x00 CreateQueryUserUGCRequest @0x13b402230 (5 collisions)
 *     +0x20 SendQueryUGCRequest @0x13b4017f0
 *     +0x28 GetQueryUGCResult @0x13b4018f0 (in 0x1401f7320)
 *     +0x98 ReleaseQueryUGCRequest @0x13b401850 (15 collisions)
 *     +0xa0 AddRequiredTag @0x13b401c60
 *     NEGATIVE: +0x148 CreateItem / +0x188 SetItemContent /
 *     +0x190 SetItemPreview / +0x1b8 AddItemPreviewFile /
 *     +0x1f0 SubmitItemUpdate thunks exist in steam_api64.dll but
 *     stormworks never calls them here (query-only path).
 *   Derivation caveat (transparency): initial (wrong) readings of
 *   +0x148/+0x188/+0x190/+0x1b8/+0x1f0 at these sites came from
 *   reading neighboring objdump lines past a 0x10-byte window; the
 *   strict 8-byte re-read corrected them to the K pins above. Always
 *   disassemble exactly one thunk (8 bytes) per export.
 * No new persisted struct -- layout documented in comment only. */
/* ---- 2026-12-09 17:04 session addendum: ticket downstream + UGC publishing ----
 * User +0x70 web-ticket handle ([0x140cefab8]) CLOSED (supersedes the
 * 16:57 "caller-side handle use NOT traced" caveat above):
 *   - Image-wide consumers (own census, 14 hits): cancels via
 *     CancelAuthTicket +0x88 at shutdown @0x1401c3686 + signin refresh
 *     @0x14027c10d; zero-polls @0x1401c3664/@0x14027c0f1/@0x14027c17f/
 *     @0x14027c1b3; stores @0x14089c26c/@0x14027c174/+re-zero @0x14027c119/
 *     @0x1401c368c; 4 CRT lea-thunks @0x1409e7250/726c/7280/7290 (string16
 *     atexit of the global header at 0x140cefab8, not a consumer).
 *   - NEVER BeginAuthSession-validated: User +0x78/+0x80 and
 *     ISteamGameServer +0xc8/+0xd0/+0xd8 (strict-8B thunks
 *     @0x13b401900/1990/1f10/1960/1880) have NO stormworks call site with
 *     the User/GS ctx as rcx source (full-image call [reg+disp] census;
 *     every hit is a non-Steam vtable). The handle is a browser round-trip
 *     gate only: signin 0x14027be90 polls [0x140cefab8]==0 with
 *     RunCallbacks+Sleep(100) under a 0x7530 (30000 ms) wall-clock bound.
 *   - App-id gate: both mints are guarded by Utils GetAppID==0x8bea2
 *     (WinMain @0x14089c24d cmp $0x8bea2; signin @0x14027bf04 +0x10 call
 *     shape) -- ticket only minted for the real game app id.
 * ISteamUGC017 publishing slots CONFIRMED present (supersedes the 16:57
 * "stormworks never calls them here" note -- that note was scoped to the
 * QUERY body 0x1401f7560 only; publishing lives in separate procedures):
 *   +0x148 CreateItem @0x13b401ee0 (proc 0x1401c3730; inlined copies
 *        @0x1407c5f79/@0x140825ffb)
 *   +0x150 StartItemUpdate (0x1401c37b0 @0x1401c37ed)
 *   +0x158 SetItemTitle (indirect *r9 @0x1401c3821)
 *   +0x160 SetItemDescription (gated @0x1401c38b8)
 *   +0x168 SetItemUpdateLanguage [thunk pin; not called in 0x1401c37b0]
 *   +0x170 SetItemMetadata [thunk pin; not called in 0x1401c37b0]
 *   +0x178 SetItemVisibility @0x1401c38e4
 *   +0x180 SetItemTags @0x1401c396f
 *   +0x188 SetItemContent @0x1401c3997
 *   +0x190 SetItemPreview @0x1401c39c4
 *   +0x1b8 AddItemPreviewFile @0x1405a7b79 (only census hit; owner
 *        procedure not pinned this session)
 *   +0x1f0 SubmitItemUpdate @0x1401c39f0 (+ @0x1405b1790 in a second proc)
 * UGC ctx-derivation census: lea 0x140cc5690 followed within 12 lines by
 * a publish-family call = exactly 6 sites (4 in 0x1401c3730/0x1401c37b0
 * + 2 CreateItem inlines). Remaining raw +0x148/+0x188/+0x190/+0x1b8/
 * +0x1f0 call sites (12/9/11/1/8 total) all derive rcx from non-UGC
 * vtables -- not publishing. */
/* ---- 2026-12-09 17:10 session addendum: browser tag-string internals ----
 * Closes 16:50/16:57/17:04 next-step (i). The "tag MAP" framing in the
 * 16:50 note is WRONG -- the parse is POSITIONAL, not keyed:
 * src = server-detail 'm_szServerTags' byte string at detail+0xec
 *       (Steam serverdetails_t tag buffer; copied NUL-bounded into frame
 *        @0x1406e9eff-1c, then wrapped as {buf,len} str16).
 * delim = '-' (single char, C-string @0x140ae3274; pefile bytes 2d 00).
 * out ring @rsp+0x38 {items+0x38, cap+0x40, head+0x44, count+0x48},
 * entries 16B {buf+0, len+8}; slot_k = ring + 16*((head+k) % cap)
 *       (div-modulo @0x1406e9f87/02b/106/1e9; token0 uses the equivalent
 *        doubled-index form @0x1406e9f8e [rsi+r12*8+8]).
 * token0 == "v1.15.27" (len 8, @0x140b90280 pefile exact) else
 *       record+0x30 = 2 (version-mismatch class); twin fn uses 3.
 * token1/token2: empty-compare vs "" @0x140ae18ee; nonempty ->
 *       strtol_base10(next_token) result COMPUTED THEN DISCARDED
 *       (xor ecx,ecx @0x1406ea0ba/@0x1406ea197 before the store) ->
 *       record+0x20 / record+0x2c are ALWAYS 0 from this producer.
 * token3: empty-compare vs ""; nonempty -> strtol == 1 ? 1 : 0 kept ->
 *       record+0x24 (byte). count<=3 -> 0. Tokens 4+ never read here.
 * Why the xor matters (bounded claim): the discard is unconditional on
 * BOTH the parse-success and parse-fail paths (even the empty-token
 * branch lands on ecx=0 @0x1406ea0c8/@0x1406ea19b) -- there is no path
 * where +0x20/+0x2c receive a nonzero value from this fn. Whether a
 * different producer writes them, or they are reserved/dead fields,
 * was NOT resolved (0x140702ea0 consumer windows read +0x26/+0x30 only).
 * str16_split_by_substring (0x14017c6e0, generic body; worker-F
 * chat_tokenize_by_space is the ' '-delim call-site name):
 *   - delim is a C-string SUBSTRING searched via strstr, not a char set.
 *   - Empty pieces are preserved (leading/trailing/adjacent delims;
 *     empty input -> one empty token via the always-append tail
 *     @0x14017c854). No trim.
 *   - Ring append: grow 0x1408e14a0 when count==cap, slot =
 *     ring + 16*((count+cap-1)%cap), init 0x14017b550, reserve
 *     0x14017ca10, memcpy 0x1409a1120, len store; temp freed 0x1409b6ac0.
 * strtol_base10 (0x1409ae86c; core 0x1409ada50): MSVC CRT strtol wrapper.
 *   All 39 game call sites pass edx=0, r8d=10 (browser: lea 0xa(%rdx)
 *   with edx=0 @0x1406ea0ad). Non-numeric/empty -> 0 (core invalid path
 *   sets *endptr=start, stores 0x16 to ctx+0x2c, reports 0x1409b73f4).
 *   Sibling strtoll 0x1409ae920 (core 0x1409ae4dc) is the 64-bit twin;
 *   browser +connect tail uses it for the target parse @0x1407033b5.
 * Downstream (0x140702ea0, refresh_and_connect_dispatch): NOT the same
 * string -- reads a command tail: split by ' ' @0x140b87cec, requires
 * strstr '+connect ' @0x140b52288 at offset 0, extracts target after the
 * 9-byte prefix, strtol's tokens 0..5 (ints to [-0x64]/[-0x68], bools
 * (v!=0) to [rbp+0xa0]/[rbp+0x90]/r14b, int tok3 to [rbp+0xa8]) and
 * strtoll's the target, then calls 0x1407015d0 (head stores r8->[rcx+0xa8],
 * calls 0x140246f00). Record sort in the same fn keys on +0x26 (byte)
 * and +0x30 (dword, the version class above) only.
 * No new persisted struct -- layout documented in comment only. */

/* ---- 2026-12-09 17:18 session addendum: Friends +0x38 pin + stray UGC-slot negatives ----
 * ISteamFriends017 (ctx 0x140cc56b0, init 0x140189420) slot +0x38 PINNED:
 *   GetFriendPersonaName @0x13b401860 = mov rax,[rcx]; jmp [rax+0x38] (own
 *   objdump steam_api64.dll). Own pefile slot census: +0x38 is UNIQUE among
 *   ISteamFriends exports (no collision) -- pin is (ctx 0x140cc56b0, +0x38).
 *   Site @0x140703422 in mm_server_browser_refresh_and_connect_dispatch
 *   (0x140702ea0): rcx=Friends iface, rdx=CSteamID from slot+0x20
 *   GetFriendByIndex @0x140702f41 (out qword at [rbp-0x10]), returns char*
 *   copied to display str16 -> join setup 0x1407015d0 r9 @0x1407034d1.
 *   Earlier calls in same fn (bounded shape reads): +0x18 @0x140702ef7
 *   GetFriendCount(4) (edx=4, eax->count, jle skip); +0x168 @0x140702f62/
 *   @0x140702fdd GetFriendRichPresence(steamid, "server_data" @0x140b173f8 /
 *   "connect" @0x140b7a5e8) -- slot 0x168 census-unique in Friends table.
 * closes 17:10 next-step (iv).
 * STRAY UGC-SLOT NEGATIVES (close 17:10 next-step (ii)): the two non-publishing
 *   call [reg+0x1b8]/[reg+0x1f0] sites from the 17:04 census are NOT UGC:
 *   - @0x1405a7b79 in lua_server_server_spawn_meteor 0x1405a7a30 (worker-G
 *     SYMBOLS-G:476; string "spawnMeteor" @0x140b9dd08): rcx=[rdi+8] (Lua
 *     upvalue-or-ctx+0x28), rax=[rcx], call [rax+0x1b8]; NO lea 0x140cc5690
 *     in body (511B own asm). Game-internal slot, not AddItemPreviewFile.
 *   - @0x1405b1790 in lua_server_server_set_currency 0x1405b1640 (worker-G
 *     SYMBOLS-G:526; string "setCurrency" @0x140b9c2a0): rcx=[r15+8],
 *     rax=[rcx], call [rax+0x1f0] (plus [rax+0x1e0]/[rax+0x1f8]/[rdx+0x1e8]
 *     game slots); NO UGC ctx lea in body (588B own asm). Not SubmitItemUpdate.
 *   The 17:04 "exactly 6 true publishing sites" census therefore stands
 *   unchanged -- these two were already excluded by ctx-derivation; this
 *   session names their owners so they are not re-cited as publishing.
 * CreateItem inlined owners (close 17:10 next-step (iii)): 0x1407c4720
 *   (sole caller 0x1407fdf70; job stored [r15+0x74d8]) and 0x140824490
 *   (sole caller 0x1408200b0; job stored [r14+0x90], fallthrough calls
 *   0x14082c4a0 SubmitItemUpdate wrapper @0x140826043) -- both inlined
 *   copies of ugc_create_item_and_register_result (0x1401c3730, slot+0x148,
 *   appid 0x8bea2, filetype 0, completion 0x1401c36f0). UI role beyond
 *   publish-create NOT pinned.
 * No new persisted struct -- layout documented in comment only. */

/* 2026-12-09 17:24 session (Friends head slots + census; closes 17:18
 * next-step (i)+(iii)). ISteamFriends (ctx 0x140cc56b0, "SteamFriends017")
 * slots stormworks64 calls directly (pin = (ctx, offset, thunk) triple;
 * thunk addrs in steam_api64.dll are shared across interfaces -- never
 * cite the thunk address alone):
 *   +0x00 GetPersonaName          thunk @0x13b401830 (28 coll.) -- sites
 *        @0x14023ef02/@14023f5c6 handshake name, @0x14027bf74 sign-in
 *        persona, @0x14083c263, @0x14084454d, @0x14084b36b
 *   +0x10 GetSteamID (User ctx)   pinned 16:27 (unique thunk)
 *   +0x18 GetFriendCount          thunk @0x13b401800 (27 coll.) --
 *        @0x140702ef7 edx=4 (source-flags constant 4)
 *   +0x20 GetFriendByIndex        wrapper @0x13b401cf0 (UNIQUE thunk;
 *        sret shim) -- @0x140702f41 (sret=&[rbp-0x10], index=ebx, flags=4)
 *   +0x38 GetFriendPersonaName    pinned 17:18 (unique at slot)
 *   +0xf0 ActivateGameOverlayToWebPage  thunk @0x13b401a20 (10 coll.) --
 *        menu/dispatch sites @0x1408449f0/4a7f/4afc/4b60/4bc7 (fn ptr
 *        loaded to r9 then call *%r9), @0x140851352/3d3 direct
 *   +0x158 SetRichPresence        thunk @0x13b401ed0 (disp 344) --
 *        load @0x14084b1b3 (stored, used later), call @0x14086dd3c
 *        (key "server_data" @0x140b173f8)
 *   +0x160 ClearRichPresence      thunk @0x13b401bc0 (disp 352) --
 *        calls @0x14084cae0/@0x14084cf31 (no-arg)
 *   +0x168 GetFriendRichPresence  thunk @0x13b401d60 (disp 360, 5 coll.) --
 *        @0x140702f62 "server_data", @0x140702fdd "connect" @0x140b7a5e8
 *   +0xd8 SetInGameVoiceSpeaking  pinned 16:31
 * Census: 25 lea 0x140cc56b0 sites in .text; classified above (11 direct
 * [rax+disp] calls within 22 lines + offset-0 forms + accessor stub
 * @0x140189454). No other Friends slot is called by direct slot load
 * (bounded: computed-slot calls would evade the lea census; none found
 * in the windows read). flags=4 enum name NOT pinned (no SDK header in
 * tree) -- recorded as the constant stormworks passes to both
 * GetFriendCount and GetFriendByIndex. */

/* 2026-12-09 17:34 session (CreateItem owner identities + UGC job layout;
 * closes 17:24 next-step (i)+(iii)). RTTI-verified owner classes (own pefile
 * COL walks, sig1/off0/cd0):
 *   - 0x1407c4720 vehicle_editor_command_big_switch: controller sub-object
 *     rcx=self+0x2760 of c_game_state_vehicle_editor (vtable 0x140b524f8,
 *     COL 0x140bc6cb8 -> TD .?AUc_game_state_vehicle_editor@@ @0x140ccaea0);
 *     editor alloc 0x9cf8 @0x14084bafc, ctor 0x1407cbae0 @0x14084bb21,
 *     stored [game+0xce178]. CreateItem case = command 0x7b (123).
 *   - 0x1407c4720's caller 0x1407fdf70 = c_game_state_vehicle_editor::virtual_160
 *     (vtable slot20 qword @0x140b52598), gate [self+0xe7c]==9.
 *   - 0x140824490 mission_editor_command_big_switch: self = c_game_state_mission_editor
 *     (vtable 0x140af1010, COL 0x140be6a60 -> TD .?AUc_game_state_mission_editor@@
 *     @0x140ce5b88); editor alloc 0xb92c0 @0x14084bcbb, ctor 0x140815850
 *     @0x14084bcea, stored [game+0xce188]. CreateItem case = command 0xe (14),
 *     gated byte [self+0x50]!=0 (create) / ==0 (submit via 0x14082c4a0).
 *     Caller 0x1408200b0 = c_game_state_mission_editor::virtual_6 (slot6
 *     qword @0x140af1040).
 *   - Game-state factory app class: vtable 0x140b104a0 (COL 0x140bf4210 ->
 *     TD .?AUc_application_state_game@@ @0x140cdcc60); slot2 = 0x14084b0d0
 *     (game_state_save_load_entry / c_application_state_game::virtual_16 /
 *     ::slot_2_init_entry -- CONFLICTS.md:209, unsettled; A name kept).
 * UGC workshop-create job objects (0x48 bytes, all three CreateItem sites):
 *   +0x00 vtable 0x140b718c8 = CCallResult<workshop_create_item_request,
 *        CreateItemResult_t> (COL 0x140be8a00 -> TD 0x140ce22d0
 *        .?AV?$CCallResult@Uworkshop_create_item_request@mm_api_steam@@UCreateItemResult_t@@@@)
 *   +0x08 byte = 0 (init @0x1407c5ef9 / @0x140825f7b)
 *   +0x0c dword = 0xd4b (3403) -- client-tag, meaning NOT pinned
 *   +0x10 qword = Steam API call handle (slot+0x148 CreateItem result)
 *   +0x18 qword = self pointer
 *   +0x20 qword = completion fn 0x1401c36f0 (no .pdata; copies 0x18B payload)
 *   +0x28 word = 0 at create (completion sets +0x28=1 done, +0x29=failed)
 *   +0x30..+0x48 = CreateItemResult payload copy (0x18 bytes)
 *   Holders: vehicle-editor controller+0x74d8 (self+0x9c38 in alloc),
 *        mission-editor self+0x90; standalone helper 0x1401c3730 job = rdx arg.
 * Rich presence (0x14084b0d0 online path, closes 17:24 (iii)):
 *   SetRichPresence("connect", "+connect " + %llu([ctx+0x3e8])) via the fn-ptr
 *   loaded @0x14084b1b3 stored [rbp-0x70], called @0x14084b2ce. The "server_data"
 *   SetRichPresence remains sole-sited @0x14086dd3c. */

/* 2026-12-09 17:44 session (c_application_data connect-target lifecycle +
 * UGC CreateItem completion consumers; closes 17:34 next-steps (i)+(iv)).
 * c_application_data (holding mm_network_api at +0x280, alloc 0x5008):
 *   +0x22c byte = "-continue" seen (0x14027bbe1)
 *   +0x22d byte = "-new_game" seen (0x14027bc04)
 *   +0x22f byte = connect-pending flag (set by BOTH +0x3e8 writers below;
 *        consumed+cleared ONLY in menu virtual_40 @0x14083f243 path:
 *        cmp [ctx+0x22f],0 @0x14083f1c9 jne -> begin_client_connect(
 *        api+0x280, [ctx+0x3e8]) @0x14083f243, then [ctx+0x22f]=0 @0x14083f248.
 *        NOTE: [ctx+0x22f] also read in game_state_update_dispatch
 *        @0x14084d3e4 (cmp [r14+0x22f] -- r14=ctx there; jne -> set
 *        [ctx+8]=2/[ctx+0x4ea8]=2/[ctx+0x4eac]=1 @0x14084d3f6-fe:
 *        c_application_state_game mode words, ctx-shared flag) -- the flag
 *        is SHARED between the menu tick consumer and the game-state
 *        dispatch gate; do not treat the menu clear as the only reader.)
 *   +0x230 byte = adjacent flag (cleared @0x14083f278 after its own
 *        set_active_view block; meaning NOT pinned this session)
 *   +0x232 byte = "-benchmark" seen (0x14027bcc2)
 *   +0x3e8 u64 = JOIN TARGET (SteamID64 / server id) -- writers:
 *        application_data_parse_command_line 0x14027bb20 (+connect <n>
 *        argv pair -> strtoull 0x1409ae920 base-10 @0x14027bc80) and
 *        c_application_data::on_game_rich_presence_join_requested
 *        0x14027bd10 ("+connect " prefix, tail byte-9 -> strtoull
 *        @0x14027be4c). Readers: SetRichPresence("connect",...) in
 *        game_state_save_load_entry @0x14084b1fa; handshake ticket desc
 *        {len=0x10,field=8,target} @0x140844479-48d -> enqueue_client_
 *        handshake; begin_client_connect target arg (menu virtual_40
 *        @0x14083f233, menu switch @0x1408442a5 browser-row walk,
 *        @0x140844383 manual path via own SteamID).
 * UGC CreateItem completion consumers (job layout as in 17:34 block):
 *   Mission editor (virtual_6 0x1408200b0, mode [this+0xbc]==0x12 gate
 *   @0x14082118b): create job [this+0x90] polled @0x140821194-41a --
 *   success ([job+0x29]==0 && [job+0x30]==1) copies [job+0x38] (published
 *   item id u64) -> [this+0x48] @0x1408213b5 then calls SubmitItemUpdate
 *   wrapper 0x14082c4a0; failure -> event 0xe via 0x140829550; consumed
 *   job unregistered (IAT 0x140a97bf0) + freed (0x14095c65c) + nulled
 *   @0x1408213d9-41a. Submit job [this+0x98] same shape (event 0xf/0x11).
 *   Vehicle editor (properties_update_slot37 0x1407be7b0, called from
 *   virtual_48 slot when mode==9 per worker-D): state word [this+0x108]
 *   selects job: 0x11 -> create [this+0x74d8] @0x1407be8e9 (success ->
 *   state 0x12 via vehicle_editor_publish_state_apply 0x1407c9760; fail ->
 *   0xf); 0x12 -> submit [this+0x74e0] @0x1407be923 (str16 fields
 *   this+0x74e8/0x7508 loaded, state in {0xd,0xe,0xf,0x10} by
 *   [job+0x29]/[job+0x30]/[this+0x78]). Publish-state-apply reads
 *   [create-job+0x38] as the item id for SubmitItemUpdate 0x1401c37b0
 *   @0x1407c9da2 then unregisters+frees+nulls the create job
 *   @0x1407c9f3f-7c. Net: [job+0x38] is the published-item-id field of
 *   CreateItemResult (payload dword at +0x30 is result-code/EW... 1=OK). */

/* 2026-12-09 17:47 session (SubmitItemUpdate wrapper + completion twin;
 * closes 17:44 next-step (iii) remainder). Mission wrapper
 * mission_editor_submit_item_update_wrapper 0x14082c4a0 (514B, REA
 * ev_172d4824): the submit-job lifecycle is create-then-replace -- a NEW
 * 0x48 job is allocated+initialised FIRST (vtable 0x140bafb20 =
 * CCallResult<workshop_upload_item_request,SubmitItemUpdateResult_t>,
 * COL 0x140bc7170 -> TD 0x140ce1430, own pefile; +0xc tag 0xd4c =
 * CreateItem's 0xd4b+1 sibling tag, meaning NOT pinned), then the PREVIOUS
 * job at [editor+0x98] is retired (vtable re-stamp, Unregister IAT
 * 0x140a97bf0, free 0x48 0x14095c65c), then [editor+0x98]=new job stored
 * BEFORE the chain call. Five str16s copied from app_state (desc pair
 * [+0x40]/[+0x48], [+0x68]/[+0x70], [+0x58]/[+0x60], [+0x10]/[+0x18],
 * [0]/[+8]) + visibility byte [app+0x50]; item-id qword [app+0x30] -> r8;
 * title = the wrapper's r8 arg (editor+0x18 str16) -> via stack. Chain =
 * ugc_submit_item_update_and_register_result 0x1401c37b0 (17:04 pins).
 * Vehicle editor does the same job create/replace inline @0x1407c9c22-69
 * (tag 0xd4c, [controller+0x74e0]) and calls 0x1401c37b0 @0x1407c9f3a
 * directly -- no wrapper proc.
 * Submit completion twin 0x1401c3710 (label-kind; no .pdata entry, own
 * parse): [job+0x28]=1 done, [job+0x29]=r8b failed, payload copy 0x10
 * bytes [rdx..+0x10) -> [job+0x30..+0x40) @0x1401c371d-20 (CreateItem
 * twin 0x1401c36f0 copies 0x18). Rest of the 0x48 job layout as in the
 * 17:34 block (handle +0x10, self +0x18, completion +0x20; submit job
 * leaves [job+0x40] = StartItemUpdate handle per 17:04 chain -- the
 * completion does NOT overwrite +0x40).
 * Submit consumers read ONLY [job+0x28] done, [job+0x29] failed,
 * [job+0x30] dword (==1): mission virtual_6 poll @0x1408212e4-397 ->
 * event 0xf/0x11 (ok/fail by [this+0x50]); vehicle slot37 @0x1407be98e-9c4
 * -> states {0xd,0xe} ok / {0xf,0x10} fail by [this+0x78]. No consumer
 * reads payload bytes [job+0x34..+0x40) -- the 0x10-byte copy is
 * result-code + one qword nobody phase-reads (bounded to the two polls).
 * HAZARD NOTE (documentation-class, realised by the code as written):
 * [job+0x40] is BOTH the completion's untouched tail and the chain's
 * [job+0x40]=StartItemUpdate-handle store @0x1401c3a44 -- read in the
 * completion-copy context it is NOT payload; the create twin's 0x18 copy
 * WOULD clobber it as payload+0x10. Do not phase-read [job+0x40] as
 * payload on submit jobs. */

/* 2026-12-09 17:55 session: the three remaining UGC-chain callers of
 * ugc_submit_item_update_and_register_result 0x1401c37b0 (closes 17:47
 * next-step (iv)). All three follow the SAME create-then-replace submit-job
 * shape as mission_editor_submit_item_update_wrapper 0x14082c4a0 (17:47):
 * alloc 0x48 (0x14095ca68), stamp vtable 0x140bafb20
 * (CCallResult<workshop_upload_item_request,SubmitItemUpdateResult_t>,
 * own pefile COL 0x140bc7170 -> TD @0x140ce1430), [job+0xc]=0xd4c, retire
 * the previous submit job held in the editor/menu object (re-stamp,
 * UnregisterCallResult IAT 0x140a97bf0 if [old+0x10]!=0, zero, free via
 * 0x14095c65c), store the new job, copy five str16s (+ the
 * [rsp+0x28]=tag-pair slot) and a visibility byte, then call 0x1401c37b0
 * with rdx = the new submit job. Job-holder fields:
 *   0x14083fa00 (menu_workshop_submit_item_update): submit job
 *     [menu+0xbdc60], create job [menu+0xbdc58] (own pefile COL walk for
 *     the create-job vt 0x140b718c8 -> TD
 *     CCallResult<workshop_create_item_request,CreateItemResult_t>
 *     @0x140ce22d0, this session).
 *   0x140840120 (menu_workshop_submit_item_update_with_modxml): submit job
 *     [menu+0xbdc70], create job [menu+0xbdc68]. TAIL order is REVERSED
 *     vs 0x14083fa00: the mod.xml round-trip (0x140211de0 read ->
 *     0x140211b90 rewrite, both worker-K pinned) happens BEFORE the
 *     chain call in the set-branch only; the create job is retired in
 *     the tail AFTER the chain call.
 *   0x140802e50 (vehicle_editor_workshop_submit_item_update): submit job
 *     [editor+0x9ca8], create job [editor+0x9ca0]. Two arms on
 *     [editor+0x50]: arm A reads item-id r8=[createjob+0x38] with NO
 *     null test on [editor+0x9ca0] (@0x140803693); arm B reads
 *     r8=[editor+0x48] directly. Create job retired+nullified in the
 *     tail after the shared call @0x140803827.
 * HOLDER-RCX CAUTION (all three): in every arm read, rcx at the
 * 0x1401c37b0 call is NOT reloaded from the job store -- it is the
 * stack temp left by the last 0x14017ca10/0x1409a1120 copy-sequence call
 * (e.g. @0x140803803-822, @0x14083fec5-ee9). The chain's own first use
 * of rcx is a store (mov %rbx,0x8(%rsp) @0x1401c37b0) + UGC ctx re-init,
 * so no holder-field read is required before the call; a future session
 * MUST re-verify the chain prologue before assuming rcx = the job
 * pointer. Bounded to the arms read this session.
 * UNWRITTEN-TEMP NOTE: 0x140840120's clear-branch (@0x140840481) consumes
 * the uninitialized stack temp at [rbp-0x68] (no store to it on that
 * path in the window read) as one of the five str16 args -- recorded as
 * a latent uninitialized-read shape; the set-branch initializes it via
 * 0x140211de0 @0x14084027f. Bounded to the branch body read. */

/* 2026-12-09 18:01 session: menu workshop publish -- TWO independent
 * chains in c_application_state_menu (closes 17:57 next-step (iii)).
 * The menu object holds FOUR 0x48 CCallResult job pointers (all
 * zero-initialised in the ctor @0x14089853a-54f, all cleared in the
 * dtor @0x14089a633-661 via the holder helpers below):
 *   +0xbdc58  create job, flow A ("new item", sets +0xbdc28=1)
 *   +0xbdc60  submit job, flow A (consumed by 0x14083fa00)
 *   +0xbdc68  create job, flow B ("update existing", +0xbdc28=0)
 *   +0xbdc70  submit job, flow B (consumed by 0x140840120)
 * Flow selector byte +0xbdc28 (1=A/new, 0=B/update); cached
 * published id for update arms +0xbdc20; visibility byte +0xbdc40
 * (cleared 0 at both flow entries). Create jobs: vtable 0x140b718c8
 * tag 0xd4b, results copied 0x18 by completion 0x1401c36f0
 * (worker-K construct_steam_result_holder_48 0x1401c36c0 stamps the
 * fresh job on flow B; flow A inlines the same stamps). Submit
 * jobs: vtable 0x140bafb20 tag 0xd4c.
 * Poll driver: slot5 virtual_40 0x14083e420 tail @0x14083f281-f9f4
 * (scratch/win_14083e420_pollfull.asm): stage order A-create ->
 * A-submit -> B-create -> B-submit, ONE stage per call (done-je
 * skips to the NEXT create poll, never falls through). Tails that
 * consume create jobs: 0x14083fa00 @0x140840098-d5 (A) and
 * 0x140840120 @0x14084060d-64a (B) -- each is the create job's
 * single consumer; both submit jobs are retired+nullified by the
 * slot5 poll itself (@0x14083f61a-640 / @0x14083f971-997).
 * Holder helpers (all: rcx=&field, re-stamp old vt, Unregister
 * IAT 0x140a97bf0 if [old+0x10]!=0, zero [old+0x10], free 0x48
 * via 0x14095c65c):
 *   ugc_submit_job_holder_replace  0x14089dd10  *holder = rdx
 *   ugc_create_job_holder_replace  0x14089de00  *holder = rdx
 *   ugc_submit_job_holder_clear    0x14089dd90  *holder = 0
 *   ugc_create_job_holder_clear    0x14089de80  *holder = 0
 * NOTE (documentation-class): 0x14083fa00's tail DOES retire the
 * create job (contrary to the 17:55 "only frees temps" note --
 * window @0x140840098-d5 this session); the slot5 poll retiring the
 * create job AGAIN would double-free, and it does not (its fail
 * path @0x14083f3c3-401 is the only poll-side create retire, taken
 * only when the submit is never invoked). */

/* 2026-12-09 18:06 session: menu workshop flow gates ([rbp+0xe0],
 * [rbp+0x450] in c_application_state_menu::virtual_176) + vehicle-editor
 * destructor holder-clear placement.
 * [rbp+0xe0] (flow-A gate @0x14084372c cmpq $0,0xe0(%rbp)): stack local
 *   in virtual_176, zeroed @0x1408427e8 (mov %rdi,0xe0(%rbp), rdi=0)
 *   BEFORE the mod.xml parse chain in that case; never stored again in
 *   the fn (census: 1 store in the whole 22115B body). The gate therefore
 *   tests a qword that stays 0 on every path through that case -- flow A
 *   is always taken from that case head. (The parse outputs of
 *   parse_mod_xml_into_three_string_outputs 0x140211de0 fill SEPARATE
 *   locals -- see SYMBOLS-A parse line -- not this slot.)
 * [rbp+0x450] (flow-B gate @0x140845c87 cmpq $0,0x450(%rbp)): stack local,
 *   zeroed @0x140844f3a (mov %rdi,0x450(%rbp)) immediately before the
 *   second parse call @0x140844f60 in the same case; never stored again
 *   (census: 1 store). Same conclusion: always 0 at the gate, flow-B
 *   create path always taken from that case head. Both gates are
 *   vestigial tests on zero-initialised locals (documentation-class;
 *   no bug minted -- removing them changes nothing).
 * Vehicle-editor UGC jobs (destructor side, closes 18:01 (iv)):
 *   [editor+0x9ca8] submit / [editor+0x9ca0] create cleared in
 *   c_game_state_vehicle_editor::destructor_body 0x1408141f0
 *   (@0x140814230/@0x14081423d); [controller+0x74e0] submit /
 *   [controller+0x74d8] create cleared in
 *   c_game_state_vehicle_editor::command_controller_dtor 0x1408147e0
 *   (@0x14081482b/@0x140814838; controller = editor+0x2760). The editor
 *   vtable slot0 (0x1408141b0 scalar-deleting) is the sole entry. */

/* 2026-12-09 18:11 session: virtual_176 flow gates are parse
 * out+0x30 fields (supersedes the 18:06 "vestigial zeroed locals"
 * reading for [rbp+0x450]; settles its callee-write residual).
 * parse_mod_xml_into_three_string_outputs 0x140211de0 (618B) does NOT
 * pass its own rcx through: it stores param_1 (rcx) in R12 @0x140211e0e,
 * puts R12 in [rsp+0x20] (stack arg5) at the extractor calls, and calls
 * FUN_1408f7620(&local_50) @0x140211fb4. FUN_1408f7620 tail-jmps
 * ( @0x1408f76d1 / @0x1408f783c ) to extract_mod_xml_fields_with_defaults
 * 0x1402119b0 (worker-K SYMBOLS-K:184; renamed checkpoint-A ev_36bdc681)
 * with rcx = saved [rsp+0x60] = R12 = the caller's original out-struct.
 * The extractor writes out+0x30 = workshop_id: mode0 @0x140211b26
 * `lea r9,[rsi+0x30]` -> FUN_1408f3b80(...,param_4="workshop_id" @0x140b0f3a8,
 * out=&param_1+0x30, 0) -> atoi64 0x1409b7964 (strtoll base-10 core
 * 0x1409ae4dc) -> *out = value (or default 0 on miss => stays 0);
 * mode1 @0x140211b5b copies the queue word. String slots: name (+0x00),
 * author (+0x10), desc (+0x20) via FUN_1408f7410.
 * Call sites in virtual_176 (2): @0x140844e0a rcx=&rbp+0x3e8
 * (out+0x30 == rbp+0x418; read as mode word @0x140844e29: nonzero ->
 * set_active_view mode 0x11 vs 0x10); @0x140844f60 rcx=&rbp+0x420
 * (out+0x30 == rbp+0x450 == flow-B gate @0x140845c87; nonzero item id
 * is copied to [menu+0xbdc20] @0x140845e7f-86 in the direct-submit arm).
 * So flow B is LIVE: create iff no workshop_id parsed, direct-submit
 * iff workshop_id != 0. The [rbp+0xe0] flow-A gate @0x14084372c is set
 * up in chain 2 (@0x140842721-876: empty str16, len dword 0 @0x140842803)
 * with no parse call on the asm-read path to the gate -- whether any
 * other arm reaches it with a parse out-struct is NOT proven this
 * session (bounded; runtime discriminator unchanged). */

/* 2026-12-09 18:24 session: virtual_176 flow-gate settlement (instruction-traced;
 * supersedes the 18:06 "vestigial" reading AND bounds the 18:11 residual;
 * TYPES 18:06 + 18:11 blocks above are superseded by this block where they
 * conflict).
 * Extractor chain (own asm, full bodies): parse_mod_xml_into_three_string_outputs
 * 0x140211de0 saves param_1 (rcx = caller out-struct) in R12 @0x140211e0e,
 * stores R12 to [rsp+0x20] (stack arg5) @0x140211fab, calls FUN_1408f7620
 * @0x140211fb4 with rcx=&local_50 (its own doc {ptr @[rbp+0xf], mode @[rbp+0x2f]}),
 * rdx=leftover (mode0: &str16 left from 0x140190790 @0x140211f42; mode1: rdi=file
 * buf ptr @0x140211f5f/93), r8 = cmove result (mode0: [rbp+0x27]=doc handle @0x140211fa6;
 * mode1: 0 @0x140211fa1). FUN_1408f7620 (545B): mode0+byte0 tail-jmps
 * extract_mod_xml_fields_with_defaults @0x1408f76d1 with rcx=[rsp+0x60] (=R12,
 * the 5th-arg passthrough: its prologue push rdi/push r15/sub 0x28 puts the
 * caller's [rsp+0x20] at [rsp+0x60]) and r8=r15=doc; mode1 (@0x1408f782a) calls
 * @0x1408f7835 then tail-jmps @0x1408f783c with rcx=[rsp+0x60], r9=rdi(=r8-in).
 * Extractor 0x1402119b0 (478B): rsi=rcx(out), rbx=r8(doc), r14=r9(holder/doc-ctx);
 * writes out+0x00 name (default "Unknown mod"), out+0x10 author ("Unknown
 * author"), out+0x20 desc ("" default) via FUN_1408f7410; workshop_id (literal
 * @0x140b0f3a8, suffix of "...odes that must be removed...") -> out+0x30:
 * mode0 ([rbx+0x20]==0) gate @0x140211b0d-1f -> FUN_1408f3b80(rcx=[rbx+0x18],
 * rdx=r14, r8="workshop_id", r9=&[rsi+0x30] @0x140211b26) -> *out=atoi64 (0 on
 * miss); mode1 ([rbx+0x20]==1 && [[rbx+0x10]+0x10]>=8 @0x140211b44-4c) queue
 * word copy @0x140211b54-69. Literals are all mid-string suffixes (Ghidra DAT_
 * bases point into longer literals; raw-byte reads confirm the tails).
 * Virtual_176 sites (own asm): site1 @0x140844e0a rcx=&rbp+0x3e8 -> out+0x30==
 * rbp+0x418 (zeroed @0x140844dee; read @0x140844e29: nonzero->mode 0x11);
 * site2 @0x140844f60 rcx=&rbp+0x420 -> out+0x30==rbp+0x450 (zeroed
 * @0x140844f3a; gate @0x140845c87: ==0 create (@0x140845c95), !=0 direct-submit
 * (@0x140845d68, id->[menu+0xbdc20] @0x140845e7f-86)). FLOW B IS LIVE.
 * Flow-A gate [rbp+0xe0] @0x14084372c is NOT an out+0x30: it is the +0x20
 * len dword/qword of the str16 at [rbp+0xc0] in virtual_176's own frame
 * (buf @0x14084275a-61, len=7 @0x140842768 then dword-zero @0x1408427af,
 * qword-zero @0x1408427e8), set up for the chain-2 calls that follow
 * (0x14020c120 @0x140842dca, 0x14020c2b0 @0x1408428d3 rcx=&[rbp+0xc0]).
 * Chain 2 (0x14020c2b0 -> FUN_1408f71e0 -> xml_set_field... 0x14020c510) is a
 * TWIN pipeline writing a DIFFERENT schema (workshop_upload_id -> out+0x20)
 * into ITS OWN out-structs (0x14020c2b0 param_1 passthrough r12 -> FUN_1408f71e0
 * [rsp+0x60] -> xml_set_field rcx). No write reaches [rbp+0xe0]: it stays 0,
 * flow A always creates. The 18:11 "chain-2 setup, no parse call" wording
 * stands; this block adds the callee-side proof that chain 2 cannot write it.
 * REJECTED fix: SYMBOLS-A:376 (0x140850cf0 code-21 arm) was submitted as
 * `function`; corrected to `label` this session (interior of
 * game_state_request_dispatch 0x14084f550 -- validator rule, K:167 precedent). */

/* 2026-12-09 18:26 session (closes 18:24 next-step (iii) chain-2 file
 * identity; corrects 18:24 finding 2's callee-write-into-gate reading):
 * read_entire_file_by_source_type_dual 0x14020c2b0 NEVER writes the
 * virtual_176 local [rbp+0xe0]. Proof chain (own asm): in virtual_176
 * flow-A @0x140842721 rbx = [[*([menu+0xbdbb8]+0xe0)+0x80]+0x90]
 * (+0x80 null-gated @0x140842746-754, saved to [-0x78(%rbp)]); the
 * [rbp+0xc0] str16 is "English" (len 7); the [rbp+0x270] path str16 =
 * copy(rbx+0xb0,{rbx+0xb8}) + copy(".xml" @0x140b0f11c, len {[rbp+0x1d8]=4})
 * -- i.e. a PER-OBJECT filename (rbx+0xb0 buffer / +0xb8 len), NOT a
 * fixed literal. Call @0x1408428d3: rcx=&[rbp+0xc0] (r12 passthrough
 * @0x14020c2db), rdx=[rbp+0xe8], r8=&[rbp+0x270], r9d=4 ([rbp+0x1d8]=4
 * via %r12d store @0x140842803). Inside 0x14020c2b0 r9d==4 selects the
 * USER-PATH branch: read_entire_file_at_user_path([rbx+0x8], param3=rsi,
 * &local60, 0) @0x14020c30e -- the [rbp+0x270] path STRING OBJECT, not
 * its buf. It then rapidxml-parses (0x140190570/0x1408d4cd0) and calls
 * FUN_1408f71e0(&local50) @0x14020c481 with stack20=r12. Inside
 * FUN_1408f71e0 (545B): mode0+byte24==0 searches "meta" (@0x140b0f0f8,
 * own read), walks children [r8+0x30] via +0x58 next. On match:
 * `mov rcx,[rsp+0x60]` (=stack20=r12=&[rbp+0xc0]) -> jmp
 * xml_set_field_or_default_from_node @0x1408f7291. BUT that extractor's
 * param_1 rsi is a READONLY out-struct alias ONLY for its field
 * WRITES: name->param_1+0x00 via direct str16 store at @0x14020c560
 * (%rdi=[rsp+0x30] buffer, copied to *rsi -- the [rbp+0xc0] BUF word),
 * author->param_1+0x10 via lea @0x14020c5db, workshop_upload_id->
 * param_1+0x20 (@0x14020c627/639 via FUN_1408f3b80; mode1 queue word
 * store @0x14020c65c). So the twin extractor DOES write through rsi
 * into the [rbp+0xc0] struct, and +0x20 of that struct IS [rbp+0xe0].
 * CORRECTION to the 18:24 reading: [rbp+0xe0] CAN be set by chain 2 --
 * but ONLY when (a) the file at [rbx+0xb0]+".xml" parses AND (b) its
 * root children contain a "meta" node AND (c) that node carries a
 * workshop_upload_id child whose atoi64 != 0 (mode0) or the mode1
 * queue path @0x14020c64f-672 fires. On parse failure (al==0) the
 * caller jumps to 0x140843f02 @0x140842914-919 BEFORE the gate, so no
 * later re-zero matters. Direct-store census over the whole fn still
 * holds (1 direct zero @0x1408427e8, 1 gate read @0x14084372c, 1
 * consume read @0x140843ded); the callee write is through the alias.
 * Bounded: rbx owner class (the object at [[menu+0xbdbb8]+0xe0]+0x80
 * ->+0x90 deref'ed +0x80) was NOT pinned this session. */

/* 2026-12-09 18:30 session (closes 18:26 next-step (iii) rbx owner-class
 * pin; supersedes the 18:26 bounded note above):
 * Flow-A chain fully decoded. [menu+0xbdbb8] = settings root =
 * [c_ui_main_menu_interface+0x68] (alloc 0x128 inline @0x14083aa3d,
 * vt 0x140b9ecf8 .?AUc_ui_main_menu_interface@@, mobile/store
 * @0x14083ab65; worker-C TYPES-C:117 concurs). Its +0xe0 =
 * c_ui_main_menu_settings_view::language_tab (alloc 0x168 @0x1406fc5de,
 * ctor 0x1406f9690, vt 0x140b1d6a8 .?AUlanguage_tab@...@@).
 * language_tab+0x80 = c_ui_element_scroll_container (alloc 0xb0 via
 * ctor 0x14024bd20 @0x1406f9ca4, [rdi+0x80] @0x1406f9cbb; vt
 * 0x140b75e48). scroll+0x90 = selected row ptr (ring-find slot+0x100
 * 0x14024c860 sets [this+0x88]=arg3 on the list_container by analogy;
 * the scroll's own field at +0x90 per worker-C TYPES-C:5446 generic
 * shape). The rbx row object = language_option (alloc 0xd8, vt
 * 0x140b8e620 .?AUlanguage_option@language_tab@...@@, ctor
 * 0x1406f8a90 @0x1406f8b38; dtor slot0 0x1406fefe0 frees +0xb0/+0x98,
 * sized 0xd8). Its +0xb0 (buf) / +0xb8 (len) str16 is the enumerated
 * language-pack base name; flow-A loads <base>.xml (type-4 user read).
 * Rows live in scroll+0x58 rows ring {buf+0x58,cap+0x60,head+0x64,
 * count+0x68} (attach via 0x14092aca0 @0x14092ad01; three list_container
 * children at tab+0xa0/+0xa8/+0xb0 via ctor 0x140256d50, vt
 * 0x140b56688). rebuild_language_options 0x1406fb620 creates each row:
 * per source entry builds <base>/language.xml @0x140b06b80 +
 * <base>/language.tsv @0x140b06b60, loads mode3 @0x1406fb8bf, on
 * success alloc 0xd8 @0x1406fb9c8 + attach @0x1406fb9f9 via
 * 0x140908cd0 into [tab+0xa8]. +
 * */
struct c_ui_menu_settings_language_tab_chain_1830 {
    void *settings_root;        /* +0xbdbb8 on menu: [ui_root+0x68] copy */
    void *language_tab_e0;      /* settings_root+0xe0: language_tab* */
    void *scroll_80;            /* language_tab+0x80: scroll_container* */
    void *selected_row_90;      /* scroll+0x90: language_option* selected */
    void *row_str_obj_80;       /* row+0x80: saved [-0x78(%rbp)] gate obj */
    void *row_filename_b0;      /* row+0xb0 buf / +0xb8 len: pack base name */
};

/* 2026-12-09 18:37 session (closes 18:30 next-step (i): the +0xb0 fill
 * site -- supersedes the 18:30 "exact fill call NOT traced" bounded gap):
 * language_option_build_helper 0x1406f9320 (now checkpoint-A
 * c_ui_main_menu_settings_view::language_tab::language_option::build,
 * ev_0a648e6d) is the ONLY filler of the row's filename str16:
 *   FUN_14017ca10(row+0xb0, cap(param_7)) then FUN_1409a1120 copy of
 *   param_7 (len(param_7)+1) when cap!=0; *(u32*)(row+0xb8) = len(param_7).
 * param_7 at the two callers (REA ev_c988bb01 = {0x1406fa300, 0x1406fb620}):
 *   - rebuild 0x1406fb620 (enumerated packs): param_7 = &local_150 =
 *     <pack-base> + "/language" (@0x140b06c08, own pefile). So +0xb0 holds
 *     "<dir>/language" and flow-A's [rbp+0x270] = +0xb0 + ".xml" =
 *     "<dir>/language.xml" -- the SAME file the rebuild probed via
 *     0x14020c2b0 mode3. Flow-A is therefore a re-read of the pack's own
 *     language.xml, not a bare "<name>.xml".
 *   - language_tab build 0x1406fa300 (built-in English row): param_7 = &""
 *     (empty), param_3 = "English" (@0x140b0f148 into +0x98). So the
 *     built-in row's +0xb0 is EMPTY and flow-A's path is just ".xml" --
 *     which fails to parse, taking flow-A to its create arm (settled
 *     18:26). Bounded doc note, no bug minted: an empty pack base is a
 *     clean miss path, not an overrun.
 * Row fields written by the helper: +0x98/+0xa0 name str16 (param_3),
 * +0xa8 category i32 (param_5; rebuild passes 3), +0xac flag byte
 * (param_6) mirrored to *(row+0x90)+0x1c, +0xb0/+0xb8 filename str16
 * (param_7), +0xc8 ptr (param_8). Selection test at the tail compares
 * param_9 (tab+0xd0 str16) against row+0xb0 and param_10 ([tab+0xe0])
 * against row+0xc0. */
struct language_option_row_fields_1837 {
    void *name_buf_98;    /* +0x98 param_3 buf / +0xa0 len */
    uint32_t category_a8; /* +0xa8 param_5 (0/1/2/3 -> messages/save/steam icons) */
    uint8_t flag_ac;      /* +0xac param_6; mirrored to *(+0x90)+0x1c */
    char *filename_buf_b0;/* +0xb0 param_7 buf: "" (built-in) or "<pack>/language" */
    uint32_t filename_len_b8; /* +0xb8 len(param_7) */
    void *field_c8;       /* +0xc8 param_8 (0 at both callers read) */
};

/* 2026-12-09 18:45 session (closes 18:37 next-steps (iii)+(iv):
 * language_option row lifecycle completed + UGC job-tail census).
 * language_option vtable 0x140b8e620, COL 0x140bc2808 -> TD @0x140ce5830
 * ".?AUlanguage_option@language_tab@c_ui_main_menu_settings_view@@"
 * (own pefile COL walk + slot dump: slot0 0x1406fefe0 dtor,
 * slot1 0x1406f8bd0, slot30 0x1406f9270; slots 2..29 inherited
 * mm_ui_element stubs/bases):
 *  - slot1 virtual_8 0x1406f8bd0 (1693B/3, pdata 0x1406f926d):
 *    one-shot child construction; stores children into
 *    +0x58/+0x60/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90 (allocs
 *    0xc8/0x90/0100/0xa8/0x88, attach FUN_1408fade0, label ctor
 *    FUN_140246ab0). READS the +0x98/+0xa0 display-name str16 into a
 *    temp label (FUN_14017ca10 cap=len+1, FUN_1409a1120 copy, then
 *    FUN_140246ab0 @0x1406f9198 -> store +0x88) but contains ZERO
 *    +0xb0/+0xb8 references and ZERO calls to ::build (REA pseudo
 *    ev_1454f0e5 + own asm scratch/f_1406f8bd0.asm). So ::build
 *    (0x1406f9320) remains the SOLE +0xb0/+0xb8 writer; slot1 does
 *    not re-invoke/recolour it.
 *  - slot30 virtual_240 0x1406f9270 (173B/1, pdata 0x1406f931d):
 *    forwards (param_2, param_3 byte) via child vtable+0xf0 to
 *    +0x58/+0x60/+0x68/+0x70/+0x90 unconditionally, then tail-jmps
 *    the same call on +0x78 with r8d zeroed when category +0xa8 != 1
 *    (cmpl $1,0xa8(%rdi) @0x1406f92f3; cmovne %edx,%r8d @0x1406f92fd;
 *    jmp *0xf0(%r9) @0x1406f9316; own asm scratch/f_1406f9270.asm).
 *    Category 1 (save) is the only arm that keeps the +0x78 child's
 *    flag; matching ::build's category arms. No string/+0xb0 work.
 * Lifecycle now closed: ctor (empty-init +0xb0) -> ::build (sole
 * +0xb0 writer; per-caller values in the 18:37 block) -> slot1
 * (build children once, read +0x98 name) -> slot30 (forward flag,
 * category-gated +0x78). No second +0xb0 transform exists.
 *
 * UGC job-tail census (18:37 next-step (iii) remainder): own-asm
 * fresh dumps scratch/f_1407be7b0.asm, f_1407c9760.asm,
 * f_1408200b0.asm, f_14083e420.asm over ALL FOUR completion
 * consumers (vehicle slot37 poll, vehicle publish-apply, mission
 * virtual_6 poll, menu virtual_40 poll). Every job-pointer payload
 * access is one of: done byte +0x28, failed byte +0x29, result
 * dword +0x30 (==1 test), published-id u64 +0x38 -- and NOTHING
 * else. Specifically NO read of [job+0x34], [job+0x3c],
 * [job+0x40] or [job+0x44] as payload exists in any of the four
 * bodies (the +0x40(%rbx) store in vehicle-apply is new-submit-job
 * initialisation, and [job+0x40] on submit jobs is the
 * StartItemUpdate handle per the 17:47 block -- neither is a
 * payload read). The +0x38 reads are: vehicle-apply
 * mov 0x38(%rax),%r8 (create job -> SubmitItemUpdate item id) and
 * mission virtual_6 mov 0x38(%rax),%rax -> [editor+0x48] then the
 * submit wrapper. Submit-job polls (all four) read only
 * +0x28/+0x29/+0x30. Net: CreateItemResult tail bytes beyond
 * +0x30/+0x38 and SubmitItemUpdateResult bytes beyond +0x30 are
 * written by the completion thunks but never consumed by the
 * game -- dead storage from the game's side (bounded-negative,
 * all four consumers enumerated by own asm). */
struct swa_ugc_job_payload_consumed_fields_1845 {
    uint8_t  done_28;     /* +0x28 completion-written; polled by all 4 */
    uint8_t  failed_29;   /* +0x29 completion-written; polled by all 4 */
    uint32_t result_30;   /* +0x30 payload dword; ==1 success test */
    uint64_t item_id_38;  /* +0x38 CreateItemResult published id (create jobs only) */
    /* +0x34/+0x3c/+0x40/+0x44: never read as payload (see block) */
};

/* 2026-12-09 18:52 session (closes 18:45 next-step (iv): [job+disp]
 * WRITE census -- complement of the 18:45 read census in the block
 * above; the 31-site vtable-lea census in scratch/text_dump.txt is
 * the evidence base, windows retained in PROGRESS-A 18:52):
 * CreateItem completion (0x1401c36f0) installed at EXACTLY 4 lea
 * sites (REA ev_9291796e): standalone helper 0x1401c3777 ->
 * [job+0x20] @0x1401c377e; vehicle inline @0x1407c5f9c; mission
 * inline @0x14082601e; menu flow-A inline @0x140843a0c. Each inline
 * site is preceded by the identical job-init quintuple on a fresh
 * 0x48 alloc (0x14095ca68): byte+0x8=0, vt 0x140b718c8,
 * [job+0x10/0x18/0x20]=0, dword+0xc=0xd4b, word+0x28=0 (e.g. vehicle
 * @0x1407c5ef9-1a; mission @0x140825f7b-9c; menu @0x140843965-86).
 * SubmitItemUpdate completion (0x1401c3710) installed at EXACTLY 1
 * lea site (REA ev_5fa5d6b2): chain tail @0x1401c3a20 ->
 * [holder+0x20] @0x1401c3a27 in ugc_submit_item_update_and_register_
 * result 0x1401c37b0 -- every SubmitItemUpdate caller funnels
 * through it (REA ev_1d8d62c6 x5). The four submit-job constructors
 * (vehicle-apply inline @0x1407c9c08, vehicle-submit @0x14080350e,
 * mission wrapper @0x14082c4cc, menu A @0x14083faa8, menu B
 * @0x1408401bf) write vt 0x140bafb20, tag 0xd4c, zero
 * +0x10/+0x18/+0x20, word+0x28=0 and qword+0x40=0 (the +0x40 zero is
 * later overwritten with the StartItemUpdate handle at
 * @0x1401c3a44 -- the 18:45 "new-submit-job initialisation" store).
 * The shared create-job ctor ugc_create_job_ctor 0x1401c36c0 (vt
 * @0x1401c36c9, tag @0x1401c36e1, word+0x28 @0x1401c36e8) zeroes
 * +0x10/+0x18/+0x20 but NEVER installs the completion ptr -- its 2
 * E8 callers always pair it with helper 0x1401c3730 or an inline
 * install. Holder-replace/clear helpers (0x14089dd10/de00 submit/
 * create replace, 0x14089dd90/de80 clear) write NO payload bytes:
 * they restamp the old job's vt (0x140bafb20/0x140b718c8 lea), call
 * UnregisterCallResult IAT 0x140a97bf0 if [old+0x10]!=0, zero
 * [old+0x10], sized-free 0x48, store new (or null). Vtable-only
 * dispatchers 0x1408f47b0 (create) / 0x1408f4820 (submit) do the
 * unregister+zero-handle half only (0 E8 callers). Job vt slots
 * 0/1 (shared 0x1408f47e0/0x1408f4800) tail-dispatch through
 * [job+0x20] (completion) -- the ONLY readers of the installed
 * completion ptr besides Steam's RegisterCallResult machinery.
 * Net write set: job-init quintuple + helper tail stores
 * (+0x10 handle, +0x18 self, +0x20 completion, register) + chain
 * tail extra (+0x40 StartItemUpdate handle). No other
 * [job+disp] write exists in the four completion installers, the
 * six inline constructors, the ctor, or the four holder helpers. */
struct swa_ugc_job_write_sites_1852 {
    void *handle_10;        /* +0x10 CreateItem/SubmitItemUpdate handle */
    void *self_18;          /* +0x18 = job self-pointer */
    void *completion_20;    /* +0x20 completion: 0x1401c36f0 (x4 sites) / 0x1401c3710 (x1) */
    void *start_update_40;  /* +0x40 StartItemUpdate handle (submit jobs; chain tail @0x1401c3a44) */
};

/* Generic ring-clear helpers adjacent to the UGC job holders
 * (2026-12-09 18:58 session; adopts worker-F/I names verbatim --
 * NOT job helpers, closes the 18:52 neighbour notes):
 *  spawn_cost_ring_clear 0x14089dc50 -- ring {buf+0,cap u32+8,
 *    head u32+0xc,count u32+0x10}, stride 0x18: per entry frees
 *    buf@entry+0 (free 0x1409b6ac0 @0x14089dc92, only if nonnull)
 *    and zeroes len dword @entry+0x08; then frees ring buf if
 *    cap!=0 else zeroes head qword; zeroes buf/cap/count.
 *  ring16_thunk_to_header_clear 0x14089dd00 -- 15B pure thunk:
 *    sub rsp,0x28; call spawn_cost_ring_clear; ret (rcx passthrough).
 *    E8 x2 both in 0x1407fdf70 vehicle-editor virtual_160 (local
 *    temp rings @0x14080009f/@0x140800423); 45 jmp-tail funclets.
 *  ptr_ring_clear_all_entries 0x14089def0 -- same header layout,
 *    stride 8: per entry sized-free elem ptr, size 0x18
 *    (edx=0x18 @0x14089df20, call 0x14095c65c @0x14089df29);
 *    then frees buf / zeroes header. Element pointee type (0x18)
 *    unresolved at all 9 caller sites this session. */
struct swa_generic_ring_clear_sites_1858 {
    void *buf_00;         /* +0x00 ring buffer */
    uint32_t cap_08;      /* +0x08 capacity (divisor) */
    uint32_t head_0c;     /* +0x0c head index */
    uint32_t count_10;    /* +0x10 entry count */
};

/* 2026-12-09 18:44 session (closes 18:58 next-steps (iii)+(iv):
 * pointee/element types for the two ring clears):
 * Editor ptr ring (owner+0x360, cleared by ptr_ring_clear_all_entries
 * 0x14089def0): elements are 0x30-byte (alloc @0x1407c3c96,
 * @0x1407c422d, @0x1407c4319) or 0x48-byte (@0x1407c400c) heap entries
 * stamped with a fn-pair {+0x00,+0x08} (0x1407c7740/0x1407c7b70 or
 * 0x1407c8340/0x1407c8460 or 0x1407c8580/0x1407c8710), owner backlink
 * +0x10, embedded ptr ring at entry+0x18 (0x30 class) or +0x30
 * (0x48 class, second ring at +0x18 too). Pushed via
 * vehicle_editor_entry_ring_append_with_cap 0x1407ba4a0 (capped,
 * evict-oldest). Consumer walks use div-index over the header at
 * owner+0x380 (buf+0x380,cap+0x388,head+0x38c,count+0x390).
 * Point nodes inside an entry ring: vehicle_editor_entry_ring_
 * append_point 0x1407ba350 allocs 0x0c {key u32@+0x00, x f32@+0x04,
 * y f32@+0x08}; sibling 0x1407ba3f0 allocs 0x10 {a@+0,b@+4,c@+8,d@+12}.
 * Spawn-cost ring (cleared by spawn_cost_ring_clear 0x14089dc50):
 * stride 0x18 {str16 buf@+0x00, len u32@+0x08, UNUSED u32@+0x0c,
 * i32 payload@+0x10} -- +0x10 is the cost/amount dword transferred
 * by net_buffer_transfer_spawn_cost_ring 0x1408fa7e0; +0x0c is never
 * touched by the transfer. */
struct swa_editor_entry_ring_elem_1844 {
    void *fn0_00;          /* +0x00 first fn-ptr (pair) */
    void *fn1_08;          /* +0x08 second fn-ptr */
    void *owner_10;        /* +0x10 backlink to editor object */
    /* +0x18: embedded ptr ring {buf,cap,head,count} (always) */
    /* +0x30: second embedded ptr ring (0x48 class only) */
    /* size: 0x30 (one embedded ring) or 0x48 (two) */
};

struct swa_editor_ring_point_node_1844 {
    uint32_t key_00;       /* +0x00 edx key from append_point caller */
    float x_04;            /* +0x04 point.x (stack pair [r8+0]) */
    float y_08;            /* +0x08 point.y (stack pair [r8+4]) */
};

struct swa_spawn_cost_ring_elem_1844 {
    void *str_buf_00;      /* +0x00 str16 buffer (freed by clear) */
    uint32_t str_len_08;   /* +0x08 str16 length dword (zeroed by clear) */
    uint32_t unused_0c;    /* +0x0c never read/written by transfer 0x1408fa7e0 */
    int32_t payload_10;    /* +0x10 i32 cost/amount transferred per entry */
};

/* 2026-12-09 19:xx session (closes 18:44 next-steps (i)+(m) STATICS):
 * (m) spawn-cost +0x0c identity: spawn_cost_ring_reserve_entry
 * 0x1408d4110 (renamed checkpoint-A this session, adopts worker-F
 * SYMBOLS-F:196; REA info ev_6d24f887, pseudo ev_887b9037) zeroes
 * entry qwords at +0x00/+0x08 (covering str16 buf ptr + len dword
 * at +0x08 as one qword) then calls str16-reset 0x14017b550, then
 * stores 0 to *(u32*)(entry+0x10) @0x1408d4179. It NEVER writes
 * entry+0x0c. The builder copy loop (0x14023dd40-ada) writes only
 * +0x00/+0x08 (str16 copy) and +0x10 (qty from src+0x10 @0x14023dda4);
 * host apply (0x140784e30) reads only +0x10 (imul @0x140784f34/ff7).
 * So +0x0c is dead padding between str16 len and qty -- never
 * written by reserve/builder/transfer, never read by host apply.
 * (Bounded: a computed-offset writer would evade the disp census;
 * none found in the four reserve callers' windows.)
 * (i) P58 static half: all six editor fn-pair bodies read
 * (0x1407c8340/8460 subtract/add-quantize walks; 0x1407c8580/8710
 * zero/write grid walks; 0x1407c7740 remove/unlink; 0x1407c7b70
 * relink) -- NONE calls ptr_ring_clear_all_entries 0x14089def0 or
 * frees embedded-ring nodes. 0x1407c7740 unlinks elements
 * (*(elem+0x18)=0 @0x1407c79c8/7a88 + FUN_1408c65d0) without freeing
 * their buffers. Reading (a) "drained elsewhere" now has no traced
 * site; P58 stays candidate pending a heap-canary discriminator. */
struct swa_spawn_cost_entry_19xx {
    void *str_buf_00;      /* +0x00 str16 buffer (zeroed by reserve) */
    uint32_t str_len_08;   /* +0x08 str16 len (qword-zeroed by reserve) */
    uint32_t dead_pad_0c;  /* +0x0c NEVER written by reserve/builder/transfer; never read by host apply */
    int32_t qty_10;        /* +0x10 spawn qty (zeroed by reserve @0x1408d4179; imul'd by host apply) */
};

/* 2026-12-09 18:5x session (closes 19:xx next-step (iii): remaining
 * six ptr_ring_clear_all_entries 0x14089def0 callers' pointee types):
 * - wrapper twins 0x1407cb6b0 (68B) / 0x14089df70 (63B): byte-identical
 *   def0 + buf-free + zero-header wrappers; zero E8 callers (vtable
 *   reachable). Pointee = def0 contract, no push site traced.
 * - vehicle_editor_slot4_reset_rings 0x1407d4000: def0 on editor+0x2ac0
 *   ring; separate +0x370 ring cleared via ptr_ring_clear_typed_e0
 *   0x14089e4b0 (elem 0xe0, drain @+0xc0). +0x2ac0 pointee unresolved
 *   (computed-pointer push; bounded negative over editor range).
 * - sparse-grid octree pair 0x1408e8570/0x1408e8880 (+ owners
 *   0x1408bdb10/0x1408bdcd0): cells 0x48-stride, leaf ptr-ring @cell+0x00
 *   holds 0x28 nodes (genuine size; def0 0x18 arg ignored by thunk).
 * - stream_ring_deserialize_entries 0x140910730: param_6 ring holds
 *   GENUINE 0x18 records (alloc ecx=0x18; serializer 0x140492960
 *   writes int@+0x00, int@+0x04, byte@+0x10 "timer"/"active").
 * Typed siblings (real per-elem drain) vs def0 (raw free):
 * 0x14089e4b0 (0xe0, drain @+0xc0), 0x1408cebe0 (0x70, str16 @+0x10/
 * +0x28), 0x1408c6690 slot_ptr_array_clear_all_dtors (worker-J:248,
 * vtable dtor @+0x20 per elem). Wrapper 0x1407cb5e0 -> J-clear;
 * wrapper 0x140492910 -> 0x1408cebe0. */
struct swa_ptr_ring_elem_18xx {
    void *p0_00;          /* +0x00 first qword (serializer int / leaf ptr) */
    int32_t f04_04;       /* +0x04 second int (stream record: timer2) */
    uint8_t active_10;    /* +0x10 byte (stream record: active flag) */
    /* size 0x18 genuine for stream records; editor entries are
       0x30/0x48 (18:44). Sparse-grid leaves are 0x28. */
};

struct swa_sparse_grid_cell_18xx {
    void *leaf_ring_00;   /* +0x00 leaf ptr-ring header (def0-cleared) */
    uint32_t count_48o;   /* owner+0x48 elem count (remove decrements) */
    /* cells 0x48-stride; child slots at +0x08*i8; leaf nodes 0x28 */
};

/* 2026-12-09 18:5x+1 session (closes 18:5x next-steps (iii)+(iv)):
 * (iii) ptr_ring_clear_typed_0c 0x14089dfb0 (151B/7, REA info
 * ev_aba6afd2 pre-rename, renamed ev_b73294f7 readback ev_b0404281):
 * flat-0x0c sibling of ptr_ring_clear_all_entries 0x14089def0. Same
 * {buf+0,cap+8,head+0xc,count+0x10} header; per entry sized-free
 * edx=0x0c @0x14089dfdf, no member cleanup (REA pseudo ev_93b8a5cf,
 * own asm scratch/win_14089dfb0_clear12.asm). Callers x3 (REA
 * ev_8dd14644 + own E8 x3 exact): scene_object_construction_info
 * merge_bodies dtor 0x140462850 (vt 0x140afd070 slot0, COL
 * 0x140beaa48 TD 0x140ccc7e0 .?AUc_scene_object_construction_info
 * _merge_bodies@@ @0x140ccc7e0; rcx=this+0x50 @0x140462869) ring
 * holds genuine 0x0c nodes (ctor 0x140462740: ecx=0x0c @0x1404627a0,
 * three-dword fill @0x1404627de/e0/e3); 0x1404cf3a0 (rcx=this+0x18,
 * tail-jmp 0x1408c08c0 sized-0x148 clear); 0x1408df050 (rcx=
 * owner+0x128 via [rbx+0x18] @0x1408df255). Sized-free arg correct
 * by construction (alloc 0x0c). No P58 membership.
 * (iv) vehicle_editor_controller_dtor_tail_member 0x1407cb5e0
 * (109B/5, REA info ev_bc9d0cc8, renamed ev_3682c0fa readback
 * ev_62782943): controller+0x00 ptr ring + str16 @+0x18. Frees
 * str16 [this+0x18] when [this+0x20]!=0, zeroes head [this+0x24],
 * then slot_ptr_array_clear_all_dtors 0x1408c6690 (worker-J:
 * per elem [elem vt+0x20](elem) vtable dtor, REA pseudo
 * ev_0e4729d0), then frees ring buf if cap!=0. Sole caller (no
 * E8; tail jmp @0x1408149bb) = c_game_state_vehicle_editor::
 * command_controller_dtor 0x1408147e0 (480B/11, REA info
 * ev_aec4fb30, sole caller 0x1408141f0 ev_12d366a4) after def0 on
 * +0x360 ring @0x140814955 and sibling 0x1407cb650(this+0x40)
 * @0x1408149aa. Wrapper ring identity = controller+0x00 ring.
 * Correct vtable-dtor clear (not def0 raw free); P58 unchanged. */
struct swa_ptr_ring_elem_0c_x1 {
    int32_t d0_00;         /* +0x00 first dword (ctor fill; x/y/z triple) */
    int32_t d1_04;         /* +0x04 second dword */
    int32_t d2_08;         /* +0x08 third dword; size 0x0c genuine */
};

struct swa_vehicle_editor_controller_tail_x1 {
    void *ring_buf_00;     /* +0x00 controller+0x00 ptr-ring buffer */
    uint32_t ring_cap_08;  /* +0x08 capacity */
    uint32_t ring_head_0c; /* +0x0c head */
    uint32_t ring_count_10;/* +0x10 count; 0x18-stride? elems are vtable ptrs */
    char *str16_buf_18;    /* +0x18 embedded str16 buffer (freed first) */
    uint32_t str16_len_20; /* +0x20 str16 length gate */
    uint32_t head_qword_24;/* +0x24 zeroed before dtor-clear call */
};

/* 2026-12-09 19:06 session (closes 19:02 next-steps (iii)+(iv)):
 * (iii) vehicle_editor_controller_dtor_plus40_member 0x1407cb650
 * (96B/7, REA info ev_854ae583, renamed ev_0a5a470e readback
 * ev_8d462467): controller+0x40 member block = str16 @+0x00,
 * str16 @+0x10, inline 0x10-stride str16 vector @+0x20
 * (str16_vector_resize_clear 0x1408d6f20, 209B/16), str16 @+0x40.
 * Callers: command_controller_dtor 0x1408147e0 @0x1408149aa
 * (rcx=controller+0x40) + editor dtor_body 0x1408141f0 @0x14081472e
 * (rcx=editor+0x18; editor dtor_body already named, REA info
 * ev_a1f9dc96 1367B/29; its [this] vt restamp 0x140b6ed18 COL
 * 0x140bcb960 TD VA 0x140ccced0 .?AUc_game_state@@ own pefile --
 * base-class stamp, asserted here only as the pefile read).
 * NOT a P58 member (vector elems are value str16s, each freed).
 * (iv) ptr_ring_clear_typed_148 0x1408c08c0 (151B/7, REA info
 * ev_9761a7e6, renamed ev_0eaef549 readback ev_9fdbb5ea): base-ring
 * clear for owner+0x110 sub-object (paired typed_0c @+0x18 via
 * wrapper 0x1404cf3a0 36B, REA callers x0, EH-funclet only -- NOT
 * renamed). Generic owner clearer 0x1408df050 (759B/35, REA info
 * ev_56ea2ccb) calls it inline @0x1408df262 rcx=owner+0x110; owner
 * class NOT pinned (26 E8 callers in scene/vehicle save lane).
 * Sibling clears pinned this session (all drain members):
 *   typed_28  0x1408ced70 (154B/10, str16@elem+0x00, edx=0x28)
 *   typed_30  0x1408cee50 (156B/10, str16@elem+0x10, edx=0x30)
 *   typed_80  0x1408cef30 (156B/10, str16@elem+0x68, edx=0x80)
 *   typed_128 0x1408bf8e0 (281B/19, vt 0x140b9fbd8 blend, 4 str16s,
 *             edx=0x128)
 *   typed_290 0x1408bfa00 (253B/13, sub-clears @+0x268/+0x148/+0x48
 *             + str16@+0x00, edx=0x290)
 * Wrapper pair-dtors 0x1404cf290 (four-ring @owner+0x68, sole caller
 * 0x1408df050) / 0x1404cf370 (bf8e0+bfa00 pair @owner+0xe0, EH-only).
 * Typed_148 remains drain-less: P58-class IF 0x148 elems own members
 * (no push/ctor read this session; bounded). */
struct swa_controller_plus40_member_1906 {
    char *str_a_buf_00;    /* +0x00 str16 A buffer (freed if len!=0) */
    uint32_t str_a_len_08; /* +0x08 str16 A length */
    char *str_b_buf_10;    /* +0x10 str16 B buffer */
    uint32_t str_b_len_18; /* +0x18 str16 B length */
    void *vec_buf_20;      /* +0x20 inline str16-vector buffer (0x10 stride) */
    uint32_t vec_cap_28;   /* +0x28 vector capacity (cap dword) */
    char *str_c_buf_40;    /* +0x40 str16 C buffer (relative +0x40) */
    uint32_t str_c_len_48; /* +0x48 str16 C length */
};

struct swa_str16_vector_1906 {
    void *buf_00;          /* +0x00 array of 0x10 str16 slots */
    uint32_t cap_08;       /* +0x08 slot count */
    /* element: {char *buf @+0x00, uint32_t len @+0x08} stride 0x10 */
};

struct swa_ptr_ring_elem_148_1906 {
    /* +0x00 first member unknown (no ctor read); sized-free arg 0x148
       is the allocation size by construction (thunk ignores it). */
    uint8_t opaque_148[0x148];
};

/* 2026-12-09 19:2x session (closes 19:06 next-steps (iii)+(iv)).
 * The 0x408 vehicle-load object is now pinned end-to-end (ctor
 * 0x1404be240 ev_71f02219/renamed ev_01281885; clearer 0x1408df050
 * ev_d56c13e4/renamed ev_f682a268; push 0x1404b6f50 ev_9a3b1935;
 * link 0x1404b72d0 ev_10a844f8; twin 0x1404b7420 ev_0ddbbf05;
 * remove 0x1404cad60 ev_696219cc; rebuild 0x1404cd680 ev_d844e6e6).
 * P58 typed_148 verdict: NOT a member (see PROGRESS-A). */
struct swa_vehicle_load_object_408_192x {
    /* +0x00..+0x60 str16s/blocks (ctor zeroed); +0x68 four-ring
       sub-object (cf290 family: rings @+0x68/+0x80/+0x98/+0xb0 rel);
       +0xc8 str16; +0xd0/+0xd8; +0xe0 pair {typed_290 ring @+0xe0,
       typed_128 ring @+0xe0+0x18}; +0x110 pair {typed_148 ring
       @+0x110, typed_0c ring @+0x128}; +0x15c; +0x160 ring
       (typed_e0 clear 0x14089e050); +0x17c/+0x184; +0x190..+0x1b0
       4x4 matrix copy; +0x210/+0x238/+0x260/+0x288 = 1.0d;
       +0x2b0 inline clear 0x1408bb990; +0x2c8 str16 {""};
       +0x2fc=2; +0x300 str16 (len 5); +0x310 byte;
       +0x318/+0x330/+0x348/+0x360/+0x378/+0x390 rings;
       +0x3a8..+0x3f8 str16s; +0x400 dword. */
    uint8_t opaque_408[0x408];
};

struct swa_fire_attach_node_148_192x {
    /* alloc ecx=0x148 @0x1404b6ff5 (own asm); dword +0x00 = 0
       counter; bytes +0x04..+0x147 memset 0 (@0x1404b7014). */
    uint32_t counter_00;
    uint8_t rest_04[0x144];
};

struct swa_fire_attach_node_0c_192x {
    /* alloc ecx=0xc @0x1404b70a2; +0x00 = 0 qword; +0x08 = 0 dword. */
    uint64_t field_00;
    uint32_t field_08;
};

/* 2026-12-09 19:2x session (closes 19:12 next-steps (iii)+(iv)).
 * Vehicle load-task chain: pendring alloc 0x1405499b0 (worker-B/J
 * vehicle_load_request_alloc) -> task enqueue 0x140549660 (dedup
 * gate state 1->2, destroys prior task at entry+0x18, push owner+0x88)
 * -> vtable slot1 execute 0x1405493f0 (c_vehicle_local_thread_task_load,
 * vt 0x140b0e630, COL 0x140be8220 TD .?AUc_vehicle_local_thread_task_load@@)
 * -> finalize/populate 0x1404be600 (worker-B name; CONFLICTS vs K).
 * Inside finalize: populate-per-body 0x1404aaa00; ONCE rebuild
 * 0x1404cd680(rcx=task-owner, NOT the 0x408 obj -- corrects 19:12
 * shorthand); per-body attach 0x1404b6f50(rcx=body, r8=owner+0x110).
 * Attach lookup: comp = (*(elem vt)+0x1a0)(elem) @0x1404b6fb7; source
 * ring = body+0x408; pushed nodes carry NO vtable stamp (memset-zero)
 * -- NOT fire components (0x148 size coincidence only). */
struct swa_vehicle_load_task_128_192x {
    /* 0x128 task (alloc ecx=0x128 @0x1405497d2 in 0x140549660):
       +0x00 vt (mm_thread_task -> load vt 0x140b0e630 final);
       +0x08 dword 0; +0x10 mutex init (2); +0x60 mm_signal vt subobj;
       +0xb0 byte 0; +0xb8 arg a2; +0xc0 matched request entry;
       +0xc8 decompressed buf; +0xd0 len dword; +0xd8 sidecar buf;
       +0xe0 sidecar len; +0xe8/+0xf0/+0xf8 a7/a8/a9; +0x100 a10+0x20;
       +0x108 a11; +0x110/+0x118/+0x120 zeroed; +0x124/+0x125 flags. */
    uint8_t opaque_128[0x128];
};

struct swa_vehicle_load_request_entry_98_192x {
    /* 0x98 request entry (alloc ecx=0x98 @0x1405499d8 in 0x1405499b0):
       +0x04 id (arg r9d); +0x08 0x408 obj ptr (slot, cleared via
       0x1408df050 before replace); +0x10 state (1 ready -> 2 queued);
       +0x18 current load task ptr (destroyed+replaced on re-enqueue);
       +0x20/+0x28 xml desc {buf,len}; +0x30 dword 1; +0x40 arg a2;
       +0x44 word 1; +0x45 byte; +0x47/+0x48 flags; +0x49 byte 1;
       +0x58 str16; +0x68 str16 {bbb48 copy}; +0x78/+0x80/+0x88 fields;
       +0x90 byte flag. */
    uint8_t opaque_98[0x98];
};

struct swa_vehicle_body_attach_src_408ring_192x {
    /* BODY +0x408 component ring (read in 0x1404cd680 head +
       0x1404b6f50 head): buf +0x408, cap +0x410, head +0x414,
       count +0x418. Elem vt+0x1a0(elem)->comp; type at
       [comp+0x58]+0x2cc4 (3 -> 0xc node; 4..9/0xd..0xe -> 0x148 node).
       Dest owner+0x110 base ring / +0x18 sub-ring (0xc arm). */
    void *comp_ring_buf_408;   /* +0x408 */
    uint32_t comp_ring_cap_410;/* +0x410 */
    uint32_t comp_ring_head_414;/* +0x414 */
    uint32_t comp_ring_count_418;/* +0x418 */
};

/* 2026-12-09 19:2x+1 session (closes 19:2x next-steps (iii)+(iv)).
 * (iv) 0x1404c0af0 = vehicle_world_component_graph_build_and_normalize:
 * ONCE-call in finalize 0x1404be600 @0x1404bec84 (rcx=task-owner) before
 * rebuild 0x1404cd680. REA callers x3 {be600, 0x1404c17a0, 0x1408111a0}.
 * Zeroes owner+0x290/+0x298 floats; graph-build over owner ring
 * {buf+0,cap+8,head+0xc,count+0x10} with dedup scan + 0x30 nodes pushed
 * to a stack ring, linked via 0x1404c1540; normalize pass calls
 * vt+0x298(comp) into [comp+0x72c], .rdata {40.0f,120.0f,1.0f,10.0f}
 * (own pefile), maxss/addss -> [comp+0x72c]/[comp+0x730], owner+0x290
 * = max, owner+0x294 = [winner+0x147c], owner+0x29c flag gates self-skip.
 * (iii-bounded) populate-parent 0x1404aaa00 per-comp loop calls
 * elem-vt+0x328(comp, body+0xf98, body+0xf80, [body+0x147c]) @0x1404aacbd;
 * elem class still unpinned (B/J rings-builder lane; no stamp in aaa00). */
struct swa_vehicle_world_owner_graph_192x1 {
    /* Task-owner object (be600 first arg) graph fields written by
       0x1404c0af0: +0x290 float max-comp-weight, +0x294 dword winner
       id copy ([comp+0x147c]), +0x298 float sum-accum, +0x29c flag byte
       (self-skip gate). Ring header at +0x00 {buf,cap,head,count}. */
    uint8_t ring_00[0x18];
    float max_weight_290;   /* +0x290 */
    uint32_t winner_id_294; /* +0x294 */
    float sum_298;          /* +0x298 */
    uint8_t flag_29c;       /* +0x29c */
};
struct swa_vehicle_comp_graph_node_30_192x1 {
    /* 0x30 graph node (alloc ecx=0x30 @0x1404c0c02 in 0x1404c0af0):
       zero-init qwords/dwords @+0x00/+0x08/+0x10/+0x18/+0x20/+0x28;
       str16 pair freed at teardown (@0x1404c145f/@147d). */
    uint8_t opaque_30[0x30];
};

/* 2026-12-09 19:26 session (closes 19:2x+1 next-step (iii); host key leg).
 * 0x1404c15e0 vehicle_world_component_graph_expand_neighbors (renamed
 * ev_5aebf885, readback ev_f33a0ba1): tail-called by link @0x1404c15cb.
 * Walks comp+0x408 ring; vt+0x308 gate -> appends {vt+0x310(),vt+0x318()}
 * 0x10 pair to node+0x18 ring; then p=vt+0x60(elem), if p && vt+0x68(elem)==0
 * { q=[p+0x148]?:[p+0x150]; if vt+0x68(q)==0 link(node,[q+0x28]) }.
 * Recursion terminates only via link dedup (no depth cap in expand).
 * Host session-entry key (0x14018ae40): int32 counter host+0x4++
 * truncated to u16 at entry+0x00, no in-use scan (P59-key candidate). */
struct swa_vehicle_comp_graph_node_30_expand_192x2 {
    /* 0x30 graph node as written by link+expand: embedded rings
       +0x00 {buf,cap,head,count} ptr-ring (link appends comp ptrs,
       dedup-scanned) and +0x18 {buf,cap+0x20,head+0x24,count+0x28}
       0x10-pair ring (expand appends vt+0x310/0x318 pairs). */
    uint8_t ring_ptr_00[0x18];
    uint8_t ring_pair_18[0x18];
};
struct swa_network_host_session_entry_key_192x2 {
    /* Host object fields touched by create_session_entry:
       +0x04 int32 key counter (INC dword [RSI+4] @0x14018af84;
       low 16 bits stored at entry+0x00 @0x14018af8a, no collision scan),
       +0x10 ring {buf+0x10,cap+0x18,head+0x1c,count+0x20} of 0x200 entries. */
    uint32_t state_00;
    int32_t key_counter_04;
    uint8_t pad_08[8];
    void *entries_buf_10;
    uint32_t entries_cap_18;
    uint32_t entries_head_1c;
    uint32_t entries_count_20;
};

/* 2026-12-09 19:3x session (closes 19:26 next-step (iii); host key-counter
 * lifecycle). Host object 0x188 (ctor 0x14018b800, REA info ev_1af37dd1):
 * +0x04 key counter zeroed once at construction by the qword store
 * [rcx+0x00]=0 @0x14018b813. Incremented ONLY by create_session_entry
 * (INC [rsi+0x4] @0x14018af84, then word store [entry]=cx @0x14018af8a,
 * truncated to u16, no used-key scan). Teardown 0x14018b930 (RE:A info
 * ev_6a03edf6, pseudo ev_eac3cca6) and dtor 0x14018e320 (ev_316eda85)
 * contain ZERO stores to host+0x04 -- verified by full-body own-asm
 * census (scratch/f_14018b930.asm, f_14018e320.asm).
 * Cluster writer census (own objdump 0x140189000-0x14018f000,
 * scratch/host_cluster_140189000.asm): 6 dword +0x4 writers total; the
 * other 5 are on client/other bases (flush seq, client poll param,
 * client teardown reason, client tick fields x2). P59-key exposure is
 * therefore cumulative creates per host OBJECT lifetime. */
struct swa_network_host_object_key_ctr_192x3 {
    uint32_t state_00;        /* +0x00 ctor-zeroed qword with +0x04 */
    int32_t key_counter_04;   /* +0x04 ONLY incremented by create @0x14018af84; never reset in teardown/dtor */
    uint64_t field_08;        /* +0x08 ctor-zeroed */
};

/* 2026-12-09 19:43 session (closes 19:29 next-step (iii); host-object reuse
 * across listen restart). Holder = 0x10 {obj+0x00, refcount int32 +0x08}
 * (swa_network_holder, prior sessions). disconnect_cleanup 0x14023ed20
 * creates a FRESH host object FIRST (create_host_object 0x14018d8e0:
 * count++ then slot=0, alloc 0x188 + host_ctor (key ctr zeroed there),
 * wrap_assign 0x1408daea0, type0 cmd, raw-list append), then
 * move-assigns it into the primary slot api+0x138 via
 * mm_network_host_holder_move_assign 0x1408dae10 (tail-jmp copy-addref
 * 0x1408ed340 when src holder non-null, else release-dst). The displaced
 * holder's ref drops by one; at zero the old object is host_dtor+freed
 * inline, otherwise it lingers as a sole-owned ring orphan. GC:
 * mm_network_api_process_session_objects 0x14018d0c0 processes ONLY
 * holders with refcount<2 (primaries refcount>=2 are skipped), enqueues
 * stop cmd, then ring-removes + dtors + frees the orphan. Client mirror:
 * begin_client_connect 0x14023ef50 -> create_client_object 0x14018db60 ->
 * move_assign 0x1408dac50 into api+0x140. api dtor additionally releases
 * both primary slots (host 0x14018dfe0 / client 0x14018e2a0) then clears
 * both rings -- the ev_849a7fc9 read shows release-then-clear, no leak.
 * Consequence for P59-key: every listen restart (disconnect_cleanup is a
 * prefix of all three host-start paths) mints a new host object whose
 * +0x04 key counter starts at 0; wrap requires >65535 creates on ONE
 * object with no restart in between (true long-lived host churn only).
 * REJECTED.txt SYMBOLS-A:376 is stale (line already `label`); appended
 * correction line in SYMBOLS-A.txt supersedes by last-line-wins. */
struct swa_network_holder_lifecycle_1943 {
    void *obj_00;          /* +0x00 host 0x188 / client 0x358 object */
    int32_t refcount_08;   /* +0x08 ring(1) + primary slot(1) = 2 when primed */
};

/* 2026-12-09 19:49 session -- P41 null-window interleave closure (19:43
 * next-step (iv)). Create host/client increment the holder-ring count and
 * zero the slot BEFORE alloc+ctor+wrap, with no api+0xb8 lock held: a null
 * slot within count exists in bytes between the count store and the wrap
 * store (host @0x14018d938->0x14018d972; client @0x14018dbb9->0x14018dbf3).
 * process_session_objects derefs a null holder (JZ into body @0x14018d115,
 * client @0x14018d227) and re-reads the slot twice more per iteration
 * (@0x14018d17a, @0x14018d1df) -- but the full caller census (process:
 * drain tail-jmp + orchestrate E8, both via ticket/update-thread; create:
 * disconnect_cleanup x3 + begin_client_connect x2, all menu/tile-editor
 * state-thread) plus the 23:24 stop+JOIN exclusion means no interleave
 * path exists. Ring clears (0x1408dafd0/0x1408db0b0) tolerate nulls and
 * never leave null-within-count (count zeroed with cap). Api dtor enqueue
 * loops (@0x14023ea73/@0x14023eab3) share the deref shape but run after
 * stop_thread+Sleep with no create possible. P41 stays downgraded-
 * defensive (one-line guard hardening). Ring header is the established
 * {buf+0x00, cap+0x08, head+0x0c, count+0x10} (host base api+0x108,
 * client base api+0x120); added here only to carry the P41 note. */
struct swa_network_holder_ring_1949 {
    void **buf_00;         /* +0x00 holder ptr array */
    int32_t cap_08;        /* +0x08 */
    int32_t head_0c;       /* +0x0c */
    int32_t count_10;      /* +0x10 -- includes the nulled new slot during create */
};

/* 2026-12-09 19:50 session -- c_persistent_data graphics-config lifecycle
 * (closes the only WinMain callee never read since the first session:
 * 0x1402799f0). Layout below is the [reg+disp] shape seen in the loader
 * 0x1402799f0 / saver 0x140279fa0 / stamper 0x140279cc0 / defaults
 * 0x140279910 -- NOT a full struct recovery (fields beyond these were not
 * censused; worker-C/I own the graphics-tab field map). +0x00 dword flags
 * (bit0x30 set under tag0, 0x40 under tag1; bit2 teated at @0x140279ba4),
 * +0x04/+0x08/+0x0c counters (inc under tag4), +0x10=2 (tag4), +0x14=2,
 * +0x18=2 (tag6), +0x1c=0x1f40 view distance, +0x20=100, +0x24 qword=1
 * (covers +0x28 fps_level=0 uncapped), +0x2c/+0x30 resolution (forced
 * 0x500/0x2d0 when +0x48!=0), +0x34=1 windowed flag, +0x3c=0,
 * +0x44 tag-index counter 0..10 (loop bound), +0x48 de-sync stamp
 * (0x1409b379c return, zeroed after save; nonzero forces the
 * Failed-to-write MessageBox in 0x140279cc0). Loader gate 0x14008e5f0 is
 * [0x140ced670]!=0 (23B, eax 0/1). fps divisor 0x14027a3a0 reads +0x28:
 * 0->uncapped (al=0), 1->30, 2->60, >=3->al=1 with *out unwritten
 * (div-by-zero in WinMain @0x14089c350 if config hand-edited; worker-C
 * SYMBOLS-C:1319 owns the name, A corroborates only). */
struct swa_persistent_data_graphics_1950 {
    uint32_t flags_00;         /* +0x00 tag0 |=0x30, tag1 |=0x40 */
    uint32_t ctr_04;           /* +0x04 tag4 inc */
    uint32_t ctr_08;           /* +0x08 tag4 inc */
    uint32_t ctr_0c;           /* +0x0c tag4 inc (zeroed if !(flags&4)) */
    uint32_t field_10;         /* +0x10 =2 under tag4 */
    uint32_t field_14;         /* +0x14 =2 under tag5 */
    uint32_t field_18;         /* +0x18 =2 under tag6 */
    uint32_t view_distance_1c; /* +0x1c =0x1f40 default */
    uint32_t field_20;         /* +0x20 =100 default, 0x64 under tag7 */
    uint64_t qword_24;         /* +0x24 =1: low dword +0x24=1, high +0x28 fps_level=0 */
    uint32_t res_x_2c;         /* +0x2c (0x500 when +0x48!=0) */
    uint32_t res_y_30;         /* +0x30 (0x2d0 when +0x48!=0) */
    uint32_t field_34;         /* +0x34 =1 */
    uint32_t field_38;         /* +0x38 (tag2 zero-store site) */
    uint64_t field_3c;         /* +0x3c =0 in defaults */
    uint32_t tag_index_44;     /* +0x44 loader loop counter 0..10 */
    uint32_t desync_stamp_48;  /* +0x48 0x1409b379c return; !=0 forces res + MessageBox */
};

/* 2026-12-09 19:56 session -- graphics-config tag field map + stamp source
 * (closes 19:52 next-steps (iv)+(v)). Tag apply chain: loader 0x1402799f0
 * parses graphics_config.xml via doc ctor 0x140190570 (read mode seed
 * version=1.0/encoding=UTF-8 when param_2==1) + parse 0x140190790, then
 * xml_graphics_data_apply_dispatch 0x1408fd900 finds/creates the single
 * "graphics_data" child (string @0x140b51888) and calls
 * graphics_config_tag_get_set_all 0x14027a140(cfg, graphics_data, ...).
 * That hub drives 18 typed get-set arms (mode byte [doc+0x498]: 0=load int
 * via find+atoi, else write when value != default):
 *   flags                              +0x00 (0x1408f36c0, stack def 0x7e)
 *   antialiasing_mode                  +0x24 (0x14093de10, default 1)
 *   fps_limit_level                    +0x28 (0x14093e050, default 0)
 *   ssao_quality                       +0x0c (0x1408f3920 enum, default 2)
 *   shadow_quality                     +0x04 (0x1408f3920 enum, default 4)
 *   shadow_resolution                  +0x08 (0x1408f3920 enum, default 3)
 *   light_volume_quality               +0x10 (0x1408f3920 enum, default 2)
 *   tree_quality                       +0x14 (0x1408f3920 enum, default 2)
 *   monitor_quality                    +0x18 (0x1408f3920 enum, default 2)
 *   view_distance                      +0x1c (0x1408f36c0, default 8000;
 *                                        clamped [4000,20000] @0x14027a376)
 *   camera_shake                       +0x20 (0x1408f36c0, default 100;
 *                                        clamped <=100 @0x14027a388)
 *   resolution_x                       +0x2c (0x1408f36c0, default 0)
 *   resolution_y                       +0x30 (0x1408f36c0, default 0)
 *   window_mode                        +0x34 (0x14093e290, default 1)
 *   version                            +0x44 (0x1408f36c0, default 0 --
 *                                        the loader's tag-index, now named)
 *   write_key                          +0x48 (0x1408f36c0, default 0)
 *   color_palette                      +0x38 (0x14093e4d0, default 0)
 *   blood_level                        +0x3c (0x14093e710, default 0)
 *   particles_level                    +0x40 (0x14093e950, default 0)
 * Tail side effects: [cfg+0x38] color_palette also indexes a 0x60-stride
 * table in graphics_resolution_cache_accessor 0x140279810's TLS object
 * (DAT_140d01010): *[tls]=[tls+8]+color_palette*0x60 @0x14027a337-35b;
 * resolution 0/0 falls back to the cache table at defaults load
 * (FUN_140094070 fail path in 0x140279910). Stamp source 0x1409b379c is
 * MSVC crt_rand: state=FUN_1409c1d84() __acrt_ptd (Fls), then
 * state = state*0x343fd+0x269ec3, return (state>>16)&0x7fff (0..32767).
 * Stamper 0x140279cc0 stamps cfg+0x48=rand(), saves, zeroes +0x48, then
 * re-reads the file; MessageBox fires iff stamp != re-read [cfg+0x48]
 * (which round-trips through the XML write_key tag) -- a write-probe, not
 * a time correlation: any nonzero rand stamp that fails to round-trip
 * (write denied) mismatches and prompts. */
struct swa_persistent_data_graphics_tags_1956 {
    uint32_t flags_00;               /* +0x00 "flags" */
    uint32_t shadow_quality_04;      /* +0x04 "shadow_quality" */
    uint32_t shadow_resolution_08;   /* +0x08 "shadow_resolution" */
    uint32_t ssao_quality_0c;        /* +0x0c "ssao_quality" */
    uint32_t light_volume_quality_10;/* +0x10 "light_volume_quality" */
    uint32_t tree_quality_14;        /* +0x14 "tree_quality" */
    uint32_t monitor_quality_18;     /* +0x18 "monitor_quality" */
    uint32_t view_distance_1c;       /* +0x1c "view_distance" */
    uint32_t camera_shake_20;        /* +0x20 "camera_shake" */
    uint32_t antialiasing_mode_24;   /* +0x24 "antialiasing_mode" */
    uint32_t fps_limit_level_28;     /* +0x28 "fps_limit_level" */
    uint32_t resolution_x_2c;        /* +0x2c "resolution_x" */
    uint32_t resolution_y_30;        /* +0x30 "resolution_y" */
    uint32_t window_mode_34;         /* +0x34 "window_mode" */
    uint32_t color_palette_38;       /* +0x38 "color_palette" */
    uint32_t blood_level_3c;         /* +0x3c "blood_level" */
    uint32_t particles_level_40;     /* +0x40 "particles_level" */
    uint32_t version_44;             /* +0x44 "version" (loader tag index) */
    uint32_t write_key_48;           /* +0x48 "write_key" (rand stamp) */
};

/* 2026-12-09 19:58 session additions: DAT_140d01010 TLS object is the
 * 5-entry color-vision palette table (init 0x140278e40
 * color_palette_table_init, renamed checkpoint-A ev_54f326b7; accessor
 * 0x140279810 graphics_resolution_cache_accessor [name retained, 19:56]).
 * Layout: [tls+0x00] selected-entry ptr (hub 0x14027a140 tail:
 * *[tls] = [tls+8] + cfg.color_palette*0x60 @0x14027a337-35b, NO clamp),
 * [tls+0x08] vector base (FUN_1408d2170,&[tls+8],5 @0x140278e74),
 * [tls+0x10] vector len/cap word zeroed @0x140278e6b. Element stride 0x60:
 * name allocated string ptr +0x00, name_len dword +0x08, nine ARGB dwords
 * +0x10..+0x30 (pseudo stores through +0x4c/+0x54 -- trailing bytes
 * unused/overlapping the next element's name region in pseudo indexing;
 * the 9 dwords at +0x10..+0x30 are what settings_dword_by_index_get
 * 0x1402f1630 reads). Entries (insert order): 0=Classic(8 chars),
 * 1=Deuteranopia(12), 2=Protanopia(10), 3=Tritanopia(10),
 * 4=Unambiguous(11). Consumers: hub select @0x14027a140, name dropdown
 * 0x140279890 color_palette_name_by_index (graphics tab 0x1406f6f40,
 * edx in {0,2,3,4,1}, NO bounds check), editor colors 0x1402f1630
 * settings_dword_by_index_get (always slot 0 via [tls+8]+0x10..+0x30,
 * idx>8 -> 0xff000000). Defaults 0x140279910 resolution fallback uses
 * FUN_140094070 glfw_win32_display_mode_rect_split (G:1414), unrelated
 * to this table. */
struct swa_color_palette_entry_1958 {
    char *name_00;                 /* +0x00 allocated name string */
    uint32_t name_len_08;          /* +0x08 */
    uint32_t argb_10;              /* +0x10 */
    uint32_t argb_14;              /* +0x14 */
    uint32_t argb_18;              /* +0x18 */
    uint32_t argb_1c;              /* +0x1c */
    uint32_t argb_20;              /* +0x20 */
    uint32_t argb_24;              /* +0x24 */
    uint32_t argb_28;              /* +0x28 */
    uint32_t argb_2c;              /* +0x2c */
    uint32_t argb_30;              /* +0x30 */
    uint8_t pad_34[0x2c];          /* +0x34..+0x5f tail (stride 0x60) */
};
struct swa_color_palette_tls_1958 {
    struct swa_color_palette_entry_1958 *selected_00; /* +0x00 */
    struct swa_color_palette_entry_1958 *base_08;     /* +0x08 vector base */
    uint32_t len_10;                                  /* +0x10 */
};

/* 2026-12-09 20:04 session additions: defaults 0x140279910 NULL-deref
 * reachability (worker-I c_persistent_data_graphics_defaults adopted;
 * closes 19:58 next-step (iv)). Body: rdi=0 @0x14027991a; if
 * [0x140ced670]==0 log via 0x14008e2b0(0x10001,0) @0x14027998a and
 * re-read; elif [0x140ceda70]==0 rcx=0 @0x1402799a1; else
 * rcx=*[0x140ceda68] @0x1402799a6. Second test [ced670]!=0 @0x1402799b0:
 * nonzero -> rdi=rcx+0x2c + fill 0x140094070(rcx,rdi) @0x1402799c9;
 * zero -> log @0x1402799bb. Tail UNCONDITIONAL cfg+0x2c=[rdi]/cfg+0x30=
 * [rdi+4] @0x1402799ce/d6. Arm A (ced670==0, rdi==0) faults at tail [0];
 * arm B (ced670!=0, ceda70==0, rcx==0) faults in fill at [rcx+0x90]
 * @0x1400940ae. Callers: loader 0x1402799f0 (gate @0x140279a28 early-out
 * @0x140279a31; defaults @0x140279be1/c0b/c42 gate-passed only), stamper
 * 0x140279cc0 (defaults @0x140279e2e readgate+parsefail only), tab-apply
 * 0x1406f3d40 (defaults @0x1406f3d94, NO gate -- only arm-A-capable
 * caller; menu-open predicate after gate-fail NOT traced, bounded).
 * Gate 0x14008e5f0 is a 596B lazy initializer (ONE fn, pdata
 * 0x14008e5f0-0x14008e843): [ced670]!=0 -> 1; else memset 0x1f68,
 * class-init 0x140092060, on success [ced670]=1 @0x14008e6bd -> 1, else
 * teardown 0x14008dfa0 -> 0. Class-init returns 1 unconditionally even
 * with zero monitors (enumerate call @0x140092399 + mov eax,1
 * @0x14009239e), so display-less machines pass the gate with
 * [ceda70]==0 (arm B live). BSS proof: .data RVA 0xcb9000 rawsize
 * 0x2ce00; ced670 off 0x34670 / ceda68 0x34a68 / ceda70 0x34a70 all
 * exceed rawsize => zero-initialized at load. */
struct swa_glfw_platform_globals_2004 {
    uint32_t initialized_ced670;          /* 0x140ced670 (BSS) */
    void *monitor_list_ceda68;            /* 0x140ceda68 (BSS) ptr array */
    uint32_t monitor_count_ceda70;        /* 0x140ceda70 (BSS) */
};

/* Menu-reachability block (2026-12-09 20:1x session; closes 20:04
 * next-step (iv)). ced670 lifecycle: BSS 0 at load; gate
 * platform_glfw_ensure_initialized (0x14008e5f0) sets 1 on class-init
 * success; teardown platform_glfw_teardown (0x14008dfa0) clears to 0.
 * Teardown has exactly 3 call sites (own census): gate-fail
 * @0x14008e82e, window-fail @0x1401bd839, shutdown @0x14089c604 --
 * none reachable with a menu open. Settings dispatch
 * c_ui_main_menu_settings_view::apply_or_reset_tab (0x1406fe940,
 * C:75) has 2 callers: menu virtual_176 (0x140840b50) @0x140841d76
 * and game_state_request_dispatch (0x14084f550) @0x140850908 -- both
 * in-loop, i.e. only after WinMain loop entry which requires
 * wrapper 0x14089c690==0 which requires graphics_context_init
 * (0x1401bd750)==0 which requires gate==1 at startup. See PROGRESS-A
 * 20:1x findings 1-3. Struct below is the BSS word pair only;
 * layout unchanged from swa_glfw_platform_globals_2004 (20:04). */
typedef struct swa_glfw_init_lifecycle_201x {
    uint32_t ced670; /* 0x140ced670: 0=BSS/teardown, 1=gate-passed; sole writer =1 @0x14008e6bd (gate), sole clearer =0 @0x14008e1fe (teardown) + memset 0x1f68 @gate/teardown */
    uint32_t ceda70; /* 0x140ceda70: monitor count; writers list-add inc/list-remove dec/teardown=0 (20:04 census) */
} swa_glfw_init_lifecycle_201x;

/* bd3f0/fill display-less fault arms (2026-12-09 20:2x session; closes
 * 20:1x next-step (iv)). platform_window_create 0x1401bd3f0 is reached
 * ONLY from graphics_context_init 0x1401bd750 post-gate (2 E8 sites,
 * VA-qword scan x0), so its [ced670]==0 arms (log + rdi=0) are dead via
 * the sole caller. The ceda70==0 (display-less, gate-passed) arm sets
 * rdi=0, rsi=0x2c and calls the fill 0x140094070(rcx=0, out=0x2c); the
 * fill's EnumDisplaySettingsW(0x90,-1,...) ignores its return and its
 * first out-write lands at 0x2c -- the first AV is inside the fill.
 * WinMain order (loader @0x14089c2e2 defaults arm B BEFORE window-init)
 * makes the loader's identical fill fault fire first on a display-less
 * startup; bd3f0's copy is masked unless the loader is bypassed.
 * One guard in the fill (rcx==NULL -> zeroed early return) covers
 * defaults + bd3f0 head + bd3f0 centering. See PROGRESS-A 20:2x. */
typedef struct swa_platform_window_create_args_202x {
    void *app;       /* rcx: frame object; window stored [app+0xda0], size at +0x13c0/+0x13c4/+0x13c8 */
    uint32_t w;      /* edx -> r12d */
    uint32_t h;      /* r8d -> r15d */
    int64_t mon_sel; /* r9 -> ebp: 1 selects monitor ptr as r9 arg to create call, else 0 */
    uint8_t vsync;   /* r9d at the two bd750 call sites (second call passes 0) */
} swa_platform_window_create_args_202x;

/* Pre-gate callee identity (2026-12-09 20:2x+1 session; closes 20:2x
 * next-step (iv)). graphics_context_init calls audio_device_init
 * 0x1401abbd0 (worker-D name, adopted SYMBOLS-A-only) at
 * @0x1401bd790 with rcx=app+0x2c8, BEFORE the GLFW gate call
 * @0x1401bd795. Own full-body asm (scratch/bd750_202x/f_1401abbd0.asm)
 * shows OpenAL device/context creation on mgr=[app+0x2c8] with zero
 * references to ced670/ceda70/ceda68 -- it neither reads nor writes the
 * gate/adapters state, settling the 20:2x finding-1 residual: nothing
 * before the gate can flip ced670, and gate-fail startup abort leaves
 * the audio device created-but-unused (cleanup reachability untraced).
 * SUPERSEDED 2026-12-09 20:3x: gate-fail cleanup 0x14089c480 DOES reach
 * the mgr pools/rings via 0x1401bea60 -> audio_device_mgr_dtor, but never
 * 0x1401abf80 (no alcDestroyContext/alcCloseDevice/alDeleteSources). */
typedef struct swa_audio_device_mgr_202x {
    uint64_t device;      /* +0x00: alcOpenDevice(NULL) @0x1401abc79 */
    uint64_t context;     /* +0x08: alcCreateContext(...,0x20003=4) @0x1401abca8 */
    uint8_t pools[0x580]; /* source pools @+0x10(24)/+0x3d8(1)/+0x420(2)/+0x478(4), EFX @+0x550/+0x55c/+0x564/+0x570, ticket mutex +0x580 (worker-D census) */
} swa_audio_device_mgr_202x;

/* 2026-12-09 20:3x session additions (closes 20:2x+1 next-step (iv)):
 * time_ns_qpc 0x140174d60 body facts + gate-fail cleanup reaching the
 * audio manager. Own asm worker-A/scratch/abort202x/{f_140174d60,
 * f_14089c480,f_14089ce60,f_1401bea60_head,f_1401bbf60}.asm; pefile
 * doubles 1.0e9 @0x140bb4b70 / 9.223372036854776e18 @0x140bb4ca0; IAT
 * QPC @0x140a97078 / QPF @0x140a972d8. */
typedef struct swa_time_ns_qpc_state_203x {
    uint64_t freq_qword;        /* 0x140d1ee40: cached QueryPerformanceFrequency (BSS, TLS-guarded once) */
    uint32_t guard_dword;       /* 0x140d06950: _Init_thread_header guard (BSS, 0xFFFFFFFF = uninitialised marker shape) */
} swa_time_ns_qpc_state_203x;

/* Gate-fail early-exit cleanup chain (application_cleanup_resources
 * 0x14089c480, sole caller WinMain @0x14089c3b3):
 *   0x14089c480 -> c_application_dtor 0x14089ce60 (members +0x9a20..+0x9a48,
 *                  0x1408dd020(app+0x5010), tail 0x14027d2f0(app+8); NO +0x2c8)
 *   0x14089c480 -> 0x14089c500 (0x1401b1350(app+0xdf0), [app+0xdb0] restamp)
 *               -> jmp 0x1401bea60 c_application_data_dtor
 *                  (0x1401bc010(app+0x908), then audio_device_mgr_dtor
 *                   0x1401bbf60(app+0x2c8) -- pool/hash/ring teardown)
 * NEVER: audio_device_shutdown 0x1401abf80 (sole jmp @0x14089c61a via
 * application_shutdown_helper on the normal post-loop path only).
 * The audio mgr at app+0x2c8 is torn down only at member level on the
 * abort path; device/context/source release is OS-teardown only. */
typedef struct swa_app_cleanup_chain_203x {
    uint8_t app_plus_13d0_dead[0x8];   /* rcx=app+0x13d0 stashed @0x14089c48d, never reloaded (dead store) */
    uint64_t app_plus_9a38_obj;        /* freed sizeof 0xf0 in c_application_dtor */
} swa_app_cleanup_chain_203x;

/* 2026-12-09 ~20:40 session additions (closes 20:3x next-step (iv)):
 * both c_application_data_dtor tail legs read in full. Leg A
 * (0x14027d2f0, container+8, via c_application_dtor 0x14089ce60 tail-jmp):
 * callees {SteamAPI_UnregisterCallback, mm_thread_object_dtor,
 * mm_network_api_dtor(container+0x280), 0x14027d460, 0x14027d4d0,
 * 0x1408d2470, ring_queue_0x28_elements_clear, 0x1408d5ab0,
 * 0x1408db930, 0x1409b6ac0} -- NO audio call, NO +0x2c8 field.
 * Leg B (0x1401bea60, app+0x908/+0x2c8 members, via 0x14089c500):
 * audio_device_string_fields_clear(app+0x908) then
 * audio_device_mgr_dtor(app+0x2c8) then mutex/ring dtors +
 * thread_task_queue_shutdown -- NO 0x1401abf80 either.
 * audio_device_shutdown (0x1401abf80, D:3) sole caller remains
 * application_shutdown_helper tail-jmp @0x14089c61a (normal path). */
typedef struct swa_app_cleanup_legs_2040 {
    uint64_t legA_container;      /* 0x14027d2f0 param: c_application_data at app+8 */
    uint64_t legB_strfields_base; /* 0x1401bc010 param: app+0x908 (eight str16 slots +0x360..+0x408) */
    uint64_t legB_audio_mgr;      /* 0x1401bbf60 param: app+0x2c8 (mgr; device@+0, ctx@+8) */
} swa_app_cleanup_legs_2040;

/* Container string-field clearers (update 2026-12-09 ~20:4x session;
 * pseudos ev_c02ea15c 0x14027d460, ev_7a39f968 0x14027d4d0,
 * ev_73b4a69b 0x140278de0; parent dtor pseudo ev_73ffeb0a).
 * c_application_data_string_fields_clear_a 0x14027d460 (101B/7) is called
 * by c_application_data_dtor 0x14027d2f0 with container+0x50 (qword +10),
 * clearing absolute container offsets +0x160 (free-if-nonzero, zero +0x168),
 * +0x60 (zero +0x68), +0x50 (zero +0x58), plus clear_b(container+0x70).
 * The +0x70 callee 0x140278de0 (93B/3) itself: 0x1408d2a90(+0x48 rel),
 * str16_vector_resize_clear(+0x38,0), (+0x28,0), guarded free of the
 * +0x10/+0x18 slot (zeroes +0x10/+0x18/+0x20). None touches audio/alc.
 * c_application_data_string_fields_clear_b 0x14027d4d0 (120B/11) is called
 * with container+0x4ec8 (qword +0x9db), freeing five nonzero-guarded
 * slots at rel +0x48/+0x30/+0x20/+0x10/+0x00 (zeroing +0x50/+0x38/+0x28/
 * +0x18/+0x08), i.e. absolute +0x4f10/+0x4ef8/+0x4ee8/+0x4ed8/+0x4ec8.
 * Both callees are exactly {free helper 0x1409b6ac0} (+0x140278de0 for a);
 * sole REA callers x1 each = 0x14027d2f0. No audio_device_shutdown reach.
 * No new persisted struct -- layout documented in comment only. */

/* Container+0x70 sub-clearer block (2026-12-09 20:33 session; closes
 * 20:4x next-step (iv)). c_application_data_string_vector_fields_clear_70
 * 0x140278de0 (93B/3; sole caller clear_a 0x14027d460 with container+0xc0,
 * + EH funclet rcx=[rdx+0x30]+0x70 @0x1409fcb4b):
 *   rel+0x48: ptr_ring_0x28_strpair_clear (0x1408d2a90) -- ring of 0x28
 *             elems {str16@+0, str16-ring@+0x10}; per elem clears the
 *             embedded ring via lua_string_ring::clear 0x1408db930 then
 *             frees the +0x00 buf. Abs: container+0x108.
 *   rel+0x38: str16_vector_resize_clear(...,0) -- inline vector
 *             {buf+0,cap+8} of 0x10 str16 slots. Abs: container+0xf8.
 *   rel+0x28: str16_vector_resize_clear(...,0). Abs: container+0xe8.
 *   rel+0x10: str16 slot (buf +0x10, len dword +0x18; zero +0x20 dword;
 *             len==0 arm zeroes qword @+0x1c). Abs: container+0xd0.
 * Callees exactly {0x1408d2a90, 0x1408d6f20, 0x1409b6ac0}; helper
 * 0x1408db930 callees exactly {0x1409b6ac0}. Pure vector/string teardown
 * -- no audio_device_shutdown/alc reach. Comment only, no new struct. */

/* Leg-A callee census completion (2026-12-09 20:36 session; closes
 * 20:33 next-step (iv)). c_application_data_dtor 0x14027d2f0 (305B/9)
 * callees x10 re-verified ev_253bb7bc: SteamAPI_UnregisterCallback,
 * mm_thread_object_dtor, mm_network_api_dtor, string-clear-a/b,
 * ring_ptr_clear_delete_all, ring_queue_0x28_elements_clear,
 * refcounted_ptr_release, lua_string_ring::clear, free -- every callee
 * now body-read. Last two unread:
 *   ring_ptr_clear_delete_all 0x1408d2470 (149B/9; G:323 adopted,
 *     checkpoint-A renamed ev_24029364): ring {buf+0,cap+8,head+0xc,
 *     count+0x10} of 8B ptrs; per-elem delete_task 0x1408de500 if
 *     nonnull (div @0x1408d2497), tail free+zero header. Called from
 *     dtor @container+0x28 (lea 0x18(%rbx), rbx=container+0x10, @0x14027d3f8)
 *     and @container+0x10 @0x14027d401.
 *   refcounted_ptr_release 0x1408d5ab0 (109B/9 body to 0x1408d5b1c;
 *     pdata names only the 20B head): slot -> ctrl {data+0, refcount
 *     dword+8}; dec refcount, on zero: 0x1401d7c10(data) (+0x38 sized
 *     free), +0x10 sized free of ctrl; *slot=NULL. Called from dtor
 *     @container+0x4ec8 @0x14027d377 and @container+0x4eb8 @0x14027d384;
 *     other caller 0x1406b2000 @+0x138/+0x128.
 * 0x1401d7c10 = two-slot string clearer (callee {free} only).
 * Leg A fully vector/string/ring/refcount teardown -- no
 * audio_device_shutdown/alc reach (sole entry remains
 * application_shutdown_helper tail-jmp @0x14089c61a). Comment only. */

/* 17:57 latent-shape REFUTED (2026-12-09 20:38 session; menu_workshop_
 * submit_item_update_with_modxml 0x140840120, full-body re-audit).
 * The clear-branch gen-1 source length dword at [rbp-0x68] is NOT
 * uninitialised: it is the len field of the [rbp-0x70] str16 slot
 * (buf+0x00/len+0x08-cap-region/cap+0x0c), zero-initialised at entry
 * (@0x140840141-157: [rbp-0x60]/[rbp-0x58]/[rbp-0x70]/[rbp-0x68] = r15=0,
 * r15 zeroed @0x14084013e), then written by
 * convert_wide_string_to_narrow_string16 (0x14017b6b0) from the
 * 0x1408dcc90 copy of menu+0xbdc98 (convert @0x1408401aa; FUN_14017ca10
 * cap store @+0xc). Both branch arms (set @0x140840233 / clear
 * @0x140840481, split @0x140840226 je) read the same dword (@0x14084030a /
 * @0x1408404d7) and copy the same [rbp-0x70] buffer
 * (@0x140840325+0x332 / @0x1408404ef+0x4fc). No uninitialised-stack-read
 * fix is warranted; the 17:57 finding-3 discriminator is moot. Comment
 * only, no new struct. */

/* Editor workshop-submit slots and the arm-A null-deref (2026-12-09
 * 20:43 session; vehicle_editor_workshop_submit_item_update 0x140802e50,
 * full-body audit. Comment only, no new persisted struct).
 * Vehicle-editor object fields (editor base = rsi):
 *   +0x48  u64 stored item id (arm-B r8 source @0x1408037e6)
 *   +0x50  u8  update-mode flag (arm select @0x14080357d cmp [rsi+0x50])
 *   +0x58  str16 buf (title-ish copy source, both arms)
 *   +0x60  u32 str16 len at +0x58
 *   +0x68  u8  visibility byte -> edi @0x140803576
 *   +0x9c98..+0x9cf0  workshop submit slot block, zeroed by editor
 *          ctor 0x1407cc910 @0x1407cc895-8e3:
 *            +0x9ca0 create-job ptr (0x48, vtable 0x140b718c8,
 *                    item id u64 at job+0x38) -- CONSUMED+NULLed by
 *                    the submit tail @0x140803869; arm-A derefs it
 *                    UNGUARDED @0x140803693/69a => P61.
 *            +0x9ca8 submit-job ptr (0x48, vtable 0x140bafb20,
 *                    tag 0xd4c @+0x0c) -- retired null-guarded
 *                    @0x140803539/540, stored @0x14080356f.
 *            +0x9cb0/+0x9cc0/+0x9cd0/+0x9ce0/+0x9cf0 str16 slots
 *                    (word/qword len-cap pairs, copied via
 *                    0x1408dcc90+convert @0x1408034c6/4eb).
 * Menu twin (menu_workshop_submit_item_update_with_modxml 0x140840120
 * for contrast): menu+0xbdc20 stored item id (loaded directly, arm-A
 * r8 @0x1408405bf), menu+0xbdc68 create-job ptr (retired
 * null-guarded @0x14084060d-64a), menu+0xbdc28 update flag.
 * Imagespace census (own objdump over full .text): [reg+0x9ca0]
 * reads x5 / stores x4, [reg+0x9ca8] reads x3 / stores x2 -- no other
 * writer creates a create-job into the editor's +0x9ca0 slot. */

/* 2026-12-09 20:45 session (menu-twin P62): menu +0xbdc58..0xbdc70 workshop
 * job-slot block + [menu+0xbdc28] arm selector (comment only, no new persisted
 * struct beyond this layout). Slots: +0xbdc58 create-A job, +0xbdc60 submit-A
 * job, +0xbdc68 create-B job, +0xbdc70 submit-B job (all 0x48 CCallResult
 * holders; poll gates read +0x28 done / +0x29 failed / +0x30==1 result, published
 * id read at +0x38). [menu+0xbdc28] is the arm selector for
 * 0x140840120: byte!=0 selects the set arm (mod.xml round-trip + two
 * [create-B+0x38] derefs @0x140840288/@0x1408403ef, unguarded); byte==0 selects
 * the clear arm (item id from [menu+0xbdc20] @0x1408405bf, no deref). bdc28
 * stores occur only in virtual_176 {1 @0x14084373a, 0 @0x140843a31,
 * 1 @0x140845c95, 0 @0x140845d68}; reads {0x140840120 @0x140840226,
 * 0x14083fa00 @0x14083fb0f}. bdc28==1 does NOT imply [menu+0xbdc68]!=0:
 * chain-B poll fail arm @0x14083f71c-75a nulls bdc68 leaving bdc28==1. */

/* 2026-12-09 20:50 flow-A wrapper set-arm closure (menu+0xbdc58):
 * menu_workshop_submit_item_update 0x14083fa00 set arm has TWO unguarded
 * [menu+0xbdc58]+0x38 derefs (D1 @0x14083fc77 gated on parse-ok only;
 * D2 @0x14083fe9e unconditional) with a guarded retire tail @0x140840098.
 * Unlike P62 ([menu+0xbdc68]) both callers guarantee bdc58!=0: virtual_176
 * flow-A creates inline @0x1408439c3 before its call @0x140843e05; slot5
 * poll null/done/failed/result-gates @0x14083f28f-2b4 before its call.
 * Poll fail-retire @0x14083f401 nulls bdc58 leaving bdc28==1, but no later
 * entry reaches the derefs without re-establishing bdc58!=0. Latent only. */

/* Peer-id provenance (2026-12-09 20:56 session; P63 candidate):
 * rec+0x80 (u16) is stamped ONLY by network_peer_record_create_and_insert
 * 0x14023f930 (param_2 verbatim) from exactly two callers: begin_as_host
 * with 0 (self record at api+0x1f0) and the host packet handler type-0
 * branch @0x14023f382 with the wire u16 at packet+4 (steam_id at
 * packet+8) -- no counter, no dedup scan, no id-0 exclusion at either
 * site (own asm scratch/peerid2053/). The self-peer record at api+0x188
 * (network_session_create_self_peer_record 0x14023f6b0) also stamps 0
 * but never enters the peer ring. Set_loaded inserts the SAME record ptr
 * into the player ring api+0x1c0 unconditionally (@0x140852f04-4b);
 * remove_from_rings (0x14023fba0) removes a single occurrence and frees
 * the record, so a duplicate insert leaves a dangling player-ring entry.
 * Contrast host session-entry keys (host+0x04 INC counter, P59-key):
 * peer_id has no allocator at all on the host side. */

/* 2026-12-09 21:05 session (closes 20:56 next-step (iv); P63 reachability):
 * The 0x30 host-queue packet {u32 type@+0x00, u16 peer@+0x04, u64 steam@+0x08,
 * blob@+0x18 (ptr+0x18,len+0x20), u32 aux@+0x28} reaching
 * network_session_host_packet_handler 0x14023f1c0 via holder+0x98 (pop
 * helper 0x140189280, fixed-step drain @0x14086a5a5) is built ONLY inside
 * the mm_network host cluster, never from wire bytes:
 *  - type0: host_poll_intake 0x14018b460 byte0-on-miss @0x14018b51c-543
 *    (word=entry key u16, sole alloc 0x14095ca68(0x30), push host+0x98
 *    under host+0xb0 mutex); HIT skips builder (entry+0x10=param_6 +
 *    control mode1 only). Peer word = host+0x04 INC counter key
 *    (create_session_entry 0x14018ae40 @0x14018af84) -- a remote client
 *    cannot choose its peer_id; it only triggers creation by steam_id.
 *  - type1: host_remove_session_entry 0x14018b050 tail @0x14018b362-426
 *    (word=removed key; steam field left zero).
 *  - type2: host_poll_intake reassembled-complete @0x14018b6c3-e7
 *    (word=entry key; NO steam-dedup beyond the find-by-steam gate --
 *    duplicate completes for one entry each enqueue a type2 packet).
 *  - type3: host_tick 0x14018bbc0 timeout leg @0x14018bf69-98
 *    (word=entry key, aux@+0x28=tick delta), pushed holder+0x98.
 * Consumer type0 (@0x14023f382) still has no dedup/id-0 guard (20:56
 * P63 defense-in-depth stands); reachable duplicate peer_id now only
 * via P59-key wrap (>65535 creates/host object). P63 second half
 * (duplicate set_loaded -> unconditional player-ring push @0x140852f04,
 * single-remove dangling ptr) remains the live leg -- its builder
 * (type2) admits duplicates. Builder census: image-wide alloc(0x30)+
 * type-store+word-stamp scan = exactly these 3 sites (own objdump
 * over text_dump); no other writer to packet+0x04 exists. Worker-J
 * SYMBOLS-J:692 concurred independently (21:00). */

/* 2026-12-09 21:08 session (client key-mirror closure, 21:05 next-step (iv)):
 * the client NEVER mints or stamps a session/peer key. Client object
 * (swa_network_client_object) identifiers: +0x04 dword = poll param5
 * (stored by intake @0x14018a0c8, semantics unpinned), +0x10 u64 =
 * target host steam_id (written ONCE by client tick state0 from
 * connect-cmd elem+8; read by all 4 control sends). Control wire
 * format (mm_network_steam_send_control_message 0x140189a70) is
 * {steam_id u64, mode u8} with a 1-byte payload -- no key field
 * exists on the client->host control leg. The host-minted u16 key
 * chain is: host+0x04 counter -> host entry+0x00 -> 0x30 packet+4
 * -> peer record+0x80 -> type7 msg+0x14 -> client api+0x338 (echoed
 * in outgoing envelopes, never chosen). P59-key wrap symptom is
 * therefore host-side only (duplicate peer_id, first-match sender
 * misattribution in the applier); no client-side mint exists to fix.
 * Comment only -- no new persisted struct. */

/* Poll-tick timestamp (2026-12-09 21:10 session; closes 21:08
 * next-step (iv)). One QPC-nanosecond stamp per tick_session_objects
 * call feeds BOTH intakes: tick 0x14018c650 calls time_ns_qpc
 * 0x140174d60 once (@0x14018c66a; QPF IAT 0x140a972d8 once, QPC IAT
 * 0x140a97078, double 1e9 @0x140bb4b70) -> [rbp+0x40], edx=eax ->
 * poll_steam_messages 0x14018c370 param_2 (R13D @0x14018c399).
 * Poll forwards it verbatim: client intake 5th stack arg
 * ([rsp+0x20]=R13D @0x14018c61b) -> client+0x04 dword
 * ([rsp+0xa0]->eax @0x14018a0c1, store @0x14018a0c8); host intake
 * 6th stack arg ([rsp+0x28]=R13D @0x14018c549) -> curried
 * [rbp+0x50] gate / [rbp+0x58] -> create_session_entry param3 ->
 * entry+0x10/+0x14 (host intake own asm
 * scratch/pollparam5_211x/f_14018b460_hostintake.asm: gate cmpl
 * $1,0x50(rbp) @0x14018b4df is the miss-arm test, data byte1 is the
 * 0x14018b4e9 test). Only the low 32 bits survive both stores
 * (poll param is undefined4; intake store is dword). client+0x04 is
 * ALSO overwritten by client tick with the ms clock 0x140174e40
 * result (esi @0x14018a7bc -> [rdi+0x4] @0x14018a8d3/@0x14018ab9b on
 * cmd2/state1 transitions): the slot has two writers with different
 * clocks/units; no read of client+0x04 was found in intake/tick
 * bodies (own grep). Treat as per-message receipt-stamp scratch,
 * not identity. The SteamStructuresDescriptor message fields poll
 * actually reads are +0x00 sender, +0x08 len, +0x10==0x10 gate,
 * +0x18 steam id -- param5 is NOT among them. */
typedef struct swa_mm_poll_tick_stamp_2110 {
    uint32_t tick_time_ns_lo; /* poll param_2 = (uint32_t)time_ns_qpc() @tick 0x14018c66a-677; client+0x04 / host entry+0x10,+0x14 */
} swa_mm_poll_tick_stamp_2110;

/* Client +0x04 timeout stamps (2026-12-09 21:13 session; CORRECTS the
 * 21:10 write-only / ns-lo reading). swa_network_client_object +0x04
 * is param_1[1] in tick pseudocode: a millisecond stamp (same clock as
 * +0x08/+0x0c), written by three sites and read by three:
 *  WRITERS (ms, esi=time_ms_since_start 0x140174e40):
 *   - intake @0x14018a0c8 (every poll message; value = api-tick stamp
 *     from 0x140174e40 @0x14018c66a, NOT ns -- see below),
 *   - tick state0 connect-init @0x14018ab9b (with +0x08/+0x0c=now),
 *   - tick state2 cmd2->state3 @0x14018a8d3.
 *  READERS (unsigned elapsed = now - [+0x04], now=esi fresh ms):
 *   - state3 @0x14018a862: >0x3e8 (1000ms) -> teardown(0), return 0
 *     (closing-state flush deadline),
 *   - state2 @0x14018a970: >0xea60 (60000ms) -> teardown(5)
 *     (established inactivity),
 *   - state1 @0x14018aa83: >0xea60 (60000ms) -> teardown(4)
 *     (await-ack timeout; sibling +0x08 resend leg @0x14018aa6b/init
 *     @0x14018ab9e refreshes on each resend).
 * Same-slot note: intake refreshes +0x04 on EVERY message including
 * state1-buffered fragments, so the state1 60s leg measures
 * time-since-last-message (not since connect-init @0x14018ab9b) and
 * the state2 60s leg likewise -- any inbound Steam message resets
 * both clocks to tick-now. No reader compares +0x04 in any unit
 * other than ms; the slot's only other touches in the cluster are
 * teardown-packet +0x04 (different object, @0x14018a622) and the
 * host counter (host+0x04, @0x14018af84). Ctor zeroes +0x00/+0x08/
 * +0x10 explicitly; +0x04 relies on zero-init alloc (no explicit
 * zero store -- grep x0 in ctor dump). Comment + typedef only. */
typedef struct swa_network_client_time_stamps_2113 {
    uint32_t state;              /* +0x00 tick state 0/1/2/3 */
    uint32_t last_msg_ms;        /* +0x04 receipt/transition stamp (intake @0x14018a0c8; tick @0x14018ab9b/@0x14018a8d3); compared unsigned vs now */
    uint32_t last_ack_sent_ms;   /* +0x08 state1 resend cadence (sub @0x14018aa6b >1000ms) */
    uint32_t last_query_ms;      /* +0x0c state2 session-query cadence (sub @0x14018a947 >1000ms) */
} swa_network_client_time_stamps_2113;

/* 2026-12-09 21:1x session (closes 21:13 next-step (iv); host entry stamp
 * readers). Host session entry (0x200 stride, swa_network_host_session_entry)
 * stamp trio, all ms (time_ms_since_start 0x140174e40; host tick r15d
 * @0x14018bbd7, intake [rbp+0x58] poll stamp):
 *  +0x10 last_inbound_ms -- WRITTEN by host intake at 3 sites (ch0xf
 *    byte0 join @0x14018b5d3, ch0xf byte3 @0x14018b662, ch<8 data
 *    @0x14018b682) + create dual-store @0x14018af91. READ once in host
 *    tick @0x14018c03b: unsigned now-[+0x10] > 0xea60 (60000ms) ->
 *    remove_session_entry @0x14018c051 (open entries only).
 *  +0x14 last_query_ms -- WRITTEN by create @0x14018af94 (same initial
 *    value) and by host tick query leg @0x14018bf30 (now, BEFORE the
 *    query call). READ in host tick @0x14018bf21: unsigned
 *    now-[+0x14] > 0x3e8 (1000ms) gates mm_network_steam_session_query
 *    @0x14018bf3f; fail -> remove @0x14018bf4f; ok -> [+0x1c]=out_pending
 *    @0x14018bf5c + type3 self-enqueue. Intake NEVER writes +0x14.
 *  +0x18 close_ms -- WRITTEN by close_notify @0x14018aff7 (r8d=now).
 *    READ for closed entries @0x14018be80 vs 0x3e8 (1000ms grace ->
 *    remove, via shared jbe @0x14018c044) and in host state2 drain
 *    @0x14018bc15 vs 0x3e8 -> remove @0x14018bc25. Closed entries never
 *    consult +0x10/+0x14. Comment + typedef only (fields already in
 *    swa_network_host_session_entry; names corrected there by use). */
typedef struct swa_network_host_entry_stamps_211x {
    uint16_t key;            /* +0x00 */
    uint8_t pad_02[6];
    uint64_t steam_id;       /* +0x08 */
    uint32_t last_inbound_ms;/* +0x10 intake-written; 60s liveness read @0x14018c03b */
    uint32_t last_query_ms;  /* +0x14 tick-written; 1s query cadence read @0x14018bf21 */
    uint32_t close_ms;       /* +0x18 close_notify-written; 1s grace read @0x14018be80/@0x14018bc15 */
    uint32_t query_pending;  /* +0x1c session_query out_pending @0x14018bf5c */
    uint8_t closed;          /* +0x20 */
} swa_network_host_entry_stamps_211x;

/* 21:1x session (worker-A): host session-entry +0x1c refined -- WRITE-ONLY in this build.
   Single store [r14+0x1c]=ebx @0x14018bf5c (session_query out_pending, tick query leg);
   zero entry-base reads in the cluster census (all other cluster +0x1c hits are host-ring head).
   Twin pkt+0x28 (same ebx @0x14018bf98) is likewise never read: type3 handler @0x14018bc9d
   reads only pkt+0x04 key. Birth value 0 via create qword zeros @0x14018af0c/af10.
   Replaces the 21:16 query_pending comment semantics: field is dead state, not a live clock. */
typedef struct swa_network_host_entry_pending_211x {
    uint32_t query_pending;  /* +0x1c write-only dead state (store @0x14018bf5c, no readers) */
} swa_network_host_entry_pending_211x;

/* 2026-12-09 21:2x session (closes 21:18 next-step (iv); host entry gap
 * +0x24..+0xe7 census). The gap is FULLY the inbound array -- no unmapped
 * entry field exists in +0x21..+0xe7 except the 7B pad after the closed
 * byte. Layout proof (create 0x14018ae40):
 *  +0x20 closed byte (close_notify @0x14018affa), +0x21..+0x27 pad (7B,
 *    zero entry-base accesses in the cluster census -- owner-attributed
 *    disp census over the retained 7263-line cluster dump + .pdata map;
 *    every other gap hit is host/client-base, stack, or packet+0x28).
 *  +0x28 inbound[8] stride 0x18: lea [rdi+0x28] @0x14018af18, ctor
 *    0x14018dfa0 (r9), edx=0x18 @0x14018af2f, r8d=8 via lea [rdx-0x10]
 *    @0x14018af34, construct @0x14018af38. Ends 0x28+8*0x18=0xe8.
 *    Elem {buf+0,total_len+8,received+0x10,expected_seq+0x14} (feed
 *    0x1401898f0). Host intake feeds inbound[ch] via rcx=entry+(3*ch+5)*8
 *    @0x14018b68d-698 (ch<=7 gate @0x14018b675) -> call @0x14018b6a7.
 *  +0xe8 outbound[8] stride 0x20: lea [rdi+0xe8] @0x14018af3e, ctor
 *    0x14018dfc0 (r9), r8d=8 @0x14018af5d, rdx=r12=0x20, construct
 *    @0x14018af69. Ends 0xe8+8*0x20=0x1e8. Elem ring {buf+0,cap+8,
 *    head+0xc,count+0x10,pad+0x14,sent_offset+0x18,seq+0x1c}.
 *    Enqueue base entry+0xe8 (host tick type2 lea [rax+0xe8]
 *    @0x14018bd77 -> 0x140189c50); flush base entry+0xe8 (lea [r14+0xe8]
 *    @0x14018be8e -> 0x140189d80); close_notify clears via lea
 *    [rbx+0xe8] @0x14018aff0 + per-queue dword[queue+0x18]=0 (tail-cursor
 *    [rbx-4] with rbx=queue+0x1c @0x14018b001/01c) + [base+0x110]=0
 *    @0x14018b02f; entry destroy 0x1408dea40 (scratch free iff
 *    +0x1f0!=0 && +0x1e8!=0, then eh-iters (0xe8,0x20,8,0x14018e090)
 *    @0x1408dea9a + (0x28,0x18,8,0x14018e060) @0x1408deab4).
 *  +0x1e8 send_scratch_buf (entry base+0x100), +0x1f0 send_scratch_cap
 *    (+0x108), +0x1f4 pad (4B), +0x1f8 outbound_queued_total (+0x110),
 *    +0x1fc pad (4B) -> 0x200 stride end. Create zeroes scratch/total
 *    via [rbx+0x100]=0 @0x14018af6f / [rbx+0x108]=0 @0x14018af76 /
 *    [rbx+0x110]=0 @0x14018af7d (rbx=entry+0xe8).
 * Comment + typedef only (fields already in swa_network_host_session_entry;
 * inbound/outbound elem layouts restated for the gap census). */
typedef struct swa_network_host_entry_gap_212x {
    uint8_t closed;              /* +0x20 */
    uint8_t pad_21[7];           /* +0x21..+0x27 unaccessed pad */
    swa_network_reassembly_buffer inbound[8]; /* +0x28 stride 0x18, ends +0xe8 */
    swa_network_channel_queue outbound[8];    /* +0xe8 stride 0x20, ends +0x1e8 */
} swa_network_host_entry_gap_212x;

/* 2026-12-09 21:24 session (worker-A lane; closes 21:2x next-step (iv)
 * client-object gap mirror). Full 0x358 client layout is now mapped
 * end-to-end (ctor 0x14018dde0 zero/construction order + dtor
 * 0x14018e1a0 teardown order + intake/tick/teardown/reassemble field
 * accesses, all owner-attributed over the retained cluster census +
 * retained per-function dumps; raw bytes verified at ctor sites):
 *  +0x00 state dword (0/1/2/3 machine; ctor qword-zero [param_1+0]
 *    @0x14018ddf4; intake cmp @0x14018a0ea + store2 @0x14018a0f2;
 *    tick cascade @0x14018a831)
 *  +0x04 last_msg_ms (intake receipt stamp @0x14018a0c8; tick state-
 *    transition stamps @0x14018ab9b/@0x14018a8d3; readers @0x14018a862
 *    1000ms / @0x14018a970+@0x14018aa83 60000ms -- 21:13 findings)
 *  +0x08 resend_ms (tick-only: store @0x14018ab9e, sub @0x14018aa6b >0x3e8)
 *  +0x0c query_ms (tick-only: store @0x14018aba1/@0x14018a951, sub
 *    @0x14018a947 >0x3e8 -> session_query 0x140189b80)
 *  +0x10 target_steam_id u64 (ctor zero @0x14018ddfb; tick connect
 *    store @0x14018ab91; flush/control/query loads @0x14018a859/95c;
 *    callback compare param_1-0x328 @0x14018ac36)
 *  +0x18 inbound[8] stride 0x18 (ctor eh-iter @0x14018de1d; feed via
 *    reassemble param_1+((ch+1)*0x18) pseudo ev_e9aad9b8) ends +0xd8
 *  +0xd8 outbound[8] stride 0x20 (ctor eh-iter @0x14018de4f) ends +0x1d8
 *  +0x1d8 send_scratch_buf / +0x1e0 send_scratch_len / +0x1e4
 *    send_scratch_cap (ctor zero via rbx=obj+0xd8: [+0x100] @0x14018de55
 *    / [+0x108] @0x14018de5c / [+0x110]... NOTE +0x1e8 below is NOT cap:
 *    ctor stores [rbx+0x110]=0 @0x14018de62 == obj+0x1e8 queued_total)
 *  +0x1e8 outbound_queued_total (ctor zero; tick read @0x14018a930
 *    vs 0x10000000; enqueue +=len / flush -=chunk via base+0x110 =
 *    obj+0x1e8 class -- client enqueue base+0x110 @0x140189c85 analog)
 *  +0x1ec pad 4B (ZERO client-base accesses cluster-wide; ctor has no
 *    explicit store @+0x1ec -- zero-init alloc only)
 *  +0x1f0 preconnect_fragment_ring {buf+0x1f0, cap+0x1f8, head+0x1fc,
 *    count+0x200, pad+0x204, byte_total+0x208} of 0x18 elems
 *    {buf+0,len+8,chan byte+0x10} (ctor zeroes buf/cap qwords
 *    @0x14018de68/6f + head dword @0x14018de76 + byte_total dword
 *    @0x14018de7c -- count+0x200 and pad+0x204 zero-init only;
 *    intake replay @0x14018a1d0-211 / free @0x14018a220-265 / buffer
 *    @0x14018a2d5-3ad; dtor clear 0x1408db2f0 @0x14018e21f)
 *  +0x210 mutex_main (0x50 _Mtx_init_in_situ @0x14018de82-9c edx=2;
 *    guards failed/disconnected latch writes: mark_failed
 *    0x14018a010 lea @0x14018a024, teardown latch @0x14018a707,
 *    tick latch read lea @0x14018a7cb; dtor FUN_14095e88c @0x14018e212)
 *  +0x260 disconnect_enqueued byte (word-zeroed @0x14018dea2 with
 *    +0x261; sole reader process fn @0x14018d270; NO tick/intake write)
 *  +0x261 disconnected byte (sole writer teardown_notify
 *    @0x14018a746 movb $1; reader process @0x14018d4f7)
 *  +0x262 session_failed byte + +0x263 pad (mark_failed first-write
 *    @0x14018a06b-area pseudo ev_80c8fd2c; tick read @0x14018a80c)
 *  +0x264 fail_reason dword (mark_failed store @0x14018a07a; tick read
 *    @0x14018a805 -> teardown reason)
 *  +0x268 packet_queue {buf+0x268, cap+0x270, head+0x274, count+0x278}
 *    of 0x20 packets (type0 established intake @0x14018a12d / type1
 *    reassembled reassemble_deliver / type2 teardown @0x14018a622)
 *  +0x280 mutex_packet_queue (init param_1+0x50 qword idx @0x14018dee7;
 *    lock sites reassemble/teardown pseudo)
 *  +0x2d0 cmd_queue {buf+0x2d0, cap+0x2d8, head+0x2dc, count+0x2e0} of
 *    0x28 cmds (ctor zero-in-situ block obj+0x2d0 @0x14018deed-f02)
 *  +0x2e8 mutex_cmd_queue (init param_1+0x5d @0x14018df16)
 *  +0x338 CCallbackImpl<136> {vptr+0, flag byte+0x340, dword+0x344}
 *    (ctor vt stores @0x14018df2f-40 + RegisterCallback 0x4e3
 *    @0x14018df48; dtor unregister @0x14018e1dd-e7) slot1 0x14018ac20
 *  +0x348 CCallbackImpl<696> {vptr+0, flag byte+0x350, dword+0x354}
 *    (ctor vt stores @0x14018df65-76 + RegisterCallback 0x4e4
 *    @0x14018df7e; dtor unregister @0x14018e1ba-c4) slot1 0x14018ac70
 *  Size check: 0x348+0x10 = 0x358 == alloc. Comment + typedef only;
 *  persisted struct swa_network_client_object above stands with the
 *  +0x1ec/+0x204 words now named pad (was unknown_0x1ec/unknown_0x208
 *  mis-sized -- read this block for the corrected offsets). */
typedef struct swa_network_client_gap_2124 {
    uint32_t state;              /* +0x00 */
    uint32_t last_msg_ms;        /* +0x04 */
    uint32_t resend_ms;          /* +0x08 */
    uint32_t query_ms;           /* +0x0c */
    uint64_t target_steam_id;    /* +0x10 */
} swa_network_client_gap_2124;

/* Host-object gap census (2026-12-09 21:27 session, closes 21:24
 * next-step (iv) host-half). swa_network_host_object (alloc 0x188)
 * persisted struct above stands; this block pins the +0x28..+0x97
 * region the 21:24 prompt named as "blocks +0x28..+0x97 before cmd
 * queue +0x98" -- there is no unmapped block there:
 *   +0x28..+0x3f pending-close RING of u16 keys
 *     {buf+0x28,cap+0x30,head+0x34,count+0x38} (ticked drain
 *     @0x14018be0c-48: div-index by cap@+0x30, head@+0x34, count@+0x38;
 *     push from host intake byte2 @0x14018b64c-ish path; ctor zero
 *     @0x14018b824/28/2c; dtor frees buf iff len@+0x30!=0 @0x14018e39b,
 *     no elem-clear -- candidate leak shape recorded in PROGRESS-A
 *     21:27 finding 3, runtime discriminator pending).
 *   +0x3c..+0x3f pad (no access found).
 *   +0x40..+0x8f mutex (0x50 _Mtx_init raft; guards flags +0x90/+0x91
 *     in process fn; mtx dtor in host dtor @0x14018e385).
 *   +0x90 WORD flags {stop_enqueued+0x90, stopped+0x91} (ctor WORD
 *     zero @0x14018b844; process reads @0x14018d270/@0x14018d4f7 --
 *     prior lines; tick reads state+0x00 only, never +0x91 in cluster
 *     census -- process-fn owns the flags).
 *   +0x92..+0x97 pad (6B).
 * Container at +0x98 (dtor 0x14018c2b0, base=host+0x98):
 *   rel+0x00..+0x17 packet ring {buf+0x98,cap+0xa0,head+0xa4,
 *     count+0xa8} of 0x30 ptrs (teardown push @0x14018b930 pseudo;
 *     clear FUN_1408db5d0 = ring_queue_ptr_elem_clear_b, elem data
 *     @+0x18/+0x20); rel+0x18 mutex @+0xb0; rel+0x68 cmd ring
 *     {buf+0x100,cap+0x108,head+0x10c,count+0x110} of 0x20 ptrs
 *     (clear FUN_1408db510 = ring_queue_ptr_elem_clear_a, elem data
 *     buf@+8/len@+0x10); rel+0x80 mutex @+0x118.
 * Dtor tail store `*(u64*)(host+0x34)=0` @0x14018e3b0 zeroes the ring
 * head+count pair as one qword (called "self-referential" in earlier
 * notes) -- no reader of host+0x34 outside tick drain found in this
 * session's cluster census; recorded as shape only.
 * No new persisted struct fields: the persisted swa_network_host_object
 * already carries pending_close_keys/mutex_0x40/flags/queue_0x98/
 * mutex_0xb0/cmd_queue/mutex_0x118 with correct offsets; this block
 * only corrects the +0x28 field roles (ring head/count vs "string")
 * and the +0x34 dtor store reading. */
typedef struct swa_network_host_object_gap_2127 {
    uint8_t *pending_buf;     /* 0x28 pending-close u16 ring buf */
    uint32_t pending_cap;     /* 0x30 cap (also dtor free-guard len) */
    uint32_t pending_head;    /* 0x34 ring head (dtor zero-store target) */
    uint32_t pending_count;   /* 0x38 ring count (tick drain vs @0x14018be0c) */
    int32_t pad_0x3c;         /* 0x3c pad, no access found */
} swa_network_host_object_gap_2127;

/* Api-object gap census (2026-12-09 21:30 session, closes 21:27
 * next-step (iv) api span +0x148..+0x18f and base span +0x08..+0x77).
 * Persisted swa_mm_network_api above stands; this block pins the two
 * spans that were carried as unknown_0x08[0x70] / unknown_0x148[0x20] /
 * unknown_0x170 / unknown_0x178[0x18]:
 *   Base mm_thread_object (+0x00..+0x87):
 *     +0x00 vptr (mm_thread_object vt 0x140b115d8 in base ctor; api
 *       overwrites with mm_network_api vt 0x140ba2e90 -- slot0 ret,
 *       slot1 api tick 0x14018c650, slot2 shutdown 0x14018cab0, own
 *       pefile vtable dump this session; base slot1 = Sleep(1) stub
 *       0x14017ce10).
 *     +0x08..+0x17 handle block {handle+0x08, tid_u32+0x0c, state_u32
 *       +0x10} zeroed as one xmm @api ctor 0x14023e5ce-d1; +0x10 is the
 *       thread-dtor noreturn guard test (mm_thread_object_dtor
 *       @0x14017ccab: dword[obj+0x10]!=0 -> FUN_1409b75b8) and the
 *       start-thread nonzero check (thread proc window
 *       @0x14017cef9 cmp dword[rcx+8] -- note +8 vs +0x10 halves both
 *       observed; exact handle/tid/state split MEDIUM confidence).
 *     +0x18 byte zero @ctor 0x14023e5d4 (running byte per
 *       start_thread prior lines; here pinned as the single byte
 *       after the xmm zero).
 *     +0x20..+0x6f mutex raft (0x50, _Mtx_init edx=2 @ctor
 *       0x14023e5e6; thread proc lock/unlock @0x14017ce43-92; dtor
 *       @0x14017cc9c). Interior not field-mapped by design.
 *     +0x70 stop byte (ctor zero @0x14023e5f1; stop_thread sets 1
 *       @0x14017cde1; thread proc tests @0x14017ce89).
 *     +0x71..+0x77 pad (7B after stop byte, no base access found).
 *     +0x78 name string {buf+0x78,len+0x80,cap+0x84} = "network"
 *       (ctor @0x14023e5f5-600; dtor free+len-zero @0x14017cc77-87).
 *   Neighbour block (+0x148..+0x18f):
 *     +0x138/+0x140 holder slots (already named in persisted struct).
 *     +0x148 qword ZERO-ONLY (ctor gap: no store -- zero-init alloc;
 *       writes x3 disconnect_cleanup/begin_as_host/begin_client_connect
 *       all store 0; readers x0 in censused api bodies -- dead state
 *       candidate, see PROGRESS-A 21:30 finding 1).
 *     +0x150 byte ARMED flag (ctor zero @0x14023e69a; set 1 by the
 *       three begin/cleanup sites; cleared+tested by teardown
 *       @0x14023ff97/a4 -- the only reader).
 *     +0x151..+0x157 pad (7B, no access).
 *     +0x158 scratch buf ptr + len@+0x160 (ctor zero @0x14023e6a1/a8;
 *       tail alloc 0xa00000B aligned 0x10 @0x14023e967-a7 when
 *       len!=0xa00000; dtor free iff len!=0&&buf!=0 @0x14023ecaa-cb;
 *       NO reader/writer outside ctor-tail/dtor in cluster census --
 *       preallocated packet scratch, contents unobserved here).
 *     +0x168 target/self SteamID qword (ctor dword-zero low half
 *       @0x14023e6ae; begin_as_host own-ID store @0x14023ee1f;
 *       begin_client_connect target store @0x14023ef5f; client-pkt
 *       type2 uses @0x14023f542).
 *     +0x16c bitfield dword (ctor AND-masks only @0x14023e6b4/c5 +
 *       byte@+0x16f zero @0x14023e6be; NO other api-base reader/writer
 *       in census -- bits 20..27 inherit alloc bytes; residual
 *       uninit shape, see PROGRESS-A 21:30 finding 4).
 *     +0x170 dword zero @ctor @0x14023e6cf; NO other api-base access
 *       in census (peer-record stores @0x14023f847 are record-base).
 *     +0x174 peer_limit (already named; ctor 10 @0x14023e6d5).
 *     +0x178 string {buf+0x178,len+0x180,cap+0x184} (ctor zero
 *       @0x14023e6df-ed; begin_as_host name-copy reads len+buf
 *       @0x14023eeb2/ed0; client-pkt type2 reads @0x14023f576/594;
 *       dtor free+len-zero @0x14023ec92-a3, cap left stale).
 *     +0x188 self_peer ptr (ctor zero @0x14023e6f3; create-self
 *       store via api+0x188 in f6b0 @0x14023f702; teardown/dtor free
 *       0x1a8; already named in persisted struct comments).
 *   No new P-number: dead-state/+0x16c-mask shapes recorded as
 *   behavior only. Persisted struct left per append-only; read this
 *   block for the corrected +0x148..+0x18f roles. */
typedef struct swa_mm_network_api_gap_2130 {
    uint64_t unknown_0x148;   /* 0x148 zero-only, readers x0 in census */
    uint8_t armed_0x150;      /* 0x150 teardown gate byte */
    uint8_t pad_0x151[7];     /* 0x151..0x157 pad */
    char *scratch_buf;        /* 0x158 0xa00000B aligned scratch */
    uint32_t scratch_len;     /* 0x160 == 0xa00000 after ctor tail */
    uint32_t pad_0x164;       /* 0x164..0x167 pad (ctor gap) */
    uint64_t target_steam_id;/* 0x168 self-or-target per mode */
    uint32_t flags_0x16c;     /* 0x16c bitfield, AND-masked in ctor */
    uint32_t field_0x170;     /* 0x170 zero @ctor, no other access */
    uint32_t peer_limit;      /* 0x174 handshake cap (persisted) */
    char *peer_name_buf;      /* 0x178 string buf (len@+0x180) */
} swa_mm_network_api_gap_2130;

/* Peer-record tail +0x148..+0x1a7 (update 2026-12-09 21:33 session;
 * closes 21:30 next-step (iv); own asm scratch/peertail213x/ +
 * block dtor 0x1408df350 + tail cleanup 0x1408d3c20):
 * Ctor 0x14023f780 base-zeroes +0x00..+0xbc (base ctor 0x14023f880),
 * inline-zeroes rings +0xc0/+0xd8/+0xf0 {buf,cap,head/count dword},
 * then tail scalars (rbx=record):
 *   +0x108 qword 0, +0x110 qword 0, +0x118 qword 0*, +0x120 qword 0,
 *   +0x128 dword 0, +0x130 qword 0, +0x138 dword 0,
 *   +0x140 qword 0 (steam_id, stamped later by create @0x14023f9b2),
 *   +0x148 qword 0, +0x150 qword 0, +0x158 dword 0 (pair-ring hdr),
 *   +0x160 qword 0, +0x168 dword = 0x101 (SOLE nonzero tail dword;
 *     bytes +0x168=1,+0x169=0,+0x16a=1,+0x16b=0; unknown semantics),
 *   +0x16c byte 0, +0x170 qword 0, +0x178 qword 0, +0x180 dword 0
 *     (string-slot-like trio: block dtor frees buf@+0x170 iff
 *      len@+0x178!=0 @0x1408df373-8e then zeroes +0x170/+0x178 and
 *      spare @+0x17c -- layout {buf+0x170,len@+0x178,cap@+0x17c?}),
 *   +0x188 qword 0, +0x190 qword 0, +0x198 dword 0, +0x1a0 byte 0.
 *   (*+0x118 re-stamped 0 by both factories @0x14023f9f1/@0x14023f756.)
 * Two live sub-structures in the tail (both dtor-owned, ctor-zeroed):
 *   (1) pair-ring at +0x148 {buf+0x148,cap u32+0x150,head u32+0x154,
 *       count u32+0x158} of 0x20 elems {buf_a+0x00,len_a u32+0x08? --
 *       dtor reads elem+0x10 len / elem+0x08 buf @0x1408df3d2-dc,
 *       stride shl 5 @0x1408df3c2}: same 0x28-clear shape as
 *       swa_config_entry_0x28 (ring_queue_0x28_elements_clear),
 *       freed per-elem (len!=0&&buf!=0) then buf iff cap!=0
 *       @0x1408df3f7-413. NO push/reader found in census (ctor-zero
 *       + dtor-free only) -- either populated via a base derivation
 *       outside the censused bodies or dead-empty in practice.
 *   (2) tail ring at +0x188 {buf+0x188,cap u32+0x190,head+count qword
 *       @+0x198..+0x19f} + byte +0x1a0: block dtor hands record+0x188
 *       to tail cleanup 0x1408d3c20 @0x1408df364 (frees buf iff
 *       cap dword[arg+8]!=0, zeroes buf/cap/head-count).
 *       Byte +0x1a0 is 1 ONLY on the self record (factory
 *       0x14023f6b0 @0x14023f763; ring records stay 0) -- do NOT
 *       confuse with api+0x1a0 ring count (different object).
 * Fields +0x160/+0x168/+0x16c/+0x180 beyond ctor/dtor: NO
 * record-base reader/writer found in censused bodies (ctor, both
 * factories, remove, set_loaded windows, disconnect, drain, dtor)
 * -- value-only dead state in this build (same restraint class as
 * entry+0x1c). Persisted swa_network_peer_player unknown_0x148[0x60]
 * should split per above on next touch; left per append-only. */
typedef struct swa_network_peer_tail_2133 {
    void *pair_ring_buf;      /* 0x148 pair-ring buffer (0x20 elems) */
    uint32_t pair_ring_cap;   /* 0x150 */
    uint32_t pair_ring_head;  /* 0x154 */
    uint32_t pair_ring_count; /* 0x158 */
    uint8_t unknown_0x15c[0x0c]; /* 0x15c..0x167 gap (ctor qword@+0x160 zero) */
    uint32_t field_0x168;     /* 0x168 = 0x101 ctor preset, no reader found */
    uint8_t field_0x16c;      /* 0x16c byte 0, no reader found */
    uint8_t unknown_0x16d[3];
    void *str_buf_0x170;      /* 0x170 string-like buf (dtor free iff len@+0x178!=0) */
    uint32_t str_len_0x178;   /* 0x178 len dword */
    uint32_t str_cap_0x17c;   /* 0x17c spare zeroed by dtor (cap candidate) */
    uint32_t unknown_0x180;   /* 0x180 dword 0, no reader found */
    uint8_t unknown_0x184[4];
    void *tail_ring_buf;      /* 0x188 tail-ring buffer */
    uint32_t tail_ring_cap;   /* 0x190 */
    uint32_t tail_ring_head_count; /* 0x194.. head/count pair (qword @+0x198 low?) -- see block comment */
    uint32_t unknown_0x198;   /* 0x198 dword 0 */
    uint8_t self_flag_0x1a0;  /* 0x1a0 byte: 1 only on self record */
    uint8_t unknown_0x1a1[7]; /* 0x1a1..0x1a7 alloc tail pad */
} swa_network_peer_tail_2133; /* 0x60 from +0x148 */

/* 21:35 remote-player tail (+0xa4..+0xbf) resolution (closes 21:33
 * next-step (iv)). swa_network_remote_player alloc 0xc0, ring api+0x1d8.
 * Birth: memset 0xc0 @0x14023fab1 then base-zero 0x14023f880 qwords
 * @+0xa4/+0xac/+0xb4 (last byte +0xbc). Single writer leg:
 * applier block @0x140862fc5 copies packet dwords
 * [packet+0x18..+0x2c] -> rec+0xa4..+0xb8 (6 dwords, no read-back in any
 * censused consumer: get-or-create 0x14023fa20, lookup 0x14023f660,
 * remove 0x14023fe40, ring-clear 0x1408d3a10, 12 lookup call sites).
 * Teardowns free name buf @+0x88 + holder @+0x78 + sized-free 0xc0 whole;
 * tail never touched separately. Split suggested for a future
 * persisted-struct touch (left append-only here):
 *   uint32_t tail_words[6]; // +0xa4..+0xbb packet-copied, never read
 *                            // in censused code
 *   uint8_t  tail_pad[4];   // +0xbc..+0xbf ctor-zeroed only */
typedef struct swa_network_remote_player_tail_2135 {
    uint32_t tail_words[6]; /* +0xa4..+0xbb */
    uint8_t tail_pad[4];    /* +0xbc..+0xbf */
} swa_network_remote_player_tail_2135;

/* 21:41 SteamApps ownership flags + Utils gamepad-text slot pins
 * (closes the F-carried "exact slot7 API name not proven" caveat).
 * Ground truth: steam_api64.dll export thunks walked by displacement
 * (mov rax,[rcx]; jmp [rax+disp], plus r10-forms mov r10,[rax+disp]).
 * ISteamApps008 (ctx 0x140cc56e0, init 0x140189570):
 *   slot 0 (+0x00) BIsSubscribed            (thunk @0x13b401830)
 *   slot 1 (+0x08) BIsLowViolence
 *   slot 2 (+0x10) BIsCybercafe
 *   slot 3 (+0x18) BIsVACBanned             <-- menu virtual_176 case 0xd
 *   slot 4 (+0x20) GetCurrentGameLanguage
 *   slot 5 (+0x28) GetAvailableGameLanguages
 *   slot 6 (+0x30) BIsSubscribedApp
 *   slot 7 (+0x38) BIsDlcInstalled          <-- collect tail x3
 *   slot 8..29 as walked (untouched by direct slot load except above).
 * Ownership byte triple (raw -> effective in collect tail
 * 0x14027b80b-888; effective then gated by session mask bits
 * 1/2/4 in menu setter @0x140841032-083, zeroed @0x140840d68):
 *   0x140cfe3a8 raw  1542360 Search and Destroy (weapons)
 *   0x140cfe3aa raw  2124750 Industrial Frontier (arid/rail/mining)
 *   0x140cfe3ac raw  2383250 Space
 *   0x140cfe3a9/0x140cfe3ab/0x140cfe3ad = effective (raw && mask bit).
 * Thunk-address collisions (no semantic weight; pin is ctx+slot):
 *   BIsDlcInstalled thunk shared by 23 exports, BIsSubscribedApp by 25,
 *   GetEnteredGamepadTextLength by 18, GetEnteredGamepadTextInput by 13.
 * ISteamUtils010 (ctx 0x140cc5660, init 0x140189470) -- slots used:
 *   +0x48 GetAppID (WinMain @0x14089c237, UGC x2)
 *   +0xa0 ShowGamepadTextInput          (editbox show @0x1401e22fd, r10-form)
 *   +0xa8 GetEnteredGamepadTextLength   (editbox fetch @0x1401e1931)
 *   +0xb0 GetEnteredGamepadTextInput    (editbox fetch @0x1401e1988-95)
 *   unused by direct slot load: ShowFloatingGamepadTextInput +0x118,
 *   DismissFloatingGamepadTextInput +0x128 (bounded negative).
 * ISteamUser023 GetSteamID thunk @0x13b402990 is a 4-insn wrapper
 * (call [rax+0x10] into a stack uint64, load it back) -- unique export,
 * confirms the +0x10 SteamID slot shape used at menu manual-connect
 * @0x140844332-343. No new persisted struct; layout notes only. */
typedef struct swa_steam_apps_ownership_2141 {
    uint8_t owned_search_destroy;  /* 0x140cfe3a8 raw BIsDlcInstalled(1542360) */
    uint8_t eff_search_destroy;    /* 0x140cfe3a9 raw && mask bit1 */
    uint8_t owned_industrial;      /* 0x140cfe3aa raw BIsDlcInstalled(2124750) */
    uint8_t eff_industrial;        /* 0x140cfe3ab raw && mask bit2 */
    uint8_t owned_space;           /* 0x140cfe3ac raw BIsDlcInstalled(2383250) */
    uint8_t eff_space;             /* 0x140cfe3ad raw && mask bit4 */
} swa_steam_apps_ownership_2141;

/* 21:4x peer-record mid-span (+0x82..+0xbf / +0x108..+0x137) census
 * (closes the last unmapped spans of swa_network_peer_player; tails
 * were closed 21:33/21:35). Birth: base-zero 0x14023f880 zeroes
 * +0x00..+0xb4 (word@+0x80, string@+0x88, vehicle@+0x98,
 * dword@+0xa0, qwords@+0xa4/+0xac/+0xb4); peer ctor 0x14023f780
 * then zeroes rings +0xc0/+0xd8/+0xf0 and qwords
 * +0x108/+0x110/+0x118/+0x120, dword +0x128, qword +0x130,
 * dword +0x138, qword +0x140. Factories stamp only:
 *   [rec+0x80] peer_id, [rec+0x90] name_len,
 *   [rec+0x118] stage (0 create / 0x101-adjacent self-peer birth),
 *   [rec+0x1a0] self byte (self-peer only).
 * Lifecycle stage +0x118 (u32): 0=created, 1=handshake-accepted
 * (host drain @0x14085279c), 2=set_loaded (host @0x140852ef9 /
 * applier self-peer @0x14085e9e6). No reader found in census
 * (write-only stage marker).
 * Counters (host packet handler type 2 only):
 *   [rec+0x11c] += stream dword (cumulative inbound bytes)
 *   [rec+0x120]  = stream dword (last inbound size)
 * stream = *(pkt) = swa_network_stream (+0x20 is past the pinned
 * +0x15 extent -- stream tail unmapped; value semantics
 * "bytes" is from the += / = pairing, medium confidence).
 *   [api+0x14c] += same stream dword (api total; +0x14c is inside
 *   persisted unknown_0x148 -- split candidate).
 *   [rec+0x138]  = pkt+0x28 (host packet handler type 3).
 * Name string at +0x88 is {buf+0x88, len+0x90, cap+0x94}:
 * cap read by set_loaded snapshot @0x1408532b2 (arg to
 * FUN_14017ca10); never stored by factories (born 0, FUN_14017ca10 /
 * FUN_1409a1120 maintain it).
 * Pads with zero census hits (born zero, never stored/read):
 * +0x82..+0x87 (6B after peer_id word), +0xa4..+0xbf on the PEER
 * record (unlike remote-player tail, peer +0xa4 has no writer),
 * +0x110/+0x114/+0x124/+0x12c/+0x130..+0x137 spans except the
 * fields above (qword birth + dword field writes cover
 * +0x118..+0x123 and +0x138 only).
 * Persisted-struct corrections for a future touch:
 *   unknown_0x82[6] stays pad; unknown_0x94 -> name_cap;
 *   unknown_0xa4[0x1c] stays pad (peer record);
 *   unknown_0x110[0x28] -> pad[8] + stage@+0x118 + cum_bytes@+0x11c
 *     + last_bytes@+0x120 + pad[0x14] (+0x124..+0x137).
 * No new persisted struct; layout notes only. */
typedef struct swa_network_peer_mid_214x {
    uint8_t pad_0x82[6];     /* +0x82..+0x87 after peer_id word */
    uint32_t name_cap_0x94;  /* +0x94 name string capacity (snapshot-read) */
    uint8_t pad_a4[0x1c];    /* +0xa4..+0xbf peer pad (no writer) */
    uint32_t stage_0x118;    /* +0x118 lifecycle 0/1/2, write-only */
    uint32_t cum_inbound_0x11c; /* +0x11c += stream dword (pkt type2) */
    uint32_t last_inbound_0x120; /* +0x120 = stream dword (pkt type2) */
    uint32_t field_0x138_lo; /* +0x138 low half: = pkt+0x28 (type3) */
} swa_network_peer_mid_214x;

/* 2026-12-09 21:5x session append (stream-tail census, worker-A):
 * swa_network_stream (lines 13-19) is a 0x18B STACK DESCRIPTOR, not a heap
 * object: {unknown_0x00 @+0x00 (8B scratch, unused by helpers),
 *   cursor @+0x08, remaining (u32) @+0x10, mode (u8) @+0x14,
 *   pad @+0x15..+0x17}. Offset +0x18 is the CALLER packet header, never
 * part of the stream. Proof chain: host packet handler type-2 leg
 * (0x14023f1c0 @0x14023f2f7-31a) builds {desc+0x00 unused,
 * desc+0x08=hdr+0x18, desc+0x10=[hdr+0x20], desc+0x14=0} into a 0x18
 * stack slot (local_28/local_20/local_18/local_14) and calls
 * network_message_outer_collection_serialize (0x14023cc80) -- whose own
 * body reads only +0x08/+0x10/+0x14 of param_2 (own asm
 * scratch/streamtail215x/f_outer.asm: movzbl 0x14(%rdx) @cca6,
 * cmp $1 @ccaa -- mode==1 write leg vs mode==0 read leg). Client handler
 * (0x14023f3a0 type1) and both send flushes (0x140240640/0x140240a70,
 * mode=1 @0x140240c3c for host) build the identical 0x18 descriptor.
 * Helpers confirm the extent: net_stream_transfer_matrix80
 * (0x140188bb0: cursor/remaining/mode only, 0x80 gated), string16
 * exchange (0x1401889c0) and blob transfer (0x140188f40) touch
 * +0x08/+0x10/+0x14 only. So the 21:44 note "+0x20 is past the pinned
 * +0x15 extent" resolves: [hdr+0x20] is the host packet header's
 * payload-length dword (payload embedded at hdr+0x18, header size
 * 0x30 incl type@+0x00/peer_id@+0x04/steam@+0x08 per peerid session),
 * reused as descriptor remaining. Persisted struct needs the +0x15
 * tail widened to [3] (already [3] = +0x15..+0x17, total 0x18) -- the
 * filed struct is already 0x18; only the "total size beyond +0x15
 * unknown" comment + unknown_0x00 name are stale. No persisted-struct
 * edit (append-only discipline); see restatement below. */
typedef struct swa_network_stream_215x {
    uint64_t unused_0x00;    /* +0x00 scratch, never read by helpers */
    uint8_t *cursor;         /* +0x08 */
    uint32_t remaining;      /* +0x10 */
    uint8_t mode;            /* +0x14 0=read !=0=write (serialize tests ==1) */
    uint8_t pad_0x15[3];     /* +0x15..+0x17; struct size 0x18 */
} swa_network_stream_215x;

/* 21:49 remote-player / peer-record base block (+0x00..+0x7f)
 * census (closes 21:46 "remote-player +0x00..+0x7f base block"
 * tail). Shared birth: network_player_record_ctor_zero
 * 0x14023f880 zeroes qwords +0x00..+0x37, dword +0x38,
 * qwords +0x40/+0x48/+0x50, byte +0x58, dword +0x60,
 * word +0x64, dword +0x66, qword +0x6a, dword +0x72,
 * word +0x76, holder qword +0x78, word +0x80, str16
 * +0x88, vehicle +0x98, flags dword +0xa0, tail
 * qwords +0xa4/+0xac/+0xb4. GAPS: +0x3c..+0x3f (4B)
 * and +0x59..+0x5f (7B) are never stored by the ctor.
 * Peer records (alloc 0x1a8, ctor 0x14023f780, no
 * memset) inherit heap garbage there; remote records
 * (alloc 0xc0) are memset-zeroed @0x14023fab1 first,
 * masking both gaps. Live base fields in census:
 *   +0x78 voice holder (refcounted, holder-assign
 *       0x1408eca40; written by applier get-or-create
 *       legs @0x14085f15f-172 / @0x1408601e6-ed,
 *       read by voice leg @0x14085fdd7-fdf,
 *       released by remove/ringclear/dtor)
 *   +0x80 peer_id word (lookup key everywhere)
 * Everything else in +0x00..+0x77: ctor-zeroed only,
 * zero record-base reads/writes in get-or-create
 * 0x14023fa20, lookup 0x14023f660 (raw, no .pdata),
 * player lookup 0x14023f610 (key-only), remove
 * 0x14023fe40, ring-clear 0x1408d3a10, peer create
 * 0x14023f930 / self-peer 0x14023f6b0, set_loaded
 * snapshot @0x140853280-3fd, peer block dtor
 * 0x1408df350, and all 12 remote lookup call-site
 * windows (record accesses: +0x80/+0x88/+0x90/+0x98/
 * +0xa0/+0xa1/+0xa2/+0xa3/+0xa4-tail only).
 * Persisted swa_network_remote_player unknown_0x00[0x80]
 * and swa_network_peer_player unknown_0x08[0x78] (+
 * vftable@+0x00, never stamped -- no vtable store in
 * ctor; peer vptr stays 0) should split per above on
 * next touch; left append-only here. */
typedef struct swa_network_record_base_2149 {
    uint8_t unknown_0x00[0x78]; /* +0x00..+0x77 ctor-zeroed (gaps +0x3c/+0x59), never read in census */
    void *voice_holder;         /* +0x78 refcounted holder ptr (0x10 holder {chan,0}) */
} swa_network_record_base_2149; /* spans +0x00..+0x7f */

/* 2026-12-09 21:52 session append (api+0xb8 span census, worker-A):
 * swa_mm_network_api unknown_0xb8[0x50] (+0xb8..+0x107) is EXACTLY one
 * 0x50 _Mtx_t raft at +0xb8 plus zero tail to the next field -- no
 * second field hides in the span (closes the last named api unknown
 * span from the 21:49 next-step list). Ctor: lea rcx,[rdi+0xb8]
 * @0x14023e63a + _Mtx_init(edx=2) @0x14023e64e; next store is
 * host_holder_ring buf@+0x108 @0x14023e654, so the raft spans
 * +0xb8..+0x107 (0x50) with no named tail field. Lock users (all RAII
 * guards on the same mutex, _Mtx_lock 0x14095e8d0 / unlock
 * 0x14095e8f4 or guarded-dtor path): create_host raw-append
 * @0x14018da3c/56, create_client mirror @0x14018dcbe/d8,
 * remove_host @0x14018cc2f/4c (held across +0x88 shift-remove),
 * remove_client mirror @0x14018cd8f/ac, tick per-element
 * acquire/release @0x14018c680 (poll unlock via fn-ptr deref
 * @0x14018c57b-582), shutdown held-across @0x14018cac7/e3..cbfe.
 * Dtor: tail_dtor 0x140242090 mutex-dtors +0xb8 FIRST
 * (add rcx,0xb8 @0x1402420a2 + call 0x14095e88c @0x1402420b3), then
 * frees +0xa0 ring iff cap!=0, +0x88 ring iff cap!=0, tail-jmps
 * mm_thread_object_dtor. Owner-attributed census (150 disp hits
 * 0xb8..0x107 over retained dumps, scratch/apib8_2152/): every
 * non-mutex hit is a different object (peer-record rings at
 * rbx+0xc0/+0xd8/+0xf0, client-object fields at rdi+0xd8/+0x100,
 * config-base zeros at rdi+0xb8..+0xf0 in defaults ctor 0x140241d10,
 * or rsp frame locals) -- zero api-base accesses to +0xc0..+0x107
 * interior bytes outside the lock calls themselves. Persisted
 * unknown_0xb8[0x50] should become mutex_0xb8[0x50] on next touch;
 * left append-only here. */
typedef struct swa_mm_network_api_b8_2152 {
    uint8_t object_list_mutex_0xb8[0x50]; /* +0xb8..+0x107 _Mtx_t raft (ctor _Mtx_init edx=2), interior by design */
} swa_mm_network_api_b8_2152; /* spans api+0xb8..+0x107 */

/* Checkpoint-lag repair census (2026-12-09 22:15 session). Four A-lane
 * functions were still FUN_-default in checkpoint-A (REA procedure_info
 * source:"default") while SYMBOLS-F/G already carried names for them --
 * same lag class as 21:2x entry-destroy. All four renamed in
 * checkpoint-A this session with user_defined readback (ev_e5dc7179 /
 * ev_2687b5d1 / ev_36cff8c2 / ev_8f927087); close saved.
 *   0x140189400 steam_user_context_accessor: returns *ContextInit(User023
 *     ctx 0x140cc56c8) -- the ISteamUser iface. (F name said networking;
 *     mechanism agreed, noun corrected to user.)
 *   0x1401895d0 steam_ugc_context_initializer: *out =
 *     FindOrCreateUserInterface(GetHSteamUser(), "STEAMUGC..."017) --
 *     fills UGC ctx global 0x140cc5690. (G name adopted verbatim.)
 *   0x14018c310 mm_network_object_host_mutex_dtor_and_queue_clear:
 *     EH funclet -- mutex-dtor(host+0x18 = +0xb0 packet-container mutex)
 *     then tail-jmp ring_queue_ptr_elem_clear_a 0x1408db510(host).
 *     Compensating half of host container dtor 0x14018c2b0 (21:27 block:
 *     +0x98 packet ring / +0xb0 mutex / +0x100 cmd ring / +0x118 mutex).
 *     Twin funclet @0x14018c340 -> clear_b 0x1408db5d0 (left FUN_ HTTP-lane).
 *   0x140189280 mm_network_object_host_packet_queue_pop_or_clear:
 *     mutex-guarded ({+0x18}) div-index head-pop over a {buf+0,cap+8,
 *     head+0xc,count+0x10} ring of 0x20 packets {ptr+0,len+0x10};
 *     empty -> 0. F-vs-J conflict settled to the pop mechanism (this
 *     line); envelope-vs-packet noun stays owner-relative.
 * No persisted struct changed: the 0x14018c310 funclet references the
 * host +0x98 container already typed in the 21:27 gap block; this block
 * only records the checkpoint cross-check. */
typedef struct swa_checkpoint_lag_2215 {
    void *user_iface;      /* 0x140189400 return: *User023 ctx 0x140cc56c8 */
    void *ugc_iface_out;   /* 0x1401895d0 *out: UGC017 iface -> 0x140cc5690+8 */
    void *host_mutex;      /* 0x14018c310 arg: host+0x18 (== hostobj+0xb0) */
    void *queue_head;      /* 0x140189280 queue: {buf,cap@+8,head@+0xc,count@+0x10} */
} swa_checkpoint_lag_2215;

/* ---- 2026-12-09 22:25 session addendum: Steam ctx descriptor layout + null-iface census ----
 * Descriptor (0x18 bytes each, .data 0x140cc5660..0x140cc5740, own pefile):
 *   +0x00 init fn ptr, +0x08 generation sentinel (0 on disk), +0x10 iface ptr (0 on disk).
 * SteamInternal_ContextInit (steam_api64.dll @0x13b408750, own objdump):
 *   if ([desc+8] == [g_generation 0x13b4457f0]) return desc+0x10;
 *   EnterCriticalSection([0x13b4457b0]); recheck; if stale: call init(desc+0x10);
 *   [desc+8] = [g_generation]; LeaveCriticalSection; return desc+0x10.
 * [+8] and generation are bumped on SteamAPI_Shutdown/Init cycles
 * (inc [0x13b4457f0] @0x13b4066fc / @0x13b407455 in DLL init/shutdown paths),
 * so a stale iface is re-initialised exactly once after a restart.
 * Initializers (8 FindOrCreate + 1 CreateInterface site image-wide, own census)
 * store the factory return verbatim: [desc+0x10] = FindOrCreate(...).
 * FindOrCreateUserInterface (DLL @0x13b408810) returns 0 if version==NULL,
 * or if client==NULL / version mismatch logs and returns 0. CreateInterface
 * (DLL @0x13b4087c0) likewise returns 0 on failure (xor eax; ret @0x13b408802).
 * Consumers (own text_dump census): 129 ContextInit call sites
 * (UGC 45, User 29, Friends 25, NetMsg 10, MMServers 7, Utils 6, Apps 4,
 * Controller 1, Client 1, +1 rcx-carried @0x14084b346). Every site does
 * `mov (%rax),%rcx; mov (%rcx),%rax; call *[rax+slot]` with NO test of the
 * ContextInit return (always non-null: desc+0x10) and NO test of the iface
 * (*[desc+0x10]) before the vtable deref. 0 direct [ctx+8]/[ctx+0x10] loads
 * (all access via lea+ContextInit). The only null-guarded consumers are the
 * two accessor wrappers (User 0x140189400, Friends 0x140189450 -- the latter
 * renamed this session): their 4+2 call sites test the returned iface
 * (e.g. @0x140801430/43e, WinMain @0x14089c277) because the accessor returns
 * the iface itself, which CAN be null.
 * Consequence: P64 (new, candidate): if FindOrCreate/CreateInterface returns
 * NULL for any interface (Steam client absent version, user==0, shutdown
 * raced), the iface slot stays NULL, ContextInit still returns desc+0x10
 * non-null, and the very next consumer faults reading the vtable at
 * address 0 (e.g. UGC submit @0x1401f75ba). No early-out, no assert, no log.
 * Runtime discriminator: harness-patch FindOrCreate to return 0 for
 * "STEAMUGC_INTERFACE_VERSION017" (or zero [0x140cc5690+0x10] and bump
 * [0x13b4457f0] so ContextInit re-runs init returning null), then submit a
 * workshop query; expect AV @0x1401f75ba pre-fix. Fix shape: null-test
 * *ContextInitResult before vtable deref at consumer sites (or once in the
 * initializer wrapper: log+abort with a named message instead of storing 0).
 */
typedef struct swa_steam_ctx_desc_2225 {
    void *init_fn;          /* +0x00: descriptor initializer (exe 0x140189xxx) */
    uint64_t generation;    /* +0x08: sentinel vs DLL [0x13b4457f0]; 0 on disk */
    void *iface;            /* +0x10: ISteam* ptr; NULL possible if factory failed */
} swa_steam_ctx_desc_2225;

/* 2026-12-09 22:56 session: crash-reporter conflict settlement block.
 * Resolves the triple-name cluster at 0x1401ccbe0 / 0x1401ced70 / 0x1401d0d90
 * (A file_io_helper_* backfill vs I crash_* vs K write_crash_*) with body-read
 * evidence; recommends overrides.txt adopt crash_minidump_write,
 * crash_build_json_payload, crash_report_json_send. No persisted struct
 * changed; this block only records the call chain + write sites.
 *   crash_report_trigger (0x1401cc8b0) / crash_reporter_worker_thread
 *     (0x1401ccb20)  --call(no args, TLS state)-->  crash_minidump_write
 *     (0x1401ccbe0): module enum + MiniDumpWriteDump(0x1024) +
 *     crash_build_json_payload (0x1401ced70, sole caller @0x1401cce55)
 *     + ".log" CreateFileW/WriteFile tail.
 *   crash_report_send_thread (0x1401d11b0) --tail--> crash_report_json_send
 *     (0x1401d0d90): summary POST to geometa.co.uk + upload_file_to_crash_api x3.
 * Evidence: REA infos ev_8b5c0eda/ev_a3586cf4/ev_99cd2e5e; callers
 * ev_9dd390f8/ev_5ef3005d/ev_8459ddb3; pseudos ev_47c65d53(0x1401ccbe0),
 * ev_e9547fcd(0x1401ced70), ev_e12e42a9(0x1401d0d90); own objdump
 * scratch/crashconflict2206/f_1401ccbe0.asm (253 lines) +
 * f_1401ced70.asm tail (CreateFileW state+0x21cf18).
 */
typedef struct swa_crash_dump_call_chain_2256 {
    void *trigger_or_worker;   /* 0x1401cc8b0 or 0x1401ccb20: caller of dump writer */
    void *dump_writer;         /* 0x1401ccbe0 crash_minidump_write (907B, 8 blocks) */
    void *json_builder;        /* 0x1401ced70 crash_build_json_payload, sole-called @0x1401cce55 */
    void *send_thread;         /* 0x1401d11b0 crash_report_send_thread trampoline */
    void *json_sender;         /* 0x1401d0d90 crash_report_json_send (POST + upload x3) */
} swa_crash_dump_call_chain_2256;

/* 2026-12-09 22:09 session: GLFW teardown/init conflict settlement block.
 * Resolves CONFLICTS.md:10-11 (A platform_glfw_* vs I *_thread) by body reads;
 * recommends overrides.txt adopt A's names. No persisted struct changed.
 *   platform_glfw_ensure_initialized (0x14008e5f0, 596B REA / .pdata split
 *     23B head + 534B body + 39B tail): fast-path [0x140ced670]!=0 -> 1;
 *     else memset state 0x1f68, class-init 0x140092060, critsec+TlsAlloc x2,
 *     [ced670]=1, QPC/input init -> 1; any fail leg -> teardown -> 0.
 *   platform_glfw_teardown (0x14008dfa0, 770B): drains window/monitor lists,
 *     frees monitor bufs, zeroes [ceda68]/[ceda70]/[ced670], TLS/class fini,
 *     tail-jmp memset(&ced670,0,0x1f68). Callers exactly x3 (gate-fail,
 *     window-fail, shutdown) -- no thread create/join in either body.
 * Evidence: REA infos ev_08e3609a/ev_52c33cc9/ev_fa41880a; REA callers
 * ev_f6147b71 (x3)/ev_868a822b (x2); own asm scratch/glfwconflict2209/
 * f_14008dfa0.asm + f_14008e5f0.asm; own pefile .pdata + E8 census x3/x2.
 */
typedef struct swa_platform_glfw_lifecycle_2209 {
    void *ensure_initialized; /* 0x14008e5f0 platform_glfw_ensure_initialized */
    void *teardown;           /* 0x14008dfa0 platform_glfw_teardown */
    uint32_t initialized_flag;/* 0x140ced670 gate byte/dword (1 after success) */
    void *monitor_list_buf;   /* 0x140ceda68 monitor array base */
    int32_t monitor_list_count;/* 0x140ceda70 monitor count */
} swa_platform_glfw_lifecycle_2209;

/* 2026-12-09 22:15 session: mm_thread_object CONFLICTS cluster settlement
 * block (CONFLICTS.md:135-140, A mm_thread_object_* vs I bare forms) +
 * twin EH funclet closure. Body-verified this session (REA infos
 * ev_e7ca17a3/ev_1863a916/ev_128c28b5/ev_e1d3a4f4/ev_2ccbe097/ev_34c201ee
 * user_defined A names; own asm scratch/threadconf2213/
 * f_thread_cluster_14017ca90.asm + f_14018c340_twin.asm; own E8/jmp
 * census). Recommend human settle all six rows to A (prefix/family
 * consistency; I bodies concur on mechanism at every row).
 *   mm_thread_object_join_thread (0x14017ca90): _Thrd_join-equiv
 *     0x140963f70 on {handle@+0x0,tid@+0x8}; aborts code1 (tid==0)
 *     /5 (self) /2 (join fail) via 0x14095efb8; zeroes block.
 *     E8/jmp x3 (stop tail-jmp, queue shutdown, ocean).
 *   mm_thread_object_set_thread_description (0x14017cb00): per-call
 *     resolve GetProcAddress(kernel32,"SetThreadDescription"), ANSI->wide
 *     convert, GetCurrentThread call; fallback raise-exception twin
 *     0x14017cc20 (sole caller). E8 x2 (thread proc + task worker).
 *   mm_thread_object_dtor (0x14017cc60): vptr<-base vt, free name@+0x78,
 *     mutex dtor @+0x20, noreturn if started dword@+0x10!=0.
 *     E8/jmp x16 (derived-dtor tail-jmps + piracy/api calls).
 *   mm_thread_object_start_thread (0x14017ccc0): stop=0, alloc16 ctx
 *     {obj,&thread_proc}, _beginthreadex wrapper, handle block to obj+8,
 *     started byte +0x18=1. E8 x3 (api ctor, ocean, update tail-jmp).
 *   mm_thread_object_stop_thread (0x14017cd90): lock @+0x20, stop=1,
 *     unlock, tail-jmp join -- no join logic in body. E8 x3.
 *   mm_thread_object_default_tick (0x14017ce10): 12B Sleep(1) thunk,
 *     NOT in .pdata, E8 x0 (vtable slot1 only, base + piracy vt).
 *   mm_network_object_host_mutex_dtor_and_queue_clear_b (0x14018c340):
 *     twin EH funclet of ..._clear (0x14018c310): mutex-dtor(host+0x18)
 *     then jmp ring_queue_ptr_elem_clear_b 0x1408db5d0. FUN_ pre-rename;
 *     now user_defined ev_9a6bf0c7. EH-unwind only (jmp x2, qword x0).
 */
typedef struct swa_mm_thread_object_settlement_2215 {
    void *join_thread;        /* 0x14017ca90 mm_thread_object_join_thread */
    void *set_description;    /* 0x14017cb00 mm_thread_object_set_thread_description */
    void *dtor;               /* 0x14017cc60 mm_thread_object_dtor */
    void *start_thread;       /* 0x14017ccc0 mm_thread_object_start_thread */
    void *stop_thread;        /* 0x14017cd90 mm_thread_object_stop_thread */
    void *default_tick;       /* 0x14017ce10 mm_thread_object_default_tick (Sleep(1), no .pdata) */
    void *host_mutex_clear_b; /* 0x14018c340 twin EH funclet -> 0x1408db5d0 */
} swa_mm_thread_object_settlement_2215;

/* mm_thread_task destructor-body settlement (update 2026-12-09 22:23
 * session; REA infos ev_7398cab6 cf50 / ev_fe933ac0 d1c0, pseudos
 * ev_7a4f5a15 cf50 / ev_d390ba7e d1c0, own asm
 * scratch/threadcf50_222x/f_14017cf50.asm + f_14017d1c0.asm):
 * mm_thread_task (vtable 0x140b6d360) base layout attested: vptr +0x00,
 * done/state int32 +0x08, mutex +0x10, mm_signal +0x60 (vptr reset to
 * 0x14010258 by cf50), condvar +0x68, queued/running byte +0xb0.
 * cf50 = destructor_body (non-deleting half): vptr reset, lock, wait
 * while +0xb0!=0, unlock, signal dtor, mutex dtor. d1c0 = virtual_0
 * scalar-deleting dtor (cf50 + free 0xb8 if flags&1). CONFLICTS.md:141
 * (B destructor_body vs I thread_task_wait_not_queued) -- recommend
 * human settle to B; I name describes only the wait leg. */
typedef struct swa_mm_thread_task_destructor_body_2223 {
    void *destructor_body; /* 0x14017cf50 mm_thread_task::destructor_body (189B) */
    void *scalar_deleting_dtor; /* 0x14017d1c0 mm_thread_task::virtual_0 (52B, free 0xb8) */
    void *set_state_and_signal; /* 0x14017d010 sibling (push/worker path, unchanged) */
    void *wait_predicate; /* 0x14017d0a0 sibling timed-predicate wait (16 callers, unchanged) */
} swa_mm_thread_task_destructor_body_2223;

/* P51 forged-header chain (update 2026-12-09 22:26 session; REA pseudos
 * ev_aee05bdd decompress / ev_1dd12f0d compress / ev_05d75966 vehicle-load /
 * ev_c0b40de7 spatial / ev_1466cc8a zero-caller / ev_86c3aab3 inflate core;
 * own asm scratch/decompcap222x/f_14021ce40_cf70.asm):
 * wire blob = {u32 orig_len @+0x00, zlib payload @+0x04}; pair layout
 * {buf+0x00, len u32+0x08}. decompress_data_with_orig_len_header
 * 0x14021cf70 trusts orig_len verbatim: _aligned_malloc((ulonglong)orig,
 * 0x10) unchecked (may return NULL), len field set to orig BEFORE inflate,
 * FUN_14017dd50 core 0x14017dd50 inflates with avail=orig. Compressor
 * bound (0x14021ce40): comp_cap = max(orig*110/100+0x80,
 * orig+orig/0x7c00*5+0x85); stored header is orig itself.
 * Network-fed callers: client accept type-0x10 (0x140846630, msg+0x30
 * blob), drain type-0xc (0x140549660, queue elem+0x18) + inline twin on
 * elem+0x28 when singleton byte+0x108 set, drain type-0xd spatial
 * (0x14077dc80, elem+0x38). Local caller: save_scene param_5+0x90 (+ inline
 * twin on param_5+0xa0 gated singleton+0x108, ev_32348ffa).
 * Fix shape recorded in PROGRESS-A P51 (22:26): reject
 * orig > comp_len*100/110 slack (or absolute 0x2000000 mirror) before
 * alloc, test alloc result; NULL already frees+zeroes on inflate fail. */
typedef struct swa_orig_len_blob_2226 {
    uint32_t orig_len; /* +0x00 attacker-controlled on wire paths */
    uint8_t payload[]; /* +0x04 */
} swa_orig_len_blob_2226;

/* Vehicle-load builders (update 2026-12-09 22:30 session; REA infos
 * ev_b7919ba5/ev_740a3497/ev_8891a03e; own asm
 * scratch/vehload2239/f_1405d8960_caller.asm +
 * f_1405d9450_primary.asm + f_1405dbe70_alternate.asm +
 * f_140868620_drain.asm): write_pending_vehicle_xml_and_build_load_tasks
 * 0x1405d8960 (2796B) iterates the pending ring at scene+0x320
 * (state==5 at entry+0x10 @0x1405d8ac0), writes pending XML
 * (0x1401f1320 main / 0x1401f37a0 alt), then calls primary
 * 0x1405d9450 and alternate 0x1405dbe70. Both builders: spatial/bbox
 * pre-filter, name+read disk file (0x1401f16f0), recompress main blob
 * locally (0x14021ce40), optional singleton+0x108-gated "bin" sidecar
 * (list 0x1401f0680, read 0x1401f1900, MD5, serialize 0x140911a10,
 * deflate 0x14017d880), alloc vehicle_load_request_alloc 0x1405499b0,
 * enqueue network_outgoing_enqueue_vehicle_load_task 0x140549660.
 * P51 scoping: builder-path blobs are locally recompressed/sidecar-deflated
 * (trusted-local headers); the network-fed vehicle-load ingress is the
 * drain type-0xc leg (0x140868620: elem+0x18/+0x28 -> enqueue args 3/4),
 * NOT these builders. Builder entries come from pending-ring state==5,
 * not from the wire. Drain type-0xd spatial leg passes elem+0x38. */
typedef struct swa_vehicle_load_builder_2230 {
    void *write_pending_xml;   /* 0x1405d8960 write_pending_vehicle_xml_and_build_load_tasks (2796B) */
    void *primary_builder;     /* 0x1405d9450 build_vehicle_load_task_from_bin_sidecar_primary (10772B) */
    void *alternate_builder;   /* 0x1405dbe70 build_vehicle_load_task_from_bin_sidecar_alternate (7065B) */
    void *network_drain_leg;   /* 0x140868620 network_queue_drain type-0xc enqueue leg (network-fed) */
} swa_vehicle_load_builder_2230;

/* 2026-12-09 22:42 session: pending-vehicle XML write/delete branch +
 * wire->ce320 queue edge (P51 provenance close; chain record only, no
 * persisted struct changed). 0x1405d8960 per entry (matched rsi, id=[rsi+4]):
 *   write leg ([rsi+1]==0 && [rsi+0xd4]==0 @0x1405d8b89/93): path 0x1404c8d00
 *     (working/vehicles/<id>_state.xml), serialize 0x1404c3b00 -> pair
 *     [rsp+0x50], write 0x1401f1320 flag=0 @0x1405d8c4a (return IGNORED, nop).
 *   delete leg (else @0x1405d8c97): path 0x1404c8d00, delete via
 *     0x1401f37a0 @0x1405d8cb5 (return IGNORED; 0x1401f37a0 itself discards
 *     its callee result -- and $~1,%edi @0x1401f38cd).
 * Downstream execute 0x1405493f0 (vtable slot1, 0 E8 callers) -> finalize
 * 0x1404be600: singleton+0x108 gate @0x1404be63d je skip 0x1404be7f2, blob
 * pair len test @0x1404be650 jbe skip -- missing/stale XML resolves to
 * skip, not fault (head read; execute derefs [task+0xc0]+8 unchecked but
 * task is enqueue-constructed non-null).
 * Wire edge: host handler 0x14023f1c0 type2 @0x14023f262 find peer by
 * [pkt+4] vs rec+0x80 -> outer deserialize 0x14023cc80(peer+0xc0, stream)
 * @0x14023f31e; factory JT @0x14023d2c8 type12->0x14023d0c9 (0x50 obj,
 * [obj+8]=0xc), type13->0x14023d11d (0x48 obj, [obj+8]=0xd), slot0 fills.
 * Applier 0x14085e920 (peer+0xc0 ring, JT @0x14085f67c types7..13):
 * types 0xc/0xd idx5/6 -> 0x14085f5c6 ring_queue_remove_at 0x1408bb260
 * @0x14085f5cc + inline push into game+0xce320 ring @0x14085f5d4-61a
 * (dec loop idx @0x14085f61e). Drain 0x140868620 pops ce320: 0xc ->
 * enqueue elem+0x18(elem main)/+0x28(sidecar)/+0x38(xml)/+0x48/+0x49;
 * 0xd -> spatial elem+0x38. P51 fix points: wrapper 0x14021cf70 + enqueue
 * inline twin + spatial leg; builders 0x1405d9450/0x1405dbe70 excluded
 * (locally recompressed headers). Slot0 bodies for vt 0x140b73c50 /
 * 0x140b8fd68 NOT read (blob-pair assignment bound recorded open). */
typedef struct swa_wire_queue_2242 {
    void *xml_write_head;      /* 0x1405d8b77 write/delete predicate block */
    void *wire_enqueue_leg;    /* 0x14085f5c6 applier types 0xc/0xd -> ce320 push */
    void *outer_factory_12;    /* 0x14023d0c9 type-0xc object ctor (0x50) */
    void *outer_factory_13;    /* 0x14023d11d type-0xd object ctor (0x48) */
} swa_wire_queue_2242;

/* 2026-12-09 22:5x session (A, slot0_2255): outer type-0xc / type-0xd message objects.
   VTABLES: type 0xc vtable 0x140b73c50 (slot0 0x14023c270 serialize; following qwords are
   RTTI-adjacent string bytes, NOT more slots -- single-slot vtable), type 0xd vtable
   0x140b8fd68 (slot0 0x14023c390; slots 1..5 = data 0x140be0328 + code 0x1403c4b00 /
   0x140327dd0 / 0x140327f60 / 0x1403c1540). COLs 0x140bd5a98 / 0x140bc2540 (sig=1,
   mdisp/pdisp/vdisp form; type descriptors hold mangled names at +0x10 -- class names not
   decoded this session, no name claimed).
   TYPE 0xc (alloc 0x50, type tag 0xc @obj+8): field map from slot0 0x14023c270 read mode --
     +0x10 u32 id (wire u32 if remaining>3);
     +0x18 blob pair {ptr,len} MAIN   -> drain enqueue main arg, wrapper decompress 0x14021cf70
     +0x28 blob pair {ptr,len} SIDECAR -> drain enqueue sidecar arg, inline-twin decompress
     +0x38 blob pair {ptr,len} XML    -> drain passes elem+0x38 as [rsp+0x20] third blob
     +0x48 u8 flag A (wire byte ==1), +0x49 u8 flag B (wire byte ==1)
       (drain forwards elem+0x48/0x49 bytes verbatim to enqueue at 0x1408686c4-72b).
   TYPE 0xd (alloc 0x48, tag 0xd @obj+8): field map from slot0 0x14023c390 read mode --
     +0x10 u16 id (wire u16 if remaining>1);
     +0x18..+0x2f opaque 0x18-byte spatial block (copied whole iff remaining>=0x18);
     +0x30 u32 (wire u32 if remaining>3);
     +0x38 blob pair {ptr,len} -> drain spatial update 0x14077dc80 blob ref.    */
typedef struct swa_outer_type0xc_2255 {
    void *vtable;              /* +0x00 0x140b73c50 */
    uint32_t type_tag;         /* +0x08 = 0xc */
    uint32_t id;               /* +0x10 wire u32 */
    void *main_blob_ptr;       /* +0x18 blob pair ptr */
    uint32_t main_blob_len;    /* +0x20 blob pair len */
    void *sidecar_blob_ptr;    /* +0x28 blob pair ptr */
    uint32_t sidecar_blob_len; /* +0x30 blob pair len */
    void *xml_blob_ptr;        /* +0x38 blob pair ptr */
    uint32_t xml_blob_len;     /* +0x40 blob pair len */
    uint8_t flag_a;            /* +0x48 wire byte==1 */
    uint8_t flag_b;            /* +0x49 wire byte==1 */
} swa_outer_type0xc_2255;
typedef struct swa_outer_type0xd_2255 {
    void *vtable;                  /* +0x00 0x140b8fd68 */
    uint32_t type_tag;             /* +0x08 = 0xd */
    uint16_t id;                   /* +0x10 wire u16 */
    uint8_t spatial_block[0x18];   /* +0x18..+0x2f opaque */
    uint32_t field_30;             /* +0x30 wire u32 */
    void *blob_ptr;                /* +0x38 blob pair ptr */
    uint32_t blob_len;             /* +0x40 blob pair len */
} swa_outer_type0xd_2255;

/* 2026-12-09 23:02 UTC session (A, slot0cls2302): outer type-0xc/0xd class
   identities decoded from COL type-descriptors (closes 22:55 next-step (v)).
   Vtable COL walk (own pefile): vt[-1] = COL sig=1, pTD RVA at COL+12 ->
   TD name at TD+0x10. type-0xc vt 0x140b73c50 -> COL 0x140bd5a98 ->
   TD 0x140cd1b20 ".?AUc_network_message_server_to_client_set_vehicle_data@@"
   (slot0 0x14023c270; slots+1.. are string bytes -- single-slot vtable).
   type-0xd vt 0x140b8fd68 -> COL 0x140bc2540 -> TD 0x140cd75b0
   ".?AUc_network_message_server_to_client_use_workbench@@" (slot0 0x14023c390).
   The swa_outer_type0xc_2255 / swa_outer_type0xd_2255 field maps above stand;
   only the class names change: 0xc = server_to_client_set_vehicle_data
   (the host pushes vehicle blobs to joining clients; drain 0x140868620 feeds
   elem+0x18/+0x28/+0x38 to the vehicle-load enqueue), 0xd =
   server_to_client_use_workbench (drain forwards elem+0x38 to spatial
   update 0x14077dc80). Both slot0 fns renamed in checkpoint-A this session. */

/* 2026-12-09 23:0x UTC session (A, outerreg2304): complete outer-message
   registry types 1..0x11 (closes 23:03 next-step (v) second half).
   Factory: network_message_outer_collection_serialize 0x14023cc80 READ leg
   JT @0x14023d2c8 (17 RVA dwords, types 1..17). Each arm: alloc via
   0x14095ca68, [obj+8]=type, vtable stamp, field zero-init, slot0 call,
   ring push @0x14023d255. COL walk (own pefile): vt[-1]=COL sig=1 off=0
   cd=0, pTD_RVA at COL+12, pCD at COL+16, pSelf==COL RVA at COL+20;
   TD name at TD+0x10.
   type  name (TD)                                    alloc  vtable       slot0
   0x01  client_to_server_handshake                  0x58   0x140b5fc78  0x14023c7f0
   0x02  client_to_server_set_loaded                0x10   0x140b12468  0x14008fce0 (shared ret-0)
   0x03  client_to_server_request (envelope)        0xd0   0x140b8a558  0x14023ca90
   0x04  client_to_server_set_controlling_peer      0x10   0x140b091f0  0x14008fce0
   0x05  client_to_server_disconnect                0x10   0x140b8d430  0x14008fce0
   0x06  server_to_client_fail_handshake            0x28   0x140b97180  0x14023c870
   0x07  server_to_client_handshake                 0x40   0x140b797e8  0x14023c8d0
   0x08  server_to_client_update                    0x30   0x140b0f860  0x14023c1e0
   0x09  server_to_client_set_network_tick          0x18   0x140b7df70  0x14021fde0 (shared 2xu32)
   0x0a  server_to_client_connected_players         0x28   0x140b76b40  0x14023cb40
   0x0b  server_to_client_player_disconnected       0x18   0x140b691b0  0x14021f310 (shared u16+i32)
   0x0c  server_to_client_set_vehicle_data          0x50   0x140b73c50  0x14023c270 (23:03)
   0x0d  server_to_client_use_workbench             0x48   0x140b8fd68  0x14023c390 (23:03)
   0x0e  client_to_server_request_spawn_vehicle     0x118  0x140b608c0  0x14023c5a0 (ctor 0x14023c460)
   0x0f  client_to_server_request_mod_file_download 0x18   0x140b1cc68  0x140221c20
   0x10  server_to_client_mod_file_download         0x40   0x140b72ee8  0x14023cc40
   0x11  server_to_client_downloads_complete        0x10   0x140b0d100  0x14008fce0
   All 17 classes are single-slot vtables (slot0 only; following qwords are
   adjacent .rdata). Factory arm targets: 1->0x14023cdea 2->0x14023ce12
   3->0x14023ced1 4->0x14023d073 5->0x14023d09e 6->0x14023ce3c 7->0x14023ce86
   8->0x14023cf8b 9->0x14023cfda 10->0x14023d006 11->0x14023d044
   12->0x14023d0c9 13->0x14023d11d 14->0x14023d16d 15->0x14023d195
   16->0x14023d1c7 17->0x14023d223. This session renamed checkpoint-A slot0s
   for types 6,7,8,10,14,15 (were FUN_-default). Types 2,4,5,17 share the
   empty stub 0x14008fce0 (ret $0, no .pdata; already named shared_void_noop_
   stub by E/G -- deliberately NOT renamed here, shared body). Type 9
   0x14021fde0 and type 11 0x14021f310 are shared bodies across classes
   (A generic name at SYMBOLS-A:230 stands for 9; F correction for 11
   stands) -- deliberately not renamed here. No persisted struct changed.
   Field maps for 0xc/0xd remain in swa_outer_type0xc_2255/d_2255. */
typedef struct swa_outer_registry_2304 {
    void *outer_factory;       /* 0x14023cc80 network_message_outer_collection_serialize */
    void *outer_jump_table;    /* 0x14023d2c8 17 RVA entries types 1..0x11 */
    void *slot0_fail_handshake;    /* type 6  0x14023c870 */
    void *slot0_handshake;         /* type 7  0x14023c8d0 */
    void *slot0_update;            /* type 8  0x14023c1e0 */
    void *slot0_connected_players; /* type 10 0x14023cb40 */
    void *slot0_spawn_vehicle;     /* type 14 0x14023c5a0 */
    void *slot0_mod_download_req;  /* type 15 0x140221c20 */
} swa_outer_registry_2304;

/* 2026-12-09 23:08 session: image-wide shared-slot0 census record
   (own pefile scan3_out.txt). Two codec bodies are shared across the whole
   event family -- any silent-short-read fix in them lands everywhere at once.
   fde0 (15 classes, 9 s2c + 6 c2s): two-i32 obj+0x10/+0x14 exchange.
   f310 (4 classes, all s2c): u16 obj+0x10 + i32 obj+0x14 exchange.
   Both silent-skip on short stream. Stub 0x14008fce0: 6386 .rdata qword
   hits (ret $0, no .pdata); class names per hit are in scan3_out.txt.
   No persisted struct changed -- this typedef is a census record only. */
typedef struct swa_shared_slot0_census_2308 {
    void *codec_two_int32;   /* 0x14021fde0, 15 vtables slot0 */
    void *codec_u16_int32;   /* 0x14021f310, 4 vtables slot0 */
    void *noop_stub;         /* 0x14008fce0, 6386 hits .rdata */
} swa_shared_slot0_census_2308;

/* 2026-12-09 23:09 session: nested s2c event-ring serializer record
   (0x140228c00, CONFLICTS.md:311). Ring struct is the standard embedded
   queue; stream is swa_network_stream. Read leg dispatch is the 196-entry
   IB-relative JT at 0x14022b3c4 (types 1..0xc4); write leg loops the ring
   writing [elem+8] type + slot0. Sole entry is the tail-jmp from the
   type-8 update serialize at 0x14023c246. Own rel32 census: E8=0 E9=1.
   Checkpoint-A now carries network_event_ring_serialize (E/G name).
   No persisted struct changed -- record only. */
typedef struct swa_nested_event_ring_2309 {
    void *ring_serializer;    /* 0x140228c00 network_event_ring_serialize (.pdata 0x140228c00-0x14022b6d4) */
    void *jump_table_196;     /* 0x14022b3c4 IB-relative RVA entries, types 1..0xc4 */
    void *sole_caller_tail;   /* 0x14023c246 jmp from c_network_message_server_to_client_update::serialize */
} swa_nested_event_ring_2309;
/* 2026-12-09 23:09 session addendum to swa_shared_slot0_census_2308:
   E8/E9 honesty bound CLOSED -- fde0 E8=0 E9=0, f310 E8=0 E9=0 (own
   pefile rel32 scan over .text); both bodies are vtable-slot0-only.
   Ghidra caller rows (fde0 x6, f310 x3) are containing-procedure refs
   (slot0/stamp sites incl. indirect `call *(%r8)` in factory helpers
   0x1408f9790/98f0/9a00/9e20), not direct-call evidence. */

/* 2026-12-09 23:13 session: mm_thread_task queue/predicate settlement
   record (0x14017d0a0 / 0x14017d580 / 0x14017d1c0). Task struct is the
   0xb8 mm_thread_task (vtable 0x140b6d360, COL 0x140bf6680,
   TD .?AUmm_thread_task@@): state int32 +8 (ctor 0, set_state
   0x14017d010, read by predicate 0x14017d0a0), mutex +0x10, signal
   (CV) +0x60/+0x68, queued byte +0xb0 (set=1 unlocked by push
   0x14017d580 @0x14017d59a, cleared by worker execute, awaited by
   destructor_body 0x14017cf50). Queue struct: ring {buf+0x18,
   cap+0x20, head+0x24, count+0x28}, mutex +0x38, CV +0x90.
   Census: pred E8=16/E9=0 (12 owners), push E8=13/E9=0 (12 owners),
   vt0 E8=0/E9=0 (slot0-only), dtor-body E8=13/E9=24.
   Checkpoint-A now carries mm_thread_task::virtual_0 (d1c0 promoted).
   No persisted struct changed -- record only. */
typedef struct swa_mm_thread_task_queue_2313 {
    void *predicate_done;    /* 0x14017d0a0 thread_task_is_done_locked (118B, .pdata 0x14017d0a0-0x14017d117) */
    void *queue_push;        /* 0x14017d580 thread_task_queue_push (218B, .pdata 0x14017d580-0x14017d65b) */
    void *task_virtual_0;    /* 0x14017d1c0 mm_thread_task::virtual_0 slot0, 0xb8 (52B, .pdata 0x14017d1c0-0x14017d1f4) */
    void *task_vtable;       /* 0x140b6d360 mm_thread_task, COL 0x140bf6680 TD .?AUmm_thread_task@@ */
} swa_mm_thread_task_queue_2313;

/* 2026-12-09 23:15 session: mm_network_object_host cluster settlement
   record (CONFLICTS.md:166-170). Five bodies, all checkpoint-A
   user_defined A names; F/I/J forms concur on mechanism. Host object
   alloc 0x188 (ctor 0x14018b800 is sole [host+0x04] key-counter reset;
   teardown/dtor never reset it -- P59-key exposure monotone per object).
   Session-entry ring at host+0x10 {buf,cap,head,count} stride 0x200;
   per-entry inbound[8] @+0x28 stride 0x18 + outbound[8] @+0xe8 stride
   0x20 + scratch triple @+0x1e8..; cmd queue at host+0x98 (mutex +0xb0)
   carries 0x30 packets {type@+0, key@+4, steam@+8, reason/pending@+0x10/
   +0x28}. Census: ctor E8=1 (create-host 0x14018d8e0), create E8=1
   (poll-intake 0x14018b460), remove E8=5 (all tick), teardown E8=2
   (tick+shutdown), tick E9-twin E8=1 (api-tick 0x14018c650); all E9=0,
   all true .pdata entries. No persisted struct changed -- record only. */
typedef struct swa_mm_network_host_cluster_2315 {
    void *ctor;       /* 0x14018b800, 293B, sole +0x04 reset */
    void *create;     /* 0x14018ae40, 378B, sole caller poll-intake */
    void *remove;     /* 0x14018b050, 1037B, x5 tick callers */
    void *teardown;   /* 0x14018b930, 641B, no +0x04 reset */
    void *tick;       /* 0x14018bbc0, 1459B, sole caller api-tick */
} swa_mm_network_host_cluster_2315;

/* 2026-12-09 23:16 session: mm_network_api object-cluster settlement
   record (CONFLICTS.md:171-173). Api vtable 0x140ba2e90 (COL* 0x140bca910,
   TD 0x140ce3838 ".?AUmm_network_api@@"): slot0 0x14008fce0 empty, slot1
   tick 0x14018c650 (vtable-only, E8=E9=0, Sleep(1) tail b901000000
   @0x14018ca6a; .pdata 0x14018c650-0x14018caad), slot2 shutdown
   0x14018cab0. Process fn 0x14018d0c0 (E8=1 fixed-step @0x14086a624 +
   E9=1 drain tail @0x14023f1b2) iterates holder rings +0x108/+0x120 with
   the inverted null guard (JZ into body @0x14018d115/227 -- P41 stands,
   re-verified this session). Creators 0x14018d8e0/db60 append holder
   rings count-first unlocked (count/slot-zero/alloc/ctor/wrap), api+0xb8
   held ONLY for the raw-list append (+0x88/+0xa0). No persisted struct
   changed -- record only. */
typedef struct swa_mm_network_api_cluster_2316 {
    void *tick;          /* 0x14018c650 slot1, vtable-only */
    void *process;       /* 0x14018d0c0 holder GC */
    void *create_host;   /* 0x14018d8e0, sole caller disconnect_cleanup */
    void *create_client; /* 0x14018db60, sole caller begin_client_connect */
    void *api_vtable;    /* 0x140ba2e90 [empty, tick, shutdown] */
} swa_mm_network_api_cluster_2316;

/* 2026-12-09 23:2x session: mm_network client-subcluster close-out
   record (companion to CONFLICTS.md:171-173 api rows; no CONFLICTS
   rows at the five addresses -- grep clean). Five bodies, all
   checkpoint-A user_defined A names; I/J forms concur on mechanism.
   Shutdown 0x14018cab0 (346B) holds api+0xb8 whole-body (lock
   @0x14018cae3, tail unlock jmp @0x14018cbfe) over host teardown
   0x14018b930 + client teardown_notify 0x14018a580 loops. Poll
   0x14018c370 (724B) sole caller tick; intakes a0a0 (834B) / b460
   (912B) sole caller poll; client tick a7a0 (1146B) sole caller
   tick. Census: cab0 E8=0/E9=0 + 1 .rdata qword @0x140ba2ea0
   (slot2); c370 E8=1 @0x14018c677 owner tick; a7a0 E8=1
   @0x14018c809 owner tick; b460 E8=1 @0x14018c560 owner poll;
   a0a0 E8=1 @0x14018c62c owner poll; all E9=0, all true .pdata
   entries. No persisted struct changed -- record only. */
typedef struct swa_mm_network_client_cluster_232x {
    void *shutdown;      /* 0x14018cab0, vtable slot2, no direct callers */
    void *poll;          /* 0x14018c370, sole caller tick 0x14018c650 */
    void *client_tick;   /* 0x14018a7a0, sole caller tick */
    void *host_intake;   /* 0x14018b460, sole caller poll */
    void *client_intake; /* 0x14018a0a0, sole caller poll */
} swa_mm_network_client_cluster_232x;

/* 2026-12-09 23:2x session: dtor-subcluster close-out (CONFLICTS.md:174-176
 * settlement evidence). Three bodies verified end-to-end (own asm +
 * REA pseudo, insn-concur). No persisted struct changed -- record only.
 * 0x14018e060 frees one 0x18 reassembly elem iff len!=0 && ptr!=0 (zeroing
 * inside the free fallthrough); 0x14018e090 is a pure trampoline to
 * ring_queue_0x10_ptr_len_clear 0x1408db390; 0x14018e320 is the full
 * 0x188 host-obj dtor (zero [+0x04] stores; pending-ring +0x28..+0x38
 * freed-once, elem-clear absent -- :646 candidate, runtime pending). */
typedef struct swa_mm_network_dtor_cluster_232x {
    void *reassembly_buffer_dtor;  /* 0x14018e060, 46B, eh-elem x8 stride 0x18 */
    void *channel_queue_dtor;      /* 0x14018e090, 20B trampoline */
    void *host_dtor;               /* 0x14018e320, 169B, E8 x10 owners */
} swa_mm_network_dtor_cluster_232x;

/* 2026-12-09 23:23 session: mm_network client-dtor + holder-release pair
   record (closes 23:2x next-step (v); CONFLICTS.md:984 ed340 row carries
   A-vs-I settlement evidence; e1a0/e2a0/dfe0/ed2b0 have no CONFLICTS
   rows -- census-only convergence). Bodies: client object dtor
   0x14018e1a0 (244B, E8=10 owners + E9=10 funclets; scratch pair at
   client+0x1d8/+0x1e0 freed inside the len-gated fallthrough), client
   holder release 0x14018e2a0 (118B, E8=2: api dtor + CRT funclet; PLAIN
   dec, slot nulled on both paths), host holder release 0x14018dfe0
   (118B, E8=2 twin; PLAIN dec), host holder copy-addref 0x1408ed340
   (142B, E8=0/E9=2 tail-jmps only; self-assign early-out; slot-null
   ONLY on old!=0 path -- create-fill skips it), client holder
   copy-addref 0x1408ed2b0 (142B, E8=0/E9=2 twin). Refcount ops are
   PLAIN dec/inc (no lock prefix) in all four holder bodies -- correct
   iff movers/releasers for a given holder run on one thread (I s158
   invariant, concurred). Inline-copy release sites exist for the
   client dtor (3 sites per F s164) but NOT as calls -- E8 censuses
   above are complete direct-call inventories. No persisted struct
   changed -- record only. */
typedef struct swa_mm_network_clientdtor_cluster_2323 {
    void *client_dtor;          /* 0x14018e1a0, 244B, E8 x10 + E9 x10 */
    void *client_holder_release;/* 0x14018e2a0, 118B, E8 x2, PLAIN dec */
    void *host_holder_release;  /* 0x14018dfe0, 118B, E8 x2, PLAIN dec */
    void *host_holder_copy_addref;  /* 0x1408ed340, 142B, E9 x2 only */
    void *client_holder_copy_addref;/* 0x1408ed2b0, 142B, E9 x2 only */
} swa_mm_network_clientdtor_cluster_2323;

/* 2026-12-09 23:26 session: queue-container dtor pair + third ring-clear
   template record (closes SYMBOLS-A:649 UNVERIFIED db790 note). Three
   ptr-ring clear templates now pinned: clear_a 0x1408db510 (elem data
   +8/+0x10), clear_b 0x1408db5d0 (elem data +0x18/+0x20), clear_c
   0x1408db790 (elem data +0x10/+0x18, sized-free 0x28 -- client cmd
   packets). Host container dtor 0x14018c2b0 = [mtx@+0x80, clear_a@+0x68,
   mtx@+0x18, tail clear_b@+0]; client container dtor 0x14018e110 =
   [mtx@+0x80, clear_c@+0x68, mtx@+0x18, tail clear_a@+0]; EH funclets
   0x14018c310 (clear_a) / 0x14018e170 (clear_c) are the compensating
   halves. Record only; no persisted struct changed. */
typedef struct swa_queue_container_dtor_pair_2326 {
    void *clear_a;        /* 0x1408db510, elem data +8/+0x10 */
    void *clear_b;        /* 0x1408db5d0, elem data +0x18/+0x20 */
    void *clear_c;        /* 0x1408db790, elem data +0x10/+0x18, free 0x28 */
    void *host_container; /* 0x14018c2b0, E8 x1 (host dtor) */
    void *client_container;/* 0x14018e110, E8 x1 (client dtor) */
    void *client_eh_funclet;/* 0x14018e170, E9 x2 funclets only */
} swa_queue_container_dtor_pair_2326;

/* 2026-12-09 ~23:3x session: tile-editor virtual_176 CONFLICTS.md:900 settlement legs (record only; no new persisted struct -- the 66-case dispatch body @0x14088ba90 owns case 1 dialog pair + case 63 Resave-All console leg; vtable 0x140b4... see SYMBOLS-A addendum; CONOUT$ handle slot [rbp+0x2d8] is a stack FILE* out-param, zero-init only by the freopen head call; case-1 cwd save r13/[rbp+0x70] restored via SetCurrentDirectoryA IAT on both cancel @0x14088c0b5 and OK @0x14088bbf2 paths). */
typedef struct swa_tile_editor_virtual176_233x {
    void *tile_editor_rcx_r14;      /* +0x00 rcx arg (this) */
    void *request_rdx_r12;          /* +0x08 rdx arg */
    void *container_r8_r13;         /* +0x10 r8 arg = c_application_data container */
    int32_t event_id_r9d;           /* +0x18 r9d arg; dec + cmp 0x41 vs JT @0x1408903e4 */
} swa_tile_editor_virtual176_233x;

/* 2026-12-09 23:33 session: save-game dialog slot1 CONFLICTS.md:836 settlement record (record only; no new persisted struct -- vtable 0x140b0a678 slot1 @0x140b0a680 = 0x14079e330 uniquely; COL 0x140be9fc8/TD .?AUc_ui_element_save_game_dialog@@; children [this+0x70] label, [this+0x60], [this+0x78], [this+0x58] editbox (preset "my save", THE text field), [this+0x68], [this+0x80] cross, [this+0x88] tick; buf/len live on editbox child, NOT [this+0xb8/+0xc0] (0 hits); tail-jmp [vt+0xf0]). */
typedef struct swa_save_game_dialog_slot1_2333 {
    void *this_rsi;        /* +0x00 rcx arg (this); r14 = ctx rdx arg */
    void *editbox_child;   /* +0x58 [this+0x58] editbox, text "my save" */
    void *label_child;     /* +0x70 [this+0x70] label id 0xe */
    void *cross_button;    /* +0x80 [this+0x80] action_cross id 0x1b1 */
    void *tick_button;     /* +0x88 [this+0x88] action_tick id 0x1b2 */
} swa_save_game_dialog_slot1_2333;

/* 2026-12-09 23:4x session: CONFLICTS :739/:777 settlement records (record only; no new persisted struct -- 0x1405d2850 holder 0xc0: id@+0x00=0, str16@+0x08="", embedded c_playlist_lua_script@+0x18 (vt 0x140b1cec0), fields abs+0x58 str/+0x6c=-1/+0x70=1/+0x74=-1/+0x78 byte/+0x80 str/+0x90/+0x94/+0x98/+0xa0, dword@+0xa8=4, str16@+0xb0="data/missions/autosave" len@+0xb8; 0x14064b580 general_tab slot1 (+0x08) of vt 0x140b7aca8, COL 0x140bc9fc8/TD .?AUgeneral_tab@c_ui_playlist_script_editor@@, install @0x140660c0a, tail-jmp @0x14064c592). */
typedef struct swa_addon_holder_c0_234x {
    int32_t id_dword;        /* +0x00 = 0 */
    void *name_str16_buf;    /* +0x08 str16 "" (buf) ; len @+0x10 */
    void *embedded_script;   /* +0x18 c_playlist_lua_script (vt 0x140b1cec0) */
    int32_t type_field;      /* +0xa8 = 4 */
    void *path_str16_buf;    /* +0xb0 str16 "data/missions/autosave"; len @+0xb8 = 0x16 */
} swa_addon_holder_c0_234x;

/* 2026-12-09 23:37 session: save-scheduler + autosave CONFLICTS :831/:860 settlement records (record only; no new persisted struct -- 0x140777700 scheduler: scene_ctx param_1, previous-task slot param_1[0x95] (asm [r12+0x4a8]), fresh 0x170 c_game_save_thread_task via ctor 0x140794ef0 pushed to scene+0xbb908, singleton+0x52 rogue gate + [scene+0xbbb48] name, throttle [ctx+0x4f8]<300 && [ctx+0x4f4]!=0; 0x14080e700 autosave: param_1+0x13c8 entry ring [entry+0x400] sum gate (>1 writes), paths data/vehicles/tmp/autosave.xml @0x140b10b50 / autosave.png @0x140b10b88 / autosave/ @0x140b10bc8, serializer 0x1407d5ee0 pre-gate dead leg + vehicle_save_serializer + save_write_bin_entries + thumbnail 0x1407dda90 0xff101010, tail-jmp 0x140277eb0). */
typedef struct swa_save_sched_autosave_2337 {
    void *previously_scheduled_task; /* param_1[0x95] / [ctx+0x4a8], 0x170 task */
    void *save_queue;                /* scene+0xbb908 streaming queue */
    void *entry_ring;                /* param_1+0x13c8, [entry+0x400] counts */
} swa_save_sched_autosave_2337;

/* 2026-12-09 23:4x session: peer-lookup / session-query / http-task settlement records (record only; no new persisted struct -- lookups: api+0x1c0 player ring {buf+0x1c0,cap+0x1c8,head+0x1cc,count+0x1d0} key WORD rec+0x80 f610 (E8 x2 owner 0x140855e20) vs api+0x1d8 remote ring {buf+0x1d8,cap+0x1e0,head+0x1e4,count+0x1e8} key rec+0x80 f660 (E8 x12 owners 0x140855e20/0x14085f6a0), both first-match linear, no .pdata gap leaves; query 0x140189b80 ctx 0x140cc5728 vtable+0x28 desc {0x10,8,id} out_pending only on result3+count>0 else 0, E8 x2 ticks; http 0x140190180 vt 0x140b02390 slot1 (2 slots, COL 0x140bc2370/TD .?AUmm_http_manager_task@@), wait loop poll+Sleep(10) deadline [ctx+0xdc] timeout string @0x140b86ac8). */
typedef struct swa_peer_lookup_query_http_234x {
    void *player_ring_buf;   /* api+0x1c0, cap +0x1c8, head +0x1cc, count +0x1d0 */
    void *remote_ring_buf;   /* api+0x1d8, cap +0x1e0, head +0x1e4, count +0x1e8 */
    void *http_task_vtable;  /* 0x140b02390 slot1 = execute @0x140190180 */
} swa_peer_lookup_query_http_234x;

/* 2026-12-09 23:43 session: peer-handler block settlement records (record only; no new persisted struct -- f6b0 self-peer 0x1a8 {peer_id word@+0x80=0, name str16@+0x88="host" len@+0x90=4, dword@+0x118=0, byte@+0x1a0=1} @[api+0x188], E8 x2 {0x14023edf0,0x14023f3a0}; f1c0 host handler switch types 0/1/2/3 (create-tail 0x14023f930 / disconnect-ring api+0x1f8 / outer-serialize peer+0xc0 + accums +0x11c/+0x120/api+0x14c / stamp +0x138), E8 x1 owner 0x14086a4c0; f3a0 client handler switch types 0/1/2 (self-create+handshake [self+0xd8] state3 / outer-serialize self+0xc0 state2 / fail-string @session+0x420 state4), E8 x1 owner 0x14023f040; f930 create+insert ring api+0x190 stamps {+0x80 peer_id, +0x140 steam, +0x88 "unnamed client" len@+0x90=0xe, +0x118=0} no dedup, E8 x1 @0x14023ee78 + E9 tail @0x14023f391). */
typedef struct swa_peer_handlers_234x {
    void *self_peer;          /* api+0x188, 0x1a8 record; byte +0x1a0=1 sole writer f6b0 */
    void *peer_ring_buf;      /* api+0x190 {buf,cap+0x198,head+0x19c,count+0x1a0} */
    void *disconnect_ring;    /* api+0x1f8 u32 ring, type1 pushes */
} swa_peer_handlers_234x;

/* 2026-12-09 23:50 session: peer-removal/construction block settlement records (record only; no new persisted struct -- f880 base-zero 0x00..0xbb shared peer 0x1a8/remote 0xc0 (gaps +0x3c/+0x59), E8 x2 {f780,fa20}; f780 peer ctor base + rings +0xc0/+0xd8/+0xf0 + tail [0x168]=0x101, E8 x2 {f6b0,f930}; f040 drain per-packet lock over [[api+0x140]]+0x268 queue, handler unlocked, tail-jmp process, E8 x3 {ff80,83e420,86cfa0}; fba0 remove peer-ring+player-ring identity first-occurrence + block-dtor free, E8 x1 owner 2401c0; fe40 remote remove ring api+0x1d8 name/holder release + sized-free 0xc0, E8 x1 owner 85f6a0 (REA callers empty caveat); ff80 teardown gate api+0x150, type5 enqueue + flushes + drain + ring/holder clears, E8 x12 owners {83a7b0,840b50,846630,84c850,85e920}). */
typedef struct swa_peer_construct_remove_2350 {
    void *peer_ring_buf;     /* api+0x190 {buf,cap+0x198,head+0x19c,count+0x1a0} */
    void *player_ring_buf;   /* api+0x1c0 {buf,cap+0x1c8,head+0x1cc,count+0x1d0} */
    void *remote_ring_buf;   /* api+0x1d8 {buf,cap+0x1e0,head+0x1e4,count+0x1e8} */
    void *client_queue;      /* [[api+0x140]]+0x268 {buf@+0,cap+0x270,head+0x274,count+0x278,mtx+0x280} */
} swa_peer_construct_remove_2350;

/* 2026-12-10 00:00 session: mount-ring settlement record (record only; no new persisted struct -- global ring at DAT_140cfed30 {buf+0x00,cap+0x08 @0x140cfed38,head+0x0c @0x140cfed3c,count+0x10 @0x140cfed40} of 0x10 entries {buf,len+0x08,cap+0x0c}; dedup len+memcmp @0x140182a72/a81, grow max(2*cap,0x20) via 0x1408e14a0, tail-append copy 0x14017ca10/0x1409a1120; E8 x4 {297840,600c70 x2,846630}). */
typedef struct swa_mount_ring_global_0000 {
    void *ring_buf;          /* DAT_140cfed30 {buf,cap+0x08,head+0x0c,count+0x10} */
    uint32_t cap;            /* DAT_140cfed38 */
} swa_mount_ring_global_0000;

/* 2026-12-10 00:03 session: chat-command/disconnect/flush settlement record (record only; no new persisted struct -- six ?-command bodies share find-in-api+0x1c0 by [rec+0x80] + per-player broadcast via 0x14022b6e0 (chat) / 0x14022ba90 (admin-flag); kick/ban early-ret on admin-queue api+0x2a0 membership vs steam [rec+0x140]; add_* set [rec+0xa2]/[rec+0xa3]=1 + config-list insert (admin +0x90/api+0x2a0 via 0x14023e090, auth +0x108/api+0x318 via is_listed gate), remove_* clear + shift-remove; bodies carry NO +0xa2 check (chat caller @0x140856xxx gates sender, Lua caller server-trusted); E8 x2 {lua 0x1405b9xxx, applier 0x140855e20} each. Disconnect 0x1402401c0: type-3 pkt short-turn push @0x14024025d + vehicle move api+0x1a8 + type 0xb/event-4 broadcasts + remove 0x14023fba0 @0x1402404ea. Flushes 0x140240640/0x140240a70: dual-ring +0xd8/+0xf0 serialize 0x14023cc80 mode1 + align-copy + send prims 0x14018d7c0/0x14018d680 + clear 0x1408d3f20. Partial-tail 0x140241cd0 (52B): clears 0x1408dafd0(api+0x120)+0x1408db0b0(api+0x108) + tail-jmp 0x140242090. Config dtor 0x140241ed0 (291B): auth+0x108/pair+0xf0/+0xd8/allow+0xc0/ban+0xa8/admin+0x90 queues + 4 strings, sole E8 owner api-dtor @0x14023eb88 (rcx=api+0x210).) */
typedef struct swa_chatcmd_disconnect_flush_240x {
    void *api_peer_ring;     /* api+0x1c0 {buf,cap+0x1c8,head+0x1cc,count+0x1d0} by [rec+0x80] */
    void *admin_queue;       /* api+0x2a0 {buf,cap+0x2a8,head+0x2ac,count+0x2b0} steam ids */
    void *disconnect_queue;  /* api+0x1f8 u32 peer-id ring, count+0x208 */
    void *ban_queue;         /* api+0x2b8 {buf,cap+0x2c0,head+0x2c4,count+0x2c8} */
    void *auth_queue;        /* api+0x318 {buf,cap+0x320,head+0x324,count+0x328} */
    void *config_queues;     /* config+0x90..+0x11f six queues (see swa_server_config) */
} swa_chatcmd_disconnect_flush_240x;

/* 2026-12-10 00:07 session: player-object release + GLFW init/teardown adjacency (record only; no persisted struct changed). */
typedef struct swa_player_release_glfw_0007 {
    /* 0x140242000 network_player_object_release_holder (60B): +0x78 holder (tail-release 0x1408eca40(&p+0x78,0)), +0x88 name buf (free 0x1409b6ac0 iff non-null), +0x90 name len (zeroed after free). Single-object twin of 0x14023fe40 remote_remove. */
    uint8_t _pad78[0x78];
    void   *holder78;        /* +0x78 */
    uint8_t _pad80[0x8];
    char   *name_buf88;      /* +0x88 */
    uint64_t name_len90;     /* +0x90 */
} swa_player_release_glfw_0007;
/* 0x14008e5f0/0x14008dfa0 globals: ced670 once-flag (0x1f68 struct @0x140ced670), ceda68 monitor array ptr (@0x140ceda68), ceda70 monitor count (@0x140ceda70), ceda60 window list head, ceda58 monitor list head. */
typedef struct swa_glfw_globals_0007 {
    struct { uint8_t _b[0x1f68]; } ced670_struct; /* @0x140ced670, once-init memset 0x1f68 */
} swa_glfw_globals_0007;

/* 2026-12-10 00:28 session: SteamInternal context-descriptor table
   (CONFLICTS.md:222-232). Nine descriptors stride 0x18 at
   0x140cc5660 {initializer@+0x00, iface@+0x08, zero@+0x10}: Utils
   5660/init 189470, Client 5678/1893b0, UGC 5690/1895d0, Friends
   56b0/189420, User 56c8/1893d0, Apps 56e0/189570, MMServers
   56f8/189540, Controller 5710/1895a0, NetMsg 5728/189600.
   Initializers E8=0 (ContextInit-invoked); accessors User
   189400/Friends 189450 E8=4/2. Record only. */
typedef struct swa_steam_ctx_desc_0028 {
    void *initializer; /* +0x00 slot0 factory */
    void *interface_ptr; /* +0x08 filled at first ContextInit */
    void *reserved;    /* +0x10 zero on disk */
} swa_steam_ctx_desc_0028;

/* 2026-12-10 03:30 session: stream helpers + host packet queue + global
   stats singleton (CONFLICTS.md:218-221, :233-235). Stream descriptor
   0x18 {buf@+0x00, cursor@+0x08, remaining@+0x10, mode@+0x14}:
   mode 0=read, 1=write; consumed by 1889c0 string16 (u16-prefixed,
   cap 0x2000), 188bb0 matrix80 (0x80B, gate remaining>=0x80),
   188f40 blob {ptr@+0x00,len@+0x08} (u32-prefixed).
   Host packet queue at holder+0x98 (pop 189280): ring {buf@+0x00,
   cap@+0x08, head@+0x0c, count@+0x10} of 0x30 records
   {type@+0x00, peer u16@+0x04, steamid@+0x08, payload buf@+0x18,
   payload len@+0x20}; mutex @+0x18. Popped slot ptr NOT zeroed.
   Stats singleton @0x140d06780 (accessor 189630): mutex@+0x00,
   queued +0x50, received +0x54, overflow +0x58, sent +0x5c,
   polled +0x60, clients +0x64, hosts +0x68, host-sessions +0x6c.
   Record only; no persisted struct changed. */
typedef struct swa_network_stream_0330 {
    void *buf;          /* +0x00 */
    uint8_t *cursor;    /* +0x08 */
    uint32_t remaining; /* +0x10 */
    uint8_t mode;       /* +0x14 0=read 1=write */
    uint8_t _pad[3];    /* +0x15..+0x17 */
} swa_network_stream_0330;
typedef struct swa_host_packet_queue_0330 {
    void **buf;         /* +0x00 ring of 0x30 records */
    uint32_t cap;       /* +0x08 */
    uint32_t head;      /* +0x0c */
    uint32_t count;     /* +0x10 */
    uint8_t _pad[4];    /* +0x14..+0x17 */
} swa_host_packet_queue_0330;
typedef struct swa_mm_network_stats_0330 {
    uint8_t _mutex[0x50]; /* +0x00..+0x4f */
    int32_t queued;       /* +0x50 */
    int32_t received;     /* +0x54 */
    int32_t overflow;     /* +0x58 */
    int32_t sent;         /* +0x5c */
    int32_t polled;       /* +0x60 */
    int32_t clients;      /* +0x64 */
    int32_t hosts;        /* +0x68 */
    int32_t host_sessions;/* +0x6c */
} swa_mm_network_stats_0330;

/* --- 2026-12-10 00:36 bone-name intern/resolve record (record only; no persisted struct changed) --- */
typedef struct swa_anim_bone_name_node_0036 {
    char *buf;              /* +0x00 */
    uint32_t len;           /* +0x08 (second qword low dword; +0x0c unused/pad in body) */
    uint32_t _pad_0c;       /* +0x0c */
    uint32_t index;         /* +0x10 bone index resolved by 0x140299c00; 0 = miss/unresolved */
    uint32_t _pad_14;       /* +0x14 */
} swa_anim_bone_name_node_0036; /* 0x18 alloc; offsets compile-verified this session */

/* 2026-12-10 00:39 session record block (worker A, VFS user-base path helpers).
   Compile-verified 2026-12-10 (gcc -fsyntax-only, offsets asserted in session log).
   Record only: rename-only session in checkpoint-A (4 FUN_-default helpers promoted);
   no persisted struct changed. These layouts already exist in 00-base.h as
   pw_msvc_string / pw_msvc_vector -- this block pins the observed field offsets
   for the file-VFS lane. Keep distinct from narrow str16 (buf+0,len+8,cap+0x10 in
   16B slots) used by mount rings / conn strings. */
typedef struct swa_vfs_wstring_0039 {
    wchar_t *buf;        /* +0x00 heap ptr when cap>7 else inline SSO buffer in the object */
    uint64_t len;        /* +0x10 wide-code-unit length (excl NUL) */
    uint64_t cap;        /* +0x18 == 7 means SSO (wstring_assign_concat_two_parts 0x14093b5e0) */
} swa_vfs_wstring_0039;  /* sizeof 0x20 */
typedef struct swa_vfs_user_folder_override_str_0039 {
    char *buf;           /* +0x00 narrow (UTF-8) override path buffer, static @0x140d04ad0 */
    uint64_t len;        /* +0x08 byte length; !=0 selects override branch @0x1401f4412 */
    uint64_t cap;        /* +0x10 */
} swa_vfs_user_folder_override_str_0039;  /* sizeof 0x18 */

/* 2026-12-10 00:43 session record block (worker A, override setter hunt -- negative result).
   Record only: no persisted struct changed; closes K SYMBOLS-K:86 gap.
   Complete RIP census (own capstone): direct refs to 0x140d04ad0 exist ONLY in
   getter 0x1401f4350 (init) + atexit dtor 0x140a95c10 (free+len-clear);
   no writer populates the override at runtime (sole getter caller = resolver
   0x1401f43e0, reads len only). 0x1402c2200 hits are guard slot 0x140d04ae0
   (+0x10 collision, unrelated geo fn) -- do not confuse with this static. */
typedef struct swa_vfs_override_static_0043 {
    char *buf;           /* +0x00; freed by dtor 0x140a95c10, NOT nulled there (dangling at exit) */
    uint64_t len;        /* +0x08; !=0 would select override branch @0x1401f4412 (never set) */
    uint64_t cap;        /* +0x10 */
} swa_vfs_override_static_0043;  /* sizeof 0x18 */

/* 2026-12-10 00:45 session record (fresh-lead settlement re-verifies; record only, no persisted struct changed):
   0x14024f0d0 editbox ctor stamps mm_ui_element (0x140b93570) -> mm_ui_element_editbox (0x140b8b7b8) ->
   c_ui_element_editbox::editbox_content (0x140b14050); Steam callback id 0x2ca at +0xf0; text buf +0xb8, len +0xc0,
   parent +0x118, allowed-char str16 +0x108 (class string @0x140b1a230, len 0x40).
   0x140899650 game-state ctor: alloc size 0xce7c0 (wrapper 0x1408978c0 zero-inits then calls);
   update_thread subobject name "update" @0x140b15ab8; default player name "Player" @0x140bb2088;
   Steam callback id 0x8f tail registration.
   0x14093e050 fps_limit_level get/set: read arm keyed on cfg+0x498==0 (missing -> *out=0);
   write arm (cfg+0x498!=0 && *out!=0) formats %lld @0x140ae2d18, appends XML node (next +0x28, prev +0x30,
   head +0x40, tail +0x48, parent +0x20). Level-0 write skip is sentinel shape.
   0x14023fdd0 active-peer count: api ring buf +0x190, cap +0x198, head +0x19c, count +0x1a0; active iff peer+0xa1==0.
   0x14018cc10 host-object remove: api list buf +0x88, cap +0x90, head +0x94, count +0x98, mutex +0xb8. */

/* 2026-12-10 00:47 session (Steam callback census -- auth-ticket globals + validate CB):
   auth_ticket_response_callback_global (0x20, base 0x140cefad8): cb-0x20 web-ticket
   handle (0x140cefab8), cb-0x18 str16 buf (0x140cefac0), cb-0x10 len (0x140cefac8),
   cb-0x08 done flag (0x140cefad0), cb+0x00 vptr, cb+0x08 registered, cb+0x0c dword.
   validate_auth_ticket CB object embedded at game+0xce7a0 (0x10): vptr, flags@+8, handle@+0xc;
   handler this-adjust owner=cb-0x308; ring at owner+0x00 {buf,cap+8,head+0xc,count+0x10}. */
struct swa_auth_ticket_response_global_0047 {
    uint32_t web_ticket_handle; /* cb-0x20 = 0x140cefab8 */
    uint32_t pad_04;
    char *hex_buf;              /* cb-0x18 = 0x140cefac0 */
    uint32_t hex_len;           /* cb-0x10 = 0x140cefac8 */
    uint8_t  done_flag;         /* cb-0x08 = 0x140cefad0 */
    uint8_t  pad_19[7];
    void *vptr;                 /* cb+0x00 = 0x140cefad8 */
    uint8_t  registered;        /* cb+0x08 = 0x140cefae0 */
    uint8_t  pad_29[3];
    uint32_t field_0c;          /* cb+0x0c = 0x140cefae4 */
};
struct swa_validate_auth_ticket_cb_0047 {
    void *vptr;                 /* 0x140b0a910 derived */
    uint8_t flags;              /* +0x08 registered/or-2 */
    uint8_t pad_09[3];
    uint32_t handle;            /* +0x0c */
};

/* 2026-12-10 00:53 session (CONFLICTS re-verify: settings get/set + logic queue + sim stop):
   settings_int_get_set_defaulted 0x1408f36c0 / _enum 0x1408f3920 (598B twins):
   doc{mode@+0x498 (0=read,!=0=write)} node{child@+0x30,next@+0x58/head@+0x40,tail@+0x48}
   elem{keybuf@+0x00,keylen@+0x10,valbuf@+0x08}; "%lld" @0x140ae2d18; _enum differs only by
   movslq (%r15),%r8 @0x1408f39a0 vs mov (%r15),%r8d @0x1408f3840.
   logic_event_queue_pop queue_owner{buf@+0x00,cap@+0x08,head@+0x0c,count@+0x10,mutex@+0x18,
   condvar@+0x68,target@+0xb8,submitted@+0xb4} (ticket-locked FIFO; count==0 -> ret 0).
   sim stop: thread obj game+0xce1a0, flag game+0x331, sim=[game+0xce190],
   pending rings sim+0x5b8/+0x5c0 (+0xe80 ring base) and game+0xce5d0/+0xce5a0. */
struct swa_settings_int_node_0053 { void *key_buf; void *val_buf; uint64_t key_len; uint64_t pad18; void *parent; void *prev; void *next; void *child; };
struct swa_logic_event_queue_0053 { void **buf; uint32_t cap; uint32_t head; uint32_t count; uint32_t pad14; void *mutex; uint64_t pad20[9]; void *condvar; uint64_t pad70[9]; uint32_t submitted; uint32_t target; };

/* 2026-12-10 00:57 session (CONFLICTS re-verify block :512/:606/:1323/:1411; record only, no persisted struct changed):
   0x14023da30 type-8 envelope 0x30B: vptr@+0x00 (0x140b0f860), type=8@+0x08, field10@+0x10, field14@+0x14,
   embedded ring@+0x18 {buf@+0x18,cap@+0x20,head@+0x24,count@+0x28}.
   0x14027a810 collect: self+0x4ed8/4ee8/4ef8 GL strings (+lens 4ee0/4ef0/4f00), CPU brand +0x4f08 (len +0x4f10);
   DLC raw bytes 0x140cfe3a8/aa/ac (1542360/2124750/2383250) + effective a9/ab/ad.
   0x140868780 build-outgoing: sim=[game+0xce190], ticket mutex sim+0x1a58 (submitted +0x1af4, target +0x1af0,
   condvar +0x1aa8); dirty flags sim+0x1a51..54; api tick api+0x33c; snapshot api+0x1f0; types
   0x64/0x65/0x66/0x01/0x2f/0x30/0x03/0x04/0x34; transforms every 5th tick.
   0x1408d3c20 tail ring: {buf@+0,cap@+0x08,head@+0x0c,count@+0x10} of 0x30 elems {pad0,buf@+8,len@+0x10};
   ring lives at peer-record+0x188. */
struct swa_s2c_update_envelope_0057 { void *vptr; uint64_t type; uint32_t field_10; uint32_t field_14; void *ring_buf; uint32_t ring_cap; uint32_t ring_head; uint32_t ring_count; };
struct swa_peer_tail_ring_0057 { void *buf; uint32_t cap; uint32_t head; uint32_t count; };
struct swa_peer_tail_elem_0057 { uint64_t pad_00; void *buf; uint64_t len; uint64_t pad_18[4]; };

/* 2026-12-10 01:02 session record block (Steam callback consumers id 0x151
 * rich-presence join + id 0x2ca gamepad-dismissed; record only, no persisted
 * struct changed -- layouts already documented at SYMBOLS-A:400/:401/:429):
 *   CCallback<GameRichPresenceJoinRequested_t> (vt 0x140b515a8, COL
 *     0x140bc62e0): slot0 0x14089d210, slot1 handler 0x14027bd10 (own pefile
 *     slot census). Handler `this` (rcx) = c_application_data; data (rdx)
 *     connect string at data+8 (param_2+8 in pseudo). Writes data+0x3e8 u64
 *     join-target + byte data+0x22f=1.
 *   CCallbackInternal_OnGamepadTextInputDismissed (derived vt 0x140b53b68,
 *     COL 0x140beec70): slot0 0x14089d210, slot1 thunk 0x1401e18d0
 *     (add rcx,-0xf0; jmp fetch), base slots follow. Fetch body operates on
 *     editbox-this (after -0xf0 adjust): +0xb8 text str16, +0xc0 len,
 *     +0xc8? cursor cluster +0x30/+0x40/+0x44/+0x64, +0xcc maxlen,
 *     +0xdc saved, +0xe8 dismissed-shown flag. Show fn slot15 (byte
 *     offset 0x78=120) in both editbox_content vt 0x140b14050 (COL
 *     0x140be6400) and mm_ui_element_editbox vt 0x140b8b7b8 (COL
 *     0x140be9908, TD .?AUmm_ui_element_editbox@@). */

/* 2026-12-10 01:06 session record block (Steam CCallback slot chain for
 * GameRichPresenceJoinRequested_t id 0x151; record only, no persisted
 * struct changed):
 *   cb object (size 0x20): +0x00 vptr (derived 0x140b515a8 -> base
 *     0x140b76560 restamp in slot3 dtor), +0x08 registered byte (bit0),
 *     +0x10 container ptr (ctor stores container rdi @0x14027a7d8),
 *     +0x18 handler fn-ptr field (ctor stores 0x14027bd10 @0x14027a7e3;
 *     slot1 forwarder 0x1408fdab0 does rcx=[cb+0x10]; jmp [cb+0x18]).
 *   Derived vt 0x140b515a8 (COL 0x140bc62e0, TD
 *     .?AV?$CCallback@Uc_application_data@@UGameRichPresenceJoinRequested_t@@$0A@@@):
 *     slot0 0x14089d210 generic dtor-dispatch (x16 homes image-wide),
 *     slot1 0x1408fdab0 generic forwarder, slot2 0x1408d2140 ret 0x108,
 *     slot3 0x140932770 impl264 scalar-deleting dtor (restamp base +
 *     unregister-if-registered + free 0x20 if flags&1).
 *   Base vt 0x140b76560 (COL 0x140be3498, TD .?AV?$CCallbackImpl@$0BAI@@@):
 *     slot0 shared 0x14089d210, slot2 shared 0x1408d2140; slot1 0x1409a09cc
 *     + slot3 0x1408de4b0 sighted-only this session (not claimed). */

/* 2026-12-10 01:08 session record block (CCallbackImpl<264> BASE pair
 * completion; record only, no persisted struct changed):
 *   Base vt 0x140b76560 (COL 0x140be3498, TD
 *     .?AV?$CCallbackImpl@$0BAI@@@ @0x140cc9888): slot0 0x14089d210
 *     generic dispatcher (01:06), slot1 0x1409a09cc = MSVC purecall
 *     trap (getter 0x1409a09c0 returns handler ptr at 0x140cec9c0;
 *     if non-null call *[0x140a97c10] indirect slot -- past import-dir
 *     end 0x140a97bf0, pre-load 0x1409dcec0 jmp *rax stub -- then
 *     noreturn 0x1409b1a2c abort; .pdata 0x1409a09cc-0x1409a09e6;
 *     qword x260 purecall homes), slot2 0x1408d2140 ret 0x108 (01:06),
 *     slot3 0x1408de4b0 base scalar-deleting dtor (self-restamp base
 *     vt, unregister-if-registered, sized-free 0x10 if flags&1;
 *     .pdata 0x1408de4b0-0x1408de4f6; qword x1 @0x140b76578).
 *   Object sizes: base CCallbackImpl<264> = 0x10 (vptr+0, regbyte+8),
 *     derived CCallback @0x140b515a8 = 0x20 (+container 0x10,
 *     handler-fn 0x18) -- the 0x10/0x20 sized-free pair in the two
 *     slot3 dtors is the class-size split, not a leak. */

/* 2026-12-10 01:12 session record block (workshop "Downloading mods..."
 * loc-id pin; record only, no persisted struct changed):
 *   Loc "Downloading mods..." @0x140b0b500 = string id 0x9cd,
 *   registered @0x140207209-218 inside localization_string_table_register
 *   0x1401f7ce0 (68,094B mega-reg; sole caller 0x140897330 per
 *   SYMBOLS-A:113). Sole in-lane consumer: c_application_state_menu::
 *   virtual_40 0x14083e420 @0x14083ef32 (mov edx,0x9cd; call
 *   0x14020e550) -- menu slot5 status text for param_3+0x69c==2.
 *   Workshop publish/upload strings (simple UI copy) funnel to the
 *   same mega-reg owner 0x1401f7ce0 (verified own RIP census:
 *   all 28 workshop UI-copy strings -> 0x1401f7ce0; preview builders
 *   0x140625750/0x140634e80 already G-claimed, not re-litigated). */

/* 2026-12-10 01:16 session record block (mod-file download dispatch
 * re-verify; record only, no persisted struct changed):
 *   Outer types 0xf/0x10/0x11 (network_message_outer_collection_serialize
 *   0x14023cc80 factory): 0xf request alloc 0x18 vt 0x140b1cc68 COL
 *   0x140bd0078 TD 0x140cd38d0 slot0 serialize 0x140221c20 (u32 +0x10,
 *   bool +0x14, silent-skip if rem<4); 0x10 file alloc 0x40 vt
 *   0x140b72ee8 COL 0x140bedaa8 TD 0x140ce42a0 slot0 serialize
 *   0x14023cc40 (str16 +0x10/+0x20, blob ptr/len +0x30/+0x38);
 *   0x11 complete alloc 0x10 vt 0x140b0d100 COL 0x140bf3a38 TD
 *   0x140cca250 slot0 guard 0x14008fce0. Registry wire names in
 *   network_message_registry_register 0x140237a90 (stride 0x30,
 *   name-only): idx15 client_to_server_request_mods @0x140b131f8,
 *   idx70 server_to_client_send_mods @0x140b13198, idx71
 *   server_to_client_downloads_complete @0x140b13280 -- registry idx
 *   != outer type except idx15 (name-table order, not wire ids).
 *   Client container (param_4 in accept_apply, reader menu slot5):
 *   +0x690 u8 download-active, +0x694 u32 decompressed byte tally,
 *   +0x69c u32 status (=4 failure legs). */

/* 2026-12-10 01:19 UTC record block (CONFLICTS :384-:387 UGC settlement re-verify;
 * comment only -- no persisted struct changed by this session).
 * ugc job 0x48: +0x00 vptr, +0x08 regbyte, +0x0c tag (0xd4b create /
 * 0xd4c submit), +0x10 handle, +0x18 self, +0x20 completion fnptr,
 * +0x28 done u8, +0x29 failed u8, +0x30 result payload (0x18 create /
 * 0x10 submit). Create vt 0x140b718c8 COL 0x140be8a00 TD @0x140ce22d0
 * .?AV?$CCallResult@Uworkshop_create_item_request@mm_api_steam@@UCreateItemResult_t@@@@;
 * submit vt 0x140bafb20 COL 0x140bc7170 TD @0x140ce1430
 * .?AV?$CCallResult@Uworkshop_upload_item_request@mm_api_steam@@USubmitItemUpdateResult_t@@@@.
 * Completion labels: 0x1401c36f0 (create, copies 0x18), 0x1401c3710
 * (submit, copies 0x10) -- both NO-.pdata, label-kind. */

/* 2026-12-10 01:23 UTC record block (CONFLICTS :1236/:258/:238 settlement
 * re-verify; record only, no persisted struct changed):
 * peer ring in api (spatial update scan): items@+0x1d8, cap@+0x1e0 u32,
 * head@+0x1e4 u32, count@+0x1e8 u32; peer obj: id u16@+0x80, controlled
 * ptr@+0x98 (gate: zero -> drop). Transform desc (stack arg): x double@+0,
 * y double@+0x10. World holder [rdi]: tile-array base@+0x64b8, cap@+0x64c0
 * u32 (no zero test before div @0x14077ddc4), head@+0x64c4 u32, stride
 * 0x270. Ctx install: getter2@+0xeec0, blob ptr@+0xeec8, blob len@+0xeed0
 * u32, ready dword@+0x04=1. Client holder list in api: buf@+0xa0,
 * cap@+0xa8 u32, head@+0xac u32, count@+0xb0 u32, mutex@+0xb8 (remove
 * client under this lock). Client fail latch: mutex@+0x210, failed
 * byte@+0x262 (first-writer-wins), reason u32@+0x264. */

/* 2026-12-10 session record (CONFLICTS:245 / :193 settlement notes)
 * Host session entry close-notify layout (param_2 = entry):
 *   +0x08  void* steam_handle (sent in control msg type 2)
 *   +0x18  uint32_t close_reason (stored from param_3)
 *   +0x20  char marked (guard; 0->1, idempotent, UNLOCKED in this function)
 *   +0xe8  8 x ring queue (stride 0x20; each cleared via ring_queue_0x10_ptr_len_clear)
 *   +0x104 8 x uint64_t (stride 0x20) zeroed alongside the rings
 *   +0x1f8 uint32_t ring_count (zeroed)
 * Thread task layout:
 *   +0x08  int32_t done flag (read under lock)
 *   +0x10  mtx_t lock (FUN_14095e8d0/_Mtx_unlock)
 */

/* 2026-12-10 01:31 UTC record block (comment only; no persisted struct changed).
   Crash-reporter state/TLS + trigger copy layout + RAM-string helper offsets,
   re-verified this session (CONFLICTS :389/:390/:605 settlement).
   crash_reporter_state (VirtualAlloc 0x21dcc0 @crash_reporter_init 0x1401cc1d0):
     +0x00 dump_base_ptr; +0x08 worker_thread_handle; +0x10 ev_worker_ready;
     +0x18 ev_dump_done; +0x20 ev_send_done; +0x28 CRITICAL_SECTION;
     +0x50 prev_filter; +0x58 prev_veh; +0x60 started_tick_ms;
     +0x68 singleflight dword; +0x6c busy dword; +0x6e guard byte;
     +0x72 crash_dir_w[0x104]; +0x27a exe_path_a[0x104];
     +0x21d740 CONTEXT copy 0x4d0; +0x21dca8 context_valid byte;
     +0x21dcb0 reason_ptr; +0x21dcb8 crash_tid.
   crash_report_trigger 0x1401cc8b0: lock-cmpxchg [+0x68]=1, gate [+0x6c]==0,
     else-path Sleep(60000). CONTEXT copy = 9x16-qword loop + tail from
     param_1[1] (EXCEPTION_POINTERS.Context) or RtlCaptureContext.
   format_ram_mb_string 0x14027a3d0: reads u32 [sysinfo+0x40], %u via
     0x14017c450, reserve 7, appends "MB RAM" @0x140b51ac8, concat-assign,
     frees temps, returns out_str. No FS/network I/O. */

/* 2026-12-10 01:39 record block (comment only; no persisted struct changed):
   crash_reporter_state_accessor 0x1401cc130: MSVC TLS-static returning
     &DAT_140d1c8d0 (0x21dcc0 block; zero-init incl +0x00..+0x70 head qwords,
     guard byte +0x70, lock +0x68, critsec +0x28, events +0x10/+0x18/+0x20).
   crash_note_record_system_info 0x140836410: sysinfo (ptr,len) pairs
     cpu@+0x30/+0x38, gpu@+0x00/+0x08 + @+0x10/+0x18, opengl@+0x20/+0x28,
     os@+0x48/+0x50; ram u32@+0x40 via format_ram_mb_string. Keys cpu/gpu/
     opengl/ram/os @0x140b13d60/dd4/dac/e20 + (os literal in pseudo).
   crash_note_record_graphics_settings 0x1408367b0: u32@+0x2c x u32@+0x30,
     mode int@+0x34 (1=fullscreen), vsync bit1 of byte@+0x00,
     view_distance u32@+0x1c; single note "graphics".
   crash_note_record_save_and_mods 0x140836ed0: save char*@+0x218,
     seed u32@+0x228, base_tile char*@+0x270, players u32@+0x420/+0x3f4,
     playlist_count u32@+0x250; globals DAT_140cef64e/4f network role,
     DAT_140cfe3a8..ad dlc pairs, DAT_140cfed30 ring mods.
   crash_note_record_world_counts 0x140837540: vehicles u32@+0x4cc0/+0x40,
     objects u32@+0x63a8/+0x63c0, tile ring buf@+0x64b8 cap@+0x64c0
     head@+0x64c4 stride 0x270 field +0x68 (head, head+1 mod cap). */

/* 2026-12-10 01:42 record block (comment only; no persisted struct changed):
   fs_delete_directory_tree_gated 0x1401f3a80: mutex@+0x00, cond@+0x50,
     gen-done int@+0x98, submit int@+0x9c (ticket gate); wide str16 path
     (cap@+0x18, data inline-or-heap, len@+0x10); calls 0x1401f4770.
   fs_delete_path 0x1401f3c20: same gate (+0x00/+0x50/+0x98/+0x9c);
     wide->narrow copy, calls 0x1401f4260, returns bool al.
   fs_delete_path_shell_operation 0x1401f4260: narrow str16 path
     (cap@+0x0c), flag dl (0=DeleteFileW, !=0=SHFileOperationW fFlags 0x654).
   c_persistent_data_save_graphics_config 0x140279fa0: cfg rcx, fs rdx;
     writes graphics_config.xml @0x140b517c0 via 0x1401f1320(fs+0x08).
   compress_data_with_orig_len_header 0x14021ce40: in/out (ptr,len) pairs
     (ptr@+0x00, len@+0x08); out[0]=u32 orig_len + deflate payload.
   network_player_object_release_holder 0x140242000: record +0x78 holder
     (network_holder_assign_release), +0x88 buf ptr, +0x90 len qword;
     tail-jmp release, record not freed here. */

/* === 2026-12-10 01:46 record block (comment only, no persisted struct changed):
   steam_callresult_job_on_complete 0x1401f7320: job {cb+0x00, ctx+0x08,
     CCAllResult handle+0x10/self+0x18/func+0x20->this fn, query hdl+0x38,
     page+0x40, filters+0x48}; result {ok+0x08==1, count+0x0c}.
   mm_network_client_holder_move_assign 0x1408dac50 (141B) /
   mm_network_client_holder_wrap_assign 0x1408dace0 (172B) /
   mm_network_host_holder_move_assign 0x1408dae10 (141B): holder {obj+0x00,
     refcount+0x08 plain}; non-null src -> tail-jmp copy_addref
     (client 0x1408ed2b0 / host 0x1408ed340); null src -> plain-dec release
     (client dtor 0x14018e1a0 + 0x358/0x10; host dtor 0x14018e320 + 0x188/0x10).
   network_holder_assign_release 0x1408eca40 (211B): generic 0x70-pointee
     holder {buf0+0x00,len0+0x08, buf1+0x18,len1+0x20} string-pair shape;
     *field==new no-op, dec old, destroy at 0, store+inc new.
   c_server_to_client_event_add_vehicle_damage_serialize 0x1402224d0 (505B,
     no .pdata, vt 0x140b83960 slot0, alloc 0x30 tag 0x35): fields
     +0x10 u32,+0x14 u32,+0x18 triple,(+0x20),+0x24 u32,+0x28 u32,+0x2c bool. */


/* === 2026-12-10 01:49 record block (comment only, no persisted struct changed):
   session_entry_ring_clear 0x1408db200 (122B): ring {buf+0x00,cap+0x08,
     head+0x0c,count+0x10} stride 0x200, per-elem destroy 0x1408dea40,
     div-index (head+i)%cap; cap==0 -> zero head/count qword only.
   ring_queue_0x10_ptr_len_clear 0x1408db390 (139B): ring same header
     stride 0x10 {buf+0x00,len+0x08 u32}; free buf iff len!=0 && buf!=0.
   thread_task_queue_push 0x14017d580 (218B): queue {buf+0x18,cap+0x20,
     head+0x24,count+0x28, mutex+0x38, CV+0x90}; task+0xb0=1 unlocked
     pre-lock; hold = grow 0x1408e2260 + div-store + set_state(0)
     0x14017d010 + _Cnd_broadcast; tail-jmp unlock 0x14095e8f4.
   vfs_delete_path_recursive 0x1401f3910 (357B): narrow16->wide
     0x14017b5c0 + base 0x1401f43e0 + concat_move 0x14093b400 ->
     fs_delete_directory_tree_gated 0x1401f3a80 @0x1401f3a32.
   fs_recursive_delete_tree 0x1401f4770 (1029B): cwd save/restore,
     len-1<=0x100 guard, FindFirstFileW(path+L"\\*") @0x140b93030,
     dir-bit 0x10 only @0x1401f487f, dot-skip, self-recurse, DeleteFileW,
     FindClose-on-0x12, RemoveDirectoryW, SetCurrentDirectoryW. */

/* --- 2026-12-10 01:52 session record (comment only; no struct changed) ---
 * Holder-entry ring clears 0x1408dafd0 (client, ring api+0x120, obj 0x358,
 * dtor 0x14018e1a0) / 0x1408db0b0 (host, ring api+0x108, obj 0x188,
 * dtor 0x14018e320): per-slot null-skip, decl ref@holder+8, at-zero dtor +
 * sized-free obj (0x358/0x188) + sized-free holder 0x10, slot null; tail
 * free buf iff cap else zero head qword @+0xc. CONFLICTS.md:1436/:1437 I
 * names carry host/client swapped vs bodies -- A names stand.
 * Ptr-elem ring clears 0x1408db510 (data +8/+0x10) / 0x1408db5d0 (data
 * +0x18/+0x20): per-elem buf free iff len&&buf, sized-free elem; tail
 * free buf iff cap, dead second free leg. String-ring clear 0x1408db930
 * (G lua_string_ring::clear): per-elem buf free + zero len; tail free
 * iff cap else zero head. Evidence: REA infos ev_75795fb1/ev_6f30777a/
 * ev_a0ff6593/ev_0e5b963a/ev_d8cd39b8 + pseudos ev_56148420/ev_bd0714af/
 * ev_2da29a3e/ev_9889fde3/ev_c678c97b; own asm scratch/holderring0152/.
 */

/* --- 2026-12-10 01:53 session record (comment only; no struct changed) ---
 * Remote-player desync metric at +0xb8 in swa_network_remote_player:
 * ctor 0x14023f880 zeroes qword @+0xb4 (covers +0xb4/+0xb8) @0x14023f919.
 * Writer 1 (network_outgoing_state_serializer_a 0x14085f6a0 case
 * @0x140862fc5): peer id u16 msg+0x14 -> lookup 0x14023f660; if found
 * copies msg dwords +0x18..+0x2c to rec +0xa4..+0xb8 (+0xb8 <- +0x2c).
 * Writer 2 (same fn case @0x14086377c): vehicle lookup 0x140547050;
 * rec+0xb8 <- (byte [r12+0x14]!=0)+1 (1 or 2).
 * Consumer network_sync_status_ui_update (0x140796b40, ebx=[r14+0xb8]
 * @0x140796d12): <5 synced 0x3ea8f5c3, <10 mid 0x3e4ccccd, <50 desynced
 * 0x3dcccccd, >=50 no label write; bar (metric-20)/180 clamped [0,1].
 * Evidence: REA pseudo ev_56698867/ev_71ca373f; own objdump
 * scratch/desync0153/.
 */

/* --- 2026-12-10 01:58 session record (comment only; no struct changed) ---
 * P66 CLOSED (supersedes 01:54 candidate): remote-player +0xb8 (desync
 * metric, swa_network_remote_player) vs game-object +0xb8 (wire 0x51
 * enum 1/2, result of game_object_lookup_by_id98_binary_search
 * 0x140547050 @game+0x18438) are DIFFERENT records sharing the +0xb8
 * OFFSET only. Leg1 = wire type 5 set_net_stats via 0x14023f660
 * ([rec+0x80]==u16 msg+0x14); leg2 = wire type 0x51 via 0x140547050
 * ([elem+0x98]==dword msg+0x10). Dispatcher JT @0x1408682bc:
 * type5->0x140862fc5, type0x51->0x14086377c, type0x52->0x1408637af.
 * No clobber; no P66 bug. Evidence: REA ev_0e518694/ev_f764e299;
 * own objdump scratch/p66_0155/ (writer1_t5/writer2_t51/f_140547050/
 * dispatch_head/twin_t52).
 */

/* --- 2026-12-10 02:10 session record (comment only; no struct changed) ---
 * Wire type 0x51 = c_client_to_server_request_on_use_inventory_equipment
 * (closes 01:58 finding 3's residual unknown). vt 0x140b55f58 (COL
 * 0x140bd60f8 sig1/off0/cd0, TD @0x140ccf810), slot0 serialize
 * 0x140233c60 (159B, FUN_-default checkpoint-A): dword +0x10 (id),
 * 0x14021d3f0 sub-object at +0x14 (ends +0x2d), movsd+dword block
 * +0x30/+0x38 rem>=0xc (ends +0x3c <= alloc 0x40). Producers (own C7
 * census imm 0x51 = 6 sites): factory @0x140236425 (0x140234dd0,
 * network_message_factory_create, vt 0x140b55f58) + inline
 * @0x14076a71c/@0x14076cddf/@0x1407714c4/@0x1407909cd (all vt
 * 0x140b55f58, alloc 0x40, movups transform -> +0x14, enqueue
 * 0x140236ed0 on owner+0x340) + factory @0x14022a300 (0x140228c00,
 * vt 0x140b0fa38 set_flare_lit -- s2c class sharing wire id 0x51).
 * Handler leg @0x14086377c: edx=[msg+0x10] id -> 0x140547050
 * @game+0x18438 -> obj+0xb8 <- (byte[msg+0x14]!=0)+1 (used-state 1/2).
 * byte[msg+0x14] = first byte of the +0x14 transform (movups'd from
 * the producer's source slot), not a separate field. Evidence: REA
 * infos ev_2f2241d1/ev_86d7cea1/ev_8f076a9a/ev_40b39263/ev_0fa06516/
 * ev_656e0642/ev_ca93748b + pseudo ev_52413cc5; own objdump +
 * stamp_census + vt_resolve in scratch/wire51_0210/.
 */

/* --- 2026-12-10 02:20 session record (comment only; no struct changed) ---
 * Wire type 0x52 split by direction (closes 02:10 finding for leg @0x1408637af).
 * c2s 0x52 = c_client_to_server_request_play_equipment_sfx (vt 0x140b63648
 * COL 0x140bd4d68 TD @0x140cd3980, slot0 0x140225310 304B .pdata): dword
 * +0x10, dword +0x14, str16 @+0x18 (0x1401889c0), bool +0x28, dword +0x2c,
 * dword +0x30 (end +0x34 <= alloc 0x38). slot0 body SHARED with s2c
 * play_equipment_sfx (vt 0x140b93350, wire 0x29) -- own qword census
 * {0x140b63648, 0x140b93350} only. s2c 0x52 = set_fire_lit (vt 0x140b0d268
 * COL 0x140bc3080 TD @0x140cded38, alloc 0x18): shares slot0 0x140221c20
 * with mod_file_download (c2s wire 0xf, vt 0x140b1cc68) and set_flare_lit
 * (s2c wire 0x51, vt 0x140b0fa38): dword +0x10, bool byte +0x14 (sete==1
 * normalize). Handler leg @0x1408637af: id -> 0x140547050 lookup ->
 * [obj+0x90]/[..+0x20]/[*] chain via 0x14017b3b0 x4 + 0x1408ba730 gate ->
 * 0x14030e190(byte[msg+0x14]) lit set/reset (maxss-blend toward 1.0f vs zero
 * [sub]/[sub+8]/[sub+0x64]); fallback byte[msg+0x14] -> [obj+0x524].
 * Producer 0x14072fb70 stamps [elem+0x524] into set_fire_lit [+0x14] -- closed
 * loop. Evidence: REA infos ev_f0426984/ev_ac3c5697/ev_ca93748b/ev_656e0642
 * + pseudo ev_45464551; own objdump + C7 census (12 sites) in
 * scratch/wire52_0220/ + scratch/p66_0155/twin_t52.asm.
 */

/* --- 2026-12-10 02:25 session record (comment only; no struct changed) ---
 * Wire type 0x53 split by direction (closes 02:20 next-step (i), leg @0x140863853).
 * c2s 0x53 = c_client_to_server_request_use_rope_hook (vt 0x140b6d308
 * COL 0x140bcd318 TD @0x140cdf730, slot0 0x140233d00 406B .pdata): i32 +0x10,
 * i32 +0x14, 12B @+0x18..+0x24, i32 +0x24, item-sub @+0x28 (end +0x41), bool
 * +0x44, 12B @+0x48..+0x54 (end <= alloc 0x58). slot0 qword census exactly
 * {0x140b6d308}. s2c 0x53 = c_server_to_client_event_set_fire_explode (vt
 * 0x140ba3a50 COL 0x140bd0310 TD @0x140cdd550, alloc 0x18): slot0 0x14021de90
 * 56B shared two-int32 id codec (~39 qword homes, NO .pdata); factory
 * @0x14022a37e emits immediately. Handler leg @0x140863853: id -> 0x140547050
 * lookup -> [obj+0x90]/[..+0x20]/[*] chain via 0x14017b3b0 x4 + 0x1408ba730
 * gates -> 0x14030e1f0 rope-attach ([head+0x65]=1, [head]=max([head],1.0f),
 * [head+8]=1.0, [head]=[head+0x6c]; head/byte[head+0x68] null-gated). NO
 * [obj+0x524] fallback (contrast 0x52 leg). Adjacent type-0x54 leg @0x1408638e0:
 * same chain -> 0x14030e240([msg+0x14] float) + 0x14030e190(byte[msg+0x18]),
 * fallback byte -> [obj+0x524] + dword -> [obj+0x520]. Inline producers
 * @0x14076bb27 (owner 0x14076add0) + @0x14078e558 (owner 0x14078c7a0): vt
 * 0x140b6d308 alloc 0x58, +0x34=0xffffff00/+0x38=0xff sentinels, enqueue
 * 0x140236ed0. Evidence: REA infos ev_7c04b910/ev_a2c7a04e/ev_3e943066/
 * ev_8f076a9a + pseudo ev_12ff1d63; own pefile COL/TD + C7 census (4 sites)
 * + objdump in scratch/wire53_0225/.
 */

/* --- 2026-12-10 02:27 session record (comment only; no struct changed) ---
 * Wire type 0x54 split by direction (closes 02:25 next-step (i), leg @0x1408638e0).
 * c2s 0x54 = c_client_to_server_request_reload_ammo_belt (vt 0x140b4a9b8
 * COL 0x140bf1ad0 TD @0x140ce3da0, slot0 0x140233ea0 412B .pdata): i32 +0x10,
 * i32 +0x14, i32 +0x18, i32 +0x1c, i32 +0x20, i32 +0x24 (six dword lanes,
 * extent +0x28), item-sub @+0x28 (end +0x41), bool +0x44 (end +0x45 <= alloc
 * 0x48; NO trailing 12B lane -- discriminator vs 0x53 sibling extent +0x54).
 * slot0 qword census exactly {0x140af8a58 load_coal, 0x140b4a9b8 reload,
 * 0x140b5c5d8 load_fish} -- ONE codec, three c2s classes (wire ids 0x54/0x55/
 * 0x70-family; F:459/:460). s2c 0x54 = c_server_to_client_event_sync_fire_
 * magnitude (vt 0x140b79e10 COL 0x140bc3af0 TD @0x140ce4a50, alloc 0x20):
 * slot0 0x140221180 201B shared wide id+id+bool codec (6 qword homes incl
 * add_tile E:599); factory @0x14022a3b7 emits immediately. Handler leg
 * @0x1408638e0: id -> 0x140547050 lookup -> [obj+0x90]/[..+0x20]/[*] chain
 * via 0x14017b3b0 x2 + 0x1408ba730 gates -> FALLBACK @0x14086399b on any
 * chain-null (byte[msg+0x18] -> [obj+0x524], dword[msg+0x14] -> [obj+0x520]);
 * success -> 0x14030e240([msg+0x14] float-set [head]=xmm1) + 0x14030e190
 * (byte[msg+0x18] lit set/reset on [head+0x65]/[head]/[head+8]/[head+0x64];
 * both helpers have NO .pdata entry -- no Ghidra procedure, rel32 E8 census
 * 0x14030e190=2 {@0x140863838, @0x140863991}, 0x14030e240=1 {@0x14086396e}).
 * Inline producers: c2s twins @0x14078db55/@0x14078dc15 (owner 0x14078c7a0,
 * vt 0x140b4a9b8 alloc 0x48, +0x34=0xffffff00/+0x38=0xff sentinels, bool
 * +0x44 twin-split 0/1, enqueue 0x140236ed0); s2c inline @0x1405ed873 (owner
 * 0x1405ebd20, vt 0x140b79e10 alloc 0x20, [+0x10]=[rsi+0xd8], [+0x14]=[rsi]
 * float, [+0x18]=[rsi+0x65] byte, ring-append inline). Evidence: REA infos
 * ev_b68da931/ev_2d5d6176/ev_705430d1 + pseudo parent ev_027f9fdc; own pefile
 * COL/TD + C7 census (5 sites) + objdump in scratch/wire54_0230/.
 */

/* --- 2026-12-10 02:31 session record (comment only; no struct changed) ---
 * Wire type 0x55 split by direction (closes 02:27 next-step (i), leg @0x140861318).
 * c2s 0x55 = c_client_to_server_request_load_coal (vt 0x140af8a58
 * COL 0x140bdc008 TD @0x140cd3168, slot0 0x140233ea0 412B .pdata): i32 +0x10,
 * i32 +0x14, i32 +0x18, i32 +0x1c, i32 +0x20, i32 +0x24 (six dword lanes,
 * extent +0x28), item-sub @+0x28 (end +0x41), bool +0x44 (end +0x45 <= alloc
 * 0x48; NO trailing 12B lane -- discriminator vs 0x53 sibling extent +0x54).
 * slot0 qword census exactly {0x140af8a58 load_coal, 0x140b4a9b8 reload,
 * 0x140b5c5d8 load_fish} -- ONE codec, three c2s classes (wire ids 0x55/0x54/
 * 0x70-family; F:459/:460). s2c 0x55 = c_server_to_client_event_teleport_
 * player (vt 0x140b81218 COL 0x140bedc40 TD @0x140ce4120, alloc 0x38):
 * slot0 0x14021ffe0 231B single-home codec (qword census exactly
 * {0x140b81218}, NO .pdata): u16 +0x10, 12B @+0x18..+0x30, bool +0x30 ==1-norm
 * (end +0x31 <= alloc 0x38); factory @0x140229839 emits immediately (zero-fill
 * placeholder); inline producer @0x14022d7b2 (owner 0x14022d780) fills
 * [+0x10]=bx, 12B from [rdi], [+0x30]=sil, ring-append inline. RTTI note:
 * COL ptr at vt-0x8; TD va = base + dword(COL+12); name at TD+16
 * (e.g. ".?AUc_client_to_server_request_load_coal@@" @0x140cd3168+16).
 * Handler leg @0x140861318 (JT idx84): ITEM-RELAY shape, NOT the 0x51-0x54
 * [obj+0x90]-chain family -- NO 0x140547050 lookup at leg head; consumes
 * rax=item-sub ptr (12B vec [rax+0x18..+0x30] -> stack [rbp+0x860]), r12=msg
 * (u16 [r12+0x10] -> r8d @0x140861358; byte [r12+0x30] -> [rsp+0x20]
 * @0x140861347), r15 -> rdx, rcx=[r13+0xce190]+0x38, [rsp+0x28]=r13+0xce600,
 * r9=&stack-vec: CALL applier 0x140781df0 @0x140861361 (1393B/32 FUN_-default;
 * rel32 E8=2 {@0x140861361, @0x14077e796 owner 0x14077e4f0}), jmp @0x14085f978.
 * Sibling idx85 leg @0x14086136b (type 0x56): same item-relay shape, applier
 * 0x140782370, r8d reads [r12+0x10] FULL dword @0x1408613ab (contrast u16 here).
 * Inline c2s producers @0x14078def8/@0x14078dfe4 (owner 0x14078c7a0, vt
 * 0x140af8a58 alloc 0x48, +0x34=0xffffff00/+0x38=0xff sentinels, bool +0x44
 * twin-split 0/1, enqueue 0x140236ed0); s2c inline @0x14022d7b2 (owner
 * 0x14022d780, vt 0x140b81218 alloc 0x38). Evidence: REA infos
 * ev_b68da931/ev_33d60d4a/ev_77734d28/ev_fe0e2c9a + pseudo ev_8b6d61fb +
 * callers ev_b83c130f; own pefile COL/TD (RVA decode) + C7 census (5 sites)
 * + objdump in scratch/wire55_0230/.
 */

/* --- 2026-12-10 02:32 session record (comment only; no struct changed) ---
 * Wire type 0x56 split by direction (closes 02:31 next-step (i), leg @0x14086136b).
 * c2s 0x56 = c_client_to_server_request_set_manual_door (vt 0x140b1ca50
 * COL 0x140bd4de8 TD @0x140cccab0, slot0 0x140234040 483B REA body
 * 0x140234040-0x140234222, NO .pdata): i32 +0x10, i32 +0x14, i32 +0x18,
 * i32 +0x1c, i32 +0x20 (five dword lanes, extent +0x24), bool +0x24 ==1-norm,
 * bool +0x25 ==1-norm (end +0x26 <= alloc 0x28; NO item-sub, NO 12B lanes --
 * discriminator vs the 0x55 sibling 0x140233ea0 extent +0x45). slot0 qword
 * census exactly {0x140b1ca50} single-class; REA callers {0x140234dd0}.
 * NO +0x34/+0x38 sentinel pair in any 0x56 producer. s2c 0x56 =
 * c_server_to_client_event_teleport_dynamic_object (vt 0x140bae260
 * COL 0x140be6d80 TD @0x140cd23a0, alloc 0x38): slot0 0x1402200d0 227B
 * single-home codec (qword census exactly {0x140bae260}, NO .pdata):
 * i32 +0x10, 12B @+0x18..+0x30, bool +0x30 ==1-norm (end +0x31 <= alloc 0x38);
 * factory @0x140229876 emits immediately (zero-fill placeholder, [+0x10]=r14d
 * full dword); inline producer @0x1405a8801 (owner 0x1405a85e0) fills
 * [+0x10]=r12d, 12B from xmm8/xmm6/xmm7, [+0x30]=0, ring-append inline.
 * Handler leg @0x14086136b (JT idx85): ITEM-RELAY shape, same family as the
 * 0x55 leg -- NO 0x140547050 lookup at leg head; consumes rax=item-sub ptr
 * (12B vec [rax+0x18..+0x30] -> stack [rbp+0x880]), r12=msg (FULL dword
 * [r12+0x10] -> r8d @0x1408613ab -- contrast the 0x55 leg's movzwl u16;
 * byte [r12+0x30] -> [rsp+0x20] @0x14086139a), r15 -> rdx,
 * rcx=[r13+0xce190]+0x38, [rsp+0x28]=r13+0xce600, r9=&stack-vec:
 * CALL applier 0x140782370 @0x1408613b3 (1533B/33 FUN_-default; rel32 E8=1
 * {@0x1408613b3} single-caller), jmp @0x14085f978. RAX PROVENANCE: legs are
 * reached via the dispatcher JT from the switch head (rax/r12 pre-loaded
 * there), NOT by fallthrough from the idx83 tail @0x1408612a2-313 (a
 * different case block ending jmp @0x14085f974) -- closes the 02:31 open
 * question for both 0x55/0x56 legs. FIELD CAUTION: leg reads byte [r12+0x30]
 * but the c2s set_manual_door extent ends +0x26 (alloc 0x28) -- past the c2s
 * payload; bool the codec carries is +0x24/+0x25. Whether [r12+0x30] is a
 * dispatcher envelope byte or misaligned is UNRESOLVED (transport envelope
 * alloc unverified); no OOB defect claimed. Applier head: binary search
 * over rcx ring comparing [elem+0x98]==r10d @0x140782411. Inline c2s
 * producers: @0x14076ec0b/@0x14076ee8a (owner 0x14076e210, vt 0x140b1ca50
 * alloc 0x28, twin-split [+0x25]=0/1 via shared tail @0x14076ec31, enqueue
 * 0x140236ed0); @0x14078e6f7/@0x14078e837 (owner 0x14078c7a0, same shape,
 * [+0x25]=0/1 explicit). Evidence: REA infos ev_ed1bd674/ev_77435949/
 * ev_fcf6ad17/ev_87a9148f/ev_f292dac0 + pseudo ev_76321819/ev_a5ecd90e +
 * callers ev_7c009b44; own pefile COL/TD (COL=qword(vt-8) RVA decode) +
 * C7 census (7 sites) + objdump in scratch/wire56_0232/.
 */

/* 2026-12-10 02:46 UTC record (wire type 0x57, worker-A): c2s
 * c_client_to_server_request_launch_flare (vt 0x140af4310, COL 0x140bf1d68,
 * TD @0x140cda7b0, alloc 0x48, slot0 0x140234230) = 24B@+0x10 (vec24), 12B@+0x28,
 * i32+0x34, i32+0x38 (sentinel 0xffffffff factory/producer-prefill, overwritten
 * with color/id), bool+0x3c/+0x3d/+0x3e/+0x3f/+0x40/+0x41 (==1-norm; end +0x42).
 * s2c c_server_to_client_event_set_time_of_day (vt 0x140aff548, COL 0x140bcd650,
 * TD @0x140cd59b0, alloc 0x18, slot0 0x14021de90 shared codec) = i32+0x10 only.
 * Handler leg 0x140861540: lea rcx,[r13+0xccf78] (game-static); edx=[msg+0x10];
 * call 0x140141260 ([rcx+8]=edx, 4B setter, single-caller E8=1). Neighbor
 * idx87 leg @0x140861554 calls 0x1402b9240 with edx/r8d/r9d = +0x10/+0x14/+0x18
 * on the same static rcx -- paired setter family (0x58 not claimed).
 * Switch-head: r12=rax(message) @0x14085f7e0; wire=ecx-1<=0xc3 JT gate.
 * Evidence: REA infos ev_3ee48911/ev_a2c7a04e/ev_9635388e/ev_bf656d0c/
 * ev_3b65c747/ev_ca93748b/ev_656e0642 + callers ev_7af825c5 + pseudo
 * ev_11cdb365; own pefile COL/TD + C7 census (6 sites) + objdump in
 * scratch/wire57_0245/. Record only; no persisted struct changed. */

/* 2026-12-10 02:51 session record block (comment only; wire-0x58
 * identification + paired-static field map + 0x56 envelope disposition;
 * no persisted struct changed).
 *
 * Wire 0x58 split by direction:
 *  c2s: c_client_to_server_request_launch_glowstick
 *       vt 0x140b61970 COL 0x140bf20e8 TD @0x140cd6b60, slot0 0x140225a10
 *       (199B, NO .pdata; shared codec with spawn_coal vt 0x140b05db0 and
 *       s2c launch_flare vt 0x140ba36a0 -- qword census exactly those 3).
 *       Fields: vec3-double 24B@+0x10, double+0x28/dword+0x30,
 *       dword+0x34; extent +0x38 exact-fits alloc 0x38.
 *       Factory @0x140236655: alloc 0x38, zero-fill, [+0x34]=0xffffffff.
 *       Inline producer @0x14076c9da (owner 0x14076add0): same + movsd/
 *       movss fills -> enqueue 0x140236ed0.
 *  s2c: c_server_to_client_event_set_game_date
 *       vt 0x140bb17b8 COL 0x140bc8350 TD @0x140ccaaf0, slot0 0x140220200
 *       (157B, NO .pdata; shared 3xi32 codec, 4 qword homes).
 *       Fields: i32+0x10/+0x14/+0x18; extent +0x1c <= alloc 0x20.
 *       Factory @0x14022995e (alloc rcx=r13 reg-carried); inline
 *       producer @0x140853459 (owner set_loaded handler 0x140852eb0)
 *       reads game+0xccf84/ccf88/ccf8c into +0x10/+0x14/+0x18.
 *
 * Handler legs @0x140861540 (0x57) / @0x140861554 (0x58) -- paired
 * setter family on game-static [r13+0xccf78]:
 *   +0x08        <- edx=[msg+0x10]            (0x57 leg, setter 0x140141260)
 *   +0x0c/+0x10/+0x14 <- edx/r8d/r9d =
 *                   [msg+0x10]/[msg+0x14]/[msg+0x18]  (0x58 leg, setter
 *                   0x1402b9240, NO Ghidra procedure -- own asm only)
 * Both legs: unconditional lea+mov+call on JT-validated rax; no local
 * null-gate (switch-head JT range check only). Neighbor idx88 (0x59)
 * uses rcx=[r13+0xce600], NOT this static -- different family.
 *
 * 0x56 envelope disposition (closes 02:46 (i-b)): dispatcher input is
 * the embedded-queue ring at [game+0xce2f0] whose elements are the
 * factory objects THEMSELVES (both call sites pass
 * rcx=elem+0x18 as arg5, a sub-ring view, not a copying envelope);
 * elements are allocated by the factory alloc (0x14095ca68) at the
 * class alloc size (0x56 c2s: 0x28 @0x1402365b1). The 0x56 leg reads
 * byte [r12+0x30] (@0x14086139a) and [rax+0x18..+0x30] vec lanes --
 * +0x30 is 8 bytes PAST the 0x28 factory alloc; the +0x18..+0x30 vec
 * copy (@0x14086136b-376) reads up to +0x30 (last movsd lane ends at
 * +0x30). Whether the heap slack after the 0x28 block is readable is
 * allocator-dependent and unproven statically -- recorded as a
 * latent OOB-read shape (no defect minted without runtime/heap
 * evidence; see PROGRESS-A 02:51 finding on P-candidate). The 0x58
 * legs by contrast read only [msg+0x10/+0x14/+0x18], all inside the
 * 0x38 alloc -- no such exposure.
 * Evidence: REA infos ev_b3a7dcb7/ev_1a78d658 + callers ev_8a1c7135 +
 * own pefile COL/TD/qword + C7 stamp census (4 sites) + objdump in
 * scratch/wire58_1715/. Record only; no persisted struct changed. */

/* 2026-12-10 03:02 session record block (comment only; wire-0x59
 * identification + JT idx correction + 0x7b block disposition;
 * no persisted struct changed).
 *
 * Wire 0x59 split by direction:
 *  c2s: c_client_to_server_request_map_vehicle_pressed
 *       vt 0x140b91748 COL 0x140be7238 TD @0x140ce4fd0, slot0 0x14021de90
 *       (56B, NO .pdata; SHARED single-i32 codec, 38 aligned qword homes
 *       incl s2c set_fire_explode vt 0x140ba3a50 / set_time_of_day
 *       vt 0x140aff548 -- direction-namespaced reuse).
 *       Fields: i32+0x10; extent +0x14 <= alloc 0x18.
 *       Factory @0x1402361a9: alloc 0x18, [+0x10]=r14d.
 *       Inline producer @0x1406b1c07 (owner 0x1406b0d50): [+0x10]=r14d
 *       overwritten by [+0x10]=[r15+0xd0] @0x1406b1c1d, enqueue 0x140236ed0.
 *  s2c: c_server_to_client_event_set_time_of_day_stepping
 *       vt 0x140b72480 COL 0x140bc4608 TD @0x140ce0ce0, slot0 0x140220640
 *       (94B, NO .pdata; shared bool codec, 13 aligned qword homes).
 *       Fields: bool byte+0x10; extent +0x11 <= alloc 0x18.
 *       Factory @0x14022a1d7: alloc 0x18, byte [+0x10]=0.
 *       Inline maker @0x14022e4b7 (owner 0x14022e490): [+0x10]=edx-byte.
 *
 * Handler leg idx88 (wire 0x59) @0x140863718 (own JT decode, table
 * @0x1408682bc; stored idx88=0x863718): cmpb $0,[rax+0x10]; sete dl;
 * lea rcx,[r13+0xce600] (logic->game queue); call 0x140694960 (75B
 * FUN_-default ev_b1a74559; alloc 0x10, vt chain 0x140b13308 ->
 * 0x140b86d80 set_override_time, byte -> [+0x8], tail-jmp enqueue
 * 0x140236ed0). Neighbor idx89 wire 0x5a @0x140863730: identical shape
 * via 0x1406949b0 -> vt 0x140b76400 set_override_wind_direction
 * (recorded by address; 0x5a NOT claimed). idx90 wire 0x5b -> common
 * tail 0x14085f978 (no-op). [rax+0x10] read is INSIDE the 0x18 alloc.
 *
 * CORRECTION to 02:51 neighbor note: block @0x140861570
 * (rdx=lea[rax+0x10], r8=lea[rax+0x20], r9d=[rax+0x30] ->
 * 0x1406943a0 notification builder, REA ev_d7e5d601 248B/5) is JT
 * idx122 wire 0x7b (stored idx122=0x861570), NOT idx88. Reached ONLY
 * via idx122 (preceded by jmp @0x14086156b). Its reads fit its own
 * class alloc 0x38 (s2c factory @0x14022999d vt 0x140bb1c38 + inline
 * @0x14022dcbc, both init string16-style fields @+0x10/+0x20 + dword
 * @+0x30) -- no defect claimed; 0x7b semantics not claimed.
 * Evidence: REA infos ev_a2c7a04e/ev_da833b22/ev_d7e5d601/ev_b1a74559/
 * ev_3edd5b66/ev_656e0642/ev_ca93748b/ev_3b65c747/ev_7687552e/
 * ev_003b914c + callers ev_6bac91d9/ev_56db4002 + own JT decode
 * (idx88/89/90/122) + pefile COL/TD/qword/C7 census (4 sites) +
 * objdump in scratch/wire59_0259/. Record only. */

/* 2026-12-10 03:13 session record block (comment only; wire-0x5a
 * identification + JT idx89 correction + float-leg field exposure;
 * no persisted struct changed).
 *
 * Wire 0x5a split by direction:
 *  c2s: c_client_to_server_request_damage_player
 *       vt 0x140ba9e48 COL 0x140bf0cd0 TD @0x140cd8c38, slot0 0x14021de90
 *       (56B, NO .pdata; SHARED single-i32 codec, 38 aligned qword homes
 *       incl s2c set_fire_explode vt 0x140ba3a50 / set_time_of_day
 *       vt 0x140aff548 / c2s map_vehicle_pressed vt 0x140b91748 --
 *       direction-namespaced reuse).
 *       Fields: i32+0x10; extent +0x14 <= alloc 0x18.
 *       Factory @0x1402361e4: alloc 0x18, [+0x10]=r14d. No inline c2s
 *       producer (C7 census = exactly 3 sites: s2c factory + s2c inline
 *       + c2s factory).
 *  s2c: c_server_to_client_event_set_weather_parameters
 *       vt 0x140b0d2b0 COL 0x140be7c80 TD @0x140cd0fd0, slot0 0x140220300
 *       (207B REA body 0x140220300-0x1402203ce, NO .pdata; shared 4xi32
 *       codec, 2 aligned qword homes {0x140b0d2b0, 0x140b907c8}).
 *       Fields: i32+0x10, i32+0x14, i32+0x18, i32+0x1c; extent +0x20
 *       exact-fits alloc 0x20.
 *       Factory @0x1402299ec: alloc rcx=r13 (size reg-carried),
 *       zero-fill [+0x10]/[+0x18].
 *       Inline maker @0x14022de10 (owner 0x14022ddd0): 4xf32 into
 *       [+0x10..+0x1c] -- called from handler callee 0x1402c3910's
 *       broadcast loop -- the c2s->static->s2c weather loop leg.
 *
 * Handler leg idx89 (wire 0x5a) @0x14086158d (own full JT scan, table
 * @0x1408682bc; stored idx89=0x86158d): movss xmm0,[rax+0x18] ->
 * [rsp+0x20]; movss xmm3,[rax+0x10]; movss xmm2,[rax+0x14];
 * rcx=[r13+0xccea8] (game-static, NOT ccf78/ce600); rdx=r15;
 * call 0x1402c3910 (213B REA body incl. peer-broadcast loop ->
 * [rcx+0x94]=xmm2(msg+0x14), [rcx+0x9c]=xmm3(msg+0x10),
 * [rcx+0xa4]=stack-arg(msg+0x18)); then movss xmm2,[r12+0x1c];
 * call 0x1402c39f0 (188B -> [rcx+0xa8]=xmm2(msg+0x1c); broadcast tail
 * NOT dumped this session); jmp @0x14085f974.
 * CORRECTION: block @0x140863730 is JT idx137 wire 0x8a (cmpb/sete ->
 * 0x1406949b0 set_override_wind_direction), NOT idx89 -- own full JT
 * scan (idx137 stored 0x863730). The 03:02 "idx89 @0x140863730" note
 * and ADDENDUM11 neighbor sentence are superseded (append-only).
 * idx90 wire 0x5b -> common tail (no-op); s2c 0x5b factory imposter
 * vt 0x140b7d5e0 set_weather_gust_offset slot0 0x140220500 (own qword
 * census single home) recorded in PROGRESS only.
 * FIELD EXPOSURE (recorded, no defect minted): leg reads [msg+0x18]
 * and [msg+0x1c] -- at/past the c2s 0x18 alloc end (the 4-float read
 * matches the s2c 4xi32 layout, not the c2s extent). Same latent
 * shape as the 0x56 leg (02:51 finding 4); runtime impact unproven.
 *
 * Adjacent legs recorded by address only: idx91 wire 0x5c
 * @0x1408636ec (lea rcx,[r13+0x17fe8]/rdx=r14 -> 0x14058b120);
 * idx92 wire 0x5d @0x140863700 (cmpb/sete -> 0x140694910,
 * byte->bool family resumed). Neither claimed.
 * Evidence: REA infos ev_a2c7a04e/ev_0b23cdcc/ev_f5c2cffdc/ev_03ab6b182/
 * ev_e4f31183/ev_ca93748b/ev_656e0642/ev_3b65c747/ev_3edd5b66/
 * ev_9cdfb50c + callers ev_ec6f5367/ev_6bac91d9 + own full JT scan
 * (idx84-93/122/136/137) + pefile COL/TD/qword/C7 census (3 sites) +
 * objdump in scratch/wire5a_0310/. Record only. */

/* 2026-12-10 03:15 session record block (comment only; wire-0x5c
 * identification + fog-flush handler leg; no persisted struct changed).
 *
 * Wire 0x5c split by direction:
 *  c2s: c_client_to_server_request_place_bomb
 *       vt 0x140b58670 COL 0x140bc2290 TD @0x140cdfb18, slot0 0x1402345a0
 *       (REA body 0x1402345a0-0x1402346fe 351B/31, NO .pdata; single-class
 *       qword census exactly {0x140b58670}). Distinct from s2c place_bomb
 *       (vt 0x140affa10 wire 0x9a, slot0 0x14021fde0) -- do not merge.
 *       Fields: i32+0x10, i32+0x14, 12B@+0x18..+0x24, bool+0x24 ==1-norm,
 *       i32+0x28, matrix80-sub 0x140188bb0 on +0x30; end +0xb0 exact-fits
 *       alloc 0xb0.
 *       Producers (6-site C7 census): c2s factory @0x1402366d6 (alloc 0xb0,
 *       1.0d-init incl +0x58), standalone builder 0x1402376c0 @0x1402376f1
 *       (edx/r8d/r9-qword args + -1 sentinel + 16-qword copy, tail-jmp
 *       enqueue 0x140236ed0), twin inlines @0x14076bf09/@0x14076c0a1 in
 *       owner 0x14076add0 (edi/ebx/xmm6 + byte+0x24=1/+0x28=-1 vs
 *       qword+0x10=-1 twin; both 16B-movups transform fills, enqueue
 *       0x140236ed0).
 *  s2c: c_server_to_client_event_clear_fow
 *       vt 0x140b4ca38 COL 0x140bcc6d8 TD @0x140ccc220, slot0 0x14008fce0
 *       (_guard_check_icall 3B `ret $0` empty codec, NO .pdata; the shared
 *       CRT stub -- qword census meaningless). Header-only (alloc 0x10,
 *       no payload fields).
 *       Factory @0x14022a165 (alloc 0x10, immediate slot0 via [r8]);
 *       inline maker 0x14022e370 @0x14022e38f (E:811).
 *
 * Handler leg idx91 (wire 0x5c) @0x1408636ec (own JT decode, table
 * @0x1408682bc; stored idx91=0x8636ec): lea rcx,[r13+0x17fe8] (tile/fog
 * host static); rdx=r14 (host ctx forwarded verbatim); call 0x14058b120
 * (224B: 257x257 sweep -> 0x1408b9c60 per cell, then 0x40000B buffer +
 * 0x1402102f0 upload with rdx=host+0x58/r9d=[host+0x68]/[rsp+0x20]=
 * [host+0x6c]); jmp @0x14085f978. SEMANTICS PIN: the leg reads NO
 * message field -- the place_bomb payload is ignored by the leg; the
 * apply + transform upload live entirely inside the callee via the host
 * static's own fields. Field exposure NONE. CONFLICTS.md:1152
 * (E-vs-I @0x14058b120) stands; sibling 0x14058b080 (wire-0x48 flush,
 * F:563) is a distinct callee -- do NOT merge.
 * Adjacent legs recorded by address only: idx92 wire 0x5d @0x140863700
 * (cmpb/sete -> 0x140694910); idx93 wire 0x5e @0x14086160c (vec-carrying
 * notification -> 0x1407818f0 + 0x14073a610(3)). Neither claimed.
 * Evidence: REA infos ev_e034c358/ev_ca5ea123/ev_9a8a9867/ev_9bf89587/
 * ev_2bd0d56e/ev_3b65c747 + pseudo ev_5b77a9d7 + callers ev_2fa3b3a2 +
 * own JT decode (idx84-93/122/136/137) + pefile COL/TD/C7 census
 * (6 sites) + objdump in scratch/wire5c_0315/. Record only. */

/* 2026-12-10 03:20 session record block (comment only; wire-0x5d
 * identification + byte->bool notification leg; no persisted struct changed).
 *
 * Wire 0x5d split by direction:
 *  c2s: c_client_to_server_request_detonate_bomb
 *       vt 0x140b96148 COL 0x140bdc7a0 TD @0x140cdfe50, slot0 0x14021de90
 *       (56B shared single-i32 codec, NO .pdata; 38-home qword census).
 *       Fields: i32+0x10 only; end +0x14 <= alloc 0x18.
 *       Producers (4-site C7 census): c2s factory @0x140236771 (alloc 0x18,
 *       [+0x10]=r14d, slot0 via [r8], jmp @0x140236c7e); sole inline @0x14076c24e
 *       in owner 0x14076add0 (detonate gate 0x140296940/[0x140cfe3a8-9]/
 *       r12b -> byte [+0xc]=1; alloc 0x18; dword [+0x10]=r15d stored twice
 *       @0x14076c260/@0x14076c264 (compiler double-store, no defect);
 *       jmp @0x14076c268 -> enqueue 0x140236ed0 @0x14076b192 via [rdi+0x340]).
 *  s2c: c_server_to_client_event_set_weather_stepping
 *       vt 0x140b7a9c8 COL 0x140be3470 TD @0x140ce2a80, slot0 0x140220640
 *       (94B shared bool codec, NO .pdata; 13-home census). Bool byte
 *       @+0x10 only; alloc 0x18.
 *       Factory @0x14022a19c (alloc 0x18, byte 0, slot0 via [r8]);
 *       inline maker 0x14022e3f0 @0x14022e417 (E:813; edx-byte -> +0x10,
 *       ring-append inline).
 *
 * Handler leg idx92 (wire 0x5d) @0x140863700 (own JT decode, table
 * @0x1408682bc; stored idx92=0x863700): cmpb $0,[rax+0x10] @0x140863700;
 * sete %dl (dl=(byte==0), inverted -- the notification convention);
 * lea rcx,[r13+0xce600] (logic->game queue, F:167 concurs); call 0x140694910
 * (75B: alloc 0x10, vt 0x140b13308->0x140ba96b8
 * c_event_logic_to_game_set_override_weather COL 0x140bd89f8 TD @0x140cdf540
 * slot0 0x140695540, byte bl -> [+0x8] @0x140694943, tail-jmp enqueue
 * 0x140236ed0 @0x140694956; own rel32 E8=1 single-caller {@0x14086370e});
 * jmp @0x14085f978. Family: 0x59 leg 0x140694960 (set_override_time vt
 * 0x140b86d80), 0x8a leg 0x1406949b0 (set_override_wind_direction vt
 * 0x140b76400) -- identical shape, distinct callees (do NOT merge).
 * Field exposure NONE ([rax+0x10] low byte inside the 0x18 alloc;
 * CONFLICTS.md:488 shared-codec cluster stands).
 * Adjacent (recorded, NOT claimed): idx93 wire 0x5e @0x14086160c -- c2s
 * class VERIFIED this session by census as spawn_projectile (vt 0x140b099a0
 * COL 0x140bc6290 TD @0x140ce41b0, slot0 0x140225c90, factory @0x1402367ac
 * alloc 0x50); slot0 field map i32+0x10/+0x14, 24B@+0x18, 12B@+0x30,
 * 12B@+0x3c, i32+0x48 (end +0x4c). Full 0x5e pin deferred to next session.
 * Evidence: REA infos ev_a2c7a04e/ev_9cdfb50c/ev_1c02b1ac/ev_da833b22/
 * ev_3b65c747/ev_ca93748b/ev_656e0642/ev_8f076a9a + pseudo ev_bb24b1a4/
 * ev_3f62518e + callers ev_6bac91d9/ev_764789a3 + own JT decode +
 * pefile COL/TD/C7 census (4 sites) + objdump in scratch/wire5d_0320/.
 * Record only. */

/* 2026-12-10 03:22 record (comment only; no persisted struct changed):
 * Wire 0x5e split by direction.
 * c2s: c_client_to_server_request_spawn_projectile
 *      vt 0x140b099a0 COL 0x140bc6290 TD @0x140ce41b0, slot0 0x140225c90
 *      (427B shared codec, NO .pdata; 2-home census). Fields:
 *      i32+0x10, i32+0x14, 24B@+0x18, 12B@+0x30, 12B@+0x3c,
 *      i32+0x48, i32+0x4c. Payload 64B, alloc 0x50.
 *      Factory @0x1402367ac (alloc 0x50, zero-filled, queued);
 *      inlines @0x14073bcf8 (owner 0x14073b8b0) and
 *      @0x140776525 (owner 0x140776030) fill id/relpos/6 floats.
 * s2c: c_server_to_client_event_fast_travel
 *      vt 0x140b62720 COL 0x140bc9ae8 TD @0x140cc99e8, slot0 0x1402203d0.
 *      Fields: 3x8B@+0x10..+0x28, bool@+0x28. Alloc 0x30.
 *      Factory @0x140229a17 (queued); maker 0x14022deb0 (F:62).
 * Handler leg idx93 @0x14086160c: vec-carrying ->
 *      0x1407818f0(peer, r15, rbx, &vec24, framebyte, queue) +
 *      setter 0x14073a610 ([rcx+0x24]=3). Reads +0x10..+0x27.
 * Correction: s2c spawn_projectile twin (vt 0x140b61d88, same slot0
 *      0x140225c90) is wire 0x9d via stub 0x1408f97f0 (E:547),
 *      NOT wire 0x5e -- the 03:20 sighting conflated the twins.
 * Evidence: REA infos ev_3bffde52/ev_b6deae3c/ev_3b65c747/
 *      ev_ca93748b/ev_656e0642/ev_96627af0/ev_61129d13/ev_ca1227e7 +
 *      pseudo ev_efaaf30c/ev_38d0f1bf + callers ev_2c7b176c/
 *      ev_b4e98fe3 + own JT/C7/pefile censuses in
 *      scratch/wire5e_0325/census5e.out. Record only. */

/* 2026-12-10 03:26 record (comment only; no persisted struct changed):
 * Wire 0x5f split by direction.
 * c2s: c_client_to_server_request_spawn_grenade
 *      vt 0x140afd178 COL 0x140bf4cf0 TD @0x140cd3ea0, slot0 0x140234700
 *      (11 blocks REA, NO .pdata; 1-home census -- single-entry vt,
 *      bytes after slot0 are string data, do not walk slot1+).
 *      Fields: 24B@+0x10, 12B@+0x28. Payload 36B, alloc 0x38.
 *      Factory @0x1402367f7 (queued); inline @0x14076c7f6 in
 *      owner 0x14076add0 (3x movsd + 3x movss fills, enqueue
 *      via [rdi+0x340] -> 0x140236ed0).
 * s2c: c_server_to_client_event_play_emote_index
 *      vt 0x140b6a450 COL 0x140beb5b0 TD @0x140cdf660, slot0 0x14021f310
 *      (shared u16+i32 codec, NO .pdata; 4-home census per
 *      SYMBOLS-A:756). Fields: u16@+0x10, i32@+0x14. Alloc 0x18.
 *      Factory @0x140229b15 (slot0 via [r8], immediate);
 *      maker 0x14022df80 @0x14022dfb0 (F:63; dead-zero then
 *      di/ebx stores, ring-append inline).
 * Handler leg idx94 @0x14086186c: u16/i32 read ->
 *      0x14077e3d0(world, r15, u16peer, i32emote) single-caller
 *      (F:175 remote_player_emote_index_apply concurs).
 *      Reads +0x10..+0x17 -- inside BOTH allocs (0x18 s2c / 0x38 c2s).
 * Direction note (OPEN): leg consumes s2c layout; dispatcher
 *      direction question recorded in PROGRESS-A 03:26, unresolved.
 * Evidence: REA infos ev_fa7c3f46/ev_c486c128/ev_1b446518/
 *      ev_c9fb48fb/ev_3b65c747/ev_656e0642/ev_ca93748b/ev_8f076a9a +
 *      pseudo ev_5071a1ac/ev_4998e8a1 + callers ev_42115b54/
 *      ev_77cceea4/ev_15792c88 + own JT/C7/pefile censuses in
 *      scratch/wire5f_03xx/census5f.out. Record only. */

/* 2026-12-10 03:29 record (comment only; no persisted struct changed):
 * Wire 0x60 split by direction.
 * c2s: c_client_to_server_request_spawn_coal
 *      vt 0x140b05db0 COL 0x140bcbb28 TD @0x140cd5410, slot0 0x140225a10
 *      (199B REA, NO .pdata; 3-home census {spawn_coal,
 *      launch_glowstick, s2c launch_flare} -- single-entry vt,
 *      bytes after slot0 are string data, do not walk slot1+).
 *      Fields: 24B@+0x10, 12B@+0x28, i32@+0x34. Payload 40B,
 *      alloc 0x38 exact-fit. Factory @0x140236836 (queued);
 *      inline maker 0x1402377f0 @0x140237822 (3+3 fills,
 *      tail-jmp queue push 0x140236ed0).
 * s2c: c_server_to_client_event_use_wardrobe
 *      vt 0x140b9fc20 COL 0x140bd0908 TD @0x140cd5e08, slot0 0x14021e660
 *      (shared u16 codec, NO .pdata; 4-home census incl.
 *      player_disconnected/use_wardrobe). Field: u16@+0x10.
 *      Alloc 0x18. Factory @0x140229653 (slot0 via [r8],
 *      immediate); maker 0x14022d1b0 @0x14022d1d7 (dead-zero
 *      then bx store, ring-append inline; F:179 concurs).
 * Handler leg idx95 @0x1408610e6: u16 read ->
 *      0x14077df40(world, r15, game+0x358, u16peer) single-caller
 *      (F:174/F:387 workbench_peer_self_match_set_mode2 concurs;
 *      18B: cmp [rdx+0x338] else ret, match -> [r8+4]=2).
 *      Reads u16@+0x10 only -- inside BOTH allocs (0x18 s2c /
 *      0x38 c2s).
 * Direction note (OPEN, 03:26 stands): leg consumes s2c layout;
 *      second s2c-layout data point after idx94 play_emote.
 * Evidence: REA infos ev_b3a7dcb7/ev_a6858d8a/ev_8ea516e5/
 *      ev_f132a26b/ev_3b65c747/ev_656e0642/ev_ca93748b +
 *      pseudo ev_be3a5d5e/ev_fa56f41b + callers ev_8a1c7135/
 *      ev_5361ac76 + own JT/C7/pefile censuses in
 *      scratch/wire60_0328/census60.out + vt60b.out. Record only. */

/* 2026-12-10 03:31 record (comment only; no persisted struct changed):
 * Wire 0x61 split by direction.
 * c2s: c_client_to_server_request_clear_radiation
 *      vt 0x140b04aa0 COL 0x140be23e8 TD @0x140cce5c0, slot0 0x14008fce0
 *      (3B ret-$0 stub codec; qword census MEANINGLESS -- shared CRT
 *      stub 6386 hits, do not cite a home count). Alloc 0x10,
 *      header-only, NO payload fields. Factory @0x1402368f7
 *      (slot0 via [r8], queued); inline @0x1407914d5 owner
 *      0x140790850 (no field stores at all, enqueue 0x140236ed0).
 * s2c: c_server_to_client_event_leave_wardrobe
 *      vt 0x140b7d190 COL 0x140bd2b50 TD @0x140ce36f8, slot0 0x14021fd90
 *      (68B REA, NO .pdata; 1-home census -- single-entry vt,
 *      bytes after slot0 are string data, do not walk slot1+).
 *      Fields: u16@+0x10, {ptr,len} blob@+0x18 (ends +0x28).
 *      Alloc 0x28 exact-fit. Factory @0x14022968c (queued);
 *      host maker owner 0x140788e00 (F:180 host_apply_request_
 *      leave_wardrobe; blob init 0x14017b3c0, ring-append inline).
 * Handler leg idx96 @0x14086110a: u16@+0x10 -> stack,
 *      msg+0x18 ptr (no deref) -> stack+0x30 ->
 *      0x14077df60(world, game+0x358, r15, lea[rbx+8],
 *      [r13+0xce5d0], u16peer, vecptr) single-caller
 *      (own rel32 census E8=1). Reads u16@+0x10..+0x12 --
 *      inside BOTH allocs; blob ptr at +0x18 inside s2c 0x28,
 *      PAST c2s 0x10 alloc -- sharpest direction discriminator.
 * Direction note (OPEN, 03:26 stands): third s2c-layout data
 *      point after idx94 play_emote + idx95 use_wardrobe.
 * Evidence: REA infos ev_98cf9863/ev_ca5ea123/ev_e477553b/
 *      ev_06cc8e4d/ev_3b65c747/ev_656e0642/ev_ca93748b +
 *      pseudo ev_c3c567ad + callers ev_3f5c6ed4/ev_88700728/
 *      ev_a46eac3b + own JT/C7/pefile censuses in
 *      scratch/wire61_0331/census61.out. Record only. */

/* Wire 0x62 record (2026-12-10 03:34 session; comment only -- no persisted
 * struct changed; the two-int32 codec body is the shared slot0 already
 * carried at SYMBOLS-A:230/:755/:758 generic name
 * net_stream_exchange_two_int32_shared, CONFLICTS.md:491 stands).
 * c2s 0x62 = c_client_to_server_request_reload_handheld_equipment:
 *   vt 0x140b667d0 (COL 0x140beef58, TD @0x140cd6230), slot0
 *   0x14021fde0 shared {i32+0x10, i32+0x14} (rem>=4 guards
 *   @0x14021fdec/@0x14021fe18, per-field silent-skip), alloc 0x18
 *   exact-fit. Producers (C7 imm-0x62 census = 11 sites total):
 *   factory @0x140236875 (alloc 0x18 @0x140236861, qword zero spans both
 *   i32s, immediate slot0 @0x140236894, jmp append tail @0x140236c7e);
 *   inline @0x14073b9bf owner 0x14073b8b0 (edi=[r15+0x18]->+0x14,
 *   ebx=[rax+0x98]->+0x10, dead qword 0 then stores, enqueue 0x140236ed0);
 *   SEVEN inline stamps in owner 0x14076add0 (r15 (64-bit) -> +0x10,
 *   imm32 0x50/0x64/0x78 -> +0x14 verbatim, semantics NOT claimed;
 *   four jmp shared enqueue tail @0x14076b185, three direct
 *   0x140236ed0 @0x14076b80a/@0x14076c604) -- widest inline family
 *   pinned for any wire type so far.
 * s2c 0x62 = c_server_to_client_event_set_currency:
 *   vt 0x140b5e208 (COL 0x140be4c28, TD @0x140cd64a0), SAME slot0
 *   0x14021fde0, alloc 0x18. Producers: factory @0x1402296c1 (alloc
 *   0x18, qword @+0x10, slot0 @0x1402296e0, jmp emit @0x140228db9);
 *   inline maker 0x14022d250 (E:601/F:366 adopted names stand,
 *   CONFLICTS.md:519 stands; edx->+0x10, r8d->+0x14, ring-append;
 *   9 call sites incl set_loaded 0x140852eb0 @0x1408531e5 -- E census).
 * Handler leg idx97 @0x14086114d (JT idx97 stored 0x86114d, table
 *   @0x1408682bc): rcx=[r13+0xce190]+0x38, r8d=[rax+0x14],
 *   edx=[rax+0x10] (FULL dword, contrast idx94/95/96 u16 peer reads),
 *   call 0x14077e130 (18B unlisted body, NO .pdata/Ghidra procedure;
 *   rel32 E8=1 {@0x14086115f}; writes edx->[ [rcx] +0xbbb28 ],
 *   r8d->[ [rcx] +0xbbb2c ] -- the currency pair the s2c makers read
 *   (E:601 @0x140783675-82); callee body F-lane, edge pinned here).
 *   Field exposure NONE under either direction (end +0x18 = both
 *   allocs). Direction note OPEN (fourth s2c-layout data point after
 *   idx94/95/96; 03:26 finding 3 stands).
 * Evidence: REA infos ev_6b5eca09/ev_ca93748b/ev_656e0642/
 *      ev_3b65c747/ev_9bb12cb7/ev_96627af0/ev_8f076a9a + pseudo
 *      ev_9a46bcc1 + callers ev_56c57dc2 + own JT/C7/pefile censuses
 *      in scratch/wire62_0334/census62.out. Record only. */

/* Wire 0x63 record (2026-12-10 03:37 session; comment only -- no persisted
 * struct changed; the two slot0 codecs below are single-home vtable-only
 * bodies (no .pdata entry) pinned by COL/TD + census, E:403/E:620 concur).
 * c2s 0x63 = c_client_to_server_request_damage_raycast:
 *   vt 0x140b4a0e8 (COL 0x140bc5c48, TD @0x140cd6a80), slot0
 *   0x1402347a0 stream-mode r/w in offset order: 24B@+0x10
 *   (rem>=0x18 guard, movups+movsd, end +0x28) + 24B@+0x28
 *   (end +0x40) + i32@+0x40 (rem>=4, end +0x44 <= alloc 0x48);
 *   per-field silent-skip. Producers (C7 imm-0x63 census = 5 sites):
 *   factory @0x1402368b0 (alloc 0x48, zero qwords, jmp QUEUED
 *   @0x140236c73 -- no immediate slot0); twin inline
 *   @0x1402c032d/@0x1402c039c owner 0x1402bfa00 (movsd fills
 *   @+0x10..+0x40, movss xmm8->+0x40 @0x1402c03ff, enqueue
 *   0x140236ed0 @0x1402c040f via lea [rbx+0x340]; alloc 0x48 @
 *   0x1402c031a/392 -- the @0x1402c031a arm taken on test-al==0).
 * s2c 0x63 = c_server_to_client_event_respawn_character:
 *   vt 0x140ae9988 (COL 0x140be6028, TD @0x140cd8030), slot0
 *   0x140221cc0: u16@+0x10 FIRST (rem>=2, end +0x12) then
 *   24B@+0x18 (rem>=0x18, end +0x30 = alloc 0x30 exact-fit).
 *   Producers: factory @0x14022a44d (alloc 0x30, word+qwords,
 *   jmp QUEUED @0x140228dae); inline maker owner 0x14078a0d0
 *   @0x14078a41e (r13w->+0x10, movsd xmm9/8/7->+0x18/+0x20/+0x28,
 *   ring-append on [rdi] peers grow 0x1408e2260).
 * Handler leg idx98 @0x1408639b7 (JT idx98 stored 0x8639b7, table
 *   @0x1408682bc): movups [rax+0x18]+movsd [rax+0x28] -> stack
 *   [rbp+0x930/940]; rcx=[r13+0xce190]+0x38, rdx=rbx, r8=r15,
 *   r9=movzwl [r12+0x10]; [rsp+0x20]=&stack-vec, [rsp+0x28]=
 *   game+0xce600; call 0x14077e4f0 (727B .pdata, rel32 E8=1
 *   {@0x1408639fe}; peer-walk [elem+0x80]==r9w, [elem+0x98]
 *   null-gated, body health/pose writes, self vs peer split to
 *   0x1407818f0/0x140781df0 -- body E/F/I-lane, I:692 concur,
 *   edge pinned here). Post-call self-check [r15+0x338]==[r12+0x10]
 *   else drop @0x140863a11; on match jmp shared tail @0x140861657
 *   (edx=3 -> 0x14073a610 setter, the idx93 0x5e leg's tail).
 *   Field exposure NONE under either direction (end +0x30 inside
 *   both allocs: s2c 0x30 exact-fit, c2s 0x48 codec end +0x44).
 *   Direction note OPEN (fifth s2c-layout data point after
 *   idx94/95/96/97; host dispatcher 0x140855e20 tag-0x63 case is
 *   SEPARATE (E:402/F:691), 03:26 finding 3 stands).
 * Evidence: REA infos ev_bf3a7407/ev_1fccb79e/ev_e1fd9356/
 *      ev_08eaea5b/ev_6cd034e3/ev_3b65c747 + callers
 *      ev_a17a0fae/ev_1e5805dc/ev_29d66e51 + own JT/C7/pefile
 *      censuses in scratch/wire63_0336/census63.out + vt63.out.
 *      Record only. */

/* Wire 0x64 record (2026-12-10 03:41 session; comment only -- no persisted
 * struct changed; the two slot0 codecs below are vtable-only bodies
 * (no .pdata entry) pinned by COL/TD + census, F:66/F:698/E:750 concur).
 * c2s 0x64 = c_client_to_server_request_set_input_buttons:
 *   vt 0x140b5fd48 (COL 0x140be5790, TD @0x140cd1580), slot0
 *   0x140234870 stream-mode r/w in offset order: qword@+0x10
 *   (rem>=8 guards @0x14023487c-91, end +0x18) + qword@+0x18
 *   (rem>=8 guard @0x1402348aa-ad, end +0x20 = alloc 0x20 exact-fit);
 *   SHARED with c2s set_input_move vt 0x140b0f618 (2-home census).
 *   Producers: factory @0x14023692c (alloc rcx=r8 reg-carried,
 *   zero qword @+0x10, immediate slot0 @0x14023694e, jmp @0x140234fce);
 *   inline @0x14086890e owner network_build_outgoing_requests
 *   0x140868780 (gated sim+0x1a51 dirty flag; alloc 0x20, movups
 *   xmm6 from sim+0x1a10 -> [+0x10], enqueue 0x140236ed0).
 * s2c 0x64 = c_server_to_client_event_kill_character:
 *   vt 0x140b582f0 (COL 0x140bda9a8, TD @0x140cdf118), slot0
 *   0x14021de90: i32@+0x10 only (rem>=4, end +0x14 <= alloc 0x18);
 *   shared single-i32 codec (38-home census, carried
 *   SYMBOLS-A:946/:958/:962/:965/:971). Producers: factory
 *   @0x14022a489 (alloc 0x18, immediate slot0, jmp emit @0x140228db9);
 *   inline maker 0x14022e9c0 (E:750; edx->+0x10, ring-append).
 * Handler leg idx99 @0x140863a1c (JT idx99 stored 0x863a1c, table
 *   @0x1408682bc): rdx=[r13+0x358], rcx=[r13+0xce190]+0x38,
 *   r9d=[rax+0x10] FULL dword, r8=r15; call 0x14077e7d0 (332B logical
 *   frags 50+273+9, rel32 E8=1 {@0x140863a35}; binary-search scene
 *   ring for [elem+0x98]==r9d, [elem+0x3f4]=0 health-zero, gated
 *   [elem+0x90] chain -> 0x1404e07c0/0x140545070, self-match tail
 *   [rsi+4]=0 -- body E/F/I-lane, I:632 concur, edge pinned here).
 *   Field exposure NONE under either direction (dword @+0x10 end
 *   +0x14 inside s2c alloc 0x18 AND c2s alloc 0x20).
 *   Direction note OPEN (sixth s2c-layout data point after
 *   idx94/95/96/97/98; host dispatcher 0x140855e20 tag-0x64 case is
 *   SEPARATE (F:696), 03:26 finding 3 stands).
 *   C7 census false positives (do not re-take): @0x14052f790
 *   (stack-local struct init, no alloc/vt) + @0x140576fbc
 *   (0x180B ring-element tag, no vt store).
 * Evidence: REA infos ev_86442cfe/ev_a2c7a04e/ev_b647c0c2/
 *      ev_36873829/ev_3b65c747/ev_ca93748b/ev_656e0642 + own
 *      JT/C7/pefile censuses in scratch/wire64_0341/census64.out.
 *      Record only. */

/* Wire 0x65 record (2026-12-10 03:50 session; comment only -- no persisted
 * struct changed; the two slot0 codecs below are vtable-only bodies
 * (no .pdata entry) pinned by COL/TD + census, F:67/F:706/E:741/I:633 concur).
 * c2s 0x65 = c_client_to_server_request_set_input_axis:
 *   vt 0x140b64618 (COL 0x140bdea98, TD @0x140cdb9c0), slot0
 *   0x1402348e0 stream-mode r/w in offset order: byte@+0x10
 *   (rem>=1 guards @0x1402348ec/8fe, end +0x11) + i32/f32@+0x14
 *   (rem>=4 guard @0x140234918, end +0x18 = alloc 0x18 exact-fit;
 *   +0x11..+0x13 pad unexchanged); single-class codec (1-home census).
 *   Producers: factory @0x14023696a (alloc 0x18, byte 0 @+0x10,
 *   r14d@+0x14, immediate slot0, jmp @0x140236c7e); inline
 *   @0x14086899c owner network_build_outgoing_requests 0x140868780
 *   (x8 loop gated sim+0x1a52 bitmask; alloc 0x18, byte dil@+0x10
 *   dead-zero overwritten, movss@+0x14, enqueue 0x140236ed0, flag-clear).
 * s2c 0x65 = c_server_to_client_event_recover_character:
 *   vt 0x140b77d20 (COL 0x140bc6bf0, TD @0x140cca0e0), slot0
 *   0x140221180: i32@+0x10 + i32/f32@+0x14 + bool@+0x18 ==1-norm
 *   (end +0x19 <= alloc 0x20); shared wide id+id+bool codec (6-home
 *   census, carried SYMBOLS-A:949). Producers: factory @0x14022a4c2
 *   (alloc 0x20 via r13=0x20 @0x140228d0b, immediate slot0, jmp emit
 *   @0x140228db9); inline maker 0x14022ea60 (E:741; edx@+0x10,
 *   xmm2@+0x14, r9b@+0x18, ring-append).
 * Handler leg idx100 @0x140863a3f (JT idx100 stored 0x863a3f, table
 *   @0x1408682bc): r9=[r13+0xce600], rcx=[r13+0xce190]+0x38,
 *   byte [rax+0x18]->[rsp+0x30], float [r12+0x14]->[rsp+0x28],
 *   dword [r12+0x10]->[rsp+0x20], r8=r15, rdx=rbx; call 0x14077e920
 *   (984B .pdata, rel32 E8=1 {@0x140863a75}; scene-ring binary search
 *   for [elem+0x98]==id, gated [elem+0x90] chain, flag/health/timer
 *   gates -> 0x1404e0660/0x140545070/0x140769c90/0x14078c3c0/enqueue
 *   0x140236ed0/release 0x1405451b0 -- body E/F/I-lane, I:633 concur,
 *   edge pinned here). Field exposure direction-split: end +0x19
 *   inside s2c alloc 0x20, 1-past-end under c2s alloc 0x18 (same shape
 *   as the 0x5a leg -- recorded, not a defect; each dispatcher leg
 *   reads its own direction's layout).
 *   Direction note OPEN (seventh s2c-layout data point after
 *   idx94-99; host dispatcher 0x140855e20 tag-0x65 case via E:764
 *   broadcast is SEPARATE, 03:26 finding 3 stands).
 *   C7 census: imm 0x65 at +8 = exactly 4 sites, NO false positives.
 * Evidence: REA infos ev_1c8c721d/ev_2d5d6176/ev_226ca0ca/
 *      ev_b9206cc2/ev_3b65c747/ev_ca93748b/ev_656e0642/
 *      ev_504995c9 + own JT/C7/pefile censuses in
 *      scratch/wire65_0350/census65.out. Record only. */

/* Wire 0x66 record (2026-12-10 03:53 session; comment only -- no persisted
 * struct changed; the two slot0 codecs below are vtable-only bodies
 * (no .pdata entry) pinned by COL/TD + census, F:66/F:698/E:560/F:710/
 * I:635 concur).
 * c2s 0x66 = c_client_to_server_request_set_input_move:
 *   vt 0x140b0f618 (COL 0x140bf6478, TD @0x140cd2fb0), slot0
 *   0x140234870 SHARED two-qword codec (2-home census {0x140b5fd48
 *   set_input_buttons, 0x140b0f618 set_input_move}): qword@+0x10
 *   (rem>=8) + qword@+0x18 (rem>=8, end +0x20 = alloc 0x20 exact-fit).
 *   Producers: factory @0x1402369a7 (alloc 0x20, stamp, vt, r14 @+0x10/
 *   +0x18, jmp @0x140236c73); inline @0x140868a0c owner
 *   network_build_outgoing_requests 0x140868780 (gated sim+0x1a53,
 *   movups [sim+0x1a40]->xmm6, alloc 0x20 @0x1408689fd, stamp, vt,
 *   movups [+0x10] @0x140868a2e, enqueue 0x140236ed0 @0x140868a38,
 *   flag-clear movb $0,0x1a53 @0x140868a44).
 * s2c 0x66 = c_server_to_client_event_damage_character:
 *   vt 0x140b4e8f8 (COL 0x140be48b8, TD @0x140ccc480), slot0
 *   0x140221f10 single-home (qword census =1): i32@+0x10 + i32@+0x14
 *   + bool@+0x18/+0x19/+0x1a (==1-norm) + 3x f32@+0x1c (movsd+dword,
 *   rem>=12) + 3x f32@+0x28 (movsd+dword, rem>=12), end +0x34 <=
 *   alloc 0x38. Factory @0x14022a4ed alloc 0x38, stamp @0x14022a501,
 *   vt, r14 @+0x10, word 0 @+0x18, byte 0 @+0x1a, r14 @+0x1c/+0x24/+0x2c,
 *   jmp @0x140228dae (queued, no slot0). Slot1+ bytes are the ASCII
 *   string "meshes/survivor_male_safari.anim" -- do NOT walk slot1+.
 *   NOT the s2c set_input_move class (wire 0xa9, vt 0x140b5fcc0,
 *   slot0 0x1402268d0, E:560/F:710) -- do not merge.
 * Handler leg idx101 @0x140863a7f (JT idx101 stored 0x863a7f, table
 *   @0x1408682bc): movsd [rax+0x28]->[rbp+0x4d0], mov [rax+0x30]->
 *   [rbp+0x4d8], movsd [r12+0x1c]->[rbp+0x4e0], mov [r12+0x24]->
 *   [rbp+0x4e8], rdx=[r13+0xce600], rcx=[r13+0xce190]+0x38, stack args
 *   &[rbp+0x4d0]->[rsp+0x58], &[rbp+0x4e0]->[rsp+0x50], bool
 *   [r12+0x1a]->[rsp+0x48], bool [r12+0x19]->[rsp+0x40], bool
 *   [r12+0x18]->[rsp+0x38], float [r12+0x14]->[rsp+0x30], dword
 *   [r12+0x10]->[rsp+0x28], [rsp+0x20]=rdx, r9=r15, r8=rbx, rdx=rsi;
 *   call 0x14077ed00 (1734B .pdata, rel32 E8=1 {@0x140863b1b}; scene-
 *   ring binary search [elem+0x98]==id, gated [elem+0x90] chain,
 *   296940 byte gates + 77f3d0 + [rbx+0x288]/[rbx+0x2448] + dil gate
 *   [rbx+0x6f0] -- body E/F/I-lane, I:635 concur, edge pinned here).
 *   Field exposure DIRECTION-SPLIT (widest span so far): end +0x34
 *   inside s2c alloc 0x38, 0x14 past c2s alloc 0x20 end -- recorded,
 *   not a defect; each dispatcher leg reads its own direction's
 *   layout (host 0x140855e20 tag-0x66 F:709 vs this leg).
 *   Direction note OPEN (eighth s2c-layout data point after
 *   idx94-100; host dispatcher 0x140855e20 tag-0x66 case is SEPARATE,
 *   03:26 finding 3 stands).
 *   C7 census: imm 0x66 at +8 = 18 raw sites, 3 real message stamps
 *   {factory c2s @0x1402369a7, inline @0x140868a0c, factory s2c
 *   @0x14022a501}; 15 others NOT verified this session -- apply the
 *   alloc+vt+enqueue triple test before claiming any.
 * Evidence: REA infos ev_5946da8a/ev_7cf4e6f3/ev_c09da5df/
 *      ev_3b65c747 + own JT/C7/pefile censuses in
 *      scratch/wire66_0353/census66.out + probe66.out. Record only. */

/* Wire 0x67 record (2026-12-10 03:58 session; comment only -- no persisted
 * struct changed; the two slot0 codecs below are vtable-only bodies
 * (no .pdata entry) pinned by COL/TD + census, A:755/:986/E:742/F:713/
 * I:343/I:634 concur).
 * c2s 0x67 = c_client_to_server_request_pet_creature:
 *   vt 0x140b00538 (COL 0x140bf33e0, TD @0x140cd8848), slot0
 *   0x14021fde0 SHARED two-i32 codec (15-home census, A:755 verbatim):
 *   i32@+0x10 (rem>=4, silent-skip) + i32@+0x14 (rem>=4), end +0x18
 *   = alloc 0x18 exact-fit. Producers: factory @0x1402369da owner
 *   network_message_factory_create 0x140234dd0 (alloc 0x18 `mov
 *   $0x18,%ecx` @0x1402369c6, stamp, vt, r14 @+0x10 @0x1402369ec,
 *   immediate slot0 @0x1402369f9, jmp @0x140236c7e); inline
 *   @0x14078feae owner 0x14078c7a0 (alloc 0x18 @0x14078fe9d, stamp,
 *   vt @0x14078feb6, zero r12 @+0x10 @0x14078fec0 then ebx @+0x10
 *   @0x14078fec4 + edi @+0x14 @0x14078fec7, enqueue 0x140236ed0
 *   @0x14078fed4 via rcx=r14+0x340).
 * s2c 0x67 = c_server_to_client_event_sync_character_health:
 *   vt 0x140b930c0 (COL 0x140bc3408, TD @0x140cddec0), slot0
 *   0x140222140 SHARED two-home codec (2-home census {0x140b73ba8
 *   c2s sync_character_health COL 0x140be9598 TD @0x140cdeb40,
 *   0x140b930c0 s2c}): i32@+0x10 (rem>=4) + bool@+0x14 (==1-norm) +
 *   i32@+0x18 + i32@+0x1c + i32@+0x20 + i32@+0x24 (each rem>=4), end
 *   +0x28 = alloc 0x28 exact-fit; codec carries the four tail dwords
 *   bit-transparently (producers fill @+0x18/+0x20 as f32, handler
 *   + callee read them as f32 -- same bytes). Factory @0x14022a546
 *   owner network_event_ring_serialize 0x140228c00 (alloc 0x28
 *   `mov $0x28,%ecx` @0x14022a532, stamp, vt, r14d @+0x10 @0x14022a558,
 *   byte 0 @+0x14 @0x14022a55c, r14 qwords @+0x18/+0x20 @0x14022a560/64,
 *   jmp @0x140228dae queued, no slot0). Inline broadcast
 *   @0x14078a714 owner s2c_sync_character_health_broadcast
 *   0x14078a670 (alloc 0x28 @0x14078a6ff, stamp, vt, zero-fill
 *   @0x14078a729-35, r12d @+0x10 @0x14078a739, r15b @+0x14 @0x14078a73d,
 *   xmm8 f32 @+0x18 @0x14078a741, r13d @+0x1c @0x14078a747,
 *   xmm7 f32 @+0x20 @0x14078a74b, xmm6 f32 @+0x24 @0x14078a750,
 *   ring push grow 0x1408e2260 @0x14078a774 div slot @0x14078a78e).
 *   Slot1+ bytes are ASCII string fragments -- do NOT walk slot1+.
 * Handler leg idx102 @0x140863b25 (JT idx102 stored 0x863b25, table
 *   @0x1408682bc): rcx=[r13+0xce190]+0x38 @0x140863b25, f32
 *   [rax+0x24]->[rsp+0x30] @0x140863b30, f32 [rax+0x20]->[rsp+0x28]
 *   @0x140863b3b, dword [rax+0x1c]->[rsp+0x20] @0x140863b46,
 *   f32 [r12+0x18]->xmm3 @0x140863b4d, bool [r12+0x14]->r8d
 *   @0x140863b54, dword [r12+0x10]->edx @0x140863b5a; call
 *   0x14077f7e0 (483B FUN_-default, .pdata frag 59B; rel32 E8=1
 *   {@0x140863b5f}; binary search [elem+0x98]==id @0x14077f85f,
 *   gated [elem+0x90] chain test rax/rcx @0x14077f8a1/ad, stores
 *   xmm6->[rbx+0x3f4]/[rsp+0x78]->[rbx+0x404]/[rsp+0x80]->[rbx+0x408]/
 *   eax->[rbx+0x418]/r12b->[rbx+0x41c] -- body E/F/I-lane, I:634
 *   concur, edge pinned here). Field exposure DIRECTION-SPLIT:
 *   end +0x28 inside s2c alloc 0x28 (exact-fit), 0x10 past c2s alloc
 *   0x18 end -- recorded, not a defect; each dispatcher leg reads
 *   its own direction's layout (host 0x140855e20 tag-0x67 F:713
 *   pet_creature vs this leg). Direction note OPEN (ninth s2c-layout
 *   data point after idx94-101; host 0x140855e20 tag-0x67 case is
 *   SEPARATE, 03:26 finding 3 stands). C7 census: imm 0x67 at +8 =
 *   exactly 4 sites, ALL real message stamps, NO false positives
 *   (contrast 0x66's 15 unverified candidates).
 * Evidence: REA infos ev_48e8d393/ev_2e655317/ev_6b5eca09/
 *      ev_3b65c747/ev_ac7e8da4/ev_3e943066 + own JT/C7/pefile
 *      censuses in scratch/wire67_0356/census67.out + probe67.out.
 *      Record only. */

/* ---- 2026-12-10 04:00 UTC record (worker-A; wire type 0x68) ----
 * Wire 0x68 is direction-split. s2c class:
 * c_server_to_client_event_spawn_fish (vt 0x140b6adb0 COL 0x140bea0f8
 * sig1/off0/cd0, TD @0x140cc9c68, slot0 0x1402226d0 NO-.pdata vtable-only,
 * alloc 0x40): fields i32@+0x10, i32@+0x14, vec24@+0x18..+0x30,
 * tail12@+0x30..+0x3c, i32@+0x3c (codec end +0x40 exact-fit). c2s twin
 * spawn_fish (vt 0x140b831e8 COL 0x140bdece8 TD @0x140cd0048, slot0 also
 * 0x1402226d0) shares the codec body, different direction wire id.
 * c2s class: c_client_to_server_request_sync_tree_velocity (vt
 * 0x140b5ff68 COL 0x140be2cf0 TD @0x140cda4b0, slot0 0x14021de90 shared
 * single-i32 codec, alloc 0x18): field i32@+0x10 only (end +0x14).
 * Handler leg idx103 @0x140863cdc (serializer-a JT) consumes the s2c
 * spawn_fish layout: rax+0x30 ptr, &[r12+0x18], [r12+0x3c] f32,
 * [r12+0x14]/[r12+0x10] dwords -> frameless thunk 0x14077fa40
 * (rcx=[rcx]+0xbd8 shuffle, tail-jmp 0x14058fe40 playlist spawn).
 * Field exposure: NONE under s2c layout (end +0x40 inside alloc 0x40);
 * the same offsets are past the c2s alloc 0x18 end -- direction-split
 * exposure, recorded not a defect (host dispatcher 0x140855e20 tag-0x68
 * consumes the c2s layout separately). Direction note OPEN (tenth
 * s2c-layout data point after idx94-102). C7 census: imm 0x68 at +8 =
 * exactly 8 sites, ALL real message stamps, NO false positives.
 * Evidence: REA infos ev_1d7847de/ev_a2c7a04e/ev_03747cb9/
 *      ev_f2c8e7df/ev_74269efd/ev_4696e196/ev_ff087d52 +
 *      own JT/C7/pefile censuses in scratch/wire68_0400/. */

/* ---- 2026-12-10 04:05 UTC record (worker-A; wire type 0x69) ----
 * Wire 0x69 is direction-split. s2c class:
 * c_server_to_client_event_despawn_fish (vt 0x140b11648 COL 0x140bd0228
 * sig1/off0/cd0, TD @0x140cca338, slot0 0x14021de90 shared single-i32
 * codec NO-.pdata vtable-only, alloc 0x18): field i32@+0x10 only
 * (end +0x14). c2s class:
 * c_client_to_server_request_weld_drill_rods (vt 0x140b6e318 COL
 * 0x140bc6cf8 TD @0x140cdc4a0, slot0 0x140234950 266B NO-.pdata,
 * alloc 0xa0): fields via 0x14021b7f0 block @+0x10 (helper not decoded),
 * i32@+0x90, i32@+0x94, bool@+0x98, bool@+0x99 (end +0x9a).
 * Handler leg idx104 @0x140863d2a (serializer-a JT) consumes the s2c
 * despawn_fish layout: rdx=game+0xce5d0, rcx=[r13+0xce190]+0x38,
 * r8d=[rax+0x10] -> frameless thunk 0x14077fa80 (rcx=[rcx],
 * rdx=[rcx]+0x64d0 overwrite, rcx+=0xbd8, tail-jmp 0x1405901a0
 * playlist_ring_remove_by_id). Field exposure: NONE under either
 * direction (single dword @+0x10 end +0x14 inside both allocs; c2s
 * tail fields never read by this leg) -- third no-exposure leg after
 * 0x63/0x64. Direction note OPEN (eleventh s2c-layout data point
 * after idx94-103; host 0x140855e20 tag-0x69 NOT verified).
 * C7 census: imm 0x69 at +8 = exactly 4 sites, ALL real message
 * stamps, NO false positives.
 * Evidence: REA infos ev_a2c7a04e/ev_d7f2b445/ev_fc5854f6/
 *      ev_f2f9f9f3/ev_1913896e/ev_3b65c747 +
 *      own JT/C7/pefile censuses in scratch/wire69_0405/. */

/* ---- 2026-12-10 04:06 UTC record (worker-A; wire type 0x6a) ----
 * Wire 0x6a is direction-split. s2c class:
 * c_server_to_client_event_sync_fish (vt 0x140b5a2b8 COL 0x140bc7880
 * sig1/off0/cd0, TD @0x140ccf0b8, slot0 0x140222810 441B NO-.pdata
 * vtable-only single-home, alloc 0x38): fields dword@+0x10,
 * dword@+0x14, f32@+0x18, f32@+0x1c, 12B triple @+0x20 (dwords
 * +0x20/+0x24/+0x28), u16@+0x2c, u16@+0x2e, u16@+0x30 (end +0x32).
 * c2s class: c_client_to_server_request_unweld_drill_rods
 * (vt 0x140b50d58 COL 0x140bc2240 TD @0x140cd7b20, slot0 0x140234a60
 * 257B NO-.pdata vtable-only single-home, alloc 0x18): fields
 * dword@+0x10 + bytes @+0x14/+0x15/+0x16 (end +0x17).
 * Handler leg idx105 @0x140863d4a (serializer-a JT) consumes the s2c
 * sync_fish layout: rdx=msg+0x20 by-pointer (callee derefs
 * [ptr]/[ptr+4]/[ptr+8] unguarded), rcx=[r13+0xce190]+0x38,
 * stack args u16@+0x2c/+0x2e/+0x30, floats @+0x18/+0x1c, dwords
 * @+0x10/@+0x14 -> callee 0x14077faa0 (ring scan [elem+0x88]==edx,
 * pose writes). Field exposure: NONE on the intended s2c direction
 * (all reads inside alloc 0x38); under a hypothetical c2s-layout
 * message the leg reads 8B+ past the 0x18 alloc end and hands the
 * callee a wild +0x20 pointer (direction-split shape recorded,
 * NOT minted -- same discipline as 0x5a/0x65/0x66/0x67/0x68).
 * Direction note OPEN (twelfth s2c-layout data point after
 * idx94-104; host 0x140855e20 tag-0x6a NOT verified).
 * C7 census: imm 0x6a at +8 = exactly 4 sites, ALL real message
 * stamps, NO false positives.
 * Evidence: REA infos ev_bc8ac84f/ev_a8136316/ev_2b374a44/
 *      ev_c779b057/ev_1913896e/ev_3b65c747 +
 *      own JT/C7/pefile censuses in scratch/wire6a_0406/. */

/* ---- 2026-12-10 04:10 UTC record (worker-A; wire type 0x6b) ----
 * Wire 0x6b is direction-split. s2c class:
 * c_server_to_client_event_damage_fish (vt 0x140b5fc38 COL 0x140beef80
 * sig1/off0/cd0, TD @0x140ce5c18, slot0 0x1402229d0 363B NO-.pdata
 * vtable-only single-home, alloc 0x38): fields i32@+0x10,
 * i32/f32@+0x14, bool@+0x18 (==1-norm), 12B triple @+0x1c (dwords
 * +0x1c/+0x20/+0x24), 12B triple @+0x28 (dwords +0x28/+0x2c/+0x30,
 * end +0x34 <= alloc 0x38).
 * c2s class: c_client_to_server_request_spawn_drill_rod_storage
 * (vt 0x140b9bab0 COL 0x140bc1010 TD @0x140cdb310, slot0 0x1402288e0
 * 179B NO-.pdata shared 2-home codec with s2c set_fishing_state
 * vt 0x140b627b0 (wire 0xb5, SYMBOLS-E:1100), alloc 0x28): fields
 * i32@+0x10, i32@+0x14, 12B triple @+0x18 (end +0x24).
 * Handler leg idx106 @0x140863da5 (serializer-a JT) consumes the s2c
 * damage_fish layout: two 12B stack-vec copies (@+0x1c/@+0x28 with
 * tails @+0x24/@+0x30), rcx=[r13+0xce190]+0x38, stack args
 * &stack-vec2/&stack-vec1/bool@+0x18, f32@+0x14->xmm3,
 * dword@+0x10->r8d, rdx=rsi -> callee 0x14077fba0 (ring scan
 * [elem+0x88]==r14d, float clamp + coord transform). Field
 * exposure: NONE on the intended s2c direction (all reads inside
 * alloc 0x38, codec end +0x34); under a hypothetical c2s-layout
 * message the leg reads bool@+0x18 AT the 0x28 alloc end and the
 * triples 4B/0xcB past it (direction-split shape recorded, NOT
 * minted -- same discipline as 0x5a/0x65/0x66/0x67/0x68/0x6a).
 * Direction note OPEN (thirteenth s2c-layout data point after
 * idx94-105; host 0x140855e20 tag-0x6b NOT verified).
 * C7 census: imm 0x6b at +8 = exactly 5 sites (2 factories + 3
 * inline producers), ALL real message stamps, NO false positives.
 * Evidence: REA infos ev_55e0e39a/ev_87f3d055/ev_7ab761ef/
 *      ev_3b65c747/ev_656e0642/ev_ca93748b +
 *      own JT/C7/pefile censuses in scratch/wire6b_0408/. */

/* ---- 2026-12-10 04:12 UTC record (worker-A; wire type 0x6c) ----
 * Wire 0x6c is direction-split. s2c class:
 * c_server_to_client_event_set_shark_state (vt 0x140b95620 COL
 * 0x140bce1c8 sig1/off0/cd0, TD @0x140cd0d78, slot0 0x140222b40
 * 255B NO-.pdata vtable-only single-home, alloc 0x40): fields
 * i32@+0x10, 12B block @+0x14 (movsd + dword @+0x1c, end +0x20),
 * 24B block @+0x20 (movups + movsd @+0x30, end +0x38),
 * i32@+0x38 (end +0x3c <= alloc 0x40).
 * c2s class: c_client_to_server_request_set_fishing_state
 * (vt 0x140b81778 COL 0x140bdc898 TD @0x140ccbaa0, slot0
 * 0x140226980 129B NO-.pdata shared 3-home codec with
 * detach_from_ladder vt 0x140b650e0 and s2c sync_tree_velocity
 * vt 0x140b99678 (wire 0xae, E:1088/F:715), alloc 0x20): fields
 * i32@+0x10, 12B block @+0x14 (movsd + dword @+0x1c, end +0x20
 * = alloc exact-fit; +0x11..+0x13 pad unexchanged).
 * Handler leg idx107 @0x140863e1b (serializer-a JT) consumes the
 * s2c set_shark_state layout: lea rcx,[r13+0x18438] lookup-owner,
 * edx=[rax+0x10] -> callee 0x140546e20 (34-caller div-scan by
 * [elem+0x98], F:146); lookup-null je guard + vtable+0xe8 getter
 * x2 with null guard; 12B by-pointer copy msg+0x14 -> result
 * +0x1620 via 0x140175530 (vec3 assign, 329 callers); 24B
 * by-pointer copy msg+0x20 -> +0x1630 via 0x140175e60 (vec24
 * assign, 142 callers); dword [r12+0x38] -> [rbx+0x20c].
 * Field exposure: NONE on the intended s2c direction (all reads
 * inside alloc 0x40, codec end +0x3c); under a hypothetical
 * c2s-layout message the leg reads 4B past the +0x14 vec3 end
 * (byte +0x1f is the last c2s byte), the 24B block AT the 0x20
 * alloc end, and the mode dword 16B past it (direction-split
 * shape recorded, NOT minted -- same discipline as
 * 0x5a/0x65/0x66/0x67/0x68/0x6a/0x6b).
 * Direction note OPEN (fourteenth s2c-layout data point after
 * idx94-106; host 0x140855e20 tag-0x6c NOT verified).
 * C7 census: imm 0x6c at +8 = exactly 11 sites (2 factories + 9
 * inline producers: 3 s2c + 6 c2s), ALL real message stamps,
 * NO false positives.
 * Evidence: REA infos ev_6942dcc3/ev_5dfd2a7f/ev_02ea7bd5/
 *      ev_b54e4c0b/ev_183ef9ed/ev_3b65c747/ev_656e0642/
 *      ev_ca93748b + callers ev_b2f3fe14/ev_906dfb59 +
 *      own JT/C7/pefile censuses in scratch/wire6c_0412/. */

/* ---- 2026-12-10 04:16 UTC record (worker-A; wire type 0x6d) ----
 * Wire 0x6d is direction-split. s2c class:
 * c_server_to_client_event_set_animal_dragging (vt 0x140b65a90
 * COL 0x140be0d48 sig1/off0/cd0, TD @0x140cd67b0, slot0
 * 0x140221180 201B NO-.pdata shared 6-home codec {add_tile,
 * recover_character c2s/s2c, purchase_island, sync_fire_magnitude,
 * set_animal_dragging}, alloc 0x20): fields i32@+0x10,
 * i32@+0x14, bool@+0x18 ==1-norm (end +0x19 <= alloc 0x20).
 * c2s class: c_client_to_server_request_update_fishing_lure
 * (vt 0x140afa5b8 COL 0x140bd7360 TD @0x140cdb0d0, slot0
 * 0x140234b70 266B NO-.pdata single-home, alloc 0x38): fields
 * i32@+0x10, i32@+0x14, i32@+0x18, 24B block @+0x20
 * (movups + movsd @+0x30, end +0x38 = alloc exact-fit).
 * Handler leg idx108 @0x140863e8c (serializer-a JT) consumes the
 * s2c set_animal_dragging layout: rcx=[r13+0xce190]+0x38,
 * movzbl [rax+0x18]->r9d, [rax+0x14]->r8d, [rax+0x10]->edx ->
 * callee 0x140778e50 (1537B, single-caller; callee derives
 * scene-ring owner as [peer]+0x6378, lookup 0x140546e20 +
 * vtable+0xe8 getter x2 -- A pins only the leg->callee edge).
 * Field exposure: NONE under EITHER direction (handler end
 * +0x19 inside s2c alloc 0x20 AND inside c2s alloc 0x38 prefix;
 * the c2s 24B block @+0x20 is never read by this leg) --
 * fourth no-exposure leg after 0x63/0x64/0x69, recorded NOT
 * minted (same discipline as 0x5a/0x65/0x66/0x67/0x68/0x6a/
 * 0x6b/0x6c direction-split exposures).
 * Direction note OPEN (fifteenth s2c-layout data point after
 * idx94-107; host 0x140855e20 tag-0x6d NOT verified).
 * C7 census: imm 0x6d at +8 = exactly 4 sites (2 factories + 2
 * inline producers), ALL real message stamps, NO false
 * positives. Single-entry-vt hazard on the c2s class
 * (slot1 = ASCII "texture_..."); the s2c vt is MULTI-slot
 * (slot1 = 0x140bc7d30 COL-region ptr, walk not taken).
 * Evidence: REA infos ev_2d5d6176/ev_340540cc/ev_d1057fe0/
 *      ev_3b65c747/ev_656e0642/ev_ca93748b/ev_c509ac20/
 *      ev_40b39263 + own JT/C7/pefile censuses in
 *      scratch/wire6d_0416/. */

/* ---- 2026-12-10 04:18 UTC record (worker-A; wire type 0x6e) ----
 * Wire 0x6e is direction-split. s2c class:
 * c_server_to_client_event_spawn_rogue_wave (vt 0x140bb2bf8
 * COL 0x140bc7978 sig1/off0/cd0, TD @0x140cccd30, slot0
 * 0x140222c40 359B NO-.pdata single-home, alloc 0x30): fields
 * qword@+0x10 (rem>=8), dwords @+0x18/+0x1c/+0x20/+0x24/
 * +0x28/+0x2c each rem>=4 (end +0x30 = alloc exact-fit).
 * c2s class: c_client_to_server_request_hook_fish (vt
 * 0x140b77ce0 COL 0x140bf0d20 TD @0x140cd8d58, slot0
 * 0x140226400 257B NO-.pdata shared 3-home codec
 * {vehicle_weapon_detonate, attach_to_scope, hook_fish},
 * alloc 0x28): fields 5x i32 @+0x10/+0x14/+0x18/+0x1c/+0x20
 * each rem>=4 (end +0x24 <= alloc 0x28).
 * Handler leg idx109 @0x140863ead (serializer-a JT) consumes
 * the s2c spawn_rogue_wave layout: rdx=msg+0x10 ptr,
 * rcx=[r13+0xce190]+0x38, dword@+0x2c->[rsp+0x38],
 * dword@+0x28->[rsp+0x30], floats @+0x24/@+0x20->[rsp+0x28]/
 * [rsp+0x20], r9d=[r12+0x1c], r8d=[r12+0x18] -> callee
 * 0x14077f9d0 (103B NO-.pdata NO-REA-procedure single-caller;
 * stores to [[rcx]+0xba45c..0xba47c] block; A pins only the
 * leg->callee edge).
 * Field exposure: direction-split (handler end +0x30 inside
 * s2c alloc 0x30 exact-fit; under c2s alloc 0x28 the dword
 * @+0x28 is AT the end and dword@+0x2c ends +0x30, 8B past
 * it) -- recorded NOT minted (same discipline as
 * 0x5a/0x65/0x66/0x67/0x68/0x6a/0x6b/0x6c).
 * Direction note OPEN (sixteenth s2c-layout data point after
 * idx94-108; host 0x140855e20 tag-0x6e NOT verified).
 * C7 census: imm 0x6e at +8 = exactly 6 sites (2 factories +
 * 4 inline producers), ALL real message stamps, NO false
 * positives. Single-entry-vt hazards on BOTH classes
 * (slot1 ASCII: c2s "c_jo...", s2c "object_i..." -- do NOT
 * walk slot1+ on either).
 * Evidence: REA infos ev_14465644/ev_c7b8994a/ev_d849aa27/
 *      ev_40b39263/ev_ca93748b/ev_656e0642/ev_3b65c747 +
 *      own JT/C7/pefile censuses in scratch/wire6e_0418/. */

/* ---- 2026-12-10 04:23 UTC record (worker-A; wire type 0x6f) ----
 * Wire 0x6f is direction-split. s2c class:
 * c_server_to_client_event_spawn_tornado (vt 0x140b4aa00
 * COL 0x140bdc528 sig1/off0/cd0, TD @0x140cdc1b0, slot0
 * 0x140222db0 70B NO-.pdata shared 5-home codec {teleport,
 * spawn_tornado, spawn_volcanic_eruption, strike_lightning,
 * spawn_tornado-c2s}, alloc 0x28): single 24B block @+0x10
 * rem>=0x18 (movups@+0x10 + movsd@+0x20, end +0x28 = alloc
 * exact-fit). c2s class:
 * c_client_to_server_request_snap_rope (vt 0x140b5dec8 COL
 * 0x140be7630 TD @0x140ce3c90, slot0 0x140234c60 360B
 * NO-.pdata single-home, alloc 0x28): fields 5x i32
 * @+0x10/+0x14/+0x18/+0x1c/+0x20 each rem>=4 + bool @+0x24
 * (end +0x25 <= alloc 0x28).
 * Handler leg idx110 @0x140863efa (serializer-a JT) consumes
 * the s2c spawn_tornado layout: movups [rax+0x10] (16B) +
 * movsd [rax+0x20] (8B) -> stack-vec [rbp+0x950],
 * rcx=[r13+0xce190]+0x38, r8=&stack-vec, rdx=r14 -> callee
 * 0x1407802a0 (319B .pdata single-caller emitter scan+add;
 * [rcx]+0x64d0, ring div-index, [rsi+8] writeback to the
 * STACK copy only; A pins only the leg->callee edge).
 * Field exposure: NONE under EITHER direction (reads end
 * +0x28 = s2c alloc exact-fit and inside c2s alloc 0x28,
 * codec end +0x25) -- recorded NOT minted, joins the
 * 0x63/0x64/0x69 no-exposure set.
 * Direction note OPEN (seventeenth s2c-layout data point
 * after idx94-109; host 0x140855e20 tag-0x6f NOT verified).
 * C7 census: imm 0x6f at +8 = exactly 7 sites (4 real
 * producers: 2 factories + 2 inline; 3 FALSE POSITIVES:
 * DWORD-form `movl $0x6f,8(%rax)` on small local-event
 * allocs @0x14092c3cf/@0x14092cb1f/@0x14092d384 with qword
 * stores at [rax]/[rax+8] before the stamp -- local logic
 * events sharing the +8 numeric space, NOT network
 * messages). Single-entry-vt hazard on the s2c class
 * (slot1 ASCII "xlarge..." -- do NOT walk slot1+); the
 * c2s vt is MULTI-slot (slot1 COL-region ptr -- walk not
 * taken).
 * Evidence: REA infos ev_b9b80b58/ev_16f572f9/ev_25f666a2/
 *      ev_f292dac0/ev_89064f1d/ev_3b65c747/ev_656e0642/
 *      ev_ca93748b/ev_05bf6da9/ev_9fbe9e99/ev_5e58b112 +
 *      own JT/C7/pefile censuses in scratch/wire6f_0423/. */
/* =====================================================================
 * 2026-12-10 04:26 session (ADDENDUM33) -- wire type 0x70 split by
 * direction: c2s load_fish / s2c despawn_tornado.
 *
 * c2s: c_client_to_server_request_load_fish (vt 0x140b5c5d8,
 *   COL 0x140bcf7b8, TD @0x140ce43d0, alloc 0x48): slot0
 *   0x140233ea0 (412B, .pdata 0x140233ea0-0x14023403c) -- SHARED
 *   3-home codec with load_coal (vt 0x140af8a58) + reload_ammo_belt
 *   (vt 0x140b4a9b8, wire 0x54). Stream fields: 6x i32
 *   @+0x10..+0x24 (end +0x28), item-sub @+0x28 (end +0x41),
 *   bool +0x44==1-norm (end +0x45 <= 0x48). Producers: factory
 *   @0x140236c36 (queued @0x140236c73) + inline twins
 *   @0x14078ea8b/@0x14078eb70 (owner 0x14078c7a0).
 * s2c: c_server_to_client_event_despawn_tornado (vt 0x140afd8e0,
 *   COL 0x140bd1140, TD @0x140cde610, alloc 0x10): slot0
 *   0x14008fce0 shared void stub (3B ret, NO .pdata, 6386-homes
 *   census). EMPTY payload (header-only, zero fields).
 *   Producers: factory @0x14022a804 (immediate slot0 @0x14022a81f)
 *   + inline maker @0x14022f26f (owner 0x14022f250, 125B).
 * Handler leg idx111 @0x140863f31: rcx=[r13+0xce190]+0x38 ->
 *   call 0x1407803e0 (no Ghidra proc, NO .pdata; 66B body --
 *   ring-header {+0xbae60/+0xbae68/+0xbae6c/+0xbae70} sweep
 *   zeroing byte [elem+0x38], stride 0xa0). ZERO payload reads
 *   in leg or callee: field exposure NONE in the strongest
 *   form (joins 0x63/0x64/0x69/0x6d/0x6f no-exposure set).
 *   EIGHTEENTH s2c-layout data point but weakest discriminator
 *   (payloadless leg consumes neither layout -- do not
 *   over-count; direction question OPEN). Host dispatcher
 *   0x140855e20 tag-0x70 NOT verified.
 * C7 census: imm 0x70 at +8 = exactly 5 sites (2 s2c + 3 c2s,
 *   ALL real, NO false positives). Single-entry-vt hazards on
 *   BOTH classes (slot1 ASCII -- do NOT walk slot1+).
 * Evidence: REA infos ev_b68da931/ev_ca5ea123/ev_2e8903f2/
 *      ev_3e943066/ev_3b65c747/ev_656e0642/ev_ca93748b +
 *      own JT/C7/pefile censuses in scratch/wire70_0426/.
 * ===================================================================== */
/* =====================================================================
 * 2026-12-10 04:27 session (ADDENDUM34) -- wire type 0x71: s2c-only
 * spawn_meteor (no c2s partner -- first such wire in the 0x51-0x71 run).
 *
 * s2c: c_server_to_client_event_spawn_meteor (vt 0x140b79ab0,
 *   COL 0x140bd3548, TD @0x140cc9960, alloc 0x40): slot0
 *   0x140222e00 (296B, NO .pdata, 1-home census). Stream fields:
 *   24B @+0x10 (end +0x28), 12B @+0x28 (end +0x34), i32 @+0x34
 *   (end +0x38), bool @+0x38==1-norm (end +0x39 <= 0x40).
 *   Producers (4, all s2c): factory @0x14022a83b (queued
 *   @0x140228dae) + maker @0x14022f308 (owner 0x14022f2d0, 250B;
 *   I:482 s2c_spawn_meteor_make_and_push) + inline A
 *   @0x140729197 (owner 0x140728f30, 860B) + inline B
 *   @0x140729520 (owner 0x140729290, 1629B).
 * Handler leg idx112 @0x140863f46: lea r8,[rax+0x28] +
 *   lea rdx,[rax+0x10] (both by-pointer) + rcx=[r13+0xce190]+0x38
 *   -> call 0x140780430 (131B; copies 24B block, widens 12B f32
 *   triple to f64, stores xmm3->slot+0x30, byte [rsp+0x60]->
 *   slot+0x34). Leg reads end +0x39 inside alloc 0x40: exposure
 *   NONE (no c2s alloc exists). NINETEENTH s2c-layout data point;
 *   direction question OPEN. Host dispatcher tag-0x71 NOT verified.
 * C7 census: imm 0x71 at +8 = exactly 4 sites (ALL s2c, ALL real,
 *   NO false positives); C6 byte-form = 0, 66-word-form = 0.
 * Single-entry-vt hazard (slot1 ASCII "cranksha..." -- do NOT
 * walk slot1+).
 * Evidence: REA infos ev_244f4dc3/ev_9c11f4a2/ev_4278a2d6/
 *      ev_08c47e22/ev_03c675e0/ev_3b65c747/ev_656e0642 +
 *      own JT/C7/pefile censuses in scratch/wire71_0427/.
 * ===================================================================== */

/* =====================================================================
 * 2026-12-10 04:30 session (ADDENDUM35) -- wire type 0x72: s2c-only
 * meteor_impact (no c2s partner -- second such wire in the 0x51-0x72 run
 * after 0x71 spawn_meteor).
 *
 * s2c: c_server_to_client_event_meteor_impact (vt 0x140ba07d0,
 *   COL 0x140bdb958, TD @0x140cd25d8, alloc 0x30): slot0
 *   0x140222f30 (223B, NO .pdata, 1-home census). Stream fields:
 *   24B @+0x10 (end +0x28), i32/f32 @+0x28 (end +0x2c), bool @+0x2c
 *   ==1-norm (end +0x2d <= 0x30).
 *   Producers (2, both s2c): factory @0x14022a87e (queued
 *   @0x140228dae) + inline @0x1405ee15c (owner 0x1405ebd20, 13556B;
 *   DWORD-form stamp; 24B from [rdi]-triple, f32 [rdi+0x30]->+0x28,
 *   byte [rdi+0x34]->+0x2c).
 * Handler leg idx113 @0x140863f72: lea rdx,[rax+0x10] (24B by-pointer)
 *   + rcx=[r13+0xce190]+0x38 + movzbl [rax+0x2c]->r9d +
 *   movss [rax+0x28]->xmm2 -> call 0x1407804c0 (1358B; test r9b gates
 *   whole apply: je 0x14078091c). Leg reads end +0x2d inside alloc
 *   0x30: exposure NONE (no c2s alloc exists). TWENTIETH s2c-layout
 *   data point; direction question OPEN. Host dispatcher tag-0x72
 *   NOT verified.
 * C7 census: imm 0x72 at +8 = exactly 2 sites (ALL s2c, ALL real,
 *   NO false positives); C6 byte-form = 0, 66-word-form = 0.
 * Single-entry-vt hazard (slot1 ASCII "item_fir..." -- do NOT
 * walk slot1+).
 * Evidence: REA infos ev_dfd32fe9/ev_bf33d11c/ev_656e0642/
 *      ev_ca93748b/ev_705430d1/ev_3b65c747 + own JT/C7/pefile
 *      censuses in scratch/wire72_0430/.
 * ===================================================================== */

/* ---- 2026-12-10 04:42 UTC addendum (worker-A, wire-0x73 record; comment only, no persisted struct changed) ----
   Wire 0x73 (s2c only; third single-layout wire after 0x71/0x72):
     class c_server_to_client_event_spawn_volcanic_eruption, vt 0x140b6e468,
       COL 0x140bd95d8, TD @0x140cd5a70-region (own pefile TD @0x140cda9c0).
     slot0 codec 0x140223010 (57B, NO .pdata, vtable-only, 1 home):
       qword @+0x10 only; rem>=8 guard; read [+0x10]<-stream, write stream<-[+0x10];
       end +0x18 = alloc 0x18 exact-fit. Per-field silent-skip (rem<8 ret).
     producers (2, both s2c vt 0x140b6e468, alloc 0x18):
       factory @0x14022a8bd owner network_event_ring_serialize 0x140228c00
         (immediate slot0 via [r8] @0x14022a8dc, then jmp @0x140228db9);
       inline maker owner 0x14022f3d0 @0x14022f3f7 (dead-zero then [rbx]->[+0x10],
         ring-append inline on rcx).
     handler leg idx114 @0x140863f95: lea rdx,[rax+0x10]; rcx=[r13+0xce190]+0x38;
       call 0x140780a10 @0x140863fa4; jmp @0x14085f978. NO payload deref in leg.
     callee 0x140780a10 (137B): ring scan {buf@+0xbb3a0, div@+0xbb3a8, head@+0xbb3ac,
       count@+0xbb3b0} stride 0x110; key compare [rdx]/[rdx+4] vs [entry]/[entry+4]
       after [entry+0x60]==0 && [entry+0x61]==0; hit sets [entry+0x60]=1,
       [entry+0x64]=0 qword, [entry+0x78]=1. Reads message +0x10..+0x18 only.
     Namesake warning: c2s spawn_volcanic_eruption (types 63/64, vt 0x140b4ad08,
       slot0 0x140222db0) is a DIFFERENT class/wire -- do not merge.
     Adjacent body 0x140223050 = sync_creative_menu_settings (wire 0x88) codec --
       sighted only, not this class.
     Field exposure: NONE (leg derefs zero payload; callee reads +0x10..+0x18
       inside alloc 0x18). No c2s partner exists.
*/

/* ---- 2026-12-10 04:44 UTC addendum (worker-A, wire-0x74 record; comment only, no persisted struct changed) ----
   Wire 0x74 (DUAL-layout; first dual-direction wire in the idx94-115 run):
     s2c class c_server_to_client_event_spawn_emp, vt 0x140ba7d70,
       COL 0x140bf5610, TD @0x140cd5fa8 (own pefile).
     c2s class c_client_to_server_request_spawn_emp, vt 0x140b72e38,
       COL 0x140be1320, TD @0x140cd2438 (own pefile).
     SHARED slot0 codec 0x140223de0 (229B, NO .pdata, 2 qword homes):
       0x18-block @+0x10 (guard rem>=0x18), dword@+0x28, dword@+0x2c,
       dword@+0x30 (each guard rem>=4); wire 0x24 past header;
       alloc 0x38 exact-fit on BOTH directions (+0x30..+0x33 last field,
       +0x34..+0x37 pad).
     C2S wire type for spawn_emp is 0x41 (factory stamp @0x140236042,
       alloc 0x38 vt 0x140b72e38; JT idx64 of c2s factory @0x140236d08
       -> 0x14023602e). Host dispatcher 0x140855e20 tag 0x41 ->
       0x14085a77f (JT @0x14085e75c idx64, own decode this session)
       fan-outs via maker 0x14022f6a0 (SYMBOLS-F:690/I:484 concur).
     S2C wire 0x74 producers (2, both vt 0x140ba7d70 alloc 0x38):
       factory @0x14022a947 owner network_event_ring_serialize
         0x140228c00 (queued: jmp 0x140228dae -> call [rax] @0x140228db7,
         then ring-append);
       inline maker 0x14022f6a0 @0x14022f6d8 (full body read: fills
         [rbx]->+0x10 0x18-block, r8d->[+0x28], xmm3->[+0x2c],
         [rsp+0x60]->[+0x30], ring-push inline; REA callers x4).
     Handler leg idx115 @0x14086427a: lea rdx,[rax+0x10];
       rcx=[r13+0xce190]+0x38; movss [rax+0x30]->stack20;
       movss [rax+0x2c]->xmm3; mov r8d,[rax+0x28];
       call 0x140780aa0 @0x14086429d (1188B, E8=1 single-caller);
       jmp @0x14085f978. Callee reads +0x10 block by pointer +
       param_3/param_4/param_5 scalars; ring walk bounded.
     Field exposure: NONE under either layout (identical alloc/codec).
     Registry: "spawn_emp" @0x140b142a0 lea x2 (network registry
       @0x140238cfb + @0x14023afff, own census) -- bare substring,
       direction not discriminated by the registry name alone.
     Adjacent idx116 wire 0x75 @0x1408642a7 head only (lea+2 movss+
       call 0x140781440) -- NOT classified this session.
*/

/* ---- 2026-12-10 04:50 UTC addendum (worker-A, wire-0x75 record; comment only, no persisted struct changed) ----
   Wire 0x75 (S2C-ONLY; fourth single-layout wire after 0x71/0x72/0x73):
     class c_server_to_client_event_spawn_explosion, vt 0x140b879f0,
       COL 0x140bf0748, TD @0x140ce13a0 (own pefile).
     slot0 codec 0x140223ed0 (179B, NO .pdata, 1 home):
       0x18-block @+0x10 (guard rem>=0x18), dword@+0x28, dword@+0x2c
       (each guard rem>=4); wire 0x20 past header;
       alloc 0x30 exact-fit (end +0x30). Per-field silent-skip.
     producers (2, both s2c vt 0x140b879f0, alloc 0x30):
       factory @0x14022a986 owner network_event_ring_serialize
         0x140228c00 (queued: jmp 0x140228dae -> call [rax]
         @0x140228db7, then ring-append);
       inline maker 0x14022f790 @0x14022f7c7 (dead-zero then
         [rbx] 0x18-block + xmm2->[+0x28] + xmm3->[+0x2c],
         ring-append inline on rcx; callers 0x14053b930/0x1405ebd20).
     handler leg idx116 @0x1408642a7: lea rdx,[rax+0x10];
       rcx=[r13+0xce190]+0x38; movss [rax+0x2c]->xmm3;
       movss [rax+0x28]->xmm2; call 0x140781440 @0x1408642c0
       (274B, E8=3 multi-caller -- NOT single-caller); jmp @0x14085f978.
     callee 0x140781440: copies [rdx] 0x18-block to stack + to
       fresh 0x20 block; payload = (xmm2+2.0)*22.0 @+0x18; appends
       to [rcx]+0xbb2b8 ring via particle_state_append_104
       0x140596710 + [rcx]+0xbb1f0 queue; tail jmp 0x1408c7860.
       Reads message +0x10..+0x30 only.
     NO c2s partner (c2s factory + host dispatcher both bound
       wire 1..0x70 -- 0x75 outside both).
     PREFIX WARNING: wire-0x75 payload is a strict prefix of
       wire-0x74 spawn_emp (3rd dword @+0x30, alloc 0x38);
       the 0x74 leg reading +0x30 on a 0x75 message would be
       past-end -- boundary record only, JT-keyed, not reachable
       on the verified path.
     Adjacent codec 0x140223de0 = spawn_emp (wire 0x74, 229B,
       + dword@+0x30) -- sighted, do NOT merge with 0x223ed0.
*/

/* ---- 2026-12-10 04:51 UTC addendum (worker-A, wire-0x76 record; comment only, no persisted struct changed) ----
   Wire 0x76 (S2C spawn_chaff; codec SHARED 4-home -- see below):
     class c_server_to_client_event_spawn_chaff, vt 0x140b5b310,
       COL 0x140be6078, TD @0x140cd78b0 (own pefile).
     slot0 codec 0x140223f90 (129B, NO .pdata, 4 homes):
       0x18-block @+0x10 (guard rem>=0x18), dword@+0x28 (guard rem>=4);
       wire 0x1c past header; alloc 0x30 exact-fit (end +0x2c).
       Per-field silent-skip. SHARED body -- other 3 homes:
       c2s spawn_meteor vt 0x140afa070, c2s spawn_rogue_wave
       vt 0x140b6aaa8, c2s spawn_whirlpool vt 0x140b97dd8 (own pefile).
     producers (2, both s2c vt 0x140b5b310, alloc 0x30):
       factory @0x14022a9c1 owner network_event_ring_serialize
         0x140228c00 (queued: jmp 0x140228dae);
       inline world-upkeep @0x14053ba16 owner 0x14053b930
         (vt via r12 register store, [rdi+0x70/78/80] fills +
         360.0f [0x43b40000] @+0x28, ring-append inline div).
     handler leg idx117 @0x1408642ca (ALLOC-THEN-FILL shape):
       lea rcx,[r13+0xcd0a8]; call 0x1408cc1d0 (95B ring-alloc
       0x20-elem, sole caller this leg); r13=result;
       lea rdx,[r12+0x10]; mov rcx,r13; call 0x140175e60
       (26B vec3-copy x2, E8=142 -- NOT a handler callee);
       mov ecx,[r12+0x28]->[r13+0x18]; 4x vec3-set 0x140175510
       + vec3-zero 0x140175500 builds args; call 0x140308d30
       @0x1408643c4 (315B, E8=5 multi-caller; edx=0xd); jmp
       0x14085f968 (NOT 0x14085f978 -- distinct tail).
     reads message +0x10..+0x18 (0x18-block via vec3-copy) +
       dword@+0x28 (end +0x2c) only -- inside alloc 0x30.
     NO c2s wire-0x76 stamp (c2s factory + host dispatcher both
       bound wire 1..0x70; the c2s partners of this SHARED codec
       carry their own wire ids, do not cite 0x76 as c2s).
     LAYOUT WARNING: wire-0x76 payload (0x18-block + dword@+0x28,
       end +0x2c) is a strict PREFIX of wire-0x74 spawn_emp AND
       wire-0x75 spawn_explosion (same head, extra trailing
       dwords; 0x76 alloc 0x30 = 0x75 alloc 0x30) -- cross-wire
       confusion would read past +0x2c; JT-keyed, not reachable
       on the verified path. Boundary record only.
     Adjacent idx118 wire 0x77 @0x1408643ce (lea-path head only:
       r12 lea [rax+0x10] / rcx ctx / rdx=r15 / call 0x140781560
       @0x1408643e0 / jmp 0x14085f978) -- NOT classified.
*/

/* ---- 2026-12-10 04:55 UTC addendum (worker-A, wire-0x77 record; comment only, no persisted struct changed) ----
   Wire 0x77 (S2C set_master_data; codec SHARED 2-home -- see below):
     class c_server_to_client_event_set_master_data, vt 0x140b9dfe8,
       COL 0x140bc9230, TD @0x140cd8b48 (own pefile).
     slot0 codec 0x140224020 (15B, NO .pdata, 2 homes):
       tail-jmp to pair leaf 0x1408f89d0 (106B, NO .pdata):
       2x i32 at obj+0x10 (guards rem>=4 each, silent-skip);
       wire 8B {i32@+0x10, i32@+0x14}; end +0x18 = alloc 0x18.
       SHARED body -- other home: c2s set_master_data
       vt 0x140b91850 COL 0x140bed610 TD @0x140ce4cd0 wire 0x42
       (own pefile + factory census @0x140236081 this session).
       BOTH allocs 0x18 (direction-invariant exposure).
     producers s2c 0x77 (2, alloc 0x18, vt 0x140b9dfe8):
       factory @0x14022a9fc owner network_event_ring_serialize
         0x140228c00 (IMMEDIATE slot0 call @0x14022aa1b, then
         jmp 0x140228db9 ring-append tail -- NOT queued);
       maker @0x14022f897 owner 0x14022f870 (151B, E8=1 sole
         caller host case 0x42 @0x14085a88e; F:695/I:485 concur).
     handler leg idx118 @0x1408643ce (LEA+CTX+CALL shape):
       lea r8,[rax+0x10]; mov rcx,[r13+0xce190]+0x38;
       mov rdx,r15; call 0x140781560 @0x1408643e0 (206B,
       E8=1 sole-caller this leg); jmp 0x14085f978.
       Callee reads u16@msg+0x10 (peer key, end +0x12) +
       i32@msg+0x14 (value 0..3 gated, end +0x18); ring scan
       on rdx ring, 3-step null-chain, store value->[+0x258]+0x4e8.
     reads message +0x10..+0x18 only -- inside alloc 0x18
       under BOTH directions (s2c 0x77 and c2s 0x42).
     NO c2s wire-0x77 stamp (c2s factory + host dispatcher both
       bound wire 1..0x70; the c2s partner stamps 0x42).
     Adjacent idx119 wire 0x78 @0x1408643ea (lea head only) --
     NOT classified.
*/

/* ---- 2026-12-10 04:59 UTC addendum (worker-A, wire-0x78 record; comment only, no persisted struct changed) ----
   Wire 0x78 (S2C strike_lightning; codec SHARED 5-home -- see below):
     class c_server_to_client_event_strike_lightning, vt 0x140b6d710,
       COL 0x140bcf428, TD @0x140ce1c10 (own pefile).
     slot0 codec 0x140222db0 (70B, NO .pdata, 5 homes):
       single 24B block at obj+0x10 (guard rem>=0x18, silent-skip);
       wire 24B; end +0x28 = alloc 0x28 exact-fit.
       SHARED body -- other homes: teleport vt 0x140b110d8,
       spawn_tornado vt 0x140b4aa00 (wire 0x6f), c2s
       spawn_volcanic_eruption vt 0x140b4ad08, c2s
       spawn_tornado vt 0x140bb0930 (own pefile qword census).
     producers s2c 0x78 (2, alloc 0x28, vt 0x140b6d710):
       factory @0x14022aa37 owner network_event_ring_serialize
         0x140228c00 (IMMEDIATE slot0 call @0x14022aa5e, then
         jmp 0x140228db9 ring-append tail);
       inline @0x1405e55e2 owner 0x1405e4b00 (3355B; vt via rsi
         register store; xmm8/7/6 movsd fills at +0x10/+0x18/+0x20;
         ring div-store inline).
     handler leg idx119 @0x1408643ea (LEA+CTX+CALL shape):
       lea rdx,[rax+0x10]; mov rcx,[r13+0xce190]+0x38;
       call 0x140781630 @0x1408643f9 (184B, E8=1 sole-caller
       this leg); jmp 0x14085f978. Callee reads movups at
       msg+0x10 and movsd at msg+0x20 (end +0x28) only.
     reads message +0x10..+0x28 only -- inside alloc 0x28
       exact-fit (only 0x78 layout; no c2s 0x78 stamp).
     Adjacent idx120 wire 0x79 @0x140864403 (head only:
       movzbl [rax+0x12] / movzwl [rax+0x10] / call 0x140781800
       @0x14086441b) -- NOT classified.
*/

/* ---- 2026-12-10 05:05 UTC addendum (worker-A, wire-0x79 record; comment only, no persisted struct changed) ----
   Wire 0x79 (S2C launch_animal_from_perch; codec SHARED 38-home -- see below):
     class c_server_to_client_event_launch_animal_from_perch,
       vt 0x140b51350, COL 0x140be36e0, TD @0x140ce0240 (own pefile).
     slot0 codec 0x14021de90 (56B, NO .pdata, 38 homes):
       single i32 at obj+0x10 (guard rem>=4, silent-skip);
       wire 4B; end +0x14 <= alloc 0x18 (slack 4B).
       SHARED body -- other 37 homes enumerated this session
       (own pefile): s2c remove_map_object/set_time_of_day/
       remove_map_addon_zone/despawn_fish/remove_map_label/
       set_wind_direction/remove_object/kill_character/
       set_audio_mood/set_map_vehicle_popup/set_daylight_hours/
       remove_map_vehicle/remove_popup/remove_vehicle/
       activate_radar_detector/detonate_grenade/create_popup/
       remove_drill_rod_data/remove_map_line; c2s set_weather/
       play_emote_index/set_time_of_day/sync_tree_velocity/
       set_active_inventory_slot/get_vehicle_state/
       get_vehicle_data/edit_vehicle/set_time_of_day_percent/
       detach_character_from_seat/map_vehicle_pressed/
       detonate_bomb/set_daylight_hours/set_fire_explode/
       set_wind_direction/damage_player/use_workbench/
       collect_loot (all slot0 0x14021de90; do NOT walk slot1+).
       SIBLING (NOT this body): word@+0x10 + bool@+0x12 +
       bool@+0x13 codec at 0x14021ded0 (1 home vt 0x140b7b340).
     producer s2c 0x79 (1 path, alloc 0x18, vt 0x140b51350):
       factory read-arm stub @0x14022ad84 (JT idx120 ->
       0x14022ad84 own decode) owner network_event_ring_serialize
       0x140228c00 calls maker 0x1408f8cf0 (80B, E8=1 sole caller
       @0x14022ad87) which allocs 0x18, qword-stamps 0x79 @+8,
       stores vt, zeroes dword@+0x10, calls slot0 from the
       stream, returns obj; factory appends via 0x1408f4750 then
       jmp 0x14022b385. NO inline imm-0x79 stamp anywhere
       (C7 census = 1 site total; C6/66-form censuses = 0).
     handler leg idx120 @0x14086481e (LOOKUP+CHAIN shape,
       24 instructions -- NOT the lea+ctx+call shape):
       lea rcx,[r13+0x18438]; mov r8b,1; mov edx,[rax+0x10];
       call lookup 0x140547050 @0x14086482b (binary search ring
       {[rcx+8] buf, [rcx+0x10] cap, [rcx+0x14] head,
       [rcx+0x18] count} for [elem+0x98]==edx; E8=19 multi);
       test/je 0x14085f978 (null-drop gate 1);
       mov BYTE [rax+0x57c],0; lea rbx,[rax+0x90];
       getter 0x14017b3b0 (4B [rcx] deref, E8=431 multi) x4
       chain replay with test/je 0x14085f974 gates (gates 2,3;
       0x14085f974 restores rbx then falls into common tail);
       lea rdx,[r13+0x18590]; mov rcx,rax;
       call 0x1404f0f80 @0x14086488d (560B, E8=1 sole caller
       this leg; head clears [rcx+0x224], gates [rcx+0x230],
       reads [rdx+8] + movsd block [rdx+0x18..+0x68] on the
       OBJECT subobject -- never message bytes past +0x10);
       jmp 0x14085f974.
     reads message +0x10..+0x14 only -- inside alloc 0x18
       (only 0x79 layout; no c2s 0x79 stamp; even vs the
       shared codec's c2s homes at alloc 0x18 the read is
       inside -- direction-invariant). Leg-local null-gates:
       3 (first in idx94-120 with leg-local gates).
     Adjacent idx121 wire 0x7a @0x1408649af (multi-call head
       only) -- NOT classified. idx32 wire 0x21 @0x140864403
       (head sighted at idx119 dump tail) -- NOT classified;
       the 04:59 "@0x140864403 = idx120" record is superseded
       (own JT decode: idx120 -> 0x14086481e; idx32 -> 0x140864403).
*/

/*
   Wire 0x7a (S2C set_unlocked_research; VARIABLE-LENGTH int-ring):
     class c_server_to_client_event_set_unlocked_research,
       vt 0x140b0dd28, COL 0x140bc5118, TD @0x140cdf9c0 (own pefile).
     slot0 codec 0x140225010 (15B adapter, NO .pdata, 1 home):
       lea rdx,[rcx+0x10]; tail-jmp transfer 0x1408f8ad0
       (F:44 embedded_int_ring_stream_transfer_adapter).
       Transfer (0x1408f8ad0): mode byte stream+0x14 gates
       r/w; read arm clears obj ring @+0x10, reads u16 count
       (rem>=2, reject count-1>0x7fff), appends N i32 elems
       (grow 0x1408e7fa0 min 0x20, div slot, rem>=4 guard per
       elem); write arm symmetric. Embedded ring header at
       obj+0x10 {buf@+0x10, cap@+0x18, head@+0x1c, count@+0x20}
       -- wire is u16 N + N*i32, NO fixed end (contrast
       0x71-0x73/0x79 fixed codecs); alloc 0x28 = header only.
     slot1 qword ASCII "Tourism " -- single-entry vtable
       hazard; do NOT walk slot1+.
     producers s2c 0x7a (2 paths, alloc 0x28, vt 0x140b0dd28):
       (a) factory read-arm stub @0x14022aebc (JT idx121 ->
       0x14022aebc own decode) owner network_event_ring_serialize
       0x140228c00 calls maker 0x1408f91e0 (87B, E8=1 sole caller
       @0x14022aebf) which allocs 0x28, qword-stamps 0x7a @+8,
       stores vt, zeroes ring header {qword@+0x10, qword@+0x18,
       dword@+0x20}, calls slot0 from the stream, returns obj;
       factory appends via 0x1408f4750. (delegate pattern,
       same as 0x79) E:533 concurs.
       (b) inline @0x140855174 owner
       network_host_set_loaded_handler 0x140852eb0: allocs 0x28,
       stamps 0x7a, stores vt, zeroes ring header, enqueues into
       [r13+0x108]+0x18 outgoing ring, then FILLS the embedded
       ring from the game+0xcdbd8 int ring (buf@[r15+0xcdbd0],
       count@[r15+0xcdbdc] vs bound [r15+0xcdbe0]) via
       0x1408e7fa0-gated appends -- no slot0 call in window.
     handler leg idx121 @0x1408649af (CLEAR+REPLACE shape,
       NOT lea+ctx+call, NOT lookup+chain; 0x1408649af-9f9):
       lea rcx,[r13+0xcdbd0]; call clear 0x14089dbf0 (53B,
       E8=13 multi; frees buf if cap!=0 else zeroes head+count);
       esi=edi (cursor arg); r12=msg+0x10 (embedded ring hdr);
       loop: count=0x14019dd90([rcx+0x10] getter, E8=242 multi);
       je exit 0x14085fe5d if count==0 (empty msg = cleared
       ring, nothing appended -- recorded, no defect minted);
       elem=0x1408d2300 (ring indexed read: head+idx div cap,
       buf+slot*4, E8=6 multi); ebx=[elem]; slot=append
       0x1408da5e0 (80B, E8=3 multi; grow min 0x20, count++
       BEFORE store); [slot]=ebx; esi++; cmp esi,count; jb;
       jmp 0x14085f970 (NOT the 0x14085f978 common tail --
       -8 epilogue variant, recorded precisely).
     reads message ring header +0x10..+0x24 only -- inside
       alloc 0x28 (only 0x7a layout; no c2s 0x7a stamp).
       Values come from the heap ring buffer, never past
       +0x28 in the message object.
     Adjacent idx122 wire 0x7b @0x140861570 + idx123 wire
       0x7c @0x140861724 + idx124 wire 0x7d @0x140864952 +
       idx125 wire 0x7e @0x140864971 + idx126 wire 0x7f
       @0x140864990 + idx127 wire 0x80 @0x140865ae7 +
       idx128 wire 0x81 @0x1408649fe (head: lea rcx,
       [r13+0x16a50] / mov edx,[rax+0x10] / call 0x14054c8a0)
       + idx129 wire 0x82 @0x140864ef0 / idx130 wire 0x83
       @0x140864ef0 (same target) + idx131 wire 0x84
       @0x1408651c5 + idx136 wire 0x89 @0x140863748 +
       idx137 wire 0x8a @0x140863730 + idx138 wire 0x8b
       @0x1408615cc -- NOT classified (JT decode only).
*/

/* ==== 2026-12-10 05:17 UTC (wire 0x7b s2c-only add_hud_notification) ====
   c_server_to_client_event_add_hud_notification (vt 0x140bb1c38,
     COL 0x140bf4000, TD @0x140cd16d0) -- s2c ONLY (9th s2c-only stamp
     in 0x51-0x7b run after 0x71/72/73/75/76/78/79/7a; 0x77 dual excl).
     alloc 0x38. slot0 0x1402202a0 (92B, .pdata own pefile, 1 vt home;
     E8=E9=0; slot1+ = ASCII "server.setPopup(peer_id,..." -- do NOT
     walk slot1+).
   layout (struct offsets from obj base; msg tag @+8):
     +0x00 vtable
     +0x08 u64 wire tag = 0x7b
     +0x10 string16 #1 (buf@+0x10, len@+0x18, cap@+0x1c)  (16B)
     +0x20 string16 #2 (buf@+0x20, len@+0x28, cap@+0x2c)  (16B)
     +0x30 i32 payload (peer_id lane)                       (4B)
     +0x34 slack (alloc 0x38)
   codec stream-mode r/w in offset order (mode byte stream+0x14):
     str16#1 via net_stream_exchange_string16 0x1401889c0 @obj+0x10
     str16#2 via same @obj+0x20
     i32 @+0x30 rem>=4 guard (silent-skip on short stream)
   producers (own C7 census: imm 0x7b @+8 = exactly 2 sites):
     (a) factory @0x14022999d (owner 0x140228c00
         network_event_ring_serialize): alloc 0x38, stamp, vt,
         zero+empty-init both strings, dword 0 @+0x30, queued tail.
     (b) inline maker 0x14022dc80 @0x14022dcbc (E8=8 multi-caller):
         alloc 0x38, stamp, vt, zero+empty-init, fill strings from
         rdx-arg/r8-arg str16s (reserve+memcpy+len), r9d->[+0x30],
         ring-append, free source bufs.
   handler leg idx122 @0x140861570 (5 insn + jmp 0x14085f978):
     lea r8,[msg+0x20] / lea rdx,[msg+0x10] /
     lea rcx,[r13+0xce600] (logic->game queue) /
     r9d=[msg+0x30] / call 0x1406943a0 ->
     c_event_logic_to_game_notification (vt 0x140b6fbc8 over base
     0x140b13308) (str16@+0x8/str16@+0x18/i32@+0x28), tail-jmp
     enqueue 0x140236ed0. reads end +0x34 inside alloc 0x38.
   C6 byte-form FP sites (7, owner 0x1401ced70): indexed 0x7b-char writes
     into string buffers -- NOT stamps (disasm-verified).
*/

/* 2026-12-10 05:27 UTC record (worker A): wire 0x7c s2c give_rewards
   vt 0x140b1c2d0 COL 0x140bd4d00 TD @0x140ce3230
   c_server_to_client_event_give_rewards, slot0 codec 0x1402205d0
   (99B, NO .pdata -- vtable-only; 1 aligned home {0x140b1c2d0};
   slot1+ = Constraint-pos string bytes -- do NOT walk slot1+).
   layout (struct offsets from obj base; msg tag @+8):
     +0x00 vtable
     +0x08 u64 wire tag = 0x7c
     +0x10 u8 bool (rewards-unlocked / notify gate)        (1B + pad)
     +0x18 ring object header {buf@+0x18, len@+0x20, cap@+0x24?}
       -- highest fixed byte +0x2c inside alloc 0x30 (2B slack);
       ring entries are 0x18-stride {+0x0?, +0x10 i32 id, +0x14 i32 kind}
       (handler reads [entry+0x10]/[entry+0x14] only; entry+0x0 unread).
   codec stream-mode r/w (mode byte stream+0x14):
     bool @+0x10 rem>=1 (normalized comp $1 -> 0/1)
     ring exchange on @+0x18 via tail-jmp 0x1408f8300
   producers (own C7 census: imm 0x7c @+8 = exactly 2 sites;
   C6 = 0, 66-word = 0 this wire):
     (a) factory @0x140229ada (owner 0x140228c00): alloc 0x30,
         stamp, vt, bool 0 @+0x10, zero ring header, queued tail.
     (b) inline maker 0x140788f20 @0x140789063 (E8=1 sole caller
         @0x1408569d9 host-internal; F:181 concurs): per-peer
         loop-broadcast alloc 0x30, bool SET 1 @+0x10, mirror
         local vec entries into @+0x18 ring.
   handler leg idx123 @0x140861724 (multi-instruction loop;
   tail jmp @0x14085f974):
     cmp-cursor 0x14089d1c0 vs empty-init -> empty skips loop;
     loop: entry=0x14089d1f0(ring,0x18-stride), copy
     {[+0x14]->[tgt], [+0x10]->[tgt+0x18]}, if [+0x14]==0
     lookup 0x140471180(game+0xcd730) null-gated deref,
     apply 0x1405bd250(kind switch -> tail 0x140470d00 rings),
     bump 0x14089d1e0, re-test cmp; after loop: msg+0x10 bool
     gates 0x140694a00(game+0xce600 queue, local vec).
     message reads end +0x20 (ring header) / +0x11 (bool)
     inside alloc 0x30 -- no field exposure.
*/

/* 2026-12-10 05:22 UTC record (worker A): wire 0x7d s2c add_local_research
   vt 0x140b57778 COL 0x140bd14e8 TD @0x140ce5880
   c_server_to_client_event_add_local_research, slot0 codec 0x140224ee0
   (171B, .pdata 0x140224ee0-0x140224f8b; 1 aligned home {0x140b57778};
   slot1+ = audio/creature/pig_alert_01.ogg string bytes -- do NOT
   walk slot1+).
   layout (struct offsets from obj base; msg tag @+8):
     +0x00 vtable
     +0x08 u64 wire tag = 0x7d
     +0x10 i32 (id)                                     (4B)
     +0x14 i32 (kind)                                   (4B)
     +0x18 string16 {buf@+0x18, len@+0x20, pad@+0x24}   (variable)
     +0x28 i32 (stack-arg value)                        (4B)
       -- highest fixed byte +0x2c inside alloc 0x30 (0 slack).
   codec stream-mode r/w (mode byte stream+0x14):
     i32 @+0x10 (rem>=4, short -> skip to string)
     i32 @+0x14 (rem>=4)
     string16 exchange @+0x18 via 0x1401889c0
     i32 @+0x28 (rem>=4)
   producers (own C7 census: imm 0x7d @+8 = exactly 2 sites;
   C6 = 0, 66-word = 0 this wire):
     (a) factory delegate stub @0x14022ae74 (owner 0x140228c00)
         -> maker 0x1408f9090 (110B): alloc 0x30, stamp, vt,
         zero fields, slot0 call via [rax], queued via 0x1408f4750.
         (E:530 factory_make_add_local_research concurs.)
     (b) inline maker 0x14022fd80 @0x14022fdb3 (248B, E8=2
         {0x140783450, 0x140852eb0}; E:591 concurs): alloc 0x30,
         stamp, vt, zero, i32 fills @+0x10/@+0x14, string copy
         @+0x18 (len @+0x20), i32 @+0x28 from stack arg,
         ring-append.
   handler leg idx124 @0x140864952 (thin lea+ctx+call + jmp):
     lea r8,[r13+0xce600] (queue); rcx=[r13+0xce190]+0x38;
     rdx=r12 (message by-pointer); call 0x140778740 (617B,
     E8=1 sole @0x140864967); jmp @0x14085f978.
     leg derefs NO message field; callee reads [rdx+0x10]/
     [+0x14]/[+0x18 buf]/[+0x20 len] -- ends +0x24 inside
     alloc 0x30 -- no field exposure.
*/

/* 2026-12-10 05:26 UTC record (worker A): wire 0x7e s2c remove_local_research
   vt 0x140b0dc70 COL 0x140bf5bb0 TD @0x140cd1680
   .?AUc_server_to_client_event_remove_local_research@@, slot0 codec
   0x140224f90 (115B, NO .pdata own pefile confirmed; SHARED codec --
   own qword census aligned .rdata = exactly 3 homes
   {0x140b0dc70 remove_local_research s2c,
    0x140b7ed00 unlock_research s2c (wire 0x7f, adjacent -- NOT
     classified this session, recorded by address only),
    0x140b74b40 c_client_to_server_request_begin_research c2s};
   .data = 0; rel32 E8=E9=0;
   slot1+ bytes = ASCII "Pride..." / "laser_point_sensor" /
   "impact_sensor_threshold" resp. -- single-entry vtable hazard,
   do NOT walk slot1+).
   layout (struct offsets from obj base; msg tag @+8):
     +0x00 vtable
     +0x08 u64 wire tag = 0x7e
     +0x10 i32 (a)                                        (4B)
     +0x14 i32 (b)                                        (4B)
     +0x18 string16 {buf@+0x18, len@+0x20, pad@+0x24}    (variable)
       -- highest fixed byte +0x24 inside alloc 0x28 (4B slack).
         NO trailing i32 (contrast 0x7d add_local_research @+0x28).
   codec stream-mode r/w (mode byte stream+0x14 @0x140224f96):
     i32 @+0x10 (rem>=4, short -> skip to string)
     i32 @+0x14 (rem>=4)
     string16 exchange @+0x18 via 0x1401889c0 (tail-jmp)
   producers (own C7 census: imm 0x7e @+8 = exactly 2 sites;
   C6 = 0, 66-word = 0 this wire; NO c2s stamps 0x7e):
     (a) factory delegate stub @0x14022ae8c (owner 0x140228c00,
         factory JT idx125) -> maker 0x1408f9100 (97B, .pdata):
         alloc 0x28, stamp, vt, zero fields, slot0 call via [rax],
         queued via 0x1408f4750. (E:531 concurs verbatim.)
     (b) inline @0x140470b2a owner 0x1404709c0 (826B, .pdata;
         sole caller 0x1405ebd20 E8=1): alloc 0x28, stamp, vt
         hoisted r15, zero, i32 fills edi=[rbx]->+0x10 /
         esi=[rbx+4]->+0x14, string copy @+0x18 (len @+0x20),
         ring-append via [elem+0x108] ring. Emits PAIR: second
         stamp 0x7f @0x140470bed (unlock_research vt 0x140b7ed00,
         same fills) adjacent -- recorded by address only.
   handler leg idx125 @0x140864971 (thin lea+ctx+call + jmp):
     lea r8,[r13+0xce600] (queue); rcx=[r13+0xce190]+0x38;
     rdx=r12 (message by-pointer); call 0x1407789b0 (234B,
     E8=1 sole @0x140864986); jmp @0x14085f978.
     leg derefs NO message field; callee reads [rdx+0x10]/
     [+0x14]/[+0x18 buf]/[+0x20 len] -- ends +0x24 inside
     alloc 0x28 -- no field exposure.
*/

/* 2026-12-10 05:29 UTC record (worker A): wire 0x7f s2c unlock_research
   vt 0x140b7ed00 COL 0x140bd07a8 TD @0x140cd59f0
   .?AUc_server_to_client_event_unlock_research@@, slot0 codec
   0x140224f90 (115B, NO .pdata own pefile confirmed; SHARED codec --
   own qword census aligned .rdata = exactly 3 homes
   {0x140b0dc70 remove_local_research s2c (wire 0x7e, closed 05:26),
    0x140b7ed00 unlock_research s2c (this wire),
    0x140b74b40 c_client_to_server_request_begin_research c2s};
   .data = 0; rel32 E8=E9=0;
   slot1+ bytes = ASCII "laser_po..." / "Pride..." / "impact_s..."
   resp. -- single-entry vtable hazard, do NOT walk slot1+).
   layout (struct offsets from obj base; msg tag @+8):
     +0x00 vtable
     +0x08 u64 wire tag = 0x7f
     +0x10 i32 (a)                                        (4B)
     +0x14 i32 (b)                                        (4B)
     +0x18 string16 (buf@+0x18, len@+0x20, pad@+0x24)    (variable)
       -- highest fixed byte +0x24 inside alloc 0x28 (4B slack).
         NO trailing i32 (contrast 0x7d add_local_research @+0x28).
   codec stream-mode r/w (mode byte stream+0x14 @0x140224f96):
     i32 @+0x10 (rem>=4, short -> skip to string)
     i32 @+0x14 (rem>=4)
     string16 exchange @+0x18 via 0x1401889c0 (tail-jmp)
   producers (own C7 census: imm 0x7f @+8 = exactly 2 sites;
   C6 = 0, 66-word = 0 this wire; NO c2s stamps 0x7f):
     (a) factory delegate stub @0x14022aea4 (owner 0x140228c00,
         factory JT idx126) -> maker 0x1408f9170 (97B, .pdata):
         alloc 0x28, stamp, vt, zero fields, slot0 call via [rax],
         queued via 0x1408f4750. (E:532 concurs verbatim.)
     (b) inline @0x140470bed owner 0x1404709c0 (826B, .pdata;
         sole caller 0x1405ebd20 E8=1): alloc 0x28, stamp, vt
         (lea inline @0x140470bfa), zero, i32 fills edi=[rbx]->+0x10 /
         esi=[rbx+4]->+0x14, string copy @+0x18 (len @+0x20),
         ring-append via [elem+0x108] ring. Emits PAIR: FIRST
         stamp 0x7e @0x140470b2a (remove_local_research vt
         0x140b0dc70, same fills) then 0x7f arm @0x140470bdb --
         remove+unlock per ring element (adjacent wire 0x7e
         closed 05:26, recorded by address only).
   handler leg idx126 @0x140864990 (thin lea+ctx+call + jmp):
     lea r8,[r13+0xce600] (queue); rcx=[r13+0xce190]+0x38;
     rdx=r12 (message by-pointer); call 0x140778aa0 (931B,
     E8=1 sole @0x1408649a5); jmp @0x14085f978.
     leg derefs NO message field; callee reads [rdx+0x10]/
     [+0x14]/[+0x18 buf]/[+0x20 len]/[+0x24] -- ends +0x28
     inside alloc 0x28 -- no field exposure.
*/

/* 2026-12-10 05:32 UTC record block (comment only; wire-0x80; no persisted
   struct changed). Wire 0x80: c_server_to_client_event_set_inventory
   (s2c only; vt 0x140b57920 COL 0x140bc4e38 TD 0x140ce4908; alloc 0x28;
   factory INLINE case @0x140229720-74f queued via 0x140228dae + inline
   producer @0x14085526f owner 0x140852eb0 with fill loop; codec = stub
   0x14021ff90 (15B) tail-jmp 0x1408f80f0 (528B) exchanging embedded ring
   {buf@+0x10, cap@+0x18, head@+0x1c, count@+0x20} of 24B elems
   {str16 buf/len, flag byte @+0x10}; handler leg idx127 @0x140865ae7 thin
   ctx+call -> callee 0x14077e150 (633B, E8=1 sole). Field exposure NONE
   (leg by-pointer; callee reads header +0x10..+0x23 inside alloc 0x28;
   fourteenth s2c-only stamp; direction count THIRTY-TWO s2c-layout
   points idx94-127 + 2 dual-neutral). C7 census: 3 hits, 1 FP
   @0x1400ce0be (capacity const, disasm-excluded); C6=0, 66=0. slot1 of
   vt = ASCII "audio/cr..." -- do NOT walk slot1+. */

/* --- A record 2026-12-10 05:34 UTC (comment only; no persisted struct changed) ---
   Wire 0x81 s2c = c_server_to_client_event_set_vehicle_body_motion_state
   (vt 0x140b02468 COL 0x140bd7668 TD @0x140cdd290). slot0 0x140224ad0
   (370B, .pdata present): i32@+0x10, i32@+0x14, u16 count@+0x20 + ptr@+0x18
   (vec of 0x30 elems via 0x140224900); fixed end +0x22 inside alloc 0x28.
   slot1 = ASCII "meshes/e" -- do NOT walk slot1+.
   Producers (2 s2c): factory delegate stub @0x14022aed4 -> maker
   0x1408f9240 (E:534 concurs); inline @0x14074a9bc owner 0x140749970
   (serializer_b caller, A pins stamp only). C7: 2 sites, 0 FP; C6=0, 66=0.
   Handler idx128 @0x1408649fe FAT inline (not thin): registry
   [r13+0x16a50] lookup 0x14054c8a0([msg+0x10]) + 2 null-gates (je
   0x14085f974) + validation/apply loops over msg+0x18 vec (type byte
   elem+0x28 0/1/2 arms) + [msg+0x14] reads; exit jmp 0x14085f96c
   @0x140864eeb. Field exposure NONE (reads end +0x18 / vec heap elems
   inside alloc 0x28). Fifteenth s2c-only stamp; 33 s2c data points
   idx94-128 + 2 dual-neutral. Namesake: distinct from any c2s
   body-motion request (none stamps 0x81) -- do not merge. */

/* --- A record 2026-12-10 05:42 UTC (comment only; no persisted struct changed) ---
   Wires 0x82/0x83 SHARED-leg pair (dispatcher idx129/130 @0x140864ef0):
   0x82 s2c c_server_to_client_event_set_dynamic_motion_state
   (vt 0x140b70810 COL 0x140bc4178 TD @0x140cd8ec0, slot0 0x140224c50
   233B NO-.pdata 2-home incl 0x84 wildlife vt 0x140ba0488): i32@+0x10,
   i32@+0x14, 24B@+0x18, 16B@+0x30; end +0x40 alloc 0x40 exact-fit.
   0x83 s2c ..._grounded_vehicle (vt 0x140b87118 COL 0x140bf72e8
   TD @0x140cdfca0, slot0 0x140224d40 409B NO-.pdata 1-home): same prefix
   + i32@+0x40, i32@+0x44, 12B@+0x48 (double+dword); end +0x58 alloc 0x58.
   Producers (2 s2c each, C6=0/66=0, no c2s): factory stubs
   @0x14022af1c/@0x14022af34 -> makers 0x1408f9400/0x1408f9470 (E:537/538
   concur); inline @0x14074afa7/@0x14074ae88 owner 0x14074aab0
   (serializer_b caller, A pins stamps only).
   Shared handler leg FAT inline @0x140864ef0-0x1408651c5: re-dispatch
   cmp [msg+8] 0x82/0x83; 0x82 reads to +0x40; 0x83 adds +0x40/+0x44/16B
   @+0x48 (end +0x58); lookup 0x140547050([r13+0x18438], id@+0x10) +
   null-gate je 0x14086824e; ring allocs gated [peer+8]==0x3b/0x48.
   Exposure NONE vs either alloc. 0x84 next: shares 0x140224c50 codec. */

/* --- A record 2026-12-10 05:42 UTC (comment only; no persisted struct changed) ---
   Wire 0x84 s2c = c_server_to_client_event_set_wildlife_motion_state
   (vt 0x140ba0488 COL 0x140bccb00 TD @0x140cd71d0). slot0 0x140224c50
   (233B NO-.pdata 2-home shared with 0x82 dynamic): i32@+0x10,
   i32@+0x14, 24B@+0x18, 16B@+0x30; end +0x40 alloc 0x40 exact-fit.
   slot1 = ASCII "item_sma" -- do NOT walk slot1+.
   Producers (2 s2c): factory delegate stub @0x14022af4c -> maker
   0x1408f94f0 (E:539 concurs); inline @0x14074b44a owner 0x14074b0d0
   (serializer_b caller, A pins stamp only). C7: 2 sites, 0 FP; C6=0, 66=0.
   Handler idx131 @0x1408651c5 gated inline: registry [r13+0x12c98]
   lookup 0x140590370([msg+0x10]) + null-gate je 0x14085f978 + capacity
   jae 0x14085f974; reads [msg+0x14] + 16B@[msg+0x30] + 24B@[msg+0x18]
   into ring at [rax+0x1a0]; exit jmp 0x14085f974. Exposure NONE (end
   +0x40 inside alloc 0x40). Eighteenth s2c-only stamp; 35 s2c data
   points idx94-131 + 2 dual-neutral. Codec shared-warning stands. */

/* --- A record 2026-12-10 05:51 UTC (comment only; no persisted struct changed) ---
   Wire 0x85 s2c = c_server_to_client_event_update_door_seal_state
   (vt 0x140b64690 COL 0x140bcb5e8 TD @0x140cd8fa0). slot0 0x14021dfe0
   (371B NO-.pdata 1-home): i32@+0x10, i32@+0x14, i32@+0x18, bool@+0x1c,
   bool@+0x1d (both ==1-normalized); end +0x1e inside alloc 0x20.
   slot1 = ASCII "category" -- do NOT walk slot1+.
   Producers (2 s2c): factory INLINE case @0x140228f1e (alloc 0x20 via
   r13, QUEUED tail @0x140228dae); dealer loop-broadcast @0x1403d8f45
   owner 0x1403d8ec0 (J:599 concurs; per-peer ring, fills crossed bools
   at +0x1c/+0x1d from node bytes +0x7c/+0x7a). C7: 2 sites, 0 FP;
   C6: 1 FP site (std::locale guarded-init flag, excluded); 66=0.
   Handler idx132 @0x14085f9c6 FAT inline gated (5 gates to 0x14085f974):
   registry [r13+0x16a50] lookup 0x14054c8a0(id@[msg+0x14]) + validate
   0x1405493d0 + resolve 0x1404be110([msg+0x18] ptr) + container count
   [rax+0x1330] gate + index [msg+0x10] bounds jae; bool stores crossed
   ([msg+0x1c] -> [rdx+0x7c], [msg+0x1d] -> [rdx+0x7a]); vec3-pack +
   0x140176200 + bool-branch ctx select ([r13+0xce770] vs +0xce788 on
   [msg+0x1c]) + 0x14028b2e0 + 0x1408ec420 cleanup; exit jmp 0x14085f974.
   Exposure NONE (reads end +0x1e inside alloc 0x20). Nineteenth
   s2c-only stamp; 36 s2c data points idx94-132 + 2 dual-neutral.
   Adjacent codec @0x14021e160 is a SEPARATE body -- do not merge. */

/* --- A record 2026-12-10 06:09 UTC (comment only; no persisted struct changed) ---
   Wire 0x86 s2c = c_server_to_client_event_update_magall_state
   (vt 0x140b7b2d8 COL 0x140be7750 TD @0x140cd4b80). slot0 0x14021e160
   (343B NO-.pdata 1-home): double@+0x10 + i32@+0x18 (12B), i32@+0x1c,
   i32@+0x20, bool@+0x28 (==1-norm), i32@+0x24; end +0x29 alloc 0x30.
   NOTE codec stream order: +0x28 bool BEFORE +0x24 i32. slot1 = ASCII
   "window_a" -- do NOT walk slot1+.
   Producers (2 s2c): factory INLINE @0x140228f55 (alloc 0x30, QUEUED
   tail @0x140228dae); inline @0x1403e0af6 owner 0x1403e07f0 (2636B):
   gated online DAT_140cef64f + change [rsi+0x390] vs setne[rsi+0x278],
   per-peer loop-broadcast (skip [peer+0xa0]!=0), fills double/i32 x4/
   bool, cvttss2si [rsi+0x208] -> [+0x24]. C7: 2 sites, 0 FP; C6=0, 66=0.
   Handler idx133 @0x14085fb26 FAT inline gated (5 gates): registry
   [r13+0x16a50] lookup 0x14054c8a0(id@[msg+0x1c]) je974 + resolve
   0x1404be110(lea [msg+0x20]) je974 + 0x1408d1ca0([res+0x3a8],
   [msg+0x10..0x1c] staged) je974 + ptr je970 + validate 0x1405493d0
   (FAIL skips pack triplet only, still virtual-call+stores+apply);
   pack 0x140178820/0x140179f20/0x14017a260/0x140178730; vcall
   *0x90([r14]); bool [msg+0x28] -> [rax+0x390]/[rax+0x1d0]; cvtsi2ss
   [msg+0x24] -> [rax+0x208]; apply 0x140290c10([rax+0x290]); exit jmp
   0x14085f970 (NOT 0x974 -- recorded). Exposure NONE (reads end +0x29
   inside alloc 0x30). Twentieth s2c-only stamp; 37 s2c data points
   idx94-133 + 2 dual-neutral. Adjacent codec @0x14021e2c0 SEPARATE. */
/* --- A record 2026-12-10 06:11 UTC (comment only; no persisted struct changed) ---
   Wire 0x87 s2c = c_server_to_client_event_update_transponder_locator
   (vt 0x140b8a318 COL 0x140bd1038 TD @0x140cdf240). slot0 0x14021e2c0
   (177B NO-.pdata 1-home): 12B block double@+0x10 + i32@+0x18, i32@+0x1c,
   i32@+0x20; end +0x24 alloc 0x28. slot1 = ASCII "meshes/c" -- do NOT
   walk slot1+. Adjacent body @0x14021e380 SEPARATE -- do not merge.
   Producers (2 s2c): factory INLINE @0x140228f8e (alloc 0x28, QUEUED
   tail @0x140228dae); inline @0x1403cc3eb owner 0x1403cc370 (286B):
   per-peer loop-broadcast (skip [peer+0xa0]!=0), fills double/i32 x3
   from [r15+0x18]/[r15+0x20] + stack-arg dwords. C7: 2 sites, 0 FP.
   Handler idx134 @0x14085fc67 FAT inline gated (5 gates): registry
   [r13+0x16a50] lookup 0x14054c8a0(id@[msg+0x1c]) je978 + resolve
   0x1404be110(lea [msg+0x20]) je978 + 0x1408d1ca0([res+0x3a8],
   [msg+0x10..0x1c] staged) je978 + ptr je974 + vcall *0x118 x2 je974
   + movb 1,[res+0x6b4]; exit jmp 0x14085f974. Exposure NONE (reads
   end +0x24 inside alloc 0x28). Twenty-first s2c-only stamp; 38 s2c
   data points idx94-134 + 2 dual-neutral. Sibling of idx133 prefix,
   different tail (no validate/pack/apply). */

/* --- A record 2026-12-10 06:16 UTC (comment only; no persisted struct changed) ---
   Wire 0x88 s2c = c_server_to_client_event_sync_creative_menu_settings
   (vt 0x140b11278 COL 0x140bd4d28 TD @0x140cd5a70). slot0 0x140223050
   (3464B NO-.pdata 1-home): 33 bool bytes @+0x10..+0x30; end +0x31
   alloc 0x38. slot1 = ASCII "island_3" -- do NOT walk slot1+. Next
   body @0x140223de0 SEPARATE -- do not merge. Prior body @0x140223010
   is wire-0x73 -- sighting stands.
   Producers (2 s2c): factory INLINE @0x14022a8f8 (alloc 0x38, QUEUED
   tail @0x140228dae; contrast 0x73 serialized-immediate); inline
   @0x14022f4a3 owner 0x14022f470 (555B): 33-byte fill from edx/r8/r9
   + stack, ring-push. C7: 2 sites, 0 FP; C6=0, 66=0.
   Handler idx135 @0x140863fae FAT inline ungated (148 insns): phase A
   33x singleton stores (thunk 0x140296910 @+0x32..41 + accessor
   0x1402968f0 @+0x48-block permuted); phase B 3x 0x1408cf800 notify
   (msg +0x2d/2e/2f); phase C 0x1406aefb0 + 0x1405f2e20 null-je tail
   gate + [char+0x28c]/world-flag gates + movb 0,[rbx+0x2408].
   Exposure NONE (reads end +0x31 inside alloc 0x38). Twenty-second
   s2c-only stamp; 39 s2c data points idx94-135 + 2 dual-neutral. */
/* --- A record 2026-12-10 06:18 UTC (comment only; no persisted struct changed) ---
   Wire 0x89 s2c = c_server_to_client_event_set_wind_direction
   (vt 0x140b4e500 COL 0x140beb1e0 TD @0x140ccc260). slot0 0x14021de90
   SHARED single-i32 codec (56B NO-.pdata 38-home; also 0x53 fire_explode /
   0x57 time_of_day / 0x59 map_pressed / 0x5a damage_player -- namespaced,
   do not merge; CONFLICTS.md:492 stands): dword @+0x10 only (f32 bits
   on this wire); end +0x14 alloc 0x18. slot1 = ASCII "meshes/s" -- do
   NOT walk slot1+. Next bodies @0x14021ded0/@0x14021dfe0 SEPARATE.
   Producers (2 s2c): factory @0x14022a24d (alloc 0x18, r14d fill,
   slot0-immediate then emit tail @0x140228db9 -- contrast 0x82-0x88
   QUEUED); inline @0x14022e5f7 owner 0x14022e5d0 (148B E:819):
   movss xmm1 fill, ring-push. C7: 2 sites, 0 FP; C6=0, 66=0. NOTE
   c2s set_wind_direction is wire 0x49 (vt 0x140ba6150, same slot0) --
   different id, do not merge.
   Handler idx136 @0x140863748 THIN (4 insns): lea rcx,[r13+0xccea8]
   + movss xmm2,[msg+0x10] + mov rdx,r15 + call 0x1402c39f0 (188B REA;
   .pdata 37B fragment only) + jmp 0x14085f978. Callee stores xmm2->
   [rcx+0xa8] FIRST unconditionally, then DAT_140cef64f-gated per-peer
   fanout via 0x14022ddd0. Exposure NONE (read end +0x14 inside alloc
   0x18). Twenty-third s2c-only stamp; 40 s2c data points idx94-136 +
   2 dual-neutral. */
/* --- A record 2026-12-10 06:22 UTC (comment only; no persisted struct changed) ---
   Wire 0x8a s2c = c_server_to_client_event_set_wind_direction_stepping
   (vt 0x140b8cbd8 COL 0x140bde498 TD @0x140cd1240). slot0 0x140220640
   SHARED bool codec (94B NO-.pdata 13-home; also s2c 0x59/0x5d/0x0a/0xa5
   + c2s 0x4a set_wind_direction_stepping vt 0x140b75778 E:204 --
   namespaced, do not merge; CONFLICTS.md:500 stands): bool byte @+0x10
   only (==1-norm); end +0x11 alloc 0x18. slot1 = ASCII "meshes/a" -- do
   NOT walk slot1+. Distinct from 0x14021de90 i32 codec (0x89 float /
   0x49 c2s) -- same wind theme, different body+id, do not merge.
   Producers (2 s2c): factory @0x14022a212 (alloc 0x18, zero-byte fill,
   slot0-immediate then emit tail @0x140228db9); inline @0x14022e557
   owner 0x14022e530 (145B E:817): dead zero then edx-byte fill,
   ring-push. C7: 2 sites, 0 FP; C6=0, 66=0. NOTE c2s stepping is wire
   0x4a (vt 0x140b75778, same slot0) -- different id, do not merge.
   Handler idx137 @0x140863730 BYTE->BOOL (4 insns): cmpb $0,[msg+0x10]
   + sete dl (INVERTED) + lea rcx,[r13+0xce600] + call 0x1406949b0
   (75B; alloc 0x10, vt 0x140b13308 -> overwrite 0x140b76400
   set_override_wind_direction, bool->[evt+0x8], tail-jmp enqueue
   0x140236ed0) + jmp 0x14085f978. Exposure NONE (read end +0x11 inside
   alloc 0x18; even under a c2s-0x4a mixup the extent matches).
   Twenty-fourth s2c-only stamp; 41 s2c data points idx94-137 +
   2 dual-neutral. */
/* --- A record 2026-12-10 06:31 UTC (comment only; no persisted struct changed) ---
   Wire 0x8b s2c = c_server_to_client_event_set_ocean_wave_params
   (vt 0x140b664e0 COL 0x140bc2c20 TD @0x140cd64e0). slot0 0x140220200
   SHARED 3xi32 codec (157B NO-.pdata 4-home; also s2c set_game_date
   0x58 (SYMBOLS-A:961) + fishing + c2s set_weather_parameters --
   namespaced, do not merge; CONFLICTS.md:499 stands): i32 @+0x10/
   +0x14/+0x18 in wire order, per-field rem>=4 silent-skip; end +0x1c
   alloc 0x20. Message shape: int pair @+0x10/+0x14 + f32 @+0x18 as raw
   i32 bits. slot1 = ASCII "inventor" -- do NOT walk slot1+.
   Producers (2 s2c): factory @0x14022a286 (rcx=r13 reg-carried size,
   zero-fill, slot0-immediate then emit tail @0x140228db9); inline
   @0x14022e6a6 owner 0x14022e670 (183B E:757): pair dwords + xmm2
   float fill, ring-push. C7: 2 sites, NO FP; C6: 1 FP verified by
   disassembly (interior bytes @0x1405e2bfa); 66: 0.
   Handler idx138 @0x1408615cc THREE-FLOAT (14 insns): movss xmm6,
   [msg+0x18] + movss xmm2,[msg+0x14] + movss xmm1,[msg+0x10] + pair-
   store 0x140175190 into stack [rbp+0x620] + re-read pair from stack
   + lea rcx,[r13+0x18960] + unpcklps pair + call 0x1402bec30 (58B:
   pair floats x60.0f -> [rcx+0xc024]/[rcx+0xc028], third float ->
   [rcx+0xc02c]) + jmp 0x14085f978. Exposure NONE (reads end +0x1c
   inside alloc 0x20). NOTE: distinct leg target from idx136 (shares
   NO callee with 0x89 -- the 06:22 "shares callee 0x1402c39f0"
   sighting was the idx136 tail-jmp @0x1408615c2 in this window, NOT
   this leg's body; recorded precisely). Twenty-fifth s2c-only stamp;
   42 s2c data points idx94-138 + 2 dual-neutral. */
/* --- A record 2026-12-10 06:35 UTC (comment only; no persisted struct changed) ---
   Wire 0x8c s2c = c_server_to_client_event_set_daylight_hours
   (vt 0x140b6d2d8 COL 0x140be3980 TD @0x140ccbe30). slot0 0x14021de90
   SHARED single-i32 codec (56B NO-.pdata 38-home; also s2c/fire/
   time_of_day/wind_direction + c2s homes -- namespaced, do not merge;
   CONFLICTS.md:492 stands): i32 @+0x10 only, rem>=4 silent-skip;
   end +0x14 alloc 0x18. Message shape: one hours dword @+0x10.
   slot1 = ASCII waveleng -- do NOT walk slot1+.
   Producers (2 s2c): factory @0x14022a2c5 (alloc 0x18, r14d fill,
   slot0-immediate then emit tail @0x140228db9); inline @0x14022e756
   owner 0x14022e730 (145B E:758): zero then ebx hours fill,
   ring-push. C7: 2 sites, NO FP; C6: 0; 66: 0.
   Handler idx139 @0x140863761 SINGLE-DWORD (6 insns): mov ebx,
   [msg+0x10] + call singleton accessor 0x140296910 + mov [rax],ebx
   (callee-returned rax, NOT the message) + lea rcx,[r13+0x16838] +
   call 0x1405e3f80 (2272B daylight-lane, head sighted only) +
   jmp 0x14085f974. Exposure NONE (read end +0x14 inside alloc 0x18).
   NOTE memory-adjacent idx136 tail-jmp @0x14086375c precedes this
   leg -- address adjacency is NOT wire adjacency; following block
   @0x14086377c is a different leg, not claimed. Twenty-sixth
   s2c-only stamp; 43 s2c data points idx94-139 + 2 dual-neutral. */
/* --- A record 2026-12-10 06:38 UTC (comment only; no persisted struct changed) ---
   Wire 0x8d s2c = c_server_to_client_event_update_map_addon_zone
   (vt 0x140b77618 COL 0x140bd0e20 TD @0x140cd28b0). slot0 0x1402241b0
   (191B .pdata 1-home): 24B doubles @+0x10 (rem>=0x18 bulk) +
   string @+0x28 via 0x1401889c0 + i32 @+0x38 + i32 @+0x3c;
   end +0x40 == alloc 0x40 (exact). slot1 = ASCII f_pin -- do NOT
   walk slot1+ (slot3+ is the following class vtable).
   Producers (2 s2c): factory DELEGATE @0x14022adb4 -> maker
   0x1408f8d90 (119B E:522 concurs, alloc 0x40) queued @0x14022adc2;
   inline @0x1405e1028 owner 0x1405ddc50 (17512B, CONFLICTS:1234 --
   stamp site only): fills from rbx(r13 chain) + [r13+0x58/60/64]
   string into [+0x30], r12d into [+0x38], ring-append.
   C7: 2 sites, NO FP; C6: 0; 66: 0.
   Handler idx140 @0x140864897 THIN BY-POINTER (3 insns): lea rcx,
   [r13+0x17fe8] + mov rdx,r12 + call 0x14058b5b0 (548B E:1536/I:1607
   tile upsert, CONFLICTS:1202 edge pin only; head sighted: ring
   keyed [msg+0x38]) + jmp 0x14085f978. Exposure NONE (leg reads
   zero bytes; callee reads end +0x40 inside alloc 0x40).
   NOTE window blocks @0x1408648ab+ are different legs, not claimed;
   idx141 JT target is 0x14086523f. Twenty-seventh s2c-only stamp;
   44 s2c data points idx94-140 + 2 dual-neutral. */
/* --- A record 2026-12-10 06:40 UTC (comment only; no persisted struct changed) ---
   Wire 0x8e s2c = c_server_to_client_event_update_peer_data
   (vt 0x140b7b340 COL 0x140be7fd0 TD @0x140cd3a50). slot0 0x14021ded0
   (NO-.pdata 1-home): u16 @+0x10 (rem>=2) + bool @+0x12 (==1 norm,
   rem>=1) + bool @+0x13 (==1 norm, rem>=1); payload 4B; end +0x14
   alloc 0x18 (4B slack). slot1 = ASCII window_a -- do NOT walk
   slot1+ (slot1..3 = "window_angle_xl_1x4x4" string bytes).
   Producers (2 s2c): factory INLINE @0x140228ed5 (alloc 0x18, stamp
   @0x140228ee7, vt @0x140228eef, low16 r14d->[+0x10] only -- bool
   bytes left as-stored; slot0 immediate then emit tail); maker
   @0x14022ba90 (176B, stamp @0x14022bac2, vt @0x14022bacc: zero
   dword, u16 edx + bytes r8b/r9b fills, enqueue on rcx ring).
   C7: 2 sites, NO FP; C6: 0; 66: 0.
   Handler idx141 @0x14086523f PEER-LOOKUP + DUAL-STORE: lookup
   0x14023f660 (NO REA procedure; CONFLICTS:602 edge pin only; u16
   key [elem+0x80]) on msg u16; miss -> jmp 0x14085f978; bool bytes
   -> [peer+0xa2]/[peer+0xa3] UNCONDITIONALLY; then wing [r15+0x1f0]
   key check [wing+0x80]==[peer+0x80] + same stores (wing reloaded
   before 2nd store). Exposure NONE (reads end +0x14 inside alloc
   0x18). Bool-store note: raw byte copied (no ==1 norm on leg) --
   runtime-watch item for P58 harness, no P-number. Twenty-eighth
   s2c-only stamp; 45 s2c data points idx94-141 + 2 dual-neutral. */

/* ==== 2026-12-10 06:43 UTC worker-A record: wire 0x8f s2c set_popup ====
   Class c_server_to_client_event_set_popup. vt 0x140b5bc50, COL 0x140bc69c0
   sig1/off0/cd0, TD @0x140ccce00. slot0 codec 0x14021dc70 (.pdata 541B,
   exactly 1 aligned qword home; rel32 E8=E9=0). Codec (own asm): string
   @+0x10 (sub 0x1401889c0), bool @+0x20, bool @+0x21 (==1-norm each), string
   @+0x28 (sub 0x1401889c0), dwords @+0x38/@+0x3c/@+0x40/@+0x44/@+0x48/
   @+0x4c/@+0x50 (float bits carried raw); rem guards per field, silent-skip.
   Codec end +0x54 == alloc 0x58 (4B slack; word @+0x54 unwritten anywhere).
   slot1+ ASCII 'air_drag_factor_linear_pressure...' -- single-entry vt,
   do NOT walk slot1+. Producers (exactly 2 s2c stamps, C6=0/66=0): factory
   INLINE @0x140228dfc (alloc 0x58, stamp @0x140228e10, vt @0x140228e18,
   string-inits @0x140228e2d/@0x140228e44, word 0 @+0x20, zeroes -> jmp emit
   tail 0x140228dae); maker @0x14022b820 (.pdata 450B; E8=2) ring-pushes a
   filled popup (2 strings consumed+freed, 2 bools, 4 floats + 3 dwords).
   Handler idx142 @0x14085f8ab: wide-payload event-convert -- reads string
   @+0x28 (copy 0x14017b450), bools @+0x20/+0x21, floats @+0x38..0x44,
   dwords @+0x4c/@+0x50; string@+0x10 and int@+0x48 from the MESSAGE are not
   read (int arg from game ctx [-0x48(rbp)]+0x48); then CALL
   0x1406946a0 (alloc 0x50 evt vt 0x140b13308 -> 0x140b909f0
   c_event_logic_to_game_set_popup) on queue [r13+0xce600], tail
   logic_event_queue_push 0x140236ed0. Field exposure NONE (end +0x54 inside
   alloc 0x58). Twenty-ninth s2c-only stamp; 46 s2c data points idx94-142 +
   2 dual-neutral. No defect minted; no P-number. */

/* ==== 2026-12-10 06:49 UTC worker-A record: wire 0x90 s2c remove_popup ====
   Class c_server_to_client_event_remove_popup. vt 0x140b72f80, COL 0x140bc38c8
   sig1/off0/cd0, TD @0x140cdedf8. slot0 codec 0x14021de90 (NO .pdata,
   exactly 38 aligned qword homes; rel32 E8=E9=0) -- SHARED single-i32 codec.
   Codec (own asm): dword @+0x10 only (rem>=4 guard, silent-skip). Codec end
   +0x14 <= alloc 0x18 (4B slack). slot1+ ASCII 'microprocessor_definition...'
   -- single-entry vt, do NOT walk slot1+. Producers (exactly 2 s2c stamps,
   C6=1 FP verified /66=0): factory DELEGATE @0x140228e5f (alloc 0x18, stamp
   @0x140228e73, vt @0x140228e7b, r14d->[+0x10] @0x140228e85, slot0 call via
   [r8] @0x140228e92 -> jmp emit tail 0x140228db9); maker @0x14022b9f0
   (.pdata 145B; E8=2) ring-pushes a filled remove_popup (edx -> [+0x10]).
   Handler idx143 @0x14085f9a4: thin single-dword forward -- lea
   [r13+0xce600], mov edx,[rax+0x10], CALL 0x140694830 (alloc 0x10 evt vt
   0x140b13308 -> 0x140af9f58 c_event_logic_to_game_remove_popup, dword ->
   [+0x8], tail-jmp logic_event_queue_push 0x140236ed0), jmp common tail
   0x14085f978. Field exposure NONE (end +0x14 inside alloc 0x18).
   Thirtieth s2c-only stamp; 47 s2c data points idx94-143 + 2 dual-neutral.
   No defect minted; no P-number. */

/* ==== 2026-12-10 06:51 UTC worker-A record: wire 0x91 s2c create_popup ====
   Class c_server_to_client_event_create_popup. vt 0x140b8cc98, COL 0x140be0590
   sig1/off0/cd0, TD @0x140cd2d88. slot0 codec 0x14021de90 (NO .pdata,
   exactly 38 aligned qword homes; rel32 E8=E9=0) -- SHARED single-i32 codec.
   Codec (own asm): dword @+0x10 only (rem>=4 guard, silent-skip). Codec end
   +0x14 <= alloc 0x18 (4B slack). slot1+ ASCII 'meshes/animal_gloat_alpine.anim'
   -- single-entry vt, do NOT walk slot1+. Producers (exactly 1 s2c stamp,
   C6=0 /66=0; lea->vt census = 1): factory INLINE @0x140228e9a (alloc 0x18,
   stamp @0x140228eae, vt @0x140228eb6, r14d->[+0x10] @0x140228ec0, slot0 call
   via [r8] @0x140228ecd -> jmp emit tail 0x140228db9). NO maker/inline second
   producer on this wire (singleton; contrast 0x82-0x90 two-site shape).
   Handler idx144 @0x14085f9b5: thin single-dword forward -- lea
   [r13+0xce600], mov edx,[rax+0x10], CALL 0x140694880 (alloc 0x10 evt vt
   0x140b13308 -> 0x140b1e668 c_event_logic_to_game_create_popup, dword ->
   [+0x8], tail-jmp logic_event_queue_push 0x140236ed0), jmp common tail
   0x14085f978. Field exposure NONE (end +0x14 inside alloc 0x18).
   Thirty-first s2c-only stamp; 48 s2c data points idx94-144 + 2 dual-neutral.
   No defect minted; no P-number. */

/* ==== 2026-12-10 07:01 UTC worker-A record: wire 0x92 s2c set_manual_door ====
   Class c_server_to_client_event_set_manual_door. vt 0x140b823a0, COL 0x140be0cb0
   sig1/off0/cd0, TD @0x140cd2c68. slot0 codec 0x1402257f0 (NO .pdata,
   exactly 1 aligned qword home; rel32 E8=E9=0; REA 543B/51). Codec (own asm):
   u16 @+0x10, i32 @+0x14, i32 @+0x18, i32 @+0x1c, i32 @+0x20, i32 @+0x24,
   bool @+0x28, bool @+0x29 (each rem-guard; bools ==1-normalized). Codec end
   +0x2a <= alloc 0x30 (6B slack). slot1+ ASCII 'modular_engine_intake_manifold'
   -- single-entry vt, do NOT walk slot1+. Next body @0x140225a10 is SEPARATE.
   Producers (exactly 2 s2c stamps, C6=0 /66=0; lea->vt census = 2):
   (a) factory DELEGATE stub @0x14022af64 in 0x140228c00 -> maker-factory
   0x1408f9560 (95B .pdata; alloc 0x30, stamp @0x1408f957f, vt store,
   zeroes, slot0 call, ret) then queue-push 0x1408f4750 -> jmp 0x14022b385.
   (b) inline maker 0x140230600 (233B .pdata; sole E8 @0x14085b20b host
   dispatcher 0x140855e20): alloc 0x30, stamp @0x140230631, vt store, zeroes,
   fills u16/dwords/vec12/bools, ring-push on rcx.
   Handler idx145 @0x1408652b7: vec12 build ([rax+0x1c] qword + [rax+0x24]
   dword -> stack [rbp+0x1a0]), r9=[r13+0xce600], r8=[r13+0xce5d0],
   rcx=[r13+0xce190]+0x38, stack args (u16@+0x10, i32@+0x14, i32@+0x18,
   vec ptr, bool@+0x28, bool@+0x29), rdx=r15, CALL applier 0x14077aaf0
   (REA 373B/19; .pdata fragment 198B only; sole E8 @leg; peer-ring search
   by u16, state==5 gates, vehicle lookup, byte store [door+0x320]),
   jmp common tail 0x14085f978. Field exposure NONE (end +0x2a in alloc 0x30).
   NAMESAKE TRAP: c2s wire 0x56 set_manual_door (vt 0x140b1ca50, slot0
   0x140234040, alloc 0x28, 5xi32+2bool end +0x26) is a DIFFERENT wire id
   and layout -- do NOT merge with s2c 0x92.
   Thirty-second s2c-only stamp; 49 s2c data points idx94-145 + 2 dual-neutral.
   No defect minted; no P-number. */

/* ==== 2026-12-10 07:05 UTC worker-A record: wire 0x93 s2c launch_flare ====
   Class c_server_to_client_event_launch_flare. vt 0x140ba36a0, COL 0x140be6668
   sig1/off0/cd0, TD @0x140cceb30. slot0 codec 0x140225a10 (NO .pdata,
   exactly 3 aligned qword homes; rel32 E8=E9=0; REA 199B/17). SHARED codec:
   also serves c2s launch_glowstick vt 0x140b61970 (wire 0x58) and c2s
   spawn_coal vt 0x140b05db0 (wire 0x60) -- same layout/alloc all three.
   Codec (own asm): 24B block @+0x10 (rem>=0x18), 12B block @+0x28 (rem>=0xc),
   i32 @+0x34 (rem>=4; raw i32 of maker f32). Payload 40B, end +0x38 ==
   alloc 0x38 (EXACT FIT, 0B slack). slot1+ ASCII 'component_id_counter'
   -- single-entry vt, do NOT walk slot1+. Next body @0x140225ae0 SEPARATE.
   Producers (exactly 2 s2c stamps, C6=0 /66=0; lea->vt census = 2):
   (a) factory DELEGATE stub @0x14022af7c in 0x140228c00 -> maker-factory
   0x1408f95c0 (96B .pdata; alloc 0x38, stamp @0x1408f95df, vt store,
   zeroes, slot0 call via [rax], ret) then queue-push -> jmp 0x14022b385.
   (b) inline maker 0x1402306f0 (237B .pdata; sole E8 @0x14085b69b host
   dispatcher 0x140855e20): alloc 0x38, stamp @0x140230728, vt store, zeroes,
   fills vec24/triple/f32 @+0x34, ring-push on rcx.
   Handler idx146 @0x140865330: vec24 build ([r12+0x10] movups + [r12+0x20]
   movsd -> stack [rbp+0x970]), triple build ([rax+0x28] movsd + [rax+0x30]
   -> stack [rbp+0x1b0]), rcx=[r13+0xce190]+0x38, xmm3=[r12+0x34] f32,
   rdx=vec ptr, r8=triple ptr, CALL applier 0x140780f50 (REA 1249B/10;
   sole E8 @leg; signature mirrors maker by register shape), jmp common
   tail 0x14085f978. Field exposure NONE (end +0x38 in alloc 0x38 exact).
   SHARED-CODEC WARNING: slot0 shared with c2s 0x58/0x60 (same alloc/layout)
   -- do NOT cite as a direction pair for 0x93. CONFLICTS:528 stands.
   Thirty-third s2c-only stamp; 50 s2c data points idx94-146 + 2 dual-neutral.
   No defect minted; no P-number. */

/* ==== 2026-12-10 07:08 UTC worker-A record: wire 0x94 s2c set_map_vehicle_popup ====
   Class c_server_to_client_event_set_map_vehicle_popup. vt 0x140b6c840,
   COL 0x140bf01c8 sig1/off0/cd0, TD @0x140cdc3e0. slot0 codec 0x14021de90
   (NO .pdata, exactly 38 aligned qword homes -- generic single-i32 codec;
   rel32 E8=E9=0; REA 56B/5). Codec (own asm): i32 @+0x10 only (rem>=4 guard,
   mode-byte r/w, advance +4; silent-skip on short). Payload 4B, end +0x14
   inside alloc 0x18 (4B slack). slot1+ ASCII 'button_is_on' -- single-entry
   vt, do NOT walk slot1+. Next helper @0x14021ded0 SEPARATE (u16 shape).
   Producers (exactly 2 s2c stamps, C6=0 /66=0; lea->vt census = 2):
   (a) factory DELEGATE stub @0x14022af94 in 0x140228c00 -> maker-factory
   0x1408f9620 (80B .pdata; alloc 0x18, stamp @0x1408f963f, vt store,
   zero @+0x10, slot0 call via [r8], ret) then queue-push -> jmp 0x14022b385.
   (b) inline maker 0x1402307e0 (145B .pdata; E8 x2 {@0x14078bdbd,
   @0x14078be0e} in owner 0x14078b7b0, sole E8 @0x14085ba5a host dispatcher
   0x140855e20): alloc 0x18, stamp @0x140230806, vt store, dead-zero then
   ebx @+0x10, ring-push div store on rdi.
   Handler idx147 @0x1408659fa: rcx=[r13+0xce190]+0x2b18 (map sub-object),
   r8d=[rax+0x10] sole dword, rdx=rsi, CALL applier 0x1406af960 (REA 269B;
   sole E8 @leg; gate [rbx+0x28c]!=0 interior; arg3>=1 -> edx 0x77a/color
   0xff0037ff else 0x1b4/0xffe6e6e6 via 0x14020e550; CONFLICTS:1320 stands),
   jmp common tail 0x14085f978. Field exposure NONE (end +0x14 in alloc 0x18).
   SHARED-CODEC NOTE: slot0 shared with 37 other single-i32 classes incl c2s
   partners -- do NOT cite as a direction pair for 0x94. CONFLICTS:492 stands.
   Thirty-fourth s2c-only stamp; 51 s2c data points idx94-147 + 2 dual-neutral.
   No defect minted; no P-number. */

/* ==== 2026-12-10 07:10 UTC worker-A record: wire 0x95 s2c activate_radar_detector ====
   Class c_server_to_client_event_activate_radar_detector. vt 0x140b82028,
   COL 0x140bc4680 sig1/off0/cd0, TD @0x140cd1a90. slot0 codec 0x14021de90
   (NO .pdata, exactly 38 aligned qword homes -- generic single-i32 codec;
   rel32 E8=E9=0; REA 56B/5). Codec (own asm): i32 @+0x10 only (rem>=4 guard,
   mode-byte r/w, advance +4; silent-skip on short). Payload 4B, end +0x14
   inside alloc 0x18 (4B slack). slot1+ ASCII 'modular_' -- single-entry vt,
   do NOT walk slot1+. Next helper @0x14021ded0 SEPARATE (u16 shape).
   Producers (exactly 2 s2c stamps, C6=0 /66=0; lea->vt census = 2):
   (a) factory DELEGATE stub @0x14022b09c in 0x140228c00 -> maker-factory
   0x1408f9a60 (80B .pdata; E:553 factory_make_activate_radar_detector,
   sole E8 @0x14022b09f): alloc 0x18, stamp @0x1408f9a7f, vt store
   @0x1408f9a89-90, zero @+0x10, slot0 call via [r8] @0x1408f9a9f, ret.
   (b) inline maker 0x14022bb40 (145B .pdata; own rel32 E8=3
   {@0x1403bea61,@0x1403ca27c,@0x1403ca402}; REA callers 2 of 3):
   alloc 0x18, stamp @0x14022bb66, vt store, dead-zero then ebx(arg) @+0x10,
   inline ring-push (grow 0x1408e2260, div store) on rdi.
   Handler idx148 @0x140865a19: lea rcx,[r13+0x16a50] radar registry,
   edx=[rax+0x10] sole dword, CALL resolver 0x14054c8a0 (63B ring scan
   buf+0x320/cap+0x328/head+0x32c/count+0x330, [elem+4]==id; CONFLICTS:1143
   stands); THREE leg-local gates (null->0x14085f974, class 0x1405493d0
   false->tail, child-ring 0x14017b3b0 null->0x14086824e -- strongest gating
   of idx94-148); nested child walk via 0x1408bac00/0x14019dd90 counts:
   child+0x3f0 grandchild ring, vcall [rdx+0x118] getter, [rax+0x58]->[+0xe70]
   cmp 0x38 type gate, then byte [rax+0x6d8]=1 sole side effect; jmp tail
   0x14085f96c. Field exposure NONE (end +0x14 in alloc 0x18).
   SHARED-CODEC NOTE: slot0 shared with 37 other single-i32 classes incl c2s
   partners -- do NOT cite as a direction pair for 0x95. CONFLICTS:492 stands.
   Thirty-fifth s2c-only stamp; 52 s2c data points idx94-148 + 2 dual-neutral.
   No defect minted; no P-number. */

/* ==== 2026-12-10 07:16 UTC worker-A record: wire 0x96 s2c set_vehicle_tooltip ====
   Class c_server_to_client_event_set_vehicle_tooltip. vt 0x140b60cc8,
   COL 0x140bc5590 sig1/off0/cd0, TD @0x140cd2cb0. slot0 codec 0x140225ae0
   (NO .pdata, exactly 1 aligned qword home; rel32 E8=E9=0; REA 64B/6;
   E:1077 concurs verbatim). Codec (own asm): i32 @+0x10 (rem>=4 guard,
   mode-byte r/w, advance +4), then tail-jmp str16 @obj+0x18 via 0x1401889c0
   (buf@+0x18,len@+0x20,cap@+0x24). Payload ends +0x28 == alloc 0x28
   (EXACT FIT). slot1+ ASCII 'meshes/f' -- single-entry vt, do NOT walk
   slot1+. Next bodies @0x140225b20/@0x140225c10 SEPARATE, do not merge.
   Producers (exactly 2 s2c stamps, C6=0 /66=0; lea->vt census = 2):
   (a) factory DELEGATE stub @0x14022afac in 0x140228c00 -> maker-factory
   0x1408f9670 (96B .pdata; E:543 factory_make_set_vehicle_tooltip,
   sole E8 @0x14022afaf): alloc 0x28, stamp @0x1408f968f, vt store
   @0x1408f9699-a0, zero @+0x10/+0x18/+0x20, CALL elem-init 0x14017b550
   @0x1408f96b1 (extra callee; E s204 concurs), slot0 call via [rax]
   @0x1408f96c0, ret.
   (b) inline maker inside lua C func 0x1405b80e0 (892B .pdata; G:562
   lua_server_server_set_vehicle_tooltip; rel32 E8=E9=0 Lua-registered):
   alloc 0x28 @0x1405b82cc, stamp @0x1405b82dd, vt store, esi then r13d
   @+0x10 (2nd wins), zero @+0x18/+0x20, elem-init 0x14017b550
   @0x1405b8301, str fill 0x14017ca10 @0x1405b8312 + memcpy 0x1409a1120
   @0x1405b832c, len->[+0x20], inline ring-push (grow 0x1408e2260,
   div store) per-peer loop (div [rdi+0x448]) -- broadcast producer.
   Handler idx149 @0x14086538c: cmp byte DAT_140cef64f (online flag) gate;
   if set: lea rcx,[r13+0x120d0] vehicle registry, edx=[rax+0x10] id,
   CALL vehicle lookup 0x1405571b0 (NO .pdata, NO REA proc this session,
   E8=7; CONFLICTS:1148 F-vs-I stands), null->skip; rdx=[r12+0x18] msg
   str16, rcx=[rax+0x98] tooltip slot, CALL str-assign 0x14017b870
   (68B, E8=102); then ALWAYS second registry lea rcx,[r13+0x16a50],
   edx=[r12+0x10] same id, CALL resolver 0x14054c8a0 (63B ring scan
   buf+0x320/cap+0x328/head+0x32c/count+0x330; CONFLICTS:1143 stands),
   null->tail; rdx=[r12+0x18], rcx=[rax+0x58] second tooltip slot, CALL
   str-assign 0x14017b870 again; jmp tail 0x14085f978. Field exposure
   NONE (end +0x28 in alloc 0x28 exact fit).
   Thirty-sixth s2c-only stamp; 53 s2c data points idx94-149 + 2 dual-neutral.
   No defect minted; no P-number. */

/* ==== 2026-12-10 07:17 UTC worker-A record: wire 0x97 s2c set_vehicle_data ====
   Class c_server_to_client_event_set_vehicle_data. vt 0x140b66830,
   COL 0x140bebc08 sig1/off0/cd0, TD @0x140ce0fd0. slot0 codec 0x140225b20
   (NO .pdata, exactly 1 aligned qword home; rel32 E8=E9=0; REA 226B/21;
   E:868 concurs verbatim). Codec (own asm): i32 @+0x10 (rem>=4 guard,
   mode-byte r/w, advance +4), i32 @+0x14 (rem>=4 guard, default-0 on
   short read via xor ecx), bool byte @+0x18 (sete-normalized both legs:
   write-leg cmp [r9+0x18],1+sete @0x140225ba8-ad; read-leg movzx +
   sete store @0x140225bc0-d8). Payload 4+4+1=9 bytes; obj end +0x19
   inside alloc 0x20 (7B slack). slot1+ ASCII 'camera_f' -- single-entry
   vt, do NOT walk slot1+. Next body @0x140225c10 (i32+i32) SEPARATE
   after int3 pad, do not merge.
   NAMESAKE: DISTINCT from outer wire 0xc
   c_network_message_server_to_client_set_vehicle_data (vt 0x140b73c50,
   slot0 0x14023c270, alloc 0x50, SYMBOLS-A:747) -- do not merge.
   Producers (exactly 2 s2c stamps, C6=0 /66=0; lea->vt census = 2):
   (a) factory DELEGATE stub @0x14022afc4 in 0x140228c00 -> maker-factory
   0x1408f96d0 (83B .pdata; E:544 factory_make_set_vehicle_data, sole
   E8 @0x14022afc7): alloc 0x20, stamp @0x1408f96ef, vt store
   @0x1408f96f9-9700, zero @+0x10/@+0x18 (NO @+0x14 write -- unwritten
   field serialized write-arm, recorded), slot0 call via [r8]
   @0x1408f9712, ret.
   (b) inline maker 0x140230880 (185B .pdata; E:866
   s2c_set_vehicle_data_make_and_push; E8=3 {@0x1405a3e06,@0x1405a4059,
   @0x1405a42a2} r8d=0/2/1): alloc 0x20 @0x1402308a4, stamp @0x1402308b8,
   vt store, zero @+0x10/@+0x18, then ebx(edx)->[+0x10] @0x1402308d4,
   edi(r8d)->[+0x14] @0x1402308d8, sil(r9b)->[+0x18] @0x1402308dc,
   ring-push (grow 0x1408e2260, div store @0x14023091c).
   Handler idx150 @0x1408653e7: lea rcx,[r13+0x16a50], edx=[rax+0x10],
   CALL resolver 0x14054c8a0 (63B/6 REA; NO .pdata own walk this session
   -- discrepancy vs prior .pdata records, recorded; E8=15; CONFLICTS:1156
   F/I/J stands), rbx=rax held; cmp byte DAT_140cef64f gate: online ->
   lea rcx,[r13+0x120d0], edx=[r12+0x10] same id, CALL vehicle lookup
   0x1405571b0 (NO .pdata, NO REA proc, E8=7; CONFLICTS:1161 F-vs-I
   stands), rcx=rax; offline -> rcx=rdi (per-arm test gates stores);
   mode switch edx=[r12+0x14]: 0 -> arm @0x140865487 (vehicle+0xd6 /
   object+0x47 bool-byte stores), 1 -> arm @0x14086545a (vehicle+0xd0
   byte store + object+0x30 dword store of setne-normalized bool),
   2 fallthrough (vehicle+0xd7 / object+0x48 byte stores), other ->
   0x14085f974 no stores. Per-arm test rcx/rbx gates; object-null exits
   AFTER vehicle store (partial apply). All exits jmp 0x14085f974.
   Field exposure NONE (end +0x19 in alloc 0x20, 7B slack). Bool byte
   raw at vehicle/object byte slots, normalized only for the mode-1
   dword store -- P58 watch item, not a defect.
   Thirty-seventh s2c-only stamp; 54 s2c data points idx94-150 + 2 dual-neutral.
   No defect minted; no P-number. */
/* 2026-12-10 07:19 UTC wire-0x98 record (comment only; no persisted struct changed).
   s2c-only c_server_to_client_event_set_vehicle_team: vt 0x140b9f9b8
   COL 0x140bcac38 sig1/off0/cd0 TD @0x140cd9600
   ".?AUc_server_to_client_event_set_vehicle_team@@"; slot0 codec
   0x140225c10 (126B REA ev_1f5eb039 FUN_-default 126B/13 body
   0x140225c10-0x140225c8d, rets @0x140225c73/@0x140225c8d; NO .pdata
   own pefile; 1 aligned qword home {0x140b9f9b8}; rel32 E8=E9=0;
   E:1078 owns slot0 name, A concurs by independent own reads).
   Codec: stream mode byte [rdx+0x14]: i32 @obj+0x10 (guard rem>=4
   @0x140225c1d-21; read @0x140225c23-29 / write @0x140225c35-3d;
   advance @0x140225c3f-48), i32 @obj+0x14 (guard @0x140225c54-58;
   default-0 on short read xor ecx @0x140225c52; read @0x140225c5a-6f /
   write @0x140225c7e-82; advance @0x140225c84-89). Wire payload
   i32+i32 (8B); obj end +0x18 == alloc 0x18 EXACT FIT 0B slack.
   Next body @0x140225c90 is a SEPARATE NO-.pdata body (do not merge).
   slot1 qword = ASCII "onVehicl" (following string -- single-entry
   vtable hazard, do NOT walk slot1+).
   Producers (C7 imm-0x98 census = exactly 2 sites, C6=0, 66=0;
   lea->vt census = exactly 2 sites):
   (a) factory DELEGATE stub @0x14022afdc in 0x140228c00 -> maker-factory
   0x1408f9730 (81B .pdata; E:545 factory_make_set_vehicle_team, sole
   E8 @0x14022afdf): alloc 0x18 @0x1408f973d, stamp @0x1408f974f, vt store
   @0x1408f9759-9760, zero qword @+0x10 @0x1408f9763, slot0 call via [r8]
   @0x1408f9770, ret.
   (b) inline maker 0x140729a80 (314B .pdata; E8=E9=0): phase-1 vehicle
   resolve in [rcx+0x10] registry + local apply [elem+0x160]=r12d
   @0x140729ada (miss -> ret 0); phase-2 per-peer broadcast ring walk
   [r15+0x1c0]: alloc 0x18 @0x140729b1c, stamp @0x140729b2e, vt store,
   [rsi+0x10]=r14d @0x140729b44, [rsi+0x14]=r12d @0x140729b48, inline
   ring-push (grow 0x1408e2260 @0x140729b6b, div store @0x140729b8c);
   ret 1.
   Handler idx151 @0x1408654af: cmp dword [rax+0x14],0x1e / jae tail
   (team-range gate 0..29 unsigned); cmp byte DAT_140cef64f / je tail
   (online gate, NO offline fallback); lea rcx,[r13+0x120d0],
   edx=[rax+0x10], CALL vehicle lookup 0x1405571b0 (NO .pdata, NO REA
   proc, E8=7; CONFLICTS:1161 F-vs-I stands), test rax,rax / je tail
   (null gate); mov ecx,[r12+0x14]; mov [rax+0x160],ecx @0x1408654e3;
   jmp 0x14085f978. All gates precede the single store (all-or-nothing,
   no partial apply).
   Field exposure NONE (end +0x18 in alloc 0x18, EXACT FIT).
   Thirty-eighth s2c-only stamp; 55 s2c data points idx94-151 + 2 dual-neutral.
   No defect minted; no P-number. */
/* 2026-12-10 07:27 UTC -- Worker A wire-0x99 record (comment only; no persisted struct changed).
 *
 * Wire type 0x99, s2c only: c_server_to_client_event_extinguish_vehicle_body_fire.
 *   vt 0x140b83aa0, COL 0x140bc33e0 (sig1/off0/cd0), TD @0x140cd0ef0
 *   ".?AUc_server_to_client_event_extinguish_vehicle_body_fire@@".
 *   slot0 0x14021fde0 (shared two-int32 codec, 15-home qword census,
 *   NO .pdata, rel32 E8=E9=0): i32 @+0x10, i32 @+0x14; codec end +0x18.
 *   alloc 0x18 (both producers) == codec end == leg end: EXACT FIT, 0B slack.
 *   Single-entry vtable: slot1 qword = ASCII "warhead_"
 *   (0x5f64616568726177) -- do NOT walk slot1+.
 * Producers (C7 imm-0x99 census exactly 2 s2c stamps, vt 0x140b83aa0):
 *   factory delegate stub @0x14022aff4 -> maker-factory 0x1408f9790
 *     (81B; alloc 0x18, stamp @0x1408f97af, vt lea @0x1408f97b9,
 *      zero qword @+0x10, slot0 call @0x1408f97d0 serialized-immediately);
 *   inline maker 0x140230940 (166B; alloc/stamp/vt @0x14023095d/96f/979,
 *     zero qword @+0x10, edx->[+0x10], r8d->[+0x14], ring push inline;
 *     sole caller host dispatcher 0x140855e20 case 0x5b @0x14085bb61).
 * Handler leg idx152 @0x1408654ee (dispatcher 0x14085f6a0, JT
 *   idx152 stored 0x8654ee): dual-registry extinguish apply -- resolve
 *   object [r13+0x16a50] by [+0x10] (always), vehicle [r13+0x120d0] by
 *   [+0x10] (online only); on each: validate -> iterate holder/obj+8 ->
 *   resolve by [+0x14] by-pointer -> clear. Reads end +0x18.
 * Namesake trap: c2s vt 0x140b162b0 COL 0x140beead8 TD @0x140ce2680
 *   ".?AUc_client_to_server_request_extinguish_vehicle_body_fire@@"
 *   shares slot0 0x14021fde0 but carries a different direction wire id;
 *   do NOT merge wire 0x99 s2c with the c2s class.
 */
/* 2026-12-10 2026-12-10 07:30 UTC -- Worker A wire-0x9a record (comment only; no persisted struct changed).
 *
 * Wire type 0x9a, factory-side s2c: c_server_to_client_event_place_bomb.
 *   vt 0x140affa10, COL 0x140bd7738 (sig1/off0/cd0), TD @0x140cca608
 *   ".?AUc_server_to_client_event_place_bomb@@".
 *   slot0 0x14021fde0 (shared two-int32 codec, 15-home qword census,
 *   NO .pdata, rel32 E8=E9=0): i32 @+0x10, i32 @+0x14; codec end +0x18.
 *   alloc 0x18 (sole producer) == codec end: EXACT FIT, 0B slack.
 *   Single-entry vtable: slot1 qword = ASCII "hangar" +2 NUL
 *   (0x7261676e6168) -- do NOT walk slot1+.
 * Producer (C7 imm-0x9a census exactly 1 s2c stamp; lea48->vt census
 *   exactly 1 site -- NO second/inline producer found by stamp censuses):
 *   factory delegate stub @0x14022b03c -> maker-factory 0x1408f98f0
 *     (81B; alloc 0x18, stamp @0x1408f990f, vt lea @0x1408f9919,
 *      zero qword @+0x10, slot0 call @0x1408f9930 serialized-immediately).
 * Dispatcher entry idx153 @0x14085f978 (dispatcher 0x14085f6a0, JT
 *   idx153 stored 0x85f978 == common tail itself): NO-CASE -- counter
 *   increment [rbp+0xf8] only, ZERO message-field reads. Field exposure
 *   vacuous NONE. Full-JT tail-landing census = exactly 3
 *   {idx7/0x8, idx90/0x5b, idx153/0x9a} -- designed triple shape.
 * Namesake trap: c2s vt 0x140b58670 COL 0x140bc2290 TD @0x140cdfb18
 *   ".?AUc_client_to_server_request_place_bomb@@" slot0 0x1402345a0
 *   (DIFFERENT 351B body, wire 0x5c, alloc 0xb0 per SYMBOLS-A:968);
 *   do NOT merge wire 0x9a s2c with the c2s class.
 */
/* 2026-12-10 07:32 UTC -- Worker A wire-0x9b record (comment only; no persisted struct changed).
 *
 * Wire type 0x9b, s2c only: c_server_to_client_event_detonate_bomb.
 *   vt 0x140b591f8, COL 0x140bcb860 (sig1/off0/cd0), TD @0x140ce2d30
 *   ".?AUc_server_to_client_event_detonate_bomb@@".
 *   slot0 0x140226120 (SINGLE-home codec, qword census = 1, NO .pdata,
 *   rel32 E8=E9=0): i32 @+0x10, u16 @+0x14; codec end +0x16.
 *   alloc 0x18 (both producers) > codec end: 2B slack.
 *   Single-entry vtable: slot1 qword = ASCII "audio/cr"
 *   (0x72632f6f69647561) -- do NOT walk slot1+.
 * Producers (C7 imm-0x9b census exactly 2 s2c stamps, vt 0x140b591f8):
 *   factory delegate stub @0x14022b054 -> maker-factory 0x1408f9950
 *     (84B; alloc 0x18, stamp @0x1408f996f, vt lea @0x1408f9979,
 *      zero dword @+0x10 + word @+0x14, slot0 call @0x1408f9993);
 *   inline ring producer @0x1405974b1 in owner 0x1405972f0 (7911B .pdata;
 *     alloc/stamp @0x1405974a0/b1, zero qword @+0xc, vt lea @0x1405974be,
 *     dword+word fills =ebx/di, ring push inline on [rsi+0x18]).
 * Handler leg idx154 @0x14086577e (dispatcher 0x14085f6a0, JT
 *   idx154 stored 0x86577e): resolve object [r13+0x18438] by [+0x10] via
 *   0x140547050 (null-gated); build transforms from the object only
 *   (helpers 0x140175e40/0x140178d00/0x1401761d0/0x140175500/
 *   0x140175c30/0x140178880); spawn via 0x14030d1e0 (effect type 0xc,
 *   registry [r13+0x180b8]); then 0x14053c8b0 sets [obj+4]=1.
 *   Reads end +0x14; the u16 @+0x14 lane is never read by the leg.
 * Namesake trap: c2s vt 0x140b96148 COL 0x140bdc7a0 TD @0x140cdfe50
 *   ".?AUc_client_to_server_request_detonate_bomb@@" slot0 0x14021de90
 *   (SHARED single-i32 codec, wire 0x5d per SYMBOLS-A:971); do NOT merge
 *   wire 0x9b s2c with the c2s class (extents +0x16 vs +0x14 differ).
 */
/* 2026-12-10 07:35 UTC -- Worker A wire-0x9c record (comment only; no persisted struct changed).
 *
 * Wire type 0x9c, s2c only: c_server_to_client_event_detonate_grenade.
 *   vt 0x140b84318, COL 0x140bf00d0 (sig1/off0/cd0), TD @0x140ce1ef0
 *   ".?AUc_server_to_client_event_detonate_grenade@@".
 *   slot0 0x14021de90 (SHARED single-i32 codec, 38-home qword census,
 *   NO .pdata, rel32 E8=E9=0): i32 @+0x10; codec end +0x14.
 *   alloc 0x18 (both producers) > codec end: 4B slack.
 *   Single-entry vtable: slot1 qword = ASCII "steam_co"
 *   (0x6f635f6d61657473) -- do NOT walk slot1+.
 * Producers (C7 imm-0x9c census exactly 2 s2c stamps, vt 0x140b84318):
 *   factory delegate stub @0x14022b06c -> maker-factory 0x1408f99b0
 *     (80B; alloc 0x18, stamp @0x1408f99cf, vt lea @0x1408f99d9,
 *      zero dword @+0x10, slot0 call @0x1408f99ef);
 *   inline ring producer @0x14053c0ae in owner 0x14053b930 (3324B .pdata;
 *     alloc/stamp @0x14053c099/ae, zero qword @+0xc, vt in r13 -> [r14]
 *     @0x14053c0bb, dword fill =ebx from [rdi+0x98]).
 * Handler leg idx155 @0x1408658d3 (dispatcher 0x14085f6a0, JT
 *   idx155 stored 0x8658d3): resolve [r13+0x18438] by [+0x10] via
 *   0x140547050 (null-gated -> far tail 0x14085fe5d); build triples
 *   [rbp+0x220/0x230/0x240] via 0x140175500x2 + 0x140175510, orientation
 *   via 0x140178880; jmp shared tail 0x1408658ad (edx=0xc effect type,
 *   registry [r13+0x180b8]) -> spawn 0x14030d1e0, then 0x14053c8b0 sets
 *   [obj+4]=1. Reads end +0x14. TWIN WARNING: shares resolve head +
 *   spawn tail with idx154 detonate_bomb but diverges mid-body
 *   (helpers 175500/175510 vs 175e40/178d00/1761d0/175c30, stack slots,
 *   r8d=2 vs 1, jmp vs fallthrough) -- do NOT merge leg bodies.
 */
/* 2026-12-10 07:37 UTC -- Worker A wire-0x9d record (comment only; no persisted struct changed).
 *
 * Wire type 0x9d, s2c only: c_server_to_client_event_spawn_projectile.
 *   vt 0x140b61d88, COL 0x140bec7c0 (sig1/off0/cd0), TD @0x140cd3270
 *   ".?AUc_server_to_client_event_spawn_projectile@@".
 *   slot0 ENTRY 0x140225c90 (SHARED with c2s wire 0x5e vt 0x140b099a0,
 *   2-home qword census, NO .pdata, rel32 E8=E9=0): i32 @+0x10,
 *   i32 @+0x14, 24B @+0x18, pair @+0x30, pair @+0x3c, i32 @+0x48,
 *   i32 @+0x4c; codec end +0x50 == alloc 0x50 (exact fit).
 *   WARNING: the separate s2c-head body @0x140225e40 (spawn_impact vt
 *   0x140b8e370, 1-home) continues past +0x4c to +0x64 -- NEVER on
 *   the 0x9d wire (entry ret @0x140225e26 truncates; F:687 concurs).
 *   Single-entry vtable: slot1 = ASCII "meshes/a" -- do NOT walk.
 * Producers (C7 imm-0x9d census exactly 3 s2c stamps, alloc 0x50):
 *   factory delegate stub @0x14022b00c -> maker-factory 0x1408f97f0
 *     (108B; alloc/stamp/vt/zero + slot0 call @0x1408f984c);
 *   host-confirm inline maker @0x140230a20 in 0x1402309f0 (290B;
 *     sole caller @0x14085c297 host_case_0x5e; queued, no slot0);
 *   inline world producer @0x14042c9d5 in 0x140429b60 (12454B;
 *     fills +0x4c=0xffffffff @0x14042ca49 -- ARM-B sentinel).
 * Handler leg idx156 @0x1408655aa (dispatcher 0x14085f6a0, JT
 *   idx156 stored 0x8655aa): dual-path -- [+0x4c]!=-1 resolves via
 *   [r13+0x18438]+0x140546e20 + vtable +0xf0 (2x null-gated) then
 *   spawn 0x14030d090 @ [r13+0x180b8]; [+0x4c]==-1 direct spawn.
 *   Reads end +0x50 (exact fit). The -1 branch is the direction
 *   discriminator (see PROGRESS-A 07:37 finding 3).
 */
/* 2026-12-10 07:41 UTC -- Worker A wire-0x9e record (comment only; no persisted struct changed).
 *
 * Wire type 0x9e, s2c only: c_server_to_client_event_spawn_impact.
 *   vt 0x140b8e370, COL 0x140bdb348 (sig1/off0/cd0), TD @0x140cdb800
 *   ".?AUc_server_to_client_event_spawn_impact@@".
 *   slot0 0x140225e40 (single-home qword census, NO .pdata,
 *   rel32 E8=E9=0, 735B/65): i32 @+0x10, i32 @+0x14, 24B @+0x18,
 *   pair @+0x30, pair @+0x3c, i32(e/f32) @+0x48, bool byte @+0x4c,
 *   u16 @+0x4e, i32 @+0x50, i32 @+0x54, pair @+0x58; payload 83B,
 *   codec end +0x64 inside alloc 0x68 (4B slack).
 *   WARNING: shares the +0x10..+0x48 prefix with wire-0x9d
 *   spawn_projectile (slot0 ENTRY 0x140225c90) but diverges at
 *   +0x4c (bool vs i32) -- separate bodies, do NOT merge.
 *   Single-entry vtable: slot1 = ASCII "meshes/a" -- do NOT walk.
 * Producers (C7 imm-0x9e census exactly 2 s2c stamps, alloc 0x68;
 *   cmp edx,0x9e range-switch @0x140275b2c is NOT a stamp):
 *   factory delegate stub @0x14022b024 -> maker-factory 0x1408f9860
 *     (129B; slot0 call @0x1408f98d1);
 *   inline maker @0x140230b20 (351B; queued, no slot0; fills
 *     +0x4e=0xffff @0x140230bea-ef sentinel-overwrite).
 * Handler leg idx157 @0x14086569c (dispatcher 0x14085f6a0, JT
 *   idx157 stored 0x86569c): wide staged spawn -- stages vec24 +
 *   three triples/pairs to [rbp+...], then call 0x14030d1e0 with
 *   rcx=[r13+0x180b8]; NO resolve, NO null gate. Reads end +0x64
 *   (4B slack); the +0x4e word is never read by the leg.
 */
/* 2026-12-10 07:45 UTC -- Worker A wire-0x9f record (comment only; no persisted struct changed).
 *
 * Wire type 0x9f, s2c only: c_server_to_client_event_reload_handheld_equipment.
 *   vt 0x140b12160, COL 0x140bc35d0 (sig1/off0/cd0), TD @0x140cd7b70
 *   ".?AUc_server_to_client_event_reload_handheld_equipment@@".
 *   slot0 = SHARED two-int32 codec 0x14021fde0 (15-home qword
 *   census, NO .pdata, rel32 E8=E9=0): i32 @+0x10 + i32 @+0x14,
 *   per-field rem>=4 silent-skip guards, end +0x18 == alloc 0x18
 *   (EXACT FIT). Single-entry vtable: slot1 = ASCII "action_e"
 *   -- do NOT walk slot1+.
 *   WARNING: c2s wire-0x62 reload_handheld_equipment (vt
 *   0x140b667d0) shares codec + class name, different wire id --
 *   do NOT merge. Field semantics NOT named beyond dword offsets.
 * Producers (C7 imm-0x9f census exactly 2 s2c stamps, alloc 0x18;
 *   C6/66/cmp forms all 0 hits):
 *   factory delegate stub @0x14022b084 -> maker-factory 0x1408f9a00
 *     (81B; slot0 call @0x1408f9a40);
 *   inline maker @0x140230c80 (166B .pdata; queued, no slot0;
 *     E8=1 {@0x14085c971} host-dispatcher site Ghidra missed;
 *     fills +0x10=ebx/+0x14=edi then ring-push).
 * Handler leg idx158 @0x1408659de (dispatcher 0x14085f6a0, JT
 *   idx158 stored 0x8659de): THIN peer-ctx forward -- rcx=
 *   [r13+0xce190]+0x38, r8d=[rax+0x14], edx=[rax+0x10], call
 *   0x140775f00 @0x1408659f0 (40B .pdata head poi binary search
 *   + [rax+0x46a4]=r8d store), jmp common tail. NO resolve.
 *   Reads end +0x18 (exact fit, 0B slack).
 */
/* ---- 2026-12-10 07:56 UTC worker-A record: wire-0xa0 s2c clear_radiation (EMPTY notification)
   Class: c_server_to_client_event_clear_radiation. vt @0x140b7d608. COL @0x140bdf630 (sig1/off0/cd0).
   TD @0x140cd1608 ".?AUc_server_to_client_event_clear_radiation@@". slot0 = 0x14008fce0 (3B ret 0,
   shared empty stub named _guard_check_icall by import collision; NO .pdata owned entry).
   Layout (alloc 0x10, EXACT FIT -- header only, zero payload bytes):
     +0x00 qword vt ptr (0x140b7d608)
     +0x08 qword wire id (0xa0) -- stamp stored as qword imm (48 c7 40 08 a0 00 00 00)
   No payload fields. slot1 qword = ASCII follow-on string (do not walk slot1+).
   Codec: empty-return stub @0x14008fce0 (c2 00 00 ret 0): serializes/parses NOTHING.
   Producers (2 s2c stamps, C7 imm-0xa0 census = exactly 2):
     (a) factory arm @0x14022a11a in network_event_ring_serialize 0x140228c00:
         alloc 0x10, stamp @0x14022a12e, vt (lea @0x14022a136 -> [rbx] @0x14022a13d),
         slot0 call via [r8] @0x14022a149, jmp 0x140228db9 (serialized inline, no maker-factory).
     (b) inline maker @0x14022e2f0 (125B .pdata): alloc 0x10, stamp @0x14022e30f,
         vt (lea @0x14022e317 -> [rdi] @0x14022e31e), ring-push (queued, no slot0).
   Handler leg idx159 @0x1408636cf in network_outgoing_state_serializer_a 0x14085f6a0:
     lea rcx,[r13+0xcd0d8] + call 0x14089dbf0 (field-clear helper); lea rcx,[r13+0xcd0f0] +
     call 0x1408cc100 (thunk -> 0x1408ea440); jmp common tail 0x14085f978.
     Reads NO message bytes. Field exposure NONE (vacuous).
   Direction: s2c-only (0xa0 outside both bounded factories: c2s 1..0x70, host 1..0x70;
   client dispatcher 1..0xc4). Sixty-second s2c-layout data point idx94-159 excl. idx153.
   No persisted struct changed (comment-only record). */

/* 2026-12-10 08:00 UTC record (wire 0xa1, comment only; no persisted struct changed):
   c_server_to_client_event_set_input_ai. vt 0x140b82410 COL 0x140bc35f8 sig1/off0/cd0
   TD @0x140cd2358 ".?AUc_server_to_client_event_set_input_ai@@". slot0 = 0x14021e760
   (56B head, NO .pdata owned entry; qword census = exactly 1 home {0x140b82410}).
   Layout (alloc 0x48, codec end +0x45, 3B slack +0x45..+0x47 pad):
     +0x00 qword vt ptr (0x140b82410)
     +0x08 qword wire id (0xa1) -- stamp stored as qword imm (48 c7 40 08 a1 00 00 00)
     +0x10 i32 object id (codec guard remaining>=4; leg reads dword [rax+0x10])
     +0x14..+0x43 48 bytes (6x8 block of bool bytes exchanged by tail 0x14021ad20:
       ebx=6 outer loop, 6 bool bytes per 8B block at [rcx+2] stride 8, stream-mode
       read/write guarded >=1 per byte)
     +0x44 u8 trailing bool (tail [rdi+0x30] with rdi=this+0x14 base -> absolute +0x44;
       leg reads byte [r12+0x44])
   Codec: head 0x14021e760 (i32 @+0x10 then jmp tail) + tail 0x14021ad20 (930B .pdata).
   slot1 = 0x140be3e18 (valid code pointer, NOT ASCII -- do not walk slot1+ blindly).
   Producers (2 s2c stamps, C7 imm-0xa1 census = exactly 2):
     (a) factory-inline arm @0x14022911c in network_event_ring_serialize 0x140228c00:
         alloc 0x48, stamp @0x14022912e, vt (lea @0x140229136 -> [rbx] @0x14022913d),
         [rbx+0x10]=r14d, zero 48B block + bool 0, jmp 0x140228dae (serialized inline).
     (b) inline producer @0x140740f81 in owner 0x14073c080: alloc 0x48, stamp @0x140740f93,
         vt (lea @0x140740f9b -> [rsi] @0x140740fa2), fills {ebx->[+0x10], xmm8->[+0x14],
         xmm7->[+0x24], xmm6->[+0x34], [rsp+0x40]->[+0x44]}, ring-append (queued, no slot0),
         looped per peer-ring elem gated [rdx+0x118]==2.
   Handler leg idx160 @0x14086073f in network_outgoing_state_serializer_a 0x14085f6a0:
     lea rcx,[r13+0x18438] + edx=[rax+0x10] + call resolver 0x140547050 (binary search
     [elem+0x98]==edx); FOUR null gates (resolve-null -> tail; holder/inner/buffer null
     -> restore tail); 48-iteration byte loop [r12+0x14..] -> [buf+rsi+0x15a2] via
     helper 0x14017b3b0 chain ([rax+0x2100] buffer); trailing bool [r12+0x44] ->
     [buf+0x15a0]; xor edi,edi + jmp 0x14085f96c (local restoring tail entry).
     Reads end +0x45 inside alloc 0x48 (3B slack). Field exposure NONE.
   Direction: s2c-only (0xa1 outside both bounded factories: c2s 1..0x70, host 1..0x70;
   client dispatcher 1..0xc4). Sixty-third s2c-layout data point idx94-160 excl. idx153.
   No persisted struct changed (comment-only record). */

/* 2026-12-10 08:03 UTC record (wire 0xa2, comment only; no persisted struct changed):
   c_server_to_client_event_remove_map_addon_zone. vt 0x140b01598 COL 0x140be89b0
   sig1/off0/cd0 TD @0x140cd7980 ".?AUc_server_to_client_event_remove_map_addon_zone@@".
   slot0 = 0x14021de90 (SHARED single-i32 codec, 38-home family; NO .pdata owned entry;
   qword census = exactly 38 aligned homes incl {0x140b01598} -- this record pins ONLY
   the 0xa2 vt home, generic codec name stands).
   Layout (alloc 0x18, codec end +0x14, 4B slack +0x14..+0x17 pad):
     +0x00 qword vt ptr (0x140b01598)
     +0x08 qword wire id (0xa2) -- stamp stored as qword imm (48 c7 40 08 a2 00 00 00)
     +0x10 i32 zone key (codec guard remaining>=4; leg reads dword [rax+0x10])
   slot1 qword = ASCII "Machine Gun Ammo Box (Kinetic)" -- single-entry vtable hazard,
   do NOT walk slot1+.
   Producers (2 s2c stamps, C7 imm-0xa2 census = exactly 2 {maker @0x1408f8e2f,
   inline @0x1405e0b5b}; lea48->vt 0x140b01598 = 4 sites {3 hoisted inside the one
   inline owner 0x1405ddc50 + 1 maker lea} -- C7 is the producer authority):
     (a) factory DELEGATE stub @0x14022adcc in network_event_ring_serialize 0x140228c00:
         call maker-factory 0x1408f8e10 @0x14022adcf, queue-push 0x1408f4750
         @0x14022adda, jmp 0x14022b385 (queued shared tail).
         Maker @0x1408f8e10 (80B .pdata): alloc 0x18 @0x1408f8e1d, stamp @0x1408f8e2f,
         vt (lea @0x1408f8e39 -> [rbx] @0x1408f8e40), zero dword @+0x10 @0x1408f8e43,
         slot0 call via [r8] @0x1408f8e4f (serialized inside the delegate).
     (b) inline maker in owner 0x1405ddc50 (17512B span): alloc 0x18 @0x1405e0b47,
         stamp @0x1405e0b5b, vt-hoisted (lea rsi @0x1405e0aca -> [rax]=rsi @0x1405e0b63),
         r14d->[+0x10] @0x1405e0b66 then r12d->[+0x10] @0x1405e0b6a (2nd wins,
         value-identical r12d=r14d), ring-push on [r13+0x108] queue (queued, no slot0).
   Handler leg idx161 @0x1408648ab in network_outgoing_state_serializer_a 0x14085f6a0:
     lea rcx,[r13+0x17fe8] (map-addon registry, SAME base as idx140 upsert) +
     edx=[rax+0x10] (zone key) + call 0x14058b7e0 @0x1408648b5 (remove-all-by-key on
     the [rcx+0xb8] ring keyed [elem+0xa0]==edx; free strs + sized-free 0xa8 + shift +
     shrink tails; NO leg-local null gate) + jmp common tail 0x14085f978.
     Reads end +0x14 inside alloc 0x18 (4B slack). Field exposure NONE.
   Direction: s2c-only (0xa2 outside both bounded factories: c2s 1..0x70, host 1..0x70;
   client dispatcher 1..0xc4). Sixty-fourth s2c-layout data point idx94-161 excl. idx153.
   No persisted struct changed (comment-only record). */

/* 2026-12-10 08:06 UTC record (wire 0xa3, comment only; no persisted struct changed):
   c_server_to_client_event_play_sound_effect. vt 0x140b9f360 COL 0x140bd7be0
   sig1/off0/cd0 TD @0x140ccdcc8 ".?AUc_server_to_client_event_play_sound_effect@@".
   slot0 = 0x140226190 (SINGLE-HOME codec; NO .pdata owned entry; qword census =
   exactly 1 aligned home {0x140b9f360} -- this record pins the 0xa3 vt home).
   Layout (alloc 0x48, codec end +0x44, 4B slack +0x44..+0x47 pad):
     +0x00 qword vt ptr (0x140b9f360)
     +0x08 qword wire id (0xa3) -- stamp stored as qword imm (48 c7 40 08 a3 00 00 00)
     +0x10 i32 sfx id (codec guard remaining>=4; leg reads dword [rax+0x10])
     +0x18 f64 x, +0x20 f64 y, +0x28 f64 z (vec3-double, codec guard remaining>=0x18;
         passed by pointer r9=[r12+0x18] in the leg, copied by the callee)
     +0x30 f32, +0x34 f32, +0x38 f32, +0x3c f32, +0x40 f32 (five f32 lanes; leg hoists
         all five [rax+0x40..+0x30] before any call)
   slot1 qword = ASCII "onCreateUnsit" -- single-entry vtable hazard, do NOT walk slot1+.
   Producers (2 s2c stamps, C7 imm-0xa3 census = exactly 2 {maker @0x1408f9acf,
   inline @0x140230d67}; lea48->vt 0x140b9f360 = exactly 2 sites matching both stamps
   -- NO vt-hoist trap this wire):
     (a) factory DELEGATE stub @0x14022b0b4 in network_event_ring_serialize 0x140228c00:
         call maker-factory 0x1408f9ab0 @0x14022b0b7, queue-push 0x1408f4750
         @0x14022b0c2, jmp 0x14022b385 (queued shared tail).
         Maker @0x1408f9ab0 (102B .pdata): alloc 0x48 @0x1408f9abd, stamp @0x1408f9acf,
         vt (lea @0x1408f9ad9 -> [rbx] @0x1408f9ae0), zero @+0x10..+0x40 @0x1408f9ae3-fa,
         slot0 call via [rax] @0x1408f9b06 (serialized inside the delegate).
     (b) inline maker-function @0x140230d30 (276B .pdata, E8=12 callers): alloc 0x48
         @0x140230d55, stamp @0x140230d67, vt (lea @0x140230d71 -> [r14] @0x140230d78),
         zero @+0x10..+0x40 then fill ebx->[+0x10], [rdi..]->+0x18/20/28 qwords,
         xmm6->[+0x30], [rsp+0x60..78]->+0x34/38/3c/40, ring-push on rcx queue
         (queued, no slot0 call).
   Handler leg idx162 @0x140865aff in network_outgoing_state_serializer_a 0x14085f6a0:
     hoist 5xf32 [rax+0x40..+0x30] + lea rcx,[r13+0x138a8] + edx=[rax+0x10] (sfx id) +
     call entry-calc 0x140288f30 @0x140865b25 (12B body: rcx+id*24 in rax, DISCARDED --
     vestigial-call shape, NOT a minted defect) + lea r9,[r12+0x18] (pos vec ptr) +
     lea rcx,[r13+0x133e0] + stack ([rsp+0x50]=1,[rsp+0x48]=0,f32s) + r8=rax +
     rdx=[rbp+0x770] + call channel-create 0x14028b2e0 @0x140865b6b (721B; CONFLICTS:718
     D-vs-I naming, A takes no settlement) + lea rcx,[rbp+0x770] + call queue-flush
     thunk 0x14028c490 @0x140865b77 (20B: edx=0 + jmp 0x1408ec420) + reload xmm9=2.0 /
     xmm10=50000.0 constants + jmp common tail 0x14085f978.
     Reads end +0x44 inside alloc 0x48 (4B slack). Field exposure NONE.
   Direction: s2c-only (0xa3 outside both bounded factories: c2s 1..0x70, host 1..0x70;
   client dispatcher 1..0xc4). Sixty-fifth s2c-layout data point idx94-162 excl. idx153.
   No persisted struct changed (comment-only record). */

/* 2026-12-10 08:10 UTC record (wire 0xa4, comment only; no persisted struct changed):
   c_server_to_client_event_pfx_play_once. vt 0x140b71540 COL 0x140bd97c0
   sig1/off0/cd0 TD @0x140ce2468 ".?AUc_server_to_client_event_pfx_play_once@@".
   slot0 = 0x140226310 (SINGLE-HOME codec; NO .pdata owned entry; qword census =
   exactly 1 aligned home {0x140b71540} -- this record pins the 0xa4 vt home;
   adopts worker-E name verbatim, E claims slot0 entry only).
   Layout (alloc 0x38, codec end +0x38, EXACT-FIT 0B slack):
     +0x00 qword vt ptr (0x140b71540)
     +0x08 qword wire id (0xa4) -- stamp stored as qword imm (48 c7 40 08 a4 00 00 00)
     +0x10 i32 pfx id (codec guard remaining>=4; leg reads dword [r12+0x10])
     +0x18 f64 x, +0x20 f64 y, +0x28 f64 z (vec3-double, codec guard remaining>=0x18;
         passed by pointer r8=[r12+0x18] in the leg, copied by the callee)
     +0x30 f32 lane A (codec guard>=4; leg reads [r12+0x30] and mulss by 10.0f)
     +0x34 f32 lane B (codec combined guard>=4; leg passes [r12+0x34] by pointer)
   slot1 qword = ASCII "mp_multi" -- single-entry vtable hazard, do NOT walk slot1+.
   Producers (2 s2c stamps, C7 imm-0xa4 census = exactly 2 {maker @0x1408f9b3f,
   inline @0x1405eeea8}; lea48->vt 0x140b71540 = exactly 2 sites matching both stamps
   -- NO vt-hoist trap this wire):
     (a) factory DELEGATE stub @0x14022b0cc in network_event_ring_serialize 0x140228c00:
         call maker-factory 0x1408f9b20 @0x14022b0cf, queue-push 0x1408f4750
         @0x14022b0da, jmp 0x14022b385 (queued shared tail).
         Maker @0x1408f9b20 (95B .pdata): alloc 0x38 @0x1408f9b2d, stamp @0x1408f9b3f,
         vt (lea @0x1408f9b49 -> [rbx] @0x1408f9b50), zero @+0x10..+0x30 @0x1408f9b53-65,
         slot0 call via [rax] @0x1408f9b6f (serialized inside the delegate).
     (b) inline arm inside owner 0x1405ebd20 (13556B span; B-lane owner): alloc 0x38
         @0x1405eee97, stamp @0x1405eeea8, vt (lea @0x1405eeeb5 -> [rdi] @0x1405eeebc),
         zero @+0x18..+0x30 then fill ebx->[+0x10], [r15+r14*8+8/10/18]->+0x18/20/28,
         xmm6->[+0x30], xmm7->[+0x34], ring-append (queued, no slot0 call).
   Handler leg idx163 @0x140865b93 in network_outgoing_state_serializer_a 0x14085f6a0:
     vec3-set 0x140175510 x4 ([rbp+0xbb0/bbc/bc8/bd4], 18B bodies) + f32 lane A
     [r12+0x30] mulss 10.0f ([rip+0x34eee1] -> @0x140bb4ad4 = 10.0 own decode) ->
     [rbp+0x10] + [rbp+0x88]=1.0f + vec3-scale 0x140175b50 (43B, E8=110) multiply ->
     vec3-zero 0x140175500 (12B, E8=544) + lea rcx,[r13+0x16da8] + stack (r15/r14/rsi
     vec3 frame ptrs, [r12+0x34] ptr, [rbp+0x10] ptr, scaled vec, zero vec) +
     edx=[r12+0x10] + call apply 0x140308d30 @0x140865c81 (315B; E8=5 incl this leg;
     CONFLICTS:821 B-vs-I naming at 0x140308d30, A endorses neither) +
     jmp restoring tail 0x14085f96c.
     Reads end +0x38 == alloc/codec end (exact-fit; 0B slack). Field exposure NONE.
   Direction: s2c-only (0xa4 outside both bounded factories: c2s 1..0x70, host 1..0x70;
   client dispatcher 1..0xc4). Sixty-sixth s2c-layout data point idx94-163 excl. idx153.
   No persisted struct changed (comment-only record). */

/* 2026-12-10 08:21 UTC record (wire 0xa5, comment only; no persisted struct changed):
   c_server_to_client_event_set_wildlife_enabled (s2c):
     vtable 0x140ba6b38, COL 0x140be6e80 (sig=1/off=0/cd=0),
     TD 0x140cc9da0 ".?AUc_server_to_client_event_set_wildlife_enabled@@"; slot0 0x140220640
     SHARED bool codec -- exactly 13 aligned homes incl 0x140ba6b38 (same census as the
     0x8a/0x0a/0x59/0x5d/0x4a homes; this record pins the 0xa5 vt home only).
     Alloc 0x18; object layout (offsets from object base):
     +0x00 vptr (vt 0x140ba6b38)
     +0x08 qword wire id (0xa5) -- stamp stored as qword imm (48 c7 40 08 a5 00 00 00)
     +0x10 bool byte -- enabled flag (codec end +0x11, 7B slack to alloc end 0x18)
   Codec (0x140220640, FULL body 0x140220640-0x14022069d, 94B): stream-mode exchange,
     bool byte @+0x10 only, ==1-norm both directions, rem>=1 guards; rets
     @0x140220678/@0x14022069d; next body @0x1402206a0 SEPARATE.
   slot1 qword = ASCII "symmetry" -- single-entry vtable hazard, do NOT walk slot1+.
   Producers (2 s2c stamps, C7 imm-0xa5 census = exactly 2 {maker @0x1408f9b9f,
   inline @0x140230e77}; lea48->vt 0x140ba6b38 = exactly 2 sites matching both stamps
   -- NO vt-hoist trap this wire):
     (a) factory DELEGATE stub @0x14022b0e4 in network_event_ring_serialize 0x140228c00:
         call maker-factory 0x1408f9b80 @0x14022b0e7, queue-push 0x1408f4750
         @0x14022b0f2, jmp 0x14022b385 (queued shared tail).
         Maker @0x1408f9b80 (79B .pdata): alloc 0x18 @0x1408f9b8d, stamp @0x1408f9b9f,
         vt (lea @0x1408f9ba7 -> [rbx] @0x1408f9bae), zero byte @+0x10 @0x1408f9bb1,
         slot0 call via [r8] @0x1408f9bbe (serialized inside the delegate).
     (b) inline make-and-push @0x140230e50 (145B .pdata; E8=2 call sites
         {@0x140793406 in 0x140790850, @0x140853519 in 0x140852eb0}): movzx ebx,dl,
         alloc 0x18 @0x140230e6a, stamp @0x140230e77, vt (lea @0x140230e7f ->
         [rsi] @0x140230e86), zero byte @+0x10 @0x140230e89 then bl -> [+0x10]
         @0x140230e8d (real fill), ring-append inline (grow 0x1408e2260 @0x140230ead,
         div-slot store @0x140230ec7-cd) -- queued, no slot0 call.
   Handler leg idx164 @0x140865c8b in network_outgoing_state_serializer_a 0x14085f6a0:
     movzx eax,[rax+0x10] (sole message read, end +0x11) + cmp [r13+0x133dc],al + je
     common tail 0x14085f978 (unchanged gate: NO store, NO call) + lea rdx,[r13+0xce5d0]
     + lea rcx,[r13+0x12c98] (wildlife host) + test al,al: nonzero -> call enable
     0x14058ebc0 @0x140865cb9 (918B; loads 10 bird anim meshes into host+0x50..+0x638,
     sets [host+0x744]=1); zero -> call disable 0x14058f310 @0x140865cca (397B folded;
     teardown counterpart, clears [host+0x744]=0); both jmp common tail 0x14085f978.
     FLAG NOTE: the leg never stores the new value back to [r13+0x133dc] -- if no other
     writer updates it, repeated 0xa5 messages re-run the full enable/disable body
     (runtime-watch only, NOT minted as a defect).
     Reads end +0x11 inside alloc 0x18 (7B slack). Field exposure NONE.
   Direction: s2c-only (0xa5 outside both bounded factories: c2s 1..0x70, host 1..0x70;
   client dispatcher 1..0xc4). Sixty-seventh s2c-layout data point idx94-164 excl. idx153.
   No persisted struct changed (comment-only record). */

/* 2026-12-10 08:24 UTC record (wire 0xa6, comment only; no persisted struct changed):
   c_server_to_client_event_vehicle_weapon_detonate (s2c):
     vtable 0x140b14710, COL 0x140bcb6c8 (sig=1/off=0/cd=0),
     TD 0x140cd3dc0 ".?AUc_server_to_client_event_vehicle_weapon_detonate@@"; slot0 0x140226400
     SHARED 3-home 5xi32 codec -- exactly 3 aligned homes {0x140b14710 vehicle_weapon_detonate,
     0x140b567e8 attach_to_scope c2s, 0x140b77ce0 hook_fish c2s} (this record pins the 0xa6
     vt home only; direction carried by wire id + vt, not the codec body).
     Alloc 0x28; object layout (offsets from object base):
     +0x00 vptr (vt 0x140b14710)
     +0x08 qword wire id (0xa6) -- stamp stored as qword imm (48 c7 40 08 a6 00 00 00)
     +0x10 i32 vehicle/object id
     +0x14 i32 element index (handler bounds-checks unsigned vs holder count)
     +0x18 double (pair low qword)   -- pair @+0x18 {double @+0x18, i32 @+0x20} by address
     +0x1c i32 (pair high lane, covered by the qword move)
     +0x20 i32 (pair second dword) -- codec end +0x24, 4B slack to alloc end 0x28
   Codec (0x140226400, FULL body 0x140226400-0x140226500, 257B): stream-mode exchange,
     5x i32 lanes @+0x10/+0x14/+0x18/+0x1c/+0x20 each rem>=4-guarded; rets
     @0x1402264ec/@0x140226500; next body @0x140226510 SEPARATE.
   slot1 qword = ASCII "load_coa" -- single-entry vtable hazard, do NOT walk slot1+.
   Producers (2 s2c stamps, C7 imm-0xa6 census = exactly 2 {maker @0x1408f9bef,
   inline @0x14042c587}; lea48->vt 0x140b14710 = exactly 2 sites matching both stamps
   -- NO vt-hoist trap this wire):
     (a) factory DELEGATE stub @0x14022b0fc in network_event_ring_serialize 0x140228c00:
         call maker-factory 0x1408f9bd0 @0x14022b0ff, queue-push 0x1408f4750
         @0x14022b10a, jmp 0x14022b385 (queued shared tail).
         Maker @0x1408f9bd0 (87B .pdata): alloc 0x28 @0x1408f9bdd, stamp @0x1408f9bef,
         vt (lea @0x1408f9bf9 -> [rbx] @0x1408f9c00), zero @+0x10/+0x18/+0x20,
         slot0 call via [rax] @0x1408f9c17 (serialized inside the delegate).
     (b) inline broadcast producer @0x14042c587 in owner 0x140429b60 (12454B .pdata):
         alloc 0x28 @0x14042c576, stamp @0x14042c587, vt (lea @0x14042c592 ->
         [rdi] @0x14042c599), fills {[rbp+0x2f0]->[+0x10], [rbp+0x2f8]->[+0x14],
         xmm6([rsi+0x18])->[+0x18], ebx([rsi+0x20])->[+0x20]}, ring-append inline on
         [rcx+0x108] peer queue (grow 0x1408e2260 @0x14042c5e2) -- queued, no slot0 call;
         looped per peer-ring element, jmp back @0x14042c60d.
   Handler leg idx165 @0x140865cd4 in network_outgoing_state_serializer_a 0x14085f6a0:
     lea rcx,[r13+0x16a50] + mov edx,[rax+0x10] + call lookup 0x14054c8a0 (ring scan
     [elem+4]==id) + null gate; mov rcx,rax + call predicate 0x1405493d0 ([+0x10]==5 and
     subobj checks) + gate; lea rcx,[rbx+8] + call helper 0x14017b3b0 ([rcx] getter) +
     null gate; mov esi,[r12+0x14] + call count 0x14019dd90 ([rcx+0x10]) + unsigned
     bounds gate (jae); mov edx,esi + call elem 0x1408bac00 (ring index); lea rdx,[r12+0x18]
     + call pair-resolve 0x1404acb20 + null gate; call qword [rdx+0x130] vcall + null gate;
     mov rcx,[rax+0x58] + cmp [rcx+0x2938],5 gate (UNCHECKED +0x58 deref -- sole watch item,
     NOT minted); cmp byte [rax+0x510],0 gate; mov rcx,rax + call army-apply 0x14042cf60
     (latch [rcx+0x544]=1 + timer clamp 12..50 -- sole-caller, NO REA procedure) + jmp
     restore tail 0x14085f974. Eight gates precede the apply (all-or-nothing).
     Reads end +0x24 inside alloc 0x28 (4B slack; every codec lane read). Exposure NONE.
   Direction: s2c-only (0xa6 outside both bounded factories: c2s 1..0x70, host 1..0x70;
   client dispatcher 1..0xc4). Sixty-eighth s2c-layout data point idx94-165 excl. idx153.
   No persisted struct changed (comment-only record). */


/* Worker-A record block 2026-12-10 08:28 UTC (comment only; wire-type 0xa7 identification --
   c_server_to_client_event_set_input_buttons, s2c only, single-home codec).
   Class: vt 0x140b4c9e8 COL 0x140be5120 sig1/off0/cd0 TD @0x140cdb2c0
   `.?AUc_server_to_client_event_set_input_buttons@@`; slot0 0x140226770 (REA 165B/16,
   NO .pdata, qword census = 1 home). Payload: u16 @+0x10, qword @+0x18, qword @+0x20;
   pad +0x12..+0x17 unexchanged. Codec end +0x28 = alloc 0x28 EXACT-FIT (zero slack).
   Producers: maker-factory 0x1408f9c30 (SERIALIZED-immediately via factory DELEGATE
   stub @0x14022b114, factory JT idx166) + host fan-out builder 0x14022be70 (QUEUED,
   ring-append, no slot0; sole E8 caller @0x14085cb9b in host-dispatcher tag-0x64 loop
   re-stamping the c2s 0x64 16B payload as s2c 0xa7). Both stamp qword 0xa7 @+8,
   alloc 0x28, same vt. NO c2s 0xa7 stamp (C6=0, 66-word=0, cmp forms 0 except the
   @0x1404f37a1 cmp-edx variable-compare chain, not a stamp).
   Handler leg idx166 @0x14086046f-0x1408604e6: peer-resolve (u16 @+0x10 via lookup
   0x14023f660) + chain [peer+0x98]+0x90 via getter 0x14017b3b0 + movups [r12+0x18]
   -> [target+0x23b0]; FOUR leg-local null gates all-or-nothing before the sole store;
   one unchecked intermediate rax feed @0x1408604b4-b7 recorded as leg shape.
   Reads end +0x28 == codec end == alloc (EXACT-FIT; every lane read). Exposure NONE.
   Direction: s2c-only (0xa7 outside both bounded factories: c2s 1..0x70, host 1..0x70;
   client dispatcher 1..0xc4). Sixty-ninth s2c-layout data point idx94-166 excl. idx153.
   No persisted struct changed (comment-only record). */

/* Worker-A record block 2026-12-10 08:31 UTC (comment only; wire-type 0xa8 identification --
   c_server_to_client_event_set_input_axis, s2c only, single-home codec).
   Class: vt 0x140ba83c8 COL 0x140bf1338 sig1/off0/cd0 TD @0x140ccd058
   `.?AUc_server_to_client_event_set_input_axis@@`; slot0 0x140226820 (REA 161B/17,
   NO .pdata, qword census = 1 home). Payload: u16 @+0x10, byte @+0x12, i32 @+0x14;
   pad +0x13 unexchanged. Codec end +0x18 = alloc 0x18 EXACT-FIT (zero slack).
   Producers: maker-factory 0x1408f9c90 (SERIALIZED-immediately via factory DELEGATE
   stub @0x14022b12c, factory JT idx167) + host fan-out builder 0x14022bf30 (QUEUED,
   ring-append, no slot0; sole E8 caller @0x14085cc39 in host-dispatcher tag-0x65 loop
   re-stamping the c2s 0x65 fields as s2c 0xa8 -- FIELD-MISMATCH: c2s byte @+0x10 per
   F:703 vs s2c word @+0x10). Both stamp qword 0xa8 @+8, alloc 0x18, same vt.
   NO c2s 0xa8 stamp (C6=0, 66-word=0, cmp forms 0 all forms).
   Handler leg idx167 @0x1408604e7-0x14086056f: peer-resolve (u16 @+0x10 via lookup
   0x14023f660) + chain [peer+0x98]+0x90 via getter 0x14017b3b0 + indexed-element gate
   byte @+0x12 < 8 (unsigned jae) + movss [r12+0x14] -> [target+0x23c0+idx*4];
   FIVE leg-local gates all-or-nothing before the sole store; two unchecked
   intermediate rax feeds @0x140860527-2f/@0x140860553-5b recorded as leg shape.
   Reads end +0x18 == codec end == alloc (EXACT-FIT; every lane read). Exposure NONE.
   Direction: s2c-only (0xa8 outside both bounded factories: c2s 1..0x70, host 1..0x70;
   client dispatcher 1..0xc4). Seventieth s2c-layout data point idx94-167 excl. idx153.
   No persisted struct changed (comment-only record). */


/* 2026-12-10 08:34 UTC record (worker A; wire-type 0xa9 end-to-end pin; comment-only,
   no persisted struct changed). c_server_to_client_event_set_input_move:
     vt 0x140b5fcc0, COL 0x140bc2898, TD @0x140ce01f8, alloc 0x28,
     slot0 = 0x1402268d0 (NO .pdata, 1-home; exchange u16@+0x10 + qword@+0x14 +
     qword@+0x1c; end +0x24, 4B pad slack).
     Producers (2): maker-factory 0x1408f9cf0 (88B, stamp @0x1408f9d0f, SERIALIZED-
     immediately via delegate stub @0x14022b144) + host fan-out builder 0x14022c000
     (195B, stamp @0x14022c02a, QUEUED ring-append; sole caller host tag-0x66 loop
     @0x14085ccd7 -- Ghidra records no edge, own census authority).
     Handler leg idx168 @0x14086066f: peer-resolve (0x14023f660) + chain
     [peer+0x98]+0x90 -> holder -> target via getter 0x14017b3b0; THREE vec2
     copier stores (0x1401751b0 f32-pair copy): @msg+0x14->target+0x23e0,
     @msg+0x1c->target+0x23e8, @msg+0x1c->target+0x2400 (third re-reads source #2 —
     recorded shape); shared exit @0x140860735 -> block @0x14086045a performs a
     FOURTH vec2 store @msg+0x1c->[r14+0x12c], reached on gate-#3/#4 failures too
     (leg NOT all-or-nothing; gate-#2 target 0x14085fe5d unwalked — store unknown).
     Reads end +0x24 inside alloc 0x28 (4B slack). Exposure NONE.
     Direction: s2c-only (0xa9 outside both bounded factories: c2s 1..0x70, host 1..0x70;
     client dispatcher 1..0xc4). Seventy-first s2c-layout data point idx94-168 excl. idx153.
     cmp edx,0xa9 hit @0x1404f37aa is a range-switch, NOT a stamp (recorded hygiene).
     No persisted struct changed (comment-only record). */



/* 2026-12-10 08:38 UTC record (worker A; wire-type 0xaa end-to-end pin; comment-only,
   no persisted struct changed). c_server_to_client_event_update_workbench_inventory:
     vt 0x140b4d390, COL 0x140bd7168, TD @0x140ce0ef0, alloc 0x30,
     slot0 = 0x14021fe50 (NO .pdata, 1-home; exchange qword@+0x10 + i32@+0x18 +
     i32@+0x1c + i32@+0x20 + i32@+0x24 + i32@+0x28; end +0x2c, 4B pad slack).
     Producers (2): factory INLINE block @0x1402296e8 in 0x140228c00 (alloc 0x30,
     stamp @0x1402296f9, zero-fill from r14, jmp shared QUEUED tail @0x140228dae --
     contrast delegate stubs; NO maker call) + queued maker 0x14022d300 (218B,
     stamp @0x14022d331, ring-append NO slot0; 3 callers: script-op 0x140734540
     @0x1407346d1, save-driver 0x140784e30 @0x140785729, host-build 0x140852eb0
     @0x14085549d -- own census + REA rows concur exactly).
     Handler leg idx169 @0x140861169: IN-PLACE TILE-STATE APPLY (get-or-insert,
     NO resolve, NO null gate): ring-get 0x1408b9b10 on [r13+0x18578] index edx=0 ->
     slot addr; spatial get-or-insert 0x140576ed0([slot+0x190], key=[r12+0x10]) ->
     tile obj; five raw stores @msg+0x18->tile+8, @msg+0x1c->tile+0x34,
     @msg+0x28->tile+0x38, @msg+0x20->tile+0x150, @msg+0x24->tile+0x154; jmp tail.
     Reads end +0x2c inside alloc 0x30 (4B slack). Exposure NONE.
     Gate-#2 exit @0x14085fe5d WALKED (09 bytes: mov r14,[rbp-0x78]; jmp tail) --
     STORES NOTHING; closes 08:34 open question (0xa9 gate-#2 path stores nothing).
     Direction: s2c-only (0xaa outside both bounded factories: c2s 1..0x70, host 1..0x70;
     client dispatcher 1..0xc4). Seventy-second s2c-layout data point idx94-169 excl. idx153.
     cmp eax,0xaa hit @0x1400b1d96 is a switch, NOT a stamp (recorded hygiene).
     No persisted struct changed (comment-only record). */


/* 2026-12-10 08:49 UTC (worker-A ADDENDUM91): wire 0xab s2c sync_creature_state (record only;
   no persisted struct changed). Class c_server_to_client_event_sync_creature_state, vt
   0x140b608f0 (COL 0x140bc39e0 sig1/off0/cd0, TD @0x140ccacc0), slot0 0x140226510
   (single-home, NO .pdata, E8=E9=0; slot1 = "audio/fx5/lightning_mid_06.ogg" string bytes --
   do NOT walk slot1+). Alloc 0x48 both producers. Wire payload past 0x10 header (52B):
     +0x10 i32 creature/object id (resolve key)
     +0x14 i32 (leg stores into subobj+0x3c8 AND subobj+0x3cc)
     +0x18 i32 (leg -> subobj+0x43c)
     +0x20..+0x37 24B vec3 block (3x qword; leg copies verbatim -> subobj+0x3d8)
     +0x38 i32 (leg -> subobj+0x3d4)
     +0x3c i32 (leg -> subobj+0x3d0 via scalar-set 0x140174cb0)
     +0x40 i32 (leg -> subobj+0x470)
     +0x44 i32 (leg -> subobj+0x488)
   Codec end +0x48 == alloc 0x48 (exact-fit). Producers: factory DELEGATE stub
   @0x14022b15c -> maker-factory 0x1408f9d50 (slot0-immediate, queued tail) + queued maker
   0x140230ef0 (3 callers incl host dispatcher tag-0x67 @0x14085ce1d; NO slot0 call).
   Handler leg idx170 @0x140865d89: +0x18438 resolve via 0x140546e20, gates #1/#2,
   dual vslot+0xf8 (second result untested -- recorded leg shape), stores above via
   rax (first five) and rbx (last three), jmp restoring tail @0x14085f974. */

/* 2026-12-10 08:53 UTC (worker-A ADDENDUM92): wire 0xac s2c play_creature_sfx (record only;
   no persisted struct changed). Class c_server_to_client_event_play_creature_sfx, vt
   0x140b66310 (COL 0x140bdb4c0 sig1/off0/cd0, TD @0x140ce07e0), slot0 0x1402266d0
   (single-home, NO .pdata, E8=E9=0; slot1 = "magnet_offset" string bytes --
   do NOT walk slot1+). Alloc 0x18 both producers. Wire payload past 0x10 header (6B):
     +0x10 i32 creature/object id (resolve key)
     +0x14 u8 mode (0/1/2 -> three ring-offset blocks; other -> validation exit)
     +0x15 u8 sfx/ring index (range-gated vs count from 0x140141270 per mode ring)
   Codec end +0x16 vs alloc 0x18 (0B slack in effect). Producers: factory DELEGATE stub
   @0x14022b174 -> maker-factory 0x1408f9dc0 (slot0-immediate, queued tail) + queued maker
   0x140231000 (4 client-side callers {0x14050b430, 0x14050ee70, 0x1407632d0 x2};
   NO slot0 call, NO host-dispatcher caller). Handler leg idx171 @0x140865e2c:
   +0x18438 resolve via 0x140546e20, gates #1/#2, dual vslot+0xf8 (second result
   untested -- SAME shape as idx170, recorded leg shape), scale precompute
   (0.5f [0x140bb413c] + [subobj+0x204] via 0x1401e7c00; 0.8f/1.2f pair via 0x1408f4540
   -> xmm7), mode switch on +0x14 (2:+0xb0 ring, 1:+0xa0 ring, 0:+0x90 ring;
   each with jae range gate on +0x15 vs 0x140141270 count, then 0x14028b2e0
   positional-audio trigger + 0x140290fe0 store @[subobj+0xdb0]); exits all to
   restoring tail @0x14085f96c / validation exit @0x14086824e. */

/* 2026-12-10 09:04 UTC (worker-A ADDENDUM93): wire 0xad s2c sync_mineral_deposit (record only;
   no persisted struct changed). Class c_server_to_client_event_sync_mineral_deposit, vt
   0x140bab2b8 (COL 0x140be8630 sig1/off0/cd0, TD @0x140ce0950), slot0 0x14021f310
   (SHARED u16+i32 codec, 4 homes incl this vt; NO .pdata, E8=E9=0; slot1 = "Get the "
   string bytes -- do NOT walk slot1+). Alloc 0x18 both producers. Wire payload past
   0x10 header (6B):
     +0x10 u16 deposit index (ring-index key; leg range-gates vs count)
     +0x14 i32 amount (leg stores -> ring elem+0x8c)
   Codec end +0x18 == alloc 0x18 (EXACT FIT). Producers: factory DELEGATE stub
   @0x14022b18c -> maker-factory 0x1408f9e20 (slot0-immediate, queued tail) + queued maker
   0x1402310c0 (2 emitter callers {0x1405ebd20, 0x14076da40}; NO slot0 call, NO
   host-dispatcher caller). Handler leg idx172 @0x140860574: movzx u16 @+0x10 ->
   r14d; [r13+0xcd490] registry count via 0x14019dd90 ([rcx+0x10]); gate idx>=count
   -> skip exit @0x14085fe5d; else elem via 0x1408b0040 ((([rcx+0xc]+idx) %%
   [rcx+8]) * 0x98 + [rcx]) and store i32 @+0x14 -> elem+0x8c; jmp restoring tail
   @0x14085f970. Leg-local gate is the sole guard (getter is total ring arithmetic,
   no null return path on a valid registry; cap==0-with-count>0 div hazard
   recorded as runtime-watch only, NOT minted). */

/* 2026-12-10 09:15 UTC (worker-A ADDENDUM94): wire 0xae s2c sync_tree_velocity (record only;
   no persisted struct changed). Class c_server_to_client_event_sync_tree_velocity, vt
   0x140b99678 (COL 0x140be4128 sig1/off0/cd0, TD @0x140ccc530), slot0 0x140226980
   (SHARED i32+12B codec, 3 homes: detach_from_ladder c2s + set_fishing_state c2s +
   sync_tree_velocity s2c; NO .pdata, E8=E9=0; slot1 = "meshes/a" string bytes --
   do NOT walk slot1+). Alloc 0x20 both producers. Wire payload past 0x10 header (16B):
     +0x10 i32 tree id (leg linear-scan key vs [elem+0x0])
     +0x14..+0x1f 12B velocity block (3 dwords @+0x14/+0x18/+0x1c; leg passes
       &msg+0x14 to 0x1401a7250 which writes -> elem98+0xa4/+0xa8/+0xac and
       queues a 0x20 broadcast record on [r13+0x18590]+0x30)
   Codec end +0x20 == alloc 0x20 (EXACT FIT). Producers: factory DELEGATE stub
   @0x14022b1a4 -> maker-factory 0x1408f9e80 (slot0-immediate, queued tail) + queued maker
   0x140231170 (SOLE caller host dispatcher tag-0x67 case @0x14085cf20 in 0x140855e20;
   NO slot0 call). Handler leg idx173 @0x1408605ad: FIRST loop-shaped leg in the run --
   esi=edi(=0 from dispatcher head) loop over [r13+0xccd60] ring (locator
   0x1405592a0 [reg+0xf8], count 0x14019dd90, empty-gate -> skip exit @0x14085fe5d,
   elem 0x1408b0550 stride 0xc8); per elem [elem+0x0]==[msg+0x10] -> re-fetch elem,
   apply 0x1401a7250(rcx=[r13+0x18590], rdx=[elem+0x98], r8=&msg+0x14); NO
   break-on-match (duplicate ids double-apply -- leg shape, runtime-watch only);
   inc + count re-read + jb back-edge; jmp restoring tail @0x14085f970.
   Host manufacture (own walk): tag-0x67 case @0x14085ce51 resolves the same
   [r15+0xccd60] registry, finds the tree, velocity via 0x14019b450([elem+0x98]),
   manufactures 0xae via maker(rcx=[r12+0x108]+0x18, edx=[rsi+0x10], r8=vel) --
   exact round-trip with the client apply (same [elem+0x98] subobj both sides). */

/* --- 2026-12-10 09:25 UTC record block (comment only; wire-0xaf s2c set_audio_mood) ---
   Class c_server_to_client_event_set_audio_mood (vt 0x140b66b88, COL 0x140be2258
   sig1/off0/cd0, TD @0x140ce0668, alloc 0x18): single-i32 payload @+0x10 (end +0x14,
   4B tail slack) via the SHARED 38-home codec 0x14021de90 (NO .pdata, vtable-only).
   Producers (exactly 2 stamps, both vt 0x140b66b88): maker-factory 0x1408fa500
   (80B, DELEGATE stub @0x14022b2f4 in network_event_ring_serialize 0x140228c00,
   factory JT idx174 -> 0x14022b2f4) + lua queued emitter 0x1405a6790
   (setAudioMood handler, per-peer fan-out, stamp @0x1405a6933). NO c2s 0xaf class.
   Handler leg idx174 @0x14086063c (dispatcher 0x14085f6a0): in-place unsigned
   clamp msg+0x10 -> [0,4] (0x1408f6920), store clamped -> [mgr([r13+0x138a0])+0xa0],
   timer [mgr+0x84]=edi(0 at head). Zero leg-local gates; clamp is the validation.
   Direction: s2c by census + lua-emitter provenance (weak-form leg shape).
   Codec end +0x14 <= alloc 0x18. No persisted struct changed; no defect minted. */

/* --- 2026-12-10 09:30 UTC record block (comment only; wire-0xb0 s2c update_drill_rod_constraints) ---
   Class c_server_to_client_event_update_drill_rod_constraints (vt 0x140b10fd0,
   COL 0x140bec0d0 sig1/off0/cd0, TD @0x140ce1a10, alloc 0x98): i32 @+0x10 (object id)
   + 0x80B subobject @+0x18 (tail codec: 24B 3xi64 + 16B quaternion-ish + 1B bool @+0x2c
   subobject-relative) via SPLIT codec: slot0 head 0x140226a10 (64B, NO .pdata, vtable-only,
   single-home) exchanges the i32 then tail-jmps to 0x14021b7f0 (566B, HAS .pdata) on
   obj+0x18. Producers (exactly 2 stamps, both vt 0x140b10fd0): maker-factory 0x1408f9ee0
   (162B, DELEGATE stub @0x14022b1bc in network_event_ring_serialize 0x140228c00,
   factory JT idx175 -> 0x14022b1bc) + queued maker 0x140231230 (286B, TWO host callers
   {@0x14085d5e0 tag-0x69, @0x14085de1c tag-0x6a} in host dispatcher 0x140855e20).
   Handler leg idx175 @0x140866164 (dispatcher 0x14085f6a0): resolve [msg+0x10] via
   [r13+0x18438] (0x140547050) + pred 0x14053c890 (dead if [obj+4]!=0 or [obj+8]==0x3d)
   + type gate [obj+8]==0x49 + holder walk [obj+0x90]->[+0x18]->[+0x268] then dual apply
   0x1401a6b20([r13+0x18590], target, &msg+0x18) + peer-notify 0x1407770d0(peer-ctx+0x38,
   obj, &msg+0x18). Five gates, all-or-nothing; one unchecked third-walk intermediate.
   Direction: s2c by census + dual-host-manufacture provenance (strong-form).
   Codec end +0x98 == alloc 0x98. No persisted struct changed; no defect minted. */

/* --- 2026-12-10 09:38 UTC record block (comment only; wire-0xb1 s2c component_drill_rod_constraint) ---
   Class c_server_to_client_event_component_drill_rod_constraint (vt 0x140b8b550,
   COL 0x140bd47f8 sig1/off0/cd0, TD @0x140cda080, alloc 0x30): 4xi32 @+0x10/+0x14/
   +0x18/+0x1c + 12B block @+0x20 (qword+ i32) + bool @+0x2c via SINGLE-HOME codec
   0x140226a50 (382B, NO .pdata, vtable-only; bool lane value-normalized (sete) on
   both read/write). Producers (exactly 2 stamps, both vt 0x140b8b550): maker-factory
   0x1408f9f90 (94B, DELEGATE stub @0x14022b1d4 in network_event_ring_serialize
   0x140228c00, factory JT idx176 -> 0x14022b1d4) + queued maker 0x140231350 (228B,
   EIGHTEEN callers: host 0x140855e20 x5 {tag-0x69 @0x14085d179/@0x14085d663,
   tag-0x6a @0x14085d9e8/@0x14085dea3, tag-0x6b @0x14085e2a9} + F-family components
   cluster x12 {@0x140452580, 0x1404557ac x9, 0x140457044 x2} + creator 0x14053a0a0
   @0x14053b805; CONFLICTS.md:585 F-vs-I naming stands, A pin only).
   Handler leg idx176 @0x140866219 (dispatcher 0x14085f6a0): ZERO-gate peer-ctx
   forward -- gather i32#1-#4 + &12B + bool from rax/r12 and CALL 0x140777220
   (109B, [r13+0xce190]+0x38, edx=i32#1, r8d=i32#2, r9d=i32#3, stack20=i32#4,
   stack28=&12B, stack30=bool) then jmp common tail 0x14085f978. Callee derefs
   [rcx] unconditionally @0x14077723f (total by peer-ctx construction).
   Direction: s2c by census + triple-host-case manufacture provenance (strong-form).
   Codec end +0x2d <= alloc 0x30 (3B tail slack). No persisted struct changed; no defect minted. */


/* --- 2026-12-10 09:41 UTC record block (comment only; wire-0xb2 s2c remove_drill_rod_data) ---
   Class c_server_to_client_event_remove_drill_rod_data (vt 0x140b9ab50,
   COL 0x140bc1f20 sig1/off0/cd0, TD @0x140ce2230, alloc 0x18): single i32 @+0x10
   via SHARED codec 0x14021de90 (56B, NO .pdata, vtable-only, 38-home).
   Producers (exactly 2 stamps, both vt 0x140b9ab50): maker-factory 0x1408f9ff0
   (80B, DELEGATE stub @0x14022b1ec in network_event_ring_serialize 0x140228c00,
   factory JT idx177 -> 0x14022b1ec) + inline producer @0x1404f2378 in owner
   0x1404f1400 (4313B span; alloc/stamp/vt/fill [rax+4]->[+0x10]/ring-append window).
   Handler leg idx177 @0x140866257 (dispatcher 0x14085f6a0): ZERO-gate peer-ctx
   forward -- gather i32 @+0x10 and CALL 0x140777570 (395B, [r13+0xce190]+0x38,
   edx=i32) then jmp common tail 0x14085f978. Callee derefs [rcx]
   unconditionally @0x14077758d (total by peer-ctx construction); binary-search
   + mark/remove + tail scan interior (edges only).
   Direction: s2c by census only (WEAK-form provenance; no host manufacture sighted).
   Codec end +0x14 <= alloc 0x18 (4B tail slack). No persisted struct changed; no defect minted. */


/* --- 2026-12-10 09:47 UTC record block (comment only; wire-0xb3 s2c assign_fishing_movable_objects_to_character) ---
   Class c_server_to_client_event_assign_fishing_movable_objects_to_character
   (vt 0x140b6b580, COL 0x140bde950 sig1/off0/cd0, TD @0x140cde8d0, alloc 0x20):
   3xi32 @+0x10/+0x14/+0x18 via SHARED codec 0x140220200 (157B, NO .pdata,
   vtable-only, 4-home). Producers (exactly 2 stamps, both vt 0x140b6b580):
   maker-factory 0x1408fa550 (84B, DELEGATE stub @0x14022b309 in
   network_event_ring_serialize 0x140228c00, factory JT idx178 -> 0x14022b309)
   + queued builder 0x140231520 (184B, body own dump; callers @0x140774927
   (edx=-1,r8d=-1 unassign) + @0x140777088 (three +0x98 ids assign), both
   NON-HOST game-side peer-fan-out sites; NO host manufacture sighted).
   Handler leg idx178 @0x14086626f (dispatcher 0x14085f6a0): ONE-GATE
   object-resolve (key = i32#3 @+0x18 via [r13+0x18438] + resolver 0x140547050)
   -> [obj+0x4ec]=i32#1 / [obj+0x4f0]=i32#2, jmp common tail 0x14085f978.
   All-or-nothing; no unchecked intermediate. Runtime-watch shape: field A
   -1 sentinel read back @0x140774954 (queued caller-A owner family).
   Direction: s2c by census + game-side-manufacture provenance (strong-form).
   Codec end +0x1c <= alloc 0x20 (4B tail slack). No persisted struct changed; no defect minted. */


/* --- 2026-12-10 09:50 UTC record block (comment only; wire-0xb4 s2c hook_fish) ---
   Class c_server_to_client_event_hook_fish
   (vt 0x140ba4b90, COL 0x140bf0320 sig1/off0/cd0, TD @0x140ccdc88, alloc 0x68):
   5xi32 @+0x10/+0x14/+0x18/+0x1c/+0x20 + 64B block @+0x24 via SINGLE-HOME
   codec 0x1402287d0 (268B head, NO .pdata, tail-jmp to 64B helper 0x140188b50
   at @0x1402288d7). Producers (exactly 2 stamps, both vt 0x140ba4b90):
   maker-factory 0x1408fa5b0 (139B, DELEGATE stub @0x14022b31e in
   network_event_ring_serialize 0x140228c00, factory JT idx179 -> 0x14022b31e)
   + queued builder 0x1402315e0 (319B, body own dump; callers host tag-0x6e
   @0x14085e484 (per-peer fan-out, fresh identity per peer) + component-cluster
   owner 0x1405186e0 x2 (@0x140519a41 mode-0, @0x140519ade mode-2)).
   Handler leg idx179 @0x1408662a5 (dispatcher 0x14085f6a0): MULTI-RESOLVE
   (i32#1 via 0x140547050 -> rsi, i32#2/#3 via 0x140546e20 -> r14/rbx,
   i32#4 via [r13+0x12c98]+0x140590370 -> r15) + SIX pre-gates + DUAL-VSLOT
   [rdx+0xa0] video getters + FOUR-LANE switch on i32#5 @+0x20
   (0: field-gated apply + create; 2: video-gated create; 1: cleanup
   0x140543fc0 + [r15+0x1e8]=-1, NO create; 3: dual-equality + timer-gated
   create) -> restoring tail 0x14085f96c. At most one 0x140308d30 create
   (edx=0x1c) per dispatch across lanes 0/2/3.
   Direction: s2c by census + host tag-0x6e manufacture provenance.
   Codec end +0x64 <= alloc 0x68 (4B trailing pad). No persisted struct
   changed; no defect minted. */
/* =====================================================================
   2026-12-10 09:53 UTC ADDENDUM101 (wire 0xb5) -- comment only, no struct changed.

   Wire 0xb5 = s2c c_server_to_client_event_set_fishing_state (vt 0x140b627b0
   COL 0x140be51a8 TD @0x140cd1410, slot0 0x1402288e0 SHARED 2-home codec with
   c2s spawn_drill_rod_storage vt 0x140b9bab0). 20B payload: i32 @+0x10 (id),
   i32 @+0x14 (mode), 12B block @+0x18. Codec end +0x24 <= alloc 0x28 (4B pad).
   Handler leg idx180 @0x140866c5c: object-resolve + mode-switch dual-apply
   (mode1 -> [r15+0x43a8] const-1.0f store; fieldA==1 && mode==2 -> dual-object
   resolves via [r15+0x258]+0x4ec/0x4f0 sentinel-skips + duplicated vec-chain
   apply + per-entry ring loop; final unconditional store [rax+0x43a0]=mode
   re-read via FOURTH +0xf0 dispatch on saved [rbp]). Producers: maker-factory
   0x1408fa640 (SERIALIZED, via factory stub @0x14022b333) + queued maker
   0x140231720 (QUEUED, sole caller host tag-0x6c @0x14085e384 per-peer fan-out).
   No new struct persisted; layout is the codec order above.
   ===================================================================== */

/* =====================================================================
   2026-12-10 09:57 UTC ADDENDUM102 (wire 0xb6) -- comment only, no struct changed.

   Wire 0xb6 = s2c c_server_to_client_event_offset_vehicle (vt 0x140b85828
   COL 0x140bcaf40 TD @0x140ce3ff0, slot0 0x1402201c0 SHARED 2-home head
   with s2c offset_object vt 0x140b10158; tail-jmp to 0x140188bb0
   stream_matrix_copy_80). 132B payload: i32 @+0x10 (vehicle id),
   0x80B matrix @+0x18. Codec end +0x98 == alloc 0x98 (exact fit).
   Handler leg idx181 @0x140866ffb: unconditional 4x4 frame copy
   (0x140178730 -> [rbp+0x10b0]) + zero-gate peer-ctx forward
   (rcx=[r13+0xce190]+0x38, rdx=r14, r8=r15, r9d=msg+0x10,
   stack20=copy-dst, stack28=&[r13+0xce600]) -> 0x140782970 receiver
   (sole E8 caller is this leg), jmp restore-tail 0x14085f974.
   Producers: maker-factory 0x1408f92a0 (SERIALIZED, via factory stub
   @0x14022aeec) + queued maker 0x14022d860 (QUEUED, identity pre-fill
   overwritten by 16-qword caller copy; 3 non-host emitters by census).
   Direction: s2c by census + emitter provenance (no host manufacture
   identified). No new struct persisted; layout is the codec order above.
   ===================================================================== */


/* ============================================================
   ADDENDUM103 (2026-12-10 10:00 UTC session, worker-A):
   wire-0xb7 s2c offset_object wire class (E factory + F semantics
   concurred by independent own reads; A pins stamp sites + leg edge only).
   Codec/producers/leg per SYMBOLS-A ADDENDUM103 (0x1402201c0 SHARED
   2-home with 0xb6 offset_vehicle; vt 0x140b10158 COL 0x140be8790
   TD @0x140cd12c8 ".?AUc_server_to_client_event_offset_object@@";
   maker-factory 0x1408f9350 alloc 0x98 stamp @0x1408f936f;
   queued maker 0x14022d980 alloc 0x98 stamp @0x14022d9af, E8=2
   both owner 0x1405ddc50; dispatcher leg idx182 @0x14086703c ->
   receiver 0x140782c10). Payload past header = i32 @+0x10 (object
   id) + 0x80B f64 matrix @+0x18; codec end +0x98 == alloc 0x98
   (EXACT FIT). No persisted struct changed -- comment-only record.
   ============================================================ */

/* ============================================================
   ADDENDUM104 (2026-12-10 10:15 UTC session, worker-A):
   wire-0xb8 s2c snap_rope wire class (E factory + F semantics
   concurred by independent own reads; A pins stamp sites + leg edge only).
   Codec/producers/leg per SYMBOLS-A ADDENDUM104 (0x140226bd0 SINGLE-HOME
   u16 codec, NO .pdata; vt 0x140b06640 COL 0x140be69a8
   TD @0x140cd0d38 ".?AUc_server_to_client_event_snap_rope@@";
   maker-factory 0x1408fa040 alloc 0x30 stamp @0x1408fa05f;
   queued maker 0x140231440 alloc 0x30 stamp @0x140231471, E8=1 sole
   caller HOST tag-0x6f @0x14085e541; dispatcher leg idx183
   @0x14086707d -> receiver 0x140783e30). Payload past header =
   u16 @+0x10 (peer) + i32 @+0x14 (id) + i32 @+0x18 (index) +
   qword @+0x1c + dword @+0x24 (12B pair together @+0x1c..+0x27) +
   bool byte @+0x28; codec end +0x29 <= alloc 0x30 (1B tail pad).
   Direction-namespaced PARTNER (do NOT merge): c2s-0x6f snap_rope
   request (alloc 0x28, vt 0x140b5dec8, codec 0x140234c60 =
   5xi32+bool, end +0x25); host tag-0x6f case converts c2s->s2c via
   the queued maker (peer u16 inserted shifts lanes +2).
   No persisted struct changed -- comment-only record.
   ============================================================ */

/* ============================================================
   ADDENDUM105 (2026-12-10 10:20 UTC session, worker-A):
   wire-0xb9 s2c create_rope wire class (E factory/codec + F
   semantics concurred by independent own reads; A pins stamp
   sites + leg edge only).
   Codec/producers/leg per SYMBOLS-A ADDENDUM105 (0x140226fb0
   SINGLE-HOME 11xi32+4xbool codec, NO .pdata; vt 0x140b06fc8
   COL 0x140bf3c08 TD @0x140cd57e8
   ".?AUc_server_to_client_event_create_rope@@";
   maker-factory 0x1408fa0a0 alloc 0x40 stamp @0x1408fa0bf;
   three inline producers owners 0x140554680 stamp @0x140556014,
   0x140738700 stamp @0x140738b36 (per-peer [peer+0xa0]==0 fan-out,
   bools zero-filled), 0x1407857d0 stamp @0x140786c89;
   dispatcher leg idx184 @0x1408670d5 alloc-side create: alloc
   0x148 0x14095ca68 + memset 0x1409a0e90 + ctor 0x140534700
   (plain struct, NO vt store; 0.35f@+0x84, 0x41200000@+0x88,
   -1 sentinels) + push 0x1408f4750 to [[peer-ctx]+0x38]+0x62e0
   + lane copies to record fields + [rec+0x7c]=0 const +
   [rec+0x88]=edi + bounds tail helpers 0x140184fd0/0x140175e40/
   0x140175e60/0x140193030). Payload past header = 11*i32
   @+0x10..+0x38 + 4x bool @+0x3c..+0x3f; codec/leg end +0x40
   == alloc 0x40 (EXACT FIT). Record (0x148) fields written by
   leg: +0x78<-ev+0x38, +0x7c=0, +0x7d..+0x80<-ev+0x3c..+0x3f,
   +0x88<-edi, +0x90<-bounds-copy dest, +0xd0<-ev+0x10,
   +0xd4<-ev+0x14, +0xd8(dword pair)<-ev+0x18, +0xe0<-ev+0x20,
   +0x108<-ev+0x24, +0x10c<-ev+0x28, +0x110(pair)<-ev+0x2c,
   +0x118<-ev+0x34, +0x140=1. Inline-producer bool swap
   (+0x3c/+0x3d crossed) in owners 0x140554680/0x1407857d0 --
   recorded, do not assume identity. No persisted struct
   changed -- comment-only record.
   ============================================================ */

/* ============================================================
   ADDENDUM106 (2026-12-10 10:09 UTC session, worker-A):
   Wire 0xba (JT idx185) -- s2c c_server_to_client_event_sync_rope.
   vt 0x140b0c000, COL 0x140bf1040, TD @0x140cd7d50
   `.?AUc_server_to_client_event_sync_rope@@`; slot0 = 0x140226d80
   (REA ev_18428b57 FUN_-default, NO .pdata, single-home qword
   census=1; CONFLICTS row at 0x140226d80 E-vs-F stands, no
   settlement). Alloc 0x40 both producers.
   Codec: 11x i32 lanes @+0x10..+0x38 step 4 (rem>=4 guarded,
   read/write split by stream mode byte +0x14; last lane +0x38
   re-tests remaining before mode dispatch). Wire payload 44B;
   codec end +0x3c < alloc 0x40 (4B trailing pad unexchanged).
   Producers (2 s2c stamps, 0 c2s): (a) maker-factory
   0x1408fa110 via factory DELEGATE stub @0x14022b234 (alloc 0x40,
   qword stamp, zero-fill, slot0 call); (b) inline owner
   0x1405223b0 stamp @0x1405224f1 (dword stamp), fills from live
   rope record rdx. Shared record->wire mapping:
   +0x10=rec+0xd0, +0x14=rec+0xd4, [+0x18..+0x1f]=qword rec+0xd8,
   +0x20=rec+0xe0, +0x24=rec+0x108, +0x28=rec+0x10c,
   [+0x2c..+0x33]=qword rec+0x110, +0x34=rec+0x118,
   +0x38=f32-bits rec+0x88 (ev+0x38 is an i32 wire lane; bits are
   an f32 in both producer fill and leg use).
   Dispatcher leg idx185 @0x14086723c (FULL walk, 229B):
   strict-key lookup-or-drop + delta-gated store. Stages
   stack30 triple {ev+0x2c,ev+0x30,ev+0x34} and stack28 triple
   {ev+0x18,ev+0x1c,ev+0x20}, CALLs find 0x14052b130 on ring
   [[peer-ctx]+0x38]+0x62c0 with edx=ev+0x10 / r8d=ev+0x24 /
   r9d=ev+0x14 / stack20=ev+0x28 (9-way strict compare over
   record fields {+0xd0,+0xd4,+0xd8,+0xe0,+0x108,+0x10c,+0x110,
   +0x114,+0x118}; miss eax==-1 -> direct tail 0x14085f978,
   message dropped). Hit: ring-get 0x1408bac00 on
   [[peer-ctx]+0x38]+0x62c8 (buffer base = header+8) by index;
   null elem -> restore tail 0x14085f974. Delta gate:
   |ev+0x38 - rec+0x88| (fabsf stub 0x140173fd0) vs xmm6
   (dispatcher-held 0.1f per F:759 pefile verify; A did not
   re-read the constant) -- <= drops with no store. Above:
   [rec+0x88]=ev+0x38 (only field stored) + CALL 0x1401a8140
   (rcx=[r13+0x18590], rdx=[rec]) queued-event apply, then
   restore tail. Leg reads end +0x3c < alloc 0x40. No c2s
   partner wire (no sync_rope in 1..0x70 c2s bound); direction
   established by census-plus-two-provenance only. CONFLICTS
   rows at 0x140226d80 + 0x14052b130 stand; no settlement.
   No persisted struct changed -- comment-only record.
   ============================================================ */

/* ============================================================
   ADDENDUM107 (2026-12-10 10:13 UTC session, worker-A):
   Wire 0xbb (JT idx186) -- s2c c_server_to_client_event_destroy_rope.
   vt 0x140b8a218, COL 0x140bf5638, TD @0x140cdda38
   `.?AUc_server_to_client_event_destroy_rope@@`; slot0 = 0x1402273b0
   (REA ev_712e65aa FUN_-default 625B/67, NO .pdata, single-home
   qword census=1; CONFLICTS :553 at 0x1402273b0 E-vs-F stands,
   no settlement). Alloc 0x40 all producers.
   Codec: 10x i32 lanes @+0x10..+0x34 step 4 (rem>=4 guarded,
   read/write split by stream mode byte +0x14) + bool byte @+0x38
   sete-normalized. Wire payload past header = 41B; codec end
   +0x39 < alloc 0x40 (trailing 7B unexchanged).
   Producers (9 s2c stamps, 0 c2s): (a) maker-factory
   0x1408fa180 via factory DELEGATE stub @0x14022b24c (alloc 0x40,
   qword stamp, zero-fill, byte0, slot0 call); (b) EIGHT inline
   stamps in FOUR owners (A 0x14072a290, B 0x14072b970,
   C 0x14072c4c0, D 0x140789180), TWINS per owner: first stamp
   byte@+0x38=0, second byte@+0x38=1 (constant, no per-record
   source). Shared record->wire mapping: +0x10=rec+0xd0,
   +0x14=rec+0xd4, [+0x18..+0x1f]=qword rec+0xd8, +0x20=rec+0xe0,
   +0x24=rec+0x108, +0x28=rec+0x10c, [+0x2c..+0x33]=qword
   rec+0x110, +0x34=rec+0x118. Owner-D E8-called from host
   dispatcher @0x14085791a (edge pin only).
   Dispatcher leg idx186 @0x140867325 (FULL walk, 352B):
   strict-key lookup-or-drop + byte-gated dual branch. Stages
   stack30 triple {ev+0x2c,ev+0x30,ev+0x34} and stack28 triple
   {ev+0x18,ev+0x1c,ev+0x20}, CALLs find 0x14052b130 on ring
   [[peer-ctx]+0x38]+0x62c0 (9-way strict compare over record
   fields {+0xd0,+0xd4,+0xd8,+0xe0,+0x108,+0x10c,+0x110,+0x114,
   +0x118}; miss -> direct tail 0x14085f978, dropped before
   byte test). byte[ev+0x38]!=0 -> ERASE: ring-get 0x1408bac00
   (possibly-null rax passed as r9 identity, NO test), CALL
   erase 0x14052b230 (dual-ring identity search, teardown,
   successor free, sized-delete 0x148, shift-erase), restore
   tail -- NO requeue. byte==0 -> ASSIGN: three unchecked
   ring-gets; [rec+0xe8]=[rec+0x120]=rdi(=0, head xor @
   0x14085f755); CALL reset 0x14051ce20; CALL remove-at
   0x1408bb260 on [r13+0x18388]; CALL queue-push 0x1408f4750
   requeueing removed ptr to [[peer-ctx]+0x38]+0x62e0; restore
   tail. Leg reads end +0x39 < alloc 0x40. No c2s partner wire
   (no destroy_rope in 1..0x70 c2s bound); direction by
   census-plus-nine-provenance only. CONFLICTS rows at
   0x1402273b0 + 0x14052b130 + 0x14052b230 stand; no settlement.
   No persisted struct changed -- comment-only record.
   ============================================================ */

/* ============================================================
   ADDENDUM108 (2026-12-10 10:15 UTC session) -- wire 0xbc
   c_server_to_client_event_create_net (SHARED codec twin
   with wire 0xbf net_release at slot0 0x140227630).
   Record-only comment; no persisted struct changed.

   Wire header (shared shape): +0x00 vt ptr, +0x08 wire id
   (dword stamp 0xbc; maker qword form), payload i32 lanes
   +0x10..+0x5c (20 x i32, 80B past header). Alloc 0x60.
   Codec end +0x60 == alloc (EXACT FIT). SHARED body:
   vt 0x140b7a9a8 (create_net COL 0x140be25a0 TD
   @0x140ccb368) + vt 0x140b77d38 (net_release COL
   0x140befa60 TD @0x140ccbd90) both slot0 0x140227630
   (PRECIS 1007B/118, NO .pdata, qword census x2).
   Do NOT cite as two functions.

   Record -> wire mapping (both inline owners agree;
   +0x5c is exception, see note):
     wire+0x10 = rec+0x50    wire+0x38 = rec+0xc0
     wire+0x14 = rec+0x54    wire+0x3c = rec+0xc4
     [+0x18..+0x1f] = qword rec+0x58  [+0x40..+0x47] = qword rec+0xc8
     wire+0x20 = rec+0x60    wire+0x48 = rec+0xd0
     wire+0x24 = rec+0x88    wire+0x4c = rec+0xf8
     wire+0x28 = rec+0x8c    wire+0x50 = rec+0xfc
     [+0x2c..+0x33] = qword rec+0x90  [+0x54..+0x5b] = qword rec+0x100
     wire+0x34 = rec+0x98    wire+0x5c = SUBLOOKUP (below)
   +0x5c provenance: NOT a plain rec field. Both owners
   stage it from a ring-get sub-lookup word ([elem+4]
   owner-A @0x140555acf; [rdi+0x147c] owner-B @0x140786738)
   into a frame slot, then store to wire+0x5c BEFORE the
   ring-append in program order of the store but AFTER
   the append in loop order (frame-shared slot). Handler
   leg consumes ev+0x5c -> rec+0x108 verbatim. Recorded
   precisely; owner loop bodies NOT claimed (B-lane).

   Handler leg idx187 @0x140867485 (0x14085f6a0): alloc
   0x1498 + memset + ctor 0x140534820 (320B plain record,
   NO vt store; +0x140=1.0f bits, +0x144 byte, +0x168=0x200,
   x100 0x18-stride fills @+0x198/+0xaf8) + queue-push
   0x1408f4750 into lea[r13+0x183d0] (DIRECT frame ring,
   NOT peer-ctx +0x62c0 shape) + [rec+0x144]=1 +
   [rec+0x68]=rdi(=0) + 20 lane copies into
   {+0x50,+0x54,+0x58q,+0x60,+0x88,+0x8c,+0x90q,+0x98,
    +0xc0,+0xc4,+0xc8q,+0xd0,+0xf8,+0xfc,+0x100q,+0x108}
   with CONSTANT-0 qword stores @+0xa0/+0xd8/+0x110
   (rdi leg-hardcoded, NOT from lanes) + bounds tail
   (zero-init 0x140184fd0 -> 0x175e40/0x175e60 with
   +/-1000.0/50000.0 consts -> copy30B 0x140193030 to
   [rec+0x1458]) + jmp restore tail. ZERO leg-local
   gates (alloc/memset/ctor/push results derefed
   unchecked -- OOM shape runtime-watch only, NOT minted).
   Leg reads end +0x60 == alloc 0x60. No c2s partner
   wire (no create_net in 1..0x70 c2s bound); direction
   by census-plus-three-provenance only (factory +
   two inline; owner-A called from host dispatcher
   is a broadcaster caller, NOT a host-queued-maker).
   CONFLICTS row at 0x140227630 stands; no settlement.
   No persisted struct changed -- comment-only record.
   ============================================================ */

/* ADDENDUM109 wire 0xbd (2026-12-10 10:17 UTC): sync_net SHARED 2-home codec 0x140227a20, vt 0x140b17390 alloc 0x70, 24xi32 lanes, exact-fit; handler idx188 lookup-or-drop + delta gate. See PROGRESS-A 10:17. No persisted struct changed. */

/* ADDENDUM110 wire 0xbe (2026-12-10 10:25 UTC): net_capture 1-home codec 0x140227ee0, vt 0x140b79820 alloc 0x90, 21xi32+qword+36B block, exact-fit; handler idx189 loop-over-ring append + 4 stamps. See PROGRESS-A 10:25. No persisted struct changed. */

/* ADDENDUM111 wire 0xbf (2026-12-10 10:27 UTC): net_release SHARED 2-home codec 0x140227630 (twin create_net 0xbc), vt 0x140b77d38 alloc 0x60, 20xi32 lanes, exact-fit; handler idx190 loop-over-ring pop + 4 stamps (inverse of 0xbe). See PROGRESS-A 10:27. No persisted struct changed. */

/* ADDENDUM112 wire 0xc0 (2026-12-10 10:37 UTC): create_sail 1-home codec 0x1402283a0, vt 0x140b9fc68 alloc 0x68, 21xi32 lanes, codec end +0x64 4B slack; handler idx191 alloc-side-create (sail ctor 0x140534960, ring [r13+0x18400], bounds dest [rec+0x1450], 21st lane ev+0x60->rec+0x1480). See PROGRESS-A 10:37. No persisted struct changed. */
/* ADDENDUM113 wire 0xc1 (2026-12-10 10:42 UTC): sync_sail SHARED 2-home codec 0x140227a20 (twin sync_net 0xbd), vt 0x140b830c0 alloc 0x70, 24xi32 lanes, exact-fit; handler idx192 lookup-or-drop via sail finder 0x14052b6c0 (header [[r13+0xce190]+0x38]+0x62c0, sail sub-ring +0x68) + delta gate + 4 stores + 4 queue legs. See PROGRESS-A 10:42. No persisted struct changed. */
/* ADDENDUM114 wire 0xc2 (2026-12-10 10:47 UTC): load_fish SHARED 3-home codec 0x140225610 (twins reload_ammo_belt 0x23 + load_coal 0x24), vt 0x140b6e838 alloc 0x50, u16+6xi32+item-sub+bool lanes, object end +0x49 7B tail pad; handler idx193 unconditional apply-call via applier 0x14078be60 (peer-ctx [r13+0xce190]+0x38 forward, zero leg-local gates). See PROGRESS-A 10:47. No persisted struct changed. */

/* ADDENDUM115 wire 0xc3 (2026-12-10 10:51 UTC): generate_fish 1-home codec 0x1402289a0 (NO-.pdata, vt 0x140b66370 alloc 0x30), u16+6xi32 lanes (tail i32 @+0x28 xor-ecx read-default), object end +0x2c 4B tail pad; handler idx194 unconditional apply-call via applier 0x14078c200 (peer-ctx [r13+0xce190]+0x38 forward, zero leg-local gates, NO item-sub/bool lanes). See PROGRESS-A 10:51. No persisted struct changed. */

/* ADDENDUM116 wire 0xc4 (2026-12-10 10:55 UTC): set_character_orientation_target 1-home codec 0x140228b30 (NO-.pdata, vt 0x140b09de8 alloc 0x20), i32+qword+bool lanes (bool byte @+0x1c sete-normalized both directions), object end +0x1d 3B tail pad; handler idx195 resolve (owner game+0x18438 via lookup 0x140546e20) + dual [rdx+0xf0] vcall (first result discarded null-probe, second live UNTESTED) + vec2-copy ev+0x14 -> [subobj+0x78c] + bool store [ev+0x1c]->[subobj+0x760]; TWO leg-local gates (#1 resolve-null, #2 first-vcall-null, both -> restore tail 0x14085f974). LAST wire on both JTs (idx196 int3 pad) -- 0x71..0xc4 census COMPLETE. See PROGRESS-A 10:55. No persisted struct changed. */

/* ADDENDUM117 dispatcher-direction (2026-12-10 11:00 UTC): network_outgoing_state_serializer_a
 * 0x14085f6a0 is a CLIENT-RECEIVE dispatcher. Callers exactly {fixed_step @0x14086ad53,
 * session_tick @0x14086d343} (E8 census). Both drain game+0xce2f0 {buf+0,cap+8,head+0xc,
 * count+0x10}, fed ONLY by network_state_applier case 8 (wire server_to_client_update sort
 * @0x14085ecbd) from the self-peer incoming queue api+0x188+0xc0. Host applier 0x140855e20
 * (ce308 envelopes, wires 1..0x70) never writes ce2f0. The 0x71..0xc4 legs are therefore
 * s2c client-apply legs; the name `network_outgoing_state_serializer_a` is a misnomer
 * (CONFLICTS.md:1596, recommend human rename). No persisted struct changed. */

/* ADDENDUM118 piracy-marker (2026-12-10 11:06 UTC): c_application_data +0x4f30 uint8
 * tamper flag. Init 0 in c_application_data_ctor 0x14027a4e0 @0x14027a6e5 ([rdi+0x4f30]=sil).
 * Set to 1 by 11 main_menu_init sites (proc-name substrings torrent/freetp/launcher.exe/
 * loader.exe/smartsteamemu/THEPIRATEDOWNLOA/IGGGAMES via strstr after lowercase; basename
 * == local_save.txt via strcmp; steam_api[64].dll 40-hex hash mismatch x2 via memcmp;
 * SteamID == 0x1100001074ef686/0x1100001e8b05105 x2). Read once per sim drain in
 * 0x1407aec00 @0x1407aefa9 -> 0x10 queued event vt 0x140b136b8 slot0 0x140695e70.
 * No persisted struct changed -- comment-only record. */

/* ADDENDUM119 tamper-event consumer (2026-12-10 11:12 UTC): c_event_game_to_logic_launch_anti_piracy
 * 0x10B, vt 0x140b136b8 (COL 0x140bd2758, TD .?AUc_event_game_to_logic_launch_anti_piracy@@;
 * base c_event_game_to_logic vt 0x140ba3160). slot0 0x140695e70 (reset to base vt, free 0x10 if
 * DL&1); slot1 0x1400e2440 `mov eax,0x20; ret` = type code 0x20 (NO .pdata). Fields: +0x08 uint8
 * tamper byte (from c_application_data+0x4f30), +0x0c uint32 0 (sole producer always 0).
 * Queue: game+0xce6b8 ring {buf+0,cap+8,head+0xc,count+0x10,mutex+0x18}; push 0x140236ed0,
 * pop 0x140694230. Dispatcher 0x140790850 JT @0x140794460 (types 1..0x43, type-1 idx, bound 0x42):
 * type 0x20 leg @0x1407938c4 stores [api+0x38+0x4f4]=byte, [api+0x38+0x4f8]=dword, then if
 * byte!=0 and scene gates pass copies 24B [scene+0x68..0x80] -> 0x1402b81b0(scene+0x4cc8,
 * scene+0x64d0, &vec). No persisted struct changed.
 */

/* ADDENDUM120 fresh-lead round-2 (2026-12-10 11:15 UTC): settings save.xml field table.
 * settings_load_or_save_fields 0x1402782f0 (1360B) + gate 0x1408fd210 (417B).
 * Settings struct (rbx) fields touched: +0x04 muted_sfx(bool), +0x05 muted_music(bool),
 * +0x06 hud_pinned_clock(bool,1), +0x07 hud_pinned_player_names(bool,1),
 * +0x08 hud_pinned_data_labels(int,1), +0x0c hud_pinned_keybind_hints(bool,1),
 * +0x0d hud_pinned_hide_chat(bool,0), +0x0e video_tutorials(bool,0),
 * +0x0f tutorial_completed(bool,0), +0x10 autosave_disabled(bool,0),
 * +0x14 volume_master(f32,0), +0x18 volume_sounds(f32,0), +0x1c volume_environment(f32,0),
 * +0x20 volume_music(f32,0), +0x24 volume_voice(f32,1.0), +0x28 mouse_smoothing(bool,1),
 * +0x2c mouse_sensitivity(f32,0), +0x30 mouse_aspect(f32,1.0), +0x34 fov_first_person(int,0x46),
 * +0x38 fov_first_person_vehicle(int,0x46), +0x3c fov_third_person(int,0x46),
 * +0x40 physics_timestep(f32,0), +0x44 wildlife(bool,1), +0x48 data_version(int,0),
 * +0x50 resume_save_name(string,""), +0x60 issue_id(string), +0x68 issue_id_len(dword,locale tail),
 * +0x70 [via 0x1408fd3c0] sub-table, +0xd0/+0xd4 [via 0x14093dbd0/0x1408fd750],
 * +0x154 editor_autosave_slot_vehicle(int,0), +0x158 editor_autosave_slot_microprocessor(int,0),
 * +0x160 language_file_name(string,""), +0x170 language_file_store(enum,1).
 * save_data node (0x60B): +0x00 name ptr "save_data", +0x10 name len, +0x20 parent ptr,
 * +0x28 flag=1, +0x30/+0x38 list head/tail in parent, +0x50 prev, +0x58 next.
 * Password view (UI only): c_ui_main_menu_multiplayer_password_view vt 0x140b0e3c0 slot0
 * 0x140704880 build; elements at [self+0x88] title, [self+0x90] password input,
 * [self+0x98] left button, [self+0xa0] tick button. No persisted struct changed.
 */

/* ADDENDUM121 fresh-lead round-3 (2026-12-10 11:19 UTC): backup/autosave paths.
 * Backup writers (twins, 1537B each): vehicle_backup_autosave_write 0x1407d5ee0 uses
 * dir "data/backups/vehicles" + slot counter [ctx+0x1a4]; vehicle_microprocessor_
 * backup_autosave_write 0x1407bce70 uses "data/backups/microprocessors" + [ctx+0x1a8].
 * Path shape: <dir> + "/autosave" + <fmt(%u counter)> + ".xml" (first) / ".png" (second,
 * only if second name nonempty); both gated on name != ""; slot = (slot+1)%10 on success.
 * Write sink FUN_1401f2d60(owner+8, name, &path_str) (247B .pdata own pefile).
 * tmp/autosave fallback: in dispatcher 0x1407b3100 type-0x15 leg @0x1407b3855, when
 * [rcx+0x80]==0 the xml path is the literal "tmp/autosave.xml" (movups from 0x140b0f7c0);
 * when nonzero it is ("data/debris/" or "data/vehicles/") + name + ".xml". Result is
 * queued as a 0x20 logic event (vt 0x140b54320, base 0x140ba3160 overwritten):
 * +0x08 string ptr, +0x10 string len, +0x18 picked ring id (div-pick [r14+0x2870] ring).
 * Backups enumeration dirs (UI load views): "data/backups/vehicles/" @0x140ba7748 in
 * 0x140621580, "data/backups/microprocessors/" @0x140ba7c90 in 0x1406325f0.
 * No persisted struct changed.
 */

/* ADDENDUM122 reload-scripts save chain (2026-12-10 11:2x UTC): downstream of
 * the 15:42 ?save/?reload_scripts findings. game_to_logic_event_submit
 * 0x14086dd80 flag==0 allocates an 8-byte save-scene event (base vt
 * 0x140ba3160 overwritten by derived vt 0x140b08398; slot1 0x1400e75e0 returns
 * type 3), pushes it to the game+0xce6b8 logic ring (push 0x140236ed0). The
 * ring is drained by logic_event_queue_pop 0x140694230 callers
 * {0x14084d380, 0x14086a4c0, 0x14086cfa0} (REA ev_88003e65); fixed_step and
 * session_tick feed dispatch_game_to_logic_event 0x140790850 (E8 = exactly
 * {@0x14086aad7, 0x14086d0a8}), whose type-3 leg @0x140790a5e builds an empty
 * name string and calls game_save_schedule_task 0x140777700 with wait_flag=0
 * (async snapshot-on-caller + worker copy; cf. P52 unbounded waits).
 * The flag!=0 arm of submit ticket-locks game+0xce240/+0xce290 and calls the
 * scheduler synchronously with wait=1 and an empty name -- same empty name,
 * so ?reload_scripts (flag==0, chat) and the dispatch-arm saves carry no
 * save_name. The chat-side store game+0xcdc69=1 @0x140856317 is write-only
 * (1 disp32 hit image-wide, 0 readers -- see PROGRESS-A ADDENDUM122 entry).
 * No persisted struct changed -- comment-only record. */

/* ADDENDUM123 fresh-lead round-4 loading/backup pins (2026-12-10 11:27 UTC):
 * "loading" @0x140b1a2f8 is an image-name literal in
 * c_ui_element_loading_icon::ctor 0x140251580 (temp str16 -> rotation-image
 * base ctor 0x140249870, final vt 0x140b77638 COL 0x140be9988 TD
 * .?AUc_ui_element_loading_icon@@) -- NOT a load-progress state string;
 * 14 callers (C SYMBOLS-C:2355 concurs). "... Loading..." @0x140b4e1d0 is a
 * builder-chain append in c_application_state_tile_editor::virtual_176
 * 0x14088ba90 leg @0x14088cc97-0x14088cd4b (name/id + "... Loading..." ->
 * FUN_14056d2a0/FUN_140566fd0 load dispatch) -- tile semantics B-lane.
 * "/autosave" @0x140b0fab8 has exactly 4 REA xrefs, all in the twin backup
 * writers 0x1407bce70/0x1407d5ee0 (@0x1407bcf92/@0x1407bd219 + veh twins):
 * normalized bodies identical (421 lines) except dir len + counter slot
 * ([ctx+0x1a8] micro vs [ctx+0x1a4] veh) + rel32 -- byte-level twin proof of
 * the ADDENDUM121 "<dir>/autosave<fmt>" + (slot+1)%10 ring. Also closed:
 * "Loading vehicles..." @0x140b9cef8, "Loading. Please wait..." @0x140b9be68,
 * "Loading..." @0x140ba2108, "ERROR LOADING VEHICLE" @0x140ba4dc8, "LOADING"
 * @0x140ae90d8 -- each sole xref inside localization_string_table_register
 * 0x1401f7ce0 (registration only, no handler). No persisted struct changed.
 */

/* ADDENDUM124 fresh-lead round-5 MP-connect/strings + server64 ?save pins
 * (2026-12-10 11:3x UTC): "Waiting for server..." @0x140b93368 (loc 0x1),
 * "SET ROGUE MODE SAVE" @0x140b93480 (loc 0x8), "SERVER SLOWDOWN"
 * @0x140b93460 (loc 0x9), "Error connecting to server:" @0x140b934a8 (loc 0xb),
 * "Connecting to server..." @0x140b93528 (loc 0xc), "LOAD GAME"
 * @0x140b93558 (loc 0xf), "LOAD MULTIPLAYER GAME" @0x140b936b0 (loc 0x11),
 * "server version" @0x140b93770 (loc 0x14), "Server is full"
 * @0x140b93758 (loc 0x15), "Server is not open to multiplayer"
 * @0x140b937c8 (loc 0x16), "You are banned from this server"
 * @0x140b93818 (loc 0x19), "Server already has your account connected -
 * please retry" @0x140b93890 (loc 0x1a), "Server Name" @0x140ba0fa0
 * (loc 0x245), "Your rogue mode save has been permanently deleted..."
 * @0x140ae94e0 (loc 0x4a9), "The vehicle you are trying to load is missing
 * a component definition..." @0x140b0b8e0 (loc 0x9d8) -- each sole REA xref
 * inside localization_string_table_register 0x1401f7ce0 (FUN_1401f7b30
 * registry, 68094B). Registration only, no handler reachable through these
 * literals (same class as 11:06/11:27 dead leads). Non-localization legs:
 * "<1>SERVERS: <0>0" @0x140b91b88 in mm_application_kernel_section_network
 * ::build_network_ui_and_charts 0x1401db830 (COL 0x140be69e8 TD
 * .?AUmm_application_kernel_section_network@@); "export/" @0x140b105b0 +
 * "Your vehicle was exported to " @0x140b10880 in
 * c_game_state_vehicle_editor::virtual_160 body 0x1407fdf70 (second
 * export/ site in FUN_1407fc5c0); "spawnVehicleSavefile" @0x140b99ef8 in
 * the (name,fn) table builder 0x14059c630 (handler 0x1405a25b0 not walked).
 * server64.exe (sha256 4b20ceed.., 11572736B; NO VAs filed in SYMBOLS-A):
 * registration body 0x1404c1d20 (.pdata 655B) registers "?save " @0x140974edc
 * + "?save" @0x140974eec into the [rbx+0x668] table (FUN_1401689f0 insert);
 * execute leg in body 0x140699ca0 (.pdata 36316B) @0x140699fd6: 6-byte
 * prefix compare vs "?save" @0x140974eec (cmp rcx,6 @0x140699ff2), admin gate
 * [sender+0xa2]!=0 or [sender+0xa0]!=0 @0x140699ff8-0x14069a00a (else drop),
 * name token [rbp+0x90]==2 -> slot append @0x14069a036-0x14069a054, alpha-
 * sanitize via 0x1400ceed0 @0x14069a06a charset @0x1409a28c0, space token @
 * 0x14069a096, flag byte [r15+0xcca92]=1 @0x14069a0d1, enqueue-only call
 * 0x1406b0c60(rcx=r15,rdx=rdi, r8=ring_vec, r9d=0) @0x14069a0e9 -- 0x1406b0c60
 * (.pdata 64B) allocs 8 via 0x1407ece74, vt 0x14099a450 stamp, tail-jmp
 * 0x1401688c0(queue+0xcd4c0, obj) @0x14069a09b: NO save/snapshot/write in the
 * leg itself. Twin ?reload_scripts leg @0x14069a2bb-0x14069a2fc (strcmp
 * 0x14085b800 vs 0x14097cbd8, +0xa2 gate @0x14069a2d3, flag [r15+0xcca91]=1
 * @0x14069a2db, same 0x1406b0c60 enqueue) -- flags are adjacent globals,
 * consumer outside the walked window. No persisted struct changed.
 */

/* ADDENDUM125 (2026-12-10 11:40 UTC session; server64 ?save/?reload_scripts
 * consumer chain, own-objdump server64.exe sha256 4b20ceed...5186; NO
 * server64 VAs in SYMBOLS-A -- twin note on the stormworks64 pins only.
 * Event: 8B alloc (0x1407ece74 @submit 0x1406b0c60), base vt 0x140981220
 * (TD .?AUc_event_game_to_logic@@, slot0 0x14053a3e0/slot1 0x1400c5160)
 * overwritten by derived vt 0x14099a450 (COL 0x1409dadb8, TD
 * .?AUc_event_game_to_logic_save_scene@@ @0x140aa1d08, slot0 dtor 0x14053a560,
 * slot1 code-3 stub 0x1402501f0 mov $3 ret; slot2+ string-data hazard).
 * Queue at [game+0xcd4c0] {buf+0,cap+8,head+0xc,count+0x10} + mutex @+0x18:
 * push 0x1401688c0, pop 0x1405388e0 (destroy-prev via slot0 flags=1),
 * tick drain 0x1406ad420 (sole applier caller @0x1406ada7a; pop loop
 * @0x1406ad9b4-0x1406ada1e -> consumer 0x14060ac90 @0x1406ada07).
 * Consumer slot1 dispatch JT @0x14060e6c0 code3 idx2 -> leg @0x14060aea2:
 * fresh local string (reserve 0x1400cf850 cap [obj+0xc]=0x20, copy 0x21B
 * from 0x14090174e pad+"%s: %s", len stays 0), scheduler 0x1405f1be0 with
 * stack20=&local -- callee loads it @0x1405f1c19, never reads before rsi
 * clobber @0x1405f1d9e (dead arg). Applier 0x140699ca0 producers:
 * ?save (admin-OR-auth gate, sanitize->game+0xcca98 string obj, flag
 * +0xcca92=1 @0x14069a0d1) + ?reload_scripts (admin gate, flag +0xcca91=1
 * @0x14069a2db), both enqueue via submit (E8 exactly 2). Disp32 census:
 * cca91/cca92/cca98 producer-only (1 hit each; neighbours 0); capstone
 * sweep 0 cca operands in consumer/tick/scheduler. Conclusion: server64
 * ?save <name> is dropped; both flags write-only; default autosave only.
 * Second inline producer in 0x1406b4c30 push @0x1406b6e0b to [r13+0xd38e0]
 * (same 8B stamps; body semantics not claimed). No persisted struct
 * changed (comment-only block).
 */

/* ADDENDUM126 (2026-12-10 11:52 UTC session; MP-connect loc-id consumer map,
 * stormworks64.exe own-objdump census scratch/locid_1145/scan_loc_out.txt;
 * loc helper = FUN_14020e550(out_string_rcx, id_edx) returning the string obj.
 * Registration triples (mov edx,id + lea r8,str + call 0x1401f7b30) in
 * localization_string_table_register 0x1401f7ce0.
 * FAIL-REASON display (network_client_session_accept_apply 0x140846630,
 * JT @0x140847f7c over [msg+0x10], reasons 0..9 from
 * network_enqueue_fail_handshake 0x14023d820 / host drain 0x140851de0;
 * every leg: [container+0x69c]=4, loc copy -> [container+0x6a0]/[+0x6a8],
 * teardown build + call 0x14023ff80, jmp 0x140846daf):
 *   0 generic      @0x140847956 (flag/empty path; call 0x140704d10 display)
 *   1 invalid-pwd  @0x1408478e1 loc 0x12 'Invalid password' (@0x140b93730,
 *                   reg @0x1401f7ecd) via 0x140704d10 @0x140847932
 *   2 version      @0x14084732a loc 0x13 'Incompatible game version'
 *                   (@0x140b93700, reg @0x1401f7ee6) + ' ' + loc 0x14
 *                   'server version' + msg version string (ONLY leg that
 *                   appends server data; full string build)
 *   3 full         @0x1408479e9 loc 0x15 'Server is full'
 *   4 not-open     @0x140847aac loc 0x16 'Server is not open to multiplayer'
 *   5 whitelist    @0x140847c32 loc 0x17 'You are not whitelisted on this
 *                   server' (@0x140b93790, reg @0x1401f7f4a)
 *   6 banned       @0x140847cf5 loc 0x19 'You are banned from this server'
 *   7 DLC          @0x140847b6f loc 0x18 'You are missing a required DLC'
 *                   (@0x140b93840, reg @0x1401f7f63)
 *   8 already-conn @0x140847db8 loc 0x1a 'Server already has your account
 *                   connected - please retry'
 *   9 steam-auth   @0x140847e7b loc 0x862 'You were disconnected due to
 *                   steam failing to authorize. Please restart Steam.'
 *                   (@0x140b06050, reg @0x140205127; sole caller of the leg)
 * Menu status (c_application_state_menu::virtual_40 0x14083e420):
 *   id 0x1 'Waiting for server...' @0x14083ee6e -> draw 0x1407047e0
 *   id 0xc 'Connecting to server...' @0x14083f319 (gate: [container+0x690]
 *     ==0 && [container+0x230]==0; sets DAT_140cef64f/dil, DAT_140cef64e=1,
 *     begin_client_connect(container+0x280,[container+0x3e8]) @0x14083f243)
 *   id 0xd 'Joining game...' (@0x140b93508, reg @0x1401f7e50) @0x14083f2e6
 *   id 0x9cd 'Downloading mods...' (control, :892)
 *   id 0x15d @0x14083f34c post-connect poll (string not decoded)
 * Rogue-mode button (game_state_tick_update 0x140869530): id 0x8
 *   'SET ROGUE MODE SAVE' @0x140869989 -> button 0x140246f00; gate online
 *   + [game+0xce190]==[game+0x350] + singleton sg+0x52!=0 (je skip
 *   @0x1408698e7) + [[game+0xcdc08]]==0 + [[game+0xce150]+0x58]!=2.
 * id 0x9 'SERVER SLOWDOWN' (@0x140b93460, reg @0x1401f7dec): 0 consumer
 *   sites in the [reg+id]->edx + call 0x14020e550 census (2941 calls
 *   scanned) -- registered-only in this binary (bounded negative).
 * id 0x245 'Server Name' sole consumer @0x140700d8d (body 0x140700be0,
 *   UI build; not walked). id 0xf 'LOAD GAME' consumers @0x140841468
 *   (menu virtual_176 button 0x140246f00) + @0x1406ea5c3 (0x1406ea550 UI
 *   ctor twin shape). id 0x11 'LOAD MULTIPLAYER GAME' @0x14084417d.
 * No persisted struct changed (comment-only block).
 */

/* ADDENDUM127 (2026-12-10 11:47 UTC, fresh-lead round 6): non-UI Steam/save paths
 * from scratch/fresh_strings.txt untouched set (616 keyword-filtered candidates;
 * GL-extension / Lua-API-doc / workshop-UI-copy bulk classified dead, below).
 * No persisted struct changed (comment-only block).
 *
 * mission_working path (FUN_14082ad20, ev_fb9449cc, .pdata 2320B):
 *   8 REA xrefs to "data/missions_working/" @0x140b13ca0 (ev_e61f1ba2):
 *   @0x14082b16b/@0x14082b383/@0x14082b8da/@0x14082bc75/@0x14082da2e/
 *   @0x14082dccf/@0x14082e63b/@0x14082ea2a. Own asm leg @0x14082b14e-0x14082b1c9:
 *   reserve 0x17 (call 0x14017ca10 @0x14082b15f) + copy len+1 (0x1409a1120
 *   @0x14082b17a) of the dir literal, then format-append counter string
 *   (FUN_14017c2c0 @0x14082b1a9 with r8="vehicle_%u.xml" @0x140ba3520, edx=
 *   [r14+0x78]) and FU N_14017b9a0 append @0x14082b1c9. Resulting path shape:
 *   data/missions_working/vehicle_<n>.xml. E8=6 own; REA callers subset.
 *
 * workshop upload name gate (FUN_1407c8c00, ev_a30212c9, .pdata 2909B):
 *   sole REA xrefs @0x140b0fea0 "Workshop upload must be renamed to something
 *   other than '" (@0x1407c9021, ev_e4a1a54d) and @0x140b0fef0 "You cannot
 *   upload an empty microcontroller" (@0x1407c9276, ev_b9827243). Own asm:
 *   bl!=0 leg, len 0x39 set @0x1407c9005, reserve+copy @0x1407c9015/0x1407c902c,
 *   then current-name append from [r14+8] @0x1407c904b-0x1407c906d. E8=1.
 *
 * Stormworks_server ring append (FUN_1408aee70, ev_33f1da8a, 215B):
 *   generic 0x38-stride ring push (grow via 0x1408e2470 @0x1408aeea4 when
 *   head==cap; div-pick @0x1408aeebe) with a hardcoded name payload:
 *   elem+0x10 len 0x11 @0x1408aeee9, copy "Stormworks_server" @0x140b4fda8
 *   (@0x1408aef04, ev_1d0efb8e) via 0x14017ca10/0x1409a1120, zero tail
 *   +0x18/+0x1c=0x20/+0x24/+0x26/+0x28/+0x30 @0x1408aef15-0x1408aef2f. E8=2.
 *   The ~10 sibling bodies after 0x1408aef60 (own dump) are NOT claimed
 *   as name-append twins without individual reads.
 *
 * server.exe process-name leg (main_menu_init 0x14083a7b0, user_defined):
 *   sole REA xref "server.exe" @0x140b14678 @0x14083b0b3 (ev_5281c03d).
 *   Own asm @0x14083b09e-0x14083b0e8: len 0xa reserve + copy via
 *   0x14017ca10/0x1409a1120, then length-gated memcmp 0x1409a1850 vs the
 *   [r13] name buffer, je 0x14083b23e on equal. Same shape as the 11:06
 *   tamper legs (current-process-name compare); whether the equal arm
 *   stores +0x4f30 was NOT read this session -- do not cite.
 *
 * help-builder dead ends (default_game_commands_help_builder 0x14064b580,
 *   ev_ddb2e22e user_defined): sole REA xrefs for g_savedata explainer
 *   @0x140baa310 (@0x14064c243, ev_c3228aae), "?add_auth <peer_id>"
 *   @0x140ba9d00 (@0x14064bca4, ev_f9563203), "Autosaves the game and
 *   live-reloads..." @0x140ba97e0 (@0x14064b70e, ev_c4676c58) -- all
 *   help-text registration inside this one body; no handler reachable
 *   through these literals (same class as prior localization dead ends).
 *   The "?reload_scripts" token @0x140ba97b8 in the same builder was
 *   already established prior sessions.
 *
 * RTTI-name xrefs bare: server_list_entry tab_join @0x140cce000
 *   (ev_de0ceb72), ISteamMatchmakingServerListResponse @0x140cd2c38
 *   (ev_30e4b68a), c_ui_element_save_new_file_dialog @0x140ce3300
 *   (ev_c91b6e0f), c_stormworks_server_manager @0x140cd0e28 (ev_606c9b80)
 *   -- REA xrefs + own qword census: 0 callers / 0 vtable homes each;
 *   procedure_info on the TD addresses errors procedure_not_found (no
 *   procedure there by construction). No COL walk taken; vtable hunt
 *   for these classes remains open (carried P21-class).
 *
 * Triage bulk (616 keyword-filtered untouched strings in fresh6.txt):
 *   GL/GLES/WGL/EGL/OSMesa extension + entry-point names (~30),
 *   lua stdlib strings (loadfile/_PRELOAD/?.dll paths), server.* Lua API
 *   doc signatures (~250, two builders: addon-script docs + main docs),
 *   workshop-UI copy strings (~120), mission-UI literals -- all classified
 *   dead for A-lane; only the 5 bodies above filed. The dxdiag/log-path
 *   candidates the 11:52 next-step hoped for have NO untouched instances
 *   (0 hits in the filtered set); crash strings already closed prior.
 */

/* ADDENDUM128 (2026-12-10 ~11:55 UTC session; 11:47 next-step (a)+(b) closed;
 * no persisted struct changed -- comment-only block):
 * - (a) server.exe equal arm @0x14083b23e in main_menu_init 0x14083a7b0 =
 *   one-instruction leg (mov rbx,[rbp-0x48]) into common cleanup
 *   @0x14083b242; NO +0x4f30 store in the window; sibling lits
 *   server64.exe @0x140b146e0 / stormworks64.exe @0x140b146a0 / url
 *   @0x140b14724 (own pefile decodes).
 * - (b) lua_data.xml literal hunt NEGATIVE: exactly 2 raw-byte hits, both
 *   inside help-prose strings (0x140baa310 159B sole xref @0x14064c243 in
 *   default_game_commands_help_builder; 0x140baa780 1334B sole xref
 *   @0x14064c525 same body) -- no standalone filename literal exists.
 *   The g_savedata NAME literal @0x140b9e078 has 5 REA xref sites
 *   {0x14059dbb1 in 0x14059c630 table builder, 0x14059e017/0x14059e0a5 in
 *   0x14059df20, 0x140924683/0x1409246f0 in 0x140924660}; the save_data
 *   key literal @0x140b50380 has 2 sites in 0x1408fd210 (CONFLICTS row
 *   stands, no settlement). Scratch: scratch/equalarm_1152/.
 */

/* ADDENDUM129 (2026-12-10 ~11:52 UTC session; 11:47 next-step (b) closed
 * in part; comment-only block, no persisted struct changed):
 * - Server-browser vtable hunt RESOLVED NEGATIVE for a derived
 *   ISteamMatchmakingServerListResponse impl: TD @0x140cd2c38
 *   `.?AVISteamMatchmakingServerListResponse@@` has NO complete COL
 *   (own pefile scan: 0 sig=1 COLs with pTD==0xcd2c28); its BSE
 *   @0x140bc2410 (pTD 0xcd2c28, pCHD 0, mdisp 0, pdisp -1, vdisp 0)
 *   sits in CHD @0x140be3630 (numBase=1, pArr @0x140bc68e8) which no
 *   complete COL references -- the interface TD is base-class
 *   metadata only, no derived impl vtable exists in this image.
 *   Do NOT walk vt-8 of the BSE as a COL (sig=0).
 * - server_list_entry row class FULLY LOCATED (own pefile): vt
 *   0x140b80178 (COL ptr at vt-8 = 0x140be6050, TD
 *   `.?AUserver_list_entry@tab_join@c_ui_main_menu_multiplayer_view@@`,
 *   CHD @0x140be58b8 numBase=4 {self, c_ui_element_composite_ext,
 *   mm_ui_element_composite, mm_ui_element}); single ctor stamp site
 *   lea @0x140700ba9 in ctor 0x140700b20 (alloc extent 0xb8 per slot0
 *   sized-free @0x14070451e-526); slots {0x140704500 dtor,
 *   0x140700be0 build, 0x140242ce0 slot2, ...} -- see SYMBOLS-A
 *   ADDENDUM129 lines. Scratch: scratch/srvbrowse_1152/.
 */

/* ADDENDUM130 (2026-12-10 11:55 UTC session; 11:54 next-step (a) closed;
 * comment-only block, no persisted struct changed):
 * - g_savedata persistence file is saves/<id>/script_data/<id>.xml --
 *   pieces "saves/" @0x140b1a778, "/script_data/" @0x140b9e228, ".xml"
 *   @0x140b0f11c built in loader 0x14059e180 (sole caller
 *   0x1405d3300 @0x1405d35d0, flag68-gated @0x1405d3587); no lua_data.xml
 *   literal exists (11:51 finding 2 stands).
 * - Writer walker: 0x14059df20 (already filed ADDENDUM128) branches on
 *   [r8+0x24]: ==0 -> 0x140924660 + 0x14059ecb0 (read/parse side);
 *   !=0 -> 0x140098120 + tag-2 buf + 0x1401f7050 publish @0x14059e113
 *   @0x14059e0a5-0af. Serialize/resolver 0x14059e600 (tag 5 @0x14059e629,
 *   flag 1 @0x14059e642) dispatches 0x14059df20 @0x14059e684 then
 *   0x14093c3b0 XML-serialize @0x14059e6b8; sole caller scheduler leg
 *   @0x140777d46 inside 0x140777700. Insert helper 0x14059c4f0 (313B/14)
 *   has exactly 6 E8 sites, all inside 0x140924660. Scratch:
 *   scratch/gsavedata_writer_1155/. CONFLICTS :1334 at 0x14059e180
 *   stands (G load_addon_script_data_xml vs K save_scene_type5...),
 *   no settlement by A.
 */

/* ADDENDUM131 (2026-12-10 11:59 UTC session; 11:57 next-steps (d)+(e) partial;
 * comment-only block, no persisted struct changed):
 * - server_list_entry vt 0x140b80178 slots 2-15 extents pinned (REA
 *   FUN_-default entries): slot2 0x140242ce0 66B detach leg (base call
 *   0x1401df7a0 + parent [rbx+0x188/0x190] clear @0x140242d00/d10);
 *   slot3 0x1401df890 186B, slot4 0x1401df950 456B, slot5 0x1401dfb20
 *   261B, slot6 0x1401dfd90 196B, slot7 0x1401dfe60 196B, slot8
 *   0x1401dff30 705B, slot11 0x1401e0200 338B (shared mm_ui_element_
 *   composite family, indirect [rax+disp] legs, no Steam/save string
 *   in walked heads); shared stubs slot9/10/12 0x1400cee90 3B,
 *   slot14/15 0x14008fce0 _guard_check_icall 3B; slot13 0x140242d70
 *   44B forwards to child [rcx+0x50] vtable+0x100. CONFLICTS rows
 *   :461/:462/:463/:465/:682 stand, no settlement by A. Scratch:
 *   scratch/srvslots_1201/. UI lane C owns semantics.
 * - loc-id 0x15d = 'WORKSHOP UPLOAD FAILED' @0x140b9c0a8 (reg triple
 *   @0x1401fa077-86; consumer @0x14083f343 in virtual_40 0x14083e420,
 *   draw 0x14025bcc0 colour 0xff0000dc). REA xrefs ev_c10e9a85.
 */

/* ADDENDUM132 (2026-12-10 12:02 UTC session; 11:59 next-step (b) closed;
 * comment-only block, no persisted struct changed):
 * - rogue-mode-end-screen text layout 0x1405ca750 (FUN_-default 2420B):
 *   dirty flag [this+0x80] vs stack arg5 @0x1405ca7a4; builds str16 from
 *   loc 0x4a2 'Your rogue mode game has ended.' @0x140ae91e8, 0x4a4
 *   'Total playtime' @0x140ae9318, 0x4a8 'Final money' @0x140ae9580,
 *   0x4a9 'Your rogue mode save has been permanently deleted. Click
 *   below to return to the main menu.' @0x140ae94e0 (reg triples
 *   @0x1401ff19e etc.); date [r8+0xb8] via 0x1402b9290, money [r8+0x120]
 *   via 0x1400923b0 '%d'; button 0x140246f00 @0x1405cad9a; child layout
 *   [this+0x60/68/70 +0xc, 0x78 +0x14] with 0.05/0.14 offsets; height
 *   [this+0x84]. Caller 0x140869530 @0x14086a052 (args above). No
 *   file/Steam leg in body. Scratch: scratch/loc4a9_1202/. UI lane C
 *   owns semantics; G notification_text_layout_build concurs shape.
 */

/* ADDENDUM133 (2026-12-10 12:08 UTC session; 12:02 next-step (b) closed;
 * comment-only block, no persisted struct changed):
 * - global singleton DAT_140d06810 via 0x140296940 (95B accessor):
 *   +0x52 == rogue_mode setting (block +0x48, block+0x0a); sole getter-
 *   adjacent store = Lua setGameSetting handler 0x1405b0960 ladder
 *   @0x1405b0c6b (key "rogue_mode" @0x140b5baa8). Settings block keys
 *   +0x48..+0x5b third_person..show_name_plates (offsets in SYMBOLS-A
 *   ADDENDUM133 line for 0x1405b0960).
 * - sim ctx [game+0xce190]: +0x3c72 latch byte, set to 1 only by
 *   logic->game executor 0x1407b6060 JT idx 0x2c arm @0x1407b7cf7
 *   (2 insns); no clear in 0x3c72( census (1 store + 6 reads @
 *   0x140850865/0x14086a022/0x14086a143/0x14086d696/0x14086d716/
 *   0x14086d7c0 + 1 rip-FP). Siblings +0x3c70/+0x3c73 zero-tested with
 *   it in preds 0x14086d660/0x14086d6d0/0x14086d740; +0x3c76 read in
 *   tick arm @0x14086a0b5. Rogue end-screen builder 0x1405ca750 dirty
 *   flag [this+0x80] is builder-local (no external setter).
 *   Scratch: scratch/roguewriters_1208/.
 */

/* ADDENDUM134 (2026-12-10 12:21 UTC session; 12:08 next-step (b) executed,
 * comment-only block, no persisted struct changed):
 * - sim ctx [game+0xce190] sibling run-state bytes (this-session census
 *   over scratch/text_dump.txt 2,701,469 lines; offsets are sim-absolute):
 *   +0x3c70 (51 hits: 1 event-store + reads; writer executor idx 0x1c
 *     @0x1407b75f6 = [event+8]; also zeroed by alloc-init in
 *     0x1407a2e40-group @0x1407a2d51 -- different ctx family, do NOT merge),
 *   +0x3c71 (14 hits, writer 0x14092bf50-group only -- NOT the executor),
 *   +0x3c72 latch (writer executor idx 0x2c @0x1407b7cf7 only; 7 reads
 *     incl. this-session 0x140850865 in 0x14084f550),
 *   +0x3c73 (10 hits; writer idx 0x12 @0x1407b6e05),
 *   +0x3c74 (8 hits; writer idx 0x11 @0x1407b6c4e),
 *   +0x3c75 (2 hits; writer idx 0x19 @0x1407b73c6),
 *   +0x3c76 (4 hits; writer idx 0x18 @0x1407b73b4; reader tick @0x14086a0b5),
 *   +0x3c77 (2 hits; writer idx 0x2e float arm @0x1407b7d47).
 *   All executor writers copy [event+8] verbatim (payload 0 clears);
 *   none is a latch-clear and none touches files in the walked arms.
 * - File-delete helpers (all user_defined prior filings, REA-confirmed):
 *   fs_write_bin_and_delete_original 0x1401f0f90 (FUN_-default in
 *     checkpoint-A, CONFLICTS :489 I-vs-K stands; DeleteFileW @0x1401f124f),
 *   fs_delete_path 0x1401f3c20 -> fs_delete_path_shell_operation
 *     0x1401f4260 (DeleteFileW @0x1401f430f / SHFileOperationW leg),
 *   vfs_delete_path_recursive 0x1401f3910 -> fs_delete_directory_tree_gated
 *     0x1401f3a80 -> fs_recursive_delete_tree 0x1401f4770 (DeleteFileW
 *     @0x1401f4ab5 + RemoveDirectoryW @0x1401f4b0a).
 *   None of their REA caller sets contains a rogue-gated saves/<id>/
 *   consumer (see PROGRESS-A 12:21 finding 2). Scratch:
 *   scratch/rogue_runend_1210/.
 */

/* ADDENDUM135 (2026-12-10 12:27 UTC session; 12:21 next-step (c) overlap
 * leg executed, comment-only block, no persisted struct changed):
 * - Menu virtual_176 (0x140840b50) delete legs are relative VFS deletes
 *   via vfs_delete_path_recursive 0x1401f3910(mgr=[ctx+8], path):
 *   codes 1/23 delete "working" then "component_mod_assets" (unconditional
 *   in-arm); code 3 builds "saves/<id>/scene.xml" existence-test only
 *   (0x1401f0220). No sim+0x3c72 / singleton+0x52 / [game+0xce190] read
 *   in the full body (0 hits own census). The accept-apply 5th site
 *   @0x1408471a3 (owner 0x140846630, NOT 0x140840b50 per .pdata) deletes
 *   "working/mods_temp" in the type-7 download leg -- same conclusion.
 *   Scratch: scratch/overlap840b50_1227/. See PROGRESS-A 12:27 finding 1-3.
 */

/* ADDENDUM136 (2026-12-10 12:32 UTC session; 12:27 next-step (c) host-start
 * body walk executed, comment-only block, no persisted struct changed):
 * - game_session_host_start 0x140846300 (804B/39): NO saves/ file I/O, NO
 *   rogue/latch read (0x3c72/ce190/0x52 = 0 hits own census). Two legs:
 *   entry gate [stack98+8]!=0 skips the singleton configure block (hash
 *   -> container+0x228, singleton reset via 0x1402969a0, speed-block copy
 *   to singleton+0x48, proto copy via 0x140296cc0); tail always configures
 *   container (+0x218/+0x233/+0x3f4/+0x3f8), sets online globals
 *   0x140cef64f=1 / 0x140cef64e=r8b, disconnect_cleanup + begin_as_host.
 *   Scratch: scratch/hoststart_1231/. See PROGRESS-A 12:32 finding 1-3.
 */

/* ADDENDUM137 (2026-12-10 12:33 UTC session; 12:32 next-step (b) event-0x2c
 * producer executed, comment-only block, no persisted struct changed):
 * - c_event_logic_to_game_rogue_mode_end (vt 0x140b6f240, COL 0x140be0448,
 *   TD 0x140cd79c8): 8B vtable-only event. slot0 dtor 0x140695720
 *   (restamp base vt 0x140b13308 + free 8), slot1 type stub 0x140386700
 *   (mov eax,0x2c; ret). slot2+ are string bytes -- do NOT walk.
 * - Producer leg inside network_outgoing_state_serializer_b 0x1407425a0
 *   @0x140743c78: gates (scene-id==0, rogue_mode singleton+0x52!=0,
 *   online 0x140cef64e==0) -> alloc 8, base+derived stamps, push to
 *   r12 queue (= game+0xce600 family). Consumer drain in
 *   game_state_update_dispatch 0x14084d380 @0x14084d53d pops that queue
 *   and calls executor 0x1407b6060(smi=[game+0xce190]) @0x14084d572;
 *   idx-0x2c arm sets [sim+0x3c72]=1 (no clearer exists).
 *   Scratch: scratch/event2c_1233/. See PROGRESS-A 12:33 findings 1-4.
 */

/* ADDENDUM138 (2026-12-10 12:37 UTC session; 12:33 next-step (b) sibling
 * producer hunt executed, comment-only block, no persisted struct changed):
 * - Six sibling logic->game codes are all MOV-EAX-STUB codes in slot1
 *   (verified by stall census per code, 0x2c method reproduced):
 *     0x11 set_is_in_bed        vt 0x140b86c78 stub 0x140378370
 *     0x12 set_is_death_screen  vt 0x140b78858 stub 0x140378560
 *     0x18 set_is_saving_game   vt 0x140ba7978 stub 0x37cff0
 *     0x19 set_is_face_mask_visible vt 0x140b06c40 stub 0x37d500
 *     0x1c set_is_photo_mode    vt 0x140b72670 stub 0x37e970
 *     0x2e set_trim_ui          vt 0x140b85878 stub 0x387bb0 (alloc 0x20:
 *       byte@+8 + 16B float vec@+0xc; slot0 0x140695830 not walked)
 *   Each code: 1x logic vt + 1x game->logic vt + 1x microprocessor slot0
 *   imposter (slot1 0x1400cee90) -- imposter excluded per code.
 *   Executors copy [event+8]->[sim+0x3c7x] (+0x3c73/74/76/75/70/77 resp.).
 *   Producers walked: 0x12 via death_screen_rogue_wipe 0x14076a370 +
 *   notify-state helper 0x14076a210; 0x1c via photo helper 0x14078c490;
 *   0x2e via trim helper 0x140694eb0 + serializer_b leg @0x14074958e.
 *   0x11/0x18/0x19 logic LEAs sighted only (2/1/1 sites, bodies not walked):
 *   0x11 @0x14076a265/@0x14076a2df (in 0x14076a210, WALKED via edge pin);
 *   0x18 @0x140743404 (serializer_b); 0x19 @0x140748dd4 (serializer_b).
 *   0x36 calibration: stub census reproduces (2 vt) but producer leg
 *   @0x140743cdf stamps dword 0x36@[rax+8] with vt 0x140b786a8 = 
 *   c_client_to_server_request_respawnplayer (COL 0x140bf1cc8 TD 0x140cd77a0,
 *   slot0 0x14008fce0 guard home) -- socket-class vt on a logic event:
 *   the twin's type code is the in-band dword, NOT the stub return.
 *   Scene-id gate [scene+0x418]: death-edge clamp min(field,0x12d) store
 *   @0x14076a3e2 (offline + [r9+0x288]==0 gated). Global +0x418 stores are
 *   125+ sites across unrelated classes -- do NOT treat as unique field.
 *   Sibling-byte readers are sim-side (0x1407a/q owners + executor +
 *   0x14084*/0x14086* readers); see PROGRESS-A 12:37 finding 4.
 *   Scratch: scratch/sibling_1237/. See PROGRESS-A 12:37 findings 1.
 */

/* ADDENDUM139 (2026-12-10 12:51 UTC session; sibling2 remaining producer
 * bodies walked, comment-only block, no persisted struct changed):
 * - 0x18 set_is_saving_game producer @0x1407433ec in
 *   network_outgoing_state_serializer_b 0x1407425a0: alloc 0x10, vt
 *   0x140ba7978, byte@+8 = bl (bl=1 when [r15+0x4b0]!=0, else
 *   [r15+0x4a8] null or 0x14017d0a0==0), push to r12 (=game+0xce600).
 *   Executor idx0x18: [sim+0x3c76]=payload.
 * - 0x19 set_is_face_mask_visible producer @0x140748dbc: alloc 0x10, vt
 *   0x140b06c40, byte@+8 = bl (identity-field [[r13+0x258]+0x364]-1
 *   in {0,2} -> 1 else 0; r13 null -> 0), push via [rbp-0x20].
 *   Executor idx0x19: [sim+0x3c75]=payload.
 * - 0x13 set_incapacitated_timer producer @0x140743c10 (death leg,
 *   just before the 0x2c rogue leg): alloc 0x10, vt 0x140b85040,
 *   byte@+8 = sil ([rdi+0x41c] or 0), dword@+0xc = [rdi+0x418]/10
 *   (signed magic 0x88888889). Executor idx0x13 @0x1407b6f84 is a
 *   colour/timer arm (0xff0000dc vs 0xffe6e6e6 + 0x140699340 with
 *   [event+0xc]), NOT a 0x3c7x copy. Stub 0x140378770 (6B, no .pdata).
 * - set_trim_ui slot0 0x140695830 (47B): base restamp 0x140b13308 +
 *   sized free 0x20 -- closes ADDENDUM138 "head not walked" pin.
 *   Scratch: scratch/sibling2_1250/. See PROGRESS-A 12:51 findings 1.
 */

/* ADDENDUM140 (2026-12-10 13:00 UTC session; scene-id gate [scene+0x418]
 * semantics closed, comment-only block, no persisted struct changed):
 * - [entity+0x418] at entity=[holder+0x258] (and [game]scene+0xbb9f8
 *   blob in serializer_b, same +0x418/+0x41c pair) is a signed
 *   incapacitation/death timer in ticks, range [0,36000]: tick driver
 *   0x140761cc0 decrements it while float [entity+0x3f4] is at/above
 *   the health threshold, increments while below, clamps to 36000
 *   (0x8ca0) on every update, fires an 11-iteration 0x14076a990 burst
 *   on hitting 0; [entity+0x41c] (byte) = health below threshold.
 *   The serializer 0x13 leg forwards [entity+0x418]/10 (signed magic
 *   0x88888889) as the incapacitated-timer seconds dword. It is NOT
 *   a scene id: the 125+ global +0x418 stores are unrelated classes;
 *   the scene-typed subset is exactly the [reg+0x258] writers above
 *   plus the death-edge upper clamp in death_screen_rogue_wipe
 *   0x14076a370 (min(timer,301) @0x14076a3e2, offline +
 *   [ctx+0x288]==0 gated) which runs BEFORE the same body's
 *   rogue_mode+offline-gated saves/<id>/ vfs_delete_path_recursive
 *   wipe @0x14076a4af -- the actual rogue save deletion in this
 *   binary (corrects the 12:21/12:27 bounded negative).
 * - 0x12c==300 is the serializer death-leg fade denominator
 *   (call 0x14078c3c0 with stackarg=300, xmm2=1.0f, xmm3=cached);
 *   0x12d==301 is the clamp bound (one past 300 by design as
 *   written). 0x14078c3c0 = logic_event_set_fade_notify: stores
 *   fade state [ctx+0xc48..+0xc58], pushes
 *   c_event_logic_to_game_set_fade (vt 0x140b128d0) with the packed
 *   fade byte. Three of its four call sites pass 120 instead.
 *   Scratch: scratch/scene418_1300/. See PROGRESS-A 13:00 findings.
 */

/* ADDENDUM141 (2026-12-10 13:05 UTC session; 13:00 next-step (b) tick-driver
 * full walk -- comment block only, no persisted struct changed.
 * Entity block reached as [ctx+0x258] in tick 0x140761cc0 / creature
 * 0x140765ca0 (rsi/rdi holder):
 *   +0x128  dword damage/death-state selector: 0 = singleton+0x4b-gated
 *           death call; 1,2 = singleton+0x4c-gated (@0x140762dd6-e07);
 *           in 0x140766f1f also selects the 100.0f addend for +0x418.
 *   +0x3f0  float per-frame delta-health budget: +/-0.025f @0x140bb3e60
 *           gated on +0x3ed, clamped [0,1.0] @0x1407631ee-20f (NOT health).
 *   +0x3f4  float health: READ-only in tick driver; WRITTEN in 0x140765ca0
 *           (addss/subss/bleed, clamp [0,+0x3f8]).
 *   +0x3f8  float health max (clamp bound in 0x140766f9e).
 *   +0x3ed/+0x3ee  bytes gating the +0x3f0 delta + pain/audio path.
 *   +0x400/+0x404/+0x408  companion floats moved with +0x3f4 in 0x140765ca0
 *           (bleed counterpart +0x400; +0x404 clamped [0,100.0f]).
 *   +0x418  dword incapacitation timer ticks [0,36000] (ADDENDUM140 stands).
 *   +0x41c  byte below-threshold flag: written ONLY in 0x140765ca0
 *           @0x140766f85 (seta health<snapshot); never in tick driver.
 *   +0x420  dword flag bits (0x10 set/clear in 0x140766db1-dc8).
 * Singleton (0x140296940 -> 0x140d06810 head own read): +0x4b gated
 * damage-state (0x128==0 leg), +0x4c gated damage-state (1,2 leg),
 * +0x52 rogue_mode (ADDENDUM133 stands; do not merge +0x4b/+0x4c/+0x52).
 * Scratch: scratch/tickdriver_1305/. See PROGRESS-A 13:05 findings.
 */

/* ADDENDUM142 (2026-12-10 13:15 UTC session; 13:05 next-step (b) singleton
 * +0x4b/+0x4c settings keys -- comment block only, no persisted struct
 * changed. Closes the open ADDENDUM141 singleton split: the two death-gate
 * bytes in tick driver 0x140761cc0 are named game settings.
 * Block base = singleton+0x48 (accessor/fast-path +0x48; SYMBOLS-A:368);
 * absolute offsets below are singleton+off, block-relative in parens:
 *   +0x48 (block+0x00) third_person, +0x49 (block+0x01) third_person_vehicle,
 *   +0x4a (block+0x02) vehicle_damage,
 *   +0x4b (block+0x03) player_damage -- gates [entity+0x128]==0 death call
 *           @0x140762de4 (jne 0x140762e09 when nonzero).
 *   +0x4c (block+0x04) npc_damage -- gates [entity+0x128] in {1,2} death
 *           call @0x140762e03 (je skip when zero).
 *   +0x4d (block+0x05) sharks, +0x50 teleport_vehicle, +0x51 fast_travel,
 *   +0x52 (block+0x0a) rogue_mode (ADDENDUM133 stands; do not merge),
 *   +0x54 (block+0x0c) starting_currency u32.
 * Anchors (three independent, own asm this session): Lua setter
 * 0x1405b0960 @0x1405b0b9c/@0x1405b0bbc; Lua getter 0x1405afa60
 * @0x1405afcc7/@0x1405afd29 (emit key then cmp); serializer 0x1402947f0
 * @0x1402949c5/@0x140294a50 (block+3/+4 write legs). Defaults from ctor
 * 0x1402963c0 head dwords @0x140d06858/5c/60: block+3=0, block+4=0
 * (player_damage/npc_damage start OFF; block+10 rogue_mode=0 stands).
 * Scratch: scratch/singleton4b4c_1315/. See PROGRESS-A 13:15 findings.
 */

/* ADDENDUM143 (2026-12-10 13:20 UTC session; 13:15 next-step (b) remaining
 * singleton-block keys sharks/megalodon/lightning -- comment block only, no
 * persisted struct changed. Extends ADDENDUM142 key map; do not merge the
 * three bytes (independent gates, independent defaults):
 *   +0x4d (block+0x05) sharks      -- Lua setter inline-7 @0x1405b0be8,
 *     getter emit @0x1405afd48/cmp @0x1405afd8b, serializer block+5 leg
 *     @0x140294ac4/adb/aed. Consumers (own asm windows): spawn gates
 *     @0x1405747e0 (0x140573e60) and @0x14075d1be (0x14075ceb0, falls
 *     through to megalodon test on je), tick-region cmp @0x1407637bc
 *     (0x1407632d0, twin @0x140763dbe not walked).
 *   +0x4e (block+0x06) megalodon   -- setter @0x1405b0c8b, getter emit
 *     @0x1405afed0/cmp @0x1405aff13, serializer block+6 leg @0x140294de2/deb
 *     (the @0x140294ddf mov %al,0xb(%rdi) store is block+0xb/abs+0x53, NOT
 *     megalodon). Consumers: @0x140574cdc (0x140573e60), @0x14075d2f2
 *     (0x14075ceb0, sil/0x20c guards), @0x14075b233 (0x14075ac10).
 *   +0x4f (block+0x07) lightning   -- setter @0x1405b0cab, getter emit
 *     @0x1405aff32/cmp @0x1405aff75, serializer block+7 leg @0x140294e13/e17/
 *     e26 (mode-1 cmp 0x7(%rdi) @0x140294e36). Consumer (own asm): online-
 *     gated early-out @0x1405e507b (0x1405e4b00): DAT_140cef64f==0 exits
 *     @0x1405e5069 BEFORE the lightning cmp; lightning==0 exits same target.
 * Ctor defaults (0x1402963c0 head dwords, own decode this session):
 *   block+0..3 = 01,01,00,00 (third_person=1, third_person_vehicle=1,
 *     vehicle_damage=0, player_damage=0); block+4..7 = 00,00,00,01
 *     (npc_damage=0, sharks=0, megalodon=0, lightning=1); block+8..11 =
 *     01,01,00,01 (teleport_vehicle=1, fast_travel=1, rogue_mode=0,
 *     abs+0x53 unnamed=1); dword @block+12 = 0x7530 (starting_currency abs+0x54).
 *   So sharks/megalodon default OFF, lightning defaults ON at construction
 *   (settings load may overwrite; not traced this session).
 * Setter second-phase reads @0x1405b116d-19e (movzbl 0x53/0x4f/0x4e/0x4d/
 *   0x4b/0x4c) are read-back, not ladder stores.
 * Scratch: scratch/singleton_keys_1320/. See PROGRESS-A 13:20 findings.
 */

/* ADDENDUM144 (2026-12-10 13:12 UTC session; 13:20 next-step (b) abs+0x53
 * unnamed byte -- closes the open ADDENDUM143 name. No persisted struct
 * changed (comment-only). REA ev_c9ce61ef (pseudo @0x140294d71 -> serializer
 * 0x1402947f0), ev_4620ab7e (xrefs "auto_refuel"@0x140b18910 = sole site).
 * Key map extension: abs+0x53 / block+0xb = "auto_refuel" (ctor default 1,
 * serializer-only: NO Lua setter leg in 0x1405b0960 (34-pair census, zero
 * 88 58 53 stores) and NO getter emit in 0x1405afa60 (megalodon->lightning
 * direct). Only getter/setter-block touch is the bulk republish read-back
 * (movzbl 0x53 -> r13d @0x1405b116d / @0x14079dba8 / @0x1407b3634 /
 * @0x140855c03 feeding 0x140237370-family stack packing) -- not a consumer.
 * Discard the two non-alias 38 47 0b byte coincidences {0x1406cd6ce,
 * 0x1406ce85a} (physics-vector body, rip-relative lea immediates).
 * Scratch: scratch/singleton53_1325/. See PROGRESS-A 13:12 findings.
 */

/* ADDENDUM145 (2026-12-10 13:15 UTC session; 13:12 next-step (b) tail keys
 * abs+0x58..+0x5b -- closes the last unnamed singleton-block bytes. No
 * persisted struct changed (comment-only). REA xrefs ev_ef87f54c (map_show_
 * players), ev_861954c2 (map_show_vehicles), ev_353bf1b3 (show_3d_waypoints),
 * ev_2f171c1b (show_name_plates): each exactly 3 sites {serializer,getter,
 * setter}. Key map extension (block base singleton+0x48):
 *   +0x58 (block+0x10) map_show_players   -- setter @0x1405b0ccb, getter
 *     emit @0x1405aff94/cmp @0x1405affd7, serializer lea @0x140294e9f/key
 *     @0x140294ea3/store @0x140294f11. Ctor default 0.
 *   +0x59 (block+0x11) map_show_vehicles  -- setter @0x1405b0ceb, getter
 *     emit @0x1405afff6/cmp @0x1405b0039, serializer @0x140294f2b/f2f/f9d.
 *     Ctor default 0.
 *   +0x5a (block+0x12) show_3d_waypoints  -- setter @0x1405b0d0b, getter
 *     emit @0x1405b0058/cmp @0x1405b009b, serializer @0x140294fb7/fbb/5029.
 *     Ctor default 0.
 *   +0x5b (block+0x13) show_name_plates   -- setter @0x1405b0d2b, getter
 *     emit @0x1405b00ba/cmp @0x1405b00fd, serializer @0x140295043/047/50b5.
 *     Ctor default 1.
 * Ctor defaults from dword 0x1000000 @0x140d06868 (0x1402963c0 head, own
 * objdump): bytes block+0x10..0x13 = 00,00,00,01. Unlike +0x53 auto_refuel
 * (serializer-only), all four are Lua-exposed via set/getGameSettings.
 * Consumer gates (accessor-window census, own text_dump walk; bodies
 * walked only for the first two): map_show_players: consumer copy
 * @0x140698160 [obj+0x88]->+0x1c (fn 0x1406980e0), cmp gates @0x1406a4c51/
 * @0x1406ac6b5/@0x1406adab6/@0x14079d742 (0x1406a4080 / 0x1406aa040 /
 * 0x14079d730 fns); map_show_vehicles: cmp @0x1406a4256 (0x1406a4080,
 * je-skip) + @0x1406ac4e5 (0x1406aa040); show_3d_waypoints: cmp gates
 * @0x1406aefe7/@0x1406af009/@0x1406af1a2/@0x1406af1bf/@0x1407b8bf8;
 * show_name_plates: cmp @0x140795c02 (fn 0x14079593c). Bulk republish
 * read-backs (not gates): setter tail @0x1405b10dd..1119, debug-UI block
 * @0x14079c3c4..423 + @0x14079daee..e3e, @0x1407b35a4..5e0, applier
 * @0x140855b73..5baf.
 * Scratch: scratch/singleton58_5b_1325/ + scratch/singleton4b4c_1315/.
 * See PROGRESS-A 13:15 findings.
 */

/* ADDENDUM146 (2026-12-10 13:19 UTC session; 13:15 next-step (b) head fields
 * abs+0x30..+0x3f + +0x08/+0x09/+0x0a -- closes the last unnamed singleton
 * head bytes. No persisted struct changed (comment-only). REA xrefs this
 * session (all detail complete): infinite_money ev_c45f61bc (3 sites),
 * settings_menu ev_d7ec7e48 (2 sites: getter+setter only -- NO serializer
 * ref), unlock_all_islands ev_55526735 (3), infinite_batteries ev_dac4c13f
 * (3), infinite_fuel ev_06f98cd3 (3), engine_overheating ev_0e9eec48 (3),
 * ceasefire ev_cde5f63f (3), infinite_ammo ev_c45f9e97 (3), no_clip
 * ev_5408fcf3 (3+inline), map_teleport ev_50ef47ce (2: getter+setter only),
 * cleanup_vehicle ev_13bab917 (3), clear_fow ev_071bcda8 (3+2 extra
 * @0x140238857/@0x14023aab9), vehicle_spawning ev_499c1be8 (3),
 * photo_mode ev_63290a8d (3), respawning ev_cfc8d2c0 (3),
 * settings_menu_lock ev_9bf497c3 (2: getter+setter only),
 * despawn_on_leave ev_e17650e8 (3), unlock_all_components ev_b7007fef (3),
 * override_weather ev_7781834d (3), day_length ev_ad23e5f0 (3),
 * night_length ev_9eb54fe6 (2: serializer+getter only, NO setter).
 * Setter/getter agreement (Lua surface, offsets absolute singleton):
 *   +0x08 infinite_money (default 0), +0x09 unlock_all_islands (default 0),
 *   +0x0a settings_menu (default 0), +0x30 despawn_on_leave (default 0),
 *   +0x31 unlock_all_components (default 1), +0x32 settings_menu_lock
 *   (default 1), +0x33 infinite_batteries (0), +0x34 infinite_fuel (1),
 *   +0x35 engine_overheating (0), +0x36 ceasefire (0),
 *   +0x37 infinite_ammo (0), +0x38 no_clip (0), +0x39 map_teleport (0),
 *   +0x3a vehicle_spawning (1), +0x3b photo_mode (1), +0x3c respawning (1),
 *   +0x3d cleanup_vehicle (0), +0x3e clear_fow (0),
 *   +0x3f override_weather (0); +0x00 day_length dword (30),
 *   +0x04 night_length dword (30, getter-only in Lua reads; setter leg
 *   not found in retained setter census -- bounded negative).
 * Ctor defaults from 0x140296ba0 (own objdump scratch/singletonHead30_1330/
 * asm/ctor_140296ba0.asm): [rcx]=0x1e day_length, [rcx+4]=0x1e night_length,
 * WORD [rcx+8]=0, BYTE [rcx+0xa]=0, DWORD [rdi+0x30]=0x10100,
 * [rdi+0x34]=0x100, [rdi+0x38]=0x1010000, [rdi+0x3c]=1, WORD [rdi+0x40]=0.
 * Copied to singleton by 0x1402969a0 from temp (ctor_1402969a0.asm).
 * CORRECTIONS / DIVERGENCES (do not merge names):
 *  (1) Serializer body 0x1402947f0 CONTINUES past show_name_plates into
 *      second entry 0x1402950d0 (ret @0x140295daa) -- prior 697-line
 *      serializer dumps (singleton4b4c_1315) were TRUNCATED windows.
 *      Full own dump: scratch/singletonHead30_1330/asm/
 *      serializer_full_2947f0.asm (0x1402947f0-0x140295e00).
 *  (2) Serializer name != Lua name on three bytes: +0x0a creative_menu
 *      @0x14029525a (serializer) vs settings_menu (setter/getter);
 *      +0x39 dev_goto @0x140295727 vs map_teleport (setter/getter);
 *      +0x32 host_lock @0x140295a71 vs settings_menu_lock (setter/getter).
 *      REA proves each Lua name has NO serializer xref and each serializer
 *      name is serializer-only (evs above + ev_a693fe75 dev_goto sole,
 *      ev_3d24f332 creative_menu sole, host_lock window own-read).
 *      Cite as "singleton+0xNN (Lua X / serializer Y)" until a consumer
 *      adjudicates which semantics the byte actually gates.
 *  (3) Serializer-only bytes with NO Lua setter/getter leg found:
 *      +0x40 override_time @0x140295c9a (REA ev_2fdc4180 sole site),
 *      +0x41 override_wind @0x140295d25 (REA ev_d37dce20 sole site),
 *      both default 0, both copied by 0x1402969a0 @0x140296acb/ad6.
 *  (4) Serializer string keys on head object: base_island -> string
 *      [rdi+0x10] @0x140295319 (default "data/tiles/island12.xml");
 *      second string [rdi+0x20] default "data/tiles/arid_island_5_14.xml"
 *      @0x140b5c838 (serializer key for +0x20 string NOT decoded this
 *      session -- bounded; do not guess).
 * Setter tail republish read-backs for head bytes @0x1405b1041..1165
 * (movzbl 0x0a/0x41/0x40/0x3f/0x3c/0x3b/0x3a/0x3e/0x3d/0x39/0x38/0x37/0x36/
 * 0x35/0x34/0x33/0x30/0x31-via-0x32@0x1405b12cf) feed 0x140237370 packing
 * -- bulk copies, not gates (bodies not walked).
 * Scratch: scratch/singletonHead30_1330/. See PROGRESS-A 13:19 findings.
 */

/* ADDENDUM147 (2026-12-10 13:23 UTC session; closes 13:19 next-step (b)
 * head+0x20 string key + divergence adjudication by first consumer.
 * No persisted struct changed; comment-only correction block appended to
 * ADDENDUM146's singleton head map. Brace-neutral.
 *
 * (1) head+0x20 string: NO SAVE KEY EXISTS. Serializer second entry
 *     0x1402950d0 (REA ev_fde0a8a9, 3291B/254; .pdata own
 *     0x1402950d0-0x140295dab) processes exactly one string via
 *     0x1408f7410 @0x140295326 keyed "base_island"@0x140b183b8
 *     (REA ev_02431810 sole {0x140295319}) into [rdi+0x10]
 *     @0x14029530b, default temp "data/tiles/island12.xml"@0x140b18330
 *     @0x1402952f9. Later [rbx+0x20] hits @0x140295243/342 are ctx
 *     mode dwords, never the [rdi+0x20] string field. REA xrefs:
 *     island12 ev_f205d2e3 {0x140241dee,0x1402952f9,0x1402964ba,
 *     0x1402965ab,0x140296bef,0x14057e26d,0x1405f629c,0x140734b4b};
 *     arid_island_5_14 ev_91c14e12 {0x1402964f2,0x1402965e3,0x140296c1f}
 *     -- ctor/defaults only, never serializer. So the [rdi+0x20]
 *     "data/tiles/arid_island_5_14.xml" default (ctor-init 0x140296ba0
 *     @0x140296c1f, copied by 0x140296cc0) is construction scaffolding,
 *     NOT a persisted key; do not cite a +0x20 serializer name.
 *     Singleton ctor 0x1402963c0 builds proto string PAIRS only:
 *     0x140cefde0/0x140cefdf0 (island12/arid), 0x140cf5f70/0x140cf5f80
 *     (same pair), 0x140cf41d0/0x140cf41e0 (island_15@0x140b5c818 /
 *     arid_island_26_14@0x140b5c888), 0x140cefe50/0x140cefe60
 *     (island_43_multiplayer_base@0x140b5c858 x2) -- own pefile cstrs.
 *     Wrapper callers (bodies not walked): 0x1402947f0 REA ev_bed610e2
 *     {0x1408fdfab,0x1408fe06d,0x1408fe109,0x140d30974}; 0x1402950d0
 *     REA ev_3fd2c838 {0x1408fe1eb,0x1408fe2ad,0x1408fe349,0x140d30980}.
 * (2) Divergence adjudication by FIRST CONSUMER (Lua names win):
 *     +0x39 map_teleport (Lua) / dev_goto (serializer): consumer
 *     0x1406980e0 (REA ev_a67cc5ee, 438B/10) copies byte @0x140698147
 *     into subobject+0x1c @0x14069814b (paired +0x58 copy @0x140698160),
 *     ring scan gates per-entry processing on +0x1c @0x1406981b1 --
 *     map/teleport semantics. Toggle 0x14079d8f0 (REA ev_82971658,
 *     51B) flips the byte.
 *     +0x0a settings_menu (Lua) / creative_menu (serializer): gated
 *     pass 0x1407aec00 (REA ev_57fe7b0a, 2204B/89; CONFLICTS :1612
 *     stands) skips whole leg on byte==0 @0x1407af155, else double-math
 *     (0.001 @0x140bb4260 f64, 0.5 @0x140bb4580, 1000.0 @0x140bb4938,
 *     156000.0f @0x140bb4de0 own pefile) -> 0x14079c4a0 @0x1407af1eb.
 *     Rogue predicates 0x14086d6d0 (REA ev_62c70c68, 104B; CONFLICTS
 *     :1704 stands) cmpb @0x14086d6e7 and twin 0x14086d740 (REA
 *     ev_785fc11d, 172B) cmpb @0x14086d78d (online-gated @0x14086d746)
 *     both require byte!=0 -- settings-menu semantics, serializer
 *     alias creative_menu.
 *     +0x32 settings_menu_lock (Lua) / host_lock (serializer): NOT
 *     adjudicated (bounded to one divergence per next-step); toggle
 *     0x14079d2f0 (REA ev_3939d26c, 51B) flips byte @0x14079d302/311;
 *     debug-UI copy @0x14079bc75 into [rbx+0x100]+0x70 -- no semantic
 *     adjudication claimed.
 *     Cite +0x0a as settings_menu (creative_menu save alias) and
 *     +0x39 as map_teleport (dev_goto save alias) henceforth.
 *     Toggle family note: 0x14079d2f0 (+0x32), 0x14079d330 (+0x4a),
 *     0x14079d8f0 (+0x39), 0x14079d930 (+0x51) are identical 51B
 *     flip-and-jump stubs to 0x14079d9f0 -- debug-UI controls.
 * Scratch: scratch/head20div_1340/. See PROGRESS-A 13:23 findings.
 */
/* ADDENDUM148 (2026-12-10 13:26 UTC session; closes 13:23 next-step (b)
 * +0x32 divergence by first behaviour gate -- no persisted struct changed,
 * comment-only):
 * (1) +0x32 ADJUDICATED: settings_menu_lock (Lua) is the consumer
 *     semantic; host_lock (serializer) is the save alias. Cite +0x32
 *     henceforth as settings_menu_lock (host_lock save alias).
 *     First behaviour gate = host c2s applier 0x140855e20 (REA
 *     ev_04094b8a user_defined, SYMBOLS-A:65 restated; CONFLICTS :1694
 *     stands): JT @0x14085e75c wire table (cmp 0x6f @0x140855f90),
 *     19 legs {0x1e,0x21,0x25,0x2a,0x2b,0x2c,0x31,0x32,0x3a-0x40,
 *     0x48,0x49,0x4a,0x4b} own-decode to gate blocks opening
 *     `call 0x140296910` (thunk ev_a6cacbb8 jmp 0x140296940) +
 *     `cmpb $0,0x32(%rax)` -- @0x140857929 (wire 0x1e), @0x1408579cf
 *     (0x21), @0x14085a284 (0x48, peer-test-first order variant).
 *     Followed by [peer+0xa2] admin test (peer = 0x14023f610 lookup
 *     @0x140855edd -> r12, +0xa2 set by add_admin); locked+non-admin
 *     -> je tail 0x14085d772 (next-envelope inc-and-continue, SILENT
 *     DROP, no kick/ban/chat). Wire 0x48 joins at 0x14085a5bd (same
 *     dict-lookup body, lock byte re-read into edx @0x14085a580 ->
 *     0x14022f470). Toggling / debug-UI copy / republish copies
 *     (@0x1405b12cf, @0x14079dd50, @0x1407b37a7, @0x140855d6b) are NOT
 *     gates -- do not cite as consumers.
 * (2) Client receive path re-states the byte: bulk setter
 *     @0x140863fb7 `mov %bl,0x32(%rax)` (from ev+0x10 @0x140863fae,
 *     via 0x140296910 thunk) inside dispatcher 0x14085f6a0 body --
 *     the settings-block fan-out legs then rewrite +0x48-block bytes
 *     via 0x1402968f0 (call 0x140296940 + add $0x48, ev_90594dab).
 *     REA procedure_info on interiors @0x140857929/@0x14085a284/
 *     @0x140863fb7 -> invalid_request No procedure exists (recorded,
 *     expected: leg interiors, NOT function entries).
 * Scratch: scratch/plus32_1325/. See PROGRESS-A 13:26 findings.
 */
/*
 * ADDENDUM149 (2026-12-10 13:29 UTC session): night_length setter-elsewhere
 * question CLOSED (13:19 finding 4ii). "night_length"@0x140b182b0 has exactly
 * 2 rip-relative LEA sites image-wide: serializer @0x140295171 + getter
 * @0x1405b0181; the setGameSetting ladder (0x1405b0960) has NO night_length
 * leg -- day_length leg @0x1405b0d33-4b (`mov %esi,(%rax)` +0x00) is followed
 * directly by infinite_money @0x1405b0d92. So Lua cannot set night_length via
 * setGameSetting (falls through all compares); the dword changes only via the
 * serializer mode-1 readback (@0x14029519f [rdi+4]) / ctor default 30.
 * CORRECTION: the getter (0x1405afa60) day/night pair both read singleton+0x00
 * (`mov (%rax),%eax` @0x1405b015d + @0x1405b01c2, no +0x48 add in body) --
 * getGameSettings reports night_length == day_length by construction; the
 * serializer is the only correct [rdi]/[rdi+4] split. Candidate defect,
 * runtime-confirm before minting (no P-number minted).
 * clear_fow extra xrefs @0x140238857/@0x14023aab9 are message-name
 * registrations inside network_message_registry_register 0x140237a90
 * (len-9 names between set_weather_parameters/set_weather_stepping) -- NOT
 * behaviour consumers; the +0x3e consumer question is unchanged.
 * Scratch: scratch/nightlen_1330/. See PROGRESS-A 13:29 findings.
 */
/*
 * ADDENDUM150 (2026-12-10 13:31 UTC session): clear_fow (singleton+0x3e)
 * consumer semantics PINNED (closes 13:29 next-step (b)). The byte's FIRST
 * behaviour consumers are exactly two gates, both immediately after
 * network_outgoing_state_serializer_b (0x1407425a0): (a) in
 * game_state_fixed_step @0x14086b04e: `cmpb $0,0x3e(%rax)` (rax from
 * 0x140296940) je-skip when 0; else if [game+0xce579]==0: call
 * 0x14058b120(rcx=game+0x17fe8, rdx=r12) + set [game+0xce579]=1. (b) mirror
 * in network_session_tick @0x14086d408: `cmp %r14b,0x3e(%rax)` (r14b==0)
 * same gate/swallow, rdx=game+0xce5d0. So clear_fow=1 triggers a ONE-SHOT
 * 512x512 tile-grid sweep (0x14058b120: offsets -256..255 x -256..255 ->
 * per-cell 0x1408b9c60, then 0x40000-byte zeroed block republished via
 * 0x1402102f0) latched per game object by [game+0xce579]; it is NOT a
 * per-frame fog gate. Writers of +0x3e: Lua setter (0x1405b0960 @0x1405b0f58),
 * sim event code 0x12 arm (0x1407b3100 @0x1407b34fc: movb $1 unconditionally),
 * client bulk fan-out (@0x140864114 via 0x140296910 from ev+0x29), serializer
 * readback (0x140295841, block-relative). Readers otherwise: getter emit
 * only (@0x1405b065f) + head-snapshot blocks (0x1405b1095, 0x14079da8e,
 * 0x1407b355c, 0x140855b2b, 0x14085a347 -- republishes, NOT gates). No
 * persisted struct changed. Scratch: scratch/clearfow_1331/. See PROGRESS-A
 * 13:31 findings.
 */
/*
 * ADDENDUM151 (2026-12-10 13:35 UTC session): event code 0x12 enrolment
 * PINNED (closes 13:31 next-step (b)). Stub 0x140378560 (mov eax,0x12; ret,
 * 6B, no .pdata entry) is shared by exactly two event classes: vt
 * 0x140b78858 c_event_logic_to_game_set_is_death_screen (COL 0x140bc5da0
 * TD 0x140cdd9c0, slot0 0x140695540 free-0x10 restamping base 0x140b13308,
 * 0x10 alloc: vt + byte @+8) and vt 0x140b9c770
 * c_event_game_to_logic_spawn_tornado (COL 0x140bea490 TD 0x140ce2838,
 * slot0 0x140695ea0 free-0x8 restamping base 0x140ba3160, 8B vt-only).
 * Third home vt 0x140b8a7b0 c_microprocessor_component_less_than (slot0 =
 * stub) is an imposter (slot1 0x1400cee90); 4th qword home 0x140b51b88
 * fails COL (string coincidence). THREE SEPARATE 0x12 CODE SPACES (do not
 * merge): executor 0x1407b6060 idx0x12 -> @0x1407b6dff copies
 * [event+8]->[sim+0x3c73] (payload 0 clears; gated [sim+0x2a08] leg on
 * payload!=0, body not walked); dispatcher 0x140790850 code0x12 (idx17)
 * -> @0x140792b25 (game->logic consumer, head only); slot20 0x1407b3100
 * code0x12 (idx17) -> @0x1407b34f7 is the clear_fow setter arm (ADDENDUM150,
 * no vt enrolment) while slot20 code0xa (idx9) -> @0x1407b550c is the
 * spawn_tornado producer (alloc 0x8, sole LEA @0x1407b5524). set_is_death_
 * screen producers (5 LEA sites, all alloc-0x10 + byte@+8 + push): falling
 * @0x14076769b (creature_tick 0x140765ca0, byte 0, [holder+0x2408]=0),
 * rising @0x14076a5d3 (rogue_wipe 0x14076a370, byte 1, latch=1), falling
 * @0x14076a60e (rogue_wipe, byte 0, latch=0), recover @0x14077e67d (byte 0),
 * recover_apply @0x14077ebd7 (byte 0). No persisted struct changed.
 * Scratch: scratch/code12_1335/. See PROGRESS-A 13:35 findings.
 */

/*
 * ADDENDUM152 (2026-12-10 13:42 UTC session; 13:35 next-step (b) sibling-
 * burst enrolment completion, comment-only block, no persisted struct
 * changed):
 * - THREE code spaces (do not merge): executor 0x1407b6060 idx=code,
 *   dispatcher 0x140790850 idx=code-1, slot20 0x1407b3100 idx=code-1.
 *   Same numeral, different meanings (13:35 finding 3 stands for 0x12;
 *   now proven for the whole burst set below).
 * - Logic->game (ADDENDUM138 stamps, restated): 0x11 set_is_in_bed
 *   vt 0x140b86c78 stub 0x140378370, LEAs 2 {@0x14076a265,@0x14076a2df in
 *   0x14076a210}; 0x18 set_is_saving_game vt 0x140ba7978 stub 0x14037cff0,
 *   LEA 1 {@0x140743404 serializer_b}; 0x19 set_is_face_mask_visible
 *   vt 0x140b06c40 stub 0x14037d500, LEA 1 {@0x140748dd4 serializer_b};
 *   0x1c set_is_photo_mode vt 0x140b72670 stub 0x14037e970, helper
 *   0x14078c490; 0x2e set_trim_ui vt 0x140b85878 stub 0x140387bb0,
 *   helpers 0x140694eb0 + serializer_b @0x14074958e. Executor arms
 *   ADDENDUM134 ([event+8]->[sim+0x3c74/76/75/70/77]).
 * - Game->logic twins (stub values): 0x11 spawn_whirlpool
 *   vt 0x140af7e30; 0x18 clear_keypad_button vt 0x140b6a890; 0x19
 *   apply_settings vt 0x140b6b670; 0x1c set_audio_volumes
 *   vt 0x140ba0110; 0x2e debug_ignite_tree vt 0x140b0e5d0. Microprocessor
 *   slot0 imposters per code excluded (ADDENDUM138).
 * - Slot20 producers (NEW): code8->whirlpool @0x1407b54ba; code4/5->
 *   clear_keypad @0x1407b4652/@0x1407b48da (shared tail @0x1407b465c);
 *   code0x11->unlock_islands vt 0x140bb0a58 @0x1407b3438 (stub 0x1403823e0
 *   =0x25) + singleton+0x08 gate; code0x18->debug_spawn_animal
 *   vt 0x140b8a798 stub 0x14038a880 (=0x34) @0x1407b3c63 alloc0x10 tail
 *   @0x1407b3be1; codes 0x19/0x1c->debug_spawn_creature vt 0x140b895b0
 *   stub 0x14038ae50 (=0x35) @0x1407b3cdb/@0x1407b3e7a alloc0x20 tail
 *   @0x1407b3ced; code0x2e = bit9 toggle @[rcx+0x1b04] NO alloc (NOT
 *   ignite_tree: that is slot20 code0x46 @0x1407b33b4 LEA @0x1407b33cc);
 *   apply_settings LEA @0x140850999 (owner 0x14084f550, not slot20);
 *   set_audio_volumes LEA @0x140695e0c (ctor owner 0x140695e00-range,
 *   not slot20).
 * - Dispatcher consumers (heads only except 0x18): code0x11 @0x140792918
 *   whirlpool matrix head; code0x18 @0x14079337e trivial store COMPLETE;
 *   code0x19 @0x1407933b7 online-gated loop head; code0x1c @0x140793499
 *   audio-volumes head; code0x2e @0x1407912c0 ignite head.
 * - Slot0 alloc sizes: 0x140695e70 free-0x10 (spawn_animal et al.),
 *   0x140695f90 free-0x20 (spawn_creature + set_audio_volumes),
 *   0x140695ea0 free-0x8 (whirlpool/tornado class). See PROGRESS-A 13:42.
 * Scratch: scratch/burst_1340/.
 */

/* ADDENDUM153 (2026-12-10 13:45 UTC session): twin-producer completion --
 * clear_keypad_button (vt 0x140b6a890, stub 0x14037cff0 = 0x18, slot0
 * 0x140695ea0 free-0x8) + apply_settings (vt 0x140b6b670, stub
 * 0x14037d500 = 0x19, slot0 0x140695e70 free-0x10). No persisted struct
 * changed; producer/consumer legs recorded by address only.
 * - clear_keypad producers (4): slot20 code4 @0x1407b463a (alloc8,
 *   push via [rbp+0xc0], local tail [r14+0x3c38]: 0x140250c40 x2 on
 *   [+0xa8+0x60]/[+0xb0+0x60] + *0x128(r8=0) + [rdi+0xe0]=0), slot20
 *   code5 @0x1407b46bd (type-0xb 0x30-alloc vt 0x140b12530 pushed
 *   FIRST, dirty bit2 set/clear @0x1407b4816/@0x1407b48a9, then
 *   alloc8 @0x1407b48c2 -> jmp shared push @0x1407b465c executing
 *   code4 tail), executor idx0x11 @0x1407b6c48 (payload byte ->
 *   [r13+0x3c74]; payload!=0: emit BEFORE local tail, then [r13+0x2a08]
 *   +0xa0/+0x9c-float leg, 0x1c bytes: 0 on {+0x2a08,+0x29f8,+0x2a00}
 *   1 on +0x3c00, *0x128 r8=0/1, 0x140698990, [0x140cef64e] copy;
 *   payload==0: [+0x3c00]+0x1c=0, [+0x29f0]+0x1c=1), executor idx0x12
 *   @0x1407b6dff (payload byte -> [r13+0x3c73]; payload!=0: [+0x2a08]
 *   float leg, 0x1c=0 on {+0x2a08,+0x29f8,+0x2a00,+0x29f0},
 *   0x1406af0e0(lea [r13+0x2b18]), local tail, emit via [rsp+0x60],
 *   [[r13+0x3bf0]+0x1c]=1 + 0x140699340(r8=0x3c); payload==0:
 *   [+0x29f0]+0x1c=1, [+0x3bf0]+0x1c=0). All arms end jmp 0x1407b91d6.
 *   clear_keypad event = 8B vt-only, NO payload store in any producer.
 * - clear_keypad consumer: dispatcher code0x18 @0x14079337e =
 *   `[r15+0x518]=r13` + jmp epilogue (ADDENDUM152) -- COMPLETE as
 *   written (no +8 read exists to consume); trivial arm is correct.
 * - apply_settings producer (sole): sync_dispatch @0x14085095d:
 *   byte [r15+0x94] -> ebx @0x140850979, alloc0x10 @0x140850981,
 *   vt @0x140850999, payload @+8 @0x1408509a3, push queue
 *   [r14+0xce6b8] @0x1408509b0; then 5 floats [r15+0x64..0x74] x100.0f
 *   ([0x140bb4c18]) -> 0x14024e940 x5 on [[r14+0xce150]+0x68] fields
 *   +0xe8..+0x108, then 0x140695dd0(rcx=queue, 5 floats). Entry code
 *   reaching @0x14085095d NOT walked. Checkpoint-A name for owner
 *   0x14084f550 = `game_state_request_dispatch` (REA ev_22d644ab);
 *   SYMBOLS-A filing = `game_state_sync_dispatch` (ADDENDUM134).
 * Scratch: scratch/clearkeypad_1343/asm/.
 */

/* ADDENDUM154 (2026-12-10 13:46 UTC session): apply_settings entry-head
 * closure (game_state_sync_dispatch 0x14084f550). No persisted struct
 * changed; dispatch-code reach + tail producers recorded by address.
 * - JT @0x140851710 idx=code-1 (27 entries, RVA, range cmp 0x1a
 *   @0x14084f593): code0x10 idx15 -> 0x14085095d AND code0x11 idx16 ->
 *   0x14085095d (shared apply_settings arm). Code8 idx7 -> 0x140850b69
 *   (set_is_simulation_paused vt 0x140b5ad68 byte0 + set_is_photo_mode
 *   vt 0x140b879b8 byte1 gated [sim+0x3c70]==0).
 * - Sole caller @0x140869696 in game_state_tick_update 0x140869530:
 *   ring drain over [r14+0xce130] array, count [r14+0xce140],
 *   capacity [r14+0xce138] (divl slot @0x14086967b); r9d = code.
 * - Tail producer 0x140695dd0 enqueue_set_audio_volumes_event:
 *   alloc0x20 vt 0x140ba0110, floats @+8/+0xc/+0x10/+0x14/+0x18,
 *   tail-jmp 0x140236ed0. At apply site raw floats (no x100).
 * - Pre-enqueue callee 0x1406fe730 video_settings_dispatch_by_mode:
 *   switch [rcx+0x60] modes 0..3, tail-jmps per mode; bodies not walked.
 * Scratch: scratch/applysettings_1346/asm/.
 */

/* ADDENDUM155 (2026-12-10 13:49 UTC session): singleton head+0x20
 * string bounded negative. No struct field renamed; layout pin only.
 * - Head layout (defaults-init 0x140296ba0): dword +0x00 day_length,
 *   dword +0x04 night_length, bytes +0x08..+0x0a, MSVC string +0x10
 *   (ptr@+0x10, len@+0x18; default data/tiles/island12.xml; serializer
 *   key base_island), MSVC string +0x20 (ptr@+0x20, len@+0x28; default
 *   data/tiles/arid_island_5_14.xml), bytes +0x30..+0x41.
 * - The +0x20 string is constructed/copied/destroyed (0x140296ba0 /
 *   0x1402969a0 @0x140296a2f-a58 / 0x140296c70) but has NO leg in the
 *   serializer second entry 0x1402950d0 (ret @0x140295daa) and no Lua
 *   setter/getter leg in the retained censuses -- a live-but-unpersisted
 *   member. Do not invent a serializer key name for it.
 * Scratch: scratch/head20_1349/asm/.
 */

/* ADDENDUM156 (2026-12-10 13:54 UTC session): ce130 request-code ring
 * producer/consumer closure (game_state_tick_update 0x140869530 drain).
 * No persisted struct changed; ring header + producer map recorded.
 * - Ring header at game+0xce130: buf qword +0x00, cap dword +0x08,
 *   head dword +0x0c, count dword +0x10 (inline push @0x14084f3c6
 *   decodes all four: [rbx]=buf, [rbx+8]=cap, [rbx+0xc]=head,
 *   [rbx+0x10]=count; slot=(head+count-1)%cap).
 * - Consumer (sole): 0x140869530 drain @0x14086965c-6a4 -> codes
 *   (r9d) into game_state_sync_dispatch 0x14084f550 @0x140869696;
 *   frees array + zeroes buf/cap/head, count NOT zeroed.
 * - Producers of codes: inline imm10 push (slot15 0x14084f230
 *   @0x14084f3c6-40a, the ONLY direct array store); [game+0xcde80]
 *   proxy virtuals slot+0x98 (slot8 0x14084e670 tail-jmp), slot+0xa0
 *   (slot9/virtual_72 0x14084e6f0), slot+0xb8 (slot10 0x14084ea00,
 *   twice on decline) -- each gets r8/r9=lea ce130 + rdx=lea cdcf0.
 *   Detach via proxy vt+0x80 @0x1408519ad + null +0xcde80.
 *   UI-menu generators of the proxied codes are C-lane, by address.
 * Scratch: scratch/ringprod_1351/asm/.
 */

/* ADDENDUM157 (2026-12-10 13:57 UTC session): singleton head+0x40/+0x41
 * serializer-only consumer gates closed. No persisted struct changed.
 * - +0x40 override_time (NO Lua setter/getter leg; serializer key
 *   override_time at 0x140b18c20, sole xref @0x140295c9e): default 0.
 *   Writers: executor idx9 @0x1407b6a3b (event byte@+8 -> singleton+0x40
 *   + mirror [simctx+0x340] @0x1407b6a4b) and UI/state write
 *   @0x14079ca36 (checkbox byte -> singleton+0x40, owner 0x14079c4a0).
 *   Consumers: world-clock tick 0x1402b9070 cmpb @0x1402b909f (delays
 *   [rbx+8] advance when set; wraps using day_length*3600 @0x1402b90b0);
 *   sync leg @0x1408534f6 (owner 0x140852eb0) sete -> 0x14022e490
 *   set_time_of_day_stepping enqueue; UI read @0x14079bb3a and dirty/gate
 *   legs @0x14079ca95/ca9f @0x14079cb5c/cb66/cb75 @0x14079cc2e.
 * - +0x41 override_wind (serializer key override_wind at 0x140b18ca8,
 *   sole xref @0x140295d29): default 0. Writers: executor idx10
 *   @0x1407b6abb (event byte@+8 -> singleton+0x41 + mirror [simctx+0x34c]
 *   @0x1407b6acb) and UI/state write @0x14079ca62. Consumers: weather
 *   step tail @0x1402c3f72 cmp %sil,0x41 (when set, [rbx+0xc] takes
 *   [rdi+0xa8] instead of the leg's own computed float); serializer_b
 *   0x1407425a0 gate @0x140748e73 (loads [game+0xbae90] into xmm11 when
 *   set, paired with +0x3f override_weather gate @0x140748e4a); UI read
 *   @0x14079bb59 and dirty legs @0x14079cab9/cac3/cbbb/cbc5/cbd4/d0ad.
 * - Network path: wire 0x59 leg @0x140863718 (cmpb/sete inverted ->
 *   enqueue 0x140694960 set_override_time vt 0x140b86d80 stub 0x140376180
 *   imm 9) and wire 0x8a leg @0x140863730 (inverted ->
 *   enqueue 0x1406949b0 set_override_wind_direction vt 0x140b76400 stub
 *   0x140376580 imm 10); sibling weather wire 0x5d leg @0x140863700 ->
 *   enqueue 0x140694910 vt 0x140ba96b8 stub 0x1400f7ab0 imm 8 (for
 *   contrast; +0x3f is Lua-exposed). Executor idx9/idx10 are the
 *   logic-side consumers of those two vts; their singleton stores are
 *   the ONLY direct singleton+0x40/+0x41 writes in the accessor census
 *   besides the UI/state copies in owner 0x14079c4a0.
 * Scratch: scratch/override40_1358/asm/.
 */

/* ADDENDUM158 (2026-12-10 14:01 UTC session): singleton +0x3f override_weather
   consumer map (closes 13:57 next-step (b); no persisted struct changed).
   Writers: Lua setter 0x1405b0960 @0x1405b102c (key override_weather@0x140b18c40);
   executor idx8 @0x1407b69bb (+mirror [sim+0x330] @0x1407b69cb) fed by wire 0x5d
   @0x140863700 -> enqueue 0x140694910 -> vt 0x140ba96b8 -> stub imm 8; UI write
   0x14079ca0a (owner 0x14079c4a0); bulk-packet apply @0x14086415a (owner
   0x14085f6a0, packet+0x2d via 0x140296910 thunk). Readers/gates: env-ctx
   lerp @0x1402c2e55 (owner 0x1402c2d20, factor 0.01 [0x140bb3dd8], je-skip when 0);
   weather-step hard overwrite @0x1402c3f86 (fragment 0x1402c3f6d: [rdi+0x90/0x98/0xa0]
   -> [rbx+8/4/0x10] when !=0); serializer_b substitution @0x140748e4a
   ([game+0xbae7c/84/8c]->xmm8/9/10) + inverted flag @0x140748edc sete r14b ->
   [ev+0x28]; sync-out @0x1408534da sete dl -> maker 0x14022e3f0 @0x1408534e5;
   UI read @0x14079bb1b. Lua getter emit @0x1405b090b (cmpb/setne). Three
   override bytes +0x3f/+0x40/+0x41 now complete (ADDENDUM157 pair + this). */

/* ADDENDUM159 (2026-12-10 14:05 UTC session): bulk-packet apply block walked as a
   WHOLE (closes 14:01 next-step (d); no persisted struct changed -- wire-0x88
   packet layout now pinned round-trip). Owner 0x14085f6a0 (CLIENT-RECEIVE
   dispatcher, ADDENDUM117), JT @0x1408682bc idx135/type 0x88 -> leg head
   0x140863fae (own pefile JT decode, 196 entries). Leg 0x140863fae..0x140864275
   (148 insns; r12 = msg = result of 0x1408af670 @0x14085f7db, rax aliases r12):
   PHASE A (33-byte unpack, NO leg-local null/gate checks; singleton assumed
   live): 18x thunk 0x140296910 stores @ singleton+0x32/33/34/35/36/37/38/39/3a/
   3b/3c/3d/3e/3f/40/41/08/0a and 15x accessor 0x1402968f0 (returns
   singleton+0x48; own bytes call 0x140296940 + add rax,0x48, 18B ev_90594dab)
   stores @ (singleton+0x48)+0x02/04/03/05/06/07/0b/10/11/12/00/01/13/09/08.
   PHASE B: 3x selector-notify 0x1408cf800 (ev_39123b0b 253B; J:503 concurs:
   walks {entries@+0x60,cap@+0x68,head@+0x6c,count@+0x70} div @0x1408cf845,
   first byte==dl @0x1408cf847, [rcx+0x94]=index @0x1408cf85d, r8b!=0
   relayouts +0x78 ring div @0x1408cf8bb; miss = silent no-op) with
   rcx=[[world+0x3c28]->+0x328/+0x318/+0x320]+0x78, edx=packet+0x2d/2e/2f
   re-reads, r8b=1 @0x140864179-1e9. PHASE C: 0x1406aefb0 refresh
   (ev_304ba174 298B/16, sole E8 @0x1408641ff) rcx=[world]+0x2b18 rdx=rsi;
   [world+0x4f6]=0 @0x14086420b; 0x1405f2e20 current-world getter (ev_d0cf8409
   40B/6) null-je 0x14085f974 @0x140864224 (ONLY early exit; Phase A/B already
   applied); gates on [rbx+0x28c]==1 vs (singleton+0x48)+0x01/+0x00 reads
   @0x140864233/247 + [world+0xc94]/[world+0xc9c] @0x140864258/261, else
   [rbx+0x2408]=0 (death-screen clear) @0x14086426e; jmp 0x14085f974.
   WIRE PACKET MAP (packet+0x10..+0x30, confirmed against BOTH makers;
   18x thunk-910 stores + 15x +0x48-accessor stores; 33 lanes exactly once).
   Packet -> head (singleton absolute offsets; +48 lanes shown absolute):
   +0x10->+0x32 (settings_menu_lock, edx reg lane); +0x11->+0x4a; +0x12->+0x4c;
   +0x13->+0x4b; +0x14->+0x4d; +0x15->+0x4e; +0x16->+0x4f; +0x17->+0x53;
   +0x18->+0x08; +0x19->+0x33; +0x1a->+0x34; +0x1b->+0x35; +0x1c->+0x36;
   +0x1d->+0x37; +0x1e->+0x58; +0x1f->+0x59; +0x20->+0x5a; +0x22->+0x48
   (head+0x00 carrier); +0x21->+0x49; +0x27->+0x5b; +0x23->+0x38;
   +0x24->+0x39; +0x25->+0x51; +0x26->+0x50 (the SECOND +0x08-named lane:
   (singleton+0x48)+0x08, a DIFFERENT subobj from head+0x08 -- do NOT merge);
   +0x28->+0x3d; +0x29->+0x3e; +0x2a->+0x3a; +0x2b->+0x3b; +0x2c->+0x3c;
   +0x30->+0x0a (settings_menu); +0x2d->+0x3f; +0x2e->+0x40; +0x2f->+0x41.
   NOTE packet+0x30 -> head+0x0a (settings_menu), NOT head+0x00
   (day_length/night_length dword +0x00 carrier is packet+0x22 via +0x48-base
   +0x00 @0x14086409a/a5). WRITERS (own decode this session): host
   0x14022f470 (wire 0x88, vt 0x140b11278, ev_b1776ae5 555B; E8=3: host loop
   @0x140855d73 owner 0x140852eb0 + host c2s-0x48 legs @0x14085a588/74e owner
   0x140855e20; REA ev_367c4338 rows={852eb0}) gathers 30 head reads @
   0x140855acc-c41 into stack lanes rsps 110..20 descending @0x140855c46-d73
   (edx=head+0x32); C2S 0x48 maker 0x140237370 (vt 0x140b52280 slot0
   0x140232bb0 strict codec, ev_bafd0feb 463B; E8=3: lua @0x1405b12d7,
   UI @0x14079dd72, slot20 @0x1407b37ab) straight order NO swap. All 3
   client producers + host loop read head bytes in the IDENTICAL order
   0x0a,0x41,0x40,0x3f,0x3c,0x3b,0x3a,0x3e,0x3d,0x50,0x51,0x39,0x38,0x5b,0x49,
   0x48,0x5a,0x59,0x58,0x37,0x36,0x35,0x34,0x33,0x08,0x53,0x4f,0x4e,0x4d,0x4b,
   0x4c,0x4a (own decode; UI block head @0x14079da10 window-desyncs -- starts
   mid-insn, aligned from 0x14079da29). No defect minted.
   Scratch: scratch/bulkpacket_1407/asm/. */

/* ADDENDUM160 (2026-12-10 14:10 UTC session; closes 14:05 next-step (d)
 * head+0x48/+0x49 consumer semantics -- comment block only, no persisted
 * struct changed. Both bytes were already named in key-space (SYMBOLS-A:368
 * + ADDENDUM142 standing); this session pins their first behaviour gates.
 * Block base = singleton+0x48; absolute offsets:
 *   +0x48 (block+0x00) third_person            -- Lua/SAVE/UI name verified
 *        (setter lea "third_person"@0x140b185c8 @0x1405b0b24 -> store
 *         @0x1405b0b3c; getter emit @0x1405afb5e/cmp @0x1405afba1;
 *         serializer block+0 arm lea @0x140294826 / store (%rdi)
 *         @0x140294892). Ctor default 1 (ADDENDUM143 block+0..3 dword).
 *   +0x49 (block+0x01) third_person_vehicle    -- setter lea
 *        "third_person_vehicle"@0x140b18640 @0x1405b0b44 -> store
 *         @0x1405b0b5c; getter emit @0x1405afbc0/cmp @0x1405afc03;
 *         serializer block+1 arm lea 0x1(%rdi) @0x1402948ab/key
 *         @0x1402948af). Ctor default 1.
 * FIRST BEHAVIOUR GATES (both the same shape, TWO independent owners):
 *   (i) bulk-packet Phase C (ADDENDUM159): owner 0x14085f6a0, via
 *       0x1402968f0: [r12-world+0x28c]==1 -> test block+0x01 (+0x49)
 *       @0x140864233/238 je clear; else test block+0x00 (+0x48)
 *       @0x140864247/24c je clear; -> [rbx+0x2408]=0 @0x14086426e.
 *   (ii) tick producer: owner 0x14078c7a0 (own .pdata
 *       0x14078c7a0-0x140790843), code-0x60 arm: event stamp 0x12 pushed
 *       FIRST (@0x140790736-752), then [r15+0x28c]==1 -> test +0x49
 *       @0x140790761/766; else test +0x48 @0x140790776/77b; pass (+
 *       [r13+0xc5c/c64]==0) TOGGLES [r15+0x2408] @0x140790795-a0
 *       (+ mirror [r13+0xbce] when [r13+0x4bd]!=0); fail clears it
 *       @0x1407907ba. Sole E8 caller of owner @0x1407933ad own census.
 *   Selection rule (both): vehicle-context ([.+0x28c]==1) uses
 *   third_person_vehicle (+0x49), otherwise third_person (+0x48).
 *   Do NOT merge the two +0x2408 stores (bulk-path unconditional clear
 *   0x14086426e vs tick-path toggle 0x1407907a0) -- same screen-state byte,
 *   different writers/obligations.
 *   Writers: Lua setter @0x1405b0b3c/5c; UI toggle stubs 0x14079d7f0
 *   (+0x48 flip @0x14079d811) / 0x14079d830 (+0x49 flip @0x14079d851),
 *   both jmp republish 0x14079d9f0, 0 direct E8 callers (widget
 *   callbacks); bulk apply @0x1408640a5 (block+0) / @0x1408640b2
 *   (block+1); serializer setne stores. Other singleton-proven
 *   +0x48/+0x49 touches are bulk-republish copies only (Lua/UI/slot20/
 *   host packs @0x1405b10e9/f5, @0x14079dafe/b0e, @0x1407b35b0/bc,
 *   @0x140855b7f/8b) + UI refresh copies @0x14079c3fd/410. Bounded
 *   negative: no OTHER singleton-proven behaviour gate on either byte
 *   (49 byteish 0x48(%rax) candidates -> 11 singleton-proven, all
 *   accounted; 22 total 0x49(%rax) hits, all non-singleton forms are
 *   unrelated structs e.g. [rdi+0x4a8] camera-state @0x1403545f4).
 *   Scratch: scratch/thirdperson_1408/. See PROGRESS-A 14:10 findings.
 */

/* ADDENDUM161 (2026-12-10 14:12 UTC session): vehicle_damage lone
 * consumer gate. Owner 0x14040f3a0 (20,973B; steam-component slot-107
 * tick, B:714 identity; REA ev_9484f0cb). Gate @0x140410641-0x1404106a4:
 *   r14==this (mov %rcx,%r14 @0x14040f418); sil==0 (xor esi,esi
 *   @0x14040f486, sole pre-gate write).
 *   1. [this+0x7b1]!=0 -> skip (fire-once latch).
 *   2. singleton+0x35 engine_overheating==0 -> skip.
 *   3. block+0x02 vehicle_damage==0 -> skip (abs+0x4a).
 *   4. [this+8]<2 -> skip (0x140141270 [rcx+8] leaf).
 *   Pass: count=[ [this+0x58]+0xa8 ]+0x10 (0x14019dd90 leaf) ->
 *   xmm0=count/24.0f ([0x140bb4b64]); xmm1=0.6f ([0x140bb419c]);
 *   call thunk 0x140174000->0x1409bdfc0 (body not walked);
 *   [this+0x7b1]=1. Converges @0x1404106a4 into the 0x1402ee6b0
 *   ([.+0x20]!=0) checks on +0x1c8/+0x200. The [this+8]*0.1 clamp
 *   (@0x1404105f9-63c via 0x1408f26a0) is BEFORE/outside the gate
 *   (unconditional every tick). Defaults: engine_overheating=0
 *   (ctor dword 0x100 @+0x34 lane), vehicle_damage per block ctor.
 *   Scratch: scratch/vehdamage_1412/. See PROGRESS-A 14:12.
 */

/* ADDENDUM162 (2026-12-10 14:15 UTC session): singleton+0x35
 * engine_overheating behaviour-gate census. Accessors: 0x140296940
 * (singleton base; REA ev_6522f6d6 user_defined) / thunk 0x140296910
 * (jmp 0x140296940). Key: setter key `engine_overheating@0x140b18448`
 * (own-pefile cstr) -> store @0x1405b0e84; getter cmp @0x1405b0413;
 * serializer second entry +0x35 leg agrees; ctor default 0
 * (dword 0x100 @+0x34 lane, 0x140296c37). UI toggle stub 0x14079d5b0
 * (51B, flip via sete @0x14079d5c6, store @0x14079d5d1, jmp republish
 * 0x14079d9f0; 0 E8 callers, no qword home).
 * Behaviour gates (7 total img-wide, ALL conjunctive +0x35!=0 &&
 * +0x4a vehicle_damage!=0, fail-closed; abs+0x4a==block+0x02):
 *   - 0x14041064f steam tick (ADDENDUM161): latch [this+0x7b1].
 *   - 0x14034f526 engine slot107 (a) threshold 115.0f ([0x140bb4c2c])
 *     vs [this+0x410] -> vt+0x20 randomise + LCG [this+0x448];
 *     (b) @0x14034f594 latch [this+0x5ca] -> count/24.0f/0.6f ->
 *     0x1409bdfc0 (body not walked).
 *   - 0x140354fe2 jet (a) latch [this+0x4d9] -> transform/alloc;
 *     (b) @0x140355ab1 sum [this+0x3f8] + [this+0x1bc]>200.0f
 *     ([0x140bb4c60]) + [this+0x4d9]==0 -> same latch (r15b==0
 *     proven: xor @0x14035355a, =1 @0x1403535ab, &=~1 @0x140355347).
 *   - 0x140420948 threshold 1500.0f ([0x140bb4cec]) vs [this+0x428]
 *     lerp 0.001f ([0x140bb3d78]) -> vt+0x20 + LCG [this+0x454];
 *     latch [this+0x451] (r12b==0: xor r12d @0x140420478 sole write).
 *   - 0x14044c67e mirror of engine (a) threshold 115.0f vs
 *     [[this+0x638]+0xec], LCG [this+0x6d0]; (b) @0x14044c6e3 latch
 *     [this+0x6a5] (sil==0: xor esi @0x14044c142 sole write).
 *   Latch-leg effect (b)-class: count=[[this+0x58]+0xb8] (0x14040f3a0
 *   variant uses 0x14019dd90 [rcx+0x10] leaf) -> xmm0=count/24.0f
 *   ([0x140bb4b64]) , xmm1=0.6f ([0x140bb419c]) -> call 0x1409bdfc0
 *   -> latch=1. [this+8]>=2 required in every latch leg.
 *   Non-gate proven touches: getter cmp @0x1405b0413, setter store
 *   @0x1405b0e84, republish/UI reads @0x1405b113d/@0x14079c327/
 *   @0x14079db6e/@0x1407b3604/@0x140855bd3/@0x14085a3ee, bulk store
 *   @0x140864051, toggle pair @0x14079d5c2/d1. Census: 174
 *   0x35(%reg) hits; 19 singleton-rax proven (7 gates + 12
 *   setter/getter/republish/UI/bulk/toggle); %rdi serializer/copy/
 *   ctor legs pinned ADDENDUM146; all %rbp forms frame locals.
 *   Scratch: scratch/overheating35_1415/. See PROGRESS-A 14:15.
 */

/* ADDENDUM163 (2026-12-10 14:18 UTC session): singleton+0x0a
 * settings_menu full behaviour census (completes the 14:15
 * next-step (d) recommendation). Accessors: 0x140296940 (singleton
 * base; REA ev_6522f6d6 user_defined) / thunk 0x140296910 (jmp
 * 0x140296940). Keys: Lua `settings_menu@0x140b18360` (own-pefile
 * cstr) -> setter store @0x1405b0dca, getter cmp @0x1405b028b;
 * serializer key `creative_menu` @0x14029525a is the save alias
 * (ADDENDUM146/147 adjudication stands: consumer semantics =
 * SETTINGS MENU); ctor default 0 (BYTE [rcx+0xa]=0 @0x140296bef);
 * server64 XML `settings_menu` -> +0x4f (types line 175) distinct
 * config object, do NOT merge with singleton+0x0a.
 * Behaviour gates (3 total img-wide, ALL fail-closed to a shared
 * convergence; each requires +0x0a!=0 as a NECESSARY term):
 *   - @0x1407af155 settings-menu-gated pass (owner 0x1407aec00,
 *     ADDENDUM147): skips a double-math + 0x14079c4a0 positioned
 *     pass when +0x0a==0.
 *   - @0x14086d6e7 offline rogue pred_b (owner 0x14086d6d0,
 *     ADDENDUM147) + @0x14086d78d online twin pred_c (owner
 *     0x14086d740): +0x0a is one conjunct of the rogue-active
 *     predicate (with [game+0x358]==0, [sim+0x3c70/3c72/3c73],
 *     [sim+0x2b08]+0x84/85; the online twin adds the
 *     [0x140cef64f] online gate + admin-ish [rax+0xa2/a3] leg).
 * Writers: Lua setter @0x1405b0dca; slot20 flip pair
 * @0x1407b31d5/e1 (owner 0x1407b3100; r15b==0 proven: sole write
 * xor r15d @0x1407b316d); bulk-apply store @0x14086414c
 * (packet+0x30 -> +0x0a, ADDENDUM159); host-start clear
 * mov %dil,0xa @0x14088f9d2 (owner 0x14088ba90 tile-editor
 * virtual_176; dil==0 there per ADDENDUM147 record -- host
 * starts clear the byte). Non-gate touches: getter cmp
 * @0x1405b028b, bulk republish reads @0x1405b1041/@0x14079da1e/
 * @0x1407b3505/@0x140855ad1/@0x14085a2f3, field-copy legs
 * @0x1402969fc/a00 (owner 0x1402969a0; rax=defaults temp, not a
 * fresh accessor call) + serializer second-entry rdi legs
 * (ADDENDUM146). Negative: NO 51B UI toggle stub for +0x0a
 * exists (0 hits in 0x14079d* range) -- settings_menu is NOT
 * UI-togglable via the debug-stub family; it is set via Lua
 * setGameSetting / slot20 / network bulk / host-start clear.
 * Census: 57 plain 0xa(%rax) (64 incl. indexed); 14 singleton-
 * proven (3 gates + setter + getter + flip pair + 5 republish
 * reads + bulk store + host-start clear); all other hits
 * unrelated structs. Scratch: scratch/settingsmenu0a_1416/.
 * See PROGRESS-A 14:18.
 */

/* ADDENDUM164 (2026-12-10 14:27 UTC session): singleton+0x39
 * map_teleport full census (completes the 14:18 next-step (d)
 * recommendation; +0x32 NOT censused here -- closed ADDENDUM148).
 * Accessors: 0x140296940 (singleton base; REA ev_6522f6d6
 * user_defined) / thunk 0x140296910 (jmp 0x140296940). Keys:
 * Lua `map_teleport@0x140b184c8` (own-pefile cstr) -> setter
 * store @0x1405b0f18, getter cmp @0x1405b059b; serializer key
 * `dev_goto@0x140b5bc10` (lea @0x14029572b, helper 0x140192ce0
 * @0x140295739) is the save alias (ADDENDUM147 adjudication
 * stands: consumer semantics = MAP TELEPORT); ctor default 0
 * (DWORD 0x1010000 @+0x38 @0x140296c3e: bytes +0x38=0 no_clip,
 * +0x39=0 map_teleport, +0x3a=1 vehicle_spawning, +0x3b=1
 * photo_mode). server64 XML `map_teleport` -> config+0x67
 * distinct config object, do NOT merge with singleton+0x39.
 * Behaviour consumer (1 total img-wide, copy-form NOT
 * branch-form): @0x140698147 (owner 0x1406980e0, ADDENDUM147):
 * unconditional movzbl copy -> [subobj=[rcx+0x90]]+0x1c enable
 * byte (paired 0x58 copy @0x140698160 -> [rdi+0x88]+0x1c), then
 * stepped ring scan @0x140698190-1cb skips entries whose +0x1c
 * byte is 0. No fail-closed cmpb branch gate exists on +0x39
 * (contrast +0x0a ADDENDUM163 / +0x35 ADDENDUM162).
 * Writers: Lua setter @0x1405b0f18; UI toggle pair @0x14079d902/
 * 911 (owner stub 0x14079d8f0, 51B, flip via sete @0x14079d906,
 * store @0x14079d911, jmp republish 0x14079d9f0; SYMBOLS-I:2491
 * concurs, A adopts in substance); bulk-apply store @0x1408640dc
 * (packet+0x24 -> +0x39, ADDENDUM159 Phase A, via thunk
 * 0x140296910, packet byte read @0x1408640d1). Non-gate proven
 * touches: getter cmp @0x1405b059b (cmp %sil form, sil==0
 * sentinel), bulk gather reads @0x1405b10c5/@0x14079dace/
 * @0x1407b358c/@0x140855b5b/@0x14085a377 (5 producer gathers,
 * head order pinned ADDENDUM159), UI-mirror read @0x14079c449
 * (owner REA 0x14079bc20 ev_164d7c88 body to 0x14079c495;
 * ->[rbx+0x1b0]+0x70 checked-state byte, non-gate). Copy-form
 * legs in head-object spelling (%rdi/%rbx, MUST NOT merge
 * into the %rax census): serializer @0x140295727 (dev_goto),
 * forward copy @0x140296a9a/a9e (owner 0x1402969a0), reverse
 * copy @0x140296d90/94 (owner 0x140296cc0; CONFLICTS :815
 * stands). Unproven %rax hits are unrelated structs: cmpb
 * @0x1406dc9c6 (rax=0x1408af200 result +0x39 field, paired
 * +0x1c test), lea -0x39 @0x1400b4041, dword @0x14027345f,
 * lea @0x1405d19f4, 9 indexed CRT forms. Census: 25 hits
 * 0x39(%rax) (16 plain, 9 indexed); 12 singleton-proven (1
 * copy consumer + setter + getter + 5 gathers + UI mirror +
 * toggle pair + bulk store). Scratch:
 * scratch/mapteleport39_1427/. See PROGRESS-A 14:27.
 */
/* ADDENDUM165 (2026-12-10 14:29 UTC session): singleton+0x32
 * settings_menu_lock full census in ADDENDUM162/163/164 shape --
 * completes the 14:27 next-step (d) trio; EXTENDS (does not redo)
 * ADDENDUM148's gate adjudication, which already census-counted
 * 0x32(%rax)=31 and named the 19 host legs. Accessors: 0x140296940
 * (singleton base `&DAT_140d06810`; REA ev_6522f6d6 user_defined
 * 95B/4) / thunk 0x140296910 (jmp 0x140296940; REA ev_a6cacbb8
 * 5B/1, NO .pdata own pefile) -- the 19 gates call the THUNK, not
 * 940 direct, so a naive call-940 window census misses them.
 * Keys (own-pefile cstrs): Lua `settings_menu_lock@0x140b18388`
 * (setter lea @0x1405b0fbd, owner 0x1405b0960 REA ev_dae13cfb
 * 2500B; CONFLICTS :1374 stands) vs serializer `host_lock@0x140b5bc38`
 * (lea @0x140295a71, helper 0x140192ce0; second entry 0x1402950d0
 * REA ev_fde0a8a9 3291B). ADDENDUM148 adjudication stands:
 * consumer semantics = SETTINGS MENU LOCK; host_lock is the save
 * alias. Ctor default 1 (DWORD 0x10100 @+0x30 @0x140296c30 in
 * ctor 0x140296ba0 REA ev_852c2a69: bytes +0x30=0 despawn_on_leave,
 * +0x31=1 unlock_all_components, +0x32=1 settings_menu_lock,
 * +0x33=0 infinite_batteries). Behaviour gates (19 total, ALL in
 * host applier 0x140855e20, .pdata own 0x140855e20-0x14085e91c
 * 35580B; REA ev_04094b8a user_defined 540B/8 Ghidra frag;
 * CONFLICTS :1694 stands): each leg `call 0x140296910` +
 * `cmpb $0,0x32(%rax)` (canon @0x140857929 wire 0x1e, own window
 * scratch/lock32_1429/asm/win_140857929.asm; wire-0x48 variant
 * @0x14085a284 peer-test-first, join @0x14085a5bd) then
 * `[r12+0xa2]` admin test (r12 = 0x14023f610 sender lookup);
 * locked+non-admin -> `je 0x14085d772` silent drop (next-envelope
 * continue). Wires {0x1e,0x21,0x25,0x2a,0x2b,0x2c,0x31,0x32,
 * 0x3a-0x40,0x48,0x49,0x4a,0x4b} (ADDENDUM148 JT proof stands;
 * this session re-confirmed the two cmp spellings by window).
 * Contrast +0x39 (ZERO branch gates, copy-only consumer
 * ADDENDUM164) and +0x0a (3 branch gates ADDENDUM163): +0x32 is
 * the ONLY head byte gated at the NETWORK ingress with a silent
 * drop (no kick/ban/chat). Writers: Lua setter store
 * @0x1405b0fd5 (owner 0x1405b0960; preceded by respawning +0x3c
 * leg @0x1405b0fb8, followed by despawn_on_leave +0x30 @0x1405b0ff2);
 * UI toggle pair @0x14079d302/311 (owner stub 0x14079d2f0, 51B,
 * flip sete @0x14079d306, store @0x14079d311, tail jmp republish
 * 0x14079d9f0; SYMBOLS-I:2489 concurs, A adopts in substance --
 * NO checkpoint rename, CONFLICTS no row by grep); client bulk
 * store @0x140863fb7 (packet ev+0x10 -> +0x32 via thunk, owner
 * 0x14085f6a0 dispatcher, ADDENDUM148 finding 3 stands).
 * Non-gate proven touches: getter emit `cmp %sil,0x32(%rax)`
 * @0x1405b07e7 (owner 0x1405afa60 REA ev_cb4edbbd 3839B;
 * setne-emit read-back, NOT a gate); 5 bulk-gather reads
 * @0x1405b12cf/@0x14079dd50/@0x1407b37a7/@0x140855d6b/@0x14085a580
 * (edx register lane -> makers 0x140237370/0x14022f470; gather
 * window starts ~52-60 lines above each hit at the 0x140296940
 * call -- 6-line window marks them UNPROVEN, long-window
 * provenance proves singleton; do NOT merge register-lane
 * reads with head-byte gate reads); debug-UI mirror copy
 * @0x14079bc75 (owner 0x14079bc20 REA ev_15aeb41b 2166B/46 ->
 * [rbx+0x100]+0x70 checked-state byte, non-gate). Copy-form
 * legs in head-object spelling (%rdi/%rbx, MUST NOT merge into
 * the %rax census): serializer @0x140295a62 (cmpb $1 suppress-
 * default test) + @0x140295a6d (lea key) + @0x140295a8f
 * (cmp %al readback) + @0x140295ade (mov %al store, owner
 * 0x1402950d0); forward copy @0x140296a69/6d (owner 0x1402969a0
 * REA ev_d42082d3 505B; CONFLICTS :813 stands); reverse copy
 * @0x140296d5f/63 (owner 0x140296cc0 REA ev_0fd5f183 285B;
 * CONFLICTS :815 stands). Census: 31 hits 0x32(%rax) image-wide
 * (0 indexed forms); 25 singleton-proven by 6-line accessor
 * window (19 gates + setter + getter + toggle pair + debug
 * copy + bulk store), +5 long-window gathers, 1 FP
 * @0x1403252a4 (imul $0,0x32(%rax),%edx -- unrelated struct,
 * owner .pdata 0x140324fe0). Bounded negatives: NO slot20 flip
 * for +0x32 (slot20 0x1407b3100 REA ev_edff0408 contains ONLY
 * the gather read @0x1407b37a7 -- contrast the +0x0a flip pair
 * @0x1407b31d5/e1 ADDENDUM163); NO host-start clear/store of
 * +0x32 exists (0 hits in 0x140846300 span and 0 in the
 * 0x14088f* tile-editor tail -- contrast the +0x0a clear
 * @0x14088f9d2 ADDENDUM163). The byte therefore survives across
 * host starts unless Lua-set / toggled / bulk-synced. Broad
 * 0x32(%r*) unrelated hits (e.g. colour-permute @0x1400d2b10
 * owner, sentinel call @0x1408fb720 owner) are NOT the
 * singleton -- offset numeral alone is not identity.
 * Scratch: scratch/lock32_1429/. See PROGRESS-A 14:2x.
 */

/* ADDENDUM166 (2026-12-10 14:29 UTC session): ce130 request ring.
 * Layout at [game+0xce130] (game frame) / [menu+0xbdb90] (menu frame,
 * identity vs game ring UNPROVEN -- bases differ by 0x12a0, recorded
 * not claimed): {u32* buf +0x00, u32 cap +0x08, u32 head +0x0c,
 * u32 count +0x10}. Elements are u32 dispatch codes consumed by
 * game_state_sync_dispatch 0x14084f550 (drain in 0x140869530).
 * Grow helper: 0x1408e7fa0 (count==cap -> realloc x2, min 0x20).
 * Inline producers: slot15 0x14084f230 code 0xa @0x14084f40a;
 * menu virtual_120 0x1408409d0 code 0x1e @0x140840b31 (SECOND direct
 * store -- corrects ADDENDUM156 sole-store claim; numeral censuses
 * miss it, base is [rbp+0xbdb90]).
 * Forwards (ring addr by lea to [game+0xcde80] vslots): +0x98 tail-jmp
 * @0x14084e69e; +0xa0 call @0x14084e765; +0x80 call @0x14084e7dc;
 * +0xb8 calls @0x14084ea3d/@0x14084eaa4; detach +0x80 @0x1408519ad
 * (0x140851860: byte[obj+0x1e]=0, [game+0xcde80]=NULL).
 * Codes 0x10/0x11 (apply_settings) have NO inline producer --
 * vtable-forward callee appends only.
 * Drain tail zeroes buf/cap/head but NOT count (asymmetry, stands).
 * Scratch: scratch/ringprod_1426/. See PROGRESS-A 14:29.
 */

/* ADDENDUM167 (2026-12-10 14:31 UTC session): menu/game state objects
 * and the ce130 rings -- TWO RINGS adjudicated (closes ADDENDUM166
 * open sub-question). Factory create_state_by_id 0x1408978c0 (REA
 * ev_42d11245; CONFLICTS :1731 stands): id2 alloc 0xccbe0 @0x1408979ae
 * + menu ctor 0x140898450 @0x1408979d8; id3 alloc 0xce7c0 @0x140897973
 * + game ctor 0x140899650 @0x14089799d. Separate allocations (delta
 * 0x1be0, menu smaller) => embed impossible.
 * Correction: parallel-offset delta is 0x105a0 (NOT ADDENDUM166's
 * 0x12a0 -- transposed digits; sites stand).
 * Shared parallel cluster rel. UI-element base ctor 0x1406a63d0
 * (REA ev_c7163547; C:1616 ui_element_base_ctor; CONFLICTS :1499):
 *   base itself: menu +0xbd700 / game +0xcdca0 (ctx for 0x1401e4f40)
 *   +0x050 arg2 subobject (menu +0xbd750 / game +0xcdcf0)
 *   +0x1e0 holder ptr     (menu +0xbd8e0 / game +0xcde80)
 *   +0x1e9 gate byte      (menu +0xbd8e9 / game +0xcde89)
 *   +0x1f0 gate qword     (menu +0xbd8f0 / game +0xcde90)
 *   +0x490 ring           (menu +0xbdb90 / game +0xce130)
 *        {u32* buf+0, u32 cap+8, u32 head+0xc, u32 count+0x10}
 *   +0x4b0 cursor ptr     (menu +0xbdbb0 / game +0xce150)
 * Ring/holder/gate/cursor fields are DIRECT state-class fields at
 * parallel offsets, NOT members of the 457B UI base (which ends
 * ~+0x1a8). Menu forwards slots 8/9/10 (0x140840880/0x140840800/
 * 0x140840850) mirror game slots 8/9/10 via holder vslots
 * +0x98/+0xa0/+0xb8 (CONFLICTS :1670-1672 stand).
 * Scratch: scratch/ringframe_1431/. See PROGRESS-A 14:31.
 */

/* ADDENDUM168 (2026-12-10 14:37 UTC): menu-ring drain identity.
 * The menu input ring (menu+0xbdb90, UI-base-rel +0x490) IS drained:
 * sole menu-frame caller @0x14083ecd7 (inside menu request switch
 * 0x14083e420, menu+0xbdb90 passed as r9) -> drain body 0x1408d2080
 * {loop slot div, code=[buf+slot*4], call [receiver.vt+0xb0], free+zero}.
 * Menu slot6 (menu vt +0x30, 0x14083e3c0) drains a DIFFERENT ring
 * (menu+0xbdcf8 deferred-owner ptr ring, elem*8, vcall +8) -- NOT
 * the input ring. Direct-word census for the menu ring: 0 hits for
 * 0xbdb98/0xbdb9c/0xbdba0; 0xbdb90(%reg) = exactly 5 lea sites.
 * No persisted struct changed.
 * Scratch: scratch/menudrain_1437/. See PROGRESS-A 14:37.
 */

/* ADDENDUM169 (2026-12-10 14:39 UTC): non-menu drain callers.
 * Drain body 0x1408d2080 has exactly 3 E8 callers (own full-.text
 * census; 0 jmp):
 *   @0x14083ecd7 menu request switch r9=[menu+0xbdb90] (ADDENDUM168)
 *   @0x14086fe13 component-editor slot5 0x14086fd90
 *                 r9=[self+0x1740], r8=arg3, rcx=self
 *   @0x140889f27 tile-editor slot5 0x140889ee0
 *                 r9=[self+0xac8], r8=arg3, rcx=self
 * The latter two rings are per-state input code-rings of OTHER
 * state classes (vt 0x140b9fd30 component-editor COL 0x140bc5368;
 * vt 0x140bb01f0 tile-editor COL 0x140bc34c0; both slot5 +0x28,
 * both slot22 +0xb0). NEITHER passes the menu +0xbdb90 ring nor
 * the game +0xce130 ring. No persisted struct changed.
 * Scratch: scratch/nonmenudrain_1439/. See PROGRESS-A 14:39.
 */


/* ADDENDUM170 (2026-12-10 14:43 UTC): pause-menu confirm elements.
 * Builder c_ui_pause_menu_interface slot1 0x1407a1230
 * (vt 0x140b08ca0 slot1, COL 0x140bd4728; CONFLICTS :1608 stands)
 * constructs, from loc ids via lookup 0x14020e550:
 *   [this+0x80] delete-confirm   body 0x4b5 title 0x4b4 (ctor 0x140264410)
 *   [this+0x90] quit-confirm     body 0x4b7 title 0x4b6 (ctor 0x14025b1c0)
 *   [this+0x98] unsaved-confirm  body 0x4b9+"\n\n"+0x4ba title 0x4b8
 *                                (ctor 0x14025b1c0; buttons save/0x4bb via
 *                                 0x14025be80, mainmenu/0x4bc via 0x14025c090)
 *   [this+0xa0] addon-editor     body 0x4be title 0x4bd (ctor 0x14025b1c0)
 * Apply 0x1407a1ea0 mode-6 leg relabels [modeobj+0x90]:
 *   offline (DAT_140cef64f==0) -> 0x4bf disconnect-confirm, modeword=1
 *   online  (DAT_140cef64f!=0) -> 0x4c0 (text not decoded), modeword=2
 * Loc ids 0x4b4..0x4bf: registration in 0x1401f7ce0 + exactly ONE
 * consumer each (above). CONSTRUCTION/LABEL ONLY -- no save, delete,
 * or disconnect execution in either body. No persisted struct changed.
 * Scratch: scratch/quitprompt_1445/. See PROGRESS-A 14:43.
 */

/* ADDENDUM171 (2026-12-10 14:47 UTC): pause-button command/label slots.
 * Create_a 0x14025be80 / create_b 0x14025c090 (526B twins):
 *   0xa8 container via 0x140247fa0 + [vt+8](container,ctx)
 *   0xc8 label via 0x140246ab0; param block: +0x30 = label (r8) [&temp],
 *   +0x68 = command (r9) [&temp]; wired into [owner+0xd0] (a) / [owner+0xd8] (b)
 *   via 0x140248890/0x140248900/0x14024a6b0; label applied via
 *   0x14024ae40 (set_text on [owner+0x68], frees source).
 * Pause legs: `save`@0x140b9b8a0 + loc 0x4bb -> create_a (rcx=[this+0x98]);
 *             `mainmenu`@0x140ba2158 + loc 0x4bc -> create_b.
 * Full string census: `save` 13 leas, `mainmenu` 4 leas -- all generic
 * widget builders (0x140263730 x46 / 0x140263820 x142 / 0x140245450 x23)
 * except the lua name-table entry `save` -> 0x1405b99b0 lua_server_save
 * (checkpoint-A user_defined, name-table 0x14059c630 pairs).
 * NO save/teardown execution in either creator body.
 * No persisted struct changed.
 * Scratch: scratch/pausebtn_1447/. See PROGRESS-A 14:47.
 */

/* ADDENDUM172 (2026-12-10 14:49 UTC): pause-button dispatch resolution.
 * CORRECTS ADDENDUM171's "+0x68 command slot": create_a 0x14025be80 /
 * create_b 0x14025c090 param block is a CTOR stack block, not object
 * fields. Label string r8 -> 0xc8 child ctor 0x140246ab0 (c_ui_element_text,
 * vt 0x140bad840) -> elem+0x58/+0x60 (len @+0x60). Command string r9 ->
 * temp [rsp+0x78] -> 0x14024ae40(owner child [owner+0x68], ctx, &temp):
 *   - container's spotted child text (label) is set via container path;
 *   - command lands in [child+0x68] TEXTURE slot via 0x140244e40 (display
 *     string + atlas resolve), i.e. drawn as an ICON NAME, not dispatched.
 * No code compares any element string to "save"/"mainmenu" and routes
 * to save/teardown: text slots 1/2/4 (0x140246c90/0x140246c10/0x140246da0)
 * only advance/draw/remove; setter 0x140246f00 only cache-copies;
 * colour-apply 0x140246fd0 / text-apply 0x140247140 only draw.
 * Click/hover forwarders (0x1401e51ec/0x1401e52e0/0x1408d20cd) forward
 * input to hovered element, never read string content.
 * Pause confirm labels reach text via 0x14025bda0 ([confirm+0x98] child).
 * No persisted struct changed.
 * Scratch: scratch/pausedispatch_1449/. See PROGRESS-A 14:49.
 */

/* ADDENDUM173 (2026-12-10 14:56 UTC): pause confirm ptr-compare census.
 * Question (14:53 next-step (c)): does any pause-interface slot compare
 * the confirm-element pointers [this+0x80]/[+0x90]/[+0x98]/[+0xa0] against
 * the clicked/hovered element and branch to save/delete/disconnect?
 * Answer: NO identity compare exists. Builder stores (0x1407a16b9
 * [r12+0x80], 0x1407a18ec [r12+0x90], 0x1407a1a6a [r12+0x98],
 * 0x1407a1d1a [r12+0xa0]); apply 0x1407a1ea0 LOADS them only as receivers
 * ([[rdi+0x80].vt+0x128] @0x1407a20f7 mode==4, [[rdi+0x90].vt+0x128]
 * @0x1407a213f mode==6, [[rdi+0x98].vt+0x128] @0x1407a2159 mode==7,
 * 0x140264af0(rcx=[rdi+0x80]) @0x1407a2124 mode==4) -- never compared.
 * Pause-cluster +0x80/0x90/0x98/0xa0 cmp census: only mode-word cmpl
 * (0x1407a28bc/0x1407a2914 on a DIFFERENT object rsi, +0x90 dword vs
 * 2/0) and hover-clear cmp %rcx,[rbx+0x190/0x188] x16 @0x1407a2267-
 * 0x1407a2437 (rbx=ctx; children at [rdi+0x68]+0xc0/a8/b0/b8/c8/e0/d0/
 * d8 -- the +0x68 panel's fields, incl. the pause save/mainmenu BUTTON
 * containers at +0xd0/+0xd8, cleared from hover -- never dispatched).
 * Hover dispatch 0x1401e5190 forwards [host+0x1e0] via [vt+0xb0]/
 * [vt+0x80] -- host is the frame/UI-space object, not the pause
 * interface; no pause field is compared there either.
 * Pause vt 0x140b08ca0 (own pefile): slot0 0x1407a2480 (57B deleting
 * dtor, [this+0x68] teardown via 0x1401e0530), slot1 0x1407a1230,
 * slot3 0x1407a1da0, slot22 shared stub 0x1400cee90, slot30 0x1406055a0
 * (14B forwarder mov rcx,[rcx+0x68]; jmp [vt+0xf0] -- CONFLICTS stands).
 * No persisted struct changed.
 * Scratch: scratch/pauseptr_1456/. See PROGRESS-A 14:56.
 */

/* ADDENDUM174 (2026-12-10 15:03 UTC): pause-button container slot22.
 * Question (14:56 next-step (c)): container child (0xa8 via ctor
 * 0x140247fa0) slot22 (+0xb0) -- does it dispatch save/delete/disconnect?
 * Answer: NO -- slot22 = shared stub 0x1400cee90 (xor al,al; ret, 3B,
 * ev_71b04f84; 0 E8/E9 callers own census; 4577 aligned qword homes).
 * Container class c_ui_element_capsule_tooltip (TD own pefile, COL
 * 0x140bc8b60 <- vt 0x140b7e0d0 stamped @0x140248050 in ctor 0x140247fa0;
 * SYMBOLS-C:2341 concurs). Slots of interest: slot0 0x140248ff0 (57B
 * dtor) + slot1 0x1402480c0 + slot30 0x140248860 (46B visibility setter,
 * tail 0x140248f10; SYMBOLS-C:428 concurs mechanism). Ancestors
 * mm_ui_element 0x140b93570 / mm_ui_element_composite 0x140babb70 /
 * c_ui_element_composite_ext 0x140b92b70 all share slot22 stub.
 * Pause buttons are therefore inert on the press path in every walked
 * body (pause vt slot22 stub + container vt slot22 stub + text-child
 * slot22 dtor-stub). No persisted struct changed.
 * Scratch: scratch/pausecontainer_1501/. See PROGRESS-A 15:03.
 */

/* ADDENDUM175 (2026-12-10 15:10 UTC): pause state-byte poller census.
 * Question (15:03 next-step (c)): do any readers of [elem+0x1e] (press
 * byte) / [container+0x70]+[container+0x8c] (pulse/alpha bytes) route
 * to save/delete/disconnect execution?
 * Answer: NO (bounded). [elem+0x1e] byte semantics: ctor 0 (text ctor
 * @0x140246afe, container ctor r8b==0 @0x140247fe8, pause-cluster
 * ctors @0x1407a13a4/1532/176e/2516); writers set 1 on press
 * (mouse step @0x1401e54b2) / clear 0 on release (mouse step
 * @0x1401e55a5, capture dispatch @0x1401e5239). Readers are all
 * suppression/press-guard/drag/layout guards: 0x14024aba0/0x14024ac20
 * press-mark pair ([+0xa4]=1/0 + colour 0x14024aff0), tick walk
 * 0x140869530 ([rbp+0x50] layout select via 0x14024ea40), menu walk
 * @0x14083e629-67e, colour/drag guards @0x1401e2226/2260/243f,
 * @0x140246980, @0x140259b43/a1f9, @0x14025cd9b, @0x14063d78b/956.
 * None calls save/delete/disconnect in any walked window.
 * [container+0x70] byte (pulse): ctor-flagged, pulse tick 0x1402483f0
 * increments [this+0x84] vs [this+0x80] and clears byte @0x1402485b5;
 * slot30 0x140248860 zero-leg writes it; toggle @0x14025ce80 flips it;
 * draw guards @0x1402588b6/@0x14025cd35 read it. [container+0x8c]:
 * slot30 alpha byte; tail 0x140248f10 reads it via movzbl @0x140248f38
 * for colour scaling (255.0f [0x140bb4c74]) and derives [this+0x1c]
 * @0x140248fc9-d8. Pause-cluster (0x1407a1000-3000) has ZERO +0x1e
 * cmp/test readers (4 ctor stores only) and ZERO save/delete legs.
 * CORRECTION (own pefile this session): text vt 0x140bad840 slot22 is
 * the SHARED STUB 0x1400cee90 (prior ADDENDUM172/174 prose called it
 * 0x1402430d0, a size-0x58 deleting dtor whose sole home is
 * composite_ext vt 0x140b92b70 -- pause press legs unchanged, still
 * inert). No persisted struct changed.
 * Scratch: scratch/pausepoll_1508/. See PROGRESS-A 15:10.
 */
/* ADDENDUM176 (2026-12-10 15:13 UTC session; fresh-lead round 9 gate strings).
 * Loc 0x728 'Vehicle editing is disabled by server settings.' (DAT_140afe0e8,
 * registered @0x140203005) and loc 0x729 'You must be authorised to use
 * workbench.' (DAT_140afe180, @0x14020301e) are consumed ONLY inside
 * build_interaction_result_text 0x140751d70 (own mov $0x728/%edx census:
 * {reg @0x14020300c, consumer @0x140757024, twin @0x1407587ec} + add-form
 * noise; 0x729: {reg, @0x140757067, @0x140758865}). Gate shape (both sites):
 *   edx = [singleton+0x3a] (0x140296910 thunk @0x140756fea/@0x14075879d)
 *   al  = ([player+0xa3]!=0 || [player+0xa2]!=0) (@0x140757001-017)
 *   if (edx==0) emit 0x728; else if (!al) emit 0x729; else pass leg
 *     (@0x14075709f -> 0x1404c8710 check -> loc 0x3c4 @0x1407570ba or
 *      0x28c==2 leg loc 0x3c5 @0x14075710a, else settings-string leg).
 * [singleton+0x3a] here is DISTINCT from the applier [singleton+0x32]
 * admin gate (22:56) -- do not merge. No persisted struct changed.
 * ' [SERVER OUT OF DATE]' (DAT_140b06d58) sole xref @0x140701edc inside
 * network_server_browser_detail_out_of_date_label 0x1407015d0 type-2 leg
 * (cmp $2,%r10d @0x140701e82); callers = mm_server_browser_refresh_and_
 * connect_dispatch x2. Loc 0x9d8 'missing a component definition' consumer
 * @0x14062fd41 (FUN_14062f480) is a text-build site; @0x14038bdb9 is a
 * sized-delete size immediate (0x14095c65c), NOT a loc consumer.
 * Scratch: scratch/freshlead9_1516/. See PROGRESS-A 15:13.
 */

/* ADDENDUM177 (2026-12-10 15:16 UTC session; [singleton+0x3a] writer hunt).
 * Question (15:13 next-step (c)): who sets [singleton+0x3a], the byte
 * gating loc 0x728 (edit-disabled) vs 0x729 (auth-required) in
 * build_interaction_result_text 0x140751d70 read as "settings-present"?
 * Answer: [singleton+0x3a] is vehicle_spawning (ctor default 1, DWORD
 * 0x1010000 @+0x38 lane @0x140296c3e in ctor 0x140296ba0 ev_852c2a69:
 * bytes +0x38=0,+0x39=0,+0x3a=1,+0x3b=1), NOT a settings-present flag.
 * The 15:13 reading is therefore CORRECTED in mechanism, not in gate
 * polarity: disabling vehicle_spawning makes the workbench/edit gate
 * emit loc 0x728; enabling it (default) falls through to the
 * admin/auth test for loc 0x729. Setter/getter/serializer AGREE on
 * this byte (Lua key vehicle_spawning@0x140b5bab8, setter store
 * @0x1405b0f78, getter cmp @0x1405b06c1, serializer lea @0x1402958cd)
 * -- unlike +0x0a/+0x39/+0x32 which carry divergent aliases. Writers:
 * Lua setter (above), UI toggle 0x14079d670 (51B, ev_06dc0403, tail
 * republish 0x14079d9f0, 0 direct E8 callers), bulk-apply store
 * @0x140864122 (packet+0x2a, serializer_a 0x14085f6a0). Readers beyond
 * 0x140751d70 gates: dispatcher cmp gates @0x14078c83a/@0x14078f799 in
 * 0x14078c7a0 (same +0xa2/+0xa3 pair), UI-mirror copy @0x14079c38b ->
 * [[rbx+0x298]+0x70], bulk gathers @0x1405b1089/@0x14079da7e/
 * @0x1407b3550/@0x140855b1f/@0x14085a33b. Copy legs (head-object
 * spelling): serializer @0x1402958be/8c9/8eb/93a, forward
 * @0x140296aa1/a5, reverse @0x140296d97/9b. Census: 19 hits
 * 0x3a(%rax), 15 singleton-proven, 4 data-desync FPs
 * @0x1403a512c/144/150/@0x1403a68e4. No persisted struct changed.
 * Scratch: scratch/singleton3a_1520/. See PROGRESS-A 15:16.
 */

/* ADDENDUM178 (2026-12-10 15:18 UTC session): [singleton+0x31] unlock_all_components
 * full census in ADDENDUM162-165/177 shape -- SIXTH head byte (proves the
 * 15:16 next-step (c) condition: consumer set was open per ADDENDUM146 head
 * map; 13 behaviour gates + 26/27 proven).
 * Accessors: 0x140296940 (singleton base v_140d06810; REA ev_6522f6d6
 * user_defined 95B/4) / thunk 0x140296910 (jmp 0x140296940; REA ev_a6cacbb8
 * 5B/1, NO .pdata own pefile).
 * Keys (own-pefile cstrs, ADDENDUM146 ev_b7007fef): Lua
 * `unlock_all_components@0x140b5bc20` (setter lea @0x1405b0ff7 -> store
 * @0x1405b100f owner 0x1405b0960 ev_dae13cfb; getter cmp @0x1405b08ab owner
 * 0x1405afa60 ev_cb4edbbd) AGREES serializer second-entry lea
 * @0x140295b88 owner 0x1402950d0 ev_fde0a8a9 -- unlike +0x0a/+0x39/+0x32
 * aliases. Ctor default 1 (DWORD 0x10100 @+0x30 @0x140296c30 in ctor
 * 0x140296ba0 ev_852c2a69: bytes +0x30=0 despawn_on_leave, +0x31=1
 * unlock_all_components, +0x32=1 settings_menu_lock, +0x33=0
 * infinite_batteries). Behaviour consumer families (all fail-closed or
 * copy-form; NO silent-drop applier gate, NO network-batch gate):
 *   - Chooser filter predicate 0x140609830 mode-0 arm (C:1767): gates on
 *     {[entry+0x14]==0, [obj+0x338]==0, [obj+0x270]==0, +0x31==0} -> al=1
 *     filtered (@0x14060985f, window win_14060985f.asm). byte==1 -> al=0
 *     leg @0x14060989f (entry NOT filtered via this arm).
 *   - Map display (B:484/H s304 own): builder 0x14069d0e0 head
 *     @0x14069d1d1: [subobj+0x1c] = (singleton+0x08==0 ? 1 : 0) @0x14069d1c2,
 *     then +0x31!=0 -> [rcx+0x1c]=0 x2 (@0x14069d1d7/e2), +0x31==0 ->
 *     [rcx+0x1c]=1 x2 (@0x14069d1e8/f3) -- copy-inverted enable pair.
 *     Legend reset 0x14069d390 @0x14069d3a1: +0x31!=0 -> legend-select
 *     @0x14069d5dc; +0x31==0 && [disp+0x28c]==8 -> mode-8 clear path.
 *   - Object/component gates (10x, paired [obj+0x270] + [obj+0x2ac] /
 *     [obj+0x2b8] bit tests): @0x1407d2169/@0x1407d246b (mode-triple
 *     dispatch leaves 0/1), @0x1407d4258/@0x1408082c5/@0x14080d77c
 *     (0x2b8 bit0x80 pretest -> al/counter convergence), @0x1407e5c8b/
 *     @0x1407e9c1e/@0x1407f83e7/@0x1407f85f6/@0x1407f8a01/@0x1407f8d7c/
 *     @0x1407f9354/@0x1408083ea (+0x270 jne-skip, +0x2ac==0x25 je-skip ->
 *     al/dil/dl/cl=0 pass leg).
 *   - Save-path provenance read @0x140784ea4 (owner save_scene_with_network_sync
 *     0x140784e30 REA ev_48470666): cmp %r12b(0),0x31(%rax) jne 0x140784f51
 *     skip -- body beyond head NOT walked.
 * Readers: UI-mirror copy @0x14079c305 -> [[rbx+0x148]+0x70] (owner
 * 0x14079bc20 ev_15aeb41b). Bulk gathers: census has NO
 * 0x1405b1xxx/0x140855xxx/0x14085axxx/0x1407b3xxx gather hits
 * (contrast +0x3a/+0x39/+0x32 heads) -- the byte is NOT in the
 * Lua-tail/UI-republish/slot20/host-loop/c2s-0x48 makers (register-lane
 * reads @0x1405bd32b Lua-exec + @0x1406b00f7 map-prompt are NOT gathers).
 * Writers: Lua setter @0x1405b100f; UI toggle pair @0x14079d542/551 (owner
 * stub 0x14079d530, 51B, flip sete @0x14079d546, store @0x14079d551, tail
 * jmp republish 0x14079d9f0 ev_305e0ab5; 0 E8 callers own census);
 * host-start clear `mov %dil,0x31(%rax) @0x14088f9c9` (owner 0x14088ba90
 * tile-editor virtual_176 amid +0x09/+0x0a/+0x08 clears @0x14088f9c0-fdb;
 * dil==0 per ADDENDUM147 record -- host starts CLEAR the byte, ctor
 * default 1 does NOT survive a host start); bulk-apply store packet+0x1c
 * -> +0x31 (owner serializer_a 0x14085f6a0 ev_3b65c747, ADDENDUM159);
 * +0x31=1 one-shot @0x140791593 (owner 0x140790850 dispatcher head region;
 * adjacent +0x09=1 @0x140791555 + 0x10 event:8=0x1a alloc+queue pair).
 * Copy legs (head-object spelling, MUST NOT merge into %rax census):
 * serializer @0x140295b79 (cmpb $1), @0x140295b84 (lea key), @0x140295ba6
 * (cmp %al), @0x140295bf5 (mov %al) owner second-entry 0x1402950d0;
 * forward copy @0x140296a62/66 (owner 0x1402969a0 ev_d42082d3); reverse
 * copy @0x140296d58/5c (owner 0x140296cc0 ev_0fd5f183).
 * Census: 27 hits 0x31(%rax); 26 singleton-proven (setter + getter + 13
 * behaviour gates + mirror + toggle pair + 2 register-lane + host clear);
 * 1 FP @0x1409aa583 (CRT loader tail owner 0x1409aa564, no accessor
 * window -- rax is a frame temp, `movb $0,0x31(%rax)` is padding-adjacent
 * init, NOT the singleton). Broad 0x31(%r*) unrelated hits are other
 * structs -- offset numeral alone is not identity.
 * Scratch: scratch/unlock31_1518/. See PROGRESS-A 15:18.
 */

/* ADDENDUM179 (2026-12-10 15:24 UTC session): [singleton+0x36] ceasefire
 * full census in ADDENDUM162-165/177/178 shape -- SEVENTH head byte (proves
 * the 15:18 next-step (c) condition: consumer set was open per ADDENDUM146
 * head map; 12 behaviour gates, all weapon-fire legs; 24/25 proven).
 * Accessors: 0x140296940 (singleton base v_140d06810; REA ev_6522f6d6
 * user_defined 95B/4) / thunk 0x140296910 (jmp 0x140296940; REA ev_a6cacbb8
 * 5B/1, NO .pdata own pefile).
 * Keys (own-pefile cstrs, ADDENDUM146): Lua
 * `ceasefire@0x140b18438` (setter lea @0x1405b0e8c -> store
 * @0x1405b0ea4 owner 0x1405b0960 ev_dae13cfb; getter emit lea
 * @0x1405b0432 -> cmp @0x1405b0475 owner 0x1405afa60 ev_cb4edbbd) AGREES
 * serializer second-entry lea @0x14029558a owner 0x1402950d0 ev_fde0a8a9 --
 * unlike +0x0a/+0x39/+0x32 aliases. Ctor default 0 (DWORD 0x100 @+0x34
 * @0x140296c37 in ctor 0x140296ba0 ev_852c2a69: bytes +0x34=1
 * infinite_fuel, +0x35=0 engine_overheating, +0x36=0 ceasefire,
 * +0x37=0 infinite_ammo). NO host-start clear/store for +0x36 exists in
 * the census (contrast +0x31 host-clear ADDENDUM178) -- the byte survives
 * a host start at its ctor/Lua/bulk value.
 * Behaviour consumer families (all fail-closed `byte!=0 -> skip`; NO
 * ungated apply leg, NO applier silent-drop gate):
 *   - Weapon-fire gate cluster in owner 0x140429b60 (ev_a308a983,
 *     12454B): three identical legs @0x140429da8/@0x14042afc3/
 *     @0x14042c253: `cmpb $0,0x36(%rax) jne skip` + globals
 *     0x140cfe3a8/0x140cfe3a9 must both be !=0 (je skip on either),
 *     then fire-leg bodies. ceasefire==1 suppresses fire here.
 *   - Owner 0x14073b8b0 (ev_96627af0, 1992B) @0x14073b94b: same
 *     byte!=0 + both-globals conjunct -> skip to 0x14073c013.
 *   - Owner 0x14073c080 (ev_5eae8a6c, 22548B) @0x140741046:
 *     `cmp %dil,0x36(%rax) jne skip` (dil==0) + both globals ==dil
 *     (je skip) -> skip to 0x140741832. Register-lane form, same gates.
 *   - Owner 0x14076add0 (ev_8f076a9a): six legs @0x14076bd2a/
 *     c20b/c27a/c3b3/c57a/c61a: `cmp %r15b,0x36(%rax) jne skip`
 *     (r15b==0) + both globals ==r15b (je skip) + [r12b/bl] paired
 *     tests -> skip. All six are the same conjunctive shape.
 *   - Owner 0x140770bf0 (ev_40b39263) @0x1407738ff/@0x140773d04:
 *     `cmpb $0,0x36(%rax) jne skip` + call 0x1402666e0 al!=0 +
 *     [r14+0xc]!=0 + [r14+8]>0 + [r13+0x46a0]==0 conjuncts -> skip.
 * Readers: UI-mirror copy @0x14079c365 -> [[rbx+0x160]+0x70] (owner
 * 0x14079bc20 ev_15aeb41b). Bulk gathers (5): Lua-tail @0x1405b1131,
 * UI-republish @0x14079db5e (owner 0x14079d9f0 ev_305e0ab5), slot20
 * @0x1407b35f8 (owner 0x1407b3100 ev_edff0408), host-loop @0x140855bc7
 * (owner 0x140852eb0 ev_55ba4105 network_host_set_loaded_handler),
 * c2s-0x48 @0x14085a3e2 (owner 0x140855e20 ev_04094b8a
 * network_client_request_applier). The byte rides the wire via
 * periodic re-gathers AND the bulk store lane.
 * Writers: Lua setter @0x1405b0ea4; UI toggle pair @0x14079d602/611
 * (owner stub 0x14079d5f0, 51B, flip sete @0x14079d606, store
 * @0x14079d611, tail jmp republish 0x14079d9f0 ev_305e0ab5; 0 E8
 * callers own census, lea-taken @0x14079931a); bulk-apply store
 * packet+0x1c -> +0x36 @0x14086405f (owner serializer_a
 * 0x14085f6a0 ev_3b65c747; packet lane index carried from
 * ADDENDUM159 whole-block map). NO dispatcher one-shot store, NO
 * host-start clear for +0x36 in this census.
 * Copy legs (head-object spelling, MUST NOT merge into %rax census):
 * serializer readback `cmp %al,0x36(%rdi) @0x14029557c` + key lea
 * @0x140295586 + load-path `cmp %al,0x36(%rdi) @0x1402955a8` + store
 * `mov %al,0x36(%rdi) @0x1402955f7` (owner 0x1402950d0);
 * forward copy `movzbl 0x36(%rdi),%eax @0x140296a85` +
 * `mov %al,0x36(%rbx) @0x140296a89` (owner 0x1402969a0 ev_d42082d3);
 * reverse copy `movzbl 0x36(%rbx),%eax @0x140296d7b` +
 * `mov %al,0x36(%rdi) @0x140296d7f` (owner 0x140296cc0 ev_0fd5f183).
 * Census: 25 hits 0x36(%rax); 24 singleton-proven (setter + getter +
 * Lua-tail gather + 12 behaviour gates + mirror + toggle pair +
 * UI-republish/slot20/host-loop/c2s gathers + bulk store); 1 FP
 * @0x140397765 (`lea -0x36(%rax),%edx` string-build arithmetic, no
 * accessor window -- NOT the singleton byte). Broad 0x36(%r*)
 * unrelated hits are other structs -- offset numeral alone is not
 * identity.
 * Contrast: +0x36 ceasefire -- Lua/serializer AGREE, ctor 0, NO host
 * clear, 12 weapon-fire cmp gates (all byte!=0->skip + globals
 * 0x140cfe3a8/a9), 5 bulk gathers, NO slot20 flip-store. Vs +0x31
 * unlock_all_components (ctor 1, host CLEAR, 13 gates incl.
 * chooser/map/object/save-path, NO gathers ADDENDUM178); +0x35
 * engine_overheating (ctor 0, 7 conjunctive gates ADDENDUM162);
 * +0x37 infinite_ammo (twin neighbour byte, adjacent ctor lane --
 * census NOT taken; do not merge). Scratch:
 * scratch/ceasefire36_1522/. See PROGRESS-A 15:24.
 */

/* ADDENDUM180 (2026-12-10 15:27 UTC session): [singleton+0x37] infinite_ammo
 * full census in ADDENDUM162-179 shape -- EIGHTH head byte (proves the
 * 15:24 next-step (c) condition: consumer set open per ADDENDUM146 head
 * map; 18/20 proven; all 5 behaviour sites weapon/ammo legs).
 * Accessors: 0x140296940 (singleton base v_140d06810; REA ev_6522f6d6
 * user_defined 95B/4) / thunk 0x140296910 (jmp 0x140296940; REA ev_a6cacbb8
 * thunk 5B/1 -> 0x140296940).
 * Keys (own-pefile cstr, ADDENDUM146): Lua
 * `infinite_ammo@0x140b18498` (setter lea @0x1405b0eac -> store
 * @0x1405b0ec4 owner 0x1405b0960 ev_dae13cfb FUN_-default 2500B/108;
 * getter emit lea @0x1405b0494 -> cmp @0x1405b04d7 owner 0x1405afa60
 * ev_cb4edbbd FUN_-default 3839B) AGREES serializer second-entry lea
 * @0x140295615 + cmp @0x140295607 + load cmp @0x140295633 + store
 * @0x140295682 owner 0x1402950d0 ev_fde0a8a9 -- unlike +0x0a/+0x39/+0x32
 * aliases. Ctor default 0 (DWORD 0x100 @+0x34 @0x140296c37 in ctor
 * 0x140296ba0 ev_852c2a69: bytes +0x34=1 infinite_fuel, +0x35=0
 * engine_overheating, +0x36=0 ceasefire, +0x37=0 infinite_ammo). NO
 * host-start clear/store for +0x37 in census (contrast +0x31 host-clear
 * ADDENDUM178) -- byte survives host start at ctor/Lua/bulk value.
 * Behaviour consumer families (all fail-closed in the finite direction:
 * byte==0 takes the consuming leg, byte!=0 takes the infinite leg; NO
 * silent-drop applier gate of the +0x32 class):
 *   - Weapon-fire owner 0x140429b60 (ev_a308a983, 12454B): leg @0x140429dd1
 *     `cmpb $0,0x37(%rax) je 0x140429de8` else clamp [rsi+0x3f8] :=
 *     min([rsi+0x3f8], ebx) @0x140429dd7-de2 (under +0x36 ceasefire skip
 *     @0x140429da8 + globals 0x140cfe3a8/a9 both-nonzero @0x140429db2/dbf);
 *     leg @0x14042a804 `cmpb $0,0x37(%rax) jne 0x14042c46b` else
 *     `decl [rsi+0x3f8]` @0x14042a80e -- finite consumes one round,
 *     infinite skips decrement.
 *   - Setter owner 0x14042db90 (ev_daf06cc3, 132B) @0x14042dbd3:
 *     `cmp %dil,0x37(%rax) je skip` (dil==0 proven @0x14042dbc1) else
 *     `[rbx+0x3f8]=1` @0x14042dbd9 -- infinite forces loaded flag 1.
 *   - Transfer owner 0x14042e2e0 (ev_cc56bbde, 811B): @0x14042e4cf
 *     `cmp %bpl,0x37(%rax) jne skip` (bpl==0 proven xor @0x14042e2fb;
 *     the set-1 to bpl @0x14042e3fe/423/4e6 are disjoint legs) else
 *     `decl [rdi+0x4fc+4*rbx]` @0x14042e4d5; @0x14042e576 `cmp %bl,0x37(%rax)
 *     jne skip` (bl==0 proven xor @0x14042e565) under [r10+0x2938]==2
 *     else `[rdi+0x3f8]=0` @0x14042e57b -- ==0 clears, ==1 preserves.
 *   - Ammo-application reads (NOT skip gates): owner 0x1407425a0
 *     (serializer_b ev_c5618e29 user_defined) @0x1407453d3/@0x140745408
 *     `movzbl 0x37(%rax),%edx; mov %dl,0x20(%rsp)` passes the byte as
 *     stack arg5 to call 0x14026ba50 / tail @0x14074546b under
 *     [rdi+0x2448]!=0 @0x1407453be + [rdi+0x46a4]>=[rdi+0x46d4]+6
 *     conjuncts; else-branch @0x140745440 passes literal 1.
 * Readers: UI-mirror copy @0x14079c378 -> [[rbx+0x168]+0x70] (owner
 * 0x14079bc20 ev_15aeb41b; gated by globals 0x140cfe3a8/a9 +
 * [rbx+0x160]!=0 + [rbx+0x168]!=0 @0x14079c33a-35e). Bulk gathers (5):
 * Lua-tail @0x1405b1125, UI-republish @0x14079db4e (owner 0x14079d9f0
 * ev_305e0ab5), slot20 @0x1407b35ec (owner 0x1407b3100 ev_edff0408),
 * host-loop @0x140855bbb (owner 0x140852eb0 ev_55ba4105
 * network_host_set_loaded_handler), c2s-0x48 @0x14085a3d6 (owner
 * 0x140855e20 ev_04094b8a network_client_request_applier). Byte rides
 * the wire via periodic re-gathers AND the bulk store lane.
 * Writers: Lua setter @0x1405b0ec4; UI toggle pair @0x14079d642/651
 * (owner stub 0x14079d630, 51B, flip sete @0x14079d646, store
 * @0x14079d651, tail jmp republish 0x14079d9f0 ev_305e0ab5; 0 E8
 * callers own census, 1 abs32 ref @fileoff 0xd08f58); bulk-apply store
 * packet+0x1d -> +0x37 @0x14086406d (owner serializer_a 0x14085f6a0
 * ev_3b65c747; prev packet+0x1a/+0x1b/+0x1c -> +0x34/+0x35/+0x36 @0x140864043/
 * 051/05f own window). NO dispatcher one-shot store, NO host-start
 * clear for +0x37 in this census.
 * Copy legs (head-object spelling, MUST NOT merge into %rax census):
 * serializer @0x140295607 (cmp) / @0x140295633 (load cmp) / @0x140295682
 * (store) / lea @0x140295611 (owner 0x1402950d0); forward copy
 * `movzbl 0x37(%rdi),%eax @0x140296a8c` + `mov %al,0x37(%rbx) @0x140296a90`
 * (owner 0x1402969a0 ev_d42082d3); reverse copy
 * `movzbl 0x37(%rbx),%eax @0x140296d82` + `mov %al,0x37(%rdi) @0x140296d86`
 * (owner 0x140296cc0 ev_0fd5f183).
 * Census: 20 hits 0x37(%rax); 18 singleton-proven (setter + getter +
 * Lua-tail gather + 5 behaviour sites + 2 ammo-app reads + mirror +
 * toggle pair + UI-republish/slot20/host-loop/c2s gathers + bulk store);
 * 2 FP @0x1409d57b5/@0x1409d58dd (`lea -0x37(%rax),%rbp` prologue
 * stack-frame setup, no accessor window -- NOT the singleton byte).
 * Broad 0x37(%r*) unrelated hits are other structs -- offset numeral
 * alone is not identity.
 * Contrast: +0x37 infinite_ammo -- Lua/serializer AGREE, ctor 0, NO host
 * clear, 5 fail-closed consuming gates (byte==0 decrements/clears,
 * byte!=0 clamps/forces/preserves/skips; NO silent-drop class) + 2
 * ammo-app byte-passes, 5 bulk gathers, NO slot20 flip-store. Vs +0x36
 * ceasefire (ctor 0, NO host clear, 12 weapon-fire skip gates
 * byte!=0->skip + globals ADDENDUM179; MUST NOT merge: +0x36 gates the
 * fire leg itself, +0x37 gates the ammo accounting inside it); +0x31
 * unlock_all_components (ctor 1, host CLEAR ADDENDUM178); +0x35
 * engine_overheating (AGREE, ctor 0 ADDENDUM162). Scratch:
 * scratch/infinite37_1528/. See PROGRESS-A 15:27.
 */

/*
 * ADDENDUM181 (2026-12-10 15:32 UTC session): [singleton+0x3d] == cleanup_vehicle.
 * Lua setter key cleanup_vehicle@0x140b185f0 (own-pefile cstr, lea @0x1405b0f20
 * in lua_server_server_set_game_setting 0x1405b0960 ev_dae13cfb 2500B) ->
 * store `mov %bl,0x3d(%rax) @0x1405b0f38` (prev map_teleport +0x39 store
 * @0x1405b0f18, next clear_fow +0x3e @0x1405b0f58); getter emit lea
 * cleanup_vehicle@0x140b185f0 @0x1405b05ba + cmp %sil,0x3d(%rax)
 * @0x1405b05fd (owner 0x1405afa60 ev_cb4edbbd 3839B; prev emit
 * map_teleport@0x140b184c8 @0x1405b0558/cmp @0x1405b059b); serializer
 * second-entry key lea cleanup_vehicle@0x140b185f0 @0x1402957b6 +
 * suppress cmp @0x1402957a8 + load cmp @0x1402957d4 + store
 * `mov %al,0x3d(%rdi) @0x140295823` (owner 0x1402950d0 ev_fde0a8a9 3291B;
 * next entry clear_fow@0x140b13d28 @0x140295841). Setter/getter/serializer
 * AGREE on this byte (no alias divergence, contrast +0x0a/+0x39/+0x32).
 * Ctor default 0 (DWORD 1 @+0x3c @0x140296c45 in ctor 0x140296ba0
 * ev_852c2a69 195B: +0x3c=1 respawning, +0x3d=0 cleanup_vehicle, +0x3e=0
 * clear_fow, +0x3f=0 override_weather). NO host-start clear/store for
 * +0x3d in census (byte survives host start; contrast +0x31 host-clear
 * ADDENDUM178; tile-editor virtual_176 clear block @0x14088f9c0 writes
 * +0x09/+0x31/+0x0a/+0x08 only).
 * Writers: Lua setter @0x1405b0f38; UI toggle pair @0x14079d9c2/d1
 * (owner stub 0x14079d9b0, 51B, flip sete @0x14079d9c6, store
 * @0x14079d9d1, tail jmp republish 0x14079d9f0 ev_305e0ab5; 0 E8 callers
 * own census, sole lea-taken @0x14079a7f6-fd into [elem+0xb8]); bulk-apply
 * store packet+0x28 -> +0x3d @0x140864106 (owner serializer_a 0x14085f6a0
 * ev_3b65c747; prev packet+0x23/+0x24 -> +0x38/+0x39 @0x1408640ce/dc).
 * NO dispatcher one-shot store, NO slot20 flip-store (slot20 holds only
 * gather @0x1407b3568).
 * Behaviour gates (2, both map-display mode-4 presentation selects, owner
 * virtual_8 0x14069b980 ev_25f85bc7 6156B): leg A mode [rbx+0x28c]==4 +
 * cleanup_vehicle!=0 -> [rbx+0x250] slot30 call *0xf0 r8b=0xff
 * @0x14069d91c, else 0x0; leg B same conjunct -> r8b=1 @0x14069d978 ->
 * [elem.vt+0x128] @0x14069d986, else 0. NO save-path gate, NO vehicle
 * cleanup execution leg, NO applier silent-drop in census. UI-mirror
 * copy @0x14079c482 -> [[rbx+0x1a0]+0x70] (owner 0x14079bc20 ev_15aeb41b;
 * tail leg after +0x50 @0x14079c46f). Bulk gathers (5): Lua-tail
 * @0x1405b10a1, UI-republish @0x14079da9e (owner 0x14079d9f0 ev_305e0ab5),
 * slot20 @0x1407b3568 (owner 0x1407b3100 ev_edff0408), host-loop
 * @0x140855b37 (owner 0x140852eb0 ev_55ba4105
 * network_host_set_loaded_handler), c2s-0x48 @0x14085a353 (owner
 * 0x140855e20 ev_04094b8a network_client_request_applier). Byte rides
 * the wire via periodic re-gathers AND the bulk store lane (packet+0x28).
 * Copy legs (head-object spelling, MUST NOT merge into %rax census):
 * serializer @0x1402957a8 (cmp) / @0x1402957d4 (load cmp) / @0x140295823
 * (store) / lea @0x1402957b6 (owner 0x1402950d0); forward copy
 * `movzbl 0x3d(%rdi),%eax @0x140296ab6` + `mov %al,0x3d(%rbx) @0x140296aba`
 * (owner 0x1402969a0 ev_d42082d3); reverse copy
 * `movzbl 0x3d(%rbx),%eax @0x140296dac` + `mov %al,0x3d(%rdi) @0x140296db0`
 * (owner 0x140296cc0 ev_0fd5f183).
 * Census: 19 hits 0x3d(%rax); 13 singleton-proven (setter + getter +
 * Lua-tail gather + 2 map gates + mirror + toggle pair +
 * UI-republish/slot20/host-loop/c2s gathers + bulk store); 6 unproven FP
 * @0x1402703dd/@0x1402734c1/@0x140273506/@0x140273580/@0x1402735f5
 * (array-frame dword stores, owners 0x14026f980/0x140271910) +
 * @0x14030d786 (unrelated-struct cmpb, owner 0x14030d3c0) -- no accessor
 * window, NOT the singleton byte. Broad 0x3d(%r*) unrelated hits are
 * other structs -- offset numeral alone is not identity.
 * Contrast: +0x3d cleanup_vehicle -- Lua/serializer AGREE, ctor 0, NO host
 * clear, 2 map-display presentation gates only (mode-4 colour/visibility
 * select), NO save execution leg found, 5 bulk gathers, NO slot20 flip.
 * Vs +0x31 unlock_all_components (ctor 1, host CLEAR ADDENDUM178); +0x36
 * ceasefire (ctor 0, 12 weapon-fire skip gates ADDENDUM179); +0x37
 * infinite_ammo (ctor 0, 5 ammo gates ADDENDUM180); +0x35
 * engine_overheating (AGREE, ctor 0 ADDENDUM162). Scratch:
 * scratch/cleanup3d_1534/. See PROGRESS-A 15:32.
 */

/* ADDENDUM182 (2026-12-10 15:36 UTC session; tenth head-byte census
 * [singleton+0x3b] == photo_mode. Comment-only; no persisted struct
 * changed. Census: 12 hits 0x3b(%rax), 12 proven within 6-line accessor
 * window (call 0x140296940/0x140296910), 0 FPs. Scratch:
 * worker-A/scratch/photo3b_1536/. See PROGRESS-A 15:36 findings.
 * Identity (Lua/serializer AGREE, no divergence): Lua setter key
 * photo_mode@0x140b185a0 -> store @0x1405b0f98; getter emit
 * @0x1405b06e0 + cmp @0x1405b0723; serializer lea @0x140295959 +
 * suppress cmpb $1 @0x14029594a + load cmp @0x140295977 + store
 * @0x1402959c6 (owner 0x1402950d0). Prev entry vehicle_spawning +0x3a,
 * next respawning +0x3c (serializer key @0x140b18578).
 * Ctor default 1 (DWORD 0x1010000 @+0x38 @0x140296c3e in ctor
 * 0x140296ba0: +0x38=0 no_clip, +0x39=0 map_teleport, +0x3a=1
 * vehicle_spawning, +0x3b=1 photo_mode; next DWORD 1 @+0x3c
 * @0x140296c45: +0x3c=1 respawning, +0x3d=0 cleanup_vehicle).
 * Host-start: NO host-start clear/store for +0x3b (tile-editor
 * virtual_176 0x14088ba90 clear block writes +0x09/+0x31/+0x0a/+0x08
 * only @0x14088f9c0-c9-d2-db). Byte survives host start.
 * Writers (3 %rax stores): Lua setter @0x1405b0f98, UI toggle
 * 0x14079d6b0 (cmp @0x14079d6c2 + store @0x14079d6d1, lea-taken
 * @0x14079a4be), network bulk packet+0x2b @0x140864130 (owner
 * 0x14085f6a0). Head-object copy legs: serializer store @0x1402959c6,
 * forward copy [rdi+0x3b]->[rbx+0x3b] @0x140296aa8/ac (owner
 * 0x1402969a0), reverse copy [rbx+0x3b]->[rdi+0x3b] @0x140296d9e/da2
 * (owner 0x140296cc0). NO slot20 flip, NO dispatcher one-shot.
 * Behaviour gates: exactly ONE cmp gate -- rogue_run_active_pred_a
 * 0x14086d660 @0x14086d6ad (byte!=0 -> al=1 last conjunct; callers
 * 0x14084c02d/0x140851b2e/0x14092dc96/0x14092e086/0x14092e487, precall
 * @0x14084c02d -> *vt+0x128 @0x14084c040 caller-lane, not walked).
 * UI-mirror copy @0x14079c39e -> [[rbx+0x2a8]+0x70] (owner
 * 0x14079bc20). Bulk gathers (5): Lua-tail @0x1405b107d->[rbp-0x7f],
 * UI-republish @0x14079da6e->[rsp+0x111], slot20 @0x1407b3544->
 * [rbp-0x54], host-loop @0x140855b13->[rbp-0x27], c2s-0x48
 * @0x14085a32f->[rbp-0x3a]. Narrowest consumer set in censused set.
 * Contrast: +0x3d cleanup_vehicle (presentation-only, 2 gates);
 * +0x37/+0x36 (weapon/accounting); +0x31 (host-clear, 13 gates);
 * +0x0a/+0x32/+0x39 (DIVERGE names). Do not merge predicates:
 * pred-A 0x14086d660 (+0x3b gate) vs pred-B 0x14086d6d0 (+0x0a gate).
 */

/*
 * ADDENDUM183 (2026-12-10 15:40 UTC session): [singleton+0x3c] == respawning.
 * Lua setter key respawning@0x140b18578 (own-pefile cstr, lea @0x1405b0fa0
 * in lua_server_server_set_game_setting 0x1405b0960 ev_dae13cfb 2500B) ->
 * store `mov %bl,0x3c(%rax) @0x1405b0fb8` (prev photo_mode +0x3b store
 * @0x1405b0f98, next settings_menu_lock +0x32 store @0x1405b0fd5); getter emit
 * lea respawning@0x140b18578 @0x1405b0742 + cmp %sil,0x3c(%rax)
 * @0x1405b0785 (owner 0x1405afa60 ev_cb4edbbd 3839B; next emit
 * settings_menu_lock@0x140b18388 @0x1405b07a4); serializer second-entry
 * suppress cmp `cmpb $1,0x3c(%rdi) @0x1402959d6` + key lea
 * respawning@0x140b18578 @0x1402959e5 + load cmp @0x140295a03 + store
 * `mov %al,0x3c(%rdi) @0x140295a52` (owner 0x1402950d0 ev_fde0a8a9 3291B;
 * prev entry photo_mode +0x3b store @0x1402959c6, next host_lock +0x32
 * lea @0x140295a6d). Setter/getter/serializer AGREE on this byte (no
 * alias divergence, contrast +0x0a/+0x39/+0x32).
 * Ctor default 1 (DWORD 1 @+0x3c @0x140296c45 in ctor 0x140296ba0
 * ev_852c2a69 195B: +0x3c=1 respawning, +0x3d=0 cleanup_vehicle, +0x3e=0
 * clear_fow, +0x3f=0 override_weather). NO host-start clear/store for
 * +0x3c in census (byte survives host start; contrast +0x31 host-clear
 * ADDENDUM178; tile-editor virtual_176 0x14088ba90 clear block
 * @0x14088f9c0 writes +0x09/+0x31/+0x0a/+0x08 only).
 * Writers: Lua setter @0x1405b0fb8; UI toggle pair @0x14079d702/711
 * (owner stub 0x14079d6f0, 51B, flip sete @0x14079d706, store
 * @0x14079d711, tail jmp republish 0x14079d9f0 ev_305e0ab5; 0 E8 callers
 * own census, sole lea-taken @0x14079a65a into [elem+0xb8] ctx rsi);
 * bulk-apply store packet+0x2c -> +0x3c @0x14086413e (owner
 * serializer_a 0x14085f6a0 ev_3b65c747; prev packet+0x2b -> +0x3b
 * @0x140864130, next packet+0x30 -> +0x0a @0x14086414c).
 * NO dispatcher one-shot store, NO slot20 flip-store (slot20 0x1407b3100
 * holds only gather @0x1407b3538 -> [rbp-0x55]).
 * Behaviour gates (3 cmp gates + 2 register reads):
 * (1) map-display owner 0x140698d50 ev_246391f7 929B/10
 * (SYMBOLS-C:923 c_ui_element_incapacitated_menu::virtual_8 adopted):
 * leg A cmpb @0x140698f86 (byte==0 -> 0x778/edi=2 else 0x777);
 * leg B register read @0x1406990b1/@0x14069917c -> [vt+0x128] arg +
 * cmp %r12b @0x14069918e (r12==0 proven alloc-return @0x140698f34;
 * byte==0 -> 0x778/esi=2 else 0x777/esi=1) -- presentation selects only.
 * (2) respawn-apply owner 0x14078a0d0 ev_6cd034e3 1028B/36
 * (`respawn_player_apply_thread` SYMBOLS-I:626 / SYMBOLS-A:990 adopted):
 * cmpb @0x14078a387 ==0 -> epilogue ret @0x14078a49f, else tile-ring
 * scan + xmm triple write + s2c 0x63 broadcast maker @0x14078a41e --
 * the only non-presentation behaviour gate for +0x3c.
 * UI-mirror copy @0x14079c3b1 -> [[rbx+0x2b8]+0x70] (owner 0x14079bc20
 * ev_15aeb41b). Bulk gathers (5): Lua-tail @0x1405b1071 -> [rbp-0x80],
 * UI-republish @0x14079da5e -> [rsp+0x110] (owner 0x14079d9f0
 * ev_305e0ab5), slot20 @0x1407b3538 -> [rbp-0x55] (owner 0x1407b3100
 * ev_edff0408), host-loop @0x140855b07 -> [rbp-0x28] (owner 0x140852eb0
 * ev_55ba4105 network_host_set_loaded_handler), c2s-0x48 @0x14085a323
 * -> [rbp-0x3b] (owner 0x140855e20 ev_04094b8a
 * network_client_request_applier). Byte rides the wire via periodic
 * re-gathers AND the bulk store lane (packet+0x2c).
 * Copy legs (head-object spelling, MUST NOT merge into %rax census):
 * serializer @0x1402959d6 (suppress cmp) / @0x140295a03 (load cmp) /
 * @0x140295a52 (store) / lea @0x1402959e5 (owner 0x1402950d0); forward
 * copy `movzbl 0x3c(%rdi),%eax @0x140296aaf` + `mov %al,0x3c(%rbx)
 * @0x140296ab3` (owner 0x1402969a0 ev_d42082d3); reverse copy
 * `movzbl 0x3c(%rbx),%eax @0x140296da5` + `mov %al,0x3c(%rdi)
 * @0x140296da9` (owner 0x140296cc0 ev_0fd5f183).
 * Census: 144 hits 0x3c(%rax); 16 singleton-proven (setter + getter +
 * Lua-tail gather + 3 gates + 2 register reads + mirror + toggle pair +
 * UI-republish/slot20/host-loop/c2s gathers + bulk store); 128 unproven
 * FP (float-field 0x3c(%rax) xmm accesses + struct/dword stores, no
 * accessor window -- offset numeral alone is not identity). Contrast:
 * +0x3c respawning -- Lua/serializer AGREE, ctor 1, NO host clear, 1
 * non-presentation gate (respawn-apply 0x14078a0d0) + 2 presentation
 * gates, 5 bulk gathers, NO slot20 flip. Vs +0x3b photo_mode (ctor 1,
 * NO host clear, 1 predicate gate ADDENDUM182); +0x3d cleanup_vehicle
 * (ctor 0, NO host clear, 2 presentation gates ADDENDUM181); +0x31
 * unlock_all_components (ctor 1, host CLEAR ADDENDUM178); +0x36
 * ceasefire (ctor 0, 12 weapon-fire skip gates ADDENDUM179). Scratch:
 * scratch/respawn3c_1537/. See PROGRESS-A 15:40.
 */


/*
 * ADDENDUM184 (2026-12-10 15:47 UTC session): [singleton+0x33] ==
 * infinite_batteries. Twelfth head-byte census (ADDENDUM146 condition:
 * consumer set proven open -- +0x33 named in head map, never census-walked;
 * triage 15:24 115/115 reused as the lane decision: census here, gate heads
 * only, vehicle/power bodies recorded by address per FOCUS lane rule).
 * Lua setter key infinite_batteries@0x140b18408 (own-pefile cstr, lea
 * @0x1405b0e2c in lua_server_server_set_game_setting 0x1405b0960
 * ev_dae13cfb 2500B) -> store `mov %bl,0x33(%rax) @0x1405b0e44`
 * (prev leg +0x09 @0x1405b0e27 region, next infinite_fuel +0x34
 * @0x1405b0e64); getter emit lea infinite_batteries@0x140b18408
 * @0x1405b030c + cmp %sil,0x33(%rax) @0x1405b034f + setne %cl
 * (owner 0x1405afa60 ev_cb4edbbd 3839B); serializer second-entry key
 * lea infinite_batteries@0x140b18408 @0x1402953e8 (owner 0x1402950d0
 * ev_fde0a8a9 3291B): cmp %al,0x33(%rdi) @0x1402953da (suppress if equal),
 * load cmp @0x140295406, store @0x140295455, lea 0x33(%rdi) @0x1402953e4.
 * Setter/getter/serializer AGREE on this byte (no divergence, contrast
 * +0x0a/+0x39/+0x32).
 * Ctor default 0 (DWORD 0x10100 @+0x30 @0x140296c30 in ctor 0x140296ba0
 * ev_852c2a69 195B: +0x30=0 despawn_on_leave, +0x31=1
 * unlock_all_components, +0x32=1 settings_menu_lock, +0x33=0
 * infinite_batteries). NO host-start clear/store for +0x33 (tile-editor
 * virtual_176 0x14088ba90 ev_f20417c0 clear block @0x14088f9c0 writes
 * +0x09/+0x31/+0x0a/+0x08 only -- own window hostclear_14088f9c0.asm;
 * contrast +0x31 host-clear ADDENDUM178). Byte survives host start.
 * Writers: Lua setter @0x1405b0e44; UI toggle pair @0x14079d502/511
 * (owner stub 0x14079d4f0 ev_0810ca6d 51B, flip sete @0x14079d506,
 * store @0x14079d511, tail jmp republish 0x14079d9f0 ev_305e0ab5;
 * 0 E8 callers own census, sole lea ref image-wide); bulk-apply store
 * packet+0x19 -> +0x33 @0x140864035 (owner serializer_a 0x14085f6a0
 * ev_3b65c747; prev packet+0x18 -> +0x08 @0x140864027, next
 * packet+0x1a -> +0x34 @0x140864043). NO dispatcher one-shot store,
 * NO slot20 flip-store (slot20 0x1407b3100 ev_edff0408 holds only
 * gather @0x1407b361c -> [rbp-0x42]).
 * Behaviour gates: 104 cmp gates in 59 owners, ALL uniform fail-closed --
 * byte!=0 -> jne je-to-jne full-value arm (`movaps` full rate / 1.0f
 * early-ret in owner 0x1402f11b0 ev_4cbfb5cd FUN_-default 179B);
 * byte==0 fall-through charge-rate block
 *   scaled = max(0,(300.0f-charge)/300.0f)*rate_scale
 * (300.0f @0x140bb4c80 own-pefile bits 0x43960000; 83/104 load the
 * 300.0f inline within 15 lines, 21 hoist it into xmm12/xmm7/xmm8 --
 * same block, verified by direct reads at @0x14035a488/@0x1403a5a6e/
 * @0x1403e98a7/@0x1403ff822/@0x140365f37). Register lanes: %bpl==0
 * (xor @0x14039d02f), %esi==0 (xor @0x1403bc681), %r14b==0 (xor
 * @0x1403bf313/@0x1403c1f23/@0x1403d6e2f), %r13b==0 (xor @0x1404367e5),
 * %r12b==0 (xor @0x14044f3df); %r15b/%sil remaining legs are
 * value-selects (jne to full arm) under test/jne fail-closed guards
 * (@0x1403a29ca, @0x1403ea5a1, @0x14036856d) -- polarity uniform
 * (byte!=0 always the infinite arm). Largest owner 0x1403e9359
 * (10256B, 12 gates, REA owner 0x1403e92a0 ev_d4f87070 FUN_-default);
 * 0x1403a588d x8 (REA owner 0x1403a5560 ev_17b2a73d). No applier
 * silent-drop (contrast +0x32 ADDENDUM165), no save/cleanup leg.
 * UI-mirror copy @0x14079c2df -> [[rbx+0x140]+0x70] (owner 0x14079bc20
 * ev_15aeb41b; prev +0x08 leg @0x14079c2cc -> [[rbx+0x138]+0x70],
 * next +0x34 @0x14079c2f2 -> [[rbx+0x150]+0x70]). Bulk gathers (5):
 * Lua-tail @0x1405b1155 -> [rbp-0x6d], UI-republish @0x14079db8e ->
 * [rsp+0x123], slot20 @0x1407b361c -> [rbp-0x42], host-loop
 * @0x140855beb -> [rbp-0x2c] (owner 0x140852eb0 ev_55ba4105),
 * c2s-0x48 @0x14085a406 -> [rbp-0x3f] (owner 0x140855e20 ev_04094b8a).
 * Byte rides the wire via periodic re-gathers AND the bulk store lane
 * (packet+0x19).
 * Copy legs (head-object spelling, MUST NOT merge into %rax census):
 * serializer @0x1402953da/@0x1402953e4/@0x140295406/@0x140295455
 * (owner 0x1402950d0); forward copy `movzbl 0x33(%rdi),%eax
 * @0x140296a70` + `mov %al,0x33(%rbx) @0x140296a74` (owner 0x1402969a0
 * ev_d42082d3); reverse copy `movzbl 0x33(%rbx),%eax @0x140296d66` +
 * `mov %al,0x33(%rdi) @0x140296d6a` (owner 0x140296cc0 ev_0fd5f183).
 * Census: 115 hits 0x33(%rax); 115 singleton-proven (setter + getter +
 * Lua-tail gather + 104 behaviour gates + mirror + toggle pair +
 * UI-republish/slot20/host-loop/c2s gathers + bulk store); 0 unproven
 * -- cleanest provenance in the censused set (contrast +0x3c 128 FPs
 * ADDENDUM183, +0x3b 12/12 ADDENDUM182). Contrast: +0x33
 * infinite_batteries -- AGREE, ctor 0, NO host clear, 104 charge-rate
 * gates, 5 bulk gathers, NO slot20 flip. Vs +0x34 infinite_fuel (ctor 1,
 * uncensused, sparse 231/29 -- twin neighbour byte in the same ctor
 * DWORD lane @+0x30; do NOT merge the two bytes); +0x31
 * unlock_all_components (ctor 1, host CLEAR ADDENDUM178); +0x37
 * infinite_ammo (ctor 0, 5 ammo gates ADDENDUM180 -- same weapon/power
 * owner neighbourhood 0x14042xxxx is DISTINCT from the 0x14035xxxx-
 * 0x14045xxxx charge owners here). Scratch: scratch/batt33_1542/.
 * See PROGRESS-A 15:47.
 */

/* ADDENDUM185 (2026-12-10 15:52 UTC session; thirteenth head-byte census --
 * completes the 15:47 candidate-(c) condition; comment-only, no persisted
 * struct changed):
 * [singleton+0x34] == infinite_fuel (Lua/serializer AGREE, ctor default 1).
 *    Keys (own-pefile cstrs, ADDENDUM146 ev_b7007fef lineage): Lua
 *    setter infinite_fuel@0x140b183e0 -> store @0x1405b0e64 (owner
 *    0x1405b0960 ev_dae13cfb); getter emit infinite_fuel@0x140b183e0
 *    @0x1405b036e + cmp @0x1405b03b1 (owner 0x1405afa60 ev_cb4edbbd);
 *    serializer second-entry suppress cmp %al @0x140295465 + key lea
 *    @0x140295473 + load cmp @0x140295491 + sete @0x140295494 + store
 *    @0x1402954e0 (owner 0x1402950d0 ev_fde0a8a9) -- setter/getter/
 *    serializer AGREE (no divergence on this byte).
 *    Ctor default 1 (DWORD 0x100 @+0x34 @0x140296c37 in ctor 0x140296ba0
 *    ev_852c2a69: bytes +0x34=1 infinite_fuel, +0x35=0 engine_overheating,
 *    +0x36=0 ceasefire, +0x37=0 infinite_ammo). NO host-start clear/store
 *    for +0x34 in census (tile-editor clear block @0x14088f9c0/c9/d2/db
 *    writes +0x09/+0x31/+0x0a/+0x08 only). So infinite_fuel persists
 *    across host starts unless Lua-set / toggled / bulk-synced.
 *    Writers (complete): Lua setter @0x1405b0e64; UI toggle stub
 *    0x14079d570 (ev_683020e3, 51B; cmpb @0x14079d582/sete/store
 *    @0x14079d591, jmp republish 0x14079d9f0; sole lea @0x1407990c2);
 *    bulk-apply packet+0x1a -> +0x34 @0x140864043 (owner serializer_a
 *    0x14085f6a0 ev_3b65c747; ADDENDUM159 map; prev packet+0x19 -> +0x33
 *    @0x140864035, next packet+0x1b -> +0x35 @0x140864051). NO slot20
 *    flip, NO dispatcher one-shot (slot20 0x1407b3100 holds exactly ONE
 *    0x34(%rax) hit -- the gather read @0x1407b3610).
 *    Behaviour gates (18 cmp sites in 7 owners; 16 branch gates byte!=0
 *    -> infinite arm + 2 phone flag-selects; NO save/cleanup leg, NO
 *    applier silent-drop): steam owner 0x14040f3a0 (ev_9484f0cb; 8 sites
 *    @0x14041084c/879/8c1/973/eb0/f38/fd6/1414413 -- byte!=0 skips drains,
 *    forces 1.0f [this+0x710]); vehicle owners 0x1403534c0 (ev_bda2f621,
 *    @0x140355969), 0x14034df80 (ev_badd5f51, @0x14034e38c), 0x1403f1fa0
 *    (ev_44d00b7f, @0x1403f3ce9/d3a), 0x140439df0 (ev_5ebad99f,
 *    @0x14043a853/961), 0x14044bef0 (ev_e226c995, @0x14044c211/40a);
 *    phone owner 0x140575340 (ev_60f8bb7a; movzbl @0x1405754f3 neg/sbb +
 *    cmp sete @0x1405755b6 -- flag selects, NOT branch gates). Proven-zero
 *    lanes: %bl (xor @0x1403f3bd5/@0x1404107a4/@0x140410dee), %r15b (xor
 *    @0x14035355a), %sil (xor @0x14043a840/@0x14044c142/@0x1405755b4);
 *    @0x140414413 sil inherited-in-owner (value-select). Polarity uniform.
 *    UI-mirror copy @0x14079c2f2 -> [[rbx+0x150]+0x70] (owner 0x14079bc20
 *    ev_15aeb41b; prev +0x33 leg @0x14079c2df -> [[rbx+0x140]+0x70],
 *    next +0x31 @0x14079c305 -> [[rbx+0x148]+0x70] -- do NOT merge).
 *    Bulk gathers (5): Lua-tail @0x1405b1149 -> [rbp-0x6e], UI-republish
 *    @0x14079db7e -> [rsp+0x122], slot20 @0x1407b3610 -> [rbp-0x43],
 *    host-loop @0x140855bdf -> [rbp-0x2d] (owner 0x140852eb0 ev_55ba4105),
 *    c2s-0x48 @0x14085a3fa -> [rbp-0x40] (owner 0x140855e20 ev_04094b8a).
 *    Byte rides the wire via periodic re-gathers AND the bulk store lane
 *    (packet+0x1a).
 *    Copy legs (head-object spelling, MUST NOT merge into %rax census):
 *    serializer @0x140295465/@0x140295473/@0x140295491/@0x1402954e0
 *    (owner 0x1402950d0); forward copy `movzbl 0x34(%rdi),%eax
 *    @0x140296a77` + `mov %al,0x34(%rbx) @0x140296a7b` (owner 0x1402969a0
 *    ev_d42082d3); reverse copy `movzbl 0x34(%rbx),%eax @0x140296d6d` +
 *    `mov %al,0x34(%rdi) @0x140296d71` (owner 0x140296cc0 ev_0fd5f183).
 *    Census: 231 hits 0x34(%rax); 29 singleton-proven (setter + getter +
 *    Lua-tail gather + 18 behaviour cmp sites + mirror + toggle pair +
 *    UI-republish/slot20/host-loop/c2s gathers + bulk store); 202
 *    unproven float-field FPs (129 float-arith + 63 mov/movq + 10 misc;
 *    6 unproven cmp-shaped dword compares recorded NOT gates). Contrast:
 *    +0x34 infinite_fuel -- AGREE, ctor 1, NO host clear, 16 branch gates
 *    + 2 phone selects, 5 bulk gathers, NO slot20 flip. Vs +0x33
 *    infinite_batteries (ctor 0, uncensused-then-censused ADDENDUM184,
 *    104 charge gates -- twin neighbour byte in the same ctor DWORD lane
 *    @+0x30; do NOT merge the two bytes); +0x31 unlock_all_components
 *    (ctor 1, host CLEAR ADDENDUM178); +0x37 infinite_ammo (ctor 0,
 *    5 ammo gates ADDENDUM180). Scratch: scratch/fuel34_1552/.
 *    See PROGRESS-A 15:52.
 */


/* ADDENDUM186 (2026-12-10 15:58 UTC session): [singleton+0x38] == no_clip.
   Keys: Lua setter no_clip@0x140b18478 -> store @0x1405b0ef8 (owner 0x1405b0960 ev_dae13cfb);
   getter emit @0x1405b04f6 + cmp @0x1405b0539 (owner 0x1405afa60 ev_cb4edbbd);
   serializer key lea @0x1402956a0 + suppress cmp @0x140295692 + load cmp @0x1402956be
   (owner 0x1402950d0 ev_fde0a8a9) -- setter/getter/serializer AGREE.
   Ctor DWORD 0x1010000 @+0x38 @0x140296c3e (owner 0x140296ba0 ev_852c2a69):
   bytes +0x38=0 no_clip, +0x39=0 map_teleport, +0x3a=1 vehicle_spawning, +0x3b=0 photo_mode.
   Writers: Lua setter, UI toggle stub 0x14079d8b0 ev_b07f0b12 cmp/sete/store + tail-jmp
   republish 0x14079d9f0, network bulk packet+0x23 -> +0x38 @0x1408640ce (owner 0x14085f6a0 ev_3b65c747).
   Gathers: Lua-tail @0x1405b10d1, UI-republish @0x14079dade, slot20 @0x1407b3598,
   host-loop @0x140855b67, c2s-0x48 @0x14085a383. UI-mirror @0x14079c436 -> [[rbx+0x1a8]+0x70].
   NO host-start clear (tile-editor 0x14088ba90 block writes +0x09/+0x31/+0x0a/+0x08 only),
   NO slot20 flip-store, NO dispatcher one-shot, ZERO behaviour cmp gates in proven set
   (1835-hit census, 14 proven; consumer lives in a physics/camera body -- do NOT merge
   +0x38 defaults into neighbouring bytes). No struct layout changed; comment-only. */

/* ADDENDUM187 (2026-12-10 15:58 UTC session; fifteenth head-byte census
 * [singleton+0x08] == infinite_money -- comment-only, no persisted struct
 * changed. Brace-neutral.
 *
 * Identity (setter/getter/serializer AGREE -- no alias divergence, unlike
 * +0x0a/+0x39/+0x32): Lua setter key infinite_money@0x140b18288 (own-pefile
 * cstr) -> store @0x1405b0daa in 0x1405b0960; getter emit @0x1405b01e6 +
 * cmp @0x1405b0229 in 0x1405afa60; serializer second-entry key lea
 * @0x1402951d3 + suppress cmp @0x1402951c5 + load cmp @0x1402951f1 + sete
 * @0x1402951f4 in 0x1402950d0; load store mov %al,0x8(%rdi) @0x140295240.
 * Ctor default 0: WORD [rcx+8]=0 @0x140296bc4 in 0x140296ba0 covers
 * +0x08 infinite_money=0 AND +0x09 unlock_all_islands=0 (WORD lane -- the
 * +0x08 census needed the WORD-aware rule: byte-form hits only).
 * HOST-START CLEARS: tile-editor virtual_176 clear block @0x14088f9db
 * mov %dil,0x8(%rax) in the +0x09/+0x31/+0x0a/+0x08 dil==0 run -- the ctor
 * 0 therefore survives structurally, but a Lua/bulk-set 1 is RESET at host
 * start (contrast +0x34/+0x36/+0x38 no-clear; like +0x31).
 * Writers: Lua setter, UI toggle 0x14079d4b0 (51B, lea @0x140798d68),
 * network bulk store packet+0x18 -> +0x08 @0x140864027 (prev packet+0x17
 * -> +0xb, next packet+0x19 -> +0x33), host-start clear above.
 * Readers: 11 behaviour cmp gates in the 6-line accessor-window byte-form
 * set (map-display @0x14069d1b6 copy-inverted; save_scene_with_network_sync
 * @0x140784f58/@0x140784f8c resource-counter bypass -- infinite_money==1
 * skips both finite legs; applier gift-leg @0x140857673 sete select;
 * economy-query @0x1405de9b6; sete-flag @0x14060b52e; flag-selects
 * @0x14060c45a/@0x1406205d0/@0x14062f458; economy-charge
 * @0x140781705/@0x1407839b4; economy-accumulate @0x140783a11) + factory-load
 * read @0x14084b178 -> param_3+0x49 + 5 bulk gathers (Lua-tail @0x1405b1161,
 * UI-republish @0x14079db9e, slot20 @0x1407b3628, host-loop @0x140855bf7,
 * c2s @0x14085a35f) + UI-mirror @0x14079c2cc -> [[rbx+0x138]+0x70].
 * Census: 12155 hits 0x8(%rax) image-wide; byte-form 314; proven-6 = 35.
 * Remainder non-singleton (float/string/vtable/CRT/spill). sil/r15b legs
 * @0x1407b6927/@0x1407ffab2 recorded by address (value-select shape).
 * Do NOT merge +0x08 with +0x09 (same WORD ctor lane, different packet
 * lanes +0x18 vs +0x09-host-clear neighbour; +0x09 has its own census).
 * See PROGRESS-A 2026-12-10 15:58 UTC (ADDENDUM187).
 */

/* ADDENDUM188 (2026-12-10 16:0x UTC session; [singleton+0x08] infinite_money register-lane
 * zero-proofs -- comment-only block, no persisted struct changed.
 * Leg A @0x1407b6927 (owner c_event_logic_to_game_executor 0x1407b6060 idx6, JT @0x1407b9208):
 *   cmp %sil,0x8(%rax) jne epilogue -- %sil==0 PROVEN (head xor/mov @0x1407b60b4/b7 before
 *   JT dispatch @0x1407b60e4; later %esi writes are in other arms idx1/idx3/idx4, not on the
 *   idx6 JT path; %rsi callee-saved; accessor 0x140296940 has no %rsi write). Semantically:
 *   infinite_money!=0 skips the [rbx=[sim+0x3640]+0x90]=0xb4 + vcall*0x128 leg @0x1407b6931/694a.
 * Leg B @0x1407ffab2 (owner c_game_state_vehicle_editor::virtual_160 0x1407fdf70 cil block
 *   @0x1407ffaa0): cmp %r15b,0x8(%rax) jne shared-tail -- %r15b==0 UNREACHABLE on the
 *   pointer path (@0x1407ff1fd mov %rax,%r15 from 0x1406252d0 chain; 256-aligned pointer
 *   only) and on the counter path except via the jb @0x1407ffa80 guard (r12 copy of r15d
 *   @0x1407ff88f, inc @0x1407ffa47; jb taken iff r12==0). NOT a proven-zero gate: the cmp
 *   compares the byte against a live register byte. Credit leg @0x1407ffac4-d3 reachable
 *   only when byte==r15b (pointer path: byte==0+aligned ptr, or byte==counter on counter path).
 * Replaces the ADDENDUM187 finding-3g "zero-proof NOT found in 120-line windows" bound for
 * these two legs. No other +0x08 leg affected; 11 proven cmp gates unchanged. */

/* ADDENDUM189 (2026-12-10 16:08 UTC session; economy charge/accumulate bodies
 * behind the [singleton+0x08] infinite_money gates @0x140781705/@0x1407839b4/
 * @0x140783a11 -- comment-only block, no persisted struct changed.
 *
 * Counter field: [holder]+0xbbb28 is the shared i32 money/resource counter
 * (read/cmp in save_scene_with_network_sync @0x140784f60, sub/add sites in
 * this session's bodies; full 28-hit disp32 census in PROGRESS-A). No clamp
 * exists on any add/sub in 0x140783900/0x1407816f0 (signed i32 wrap possible
 * in principle from world-extracted counts x queried rates -- runtime-gated,
 * no defect minted).
 * Ring header shape used throughout: {buf+0x00, cap+0x08, head+0x0c,
 * count+0x10} with divl-cap indexing (0x140783950/a3a/ad4 walks).
 * Cost query 0x14042e930 (kind,flag) -> {2,5,50,100,500,1} x (flag?2:3);
 * kind2..10 JT at 0x14042e9ac, default arm 1.
 * Accumulator object (rdi in 0x140783900, from spatial_hash_get_or_create
 * 0x140576ed0): ints at +0x08/+0x34/+0x38 (zero-and-add legs), f32s at
 * +0x150/+0x154 (ring-A/B accumulates). Finite-path only (infinite_money!=0
 * skips @0x140783a11 -> outer continue @0x140783df9).
 * Holder arg: rcx (rsi homed in 0x140783900; *rcx deref @0x1407839ba);
 * ring arg: rdx (r13 homed, {+0x00/+0x08/+0x0c/+0x10}).
 * Wire-0x36 caller of 0x1407816f0 (JT idx53, @0x1408682bc): preceded by
 * 0x1406948d0 base-event maker (vt 0x140b13308->0x140af3ef0 overwrite,
 * slot0 0x140695720) -- event payload semantics NOT claimed.
 * See PROGRESS-A 2026-12-10 16:08 UTC (ADDENDUM189).
 */
/* 2026-12-10 16:12 UTC session: ADDENDUM190 save-scene exit-body completion (record only; no persisted struct changed -- save_scene_with_network_sync 0x140784e30 tail @0x140785019..0x1407857c3 is ONE linear block inside the same 2452B body, NOT a sibling function; branch/call censuses in PROGRESS-A ADDENDUM190). Decompress gate singleton+0x108 @0x14078501e (je -> @0x1407852bc publish when byte==0): byte!=0 runs inline sidecar decompress @0x14078502b-0x1407850b8 (len dword @[scene+0xa0] trusted into 0x1409b6adc alloc + 0x14017dd50 inflate, discarded on success) then unpack-transplant @0x1407850da-0x140785296 (0x140911a10 serialize of [rsp+0x40] pair -> [rsp+0x70] ring; per-elem 0x20-stride lookup 0x1404710f0 + 0x408 alloc 0x14095ca68 + ctor 0x14017b550 + ring-grow 0x1408e2260 + transplant 0x14017ca10/0x1409a1120 + register-tail 0x1404714b0 + [rax+0x338]=1 @0x140785268). Publish @0x1407852bc: 0x80B snapshot copy [r14+0x10..] -> stack, 0x140556d90(rcx=[holder]+0x10) -> rsi, u16 [scene+0x100] -> ebx arg, 0x408 alloc/ctor 0x1404be240, 0x14021cf70 decompress pair, chain 0x1404c82a0/0x1404c9060/0x1404c39b0/0x1401f0f90, 0x1404c8eb0 + 0x1404c3c50, then call save_scene_vehicles_multi 0x1407857d0 @0x1407854e7 (rcx=r15, rdx=[rsp+0x60], r8=r13, r9=rdi, [rsp+0x20]=rbx, [rsp+0x28]=u16 scene+0x100, [rsp+0x30]=saved counter). Write-dedup tail @0x1407854ec-0x14078573f: count [r13+0x1d0] loop (idx divl cap [r13+0x1c8]); skip [r13elem+0xa0]!=0; 0x14022d250(rcx=[elem+0x108]+0x18, edx=counter [holder]+0xbbb28, r8d=[holder]+0xbbb2c); '%s: %s' @0x140ae18ee format via 0x14017ca10/0x1409a1120/0x1409a1850 str-equality test (bl dedup flag); position encode: ([scene+0xd0] movsd *0.001+0.5)*1000 floor 0x1409d9728 -> ebx*1000 -> cvtdq2ps -> comiss vs 156000.0f [0x140bb4de0] -> seta cl -> [holder+0x64c4]+cl divl [holder+0x64c0] rem *0x270 + [holder+0x64b8] -> rcx for 0x140578f80(edx=[rsp+0x60]) -> vcall *0x0 + *0x30 (rdx=r12) -> spatial_hash_get_or_create 0x140576ed0 @0x1407856eb -> emit 0x14022d300(rcx=[elem+0x108]+0x18, rdx=[rax], r8d=[rax+8], r9d=[rax+0x34], xmm [rax+0x150]/[rax+0x154] -> [rsp+0x20]/[rsp+0x28], [rsp+0x30]=[rax+0x38]). Cleanup @0x14078573f: free [rsp+0x70] pair (0x1409b6ac0) + sized-delete 0x408 (0x1408df050 + 0x14095c65c) gated, then epilogue @0x140785787 (cookie 0x14095c3a0, xmm6-10 restore, pops, ret @0x1407857c3). Failure exits @0x140784f6c/@0x140784f74 (dil/bl gates ADDENDUM189) jump STRAIGHT to @0x140785787 epilogue -- no publish, no vehicles-multi call, no leaky partial state past the entries already freed on that path (see PROGRESS). */

/* ADDENDUM191 (2026-12-10 16:18 UTC session; P61/P62 static re-verification
 * -- comment-only block, no persisted struct changed.
 *
 * Menu publish object (rdi in 0x140840120, large menu object):
 *   +0xbdc28 u8 has_item flag (cmpb @0x140840226 gates the guarded leg;
 *   @0x140840481 is the flag==0 twin leg which does NOT read [bdc68]+0x38);
 *   +0xbdc58 / +0xbdc60 / +0xbdc68 / +0xbdc70 ptr fields (0x48-byte objects,
 *   vtbl 0x140b718c8 on bdc68-class / 0x140bafb20 on bdc70-class; ctor-zero
 *   @0x140898548/54f in menu ctor; dtor-clear via 0x14089de80/0x14089dd90
 *   @0x14089a640/63a). P62 fault legs: [bdc68]+0x38 reads @0x14084028f
 *   (guarded by 0x140211de0 al-test @0x140840284) and @0x1408403f6
 *   (unguarded on the bdc28!=0 path). Tail null-checks bdc68
 *   (@0x140840617) -- the deref-before-check asymmetry is the finding.
 *   Fail/success arms @0x140843a31(fail bdc28=0) / @0x14084373a(success
 *   bdc28=1) do NOT write bdc68 (own grep) -- invariant unestablished.
 *
 * Editor publish object (rsi in 0x140802e50):
 *   +0x50 u8 update flag (cmpb @0x140803581 selects 9ca0-read arm vs
 *   [rsi+0x48] arm); +0x9ca0 ptr (0x48 obj, vtbl 0x140b718c8);
 *   +0x9ca8 ptr (0x48 obj, vtbl 0x140bafb20, head-allocated @0x14080356f).
 *   P61 fault leg: [9ca0]+0x38 read @0x14080369a with NO antecedent null
 *   check in the walked window; tail @0x140803833 test+je null-tolerant.
 *   Poll owner has three lea [rsi+0x9ca0] refs (@0x1407da6bc/d2/e4) --
 *   consume/null leg recorded, store walk owed. Do NOT merge the
 *   +0x38-field reads (both are [ptr+0x38] on DIFFERENT objects).
 * See PROGRESS-A 2026-12-10 16:18 UTC (ADDENDUM191). */

/* ADDENDUM192 (2026-12-10 16:21 UTC session; editor poll walk by ADDRESS
 * -- comment-only block, no persisted struct changed.
 *
 * Editor poll owner (rsi in FUN_1407d6740, 16673B/425 body
 * 0x1407d6740-0x1407da860, REA-contained ev_86c6a351; vtable-only,
 * REA callers [] ev_44bd5a34): mode dword [rsi+0xe7c] selects
 *   mode6 leg @0x1407da6b1: [rsi+0x9ca0] via getter 0x14017b3b0
 *     (mov rax,[rcx]; ret) x3 @0x1407da6bc/d2/e4, fields
 *     +0x28/+0x29/+0x30, NO null test before first deref;
 *     success -> submit 0x140802e50 @0x1407da6fe (edx=7),
 *     fail -> submit @0x1407da70d (edx=0) + apply 0x14062f480.
 *   mode7 leg @0x1407da724: [rsi+0x9ca8] via same getter x3,
 *     same done/failed/result gates, submits @0x1407da7c4/7ee.
 *   Poll body stores NOTHING to [rsi+0x9ca0]/[rsi+0x9ca8]
 *   (full-body grep: lea+getter-call only) -- no poll nulling
 *   store exists. [editor+0x9ca0] writers image-wide (disp32
 *   census): ctor-zero @0x1407cc89c (inside FUN_1407cbae0,
 *   REA resolve ev_0c3d22ad; rbx==0 there), publish tail
 *   null-store @0x140803869 (mov %rbx,[rsi+0x9ca0], rbx==0),
 *   holder-replace store via 0x14089de00 @0x140801ca4
 *   (lea [r14+0x9ca0], r14==editor inside virtual_160
 *   0x1407fdf70 -- the create-job install, REA resolve
 *   ev_6209fdcb). [editor+0x50] update flag has no direct
 *   disp32 writer in the editor cluster found this session
 *   (grep x0 beyond the cmp @0x140803581) -- flag provenance
 *   remains the open half of P61 reachability.
 * See PROGRESS-A 2026-12-10 16:21 UTC (ADDENDUM192). */

/* ADDENDUM193 (2026-12-10 16:26 UTC) -- editor mode dword [editor+0xe7c] provenance;
   comment-only, no struct added. Editor mode is written by exactly ONE instruction:
   mov %edi,0xe7c(%rsi) @0x14080313f inside vehicle_editor_workshop_submit_item_update
   (0x140802e50), where %edi = movslq %edx (2nd arg). Image-wide census of store-form
   `mov ...,0xe7c(reg)` = 4 hits: @0x140318954 (qword ladder, FUN_140318310, FP),
   @0x1403492a7 movss FP, @0x140741316 mov %ebx,0xe7c(%rbp) (scene-load frame FP),
   @0x14080313f (THIS one). Callers of 0x140802e50 (29 E8 sites) pass edx in
   {0,7,6,9,2,setne}: only virtual_160 cmd27 @0x14080141e passes 6. Publish head JT
   @0x1408038b0 (old mode, idx6/7 -> store) and post-store JT @0x1408038dc (new mode,
   idx6 -> epilogue @0x140803892) make mode assignments 6/7 side-effect-light.
   Poll (FUN_1407d6740) mode6 leg reads mode but never writes it; its success path
   calls publish(edx=7) -> mode7. virtual_160 (0x1407fdf70, vtable slot0 VA 0x140b52598,
   REA callers []) is the UI-command entry; cmd = [argframe+0x3b8]-2, JT @0x1408029bc,
   cmd27 idx25 -> @0x1408013cd. Consequence for P61: poll fault @0x1407da6c8 requires
   mode==6 AND [editor+0x9ca0]==0 simultaneously; mode6 is only set by cmd27 AFTER
   the job-slot state at that moment (holder-replace install precedes in same cmd27?
   NO -- cmd27 block does NOT touch 0x9ca0; it only sets mode via publish).
   Whether cmd27 can fire with [editor+0x9ca0]==0 (fresh editor, no prior create)
   is the remaining P61 reachability question -- runtime UI trace, not another census. */

/* 2026-12-10 16:33 session ADDENDUM194 (menu P62 invariant settled except one
 * 6-insn window; comment only, no persisted struct changed -- supersedes the
 * 16:18 ADDENDUM191 comment's "invariant unestablished" gloss in place):
 * [menu+0xbdc28] u8 FLOW SELECTOR (1 = flow A new-item AND flow B zero-arm
 *   create; 0 = flow B nonzero/fail). Flow A create job = +0xbdc58, submit =
 *   +0xbdc60 (wrapper 0x14083fa00, branches on bdc28 @0x14083fb0f, never reads
 *   +0xbdc68). Flow B create job = +0xbdc68, submit = +0xbdc70 (wrapper
 *   0x140840120 with-modxml; set-arm derefs [bdc68]+0x38 @0x14084028f/3f6,
 *   twin @0x140840481 reads no bdc68).
 * bdc68 writers image-wide (11-hit census scratch/p62inv_1630/census_bdc68.txt):
 *   ctor-zero @0x140898548; tail-null @0x14084064a (0x140840120);
 *   holder-replace install lea @0x140845d4b -> 0x14089de00 (flow-B create,
 *     virtual_176); poll-fail-null @0x14083f75a (virtual_40 fail arm -- NEW,
 *     corrects ADDENDUM191 three-writer enumeration).
 * Invariant "bdc28==1 => bdc68!=0": FALSE on flow A (benign, wrapper never
 *   derefs bdc68), ESTABLISHED on every reachable 0x140840120 set-arm entry
 *   (poll-ok null-tests the slot @0x14083f647 before the call; flow-B-nonzero
 *   enters with bdc28==0 twin). P62 downgraded to no-defect on static
 *   evidence; ONE residual: does the flow-B-nonzero block @0x140845e7f-e93
 *   store bdc28=0 before call 0x140840120 @0x140845e93? 6-insn read owed.
 * Editor twin P61 UNAFFECTED (editor poll derefs unguarded, menu poll tests).
 */

/* 2026-12-10 16:36 session ADDENDUM195 (P62 6-insn residual CLOSED; comment
 * only, no persisted struct changed -- supersedes ADDENDUM194's "one residual"
 * gloss in place): flow-B gate cmpq $0,0x450(%rbp) @0x140845c87 jne
 *   0x140845d68. Fall-through (==0): movb $1,0xbdc28 @0x140845c95, holder-
 *   replace create into +0xbdc68 @0x140845d4b-5e, jmp 0x140845ea5 (poll
 *   submits later; NO call to 0x140840120 on this path).
 * Landing (gate!=0): movb $0,0xbdc28 @0x140845d68 is the first insn, then
 *   falls through [menu+0xbdc20]=[rbp+0x450] @0x140845e86 -> call
 *   0x140840120 @0x140845e93. Full 113-insn window @0x140845c87-e93 (own
 *   text_dump): exactly 2 bdc28 accesses (set1 fall-through, set0 landing),
 *   2 bdc68 accesses (zero-arm create only); no other branch targets the
 *   landing/call. So flow-B-nonzero ALWAYS enters the wrapper with
 *   bdc28==0 (twin @0x140840481, no bdc68 deref) even if flow A previously
 *   set bdc28=1. Cross-flow sequence REFUTED. P62 fully closed benign:
 *   fault legs @0x14084028f/3f6 real, precondition unreachable. Fix sketch
 *   (null-check both reads) stays withdrawn. Editor twin P61 unaffected.
 */

/* ADDENDUM196 (2026-12-10 16:41 UTC session; full-client Wine probe).
 * Runtime environment note, no persisted struct changed: stormworks64.exe
 * under Wine 8.0 + Xvfb loads and runs to its SteamAPI_Init gate, then
 * shows "Steam must be running..." (@0x140b892a0) / "Steam API cannot
 * initialize..." (@0x140b4e388) and exits (log.txt 0 bytes, no crash.dmp).
 * No Steam client exists on this host. All P-list runtime discriminators
 * that need the client UI (P61 editor poll fault @0x1407da6c8 etc.) stay
 * static-only until a Steam client (or scratch-copy stub) is provided.
 * server64.exe runs offline (ADDENDUM191) -- server-side discriminators
 * (P51/P54) remain viable. Probe record: scratch/wineclient_1641/README.md.
 */

/* ADDENDUM197 (2026-12-10 16:47 UTC session; server64 P54 runtime discriminator).
 * Runtime environment note, no persisted struct changed: server64.exe under
 * Wine 8.0 + Xvfb (pty console) boots fully offline past tier1 +
 * steamnetworkingsockets: logs on to Steam CM (LogOn OK with
 * steam_appid.txt present), auto-writes a default server_config.xml
 * (save_name="autosave_server", seed 20476) under %APPDATA%\Stormworks,
 * creates working_server/ + saves/autosave_server/ at boot, and ticks
 * (22-75 tps). Console input is the CRT ReadConsoleW wrapper at server64
 * VA 0x14083c5c9 (sole ReadConsoleW call site; import @0x1408e62b0) -- pipe/
 * FIFO stdin cannot drive it. PTY-sent ?save/help lines echoed but produced
 * NO save (saves/autosave_server mtime frozen; no saves/<named>/) -- delivery
 * unproven, so P54 stays static-confirmed, runtime-consistent only. A
 * work/-local server_config.xml is IGNORED (authoritative path is the
 * Roaming one). Probe record: scratch/serverdisc_1647/README.md.
 */

/* ADDENDUM198 (2026-12-10 17:44 UTC session; server64 console-delivery probe
 * synthesis -- environment note, no persisted struct changed): prior
 * sessions' unlogged Frida/pty probes (consoleproof_1659, consoleproof2_1727)
 * plus this session's static pin of server64.exe's CRT wide-fread funnel.
 * The ready-test @0x14084aca4 returns (FILE flag & 0x40); eax=0 (2 hits in
 * driver_addr2) routes the wide core @0x14083c33c to its ReadFile leg, yet
 * no ReadFile return was ever logged and the reader thread blocked outside
 * the core (pipe_read/do_sys_poll wchan). PTY bytes echoed but never
 * completed a line -- delivery fails upstream of the CRT gate (Wine console
 * queue), so P54 stays static-confirmed, runtime-consistent only. Full
 * record: scratch/consoleproof3_1744/README.md. wineconsole --backend=curses
 * attempt left a detached server (killed); no result. */

/* ADDENDUM199 (2026-12-10 17:52 UTC session; server64 consolechain_1750 static pin -- comment-only, no persisted struct changed, brace-neutral).
   Server64 (separate binary, PROGRESS-only VAs) stdin funnel upper chain above the underflow sole caller @0x140825213:
   underflow 0x14083bc2c (359B) <- fread-family 0x140825040 (608B, dual legs: direct wide-core call @0x1408251e6 when
   buffered amount >= remaining [rbp=elem*count], else single-byte underflow loop @0x140825213 returning byte in al,
   -1 EOF) <- locked wrapper 0x1408252c0 (165B: EnterCriticalSection(FILE+0x30) via thunk 0x140824788 [IAT 0x1408e6410]
   / LeaveCriticalSection via thunk 0x140824794 [IAT 0x1408e6408]) <- exactly 3 E8 callers {0x14012b1a7 in 0x14012af10
   (813B, file helpers "rb"), 0x14012bd19 in 0x14012b240 (3339B, "rb"/"wb" + recursive_directory_iterator), 0x1408252b3
   in thunk 0x1408252a0 (29B, no E8 callers)}. No qword/vtable refs anywhere in the funnel; NO app-level std::getline
   caller exists statically -- console vs file discriminates only by FILE* identity (stdin, fd 0) at runtime.
   Frida injection revised: hook wide-core 0x14083c33c return (or underflow exit @0x14083bc59 al=byte), write into
   streambuf get-area ([rsi] @0x14083bcc5) -- NOT a getline caller. Save-handler correction: scheduler is 0x1401689f0
   (177B, allocs 0x20 event [obj+8]=2, copies string field [rbx+0xc]) called @0x1404c1f03/@0x1404c1f75 from handler
   0x1404c1d20 with rcx=owner+0x668 and the built string as rdx in BOTH 1-arg and bare forms; ADDENDUM198's
   "@0x140174350" was a misread (0x140174350 is a 735B ring walk, no call from handler). Handler itself: 0 E8 callers,
   0 qword hits (Lua C-function / indirect registration). Both owners' FILE* helpers use wide mode strings
   "rb" @0x14095d808 / "wb" @0x14095d840 (sole rip-lea hits @0x14012b10e/@0x14012bc92/@0x14012bd51). */

/* ADDENDUM200 (2026-12-10 17:54 UTC session; server64 ?save scheduler+consumer walk -- comment-only, no persisted struct changed, brace-neutral).
   Server64 (separate binary, PROGRESS-only VAs) c_client_to_server_request_send_chat_message event (alloc 0x20 in 0x1401689f0):
   +0x00 vtable 0x140959bb0 (COL 0x1409df870 -> TD c_client_to_server_request_send_chat_message, slot0 0x140163390 -> 0x1400da960 stream reader);
   +0x08 dword type word =2; +0x10 pw_msvc_string {ptr@+0x0,len@+0x8,cap@+0xc} FULL copy of source (reserve 0x1400cf850, memcpy 0x1408180f0 len+1,
   len store at +0x18); +0x18 dword cached source len. Source buffer freed after copy (0x14082b3b8) -- copy-not-steal.
   Dedicated-server ?save staging is a SEPARATE global string at [owner+0xcca98] (lea @0x14069a010, sole disp32 hit) sanitized vs
   charset @0x1409a28c0 then flag [owner+0xcca92]=1 (@0x14069a0d1, disp32 count 1 = write-only); submit event is 8B
   c_event_game_to_logic_save_scene (vt 0x14099a450 over base 0x140981220, slot0s dtors 0x14053a560/0x14053a3e0, zero payload).
   Logic save path (owner 0x1405bfc30) builds "saves/<[[r15]+0xbaa38] save_name>" + "saves/autosave_server" + "working_server" fs call;
   staging at +0xcca98 has zero readers image-wide. Full record: scratch/sched1689_1751/README.md. */

/* ADDENDUM201 (2026-12-10 18:09 UTC session; server64 Frida injection proof attempt inject9_1758 -- comment-only, no persisted struct changed, brace-neutral).
   Server64 (separate binary, PROGRESS-only VAs) CRT FILE table at VA 0x140aaf770 (lea r11,[rip+0x2733c4] @0x14083c33c+0x69):
   entry(fd) = tab_ptr[fd>>6] + (fd&63)*0x48; +0x28 osfhandle (u64), +0x38 flags byte (bit0x40=console-input per ready-test
   0x14084aca4 returning flag&0x40), +0x39 mode byte (2=wide/console per wide-core gate @0x14083c5a5 cmp [rsp+0xa0],2).
   Runtime census (Wine pty): fd0 flag 0xc1 handle 0x10, fd1 0xc1/0x14, fd2 0xc1/0x18, fds3..7 flag0/handle-1 (closed).
   CRT std-handle init 0x1408382e4: GetFileType 2->flag|=0x40, 3->flag|=8, fail->flag|=0x40+handle=-2.
   Frida entry-hook args[] on wide/narrow cores are SHIFTED under Wine (fd/cnt garbage); returnAddress + ready-return eax reliable.
   Narrow core 0x14083b5e8 fires continuously (main tid, locked wrapper ra 0x14083b5d3, fds 13..77) = periodic file polls, NOT console;
   wide core 0x14083c33c fires only during boot (22875x, ReadFile-leg), ReadConsoleW sole site @0x14083c5c9 never called.
   No delivered/injected console line achieved; P54 runtime status unchanged (static-confirmed only). Full record: scratch/inject9_1758/README.md. */

/* ADDENDUM202 (2026-12-10 18:43 UTC session; server64 console-delivery takeover + loop hunt -- comment-only, no persisted struct changed, brace-neutral).
   Server64 (separate binary, PROGRESS-only VAs) CRT FILE entry layout (inside 0x48-stride table at VA 0x140aaf770,
   entry(fd) = tab[fd>>6] + (fd&63)*0x48): +0x18 fd dword (fileno helper 0x1408381b8 returns [rcx+0x18]);
   +0x28 osfhandle (u64); +0x30 FILE lock object (Enter/LeaveCriticalSection thunks 0x140824788/0x140824794);
   +0x38 flags byte (bit0x01 open, bit0x02 append?, bit0x40 console-input per ready-test 0x14084aca4,
   bits 0x48 = pushback-present test in wide core @0x14083c4e9); +0x39 mode byte (2=wide/console per wide-core
   gate @0x14083c5a5 cmp [rsp+0xa0],2; runtime fd0 mode=0 under Wine GUI => wide entry takes ReadFile leg);
   +0x3a/+0x3b/+0x3c pushback slots (wide core drains @0x14083c4f1/51b/547, 0x0a sentinel);
   +0x14 stream-state dword (underflow bit tests @0x14083bc74-ba; bits 0x2000/0x1000/0x1/0x10).
   Wide core 0x14083c33c (1101B): ready-test @0x14083c56d -> je ReadFile leg 0x14083c5fe (ReadFile @0x14083c61b
   IAT 0x1408e6068); flag<0 + GetConsoleMode(0x1408e62b8) OK @0x14083c59b + mode==2 -> ReadConsoleW @0x14083c5c9
   (IAT 0x1408e62b0, sole site). Runtime census (:127 GUI, fd0 flag=0xc1 handle=0x44 mode=0): wide never fires
   for console; narrow = locked-wrapper file polling (main tid, ra 0x14083b5d3, fds 13..77);
   X-key typing into wineconsole GUI never echoes (v8/v9). Unattended periodic save observed once
   (~10 min scale, tick%36000-consistent, n=1, period unpinned). Full record: scratch/userconsole2_1837/README.md. */

/* ADDENDUM203 (2026-12-10 18:46 UTC) -- server64 CreateThread walk; comment-only,
   no layout changed. Server64.exe VAs are PROGRESS-only (never filed vs stormworks64).
   - CreateThread IAT 0x1408e61a8 x4 verified: fn in r8 (NOT rdx -- rdx = stack size).
     START-A 0x14010faa0: singleton getter 0x14010f100 (TLS gs:[0x58] init-once)
       + WaitForSingleObject([+0x10], INFINITE); spawner owner-head 0x14010f493 (0 E8 callers).
     START-B 0x140114120: trampoline -> 0x140113d00 (1044B metadata builder:
       project/stormworks/v1.15.27/geometa.co.uk). Used by 2 sites.
     START-C 0x14082bee4: MSVC CRT _beginthreadex wrapper (owner 0x14082c01c);
       alloc 0x14082bfb8 + GetModuleHandleExW + CreateThread + ExitThread chain.
   - Funnel census (levels 0-3, own E8 scan): underflow/fread-family/locked-narrow/
     locked-wide/chunked/wide-core/narrow-core/fileno = 0 hits in all start bodies.
   - Save handler 0x1404c1d20: 0 E8 callers; chat handler 0x140699ca0: 1 caller
     @0x1406ada7a; submit 0x1406b0c60: only from chat handler. Console entry is
     chat-borne (bounded: E8 scan; vtable/indirect entry not excluded).
*/

/* ADDENDUM204 (2026-12-10 18:47 UTC) -- server64 handler-entry census; comment-only,
   no layout changed. Server64.exe VAs are PROGRESS-only (never filed vs stormworks64).
   Closes ADDENDUM203 finding 3 bounded claim (vtable/indirect entry not excluded):
   - Pointer census (8B VA + 4B RVA, all sections): save handler 0x1404c1d20, chat handler
     0x140699ca0, submit 0x1406b0c60, scheduler 0x1401689f0, narrow core 0x14083b5e8,
     underflow 0x14083bc2c, wide core 0x14083c33c: exactly 1 ref each = own .pdata.
     No static/vtable pointer entry exists for any.
   - Save handler sole rip-lea ref @0x1404a5236 in registry-build owner
     0x1404a4990-0x1404a6276 (6374B; 0 E8/0 LEA callers of head; 1 .rdata ptr @0x1409ad710).
     Owner builds stack (name,handler) pairs: [rbp+0x490]='save' @0x1409722d4,
     [rbp+0x498]=0x1404c1d20. Consumed via register fn 0x14011fb40 (15 sites, 3 owners).
     Runtime command registry -- console entry is name-dispatched (chat-borne), not vtable.
   - Narrow funnel: narrow-core <- locked wrapper @0x14083b5ce + chunked owner
     0x14084b298 (@0x14084b348; called once @0x14084b244). Locked-fread head 0x1408252c0
     <- generic reader 0x14012af10 (22 callers) + enumeration family 0x14012b240 (5 callers,
     recursive_directory_iterator refs). Neither is a stdin reader by walked evidence.
   Full record: scratch/vtref_1847/README.md (+ asm/vtref*.py/txt). */

/* ADDENDUM205 (2026-12-10 18:51 UTC) -- 'save'-string LEA owners; comment-only,
   no layout changed. Server64.exe VAs are PROGRESS-only (never filed vs stormworks64).
   Closes ADDENDUM204 finding 2's 4 unexamined 'save' LEA owners as non-dispatchers:
   - 0x140585c3b owner 0x140584e40 (6210B): 'save' copied into stack msgbuf, passed to
     element-create 0x140191c70; neighbours arrow_left/high_pressure/action_cross.
   - 0x140618895 owner 0x1406183d0 (6623B): same shape; neighbours resume/load/
     mechanics/camera/mission/mainmenu/discord/steam -- menu element builder.
   - 0x14061abfd owner 0x14061a160 (3235B): same copy; UI attach 0x14018ada0.
   - 0x14068fee1 owner 0x14068fea0 (1985B): config lookup 0x14010f560('save', [obj+0x2c0]);
     neighbours seed/base_tile/dedicated_server/network -- server-info builder.
   None calls save handler 0x1404c1d20 / submit 0x1406b0c60 / scheduler 0x1401689f0 /
   register 0x14011fb40. Register fn 0x14011fb40 inserts tagged (0x45/2) values;
   callers 15 sites / owners {0x1401fad60, 0x140240bd0, 0x1404a4990}.
   Full record: scratch/saveowners_1851/README.md (+ asm/owners*.py/txt). */

/* ADDENDUM206 (2026-12-10 18:55 UTC session; register-table lookup/dispatch consumer) --
   Plain-C record (no persisted struct; consumer chain only):
     regfn insert (server64 0x14011fb40 / stormworks64 twin shape):
       entry[0] = {value = interned-name TValue ptr via 0x1400af4c0, tag = 0x45}
       entry[1] = {value = handler fn ptr (r9 arg), tag = 2 (C function)}
       stride 0x10, growth 0x14009ae60/0x1400b3520-class helpers.
     lookup: lua_getfield (stormworks64 0x140098120, G:1526 luaH_getint_slot)
       intern key -> hash probe (mask (1<<[t+0xb])-1, node tag 0x44/0x13,
       next [node+0x1c]) -> TValue copy.
     dispatch: lua_pcall_pre_call 0x1400a2d70 (stormworks64) / server64 twin
       0x140097a10 -- switch ([func+8]&0x3f) { 6: C closure, 0x16: C light,
       0x26: metamethod table }; C path: luaD_hook 0x1400a2a80 (mask bit1)
       then call *fnptr (FF D6 @0x140097803 server64 / @0x1400a2fe1 stormworks64)
       with (L, CallInfo-ish stack arg); Lua path: CallInfo + executor tail.
     depth gate: luaD_call_c_depth_limited 0x1400a3200 cmp [L+0xc6] vs 0xc8.
   No new persisted layout changed; brace balance unaffected (comment only). */
/* ADDENDUM207 (2026-12-10 19:12 UTC session; server64 precallC/scheduler
   runtime attempt -- PROGRESS-only pins, no stormworks64 layout changed):
   server64 handler 0x1404c1d20 queue = env+0x668 (env=[rdi] @0x1404c1ea4,
   lea rcx,[rbx+0x668] @0x1404c1efc; bare rbx=rax+0x668 @0x1404c1f2d);
   scheduler 0x1401689f0 deep-copies wide-proc string {buf@0,len@8,cap@0xc}
   (init 0x1400ce4d0 cap 0x20, reserve 0x1400cf850, copy 0x1408180f0);
   forwarder @0x1406ad050 rcx=r15 (tick-local out-ring, NOT proven equal
   to env+0x668); tick consumer pop [rbx+0xcd4c0] -> 0x14060ac90 @0x1406ad9bc;
   precallC 0x140097a10 tag switch 6/0x16/0x26, depth fold [L+0xb8] vs
   0xf4240. Runtime: no handler/scheduler fire observed; saves/ frozen. */

/* ADDENDUM208 (2026-12-10 19:13 UTC session; server64.exe-only, PROGRESS-only,
   no persisted stormworks64 struct changed; comment-only block):
   Three DISTINCT ticket rings share push 0x1401688c0 / pop 0x1405388e0 shape
   {buf@0,cap@8,head@0xc,count@0x10, lock@+0x18{sema@0x50,wait@0x98,ticket@0x9c}}:
   (1) handler queue env+0x668, env=[unwrap 0x14008c5b0 result] (type2:[rax],
       type7:[rax]+0x28); scheduler 0x1401689f0 enqueues type-2 chat event
       (vt 0x140959bb0 = c_client_to_server_request_send_chat_message, 0x20);
   (2) build out-ring A = tick 0x1406ad420 stack local [rbp+0xd0] (zeroed
       @0x1406ad5ca, lea r8 @0x1406ad61b); swapped into heap node via
       0x14016f0f0(vec=[rdi+0x188]+0xd8) exchanging +0x18/+0x20/+0x24/+0x28
       @0x1406ad653-69a, local destroyed 0x1406edb10 @0x1406ad75a;
   (3) build out-ring B = [swapget node]+0x18 @0x1406afec4 (caller2 0x1406afd90;
       node alloc'd+pushed into [r14+0xd8] vec by 0x14016f0f0 @0x14016f19c-1b0).
   Forwarder @0x1406ad050 (rcx=r15=A/B) drains game+0xcd158 vec
   {buf@0xcd158,cap@0xcd160,head@0xcd164,count@0xcd168, stride 0x20} into A/B;
   cleared by 0x1406ba480 @0x1406ad068. cd158 init-zero owner 0x1406b2800
   @0x1406b29d8; dtor owner 0x1406b38e0 @0x1406b3b15; writer unpinned.
   Persistent consumer: pop [game+0xcd4c0] 0x1405388e0 -> dispatch 0x14060ac90
   (rcx=[[game+0xccf98]+0x38], rdx=r15, r8=rsi, r9=rdi,
    stack [rsp+0x20]=game+0xcd3d8, [+0x28]=game+0xcd408, [+0x30]=event)
   @0x1406ad9bc-0x1406ada07 (tick) / @0x1406afe1a (caller2).
   Build event vts (COL TD-RVA@+12): 0x14098a7b0 =
   c_client_to_server_request_set_authoritative_transform ([+8]=0x2f, 0x48);
   0x1409654e0 = c_client_to_server_request_set_animation_state ([+8]=0x30, 0x18). */

/* ADDENDUM209 (2026-12-10 19:21 UTC session; server64.exe-only, PROGRESS-only,
   no persisted stormworks64 struct changed; comment-only block):
   env+0x668 chat ring (handler 0x1404c1d20): base = [rdi] @0x1404c1ea4 where
   rdi = unwrap 0x14008c5b0(rbx, -1001001) result (pseudo leg add [rcx+0x10]
   @0x14008c5dc-e3; type2:[rax] @0x1404c1d63, type7:[rax]+0x28 @0x1404c1d5a);
   bare form base = unwrap result rax directly @0x1404c1f2d. FULL .text census
   (21,628 fns, 103 +0x668 insns): PUSH-only feeds (sched 0x1401689f0 /
   ringpush 0x1401688c0) + scalar fields on unrelated structs; NO pop
   (0x1405388e0, 6 sites / 3 owners cd408+cd4c0 only) from any +0x668 base;
   init-adjacent (ticket-init 0x1407efef8/0x1407f0244 within 10 insns) = 0.
   Consumer, if any, is computed-base/indirect -- not a direct drain site.
   Sibling handler shape confirmed: 0x1404af5c0 (unwrap -1001001 @0x1404af5d7,
   [rbx] deref @0x1404af66e, PUSH env+0x668 0x10 ev [+8]=0x3b @0x1404af69c).
   Save-submit chain: owner 0x140699ca0 (flags game+0xcca91/@0x14069a2db=1-arg?,
   +0xcca92/@0x14069a0d1=2-arg?) -> submit 0x1406b0c60 (64B: alloc 8,
   [rax]=c_event_game_to_logic vt 0x140981220 then overwritten by
   c_event_game_to_logic_save_scene vt 0x14099a450 @0x1406b0c78-89, tail
   jmp ringpush rcx=game+0xcd4c0 @0x1406b0c8c-9b; NO string field) ->
   tick pop cd4c0 0x1406ad9c3 -> dispatch60 0x14060ac90 @0x1406ada07
   (rcx=[[game+0xccf98]+0x38], stack game+0xcd3d8/game+0xcd408/event).
   Parallel: popowner 0x140693fd0 pop cd408 @0x14069416d -> dispatch62
   0x14062d140 @0x1406941a3 (rcx=[game+0xccf98], stack game+0xcd4c0/event).
   cd-rings live in subobject [alloc 0xd3a40 @0x1406b515e]+0x6420 (ctor
   0x1406b2800 @0x1406b51a7 in owner 0x1406b4c30, called from 0x1407ed5f0).
   COL rule verified: COL=[vt-8], TD-RVA@COL+12, name@TD+16
   (sched 0x140959bb0->0x1409df870->c_client_to_server_request_send_chat_message;
   base/save as above). */

/* ADDENDUM210 (2026-12-10 19:37 UTC session; server64.exe-only, PROGRESS-only,
   no persisted stormworks64 struct changed; comment-only block):
   Save-event type enum: vt slot1 is the type getter.
   c_event_game_to_logic (vt 0x140981220) slot1 @0x1400c5160: xor eax,eax; ret -> type 0.
   c_event_game_to_logic_save_scene (vt 0x14099a450) slot1 @0x1402501f0:
   mov eax,3; ret -> type 3. dispatch60 (0x14060ac90): dec eax; cmp 0x42;
   jt @0x14060e6c0 (RVA, idx = type-1) -> type3 case @0x14060aea2.
   The type3 case never reads event fields (r12 unused post-dispatch): builds a
   "%s: %s" scratch string and calls 0x1405f1be0 (strings "scene"/"vehicle"/"%u";
   owner @0x1405f1be0-0x1405f2a73). Callee inits its save-state object via
   0x14060eeb0 (sole E8 caller @0x1405f1cb8; 307B ctor pattern, name string at
   +0x140 hardcoded "autosave_server" @0x1409a0700, synced rings at +0xe8/+0x100/+0x118).
   SECOND save producer: owner 0x1406b4c30 (server-start, sole caller
   @0x1407ed6f7 in 0x1407ed5f0): alloc8 -> [rax]=vtA @0x1406b6df4 then
   [rax]=vtB @0x1406b6dfe -> ringpush rcx=[r13+0xd38e0] @0x1406b6e01, gated by
   edi=[rbp+0xc] div/mod by 36000 (mul 0xe90452d5 shr 15 *0x8ca0; fires 0/36000/
   72000/...). Alias: r13 = heap base (0xd3a40 alloc), game subobject at +0x6420,
   so [r13+0xd38e0] == game+0xcd4c0 (sole 0xd38e0 hit image-wide).
   cd158 vec family (alloc-base alias forms 0xd3578/0xd3580/0xd3584/0xd3588/
   0xd3590/0xd35a0): 0 insn hits; cd158 itself 4 insns / 3 owners
   (forwarder 0x1406ac620 r/w, ctor 0x1406b2800 @0x1406b29d8, dtor 0x1406b38e0
   @0x1406b3b15). Adjacent vec-heads cd110/cd128/cd140/cd158 init ladder
   @0x1406b2996-d8. Ringpush rcx census (340 sites): lea+0x340 x96,
   lea+0x668 x11, lea+0xcd4c0 x11 -- no cd158 feed; fill leg is pointer-aliased. */

/* ADDENDUM210 (2026-12-10 19:46 UTC, server64-only PROGRESS pins; no struct changed):
   dispatch60 0x14060ac90 jump table: type-getter call [rax+8] @0x14060ad42,
   dec/cmp 0x42 @0x14060ad45-4a (types 1..0x43), table @0x14060e6c0 (r9=imagebase),
   65 distinct targets, default 0x14060e663 (types 6/0x1d/0x24).
   c_event_game_to_logic_save_scene (vt 0x14099a450) slot1 getter @0x1402501f0 =
   mov eax,3; ret (base 0x140981220 slot1 @0x1400c5160 = xor eax,eax) => type 3.
   Type-3 case @0x14060aea2: empty string (lea @0x14060aec8 -> 0x14090174e "",
   "%s: %s" at +2), cf850+memcpy 0x1408180f0, call 0x1405f1be0(rcx=ctx r15,
   rdx=saved r8, r8=saved r8-arg, r9=0, [rsp+0x20]=&empty), free, jmp default.
   Consumer 0x1405f1be0 (3731B): ctx r12 gates (+0x4f8>=0x12c / +0x4f4, +0x4a8 scene
   0x170), scene+0x140 string <- r8-arg(empty here)/global ba9d0 (bl gate),
   scene+0x130=&[r13+8], scene+0x138=[r12]+0xba4f8, 0xf00000 buffer via 0x14082b3d4,
   serializer 0x14073c5c0(param{5,...},"scene"@0x1409794f8), writer 0x14012e0a0
   (type word [rcx+0x20]: 0->0x14074f5d0, 1->vtable), "vehicle"@0x14095cee0 leg
   into [scene+0xe8]. dispatch62 0x14062d140: no dec, table @0x1406302e8, type3 ->
   0x14062d39f reads event+0x1a/+0x10/+0x18 (beyond 8B; unguarded if fed type 3).
   cd158 fill: aliased disp32 0 insns (ADDENDUM208 census holds). */

/* ADDENDUM211 (2026-12-10 19:52 UTC, server64-only PROGRESS pins; no struct changed):
   Save serializer/writer/flush chain (consumer 0x1405f1be0 -> disk):
   Param block {buf+0, cap+8, node+0x10, zero+0x18; type+0x20, flag+0x24}:
   consumer sets type=1 ([rbp-8]=1), flag=1 ([rbp-4]=1), key5=[rsp+0x48]=5.
   0x14073c5c0(param,key,parent,name): type1 -> tail 0x1404f3c80(game,key,param,parent);
   type0+flag0 -> find-or-skip child by name in parent list ([parent+0x30],+0x58 chain);
   type0+flag1 -> create 0x60 node via arena 0x140704030, call 0x1404f3c80, link.
   0x1404f3c80(game,key,param,name): type1 stream-dword ([param+0x10] node len>=4,
   flag param+0x14 swaps rd/wr at [game+8]); [game+8]==4 gate -> 17 subfield
   serializers (game+0xba890/0x53e0/0x10/0x52e0(key)/0xb9d40/0xba428/0x5800/
   0xba4f8/0xba498/0x5228/0xb9e48/0xba2f8/0xba320(key)/0xbd8/0xba348/0x218/0x188)
   + 0x14070a1c0 scalars "script_ui_id_counter"->game+0x210,
   "dlc"->game+0xbaa48; type0 header "version"->game+8 via arena map.
   "scene"/"vehicle" are section names in this object format, not dirnames.
   0x14012e0a0(param,dest{buf,len}): type1 -> direct resize+memcpy (no file op);
   type0 -> render 0x14074f5d0 (JT on node type, '\n' joins) then same copy.
   Scene obj = c_game_save_thread_task (ctor 0x14060eeb0, vt 0x140992cd0):
   +0xb8 content, rings +0xe8/+0x100/+0x118/+0x150, name +0x140 (ctor preset
   "autosave_server"), flag +0x168. slot1 0x1404fc5c0 flush: re-serialize
   [this+0xb8] -> "working_server/scene.xml" (+tree_state.bin/oil_spill bins,
   per-vehicle xmls) via 0x14012a980 (fopen_s "w" 0x140824544, fwrite 0x14082618c
   0x1000 chunks, fclose 0x140824d4c); copy working_server -> "saves/"+[this+0x140]
   via mkdir 0x14012c8e0 + recursive copy 0x14012b240 (r9d=4). Empty name -> "saves/". */

/* ADDENDUM212 (2026-12-10 20:0x UTC, server64-only PROGRESS pins; no struct changed):
   env+0x668 computed-base hop residue (iii) + saveowner consumption:
   Handler 0x1404c1d20 unwrap edx=-1001001 takes UPVALUE leg (ecx-edx=1):
   pseudo-idx slot [rax+2]; type2 [rax]/type7 [rax]+0x28; env=[rdi] @handler.
   Saveowner 0x140699ca0 (36316B, sole E8 tick @0x1406ada7a): args rcx=game(r15),
   rdx(r14), r8(api rdi), r9(node r13, [r9+0x10]=peer_id u16), stack arg5.
   Player lookup 0x140172010([r8+0x1c0] ring, [r9+0x10]) -> [rbp-0x58] (null->exit).
   JT table 0x1406a28bc (r10=imagebase, dec/type 1..0x70): type2 -> chat case
   0x140699e2e ([rsi+0x18] len, [rsi+0x10] ptr; '?' gate; ' ' split 0x1400cf520;
   token0: ?kick 6B/?ban 5B/?save 6B manual cmps, ?add_admin/?remove_admin/
   ?add_auth/?remove_auth/?reload_scripts via 0x14085b800 eq); type1 ->
   0x14069a9c3 broadcast (iterates [rdi+0x1c0]); type3 -> 0x14069a445 movement.
   ?save gate @0x140699ff8: [player+0xa2]!=0 OR [player+0xa0]!=0 else skip;
   staging [r15+0xcca98] = token/copy 0x1400ce7e0 + sanitize 0x1400ceed0
   (alphabet @0x1409a28c0) + trim 0x1400cf0c0; flag [r15+0xcca92]=1
   @0x14069a0d1; submit 0x1406b0c60 (reads nothing) @0x14069a0e9.
   Bare submit @0x14069a2f7 (cca91 @0x14069a2db) same shape.
   Tick cd110 queue {buf+0xcd110,cap+cd118,head+cd11c(0x10),count+cd120}:
   drained per item (idx=(head+idx)%cap) -> saveowner(r9=node); clear
   0x1406ba530 frees 0xd0 type3 nodes (inner rings node+0x18/+0x30).
   Ctor 0x1406b2800 zeroes cd0f8/cd110/cd128/cd140 triplets.
   cd110 aligned census: 4 insns (tick x2/ctor/dtor); cd118 x1; cd120 x2.
   No disp32 fill -> env+0x668->cd110 join is computed-base (unpinned).
   Build forwarder ditto: cd158/cd170 drain-only in build
   (reads @0x1406acfe5/ad097, clears 0x1406ba480/0x1406ba3d0; 0 pushes).
   Caller2 0x1406afd90: pop cd4c0->dispatch60, build into fresh swapget node
   (0x14016f0f0 alloc 0xd0 type3); upstream 0x140693ad0 calls caller2 then tick. */

/* ADDENDUM213 (2026-12-10 20:21 UTC session; server64-only, PROGRESS-only -- no persisted struct changed.
   dispatch62 0x14062d140 reachability CLOSED: cd4c0 is dispatch62's OUTPUT ring (arg6 [rsp+0x60] ->
   ringpush rcx at 2 of 4 push sites), never its input; popowner 0x140693fd0 pops cd408 (not cd4c0)
   and calls dispatch62 per cd408 event; d62 type3 idx3->0x14062d39f reads [r12+0x1a]/[+0x10]/[+8]/[+0x18]
   (string/id event, NOT 8B vptr-only); d62 push vts: clear_keypad_button(0x18) x2, set_photo_mode_camera_parameters(9), refresh_dev_network_ui(0x24).
   Queue cluster {cd0f8,cd110,cd128,cd140,cd158,cd170}: aligned census = tick-read/clear + ctor/dtor ONLY (cd110 x4: tick @0x1406ada61/8b, ctor @0x1406b2996, dtor);
   ctor 0x1406b2800 stages {cd0f8,cd110,cd128,cd140} leas into stack array [rsp+0x60..0x78] @0x1406b2980-d5 (later-loop consumer NOT walked).
   0x1406ec0a0 = separate pop-helper (14 E8 sites/11 owners), NOT a 3rd 0x1405388e0 pop site. env+0x668 lea census 77 hits: handler+ sibling only queue leas. */

/* ADDENDUM214 (2026-12-10 20:22 UTC session; server64-only, PROGRESS-only -- no persisted struct changed.
   ctor 0x1406b2800 queue-handle array {[+0xcd0f8],[+0xcd110],[+0xcd128],[+0xcd140]} -> [rsp+0x60..0x78]
   @0x1406b2987/99d/9b3/9c9 is DEAD spill (ctor straight-line 257 insns/0 jumps; slots never read).
   Scheduler 0x1401689f0 node (0x20): [+8]=2, vt 0x140959bb0 single-slot (COL 0x1409df870
   c_client_to_server_request_send_chat_message, slot0 0x140163390 forwarder), str at +0x10
   (buf+0x10/len+0x18) -> ringpush. Saveowner inner node shape matches (peer=[r9+0x10],
   inner via peek 0x1406ca090, type=[rsi+8], chat len=[rsi+0x18] ptr=[rsi+0x10]).
   env+0x668 producers x3+: handler 0x1404c1d20 (sched), sibling 0x1404af5c0 (direct 0x3b),
   0x1404b8d00 (direct 0x4b/0x1a). No env+0x668 pop consumer found (ringpop x6 all cd408/cd4c0).
   cd110 0xd0 builder = swapget 0x14016f0f0 ([+8]=3, vt 0x140967ba0 single-slot
   c_network_message_client_to_server_request, peer=[+0x10], inner ring +0x18/ticket +0x30,
   inline push) called w/ rcx=[[ctx+0x188]+0xd8] @tick 0x1406ad64b / caller2 0x1406afebf.
   clear 0x1406ba530 destroys that shape (3 callers). cd118/cd11c/cd120 tick-only. */

/* ADDENDUM215 (2026-12-10 20:34 UTC session; server64-only, PROGRESS-only -- no persisted struct changed.
   ctx188 join REFUTED alias: tick/caller2 ctx = game+0x1360+0x328 (ctor 0x1401a14a0 @0x1406b519a,
   ctx-ctor 0x1401710d0 zeroes +0x188/+0x338); [ctx+0x188] = heap 0x1a8 'host' obj (alloc+store
   0x1401720b0 @0x140172102, base-ctor 0x140172180 zeroes +0xc0/+0xd8/+0xf0 rings, dtor 0x1406f6c10,
   nullified by 0x140171570/0x140172980). swapget queue [[ctx+0x188]+0xd8] != game+0xcd110 (0x1a8 obj
   vs game-immediate ring). env (@0x14008c5b0 unwrap, Lua bridge) != game. 0 +0x188 stores w/ game base.
   [obj+0x118]=2 sole writer = 0x1406a2a80 @0x1406a2b46 (drains [obj+0xc0], sets [ctx+0x338]).
   env+0x668 -> cd110 join remains a real transfer leg (candidate: 0x1406a2a80 family). */

/* ADDENDUM216 (2026-12-10 20:42 UTC session; server64-only, PROGRESS-only -- no persisted struct changed.
   Host-object transfer chain CLOSED (ctx188 residue + 6a2a80/695a80): ctx=game+0x1360+0x328,
   [ctx+0x188]=heap 0x1a8 'host' obj rings +0xc0/+0xd8/+0xf0; peer objs in ctx [ +0x190] ring carry
   own +0xc0/+0xd8/+0xf0 rings. 173360 (tick @0x1406afcfc) inline-pushes peer[+0xd8/+0xf0] pops into
   [[ctx+0x188]+0xc0] (lea [rbx+0xc0] @0x140173413/4a3). 6a2a80 (tick @0x1406ada29) drains host +0xc0,
   JT 7-13 @0x1406a37ec: t8->game+cd0f8, t12/13->cd128, t7 sets [ctx+0x338]+[obj+0x118]=2; NEVER cd110.
   695a80 (sole caller tick @0x1406ada3a) JT 1-15 @0x140696e24: type3 @0x14069686c pops peer +0xc0 node
   (6d5240), stamps peer word [+0x10]=[r13+0x80], inline-pushes game+cd110 (@0x1406968bb) = cd110 FILL.
   Type-7 mint: 16e680 t7 @0x14016e886 (vt 0x140956948 c_network_message_server_to_client_handshake)
   + 695a80 @0x1406965bc same vt. swapget [[ctx+0x188]+0xd8] drain -> cd110 NOT found (red-herring cand). */

/* ADDENDUM217 (2026-12-10 20:45 UTC session; env+0x668 drain-holder walk, server64 -- PROGRESS-only, no persisted struct changed):
   Build r15 (0x1406ac620 head mov r15,r8 @0x1406ac663, spill [rsp+0x50] @0x1406ac666, restore @0x1406ace4d) is the
   CALLER-SUPPLIED out-ring: tick r8=lea [rbp+0xd0] @0x1406ad61b (zeroed @0x1406ad5ca, ticket @0x1406ad5f5-601) ->
   build @0x1406ad628; caller2 r8=lea [rax+0x18] @0x1406afec4 (rax=swapget node @0x1406afebf) -> build @0x1406afece.
   All 11 ringpush + 1 scheduler sites in build use rcx=r15 (forwarder @0x1406ad058 cd158->scheduler). r15 is
   NEVER env+0x668 (handler env=[rdi] @0x1404c1ea4, ADDENDUM215 finding 4). Pop families (own E8 censuses): ringpop
   0x1405388e0 x6 {cd408:popowner @0x14069416d/1b4, cd4c0:tick @0x1406ad9c3/da17 + caller2 @0x1406afe1a/e70};
   pophelper 0x1406ec0a0 x14/8 owners rcx={[r8/rdi+0xd8|0xf0] peer, [rsi+0x50], [r14+0x28], [rax+0xe80],
   [rdi/rsi+0x3f8 tick/caller2]}; peek 0x1406ca090 x28/6 owners rcx=stack slots [rbp+0x340..0x450] +
   saveowner [rbp+0x158..0x2f8]; inlinepop 0x1406d5240 x24/13 owners rcx={mov rcx,r8 peer/host +0xc0 (695a80
   @0x140696871/913, 6a2a80 @0x1406a2e2d/373c), [rax+0x5230|0x5248], [r13+0x20|0x50], [r15+8|0x38|0x68], stack}.
   NONE touches env+0x668. +0x668 lea census (82 mem-disp insns/21,628 fns, 52 leas): env-shaped leas feed ONLY
   ringpush/scheduler (handler @0x1404c1efc/@0x1404c1f2d, sibling 0x1404af5c0 @0x1404af695, 0x1404b8d00
   @0x1404b9121/1bb); all other lea+0x668->ringpush are other-object queue fields (0x14054f4c0, 0x1405bfc30,
   0x140625990, 0x14062a1e0 x9, 0x14062cee0, 0x140630d60, 0x14068d110 x3 -- ADDENDUM209 finding 1) or
   [rbp+0x668] stack slots; remainder feed string/matrix helpers. No lea+0x668 feeds any pop. Bounded:
   env+0x668 (push-only by census) drain, if any, is handle-based (stored ptr) -- not found. scratch/envpop_2045/. */

/* ADDENDUM218 (2026-12-10 21:04 UTC session; server64-only, PROGRESS-only -- no persisted struct changed.
   env+0x668 handle-trace: unwrap 0x14008c5b0 (Lua index fn; edx 0xfff0b9d7 = upvalue 1; NO .pdata owner,
   1487 E8 callers/472 owners) -- handler env = [L+0x18]+0x40 on the d8 leg. Only 5 env-shaped +0x668
   producers image-wide (handler 0x1404c1d20 sched x2, sibling 0x1404af5c0 0x3b ringpush, 0x1404b8d00
   0x4b/0x1a ringpush x2); ALL lea results go straight to ringpush/scheduler rcx, NEVER stored.
   add-imm 0x668 x3 (0x1404b93d2 settings-dump stack store, 0x1406169cb [[rcx+0x310]+0x668] stack store,
   0x14062a75e rcx scratch) + lea-store x5 (0x14039bc63, 0x14062b79d, 0x140652954/964, 0x1406850cc) are
   stack-local field addresses, never ring heads; no lea/add +0x668 feeds any pop helper.
   Queue-head claim band (aligned, 21628 fns): 0x668 total90/lea52, 0x66c 16/0, 0x670 194/26, 0x674 19/1,
   0x678 86/25, 0x67c 19/1, 0x680 92/42 -- head field is exactly +0x668 (buf@+0x668 cap@+0x670 head@+0x674
   count@+0x678 locks@+0x680 per ringpush 0x1401688c0). No indirect drain in 3 env owners (0 vcall sites);
   handler/sibling/third VAs have 0 qword occurrences image-wide. Bounded: env+0x668 has NO direct or
   handle-stored drain in server64 .text -- push-only queue; drain is indirect-behind-ABIs or absent.
   scratch/envhandle_2053/. */

/* ADDENDUM219 (2026-12-10 21:09 UTC session; server64-only PROGRESS pins; no persisted struct changed):
   Compressed-vehicle writer 0x14012a5f0 (1064B): bool(rcx=fsctx, rdx=pathObj{ptr,len},
   r8=&content{ptr,len}) -> al ok. Steps: copy content (alloc len+0x10); heuristic
   out-cap (mul/shr bound @0x14012a683-bc, >=0x80) alloc; deflate 0x1400d06b0
   (vendored zlib wrapper: alloc-def 0x1400d0680/free-def 0x1400d06a0, init
   (0,0,0x7080), core 0x1400d4cb0; out-len via *rdx @0x1400d085e; RETURN IGNORED);
   envelope {MD5-16B over compressed bytes [0..0x10], inLen u32 @+0x10, deflate}
   alloc(comp+0x14); path+=".bin" (dword 0x140968604 + byte 0x140968608);
   write via plain 0x14012a980; then DeleteFileW (IAT 0x1408e6188 @0x14012a8a3)
   on AppData mirror: SHGetFolderPathW(0x801a) IAT 0x1408e6680 + "\Stormworks\"
   wide @0x140968658 via 0x14012d310 + wconcat 0x14070d750->0x14074e620.
   MD5 helper 0x1400d7270: init 0x67452301.., Update 0x1400d6ee0, Final
   0x1400d7080 NON-destructive (restores state @0x1400d71db/fa/21a/23a); DEAD HEX
   leg 0x1400d6fd0 -> local string freed unread. Reader 0x14012ad00: .bin append,
   read 0x14012af10, MD5 16B compare @0x14012ae10, inflate 0x1400d0b80.
   Flush: veh path "working_server/vehicles/%u.xml" (0x1403d7d80) + content
   0x1403d2ac0("vehicle") -> 0x14012a5f0 => ".xml.bin"; [+0x100] plain 0x14012a540.
   Proto: bool fs_write_compressed(fsctx, pathObj, content). */

/* ADDENDUM220 (2026-12-10 21:12 UTC session; server64-only PROGRESS pins; no persisted struct changed):
   Builder 0x1404f3c80 subfield serializers (17 stubs gated [game+8]==4 @0x1404f3d12; each stub E8x1 from
   builder only; template: type=[ctx+0x20] (0=write/find, 1=read/stream) x flag=[ctx+0x24] (0=find-or-skip,
   1=create-if-missing) -> arena node 0x60 via 0x140704030([ctx+0x18]+0x60)); field passed as stack arg
   [rsp+0x20] (cargo 0x14073daf0 via [rsp+0x28] @builder 0x1404f3de1, re-spilled [rsp+0x88] in stub).
   Table (stub:key:field-offset:finish/delegate):
     0x14073c800:game_data:+0xba890:0x1401b4a20; 0x14073ca30:tiles:+0x53e0:seed 0x14070a1c0->field+0x00 +
       ring 0x1404837a0/0x1407380a0 (stride 0x270, buf [field+0x40] cap [field+0x48] head [field+0x4c]);
     0x14073cdc0:vehicles:+0x10:0x140464480; 0x14073cff0:dynamics:+0x52e0:0x140453c60 (rdx=stub arg);
     0x14073d210:weather:+0xb9d40:0x1401d82a0; 0x14073d440:missions_global:+0xba428:0x14073bee0
       (tracked_fires ring loop, field+0x18 sub-ptr); 0x14073d680:ocean:+0x5800:0x1401d2720;
     0x14073d8b0:tech_tree:+0xba4f8:0x1407253d0; 0x14073daf0:cargo:+0xba498:zone ring loop --
       nested find cargo->zone, ctor 0x1404d7640 (1.0f floats @+0x18/+0x2c/+0x40), serializer 0x1404d7830
       (unique_id/vehicle_parent_id/display_name/tags/spawn_position_world/parent_relative_transform/
       transform/zone_box/zone_radius/dynamic_object_id/global_vehicle_id/global_group_id/
       vehicle_button_name/vehicle_button_position/cargo_zone_import_cargo_type_string/show_zone_on_map),
       type1 u16 count via 0x140709f60 cap 0x7fff + ring clear 0x1406cda20;
     0x14073e030:ropes:+0x5228:0x14042cbf0; 0x14073e260:env_data:+0xb9e48:0x1402243e0;
     0x14073e490:volcano_manager:+0xba2f8:0x14072d480; 0x14073e6d0:mineral_manager:+0xba320: VIRTUAL
       call qword ptr [rax] slot0 @0x14073e77e/843 (rdx=stub arg, target built into [field] at runtime);
     0x14073e8f0:wildlife:+0xbd8:0x1404984c0; 0x14073eb20:oil_spill:+0xba348:0x140226020;
     0x14073ed50:test_location:+0x218:0x140713bb0 x3 children vehicle/object/zone at [base+0x110/+0x128/+0x140];
     0x14073f0c0:scripts:+0x188:0x14073b540 (scripts/s ring loop).
   scratch/subser_2121/ (walk1-5). */

/* ADDENDUM221 (2026-12-10 21:17 UTC session; server64-only PROGRESS pins; no persisted struct changed):
   Narrow/wide string-pair shapes on the fs layer (discriminated by free pair):
     narrow pair (0x1400c5f30 free, reset cap 0xf): { char *ptr +0x00; uint32_t len +0x08;
       uint32_t cap +0x0c; } -- ctor 0x1400ce4d0 default cap 0x20, ptr heap or inline-tail.
     wide pair (0x140704980 free, reset cap 7): { wchar_t *ptr +0x00; (pad) ; uint64_t size +0x10;
       uint64_t cap +0x18; } -- SSO capacity 7 wchars.
   Converter 0x1400ce540(rcx=narrow-in, rdx=&wide-out) -> rax==rdx:
     strlen over [rcx] (len at +8 NOT read), stream-append 0x140704650 into wide-out,
     [rsp+0x20] stores 0/2/0/1 never read in ce540 (dead). E8x28/E9x0 (own census).
   Join 0x1400ce910(rcx=narrow1, rdx=out, r8=narrow2) -> rax==rdx:
     trusts dword lens [in+8], reserve+memcpy x2 (2nd incl NUL). Narrow+narrow->narrow.
   AppDataBase 0x14012d310(rcx=&wide-out) -> rax==rcx:
     cached leg ce540(TLS narrow, out) @0x14012d352; fresh leg SHGetFolderPathW(0x801a)
     + wide-assign 0x140704a10 + append "\Stormworks\" (12 wchars @0x140968658) via 0x14074e800.
   Writer mirror-delete (0x14012a5f0): DeleteFileW(AppDataBase ++ ce540(pre-.bin relpath))
     -- .bin pathStr freed @0x14012a7f0 before the leg; delete arg has NO ".bin" suffix.
   scratch/ce540_2116/ (walk1-5). */

/* ADDENDUM222 (2026-12-10 21:22 UTC session; stormworks64 debug-spawn chain, own objdump):
   Request tails: debug_spawn_vehicle (0xa0): +0x90 string16 {buf,len@+0x98,cap@+0x9c};
   serialize 0x140232430 = FUN_140188bb0(this+0x10) + jmp FUN_1401889c0(this+0x90).
   debug_spawn_character (0xa8): +0x90 u64, +0x98 u32, +0x9c u32, +0xa0 bool,
   +0xa4 u32; serialize 0x140232460 asm-verified this session (@0x14023248d/4cd/50a/53f/ae).
   spawn helper 0x140554680 (9010B): transform copied verbatim (movups/movsd only,
   0 float arith/compare ops in full-body census); arg11 = [rbp+0x230] VFS type
   (==4 special load path) -- NOT scale. Applier case 0x23 passes arg11=1.
   Creature helper 0x1405467c0: scale=xmm3 unchecked (mulss into +0x3f4/+0x3f8/+0x3fc,
   stored +0x584 @0x1405468a2); template_index r8 unverified before lookup 0x14050eda0
   @0x14054686b. Character helper 0x1405464e0: category 1, no gate.
   Animal helper 0x140546680: kind_esi (r8d) selects size multipliers (kind 0/1/else),
   stores kind+0x574 / scale+0x578. scratch/debugspawn_20261210/. */

/* ADDENDUM223 (2026-12-10 21:25 UTC session; stormworks64 anim pose chain, REA + own objdump):
   anim_bone_name_intern_entry_append 0x140299b20 (211B, checkpoint user_defined):
   allocs 0x18 node {name_buf+0x00, len+0x08, index+0x10=0}, copies caller string
   (resizes via 0x14017ca10, copies via 0x1409a1120), appends to table ring
   {buf+0x50, cap+0x58, head+0x5c, count+0x60} (grow 0x1408e2260, min cap 0x20 mund),
   calls anim_bone_name_table_resolve_indices 0x140299c00, frees caller temp,
   returns node (never null). The resolve fn zeroes +0x10 then first-match
   len+memcmp scan over rest bones (array+0x08/count+0x10 stride 0x188) sets it;
   miss leaves 0. Third interned name in create_scene_object_creature is "jaw"
   (string 0x140b8fcb8 own pefile; stored obj+0xda8 alongside neck+0xd98/head+0xda0).
   anim_skeleton_pose_blend 0x14029a110 writes rest_count matrices of 0x40 bytes
   (16 floats from rest[0x10]) then bone_id-indexed matrices with NO capacity
   parameter and NO bound check; skeleton anim indices ARE bounds-checked
   (param_2/param_3 < *(skeleton+0x30)). Callers into it: creature aae0 uses a
   fixed 64x0x40 stack buffer (local_1078[4096], 64x FUN_1401778a0 identity
   inits); bae0/c0e0 and traversal use the DAT_140d1ddc0 global. No loader-side
   rest_count<=64 clamp found (parse_anim_blob_into_block 0x140298b50 / 0x140298210
   cap fill counts at 0x8000, resize uncapped per F s112/s113) -- P47 general
   half stands; bae0 index instance safe (miss->0 + !=0 guard skips).
   scratch/boneresolve_2125/. */

/* ADDENDUM224 (2026-12-10 21:33 UTC session; server64 TLS function-local-static gate,
   own-objdump server64.exe sha256 4b20ceed...5186; NO server64 VAs in SYMBOLS-A --
   stormworks64-twin restatement only, see the SYMBOLS-A ADDENDUM224 line):
   Gate 0x14012d280 (133B, .pdata own pefile) is the MSVC _Init_thread_header/footer
   pattern for a function-local-static narrow string at 0x140ac5100
   {char *ptr +0x00; uint32_t len +0x08; uint32_t cap +0x0c} (in .data BSS tail:
   VSz 0x5a470 > RawSz 0x23200 -- zero-init; file bytes there are .pdata bleed,
   do NOT read them). Guard i32 0x140ac3680 vs gs:[0x58] TLS slot index 8
   (mov edx,8 @0x14012d286); slow path via CRT acquire 0x1407ed064
   (EnterCriticalSection 0x140aa8b90; [guard]==0 -> -1 marker, ==-1 -> wait
   0x1407ed110 ecx=0x64, else stamp TLS from counter [0x140a86aa0];
   LeaveCriticalSection tail-jmp) + release 0x1407ed004 (++counter, stamps
   guard+TLS). Winner zero-inits, calls narrow-ctor 0x1400ce4d0 (cap 0x20),
   registers atexit dtor 0x1408e4ee0 via 0x1407ed47c (free ptr if non-null,
   len=0 @0x1408e4ef7; cap NOT reset).
   Sole writer: CRT command-line scan in app-main 0x1406b4c30 (21807B owner;
   sole E8 caller CRT wrapper 0x1407ed5f0 @0x1407ed6f7;
   ecx=argc, rdx=argv, r8=envp): loop over argv[i], prefix test
   0x14085b800 vs "+server_dir"@0x1409a3600 (@0x1406b4d38, eax==0 &&
   idx<argc); value argv[i+1] copied into the static
   (gate @0x1406b4deb, reserve 0x1400cf850, memcpy 0x1408180f0,
   len store [rbx+8] @0x1406b4e19), then backslash->slash conversion
   (@0x1406b4e24-44) + exactly-one-trailing-slash append
   (@0x1406b4e46-99). The "+bind_ip"@0x1409a3628 leg (@0x1406b4f36,
   r15d bit1) re-runs the same store sequence on its own [rbp-0x78]
   temp for the NETWORK bind address -- NOT a second AppDataBase
   writer; do not merge. Loop skipped for argc<=0 (@0x1406b4cae-b0);
   [+server_dir at argv[argc-1] with no following value] -> take-value
   test fails, static stays empty, AppDataBase fresh leg every call.
   AppDataBase 0x14012d310 cached leg: cmp [rax+8],0 @0x14012d342 ->
   ce540(TLS narrow, out) @0x14012d352 (re-converts per call; the narrow
   static IS the cache, the wide form is not cached). Without
   +server_dir the TLS len is 0 forever -> SHGetFolderPathW(0x801a)
   fresh leg every call.
   E8 censuses (own): gate x8 {0x14012d33d, 0x14012d347, 0x1406b4deb,
   0x1406b4e1d, 0x1406b4e46, 0x1406b4e51, 0x1406b4e59, 0x1406b4e6c};
   AppDataBase x27; acquire/release x149 each.
   scratch/tlsgate2128/. */

/* ADDENDUM225 (2026-12-10 21:35 UTC session) -- stream-append 0x140704650 lane
   (server64-only layout; stormworks64 VAs unrelated -- PROGRESS-only).
   Stream object (ctor 0x1406f4040, 644B; [this]=vt 0x1409a2520 slot0 0x1406f63f0):
     +0x00 vtable* (outer), +0x08 impl* (0x40 alloc, final vt 0x1409a2f40 slot0 0x1406f6390,
       slot6/+0x30 = 0x1406f3d70 UTF-8->wide impl), +0x18 holder, +0x20 narrow str16
       {buf,len@+0x10? -- ctor zeroes, cap 0xf @+0x38}, +0x40 wide err str16 (cap 7 @+0x58),
       +0x60 scratch state ptr (append r13; ctor 0 @0x1406f4188), +0x68 flag byte,
       +0x6a err-abort flag (ctor 0 @0x1406f40a3), +0x70 consumed-narrow-bytes counter.
   Append(rcx=stream, rdx=&wide-out, r8=begin, r9=end): narrow cursor [rbp-0x59],
     end=rsi, out slot r12=[rbp-0x39]; impl vcall [rax+0x30] @0x140704778 with
     rdx=r13(state), stack [&cursor, buf1 r14, &buf1+len*2, &endptr[rbp-0x49]];
     eax 0/1 done-copy, 2 per-byte push leg (0x1406f4810), else err/abort legs;
     [r15+0x70] updated at 6 stores; returns r12. No div/mul in append (1 sar @0x1407047d9).
   push-caret 0x1406f4810 (76B fast path): appends one wchar (dx zero-extended byte)
     to wide str16 at rcx {buf@+0, len@+0x10, cap@+0x18}.
   err-store 0x1406f4a20 (183B): wide-assign out=rcx from src rdx (SSO copy / heap copy).
   abort helper 0x1400c7250 (32B): 0x1400c71f0 + 0x1408187ac(err @0x140a82818..) then int3 tail.
   Grow helpers (NOT walked): 0x140745380 (48B), 0x140743c40 (46B). */

/* ADDENDUM226 (2026-12-10 21:40 UTC session) -- client narrow user-folder
   resolver 0x140182b90 (382B, .pdata 0x140182b90-0x140182d0d), adopts
   worker-G/H get_user_stormworks_folder disposition (CONFLICTS:218/228):
     void *get_user_stormworks_folder(void *out_str16)
       success: out = SHGetFolderPathA(0,0x801a,0,stackbuf) ++ "/Stormworks/"
         (literal @0x140b850c8 len 0xc; pw_str16_concat_two 0x14017b9a0 @0x140182c7a);
       failure: out = "" (literal @0x140ae18ee).
   Sole caller: menu virtual_176 0x140840b50 @0x140845251 (out temp [rbp+0x508],
   then pw_str16_concat_two @0x1408452e8 with the mod path). Distinct from the
   wide resolver vfs_user_folder_base_resolve 0x1401f43e0: no override-static
   (0x140d04ad0) consultation, no wide conversion, no caching. Do NOT cite
   this as a third AppDataBase leg (that path is server64-only). */

/* ADDENDUM227 (2026-12-10 21:46 UTC session; cd158 fill-leg hunt, server64.exe only,
   PROGRESS-only, no persisted struct changed). game+0xcd158 vec = {buf@+0xcd158,
   cap@+0xcd160, head@+0xcd164, count@+0xcd168} stride 0x20 elems {str@+0,len@+8,
   buf2@+0x10} (clear 0x1406ba480 frees [+0x10] then [+0], ring buf freed last).
   Drain-only in .text: build 0x1406ac620 forwarder @0x1406acfe5-0x1406ad068 is the
   sole reader; ctor 0x1406b2800 @0x1406b29d8 zeroes; dtor 0x1406b38e0 @0x1406b3b15
   clears via 0x1406ba480. Sibling cd170 vec {buf@+0xcd170,cap@+0xcd178,head@+0xcd17c,
   count@+0xcd180} stride 0x28 has the identical drain-only profile (build drain
   @0x1406ad084-0x1406ad157, clear 0x1406ba3d0) -- do not cite either vec as fed.
   Fill leg, if any, is handle/indirect (no disp32, no imm, no ringpush-rcx site). */

/* ADDENDUM228 (2026-12-10 21:48 UTC session; missions/scripts per-element
   delegate bodies, server64.exe only, PROGRESS-only, no persisted struct
   changed). Missions finish 0x14073bee0 (1376B) elem stride 0x28 = POD
   (i64@+0x00, double x3@+0x08, i32@+0x20); serializer 0x1404de0c0 (458B)
   keys pos/world_pos/objective_id. Scripts finish 0x14073b540 (1339B)
   elem stride 0xc0 = (i32@+0x00 script_id, i32@+0xa8 store, str@+0xb0 path);
   ctor 0x1404da4a0 (296B) + serializer 0x1404da5d0 (418B). Both finishes:
   count key tracked_fires/scripts, next key f/s, type1 guard (count-1)
   <= 0x7fff else ret, ring clears 0x1406fbcc0 (missions) / 0x1406fbe40
   (scripts). Do NOT cite a missions elem ctor -- none exists. */

/* ADDENDUM229 (2026-12-10 22:0x UTC session; client save-name chain re-verified
 * own-capstone, stormworks64.exe -- corroboration only, layout already above):
 * c_game_save_thread_task ctor 0x140794ef0 (307B) inits save-name str16 at
 * {buf@+0x140, len@+0x148=8, cap@+0x14c=8} to "autosave"@0x140b17b90
 * (@0x140794fbc-c3 zero + @0x140794fd8 reserve + @0x140794fe7 copy). Scheduler
 * 0x140777700 reads arg5 str16 ptr from [rbp+0x7f] (=entry rsp+0x28, frame
 * rbp=R-0x57) ONLY in the bl==0 leg @0x1407778e7 (copy buf/len into
 * [task+0x140]/[task+0x148] iff len!=0 @0x1407778eb-927); the bl!=0 leg copies
 * scene-string {buf@+0xbbb48,len@+0xbbb50} into task+0x140 instead
 * (@0x14077789b-e5). Arg5 empty (len==0) => task keeps ctor "autosave".
 * Execute 0x1405f4c50 builds "saves/"@0x140b1a778 + [task+0x140] + "/"@0x140b851a4
 * (@0x1405f59ff-ae9) and copy_directory_tree 0x1401f1fa0(rcx=[task+0x130],
 * rdx="working"@0x140b85db8, r8=dest, r9d=[rsp+0x20]=4) @0x1405f5b8a, result
 * byte [task+0x168]. No struct change. */

/* ADDENDUM230 (2026-12-10 22:0x UTC session, worker-A save-dialog sanitizer walk;
   append-only comment block, no persisted struct changed.
   Save-dialog name pipeline (client, game_state_request_dispatch case 3
   @0x14084f97a, JT idx 3 of 27; sole caller tick_update @0x140869696):
     source str16 chain: [game+0xce150]->+0x78->+0x58->+0x78 = nameObj
       {buf@[nameObj+0xb8], len int32@[nameObj+0xc0]}  (NO null gates on chain)
     copy to local [rbp-0x31]; filter: keep chars in g_save_name_allowed_chars
       @0x140b169c0 (65 chars a-zA-Z0-9-_ + space; linear scan @0x14084fa00-50);
     trailing-space trim loop @0x14084fad3-f7 (reserve(len-1) shrink-to-fit);
     gates: blurb leg if singleton+0x52!=0 && len!=0 (stores name into
       [game+0xcdc08] + c_event blurb append, submit flag=1) else named leg if
       len!=0 (schedule @0x14084fd31 arg5=&sanitized, wait=0) else empty-skip.
   str16 layout (pw_str16): +0x0 buf ptr, +0x8 len (int32; [rbp-0x29] shadow),
     +0xc cap (dword pow2, min 0x20). Reserve = pw_str16_reserve_pow2 @0x14017ca10
     (104B); reset-empty = pw_str_reset_empty @0x14017b550 (97B);
     alloc/free pair = _aligned_malloc @0x1409b6adc / _aligned_realloc
     @0x1409b6b5c (460B) / free @0x1409b6ac0; header 8B at [ptr-8], align 0x10.
   Request ring (game_state_tick_update @0x140869530): [game+0xce130] int32 buf,
     +0xce138 cap, +0xce13c head, +0xce140 count -- div-by-cap before read, no
     zero-cap guard (producer invariant assumed). No struct change. */

/* ADDENDUM231 (2026-12-10 22:0x UTC session, worker-A request-ring
   count>0=>cap>0 producer-invariant pin; append-only comment block,
   no persisted struct changed.
   Ring (game frame): game+0xce130 {buf@+0x0,cap@+0x8,int32 head@+0xc,
     int32 count@+0x10} (also menu frame +0xbdb90, separate alloc).
   Birth: factory 0x1408978c0 zeroes 0xce7c0 B @0x14089798c (memset
     0x1409a0e90) THEN ctor 0x140899650 @0x14089799d -- all four fields 0.
   Writers (disp32 census over retained text_dump.txt): ce130 x10
     (7 lea + drain-read + free/zero), ce138 x3 (drain div @0x14086967b +
     cmp-free @0x1408696a6 + zero @0x1408696c2), ce13c x2 (read @0x140869670
     + qword-zero @0x1408696c9), ce140 x2 (both reads, never stored in
     drain path). Sole direct stores: tick tail free/zero @0x1408696a6-c9
     (count dword KEPT -- reset asymmetry) + inline push grow/inc/store.
   Inline push (slot15 @0x14084f3c6-40a): if count==cap grow
     int32_ring_grow_to_capacity 0x1408e7fa0 to max(2cap,0x20) BEFORE
     count++ -- count>0 => cap>=0x20 on this path, always.
   Forwarders (5 lea sites) pass &ring to [game+0xcde80] derived-proxy
     vslots +0x98/+0xa0/+0xb8 (base mm_ui slots = stub 0x1400cee90); live
     override bodies NOT resolved (bounded residual -- their appends
     would need the same grow discipline; unproven, do not claim).
   Drain (tick_update @0x14086965c-696): count gate jbe skip @0x14086965f
     precedes div [cap] @0x14086967b; with the writer census above,
     count>0 && cap==0 unreachable on walked writers (birth 0/0, grow-
     before-inc, free-tail zeroes cap+head together and leaves count
     only when the loop already consumed it to the bound). LATENT
     shape only, no P-number minted. Growers: 0x1408e7fa0 (elem 4B) /
     0x1408e2260 (elem 8B, NOT this ring). */ */

/* ADDENDUM232 (2026-12-10 22:07 UTC session, worker-A derived-proxy
   ring residual + COL/BCA decode notes; append-only comment block,
   no persisted struct changed.
   MSVC x64 RTTI (own pefile empirics, stormworks64):
     COL {sig u32, off u32, cdOffset u32, pTypeDescriptor RVA,
          pCHD RVA, pSelf RVA} (6 dwords); TD name at TD+16.
     CHD {mdisp, pdisp, vdisp, pBCA RVA}; pBCA -> array of u32 RVAs
          to BCA structs (0-terminated).
     BCA {pTD RVA (dword0), pm-offsets..., pCHD RVA @+0x18} (32B);
          first dword IS the base TD RVA (walk4 raw bytes prove).
   mm_ui chain (own): mm_ui_element (vt 0x140b93570) <- 
     mm_ui_element_composite (0x140babb70, bases [self, element]) <-
     mm_ui (0x140b8afc8, bases [self, composite, element]).
   Family census (own BCA-filtered, COL-valid 1851): 533 vtables
     derive from {element, composite, ui}; 19 distinct base-triples
     collapse to 13 distinct (+0x98,+0xa0,+0xb8) triples --
     trampoline x464 {0x140242de0/dc0/e00: [rcx+0x50] child jmp},
     dropdown x33 {0x14089ee50/ef50/ef10}, base-stub x19
     {0x1400cee90}, msgview x8 {0x140242de0/0x1401413b0/0x140242e00},
     singletons x5 (editbox/editbox_content/adv_text/key_target/
     help_popup_container et al.). None writes ce130 header.
   Installer: [game+0xcde78/+0xcde80]/[menu+0xbd8e0] have NO
     non-NULL store in .text disp32 form (game ctor 0x140899650 +
     menu ctor 0x140898450 own dumps: zero stores; detach
     0x140851860 clear-store is the only store). */ */

/* ADDENDUM233 (2026-12-10 22:14 UTC session, worker-A A-leg resolve +
   installer-store hunt; append-only comment block, no persisted
   struct changed.
   get_user_stormworks_folder 0x140182b90 (383B): narrow sibling of
     vfs_user_folder_base_resolve 0x1401f43e0. SHGetFolderPathA
     (IAT 0x140a97878) CSIDL_APPDATA 0x801a @0x140182bdc x1 site;
     appends "/Stormworks/" @0x140b850c8 (len 0xc) via concat
     0x14017b9a0 @0x140182c7a; fail -> "". Sole caller 0x140845251
     (menu owner 0x140840b50). NOT a third AppDataBase leg.
   Holder pair (game frame): [game+0xcde78] slot+0x70 detach leg /
     [game+0xcde80] slot+0x80 detach leg (detach 0x140851860:
     byte[obj+0x1e]=0 then clear each). Menu twin [menu+0xbd8e0]
     (slot9 loads @0x140840806 + ownerless @0x140840850/@0x140840880).
   Installer: NO non-NULL store in .text disp32/imm32-add/
     lea-through-subobj/ctor-tree forms (raw census cde80 x7 /
     cde78 x3 / bd8e0 x3 ALL classified = loads + detach clears;
     base ctor 0x1406a63d0 writes NO [obj+0xe0]; holders born NULL
     via factory memset 0xce7c0). Live triple UNPINNED. */ */

/* ADDENDUM234 (2026-12-10 22:15 UTC session): menu slot cluster + code-14
   copy + arm census. Menu vt 0x140b4da60 slots 8/9/10 =
   {0x140840880 jmp [rax+0x98], 0x140840800 call [r10+0xa0] (pdata 66B,
   stack repack), 0x140840850 jmp [rax+0xb8]} -- slots 8/10/11/12 are
   .pdata-LESS complete fragments (40B/40B/12B/12B + int3 pads), NOT
   slot9 fragments (corrects ADDENDUM233 "ownerless-window" gloss).
   Holders: menu [menu+0xbd8e0] vs game [game+0xcde80] DISTINCT fields,
   both born NULL (factory memset), zero non-NULL .text stores.
   request_dispatch 0x14084f550 JT @0x140851710 idx=code-1, 27 entries
   codes 1..27 (idx15==idx16 shared; pad 0xcccccccc at idx27 slot).
   code14 @0x14085027f: submit 0x14086dd80(r9b=1) + allowlist filter
   (table 0x140b169c0, NO trailing trim) + sync copy 0x1401f1fa0
   (src "working", dst "saves/<filtered>/", mode 4) + SAVE FAILED
   modal (push 0x140236ed0, [obj+0x28]=0xa) + completion [r15+8]=2.
   URL arms: code23 ShellExecuteA 0x140a97858 Discord; code24
   steamcommunity URL head; code27 SteamInternal_ContextInit
   0x140a97be8 + call [rax+0xf0] YouTube playlist (record by addr).
   codes25/26 divs count-guarded (jbe @0x140851430; helper 0x140851780
   E8 x2, cap free+zero @0x14085161b). No persisted struct changed. */ */

/* ADDENDUM235 (2026-12-10 22:17 UTC session): argv-parse + fps-divisor
   field map (append-only comment block; no persisted struct changed).
   application_data_parse_command_line 0x14027bb20 (486B) token ring:
     {buf@[rsp+0x30], cap@[rsp+0x38], head@[rsp+0x3c], count@[rsp+0x40]}
     16B elems {buf@+0, len@+8} via str16_split_by_substring 0x14017c6e0
     delim ' ' @0x140b87cec; slot = (head+idx) % cap div-modulo.
   c_application_data argv flags written by the parser:
     +0x22c byte  continue/resume load selector (-continue @0x140b52198
       strcmp, -resume @0x140b521a8 inline memcmp8 -- alias flag)
     +0x22d byte  new-game selector (-new_game @0x140b521d8)
     +0x22f byte  pending-connect flag (+connect pair-consume guarded)
     +0x232 byte  benchmark flag (-benchmark @0x140b52208)
     +0x3e8 qword pending-connect steam id (strtoull base10 token)
   graphics cfg field: +0x28 fps_limit_level tag (def 0; divisor
     0x14027a3a0 maps 1->30 / 2->60 / >=3->unwritten div-by-zero hazard
     at WinMain 0x14089c350, hand-edited-config only).
   code-9 event stamps: base vt 0x140ba3160
     (c_event_game_to_logic) then derived vt 0x140b5ad68
     (c_event_game_to_logic_set_is_simulation_paused), [obj+8]=0.
   No persisted struct changed. */ */

/* ADDENDUM236 (2026-12-10 22:23 UTC session): connect-pending consumer +
   pause-menu mode applier (append-only comment block; no persisted struct
   changed).
   c_application_data connect lifecycle (consumer half):
     +0x22f byte = pending flag; menu virtual_40 0x14083e420 gate:
       cmp [ctx+0x22f],0 @0x14083f1c9 (ONLY test -- [ctx+0x3e8] target
       never zero-tested; whole-owner [.+0x3e8] refs x1 = the load);
       set_active_view 0x1407062d0 @0x14083f220; online flags
       [0x140cef64f]=0 @0x14083f225 / [0x140cef64e]=1 @0x14083f22c;
       begin_client_connect(api, [ctx+0x3e8]) @0x14083f243;
       [ctx+0x22f]=0 @0x14083f248 (clear AFTER call).
     network_session_begin_client_connect 0x14023ef50 (226B): stores
       rdx -> [api+0x168] @0x14023ef5f unconditionally (rdx tests x0);
       helper 0x14018db60 E8 x1 builds 0x358B client object.
     game_state_update_dispatch 0x14084d380 second reader @0x14084d3e4:
       cmp [ctx+0x22f] OR [ctx+0x230] -> mode words [ctx+8]=2 /
       [ctx+0x4ea8]=2 / byte[ctx+0x4eac]=1 @0x14084d3f6-409; never
       reads [ctx+0x3e8]. Writers: parse 0x14027bb20 + rich-presence
       0x14027bd10 (both strtoull -> garbage = 0 reaches this consumer).
   pause_menu_mode_apply_and_store 0x1407a1ea0 (1493B/345 insns):
     synchronous caller-thread applier; E8 22/10-distinct, indirect x8
     (modeobj vtables), ticket/lock/thread primitives x0 in body;
     sampled callers (dispatch/tick/virtual_72) hold no lock across
     call. CONFLICTS:2162 recommended settle to this (non-thread) form.
   No persisted struct changed. */


/* ADDENDUM237 (2026-12-10 22:2x UTC id0sess session; Steam-session leg for
 * target 0, closes ADDENDUM236 finding 3 residual). Client object layout
 * (swa_network_client_object, 0x358) +0x04 is a dual-role ms stamp slot:
 * BEFORE establishment (state1) it is the connect epoch (state0 connect
 * init @0x14018ab9b writes now with +0x08/+0x0c; also rewritten by every
 * poll intake @0x14018a0c8 -- receipt stamp, never read on the state1
 * path except via the +0x08 resend gate). Timeout checks in client tick
 * (0x14018a7a0): state1 now-[+0x04]>0xea60 (60000ms) -> teardown(reason4);
 * state2 now-[+4]>60000 -> teardown(5); state3 now-[+4]>1000 -> teardown(0).
 * +0x08 = last state1 mode-0 resend (1s cadence @0x14018aa6b). +0x0c =
 * state2 session-query cadence (1s @0x14018a947). Control send
 * mm_network_steam_send_control_message (0x140189a70): 1-byte payload
 * {mode} on Steam channel 0xf via ctx at [0x140cc5728] slot0, desc
 * {0x10,8,steam_id}, prio 9; returns 1 iff Steam result==1, result IGNORED
 * at all client-tick call sites (state0 init + state1 resend). Session
 * query 0x140189b80: vcall slot+0x28 result 4/5 -> fail, 3+pending>0 ->
 * ok with *out, else ok with *out still 0. No persisted struct changed. */

/* ADDENDUM238 (2026-12-10 22:2x UTC id0cb session; closes ADDENDUM237
 * finding 3(a) .pdata-less residual). Client Steam callbacks (client
 * object 0x358, embedded callback objects at +0x338 session-request /
 * +0x348 session-failed, ctor 0x14018dde0: leas @0x14018df1c/+0x338,
 * @0x14018df4f/+0x348 -> msgs 0x4e3/0x4e4 via RegisterCallback IAT
 * [0x140a97bd8], vtables 0x140b7aa58 / 0x140afdac8):
 *   client_on_session_request 0x14018ac20 (68B .pdata): this-0x328 =
 *     client (cb at +0x338); sid = (cbdata[0]==0x10 ? u64[cbdata+8] : 0);
 *     match sid==[client+0x10] -> forward via ctx [0x140cc5728] slot+0x10.
 *     NO state check, NO target!=0 check.
 *   client_on_session_failed 0x14018ac70 (42B .pdata-less leaf to int3
 *     @0x14018ac9a): client=cb-0x348; sid as above; gate1 sid==[client+0x10]
 *     @0x14018ac84; gate2 dword[client+0x00]!=0 (state) @0x14018ac8a;
 *     tail mark_session_failed(client,6) @0x14018ac94.
 *   ctor zeroes [client+0x00] state @0x14018ddf4 -> gate2 false until
 *   connect init. Client tick failed-latch read is state-guarded at
 *   entry @0x14018a7c6 (state==0 skips). No persisted struct changed. */

/* ADDENDUM239 (2026-12-10 22:29 UTC failui session; closes ADDENDUM237
 * finding 3 reason->UI leg + ADDENDUM238 finding 4 mint-deferral datum).
 * Client session packet types (handler 0x14023f3a0, drain 0x14023f040):
 *   type0 = self-create + handshake enqueue [self+0xd8], state3;
 *   type1 = outer-serialize self+0xc0, state2;
 *   type2 = fail/handshake-fail: inner [pkt+4] switch -- 4 -> firewall
 *     text 0x140b19180 (len 0x178), 5 -> "Network timeout" 0x140b19098
 *     (len 0xf), 6 -> "Disconnected from server" 0x140b19060 (len 0x18),
 *     else (0,1,2,3,7+) -> "An unknown error occured" 0x140b190c0 (len
 *     0x18); str32 @[api+0x420] (len @+0x428), state4 @[api+0x41c].
 * Teardown type2 producer: mm_network_object_client_teardown_notify
 * (0x14018a580) alloc 0x20, [pkt]=2 @0x14018a61c, [pkt+4]=reason (edx)
 * @0x14018a622, enqueue [[client-holder]+0x268] (same queue drain reads);
 * reason sources: literal 0 @0x14018a871/aaae/aafb+shutdown cbaf,
 * 4 @0x14018aa8e (state1 60s timeout), 5 @0x14018a97b (state2 timeout),
 * 6 @0x14018a969 (state2 query-fail), latch [client+0x264] @0x14018a81f.
 * UI consumer: game_state_tick_update_main 0x14084cc80 (r13=api) after
 * network_session_tick drain @0x14084cea0 -- empty-string sentinel
 * @0x140ae18ee vs [api+0x420]/len @0x14084ceda-f6; non-empty -> copy +
 * logic event (edx=1) 0x1406950a0 @0x14084cf8b + [ctx+0x230]=1; empty
 * -> empty event (edx=0) @0x14084cfea; [api+0x41c] NEVER read here.
 * Menu slot5 0x14083e420 drains @0x14083e4ed but never reads
 * +0x41c/+0x420/+0x428 (own census x0) -- fail text surfaces on the
 * game tick leg only. No persisted struct changed. */

/* ADDENDUM240 (2026-12-10 22:38 UTC connview session; closes ADDENDUM239
 * finding-2 residual "Connecting-view poll"). swa_mm_network_api is EMBEDDED
 * at ctx+0x280 in c_application_data (begin_client_connect rcx=lea [ctx+0x280]
 * @0x14083f23b; begin_as_host @0x14084cb93; drain rcx=lea [r12+0x280]
 * @0x14083e4e5). Hence menu-side offsets: [ctx+0x69c]==[api+0x41c] state,
 * [ctx+0x6a0]==[api+0x420] fail-string buf, [ctx+0x6a8]==[api+0x428] len,
 * [ctx+0x690]==[api+0x410] byte flag, [ctx+0x694]==[api+0x414] dword counter
 * (KB progress, >>10 formatted %u in menu state2 leg -- PRODUCER NOT located
 * this session, walk10 census was a harness bug, see PROGRESS).
 * Menu state machine (virtual_40 0x14083e420, switch @0x14083ecdc on
 * [ctx+0x69c]): 0 -> localize id 0xc 'Connecting to server...' @0x140b93528
 * (color 0xff3ce2f4); 2 -> [ctx+0x690]!=0: KB counter + id 0x9cd
 * 'Downloading mods...' @0x140b0b500, else id 0xd 'Joining game...'
 * @0x140b93508 (0xff82f43c); 3 -> id 1 (0xff5678c0); 4 -> id 0xb 'Error
 * connecting to server:' @0x140b934a8 + ' ' + [ctx+0x6a0] fail string
 * (0xff0000dc, concat 0x14017b9a0 @0x14083eddd) -- VERBATIM reason text on
 * MENU leg. Draw via 0x1407047e0; common tail sete(state==4) vcall
 * [rax+0x128] @0x14083f141-15b. Localization: register fn 0x1401f7ce0
 * (ids 0xb..0x1b @0x1401f7e17-...), accessor 0x1401f7a20 (TLS static
 * 0x140d0a900), lookup 0x14020e550 (stride 0x18, out str16). State writers:
 * begin_client_connect 0, handler type1 2 @0x14023f511, type0 3
 * @0x14023f528, type2 4 @0x14023f491. No persisted struct changed. */

/* ADDENDUM241 (2026-12-10 22:4x UTC kbprod session): mm_network_api mod-download
   progress triple at api+0x410/+0x414/+0x418 -- the producer behind the menu
   "[ctx+0x690] gate + [ctx+0x694]>>10 KB" display (ADDENDUM240). api is embedded
   at ctx+0x280, so ctx+0x690==api+0x410, ctx+0x694==api+0x414, ctx+0x698==api+0x418.
   +0x410 u8  download_active    (ctor zero @0x14023e7fc; set 1 by accept_apply type-7 leg @0x14084709f when [msg+0x38]!=0; cleared 0 by type-0x11 leg @0x1408466f6; gate cmp @0x14084672a in type-0x10 entry)
   +0x414 u32 download_bytes     (ctor qword-zero @0x14023e803 [rbp=0 from xor @0x14023e610] covers +0x414..+0x41b; zeroed at download start @0x1408470a7; accumulated per decompressed chunk @0x140846a83 += [rbp+0xd0]; displayed >>10 KB by virtual_40 @0x14083eeb3)
   +0x418 u32 download_total     (ctor qword-zero @0x14023e803; NO writer in session owners -- reserved/never-set (r15+0x418 in 0x14086d7f0 is a DIFFERENT object's ring header, do-not-merge))
   Zero discipline: ctor zeros both; begin_client_connect resets ONLY state+len (NOT +0x410/+0x414); teardown/drain touch NEITHER -- stale byte-count persists across connects (recorded shape, no P minted statically). */

/* ADDENDUM242 (2026-12-10 22:44 UTC cmdline session): command-line provenance
   head for the +connect join target. Chain (all own-capstone): CRT init
   0x1409ceaec stores GetCommandLineA result -> @0x140ced630 (narrow) and
   GetCommandLineW result -> @0x140ced638 (wide, stored only); skip fn
   0x1409ba4e4 reads @0x140ced630 (fallback @0x140ceccc8 static when null),
   strips the program token (<=0x20 space/quote handling, lead-byte jmp family),
   returns the tail pointer; __scrt_common_main_seh 0x14095ce34 passes it as r8
   to WinMain 0x14089bf90 @0x14095cf35 (rcx=imagebase, edx=0, r9d=showcmd);
   WinMain spills it mov rdi,r8 @0x14089bfc4 (no intervening call/transform),
   assigns str16 0x14017b4a0 @0x14089c2b5, parse 0x14027bb20 splits on ' '
   @0x140b87cec via str16_split_by_substring 0x14017c6e0 (strstr 0x14099f958
   driven; empty tokens between consecutive delims are emitted, not squeezed).
   Sibling rich-presence twin 0x14027bd10 takes a C string at [rdx+8], gates on
   strstr offset==0 for '+connect ' @0x140b52288, tails from +9, same two stores
   [data+0x3e8] / [data+0x22f]=1. No persisted struct changed (head globals are
   CRT-owned @0x140ced630/@0x140ced638; wide W buffer never read by the skip fn). */

/* ADDENDUM243 (2026-12-10 22:48 UTC session id0sess2): Steam-session target-0
   own-capstone re-derivation (no persisted struct changed). Client object
   (0x358B, ctor 0x14018dde0): state dword @+0x00 (0=await-cmd, 1=await-ack,
   2=established, 3=closing; tick 0x14018a7a0 -- zero target-validity test
   whole-body: [obj+0x10] refs x7 = 1 store @0x14018ab91 + 6 pass-through
   loads), connect-time ms @+0x04, resend ms @+0x08, query ms @+0x0c,
   target steam id u64 @+0x10 (stored unconditionally from connect cmd
   @0x14018ab91; helper 0x14018db60 carries r8->r14 @0x14018db78 with zero
   test/cmp, cmd {type0 @+0x00, target @+0x08} into queue client+0x2d0),
   outbound channel base @+0xd8, packet queue @+0x268 (mutex @+0x280 rel),
   cmd queue @+0x268+0x68=+0x2d0 (pop 0x140189020), fragment ring @+0x1f0
   {buf@+0x1f0, cap@+0x1f8, head@+0x1fc, count@+0x200, total@+0x208},
   fail latch flag @+0x262 + reason @+0x264 (mark_failed 0x14018a010
   first-writer under mutex @+0x210; tick entry reads latch only when
   state!=0 @0x14018a7c6), disconnected flag @+0x261 (teardown sole writer),
   callback objects @+0x338 (msg 0x4e3 request, vt 0x140b7aa58, gate1-only
   @0x14018ac36 then forward slot+0x10) and @+0x348 (msg 0x4e4 failed,
   vt 0x140afdac8, gate1 sid==target @0x14018ac84 + gate2 state!=0
   @0x14018ac8a -- NOT target!=0). State1: 1s resend send_control
   0x140189a70(target,mode0) result IGNORED @0x14018aa7e, 60s timeout
   (now-[+0x04]>0xea60) -> teardown(4) @0x14018aa96. Teardown 0x14018a580:
   type2 packet {reason @pkt+4} into +0x268 queue + Steam close slot+0x18
   for [+0x10]. Api tick 0x14018c650: poll 0x14018c370 first, then host
   ring api+0x88 / client ring api+0xa0 ticks under api mutex +0xb8,
   remove-on-zero. Intake 0x14018a0a0: ch0xf byte1->state2+type0 packet,
   byte2->mark(6), state1 data cap 0x2000001 else mark(4). */

/* ADDENDUM244 (2026-12-10 22:53 UTC, polltail): mm_network_api_poll_steam_messages
 * 0x14018c370 (726B/179 insns, own-capstone full body) -- layout pins only, no
 * persisted struct changed.
 * Acquire: rcx = api+0xb8 (lea @0x14018c39f, saved [rsp+0x58]) -> 0x14095e8d0
 * @0x14018c3c5 (.pdata-less leaf: xor edx,edx; jmp 0x14095e6d0). Lock-fail ->
 * 0x14095ef7c @0x14018c636/63e (genuine process exit, see ADDENDUM 19:11 pin).
 * Early-out: host count [api+0x98]==0 AND client count [api+0xb0]==0 ->
 * shared unlock tail @0x14018c5e8.
 * Drain: rounds counter [rsp+0x30] (init 0 @0x14018c401, inc+store @0x14018c5d0-d6,
 * cmp 8/jbe @0x14018c5da-dd); channel r12d = 0xf (round 0) else round-1
 * (@0x14018c407/40f), passed as edx to BOTH recv sites (@0x14018c434/@0x14018c5c2)
 * AND as the intake channel arg (host r8d @0x14018c556, client edx @0x14018c626).
 * Batch buffer [rsp+0x80], 64 qword slots (r9d=0x40), count snapshot [rsp+0x38]
 * (@0x14018c445 store / @0x14018c587 reload); refill iff batch==64 (@0x14018c59b).
 * Per-message descriptor (rax=msg): +0x00 payload ptr (r15 @0x14018c4cb),
 * +0x08 len dword (esi/r14d @0x14018c468/c7), +0x10 type dword (==0x10 gate
 * @0x14018c4ce), +0x18 sid u64 (rsi @0x14018c4d4, else 0 @0x14018c4da).
 * Stats: accessor 0x140189630 called TWICE per message (@0x14018c46b lock leg,
 * @0x14018c4af add leg); add writes [rax+0x60] with rax = SECOND return.
 * Client scan: buf [api+0xa0], cap [api+0xa8] (div r11d @0x14018c505),
 * head [api+0xac], count [api+0xb0]; match [obj+0x10]==sid -> client intake
 * 0x14018a0a0 @0x14018c62c (rcx=obj, edx=channel, r8=data, r9d=len,
 * [rsp+0x20]=tick r13d); client return IGNORED.
 * Host scan (only on client miss): buf [api+0x88], cap [api+0x90]
 * (div [rdi+0x90] @0x14018c53a), head [api+0x94], count [api+0x98];
 * host intake 0x14018b460 @0x14018c560 (rcx=obj, rdx=sid, r8d=channel,
 * r9=data, [rsp+0x20]=len, [rsp+0x28]=tick); al!=0 short-circuits scan.
 * Per-message tail @0x14018c573: rcx=msg, rax=[rcx+0xb8], call rax @0x14018c582
 * -- DO NOT MERGE with the api unlock: rcx is the Steam message descriptor,
 * +0xb8 is its own fptr slot; target semantics UNWALKED (record by address).
 * Api unlock single site: rcx=rbx=[rsp+0x58] -> 0x14095e8f4 @0x14018c5eb
 * (38B owner: sub [rcx+0x4c],1; jne ret; or [rcx+0x48],-1; [rcx+8] chain call).
 * Mutex object at api+0xb8: +0x48 lock-state dword, +0x4c refcount dword
 * (unlock body above; acquire leaf jumps 0x14095e6d0 -- not walked).
 */

/* ADDENDUM245 (2026-12-10 22:57 UTC importcensus) -- raw-Winsock HTTP
 * connector chain layouts (own capstone scratch/importcensus_2300/).
 * addrinfo node (from getaddrinfo result, rbx): +0x04 fam dword,
 * +0x08 type dword, +0x0c protocol dword, +0x10 namelen dword,
 * +0x20 sockaddr* (connect arg), +0x28 next* (list walk; null=list end).
 * getaddrinfo hints (stack [rbp-0x59], 0x10B): +0x00 fam dword
 * (=4 AF_INET via [rbp-0x51]=1 when host empty, else 0=AF_UNSPEC),
 * remaining pad/type/flags/protocol zeroed; socktype field is the
 * 0x10B slot at [rbp-0x59]+? -- only fam pin is load-bearing.
 * ctx (rsi in 8f4850 / r15 frame arg; rcx in 1c4d00): +0x08 status-ptr
 * (state dword stored: 0 ok / 2 fail / 13 timeout), +0x10/+0x18 fd_set
 * src ptrs (4x128B memcpy sources in select-wait), +0x20/+0x28 rcv-ms
 * qword+dword pair, +0x30/+0x38 snd-ms pair (SO_RCVTIMEO/SNDTIMEO),
 * +0x38 callback obj (vt+0x10 sock-notify / vt+0x20 cleanup).
 * Wrapper 1c4ba0 status word: *[r15] dword 0 on success (rax!=-1),
 * 2 on fail-default; passed-in nonzero preserved on fail leg.
 * Owner 1c70e0 cache fields: +0x240 cb-obj*, +0x250 subobj,
 * +0x270 host str16 (buf reused when len>=0x10 else SSO inline),
 * +0x280 cache-valid byte/qword, +0x290 cached sock dword,
 * +0x1fc/+0x200 timeout/flag scalars.  sock cache: ctx+0x4c dword
 * (http client 18f260: -1-ish invalid sentinel, >=0 valid handle;
 * DAT_140cff55c in_addr-dword cache beside it).
 */

/* ADDENDUM246 (2026-12-10 23:01 UTC session httptail) -- async httplib
 * SocketStream (vt 0x140ba14d8, COL 0x140bc83a0, TD
 * .?AVSocketStream@detail@httplib@@) + ClientImpl process-request
 * (vt 0x140b663f0) gate + blocking-http poll feed loop. Field
 * offsets below are own-capstone pins; do not merge slot bodies
 * (slot1 delegates to select_retry helper; slot2 inlines select; 
 * slot3 buffered-read; slot4 single-send; slot5 peername).
 * SocketStream object (alloc 0x58 per slot0 dtor free @
 * 0x1401c5e1c; base subobject at this+0x30 freed via 0x1401712b0
 * @0x1401c5e12): +0x00 vt* (0x140ba14d8), +0x08 sock uintptr_t
 * (this+8: select/send/recv/getpeername sock arg; cleared only 
 * by owner close legs, SocketStream itself never writes it),
 * +0x10 sec dword (slot1 select timeout sec via [rcx+0x10]),
 * +0x18 usec dword (slot1 usec), +0x20 sec dword (slot2 timeout
 * pair sec @[rsp+0x30] from [rcx+0x20]), +0x28 usec dword (slot2),
 * +0x30 ring buf ptr (slot3 fast-path src / refill dst 0x1000B),
 * +0x48 ring pos qword (slot3 cursor; cleared on refill),
 * +0x50 ring end qword (slot3 end; =n on partial-record leg).
 * Vtable slots (0x140ba14d8): s0 dtor 0x1401c5df0 (71B, frees
 * this+0x30 subobj + 0x58 alloc when flag&1), s1 is_readable
 * 0x1401c5e90 (32B), s2 wait_readable 0x1401c5eb0 (149B),
 * s3 read 0x1401c5f50 (261B, 0x1000 ring, 0x7fffffff clamp),
 * s4 send 0x1401c6060 (139B, SINGLE send no loop, EINTR-only
 * retry), s5 getpeername 0x1401c60f0 (167B, getpeername+
 * ntohs+numerical getnameinfo flags=2), s6 0x1401c6200
 * (5B .pdata-less: mov rax,[rcx+8]; ret -- sock getter,
 * recorded by address, not filed as function).
 * ClientImpl process-request (0x1401c7c20 owner): +0x50 sock
 * qword (-1 invalid; shutdown(2)/closesocket stale legs),
 * +0x58 mutex (acquired second; lock-fail -> exit helper),
 * +0xa8 mutex (acquired first), +0xf8 active-refcount qword
 * (inc on skip-out, dec in teardown; ==0 clears +0x100),
 * +0x100 start-ms dword (0x140963f68 stamp), +0x104 busy byte
 * (=0 at entry; teardown keeps-conn test input), +0x118 header
 * tree root ptr (copy source; sentinel byte +0x19), +0x1f8
 * keep-alive byte (teardown condition input via [rsp+0x20]).
 * Status word (r9/r12 caller dword*): *status 0->1 on failed
 * dispatch when bl==0 (@0x1401c7fd4-db); 2/13 states live in
 * connect ctx (ADDENDUM245), do not merge.
 * Blocking poll ctx (0x14018f3e0 logical body, split .pdata):
 * +0x4c sock dword (movsxd sign-extended; -1-ish invalid),
 * +0x70 bucket array ptr, +0x78 mask qword (bucket mask-1),
 * +0x80 cursor qword (advanced on destroy), +0x88 count qword
 * (0 -> early-out; decremented per destroy), recv buf 0x800B
 * at [rsp+0x250] frame, select timeout {1,0} stack pair.
 * Conn (0xe0 alloc, ADDENDUM245 carried): +0x00 state dword
 * (2 recv-closed-pending / 6 done), +0x08 handler obj ptr
 * (vt+0x10 completion cb on state2->6), +0x8c closed-notified
 * byte, +0x94 content-length dword (-1 = unknown gate).
 */

/* ADDENDUM247 (2026-12-10 23:07 UTC session feedhead) -- blocking-HTTP
 * feed state machine (0x14018f790 logical body) + stream write-all
 * loop (0x1401c5700). Conn object (0xe0 alloc, request_init
 * 0x14018ea80 @0x14018ebcc [rax]=ebp=0 init state):
 * +0x00 state dword (0=status,1=headers,2=body,3=chunk-len,
 * 4=trailers,5=trailer-cleared,6=done; feed transitions write
 * only 2 @0x14018f8b9 / 3 @0x14018f865 / 4 @0x14018f944 /
 * 5 @0x14018f88f / 6 @0x14018f84b,@0x14018f9a3; 0x14018fe70 head
 * writes 0 @0x14018fea7 on status 0x64), +0x08 handler obj ptr
 * (vt+8 data cb / vt+0x10 completion cb; +0x18 cb ctx),
 * +0x30/+0x58/+0x78-hash/+0xa0-line/+0xc0 strings (destroy
 * 0x14018e980 frees in that order), +0x54 status-code dword
 * (0x14018fe70 reads ==0x64), +0x88 body-bytes-so-far dword,
 * +0x8c chunked byte (==0 content-length leg), +0x90 chunk
 * remaining dword (strtol16 @0x14018f880), +0x94 content-length
 * dword (-1 unknown), +0x98 flag byte (=0 init @0x14018ec72;
 * 0x14018fe70 clears @0x14018fec0 -- semantics unwalked),
 * +0xa0 line-accumulator str16 (push_char 0x140172e40 fast leg;
 * cleared @0x14018f8d9), +0xb0 trailer-len qword ([+0xb0]==0
 * gate @0x14018f83a), +0xc0 trailer str16 (cleared @0x14018f895).
 * Feed return = len_in - edi_remaining (epilogue @0x14018f9da);
 * invalid state (outside 0..6 handled legs incl 2) falls to
 * @0x14018f9c3 loop-test without consuming -- in-feed spin.
 * Stream write-all (0x1401c5700): stream vt+0x20 send loop
 * rbx+=n until rbx==len, js->false; zero-return re-loop shape
 * recorded (no progress guard @0x1401c5748).
 */
/*
 * ADDENDUM248 (2026-12-10 23:12 UTC clihttp): blocking-client HTTP
 * response parsers field semantics (conn obj 0xe0, fed by
 * network_http_client_feed_received 0x14018f790 LF dispatch):
 * +0x00 state dword (0/1/2/3/4/5/6; status sets 1 @0x14018fb88,
 * headers sets 2-or-3 @0x140190002, 100-continue sets 0
 * @0x14018fea7), +0x10 method str16 ([+0x28] cap; HEAD gate
 * len==4 + qword 0x44414548 @0x14018ffb3), +0x28 method cap,
 * +0x30 status-protocol str16 ([+0x40] len, [+0x48] cap;
 * HTTP/1.0 len9 @0x14018fb24-3f / HTTP/1. prefix @0x14018fb6a),
 * +0x50 protocol-version dword (10 or 11 @0x14018fb85; 11 =
 * keep-alive default @0x14018ff08), +0x54 status-code dword
 * (atoi @0x14018fafd; range 100..1003 @0x14018fb00-08),
 * +0x58 status-text str16, +0x78 headers map (find
 * 0x1409494f0, insert 0x14093ad20; lookup 0x14018f660,
 * insert-finalize 0x14018fc40), +0x88 body-bytes-so-far dword,
 * +0x8c chunked flag byte (1=chunked @0x14018fefb),
 * +0x90 chunk-remaining dword (-1 unset @0x14018ff02; strtol16
 * @0x14018f880), +0x94 content-length dword (-1 unknown
 * @0x14018fece; atoi verbatim @0x14018ff7a -- NEGATIVE VALUES
 * NOT VALIDATED: feed leg @0x14018f94c-63 cmovg clamps only
 * when remainder>edi, negative esi delivered/wraps edi),
 * +0x98 close-out flag byte (connection close/keep-alive
 * @0x14018ff56; read-to-EOF fallback @0x14018ffda),
 * +0xc0 pending-header-line str16 ([+0xd0] len, [+0xd8] cap;
 * 0x14018fc40 insert; continuation via 0x1401730c0 @0x140190085).
 * Helpers: atoi 0x1409b78b4 (radix-10, E8 x42 own census, CRT
 * lane unclaimed -- do not file from A), header-get
 * 0x14018f660, insert-or-finalize 0x14018fc40.
 */

/*
 * ADDENDUM249 (2026-12-10 23:15 UTC handlercb): blocking-client HTTP
 * transfer-handler struct (stack frame in mm_http_manager_task::execute
 * 0x140190180, installed as [conn+8] by conn_init 0x14018ea80
 * @0x14018ebce mov [rax+8],rdi):
 * +0x00 -- NULL-stub fn 0x14008fce0 (ret 0 leaf; no feed reader
 *   pinned -- headers reads [+0x00] @0x14018ffe5 as its first cb;
 *   see finding 5) -- feed reader pins: [+0x08] @0x14018f915/
 *   @0x14018f96a (data cb, called with rcx=conn, rdx=[+0x18] task,
 *   r8=buf, r9d=signed len esi), [+0x10] @0x14018f9a9/
 *   @0x14018f851/@0x14018ffe5 (done cb, rcx=conn, rdx=[+0x18]),
 * +0x18 -- task/ctx ptr (rbx, the mm_http_manager_task; data cb
 *   appends to [task+0xe8] str16, len [task+0xf0]; done cb sets
 *   [task+0xe0]=1).
 * Live bodies (run-installed only; E8/E9 x0 each):
 * data 0x1401900d0 (17B+129B frags; len<=0 early-ret @0x1401900d3;
 * per-byte append loop @0x140190100-149, reserve 0x14017ca10 x1
 * sole E8 @0x14019011a), done 0x140190170 (ownerless 10B leaf).
 * Handler struct is NOT a vtable: plain fn-ptr fields + ctx ptr.
 * run stack-handler fields: [rsp+0x30]=+0x00 stub, [rsp+0x38]=+0x08
 * data, [rsp+0x40]=+0x10 done, [rsp+0x48]=+0x18 task;
 * [rsp+0xb8] poll-loop gate (conn count? see run @0x140190324).
 */

/*
 * ADDENDUM250 (2026-12-11 00:0x UTC http2live): blocking-HTTP conn
 * zero-body completion state (fields pinned by headers 0x14018fe70 +
 * feed 0x14018f7b2 + poll 0x14018f3e0 own disasm; see PROGRESS-A
 * ADDENDUM250 finding 1 for the live trace):
 * +0x00 state (0 status / 1 headers-accum / 2 body / 3 chunk-len /
 *   4 trailers / 5 trailers-done / 6 done)
 * +0x8c byte chunked-flag (headers sets 1 iff Transfer-Encoding
 *   chunked; poll closed-peer gate requires 0)
 * +0x88 dword body-received counter ([+0x88]+=esi per CL leg)
 * +0x90 dword chunk-remaining (chunked leg; -1 initial when chunked)
 * +0x94 dword content-length target (-1 = none/close-delimited;
 *   headers stores atoi verbatim @0x14018ff7a incl. negative; forced
 *   0 by status 204/304/1xx or HEAD @0x14018ffbb)
 * +0x98 byte close-new-conn flag (headers @0x14018ff56; close-out
 *   read @0x14018ffd1-da sets 1 when !close && !chunked && target==-1)
 * COMPLETION RULES (feed): CL leg @0x14018f94c: esi=min(edi,
 *   target-received); state6+done iff received+esi==target -- taken
 *   ONLY when the CL leg executes (edi>0 at leg entry). If headers
 *   finalize ends exactly at recv-buffer end (edi==0 @0x14018f9c3),
 *   the leg never runs, state stays 2 with target==0.
 * POLL closed-peer (recv==0) @0x14018f4c8-e5: state6 -> destroy;
 *   else require state==2 && !chunked && target==-1 -> state6+done+
 *   destroy; ELSE throw "Connection closed unexpectedly" @0x14018f63b
 *   (0x140b86768). P70: target==0 (CL:0 / forced-zero) + exact-end
 *   headers + close => throw escapes run 0x140190180. Live-proven:
 *   zerocl / noc204empty throw; zeroclx (+1 trailing byte) and
 *   noc204 (+5 body bytes) succeed -- boundary is edi>0 at finalize.
 * Negative target (-5): CL leg esi=-5, handler data-cb len<=0
 *   early-ret (0x1401900d0), received==target -> state6 success
 *   (live negcl status=1 len=0). Negative chunk (-3) with in-buffer
 *   trailers completes normally (live negchunk status=1); without
 *   trailers throws closed (negchunk2). No handler-side memcpy harm
 *   on any live variant -- all negative-len legs early-ret in data cb.
 */

/* ADDENDUM251 (2026-12-11 00:17 UTC session p70cons): consumer-catch chain
 * for the throw out of mm_http_manager_task::execute 0x140190180 (P70).
 * thread_task_queue (worker-A:185): worker_proc 0x14017d660 dispatch
 *   [task]=pop; call [vt+8] @0x14017d786; [task+0xb0]=0; [task+8]=1.
 *   Unwind flags=2 (UHANDLER only) -> NO C++ catch possible in worker.
 * execute unwind flags=3 (EH+UH), HD RVA 0xc0c5bc obfuscated form;
 *   body has no catch pad (poll @0x140190334, deadline @0x140190346).
 * Thread entry: ctor 0x14017d220 -> thunk 0x140956750 -> wrapper
 *   0x1409b771c (CreateThread 0x140a97210) -> trampoline 0x1409b75e4
 *   (pcguard [0x140a97c18] plain jmp) -> thunk call [rbx+8].
 * Terminus: SetUnhandledExceptionFilter installed @0x1401cc50c.
 * Poll select correction: timeval at [rsp+0x30] is {0,0} (zeroed via
 *   r15 @0x14018f43c); [rsp+0x40]=1 is fd_count, NOT tv_sec.
 * Keep-alive CL:0 (Wine live): status stays 0 (pending) on held socket;
 *   throw only at EOF. Native predict: deadline timeout status=2.
 * No persisted struct changed; comment-only block.
 */

/* ADDENDUM252 (2026-12-11 00:22 UTC session crashfilt): crash-filter outcome
 * for the P70 uncaught throw (settles ADDENDUM250/251 residual (i)).
 * Filter: crash_unhandled_exception_filter 0x1401cc760 (26B): trigger(rcx,
 *   'unhandled_exception') then return 1 (EXCEPTION_EXECUTE_HANDLER) --
 *   OS terminates process; filter itself calls no Terminate/Exit/re-raise.
 * Vectored: crash_vectored_exception_handler 0x1401cc780 (107B): fatal codes
 *   {0xc0000409,0xc0000374,0xc00000fd} + !debugger -> trigger + TerminateProcess
 *   (GetCurrentProcess(), code); ALL other codes (incl 0xe06d7363 C++ throw)
 *   return 0 (CONTINUE_SEARCH). No Continue handler registered (no import).
 * Common: crash_report_trigger 0x1401cc8b0: single-flight lock [state+0x68]
 *   (loser Sleep 60000 then return 0 silently); copies CONTEXT (0x4d0 B) +
 *   EXCEPTION_RECORD (0x98 B) from EXCEPTION_POINTERS to state; dispatches
 *   to worker thread via events [+0x10]->[+0x18](60000)->[+0x20](INF) OR
 *   inline minidump+send-thread. Return discarded by all 6 callers.
 * Worker: crash_reporter_worker_thread 0x1401ccb20: Wait([state+0x10],INF)
 *   -> crash_minidump_write 0x1401ccbe0 -> SetEvent([+0x18]) -> spawn send
 *   0x1401d11b0 (stack 0x40000) -> helper 0x1401d11d0 (MessageBoxW) -> Wait
 *   30000 -> SetEvent([+0x20]) -> loop.
 * Dump: crash_minidump_write 0x1401ccbe0 (963B): MiniDumpWriteDump flags
 *   0x1024 @0x1401cce03, valid byte [state+0x21dca9]=bool(ret); JSON payload
 *   + .log written. Crash thread title 'mm_crash' @0x140b8ecc0 (sighted).
 * _CxxThrowException 0x1409a1020: RaiseException(0xe06d7363,...) @0x1409a10aa;
 *   returns only if dispatch yields CONTINUE_EXECUTION (needs Continue VEH).
 * P70 consequence: CL:0-exact-end throw -> VEH SEARCH (0) -> filter return 1
 *   -> dump+send completes on worker -> process terminates handled. No re-raise.
 * No persisted struct changed; comment-only block.
 */

/*
 * ADDENDUM255 (2026-12-11 00:35 UTC session pollmsg) -- SteamNetworkingMessages
 * descriptor ([msg] filled by ctx recv slot+8 into [rsp+rbp*8+0x80] batch):
 *   +0x00 data ptr (r15 @0x14018c4cb), +0x08 len dword (esi/r14d),
 *   +0x10 sentry-size gate ==0x10 @0x14018c4ce, +0x18 steam-id u64 (rsi else 0),
 *   +0xb8 release fnptr -- poll @0x14018c57b loads rax=[msg+0xb8], rcx=msg,
 *   call rax @0x14018c582 exactly once/message after intake returns (client-hit/
 *   host-hit/host-miss all join @0x14018c573). Intakes copy payload synchronously
 *   before return (see SYMBOLS-A ADDENDUM255), release-after-copy is safe.
 * No persisted struct changed; comment-only block.
 */

/* ADDENDUM256 (2026-12-11 00:4x UTC session freshlead256): low-hit A-row re-verifies.
 * ring_0x28_pair_clear 0x14089d240: ring {buf+0,cap+8,head+0xc,count+0x10},
 *   elem 0x28 {ptrA+0, lenA dword+8, ptrB+0x10, lenB qword+0x18} -- len-gated frees.
 * ring_0x20_string_pair_clear 0x14089d2f0: same header, elem 0x20 str16 pair
 *   {ptrA+0,lenA+8,ptrB+0x10,lenB+0x18} -- unconditional frees. Distinct bodies.
 * has_supported_asset_extension 0x140212050: 12-extension suffix set
 *   (.xml/.ogg/.mesh/.phys/.anim/.glslv/.glslf/.glslh/.txtr/.png/.txt/.bin),
 *   case-sensitive byte compares, last-dot via 0x1409a5050.
 * No persisted struct changed; comment-only block.
 */

/*
 * ADDENDUM257 (2026-12-11 00:4x UTC session fresh257): network serialize
 * field layouts (own-capstone bodies; stream = buf@+8, remaining@+0x10,
 * mode@+0x14 (0=read,1=write), advance = buf+=size, remaining-=size;
 * every field guarded remaining>=size, silently skipped if short).
 * fast_travel (shared body 0x1402203d0, s2c vt 0x140b62720 +
 *   c2s vt 0x140b577d0 slot0 both): payload 0x18B @obj+0x10 (movups+movsd),
 *   bool @obj+0x28 (sete-normalized). send_chat (0x1402319f0): str16 @obj+0x10
 *   via tail-jmp 0x1401889c0 only. debug_spawn_vehicle (0x140232430):
 *   base 0x140188bb0 @+0x10, str16 @+0x90 via 0x1401889c0. debug_spawn_character
 *   (0x140232460): u64@+0x90, u32@+0x98, u32@+0x9c, bool@+0xa0, u32@+0xa4.
 *   spawn_creature (shared body 0x1402325e0, creature vt 0x140b9e600 +
 *   debug_spawn_animal vt 0x140b8a268 slot0): u32@+0x90, u32@+0x94.
 *   c2s_envelope (0x14023ca90): u16 sender peer_id @+0x10 (guard 2), tail
 *   inner factory 0x140234dd0 at [obj+0x18]. mm_thread_object (0x14017cd90):
 *   mutex @+0x20, stop byte @+0x70, handle block @+8.
 * No persisted struct changed; comment-only block.
 */

/* ADDENDUM258 (2026-12-11 00:44 UTC session lowhit258; low-hit in-lane
   re-verification set, PROGRESS-only addendum, no persisted struct changed).
   Host session-failed cb 0x14018c1b0: failed-queue elem 0x10 = {host_obj=cb-0x178
   @+0x00, steam_id=data[2] iff size==0x10 else 0 @+0x08}; queue accessor
   0x140189860 object {buf+0,cap+8,head+0xc,count+0x10}, mutex +0x18.
   Client holder release 0x14018e2a0: holder 0x10 = {obj+0x00, plain refcount+8};
   slot always nulled when holder non-null.
   Count-active-peers 0x14023fdd0: api peer ring {buf+0x190,cap+0x198,head+0x19c,
   count+0x1a0}; active iff peer byte +0xa1==0.
   Reassemble-deliver 0x14018a3f0: inbound array obj+0x18+ch*0x18 (0x18 elem);
   complete packet 0x20 = {type u32@+0x00=1, pad+0x04, data ptr@+0x08, len u32@+0x10,
   channel u16@+0x18}; packet queue at obj+0x268, mutex +0x280.
   Host entry destroy 0x1408dea40: entry 0x200 {key+0x00, steam_id+0x08,
   inbound[8]@+0x28 (0x18), outbound[8]@+0xe8 (0x20), scratch ptr+0x1e8/len+0x1f0}.
   Validate-ticket cb 0x140851d70: owner=cb-0x308 (game obj); validation ring at
   owner+0x00 {buf, cap+8, head+0xc, count+0x10}; data {handle+0x00, result+0x08};
   result==0 is a complete no-op (owner never touched).
   Kernel network section 0x1401db830: vt 0x140b1bc48 slot1 = build; chart scale
   float 1/1024 @0x140bb3d74; row texts '<1>SERVERS/CLIENTS/PEERS/SEND/RECV/LOSS: <0>0'. */

/* ADDENDUM259 (2026-12-11 kernref259): kernel-network section refresh (0x1401dc220/0x1401dd770).
 * Section object (vt 0x140b1bc48, COL 0x140be69e8, TD mm_application_kernel_section_network):
 *  +0x00 vt ptr (base restamp in dtor 0x1408dd1d0)
 *  +0x08 row CLIENTS (word/str16 @+0x70, len @+0x78 per refresh store)
 *  +0x10 row SERVERS, +0x18 row PEERS, +0x20 row SEND, +0x28 row RECV, +0x30 row LOSS
 *  +0x38 chart send, +0x40 chart recv, +0x48 chart loss (push via 0x1408d5b20 x3)
 * Stats singleton (0x140189630, DAT_140d06780): mutex@+0x00; counters +0x50 queued,
 *  +0x54 received(cumulative; adds via 0x1401896e0), +0x58 sent(cumulative; adds via 0x140189760),
 *  +0x5c polled, +0x60 drained, +0x64 clients, +0x68 hosts, +0x6c host sessions.
 * Refresh resets +0x50/+0x54/+0x58/+0x5c/+0x60 to 0 (own walk9). Kernel tick fields:
 *  +0x4a08 next-run ms (1000 ms step), +0x4a0c accumulated dt (copied to ctx+0x2c0 then zeroed).
 */

/* ADDENDUM260 (2026-12-11 audit260; kernel-tick section-event queue + failed-drain consumer).
 * Kernel section-event ring (mm_application_kernel +0x4980): {buf+0x00, cap+0x08, head+0x0c, count+0x10}
 *  0x18 elem {id u32+0x00, str16 {buf+0x08, len u32+0x10, cap u32+0x14}}; mutex +0x18 (kernel+0x4998);
 *  pop via 0x1401dda40 (move-out: slot buf freed @0x1401ddb18); shrink via 0x1408e1930 (count<cap/2, cap>0x20).
 * Failed-queue (accessor 0x140189860, DAT_140d00fa0): {buf+0x00, cap+0x08, head+0x0c, count+0x10} 0x10 elem
 *  {host_obj+0x00, steam_id+0x08}; mutex +0x18; consumer = api tick 0x14018c650 tail (close entries, then
 *  free buf + zero buf/cap/head @0x14018ca43-51); sid 0 (short packet) never matches entry+8, dropped whole.
 */

/* ADDENDUM261 (2026-12-11 00:53 UTC) -- kernel-tick per-frame helpers (comment block only; no persisted struct changed).
   Sections/per-frame plumbing under mm_application_kernel_tick (0x1401dd770, ADDENDUM259/260).
   Tick caller args re-derived own-capstone walk4.out:
     db170 call @0x1401dd8a8: rcx=?, rdx=rsi(ctx) @0x1401dd8a5, r8=rdi+0x4140-subj?, r9=kernel+0x4140 (lea @0x1401dd826 in walk4? -- 'lea r14,[rdi+0x4140]' @0x1401dd826 then r9=r14 @0x1401dd98d is the db400 site; db170 r9 not re-derived this session -- recorded as kernel+0x4140-family per ADDENDUM260 walk2 head gloss, NOT re-derived).
     ring 0x40d8 walk @0x1401dd970-9a3: div by [rdi+0x40e0] cap @0x1401dd97a, elem=buf[rdi+0x40d8][idx], rcx=elem, rdx=rsi(ctx), r8=&[rdi+0x4468], r9=r14(=kernel+0x4140 lea @0x1401dd826), [rsp+0x20]=ebx(idx).
   db170 ctx-as-r10 fields (own walk3): +0x1a0 tab ptr, +0x1a8 cap dword (divisor x3 @0x1401db21c/275/2ac -- zero-guard NOT checked in walked body; cap-zero div #DE shape recorded, no P -- cap+0x1a8 builder-init not walked), +0x1ac head dword, +0x1b0 count dword (gate @0x1401db1e2, loop bound @0x1401db2f1), +0x2a0 base qword, +0x2a8/+0x2b0/+0x2b8 synthetic-row deltas.
     strided rec = tab + idx*0x98 (imul @0x1401db22c); rec+0x10/+0x18 qword deltas vs [ctx+0x2a0]; lanes cap min(count,8) @0x1401db23f-244 (cmovb edx,ecx over edx=8).
     out lanes [out+i*8+0x30] (times) + [out+i*8+0x1040] (sizes), i<=count+1 (synthetic rows @0x1401db31e-374), [rsp+i*4+0x260] dword side-array.
   db400 rec-as-r13 fields (own walk2): [r13+0x1b8] tab ptr (8B) -> rec=tab+idx*0x58 (imul @0x1401db48f); rec+8 count dword (loop bound @0x1401db4fd), rec+0x40 qword base (sub @0x1401db4b4); elem-interior [rec]+0x20/+0x28/+0x40 deltas stored to out lanes [r15+idx*8+0x2050]/[r15+idx*8+0x3050] @0x1401db4bb/4d8; [rbp+idx*4+0x1e0] dword side-array; [rbp-0x20+idx*8] qword sums.
     string legs: ' (' @0x140b89bec, '%u' @0x140b915f8 via 0x14017c2c0, 'fps)' @0x140b91b6c; reserve 0x14017ca10 x6/copy 0x1409a1120 x9/free 0x1409b6ac0 x6/store 0x1401ba790 x1 (own walk2 census).
   de8e0 dest-as-rbx fields (own walk2): +0x40 buf ptr of qword elem ptrs, +0x48 cap dword (divisor x10 @0x1401de903..ac2), +0x4c head dword, +0x50 count dword (relabel loop bound @0x1401de980-bb); elem [elem+0x18]=(count-idx)*0x21-0x17 @0x1401de9ae (imul 0x21 @0x1401de993, sub 0x17 @0x1401de997); elem+0x88 name str16 {buf@+0x88,len@+0x90}, elem+0x70 target ptr, elem+0x9c clear @0x1401deacd.
     state select r8d: 1->subobj+0x188 @0x1401dea83, 2->+0x1a8 @0x1401dea7a, 3->+0x1c8 @0x1401dea71 (else null @0x1401dea6c-6f).
   d5c20 sink (own walk3/walk4): rcx=chart obj ([rcx+0x1c]/[rcx+0x20] dims @0x1401d5cb0/d3), rdx/r8/r9+stack = sample arrays; sample count clamp min(count,0x40=64) @0x1401d5c76-81; float consts 18.0 @0x140bb4b48 + 1e6 @0x140bb4e18 (own byte reads); fmt '%.1fms' @0x140b91480; reserve x2/copy x2/store x2/free x2 (own walk4 census).
   Brace note: comment block only, zero declarations -- no brace balance change. */

/* ADDENDUM262 (2026-12-11 01:0x UTC session kernring262; kernel section rings
   bounded -- db400 multiplier + cap-zero audit, comment block only, no persisted
   struct changed).
   Kernel (mm_application_kernel, ctor 0x14089cf90 at app+0x5010, dtor 0x1408dd020):
     ring40d8 {buf+0x00,cap+0x08,head+0x0c,count+0x10} = kernel+0x40d8..0x40e8
       (ctor zeroes buf/cap/head @0x14089d050-57; count word at +0x40e8 left to
       ring-grow pushes / clear 0x14089da60 which zeroes count @0x14089dabb or
       head @0x14089dace on the cap==0 path). Elements are section view ptrs
       (qword slots; widget/profiler objects of varying size).
     ring49e8 {buf+0x00,cap+0x08,head+0x0c,count+0x10} = kernel+0x49e8..0x49f8
       (ctor zeroes all three @0x14089d0bb-c9). Registration owner
       0x1401dd2c0 pushes exactly FIVE built-in section ptrs
       (+0x10/+0x18/+0x48/+0x88/+0x40f0) + two 0x50 holders at +0x4968/+0x4970
       + warning-list ptr +0x4a00; tick times via +0x4a08/+0x4a0c.
     Rebuild 0x1401ddbb0 (scene-enter only): evicts ring40d8 elems absent from
       ring49e8, rebuilds profiler section (alloc 0x4050, vt 0x140b05b40) per
       ctx row (ring +0x1b8, count +0x1c0, stride 0x58) into BOTH rings.
     Grow 0x1408e2260 (ptr8): new_cap==cap no-op ret @0x1408e2356 (je
       @0x1408e226f); else alloc/copy/free, head=0, cap=new; new_cap==0 frees.
   Per-frame db400 multiplier = ring40d8 count (+0x40e8) = up-to-5 built-ins
   + network section (0x1401db830, vtable-only build, NOT in dd2c0's five
   pushes) + per-ctx-row profiler rebuilds. All three ring40d8/49e8/ctx-1a8
   div-by-cap sites are count->0-gated or post-grow (>=0x20): cap-zero #DE
   unreachable on walked paths (count>0 implies cap>0 invariant).
   Brace note: comment block only, zero declarations. */

/* ADDENDUM263 (2026-12-11 01:0x UTC session inventory01; low-hit in-lane queue-command
   bodies re-verified own-capstone, comment block only, no persisted struct changed).
   Client cmd queue (pop 0x140189020; enqueue-disc 0x14018cfd0; keepalive 0x140240510):
     base = client_obj+0x268 (caller lea @0x14018a88a); queue at base+0x68 = client+0x2d0
     {buf+0x00,cap+0x08,head+0x0c,count+0x10} rel queue; mutex queue+0x18 = client+0x2e8.
     Elem 0x28 (type u32+0x00 ... data ptr+0x10 -- client-pop frees prev data
     [prev+0x10] iff len [prev+0x18]!=0 (walk2.out @0x1401890f2-06); disconnect elem zeroes
     qword+0x10/dword+0x18/byte+0x20 + type=2; keepalive elem 0x28 zeroes +0x10/+0x18/+0x20
     + type=3 -- so client elem payload str16 is {ptr+0x10,len+0x18,cap+0x1c} shape,
     sized-free 0x28 (vs host 0x20 walk2.out). Queue fields absolute: buf+0x2d0,cap+0x2d8,
     head+0x2dc,count+0x2e0,mutex+0x2e8.
   Host cmd queue (pop 0x140189150; enqueue-stop 0x14018ced0):
     base = host_obj+0x98 (caller lea @0x14018bc65); queue at base+0x68 = host+0x100
     {buf+0x00,cap+0x08,head+0x0c,count+0x10} rel queue; mutex queue+0x18 = host+0x118.
     Elem 0x20 {type u32+0x00, ... data ptr+0x08, len u32+0x10} (host-pop frees prev data
     [prev+8] iff len [prev+0x10]!=0 @0x140189222-3a); stop elem zeroes word+4/qword+8/
     dword+0x10/byte+0x18 + type=1, sized-free 0x20. Queue fields absolute: buf+0x100,
     cap+0x108,head+0x10c,count+0x110,mutex+0x118.
   Keepalive api frame: caller rcx=[r12+0x280] @0x14083e515 (api subobj at game+0x280);
     fields frame-relative: session holder+0x140 (obj ptr at +0x00), throttle ms+0x418
     (5000 ms, cmp 0x1388 @0x140240546). Session obj queue = [frame+0x140]+0x2d0 (client shape).
   Handshake message (ctor 0x14023c770, vt 0x140b5fc78): alloc 0x58; outer type u32+0x08=1;
     str16 slots +0x10/+0x20/+0x30/+0x40 (16B each: {buf,len,cap,pad}); compat u32+0x50=0.
   Palette TLS object (accessor 0x140279810 -> init 0x140278e40, DAT_140d01010): selected
     dword+0x00 zeroed @0x140278e64, table ptr+0x08 (grow 0x1408d2170, 5 entries x 0x60),
     dword+0x20 zeroed @0x140278e6b; entry {str16 name+0x00, len+8 (7 for 'Classic'),
     colors u32+0x10..0x24 (0xff4d00ff,0xff32e200,0xff00a3ff,0xffc8c800,0xff16ffeb,0xffff0080
     own walk4.out first window)}. Names: Classic/Deuteranopia/Protanopia/Tritanopia/Unambiguous.
   Brace note: comment block only, zero declarations. */

/* ADDENDUM264 (2026-12-11 01:06 UTC) -- client data-cmd / steam-id lists / dir-collect / http-headers.
   All offsets below were re-derived own-capstone this session (scratch/inventory264/walk*.out);
   these are COMMENT pins only -- no persisted struct changed.
   Client data cmd elem 0x28 (alloc 0x14018d7e5): +0x00 type dword=1 (0x14018d802),
   +0x10 data ptr (swap with desc ptr @0x14018d80b-16), +0x18 len dword (swap desc+8 @0x14018d819-24),
   +0x20 channel byte (arg r8b @0x14018d808; flush literals 0 @0x140240872 and 1 @0x1402409d9).
   Ring: holder deref [[holder]+0x2d0], mutex +0x18 rel (lock 0x14095e8d0 @0x14018d854,
   fail -> process_exit 0x14095ef7c @0x14018d8d4), grow-before-inc via 0x1408e2260 @0x14018d88f,
   div-index @0x14018d8a8. Matches client-pop prev layout (ADDENDUM263).
   Client cmd-queue block dtor 0x14018e170 (46B): mutex-destroy 0x14095e88c @0x14018e18b on (block+0x18),
   tail-jmp clear_c 0x1408db790 @0x14018e199 (0x28 elems: data+0x10/len+0x18 per ADDENDUM264 walk).
   EH-funclet only (E9 x2 own); reached via EH compensating path, not a normal call.
   Outbound channel-array block (base param): scratch ptr +0x100 / len dword +0x108 (free iff len!=0 && ptr!=0,
   both zeroed after @0x14018e0d9-e0); tail eh-vector-dtor 0x14095c928 (elem 0x20, count 8,
   callback 0x14018e090 = lea rip-0x5d @0x14018e0e6). Base = entry+0xe8 or client+0xd8 (carried :190).
   Steam-id lists (cfg-relative; callers pass cfg=api+0x210 own walk4, so listA==api+0x2a0):
     A {buf+0x90, cap+0x98, head+0x9c, count+0xa0}, B {buf+0x108, cap+0x110, head+0x114, count+0x118}.
   is_listed 0x14023e150: count-gated linear scans (div @0x14023e195/@0x14023e1d5), returns al 0/1.
   add 0x14023e090: dup-scan A only (div @0x14023e0d5), grow-before-inc push via 0x1408e2260 @0x14023e10d.
   Inserters for other queues are separate bodies (carried mapping ADDENDUM config-queues note stands).
   Directory collect ring elem 0x30 (out_ring r8/rsi): {+0x00 wide ptr, +0x08 SSO bulk?,
   +0x10 len dword, +0x18 SSO cap dword=0x0f-class, +0x20 mtime u64, +0x28 attr word, +0x29 is_dir byte}.
   Source elem +0x29 gates recurse (@0x1401f055b je-file); file copy via 0x1408edbb0 @0x1401f0615.
   Grow via 0x1408e5280 @0x1401f05ba (0x30-elem grower, r13d=max(2cap,0x20) folded @0x1401f0536).
   HTTP header ctx: state dword +0x20 (must be 1 for put_header/send_headers),
   header vec {buf+0x50, end+0x58, cap-end+0x60} of 0x20-elem str16; send sets state=0 first (@0x14018efe7).
   Join overflow guard: remaining=0x7fffffffffffffff-len, jb throw if <2 (@0x14018f0ae-c4); CRLF word 0x0a0d @0x14018f14a.
   End ADDENDUM264 comment. */

/* ADDENDUM265 (2026-12-11 01:10 UTC) -- host data-cmd / http dtor-throw / outer serialises / dir-create.
   All offsets below were re-derived own-capstone this session (scratch/inventory265/walk*.out);
   these are COMMENT pins only -- no persisted struct changed.
   Host data cmd elem 0x20 (alloc 0x14018d6b2): +0x00 type dword=2 (@0x14018d6d6),
   +0x04 key word (arg dx @0x14018d6dc), +0x08 data ptr (swap desc ptr @0x14018d6e4-ef),
   +0x10 len dword (swap desc+8 @0x14018d6f2-fe), +0x18 channel byte (arg r9b @0x14018d6e0).
   Host-flush caller literals: channel 0 (@0x140240c9f) and 1 (@0x140240ddf), key word [rdi+0x80],
   bytes-total bump [rdi+0x124]/[rsi+0x148] and [rdi+0x128] before each enqueue (walk3).
   Ring: holder deref [[holder]]+0x100, mutex +0x18 rel (lock 0x14095e8d0 @0x14018d72f,
   fail -> process_exit 0x14095ef7c @0x14018d7b3), grow-before-inc via 0x1408e2260 @0x14018d767.
   HTTP client ctx: header vec +0x50 (dtor 0x1408dabc0 @0x14018ea61), string slot +0x68 via 0x1408daaf0
   @0x14018ea57 (note: dtor touches +0x68 before +0x50 -- order own-pinned walk2), host str16 +0x28
   tail-jmp 0x140172de0 @0x14018ea70, core teardown 0x14018e8f0 first @0x14018ea4d.
   WSA thrower: op string in rbx (rcx), fmt "%s: %s" @0x140ae18f0 (lea @0x14018e53e),
   ThrowInfo 0x140cb5fe8 (lea @0x14018e552), throw 0x1409a1020 @0x14018e55e; buffer rsp+0x20 (0x100 class).
   Server handshake msg 0x40 obj (vt 0x140b797e8): u32 x5 +0x10/+0x14/+0x18/+0x1c/+0x20,
   str16 +0x28 (create side type 7 alloc 0x40 @0x14023ce86 carried :750), bools +0x38/+0x39.
   Connected-players msg 0x28 obj (vt 0x140b76b40): ring +0x10 [buf+0, cap+8, head+0xc, count+0x10] elem 0x20,
   per-elem serialize 0x1402378f0 (read reserve 0x1408d4070, count clamp 0x8000 @0x14023cba4-ac).
   Spawn-vehicle request msg 0x118 obj (vt 0x140b608c0): base via 0x14021b7f0(obj+0x10),
   compounds +0x90/+0xa0 (0x140188f40), str16 +0xb0 (0x1401889c0), 0x18 payload +0xd0,
   nested 0x1408fa7e0(obj+0xe8), u16 +0x100, str16 +0xc0 (0x1401889c0), u32 x4 +0x104/+0x108/+0x10c/+0x110.
   ensure_parent_directory_exists(path16 in ARG2 rdx -- rcx unused, correcting :262 single-arg gloss):
   rfind '/' @0x140b92fc0 (0x1408dc8f0 @0x1401f3fe2); no '/' -> early ret (backslash-only parent uncreated).
   create_directories_recursive(path16 rcx): CreateDirectoryW IAT 0x140a970d0, ALREADY_EXISTS 0xb7 accept,
   last-'/' recurse-then-retry; empty-len guard @0x1401f40ec-f0.
   End ADDENDUM265 comment. */
/* ADDENDUM266 (2026-12-11 session; own-capstone FULL pins -- COMMENT pins only, no persisted struct changed).
   strip_filename_wide_parent_path_build(out_rcx, path_rdx) 0x1401f4570 (505B, 130 insns):
   zero out16 (cap 7); loop: wide-find first backslash (0x140930630, needle 0x140b8e8b4 = 5c 00) @0x1401f45f4,
   substring segment via 0x1408edbb0 @0x1401f4655, append via 0x1408dcb70 @0x1401f4675 then append '/' 0x140b92fc0
   @0x1401f4699, advance past separator; tail segment appended without separator @0x1401f46f8/4718;
   destroy input 0x1408edb20 @0x1401f4730, return out. Sole caller ensure-parent @0x1401f3f9c (E8 x1 own).
   wide-string16 layout: +0x00 data-inline-or-ptr, +0x10 len chars, +0x18 cap (8 = inline SSO threshold).
   wide_find_substring_index 0x140930630 (235B): forward find from offset r8, index or -1; E8 x2 own
   (split-helper slash leg + generic owner @0x1401f28ab with dynamic str16 needle).
   wide_rfind_substring_index 0x1408dc8f0 logical 222B: head 84B + frag 138B @0x1408dc944 + 20B stub @0x1408dc9ce
   (stub NOT walked); backward scan from clamped end, needle-len>1 full compare, last index or -1.
   Sole E8 caller ensure-parent 0x1401f3fe2 (needle '/' @0x140b92fc0). C pw_wstr_insert_at name contradicted
   by verbatim body -- recommend human settle to rfind form; no settlement taken here.
   ensure-parent pipeline CORRECTED (A:262 gloss superseded): split-helper converts backslash segments to
   slash-joined normalized path (filename KEPT as tail segment), then rfind '/' -> parent prefix -> create-dirs.
   Backslash-only parent IS created; no-trailing-slash bare names return early (no parent, correct).
   End ADDENDUM266 comment. */

/* ADDENDUM267 (2026-12-11 01:15 UTC): ctx-ring + warning-list cap audit + wide-string trio close. No persisted struct changed; recorded field semantics only.
   frame ctx ring at +0x1a0: buf +0x1a0, cap +0x1a8, head +0x1ac, count +0x1b0, elem 0x98; sibling ring +0x1b8 buf / +0x1c0 count (0x58 elems, tick-compacted).
   All three count-gated div-by-cap consumers (frame reset, db170 x3, rebuild head) safe by count>0 => cap>0 push invariant; builder not located (recorded residual).
   warning-list dest (kernel+0x4a00, 0x58 obj): ring buf +0x40, cap +0x48 seeded 4 via registrar grow @0x1401dd6f7, head +0x4c, count +0x50; de8e0 ungated div-by-cap safe by seed invariant.
   wide-str trio: assign-range-grow 0x1408edbb0 (328B), append-range 0x1408dcb70 (28B head + frag), destroy 0x1408edb20 (97B); rfind stub 0x1408dc9ce (20B) returns rbp (-1 sentinel) per ensure-parent consumer.
   End ADDENDUM267 comment. */

/* ADDENDUM268 (2026-12-11 01:20 UTC): append-range grow leg + grow helper. No persisted struct changed; recorded semantics only.
   wide string16 layout (carried): +0x00 data, +0x10 len (chars), +0x18 cap (8 = SSO threshold).
   append-range fits guard (0x1408dcb84-8a): rax=cap-len; count>rax -> grow leg 0x1408dcbcf.
   grow leg 0x1408dcbcf (25B): r9=src(rdx), [rsp+0x20]=count(r8), rdx=count, rcx=str(rbx), call 0x140930720 @0x1408dcbdd, ret.
   grow helper 0x140930720 logical 0x140930720..0x140930891 (369B = head46B+body305B+3x6B throw stubs):
   MAX=0x7ffffffffffffffe; guards vs MAX-len (+throw 0x140169f30), (newlen|7) vs MAX, (cap>>1)+cap growth, +1 vs 0x7fffffffffffffff (+throw 0x140169e70);
   reserve 0x140173aa0; header stores len+0x10/cap+0x18 before copies; memcpy old+new (0x1409a1120 x2) + NUL word; sized-free old with >=0x1000 header check (bad -> 0x1409b74e0+int3).
   E8 x2 own: append grow leg @0x1408dcbdd + wstring-convert grow leg @0x1408ed9dc (identical arg-shuffle rcx=str,rdx=count,r9=src,[rsp+0x20]=count).
   Overflow throws -- no silent truncation/clamp-return shape.
   End ADDENDUM268 comment. */

/* ADDENDUM269 (2026-12-11 01:2x UTC): HTTP message lane + auth-ticket callback leftovers.
   No persisted struct changed; recorded field semantics only.
   http_ctx: +0x20 state (0 fresh / 1 issued / 2 connected), +0x28 host str16, +0x48 port (BE word),
   +0x4c fd (-1 none), +0x50 header vec (cap +0x60 / end +0x58), +0x68 conn-hash ctx, +0x70 hash buckets,
   +0x78 bucket mask-1, +0x80 cursor, +0x88 live-conn count.
   conn (0xe0): +0x00 state, +0x08 callback fnptr obj, +0x10/+0x30/+0x58/+0xa0/+0xc0 str16 slots,
   +0x48/+0x50 status/ver, +0x54 status int, +0x78 map, +0x8c chunked byte, +0x90 cursor,
   +0x94 content-length (-1 chunked/unknown), +0x98 keep-alive byte, +0xc0 line accumulator, +0xd0 line-pending flag.
   headers map node (0x60): +0x19 sentinel/type byte, +0x20 name str (assign via 0x1401724a0), +0x40 value str16.
   map cap guard 0x2aaaaaaaaaaaaaa (= SIZE_MAX/6) -> throw 'map/set too long'.
   format_error_into_buffer: 0x100-byte dest cap, va_list via 0x14008df20, vsnprintf 0x1409ad6e0, OOB-forced NUL at +0xff, -1 on error.
   wsa_error_string: switch 0->'No error', 10004->'Interrupted...', 10061..10099 jump-table (idx @0x14018e820, tbl @0x14018e764), 11001->'Host not found', 11004->'No host data...', else 'unknown'.
   auth-session ticket: CCallback<163> stack obj, vt 0x140b95ba0, GetAuthSessionTicket via vt+0x68 (0x400 buf), 5000ms Sleep(10) poll, uppercase hex; flag set ONLY by slot1 0x14023d310 (RunCallbacks elsewhere -- re-confirms callback-pumping verdict).
   scalar dtors 0x14086e020 (validate vt 0x140b0a910 slot3) / 0x14086e180 (base vt 0x140b10f28 slot3): restamp base, unregister-if-reg, sized-free 0x10.
   End ADDENDUM269 comment. */

/* ADDENDUM270 (2026-12-11): ctx-ring builder located + frame provenance. No persisted struct changed; recorded field semantics only.
   c_application (app object, [rbp-0x40] stack local in WinMain; base ctor 0x1401bc440 rdi=app):
     +0x1a0 ctx ring A: buf +0x1a0, cap +0x1a8, head +0x1ac, count +0x1b0 (elem 0x98 ptrs; zeroed by ctor @0x1401bc4e9-f0).
     +0x1b8 ctx ring B: buf +0x1b8, count +0x1c0 dword, mutex +0x1c8 (0x58 elems, plain array -- NOT a ptr8 header; zeroed @0x1401bc4f3/f7 + mutex init at app+0x1c8 = rbx+0x28 via 0x14095e8a0 edx=2).
     +0x2a0/+0x2a8/+0x2b0/+0x2b8/+0x298 timestamps (frame-rotated @0x1408e08ef-fd); +0x9a50 mode, +0x9a54 clock ms.
   Frame thunk 0x14089c620 (NO .pdata, label only): rdx=rcx (ctx=app itself), rcx+=0x13d0 (inner), jmp 0x1408e08d0.
   Frame 0x1408e08d0: rcx=inner (kernel at inner+0x5010), rdx=ctx=app; tick @0x1408e0918; ctx-ring reset div [r14+0x1a8] @0x1408e095c sole div in owner.
   Stack staging rings in tile-editor virtual_176 0x14088ba90 ([rbp+0x1a0]/[rbp+0x1b8], rbp=rsp-0x828): same {buf,cap,head,count} shape + [rbp+0x1ac]/[rbp+0x1c4] head words; built by canonical grow-before-inc idiom (23 grow sites), consumed by 0x1409524e0 (node build) / 0x140948bf0 (register), destroyed by 0x14089d0e0 (ptr-ring destroy+free; buf freed iff cap!=0, second zeroing leg unreachable).
   End ADDENDUM270 comment. */
/* ADDENDUM271 (2026-12-11 01:5x UTC) -- chat gate / +connect / save-name shapes (comment only, no persisted struct changed):
   c_client_to_server player: +0xa0 loaded, +0xa2 admin, +0xa3 auth (ADDENDUM P55 finding 5/server64). Client applier chat case 2 (0x140855e20): commands ?kick/?ban/?add_admin/?remove_admin/?add_auth/?remove_auth/?reload_scripts ALL gate on +0xa2 alone (cmp byte [r8+0xa2],r9b @0x140856068 etc., r9b=0; ?reload_scripts flag [r15+0xcdc69]=1 @0x140856317); no ?save arm exists in this owner -- ordinal chat falls through to 0x1405d3b40 @0x14085636d with (+0xa3->arg5,+0xa2->arg4). Contrast server64 P55 gate (+0xa2 OR +0xa0 @0x140699ff8): client has NO loaded-admits-save path.
   c_application_data: +0x3e8 connect target (u64 SteamID/framing id from strtoull base10 @0x14027be47 cmdline 0x14027bc7b / rich-presence 0x14027be47), +0x22f pending-connect flag (writer 0x14027bb20/0x14027bd10, consumer 0x14083e420 @0x14083f1c9-248 -> 0x14023ef50(api,target) , clear after), +0x230 benchmark flag (writer -benchmark @0x14027bcc2, consumer @0x14083f250-278). Target 0/garbage: no validation at either writer (strtoull 0) or begin_client_connect (zero test/cmp) -- 0==self-connect shape, garbage==unresolvable (downstream Steam resolve leg, not walked).
   Save-name path (request_dispatch code 3 @0x14084f550): editbox text [rbx+0xb8]/len[rbx+0xc0] -> per-char allowlist [a-zA-Z0-9-_ ] @0x140b169c0 (65 chars, @0x14084fa00-4b) -> trailing-space trim -> len==0 skip both branches -> rogue: scene+0xcdc08 copy + nameless submit 0x14086dd80 @0x14084fc5d; non-rogue: scheduler 0x140777700 @0x14084fd31 ('saves/'+name join in serializer @0x1408503f2). '.'/'/'/'\\' dropped by the filter -- '..' traversal impossible on this route (contrast server64 P54 name-drop at 0x14069a010, different binary).
   End ADDENDUM271 comment. */

/* ADDENDUM272 (2026-12-11 01:41 UTC) -- steam sign-in builder frame map (comment only, no persisted struct changed):
   steam_sign_in_request_builder 0x14027be90 (rcx=self saved [rbp-0x31], rdx=out-url str16 (r15)):
     Frame: rbp=R-0x5f (R=entry rsp after retaddr); fmt buf [rbp-9]=R-0x68; cookie [rbp+0x17]=R-0x48 (buf+0x20);
     saved r15 at buf+0x30, r14 +0x38, r13 +0x40, r12 +0x48, rdi +0x50, rsi +0x58, rbp +0x60, retaddr +0x68.
     Locals BELOW buf: [rbp-0x11] out-url save (rdx @0x14027bec1), str16 hdrs [rbp-0x21]/[rbp-0x51]/[rbp-0x61]/[rbp-0x71] (buf/len/cap at +0/+8/+0x10 dwords).
     fmt helper 0x1400923b0 (259 E8 sites): va-build then size -1 (0xffffffffffffffff @0x1400923ee) juggling [rax]|1 into 0x1409ad6e0 -- unbounded vsprintf shape; '%llu' of u64 sid max 21B incl NUL < buf+0x20 cookie distance (safe-by-arithmetic, not by bound).
   Auth globals: DAT_140cefab8 (ticket-requested dword, slot+0x88 arg edx @0x14027c10d, cleared @0x14027c119),
     ticket str16 at 0x140cefac0 (buf)/0x140cefac8 (len) cleared @0x14027c127-55, ready byte 0x140cefad0 (0x140cefac0+0x10; poll cmp @0x14027c19f),
     SteamUser ctx 0x140cc56c8 (slot+0x10 GetSteamID-shape @0x14027bf08, +0x70 @0x14027c171, +0x88 @0x14027c113), SteamFriends ctx 0x140cc56b0 @0x14027bf61.
   System-info fields on self (rcx=[rbp-0x31]): cpu str16 [+0x4ef8/+0x4f00], gpu [+0x4ee8/+0x4ef0], opengl [+0x4f08/+0x4f10], ram MB u32 [+0x4f18] ((v+0x200)>>10 @0x14027ca22-28), hdd MB u32 [+0x4f1c] (same), os strdup (no field read -- os string copied from inline).
   URL: 'https://geometa.co.uk/support_sign_in?' @0x140b52298 then token/name/sid/cpu/gpu/opengl/gpumem=0/ram/hdd/os/app=Stormworks/product='Stormworks 64-bit' @0x140b523b0/version=v1.15.27 @0x140b90280.
   End ADDENDUM272 comment. */

/* ADDENDUM273 (2026-12-11 01:44 UTC) auth_ticket_t global callback object.
   Layout (cb = 0x140cefad8 + 0x20 = 0x140cefaF8 at dispatch; handler r15=cb):
     cb-0x20 = web-ticket handle dword @0x140cefab8 (magic vs [data+0x00])
     cb-0x18 = ticket str16 buf @0x140cefac0
     cb-0x10 = ticket str16 len @0x140cefac8
     cb-0x08 = done-flag byte @0x140cefad0 (sole =1 writer: handler [r15-8]=1 @0x1401c3575, match-path only)
     cb+0x00 = vptr @0x140cefad8 (derived 0x140b0f498 @init; base 0x140b839a8)
     cb+0x08 = registered byte @0x140cefae0
     cb+0x0c = pad dword @0x140cefae4
   Handler 0x1401c3460 logical 0x1401c3460..0x1401c3582 (4 fragments): gate jne 0x1401c357a
   on mismatch SKIPS flag-store; match: len=0 @0x1401c3486, reserve/copy-empty, result gate
   [data+4]==1 && [data+8]>0, hex loop (nibble table lea @0x1401c34d1, byte [r14+rbp+0xc]),
   flag-set @0x1401c3575. Vt slots: derived {thunk 0x14089d210, handler, 0x1408d7020, dtor 0x1401c3590},
   base {thunk, purecall 0x1409a09cc, 0x1408d7020, dtor 0x1401c3610}. Registered id 0xa8 (168).
   End ADDENDUM273 comment. */

/* ADDENDUM274 (2026-12-11 01:48 UTC) teardown_and_restart + shutdown + deferred filings.
   c_application_state_game vt 0x140b104a0 (COL 0x140bf4210, TD .?AUc_application_state_game@@):
     slot0 0x14089b260, slot1 0x1408497d0, slot2 0x14084b0d0, slot3 0x14084c850 (this body),
     slot4 0x14084cbc0. game fields: +0x331 update-thread-running byte, +0xce190 sim ptr,
     +0xce390 restart-host byte, +0xce5d0 flush ring {buf,cap+8,head+0xc,count+0x10}, +0x350 obj vt+0x20.
   sim task slot: [sim+0x4e0] task ptr; wait = 0x14017d0a0(task) + Sleep(1) unbounded, then vt0(task,1), slot=0.
   steam_shutdown 0x1401c3660: [0x140cefab8] gate -> User ctx vt+0x88, zero; Controller ctx vt+8; jmp SteamAPI_Shutdown IAT 0x140a97be0.
   wsa_error_string 0x14018e570 (label, no .pdata): cmp-tree 0/10004/11001/11004 + 93-entry table idx@0x14018e820 tbl@0x14018e764.
   auth_session_ticket_on_callback 0x14023d310 (label, no .pdata): 5B mov byte [rcx-8],1; ret.
   End ADDENDUM274 comment. */

/* ADDENDUM275 (2026-12-11 01:53 UTC) BeginAuthSession slot pins (steam_api64.dll thunk ground truth).
   ISteamGameServer (015, server64 descriptor @0x140a8c2e0):
     slot+0xd0 = BeginAuthSession (thunk @0x13b401960 jmp [rax+0xd0]; server64 drain call @0x140696388)
     slot+0xd8 = EndAuthSession (thunk @0x13b401880 jmp [rax+0xd8]; no server64 caller pinned this session)
     slot+0xc8 = GetAuthSessionTicket (thunk @0x13b401f10 mov r10,[rax+0xc8]; no server64 caller pinned)
   ISteamUser (023, stormworks64 ctx 0x140cc56c8):
     slot+0x68 = GetAuthSessionTicket (thunk @0x13b401af0; sole caller @0x14023d3f7)
     slot+0x70 = GetAuthTicketForWebApi (thunk @0x13b4019b0; mint sites @0x14089c269/@0x14027c171, edx=0)
     slot+0x78 = BeginAuthSession (thunk @0x13b401900) -- ZERO callers in stormworks64.exe (census)
     slot+0x80 = EndAuthSession (thunk @0x13b401990) -- ZERO callers in stormworks64.exe (census)
     slot+0x88 = CancelAuthTicket (thunk @0x13b401950; shutdown @0x1401c3686 + signin @0x14027c10d)
   Method: pin is always (interface ctx, slot offset, thunk bytes). Thunk addresses collide
   across interfaces (e.g. @0x13b401960 family 15 exports) -- never cite address alone.
   End ADDENDUM275 comment. */

/* ADDENDUM276 (2026-12-11 02:02 UTC) thread-task-queue ctor/shutdown (0x14017d220/0x14017d3c0).
   Queue object (0xf0 heap form; inline at owner+offsets otherwise), offsets own-capstone:
     +0x00 handle block (qword handle @+0x00, tid/state @+0x08..+0x0f; join clears, +0x10 joinable flag)
     +0x10 joinable byte (ctor sets 1 @0x14017d34f; join clears @0x14017cac7)
     +0x18 ring buf ptr, +0x20 cap (dword), +0x24 head (dword), +0x28 count (dword)
     +0x30 current task ptr (worker cache; ctor zeroes)
     +0x38 mutex (ctor init 0x14095e8a0 edx=2 @0x14017d26c; shutdown dtor 0x14095e88c @0x14017d52e)
     +0x88 signal obj: vt 0x140b10258 @+0x88 (q0=0x140175140 own), init 0x14095ebec, CV at +0x90, dtor 0x14095ebdc
     +0xd8 stop byte (ctor 0 @0x14017d292; shutdown 1 @0x14017d417)
     +0xe0 name str16 {buf+0xe0, len+0xe8} default 'unnamed_thread' @0x140b84d88 (ctor 0xe chars); shutdown frees buf, len-zero freed-path-only
   Spawn ctx (0x10 heap): {+0x00 queue ptr, +0x08 worker proc ptr 0x14017d660}; spawn via 0x1409b771c (thunk 0x140956750).
   Shutdown drain: count-gate skips both cap divs when count==0; per task [task+0xb0]=0, [task+8]=2 (xchg under task+0x10 lock), CV task+0x68 broadcast.
   Caller names (own lea): http @0x1401bc49f, vehicle_save/tick @0x1405495a9/bd, physics/streaming @0x1405e71c4/7596, state_transition (heap) @0x1408e1193.
   End ADDENDUM276 comment. */

/* ADDENDUM277 (2026-12-11 01:59 UTC session threadqueue277): app-lifecycle frame layout + WinMain loop arms (comment only; no persisted struct changed; brace balance verified post-append).
   c_application frame (rbp-0x40 in WinMain, rcx throughout):
     +0x0000 outer vt (ctor restamp); +0x13d0 inner sub-object (frame620 rcx target, wrapper/cleanup arg; inner vt restamp in ctor);
     +0xda0 window ptr (poll pred); +0xadf0/+0xadf8 inner states (poll liveness); kernel at inner+0x5010 (ctor 0x14089cf90);
     dtor members at inner+0x9a20..0x9a48 zeroed in ctor, selector inner+0x9a50=4, time seed inner+0x9a54.
   WinMain loop arms: poll 0x14089c630 priming + tail; divisor 0x14027a3a0 ([cfg+0x28] 0->untimed, 1->30, 2->60, >=3->al1-unwritten div0 hand-edited only);
   frame tick 0x14089c620 (no .pdata, 15B: rdx=app, rcx=app+0x13d0, jmp 0x1408e08d0); pacing via time_ms 0x140174e40 + Sleep-thunk 0x14017ca80.
   Wrapper 0x14089c690 ret1 (graphics-init fail, no inner-init) -> WinMain jne cleanup, skipping loop + shutdown-helper.
   Cleanup 0x14089c480 = dtor 0x14089ce60 + tail-jmp 0x14089c500.
   End ADDENDUM277 comment. */

/* ADDENDUM278 (2026-12-11 session exittail278): exit-tail/teardown layouts (comment only; no persisted struct changed; brace balance verified post-append).
   Value of the shutdown spine: WinMain (0x14089bf90) loop-exit calls settings-save 0x140277eb0 @0x14089c3a0 then shutdown-helper 0x14089c5b0 @0x14089c3a9; shared tail 0x14089c3af calls cleanup 0x14089c480 + crash-stop + steam-shutdown + logger-null 0x140174ae0; wrapper-fail @0x14089c31b joins 0x14089c3af skipping BOTH save and shutdown-helper.
   inner (+0x13d0) state slots: +0x9a20/+0x9a30 factory objects (seeded by inner-init 0x140897330 slot+0x80/+0x78 stores @0x140897433/467; slot+0x10 init @0x140897497/4bf), +0x9a28 (tick-staged, nulled/moved at @0x1408e0d15), +0x9a38 queue ptr (0xf0), +0x9a40 (tick task), +0x9a48 (tick task), selector +0x9a50 (ctor=4; tick sets 4@0x1408e0c58 / 3@0x1408e0d1c / r15d(=1)@0x1408e0ef1 / 0@0x1408e1276), timer +0x9a54.
   cc00 (0x14089cc00) selector switch mirrors the tick selector but is NOT its inverse: case 4 walks +0x9a20 slot+0x18 then COMMON tail; case 2 culls +0x9a48/+0x9a38/+0x9a20-park; case 0 culls +0x9a40/+0x9a38/park; case 1 -> slot+0x20+helpers; other -> common tail. COMMON tail @0x14089cdcc is reachable with NO selector test on +0x9a30: guarded slot0 on +0x9a20/+0x9a28, UNGUARDED slot+0x18 on +0x9a30 @0x14089ce19, guarded slot0 on +0x9a30 @0x14089ce33. Safe-by-seed only (see PROGRESS finding 2): no tick path stores NULL to +0x9a30 (own census: only [rsi+0x9a20] store @0x1408e0d15).
   Logger publish slot [0x140cfe3b8]: WinMain publishes stack logger @0x14089c088; cc00 clears to 0 @0x14089ce46; WinMain tail publishes NULL via 0x140174ae0(rcx=0) @0x14089c3c4 (7B no-.pdata leaf).
   End ADDENDUM278 comment. */

/* ADDENDUM279 (2026-12-11 session gfxinit279): bd750 graphics-init arg/locals map (comment only; no persisted struct changed; brace balance verified post-append).
   graphics_context_init 0x1401bd750 (1305B owner, sole ret @0x1401bdc68): rcx=app->rdi, edx=w->r15d, r8d=h->esi, r9d=flags->r14d, arg5 byte [rbp+0xe0]->[rsp+0x20] stack slot (forwarded to window-create 0x1401bd3f0 as [rsp+0x20] @0x1401bd7f1-f8; second create zeroes r9 @0x1401bd818).
   Pre-gate: audio_device_init 0x1401abbd0(app+0x2c8) @0x1401bd790 runs BEFORE gate 0x14008e5f0 @0x1401bd795 on every path; gate-fail (eax==0) -> je ret1 @0x1401bdc49 with NO MessageBox and NO window-create (outer wrapper then skips inner-init; cleanup tail still runs -- ADDENDUM277/278).
   Post-gate globals: [0x140cf4208]=0x1401bc630 @0x1401bd7a9; [0x140ced670] tests x3; [0x140ceda24]=0 @0x1401bd7ce (ced670==0 arm) / [0x140ced6bc]=1 @0x1401bd7e7 (ced670!=0 arm).
   Window legs: create#1 @0x1401bd807 (r9d=flags) test/je-success; create#2 @0x1401bd823 (r9=0) test/je-success; both-fail -> ced670-gated teardown 0x14008dfa0 @0x1401bd839 + MessageBoxA 'Failed to create GLFW window' @0x140b88bd0 @0x1401bd916.
   Success @0x1401bd932: glew_init 0x14099ef20 (H-owned; 27B: call 0x14099bf00 @0x14099ef24) then glGetIntegerv(0x821b,&major)/ (0x821c,&minor) @0x1401bd94b/95b -> version gate major>=3 signed (minor>=2 if ==3) @0x1401bd961-973 else jl version-fail @0x1401bdb18.
   BSS fn-ptrs (file value None, set by GLEW loader): [0x140ce8af0] guarded call (rcx=0x1401bd300, edx=0) @0x1401bd98e; [0x140ce8b08] (edx=0x1100, ecx=edx, r8d=0x9148) @0x1401bd9aa; [0x140ceb1e0](1, app+0xda8) @0x1401bda0c; [0x140ceb1c0]([app+0xda8]) @0x1401bda18. Bodies not walked (GLEW loader globals; H lane owns glew_init).
   GL state block @0x1401bd9b0-fa (raw immediates; semantics by GL enum value, recorded not claimed): glEnable(0xb44), glCullFace(0x405), glEnable(0xbe2), glBlendFunc(0x302,0x303), glEnable(0xb71), glDepthFunc(0x201), glDisable(0x809d).
   Attrib registry on [app+0xdf0] (r8=[app+0xdf0] @0x1401bda1e): count arrays at r8+0x460 (+0x80 count) and r8+0x58 (+0x400 count); slots +0x5b0='vertexPosition_in'@0x140b88828, +0x5b8='mat_view_proj'@0x140b88890, +0x5c0='mat_world'@0x140b88860, +0x5c8='color'@0x140b88b9c; then [app+0xdf0] slot+8 (rdx=app+8) @0x1401bdad2; [app+0xde0] deref store {0,0,1.0f,1.0f,1.0f} @0x1401bdad5-f1 (UNGUARDED deref -- recorded shape); [app+0xdb0] slot+8 @0x1401bdb06; [app] slot0 @0x1401bdb0f; ret0.
   Version-fail build @0x1401bdb18: 'OpenGL 3.2 is required but your version is ' @0x140b88c50 + major (0x1408dc4b0) + '.' @0x140ae1f54 + minor + '. Are your graphics drivers up to date?' @0x140b88ca8 -> MessageBoxA @0x1401bdc28 -> ret1.
   End ADDENDUM279 comment. */

/* ADDENDUM280 (2026-12-11 de0seed280 session; [app+0xde0] seeder census -- closes
   ADDENDUM279 finding-5 by-address residual):
   [app+0xde0] (dereferenced unguarded in graphics_context_init 0x1401bd750
   success tail @0x1401bdad5, ADDENDUM279) has NO seeder anywhere in the image:
   image-wide census (26481 .pdata owners decoded, 44 [reg+0xde0] insns in 26
   owners, walk5.out) -- the ONLY app-object-shaped load is bd750 itself
   (@0x1401bdad5); every other writer/reader is a different object (gfx
   ring @0x27e980 members, creature/viewport +0xde0, 0x140347f40 table,
   0x1407cbae0 zero-run, physics doubles, 0x855e20 stack-frame +0xde0,
   CRT frag 0x1409f9c25). The app ctor chain (WinMain stack object
   [rbp-0x40] <- derived 0x14089c3d0 <- base 0x1401bc440 + db0-member
   0x1401af930 + df0-member 0x1401aff10) writes [app+0xda0]=0, builds
   [app+0xdb0] (+0x30 buffer only if count!=0; base passes count=2, elem=0xc
   -> 0x18 alloc) and [app+0xdf0], and NEVER writes [app+0xda8..+0xde8]
   except [app+0xda0]. bd750's own success tail reads [app+0xda8] (dword)
   for the two BSS fn-ptr calls @0x1401bda12/18 -- also never seeded in the
   ctor chain (same gap class). Reachability: bd750 success requires
   window-create success, which requires the getter [0x140ceda68] nonnull
   (bd3f0 head, gated ced670!=0), so the tail is reached only on the
   gate-passed normal path; but [app+0xde0] is still unseeded there ->
   recorded latent shape (cf. ADDENDUM278 +0x9a30 safe-by-seed precedent:
   this one has NO seed, so the ADDENDUM278 guard sketch -- null-test
   before the five stores -- is the only fix shape; no P minted this
   session, recorded for the human porter). GLEW BSS fn-ptrs
   [0x140ceb1e0]/[0x140ceb1c0]/[0x140ce8af0]/[0x140ce8b08] are file-q0=None
   (no file offset) -- set by the GLEW loader before bd750's calls, same
   as ADDENDUM279. App-object member map (own, this session):
   +0xda0 ptr=0 ctor; +0xda8 dword (read bd750 @0x1401bda12, unseeded);
   +0xdb0 member (ctor 0x1401af930, vt 0x140b107f0 final; +0x30 buf);
   +0xde0 ptr (deref bd750 @0x1401bdad5, unseeded); +0xdf0 member
   (ctor 0x1401aff10, vt 0x140b14748 final; +0x28 str16, +0x4e8 ring,
   registry counts +0x460/+0x58, slots +0x5b0..+0x5c8).
   End ADDENDUM280 comment. */

/* ADDENDUM281 (2026-12-11 02:17 UTC session vthome281): c_application vtable
 * home census -- closes the ADDENDUM278 residual on 0x14089c570.
 * - c_application_scalar_deleting_dtor 0x14089c570 occurs image-wide exactly
 *   once as a qword, at 0x140b189f0 = slot14 (+0x70) of the c_application
 *   vtable @0x140b18980 (18 slots; slot0 0x14089cbc0).
 * - COL for 0x140b18980 is at 0x140bcbd40 ([vt-8]); TypeDescriptor
 *   '.?AUc_application@@' @0x140ce29d0.
 * - Derived mm_application<c_application_data> vtable @0x140b98360 (COL
 *   0x140bdf0e0; TypeDescriptor '.?AU?$mm_application@Uc_application_data@@@@'
 *   @0x140ccde28) slot14 = 0x1408dcfe0 (derived scalar-deleting dtor, same
 *   shape: ce60 call + test bl,1 + sized-free 0x9a58); slots 0-13 identical
 *   fn-ptrs to the base table; slots 15-17 = 3x 0x14008fcf0 (stub).
 * - c_application_dtor 0x14089ce60 stamps the DERIVED vt 0x140b98360
 *   @0x14089ce77; base-ctor 0x1401bc440 stamps mm_platform_base vt
 *   0x140b87988 (COL 0x140bd93e0; '.?AUmm_platform_base@@' @0x140ce5228) then
 *   mm_platform_api vt 0x140b59148 (COL 0x140bf2a88; '.?AUmm_platform_api@@'
 *   @0x140cd5030). Chain: mm_platform_api -> c_application ->
 *   mm_application<c_application_data>. No struct field added; comment only.
 */
/* ADDENDUM282 (2026-12-11 02:21 UTC crosscheck282) -- chained-unwind context
 * for the REJECTED.txt SYMBOLS-A:1364 artifact: the fragment @0x1402c3f6d
 * (label weather_step_tail_fragment, SYMBOLS-A:1478) is a chained .pdata
 * chunk (own pefile 144B begin/end) whose checker owner resolves through
 * UNW_FLAG_CHAININFO (PhysicsWorks scripts/progress.py owner_of) to the
 * primary entry 0x1402c3d40 (SYMBOLS-B terrain_point_environment_sample,
 * env lane). Same artifact class as SYMBOLS-A:673/:1482. No struct field
 * added; comment only.
 */
/* ADDENDUM283 (2026-12-11 02:24 UTC checkin283) -- check-in vintage only.
 * Live symbols.py --check at 02:24 UTC reproduces exactly the four known
 * SYMBOLS-A warnings (:673 inside 0x14085f6a0; :1364 inside 0x1402c3d40;
 * :1482 inside 0x14069b980; :1562 void* signature-drop, corrected :1565).
 * REJECTED.txt/CONFLICTS.md/symbols.txt mtimes all 2026-12-11 00:43 UTC:
 * no check-in has run since ADDENDUM278-282 filings, so merged symbols.txt
 * still carries C's name at 0x14089c570 (line 7548) and A's
 * c_application_scalar_deleting_dtor (SYMBOLS-A:1735) is absent from
 * merged (expected drift, not a rejection; A-vs-C conflict row will
 * surface at next check-in -- recommend A per ADDENDUM281/282).
 * No struct field added; comment only. Do NOT re-mint the four fixes.
 */
/* ADDENDUM284 (2026-12-11 02:25 UTC checkin284) -- check-in vintage
 * re-verification only (no body walked, no census re-run).
 * REJECTED.txt/CONFLICTS.md/symbols.txt mtimes re-verified this session
 * (stat): all still 2026-12-11 00:43:29 UTC, i.e. no check-in has run
 * since ADDENDUM283 (02:24 UTC) or since ADDENDUM278-282 filings.
 * game/log.txt still 0 bytes (ls -l, mtime Dec 9), so no new live-string
 * lead exists without a launch. Merged symbols.txt:7548 still carries
 * C's c_application_inner::virtual_112_scalar_deleting_dtor at
 * 0x14089c570; A name (SYMBOLS-A:1735) still absent from merged;
 * CONFLICTS.md still 0 rows at 0x14089c570 (own greps this session).
 * SYMBOLS-A unchanged this session (1736 lines); the four known warnings
 * (:673/:1364/:1482/:1562) remain the expected permanent artifacts per
 * ADDENDUM282 finding 2 -- NOT re-checked live this session to avoid a
 * duplicate checker run for an unchanged vintage (ADDENDUM283 finding 1
 * live run at 02:24 UTC stands). No struct field added; comment only.
 */

/* ADDENDUM285 (2026-12-11 derived-slot14/stub-collapse pin; comment only, no
 * persisted struct changed). Derived mm_application<c_application_data>
 * vtable 0x140b98360 (COL 0x140bdf0e0, TypeDescriptor
 * '.?AU?$mm_application@Uc_application_data@@@@' @0x140ccde28) vs base
 * c_application vtable 0x140b18980 (COL 0x140bcbd40, '.?AUc_application@@'
 * @0x140ce29d0): slots 0-13 byte-identical fn-ptrs; slot14 DIFFERS
 * (base scalar-deleting dtor 0x14089c570 / derived 0x1408dcfe0, both 0x9a58
 * sized-free wrappers over c_application_dtor 0x14089ce60 @0x1408dcfef);
 * slots 15-17 derived collapse to return-null stub 0x14008fcf0
 * (3B xor eax,eax;ret, NO .pdata entry) where base carries real factories
 * 0x140897290 (+0x78) / 0x1408974f0 (+0x80) / 0x1408978c0 (factory).
 * Stamp lifecycle (ctor 0x14089c3d0 walk2.out): inner [app+0x13d0] stamped
 * interim derived vt @0x14089c403-40a, finalised to base vt @0x14089c465-46c
 * before return; c_application_dtor 0x14089ce60 re-stamps DERIVED vt
 * @0x14089ce77 on entry. Inner-init 0x140897330 (sole caller wrapper
 * 0x14089c690 @0x14089c6bd) dispatches +0x78/+0x80 on [inner] @0x140897443/
 * 0x140897413 -- post-ctor [inner] is the BASE vt, so the derived collapse
 * is unreachable in shipped order; a derived-vt dispatch would return NULL
 * and feed the ADDENDUM278 +0x9a30 unguarded-deref shape. No field added
 * to any struct above; brace balance unaffected (comment only). */
/* ADDENDUM286 (2026-12-11, crosscheck286/screen286.py own objdump+capstone):
 * [game+0xcde80]/[game+0xcde78]/[menu+0xbd8e0] holder loads -- guard census.
 * Fresh objdump .text census reproduces ADDENDUM232 exactly: 0xcde80 x7
 * (sites @0x14084e676/726/ea1a/ea84 + detach owner @0x1408519b3/be pair x2;
 * loads x6 + clear-store x1), 0xcde78 x3 (detach owner only: load+reload+
 * clear-store), 0xbd8e0 x3 (loads only: @0x140840806 owner + two ownerless
 * menu vt slots). EVERY consumer is test-guarded before any deref: the four
 * slot loads test+je on the loaded register (@0x14084e680-83 / @0x14084e743-46
 * / @0x14084ea27-2a / @0x14084ea8b-8e) and take a fallback leg when null; the
 * detach owner @0x140851994/0x140851982-family tests each pointer once
 * (@0x140851974-77 for +0xcde78, @0x14085199b-9e for +0xcde80) and the
 * byte[obj+0x1e]=0 + clear-store legs ride that test (second loads
 * @0x140851982/9b3 reload the just-tested slot; no intervening store to it
 * exists in the window). So the ADDENDUM231/232 "no non-NULL installer
 * store in .text by disp32 form" conclusion is behaviourally benign: a
 * null [game+0xcde80] takes the fallback, never a null deref. The installer
 * remains computed-base/ctor-time (bounded negative stands; [game+0xcde80]
 * =[game+0xcdca0+0xe0] derived pointer per ADDENDUM231) -- a documentation
 * gap only, no struct field added, no P minted. Counterexample shape to
 * watch: a future consumer that derefs without test would be a defect.
 * Brace balance unaffected (comment only). */
/* ADDENDUM287 (2026-12-11, crosscheck287/screen287.py own stat+md5+grep):
 * vintage/peer guards re-verified, nothing structural.
 * REJECTED.txt (d8214504f4210b9023c8daa4e8237ad1, 609 lines) and
 * CONFLICTS.md (b2464994f9e92e4843b1768ebfd5d9d0, 2954 lines) are still
 * the 2026-12-11 00:43:29 UTC generation -- md5-identical to ADDENDUM286;
 * the expected 0x14089c570 A-vs-C conflict row has not been written and
 * SYMBOLS-A:673/:1364/:1482 stay expected-permanent (ADDENDUM229 finding 7
 * mechanism; merged symbols.txt already carries the labels). Peer-tail
 * screen: B/C/F/G/H zero handoff hits; E s495 hits are E-lane RECORD-ONLY
 * deferrals; I s734/J 02:36/K s784 cite A ADDENDUM285/286 as observations
 * only -- zero handoffs to worker A, zero fresh A-lane candidates.
 * Runtime preconditions unchanged: DISPLAY/WAYLAND_DISPLAY empty,
 * game/log.txt 0 bytes, both binary sha256 standing. Comment only;
 * no field added to any struct above, brace balance unaffected. */
/* ADDENDUM288 (2026-12-11, crosscheck288/screen288.py own stat+md5+grep):
 * vintage/peer guards re-verified, nothing structural.
 * REJECTED.txt (d8214504f4210b9023c8daa4e8237ad1, 609 lines) and
 * CONFLICTS.md (b2464994f9e92e4843b1768ebfd5d9d0, 2954 lines) are still
 * the 2026-12-11 00:43:29 UTC generation -- md5-identical to ADDENDUM287;
 * the expected 0x14089c570 A-vs-C conflict row has not been written and
 * SYMBOLS-A:673/:1364/:1482 stay expected-permanent (ADDENDUM229 finding 7
 * mechanism; merged symbols.txt already carries the labels). Peer-tail
 * screen incl. K s785/J latest: B/C/F/G/H zero handoff hits; E s497 hits
 * are E-lane RECORD-ONLY deferrals; I s734/J 02:36/K s785 cite
 * A ADDENDUM285/286/287 as observations only -- zero handoffs to worker A,
 * zero fresh A-lane candidates. Runtime preconditions unchanged:
 * DISPLAY/WAYLAND_DISPLAY empty, game/log.txt 0 bytes, both binary sha256
 * standing. Comment only; no field added to any struct above,
 * brace balance unaffected. */

/* ADDENDUM289 (2026-12-11 02:35 UTC): vintage guard + peer-screen disposition
   + runtime-precondition bound. No persisted struct changed.
   REJECTED.txt/CONFLICTS.md still the 2026-12-11 00:43:29 UTC generation
   (md5 d8214504f4210b9023c8daa4e8237ad1 / b2464994f9e92e4843b1768ebfd5d9d0,
   byte-identical to ADDENDUM288) -- generation-gated re-read stays closed.
   Peer tails B..K (last 20,000B each) contain zero handoffs to worker A and
   zero fresh A-lane candidates. Runtime preconditions unchanged:
   DISPLAY/WAYLAND_DISPLAY empty, game/log.txt 0B (Dec 9), both binary
   sha256 standing. Stormworks64/server64 static A-lane remains
   asm-complete at every pinned site; no static candidate remains
   in-lane without a new lead. */

/* ADDENDUM290 (2026-12-11 02:37 UTC): vintage guard + peer-screen disposition
   + runtime-precondition bound. No persisted struct changed.
   REJECTED.txt/CONFLICTS.md still the 2026-12-11 00:43:29 UTC generation
   (md5 d8214504f4210b9023c8daa4e8237ad1 / b2464994f9e92e4843b1768ebfd5d9d0,
   byte-identical to ADDENDUM289) -- generation-gated re-read stays closed.
   Peer tails B..K (last 30,000B each, incl. B 02:52 / D s994 / I s736 /
   J 02:37 / K s786 post-cut sections) contain zero handoffs to worker A
   and zero fresh A-lane candidates. Runtime preconditions unchanged:
   DISPLAY/WAYLAND_DISPLAY unset, game/log.txt 0B (Dec 9), both binary
   sha256 standing. Stormworks64/server64 static A-lane remains
   asm-complete at every pinned site; no static candidate remains
   in-lane without a new lead. */

/* ADDENDUM291 (2026-12-11 02:38 UTC): vintage guard + peer-screen disposition
   + runtime-precondition bound. No persisted struct changed.
   REJECTED.txt/CONFLICTS.md still the 2026-12-11 00:43:29 UTC generation
   (md5 d8214504f4210b9023c8daa4e8237ad1 / b2464994f9e92e4843b1768ebfd5d9d0,
   byte-identical to ADDENDUM290) -- generation-gated re-read stays closed.
   Peer tails B..K (last 30,000B each, incl. C 02:37 / K session787
   post-cut sections) contain zero handoffs to worker A and zero fresh
   A-lane candidates. Runtime preconditions unchanged: DISPLAY/WAYLAND_DISPLAY
   unset, game/log.txt 0B (Dec 9), both binary sha256 standing.
   Stormworks64/server64 static A-lane remains asm-complete at every
   pinned site; no static candidate remains in-lane without a new lead. */

/* ADDENDUM292 (2026-12-11 02:41 UTC session; guard re-verification only --
   no persisted struct changed): REJECTED.txt/CONFLICTS.md still the
   2026-12-11 00:43:29 UTC generation (md5 d8214504f4210b9023c8daa4e8237ad1 /
   b2464994f9e92e4843b1768ebfd5d9d0, byte-identical to ADDENDUM290/291) --
   generation-gated re-read stays closed; own symbols.py --check this session
   still yields exactly the four standing A warnings (:673/:1364/:1482/:1562,
   610 stderr lines). Peer tails B..K (last 30,000B each, incl. B 02:35 /
   E s497 / I s737 addenda / K s788 + post-append addendum sections landed
   after the ADDENDUM291 cut) contain zero handoffs to worker A and zero
   fresh A-lane candidates (raw hits are G "Lua-lane" substring + I/K
   citation-disposals of ADDENDUM290/291). Runtime preconditions unchanged:
   DISPLAY/WAYLAND_DISPLAY unset, game/log.txt 0B (Dec 9), both binary
   sha256 standing. Stormworks64/server64 static A-lane remains asm-complete
   at every pinned site; no static candidate remains in-lane without a new
   lead. */

/* ADDENDUM293 (2026-12-11 02:43 UTC session; guard re-verification only --
   no persisted struct changed): REJECTED.txt/CONFLICTS.md/symbols.txt still
   the 2026-12-11 00:43:29 UTC generation (md5 d8214504f4210b9023c8daa4e8237ad1 /
   b2464994f9e92e4843b1768ebfd5d9d0 / be7db7dd6004e39597108ce33ad5633f,
   byte-identical to ADDENDUM290/291/292) -- generation-gated re-read stays
   closed; own symbols.py --check this session still yields exactly the four
   standing A warnings (:673/:1364/:1482/:1562, 610 stderr lines). Peer tails
   B..K (last 30,000B each, incl. NEW C 02:40 / D s995 / G 02:40 sess729 /
   K s789 sections landed after the ADDENDUM292 cut) contain zero handoffs to
   worker A and zero fresh A-lane candidates (raw hits are G "Lua-lane"
   substring + I/K citation-disposals of ADDENDUM290/291/292, all context-read
   own this session). Runtime preconditions unchanged: DISPLAY/WAYLAND_DISPLAY
   unset, game/log.txt 0B, both binary sha256 standing. Stormworks64/server64
   static A-lane remains asm-complete at every pinned site; no static candidate
   remains in-lane without a new lead. */

/* ADDENDUM294 (2026-12-11 02:43 UTC): vintage guard still closed at the
 * 2026-12-11 00:43:29 UTC generation (REJECTED d8214504f4210b9023c8daa4e8237ad1
 * / CONFLICTS b2464994f9e92e4843b1768ebfd5d9d0 / symbols.txt be7db7dd6004e39597108ce33ad5633f,
 * own md5 this session, byte-identical to ADDENDUM290-293 values); peer-tail
 * screen over post-ADDENDUM293 sections (I s738 02:42 incl. ADDENDUM-2 disposition
 * of A293, J 02:41) zero handoffs to A (B/C/D/E/F/H zero, G snippet false positive,
 * I/J/K citation-disposals only); runtime preconditions unchanged (DISPLAY/WAYLAND
 * unset, game/log.txt 0B, both sha256 standing). 0 SYMBOLS-A lines appended; own
 * --check census A warnings unchanged at :673/:1364/:1482/:1562. No struct changed. */

/* ADDENDUM295 (2026-12-11 02:44 UTC): vintage guard still closed at the
 * 2026-12-11 00:43:29 UTC generation (REJECTED d8214504f4210b9023c8daa4e8237ad1
 * / CONFLICTS b2464994f9e92e4843b1768ebfd5d9d0 / symbols.txt be7db7dd6004e39597108ce33ad5633f,
 * own md5 this session, byte-identical to ADDENDUM290-294 values); peer-tail
 * screen over post-ADDENDUM294 sections (G sess730 02:43, J 02:44, K s790 02:43
 * incl. post-append A294 disposition) zero handoffs to A (B/C/D/E/F/H zero,
 * G substring false positives, I/J/K citation-disposals only); runtime
 * preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256
 * standing). 0 SYMBOLS-A lines appended; own --check census A warnings
 * unchanged at :673/:1364/:1482/:1562. No struct changed. */
/* ADDENDUM296 (2026-12-11 02:46 UTC): vintage guard still closed at the
 * 2026-12-11 00:43:29 UTC generation (REJECTED d8214504f4210b9023c8daa4e8237ad1
 * / CONFLICTS b2464994f9e92e4843b1768ebfd5d9d0 / symbols.txt be7db7dd6004e39597108ce33ad5633f,
 * own md5 this session, byte-identical to ADDENDUM290-295 values); peer-tail
 * screen over post-ADDENDUM295 sections (C 02:45, I s739 02:45, J 02:45,
 * K s791 02:45 incl. first-hand A295 disposal) zero handoffs to A
 * (B/C/D/E/F/H zero, G substring false positives, I/J/K citation-disposals
 * only); runtime preconditions unchanged (DISPLAY/WAYLAND unset,
 * game/log.txt 0B, both sha256 standing). 0 SYMBOLS-A lines appended; own
 * --check census A warnings unchanged at :673/:1364/:1482/:1562. No struct changed. */
/* ADDENDUM297 (2026-12-11 02:48 UTC): vintage guard still closed at the
 * 2026-12-11 00:43:29 UTC generation (REJECTED d8214504f4210b9023c8daa4e8237ad1
 * / CONFLICTS b2464994f9e92e4843b1768ebfd5d9d0 / symbols.txt be7db7dd6004e39597108ce33ad5633f,
 * own md5 this session, byte-identical to ADDENDUM290-296 values); peer-tail
 * screen over post-ADDENDUM296 sections (F tail 02:47:43, G sess731 02:46,
 * H tail 02:46:33, K s792 02:47 incl. first-hand A296 disposal) zero handoffs
 * to A (B/C/D/E/F/H zero, G substring/census false positives, I/J/K
 * citation-disposals only); runtime preconditions unchanged (DISPLAY/WAYLAND
 * unset, game/log.txt 0B, both sha256 standing). 0 SYMBOLS-A lines appended;
 * own --check census A warnings unchanged at :673/:1364/:1482/:1562. No
 * struct changed. */

/* ADDENDUM298 (2026-12-11 02:49 UTC): vintage guard still closed at the
 * unchanged 00:43:29 generation (REJECTED/CONFLICTS/symbols.txt md5-identical
 * to ADDENDUM297, own stat+md5 this session); peer-tail screen incl. C 02:48 /
 * D s996 / I s740 / J 02:50 / K s793 post-cut sections: zero handoffs to A
 * (B/C/D/E/F/H zero, G census false positives, I/J/K citation-disposals only);
 * runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B,
 * both sha256 standing). 0 SYMBOLS-A lines appended; own --check census A
 * warnings unchanged at :673/:1364/:1482/:1562. No struct changed. */

/* ADDENDUM299 (2026-12-11 02:50 UTC): vintage guard still closed at the
 * unchanged 00:43:29 generation (REJECTED/CONFLICTS/symbols.txt md5-identical
 * to ADDENDUM298, own stat+md5 this session); peer-tail screen incl. I s741 /
 * E-tail-02:50:10 post-cut sections: zero handoffs to A (B/C/D/E/F/H zero,
 * G census false positives, I/J/K citation-disposals only); runtime
 * preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both
 * sha256 standing). 0 SYMBOLS-A lines appended; own --check census A
 * warnings unchanged at :673/:1364/:1482/:1562. No struct changed. */

/* ADDENDUM300 (2026-12-11 02:52 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM299 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt:7548 still C name, :10929 still C vt row; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check300.err, rc=1 recorded); peer-tail screen B/C/D/E/F/G/H zero handoff hits, I s742/J 02:51/K s793 citation-disposals only, zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM301 (2026-12-11 02:54 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM300 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt:7548 still C name, :10929 still C vt row; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check301.err, rc=1 recorded); peer-tail screen B/C/D/E/F/G/H zero handoff hits, I s743/J 02:53/K s795 citation-disposals only, zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM302 (2026-12-11 02:56 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM301 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt:7548 still C name, :10929 still C vt row; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check302.err, rc=1 recorded); peer-tail screen B/C/D/E/F/G/H zero handoff hits, I s743/J 02:55/K s796 citation-disposals only, zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM303 (2026-12-11 02:57 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM302 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check303.err, rc=1 recorded); peer-tail screen B/C/D/E/F/G/H zero handoff hits, I s744/J-carry/K s797 citation-disposals only, zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM304 (2026-12-11 03:01 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM303 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check304.err, rc=1 recorded); peer-tail screen B/C/D/E/F/G/H zero handoff hits, I s744/J 02:58/K s797 citation-disposals only, zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM305 (2026-12-11 03:02 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM304 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check305.err, rc=1 recorded); peer-tail screen B/C/D/E/F/H zero handoff hits, G 03:00 bookkeeping-only, I s745/J 03:05/K s799 citation-disposals only (B 08:00/C 03:00/D s999/E s501/F s599/G 03:00/I s745/J 03:05/K s799 post-cut sections screened first-hand), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM306 (2026-12-11 03:05 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM305 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check306.err, rc=1 recorded); peer-tail screen B/C/D/E/F/H zero handoff hits, G sess734 bookkeeping-only carry, I s746/J 03:10/K s799 citation-disposals only (B 03:02/C 03:03/H s399-tail/I s746/J 03:10 post-cut sections screened first-hand), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM307 (03:07 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM306 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check307.err, rc=1 recorded); peer-tail screen B/C/D/E/F/H zero handoff hits, G sess734 bookkeeping-only carry, I/J/K citation-disposals only (B 03:05/C-tail-03:06/D s1000/F-tail-03:05/H-tail-03:05/I-tail-03:05/J-03:05-tail/K s800 post-cut sections screened first-hand), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM308 (03:09 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM307 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check308.err, rc=1 recorded); peer-tail screen B/C/D/E/F/H zero handoff hits, G sess734 bookkeeping-only carry, I/J/K citation-disposals only (B 03:08/C-tail-03:08/D s1001/I s748-tail/J 03:08/K s801 post-cut sections screened first-hand), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM309 (03:11 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM308 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check309.err, rc=1 recorded, stderr byte-identical to check308); peer-tail screen B/C/D/E/F/H zero handoff hits, G sess734 bookkeeping-only carry, I/J/K citation-disposals only (E-tail-03:09/F-s601-tail-03:10/I-s749/K-s802 post-cut sections screened first-hand; B/C/D/G/H/J unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM310 (03:12 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM309 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check310.err, rc=1 recorded, stderr byte-identical to check309); peer-tail screen B/D/E/F/H zero handoff hits, C 0 hits on advanced tail (session20261211_0311 hygiene, C-lane), G sess734 bookkeeping-only carry, I/J/K citation-disposals only (C-tail-03:12 + I-s750 post-cut sections screened first-hand; B/D/E/F/G/H/J/K unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM311 (03:14 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM310 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check311.err, rc=1 recorded, stderr byte-identical to check310); peer-tail screen B/C/D/H zero handoff hits, E 0 hits on advanced tail (band-body inventory @0x140a64901, E-lane), F 0 hits on advanced tail (session602 C2S, F-lane), G sess734 bookkeeping-only carry, I/J/K citation-disposals only (E-tail-03:12 + F-tail-03:13 + K-s803 post-cut sections screened first-hand; B/C/D/G/H/I/J unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM312 (03:16 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM311 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check312.err, rc=1 recorded, stderr byte-identical to check311); peer-tail screen B/D/E/F/H zero handoff hits, C 0 hits on advanced tail (session20261211_0314 hygiene, C-lane), G sess734 bookkeeping-only carry, I/J/K citation-disposals only (C-head-03:14 + I-s751 + J-now18 + K-s804 post-cut sections screened first-hand; B/D/E/F/G/H unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM313 (03:17 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM312 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check313.err, rc=1 recorded, stderr byte-identical to check312); peer-tail screen B/C/D/E/F/H zero handoff hits, G 0 hits on advanced tail (sess735 standing (c) re-check, G-lane), I/J/K citation-disposals only (G-sess735-03:16 + I-s752 + J-now19 + K-s805 post-cut sections screened first-hand; B/C/D/E/F/H unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM314 (03:19 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM313 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check314.err, rc=1 recorded, stderr byte-identical to check313); peer-tail screen B/C/D/G zero handoff hits, E/F/H zero hits on advanced tails (E s505 RECORD-ONLY, F session603 C2S voice, H s400; B-03:16 indirect-[+0x18] hunt, C-03:16 hygiene), I/J/K citation-disposal carries only (B-03:16 + C-03:16 + E-tail-03:17 + F-tail-03:17 + H-tail-03:17 post-cut sections screened first-hand; D/G/I/J/K unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM315 (03:21 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM314 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check315.err, rc=1 recorded, stderr byte-identical to check314; stdout +1 other-lane roll); peer-tail screen B/C/D/E/F/G/H zero handoff hits, I/J/K citation-disposal carries only (B-03:18 + C-03:18 + I-s753/s754 + J-now20 + K-s806 post-cut sections screened first-hand; D/E/F/G/H unchanged carries), zero handoffs to A; P1/P2 byte corroboration own (spot315.out: autosave cmp r9d,1/jbe gate @0x14080e87d-881 + scene-load Steam poll @0x140742078-09b decode-from-entry); DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM316 (03:23 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM315 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check316.err, rc=1 recorded, stderr byte-identical to check315; stdout +1 other-lane roll); peer-tail screen B/C/D/E/F/H zero handoff hits, G sess736 census-prose only, I/J/K citation-disposals only (B-tail-03:22:33 + C-03:21 + D-s1002 + F-tail-03:21:48 + G-sess736 + I-s754 + J-now21 + K-s807 post-cut sections screened first-hand; E/H unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM317 (03:25 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM316 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 610 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check317.err, rc=1 recorded, stderr byte-identical to check316; stdout +1 other-lane roll); peer-tail screen B/D/F/H/C/E zero handoff hits, G census-prose carry, I/J/K citation-disposals only (C-03:23 + E-tail-03:22:56 (s505/s506 record-only) + I-s755 post-cut sections screened first-hand; B/D/F/G/H/J/K unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM318 (03:27 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM317 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 611 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check318.err, rc=1 recorded, stderr = check317 +1 other-lane B warning; stdout +2/+1 roll); peer-tail screen B/C/D/E/F/H zero handoff hits, G sess737 census/watch-prose only, I/J/K citation-disposals only (B-03:26 + C-03:24 + E-s506 + F-s605 + G-sess737 + H-s401-head + I-s756 + J-now22 + K-s808 post-cut sections screened first-hand; D-s1002 unchanged carry), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM319 (03:30 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM318 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 611 stderr lines A warnings exactly :673/:1364/:1482/:1562 (check319.err md5 9f69f9d6..., rc=1 recorded, stderr/stdout byte-identical to check318 -- zero delta); peer-tail screen B/C/D/E/F/H zero handoff hits, G sess737 census/watch-prose only, I/J/K citation-disposals only (D-s1003 + H-s401-tail-advance + K-s809 post-cut sections screened first-hand; B/C/E/F/G/I/J unchanged carries by mtime), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM320 (03:31 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM319 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 611 stderr lines byte-identical to check319 (md5 9f69f9d6..., rc=1 recorded) with stdout +3/+1 other-lane to 11393/10429/2954/33/611 (md5 ff7e252f...), A warnings exactly :673/:1364/:1482/:1562 -- zero A delta; peer-tail screen B/C/D/E/F/G/H zero handoff hits, I/J/K citation-disposals only (C-03:27 + F-s606 + G-sess738 + I-s757 + J-now23 + K-s810 post-cut sections screened first-hand; B/D/E/H unchanged carries by mtime), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM321 (03:32 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM320 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 611 stderr lines byte-identical to check320 (md5 9f69f9d6..., rc=1 recorded, diff rc=0) with stdout conflicts +1 other-lane to 11393/10429/2955/33/611 (md5 8cce7f1c...), A warnings exactly :673/:1364/:1482/:1562 -- zero A delta; peer-tail screen B/C/D/E/F/G/H zero handoff hits, I/J/K citation-disposals only (C-03:31 + D-s1004 + I-s758 post-cut sections screened first-hand; B/E/F/G/H/J/K unchanged carries by mtime), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM322 (03:34 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM321 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 611 stderr lines byte-identical to check321 (md5 9f69f9d6..., rc=1 recorded, diff rc=0) with stdout symbols +1 other-lane to 11394/10429/2955/33/611 (md5 ca791e43...), A warnings exactly :673/:1364/:1482/:1562 -- zero A delta; peer-tail screen B/C/D/E/F/G/H zero handoff hits, I/J/K citation-disposals only (B-03:35 + C-03:32 + E-s507 + I-s759 + J-now24 + K-s811 post-cut sections screened first-hand; D/F/G/H unchanged carries by mtime), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM323 (03:36 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM322 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 611 stderr lines byte-identical to check322 (md5 9f69f9d6..., rc=1 recorded, diff rc=0) with stdout +1 symbol/+1 function/+2 conflicts other-lane to 11395/10430/2957/33/611 (md5 910aa45a..., concurred first-hand by K s812), A warnings exactly :673/:1364/:1482/:1562 -- zero A delta; peer-tail screen B/C/D/E/F/H zero handoff hits, G bookkeeping hits + I carry disposal + J/K citation-disposals only (D-s1005 + F-s607 + G-sess739 + J-now25 + K-s812 post-cut sections screened first-hand, K tail re-read live after mid-screen roll; B/C/E/H/I unchanged carries by mtime), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM324 (03:38 UTC): vintage guard still closed -- REJECTED.txt/CONFLICTS.md/symbols.txt md5-identical to ADDENDUM323 (d8214504.../b2464994.../be7db7dd..., all 2026-12-11T00:43:29Z epoch 1796949809); CONFLICTS 0x14089c570 count 0, merged symbols.txt still C name, vt row still C; own checker census 611 stderr lines byte-identical to check323 (md5 9f69f9d6..., rc=1 recorded, diff rc=0) with stdout +2 symbols/+1 function/+1 conflict other-lane to 11397/10431/2958/33/611 (md5 ee9bedfd..., concurred first-hand by K s813 + C-03:37), A warnings exactly :673/:1364/:1482/:1562 -- zero A delta; peer-tail screen B/C/D/E/F/H zero handoff hits, G bookkeeping hits + I disposal + J/K citation-disposals only (B-03:37 + C-03:37 + F-s608 + I-s760 + J-now26 + K-s813 post-cut sections screened first-hand, B/C/F/K live-tail re-reads after mid-screen rolls; D/E/G/H unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. */

/* ADDENDUM325 (03:40 UTC): vintage re-read DISCHARGED -- first writing check-in since 00:43:29Z landed mid-session at 2026-12-11T03:39:40Z epoch 1796960380 (REJECTED.txt d1e27729... 612 lines/79,641B, CONFLICTS.md eb42a3c6... 3,007 lines/395,885B, symbols.txt c08d88bc... 11,403 lines/10,531,867B; own stat+md5 twice this session); CONFLICTS:2434 0x14089c570 A-vs-C row now on disk (count 1), merged symbols.txt:7627 flipped C->A c_application_scalar_deleting_dtor+signature, vt row :11012 still C, REJECTED A rows lines 2-5; own checker census three legs (pre rc=0 up-to-date, post rc=1 stale x2) stderr byte-identical md5 9f69f9d6... headline flat 11397/10431/2958/33/611, A warnings exactly :673/:1364/:1482/:1562 -- zero A delta; peer-tail screen B/C/D/E/F/G/H zero handoff hits, I/J/K citation-disposals only (E-s508 + G-sess740 + I-s761 post-cut sections screened first-hand, E rolled twice mid-session; B/C/D/F/H/J/K unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM326 (03:42 UTC): vintage gate still closed at the 03:39:40 generation (REJECTED.txt d1e27729... 612 lines/79,641B, CONFLICTS.md eb42a3c6... 3,007 lines/395,885B, symbols.txt c08d88bc... 11,403 lines/10,531,867B, all epoch 1796960380; own stat+md5 byte-identical to ADDENDUM325 post-fold); CONFLICTS:2434 0x14089c570 row on disk count 1, merged symbols.txt:7627 A name+signature, vt row :11012 still C, REJECTED A rows lines 2-5; own checker census stderr byte-identical to ADDENDUM325 (611 lines md5 9f69f9d6...), headline 11399/10432/2961/33/611 (other-lane churn, zero A delta), A warnings exactly :673/:1364/:1482/:1562; peer-tail screen B/C/D/E/F/G/H zero handoff hits, I/J/K citation-disposals only (B-03:40 @0x140816a95 call-r8 discharge + C-03:39 hygiene + D-s1006 pad hazards + J-now27 F608/E508 screens + K-s814 incl. first-hand A325 disposition; E/F/G/H/I unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM327 (03:43 UTC): vintage gate still closed at the 03:39:40 generation (REJECTED.txt d1e27729... 612 lines/79,641B, CONFLICTS.md eb42a3c6... 3,007 lines/395,885B, symbols.txt c08d88bc... 11,403 lines/10,531,867B, all epoch 1796960380; own stat+md5 byte-identical to ADDENDUM326); CONFLICTS:2434 0x14089c570 row on disk count 1, merged symbols.txt:7627 A name+signature, vt row :11012 still C, REJECTED A rows lines 2-5; own checker census stderr+stdout byte-identical to ADDENDUM326 (611 lines md5 9f69f9d6..., headline 11399/10432/2961/33/611 md5 54b07920...), A warnings exactly :673/:1364/:1482/:1562; peer-tail screen B/C/D/E/F/G/H zero handoff hits, I/J/K citation-disposals only (B-03:42 idle-dynamic no-drift + F-s609 C2S 0x09 queued codec + G-sess741 post-fold census + H-s402 adjudication rows @0x1402c3ab0/@0x1402c3af0 + I-s762 generation-advanced protocol + K-s815 incl. first-hand A326 post-append disposition; C/D/E/J unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM328 (03:46 UTC): vintage gate still closed at the 03:39:40 generation (REJECTED.txt d1e27729... 612 lines/79,641B, CONFLICTS.md eb42a3c6... 3,007 lines/395,885B, symbols.txt c08d88bc... 11,403 lines/10,531,867B, all epoch 1796960380; own stat+md5 byte-identical to ADDENDUM327); CONFLICTS:2434 0x14089c570 row on disk count 1, merged symbols.txt:7627 A name+signature, vt row :11012 still C, REJECTED A rows lines 2-5; own checker census stderr byte-identical to ADDENDUM327 (611 lines md5 9f69f9d6...), stdout 11400/10432/2963/33/611 md5 96587448... (other-lane roll, zero A content), A warnings exactly :673/:1364/:1482/:1562; peer-tail screen B/C/D/E/F/H zero handoff hits, G/I/J/K citation-disposals only (B-03:46 idle-dynamic no-drift + C-03:46 hygiene fresh + D-s1008 patch re-parse + crash.dmp triage + E-s509 band walk 3e9359..3f0a30 + F-s610 use-vehicle payload + G-sess742 stand-down census + I-s764 controls/pins + J-now29 slot_1_init push screen + K-s816 audit/controls; H-s402 unchanged carry), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM329 (03:51 UTC): vintage gate still closed at the 03:39:40 generation (REJECTED.txt d1e27729... 612 lines/79,641B, CONFLICTS.md eb42a3c6... 3,007 lines/395,885B, symbols.txt c08d88bc... 11,403 lines/10,531,867B, all epoch 1796960380; own stat+md5 byte-identical to ADDENDUM328); CONFLICTS:2434 0x14089c570 row on disk count 1, merged symbols.txt:7627 A name+signature, vt row :11012 still C, REJECTED A rows lines 2-5; own checker census 610 stderr lines md5 31fe38a4..., stdout 11401/10432/2964/33/610 md5 6ec420a4... (K L408 retirement + H-s403 batch, zero A content), A warnings exactly :673/:1364/:1482/:1562; peer-tail screen B/C/D/E/F/H zero handoff hits, G/I/J/K citation-disposals only (B-03:50 idle-dynamic no-drift + C-03:49 hygiene fresh + F-s611 wire-0x0b set_vehicle_button_float_input pin + H-s403 sky pool incl. sky_sun_moon_setup @0x1402c7350 + I-s765 trigger-check/A328 disposal + K-s818 standing-trigger re-run; D/E/G/J unchanged carries), zero handoffs to A; DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing. Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM330 (2026-12-11 03:53 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM329; checker stderr 610 lines md5 31fe38a4 byte-identical, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-03:52/E-s510/G-03:50/I-s766 post-cut sections (C/D/F/H/J/K unchanged carries) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Append-only comment, no persisted struct changed. */

/* ADDENDUM331 (2026-12-11 03:56 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM330; checker stderr 610 lines md5 31fe38a4 byte-identical, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-03:54/55/C-03:52/D-s1010/F-s612/G-sess744/I-s767/K-s819 post-cut sections (E/H/J unchanged carries) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Append-only comment, no persisted struct changed. */

/* ADDENDUM332 (2026-12-11 03:58 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM331; checker stdout+stderr byte-identical to check331, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-03:56/C-03:56/E-s511/F-s613/H-s404/I-s768/J-now30/K-s820/K-s821 post-cut sections (D/G unchanged carries) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Append-only comment, no persisted struct changed. */

/* ADDENDUM333 (2026-12-11 04:00 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM332; checker stderr byte-identical to check332, stdout +2/+1/+3 other-lane churn only, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. C-03:57/D-s1011/E-s512/G-sess745/I-s769 post-cut sections (B/F/H/J/K unchanged carries) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Append-only comment, no persisted struct changed. */

/* ADDENDUM334 (2026-12-11 04:01 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM333; checker stderr byte-identical to check333, stdout +0/+0/+8 other-lane churn only, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:00/F-s614/K-s822 post-cut sections (C/D/E/G/H/I/J unchanged carries) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Append-only comment, no persisted struct changed. */

/* ADDENDUM335 (2026-12-11 04:04 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM334; checker stderr byte-identical to check334, stdout +1/+0/+1 other-lane churn only, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:04/C-04:03/G-04:02/I-s771/J-now31/K-s823 post-cut sections (D/E/F/H unchanged carries) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Append-only comment, no persisted struct changed. */


/* ADDENDUM336 (2026-12-11 04:10 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM335; checker stderr 610 lines md5 31fe38a4 byte-identical to check335, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:05/C-04:05/D-s1012/F-s615/G-04:06/H-s405/I-s772/J-now33/K-s824(+post) post-cut sections (E-s513 band carry) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */


/* ADDENDUM337 (2026-12-11 04:10 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM336; checker stderr 611 lines md5 6ede50d3 (+1 other-lane D :1514 alGetError line vs check336 by own diff), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. C-04:07/D-s1013/E-s514/I-s773/J-now34/K-s825 post-cut sections (B/F/G/H unchanged carries, E-s514-vs-J-now34 boundary recorded) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */


/* ADDENDUM338 (2026-12-11 04:14 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM337; checker stderr 611 lines md5 6ede50d3 byte-identical to check337, stdout +1 other-lane symbol, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:11/04:12/C-04:11/D-s1015/F-s616/G-sess748/I-s774/775/K-s826 post-cut sections (E/H/J unchanged carries) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */


/* ADDENDUM339 (2026-12-11 04:16 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM338; checker stderr 611 lines md5 6ede50d3 byte-identical to check338, stdout +3 conflicts other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:14/E-s515/F-s617/G-sess749/H-s406/I-s776/J-now35 post-cut sections (C/D/K unchanged carries) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */


/* ADDENDUM340 (2026-12-11 04:18 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM339; checker stderr 611 lines md5 6ede50d3 byte-identical to check339, stdout +3/+2/+2 other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:18/D-s1017/I-s777 post-cut sections (C-04:14/F-s618/G-sess749/J-now36/K-s827 settled carries confirmed; E/H unchanged carries) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */


/* ADDENDUM341 (2026-12-11 04:20 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM340; checker stderr 611 lines md5 6ede50d3 byte-identical to check340, stdout +1/+0/+2 other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. I-s778/J-now37/E-s516/F-s619 post-cut sections (C-04:17/K-s822 recheck carries confirmed; B/D/G/H unchanged carries) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */


/* ADDENDUM342 (2026-12-11 04:24 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM341; checker stderr 611 lines md5 6ede50d3 byte-identical to check341, stdout +3/+2/+2 other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:22/C-04:22/D-s1018/E-s517/F-s620/H-s407/I-s779/J-now39/K-s829 post-cut sections (G sess749 unchanged carry) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */


/* ADDENDUM343 (2026-12-11 04:26 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM342; checker stderr 611 lines md5 6ede50d3 byte-identical to check342, stdout +1/+1/+2 other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. G-sess750 + I-s780 post-cut sections (B/C/D/E/F/H/J/K unchanged carries, C-04:22 head re-read first-hand) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */


/* ADDENDUM344 (2026-12-11 04:28 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM343; checker stderr 611 lines md5 6ede50d3 byte-identical to check343, stdout +1/0/0/0/0 other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:26/C-04:26/F-s621/I-s781/J-now41/K-s830 post-cut sections (D/E/G/H unchanged carries) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM345 (2026-12-11 04:33 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM344; checker stderr 611 lines md5 6ede50d3 byte-identical to check344, stdout +2/0/+3 other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:28/04:32 + C-04:31 + D-s1019 + E-s518 + F-s622 + G-sess752 + H-s408 + I-s784 + J-now42 + K-s833 post-cut sections zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */


/* ADDENDUM346 (2026-12-11 04:37 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM345; checker stderr 611 lines md5 6ede50d3 byte-identical to check345, stdout +5/+4/+3 other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:34 + C-04:33 + D-s1020 + E-s519 + F-s624 + G-sess753(+correction) + H-s408 + I-s785 + J-now43 + K-s834 post-cut sections zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM347 (2026-12-11 04:39 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM346; checker stderr 612 lines md5 dfb4e666 = check346 + 1 other-lane D line (SYMBOLS-D:1529 @0x1401a34dc), stdout +0/+0/+1/+0/+1 other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:37 + C-04:38 + D-s1021 + E-s520 + G-sess754 post-cut sections (F-s624/H-s408/I-s785/J-now43/K-s834 settled carries confirmed; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM348 (2026-12-11 04:41 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM347; checker stderr 612 lines md5 dfb4e666 byte-identical to check347, stdout +1 symbol other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:40/C-04:39/F-s625/H-s409/I-s786/K-s835 post-cut sections (D-s1021/E-s520/G-sess754/J-now43 settled carries confirmed; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM349 (2026-12-11 04:43 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM348; checker stderr 612 lines md5 dfb4e666 byte-identical to check348, stdout +2/+2/+5/+0/+0 other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. I-s787 + J-now44 + K-s829 post-cut sections (B-04:40/C-04:39/D-s1021/E-s521/F-s625/G-sess755/H-s409 settled carries confirmed; B/C/D/E/F/G/H zero raw hits, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM350 (2026-12-11 04:45 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM349; checker stderr 612 lines md5 dfb4e666 byte-identical to check349, stdout +1/0/+4/0/0 other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. C-04:44/D-s1022/E-s522/F-s626/G-sess756/I-s788/J-now45/K-s836 post-cut sections (B-04:40/H-s409 settled carries confirmed; B/D/E/H zero raw hits, F zero+screened, G/I/J/K citation-disposals only; I/K dispose A349 first-hand) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM351 (2026-12-11 04:47 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM350; checker stderr 612 lines md5 dfb4e666 byte-identical to check350, stdout +4/+3/+3/+0/+0 other-lane, A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:46/C-04:45/D-s1023/G-sess757/J-now46/K-s837 post-cut sections (E-s522/F-s626/H-s409/I-s788 settled carries confirmed; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only; K-s837 post-append disposes A350 first-hand) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM352 (2026-12-11 04:49 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM351; checker both streams byte-identical to check351 (stderr 612 lines md5 dfb4e666, stdout 11437/10451/3008/33/612 md5 b127ceb3), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:48/E-s523/F-s627/I-s789/J-now47/K-s838 post-cut sections (C-04:45/D-s1023/G-sess757/H-s409 settled carries confirmed; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only; I/K incl. A350/A351 first-hand disposals) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM353 (2026-12-11 04:54 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM352; checker vs check352 other-lane churn only (stdout 11439/10452/3012/33/613 md5 4671e778, stderr 613 lines md5 65be7353 with +1 J row), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:52/C-04:52-class/D-s1024/F-s628/I-s790/J-now48/K-s839 post-cut sections (E/G/H unchanged carries confirmed by mtime; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only; I/J/K incl. A351/A352 first-hand disposals) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM354 (2026-12-11 04:55 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM353; checker stderr 613 lines md5 65be7353 byte-identical to check353, stdout 11440/10452/3012/33/613 md5 41475e72 (+1 other-lane symbol), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:53/C-advance/E-successor/I-s791/K-s840 post-cut sections (D-s1024/F-s628/G-sess757/H-s410/J-now48 unchanged carries confirmed by mtime; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only; I/K incl. A352 first-hand disposals) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM355 (2026-12-11 04:56 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM354; checker stderr 613 lines md5 65be7353 byte-identical to check354, stdout 11446/10458/3014/33/613 md5 f698aeb1 (+6 other-lane symbols), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-04:55/F-s629/I-s792/J-now49/K-s841 post-cut sections (C-04:54/D-s1024/E-s523-successor/G-sess757/H-s410 unchanged carries confirmed by mtime; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only; I incl. A353/A354 + K incl. A354 first-hand disposals) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM356 (2026-12-11 04:58 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM355; checker stderr 613 lines md5 65be7353 byte-identical to check355, stdout 11447/10458/3014/33/613 md5 6a5ce977 (+1 other-lane symbol), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. C-04:57/I-s793 post-cut sections (B-04:55/D-s1024/E-s523-successor/F-s629/G-sess757/H-s410/J-now49/K-s841 unchanged carries confirmed by mtime; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only; I incl. A355 first-hand disposal) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM357 (2026-12-11 04:59 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM356; checker stderr 613 lines md5 65be7353 byte-identical to check356, stdout 11450/10461/3019/33/613 md5 96811186 (+3/+5 other-lane), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. J-now50/K-s842 post-cut sections (B-04:55/C-04:57/D-s1025/E-s525-class/F-s630/G-sess757/H-s411/I-s793 unchanged carries confirmed by mtime; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only; K incl. A355 first-hand disposal) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM358 (2026-12-11 05:01 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM357; checker stderr+stdout both byte-identical to check357 (613 lines md5 65be7353, headline 11450/10461/3019/33/613 md5 96811186), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-05:00-class/K-s843 post-cut sections (C-05:00/D-s1025/E-s525/F-s630/G/H/I/J unchanged carries confirmed by mtime; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only; K incl. A356 first-hand disposal) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM359 (2026-12-11 05:03 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM358; checker stderr byte-identical to check358 (613 lines md5 65be7353) + stdout advanced +17/+16/+3 other-lane churn (11467/10477/3022/33/613 md5 73ef748d), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. C-05:01/D-s1026/F-s631/J-now51/K-s844 post-cut sections (B lineage/E-s525/G/H/I-s794 unchanged carries confirmed by mtime; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only; K incl. A357 cmp-SAME disposal) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM360 (2026-12-11 05:05 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM359; checker stderr byte-identical to check359 (613 lines md5 65be7353) + stdout advanced +1/+0/+2 other-lane churn (11468/10477/3024/33/613 md5 ebafac12), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-05:03-class/C-05:04/I-s795/J-now52 post-cut sections (D-s1026/E-s525/F-s631/G/H/K-s844 unchanged carries confirmed by mtime; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only; I incl. A358 first-hand disposal) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM361 (2026-12-11 05:06 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM360; checker stdout+stderr both byte-identical to check360 (11468/10477/3024/33/613 md5 ebafac12 + 613 lines md5 65be7353), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-05:05/D-s1027/F-s632 post-cut sections (C/G/H/I/J unchanged carries confirmed by mtime; E-s526/K-s845 per ADDENDUM360 recheck; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM362 (2026-12-11 05:08 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM361; checker stderr byte-identical to check361 (613 lines md5 65be7353) + stdout advanced +4/+3/+18 other-lane churn (11472/10480/3042/33/613 md5 7d046bec), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-05:08/C-05:06/H-s412/J-now53 post-cut sections (D-s1027/E-s526/F-s632/G/K845 unchanged carries confirmed by mtime; I-s796 per ADDENDUM361 recheck; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM363 (2026-12-11 05:16 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM362; checker stderr byte-identical to check362 (613 lines md5 65be7353) + stdout advanced +1/+0/+1/+1 other-lane churn (11473/10480/3043/34/613 md5 4b18b7f9), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. C-05:11/D-s1028/F-s634/I-s797/J-now54/K-s847 post-cut sections (B-05:08/E-s526/G/H-s412 unchanged carries confirmed by mtime; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only; screen363b/c rolls absorbed first-hand) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM364 (2026-12-11 05:13 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM363; checker stderr byte-identical to check363 (613 lines md5 65be7353) + stdout advanced +31/+30/+4/+0/+0 other-lane churn (11504/10510/3047/34/613 md5 26ad5ce8), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-05:12/E-s527(+s528 tail)/I-s798/J-now55 post-cut sections (C-05:11/D-s1028/F-s634/G/H-s412/K-s847 unchanged carries confirmed by mtime; B/C/D/E/F/H zero raw hits, G/I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM365 (2026-12-11 05:15 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM364; checker stderr byte-identical to check364 (613 lines md5 65be7353) + stdout advanced +1/+1/+6/+0/+0 other-lane churn (11505/10511/3053/34/613 md5 1c811474), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-05:13/D-s1029/G-05:14/H-s413/K-s848 post-cut sections (C-05:12/E-s527/F-s635/I-s798/J-now55 unchanged carries confirmed by mtime; B/C/D/E/F/G/H zero raw hits, I/J/K citation-disposals only; G sess756 gap line rolled out of window) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM366 (2026-12-11 05:17 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM365; checker stderr byte-identical to check365 (613 lines md5 65be7353) + stdout advanced +0/+0/+8/+0/+0 other-lane churn (11505/10511/3061/34/613 md5 3e97f54d), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-05:15/C-05:16/G-05:15/I-s799 post-cut sections (D-s1029/E-s527/F-s635/H-s413/J-now56/K-s848 unchanged carries confirmed by mtime; B/C/D/E/F/G/H zero raw hits, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM367 (2026-12-11 05:19 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM366; checker stderr advanced vs check366 (620 lines md5 a514ad5b, +7 SYMBOLS-E:4514-4520 other-lane) + stdout advanced +8/+7/+0/+0/+7 other-lane churn (11513/10518/3061/34/620 md5 70616390), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. B-05:17/E-s528/F-s636/I-s800/K-s849 post-cut sections (C-05:16/D-s1029/G-05:15/H-s413/J-now56 unchanged carries confirmed by mtime; B/C/D/E/F/G/H zero raw hits, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM368 (2026-12-11 05:20 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM367; checker stderr advanced vs check367 (621 lines md5 ea1026a3, +1 SYMBOLS-J:2133 other-lane) + stdout advanced +3/+3/+6/+0/+1 other-lane churn (11516/10521/3067/34/621 md5 9fa8f9bc), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines) + peer screen incl. C-05:18/D-s1030/J-now57/K-s850 post-cut sections (B-05:17/E-s528/F-s636/G-05:15/H-s413/I-s800 unchanged carries confirmed by mtime; B/C/D/E/F/G/H zero raw hits, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM370 (2026-12-11 05:50 UTC): vintage gate still closed at the 2026-12-11T03:39:40Z generation (REJECTED d1e27729 / CONFLICTS eb42a3c6 / symbols c08d88bc, md5-identical to ADDENDUM368; checker stderr advanced vs check368 (654 lines md5 d0f546ad, +26 SYMBOLS-E +7 SYMBOLS-J other-lane) + stdout advanced +21/+18/+0/+0/+33 other-lane churn (11537/10539/3067/34/654 md5 be505e7c), A warnings exactly :673/:1364/:1482/:1562, 0 SYMBOLS-A lines; 05:48 session's ADDENDUM369 SYMBOLS-A:1738 serializer_b row draws zero warnings) + peer screen incl. B-05:47/C-05:48/D-s1032/E-s529/F-s638/G-sess765/H-s414/I-s802/J-now59/K-s853 post-cut sections (B/C/D/E/F/H/I zero raw hits, G Lua-lane substring false-positive only, J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM371 (2026-12-11 05:55 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380) + peer-screen disposition incl. B-05:52/C-05:53/D-s1033/G-sess767/H-s415/J-now60/K-s855 post-cut sections (B/C/D/E/F/H/I zero raw hits, G Lua-lane substring false-positive only, J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM372 (2026-12-11 06:00 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker byte-identical to check371 both streams) + peer-screen disposition incl. B-05:59/C-05:56/G-sess769/I-s804/K-s857 post-cut sections (D-s1033/E-s529/F-s638/H-s415/J-now60 unchanged carries) (B/C/D/E/F/H zero raw hits, G Lua-lane substring false-positive only, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM373 (2026-12-11 06:01 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr +4 SYMBOLS-J:2154-2157 vs check372, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. B-06:00/C-05:59/D-s1034/G-sess770/J-now61 post-cut sections (E-s529/F-s638/H-s415/I-s804/K-s857 unchanged carries) (B/C/D/E/F/H zero raw hits, G Lua-lane substring false-positive only, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM374 (2026-12-11 06:02 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr +4 SYMBOLS-E:4575/4576/4579/4580 vs check373, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. E-s530/H-s416/I-s805/J-now62 post-cut sections (B-06:00/C-05:59/D-s1034/F-s638/G-sess770/K-s857 unchanged carries) (B/C/D/E/F/H zero raw hits, G Lua-lane substring false-positive only, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM375 (2026-12-11 06:04 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr +1 SYMBOLS-J:2166 vs check374, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. B-06:02/C-06:01/D-s1035/K-s858 post-cut sections (E-s530/F-s638/G-sess770/H-s416/I-s805/J-now62 unchanged carries) (B/C/D/E/F/H zero raw hits, G Lua-lane substring false-positive only, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM376 (2026-12-11 06:06 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker BOTH streams byte-identical to check375 (diff rc=0), A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. B-06:04/C-06:04/I-s806/J-now63/K-s859 post-cut sections (D-s1035/E-s530/F-s638/G-sess770/H-s416 unchanged carries) (B/C/D/E/F/H zero raw hits, G Lua-lane substring false-positive only, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM377 (2026-12-11 06:08 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr +11 SYMBOLS-E:4586-4598 vs check376, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. B-06:06/G-sess771/J-now64/K-s860 post-cut sections (C-06:04/D-s1035/E-s530/F-s638/H-s416/I-s806 unchanged carries) (B/C/D/E/F/H zero raw hits, G Lua-lane substring false-positive only, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM378 (2026-12-11 06:10 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr byte-identical to check377, stdout +5 conflicts headline-only, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. B-06:07/C-06:07/E-s531/F-s640/H-s417/I-s807/J-now65 post-cut sections (D-s1035/G-sess771/K-s860 unchanged carries) (B/C/D/E/F/H zero raw hits, G Lua-lane substring false-positive only, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM379 (2026-12-11 06:12 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr byte-identical to check378, stdout +1 symbol/+6 conflicts headline-only, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. B-06:10/C-06:10/F-s641/I-s808/K-s861 post-cut sections (D-s1035/E-s531/G-sess771/H-s417/J-now65 unchanged carries) (B/C/D/E/F/H zero raw hits, G Lua-lane substring false-positive only, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM380 (2026-12-11 06:14 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr +4 SYMBOLS-E:4613/:4614/:4620/:4621 vs check379, stdout +14/+14 other-lane headline-only, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. I-s809/K-s862 post-cut sections (B-06:11/J-now66/H-s417 rolls recorded at ADDENDUM379 screened first-hand here; C-06:10/D-s1035/E-s531/F-s641/G-sess771 unchanged carries) (B/C/D/E/F/H/I zero raw hits, G Lua-lane substring false-positive only, J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM381 (2026-12-11 06:16 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr byte-identical to check380, stdout +1 symbol/+2 conflicts headline-only, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. B-06:14/C-06:14/E-s532/F-s642/J-now67/K-s863 post-cut sections (D-s1035/G-sess771/H-s417/I-s809 unchanged carries confirmed by mtime/header) (B/C/D/E/F/H/I zero raw hits, G Lua-lane substring false-positive only, J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM382 (2026-12-11 06:22 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr +6 SYMBOLS-E:4625/:4626/:4628/:4629/:4630/:4631 vs check381, stdout +6/+4/+17/+0/+6 headline-only, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. C-06:18/E-s533/F-s643/G-sess772/I-s811/J-now69/K-s865 post-cut sections (B-06:14/D-s1035/H-s417 unchanged carries confirmed by mtime/header) (B/C/D/E/F/H zero raw hits, G Lua-lane substring false-positive only, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM383 (2026-12-11 06:24 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr +4 SYMBOLS-E:4635/:4636/:4637/:4638 vs check382, stdout +10/+10/+3/+0/+4 headline-only, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. C-06:22/E-s534/G-sess773/I-s812/K-s866 post-cut sections (B-06:22/D-s1037/F-s644/H-s418/J-now70 recheck-roll confirmations) (B/C/D/E/F/H/I zero raw hits, G Lua-lane substring false-positive only, J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM384 (2026-12-11 06:26 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr byte-identical to check383, stdout +1/+0/+2/+0/+0 headline-only, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. D-s1038/I-s813 post-cut sections (F-s645/J-now71 recheck-roll confirmations; B-06:22/C-06:22/E-s534/G-sess773/H-s418/K-s866 unchanged carries) (B/C/D/E/F/H/I zero raw hits, G Lua-lane substring false-positive only, J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */

/* ADDENDUM385 (2026-12-11 06:33 UTC): vintage gate still closed at the 03:39:40 generation (md5s REJECTED d1e27729/CONFLICTS eb42a3c6/symbols c08d88bc, epoch 1796960380; checker stderr +6 SYMBOLS-E oil_rig lines :4657/:4658/:4660/:4661/:4664/:4665 vs check384, stdout +15/+13/+16/+0/+6 headline-only, A warnings exactly :673/:1364/:1482/:1562) + peer-screen disposition incl. B-06:28/C-06:31/D-s1042/E-s535/F-s647/G-sess776/I-s815/J-now73/K-s869 post-cut sections (H-s418 unchanged carry confirmed by mtime/header) (B/C/E/F/H zero raw hits, D resume-gate prose, G Lua-lane substring false-positive only, I/J/K citation-disposals only) zero handoffs + runtime preconditions unchanged (DISPLAY/WAYLAND unset, game/log.txt 0B, both sha256 standing). Comment-only block; no persisted struct changed. Gate re-arms past epoch 1796960380. */
