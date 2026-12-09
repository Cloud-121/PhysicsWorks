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
