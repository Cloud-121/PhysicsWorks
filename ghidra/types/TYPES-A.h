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
