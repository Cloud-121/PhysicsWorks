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
