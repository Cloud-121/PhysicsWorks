/* Worker K types (2026-12-08). Plain C, no includes. All layouts observed in stormworks64.exe (image base 0x140000000). */

/* Two-slot mm_thread_task-derived vtables found in .rdata.
   Slot 0 (+0x00): scalar deleting destructor (object ptr in rcx, flags in edx; frees via operator delete 0x1409aa8a4).
   Slot 1 (+0x08): execute/run on a worker thread. No further virtuals follow; non-virtual data/code follows in .rdata. */
struct k_thread_task_load_file_to_simulating_vtable { /* vtable VA 0x140b92528, COL at 0x140b92520 -> RTTI 0x140bf7460 */
    void *scalar_deleting_destructor; /* 0x140575a40 */
    void *execute;                    /* 0x140572130 */
};
struct k_vehicle_local_thread_task_load_vtable { /* vtable VA 0x140b0e630 */
    void *scalar_deleting_destructor; /* 0x140549490 */
    void *execute;                    /* 0x1405493f0 */
};
struct k_game_save_thread_task_vtable { /* vtable VA 0x140af9640 */
    void *scalar_deleting_destructor; /* 0x140795160 */
    void *execute;                    /* 0x1405f4c50 */
};

/* Crash subsystem singleton returned by get_crash_singleton (0x1401cc130).
   Only the wide-path field is confirmed: upload_file_to_crash_api (0x1401d0870)
   derives `char16_t *` wide filename buffer as *(singleton) + 0x21cd10 at
   0x1401d08c4 (`lea rbx, [r13 + 0x21cd10]`). Internal layout otherwise unknown. */
struct k_crash_singleton {
    uint8_t pad0[0x21cd10];        /* +0x000000 (offsets in comments per GOAL.md) */
    uint16_t wide_file_path[1];    /* +0x21cd10, wide (UTF-16) path buffer used by 0x1401d0870 */
};

/* Buffer/length pair consumed by write_file_wb_resolved (0x1401f1320):
   [+0x00] const uint8_t *data, [+0x08] uint32_t length (used at 0x1401f157e/0x1401f1590). */
struct k_data_and_length {
    const uint8_t *data;           /* +0x00 */
    uint32_t length;               /* +0x08 */
    uint32_t pad0c;                /* +0x0C (inferred padding, unconfirmed) */
};

/* Session 2 (2026-12-08): string16 used by the whole resolver/VFS family
   (0x140182dd0 in/out, 0x140183600 in, 0x140183bc0 in/out, mount entries).
   Evidence: 0x140182dd0 reads [r12]=buf, dword [r12+8]=len, dword [r12+0xc]=cap
   (verbatim branch 0x1401830e0); out side [rbx]=buf, [rbx+8]=len throughout.
   k_data16 in SYMBOLS-K prototypes = same first 16 bytes minus cap semantics
   (read helpers only touch buf+0/len+8; cf. k_data_and_length above). */
struct k_string16 {
    char *buf;                     /* +0x00 (heap buffer, or SSO handled by helpers) */
    uint32_t length;               /* +0x08 */
    uint32_t capacity;             /* +0x0c */
};
typedef struct k_string16 k_data16;

/* Mount ring singleton at 0x140cfed30 (getter 0x140182900).
   Zeroed at 0x140182937: qword items, qword covering cap+head, dword count.
   Probe loop 0x140182f30: idx = (head + i) % cap via div [ring+8] (0x140182f40),
   count compared at [ring+0x10]. Entries are k_string16 mount paths, stride 0x10. */
struct k_mount_ring {
    struct k_string16 *items;      /* +0x00 */
    uint32_t capacity;             /* +0x08 */
    uint32_t head;                 /* +0x0c */
    uint32_t count;                /* +0x10 */
    uint32_t pad14;                /* +0x14 (unconfirmed) */
};

/* VFS/user-file manager object (rcx of 0x140183600/0x140183350/0x1401f1900/
   0x1401f1320 — same object family, passed at [owner+8] by save/workshop code).
   Only the fields touched by the mount-ready gate are observed:
   lock helper 0x14095e8d0 called with rcx=mgr+0 (error-returning lock,
   abort via 0x14095ef7c on failure), condvar wait 0x14095ec38 on mgr+0x50
   while [mgr+0x9c] != [mgr+0x98] (checked at 0x140183658/0x1401f196e),
   signal 0x14095ebc4 on mgr+0x50, unlock 0x14095e8f4. Rest of layout unknown. */
struct k_vfs_manager {
    uint8_t mutex_pad00[0x50];     /* +0x000 lock object at +0x00 (helpers above) */
    uint8_t condvar_pad50[0x48];   /* +0x050 condvar object at +0x50 */
    uint32_t generation_98;        /* +0x098 compared against waiter counter */
    uint32_t waiters_9c;           /* +0x09c incremented per waiter, waited on */
};

/* Global flag byte at 0x140cef64f (address-named; semantics unproven).
   Neighbour byte 0x140cef64e is the online toggle (worker A). Writers:
   1 at 0x140846575 / 0x14084cb40, menu/tile-editor states, 0 at 0x1402401a1.
   Reader example: tile loader side-file gate cmp byte [0x140cef64f],0 at
   0x140566daa. Do not rename semantically until a writer's source byte is read. */

/* Session 3 (2026-12-08) correction to the note above: 0x140cef64f is now
   named game_session_active_flag in SYMBOLS-K. Evidence: =1 at 0x140846575
   (game_session_host_start 0x140846300, A) and 0x14084cb40 (guarded restart
   in 0x14084c850); =0 (bl, xor ebx at 0x14083a826) at menu init 0x14083a843
   and network teardown tail 0x1402401a1 (0x14023ff80, A). dil stores at
   0x14083f225/0x14084428d/0x14084434a pair with cef64e=1; tile editor
   0x14088f9df stores dil with cef64e=0. overrides.txt tick semantics:
   clear = menu (network_session_tick), set = in-game fixed-step. Reader
   example for K: tile loader binary side-file phase only runs when set. */

/* save.xml settings object (reader 0x140278050, defaults 0x140278840,
   writer 0x140277eb0, deserializer 0x1402782f0 = worker D's
   settings_load_config; D mapped audio fields +0x04..+0x24 in TYPES-D.h,
   this is the tail D did not map). Only fields touched by defaults/reader
   clamp logic are listed; offsets in comments. */
struct k_save_xml_settings_obj {
    uint32_t flags;                  /* +0x000 clear bits0-1 set bit2 in defaults; reader sets bit2 when [obj+0x48]==2 @0x14027824f */
    uint8_t muted_sfx;               /* +0x004 (worker D) */
    uint8_t muted_music;             /* +0x005 (worker D) */
    uint16_t pad06;                  /* +0x006 defaults writes word 0x0101 here @0x1402788e6 */
    uint32_t field_08;               /* +0x008 defaults =1 */
    uint32_t field_0c;               /* +0x00c defaults =1 */
    uint8_t field_10;                /* +0x010 defaults byte =0 */
    uint8_t pad11[3];                /* +0x011 unconfirmed */
    float volume_master;             /* +0x014 default 1.0f (worker D) */
    float volume_sounds;             /* +0x018 default 1.0f (worker D) */
    float volume_environment;        /* +0x01c default 1.0f (worker D) */
    float volume_music;              /* +0x020 default 1.0f (worker D) */
    float volume_voice;              /* +0x024 default 1.0f (worker D) */
    uint8_t field_28;                /* +0x028 default byte =1 */
    uint8_t pad29[3];                /* +0x029 unconfirmed */
    float field_2c;                  /* +0x02c default 0.1f (0x3dcccccd @0x140278867) */
    float field_30;                  /* +0x030 default 1.0f */
    int32_t clamp_int_34;            /* +0x034 default 70; reader clamps to [60,110] @0x1402781db-1f8 */
    int32_t clamp_int_38;            /* +0x038 default 70; clamps [60,110] @0x1402781fb-20d */
    int32_t clamp_int_3c;            /* +0x03c default 70; clamps [60,110] @0x140278210-220 */
    float enum_float_40;             /* +0x040 default 0; reader zeroes unless == 60.0f/120.0f/180.0f (consts 0x140bb4be8/bb4c30/bb4c58) @0x140278223-249 */
    uint8_t field_44;                /* +0x044 default byte =1 */
    uint8_t pad45[3];                /* +0x045 unconfirmed */
    int32_t version_or_counter_48;   /* +0x048 default 5; reader switch @0x1402781ae: >4 clamp-only, ==2 sets flags bit2 then inc-loop, ==3 inc-loop, other <=4 defaults+rewrite; inc-loop cmp 5 @0x14027825a */
    struct k_string16 str_50;        /* +0x050 default empty string (len +0x58) */
    struct k_string16 str_60;        /* +0x060 filled from temp of 0x1402789f0 in defaults (len +0x68) */
    uint8_t pad70[0x60];             /* +0x070 unobserved */
    int32_t field_d0;                /* +0x0d0 defaults =0 */
    uint8_t pad_d4[0x80];            /* +0x0d4 unobserved */
    uint64_t field_154;              /* +0x154 defaults =0 */
    uint8_t pad15c[4];               /* +0x15c unconfirmed */
    struct k_string16 str_160;       /* +0x160 default empty string (len +0x168) */
    int32_t source_type_170;         /* +0x170 default 1; used as VFS source type by .tsv loader 0x140278ba0 (type 4 = user folder) */
};

/* Steam UGC query object (0x1401f7560 create+send, success tail 0x1401f7740).
   The CCallResult<SteamUGCQueryCompleted_t> is embedded at +0x10; its
   fields land at +0x20/+0x28/+0x30 because the sub-object base is +0x10. */
struct k_steam_ugc_query_obj {
    uint8_t pad00[0x10];             /* +0x000 (vtable/fields before embedded CCallResult unobserved) */
    uint64_t apicall_handle_20;      /* +0x020 SteamAPICall_t from UGC vtable+0x20 send @0x1401f76a8; unregistered before reuse @0x1401f774d */
    void *self_28;                   /* +0x028 = this (query obj) stored @0x1401f7757 */
    void *completion_callback_30;    /* +0x030 = 0x1401f7320 stored @0x1401f775b */
    uint64_t ugc_query_handle_38;    /* +0x038 UGCQueryHandle_t from vtable+0x00 create @0x1401f7637; -1 = invalid */
    uint8_t pad40[8];                /* +0x040 unobserved */
    struct k_mount_ring filter_ring_48; /* +0x048 copy of caller filter ring (0x1401f7160), cleared by tail jmp to 0x1408db930 @0x1401f773b */
};

/* Workshop item entry in the query-result rings (stride 0x2630 = 9776).
   Only +0x000 is confirmed by the slot72/slot73 call sites (0x1405fa966,
   0x1403941b8): the published file id passed as rdx to both calls. */
struct k_workshop_item_entry_2630 {
    uint64_t published_file_id;      /* +0x000 rdx for UGC vtable+0x240 and +0x248 */
    uint8_t rest[0x2628];            /* +0x008..+0x262f unobserved (preview/metadata strings) */
};

/* Ring slot filled by ugc_query_callback_collect_install_folders (0x1405fa8f0):
   entries stride 0x70 in the ring at dst_owner+0xf8. Slot is zero-initialised
   then two string fields are init'd (calls to 0x14017b550 at +0x30 and +0x50
   in the slice @0x1405faaf3/0x1405fab11); the installed-folder string from
   the slot73 call is copied in right after. Exact sub-field split of the
   0x70 slot beyond the two string inits is unconfirmed. */

/* Session 4 (2026-12-08) addenda. */

/* Named save_data fields (loader 0x1402782f0 key literals; offsets into
   k_save_xml_settings_obj above): +0x00 flags (int, loader default 0),
   +0x06 hud_pinned_clock, +0x07 hud_pinned_player_names, +0x08
   hud_pinned_data_labels (int, default 1), +0x0c hud_pinned_keybind_hints,
   +0x0d hud_pinned_hide_chat, +0x0e video_tutorials, +0x0f
   tutorial_completed, +0x10 autosave_disabled, +0x28 mouse_smoothing,
   +0x2c mouse_sensitivity (loader default 0.0f; defaults-init 0.1f),
   +0x30 mouse_aspect (1.0f), +0x34 fov_first_person, +0x38
   fov_first_person_vehicle, +0x3c fov_third_person (loader defaults 70,
   reader clamps [60,110]), +0x40 physics_timestep (float; reader zeroes
   unless exactly 60/120/180), +0x44 wildlife, +0x48 data_version (loader
   default 0, defaults-init 5), +0x50 resume_save_name, +0x60 issue_id
   (64-char random token, generator 0x1402789f0), +0xd0
   third_person_camera_mode (int via 0x14093dbd0), +0xd4
   default_appearance (via 0x1408fd750), +0x154
   editor_autosave_slot_vehicle, +0x158
   editor_autosave_slot_microprocessor, +0x160 language_file_name, +0x170
   language_file_store (int via 0x1408f3920, default 1). The +0x70 region
   is the editor_preferences sub-object passed to 0x1408fd3c0. */

/* UGC install-folder ring slot (0x1405fa8f0 fills stride-0x70 entries in
   the ring at dst_owner+0xf8). */
struct k_ugc_install_slot_70 {
    uint16_t folder_wide[1];       /* +0x00 std::wstring install folder (buf+0, len+0x10, cap+0x18=7 SSO) */
    uint64_t field_20;             /* +0x20 timestamp out-param from UGC vtable+0x248 ([rsp+0x34]) @0x1405facb9 */
    uint16_t field_28;             /* +0x28 = 0x100 @0x1405facbd */
    uint8_t pad2a[6];
    struct k_string16 str_30;      /* +0x30 copy of query entry string at entry+0x18 */
    uint32_t field_40;             /* +0x40 same timestamp dword @0x1405fac66 */
    uint32_t pad44;
    uint64_t published_id_48;      /* +0x48 = entry+0x00 @0x1405fac6c */
    struct k_string16 str_50;      /* +0x50 copy of entry string at entry+0x99 */
    struct k_string16 str_60;      /* +0x60 copy of entry string at entry+0x1ffb */
};

/* game_data save-section object (serializer 0x140297840, wrapper
   0x140927640 finds/creates node "game_data" 0x140ba4b60). NOT worker A's
   swa_server_config (extent 0x128 steam-id queues) — this object is larger
   with k_string16 rings. Only serializer-touched fields listed. */
struct k_game_data_obj {
    uint8_t is_create_character;   /* +0x004 bool, key is_create_character */
    uint8_t pad05[3];
    uint8_t character_visual_data[0x80]; /* +0x008 sub-object via 0x1408feff0 (key character_visual_data); ints at +0x50/+0x68 range-zeroed by singleton+0x104 bits */
    double player_pos[3];          /* +0x088 vec3, key player_pos */
    int32_t day_tick_a4;           /* +0x0a4 key day_tick */
    int32_t day_a8;                /* +0x0a8 key day */
    int32_t month_ac;              /* +0x0ac key month */
    int32_t year_b0;               /* +0x0b0 key year */
    int32_t weather_b4;            /* +0x0b4 key weather */
    int32_t total_playtime_b8;     /* +0x0b8 key total_playtime */
    struct k_mount_ring active_playlists_c0;    /* +0xc0 keys active_playlists/playlist_name */
    struct k_mount_ring active_mods_d8;         /* +0xd8 keys mod_path/active_mods; rebuilt into global mounts on load */
    struct k_mount_ring unlocked_components_f0; /* +0xf0 keys unlocked_components/component_name */
    uint8_t unlocked_research_108[0x18];        /* +0x108 ring via 0x1408fe900, key unlocked_research */
    int32_t currency_120;          /* +0x120 key currency */
    int32_t research_points_124;   /* +0x124 key research_points, default 5 */
    struct k_mount_ring missions_128;           /* +0x128 keys missions/mission */
    struct k_string16 rogue_mode_save_140;      /* +0x140 key rogue_mode_save */
};

/* Keybind table singleton (0x14021abb0 -> 0x140d07a80): 0x87 entries,
   stride 0x58 at +0x28. Per entry, three int pairs and one byte pair at
   (cur+0/default+4), (cur+8/default+0xc), (cur+0x10/default+0x14),
   (cur+0x18/default+0x1c), (cur+0x20/default+0x24), (cur byte+0x28/
   default byte+0x29); defaults-init copies default->current for all.
   Serialized under node keybindings (0x1408fd570). Semantics per pair
   belong to worker C's key-table lane. */

/* Session-4 correction to the cef64f note above: tile-editor entry stores
   dil=1 (mov edi,1 @0x14088f959), so the tile loader side-file phase runs
   in the tile editor as well as in-game. Menu dil stores are 0. */

/* Session 5: connection-queue objects processed by 0x140851de0.
   queue_owner (arg3) holds a pointer ring at +0x190 (items+0x190,
   cap+0x198, head+0x19c, count+0x1a0); each element is a queue object
   with an entry pointer-ring at +0xc0 (count+0xd0) and an outbound
   pointer-ring at +0xf0 (count+0x100). Entry header: vptr +0x00,
   type dword +0x08. Type 15 (sender case) reads no entry fields.
   Type-16 file message (created by enqueue helper 0x14023de40,
   consumed by menu drain 0x140846630 type 16): k_string16 mount-index
   digit string at +0x10 (len +0x18; sender formats mount counter with
   "%u" 0x140b915f8), k_string16 relative path at +0x20 (len +0x28),
   compressed data k_string16 at +0x30 (len +0x38). Type 0x11
   terminator is a bare 0x10 alloc: vptr 0x140b0d100
   (c_network_message_server_to_client_downloads_complete), type +0x08. */
struct k_queue_entry_hdr {
    void *vptr;          /* +0x00 */
    uint32_t type;       /* +0x08 dispatch tag */
};
struct k_mod_file_message_16 {
    void *vptr;          /* +0x00 */
    uint32_t type;       /* +0x08 = 16 */
    uint32_t pad0c;
    struct k_string16 mount_index_str; /* +0x10 digit string, len 1..4 */
    struct k_string16 rel_path_str;    /* +0x20 mount-relative file path */
    struct k_string16 compressed_data; /* +0x30 output of 0x14021ce40 */
};

/* Session 6 additions. */

/* Deferred resource node (alloc 0x68 in 0x1401b1510; dedup key searched
   in the two lists at mgr+0x00/+0x18). */
struct k_deferred_resource_node_68 {
    void *vptr;              /* +0x000 mm_resource_texture 0x140baddb8 (set twice: mm_resource 0x140b5b2c8 then overwritten @0x1401b1619/1620) */
    uint64_t refcount_08;    /* +0x008 incremented on hit/insert (@0x1401b16af/0x1401b168a) */
    uint8_t field_10[8];     /* +0x010 zeroed */
    struct k_deferred_resource_node_68 *next_18; /* +0x018 list link */
    uint32_t field_28;       /* +0x028 zeroed */
    uint8_t pad2c[0xc];
    uint32_t type_38;        /* +0x038 deferred type (1=font atlas, 3=from-data, 5=path texture) */
    uint8_t pad3c[4];
    char *path_buf_40;       /* +0x040 path string buf */
    uint32_t path_len_48;    /* +0x048 */
    uint32_t path_cap_4c;    /* +0x04c (init via 0x14017ca10) */
    int32_t int_50;          /* +0x050 key int1 */
    int32_t int_54;          /* +0x054 key int2 */
    int32_t int_58;          /* +0x058 key int3 */
    uint32_t flag_60;        /* +0x060 =1 */
    uint32_t flag_64;        /* +0x064 =1 */
};

/* mm_resource_texture object (vtable 0x140baddb8: slot0 0x1401add20,
   slot1 ensure load+upload 0x1401ad350, slot2 0x1401ad650, slot3
   0x14008fce0). Only fields touched by 0x1401ad350/0x1401ad4a0 listed. */
struct k_mm_resource_texture_partial {
    uint8_t pad00[0x30];
    void *raw_desc_30;       /* +0x030 desc from texture_set_raw_data_descriptor (0x1401ad4a0), freed after upload */
    uint32_t source_type_38; /* +0x038 byte passed as VFS type to 0x1401935c0 */
    uint8_t pad3c[4];
    char *path_buf_40;       /* +0x040 path string (set by deferred node creation) */
    uint32_t path_len_48;    /* +0x048; nonzero selects the file-read branch in slot1 */
    uint32_t path_cap_4c;    /* +0x04c */
    uint8_t pad50[0x10];
    int32_t width_60;        /* +0x060 decoded width stored on load success */
    int32_t height_64;       /* +0x064 decoded height */
};

/* Raw-data texture descriptor (alloc 0x28 in 0x1401ad4a0, stored at
   tex+0x30). String ring at +0x10 holds one wrapper {buf,len} per level
   (only level 0 pushed in the code read). */
struct k_texture_raw_desc_28 {
    int32_t format;          /* +0x000 1,2,5 mapped to bpp 1,4,16; others skip data */
    uint16_t pad04;
    uint16_t width_06;       /* +0x006 */
    uint16_t height_08;      /* +0x008 */
    uint32_t pad0a;
};

/* TXTR decode out-struct (arg1 of 0x1401935c0, arg2 of GL upload
   0x1401ad6d0). Only validated fields listed. */
struct k_txtr_decoded_hdr {
    uint32_t format;         /* +0x000 must be 1..5 (@0x140193712) */
    uint8_t pad04[2];
    uint16_t width_06;       /* +0x006 pow2 + == height required */
    uint16_t height_08;      /* +0x008 */
    uint8_t pad0a[0x16];
    uint32_t field_20;       /* +0x020 must be nonzero (@0x140193745); semantics unproven */
};

/* Session-6 correction to k_mod_file_message_16 above: the compressed
   data string's capacity at +0x3c is NOT set by enqueue helper
   0x14023de40 (buf+len steal only, 0x14023df12-2d) — treat as
   uninitialised in shipped code. */

/* Session 7 additions. */

/* mm_resource intrusive list (manager lists at mgr+0x00,+0x18,+0x30,...
   each of size 0x18). Node link fields live in the node object itself. */
struct k_mm_resource_list {
    void *head;            /* +0x000 */
    void *tail;            /* +0x008 */
    uint32_t count;        /* +0x010 incremented by 0x1401ad130 */
    uint32_t pad14;
};
/* Node link fields (in every mm_resource object): prev +0x10, next +0x18,
   owner list ptr +0x20 (set by 0x1401ad130 at 0x1401ad169).
   Manager pending->done pairs processed by 0x1401b1b60, as
   (pending list offset, done list offset, pending count offset):
   (+0xc0,+0xd8,+0xd0), (+0x00,+0x18,+0x10) [texture: created by
   0x1401b1510 into +0x00], (+0x60,+0x78,+0x70), (+0x120,+0x138,+0x130),
   (+0x180,+0x198,+0x190), (+0x1e0,+0x1f8,+0x1f0), (+0x288,+0x2a0,+0x298).
   Deferred-event ring for 0x1401b1880 sits at mgr+0x240. */

/* Bidirectional stream descriptor used by the RIFF/WAVE serializers
   0x140193d50 / 0x140193f20 (and the TXTR header reader 0x1401937f0,
   same shape observed in session 6). */
struct k_stream_desc {
    uint8_t *base;         /* +0x000 buffer base */
    uint8_t *cursor;       /* +0x008 current position */
    uint32_t remaining;    /* +0x010 bytes left */
    uint8_t mode;          /* +0x014 0 = read into out struct, !=0 = write out struct to cursor */
    uint8_t pad15[3];
};

/* WAV decode out-struct (arg1 of load_wav_file 0x140193960; caller
   0x1401a9550 pre-zeroes it and ignores the return value). */
struct k_wav_out {
    int16_t *pcm_buf;      /* +0x000 aligned alloc of declared data size */
    uint32_t data_size;    /* +0x008 declared data-chunk size (NOT clamped to remaining/file) */
    uint32_t channels;     /* +0x00c 1 or 2 (fmt validated) */
    uint32_t sample_rate;  /* +0x010 validated to [22000,49000] */
};

/* Session-7 corrections to k_txtr_decoded_hdr above: */
    /* +0x004 uint8_t srgb/internal-format selector: formats 2 and 3 do
       cmove on [hdr+4]==0 (0x1401ad9a9, 0x1401ad9ad) choosing internal
       format 0x1908/0x83f3 vs 0x8c43/0x8c4f. */
/* +0x020 field_20 is the mip-level count: format-3 upload loops
   level < [hdr+0x20] (0x1401ad9be). Loader requires it nonzero for
   all formats (0x140193745). */


/* Session 8 (2026-12-08) corrections/additions. */

/* TXTR decoded header, corrected layout (serializer head 0x140193490 +
   tail 0x1408f43e0; supersedes k_txtr_decoded_hdr field semantics above).
   On-disk order after the 8-byte TXTR header (0x1401937f0): u32 format,
   u8 selector-normalized-to-bool, u16 width, u16 height, u16 level
   count, then per level u32 byte length + raw bytes (0x140188f40). */
struct k_data16_ptr_ring {
    struct k_data16 **items;     /* +0x00 */
    uint32_t capacity;           /* +0x08 */
    uint32_t head;               /* +0x0c */
    uint32_t count;              /* +0x10 */
    uint32_t pad14;
};
struct k_txtr_decoded_hdr_s8 {
    uint32_t format;             /* +0x000 1..5 validated in 0x1401935c0 */
    uint8_t srgb_selector_04;    /* +0x004 file byte normalized to (==1) at 0x1401934e8/53c; upload cmove on ==0 (0x1401ad9a9) */
    uint8_t pad05;
    uint16_t width_06;           /* +0x006 pow2 + ==height required by loader */
    uint16_t height_08;          /* +0x008 */
    uint8_t pad0a[6];            /* +0x00a unobserved */
    struct k_data16_ptr_ring levels_10; /* +0x010 items+0x10 cap+0x18 head+0x1c count+0x20 */
};
/* Pointer ring of per-level wrappers (alloc 0x10 each in 0x1408f43e0).
   [hdr+0x20] in earlier sessions = levels_10.count. Formats 1/2/5
   upload uses only wrapper at (head+0)%cap (level 0); format 3 loops
   all wrappers with len as compressed size (0x1401ad9e0-a17). */
struct k_level_blob_wrapper {
    uint8_t *buf;                /* +0x00 aligned alloc 0x10 of declared size (0x140188fa3) */
    uint32_t length;             /* +0x08 declared size; uninitialised-tail if stream short */
    uint32_t pad0c;
};

/* mm_resource manager groups (0x1401b19f0/0x1401b1f60/0x1401b1b60).
   Seven groups, stride 0x60: pending list at base+0x00, done list at
   +0x18, unload list at +0x30, pointer ring at +0x48. Bases:
   0x00 (texture: 0x1401b1510 inserts), 0x60, 0xc0, 0x120, 0x180,
   0x1e0, and 0x288 (past the deferred area). Unload lists in drain
   order: +0xf0,+0x30,+0x90,+0x150,+0x1b0,+0x210,+0x2b8 = base+0x30.
   Deferred area: ring240 at mgr+0x240 (items+0x240 cap+0x248
   head+0x24c count+0x250), result ring258 at mgr+0x258, ring270 at
   mgr+0x270 (slot+0x28 execute-then-delete in 0x1401b1920). Observed
   moves: 240 -(0x1401b1880 slot+0x20)-> 258 -(0x1401b2e90 pop/push)->
   270 -(0x1401b1920 slot+0x28 + delete)-> gone. Normal-flow
   258->270 mover not yet identified (session-9 step 2). */

/* Mission vehicle entry dest fields (alloc 0x178 in 0x14082d910;
   same entry shape in 0x14082b630 / 0x14082e5b0). Session-8 naming:
   +0x130 k_string16 dest_relpath ("data/missions_working/vehicle_%u.xml",
   len at +0x138 seen in 0x14082b630), +0x140 int32 dest_file_type
   (=4 imm at 0x14082b9a9 / 0x14082daf6 / 0x14082e70e; read back as
   copy_directory_tree dst_type stack arg at 0x14082bd00), +0x149/+0x14a
   copy-accessory-directory enable bytes (copied from this+0xb9264/65
   in 0x14082d910 @0x14082db01-16; OR-gate at 0x14082bb0c/bb15 in
   0x14082b630). No C/I coverage of these offsets found this session. */

/* Directory-copy helper signature (0x1401f1fa0, session 8):
   uint8_t copy_directory_tree_by_source_types(void *mgr,
     k_string16 *src_rel, k_string16 *dst_rel,
     uint32_t src_type_r9, uint32_t dst_type_stack);
   src/dst types: 4 = user folder (0x1401f43e0 base + concat), else
   VFS resolve via 0x140182dd0. Returns 1 iff src passed the
   directory-status check and the copy loop completed (per-file
   failures still return 1); 0 = early status exit (0x1401f24f3). */

/* Session 9: named .mesh entry (alloc 0x58 in 0x14020f8a0) and .mesh file
   layout (parser 0x1402106f0; verified against rom/meshes/unit_cube_centred.mesh).
   On-disk: "mesh" magic (SKIPPED unchecked), u16 skipped (7 in shipped files),
   u16 group_count, per group {u16 vertex_count, u32 skipped, vertex_count x
   28-byte verts (3f pos, u32 color, 3f normal)}, u32 index_count + u16 indices,
   u16 subrecord_count, per subrecord {u32,u32,u16,u16, 2x vec3f, string16 x2
   (u16-len-prefixed), double+f32 tail}. */
struct k_named_mesh_entry_58 {
    uint8_t loaded_byte_00;      /* +0x00 set to 1 by 0x140210778 on read success, before parse */
    uint8_t pad01[7];
    uint8_t *subring_items_08;   /* +0x08 sub-object ring base (init 0x1408d0fd0 at 0x140210b3d, stride 0x48) */
    double aabb_min_18;          /* +0x18 init +DBL_MAX 0x7fefffffffffffff; OVERLAP with subring count field unresolved (session 9) */
    double aabb_min_20;          /* +0x20 */
    double aabb_min_28;          /* +0x28 */
    double aabb_max_30;          /* +0x30 init -DBL_MAX 0xffefffffffffffff */
    double aabb_max_38;          /* +0x38 */
    double aabb_max_40;          /* +0x40 */
    void *name_buf_48;           /* +0x48 k_string16 path (dedup key in 0x14020f8a0) */
    uint32_t name_len_50;        /* +0x50 */
    uint32_t pad54;
};
/* Deferred rings: ring240 executions (slot+0x20 via 0x1401b1880) move event
   objects to ring258; the only identified 258->270 mover is teardown
   0x1401b2e90 (pop 0x1408d2320 at 0x1401b2ed4). Ring270 then drains via
   0x1401b1920 (slot+0x28 + delete). No normal-flow 258->270 mover found
   (pop-helper census: 18 sites, cluster sites only 0x1401b18b6/0x1401b2ed4). */

/* Session 10 (2026-12-09): mesh final-assembly deferred events and the
   entry+0x18 overlap RESOLVED. The sub-object array at entry+8 is a plain
   sized array, header {items+0x08, capacity+0x10 (u32), pad+0x14} — NOT a
   circular pointer ring. 0x1408d0fd0 writes only items/capacity and
   allocates capacity*0x48 zeroed elements; elements are indexed directly
   (stride-0x48 walk, r12 += 0x48). AABB doubles at entry+0x18..+0x40 are
   therefore real and do not overlap any head/count. Supersedes the
   session-9 TYPES-K overlap caveat. Element stride 0x48 first qword =
   geometry container object pointer (set by 0x14020ff20). */
struct k_mesh_geometry_event_container {
    void *vptr;              /* 0x140b772e8 c_resource_object_geometry (2 slots) */
    void *geometry_08;       /* mm_resource_geometry* (1b2d10 result), filled by create-event execute */
};
/* Deferred geometry events (alloc 0x10 create / 0x28 vertex+index).
   Common: [+0x08] = container. Vertex/index: [+0x10] buf, [+0x18] len,
   [+0x20] count (vertex or index), [+0x24] vertex stride 0x1c (vertex
   event only; index event +0x24 is uninitialised malloc garbage and is
   never read by its execute 0x14020f670). Executes swap buf/len into the
   geometry CPU buffers: vertex -> +0x28/+0x30, count->+0x4c, stride->+0x48;
   index -> +0x38/+0x40, count->+0x50. Null geometry -> silent no-op. */
struct k_named_mesh_entry_58_v2 {
    uint8_t loaded_byte_00;
    uint8_t pad01[7];
    struct k_mesh_geometry_event_container **sub_items_08; /* +0x08 sized array, capacity at +0x10 */
    uint32_t sub_capacity_10;
    uint32_t pad14;
    double aabb_min_18[3];   /* +0x18 */
    double aabb_max_30[3];   /* +0x30 */
    void *name_buf_48;
    uint32_t name_len_50;
    uint32_t pad54;
};

/* Session 11 (2026-12-09): geometry resource group at mgr+0x180
   (stride-0x60 group, session 8). Pending list at +0x180, done list
   +0x198, unload list +0x1b0, sorted pointer ring +0x1c8
   {items+0x1c8, cap+0x1d0, head+0x1d4, count+0x1d8}. Vertex/index
   executes insert the geometry ptr into the +0x1c8 ring via
   sorted_pointer_ring_insert_unique 0x1408bce20 (binary search by
   pointer value, dedup; no file I/O). Container slot1
   c_resource_object_geometry::release_geometry_ref 0x14020f140 calls
   resource_node_release_ref_and_move_list 0x1408d7ef0(mgr+0x180,
   geometry): refcount [geometry+8]--; at zero, remove ptr from the
   +0x1c8 sorted ring and move node done->unload (0x1401ad130) or
   pending->delete (0x1401ad1a0) by owner field [node+0x20]. */

/* Session 12 (2026-12-09): deferred-event owner objects and their consumer.
   c_application_state_game embeds TWO owner structs 0x30 apart at
   this+0xce5a0 and this+0xce5d0 (drained by 0x14084df30 stop+drain /
   0x14084e0f0 drain+start). Each owner is 0x30: event pointer-ring at +0x00
   {items,cap,head,count} (pushed by 0x14020ff20/0x1408f74b0/0x14020fff0) and
   an aux pointer-ring at +0x18 — the +0x18 ring of the ce5a0 owner is the
   named-mesh registry searched by 0x14020f8a0 (dedup); ce5d0 owner is passed
   as rcx to 0x14020f8a0 by 0x1405e7b20's 43-iteration loop, ce5a0 owner as
   r8 to mesh builder 0x1406b20c0 by factory 0x14084b0d0. Consumer executes
   slot1(elem, this+8, ring) for every element (count re-read each iteration,
   NO budget cap), then clears the ring via 0x14089da60. Two further owners
   are pointed to by inner-app fields [inner+0x5b8]/[inner+0x5c0] with their
   rings at owner+0xe80 (identity open, C lane); after drain+clear the
   pointer field is released via 0x14089e2d0(&field, 0). */
struct k_deferred_event_owner_30 {
    void **event_items;      /* +0x000 event ring items */
    uint32_t event_cap;      /* +0x008 */
    uint32_t event_head;     /* +0x00c */
    uint32_t event_count;    /* +0x010 re-read per iteration by drain loops */
    uint32_t pad14;
    void **aux_items;        /* +0x018 aux ring (mesh registry for ce5a0 owner) */
    uint32_t aux_cap;        /* +0x020 */
    uint32_t aux_head;       /* +0x024 */
    uint32_t aux_count;      /* +0x028 */
    uint32_t pad2c;
};
/* User-folder/temp writers added session 12 (signatures in SYMBOLS-K):
   0x1401f1ce0 (out_wide, mgr, rel_narrow, data) single unchecked fwrite "w";
   0x1401f3300 (mgr, src_obj, rel_narrow) encodes via 0x1401f3d50 first;
   0x1401f3570 (mgr, src_obj, rel_narrow, out_wide) fopen-success bool only.
   VFS writer 0x1401838e0 is binary ("wb" at 0x140ae7948) unlike the "w"
   user writers; type>=5 writes fail with no I/O, type 4 is success-noop. */

/* Session 12 (2026-12-09): deferred owner object. Two instances:
   app+0xce5a0 (factory 0x14084b0d0 passes lea at 0x14084bd6f) and
   menu state+0xbdcf8 (menu init 0x14083a7b0 passes lea at
   0x14083dab2). Layout: pointer ring at +0x00 (deferred events,
   drained by app_deferred_owner_rings_flush_all 0x14084df30 and
   deleted unexecuted by menu dtor 0x14089a5c0); registry ring at
   +0x18 (named mesh entries, session 9 dedup walk; menu ctor
   0x140898450 zeroes both at 0x1408985d1-e3); at +0x30 the app
   instance's sibling ring is flushed as app+0xce5d0, while the
   menu mesh-builder holder pointer is &owner+0x30 (state+0xbdd28)
   — aliasing unresolved. App flush also drains gated rings at
   [[app+0xce190]+0x5b8]+0xe80 and [[app+0xce190]+0x5c0]+0xe80.
   Generated-blob descriptor (0x1401f3d50): u32 seed/format at +0,
   u16 width +0x18, u16 height +0x1a; output is a k_data16 buffer
   written by 0x1401f3250 (VFS type 3 binary), 0x1401f3300 (user
   folder text), 0x1401f3570 (%TEMP% text). */
/* Session 12 reconciliation: deferred owners are 0x30-byte structs
   (ring at +0x00, aux/registry ring at +0x18); app+0xce5a0 and
   app+0xce5d0 are two sibling owners (see line-512 block above),
   and menu holder state+0xbdd28 = menu_owner+0x30 is the field
   immediately after the 0x30-byte menu owner at state+0xbdcf8.
   The 0x1401f3d50 output is a compressed encoded image blob
   (compressor 0x140182380; "thumbnails/Default_Thumbnail.png" at
   the 0x140603065 caller), not a procedural grid buffer. */

/* SESSION 14 additions:
   - Menu deferred owner at state+0xbdcf8 is CONSUMED by
     0x14083e3c0 (this=state): full-drain slot+8 executes with
     (elem, state+8, owner_ring), count re-read per iteration,
     then clear-delete via 0x14089da60. Zero E8 callers (virtual;
     vtable qwords 0x140b4da80/0x140b4da90). Producers feeding it:
     0x140546180/0x140535940, 0x140593cd0 (+0x8f75c0 single-slot),
     0x1406bccd0 (+0x2104f0 named-holder flush). Release-event
     objects use vtable 0x140b83b98 {slot0 0x140210d80 dtor,
     slot1 0x14020f1c0 unregister+delete}.
   - k_image_pixel_desc {u32 format+0 (1=gray,2=RGB,3=RGBA),
     u8* buf+8, u32 len+0x10, u16 w+0x18, u16 h+0x1a,
     u16 row_pitch_align4+0x1c}; pixel get/set index with
     Y-flip (h-1-y). PNG encoder 0x140182380 assumes RGBA8
     (row stride w*4, filter byte 0 per row, color type 6,
     bit depth 8) regardless of desc format — fmt3 producers
     only, observed.
   - UGC slot42-family setter chain in 0x1401c37b0 (ctx
     0x140cc5690): +0x150(appid 571490, arg3)->handle,
     +0x158(handle, *arg4holder) return unused,
     +0x160(handle, *arg5holder) only if arg5 string non-empty,
     +0x178(handle, ((arg6byte^1)<<1)), +0x180(handle, &stack
     {qword_array_ptr,len} copied from arg7 holder), +0x188(handle,
     *arg8holder), +0x190(handle, *arg9holder). Shapes only. */

/* SESSION 15 additions:
   - c_application_inner state pointers (offsets from inner base):
     +0x9a20 primary state ptr (splash via slot80 ctor 0x140897570
     vtbl 0x140b6c900 size 0xb20; also receives factory staging via
     transition move), +0x9a28 factory staging ptr (tick tail
     0x1408e1155 stores factory slot88 result here, selector:=0),
     +0x9a30 transition-state ptr (slot78 ctor 0x140897290 vtbl
     0x140b00550 size 0xa80, slots mostly noop 0x14008fce0 except
     slot0 0x1408de460 and +0xb8/+0xc0 0x1401413b0),
     +0x9a38 aux 0xf0 object, +0x9a40/+0x9a48 d0 objects (vtable
     0x140afd820 / b6d360), +0x9a50 selector dword (ctor=4; writers:
     tick tail :=0 at 0x1408e1276, tick sel0 :=1 at 0x1408e0ef1,
     0x1408ef6f0 :=2 at 0x1408ef7d8, tick :=3 at 0x1408e0d1c, tick
     :=4 at 0x1408e0c58). Factory 0x1408978c0 ids: 1 splash,
     2 menu (0xccbe0, ctor 0x140898450), 3 game (0xce7c0),
     4 tile_editor (0x9628), 5 (0xb8080). Menu slot+0x18
     0x14083e2a0 tail-jumps slot+0x20 0x14083e3c0 at 0x14083e3b3.
     Transition 0x14089cc00: case0 slot20-only, case1 neither,
     cases2/3/4 slot18+slot20, all before slot0 destroy of
     [9a20]/[9a28]; inner dtor 0x14089ce60 slot0-only (no drain).
   - PNG producers (all format 3 by construction; encoder
     0x140182380 assumes RGBA8): Default_Thumbnail.png via
     0x1401f3300 (602cb0 tex-dims desc; 7bcb40/7dda90 via
     0x1407be050/0x1407dd9d0 512x512 helpers); workshop_preview.png
     via 0x1401f3570 %TEMP% + re-encode (7c4720, 7fdf70ea, 824490,
     840b50 x2) and VFS via 0x1401f3250/0x1401838e0; tile_color.png
     via direct 0x1401f3d50 from embedded desc at mgr+0xb5228
     (fmt3 1024x1024 init at 0x140884da3/db3 in tile-editor
     slot10 fn 0x140884d40). Blend helper 0x1406038a0 loops fixed
     512x512 (0x140603e9f/ead) into caller desc via unchecked
     get/set 0x140193150/0x1401932c0 — OOB if caller desc <512
     (placeholder_file.txtr desc is 128x128, file-verified). */

/* SESSION 18 additions:
   - k_bin_sidecar_blob layout (user-folder <name>.bin):
       +0x00  uint8_t  md5_of_compressed_payload[16]  (written/checked by
              0x140184de0; NOT a name hash)
       +0x10  uint32_t original_length                (r14d in writer)
       +0x14  uint8_t  deflate_payload[]              (0x14017d880 output)
     reader 0x1401f16f0 requires blob size >= 0x14, verifies the MD5, then
     inflates the payload into out_buf via 0x14017dd50.
   - MD5 helper 0x140184de0 signature: (src=rcx, len=rdx, digest16=r8).
   - deflate helpers 0x14017d880 (compress) / 0x14017dd50 (inflate) share
     the PNG deflate init/process cores (0x1401821b0 / 0x140181e80). */
