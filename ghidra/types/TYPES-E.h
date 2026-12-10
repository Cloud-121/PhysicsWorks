/* Worker E recovered layouts (2026-12-08). Plain C, no includes.
   Offsets are byte offsets from object base; only evidenced fields are named. */

/* Open-addressing hash container used throughout c_scene_tile_definition
   (erase at 0x14056bcf0, clear at 0x14056f350) and vehicle component maps.
   Bucket index = (hash_offset + probe) % capacity, computed with a 32-bit
   div (capacity is NOT assumed power-of-two), e.g. 0x14056bd52-0x14056bd59. */
struct e_hash_container {
    void** buckets;        /* +0x00 bucket pointer array */
    uint32_t capacity;     /* +0x08 modulo divisor for bucket index */
    uint32_t hash_offset;  /* +0x0c added to probe index before modulo */
    uint32_t size;         /* +0x10 live element count */
    uint32_t _pad_14;      /* +0x14 (infilled to 0x18 stride) */
};                         /* size 0x18 */

/* c_scene_tile_definition: vtable @ 0x140b788f0 (slot0 0x14056f350,
   slot1 0x14056bcf0, slot2 0x14056e270), COL 0x140be59f0, TD 0x140cd0b30.
   Scalar tail from slot2 (0x14056e270) setter thunks 0x14056e820-0x14056e880. */
struct e_scene_tile_definition {
    void* vtable;                                  /* +0x00 */
    uint8_t _pad_08[8];                            /* +0x08 unknown */
    struct e_hash_container containers[24];        /* +0x10 .. +0x250 approx:
                                                      count inferred from 24 clear
                                                      blocks in slot0; slot1 shows
                                                      20 shrink calls - verify */
    uint8_t _gap_250[0x28];                        /* +0x250 .. +0x278 unknown */
    uint8_t has_island;                            /* +0x278 bool, thunk 0x14056e850 */
    uint8_t is_volcanic;                           /* +0x279 bool, thunk 0x14056e860 */
    uint16_t _pad_27a;                             /* +0x27a */
    float island_sea_floor_height;                 /* +0x27c float, thunk 0x14056e820 */
    int32_t tile_type;                             /* +0x280 enum: 0 none, 1 player,
                                                      2 uninhabited, 3 civilian,
                                                      4 hospital, 5 science, 6 police,
                                                      7 oil rig, 8 brinkfield,
                                                      9 airport, 10 wind turbine,
                                                      11 wind farm (lea edx values in
                                                      slot2; 0 inferred for none) */
    uint8_t is_purchasable;                        /* +0x284 bool, thunk 0x14056e870 */
    uint8_t _pad_285[3];                           /* +0x285 */
    int32_t purchase_cost;                         /* +0x288 int, thunk 0x14056e880 */
};                                                 /* size >= 0x28c */

/* Partial context passed as arg3 (r8) to vehicle component virtual_608
   (slot76) implementations 0x140328750 / 0x14032b8c0 / 0x14032d590. */
struct e_vehicle_component_write_context {
    uint8_t _pad_00[0x10];   /* +0x00 unknown */
    void* queue_object;      /* +0x10 wrapper C 0x14032d590 pops front int from
                                object here (its +0x08/+0x10/+0x14 fields) */
    void* data_object;       /* +0x18 rcx target of field setters in 0x140328750 */
    int32_t mode;            /* +0x20 0 = logic-slot helper path, 1 = child loop */
    uint8_t flag_24;         /* +0x24 gates base-impl entry path (0x14032879c) */
    uint8_t _pad_25[3];      /* +0x25 */
};                           /* partial, size >= 0x28 */

/* Partial c_scene_vehicle_component_base layout evidenced by virtual_608
   base impl 0x140328750. Derived classes extend this (e.g. custom_name
   string at +0xa8 in transmission_line/ladder/dynamic_base/buoyancy and
   extended_base/fire/basic_dynamic/lua_base wrappers; child container at
   +0xb8/+0xc0/+0xc4/+0xc8 in wrapper-C classes). */
struct e_vehicle_component_base_partial {
    void* vtable;            /* +0x00 */
    float damage;            /* +0x08 value ptr for "damage" field, 0x14032acaa */
    uint32_t field_10;       /* +0x10 tested != 0 at 0x1403287ac */
    uint8_t _pad_14[0x1c];   /* +0x14 */
    uint32_t rotation_source[4]; /* +0x30 value ptr for "rotation", 0x1403287ea
                                    (exact type unconfirmed) */
};                           /* partial */

/* --- 2026-12-08 session 2 corrections (supersede e_scene_tile_definition
   containers[24] contiguous guess above). ctor 0x140565160 + reset
   0x140566920 enumerate exactly 24 containers; reset calls clear
   0x14089da60 on each. Tiles on disk: rom/data/tiles/*.xml (1951 files,
   <definition is_island=...> with meshes/physics/lights/logic/train_tracks
   sections) are the contents of these per-category containers. */
struct e_scene_tile_definition_v2 {
    void* vtable;                                  /* +0x00 0x140b788f0 */
    uint32_t field_08;                             /* +0x08 zeroed in ctor */
    struct e_hash_container containers_a[10];      /* +0x10,+0x28,+0x40,+0x58,
                                                      +0x70,+0x88,+0xa0,+0xb8,
                                                      +0xd0,+0xe8 (step 0x18) */
    uint8_t flag_100;                              /* +0x100 =1 in ctor
                                                      (@0x140565284 movb $1,0x18(rax)
                                                      with rax=this+0xe8) */
    uint8_t _pad_101[7];
    struct e_hash_container containers_b[14];      /* +0x108,+0x120,+0x138,
                                                      +0x150,+0x168,+0x180,
                                                      +0x198,+0x1b0,+0x1c8,
                                                      +0x1e0,+0x1f8,+0x210,
                                                      +0x228,+0x240 (step 0x18) */
    void* str_a_ptr;                               /* +0x258 freed in reset if len!=0 */
    uint32_t str_a_len;                            /* +0x260 */
    uint32_t _pad_264;
    void* str_b_ptr;                               /* +0x268 */
    uint32_t str_b_len;                            /* +0x270 */
    uint32_t _pad_274;
    uint8_t has_island;                            /* +0x278 */
    uint8_t is_volcanic;                           /* +0x279 */
    uint16_t _pad_27a;
    float island_sea_floor_height;                 /* +0x27c default -6.0f in reset */
    int32_t tile_type;                             /* +0x280 */
    uint8_t is_purchasable;                        /* +0x284 */
    uint8_t _pad_285[3];
    int32_t purchase_cost;                         /* +0x288 */
};                                                 /* size >= 0x28c */

/* Compact per-tile state struct filled by 0x140572640 from a
   c_scene_tile_definition (rcx = out). Only evidenced offsets named. */
struct e_tile_state_partial {
    uint8_t _pad_00[0xbc];
    uint8_t has_island;                            /* +0xbc <- tile+0x278 */
    uint8_t is_volcanic;                           /* +0xbd <- tile+0x279 */
    uint16_t _pad_be;
    float island_sea_floor_height;                 /* +0xc4 <- tile+0x27c (bit copy) */
    int32_t tile_type;                             /* +0xc8 <- tile+0x280 */
    uint8_t is_purchasable;                        /* +0xcc <- tile+0x284 */
    uint8_t _pad_cd[3];
    int32_t purchase_cost;                         /* +0xd0 <- tile+0x288 */
};                                                 /* partial, size >= 0xd4 */

/* c_vehicle_logic_slot_bool (input_bool vt 0x140b7f8e8 / output_bool vt
   0x140b5f458 share slot16 impl 0x1402ec5e0). These objects are the
   children in the +0xb8 hash container of extended_base/fire/
   basic_dynamic/lua_base vehicle components (wrapper C 0x14032d590 and
   helper 0x14032d700 call their slot16 = vtable+0x80). */
struct e_vehicle_logic_slot_bool_partial {
    void* vtable;                                  /* +0x00 */
    uint32_t editor_connected;                     /* +0x08 int field
                                                      "editor_connected"
                                                      (0x140b63078) */
    uint8_t _pad_0c[0xc];
    uint8_t value;                                 /* +0x18 bool field
                                                      "value" (0x140b924e8) */
};                                                 /* partial */

/* --- 2026-12-08 session 3 (23:10 UTC): named tile containers + map geometry.
    Exchange fn 0x1405672b0 + helpers 0x14091ab30..0x140920fb0 (list tag /
    singular child tag literals in each helper) name every container.
    Exchange ORDER differs from memory order at +0x1e0 (before +0x1b0). */
struct e_scene_tile_definition_v3 {
    void* vtable;                                  /* +0x00 0x140b788f0 */
    uint32_t field_08;
    struct e_hash_container meshes;                /* +0x10 helper 0x14091ab30 */
    struct e_hash_container physics_objects;       /* +0x28 helper 0x14091af40 */
    struct e_hash_container physics_meshes;        /* +0x40 helper 0x14091b380;
                                                      NOT erased by slot1 */
    struct e_hash_container physics_dynamics;      /* +0x58 helper 0x14091b7c0 */
    struct e_hash_container lights_omni;           /* +0x70 helper 0x14091bc90 */
    struct e_hash_container lights_spot;           /* +0x88 helper 0x14091c1c0 */
    struct e_hash_container lights_tube;           /* +0xa0 helper 0x14091c670 */
    struct e_hash_container screens;               /* +0xb8 helper 0x14091cb90 */
    struct e_hash_container edit_areas;            /* +0xd0 helper 0x14091cfc0 */
    struct e_hash_container interactables;         /* +0xe8 helper 0x14091d420 */
    uint8_t flag_100;                              /* +0x100 =1 in ctor */
    uint8_t _pad_101[7];
    struct e_hash_container door_logic_nodes;      /* +0x108 helper 0x14091d7c0 */
    struct e_hash_container light_logic_nodes;     /* +0x120 helper 0x14091db60 */
    struct e_hash_container rotation_logic_nodes;  /* +0x138 helper 0x14091dfa0 */
    struct e_hash_container hangar_door_logic;     /* +0x150 helper 0x14091e3e0 */
    struct e_hash_container audio_logic_nodes;     /* +0x168 helper 0x14091e850 */
    struct e_hash_container tile_markers;          /* +0x180 helper 0x14091ebf0 */
    struct e_hash_container mission_zones;         /* +0x198 helper 0x14091f020 */
    struct e_hash_container ladders;               /* +0x1b0 helper 0x14091f980 */
    struct e_hash_container perches;               /* +0x1c8 helper 0x14091fe00 */
    struct e_hash_container dynamic_markers;       /* +0x1e0 helper 0x14091f520
                                                      (exchanged BEFORE ladders) */
    struct e_hash_container fires;                 /* +0x1f8 helper 0x140920260 */
    struct e_hash_container train_tracks;          /* +0x210 helper 0x140920730 */
    struct e_hash_container volcano_markers;       /* +0x228 helper 0x140920b90 */
    struct e_hash_container mineral_rocks;         /* +0x240 helper 0x140920fb0 */
    void* str_a_ptr;                               /* +0x258 */
    uint32_t str_a_len;                            /* +0x260 */
    uint32_t _pad_264;
    void* str_b_ptr;                               /* +0x268 */
    uint32_t str_b_len;                            /* +0x270 */
    uint32_t _pad_274;
    uint8_t has_island;                            /* +0x278 "is_island" */
    uint8_t is_volcanic;                           /* +0x279 "is_volcanic" */
    uint16_t _pad_27a;
    float island_sea_floor_height;                 /* +0x27c "sea_floor_height",
                                                      default -6.0f global 0x140bb539c
                                                      via exchange 0x1405672b0 */
    int32_t tile_type;                             /* +0x280 */
    uint8_t is_purchasable;                        /* +0x284 "is_purchasable" */
    uint8_t _pad_285[3];
    int32_t purchase_cost;                         /* +0x288 "purchase_cost" */
};                                                 /* size >= 0x28c */

/* Map-geometry source struct (local at rbp+0xa0 in loader 0x140575c50;
   exchanged by 0x140564ba0, populated from *_map_geometry.bin bytes —
   bin container format itself NOT decoded, see PROGRESS-E 23:10 #3). */
struct e_map_geometry_layer_pair {
    struct e_hash_container verts;   /* +0x00 elements 12 B (3 dwords),
                                        convert 0x140564260: (%rdx,%r8,4) r8=idx*3 */
    struct e_hash_container aux;     /* +0x18 elements u16 values,
                                        convert: movzwl (%rax,%rcx,2) @0x140564334 */
};                                   /* size 0x30 */

struct e_map_geometry_source {
    struct e_map_geometry_layer_pair fill;        /* +0x00 */
    struct e_map_geometry_layer_pair grass;       /* +0x30 */
    struct e_map_geometry_layer_pair sand;        /* +0x60 */
    struct e_map_geometry_layer_pair holes;       /* +0x90 */
    struct e_map_geometry_layer_pair snow;        /* +0xc0 */
    struct e_map_geometry_layer_pair gravel;      /* +0xf0 */
    struct e_map_geometry_layer_pair rock;        /* +0x120 */
    struct e_map_geometry_layer_pair shallows_0;  /* +0x150 */
    struct e_map_geometry_layer_pair shallows_1;  /* +0x180 */
    struct e_map_geometry_layer_pair shallows_2;  /* +0x1b0 */
    struct e_map_geometry_layer_pair shallows_3;  /* +0x1e0 */
    struct e_hash_container contours_0;           /* +0x210 elems 20 B (5 dwords) */
    struct e_hash_container contours_1;           /* +0x228 */
    struct e_hash_container contours_2;           /* +0x240 */
    struct e_hash_container contours_3;           /* +0x258 */
    struct e_hash_container contours_4;           /* +0x270 */
    struct e_hash_container contours_5;           /* +0x288 */
    struct e_hash_container contours_6;           /* +0x2a0 */
    struct e_hash_container contours_7;           /* +0x2b8 */
    struct e_hash_container contours_8;           /* +0x2d0 */
    struct e_hash_container contours_9;           /* +0x2e8 */
};                                   /* size >= 0x300 */

/* Loaded-tile wrapper allocated by 0x140575c50 (mov $0x3f0,%ecx @0x1405760f0),
   inserted into registry hash container. Converted dest handles are
   0x10-byte objects (exact fields unconfirmed; -1 sentinel records are
   temp-side in converters 0x140564260/0x140564670). */
struct e_loaded_tile {
    uint8_t name_str[0x10];          /* +0x00 MSVC string (ptr/len/cap) */
    struct e_scene_tile_definition_v3 definition; /* +0x10 ctor 0x140565160 */
    uint8_t layer_dests[7][0x10];    /* +0x2a0 fill..rock dests (zeroed) */
    uint8_t shallows_dests[4][0x10]; /* +0x310 shallows_0..3, constructed
                                        via 0x14095c9f8 count=4 @0x1405761bf */
    uint8_t contour_dests[10][0x10]; /* +0x350 contours_0..9, constructed
                                        via 0x14095c9f8 count=10 @0x1405761dd */
};                                   /* size 0x3f0 */

/* --- 2026-12-08 session 4 corrections/additions.
    CORRECTION to v3 above: container +0x40 physics_meshes IS erased by
    slot1 0x14056bcf0, via helper 0x1402aa840 (getter slot 0x48 block;
    callsite rcx=tiledef+0x28 @0x14056cafb, helper container base =
    rcx+0x18). Container +0x28 physics_objects is erased only by the
    inline getter-0x50 block. The other 3 helper blocks take the
    container pointer directly: +0x58 physics_dynamics (0x1402ac410),
    +0x1b0 ladders (0x1405139d0), +0x210 train_tracks (0x140516060,
    multi-fragment, also cleans elem+0x200 inner container). */

/* Vehicle component int-array tail (base inline ctor in factory ids
   0/9 @0x1404bb8c1/0x1404bbaff; resize fn 0x140327de0). */
struct e_vehicle_component_array_tail {
    void* definition;        /* +0x58 (slot1 init stores def; slot80
                                reads [definition+0x58] count) */
    int32_t array_default;   /* +0x60 init -1 (qword -1 at +0x60 and
                                +0x68 in inline base ctor) */
    int32_t field_64;        /* +0x64 init -1, unconfirmed role */
    int32_t field_68;        /* +0x68 init -1, unconfirmed role */
    int32_t field_6c;        /* +0x6c init -1, unconfirmed role */
    int32_t* array_values;   /* +0x70 realloc'd by 0x140327de0 */
    int32_t array_count;     /* +0x78 current count */
};                           /* partial at +0x58..0x7c */

/* Per-quadrant height patch built by 0x1402c4220, sampled by
   0x1402c48f0. Array of 4 x 0x168 B on stack in the sampler. */
struct e_tile_height_patch {
    uint8_t _pad_00[0x10];
    float* grid;             /* +0x10 float grid ptr (free/alloc'd in
                                0x1402c4220; [patch+0x10] read as r8 in
                                sampler @0x1402c4b04) */
    uint32_t tag;            /* +0x18 set 9 in fill @0x1402c42d9 */
    uint32_t _pad_1c;
    float bound_max;         /* +0x20 init 0x7f7fffff @0x1402c42f1 */
    float bound_min;         /* +0x24 init 0xff7fffff @0x1402c42f8 */
    uint8_t _pad_28[0xa8];
    double base_height;      /* +0xd0 added after bilinear lerp
                                @0x1402c4b4c (cvtpd2ps) */
};                           /* size 0x168 */

/* Placement record stored by tile_placement_insert_state 0x140577860
   when state+0xbc (has_island) != 0, via allocator 0x1408d4490 on
   subobject [arg+0x88] @0x140577b18-0x140577b74. */
struct e_tile_placement_record {
    int32_t grid_x;          /* +0x00 pair qword store @0x140577b40 */
    int32_t grid_y;          /* +0x04 */
    float world_x;           /* +0x08 (float)grid_x * 4.0 (global
                                0x140bb4908) @0x140577b4b */
    float world_y;           /* +0x0c (float)grid_y * 4.0 @0x140577b5b */
    int32_t sea_floor_bits;  /* +0x10 bit copy of state+0xc4
                                (island_sea_floor_height) @0x140577b6d */
};                           /* size >= 0x14 */

/* --- 2026-12-08 session 5 additions: height points, patches v2, host tile
    entry array, compact tile state (0xe8), pseudo-data tile task (0x108). */

/* 20-byte height point: element of the hash containers fed to
   tile_height_patch_fill_for_sampling 0x1402c4220 (arg4 directly) and
   tile_ocean_floor_sample_height 0x1402c48f0 (via entry+0x88).
   Fill copies +0/+8/+0xc/+0x10 verbatim into its local list, zeroes +4
   @0x1402c43fb-0x1402c4403, and uses +8/+0xc as (x,z) floats compared
   against (grid_x,grid_y) patch centres, +0x10 as the height value in
   the weighted average @0x1402c46e6. NOT a map-geometry layer elem
   (12 B) nor contour elem (20 B but different field use in
   map_geometry_contour_convert 0x140564670) - source container writer
   for entry+0x88 still unfound. */
struct e_tile_height_point {
    uint32_t field_00;       /* +0x00 copied, role unconfirmed */
    uint32_t field_04;       /* +0x04 ignored by fill (dest zeroed) */
    float x;                 /* +0x08 */
    float z;                 /* +0x0c */
    float height;            /* +0x10 */
};                           /* size 0x14 */

/* Height patch v2 (supersedes e_tile_height_patch grid note): grid at
   +0x10 is exactly 3x3 floats (alloc 0x24 B @0x1402c42e0-0x1402c42ed in
   fill; tag 9 at +0x18). Post-build 0x1402c4bc0 writes three doubles
   at +0xc8/+0xd0/+0xd8 @0x1402c5149-0x1402c515b and shifts a 0x80-byte
   block from +0x68 to +0xe8 @0x1402c5180-0x1402c5190. Sampler reads
   only grid[base + {0,1,3,4}] + (float)patch+0xd0. */
struct e_tile_height_patch_v2 {
    void* mesh_subobject;    /* +0x00 ([patch] in post 0x1402c4bc0) */
    uint8_t _pad_08[8];
    float grid[9];           /* +0x10 3x3, centred (min+max)/2 removed */
    uint32_t tag;            /* +0x18 = 9 */
    uint32_t _pad_1c;
    float bound_min;         /* +0x20 (post-centre) */
    float bound_max;         /* +0x24 (post-centre) */
    uint8_t _pad_28[0xa0];   /* to +0xc8 */
    double origin_a;         /* +0xc8 written by post (xmm9) */
    double base_height;      /* +0xd0 = centre - 150.0f, added in sampler */
    double origin_b;         /* +0xd8 written by post (xmm7) */
};                           /* size 0x168 in sampler arrays */

/* Host runtime tile entry: element of array at [host+0x64b8] (or
   [host+0x40] in the 0x1405842b0-shaped host), stride 0x270.
   Index = [host+0x64c4] % [host+0x64c0] (or +0x4c % +0x48) - remainder
   only, world-independent (divl with edx=0 @0x140732f70).
   Lookup 0x140578f80 uses bounds +0x28..+0x34 and the spatial
   container whose root array is at +0x08. */
struct e_host_tile_entry {
    uint8_t _pad_00[8];
    void* spatial_root;      /* +0x08 quadtree child ptrs region
                                (lookup passes entry+8 + sign offsets) */
    uint8_t _pad_10[0x18];
    int32_t bound_x_lo;      /* +0x28 */
    int32_t bound_y_lo;      /* +0x2c */
    int32_t bound_x_hi;      /* +0x30 (local-coord origin in lookup) */
    int32_t bound_y_hi;      /* +0x34 */
    uint8_t _pad_38[0x50];
    struct e_hash_container height_points; /* +0x88 elems 20 B,
                                sampler container (unpopulated source
                                still unfound) */
    uint8_t _pad_a0[0x1d0];
};                           /* size 0x270 */

/* Compact tile state, alloc exactly 0xe8 (ctor 0x140572260; callers
   0x1405796a6, 0x14057b0c9, 0x14057b386). Supersedes/extends
   e_tile_state_partial. Inserted into placement table by
   0x140579670 (spatial container at table+0x08, pointer container at
   table+0x70: buckets@+0x70 cap@+0x78 off@+0x7c size@+0x80;
   table origin ints +0x30/+0x34, table double +0x38 -> state+0x18). */
struct e_tile_compact_state {
    void* field_00;          /* +0x00 zeroed by ctor */
    uint8_t flag_08;         /* +0x08 */
    uint8_t _pad_09[3];
    int32_t grid_x;          /* +0x0c */
    int32_t grid_y;          /* +0x10 */
    uint8_t _pad_14[4];
    double table_value;      /* +0x18 ([table+0x38] at ctor callers) */
    uint8_t _pad_20[0x9c];   /* +0x20.. includes container at +0xa0
                                filled by 0x1405723a0 (160 B elems) */
    uint16_t has_island_word;/* +0xbc (byte +0xbc used @0x140577b23) */
    uint16_t _pad_be[2];
    float island_sea_floor_height; /* +0xc4 default -6.0f in ctor;
                                <- tiledef+0x27c via 0x140572640 */
    int32_t tile_type;       /* +0xc8 */
    uint16_t purchasable_word;/* +0xcc */
    uint16_t _pad_ce;
    int32_t purchase_cost;   /* +0xd0 */
    uint8_t _pad_d4[4];
    uint8_t name_str[0x10];  /* +0xd8 MSVC string (ptr/len/cap) */
};                           /* size 0xe8 */

/* c_pseudo_data_tile::thread_task_load_file_to_simulating task object,
   alloc 0x108 (callers 0x140575251, 0x14057591f). Vtable 0x140b92528
   (slot0 destroy 0x140575a40, slot1 build patches 0x140572130).
   Ctor 0x140571f30 copies a caller-supplied 20 B-elem container into
   +0xe8 verbatim - that container (stack arg6 at ctor callers) is the
   height-point source for the PRECOMPUTED patch path; which
   map-geometry dest feeds it is still open. NOTE: string/container
   offsets (+0xc8/+0xd8/+0xe8) coincide with compact-state offsets by
   layout similarity only - this is a different 0x108 object. */
struct e_pseudo_data_tile_task {
    void* vtable;            /* +0x00 0x140b92528 */
    uint8_t _pad_08[0x58];   /* +0x60 secondary subobject (vptr
                                0x140b10258, ctor calls 0x14095ebec) */
    void* field_b0;          /* +0xb0 byte stored @0x140571f9e */
    uint8_t _pad_b1[7];
    void* arg2_ptr;          /* +0xb8 ([task+0xb8] = build arg) */
    void* large_tile;        /* +0xc0 (tiledef at +0x10, patches at
                                +0x2a0 stride 0x168, ints +0x910/+0x914) */
    uint8_t name_str_a[0x10];/* +0xc8 string (566ac0 r8 arg) */
    uint8_t name_str_b[0x10];/* +0xd8 string (566ac0 r9 arg) */
    struct e_hash_container height_points; /* +0xe8 20 B elems */
    int32_t field_100;       /* +0x100 stack int from ctor arg */
    uint32_t _pad_104;
};                           /* size 0x108 */

/* --- 2026-12-08 session 6 additions --- */

/* 20-byte height point (fill/sampler/57cdf0 copy/ctor 571f30 copy).
   +0/+4 are ALSO used as integer cell coords by bitmap splat
   0x14057d1e0 (edx=[elem+0], r8d=[elem+4] @0x14057cf81) - i.e. the
   first two dwords are grid/cell ints, +8/+0xc floats in fill arg
   framing (session 5). Do not assume float x/z at +8/+0xc for the
   bitmap path; both framings read the same 20 B record. */
struct e_height_point_20 {
    uint32_t cell_or_key_0;  /* +0x00 */
    uint32_t cell_or_key_4;  /* +0x04 (fill: unused) */
    float field_8;           /* +0x08 */
    float field_c;           /* +0x0c */
    float height;            /* +0x10 (preset -10.0f 0xc1200000 on
                                insert, overwritten by source copy) */
};                           /* size 0x14 */

/* Host tile entry, stride 0x270, array at [host+0x40] (cap +0x48,
   off +0x4c; idx=(off)%cap form in 0x14057cdf0/0x1405891f0) and
   separately [host+0x64b8] (cap +0x64c0, idx +0x64c4 in Lua path
   0x140732f60) - same stride/bounds shape, possible same allocation
   via two host wrappers, unproven. Extends e_tile_entry_270 from
   session 5: +0x70 holder-ptr hash container (buckets@+0x70
   cap@+0x78 off@+0x7c size@+0x80), +0x88 height-point container
   (buckets@+0x88 cap@+0x90 off@+0x94 size@+0x98; WRITER
   0x14057cdf0), +0x1a8 int countdown (5797b0 decrements, sets 5),
   +0x1b0 ptr-pair queue container (5797b0 drains via 578f80),
   +0x1c8 mutex object (95e8d0 lock, +0x98/+0x9c counters, +0x50
   inner via 95ec38 @0x140579850). Spatial tree root at +0x08
   (578f80/57cfc0 delegate to 0x1408e2770(rcx=entry+8-quadrant)). */
struct e_host_tile_entry_270_v2 {
    uint8_t _pad_00[0x08];
    void* spatial_root_08;   /* +0x08 (quadrant children at +0/+8) */
    uint8_t _pad_10[0x18];
    int32_t bound_x_hi_28;   /* +0x28 (half=(this-centre)>>1) */
    int32_t bound_y_hi_2c;   /* +0x2c */
    int32_t centre_x_30;     /* +0x30 */
    int32_t centre_y_34;     /* +0x34 */
    uint8_t _pad_38[0x38];
    struct e_hash_container holder_ptrs; /* +0x70 ptr elems */
    struct e_hash_container height_points; /* +0x88 20 B elems */
    uint8_t _pad_a0[0x108];
    int32_t countdown_1a8;   /* +0x1a8 */
    uint32_t _pad_1ac;
    struct e_hash_container pair_queue;  /* +0x1b0 ptr elems */
    uint8_t _pad_1c8[0x18];  /* +0x1c8 mutex object inline */
};                           /* size 0x270 (approx tail) */

/* Large pseudo-tile object, alloc 0x930 (ctor 0x140570800). */
struct e_large_pseudo_tile_930 {
    uint8_t name_str_00[0x10]; /* +0x00 MSVC string */
    struct e_scene_tile_definition_v3 tiledef; /* +0x10 */
    struct e_tile_height_patch patches[4]; /* +0x2a0 stride 0x168
                                (session 5 patch shape: grid ptr
                                +0x10, tag +0x18, base double +0xd0) */
    uint8_t _pad_828[0x18];
    struct e_large_tile_subobj_840 sub_840; /* +0x840 */
    int32_t grid_x_910;      /* +0x910 */
    int32_t grid_y_914;      /* +0x914 */
    float seed_noise_a_918;  /* +0x918 (571690 seed 83547384) */
    float seed_noise_b_91c;  /* +0x91c (571690 seed 13454268) */
    void* found_entry_920;   /* +0x920 (570ba0 match ptr / 0 after
                                5710c0; also 5710c0 sets 0) */
    uint8_t flag_928;        /* +0x928 */
};                           /* size 0x930 */

/* Subobject at large-tile +0x840 (ctor 0x140570800 zeroes with
   rcx=obj+0x840): byte +0x90=1 (rel), double 0 @+0x98 rel,
   int 0 @+0xa0 rel, float 1024.0f (0x44800000) @+0xa4 rel,
   float 4.0f (0x40800000) @+0xa8 rel, ptr container @+0xb0 rel
   (buckets/cap/off/size at +0xb0/+0xb8/+0xbc/+0xc0 rel - drained
   by 5710c0 with elem+8 detach), grid pair @+0xc8/+0xcc rel. */
struct e_large_tile_subobj_840 {
    uint8_t _pad_00[0x78];
    struct e_hash_container ptrs_78; /* +0x78 rel (zeroed) */
    uint8_t byte_90;         /* +0x90 rel = 1 */
    uint8_t _pad_91[7];
    double field_98;         /* +0x98 rel = 0 */
    int32_t field_a0;        /* +0xa0 rel = 0 */
    float field_a4;          /* +0xa4 rel = 1024.0f */
    float field_a8;          /* +0xa8 rel = 4.0f */
    struct e_hash_container ptr_elems_b0; /* +0xb0 rel */
    int32_t grid_x_c8;       /* +0xc8 rel */
    int32_t grid_y_cc;       /* +0xcc rel */
};                           /* size 0xd0 rel */

/* Pseudo-tile holder (rcx of 573e60/575680; found via 578f80 tree).
   +0x00 state int (0,1,2,3 in 573e60 switch decomp @0x140573ff4:
   0->load-state0 @5751c2 subtype==1 gate; 1->57508d; 2->570ba0
   route @5740a4; 3->5710c0 route @57401a; 575680 states 0,1,4,5,6),
   +0x04 subtype (values 1,4,6 seen), +0x08 byte flag,
   +0x0c/+0x10 grid ints (570800 args, *1000 centres @57419a),
   +0x18 ptr (570ba0 arg14 container header ptr, copied via movsd),
   +0x20 large-tile ptr (0x1408ba390 managed), +0x28/+0x30 task ptrs
   (0x108 tasks; +0x30 task large at +0xd8, +0x28 task large at
   +0xc0), +0xbc byte (57cfc0 active check), +0xcd byte (570ba0
   type-3 loop gate @574145), +0xd8 string 16 B.
   Container at +0xa0 (buckets/cap/off/size +0xa0/+0xa8/+0xac/+0xb0)
   iterated in 575680 with 0x1402104f0 per elem when +0x98 byte==0. */
struct e_pseudo_tile_holder {
    int32_t state;           /* +0x00 */
    int32_t subtype;         /* +0x04 */
    uint8_t flag_08;         /* +0x08 */
    uint8_t _pad_09[3];
    int32_t grid_x;          /* +0x0c */
    int32_t grid_y;          /* +0x10 */
    void* field_18_ptr;      /* +0x18 */
    void* large_tile_20;     /* +0x20 -> 0x930 obj */
    void* task_28;           /* +0x28 -> 0x108 task */
    void* task_30;           /* +0x30 -> 0x108 task (alt) */
    uint8_t _pad_38[0x60];
    uint8_t flag_98;         /* +0x98 */
    uint8_t _pad_99[7];
    struct e_hash_container container_a0; /* +0xa0 */
    uint8_t _pad_b8[4];
    uint8_t active_bc;       /* +0xbc (57cfc0 check) */
    uint8_t _pad_bd[0x10];
    uint8_t flag_cd;         /* +0xcd */
    uint8_t _pad_ce[10];
    uint8_t name_str_d8[0x10]; /* +0xd8 MSVC string */
};                           /* size 0xe8 approx */

/* 0xe8 patch record (2c3400 insert; drained by 5710c0). */
struct e_patch_record_e8 {
    int32_t grid_x;          /* +0x00 */
    int32_t grid_y;          /* +0x04 */
    double matrix_4x4[16];   /* +0x08 (identity preset 1.0 at
                                +0x08/+0x28/+0x50/+0x78 then stack
                                matrix overwritten @2c3400 loop) */
    uint8_t block_a[0x30];   /* +0x88 (source elem+0x2b0) */
    uint8_t block_b[0x30];   /* +0xb8 (source elem+0x2e0) */
};                           /* size 0xe8 */

/* --- session 7 additions --- */

/* 20-byte heightpoint element (host entry+0x88 container, task+0xe8,
   event payload). Producer @0x1408536bc-0x140853703 (in fn 0x140852eb0):
   +0x00 int32 grid_x = [holder+0xc]; +0x04 int32 grid_y = [holder+0x10]
   (CORRECTION of session-5 "+4 unused"); +0x08 float = (float)grid_x*4.0f
   (global 0x140bb4908=4.0f); +0x0c float = (float)grid_y*4.0f;
   +0x10 float bits = [holder+0xc4] dword COPY (the compact-state
   sea_floor slot: state ctor -6.0f, 0x140572640 copies tiledef+0x27c
   -> state+0xc4). Insert preset +0x10=-10.0f (0xc1200000) overwritten.
   Whether host-entry holders ARE the 0x140579670 placement states
   (same +0x70 container shape) is unproven - see PROGRESS-E s7. */
struct e_heightpoint_elem_20 {
    int32_t grid_x;          /* +0x00 <- holder+0xc */
    int32_t grid_y;          /* +0x04 <- holder+0x10 */
    float x;                 /* +0x08 = grid_x * 4.0f */
    float z;                 /* +0x0c = grid_y * 4.0f */
    float h_sea_floor_bits;  /* +0x10 <- holder+0xc4 dword bit copy */
};                           /* size 0x14 */

/* Server->client event carrying heightpoints to entry+0x88.
   RTTI .?AUc_server_to_client_event_initialise_island_positions@@
   (COL 0x140bdd7f0, TD 0x140cd3930), vtable 0x140b60c00 (1 slot:
   0x1402206a0 bidirectional u16-keyed container exchange over the
   container at +0x10). Alloc 0x28 at producers 0x140229bc8 (fn
   0x140228c00) and 0x1408535a1 (fn 0x140852eb0); qword tag 0x43 at +8
   is the server->client direction's type 67 (dispatcher jump table
   0x1408682bc in fn 0x14085f6a0). Distinguish from the client->server
   tag 0x43 class c_client_to_server_request_strike_lightning
   (vt 0x140b86680, COL 0x140beecc0, TD 0x140cd3c00, alloc 0x10). */
struct e_event_initialise_island_positions {
    void* vtable;                            /* +0x00 0x140b60c00 */
    uint64_t type_tag;                       /* +0x08 = 0x43 */
    struct e_hash_container heightpoints;    /* +0x10, elems 0x14 B */
};                                           /* size 0x28 */

/* Height patch mesh fields (0x168 patch; 0x1402c52a0 builds into
   +0x28/+0x38 from the +0x10 float[9] grid written by 0x1402c4220).
   +0x00 subobject ptr, +0x10 grid ptr (3x3 floats, alloc 0x24 in fill),
   +0x18 tag int, +0x20/+0x24 bounds floats, +0x28 mesh-holder
   subobject (0x14020ff20 init from arg2 @0x1402c532a), +0x38 local
   mesh container copied in by 0x1408d45a0 @0x1402c584c (verts 28 B:
   x@+0, grid-y@+4, z@+8, dword 0xff337689@+0xc, normal xyz@+0x10;
   u16 indices 0..0x17), +0xc8/+0xd0/+0xd8 origin doubles (only the
   0x1402c4bc0 post path writes these; 0x1402c52a0 does not). */

/* --- 2026-12-08 session 8 additions/corrections --- */

/* CORRECTION to e_pseudo_tile_holder / e_tile_compact_state above:
   they are ONE struct. Placement builder (0x140577860 via
   0x140579670) creates it, runtime processors (0x140573e60 /
   0x140575680 via entry+0x70 container) consume it. Field +0x18 is
   a DOUBLE (entry+0x38 copy at creation), NOT a pointer: the
   movsd in 0x140573e60 @0x1405740e1 forwards it as double arg14
   to 0x140570ba0, which forwards it to 0x140565420 where it is
   added to element +0x70 (Y) in the reposition triple
   (@0x1405654fb). 0x140572640 likewise takes &entry+0x38 as arg6
   and dereferences it as a double translation component.
   Subtype field +0x04 values: 0 (builder/57afc0), 1 (direct
   573e60 state0 gate), 4 (57b280 / threaded 575680 gate),
   6 (5797b0 queue drain marks for removal; 575680 converts
   subtype 6 to state 6). Removal also tests name len +0xe0==0. */
struct e_tile_holder_state {
    int32_t state;           /* +0x00 values 0..6 (573e60/575680 switches) */
    int32_t subtype;         /* +0x04 values 0,1,4,6 (see note above) */
    uint8_t flag_08;         /* +0x08 (575680/573e60 head vs +0x98 byte) */
    uint8_t _pad_09[3];
    int32_t grid_x;          /* +0x0c */
    int32_t grid_y;          /* +0x10 */
    double entry_value_18;   /* +0x18 copy of [entry+0x38] double at
                                creation (579670/57afc0/57b280) */
    void* large_tile_20;     /* +0x20 -> 0x930 obj (8ba390 managed) */
    void* task_28;           /* +0x28 -> 0x108 task */
    void* task_30;           /* +0x30 -> 0x108 task (alt) */
    struct e_hash_container elems_38; /* +0x38 (160B elems appended by
                                572640 via 8ba2b0 @0x140572839) */
    uint8_t _pad_48[0x50];
    uint8_t flag_98;         /* +0x98 */
    uint8_t _pad_99[7];
    struct e_hash_container container_a0; /* +0xa0 (buckets/cap/off/size
                                +0xa0/+0xa8/+0xac/+0xb0; 5723a0 elems,
                                iterated with 2104f0 in processors) */
    uint16_t has_island_word;/* +0xbc byte used @577b23/853660;
                                dword +0xc0 zeroed by ctor */
    uint16_t _pad_be;
    float island_sea_floor_height; /* +0xc4 ctor -6.0f; <- tiledef+0x27c
                                via 572640 (builder-created holders only;
                                57afc0/57b280 creates keep -6.0f) */
    int32_t tile_type;       /* +0xc8 <- tiledef+0x280 via 572640 */
    uint8_t purchasable_cc;  /* +0xcc <- tiledef+0x284 byte via 572640 */
    uint8_t purchased_cd;    /* +0xcd (also set directly by creators /
                                dispatcher case74 @861412) */
    uint8_t _pad_ce[2];
    int32_t purchase_cost;   /* +0xd0 <- tiledef+0x288 via 572640 */
    uint8_t _pad_d4[4];
    void* name_ptr_d8;       /* +0xd8 MSVC string data */
    int32_t name_len_e0;     /* +0xe0 (removal test ==0) */
    uint32_t name_cap_e4;    /* +0xe4 */
};                           /* size 0xe8 */

/* Host tile entry delta vs e_host_tile_entry_270_v2: +0x38 is a
   double (copied into every created holder +0x18; writer unfound -
   no movsd store to [reg+0x38] in tile-region fns by disp8/disp32
   byte scan, session 8). Pair container at +0x160 (5776a0):
   buckets@+0x160 cap@+0x168 off@+0x16c size@+0x170, qword
   grid-pair elems, dedup-inserted by dispatcher case74. */
struct e_host_tile_entry_270_v3_delta {
    uint8_t _pad_00[0x38];
    double entry_value_38;   /* +0x38 */
    uint8_t _pad_40[0x120];
    struct e_hash_container grid_pairs_160; /* +0x160 qword pairs */
};                           /* (delta only) */

/* Type-74 server->client event (dispatcher case @0x1408613bd).
   RTTI .?AUc_server_to_client_event_purchase_island@@, vt
   0x140aefce8 slot0 0x14021fde0 (exchange pair). Alloc 0x18 at
   0x1402298b2 (factory fn 228c00) and 0x14022dacc (builder
   22daa0). Opposite-direction tag 0x4a class is
   c_client_to_server_request_set_wind_direction_stepping
   (vt 0x140b75778, byte payload @+0x10) - distinguish by vtable. */
struct e_event_purchase_island {
    void* vtable;            /* +0x00 0x140aefce8 */
    uint64_t type_tag;       /* +0x08 = 0x4a */
    int32_t grid_x;          /* +0x10 */
    int32_t grid_y;          /* +0x14 */
};                           /* size 0x18 */

/* Outbound-event owner object (851de0 outer-loop elem from
   arg3+0x190 container; same type queued in 855e20). Partial:
   +0x80 u16 word id (851de0 post-loop), +0x88 name string
   (ptr@+0x88 len@+0x90), +0x98 ptr, +0xa0..+0xa3 flag bytes
   (a0 gates initial event blocks in 852eb0 @853577 and 855e20
   @8575a1 etc; a2/a3 set by [owner+0x140] presence checks in
   852eb0), +0xc0 inner-elem hash container (elem type int
   @elem+0x08, switch 1..15 in 851de0), +0x108 outbound queue
   obj ptr (queue container header at queue+0x18: buckets/
   cap/off/size @+0x18/+0x20/+0x24/+0x28), +0x118 int mode
   (851de0 sets 1 @85279c, 852eb0 sets 2 @852ef9), +0x140 ptr
   (filled by 851de0 when +0xa0!=0 via global 0x140cc56c8). */
struct e_event_owner_partial {
    uint8_t _pad_00[0x80];
    uint16_t word_id_80;     /* +0x80 */
    uint8_t _pad_82[6];
    void* name_ptr_88;       /* +0x88 */
    int32_t name_len_90;     /* +0x90 */
    uint8_t _pad_94[4];
    void* field_98;          /* +0x98 */
    uint8_t _pad_99[7];
    uint8_t flag_a0;         /* +0xa0 initial-events gate */
    uint8_t flag_a1;         /* +0xa1 */
    uint8_t flag_a2;         /* +0xa2 */
    uint8_t flag_a3;         /* +0xa3 */
    uint8_t _pad_a4[0x1c];
    struct e_hash_container inner_elems_c0; /* +0xc0 */
    void* outbound_queue_108;/* +0x108 */
    uint8_t _pad_110[8];
    int32_t mode_118;        /* +0x118 */
    uint8_t _pad_11c[0x24];
    void* field_140;         /* +0x140 */
};                           /* partial */

/* --- 2026-12-08 session 9 additions/corrections --- */

/* CORRECTION to e_vehicle_component_base_partial above: field at +0x08 is
   int32 damage (0..50), NOT float. Writer: slot4 set_damage_int
   0x140328030 { eax=min(edx,50); [this+8]=eax; } called by
   vehicle_body_apply_voxel_damage 0x1404a2de0 phase2 with
   edx=max(old-delta,0). Slot76 exchanges it via 0x1408f36c0. */
struct e_vehicle_component_damage_int {
    void* vtable;            /* +0x00 */
    int32_t damage_int;      /* +0x08 0..50, slot4 setter 0x140328030 */
};

/* Vehicle component definition voxel bounds (slot81/82 getters read from
   [comp+0x58] definition): voxel_min ints at def+0xc0/+0xc4/+0xc8
   (0x14032b3e0), voxel_max ints at def+0xcc/+0xd0/+0xd4 (0x14032b400).
   Written by definition exchange 0x140318e30 ("voxel_min"/"voxel_max"). */

/* Positive-damage queue record (48 B), appended by
   c_script_operators::add_damage_to_vehicle 0x1407330e0 into container at
   host+0x140 (grow 0x1408e5280). Consumer unfound (session 9 next step 1). */
struct e_damage_queue_record_48 {
    int32_t field_00;        /* +0x00 zero */
    int32_t vehicle_id;      /* +0x04 */
    int32_t body_index;      /* +0x08 index in body container */
    float radius;            /* +0x0c */
    float damage;            /* +0x10 Lua damage *800 (clamped input) */
    float world_x;           /* +0x14 voxel_x*0.25f@0x140bb403c - [body+0x720] */
    float world_y;           /* +0x18 voxel_y*0.25f - [body+0x724] */
    float world_z;           /* +0x1c voxel_z*0.25f - [body+0x728] */
    uint8_t _pad_20[0xc];
    uint8_t field_2c;        /* +0x2c zero */
};                           /* size 0x30 */

/* Vehicle body damage-related fields (body = [vehicle_elem+8] in
   0x1407330e0; also rbp in 0x1404a2de0 frames):
   +0x3a8 spatial-tree subobject (tree root at +8 rel; lookup 0x1408e15a0
   rcx=body+0x3a8 in apply phase1), +0x528 damaged-voxel registry
   container (24 B records {double pair, int, pair} dedup-inserted by
   0x1404a5410; consumer unfound), +0x720/+0x724/+0x728 floats body
   position (subtracted from voxel*0.25 in queue record build). */
struct e_vehicle_body_damage_delta {
    uint8_t _pad_00[0x3a8];
    uint8_t spatial_tree_3a8[8];   /* root ptrs at +8 rel */
    uint8_t _pad_3b0[0x178];
    struct e_hash_container damaged_voxels_528; /* 24 B records */
    uint8_t _pad_540[0x1e0];
    float body_pos_x_720;    /* +0x720 */
    float body_pos_y_724;    /* +0x724 */
    float body_pos_z_728;    /* +0x728 */
};

/* Force-emitter component damage bitmask fields (only factory class whose
   slot11 returns this; 0x1404a2de0 phase2): bit count [comp+0x264],
   mask dword [comp+0x304], damaged flag byte [comp+0x344], hit counter
   int [comp+0x348] (threshold 5 -> set bit, counter=0, flag=1). */

/* Host tile entry delta vs e_host_tile_entry_270_v3_delta: container at
   +0x58 (buckets@+0x58 cap@+0x60 off@+0x64 size@+0x68) receives every
   holder at subtype1 activation (0x1405794a0 append @0x1405795eb,
   0x14057abf0 append @0x14057af9a) — distinct from +0x70 all-holders
   container; readers unfound. Holder byte field +0x80 set to 1 by
   0x140782e80 (dispatcher case74) — purpose unproven. */
struct e_host_tile_entry_58_delta {
    uint8_t _pad_00[0x58];
    struct e_hash_container subtype1_holders_58; /* ptr elems */
};

/* Holder+0x80 byte: written (=1) by tile_mark_holder_byte80_by_grid
   0x140782e80 @0x140782f63 after spatial lookup; no reader found yet. */

/* Session 10 (2026-12-09) deltas:
   Entry+0x1b0: removal queue container (buckets@+0x1b0 cap@+0x1b8
   off@+0x1bc size@+0x1c0) of grid-pair qwords {(uint64)gy<<32|gx},
   appended under mutex at entry+0x1c8 by 0x14057b4b0; drained by
   0x1405797b0 (spawn subtype=6). Entry+0x178: triple registry
   container (buckets@+0x178 cap@+0x180 off@+0x184 size@+0x188) of
   12 B {uint16 key, int32 gx, int32 gy}, dedup-inserted by
   0x140589390 from outbound builder 0x140855e20 @0x140857e50;
   readers unfound. Entry+0x1c8 mutex object (0x14095e8d0 lock /
   0x14095ec38 unlock-ish / 0x14095ebc4 / 0x14095e8f4 pattern).
   Body+0x510: second 24 B-record container cleared alongside +0x528
   by reset fn 0x1404a8c00 and by body dtor 0x1404bce00 (+0x510/+0x518/
   +0x51c at @0x1404bd08c). Body+0x540: container of 0x58-stride elems
   whose bounds are reset to +/-DBL_MAX sentinels by 0x140473b60
   (called with &body+0x540 at end of 0x1404a5830 @0x1404a59e7).
   Component+0xa0: byte set to 1 by all 7 slot4 set_damage_int
   overrides (engine/jet/electric/rope_hook/modular/steam/nuclear),
   never by base slot4 0x140328030; readers unfound. */
struct e_host_tile_entry_1b0_delta {
    uint8_t _pad_00[0x1b0];
    struct e_hash_container removal_queue_1b0; /* grid-pair qwords */
    uint8_t mutex_1c8[8];
};

/* --- 2026-12-09 session 11 additions/corrections --- */

/* 24-byte voxel box record in body containers at +0x510 (clean) and
   +0x528 (damaged). Writer: dedup-register twins 0x1404a51d0 (clean,
   container size field @body+0x520) and 0x1404a5410 (damaged, size
   @body+0x538): on insert store triple (min) at +0, then
   {x+16,y+16,z+16} at +0xc. Records are removed by
   hash_container_remove_at_index_24byte_elems 0x1408bd120 when the
   matching extract builder produced no usable cell. */
struct e_voxel_box_24 {
    int32_t min_x;           /* +0x00 */
    int32_t min_y;           /* +0x04 */
    int32_t min_z;           /* +0x08 */
    int32_t max_x;           /* +0x0c = min_x+16 */
    int32_t max_y;           /* +0x10 */
    int32_t max_z;           /* +0x14 */
};                           /* size 0x18 */

/* 0x58-byte cell entry in body cell-mesh registries at +0x540 (clean)
   and +0x588 (damaged). Find-or-append by triple at +0x48:
   vehicle_cell_registry_ensure_cell 0x140473800. Bounds doubles
   reset to +/-DBL_MAX sentinels by vehicle_cell_registry_reset_bounds
   0x140473b60 (min triple <- +sentinel, max triple <- -sentinel). */
struct e_vehicle_cell_58 {
    struct e_hash_container mesh_elems_00; /* +0x00, 0x60-stride elems, header 0x18 */
    double bounds_min_x;     /* +0x18 */
    double bounds_min_y;     /* +0x20 */
    double bounds_min_z;     /* +0x28 */
    double bounds_max_x;     /* +0x30 */
    double bounds_max_y;     /* +0x38 */
    double bounds_max_z;     /* +0x40 */
    int32_t triple_x;        /* +0x48 cell grid triple */
    int32_t triple_y;        /* +0x4c */
    int32_t triple_z;        /* +0x50 */
    uint8_t _pad_54[4];
};                           /* size 0x58 */

/* 0x60-byte mesh element inside a cell's sub-container. Cleared via
   0x1408f75c0(arg2, &elem+0x00/+0x10/+0x20) by
   vehicle_cell_registry_clear_cell_meshes 0x140473740; appended
   zeroed by vehicle_cell_registry_append_mesh_elem 0x1404736b0.
   Extract holders installed by vehicle_cell_registry_install_extract
   0x140473410 at elem+0x30 (pair0), elem+0x10 (pair1), elem+0x20
   (pair2) via 0x1408d45a0/0x1408f74b0. Remaining bytes undecoded. */
struct e_vehicle_cell_mesh_elem_60 {
    uint8_t field_00[0x10];  /* +0x00 holder cleared, install target unproven */
    uint8_t field_10[0x10];  /* +0x10 holder (pair1) */
    uint8_t field_20[0x10];  /* +0x20 holder (pair2) */
    uint8_t field_30[0x10];  /* +0x30 holder (pair0) */
    uint8_t _pad_40[0x20];
};                           /* size 0x60 */

/* 0x90-byte extract element produced by builders 0x1404a5a10
   (damaged) and 0x1404a6d70 (clean) into out_pair+0x10 container;
   cleared element-wise by 0x1408bd3f0 (elem dtor 0x1408def80).
   Six hash-container headers (0x18 each): vertex containers hold
   28-byte verts (stride imul $0x1c in 0x140473410), index containers
   hold u16. Pairs installed into cell mesh elems: (+0x00,+0x48),
   (+0x18,+0x60), (+0x30,+0x78). Guards in installer/caller use
   [elem+0x10] (pair0 vert size) and [elem+0x58] (pair0 index size). */
struct e_vehicle_extract_elem_90 {
    struct e_hash_container verts0;  /* +0x00 */
    struct e_hash_container verts1;  /* +0x18 */
    struct e_hash_container verts2;  /* +0x30 */
    struct e_hash_container idx0;    /* +0x48 */
    struct e_hash_container idx1;    /* +0x60 */
    struct e_hash_container idx2;    /* +0x78 */
};                           /* size 0x90 */

/* Vehicle body cell-related fields (body = vehicle body object;
   containers are e_hash_container headers {buckets,cap,off,size}):
   +0x3a8 spatial-tree subobject (range query root at +8 rel via
   0x1408d1a30; bounds via 0x1408e80a0 in register-all fns),
   +0x3f0 component container (cleared by 0x14089da60 in 49bb80),
   +0x408 component ptr container (size @+0x418),
   +0x510 clean voxel-box container (24 B e_voxel_box_24 records),
   +0x528 damaged voxel-box container (24 B records),
   +0x540 clean cell container (0x58 e_vehicle_cell_58 elems),
   +0x588 damaged cell container (0x58 elems).
   Note: register-all twins 0x1404a5830 (damaged boxes) and
   0x1404a5650 (clean boxes) BOTH tail-call bounds reset on +0x540
   (@0x1404a59e7, @0x1404a580b) - observed asymmetry, see PROGRESS. */

/* Component dirty byte at +0x0a0 (CORRECTION/addendum to
   e_vehicle_component_damage_int): set to 1 by all 7 slot4
   set_damage_int overrides (engine/jet/electric/rope_hook/modular/
   steam/nuclear), never by base slot4 0x140328030. Reader/clearer:
   vehicle_body_reset_registries_and_register_dirty 0x14049bb80 dirty
   pass @0x14049bfac tests [comp+0xa0], clears it @0x14049bfb8 BEFORE
   calling vehicle_body_register_component_voxels_damaged 0x1404a3590
   @0x14049bfc5. Other readers unfound (B render lane). */

/* repair_vehicle event payload (alloc 0x48, tag 25, vt 0x140b10f90);
   exchange order from slot0 0x14021ea40 (session 11). Dispatcher
   applicator 0x14077ac70 discards the u16 and passes radius 0.5f
   constant - no radius field exists. */
struct e_repair_vehicle_event {
    void* vtable;            /* +0x00 */
    uint64_t tag_08;         /* +0x08 = 25 */
    uint16_t field_10_u16;   /* +0x10 discarded by applicator */
    uint8_t _pad_12[2];
    int32_t vehicle_id_14;   /* +0x14 matched vs [elem+4] in host+0x4cb0 */
    int32_t body_index_18;   /* +0x18 */
    int32_t voxel_x_1c;      /* +0x1c voxel triple @+0x1c/+0x20/+0x24 */
    int32_t voxel_y_20;      /* +0x20 */
    int32_t voxel_z_24;      /* +0x24 */
    uint8_t matrix_block_28[0x18]; /* +0x28..+0x3f 24-byte block (3 doubles-class) */
    int32_t repair_delta_40; /* +0x40 passed as arg8 to 0x1404a2de0 */
};                           /* size 0x48 */

/* --- session 12 addenda --- */

/* 64-byte extract-list element: produced by vehicle_body_clear_
   registries_and_rebuild_cells 0x1404a8c00 (appended zeroed, grow
   0x1408e3b40) into the clean list (arg2/rdx) and damaged list
   (arg3/r8); consumed by vehicle_body_rebuild_cell_meshes_from_
   extracts 0x1404a9150 (r8/r9 lists - CORRECTION to session-11
   "stack-arg5/6"). Element destructor at pop (0x1408bcb40) and at
   caller cleanup calls 0x1408bd3f0 on BOTH sub-containers:
   +0x28 first, then +0x10. No writer to the +0x28 container was
   found in builders 0x1404a5a10/0x1404a6d70 or installer 0x1404a9150
   this session - it stays zeroed on every observed path. */
struct e_vehicle_extract_list_elem_64 {
    int32_t cell_x;              /* +0x00 */
    int32_t cell_y;              /* +0x04 */
    int32_t cell_z;              /* +0x08 */
    uint8_t _pad_0c[4];
    struct e_hash_container extracts; /* +0x10 0x90-byte elems (e_vehicle_extract_elem_90) */
    struct e_hash_container field_28; /* +0x28 second header: cleared, writer unfound */
};                               /* size 0x40 */

/* CORRECTIONS (session 12, last wins over session-11 notes):
   vehicle_body_clear_registries_and_rebuild_cells 0x1404a8c00
   signature: (body, clean_list_rdx, damaged_list_r8, flag_r9b).
   vehicle_body_rebuild_cell_meshes_from_extracts 0x1404a9150
   signature: (body, arg2_ctx, clean_list_r8, damaged_list_r9);
   the lists are register args 3/4 (home slots), NOT stack args 5/6.
   Component vtable slot numbering (0-based): +0xe0=28, +0x120=36,
   +0x208=65, +0x210=66, +0x2c8=89, +0x2d0=90, +0x3e8=125.
   (Session-11 labels "slot92 (+0x2d0)"/"slot90 (+0x2c8)" were off.) */

/* Voxel-face object in the slot36/def+0x48 source container (ptr
   elems): per-voxel record read by extract builders. Ints @+0/+4/+8
   = voxel position; dword @+0xc = face direction 0..5
   (+x,-x,+y,-y,+z,-z per jump table @0x1404a6d4c in the alt emit
   path @0x1404a68ce) - the main emit path instead compares the same
   field ==2 (or ==3 when [def+0x40]&2) for its bl flag, see
   PROGRESS-E session 12. Mesh containers: u16 index container
   header @+0x40 (size @+0x50), 28-byte vertex container header
   @+0x58 (size @+0x68). Remaining fields undecoded. */
struct e_voxel_face_obj {
    int32_t pos_x;               /* +0x00 */
    int32_t pos_y;               /* +0x04 */
    int32_t pos_z;               /* +0x08 */
    int32_t face_dir_0c;         /* +0x0c 0..5 */
    uint8_t _pad_10[0x30];
    struct e_hash_container indices_u16; /* +0x40 */
    struct e_hash_container verts_28;    /* +0x58 */
};                               /* size >= 0x70 (exact size unproven) */

/* Component countdown container ticked by slot125 (+0x3e8) base
   0x14032d140: header at comp+0x100 {buckets 8B ptrs @+0x100,
   divisor @+0x108, offset @+0x10c, count @+0x110}; per entry
   decrements int32 [elem+0x28] if nonzero. Called per component
   in 0x14049bb80 dirty pass before the +0xa0 test. */

/* Block (id0, vt 0x140b684f8) and basic (id9, vt 0x140b09a60)
   component vtables END at slot 87 (first non-text qword at slot
   88); slots +0x2c8/+0x2d0/+0x3e8 do not exist for these classes
   (reads there land in following string data). Census lines for
   id0/id9 at those slots are therefore void - see PROGRESS-E s12. */

/* Session-13 addendum: body component registries (added by
   vehicle_body_register_component 0x1404ac270; removed by
   vehicle_body_unregister_component 0x1404ac3d0):
   body+0x3f0  primary component ptr container (all registered comps).
   body+0x408  slot7-result ptr container: comp->slot7 (+0x38) returns
               `this` for 63 derived factory classes and null for
               block(id0)/basic(id9) - the ONLY two classes whose
               vtables end at slot 87. So +0x408 never contains
               block/basic, which is what makes the unguarded
               slot89/90/125 dispatches in 4a9150/49bb80 safe.
   body+0x420  second comp container gated on [[comp+0x58]+0x330]!=0.
   comp+0x28   backptr to owning body, set at registration. */

/* --- session 14 addendum: voxel-face object fields decoded by
   voxel_neighbor_component_overlap_test 0x1404b0d50 (supersedes the
   _pad_10 in e_voxel_face_obj above):
   +0x38 int32 type_a: switch key on BOTH the incoming voxel
        (range-checked 0..0x42 @0x1404b1107, jump table byte map
        @0x1404b1564) and each found voxel (range 6..66 checked
        @0x1404b0f81, byte map @0x1404b14f8 for values 9..20).
        Identity unproven: the 0..66 range matches factory class
        ids exactly, but no writer was traced this session.
        Groups (incoming): 0->{true}; {1,4,5}->found in {1,4,5};
        3->found in {1,3,4,5}; {2,9..20}->float sub-test (found
        {1,4,5}->true, {2,9..20}->vertex-coincidence, else false);
        {6,7,8,21..66}->false. Found types {6,7,8,21..66} are
        skipped in the loop before any geometry test.
   Sign component (main emit path): slot28 (+0xe0) return-this
        object has an int32 array ptr at +0x1b8 indexed by
        9x9 cell (i+9j) supplying vert byte @vert+0xc
        (@0x1404a6161-6168). Sign slot89 holder is at comp+0x1d8
        (separate field, see SYMBOLS-E s13). */

/* --- session 15 addenda (supersede s14 "+0x38 identity unproven" note
   for def+0x48 elems; microprocessor slot36 +0x2e8 elems unverified):

   The def+0x48 container elems are 0x130-byte surface objects
   (worker-J surface130; loader alloc 0x130 @0x140903bf7, filler
   surface130_from_xml 0x1402f8b30 - verified this session):
   +0x00 int3 position (XML <position>, reader 0x140191910 @0x1402f8c3d)
   +0x0c int32 orientation (XML <orientation> @0x140b62778, reader
        0x1408f3920 @0x1402f8c57, out lea 0xc(rsi) @0x1402f8c46) -
        values 0..5 in shipped XML = E's former face_dir_0c.
   +0x10 int32 rotation (XML <rotation>, reader 0x140940150)
   +0x14 matrix subobject (built via 0x1402fa0c0 per J)
   +0x38 int32 shape (XML <shape> @0x140b6316c, reader 0x140940390,
        out lea 0x38(rsi) @0x1402f8c6b) - THE s14 overlap-switch key.
        Range 0..66 = geometry template index: builders 0x1402cfcb0 /
        0x1402d50d0 load template 0x140cf4210 + shape*0x70 (J).
        Shipped definitions (rom/data/definitions/*.xml): shape values
        0..41,43..58,63..66 observed (29509x "0", 23475x "1", 1155x "6").
   +0x3c int32 trans_type (XML <trans_type> @0x140b63160, reader
        0x1409405d0) - colour/material select in subobj builders (J).
   +0x40 subobj78 (surface geometry): u16 index hash-ring @+0x00rel
        (= elem+0x40, E idx hdr), 28B vertex hash-ring @+0x18rel
        (= elem+0x58, E verts hdr), shape stored @sub+0x70rel.
   +0xb8 subobj78 second variant (buoyancy-flag build, same
        shape/trans_type params - J 0x1402fa099).
   So e_voxel_face_obj above = surface130 head; its +0x40/+0x58
   containers are the +0x40 subobj's internal rings. Overlap-test
   groups are SHAPE codes, not factory class ids: shape 0 incoming
   always culls; shapes {1,4,5},{3},{2,9..20} per s14 matrix;
   shapes {6,7,8,21..66} never cull (non-grid-aligned geometry). */

/* Definition mesh subobject appended via slot66 (at [def]+0x3a0 or
   [def]+0x440 of the dereferenced definition; read by
   0x1402cea60, all offsets verified by loads this session):
   +0x08 u16* index array base (@0x1402ceb95)
   +0x10 int32 vert_count (@0x1402ceb34 bound, @0x1402cedd7 rebase)
   +0x18 verts28* vertex array base (@0x1402ceb91, 28B stride)
   +0x40/+0x58/+0x70 three hash-container headers (buckets@+0,
        cap@+8, off@+0xc, size@+0x10) of 56B group records
        {u16 idx_start@+0, u16 idx_count@+2, ...rest undecoded};
        pair p uses groups hdr p, ranges into the SHARED +0x08/+0x18
        arrays. Appended into extract elem pairs (verts,idx) =
        (+0x00,+0x48) / (+0x18,+0x60) / (+0x30,+0x78) respectively. */

/* --- session 17 additions: microprocessor grid subobject (comp+0x148) --- */

/* Microprocessor (factory id37, alloc 0x458, ctor 0x140461230) owns a
   0x210-byte grid subobject at comp+0x148, constructed by
   0x14038fcf0. It replaces the definition surface list (def+0x48)
   with per-instance generated surface130 elems (writer
   0x140392640), because grid size is per-instance.
   Comp-relative aliases: grid_w = comp+0x188, grid_h = comp+0x18c,
   placed-record container hdr = comp+0x190, container A hdr =
   comp+0x2e8 (size@+0x2f8 = micro slot80 return), container B hdr =
   comp+0x300 (size@+0x310, searched by slot78). */
struct e_microprocessor_grid_subobject {
    uint8_t name_str_00[0x10];   /* +0x00 MSVC string ("" init) */
    uint8_t _pad_10[0x10];
    uint8_t title_str_20[0x10];  /* +0x20 "Microcontroller" (len 0xf @+0x28,
                                    buffer 0x140ba6a30) */
    uint8_t desc_str_30[0x10];   /* +0x30 "No description set." (len 0x13
                                    @+0x38, buffer 0x140ba7640) */
    int32_t grid_w;              /* +0x40 init 2 (@0x14038fd92); comp+0x188 */
    int32_t grid_h;              /* +0x44 init 2 (@0x14038fd99); comp+0x18c */
    struct e_hash_container placed_records_48; /* +0x48 records with triple
                                    @+0x20/+0x24/+0x28 and int @+0x34
                                    (searched by 0x140392480); writers
                                    undecoded */
    int32_t* int_array_60;       /* +0x60 alloc 16 ints, filled 0..15 by ctor */
    int32_t int_array_count_68;  /* +0x68 = 16 */
    uint32_t field_6c;
    uint32_t field_70;           /* +0x70 zeroed */
    uint32_t _pad_74;
    uint8_t sub_subobj_78[0x10]; /* +0x78 ctor 0x14038fea0 (159B) */
    uint64_t field_88;           /* +0x88 */
    uint64_t field_90;           /* +0x90 */
    uint32_t field_98;           /* +0x98 */
    uint32_t _pad_9c[0x41];      /* to +0x1a0 */
    struct e_hash_container surfaces_a_1a0; /* +0x1a0 = comp+0x2e8; surface130
                                    elems, count = 2WH+2W+2H (writer
                                    0x140392640); shapes generated: {0,1} */
    struct e_hash_container surfaces_b_1b8; /* +0x1b8 = comp+0x300; surface130
                                    elems, count = WH, each shape=1
                                    orient=3 pos=(x,0,y) (duplicates of
                                    A's first per-cell surface) */
    uint64_t field_1d0;
    uint64_t field_1d8;
    uint32_t field_1e0;
    uint8_t flip_state_1e8;      /* +0x1e8 byte: bits 1/2 compared against
                                    [def+0x40] by 0x1403923e0, xor stored */
    uint8_t _pad_1e9[7];
    uint64_t field_1f0;
    uint64_t field_1f8;
    uint64_t field_200;
    uint64_t field_208;
};                               /* size 0x210 (comp containers start +0x358) */

/* Microprocessor component tail (ctor 0x140461230): after the grid
   subobject at +0x148 (ends +0x358), ten hash containers at
   +0x358..+0x430 step 0x18 (zeroed in ctor; roles undecoded - logic
   pins/children per slot76/slot120 dumps), then tail scalars:
   word @+0x448, qword @+0x44c, dword @+0x454 (alloc size 0x458).
   Bytes +0x448/+0x449 are set (=1) by 0x140394eb0 child scan.
   Surface130 elems in containers A/B are the SAME struct as
   def+0x48 elems (e_voxel_face_obj head): +0x00 pos int3,
   +0x0c orientation, +0x10 rotation, +0x14 matrix subobject,
   +0x38 shape (writer stores only 0/1), +0x40 subobj78.
   Predicate 0x1402f8cc0 (shape grid-aligned?) is applied to both
   A/B elems (slot77/78/79 searches) and def+0x48 elems. */

/* --- session 18 additions: micro grid placed records + flip state --- */

/* Heap placed record, alloc 0x58, ctor 0x1402e4360, list-exchanged by
   0x14090c940 ("nodes"/"n"), per-record fields by 0x140372eb0.
   Stored as POINTERS in hash container at grid_subobject+0x48
   (buckets@+0x48 cap@+0x50 off@+0x54 size@+0x58; comp+0x190). */
struct e_micro_placed_record_58 {
    uint8_t name_str_00[0x10];   /* +0x00 MSVC string, preset "logic node" */
    uint8_t desc_str_10[0x10];   /* +0x10 MSVC string, preset "" */
    int32_t pos_x;               /* +0x20 grid triple (392480 bounds test) */
    int32_t pos_y;               /* +0x24 must ==0 for copy predicate */
    int32_t pos_z;               /* +0x28 */
    uint8_t _pad_2c[4];
    int32_t type_30;             /* +0x30: 1 -> slot120 uses linked child
                                    container at +0x38 / vcall *0x70;
                                    other -> container at +0x20 / *0x50.
                                    Also factory key in 0x1403916f0. */
    int32_t flag_34;             /* +0x34: duplicate-pair key with triple
                                    ({0,1} pair treated duplicate);
                                    factory key in 0x1403919b0 */
    int32_t field_38;            /* +0x38 zeroed by ctor, undecoded */
    uint8_t _pad_3c[4];
    int32_t id_40;               /* +0x40 "id" (372eb0) */
    uint8_t _pad_44[4];
    void* linked_child_48;       /* +0x48 set by relink 0x140391620 /
                                    ensure-child 0x1403916f0; searched by
                                    [child+8]==component_id */
    int32_t component_id_50;     /* +0x50 "component_id"; 0 -> ensure-child
                                    creates+registers child */
    int32_t built_slot_index_54; /* +0x54 "built_slot_index" */
};                               /* size 0x58 */

/* Inline placed-record COPY (0x40) in container at sub+0x188
   (comp+0x2d0; buckets@+0x188 cap@+0x190 off@+0x194 size@+0x198),
   rebuilt by 0x1403921c0 from the heap records above via ctor
   0x1402e4360 head + copied strings/triple/+0x30/+0x34.
   Flip helper 0x140392540 loop2 negates its +0x20/24/28 triple. */
struct e_micro_placed_copy_40 {
    uint8_t name_str_00[0x10];
    uint8_t desc_str_10[0x10];
    int32_t pos_x;               /* +0x20 */
    int32_t pos_y;               /* +0x24 */
    int32_t pos_z;               /* +0x28 */
    uint8_t _pad_2c[4];
    int32_t type_30;             /* +0x30 copied */
    int32_t flag_34;             /* +0x34 copied */
    int32_t field_38;            /* +0x38 zeroed by ctor */
};                               /* size 0x40 */

/* Grid cell record (0x3c) in container at sub+0x1d0 (comp+0x318;
   buckets@+0x1d0 cap@+0x1d8 off@+0x1dc size@+0x1e0), appended by
   0x1403921c0 for every (x,y) in W x H via 0x1408caf70.
   Rest of record is sentinel-initialised by the append helper
   (qword 1 at +0x14/+0x24/+0x34) - meaning undecoded. */
struct e_micro_grid_cell_3c {
    int32_t pos_x;               /* +0x00 (negated by flip loop1) */
    int32_t pos_y;               /* +0x04 = 0 at build */
    int32_t pos_z;               /* +0x08 = grid y at build */
    uint32_t flags_0c;           /* +0x0c bit0 set (=1) at build */
    uint8_t rest_10[0x2c];       /* +0x10..+0x3b sentinel init */
};                               /* size 0x3c */

/* CORRECTIONS/additions to e_microprocessor_grid_subobject (s17):
   +0x40 int32 width ("width"), +0x44 int32 length ("length") -
   exchanged UNCLAMPED by 0x1403900d0 (mode0 0x1408f36c0 @0x1403901c4/
   @0x140390226; mode1 stream dword @0x1403901e6/@0x140390248).
   +0x70 int32 id_counter, +0x74 int32 id_counter_node (exchanged).
   +0x188 container = placed copies above (was _pad).
   +0x1d0 container = grid cells above (was field_1d0 qword).
   +0x1e8 uint8 transform_index (flip byte; exchanged "transform_index",
   compared per-bit vs [def+0x40] by 0x1403923e0; stored = NEW byte,
   edi=movzbl %dl @0x14039241f, NOT the xor delta in al).
   Byte +0x1e8 bits: bit0->negate X (392540 dl=1), bit1->Y (r8b=1),
   bit2->Z (r9b=1). Containers at sub+0x110 (size+0x120) and
   sub+0x128 (size+0x138) are linked-child registries keyed by
   [elem+8] id (relink 0x140391620 / ensure-child 0x1403916f0). */

/* Component queue container at component+0x148 (open-addressing hash ring of
   0x30-byte records). Observed in 0x14072ec10 (enqueue_damage_event_into_
   component_queue_148). Fields: base ptr @+0x00, cap @+0x08, offset @+0x0c,
   count @+0x10. Each record is 0x30 bytes, stride 0x30, addressed as
   base[slot*6] (slot*0x30). */
struct e_component_queue_148_container {
    void*    buckets;            /* +0x00 base ptr to inline 0x30 records */
    int32_t  cap;                /* +0x08 */
    int32_t  offset;             /* +0x0c (hash start) */
    int32_t  count;              /* +0x10 (used slots) */
    int32_t  _pad;               /* +0x14 */
};                               /* size >= 0x18 */

struct e_component_queue_148_record {
    int32_t id;                  /* +0x00 (owning component+0x04) */
    int32_t slot_state;          /* +0x04 -1 on fresh insert */
    double  value_08;             /* +0x08 (0.0 on insert) */
    uint8_t flag_14;             /* +0x14 (passed-in flag byte) */
    uint8_t _pad_15[3];          /* +0x15..+0x17 */
    void*   ptr_18;              /* +0x18 (owning component+0x70) */
    void*   ptr_20;              /* +0x20 (owning component+0x78) */
    void*   ptr_28;              /* +0x28 (owning component+0x80) */
};                               /* size 0x30 */

/* --- session 23 additions: 0x140397d70 output lists (micro grid) ---
   The 6 {ptr,count} pairs at out+0x00..+0x58 (0x10 stride) are filled by
   microprocessor_grid_build_placement_matrices 0x140397d70 and consumed by
   slot66 0x140396160 / slot87 0x140396590. Each elem is a 0x80-byte
   record: 16 doubles = one placement matrix (converted to floats by
   0x140179da0 in consumers). Alloc counts use W1=clamp1..32(sub+0x40),
   H1=clamp1..32(sub+0x44) computed INSIDE 397d70 (mirrors slot65 0x1403960d0):
     list0 corners:      4 records @[out+0x00]  (alloc call edx=4 @0x140397f4f)
     list1 short_edges:  2*(W1+H1-2)  @[out+0x10]  alloc edx=2*(W1+H1)-4 @0x140397e32
     list2 long_edges:   2*(W1+H1-2)  @[out+0x20]  same alloc
     list3 corners_alt:  4 records @[out+0x30]
     list4 interiors:    (W1-1)*(H1-1) @[out+0x40] alloc (W1-1)*(H1-1) @0x140397e64
     list5 centres:      W1*H1 @[out+0x50] alloc W1*H1 @0x140397e96
   (list2/list5 names from allocation pattern only; rotation assignment
   per 0x140397f4c index pattern unproven - see PROGRESS-E s23.) */
struct e_micro_placement_lists {
    void*    corners_ptr;       /* +0x00 */
    int32_t  corners_cnt;       /* +0x08 */
    uint32_t _pad_0c;
    void*    short_edges_ptr;   /* +0x10 */
    int32_t  short_edges_cnt;   /* +0x18 */
    uint32_t _pad_1c;
    void*    long_edges_ptr;    /* +0x20 */
    int32_t  long_edges_cnt;    /* +0x28 */
    uint32_t _pad_2c;
    void*    corners_alt_ptr;   /* +0x30 */
    int32_t  corners_alt_cnt;   /* +0x38 */
    uint32_t _pad_3c;
    void*    interiors_ptr;     /* +0x40 */
    int32_t  interiors_cnt;     /* +0x48 */
    uint32_t _pad_4c;
    void*    centres_ptr;       /* +0x50 */
    int32_t  centres_cnt;       /* +0x58 */
    uint32_t _pad_5c;
};                               /* size 0x60 */

/* CORRECTION to s23 e_micro_placement_lists comment (frame arithmetic
   re-derived; consumers slot66 0x140396160 / slot87 0x140396590):
   list0 out+0x00 cnt 2*(W1+H1)-4 -> tmpl def+0x1430 (only 4 records filled:
   corner recs 0..3; alloc larger than fill - see PROGRESS s23);
   list1 out+0x10 cnt 2*(W1+H1)-4 -> tmpl def+0x14d0;
   list2 out+0x20 cnt (W1-1)*(H1-1) -> tmpl def+0x16b0;
   list3 out+0x30 cnt 4 -> tmpl def+0x1610 (corner recs 0..3);
   list4 out+0x40 cnt 2*(W1+H1)-4 -> tmpl def+0x1570;
   list5 out+0x50 cnt W1*H1 -> slot87 sixth-loop nodes only (0x120 nodes,
   matrix copy @+8, ints @+0x110/114/118, byte +0x11d=1, +0x11e flip,
   word +0x11f=0x0101); slot66 does not consume list5.
   Field names short_edges/long_edges/interiors/centres in the s23 struct
   are allocation-pattern labels only - do not rely on them. */

/* --- session 24 CORRECTION to s23 e_micro_placement_lists ---
   Segment accounting for 0x140397d70 (verified e24_397d70_full.txt):
     Segment A @0x140398360: outer edi in [0,W1-1), r13d=W1-1 inner
       bound @0x140398385; 2 recs/iter -> list1(out+0x10) + list4(out+0x40).
       Total 2*(W1-1).
     Segment B @0x1403985cc: r13d=H1-1 @0x1403985c7, edi=H1-1 counter
       @0x1403985fc; 2 recs/iter -> same lists. Total 2*(H1-1).
       A+B = 2*(W1+H1)-4 = allocs of list1/list4. No OOB (refutes s23).
     list2(out+0x20) alloc (W1-1)*(H1-1): filled by loop @0x140398890
       (esi<W1-1 @0x140398930, ebx<r13d=H1-1 @0x140398929) - nested,
       exactly fills alloc. CORRECT true-nested loop (contrast segment A/B).
     list0(out+0x00) alloc 2*(W1+H1)-4: only recs 0..3 filled (corners);
       recs 4+ = diag-identity (fresh) or STALE (reuse path in
       0x1408c6290 @0x1408c629f je 0x1408c6344 skips init). Consumed in
       full by slot66/slot87 list0 loops. Field name corners_ptr is
       accurate for fill; alloc count is the anomaly.
     list5(out+0x50) alloc W1*H1: filled by loop @0x140398990
       (edi<W1 @0x140398b04, ebx<H1 @0x140398af9) - exact.
   Suggested (not applied): alloc list0 with count 4. */

/* --- session 25 additions: microprocessor definition mesh templates ---
   Embedded a0 subobjects at def+0x1430..+0x16b0 (stride 0xa0) hold the 5
   microprocessor meshes loaded by 0x14031b0e0 (gated def byte +0x40==0):
     def+0x1430 = corner      (meshes/component_microprocessor_corner.mesh, .mesh verts u16@8=32, 8 tris in DAE)
     def+0x14d0 = edge        (meshes/component_microprocessor_edge.mesh, verts 16, 4 tris)
     def+0x1570 = top_edge    (meshes/component_microprocessor_top_edge.mesh, verts 4, 2 tris)
     def+0x1610 = top_corner  (meshes/component_microprocessor_top_corner.mesh, verts 4, 2 tris)
     def+0x16b0 = top         (meshes/component_microprocessor_top.mesh, verts 4, 2 tris)
   Vert counts in slot65 0x1403960d0 are [tmpl+0x10] (def+0x1440 etc.).
   def+0x1430 is corner-only: 4 placements in 0x140397d70 list0/list3.
   Tail records 4.. (alloc 2*(W1+H1)-4) emit duplicate corner geometry
   at identity (fresh) / stale (reuse) placements; slot65 counts x4.
   Proposed fix (s24): alloc list0 count 4. SAFE on template evidence
   (corner mesh has no centre/edge role); still needs B/J eyeball. */

/* --- session 26 additions: slot92 (+0x2e0) physics-shape vslot; c_script_operators layout ---
   slot92 is NOT voxel damage. Two text call sites image-wide (raw byte
   census ff90e0020000 + 14 REX variants, all decode to the 2 sites):
     (a) vehicle_body_build_physics_shapes 0x1404ab490 tail @0x1404ac1f2:
         slot92(comp, saved_arg2, [body+0x718] compound_shape, &body+0x720)
         guarded by def+0x2b8 bit0 OR slot45(+0x168)!=0 OR slot22(+0xb0)!=0
         OR slot52(+0x1a0)!=0 (fall-through to call).
     (b) c_lua_state_get_dial_impl 0x1405b45d0 @0x1405b48cd:
         slot92([obj+8], lua_state_rbx, field1_edx, &packed_triple_r9)
         where obj=[lua arg1 object] in rsi, triple from table fields 2/3/4.
   Factory census (65 vtables, e4_factory_map2): slot92 = stub 0x14008fce0
   (47), overrides: doorfam 0x1403d9880/0x1403db420, seat 0x140348170 (frag),
   force_emitter 0x14033e5b0, wheel 0x1403a7730, wheel_adv 0x1403abcf0,
   jet 0x1403566a0, logic_gate 0x1403c6800 (frag, shape cmp $0x3a @+0xe70),
   magall 0x1403e02b0, train 0x140405ad0 (frag), ski 0x140423740,
   rx 0x140435840, solid_rocket 0x14043cf90, steam 0x1404146a0.
   Truncated-vt artefacts (NOT real slots): block(id0) vt 0x140b684f8 ends
   at slot87 (slot88+=0, slot93+=0x100000001 packed ints); basic(id9) vt
   0x140b09a60 ends at slot87 (slot88+ = "Anchovy..." string bytes).
   Bodies call matrix helpers 0x14017a9a0/0x14017a260/0x1401773a0, physics
   ctors 0x1401a4d30/0x1401a6b20/0x1401a5b10, import thunk [0x140cc36d8]
   (Bullet, B lane). Slot93 (+0x2e8) sibling: same guard shape, call sites
   @0x14049ba43 (door-audio pass) + @0x1405b4772 (getDial 2-arg path).
   c_script_operators: vt 0x140b1d128 (151 slots), COL 0x140bd4cd8,
   TD 0x140cd4b48. slot31 (+0xf8) = 0x14072ec10 enqueue; slot80 (+0x280) =
   0x140734440 shim to 0x140311960 (host+0xbaef0); slot81 (+0x288) =
   0x140734470 shim to 0x140312a90 (host+0xbb3f0, terrain_heightfield_get). */

/* --- session 27 additions: host+0x140 damage queue (producers) + local variant ---
   Host object = [c_script_operators+0x10] (producer 7330e0 @0x1407330f3).
   Ring header at host+0x140: buckets@+0x140 cap@+0x148 off@+0x14c size@+0x150,
   48B elems (slot*3<<4). Producers: (a) Lua slot64 7330e0 (s9 layout:
   +0xc radius f, +0x10 damage f, +0x14/18/1c world f); (b) dispatch
   type45 790850 @0x140791191 (same slots, +0xc=0.5f, +0x10=1000.0f
   constants). Drain NOT FOUND by bounded disp32 census (s27) - do not
   re-run; needs Ghidra field-xref or dynamic watchpoint.
   Network event (distinct): c_server_to_client_event_add_vehicle_damage
   vt 0x140b83960, alloc 0x30, tag 0x35: +0x10 int, +0x14 int, +0x18 double,
   +0x20 int, +0x24 int, +0x28 int, +0x2c byte. Builder 0x14022ec40
   (NOT 22ed40 which is tag 0x68). Dispatcher case -> 0x140863bfb ->
   applier 0x1404a1bf0 -> register-damaged 0x1404a5410. */
struct e_host_damage_queue_140 {
    void*    buckets;          /* +0x140 */
    uint32_t capacity;         /* +0x148 modulo divisor */
    uint32_t hash_offset;      /* +0x14c */
    uint32_t size;             /* +0x150 live count */
    uint32_t _pad_154;
};                             /* size 0x18 at host+0x140 */

/* --- session 28 additions: 855e20 host+0x12200 damage ring; 8b38d0 ptr-clear bounds ---
   855e20 host (rcx arg, game state via 86a4c0 rbx): +0x12200 = 48B damage
   ring header {buckets@+0x12200 cap@+0x12208 off@+0x1220c size@+0x12210},
   elems 48B (slot*3<<4), filled by tag-99 case 0x14085c99e in 855e20:
     [+0x00] zeroed by appender 0x1408b37a0; [+0x04]=[r14+4]; [+0x08]=[r14+8];
     [+0x0c]=min([rsi+0x40]/2000.0f,4.0f); [+0x10]=[rsi+0x40] damage f32;
     [+0x14/+0x18/+0x1c]=world floats (0x140175530 chain); [+0x2c]=0.
   Neighbours: +0x12248 container (0x1405d3b40/3c30 feed), +0x16a50 vehicle
   container, +0x18438. Drain NOT FOUND (disp32 census exhausted s28).
   0x1408b38d0 clears 8B-PTR containers only (divl 0x8, free-elem
   0x1408dd8f0) - must never be wired to 48B rings.
   CORRECTION to s27 e_host_damage_queue_140 comment: the +0x140 host
   ([script_ops+0x10]) is ALSO the spatial_ring_accumulate_nearest
   0x140311c90 host (ring root +0x140, 0x28-node inserts via 0x1408cbdc0);
   48B damage records share the bucket namespace - B to confirm disjoint. */
struct e_host_damage_queue_12200 {
    void*    buckets;          /* game+0x12200 */
    uint32_t capacity;         /* +0x12208 */
    uint32_t hash_offset;      /* +0x1220c */
    uint32_t size;             /* +0x12210 live count (unverified store) */
    uint32_t _pad_12214;
};                             /* size 0x18 at game+0x12200 */

/* --- session 29 additions: host+0x140 drain (tag34 fan-out) + spatial host disjoint ---
   Drain lives in world_tick_all_systems 0x1405ebd20 @0x1405eeb79, gated by
   global byte 0x140cef64f (cmpb $0, je skip-to-0x1405ef155 @0x1405eeb79-80;
   if clear the ring is NOT drained/freed this tick - records accumulate).
   Per elem: inner loop over peers via r12 = stack arg [rbp+0x2e0] of
   5ebd20 (peer-registry owner ring {buckets@[+0x1c0] cap@[+0x1c8]
   off@[+0x1cc] size@[+0x1d0]}), rcx = [[peer]+0x108]+0x18.
   Builder 0x14022eb20: alloc 0x40 tag34 vt 0x140baf030 payload fields
   +0x10/+0x14/+0x18 ints, +0x1c..0x30 world ints (two triples),
   +0x34 damage f32, +0x38 flag byte, +0x3c radius f32.
   Serialize 0x1402222b0 (slot0): +0x1c/+0x28 are doubles on the wire
   (12B groups with trailing int), +0x34/+0x3c floats, +0x38 bool byte.
   Dispatcher case34 (JT idx51 -> 0x140863b69) -> local applier
   0x1404a36e0 enqueues 0x28 rec into body+0x238 ring; case35 (idx52 ->
   0x140863bfb) -> 0x1404a1bf0. Two distinct remote-damage flavours.
   After fan-out: free([world+0x140]) + zero cap/off/size
   @0x1405eec57-74. No unbounded-growth leak on the gated path; the
   gate byte 0x140cef64f is the only no-drain path found.
   CORRECTION to s28 e_host_damage_queue_140 comment (spatial sharing):
   spatial_ring_accumulate_nearest host (r8 = tick arg2 =
   threaded_tick_task+0xd0) is a DIFFERENT object from the script-ops
   damage host ([script_ops+0x10]); both have a +0x140 field but the
   spatial +0x140 is an octree root ({buckets@+0x140 cap@+0x148
   off@+0x14c size@+0x150} holding 8B ptrs to 0x98 nodes @+0x78 ring,
   children @+0x38), never 48B damage records. No stride collision. */
struct e_tag34_damage_payload {
    void*    vtable;           /* +0x00 vt 0x140baf030 */
    uint64_t tag;              /* +0x08 = 0x34 */
    int32_t  f_10;             /* +0x10 (= rec[+0x00] / edx) */
    int32_t  f_14;             /* +0x14 (= rec[+0x04]) */
    int32_t  f_18;             /* +0x18 vehicle/body idx (= rec[+0x08]); dispatcher resolves via [payload+0x14] */
    double   world_a_lo;       /* +0x1c wire double (rec world ints +0x14) */
    int32_t  world_a_hi;       /* +0x24 */
    double   world_b_lo;       /* +0x28 wire double (rec world ints +0x20) */
    int32_t  world_b_hi;       /* +0x30 */
    float    damage;           /* +0x34 (= rec[+0x10]) */
    uint8_t  flag;             /* +0x38 (= rec[+0x2c]; ==1 test in serialize) */
    float    radius;           /* +0x3c (= rec[+0x0c]) */
};                             /* size 0x40 */
struct e_body_local_damage_rec_238 {
    int32_t  index;            /* +0x00 (= payload+0x10 edx) */
    int32_t  world_a[3];       /* +0x04/+0x08/+0x0c dwords from r9 ptr */
    int32_t  world_b[3];       /* +0x10/+0x14/+0x18 dwords from rcx ptr */
    float    radius;           /* +0x1c (= payload+0x3c xmm2) */
    float    damage;           /* +0x20 (= payload+0x34 stack) */
    uint8_t  flag;             /* +0x24 (= payload+0x38 al) */
    uint8_t  _pad_25[3];
};                             /* size 0x28 at body+0x238 ring elems */

/* --- session 30 additions: tag-99 = damage-raycast request (vt 0x140b4a0e8);
   game+0x12200 ring has NO static drain (producer-only, bounded negative);
   4a3890 stack-local 48B graph ring is NOT body+0x238; cef64f = fixed-step
   mode flag (see PROGRESS-E s30).
   c_client_to_server_request_damage_raycast payload (alloc 0x48,
   tag 0x63 @+8, vt 0x140b4a0e8, COL 0x140bc5c48, TD 0x140cd6a80):
   serialize slot0 0x1402347a0 wire groups: +0x10 qword (movups+movsd @+0x10/+0x20),
   +0x28 qword, +0x40 dword. 855e20 tag-99 case fills game+0x12200 48B ring
   from [rsi+0x40] damage f32 -> rec[+0x10], min(dmg/2000,4.0) -> rec[+0xc],
   world floats -> rec[+0x14/18/1c], [+4/+8]=[r14+4/+8], byte[+0x2c]=0.
   CORRECTION to e_host_damage_queue_12200 header comment: the ring is
   appended by 855e20 (client request applier, game_state_fixed_step caller
   chain 0x14084d0ee -> 0x14086a4c0 -> 0x140855e20) but NO static consumer
   exists: disp32 census exhausted (s28), stride-48 census 257 sites/161 fns
   with ZERO applier calls (s30), callees 89d3a0/868620 clear ce308/ce338 ptr
   rings only. Do NOT wire 8b38d0/89d3a0 ptr-clears to it (stride corruption).
   4a3890's 48B ring at [rsp+0x28] (grow 0x1408e5280, stride @0x1404a3c2a/e0a)
   holds mesh/graph edges {[+0]/[+8]=host/comp ptrs, [+0x10]=linked child,
   [+0x18/1c/24]=world ints, [+0x2c]=node id} - unrelated to 0x28 body ring;
   s30 stride-40 census found ONLY 0x1403e6d00 (B lane) touching +0x238. */
struct e_tag99_damage_raycast_payload {
    void*    vtable;           /* +0x00 vt 0x140b4a0e8 */
    uint64_t tag;              /* +0x08 = 0x63 */
    double   world_a;          /* +0x10 wire qword (movups @0x1402347b5 + movsd @0x1402347bc) */
    double   _unk_18;          /* +0x18 */
    double   world_b;          /* +0x20? (movsd spill) - exact triple layout unproven */
    double   _unk_28;          /* +0x28 wire qword */
    double   _unk_30;          /* +0x30 */
    double   _unk_38;          /* +0x38 */
    float    damage;           /* +0x40 dword @0x140234847 (= [rsi+0x40] in 855e20 case) */
    uint32_t _pad_44;
};                             /* size 0x48 */

/* --- session 31 additions: body+0x238 40B ring has NO static consumer
   (bounded negative CLOSED statically; needs Ghidra field-xref / dynamic).
   Producer vehicle_body_enqueue_local_damage 0x1404a36e0 (218B) is the ONLY
   function that takes lea body+0x238(%rcx) + grow 0x1408e1290 (@0x1404a3720)
   + div-modulo slot (div @0x1404a3745) + stride-40 store ((slot*5)<<3
   @0x1404a374a). Ring header at body+0x238: {buckets@+0x238 cap@+0x240
   off@+0x244 size@+0x248}; elems 40B as in e_body_local_damage_rec_238
   (s29, layout re-verified s31: [+0]=idx, [+4/+8/+0xc]=world_a,
   [+0x10/14/18]=world_b, [+0x1c]=radius xmm2, [+0x20]=damage stack f32,
   [+0x24]=flag al). The s30 suspect 0x1403e6d00 is EXCLUDED: it is the
   winch slot89 cable-mesh builder (vt 0x140ba1920 COL 0x140bcaf68
   ".?AUc_scene_vehicle_component_winch@@", slot89=0x1403e5510 verified s31;
   helper sole caller @0x1403e5664) whose +0x238/+0x240/+0x244/+0x248
   stores are float offsets into a fresh 0x1680 alloc. Stride-40 census
   (13 sites/12 fns) re-derived s31: remaining sites are bare alloc-size
   computations (0x14051cb00 cmp 0x3c00, 0x140531ec0 cmp 0x1f40) or the
   generic grow 0x1408e1290 internals. Grow helper 0x1408e1290 is the
   generic 40B ring grow (69 E8 callers) - NOT 238-specific. */

/* --- session 32 additions: 4a50f0 call-site contexts + 4a4d50/4a4ee0 producer chain.
   Matcher vehicle_body_register_clean_voxels_for_matched_bodies 0x1404a50f0
   (194B): rcx=arg2_ctx (saved, forwarded as rdx to 51d0), rdx=24B records
   container {buckets@+0 cap@+8 off@+0xc size@+0x10} (r14), r8=8B ptr
   container (r15: buckets@+0 cap@+8 off@+0xc size@+0x10), r9b=flag byte.
   Per record: slot=(off-1+i)%cap via divl [reccont+8] @0x1404a513c;
   key=[rec+0x10] (24B stride lea (d,d,2)<<3 @0x1404a514a-53); linear
   search ptr container (slot=(off+j)%cap @0x1404a5166, cmp key) ;
   on match triple={movsd rec@+0, [rec+8]} -> 51d0 @0x1404a5198.
   Producer: component_register_voxels_by_bounds 0x1404a4d50 computes
   union voxel box via slot81 (*0x288, min) / slot82 (*0x290, max) int3
   transformed by comp int matrix [comp+0x30..0x50], origin [comp+0x18/1c/20],
   then component_enumerate_16aligned_cells_into_records 0x1404a4ee0
   floors to 16-cell grid (div16 helpers @0x1404a4ef0-f77) and appends
   deduped {x,y,z @+0/4/8, key @+0x10} 24B records (grow 8e1930).
   24B record layout (shared by 4a50f0 input, 4a4ee0 output, 51d0 register):
     {int32 x @+0, int32 y @+4, int32 z @+8, void* key @+0x10}
   Worker 51d0 (already named): dedup by triple in body+0x510 container,
   appends {min int3, max=min+16 int3}, builds clean extracts via
   0x1404a6d70, installs into body+0x540 cells (473800/473740/4736b0/
   473410) or removes (8bd120 + 473910). All 6 4a50f0 callers are editor
   rebuild tails (0x1407da424/7f81b4/7f977c/7f9ce0/7fb80f/80bbe9) with
   flag = byte at [[editor+0xe38]] and rcx = [editor+0x8]. */
struct e_records24_header {
    void*    buckets;          /* +0x00 */
    uint32_t capacity;         /* +0x08 */
    uint32_t hash_offset;      /* +0x0c */
    uint32_t size;             /* +0x10 */
};                             /* size 0x18 */
struct e_records24_elem {
    int32_t  x;                /* +0x00 cell-min voxel x (16-aligned) */
    int32_t  y;                /* +0x04 */
    int32_t  z;                /* +0x08 */
    uint32_t _pad_0c;
    void*    key;              /* +0x10 matched body/component ptr */
};                             /* size 0x18 */

/* --- session 33 additions: map_geometry .bin stream format (0x140918770/918e00/9194d0) ---
   On-disk layout (verified against ALL 1812 shipped *_map_geometry.bin files):
     11 layers x { u16 vert_count, vert_count * 12B {f32 x,y,z}, u16 ind_count, ind_count * u16 }  // counts in [1,0x8000] or 0+0
     10 contours x { u16 count, count * 20B {f32 x,y,z, uv_u, uv_v} }                              // elem via 0x140564500 "pos"/"uv"
   710 files append a trailing u32 zero (ignored; reader stops after contours_9).
   In-memory: layer pair stride 0x30 {verts12B container @+0x00, inds u16 container @+0x18};
   contour container stride 0x18 @+0x210..+0x2e8 holding 20B elems {pos3 @+0/4/8, uv2 @+0xc/+0x10}.
   Vert y is 0.0 in shipped data (flat tile-local XZ plane, x/z in [-500,500]);
   indices max == vert_count-1 in every checked layer. No header/magic. */
struct e_map_geometry_layer_pair {
    void*    verts_buckets;    /* +0x00 (12B elems {f32 x,y,z}) */
    uint32_t verts_cap;        /* +0x08 */
    uint32_t verts_off;        /* +0x0c */
    uint32_t verts_size;       /* +0x10 */
    uint32_t _pad_14;
    void*    inds_buckets;     /* +0x18 (u16 elems) */
    uint32_t inds_cap;         /* +0x20 */
    uint32_t inds_off;         /* +0x24 */
    uint32_t inds_size;        /* +0x28 */
    uint32_t _pad_2c;
};                             /* size 0x30, layers at +0x00..+0x1e0 step 0x30 in map_geometry_data */
struct e_map_geometry_elem20 {
    float    pos[3];           /* +0x00/+0x04/+0x08 ("pos" exchange 0x140564500, stream 12B) */
    float    uv[2];            /* +0x0c/+0x10 ("uv" exchange, stream 8B); contours only */
};                             /* size 0x14 (0x20 padded in container? grow stride (slot*5)<<2 = 20B) */

/* --- session 34 additions: tile entry +0x178 registry; heightfield (B-owned) layout note ---
   e_tile_entry_270 +0x178: u16-id/grid triple ring {buckets@+0x178 cap@+0x180 off@+0x184
   size@+0x188}, 12B elems {uint16_t template_id@+0, int32 gx@+4, int32 gy@+8}; writer
   tile_entry_register_grid_triple_178 0x140589390 (dedup append, grow 0x1408e5170);
   sole caller 0x140857e50 in 855e20. No static reader (s34 census). */
struct e_tile_entry_triple_178 {
    void*    buckets;        /* +0x178 */
    uint32_t cap;            /* +0x180 */
    uint32_t off;            /* +0x184 */
    uint32_t size;           /* +0x188 */
};                           /* header 0x18 at entry+0x178; elems 12B (idx*3)<<2 */
struct e_tile_entry_triple_178_elem {
    uint16_t template_id;    /* +0x00 movzwl [r13+0x10] @0x140857e4b */
    uint16_t _pad_02;
    int32_t  grid_x;         /* +0x04 [rax+0x10] */
    int32_t  grid_y;         /* +0x08 [rax+0x14] */
};                           /* size 0x0c */
/* Heightfield object (B lane owns terrain_heightfield_get 0x140312a90 / _add 0x140312ca0):
   [hf+0]=layer count, [hf+0x60]/[hf+0x64]=layer-index ints (selected layer=idx+1,
   ptr array at [hf+(idx+1)*2*8] i.e. qword ptrs at +0x08..), mutex at +0x78 (8B),
   dirty ring at +0xc8 {buckets@+0 cap@+8 off@+0xc size@+0x10} 20B elems
   {int gx-128@+0, int gy-128@+4, float delta@+8, float new_val@+0xc, int tag@+0x10}. */

/* --- session 35 additions: worldgen template-table host + heightfield caller locals ---
   tile_template_table_register_tracks_and_named_tiles 0x140584a80 host (rcx, == r13 in
   build_tile_placement_table 0x14057da40): entries at host+0x28*k, stride 0x28
   (lea (%rdx,%rdx,4)<<3 @0x140584ae2-ec pattern in phase 2 @0x140588755-59);
   entry+0x10/+0x18 = name string buf/len (compared via 0x1409a1850 @0x1405873f2,
   len cmp @0x1405873dd). Phase-2 node 0x28 {int32 id @+0 (rbp local r13d), void* name @+8}
   allocated 0x14095ca68 @0x14058738b, inserted via quadtree insert 0x1408e2840 @0x14058748b
   with stack key struct {int @rbp+0x130, int @rbp+0x134} (cmovs -128 @0x14058744f/463).
   terrain_point_surface_sample 0x140314470 locals: point struct (doubles) at [rsp+0xe0]
   {x@+0, y@+8, z@+0x10}; cached ptr at [rsp+0xf8]; out obj rbx fields written
   +0x00/+0x04/+0x08/+0x18/+0x1c/+0x20/+0x24/+0x34/+0x38/+0x40/+0x44/+0x48 (branch A vs B
   constants in SYMBOLS-E s35). Caller 0x14049f440 heightfield ptr at [rbp+0x240] (stack
   arg slot [rsp+0x68]), tag at [rbp+0x248]. */
struct e_template_table_entry_28 {
    void*    _field_00;
    void*    _field_08;
    void*    name_buf;    /* +0x10 */
    uint32_t name_len;    /* +0x18 (cmp @0x1405873dd) */
    uint32_t _pad_1c;
};                        /* size 0x28, entries at host+0x28*k in 0x140584a80 */
struct e_template_table_node_28 {
    int32_t  id;          /* +0x00 */
    uint32_t _pad_04;
    void*    name;        /* +0x08 string ptr (rbp+0x70 buf ptr) */
};                        /* size 0x10 in node; alloc'd 0x28 block */

/* --- session 36 additions: heightfield set/bake + world-tick drain ring ---
   terrain_heightfield_set 0x140313010: same object/mutex hf+0x78, bounds |x|,|z|<=128000
   (0x140bb4a80) + y<=10000 (0x140bb49d0) + -128000 (0x140bb5410); cell=round(x/1000+128)
   (div 1000.0 @0x140bb4938, floor-call 0x1409d97d8, bias 0.5 @0x140bb413c, bias-128 @0x140bb4c40)
   + and-0x800000ff wrap (same as get/add s34); selected layer only; dirty rec tag=-1.
   terrain_heightfield_bake_mesh 0x140313370 (no mutex): [grid+0]=layer count,
   [grid+4]=count*1/1024 (0x140bb3d74), [grid+0x74]=dirty/upload flag (upload 0x140314080
   when set), layer ptr array at (signed idx*16)+grid @0x14031340a-43d (same addressing as
   get/add qword ptrs hf+0x08..). 20B dirty elem {int gx-128@+0, int gy-128@+4, float delta@+8,
   float new_val@+0xc, int tag@+0x10} ring hf+0xc8 {buckets@+0 cap@+8 off@+0xc size@+0x10},
   grow 0x1408e3c40 - producers: add (tag=r9d), set (tag=-1), bake-tail (tag=-1).
   world_tick_all_systems 0x1405ebd20 drain ring at host+0xbb4b8 (NOT hf+0xc8):
   {buckets@+0xbb4b8 cap@+0xbb4c0 off@+0xbb4c4 size@+0xbb4c8}, 20B elems same layout,
   consumed @0x1405ecc50-cca4 (vcall *0x260), then freed+zeroed @0x1405eccd5-ea under
   host+0xbb468 mutex. Host heightfield object at world+0xbb3f0 (shim 0x140734470/44b0). */
struct e_heightfield_dirty20 {
    int32_t  gx_minus128;   /* +0x00 */
    int32_t  gy_minus128;   /* +0x04 */
    float    delta;         /* +0x08 (add) / computed-new (set/bake) */
    float    new_val;       /* +0x0c */
    int32_t  tag;           /* +0x10 (add: r9d; set/bake-tail: -1) */
};                          /* size 0x14 */

/* --- session 37 additions: heightfield dirty-ring drain identity (CORRECTS s36) ---
   THE ring at world+0xbb4b8 drained in world_tick_all_systems 0x1405ebd20
   (@0x1405ecc50-cf8) IS the heightfield dirty ring: heightfield obj at
   world+0xbb3f0 (shims 0x140734470/0x1407344b0), ring header at hf+0xc8
   {buckets@+0x00 cap@+0x08 off@+0x0c size@+0x10} == world offsets
   0xbb4b8/0xbb4c0/0xbb4c4/0xbb4c8; mutex hf+0x78 == world+0xbb468.
   Producers (all append 20B {gx-128,gy-128,delta,new_val,tag} via grow
   0x1408e3c40): terrain_heightfield_add 0x140312ca0 (tag=r9d, delta>0 gate),
   terrain_heightfield_set 0x140313010 (tag=-1, value>0 gate),
   terrain_heightfield_bake_mesh 0x140313370 tail (tag=-1, cell-changed gate
   @0x14031381a-1f ucomiss/je).
   Consumer (every world tick, ungated): 5ebd20 locks hf mutex, calls bake
   (which appends its own changed-cell records), then drains the SAME ring:
   per elem vcall c_script_operators slot76 (+0x260) 0x140739140
   (rcx=world+8 holder) -> per-VM script_fire_on_oil_spill 0x1405bcfe0 ->
   Lua handler "onOilSpill" (0x140b9fce8) with args (gx,gy,delta,new_val,
   tag|-true-if--1); then frees buckets + zeroes header (bounded growth).
   Bake takes no mutex itself but its SOLE caller holds hf+0x78 across
   bake+drain (lock @0x1405ecc1a / unlock @0x1405eccf8) — no torn-read.
   s36 "separate ring / consumer unfound / unbounded growth" superseded. */

/* --- session 38 correction: heightfield dirty elem gy forwarding (supersedes s37 finding 4) ---
   Elem {gx@+0, gy@+4, delta@+8, new_val@+0xc, tag@+0x10} (20B) drained in
   world_tick_all_systems @0x1405ecc50: rdx=elem ptr, r8d=tag copy, xmm2=delta,
   xmm3=new_val, stack arg5=tag -> slot76 0x140739140 -> 0x1405bcfe0.
   739140 loads rdx as 64-bit qword [r14] (@0x1407391a9, 49 8b 16) so rdx={gy<<32|gx};
   5bcfe0 spills rdx to [E2+0x10] (@0x1405bcf ea) and reads Lua arg2 from
   [rbp+0x2c]=[E2+0x14]=high dword=gy (@0x1405bd042), arg1 edx=gx. gy is NOT
   dropped. Fragile (depends on spill layout) but correct; do not "fix". */

/* --- session 40 additions: body+0x510/+0x528 lifecycle (write-only registries) ---
   e_voxel_box_24 rings at body+0x510 (clean) / body+0x528 (damaged),
   headers {buckets@+0x510 cap@+0x518 off@+0x51c size@+0x520} /
   {buckets@+0x528 cap@+0x530 off@+0x534 size@+0x538}, stride 24.
   LIFECYCLE (fresh dump e40_51d0_5410.txt): twins 0x1404a51d0/0x1404a5410
   dedup-append {min,max=min+16}, then IMMEDIATELY build extracts
   (0x1404a6d70/0x1404a5a10) and install into cell registries
   body+0x540/+0x588 (473800/473740/4736b0/473410); on empty/failed build
   remove the box via 0x1408bd120 + remove cell via 0x140473910.
   The rings are therefore dedup/rollback bookkeeping, NOT deferred
   queues: no other fn reads the headers (full-text disp census: only
   writer twins + full-reset frees in 0x14049bb80 @0x14049bc95-caa /
   0x1404a8c00 @0x1404a8c52 + clear in 0x1404bce00 @0x1404bd05a-7c +
   ctor zero in 0x14049a390 @0x14049a662-85). s9/s11 "consumer unfound"
   superseded. 0x1408bd120 remove-at-index: shift-left (movups+movsd),
   size--, free-if-empty, shrink-if size<cap/2 && cap>0x20 via
   0x1408e1930(cap>>1). */

/* --- session 41 additions: cell mesh-elem holder layout + 473410 install semantics ---
   e_vehicle_cell_mesh_elem_60 (s40) holder bytes decoded: four 0x10 holders
   {void* geometry@+0, void* mgr@+8} at elem+0x00/+0x10/+0x20/+0x30.
   - elem+0x30 = pair0 holder: ensure via 0x14020ff20 (creates
     c_resource_object_geometry vt 0x140b772e8 + deferred create event
     vt 0x140b68cf8 pushed to mgr ring), bounds doubles [holder+0x00..0x28]
     OVERWRITE the ptr/mgr words when written -- wait, no: 0x1408d45a0's
     rdx is the holder base @0x1404734a7, its arg2 = bounds ptr; the
     sentinel stores land at [rdx+0x00..0x28] = elem+0x30..0x58 (past the
     0x10 holder). Bounds block (pair0 only, 0x1408d45a0): min doubles
     @elem+0x30/+0x38/+0x40, max doubles @elem+0x48/+0x50/+0x58; sentinel
     +/-DBL_MAX-class when vert_count==0. Geometry update via 0x1408f74b0
     (vertex event vt 0x140b6abe8 cap [temp+0x20] stride 0x1c + index
     event vt 0x140b6e558 cap [temp+0x24]; temp buffers transferred by
     swap, not copied).
   - elem+0x10 = pair1 holder, elem+0x20 = pair2 holder: same ensure +
     register, NO bounds call (their bytes past +0x08 keep prior contents).
   - elem+0x00 = holder cleared by 473740 via 0x1408f75c0 (destroy event
     vt 0x140b83b98 + null +0/+8) but NEVER written by 473410 (census:
     473410 stores only +0x10/+0x20/+0x30). Install does NOT clear first:
     473410 ensures then overwrites buffers via the deferred events;
     clearing is 473740's job (three calls: +0x00/+0x10/+0x20) -- pair0's
     +0x30 holder is NOT cleared by 473740 (asymmetry, see PROGRESS s41).
   Temp layout (stack, reused per pair in 473410): {verts_buf@+0x00,
   verts_bytecap@+0x08, idx_buf@+0x10, idx_bytecap@+0x18, vert_count@+0x20,
   idx_count@+0x24} (0x28 B), init by 0x1408d4830 (alloc count*0x1c /
   count*2 via 0x1409b6adc align 0x10), freed after register only if a
   buffer remained non-empty (swap leftovers). */
struct e_cell_mesh_holder_10 {
    void* geometry;   /* +0x00 (c_resource_object_geometry ptr) */
    void* mgr;        /* +0x08 */
};                           /* size 0x10; pair0 bounds block follows holder:
                                min @elem+0x30..0x40, max @elem+0x48..0x58 (8d45a0) */
struct e_temp_mesh_28 {
    void*    verts_buf;      /* +0x00 */
    uint32_t verts_bytecap;  /* +0x08 */
    void*    idx_buf;        /* +0x10 */
    uint32_t idx_bytecap;    /* +0x18 */
    uint32_t vert_count;     /* +0x20 */
    uint32_t idx_count;      /* +0x24 */
};                           /* size 0x28, stack temp in 473410 */

/* --- session 42 additions: tile scatter/create path layouts ---
   tile_placement_scatter_find_spot 0x140577bc0 locals (rbp frame, sub 0xc0):
   candidate pair {int32 x @[-39], int32 y @[-35]} (stored @0x140577cd0/d3);
   failure: *out_pair qword = 0 @0x140577dc0; success: *out_pair = candidate
   qword @0x140577e8a-8e then wrapper 0x140577770 creates holder.
   LCG: state ptr [rbp+cf] (caller-owned dword in 57da40, passed as rdi/arg4);
   steps state = state*0x343fd + 0x269ec3 (imul/add @0x140577c2d-34 etc.),
   rand = (state>>16) & 0x7fff; bound eax=[rbp+af] (int16 range arg, <=0 ->
   no random offset, candidate = origin+defaults); second-axis bound uses
   (bound - first_offset). Bit16 of extra rand negates y @0x140577cbc-c2.
   0x140577770 wrapper: name lookup 0x140576680({+0x10 len, +0x08?} query)
   then 0x140577860 body: name string {ptr@+0, len@+8, cap@+0xc} copied to
   holder+0xd8 (buf), holder+0xe0 (len); sanities: [rbp+bf] name==NULL -> NULL
   return (no holder). Holder create shell 0x140579670: alloc 0xe8
   (0x14095ca68 @0x14057968f), ctor 0x140572260, gx-=table+0x34, gy-=
   table+0x30 @0x1405796ae/b1. 577860 tail: if [holder+0xbc]!=0 writes
   height-point triple {gx*4.0f @+8, gy*4.0f @+0xc, [holder+0xc4] @+0x10}
   via sink 0x1408d4490 @0x140577b23-74 -- reads holder+0xc4 (sea_floor);
   create path calls 0x140572640 which DOES copy sea_floor (s13 scope). */
struct e_tile_scatter_candidate_8 {
    int32_t x;  /* +0x00 grid x (candidate, before +table origin add) */
    int32_t y;  /* +0x04 grid y */
};                           /* size 8; *out_pair = qword of this on success, 0 on exhaustion */
struct e_tile_name_query_10 {
    char*    buf;   /* +0x00 */
    int32_t  len;   /* +0x08 (compared @0x1405766cf) */
    int32_t  cap;   /* +0x0c */
};                           /* size 0x10; MSVC-string-like, returned ptr = elem+0x10 */

/* --- 2026-12-09 session 43: quadtree range-collect (0x1408e2570) ---
   Recursive collect over the tile-grid quadtree (same tree as point
   lookup 0x1408e2770 / insert 0x1408e2840, table+8 root slots).
   Node square is [key, key+span) per axis (int32 grid coords, keys
   are quadrant origins in {-128,...} or {0,...}); strict-overlap
   test vs query [lo,hi] (edge-touching rejects). Leaf at span==1:
   payload = [node] (8B leaf holder, [leaf]=payload per insert
   0x1408e2840 @0x1408e2883) pushed onto out ptr-ring.
   CORRECTION (s44, supersedes the s43 anomaly note): child_span =
   span>>1 -- MSVC signed-divide-by-2 idiom `mov span->eax; cltd;
   sub %edx,%eax; sar` @0x1408e2658-667 (collect) / @0x1408e28b7-bc
   (insert) / @0x1408e27a8-b5 (lookup). edx is the sign-extension of
   eax=span, NOT key.y (the [r13+4] key.y load @0x1408e25c1 is dead
   by then). All quadrants halve 128->64->...->1 in 7 levels; the
   s43 "(span-key.y)>>1 / negative quadrants never halve" reading
   was a misread of cltd and is withdrawn (PROGRESS s44 finding 1).
   Insert (0x1408e2840) and teardown (0x1408e2950) use the identical
   rule; public wrappers are 0x1408af850 / 0x1408af900. No patch:
   the span math was already correct. */
struct e_quadtree_collect_key {
    int32_t x;  /* +0x00 quadrant origin x */
    int32_t y;  /* +0x04 quadrant origin y */
};                           /* size 8, passed by pointer on stack */

/* --- 2026-12-09 session 44: tile-grid quadtree node/payload ---
   Internal node = 32B, four child pointers at +0x00/+0x08/+0x10/+0x18
   (insert cmovge lane offsets {0,8,0x10,0x18} @0x1408e28db-f9;
   teardown frees 0x20B nodes @0x1408e29a3). Leaf = 8B holder,
   [leaf]=payload (insert @0x1408e2883). Container root pointer at
   [container+8] (wrapper 0x1408af850 lazily allocs; 0x1408af900
   tears down and zeroes). Teardown frees payloads inline at
   span<=2: payload is a 0x88B object with ptr+len/cap pairs at
   +0x68/+0x70, +0x38/+0x40, +0x20/+0x28 and a sub-object at +0x50
   cleared via 0x1408b9170 (@0x1408e29d9) -- field semantics
   inferred from free/zero patterns only (s44 finding 4). */
struct e_tile_grid_node_32 {
    struct e_tile_grid_node_32* child[4];  /* +0x00..+0x18 */
};                                          /* size 0x20 */
struct e_tile_grid_leaf_8 {
    void* payload;             /* +0x00 ([leaf]=payload @0x1408e2883) */
};                                          /* size 8 */
struct e_tile_grid_payload_88_partial {
    void* f00;                 /* +0x00 freed if non-NULL @0x1408e2a15-22 */
    uint8_t _pad_08[0x18];     /* +0x08..+0x1f unknown */
    void* strbuf_20;           /* +0x20 string buffer, freed @0x1408e2a00 */
    uint32_t strlen_28;        /* +0x28 cap/len, zeroed @0x1408e2a0d */
    void* f2c;                 /* +0x2c zeroed @0x1408e2a11 */
    uint8_t _pad_30[8];        /* +0x30..+0x37 unknown */
    void* strbuf_38;           /* +0x38 string buffer, freed @0x1408e29e5 */
    uint32_t strlen_40;        /* +0x40 cap/len, zeroed @0x1408e29f2 */
    void* f44;                 /* +0x44 zeroed @0x1408e29f6 */
    uint8_t _pad_48[8];        /* +0x48..+0x4f unknown */
    uint8_t subobj_50[0x18];   /* +0x50..+0x67 cleared via 0x1408b9170 */
    void* strbuf_68;           /* +0x68 string buffer, freed @0x1408e29c0 */
    uint32_t strlen_70;        /* +0x70 cap/len, zeroed @0x1408e29cd */
    void* f74;                 /* +0x74 zeroed @0x1408e29d1 */
    uint8_t _pad_78[0x10];     /* +0x78..+0x87 unknown */
};                                          /* size 0x88 */

/* --- 2026-12-09 session 45 additions: payload+0x50 0x30-elem ring + wrapper containers ---
   hash-ring header (generic): { void* buckets @+0x00, uint32_t cap @+0x08,
   uint32_t off @+0x0c, uint32_t size @+0x10 } -- slot = (off+i)%cap via divl.
   0x30B elem (payload+0x50 sublist, type72 @0x140861ccf + teardown):
     qword @+0x00 zeroed by append 0x1408b9200 @0x1408b9259
     qword @+0x08 zeroed @0x1408b925c
     qword @+0x10 zeroed @0x1408b9260
     string {buf@+0x18, len/cap@+0x20} init empty @0x1408b926f (0x14017b550),
       freed by clear 0x1408b9170 @0x1408b91b3 (+0x18 tested, 0x1409b6ac0)
     dword @+0x28 = 0 on append @0x1408b9275; type72 copies [src+0x28] @0x140861d44-47
   Codec ring at payload+0x58 (0x1402208e0 stream path) uses the SAME
   append/clear helpers but is a SEPARATE field -- do not merge with +0x50.
   Tile-grid tree holder (0x28B, consumed by 8b9080/5f3c90 clears):
     root node ptr @+0x08 ([container+8] in 8af850/8af900 wrapper terms);
     stride (slot*5)<<3 in ring walks @0x1408b90aa / @0x1405f3d0a.
   World owners (type72 case @0x140861900, r13=world):
     ring @world+0x18010 (slot0/1 grids cleared via 8af900 @0x14086194d/95f;
       slot0 also receives payload insert @0x140861b6e)
     ring @world+0x18028 (sibling ptr list; 8b8fa0 append @0x140861b80
       when [r14d]==0, else payload reused -- dual-list shape). */
struct e_hash_ring_48elem {
    void* f00;                 /* +0x00 */
    void* f08;                 /* +0x08 */
    void* f10;                 /* +0x10 */
    void* strbuf_18;           /* +0x18 string buffer (empty-init, freed on clear) */
    uint32_t strflags_20;      /* +0x20 zeroed alongside @0x1408b91b8 path */
    uint32_t val_28;           /* +0x28 copied in type72 refill @0x140861d44 */
};                                          /* size 0x30 */

/* --- 2026-12-09 session 46: initialise_map_data 0x90-elem wire layout (CORRECTS s45 payload+0x58 note) ---
   Owner class: c_server_to_client_event_initialise_map_data (RTTI TD 0x140cd4020,
   single-slot vtable 0x140ba0aa8, slot0=serialize 0x140220b60). Event alloc 0x40B,
   wire code 0x48 (72 decimal) stored @+0x08 at both creation sites
   (factory 0x140228c00 @0x140229bfe; apply 0x140852eb0 @0x140853860).
   Event object fields consumed by serialize 220b60:
     +0x10 ring hdr {buckets@+0x10, cap@+0x18, off@+0x1c, size@+0x20} of 0x90B elems
       (clear 8ec560, append 8d4380, stride (slot*9)<<4)
     +0x28 8B-elem ptr ring (sibling list; exchange 8f8820 tail @0x140220c60)
   0x90B wire element (codec 2208e0, fields relative to elem):
     +0x00 string16 {buf@+0x00, len@+0x08, cap@+0x0c} (codec 1889c0 @0x1402208fb)
     +0x10 qword @0x140220915
     +0x18 dword, +0x1c dword, +0x20 dword (dwords @0x140220948/978/a8)
     +0x28 ring hdr {buckets@+0x28,cap@+0x30,off@+0x34,size@+0x38} 0x18B records
     +0x40 ring hdr {buckets@+0x40,cap@+0x48,off@+0x4c,size@+0x50} 0x18B records
     +0x58 ring hdr {buckets@+0x58,cap@+0x60,off@+0x64,size@+0x68} 0x30B entries
       (clear 8b9170 @0x140220a78; entries via 93d790)
     +0x70 ring hdr {buckets@+0x70,cap@+0x78,off@+0x7c,size@+0x80} 0x28B records
       (exchange 8f86c0 tail @0x140220b50; per-rec codec 2207b0 fragment)
     +0x88 byte flag (bool-normalized) @0x140220a28
     +0x8c dword @0x140220a44
   Entry of +0x58 ring (0x30B, codec 93d790):
     +0x00 0x18B blob (guarded >=0x18)
     +0x18 string16 {buf@+0x18,len@+0x20,cap@+0x24} (codec 1889c0)
     +0x28 dword (guarded >=4)
   Record of +0x70 ring (0x28B, codec 2207b0 fragment):
     +0x00 0x18B blob; +0x18 dword; +0x1c byte flag (bool); +0x20 dword
   Record of +0x28/+0x40 rings (0x18B): blob only (inline copy in 8f84e0).
   DISTINCT from 0x88 tile-grid payload (ctor 86e0a0, sole caller type-72
   @0x140861afe) and its +0x50 ring (s45); the shared first 0x8c bytes
   (name string @+0, zeros, +0x80 dword) come from the duplicated ctor
   bodies 86e0a0/8d4380. Do not merge +0x50 (payload) with +0x58 (elem). */
struct e_initialise_map_data_event_40 {
    void* vtable;              /* +0x00 = 0x140ba0aa8 */
    uint64_t wire_code_48;     /* +0x08 = 0x48 (factory/apply imm) */
    uint8_t _pad_10[0x30];     /* +0x10..0x3f: rings at +0x10 (0x90 elems) and +0x28 (8B ptrs) */
};                                          /* size 0x40 alloc */
struct e_map_data_elem_90 {
    void* name_buf;            /* +0x00 string16 buf */
    uint32_t name_len;         /* +0x08 */
    uint32_t name_cap;         /* +0x0c */
    uint64_t f10;              /* +0x10 qword */
    int32_t f18;               /* +0x18 */
    int32_t f1c;               /* +0x1c */
    int32_t f20;               /* +0x20 */
    uint8_t _pad_24[4];        /* +0x24..0x27 */
    uint8_t ring28_hdr[0x18];  /* +0x28 0x18B-rec ring hdr {buckets,cap,off,size} */
    uint8_t ring40_hdr[0x18];  /* +0x40 0x18B-rec ring hdr */
    void* ring58_buckets;      /* +0x58 */
    uint32_t ring58_cap;       /* +0x60 */
    uint32_t ring58_off;       /* +0x64 */
    uint32_t ring58_size;     /* +0x68 */
    uint8_t ring70_hdr[0x18];  /* +0x70 0x28B-rec ring hdr */
    uint8_t flag_88;           /* +0x88 (bool) */
    uint8_t _pad_89[3];        /* +0x89..0x8b */
    int32_t f8c;               /* +0x8c */
};                                          /* size 0x90 */
struct e_map_data_entry_30 {
    uint8_t blob_00[0x18];     /* +0x00 18B blob */
    void* str_buf_18;          /* +0x18 string16 buf */
    uint32_t str_len_20;       /* +0x20 */
    uint32_t str_cap_24;       /* +0x24 */
    int32_t val_28;            /* +0x28 */
};                                          /* size 0x30 */
struct e_map_data_tailrec_28 {
    uint8_t blob_00[0x18];     /* +0x00 18B blob */
    int32_t f18;               /* +0x18 */
    uint8_t flag_1c;           /* +0x1c (bool) */
    uint8_t _pad_1d[3];        /* +0x1d..0x1f */
    int32_t f20;               /* +0x20 */
};                                          /* size 0x28 */

/* --- 2026-12-09 session 47 additions: 852eb0 remainder + factory delegate stubs ---
   build_all_owner_events 0x140852eb0 (12144B) event blocks in order:
     wire 0x06, 0x58, 0x43(67 island positions), 0x48(72 map data:
       event 0x40 {vt 0x140ba0aa8, wire@+8, ring@+0x10=0x90elems,
       ring@+0x28 empty ptr-ring (zeroed @0x140853888-897, never
       filled in block)}, pushed to [owner+0x108] outbound ring
       @0x1408538db), 0x44(68 init_tile: holder string @+0xd8/+0xe0
       copied, byte @+0x28=[holder+0xcd]), 0x3e(62), 0x42(66),
       0x41(65 0x70B), 0x4d(77), 0x7a(122), 0x80(128), 0x03.
   Holder (tile holder) subrings copied into 0x90 elem:
     ring28 hdr {buckets@elem+0x28,cap@+0x30,off@+0x34,size@+0x38}
       0x18B recs from holder ring @holder+0x38 (cap@+0x40) filtered
       [rec+0x80]==6 -- GATED by [holder+0xcc]!=0 @0x140853b2b.
     ring40 hdr {buckets@elem+0x40,cap@+0x48,off@+0x4c,size@+0x50}
       duplicate copy, same gate.
     ring70 hdr {buckets@elem+0x70,cap@+0x78,off@+0x7c,size@+0x80}
       0x28B recs from holder ring @holder+0x80 (cap@+0x88) --
       NOT gated (loop @0x140853c6f); dst f32@+0x20 = 1.0f/[src+0x30].
     ring58 hdr {buckets@elem+0x58,cap@+0x60,off@+0x64,size@+0x68}
       0x30B entries via 0x1408b9200 -- NOT gated (loop @0x140853db1).
   Factory 0x140228c00 delegate stubs (wire 54-61 etc.): 6 insns,
   call 0x1408f8xxx(stream) constructs event (alloc+imm+vt+slot0),
   push 0x1408f4750. Examples: wire54->8f8c80 (0x40,0x36,0x140b53948),
   wire121->8f8cf0 (0x18,0x79,0x140b51350), wire125->8f9090
   (0x30,0x7d,0x140b57778), wire122->8f91e0, wire128 inline
   (0x28,0x80,0x140b57920 set_inventory). Getter 0x1408d4460:
   32 E8 callers all in type-72 case 0x14085f6a0. */

/* --- 2026-12-09 session 48 additions: factory delegate helpers (wires 54-61 + full map) + add_vehicle builder ---
   Factory 0x140228c00 delegate stub shape (66 wires: 54-61,121,122,125-127,129-132,141,146-159,162-169,171-196):
     mov %rsi,%rdx; call helper(stream); mov %rax,%rdx; mov %rdi,%rcx; call 0x1408f4750(ring push); jmp exit.
   Helper shape (65-162B .pdata each, sole E8 caller = its stub, raw census e48_scan.py):
     alloc via 0x14095ca68(size); EITHER inline (movq $wireimm,0x8(%rax) + lea-vt + zeroes) OR ctor-form
     (call ctor(obj) which sets imm+vt+zeroes); indirect slot0 call *(%rax_or_%r8); ret obj.
     Inline helpers: wireimm @+8 in helper body. Ctor-form helpers (wires 55,58 in the 54-61 neighbour band):
     imm/vt live in ctor -- 224270 (wire 0x37 add_map_vehicle, vt 0x140b02968, slot0 0x1402242f0) and
     224450 (wire 0x3a add_map_object, vt 0x140b56328, slot0 0x1402244e0). Alloc sizes stay in helpers.
     CORRECTION: ctor 0x14021f920 sets imm 0x2b + vt 0x140b62d30 = c_server_to_client_event_add_vehicle
     (TD-verified, slot0 0x14021fa00), NOT remove_vehicle (s47 map second-vt read withdrawn).
   Wire 54-61 neighbour band (between damage 52/53 and tile-load 62-72):
     54 alloc 0x40 imm 0x36 vt 0x140b53948 purchase_fuel_from_vehicle slot0 0x140224030
     55 alloc 0x68 ctor 224270 add_map_vehicle (vt 0x140b02968 slot0 0x1402242f0, imm 0x37 in ctor)
     56 alloc 0x18 imm 0x38 vt 0x140b72af8 remove_map_vehicle slot0 0x14021de90
     57 alloc 0x30 imm 0x39 vt 0x140b809c0 update_map_vehicle slot0 0x140224840 (+0x2c dword 0x3f800000)
     58 alloc 0x80 ctor 224450 add_map_object (vt 0x140b56328 slot0 0x1402244e0, imm 0x3a in ctor)
     59 alloc 0x18 imm 0x3b vt 0x140afab08 remove_map_object slot0 0x14021de90
     60 alloc 0x50 imm 0x3c vt 0x140b8dbe0 add_map_line slot0 0x140224710 (+0x40 qword 0x3f800000, +0x48 dword -1)
     61 alloc 0x18 imm 0x3d vt 0x140ba4fc0 remove_map_line slot0 0x14021de90
     Full 66-helper table (alloc/imm/vt/slot0/class): worker-E/e48_helpers2_out.txt.
   Builder 0x14022cf40 s2c_add_vehicle_make_and_push (458B): alloc 0xe0, ctor 21f920, stores
     r8d @+0xcc, 32B copy r9->+0x10, string-> +0x90 (len @+0x98), qword triple -> +0xb0/+0xb8/+0xc0,
     dword edx -> +0xc8, bytes @+0xd0..+0xd9, string -> +0xa0 (len @+0xa8), ring-push (grow 8e2260).
     Callers: host-load loop @0x14085415a (852eb0), vehicle-create @0x1405dfb57/@0x1405dfc35 (5ddc50).
   Maker 0x14022f470 sync_creative_menu_settings (555B): alloc 0x38, imm 0x88, vt 0x140b11278,
     33 byte fields @+0x10..+0x30 from edx/r8b/r9b + stack args (note +0x21/+0x22 swapped stores),
     ring-push. Host caller @0x140855d73 is inside 852eb0 (containing()==852eb0 verified), NOT 851de0. */
struct e_s2c_add_vehicle_event_e0_partial {
    void* vtable;              /* +0x00 = 0x140b62d30 (ctor 0x14021f920) */
    uint64_t wire_code_2b;     /* +0x08 = 0x2b (43) */
    uint8_t vec32_10[0x20];    /* +0x10 32B copy from r9 in builder 22cf40 */
    uint8_t _pad_30[0x60];     /* +0x30..+0x8f ring hdrs / doubles init by ctor (0x3ff... at +0x38/+0x60/+0x88) */
    void* strbuf_90;           /* +0x90 string (empty-init by ctor 21f920 via 17b550) */
    uint32_t strlen_98;        /* +0x98 set in builder @0x14022cfea */
    void* strbuf_a0;           /* +0xa0 string (empty-init by ctor) */
    uint32_t strlen_a8;        /* +0xa8 set in builder @0x14022d07f */
    uint8_t _pad_ac[4];        /* +0xac..+0xaf */
    uint64_t triple_b0_0;      /* +0xb0 qword triple from [rsp+0x68] */
    uint64_t triple_b8_1;      /* +0xb8 */
    uint64_t triple_c0_2;      /* +0xc0 */
    int32_t id_c8;             /* +0xc8 = edx arg @0x14022d0a1 */
    int32_t flag_cc;           /* +0xcc = r8d arg @0x14022cf77 */
    int32_t val_d0;            /* +0xd0 from stack @0x14022d020 */
    uint8_t byte_d4;           /* +0xd4 */
    uint8_t byte_d5;           /* +0xd5 */
    uint8_t byte_d6;           /* +0xd6 */
    uint8_t byte_d7;           /* +0xd7 */
    uint8_t byte_d8;           /* +0xd8 */
    uint8_t byte_d9;           /* +0xd9 */
    uint8_t _pad_da[6];        /* +0xda..+0xdf tail pad to 0xe0 alloc */
};                                          /* size 0xe0 alloc */

/* ==== Session 49 (2026-12-09) queue helpers in 852eb0 + E-band slot0 codecs ====
   Dumps: e49_22e240.txt, e49_22fd80.txt, e49_22b6e0(_full).txt, e49_224030/2242f0/2244e0/224710/224840*.txt;
   census e49_scan.py/_out.txt. Stream/exchange convention (all 5 slot0 bodies): stream obj at rdx --
   [stream+0x08]=cursor ptr, [stream+0x10]=remaining i32, byte [stream+0x14]: 0=read(cursor->obj) else
   write(obj->cursor); movups+movsd = 24B block (16B + 8B) NOT a vec4 (4x f64 + 2x i32 equiv); str16 via
   0x1401889c0(stream, str); str16 copy-in via 0x14017ca10(+len) + 0x1409a1120(buf,len+1). Ring-push grow
   0x1408e2260 min 0x20, slot = ([obj+0x10] with cap [obj+8] via div by [obj+8]). */
struct e_s2c_add_tile_event_20 {          /* wire 0x45/69, vt 0x140b3640->0x140ba3640, slot0 0x140221180, alloc 0x20, builder 22e240 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_45;     /* +0x08 = 69 */
    int32_t grid_x_10;         /* +0x10 edx low dword (holder+0xc in 852eb0) */
    int32_t grid_y_14;         /* +0x14 stack dword (holder+0x10) */
    uint8_t purchased_18;      /* +0x18 = r8b ([holder+0xcd]) */
    uint8_t _pad_19[7];        /* +0x19..+0x1f tail pad to 0x20 alloc */
};                                          /* size 0x20 alloc */
struct e_s2c_queue_event_30_str {         /* wire 0x7d/125 add_local_research builder 22fd80 (vt 0x140b57778, slot0 0x140224ee0) */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_7d;     /* +0x08 = 125 */
    int32_t field_10;          /* +0x10 ebx (edx/[rdx] at callers) */
    int32_t field_14;          /* +0x14 edi (r8d/[rdx+4]) */
    void* strbuf_18;           /* +0x18 str16 from r9 (lea [entry+8]) */
    uint32_t strlen_20;        /* +0x20 = [r9+8] */
    uint8_t _pad_24[4];        /* +0x24 */
    int32_t field_28;          /* +0x28 stack dword ([rsp+0x70]/[entry+0x18]) */
    uint8_t _pad_2c[4];        /* +0x2c..+0x2f tail pad to 0x30 alloc */
};                                          /* size 0x30 alloc */
struct e_s2c_chat_message_event_30 {      /* wire 1, vt 0x140b4d678, slot0 exchange (F/G lane), builder 22b6e0 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_1;      /* +0x08 = 1 */
    void* strbuf_10;           /* +0x10 str16 copy of r8 arg */
    uint32_t strlen_18;        /* +0x18 = [r8+8] */
    uint8_t _pad_1c[4];        /* +0x1c */
    void* strbuf_20;           /* +0x20 str16 copy of rdx arg */
    uint32_t strlen_28;        /* +0x28 = [rdx+8] */
    uint8_t _pad_2c[4];        /* +0x2c..+0x2f tail pad to 0x30 alloc */
};                                          /* size 0x30 alloc */
struct e_s2c_purchase_fuel_event_40 {     /* wire 0x36/54, vt 0x140b53948, slot0 0x140224030 (no .pdata), alloc 0x40 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_36;     /* +0x08 = 54 */
    int32_t i32_10;            /* +0x10 */
    int32_t i32_14;            /* +0x14 */
    int32_t i32_18;            /* +0x18 */
    int32_t i32_1c;            /* +0x1c */
    int32_t i32_20;            /* +0x20 */
    int32_t i32_24;            /* +0x24 */
    uint8_t block24_28[0x18];  /* +0x28 24B (movups 16 + movsd 8) */
    uint8_t _pad_40[0];        /* to 0x40 alloc (0x28+0x18=0x40 exactly) */
};                                          /* size 0x40 alloc */
struct e_s2c_add_map_vehicle_event_68 {   /* wire 0x37/55, vt 0x140b02968, slot0 0x1402242f0 346B, ctor 224270, alloc 0x68 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_37;     /* +0x08 = 55 */
    int32_t i32_10;            /* +0x10 */
    uint8_t _pad_14[4];        /* +0x14 */
    uint8_t block24_18[0x18];  /* +0x18 24B */
    uint8_t block16_30[0x10];  /* +0x30 16B movups */
    uint8_t byte_40;           /* +0x40 */
    uint8_t bool_41;           /* +0x41 bool-as-byte (sete normalize) */
    uint8_t _pad_42[6];        /* +0x42..+0x47 */
    void* strbuf_48;           /* +0x48 str16 via 1889c0 */
    uint32_t strlen_50;        /* +0x50 (inside 1889c0 str16 layout) */
    uint8_t _pad_54[4];        /* +0x54 */
    void* strbuf_58;           /* +0x58 str16 via 1889c0 tail-jmp */
    uint32_t strlen_60;        /* +0x60 */
    uint8_t _pad_64[4];        /* +0x64..+0x67 tail pad to 0x68 alloc */
};                                          /* size 0x68 alloc */
struct e_s2c_add_map_object_event_80 {    /* wire 0x3a/58, vt 0x140b56328, slot0 0x1402244e0 558B, ctor 224450, alloc 0x80 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_3a;     /* +0x08 = 58 */
    int32_t i32_10;            /* +0x10 */
    int32_t i32_14;            /* +0x14 */
    uint8_t block24_18[0x18];  /* +0x18 24B */
    uint8_t block24_30[0x18];  /* +0x30 24B */
    uint8_t _pad_48[4];        /* +0x48 i32 -1 init by ctor, wire-exchanged LAST (after +0x7c) */
    int32_t i32_4c;            /* +0x4c */
    int32_t i32_50;            /* +0x50 */
    uint8_t _pad_54[4];        /* +0x54 */
    void* strbuf_58;           /* +0x58 str16 via 1889c0 */
    uint32_t strlen_60;        /* +0x60 */
    uint8_t _pad_64[4];        /* +0x64 */
    void* strbuf_68;           /* +0x68 str16 via 1889c0 */
    uint32_t strlen_70;        /* +0x70 */
    uint8_t _pad_74[4];        /* +0x74 */
    int32_t flag_78;           /* +0x78 ctor qword 0x3f800000 (f32 bits 1.0f) */
    int32_t i32_7c;            /* +0x7c */
};                                          /* size 0x80 alloc */
struct e_s2c_add_map_line_event_50 {      /* wire 0x3c/60, vt 0x140b8dbe0, slot0 0x140224710 (no .pdata), alloc 0x50 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_3c;     /* +0x08 = 60 */
    uint8_t block24_10[0x18];  /* +0x10 24B */
    uint8_t block24_28[0x18];  /* +0x28 24B */
    int32_t flag_40;           /* +0x40 ctor qword 0x3f800000 (f32 bits) */
    int32_t i32_44;            /* +0x44 */
    int32_t i32_48;            /* +0x48 ctor dword -1 */
};                                          /* size 0x50 alloc */
struct e_s2c_update_map_vehicle_event_30 { /* wire 0x39/57, vt 0x140b809c0, slot0 0x140224840 (no .pdata), alloc 0x30 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_39;     /* +0x08 = 57 */
    int32_t i32_10;            /* +0x10 */
    uint8_t block12_14[0x0c];  /* +0x14 12B (movsd 8 + dword @+0x1c) */
    uint8_t block16_20[0x10];  /* +0x20 16B movups */
};                                          /* size 0x30 alloc */

/* ==== Session 50 (2026-12-09) 852eb0-sender codec set completed ====
   Dumps: e50_221180.txt, e50_224ee0.txt, e50_22d250.txt, e50_783450.txt, e50_5794a0_full.txt; census e50_scan.py/_out.txt.
   Shared slot0 0x140221180 is the {i32,i32,bool} codec for SIX vtables (add_tile 0x140ba3640,
   recover_character x2, set_animal_dragging, purchase_island, sync_fire_magnitude) -- identical
   wire shape, different classes; do not merge the classes. */
struct e_s2c_add_tile_event_20_v2 {       /* wire 0x45/69, vt 0x140ba3640, slot0 0x140221180 (no .pdata), alloc 0x20 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_45;     /* +0x08 = 69 */
    int32_t grid_x_10;         /* +0x10 */
    int32_t grid_y_14;         /* +0x14 */
    uint8_t purchased_18;      /* +0x18 bool (sete-normalized) */
    uint8_t _pad_19[7];        /* +0x19..+0x1f tail pad to 0x20 alloc */
};                                          /* size 0x20 alloc */
struct e_s2c_add_local_research_event_30 { /* wire 0x7d/125, vt 0x140b57778, slot0 0x140224ee0 171B, alloc 0x30 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_7d;     /* +0x08 = 125 */
    int32_t field_10;          /* +0x10 */
    int32_t field_14;          /* +0x14 */
    void* strbuf_18;           /* +0x18 str16 via 1889c0 */
    uint32_t strlen_20;        /* +0x20 */
    uint8_t _pad_24[4];        /* +0x24 */
    int32_t field_28;          /* +0x28 */
    uint8_t _pad_2c[4];        /* +0x2c..+0x2f tail pad to 0x30 alloc */
};                                          /* size 0x30 alloc */
struct e_s2c_set_currency_event_18 {      /* wire 0x62/98, vt 0x140b5e208, slot0 0x14021fde0 (F lane), alloc 0x18, builder 22d250 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_62;     /* +0x08 = 98 */
    int32_t balance_10;        /* +0x10 (builder edx; [game+0xbbb28] at 783450 site) */
    int32_t field2_14;         /* +0x14 (builder r8d; [game+0xbbb2c] at 783450 site) */
};                                          /* size 0x18 alloc */
/* begin_research applied record (783450 alloc 0x28, pushed into game+0xbb670 ring):
   +0x00 i32 = [def+0x44]; +0x04 i32 = [def]; +0x08 str16 (copy of def+8, len @+0x10=[def+0x10]);
   +0x18 i32 = 0 (written twice: alloc-fill @0x140783581 and post-push @0x140783603);
   +0x20 qword = 0. Def lookup: mode [req+0x10]==1 -> registry_find_by_name 0x14046e640(game+0xbb670, req+0x18);
   ==0 -> ring scan game+0xbb6a0 for [entry+0x44]==0 && [entry]==[req+0x14].
   Cost gate: [game+0xbbb2c] >= [def+0x3c] (signed), then [game+0xbbb2c] -= [def+0x3c] @0x14078360d. */

/* ==== Session 51 (2026-12-09) neighbouring slot0 codecs + inventory makers ====
   Dumps: e51_221250.txt, e51_2212d0.txt, e51_221180_221d90.txt, e51_22fe80.txt,
   e51_22ff70.txt, e51_225020.txt, e51_783690.txt; censuses e51_scan.py/_out.txt,
   e51_scan2.py, RTTI e51_rtti.py (TD name at TD+16, COL sig=1, TD@COL+12). */
struct e_s2c_set_camera_position_event_28 { /* wire 8, vt 0x140b05c30, slot0 0x140221250 (no .pdata), alloc 0x28? (factory r13-sized; maker not censused) */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_08;     /* +0x08 = 8 */
    uint8_t block12_10[0x0c];  /* +0x10 12B (movsd 8 + dword @+0x18) */
    uint8_t block16_1c[0x10];  /* +0x1c 16B movups */
};                                          /* wire payload 28B after +0x10 */
struct e_s2c_set_net_stats_event_30 {       /* wire 5, vt 0x140b76530, slot0 0x1402212d0 (no .pdata) */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_05;     /* +0x08 = 5 */
    int32_t i32_10;            /* +0x10 */
    uint16_t u16_14;           /* +0x14 (movzwl) */
    uint8_t _pad_16[2];        /* +0x16 */
    int32_t i32_18;            /* +0x18 */
    int32_t i32_1c;            /* +0x1c */
    int32_t i32_20;            /* +0x20 */
    int32_t i32_24;            /* +0x24 */
    int32_t i32_28;            /* +0x28 */
    int32_t i32_2c;            /* +0x2c */
};                                          /* size 0x30 */
struct e_s2c_set_inventory_item_event_38 {  /* wire 0x26/38, vt 0x140b76548, slot0 0x140225020 212B, maker 22fe80, alloc 0x38 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_26;     /* +0x08 = 38 */
    int32_t id_10;             /* +0x10 (maker edx) */
    int32_t kind_14;           /* +0x14 (maker r8d) */
    void* strbuf_18;           /* +0x18 str16 via 0x14021d3f0 in exchange; maker copies 24B vec r9->@+0x18 (buf/len/cap) */
    uint32_t strlen_20;        /* +0x20 */
    uint8_t _pad_24[4];        /* +0x24 str16 cap dword; maker writes 0xffffff00 here BEFORE the 24B copy @0x14022fef1 overwrites +0x18..+0x2f (dead init) */
    uint32_t dword_28;         /* +0x28 part of copied 24B vec (maker byte 0xff @+0x28 + dword 0 @+0x2c overwritten by copy) */
    uint8_t _pad_29[3];
    int32_t dword_30;          /* +0x30 maker: [r9+0x18] */
    uint8_t flag_34;           /* +0x34 bool (sete-normalized in exchange; maker stack byte) */
    uint8_t _pad_35[3];        /* +0x35..0x37 tail pad to 0x38 alloc */
};                                          /* size 0x38 alloc; NOTE +0x24/+0x28 maker inits: dword 0xffffff00 @+0x24, byte 0xff @+0x28, dword 0 @+0x2c -- packed as color dword @+0x24..0x27 = 00 ff ff ff LE? recorded verbatim in SYMBOLS-E */
struct e_s2c_set_active_inventory_slot_event_18 { /* wire 0x27/39, vt 0x140b5dc28, slot0 0x14021fde0 (F), maker 22ff70, alloc 0x18 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_27;     /* +0x08 = 39 */
    int32_t id_10;             /* +0x10 (maker edx) */
    int32_t slot_14;           /* +0x14 (maker r8d) */
};                                          /* size 0x18 alloc */
/* apply_inventory_item_request (783690) record writes on holder rbx ([[elem+0x90]]):
   +0x4200 ptr = game+0x1320; +0x4208 ptr = found entry (only if changed);
   +0x4210 i32 = 0 or 3 (flag==0 && r9d!=0 path, from [rbx+0x4214]);
   +0x4214 i32 read (mode select); +0x4218/+0x4220/+0x4228 qwords copied to node;
   +0x4230 float (x [owner+0x14] -> node+0x18, squared -> node+0x1c);
   +0x4254 i32 = [96B-elem+0x50] (divl [entry+0x28] index, 96B stride (slot*3)<<5).
   Float helpers: 0x140290e40 (r9d!=0) / 0x140290c10 (r9d==0) with rcx=rbx+0x41a0, rdx=rbx+0x1fc8. */

/* ==== Session 52 (2026-12-09) set_peer_transform slot0 + wire5/8/11 makers + apply_use handler ====
   Dumps: e52_221470.txt, e52_779630_full.txt, e52_8644c3_ctx.txt, e52_86be40.txt;
   censuses e52_scan.py/_out.txt (containing, E8/E9, qword, RTTI TD@COL+12/name@TD+16, rip-disp). */
struct e_s2c_set_peer_transform_event_38 { /* wire 0x0b/11, vt 0x140b4b478, slot0 0x140221470 (no .pdata), alloc 0x38 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_0b;     /* +0x08 = 11 */
    uint8_t block24_10[0x18];  /* +0x10 24B (movups 16 + movsd 8 -> +0x20) */
    uint16_t u16_28;           /* +0x28 FIRST on wire (guarded >=2 @0x14022147c) -- wire order 2+24+4+4, NOT offset order */
    uint8_t _pad_2a[2];        /* +0x2a */
    int32_t i32_2c;            /* +0x2c */
    int32_t i32_30;            /* +0x30 */
    uint8_t _pad_34[4];        /* +0x34..0x37 tail pad to 0x38 alloc */
};                                          /* size 0x38 alloc; wire payload 34B */
struct e_s2c_set_camera_position_event_30 { /* wire 8, vt 0x140b05c30, slot0 0x140221250 (no .pdata), alloc 0x30 factory @0x140229e92 + 0x3f800000 @+0x28 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_08;     /* +0x08 = 8 */
    uint8_t block12_10[0x0c];  /* +0x10 12B (movsd 8 + dword @+0x18) */
    uint8_t block16_1c[0x10];  /* +0x1c 16B movups */
    uint32_t dword_2c;         /* +0x2c factory dword 0x3f800000 @0x140229ec4 (f32 1.0 bits; NOT on wire -- exchange covers +0x10..+0x2b only) */
};                                          /* size 0x30 alloc; wire 28B. Supersedes the s51 28-byte sketch (alloc was guessed); offset 0x28 in s51 was the 16B block start, now +0x1c..+0x2b with dword @+0x2c tail. */
struct e_c2s_sync_item_slot_event_38 {     /* wire 0x4c/76, vt 0x140b60168, slot0 0x140233940 (unwalked s52), alloc 0x38, builders inline in 779630 @0x14077a1a1/@0x14077a2f1 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_4c;     /* +0x08 = 76 */
    int32_t id_10;             /* +0x10 = [[r13+0x258]+0x98] @0x14077a1d5 */
    int32_t slot_14;           /* +0x14 = r12d item code (@0x14077a37e tail path @0x14077a1dd movups [rsp+0x70] + [rbp+0xc0]) */
    uint8_t vec16_18[0x10];    /* +0x18 16B from [rsp+0x70] block */
    float vecf_28;             /* +0x28 f32 from [rbp-0x80] movsd low dword @0x14077a1e7 */
    int32_t dword_2c;          /* +0x2c (r14d==0 in dead-init block @0x14077a30e-321; overwritten by [-0x78] @0x14077a1f4) */
    int32_t dword_30;          /* +0x30 = [-0x78(rbp)] @0x14077a1f4 */
    uint8_t _pad_34[4];        /* +0x34..0x37 tail pad to 0x38 alloc */
};                                          /* size 0x38 alloc; factory init dword 0xffffff00 @+0x24, byte 0xff @+0x28, dword 0 @+0x2c, byte 0 @+0x30 then overwritten @0x14077a1d5-f7 (dead-init family, cf. s51 set_inventory_item) */
/* apply_use_inventory_interactable (779630) key field offsets (holder-only; semantics F/J):
   arg2 ring +0x1d8{buf,+1e0 cap,+1e4 off,+1e8 size} keys [elem+0x80]==u16 arg; [elem+0x98] chain;
   vehicle ring at [[arg1]+0x4cb0..0x4cc0] keys [elem+4]==idx, gates [elem+0x10]==5, [elem+8]=body;
   28B table at [rsi+0x240..0x254] (mode dword +0x24c, bitmask 0x410080 on value, float tbl 0x140ade798);
   holder [r13+0x4098] matrix block (+0xe8 gate selects 0xd0 vs 0x108 sub-offsets @0x14077986e-880);
   peer chain [r13+0x258]->+0x98 id for sync_item_slot @+0x10; byte [rsi+0x4d8] gate for 237540 path;
   queue lea [r14+0x340] for logic_event_queue_push 0x140236ed0 (cf. A/F/G/I/J rows).
   Shared tail name: ASCII "primary" @0x140b080e0 (7 chars) copied via 0x14017ca10/0x1409a1120 -> 783690 name arg. */

/* ==== Session 53 (2026-12-09) neighbouring slot0s after 221470 + sync_item_slot + makers ====
   Dumps: e53_slot0s_a.txt (221560/2217b0), e53_slot0s_b.txt (221950/221b20/221c20/221cc0),
   e53_233940.txt, e53_22e7d0.txt, e53_22e8b0.txt, e53_86c060_ctx.txt, e53_8581c0_ctx.txt,
   e53_78a42b_ctx.txt, e53_7f6c10_full.txt, e53_80ef30.txt, e53_391530.txt, e53_7f79e0_ctx.txt;
   censuses e53_scan.py/_out.txt (containing, E8/E9, qword, RTTI TD@COL+12/name@TD+16, rip-disp). */
struct e_s2c_set_animation_state_event_20 { /* wire 12, vt 0x140b4c920, slot0 0x140221560 (no .pdata), alloc 0x20 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_0c;     /* +0x08 = 12 */
    uint16_t u16_10;           /* +0x10 */
    uint16_t u16_12;           /* +0x12 */
    uint16_t u16_14;           /* +0x14 */
    uint8_t bool_16;           /* +0x16 sete-normalized */
    uint8_t bool_17;           /* +0x17 */
    uint8_t bool_18;           /* +0x18 */
    uint8_t bool_19;           /* +0x19 */
    uint8_t _pad_1a[6];        /* +0x1a..+0x1f tail pad to 0x20 alloc */
};                                          /* size 0x20 alloc; wire payload 10B */
struct e_s2c_create_connection_event_30 { /* wire 48, vt 0x140b6eaf8, slot0 0x1402217b0 (no .pdata), alloc 0x30, maker 22e7d0 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_30;     /* +0x08 = 48 */
    int32_t i32_10;            /* +0x10 maker edx=[conn+0x178] */
    uint8_t vec12_14[0x0c];    /* +0x14 12B (maker movsd+dword from r8) -- wire i32s @+0x14/+0x18/@+0x1c */
    int32_t i32_20;            /* +0x20 maker r9d */
    uint8_t vec12_24[0x0c];    /* +0x24 12B (maker stack vec) -- wire i32s @+0x24/+0x28/@+0x2c */
};                                          /* size 0x30 alloc; wire 8x i32 = 32B */
struct e_s2c_set_train_connector_state_event_48 { /* wire 50, vt 0x140b9b560, slot0 0x140221950 (no .pdata), alloc 0x48, maker 22e8b0 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_32;     /* +0x08 = 50 */
    int32_t i32_10;            /* +0x10 */
    int32_t i32_14;            /* +0x14 (vec12a low) */
    int32_t i32_18;            /* +0x18 (vec12a mid) */
    int32_t i32_1c;            /* +0x1c (vec12a high) */
    uint8_t vec24_20[0x18];    /* +0x20 24B movups+movsd */
    uint8_t vec12_38[0x0c];    /* +0x38 12B movsd+dword */
    uint8_t flag_44;           /* +0x44 bool sete-normalized */
    uint8_t _pad_45[3];        /* +0x45..+0x47 tail pad to 0x48 alloc */
};                                          /* size 0x48 alloc; wire payload 53B */
struct e_s2c_handle_force_event_30 { /* wire 51, vt 0x140bafc28, slot0 0x140221b20 (no .pdata), alloc 0x30 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_33;     /* +0x08 = 51 */
    int32_t i32_10;            /* +0x10 */
    int32_t i32_14;            /* +0x14 */
    uint8_t vec12_18[0x0c];    /* +0x18 12B movsd+dword */
    uint8_t vec12_24[0x0c];    /* +0x24 12B movsd+dword */
};                                          /* size 0x30 alloc; wire payload 32B */
struct e_s2c_respawn_character_event_30 { /* wire 99, vt 0x140ae9988, slot0 0x140221cc0 (no .pdata), alloc 0x30 */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_63;     /* +0x08 = 99 */
    uint16_t u16_10;           /* +0x10 FIRST on wire (guarded >=2 @0x140221ccc) */
    uint8_t _pad_12[6];        /* +0x12..+0x17 (factory word-init @+0x10 covers payload start) */
    uint8_t vec24_18[0x18];    /* +0x18 24B movups+movsd guarded >=0x18 */
};                                          /* size 0x30 alloc; wire payload 26B (2+24) */
struct e_s2c_shared_bool_event_18 { /* shared slot0 0x140221c20 (no .pdata), alloc 0x18 per class; 5 classes, do NOT merge:
   set_fire_lit vt 0x140b0d268 wire 82 (factory @0x14022a33f imm 0x52), set_flare_lit vt 0x140b0fa38 wire 81 (factory @0x14022a300 imm 0x51),
   mod_file_download vt 0x140b1cc68 wire 15 (factory 0x14023d1b4 imm 0xf, F-owned entry), use_interactable vt 0x140b4acb0 wire 4 (factory 0x14023509a case),
   teleport_vehicle vt 0x140b5cc50 (factory 0x140235cda case). E corroborates F's 0x140221c20 entry only (i32 @+0x10 >=4, bool @+0x14 >=1); no separate SYMBOLS-E line. */
    void* vtable;              /* +0x00 */
    uint64_t wire_code;        /* +0x08 class wire */
    int32_t i32_10;            /* +0x10 */
    uint8_t bool_14;           /* +0x14 sete-normalized */
    uint8_t _pad_15[3];        /* +0x15..+0x17 tail pad to 0x18 alloc */
};                                          /* size 0x18 alloc; wire payload 5B */
struct e_c2s_sync_item_slot_event_38_v2 { /* wire 76, vt 0x140b60168, slot0 0x140233940 (no .pdata), alloc 0x38; SUPERSEDES s52 e_c2s_sync_item_slot_event_38 vecf_28 guess */
    void* vtable;              /* +0x00 */
    uint64_t wire_code_4c;     /* +0x08 = 76 */
    int32_t id_10;             /* +0x10 maker edx */
    int32_t slot_14;           /* +0x14 maker r8d */
    void* strbuf_18;           /* +0x18 str16 via 0x14021d3f0 (slot0 tail-jmp); maker copies 24B vec r9->@+0x18 (buf/len/cap) */
    uint32_t strlen_20;        /* +0x20 */
    uint8_t _pad_24[12];       /* +0x24..+0x2f str16 cap dword @+0x24 (0xffffff00 dead-init family; f32-reading @+0x28 in s52 was cap bytes, NOT a float) */
    int32_t dword_30;          /* +0x30 maker [r9+0x18]; NOT exchanged by slot0 (str16 tail covers +0x18..) */
    uint8_t _pad_34[4];        /* +0x34..+0x37 tail pad to 0x38 alloc */
};                                          /* size 0x38 alloc; wire payload 4+4+str16. Maker 237540 tail-jmps 0x140236ed0; factory 0x140234dd0 inline case @0x14023621f. */
/* Editor placement-basis + dims notes (s53, behaviour only; no 7f6c10 rename -- B/G/J own entry):
   editor (rsi in 7f6c10) +0x14a0/+0x14b0 = 3x3 int basis rows (12B each, third int via +0x14c0 dword), copied to new comp +0x30/+0x40/+0x50 (@0x1407f8dce-de0/de4); NO direct writer bounds +0x14a0 in editor range (full-text store census: only %rbp frame + unrelated %rsi sites binary-wide); block consumed as basis by 80ef30 (editor+0x14a0/14b0/14c0 + slot +0x40 flag byte), NOT as dims.
   micro dims [sub+0x40]/[sub+0x44] (comp+0x148) reach rebuild via 391530(sub+0x148, editor+0x1588, editor+0x3b8) -> 90cee0 mode0 named-field exchange (@0x1403915ae/5fa; no clamp in 391530 body) -> refresh 394eb0 (@0x1407f8e2a). Editor+0x1588 is an exchange ctx object (lea @0x1407f7aa7, passed as r8 to 80ef30), writer census exhausted (inline-field stores only in unrelated fns) -- UI control feeding it NOT decoded; dims clamp standing proposal (s17-20) unchanged, now with editor-path evidence that no clamp exists in 391530/394eb0 either. */

/* ==== Session 54 (2026-12-09) 779630 callees + wire48/51 producer bodies ====
   Dumps: e54_3b67d0.txt, e54_3b68e0.txt, e54_52b060.txt (incl sibling 52b130),
   e54_52b230.txt, e54_526ea0.txt, e54_527360.txt, e54_523330.txt,
   e54_523e60.txt, e54_53c8d0.txt, e54_779630_a4d.txt, e54_54e930_p1.txt,
   e54_760950_full.txt, e54_54bb20_head.txt, e54_75fc60_head.txt;
   census e54_scan.py/_out.txt (containing, E8/E9, qword). */
struct e_voxel_int3 {             /* voxel grid coord (0x20/24/28 on voxel obj) */
    int32_t x;                    /* +0x00 */
    int32_t y;                    /* +0x04 */
    int32_t z;                    /* +0x08 */
};                                          /* 12B temp passed to 3b67d0/3b68e0/52b060 as int3* */
struct e_voxel_grid_hdr {         /* grid passed rcx to 3b67d0 (269B) / 3b68e0 (196B) / 523e60 resolution */
    void* vtable;                 /* +0x00 slot +0x3b8 = get_voxel(idx) */
    uint8_t _pad_08[0x10];        /* +0x08 */
    int32_t trans_x;              /* +0x18 */
    int32_t trans_y;              /* +0x1c */
    int32_t trans_z;              /* +0x20 */
    uint8_t _pad_24[0x0c];        /* +0x24 */
    int32_t m30;                  /* +0x30 (matrix cols 0x30..0x50, 9 ints) */
    int32_t m34;                  /* +0x34 */
    int32_t m38;                  /* +0x38 */
    int32_t m3c;                  /* +0x3c */
    int32_t m40;                  /* +0x40 */
    int32_t m44;                  /* +0x44 */
    int32_t m48;                  /* +0x48 */
    int32_t m4c;                  /* +0x4c */
    int32_t m50;                  /* +0x50 */
    uint8_t _pad_54[0xd4];        /* +0x54 */
    uint32_t voxel_count;         /* +0x128 loop bound */
};                                          /* world = trans + M * voxel_int3 (9-term imul-add, see 3b67d0 @0x1403b682f-80) */
struct e_voxel_obj_min {          /* voxel returned by slot+0x3b8 get_voxel (only +0x18/+0x20/24/28 read by 3b67d0/3b68e0) */
    uint8_t _pad_00[0x18];        /* +0x00 */
    void* link_18;                /* +0x18 null-skip gate (3b67d0 cmp @0x1403b680e / 3b68e0 test @0x1403b6932) */
    uint8_t _pad_20[0x08];        /* +0x20 */
    struct e_voxel_int3 grid;     /* +0x20==x? NOTE: 3b67d0 reads +0x20/+0x24/+0x28 (r8d/r9d/edx) -- same 12B */
};                                          /* 3b68e0 floats the three ints; 3b67d0 matches int3 exactly vs target */
struct e_voxel_ring_hdr {         /* ring passed rcx to 52b060 (198B) / 52b130 sibling / 52b230 rings A@+8 B@+0x20 */
    void* buf;                    /* +0x00 (52b230 lea +8: buf@ring+8) */
    int32_t cap;                  /* +0x08 relative? -- 52b060: buf@+8 cap@+0x10 head@+0x14 count@+0x18; 52b230 ringA buf@(rcx+8) cap@+0x10 head@+0x14 count@+0x18, ringB buf@+0x20 cap@+0x28 head@+0x2c count@+0x30 */
};                                          /* index = (head+i) % cap (div) */
struct e_voxel_pair_elem_min {    /* elem in 52b060 ring (0xe8/0x110 voxel12 fields); 52b130 adds +0xd0/+0xd4/+0x108/+0x10c id fields */
    uint8_t _pad_00[0xd0];        /* +0x00 */
    int32_t id_d0;                /* +0xd0 (52b130 only: cmp r14d) */
    int32_t id_d4;                /* +0xd4 (52b130 only: cmp r9d) */
    int32_t vox_d8;               /* +0xd8 voxel12 x (52b060 MATCH-A) */
    int32_t vox_dc;               /* +0xdc */
    int32_t vox_e0;               /* +0xe0 */
    void* body_e8;                /* +0xe8 MATCH-A body ptr (52b060 cmp r11) */
    uint8_t _pad_f0[0x20];        /* +0xf0 */
    int32_t vox_110;              /* +0x110 MATCH-B voxel12 */
    int32_t vox_114;              /* +0x114 */
    int32_t vox_118;              /* +0x118 */
    void* body_120;               /* +0x120 MATCH-B body ptr */
};                                          /* 52b130 (241B, .pdata 0x14052b130, NOT claimed s54): 5-arg find over same ring: [e+0xd0]==r14d && [e+0x108]==esi && [e+0xd4]==r9d && [e+0x10c]==ebp(stack) && voxel12-A==rbx && voxel12-B==r11 -- full paired-match; callers @? (see s54 census note: 2 sites inside 526ea0-family + 751d70 -- verify before naming) */
struct e_placed_voxel_148 {       /* 0x148 object alloc'd by 523330/523e60 (zero via 9a0e90, init 534700); fields written at placement */
    uint8_t _pad_00[0x18];        /* +0x00 */
    void* link_18;                /* +0x18 */
    int32_t dword_20;             /* +0x20 (52b230 successor gate [s+0x20]!=0) */
    uint8_t _pad_24[0x48];        /* +0x24..0x6b */
    int32_t dword_6e8_in_holder;  /* holder[r15+0x6e8]=10 (523330 @0x140523510) -- NOT on placed obj */
    uint8_t flag_7c;              /* +0x7c (779630 writes 1 after 523330 return @0x14077a103; 523e60 writes kind flags:) */
    uint8_t flag_7d;              /* +0x7d kind==3 either body (523e60) */
    uint8_t flag_7e;              /* +0x7e kind==5 either; 523330: kind==5 on this body */
    uint8_t flag_7f;              /* +0x7f kind==8 either */
    uint8_t flag_80;              /* +0x80 kind==9 either */
    uint8_t _pad_81[7];           /* +0x81..0x87 */
    float reach_88;               /* +0x88 max(float_arg, dist) (523e60) / float_arg (523330) */
    int32_t dword_8c;             /* +0x8c (779630: [rax+0x8c]=[rcx+0x254] after 523e60 @0x140779b0f) */
    uint8_t _pad_90[0x36];        /* +0x90 */
    uint16_t word_c6;             /* +0xc6 = [holder+0x23a8] word */
    uint8_t _pad_c8[8];           /* +0xc8 */
    uint8_t blocka_d0[0x38];      /* +0xd0..0x107: [temp12 | kind147c | id178(unpcklpd)] + vec + zero16 (523330 single; 523e60 block A) */
    uint8_t blockb_108[0x38];     /* +0x108..0x13f (523e60 only, second body) */
};                                          /* size 0x148 alloc; 523330 fills blocka only, 523e60 fills a+b */
struct e_holder_attach_fields {   /* body(holder) fields touched by 523330/523e60 link tail */
    uint8_t _pad_00[0x1288];      /* +0x00 (byte [+0x1288]=0 both bodies @0x14052366a/0x140524412) */
};                                          /* +0xaa0/+0xa98 prev/next attach ptrs, +0xaa8/+0xaa9 link flags, +0x9d8/+0x9a0 dword=[placed+0x88], +0x6e8 dword=10 (523330), subobjs +0x3b0/+0x620/+0x8b8/+0x2d8 vcall +0x48 x4, master vcall +0x4a8/+0x4a0, [+0x978]/[+0x940]=0 clears */
/* 53c8d0 record: 28B { i32 id@+0 (kind id, movslq; <=0x95 gate; global-rec dword+3==3 gate) , ... @+0x18 dword }
   slot array at holder+0x15*0x1c (28B stride), timer zero at holder+0x380+kind*4; flag byte holder+0x140;
   word holder+0x3ed (edx) on id>0x95 path; dword holder+0x1a4 / byte holder+0x1a8=1 on mapped path.
   Jump tables (DATA inside .pdata span, after ret @0x14053ca9e): idx table @0x14053caa4 (16 x i32 offsets from 0x140000000),
   byte table @0x14053cae4 (0x96 bytes, values 0..15, 15=default->0x14053ca87).
   Mapped ids: 1->6/3, 2->5/2, 3->6/3(inv), 4->8/9?, 5->0xa, 29->0xc, 74->0x12, 75->0x10, 76->0x13/0x16, 77->0xe/0x11?(setne), 78->0x14, 79->0x18, 80->0x1a, 149->0x1c (see dump; exact flag mapping in PROGRESS-E s54 finding 8).
   Globals .rdata: 0x140bb4bb4 = 40.0f (reach default), 0x140bb4e4c = FLT_MAX 3.4028235e38, 0x140bb413c = 0.5f.
   54e930 producer @0x14054fad9: alloc 0x30 wire 0x30 vt 0x140b6eaf8, fields +0x10=[bodyB+0x178] +0x14..0x1f=vec12(xmm6 movsd+esi@[+0x20? no: esi->+0x1c]) +0x20=[bodyA+0x178] +0x24..=vec12(xmm7) +0x2c=r14d; ring = [[[rbp-0x78]]]+0x?? (lea via [rbx] peers) -- body physics B-lane, E shapes only.
   760950 producer @0x140761392: alloc 0x30 wire 0x33 vt 0x140bafc28, +0x10=[phys+0x178](ebx) +0x14=[phys+0x268](edi) +0x18..0x2f = 6x movss xmm9/7/6/14/11/10 (force/torque-ish, B owns sampling); sites x3 @0x140761392/@0x140761795/@0x140761c25, ring [r14+0x18] peer queue.
   54e930 sole caller 54bb20 @0x14054c72f is G's tick_all_vehicle_components (SYMBOLS-G) -- E claims no entry name for 54e930/760950.
/* 52b130 paired-find (s55): same 0x148 ring-elem as 52b060. STRICT match fields:
   ids: dword+0xd0 (edx), dword+0xd4 (r9d), dword+0x108 (r8d), dword+0x10c (stack20)
   voxel12-A: +0xd8/+0xdc/+0xe0 (ptr arg stack28), voxel12-B: +0x110/+0x114/+0x118 (ptr arg stack30).
   NO body-ptr match (+0xe8/+0x120 not read) -- contrast 52b060 (ptr + one voxel12, either orientation).
   Ring header {buf@+8, cap@+0x10, head@+0x14, count@+0x18}; elem = buf[(head+i)%cap] (ptr ring). */
/* 751d70 (s55, STRUCTURE ONLY): 34592B, frame ~0x2cc8. E-anchor cluster @0x14075530e-0x140755db9:
   callees 3b68e0 x3, 52b060 x2, 3b67d0 x1, 526ea0 x1, 527360 x1; zero calls to 52b130/523330/523e60/53c8d0/52b230.
   Callers 74f260 (B outgoing_state_serializer_mode_pass) + 77d860. Head = string-format blocks
   (literals "[" 0x140b8e320, "]" 0x140b8dd8c, " " 0x140b87cec; alloc 0x14020e550 edx=0x953/0x70e/0x954/0x70f).
   Middle NOT decoded -- F/B lane. Ring base in tail: [[r15]+0x62c0] (52b060 rcx) / [[r15]+0x62c8] (enter), same +0x62c0 family as 779630/85f6a0. */
/* 751d70 (s56 CORRECTION): it is build_interaction_result_text, NOT an attach fn.
   rcx = result string16 {char* buf@+0x00, i32 len@+0x08, i32 cap@+0x0c} (r12 = rcx @0x140751dae;
   ret rax=r12 @0x14075a461). Arg5 = byte* status flag: [rbp+0x2c38] -> [-0x28] @0x140751dbc-c3,
   written 1 on picked-success paths (@0x14075a2ad-b1). Accumulators: [-0x68] and [rsp+0x48]
   (concats 0x14017b9a0, commits 0x14017b870 / 0x14017ba30, final copy 0x14017b450 @0x14075a415).
   Head x5: 0x14021abb0 keybind singleton (C/K 0x140d07a80) entry+0x688/+0x6e0/+0x8f0/+0x948/+0x738
   via 0x140213c70 format_effective_key_binding_name (C) -> "[key] binding = name" brackets.
   Localized text via 0x14020e550 (F/H): head ids 0x186/185/885/187/62b, per-branch 0x18a-190/77b-77c,
   anchor ids 0x70e/0x70f (+name via 0x14021d5d0 / 0x14026b8c0 copy fns) and fail 0x953 / no-holder 0x954.
   Interaction gate byte: [rbp+0x2c48]+0x5c (cmpb many sites); mode dword [r14] (0x16 table float
   via 0x14021d370, 0x1c gates, 0x7x floats). Pick/try gates (3b67d0/3b68e0/52b060/526ea0/527360)
   feed TEXT outcomes only -- no 52b130/523330/523e60/53c8d0/52b230 calls (true-E8 census s56).
   Ring: [[r15]+0x62c0] (52b060 rcx) / [[r15]+0x62c8] (enter via 0x1408bac00). Vehicle tail:
   [r15+0x54c]==-1 skip @0x14075a2c0, else id 0x62b text + type-name table 0x140cefea0 stride 0x100. */
/* 77d860 (s56, 1046B .pdata 0x14077d860..0x14077dc76): wire-13 (85f6a0 JT idx12 -> 0x140860e8e)
   receive handler -- the 779630/interactable cluster's SECOND entry (sole E8 caller @0x140860ed7).
   args: rcx=&holder (r15, core=[rcx]), edx=u16 victim (spilled @0x14077d86e), r8d=u16 src,
   r9d=u16 dst, stack20=dispatch-mode (from [game ce190+0x1afb] byte else [rsi+0x58]).
   r8d==r9d -> ret @0x14077d860-63 (self-link guard). Resolves both vehicles via
   0x140546e20 (F game_object_lookup_by_id98_linear_scan) on [core+0x6378] ring; two slot+0xf0
   vcalls (null-checked, je abort @0x14077dc5b); binary-search ring [core+0x6380] by [elem+0x98]
   (div 0x6388 @0x14077d957, hit jmp 0x14077da47) + same for dst (0x14077d9c7, hit 0x14077da4f).
   Then slot+0xf0 results rsi/rbx; link state machine on [rbx+0x28c] (5=linked @0x14077da2b:
   0x140544700([core+0x64d0], rbx) @0x14077da3d once-linked; 0=unlinked: set 5 @0x14077da5c,
   write attach triple [rbx+0x7e0]=r12d/[rbx+0x728]=rbp/[rbx+0x740]/[rbx+0x730] cross-links,
   free [rbx+0x748] if [rbx+0x750]!=0 @0x14077da92-99, flag [rbx+0x795]=1 @0x14077db1f,
   if [rbx+0x2168]!=0 call 0x1407690f0(r15, rbx, &zero16) @0x14077db5a); other values skip to tail.
   Tail ALWAYS (any abort path lands here): stack locals; 0x140751d70(r15, &local20, rbp=[rsp+0xe0],
   rsi, &local c8/d0 pairs...) @0x14077dbc6; alloc 0x18, vt-overwrite 0x140b13308 -> 0x140b7c070
   (c_event_logic_to_game family, see below), str16 copy of result ({buf,len@+8,cap@+0xc},
   reserve 0x14017ca10 + memcpy @0x14077dc16-f3), enqueue 0x140236ed0(rbp, rsi) @0x14077dc40,
   free result buf @0x14077dc4e. NOTE the formatter runs even on the abort/self-link-adjacent paths
   -- the text event is unconditional; only the link-state writes are gated. */
/* c_event_logic_to_game family (s56): vt 0x140b13308, COL 0x140bd96a8 sig=1 off=0 cd=0,
   TD 0x140ce2df8 ".?AUc_event_logic_to_game@@" (slot0 0x140694200 sets vt + sized-delete 8B
   when !dl; slot1 0x14008fcf0 return-null). Instance in 77d860: alloc 0x18, store vt 0x140b13308
   then OVERWRITE with 0x140b7c070 (derived class; COL/TD NOT parsed s56 -- F/lane to name),
   [obj+0x08]=0 str16 cleared then copied from 751d70 result, [obj+0x10]=len. Same base->derived
   overwrite shape as G's enqueue_logic_chat_message_event 0x1406945b0 (base 0x140b13308 ->
   derived chat vt 0x140aeace0 @0x1406945b0). Queue ptr rbp = [rsp+0xe0] (caller arg2 r15). */
/* 7690f0 (s57): propagate_interactable_label_to_vehicle_subobjects(holder, body, label16).
   label16 = {u64 lo@+0, u32 hi@+8} copied @0x140769113-121; str16 copy via 0x14017ca10/0x1409a1120.
   Owner ring = [holder] {buf@+0x188, cap@+0x190, head@+0x194, count@+0x198} (ptr ring, divl index).
   Per-elem callees (unclaimed): 0x1405bb760(ec=elem+0x18, edx=u16[body+0x23a8], r8d=[[body+0x258]+0x468], r9=&str16)
   and clone 0x1405bb900(edx=[[body+0x258]+0x98], same r8/r9). Common first call 0x14053f3d0(ring=[holder]+0x64d0, body, &label16).
   Body fields: +0x288 (branch: 0->bb760 loop, nonzero->bb900 loop), +0x23a8 word, +0x258 ptr -> +0x98/+0x468. */
/* 544700 (s57): clear_vehicle_link_state(ring, body) -- 362B / 7 .pdata fragments (head 0x140544700..0x14054471e).
   Gate [body+0x28c]==5 else ret; [body+0x2168]!=0 -> 0x14053f3d0(ring, body, &zero16) first.
   Clears: [body+0x28c]=0; partner=[body+0x740] -> [p+0x7e0]=0,[p+0x728]=[body+0x728],([body+0x728]==0 -> [p+0x738]=0);
   ring {[body]+0x748 buf,+0x750 cap,+0x754 head,+0x758 count} stride 0x88 via 0x1408bc210/0x140545a60 + free 0x1409b6ac0;
   partner2=[body+0x738] -> [p2+0x730]=[body+0x730],([body+0x730]==0 -> [p2+0x740]=0);
   tail [body+0x730]=[body+0x740]=[body+0x7e0]=[body+0x728]=[body+0x738]=0. Exact inverse of 77d860 attach writes (s56). */
/* c_event_logic_to_game_set_interactable_label (s57): derived vt 0x140b7c070, COL 0x140bf0848 sig=1 off=0 cd=0,
   TD 0x140ccd4f0 ".?AUc_event_logic_to_game_set_interactable_label@@"; CHD 0x140bdfa78 nBases=2
   (self BCD 0x140bda920 mdisp=1 virtual base + c_event_logic_to_game TD 0x140ce2df8 BCD 0x140bddc58).
   slot0 0x1406957d0 scalar_deleting_destructor (free [this+0x08], zero [this+0x10], restore base vt, sized-delete 0x18 flags&1);
   slot1 0x1403885c0 get_event_type_id -> 0x2f (47), no .pdata. Instance (77d860): alloc 0x18, base store overwritten by vt,
   [obj+0x08]=str16 buf (init 0x14017b550), [obj+0x10]=len. Sole RIP-lea ref @0x14077dbef. */
/* 53f3d0 (s58): apply_vehicle_link_label_and_pose(ctx_ring, body, label16_out) -- 3392B/7 fragments.
   Gate: [body+0x2168]==0 -> ret. Branch [body+0x288]==0: grow partner=[body+0x740] ring elem
   (0x1408bc210(&[partner+0x748])), fill record from body (pos via 17a3e0 x2, label16 -> rec+0x34/38/3c,
   body+0x2400/2404 -> rec+0x40/44, rec+0=4). Branch !=0: pop head elem of body+0x748 ring
   ([elem+0]==4 gate), label16 <- elem+0x34/38/3c (writes arg3!), body+0x2400/2404 <- elem+0x40/44,
   vcall *0x128 with transformed pos. Common tail: [body+0x6e8]=0x14, world pose via
   [body+0x478] matrix + [body+0x2168]->+0x58 matrix, 1a7320 register, clear +0x2168/+0x2170,
   dir/len -> body+0x23f8..2404, 1a7d10/1a7250 zero passes on +0x478/+0x480, 4de4b0, partner
   chains for +0x28c==2 (slot+0xf0 @body+0x2110) / ==7 (slot+0xf8), zero [+0x258]+0x440/444/468/470/478,
   final gate [[body+0x258]+0x128]==0 && byte[body+0x2448]==0 -> [body+0x5a8]=1 + 4e1a80.
   ctx rcx = ring (7690f0: [holder]+0x64d0; 544700: ring arg); label16 int-bits float-read (x60.0f). */
/* sit/unsit notify family (s58): six operand-identical 403/404B twins, 17 true-E8 each
   (8d5520 x3, 17ca10 x3, 9a1120 x3, 174e40 x2, 9b6ac0 x3, 1e6070, 174d60, 8d55f0).
   Args: rcx=seat/subobj (elem+0x18 in 7690f0/5d3exx), edx=id, r8d=seat index, r9=&label16 (CONSUMED: freed @tail).
   Vec arglist: {type4,id},{type4,idx},{type2,str16 copy}. [seat+0x80]=174e40(); dispatch via 1e6070(seat,name16,vec);
   ret==0 -> [seat+0x78]=5. Names: 5bb5c0 onPlayerSit @0x140b9f2f0 len0xb (movzwl id u16),
   5bb760 onPlayerUnsit @0x140b9f340 len0xd (movzwl), 5bb900 onCharacterUnsit @0x140b9f320 len0x10 (mov full),
   5bbaa0 onCharacterSit @0x140b9f380 len0xe (mov), 5bbc40 onCreatureUnsit @0x140b9f368 len0xf (mov),
   5bbde0 onCreatureSit @0x140b9f3b0 len0xd (mov). Callers: 7690f0 (760/900 per-elem loops),
   769340 sibling (5c0 @0x140769468 + aao @0x140769554), 5d3d40/5d3e00/5d3ec0/5d3f80/5d4040/5d4100
   ring loops (each builds fresh label16 copy per elem, rcx=elem+0x18). */
/* 751cf0 (s58): c_event_logic_to_game_update_interactable_tooltip payload init (119B).
   Payload @obj+0x08 (0x30B): str16 @+0x00 (empty, buf via 17ca10/9a1120 from 0x140ae18ee),
   dword @+0x18=1, word @+0x1c=0, byte @+0x1e=0, dword @+0x20=0, qword @+0x24=0x42c80000 (100.0f x2).
   Event obj 0x38: vt @+0x00 (0x140b15750, TD ..._update_interactable_tooltip@@ COL 0x140bee780),
   payload @+0x08. Slot0 0x140794e80, slot1 0x14037c4d0 (id 23, 6B no .pdata).
   Sites: heap 0x38 alloc in 74f260 @0x140751841 (base vt overwrite); embedded @[sim+0x2a38] in sim ctor. */
/* 769340 (s59): notify_vehicle_seated_and_propagate_sit_events(holder, body, idx, seat_index, field) -- 587B.
   Head: 53e000([holder]+0x64d0, body) @769371. [body+0x288]==0 -> zero [holder+0x520]/+0x538, [holder+0x54c]=-1.
   Loop A (player, [body+0x288]==0): ptr-ring {[holder]+0x188 buf,+0x190 cap,+0x194 head,+0x198 count};
   id = u16 [body+0x23a8], seat idx = stack arg [rbp+0x60]; per-elem fresh str16 (empty) -> 5bb5c0(elem+0x18,...).
   Loop B (character): id = [[body+0x258]+0x98] full -> 5bbaa0. Caller @77c7fb: r8=slot+0x98 vcall result,
   [rsp+0x20]=[rbx+0x178], gated [rbp+0x2168]==0. Mirror image of 7690f0 (unsit) + 53f3d0 (clear). */
/* 769590 (s59): vehicle_seat_scan_and_apply_link_state(holder, query_id) -- 383B.
   Ring {[holder]+0x6380 buf,+0x6388 cap,+0x638c head,+0x6390 count}; gate [elem+8]==1;
   5 slot tests (byte+dword): {+0x464/+0x450, +0x47c/+0x468, +0x494/+0x480, +0x4ac/+0x498, +0x4c4/+0x4b0}==query.
   Hit body rbx=[[*[elem+0x90]]]: +0x2100!=0 -> 53d950([holder]+0x64d0, rbx); +0x2168!=0 -> 7690f0(holder, rbx,
   &{0, 0x41200000, 0}); +0x2178!=0 -> 540260(rbx); +0x2180!=0 -> 540430(rbx); +0x4098!=0 -> 544670(rbx).
   Callers: ring loops @78483e/@78869d (edx = dword-ring elem), dispatcher @860fbf (edx=[rax+0x10]). */
/* 53e000 (s59, head only): apply_vehicle_link_state(ctx, body, partner, arg4) -- 5061B/11 frags, SOLE caller 769340.
   Early-out r8==0&&r9==0. [body+0x6e8]=0x14. [body+0x2168]!=0 -> 53f3d0(ctx,body,&zero12) [CLEAR-FIRST];
   [body+0x2100]!=0 -> 53d950(ctx,body). Partner fill into [[body+0x258]]: +0x470/+0x478/+0x468/+0x46c/byte+0x47c=1
   (from partner+0x18/+0x20, ring-obj+0x178, idx) or +0x440/byte+0x444=1 (fallback). [body+0x2168]=rsi (new link).
   [body+0x720]>0 -> zero it + 1a8aa0(ctx,[body+0x5e0],&{-0.64f@+4}). Pose: 1a7d10 on [body+0x478] w/ [link+0x58];
   +0x28c==2 -> slot+0xf0 partner chain; ==7 -> slot+0xf8 + [p+0x3f8]=0x14. Tail: [rbx+0x58/60/68]=[body+0x68/70/78], [rbx]=3.
   Middle matrix compose NOT decoded. */
/* 53d950 (s59, head+tail): disconnect_vehicle_link_and_clear_slot(ctx, body) -- 1698B/9 frags, E8 x8+E9 x1.
   Gate: [body+0x28c]==1 && [body+0x2100]!=0 && [[[body+0x2100]+0x28]+0x718]!=0 else tail-join.
   [body+0x6e8]=0x14; zeroes [body+0x2100]+0x1568/1570/1578/1580, byte+0x15a0, +0x15a2/15aa/15b2/15ba/15c2/15ca.
   Tail @53def1: zeroes [[body+0x258]+0x458/+0x460/+0x450/byte+0x464], byte[body+0x240f]=0;
   if [[body+0x258]+0x128]==0 && byte[body+0x2448]==0: word[body+0x5a8]=1 + 1a7d10/1a7250 zero + 4e1a80(body,ctx). */
/* 540260/540430 (s59): clear_vehicle_link_slot_2178/2180(body) -- 125B twins, 3 frags each, E8 x7 each.
   540260: gate [body+0x2178]; zero [[body+0x258]+0x4a0/+0x4a8/+0x498/byte+0x4ac]; 3d2740([body+0x2178],body);
   [body+0x2178]=0, byte[body+0x262]=0. 540430: same at +0x2180/+0x263, subobj +0x488/+0x490/+0x480/byte+0x494. */
/* 544670 (s59): clear_vehicle_link_holders(ctx_unused, body) -- 137B, E8 x2 (545070 teardown + 769590).
   if [body+0x4098]: 1a5f50([[*[body+0x4098]]]) if inner!=0; [*holder]=0; byte[holder+0xc4]=1; word[holder+0xc6]=0xffff;
   [body+0x4098]=0. Always: [[body+0x258]+0x4ec]=-1, [[body+0x258]+0x4f0]=-1. rcx NEVER read. */
/* 5d3d40/5d3e00/5d3ec0/5d3f80/5d4040/5d4100 (s59): notify_all_seats_* ring wrappers -- 189/187B singles.
   Ring {buf@+0, cap@+8, head@+0xc, count@+0x10}; per elem: fresh str16 copy of arg r9 label16
   (reserve+memcpy), rcx=elem+0x18, r8d=seat idx, edx=id, r9=&copy -> twin (CONSUMES copy).
   5d3d40 player-sit (movzx dx, 5bb5c0) E8 x2; 5d3e00 player-unsit (movzx, 5bb760) E8 x6;
   5d3ec0 character-sit (mov full, 5bbaa0) E8 x2; 5d3f80 character-unsit (mov full, 5bb900) E8 x6;
   5d4040 creature-sit (mov full, 5bbde0) E8 x2; 5d4100 creature-unsit (mov full, 5bbc40) E8 x2.
   All 56-op operand-identical except id-trunc + callee (ops-diff verified s59). True-E8 per wrapper: 3. */
/* 794e80 (s59): c_event_logic_to_game_update_interactable_tooltip::scalar_deleting_destructor -- 102B slot0.
   Frees [this+0x10] via 9b6ac0, zeroes [this+0x18], restores base vt 0x140b13308, sized-delete 0x38 if flags&1.
   TWIN OFFSET NOTE: s57 6957d0 frees [this+0x08]/zeroes [this+0x10]; tooltip slot0 is +8 higher --
   consistent with 751cf0 payload str16 buf at obj+0x10 (payload+8) IF payload starts with word@+0/qword@+8
   before str16. F to reconcile s58 payload offsets (see PROGRESS s59 finding 3). Slot1 37c4d0 id 23 unchanged. */
/* 53e000 middle (s60): apply_vehicle_link_state -- 5061B/11 frags, SOLE caller 769340.
   Full body now decoded (head s59 + middle s60). Middle = pose composition only:
   local angle [body+0x2400/+0x2404] -> sin/cos (9d8b80 x10 / 9dac20 x5) ->
   3x 1773a0 matrix composes (175500 vec3-zeroing x10) building pose @&[rbp+0x120]:
   (a) link matrix [rsi+0x58] (4x4 double), (b) yaw/pitch from body+0x2400/2404,
   (c) identity trig rotations PI [0x140bb4830] gated comiss @53e3d6, PI/2 [0x140bb44f8],
   -PI/2 [0x140bb51c4], diag 0x3f800000. Translation: [rsi]+0/8/10 doubles +[0x18],
   *0.5 [0x140bb4580], through r12 + [body+0x478]+78/80/88, /60.0f [0x140bb4be8]
   (53f3d0 tail multiplied by 60; 53e000 divides). Then 2a6f90 x2 (body+partner),
   1a66a0 register ([body+0x2168]=rax), 1a84f0/1a85b0 postures with [rsi+0x60]*0.5f
   + sign-mask [0x140bb6380]. Ring push onto [rsi+0x68] ring (8e2260 grow, div slot);
   partner record type 3 (NOT 4) via 8bc210 + 17a3e0 pos copy: rec+10/18/20 pos,
   +0x258 gates -> rec+4/+8/+28/+30 (path A) or rec+54/+58/+60/+68 (path B), [rec]=3. */
/* 53d950 middle (s60): disconnect_vehicle_link_and_clear_slot -- 1698B/9 frags,
   E8 x8 + E9 x1 (769f20 tail). Middle = pose teardown:
   subobj voxel ints [r15+0x18/1c/20] *0.25f [0x140bb403c] - [sub+0x28]+720/724/728,
   through [[sub+0x28]+0x718] 4x4 double + [718obj]+98/9c/a0/a4/a8/ac offsets ->
   stack vec [rsp+20/24/28]. If [r15+0x158]!=0: 1a6280(ctx) + zero it; gate [body+0x20f8].
   Branch A (je tail): [body+0x480] pos + y-2.0f [0x140bb4568]; if subobj live:
   [body+270]=[body+26c], bytes 264/261=1, 4e1a80(body,ctx), [body+2468]->246c/2478,
   [2470]=0, [247c]=0.0f, [268]=1.0f. Branch B (jne): /60.0f [0x140bb4be8];
   [[r15+0x58]+0x7f8]==4 -> x+0.4 [0x140bb4558]; byte 0x140cef64f gates.
   Both apply paths: identity (175500 x3) + indirect *[body vt+0x138] (r12)
   @53dcf9/53dd9b, then 4de120 (pos*0.75 [0x140bb45e0]) or 4dd890 (pos+[480]+78/80/88).
   Tail-zero (all paths @53de03): word[sub+1614]=0xffff, [sub+148]=0, dword[sub+1618]=-1,
   byte[body+274]=0, [[body+24d8]+6c]=0 if live, [body+2100]=0, [body+28c]=0,
   [body+288]==0 -> byte[body+2408]=0, 4df340(body,ctx,1); then global 0x140cef64f
   gate -> 1a7180 x3 on [body+478/480/488]. */
/* 769710 (s60): creature_sit_placement_gate(holder, body) -- 685B, sole caller 7632d0.
   rbx=[body+0x210]. byte[rbx+43c]==0 && [body+358]!=0 -> 543f20(ring,body);
   byte[rbx+464]==0 && [body+460]!=0 -> 541bf0(ring,body);
   [rbx+43c]!=0 && [body+358]==0 -> binsearch holder+6380 ring for [elem+98]==[rbx+438]
     -> 542640(ring,body) [chain [[elem+90]+18]!=0];
   [rbx+464]!=0 && [body+460]==0 -> linscan holder+4cb0 dword ring for [elem+4]==[rbx+450],
     [elem+10]==5, idx ([elem+8]+c + [rbx+454]) % [elem+8]+8 -> obj;
     vec {[rbx+458], [rbx+460]} -> 4aca40(obj,&vec); slot+50 x2 -> r14;
     540e60(ring,body,rax) test-al; slot+2a0 vcall (rdx=&vec) -> rax;
     5d4040(ring+188, [body+210]+98, [elem+4], rax) -- s59 wrapper 2nd caller.
   Tail frees vec buf [rsp+20] via 9b6ac0. Callees 543f20/541bf0/542640/540e60 unclaimed. */
/* 7699c0 (s60): build_character_skin_or_avatar_labels(holder,ctx,flag,outbyte,outstr) -- 709B.
   E8 x2: D 769c90 @769d41 + dispatcher 790850 @790b75 (corroborates D SYMBOLS-D:263).
   Init out str16 NUL ([rbp+58]); loops 34bad0 x8 (idx 0..7), 34c1d0 x1, 34c390 x48 (idx 0..0x2f)
   over ctx with flag r8b -> append nonempty tmp str16 with 0x000a (word 10) separators
   (first-elem bare). Then slot+2a0 vcall on [ctx] -> label obj; copy {buf,len} to out.
   *outbyte = any nonempty [ctx+11a8+i*10] (i<8) || [ctx+1228+i*10] (i<48) || [ctx+1528]!=0.
   Callees 34bad0/34c1d0/34c390 unclaimed (no SYMBOLS rows). */
/* 769f20 (s60): handle_vehicle_wardrobe_leave_and_pilot_labels(holder,ctx,body,out) -- 741B,
   sole caller 77c200 @77c3b8. Gate [body+28c]==1 && [body+2100]!=0;
   if [[body+2100]+158]!=0: one-of {[body+458]!=0} | {[body+450]==[body+3b0]||==[body+2f8]} |
   {byte[body+43c]!=0} | {[body+458]==any [body+390/398/3a0/3a8]} -> [2400/2404]=[23f8/23fc];
   then [body+288]==0 && byte[body+2448]!=0 else tail-jmp 53d950.
   Main: byte[body+274]=0; if [body+24d8]: dword[+6c]=0 + 92bde0(that,&zero16);
   enqueue c_client_to_server_request_leave_wardrobe 0x20 (vt 0x140b4d3e8 TD 0x140cd01c0,
   [obj+8]=0x17, str16@+10) via 236ed0([ctx+340],obj);
   enqueue c_event_logic_to_game_update_pilot_seat_labels 0x30 (vt 0x140b87a88 TD 0x140cde000,
   base overwrite, two str16 @+10/+20 from empty temps) via 236ed0(stack-ctx,obj);
   tail ALWAYS jmp 53d950 ([[ctx]+64d0], body). */
/* pilot-seat-labels event (s60): vt 0x140b87a88 COL 0x140be5dd0 TD 0x140cde000
   ".?AUc_event_logic_to_game_update_pilot_seat_labels@@"; slot0 0x140695860 (111B,
   frees [this+20] then [this+10], zeroes +28/+18, base vt restore, sized-delete 0x30);
   slot1 0x14037c070 id 22 (6B, no .pdata). Payload: str16 @+10, str16 @+20 (0x30 total).
   leave-wardrobe event: vt 0x140b4d3e8 COL 0x140bda3e8 TD 0x140cd01c0
   ".?AUc_client_to_server_request_leave_wardrobe@@"; slot0 0x140220e70; 0x20 obj,
   [obj+8]=0x17 (23 -- coincides with tooltip id 23; NOT claimed as event-id),
   str16 @+10. */
/* tooltip slot0 offset (s60 note): pilot slot0 frees BOTH str16 bufs (+10,+20) matching
   769f20's two-str16 payload write -- internally consistent. Tooltip slot0 794e80 frees
   [this+10] only. s59 "shifted-by-8?" note stands for F; s60 adds the pilot twin as
   the unambiguous reference (two payload strings, both freed). */

/* --- session 61: 769710 callees (543f20/541bf0/542640/540e60) + skin-label callees ---
   Vehicle link slots (body-relative; sub = [body+0x210]):
   Slot 358 (obj ptr [body+0x358], aux [body+0x350]):
     clear_vehicle_link_slot_358 0x140543f20 (158B, E8 x5): vcall*0xa0 twice on
       [obj]; if [body+0x350]!=0 -> 1a6280(ctx,[body+0x350]) + zero it;
       [body+0x358]=0, [obj+0x250]=0, byte[obj+0x379]=0, [[body+210]+438]=0,
       byte[[body+210]+43c]=0. Gate in 769710: byte[sub+43c]==0 && [body+358]!=0.
     apply_vehicle_link_slot_358 0x140542640 (1043B, E8 x2): [body+358]=link,
       1a7810(ctx,[link+268]); byte[link+379]=1, [link+250]=body; [body+3f8]=0xa;
       pose from body+0xd08..d44 floats (17) via [body+208] matrix
       (rows +18/+14/+1c, -0.1f 0x140bb4f44, -0.025f 0x140bb4ecc) -> 17a260
       -> 1a6b20(ctx,[link+268],mat) -> [body+350]=rax; 1a7fd0 x3 for
       [body+220/228/230], 1a8370 for [body+248]; [[body+210]+438]=[[link+210]+98],
       byte+43c=1. Gate in 769710: byte[sub+43c]!=0 && [body+358]==0 (binsearch
       holder+6380 for elem+98==[sub+438], hit chain [[elem+90]+18]!=0).
   Slot 460 (obj ptr [body+0x460], aux [body+0x478]):
     clear_vehicle_link_slot_460_and_repose 0x140541bf0 (2640B/9 frags, E8 x5):
       r13=[body+460]; null/[+28] null/[518obj] null -> tail-zero.
       World offset [r13+18/1c/20]*0.25 [0x140bb403c]-[sub+720/724/728] via
       [sub+718] 4x4 double + [+98..ac] -> stack. [r13+158]!=0 -> 1a6280+zero.
       byte[body+388]!=0 -> tail. global 0x140cef64f==0 -> full pose (543200
       identity, [+58]+7f8==4 + [+1608] link-matrix doubles else [+28->718] via
       17a9a0; 1773a0 x2; vcalls *138/*128; 50c310); !=0 -> simplified /60 pose
       (0.5f 0x140bb413c, 60.0f 0x140bb4be8, +0.4 double 0x140bb4558 if ==4;
       *138 + 50c310). Tail: mode=(g==0?0x800:0), [r13+150]=0, [r13+1618]=-1,
       [body+460]=0, 50d890(body,ctx,mode), 1a7180 x2 [body+220/228], zero
       [[body+210]+458(double)=0,460=0,450=0,byte464=0].
     apply_vehicle_link_slot_460 0x140540e60 (3460B/8 frags, E8 x2, bool ret):
       r15=link; rdi=&link+150. If *[link+148]!=0 && *[link+150]!=body ->
       zero sub fields, ret 0. Else reset [body+3cc]=[3c8] etc (global-guarded,
       free [body+440] if [448]!=0). Ring idx in [link+28->250] ring (div) ->
       [[body+210]+458]=[link+18]d, +460=[link+20], +450=[linkobj+178],
       +454=idx, byte464=1; [body+460]=link, [link+1618]=[[body+210]+98];
       50d890(body,ctx,4); 1a7d10(ctx,[body+220],1.0f 0x140bb434c).
       If [[link+28]+718]==0 -> ret 1. Else 543200 identity @540e60+0x176;
       mode=[[link+58]+7f8]: ==4 -> [+1608] doubles; ==3 -> PI/2 [0x140bb44f8]
       sin/cos; else -> [+28->718] 17a9a0. 1773a0 x5. Translation via
       [body+208] rows *0.05 [0x140bb3ec0] -0.06 [0x140bb3ef0] +0.07 [0x140bb3f04]
       (alt +0.08 [0x140bb3f20]) + [[link+58]+830/834/838]. vcalls *138/*128 x2
       waves; 1a6140(ctx,[body+220],&pose) -> [link+158]=rax; 50d800(body,ctx).
       Ret 1 (success) / 0 handled above. Gate in 769710:
       byte[sub+464]==0 && [body+460]!=0 -> clear; byte[sub+464]!=0 &&
       [body+460]==0 -> apply (then slot+2a0 + creature-sit notify).
   Internals helper chain (unclaimed, B/F): 543200 (identity-pose builder,
   called 541bf0 x1 + 540e60 x1 here), 50c310 (pose-apply A, 541bf0 tail),
   50d890 (zero-pose B, both tails), 50d800 (540e60 tail). Globals:
   0x140cef64f byte (mode switch, same as 53d950), 0x140bb413c=0.5f,
   0x140bb403c=0.25f, 0x140bb4be8=60.0f, 0x140bb4558=+0.4(double),
   0x140bb3ec0=0.05f, 0x140bb3ef0=0.06f, 0x140bb3f04=0.07f,
   0x140bb3f20=0.08f, 0x140bb40d4=0.4f, 0x140bb4114=0.45f, 0x140bb3fa0=0.15f.
   543f20 has NO matrix code (pure descriptor clear); the matrix weight is
   in 541bf0-clear (2640B) and 540e60-apply (3460B) -- asymmetry: slot460
   clear reposes, slot358 clear does not.   */
/* Character label slots (ctx-relative str16 {buf@+0,len@+8,cap@+c}):
   axis slots [ctx+0x11a8 + i*0x10] i<8 (len @+8 vs sentinel 0 @0x14034bb20);
   button slots [ctx+0x1220 + i*0x10] (len @+0x1228, base+8 0x14034c3dc);
   trigger slot [ctx+0x1520] (len @+0x1528 @0x14034c201).
   build_character_axis_label 0x14034bad0 (1788B, E8 x1 in 7699c0@i<8):
     flag!=0: "[axis N]  " literal (0x140b6b780/7d0/810/858, idx>=5 "[axis %d]"
       via 0923b0 "%d"); flag==0: "[$[action_left]]/[$[action_right]] " (0x140b6b758),
       up/down (0x140b6b790), pedal_left/right (0x140b6b7e0), throttle_up/down
       (0x140b6b820) via 2425b0 (4 sites). Append slot str16. Empty slot -> NUL.
   build_character_trigger_label 0x14034c1d0 (442B, E8 x1): flag==0
     "[$[action_trigger]] " (0x140b6b880) via 2425b0 else "[Trigger] " (0x140b6b870);
     append {[ctx+1520],len=[ctx+1528]}. Empty ([+1528]==0) -> NUL.
   build_character_hotkey_or_button_label 0x14034c390 (1085B, E8 x1 in 7699c0@i<48):
     flag!=0||idx>=6 -> "[Button %d]  " ("[Button " 0x140b6ba08 + "%d" + "] ");
     flag==0&&idx<6 -> "[$[action_hotkey_" (0x140b6b8b8) + idx+1 "%u" (0x140b915f8,
       via 17c450) + "]] " (0x140b6b898) via 2425b0; append {[slot+1220],len@+1228}.
     Empty -> NUL. All three sole-caller = 7699c0 (0x1407699c0) -- no other
     consumer; empty when slot len==0. 2425b0 = localized-template lookup
     host (4+1+1 sites). */

/* --- s62: vehicle body pose/flags helpers (fields confirmed by 0x14050c310 /
   0x14050d800 / 0x14050d890 entry writes; overlaps body layout in B lane) --- */
/* body+0x398: dword flags (stored by 50d890 @0x14050d89d from r8d; bit2 (4)
   selects the small-friction pose branch @0x14050d9e6; bits 1 (2) and 11
   (0x800) ORed in on the 1a70d0 wave @0x14050d98d-9f).
   body+0x39c/+0x3a4/+0x3ac: qwords zeroed by 50d800 @0x14050d85f-6f
   (overlaps +0x398 dword at +0x39c -- plain qword clears, semantics open).
   body+0x360/+0x368/+0x36c/+0x370: 0x120-stride ring header used by 50c310
   (buf ptr / cap / head / count; div-modulo probe @0x14050c520).
   body+0x388: byte gate for the ring re-apply tail in 50c310 @0x14050c50b
   and for the mode-bit1 in 50d890 @0x14050d986.
   body+0x204: float scale (multiplied into [mat+0x10]/[mat+0x0c] terms
   @0x14050c440-45 and into friction terms @0x14050da33/51/72).
   body+0x208: pointer to float matrix block (fields +0x08/+0x0c/+0x10/+0x2c
   read as floats in 50c310 @0x14050c440-45 and 50d890 @0x14050da0c/51/72).
   body+0x220/+0x228/+0x230: physics slot pointers (1a6b20/1a6d30/1a7d10/
   1a7250/1a7180/1a70d0/1a7f20 targets; null-gated in all three helpers).
   body+0x318/+0x320/+0x324: owned pose buffer ptr + len/flag cleared by
   50c310 @0x14050c3a1-c1 (free via 9b6ac0 when [body+0x320]!=0).
   body+0x68..+0x80: 24-byte pose triple (3 doubles) written by 50c310
   @0x14050c36b-7a after 1e7ce0 finite validation, read back as delta
   base in the 50c310 ring tail @0x14050c532/53a/550. */
struct e_vehicle_body_pose_fields {
    float scale_204;          /* +0x204 */
    void* matrix_208;         /* +0x208 ptr to float matrix block */
    void* slot_220;           /* +0x220 physics slot */
    void* slot_228;           /* +0x228 physics slot */
    void* slot_230;           /* +0x230 physics slot */
    void* pose_buf_318;       /* +0x318 owned buffer (freed+zeroed) */
    uint32_t pose_len_320;    /* +0x320 */
    uint32_t pose_flag_324;   /* +0x324 zeroed by 50c310 */
    void* ring_buf_360;       /* +0x360 0x120-stride ring */
    uint32_t ring_cap_368;    /* +0x368 */
    uint32_t ring_head_36c;   /* +0x36c */
    uint32_t ring_count_370;  /* +0x370 */
    uint8_t ring_active_388;  /* +0x388 */
    uint32_t flags_398;       /* +0x398 mass/pose flags dword */
    uint64_t clear_39c;       /* +0x39c qword zeroed by 50d800 */
    uint64_t clear_3a4;       /* +0x3a4 qword zeroed by 50d800 */
    uint64_t clear_3ac;       /* +0x3ac qword zeroed by 50d800 */
    double pose_68[3];        /* +0x68..+0x80 pose triple */
}; /* partial layout, offsets only where evidenced */

/* --- s63: c_scene_object_creature vtable 0x140b6d980 (+0x128 slot = 0x14050c2c0);
   COL 0x140be5270 (sig=1 off=0 cd=0), TD ".?AUc_scene_object_creature@@".
   Slot37 wrapper copies pose36 (16B movups + 8B movsd) to stack, calls
   apply_vehicle_body_pose_to_physics (0x14050c310), then E9 tail-jmps
   clear_vehicle_body_mass_pose (0x14050d800). Slot39 neighbour 0x14050c8b0
   undecoded here (A owns class). --- */
struct e_c_scene_object_creature_vslot37 {
    /* +0x000 */ void* this_rcx;
    /* +0x008 */ void* ctx_rdx;
    /* +0x010 */ uint8_t pose36[24]; /* 16B + 8B copied to stack */
}; /* arg block only; object layout owned by A */

/* --- s64: c_scene_object_creature vslot39 0x14050c8b0 (+0x138);
   COL 0x140be5270 TD ".?AUc_scene_object_creature@@". Converts float36
   pose via 0x1401796e0 into this+8 (9 doubles), then if [this+0x220]!=0
   tail-jmps 0x1401a6b20(ctx=saved rdx, slot=[this+0x220], &pose=this+8).
   No store, no mass clear -- distinct from slot37 (s63). --- */
struct e_c_scene_object_creature_vslot39 {
    /* +0x000 */ void* this_rcx;
    /* +0x008 */ void* ctx_rdx;
    /* +0x010 */ float float_pose36[9]; /* source in r8, floats @+0..+0x23 */
    /* this+0x008 */ double pose_double36[9]; /* converted target at this+8 */
    /* this+0x220 */ void* physics_slot_220; /* null-gated before push */
}; /* arg/offsets only; object layout owned by A */

/* --- s65: definition mesh subobject (pw_j_embedded_struct_a0, J) group records.
   Writer: embedded_struct_a0_apply_blob 0x1402cd680 (stream ctx {cursor@+8,
   remaining@+0x10, mode@+0x14}; mode0=read). .mesh stream layout (validated
   against all 1777 shipped rom/meshes/*.mesh, exact-fit or +2B trailing u16 0):
     "mesh" magic (4B) | u16 version (7) | u16 cntA |
     cntA x { u16 cntB, i32 tag }  -- ONLY iter0 && tag==0x13 carries verts:
       cntB x 28B verts -> sub+0x18 (colour-remapped vs sub+0x88 table)
     i32 cntC | cntC x u16 -> sub+0x08 (idx array; GPU upload copy if cntC!=0)
     u16 cntD | cntD x section fields (below) -> 128B records via 0x1408d7d30,
       then copied (truncated) into 56B ring elems at sub+0x40/+0x58/+0x70
       selected by rec+0x78 word (0/1/2; other dropped), grow 0x1408e2470. */
struct e_def_mesh_section128 {
    /* +0x00 */ int32_t f0;            /* stream i32 (idx_start in shipped files) */
    /* +0x04 */ int32_t f4;            /* stream i32 (idx_end cumulative in shipped) */
    /* +0x08 */ uint16_t f8;           /* stream u16 (0 in shipped samples) */
    /* +0x0c */ uint16_t pad_0c;       /* (alloc zero @8d7d30 str16-inits @+0x10/+0x20 overlap) */
    /* +0x10 */ void* str10_buf;       /* str16 via 0x1401889c0 (empty in shipped) */
    /* +0x18 */ uint32_t str10_len;
    /* +0x1c */ uint32_t str10_cap;
    /* +0x20 */ void* str20_buf;       /* str16 via 0x1401889c0 ("ID<n>" in shipped) */
    /* +0x28 */ uint32_t str20_len;
    /* +0x2c */ uint32_t str20_cap;
    /* +0x30 */ float vec30[2];        /* 12B f32x3 stream -> rec+0x30 (8B) + rec+0x38 (4B) */
    /* +0x38 */ float vec30_z;         /* (1,1,1) in shipped micro meshes */
    /* +0x3c */ uint32_t pad_3c;
    /* +0x40 */ double box40[6];       /* 6 f32 stream -> 6 doubles via 0x140188c60;
                                          shipped: two vec3 (min,max) AABB corners */
    /* +0x70 */ uint16_t reserved_70;  /* (zeroed; +0x78 word below is ring selector) */
    /* +0x78 */ uint16_t ring_sel_78;  /* 0/+0x40 1/+0x58 2/+0x70, else drop */
    /* +0x7a */ uint16_t pad_7a;
}; /* 128B section record (intermediate; truncated copy to 56B ring elem below) */

/* 56B group record (elements of subobj rings +0x40/+0x58/+0x70). Writer copies
   ONLY [u16@+0, u16@+2, 6 doubles @+8..+0x37] from the 128B record; str16s,
   vec30 and ring_sel are dropped at install. Readers:
   - slot66 path 0x1402cea60: reads ONLY +0/+2 (idx_start/idx_count).
   - slot87 path 0x1402cdf10: reads +0/+2 AND box doubles rec+0x08..0x37
     (min/max) via 0x140185020 into node+0x128..0x150. */
struct e_def_mesh_group56 {
    /* +0x00 */ uint16_t idx_start;    /* u16 index run start (writer: rec+0) */
    /* +0x02 */ uint16_t idx_count;    /* u16 run length (writer: rec+2) */
    /* +0x04 */ uint16_t reserved_04[2]; /* dropped/zero on install (copied area unused) */
    /* +0x08 */ double box[6];         /* min.xyz,max.xyz doubles (128B rec+0x40) */
}; /* 56B ring elem; +0x38 tail padding to stride */

struct e_mesh_blob_stream_ctx {
    /* +0x00 */ void* blob_base;       /* (ctx+0 in 2cd680 locals @rbp-0x49) */
    /* +0x08 */ const uint8_t* cursor;
    /* +0x10 */ uint32_t remaining;
    /* +0x14 */ uint8_t mode;          /* 0=read(named/blob), 1=write(stream) */
}; /* stream ctx shared by 0x140188c60/0x1401889c0 helpers (F/G names) */

/* --- s66: surface130 shape (+0x38) bounds census. Writer chain (both
   unbounded):
   - XML: xml_read_int_shape 0x140940390 (J) parses "shape" via atoi,
     stores verbatim to surface130+0x38 (callers @0x1402f8c75 in
     surface130_from_xml 0x1402f8b30, @0x140903e96 in
     vehicle_definition_load_surfaces 0x140903ad0; missing tag -> 0).
     Sibling readers 0x140940150 (rotation->+0x10) / 0x1409405d0
     (trans_type->+0x3c) identical store-verbatim shape (heads checked
     s66: only cmpb/cmpl $0 mode tests, no range cmp).
   - Consumers: surface130_build_subobjects_from_position 0x1402f9f70
     forwards [elem+0x38] as edx to BOTH template builders
     (2cfcb0 for +0x40 subobj @0x1402fa07d, 2d50d0 for +0xB8 subobj
     @0x1402fa099) with no cmp; builders do imul $0x70,shape then
     movups from 0x140cf4210+off (2cfcb0 @0x1402cfd8a/db0, 2d50d0
     @0x1402d5199/51bf), also no cmp. Table = 67 records x 0x70B,
     0x140cf4210..0x140cf5f60 (J shape_template_table_init 0x140083ef0;
     .data BSS, runtime-filled; shipped XML shapes 0..66, census s66:
     759 files, distinct {0..41,43..58,63..66}, none negative/>66).
   - Other builder callers pass only constants/loops (31b0e0 edx=1,
     471f90 ebx 0..0x42 jb-gated) except 2dd9c0 (edx=r8d arg, J lane --
     bounds in that caller NOT verified s66).
   - Overlap predicate 0x1402f8cc0 DOES gate (>0x43 -> false) but that
     only affects culling, not the template loads above. */
struct e_surface130_shape_bounds {
    /* +0x38 */ int32_t shape;      /* unbounded int from XML atoi (940390) */
    /* +0x3c */ int32_t trans_type; /* sibling field, same reader shape */
    /* template table: 0x140cf4210 + shape*0x70 (67 records, J-owned) */
}; /* bounds note only; surface130 layout in s15 block above */

/* --- s67: surface130 sibling fields (rotation +0x10, trans_type +0x3c)
   vs shape +0x38 (s66). Writers: xml_read_int_rotation 0x140940150 (J,
   "rotation" 0x140b5da60), xml_read_int_trans_type 0x1409405d0 (J,
   "trans_type" 0x140b63160) -- same 566B 3-fragment template as
   xml_read_int_shape 0x140940390: mode0 atoi-store verbatim (no cmp),
   mode1 %lld emit if nonzero. Call sites (x2 each, verified s67):
   surface130_from_xml 0x1402f8b30 (@0x1402f8c66 rot->+0x10,
   @0x1402f8c84 tt->+0x3c) and vehicle_definition_load_surfaces
   0x140903ad0 (@0x140903e82, @0x140903ead) -- both immediately followed
   by matrix build 0x1402fa0c0 when doc byte+0x498==0 (mode0 only).
   Readers:
   - rotation (+0x10): ONLY as edx arg to matrix builder
     0x1402fa0c0 (18 call sites; edx==-values cascade sub1/je x3 +
     cmp1 -> identity-ish fallback @0x1402fa195, matrix entries
     written to out @r8+0..0x20; NO table index, NO div). Crafted
     rotation values degrade to a wrong-but-bounded matrix.
   - trans_type (+0x3c): forwarded as r8d to BOTH template builders
     (2f9f70 @0x1402fa007; 2dd9c0 passes r8d=0 @0x1402dda44). In BOTH
     builders r8d is saved to %ebx at entry (2cfcb0 @0x1402cfcf7,
     2d50d0 @0x1402d5118) and CLOBBERED (mov $k,%ebx) before ANY read
     on every path (0 ebx-reads in the 132/127-insn entry gap;
     far-je generation tails likewise overwrite first). => trans_type
     is DEAD input to geometry generation; no bounds concern.
   - shape (+0x38): see s66 block (UNBOUNDED -> template table).
     s67 closes its 2dd9c0-caller question: sole caller
     shape_library_upload_all_variants 0x1402ddc00 passes ebx 0..0x42
     (`cmp $0x43,%ebx; jb` @0x1402ddc70-73), so 2f9f70 remains the
     ONLY unbounded shape path.
   Shipped census s67 (759 definition XMLs, <surface> elements only):
   rotation in {0,1,2,3,<absent>} (17338/608/523/552/15649);
   trans_type in {0,1,2,<absent>} (17980/173/250/16267);
   shape max 66. Float rotations ("3.141593" etc.) occur only on
   non-surface elements (different reader, not this int reader). */
struct e_surface130_sibling_fields {
    /* +0x10 */ int32_t rotation;    /* int reader; matrix-builder edx only */
    /* +0x38 */ int32_t shape;       /* s66: unbounded template index */
    /* +0x3c */ int32_t trans_type;  /* DEAD in builders (s67); stored only */
}; /* bounds note only; full surface130 layout in s15 block above */

/* --- s68: surface130 +0x38 (shape) writer census -- closes the s66/s67
   "exchange (mode1/stream) shape source untraced" question. Mode byte is the
   XML doc byte [doc+0x498] throughout (NOT a binary stream mode): the
   "exchange" functions for surfaces are purely XML-direction functions.
   - struct -> XML (serialize): vehicle_definition_load_surfaces
     0x140903ad0 mode1 branch @0x140903c6f builds temp XML nodes from the
     in-memory ring and calls the int readers (position/orientation/
     rotation/shape/trans_type) in their mode1 (attr-emit) direction.
     [elem+0x38] is READ here, never written. Sole caller chain:
     vehicle_definition_xml_load 0x140318e30 (x2: def+0x48 "surfaces",
     def+0x60 "buoyancy_surfaces") <- vehicle_definition_element_load
     0x140903290 (J). No binary/stream reader feeds surface130.
   - XML -> struct (parse): surface130_from_xml 0x1402f8b30 mode0
     (sole caller load_surfaces mode0 @0x140903c0d): shape via
     xml_read_int_shape 0x140940390 atoi-store (s66: unbounded).
   - Internal builders (no external data): surface130_init_from_fields
     0x1402f8a20 (stack shape arg; sole caller geom78_array_build_all_shapes
     0x140471f90 passes immediates {1,2,6,7,8}); surface130_construct_
     defaults 0x1402f8930 (does NOT store +0x38; 9 callers all store an
     immediate 0..8 right after: microprocessor grid x7 stores 0/1,
     editor 874790/874fc0 store 1..8).
   Conclusion: the XML atoi path (s66) is the SOLE unbounded shape source.
   A reader-side clamp in 0x140940390 fully covers the template table;
   no save/stream vector exists to close separately. */
struct e_surface130_shape_writers {
    /* +0x38 */ int32_t shape; /* writers: XML atoi (unbounded, s66) | immediates 0..8 only */
}; /* note only; layout in s15 block above */
/* --- session 69: tile-pipeline leaves (571690, 570380, 575340, 5723a0) --- */
struct e_large_tile_noise_fields {
    /* offs rel. to 0x930 large tile (ctor 0x140570800) */
    float noise_a;      /* +0x918 <- 571690(grid_x,grid_y,0x4fad4f8) @0x14057095e */
    float noise_b;      /* +0x91c <- 571690(grid_x,grid_y,0xcd4bbc)  @0x140570975 */
    /* 571690 body (837B): 4-corner value-noise hash, cell=grid/32 signed div
       with floor fix; hash = fract(|sin((x+seed)*78.233 + (y+seed)*12.9898)|)*43758.546875;
       bilinear blend in fx=rem_y/32, fy=rem_x/16 scale steps; accumulator at
       [rsp+0x108] zeroed once, loop cmp $1,ebx ja (halving 32->16->...).
       Globals verified s69: 0x140bb4da4=43758.546875f, 0x140bb4c00=78.233f,
       0x140bb4b08=12.9898f, 0x140bb6310=|mask 0x7fffffff, 0x140bb413c=0.5f,
       0x140bb434c=1.0f. Callees sin 0x1409dac20 x4, fract 0x1409d9b34 x4. */
};
struct e_tiledef_broadcast_ring {
    /* 570380 walks 13 ptr-rings of tiledef; each elem <<0x170 vcall.
       Ring headers (buckets@+base, cap@+8, off@+0xc, size@+0x10 rel.base):
       +0xe8/+0xf0/+0xf4/+0xf8, +0x10/+0x18/+0x1c/+0x20, +0x28, +0x40, +0x58,
       +0x70, +0x88, +0xa0, +0x108, +0x120, +0x138, +0x150, +0x168,
       +0x1f8/+0x200/+0x204/+0x208. Walk 0xe8 first then ascending.
       vcall *0x170 (slot46) per elem with (ctx=rsi, data=rdi). */
};
struct e_tile_holder_height_point {
    /* holder+0xa0 ring elems, stride 0xa0 (5723a0); 128B block + str16 */
    /* +0x00..+0x07: init by 575b60/8ec660 (not decoded) */
    void* str16_buf;    /* +0x08 <- 17ca10 reserve + 9a1120 copy */
    int32_t str16_len;  /* +0x10 <- [temp str16 len] */
    uint8_t block128[128];
    /* +0x18..+0x97: 16-qword copy from tiledef elem+0x00.. */
    uint8_t flag;       /* +0x98 <- [tiledef elem+0x218] */
    float f9c;          /* +0x9c <- [tiledef elem+0x21c] */
};
struct e_tile_marker_height_candidate {
    /* 575340 ring elem (0x38 stride at tiledef+0x80 ring): [+0x20] obj ptr,
       [obj+0xe0] marker, [marker+0x10]==5 gate, [marker+8] sub-ring ptr,
       [+0x2c] byte mode select, [+0x30] f32 threshold base (*0.1f),
       [+0x28] dword forwarded to 22f9c0 stack. Best elem by [+0x38] float
       max in inner f80 ring; queue via 0x14022f9c0 per peer. */
};

/* --- 2026-12-09 session 70 additions/corrections --- */

/* CORRECTION to e_tile_height_patch_v2 / the session-5 patch note:
   the sampler 0x1405709a0 reads grid tag @[patch+0x18] and grid ptr
   @[patch+0x10] (obj-relative 0x2b8/0x2b0 because its patch base is
   rbx=idx*0x168+rdi@obj), cells base/+3/+1/+4 from rdx=2*ix+iy+iy,
   base double @[patch+0xd0]. Verified s70 against the fresh body. */
struct e_large_tile_patch_sampler_reads {
    float* grid;             /* +0x10 (sampler) */
    uint32_t tag;            /* +0x18 (sampler gate !=0) */
    double base_height;      /* +0xd0 (sampler, cvtpd2ps) */
};                            /* subset only */
/* Wire-54 purchase_fuel_from_vehicle payload (0x40 alloc, vt
   0x140b53948): {wire36@+8, i32@+0x10, i32@+0x14, i32@+0x18,
   f32@+0x1c, i32@+0x20, i32@+0x24, vec3 qwords @+0x28/+0x30/+0x38}.
   Maker 0x14022f9c0 (sender, s70) + factory helper 0x1408f8c80. */
struct e_wire54_purchase_fuel_payload {
    void* vtable;            /* +0x00 0x140b53948 */
    uint64_t wire_tag;       /* +0x08 = 0x36 */
    int32_t field_10;        /* +0x10 (575340: [r12+0x178]) */
    int32_t field_14;        /* +0x14 (575340: ebp best-i) */
    int32_t field_18;        /* +0x18 (575340: r14d best-j) */
    float field_1c;          /* +0x1c (575340: +/-threshold) */
    int32_t field_20;        /* +0x20 (575340: [r15+0x28]) */
    int32_t field_24;        /* +0x24 */
    uint8_t vec_28[0x18];    /* +0x28..+0x3f 3 qwords from stack vec */
};                            /* size 0x40 */

/* --- 2026-12-09 session 71 additions (7632d0 creature-sit driver) --- */

/* Creature body (r14 in 7632d0; stack arg5) -- fields touched this
   session, offsets only verified in e71_7632d0_full.txt. */
struct e_creature_body_sit_fields {
    void* vtable;            /* +0x00 */
    /* +0x08..+0x38 matrix-ish doubles (fwd-row head terms multiplied
       by 0.0 @0x140763373-3fa; -[..+0x48/50/58] used) */
    double pos[3];           /* +0x68/+0x70/+0x78 (target body pos) */
    void* seat_link_358;     /* +0x358 (769710 clear partner) */
    uint32_t seat_index_3bc; /* +0x3bc (marker sub scan) */
    uint32_t seat_index_3c0; /* +0x3c0 */
    int32_t state_prev_3cc;  /* +0x3cc (saved prev state) */
    int32_t state_3c8;       /* +0x3c8 (0/3/4/5/6/7/9/10 state machine) */
    int32_t counter_3f0;     /* +0x3f0 (clamp [1,2] on state10 exit) */
    float f3fc;              /* +0x3fc (damage/gasp accumulator, zeroed tail) */
    float f400;              /* +0x400 (damage integrator, += xmm8*64) */
    float f404;              /* +0x404 (breath integrator, clamp [0,100]) */
    void* traj_buf_440;      /* +0x440 ring buf (stride 0x50, cap+0x448,
                                head+0x44c, count+0x450) */
    void* link_460;          /* +0x460 (seat-chain object) */
    void* link_468;          /* +0x468 (release gate) */
    int32_t id_470;          /* +0x470 (-1 = none; resolved via 546e20) */
    void* obj_478;           /* +0x478 (resolve *0xf0) */
    void* obj_480;           /* +0x480 (resolve *0xf8) */
    int32_t id_488;          /* +0x488 (resolve *0xa0) */
    void* obj_490;           /* +0x490 */
    int32_t id_498;          /* +0x498 (binsearch key) */
    void* seat_4a0;          /* +0x4a0 (best seat elem) */
    float target_reset_dc0;  /* +0xdc0 (rand%40+40 when rising edge) */
};                            /* partial */

/* --- 2026-12-09 session 72 additions (7632d0 event makers) --- */

/* s2c_sync_creature_state payload (0x48 alloc, wire 171, vt
   0x140b608f0): {wire@+8, id@+0x10, state@+0x14, flag@+0x18
   dword, vec3 qwords @+0x20/+0x28/+0x30, i32@+0x38, i32@+0x3c,
   i32@+0x40, i32@+0x44}. Maker 0x140230ef0. */
struct e_wire171_sync_creature_state_payload {
    void* vtable;            /* +0x00 0x140b608f0 */
    uint64_t wire_tag;       /* +0x08 = 171 */
    int32_t id;              /* +0x10 (7632d0: [body+0x218]) */
    int32_t state;           /* +0x14 (7632d0: [body+0x3c8]) */
    int32_t flag;            /* +0x18 (7632d0: [body+0x43c]) */
    uint8_t vec_20[0x18];    /* +0x20..+0x37 stack vec ptr 3 qwords */
    int32_t field_38;        /* +0x38 (7632d0: [body+0x3d4]) */
    int32_t field_3c;        /* +0x3c (7632d0: [body+0x3d0]) */
    int32_t field_40;        /* +0x40 (7632d0: [body+0x470]) */
    int32_t field_44;        /* +0x44 (7632d0: [body+0x488]) */
};                            /* size 0x48 */

/* s2c_play_creature_sfx payload (0x18 alloc, wire 172, vt
   0x140b66310): {wire@+8, id@+0x10, kind byte@+0x14,
   sfx byte@+0x15}. Maker 0x140231000. */
struct e_wire172_play_creature_sfx_payload {
    void* vtable;            /* +0x00 0x140b66310 */
    uint64_t wire_tag;       /* +0x08 = 172 */
    int32_t id;              /* +0x10 */
    uint8_t kind;            /* +0x14 (7632d0: 2 or 1) */
    uint8_t sfx;             /* +0x15 (rand%count low byte) */
};                            /* size 0x18 */

/* s2c_recover_character payload (0x20 alloc, wire 101, vt
   0x140b77d20): {wire@+8, id@+0x10, f32@+0x14, byte@+0x18}.
   Maker 0x14022ea60; wrapper 0x14078a5d0; inline twin in
   78a670 for wire103. */
struct e_wire101_recover_character_payload {
    void* vtable;            /* +0x00 0x140b77d20 */
    uint64_t wire_tag;       /* +0x08 = 101 */
    int32_t id;              /* +0x10 (7632d0: [sub+0x98]) */
    float amount;            /* +0x14 (7632d0: 0.0) */
    uint8_t flag;            /* +0x18 (7632d0: 1) */
};                            /* size 0x20 */

/* s2c_sync_character_health payload (0x28 alloc, wire 103, vt
   0x140b930c0, INLINE in 0x14078a670): {wire@+8, id@+0x10,
   byte@+0x14, f32@+0x18, i32@+0x1c, f32@+0x20, f32@+0x24}.
   7632d0 passes sub fields 0x408/0x418/0x404/0x3f4. */
struct e_wire103_sync_character_health_payload {
    void* vtable;            /* +0x00 0x140b930c0 */
    uint64_t wire_tag;       /* +0x08 = 103 */
    int32_t id;              /* +0x10 (7632d0: [sub+0x98]) */
    uint8_t rising_flag;     /* +0x14 (7632d0: byte [sub+0x41c]) */
    float f18;               /* +0x18 (7632d0: [sub+0x408]) */
    int32_t i1c;             /* +0x1c (7632d0: [sub+0x418]) */
    float f20;               /* +0x20 (7632d0: [sub+0x404]) */
    float f24;               /* +0x24 (7632d0: [sub+0x3f4]) */
};                            /* size 0x28 */

/* --- session 73: remote voxel-damage applier 0x1404a1bf0 (4585B) ---
   Entry args (Win64): rcx=body (rdi), rdx ctx (saved [rbp+0xc8]),
   r8 grid (saved [rbp+0xb8]), r9 tree (rbx), stack [rsp+0x20]=world
   triple ptr, [rsp+0x28]=out ptr, [rsp+0x30]=f32 (50.0/10.0 branch),
   [rsp+0x38]=byte flag, [rsp+0x40]=ctx2 ptr, [rsp+0x48]=f32 damage,
   [rsp+0x50]=i32 id. Dispatcher case 0x35 passes payload+0x18/+0x10/
   +0x14/+0x24/+0x28/+0x2c/+0x2d in those slots (dump e73). */
struct e_remote_damage_record24 { /* dedup-ring elem [-0x30](rbp), 24B */
    void* comp;              /* +0x00 */
    int32_t dist2;           /* +0x08 */
    int32_t neg_dx;          /* +0x0c (stack [rbp-0x40] copy, exit drain) */
    int32_t neg_dy;          /* +0x10 */
    int32_t neg_dz;          /* +0x14 */
};                            /* size 0x18 */
struct e_remote_damage_bbox { /* stack union bbox [-0x18..-0xc],0x88 */
    int32_t min_x;           /* [-0x18] / [rbp+0x88] */
    int32_t min_y;           /* [-0x14] */
    int32_t min_z;           /* [rsp+0x64] */
    int32_t max_x;           /* [-0x10] */
    int32_t max_y;           /* [-0x0c] */
    int32_t max_z;           /* [rsp+0x68] */
};                            /* size 0x18 */

/* --- session 74 additions (neighbour makers + clear twins) --- */

/* s2c_kill_character payload (0x18 alloc, wire 100, vt 0x140b582f0):
   {wire@+8, id@+0x10}. Maker 0x14022e9c0. */
struct e_wire100_kill_character_payload {
    void* vtable;            /* +0x00 0x140b582f0; slot0 0x14021de90 */
    uint64_t wire_tag;       /* +0x08 = 100 (0x64) */
    int32_t id;              /* +0x10 <- edx */
};                            /* size 0x18 */

/* s2c_set_wildlife_enabled payload (0x18 alloc, wire 165, vt
   0x140ba6b38): {wire@+8, enabled byte@+0x10}. Maker 0x140230e50.
   Read-side factory twin 0x1408f9b80 (s48). */
struct e_wire165_set_wildlife_enabled_payload {
    void* vtable;            /* +0x00 0x140ba6b38; slot0 0x140220640 */
    uint64_t wire_tag;       /* +0x08 = 165 (0xa5) */
    uint8_t enabled;         /* +0x10 <- dl */
};                            /* size 0x18 */

/* s2c_sync_mineral_deposit payload (0x18 alloc, wire 173, vt
   0x140bab2b8): {wire@+8, id word@+0x10, amount@+0x14}. Maker
   0x1402310c0. Read-side factory twin 0x1408f9e20 (s48). */
struct e_wire173_sync_mineral_deposit_payload {
    void* vtable;            /* +0x00 0x140bab2b8; slot0 0x14021f310 */
    uint64_t wire_tag;       /* +0x08 = 173 (0xad) */
    uint16_t id;             /* +0x10 <- dx (low 16 of edx) */
    uint8_t _pad_12[2];
    int32_t amount;          /* +0x14 <- r8d ([obj+0x8c] at callers) */
};                            /* size 0x18 */

/* s2c_sync_tree_velocity payload (0x20 alloc, wire 174, vt
   0x140b99678): {wire@+8, id@+0x10, vec3 dwords @+0x14/+0x18/+0x1c
   from [r8+0/+4/+8]}. Maker 0x140231170; sole caller 855e20.
   Read-side factory twin 0x1408f9e80 (s48). */
struct e_wire174_sync_tree_velocity_payload {
    void* vtable;            /* +0x00 0x140b99678; slot0 0x140226980 */
    uint64_t wire_tag;       /* +0x08 = 174 (0xae) */
    int32_t id;              /* +0x10 <- edx ([elem+0x10] at caller) */
    int32_t vec_0;           /* +0x14 <- [r8+0x00] */
    int32_t vec_1;           /* +0x18 <- [r8+0x04] */
    int32_t vec_2;           /* +0x1c <- [r8+0x08] */
};                            /* size 0x20 */

/* Link-object forced-clear fields for 543460 (link in rdi, rdx input)
   and 5430b0 (body in rbx, rdx input) -- offsets only, semantics B's.
   543460: entry link+0x2110 ptr (*0xf0 gate), +0x2130 (1a6280 detach +
   zero), +0x2138 byte (mode r8b pre-clear gate vs 0), detach lists
   [link+0x490]/[+0x498]/[+0x4a0] sources, tail byte[link+0x240d]=0,
   [[link+0x258]+0x438]=0 / byte+0x43c=0. Detach-wave parent (r14 =
   *0xf0 result @0x140543614) contributes +0x478/+0x480/+0x488/+0x490/
   +0x498 as r8 and receives +0x6e8 = 0xa (@0x1405438ba) before the
   tail jump. *0xa0-path body (r15) receives [body+0x248]=0, byte
   +0x379=0, [[body+0x210]+0x424]=0 (@0x140543917-2c).
   5430b0: body+0x350 (1a6280 + zero), body+0x358 (217-type slot;
   parent = *0xf0 result), parent+0x28c==6 gate (zeroed), parent+0x258
   float +0x3f4 (>0 -> 0x1404e0660), parent+0x2158 (zeroed @==6 path),
   [parent+0x258]+0x448 dword / +0x44c byte zeroed unconditionally,
   creature-state reset block on body+0x3c8/470/478/480/3f0/43c/3d4/
   440/448/44c/458 when global 0x140cef64f != 0. */
struct e_vehicle_link_clear_fields {
    void* link_2110;         /* +0x2110 (543460 entry gate; zeroed
                                @0x140543601 / @0x140543910) */
    void* link_2130;         /* +0x2130 (1a6280 detach target; zeroed
                                @0x1405435f3 / @0x1405438f3) */
    uint8_t link_flag_2138;  /* +0x2138 (0-check; mode path) */
    float link_angle_2400;   /* +0x2400 (sin/cos input @0x140543633/962) */
    uint8_t link_flag_240d;  /* +0x240d (zeroed in 543460 tail @0x140543e9e) */
    int32_t link_state_244c; /* +0x244c (<=0xa jbe tail in 543460
                                @0x140543933-3a) */
    void* parent_258;        /* +0x258 (id/flag pair +0x438/+0x43c,
                                float +0x3f4, dword +0x448, byte +0x44c) */
    int32_t parent_state_28c;/* +0x28c (==6 gate in 5430b0; ==0 in
                                543460 @0x1405435fa/8fa) */
    void* parent_2158;       /* +0x2158 (zeroed in 5430b0 ==6 path) */
    void* det_parent_478;    /* +0x478 (detach-wave r8 sources in
                                543460, via 1a8370/1a8430) */
    void* det_parent_480;    /* +0x480 */
    void* det_parent_488;    /* +0x488 */
    void* det_parent_490;    /* +0x490 */
    void* det_parent_498;    /* +0x498 */
    int32_t det_state_6e8;   /* +0x6e8 (set 0xa in 543460 @0x1405438ba) */
};

/* --- session 75 additions (22e670/22e730 makers + wrapper/helper fields) --- */

/* s2c_set_ocean_wave_params payload (0x20 alloc, wire 139, vt
   0x140b664e0, slot0 0x140220200 no .pdata): {wire@+8, pair dwords
   @+0x10/+0x14 from [rdx+0/+4], float @+0x18 from xmm2}. Maker
   0x14022e670 (183B). Callers: E8 @0x1405e4db3 in 0x1405e4b00
   (rdx=lea [r14+0x200], xmm2=[r14+0x208], gated [r14+0x118]==2) +
   E9 tail @0x140855e0e in 0x140852eb0. */
struct e_wire139_set_ocean_wave_params_payload {
    void* vtable;            /* +0x00 0x140b664e0 */
    uint64_t wire_tag;       /* +0x08 = 139 (0x8b) */
    int32_t pair_0;          /* +0x10 <- [pair+0x00] */
    int32_t pair_1;          /* +0x14 <- [pair+0x04] */
    float value;             /* +0x18 <- xmm2 */
};                            /* size 0x20 */

/* s2c_set_daylight_hours payload (0x18 alloc, wire 140, vt
   0x140b6d2d8, slot0 0x14021de90 shared with kill vt, no .pdata):
   {wire@+8, hours@+0x10}. Maker 0x14022e730 (145B); sole caller
   0x1408589ed in 0x140855e20 (edx=[rsi+0x10]). */
struct e_wire140_set_daylight_hours_payload {
    void* vtable;            /* +0x00 0x140b6d2d8 */
    uint64_t wire_tag;       /* +0x08 = 140 (0x8c) */
    int32_t hours;           /* +0x10 <- edx */
};                            /* size 0x18 */

/* Kill-broadcast wrapper 0x14078a4e0 (237B) field map (E claims shape;
   F/G own death semantics). Args: rcx=ctx (pre-head self-notify base
   [[rcx]+0x188] -> 0x1405d45e0), rdx=peer container (pre-head scan ring
   +0x190/+0x198/+0x19c/+0x1a0, broadcast ring +0x1c0/+0x1c8/+0x1cc/+0x1d0),
   r8 unused in body, r9 character (REQUIRED, null -> ret @0x14078a4e3).
   Pre-head: [character+0x128]==0 AND scan hit elem+0x80 ==
   u16[character+0x42c] AND elem!=0 -> self-notify. Broadcast: id =
   [character+0x98], per-peer rcx=[peer]+0x108+0x18 -> maker 0x14022e9c0.
   Contrast recover twin 0x14078a5d0 (157B, verified s75): r8 ring,
   caller id/amount/flag, no pre-head. */
struct e_kill_broadcast_fields {
    void* character_98_id;   /* r9+0x98 = maker edx @0x14078a5a0 */
    uint16_t character_42c;  /* r9+0x42c u16 scan key @0x14078a51b */
    int32_t character_128;   /* r9+0x128 self gate (==0) @0x14078a503 */
    void* scan_buf_190;      /* [rdx+0x190] ring buf @0x14078a535 */
    int32_t scan_cap_198;    /* [rdx+0x198] @0x14078a52a */
    int32_t scan_head_19c;   /* [rdx+0x19c] @0x14078a523 */
    int32_t scan_count_1a0;  /* [rdx+0x1a0] @0x14078a50c */
    void* peer_buf_1c0;      /* [rdi+0x1c0] broadcast ring @0x14078a595 */
    int32_t peer_cap_1c8;    /* [rdi+0x1c8] @0x14078a58f divl */
};

/* Release helper 0x1404e0660 (352B) body fields (E claims shape; B owns
   parent-object semantics). Args: rcx=body/parent (rbx), rdx=ctx (rsi).
   Ring header at body+0x20e8 {buf@+0x20e8, cap@+0x20f0, head@+0x20f4,
   count@+0x20f8}, 0x48B stride: loop1 drains elem=+0x18 field via
   0x1401a6600, loop2 drains elem=+0x10 field via 0x1401a54e0, then frees
   buf (0x1409b6ac0) + zeroes cap/head. Pose-zero: word[body+0x5a8]=0x100,
   1a7d10/1a7250 zero-passes on [body+0x478]/[body+0x480], tail-jmp
   0x1404e1a80(body, ctx). Entry gate: [body+0x20f8]!=0 -> 0x1404e0090 first. */
struct e_body_link_ring_20e8 {
    void* buf;               /* +0x20e8 */
    int32_t cap;             /* +0x20f0 */
    int32_t head;            /* +0x20f4 */
    int32_t count;           /* +0x20f8 */
    uint16_t state_5a8;      /* +0x05a8 = 0x100 after drain */
    void* pose_478;          /* +0x0478 (1a7d10/1a7250 zero pass) */
    void* pose_480;          /* +0x0480 (1a7d10/1a7250 zero pass) */
};

/* --- s76 (2026-12-09 session 76): 22ec40-block makers + 5d45e0 + 4e1a80 --- */

/* s2c_add_vehicle_damage payload (0x30 alloc, wire 53, vt
   0x140b83960, slot0 0x1402224d0, no .pdata): {wire@+8, id@+0x10,
   aux@+0x14, triple@+0x18/1c/20, f@+0x24, f@+0x28, flag@+0x2c,
   flag@+0x2d}. Maker 0x14022ec40 (248B); callers 0x1405991e0
   (flags 0/al) + 0x14059a5f0 (flags 1/0 swapped) -- distinct fields. */
struct e_wire53_add_vehicle_damage_payload {
    void* vtable;            /* +0x00 0x140b83960 */
    uint64_t wire_tag;       /* +0x08 = 53 (0x35) */
    int32_t id;              /* +0x10 <- edx */
    int32_t aux;             /* +0x14 <- r8d */
    int32_t triple_0;        /* +0x18 <- [r9+0] */
    int32_t triple_1;        /* +0x1c <- [r9+4] */
    int32_t triple_2;        /* +0x20 <- [r9+8] */
    float f_24;              /* +0x24 <- stack [rsp+0x60] */
    float f_28;              /* +0x28 <- stack [rsp+0x68] */
    uint8_t flag_2c;         /* +0x2c <- stack byte [rsp+0x70] */
    uint8_t flag_2d;         /* +0x2d <- stack byte [rsp+0x78] */
};                            /* size 0x30 */

/* s2c_spawn_fish payload (0x40 alloc, wire 104, vt 0x140b6adb0,
   slot0 0x1402226d0, no .pdata): {wire@+8, id@+0x10, type@+0x14,
   vec24@+0x18/20/28 (qwords), triple@+0x30/34/38, f@+0x3c}.
   Maker 0x14022ed40 (249B); sole caller 0x140859295 in 855e20. */
struct e_wire104_spawn_fish_payload {
    void* vtable;            /* +0x00 0x140b6adb0 */
    uint64_t wire_tag;       /* +0x08 = 104 (0x68) */
    int32_t id;              /* +0x10 <- edx ([rsi+0x10]) */
    int32_t type;            /* +0x14 <- r8d ([rsi+0x14]) */
    void* vec24_0;           /* +0x18 <- [r9+0] (r9=[rsi+0x18]) */
    void* vec24_1;           /* +0x20 <- [r9+8] */
    void* vec24_2;           /* +0x28 <- [r9+0x10] */
    int32_t triple_0;        /* +0x30 <- [stack5+0] (stack5=[rsi+0x30]) */
    int32_t triple_1;        /* +0x34 <- [stack5+4] */
    int32_t triple_2;        /* +0x38 <- [stack5+8] */
    float f_3c;              /* +0x3c <- stack [rsp+0x68] ([rsi+0x3c]) */
};                            /* size 0x40 */

/* s2c_despawn_fish payload (0x18 alloc, wire 105, vt 0x140b11648,
   slot0 0x14021de90 shared generic stub, no .pdata):
   {wire@+8, id@+0x10}. Maker 0x14022ee40 (145B); 5 callers
   (591820 x2, 78b5d9, 86a4c0 x2). */
struct e_wire105_despawn_fish_payload {
    void* vtable;            /* +0x00 0x140b11648 */
    uint64_t wire_tag;       /* +0x08 = 105 (0x69) */
    int32_t id;              /* +0x10 <- edx */
};                            /* size 0x18 */

/* Kill pre-head helper 0x1405d45e0 (250B) field map (E claims shape;
   G/F own onPlayerDie semantics; CORRECTION of I s135 provisional
   seat-notify name -- callee is 0x1405bc150 = G's
   dispatch_on_player_die_to_playlist_script, SYMBOLS-G:1095).
   Args: rcx=peer ring {buf@+0, cap@+0x8, head@+0xc, count@+0x10}
   (at 78a4e0 site rcx=[[ctx]+0x188]; at thunk site rcx=[obj+0x10]+0x188),
   rdx=sender/character (REQUIRED, null -> ret @0x1405d45e3).
   Per peer: str16 temp from sender+0x90 (ptr@+0x88, len@+0x90),
   dispatch 0x1405bc150(peer+0x18, [sender+0x140], &temp,
   u16[sender+0x80], byte[sender+0xa2], byte[sender+0xa3]). */
struct e_player_die_dispatch_fields {
    void* peer_buf;          /* +0x00 [rcx+0] */
    int32_t peer_cap;        /* +0x08 [rcx+0x8] divl */
    int32_t peer_head;       /* +0x0c [rcx+0xc] */
    int32_t peer_count;      /* +0x10 [rcx+0x10] loop bound */
    uint16_t sender_80;      /* [rdx+0x80] u16 -> r9d/sender id word */
    uint8_t sender_a2;       /* [rdx+0xa2] byte -> stack+0x20 */
    uint8_t sender_a3;       /* [rdx+0xa3] byte -> stack+0x28 */
    int32_t sender_90_len;   /* [rdx+0x90] str16 len -> reserve */
    void* sender_88_ptr;     /* [rdx+0x88] str16 ptr -> memcpy src */
    void* sender_140;        /* [rdx+0x140] qword -> dispatch rdx */
};

/* Body-link pose selector 0x1404e1a80 (230B) state fields (E claims
   shape; B owns semantics). Args: rcx=body, rdx=ctx. Sole callee
   0x1401a70d0(ctx, obj, mode) x4 + tail-jmp. Selector bytes:
   [+0x5a8]!=0 -> both [478]/[480] mode 6; else [+0x5a9]==0 -> both
   mode 4; else [+0x261]!=0 or float[+0x60c]>0 -> [478]=4,[480]=0;
   else [480]=4,[478]=0. Tail on [488] mode = ([+0x2454]!=0 ? 4 : 0)
   (neg/sbb/and4 @0x1404e1b37-42), or 6 on the 5a8 path. */
struct e_body_link_pose_state {
    uint8_t byte_5a8;        /* +0x5a8 selector (s75 zeroed to 0x100 word) */
    uint8_t byte_5a9;        /* +0x5a9 second selector */
    uint8_t byte_261;        /* +0x261 branch selector */
    float f_60c;             /* +0x60c >0.0f branch test */
    void* obj_478;           /* +0x478 mode-applied obj */
    void* obj_480;           /* +0x480 mode-applied obj */
    void* obj_488;           /* +0x488 tail mode-applied obj */
    uint8_t byte_2454;       /* +0x2454 tail mode selector (!=0->4) */
};

/* --- s77: 22eee0 sync_fish payload (0x38 alloc, wire 0x6a) --- */
struct e_s2c_sync_fish_event { /* vt 0x140b5a2b8, slot0 0x140222810 */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x6a */
    int32_t id;              /* +0x10 edx */
    int32_t a;               /* +0x14 r8d */
    float f18;               /* +0x18 xmm3 */
    float f1c;               /* +0x1c stack@0x60 */
    int32_t triple0;         /* +0x20 [stack0x68]+0 */
    int32_t triple1;         /* +0x24 [stack0x68]+4 */
    int32_t triple2;         /* +0x28 [stack0x68]+8 */
    uint16_t u16_2c;         /* +0x2c u16 stack@0x70 */
    uint16_t u16_2e;         /* +0x2e u16 stack@0x78 */
    uint16_t u16_30;         /* +0x30 u16 stack@0x80 */
};
/* --- s77: 22eff0 set_animal_dragging payload (0x20 alloc, wire 0x6d) --- */
struct e_s2c_set_animal_dragging_event { /* vt 0x140b65a90, slot0 0x140221180 */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x6d */
    int32_t id;              /* +0x10 edx */
    int32_t a;               /* +0x14 r8d */
    uint8_t flag;            /* +0x18 r9b */
};
/* --- s77: 1a70d0 collision-flags event (0x18 alloc) + obj field write --- */
struct e_event_set_collision_flags { /* vt 0x140b74dc0 */
    void* vtable;            /* +0x00 (overwrites base vt 0x140b560a8) */
    void* obj;               /* +0x08 */
    int32_t mode;            /* +0x10 r8d */
};
struct e_collidable_obj_mode { /* obj passed to 1a70d0 */
    uint8_t _pad00[0x14];
    int32_t mode;            /* +0x14 stored verbatim from r8d */
};
/* --- s78: 22f790 spawn_explosion (0x30 alloc, wire 0x75) --- */
struct e_s2c_spawn_explosion_event { /* vt 0x140b879f0, slot0 0x140223ed0 */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x75 */
    uint64_t a;              /* +0x10 [rdx+0] */
    uint64_t b;              /* +0x18 [rdx+8] */
    uint64_t c;              /* +0x20 [rdx+0x10] */
    float x;                 /* +0x28 xmm2 */
    float z;                 /* +0x2c xmm3 */
};
/* --- s78: 22fac0 add_map_object (0x80 alloc via ctor 0x140224450, wire 0x3a) --- */
struct e_s2c_add_map_object_event { /* vt 0x140b56328, slot0 0x1402244e0 */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x3a (ctor) */
    int32_t a;               /* +0x10 r8d */
    int32_t b;               /* +0x14 r9d->esi */
    uint64_t t0;             /* +0x18 triple[stack60+0] */
    uint64_t t1;             /* +0x20 */
    uint64_t t2;             /* +0x28 */
    uint64_t u0;             /* +0x30 triple[stack68+0] */
    uint64_t u1;             /* +0x38 */
    uint64_t u2;             /* +0x40 */
    int32_t v4c;             /* +0x4c stack70 */
    int32_t v50;             /* +0x50 stack78 */
    /* +0x58 str16 (buf,len@+0x60,cap) from stack80 ptr */
    /* +0x68 str16 from stack90 ptr -- buffer TRANSFERRED (source freed s78) */
    float f78;               /* +0x78 stack88 f32 */
    int32_t id;              /* +0x7c edx */
};
/* --- s78: 22fc40/22fce0 remove singles (0x18 alloc) --- */
struct e_s2c_remove_map_object_event { /* vt 0x140afab08, slot0 0x14021de90, wire 0x3b @22fc40 */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x3b */
    int32_t id;              /* +0x10 edx */
};
struct e_s2c_remove_map_line_event { /* vt 0x140ba4fc0, slot0 0x14021de90, wire 0x3d @22fce0 */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x3d */
    int32_t id;              /* +0x10 edx */
};
/* --- s78: editor+0x1588 microprocessor grid subobject (embedded working copy) ---
   Editor object embeds the 0x210 grid subobject (ctor 0x14038fcf0 shape, s17)
   at editor+0x1588; editor+0x1580 holds the live component ptr ([editor+0x9c98]).
   Seeded by 391530 (38ffb0 reset to 2x2 @0x140390019-20, then 90cee0 exchange
   def<->grid), rebuilt by 3921c0, flip-applied by 3923e0. Full grid layout in
   TYPES-E s17/s18 blocks (e_microprocessor_grid_subobject). */
/* --- s79: 230020 on_use_inventory_equipment (0x40 alloc, wire 0x28) --- */
struct e_s2c_on_use_inventory_equipment_event { /* vt 0x140b0bf28, slot0 0x140225240 */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x28 */
    int32_t id;              /* +0x10 edx */
    int32_t item;            /* +0x14 r8d */
    /* +0x18 str16 via 0x14021d3f0 (buf@+0x18, len@+0x20, cap@+0x24) */
    double vec_lo;           /* +0x28 (maker: [r9+0x10] movsd; codec: 12B block second half) */
    int32_t vec_hi;          /* +0x30 ([r9+0x18] dword) */
    int32_t a;               /* +0x34 stack-triple[0] */
    int32_t b;               /* +0x38 stack-triple[1] */
    int32_t c;               /* +0x3c stack-triple[2] */
};
/* --- s79: 230130 play_equipment_sfx (0x38 alloc, wire 0x29) --- */
struct e_s2c_play_equipment_sfx_event { /* vt 0x140b93350, slot0 0x140225310 */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x29 */
    int32_t id;              /* +0x10 edx */
    int32_t item;            /* +0x14 r8d */
    /* +0x18 str16 via 0x1401889c0 (buf@+0x18, len@+0x20, cap@+0x24) from r9 */
    uint8_t flag;            /* +0x28 stack byte */
    float f0;                /* +0x2c stack f32 (codec: raw i32) */
    float f1;                /* +0x30 stack f32 (codec: raw i32) */
};

/* --- s80: 22e030-block makers (allocs via 0x14095ca68, ring push grow 0x1408e2260) --- */
struct e_s2c_set_sleep_event { /* 0x18 alloc, vt 0x140b64508, slot0 0x140220640 bool codec, wire 0xa */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0xa */
    uint8_t flag;            /* +0x10 edx byte (dead zero-init first) */
};
struct e_s2c_remove_map_label_event { /* 0x18 alloc, vt 0x140b1eb78, slot0 0x14021de90 shared codec, wire 0x4c */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x4c */
    int32_t id;              /* +0x10 edx (zeroed first; maker returns obj ptr) */
};
struct e_s2c_update_tree_event { /* 0x28 alloc, vt 0x140b128a0, slot0 0x140220e80 NO-.pdata, wire 0x3f */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x3f */
    int32_t a;               /* +0x10 edx (edi) */
    uint64_t b;              /* +0x14 r8 FULL qword -- UNALIGNED, spills into +0x18.. */
    int32_t c;               /* +0x1c r9d (esi); codec field @+0x1c */
    int32_t d;               /* +0x20 stack60 dword */
    uint16_t e;              /* +0x24 stack68 word */
};
struct e_s2c_clear_fow_event { /* 0x10 alloc, vt 0x140b4ca38, slot0 0x14008fce0 ret-0 stub, wire 0x5c */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x5c (header only, no payload fields) */
};
struct e_s2c_set_weather_stepping_event { /* 0x18 alloc, vt 0x140b7a9c8, slot0 0x140220640, wire 0x5d */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x5d */
    uint8_t flag;            /* +0x10 edx byte */
};
struct e_s2c_set_time_of_day_stepping_event { /* 0x18 alloc, vt 0x140b72480, slot0 0x140220640, wire 0x59 */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x59 */
    uint8_t flag;            /* +0x10 edx byte */
};
struct e_s2c_set_wind_direction_stepping_event { /* 0x18 alloc, vt 0x140b8cbd8, slot0 0x140220640, wire 0x8a */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x8a */
    uint8_t flag;            /* +0x10 edx byte */
};
struct e_s2c_set_wind_direction_event { /* 0x18 alloc, vt 0x140b4e500, slot0 0x14021de90 shared codec, wire 0x89 */
    void* vtable;            /* +0x00 */
    uint64_t wire_id;        /* +0x08 = 0x89 */
    float dir;               /* +0x10 xmm1 f32 (zeroed first; codec reads raw i32 @+0x10) */
};
/* --- s80: slot67 c_script_operators peer-registry lookup (213B self-.pdata) ---
   host=[this+0x10]; ring {[host+0x6380] buf, +0x6388 head/off, +0x638c cap,
   +0x6390 cnt}; binary search on [elem+0x98]==peer_id; hit chain
   [elem+0x90]->[0]->[+0x2100]->[+0x1544] dword -> *out_r8, returns bool al. */
struct e_c_script_operators_slot67_registry { /* host ring at host+0x6380 */
    void* buf;               /* +0x6380 */
    int32_t head;            /* +0x6388 (divisor in binary search) */
    int32_t cap;             /* +0x638c */
    int32_t cnt;             /* +0x6390 */
};

/* --- s81: c_script_operators tile/heightfield accessors (vt 0x140b1d128 slots 68-73,79,81-84,86) ---
   host = [this+0x10]. Tile array at host+0x64b8 {buf@+0x64b8, cap@+0x64c0, head@+0x64c4},
   entry stride 0x270. World->grid quantize (shared by slots 68/82/83/84):
   gx = cvttsd2si(floor(floor(x*0.001+0.5)*1000.0/1000.0+0.5)) -- globals
   0x140bb4260=0.001 f64, 0x140bb4580=0.5 f64, 0x140bb4938=1000.0 f64 (pefile-verified s81);
   ring adj = (gx*1000 > 156000.0f [0x140bb4de0]) ? 1 : 0. */
struct e_c_script_operators_host_tile_array { /* host+0x64b8 */
    void* buf;               /* +0x64b8 tile entries, stride 0x270 */
    int32_t cap;             /* +0x64c0 (div divisor) */
    int32_t head;            /* +0x64c4 */
};
/* slot72/73 tag-0xc logic event (vt 0x140afe0c8, alloc 0x28, tag qword 0xc @+8):
   class name UNIDENTIFIED s81 (COL/TD not parsed -- F/G to name); payload below is
   the s81-verified builder writes for slot72 (slot73 identical except [+0x18] source). */
struct e_script_ops_tag0c_event { /* 0x28 alloc via 0x14095ca68 */
    void* vtable;            /* +0x00 = 0x140afe0c8 */
    uint64_t tag;            /* +0x08 = 0xc */
    int32_t peer_id;         /* +0x10 [elem+0x98] */
    int32_t vehicle_ref;     /* +0x14 [r13+4] tile-object slot */
    int32_t seat_index;      /* +0x18 slot72: [rbp+0x40] voxel-ring eax; slot73: [rbp+0x40] via 0x14092bd30 */
    double pos_d;            /* +0x1c [rbx+0x18] movsd */
    uint32_t tail_d;         /* +0x24 [rbx+0x20] */
};
/* slot86 vehicle subobject write block (elem2 matched by vehicle_id + voxel12 triple);
   8 clamped floats (4 caller + 4 zeroed lanes, clamp [-1.0,1.0] via maxss/minss) +
   7 flag bytes. Field semantics UNPROVEN (structure only). */
struct e_script_ops_slot86_match_block {
    float f[8];              /* +0x1568..+0x1584 step 4 (clamp [-1.0,1.0]) */
    uint8_t b_1540;          /* +0x1540 = 0 (written alone) */
    uint8_t flag_a2;         /* stack byte [rsp+0x78] -> +0x15a2 */
    uint8_t flag_a3;         /* [rsp+0x80] -> +0x15a3 (over the zero qword at +0x15a3) */
    uint8_t flag_a4;         /* [rsp+0x88] -> +0x15a4 */
    uint8_t flag_a5;         /* [rsp+0x90] -> +0x15a5 */
    uint8_t flag_a6;         /* [rsp+0x98] -> +0x15a6 */
    uint8_t flag_a7;         /* [rsp+0xa0] -> +0x15a7 */
    uint8_t flag_a0;         /* [rsp+0xa8] -> +0x15a0 */
    /* qwords @+0x15a3/+0x15ab/+0x15b3/+0x15bb/+0x15c3, dword @+0x15cb,
       word @+0x15cf, byte @+0x15d1 all zeroed before the flag-byte stores */
};
/* s82: maker-block continuation payloads (230250 use_rope_hook family).
   Offsets are obj+disp stores in the maker; codec field order per slot0 dump.
   Vec/str16 overlap note: makers write vec24 to +0x2c (16B) + movsd to +0x3c
   immediately before exchange reads str16 header at +0x2c -- the struct is the
   union of those writes; F/G to reconcile in codec table. */
struct e_s2c_use_rope_hook_event { /* 0x58 alloc, wire 0x22, vt 0x140b7ec50 */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0x22 */
    uint16_t id_word;        /* +0x10 movzwl edx */
    int32_t a;               /* +0x14 r8d */
    int32_t b;               /* +0x18 r9d */
    double vec12_d;          /* +0x1c [stack60+0] movsd */
    int32_t vec12_tail;      /* +0x24 [stack60+8] */
    int32_t stack68;         /* +0x28 */
    /* +0x2c..+0x43: vec24 stack70 (16B movups + 8B movsd @+0x3c + dword @+0x44
       is at +0x44, outside); str16 header ALSO at +0x2c in codec (buf+len) --
       maker bytes at +0x38 (dead 0xffffff00 init overwritten) / +0x3c become
       str16 tail; see SYMBOLS-E s82 225440 line. */
    uint8_t vec24[24];       /* +0x2c..+0x43 (maker writes 16B+8B; +0x44 dword separate) */
    int32_t vec24_dword_44;  /* +0x44 [stack70+0x18] */
    uint8_t flag_byte;       /* +0x48 stack78 byte (bool in codec) */
    int32_t triple_4c;       /* +0x4c [stack80+0] */
    int32_t triple_50;       /* +0x50 [stack80+4] */
    int32_t triple_54;       /* +0x54 [stack80+8] */
};
struct e_s2c_reload_ammo_belt_event { /* 0x50 alloc, wire 0x23, vt 0x140b6b558 */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0x23 */
    uint16_t id_word;        /* +0x10 */
    int32_t a;               /* +0x14 */
    int32_t b;               /* +0x18 */
    double vec12_d;          /* +0x1c */
    int32_t vec12_tail;      /* +0x24 */
    int32_t stack68;         /* +0x28 */
    uint8_t vec24[24];       /* +0x2c..+0x43 (str16 @+0x2c in codec, same note) */
    int32_t vec24_dword_44;  /* +0x44 */
    uint8_t flag_byte;       /* +0x48 */
    /* alloc 0x50 ends at +0x4f -- no +0x4c triple (cf. use_rope_hook) */
};
struct e_s2c_load_coal_event { /* 0x50 alloc, wire 0x24, vt 0x140bae8b0 -- byte-identical shape to reload_ammo_belt */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0x24 */
    uint16_t id_word;        /* +0x10 */
    int32_t a;               /* +0x14 */
    int32_t b;               /* +0x18 */
    double vec12_d;          /* +0x1c */
    int32_t vec12_tail;      /* +0x24 */
    int32_t stack68;         /* +0x28 */
    uint8_t vec24[24];       /* +0x2c.. */
    int32_t vec24_dword_44;  /* +0x44 */
    uint8_t flag_byte;       /* +0x48 */
};
struct e_s2c_set_manual_door_event { /* 0x30 alloc, wire 0x92, vt 0x140b823a0 */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0x92 */
    uint16_t id_word;        /* +0x10 */
    int32_t a;               /* +0x14 */
    int32_t b;               /* +0x18 */
    double vec12_d;          /* +0x1c */
    int32_t vec12_tail;      /* +0x24 */
    uint8_t byte_28;         /* +0x28 stack68 byte (bool) */
    uint8_t byte_29;         /* +0x29 stack70 byte (bool) */
};
struct e_s2c_launch_flare_event { /* 0x38 alloc, wire 0x93, vt 0x140ba36a0 */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0x93 */
    uint8_t vec24[24];       /* +0x10..+0x27 [rdx+0/+8/+0x10] qwords */
    int32_t triple_28;       /* +0x28 [r8+0] */
    int32_t triple_2c;       /* +0x2c [r8+4] */
    int32_t triple_30;       /* +0x30 [r8+8] */
    float f_34;              /* +0x34 xmm3 (codec reads raw i32) */
};
struct e_s2c_set_map_vehicle_popup_event { /* 0x18 alloc, wire 0x94, vt 0x140b6c840 */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0x94 */
    int32_t id;              /* +0x10 edx (codec is shared two-int32; +0x14 unwritten by maker) */
};
struct e_s2c_set_vehicle_data_event { /* 0x20 alloc, wire 0x97, vt 0x140b66830 */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0x97 */
    int32_t vehicle_id;      /* +0x10 edx */
    int32_t subtype;         /* +0x14 r8d in {0,1,2} at call sites */
    uint8_t flag;            /* +0x18 r9b (bool) */
};
struct e_s2c_spawn_impact_event { /* 0x68 alloc, wire 0x9e, vt 0x140b8e370 */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0x9e */
    int32_t id;              /* +0x10 edx (call sites: 0xc, 0xe -- F/G to name) */
    int32_t kind;            /* +0x14 r8d = edx-0xa (2 or 1 at call sites) */
    uint8_t vec24[24];       /* +0x18..+0x2f [r9+0/+8/+0x10] */
    int32_t triple_a;        /* +0x30 [stack60+0] */
    int32_t triple_b;        /* +0x34 [stack60+4] */
    int32_t triple_c;        /* +0x38 [stack60+8] */
    float f_48;              /* +0x48 stack68 f32 (codec i32 raw) */
    uint8_t byte_4c;         /* +0x4c stack70 byte */
    uint16_t word_4e;        /* +0x4e = 0xffff constant in maker */
    int32_t i_50;            /* +0x50 stack80 dword (init -1 overwritten) */
    int32_t i_54;            /* +0x54 stack88 dword */
    int32_t triple2_a;       /* +0x58 [stack98+0] */
    int32_t triple2_b;       /* +0x5c [stack98+4] */
    int32_t triple2_c;       /* +0x60 [stack98+8] */
};
struct e_s2c_play_sfx_event { /* 0x48 alloc, wire 0xa3, vt 0x140b9f360 */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0xa3 */
    int32_t id;              /* +0x10 edx (incl. [rdi+0x88] lea sites -- F/G name) */
    uint8_t vec24[24];       /* +0x18..+0x2f [r8+0/+8/+0x10] */
    float f[5];              /* +0x30..+0x40 xmm3 + stack60/68/70/78 (codec raw i32) */
};
struct e_s2c_assign_fishing_event { /* 0x20 alloc, wire 0xb3, vt 0x140b6b580 */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0xb3 */
    int32_t id_a;            /* +0x10 edx (-1 clear leg / [obj+0x98] assign leg) */
    int32_t id_b;            /* +0x14 r8d */
    int32_t character_id;    /* +0x18 r9d ([obj+0x98] at both sites) */
};
/* s83: c_script_operators vt slots 60-62 (host dword accessors) + 87-110
   (vehicle color/broadcast set). vt 0x140b1d128 COL 0x140bd4cd8 sig=1 off=0
   cd=0 TD ".?AUc_script_operators@@" (pTD RVA 0xcd4b48 -> VA 0x140cd4b48,
   name @0x140cd4b5c) pefile-verified s83. Vt extent: slots 0..150 all .text
   pointers; slot151 = 0x746f7073 ("stop" tail bytes) = end marker.
   Ring field offsets below are on the per-vehicle chain object reached via
   [peer_elem+0xe0]+8 (host=[this+0x10]; peer ring [host+0x30] buf /
   [host+0x38] cap / [host+0x3c] head / [host+0x40] count, divl indexing --
   same shape as s81 slots 72/73). Inner component rings are 16B-entry
   ({id, obj_ptr}) or ptr rings depending on slot family (see PROGRESS s83). */
struct e_s83_script_ops_color_target { /* slots 88/90/92/94/96/98/100/102/104 inline scans */
    void* vtable;            /* +0x00 */
    /* inner ring at chain+{buf,cap,head,count}: used offsets per slot (s83 grep-verified):
       slot102: +0x318/+0x320/+0x324/+0x328 ; slot90: +0x330..+0x340 ;
       slot92: +0x360..+0x370 ; slot88: +0x348..+0x358 ; slot94: +0x378..+0x388 ;
       slot96: +0x390..+0x3a0 ; slot98: +0x3a8..+0x3b8 ; slot100: +0x3d8..+0x3e8 ;
       slot104: +0x3f0/+0x3f8/+0x3fc(+cap). Component identities UNPROVEN. */
    int32_t voxel_x;         /* +0x18 on inner obj (cmp vs arg triple [0]) */
    int32_t voxel_y;         /* +0x1c */
    int32_t voxel_z;         /* +0x20 */
    /* name[16] at +0xa8 (ptr) / count at +0xb0 -- used by named twins
       (slots 89/91/93/95/97/99/101/103/105) via 0x1409a1850 / resolvers
       0x14092b9c0 (ring +0x330 set), 0x14092ba70 (+0x378 set),
       0x14092bb20 (+0x3b4 set), 0x14092bbd0 (+0x39c set),
       0x14092bc80 (+0x3e4 set), 0x14092bd30 (+0x320 set; 161B) */
};
struct e_s83_s2c_wire1a_event { /* alloc 0x40, wire 0x1a, vt 0x140b8bd00 (slots 106/107) */
    void* vtable;            /* +0x00 = 0x140b8bd00 (COL 0x140bf3dc0 sig=1; TD name NOT recovered s83) */
    uint64_t wire;           /* +0x08 = 0x1a (26) */
    uint16_t word_10;        /* +0x10 = 0xffff constant */
    int32_t peer_id_14;      /* +0x14 [peer_elem+4] */
    int32_t entry_id_18;     /* +0x18 [ring_entry+0] */
    double pos_1c;           /* +0x1c movsd [obj+0x18] */
    int32_t field_24;        /* +0x24 [obj+0x20] */
    uint8_t byte_28;         /* +0x28 stack-arg byte */
    /* +0x2c..+0x38 zeroed */
};
struct e_s83_color_obj_tail { /* slot87 target object writes (resolver 0x14092bd30 hit) */
    /* floats clamped [-1.0f @0x140bb50b0, 1.0f @0x140bb434c] -> */
    float f_1568;            /* +0x1568 [rsp+0x90] */
    float f_156c;            /* +0x156c xmm3 arg */
    float f_1570;            /* +0x1570 [rsp+0x98] */
    float f_1574;            /* +0x1574 [rsp+0xa0] */
    float f_1578;            /* +0x1578 xmm0(=0) pass */
    float f_157c;            /* +0x157c xmm1(=0) pass */
    float f_1580;            /* +0x1580 xmm0(=0) pass */
    float f_1584;            /* +0x1584 xmm4(=0) pass */
    uint8_t b_1540;          /* +0x1540 = 0 */
    uint8_t bytes_15a0;      /* +0x15a0 stack byte [rsp+0xd8] */
    uint8_t bytes_15a2;      /* +0x15a2..+0x15a7 stack bytes [rsp+0xa8..0xd8 step8] (six, in order) */
    /* +0x15a3..+0x15d1 zeroed before byte stores */
};
struct e_s83_host_dwords { /* host = [this+0x10]; slots 60/61/62 (+63 already E s78) */
    /* ... */
    int32_t dword_bbb28;     /* host+0xbbb28 slots 60(set)/61(get); semantics UNPROVEN */
    int32_t dword_bbb2c;     /* host+0xbbb2c slot62(set); slot63 get = 0x140733550 E s78 */
};
/* s84: s2c vehicle-component level makers (wires 27-31) + create_rope wire185 +
   c_script_operators vt slots 111-150 (vt 0x140b1d128 COL 0x140bd4cd8, TD
   ".?AUc_script_operators@@" -- pTD is DWORD RVA at COL+12 (0xcd4b48 ->
   VA 0x140cd4b48); COL layout: sig@+0 I32, off@+4, cd@+8, pTD_rva@+12 U32,
   pCH_rva@+16 U32, then qword self-ptr (s84 pefile-verified on 4 COLs).
   Extent re-verified s84: slots 0..150 all point into .text; slot151 =
   0x746f7073 end marker. Slot138 (0x140739a20) = G get_world_tick_scale,
   slot145 (0x140732f60) = E s4 get_ocean_floor_height, slot148
   (0x140735c90) = B route_point_gather_via_ring0x10 -- pre-claimed, not
   re-opened s84. Inner component rings are 16B entries {id, obj_ptr}. */
struct e_s84_s2c_button_float_input_event { /* alloc 0x30, wire 0x1b=27, vt 0x140b01550 (COL 0x140be2688, TD 0x140ce3e50) maker 0x14022c540 */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0x1b */
    uint16_t word_10;        /* +0x10 dx arg */
    int32_t a_14;            /* +0x14 r8d ([peerobj+4] at slot108/109 loops) */
    int32_t b_18;            /* +0x18 r9d */
    double vec_1c;           /* +0x1c movsd [stack60] ([obj+0x18] at call sites) */
    int32_t vec_tail_24;     /* +0x24 [stack60+8] ([obj+0x20]) */
    float f_28;              /* +0x28 stack68 f32 */
    int32_t i_2c;            /* +0x2c stack70 */
    /* slot0 0x14021ee90 shared NO-.pdata codec: u16@+0x10 + i32s @+0x14/18/1c/20/24/28 (dump e84_slot0_4021ee90.txt) */
};
struct e_s84_s2c_tank_level_event { /* alloc 0x30, wire 0x1c=28, vt 0x140b0f818 (COL 0x140bdca30, TD 0x140cd89b0) maker 0x14022c630 */
    void* vtable;            /* +0x00 */
    uint64_t wire;           /* +0x08 = 0x1c */
    uint16_t word_10;        /* +0x10 = 0xffff const */
    int32_t a_14;            /* +0x14 r8d */
    int32_t b_18;            /* +0x18 r9d */
    double vec_1c;           /* +0x1c movsd [stack50] */
    int32_t vec_tail_24;     /* +0x24 [stack50+8] */
    float f_28;              /* +0x28 stack58 f32 movss */
    int32_t i_2c;            /* +0x2c stack60 */
};
struct e_s84_s2c_hopper_level_event { /* alloc 0x30, wire 0x1d=29, vt 0x140af12b8 (COL 0x140be2f28, TD 0x140ce3390) maker 0x14022c720 */
    void* vtable;
    uint64_t wire;           /* +0x08 = 0x1d */
    uint16_t word_10;        /* +0x10 = 0xffff */
    int32_t a_14; int32_t b_18;
    double vec_1c; int32_t vec_tail_24;
    float f_28;              /* +0x28 cvtsi2ss(stack58 int) @0x14022c7a1-ad -- int->float differs from tank */
    int32_t i_2c;
};
struct e_s84_s2c_battery_level_event { /* alloc 0x30, wire 0x1e=30, vt 0x140afd110 (COL 0x140bd1838, TD 0x140cdeab0) maker 0x14022c820 */
    void* vtable;
    uint64_t wire;           /* +0x08 = 0x1e */
    uint16_t word_10;        /* +0x10 = 0xffff */
    int32_t a_14; int32_t b_18;
    double vec_1c; int32_t vec_tail_24;
    float f_28;              /* +0x28 movss stack58 f32 */
    int32_t i_2c;            /* +0x2c stack60 (no explicit zero-init in maker) */
};
struct e_s84_s2c_gun_event { /* alloc 0x30, wire 0x1f=31, vt 0x140af7b70 (COL 0x140bee5d0, TD 0x140cd4878) maker 0x14022c900 */
    void* vtable;
    uint64_t wire;           /* +0x08 = 0x1f */
    uint16_t word_10;        /* +0x10 = 0xffff */
    int32_t a_14; int32_t b_18;
    double vec_1c; int32_t vec_tail_24;
    int32_t i_28;            /* +0x28 stack58 dword (int form; +0x2c zero-only, dead tail) */
};
struct e_s84_s2c_create_rope_event { /* alloc 0x40, wire 0xb9=185, vt 0x140b06fc8 (COL 0x140bf3c08, TD 0x140cd57e8) inline in slot118 0x140738700 (NOT a standalone maker) */
    void* vtable;
    uint64_t wire;           /* +0x08 = 0xb9 */
    int32_t id_a_10;         /* +0x10 rec+0xd0 (vehicle A id) */
    int32_t id_b_14;         /* +0x14 rec+0xd4 */
    double triple_a_18;      /* +0x18 movsd rec+0xd8 */
    int32_t triple_a_tail_20;/* +0x20 rec+0xe0 */
    int32_t id_c_24;         /* +0x24 rec+0x108 */
    int32_t id_d_28;         /* +0x28 rec+0x10c */
    double triple_b_2c;      /* +0x2c movsd rec+0x110 */
    int32_t triple_b_tail_34;/* +0x34 rec+0x118 */
    int32_t arg_38;          /* +0x38 slot arg [rsp+0x128] */
    /* +0x3c zero */
};
struct e_s84_host1f0_record36 { /* host+0x1f0 queue element (36B, ring36_append_zeroed 0x1408b8840, slots 119/121/123/125/127/129) */
    double vec_00;           /* +0x00 movsd [triple_r8] */
    int32_t vec_tail_08;     /* +0x08 [triple_r8+8] */
    int32_t id_0c;           /* +0x0c edx (vehicle id) */
    uint8_t packed_10[16];   /* +0x10..+0x1f: kind-dependent float pack (shufps -- see PROGRESS s84; kinds 1/2/4 insert two arg floats + zeros, kinds 3/5 zeros + xmm3 only) */
    int32_t kind_20;         /* +0x20: 0 (slot119), 1 (121), 2 (123), 3 (125), 4 (127), 5 (129) -- immediate-dispatch twins slots 120/122/124/126/128/130 call this vt +0x3b8/+0x3c8/+0x3d8/+0x3e8/+0x3f8/+0x408 */
};
struct e_s84_ring36 { /* generic ring header used by 0x1408b8840 + peer queues */
    void* buf;               /* +0x00 */
    int32_t cap;             /* +0x08 */
    int32_t head;            /* +0x0c */
    int32_t count;           /* +0x10 (append counter; slot idx = ((head-1)+count)%cap) */
};
/* host ring field map (host = [this+0x10]) added by s84 slots 131-150:
   peer ring {+0x30 buf, +0x38 cap, +0x3c head, +0x40 count} (elem+4=id, elem+0xe0->+8=chain);
   registry ring {+0x6380 buf, +0x6388 cap, +0x638c head, +0x6390 count} (elem+0x98=id, binary-searched);
   tile grid {+0x64b8 array(0x270 stride), +0x64c0 cap, +0x64c4 head};
   octree {+0x63c8} insert / {+0x64d0} vehicle ctx;
   vehicle ring {+0x4cb0 buf, +0x4cb8 cap, +0x4cbc head, +0x4cc0 count} (elem+4=id, name @+0x58/+0x60);
   name ring {+0xbb4d0 buf, +0xbb4d8 cap, +0xbb4dc head, +0xbb4e0 count} (elem+0x18 name, +0x20 len);
   weather subobj {+0xbade8}; time dwords {+0xbaec0 ticks, +0xbaec4, +0xbaec8, +0xbaecc};
   tick scale {+0xbaeb8} (G slot138); host+0xbd8 subobject (slot150 thunk);
   host+0x62c0 / +0x62e0 rings (slot118 link: attach ctx / pending-link records);
   host+0x1f0 record36 queue (slots 119-130). */
/* --- session 85 (tile holder scans): appended to TYPES-E --- */
/* Holder-name match field pair (e_tile_holder_state extension, s85):
   the holder's name string lives at +0xd8 (buf) / +0xe0 (len) -- the
   same fields 57a3b0 matches against. Already in the s11 struct; this
   note records the 57a3b0 consumer (strcmp via 0x1409a1850 gated on
   len equality [holder+0xe0]==[name+8] @0x14057a5d0-ec) and the
   57a7a0 inverse gate ([holder+0xd8] byte0==0 @0x14057a9a0-a3). */
struct e_tile_entry_holder_scan_args {
    /* tile_entry_find_nearest_holder_by_name 0x14057a3b0 stack args */
    void* exclude_or_pick_ring; /* arg5: ptr-ring {buf@+0,cap@+8,off@+0xc,size@+0x10}
                                   of packed grid pairs (gx,gy) to skip; probed linearly */
    void** out_holder;          /* arg6: written only on improvement @0x14057a6a5 */
    float* out_dist2;           /* arg7: written only on hit @0x14057a772 */
    /* tile_entry_collect_holders_then_pick_random 0x14057a7a0 stack args */
    void* exclude_ring;         /* r9: same packed-pair ring shape, probed @0x14057aa40-60 */
    void** out_holder_b;        /* arg6: written on the random pick @0x14057ab19 */
    float* out_dist2_b;         /* arg7: written on pick @0x14057ab76 (dist2 vs world) */
};
/* --- session 86 (tile-grid gaps 578380/578e00/579060/579e60): appended to TYPES-E --- */
/* Holder TTL field (0x140579060 walk): holder+0xb8 int32 TTL/refresh=60
   set on radius refresh @0x1405792a0; decayed once per stamped call
   @0x1405793d2; holder+0x98 byte active flag (set 1 @0x1405792f1,
   cleared 0 @0x1405793f7 on expiry). Extends e_tile_holder_state
   (s11) -- recorded here, not redefined. */
/* Entry refresh ring (0x140579060): ptr ring at entry+0x40
   {array@+0x40, cap@+0x48, head@+0x4c, count@+0x50} of holder ptrs
   with grid ints at holder+0xc (gx) / holder+0x10 (gy) -- dedup
   compare @0x1405792dc-e4, swap-remove on expiry. Grow/shrink via
   0x1408e2260 max(2cap,0x20) / shrink-half @0x14057947c. */
/* Corridor-walk locals (0x140578380): two local rings
   [rsp+0x48] ptr-ring (nodes {holder@+0, pairq@+8} 0x10B) grow
   0x1408e2260 and [rsp+0x60] 12B ring {double@+0, int@+8} grow
   0x1408e5170; node insert payload {holder@+0, pairqword@+8} 0x10B
   alloc'd via 0x14095ca68 @0x14057889c/@0x1405789f2 -- same 16B
   node shape as insert twin 0x1408e2840 payload. Stack arg5 =
   &[rbp-8] shared ctx, arg6 = [rbp+0x300] from 584a80 caller. */

/* --- session 87 (578380 callees 577220/8e5cd0 + helper framing): appended to TYPES-E --- */
/* tile-container elem (0x140577220 container rcx; ring {buf@+0,cap@+8,
   head@+0xc,count@+0x10}, stride 0x28 via lea (i*5)<<3 @0x140577289):
   +0x08 mask dword gated (elem&mask)==mask @0x14057728d-95 and
   popcount(elem^mask bits within 32) == want r8d @0x1405772b0-cc;
   +0x21 refresh byte tested only when query pair [rsp+0xb4]>0x46
   (cmpb $0,[elem+0x21] @0x140577348; nonzero skips candidate);
   +0x24 weight dword summed for the weighted-random pick
   @0x1405773ed (sum>0xffff aliases via movzwl @0x14057741b -- grid
   counts make it safe in practice). Local result ring [rsp+0x30]
   {buf,cap@+0x38,head@+0x3c,count@+0x40} grow 0x1408e2260.
   want==2 (funnel B) vs 3 (funnel A) from 578380; pair/third arg
   semantics belong to 578380's caller context. */
/* best-direction helper 0x1405774b0 (496B self-.pdata, NOT claimed
   s87): rcx=pair {int x@+0,int y@+4}; returns eax dir idx 0..7 =
   argmax over 8 dirs of dot(normalize(pair), normalize(dir_vec))
   (dirs: idx0=(1,0)@0x1405775b2, idx1=(0,1)@0x140577573,
   idx2=(-1,0)@0x14057757c? table in dump; fallback (1,0) with
   movss 1.0 @0x140bb434c @0x140577537/607, best-init -1.0 movss
   @0x140bb50b0 @0x140577543; sqrt via 0x1409db3e4 log path when
   ucomiss/ja negative-sum @0x14057751d/5f1 -- recorded, helper body
   NOT claimed s87). Consumed by 577220 as bts flags @0x140577301-17. */
/* octree child node (0x1408e5cd0): 0x20B node {child0@+0,child1@+8,
   child2@+0x10,child3@+0x18} (4 qwords); leaf payload at [node+0x10]
   is the 16B holder node {holder@+0,pairq@+8} freed with edx=0x10
   @0x1408e5d01; node freed edx=8 (leaf path @0x1408e5d0e) / edx=1
   (prune path @0x1408e5dc5) -- size args recorded as dumped.
   Span halving (span-[bounds])/2 sar @0x1408e5d30-32 matches the
   span-0x80 walk in 578f80/578e00/8e2770. */

/* ---- s88 (worker-E): 5774b0 / 545250 / 493310 / 590ca0 ---- */
/* 0x1405774b0: pair {int32 x@+0, int32 y@+4} read as cvtsi2ss -- the
   r9 pair 578380 passes down ([rbp-0x60] in the caller, [rsp+0xa8] in
   577220). Direction table (dx,dy): 0=(0,1) 1=(1,1) 2=(1,0) 3=(1,-1)
   4=(0,-1) 5=(-1,-1) 6=(-1,0) 7=(-1,1); jump table VA 0x140577680
   (RVA dwords from imagebase). Fallbacks: input-zero -> (1.0f,0.0f)
   globals 0x140bb434c=1.0f; best-init -1.0f @0x140bb50b0. */
/* 0x140545250 ring_rdx: {void** buf@+0x00, cap@+0x08, head@+0x0c,
   count@+0x10}; outer elem rbp inner ring {buf@[+0x408],cap@[+0x410],
   head@[+0x414],count@[+0x418]}; trailer ring {buf@[+0x14e0],
   cap@[+0x14e8],head@[+0x14ec],count@[+0x14f0]} + stride dword
   [+0x147c]. vcall outputs: +0x50 obj {linkA@[+0x148], linkB@[+0x150]};
   +0x98 obj {ring@[+0xb8]{buf@+0x68,cap@+0x70,head@+0x74,count@+0x78}};
   +0xa0 obj ring {buf@[+0x148],cap@[+0x150],head@[+0x154],count@[+0x158]};
   +0x1c0 obj {chain@[+0x328]}; +0x1f0 obj {sub@[+0x410]}; detach targets
   {ptrA@[+0x2180], ptrB@[+0x2178], bytes[+0x262]/[+0x263], sub258@[+0x258]
   with zeroed qwords @+0x480/488/490/498/4a0/4a8/4b0/4b8 and dwords/bytes
   @+0x490/494/4a8/4ac/4c0/4c4}; backlink {prev@[+0x2188], ptr@[+0x410]}. */
/* 0x140493310 ring_rcx: {rec* buf@+0x00, cap@+0x08, seed@+0x10}; rec
   stride 0x68, summed dword rec+0x00 only. */
/* 0x140590ca0 subobject_rcx: {rec* buf@[+0x710], cap@[+0x718],
   head@[+0x71c], count@[+0x720]}; rec stride 0x28 {qword x@+0x00,
   qword y@+0x08, qword z@+0x10, float r@+0x1c, int32 type_idx@+0x24};
   resource_type lookup table base 0x140cefea4 (.data), stride 0x100
   indexed by (sign-extended type_idx << 8), dword -> double.
   lua_State_rdx (G lane): {top@[+0x10], base chain @[+0x20], gc@[+0x18]}. */

/* --- session 89 (worker-E): 544ab0 / 549c30 / 578380 mid-loop): appended to TYPES-E --- */
/* 0x140544ab0 vehicle_trailer_link_detach_and_clear(ctx_rcx, elem_rdx,
   ring_r8, stride_r9d): ring_r8 {void** buf@+0x00,cap@+0x08,head@+0x0c,
   count@+0x10} of trailer owners; match key = [owner+0x147c]==stride_r9d;
   inner ring at owner+0x14e0 {buf,cap@+0x14e8,head@+0x14ec,count@+0x14f0}
   of elem ptrs (erase elem by pointer equality, then pop-shrink/free).
   elem cleared fields: linkA@[+0x3b0] (nulled after 0x1401a6280),
   ptr@[+0x3b8]=0, dword@[+0x3c0]=-1, ptr@[+0x3c8]=0; type gate
   [elem+0x260]==0x63 (99) -> sub=[elem+0x210] reset {[-1]@+0xe8/of,
   [-1]@+0xec, byte0@+0x100, 0.0@+0x104 (double), 0@+0x10c, [-1]@+0xf0};
   tail callees on [elem+0x268]: 0x1401a70d0 mode 0 + jmp 0x1401a7600. */
/* 0x140549c30 vehicle_registry_remove_by_id(registry_rcx, id_edx,
   ctx_r8, ctx_r9): registry ring at registry+0x320
   {buf@[+0x320],cap@[+0x328],head@[+0x32c],count@[+0x330]} of vehicle
   ptrs {id@[+0x4], task_or_obj@[+0x18] (waited 0x14017d120, then
   vtbl[0](edx=1) + zeroed), object_ring@[+0x8] (walked by 0x140545250
   then rebuilt by 0x1404bfa60)}; erase = shift-left + pop-shrink/free
   (0x1408e2260 shrink when count<cap/2 && cap>0x20). */
/* 0x140578380 mid-loop locals (s89 addendum): direction index source
   [rsp+0x38] (low32 of the {double@+0,int@+8} saved pair -- actually
   grid-pair low dword) feeds T1 idx directly, T2 idx=signed-mod-8(idx+7),
   T3 idx=signed-mod-8(idx+1); funnel-B bit-hit overwrites [rsp+0x38]
   with the found bit idx @0x140578b7b (next-step direction). Probe
   pairs: pair0 [-0x48/-0x44], pair1 [-0x68/-0x64] (+[-0x70] echo),
   clamped keys [-0x50/-0x4c] / [-0x40/-0x3c]; skip-flag byte [rsp+0x78]
   (probe-A (idx+2)-bit in [holderA+8] -> 1 -> fail-drain); gates use
   [rsp+0x38] bits (idx+2) on probeA leaf, (idx+6) on probeB leaf.
   Drain counter r12d 0..9 @0x140578d02-09 then falls into the outer
   0x800 increment @0x140578d1f (does not exit). */

/* --- session 90 (worker-E): 1a6280/1a7600/1a5f50 enqueue clones + 544ea0 +
   545700 + 544260 + 543fc0 + 8ddee0 + 8deb70 + 4bfa60): appended to TYPES-E --- */
/* Deferred-event enqueue family (0x1401a6280/0x1401a7600/0x1401a5f50 E s90;
   7x 145B clones 1a5f50/1a6280/1a6420/1a6600/1a67f0/1a69e0/1a7600 + 168B
   1a70d0 mode sibling): alloc 0x10 (0x14095ca68), event record
   {vtbl@+0x00 (dead 0x140b560a8 store then derived-vt store), payload@+0x08}
   pushed into owner ring at owner+0x30 {buf@+0x00,cap@+0x08,head@+0x0c,
   count@+0x10} (grow 0x1408e2260 min-cap 0x20, slot=((head-1+count)%cap)).
   Derived vts (final lea): 1a6280->0x140b571e0, 1a7600->0x140af9f20,
   1a5f50->0x140b1e728, 1a6420->0x140b8bb88, 1a6600->0x140b63c38,
   1a67f0->0x140b03ba8, 1a69e0->0x140b8b4d0 (all .rdata string-adjacent,
   2 code slots only -- event class names A/B lane). Base vt 0x140b560a8
   slot0 0x1401a8ea0 (43B dtor, free 8) vs derived slot0 0x1401a8f40 (47B
   dtor, free 0x10) -- recorded. */
/* 0x140544ea0 vehicle_trailer_sibling_chain_detach(ctx_rcx, elem_rdx,
   host_r8): host ring at host+0x5c8 {buf@+0x5c8,cap@+0x5d0,head@+0x5d4,
   count@+0x5d8} of elem ptrs (erase elem by pointer eq, then pop-shrink);
   phase-2 tail identical to 544ab0 (linkA@+0x3b0 enqueued via 1a6280 then
   nulled, +0x3b8=0,+0x3c0=-1,+0x3c8=0, type99 sub@+0x210 reset +0xe8/-1,
   +0xec/-1, byte+0x100=0, dbl+0x104=0.0, +0x10c=0, +0xf0=-1; tail
   1a70d0 mode0 on [+0x268] then jmp 1a7600). */
/* 0x140545700 vehicle_body_full_teardown_sweep(arg_rcx, entry_rdx,
   ctx_r8, ctx_r9): entry fields {sub@+0x90 {p0@[+0x0],p10@[+0x10],
   body@[+0x18] {links@+0x248/+0x250/+0x258, trailer@+0x3b0/+0x3b8/+0x3c0/
   +0x3c8, link@+0x3d8 {+0xc4=1,+0x38,+0x40,+0xc8,-1,+0xcc/-1}}, next@+0x8
   {linkA@+0x238, linkB@+0x240, ptr@+0x248}}, ring20@+0x118->{buf@+0x40,
   cap@+0x48,head@+0x4c,count@+0x50} 0x20B recs {obj@+0x18->{+0x28}}, ring8
   @+0x5c8 {buf,cap@+0x5d0,head@+0x5d4,count@+0x5d8} drained via 544ea0};
   arg5 byte [rsp+0x60] gates phases (never written in body). */
/* 0x140544260 clear_body_link_ring_and_pose_link(ctx_rcx, body_rdx): body
   {linkA@+0x238 (enqueue 1a6280+null), linkB@+0x240 {type@+0x28c (6-gate),
   sub@+0x258 {float@+0x3f4, dword@+0x448=0, byte@+0x44c=0}, +0x2150=0}}.
   0x140543fc0 clear_vehicle_link_holder_1e0(ctx_rcx, body_rdx): body
   {holder@+0x1e0 (vcall *0xa0), link@+0x1d8 (enqueue 1a6420+null)}. */
/* 0x1408ddee0 sized_body_holder_free(holder_rcx) -> holder (dangling):
   holder {p8@+8 (8df050+delete 0x408), p18@+0x18 (slot0 edx=1), p20@+0x20
   +cnt@+0x28 (free iff cnt!=0), p58@+0x58{+0x60}, p68@+0x68{+0x70}};
   self delete size 0x98. 0x1408deb70 release_entry_subobject_buffers(
   entry_rcx): entry {vt0@+0x0, p8@+8, p10@+0x10, p18@+0x18 (slot0 edx=1
   destroys), p20@+0x20 (8eafa0+del8), p28@+0x28 (8eb170+del8), p30@+0x30
   (30e130+del8)} all zeroed. */
/* 0x1404bfa60 vehicle_object_ring_rebuild(ring_rcx, ctx_rdx, ctx_r8,
   ctx_r9 + stack slots): ring {buf@+0,cap@+8,head@+0xc,count@+0x10} of
   elems {iring@+0x408 {buf,cap@+0x410,head@+0x414,count@+0x418} -- vcall
   *0x2d0 phase A; gated *0x300/*0x2f8 phases A2/A2r (flag word
   [[elem2+0x58]+0x2b8]&0x40)}; ring2 @+0x50 {buf@+0x50,cap@+0x58,head@+0x5c,
   count@+0x60} of 0x30B records {pairA@+0x0 dbl/+0x8 dword, pairB@+0xc/
   +0x14, outA@+0x18, outB@+0x20, key@+0x28} resolved via 4aca40 + linked
   via 4c4cd0; free slot @+0xc8 {buf@+0xc8,count@+0xd0,zero@+0xd4};
   aux dword @+0x178. Stack-arg slots read at body [rsp+0xd8..0x118]
   (549c30 passes &[reg+0x28]/[+0x40]/[+0x58] + 3 caller-stack qwords). */

/* 0x140458f00 clear_body_holder328_links_and_type_fields(body_rcx,
   ctx_rdx) s91: body {holder@+0x328 {head@+0 {link60@+0x60, link68@+0x68,
   ring20@+0x40 {buf,cap@+0x48,head@+0x4c,count@+0x50}}, refcnt@+8}
   (holder 0x10B alloc, head 0x70B), typeobj@+0x58 {type@+0x2cd4},
   ev2@+0x2f8 (type2->1a6280), ev3@+0x300 (types 0/1/3 unguarded,
   5 guarded ->1a67f0), ev4@+0x308 (type4->1a69e0), ev6@+0x310
   (type6->1a6420)}; link targets {+0x490=0,+0x4c8=0} + vcall *0x3c8.
   Global gate byte 0x140cef64f (checked @0x140459087). */
/* 0x1401a6420/6600/67f0/69e0 enqueue_physics_link_event_d/e/f/g s91:
   145B clones of 1a6280 (ring @scene+0x30, alloc 0x10, payload @+8);
   derived vts 0x140b8bb88 (1a6420), 0x140b63c38 (1a6600),
   0x140b03ba8 (1a67f0), 0x140b8b4d0 (1a69e0); base dead-store vt
   0x140b560a8 in all. Family complete s91 (7 clones + 1a70d0). */
/* 0x1404c4cd0 vehicle_object_link_resolve(ring_rcx, idx_edx,
   point_r8, key_r9d) s91: ring {buf@+0,cap@+8,head@+0xc,count@+0x10};
   elem {sub@+0x3a8 (cell-lookup tree arg), origin@+0x3b0};
   point {x@+0 dword, y@+4 dword, z@+8 int (also hi/lo of pair qword
   copied to [rsp+0x30])}; node {origin@+0x18/+0x1c/+0x20, matrix
   rows i32 @+0x30..0x50}; octree_cell_lookup 0x1408e15a0 (B/J) with
   flags [rsp+0x40..0x48] = sign? -256:0, span [rsp+0x20]=0x100;
   candidate {key@+0x34, out@+0x20/+0x24/+0x28, sub@+0x10}. */
/* 0x1404c01a0 clear_vehicle_object_ring_and_buffers(ring_rcx,
   ctx_rdx) s91: owner {ring@+0 {buf,cap@+8,head+cnt qword@+0xc,
   count@+0x10}, ring2@+0x50 {buf@+0x50,cap@+0x58,headcnt@+0x5c},
   sub@+0x2b0 (8bb990 clear), p2d8@+0x2d8, d2e0@+0x2e0}; elems 0x14f8B
   (49bb80 reset + 4bce00 destroy + sized_delete). */
/* 0x1404c6290 remove_ring_elems_by_inner_ref(outer_rcx, inner_rdx)
   s91: outer elems {iring@+0x408}; inner holds &vcall*0x158(elem2)
   +0x9b0 addresses; erase-by-address (shift/pop/shrink). Sole
   caller 4bfa60 @0x1404bfbbf. */
/* 0x1404c5b70 vehicle_object_ring_unlink(ring_rcx(rcx->r8), ctx(rdx
   ->r13), ring2(r8->rbp), ring3(r9->r14), stack20([rsp+0x80]->r12),
   stack28([rsp+0x88]->r15)) s91: 5 vcall legs per elem2
   (*0x88->ring2 erase via 1a7810+3d3ab0; *0x130 type3/2gate ->
   ring3 erase; *0xf8 chain ->0x300 ->stack20(r12) erase via
   1a7810+3dda00; *0x1a8 ->0x4a0/0x4a8 1a6280+nulls ->stack28(r15)
   erase; *0x170 ->0xa98/0xaa0 1a7810 x2 + 3b7fc0) + trailer ring
   @elem+0x1320 {buf,cap@+0x1328,head@+0x132c,count@+0x1330}
   slot8 enqueue 1a6280 (gate 0x140cef64f) + null. Sole caller
   4bfa60 @0x1404bfbaf. */
/* 0x140557520 vehicle_registry_remove_one_by_id_via_save(reg_rcx,
   ctx_rdx(r12), ...) s91: registry {ring@+8 {buf,cap@+8,head@+0xc?
   (head@+0x14 on rcx home), count@+0x10(=reg+0x18 rcx home)}} of
   0xc8B recs {ids@+0 {buf,cap@+8,head@+0xc,count@+0x10}, id4@+0xc4?...
   rec+0xc4 compared vs arg6+8; subcnt@+0x10}; arg6(r15=[rbp+0x60])
   {id@+4, key@+8, ctx@+0xe0 (gate for 549c30)}; save-name from
   4c9060/4c8b50/4c8d00 423B clones + ".bin" (0x140b93020) via
   1f37a0 deletes x4; vcall *0x18 on registry this @0x1405577b7.
   Sole caller B 5ddc50 @0x1405e17cf. */

/* ---- s92 additions: 1a7810 event (0x18B alloc {vt@0, payload@8, zero@0x10});
   3dda00 partner/part field-clear offsets (partner=[part+0x300]);
   4c9060-family storm_str16 temp layout (rbp-relative) ---- */
struct pw_e_link_event_h { /* alloc'd by 0x1401a7810 (0x18B) */
  void *vt;          /* +0x00 final 0x140aef448 (dead-store base 0x140b560a8 first) */
  void *payload;     /* +0x08 = rdx arg */
  void *field_10;    /* +0x10 = 0 (extra vs 145B clones) */
};
struct pw_e_partner_link_fields { /* partner/part shared clear offsets (3dda00) */
  /* +0x1d0 qword=0 both; +0x2f0 ptr->obj with [+0x70]=0; +0x300 partner-ptr=0 (self);
     +0x308 link=0 (enqueue-then-null via 1a6280); +0x348 byte=0; +0x3a0 byte=0;
     +0x3f8 dword=0; +0x4d0..0x548 qwords=0 (16x); +0x550 dword=0;
     part+0x590 = init src for 290c10; part+0x1f0 = init dst */
  uint8_t _pad[0x1d0];
  void *f_1d0;
};
struct pw_e_savepath_temps { /* 4c9060-family locals (rbp-relative storm_str16) */
  /* flag dword @rbp-0x29 (=1 armed before frees);
     strA @rbp-0x11 {buf@-0x11, len@-0x9, cap@-0x29-overlap}; strB @rbp-0x21 {buf@-0x21,len@-0x19};
     strC @rbp-0x01 {buf@-0x01,len@+0x07}; fmtOut str16 @rbp+0x1f; tmp @rbp+0x0f; tmp2 @rbp+0x2f.
     Path = "working" + seg2 + "%u"(id) + suffix (see SYMBOLS-E s92 lines). */
  uint8_t _pad[0x10];
};

/* ---- s93 additions: partner-clear family field maps (3d3ab0 v2 / 3b7fc0 twin /
   290c10 presence-query reset) ---- */
/* 0x1403d3ab0 clear_linked_partner_pair_fields_v2(part_rcx, ctx_rdx) s93:
   part {link950@+0x950 (bidirectional, nulled both ways at tail),
   ev958@+0x958 (1a6420), ev960@+0x960 (1a6280), ev968@+0x968 (1a69e0),
   ev9b0@+0x9b0 (1a67f0), ring998@+0x998 {buf,cap@+0x9a0,head@+0x9a4,
   count@+0x9a8} 8B ptrs keyed by [elem+0x950]==part, def@+0x58 (type int
   [+0xe7c] 0..9 switch), byte970@+0x970, f228@+0x228, f280@+0x280 dword,
   blk358@+0x358..0x3d0 qwords x15 + dword@+0x3d8, sub648@+0x648 (2ec300),
   p8b8@+0x8b8 {+0x38 gated-null}, f938@+0x938 (case7/8+case1-type4),
   qry_a18@+0xa18 (290c10 src), qry_a38@+0xa38 (290c10 dst)};
   linked=[part+0x950] mirrors same offsets for 950/958/960/968/9b0/938/228/
   280/358..3d8/648/970/8b8. Case map (def+0xe7c): 0->ev960(1a6280),
   1/3/4/9->ev958(1a6420)(+938 if type==4 re-read), 2->ev968
   (1a69e0), 5->ev9b0(1a67f0)+ring-erase self, 6->full ring drain,
   7/8->ev960(1a6280)+f938. Post-init type==6 full drain repeats. */
/* 0x1403b7fc0 clear_linked_partner_pair_fields_twin(part_rcx) s93:
   part {word_aa8@+0xaa8 (cleared pre-gate), partnerA@+0xa98, partnerB@+0xaa0,
   byte_c8@+0x3c8, qblk_2f0@+0x2f0..0x368 x16 + dword@+0x370,
   sub638@+0x638 (2ec300), buf8d0@+0x8d0 {buf,count@+0x8d8, +0x8e0/8/ f0
   qwords, dword@+0x8f8}, byte_cd8@+0xcd8, subce0@+0xce0 (2ec300),
   subf00@+0xf00 (2ec300), buf1120@+0x1120 {buf,count@+0x1128,
   +0x1130/38/40, dword@+0x1148}, buf1150@+0x1150 {buf,count@+0x1158,
   +0x1160/68/70, dword@+0x1178}, qblk1180@+0x1180..0x11f8 x16 +
   dword@+0x1200, qblk1204@+0x1204..0x127c x16 + dword@+0x1284,
   dword_9a0@+0x9a0, q_1d8@+0x1d8, q_220@+0x220, dword_940@+0x940,
   dword_978@+0x978 (phaseB only), dword_9d8@+0x9d8 (phaseB only)};
   partner objects mirror all above offsets (A phase writes +0x97c x2
   duplicate; B phase writes +0x978/+0x97c once each -- recorded asymmetry);
   backlinks [partner+0xa98]/[partner+0xaa0] nulled iff == part. Sole caller
   4c5b70 LEG5; rdx unused. */
/* 0x140290c10 presence_query_init_or_reset(dst_rcx, src_rdx, fA_xmm2, fB_xmm3,
   flag_stack) s93: dst {child pairs @+0x00/+0x08,+0x10/+0x18,+0x20/+0x28,
   +0x30/+0x38,+0x40/+0x48,+0x50/+0x58 (28fd10 reset), src@+0x60 (28b2e0 mgr),
   cont@+0x68 {buckets@+0x20,cap@+0x28,count@+0x2c,byte@+0x1c,f@+0x10/
   +0x14/+0x18}, mode@+0x70 (3 if flag!=0 / 1 if flag==0), flag74@+0x74=1,
   srcCopy@+0x78..0x88 (3 qwords from src), fA@+0x90, fB@+0x94};
   flag!=0: elem64=cont.buckets[idx*96+0x40]->spawn->[dst+0x40]/[+0x48];
   flag==0: elem64=cont.buckets[idx*96+0x10]->spawn->[dst+0]/[+8]. E callers
   (3dda00/3d3ab0) pass flag=0. 28b2e0 name CONFLICTED (F audio_positional_
   channel_create) -- body reused as query spawn here; A/B/F adjudicate. */
/* 0x14028fd10 presence_query_reset_children(dst_rcx) s93: six (holder,owned)
   pairs (+0x00,+0x08),(+0x20,+0x28),(+0x40,+0x48),(+0x10,+0x18),(+0x30,+0x38),
   (+0x50,+0x58): if owned!=0 vcall slot0(owned, holder?*holder:0) +
   8ec420(&holder,0) + owned=0; tail dword [+0x70]=0. */
/* 0x14017c450 pw_str_format_unsigned(out_rcx, val_edx, fmt_r8) s93:
   out = storm_str16 {buf@+0,len@+8,cap@+0xc} (shares pw_str16 layout);
   body zeroes [out]/[out+8], pw_str_reset_empty(out), then
   pw_str_append_formatted(out,val,fmt,stackmode=1) 0x14017c2c0; rax=out.
   E sites: "%u" 0x140b915f8 (save paths). */

/* ---- s94 additions: 17c2c0 append-formatted (dead mode arg) / 290e40 mode4 +
   290f90 gap dispatcher / 54a930 select-unlink (6 fragments, ONE fn) /
   1a7f20 poll-float enqueue ---- */
/* 0x14017c2c0 pw_str_append_formatted(out_rcx, val_edx, fmt_r8,
   mode_stack_arg_IGNORED) s94: out storm_str16 {buf@+0,len@+8,cap@+0xc};
   stack buf@rsp+0x20[64? snprintf 0x1400923b0]; strlen->len+1 reserve
   0x14017ca10; memcpy n=len+1 0x1409a1120; cookie. Mode byte passed by
   17c450 (0->1 flip) is NEVER READ -- dead arg recorded. Census E8 x179. */
/* 0x140290e40 presence_query_init_or_reset_mode4(dst_rcx, src_rdx,
   fA_xmm2, fB_xmm3) s94: dst {mode@+0x70=1, flag74@+0x74=4, fA@+0x90,
   fB@+0x94, srcCopy@+0x78..88, cont@+0x68, mgr@+0x60, holder pair @+0x00};
   elem64 offset +0x10 (flag==0 leg of 290c10 only); spawn 28b2e0 ->
   [dst+0]/[dst+8]. No stack flag. Census E8 x37 + gap E9. */
/* 0x140290f90 presence_query_init_or_reset_dispatch(dst_rcx, flag_dl,
   src_r8, fB_stack28) s94 [NO-.pdata, validator may reject]: dl!=0 &&
   mode[+0x70] in {0,3} -> tail-jmp 290e40 (xmm2=xmm3, xmm3=[rsp+0x28]);
   dl==0 && mode in {1,2} -> [+0x70] = ([+0x74]-4<=1 ? 3 : 0). Callers x2 in
   B 3f1fa0 water tick. */
/* 0x14054a930 vehicle_object_ring_unlink_via_select(list_rcx, ctx_rdx,
   key_r8d, obj_r9) s94 [945B, 6 .pdata fragments 54a930..54ace1, CORRECTS s93
   fragment row 54a9cc]: list {buf@+0x320, cap@+0x328, head@+0x32c,
   count@+0x330} recs {key@+4, sub@+8}; rbx=4be090([rec+8], r9);
   LEG-A slot*0x88 && [obj+0x950]!=0: 2x 1a7810([[obj+0x28]+0x718] chains) +
   3d3ab0(obj,ctx) + 2 ring scans (flag=any [elem+0x950]!=0 over
   [rbx+0x28]/[obj+0x950] rings @+0x408) -> 1a7f20(ctx,[ring+0x718],
   f=[ring+0x72c]) gated flag==0 && [ring+0x1478]==0;
   LEG-B slot*0xf8 && [obj+0x300]!=0: 2x 1a7810 -> tail-jmp 3dda00(obj,ctx);
   LEG-C slot*0x1a8 && [obj+0x4a0]!=0: 2x 1a7810 + [obj+0x4a8]->1a6280 +
   nulls {+0x4a8,+0x4a0} self+partner. Zero const rdi (xor @54a93f) is the
   null compared/stored throughout. Census E8 x4 (54e930 x3, 85f6a0 x1). */
/* 0x1401a7f20 enqueue_physics_link_event_poll_float(scene_rcx, obj_rdx,
   poll_xmm2) s94: obj {f@+8=xmm2, recip@+0xc = xmm2>0 ? 1.0f/xmm2 : 0};
   alloc 0x10 vt final 0x140b5feb8 (slot0 0x1401a8f40, slot1 0x1401a1d60);
   ring @scene+0x30. 9th family member. Census E8 x21. */

/* s95 NO-.pdata slot0 run (225ae0..226510): shared exchange shape
   (stream {cursor@+0x08, remaining@+0x10, mode@+0x14: 0=read else write},
   per-field remaining>=size guards; obj @rcx). All entries verified
   bodies in e95_run.txt; alloc = field-end in every case.
   set_vehicle_tooltip (0x28, wire 0x96): i32@+0x10, str16@+0x18
     {buf,len@+0x20,cap@+0x24} via tail-jmp 0x1401889c0.
   set_vehicle_team (0x18, wire 0x98): i32@+0x10, i32@+0x14 (read 0-default).
   spawn_projectile (0x50, wire 0x9d; SHARED s2c+c2s): i32,i32,24B@+0x18,
     12B@+0x30,12B@+0x3c,i32@+0x48,i32@+0x4c.
   detonate_bomb (0x18, wire 0x9b): i32@+0x10, u16@+0x14 (>=2 guard).
   pfx_play_once (0x38, wire 0xa4): i32,24B@+0x18,i32@+0x30,i32@+0x34.
   vehicle_weapon_detonate (0x28, wire 0xa6; SHARED +2 c2s requests):
     5x i32 @+0x10..+0x20.
   Next body 226510 = sync_creature_state slot0 (F, not claimed s95). */

/* ---- s96 additions: NO-.pdata slot0 run 226510..228b30 (closes the s95
   "decode 226510-side neighbours" follow-up; run ends at factory 228c00) ---- */
/* Shared exchange shape for the whole run (stream {cursor@+0x08,
   remaining@+0x10, mode@+0x14: 0=read else write}; per-field
   remaining>=size guards; short stream skips remaining fields; sync-mode
   (read) legs interleave the mirror write legs inline in every body --
   unlike s95's mode-split bodies). E s48 maker alloc = field-end in
   every case (verified s96, see PROGRESS); trailing pad bytes where
   noted are zero-init only.
   sync_creature_state (alloc 0x48 wire 0xab): i32x3, 24B@+0x20, i32x4
     @+0x38..+0x44. Last field tests remaining BEFORE mode dispatch.
   play_creature_sfx (0x18, 0xac): i32, byte@+0x14, byte@+0x15.
   set_input_buttons (0x28, 0xa7): u16, qword@+0x18, qword@+0x20
     (+0x12..+0x17 pad).
   set_input_axis (0x18, 0xa8; F entry row session99 PRESERVED, E framing
     only): u16, byte@+0x12, i32@+0x14 (remaining-before-mode quirk).
   set_input_move (0x28, 0xa9): u16, qword@+0x14, qword@+0x1c (field end
     0x24, alloc 0x28 tail pad).
   sync_tree_velocity (0x20, 0xae; SHARED x3 +c2s detach_from_ladder /
     set_fishing_state-request): i32, 12B@+0x14.
   update_drill_rod_constraints (0x98 s48 / 0x28 F-host maker, 0xb0):
     i32@+0x10 then tail-jmp 0x14021b7f0(stream, obj+0x18) -- inline
     fields end +0x14; remainder owned by 21b7f0 (NOT claimed s96).
   component_drill_rod_constraint (0x30, 0xb1): i32x4, 12B@+0x20,
     bool@+0x2c sete-normalized both directions.
   snap_rope (0x30, 0xb8): u16, i32x5 @+0x14..+0x24, bool@+0x28 sete.
   sync_rope (0x40, 0xba): 11x i32 @+0x10..+0x38 (last remaining-first).
   create_rope (0x40, 0xb9): 11x i32 @+0x10..+0x38, boolx4 @+0x3c..+0x3f
     sete (last bool precomputes flag then shared tail).
   destroy_rope (0x40, 0xbb): 10x i32 @+0x10..+0x34, bool@+0x38 sete
     (ends +0x39, 3B pad).
   create_net (0x60, 0xbc; SHARED +net_release 0xbf): 20x i32
     @+0x10..+0x5c (last remaining-first).
   sync_net (0x70, 0xbd; SHARED +sync_sail 0xc1): 24x i32 @+0x10..+0x6c.
   net_capture (0x90, 0xbe): 20x i32 @+0x10..+0x5c, qword@+0x60,
     36B@+0x6c (>=0x24 guard: movups x2 + dword@+0x8c).
   create_sail (0x68, 0xc0): 21x i32 @+0x10..+0x60 (last
     remaining-first; field end 0x64, alloc tail 4B). MULTI-SLOT
     vtable (vt+8 is a .rdata COL ptr, vt+0x10 code ptr).
   hook_fish (0x68, 0xb4): 5x i32 @+0x10..+0x20 (last remaining-first),
     then tail-jmp 0x140188b50(stream, obj+0x24) = generic 64B block
     exchange (remaining>=0x40; sibling 0x140188bb0 = 128B variant).
     Field end 0x64 within alloc 0x68.
   set_fishing_state (0x28, 0xb5; SHARED +c2s spawn_drill_rod_storage):
     i32, i32, 12B@+0x18 (ends 0x24, tail pad).
   generate_fish (0x30, 0xc3): u16, i32x5 @+0x14..+0x24, i32@+0x28 with
     xor-default-0 read leg (short stream zeroes field).
   set_character_orientation_target (0x20, 0xc4): i32, qword@+0x14,
     bool@+0x1c sete.
   Run terminus: factory 0x140228c00 (E s47 network_event_ring_serialize,
   .pdata 0x140228c00..0x14022b6d4) -- the NO-.pdata slot0 run is now
   CLOSED end-to-end (225ae0..228b30 bodies all framed; 226510+ claimed
   s96 except F-owned 226820 entry preserved). */
/* ---- session 97 (E): generic stream block-copy family + transform codec ---- */
   Stream ctx shared by 0x140188b50 / 0x140188bb0 / 0x14021b7f0 (F/G names for
   0x1401889c0-family; E adds the two block copies + codec framing):
     +0x08 void* cursor (advance-on-consume);
     +0x10 int32_t remaining;
     +0x14 uint8_t mode (0=read, 1=write, other=codec-specific fallback).
   0x140188b50 net_stream_block_copy_40(stream, buf64): remaining>=0x40 gate
     (cmpl $0x40 @0x140188b50), read/write 4x movups @+0x00/0x10/0x20/0x30,
     cursor+=0x40, remaining-=0x40. NO-.pdata; int3 pad before/after.
   0x140188bb0 stream_matrix_copy_80 (F s114 / H s90 name preserved; E s97
     framing only): remaining>=0x80 gate, 8x movups @+0x00..0x70, cursor
     advance via subq $-0x80 (@0x140188c05/c4d quirk), remaining-=0x80.
     NO-.pdata; int3 pad after (0x140188c57-5f to 188c60).
   0x14021b7f0 network_transform_block_stream_codec_3d5(stream, out):
     out is a 0x78B block (12 doubles): lanes written [0x00..0x58] step 8
     EXCEPT +0x18/+0x38 never stored, plus tail [0x60][0x68][0x70] (the
     read triple). Lanes [+0x60..0x78] are also READ in write mode as the
     source triple (movsd @0x14021b845/84e/854) BEFORE the exchange legs.
     Local frame: 16B seed at rbp-0x29 = global 0x140bb5d90 {0,0,0,1}
     (pefile-verified s97: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 80 3f);
     12B vec at rbp-0x19 zeroed. Wire per call: mode0 read 0x18B (3 doubles:
     movups+moved qword @0x14021b884-8a6 into vec) then 0x10B (movups into
     mat[0..1] @0x14021b8f3-908); mode1 write 0x18B (3 movsd @0x14021b8c7-d4)
     then 0x10B (movups of seed/recomposed mat @0x14021b917). Both legs
     gated remaining>=size (0x18 cmp @0x14021b87f/c2, 0x10 cmp @0x14021b8ee/90e);
     short-stream READ still normalizes (0x140175500 x3, step 0xc) + rebuilds
     (0x14017acd0, 1.0f dwords @0x14021b966/971/978) + stores 9 lanes.
/* s98: 21b7f0 callees + 188c60 framing (E claims shapes only; canonical names F/H/J/K). */
struct e_transform_block_78 {
    /* 0x78B block exchanged by network_transform_block_stream_codec_3d5 0x14021b7f0 (E s97).
       Layout here adds the s98 callee resolution. Write mode reads the tail triple
       as the INPUT rotation (9 doubles @+0x00..+0x58 = matrix) and 188-family
       16B seed; read mode overwrites [0..0x58] from the rebuilt frame. */
    double rot9[9];      /* +0x00..+0x48: 9 doubles written (lanes +0x00/08/10/20/28/30/40/48/50); +0x18/+0x38 gap lanes NEVER stored by codec */
    double tail3[3];     /* +0x60/+0x68/+0x70: stored from vec lanes (merge @0x14021b931); read back as write-mode source @0x14021b845-854 */
    /* total 0x78 */
};
struct e_quat_f { float x, y, z, w; }; /* 16B: 8f2da0 output / 17acd0 input (frame-local seed in 21b7f0) */
/* 0x1408f2da0 matrix3x3_double_to_quaternion_f(out_quat_f* rcx, mat9_double* rdx):
   dominant-axis branch (si 0/1/2) picks the largest diagonal lane; scale = 0.25/sqrt(|dom|+1);
   writes {sqrt-term, diff*scale, diff*scale, diff*scale} permuted per branch. No null tests. */
/* 0x14017acd0 quaternion_to_matrix3x3_f(quat_f* rcx, out_float* rdx):
   classic quat->mat3, 9 float stores @rdx+0x00..0x20; twin @0x14017ae10 permutes store order. */
/* 0x140175500 vec3_zero_12b_f(out_rcx): zeroes 12B (8B+4B), returns rcx. NOT a normalize
   (CORRECTS s97's "row normalizer" framing of the 21b7f0 3x loop). */
/* 0x140188c60 stream_read_two_vec3f_to_doubles(stream_rcx{k_stream_desc}, out6_rdx):
   mode0 = 2x (12B f32 vec3 -> 3 doubles), mode1 = reverse (cvtpd2ps). .pdata 26B thunk header;
   body 0x140188c60..0x140188e0c. Mesh caller 2cd680 @0x1402cdada fills rec+0x40 box. */
/* ---- session 99 (E): 0x14017ae10 4x4 quat->mat sibling + vec3 leaf run ---- */
/* 0x14017ae10 quaternion_to_matrix4x4_f(quat_f* rcx, out_float* rdx):
   Same lane math as 0x14017acd0 (quaternion_to_matrix3x3_f), different store
   stride. Stores lanes at +0x00/+0x04/+0x08, +0x10/+0x14/+0x18, +0x20/+0x24/+0x28
   (36B span); +0x0c/+0x1c/+0x2c are NOT written. Callers prime those gap lanes
   before the call (lua_matrix_lerp 0x1401e7ec0 basis rows @globals 0x140bb54d0/
   0x140bb5520/0x140bb5830/0x140bb5d90; 0x1406d1030 1.0f stamps @+0x0c/+0x1c/+0x2c),
   so the callee writes ONLY the 3x3 core of a 4x4 row-major matrix. The
   contiguous 3x3 writer is 0x14017acd0 (E s98). Do NOT merge the two: they
   differ beyond instruction scheduling -- 17ae10 skips every fourth lane. */
/* NO-.pdata vec3 leaf run 0x1401754c0..0x140175680 (all containing()==None,
   prev .pdata 0x1401752b0, next 0x140175690; dump e99_175xxx_run.txt).
   Every leaf returns rcx, touches exactly 12B (lanes @+0/+4/+8) except the
   two 8B vec2 leaves (1754c0/1754e0 write only @+0/+4). SIGHTED s99, NO
   competing E entry rows -- the F/H/J vec3 family (175500 already canonical
   rows in SYMBOLS-F/H/J) owns this region; census/geometry below is recorded
   so nobody re-traces or renames.
   1754c0 vec3_from_vec2_scaled (8B): out[0..1]=src0..1 * (*r8) @0x1401754cb/d0,
     scale loaded from ([r8]) @0x1401754c0; E8 x2.
   1754e0 vec3_from_vec2_divided (8B): out[0..1]=src0..1 / (*r8) @0x1401754ec/f1,
     divisor from ([r8]+0x00/+0x08 read-modify?) -- dump @0x1401754ec divss (%r8),xmm0 / @f1 divss 8(%r8),xmm1: divisor lanes are two dwords of r8's pointee, NOT one scalar (*) -- recorded as dumped; E8 x2.
   175500 vec3_zero_12b_f (SIGHTED s98, F/H/J rows stand): zeroes @+0/+4/+8; E8 x544.
   175510 vec3_set_from_xmm (12B): out=xmm1/xmm2/xmm3 @0x140175510/517/51c; E8 x2197 (hottest leaf in run).
   175530 vec3_copy_from_ptr (12B): dword z3 copy [rdx]->[rcx] @+0/+4/+8 @0x140175530-53d; E8 x329.
   175550 vec3_add_inplace (12B): out+=src[rdx] lane-wise @0x140175557/564/573; E8 x4.
   175580 (sighted, not claimed): mul-shaped sibling out*=src? @0x140175587/594/5a3 mulss lane-wise -- dump only.
   1755b0 (sighted): second mul-shaped sibling (mulss with operand-order swap @0x1401755c4) -- dump only.
   1755e0 (sighted): divss sibling out/=src lane-wise @0x1401755e7/f4/602 -- dump only.
   175610 (sighted): swap-to-rdx 8B leaf (*rdx=x, [rdx+4]=z) -- note +8 lane lands at [rdx+4], NOT [rdx+8] (packed-pair shape; dump @0x140175614-17). Do not assume 12B.
   175620 (sighted): vec3_length_f (sqrtss lane @0x140175645/64a/d-f, slow leg tail-jmp 0x1409db3e4 @0x140175659) -- returns xmm0, NOT rcx.
   175660 (sighted): vec3_len2_f (x*x+y*y+z*z, ret xmm0) @0x14017566e-67e.
   Region ends at 0x140175690 (.pdata). */
/* --- session 100 addendum: 17axxx matrix-neighbour run ---
   All entries .pdata-self verified e100_scan.py (containing()==self).
   Integer kernels read 9 int32 lanes @rcx/r8, write 9 int32 lanes @rdx.
   Float kernels: rcx = float quat {x,y,z,w}@+0/+4/+8/+0xc.
   e_quat_f already in TYPES-E (s98). No new struct needed; stance notes:
   - int_mat3x3_mul_vec3 (17aad0): out3 lanes only, rax=rdx.
   - int_mat3x3_mul_mat3x3 (17ab40): out9 lanes, rax=out, B tick path.
   - quaternion_to_matrix3x3_d (17af50): 9 doubles @+0/8/10/20/28/30/40/48/50,
     gaps +0x18/+0x38 caller/w-lane owned (same stance as 21b7f0 + s99 17ae10).
   - quaternion_slerp_f (17b0c0) + FRAGMENT 17b18b..17b1f0 (E8x0, fallthrough
     continuation -- do not claim as entry); globals 0x140bb434c=1.0f,
     0x140bb6380=-0.0 signmask, 0x140bb3d18=1e-4f (pefile-verified s100).
   - quaternion_slerp_to_matrix4x4 (6d1030): composes 8f2b90 x2 + 17b0c0 +
     17ae10; caller owns w-lanes +0x0c/+0x1c/+0x2c. */
/* --- session 101 addendum: slerp tail + blob-ptr-len family + 178570 + 4749f2 host ---
   All entries .pdata-self verified e101_scan.py (containing()==self) unless noted.
   Float globals pefile-verified s101: 0x140bb434c=1.0f, 0x140bb413c=0.5f,
   0x140bb403c=0.25f, 0x140bb6380=-0.0 signmask, 0x140bb3d18=1e-4f.
   - quaternion_slerp_f (17b0c0) CONTINUATION: fragment 17b18b..17b1f0 (sin/cos
     leg: calls 0x1409d71ec @0x14017b19e / 0x1409dac20 x3 @0x14017b1a6/b7/cd,
     divss by sin(theta) @0x14017b1c5/de) + tail 17b1f0..17b289 (153B .pdata
     self, E8/E9/qword ALL 0 -- NOT callable; reached only by fallthrough
     from 17b18b and jbe @0x14017b189. Stores lerp quat to [rdi]=out_r9
     @0x14017b226/252/260/279, restores xmm8-xmm14 + rbx/rdi, ret @0x14017b288.
     Do NOT claim 17b18b or 17b1f0 as entries. Both are fragments of the ONE
     slerp; the s101-proven branch target @0x14017b189 lands at 17b1f0.)
   - NO-.pdata tiny-leaf run 0x14017b290..0x14017b32f (sighted in e101_17b1f0.txt
     dump tail; containing()==None): 17b290 *(int*)rcx=edx ret; 17b2a0
     *(int*)rcx=0 ret; 17b2b0 bit-test seta; 17b2d0 bit-set/clear; 17b300
     qword bit-test seta; 17b320 {ptr,len}=pair store. All E8/E9 x0 expected
     (unwind-less thunks target 17b330/17b520 instead). Sighted only -- NOT
     claimed; A/B to census if wanted.
   - blob_ptr_len_clear (17b330): struct pw_f_blob_ptr_len {void *ptr@+0;
     uint32_t len@+8} (F layout adopted). if len==0 ret; if ptr call
     0x1409b6ac0; zero {ptr,len}. E8 x24 + E9 x717 (unwind-less thunk block
     0x1409e1ca3..0x140a92a1b, .pdata-less CRT/static-dtor thunks).
   - blob_ptr_len_realloc_to_len (17b360, CONFLICTED D/F/I -- E endorses
     NOTHING new; body re-verified s101 e101_17b360.txt): if newlen==[+8]
     early-out @0x14017b372; free via 0x1409b6ac0 + zero; if newlen!=0 alloc
     via 0x1409b6adc(align 0x10) @0x14017b395 store UNCHECKED @0x14017b39a,
     len @0x14017b39d. E8 x6 (85f6a0 x4 voice, 7fdf70, 840b50).
   - blob_ptr_len_assign (17b3c0, F-claimed; body re-verified s101
     e101_17b3c0.txt): same realloc prologue (cmp @0x14017b3d8) then
     tail-jmp memcpy 0x1409a1120 @0x14017b422 with (dst=[rbx], src=[rsi],
     n=[rsi+8]). E8 x30 incl E-lane host 0x140852eb0 x3 @0x14085337c/54ff2/55755.
   - float_mat4x4_mul_compose (178570): out16 = identity-stamp then 4-row
     loop a(rdx)x b(r8), 36 mulss/row, rax=out. Pure leaf, E8 x195.
   - matrix4x4_to_quaternion_f (8f2b90): dominant-diag branch (esi 0/1/2),
     0.5f*sqrt(1+...) scale, 0.25f/scale; writes quat {x,y,z,w}@+0/+4/+8/+0xc.
     E8 x7. Inverse-pair of 17ae10/17acd0 family.
   - HOST 0x1404749f2 (39,964B .pdata 0x1404749f2..0x14047e60e, unw
     0x140c4cad0) -- SIGHTED ONLY, NOT claimed (A/B owned per s100): 152 of
     17aad0's 196 E8 sites; head shows emitted per-voxel transform records
     (324f60 + 17a780 + 17aad0 + 17a7d0 pattern @0x140474a0e-0x140474af2,
     36B dominant stride x76). Entry jumps ... jmp @0x1404749ed -> 0x14047e60e.
     Do not race A/B. */
/* --- session 102 addendum: int3 leaf run (NO-.pdata) + 4749f2 head companions ---
   int3 lanes are 3x int32 @+0/+4/+8 throughout. NO-.pdata run
   0x14017a4d0..0x14017a9a0 (prev .pdata 0x14017a3e0, J 0x14017a9a0 next;
   containing()==None for all leaves below; int3 pads between every ret --
   do not merge). All leaves return the out pointer in rax.
   - int3_set (17a780): out[0..2]={edx,r8d,r9d} @0x14017a780/785/789. E8 x141.
   - int3_add (17a790): out=a[rcx]+b[r8] lane-wise @0x14017a793/79b/7a5. E8 x88.
   - int3_sub (17a7b0, SIGHTED): out=a-b lane-wise @0x14017a7b2/7ba/7c4. E8 x4.
   - int3_component_mul (17a7d0): out[i]=a[i]*b[i] @0x14017a7d3/dc/e7. E8 x86.
   - int3_div_scalar (17a800): out[i]=a[i]/(*r8) via cltd/idiv @0x14017a808/812/81d;
     TRAP on divisor 0, no guard. E8 x39 (all in 4749f2/4741a4).
   - in-place add/sub/equal/negate siblings (17a830/850/870/890/8b0,
     SIGHTED): E8 x3/x1/x24/x3/x2. Not claimed.
   HOST 0x1404749f2 (39,964B, SIGHTED ONLY -- E claims no entry row):
   leg ebx==6 @0x1404749fb jne 0x140474e7c; per-face shape:
   324f60 signs -> 17a780 axis vec -> 17aad0 matmul -> 17a7d0 sign-mul ->
   17aad0 matmul -> store lanes into [rdi+0x1c..0x24] @0x140474a70/78;
   then 17a790 add ([rdi+0x10] + ...) @0x140474b05, 17a800 div-by-2
   @0x140474b21, 17a790 add @0x140474b33, [rdi+0xa4]=8 @0x140474b69.
   Float tail x6 groups: 175510 set-from-xmm + 177310 + 175bb0 + 175530
   copies into [rdi+0x2c..0x80] (0x0c stride), xmm7=-0.5 [0x140bb5028],
   xmm8=0.5 [0x140bb413c] (pefile-verified s102). Census: host holds
   324f60 x76 / 17aad0 x152 / 17a780 x114 / 17a7d0 x76 / 17a790 x76 /
   17a800 x38. Entry itself: E8/E9/qword x0 (reached via tail-jmp from
   4741a4 @0x1404749ed jmp 0x14047e60e at span end). */
/* --- session 103 addendum: vec2/int3 NO-.pdata run completion + string16 init/copy ---
   All run leaves NO-.pdata (containing()==None, prev .pdata 0x14017a3e0 / next
   J 0x14017a9a0; int3 pads between every ret). vec2 lanes are 2x int32 @+0/+4;
   int3 lanes 3x int32 @+0/+4/+8. Arg orders differ by family -- recorded:
   - vec2_set (17a6b0): out=rcx, x=edx, y=r8d. E8 x15.
   - vec2_min/max (17a6c0/17a6f0): out=rcx, a=rdx, b=r8; cmovl/cmovg. E8 x1 each.
     17a700 is the TAIL of 17a6f0 (no entry -- do not claim).
   - vec2_add/sub (17a720/17a740): out=rdx, a=rcx, b=r8. E8 x34/x5.
   - vec2_equal (17a760): a=rcx, b=rdx (no out). E8 x1.
   - int3_add/sub (17a790 s102 / 17a7b0 s103): out=rdx, a=rcx, b=r8. E8 x88/x4.
   - int3_add_inplace/sub_inplace (17a830/17a850): a=rcx (mem-mutated), b=rdx. E8 x3/x1.
   - int3_equal/not_equal (17a870/17a890): a=rcx, b=rdx. E8 x24/x3.
   - int3_negate (17a8b0): out=rdx, a=rcx (unary). E8 x2.
   - int3_to_float3 (17a8d0): out f32 rdx, a int rcx (unary). E8 x46.
   - int_mat3x3_identity_pack (17a900): 9 lanes scrambled identity store. E8 x6.
   - int_vec3_to_mat3x3_column_pack (17a930): vec -> diag lanes +0/+0x10/+0x20
     of a 0x24-byte record, rest zero. E8 x3 (all 40f3a0).
   - int_mat3x3_column_extract (17a960): 0x24 record -> 9 sequential ints
     (gather order +0,+0xc,+0x18,+4,+0x10,+0x1c,+8,+0x14,+0x20). E8 x1.
   Float globals pefile-verified s103: none new (0x140bb413c=0.5f re-confirmed).
   - pw_str16_init_empty (17b430): zero {buf,len} + pw_str_reset_empty reserve.
     .pdata self 32B, E8 x7. Zero-then-reserve ctor; cf. 17b550 reserve-only.
   - pw_str16_assign_copy (17b450): zero dst, len=src len, reserve len+1,
     memcpy len+1 (incl NUL). .pdata self 70B, E8 x105. Prior dst buffer leaks
     by design (caller owns release). Sibling of J 17b4a0 pw_str_assign_cstr. */
/* --- session 104 addendum: 17a3e0/17a4d0 remainder + NO-.pdata tiny-leaf run 17b290..17b32f ---
   - double_mat3x4_transform_vec3d (17a3e0, .pdata self 234B): out 3x f64 @+0/+8/+0x10
     (stores scrambled: out[2] @+0x10 first @0x14017a490, out[1] @+8, out[0] @+0);
     vec = 3x f64 @r8+0/+8/+0x10; matrix built into a 16-double stack temp by
     unclaimed 0x140178d90 (0x138 frame) from mat@rdx; 9 mulsd + adds of temp
     +0x60/+0x68/+0x70 (translation row). rax=out. E8 x24 (86a4c0 x3 top host).
   - double_mat4x4_not_equal (17a4d0, NO-.pdata 272B): 16 f64 lanes @+0x00..+0x78;
     returns 1 on differ OR NaN (jp->1 @0x14017a5e9), 0 on all-equal (@0x14017a5e6).
     Callers treat al!=0 as differ (4de4b0, 53fd96 bail on je=equal). E8 x7.
   - int32_set (17b290, NO-.pdata 6B): [rcx]=edx, rax=rcx. E8 x51 (3f1fa0 x31).
   - int32_zero (17b2a0, NO-.pdata 7B): [rcx]=0, rax untouched. E8 x1 (7a2e40).
   - flag_bit_test (17b2b0, B/H-claimed, NOT re-claimed): 32-bit (1<<edx) test
     @0x14017b2ba, seta. E8 x82 re-censused s104 (6be1b0 x47, 3f1fa0 x20).
   - flag_bit_assign (17b2d0, NO-.pdata 41B): value!=0 -> bts+store; value==0 ->
     test mask, btr+store only if set, else no-store ret. E8 x37.
   - qword_flag_bit_test (17b300, NO-.pdata 20B): 64-bit (1<<edx) test
     (48 d3 e0) @0x14017b30a. E8 x1 (7d6740 @0x1407d8bb0, bit 0x16).
   - ptr_len_pair_set (17b320, NO-.pdata 11B): {ptr@+0=rdx, len@+8=r8}, rax=rcx.
     Semantics = TYPES-E pw_f_blob_ptr_len setter, sibling of 17b330 clear. E8 x1.
   Run framing: prev .pdata 0x14017b1f0 (slerp tail frag, s101 closure, do not
   claim), leaves containing()==None, int3 pads between every ret, next .pdata
   0x14017b330. Ratifies s101 sighting ("17b290 arr *(int*)rcx=edx" etc.) with
   full census; 17a3e0 is .pdata-self (validator-safe), the rest NO-.pdata. */
/* --- session 105 addendum: 17a110/17a1b0 .pdata neighbours + 17b5c0/17b6b0 tail ---
   - double_mat3x4_transform_point_vec_mat (17a110, .pdata self 152B):
     out 3x f64 @+0/+8/+0x10; vec = 3x f64 @r8+0/+8/+0x10; mat = 9x f64
     @rdx+0x00..+0x50 step 8 + translation @rdx+0x60/+0x68/+0x70. Pure leaf.
     E8 x69 (3f1fa0 x22, 40f3a0 x13, 3c72c0 x11).
   - double_mat3x4_transform_point_mat_vec (17a1b0, .pdata self 161B):
     same math, vec/mat registers swapped (vec @rdx, mat @r8). E8 x2,
     both in 7d6740 with mat=[editor+0x13c8]+0x190. Do NOT merge with 17a110.
   - matrix4_mul_compose (17a260, B/J CONFLICTED, NOT re-claimed):
     E8 x1183 re-censused s105 (top hosts 415e4d-frag x86, 6be1b0 x66,
     7e57d0 x51). Head verified: identity-init 1.0 doubles
     (3ff0000000000000 @0x14017a26b) at +0/+0x28/+0x50/+0x78. B/J names stand;
     human/overrides to settle.
   - convert_narrow_string16_to_wide (17b5c0, A/K, NOT re-claimed):
     .pdata self 235B; callees 8dc050/8ed7f0/8edb20 @0x14017b5f7/625/652.
     E8 x52 (1f1fa0 x4 top). A/K rows stand.
   - convert_wide_string_to_narrow_string16 (17b6b0, A/K, NOT re-claimed):
     .pdata self 419B; callees 8dc050/8ed5d0 @0x14017b6f3/716. E8 x103
     re-censused s105 (top hosts 621580 x8, 6325f0 x6) -- supersedes A's
     REA '49 callers' figure (raw rel32 census); function semantics owned
     by A/K. Next .pdata after 17b6b0 is 0x14017b870 (s105 scan).
   Run framing: .pdata begins 17a110/17a1b0/17a260/17a3e0 back-to-back after
   179da0 (s103/s104 closures); no NO-.pdata run between them (int3 pads only). */

/* --- session 106 addendum: 17b870+ string16 run tail + 179c80 neighbour ---
   - pw_f_net_string16 {buf@+0, len@+8 (i32), cap@+0xc (i32)} (existing TYPES-E,
     unchanged): this run reads cap @+0xc in 17b870 only (reserve-from-src-cap);
     every other entry touches buf/len. Sizes: 17b870 68B, 17b8c0 75B,
     17b910 44B, 17b940 43B (NO-.pdata), 17b970 42B, 17ba30 75B, 17ba80 159B,
     17bb20 8B (NO-.pdata), 17bb30 138B, 17bbc0 116B, 17bc40 144B,
     17bf60 207B, 17c030 143B (copy + A-Z->a-z), 17c0c0 143B (copy + a-z->A-Z).
     All .pdata-self except 17b940/17bb20 (containing()==None, int3-padded gaps).
   - 17c150 trim-trailing-char copy SIGHTED (e106_17c030_c1f0.txt lines 99-147):
     copy then `while len>0 && buf[len-1]==trim_byte: len--; reserve; buf[len]=0`.
     NO entry row this session (no .pdata bounds/census verified) -- framed only.
   - quat_to_mat3_from_vec_12b (179c80, 277B .pdata self): out = 12-lane double
     frame (3x4, lanes @+0/+8/+0x10/+0x20/+0x28/+0x30/+0x40/+0x48/+0x50,
     gaps +0x18/+0x38 unwritten) widened from an 8-float build; input = 12B
     vec (qword @+0 + dword @+8). Callee 177730 builds the float frame from the
     12B vec over a 1.0f-stamped seed -- NOT claimed (A/B/J). */

/* --- session 107 addendum: 17c150+ run tail + 179850 neighbours ---
   - pw_f_net_string16 {buf@+0, len@+8 (i32), cap@+0xc (i32)} (existing TYPES-E,
     unchanged): this run touches buf/len only (17c150 trim, 17c1f0/17c220
     parse reads buf+len, 17c340/17c3a0 format writes buf/len via 17ca10
     reserve, 17c4b0 assigns via J 17b4a0, 17c5d0 appends 1-4B UTF-8).
     Sizes: 17c150 160B, 17c1f0 35B, 17c220 21B (NO-.pdata to int3 @17c236),
     17c340 89B, 17c3a0 175B, 17c4b0 286B, 17c5d0 180B (legs 17c684/17c6c7
     internal), 17c6e0 629B (A/F str16_split_by_substring -- NOT re-claimed).
     17c240 format core (126B, A/K/J-mentioned, E8 x133) -- NOT claimed s107.
   - pw_str16_parse pair (17c1f0 float / 17c220 int): both guard len==0 ->
     0; float uses atof-family 0x1409b8a0c (E8 x56) + cvtsd2ss; int tails
     into strtol-family 0x1409ae86c (E8 x38 + E9 x1 from 17c220 itself).
   - double_mat3x4 frame (12-lane doubles, lanes @+0/+8/+0x10/+0x20/+0x28/
     +0x30/+0x40/+0x48/+0x50, gaps +0x18/+0x38 unwritten in rot/diag
     builders): 179850 general-axis Rodrigues (330B), 1799a0/a20/aa0
     single-axis (115-118B, 1.0 at [0]/[+0x28]/[+0x50] resp.), 179b20
     diag-triple (NO-.pdata), 179b50 diag-uniform (NO-.pdata), 179b80
     point+basis transform (NO-.pdata, writes +0x58..+0x78 too). sin/cos
     callees 0x1409d8600/0x1409da6b0 (1402B/1386B .pdata-self) NOT claimed. */

/* --- session 108 addendum: 1794d0/1795a0 neighbours + gap leaves 1797a0/17c960 ---
   - double_mat3x4 frame (12-lane doubles, lanes @+0/+8/+0x10/+0x20/+0x28/
     +0x30/+0x40/+0x48/+0x50, gaps +0x18/+0x38 unwritten): 1794d0 euler
     extraction (196B .pdata self, E8 x2 in 3c72c0 -- reads +0x10/+0x30/
     +0x50/+0/+8, writes 3 out-doubles via rdx/r8/r9 ptried, pi/2-gated
     wrap), 1795a0 euler build (320B .pdata self, E8 x11 -- float seed via
     176f20 then widen), 1797a0 scaled float36 widen (NO-.pdata gap leaf,
     E8 x3 in 6be1b0 -- 9 lanes mulss xmm2). 1796e0 float36_to_double36_
     matrix (E/I rows) stands between them -- NOT re-claimed s108.
     atan2-family callees 0x1409d7418/0x1409d7888 (E8 x8/x29) and float
     builder 0x140176f20 (sinf 0x1409d8b80 x343 / cosf 0x1409dac20 x398
     families) NOT claimed s108 -- A/B/J own semantics.
   - pw_f_net_string16 {buf@+0, len@+8 (i32), cap@+0xc (i32)} (existing
     TYPES-E, unchanged): 17c960 is_valid_utf8 gap leaf (NO-.pdata, E8 x2
     in 79f100) reads buf/len only; lead-byte tiers 0x7f / (b&0xe0)==0xc0
     ->1 / 0xed surrogate guard / (b&0xf0)==0xe0 ->2 / (b&0xf8)==0xf0 ->3,
     cont bytes (b&0xc0)==0x80. Neighbours 17c6e0 (A/F split) and 17ca10
     (B/J pw_str_reserve: 32B start, +0x20 growth loop, realloc 0x1409b6b5c
     / malloc 0x1409b6adc -- re-censused E8 x13748 s108) stand unchanged.
   - Thread-object tail framed only (A/B/F/I rows stand, NO-.pdata gaps
     between them athwart): 17ca90 join (E8 x2 + E9 x1 tail @17cd90),
     17cb00 set-description (E8 x2), 17cef0/17cf10/17cf30 tiny guards
     (E9-only thunk-block callers x7/x50/x74 in 0x1409e1xxx-0x140a9xxxx),
     17cf50 task dtor (E8 x13 + E9 x24 incl. x20 thunk-block). */

/* ---- worker-E session 109 (2026-12-09 20:03 UTC): 178030/178250 + 178890/1789a0/178c60/178d00 cluster + 176f20/177730 float builders; 17d010+ tail sighted only ---- */
struct e_mat3x4_f_12lane { /* float 3x4 (9 lanes written, row-end lanes +0x0c/+0x1c/+0x2c unwritten) */
  float m[9];           /* +0x00..+0x2c sparse: [0][1][2] @+0/+4/+8; [3][4][5] @+0x10/+0x14/+0x18; [6][7][8] @+0x20/+0x24/+0x28 */
};
struct e_mat3x4_d_12lane { /* double 3x4 (same sparse map at 8B stride: rows @+0/+0x20/+0x40, ends @+0x18/+0x38 unwritten) */
  double m[9];          /* +0x00/+8/+0x10; +0x20/+0x28/+0x30; +0x40/+0x48/+0x50 */
};
struct e_mat4x4_d { double m[16]; }; /* 178890 in-place operand (rows at +0x00..+0x78) */

/* ---- worker-E session 110 (2026-12-09 20:08 UTC): 176bd0 inverse + 176e90/177310 transforms + 177070 float axis-angle + 1771c0/177230 float rotations + 1768c0/1769a0/176960/176950 + gap leaves 1772a0/1772c0/1772e0/178150/178190/1781d0/1783a0/1783c0/1783e0; 176860/175690 endorsed stand ---- */
struct e_mat3x3_f_contig { /* float 3x3 packed contiguous (9 lanes @+0x00..+0x20 step 4) */
  float m[9];           /* row-major: rows [0,1,2] [3,4,5] [6,7,8] */
};
struct e_mat3x4_f_sparse12 { /* float 3x4 sparse 12-lane (same stance as s109 e_mat3x4_f_12lane -- alias recorded for the gap-leaf copy/scale) */
  float m[9];           /* [0][1][2] @+0/+4/+8; [3][4][5] @+0x10/+0x14/+0x18; [6][7][8] @+0x20/+0x24/+0x28; row-ends +0x0c/+0x1c/+0x2c unwritten */
};
/* 176bd0 float_mat3x3_inverse: singular fallback = identity (zero 3x12B via 175500 then diagonal 1.0f qwords @[0]/[+0x10] + dword [+0x20]); general leg = adjugate/det per lane. Caller contract: rcx=mat lanes, rdx=out. */
/* 177070 float_mat3x3_from_axis_angle: axis floats [r8]/[r8+4]/[r8+8], angle xmm1; unused stack arg5 homed rbx then dropped. */
/* 1771c0/177230 single-axis float rotations (cos/sin pairs, 1.0 at [0] / [+0x10] resp.); no contiguous about_z sibling in the gap (1772a0 diag3 instead). */
/* Gap leaves all NO-.pdata (check-in validation unproven; framing in PROGRESS s110 stands regardless). */

/* ---- worker-E session 111 (2026-12-09 20:17 UTC): 1773a0 float mat compose + 176600 HSV colour packer run + 177660 inverse-mul; 1784d0 J-row endorsed stand ---- */
/* 1773a0 float_mat3x3_mul_compose: out = A*B contiguous float 3x3 (9 lanes @+0x00..+0x20 step 4, out-of-place; A/B fully loaded before first store -- out must not alias A/B). 1769a0 in-place sibling -- do NOT merge. */
/* 176600 color_rgb_bytes_from_hsv_floats: out RGBA8 {r@+0,g@+1,b@+2,a@+3=0xff}; inputs hue/sat/val floats clamped to [0,1] (NaN->0 via comiss-ja idiom); sextant gates 1/6,1/3,1/2,2/3,5/6; *255 cvttss2si. 1767c0 sibling: float3*255 packer, NO clamp (out-of-range wraps via cvtt+al truncate -- recorded). 176800/176830: 4B equality twins (equal / not-equal sense). */
/* 177660 float_mat3x3_inverse_mul_vec3: out = M^-1 * v (float contiguous; singular M inherits 176bd0 identity fallback). */
/* 1784d0 float sparse-3x4 affine point transform (J vec3_transform_point_mat4x4 row stands; census E8 x57 s111 -- J to update count if wanted; no E row). */
struct e_color4_u8 { uint8_t rgba[4]; }; /* 176600/1767c0 out; 176800/176830 equality operands */

/* ---- worker-E session 112 (2026-12-09 20:2x UTC): 175820/1758b0 float plane rotations + 175940/175990/175c70 angle/lerp + 1759e0..175c30 float vec3 scalar/component leaves + 175e40..175f80 double vec3 run + 175fb0 double-normalize + 176060/1760b0/1760f0 double distance/dot + 177930 sparse transpose + 1779c0 float 4x4 inverse; H 175690 endorsed stand ---- */
struct e_vec3_f { float v[3]; };   /* 175820/1758b0 float vec3 (x@+0,y@+4,z@+8); 175940/175990/175c70 operands; 1759e0..175c30 scalar/component run */
struct e_vec3_d { double v[3]; };  /* 175e40 setter (from xmm1/2/3), 175e60 copy, 175e80/175eb0/175ee0/175f10 in-place ops, 175f40 length, 175f80 length-squared, 175fb0 normalize (fallback (1,0,0)), 176060/1760b0 distance(pair), 1760f0 dot(pair) */
/* 175820 float_vec3_rotate_about_z: out.x=in.x, out.z=in.z verbatim; out.y=in.y*sin(a)-in.z*cos(a), out.(z-lane)=in.z*sin(a)+in.y*cos(a) -- rotation in the y/z lanes (x preserved). 1758b0 about_y: rotation in the x/z lanes (y preserved). Axis labels by preserved lane; A/B/J to adjudicate -- byte evidence decisive for lane. */
/* 175c70 float_vec3_angle_between_robust: clamp01-style [-1,1] dot clamp (bounds -1.0f[0x140bb50b0]/1.0f[0x140bb434c]) -> acos-family 0x1409d71ec * scale; residual d=b-a*dot normalized via H 175690 when |d|^2>0; out=a*cos(theta-scaled)+d*sin(...). 175940 clamped: plain acos(clamp(dot)) tail-jmp, no scale/rebuild. */
/* 175990 float_vec3_lerp_t: out=a+(b-a)*t per lane, t_xmm2 unclamped (extrapolation allowed). */
/* 1759e0/175a20 componentwise min/max (minss/maxss); 175a60 add-scalar-broadcast (s=[r8]); 175a90 add; 175ad0 sub-scalar; 175b10 sub; 175b50 scale-by-scalar (E8 x110); 175b80 mul-componentwise; 175bb0 mul-reversed-operands (same lane formula, distinct entry, E8 x305 in 4749f2 dispatcher); 175bf0 div-by-scalar (no zero-guard); 175c30 negate (xorps [0x140bb6380]). All gap leaves NO-.pdata (check-in validation unproven; framing in PROGRESS s112 stands regardless). */
/* 175fb0 double_vec3_normalize_in_place: len2 sum-of-squares, sqrt via inline sqrtpd or callee 0x1409db318 on NaN/neg arm; len<=0 (or NaN, comisd jbe) writes (1,0,0). Double twin of H 175690 float vec3_normalize_in_place (unwind sister 0x140c09580; that row stands). */
/* 176060 double distance (sqrt), 1760b0 distance-squared (no sqrt), 1760f0 dot -- double pair leaves ([rcx]/[rdx] vec3 pairs, lanes @+0/+8/+0x10). */
/* 177930 float_mat3x4_transpose_mul_vec3: sparse 3x4 transpose times vec (out[rdx], mat[rcx] lanes +0/+4/+8/+0x10/+0x14/+0x18/+0x20/+0x24/+0x28 transposed, vec[r8]). Distinct from 1784d0 plain sparse point transform (J row) and 177310 contiguous transpose (E s110). */
/* 1779c0 float_mat4x4_inverse: full 4x4 float inverse, 16 contiguous lanes [rcx]+0..+0x3c -> [rdx]+0..+0x3c; cofactor minors on stack, det via alternating -1.0f[0x140bb50b0]-weighted sum, inv-det=1.0f/det with NO singular guard (det==0 -> inf/NaN lanes; contrasts 176bd0 3x3 identity fallback). Largest leaf (1569B). Caller ctx: 1e7ec0 lua_matrix_lerp @0x1401e7ef4 (G row stands). */

/* ---- worker-E session 113 (2026-12-09 20:23 UTC): float vec2 run head 175110-1752b0 + float vec3 gap leaves 175460-1757c0 + NO-.pdata double vec3 gap 176120-176350 + vec4/swap/copy-out leaves 176380-1763d0 + colour leaves 176410/1764a0/176500; 175500/175690 endorsed stand ---- */
struct e_vec2_f { float v[2]; };   /* 175190 setter (x@xmm1,y@xmm2), 1751a0 zero-8B, 1751b0 copy, 1751c0 length, 1751f0 length-squared, 175210 normalize (fallback (1,0)), 1752b0 angle-robust (returns signed angle in xmm0), 175460 add, 175490 sub, 1754c0 mul-componentwise, 1754e0 div-componentwise, 1763c0 copy-to-out (rcx=src,rdx=dst) */
/* 175110/175140: 1-slot vtable-object dtor pair (vt 0x140b10258, slot0=175140, obj size 0x50 via deleting-dtor free leg; base dtor callee 0x14095ebdc, delete 0x14095c65c -- NOT claimed). Thread-task family sighting only (sisters 17cf50/17d220/17d3c0 lea same vt -- B/I lane owns class semantics). */
struct e_trigger_stub_obj_50 { void *vt; uint8_t pad[0x48]; }; /* framing only: vt@+0 = 0x140b10258, size 0x50 */
/* 175510 float_vec3_set_from_sse: [rcx]=xmm1,[+4]=xmm2,[+8]=xmm3 (float sibling of 175e40 double setter, E s112). 175530 float_vec3_copy: 3x dword. 175550 add_inplace (dst[i]+=src[i], alias-safe per-lane), 175580 mul_inplace_from_src (ALL lanes multiply dst by src[0] -- verbatim bytes, cf. sibling 1755b0 per-lane), 1755b0 mul_inplace_by_vec (dst[i]*=src[i]), 1755e0 div_inplace (dst[i]/=src[i], NO zero-guard). 175610 swap-projection (rcx=src vec3, rdx=dst vec2: dst[0]=src[0], dst[1]=src[2]). 175620 length (sqrt), 175660 length-squared (no sqrt). 175740 distance (pair sqrt), 175790 dot (pair). 1757c0 cross: out0=a1*b2-a2*b1, out1=a2*b0-a0*b2, out2=a0*b1-a1*b0 (new op family in this run). All gap leaves NO-.pdata (check-in validation unproven; framing in PROGRESS s113 stands regardless). */
/* 176120 double_vec3_componentwise_min (minsd), 176160 max (maxsd). 1761a0 float->double widen (cvtps2pd), 1761d0 double->float narrow (cvtpd2ps). 176200 double add out-of-place, 176240 sub out-of-place. 176280 scale-by-scalar-ptr ([r8] scalar, movups+mulpd+unpcklpd broadcast), 1762b0 scale-reversed-operands (scalar in rdx, vec in r8). 1762e0 mul-componentwise. 176320 div-by-scalar-ptr (divpd/divsd, NO zero-guard). 176350 negate (movaps mask [0x140bb6350] = 0x8000000000000000 x2 pefile-verified s113; float sibling mask 0x140bb6380). */
/* 176380 float_vec4_set_from_sse_stack: x/y/z via xmm1/2/3, w via stack arg5 [rsp+0x28]->[rcx+0xc] (first 4-lane leaf in run). 1763a0 float_vec4_copy (4x dword). 1763c0 float_vec2_copy_to_out (rcx=src,rdx=dst -- arg roles swapped vs 1751b0), 1763d0 float_vec3_copy_to_out (same swap vs 175530). */
struct e_vec4_f { float v[4]; };   /* 176380 setter, 1763a0 copy; lanes @+0/+4/+8/+0xc */
/* 176410 color4_lerp_bytes: out[r8] byte i = (uint8)(a[i] + (int)((float)((int)b[i]-(int)a[i]) * t_xmm3)), i=0..3, t unclamped (wraps via byte store). 1764a0 color4_close_rgb: |a[i]-((rgb>>(8*i))&0xff)| <= 2 for i=0..2 (cmp $3 / jge -> false; abs via cltd idiom), alpha byte +3 never compared. 176500 color_rgba_from_index16: idx&=0xf, 16-dword RVA table @0x1401765b8 (idx0->0x1401765ad default 0xffe8f1ff; idx1..15 -> legs storing ARGB immediates, e.g. idx1=0xff532b1d, idx8=0xff00a3ff, idx15=0xffaaccff -- full list in dump e113_176120_600.txt). */
struct e_color4_u8b { uint8_t rgba[4]; }; /* 176410 operands/out, 1764a0 operand a; 176500 out is uint32 ARGB dword */
/* --- session 114 additions: LCG state + ticket-gate sync block (framing only) ---
   LCG: caller-owned int32 state cell. Advance: state = state*0x343fd + 0x269ec3
   (imul/add @0x140174c90-9b and twins), output word = (state>>16)&0x7fff
   (0..32767). Shared by crt_rand 0x1409b379c (TLS state+0x28, rows stand,
   NOT claimed) and the caller-state family 174c90/174cc0/174d00/174d30.
   Divisor normalization constant 32767.0f at 0x140bb4d94 (u32 0x46fffe00,
   pefile-verified s114) maps the word to [0,1]. */
struct e_lcg_state {
    int32_t state;              /* +0x00: advanced in place each draw */
};

/* Ticket-gate sync block (ctor 0x140175000 / dtor 0x1401750a0 I-claimed,
   rows stand; waiter 0x140174f30 / notify 0x140174fb0 E-claimed s114).
   Layout from dumps e114_174c00_5110.txt + e113_174800_175820.txt:
   +0x00 lock block (crt_lock_acquire/release via 0x14095e8d0/0x14095e8f4),
   +0x50 condition variable (wait 0x14095ec38 / signal 0x14095ebc4),
   +0x98 serving ticket (incremented by notify, compared by waiter),
   +0x9c next ticket (incremented by waiter). Guard wrapper (175000/1750a0
   storage) holds a sync-block pointer at +0x00. */
struct e_ticket_sync_block {
    uint8_t lock_00[0x50];      /* +0x00..0x4f: mutex/lock state */
    uint8_t cv_50[0x48];        /* +0x50..0x97: condition variable */
    int32_t serving_ticket;     /* +0x98: current turn */
    int32_t next_ticket;        /* +0x9c: ticket dispenser */
};

/* ---- worker-E session 115 (2026-12-09 20:30 UTC): codecvt_wchar base-vt block + msvc int-to-string + round/wrap leaves ---- */
/* codecvt_wchar family (std::codecvt<wchar_t,char,Mbstatet>, 0x40-byte facet object; vt chain 0x140a9a148 -> 0x140a99738 -> 0x140a98560 -> 0x140a98540, TDs pefile-verified s115): slot0 scalar-deleting dtor 1748a0 (size 0x40), slot5 field14_is_one 174890 (NO-.pdata), slot6 narrow->wide loop 174570, slot7 wide->narrow loop 174630, slot8 single convert 174740, slot9 length-count loop 1747e0 (split .pdata fragments 174811/174859 are one function). Derived vt 0x140b105c0 codecvt_utf8_utf16 do_in/do_out slots 6/7 A-claimed stand. Convert helper 0x140963e38 + length helper 0x14095e91c sighted only (unclaimed). */
/* 1748f0/174a00: MSVC-std::string from int32/uint64 (backwards digit build + assign 0x140172fb0 sighted-only + SSO tail stores). Out layout = pw_msvc_string (base header). */
/* Rounding leaves: 174af0 float (int)floor(x+0.5f), 174b10 double twin, 174b30 float round(x/period)*period, 174b70 double twin, 174bb0 float wrap into [base,end) via floor. Constants 0.5f@0x140bb413c, 1.0f@0x140bb434c, 0.5@0x140bb4580, 1.0@0x140bb4640 all pefile-verified s115. Callees floor_float 0x1409d97d8 / floor_double 0x1409d9728 rows stand (9d97d8 dual-claim D/E noted in PROGRESS s115). */

/* ---- worker-E session 116 (2026-12-09 20:32 UTC): std exception ctor cluster 174020/174070/1740f0 + system_error pair 174150/174170/174220 + category/message cluster 174280/174300/174390/174400 + fabs/thunk leaves 173fd0/173fe0/173ff0/174000/174010/174140/174260/174270/1742f0/1743f0 + codecvt base-dtor tail 174540; A 1740d0 endorsed-only ---- */
/* Exception objects (MSVC std): vts 0x140a97eb0 exception / 0x140a97f98 runtime_error / 0x140b8e330 range_error / 0x140a99698 system_error (COLs 0x140bc0040/0x140bc0168/0x140bd5390/0x140bc0380, TDs .?AVexception@std@@/.?AVruntime_error@std@@/.?AVrange_error@std@@/.?AVsystem_error@std@@ pefile-verified s116 @TD+0x10). Layout: {vtbl@+0x00, msg_string@+0x08 (pw_msvc_string shape: buf@+0x00,len@+0x08,cap@+0x10)}; ctors install vt chain exception->runtime_error[->range_error] then copy msg via assign 0x1409a09f4 (unclaimed). ThrowInfos: 0x140cb6008 range_error CATA{range,runtime,exception}, 0x140cb5f88 system_error CATA{system,_System,runtime,exception}, 0x140cb5ae0 runtime_error CATA{runtime,exception} (all pefile CATA-walked s116). */
/* error_code/category pair: 174150 stores {code=0x16@+0x00, category*=@+0x08=0x140cc5648 (.data, first qword 0x140a996b0 system vt region)}; 174390 (generic slot1) returns {code-or-eax@+0x00, category*=0x140cc5638(x=0)/0x140cc5648(eax!=0)@+0x08} via table-lookup 0x14095e2f4 (unclaimed). Category vts: system @0x140a99698 slots[4]=174270 "generic" getter, [5]=174280 message (table 0x140a988e0 via 0x14095e2cc); generic @0x140affc08/0x140affc10 slots[0]=174300 FormatMessage-message (0x14095eab8 + IAT FormatMessageA 0x140a970b8, LocalFree 0x140a97240 via 0x14095eb18), [1]=174390 name/code; strings "generic"@0x140b84478 / "system"@0x140b845e8 / "unknown error"@0x140b15b18 / "bad conversion"@0x140b4ffe8 pefile-verified s116. 174400 is the {category* @obj+0x08 -> string @cat+0x28/+0x30} accessor twin. */
/* Math leaves: 173fd0 fabs mask [0x140bb6310]=0x7fffffff; jmp thunks 173fe0->9d97d8 floor, 173ff0->9da2b0 sin, 174000->9bdfc0 atan2, 174010->9dbcb0 cos, 174140->9b652c time-ms (C row); 174260 deref+LocalFree-thunk tail; 174540 codecvt base-dtor (vt chain a9a148->a99738->a98560->a98540, no delete leg). */

/* ---- worker-E session 117 (2026-12-09 20:4x UTC): pre-173fb0 neighbours run 173610..173fb0 (locale facets 1736c0/1738c0 + byte-vector pair 173b20/173d60 + alloc/throw/memmove leaves + stream wrappers 173f50/173fb0); C 173aa0 endorsed stand ---- */
/* Locale facet objects (MSVC std::locale facet cache, framing only): get-or-create helpers 1736c0 (ctype<char>: object 0x30B, body32 @+0x10 from 0x14095e318, cache global 0x140cfe388, id global 0x140ce6478, vt chain _Facet_base 0x140a98540 -> facet 0x140a98560 -> ctype_base 0x140a99770 -> ctype<char> 0x140a99790) and 1738c0 (codecvt<char,char,Mbstatet>: object 0x10B header-only, NO body copy, cache 0x140cfe380, id 0x140cfed00, shared counter 0x140ce6460; chain ... -> codecvt_base 0x140a99738 -> codecvt<char,char> 0x140a99938). Facet array header ([locale+0x8] -> {+0x10 ptr array, +0x18 count, +0x24 flag byte, +0x28 name-or-buffer, +0x30 alt name}) -- field offsets verbatim from dumps e117_1736c0_4030.txt; TD names pefile-verified s117 (COL @vt-8, name @TD+0x10). Facet field +0x08 zeroed at install (@0x140173842/140173a3e). 173610 dispatcher reads holder+0x40 -> +0x8 facade obj, facet slot+0x40 fn-ptr bool call (offset verbatim; semantics unclaimed). 173540 ctor neighbour (unclaimed, sighted only, NO row): fields @+0x18=0x201, @+0x20=6, alloc 0x10 facade, [facade+8]=95dd38() result, call 173610(dl=0x20) -> [+0x58]. */
/* Byte-vector (std::vector<uint8_t>-shaped, 3-qword {begin@+0x00, cursor/last@+0x08, cap_end@+0x10}): 173b20 insert-range (in-place memmove leg vs growth leg; growth = max(needed, cap+cap/2) via >>1, overflow -> throw_vector_too_long 173ea0; free leg does 0x1000-size branch + [-8] aligned-header check (cmp 0x1f) else sized-delete 0x14095c65c). 173d60 resize(new_size) zero-fill twin (memset-zero gap via 0x1409a0e90 unclaimed, then memcpy; new_size>0x7fffffff -> throw). Growth allocator = C aligned_alloc_32 0x140173aa0 (endorsed-only, row stands; its >=0x1000 core factored standalone as 173e60 aligned_alloc_32_core E-claimed s117). */
/* Throw leaves: 1736a0 throw_out_of_range_string ("invalid string position" via 0x14095db24, TI 0x140cb5a78 sighted), 173ea0 throw_vector_too_long ("vector too long" via 0x14095db00, TI 0x140cb5a10 sighted) -- caller's msg arg dead in both (literal always thrown). Memmove-return leaves 173ec0 (dst=r9) / 173ef0 (dst=r8): both call crt_memcpy 0x1409a1120 (J-row) and return dst+len; arg roles/swaps verbatim in dump. This-adjust thunks 173f20/173f2c/173f38: rax=(i64)[rcx-4]; rcx-=rax; jmp callee (172540/172680/1726f0 unclaimed); hosting blocks @0x140a99928 (basic_ostream vt region COL-verified) vs data qwords @0x140ae79d8/0x140ae7998 (NOT vt slots -- recorded). Stream wrappers: 173f50 compare-vs-global (singleton getter 0x14008df20 -> 0x140d1f810; 0x1409ad934 compare; sign-normalize cmovs to -1) vs 173fb0 fetch (0x14008df30). Callee 0x14095ca68 = op-new-shaped (retry loop via 0x1409b6ab8, sighted only, unclaimed). Strings "bad locale name"@0x140ae78f0 / "invalid string position"@0x140ae7950 / "vector too long"@0x140ae7968 pefile-verified s117. */
struct e_locale_facet_array_hdr { /* [locale+0x08] target, framing only */
    void *facets;               /* +0x10: ptr array [id] */
    uint64_t facet_count;       /* +0x18: count bound (cmp/jae) */
    uint8_t flag_24;            /* +0x24: fallback-array gate byte */
    void *name_buf;             /* +0x28: name string buffer (or +0x30 alt) */
};
struct e_byte_vector3 { /* 173b20/173d60 vec object */
    uint8_t *begin;             /* +0x00 */
    uint8_t *cursor;            /* +0x08: current fill end */
    uint8_t *cap_end;           /* +0x10: allocation end */
};

/* ---- worker-E session 118 (2026-12-09 20:4x UTC): pre-173610 neighbours run 1732c0..173540 (codecvt<char,char> dtor 1732c0 + holder helpers 173310/1733b0/1734d0 + ctor 173540 + streambuf ctor 173440 + sized-delete wrapper 173400); C/F 95c65c + J 9a1120 + C 173aa0 endorsed stand ---- */
/* codecvt<char,char,Mbstatet> facet (0x10B header-only per s117 1738c0): vt 0x140a99938 slot0=1732c0 scalar-deleting dtor (chain a99938 -> a99738 codecvt_base -> a98560 facet -> a98540 _Facet_base, TDs pefile-verified @TD+0x10 s118: .?AV?$codecvt@DDU_Mbstatet@@@std@@ / .?AVcodecvt_base@std@@ / .?AVfacet@locale@std@@ / .?AV_Facet_base@std@@). Unlike s116 wchar base-dtor tail 174540 (no delete leg), 1732c0 deletes size 0x10 when flags&1 via sized-delete 0x14095c65c (C/F rows stand). */
/* Facet-holder object (173310/1733b0/1734d0/173540 share the MI-adjust idiom): primary ptr at obj+0x00 -> vt-reg where (s64)[vt+4] is the this-adjust offset to the holder base (rcx_adj = obj + adjust). Fields verbatim from dumps e118_1732c0_3610.txt: +0x08 (173540 zeroed; 1728e0 writes bool here), +0x10 flag dword (1733b0/1734d0 gate; 16aa70 masks edx&0x17 -> [adj+0x10]), +0x14 dword (173540 zeroed), +0x18 mode (173540=0x201), +0x20 (173540=6), +0x28/+0x30/+0x38 zeroed ptrs, +0x40 alloc-0x10 facade-holder (173540; [+8]=95dd38(1) result), +0x48 facade ptr (173310 slot0x68 probe; 173540 stores rdx arg), +0x50 secondary ptr (1734d0 rcx=[adj+0x50] leg -> 173310), +0x58 bool (173540 stores 173610 dl=0x20 result al). Slot calls: slot+0x68 (173310/1733b0, eax==-1 -> flag|4) and slot+0x10 (173310 cleanup on adjusted [local+0x48]). Helper 0x14016aa70 (unclaimed, sighted-only: edx&=0x17; [rcx+0x10]=edx; and [rcx+0x14],edx; je ret / test r8b fallthrough). 173540 flag byte r8b (ebp) gates 0x14095e044(obj) call. */
/* basic_streambuf<char> ctor 173440: vt 0x140a99818 (COL bc0ad8, TD .?AV?$basic_streambuf@DU?$char_traits@D@std@@@std@@ pefile-verified s118); alloc 0x10 via 95ca68 unclaimed, [+8]=95dd38(1); stored @obj+0x60. Self-link fields: [obj+0x18]=obj+8, [+0x20]=obj+0x10, [+0x38]=obj+0x28, [+0x40]=obj+0x30, [+0x50]=obj+0x48, [+0x58]=obj+0x4c; then zeroes *{+0x10,+0x30} qword, *{+0x4c,+0x48} dword, *{+8,+0x28} qword -- offsets verbatim from dump. */
/* Sized-delete aligned wrapper 173400 (standalone entry): size<0x1000 tail-jmps to sized-delete 0x14095c65c (edx=size); else reads header [rdx-8], adds 0x27 to size, validates (ptr-hdr-8)<=0x1f else failfast-helper 0x1409b74e0 (unclaimed), else frees header ptr. = free leg inlined in byte_vector_grow_insert 173b20 / resize 173d60 (s117) factored standalone; those call 95c65c directly, NOT 173400 -- separate entries, do NOT merge. */
/* Throw helper sighted (NOT claimed): 0x140169f30 (17B .pdata) loads "string too long" @0x140ae78b8 (pefile-verified s118) then calls 95db00 (TI cb5a10 family, s117) -- likely std::string length_error thrower; left unclaimed (outside band, A lane). */
struct e_facet_holder {
    void *vt_primary;           /* +0x00: [vt+4] s64 adjust -> holder base */
    uint8_t pad_08[0x08];       /* +0x08: bool (1728e0) / zeroed (173540) */
    int32_t flag_10;            /* +0x10: flag dword (1733b0/1734d0) */
    int32_t field_14;           /* +0x14 */
    int32_t mode_18;            /* +0x18: 0x201 in 173540 */
    uint64_t field_20;          /* +0x20: 6 in 173540 */
    void *ptr_28;               /* +0x28 */
    void *ptr_30;               /* +0x30 */
    void *ptr_38;               /* +0x38 */
    void *alloc_40;             /* +0x40: 0x10 alloc, [+8]=95dd38(1) */
    void *facade_48;            /* +0x48: slot0x68 probe target */
    void *secondary_50;         /* +0x50: 1734d0 leg */
    uint8_t bool_58;            /* +0x58: 173610 result cache */
};
struct e_streambuf_obj { /* 173440, framing only */
    void *vt;                   /* +0x00: 0x140a99818 */
    void *self_08_link;         /* +0x08 slot written to +0x18 */
    uint8_t pad[0x50];
    void *alloc_60;             /* +0x60: 0x10 alloc */
};

/* ---- worker-E session 119 (2026-12-09 20:4x UTC): pre-1732c0 run 1730c0..173220 (std::string append-range split entry 1730c0 head / 17312e grow tail / 173200 shared epilogue / 17321a free-fail stub + string copy 173220); 173fd0 gap neighbours = s116 thunks only, closed; C 173aa0 + J 9a1120 + C/F 95c65c endorsed stand ---- */
/* MSVC std::string (pw_msvc_string base shape; SSO threshold 0x10): union { char buf[16] @+0x00 | char *ptr @+0x00 }, size @+0x10, cap @+0x18 (SSO cap = 0xf). Append-range split across FOUR .pdata entries (chained unwinds c08d90 -> c08da4 -> c08dbc -> c08dcc): head 1730c0 (110B, E8 x34) -- in-place leg when count <= cap-size: [str+0x10]=size+count, memcpy(buf+size,src,count) via J 9a1120, NUL-terminate, jmp epilogue 173200; overflow -> 173115 guard (0x7fffffffffffffff-size < count -> interior call 169f30 "string too long" @173214 inside entry 173200) then FALLTHROUGH into grow tail 17312e (210B, E8 x0 -- no direct callers). Grow tail: newcap = clamp(needed|0xf, 1.5*cap heuristic) capped at 0x7fffffffffffffff; alloc(newcap+1) via C 173aa0; memcpy old (heap [str] vs SSO str) + memcpy src; NUL; free old via aligned leg (>=0x1000: [old-8] header, +0x27, (ptr-hdr-8)<=0x1f else stub 17321a call 9b74e0) / sized-delete 95c65c; [str]=newbuf; fallthrough epilogue 173200 (26B: rbx-restore, rax=str, ret). Staging regs across head->tail seam: rdi=str, r13=src, rsi=count, r14=size, rbp=cap, rbx=max. Do NOT merge the four entries (each is its own .pdata start; grow tail + fail stub have zero E8/E9 callers and are reachable only by fallthrough/branch from the head). */
/* String copy 173220 (160B, E8 x3 unclaimed hosts 98293c/983fd0/984248): src heap ptr if [src+0x18]>=0x10 else SSO addr; len=[src+0x10]; len<0x10: movups 16B copy, [dst+0x10]=len, [dst+0x18]=0xf; else alloc((len|0xf clamped 0x7fffffffffffffff)+1) via C 173aa0, memcpy(newbuf,srcbuf,len+1), [dst+0x10]=len, [dst+0x18]=cap. No return value set (rax side-effect only). Sibling of append trio -- assign-from vs append-range, do NOT merge. */
/* 173fd0 sqrt-gap: gap bytes 173fcd..174020 = exactly five s116-claimed gap leaves (173fd0 float_abs_mask andps [0x140bb6310], 173fe0 floor jmp 9d97d8, 173ff0 sin jmp 9da2b0, 174000 atan2 jmp 9bdfc0, 174010 cos jmp 9dbcb0) separated by int3 pads -- NO sqrt leaf exists in this gap (sqrt bodies live elsewhere; s116/s117 census stands). Recorded closed; do not re-census. */
struct e_msvc_string_append_regs { /* staging for 1730c0->17312e seam (not a memory layout) */
    void *str_rdi;          /* dst string obj */
    const char *src_r13;    /* append source */
    uint64_t count_rsi;     /* append count */
    uint64_t size_r14;      /* [str+0x10] at entry */
    uint64_t cap_rbp;       /* [str+0x18] at entry */
    uint64_t max_rbx;       /* 0x7fffffffffffffff */
};

/* ---- worker-E session 120 (2026-12-09 20:4x UTC): pre-1730c0 run 0x140171000..0x1401730bc, STRING CLUSTER portion claimed (172de0/172e40/172fb0 + gap leaf 172f90); MSVC streambuf/istream/ostream/facet bodies in the same band are K/A/B-owned, sighted only (see PROGRESS s120) ---- */
/* String cluster (std::string {buf-or-ptr @+0x00, size @+0x10, cap @+0x18, SSO cap 0xf}, same layout as s119):
   clear/free 172de0 (94B, E8 x205): cap>=0x10 -> free heap via sized-delete 95c65c (aligned leg >=0x1000 with [p-8] header/(ptr-hdr-8)<=0x1f validation, else fail stub 9b74e0); always reset {size=0, cap=0xf, buf[0]=0}. Hottest string free in band.
   push_back 172e40 (73B head, E8 x23): head+continuations 172e89/172ea8 = one logical fn in 3 .pdata entries; fast leg [str+0x10]=size+1, buf[size]=ch, buf[size+1]=0; grow leg max-check 0x7fffffffffffffff -> thrower 169f30 ("string too long" @0x140ae78b8 + call 95db00, NOT claimed), 1.5x-cap heuristic, alloc C 173aa0, memcpy old+free legs (same as s119 grow tail shape).
   assign-from-cstr-len 172fb0 (91B head, E8 x100): head+continuations 17300b/17309a/1730b0/1730b6 = one logical fn; fast leg iff len<=cap: [str+0x10]=len, memcpy(buf,src,len) via J 9a1120, NUL; grow leg same heuristic. Interior thrower stub 1730b6 (call 169f30) recorded inside fragment 1730b0 family -- NOT separately rowed (interior/pad shape, cf. s119 173214).
   strlen fused leaf 172f90 (NO-.pdata gap, E8/E9/qword x0): r8=-1; loop inc/cmpb (rdx+r8),0; jmp 172fb0. Inlined-only (172460 replicates the loop inline and tail-jumps to 172fb0 directly). Do NOT claim 172f90 merges into 172fb0 (distinct gap head).
   Thrower 169f30 sighted (NOT claimed): 17B .pdata self head: lea rcx,"string too long" @0x140ae78b8 (pefile-verified s120); call 95db00 (TI family cb5a10). A-lane.
   Stream cluster sighted-not-claimed (K-owned): basic_streambuf vt 0x140a99818 (COL bc0ad8), basic_filebuf vt 0x140a99898 (COL bc0750), basic_ios vt 0x140a99918 (COL bc04a0), basic_ostream vt 0x140a99928 (COL bc00d8) -- TDs pefile-verified s120; bodies 171070..172c40 range into K decode_png_file_to_rgba_buffer + K xsputn/xsgetn rows (SYMBOLS-K:1715c0/171726 stand). E adds NO rows there; full band census in e120_scan_out.txt. */
struct e_msvc_string_ops_s120 {
    void *buf_or_ptr;      /* +0x00: SSO buffer or heap ptr */
    uint64_t pad_08;       /* +0x08 */
    uint64_t size;         /* +0x10 (172e40 push_back increments) */
    uint64_t cap;          /* +0x18 (SSO cap 0xf) */
};

/* ---- worker-E session 121 (2026-12-09 20:5x UTC): pre-171070 run neighbours 0x1401708e0..0x140171070 (PNG decode wrapper 1708e0 + streambuf open/prime 170c10 + holder teardown 170f40 + lodepng State dtor/init pair 170ff0/170a90); K 1710d0 + E s117/s118 holder/vector rows endorsed stand ---- */
/* LodePNG State object (0x1a8 bytes; vptrs ae7980 State / ae79b0 LodePNGState, COLs bc0c28/bc09d8 TDs .?AVState@lodepng@@ / .?AULodePNGState@@ pefile-verified s121 -- slot+8 is DATA (0xb000000000) not a function, do NOT walk as MSVC vt): init 170a90 (gap leaf) zero-defaults {+0x2c=1, +0x30=1, +0x38=2, +0x3c=1, +0x40=0x800, +0x44=3, +0x48=0x80, +0x4c=1, +0x68/6c/70=1, +0x88=1, +0x90=6, +0x94=8, +0xc8=6, +0xcc=8, +0x1a0=1(err=0)}, vec @+0x98 (freed by 170ff0), subobj @+0xb8 (destroyed via 16cdf0 there). Dtor pair: base 169f60 (install ae79b0 + delete 0x1a8, sighted only) vs derived 170ff0 (install ae7980, free +0x98, zero +0x98/+0xa0, destroy +0xb8, overwrite ae79b0, delete -- chain overwrite shape). Decode: 1708e0 stages ae79b0 pair + calls walker 16f9c0 (3872B, sighted only; chunk dispatch IHDR/zTXt/tEXt/iTXt/pHYs, CRC table 0x140adf810, error ladder to +0x1a0) then rasterizer 16dd20 after bounds gates ([rsi]/[r14]<=0x1000) + stride 16c6c0 (K-cited) + alloc 9b6ab8; returns ebx error (0/0x38/0x53/0x5e). 16f4f0 (140B, sighted only, called by walker tail @170891) channel-count dispatch {0,2->1, 3->2, 4->3, 6->4} * bitdepth @[rdx+0x14] -- K stride cite stands. */
/* Streambuf holder (170c10 stack object; vt/data words ae7988=raw0xb000000000 data / a99808 ios_base COL bc0358 / a99918 basic_ios COL bc04a0 / ae7998 basic_istream COL bc0db8 / ae79d8 basic_ifstream COL bc0680 -- all pefile-verified s121 @-8 COL -> TD-RVA @COL+0xc -> name @TD+0x10): open/prime 170c10 = holder ctor (173540 E s117 shape) + filebuf-set 172d10 + open 172c40 (both unclaimed sighted) + TWO flag-prime legs (1721d0 probe + slot8 + 1734d0 reset + slot+0x50/slot+0x10, flag bit2 of [adj+0x70] gate; second-leg delta rdi) + byte-vec grow (173d60 E s117 resize endorsed via [rsi] {begin@+0,cursor@+8,cap_end@+0x10}) + append 1722c0. Teardown 170f40 walks adj chain backwards (ae79d8 -> 171e40 -> ae7998 -> a99918 -> a99808 -- last two stores back-to-back, final=vbase) then 95e0bc(rcx=rbx+0xb0 subobj). Facet-holder helpers 1721d0/1722c0 + 1734d0/173540 interplay is s118 E territory -- endorsed sightings only. */
struct e_lodepng_state_s121 { /* 0x1a8, framing only */
    void *vptr;            /* +0x00: ae7980 (State) -> ae79b0 (LodePNGState) */
    uint8_t pad_08[0x90];
    void *vec_98;          /* +0x98: freed by 170ff0 */
    uint32_t field_a0;     /* +0xa0: zeroed by 170ff0 */
    uint8_t pad_a4[0x14];
    uint8_t subobj_b8[0x50]; /* +0xb8: destroyed via 16cdf0 */
    int32_t err_1a0;       /* +0x1a0: walk error code (170a90 init=1?? actually 1) */
};

/* ---- worker-E session 122 (2026-12-09 20:53 UTC): pre-1708e0 run neighbours 0x14016ef70..0x14016f9c0 + walker callees sighted (LodePNG convert/Adam7/bitpack/text family; walker 16f9c0 sighted-only, K rows stand) ---- */
/* LodePNG pixel-convert family (sighting frame, NOT a claimed struct): convert orchestrator 16f4f0 (head 140B .pdata + continuation 16f57c 361B + canary epilogue 16f6e5 31B = one logical fn; channel dispatch on info[+0x10] {0,2->1,3->2,4->3,6->4} * bitdepth info[+0x14] = bpp; interlace gate info[+8]; zero-bpp early return 0x1f; walker 16f9c0 call site @0x140170891 result->[state+0x1a0]). Adam7 reconstruct 16f020 (1034B; >=8-bit byte-copy leg vs <8-bit bit-extract leg; stack pass tables @[rsp+0x98/0xb8/0xe0/0x120/0x160] from 16e190 (1069B sighted); static tables @0x140adfc10/@adf c30/@adf7d8/@adfdc8 pefile-verified s122, first dwords [8,8,8,4,4,2,2,0..]/[0,0,4,0,2,0,1,0..]/[8,8,4,4,2,2,1..]/[0,4,0,2,0,1,0..] -- xstep/ystep/pass-offset semantics K-lane, do NOT re-derive). Bitpack leaf 16f430 (head 46B + continuation 16f45e 114B incl epilogue @16f4d0; btr/bts gather-scatter). Pixel-copy 16ef70 (167B; row loop via 16ea70 (358B sighted) with [rsp+0x20]=cl first-byte). Text-chunk parser 16f710 (head 69B + continuation 16f755 551B + free-quad epilogue 16f97c 63B; error ladder 0x1e/0x48/0x4b/0x53/0x59; callees 16c330 utf8 (372B sighted) / 16ac90 vec-push (114B sighted) / 16cae0 text-insert (777B sighted) -- ALL sighted-only this session, NO rows). Walker 16f9c0 (3872B) + helpers 16c6c0 (NO-.pdata gap leaf between 16c631/16c7f0, K-cited stride)/16cdf0 (94B .pdata sighted)/16dd20 (138B .pdata sighted) remain K-lane; CRC table @0x140adf810 (256 dwords) pefile-verified s122. LodePNG State layout unchanged from s121 (0x1a8, +0x98 vec / +0xb8 subobj / +0x1a0 err). */
struct e_lodepng_info_s122 { /* info operand of 16f4f0 (rdx), framing only */
    uint8_t pad_00[0x08];
    uint32_t interlace_08;     /* +0x08: ==0 gate @0x16f594 */
    uint8_t pad_0c[0x04];
    uint32_t color_type_10;    /* +0x10: {0,2->1,3->2,4->3,6->4} @0x16f533-566 */
    uint32_t bitdepth_14;      /* +0x14: bpp multiplier @0x16f56c */
};
struct e_byte_vec_s122 { /* same {begin,cursor,cap_end} shape as s117 (16f710 [rsp+0x30]; cited sighted only) */
    uint8_t *begin;            /* +0x00 */
    uint8_t *cursor;           /* +0x08 */
    uint8_t *cap_end;          /* +0x10 */
};

/* ---- worker-E session 123 (2026-12-09 20:56 UTC): pre-16ef70 run neighbours 0x14016dd20..0x14016ef70 (LodePNG rasterise head 16dd20 + continuation 16ddaa/free-frag 16e0b1, Paeth predictor 16e100, Adam7 geometry 16e190, IHDR header parse 16e5c0 + cont 16e72f/validation 16e94b/error-epilogue 16ea12, scanline unfilter 16ea70 + tail-frag 16ebd6 + second-half 16ec2c); 16c570/16c640/16c6c0/16cdf0/16ce50/16ce90/16cf70/16d250/16d5e0/16db10 helpers sighted-only ---- */
/* LodePNG rasterise/convert cluster (sighting frame, NOT a claimed struct): rasterise 16dd20 (head 138B .pdata + continuation 16ddaa 775B + palette-free fragment 16e0b1 67B = one logical fn; head gates info-equality via gap-leaf 16c640 (0x14016c640..ret @c6b6: field compare {+0,+4,+0x10,+0x18..} + palette byte loop), equal leg byte-copy via gap-leaf output-size 16c6c0 (0x14016c6c0..ret @c754/c70c/c724/c73c: (((bpp-channels)*w*h +7)>>3) with channel dispatch {0,1->1,2->3,3->2,4->4? verbatim per-leg @c6c0} -- K-cited stride helper, sighted only, NO row; twin 16c760 is the w-only variant). Unequal leg: palette build 16ce90 (211B sighted) + three assemble legs (16-bit via 16db10 154B sighted, 8-bit via 16d5e0 1324B sighted, sub-byte via 16d250 197B + 16cf70 726B sighted). Caller 1708e0 @0x140170a0b (E s121) passes out-buf in rcx=[rdi], src rdx=rbx, info r8=&pair, w [rsp+0x20], h [rsp+0x28]; result -> [rbp+0xd0] @0x140170a10. Paeth predictor 16e100 (136B): signed-16 a/b/c, p=a+b-c, returns (u8)b if |p-a|,|p-b|,|p-c| min is a-side else (u8)l/u by pb<=pc @0x14016e149-174; sole caller unfilter tail-frag 16ebd6 @0x14016ebfd. Adam7 geometry 16e190 (1069B, zero calls): stack args w@[rsp+0x78]/h@[rsp+0x80]/bpp@[rsp+0x88], fills 8-pass width/height arrays ((x+7)>>3,(x+3)>>3,(x+1)>>2,>>1,>>0 cascades) + per-pass byte sizes (+0x08..+0x38) into three out structs; fed by §16f020 @0x14016f09c + 16f57c @0x14016f637 (E s122). IHDR header parse 16e5c0 (head 367B + cont 16e72f 540B + validation 16e94b 199B = one logical fn; head: len==0/r9==0 -> 0x30, len<0x21 -> 0x1b @[state+0x1a0], 16cdf0(state+0xb8) + zero subobj {+0x10=6,+0x14=8} @0x14016e623/63a, PNG sig 8B -> 0x1c, "IHDR" -> 0x1d; cont: BE32 w/h decode -> *out_w/*out_h @0x14016e750/772, info fields {bitdepth@+0x14,color@+0x10,comp@+0,filt@+4,interl@+8}, CRC32 unrolled @0x14016e7bf-920 vs table 0x140adf810 (mismatch -> 0x39 @0x14016e922); validation: color-type/bitdepth gates -> 0x20/0x21/0x22 + comp/filt/interlace gates -> 0x1f/0x25, error epilogue 16e930 (interior of 16e72f range tail, mislabel risk -- do NOT row separately). Caller walker 16f9c0 @0x14016fa21 result->[state+0x1a0]. Scanline unfilter 16ea70 (head 358B + tail-frag 16ebd6 86B + second-half 16ec2c 835B = one logical fn; filter byte dispatch {0 copy@16ef42,1 Sub@16eedf,2 Up SIMD paddb@16ee00,3 Avg@16ec92,4 Paeth@16eac4+16ebd6+16e0b1-tail?,default 0x24@16eab2}; per-leg guard [stack+0x68]=rowlen-cap vs rdi @0x14016ebc5/ec51 ecd0/ed42/ef01 style; sole caller 16ef70 @0x14016efe2 (E s122) per-row with [rsp+0x20]=first-byte. Error codes recorded verbatim (0x1b/0x1c/0x1d/0x1f/0x20/0x21/0x22/0x24/0x25/0x30/0x39) -- do NOT renumber. LodePNG State layout unchanged from s121 (0x1a8). */
struct e_lodepng_ihdr_s123 { /* info operand @state+0xb8 (rbx in 16e5c0), framing only */
    uint32_t color_type_00;    /* +0x00: @0x14016e78c ([rbx]=byte@data+0x1a) */
    uint32_t filter_04;        /* +0x04: @0x14016e794 (byte@data+0x1b) */
    uint32_t interlace_08;     /* +0x08: @0x14016e79c (byte@data+0x1c) */
    uint8_t pad_0c[0x04];
    uint32_t bitdepth_10;      /* +0x10: @0x14016e783 (byte@data+0x19) -- verbatim offsets, see cont decode */
    uint8_t pad_14[0x04];
    uint32_t field_18;         /* +0x18: zeroed @0x14016e632 */
};
struct e_lodepng_unfilter_s123 { /* 16ea70 operands, framing only */
    unsigned char *dst_rcx;    /* dst row */
    const unsigned char *src_rdx; /* src row +1 (caller) */
    const unsigned char *prev_r8; /* prev row or 0 */
    uint64_t rowlen_r9;        /* bpp-bytes per row from 16ef70 */
    uint8_t filter_stack60;    /* stack arg5 @0x60(rsp) -- 0..4 dispatch */
};

/* ---- worker-E session 124 (2026-12-09 21:0x UTC): pre-16dd20 run neighbours 0x14016c000..0x14016dd20 (zlib wrapper 16c330 + DEFLATE block 16c080 + adler32 16c270 + stored-copy 16c4b0 + free-quad frag 16c022; info copy 16c570 / info-equal gap 16c640 / info destroy 16cdf0; palette clears 16c7f0/16ca20 + insert 16c870 + recursive-free 16ce50 + build-entry 16ce90; text-kv insert 16cae0; put-pixel 16cf70 / get-pixel 16d250 / convert-block 16d5e0 / expand16 16db10); gap heads 16c6c0 out-size + 16c760 w-only size sighted endorsements only (K rows stand) ---- */
/* zlib/DEFLATE cluster (sighting frame): wrapper 16c330 (372B) -- cb stack-arg at [rsp+0x80] {+0x08 custom-inflate fn-ptr? no: +0x8 indirect-call ptr @0x14016c35e, +0x10 custom-inflate ptr @0x14016c3e4} dispatch; CMF/FLG validation (err 0x18/0x19/0x1a), local desc @[rsp+0x30] {begin@+0x30, len@+0x38/0x40} -> DEFLATE block 16c080 (495B); trailing BE32 adler check vs 16c270 (err 0x3a). Block reader 16c080: 3-bit header decode loop head @16c0c0 (jmp target @16c227), stored leg byte-align+BE16-len+0xffff-sum (err 0x15), dynamic leg via 16bc70 (sighted only; stack args {[rsp+0x28]=code, r9=&[rsp+0x88], r8=&[rsp+0x30], [rsp+0x20]=r12-bitlen} @0x14016c1e8-204), reserve via 16ac90 (sighted), final-block bit r13b gate @16c21a. Adler32 16c270 (multi-entry: head 16c270 25B + cont 16c289 143B + epilogue 16c318 15B; a-init=1 @16c27d, chunk cap 0x15ae @16c28e, pairwise byte sums, mod-65521 magic 0x80078071 @16c2e9/2fd, result (b<<16)|a @16c318). Stored-copy 16c4b0 (192B): BE32 len @in+0..3, total+12 @16c4f6, reserve 9ada48, copy in+4->out+4 (err 0x4d/0x53). Free-quad frag 16c022 (86B, fallthrough-only tail of preceding off-window fn): six 9aa8a4 frees of [rsp+0x38/40/48/58/60/68]. Error ladders recorded verbatim -- do NOT renumber. */
/* LodePNG info/palette/text cluster (info operand = state+0xb8 subobj, same as s123 e_lodepng_ihdr_s123 frame): info-copy 16c570 (193B): free old [dst+8] @16c585, zero +0x8/+0x10, 0x28B xmm copy @16c59d-b0, palette deep-copy alloc 0x400 @16c5bb-c0 + count*4 byte copy @16c5eb-61d (err 0x53). Info-equal gap 16c640 (head @16c640..ret 1 @16c6ae / ret 0 @16c6b4; NO-.pdata): dwords {+0,+4} always, {+0x1c,+0x20,+0x24} only when [+0x18]!=0 @16c64e-670, qword +0x10, palette bytes count=[+0x10]*4 @16c67c when nonzero -- s124 gap-row claim (s123 sighted-only; validator-risk framing stands). Info-destroy 16cdf0 (94B, E8 x5): free [+0x18], zero +0x18/+0x20, calls clears 16c7f0+16ca20, frees 3 strings at info+0xb8/+0xc0/+0xc8 (rbx+=0xb8 loop @16ce25-41). Palette clear-A 16c7f0 (28B head; arrays {[state+0x50], [state+0x58]}, count [state+0x48]) + clear-B 16ca20 (28B head; arrays {[+0x68],[+0x70],[+0x78],[+0x80]}, count [+0x60]) -- interior fragments 16c80c/16c847 (A) and 16ca3c/16caa2 (B) NOT rowed. Palette-insert 16c870 (4-entry logical head+conts 16c8e0/16c8f2/16c98d/16c9ed; arrays at +0x48/+0x50/+0x58, NUL-scan key/val copies, err 0x53). Recursive palette-free 16ce50 (60B, self-recursive E8 @16ce6a; 16 qword slots @node+0x00..+0x78). Palette-build-entry 16ce90 (211B): 4-channel bit-pack idx= b1+2*b0+4*b2+8*b3, node alloc 0x88 zeroed + [+0x80]=-1 sentinel, final [node+0x80]=index @16cf52. Text-kv-insert 16cae0 (777B): four lists at +0x60(count)/+0x68/+0x70/+0x78/+0x80, growth (count+1)*8+8, per-string NUL-scan+copy (key/val/val2/extra), err 0x53. Put-pixel 16cf70 (726B): color dispatch {0,2,3,4,6} x bitdepth {8,0x10,sub1/2/4} stores incl sub-byte bitfield @16d00c-34, palette-miss err 0x52 @16d181, epilogue 16d22b. Get-pixel 16d250 (3-entry logical head+16d315+16d359; color legs mirror put, sub-byte scale *0xff/div @16d359-362, transparency key zero-alpha writes, epilogue 16d5c0 interior). Convert-block 16d5e0 (1324B): bulk per-pixel loops mirroring put/get inline (color {0,2,3,4,6} x bd {8,0x10,sub}), out-stride 3+alpha-flag @16d634. Expand16 16db10 (3-entry logical head+16dbaa+16dc65; per-channel (hi*0x100+lo) BE16 expands @16db4e/dbe1/d87, transparency key compares vs [+0x1c/+0x20/+0x24] -> alpha 0/0xffff). Gap sizes sighted only: 16c6c0 out-size (E8 x4, K rows stand), 16c760 w-only size (E8 x8 walker IDAT-path, sighted). */
struct e_lodepng_info_s124 { /* info operand (rcx in 16c570/16c640/16cdf0; rbx+0xb8 in walker calls), framing only */
    uint32_t colortype_00;    /* +0x00 */
    uint32_t bitdepth_04;     /* +0x04 */
    void *palette_08;         /* +0x08: byte array, count*4 bytes (16c640 @16c689) */
    uint64_t palette_count_10;/* +0x10: qword count (16c640 compare @16c676; 16c570 copy loop bound) */
    uint32_t key_present_18;  /* +0x18: !=0 gates key compares (16c640 @16c64e) */
    uint32_t key_r_1c;        /* +0x1c: transparency key R (16db10 @16db6f) */
    uint32_t key_g_20;        /* +0x20 */
    uint32_t key_b_24;        /* +0x24 */
    uint8_t pad_28[0x20];
    uint64_t pal_count_a_48;  /* +0x48: palette list-A count (16c7f0) */
    void **pal_a_50;          /* +0x50: list-A ptr array A */
    void **pal_a_58;          /* +0x58: list-A ptr array B */
    uint64_t txt_count_60;    /* +0x60: text count (16cae0) */
    void **txt_68;            /* +0x68: text keys */
    void **txt_70;            /* +0x70: text vals */
    void **txt_78;            /* +0x78: text vals2 */
    void **txt_80;            /* +0x80: text extra */
    uint8_t pad_88[0x30];
    char *str_b8;             /* +0xb8: freed by 16cdf0 loop */
    char *str_c0;             /* +0xc0 */
    char *str_c8;             /* +0xc8 */
};
struct e_lodepng_palette_node_s124 { /* 0x88 node allocated by 16ce90 */
    void *slots_16[16];       /* +0x00..+0x78: child ptrs, idx 0..15 (16ce50 recursive) */
    int32_t index_80;         /* +0x80: -1 sentinel @16cf2b, else palette index @16cf52 */
    uint8_t pad_84[4];
};
struct e_zlib_cb_s124 { /* stack arg5 of 16c330 (rbx), framing only */
    uint32_t err_00;          /* +0x00: compared vs 0 @0x14016c441 */
    uint8_t pad_04[4];
    void *fn_08;              /* +0x08: indirect-call ptr @0x14016c35e (custom path) */
    void *fn_10;              /* +0x10: custom-inflate ptr @0x14016c3e4 */
};

/* ---- worker-E session 125 (2026-12-09 21:0x UTC): pre-16c022 run neighbours 0x14016ac10..0x14016c080 (zlib inflate helpers: vec grow pair 16ac10/16ac90, canonical-code build 16ad10, counting-sort builder 16aea0, fixed-tree fills 16b080/16b270, dynamic-Huffman header 16b330 + continuation 16b5a7, free tail 16bc18, inflate dispatcher 16bc70 + decode continuation 16bd20); 16c022 free-quad cited (s124, not re-claimed) ---- */
/* zlib inflate cluster (sighting frame): vec-grow pair (16ac10 elem-size-4 vs 16ac90 elem-size-1; shared {begin@+0x00, count@+0x08, cap@+0x10} vector shape, 1.5x growth via 9ada48, ret 1/0). Canonical build 16ad10 (tree {+0x10}=lengths [nsyms], {+0x18}=counts, {+0x1c}=nsyms, {[tree]=codes out}; 0x7fff sentinel fill, per-symbol bit-walk with 0x7fffffff node cap -> err 0x37). Counting-sort builder 16aea0 (tree {+0x08}=sorted-out, {+0x10}=order-in, {+0x18}=maxlen, {+0x1c}=nsyms; alloc nsyms*4 via 9b6ab8, temp vecs via 16ac10 x2 + 9a0e90 zeroing, histogram/prefix/assign, then 16ad10@b012; err 0x53). Fixed fills: 16b080 litlen (0x480 temp; bands 0..143=8 @bb5960, 144..255=9 @bb5990, 256..279=7 @bb5950, 280..287=8; [tree+0x1c]=0x120/[0x18]=0xf, then 16aea0) / 16b270 dist (0x80; len 5 @bb5930 x32; [0x1c]=0x20/[0x18]=0xf, then 16aea0). Dynamic header 16b330 head (631B) + 16b5a7 continuation (1649B) + free tail 16bc18: HLIT 5b / HDIST 5b / HCLEN 4b header reads (err 0x31 @b37e truncated, 0x32 @b56f HCLEN overflow, 0x53 alloc), CL order @0x140adef30=[16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15] (pefile-verified s125), 19 CL lengths -> CL tree via 16aea0, litlen/dist length decode loop (repeat codes 16/17/18 with caps 0xd/0xe/0xf @ba87/ba9d/baae, trunc 0x32 @bab3, bad 0x10 @bac8), copies to [lit+0x10]/[dist+0x10] + 16aea0 each. Dispatcher 16bc70 head (176B; btype stack arg; fixed->16b080+16b270 jmp 16bd20, dynamic->16b330 then err->16c022) + decode continuation 16bd20 (770B; lit<=0xff push inline grow, ==256 end -> 16c022, len/dist copy via tables @0x140adfcd0 (lenbits [0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5] + [1,1..] tail) / @0x140adfd50 (lenbase [0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13]) / @0x140adfcf0 (distbits) / @0x140adfc50 (distbase [1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,...]) pefile-verified s125; dist-too-far 0x12 @bee8, trunc 0x33/0x34 @bff5/bfee, grow-fail 0x53 @bfe7; sbb+0xb truncated err @bdad/c004 recorded verbatim (0xa/0xb by direction -- do NOT renumber)). Error ladders recorded verbatim -- do NOT renumber. */
struct e_zlib_bytevec_s125 { /* {begin,count,cap} operand of 16ac10/16ac90 */
    unsigned char *begin_00;    /* +0x00 */
    uint64_t count_08;          /* +0x08 */
    uint64_t cap_10;            /* +0x10 */
};
struct e_zlib_huftree_s125 { /* tree operand of 16ad10/16aea0/16b080/16b270 (rcx) */
    int32_t *codes_00;          /* +0x00: canonical codes out (16ad10) */
    uint32_t pad_04[1];
    int32_t *sorted_08;         /* +0x08: sorted symbols out (16aea0) */
    int32_t *lens_10;           /* +0x10: code lengths in (16ad10 @adae) */
    int32_t maxlen_18;          /* +0x18: max code length (16aea0 histogram bound @af90) */
    int32_t nsyms_1c;           /* +0x1c: symbol count (16ad10 @ad1e) */
};

/* ---- worker-E session 126 (2026-12-09 21:xx UTC): pre-16ac10 run neighbours 0x140169e90..0x14016ac10 (std exception/ios_base/streambuf scaffolding: exception copy ctors 169e90/169ee0/169f90/16a4b0 + scalar-deleting dtors 169f60/16a430/16a510/16ab20; string thrower 169f30; error_code equal 169ff0; system_error full ctor 16a070 + msg-only wrapper 16a9b0 + code-string wrapper cite 174170(E s116); runtime_error/system_error copy+v2/v3 16a2b0/16a320 + deleting dtors 16a1e0/16a230/16a280/16ab70; ios_base failure ctor 16a390 + flag setter 16aa70 + bad_cast ctor/failfast 16a460/16a490 + bad_locale throw 16a540 + locale facet dtor 16a5c0; streambuf sputc/sputn pairs 16a820/16a835 + alt 16a880/16a895 + repeat stubs 16a85a/16a8ba + write-range a/b 16a8e0/16a900 + holder dtor 16a920; a98540/a98560/a99738/a99770 dtor stubs+deleting twins 16a680/16a6d0/16a710/16a740/16a790/16a7c0 + held-facet release 16a6a0; ios vt holder dtors 16ab00/16abd0 + v3 wrapper 16aba0); gap stubs 169f50/169fe0/16a030/16a050/16a380 + callees 95c65c/95e2cc sighted only (NO rows); C 169e70 crt_fatal_failfast row stands untouched ---- */
/* std scaffolding cluster (sighting frame): exception object {vt@+0x00, msg-string@+0x08 (16B SSO: buf/cap/len), code-pair@+0x18 for system_error} -- copy ctors install exception vt 0xa97eb0, zero/copy string via 9a09f4, then re-stamp derived vt (a97ec8/a97ef0/a97f98/a99720 family). Scalar-deleting dtors: vt-stamp + optional sized-delete via gap thunk 95c65c (jmp 15a780) with sizes {0x1a8 exp-169f60, 0x28 runtime/system 16a1e0/16a230/16ab20, 0x10 system-16a430, 0x08 a98540-16a510, 0x10 a98560/a99738/a99770, 0x30 holder-16a920, 0x48 ios-16abd0} -- recorded verbatim, do NOT renumber/unify. system_error full ctor 16a070: {local what-string built from category message (vcall [vt+0x10]) + ": " separator 0x140ae78c8, steals into obj+8, stamps runtime_error vt a99680 then obj+0x18=code-pair}. Msg-only wrapper 16a9b0 builds SSO empty-prefix string from const 0x140bb5820 (16B pattern: qword0=0, qword1=0x0f00000000000000 then 1.0f tail -- framing only) + 172fb0 assign, then calls 16a070. ios_base failure ctor 16a390 (code==1 -> "iostream stream error" @ae79b8; else table 95e2cc). Flag setter 16aa70: mask 0x17, hit-test vs [+0x14], exception-mask gate r8b, bit->{badbit@ae7900/failbit@ae7930/eofbit@ae7918} strings. bad_cast 16a460 ("bad cast" @ae78e0 stored at obj+8), failfast 16a490 (TI cb5ca0). bad_locale 16a540: base-init 95d5c4 + zero-block +8..+0x60 + copy-or-throw ("bad locale name" @ae78f0 via 95db6c). Locale facet dtor 16a5c0: base 95df18 + six ptr frees +8..+0x58 + tail-jmp 95d63c. Streambuf facet pairs: sputc/sputn via facet at rcx+0x10 calling gap primitives 95e3d8 (16a820/16a835) vs 95e508 (alt 16a880/16a895); repeat stubs 16a85a/16a8ba are 14B rbx-spill rets (framing only). Write-range a/b 16a8e0(r9 dst)/16a900(stack dst): memcpy 9a1120 len=r8-rdx. Error ladders / string constants recorded verbatim -- do NOT renumber. */
struct e_std_exception_obj_s126 { /* std::exception-family operand (rcx in 169e90..16a540) */
    void *vt_00;              /* +0x00: 0xa97eb0 base -> derived stamps */
    uint8_t msg_08[0x10];     /* +0x08: pw_msvc_string (16B SSO) */
    uint64_t code_pair_18;    /* +0x18: system_error code dword (16a070 @a1bd movups from src) */
    uint64_t code_pair_20;    /* +0x20 */
};
struct e_std_error_code_s126 { /* error_code operand (rcx in 169ff0; rdx in gap 169fe0) */
    uint32_t value_00;        /* +0x00: error value (cmp @a01b) */
    uint8_t pad_04[4];
    void *category_08;        /* +0x08: category ptr, id at [cat+8] compared @a013 */
};
struct e_ios_base_holder_s126 { /* ios_base/streambuf holder operand (rcx in 16a920/16ab00/16abd0) */
    void *vt_00;              /* +0x00: 0xa99808 ios_base vt */
    uint8_t pad_08[0x10];
    void *buf_18;             /* +0x18: freed conditionally on [+0x20] sign (16a920) */
    int32_t state_20;         /* +0x20 */
    uint8_t pad_24[4];
    void *buf_28;             /* +0x28: freed @a95f */
};

/* ---- worker-E session 127 (2026-12-09 21:xx UTC): pre-169e90 run neighbours 0x140167c00..0x140169e90 (FFT/tile cluster: dispatch wrapper 167c00, tile gather/shuffle/scatter 167c60, twiddle-pair producer 1681e0, chunked transform 1683e0 (11 chunks), pow2 transform 169960 (5 chunks); std exception base run 169c60..169e40: base copy ctor 169c60, base dtor stubs 169ca0/169d80/169e40, scalar-deleting dtors 169ce0(exception slot0)/169d30(bad_alloc+runtime_error+bad_cast shared slot0)/169df0(bad_array_new_length slot0), bad_array_new_length literal ctor 169db0); C 169e70 crt_fatal_failfast cited only (row stands); gap leaf 169cc0 what() sighted only (NO row) ---- */
/* FFT/tile cluster (sighting frame): terrain-grid owner host 0x140165790 (unclaimed) stages (rcx=dstA [host+0xa0], rdx=srcB, r8d=[[host+0x90]] stride, r9d=[[host+0x98]] count) into tile fill 167c60 x2 @0x140165821/@0x1401658b2, which dispatches via wrapper 167c00 (bsf([obj+0x50])&1 -> 166450 even / 166a30 odd subdivision loops) then tail-jmps recursive splitter 0x140166b10. Tile kernel 167c60: 8x8-ish blocks (ceil div sar>>3), 24 precomputed dst offsets, movups+shufpd transpose via 0x200B stack tile, scatter 16B chunks; cookie via cb9010/95c3a0. Twiddle producer 1681e0: binary-reduction index (step 0x20) into sin/cos table @0x140adef80 (32B entries: i0=[1,0,0,0], i1=[cos(2pi/512)=0.99992470,~0,sin=0.01227154,~0] -- pefile-verified s127; step 2pi/512) + Horner poly (pi @adf7a0, coeffs adf7a8..adf7d0, scale 1/256 @bb42d0, sign 1.0/-1.0 @bb4640/bb5250). Chunked transform 1683e0: null->-1, n==1->[buf]=(1.0f), pow2->tail-jmp 169960, else per-block 1681e0 + butterfly (16B double pairs) + cvtpd2ps float narrowing + sign-xor mask 0x8000000080000000 @bb6380. Pow2 sibling 169960: (1.0f,-0.0f) init, n==2 literal pair (0x3f3504f3/0xbf3504f3 @c27), bit-reversal gathers from @0x140ade900 (32B complex-double rows, first elem 1.0 + pi-derived) / @0x140aded20 (0.5 halves) indexed by (32-bsf(n)), staged addpd/mulpd butterflies with sign mask @0x140ade8f0. Exception base run: vtables a97eb0 exception (COL bc0040)/a97ec8 bad_alloc (COL bc08b8)/a97ef0 bad_array_new_length (COL bc0a80) pefile-verified s127 (TD names at COL+12 RVA-see TYPES notes); sized-delete 0x18 via gap 95c65c for all three deleting dtors -- recorded verbatim, do NOT renumber/unify; literal msg "bad array new length" @ae78a0 (169db0), gap what() default "Unknown exception" @ae7888 (169cc0, sighted). */
struct e_fft_complex_f64_s127 { /* 16B element in 1683e0 buffer (rcx) */
    double re_00;
    double im_08;
};
struct e_fft_complex_f32_s127 { /* 8B element out of 169960 / narrowed leg of 1683e0 */
    float re_00;
    float im_04;
};
struct e_sincos_entry32_s127 { /* 32B table entry @0x140adef80 (1681e0) */
    double cos_00;            /* +0x00 */
    double pad_08;            /* +0x08: ~0 (1e-17 noise) */
    double sin_10;            /* +0x10: sin(2*pi*i/512), i0=0 */
    double pad_18;            /* +0x18: ~0 */
};
struct e_std_exception_base_s127 { /* std::exception base operand (rcx in 169c60..169e40) */
    void *vt_00;              /* +0x00: 0xa97eb0 base -> a97ec8/a97ef0 derived */
    uint8_t msg_08[0x10];     /* +0x08: pw_msvc_string (16B SSO) */
};

/* ---- worker-E session 128 (2026-12-09 21:xx UTC): pre-167c00 run neighbours 0x1401660d0..0x140167c00 (terrain dispatch+butterfly cluster: indexed kernels 1660d0 (8pt) / 1662e0 (6pt), even/odd dispatch loops 166450/166a30, block kernels 166590 (8-float scalar) / 1666a0 (4-vector) / 1667b0 (8-vector), recursive splitter 166b10 (3 chunks); gap leaf 166540 (4-float add/sub) sighted only (NO row); wrong-arg-size callees 165a90/165ca0/165eb0 sighted only (NO rows)) ---- */
/* terrain butterfly cluster (sighting frame): dispatch wrapper 167c00 (E s127, bsf parity) -> even 166450 / odd 166a30 loops stepping ctrl [r8+0x00]=baseA, rdx=baseB, [r8+0x28]=r9 pass-through, counts [r8+0x38]/[r8+0x40], stack mode esi from r9d; tail-jmp recursive splitter 166b10 (ctx+8 twiddle table r12, ctx+0x30 index table; n>0x80 -> 5 self-calls n/4+n/8 + combine; n==0x40 unrolled; n<=0x80 staged blocks with twiddle stride +0x60). Indexed kernels gather [grid_r8 + [idx_table_r9+k]*4] k in {0,8,0x10,0x18,0x20,0x28,0x30,0x38} (1660d0) / {0,8,0x10,0x18,0x30,0x38} (1662e0) and scatter to [dst_rcx + src_idx*4(+0x20..0x30 leg)]. Block kernels read contiguous [rdx+0..] (8 floats / 4vec / 8vec) and write [r8+0..] with trig-const mulps ladder {ade7f0=[1,1,s,s], ade800=[0,0,-s,s], ade810=[1,1,c8,c8], ade820=[0,0,-s8,s8], ade830/ade840} s=sqrt(1/2)=0.70710677, c8=cos(pi/8)=0.9238795, s8=sin(pi/8)=0.38268343 (pefile-verified s128) + sign-xor masks bb6350 (0,-0.0,...) / bb5860 (-0.0,0,-0.0,0,...) selected by stack mode in indexed kernels. Wrong-arg-size callees (sighting only, census s128): 165a90 E8 x2 (16649a/166a7a, 523B) / 165ca0 E8 x2 (1664fb/166ada, 523B) / 165eb0 E8 x1 (166a97, 530B) -- all called (dst, idx-pair, grid, mode) but bodies are 3-arg-class kernels; do NOT claim arity without host framing. Gap leaf 166540 (movss [rdx+8]/[rdx+0xc]/[rdx]/[rdx+4] add/sub pair -> [r8+0..0xc], 64B incl padding, NO-.pdata, census x0): sighted only, cf. s122-s127 gap stance. */
struct e_terrain_ctrl_s128 { /* ctrl operand (r8 in 166450/166a30) */
    void *base_a_00;          /* +0x00: [r8] baseA ptr (rbx/rdi) */
    uint8_t pad_08[0x20];
    void *pass_r9_28;         /* +0x28: [r8+0x28] -> r9 pass-through @166478/a58 */
    uint8_t pad_30[8];
    uint64_t count_a_38;      /* +0x38: [r8+0x38] loop-A count */
    uint64_t count_b_40;      /* +0x40: [r8+0x40] loop-B count */
};
struct e_terrain_ctx_s128 { /* ctx operand (rcx in 166b10) */
    uint8_t pad_00[8];
    void *twiddle_08;         /* +0x08: [rcx+8] -> r12 twiddle base */
    uint8_t pad_10[0x20];
    void **index_30;          /* +0x30: [[rcx+0x30]+idx*8] twiddle-index table */
};
struct e_terrain_quad_f32x4_s128 { /* 16B float-quad element (block kernels / indexed gathers) */
    float v_00;
    float v_04;
    float v_08;
    float v_0c;
};

/* ---- worker-E session 129 (2026-12-09 21:xx UTC): pre-1660d0 run neighbours 0x140165120..0x1401660d0 (ocean-wave thread cluster: run 165120, dtor 1656c0, fill-dispatch 165790, ctor 1658f0; indexed butterflies 165a90 (forward order) / 165ca0 (reversed order) / 165eb0 (full form, in-body cmov picks); handler-factory callee 0x1401644f0 sighted only (NO row)) ---- */
/* ocean-wave field cluster (sighting frame): wave field obj (rcx in 165120/1656c0/165790, alloc 0xd0 in 1658f0) holds handler table [obj+0x80] (ptr array, count [obj+0x88], ctor fills 2 slots via factory 0x1401644f0), stride/count arrays [obj+0x90]/[obj+0x98] (u64 per handler, ctor inits [ptr]=0x40), data buffer [obj+0xa0] (0x8000 alloc in ctor), count [obj+0x50] (rsi in 165120), base offset [obj+0xb8] (rbx in 165120), fill fnptr [obj+0x60]=165790, dtor fnptr [obj+0xb0]=1656c0 -- method ptrs stored in-object (no vtable). Run 165120: three scalar float-quad butterfly passes over [obj+0x50] floats in-place on [obj+0xa0] with vcall *0x60 between passes. Fill 165790: per-handler [handler vt+0x60] on strided slices then E s127 167c60 tile scatter. Dtor 1656c0: dedup walk O(n^2) over [obj+0x80] vs [obj+0x90] uniques + vcall *0xb0 per unique, then frees all four arrays. Indexed butterflies (165a90/165ca0/165eb0): dst rcx, src-idx pair rdx {rbx=[rdx], rdx=[rdx+8]}, grid r8, index table r9 (8 qwords), mode stack [rsp+0xa0] selects sign masks bb5860/bb6350 + const rows ade8b0/ade7b0 (165a90/165ca0 entry cmov; both [s,s,s,s]) or ade8e0/ade7e0 + ade8d0/ade7d0 (165eb0 in-body cmov) -- pefile-verified s129. Arity RESOLVED (s128 "wrong-arg-size" superseded: r9 read throughout). Below-window callees sighted only (NO rows): 0x1401644f0 handler factory (1658f0 @165a38), 0x1409aa89c/0x1409aa8a4 alloc/free primitives, 0x1409b6ab8/0x1409b6adc/0x1409b6ac0 CRT allocators. */
struct e_wave_field_obj_s129 { /* wave-field object operand (rcx in 165120/1656c0/165790; 0xd0 alloc in 1658f0) */
    uint8_t pad_00[0x50];
    uint64_t count_50;          /* +0x50: float count for run passes (rsi in 165120) */
    uint8_t pad_58[8];
    void *fill_fn_60;           /* +0x60: 165790 fill fnptr (stored in ctor @16591f) */
    uint8_t pad_68[0x18];
    void **handlers_80;         /* +0x80: handler ptr array (ctor 2 slots; run/dtor walk) */
    int32_t handler_count_88;   /* +0x88: handler count (ctor =2) */
    uint8_t pad_8c[4];
    uint64_t *strides_90;       /* +0x90: per-handler stride array (ctor [0]=0x40) */
    uint64_t *counts_98;        /* +0x98: per-handler count array (ctor 0x1000/stride) */
    float *data_a0;             /* +0xa0: data buffer (0x8000 alloc) */
    uint8_t pad_a8[8];
    void *dtor_fn_b0;           /* +0xb0: 1656c0 dtor fnptr (stored in ctor @165939) */
    uint64_t base_b8;           /* +0xb8: base offset (rbx in 165120) */
    uint64_t len_c0;            /* +0xc0: [obj+0xc0] read in run head @16513c (sighted only, semantics unproven) */
};
struct e_terrain_idx_pair_s129 { /* src-idx pair operand (rdx in 165a90/165ca0/165eb0) */
    int64_t dst_idx_a_00;       /* +0x00: [rdx] -> rbx/r11 scatter base */
    int64_t dst_idx_b_08;       /* +0x08: [rdx+8] -> rdx/r10 scatter base */
};

/* ---- worker-E session 130 (2026-12-09 21:25 UTC): pre-165120 run neighbours 0x1401644f0..0x140165120 (handler factory 1644f0 (pow2 vs non-pow2 tail to 164730; small-stride run-fnptr picks 166540/166590/1666a0/1667b0), dtor 1646c0, wave-handler ctor 164730 (0xd8, chunked-FFT twiddle init, mode<0 -> run-B 164b80 else run-A 165120), run-B alt scalar 164b80 (twin of 165120); below-window 163d10/163ac0/163850/163cc0 sighted only (NO rows)) ---- */
/* handler/wave cluster (sighting frame): stride factory 1644f0(rcx=stride, stack arg5): stride<2 -> 0; non-pow2 (rcx&(rcx-1)!=0) tail-jmps 164730 with edx=-1 (164730 then picks run-B 164b80 + inner 1644f0(ceil_pow2(2*stride))); pow2 -> 0xd0 alloc, [obj+0x50]=stride, [obj+0xb0]=163cc0 fnptr, >=0x20: 163d10(obj,stride,-1) init, [obj]=163ac0(stride), [obj+0x28]=163850(stride), counts [obj+0xc8]=stride/3-ish (div3 via mul 0xaaaaaaaaaaaaaaab shr), [obj+0x38]=ceil/2-ish, [obj+0x40]>>1, [obj+0x60]=167c00 dispatch; <0x20: [obj+0x60] = {2:166540 gap, 4:166590, 8:1666a0, else:1667b0}. Wave-handler ctor 164730(rcx=stride, edx=mode): 0xd8 alloc, [obj+0xb0]=1646c0, [obj+0x50]=stride, [obj+0x88]=1, [obj+0x80]=&obj+0xd0, [obj+0x60]=(mode<0?164b80:165120); rbx=2*stride, rbp=pow2-ceil(rbx); inner[0]=1644f0(rbp); bufs [obj+0xb8]=alloc(stride*8), [obj+0xc0]=alloc(rbp*8), [obj+0xa0]=alloc(rbp*16); tmp=alloc(rbx*8) -> fft_transform_chunked 1683e0(tmp,rbx) -> permuted gather into [obj+0xb8] (mod rbx indices) -> free tmp; scale 1.0f@bb434c/(float)rbp applied [obj+0xa0][0..1] + fill loop + zero tail; vcall [inner+0x60](inner,[obj+0xa0],[obj+0xc0]). Dtor 1646c0: frees [obj+0xc0]/[obj+0xb8]/[obj+0xa0] (9b6ac0), vcall *0xb0 on [obj+0x80][0], tail 9aa8a4(obj). Run-B 164b80: three passes over [obj+0x50] floats on [obj+0xa0] base [obj+0xb8], vcall *0x60 x3 total (@db0/@f52 + entry-family), zero-fill @d89 -- twin-variant of 165120 (s130 insn-diff 75/315). Below-window callees sighted only (NO rows): 0x140163d10 (2011B init), 0x140163ac0 (498B), 0x140163850 (612B), 0x140163cc0 (77B dtor fnptr stored [obj+0xb0]); CRT 0x1409aa89c/0x1409aa8a4/0x1409b6adc/0x1409b6ac0. */
struct e_wave_handler_obj_s130 { /* wave-handler operand (rcx in 1646c0/164b80; 0xd8 alloc in 164730, 0xd0 alloc in 1644f0 pow2 leg) */
    void *inner_00;             /* +0x00: 163ac0(stride) result (1644f0 @4578); [obj+0x80][0] array elem in 164730 */
    uint8_t pad_08[0x20];
    void *aux_28;               /* +0x28: 163850(stride) result (1644f0 @4588) */
    uint8_t pad_30[0x10];
    uint64_t count_38;          /* +0x38: ceil-div3/2-ish (1644f0 @45c5) */
    uint64_t count_40;          /* +0x40: count_38>>1 (1644f0 @45d3) */
    uint64_t count_50;          /* +0x50: stride (1644f0 @453f / 164730 @4780); run float-count */
    void *vt_58;                /* +0x58: [obj+0x58] (fill/run-vcall site @164b3f-family uses +0x60; sighted) */
    void *run_fn_60;            /* +0x60: run fnptr -- 1644f0: 167c00 (>=0x20) / 166540 / 166590 / 1666a0 / 1667b0 ; 164730: 165120 (mode>=0) / 164b80 (mode<0) */
    uint8_t pad_68[0x18];
    void **handlers_80;         /* +0x80: handler ptr array (164730: &obj+0xd0 inline; run walks [0]) */
    int32_t handler_count_88;   /* +0x88: handler count (164730 =1 @478b) */
    uint8_t pad_8c[4];
    uint64_t *strides_mix_90;   /* +0x90: sighted only in 164730-adjacent framing (unproven this session) */
    uint8_t pad_98[8];
    float *data_a0;             /* +0xa0: twiddle/output buffer (9b6adc allocs in 164730) */
    uint8_t pad_a8[0x10];
    void *dtor_fn_b0;           /* +0xb0: fnptr -- 1644f0: 163cc0 @454a ; 164730: 1646c0 @4769 */
    uint64_t base_b8;           /* +0xb8: base offset (164b80 run; 164730 bufs) */
    float *buf_c0;              /* +0xc0: second buffer (164730 alloc; 1646c0 frees) */
    uint64_t count_c8;          /* +0xc8: div3 quotient (1644f0 @45a8) */
    void *inline_handler_d0;    /* +0xd0: inline 1-elem handler slot (164730 [obj+0x80]=&this+0xd0) */
};

/* ---- worker-E session 131 (2026-12-09 21:33 UTC): pre-1644f0 run neighbours 0x140163580..0x1401644f0 (index-table producers 163580 recursive / 1636a0 scalar quad emitter / 163850 aux / 163ac0 main+sort, handler dtor 163cc0, handler init 163d10 (pow2 FFT 169960 + gather/shuffle into [obj+8]); gap leaf 163560 int3-compare + B profiler 163310..163550 sighted/cited only (NO rows)) ---- */
/* handler-init cluster (sighting frame): stride factory E s130 1644f0 (stride>=0x20) calls 163d10(obj,stride,-1) -> eax!=0 fail; then [obj]=163ac0(stride) (main index table, sorted B leg undoubled into A), [obj+0x28]=163850(stride) (aux index table); [obj+0xb0]=163cc0 dtor fnptr. 163850 loop1/3 call scalar emitter 1636a0(&cursor, stride, idx, bsf(stride>>3)) writing 0x20/record quads (8 int64) with negative->+stride fixup + doubling; loop2 inline-SIMD 8-store variant (bb58b0=[1,1,1,1]<<(bsf), bb5900=[0,2,1,3] pattern). 163ac0 seeds [B+0x10..0x38]={2*w,8,w,-w,0x10,0x18} (w=1<<(bsf-4)), bsf>5 recursion via 163580 x2/level into B slots, step-2 negative fixup, sort via 9af510(B, stride>>3, 0x10, gap-cmp 163560), A[i]=2*B[2i+1]. 163d10: r14=bsf(stride>>3); sign pair xmm6 from -0.0f@bb4e60 by r9d sign; [obj+8]=alloc(((1<<r14)*3-5)<<6,0x20), [obj+0x30]=alloc(8*r14); FFT buf n=8*2^r14 -> E s127 169960; per-level r12<r14 loop: [obj+0x30][r12]=(cursor-[obj+8])>>3, level0 gather/scatter (0x20 stride) or level>0 3-alloc gather/scatter into [obj+8], edi*=2 / esi>>=1; outputs [obj+0x58]=[obj+8]-tail ptr, [obj+0x48]=r14. Gap leaf 163560 (NO-.pdata): int3 compare ([rcx] vs [rdx] -> -1/0/1), passed as sort cmp to 9af510 -- sighted only. Constants pefile-verified s131: bb5900=[0,2,1,3], bb58b0=[1,1,1,1], bb4e60=-0.0f. Below-window callees sighted only (NO rows): 0x1409b6ab8/0x1409b6adc allocs, 0x1409aa8a4 free, 0x1409b6ac0 free, 0x1409af510 sort, E s127 0x140169960 fft_transform_pow2_inplace (cited). */
struct e_handler_obj_s131 { /* handler operand (rcx in 163cc0/163d10; 0xd0 alloc in E s130 1644f0) */
    void *main_table_00;        /* +0x00: 163ac0(stride) result (1644f0 @4578); freed 9aa8a4 in 163cc0 @163cfb */
    uint8_t pad_08[0x20];
    float *data_08;             /* +0x08: 163d10 tables buffer ((1<<r14)*3-5)<<6 alloc; freed 9b6ac0 in 163cc0 @163ce0; ALSO ndi alias [obj+8] in 163d10 head */
    uint8_t pad_10[0x18];
    void *aux_table_28;         /* +0x28: 163850(stride) result (1644f0 @4588); freed 9aa8a4 in 163cc0 @163cee */
    uint8_t pad_30[0x18];
    uint64_t count_48;          /* +0x48: r14=bsf(stride>>3) (163d10 @1644d3) */
    uint64_t stride_50;         /* +0x50: stride (1644f0) */
    void *tail_58;              /* +0x58: [obj+8] tail ptr after init loop (163d10 @1644c7) */
    uint8_t pad_60[0x4c];
    void *dtor_fn_b0_alt;       /* +0xb0: 163cc0 fnptr (1644f0 @454a); cf. E s130 1646c0 alt */
};
struct e_index_quad_s131 { /* 0x20 index-quad record (1636a0 emitter / 163850 cursor records) */
    int64_t idx_00;
    int64_t idx_08;
    int64_t idx_10;
    int64_t idx_18;
};

/* ---- worker-E session 133 (2026-12-09 21:xx UTC): entry+0x38 writer hunt closed negative ----
   Host tile entry stride-0x270 array is at [host+0x40] cap@[host+0x48] off@[host+0x4c]
   (idx = (off+row)%cap, entry = base + idx*0x270; imul $0x270 sites in 589730 x28 /
   57da40 x17 / 584a80 x12 -- entry+0x38 double is READ at 5 sites in 589730
   (@0x1405898c6/8924/8a7f/89ea8/8a645 movsd [entry+0x38] with [entry+six regs] SIB),
   copied into every created holder +0x18 by ctor 572260, and compared against
   owner-elem +0x48 with 8000.0/40000.0 windows -- but NEVER stored by any
   SIB-aware-verified instruction binary-wide (movsd-store 438 hits / movq-store
   ~800 hits all decode to stack locals, other structs (7425a0 task+0x38 @0x14074612e
   is the serializer TASK not an entry), or vanilla fields; the s8 "no movsd store"
   claim was INCORRECT in method (disp8-only scan missed SIB forms) and is CORRECTED
   here with full SIB-aware coverage incl. 16B movups/movaps covering +0x38 from
   +0x28/+0x30). Entry array allocation (mirrors the 0x930 large-tile case @0x140570800
   where +0x840+0x38 is zeroed @0x1405708c9): no mov-ecx 0x270 hits in tile range;
   the array is most plausibly zero-initialised by the host ctor / calloc path
   (unfound statically; needs Ghidra field-xref or Wine watchpoint). Consequence:
   entry+0x38 is constant for the session (0.0 if zero-init) unless an indirect/
   computed-base writer exists -- holder +0x18 doubles inherit it verbatim and
   572640's translation never depends on it beyond that copy. DO NOT re-census
   without a new addressing form. */
struct e_host_tile_entry_270_s133_delta {
    uint8_t _pad_00[0x38];
    double entry_value_38;   /* +0x38 READ-ONLY in static evidence (s133);
                                writers: NONE found (see note above) */
};

/* ---- worker-E session 134 (2026-12-09 21:43 UTC): 5842b0 claimed; entry-array allocator hunt bounded-negative ----
   0x1405842b0 (NEW E row s134, 1991B .pdata self) = seabed/ocean-floor sampling legs
   run inside build_tile_placement_table 0x14057da40 (sole E8 caller @0x1405841c5,
   gated r14b). Host tile-entry array access idiom (third full decode of the ring):
   entry = [host+0x40] + (([host+0x4c] divl [host+0x48]) idx)*0x270 -- with edx
   zeroed @0x1405842ea the first leg's idx is 0 %cap (recorded verbatim), second
   leg @0x1405848a1-a9 uses eax=[host+0x4c] without the zero (edx still 0 from
   xor @4842? eax loaded after divl setup -- idx shape recorded at dump lines).
   Sampler legs call 2c48f0(entry+0x88 container) x3 @0x14058444e/979/9c2 and
   helper 3116b0(&pair, arg2, h1, h2) x6 @0x14058449c/56b/61c/6cd/77d/a0a.
   Helper 3116b0 (685B .pdata self 0x1403116b0..0x14031195d, SIGHTED ONLY):
   builds spatial index via 8e7790(rcx=[arg4+0x208],rdx=&local,r8=&localpair)
   @0x140311721 over the arg2 container @+0x208, then per-elem dist2 vs
   pair doubles thresholds DBL_MAX@bb4e50 / 10000.0@bb49d0 (f64 pefile s134) --
   nearest-hit query shape; owner unclaimed (A/B lane).
   266700 (SIGHTED ONLY): 25B NO-.pdata leaf @0x140266700: al = ([0x140cfe3aa]!=0 &&
   [0x140cfe3ab]!=0) -- the same two feature bytes 5842b0 gates leg B on
   @0x1405844a1-b5 (cmpb cfe3aa/aaab direct). Twin at 0x140266720 gates
   cfe3ac/cfe3ad. Do not row (F/B lane).
   CORRECTION to s133 scan wording: the [reg+0x38] hit at 0x140584a34 inside
   5842b0 is `mov 0x38(%r11),%rsi` epilogue restore (r11 = rsp+0x100 frame top),
   NOT an entry+0x38 reader; 5842b0 never touches entry+0x38. s133's entry+0x38
   census conclusion (no static writer; readers only in 589730/579670/57afc0/
   57b280) STANDS -- 5842b0 is simply removed from the reader list (it was
   listed as sighting only there, no row depended on it).
   Entry-array allocator hunt (s134, bounded negative): SIB-aware disp32
   store census for [host+0x64b8/+0x64c0/+0x64c4] (the world-object ring
   {buf@+0x64b8 cap@+0x64c0 head@+0x64c4} used by c_script_operators getters)
   found ZERO stores binary-wide (48/49/4c/4d 89 mod=10 disp32 scan) -- the
   array pointer is never written by a direct disp32 store; owner-init +
   at most one indirect/constructor-memset path remains (needs Ghidra
   field-xref / Wine watchpoint). The [reg+0x40] mov-store census in
   56-61xxxx owners (25 owners, e134_scan3_out.txt) is dominated by
   unrelated structs; the only 5842b0-adjacent imul-270 owner carrying a
   +0x40 store is 5887f0 (store is a 0x80-stride matrix fill
   @0x140588a5c-a97: movabs 1.0 @+0/+0x28/+0x50/+0x78, r11=0 elsewhere incl
   +0x40/+0x48 -- per-node temp matrix, NOT the entry array; 5887f0 itself
   sole E8 @0x14074205d in scene_load_build_and_finalize 741cf0 with
   rcx=&world+0x6478 -- B/E s1 cited, frame only here). 5887f0's matrix
   fill zeroes +0x40/+0x48 of its temp nodes but that object is not the
   host tile-entry array ([host+0x40] in 5842b0 is read at @0x140584433/
   5848d7 from r14=host, never stored in 5842b0 or 57da40-chain census).
   CONSEQUENCE unchanged: entry-array allocation site still unfound
   statically; entry+0x38 stays constant-0.0-if-zero-init (s133). DO NOT
   re-census either hunt without a new addressing form. */
struct e_host_tile_ring_world_s134 {
    uint8_t _pad_00[0x64b8];
    void *buckets_64b8;      /* [world+0x64b8] 0x270-stride tile entries (readers: 732f60/734710/732fb0 + 5842b0's host+0x40 twin) */
    uint32_t cap_64c0;       /* [world+0x64c0] ring capacity (divisor) */
    uint32_t head_64c4;      /* [world+0x64c4] ring head offset */
};
struct e_seabed_sample_pair_s134 { /* 5842b0 stack pair at [rsp+0x20] (rcx of 3116b0) */
    double x_00;             /* arg4lo*1000 cvt / fixed -20588.0@bb53c0 etc per leg */
    double y_08;             /* sample-derived (sampler result - rand terms) */
    double z_10;             /* arg4hi*1000 cvt / fixed -27988.0@bb53e0 etc */
};

/* ---- worker-E session 135 (2026-12-09 21:xx UTC): 5887f0 + 3116b0 claimed; creature spawn placement pass ----
   0x1405887f0 (1973B .pdata self ..588fa5, sole E8 @741cf0 fresh-scene heavy-flag block)
   = tile_entry_spawn_pass_place_creatures_from_template. Grid sweep: counters
   [rsp+0x40]/[rsp+0x3c] init 0xffff0600 (-65000) step 1000 to <65000 (130x130 cells).
   Per cell: entry via host ring [host+0x40] ((off+cl)%cap)*0x270, cl=(x>156000.0f@bb4de0);
   lookup 578e00(entry,{x,0,z}); hit -> walk hit+0x38 buckets stride-0xa0 ((head44+i)%cap40):
   [elem+0x80]==5 -> collect sel idx into ringA [rsp+0x20]; ==8 -> identity-matrix fill
   of 0x80 cell node + 32q copy. Then LCG-pick loop spawns 0x5e8 creatures via ctor
   536a80 (A/F) + insert 545bf0, obj+0xbc=[elem+0x84]; ringA swap-remove each spawn.
   Miss -> 10% rand spawn at rand offset (r/32767*2-1)*450.0f@bb4ca8, obj+0xbc=mod2fix.
   Constants pefile-verified s135: bb4640=1.0d, bb4d94=32767.0f, bb3f50=0.1f,
   bb434c=1.0f, bb4ca8=450.0f, bb5630={0,1.875}x2 lanes, bb60c0={0,0,0,1.875},
   bb4a98=156000.0d, bb4de0=156000.0f.
   0x1403116b0 (685B .pdata self ..31195d, E8 x6 all in 5842b0 E s134)
   = tile_heightpoint_nearest_insert_or_accumulate(pair,arg2,h1,h2). Spatial gather
   8e7790 over [arg2+0x208]; nearest payload within dist2<10000.0@bb49d0 accumulates
   h1 into payload+0x20/+0x24 floats (h2 unused there); else alloc 0x28 node
   {pair doubles @0/+8/+0x10, 1.0f->h2 @0x18, h1 @0x20/@0x24} + halo insert 8cbdc0
   (box pair+-h2d) pushed into arg2+0x1f0 ring. Mutating counterpart of pure sampler
   2c48f0. Corrects s134 'nearest-hit query' sighting (query only -- it writes).
   Adjacent sighting: 0x140588fd0 (246B self) = script-operators-shaped quantize +
   tail-jmp 578f80 (entry @5890c0); 0x1405890d0/0x140589160/0x1405891f0 undecoded
   neighbours -- NO rows. */
struct e_spawn_cell_elem_s135 { /* stride-0xa0 bucket elem in hit+0x38 array (r9 holder) */
    uint8_t _pad_00[0x60];
    double tf_60;               /* +0x60: copied to stack tf @+0x40 (588bd4) */
    double tf_68;               /* +0x68: (sighting -- copy reads +0x60/+0x70 only) */
    double tf_70;               /* +0x70: copied to stack tf @+0x50 (588bdc) */
    uint8_t _pad_78[8];
    int32_t purpose_80;         /* +0x80: 5=collect-spawn | 8=identity-fill else skip @588999 */
    int32_t field_84;           /* +0x84: -> creature obj+0xbc @588c78 */
};
struct e_heightpoint_node_s135 { /* 0x28 alloc in 3116b0 insert leg */
    double x_00;                /* +0x00: pair[0] */
    double y_08;                /* +0x08: pair[1] */
    double z_10;                /* +0x10: pair[2] */
    float h2_18;                /* +0x18: h2 (xmm7 store @311851; init 1.0f imm overwritten) */
    float acc0_20;            /* +0x20: h1 accumulate target (+=h1 @3117df found leg) */
    float acc1_24;            /* +0x24: h1 accumulate target (+=h1 @311800 found leg) */
};

/* ---- worker-E session 136 (2026-12-09 21:xx UTC): 588fd0/5890d0/589160 claimed; neighbours right of 5887f0 ----
   0x140588fd0 (246B .pdata self ..5890c6, E8 x2 both in 751d70 E s56)
   = tile_world_lookup_quantized_pair(host, pair). Quantizes pair doubles
   (v*0.001@bb4260+0.5@bb4580 -> floor 9d9728 -> *1000@bb4938/1000 -> +0.5 ->
   floor; cvttsd2si) into int pair at [rsp+0x80], entry via host ring
   ([host+0x40]+((gx*1000>156000.0f@bb4de0 ? [host+0x4c]+1 : [host+0x4c])%[host+0x48])*0x270),
   tail-jmp 578f80 tile_entry_lookup_by_coords (E s1). Standalone twin of
   734710 slot68 (E s81) -- s135 sighting CONFIRMED.
   0x1405890d0 (136B .pdata self ..589158, E8 x2: 5ddc50 G + 7ba0b0 unclaimed)
   = tile_world_any_entry_holder_present(host). Probes the 2 ring entries at
   [host+0x4c] over [host+0x40] cap [host+0x48]: per entry scans its +0x58
   ptr array (([entry+0x64]+i)%[entry+0x60], count [entry+0x68]) for *ptr==1;
   returns 1 on first hit else 0. No calls, no mutation.
   0x140589160 (144B .pdata self ..5891f0, E8 x4: 5e8ad0/5e9820/731380/732140 G)
   = tile_name_is_special_island_template(&str16). memcmp 9db4a0 vs
   "data/tiles/island_41_underwater_mining.xml"@b98e58 /
   "data/tiles/island_37_container_depot.xml"@b98e20; strstr-prefix (offset 0)
   vs "arctic"@b98f00 / "ice_shelf"@b98ed8 / "volcano"@b92830. Returns 1 on any
   hit. Callers gate on DLC bytes cfe3ac/ad and substitute consts
   200000.0@bb4aa8 / 114000.0@bb4a70 / 150000.0f@bb4ddc("track"-gated).
   0x140588fb0 (18B NO-.pdata leaf, E8 x1 @862838 in 85f6a0 dispatcher):
   comisd [rcx] vs 156000.0@bb4a98 seta -- threshold predicate, NO row (s135
   staging re-verified s136: rcx=&[rbp+0x8c0] pair, result -> r15d @86283d).
   0x1405891f0 (389B .pdata self ..589375): CONFLICT E pseudo_tile_process_two_entries
   vs I pseudo_tile_build_pass_through (CONFLICTS.md:729) -- body re-verified
   s136 (ebx 0..1 ring walk -> 5797b0 @589344 E9-free E8; callers 5ebd20/7b9d2c/
   86a4c0 census identical E+I). NOT re-claimed s136; arbitrator settles. */
struct e_tile_entry_subcontainer_probe_s136 { /* per-entry fields read by 5890d0 */
    uint8_t _pad_00[0x58];
    void *buckets_58;           /* +0x58: ptr array base */
    int32_t cap_60;             /* +0x60: ring capacity (divisor @58911d) */
    int32_t off_64;             /* +0x64: head offset added to idx */
    int32_t count_68;           /* +0x68: element count (inner bound) */
};
struct e_quantized_grid_pair_s136 { /* [rsp+0x80] buffer built by 588fd0 (rdx of 578f80) */
    int32_t gx_00;              /* +0x00: floor-quantized pair[0] */
    int32_t gy_04;              /* +0x04: floor-quantized pair[2] (pair[1] unused) */
};

/* ---- worker-E session 137 (2026-12-09 21:xx UTC): anchored run right of 589730 giant claimed ----
   0x14058ae50 (51B .pdata self ..58ae83, E9 x3 NO-.pdata thunk farms)
   = tile_str16_buckets_clear_if_present(obj). Guard [obj+8]!=0 and [obj]!=0,
   free [obj] via 9b6ac0 (B), zero [obj]/[obj+8].
   0x14058ae90 (18B .pdata self ..58aea2, E9 x3 NO-.pdata thunk farms)
   = tile_host_field10_tailcall_8b9f40(host). No-op frame, tail-jmp 8b9f40
   (sighted ring-clear owner, not claimed).
   0x14058aeb0 (39B .pdata self ..58aed7, E9 x59 NO-.pdata thunk farms)
   = tile_field18_ptr_clear_if_present(obj). Guard [obj+0x10]!=0, free via
   9b6ac0, zero [obj+0x18].
   0x14058aee0 (123B .pdata self ..58af5b, E8 x59 all in 584a80 E s134)
   = tile_str16_node_copy_with_grow(dst, src). Copies [dst]=[src], [dst+8]=
   [src+8]; pw_str_reserve 17ca10(dst+0x10, [src+0x1c]); if [src+0x1c]!=0
   crt_memcpy 9a1120(dst+0x10, [src+0x10], [src+0x18]+1); copies +0x18/+0x20..
   +0x22 bytes/+0x24. Distinct from pw_str16_assign_copy 17b450 (s103).
   0x14058af60 (285B .pdata self ..58b07d, E8 x2 both in 85f6a0 dispatcher)
   = tile_host_grid_window_flush_small(host, arg2, gx, gy). Calls 8b9c60
   (sighted 0x80 insert); 16B 0xff alloc (9b6adc + bb66a0 all-0xff pefile-
   verified s137); 3x3 bounds vs [host+0x68]/[host+0x6c] ((2*g+0xff) js / -3
   jge bails); enqueues 2103f0 (I) with {3,3}; frees local.
   0x14058b080 (160B .pdata self ..58b120, E8 x1 in 85f6a0 dispatcher)
   = tile_host_grid_full_flush(host, arg2). Calls 8b9d10 (sighted 4-slot
   clear); 0x40000 memset-0 buffer; enqueues 2102f0 (sighted only) with
   [host+0x68]/[host+0x6c]; frees local.
   589730 giant (5918B self ..58ae4e) + 589390/5894b0/5895a0/589680/5896e0:
   E-prior rows stand (census re-verified s137, endorsed-only, not re-claimed).
   589380 thunk: E prior row stands (NO-.pdata, E8 x1 @862f57 in 85f6a0). */
struct e_str16_node_fields_s137 { /* layout touched by 58aee0 copy + 58ae50/58aeb0 clears */
    void *buckets_00;         /* +0x00: freed+zeroed by 58ae50 when [obj+8]!=0 */
    int32_t cap_or_flag_08;   /* +0x08: guard dword of 58ae50; copied from src @58aefe */
    uint8_t _pad_0c[4];
    void *buf_10;             /* +0x10: reserved via 17ca10; memcpy dst @58af1e */
    int32_t len_18;           /* +0x18: copied @58af27-2f; +1 memcpy count @58af1b */
    int32_t cap_1c;           /* +0x1c: reserve arg @58af05; grow guard @58af0d */
    uint8_t flags_20[3];      /* +0x20..22: byte-copied @58af32-44 */
    uint8_t _pad_23;
    int32_t field_24;         /* +0x24: copied @58af47-4f */
};
struct e_tile_host_grid_dims_s137 { /* host fields read by 58af60/58b080 flush legs */
    uint8_t _pad_00[0x58];
    void *grid_58;            /* +0x58: lea passed as rdx to 2103f0/2102f0 legs */
    uint32_t dim68_68;        /* +0x68: bound A ([host+0x68]-3 cmp @58b001; r9d @58b0e5) */
    uint32_t dim6c_6c;        /* +0x6c: bound B ([host+0x6c]-3 cmp @58b011; [rsp+0x20] @58b0de) */
};

/* ---- worker-E session 138 (2026-12-09): anchored run right of 58b080 claimed ----
   58b120 (224B) = tile_host_grid_sweep_full_flush(host,arg2): 257x257 (edi/ebx
   -256..256) 8b9c60 sweep + 0x40000 flush via 2102f0 (same tail as 58b080).
   58b200 (45B) = tile_entries_advance_interp_transforms(host). Gate
   [host+0x80]<=0 -> epilogue 58b595 else fall-through.
   58b22d (872B) = tile_entries_sync_inner_transforms(host). Per-entry sync over
   host+0x70 ring (cap +0x78, head +0x7c, count +0x80); upsert leg vs advance
   leg (lerp + 1/60 step). 58b595 (24B) is this function's epilogue chunk.
   58b5b0 (548B) = tile_host_entry_b8_upsert_by_key(host,arg). 0xa8 nodes on
   host+0xb8 ring (buckets+0, cap+8, head+0xc, count+0x10 rel.; count cmp
   [host+0xc8]), key [arg+0x38]==[node+0xa0].
   58b7e0 (319B) = tile_host_entry_b8_remove_by_key(host,key). Remove-all on
   +0xb8 ring by [node+0xa0]; esi NOT decremented after removal.
   58b920 (751B) = tile_entry_upsert_70_by_key10_link(host,arg,arg3). 0x108
   nodes on host+0x70 ring (count [host+0x80]), key [arg+0x10]==[node+0x5c];
   link scan in [arg3+0x320] ring.
   58bc10 (407B) = tile_entry_append_88_from_arg(host,arg). 0x70 nodes on
   host+0x88 ring (count [host+0x98]), no search.
   58bdb0 (229B) = tile_entry_append_a0_from_arg(host,arg). 0x40 nodes on
   host+0xa0 ring, no search.
   58bea0 (295B) = tile_entry_remove_first_70_by_key10(host,arg). Remove-first
   on +0x70 ring by [arg+0x10]==[node+0x5c].
   58bfd0 (319B) = tile_entry_remove_all_88_by_key64(host,key). Remove-all on
   +0x88 ring by [node+0x64]==key (edx). esi dec+inc (net same). */
struct e_host_entry_rings_s138 { /* host (scene+0x17fe8) containers touched by s138 run */
    uint8_t _pad_00[0x70];
    void *buckets_70;         /* +0x70: ring A buckets (divl +0x78 @58b268/58b965) */
    int32_t cap_78;           /* +0x78: ring A capacity */
    int32_t head_7c;          /* +0x7c: ring A head offset */
    int32_t count_80;         /* +0x80: ring A count (gate @58b221; bound @58b945) */
    uint8_t _pad_84[4];
    void *buckets_88;         /* +0x88: ring B buckets (58bc10/58bfd0; count +0x98) */
    int32_t cap_90;           /* +0x90: ring B capacity (rel +8) */
    int32_t head_94;          /* +0x94: ring B head (rel +0xc) */
    int32_t count_98;         /* +0x98: ring B count */
    uint8_t _pad_9c[4];
    void *buckets_a0;         /* +0xa0: ring C buckets (58bdb0 appends 0x40 nodes) */
    uint8_t _pad_a8[0x10];
    void *buckets_b8;         /* +0xb8: ring D buckets (58b5b0/58b7e0; count +0xc8) */
    int32_t cap_c0;           /* +0xc0: ring D capacity (rel +8) */
    int32_t head_c4;          /* +0xc4: ring D head offset (rel +0xc) */
    int32_t count_c8;         /* +0xc8: ring D count (rel +0x10) */
};
struct e_entry_b8_node_0xa8_s138 { /* 0xa8 node created by 58b5b0, destroyed by 58b7e0 */
    void *link_00;            /* +0x00: link target set by 58b920-style scan; zero-init */
    double field_08;          /* +0x08/+0x10/+0x18: zero-init (copied from arg +0x10/18/20) */
    double m00_60;            /* +0x60: copied from arg+0x10 @58b79e; also 1.0 init @+0x28/0x50/0x78 */
    int32_t key_a0;           /* +0xa0: key ([arg+0x38] @58b794; cmp @58b60b) */
    int32_t field_a4;         /* +0xa4: copied from [arg+0x3c] @58b7b5 */
};
struct e_entry_70_node_0x108_s138 { /* 0x108 node created by 58b920, destroyed by 58bea0 */
    void *link_00;            /* +0x00: [arg3+0x320] match or 0 @58bbf5 */
    double field_08;          /* +0x08/+0x10/+0x18: copied from arg +0x18/20/28 @58bb2c-36 */
    double quat_38;           /* +0x38/+0x48: movups from arg+0x30 @58bb3b-43 */
    double mat_44_54_58;      /* +0x44/+0x54/+0x58: 1.0f/1.0/1.0 inits @58b9cb-de */
    int32_t key_5c;           /* +0x5c: key ([arg+0x10] @58bb08; cmp @58b96b) */
    uint8_t flags_100[2];     /* +0x100/+0x101: bytes from arg+0x40/41 @58bb47-55 */
};
struct e_entry_88_node_0x70_s138 { /* 0x70 node created by 58bc10, removed by 58bfd0 */
    int32_t key_00;           /* +0x00: copied from [arg+0x10] @58bcdd */
    int32_t key2_04;          /* +0x04: copied from [arg+0x14] @58bce2 */
    double m60_60;            /* +0x60: 1.0f qword init @58bc89; then overwritten by [arg+0x78] @58bd7c */
    int32_t rmkey_64;         /* +0x64: remove key field (cmp @58c021); = [arg+0x7c] copy @58bd82 */
    int32_t link_68;          /* +0x68: copied from [arg+0x48] @58bd88; -1 init @58bc91 */
};
struct e_entry_a0_node_0x40_s138 { /* 0x40 node created by 58bdb0 */
    double field_00;          /* +0x00: copied from [arg+0x10] @58be4a */
    int32_t field_34;         /* +0x34: copied from [arg+0x44] @58be44 */
    double one_30;            /* +0x30: 0x3f800000 qword init @58bdf4 (low float 1.0) -- then overwritten by [arg+0x40] @58be79 */
    int32_t field_38;         /* +0x38: -1 init @58bdfc; then [arg+0x48] @58be7f */
};

/* ---- worker-E session 139 (2026-12-09): anchored run continues right of 58bfd0 claimed ----
   58c110 (237B folded, 3 chunks ..58c13d/..58c1fc/..58c212)
   = tile_entry_remove_all_a0_by_key34(host,key). Remove-all on host+0xa0
   ring by [node+0x34]==key; sized-free 0x40; edi dec+inc (net same).
   58c220 (190B folded, 2 chunks ..58c240/..58c279)
   = tile_entry_70_find_and_update_by_key10(host,arg). Host+0x70 scan by
   [arg+0x10]==[elem+0x5c]; je -> 58c279 hit chunk.
   58c279 (101B chunk of 58c220, ..58c2de)
   = tile_entry_70_update_pos_from_arg. Found leg: [elem+8/10/18]->+0x20/28/30,
   widens [arg+0x14/18/1c]f->+8/10/18, movups [arg+0x20]->+0x38, [elem+0x58]=0.
   58c2e0 (191B folded, 2 chunks ..58c2fe/..58c34c)
   = tile_entry_70_link_refresh_by_key(host,key,arg3). Host+0x70 scan by
   [elem+0x5c]==key; hit -> [elem]=arg3+0x320-ring match by [elem+4]==key.
   58c34c (81B chunk of 58c2e0, ..58c39d)
   = tile_entry_70_link_refresh_hit_leg. Arg3-ring scan + [elem]=rdx @58c38b.
   58c3a0 (125B folded, 2 chunks ..58c3ba/..58c3fa)
   = tile_entry_70_clear_link_by_key(host,key). Host+0x70 scan; hit clears
   [elem]=0. Callers: 85f6a0 dispatcher (x3) + 5d9450/5dbe70 vehicle-load
   builders (58c2e0 only, rcx=[r15+0x78] host-view).
   Sighted only (NO rows): 58c420 (1657B .pdata self ..58ca99) bird/wildlife
   pose-name state builder over a +0x200 object (sitting_idle/taking_off/
   preening_idle/flapping/gliding/landing @b98f58/..fb8/fe0, b99020/48, b99558
   pefile s139; pi@bb4830/2pi@bb49d8/32767@bb4d94/-0.0@bb6380; 58d990 call
   @58c99d; E8 x1 @58fcc3 in 58f920); 58caa0 (3812B self) undecoded neighbour. */
struct e_entry_a0_node_0x40_s139 { /* 0x40 node created by 58bdb0 (s138), removed by 58c110 */
    double field_00;          /* +0x00: copied from [arg+0x10] @58be4a */
    int32_t field_34;         /* +0x34: copied from [arg+0x44] @58be44; REMOVE KEY (cmp [elem+0x34] @58c161) */
    double one_30;            /* +0x30: 0x3f800000 qword init @58bdf4; overwritten by [arg+0x40] @58be79 */
    int32_t field_38;         /* +0x38: -1 init @58bdfc; overwritten by [arg+0x48] @58be7f */
};
struct e_entry_70_node_0x108_s139 { /* 0x108 node (s138 struct) -- s139 touches */
    void *link_00;            /* +0x00: set by 58c2e0 scan @58c38b; cleared by 58c3a0 @58c3ff; zero-init by 58b920 */
    double pos_08;            /* +0x08/+0x10/+0x18: prev-pos; rewritten from arg floats @58c296-b8 */
    double pos2_20;            /* +0x20/+0x28/+0x30: prev copied from +8/+0x10/+0x18 @58c27e-92 */
    double field_38;          /* +0x38..0x47: movups from arg+0x20 @58c2d0; old -> +0x48 @58c2bd-c1 */
    float interp_58;          /* +0x58: 1.0f upsert @58bb5b; reset 0 by 58c279 @58c2c9 */
    int32_t key_5c;           /* +0x5c: key ([arg+0x10] @58bb08); scan key of 58c220/58c2e0/58c3a0 */
};
struct e_arg3_link_ring_s139 { /* arg3 object (+0x320) scanned by 58c2e0/58c34c */
    void *buckets_320;        /* +0x320: ring buckets (divl +0x328 @58c370) */
    int32_t cap_328;          /* +0x328: capacity */
    int32_t head_32c;          /* +0x32c: head offset */
    int32_t count_330;        /* +0x330: count */
};
/* ---- worker-E session 140 (2026-12-09): anchored wildlife cluster right of 58c3a0 claimed ----
   58c420 (1657B .pdata self ..58ca99) = wildlife_pose_state_build_from_template(obj,mode,arg).
   Builds six 0x30 pose nodes (sitting_idle/preening_idle/taking_off/gliding/flapping/
   landing @b98f58/fe0/fb8/b99048/b99020/b99558) into obj+0x258/260/268/278/270/280
   rings via 8bbd70; sets [obj+0x204/208], pose timers [obj+0x238/24c]=1.0, calls
   58d990(obj,0), then rand yaw -> [obj+8/0x18] doubles.
   58caa0 (3812B .pdata self ..58d984) = wildlife_state_tick_and_pose_select(elem,...).
   Sole caller G playlist_wildlife_spawn_scan @591379. Head gates [obj+0x208]+0x30
   and byte [obj+0x288]; name-match over 6 slots; FSM on [obj+0x200] (0 idle/1 fly/
   2 takeoff/3 glide) with vel [obj+0x210/214], pos doubles [obj+0x68/70/78],
   target [obj+0x290]; pose timer decrement/jitter legs; calls 58d990 x3.
   58d990 (528B .pdata self ..58dba0) = wildlife_state_set_and_yaw(obj,state).
   [obj+0x200]=state; per-state yaw/matrix rebuild (1752b0/175500/1773a0/1796e0) and
   pose [obj+0x220] sets (3->3, 2->4+rand400 timer, 1->2+unlink [obj+0x290],
   0->0+rand timer); shared tail [obj+0x224/23c/238/248/24c].
   58f920 (1022B .pdata self ..58fd1e) = wildlife_scene_spawn_pass(scene,arg).
   Reached only via D c_scene slot0 thunk 5f2e60 (E9 @5f2e67, scene+0xbd8).
   Per iter: rand%3 gate, habitat pick from [scene+0x38] ring, alloc 0x698 +
   ctor 2a6c50 + vt 0x140b0edf8 (slot0 58def0), field inits, 95c9f8 ring at
   obj+0x258, 16x 1778a0 subobjects at obj+0x298, ring append [scene+0x8],
   58c420(obj,habitat,scene+habitat*0xa8+0x50), [obj+0x290]=elem.
   Sighted only (NO rows): caller ctx 5912a0 (G-claimed spawn scan), D thunk
   5f2e60 (D-claimed), obj vt slot0 58def0 (103B self), helpers 2a6c50/1778a0/
   8bbd70/95c9f8/8e7fa0/8e2260/1752b0/1773a0. */
struct e_wildlife_pose_node_0x30_s140 { /* 0x30 node alloc'd x6 by 58c420, wrapped via 8bbd70 */
    int32_t field_00;         /* +0x00: -1 imm @58c4bd et seq. */
    float dur_04;             /* +0x04: duration f32 imm (4.0 sitting/preening/gliding, 24.0 takeoff, 30.0 flapping, 12.0 landing) */
    void *name_buf_08;        /* +0x08: str16 buf (17ca10 reserve, 9a1120 copy of literal) */
    int32_t name_len_10;      /* +0x10: name length dword (=[-0x31] cap-1) */
    uint16_t remain_18;       /* +0x18: remaining ticks u16 (0-init; decremented in 58caa0 @d77b; zeroed on state set) */
    uint8_t _pad_1a[6];
    void *field_20;           /* +0x20: 0-init qword */
    uint16_t field_28;        /* +0x28: 0xffff sentinel word */
    uint8_t _pad_2a[6];
};
struct e_wildlife_obj_0x698_s140 { /* 0x698 obj alloc'd by 58f920 (95ca68 @fae1), pose-init by 58c420 */
    double pos_08;            /* +0x08/+0x10/+0x18: yaw-derived doubles (58c420 tail / 58d990 matrix) */
    double pos2_20;           /* +0x20/+0x28/+0x30: [obj+0x30]=1.0 @ca46 */
    double wpos_68;           /* +0x68/+0x70/+0x78: world pos doubles (ctor 2a6c50 from elem; tick integrates) */
    void *link_290;           /* +0x290: linked neighbour elem (set @fcc8; unlinked in 58d990 edx==1) */
    int32_t state_200;        /* +0x200: FSM state (58d990 store; 58caa0 switch @cd29); byte-form [obj+0x200]=1 set on elem @fccf */
    int32_t mode_204;         /* +0x204: mode/set by 58c420 [obj+0x204]=edx; tested nonzero in 58f920 @f9e4 */
    void *arg_208;            /* +0x208: arg ptr (58c420 [obj+0x208]=r8); +0x30 count gates 58caa0 head */
    float vel_210;            /* +0x210/+0x214: velocity floats (58caa0 integrates; 58d990 yaw source) */
    float field_218;          /* +0x218: float (rand14/32767*200+300 @fb85-a5; compared vs y in 58caa0 @d47f) */
    int32_t timer_21c;        /* +0x21c: rand timer (58d990 edx==2: rand%400+200; edx==0: 0x12c+rand%0x384) */
    int32_t pose_220;         /* +0x220: current pose idx (0..5); decremented logic in 58caa0 tail @d730 */
    int32_t pose_prev_224;    /* +0x224: prev pose (58c420/58d990 [obj+0x224]=pose) */
    void *vt228_228;          /* +0x228: 0x140b9fbd8 (qwords 8de590/8d2880, pefile s140) @fbc0 */
    float field_244;          /* +0x244: 15.0f imm 0x41700000 @fbe4 */
    float field_250;          /* +0x250: 1.7f imm 0x3fd9999a @fbef */
    uint8_t field_254;        /* +0x254: byte 2 @fbfa */
    void *slot258_258;        /* +0x258..0x280 step 8: six pose-slot ptrs wrapped by 8bbd70 (58c420); ring alloc'd by 95c9f8 @fc33 */
    uint8_t lip_288;          /* +0x288: name-match flag (0-init @fc39; set 1 @cd15 when no slot matches; gates tail @d730) */
    void *subobjs_298;        /* +0x298: 16x 0x40-stride subobjects (1778a0 x16 @fc57-64) */
};
struct e_wildlife_state_obj_s140 { /* [obj+0x220..0x24c] pose-timer fields shared by 58c420/58caa0/58d990 */
    int32_t pose_220;         /* +0x220: current pose */
    int32_t pose_prev_224;    /* +0x224: previous pose */
    int32_t timer_21c;        /* +0x21c: countdown timer (rand ranges above) */
    uint32_t field_238;       /* +0x238: float-bits pair (1.0f 0x3f800000 stores -- shared-tail reset) */
    uint32_t field_23c;       /* +0x23c: zeroed qword @dd08 (mov r14=0) */
    int32_t field_248;        /* +0x248: zeroed (r14d) */
    uint32_t field_24c;       /* +0x24c: 1.0f */
};
/* ---- worker-E session 141 (2026-12-09): anchored run right of 58f920 claimed ----
   58fd20 (285B FOLDED owner, 3 chunks ..58fe3d) = tile_host_6f8_ring_upsert_by_triple(host,keys,arg5).
   host+0x6f8 ring (buckets+0 cap+8 head+0xc count+0x10) of 0x30 nodes; probe ANY-field
   match (ebp@+0x1c / esi@+0x20 / edi@+0x24) -- NOT triple-equality. Write leg copies
   arg5 qwords -> node+0/8/0x10, keys -> +0x1c/20/24, zero byte +0x18, 0x5a @+0x28.
   58fd5c probe + 58fda8 alloc are folded chunks of 58fd20 (NO separate functions).
   Grow leg uses B ring30_realloc_capacity 8e5280 (max(2cap,0x20)) -- B-canonical.
   58fe40 (849B .pdata self ..590191) = playlist_wide_spawn_and_place(host,id,type,pos,stack).
   Reached only via frameless thunk 0x14077fa40 (E9 @77fa6d, host+0xbd8-=rcx deref+add).
   Alloc 0x798 + 9a0e90 zero + G playlist_wide_defaults_init 592ab0; host+0x20 ring append;
   [obj+0]=id [obj+4]=type, pos -> +0x68/70/78, optional 4x4 transpose (flag .data 0x140cef64f),
   sin/cos 3x3 build (angles -pi/2 @bb51c4, pi @bb4830) -> 177730/1773a0/1796e0 matrix @obj+8,
   [obj+0xa8/ac/b0] from stack arg, [obj+0x9c] float; [host+0x738] counter inc.
   Sighted only (NO rows): frameless thunk 77fa40, network applier 855e20 caller ctx,
   5901a0 playlist_ring_remove_by_id (G-claimed; its rcx+0xbd8 sibling thunk @77fa80),
   neighbours 58dba0/58dc60/58def0/58df70/58e220/58eae0/58ebc0/58ef60/58f310..58f630. */
struct e_tile_host_6f8_node_0x30_s141 { /* 0x30 node in 58fd20 host+0x6f8 ring */
    void *arg5_0;             /* +0x00: qword from arg5+0 @fe0a */
    uint64_t arg5_8;          /* +0x08: qword from arg5+8 @fe11 */
    uint64_t arg5_10;         /* +0x10: qword from arg5+0x10 @fe22 */
    uint8_t flag_18;          /* +0x18: byte 0 @fe26 */
    uint8_t _pad_19[3];
    int32_t key1_1c;          /* +0x1c: key1 (ebp) @fefe; probe cmp @fd83 */
    int32_t key2_20;          /* +0x20: key2 (esi) @fe19; probe cmp @fd88 */
    int32_t key3_24;          /* +0x24: key3 (edi) @fe2b; probe cmp @fd8d */
    int32_t field_28;         /* +0x28: imm 0x5a (90) @fe2f */
};
struct e_tile_host_6f8_hdr_s141 { /* host+0x6f8 ring header used by 58fd20 */
    void *buckets_00;         /* +0x6f8: node buckets (0x30 stride, divl by cap) */
    int32_t cap_08;           /* +0x700: capacity (grow via 8e5280) */
    int32_t head_0c;          /* +0x704: head offset (slot bias) */
    int32_t count_10;         /* +0x708: count (probe loop bound) */
};
struct e_playlist_wide_obj_0x798_s141 { /* 0x798 obj alloc'd by 58fe40, defaults by G 592ab0 */
    int32_t id_00;            /* +0x00: id (edx/r12d) @ff1c */
    int32_t type_04;          /* +0x04: type (r8d/esi) @ff1f */
    double xf_08;             /* +0x08: matrix doubles start (1796e0 dst @59010a) */
    uint64_t pos_68;          /* +0x68/+0x70/+0x78: pos qwords from r9 @ff23-36 */
    int32_t field_88;         /* +0x88: [host+0x738] snapshot @ff0f-15 */
    float field_9c;           /* +0x9c: [rsp+0x168] float @59012f-38 */
    int32_t field_a8;         /* +0xa8/+0xac/+0xb0: ints from stack arg r15 @59010f-28 */
};
struct e_playlist_host_6f8_s141 { /* host passed to 58fe40 (+0xbd8 of scene-deref) */
    int32_t field_738;        /* +0x738: counter (snapshot->obj+0x88; incl @590141) */
};
/* ---- worker-E session 142 (2026-12-09): LEFT wildlife band left of 58fd20 claimed ----
   58def0 (103B self) = bird-obj scalar-deleting dtor (vt 0xb0edf8 slot0; slots1-7 null-stub).
   58df70 (676B self) = fish-volume exchange (pos/mult/radius/half_height/fish_type).
   58e220 (2232B self) = c_scene_wildlife_manager ctor (scene+0xbd8; vt b525f0 slots G-owned).
   58eae0 (221B self) = fish_uid + ring exchange delegation (923110/923650 sighted).
   58ebc0 (918B self) = load 10 bird .anim meshes into host+0x50.. step 0xa8; [host+0x744]=1.
   58ef60 (941B self) = habitat fish scatter into host+0x710 ring (0x28 records).
   58f310 (397B folded 5-chunk) = wildlife teardown reset (counterpart of 58ebc0).
   58f4a0 (395B folded 3-chunk) = playlist 4x4 qword transpose pass (flag cef64f).
   58f630 (747B self) = debug-draw playlist elems + fish spheres (1bec10/1c29a0 sighted).
   58dba0/58dc60 = cold chunks OF s140 58d990 (NO separate functions). */
struct e_fish_volume_obj_0x28_s142 { /* obj exchanged by 58df70 */
    double pos_00;              /* +0x00..0x10: pos vec3 ("pos" tag) */
    float multiplier_18;        /* +0x18: "multiplier" (skip-if-zero) */
    float radius_1c;            /* +0x1c: "radius" */
    float half_height_20;       /* +0x20: "half_height" */
    int32_t fish_type_24;       /* +0x24: "fish_type" (skip-if-zero) */
};
struct e_exch_ctx_s142 { /* r8 ctx for 58df70/58eae0 field exchanges */
    void *stream_10;            /* +0x10: stream ctx {+8 cursor, +0x10 remaining, +0x14 dir byte} */
    void *named_18;             /* +0x18: named-doc obj for field helpers */
    int32_t mode_20;            /* +0x20: 0=named, 1=stream */
    uint8_t byte_24;            /* +0x24: if 0, named path / ring-clear in 58eae0 */
};
struct e_wildlife_host_s142 { /* scene+0xbd8 subobject (58e220 ctor writes [this]=vt 0xb525f0) */
    void *vt_00;                /* +0x00: 0x140b525f0 (slots: G 591030/591160/5911f0) */
    void *ring8_buckets;        /* +0x08: ptr ring buckets (cap +0x10, head +0x14, count +0x18) */
    int32_t ring8_count_18;     /* +0x18: cleared-link ring (58f310 leg1) */
    void *playlist_buckets_20;  /* +0x20: playlist ring (cap +0x28, head +0x2c, count +0x30) */
    void *habitat_buckets_38;   /* +0x38: habitat ring 12B elems (cap +0x40, head +0x44, count +0x48) */
    uint8_t mesh_holders_50[0xa8 * 10]; /* +0x50..+0x6e0: 10 bird mesh holders (58ebc0/58f310) */
    void *fish710_buckets;      /* +0x710: fish ring 0x28 records (cap +0x718, head +0x71c, count +0x720) */
    uint8_t type_lists_728[0x18 * 10]; /* +0x728: 10 per-type shape-id ring hdrs (58e220 tail) */
    int32_t fish_uid_738;       /* +0x738: "fish_uid" exchange int (58eae0) */
    uint8_t gate_744;           /* +0x744: spawn gate: set 1 by 58ebc0 load, 0 by 58f310 teardown, read by 58f920 */
};
struct e_habitat_entry_12_s142 { /* 12B elem in host+0x38 ring, seeded by 58e220 */
    int32_t id_00;              /* +0x00: 0..9 */
    float a_04;                 /* +0x04: lo bound */
    float b_08;                 /* +0x08: hi bound */
};
struct e_fish_spawn_rec_0x28_s142 { /* 0x28 record pushed by 58ef60 into host+0x710 ring */
    double x_00;                /* +0x00 */
    double y_08;                /* +0x08 */
    double z_10;                /* +0x10 */
    float f18_4_0;              /* +0x18: 4.0f imm */
    float f1c_2000_0;           /* +0x1c: 2000.0f imm 0x44fa0000 */
    float f20_60_0;             /* +0x20: 60.0f imm 0x42700000 */
    int32_t type_24;            /* +0x24: habitat row r12d */
};
struct e_bird_obj_0x698_s142 { /* 0x698 bird obj (58f920 alloc; 58def0 dtor frees 0x698) */
    void *vt_00;                /* +0x00: 0x140b0edf8 @fb65 (58f920) */
    uint8_t pose_ring_258[0x30]; /* +0x258: 6 slot ptrs (58c420); ring cleared by 58def0 via 95c928 */
    void *pair_228;             /* +0x228: 0x140b9fbd8 (qwords 8de590/8d2880) */
};
/* ---- worker-E session 143 (2026-12-09): chunk rows in G-owned 59xxxx band (parser visibility only) ----
   590d07/591021 = loop/epilogue chunks OF E s88 590ca0 push_host_subobject_table_fields (entry stands).
   59105c/591146 = loop/epilogue chunks OF G c_scene_wildlife_manager::slot0_radius_filter 591030 (G-owned).
   5912bf/591599 = loop/epilogue chunks OF G playlist_wildlife_spawn_scan 5912a0 (G-owned).
   593dca/594654 = grid/epilogue chunks OF G playlist_wind_particle_step 593d40 (G-owned; grid leg has ZERO calls).
   59c0ac/59c2e5 = loop/epilogue chunks OF G playlist_arg_ring_dispatch_typed 59c080 (G-owned; jt @59c2fc).
   59ecc4/59ee68 = body/recurse legs OF G lua_str16_to_table_recursive 59ecb0 (G-owned).
   No new structs: layouts already in TYPES-G (wildlife mgr / wind particles / arg ring / lua table).
   No new E-lane entries claimed this session (all .pdata starts 590ca0..5b0000 already claimed by G/B/J/K/I). */
struct e_wind_particle_rec_0x2c_s143 { /* 0x2c record written by 593dca grid leg (G 593d40 wind step) */
    float x_00;         /* +0x00: transformed coord (store @59417b/4213/42c5/435a family) */
    float y_04;         /* +0x04: -0.5f imm 0xbf000000 @593e36 / transformed */
    float z_08;         /* +0x08: transformed coord */
    float c_0c;         /* +0x0c: coord from xmm2/xmm3 @593e2d family */
    float c_10;         /* +0x10: 1.0f (0x3f800000) or 0 @593e36/40xx family */
    uint8_t _pad_14[0xc];
    float px_20;        /* +0x20: source triple x (read @5940e9) */
    float py_24;        /* +0x24: source triple y */
    float pz_28;        /* +0x28: source triple z */
    int32_t id_2c;      /* +0x2c==next rec base; id field at +8 per rec @593e2d (ebx) */
};

/* session 144: volcano marker elem fields (0x240) */
struct e_volcano_marker_elem_s144 {
  /* base fields 0x00..0x1ff NOT decoded here (ctor 2a6c50 base) */
  float radius;             /* +0x200 (560240 "radius", 560400 stream-dword leg) */
  float height;             /* +0x204 ("height") */
  pw_msvc_string heightmap_filename; /* +0x208 ("heightmap_filename", str16) */
  /* +0x218 vec12 heightmap_size (2x f64 + f32); +0x224 eruption_radius f32; +0x228 particle_effect int;
     +0x22c particle_offset vec12; +0x238 particle_radius f32 -- offsets from 560240/560400 segs */
  void* _pad_0x23c;         /* object 0x240 total (ctor alloc @560b72, dtor sized-free 0x240 @560b24) */
};
struct e_tile_obj_overlap_s144 {
  double box_x;             /* +0x70 */
  double box_z;             /* +0x78 */
  float radius_half;        /* +0x200 (halved for X box) */
  float width_half;         /* +0x204 */
};

/* session 145: volcano 0x110 entry fields (5610b0 dual exchange) */
struct e_volcano_entry_0x110_s145 {
  int32_t tile_pos;         /* +0x00 ("tile_pos"@b92718 via 190ff0 dword leg) */
  double position_x;        /* +0x08 ("position"@b87550 vec24 via 191470) */
  double position_y;        /* +0x10 */
  double position_z;        /* +0x18 */
  float radius;             /* +0x20 ("radius"@b12e4c via 8f3de0) */
  /* +0x24..0x27 gap */
  pw_msvc_string heightmap_filename; /* +0x28 ("heightmap_filename"@b926c0 str16) */
  /* +0x38 vec12 heightmap_size (f64@+0 + f32@+8); +0x44 eruption_radius f32;
     +0x48 is_eruption_capable bool; +0x60 is_eruption_triggered bool;
     +0x61 is_erupting bool; +0x64 eruption_anim_prev f32; +0x68 eruption_anim_next f32;
     +0x6c volcanic_heat f32; +0x70 rumble_volume f32;
     +0xa8 particle_effect int; +0xac particle_offset vec12; +0xb8 particle_radius f32;
     gaps +0x49..0x5f, +0x74..0xa7, +0xbc..0x10f NOT decoded here */
  uint8_t _pad_tail[0x54];  /* object 0x110 total (owner ring stride 0x110 @918359/55d/679/742) */
};

/* session 146: tile-definition container rings (56d500 host legs, chunk 56e049) */
struct e_tile_container_rings_s146 {
  void** ring_a;            /* +0x70 host head leg (56d500 @56d559; cap@+0x78, off@+0x7c, count@+0x80) */
  /* ring B: buckets@+0x210, cap divl@+0x218, off@+0x21c, count@+0x220 (leg @56e050-111) */
  /* ring C: buckets@+0x228, cap divl@+0x230, off@+0x234, count@+0x238 (overlap leg @56e117-156 feeds 560850) */
  /* ring D: buckets@+0x240, cap divl@+0x248, off@+0x24c, count@+0x250 (sibling chunk 56e170, sighted) */
  uint8_t _pad[0x250];
};
struct e_tile_overlap_ring_ctx_s146 {
  void* buckets;            /* +0x00 */
  uint32_t capacity;        /* +0x08 */
  uint32_t offset;          /* +0x0c */
  uint32_t count;           /* +0x10 (16B slots {ptr@+0, f32^2@+8}) */
};

/* ---- session 147 continuation is in e147_types_add.txt staging (appended below) ---- */
/* ---- worker-E session 147 (2026-12-09): tile scan host + mineral spawn + quad mesh helpers ----
   56d4e0/56d500/56e049/56e170 = folded tile_container_ring_scan_collect_all (rings @+0x70..+0x250).
   568e50 = mineral_marker_spawn_wrapper (identity matrix + 5169e0 into container+0x240).
   2c0860 = definition_quad_surface_mesh_build (0x38 records -> 28B verts, 0x1000 bulk alloc).
   2c0de0 = quad_corner_normalize_height (XZ clamp01 + smoothstep blend; tail flows past .pdata). */
struct e_tile_container_rings_all_s147 {
  void** ring_70;           /* +0x70 LEG1 (cap@+0x78, off@+0x7c, count@+0x80; sentinel 2.5f) */
  /* +0x88 LEG2 (cap@+0x90, off@+0x94, count@+0x98; sentinel 1.0f) */
  /* +0xa0 LEG3 (cap@+0xa8, off@+0xac, count@+0xb0; sentinel 2.5f) */
  /* +0xd0 LEG4 shape-B (cap@+0xd8, off@+0xdc, count@+0xe0; 187280 probe, *10000.0 f64) */
  /* +0xe8 LEG5 delegate 315b10; +0x108 LEG6 (cap@+0x110, off@+0x114, count@+0x118; 0.25f) */
  /* +0x120 LEG7 (cap@+0x128, off@+0x12c, count@+0x130; 0.25f) */
  /* +0x138 LEG8 (cap@+0x140, off@+0x144, count@+0x148; 0.25f) */
  /* +0x150 LEG9 (cap@+0x158, off@+0x15c, count@+0x160; 0.25f) */
  /* +0x168 LEG10 (cap@+0x170, off@+0x174, count@+0x178; 0.25f) */
  /* +0xb8/0x28/0x58 delegate subobjects (2b07d0/2aa980/2ac560) */
  /* +0x180 LEG11 w-variant (cap@+0x188, off@+0x18c, count@+0x190; [elem+0x204] f32) */
  /* +0x198/0x1e0 delegates (316ed0/515440) */
  /* +0x1b0 LEG12 delegate-inline 513270; +0x1c8 LEG13 delegate-inline 4f2f40 */
  /* +0x1f8 LEG14 (cap@+0x200, off@+0x204, count@+0x208; sentinel 2.5f) */
  /* +0x210 LEG15 (s146 chunk 56e049; sentinel 2.0f) */
  /* +0x228 LEG16 overlap via E 560850 */
  /* +0x240 LEG17 (s147 chunk 56e170; cap@+0x248, off@+0x24c, count@+0x250; sentinel 2.0f) */
  uint8_t _pad[0x250];
};
struct e_quad_surface_rec_0x38_s147 { /* 0x38 record read by 2c0860 build */
  double x_00;              /* +0x00 */
  double y_08;              /* +0x08 */
  double z_10;              /* +0x10 */
  float w_18;               /* +0x18 (also written by 2c0de0 caller A @2c0780) */
  float _1c;                /* +0x1c */
  float axis_20;            /* +0x20 (2c0de0 writes normalize result here @2c0790) */
  float axis_24;            /* +0x24 (corner-scale lane @2c09a0 area) */
  int32_t f_28;             /* +0x28 divisor lane */
  int32_t f_2c;             /* +0x2c numerator lane */
  int32_t tag_30;           /* +0x30 -> vert+0xc @2c0b57 */
  /* +0x34..0x37 pad */
};
struct e_quad_vert_0x1c_s147 { /* 28B vert written by 2c0860 (bulk alloc 0x1000) */
  float x_00;               /* +0x00 */
  float y_04;               /* +0x04 */
  float z_08;               /* +0x08 */
  int32_t tag_0c;           /* +0x0c = rec+0x30 */
  float c_10;               /* +0x10 corner vec lane */
  float c_14;               /* +0x14 corner vec lane */
  uint64_t zero_18;         /* +0x18 = 0 @2c0b3d */
  float h_20;               /* +0x20 = exp([mesh+0x94])*0.1f + t */
};
struct e_mineral_spawn_mat_s147 { /* 0x80 identity block built by 568e50 (stack) */
  double diag01[2];         /* [rsp+0x50] = {1.0, 0.0} f64 (bb5630) */
  uint8_t zeros_60[0x30];   /* +0x60..0x8f zeros + {0.0,1.0} at +0x70 (bb60c0) */
  double w_inf;             /* +0xc8 = 1.0 f64 (bb4640) -- offsets per dump e147_568e50.txt */
};

/* ---- worker-E session 148 (2026-12-09): tile translate fan-out + spawn-window wrappers + mineral ctor + quad tail ----
   56e890 = tile_container_ring_translate_all (23 ptr rings @+0x10..+0x240 (s148 correction; entry row count superseded), slot+0x128 dispatch).
   568070..568b40 = 12 marker spawn wrappers (perch/interact/fire/logic/light_switch/audio/
     rotation/multi_switch/physics_mesh/physics_static/physics_dynamic/ladder) sharing the
     format->str16temp->incl->[rbx+8]->spawn-ctor template; containers/counters per wrapper.
   5169e0 = mineral_object_spawn_construct (0x208 c_scene_object_mineral_rock).
   2c0ee5 = quad_corner_normalize_height_tail (continuation chunk of E 2c0de0). */
struct e_tile_translate_rings_s148 {
  /* each ring (stride 0x18 in tile): buckets@+0x10 cap@+0x18 off@+0x1c count@+0x20 (ring0 +0x10) ... */
  void** ring_010;            /* +0x10 (cap@+0x18, off@+0x1c, count@+0x20; FIRST-LEG 4x4 shift @+0x88..) */
  /* +0x28 (cap@+0x30, off@+0x34, count@+0x38) */
  /* +0x40 (cap@+0x48, off@+0x4c, count@+0x50) */
  /* +0x58 (cap@+0x60, off@+0x64, count@+0x68) */
  /* +0xb8 (cap@+0xc0, off@+0xc4, count@+0xc8) */
  /* +0x70 (cap@+0x78, off@+0x7c, count@+0x80) */
  /* +0x88 (cap@+0x90, off@+0x94, count@+0x98) */
  /* +0xd0 (cap@+0xd8, off@+0xdc, count@+0xe0) */
  /* +0xe8 (cap@+0xf0, off@+0xf4, count@+0xf8) */
  /* +0x108 (cap@+0x110, off@+0x114, count@+0x118; SECOND-LEG delta-accum @elem+0x250..0x278) */
  /* +0x120 (cap@+0x128, off@+0x12c, count@+0x130) */
  /* +0x150 (cap@+0x158, off@+0x15c, count@+0x160) */
  /* +0x168 (cap@+0x170, off@+0x174, count@+0x178) */
  /* +0x138 (cap@+0x140, off@+0x144, count@+0x148) */
  /* +0x180 (cap@+0x188, off@+0x18c, count@+0x190) */
  /* +0x198 (cap@+0x1a0, off@+0x1a4, count@+0x1a8) */
  /* +0x1e0 (cap@+0x1e8, off@+0x1ec, count@+0x1f0) */
  /* +0x1b0 (cap@+0x1b8, off@+0x1bc, count@+0x1c0) */
  /* +0x1c8 (cap@+0x1d0, off@+0x1d4, count@+0x1d8) */
  /* +0x1f8 (cap@+0x200, off@+0x204, count@+0x208) */
  /* +0x210 (cap@+0x218, off@+0x21c, count@+0x220) */
  /* +0x228 (cap@+0x230, off@+0x234, count@+0x238) */
  /* +0x240 (cap@+0x248, off@+0x24c, count@+0x250) */
  uint8_t _pad[0x250];
};
struct e_tile_elem_translate_s148 { /* elem seen by 56e890 (ptr from each ring) */
  void* vfptr;                /* +0x00 (slot+0x128 translate hook called) */
  /* +0x68/+0x70/+0x78 doubles world pos (delta added before hook) */
  uint64_t hist_88[4];        /* +0x88..0xa7 (ring0 leg: 4x4 qword shift left @56e91d-958) */
  double accum_250[6];        /* +0x250..0x277 (ring+0x108 leg: delta accumulated @56ed0b-82) */
};
struct e_marker_spawn_ctx_s148 { /* container host of wrappers 568070..568b40 (rbx/rcx) */
  int32_t global_idx_08;      /* +0x08 (incl per spawn; passed as r8d) */
  /* ring slots (each {buckets,cap,off,count} 0x18 stride): phys_mesh/stat cont@+0x28 (sighted),
     phys_dyn@+0x58, logic@+0x108, light@+0x120, audio@+0x168, rotation@+0x138,
     multi@+0x150, ladder@+0x1b0, perch@+0x1c8, interact@+0xe8, fire@+0x1f8 */
  /* counters read for name format (r8d at entry): +0x38 phys_static, +0x50 phys_mesh,
     +0x68 phys_dyn, +0xf8 interact, +0x118 logic, +0x130 light_switch AND audio (SHARED),
     +0x148 rotation, +0x160 multi_switch, +0x1c0 ladder, +0x1d8 perch, +0x208 fire */
  uint8_t _pad[0x240];
};
struct e_mineral_rock_0x208_s148 { /* object built by 5169e0 (0x208) */
  void* vfptr;                /* +0x00 = 0x140b87e40 (.?AUc_scene_object_mineral_rock@@) */
  /* +0x08.. str fields from 2a6c50 base ctor (sighted) */
  float mat3x3_10[9];         /* +0x10.. (from mat arg doubles cvtpd2ps @516a42-b6) */
  /* +0x60.. matrix tail copied 4x4 qwords @516bd5-c15 */
  int32_t f_200;              /* +0x200 = 0 @516b77 / @516c17 */
};
struct e_quad_mesh_s148 { /* mesh fields read by 2c0de0 head (s147) + tail 2c0ee5 (s148) */
  double x0_00;               /* +0x00 (far-edge ref) */
  double x1_08;               /* +0x08 (near-edge ref) */
  double z0_10;               /* +0x10 (z far ref) */
  double x_18;                /* +0x18 (head dx origin) */
  double z_20;                /* +0x20 (head dz origin; tail span end) */
  double z_28;                /* +0x28 (head dz origin) */
  float s_30;                 /* +0x30 (tail scale lane @2c12cf) */
  float s_34;                 /* +0x34 (tail scale lane @2c12d4) */
  float a_3c;                 /* +0x3c (tail base vec A @2c1005) */
  float a_44;                 /* +0x44 (tail base vec B @2c100d) */
  float h_48;                 /* +0x48 (tail radial gate: 2*h squared @2c121a) */
  float h_4c;                 /* +0x4c (head divisor: d/h clamp01 @2c0e9f) */
};
/* --- 2026-12-09 session 149: tile teardown container + quad byte-grid + spawn ctor objects --- */
struct e_tile_clear_ctx_s149 { /* tile/container cleared by 56d2a0 (rbp=rcx; r12=rdx, r15=r8, r13=r9 sight) */
  /* ring headers {buckets@+0, cap@+8, off@+0xc, count@+0x10} stride 0x18, destroyed via 89da60 (B/J/K) in this order:
     +0x1c8 (first @56d2cf, rcx=lea), +0x58 (manual +0x200-unlink leg then destroy @56d330),
     +0x70 (@56d339), +0x88 (per-elem 2ad410(r12) @56d368 then destroy @56d377), +0xa0 (@56d383), +0xb8 (@56d38f),
     +0x1b0 (per-elem 2946c0(r13,[elem+0x200]) @56d3cb then destroy @56d3da), +0x1f8 (per-elem 8eafa0(elem+0x208,0) @56d410 then destroy @56d420),
     +0x198 (TAIl: refcount leg @56d430 + destroy via jmp 89da60 @56d4d7) */
  /* subobject clears (sighted, lea subobj): +0x10 via 2a8c20(r12) @56d2db; +0x28 via 2aa790(r15) @56d2e7 */
  /* ring@+0x58 elem: +0x200 ptr null-checked, unlinked via 1a4ec0(r15,[elem+0x200]) @56d318 then zeroed */
  /* ring@+0x198 elem: +0x310 ref-block ptr; [blk] -> [blk+0x120]=0 @56d464 (r15), decl [blk+8] @56d477;
     if zero: sized-delete pair 95c65c([blk],0x128) @56d494 + 95c65c(blk,0x10) @56d4a1; [elem+0x310]=0 @56d4a6 */
  uint8_t _pad_s149[0x260];
};
struct e_quad_byte_grid_s149 { /* grid read by 2c1580 (r8); rcx=host sight */
  uint16_t grid_n_06;         /* +0x06 (u16 grid dimension, @2c1591) */
  /* +0x10 buckets ptr (divl cap@+0x18 @2c15a0); elem=[buckets[slot]], base=[elem] */
  /* byte table at base: 4B stride/cell, channels @+0/+1/+2 movzbl /255.0f (bb4c74) */
  uint8_t _pad_s149[0x20];
};
struct e_perch_obj_0x208_s149 { /* object built by 4f33b0 (0x208) */
  void* vfptr;                /* +0x00 = 0x140b109a0 (COL 0x140bc7be0 TD .?AUc_scene_object_perch@@) */
  uint8_t f_200;              /* +0x200 = 0 @4f34a5 */
  int32_t f_204;              /* +0x204 = 0 @4f34ac */
};
struct e_fire_obj_0x210_s149 { /* object built by 4f2db0 (0x210) */
  void* vfptr;                /* +0x00 = 0x140b82b40 (COL 0x140be52c0 TD .?AUc_scene_object_fire@@) */
  int32_t f_200;              /* +0x200 = 0 @4f2e93 */
  float f_204;                /* +0x204 = stack float (2.0f from wrapper) @4f2e9a */
  uint64_t f_208;             /* +0x208 = 0 @4f2eb3 */
};
struct e_interactable_obj_0x280_s149 { /* object built by 315d50 via 314720 (0x280) */
  void* vfptr;                /* +0x00 = 0x140b18720 (COL 0x140bef030 TD .?AUc_scene_object_interactable@@, stored in 314720 @3147b1) */
  double f_200;               /* +0x200 = [stackvec] movsd @3147c0 (314720 sighted) */
  int32_t f_208;              /* +0x208 = stackvec+8 dword @3147cb */
  /* +0x210..0x238 zeroed qwords @3147d1-f4; +0x240 str16 @3147fb; +0x250/258/268/270 qwords 0; +0x260=3 @31481d */
};
/* --- 2026-12-09 session 150: remaining spawn ctor objects (logic/physics/ladder/interactable) + polar-remap grid --- */
struct e_logic_two_pos_obj_0x2c0_s150 { /* object built by 2b22f0 -> init 2b0a80 (0x2c0) */
  void* vfptr;                /* +0x00 = 0x140b89f08 (COL 0x140be6d00 TD .?AUc_scene_object_logic_two_pos@@) */
  /* +0x200/+0x210/+0x220/+0x230 str16 fields reset via 17b550 @2b0b1d/31/45/59 (sighted init) */
  /* +0x240..0x270 qwords 0 @2b0b5f-90; +0x288 dword 0 @2b0b9e; +0x28c qword 0x3f800000 (1.0f pair) @2b0ba4;
     +0x294 qword 0 @2b0baf; +0x29c qword 0x3f800000 @2b0bb6; +0x2a4 dword 0 @2b0bc1; +0x2a8 qword 0x64 @2b0bc7;
     +0x2b0 qword 0 @2b0bd2; +0x2b8 byte 0 @2b0bd9; +0x2bc dword 0 @2b0be0 */
  uint8_t _pad_s150[0x2c0];
};
struct e_logic_audio_obj_0x388_s150 { /* object built by 2b6650 -> init 2b5300 (0x388) */
  void* vfptr;                /* +0x00 = 0x140b78910 (COL 0x140be84c0 TD .?AUc_scene_object_logic_audio@@) */
  /* +0x200/208 qwords 0 @2b5398/9f; +0x210 dword 0 @2b53a6; str16 resets @+0x218 @2b53ba, +0x228 @2b53ce,
     +0x238 @2b53e2, +0x248 @2b53fe, +0x258 @2b5424 (leaf +0x260), +0x268 @2b5444 (leaf +0x270);
     byte +0x290 = 1 @2b5460; call 291010(obj+0x298) @2b546e -- all init sighted, dump e150_2b5300.txt */
  uint8_t _pad_s150[0x388];
};
struct e_logic_light_obj_0x230_s150 { /* object built by 2b32e0 (0x230) */
  void* vfptr;                /* +0x00 = 0x140b815b8 (COL 0x140bc71d8 TD .?AUc_scene_object_logic_light@@) */
  /* +0x200 str16 reset 17b550 @2b33e3 (rcx=obj+0x200 @2b33d5 after zero qwords [+0x200],[+0x208] @2b33dc/df) */
  uint64_t f_210;             /* +0x210 = 0 @2b33e9 */
  uint16_t f_218;             /* +0x218 = 1 (word) @2b33f0 */
  int32_t f_21c;              /* +0x21c = 0 @2b33fa */
  int32_t f_220;              /* +0x220 = 0x1e (30) @2b3401 */
  uint64_t f_224;             /* +0x224 = 0x1e (qword) @2b340c */
  int32_t f_22c;              /* +0x22c = 0 @2b3417 */
};
struct e_logic_rotation_obj_0x260_s150 { /* object built by 2b3ee0 (0x260) */
  void* vfptr;                /* +0x00 = 0x140b01f28 (COL 0x140bdb8e0 TD .?AUc_scene_object_logic_rotation@@) */
  /* +0x200 str16 reset @2b3fe3 (same shape as e_logic_light) */
  uint64_t f_210;             /* +0x210 = 0 @2b3fe9 */
  uint64_t f_218;             /* +0x218 = 0 @2b3ff0 */
  uint64_t f_220;             /* +0x220 = 0 @2b3ff7 */
  uint64_t f_228;             /* +0x228 = 0 @2b3ffe */
  int32_t f_230;              /* +0x230 = 0 @2b4005 */
  /* +0x234 float mat3x3 identity via 176860 @2b4013 */
};
struct e_logic_multi_switch_obj_0x2d8_s150 { /* object built by 2b5100 (0x2d8) */
  void* vfptr;                /* +0x00 = 0x140b80498 (COL 0x140bcac60 TD .?AUc_scene_object_logic_multi_switch@@) */
  /* [obj+0x200] array-construct 95c9f8(rcx=obj+0x200, edx=0x10 @2b5211, r8d=8 @2b5216,
     r9=0x14017b430, stack [rsp+0x20]=0x14017b520) @2b521b -- count/elem semantics undecoded */
  uint64_t f_280;             /* +0x280 = 0 @2b5236 */
  uint64_t f_288;             /* +0x288 = 0 @2b523d */
  uint64_t f_290;             /* +0x290 = 0 @2b5244 */
  uint64_t f_298;             /* +0x298 = 0 @2b524b */
  uint64_t f_2a0;             /* +0x2a0 = 0 @2b5252 */
  uint64_t f_2a8;             /* +0x2a8 = 0 @2b5259 */
  uint64_t f_2b0;             /* +0x2b0 = 0 @2b5260 */
  uint64_t f_2b8;             /* +0x2b8 = 0 @2b5267 */
  uint64_t f_2c0;             /* +0x2c0 = 0 @2b5221 */
  uint64_t f_2c8;             /* +0x2c8 = 0 @2b5228 */
  uint8_t f_2d0;              /* +0x2d0 = byte 0 @2b522f */
};
struct e_physics_static_obj_0x258_s150 { /* object built by 2aa1f0 (0x258); twin 2aa450 physics_mesh_static */
  void* vfptr;                /* +0x00 = 0x140b66650 (COL .?AUc_scene_object_physics_static@@) / 0x140b7ff48 (mesh_static vt, 2aa450) */
  uint64_t f_200;             /* +0x200 = 0 @2aa318 */
  uint64_t f_208;             /* +0x208 = 0 @2aa31f */
  /* +0x210 str16 built from T2 (17ca10+9a1120 @2aa341/54; twins @2aa5a2/b5) */
  uint64_t f_220;             /* +0x220 = 0 @2aa35c */
  uint64_t f_228;             /* +0x228 = 0 @2aa363 */
  int32_t f_230;              /* +0x230 = 0 @2aa36a */
  uint64_t f_238;             /* +0x238 = 0 @2aa371 */
  uint64_t f_240;             /* +0x240 = 0 @2aa378 */
  uint64_t f_248;             /* +0x248 = 0 @2aa37f */
  uint8_t f_250;              /* +0x250 = byte 0 @2aa386 */
};
struct e_physics_dynamic_obj_0x218_s150 { /* object built by 2ac260 (0x218) */
  void* vfptr;                /* +0x00 = 0x140b1ef20 (COL 0x140be8360 TD .?AUc_scene_object_physics_dynamic@@) */
  uint64_t f_200;             /* +0x200 = 0 @2ac34c; later [obj+0x200]=result of 1a4d30 in 2abc50 sighted @2abcf4 */
  double f_208;               /* +0x208 = movsd [rbx] (rbx=r9 stackvec arg) @2ac357 */
  int32_t f_210;              /* +0x210 = dword [rbx+8] @2ac363 */
  float f_214;                /* +0x214 = xmm6 (=arg xmm2 saved @2ac284) @2ac36a */
};
struct e_ladder_obj_0x218_s150 { /* object built by 5134d0 (0x218) */
  void* vfptr;                /* +0x00 = 0x140b16be0 (COL 0x140bc10f0 TD .?AUc_scene_object_ladder@@) */
  /* +0x08..0x58 inline double matrix [obj+8] = build from sin/cos args @513670-c0:
     [obj+8]=sin @51368a, [obj+0x10]=0 @51368e, [obj+0x18]=-cos (bb6350 mask @513695) @51369c,
     [obj+0x28]=0 @5136a1, [obj+0x30]=1.0 imm 3ff0.. @5136af, [obj+0x38]=0 @5136b3,
     [obj+0x48]=cos @5136b7, [obj+0x50]=0 @5136bc, [obj+0x58]=sin @5136c0 */
  void* f_200;                /* +0x200 = companion-node ptr @513922 (was 0 @513659) */
  uint64_t f_208;             /* +0x208 = 0 @513660 */
  float f_210;                /* +0x210 = xmm8 (=arg xmm3) @513667 */
};
struct e_ladder_node_0x80_s150 { /* companion alloc'd by 5134d0 (0x80) */
  double p0_00[2];            /* +0x00 endpoint A lo/hi from dot legs @513831-38 (unpcklpd) */
  double p0_10;               /* +0x10 endpoint A z @51383d */
  double p1_18[2];            /* +0x18 endpoint B @513843-4a */
  double p1_28;               /* +0x28 endpoint B z @51384e */
  /* +0x30 float-mat copy dest (1768c0 @513858, src stack float-mat @[-0x79(rbp)]) */
  uint64_t f_58;              /* +0x58 = 0 @513861 */
  float f_60;                 /* +0x60 = dist+1+1 (sqrt len^2 @5138ae + addss 1.0f x2) @5138ca */
  uint64_t f_68;              /* +0x68 = 0 @5138d0 */
  uint64_t f_70;              /* +0x70 = 0 @5138d4 */
  int32_t f_78;               /* +0x78 = 0 @5138d8 */
};
struct e_interactable_obj_0x280_s150 { /* object built by 315d50 -> init 314720 (0x280); extends s149 head-only */
  void* vfptr;                /* +0x00 = 0x140b18720 (COL 0x140bef030 TD .?AUc_scene_object_interactable@@) */
  double f_200;               /* +0x200 = stackvec[0] movsd @3147c0 */
  float f_204;                /* +0x204 (2nd float of stackvec+0x0) and f_208 stackvec+8 dword @3147cb */
  int32_t f_208;              /* +0x208 = dword [vec+8] @3147cb */
  double f_210;               /* +0x210 = -(f_200*0.5f) neg-mask lane @3148ae */
  double f_218;               /* +0x218 = -(f_204*0.5f) @3148c3 */
  double f_220;               /* +0x220 = -(f_208*0.5f) @3148d8 */
  double f_228;               /* +0x228 = cvtps2pd(f_200*0.5f) @3148e3 */
  double f_230;               /* +0x230 = cvtps2pd(f_204*0.5f) @3148ee */
  double f_238;               /* +0x238 = cvtps2pd(f_208*0.5f) @3148f9 */
  /* +0x240 str16 (reset 17b550 @314809); +0x250/258 qwords 0 @31480f/16;
     +0x260 qword 3 @31481d then str16 @[+0x258] = "use"@0x140b64198 via 17ca10+9a1120 @314832/4f;
     +0x268 qword 0 @314855; word +0x270 @31485c; qword +0x274 @314863; dword +0x27c @31486a */
  uint8_t _pad_s150[0x280];
};
struct e_polar_grid_s150 { /* grid ctx read by 2c1790 head-mid/legs (rcx/rbp) */
  uint16_t grid_n_06;         /* +0x06 (u16 grid dimension, head @2c17bd) */
  /* +0x10 buckets ptr (cap@+0x18) -- see e_quad_byte_grid_s149 (2c1580) */
  /* sibling grid at +0x28 (lea [rbp+0x28] legs @2c1a08/2c1bcb) -- same struct shape (sighted) */
  /* params +0xac/+0xb0/+0xb4 floats read by B caller 2c3af0 (SYMBOLS-B:774, cited only) */
  uint8_t _pad_s150[0x30];
};

/* --- session 151 types (delegate inits + physics tails + factory mini-hosts) --- */
/* c_scene_object_logic_two_pos (0x2c0): base 2a6c50 + vt 0x140b89f08; init 2b0a80. */
struct e_c_scene_object_logic_two_pos_fields {
    void* vtable;              /* +0x00 vt 0x140b89f08 */
    uint8_t _pad0008[0x200];   /* +0x08 base fields (2a6c50) */
    void* f_200;               /* +0x200 str16 reset */
    void* f_208;
    void* f_210;               /* +0x210 str16 reset */
    void* f_218;
    void* f_220;               /* +0x220 str16 reset */
    void* f_228;
    void* f_230;               /* +0x230 str16 reset */
    void* f_238;
    void* f_240;               /* +0x240 qword 0 */
    void* f_248;               /* +0x248 qword 0 */
    void* f_250;               /* +0x250 qword 0 */
    void* f_258;               /* +0x258 qword 0 */
    void* f_260;               /* +0x260 qword 0 */
    void* f_268;               /* +0x268 qword 0 */
    void* f_270;               /* +0x270 qword 0 */
    void* f_278;               /* +0x278 qword 0 */
    void* f_280;               /* +0x280 qword 0 */
    int32_t f_288;             /* +0x288 dword 0 */
    float f_28c_a;             /* +0x28c 1.0f lo word @2b0ba4 (0x3f800000) */
    float f_290_a;             /* +0x290 paired dword (0 via +0x294 qword store @2b0baf) */
    void* f_294;               /* +0x294 qword 0 @2b0baf */
    float f_29c_b;             /* +0x29c 1.0f lo word @2b0bb6 */
    float f_2a0_b;
    int32_t f_2a4;             /* +0x2a4 dword 0 @2b0bc1 */
    int64_t f_2a8;             /* +0x2a8 qword 0x64=100 @2b0bc7 */
    void* f_2b0;               /* +0x2b0 qword 0 */
    uint8_t f_2b8;             /* +0x2b8 byte 0 @2b0bd9 */
    uint8_t _pad2b9[3];
    int32_t f_2bc;             /* +0x2bc dword 0 */
};

/* c_scene_object_logic_audio (0x388): base 2a6c50 + vt 0x140b78910; init 2b5300. */
struct e_c_scene_object_logic_audio_fields {
    void* vtable;              /* +0x00 vt 0x140b78910 */
    uint8_t _pad0008[0x200];
    void* f_200;               /* +0x200 qword 0 */
    void* f_208;               /* +0x208 qword 0 */
    int32_t f_210;             /* +0x210 dword 0 */
    int32_t _pad214;
    void* f_218_s0;            /* +0x218 str16 reset #1 */
    void* f_220_s0;
    void* f_228_s1;            /* +0x228 str16 reset #2 */
    void* f_230_s1;
    void* f_238_s2;            /* +0x238 str16 reset #3 */
    void* f_240_s2;
    void* f_248_s3;            /* +0x248 str16 reset #4 */
    void* f_250_s3;
    void* f_258;               /* +0x258 qword 0 (paired zero @2b540d) */
    void* f_260_s4;            /* +0x260 str16 reset #5 */
    void* f_268_s4;
    void* f_270;               /* +0x270 (paired @2b5435) */
    void* f_278_s5;            /* +0x278 str16 reset #6 */
    void* f_280_s5;
    void* f_288;               /* +0x288 (paired @2b545d) */
    uint8_t f_290;             /* +0x290 byte 1 @2b5460 */
    uint8_t _pad291[7];
    uint8_t f_298[0x90];       /* +0x298 sub-object init via 291010 @2b546e (sighted head) */
};

/* physics tails: shared ctx ring + body node shapes (s151). */
struct e_physics_finalize_ctx_ring {
    void* buckets;             /* +0x00 / ctx+0x30 in 2a91f0 legs */
    int32_t capacity;          /* +0x38 (ctx-relative) */
    int32_t offset;            /* +0x3c */
    int32_t count;             /* +0x40 */
};
struct e_event_create_convex_mesh_node {
    void* vtable;              /* +0x00 vt 0x140b6b8a8 (over event 0x140b560a8) */
    void* prev_body;           /* +0x08 [node+8]=[obj+0x208] */
};
struct e_c_scene_object_physics_fields {
    void* vtable;              /* +0x00 */
    uint8_t _pad0008[0x1f8];
    void* f_200;               /* +0x200 ctx ptr (mesh/static tails) / joint (dynamic) */
    void* f_208;               /* +0x208 body ptr */
    float f_210;               /* +0x210 vec floats (dynamic) */
    float f_214;               /* +0x214 */
    int32_t f_220;             /* +0x220 mode (1 -> mode-6 leg) */
    int32_t f_228;             /* +0x228 tag 9 */
    uint8_t f_250;             /* +0x250 byte gate for |2 leg (static) */
};

/* factory desc block read by 892xxx mini-hosts (s151, common subset). */
struct e_scene_object_factory_desc {
    uint8_t _pad00[0x08];
    int32_t idx;               /* +0x08 idx dword */
    uint8_t _pad0c[4];
    void* name_buf;            /* +0x10 str16 source */
    int32_t name_len;          /* +0x18 len */
    uint8_t _pad1c[0x14];
    float pos24[3];            /* +0x30 pos24 (12B) */
    float pos24b;              /* +0x3c (movsd lo) */
    /* tail fields vary per host: +0x48 vec24/int/mat, +0x50 str16/mat, +0x54, +0x70 floats, +0x74, +0xd0 float (ladder) */
};

/* --- session 152 types (factory targets + audio blend sub-object + physics helpers + 892xxx below-run) --- */
/* c_scene_object_tile_marker (0x230): base 2a6c50 + vt 0x140b682a0; spawn_ctor 2b79b0. */
struct e_c_scene_object_tile_marker_fields {
    void* vtable;              /* +0x00 vt 0x140b682a0 (COL 0x140bf46a0 TD 0x140cd4458) */
    uint8_t _pad0008[0x1f8];
    int32_t f_200;             /* +0x200 stackarg dword @2b7aa5 */
    float f_204;               /* +0x204 0.75f (0x3f400000) @2b7aaf */
    int32_t f_208;
    int32_t f_20c;             /* +0x20c =1 @2b7aba */
    uint8_t f_210;             /* +0x210 byte 0 @2b7ac5 */
    uint8_t _pad211[7];
    void* f_218_s;             /* +0x218 str16 (empty cstr copy @ ae18ee) */
    void* f_220_s;
    int32_t f_228;             /* +0x228 =1 @2b7b09 */
    uint8_t f_22c;             /* +0x22c byte 0 @2b7b14 */
    uint8_t _pad22d[3];
};

/* c_scene_object_tile_zone (0x318): base 2a6c50 + vt 0x140b4f278; spawn_ctor 316bb0. */
struct e_c_scene_object_tile_zone_fields {
    void* vtable;              /* +0x00 vt 0x140b4f278 (COL 0x140bd6b98 TD 0x140cd6eb8) */
    uint8_t _pad0008[0x1f8];
    int32_t f_200;             /* +0x200 stackarg @316ce0 */
    double f_204;              /* +0x204 movsd xmm8 (r8 vec lo) @316cea */
    float f_20c;               /* +0x20c ebx (r8 vec hi) @316cf3 */
    float _pad210;
    double f_210;              /* +0x210 movsd xmm9 (r9 vec lo) @316cfa */
    float f_218;               /* +0x218 r14d (r9 vec hi) @316d03 */
    float _pad21c;
    double f_21c;              /* +0x21c movsd xmm10 (stack vec lo) @316d0a */
    float f_224;               /* +0x224 r15d @316d13 */
    float _pad228;
    float f_228;               /* +0x228 float [rbp+0x5f] @316d1f */
    float f_22c;               /* +0x22c float [rbp+0x67] @316d2d */
    double f_230;              /* +0x230 1.0 f64 (0x3ff0000000000000) @316d40 */
    void* f_238[24];           /* +0x238 zero qwords ..+0x30f (316470 tail init sighted) */
    int32_t f_310;             /* +0x310 dword 0 @316e10 */
};

/* c_scene_object_dynamic_marker (0x208): base 2a6c50 + vt 0x140b76cb0; spawn_ctor 5152c0. */
struct e_c_scene_object_dynamic_marker_fields {
    void* vtable;              /* +0x00 vt 0x140b76cb0 (COL 0x140bd8718 TD 0x140ccec40) */
    uint8_t _pad0008[0x1f8];
    int32_t f_200;             /* +0x200 esi=r8d @5153a7 */
    uint8_t _pad204[4];
};

/* c_math_blend_value<float> sub-object @audio+0x298 (0xe8 span via 291010): vt 0x140b9fbd8. */
struct e_c_math_blend_value_f_fields {
    void* f_000;               /* +0x00 qword 0 */
    void* f_008;               /* +0x08 qword 0 */
    void* f_010;               /* +0x10 qword 0 */
    void* f_018;               /* +0x18 qword 0 */
    void* f_020;               /* +0x20 qword 0 */
    void* f_028;               /* +0x28 qword 0 */
    void* f_030_sbuf;          /* +0x30 str16 build (17b550 @29105e) */
    void* f_038_slen;
    void* f_040;               /* +0x40 qword 0 (lea +0x10 store @29106d) */
    void* f_048_sbuf;          /* +0x48 str16 (17b550 @291083) */
    void* f_050_slen;
    void* f_058;               /* +0x58 qword 0 */
    void* f_060_sbuf;          /* +0x60 str16 (17b550 @2910a8) */
    void* f_068_slen;
    void* f_070;               /* +0x70 qword 0 */
    void* f_078;               /* +0x78 qword 0 */
    void* f_080;               /* +0x80 qword 0 */
    void* f_088;               /* +0x88 qword 0 */
    void* vtable;              /* +0xa8 vt 0x140b9fbd8 (COL 0x140bd6f70 TD 0x140ce15f0) */
    void* f_0b0;               /* +0xb0 qword 0 */
    void* f_0b8;               /* +0xb8 qword 0 */
    int32_t f_0bc;
    float f_0c0;               /* +0xc0 dword 0 @29110a */
    float f_0c4;               /* +0xc4 10.0f (0x41200000) @2910e8 */
    int32_t f_0c8;
    int32_t f_0cc;             /* +0xcc dword 0 @291104 */
    float f_0d0;               /* +0xd0 1.7f (0x3fd9999a) @2910f3 */
    uint8_t f_0d4;             /* +0xd4 byte 2 @2910fd */
    uint8_t _pad0d5[3];
    int32_t f_0d8;             /* +0xd8 dword 0 @291110 */
    void* f_0e0;               /* +0xe0 qword 0 @291116 */
};

/* mm_physics_scene ctx rings touched by helpers 1a57b0/1a7020 (s152). */
struct e_mm_physics_ctx_rings {
    uint8_t _pad0000[0x30];
    void* f_030_buckets;       /* ctx+0x30 ring buckets (event queue) */
    int32_t f_038_cap;         /* ctx+0x38 capacity */
    int32_t f_03c_off;         /* ctx+0x3c offset */
    int32_t f_040_cnt;         /* ctx+0x40 count */
    uint8_t _pad0044[0xf4];
    void* f_138_buckets;       /* ctx+0x138 ring buckets (body registry, 1a57b0) */
    int32_t f_140_cap;
    int32_t f_144_off;
    int32_t f_148_cnt;
};
struct e_mm_physics_body_header {
    uint8_t _pad00[0x10];
    void* buckets;             /* +0x10 child buckets (1a57b0 loop) */
    int32_t f_18;              /* +0x18 divisor (ring cap for child walk) */
    int32_t f_1c;              /* +0x1c base slot */
    int32_t f_20;              /* +0x20 child count */
};
struct e_event_set_friction_node {
    void* vtable;              /* +0x00 vt 0x140b69670 (over event 0x140b560a8) */
    void* body;                /* +0x08 arg2 */
    float friction;            /* +0x10 xmm2 arg */
};
struct e_event_create_trim_node {
    void* vtable;              /* +0x00 vt 0x140aeb4c0 (over event 0x140b560a8) */
    void* child_body;          /* +0x08 child from body buckets */
};

/* factory desc additions for below-run hosts (s152): +0x48..0x58 scalars, +0xc0 pos. */
struct e_scene_object_factory_desc_below {
    uint8_t _pad00[0x08];
    int32_t idx;               /* +0x08 */
    uint8_t _pad0c[4];
    void* name_buf;            /* +0x10 */
    int32_t name_len;          /* +0x18 */
    uint8_t _pad1c[0x14];
    float pos24[3];            /* +0x30 (+0xc0 in 892400) */
    float extra48;             /* +0x48 (892350 xmm6 / 892510 ebp dword) */
    float extra4c;             /* +0x4c (892510 xmm7) */
    float extra50;             /* +0x50 (892510 xmm6) */
    int32_t extra54;           /* +0x54 (8922a0 xmm6 float / 892510 esi dword -- per-host type) */
    int32_t extra58;           /* +0x58 (892400 xmm6 float / 892510 edi dword -- per-host type) */
};
/* ---- session 153: extract band (vehicle-body tick helpers beside the builders) ---- */
typedef struct e_vehicle_tick_ring {
    void *buckets;       /* +0x00 */
    int32_t cap;         /* +0x08 */
    int32_t off;         /* +0x0c */
    int32_t count;       /* +0x10 */
} e_vehicle_tick_ring; /* ring @body+0xf80 (4a00b0 leg1) and @body+0x408 (leg2) */

typedef struct e_vehicle_source_rec_108 {
    void *_pad00[0x18/8];
    float v18;           /* +0x18 leg-1 source lane */
    float v1c;           /* +0x1c */
    float v20;           /* +0x20 */
    float v24;           /* +0x24 lerped */
    float v74;           /* +0x74 lerped -- offsets per e153 body */
    float h108;          /* +0x108 prev height store */
    float h10c;          /* +0x10c cur */
    int32_t counter110;  /* +0x110 */
    float prev118;       /* +0x118 */
    float delta11c;      /* +0x11c */
} e_vehicle_source_rec_108;

typedef struct e_vehicle_tick_body {
    void *_pad1350[0x1350/8];
    /* +0x1350 buckets,+0x1358 cap,+0x135c off,+0x1360 count: averaging ring (4a09a0);
       +0x408/+0x410/+0x414/+0x418: leg-2 ring (4a00b0 second leg / 4a0c40 keys);
       +0x2c8 16-dword matrix written @4a0df0-dfe (4a0c40);
       +0x720/724/728 origin floats (subtracted in leg-2 transform) */
    void *_tail;
} e_vehicle_tick_body;
/* ---- session 154: light omni/spot spawn ctors (factory targets of 8922a0/892350) ---- */
typedef struct e_light_omni_obj {
    void *_pad000[0x200/8];
    float v200;            /* +0x200 pos24 qword copies @2ac9ea-f5 */
    double v208;           /* +0x208 */
    float v210;            /* +0x210 (qword @2ac9fc) */
    float lane218;         /* +0x218 = 1.0f */
    float lane21c;         /* +0x21c = 1.0f */
    float lane220;         /* +0x220 = 1.0f */
    float lane224;         /* +0x224 = stack0 float @2ac9d6 */
    uint16_t word228;      /* +0x228 = 0x101 @2ac9de */
    uint8_t _pad22a[0x230-0x22a];
} e_light_omni_obj; /* alloc 0x230, vt 0x140b58880 COL 0x140bf5c18 ".?AUc_scene_object_light_omni@@" */

typedef struct e_light_spot_obj {
    void *_pad000[0x200/8];
    float lane200;         /* +0x200 = 1.0f */
    float lane204;         /* +0x204 = 1.0f */
    float lane208;         /* +0x208 = 1.0f */
    float lane20c;         /* +0x20c = stack0 float @2ad196 */
    float lane210;         /* +0x210 = 1.0f; copied -> +0x4a0 in ctor @2adfac */
    uint8_t byte214;       /* +0x214 = 1 @2ad1a8 */
    uint8_t _pad215[3];
    void *ies_buf;         /* +0x218 str16 buf ("graphics/ies/ies_default.txtr" 29ch) */
    int32_t ies_len;       /* +0x220 = 0x1d @2ad1b6 */
    int32_t ies_cap;       /* +0x224 */
    uint8_t sub228_obj[0x284]; /* +0x228 mm_camera_perspective sub-object (vt 0x140b03a70, 194310 @2ad1f5) */
    float lane494;         /* +0x494 = 0.1f imm 0x3dcccccd @2adfb8 */
    float lane498;         /* +0x498 = [obj+0x20c] @2adfc2 */
    float lane4a0;         /* +0x4a0 = [obj+0x210] @2adfac */
    float lane4a8;         /* +0x4a8 = 1.0f qword @2ad20e */
    void *lane4b0;         /* +0x4b0 = 0 */
    int32_t lane4b8;       /* +0x4b8 = 0 */
    float lane4bc;         /* +0x4bc = 1.0f qword @2ad226 */
    /* +0x4c4..0x508 zeros @2ad231-7c */
} e_light_spot_obj; /* alloc 0x510, vt 0x140ba4088 COL 0x140bd0838 ".?AUc_scene_object_light_spot@@" */

typedef struct e_light_spawn_stack {
    void *container;       /* entry rcx (2ace70) / rcx (2adeb0) */
    void *pos24;           /* entry rdx (2ace70) / r8 (2adeb0) */
    int32_t idx;           /* entry r8d (2ace70) / r9d (2adeb0) */
    void *name;            /* entry r9 (2ace70) / [rsp+0xb0] (2adeb0) */
    float stackfloat;      /* [rsp+0xc0] (2ace70 arg5) / [rsp+0xb8] (2adeb0) */
} e_light_spawn_stack;
/* ---- session 155: static_mesh / light_tube / screen spawn ctors (factory targets of 892170/892400/892510) ---- */
typedef struct e_static_mesh_obj {
    void *_pad000[0x200/8];
    void *name_buf;        /* +0x200 str16 buf (copy of T1 @2a8a93-a6) */
    int32_t name_len;      /* +0x208 ([obj+0x208]=rng copy len @2a8a88-8b; zeroed first @2a8a84) */
    int32_t _pad20c;
    uint64_t lane210;      /* +0x210 = 0 qword @2a8ab3 */
    uint8_t byte218;       /* +0x218 = 0 @2a8aba */
    uint8_t _pad219[3];
    float lane21c;         /* +0x21c = 1.0f imm 0x3f800000 @2a8ac2 */
} e_static_mesh_obj; /* alloc 0x220, vt 0x140af1358 COL 0x140bd9a68 ".?AUc_scene_object_static_mesh@@" pefile s155, slot0 0x1402a88e0 */

typedef struct e_light_tube_obj {
    void *_pad000[0x200/8];
    float lane200;         /* +0x200 = 1.0f @2ae530 */
    float lane204;         /* +0x204 = 1.0f @2ae53b */
    float lane208;         /* +0x208 = 1.0f @2ae546 */
    float lane20c;         /* +0x20c = stackfloat0 [rbp+0x50] @2ae556 */
    float lane210;         /* +0x210 = stackfloat1 [rbp+0x58] @2ae564 */
    uint8_t byte214;       /* +0x214 = 1 @2ae56d */
    uint8_t _pad215[3];
} e_light_tube_obj; /* alloc 0x218, vt 0x140ba7a78 COL 0x140bed2c0 ".?AUc_scene_object_light_tube@@" pefile s155, slot0 0x1402ac220 */

typedef struct e_screen_obj {
    void *_pad000[0x200/8];
    uint64_t lane200;      /* +0x200 = 0 qword @2b06c0 */
    uint64_t lane208;      /* +0x208 = 0 @2b06c7 */
    uint64_t lane210;      /* +0x210 = 0 @2b06ce */
    uint64_t lane218;      /* +0x218 = 0 @2b06d5 */
    float lane220;         /* +0x220 = 1.0f @2b06dc */
    float lane224;         /* +0x224 = 1.0f @2b06e7 */
    float lane228;         /* +0x228 = 1.0f @2b06f2 */
    float lane22c;         /* +0x22c = 1.0f @2b06fd */
    int32_t lane230;       /* +0x230 = stackarg [rbp+0x68] @2b070b (dispatcher reads -> node+0x54 @88e8d0) */
    int32_t lane234;       /* +0x234 = [rbp+0x70] @2b0715 (node+0x58 @88e8d9) */
    float lane238;         /* +0x238 = [rbp+0x58] float @2b0721 (node+0x4c @88e8be) */
    float lane23c;         /* +0x23c = [rbp+0x60] float @2b072f (node+0x50 @88e8c7) */
    int32_t lane240;       /* +0x240 = [rbp+0x50] @2b073b (node+0x48 @88e8b5) */
    uint8_t _pad244[4];
} e_screen_obj; /* alloc 0x248, vt 0x140b51000 COL 0x140bc21e8 ".?AUc_scene_object_screen@@" pefile s155, slot0 0x1402b05a0 (C row) */

typedef struct e_static_mesh_spawn_stack {
    void *container;       /* entry rcx (r14) */
    void *pos;             /* entry rdx (rdi) */
    void *aux;             /* entry r8 (rsi) -> 20f8a0 rcx arg */
    void *name;            /* entry r9 (r13) */
    float stackfloat;      /* entry [rbp+0x77] idx / [rbp+0x6f] pos / [rbp+0x7f] name2 (see SYMBOLS s155) */
} e_static_mesh_spawn_stack;
/* --- E session 156 types --- */
typedef struct e_scene_cached_container {
    void *_pad000[1];           /* +0x00 (unexamined) */
    void *sub_ring08;           /* +0x08 sub-object ring header cleared @2a6906 (container+8) */
    void *_pad010[2];           /* +0x10..0x1f */
    void *ring1_buckets;        /* +0x20 (divl @2a691b) */
    int32_t ring1_cap;          /* +0x28 */
    int32_t ring1_off;          /* +0x2c */
    int32_t ring1_count;        /* +0x30 */
    void *ring2_buckets;        /* +0x38 (divl @2a6947) */
    int32_t ring2_cap;          /* +0x40 */
    int32_t ring2_off;          /* +0x44 */
    int32_t ring2_count;        /* +0x48 */
    void *probe_ctx;            /* +0x50 -> 1d2570 rcx @2a6928/54 */
} e_scene_cached_container; /* host+0xb4ef0 (893ac0/88ba90/892050) or host+0x4580 subobj (877700) */

typedef struct e_tile_zone_bounds {
    void *_pad000[0x200/8];
    int32_t lane200;            /* +0x200 = dword [rbp+0x7f] @316ce0 (spawn) */
    float vec204;               /* +0x204 = xmm8 lo @316cea (finalize reads) */
    float vec208;               /* +0x208 = xmm8 hi / 0x20c (finalize) */
    float vec20c;               /* +0x20c */
    float scale210;             /* +0x210 (finalize qx) */
    float scale214;             /* +0x214 */
    float scale218;             /* +0x218 */
    float ext21c;               /* +0x21c (finalize extents) */
    float ext220;               /* +0x220 */
    float ext224;               /* +0x224 */
    float f228;                 /* +0x228 = float [rbp+0x5f] @316d1f */
    float f22c;                 /* +0x22c = float [rbp+0x67] @316d2d */
    double one230;              /* +0x230 = 1.0 f64 @316d36 */
    uint8_t _pad238[0x2b0-0x238];
    double neg2b0;              /* +0x2b0 = -0.5*vec (316501) */
    double neg2b8;              /* +0x2b8 */
    double neg2c0;              /* +0x2c0 */
    double pos2c8;              /* +0x2c8 = +0.5*vec */
    double pos2d0;              /* +0x2d0 */
    double pos2d8;              /* +0x2d8 */
    double ext_lo2e0;           /* +0x2e0 = ext21c - qx */
    double ext_lo2e8;           /* +0x2e8 */
    double ext_lo2f0;           /* +0x2f0 */
    double ext_hi2f8;           /* +0x2f8 = ext21c + qx */
    double ext_hi300;           /* +0x300 */
    double ext_hi308;           /* +0x308 */
    uint32_t lane310;           /* +0x310 = 0 dword @316e10 (spawn tail) */
} e_tile_zone_bounds; /* alloc 0x318, vt 0x140b4f278 s152; finalize 316470 writes 0x2b0..0x308 doubles, then 178d90 product copied back 16 qwords into obj+0x230..0x2af (4x4 loop @316620-645) */

typedef struct e_logic_audio_obj {
    void *_pad000[0x200/8];
    float range_inner;          /* +0x200 = "range_inner" 2b5788 */
    float range_outer;          /* +0x204 = "range_outer" 2b57a7 */
    float audio_gain;           /* +0x208 = "audio_gain" 2b57c6 */
    int32_t play_duration;      /* +0x20c = "play_duration" 2b5802 */
    int32_t lane210;            /* +0x210 = 0 @2b5510 */
    uint8_t _pad214[4];
    void *start_filename;       /* +0x218 str16 "start_filename" 2b5682 */
    void *loop_filename;        /* +0x228 str16 "loop_filename" 2b56eb */
    void *end_filename;         /* +0x238 str16 "end_filename" 2b5754 */
    void *str248;               /* +0x248 str16-reset 2b5569 */
    void *str260;               /* +0x260 str16-reset 2b5591 */
    void *str278;               /* +0x278 str16-reset 2b55b9 */
    uint8_t underwater_affected; /* +0x290 byte "audio_underwater_affected" 2b57e4 (init 2b5300 sets =1 @2b5460) */
    uint8_t _pad291[7];
    uint8_t blend298[0x298+0xe8-0x298]; /* +0x298 c_math_blend_value_f 291010 (0xe8 per s152) */
} e_logic_audio_obj; /* alloc 0x388, vt 0x140b78910 COL 0x140be84c0 s156, slot0 0x1402b6430 */

/* E s157: common scene-object field-exchange layout (2a7160 head of every per-class exchange). */
typedef struct e_scene_object_common_fields {
    void *_pad000[0x108/8];
    int32_t lane108;            /* +0x108 int, mode-1 milli-scale (x1000.0) @2a7321 */
    int32_t lane10c;            /* +0x10c int, mode-1 milli-scale @2a7348 */
    void *id_str16;             /* +0x110 str16 "id" @2a71cc */
    void *parent_id_str16;      /* +0x128 str16 "parent_id" @2a723d */
    void *purchase_id_str16;    /* +0x1d8 str16 "purchase_interactable_id" @2a72ae */
    int32_t seasonal_flags;     /* +0x1ec "seasonal_flags" @2a72f0 (def 0) */
} e_scene_object_common_fields; /* exchange head 2a7160: +0x110/128/1d8 str16, +0x1ec int, +0x108/10c int pair consumed x1000.0 in mode-1 transform leg */

/* E s158: logic-audio dtor fan (2b6470 body + 2b6570 blend head) + edit-grid spawn (2af790 sighted) subobjects. */
typedef struct e_math_blend_value_f_dtor {
    void *vt;                   /* +0x00 vt 0x140b9fbd8 @2b6586 COL 0x140bd6f70 CHD ".?AU?$c_math_blend_value@M@@\x00" pefile s158 */
    void *holder10;             /* +0x10 holder clear 8ec420(&[+0x10],0) @2b6626 */
    void *holder20;             /* +0x20 holder clear 8ec420(&[+0x20],0) @2b6615 */
    void *str30;                /* +0x30 str16 fan 8d9470+free @2b65f3/01 (len @+0x38) */
    void *str48;                /* +0x48 str16 fan @2b65ca/d8 (len @+0x50) */
    void *str60;                /* +0x60 str16 fan @2b659f/af (len @+0x68) */
} e_math_blend_value_f_dtor; /* 291010 ctor span 0xe8; dtor head 2b6570 (210B) reverse fan + tail 8ec420(obj,0) @2b663d */

typedef struct e_scene_object_edit_grid_spawn {
    void *_pad000[0x200/8];
    void *q200;                 /* +0x200 zero @2af78e (r13d=0) */
    int32_t lane208;            /* +0x208 zero dword @2af895 */
    uint16_t lane20c;           /* +0x20c zero word @2af89c */
    void *str210;               /* +0x210 str16-reset 17b550 @2af8b2 (pair zero first @2af8a4-ab) */
    int32_t lane220;            /* +0x220 zero @2af8b8 */
    void *str228;               /* +0x228 zero qword @2af8bf */
    void *str230;               /* +0x230 str16-reset 17b550 @2af8d4 */
    int32_t lane240;            /* +0x240 = [rbx]=[r8] dword @2af8da (ebx=[r8] @2af815) */
    void *q248;                 /* +0x248 zero @2af8e1 */
    void *q250;                 /* +0x250 zero @2af8e8 */
    void *q258;                 /* +0x258 zero @2af8ef */
    void *q260;                 /* +0x260 zero @2af8f6 */
    void *q268;                 /* +0x268 zero @2af8fd */
    void *q270;                 /* +0x270 zero @2af904 */
} e_scene_object_edit_grid_spawn; /* alloc 0x278 @2af7be, vt 0x140b0d2e0 COL 0x140bd2c88 CHD ".?AUc_scene_object_edit_grid@@\x00" pefile s158, slot0 0x1402af6c0, base 2a6c50 @2af87e, tail 2af000 @2af90e; SIGHTED via 891fd0 only, NO E row -- future session frames 2af790 entry if wanted */

/* E s159: edit-grid spawn tail (2af790 ctor tail + 2af000 mode sizes) + strip-copy host ring (891d80). */
typedef struct e_scene_object_edit_grid_mode {
    float size200;              /* +0x200 mode triple[0] by 2af000 switch (1:7.5 2:22.5 3:16.5 4:36.5 5:0.75 6:36.5 7:5.0) */
    float size204;              /* +0x204 triple[1] (1:7.5 2:20.5 3:6.0@2af100 4:10.0 5:0.25 6:20.5 7:6.0@2af100) */
    float size208;              /* +0x208 triple[2] (1:15.0 2:57.25 3:18.5 4:35.0 5:1.75 6:36.5 7:25.0) */
    uint16_t pad20c;            /* +0x20c zero word @2af89c */
    void *str210;               /* +0x210 str16-reset 17b550 @2af8b2 */
    int32_t lane220;            /* +0x220 zero @2af8b8 */
    void *str228;               /* +0x228 = child ptr (zero @2af8bf; freed+sized-delete 0x408 in dtor 2af700 C-claimed) */
    void *str230;               /* +0x230 str16-reset 17b550 @2af8d4 */
    int32_t mode240;            /* +0x240 = [r8] dword @2af815/da (2af000 switch 1..7) */
    void *bounds248;            /* +0x248 bounds box written by 1856c0 via 2af000 call @2af133/19f (zeroed @2af8e1..270 span) */
} e_scene_object_edit_grid_mode; /* alloc 0x278 @2af7be; vt 0x140b0d2e0 COL 0x140bd2c88 TD ".?AUc_scene_object_edit_grid@@" pefile s159; base 2a6c50 F/I; tail 2af000 mode sizes */

typedef struct e_factory_strip_ring {
    void *buf;                  /* +0xb6e68 host+0xb6e68 0x80B-elem buffer @891e0d */
    int32_t cap;                /* +0xb6e70 divl divisor @891e03 */
    int32_t off;                /* +0xb6e74 head offset */
    int32_t count;              /* +0xb6e78 loop bound @891de6 */
} e_factory_strip_ring; /* 891d80: copies 4 doubles/elem -> 16B float ring -> 564e40(host,a,b,&ring) @891ec8 */
/* E s160: edit-grid world AABB (1856c0 output at obj+0x248) + spawn-wrapper name/counter lanes (567a10). */
typedef struct e_edit_grid_world_aabb {
    double min_x;               /* +0x00 folded min over 8 transformed corners @185a58-d16 (seed @185a65-75, folds corners 1..7) */
    double min_y;               /* +0x08 */
    double min_z;               /* +0x10 */
    double max_x;               /* +0x18 */
    double max_y;               /* +0x20 */
    double max_z;               /* +0x28 */
} e_edit_grid_world_aabb; /* at edit-grid obj+0x248 (spawn zero qwords +0x248..270 @2af8e1-270 s159); built by 1856c0(out=obj+0x248, pose=obj+8, half-extents=&stack box) @2af19f; input box = 6 doubles {-hx,-hy,-hz,+hx,+hy,+hz} built in 2af000 from mode triple*0.5 @2af161-199 */

typedef struct e_edit_grid_spawn_host {
    float _pad000[0x8/4];
    int32_t counter08;          /* +0x08 incl @567aa2 then read as r9d tag @567aa5 (post-inc) */
    uint8_t _pad00c[0xd0-0xc];
    void *ring_d0;              /* +0xd0 ring base lea @567ac3 (2af790 rcx arg; ring {buf@+0,+8 cap,+0xc off,+0x10 size}) */
    uint8_t _pad0e0[0xe0-0xd8];
    int32_t mode_counter_e0;    /* +0xe0 dword @567a37 -- "edit%u" %u arg (snprintf 923b0 @567a4a, fmt 0x140b931d0) AND r8d source */
} e_edit_grid_spawn_host; /* 567a10 wrapper: snprintf "edit%u",[host+0xe0] -> temp -> 2af790(host+0xd0, pose, &[rsp+0x30]=1, tag=[host+8]post-inc, &temp) @567aca */
/* E s161: XML tree-populate holder (91a080) + typed holder (1f6ed0) layouts. */

/* Holder passed as rcx to 91a080 (564e40 [-0x30] / 564fa0 [-0x30]) and 1f6ed0 (rcx).
   Mode dispatch is on +0x20; byte +0x24 selects find-vs-create in 91a080 mode0
   and walk-vs-copy in 1f6ed0 mode0. Sub-stream at +0x18 is the doc/ctx object;
   sub-stream at +0x10 is the byte-stream desc used by mode1 legs. Layout below
   is the union of fields actually touched by either body (offsets verbatim). */
typedef struct e_xml_typed_holder {
    void *val00;                /* +0x00 memcpy src on 1f6ed0 MODE1 @1f7022 / [stream+0] base */
    uint8_t _pad08[0x10-0x08];
    void *stream10;             /* +0x10 stream desc {buf0@+0, buf8@+8, len@+0x10, dir_byte@+0x14} read @91a268 / @1f6f36 */
    void *ctx18;                /* +0x18 doc/ctx (91a080: [ctx+0x30/38] child list head/tail; 1f6ed0: serialise arg r8 @1f6f1c) */
    int32_t mode20;             /* +0x20 mode: 0=tree, 1=stream (91a09b / 1f6eeb) */
    uint8_t flag24;             /* +0x24 flag byte: 91a0bd (0=find children, 1=create) / 1f6f15 walk-vs-copy; [holder+0x24]==1 @91a217 gates identity-skip */
    uint8_t _pad25[0x28-0x25];
    void *child30;              /* +0x30 first child (head) @91a0d9 [ctx+30]; siblings via +0x58 next @91a166 */
    void *child38;              /* +0x38 last child (tail) @91a3bd */
} e_xml_typed_holder; /* 91a080 rcx=rbp holder / 1f6ed0 rcx=r14 holder; mode20 dispatch @91a09b & @1f6eeb */

/* 62B-ish tree node allocated by 91a080 create path via 8ed140 (0x60 request @91a345) and by 1f6ed0/C walk consumers.
   Field offsets are those written @91a358-3be (create) verbatim; +0x58 is next-sibling per walk @91a166. */
typedef struct e_xml_tree_node60 {
    void *name_ptr;             /* +0x00 name char* (strlen-matched @91a10b/183) */
    void *name_len;             /* +0x08 name len qword @91a38e (also len slot @91a405) */
    void *text10;               /* +0x10 text ptr (strlen walk @91a372 r15) */
    void *text18;               /* +0x18 */
    void *parent20;             /* +0x20 parent ptr @91a3c1 ([node+0x20]=ctx) */
    int32_t kind28;             /* +0x28 =1 @91a363/410 */
    void *child30;              /* +0x30 first child @91a3ae / @91a45e */
    void *child38;              /* +0x38 last child @91a3bd / @91a462 */
    void *sibling40;            /* +0x40 zeroed @91a36e/41b */
    void *prev50;               /* +0x50 prev sibling @91a39c/a4 */
    void *next58;               /* +0x58 next sibling @91a166 walk / @91a3a4 link */
} e_xml_tree_node60; /* alloc 0x60 via 8ed140 @91a34e/3fd; name "Trees" @0x140b92de8 / "T" @0x140b90f74 children */

/* Float-ring elem appended by 91a080 (16B stride, ring {buf,+8 cap,+0xc off,+0x10 count} @91a1c0).
   Identity elem {0,0,0,1.0f} = movaps const 0x140bb5d90 pefile s161; stored via 191b30 key @0x140b0f804 verbatim. */
typedef struct e_xml_float_elem16 {
    float x;                    /* +0x00 (identity 0.0f) */
    float y;                    /* +0x04 */
    float z;                    /* +0x08 */
    float w;                    /* +0x0c (identity 1.0f imm 0x3f800000 @91a208) */
} e_xml_float_elem16; /* 91a080 append slots @91a201-210 / @91a621-628; skip test @91a492-c3 */
/* E s162: cached-host sweep/dispatch legs (893b50/8943f0) over host+0xb6e80. */

/* Cached scene object probed by 893b50 (8 legs) and 8943f0 (19 legs) via vtable slots.
   Only the slot offsets actually dispatched are recorded (verbatim from dumps); object identity/RTTI is F/B lane. */
typedef struct e_cached_host_obj {
    void *vt;                   /* +0x00 vtable; probed slots: 893b50 {0x28,0x10,0x18,0x30,0x50,0x48,0x58}; 8943f0 {0x28,0x130,0x10,0x20,0x18,0x30,0x48,0x50,0x58,0x60,0x80,0x78,0x68,0x70,0x88,0x90,0x98,0xb0,0xc8,0xa8,0xb8,0xc0} */
    double pose00[12];          /* +0x08..+0x67 pose doubles copied by dispatcher 88ade0 @88ae70-b8 (caller context s162) */
    void *name200;              /* +0x200 str16 buf @894488 (8943f0 first-leg temp source) */
    int32_t name208_len;        /* +0x208 str16 len @89446d */
    void *str210;               /* +0x210 str16 buf @8947e3/@8948a8 (0x48/0x50 legs) */
    int32_t str218_len;         /* +0x218 str16 len @8947c8/@89488d */
} e_cached_host_obj; /* at host+0xb6e80; alloc sizes per leg in 893b50 sweep; NULL-checked before every dispatch */

/* Host object shared by s151-s162 factory legs (offsets verbatim): ring at +0xb53d0 appended in 893b50 (8 helper legs) and 8943f0 (2 legs). */
typedef struct e_cached_host {
    void *vt;                   /* +0x00 */
    uint8_t _pad08[0xb4ef0-0x08];
    void *cache_container_b4ef0; /* +0xb4ef0 clear via 2a68f0 @89438a (s156) */
    void *b4f40;                /* +0xb4f40 notify target (slot0x18/0x8 tail @8943b8/c5) */
    uint8_t _padb4f48[0xb53d0-0xb4f48];
    void *ring_b53d0;           /* +0xb53d0 ptr ring {buf@+0,cap@+8,off@+0xc,count@+0x10} -- 893b50 appends 8 children; 8943f0 legs 0x10/0x20 append too */
    void *obj_b53f8;            /* +0xb53f8 cached-slot obj ([host+0xb53f8] slot0x8 gate @89437c; rcx for all 567xxx wrappers) */
    void *ring_b5688;           /* +0xb5688 (rdx for 568750/5688b0 legs @894801/c6) */
    void *obj_b6e80;            /* +0xb6e80 cached obj probed above (zeroed @89438f after sweep) */
    void *b7ef0;                /* +0xb7ef0 (r8 for 5675b0 first leg @8944a2) */
} e_cached_host; /* 893b50 rcx=rdi / 8943f0 rcx=rsi; dispatcher owners 88aa30/88ade0 sighted only */


/* E s163: debris-dialog elem (894f00) + pose-apply rings (895530) over same host family. */

/* Dialog element iterated by 894f00 from host ring +0xb54c8 (offsets verbatim from dump e163_894f00.txt). */
typedef struct e_debris_dialog_elem {
    void *vt;                    /* +0x00 */
    uint8_t _pad08[0x210-0x08];
    void *name210_buf;           /* +0x210 name str16 buf @894f89 (empty-check *buf==0 @894f90) */
    int32_t name218_len;         /* +0x218 name len @894faa/004 */
    int32_t name21c_capflag;     /* +0x21c [elem+0x21c] cmp 0 @894fdd (temp-str16 grow guard source) */
    uint8_t _pad220[0x228-0x220];
    void *obj228;                /* +0x228 dialog obj (0x408 alloc; freed via 8df050+95c65c; stored @8950a1, cleared @8954a3) */
    void *tmp230_buf;            /* +0x230 temp str16 buf @894fb6/fd8 (target of 17ca10) */
    int32_t cached238_len;       /* +0x238 cached name len @894fa3/00b (memcmp-skip compares) */
} e_debris_dialog_elem; /* sizeof >= 0x23c; name-full at +0x210 len+0x218; verify-before-growth in header */

/* Host ring swept by 895530 (24 legs, offsets verbatim) / 894f00 leg at +0xb54c8.
   Ring header shape {buf@+0,cap@+8,off@+0xc,count@+0x10} as in TYPES-E s162; legs are contiguous rings
   from +0xb5408 (buf) stepping +0x18 per ring: buf+12? recorded verbatim per leg in SYMBOLS-E s163. */
typedef struct e_pose_ring_host {
    void *vt;                    /* +0x00 */
    uint8_t _pad08[0xb5408-0x08];
    void *ring0_b5408_buf;       /* +0xb5408 buf leg0 @89559d; subsequent legs +0x18 each (SYMBOLS-E s163 leg table) */
    int32_t ring0_b5410_cap;     /* +0xb5410 cap (divisor @895597) */
    int32_t ring0_b5414_off;     /* +0xb5414 off @89557f */
    int32_t ring0_b5418_count;   /* +0xb5418 count @89555f */
    /* ... 22 more rings through +0xb5638 buf / +0xb5648 count; see SYMBOLS-E s163 -- do not compact without re-verifying */
    void *ring23_b5638_buf;      /* +0xb5638 buf final leg @897157 */
} e_pose_ring_host; /* 895530 rcx=rsi host; rdx=r15 pose-src; r8=rdi float*16; element+8 = sub-obj for 17a260 */

/* E s164: NO structs claimed -- 893000 (K label contains_file_open_dialog_cwd_pair_893000) and 897290
   (C/F/I conflict at CONFLICTS.md:901) are sighted/endorsed-inside only (SYMBOLS-E s164 NOTE +
   PROGRESS-E s164). Layouts recorded in PROGRESS only to avoid colliding with the open conflict:
   893000 OPENFILENAME stack frame [rbp-0x50] lStructSize 0x98 / title-filter slot [-0x38]="Meshes" /
   [rbp+0]="rom" / nMaxFile 0x104 / flag dword 1 @[-0x24] (verbatim s164, K owns semantics);
   897290 transition state {vt@+0x00 seq 0x140afefd8->0x140b00550->0x140b15180, dword@+0x2f0=0,
   camera subobj@+0x328 (vt 0x140b4f660, floats {-1,+1,-1,+1} @sub+0x278..0x284), UI subobj@+0x5c8}
   (verbatim s164, C/F/I own). Do not mint TYPES rows for either until owners/arbitrator settle. */

/* E s165: c_application_state_tile_editor (vtable 0x140bb01f0, COL 0x140bc34c0) -- slots 5/9/11
   claimed this session (889ee0/88aa30/88ade0); slot22 88ba90 A row stands (endorsed-inside).
   Offsets verbatim from dumps e165_889ee0.txt / e165_88aa30.txt+e165_88ad2a_ctx.txt / e165_88ade0.txt.
   Vtable pefile-verified s165 (e165_verify_out.txt): start 0x140bb01f0, pre qword COL 0x140bc34c0;
   slot0 0x140899d40 (scalar-deleting dtor), slot1 0x14086e1d0, slot2 0x140884d40, slot3 0x140889df0,
   slot4 0x140889e00, slot5(+0x28) 0x140889ee0, slot6(+0x30) 0x14008fce0 (empty stub),
   slot7(+0x38) 0x14088a4f0, slot8(+0x40) 0x14088aa00, slot9(+0x48) 0x14088aa30,
   slot10(+0x50) 0x14008fce0, slot11(+0x58) 0x14088ade0, slot12(+0x60) 0x14088b310 (1920B, unclaimed),
   slot22(+0xb0) 0x14088ba90 (A-conflict, endorsed-inside).
   Float/string consts pefile-verified s165: 1.0f @0x140bb434c, pi/2=1.5707963 @0x140bb44f8,
   2.5f @0x140bb4790, 10000.0f @0x140bb4d44, 0.65f @0x140bb41d8, -1500.0f @0x140bb5478,
   0.08f @0x140bb3f20, -0.0 mask @0x140bb6380, {0,0,0,1.0f} @0x140bb5d90;
   immediates {-1100.0f(0xc4898000), -pi(0xc0490fdb), 0.6f(0x3f19999a)} @88abd8/ef/f9;
   ".xml" @0x140b0f11c, "/" @0x140b851a4, "bin" @0x140b8596c, "vehicle" @0x140b858f8,
   "D"/"E" @0x140b17210/@0x140b172d0; MessageBoxW IAT 0x140a979d8 (USER32, pefile s165). */

typedef struct e_tile_editor_host {
    void *vt;                   /* +0x00 vtable 0x140bb01f0 (slots 5/9/11 claimed s165; slot22 A) */
    uint8_t _pad08[0x828-0x08];
    void *field828;             /* +0x828 deref'd by 88aa30 gate @88aa5e (889e60(ret)+0x828 -> +0x50 vcall) */
    uint8_t _pad830[0xb4ee0-0x830];
    void *obj_b4ee0;            /* +0xb4ee0 [obj+0x80] gate @88aaae/ad4a (891180 target base +0x78 after) */
    void *ring_b4ef8_buf;       /* +0xb4ef8 ring buf (889ee0 walk @889f50); cap@+0xb4f00 off@+0xb4f04 count@+0xb4f08 */
    int32_t ring_b4f00_cap;     /* +0xb4f00 divisor @889f4a */
    int32_t ring_b4f04_off;     /* +0xb4f04 */
    int32_t ring_b4f08_count;   /* +0xb4f08 loop count @889f30 */
    uint8_t _padb4f0c[0xb5310-0xb4f0c];
    uint8_t byte_b5310;         /* +0xb5310 ray/pose gate byte @88af02/09 (71dad0/71e140/71f1e0 host) */
    uint8_t _padb5311[0xb53b8-0xb5311];
    int32_t mode_b53b8;         /* +0xb53b8 set 0 (0x2c @88ac18) / 1 (0x1a @88ac31) / 2 (0x27-fallthrough @88ad2a) */
    uint8_t byte_b53c0;         /* +0xb53c0 checked @88ae58 (je skip geo); cleared @88af0b */
    uint8_t _padb53c1[0xb53d0-0xb53c1];
    void *ring_b53d0;           /* +0xb53d0 ptr ring (s162 append target; 88aa30 71cc90/71cd00 rcx) */
    void *slotobj_b53f8;        /* +0xb53f8 56b3a0(rcx=lea) @88ac60 (s162 cached-slot obj) */
    uint8_t _padb5400[0xb5688-0xb5400];
    uint8_t pose_ctx_b5688[0x18]; /* +0xb5688 pose ctx (rdx for 71e140/2a6f90/1a4010) */
    uint8_t _padb56a0[0xb6e80-0xb56a0];
    void *cached_b6e80;         /* +0xb6e80 cached scene obj (pose doubles +0x08..0x87; +0x68/70/78 floats @88ab90) */
    uint8_t _padb6e88[0xb7e68-0xb6e88];
    float pose_b7e68[3];        /* +0xb7e68/6c/70 pose floats (889ee0 writes; 895530-callers pose) */
    uint8_t byte_b7e74;         /* +0xb7e74 event gate @88aa9a (0x28/2f/2e/0x27 arms) */
    uint8_t byte_b7e75;         /* +0xb7e75 @88aaeb (0x2f 71cd00-vs-71cc90 select) / @88ac4e (0x27) */
    uint8_t byte_b7e76;         /* +0xb7e76 @88ac57 (0x27) / @88ae60 (tick geo gate) */
    uint8_t byte_b7e77;         /* +0xb7e77 @88b0b2 (574/57c integrate gate) */
    uint8_t byte_b7e78;         /* +0xb7e78 set 1 @88af7d (tick unconditional) */
    uint8_t byte_b7e7c;         /* +0xb7e7c toggled by 0x34 arm @88adae-b8 (sete) */
    uint8_t byte_b7e7d;         /* +0xb7e7d @88af84 (vcall+0x8 pose leg gate) */
    uint8_t byte_b7e7e;         /* +0xb7e7e set 1 when 1a4010 succeeds @88b08d */
    uint8_t _padb7e7f[0xb7e88-0xb7e7f];
    double out_b7e88;           /* +0xb7e88 1a4010 out movups copy @88b099 */
    double out_b7e98;           /* +0xb7e98 */
    uint8_t _padb7ea0[0xb7ef0-0xb7ea0];
    void *ring_b7ef0;           /* +0xb7ef0 ring walked+destroyed by 889ee0 @88a020/58 */
} e_tile_editor_host; /* sizeof >= 0xb7ef8; extends e_cached_host (s162) with dispatcher fields verbatim */

/* Pose/lag state floats on same host (88ade0 tick; offsets verbatim, absolute):
   target doubles @+0x358/360/368 (cvtpd2ps, delta vs +0x580/584/588);
   lagged vec A @+0x550/554/558 (*xmm9) -> subtract from +0x58c/590/594 @88b186;
   lagged vec B @+0x544/548/54c (*xmm8) -> add @88b1f4;
   angular state @+0x574 (xmm9*2.5 += ) / @+0x57c (xmm8*2.5 += ) @88b0bb-eb -- event 0x21 sets
   @574=-pi @57c=0.6; cap field @+0x59c (-1100.0f @88abd8; maxss floor -1500.0f @88b2c8).
   These overlap e_cached_host ring region? NO -- +0x544..+0x5a0 is below +0xb4ee0 (separate subobj). */

/* 4c4010 child register elem (0x20 alloc @4c43be; offsets verbatim): */
typedef struct e_xml_child_elem20 {
    void *name_buf;             /* +0x00 str16 buf (17b550 init, 17ca10+9a1120 fill @4c4428/41) */
    int32_t name_len;           /* +0x08 len (= [-0x58] container len @4c4449) */
    uint8_t _pad0c[0x10-0x0c];
    void *sub10;                /* +0x10 swapped with [-0x50] @4c4450 */
    int32_t sub18;              /* +0x18 swapped with [-0x48] @4c4462 */
} e_xml_child_elem20; /* 0x20 bytes; [elem+0x338]=1 set on 4714b0 ret (child object flag, not this elem) */

/* 8bd3f0 ring (generic TYPES-E ring shape, stride 0x90): {buf@+0,cap@+8,off@+0xc,count@+0x10};
   elem stride 0x90 (lea rdx,rdx,8 shl4 @8bd41a-1e); per-elem clear 8def80(rcx=elem) @8bd42a.
   cap==0 leg zeroes off only @8bd45e (buf/count untouched verbatim). */

/* E s166: vtable 0x140bb01f0 continuation -- slot12 88b310 claimed; slots 3/4/8 gap chunks sighted;
   callees 88a130 (lag/matrix) + 8904f0 (history prune/respawn) claimed. Extends e_tile_editor_host (s165).
   Vtable pefile-verified s166 (e166_verify_out.txt): start 0x140bb01f0, pre COL 0x140bc34c0
   (TD RVA 0xce45b8 ".?AUc_application_state_tile_editor@@" @0x140ce45b8, sig 0x40a97e18);
   slot0 899d40, slot1 86e1d0, slot2 884d40 (H init), slot3 889df0 (12B gap thunk ->2a68f0),
   slot4 889e00 (24B rec + fetched 889e18/889e4a ->89da60), slot5 889ee0 (E s165),
   slot6 08fce0, slot7 88a4f0 (B/I/J render conflict), slot8 88aa00 (33B gap fwd ->[+0x828]+0x48),
   slot9 88aa30 (E s165), slot10 08fce0, slot11 88ade0 (E s165), slot12(+0x60) 88b310 NEW s166,
   slots13-21 08fce0, slot22(+0xb0) 88ba90 (A). Floats pefile s166: 0.55@bb416c, 0.4@bb40d4,
   0.28@bb4064, 32767@bb4d94, 2pi@bb49d8, 1.0@bb434c; identity seeds bb5630 f64{1,0} bb60c0 f64{0,1}
   (f32 quads masked, do not read as floats); -0.0 masks bb6380 f32 / bb6350 f64-pair. */

typedef struct e_pose_state_subobj {
    uint8_t byte0;              /* +0x00 mode byte (88b310 sets 0/1 @88b36f/ba) */
    uint8_t _pad01[0x04-0x01];
    float f04;                  /* +0x04 pose float (88b3ee) */
    float f08;                  /* +0x08 */
    float f0c;                  /* +0x0c */
    float vec10[3];             /* +0x10/14/18 (71dad0 out -> copied to +0x1c/20/24 when ([+0xa8]&~2)==0 @88b4b7) */
    float vec1c[3];             /* +0x1c */
    float mat28[9];             /* +0x28..0x48 (9 floats cvtpd2ps from [cached+8..] @88b3fd-7f) */
    uint8_t _pad4c[0xa8-0x4c];
    int32_t dword_a8;           /* +0xa8 flags (testl $~2 @88b4b7) */
    int32_t dword_ac;           /* +0xac compared vs edi (stack arg50) @88b3b2 */
    uint8_t byte_b0;            /* +0xb0 mirror of byte0 (@88b372/3bd) */
} e_pose_state_subobj; /* at self+0xb5310; sizeof >= 0xb1 */

/* 88a130 lag/matrix state on host (absolute offsets verbatim @88a130 dump):
   prev floats @+0x580/584/588 (lagged toward +0x58c/590/594 by 0.55);
   target floats @+0x58c/590/594 (88ade0 tick blends into these s165);
   angular prev @+0x570/578 (lagged toward @+0x574/57c by 0.4); angular @+0x574/57c (88aa30 0x21 resets);
   cap prev @+0x598 (lagged toward @+0x59c by 0.28); cap @+0x59c;
   matrix4 @+0x2f8..0x348 (9 movsd stores @88a3ae-fa, 0x310/0x330 skipped; +0x2f0 is the +0x8-vcall obj base);
   origin doubles @+0x358/360/368 (written @88a476/48e/49b; read as tick targets s165).
   8904f0 history ring @self+0xb6e68 {buf@+0,cap@+8,off@+0xc,count@+0x10} elem stride 0x80,
   pose doubles @elem+0x60 (movups) / +0x70 (movsd); mode @+0xb7e80 (0/1/2);
   radius base double @+0xb7ea0; slack double @+0xb7ed0 (mode0 radius = [b7ea0]+[b7ed0]);
   out doubles @+0xb7e88/98 (1a4010 out s165); far-int ring @+0xb7eb0 {buf,cap@+8,off@+0xc,count@+0x10}
   (freed/zeroed @88b707-22 and @89072c); flag @+0xb7ec0 (mode0 respawn gate);
   arg @+0xb7ea8 passed to 890c00 @890968. byte_b7e7f (88b310 stores r12b @88b398/700) gates 8904f0 entry @890541. byte_b7e77 set by 88b310 tail @88ba6c. */

/* E s167: vtable 0x140bb01f0 slots 0/1 closed; extends e_tile_editor_host (s165-s166).
   Vtables pefile-verified s167 (e167_verify_out.txt):
   - TILE 0x140bb01f0 COL 0x140bc34c0 TD 0x140ce45b8 ".?AUc_application_state_tile_editor@@"
     (sig 1 off 0); slot0 899d40 NEW, slot1 86e1d0 NEW (shared), slot2 884d40 (H),
     slot3 889df0 gap, slot4 889e00 (E s166), slot5 889ee0 (E s165),
     slot6 08fce0 stub, slot7 88a4f0 (B/I/J conflict), slot8 88aa00 gap,
     slot9 88aa30 (E s165), slot10 08fce0, slot11 88ade0 (E s165),
     slot12 88b310 (E s166), slots13-21 08fce0, slot22 88ba90 (A).
   - COMPONENT 0x140b9fd30 COL 0x140bc5368 TD 0x140cce988
     ".?AUc_application_state_component_editor@@"; slot0 89bd10 (endorsed-inside,
     single-body deleting dtor, plain sized-free 0x9628), slot1 86e1d0 SHARED,
     slot2 86e2f0 / slot3 86fcb0 / slot4 86fcc0 / slot5 86fd90 / slot7 8701d0 (G) /
     slot8 8745d0 / slot9 874790 / slot11 874fc0 / slot12 875400 / slot22 875e90
     (all sighting-only s167 walk; owner lanes decide).
   - BASE 0x140afefd8 COL 0x140bd0e70 TD 0x140cd5830
     ".?AU?$mm_application_state@Uc_application_data@@@@" (sig 1 off 0);
     slot0 898140 (unclaimed, sighted-only), slots1-22 08fce0 stub (c2 0000 ret imm16).
   - CBIMPL 0x140b10f28 COL 0x140bc1ae8 TD 0x140cdf1d0 ".?AV?$CCallbackImpl@$0BE@@@"
     (sig 1 off 0); slot3 86e180 (NO row s167, SteamAPI_UnregisterCallback leg). */

/* 86e1d0 timed ring: receiver rdx (rcx ignored); ring at [arg2+0x1a0]
   {buf@+0,cap@+8,off@+0xc,count@+0x10} elem stride 0x98 (H 1ac7e0/1ac8c0 rows);
   init count 3; names idx0 "Editor"@b16d68 / idx1 "Logic"@ba7810 /
   idx2 "Graphics"@b9fe10 (pefile s167). mm_material empty-vt @b86410
   (COL 0x140bf54e8 TD ".?AUmm_material@@" @0x140cd8730; slot0 1bb170)
   stamped in dtors at [subobj+0x68] (899da0 @899eea) / [+0x4628] (89bd10 @89bdb0).
   Dtor flag byte (edx): bit0 = delete (plain 9b6ac0 / sized 95c65c),
   bit2 (tile only) = aligned leg -> 08fce0(rcx,0xb8080,0x20) NO free verbatim. */
/* s168: editor dtor subobject families (dispositioned s168, no new vtable).
   899f90 subobject {free-pair +0x60/+0x68; ring-pair +0x38/+0x40 (+0x44 tail);
   free-pair +0x20/+0x28 (+0x2c tail); 898340-ring at +0x08 stride 0x18
   {buf@+0,cap@+8,off@+0xc,count@+0x10} destroyed via 89da60};
   89a390 subobject: holder @+0xfc8 (8ec660), eh vec @+0xd40 (stride 8 count
   0x51), eh vec @+0xae0 (stride 8 count 0x4c), holders @+0xad8/ad0/ac8/ac0,
   drawable stamp @+0x7f0 vt 0x140b8e530, material stamps @+0x770/740/710/
   5f0/580/4e0/398/360/330/300 all 0x140b86410, 89a1b0 @+0x240, eh vec
   @+0x188 (stride 0x10 count 5), material stamps @+0x130/098/058/030/008;
   898140 base size 0x2f0 (sized-free), base vt 0x140afefd8 COL 0x140bd0e70
   TD mm_application_state@c_application_data. mm_drawable_geometry stamp
   vt 0x140b8e530 COL 0x140be8a78 TD ".?AU?$mm_drawable_geometry@Umm_vf_pos_uv@@@@" @0x140cdc098.
   89be30 subobject: eh vec @+0x80 stride 0x78 count 0x43, 8cb370 rings @+0x68/
   +0x48/+0x28/+0x08. 8846d0 definition dtor: eh vec stride 0xa0 counts
   5 (@+0x2948) / 0x1b (@+0x1848), 327a40 legs x15, eh vec @+0xf40 count 0x9b.
   73a480 legs: eh vec stride 0x10 count 0x43 stub dtor @+0x860/+0x430/+0x00. */
/* E s169: c_material_ssao / c_material_tonemap dtor pair (extends s168 editor-dtor family).
   - c_material_ssao vt 0x140b0a618 COL 0x140be9a98 TD ".?AUc_material_ssao@@"
     @0x140cd4b20 (sig1/off0/cd0); slot0 89a230 (wrapper, size 0xc0 sized-free)
     -> body 89a1b0 (3 free-pairs @+0x10/+0x28/+0x40 with counts @+0x18/+0x30/+0x48,
     tails @+0x1c/+0x34/+0x4c; stamp mm_material 0x140b86410 @89a211).
   - c_material_tonemap vt 0x140b7d168 COL 0x140be6910 TD ".?AUc_material_tonemap@@"
     @0x140cd5d08; slot0 89a150 (single-body: eh-vec +0x58 stride 0x10 count 5
     dtor 17b520, stamp 0x140b86410, sized-free 0x110).
   - Sibling 89a110 (55B): eh-vec +0x58 (0x10, 5, 17b520) + stamp 0x140b86410,
     NO flag/free, zero inbound (E8 0, qword 0) -- possible chunk continuation;
     NO row s169 (see NOTE in e169_symbols.txt).
   - 8846d0 definition dtor (1641B, J/B lane): subobject span +0x00..+0x2d08,
     reverse teardown; eh-vec legs @+0x2948 (0xa0,5,327a40) / @+0x1848 (0xa0,0x1b,
     327a40) / @+0xf40 (8,0x9b,8d4a80) / @+0x8a0 (0xa0,3,327a40); 327a40 legs x16
     @+0x16b0..+0x3a0 step 0xa0 (J embedded_struct_a0_clear_rings); holder @+0x1418
     (8ec660); 8db930 chunk @+0x2f8 (12B prologue, census-only);
     8d1fe0 @+0x258; 8cae00 @+0x240 (J); 8d9470 x6 @+0x220..+0x178 step 0x18
     (D/I conflict holder-inner); 89d0e0 @+0xf8 (C); [obj+0xf0] slot0 edx=1
     @884c81; 8cb010 @+0x90 / 8cb1c0 @+0x78 / 8cb370 @+0x60/+0x48 (B/J conflicts;
     tail rbx+=0x48 @884cfb, early-out ret @884d38 when [+0x8]==0). */
/* E s170 addendum (append verbatim to TYPES-E.h; no struct minted).
   89a760 material-subobject span facts (s170):
   - sub-object span [self+0x00 .. self+0x2c10) proven by call-site
     arithmetic: menu caller lea rcx,[rdi+0x570] @89a6b2 + span 0x2c10
     -> +0x3180 (menu size 0xccbe0); game caller lea rcx,[rsi+0xf238]
     @89b624 + 0x2c10 -> +0x11e48. Inside 89a760: compound leg reads
     [self+0x2c10] @89a77b (first field PAST the span) and stamps down
     to [self] @89ad83 -- span is [0x00, 0x2c10).
   - Stamp-target vtables (COL ptr at vt-8, TD name offset +0x10):
     0x140b0c5a0 -> COL 0x140bee878 TD 0x140ccdde0
       ".?AU?$mm_drawable_geometry@Umm_vf_pos_clr_normal@@@@" slot0 0x1408dd290
     0x140b0a440 -> COL 0x140bc7788 TD 0x140cdf310
       ".?AU?$mm_drawable_geometry@Umm_vf_pos_uv_clr@@@@" slot0 0x1408de7f0
     0x140b8e530 -> COL 0x140be8a78 TD 0x140cdc098
       ".?AU?$mm_drawable_geometry@Umm_vf_pos_uv@@@@" slot0 0x1408dd7a0
     0x140b86410 -> COL 0x140bf54e8 TD 0x140cd8730 ".?AUmm_material@@" slot0 0x1401bb170
       (16B base deleting-dtor: flag-bit1 -> 95c65c(self,0x10), pefile s170)
     0x140b4da60 -> COL 0x140bf4338 TD 0x140ce2cb0 ".?AUc_application_state_menu@@" slot0 0x14089a560
   - Sweep offsets (95 unique lea(%rdi)), descending execution order
     preserved in e170_verify_out.txt; 40 mm_material stamps before the
     ssao 89a1b0(self+0x1598) call, 45 after the eh-vec leg, plus
     [self+0x28e0/2898/2850/2808] drawable-geometry stamps and
     [self+0x1488] mm_material stamp after 95c928(self+0x14e0,0x10,5,17b520).
   - 89a6e0 str-clear leg shape (menu +0xbdbf0 group): fields
     {buf@+0x58,cap@+0x60},{buf@+0x40,cap@+0x48}, vec@+0x20 via
     8d6f20(,0), {buf@+0x10,cap@+0x18},{buf@+0x0,cap@+0x8} -- four
     str16-ish pairs + one vector-resize-clear. */
/* E s171 addendum (append verbatim to TYPES-E.h; no struct minted).
   Tile-editor material subobject ctor/dtor pair (extends s168/s170):
   - Ctor 897cd0 (760B, tile+0xb6e88, sole caller H ctor 897a20 @897bec)
     stamps derived vts over mm_material transient 0x140b86410:
     +0x08 c_material_depth (COL 0x140bf08e8 TD @0x140cd0200 slot0 89a0b0),
     +0x30 depth again, +0x58 c_material_downsample_depth (COL 0x140be5890
     TD @0x140ccfa58 slot0 1d7b80), +0x98 c_material_opaque (COL 0x140be41c8
     TD @0x140cdde98 slot0 89a0e0), +0x130 tonemap via H ctor 897fd0
     (eh-vec at sub+0x58 => +0x188 inside subobject), +0x240 ssao
     (COL 0x140be9a98 TD @0x140cd4b20 slot0 89a230, size 0xc0, zeroed
     +0x10..+0x50), +0x300/+0x330 c_material_ssao_blur (COL 0x140be9c60
     TD @0x140cd2bf8 slot0 89a270), +0x360 c_material_fxaa (COL
     0x140bc4480 TD @0x140ccc870 slot0 1d7be0), +0x398 c_material_light
     (COL 0x140bcdbf8 TD @0x140ce0aa0 slot0 89a2a0), +0x4e0
     c_material_light_omni (COL 0x140bf16c0 TD @0x140cca308 slot0 89a2d0),
     +0x580 c_material_light_tube (COL 0x140bd4618 TD @0x140ccd098
     slot0 89a300), +0x5f0 c_material_water (COL 0x140be4d18 TD
     @0x140cdfde8 slot0 89a330), +0x710 c_material_tile_heightmap_pass
     (COL 0x140bd0598 TD @0x140ce28b0 slot0 89a270), +0x740
     c_material_tile_land_pass (COL 0x140bcfde8 TD @0x140cde968
     slot0 89a270), +0x770 mm_material_basic (COL 0x140bdd7c8 TD
     @0x140cd7690 slot0 1d7b80), +0x7f0 drawable-geometry-quad stamp
     sequence: 0x140b8e530 mm_drawable_geometry<mm_vf_pos_uv> (COL
     0x140be8a78 TD @0x140cdc098 slot0 8dd7a0) then 0x140af8828
     mm_drawable_geometry_quad<mm_vf_pos_uv> (COL 0x140bddad0 TD
     @0x140cd5bb0 slot0 89a360) -- final vt (verbatim double stamp).
   - Ortho camera subobject sub+0x838: ctor 194310 (H) then vt overwrite
     0x140b95578 mm_camera_orthographic (COL 0x140be1d38 TD @0x140ce12e8
     slots 194e00/195360) + floats {-1,+1,-1,+1} @cam+0x278..0x284.
   - eh-vec arrays (stride 8): sub+0xae0 count 0x4c, sub+0xd40 count
     0x51; elem ctor 0x1408d4a90 (zero qword), elem dtor 0x1408d4a80
     (jmp 8ec660 holder-release edx=0). Holders zeroed @+0xac0/ac8/
     ad0/ad8 (qwords) + @+0xfc8; [sub+0xfd0]=-1, byte[sub+0xfd8]=1.
   - 8b0ba0 ring {buf@+0,cap@+8,off@+0xc,count@+0x10} stride-8 heap-ptrs:
     per-elem [elem+8] guarded-free + [elem+0x10]=0 + sized-free 0x20;
     second cap-leg @8b0c1f unreachable (cap just zeroed @8b0c12).
     Sibling 8d4aa0: same ring, embedded-holder elems via 8ec660(&elem,0). */

/* E s172 addendum (append verbatim to TYPES-E.h; no struct minted).
   Embedded-holder ring-clear family (extends s171):
   - Ring 8d4aa0 {buf@+0, cap@+8, off@+0xc, count@+0x10} stride-8
     EMBEDDED holders: per-elem lea(&buf[slot]) -> 8ec660(&elem,0).
     Tail leg1 (cap!=0): 9b6ac0(buf) + zero buf/cap/count; else leg
     [ring+0xc]=0 only. Release callee 8ec660 (rcx=&holder-field,
     rdx=new holder) -- holder-swap shape: [slot]==new -> ret;
     old holder dec [holder+8]; at zero: destroy payload ([holder]
     needs [payload+0x48] free, [payload+0x8] free, [payload+0x10]
     zero-guard, sized-free 0x58) + sized-free holder 0x10; null slot;
     if new!=0 store + inc [new+8]. Called with rdx=0 -> release-only.
   - Elem stubs: 8d4a90 zero-qword (ctor); 8d4a80 xor edx,edx jmp
     8ec660 (dtor). 89b1f0 guarded pair-clear: [obj+0x60] cap-gated
     free via [obj+0x68]; [obj+0x48] cap-gated via [obj+0x50];
     [obj+0x54]/[obj+0x58] zeroed in both legs. */

/* E s173 addendum (append verbatim to TYPES-E.h; no struct minted).
   Embedded ptr-field ring-clears (sibling of s172 8d4aa0):
   - Ring {buf@+0,cap@+8,off@+0xc,count@+0x10}; 8d4b30 stride 0x40
     elems: guarded 9b6ac0 frees at +0x30/+0x20/+0x10/+0x00 with
     zeros at +0x38/+0x28/+0x18/+0x08. 8d4c00 stride 0x30 elems:
     frees at +0x20/+0x10/+0x00, zeros +0x28/+0x18/+0x08. Tail:
     cap!=0 -> 9b6ac0(buf)+zero buf/cap/count; else [ring+0xc]=0.
   - Singleton headers: +0xff48 (48B ring), +0xff60 (64B ring),
     gap 0x18; globals @0x140d1a848 / @0x140d1a860, gap 0x18; both
     cleared back-to-back in global-init 0x140a95c50.
   - Stride-9 helper 8d4b20 (NO-.pdata): buf+idx*0x48; thunks
     8d4bf0 -> 8d4b30, 8d4cb0 -> 8d4c00 (15B frame-adjust). */

/* E s174 addendum (append verbatim to TYPES-E.h; no struct minted).
   Ring-run continuation right of s173 (8d4cd0 C/F -> 8d5020):
   - 8d4d60: single open-ptr slot {ptr@+0}; sized-free 0x18 via
     95c65c + null store. E9-only reachability (120 NO-.pdata).
   - 8d4eb0: ring {buf@+0,cap@+8,off@+0xc,count@+0x10} stride 0x20
     elems; per-elem unconditional 8edb20(elem) str16 clear; tail
     9b6ac0(buf)+zero (else [ring+0xc]=0). CONTIGUOUS with C 8d4f30
     (stride 0x30) -- no int3 between 8d4f30-end(=8d4eb0-end=start).
   - 8d4fd0..8d501b (69B, 3 .pdata rows, NO row): atomic refcount
     release on [rcx+8]: lock xadd -1 @+8; ==1 -> vcall slot0;
     lock xadd -1 @+0xc; ==1 -> vcall slot1.
   - 8d5020: PLAIN array {begin@+0,end@+8,cap@+0x10} 8B ptr elems
     (no modulo); per-elem 9638e0 destroy; MSVC sized-free dance
     (0x1000 threshold, +0x27 round, header check 0x1f, fail ->
     9b74e0); edx=byte-size into 95c65c (small leg carries unadjusted
     size verbatim). Sole caller 94a8c0 rcx=outer+0x10+0x48.
   - 8d5140: ring stride 0x20 push+init: grow-if-full max(2cap,32)
     via 8e13a0; slot=(off-1+newcount)/cap; init [elem]=10 tag,
     zeros +8/+0x10 qwords, 17b550 at +8, byte 0 @+0x18; ret elem.
     Callers G 1ec260/1ee360 (type-10 binding temp rings). */


/* E s175 addendum (append verbatim to TYPES-E.h; no struct minted).
   Ring-run continuation right of s174 (8d51c0..8d599a):
   - 8d51c0 / 8d5340: PLAIN arrays {buf@+0,cap@+8} stride 0x20 (no
     off/count); set-capacity: free [elem+8] per elem + [elem+0x10]=0,
     free buf, store new cap, zeroed-alloc newcap*32 via 9b6adc
     (edx=0x10 align), init each elem: tag dword (10 @8d51c0 / 8 @8d5340),
     [elem+8]=0/[elem+0x10]=0, 17b550 at +8, zero @+0x18 (byte @8d51c0 /
     dword @8d5340). Early-out if cap==newcap. Singleton globals:
     8d51c0 -> 0x140d07978 (buf) / 0x140d07980 (cap) / 0x140d07988 (off?);
     8d5340 -> 0x140cff640 / 0x140cff648 / 0x140cff650. Both init'd to
     cap 0x20 at their init sites (1ec1a0 / 1e8060) with atexit clears
     (0xa95bd0 / 0xa95b90, edx=0). Gap between global pairs = 0x8338.
   - 8d52c0: ring {buf@+0,cap@+8,off@+0xc,count@+0x10} stride 0x20
     push+init, tag 8 (twin of s174 8d5140 tag 10; +0x18 zero is DWORD
     here). Grow max(2cap,32) via 8e13a0; slot=(off-1+newcount)/cap.
   - 8d5680: ring stride 0x40 elems; cap-gated pairs ([+0x30],[+0x38]),
     ([+0x20],[+0x28]), ([+0x10],[+0x18]) ptr+cap gated, plus ptr-gated
     ([elem],[elem+8]). Tail: cap!=0 -> free buf + zero; else
     [ring+0xc]=0. Thunk 8d5760 forwards.
   - 8d5770: ring stride 0x28 elems (slot*5*8); cap-gated pair
     ([+0x18],[+0x20]) + ptr-gated pair ([+0x8],[+0x10]). Same tail.
   - 8d5820: CCallbackImpl<12> (TD ".?AV?$CCallbackImpl@$0M@@@" @
     0x140cd0188, COL 0x140bda4d8) scalar-deleting dtor: stamps own vt
     0x140b0a890, if ([this+8]&1) calls import slot *[0x140a97bc0]
     (this). Contiguous with C 8d5840 (no int3 pad).
   - Thunks 8d52a0/8d5420/8d5760 (15-17B frame-adjust, edx=0 where
     applicable) and split frag 8d599a (interior of C 8d5970) -- no rows. */

/* E s177 addendum (append verbatim to TYPES-E.h; no struct minted).
   .pdata run right of s176 (8d6ae0..8d6f00):
   - 8d6ae0: holder wrapper: rcx=holder, payload=[holder]; calls
     95e8f4(payload): subl $1,[payload+0x4c]; zero -> [payload+0x48]=-1
     + import *[0x140a97c10]([payload+8]->[+0x18]). Refcount @+0x4c.
   - 8d6b00/8d6c40: holder str16-ptr field @+0x38 (struct field, NOT
     a vector): 8d6b00 direct transfer (dst zeroed first, old value
     discarded w/o cleanup; self-embedded leg via vt slot1(+8) clone
     + vt slot4(+0x20) release with dl=(ptr!=src)); 8d6c40 stack-temp
     clone via vt slot0 (call *[vt](payload,&temp)), temp passed to
     8f16f0 (symmetric +0x38 swap), release via vt slot4 dl=(ptr!=&temp).
     Call sites: memberwise copy-assign fields at +0x250 (1c8810) /
     +0xa0 (9325d0); local holder @rbp vt 0x140b17780 (1ca050).
   - 8d6b80: plain vector {buf@+0,end@+0x10} 24B elems (str16-shaped:
     {ptr@+0,len@+0x10,cap@+0x18} per elem -- cf. 172fb0 assign);
     MSVC sized-free dance (size*8 bytes; >=0x1000 -> header check
     [rcx-8] <=0x1f else 9b74e0 abort). NO per-elem destroy.
   - 8d6c10: holder {payload@+0} sized-delete 0x128: dtor 1c40f0(payload)
     (inits vtables 0x140ae79a0/0x140a99808/0x140a99918 at +0xc0 members)
     then 95c65c(payload,0x128).
   - 8d6cd0: vector {buf@+0,end@+0x10} first-elem copy into out str16;
     gate byte [vec+0x10] (0 -> copy 16B from [vec], else zero temp --
     caller passes &elem(buf+0x18) when count>1 else &vec, so the gate
     reads elem+0x10 in that leg). out reset to empty str16 (cap 0xf).
   - 8d6d60/8d6d90: map-elem clear wrappers: root r8=[[holder]+8];
     9323e0 (0xc0) / 932130 (0x60) recursive tree clear (sentinel byte
     @node+0x19; 932130 also clears node+0x20 str16 via 172de0 and
     sized-frees node 0x60); then 95c65c(payload,size).
   - 8d6dc0 (96B, 3 rows): map-elem transfer-assign: self-guard; clear
     dst payload tree (932130), reset dst node self-links
     ([+0]=[+8]=[+0x10]=node), [dst+8]=0, splice via 932080(dst,src,
     flag=[dst+0x10] byte). Call sites: memberwise assign fields
     +0x40 (1c8810) / +0x48 (9325d0), bracketed by 172fb0 str16 lanes.
   - 8d6e20 (224B, 5 rows): header-map find: tree at [holder], sentinel
     byte @node+0x19, key str16 @node+0x20; two str16 case-insensitive
     searches via 1c3e30 (toupper fold 9b0de4): search1 (keyA=r8) walks
     left/right children ([node+0]/[node+0x10]) tracking last-visited;
     search2 (keyB -- r9 UNUSED in body, rbp=keyA compared again);
     result pair {first(r14), ordinal(rdi)} written to out
     ([out]=r14,[out+8]=rdi), rax=out. Callers: fn 8f5fb0 with keys
     "Transfer-Encoding" @0x140b8c000 / "Content-Length" @0x140b86498.
   - Gap helpers (NO-.pdata, no rows): 8d6c00 jmp 1712b0; 8d6d40 jmp
     8d6b80; 8d6d50 jmp 8ec8e0; 8d6f00 jmp 8ec940; 8d6f10 [rcx]+(edx<<4).
   - Tail next entries (verify s177): 8d6f20 26B unw 0x140bfde3c +
     frag 8d6f3a 5B + 8d6f3f 79B + 8d6f8e 88B + 8d6fe6 11B (split-frame
     shape -- next session candidate if wanted). */

/* E s178 addendum (append verbatim to TYPES-E.h; no struct minted).
   .pdata run right of s177 (8d6f20..8d7770):
   - 8d6f20 A/I (209B/5 rows, sighting-only): inline 0x10-stride
     str16 vector {buf@+0,cap@+8} resize-clear: if cap!=new free
     each elem buf (9b6ac0) + zero len ([elem+8]=0), free buf,
     cap=new, 9b6adc(new<<4,0x10), zero-init + 17b550(elem).
     8d7000 (E): 8d6f20(vec,0) full-clear wrapper.
   - 8d7030 (E): scalar-deleting dtor, vt 0x140b839a8 stamp
     ([rcx]=vt); testb $1,[rcx+8] -> import *[0x140a97bc0](self).
     vt slots: slot0=89d210, slot1=9a09cc, slot2=8d7020
     (NO-.pdata `mov eax,0xa0c; ret`), slot3=1c3610 (dtor body).
   - 8d7050 (E): ring24 {buf@+0,cap@+8,off@+0xc,count@+0x10}
     stride-0x18 erase-by-swap: elem=buf+slot*24
     (lea (r,r,2)*8); swap-with-last unless idx==count-1;
     then count--; shrink-to-half via 8e1930 when
     newcount<cap/2 && cap>0x20; count==0 -> free buf + zero.
     Caller fn 4800f0: comiss squared-dist gate, stack ring.
   - 8d7120 (E): ring24 push-back: if count==cap grow
     max(2cap,32) via 8e1930; slot=(off+count)%cap (div %r8d);
     zero 3 qwords [elem]/[+8]/[+0x10]; ret elem. Callers fn
     85f6a0 (rcx=&field-ring @+0x38/+0x50; elem -> 175e60 init).
   - stream control block (8d7190/8d7280/8d74b0 + gap peek/unget,
     vt 0x140b604e8): fields (verbatim offsets): +0x18 base-ptr-
     holder ([[+0x18]] = base), +0x20 prev-ptr-holder, +0x38
     cursor-holder ([[+0x38]] = cursor), +0x40 end-holder
     ([[+0x40]] = write/end ptr), +0x50 remaining-holder (int32
     [[+0x50]]), +0x58 avail-holder (int32 [[+0x58]]), +0x68 end
     (direct qword), +0x70 flags (bit0=1 heap-owned, bit1=2
     no-end/readonly-ish, bit2=4). vt slots: slot0=8d74b0
     put-byte, slot1=8d7450 unget (NO-.pdata), slot2=8fcf0,
     slot3=8d73e0 peek (NO-.pdata), slots4-6=172120/172070/
     171fc0, slot7=8d7280 seek-rel, slot8=8d7190 seek-rel-end,
     slot9=cb690, slot10=8fcf0, slot11=8fce0.
     8d7190 (237B/3 rows): delta from r8-&pair ([r8+8]+[r8]);
     fail if delta>(end-base) or flag-gated nulls; applies
     cursor/end/avail writes by r9b bits; out {delta|-1,0,0}.
     8d7280 (339B): mode switch (r9d): 0=zero, 1=flag-anchored
     (flags&3 from STACK arg cl; &3==3 -> fail), 2=avail;
     >=3 -> fail; same apply writes; out {r8|-1,0,0}.
     8d74b0 (444B/3 rows): put-byte: fast path avail--/write/
     end++; grow path newcap (0x20 / 2x / 0x7fffffff cap),
     173aa0 alloc + 9a1120 memcpy-copy, old-buf sized-free
     gated by flag bit0, then flag bit0 unioned in.
   - 8d7670 C / 8d7770 C/I (endorsed-inside only): C
     ui_string_member_destruct_and_clear (vt stamps
     0x140b604d0/0x140a99818) / C crt_module_subobjects_init_head
     (vt stamps 0x140ba1e60/0x140a99808/0x140a99918, callees
     173540/173440). E rows stand elsewhere; no E rows here.
   - Gap helpers (NO-.pdata, no rows): 8d7020 (vt-slot2 size
     thunk), 8d73e0 (vt slot3 peek-byte), 8d7450 (vt slot1
     unget-byte). */

/* E s179 addendum (append verbatim to TYPES-E.h; no struct minted).
   .pdata run right of s178 (8d7860..8d80b0):
   - 8d7860 C (143B, sighting-only): ui_texture_slot_create_
     and_register: 95ca68(0x40) + 1af930(edx=r8d,r8=0x18),
     [slot]=0x140b0bf98, [slot+8]++, 1ad130(reg+0x120,slot),
     [holder+8]=slot, [holder+0x10]=1b2c60(reg,r9d).
   - 8d7a30 J (126B/3 rows, sighting-only): glyph-array setcap:
     if [arr+8]==count ret; else free [arr] (9b6ac0), [arr+8]=
     count, alloc count<<5 via 9b6adc(count,0x10), zero-fill
     32B records (4 stores/elem). Head row 23B + frags
     8d7a47 (92B) + 8d7aa3 (11B epilogue).
   - 8d7ab0 (E): sorted int32 ring {buf@+0,cap@+8,off@+0xc,
     count@+0x10} stride-4: binary search (lo/hi unsigned,
     slot=(off+mid)%cap div) -> exists je exits; else append
     at (off-1+newcount)%cap then bubble-up swaps (unsigned
     cmp, div slot math). Grow max(2cap,32) via 8e7fa0.
     Sole caller fn 20eee0 @20ef83 (key from UTF8-decode path).
   - 8d7c20 C (272B/3 rows, sighting-only): sorted int-pair
     ring stride-8 {key@+0,value@+4} insert: grow via 8e2260,
     append + bubble-up on key. Head 112B + frags 8d7c90
     (142B) + 8d7d1e (18B epilogue).
   - 8d7d30 K (266B, sighting-only): stride-0x80 setcap:
     shrink frees per-elem +0x10/+0x20 ptrs (9b6ac0) + buf;
     grow alloc count<<7 align 0x10 (9b6adc), zero-init legs
     + 17b550 on +0x10/+0x20 str16s, fields +0x30..+0x68.
   - 8d7e40 (E): 8d7d30(arr,0) full-clear wrapper (17B).
   - 8d7e60 (E): intrusive list {head@+0,tail@+8,count@+0x10},
     nodes {next?@+0x10,prev?@+0x18,owner@+0x20}: if count==0
     ret 0; head-node vt slot1 call (*8([[node]])), unlink
     head (prev/next fixups + head/tail advance), zero node
     +0x10/+0x18/+0x20, count--, 1ad130(list+0x18,0); ret 1.
     rdx probe arg UNUSED in body (verbatim). Caller fn
     8e08d0: 100ms-gated drain of 7 field-lists.
   - 8d7ef0 H/K (448B/7 rows, sighting-only): refcount dec
     [node+8] -> nonzero ret; else binary-search + shift-
     erase in sorted ptr ring at group+0x48 (buckets/cap/
     start/count @+0x48/+0x50/+0x54/+0x58, div slot math,
     shrink via 8e2260); then by [node+0x20]: == group+0x18
     -> unlink done-list + append unload list group+0x30
     (1ad130 @8d8082 tail-jmp); else == group+0x00 ->
     1ad1a0(group,node) @8d8092. CONFLICTS H/K stands.
   - Gap helpers (NO-.pdata, no rows): 8d78f0/8d7900 vt-stamp
     thunks (E9 x30/x28); 8d7910 fill loop (E8 x1); 8d7940/
     8d79b0 quad-vertex writers stride-0x18 (E8 x1 each,
     fn 6bcxxx callers -- mesh lane owns). */

/* --- 2026-12-10 session 180 addendum: .pdata run 8d80b0..8d8b90 ---
   pw_e180_holder_28: { void* inner @+0x00; /* +0x10 ring98-of-ptrs
     reached via payload+0x10 in 8d8730/8da7d0; payload size 0x28 */ };
   pw_e180_array58: { void* buf @+0x00; int32_t cap_count @+0x08; };
     elem stride 0x58: { void* f00 @+0x00; int32_t f08 @+0x08;
     /* str16 */ void* str16_buf @+0x10; void* f18 @+0x18;
     void* f20 @+0x20; int32_t f28 @+0x28; void* f30 @+0x30;
     void* f38 @+0x38; void* f40 @+0x40; void* f48 @+0x48;
     int32_t f50 @+0x50; } -- 8d87b0; J 8d8970 handles child
     array64 elems at (elem+0x00?) per body -- layout split verbatim in row.
   pw_e180_ring98: { void* buf @+0x00; int32_t cap @+0x08;
     int32_t off @+0x0c; int32_t count @+0x10; }; elem stride 0x98,
     elem[+0x00] ptr freed raw (9b6ac0), elem[+0x08] zeroed in-leg.
   pw_e180_ring_ptr: { void* buf @+0x00; int32_t cap @+0x08;
     int32_t off @+0x0c; int32_t count @+0x10; }; elem = void* (8B),
     per-elem release via 8eca40(slot,0).
   GL bodies (8d80b0/8d81e0/8d8310/8d83f0/8d8520/8d8600, H/I lane):
     this+0x0c refcount-addend, this+0x28 uploaded-count,
     this+0x2c gl-name, this+0x30 data-ptr, this+0x38 count,
     this+0x3c stride -- targets 0x8a11/0x8893/0x8892 verbatim. */

/* --- 2026-12-10 session 181 addendum: .pdata run 8d8b90..8d946d ---
   pw_e181_audio_holder_cell: { void* payload @+0x00; int32_t refcount @+0x08; };
     16B holder cell -- 8d8c30 allocs {chan,0} @95ca68 @8d8c4f-5c;
     8ecb20 inc/dec [cell+8] @ecb3f/9d; 8d9470 releases pointee
     (size 0x14 @8d94c9) + cell 0x10 @8d94d6 when count hits 0.
   pw_e181_chan58: payload 0x58B (alDelete? no -- stream chan):
     +0x00 ring-vec (8d8e40 destroys elems stride 0x10, calls
     8d9470(elem+8)); +0x20 sub-struct destroyed via 8d4d90 in
     8d8b90/8d8c30/8d8cf0/ecb20 release legs; +0x3c kind dword
     (5 @1ab67f); +0x50 dword=1 @1ab658. D lane owns full layout.
   pw_e181_ptr_ring: { void* buf @+0x00; int32_t cap @+0x08;
     int32_t off @+0x0c; int32_t count @+0x10; }; 8B ptr elems --
     I 8d8d70 per-elem 8d9470 + free 8B; E 8d8e00 double-clears
     (second buf-free leg dead post-call, verbatim).
   pw_e181_hist_vec: { void* buf @+0x00; int32_t f08 @+0x08;
     int32_t count @+0x10; }; stride-0x10 elems, per-elem release
     at elem+8 (8d8e40 @8e81) -- D layout nicknamed "history_vec". */

/* --- 2026-12-10 session 182 addendum: .pdata run 8d9470..8da254 ---
   pw_e182_ptr_ring: { void* buf @+0x00; int32_t cap @+0x08;
     int32_t off @+0x0c; int32_t count @+0x10; }; 8B ptr elems --
     remove-by-value family (8d95c0/8d97c0/8d9940: div-probe scan,
     [elem+0x18] slot0-release + 19e5a0, sized-free elem, swap-
     remove, shrink via 8e2260 when count<cap>>1 && cap>0x20);
     clear wrappers (8d9740/8d9780/8d9cd0/8d9e60: callee first-leg
     + guarded buf-free; 8d9e60 second leg dead post-call);
     8d9d10 double-free-tail variant leaving count stale.
   pw_e182_elem128 / pw_e182_elem120 / pw_e182_elem58: elems freed
     sized 0x128 @8d968d / 0x120 @8d988d / 0x58 @8d9a0d (95c65c);
     +0x18 subshape ptr (slot0-release edx=1, zeroed on remove);
     0x58 elem also +0x10 ptr freed (9b6ac0) + +0x1c zeroed by
     8d9d10 loop @8d9d51-61. Owner lanes (fn 1a08f0/1a2a40, F)
     name the elem classes.
   pw_e182_subshape2e0: 0x2e0B node alloc'd in 8d9ac0 via import
     slot *[0x140cc36d8] (ecx=0x2e0,edx=0x10) @8d9b71: vtpack-A
     0x140ae6910 @+0x00 -> vtpack-B 0x140ae6b50 @+0x00; +0x08=3,
     +0x0c=-1, +0x10=-1(q), +0x18=0x7fefffffffffffff, +0x20 word=1,
     +0x24=-1, +0x28/+0x30 = [elem/[elem+8]+0xb8], +0x38=0,
     +0x40=0.05 (0x3fa99999a0000000), +0x48=0, +0x50.. 3x 0xb0
     subobjs ret-this-init'd (0cb690), +0x260..0x290 = copied 48B
     block from [elem+0x20..0x50], +0x2a0=0, +0x2b8 byte=0,
     +0x2c0=0.3, +0x2c8=1.0, +0x2d0=0. Stored [elem+0x18] (old
     slot0-released @8d9c98-a0); applied via *[arg2+0x68] @8d9cb4.
   pw_e182_vec148: { void* buf @+0x00; void* end @+0x08;
     void* capend @+0x10; }; contiguous 0x148-stride elems,
     per-elem slot0 vcall edx=0 (8d9500 @8d9538), byte-size via
     magic-mult 0x63e7063e7063e707 @8d9550 + 0x1000-threshold
     sized-free dance (header [buf-8], abort 9b74e0 if align>0x1f). */

/* --- 2026-12-10 session 183 addendum: .pdata run 8da260..8da7c8 ---
   pw_e183_holder_cell16: { void* payload @+0x00; int32_t refcount @+0x08; };
     16B refcounted cell -- plain dec [cell+8] (NO lock) on release
     (8da300 @8da311 / 8da360 @8da371); zero -> sized-free payload
     (4B @8da32f / 0xcB @8da38f, 95c65c) + sized-free cell 0x10
     (@8da33c/@8da39c) + [holder]=0. Cf. s181 holder cell {payload,refcount}.
   pw_e183_holder_obj: holder { void* obj @+0x00; }; obj sizes 0x128/0x120/0x58
     (8da3c0 @8da405 / 8da430 @8da475 / 8da4a0 @8da4e5 sized-frees);
     +0x18 subshape ptr slot0-released edx=1 then zeroed x2 verbatim
     (@8da3eb/ed + @8da3f5). Ctx fn 1a9040-family wraps at lea+8.
   pw_e183_arr0c / arr20 / arr48: { void* buf @+0x00; int32_t cap @+0x08; };
     contiguous elems stride 0xC {q@+0,d@+8} (8da750), 0x20 {p@+0,d@+8,
     p@+0x10,d@+0x18} (8da630, per-elem [+0x10]/[+0] child frees on
     shrink @8da67d/69e), 0x48 9-qword slots @+0..+0x40 (8da540 -- 9th
     slot @+0x40 overlaps next elem +0x00 verbatim).
   pw_e183_obj70: 0xb0 obj (8da260 sized-free @8da2c4): +0x70 subslot {
     +0x10 ptr (import-slot leg @8da2a6 when [+0x18]!=0), +0x18 byte flag=1
     @8da2b0 }; +0x04 dword zeroed @8da2b8. Owner lane (fn 1a2a40/1a36a0)
     names the obj. */

/* --- 2026-12-10 session 184 addendum: .pdata run 8da7d0..8db94b ---
   pw_e184_ptr_ring16: { void* buf @+0x00; int32_t cap @+0x08;
     int32_t off @+0x0c; int32_t count @+0x10; }; 8B ptr elems --
     K 8da7d0 per-elem [w+8]-gated [w] free + 0x10 sized-free;
     E 8da870 double-clear wrapper (second buf-free leg dead).
   pw_e184_ring18: same header, stride-0x18 elems {void* buf @+0x00;
     int32_t len @+0x08; ... @+0x10}; E 8db2f0 clear (len-gated
     [elem] free + zero inside leg only; off zeroed only when
     cap==0, count left stale on that leg verbatim).
   pw_e184_ring16: same header, stride-0x10 elems {void* buf @+0x00;
     int32_t len @+0x08}; A/I/J 8db390 bulk clear (sighting-only);
     E 8db850 erase-at (shift-remove movups 16B, count--, shrink
     via 8e14a0 when count<cap>>1 && cap>0x20; count==0 frees buf
     and zeroes buf/cap only, off unwritten verbatim).
   pw_e184_holder_cell358 / cell188: 0x10B refcounted cell
     {void* payload @+0x00; int32_t refcount @+0x08}; plain dec
     [cell+8] (NO lock) on release (E 8dad90 @8dadaa / 8daf50
     @8daf6a); zero -> payload dtor (18e1a0 client / 18e320 host)
     + sized-free payload (0x358 client @8dadd8 / 0x188 host
     @8daf98) + sized-free cell 0x10. A/I assign twins sighted.
   pw_e184_holder20 / holder28 / holder30: holder {void* obj @+0x00};
     obj 0x20B child {buf@+0x08,len@+0x10} (E 8db4a0 free-only /
     8db690 assign-replace), 0x28B child {buf@+0x10,len@+0x18}
     (E 8db720 free-only), 0x30B child {buf@+0x18,len@+0x20}
     (E 8db430 free-only); child free 9b6ac0 gated by len!=0,
     zeroed inside len leg only; then sized-free obj.
   pw_e184_strvec_list: {void* head @+0x00; void* buf @+0x08;
     int64_t count @+0x10; void* tail @+0x18; int64_t len @+0x20};
     8B string-ptr elems, linked-unlink count dance (E 8daaf0:
     [vec+0x20]-- per node @8dab10-1e, backwards per-elem 0x10
     sized-free @8dab45, >=0x1000 aligned-BUF free @8dab69-81
     abort 9b74e0 @8dabad, outer [+0x00] 0x10 tail-free @8daba8).
   pw_e184_strvec32: {void* buf @+0x00; void* end @+0x08;
     void* capend @+0x10}; contiguous 0x20-stride elems, per-elem
     172de0 dtor @8dabe6, aligned buf-free dance @8dabf7-dc26. */

/* --- 2026-12-10 session 185 addendum: .pdata run 8db9c0..8dd1a0 ---
   pw_e185_wstr: { void* buf @+0x00; int64_t len @+0x10;
     int64_t cap @+0x18; }; MSVC wide SSO (inline if cap<8) --
     8dc9f0 push_back / 8dcc00 move / 8dcc50 cstr-assign /
     8dcf10 count-fill / 8dc790 basename-len (trimset {'/'}
     @0x140b92fc0, result = index after last '/').
   pw_e185_nstr: { char* buf @+0x00; }; narrow holder -- only
     buf field touched by 8dc6a0 assign (len walk + malloc).
   pw_e185_codecvt_vt: vt 0x140b105c0 slots 6=8dbd80 do_in (A),
     7=8dbbb0 do_out (A), 9=8dbad0 do_length (E s185 driver:
     loops do_in, eax==3 partial-consume min(rem,avail) leg,
     clamp consumed to 0x7fffffff signed).
   pw_e185_holder_preview: { vt* @+0x00 (0x140b0fb80 slot0=
     8deb30); void* inner @+0x18 (vt-slot2 getter); str16 @+0x20;
     wstr-clear subobj @+0x40; } -- 8dbff0 host dtor tail-calls
     inner slot0 edx=1. Wide name @0x140b0fb08 =
     "workshop_preview.png".
   pw_e185_facet_stream: { void* delegate @+0x48 (singl.test);
     void* alt @+0x50; byte flag @+0x58; dword state @+0x10; }
     offsets verbatim from 8dc2e0/8dc4b0 bodies -- vt dispatch
     *0x40 (slot8) vs *0x48 (slot9) on 0x140930460 result.
   pw_e185_app_vt: vt 0x140b98360 -- slot14 @0x140b983d0 =
     8dcfe0 scalar-deleting dtor (size 0x9a58 wraps A 89ce60);
     ASCII data after slot15 @0x140b983f0 is NOT vt. */

/* --- 2026-12-10 session 186 addendum: .pdata run dd1d0..df4f0 ---
   pw_e186_drawable_vts: stamp-only scalar-deleting dtors size 0x48:
     vt 0x140b0c5a0 mm_drawable_geometry<vf_pos_clr_normal> slot0=dd290;
     vt 0x140b8e530 <vf_pos_uv> slot0=dd7a0;
     vt 0x140b0a440 <vf_pos_uv_clr> slot0=de7f0;
     vt 0x140b7ae18 <vf_pos_clr> slot0=de820.  (COL@vt-8 TDs pefile s186.)
     vt 0x140b88988 c_math_blend_value<float> slot0=de5c0 size 0x28
     (distinct entry/vt from D de590 vt 0x140b9fbd8 -- do not merge).
   pw_e186_resource_dtors: deleting dtors size 0x40, multi-stamp:
     first stamps 0x140b6a688 (de850), 0x140b79d40 (de8c0),
     0x140ba7d80 (de780 + de930 -- two entries, same first stamp),
     then restamps 0x140b10b30 -> 0x140b5b2c8; free [self+0x30] gated.
     mm_resource_buffer_type TDs: @$0IKBB / @$0IIJD / @$0IIJC.
   pw_e186_codecvt_stamps: dead0 size 0x40, five stamps in sequence
     0x140b105c0 (codecvt_utf8_utf16 vt) -> 0x140a9a148 -> 0x140a99738
     -> 0x140a98560 -> 0x140a98540 (final); no member teardown.
   pw_e186_strfield3: {void* buf@+0x00; int32_t len@+0x08;
     int64_t spare@+0x0c;}; len-gated free + zero buf/len inside leg,
     spare zeroed unconditionally after leg (dd970 x4 stride 0x18,
     dee00 x8, def80 x6 -- spare offset F+4 relative to len field,
     i.e. absolute F+0xc from field base F). NOTE ee00/def80 differ
     from dd970 only in offsets/count and the missing sized-free tail.
   pw_e186_ctor_floats: ddb60 ctor writes floats 1024.0f@sub+0x60,
     4.0f@sub+0x64, 10.0f@self+0x268, 100.0f@self+0x26c (span 0x270);
     ddd00 ctor 1.0f@self+0x20; gap-b (no-.pdata de2b0) identity-init:
     1.0 doubles @+0/+0x28/+0x50/+0x78/+0x80/+0xa8/+0xd0/+0xf8 and
     1.0f values in the +0x100..+0x17c block (movq/movl mix). */

/* --- 2026-12-10 session 187 addendum: .pdata run df530..e1a3e ---
   pw_e187_numput_array: bare qword array @0x140a99a20 (8 slots, NOT
     RTTI -- preceded by fn ptrs 0x14016a660/0x14016a670 @a99a10/a99a18,
     followed by 0x140bc44e8/0x1408f1900 @a99a60/a99a68):
     slot0=df530(int via 173f50+8eebc0), slot1=df5e0(float *.*Le via
     173f50+8ef110), slot2=df830(float *.*e twin via 8ef110),
     slot3=dfa80(int64 I64u via 8eebc0), slot4=dfbb0(int64 I64d twin),
     slot5=dfce0(fixed lu via 8eebc0), slot6=dfe10(fixed ld twin),
     slot7=dff40(char 0x4000-locale path via 8eeb10). Specs are built
     on-stack byte-by-byte ("%", "+", "#", "*.*[L]e{conv}" /
     "%..I64{suffix}" / "%.*l{suffix}"); emit callees 8eebc0/8ef110/
     8eeb10 unclaimed sighted. ios flags dword @[r9+0x18] bits:
     0x20 '+' sign (cmovne 0x2b), 0x10 '#', bit5 cursor select,
     0x3000 float-code (0x1000/0x2000/0x3000), 0xe00 int-code
     (0x400 'o', 0x800 hex-donut, else 'u'/'d'), 0x4000 locale-gate
     (dff40 sentry path), 0x1c0 pad-code (0x40 == skip pads, dff40).
   pw_e187_ringchunks: compiler chunk .pdata entries following a ring
     head (21B/93B/64B/64B/21B/7B pattern) are fragments of ONE head
     function (heads: e1290 ring40 stride 0x28, e13a0 ring32, e14a0
     ring16 stride 0x10<<4, e1820 ring36 stride 0x24, e1930 ring24
     stride 0x18; all: 9b6adc alloc + 9a1120 memcpy segments + 9b6ac0
     free + head/len stores). Do NOT mint rows for chunks (checker
     rejects); heads owned as noted in PROGRESS-E s187. Tail gap
     e022e..e0250 (34B): two [self]-deref tail-jump helpers
     8e0230->8ec8e0, 8e0240->8d6b80 (no-.pdata, sighting-only). */

/* --- 2026-12-10 session 188 addendum: .pdata run e1a40..e34b9 ---
   pw_e188_tilegrid_ring: ptr-ring {void* buf@+0x00; int32_t cap@+0x08;
     int32_t head@+0x0c; int32_t count@+0x10;} -- slot=(head+i)%cap
     via divl [ring+8]. e2a70 clears 0x68B elems (95c65c edx=0x68);
     J e2b10 (sighting) clears 0xB0B elems + [elem+0x40] child free.
     Both have the double buf-free dance (second free leg verbatim
     dead on cap!=0 path -- cap zeroed by first leg; recorded, no
     bug claimed: 9b6ac0 null-safety not verified here).
   pw_e188_tilegrid_subdiv: quadtree node 0x58B {float bbox[4]@+0x00;
     void* parent@+0x10; void* child[4]@+0x18; ring subhdr@+0x38
     {buf@+0,cap@+8,head@+0xc,count@+0x10} (8B ptr elems); byte
     empty@+0x50;} leaf 0x20B {float bbox[4]@+0x00; void* parent@+0x10;
     void* parent_slot@+0x18;}. Insert: if halfsize>[bounds+0x18]
     split quadrant (bits setbe point<=bounds-min) alloc child 0x58
     (95ca68), else leaf alloc 0x20 + ring append (grow 8e2260
     max(2cap,0x20)) + backlinks. Halfsize halved via 0.5f @0x140bb413c
     (mulss) per level. Twins e2e40/e3180 (729B, 8-byte diff) +
     clears e3120/e3460 (89B, callee-pair diff) -- human settles
     whether distinct tree types or compiler duplicates.
   pw_e188_dropdown_apply: item {void* vtobj@+0x98; void* textobj@+0x88;
     strfield@+0xe8 {buf,len,cap}; int32_t len@+0xf0;} -- vt dispatch
     *0x128 (gate arg dl=(flag@obj+0x81==0), r8b=1) and *0xf0 (r8b=
     0xff/0), selected byte @[elem+0x84] sweep over ring at
     [[item+0x98]+0x90] {cap@+0x60,head@+0x64,count@+0x68,buf@+0x58}. */

/* --- 2026-12-10 session 189 addendum: .pdata run e34c0..e42f0 ---
   pw_e189_tilegrid_subdiv_twins: subdiv-insert wheel now x4
     instantiations, all 729B byte-identical modulo 4 rel32
     displacements (8-byte diffs, pefile s189):
     A e2e40 (s188, wrapper 8afbc0), B e3180 (s188, wrapper 8afc70),
     C e34c0 (s189, wrapper 8afd20 @afdbc), D e3800 (s189,
     wrapper 8afdd0 @afe6c). Node 0x58B / leaf 0x20B layouts and
     ring-append grow (8e2260 max(2cap,0x20), slot div) as in
     pw_e188_tilegrid_subdiv -- do NOT duplicate here. Wrappers
     afbc0/afc70/afd20/afdd0 are byte-twin builds (0.5f half-
     extents @0x140bb413c, clamp vs [tree+0x60]/[tree+0x64],
     stack args @rsp+0x20/0x30/0x34/0x38/0x40/0x48/0x50).
     Human/check-in settles: 4 tree types vs compiler duplicates.
   pw_e189_tilegrid_clears: grid clear 89B x4 instantiations
     (two sub-clears at +0x00/+0x38 + [ring+8]-gated buf free
     9b6ac0 + zero tail; cap==0 leg zeroes [ring+0xc] qword):
     A e3120 callees 8f19e0/8f22c0 (s188),
     B e3460 callees 8f1ad0/8f2370 (s188),
     C e37a0 callees 8f1bc0/8f2410 (s189; E9 x22 NO-.pdata
       dispatch fan-out anomaly vs x2 for A/B/D -- recorded,
       no semantics claimed),
     D e3ae0 callees 8f1cb0/8f24b0 (s189).
     Callee pairs stride an 8f1xxx/8f2xxx ladder (0x10/0xa0
     steps) -- owner-lane naming decides; E rows reference
     callees as sighted legs only.
   pw_e189_ring_resizes: verbatim-cap grow family (head frag
     21B @unw 0x140bfbcd8 + 5 chunks = one logical fn; chunks
     NOT separately owned -- checker rejects chunk rows):
     {void* buf@+0x00; int32_t cap@+0x08; int32_t head@+0x0c;
      int32_t count@+0x10;} -- cmp newcap,cap je ret; newcap==0
     free+zero (head dword untouched on zero leg); else
     9b6adc alloc newcap*stride (edx=0x10 align), wrap memcpy
     1-or-2 segments (9a1120), head=0, free old (9b6ac0),
     cap=newcap. Strides: e3b40 64B shl6 (B/J rows),
     e3c40 20B lea5<<2 (B/I/J hf-dirty rows), e3d50 112B imul
     0x70 (C ui row), e3e50 952B imul 0x3b8 (J row), e3f60 60B
     imul 0x3c (B/I/J rows, CONFLICTS thread-suffix stands),
     e4060 152B imul 0x98 (UNOWNED head -- timed-section/
     mineral-rock ring grower @1ac82a/8bb7f6; owner lane
     decides), e4170 216B imul 0xd8 (B/I/J rows, CONFLICTS
     stands), e4280 88B imul 0x58 (UNOWNED head -- vehicle-
     cell/water-edge grower @47388a/5efc43; E-adjacent, B/E
     decides; logical fn 247B to e4377 CUT mid-chain by
     s189 window end -- remainder chains e4380+ unread).
     No pow2 forcing in any grower (mask safety is a caller
     property -- B hf-join basis concur). */

/* --- 2026-12-10 session 190 addendum: .pdata run e4380..e4bef ---
   pw_e190_ring_resizes_b: verbatim-cap grow family continued
     (head frag 21B @unw 0x140bfbcd8 + 5 chunks = one logical fn;
     chunks NOT separately owned -- checker rejects chunk rows):
     {void* buf@+0x00; int32_t cap@+0x08; int32_t head@+0x0c;
      int32_t count@+0x10;} -- cmp newcap,cap je ret; newcap==0
     free+zero (head dword untouched on zero leg); else
     9b6adc alloc newcap*stride (edx=0x10 align), wrap memcpy
     1-or-2 segments (9a1120), head=0, free old (9b6ac0),
     cap=newcap. Strides: e4380 144B lea9<<4 (J row), e4490
     224B imul 0xe0 (B/I/J rows, CONFLICTS thread-suffix
     stands), e45a0 200B imul 0xc8 (B/I/J rows, CONFLICTS
     stands), e46b0 176B imul 0xb0 (UNOWNED head -- reserve
     x3 @670656/6706ab/670700 + ring-push 8b0570 identity-
     init @8b05b5; owner lane decides), e47c0 280B imul 0x118
     (UNOWNED -- reserve x3 + ring-push 8b0660 @8b06a5, init
     8b0700), e48d0 248B imul 0xf8 (UNOWNED -- reserve x3 +
     ring-push 8b08d0 ring_push_f8_init_visibility1 @8b0915;
     H row at pusher only), e49e0 240B imul 0xf0 (UNOWNED --
     reserve @670205 + push 671dc0 ring@ctx+0x180 imul 0xf0
     @671e3b), e4af0 256B shl8 (UNOWNED -- reserve x2 +
     scene-dispatch 3384f0 @33856a loop + 3fcbc0 x4 ring@
     ctx+0x340 + push 6714d0; E-adjacent caller, grower
     generic shape; B/H/J decides).
     No pow2 forcing in any grower (mask safety is a caller
     property -- B hf-join basis concur). Unowned-head mint
     candidates recorded in NOTE s190 (176/280/248/240/256)
     with NO E rows minted -- render-submit family, owner
     lane (H/B/J) decides, cf. s189 e4060/e4280. */

/* --- 2026-12-10 session 191 addendum: .pdata run e4bf0..e59cf ---
   pw_e191_ring_clears: six more verbatim-cap ring-resize chains
     (head frag 21B @unw 0x140bfbcd8 + 5 chunks = one logical fn;
     chunks NOT separately owned -- checker rejects chunk rows)
     + H sort pair (e4e10 worker / e4f10 recursive) + C remove pair
     (e54a0 remove_at 48B-elem / e55e0 remove_range; shared unw
     0x140ca6018 e4f10/e55e0, 1-byte diff) + FIVE unowned ring
     clears now E-claimed:
     {void* buf@+0x00; int32_t cap@+0x08; int32_t head@+0x0c;
      int32_t count@+0x10;} -- same header as s190 family.
     Strides: e4bf0 136B imul 0x88 (J row), e4d00 232B imul 0xe8
     (B/J rows, CONFLICTS stands), e5060 96B lea3<<5 (B/F/I/J
     rows, CONFLICTS stands), e5170 12B lea3<<2 (B/C/I/J rows,
     CONFLICTS stands), e5280 48B lea3<<4 (B/I/J rows, CONFLICTS
     stands), e58d0 128B shl7 (J row).
     Clear shapes landed s191 (all: for i<count: slot=(head+i)%
     cap via divl; then cap!=0 ? free buf + zero hdr : zero head):
     e5390 ptr-ring sized-free 0x28 unconditional (128B),
     e5410 ptr-ring dtor 5d81a0 + sized-free 0xc0 null-gated
       (SPLIT-CHAIN 12B head + chunks to e549d),
     e5730 ptr-ring dtor ddaa0 null-gated, no sized free (125B),
     e57b0 inline 40B elems, two {ptr@+0x8,len@+0x10,
       ptr@+0x18,len@+0x20} buf pairs freed per elem (152B),
     e5850 inline 72B elems, delegating dtor 5bd1c0 (124B).
     No pow2 forcing in any grower (mask safety is a caller
     property -- B hf-join basis concur). Unowned-head pool now
     EMPTY for this window -- every head owned (s190 pool of 7
     still stands for H/B/J). */

/* --- 2026-12-10 session 192 addendum: .pdata run e59d0..e70e5 ---
   pw_e192_octree_quad: the octree/quad helper block right of the
   s191 ring-clear run. Int-pair quad (bounds {x,y} int32, span walk,
   4 children step 8, half=(span-bounds)>>1 sar, quadrant offsets
   0x8/0x10 cmovge) + float-AABB insert (e6330) + float64 3D overlap
   collector (e6e20) + ring-clear composites (e6860 272B inline,
   e6d20 0xc8 ptr-ring, e6bf0/e6dd0/e6610 fixed-offset clears).
   Layouts landed s192 (entry-only claims in SYMBOLS-E NOTE s192):
     quad node 0x20 (e6160 internal): {ptr child[4]@+0x00..+0x18}
       (alloc zeroed via 95ca68 ecx=0x20 @8e61bd, movups zero x2);
       leaf-alloc (span==1): ecx=span bytes @8e61a4 (span-sized
       node! recorded), count incl [tree+0x00] @8e61ac.
     quad node 0x08 holder (e5df0/e6260 children): {ptr @+0x00};
       e5df0 leaf: payload [node] freed edx=0x10 @8e5e4d then
       node edx=0x8 @8e5e57; e6260 twin: node freed edx=0x1
       @8e62bd only (no payload leg) -- distinct entries.
     float node 0x58 (e6330 internal): {float bounds[4]@+0x00
       (minx,miny,maxx,maxy); ptr parent@+0x10; ptr child[4]@+0x18
       (zeroed @8e6434-40); embedded ptr-ring hdr@+0x38 {buf,cap,
       head,count}@8e6426-2d; byte nonempty@+0x50 (1 on alloc
       @8e6430, cleared @8e64bd before recurse)} (alloc 95ca68
       ecx=0x58 @8e6408; child slot idx=r14b+2*bpl @8e63f7 via
       [node+0x18+idx*8] @8e6444).
     float leaf 0x20 (e6330 small leg): {float bounds[4]@+0x00;
       ptr parent@+0x10 (node @8e65db); ptr sibling@+0x18
       ([rdx+0x20] @8e65df)} (alloc 95ca68 ecx=0x20 @8e6567,
       zeroed @8e6579-7c, pushed into node+0x38 ring via 8e2260
       @8e659b, bounds copied from arg2 @8e65c0-d7).
     destroy payload 0xe8 (e6670/e67a0): dtor leg 8ee660(rcx)
       @8e66a7/@8e6801 then sized-free edx=0xe8 @8e66b4/@8e680e;
       node freed edx=0x8; recurse-leg node free edx=0x20.
     ring hdr (all s192 clears): {ptr buf@+0x00; int32 cap@+0x08;
       int32 head@+0x0c; int32 count@+0x10;} -- same as s191.
       e6860 inline elem 272B (imul 0x110 @8e688c), delegating
       dtor 8ee840(elem) @8e6896 unconditional.
       e6d20 ptr elem 0xc8 (sized @8e6d8d): inner sweeps
       [elem+0x18]->free+[elem+0x20]=0 @8e6d5b-69,
       [elem+0x00]->free+[elem+0x08]=0 @8e6d73-7e, [elem+0x0c]=0
       @8e6d81.
     refcount holder (e6c70): {ptr inner@+0x00; int32 ref@+0x08}
       (decl @8e6c98; zero->stamp [inner]=0x140b534d0 @8e6cc1,
       remove-by-value 2fbc90(inner) @8e6ccd, free inner edx=0x18
       @8e6ce2, free holder edx=0x10 @8e6cef; replace incl
       [new+0x08] @8e6d03).
     consts (pefile s192): 0x140bb413c f32 0.5 (e6330 mulss
       @8e64c1); 0x140bb48b8 f64 250.0 (e68e0 @8e69fc); caller
       0x140bb403c f32 0.25 (57b780 @57b88f).
     debug walker (e68e0): cell*500 imul 0x1f4 x2 @8e6a08/6a44,
       colours 0xffc8c8c8 @8e6a34 / 0xff0080ff|0xff004080 pick
       by [rcx+0x108] @8e6b0c-1b; draws 1bf220 @8e6afa, 1bfdb0
       @8e6bb7 (unclaimed, sighted).
     aabb3d (e6e20): box6 doubles/box @+0x00..+0x28, 8 children
       at +0x38 step 8, leaf ring hdr at [rbp+0x78] buckets /
       +0x80 cap / +0x84 head / +0x88 count.
   No pow2 forcing in any grower (mask safety is a caller
   property -- B hf-join basis concur). Endorsed-in-window:
   e59d0 (B/I/J sift-down), e5b70 (B pool-alloc), e5cc0 (B
   pool-destroy thunk), e5cd0 (E s87 destroy -- concur), e6850
   (thunk to 8b9e20, unclaimed, sighted). */

/* --- 2026-12-10 session 193 addendum: .pdata run e70f0..e856b ---
   pw_e193_spatial_octree3d: the float64 spatial-insert/collect/destroy
   block right of the s192 octree/quad run, plus int32 3D octree
   widen/collect and the 80B/288B/4B ring-resize members.
   Layouts landed s193 (entry-only claims in SYMBOLS-E NOTE s193):
     spatial node 0x98 (e70f0 insert / e79b0 clear / e7d30 destroy):
       {float64 box[6]@+0x00..+0x28 (minx,miny,minz,maxx,maxy,maxz);
        ptr parent@+0x30; ptr child[8]@+0x38..+0x70 step 8
        (zeroed @e7268-84 / loop-bounded @e79d0/@e7d50);
        embedded ptr-ring hdr@+0x78 {buf@+0x00,cap@+0x08,
        head@+0x0c,count@+0x10} (zero-init @e724e-5e; leaf scan
        buf/cap/head/count @e76a0-b7 in gap fn);
        byte empty@+0x90 (1 on alloc @e7261, cleared @e733b on
        recurse, set again on clear @e7a43/@e7dc3); halfwidth
        guard [leaf+0x40] float @e7123 (comiss vs stack halfwidth)}
       -- alloc 95ca68 ecx=0x98 @e7224; child idx = xbit + 2*ybit
       + 4*zbit via setbe @e71d2-210; centre adjust +/- halfwidth
       addss/subss x3 @e72f6/311/32b; halfwidth *= 0.5f
       [0x140bb413c f32 0.5 verified s193] @e7342.
     float64 box6 (e7790 collector / gap union): 6 doubles per
       box @+0x00..+0x28, same axis order as s192 aabb3d (e6e20);
       e7790 early-outs ja->epilogue @e77b9..e7836, contained leg
       calls 8f0840 @e7868, 8 children at +0x38 @e7887 step 8,
       leaf ring hdr at node+0x78/+0x80/+0x84/+0x88 @e78b0-c8.
     gap bounds-union fn (NO-.pdata, sighting only): entry 8B
       int3 lead @e7398, code @e73a0..e7783, 12B int3 tail;
       1-arg rcx=node, empty-flag [node+0x90] early-out @e73aa;
       8-child union (copy-first then minsd/maxsd widen x6) +
       leaf-ring union over +0x78/+0x80/+0x84/+0x88; NO E8/E9,
       NO qword refs; no direct-call reachability found (raw
       scan) -- entry status unproven, do not mint.
     int32 3D octree (e80a0 widen / e82f0 collect): node coord
       triple int32 {x,y,z} @+0x00/+0x04/+0x08; span walk
       (half=(span-coord)>>1 sar @e8197-a3/@e841c-1a); 2x2x2
       loop (8 children step 8, slot idx step 4); widen mutates
       caller lo/hi int3 pairs @e813b-78 (min3/max3); collect
       pushes leaf payload [r10] @e83b0 into ring rdx.
       Caller staging (8bd9eb/8d1aab @8bda71-87/@8d1b31-47):
       rcx=slot base, [rsp+0x20]=&slot, [rsp+0x28]=&query.
     288B ring elem (e7f00 clear): {ptr a@+0x00; ptr a_len@+0x08
       (zeroed @e7f60); ptr b@+0x10; int32 b_len@+0x18 (gate
       @e7f38, zeroed @e7f50)} -- dual-free per elem via 9b6ac0.
     ring resizes (generic family, shared unw 0x140bfbcd8):
       e7a70 stride 80B ((n*5)<<4 @e7a92-9b), e7df0 stride 288B
       ((n*9)<<5 @e7e12-1b), e7fa0 stride 4B (n<<2 @e7fc9,
       F/I/J-owned CONFLICTS:1471, endorsed). All: cap==newcap
       early-out, newcap==0 free+zero leg, null-oldbuf publish,
       wrap-copy two memcpy legs via 9a1120, head reset to 0,
       NO pow2 forcing (mask safety is a caller property --
       concur s191/s192). Family count: 59 (s192) + 3 = 62.
     holder+0x78 clear (e7b80): {embedded ring hdr@+0x78}
       composite via 8f09c0 leg @e7b96 -- sibling of s192 e6dd0
       (+0x78, 8f0920 leg) and e6610 (+0x38 two-leg).
   No pow2 forcing in any grower/resize here. Endorsed-in-window:
   e70f0 (F spatial_insert -- concur), e7bd0 (H frustum-collect,
   duplicate rows in SYMBOLS-H -- dedup flag), e7d30 (H destroy,
   8B byte-diff twin of E e79b0), e7fa0 (F/I/J 4B resize,
   CONFLICTS:1471 -- no E side taken). */

/* --- 2026-12-10 session 194 addendum: .pdata run e8570..ea3ec ---
   pw_e194_sparse_octree_block: the sparse-grid/octree block right of
   the s193 int32-3D run, plus int3->0x98 materializers, vehicle-body
   octree ensures/destroys, and the 0x8c7xxx holder-construct cluster.
   Layouts landed s194 (entry-only claims in SYMBOLS-E NOTE s194):
     sparse-grid cell 0x48 (e8570 remove / e8710 insert / e8880 destroy):
       {ptr child[8]@+0x00..+0x38 step 8 (loop-bounded 8 @e88a7 /
       @e859d); int32 count@+0x40 (incl @e8756 / decl @e85fd/@e86b3)}
       -- endorsed (A/B/I/J rows stand, CONFLICTS:1472-1474).
     sparse-grid leaf 0x28: ptr-ring hdr {buf@+0,cap@+8,head@+0xc,
       count@+0x10} (def0-cleared @e85c3/@e88e2 then 9b6ac0+zero
       @e85ce-d9/@e88ee-f9, sized-free 0x28 @e85e8/@e8909);
       leaf-insert payload cell ptr @+0x00 (store @e8750).
     octree probe (e8950 chain / e9030 lookup): int3 node coord
       {x@+0,y@+4,z@+8}; signs/count int32* @stack (sentinel -1
       @e8a03 in probe-out leg); half=(span-coord)>>1 sar
       @e9073-7a / (span>>1) @e89e3; octant offsets 0x8/0x10/0x20
       cmovge; out-lo/hi int3 pairs (probe only @e897b-9b).
     0x40 octree node (e8b00/e8ba0 frees): {ptr child[8]@+0x00..
       +0x38}; payload frees edx=0x4 (e8b00 @8e8b58) vs edx=0x20
       (e8ba0 @8e8bf8); node sized-free 0x8 @8e8b67/@8e8c0a.
     0x98 materialized node (e8c40/e9200 pair): float64 box
       {min@+0x48..+0x58, max@+0x60..+0x70}, centre @+0x78..+0x88,
       float halfwidth@+0x90 = 0.125f imm 0x3e000000 @8e8d29;
       int3->float: coord*0.25f [0x140bb403c] +/-0.125d
       [0x140bb44b8] via cvtsi2ssl/mulss/cvtps2pd widen legs.
     0x438 octree node (e8e50 ensure / e9160 destroy):
       {int32 count@+0x40; int32 depth@+0x44; qwords zero@+0x48..
       +0x88; float 1.0f@+0x90; subobj[58]@+0x180 stride 12
       (ctor 175500 loop 0x3a @8e8f7b); memset sub-ranges @+0x98/
       +0x180 (0x1409a0e90)} -- alloc 0x438 @8e8f1b.
     0xa0 octree node (e9410 ensure / e95a0 destroy):
       {count@+0x40; depth@+0x44; zero @+0x48..+0x88; 1.0f@+0x90;
       float halfwidth@+0x98 (movss xmm6 @8e9527)} -- alloc 0xa0
       @8e94de; no 175500 loop.
     fixed-depth destroy shape (e9160/e95a0): 2x2x2 loops
       r14/ebp/edi=2 @8e917b/90/a3 (8 leaves); node sized-free
       0x438 @8e91c0 vs 0xa0 @8e9600.
     0x28 ptr payload (e9640 clear): {ptr inner@+0x08 (9b6ac0
       @8e9684); ptr/len@+0x10 zeroed @8e9689}; sized-free 0x28
       @8e9695.
     24B ring elem (e9a00/e9b30 remove-range, s194-corrected from 48B):
       lea idx*3<<3 stride 24B/elem @8e9a57-5b; movups+movsd
       24B payload per elem (loads @8e9a5f-63, stores @8e9a7b-86);
       ctx holder @+0x38 {slot0 fn ptr, slot0x20 fn ptr} called
       @8e9ad3/@8e9b01; merge leg 0x1408f0c60 @8e9ae8 sighted.
     0xa8 holder (e9c80/e9e60 pair): vt stamps seq final
       0x140b0bdb0 (e9c80 @8e9d85) vs 0x140b71180 (e9e60 @8e9f65);
       fields {+0x8/+0x10/+0x20=0, +0x18=0, word+0x1c=1,
       byte+0x1e=0, +0x28=1.0f, embedded@+0x30 zero,
       +0x48=0(word), +0x4a=0, +0x50=0, +0x58=0.28f,
       +0x5c=0.025f, +0x60=0x80ffffff, +0x68=extra,
       +0x78=src count}; push into holder ring +0x08.
     0x98 holder (ea040): alloc 0x98 @8ea069; two-src build via
       0x1402e34d0 @8ea100 (sighted); register via [rcx+0x28] vt
       slot0 @8ea115; push into owner ring r14+0x08.
     refcount holder (ea240): {ptr payload@+0x00; int32 ref@+0x08
       (decl @ea265 / incl @ea2c3)}; inner 0x70 obj {inner buf@
       +0x40 (9b6ac0 @ea28e), len@+0x48, +0x4c=0} sized-free 0x70
       @ea2a6 + holder sized-free 0x10 @ea2b3.
     112B elem (ea2e0 clear): {ptr buf@+0x40 (9b6ac0 @ea322),
       len@+0x48 gate, +0x4c=0 @ea32e}; imul 0x70 @ea30c.
     80B elem (ea370 clear): lea (idx*5)<<4 @ea39a-e2; per-elem
       dtor 0x1408de210 @ea3a5 (E s186 leg).
   No pow2 forcing in any grower here (8e2260 max(2cap,0x20) only).
   Endorsed-in-window: e8570/e8710/e8880 (A/B/I/J sparse-grid,
   CONFLICTS:1472-1474 -- no E side), e96e0 (J slot_array_resize_28),
   e97e0 (G lua_arg_queue::grow_to_capacity), e98f0 (B/I/J
   ring160/slot_array_resize_160, CONFLICTS:1475), ea180 (J
   slot_array48_clear_all). Resize family: +0 new members s194
   (endorsed-only; family total stands at 62 per s193). */

/* --- 2026-12-10 session 195 addendum: .pdata run ea3f0..eb325 ---
   pw_e195_octree98_refshared_block: the 0x98-node destroy/insert pair
   right of the s194 holder cluster, plus the refcounted shared-ptr
   assign/clear template block (triplets + hexads + dual-levels).
   Layouts landed s195 (entry-only claims in SYMBOLS-E NOTE s195):
     0x98 octree node (ea440 destroy / ea500 insert / ea3f0 +0x78 clear):
       {ptr child[8]@+0x38..+0x70 step 8 (loop-bounded 8 @ea460);
       float64 bounds@+0x10..+0x38 (6 qwords copied @ea547-72 /
       @ea6a6-d6); float halfwidth@+0x40 (comiss @ea533);
       ptr-ring hdr@+0x78 {buf@+0,cap@+8,head@+0xc,count@+0x10}
       (8f0de0 leg @ea406/@ea491/@ea4ce, zeroed @ea65e-6e);
       byte empty@+0x90 (=1 fresh @ea671/@ea4d3, =0 after union
       @ea74b); ptr parent@+0x30 (@ea69d)}
       -- destroy leg 8f0de0 (ea440/ea3f0) vs insert leaf-push leg
       8f0670 (ea500 @ea786); F e70f0 insert endorsed (concurs).
     refcount holder 0x10 (triplets ea7b0..eaf4b / hexads / duals):
       {ptr payload@+0x00 ([holder] deref in every release leg);
       int32_t ref@+0x08 (decl [rax+8] / incl [rbx+8] -- reaches 0
       => payload sized-free + holder sized-free 0x10)}
       payload sized-free edx matrix (mechanics identical, size is
       the ONLY semantic difference per instance):
       triplets (assign-from-[rdx]-holder, mid rsi-reg 50B):
         ea7b0 0x20 | ea860 0x28 | ea910 0xd0 | eae40 0x140 |
         eaf?0 0x128 (eaf19 mid @eaf2f ba28010000)
       hexad-a cores (assign-with-raw-rdx, ret-leg 22B incl-store):
         ea9c0 0x28 | eaaa0 0x30 | eb090 0x48 | eb250 0x50 (G-endorsed)
       hexad-b wrappers (deref [rdx] then jmp hexad-a core, mid
         rdi-reg 57B + 6B epilogue):
         eaa30 0x28->ea9c0 | eab10 0x30->eaaa0 (B/I-endorsed) |
         eb100 0x48->eb090 | eb2c0 0x50->eb250 (G-endorsed)
       dual-level (holder{obj}@+0 -> obj{inner}@+0, two refcounts):
         eab80 0x30 plain (inner [rbx+8]!=0: 9b6ac0([rbx]) @eabd5)
         eac40 0x30 wrapper (deref [rdx] jmp eab80 @eac69)
         ead00 0x38 plain (inner [rbx+0xc]=0 @ead58, ebp-zero cmp)
         eada0 0x38 wrapper (CALL ead00 @eadbf -- not jmp)
         eafa0 0xe0 dual-stamp: inner+0x28 vt 0x140b6d720 (flare,
           COL 0x140bf3408 TD 0x140ce31a0; leg1 [r15]=vt @eb001,
           rcx=[r15+8] call 2fbc90 @eb010) + inner+0x10 vt
           0x140b59048 (fire, COL 0x140bd07e8 TD 0x140ce0a50;
           leg2 @eb02d/@eb03c) -- both vt[0]=0x1408ce430
           (s192 e6c70 sighting class, now decoded)
         eb170 0x90 single-stamp: inner+0x78 vt 0x140b6d720 leg
           (@eb1cd/@eb1dc) + inner+0x60/+0x50 e8ec420 clears
           (@eb1f4/@eb205, unclaimed legs)
     No pow2 forcing in any grower here (no resizes this window).
   Endorsed-in-window: eab10 (B/I shared_ptr_reset_release),
   eb250 (G shared_ptr50_assign_twin), eb2c0
   (G shared_ptr50_assign_or_clear). Resize family: +0 new members
   s195 (family total stands at 62 per s193). */

/* --- 2026-12-10 session 196 addendum: .pdata run eb330..ec777 ---
   pw_e196_dual48_octree98b_resize384_block: 0x48-dual shared-ptr pair
   (eb330 core / eb3d0 wrapper-CALL), SECOND 0x98 bounds-union insert
   (ebc60, twin of s195 ea500), 0x98 +0x78 holder clear via 8f2020 leg
   (ebc10), 0x40-node depth-halving 8-slot destroy (ec370), spatial
   range-query dispatch (ec200 head + ec269/ec303 chunks), 0x38-elem
   hash-ring clear (ec4d0), stride-384 ring resize head eb6c0
   (chunks eb6d5..eb7c3) + unowned ebf10/ebf3a/ebf76 spatial cluster
   (NOT minted -- caller-trace needed, see NOTE s196 item 4).
   Layouts landed s196 (entry-only claims in SYMBOLS-E NOTE s196):
     refcount holder 0x10 (eb330/eb3d0 dual48 / ec710-C 0x38 endorsed):
       {ptr payload@+0x00; int32_t ref@+0x08}
       inner payload 0x48 (eb330/eb3d0): release frees [inner+0]
       (9b6ac0 @eb37d/@eb425 when [inner+8]!=0), zeroes [inner+0xc]
       @eb388/@eb430, sized-free edx=0x48 -- NO vt stamp here.
     0x98 octree node (ebc60 insert / ebc10 +0x78 clear): layout as
       s195 (child[8]@+0x38, bounds@+0x10..+0x38, halfwidth@+0x40,
       ring hdr@+0x78, empty@+0x90, parent@+0x30). ebc10 ring leg =
       8f2020 (vs ea3f0's 8f0de0) -- TWO holder-clear legs catalogued.
       ebc60 big-cell leg = 8f0670 (shared with ea500).
     0x40 octree node (ec370 destroy): node sized-free edx=0x40
       (@ec3be) at depth>2, leaf inner sized-free 0x18+0x8 (@ec3cd/da)
       at depth<=2; recursion depth halved (r8d=depth>>1 @ec3b3);
       8 slots step 8 @ec391/@ec3e2. DISTINCT family from 0x98.
     spatial query cursor (ec200 dispatch): cursor=[r8] with
       child-array ptr@+0 (free 0x18 @ec223 mode1) / stride-0x10
       elems (r13=0x10 @ec257; mode>2 empty-check walk @ec335-43,
       bulk free edx=1 @ec34a); range triple [r9]=3 ints (r10/ebx/esi
       @ec25d-71); bounds triple [r12+0/4/8] (cmp+cmovge bits
       0x20/0x10/0x8 @ec290-bc); clamped range out @rsp+0x38/3c/40.
     hash-ring hdr (ec4d0): {buf@+0, cap@+8, head@+0xc, count@+0x10}
       -- slot=(head+i)%cap divl @ec4f7, elem stride 0x38.
     ring hdr (eb6c0 resize_384): same {buf,cap,head,count} shape;
       stride (n*3)<<7 = 0x180 @eb6e2-eb; single vs split memcpy lanes
       (9a1120 @eb74b/765/779); head zeroed @eb781.
   Endorsed-in-window: eb470/eb510 (G/J shared_ptr90 pair),
   eb5b0 (J slot_array_resize_1), eb7d0 (G/I grow_0x160),
   eb900/eb9e0 (K anim resizes 0x8c/0x58), ec420 (D/G holder 0x70),
   ec560 (E s45 self), ec660 (E s172 self), ec710 (C ui38),
   ebb00 claimed E (0x38 anim resize, third K-cluster sibling).
   Resize family (E-counted E-new growers s196): +2 (eb6c0 0x384
   head + ebb00 0x38) over the s193 62 -- flag unverified recount
   for human/check-in (J eb5b0/G-I eb7d0/K eb900/eb9e0 endorsed,
   already in the 62 per s193 census -- E does not assert totals). */
/* --- 2026-12-10 session 197 addendum: .pdata run ec777..ed542 ---
   pw_e197_intrusivechain_ptrhashring_vecbuf_block: intrusive atomic
   chain release (ec7f0 logical), +0x38 vt holder xfer (ec870),
   vec-buf 3-ptr clears align16/align4 (ec8e0/ec940), vec-of-ptr
   clear via elem-dtor 0xf0 (ec7a0), ptr-hash-ring clear trio
   (ece80 0x128 / ecf20 0x120 / ecfc0 0x58, shared unw 0x140ca79fc),
   hexad-a raw core payload 0x04 (ed060 logical, sibling of
   D-endorsed eccd0-0x08 / J/I-endorsed ed0d0-0x0c), range dtor
   stride-0x20 (ed270). Tail chunks ec777/ec783 are C-owned ec710
   logical continuations (no mint). Unowned 56B ctor twins
   ec9c0/eca00 byte-identical to D-owned ecbb0/ecc90 (no mint).
   Layouts landed s197 (entry-only claims in SYMBOLS-E NOTE s197):
     intrusive chain node (ec7f0): {vt@+0x00 (vt[0] release leg,
       call *( [thisp] ) edx=1 @ec845); atomic ref@+0x2c
       (lock xadd @+0x2c @ec80c cmp 1 @ec811); next-link@+0x10
       (lea rdi+0x10 @ec830, unlinked [rax]=0 @ec83f)}; slot
       [rsi]=next-or-0 @ec851/@ec85f. UNIQUE: no [rax+8] decl.
     holder+0x38 xfer (ec870): obj{inner@+0x38}; rcx=[src+0x38];
       if rcx!=src plain move @ec8c3/c7; else vt[1] @ec894
       (rax=[rcx], rdx=dst -> [dst+0x38]=rax @ec897) then
       vt[4] @ec8ad (dl=(rcx!=src) setne @ec8aa) + [src+0x38]=0.
     vec-buf 3-ptr (ec8e0/ec940): hdr {buf@+0, cap?@+8, end@+0x10};
       size=(end-buf)&mask (~0xf @ec8f8 / ~3 @ec958); <0x1000
       direct 95c65c else [buf-8] heap-hdr check (r8=[rcx-8]
       @ec909, rax=rcx-8 cmp 0x1f @ec914) -> 9b74e0 abort @ec935.
       zero all 3 ptrs @ec922-2b on success.
     vec-of-ptr (ec7a0): buf[0]=elem thisp (call 17d3c0 @ec7b8);
       sized-free edx=0xf0 @ec7bd on buf; [slot]=0 @ec7ca.
     ptr-hash-ring (ece80/ecf20/ecfc0): hdr {buf@+0, cap@+8,
       head@+0xc, count@+0x10} (same as s196 ec4d0); slot=
       div(head+i,cap) divl @ecea7; elem=rdi=buf[slot*8]
       (PTR array, stride 8 deref @ecead); sub=[elem+0x18]
       @ecebb vt[0] call edx=1 @ececc; [elem+0x18]=0; sized-free
       edx=0x128/0x120/0x58; tail 9b6ac0(buf) @ecef3 + zero hdr.
     hexad-a holder 0x10 (ed060): {ptr payload@+0x00; ref@+0x08};
       payload sized-free edx=0x04 @ed096 (sibling immediates
       0x08 eccd0-D / 0x0c ed0d0-JI); holder free edx=0x10.
     range array (ed270): beg@rdx end@r8 stride 0x20; per-elem
       call 172de0(elem) @ed288; rbx+=0x20 @ed28d loop.
   Endorsed-in-window: eca40 (A/F/I network holder 0x70),
   ecb20 (D audio stream holder 0x58 tail), ecbb0/ecc90 (D pooled
   slot ctors 56B), ecbf0 (D buffer holder 0x30), eccd0 (D/I
   holder no-delete 0x08), ecd40 (D/F shared-tail 0x14-head),
   ecde0 (D/F holder release 0x14-wrapper), ed0d0 (I/J intrusive
   0x0c), ed140/ed1f0 (C ui_wide_string grow/clear), ed2b0/ed340
   (A/I mm_network holders 0x358/0x188), ed3d0 (J resize_2),
   ed4d0 (A/F/I/J grow_0x200). Resize family: +0 E-new s197. */
/* E s198 addendum (window ed542..efdf6): layouts landed s198
   (entry-only claims in SYMBOLS-E NOTE s198).
     narrow-wstring16 (edd00/edd70/edb20-wstringC-sibling):
       hdr {buf/SSO@+0x00, len@+0x10, cap@+0x18}; SSO if cap<8
       (edd27 cmp $8; edd70 cap>=8 heap leg @eddbb); elem u16
       (edd00 rep stosw @edd40; edd70 memcpy 2*len @ede04).
     narrow-string8 (ede30): hdr {buf@+0, len@+0x10, cap@+0x18};
       SSO threshold 0x10 (ede68 cmp $0x10); fill via memset
       9a0e90 @ede7e; zero [buf+len] @ede83.
     cstr-assign trio (ee9d0/eea30/eea90): dst zero-init
       {[dst]=0,[dst+0x10]=0,[dst+0x18]=0xf}; src cstr ptr at
       [ctx+0x28/+0x20/+0x10 resp.]; strlen loop; store 172fb0.
     num_put dtor (edfa0): obj size 0x10 freed (edx=0x10 @edfd0
       if dl&1); vt rewrites a99a08->a98560->a98540 successive.
     dropdown item (edff0): obj size 0x88 freed (edx=0x88 @ee026
       if dil&1); inner buf@+0x58 freed 9b6ac0 @ee00d, ptr@+0x60=0;
       base leg 1e0530 @ee01b. 33 vt tables share vt[0]=edff0.
     elem0x5e0 clear (ee050): containers at +0x5c8/+0x5b0 heads
       then pairs descending 0x548/0x4e0/0x478/0x410.../0x0;
       each container {buf@+0, count64@+8, head@+0xc} stride
       0x38 pairs (clear @+0x38 via second leg).
     elem0x1d8 clear (ee450): containers at +0x1c8 (dual-leg
       95ebdc/95e88c), +0x190, +0x178, +0x160, +0x138 (8b9d10),
       +0x120, +0x108 (8f0460), +0xa0 (8f1da0+8f2550 pair),
       +0x88/+0x70/+0x58/+0x40 inline frees; tail 8b9e20 @ee647.
     hashring-triad elem (ee660): ring1 {buf@+0x68, cap@+0x70,
       head@+0x74, count@+0x78, stride 0x30, elemfree@+0x18->0x20};
       ring2 {buf@+0x50, cap@+0x58, head@+0x5c, count@+0x60,
       stride 0x120, elemfree@+0x110->0x118}; ring3 {buf@+0x38,
       cap@+0x40, head@+0x44, count@+0x48, stride 0x98?,
       elemfree@+0x88->0x90}; holders @+0x30/@+0x28 vt[0] edx=1;
       tail lea [rbx+0x20] jmp 8ba390 @ee82c.
     holder-mix elem (ee840): holders @+0x98 (decl [rax+8],
       payload 0x20 + holder 0x10 frees @ee90f/ee91c),
       @+0xf0/@+0x100 ec420-assigns; rings @+0xe0/@+0xc8 inline;
       clears ce2d0 @+0xa0/+0x88/+0x80; buf @+0x28.
     byte-stream slot (eeb10): stream {ringbuf@+0x40 (ptr-cell:
       [rax]=count-left cell, [cell]=next-byte slot),
       count-cell@+0x58}; fast path dec count, store byte,
       return val; slow path vt[3] *0x18 @eeb7c; -1 -> *[slot]=1
       @eeb84. out slot 16B copied at epilogue eeb92.
     num_get parse (eebc0 fmtA / ef110 fmtB): stream {facet@+0x40,
       flags@+0x18 (fmtA mask 0xe00==0x800; fmtB 0x3000==0x3000),
       errbyte@out, sentinels}; in {buf@stack+0x77, len@+0x7f};
       sign/0x-prefix state machine @eec13-eec52 (fmtA) /
       @ef166-ef1b4 + '.' pre-scan (fmtB, bytes 9aeb30/9b2344).
     octree8 leaf payloads: ef7f0 payload 0x1B / ef890 0xcB /
       ec370(s196) 0x18B; node free 0x40B interior, 0x8B wrapper.
     resize strides s198: 0x4c=76 (ef930) NEW-E, 0x138=312
       (efd80) NEW-E; endorsed siblings 0x68=104 (efa30 I/B/J),
       0x5e0=1504 (efb30 I/B/J). Heads byte-twin (ndiff 0-1).
   Endorsed-in-window: ed4d0 (A logical chunks ed542-ed5c8),
   ed5d0/ed7f0 (A/K wstring cores), edb20/edbb0 (C pw_str),
   ef6f0 (I/H state task), efa30/efb30 (I/B/J resize heads).
   Deferred (no mint): efc40/efc90/efce0/efd30 clear-composites
   {obj+0x38 container @+0x38 of host, clear-legs 8f22c0/
   8f2370/8f2410/8f24b0, buf-free-if-nonempty, zero hdr}
  vehicular note: all four share skeleton, differ only in clear-leg. */

/* ---- s199 addendum (worker-E, 2026-12-10 session 199) ----
   .pdata run 0x1408efe2e..0x1408f1046 (56 entries, i0=15246) dispositioned.
   efd80-E tail chunks efe2e/efe6a/efe7f now body-read (sight only).
   New E rows (18): 5 resize heads + 3 ptr-ring clears (f0920/f09c0/f0de0)
   + 1 sub-delegated elem clear (f0510) + 3 delegate wrappers
   (f0800/f0a70/f0e80) + f0460 (0x30-elem ptr-ring clear) + f0670
   (AABB union insert) + f0840 (octree collect) + f0bc0 (octree8-C)
   + f0c60 (partition-scan stride24).
   Endorsed-only: H efe90, C effd0, B f0170 (see NOTE s199).
   Resize strides this window (E-new): 0x270/0x110/0x158/0x170/0x198.
   Unw-sharing groups: 0x140bfbcd8 (all resize heads), 0x140bf9568
   (ef7f0/ef890/f0bc0/ec370 octree8 family), 0x140bf9ab0 (f0170-B/f0920-E/
   f0de0-E heads), 0x140c9edb8 (f0800/f0a70/f0e80 delegate wrappers).
   Chunk discipline: split-chain logicals heads-only mint. */

typedef struct e_ptr_ring_hdr_16 {
    void* buf;          /* +0x00 */
    int32_t cap;        /* +0x08 */
    int32_t off;        /* +0x0c */
    int32_t count;      /* +0x10 */
} e_ptr_ring_hdr_16;
/* f0920/f09c0/f0de0 walk: slot=(off+idx)%cap (divl @f0947/f09e8/f0e07),
   elem=buf[slot*8]; per-elem sub at [elem+0x38]: f0920 sub-free edx=0x8,
   f0de0 sub-free edx=0x28, f09c0 sub = 0xc8 via 8de150 leg @f0a0d;
   node-free edx=0x40 all three. Tail: buf free 9b6ac0 if cap!=0 else
   off=0. f0170-B walks [+0x08] (cap-word) not [+0x10] -- distinct. */

typedef struct e_octree_node_40 {
    double lo[3];       /* +0x00 min triple */
    double hi[3];       /* +0x18 max triple */
    void* owner;        /* +0x30 ctx (f0670 stamped) */
    void* payload;      /* +0x38 (f0670) / subobj in clears f0920-family */
} e_octree_node_40;
/* f0670 allocs 0x40 nodes (95ca68 @f0733), zeroes +0..+0x28, pushes ptr into
   ctx+0x78 ring {buckets@+0x78 cap@+0x80 off@+0x84 count@+0x88}, stamps
   lo/hi from args, +0x30=ctx, +0x38=payload(r9). Aggregate AABB at
   ctx+0..+0x28 (min@+0 max@+0x18), dirty byte [ctx+0x90] (f0670 union). */
/* f0840 collect: children ptrs at node+0x38..+2*8 (8 slots), node ring at
   node+0x78 {buckets cap@+0x80 off@+0x84 count@+0x88}; dst header rdi
   {buf@+0 cap@+8 off@+0xc count@+0x10}, grow min cap+0x20 @f08c4-ce. */
/* f0460 elems are 0x30 payloads with sub-ptrs @+0x08 (buf, freed if
   [+0x10]!=0 @f04ad-b7) and @+0x20 (freed if nz @f049b-a4, zero @+0x28),
   zero @+0x14 @f04c3, sized-free edx=0x30 @f04c7. */
/* f0510 elem: subcontainer at +0x38 delegated to f2550 (out-of-window),
   then header free/zero identical to delegate-wrapper tails. */

/* ---- s200 addendum (worker-E, 2026-12-10 session 200) ----
   .pdata run 0x1408f1046..0x1408f2260 (56 entries, i0=15302) dispositioned.
   f0fd0-E tail chunks f1046/f107e/f10ba/f10cf now body-read (sight only).
   New E rows (26 entries + 1 NOTE): 1 resize head (f11f0 0xa8) +
   9 delegate wrappers (f1300/f19a0/f1a90/f1b80/f1c70/f1d60 + s199
   f0800/f0a70/f0e80 = 9 total) + 1 octree8-context clear (f1340) +
   5 octree4 clears (f19e0/f1ad0/f1bc0/f1cb0/f1da0) + 1 octree4
   delete (f1e50) + 1 96B-ring clear (f1400) + 1 ptr-ring clear
   (f2020, sub 0x20) + 1 range destroy (f1610) + 4 sized-delete
   stride wrappers (f1650 x8 / f16a0 x24 / f1860 x4 / f18b0 x32) +
   1 ptr38 swap (f16f0) + 1 numpunct dtor (f1900) + 1 vt-flag
   wrapper (f1970) + 1 48B array init (f1f80) + 1 byte-string
   append-range (f20c0).
   Endorsed-only: J f10e0 (0x1d0), J/C f1500 (0x2630).
   Unw-sharing groups: 0x140bfbcd8 (resize heads), 0x140c9edb8
   (63B delegate wrappers x9), 0x140bf9ab0 (ptr-ring clears
   f2020-E/f0920-E/f0de0-E/f0170-B), 0x140bf878c (sized-delete
   stride wrappers + 173e60-E aligned core).
   Chunk discipline: split-chain logicals heads-only mint. */

typedef struct e_ring_hdr_16b {
    void* buf;          /* +0x00 */
    int32_t cap;        /* +0x08 */
    int32_t off;        /* +0x0c */
    int32_t count;      /* +0x10 */
} e_ring_hdr_16b;
/* f11f0-J/e/f1500 resize heads walk this header (stride in chunk imuls).
   f2020/f0920/f0de0 ptr-ring clears walk the same header shape. */

typedef struct e_octree_node_98 {
    void* child[8];     /* +0x38..+2*8 (f1340) -- children at +0x38 */
    struct {
        void* buf;      /* +0x78 context ring (f1340 via f2020) */
        int32_t cap;    /* +0x80 */
        int32_t off;    /* +0x84 */
        int32_t count;  /* +0x88 */
    } ring78;
    uint8_t dirty;      /* +0x90 (f1340 sets 1 on clear; f0670-E reads) */
} e_octree_node_98;
/* f1340 child free edx=0x98 @f13b0; node+0x78 ring cleared via f2020. */

typedef struct e_octree4_node_58 {
    void* child[4];     /* +0x18..+2*8 (f19e0-family) */
    struct {
        void* buf;      /* +0x38 subcontainer (via f22c0-class cores) */
        int32_t cap;    /* +0x40 */
        int32_t off;    /* +0x44 */
        int32_t count;  /* +0x48 */
    } sub38;
    uint8_t dirty;      /* +0x50 (f19e0-family sets 1 on clear) */
} e_octree4_node_58;
/* f19e0-family child free edx=0x58 @f1a50; sub-cores f22c0/f2370/
   f2410/f24b0/f2550 per member. f1e50 (delete-variant) payloads are
   0x158-sized with a +0x118 sub-op @f1ebe and tail-sized-free edx=0x20. */

typedef struct e_string_byte_hdr {
    char* buf;          /* +0x00 (SSO inline when cap<0x10) */
    uint64_t len;       /* +0x10 */
    uint64_t cap;       /* +0x18 */
} e_string_byte_hdr;
/* f20c0 append-range writes len@+0x10 / cap@+0x18; same header as
   E s185 8dc9f0 wide_push_back_char (wide elements there). */

/* ---- s201 addendum (worker-E, 2026-12-10 session 201) ----
   .pdata run 0x1408f2260..0x1408f458d (56 entries, i0=15358) dispositioned.
   f20c0-E fail-leg chunks f2260/f2266/f226c now body-read (sight only).
   New E rows (11 entries + 1 NOTE): 5 ptr-ring sub-clears
   (f22c0 sub-b0 / f2370 sub60 / f2410 sub58 / f24b0 sub68 /
   f2550 sub40-r28) + 1 vec3-init (f2610, 20B elems) + 1 matrix3x3
   quat (f2980) + 2 string legs (f3000 assign / f3080 flag-wrap) +
   1 xml node-append (f30c0) + 1 ring-iter head (f4560 frag).
   Endorsed-only: I/C f26e0, E f2b90, E/I f2da0, I/C f3460,
   owners f36c0/f3920/f3b80/f3de0/f40d0/K f43e0. Sighting-only:
   f2280 thread-task dtor leg, f3200 settings-lookup head (unowned).
   Unw-sharing groups: 0x140bf9ab0 (ptr-ring clears f2370/f2410/
   f24b0-E + f2020-E/f0920-E/f0de0-E), 0x140bf8a04 (matrix-quat
   floats f2980-E/f2b90-E), 0x140ca8f94 (settings heads f3200-unowned/
   f3460/f36c0/f3920/f3b80/f3de0/f40d0 -- owner lanes).
   Chunk discipline: split-chain logicals heads-only mint. */

typedef struct e_ptr_elem_20 {
    void* sub;          /* +0x18 (f2370/f2410/f24b0: sized-free slot) */
    /* +0x00..+0x17 preceding fields not read by the clear cores */
} e_ptr_elem_20;
/* f2370 (sub 0x60) / f2410 (sub 0x58) / f24b0 (sub 0x68) walk a ring
   of 0x20B nodes; node edx=0x20 freed after sub. f22c0 sub has a
   +0x40 buffer (freed via 9b6ac0, [sub+0x48]=0) and size 0xb0;
   f2550 sub has a +0x28 subcontainer (cleared via 8db930) + +0x08
   buf / +0x10 count / +0x14 flag, size 0x40. */

typedef struct e_vec3_elem_20 {
    float a;            /* +0x00 (unchanged by f2610 init) */
    float b;            /* +0x04 = 0.f (f2610 zeroes) */
    float c;            /* +0x08 (unchanged) */
    float d;            /* +0x0c = 0.f (f2610 zeroes) */
    float e;            /* +0x10 = 1.0f (f2610 sets 0x3f800000) */
} e_vec3_elem_20;
/* f2610 init: count x 20B elems, b/d zeroed, e=1.0f; arr header
   {buf@+0, count@+8} -- no cap/off fields (grow-on-demand shape). */

typedef struct e_xml_node_links {
    void* parent_doc;   /* +0x20 (f30c0 sets = doc) */
    void* next30;       /* +0x28/+0x30 sibling chain (f30c0) */
    void* last38;       /* +0x38 doc tail mirrored on node */
    void* prev50;       /* +0x50 (f30c0: = doc+0x38 at append) */
    void* next58;       /* +0x58 (f30c0 chain-walk + append link) */
} e_xml_node_links;
/* f30c0 (xml_node_list_append_child): doc head@+0x30, tail@+0x38,
   last@+0x40; node links as above. Sighting-grade layout. */

/* ---- s202 addendum (worker-E, 2026-12-10 session 202) ----
   .pdata run 0x1408f458d..0x1408f7813 (56 entries, i0=15414) dispositioned.
   E-owned f4560 logical continuation f458d/f4723 body-read (ring-iter
   per-elem mesh-copy leg; chunks sighting-only, f4560-E row stands).
   New E rows (23 entries + 1 NOTE = 24 lines): HTTP header cluster
   (f4850 dispatch / f4a70 colon-insert / f5bd0 Host / f5d10
   Content-Length / f5e50 generic / f5fb0 chunked-send) + slice-append
   f4ce0 + CRLF legs f5500/f5740 + handler walks f5290/f5a00 + string
   legs f4ed0 move / f4f40 concat-assign / f5050 alloc128 / f50b0
   GET-HEAD gate / f69c0 view-assign / f6d10 flag-wrap / wide moves
   f6d50/f6dd0/f6e50 + assign-checked f6ed0 + map inserts f6f50(32B)/
   f7070(24B). Endorsed-only: f4750 ptr-push (E/K/J/C/D), f47b0/f4820
   UGC dispatchers (I/A), f6360 (C), f64b0 (I/C), f6850 (C),
   f68b0/f6930 (C), f6ac0 (A), f71e0 meta-dispatcher (A),
   f7410 (F/C), f74b0/f75c0 (E/K -- E rows stand). Sighting-only:
   f71b0 SteamUGC-query dtor leg (unowned), f7620 mod-dispatcher twin
   (unowned, A lane), gap legs f47e0/f4800 + clamp micro @f6920.
   Unw-sharing groups: 0x140bfcc7c (f47b0/f4820/f71b0 Steam CCallResult
   dtors), 0x140ca9574 (f5bd0/f5d10 literal inserts), 0x140c6a720
   (f71e0-A/f7620-unowned dispatcher heads).
   Chunk discipline: split-chain logicals heads-only mint. */

typedef struct e_string_hdr {       /* narrow {buf,len@+0x10,cap@+0x18}; SSO cap 0xf */
    char* buf;          /* +0x00 */
    /* +0x08..+0x0f SSO inline buffer start */
    uint64_t len;       /* +0x10 */
    uint64_t cap;       /* +0x18 (0xf = SSO) */
} e_string_hdr;
/* f4ed0 move (cap check 0xf), f4f40 concat-assign (cap grow
   max(total|0xf,0x16), overflow guard 0x7fffffffffffffff),
   f5500/f5740 CRLF legs (temp-string shape), f69c0 view-assign
   (double-convert 9637f4 + grow 8ede30). */

typedef struct e_wide_string_hdr {  /* wide {buf,len@+0x10,cap@+0x18}; SSO cap 7 */
    wchar_t* buf;       /* +0x00 */
    uint64_t len;       /* +0x10 (wchar count) */
    uint64_t cap;       /* +0x18 (7 = SSO, 8-wchar inline) */
} e_wide_string_hdr;
/* f6d50 (r8-src, 8dcb70) / f6dd0 (rdx-src, 93b300) / f6e50 (wcslen,
   8dcb70) move-constructs; f6ed0 assign-checked (guard 0x7ffffffffffffffe). */

typedef struct e_http_header_node60 { /* 0x60B node built by f4a70/f5e50 */
    void* self0;        /* +0x00 (= map+0) */
    void* self8;        /* +0x08 */
    void* self10;       /* +0x10 */
    uint16_t flag18;    /* +0x18 = 0 */
    /* +0x1a..+0x1f pad */
    e_string_hdr key;   /* +0x20 (moved-in string) */
    e_string_hdr val;   /* +0x38 (moved-in string) -- +0x30/+0x38 fields in f5e50 move */
} e_http_header_node60;
/* f4a70 colon-split builds this node (alloc 95ca68 ecx=0x60 @f4b99);
   f5e50 generic moves caller strings into +0x20/+0x38 slots. */

typedef struct e_ptr32_map_elem {   /* 32B elem (f6f50 ring) */
    char* key_buf;      /* +0x00 */
    uint64_t key_len;   /* +0x08 */
    uint32_t val0;      /* +0x10 (updated from val+0 on match/insert) */
    uint32_t val4;      /* +0x14 */
    uint32_t val8;      /* +0x18 */
    /* +0x1c..+0x1f pad */
} e_ptr32_map_elem;

typedef struct e_ptr24_map_elem {   /* 24B elem (f7070 ring) */
    char* key_buf;      /* +0x00 */
    uint64_t key_len;   /* +0x08 */
    uint32_t val0;      /* +0x10 */
    uint32_t val4;      /* +0x14 */
} e_ptr24_map_elem;
/* f6f50 (32B, shl $5, realloc 8e13a0) / f7070 (24B, lea *3*8,
   realloc 8e1930) -- insert-if-absent ring maps, same caller
   fn 0x1401f55b0; update copies 3 dwords (32B) vs 2 dwords (24B). */

/* ---- s203 addendum (worker-E, 2026-12-10 session 203) ----
   .pdata run 0x1408f7813..0x1408f93f2 (56 entries, i0=15470) dispositioned.
   f7620-unowned logical tail f7813/f781d body-read (sighting-only, A lane).
   New E rows (6 entries + 1 NOTE = 7 lines): settings/XML field legs
   f7850 (axis/pad_index/invert apply) + f7a90 mode-dispatch get/set +
   twin template dispatchers f7b30 (tail 21b5c0) / f7d70 (tail 21b3b0)
   for caller fn 0x14021b6f0 attachment_* fields + net-transfer
   siblings f8300 (string16 + 2xint32 paired record, 24B elems) /
   f88a8 (8B ptr elems, second head of f8820 logical). Endorsed-only:
   f80f0 (F embedded-blob), f84e0/f86c0/f8820 (E/I s46 stream-exchange,
   E rows stand), f8ad0 (F int-code ring), factory_make_* run
   f8c80..f9350 (E s48 rows stand). Sighting-only: gap accessor legs
   f7fb0/f8050 (settings lane) + f89d0/f8a40 (owner lane).
   Unw-sharing groups: 0x140ca9b54 (f7b30/f7d70 dispatcher heads),
   0x140ca9b74 (f7be9/f7c10 template chunks),
   0x140ca9bf4 (f7e29/f7e50 template chunks),
   0x140bff0ec (f84e0/f86c0/f8820 stream-exchange),
   0x140ca9d54 (f8cf0/f8e10/f8f30/f8f80/f8fd0 factory 80B),
   0x140ca9e70 (f9100/f9170 factory), 0x140ca9ef8 (f92a0/f9350 factory).
   Chunk discipline: split-chain logicals heads-only mint.
   NOTE: f88a8 is a second .pdata head of the f8820-E logical
   (s46 name stream_exchange_8byte_ptr_ring); checker/human may
   prefer heads-only counting -- flagged in its SYMBOLS row. */

typedef struct e_xml_node60_links {   /* 0x60B node built by f7850/f7b30/f7d70 create legs */
    void* key_buf;      /* +0x00 (alloc 8ed140 copy of key cstr) */
    void* key_pad8;     /* +0x08 */
    uint64_t key_len;   /* +0x10 (strlen of copied key) */
    /* +0x18..+0x1f pad */
    void* parent20;     /* +0x20 (= list ctx) */
    uint32_t flag28;    /* +0x28 = 1 on create */
    /* +0x2c..+0x2f pad */
    void* first30;      /* +0x30 (list head when list empty) */
    void* last38;       /* +0x38 (list tail) */
    void* child40;      /* +0x40 */
    void* prev50;       /* +0x50 (= prev tail on link) */
    void* next58;       /* +0x58 (next node / 0 on create) */
} e_xml_node60_links;
/* f7850 create-leg alloc 8ed140 edx=0x60 @f7952 + zero
   {[+0],[+8],[+0x20]} + [[+0x28]=1] + {[+0x30],[+0x40]} @f7966-7c,
   link @f79a7-cf; f7b30/f7d70 create legs identical shape @f7c88-9e
   / @f7f02-fd. Sighting-grade layout (same family as s201 f30c0). */

typedef struct e_xml_field_ctx {      /* dispatch ctx of f7850/f7a90/f7b30/f7d70 */
    /* +0x00..+0x0f base */
    void* stream10;     /* +0x10 (mode==1 stream ptr) */
    uint8_t dir14;      /* +0x14 (0=read, 1=write on stream legs) */
    void* alloc18;      /* +0x18 (create-leg alloc base +0x60) */
    uint32_t mode20;    /* +0x20 (0=xml-walk, 1=stream/tail-jmp) */
    uint8_t sel24;      /* +0x24 (=1 selects skip/compare path) */
    /* +0x498 flag byte gates f7850 ([rcx+0x498] cmpb @f7863) */
} e_xml_field_ctx;
/* mode/selection offsets read directly @f7b39/f7b52 (f7b30 head),
   @f7d79/f7d92 (f7d70 head), @f785f-f7873 (f7850 gate),
   @f7a94-f7a9b (f7a90). */

typedef struct e_paired_int_record24 { /* 24B elem of f8300 net ring */
    char* key_buf;      /* +0x00 (string16 via 1889c0) */
    void* key_pad8;     /* +0x08 */
    uint64_t key_len;   /* +0x10 hmm -- actually key string16 header overlaps; sighting only */
    /* record payload exchanged as: string16, then int32 @+0x10, int32 @+0x14 */
    int32_t val0;       /* +0x10 */
    int32_t val1;       /* +0x14 */
} e_paired_int_record24;
/* f8300: per-elem slot via 8d4500 append (24B stride lea*3*8 @f8442),
   1889c0 string16 exchange @f8398/f844d, then dword exchanges
   [elem+0x10]/[elem+0x14] @f83b1/e1 + write-leg @f8466/96.
   Sighting-grade: elem layout beyond the two exchanged dwords
   not asserted. */

/* ---- s204 addendum (worker-E, 2026-12-10 session 204) ----
   .pdata run 0x1408f9400..0x1408fb145 (56 entries, i0=15526, NO gaps)
   dispositioned. New E rows (1 entry + 1 NOTE = 2 lines): XML
   filenames sink fa950 (settings-gated 'filenames'/'f'/'value'
   flatten+create, caller fn 0x1408fcdb0 vehicle_groups walk).
   Endorsed-only: factory_make run f9400..fa780 idx0-47 (48 entries,
   E s48 rows stand, body-verified s204 incl. alloc/wire/vt ledger;
   conflicts f9560 E/F/I + fa500 D-vs-E stand), fa7e0 spawn-cost ring
   (A/F/I conflict stands), UI attach run fad70..fb0a0 idx50-55
   (C/H rows stand). Sighting-only: caller fn 0x1408fcdb0.
   Unw-sharing groups: 0x140ca9f1c (f9400/f94f0 factory),
   0x140ca9fec (f9730/f9790/f98f0/f9a00 factory 81B),
   0x140caaa058->0x140caa058 (f9950/f9dc0/f9e20 factory 84B),
   0x140caa104 (f9c30/f9cf0), 0x140ca9ef8 (f9ee0 + s203 f92a0/f9350),
   0x140caa194 (f9f90/fa040), 0x140caa1b8 (fa110/fa180),
   0x140caa1dc (fa1f0/fa380), 0x140caa208 (fa270/fa480),
   0x140bf8a04 (fad70/fae80/fb0a0 UI), 0x140bf88f8 (fade0/faee0 UI).
   Chunk discipline: split-chain logicals heads-only mint.
   Length corrections flagged: fa380 s48 says 99B, true 116B;
   fa480 s48 says 112B, true 124B (both rows stand). */

typedef struct e_xml_filenames_ring { /* stack ring arg of fa950 ([rsp+0x90] deref) */
    void* buf;        /* +0x00 */
    int32_t cap;      /* +0x08 (divl divisor @fad02) */
    int32_t off;      /* +0x0c (slot base @facf9) */
    uint32_t count;   /* +0x10 (loop bound @fac39/@fad45) */
    /* 16B slots (shl $4 @fad09); extra locals at [rsp+0x30] are
       pw_str_reserve temp strings built per 'f' node. */
} e_xml_filenames_ring;
/* fa950 create-leg iterates count slots of a 16B-stride ring,
   appending one 0x60 'f' node per slot under the 'filenames' node
   (parent @facb7, link @fac92-bb) and writing 'value' via
   190a90 @fad2a. Sighting-grade layout. */
/* ---- s205 addendum (worker-E, 2026-12-10 session 205) ----
   .pdata run 0x1408fb150..0x1408ff0a9 (56 entries, i0=15582, ONE gap:
   31B @0x1408fdaa1..0x1408fdac0 = 15x int3 + 11B no-.pdata thunk
   'mov rax,rcx; mov rcx,[rcx+0x10]; jmp [rax+0x18]' @fdab0-bb +
   int3) dispositioned. New E rows (10 entries + 1 NOTE = 11 lines):
   template dispatchers fb150 (tail 93d840 'item' int),
   feff0 (tail fb720); character-appearance fans fb390
   (default_appearance: is_male + color_* via 191e10 +
   94d640..ed60 color getters + hat_mesh/is_generated/
   hat_mesh_override + clamps [+0x60]<0x9f/[+0x48]<0x67),
   fb720 (visual_data variant: mode-inline + color_glasses/
   color_mesh_clothing); settings apply cluster fc560
   (hotbar 'slot'/'size'), fc9c0 (custom_colors 'c'/-1),
   fcdb0 (vehicle_groups 'g' + fa950 filenames sink -- the
   s204 sighting-only caller, now E-claimed); section
   find-or-create twins fd3c0 (editor_preferences -> 277b50),
   fd750 (default_appearance -> fb390); save-list sinks
   fe350 (string16 ring via 8f7410: active_playlists/
   unlocked_components), fe900 (int32 ring via 8f36c0:
   unlocked_research). Endorsed-only: fd210 (D/I/K conflict,
   'save_data' -> 2782f0), fd570 (K keybindings), fd900
   (A graphics_data -> 27a140), fdac0 (D audio_sfx),
   fded0/fe110 (F serializers a/b, tails 2947f0/2950d0).
   Sighting-only: callers 2782f0/277b50/297840-save-fan/
   26b650/537690/93d840 + callee color getters
   94d640..94ed60 (x11 unowned) + gap thunk @fdab0.
   Unw-sharing groups: 0x140ca9b54 (fb150/fded0/fe110/feff0
   29B heads), 0x140caa3f8 (fb390/fb720 appearance),
   0x140c20d24 (fd210/fd3c0/fd750/fd900 173B section heads).
   Chunk discipline: split-chain logicals heads-only mint.
   Resolve s204 open item: caller fn 0x1408fcdb0 now E-claimed
   (xml_vehicle_groups_apply); feff0 post-window chunks
   ff0a9..ff208 belong to next session window if claimed. */

typedef struct e_xml_hotbar_slots_ring { /* stack ring arg of fc560 (hotbar_slots) */
    void* buf;        /* +0x00 */
    int32_t cap;      /* +0x08 */
    int32_t off;      /* +0x0c */
    uint32_t count;   /* +0x10 */
    /* 16B slots (shl $4 @fc6b3); each slot emits one 0x60
       'slot' node with 'value' string write via 190a90.
       'size' int read via 8f36c0 @fc631 into [rbp+0x58]. */
} e_xml_hotbar_slots_ring;

typedef struct e_xml_custom_colors_ring { /* stack ring arg of fc9c0 (custom_colors) */
    void* buf;        /* +0x00 int32 elems (stride-4 @fcb39) */
    int32_t cap;      /* +0x08 (divl @fcb22) */
    int32_t off;      /* +0x0c */
    uint32_t count;   /* +0x10 */
    /* per 'c' node default -1 @[rsp+0x78] fed to 191e10 @fcb4a;
       grow via 8e7fa0 @fcb08 when count==cap. */
} e_xml_custom_colors_ring;

typedef struct e_character_appearance_rec { /* record of fb390/fb720 */
    uint8_t is_male;        /* +0x00 (192ce0 'is_male' @fb3cc/@fb770) */
    int32_t color_skin;     /* +0x01 (191e10, def -1) */
    int32_t color_chest;    /* +0x05 */
    int32_t color_shoulders;/* +0x09 */
    int32_t color_arms;     /* +0x0d */
    int32_t color_belt;     /* +0x11 */
    int32_t color_legs_upper;/* +0x15 */
    int32_t color_legs_lower;/* +0x19 */
    int32_t color_feet;     /* +0x1d */
    int32_t color_mesh_hat; /* +0x2d */
    int32_t color_mesh_hair;/* +0x31 */
    int32_t color_mesh_mask;/* +0x35 (+ color_glasses/+clothing in fb720) */
    /* +0x3c..0x78 stride-4 fields via 94d640..94ed60 getters */
    int32_t hat_mesh;       /* +0x48 (8f3920, clamp <0x67 else 0 @fb6fc) */
    int32_t hat_mesh_override;/* +0x6c (8f3920) */
    int32_t field_60;       /* +0x60 (clamp <0x9f else 0 @fb6ef) */
    uint8_t is_generated;   /* +0x7c (192ce0 @fb6cf) */
} e_character_appearance_rec;
/* fb390 vs fb720 differ in shape only: fb390 calls helpers
   directly; fb720 inlines mode==1 stream arms and adds
   'color_glasses'@0x140b51178 + 'color_mesh_clothing'@
   0x140b511c8. */
/* fe350/fe900: string16/int32 ring sinks keyed by caller
   (elem ptr [rsp+0x28], template key ptr [rsp+0x20]);
   per-node 'value' exchange + 8f3460 helper on create leg. */
/* ---- s206 addendum (worker-E, 2026-12-10 session 206) ----
   .pdata run 0x1408ff0a9..0x140901cc0 (56 entries, i0=15638, TWO gaps:
   358B @0x1408ffe5a..0x1408fffc0 = 6x int3 + NO-.pdata fn @ffe60
   (F/H/I serialize_transform_dispatch conflict, endorsed-inside-gap)
   and 142B @0x1409000c2..0x140900150 = int3 + 8B getter @9000d0 +
   23B double-lerp leaf @9000e0 + 83B float3-lerp leaf @900100 +
   int3 tail -- sighting-only) dispositioned. New E rows (14 entries
   + 1 NOTE = 15 lines): anim-entry stream transfers ff230 (u32
   array, 4B elems), ff630 (16B elems: u16+double+int @+0/+4/+0xc),
   ff8a0 (20B elems: u16+16B @+0/+4, init via f2610-E); texture-bucket
   entry-pair siblings _c (9007a0 tag 0x10), _d (9011d0 tag 0x2c),
   _e (9012e0 tag 0x0c) completing the 5-tag family (_a 92b0c0 0x14,
   _b fffc0 0x24, sub 900690 0x18 -- C rows stand); template
   dispatchers 900920 (29B head, tail 2e50c0-G bools32) and 900f90
   (37B head, tail 2edc60-G vol/temp); section find-or-create twins
   900b60 ('value' -> 2e5200-G) and 9013f0 ('definition' -> 901575
   chunk / 304c40); named create legs 900d10 (49B generic key,
   mode0+byte gate, prune-if-empty) and 900e70 (22B hardcoded
   'value', inverted [ctx+0x498] polarity); section ring sinks
   9015a0 ('vehicle_constraints'/'c' over 0x20 ring via 30f2e0) and
   901ae0 ('meteors'/'m' via cbab0+30ef20, twin of I/J 900150
   'tornados'/'tornado'). Endorsed-only: K ff3c0/ffaco/ffc50, C
   fffc0/900690, I/J 900150 (+chunks 900330/90041d), B 9008b0,
   F/H/I gap fn @ffe60. feff0 chunks ff0a9..ff208 sighting-only
   (s205-E head stands).
   Unw-sharing groups: 0x140ca9b54 (29B dispatcher heads x5+),
   0x140c20d24 (173B section heads x6), 0x140ca9a04 (258B bucket
   pairs x5), 0x140caa818 (480B weather heads 900150/901ae0),
   0x140c08958 (ff230/ffaco/ffc50 stream heads).
   Chunk discipline: split-chain logicals heads-only mint.
   Resolve s205 open item: feff0 post-window chunks ff0a9..ff208
   dispositioned sighting-only; 901ae0 post-window chunks belong to
   next session window if claimed. */

typedef struct e_stream_u32_array { /* arr arg of ff230 */
    uint32_t* buf;    /* +0x00 */
    int32_t count;    /* +0x08 (cmp vs stream count @ff2be) */
    /* elems 4B; count<=0x8000 gate @ff2b2; realloc via 9b6adc */
} e_stream_u32_array;

typedef struct e_anim_entry16 { /* elem of ff630 (stride 0x10) */
    uint16_t tag;     /* +0x00 (movzwl @ff73c) */
    double field_d;   /* +0x04 (movsd @ff76e; bytes +4..+0xb) */
    int32_t field_i;  /* +0x0c (@ff777) */
} e_anim_entry16;
/* ff630 zero-init on realloc: +4 qword=0, +0xc dword=0 per elem. */

typedef struct e_anim_entry20 { /* elem of ff8a0 (stride 0x14) */
    uint16_t tag;     /* +0x00 (movzwl @ff96c) */
    uint8_t body[16]; /* +0x04..0x13 (movups @ff9a2) */
} e_anim_entry20;
/* ff8a0 init via f2610-E (20B vec3-elem init, s201). */

typedef struct e_texture_bucket_pair_node { /* 0x28 children of bucket pairs */
    void* vt;         /* +0x00 (0x140b6abe8 / 0x140b6e558 via 0x140bb02b0 stamp) */
    void* slot_ptr;   /* +0x08 */
    void* prev10;     /* +0x10 (swap with other+0) */
    int32_t prev18;   /* +0x18 (swap with other+8) */
    int32_t link20;   /* +0x20 (from other slot field) */
    int32_t tag24;    /* +0x24 bucket-family tag: _a 0x14, _b 0x24,
                         sub 0x18, _c 0x10, _d 0x2c, _e 0x0c */
} e_texture_bucket_pair_node;

/* 9015a0 ring: 0x20-stride slots {buf@rsp+0x88}; per 'c' node one
   slot pushed (grow 8e13a0), zero-filled, 30f2e0(slot, ctx, node).
   900d10/900e70/900b60/9013f0 legs alloc 0x60 XML nodes
   {key@+0/+0x10, zero@+8/+0x20/+0x30/+0x40, [[+0x28]=1} linked
   {prev@+0x50, next@+0x58, parent@+0x20} -- shared node shape. */
/* ---- s207 addendum (worker-E, 2026-12-10 session 207) ----
   .pdata run 0x140901cc0..0x140905f40 (56 entries, i0=15694, ZERO gaps)
   dispositioned. New E rows (8 entries + 1 NOTE = 9 lines): weather/
   section ring sinks 902050 ('fallout_data'/'f' via 30eb40-G), 9025b0
   ('oil_data'/'o' via 30ed00-G), 902b10 ('drill_rod_data'/'d' via
   30f580-G); template dispatchers 904f60 (29B head, tail 292850
   UNOWNED voxel_position/vp), 905c20 (29B head, tail 2f0c50-G engine
   slot), 905e60 (29B head, tail 2ee7b0-G flow slot); section sinks
   904b00 ('jet_engine_connections_prev/next' -> 'j' pos/normal pairs,
   caller fn 318e30) and 9051a0 (named int-list: 'size' head +
   'value' int32 ring, keys surface_colors/color). Endorsed-only: J
   903110/903290/903430/903580, D/J 903730, E/J 903ad0, J/B
   903f10/904280, J/I 904610, G 9059d0; 901ae0-E chunks 901cc0/901dad
   sighting-only (s206 head stands).
   Unw-sharing groups: 0x140ca9b54 (29B dispatcher heads x8+),
   0x140caaa70 (1374B twins 902050/9025b0 + 9015a0-E).
   Chunk discipline: split-chain logicals heads-only mint.
   Resolve s206 open item: 901ae0 post-window chunks 901cc0/901dad
   dispositioned sighting-only; 905e60 post-window chunks belong to
   next session window if claimed. */

typedef struct e_xml_section_ring_elem { /* per-child nodes of 902050/9025b0/902b10 */
    /* 0x20-stride ring slots (shl $5 @901703 in 9015a0; 8e1290/8e3d50 grow);
       per-child: 'fallout_data'->'f' via 30eb40, 'oil_data'->'o' via 30ed00,
       'drill_rod_data'->'d' via 30f580. */
    uint8_t slot[0x20]; /* +0x00..0x1f zero-filled before per-child call */
} e_xml_section_ring_elem;

typedef struct e_jet_connection_pair { /* 904b00 'j' elem (stride 0x18 @904c98) */
    int32_t pos[3];    /* +0x00 ('pos'@0x140b1278c via 191910 @904cbe) */
    int32_t normal[3]; /* +0x0c ('normal'@0x140ae2694 via 191910 @904cdd) */
} e_jet_connection_pair;
/* 904b00 callers in fn 318e30: prev ring @def+0xed8, next ring @def+0xef0. */

typedef struct e_named_int_list { /* 9051a0 sink target (elem arg [rbp+0x60]) */
    int32_t* buf;   /* +0x00 (realloc count*4 via 9b6adc @9052b2) */
    int32_t count;  /* +0x08 ('size'@0x140b9062c via 8f36c0 @90527a) */
    /* elems: int32 'value' (@9053b8 via 191e10), init -1 @9052c9 */
} e_named_int_list;

/* ---- s208 addendum (worker-E, 2026-12-10 session 208) ----
   .pdata run 0x140905f40..0x140908dd0 (56 entries, i0=15750, ZERO gaps;
   window end == entry 908cd0 end, clean boundary -- NO split
   logical at either edge: 905e60-E logical closed by entries 0-5,
   908cd0-C self closes window) dispositioned. New E rows (17
   entries + 1 NOTE = 18 lines): template dispatcher 9060a0 (29B
   head, tail 2f0fb0-G emp slot); lua sections 9062e0
   ('lua_booleans'/'n' via 93aa30 UNOWNED), 906890 ('lua_numbers'/'n'
   via 93ab40 UNOWNED), 906e40 ('lua_strings' 480B head + chunks to
   907376, unw SHARED with 901ae0-E); gated ring-insert triplet
   907380/9074f0 (357B gated find-or-append, sole callers NO-.pdata
   gap stubs @33d540/33d570) + 907660 (373B c7430-push variant,
   stub @33d5a0); property-entry creators 9077e0 (242B, 93a920-
   formed) + 476B six-sibling family 9078e0/907ac0/907ca0/907e80/
   908060/908900 (unw 0x140cab048 SHARED x6, ndiff 24-25);
   hardcoded-key section pair 908480 ('input_audio', 30B head) /
   9086c0 ('output_audio', 30B head); named_pair_entry_create
   908ae0 (237B paired str16+float, button lookup). Endorsed-only:
   C 908240 (serialise_field_find_mirror -- 29B template shape,
   tail 2de5e0 UNOWNED, C row stands), C 908bd0 (property_toggle_
   entry_create_and_register, ndiff=10 vs 9077e0), C 908cd0
   (ui_element_add_child_dual_ring); 905e60-E chunks 905f40..
   90609e sighting-only (s207 head stands).
   Unw-sharing groups: 0x140ca9b54 (29B dispatcher heads x10+),
   0x140caafa8 (1444B lua twins 9062e0/906890), 0x140caa818 (480B
   heads 901ae0-E/906e40-E), 0x140caaff0 (357B pair 907380/9074f0),
   0x140cab048 (476B family x6 + 908900), 0x140cab144 (30B pair
   908480/9086c0).
   Chunk discipline: split-chain logicals heads-only mint.
   Resolve s207 open item: 905e60 post-window chunks 905f40..90609e
   dispositioned sighting-only; next entry after window is
   908dd0 (1342B, unw 0x140cab274) -- next session window if claimed. */

typedef struct e_lua_section_ring_elem { /* per-child nodes of 9062e0/906890/906e40 */
    /* 'n'-keyed children (lea @906380/@906930/@906ee0); per-child:
       'lua_booleans'->93aa30, 'lua_numbers'->93ab40, 'lua_strings'->93ac30.
       Ring grow via 8e1930; advance 8daa40; count 8f3460. */
    uint8_t slot[0x20];
} e_lua_section_ring_elem;

typedef struct e_ring_insert_entry { /* 907380/9074f0 slot (stride 0x18 @9073ca) */
    void* key_buf;      /* +0x00 (str16 buf, memcpy via 9a1120 @9074b0) */
    uint32_t key_len;   /* +0x08 ([rsi+0x8] stored @9074b8) */
    uint8_t flag;       /* +0x10 ([r15] stored @9074bf) */
    /* pad to 0x18 */
} e_ring_insert_entry;
/* 907660 slot stride 0x20 (shl $5 @9076ad), push-empty via 8c7430-C. */

typedef struct e_property_entry_476 { /* 9078e0-family alloc (0xa0 via 95ca68 @907909) */
    /* +0x00 head str16 (17ca10 @90793b + 9a1120 @907950), second
       str16 @907a0c/21; ring-link fields [r14+0x18]/[r14+0x10] sighted. */
    uint8_t raw[0xa0];
} e_property_entry_476;
/* ---- s209 addendum (worker-E, 2026-12-10 session 209) ----
   .pdata run 0x140908dd0..0x14090b765 (56 entries, i0=15806, ZERO
   >16 gaps; 14B hole before window start; window end SPLITS the
   90b690 logical at 90b765 -- post-window chunks 90b765..90b8b1
   belong to next window) dispositioned. New E rows (13 entries
   + 1 NOTE = 14 lines): section apply 908dd0 (1342B self, per-hit
   callee G 369560 scene_io_entry_serialize_fields, callers fn
   369740-G keys 'i'/'inputs'); 25B-head dispatchers 909310
   ('node' key, tail G 2e4400 terrain_slot_pos_orient_flags_desc_
   serialize, unw 0x140c6a720) / 90b690 ('data' key, tail G 369740
   scene_io_entry_serialize_fields_alt, starts in-window ends
   post-window); 37B-head vcall dispatcher 90a140 (vcall *0x78,
   unw 0x140caa9b8 SHARED with C 909540 / C-or-I 909790 conflict,
   key 'in1'); property-entry creators 90a380 (506B variant of
   476B family) + 242B/272B 939050-formed pair 90a580/90a860
   (unw 0x140cab014 SHARED) + 476B family members 90a680/90ad30/
   90af10/90b0f0/90b2d0/90b4b0 (unw 0x140cab048 SHARED, ndiff
   24-25; family now 13+ members incl. s208 six + endorsed C
   90a970/90ab50). Endorsed-only: C 909540 (serialise_field_
   match_dispatch), C-or-I 909790 (mod_xml_string_field_read_or_
   default conflict stands), C 9099d0 (serialise_field_find,
   'out1'), C 909c00 (microprocessor property selector
   virtual_40_serialise_items, 'items'/'i' + G 379140 per-child),
   C 90a970/90ab50 (property_output_number/bool_widget_create).
   Unw-sharing groups: 0x140c6a720 (25B pair 909310/90b690),
   0x140caa9b8 (37B trio 909540-C/909790-CorI/90a140-E),
   0x140cab048 (476B family x13+ incl. 506B 90a380 variant),
   0x140cab014 (242B/272B 939050 pair 90a580/90a860 + s208
   9077e0-E/908bd0-C), 0x140cab144 (30B 9099d0-C head shares with
   s208 908480/9086c0-E pair), 0x140caa818 (480B 909c00-C head
   shares with 901ae0-E/906e40-E).
   Chunk discipline: split-chain logicals heads-only mint.
   Resolve s208 open item: 908dd0 window lead dispositioned;
   next entry after window is 90b765 (9B chunk of 90b690 logical)
   -- next session window if claimed. */

typedef struct e_inputs_scene_io_entry { /* 908dd0 per-hit apply (arg key) */
    /* find-leg walks doc[r8+0x30] via +0x58 (fallback 0x140cfe398);
       per-hit callee G 369560 scene_io_entry_serialize_fields. */
    uint8_t raw[0x10];
} e_inputs_scene_io_entry;

typedef struct e_property_entry_939050 { /* 90a580/90a860 alloc (0xa0 via 95ca68) */
    /* +0x00 head str16 (17ca10 + 9a1120), init via UNOWNED 939050
       (@90a5f9/@90a8d9); ring-link fields sighted. */
    uint8_t raw[0xa0];
} e_property_entry_939050;
/* ---- s210 addendum (worker-E, 2026-12-10 session 210) ----
   .pdata run 0x14090b765..0x14090dd48 (56 entries, i0=15862, ZERO
   >16 gaps; 14B holes before 90b8c0/90d120/90d590/90db30 starts;
   window end SPLITS the 90db30 logical at 90dd48 -- post-window
   chunk 90dd48(38B mode1-leg) belongs to next window) dispositioned.
   New E rows (9 entries + 1 NOTE = 10 lines): section applies
   90b8c0 (1666B self, 'components'/'components_bridge' keys fn
   38dee0, per-entry F 90c4c0 x4, int reader 8f36c0 UNOWNED) /
   bf50 (1382B self, 'groups'/'g', per-group 38dee0 x4); dispatchers
   90c700 (37B head vcall *0x78 callee 38dee0-microcomp, unw
   0x140caa9b8) / 90d120 (25B head 'item_data' tail UNOWNED 93d840,
   unw 0x140c6a720) / 90d350 (37B head vcall callee 39f070 scene
   color slot, unw 0x140caa9b8) / 90db30 (29B head 'rope_slot' tail
   2f12e0 vehicle logic slot, unw 0x140ca9b54, logical split at
   window end); property-entry 476B family 90d590/90d770/90d950
   (unw 0x140cab048; family now 16+ members). Endorsed-only:
   F 90c4c0 (serialize_object_entry_c), F 90cee0
   (serialize_object_entry_b, 'microprocessor' keys), E 90c940
   (microprocessor_grid_placed_records_exchange_list, row stands).
   Closes s209 90b690 logical (. .90b8b1: hit tail G 369740, create
   8ed140 x2 + E8 369740, mode1 tail-jmp 369740); head row s209.
   Unw-sharing groups: 0x140caa9b8 (37B: 909540-C/909790-CorI/
   90a140-E/90c4c0-F/90c700-E/90cee0-F/90d350-E -- 7 members),
   0x140c6a720 (25B: 909310/90b690/90d120), 0x140ca9b54 (29B:
   904f60/905c20/905e60/9060a0/908240/90db30 tails 292850/2f0c50/
   2ee7b0/2f0fb0/2de5e0/2f12e0), 0x140cab048 (476B family x16+).
   Chunk discipline: split-chain logicals heads-only mint.
   Resolve s209 open item: 90b690 logical closed; next entry after
   window is 90dd48 (38B chunk of 90db30 logical @90dd69 -> 2f12e0)
   -- next session window if claimed. */

typedef struct e_components_section_entry { /* 90b8c0 per-entry apply */
    /* keys 'type'@0x140ae2564 + 'object'@0x140b91c40; per-entry
       callee F 90c4c0 serialize_object_entry_c; empty-key legs at
       0x140ae18ee (empty string, followed by '%s: %s'). */
    uint8_t raw[0x10];
} e_components_section_entry;

typedef struct e_groups_section_group { /* 90bf50 per-group alloc */
    /* alloc via 95ca68 + init UNOWNED 38fea0 (@90c0a3); per-group
       apply 38dee0 x4; keys 'groups'@0x140b72b5c / 'g'@0x140b86cd0. */
    uint8_t raw[0x10];
} e_groups_section_group;
/* ---- s211 addendum (worker-E, 2026-12-10 session 211) ----
   .pdata run 0x14090dd48..0x140911c66 (56 entries, i0=15918, TWO
   >16 gaps: 210B @90e2ce..90e3a0 (holds NO-.pdata 0x130B-swap fn
   @90e2d0, sighting-only) and 338B @91166e..9117c0 (holds 9110f0-I
   float-compare leg @911670, sighting-only); window end SPLITS
   911b90-G logical after 16B chunk -- continuations 911c76+ next
   window) dispositioned. New E rows (20 entries + 1 NOTE = 21
   lines): 476B property-entry family x13 (90dd70 radar-dropdown +
   90e6d0/90e8b0/90ea90/90ec70/90ee50/90f340/90f630/90f810/90f9f0/
   90fbd0/90fdb0/90ff90, unw 0x140cab048; family now 28+ members);
   507B selector variant 90f140 (unw 0x140cab99c, final vt
   c_ui_properties_element_selector<mm_string> 0x140b88248);
   272B 939630-formed 90f520 (unw 0x140cab014, callee 939630
   sighted); deferred-geometry enqueue pair 90f030 (258B, unw
   0x140ca9a04, two 0x28 events vertex+index vt 0xb6abe8/b6e558 via
   8f4750); voxel-surface inclusion tests 90df50 (39B head+840B+
   15B, logical ..90e2ce, 64B records grow 8e3b40, score gate
   0.025f@bb3e60) / 90e3a0 (34B head+661B+10B, logical ..90e661,
   40B records grow 8e1290, gate 0.25f@bb403c); matrix swap 90e670
   (89B self, unw 0x140c03094); attribute-ring deserialize 911a10
   (381B self, unw 0x140cabc2c, u16 count bound 1..0x8000).
   Endorsed-only: I/H 910170 tech_tree, A/B/J 910730 stream-ring
   (conflict stands), B/I/J 910c70 / B/I 910eb0 vehicle-body-fire
   dispatches (tails 492b10/492bf0), I 9110f0 compartment apply,
   F 9117c0 serialize_object_entry_a, G 911b90 named_map_lookup.
   Closes s210 90db30 logical (..90dd6e: mode1 tail-jmp 2f12e0
   @90dd69); head row s210. Next entry after window is 911c76
   (186B chunk of 911b90-G logical) -- next session window. */

typedef struct e_voxel_surface_inclusion_record64 { /* 90df50 out */
    /* 64B (shl 6) appended via grow 8e3b40 @90e1e1; slot divl-probe
       ring-append idiom shared with 90e3a0 (40B variant). */
    void *elem;              /* +0x00 source container elem */
    double centre[3];        /* +0x08/+0x10/+0x18 elem+0x78/80/88 */
    float score;             /* +0x2c normalized score */
    uint8_t raw[0x14];       /* +0x30..+0x3f zero */
} e_voxel_surface_inclusion_record64;

typedef struct e_voxel_surface_inclusion_record40 { /* 90e3a0 out */
    /* 40B (*5*8) appended via grow 8e1290 @90e5a8. */
    void *elem;              /* +0x00 */
    double centre[3];        /* +0x08/+0x10/+0x18 */
    float score;             /* +0x20 [elem+0x08]/dist */
    uint8_t raw[0x04];       /* +0x24..+0x27 zero */
} e_voxel_surface_inclusion_record40;

typedef struct e_matrix3x4_fields { /* 90e670 swap / gap @90e2d0 */
    /* 90e670: qwords +0/+8/+0x10/+0x18 + dword +0x20 (float via
       xmm2 @90e6bf) swapped between a_rcx/b_rdx.
       Gap fn @90e2d0 (no .pdata, sighting-only): same eb/iom
       idiom at 0x40 stride -- qwords +0..+0x18, dwords
       +0x20..+0x3c -- owner lane decides claim. */
    uint8_t raw[0x28];
} e_matrix3x4_fields;
/* s212 addendum: xml gather/dispatch window 0x140911c76..0x140913d67 (56 entries, ZERO >16 gaps).
   911b90-G logical completion (sighting-only, G row stands): chunks
   911c76(186B unw 0x140cabc94)+911d30(102B unw 0x140cabca8, ndiff=0 vs
   912d00/912f40/913180/9133c0/913600/913840 @0x140911d30 head-bytes identical s212)
   +911d96(5B unw 0x140cabcb8; E9 x2 from 911bb5 @911c3b/@911c5d) +911d9b(50B unw
   0x140cabcc8; E9->4c7030 @911dc8 verified s212); LOGICAL ..911dcd-end (int3 pad
   ..911dd0). Mode [obj+0x20]: ==1 tail-jmp 4c7030 @911dc8; ==0+flag[+0x24]==0
   hash-walk [map+0x30] chain {+0x58 next,+0x10 len,+0x00 bytes} hit -> 4c7030
   @911c58 e8d353bbff verified s212; ==0+flag==1 create 0x60 node via 8ed140
   @911c91/@911ccd + insert [map+0x30/+0x38] head/tail lists @911d30-4a + call
   4c7030 @911d20 e80b53bbff verified s212. Node layout {+0x00 keybuf,+0x08 len0,
   +0x10 len,+0x18/+0x20 parent/q0,+0x28 dword1,+0x30 prev,+0x38 next,+0x40 q0,
   +0x48/+0x50/+0x58 child links} -- G/F lane owns semantics.
   911dd0 xml_gather_authors (1460B self): ctx[+0x20] mode / [+0x24] flag;
   find 'authors'/'author' in tree node {+0x30 child-chain,+0x58 sibling,+0x10
   keylen}; out ring {buf+0,cap+8,head+0xc,count+0x10} 24B elems via 8e1930;
   per-elem 17b550 + 4be150(sighted). 912390 xml_gather_logic_node_links
   (1374B self unw 0x140caaa70 SHARED): same skeleton, 48B elems via 8e5280 +
   2f1470(sighted). 9138e0 xml_gather_links (1159B self): doc[+0x498] mode byte;
   find 'links'/'link'/'id'; 24B elems via 8e1930 + 190a90(sighted).
   Island volume dispatch heads (37B each, unw 0x140caa9b8 SHARED except
   9128f0 unw 0x140cabd18): 9128f0->900f90 (E-row stands) f_island; 912b60->
   2f0b90 (G-row stands) t_island; 912da0->441b10(sighted,NO mint) e_island;
   912fe0->441a30(sighted,NO mint) m_island; 913220->408fe0(sighted,NO mint)
   c_island; 913460->40b2e0(sighted,NO mint) p_island; 9136a0->438790(sighted,
   NO mint) r_island. Callee shapes (heads only s212): 441b10 float @[rcx+0x254],
   441a30 @[rcx+0xec], 408fe0 dword @[rcx+4], 40b2e0/438790 float @[rcx+0] --
   vehicle-component/island lane decides claim; E records shapes only.
   Caller 4c7990 (1934B, unclaimed): seven 'X_island_%u' format keys
   (f/t/e/m/c/p/r @0x140b85b30/85b00/85cc0/85b68/85d10/85cf0/85d60 verified
   s212) + 'transform'@0x140b86c30 -- island serialize owner lane TBD. */
/* s213 addendum: xml gather/dispatch window 0x140913d70..0x140919df0 (56 entries, ZERO >16 gaps;
   sub-16B pads only: 14B @914902..914910, 15B @9164b1..9164c0, int3 pads between selves).
   913d70 xml_gather_links (1649B self): ctx[+0x20] mode / [+0x24] flag; find
   'links'/'link'/'id' in tree node {+0x30 child-chain,+0x58 sibling,+0x10 keylen};
   out ring {buf+0,cap+8,head+0xc,count+0x10} 24B elems via 8e1930; per-elem 17b550 +
   8f7410(sighted). Sibling of 9138e0-E (s212) -- distinct doc-mode byte, do NOT merge.
   9143f0 minerals logical (H/I rows stand, endorsed-inside): 9143f0(446B)+9145ae(239B)+
   91469d(613B) chunks ..914902; 'minerals'/'r' finds; rock ring via 8bb7d0 (H/I
   mineral_rock_ring_push stands). Post-window chunk @914910 is next-head E row.
   914910 xml_field_dispatch_51b7b0_anchor (29B head LOGICAL ..914b4e): key-in-r9
   hash-walk [r8+0x30]; hit/mode1 -> 51b7b0 (sighted, NO mint, UNOWNED); create 0x60
   node via 8ed140 + insert [node+0x30/+0x38] {+0x00 keybuf,+0x10 len,+0x20 parent,
   +0x28 dword1,+0x30 child-head,+0x38 child-tail,+0x50 prev,+0x58 next}. Caller keys
   anchor_a/anchor_b/anchor_0..3 (verified s213). Node layout shared with 916060/
   916290/919a10/919ba0 create arms (s213 dumps).
   914b50 xml_gather_fishes (1358B self): 'fishes'/'f' finds; 48B elems via 8e5280 +
   176860 init + 51cf30 exchange (sighted, NO mint). Trio 9150a0/9155e0/915b20
   (1339B selves): ropes 'r'/nets 'n'/sails 's' child keys; ptr-ring via 8e2260 +
   exchanges 534700/534820/534960 (sighted, NO mint) + allocs 8bb620/8bb560/8bb3b0
   (sighted, NO mint); caller fn 51f890 fans inactive/active x3 (nearest-lea verified).
   916060/916290 25B-head dispatch family (unw 0x140c6a720 SHARED with 909310):
   916060 'attach_state' -> 21b6f0 (sighted, NO mint); 916290 'inventory_data' ->
   26b650 (sighted, NO mint). Heads byte-identical (ndiff=0); chunks ndiff=6/7.
   9164c0 xml_deserialize_pseudo_data_entries (1072B self): mode0 first-empty-child
   walk ([node+0x30] chain, *[rax]==0 && [rax+0x10]==0); per child alloc 0x5e8 via
   95ca68 + ctor 536fc0(F stands) + ptr-ring 8e2260 + 537690(F stands). Caller
   546910-F endorsed. 9168f0 pseudo_data_blob_field_publish (265B self): stack blob
   {+0x30 dword5,-0x30/-0x28/-0x20/-0x18/-0x10 dword1/-0xc byte0} + 0x18 copy via
   95ca68 + 1f7050(F/K stands) + 946ca0(sighted, NO mint) + 8d4cd0(F stands).
   916a00 xml_gather_active_transponders (1374B self unw SHARED): 'active_transponders'/
   'transponder' finds; 48B elems via 8e5280 + 30e7e0(G stands). 916f60
   xml_gather_authors_steam (2077B self): 'authors'/'author' + subfields 'steam_id'/
   'username' x3 arms; 24B elems via 8e1930 + 8f3b80(sighted, NO mint) + 8f7410;
   sibling of 911dd0-E (s212) -- do NOT merge. 917780 xml_gather_vehicle_data
   (1339B self): 'vehicle_data'/'vehicle'; ptr-ring via 548410/5485f0/8ba810
   (sighted, NO mint); sibling of 917cc0-B (endorsed-inside, ndiff=51).
   918200 xml_gather_volcanos (1391B self unw SHARED): 'volcanos'/'volcano' finds;
   per-volcano 5610b0(E stands) + 8ddd00(E stands) + 8f0560(E stands) + 8ee840(E
   stands). Callers incl. E9 tails @929386/@929500 (unclaimed chunks).
   Tail cluster endorsed-inside (E rows stand): 918770/918e00/9194d0 selves with
   in-window callers @919c7d..@91a06d verified s213; 919a10 E/K CONFLICT logical
   (98B+14B+125B+107B+42B ..919b92); 919ba0 E logical split at window end
   (34B+147B+15B+63B+212B+121B ..919df0, mode1 chunk post-window). Next window
   starts 919df0 (58B chunk of 919ba0 logical). */

/* s214 addendum: window 0x140919df0..0x140922eb2 (56 entries, ZERO >16 gaps;
   left edge CONTINUES 919ba0-E logical (919df0 58B mode1 chunk + 919e30-E head 29B +
   chunks 919e4d(156B)/919ee9(44B)/919f15(4B)/919f19(16B)/919f29(185B)/919fe2(102B)/
   91a048(5B)/91a04d(37B) ..91a072-end -- rows stand, endorsed-inside).
   91a080 E/I conflict logical (1985B self, rows stand human/check-in).
   91a850-E logical (173B head unw 0x140c20d24 SHARED + chunks 91a8fd(141B)/
   91a98a(37B)/91a9af(66B) ..91a9f1-end; 'definition'@0x140b0eda0 find; create 0x60
   nodes via 8ed140 x2 + insert [node+0x30/+0x38]; tail -> 5672b0-E @91a9dd --
   endorsed-inside, F-row stands for E tile_definition_exchange_via_definition_node).
   91aa00 ptr_hash_ring_purge_by_singleton_node_flags (31B head unw 0x140c0d8a8;
   LOGICAL ..91ab2b = head + 91aa1f(252B)+91ab1b(16B tail)): ptr hash-ring
   {buf+0,cap+8,off+0xc,count+0x10} elem +0x1ec id, [singleton+0x104] flag mask;
   vcall *0x0 edx=1 destroy, shift-down compact, free-if-empty, shrink-grow
   when count<cap>>1 && cap>0x20. E8 x51 fns 566ac0/566fd0/8149c0.
   Tile_definition exchange selves 91ab30..920fb0 (23 rows, E stands, endorsed-inside;
   sole fan fn 5672b0-E): meshes/physics_objects/physics_meshes/physics_dynamics/
   lights_omni/lights_spot/lights_tube/screens/edit_areas/interactables/
   door_logic_nodes/light_logic_nodes/rotation_logic_nodes/hangar_door_logic_nodes/
   audio_logic_nodes/tile_markers/mission_zones/dynamic_markers/ladders/perches/
   fires/train_tracks/volcano_markers/mineral_rocks.
   921410 xml_gather_links_indexed (1711B self unw 0x140caccbc): 'links'/'l' finds;
   per-link int32 'index' via 8f36c0 default -1, ring via 8e7fa0 (elem stride 4);
   stream mode u16-count guard (count-1)<=0x7fff + 8f3460. Caller 576ae0
   (@576b99 verified s214; fn 576ae0 UNOWNED). Sibling of 913d70-E/9138e0-E --
   distinct 'index' key, do NOT merge.
   921ac0 xml_gather_inventories (480B head unw 0x140caa818; LOGICAL ..921ff8 =
   head + 921ca0(237B create) + 921d8d(619B mode1)): 'inventories'/'i' finds;
   per-inventory 8b9ea0 (sighted, NO mint) + 576c00 (sighted, NO mint, 'c'-keyed
   elem fields via 190ff0/8f36c0) -- reached only via 922ca0-E workbench gate.
   922000 xml_gather_tiles (1824B self unw 0x140caccf8): r9-section dispatch
   ('discovered_tiles'/'purchased_tiles' caller keys @579f17/@579f35 verified
   s214); 'tile' child find; per-tile ptr-ring append 8e2260 + 'value' via
   190ff0 (sighted, NO mint); two caller rings ([rbp-0x20] discovered vs
   [r15+0x160] purchased). Caller 579e60-E (stands, endorsed).
   922720 xml_gather_addon_nodes (1408B self unw 0x140cacd14): 'addon_nodes'/
   'node' finds; per-node 0x30 allocs via 95ca68 + zeroed ptrs + 17b550 +
   ptr-ring 8e2260 + 576ae0 elem exchange (sighted, NO mint; 'pos'@0x140b1278c +
   'tags'@0x140af3078 via 190dc0/8f7410 inside 576ae0). Caller 579e60-E.
   922ca0 xml_field_dispatch_workbench_inventories (25B head unw 0x140cacd74;
   LOGICAL ..922ed5 = head + 922cb9(162B)+922d5b(27B)+922d76(4B)+922d7a(9B)/
   922d83(191B create)+922e42(102B)+922ea8(10B)+922eb2(35B mode1, post-window
   split)): 'workbench' find; hit/create/mode1 -> 921ac0-E (rowed above).
   Chunk 922e42 byte-identical to 919fe2 (ndiff=0 verified s214).
   Next window starts 922eb2 (35B mode1 chunk of 922ca0 logical). */

/* s215 addendum: window 0x140922eb2..0x140927280 (56 entries, ZERO >16 gaps;
   left edge CONTINUES 922ca0-E logical (922eb2 35B mode1 chunk -> 921ac0-E
   @922ed0 -- logical now CLOSED ..922ed5-end, row stands s214).
   922ee0 xml_field_dispatch_579e60_moon (25B head unw 0x140c6a720 SHARED
   25B-head family; LOGICAL ..923101 = head + 922ef9(157B find)+922f96(27B)/
   922fb1(4B)+922fb5(9B)+922fbe(175B create)+92306d(102B)+9230d3(10B)+
   9230dd(36B mode1)): 'moon'@0x140b85050 find via r10-empty @0x140cfe398;
   hit/create/mode1 -> tile_entry_apply_settings_fields 579e60-E. Caller
   chunk-fns 92788a/927a54/927b71 unowned. 102B insert chunk byte-identical
   to 9247e0/926a4d/926c7d + 919fe2/922e42 (ndiff=0).
   923110 xml_gather_fish (1339B self unw 0x140cace90): 'fish'@0x140b99650/
   'f'@0x140ae1f58 finds; per-fish 0x798 alloc via 95ca68 + 592ab0
   playlist_wide_defaults_init-G + ptr-ring 8e2260 into stack ring
   [rsp+0x88] + 517600 elem exchange (sighted, NO mint, UNOWNED) + 8daa40.
   Callers 58eae0-E (endorsed) + 852eb0 cluster + 929837/92994d/929a70
   unowned fragments. Sibling of 914b50-E fishes -- key/elem differ.
   923650 xml_gather_fishing_hotspots (1374B self unw 0x140caaa70 SHARED):
   'fishing_hotspots'@0x140b996c8/'fishing_hotspot'@0x140b99600 finds;
   per-hotspot 40B ring elem (5-qword zero-fill) via 8e1290 grow-40-E +
   58df70 fish_volume_exchange_fields-E + 8daa40. Same caller set.
   923bb0 xml_gather_vars (480B head unw 0x140caa818 SHARED with 921ac0-E;
   LOGICAL ..9240e8 = head + 923d90(237B create) + 923e7d(619B mode1)):
   'var'@0x140b99d20/'v'@0x140b0f9a8 finds; per-var 8b8700 (sighted, NO
   mint, UNOWNED) + 59c320 playlist_install_key_value_pair-G. Caller
   59c4f0-K (endorsed). K-lane save_scene_desc region follows.
   9240f0-K save_scene_desc_consume_table_entry self + labels 9242be/
   9243bd (K rows stand, endorsed-inside; chunks rebuilt @924499/@924563
   sighted).
   924660-K save_scene_desc_consume_g_savedata head + chunks 92467e/
   924727/924730/9247e0/924846/924850 ..924878-end (K row stands,
   endorsed-inside; 'g_savedata'@0x140b9e078 lea @924683; callee
   59c4f0-K @92470b/@9247d0/@924873 verified s215).
   924880-C ui_element_ring_grow_attach self (C row stands, endorsed-inside).
   924970 mission_zone_selector_ctor_mission_zone_type (476B self unw
   0x140cab048 SHARED x8): 0xa0 alloc; vt chain mm_ui_element@0x140b93570 ->
   mm_ui_element_composite@0x140babb70 -> c_ui_element_composite_ext@
   0x140b92b70 -> c_ui_properties_element@0x140aff558 -> final selector
   (RTTI-verified); fields +0x28=1.0f, +0x58=0.22f (0x3e8f5c29),
   +0x5c=0.1f (0x3ccccccd), +0x60=0x80ffffff, +0x68=r9 label; vcall *0x0
   on [parent+0x28], ptr-ring append via 8e2260 into parent+8. Caller
   5cc700-G addon_component_props_text_build (endorsed).
   Octet siblings 924b50/924d30/924f10/9250f0/9252d0/9254b0/925690:
   identical 476B shape, final vt only differs (RTTI: dynamic_object_type /
   character_outfit_category / character_type / item@c_item_data /
   loot_type / animal_descriptor_type / creature_type@c_scene_object_creature);
   distinct caller sites in fn 5cc700-G. Endorsed-inside, NOT rowed s215.
   925870 xml_gather_components (1339B self unw 0x140cacf94):
   'components'@0x140b72b38/'c'@0x140b92810 finds; per-component ptr-ring
   8e2260 + 5cb390 cargo_zone_addon_field_read-G + 5cf640
   spawn_transform_defaults_init-G + 8e5730 ptr_ring_clear-E. Caller
   5cf0f0-G env_mod_spawn_tile_fields_serialize (endorsed).
   925db0 xml_gather_locations (1481B self unw 0x140cacfc8):
   'locations'@0x140ba3618/'l'@0x140b9118c finds; per-location 5cf0f0-G
   exchange + 17b550 + ptr-ring 8e2260 + 8b3e10 (sighted, NO mint,
   UNOWNED). Caller 5cf870-G addon_id_counters_fields_serialize (endorsed).
   926380 xml_gather_scripts (1339B self unw 0x140cad03c):
   'scripts'@0x140ba3a30/'s'@0x140b0f83c finds; per-script 5d2980
   addon_script_id_store_path_fields-G + 5d2850 mission_autosave_ctor
   A/G/I conflict (sighted, conflict cluster) + ptr-ring 8e2260. Caller
   chunks 92a0e9/92a1b3/92a2e2 unowned.
   9268c0 xml_field_dispatch_5cf870_locations (25B head unw 0x140c6a720;
   LOGICAL ..926ae1 = head + 9268d9(157B)+926976(27B)+926991(4B)+
   926995(9B)+92699e(175B)+926a4d(102B)+926ab3(10B)+926abd(36B)):
   'locations' find; hit/create/mode1 -> 5cf870-G. Caller 5d5cb0-G
   file_store_folder_name_fields_serialize (endorsed).
   926af0 xml_field_dispatch_5d5cb0_playlist (25B head unw 0x140c6a720;
   LOGICAL ..926d11 = head + 926b09(157B)+926ba6(27B)+926bc1(4B)+
   926bc5(9B)+926bce(175B)+926c7d(102B)+926ce3(10B)+926ced(36B)):
   'playlist'@0x140ba3cd0 find; hit/create/mode1 -> 5d5cb0-G. Callers
   5d5e10-G addon_script_file_load_and_init + 5d6310-G
   build_addon_holder_from_path (endorsed).
   926d20 H/I missions_global_apply_tracked_fires self (H+I rows stand,
   endorsed-inside; callee 5d68e0-G objective_pos_worldpos_id_fields sighted).
   Next window starts 927280 (369B self) + 927400 (37B head). */

/* s216 addendum: window 0x140927280..0x14092848c (56 entries, i0=16198,
   ZERO >16 gaps, split right edge: 928280-H logical continues past
   92848c through 92848c(10B)+928496(39B) mode1 tail @9284b8 jmp
   926d20-H/I, closing ..9284bd-end OUTSIDE window).
   927280 xml_holder_extract_string_to_aligned_buffer (369B self unw
   0x140cad1c8): stack holder tag=5 @rbp+0x30 + empty str hdr; 15MB
   buffer via crt_aligned_malloc 9b6adc (0xf00000, align 0x10,
   shrink-retry to 0x100000 floor via 9b6ac0); 0x18 node via 95ca68
   wrapping {&holder,buf,size,flag}; 946ca0 (sighted, NO mint, UNOWNED)
   then xml_holder_extract_string 1f6ed0-E (endorsed); async replace
   8d4cd0; frees via 95c65c/9b6ac0. Callers x18: 5ddc50-G, 5ebd20 mega,
   776920, 78ab50, 852eb0 cluster, 855e20 cluster.
   927400 H/I scene_settings_section_dispatch head (37B unw 0x140caa9b8)
   + chunks 927425/9274d6/9274e6/9275a0/927606/92760b ..92763d-end
   (H+I rows stand, endorsed-inside; r9-key find in [r8+0x30];
   hit/create/mode1 -> 5eba00-F/H).
   927640 H/K game_data_settings_entry_dispatch/serialize_game_data_
   section (CONFLICT stands, endorsed-inside) + chunks 927659 'game_data'
   @0x140ba4b60/9276f6/927711/927715/92771e/9277cd/927833/92783d
   ..927861-end -> 297840 config/game_data serializer.
   927870 H tiles_settings_entry_dispatch head (26B unw 0x140cad2f8) +
   chunks 92788a/927984/92798d/9279a7/927a54/927b71 ..927bf9-end
   (H row stands, endorsed-inside; 'tiles'@0x140ba4b20; per-tile
   0x270-stride elem + seed get 8f36c0 + 579e60-E settings + 922ee0-E moon).
   927c00 F/H scene_serialize_section_vehicles/vehicles_settings_entry_
   dispatch (CONFLICT stands, endorsed-inside) + chunks 927c19 'vehicles'
   @0x140b92498/927cb6/927cd1/927cd5/927cde/927d8d/927df3/927dfd
   ..927e21-end -> 5571f0 (sighted, NO mint, UNOWNED).
   927e30 F/H scene_serialize_section_dynamics/dynamics_settings_entry_
   dispatch head (30B unw 0x140cab144) + chunks 927e4e 'dynamics'
   @0x140ba4d38/927ef7/927f00/927fb0/928016/928020 ..928048-end
   (CONFLICT stands, endorsed-inside) -> 546910-F ring1.
   928050 H/I weather_settings_entry_dispatch(+_thread) (CONFLICT
   stands, endorsed-inside) + chunks 928069 'weather'@0x140b5c978/
   928106/928121/928125/92812e/9281dd/928243/92824d ..928271-end
   -> 2c3160-H weather_override fields.
   928280 H missions_global_settings_entry_dispatch (H row stands,
   endorsed-inside) + chunks 928299 'missions_global'@0x140ba4b98/
   92833f/92835a/92835e/928367/928426 + 92848c/928496 (out-window)
   ..9284bd-end -> 926d20-H/I missions_global_apply_tracked_fires.
   Next window starts 92848c (10B chunk) + 928496(39B) + 9284c0 (25B head). */

/* s217 addendum: window 0x14092848c..0x140929758 (56 entries, i0=16254,
   ZERO >16 gaps, split right edge: 929730-H wildlife logical continues
   past 929758 through 929758(204B)+929824(19B) mode1 tail @929837..
   9298a5 OUTSIDE window; next window starts 929758).
   92848c(10B)+928496(39B) chunks CLOSE 928280-H missions_global
   logical ..9284bd-end (mode1 tail-jmp @9284b8 -> 926d20-H/I).
   9284c0-H/I ocean_settings_entry_dispatch 25B head (unw 0x140c6a720)
   + chunks 9284d9 'ocean'@0x140ba4d78/928576/928591/928595/92859e/
   92864d/9286b3/9286bd ..9286e1-end -> 2bca60-H ocean_apply_tsunami_fields.
   9286f0-H tech_tree_settings_entry_dispatch 25B head (unw 0x140cacd74)
   + chunks 928709 'tech_tree'@0x140ba4d58/9287ab/9287c6/9287ca/9287d3/
   928892/9288f8/928902 ..928925-end -> 910170-H tech_tree_apply_active_research.
   928930-H/I cargo_settings_entry_dispatch self (1339B unw 0x140cad680;
   'cargo'@0x140ba4de0/'zone'@0x140b92fb8; per-zone 5cfa20-H ctor +
   5cfc10-H apply_fields + 8b38d0-E hash_container_clear_ptr_elems).
   928e70-H ropes_settings_entry_dispatch 25B head + chunks 928e89/
   928f26/928f41/928f45/928f4e/928ffd/929063/92906d ..929091-end
   -> 51f890 (sighted, NO mint, UNOWNED ropes fan).
   9290a0-H env_data_settings_entry_dispatch 25B head + chunks 9290b9/
   929156/929171/929175/92917e/92922d/929293/92929d ..9292c1-end
   -> 310b10-H/I env_data_apply (endorsed; previously carried UNOWNED
   env hub -- corrected s217).
   9292d0-H volcano_manager_settings_entry_dispatch 25B head (unw
   0x140cacd74) + chunks 9292e9/92938b/9293a6/9293aa/9293b3/929472/
   9294d8/9294e2 ..929505-end -> 918200-E xml_gather_volcanos (endorsed).
   929510-H/I mineral_manager_settings_entry_dispatch head (30B unw
   0x140cab144) + chunks 92952e 'mineral_manager'@0x140ba4f90/9295d7/
   9295e0/929690/9296f6/929700 ..929729-end -- vcall-based dispatch
   (*0x0 @9295be/@929683; mode1 jmp *(%rax) @929726; distinctive).
   929730-H wildlife_settings_entry_dispatch head (40B unw 0x140cad8bc;
   'wildlife'@0x140b51590) -- logical continues OUT-of-window via
   929758 chunk -> 8bb0c0 (sighted UNOWNED) + fish_uid get 8f36c0 +
   923110-E fish + 923650-E fishing_hotspots (endorsed).
   All eight window heads E8-called from fn 5eba00-H
   settings_section_apply_dispatcher (sites @5ebb33..@5ebbd7 verified).
   Next window starts 929758 (204B chunk of 929730-H logical). */

/* s218 addendum: window 0x140929758..0x14092ba68 (56 entries, i0=16310,
   ONE >16 gap: 0x14092b1c2..0x14092b1f0 len=46 after 92b0c0-C -- int3 pad
   + no-.pdata float tail @92b1d0 movsd/cvtss2sd/jmp 0x1409bc920, CRT
   fragment NOT a function; right edge CLEAN: last entry 92b9c0 168B self
   ends 92ba68, next entry 92ba70 fresh).
   929758(204B)+929824(19B) chunks CLOSE 929730-H wildlife logical
   ..9298a5-end (mode1 chunk 929a70(185B) + create arm @92989a; chunks
   929837/9298a5/92994d are INSIDE the logical -- s215/s217 "unowned
   tile-load fragments" CORRECTION: they are wildlife chunks).
   929b30-H oil_spill 25B head + chunks 929b49/929be6/929c01/929c05/
   929c0e/929cbd/929d23/929d2d ..929d51-end -> 312750-B/H/J
   terrain_heightfield_oil_config_serde.
   929d60-H test_location head (38B) + chunks 929d86/929e85/929e94/
   929eae/929fc4/92a03d ..92a0cc-end -> 8fe900-E xml_save_int_list_apply
   x3 lists 'vehicle'/'object'/'zone' -> [rbx+0x110/0x128/0x140].
   92a0d0-H scripts 25B head + chunks 92a0e9/92a18b/92a1a6/92a1aa/
   92a1b3/92a272/92a2d8/92a2e2 ..92a305-end -> 926380-E xml_gather_scripts.
   92a310+92a350+92a386+92a597+92a5b7+92aa27+92aa7d = ONE logical
   world-transform/tween fn (UNOWNED sighted-only, NO mint; ring hdr
   @r8+0xa0 {arr+0,mod+8,head+0xc,count+0x10} 32B stride; float [rsi+0xd0]
   ease clamp 0.75f..4.0f step 0.01f; quat slerp via 8f2da0/17b0c0/17af50 +
   vcall *0x0 @92a783/@92a8bb; UNOWNED 1a6d30 apply x2; callers fn
   5ef220-G world_sim_ring_scan x5).
   92aaa0+92aacc+92ac33 = ONE logical ring-consumer (UNOWNED sighted-only;
   E8 x2 fn 5ef420-G world_sim_step_aux_dispatch; UNOWNED 2b8d80 x1;
   writes [rax+0x400..0x430]).
   92ac60(57B) swap-two-doubles leaf (UNOWNED sighted-only; caller fn
   7e57d0 vehicle_editor_slot7_render_pass).
   92aca0-C ui_list_append_and_layout self (endorsed).
   92ad80-H ui_ring_push_child_no_attach self (endorsed).
   92aed0-C/I workshop_view_item_register(_thread) CONFLICT (endorsed).
   92b070(71B) ptr-ring push leaf (UNOWNED sighted-only; callers fn
   7a2e40 c_game_state_simulation::virtual_8 x9).
   92b0c0-C graphics_texture_bucket_entry_create_pair_a self (endorsed).
   92b1f0-B render_draw_mesh_indexed_c self (endorsed).
   92b2c0(178B) render-sibling self (UNOWNED sighted-only; caller fn
   6d4de0 render_submit_pass).
   92b380-H/I mesh_draw_ring3a8_single_attrib(_thread) CONFLICT (endorsed).
   92b450(235B)/92b540(226B) render-submit selves (UNOWNED sighted-only;
   caller fn 6d4de0 render_submit_pass).
   92b630-B/H/I/J render_draw_mesh_indexed_b/mesh_draw_instanced_uniform_
   block(_thread) CONFLICT (endorsed; 'instance_data' chunk-1000 loop).
   92b7d0-C ui_element_register_append_slot128 self (endorsed).
   92b850(359B) string-copy/field-mirror self (UNOWNED sighted-only;
   callers fn 702ea0 mm_server_browser; UNOWNED 9327c0 sole-E8 helper).
   92b9c0(168B) name-lookup self (UNOWNED sighted-only; ring @rcx+0x330
   16B stride; memcmp 9a1850).
   All three new settings heads (929b30/929d60/92a0d0) E8-called from fn
   5eba00-H @5ebbee/@5ebc05/@5ebc1c (18-head fan complete).
   Next window starts 92ba70. */
/* s219 -- tile elem exchange field maps (576ae0/576c00 bodies). Plain C; offsets in comments. */
struct e_tile_elem_pos_tags_576ae0 {           /* 576ae0 elem (rcx=rbx); doc rdx, ctx r8=rdi, key r9=rsi */
    float32_t pos_xy[2];                      /* +0x00/+0x04: zero-skip test @576b1d-32, 'pos' 0x140b1278c write via 190dc0 */
    uint8_t _pad08[0x18];                     /* +0x08..0x1f: links subobject tail passed to 921410 @576b8a (elem+8) */
    pw_msvc_string tags;                      /* +0x20: 'tags' 0x140af3078 via 8f7410 @576bb5/bd0 (str16 temp @rsp+0x30) */
};
struct e_tile_elem_c_fields_576c00 {          /* 576c00 elem (rcx=rdi); ctx r8=rbx, key r9=rsi */
    int64_t c_i64;                            /* +0x00: 'c' 0x140b92810 qword leg (190ff0 @576c61 / stream >=8 @576c6d-98) */
    int32_t c_i32;                            /* +0x08: 'c' dword leg (8f36c0 @576cc4 / stream >=4 @576cd0-cf9) */
    int32_t pad0c;                            /* +0x0c: (unused in dump) */
    int32_t u_i32;                            /* +0x34: 'u' 0x140b0f820 (8f36c0 @576d25 / stream @576d31-5a) */
    int32_t p_i32;                            /* +0x38: 'p' 0x140b0f804 (8f36c0 @576e75 / stream @576e81-eaa) */
    float32_t d_f32;                          /* +0x150: 'd' 0x140b92854 (8f3de0 @576d98 / stream @576da4-dce) */
    float32_t j_f32;                          /* +0x154: 'j' 0x140b0f768 (8f3de0 @576e0e / stream @576e1a-e49) */
    /* mode leg skipped when: mode0 && ctx+0x24==1 && field==0 (ucomiss jp/jne chain);
       mode1 && remaining < size. ctx: +0x10 stream, +0x18 doc, +0x20 mode, +0x24 create-flag. */
};
/* s221 -- vec-field codec ctx + helper signatures + loaded-tile struct. Plain C; offsets in comments. */
struct e_xml_field_ctx_190dc0 {               /* ctx rcx for 190dc0/190ff0/1911f0/191470 */
    uint8_t _pad00[0x30];                     /* +0x00..0x2f */
    void* node;                               /* +0x30: chain head {name@+0 len@+0x10 else sentinel 0x140cfe398, next@+0x58} walk @190e30/191050/191260/1914e0 */
    uint8_t _pad38[0x460];                    /* +0x38..0x497 */
    uint8_t mode498;                          /* +0x498: ==0 read (find, default on miss) / !=0 create (node+link then same setters) cmpb @190dd6/191009/191206/191486 */
    /* stack arg20 = &default(s): vec2f float[2] @[rsp+0x80]->xmm0/[+4]=eax mov @190e73-88; vec2i int32[2]; vec3f float[3]; vec3d double[3] movsd @191523-41.
       setters: float 0x1408f3de0 keys 'x'@0x140ae0aac/'y'@0x140ae0ab0/'z'@0x140b86c68 (1911f0 only; 190dc0/190ff0 x/y only);
       int 0x1408f3920 (190ff0); double 0x1408f40d0 (191470). */
};
struct e_loaded_tile_575c50_wrap {            /* 0x3f0 heap wrapper alloc @5760f0 (95ca68), tiledef subobj @+0x10 */
    pw_msvc_string name;                      /* +0x00: str16 (alloc 17ca10 @576114, name init, [wrapper+8]=edi id @576252) */
    int32_t id_dword;                         /* +0x08: edi @576252 (name len/id from [rsp+0x58] @576279 path) */
    void* tiledef;                            /* +0x10: ctor 0x140565160 @576134 (leaf) */
    uint8_t _pad18[0x288];                    /* +0x18..0x29f: exchange zone (exchange_volcano etc.) */
    void* dests[7];                           /* +0x2a0..0x308: zeroed @57613a-95; 7 of 11 dests (564260 copies below at steps) */
    /* shallows[4] @+0x310 (0x10=16 entries x4 via 95c9f8 @5761bf, dtor 0x14008fce0, ctor 0x1402ad2b0)
       contours[10] @+0x350 (0x10 ea, x10 via 95c9f8 @5761e4); 11 copies 564260 dests +0x2a0..0x340 step 0x10 @5763e5-4d6; 10x 564670 contours @5764f0-50a src step 0x18. */
};
struct e_spatial_hash_elem_576ed0 {           /* 0x180=384B elem, ring @rcx {buf@+0 cap@+8 head@+0xc count@+0x10} */
    int32_t key0;                             /* +0x00: rbx=rdx key (packed gx<<32|gy from script-tile callers); hit cmp [elem]==rbx @576f23 */
    int32_t key1;                             /* +0x04: [rsp+0x4c] stack key; hit cmp @576f27 */
    int32_t field_08;                         /* +0x08: default 100 (0x64) @576fbc on insert */
    int32_t field_14c;                        /* +0x14c: 0 on insert @576f8c */
    float32_t field_150;                      /* +0x150: 250.0f (0x43fa0000) @576fc7 on insert; script slot83 reads *[+0x150]*10.0f */
    float32_t field_154;                      /* +0x154: 200.0f (0x43480000) @576fd1 on insert; slot83 reads *10.0f */
    void* ptr_158;                            /* +0x158..0x178: zeroed ptrs @576f96-fab */
    /* zero window 0x144B @576f87 (9a0e90) on insert; grow via 0x1408eb6c0 resize_384 @576f50 (E s196). */
};
struct e_tile_template_entry_576ff0 {         /* out struct filled by 576ff0 (555B) */
    void* lookup_elem;                        /* +0x00: bare-elem result of 0x140576720 lookup by '<name>.xml' @577194-99 (mov (%r15) from rax) */
    int32_t id_dword;                         /* +0x08: *[stack50] deref @57702b (id slot) */
    pw_msvc_string name;                      /* +0x10: str16 name (reserve+memcpy @577041-5a, len from [name+0x08]) */
    uint8_t flag20;                           /* +0x20: stack byte [rbp+0x58] @577060 */
    uint8_t flag21;                           /* +0x21: [rbp+0x60] @577068 */
    uint8_t flag22;                           /* +0x22: [rbp+0x68] @577070 */
    int32_t type24;                           /* +0x24: edi r9d @577078 (2/4/6/15 per caller 584a80) */
};
/* s222 -- script-ops named-ring resolvers + addon 'c' dispatch ctx + locale singleton + octet ctor. Plain C; offsets in comments. */
struct e_script_named_ring_92ba70 {          /* host rcx; ring sets (buf/cap/head/count) on host */
    uint8_t _pad00[0x318];
    void* buf_318;                            /* +0x318: 92bd30 ring (cap@+0x320 head@+0x324 count@+0x328) */
    uint8_t _pad320[0x58];
    void* buf_378;                            /* +0x378: 92ba70 ring (cap@+0x380 head@+0x384 count@+0x388) */
    uint8_t _pad380[0x10];
    void* buf_390;                            /* +0x390: 92bbd0 ring (cap@+0x398 head@+0x39c count@+0x3a0) */
    uint8_t _pad398[0x10];
    void* buf_3a8;                            /* +0x3a8: 92bb20 ring (cap@+0x3b0 head@+0x3b4 count@+0x3b8) */
    uint8_t _pad3b0[0x28];
    void* buf_3d8;                            /* +0x3d8: 92bc80 ring (cap@+0x3e0 head@+0x3e4 count@+0x3e8) */
    /* 16B entries {id@+0, obj@+8}; obj {name_ptr@+0xa8, name_len@+0xb0}; key {ptr@+0, len@+8}; memcmp 9a1850. */
};
struct e_addon_c_dispatch_ctx_92d830 {       /* ctx rcx=r15 for 92d830 logical */
    uint8_t _pad00[0x18];
    void* doc_ctx;                            /* +0x18: [ctx+0x18]+0x60 = doc subctx in create path @92d901 */
    int32_t mode20;                           /* +0x20: ==0 read/create split @92d838; ==1 -> mode1 jmp 5cb390; other -> ret */
    uint8_t create_flag24;                    /* +0x24: cmpb @92d85a (0=read find, !=0=create node) */
    /* node arg r8=rdi {chain_head@+0x30, chain_tail@+0x38}; key 'c'@0x140b92810; stack20 = ctx ptr for mode1. */
};
struct e_locale_singleton_holder_930460 {    /* holder rcx=r14 for 930460 (twin 9308a0: globals 0xcfe3c8/0xd07990, alloc 0x30) */
    uint8_t _pad00[0x08];
    void* facet_obj;                          /* +0x08: {buf@+0x10, len@+0x18} slot array; fallback [0x140d02040] idx, global [0x140cfe3d8] default; counter [0x140ce6460] */
    /* facet vt chain: 0xa98540 -> 0xa98560 -> 0xa99a08 (slot1 16a660); ctor 95deac, dtor-chain 16a5c0. */
};
struct e_properties_selector_octet_924970 {  /* 0xa0 alloc via 95ca68 @924999; shared vt chain */
    void* vtable_mm_ui_element;               /* +0x00: 0x140b93570 (TD .?AUmm_ui_element@@) */
    float32_t field_28;                       /* +0x28: 1.0f @924a18 */
    int32_t id_58;                            /* +0x58: 0.22f-approx bits (0x3e8f5c29) @924a60 */
    int32_t field_5c;                         /* +0x5c: 0.1f (0x3ccccccd) @924a67 */
    uint32_t color_60;                        /* +0x60: 0x80ffffff @924a6e */
    void* label_68;                           /* +0x68: r9 label ptr @924a7f */
    /* +0x70-ish final vt per enum (octet s222): 924970 selector<e_mission_zone_type> @aea8a8;
       924b50 dropdown<e_dynamic_object_type> @af7298; 924d30 dropdown<e_character_outfit_category> @afe738;
       924f10 selector<e_character_type> @b50bc8; 9250f0 dropdown<e_item@c_item_data> @b7ddd8;
       9252d0 selector<e_loot_type> @b55700; 9254b0 dropdown<e_animal_descriptor_type> @b5f6c0;
       925690 dropdown<e_creature_type@c_scene_object_creature> @af5110. */
};
/* s223 -- locale singleton twins + wide-string reserve + RB-tree {0x60/0xc0} + callback/log holder offsets + collate vt slots. Plain C; offsets in comments. */
struct e_locale_singleton_holder_9308a0 {    /* holder rcx=r14 for 9308a0/930460/9321c0 */
    uint8_t _pad00[0x08];
    void* slot_arr;                         /* +0x08: {buf@+0x10, len@+0x18, flag@+0x24, name@+0x28/+0x30} 930460-style; 9321c0 adds error-code msg via 174400 */
    /* globals: 930460 {0xcfe3d8 pub, 0xd02040 idx}, 9308a0 {0xcfe3c8 pub, 0xd07990 idx}, 9321c0 {0xcfe3d0 pub, 0xd02048 idx}; counter [0x140ce6460] SHARED all three. */
};
struct e_collate_char_vt_932980 {            /* std::collate<char> vt 0x140a9ac60 (COL 0x140bd23f0) */
    void* slot0_93b880;                     /* +0x00: 0x14093b880 (unowned) */
    void* slot1_16a660;                     /* +0x08: 0x14016a660 (unowned) */
    void* slot2_16a670;                     /* +0x10: 0x14016a670 (unowned) */
    void* slot3_do_equals_932ad0;           /* +0x18: 932ad0-E claimed s223 (bool adapter via 963cd0) */
    void* slot4_do_compare_9329c0;          /* +0x20: 9329c0-E claimed s223 (append-range compare) */
    void* slot5_do_hash_932980;             /* +0x28: FNV-1a64 @932980 NO-.pdata gap fn (sighted s223, NOT claimed) */
    /* +0x30: 0x140bbb0f0 (data?), +0x38: 0x14095f6fc (unowned) */
};
struct e_rb_node_common_931fd0 {             /* RB-tree nodes 931fd0/932080/932130/9323e0 */
    void* key_or_left;                      /* +0x00: next/left link ([rbx] walk target) @932172/@932412 */
    void* right_08;                         /* +0x08: [node+8] holder link @932001/@9320ad */
    void* left_10;                          /* +0x10: subtree root walked @932160/@932400 (recurse) */
    uint8_t sentinel_flag_19;               /* +0x19: ==0 live / !=0 sentinel @93214b/@932009 (cmpb $0,0x19) */
    /* 0x60-node (932130): {str@+0x20, str@+0x40} two std::string; total 0x60 B. */
    /* 0xc0-node (9323e0): {str@+0x20,+0x40,+0x60,+0x80,+0xa0} five std::string; total 0xc0 B. */
};
struct e_wide_string_hdr_931e60 {           /* wide {buf@+0, len@+0x10, cap@+0x18}; u16 elems; SSO cap 7 */
    wchar_t* buf;                           /* +0x00 */
    uint8_t _pad08[0x08];
    uint64_t len;                           /* +0x10 */
    uint64_t cap;                           /* +0x18 */
};
struct e_callback_holder_9325d0 {           /* copy-assign 9325d0 / dtor 9324e0 / copy-ctor 9327c0 / dtor-body 932740 */
    /* str@+0x00 (172fb0 assign; 9325d0 also reads [src+0x18]<16 SSO-unwrap) */
    /* scalar@+0x20 ([dst+0x20]=[src+0x20] dword @93260c) */
    /* str@+0x28, map-elem@+0x48 (8d6dc0-E), str@+0x58, str@+0x78 (all 172fb0 assigns) */
    /* scalar@+0x98, str16ptr@+0xa0 (8d6c40-E swap), ios-subobj@+0xc0.. (9324e0 vt retargets; [obj+0xd0] chain), */
    /* owned@+0x118 (9325d0 vcall0 copy), bytes@+0x120/0x121, subobj@+0x130 (9324e0 1c4050 init), */
    /* released-triple: [obj+0x80]+0x38, [obj+0x40]+0x38, [obj]+0x38 (9324e0 *0x20 releases) */
};
struct e_log_sink_holder_932860 {           /* clear 932860 + subs 932910/932930/932960 */
    /* vec4@+0x08 (8ec940-E align4), vec16@+0x28 (8ec8e0-E align16) */
    /* subobj@+0x40 {vec4@+0x08, vec16@+0x28} (932860 clears obj+0x48/+0x68; 932910 clears obj+0x20-sub) */
    /* buf3@+0x80 {begin@+0x80, mid@+0x88, end@+0x90} aligned-free (932860) */
};
/* s224 -- properties-element ctor fields (0.28f/0.025f/1.0f) + RB-tree rebalance node (+0x18 color) + string/vec {buf,len,cap} headers + collate slot0 + numpunct facet fields + rapidxml node fields. Plain C; offsets in comments. */
struct e_properties_element_ctor_939050 {      /* 939050 dropdown_unsigned / 93a920 selector_unsigned twins */
    void* vtbl_mm_ui_element;                 /* +0x00: 0xb93570 -> 0xbabb70 -> 0xb92b70 -> 0xaff558 -> final */
    /* +0x08/+0x10 zeroed, +0x18 dword 0, +0x1c word 1, +0x1e byte 0, +0x20 qword 0 */
    float one_28;                             /* +0x28: 1.0f (0x3f800000) @939095/@93a965 */
    /* +0x30 subobj {ptr@+0x30, +0x38, dword@+0x40} zeroed @9390af-b6 */
    /* +0x48 word / +0x4a dword from stack temp @9390b9-c1 */
    /* +0x50 qword 0 @9390ce/@93a99e */
    float f58;                                /* +0x58: 0.28f (0x3e8f5c29) */
    float f5c;                                /* +0x5c: 0.025f (0x3ccccccd) */
    uint32_t flags60;                         /* +0x60: 0x80ffffff */
    void* label_68;                           /* +0x68: r8 (label ptr) @9390fb/@93a9cb */
    /* +0x70 pw_str16 {buf@+0x70, len@+0x78?, cap@+0x80?} reserve+copy @939107-26; +0x90/+0x98 zeroed */
};
struct e_rb_node_rebalance_ad20 {              /* 93ad20 insert-rebalance */
    void* left_00;                            /* +0x00: left child @93ad77 */
    void* right_08;                           /* +0x08: right child / parent link @93ad3a */
    void* left2_10;                           /* +0x10: insert slot (right-child target @93ad67) */
    uint8_t color_18;                         /* +0x18: 0 red / 1 black -- walk cmpb $0,0x18 @93ad89 */
    uint8_t nilflag_19;                       /* +0x19: nil-check byte @93ade0/@93ae56 */
    /* tree head {left@+0x00, min@+0x08, max@+0x10, size@+0x08-of-tree} -- [tree+8]++ @93ad2a (size at head+8) */
};
struct e_string_hdr_afa0_b6e0 {                /* narrow/wide {buf@+0x00, len@+0x10, cap@+0x18} */
    void* buf_or_sso;                         /* +0x00: heap ptr if cap>=thresh else inline SSO buffer */
    uint8_t _pad08[0x08];
    uint64_t len;                             /* +0x10: length in elems (u8 for b6e0/bbc0, u16 for b400) */
    uint64_t cap;                             /* +0x18: capacity; SSO thresh 0xf (u8) / 7 (u16) */
};
struct e_u64_vec_b010 {                        /* 93b010 push_back {begin@+0x00, end@+0x08, cap@+0x10} 8B elems */
    uint64_t* begin;                          /* +0x00 */
    uint64_t* end;                            /* +0x08: newbuf stored here on grow @93b184 */
};
struct e_vec16_bbad0 {                         /* 93bad0 resize {begin@+0x00, end@+0x08, cap@+0x10} 16B elems */
    /* elem 16B: sar/shl $4 @93baf2/@93bafb; [str+8]=begin+pos*16 shrink @93bb02 */
};
struct e_collate_char_vt_b880 {                /* std::collate<char> vt 0x140a9ac60 */
    void* slot0_dtor_b880;                    /* +0x00: 93b880-E claimed s224 (scalar deleting dtor) */
    void* slot1_16a660;                       /* +0x08: 0x14016a660 (unowned) */
    void* slot2_16a670;                       /* +0x10: 0x14016a670 (unowned) */
    void* slot3_do_equals_932ad0;             /* +0x18: 932ad0-E s223 */
    void* slot4_do_compare_9329c0;            /* +0x20: 9329c0-E s223 */
    void* slot5_do_hash_932980;               /* +0x28: FNV-1a64 @932980 NO-.pdata (sighted s223) */
    /* +0x30: 0x140bbb0f0 (data?), +0x38: 0x14095f6fc (unowned) */
};
struct e_numpunct_facet_be40 {                 /* 93be40 numpunct ctor / 93bfc0 clear */
    void* vtbl;                               /* +0x00: 0xa99a68 (numpunct<char>) @9625dd caller-side */
    /* +0x08: dword 0 @9625d9 caller-side */
    char* str10;                              /* +0x10: copy(name) @93bef0 */
    uint8_t sep18;                            /* +0x18: decimal sep ('.' or [loc+0]) @93bf7e/@93bf8c */
    uint8_t sep19;                            /* +0x19: thousands sep (',' or [loc+8]) @93bf82/@93bf93 */
    char* str20;                              /* +0x20: copy('false' len6 @0x140ae2224) @93bf31 -- locale slot literal, sighted */
    char* str28;                              /* +0x28: copy('true' len5 @0x140ae221c) @93bf70 */
};
struct e_rapidxml_node_bff0 {                  /* 93bff0 skip / 93c106 alloc leg */
    /* node from 8ed140-C reserve(0x60): {+0x00:0, +0x08:start-ptr, +0x18:len, +0x20:0, +0x28:3 (type?), +0x30:0, +0x40:0} @93c14d-79 */
    /* cursor input *rdx advanced in place; error text 'unexpected end of data'@0x140b52050 -> 1904d0+9a1020-C throw */
};
/* ---- s225 addendum (worker-E, 2026-12-10 session 225) ---- */
/* Window 0x14093c345..0x14093fa66 (65 .pdata entries i16550..i16614) dispositioned.
   Head 93c345 rapidxml_throw_triple shares unw 0x140caed40 with s224 93c18d.
   Xml serialise tree-walk logical 93c3b0-C: {head 15B + dispatch 35B + body 376B
   + tails 16B/86B}; jump table @0x14093c5a0 (8 entries pefile-verified s225:
   0->93c3f3 list-walk recurse, 1->93c43b 94c480-C, 2->93c45b indent+escape,
   3->93c4d2 94c7f0, 4->93c506 94cc30-C, 5->93c4ec 94ca90-C, 6->93c520 94ce10,
   7->93c53a 94d090-C). Node: {+0x08 name-ptr, +0x10 name-len, +0x18 str-end,
   +0x20 parent, +0x28 type-dword, +0x30 first-child, +0x38 last-child,
   +0x40 tail, +0x48 ?, +0x50 prev, +0x58 next}. */
struct e_xml_node_links_c3b0 {
    void* f00;
    char* name;            /* +0x08 ([node+8] value-ptr; fallback 0x140cfe398) */
    void* f10;
    void* str_end;         /* +0x18 (name+len) */
    void* parent;          /* +0x20 */
    int32_t type;          /* +0x28 (switch 0..7) */
    void* f2c;
    void* first_child;     /* +0x30 */
    void* last_child;      /* +0x38 */
    void* tail40;          /* +0x40 */
    void* f48;
    void* prev50;          /* +0x50 */
    void* next58;          /* +0x58 */
};
/* Locale guards 93c710/93c8c0: stack ctx built from globals
   {0x140d1cc70 (c710, handler 0x140d1cc78) / 0x140cff590 (c8c0, handler
   0x140cff598)}; null-gate -> ret 0. Fields copied: +0x20->[-8], +0x28->[+4],
   (+0x0c>>3)&1->[+8], +0x24 resize-count via 93bad0-E. Tails 9492c0/94d410 unowned. */
/* HTTP dispatch 93ca70: req {+0x38 chunk-ctx}; status *[r14]: 0x19f gzip/
   deflate/br reject, 0x1f4 probe-fail; Content-Encoding header via 1c5d40. */
/* Atlas logical 93cd70-C: gate byte[obj+0x498]==0 -> find walk [r8+0x30]
   via +0x58 matching 'atlas'@0x140b911cc {buf@+0,len@+0x10}; create 0x60 node
   via 8ed140-C {[rax]=buf,[+0x10]=len,[+0x28]=1} linked {[rsi+0x30/0x38]}. */
/* Int-field family (cff0 key / d240 mouse / d490 pad / dbd0 third_person /
   de10 antialiasing-A / e050 fps-A/I / e290 window-A / e4d0 palette-A /
   e710 blood-A / e950 particles-A / ec80 physics_material / eed0 grid-CI /
   f120 type-BIJ / f380 behavior / f5d0 marker_type / f820 icon): head 248-281B
   (SHARED unw 0x140caefa8) + write mid 243-251B + link tail 71B. Skeleton:
   if [ctx+0x498]==0 read via 8da990 find + 9b7964 parse + [doc+0x30] walk
   via +0x58, miss -> default ([rsp+0xd0] stack arg, dbd0 variant: xor eax=0);
   else if *[out]!=default create node {key via 8ed140-C, '%lld' via 0923b0,
   value via 8ed140-C, node via 8da900} linked {+0x20 parent,+0x28 prev,
   +0x30/+0x40 head,+0x48 tail}. Write keys are the head literals above
   (all pefile-verified s225). */
/* Item applier 93d840 (908B): out {+0x00 item int, +0x04 oxygen float,
   +0x08 uses int, +0x0c is_active bool, +0x0d..0x10 color vec4-i32,
   +0x14 vehicle_inventory_id int, +0x18 is_suppressed bool}; ctx {+0x10 stream,
   +0x18 doc, +0x20 mode, +0x24 skip-if-default flag}. */
struct e_xml_item_record_d840 {
    int32_t item;              /* +0x00 'item'@0x140b1c0f4 via 8f3920 */
    float oxygen;              /* +0x04 'oxygen'@0x140b9ffa8 via 8f3de0 */
    int32_t uses;              /* +0x08 'uses'@0x140b520ec via 8f3920 */
    uint8_t is_active;         /* +0x0c 'is_active'@0x140b60120 via 192ce0 */
    int32_t color;             /* +0x0d..0x10 'color'@0x140b88b9c via 191e10 (sentinel -1) */
    int32_t vehicle_inventory_id; /* +0x14 'vehicle_inventory_id'@0x140b52138 via 8f36c0 */
    uint8_t is_suppressed;     /* +0x18 'is_surpressed'@0x140b52110 via 192ce0 */
};
/* Gap helpers NO-.pdata sighting-only (no rows minted): 93cf11..93cff0 float
   helper {divss/scale 7.5625 @0x140bb4a30, thresholds f64 0.3636 @0x140bb4540 /
   f32 0.7273/0.9091, offsets -0.5455/-0.8182/-0.9545, polys 0.75/0.9375/0.9844};
   93d6e0..93d784 pair-exchange helper {8B pair [rdx]/[rdx+8] + 4B [rdx+0x10]
   stream exchange avail-gated @93d6ec/@93d721/@93d751, flag [rcx+0x14]}. */
/* Int-field continuation (s226): keys loot_type@0x140b5fbf8 (fa70, 582B
   stack-dflt [rsp+0xd0]) / fluid_type@0x140b5fc20 (fcc0, 566B default-1
   mov eax,1 @93fda5) / mode@0x140b62798 (ff00, 582B stack-dflt) /
   use_case@0x140b64418 (a50, 582B) / interact_type@0x140b64408 (ca0, 582B) /
   block_type@0x140b64a70 (941730, 566B xor0) / constraint_type@0x140b64a80
   (941970) / constraint_axis@0x140b64ac0 (941bb0) / seat_pose@0x140b65000
   (941df0) / trans_conn_type@0x140b65a50 (942030) / wheel_type@0x140b65b38
   (942270) / button_type@0x140b65b28 (9424b0) / light_type@0x140b65f78
   (9426f0) / custom_door_type@0x140b66080 (942930) / logic_gate_type@0x140b662b0
   (942b70). Same skeleton as s225 int-family (head unw 0x140caefa8):
   [ctx+0x498]==0 read via 8da990+9b7964+[doc+0x30] walk +0x58, miss ->
   stack-dflt (582B form: fa70/ff00/a50/ca0) or xor0 (566B form) or 1
   (fcc0 only); write arm alloc-copy + '%lld' via 0923b0 + node 8da900 +
   71B link. Endorsed-inside heads: rotation/shape/trans_type (E s66/s67),
   coupling_gender-J, zone_type-H/I, category-J, def-type-J. Caller fields
   sighted s226: loot ctx +0x208/+0xbc/+0x118; mode [rdi+0x30] then type
   [rdi+0x34]; use/interact [rsi+0x268/+0x26c]; def fields +0x7f4/+0x33c/
   +0x388/+0x7f8/+0x87c/+0xda0/+0xda4/+0xde0/+0xe08/+0xe70 (318e30). */
/* Blob-ring string field 941140 (339B): ctx {+0x14 mode flag}; str
   {buf@+0x00, len@+0x08, str16@+0x10, field-str-assign@+0x20, suffix-len
   @+0x28}. Backward '.' (0x140ae1f54) scan via 9a5050 from end; suffix
   copied via temp (17b550/17ca10/9a1120) into +0x20 field, len stored
   @+0x28; mode!=0 -> early-out. Sole caller 903110-J load/write legs. */
struct e_blob_str_field_41140 {
    char* buf;          /* +0x00 str buf ptr */
    int32_t len;        /* +0x08 [str+8] len (bounds/scans) */
    void* str16view;    /* +0x10 [str+0x10] view via 188f40 */
    void* field_str;    /* +0x20 assign target (17ca10) */
    int32_t suffix_len; /* +0x28 stored r15d (len-idx-1) */
};
/* Int-field continuation (s227): keys logic_gate_type@0x140b662b0 (942b70-E
   chunks 942c68 write + 942d5f link, logend 0x140942da6) / indicator_type
   @0x140b662e8 (942db0, 566B xor0) / connector_type@0x140b662c0 (942ff0) /
   gyro_type@0x140b66358 (943230) / water_component_type@0x140b663a0 (943470) /
   torque_component_type@0x140b66420 (9436b0) /
   jet_engine_component_type@0x140b663c8 (9438f0) / inventory_class@0x140b664e8
   (943b30) / electric_type@0x140b66508 (943d70) / composite_type@0x140b66848
   (943fb0). Same skeleton as s226 int-family (head unw 0x140caefa8):
   [ctx+0x498]==0 read via 8da990+9b7964+[doc+0x30] walk +0x58, miss xor0
   (verified s227 xor sites); write arm alloc-copy 8ed140-C x2 + '%lld' via
   0923b0 + node 8da900 + 71B link (GS-check 95c3a0). Endorsed-inside heads
   (chunks only): weapon_type-J (9441f0, xor0), weapon_class-J (944430,
   566B default-1 mov eax,1 @944515), weapon_belt_type-J (944670),
   rocket_type-J (9448b0, 566B default-1 @944995), engine_module_type-J
   (944af0), steam_component_type-J (944d30), nuclear_component_type-J
   (944f70), tool_type-J (9451b0), radar_type-J (9453f0),
   oil_component_type-J (945630), data_logger_component_type-J (945870),
   metadata_component_type-J (945ab0), rudder_type-J (945cf0).
   Caller fields sighted s227 (fn 318e30 def ctx, rsi=def):
   +0xe70 logic_gate (942b70) / +0xe78 indicator / +0xe7c connector /
   +0xec0 gyro / +0xecc water / +0xed0 torque / +0xed4 jet /
   +0xf34 inventory_class / +0x1420 electric / +0x1840 composite /
   +0x2938 weapon_type / +0x293c weapon_class / +0x2940 weapon_belt /
   +0x2ca8 rocket / +0x2cc0 engine_module / +0x2cc4 steam /
   +0x2cc8 nuclear / +0x2ccc tool / +0x2cd0 radar / +0x2cd4 oil /
   +0x2cd8 data_logger / +0x2ce8 metadata / +0x2cdc rudder. */
/* Spatial insert helper 945f30 (340B self, unw 0x140cafa58; + chunk tail
   946084/946117/9461b2/946266 of same logical): DISTINCT from int-field
   template. Args (caller fn 0x14048198b @481a6f, unowned sighting):
   rcx out (?), rdx ctx (&[rbp+0x100] seen), r8 node (box doubles +0x48..0x88,
   point +0x78/0x80/0x88, scale f32 +0x90), r9 params (bounds f32 +0x28/+0x2c);
   stack: [rsp+20] matrix ptr (basis doubles +0x00..0x70, 4x3), [rsp+28]
   LOD/depth pair, [rsp+30] 0, [rsp+40] depth eax. Thresholds: 100.0f global
   0x140bb4c18, 1.0f 0x140bb434c, 255.0f 0x140bb4c74. Insert sink 0x1401bfdb0
   (entry/temp copied by movups; sentinel dword -1 @+0x6f, word 0xffff @+0x70
   + byte 0xff @+0x72 on leaf); probe 0x1402f7720 (count @probe+0x67).
   Recursion: 2x2 neighbour subdiv at 946140 (edi=2, rbx+=8) with child-region
   shr ecx @946164; self E8 @94617a. Voxel/physics adjacency: caller gates on
   [rdi+0x68]!=0 + flag bit0 and shrinks depth by mulss 0x140bb413c until
   <= 0x140bb4a88 -- spatial subdivision for query/insert, not mesh emit. */
struct e_spatial_insert_node_45f30 {
    double box48[8];        /* +0x48..0x87 box doubles (movups copied) */
    float scale90;          /* +0x90 f32 scale (cvtps2pd in transform) */
};
struct e_spatial_insert_params_45f30 {
    float bound_lo_28;      /* +0x28 vs 100.0f threshold */
    float bound_hi_2c;      /* +0x2c second bound */
};
struct e_spatial_insert_matrix_45f30 {
    double basis[12];       /* +0x00..0x58 4x3 basis +0x60/68/70 translation rows */
};
/* Spatial continuation (s228): 945f30-E tail chunks 946117 recurse
   (155B)/9461b2 leaf (180B)/946266 epilogue (22B); NEW sibling
   946280-E spatial_query_walk_recursive_6280 (354B head + chunks
   9463e2 probe/946457 recurse/9464f8 leaf/94652b leaf-apply/
   94655e exceed/946574 epilogue; exceed sink 0x1404824d0 H/I
   legacy_draw_fixed_58_slot_spokes entry sighted; thresholds
   100.0f@0x140bb4c18, 1.0f@0x140bb434c). B octree heads endorsed-
   inside (chunks only): 946590-B centroid_walk probe 9466f8/
   recurse 9467a1/leaf 946848/epilogue 9468df (accum doubles
   [rdx]+float[+18], weight node+98); 946910-B admission probe
   946a85/recurse 946b69/leaf 946bf8/epilogue 946c86 (water sink
   48fa90 / air sink 4908b0). Sink/probe identities sighted
   (B rows): probe 2f7720 water_surface_plane_query; water
   48fa90 vehicle_body_water_contact_apply_all_58; air 4908b0
   vehicle_body_air_contact_apply_all_58. Shared node point
   doubles +78/80/88, scale f32 +90 (+98 weight in 946590),
   params bounds f32 +28/+2c, matrix basis doubles +00..70. */
/* Pseudo-data field publish (s228): twins 946ca0-E (direct tail
   0x140537690 F character_creature_object_serialize_fields
   sighted) + 949130-E (vtbl tail *0x150 via rcx=[rsp+60]).
   Mode [rcx+20]: 0=chain-walk publish (arg_r8+30 nodes, miss if
   [n]==0||[n+10]==0), 0+flag[rcx+24]!=0=alloc 0x60-node leg
   (key copy, [+10]=len,[+28]=1, ring at arg_r8 [+30/38/50/58]),
   1=direct tail, else ret. Node 0x60: +00 key ptr,+08 0,+10 len,
   +20 owner,+28 int1,+30/+38 ring links,+40/+48/+50/+58 links. */
/* Tile int-field (s228): 'tile_type'@0x140b93110 (946e20-E, 566B
   xor0, unw caefa8) caller 5672b0-E exchange_data_fields
   r9=&[rbx+280h]; neighbours is_island@b93130/is_volcanic@b5dca8/
   is_purchasable@b93158/purchase_cost@b93140/sea_floor_height@
   b93180 sighted. Same skeleton as s226/s227 int-family. */
/* Ring sort/entry (s228): ring hdr +00 buf,+08 cap,+0c head,
   +10 count,+18 tail (push sets tail=count). 947060-E self 28B
   guard + body chunk 94707c..94739e: sort window [r8d,r9d] over
   0xe8 elems by float elem+0xd8 (mid walk + stack-temp swaps,
   recurse @947369). Entry obj 0xe0: doubles-zeroed identity
   (1.0@+8/+30/+80 in 947800/947960), kind[+88], [+90]/[+98] args
   (947960 only), [+a8] arg (947800), subring[+c0] (0x1404600e0
   children, alloc 0xc8), [+d8] stack arg. Push twins
   948bf0/948cb0/948d70/948e30/948ef0/948fb0/949070 (0xe0 alloc
   via 95ca68, ctors 9524e0/9526a0/953390/953560/9543a0/954580/
   954760 sighted); ctor-fill 948a90 (16 qwords src copy,
   [+a0]=0x140891f40 E factory sighted, children via 71cb80
   alloc 0x48). Maker 9475a0 (kind==4 clone path vs alloc path). */
/* Bitmap scatter (s228): 9492c0-E self 546B: out record 24B
   (flag[+10] byte-from-bitmap, ptr pair[+0/+8] from [rcx+68]/
   [rcx+a0] tables), vec16 [rcx+28/30/38] resize count[rcx+c4],
   [+dc]=0x989680 magic, [+d8]=1 gate 94b760. */
/* String tree find (s228): 9494f0-E head 46B + walk 94951e:
   node 0x?? [+0]=left?,[+8]=parent? (out record [+0]=node,
   [+8]=parent,[+10]=next), [+10]=left?, [node+19] sentinel byte,
   [+20] key string (cmp 9a1850, len-min). */
/* Vec assign (s228): 949d60-E vec24 (elem qword+qword+byte,+18
   stride; /24 magic 2aaa..ab) + 949fa0-E vec16 (qword+qword;
   sar4) -- MSVC vector assign-range, unw cb00xx; throw legs
   (9b74e0/173ea0/169e70 *_invalid_parameter_noinfo sighted). */
/* Input drain chunks (s228): 9495c0-C logical chunks 9495c8
   setup/9495eb body-1187B/949a8e dispatch/949b86 tail/949c1a
   free; queue groups at +360/+378/+390/+3a8/+3c0/+3d8/+408
   (buf/cap/head/count +4-stride), vtbl dispatch slots
   *0x0..*0x68; float gates 1e-5@bb3cf0 (f32, s228-verified),
   0.01@bb3dd8 (f32, verified). Gap fn @949c60 NO-.pdata
   (sighting): short-pair quad interp (consts 0.3636d@bb4540
   double, 0.7272/0.9090 f32 @bb4224/bb42b8, -0.5454/-0.8181/
   -0.9545 @bb5030/bb5080/bb5098) -- NOT minted. */
struct e_pseudo_data_node_60 {
    void* key_ptr;          /* +0x00 alloc-copy key (8ed140) */
    void* field_08;         /* +0x08 zeroed at alloc */
    uint64_t key_len;       /* +0x10 strlen */
    void* owner;            /* +0x20 = arg_r8 (rdi) */
    int32_t flag_28;        /* +0x28 = 1 */
    void* link_30;          /* +0x30 ring prev/head */
    void* link_38;          /* +0x38 ring tail (arg->[+38] head) */
    void* field_40;         /* +0x40 zeroed */
    void* field_48;         /* +0x48 zeroed */
    void* link_50;          /* +0x50 ring next */
    void* link_58;          /* +0x58 ring prev-anchor */
};
struct e_ring_hdr_20 {
    void** buf;             /* +0x00 */
    int32_t cap;            /* +0x08 */
    int32_t head;           /* +0x0c */
    int32_t count;          /* +0x10 */
    int32_t tail;           /* +0x18 (=count after push) */
};
struct e_ring_entry_e0 {
    double field_08;        /* +0x08 identity 1.0 (947800/947960 ctors) */
    double field_30;        /* +0x30 identity 1.0 */
    double field_80;        /* +0x80 identity 1.0 */
    int32_t kind_88;        /* +0x88 kind edx */
    void* arg_90;           /* +0x90 (947960 ctor) */
    void* arg_98;           /* +0x98 (947960 ctor) */
    void* arg_a8;           /* +0xa8 (947800 ctor) */
    struct e_ring_hdr_20 subring_c0; /* +0xc0 child ring */
    void* ptr_d8;           /* +0xd8 stack arg */
};
struct e_octree_node_90 {
    double box48[8];        /* +0x48..0x87 (945f30-E layout, shared) */
    double px78;            /* +0x78 point x */
    double py80;            /* +0x80 point y */
    double pz88;            /* +0x88 point z */
    float scale90;          /* +0x90 f32 scale */
    float weight98;         /* +0x98 f32 weight (946590-B accum) */
};
/* E s229 types (window 0x14094a160..0x14094d3d0). STL/CRT/httplib/regex/filesystem/bitset/xml internals; no E-lane voxel layouts. */

struct e229_rb_node_strmap5 {           /* map_node_str_clone_recursive_a160 src/dst node (0xc0 alloc) */
    void* left;                         /* +0x00 */
    void* parent;                       /* +0x08 */
    void* right;                        /* +0x10 */
    uint8_t is_null_leaf;               /* +0x19 (read @94a18e/@94a24b; +0x18 copied byte) */
    /* +0x20/+0x40/+0x60/+0x80/+0xa0 : five pw_msvc_string members (copied via 0x1401724a0) */
};

struct e229_rb_node_strmap2 {           /* map_node_str_clone_recursive_a2b0 node (0x60 alloc) */
    void* left;                         /* +0x00 */
    void* parent;                       /* +0x08 */
    void* right;                        /* +0x10 */
    uint8_t is_null_leaf;               /* +0x19 */
    /* +0x20/+0x40 : two pw_msvc_string members */
};

struct e229_bitset_hdr {                /* vector<bool>-style bitset used by acc0/ad90/b060/b110/b2d0/b530 */
    uint32_t* words;                    /* +0x00 base */
    uint32_t* end;                      /* +0x08 cursor/end (@94b0d3 store after grow) */
    uint32_t* cap_end;                  /* +0x10 */
    int64_t size_bits;                  /* +0x18 (@94b0dc; mask = size%32 at @94b0e0) */
    /* iterator = { uint32_t* word; int64_t bit 0..31 } packed 16B (@94b1a6-1a9 movups store) */
};

struct e229_regex_node_class {          /* dtor aed0 (vt 0x140b07198 = std::_Node_class<char,regex_traits<char>>) */
    void* vtbl;                         /* +0x00 */
    /* owned list head @+0x20, node stride 0x20 (+0x10 string buf freed @94af0c, +0x18 next) */
    /* single objs @+0x28 (0x20), @+0x30/@+0x38 (0x10) */
    /* second list head @+0x48 */
};

struct e229_xml_elem_header {           /* read/write element header c2d0 + d30d write-arm */
    const char* name_ptr;               /* +0x00 */
    void* name_end_or_attr;             /* +0x08 (attr ptr / end for write-arm) */
    int64_t name_len;                   /* +0x10 */
    void* attr_children;                /* +0x30 (@94c3e3 children link) */
    void* next_sibling;                 /* +0x38 (@94d3bf link) */
    void* prev_sibling;                 /* +0x28 (@94d3cb) */
    int32_t kind_or_flag;               /* +0x28 = 1 on create (@94c30f/@94d386) */
};
/* E s230 types (window 0x14094d3bf..0x140950b66). xml_settings_int_field template + locale-stream state; no E-lane voxel layouts. */

struct e230_xml_settings_node {          /* xml_pair_node_create_38 node (0x38) linked by every xml_settings_int_field_* template */
    char* key_str;                       /* +0x00 (key buf, reserve via 0x1408ed140 on settings+0x60) */
    char* val_str;                       /* +0x08 (value buf, '%lld' via 0x1400923b0; read via [hit+8]) */
    int64_t key_len;                     /* +0x10 (node len compare @head+0x6b-class) */
    void* settings_owner;                /* +0x20 = map ([node+0x20]=rdi @tail) */
    void* next_link;                     /* +0x28 (prev/tail link @tail+0x04) */
    void* tail_link;                     /* +0x30 */
    void* map_head_ref;                  /* +0x38 (map+0x40 head ptr) */
};

struct e230_locale_stream_state {        /* locale_stream_state_apply_d410 state (rbx) */
    void* words_base;                    /* +0x00 ([rbx] synced to +0x98) */
    struct e229_bitset_hdr bitset_08;    /* +0x08 (range-assign target &rbx+8 @94d45e) */
    void* vec28_base;                    /* +0x28 (0x10-stride vec resized to [rbx+0xc4] @94d4a6/4be) */
    void* vec38_end;                     /* +0x38 */
    void* bits48_words;                  /* +0x48 (bt-tested words @94d567) */
    void** pairs68;                      /* +0x68 (2-entry stride records @94d580) */
    void* pair_a0;                       /* +0xa0 (default pair @94d599) */
    void* synced98;                      /* +0x98 = [rbx+0xa8] copy @94d454 */
    void* synceda8;                      /* +0xa8 */
    void* srcabd_b0;                     /* +0xb0 (rdx load @94d4ce, unread in decoded span) */
    uint8_t flag_c0;                     /* +0xc0 = 0 @94d4ff */
    uint8_t flag_c1;                     /* +0xc1 = (src!=0) @94d4ef */
    int32_t count_c4;                    /* +0xc4 (record count; loop bound @94d52d/5bb) */
    uint8_t flag_d8;                     /* +0xd8 = 1 @94d4db */
    int32_t limit_dc;                    /* +0xdc = 0x989680 (10,000,000) @94d4e5 */
    int32_t limit_e0;                    /* +0xe0 = 0x258 (600) @94d4f5 */
};

struct e230_xml_settings_ctx {           /* settings/map ctx for xml_settings_int_field_* (rcx) */
    /* +0x60 : string reserve base (ui_wide_string_reserve_grow 0x1408ed140 @body) */
    uint8_t mode_498;                    /* +0x498 (0=read arm, !=0=write arm; cmp @head+0x1b) */
};
/* E s231 types (window 0x140950b70..0x140955163). Factory-descriptor builders + clone helpers; no E-lane voxel layouts. */

struct e231_factory_descriptor {           /* desc built by factory_descriptor_build_* @0x1409524e0..0x140954760 (rcx) */
    double scale_00;                       /* +0x00 = 0 (qword) */
    double one_08;                         /* +0x08 = 1.0 (0x3ff0000000000000) */
    double zero_10;                        /* +0x10 = 0 */
    double zero_18;                        /* +0x18 = 0 */
    double zero_20;                        /* +0x20 = 0 */
    double zero_28;                        /* +0x28 = 0 */
    double one_30;                         /* +0x30 = 1.0 */
    double zero_38;                        /* +0x38 = 0 */
    double zero_40;                        /* +0x40 = 0 */
    double zero_48;                        /* +0x48 = 0 */
    double zero_50;                        /* +0x50 = 0 */
    double one_58;                         /* +0x58 = 1.0 */
    double zero_60;                        /* +0x60 = 0 */
    double zero_68;                        /* +0x68 = 0 */
    double zero_70;                        /* +0x70 = 0 */
    double zero_78;                        /* +0x78 = 0 */
    double one_80;                         /* +0x80 = 1.0 */
    int32_t kind_88;                       /* +0x88 (2 imm in no-gate builders; edx arg in gated builders subject to (edx-2)<=1 gate) */
    void* apply_shared;                    /* +0x90 = scene_object_factory_apply_37 0x140892050 (shared) */
    void* apply_class;                     /* +0x98 = per-class scene_object_factory_apply_* (0x140892xxx) */
    void* zero_a0;                         /* +0xa0 = 0 */
    void* zero_a8;                         /* +0xa8 = 0 */
    void* zero_b0;                         /* +0xb0 = 0 */
    void* zero_b8;                         /* +0xb8 = 0 */
    /* +0xc0: hash-ring header {buckets@+0x00, cap@+0x08, count@+0x10} (cloned elems appended) */
    /* +0xd8: saved 5th-arg copy ([rsp+0x98] at entry) */
};

struct e231_factory_tag_descriptor {       /* tag literal stored to [clone+0x00] by builders/clone helpers (data, NOT vtable) */
    void* fn_ptr;                          /* +0x00 (unclaimed .text entry: 2ac8b0/2ae0c0/3170a0/2ad070/2b27e0/2a8fb0/2ae980/513de0/2afb00) */
    char name[1];                          /* +0x08 (NUL-terminated name; qword refs of the descriptor VA itself = x0) */
};
/* NOTE: 0x140b7b428 (factory_clone_vtarray_f70 tag) does NOT fit this struct:
   qwords are a pointer array {0x1402afb00, 0x140bd7e80, 0x14028c750, 0x14028c4d0, ...};
   +0x08 = 0x140bd7e80 is a .data pointer, not a name string. Name unproven. */

/* ===== E s232 additions (window 0x140955170..0x140959cb0) ===== */

struct e232_pair_wrap {                    /* pair_wrap_clone_170 0x140955170 alloc 0x48, [0]=vt @0x140b17780 */
    void* vt;                              /* +0x00 @0x140b17780 {955170,08fcf0,955130-E s231,955120-gap,9550c0-E s231,0cee50} */
    /* +0x08 subobj (rsi=new+8): */
    /*   +0x00..+0x37 zeroed except +0x38: result of [src+0x40] vt+0x00 call (9551c1) or 0 */
    void* subobj_field_38;                 /* subobj+0x38 (new+0x40) */
};

struct e232_vec4 {                         /* 4-byte-elem vector (vec4_assign_1e0 / vec4_copy_ctor_270 / vec4_resize_630) */
    uint32_t* begin;                       /* +0x00 */
    uint32_t* end;                         /* +0x08 */
    uint32_t* cap_end;                     /* +0x10 */
    void* field_18;                        /* +0x18 copied from src (vec4_assign @955255 / copy_ctor @955305) */
};

struct e232_vec16 {                        /* 16-byte-elem vector (vec16_resize_270; ""assign"" 959c80) */
    void* begin;                           /* +0x00 (16B elems) */
    void* end;                             /* +0x08 */
    void* cap_end;                         /* +0x10 */
};

struct e232_vec24 {                        /* 24-byte-elem vector (vec24_resize_420) */
    void* begin;                           /* +0x00 (24B elems: 2 qwords + 1 qword @+0x10) */
    void* end;                             /* +0x08 */
    void* cap_end;                         /* +0x10 */
};

struct e232_rapidxml_state {               /* rapidxml_parse_dispatch_5c60 / node_walk_6110 / helpers 958000/958160/9582e0/9584b0/958710 */
    char* cur;                             /* +0x00 input cursor */
    /* +0x08: buffer holder (append_token_710: [buf+0x08] node, see below) */
    /* +0x10: char* end (input end) */
    /* +0x18: int depth-counter A */
    /* +0x1c: int depth (paren ++/-- @9582e6) */
    /* +0x20: int32* bitset (append/check legs) */
    /* +0x24: int idx-limit (955620 gates) */
    /* +0x28: node-ring ptr array / bitmap (bracket_000 lazily alloc 0x20 @9580bf) */
    /* +0x30: int -- */
    /* +0x34: int -- (str_cursor? node kind) */
    /* +0x38: node* (register-leg head) */
    /* +0x40: node self / sub-state (958710 rcx=st+0x40) */
    /* +0x48: node* ring tail (rapidxml node list) */
    /* +0x50: uint32 flags2 ([st+0x50]&0x100 facet test @95808f) */
    /* +0x58: holder* (facet obj, [holder]+8 vt) */
    /* +0x70: uint32 flags2b ([st+0x70]&0x200 test @958405) */
    /* +0x74: int32 idx (backslash_160) */
    /* +0x78: uint8 tok?? (955c60 [st+0x78] byte for 'b'/'B' node kind) */
    /* +0x7c: int32 cur-token-code (0x29=')', 0x2e='.', 0x5c='\\', 0x5b='[', 0x28='(', 0x5d=']', 0x5e='^', 0x24='$', 0x3f='?', 0x7b='{', 0x7d='}', 0x2c=',', 0x3a=':', 0x21='!', 0x3d='=', 0x2a='*', 0x2b='+'...) */
    int32_t tok_7c;                        /* +0x7c */
    /* +0x80: uint32 flags (0x8/0x10 escape-skip gates, 0x100 facet, 0x10000000 node-guard, 0x20000/0x20000000 alt legs, bt27 paren-mode) */
    uint32_t flags_80;                     /* +0x80 */
    /* +0x88..: locale/facet ptrs ([st+0xb8] flag bits 0x100/0x800, [st+0xc0] appended-bool @9564eb, [st+0xc1]?, [st+0xc4] bitset count, [st+0xc8] has-extra @955460, [st+0xd0] facet holder, [st+0xd8]?, [st+0xdc]/[st+0xe0] depth counters (956110 throws)) */
};

struct e232_rapidxml_node_20 {             /* 0x20-byte nodes alloc'd in 955c60 dispatch tail */
    void* vt_or_tag;                       /* +0x00 (tag @0x140ba3b20 for '.'/'b'/'B' nodes) */
    int64_t kind;                          /* +0x08 (5='.', 4='b'/'B', 2='^', 3='$') */
    void* f10;                             /* +0x10 (next link, ring insert) */
    void* f18;                             /* +0x18 (prev link) */
};

struct e232_xml_attr_node {                /* xml_parse_attributes_780 alloc 0x38 nodes */
    const char* name;                      /* +0x00 */
    int64_t name_len;                      /* +0x10 */
    /* +0x08: val ptr (0 after alloc, set at @956915) */
    /* +0x18: val len (@956919) */
    /* +0x20: map backptr (@95684a) */
    /* +0x28: next (@956830) */
    /* +0x30: prev (@956838) */
};

/* ===== E s233 additions (window 0x140959cb0..0x14095ce06) ===== */

struct e233_vec16_grow {                 /* vec16_grow_realloc_cb0 0x140959cb0 (reserve: no elem copy) */
    void* begin;                         /* +0x00 */
    void* end;                           /* +0x08 (=begin after realloc) */
    void* cap_end;                       /* +0x10 (=begin + newcap*16) */
    /* newcap = max(req_count, count + count/2) where count = ([cap_end]-[begin])>>4 via sar4/shr1 @959cb5-bf;
       free old with aligned-header check (size <0x1000 direct free 0x14095c65c @959d01, else header@-8 validate) */
};

struct e233_vec4_grow {                  /* vec4_grow_realloc_d60 0x140959d60 (twin, 4B elems) */
    uint32_t* begin;                     /* +0x00 */
    uint32_t* end;                       /* +0x08 */
    uint32_t* cap_end;                   /* +0x10 (maxelem 0x3fffffffffffffff @959d6a) */
};

struct e233_rapidxml_charset_holder {    /* holder for 95b810/95b990/ba70/bf30 (= st+0x40 subobj) */
    /* +0x08: buf holder [buf]: */
    /*   +0x20: int32 bitset limit (95b810 loop bound @95b870) */
    /*   +0x24: int32 append-vs-bitset threshold (@95b8cb) */
    /*   +0x28: uint8_t* bitmap 32B lazy (95b810 bts @95b8a7, 95b990 @95ba33, bf30 @95c233) */
    /*   +0x30: byte vec {cap@+0, len@+4, buf@+8} 16B lazy (ba70 append @95baa3) */
    /*   +0x38: ranged vec {cap@+0, len@+4, buf@+8} 16B lazy (95b810 hi/lo pairs @95b8e6) */
    /* +0x10: uint32 facet flag (0x100 = fold via vt+0x20 @95b829/ba85) */
    /* +0x18: facet ptr ([facet]+8 vt; +0x18 word table [holder+0x18]+8]+0x18 @95b9ca, bf30 vts @95c014/029) */
};

struct e233_c20_class_entry {            /* table @0x140b8c160 stride 24 (95bb10 lookup, verified s233) */
    const char* name;                    /* +0x00 ('alnum','alpha','blank','cntrl','digit','graph','lower','print','punct','space',...) */
    void* pat;                           /* +0x08 (pattern/range string ptr; q1 values @b8c160+8) */
    uint16_t len;                        /* +0x10 (name length; matched vs requested len @95bb75) */
    /* +0x12..0x13 pad */
    uint16_t flags;                      /* +0x14 (c20 class flags returned @95bbe6-bc02; flag&3 fixup @95bc13) */
    /* +0x16..0x17 pad; stride 0x18 */
};

struct e233_rapidxml_tree_node_20 {      /* 95c2a0 RB-tree nodes alloc 0x20 @95c2fa */
    int32_t key;                         /* +0x00 (count value; int64 compare @95c2d6) */
    /* +0x08: int32 cap (grow check @95c328); +0x0c: int32 len (append count @95c352) */
    void* buf;                           /* +0x10 (grow via 0x1409ada48 @95c336) */
    void* child18;                       /* +0x18 (next-left child; insert-link @95c310) */
};

/* ===== E s234 additions (window 0x14095ce08..0x14095ebdc) ===== */

struct e234_exception_obj {                /* 95d688-family ctors, 95d968/9ac dtors */
    void** vt;                             /* +0x00 boot vt @0x140a97eb0 -> final vt (f08/f50/f68/f38/f80/fb0) */
    char msg[16];                          /* +0x08 string filled via 0x1409a09f4 (dtor-core via 0x1409a0a84) */
    /* regex_error variant (vt @0x140a97fb0): +0x18 int32 code ([src+0x18] copy @95d8db / edx @95d946) */
    /* sizes: dtor18 free 0x18 (vt f08/f50/f68/f38/f80) / dtor20 free 0x20 (vt fb0) */
};

struct e234_weak_slot_obj {                /* vt @0x140a98580 family (95db98..95e044) */
    void** vt;                             /* +0x00 @0x140a98580 (dtor-retag @0x140a98540) */
    int32_t ref_one;                       /* +0x08 =1 (acquire table idx base for 95e044) */
    void* field10;                         /* +0x10 (95dc14 zero / 95de30 array ptr) */
    void* field18;                         /* +0x18 (95db98 copied / 95de30 count in low bits? count=[obj+0x18] @95de49) */
    uint32_t field20;                      /* +0x20 (95db98 copied; 95dd38 sets 0x3f) */
    uint8_t flag24;                        /* +0x24 low byte (95dc4f from dl; 95dbd3 from src) */
    void* str28;                           /* +0x28 owned string ('*' @b84664 fresh / 'C' @ae2948 singleton) */
    uint8_t flag30;                        /* +0x30 =0 in fresh ctor @95dc57 */
    /* singleton globals: ce64a8 link head (95dcf8), ce64b8 current (95df98/e008), ce6468/ce6498 init pair (95dd38), ce64c0 once (95df98) */
    /* acquire tables: ptrs @0x140ce64e0[idx], refcounts @0x140ce6530[idx], idx 1..7 (95e044) */
};

struct e234_locale_holder {                /* 95e318 init */
    int32_t mode;                          /* +0x00 = 0x1409bc170() result @95e321 */
    void* table;                           /* +0x08 alloc-req 0x100@95e332 via 0x1409aa89c (copy 0x200B @95e352) OR direct 9bc140 ptr */
    int32_t copied_flag;                   /* +0x10 =1 if copied / 0 if direct @95e39c/3aa */
    void* field18;                         /* +0x18 = [0x1409bc1d0()+8] @95e3b2 (replaced via 9bc898 if nonzero @95e3c4) */
};

struct e234_sync_block {                   /* I-owned layout, E sightings s234 (95e648/95e83c/95e854/95e8d8) */
    /* +0x00 mode (95e8a0-I sets; 95e648 vt-select reads ce653c) */
    /* +0x08 ops ptr (vt @a99460 plain / @a99490 timed; legs 95e83c/95e854 both qword x2) */
    /* +0x48 owner TID (95e8d8 force-acquire) */
    /* +0x4c recursion count (95e8d8 incl) */
};

struct e234_mb_facet {                     /* 95e91c convert switch on [facet+4], facet=[rsp+0x60] */
    /* +0x00: table ptr for *[0x140a974f8](size=9) calls @95ea39/62 */
    /* +0x04: mode (1=lead-table @95ea04 / 2=utf8 decode @95e987 / other=convert @95ea62) */
    /* +0x08: flag (nonzero -> single-byte copy @95ea99) */
    /* +0x0c: lead-byte mask table (bit test by (byte>>3) @95ea19) */
};

/* ===== E s235 additions (window 0x14095ebec..0x140966194) ===== */

struct e235_std_string {                 /* narrow string ops 95ec8c/ed8c/ee98/f000/f4dc */
    char* buf;                           /* +0x00 */
    int64_t len;                         /* +0x10 */
    int64_t cap;                         /* +0x18 (>=0x10 heap, else inline in obj) */
    /* reserve grow: max((n|0xf)+1?, cap+cap/2) then alloc 173e60(big)/95ca68; free via 95c65c (ed8c/f4dc/f000) */
};

struct e235_facet_cache_slot {           /* 96211c/9636fc cache pair obj ([obj]/[obj+8]/[obj+9]) */
    void* facet;                         /* +0x00 null iff cached char absent/EOF */
    uint8_t valid;                       /* +0x08 =1 once filled (9636fc @963757/e1ac) */
    uint8_t ch;                          /* +0x09 cached char (9636fc @96374e) */
    /* filled via [[facet+0x38]] buf byte if [[facet+0x50]]>0 else vt+0x30(facet) via a97c10 */
};

struct e235_facet_table {                /* 962180 table-set + 96226c copy-ctor + 962344 build */
    /* +0x00: ??? (95f5ec [out+8] chain) */
    void** elems;                        /* +0x10 array of facet* (95f5ec @95f66b, 962180 @962241) */
    int64_t count;                       /* +0x18 (962180 grow check, 96226c copy count) */
    /* build singletons: ce6478/ce6658/ce6660/ce6460 counter, ce6468 'C', cefed00, d02040 */
};

struct e235_locale_state30 {             /* 963da0 init; copied at +0x2c by 9654e0/9655d0 */
    int32_t codepage;                    /* +0x00 = 9bc170() @963dc5 */
    int32_t field04;                     /* +0x04 = 9bc204() @963dcc */
    int32_t field08;                     /* +0x08 = ([9bc1d0+0x10]==0) @963de2 */
    uint8_t bits[32];                    /* +0x0c..0x2b: bit i if table[i]>=i (9bc140 table, loop @963df8-e28) */
    /* total 0x2c; 9654e0 copies 0x2cB to [dst+0x2c] */
};

struct e235_wstring {                    /* wide string ops 965718..965f20 (2B elems) */
    uint16_t* buf;                       /* +0x00 */
    int64_t len;                         /* +0x10 */
    int64_t cap;                         /* +0x18 (grow max((n|7)+1, cap+cap/2) elems, bytes*2) */
    /* assign 965830 memcpy n*2; fill 965970 rep stos u16; append 965ab0 memcpy src; insert 965c40; push 965f20 */
};

/* ===== E s236 additions (window 0x140966194..0x14096a150) ===== */

struct e236_facet_singleton_pair {        /* 966194..967b14 fetches (25 twins of 95f5ec/966084) */
    /* singleton obj ptr (ce6c90-family) + once-idx (ce64a0-family, inc [ce6460] if 0) */
    /* table via [out+8]: elems {[+0x10] array, [+0x18] count, [+0x24] alt-flag} */
    /* fallback allocs: 968ce0..96a150 (vt-stamped, see below) */
    void* singleton;                       /* +0x00 cached fallback obj */
    void* table_elems_owner;               /* chain [out+8] -> +0x10 array/+0x18 count/+0x24 flag */
};

struct e236_locale_holder {                /* free triples 967c24/967c5c/967c8c ([rcx] -> holder) */
    /* holder ptrs freed via 9aa8a4 in dtor/free helpers */
    void* p10;                             /* +0x10 freed by all three @+0x12 */
    void* p18;                             /* +0x18 freed only by 7c8c @+0x1b */
    void* p20;                             /* +0x20 freed by all three */
    void* p28;                             /* +0x28 freed by 7c24/7c5c */
    void* p30;                             /* +0x30 freed only by 7c24 */
};

struct e236_facet_obj16 {                  /* dtor16 family 967dd8..9681f0 + alloc helpers 968ce0..96a150 */
    void* vtbl;                            /* +0x00 = @a9a1a0-family vt (slot0 = dtor16 below, slot1=16a660...) -> a98540 base on dtor */
    void* str_slot;                        /* +0x08 string init via 16a540 ('%s: %s'@ae18ee or ctx str) @alloc */
    /* dtor16: [obj]=@a98540, 0-4x 9aa8a4 frees of holder ptrs, if flag&1 free(obj,0x10) via 95c65c */
};

/* ===== E s237 additions (window 0x14096a150..0x14097afe4) ===== */

struct e237_facet_obj {                    /* alloc helpers a150/a240 (0x18B objs) + dtor16 family s236 */
    void* vtbl;                            /* +0x00: a150 -> @a9aa20 (slot0 9681a4), a240 -> @a9a2f8 (slot0 9681f0) */
    uint32_t str_flag;                     /* +0x08 &= 0 @a1cc/a2bc (string-init state) */
    uint32_t pad0c;                        /* +0x0c */
    void* str_slot;                        /* +0x10 zeroed @a1de/a2ce; string init 16a540 '%s: %s'@ae18ee */
    /* alloc size 0x18 via 95ca68(0x18) @a189/a279; frees 9aa8a4 x2 @a1fa/207 - a2ea/2f7 */
};

struct e237_locale_state30_ref {            /* 963da0-E-s235 state copied by ctors 972ff0/973134/973278/973404 */
    /* see TYPES-E s235 e235_locale_state30 (0x2cB: codepage/biased bits) */
    /* ctors copy 0x2cB to [obj+0x48] (2ff0/3134) or temp (3278/3404); obj+0x10/20/28/30 zeroed then 94a570-filled */
    void* buf10;                           /* +0x10 = 94a570 result @305b/319f */
    void* ptr20;                           /* +0x20 zeroed @3040/3180 */
    void* ptr28;                           /* +0x28 zeroed */
    void* ptr30;                           /* +0x30 zeroed */
};

struct e237_wstring2 {                     /* wide string ops 9757a4..976ee8 + facet vtables @a9a340..a9aa10 */
    uint16_t* buf;                         /* +0x00 (SSO inline if len<8: buf=data ptr @6e2b) */
    uint64_t len;                          /* +0x10 */
    uint64_t cap;                          /* +0x18 (7 = SSO empty @6dd6-6dda) */
    /* clear 976d90: len/cap reset, buf word 0; append 976df4 fastpath memcpy 9a1120 / grow 965ab0 */
    /* facet obj: +0x18 flags (&0x3000 convert leg, &0x4000 put leg), +0x20 str ptr (6ff8/702c getters) */
    /* facet vtables: A-family @a9a6b8..a9a708 (7ce0 head .. 8040 tail), B-family @a9a338..a9a388 (8a00 head .. 8d60 tail) */
};

/* ===== E s238 additions (window 0x14097afe4..0x140982858, 80 entries i17451..i17530) ===== */

struct e238_facet_obj2 {                    /* alloc helpers f22c..f6f8 (0x10/0x78/0x58/0x18B objs) + dtors f118/f180/f1e0 */
    void* vtbl;                            /* +0x00: f118->@a9ad30 (slot0 f118), f180->@a9ae68, f1e0->@a9aec0; allocs stamp same then final (@a9ad98/@a9ae00) after ctor 98155c */
    uint32_t str_flag;                     /* +0x08 &= 0 at alloc (string-init state) */
    void* f10;                             /* +0x10 freed by all three dtors via 9aa8a4 */
    void* f18;                             /* +0x18 freed by f180 */
    void* f38;                             /* +0x38 word set by ctor 98155c (clamped 0x7e); f460 sets [obj+0x44]=1 / f538 =0 */
    uint32_t f3c;                          /* +0x3c table-select dword (a9ab64/a9abb0 or 0x76782b24 money flag) */
    uint32_t f40;                          /* +0x40 table-select dword (second) */
    void* f48;                             /* +0x48 state copy target (963da0 0x2cB) in ctor 98155c */
    /* dtor sizes: f118 frees obj+0x10/20/28/30 then 95c65c(obj,0x78); f180 frees +0x10/18/20 (0x58); f1e0 frees +0x10 (0x18) */
};

struct e238_time_fmt {                      /* time-get debc fmt buffer (u16 '!','%','x',0 at @a9aa40) */
    uint16_t w0;                           /* '!' 0x21 */
    uint16_t w1;                           /* '%' 0x25 */
    uint16_t w2;                           /* 'x' 0x78 */
    uint16_t w3;                           /* 0 @a9aa48 */
};

struct e238_stream_state {                  /* peek state used by e5d4/f7e8/fadc/ffcc (97e5d4 gate x172) */
    void* facet;                           /* +0x00: [facet+0x38] ptr / [+0x50] count (>=1 to fast-consume) */
    uint8_t flag8;                         /* +0x08 =1 after peek; cleared on consume */
    uint8_t peek9;                         /* +0x09 peeked byte/word low */
    uint16_t peek_a;                       /* +0x0a peeked u16 (e5d4 wide variant); 0xffff = EOF sentinel */
};

/* ===== E s239 additions (window 0x140982858..0x1409875f0, 80 entries i17531..i17610) ===== */

struct e239_stream_facet {                  /* 982858 consume legs + 982968/2a9c convert ctx */
    void* vtbl;                            /* +0x00 */
    void* f08;                             /* +0x08: facet ptr used by 982858 ([rdx+8] -> +0x40/+0x58 gates) */
    uint8_t pad10[0x30];                   /* +0x10..0x3f */
    int32_t *cnt40;                        /* +0x40: [[+0x40]] gate + bump in 982858 */
    uint8_t pad48[0x10];                   /* +0x48..0x57 */
    int32_t cnt58;                         /* +0x58: decl gate in 982858 */
};

struct e239_glproc_slot {                   /* GL extension resolve slots, stores in 985530..986a20 run */
    void* fn_ptr;                          /* resolved via *0x140a975f8 import (GetProcAddress-class) */
    /* stores: 985500-record base 0x140cec610+idx; 9854d0-table @0x140cb90e0[idx]; singles 35B; blocks 36..511B; huge 6a20 3022B */
};

struct e239_ctype_state {                   /* state+0x18 table ptr used by 9851fc/985270 fast legs */
    uint8_t pad00[0x18];                   /* +0x00..0x17 */
    void* table18;                         /* +0x18: null -> ASCII fast path (A-Z/a-z +-0x20), else 9853a8 lookup */
};

/* ===== E s240 additions (window 0x1409875f0..0x14098d0f0, 80 entries i17611..i17690) ===== */

struct e240_gl_driver_flags {               /* driver 0x14099c2f5 (11284B, i17951) flag globals */
    uint8_t master_ce819d;                  /* +0x140ce819d: jne -> call cluster; else per-subflag gates */
    uint8_t sub_ce819f;                     /* +0x140ce819f: gate for 998780 cluster; sete from ~al */
    /* per-head done flags @0x140ce9711..9717, 97a0..97a7, 9818, a80e/a80f, a8a1/a8a2/a8a3, 925.. (sete al after each head call) */
};

struct e240_glproc_slot2 {                   /* GL extension resolve slots, stores in 9875f0..98d080 run */
    void* fn_ptr;                          /* resolved via *0x140a975f8 import (GetProcAddress-class) */
    /* stores: singles 35B; blocks 77..1937B; window totals 699 stores / 699 unique gl-strings (verified s240, no dup targets) */
    /* anomalies: 9882d0 first store @cebdc0 then @ce9bb8 run; 98c630 store @ce6d78 mid-run; 98b4f0 called twice by driver (2nd unguarded, result discarded) */
};

/* ===== E s241 additions (window 0x14098d0f0..0x140991760, 80 entries i17691..i17770) ===== */

struct e241_gl_driver_flags {               /* driver 0x14099c2f5 (11284B, i17951) flag globals */
    uint8_t master_ce819d;                  /* +0x140ce819d: jne -> call cluster; else per-subflag gates (verified objdump @99d483..99d4e8, @99d6c3..) */
    uint8_t sub_ce819f;                     /* +0x140ce819f: gate for 998780 cluster; sete from ~al */
    /* per-head done flags @0x140ceaac7/@ceab48/@ceab49/@ceab4a/@ceab4b../@ceacd2/@ceacd3/@ceacd4.. (cmpb gate -> call -> test al -> sete done-flag; objdump-verified s241 @99d47a..99d4ea, @99d6ba..99d701) */
};

struct e241_glproc_slot2 {                   /* GL EXT resolve slots, stores in 98d0f0..9915f0 run */
    void* fn_ptr;                          /* resolved via *0x140a975f8 import (GetProcAddress-class) */
    /* stores: singles 35B; blocks 77..6649B; window totals 533 stores / 533 unique gl-strings (verified s241, no dup targets, no non-monotonic runs) */
    /* huge head: 98d7f0 (6649B, 214 calls) first 'glBindMultiTextureEXT' @aa8600 -> store @ce79e8 @98d80d; largest resolver head in run */
    /* s240 anomalies carry: 98b4f0 called twice by driver (2nd unguarded, result discarded); 9882d0/98c630 store-order non-monotonic (cosmetic) */
};

/* ===== E s242 additions (window 0x140991760..0x1409966d0, 80 entries i17771..i17850) ===== */

struct e242_gl_driver_flags {               /* driver 0x14099c2f5 (11284B, i17951) flag globals */
    uint8_t master_ce819d;                  /* +0x140ce819d: jne -> call cluster; else per-subflag gates (verified objdump @99de83.., @99e603.., @99e863..) */
    uint8_t sub_ce819f;                     /* +0x140ce819f: gate for 998780 cluster; sete from ~al */
    /* per-head done flags @0x140ceb752 (991760), @0x140cec58e (9945f0), @0x140ce6d71 (994dc0), @0x140ce6d74 (994e10), @0x140ce6d77 (994e60), @0x140ce72df (996540) + @ceabxx/@ceacxx cluster (cmpb gate -> call -> test al -> sete done-flag; objdump-verified s242 @99de7a..99de8a, @99e5e3..99e64a, @99e85a..99e86a) */
};

struct e242_glproc_slot2 {                   /* GL head-run resolve slots, stores in 991760..996540 run */
    void* fn_ptr;                          /* resolved via *0x140a975f8 import (GetProcAddress-class) */
    /* stores: singles 35B x24; blocks 77..1999B; window totals 604 stores / 604 unique gl-strings / 604 import calls (verified s242, no dup targets, no within-head non-monotonic stores) */
    /* family mix: NV 466, EXT 49, MESA 25, INTEL 19, IBM 10, HP 6, NVX 5, GREMEDY 2, KHR 2, no-suffix core/debug 20 */
    /* anomaly (cosmetic, same class as s240): NV-path tail 994dc0..995480 stores @ce6d88..@ce7xxx jump BACK below the preceding @cebf18..@cec608 run (cross-head drop @994dc0, objdump-verified s242); driver done-flags also drop to @ce6d71.. cluster there */
    /* s240 anomalies carry: 98b4f0 called twice by driver (2nd unguarded, result discarded); 9882d0/98c630 store-order non-monotonic (cosmetic) */
};

/* ===== E s243 additions (window 0x1409966d0..0x14099b370, 80 entries i17851..i17930) ===== */

struct e243_gl_driver_flags {               /* driver 0x14099c2f5 (11284B, i17951) + second-run fragment 0x14099ef44 (2542B, i17955) flag globals */
    uint8_t master_ce819d;                  /* +0x140ce819d: driver jne -> call cluster; else per-subflag gates (verified objdump s242 @99de83.., s243 @99c2fe..) */
    uint8_t sub_ce819f;                     /* +0x140ce819f: driver gate for 998780 cluster; sete from ~al */
    /* per-head done flags @0x140ceb752 (991760) .. @0x140ce72df (996540) @ceabxx/@ceacxx cluster continue @0x140ce7xxx/@0x140cebxxx into this window (cmpb gate -> call -> test al -> sete done-flag; objdump-verified s242/s243). Heads 998780..99a140 switch to @ce971x/@ce9712.. flags at driver @99c2315.. (objdump-verified s243: cmpb @ce9711 je-skip @99c31c, sete @ce9711 @99c325). WGL tail 99ac40..99b320 called ONLY from fragment 99ef44 (E8x1 each, sites @99eec3..@99f54e s243 census), NOT from driver. */
};

struct e243_glproc_slot2 {                   /* GL/wGL head-run resolve slots, stores in 9966d0..99b320 run */
    void* fn_ptr;                          /* resolved via *0x140a975f8 import (GetProcAddress-class) */
    /* stores: singles 35B x24; blocks 35..2898B; window totals 578 stores / 578 import calls / 530 gl-strings + 48 wgl-strings (wgl tail 99ac40..99b320: names start wgl, gl-prefix filter misses them -- corrected s243) / unique verified s243, no dup targets, no within-head non-monotonic EXCEPT C-owned 9995e0 (reported s243, endorsed-inside only) */
    /* family mix (578 total import callsites): core/no-suffix 442, SUN 56, SGIS 17, NV 13, OES 1, WIN 1, wgl (48, tail) */
    /* anomalies carried: s240 98b4f0 driver double-call (unguarded 2nd, discarded); s242 NV-tail cross-head store drop @994dc0 (@ce6d88 below @cec608); s242 intra-head within 9945f0/995d70 clean. s243 new: wrapper heads 99a210/99a910/99a9b0 are IN-WINDOW (direct-resolve legs + E8 into earlier heads) -- minted s243 with WRAPPER annotation; C-owned head 9995e0 endorsed-inside (NOT minted); driver->fragment caller switch at 99ac70 (99ef44 fragment) + 99ac40 still driver @99eec3 */
};

/* ===== E s244 additions (window 0x14099b370..0x14099bc70 minted; H-chain bf00..ef44 endorsed-inside; 0x14099f958+ post-GLEW not minted) ===== */

struct e244_gl_driver_flags {               /* fragment 0x14099ef44 (2542B, i17955) + tail 0x14099f932 (35B, i17956) -- BOTH fragments inside H logical glew_init_dispatch/glew_init (H s156); NOT E-minted entries */
    uint8_t master_ce819d;                  /* +0x140ce819d: same master as driver 0x14099c2f5 (H-owned entry 0x14099bf00); endorsed-inside only */
    uint8_t om_confirm_ce6e5b;              /* +0x140ce6e5b: sete from bc70 result @0x14099f942 (tail fragment 99f932 objdump-verified s244) */
    /* wgl token-compare helper 0x14099bd90 (128B, i17946, E8x56 from fragment) + helpers 99be10 (@99bf1a)/99be80 (@99efbb)/99bd40 (space-skip @99bd40-58) are INSIDE the H logical function -- no standalone entries (validator chains; H s156 precedent) */
};

struct e244_glproc_slot2 {                   /* GL/wGL head-run resolve slots, stores in 99b370..99bc70 run (15 minted heads) */
    void* fn_ptr;                          /* resolved via *0x140a975f8 import (GetProcAddress-class) */
    /* stores: singles 35B x2 (99b850/99b880); blocks 77..387B; window totals (15 minted heads): 71 import calls / 71 stores / 71 wgl-strings (all wgl*-named; I3D 36 + NV 29 + OML 6), unique verified s244, no dup targets, all within-head monotonic */
    /* caller shape: 14 heads E8x1 from fragment 0x14099ef44 directly (sites @99f588..@99f8f2 step 0x3a/0x52); 15th head 99bc70 E8x1 from tail fragment 0x14099f932 @99f93b (gated: test al jne / test bpl je -> call bc70; sete @ce6e5b) -- both callers are fragments of H-owned logical fn; NO driver 99c2f5 calls in this window (s243 wgl-tail pattern continues) */
    /* anomalies carried: s240 98b4f0 driver double-call (unguarded 2nd, discarded); s242 NV-tail cross-head store drop @994dc0; s243 C-owned 9995e0 intra-head inversion (endorsed-inside) */
};

/* ===== E s245 additions (window 0x14099f958..0x1409a4bb0, 80 entries i17957..i18036; CRT/TLS/RTTI run -- 12 minted, 6 endorsed-owned, 62 sighted-only) ===== */

struct e245_tls_state {                   /* per-thread CRT state via crt_tls_state_fetch 0x1409a19d4 (TLS idx [0x140cbc300]) */
    uint8_t pad00[0x20];                  /* +0x00..0x1f: crt_tls_field20_addr 0x1409a0de8 = base+0x20 */
    uint8_t field20[0x08];                /* +0x20: addr-returned by 9a0de8 (EH lane hosts 95d1b8/a947f9) */
    uint8_t field28[0x08];                /* +0x28: addr-returned by twin 9a0dfc (sighted s245, not minted) */
    uint8_t pad30[0x28];                  /* +0x30..0x57: incl counter +0x30 (incl/decl @a4310/a4417 in 9a42c4; >0 dec @a0db5) -- deep-recursion guard class */
    void* field58;                        /* +0x58: chain head (9a0790 insert / 9a07cc unlink heads; [node+8]=next) */
    void* field60;                        /* +0x60: RTTI type-object table base (getter 9a0820; setter 9a0848) */
    void* field68;                        /* +0x68: RTTI type-object table base 2 (getter 9a0834; setter 9a0860) */
    uint8_t pad70[0x08];                  /* +0x70..0x77 */
    int32_t field78;                      /* +0x78: set -2 after alloc @1a54 (9a19d4) -- state sentinel */
    /* size 0x80 alloc @1a32 (9aa89c NOENTRY) */
};

struct e245_rtti_type_rec {               /* 20-byte (0x14) records in type table, walked by 9a0014/9a0104/9a0244/9a3348 */
    int32_t f00;                          /* +0x00: base type id / type-ptr offset */
    int32_t f04_lo;                       /* +0x04: range lo (cmp @a0064/a0170/a0061) */
    int32_t f08_hi;                       /* +0x08: range hi (cmp @a0069/a017c) */
    int32_t f0c_count;                    /* +0x0c: subrecord count (loop bound @a0087/a01de) */
    int32_t f10_off;                      /* +0x10: subrec table offset (movslq @a007c; 0x1c stride pair in 9a35cc gap: lea (%rcx,%rcx,4) x4) */
    /* subrecords 20B stride (gap a4084: 8b02/4883c204 x2 walk + 41894124 store): +0x00 id, +0x04 val, +0x08 flags (testb $0x66) */
};

struct e245_eh_frame {                    /* EH frame/state handled by 9a03ac/9a04b0 (_CxxThrowException-class, NOENTRY helpers 9a05d0/etc) */
    uint32_t magic;                       /* +0x00: 0x19930520 checked @a0b52 (9a0aac) / 0xe06d7363 code */
    uint8_t pad04[0x74];                  /* +0x04..0x77 */
    int32_t *state78;                     /* +0x78: [state+0x78]=edi @a42b4 (9a4294 EH-state store) */
};

/* ===== E s246 additions (window 0x1409a4bb0..0x1409acf51, 80 entries i18037..i18116; TLSAPI/EH-handler + strtod/_strtoflt + vsnprintf run -- 9 minted, 18 endorsed-owned C/I, 53 sighted-only) ===== */

struct e246_critsec_rec {                   /* 40-byte (0x28) CRITICAL_SECTION-class records in array base 0x140cec9c8 (a4be4 lea @4beb; count [0x140cec9f0] @4c00/4c3d) */
    uint8_t pad00[0x28];                    /* +0x00..0x27: stride 40 = lea (rbx,rbx,4) then (,rcx,8) @a4c2f-33 in destroy; init via kind-4 a4ecc (spin 0xfa0 @4bf2) */
};

struct e246_tlsapi_resolve_ctx {            /* dword index streams [r8,r9) walked by crt_tlsapi_resolve_core 0x1409a4c50 step 4 @4d2d-34 */
    int32_t mod_idx;                        /* +0x00: module idx -> handle cache [0x140ceca60+idx*8] @4ca9; name ptr [0x140ab3258+idx*8] @4cc2 */
};

/* ===== E s247 additions (window 0x1409acfd0..0x1409b192d, 80 entries i18117..i18196; vsnprintf_s/strtol/strcpy_s/qsort尾/stream-table + ctype predicates + fread/fwrite locked run -- 34 minted, 34 endorsed-owned C/K/A/I (scan F s247), 12 sighted-only unowned) ===== */

struct e247_stream_record {                    /* cbc310 table records, stride 0x58 (afcb8 init loop add 0x58 @afd68; gap getter imul 0x58 @afdd8) */
    uint8_t pad00[0x14];                       /* ... */
    int32_t flags14;                           /* +0x14: bit tests >>0xd&1 (afea8 @afedb), bt 0xb (afeef), >>0xb (b0154 @b01bd), >>3 bit3 (afa60), >>4 bit4 (afa8c) */
    uint8_t pad18[0x30-0x18];
    int32_t critsec30;                         /* +0x30: critsec storage init via c44f0(stream+0x30, spin 0xfa0) @afd58-64, deleted via *[a974a0] @afe1d (teardown) */
};

struct e247_stream_table {                     /* stream table globals: count [0x140cecaa0], ptr [0x140cecaa8] (afcb8/afdec/aff44) */
    int32_t count;                             /* +0x00 [cecaa0]: 0->0x200 else max(,3) @afce2-eb; walk bound aff44 @aff6b */
    uint8_t pad04[0x08-0x04];
    void **records;                            /* +0x08 [cecaa8]: alloc c158c(count,8) @afcfc; entries = records of e247_stream_record* (aff44 walk rec=[rbx]) */
};

struct e247_stream_ctx {                       /* 0x28+ stack ctx built by b0068/b155c/b15dc for afe90/afe9c/b0154 legs */
    void *slot0;                               /* +0x00: [rsp+0x40] slot rec (aff44 @affd1) / lock arg r9 */
    void *p8;                                  /* +0x08: counter/error ptr ([rbx+8] incl @afef5, orl -1 [rbx+0x18] @aff2e) */
    void *p10;                                 /* +0x10: dirty-flag ptr ([rbx+0x10] cmpb @aff00) */
    void *p18;                               /* +0x18: error-out ptr orl -1 @aff2e */
};

struct e247_locale_snapshot_frame {            /* -0x40 frame in ad934/b0154/b03bc/ae7b8/ae920 (ad934 builds: 16B copy arg5 or default cbc658) */
    void *locale;                              /* -0x40: locale ptr; teardown andl ~2 [locale+0x3a8] when [-0x18]==2 */
    int32_t err20;                             /* TLS a98f0 store -> +0x20 (ad934 @ada15) */
    int32_t err24;                             /* TLS a98f0 store -> +0x24 (ad934 @ada2a) */
    uint8_t flag18;                            /* -0x18: set 1 on default-build (ad985/b018e) */
    uint8_t flag10;                            /* -0x10: TLS-store gate (ad934 @ada03) */
    uint8_t flag08;                            /* -0x08: TLS-store gate (ad934 @ada18) */
};

/* ===== E s248 additions (2026-12-10): CRT window 0x1409b1930..0x1409b62a0 (i18197..i18276).
   All layouts are objdump-census evidence from this session; CRT lane (K/C/I) owns semantics.
   E claims heads only where noted in SYMBOLS-E s248. No E-lane voxel types here.  */

/* FILE* stream record (0x58 stride in table at 0x140cbc310; this window touches):
   +0x00 char *_ptr      current buffer ptr (b2bc0/b3494 advance)
   +0x08 char *_base     buffer base (b3494 bounds check)
   +0x10 int _cnt        buffered count (b3494/b357c zero/adjust; b2f84 head calc)
   +0x14 int _flag       bits: 0x1 wide (b2bc0 >>0xc), 0x2/0x4/0x8 (b2a88/b357c),
                         0x6 text-mode (b2bc0), 0x40/0x80/0x100/0x140/0x180/0x400
                         buffer-state masks (b29a0), 0x2000 readable gate (b357c >>0xd),
                         bit3/bit4 getters afa60/afa8c (s247), lock ops on this field
   +0x18 int _fd         file descriptor index -> locale row cecf30[fd>>6] (b2bc0/b3494)
   +0x20 int _bufsiz     buffer size / seek scratch (b29a0=2, b357c=0x200)
   Lock helpers: afe90 = lock-enter, afe9c = lock-leave (NO-.pdata, census s247/s248);
   flush-locked core b00c8 (C-owned, s247). */
typedef struct crt_file_stream_s248 {
    char *_ptr;        /* +0x00 */
    char *_base;       /* +0x08 */
    int32_t _cnt;      /* +0x10 */
    int32_t _flag;     /* +0x14 (see offsets above; s248 errata: no pad field) */
    int32_t _fd;       /* +0x18 */
    int32_t _bufsiz;   /* +0x20 */
} crt_file_stream_s248;

/* Locale flagword / errno frame (stack block threaded through locale wrappers
   b2a88/b3360/b3700/b3fe8/b4090/b550c/b5ad4/b5c20): built from snapshot a6ccc
   (16B copy from [0x140cbc658] default when [0x140cecccc]==0, flag byte=1).
   +0x2c int32_t errno code (innermost error, e.g. 0x16 EINVAL init)
   +0x30 uint8_t  has_errno flag (set=1 on error legs in b2d38/b33f8/b357c)
   TLS relay block (a98f0 getter): +0x20 err slot1, +0x24 err slot2 stores.
   Teardown when flag==2: andl ~2 on [locale+0x3a8] (b2a88/b3360/b3700/b3fe8). */
typedef struct crt_locale_frame_s248 {
    void *locale;        /* +0x00 snapshot locale ptr (via [rsp+0x30] slot) */
    uint8_t _pad08[0x24];
    int32_t errno_code;  /* +0x2c */
    uint8_t has_errno;   /* +0x30 */
} crt_locale_frame_s248;

/* tmpnam/tmp path table at 0x140cecad0..0x140cecb00: 6 ptr slots x 8B.
   b25dc(idx) lazily allocates 0x104-byte buffers; b2620 builds stem+s/t/u+pid+'.0';
   b28c0 frees all 6 slots + zeroes (atexit-ish, caller c8e9c). */
typedef struct crt_tmp_path_table_s248 {
    char *slot[6];       /* 0x140cecad0..0x140cecb00 */
} crt_tmp_path_table_s248;

/* fd table at 0x140cecac0 (ptr) / 0x140cecab8 (count): 16B elements.
   b21dc linear-scans [elem+0x00]==fd; fd==0 miss appends via c7260 grow (0x10 stride),
   count++ in [cecab8]. Second qword [elem+0x08] unused in this window. */
typedef struct crt_fd_table_elem_s248 {
    int32_t fd;          /* +0x00 */
    int32_t _pad04;
    void *aux;           /* +0x08 */
} crt_fd_table_elem_s248;

/* QPC globals init by b52c8, read by b531c:
   [0x140cecb18] int64 freq (QPC frequency; -1 on init fail)
   [0x140cecb20] int64 base (QPC counter at init; -1 on fail)
   b531c: elapsed_ms = ((t-base)/freq)*1000 + (((t-base)%freq)*1000)/freq,
   >0x7fffffff or negative -> -1. */
typedef struct crt_qpc_globals_s248 {
    int64_t freq;        /* 0x140cecb18 */
    int64_t base;        /* 0x140cecb20 */
} crt_qpc_globals_s248;

/* __fastfail guard globals:
   [0x140cecb08] cookie (ror64(val, cookie&0x3f) ^ cookie; b4f24 store, b4c94 verify)
   [0x140cecb10] byte init-done flag (b4c94 sets after ba554 installs)
   [0x140cecb00] byte atomic guard xchg in b4c94
   [0x140cecc88] / [0x140cecca0] handler slots passed to ba21c @b4d08-copy.
   PE-walk gate in b4d60: MZ 0x5a4d, PE 0x4550 at [h+0x3c], magic 0x20b at [+0x18],
   [pe+0x84]>0x0e and [pe+0xf8]!=0 gates before diag-report b4e80. */

/* strtod/strtof output state (b4278 scan-core, 0x340 stack buf in b4138/b41d8):
   sign byte at [buf+0x308] (neg flag), exponent int at [out] (0x1450=5200 cap,
   0x1451 overflow latch), consumed-length int at [out+4]; hex flag returned as
   eax (1 if 0x hex). INF/NAN literal tables (pefile-verified s248):
   0x140ab4314 "INF", 0x140ab4318 "inf", 0x140ab431c "INITY", 0x140ab4324 "inity",
   0x140ab432c "NAN", 0x140ab4330 "nan", 0x140ab4334 "SNAN)", 0x140ab433c "snan)",
   0x140ab4344 "IND)", 0x140ab4348 "ind)". */

/* --- s249 window 9b62a8..9b9eff (i18277..i18356): 46 minted heads +
   34 endorsed-owned (C/F/I/K/B rows stand). No voxel bodies in window. --- */

/* CRT stream FILE (s248 crt_file_stream +0x38/+0x39/+0x3d side rows):
   b6d28/b6f40 resolve fd via c21bc -> row idx (sar6 / and3f, 72B elems)
   over table head [0x140cecf30]; fd -1/-2 -> default row [0x140cbc670].
   Row fields touched s249: +0x38 mode byte (clear bit1 &0xfd in b6f40,
   bit test [row+0x38] sign in s248 legs), +0x39 wide flag (b6d28 putc
   gate: ==0 && !(+0x3d&1) -> narrow putc), +0x3d bit0 (binary/openmode
   mirror of s248 b2bc0). Stream fields: +0x00 ptr(cur write/read pos),
   +0x08 ptr(buf base), +0x10 cnt (signed remaining; b6d28 dec-before-
   store @b6e5a js -> flush leg c7194), +0x14 flags (bit12 wide gate
   >>0xc in b6d28, bit2 >>2 clear ~3 in b6f40, ~0x18 clear in b6f40 reset),
   +0x18 fd (c21bc resolve source), +0x20 bufsiz (flush reset store). */
typedef struct crt_fd_row_s249 {
    uint8_t _pad00[0x38];
    uint8_t mode38;      /* +0x38 bit1 cleared by b6f40 fflush */
    uint8_t wide39;      /* +0x39 !=0 -> wide-char stream (b6d28 gate) */
    uint8_t _pad3a[0x3];
    uint8_t flags3d;     /* +0x3d bit0 binary flag (b6d28 &1 test) */
} crt_fd_row_s249;

/* _fullpath block (b7eac narrow / b7f20 wide-E / b821c resolver /
   b8468 finalize share this stack/heap block):
   +0x00 qword out-slot (final ptr publish in b8468 @b851b)
   +0x08 qword copy-src ptr ([blk+8] -> +0x18 in b8468 @b8523)
   +0x10 qword buffer ptr (GetFullPathNameW target / grow-realloc slot)
   +0x18 qword capacity in chars ([dst+0x18]; b7f20 grow leg sets
        cap = len+1 on alloc-success else 0 @b7fbb)
   +0x20 qword result length ([dst+0x20] = GetFullPathNameW ret)
   +0x28 byte owns-buffer flag (b7f20 sete flag from alloc-neg test
        &0xc @b7fb8; b8468 !=0 -> fast-path finalize @b849e) */
typedef struct crt_fullpath_blk_s249 {
    void *outslot;       /* +0x00 */
    void *srcptr;        /* +0x08 */
    wchar_t *buf;        /* +0x10 (narrow leg uses char*: same slot) */
    uint64_t cap;        /* +0x18 */
    uint64_t len;        /* +0x20 */
    uint8_t owns;        /* +0x28 */
    uint8_t _pad29[7];
} crt_fullpath_blk_s249;

/* Thread arg block (b76b8 alloc 40B / b75e4 publish / b7654 exit):
   +0x00 qword user arg1 ([rbx] in b76b8 @b76f1)
   +0x08 qword user arg2 ([rbx+8] @b76f7)
   +0x10 qword thread handle (CloseHandle in b7654 @b768f guarded
        (handle-1)<=-3 unsigned; stored by CreateThread ret in b771c)
   +0x18 qword module handle (GetModuleHandleExW out @b7700 /
        FreeLibrary in b7654 @b76a5 FreeLibraryAndExitThread leg)
   +0x20 byte flag (ca3ec==2 leg in b75e4: c4794(eax-1)==0 -> sete
        [rbx+0x20] @b7624; b7654 !=0 -> c47e0 pre-exit hook @b767c) */
typedef struct crt_thread_argblk_s249 {
    void *arg1;          /* +0x00 */
    void *arg2;          /* +0x08 */
    void *thread_handle; /* +0x10 */
    void *module_handle; /* +0x18 */
    uint8_t flag20;      /* +0x20 */
} crt_thread_argblk_s249;

/* EH throw-info table (b93a4): TLS block [c1efc]+0x00 = table base,
   entries 0x10 stride, [entry+0x00] int32 code, [entry+0x04] int32
   type/dispatch selector (==8 -> type-8 leg @b9434), [entry+0x08]
   qword handler ptr (r8: 5 -> clear+ret1 @b9417, 1 -> ret-1 @b9427,
   else a97c18-invoked). Scan bound base+0xc0 (@b93d3). Block +0x08 =
   saved obj slot (swapped with arg2 rsi @b9430, restored @b951c),
   +0x10 = saved NTSTATUS-map code (0xc000008d..93, 0xc00002b4/b5 ->
   0x81..0x8d map @b9458-4a5, saved/restored around a97c18 @b94fd). */
typedef struct crt_eh_throw_entry_s249 {
    int32_t code;        /* +0x00 */
    int32_t type4;       /* +0x04 (==8 type-8 leg) */
    void *handler;       /* +0x08 */
} crt_eh_throw_entry_s249;

/* TLS cookie-mix globals (b8bf0/b8fc8/b8cc8 + gap b8c8c/b8d2c/b9324/b7558):
   [0x140cb9010] security cookie (ror(key, cookie&0x3f) xor slot)
   [0x140cecb30] byte SetConsoleCtrlHandler-registered flag (b8fc8
     sets after IAT 0x140a973c8 success @b9056)
   [0x140cecb38] slot kind0 (b8bf0 mode0 rdx @b8c17)
   [0x140cecb40] slot kind-nonzero (b8bf0 @b8c2c)
   [0x140cecb48] slot gap-b8c8c kind==2/6 (lea @b8cb8)
   [0x140cecb50] slot gap-b8c8c kind==15 (lea @b8cb0)
   [0x140cecb58] slot b9324 gap setter (mov [cecb58],rcx @b9324)
   [0x140cecb28] slot gap-b7558 cookie store (ror-mix @b7584)
   gap b8d2c setter writes rcx into cecb38/40/48/50 all four @b8d2c-41.
   b8c8c gap selector: kind 2->cecb38, 6->cecb48, 15->cecb50,
   21->cecb40 (subtract chain @b8c8c-a7, je arms). */
typedef struct crt_tls_cookie_globals_s249 {
    uint8_t _pad00[0x28];
    uint64_t cookie28;   /* 0x140cecb28 */
    uint8_t registered30; /* 0x140cecb30 */
    uint8_t _pad31[7];
    uint64_t slot38;     /* 0x140cecb38 */
    uint64_t slot40;     /* 0x140cecb40 */
    uint64_t slot48;     /* 0x140cecb48 */
    uint64_t slot50;     /* 0x140cecb50 */
    uint64_t slot58;     /* 0x140cecb58 */
} crt_tls_cookie_globals_s249;

/* Env-block globals (b98d8..b9e78 cluster):
   [0x140cecc68] narrow env ptr-array (b98d8 publish @b9928, b9e00 get)
   [0x140cecc70] wide env ptr-array (b994c publish @b9997, b9e3c get)
   [0x140cecc78] wide block ptr (b994c @b9990; free guard in b9de4)
   [0x140cecc80] narrow block ptr (b98d8 @b9921; free guard b9dc8)
   b9e00/b9e3c lazy getters cross-check the pair: narrow present ->
   ret; wide absent -> NULL; else init-then-validate fallback. */
typedef struct crt_env_globals_s249 {
    char **narrow68;     /* 0x140cecc68 */
    char **wide70;       /* 0x140cecc70 */
    void *wide78;        /* 0x140cecc78 */
    void *narrow80;      /* 0x140cecc80 */
} crt_env_globals_s249;

/* Startup-info globals (b9750):
   [0x140ced610] cmdline str ptr (rbx=0x140cecb60 buf store @b97b1)
   [0x140ced618] int argc (mode1: count-1 @b984b; mode2: argv-scan
     index ecx @b989f)
   [0x140ced620] char** argv (mode1 rbx @b9844; mode2 rdx @b98ab)
   [0x140ced630] saved cmdline ptr (rsi load @b97aa pre-publish)
   [0x140cecb60] 0x104-byte cmdline buffer (cde0c copy @b97a5) */
typedef struct crt_startup_globals_s249 {
    char cmdline_buf[0x104]; /* 0x140cecb60 */
} crt_startup_globals_s249;

/* --- s250 window 9b9f00..9c1efb (i18357..i18436): 38 minted heads +
   42 endorsed-owned (C/F/I/K rows stand). No voxel bodies in window. --- */

/* TLS guard slot-pair (gap ba260 / b9f3c / ba0ec): 3-qword cookie-wrapped
   slot [slot+0x00..0x18). ba260 (gap): if [slot+0x10]==[slot+0x00] ->
   overwrite all three with [cb9010] cookie @ba279-80 else leave; null ->
   eax=-1. b9f3c (C-owned) allocs/fills via c7260 (0x200-cap, 0x40-ror
   stores). ba0ec (E-minted): ror(cookie^qword, cookie&0x3f) decodes
   [slot+0]/[slot+8] to ptr pair (rdi,rbx); valid iff (rdi-1)<=2;
   walks rbx-=8 ptrs invoking a97c18(0x85f13e...) on non-cookie cells,
   re-decodes after each invoke (reentrancy-safe); frees rdi; reseals
   slot with cookie. */
typedef struct crt_tls_guard_slot_s250 {
    uint64_t q0; /* +0x00 decoded rdi (base ptr) */
    uint64_t q1; /* +0x08 decoded rbx (end ptr) */
    uint64_t q2; /* +0x10 guard word (cmp vs q0 in ba260) */
} crt_tls_guard_slot_s250;

/* harm-scope tail-jmp thunks (gaps bc0a4/bc0f8 + bc130 + proto bc114):
   bc0a4: rcx=0x140cecce0 + (int64)ecx*40 (lea (%rax,%rax,4) then *8);
          jmp *[0x140a974c0]. bc0f8: same index math; jmp *[0x140a974b8].
   bc130: rcx=0x140cecd80; jmp *[0x140a974b8]. bc114 (.pdata): E8 c4850
   then rcx=0x140cecd80 jmp *[0x140a974c0].
   Called as enter/exit brackets by b9f00, ba870, c1a0c/c1a4c/c1a8c/c1ad4.
   IAT slots 0x140a974c0 / 0x140a974b8 resolve outside .text (pefile
   s250: qword values 0xcb6e5e/0xcb6e76 are import-name RVAs, NOT code
   addrs in this census); kernel32 identity via C/K lane (s95 cite:
   bc0a4 = harm-scope enter with 0xc in crt__setmode_inner). */
typedef struct crt_harm_scope_thunks_s250 {
    uint8_t _pad00[0x40];
    uint8_t locale_ctx_array[0xe * 40]; /* 0x140cecce0, 14 x 40B ctx slots */
} crt_harm_scope_thunks_s250;

/* Locale ctx-array (bc05c init / bc0c0 teardown / bc234 alloc-init):
   base [0x140cecce0], stride 40 (0x28), count [0x140cecf10] (dword).
   bc05c: for ebx in 0..13: c44f0(&base[ebx*40], 0xfa0, 0); nonzero ->
   count++ and continue; zero -> bc0c0 teardown + ret 0; all 14 ok ->
   ret 1. bc0c0: reverse: --count; call *[0x140a974a0] on
   &base[(count-1)*40]. bc234: per-[ctx+0x138] alloc ladder (see mint
   row; sizes 4/0x180/0x180/0x101 elems). */
typedef struct crt_locale_ctx_s250 {
    uint8_t _pad00[0xfa0];
} crt_locale_ctx_s250;

/* Locale table (c1c24 free-body / c1c04 destroy / c1ad4 refcount-E /
   c1a4c triple-E): table struct slots freed by c1c24:
   +0x48,+0x50,+0x58,+0x60,+0x68,+0x70,+0x78,+0x80,+0x3c0 (9 qwords)
   + head [table+0x00] freed iff != 0x140ab4430 (vtable marker).
   c1ad4: [[slot]+0x88] refcount ptr: lock xadd eax=-1; sole-owner
   (old==1) && ptr != [0x140cbc990] sentinel -> free. c1a4c:
   [[slot]] double-deref -> c1d1c slot-replace(rcx, 0).
   c1c24 stack block: [-0x18]=table, [-0x10]=&blk, [-0x8]=&blk,
   codes [rbp+0x20]=5,[rbp+0x28]=5, [-0x20]=4,[-0x1c]=4; c1ad4 with
   5-pair, c1a4c with 4-pair. */
typedef struct crt_locale_table_s250 {
    void *head;          /* +0x00 (ab4430-vtable compare) */
    uint8_t _pad08[0x40];
    void *slot48;        /* +0x48 */
    void *slot50;        /* +0x50 */
    void *slot58;        /* +0x58 */
    void *slot60;        /* +0x60 */
    void *slot68;        /* +0x68 */
    void *slot70;        /* +0x70 */
    void *slot78;        /* +0x78 */
    void *slot80;        /* +0x80 */
    uint8_t _pad88[0x338];
    void *slot3c0;       /* +0x3c0 */
} crt_locale_table_s250;

/* Locale snapshot ctx (c04f4/c0680 joins + c080c join-all + c1640
   wctomb): snapshot via a6ccc (rdx=0 default locale) -> [rsp+0x38] ctx;
   ctx+0x120 = category base ptr. c04f4: 7 entries at base+0x160+idx*8
   (pairs [entry]/[entry+0x38]); c0680: 12 entries at base+0x1d0+idx*8
   (pairs [entry]/[entry+0x60]); inner base adds 0x198 (c04f4) / 0x230
   (c0680) then +8/idx. c080c: base+0.. groups of 8 slots of 8B ptrs
   (offsets +0x00,+0x38,+0x70,...), mode-1 0x2c0 scratch. c1640:
   state+0x18 = locale ptr: [+0x00] wide table (word per byte),
   [+0x08] dword mode/count, [+0x0c] dword locale id (0xfde9 C-locale),
   [+0x138] qword flag. State: +0x28 byte (aa450 fixup gate), +0x2c
   dword error (0x2a EILSEQ), +0x30 byte error flag. */
typedef struct crt_wctomb_state_s250 {
    uint8_t _pad00[0x28];
    uint8_t fixup28;     /* +0x28 !=0 skips aa450 gate leg */
    uint8_t _pad29[3];
    int32_t err2c;       /* +0x2c (0x2a on EILSEQ leg) */
    uint8_t errflag30;   /* +0x30 (set 1 on EILSEQ leg) */
} crt_wctomb_state_s250;

/* atexit/init-table globals touched s250 (pefile contents s250):
   [0x140cecc88] env narrow slot-pair A (ba2e4 -> gap ba260)
   [0x140cecca0] env wide slot-pair B  (ba2e4 -> gap ba260)
   [0x140ceccb8] dword ba448/ba450 gap get/set pair (ceccb8 +/-8 vs ccc0)
   [0x140ceccc0] cookie slot (gap ba458/ba478/ba480/ba4bc; ba318 passes
                 [cb9010] through ba478 forwarder)
   [0x140ceccd0] dword invalid-param mode (bc028 xchg target)
   [0x140ceccc8] default cmdline str (ba4e4 fallback when ced630==0)
   [0x140ced630] saved cmdline ptr (ba4e4 source; s249 b9750 publish)
   [0x140ced648] dword default fmode (ba5e0 get / ba610 xchg-set)
   [0x140ced600] PTD ptr (ba360 lock-xadd release; sentinel [cbc990])
   [0x140ced340/348/620/628] startup ptrs (ba3a0 free-all + zero)
   [0x140cecaa8] qword gate (ba410 flag!=0 leg)
   [0x140cecf10] dword locale ctx-array count (bc05c/bc0c0)
   [0x140cecf20..cecf28] global slot array (ba870 reset walk;
                 sentinel [0x140cbc500] first qword 0x140ab4920)
   [0x140cbc7c4] dword flag word 0xfffffffe (bace0 flag==-1 orl target;
                 pefile s249/s250 bytes fe ff ff ff)
   [0x140cbc990] 16B zero sentinel block (ba360 regpoint / c1ad4 guard)
   [0x140cb9018] dword CPU-feature level (gap c1064/c11b4 AVX dispatch:
                 >==5 ymm path, 1..4 xmm path, <1 scalar) */
typedef struct crt_atexit_globals_s250 {
    uint32_t invalid_param_mode; /* 0x140ceccd0 (bc028) */
    uint32_t _pad_ccd4;
    void *default_cmdline;       /* 0x140ceccc8 (ba4e4 fallback) */
    void *saved_cmdline;         /* 0x140ced630 (ba4e4 source) */
    int32_t default_fmode;       /* 0x140ced648 (ba5e0/ba610) */
} crt_atexit_globals_s250;

/* --- s251 window 9c1efc..9c6b64 (i18437..i18516): 33 minted heads +
   47 endorsed-owned (C/F/I/K/A rows stand). No voxel bodies in window. --- */

/* FLS init pair (c2084/c20c0): [0x140cbc4f0] FLS index dword.
   c2084: eax=c4200(out=&c1c04 destroy-cb) @c208f; [cbc4f0]=eax;
   -1 -> ret 0; else c1efc prime; miss -> c20c0(rcx=0) + ret 0.
   c20c0: idx!=-1 -> c4208(idx); [cbc4f0]=-1; ret 1.
   Gap thunks @c4200/c4208/c4210/c4218 (jmp *[a97470/a97458/a97468/
   a97460]) are the FLS API import stubs -- sighted s251, NOENTRY. */
typedef struct crt_fls_index_s251 {
    int32_t fls_index; /* 0x140cbc4f0, -1 sentinel */
} crt_fls_index_s251;

/* fd-table page row (c21f8 import / c22e8 seed / c4b0c / c4b98 /
   c5d98 / c5f58 / c6220): base [0x140cecf30] qword page ptrs (128,
   0x400 range per c242c); index fd: page=(fd>>6)&... sar 6,
   idx=(fd&0x3f), stride ri=(idx*9)*8=idx*72 (lea (%rax,%rax,8)).
   Row fields: +0x28 qword handle/buf ptr; +0x38 byte flags
   (bit0 open, bit1 EOF-seen, bit2 LF-seen, bit3=?, 0x40 alt-EOF,
   0x80 binary?); +0x39 byte mode-class (s250 ba650); +0x3a byte
   pending text byte (c5f58/c5d98 stash); +0x3c byte pending LF
   (c5d98 only). [0x140ced330] dword fd-count bound (c21f8 clamp /
   c4b98/c6220 bounds). [stream+0x14] dword flags: bit9 (0x200)
   discard gate (c33f4), 0x282 lock-or (c332c), 0xd (0x2000)
   busy bit (c3c24/c4a14), 0x4c0 test mask (c332c). */
typedef struct crt_fd_row_s251 {
    uint8_t _pad00[0x28];
    void *handle28;      /* +0x28 */
    uint8_t _pad30[8];
    uint8_t flags38;     /* +0x38 */
    uint8_t mode39;      /* +0x39 (ba650 wide-class) */
    uint8_t pending3a;   /* +0x3a (c5f58 stash byte) */
    uint8_t _pad3b;
    uint8_t pending3c;   /* +0x3c (c5d98 stash LF) */
    uint8_t _pad3d[0x35];
} crt_fd_row_s251;

/* stream record (c332c/c33f4/c3c24/c4a14): qword[+0] buf, qword[+8]
   bufnext, dword[+0x10] bufsize (2 self-linked / 0x1000 alloc'd),
   dword[+0x14] flags, qword[+0x18] fd (c3a78 store), dword[+0x20]
   bufsizecopy. Self-linked fallback (c332c null-glob): [+8]=[+0]=
   &[this+0x1c], sizes=2. c3c24 alloc: 0x58-byte slot via
   c158c(1,0x58), [+0x18]=-1, c44f0(this+0x30,0xfa0,0) init,
   [+0x14]|=0x2000. */
typedef struct crt_stream_record_s251 {
    void *buf;           /* +0x00 */
    void *bufnext;       /* +0x08 */
    int32_t bufsize10;   /* +0x10 (2 or 0x1000) */
    uint32_t flags14;    /* +0x14 (bit9 discard, 0x282, bit13 busy) */
    int32_t fd18;        /* +0x18 (-1 unset) */
    uint32_t _pad1c;
    int32_t bufsize20;   /* +0x20 */
} crt_stream_record_s251;

/* fopen mode spec (c34b0 narrow / c3774 wide parsers): dword[+0]
   flags word (a=0x109, w=0x301, c=0x40, b=0x10, S=0x20, N=bit7,
   x=bit14, T=bit12?, UTF8=bit0x12, UTF16=bit0x11, UNICODE=bit0x10),
   dword[+4] access (r=1, w/a=2, '+' adds (old&~3)|4 + access2),
   byte[+8] commit flag (set 1 iff no ccs-mode tail / terminator).
   Narrow c34b0: writes [rcx]=0,[rcx+8]=0,[rcx+4]=[ceccd4] first.
   Tail dispatch: first-char a/r/w; flag loop chars space/+,/b/c/
   N/S/T/x (+ 'a' 0x61, 'r' 0x72, 'w' 0x77 heads); ccs tail checks
   narrow a5050(ptr,0x140ab7464='ccs'..,3) / wide c13ec(ptr,
   0x140ab7480=L'ccs',3), then '='(0x3d), then encoding compares:
   narrow d4458 vs 'UTF-8'(ab7468,5)/'UTF-16LE'(ab7470,8)/
   'UNICODE'(ab7478,7); wide d4270 vs L'UTF-8'(ab7488,5)/
   L'UTF-16LE'(ab7498,8)/L'UNICODE'(ab74a8,7). */
typedef struct crt_fopen_mode_spec_s251 {
    uint32_t flags0;     /* +0x00 */
    uint32_t access4;    /* +0x04 (1=r, 2=w/a) */
    uint8_t commit8;     /* +0x08 (1 on success terminator) */
} crt_fopen_mode_spec_s251;

/* delay-load dispatch shape (c3f80/c3fd8/c4074/c4370/c44f0/c4794/
   c47e0 + C-owned c3dc4 resolver family): resolver call
   c3dc4(slot_ecx, procstr_rdx, r8, r9) -> rax fnptr; absent ->
   0xc0000225 (c3f80/c3fd8) / bare ret (c4794/c47e0) /
   fallback import call (c4074 CompareStringW a97390, c4370
   GetTempPathW a97158, c44f0 InitCritSec a972c0); present ->
   r10=cookie-sm68 (movabs), restage args, call/jmp *[a97c18].
   Cookies: c3f80 0xbdc017da34d1c070, c3fd8 0x9058164776d4f870,
   c4074 0xab8817f47a550870, c4370 0xa3e5bf4030d1b870,
   c44f0 0x82a03e5032d2da70, c4794 0xad3cafca36562870,
   c47e0 0x85f13e9656da4870. Slots (ecx): 1=CompareStringEx
   (c4074 body; C c4820 probe), 5=GetTempPath2W, 0xf=InitCSEx,
   0x17=RoInitialize, 0x18=RoUninitialize, 0x19=AppPolicyProcTerm,
   0x1a=AppPolicyThreadInit. Names (pefile s251): rdx/rcx strings
   'CompareStringEx'@a99e60, 'InitializeCriticalSectionEx'@a99b30,
   'GetTempPath2W'@ab7a78, 'RoInitialize'@ab7b40,
   'RoUninitialize' tail@ab7b58, 'AppPolicyGetProcessTermination
   Method'@ab7b70, 'AppPolicyGetThreadInitializationType'@ab7ba0.
   Registration c4850 (C-owned) writes 11 resolver triples incl
   slots 0x13+; c49ac resets [ced400+0..0xf8) 31 qwords to cookie
   [cb9010]. Slot cache: [0x140ced400] qword[31] (c3dc4 index). */
typedef struct crt_delay_slot_cache_s251 {
    uint64_t slot[31];   /* 0x140ced400, cookie-filled by c49ac */
} crt_delay_slot_cache_s251;

/* stream public-wrapper frame (c5434/c596c/c5ac8 + s250 c17b8 twin):
   stack state [-0x40] ctx-ptr slot, [-0x30] zero byte, locale seed
   16B [cbc658]->[-0x28] + byte[-0x18]=1 gated [cecccc]==0,
   byte[-0x18]==2 -> clear [ctx+0x3a8] bit1 (&~2), byte[-0x10]!=0 ->
   a98f0(ctx)[+0x20]=[-0x14], byte[-0x8]!=0 -> a98f0(ctx)[+0x24]=
   [-0xc]. Callees differ: c5434->c54cc (locked write), c596c->
   c5a04 (close dispatch), c5ac8->c5b60 (close forward core). */

/* atexit/init-table + fd/stream globals touched s251 (pefile s251):
   [0x140cecf30] fd page table (128 qwords, c242c walk 0x400)
   [0x140ced330] dword fd count (c21f8/c4b98/c6220 bounds)
   [0x140ced340]/[0x140ced348] stdin/stdout stream-record globals
     (c332c seek-init attach targets; free-all s250 ba3a0)
   [0x140ced350..ced3f8] handle table 21 qwords (c49d0 close-all)
   [0x140ced400] delay slot cache 31 qwords (c49ac fill)
   [0x140cecaa8] qword FILE-slot table ptr (c3c24 scan, c4a14 walk)
   [0x140cecaa0] dword FILE-slot count (c3c24 end, c4a14 bound)
   [0x140cecab0] dword stream create-counter (incl c332c/c3a78/c3b14)
   [0x140cecccc] dword locale-init flag (wrapper seed gate)
   [0x140ceccd4] dword default mode flags ([spec+4] seed c34b0/c3774)
   [0x140ced338] qword gap-predicate target (gap c32c8: [cb9010]|1
     cmp sete -- s251 sighting, NOENTRY) */
typedef struct crt_stream_globals_s251 {
    void *fd_pages;      /* 0x140cecf30 */
    int32_t fd_count;    /* 0x140ced330 */
    void *stdin_rec;     /* 0x140ced340 */
    void *stdout_rec;    /* 0x140ced348 */
    uint64_t handle_table[21]; /* 0x140ced350..0x140ced3f8 */
} crt_stream_globals_s251;

/* ===== E s252 types: window 0x1409c6b64..0x1409cba76 (i18517..i18596)
   MSVC CRT: strcoll/locale-convert (c6c54/c75c0), stream putc/lseek/read/write
   cluster, pipe/fdopen, itoa cores, spawn/fullpath, FP-math errno wrappers,
   AppPolicy caches, timezone fetch. All offsets from s252 objdump evidence. */
typedef struct crt_stream_mode_spec_s252 {
    uint8_t  flag0;       /* +0x00 mode byte: 0x80 set-range kind, 0x10 sign-flag */
    uint8_t  _pad1[3];
    uint32_t access;      /* +0x04: 0x80000000 / 0x40000000 / 0xc0000000 (c865c) */
    uint32_t kind;        /* +0x08: 0..5 from (mode&0x700)>>8 chain (c865c) */
    uint32_t sub;         /* +0x0c: width code 0..3 (c865c r8d 0x10..0x50 map) */
    uint32_t flags;       /* +0x10: 0x80 seed, bit16/bit12 legs (c865c) */
    uint32_t flags2;      /* +0x14: bitfield bts 0x19/0x1a/0x1b/0x1c (c865c) */
} crt_stream_mode_spec_s252;

typedef struct crt_errno_ctx_s252 {
    uint32_t code;        /* +0x2c ctx errno code stamps (c8fb0/c91ec/c92e8) */
    uint8_t  flag30;      /* +0x30 set on error legs */
    uint32_t code34;      /* +0x34 */
    uint8_t  flag38;      /* +0x38 */
} crt_errno_ctx_s252;

typedef struct crt_math_errno_table_row_s252 {
    uint32_t code;        /* +0x00: 0x5..0x26 (ca218 pefile read) */
    uint32_t _pad4;
    const char *name;     /* +0x08: exp/pow/log/.../_nextafter */
} crt_math_errno_table_row_s252;

/* window globals touched (s252 objdump):
   [0x140ced500] dword AppPolicy-thread-init cache (ca3ec xchg 1/2)
   [0x140ced508]/[ced50c]/[ced510] gap-caa20 timezone offset seed dwords
     (0x708000007080 / 0x100000001 / 0xfffff1f0fffff1f0) -- gap-lane data
   [0x140ced654] dword stream-mode flag word (c865c ~flag & r14d gate)
   [0x140ab8210..0x140ab83e0] 29-row math-errno name table (ca218)
   [0x140ab84c4..0x140ab84dc] ext strings '.\\' '.com' '.exe' '.bat' '.cmd' (cb828)
   [0x140ab8200]=+inf [0x140ab8208]=DBL_MAX (c9b90 clamp loads)
   [0x140bb3cc0]=+0.0 [0x140bb6350]=-0.0 (c9b90 sign rows) */
typedef struct crt_apppolicy_cache_s252 {
    int32_t thread_init_cached; /* 0x140ced500 */
    uint32_t tz_seed_508;   /* 0x140ced508 */
    uint32_t tz_seed_50c;   /* 0x140ced50c */
    uint32_t tz_seed_510;   /* 0x140ced510 */
} crt_apppolicy_cache_s252;

/* ===== E s253 types: window 0x1409cba78..0x1409d1d9a (i18597..i18676)
   MSVC CRT continuation: spawn/fullpath (cba78/cbf30), CompareString ordinal
   (cc2f8/cc67c), fd-table alloc/snapshot (cbcd4/ccb24/ccc1c/ccdd4), x87 FP
   (cd048/cd35c/cd498), env putenv/getenv (cd6ec/cdab4/cecc0/cf018/ceb14),
   locale snapshot build (ce400/ce670/ce7a4/ce218/ce180), TLS buffer
   new/clone (cf88c/cfe14/d0130/d0578). All offsets from s253 objdump. */
typedef struct crt_fd_table_row_s253 {
    void *cs;              /* +0x00 CRITICAL_SECTION (c44f0 init, a974a0 delete) */
    int32_t field_08;      /* +0x08: -1 seed (ccb24 orq $-1) */
    uint32_t flags_0c;     /* +0x0c: 0xa at +0xc, 0xa0a0000 at +8 (ccb24) */
    uint8_t flag_38;       /* +0x38 bit0 allocated (ccdd4 set, ccfd0 test) */
    int64_t handle_28;     /* +0x28 OS handle, -1 free (cccec/ccf14) */
} crt_fd_table_row_s253;  /* row stride 0x48, block 0x1200 = 64 rows (ccb24/ccbcc) */

typedef struct crt_locale_snapshot_s253 {
    int32_t codepage;      /* +0x04: 0xfde9 = UTF-8 sentinel (ce218/ce7a4) */
    int32_t field_08;      /* +0x08 */
    int32_t flags_10;      /* +0x10: bits 1/2/4/8/9 locale resolve flags (d0ef8) */
    int32_t len_14;        /* +0x14 name length (d0ef8/d194c) */
    int32_t is3_18;        /* +0x18 len==3 bool (d0d90), +0x1c second (d0d90) */
    uint32_t flags_3a8;    /* +0x3a8 bit1 cleared after snapshot (multiple) */
    const wchar_t *name_220; /* +0x220: ja-JP/zh-CN/ko-KR/zh-TW ptr (ce7a4) */
    uint8_t namebuf_258[0x40]; /* +0x258 copied locale name (d0ce8/d0ef8) */
} crt_locale_snapshot_s253;

typedef struct crt_thread_local_buffer_s253 {
    int32_t refcount_10;   /* +0x10 atomic count (d0b68 lock add -1) */
    void *holder_e0;       /* +0xe0 refcount holder (cf88c install) */
    void *field_e8;        /* +0xe8 */
    void *holder_f0;       /* +0xf0 */
    void *inner_f8;        /* +0xf8 inner buffer ptr */
    void *sub_100;         /* +0x100 sub-object */
    void *clone_120;       /* +0x120 clone slot (d0578 store) */
    uint8_t members_38[6][0x20]; /* +0x38.. string members (d0470 sweep) */
    int32_t ready_15c;     /* +0x15c ready flag (d0578 =1) */
} crt_thread_local_buffer_s253;

/* window globals touched (s253 objdump):
   [0x140cecf30] fd-table block ptr array (64 blocks x 0x40 entries)
   [0x140ced330] fd allocated count (+0x40 per block, cap via 0x2000 checks)
   [0x140ced5f0]/[ced5f8]/[ced600]/[ced608]/[ced60c]/[ced630]/[ced638]
     locale snapshot seeds + once-flags (ce400/ce728/ceaec)
   [0x140ced640] process heap handle (cc710/cf564)
   [0x140ced648] heap-size cache word (cf764 gap, 0x4000 default)
   [0x140cecc68]/[cecc70]/[cecc78]/[cecc80] narrower/wide env arrays (cecc0/cf018)
   [0x140cbc430]/[cbc438]/[cbc440]/[cbc488]/[cbc490] sentinel name ptrs (cfda8)
   [0x140cbc990]/[cbc9a8]/[cbcaa9]/[cbcbbc0]/[cbccd0]/[cbcdd0]/[cbcde0]
     locale table seeds (ce180/ce728/ce7a4)
   [0x140cbc668] string member sentinel (d0968/d0b68)
   [0x140ab84e0]=+inf double (cd048 clamp) [0x140bb6350]=-0.0 (cd048 sign)
   [0x140ab9518]='ACP' [ab9508]='utf8' [ab9520]='utf-8' [ab9530]='OCP' (wide)
   [0x140ab8518]='ja-JP' [ab8528]='zh-CN' [ab8538]='ko-KR' [ab8548]='zh-TW' (wide)
   [0x140ab9538] 10-word codepage table (d16fc/c9-type scans) */
typedef struct crt_locale_globals_s253 {
    void **fd_blocks;      /* 0x140cecf30 */
    int32_t fd_count;      /* 0x140ced330 */
    void *heap_handle;     /* 0x140ced640 */
    int32_t codepage_flag; /* 0x140ced608 */
    uint8_t init_once_60c; /* 0x140ced60c */
} crt_locale_globals_s253;

/* ===== E s254 types: window 0x1409d1d9c..0x1409d907f (i18677..i18756)
   MSVC CRT continuation: locale wide/narrow codepage resolvers (d1d9c/d1ed0-C),
   wide-to-multibyte + TLS-buffer fetch (d2150/d22cc), CPU AVX detect (d24a0),
   string compare dispatch/locale (d4270/d42b8/d4458/d44a8 + gap cores d4224/d440c),
   stream flush locked (d4720/d47b8), getfullpath env (d4bc4/d4ebc),
   x87 FP normalize/control (d528c/d533c/d5380/d6628/d66c0), putenv dispatch
   (d54b0), console handle (d6420 + C d63cc/d643c), log/logf stubs (d6980/d6a38/
   d6a58 + C d6960/d69a0), stream-record cookie seal/dispatch (d6afc..d6e84),
   PE header validate (d6cb0 + gap d6c60/d6d00), math acos/asin/atan2/atanf/acosf/
   sin-entry (d6f4c/d7418/d7888/d8384/d71ec/d8b80). All offsets from s254 objdump. */
typedef struct crt_locale_snapshot_s254 {
    int32_t codepage_c;      /* +0x0c: 0xfde9 = UTF-8 sentinel (d54b0/d5a34) */
    int32_t flags_10;        /* +0x10: bits 1/2/4/8/9 locale resolve flags (d1ed0-C) */
    int32_t len_14;          /* +0x14 name length */
    int32_t is3_18;          /* +0x18 len==3 bool, +0x1c second (d1ed0-C) */
    uint8_t byte_19[0x100];  /* +0x19 ctype table indexed by byte (d5404 bit2 space) */
    uint32_t flags_3a8;      /* +0x3a8 bit1 cleared after snapshot (multiple) */
    int32_t word_110_table;  /* +0x110 byte-fold table ptr (d44a8/d42b8) */
    int64_t mode_138;        /* +0x138 legacy-mode flag: 0 -> gap core leg (d42b8) */
    int32_t lcid_b4;         /* +0xb4 len==3 bool store (d1ed0-C) */
    const wchar_t *table_98; /* +0x98 wide name table (d1d9c alpha-count walk) */
} crt_locale_snapshot_s254;

typedef struct crt_stream_frame_s254 {
    void *snap_00;           /* +0x00 snapshot ptr (d4720 frame [-0x40]) */
    int32_t line_2c;         /* +0x2c errno slot (d47b8 0xc/0xd legs) */
    uint8_t flag_30;         /* +0x30 error-pending byte (d47b8) */
    int32_t code_34;         /* +0x34 error code (d47b8 GetLastError store) */
    uint8_t flag_38;         /* +0x38 seek-error byte (d47b8) */
    uint8_t mode_18;         /* frame-local mode byte at [-0x18] (d4720: 1=sentinel, 2=clear-bit1) */
} crt_stream_frame_s254;

typedef struct crt_stream_record_ctx_s254 {
    void *cookie_38;         /* +0x38 cookie record (d6afc/d6b78/d6d30/d6db8 base) */
    int32_t cookie_word;     /* +0x00 via [cookie]: idx<<4 table base (d6d30) / mask base (d6b1c) */
    int32_t cookie_plus4;    /* +0x04 flags word tested &0x66 path (d6b78/d6d30/d6db8) */
    int32_t cookie_plus8;    /* +0x08 align mask when bit2 set (d6b1c) */
    void *table_10;          /* +0x10 fold table ptr via [ctx+0x10]->[+8] count (d6b1c) */
} crt_stream_record_ctx_s254;

/* window globals touched (s254 objdump):
   [0x140ced330] fd allocated count (d41c4-C gate)
   [0x140ced64c]/[ced650] CPU AVX flags (d24a0 stores, d8600/d8b80 guard-read)
   [0x140ced658] wide/multibyte state word (d5a34 default when r9==0)
   [0x140ced660] multibyte->wide state dword (d64fc-C encode core)
   [0x140cecccc] locale mode flag: 0 -> gap core, !=0 -> locale dispatch (d4270/d4458/d4720)
   [0x140cbced0] console handle cache (-2 sentinel, d63cc-C/d643c-C/d6420)
   [0x140cbced8] FTZ/DAZ enable byte (d66c0 gate)
   [0x140ab83e0]='pow' [aba970]='powf' [ab83e4]='log10' [ae30d8]='log' [abf938]='logf'
     [ae308c]='acos' [ae3094]='asin' [bb6710]='acosf' [bb6730]='asinf' (pefile s254)
   [0x140bb6350]=-0.0 double (sign flip masks) [bb6380]=-0.0 float
   [0x140bb4640]=1.0 double [bb4670]=pi/2 [bb4700]=pi [bb44f8]=pi/2f [bb51c4]=-pi/2f
     [bb434c]=1.0f [bb50b0]=-1.0f [bb4830]=pi f (pefile s254)
   [0x140a97d80]/[a97d90]/[a97dc8] qword-only CRT entry tables (d5498/d24a0/d6420)
   [0x140a97380] GetLocaleInfoW-class IAT (d1d9c 0x20000001 probe)
   [0x140a97510] setenv IAT (d54b0 final set)
   [0x140a97420] stream read IAT (d6e84) */
typedef struct crt_locale_globals_s254 {
    int32_t fd_count;        /* 0x140ced330 */
    int32_t avx_flag_64c;    /* 0x140ced64c */
    int64_t avx_flag_650;    /* 0x140ced650 (qword; d8600 cmpl dword at +0) */
    int32_t locale_mode;     /* 0x140cecccc */
    void *console_handle;    /* 0x140cbced0 */
    uint8_t ftz_flag;        /* 0x140cbced8 */
} crt_locale_globals_s254;

/* ---- s255 (window 0x1409d9080..0x1409e12ae, i18757..i18836): CRT trig/exp
   errno stubs + stack-descriptor ctx save/restore frame (see PROGRESS-E s255).
   Layouts recovered from objdump s255 (e255_dcf00_full.txt / e255_dd000_full.txt);
   dc924/c8-cbe0/cc78 stub arg packs from e255_dc924_full.txt etc. Offsets in comments. */
typedef struct crt_thread_ctx_frame_s255 {
    void *fn_ptr;            /* +0x00 saved [ctx+0x50] target (dd000 store @0x1409dd030; dcf00 call-target [rcx] cmp @0x1409dcf1d) */
    void *rbx;               /* +0x08 */
    void *rsp_saved;         /* +0x10 (dd000 lea rsp+8 @0x1409dd023; dcf00 rsp restore @0x1409dcfa8) */
    void *rbp;               /* +0x18 */
    void *rsi;               /* +0x20 */
    void *rdi;               /* +0x28 */
    void *r12;               /* +0x30 */
    void *r13;               /* +0x38 */
    void *r14;               /* +0x40 */
    void *r15;               /* +0x48 */
    void *ret_fn;            /* +0x50 (dd000 [rsp] store @0x1409dd02c; dcf00 jmp *rdx=[rcx+0x50] @0x1409dcfa0) */
    uint32_t mxcsr;          /* +0x58 (dd000 stmxcsr @0x1409dd034; dcf00 ldmxcsr @0x1409dcf45) */
    uint16_t x87_cw;         /* +0x5c (dd000 fnstcw @0x1409dd038; dcf00 fldcw @0x1409dcf4b) */
    /* +0x60..+0xff: xmm6..xmm15 packed (dd000 movdqa stores @0x1409dd03b..084; dcf00 loads @0x1409dcf4e..97e) */
    uint64_t xmm_regs[20];   /* +0x60 xmm6, +0x70 xmm7 ... +0xf0 xmm15 (10x16B) */
} crt_thread_ctx_frame_s255; /* 0x100 bytes */

typedef struct crt_errno_stub_frame_s255 {
    /* Stack errno-record built by dc924/dc9c8/dcbe0/dcc78 (s255 objdump):
       [rsp+0x20]=8 (size) [rsp+0x28]=0x21/0x22 (type) [rsp+0x30]=x-value
       [rsp+0x38]=0.0 [rsp+0x40]=1 (errno-present) r9=1; rcx=name-str, edx=code(arg r8d),
       r8=bits-of-result (quiet-nan 0xfff8.../0xffc00000). d57ac (double, C-owned) /
       d58d4 (float, C-owned) dispatch on this frame. */
    uint32_t arg_size;       /* +0x20 = 8 */
    uint32_t arg_type;       /* +0x28 = 0x21 (exp-family 0x11/0x12 + 0x22 duals in dcbe0) */
    double in_val;           /* +0x30 */
    double zero_val;         /* +0x38 = 0.0 */
    uint32_t flag1;          /* +0x40 = 1 */
} crt_errno_stub_frame_s255; /* 0x48 bytes (rsp-relative s255) */
/* E s256: stack-descriptor frame layout (shared by the 80-head glue window
   i18837..i18916). Every head takes frame in rdx (saved to rbp; [rsp+0x10]
   echo in the 0x140c08b40 family). Frame-relative field offsets seen:
   +0x20/+0x30 flag dwords (bit0/1/2/3/4 destroy-once guards), +0x28/+0x38/
   +0x40/+0x48/+0x50/+0x58/+0x60/+0x68/+0x80/+0x88/+0x90/+0x98/+0xa8/+0xb0/
   +0xb8/+0x118/+0x138/+0x280 subobject/ptr fields (lea = address-of for
   string/list destroys; mov = dereferenced ptr for sized-delete/str16).
   Callees: 0x14017b520 mm_string_destroy (B-owned), 0x140172450 jmp-stub
   -> 0x140172de0 string_clear_and_reset_sso (E-owned s120), 0x1409550a0
   char16-ptr sized-delete (deref-then-free 0x10), 0x14095c65c sized-delete
   thunk (C/F-owned, jmp 0x14015a780), 0x14095c928 array-destroy-backward
   (F/I/J/C-owned), 0x14018dfe0/0x14018e2a0 holder-release (A-owned),
   0x14018e060/0x14018e090 elem-dtors (A/F/I/J-owned), 0x1408da8b0 list-clear
   (unowned), 0x14017b8c0 pw_str16_assign_cstr_noguard (E/I-owned),
   0x14008fce0 ret-$0 shared void stub (E/A/F/G/I/J-owned). */
typedef struct crt_frame_desc_s256 {
    uint32_t flag_dword_20;   /* +0x20 destroy-once flags (bits 0..4; e1320..e37a8 family) */
    void *field_28;           /* +0x28 str16/str obj ptr or lea-target (e1410/e14ae mov; e1510/e1536 lea) */
    uint32_t flag_dword_30;   /* +0x30 second flag dword (e15e0/e17d6/e19f8/e39e0 family) */
    void *list_hdr_40;        /* +0x40 list-clear target (e3940 calls 0x1408da8b0) */
    void *list_hdr_70;        /* +0x70 list-clear target (e3988 calls 0x1408da8b0) */
} crt_frame_desc_s256; /* partial layout; offsets above are frame-relative (rbp=rdx) */
/* E s257: frame-layout extension from window i18917..i18996 (all unw
   0x140bfce08; no 0x140c08b40 punch-through this window). New/expanded
   frame fields vs s256: flag dword +0x24 (e74b0 bit1 mov[f+0x28],
   e74d6 bit2 lea[f+0x30]), flag dword +0x50 (e5800 bit1 -> audio holder
   0x1401ac7b0-D at [f+0xb8]), lea targets +0x90/+0xa8/+0xb8/+0xc8/+0xe8
   (17b520 family e5f16..e6002, flag bits 4/8/0x10/0x20/0x40 on +0x20),
   +0xd0 (e8260/e8289 172450, flag +0x30 bits 1/2), +0x130 (e6f9c/e6fc5
   172450, flag +0x20 bits 1/2), +0x150 (e700c..e7093 172450, flag +0x30
   bits 1/2/4/8), mov +0x100 sized-delete 0x58 (e55fc). New callees:
   0x1401aba50 unowned thunk (edx=0; jmp 0x1408eca40 holder-assign,
   A/I/F-conflicted), 0x1401c5790 unowned (rcx+=8; jmp 0x140172de0
   string_clear_and_reset_sso E/I), 0x1401c57b0 unowned (rcx+=0x20:
   call then jmp 0x140172de0), 0x1401723e0 unowned vtable-swap stub
   ([rcx]=0x140a99918 then =0x140a99808; call 0x14095e0bc),
   0x1401addb0/0x1401bc330/0x1401bc360/0x1401bc3a0/0x1401bc3e0 unowned
   elem-dtors for 0x14095c928 array legs (edx 0x18/r8d 5 and
   0x28/r8d 1/2/4/0x18 families). No new struct: same crt_frame_desc
   shape, wider field set. */
/* E s258: frame-layout extension from window i18997..i19076 (all unw
   0x140bfce08; no 0x140c08b40 punch-through). New/expanded frame fields
   vs s257: flag dword +0x34 (e90a8 bit1 lea[f+0x160]->1c4020, e90dd
   bit2 lea[f+0xf0]->1c4020, e91c6 bit4 lea[f+0x130]->172450),
   flag dword +0x38 (e951c bit1 mov[f+0x68]->173b00),
   flag dword +0x40 (e9488 bit1 lea[f+0x60]->1c8460),
   flag dword +0x58 (e8f88 bit1 mov[f+0x78]->1c8460),
   flag dword +0x50 x2 bits 1/2/4 (e92bc/e932d mov[f+0x178],
   e9380/e93c1/e9426 mov[f+0x108] ->1c8460; s257 +0x50 was audio-holder
   bit1 only -- now also 1c8460 legs),
   flag +0x30 bits up to 0x800 (e82b2..e8437 172450 run: bits
   4/8/0x10/0x20/0x40/0x80/0x100/0x200/0x400/0x800 on lea +0xf0/+0xd0/+0x110),
   flag +0x20 bits 1/2/4/8 (e8e4c..e901c 8d6c10/172450 and
   9928..9c37 + a1d8..a5b7 17b520 mm_string_destroy legs, bits 1..0x10),
   mov sized-delete fields +0x40 (0x338), +0x48 (0x50), +0x60 (0x88/0xa0),
   +0x80 (0x60/0x88/0x128), +0x90 (0x50/0x60/0x88), +0x98 (0x48/0x50/0x88/0x128).
   New callees: 0x140173b00 facet_ptr_deleting_dtor_trampoline (E s117
   gap leaf: rcx=[rcx]; if rcx!=0 jmp *vt[0] with edx=1),
   0x1401c4020 unowned (reads [rcx+0x38] subobj, calls vt+0x20 with
   edx=(subobj!=rcx), zeroes [rcx+0x38]),
   0x1401c8460 unowned (hinge unlink via 932130 + sized-free 0x60,
   then [rcx] dtor 1c40f0 + sized-free 0x128),
   0x1408d6c10 embedded_ptr_sized_delete_128 (E s177 / I
   embedded_ptr_sized_delete_128_thread, CONFLICTS.md; dtor 1c40f0 then
   jmp 95c65c edx=0x128). No new struct: same crt_frame_desc shape. */
/* E s259: frame-layout extension from window i19077..i19156 (all unw
   0x140bfce08; no 0x140c08b40 punch-through). New/expanded frame fields
   vs s258: flag dword +0x20 bits 8..0x200000 (ea5dd..ea944 17b520 run: bits
   0x8/0x10/0x20/0x40/0x80/0x100/0x200/0x400/0x800/0x1000/0x2000/0x4000/
   0x8000/0x10000/0x20000/0x40000/0x80000/0x100000/0x200000 on lea
   +0x58/+0xc0/+0x48/+0x28/+0x68/+0x78/+0x38/+0x98 - the widest
   single-flag bit range sighted in the glue run, 19 heads; continuing
   after ea944 with bits 1/2/4/8/0x10/0x20/0x40/0x80/0x100/0x200/0x400/
   0x800 on lea +0x28/+0x38/+0x58/+0x48 in eb8bc..ec10e),
   flag dword +0x30 bits 1..0x4000 (eae2c..eb1b3 17b520 run: bits
   1/2/4/8/0x10/0x20/0x40/0x80/0x100/0x200/0x400/0x800/0x1000/0x2000/0x4000
   on lea +0x58/+0x38/+0x68 - 15 heads; combined with s258's flag+0x30
   bit-ladder 4..0x800 on 172450 legs, +0x30 now spans bits 1..0x4000),
   flag dword +0x48 bits 1/2 (ebd48 bit1 lea[f+0x58], ebd7a bit2
   lea[f+0x38] -> 17b520; first flag dword +0x48 in the glue run),
   flag dword +0x50 bits 1/2/4/8 (eaa4c..eaad0 17b520 legs on lea
   +0x88/+0x98/+0x68/+0x58; s258 +0x50 was 1c8460 legs - now also
   17b520 legs at +0x88+),
   mov sized-delete fields +0x80 (ea970 0x50), +0x70 (ea9c4 0x88,
   ea9ed 0x2480), +0xb0 (eab00 0x50, eacec 0x88, ead18/ead6d/eadc2 0x148),
   +0xa0 (eab54 0x88, eab80 0x60, eabe4..eacc0 0x88 x7),
   +0x30 (ead44 0x88), +0x38 (ead99 0x88, eb4ca 0x4050, eb750 0x18),
   +0x60 (eb3a2 0x58, eb590 0xa8). New callees: 0x14095c65c
   crt_heap_free_sized_thunk / sized_delete_thunk (C/F-owned, thunk
   ignores edx per SYMBOLS-A/F), 0x14095c928 backward array destructor
   iterator (CONFLICTED C/F/J/I: construct_array_with_ctor_no_cookie /
   eh_array_destroy_backward_f(_thread) / eh_vector_destructor_iterator_backward;
   s259 legs eb4a0/eb503 pass rcx=lea[f+0x50], edx=0x10 stride, r8d=0x42/0x40
   count, r9=17b520 elem dtor). No new struct: same crt_frame_desc shape. */

/* E s260 comment (2026-12-10 session 260): window i19157..i19236 =
   0x1409ec145..0x1409edff2 (80 entries, all unw 0x140bfce08, scan F
   owners=[] for all 80 heads + anchor 0x1409ec10e + 35 gap starts).
   NO new struct; same crt_frame_desc shape as s255-s259. Field
   census s260 (objdump-verified): flag dword +0x20 bits
   0x1000..0x800000 (ec145..ec38a 17b520 run, continuation of s259
   ea5dd..ea944 ladder into a THIRD TU copy), flag dword +0x68
   bits 1/2 (ec3dc bit1 lea[f+0x58], ec402 bit2 lea[f+0x30] ->
   17b520), flag dword +0x48 bits 1/2 on 17b520 legs (ec4b8 bit1
   lea[f+0x50], ec4ea bit2 lea[f+0x38]; second TU +0x48 family --
   s259 ebd48/ebd7a were the first), flag dword +0x20 bits 1/2/4/8
   + 0x80..0x800000 repeat (ec60c..ec9bc second full ladder on
   17b520), flag dword +0x30 bits 1/2 on 17b520 legs (eca0c bit1
   lea[f+0x50], eca32 bit2 lea[f+0x40]), flag dword +0x20 bit1
   bit1/2 on 8dcbf0 legs, flag dword +0x50 bit2 lea[f+0x108] ->
   8dcbf0 (ecfe8; frame field +0x1b0/+0x1f0/+0x190/+0x150 are the
   s260 maxima for 8dcbf0 lea legs: ed4b8 +0x1b0, ed69e +0x1f0,
   ed71b +0x190, ed511 +0x150), flag dword +0x38 bit1 lea[f+0x50]
   -> 8dcbf0 (ed2a8; new flag dword +0x38 on 8dcbf0), flag dword
   +0x40 bits 1/2/2/8 (edb50 1 mov[f+48], edb82 2 mov[f+48],
   edc60 2 lea[f+f0], edc95 8 lea[f+110] -> 8dcbf0). Callee census
   s260: 46x 0x14017b520 mm_string_destroy (B-owned), 32x
   0x1408dcbf0 (jmp 0x1408edb20 wide-string16 destroy: frees
   [obj] buf via 95c65c sized-free when cap [obj+0x18]>=8, zeroes
   {buf@+0x10=0, cap@+0x18=7, word@+0=0} -- objdump s260),
   1x 0x140172450 (jmp 0x140172de0 narrow-string destroy:
   cap [obj+0x18]>=0x10 -> 95c65c free, zeroes {len@+0x10=0,
   cap@+0x18=0xf, byte@+0=0} -- objdump s260; ecbf0 leg:
   flag+0x20 bit1, rcx=mov[f+0x40]), 1x 0x14095c65c sized-delete
   (edcdc: edx=0x40, rcx=mov[f+0x78], unconditional). NO 0x140c08b40
   punch-through (80/80 = 0x140bfce08, same as s257/s258/s259).
   bfce08 run now i18917..i19236 contiguous (s257+s258+s259+s260,
   320 entries). Gaps: 35 NO-.pdata accessor regions (lea/mov+jmp
   tails to 17b520/8dcbf0/8dc680/172450/1ef380/169e40/169d80/
   169ca0/16a280/1750a0/17b330/8b2490/1c4020/89d180/8d52a0/8dbac0/
   8d5420/8d4100/95c788/8d4fd0/8d4fc0/1efc90/1ef130/1b9fa0/8d4eb0/
   1f00f0/1712b0/1afa20/1df6a0/1f5330/8d78f0). */
/* E s261 window i19237..i19316 = 0x1409ee01c..0x1409ef6dd (80 entries,
   all unw 0x140bfce08; anchor i19236 0x1409edfcc sighted s260):
   74x flag-gated 0x14017b520 mm_string_destroy (B-owned) -- flag+0x20
   bits 1/2/4/8/0x10/0x20/0x40 legs (ee01c bit1 lea[f+0x28], ee2fe bit2
   lea[f+0x38], ee988..eee73 ladder bits 1..0x80000 across two TU
   copies, ef10c..ef2b6 ladder bits 1..0x100 lea[f+0x78/0x88/0x28/0x98],
   ef334 bit1 lea[f+0x38], ef396..ef6b7 ladder bits 0x40..0x40 incl.
   mov[f+0xa0] ef500 + mov[f+0xb0] ef5d0 legs), flag+0x30 full ladder
   bits 1..0x100000 on 17b520 (ee458 bit1 lea[f+0x100] .. ee902
   bit0x100000 lea[f+0xf0]; fields to +0x310 ee89a -- window maxima);
   5x unconditional sized-delete via 0x14095c65c (RAW, C/F thunk:
   ee21c edx=0x4a0 mov[f+0x48], ee239 edx=0x18 mov[f+0x48],
   eeefc edx=0x4a0 mov[f+0x30], eef9c edx=0x4a0 mov[f+0x68],
   ef050 edx=0x4a0 mov[f+0x30]); 1x 0x14095c928 backward-array-destroy
   (ee34c 45B: rcx=&0x140d0a900, r9=&0x1401addb0, r8d=0xaa3, edx=0x18,
   unconditional). NO 0x140c08b40 punch-through (80/80 = 0x140bfce08).
   bfce08 run now i18917..i19316 contiguous (s257+s258+s259+s260+s261,
   400 entries). Gaps: 26 NO-.pdata accessor regions (lea/mov+jmp
   tails to 17b520/17b330/8dbac0/8d4d90/8d4e20/8d4d60/8d4d50/89d180/
   1f7a00/95c788/8d4cb0/8d4bf0/1b9f20/8d4fc0/8dcbf0/193010/8da980/
   20f010/1b9f60 -- largest ee042 gap 474B). */
/* E s262 comment (2026-12-10 session 262): window i19317..i19396 =
   0x1409ef6dd..0x1409f13ac (80 entries, all unw 0x140bfce08, scan F
   owners=[] for all 112 heads + anchor 0x1409ef6b7 + 31 gap starts).
   NO new struct; same crt_frame_desc shape as s255-s261. Field
   census s262 (objdump-verified): flag dword +0x20 bits 0x80/0x100
   (ef6dd bit0x80 lea[f+0x38], ef708 bit0x100 lea[f+0x28] ->
   17b520), flag dword +0x50 bit1 mov[f+0x110] (f0070 -> 17b520;
   NEW flag+0x50 17b520 mov-leg), flag dword +0x20 bit1 mov[f+0x110]
   (f00a0 -> 17b520), flag dword +0x60 bits 0x10000/0x20000/
   0x80000/0x100000/0x200000 (f0409..f04d3 -> 17b520; NEW flag+0x60
   dword), flag dword +0x34 bits 0x40000000/0x80000000 (f0b74/
   f0b9f -> 17b520; top-of-word bits, beyond s258 flag+0x34 bits
   1/2/4), flag dword +0x30 bits 1/1/2/4/8/0x10/0x20/0x40/0x80/
   0x100 (f0bca..f0dad -> 17b520; second-TU copy of s261 ladder,
   truncated at bit0x100), flag dword +0x20 bit1 mov[f+0x48]
   (f0e4c -> 17b520). Callee census s262: 22x 0x14017b520
   mm_string_destroy (B-owned), 53x 0x14095c65c sized-delete (C/F
   thunk, sizes 0x30x13/0x18x9/0x28x7/0x20x5/0x10x4/0x40x3/
   0x38x3/0x58x2/0x4a0x2/0x48x2/0x50x1/0x60x1/0xe0x1; fields to
   +0x478 f0f90 -- window maxima; f0ddb..f138c tail run is a flat
   0x88-step mov ladder f+0x88..0x110 over one frame), 4x 0x14095c928
   backward-array-destroy (ef740 edx=0x18/r8d=0xaa3/rcx=&d0a900/
   r9=&1addb0; f0160/f0c00/f0c30 edx=0x58/r8d=0x87/r9=&21aca0 on
   mov[f+0xd0]/&[d07a80]/mov[f+0x30]), 1x 0x140172450 narrow-string
   destroy (efdb4 bit1 lea[f+0x38]; 172450 = jmp 0x140172de0).
   NO 0x140c08b40 punch-through (80/80 = 0x140bfce08, same as
   s257/s258/s259/s260/s261). bfce08 run now i18917..i19396
   contiguous (s257+s258+s259+s260+s261+s262, 480 entries). Gaps:
   31 NO-.pdata accessor regions (lea/mov+jmp tails to
   17b520/17b330/20f070/20f1b0/20f010/174ef0/174f10/17cf30/
   1bb100/1df670/89d850/8d4a60/8d6ad0/8d7e40/8dc680/1b9f20/
   1ad0a0/1af8d0/95c788/8d4d50/8d4d60 -- largest f04fe gap 1654B:
   136 identical lea[f+0x40]+jmp 17b520 stubs). */

/* E s263 comment (2026-12-10 session 263): window i19397..i19476 =
   0x1409f13ac..0x1409f1f3c (80 entries, all 32B, all unw 0x140bfce08,
   scan F empty s263 -- 0 endorsed/0 minted/80 sighted-only, same
   crt_frame_desc shape as s255-s262). NO new struct; same
   crt_frame_desc shape as s255-s262. Field census s263
   (objdump-verified): NO flag-gated heads this window (no
   17b520/95c928/172450 legs; s262 had 22/4/1). Callee census s263:
   80x 0x14095c65c sized-delete (C/F thunk, sizes
   0x18x21/0x28x14/0x20x13/0x30x12/0x38x8/0x40x5/0x10x4/0x48x2/
   0x70x1 f186c sole; fields flat +0x118..+0x390 step-8 ladder,
   each disp exactly once -- window maxima +0x390 f1f1c). NO
   0x140c08b40 punch-through (80/80 = 0x140bfce08, same as
   s257/s258/s259/s260/s261/s262). bfce08 run now i18917..i19476
   contiguous (s257+s258+s259+s260+s261+s262+s263, 560 entries).
   Gaps: 18 NO-.pdata accessor regions (mov+jmp tails to
   17b330 x16/17b520 x3/89d180 x2/NEW 89dd00 x2/NEW 8d4480 x1/
   NEW 8d4310 x1 -- largest f188c gap 96B: 6x mov[f+0x210]+
   0x10..0x60 jmp 17b330 stubs). */

/* E s264 comment (2026-12-10 session 264): window i19477..i19556 =
   0x1409f1f3c..0x1409f2aac (80 entries, 39x 32B + 41x 29B, all unw
   0x140bfce08, scan F empty s264 -- 0 endorsed/0 minted/80
   sighted-only, same crt_frame_desc shape as s255-s263). NO new
   struct; same crt_frame_desc shape as s255-s263. Field census s264
   (objdump-verified): NO flag-gated heads this window (no
   17b520/95c928/172450 legs; s263 also none). Callee census s264:
   80x 0x14095c65c sized-delete (C/F thunk, sizes
   0x18x19/0x28x11/0x30x10/0x20x9/0x38x6/0x10x5/0x50x4/0x58x3/
   0x48x3/0x40x2/0x60x2/0x68x2/0xe0x1 f2370 sole/0x98x1 f23e0 sole/
   0x80x1 f24f8 sole/0xa0x1 f2a0c sole; fields +0x20..+0x408 in five
   segments -- window maxima +0x408 f20fc, largest size 0xe0 f2370;
   4 exact (size,disp) twin groups, 75 distinct pairs). Lengths:
   first 29B (disp8-mov) heads in the bfce08 run (41/80). NO
   0x140c08b40 punch-through (80/80 = 0x140bfce08, same as
   s257/s258/s259/s260/s261/s262/s263). bfce08 run now
   i18917..i19556 contiguous (s257+s258+s259+s260+s261+s262+s263+
   s264, 640 entries). Gaps: 14 NO-.pdata accessor regions
   (mov+jmp tails to 17b520 x22/17b330 x3, NO new targets --
   largest f2165 gap 67B: 4 stubs). */

/* E s265 comment (2026-12-10 session 265): window i19557..i19636 =
   0x1409f2aac..0x1409f3530 (80 entries, 76x 32B + 4x 29B, all unw
   0x140bfce08, scan F empty s265 -- 0 endorsed/0 minted/80
   sighted-only, same crt_frame_desc shape as s255-s264). NO new
   struct; same crt_frame_desc shape as s255-s264. Field census s265
   (objdump-verified): NO flag-gated heads this window (no
   17b520/95c928/172450 legs; s264 also none). Callee census s265:
   80x 0x14095c65c sized-delete (C/F thunk, sizes
   0x18x23/0x28x10/0x10x9/0x38x8/0x20x6/0x48x6/0x58x4/0x98x3/
   0x40x3/0x30x3/0xa8x1 f2b7c sole/0xc8x1 f302c sole/0xb0x1
   f31bc sole/0x50x1 f31fc sole/0xa0x1 f335c sole; 80 distinct
   (size,disp) pairs, no exact twins; fields +0x20..+0x378 --
   main flat ladder f2aac..f343c f+0x120..+0x378 step-8 (76 heads,
   each disp exactly once) + 29B tail f349c..f3510 on low fields
   +0x50/+0x20/+0x48/+0x20). Window maxima: size 0xc8 f302c
   (200B, sole), disp +0x378 f343c. Lengths 76x 32B (disp32 mov) +
   4x 29B (disp8 mov). NO 0x140c08b40 punch-through (80/80 =
   0x140bfce08, same as s257-s264). bfce08 run now
   i18917..i19636 contiguous (s257+s258+s259+s260+s261+s262+s263+
   s264+s265, 720 entries). Gaps: 5 NO-.pdata accessor regions
   (mov/lea+jmp tails to 17b330 x1/17b520 x4/8dc680 x2 NEW/1750a0 x1
   NEW -- largest f345c gap 64B: lea[f+0x20]+jmp 8dc680 x2 +
   lea[f+0x50]+jmp 1750a0 + mov[f+0x48]+jmp 17b520 buried past
   12B int3 pads). */

/* E s266 (window i19637..i19716 0x1409f3530..0x1409f59c0, 80 entries,
   unw 0x140bfce08 uniform): sized-delete via 95c65c x59 (sizes
   0xc8 dominant x7, 0x1a8 sole f4510, fields +0x20..+0x138) +
   vector-destroy via 95c928 x12 (2 twin 6-slot ladders on bases
   [f+0x30]/[f+0xc0] -> elem-dtor 0x14023c1b0, edx=0x30 elem-size,
   (off,r8) {0x50/0x12,0x3b0/0x12,0x710/0x12,0xa70/0x12,0xdd0/0x71,
   0x2300/0xc5} -- F-owned c_network_packet_logger::dtor 0x14023c0e0
   family shape, sighted only) + flag-gated string-destroy via
   17b520 x9 (flags {0x20 x6,0x40 x2,0x30 x1}, masks {1,2,4,8}).
   Lengths 31x 32B + 28x 29B + 8x 38B + 6x 49B + 5x 52B + 1x 46B +
   1x 41B. NO 0x140c08b40 punch-through (80/80 = 0x140bfce08, same
   as s257-s265). bfce08 run now i18917..i19716 contiguous
   (s257+...+s266, 800 entries). Gaps: 44 NO-.pdata accessor regions
   (427 jmp stubs; NEW targets 89e050/8d4030/8d3f00/23dfe0/23e010/
   23c250/242040/8d3e80/8d3bd0/8d3b90/8d3ac0/8d3cb0/243110 --
   largest f3d7d gap 888B). No SYMBOLS-E rows minted s266 (0 owned,
   scan F empty x125); census-only, owner lane decides. */

/* E s267 (window i19717..i19796 0x1409f5a00..0x1409f745d, 80 entries,
   unw 0x140bfce08 uniform): sized-delete via 95c65c x56 (sizes
   0xc8 dominant x20, 0x140 sole f6750, fields +0x20..+0x1d8) +
   flag-gated string-destroy via 17b520 x24 (flags {0x20 x17,
   0x30 x7}, masks {1,2,4,8,0x10,0x20,0x40,0x80}, rcx lea x24 /
   mov x0). NO 95c928 vector-destroy legs this window (s266 had 12).
   Lengths 38x 32B + 24x 29B + 14x 38B + 3x 41B + 1x 43B. NO
   0x140c08b40 punch-through (80/80 = 0x140bfce08, same as
   s257-s266). bfce08 run now i18917..i19796 contiguous
   (s257+...+s267, 880 entries). Gaps: 32 NO-.pdata accessor
   regions (244 jmp stubs; NEW targets 249d60/8d28a0-NOENTRY/
   24b140/247ca0 -- largest f71f8 gap 376B). No SYMBOLS-E rows
   minted s267 (0 owned, scan F empty x113); census-only, owner
   lane decides. */

/* E s268 (window i19797..i19876 0x1409f745d..0x1409f8de8, 80 entries,
   unw 0x140bfce08 uniform): sized-delete via 95c65c x51 (sizes
   0xc8 dominant x17, 0x200 sole f7fea, fields +0x20..+0x140) +
   flag-gated string-destroy via 17b520 x5 (flags {0x34 x3, 0x30 x2},
   masks {1,2,4}, rcx lea x5 / mov x0) + 27B mov-form via 17b520 x16
   (mov[f+0xa0..+0x280] stride-0x20 ladder, no flag gate) + 27B
   lea-rip via 266960 x8 (rcx=0x140cf5fb0..0x140cf6528 globals,
   stride 0xc8; 266960 = C-owned splash_string_triple_release).
   Lengths 26x 32B + 25x 29B + 24x 27B + 3x 41B + 2x 38B. NO
   0x140c08b40 punch-through (80/80 = 0x140bfce08, same as
   s257-s267). bfce08 run now i18917..i19876 contiguous
   (s257+...+s268, 960 entries). Gaps: 31 NO-.pdata accessor
   regions (274 jmp stubs; NEW targets 89d850/262130+257250/
   266580/18e480/8d25a0 -- largest f800a gap 578B, 47x mov+jmp
   17b520). No SYMBOLS-E rows minted s268 (0 owned, scan F empty
   x112); census-only, owner lane decides. */

/* E s269 (window i19877..i19956 0x1409f8de8..0x1409f9658, 80 entries,
   unw 0x140bfce08 uniform): 27B mov-form via 17b520 x54
   (mov[f+0x2a0..+0x940] stride-0x20 ladder, no flag gate -- continues
   s268 +0xa0..+0x280 ladder, combined 70 slots +0xa0..+0x940) + 27B
   lea-rip via 266960 x26 (rcx=0x140cf65f0..0x140cf7978 globals,
   stride 0xc8 -- continues s268 0x140cf5fb0..0x140cf6528 ladder,
   combined 34 globals; 266960 = C-owned splash_string_triple_release).
   Lengths 80x 27B. NO 0x140c08b40 punch-through (80/80 = 0x140bfce08,
   same as s257-s268). bfce08 run now i18917..i19956 contiguous
   (s257+...+s269, 1040 entries). Gaps: 0 NO-.pdata accessor regions
   (first gapless window in the run; 0 jmp stubs). No SYMBOLS-E rows
   minted s269 (0 owned, scan F empty x81); census-only, owner lane
   decides. */

/* E s270 (window i19957..i20036 0x1409f9658..0x1409f9ec8, 80 entries,
   unw 0x140bfce08 uniform): 27B mov-form via 17b520 x53
   (mov[f+0x960..+0xfe0] stride-0x20 ladder, no flag gate -- continues
   s268+s269 +0xa0..+0x940 ladder, combined 123 slots +0xa0..+0xfe0) +
   27B lea-rip via 266960 x27 (rcx=0x140cf7a40..0x140cf8e90 globals,
   stride 0xc8 -- continues s268+s269 0x140cf5fb0..0x140cf7978 ladder,
   combined 61 globals; 266960 = C-owned splash_string_triple_release).
   Lengths 80x 27B. NO 0x140c08b40 punch-through (80/80 = 0x140bfce08,
   same as s257-s269). bfce08 run now i18917..i20036 contiguous
   (s257+...+s270, 1120 entries). Gaps: 0 NO-.pdata accessor regions
   (second consecutive gapless window; 0 jmp stubs). No SYMBOLS-E rows
   minted s270 (0 owned, scan F empty x81); census-only, owner lane
   decides. */

/* E s271 (window i20037..i20116 0x1409f9ec8..0x1409fa738, 80 entries,
   unw 0x140bfce08 uniform): 27B mov-form via 17b520 x53
   (mov[f+0x1000..+0x1680] stride-0x20 ladder, no flag gate -- continues
   s268+s269+s270 +0xa0..+0xfe0 ladder, combined 176 slots +0xa0..+0x1680) +
   27B lea-rip via 266960 x27 (rcx=0x140cf8f58..0x140cfa3a8 globals,
   stride 0xc8 -- continues s268+s269+s270 0x140cf5fb0..0x140cf8e90 ladder,
   combined 88 globals; 266960 = C-owned splash_string_triple_release).
   Lengths 80x 27B. NO 0x140c08b40 punch-through (80/80 = 0x140bfce08,
   same as s257-s270). bfce08 run now i18917..i20116 contiguous
   (s257+...+s271, 1200 entries). Gaps: 0 NO-.pdata accessor regions
   (third consecutive gapless window; 0 jmp stubs). No SYMBOLS-E rows
   minted s271 (0 owned, scan F empty x81); census-only, owner lane
   decides. */

/* E s272 (window i20117..i20196 0x1409fa738..0x1409fafa8, 80 entries,
   unw 0x140bfce08 uniform): 27B mov-form via 17b520 x54
   (mov[f+0x16a0..+0x1d40] stride-0x20 ladder, no flag gate -- continues
   s268+s269+s270+s271 +0xa0..+0x1680 ladder, combined 230 slots +0xa0..+0x1d40) +
   27B lea-rip via 266960 x26 (rcx=0x140cfa470..0x140cfb7f8 globals,
   stride 0xc8 -- continues s268+s269+s270+s271 0x140cf5fb0..0x140cfa3a8 ladder,
   combined 114 globals; 266960 = C-owned splash_string_triple_release).
   Lengths 80x 27B. NO 0x140c08b40 punch-through (80/80 = 0x140bfce08,
   same as s257-s271). bfce08 run now i18917..i20196 contiguous
   (s257+...+s272, 1280 entries). Gaps: 0 NO-.pdata accessor regions
   (fourth consecutive gapless window; 0 jmp stubs). No SYMBOLS-E rows
   minted s272 (0 owned, scan F empty x81); census-only, owner lane
   decides. */

/* E s273 (window i20197..i20276 0x1409fafa8..0x1409fb818, 80 entries,
   unw 0x140bfce08 uniform): 27B mov-form via 17b520 x53
   (mov[f+0x1d60..+0x23e0] stride-0x20 ladder, no flag gate -- continues
   s268+s269+s270+s271+s272 +0xa0..+0x1d40 ladder, combined 283 slots +0xa0..+0x23e0) +
   27B lea-rip via 266960 x27 (rcx=0x140cfb8c0..0x140cfcd10 globals,
   stride 0xc8 -- continues s268+s269+s270+s271+s272 0x140cf5fb0..0x140cfb7f8 ladder,
   combined 141 globals; 266960 = C-owned splash_string_triple_release).
   Lengths 80x 27B. NO 0x140c08b40 punch-through (80/80 = 0x140bfce08,
   same as s257-s272). bfce08 run now i18917..i20276 contiguous
   (s257+...+s273, 1360 entries). Gaps: 0 NO-.pdata accessor regions
   (fifth consecutive gapless window; 0 jmp stubs). No SYMBOLS-E rows
   minted s273 (0 owned, scan F empty x81); census-only, owner lane
   decides. */

/* E s274 (window i20277..i20356 0x1409fb818..0x1409fd68d, 80 entries,
   unw 0x140bfce08 uniform): first 40 heads are the 27B tail run
   (mov-form via 17b520 x27 mov[f+0x2400..+0x2740] stride-0x20 ladder --
   continues s268..s273 +0xa0..+0x23e0 ladder, combined 310 slots
   +0xa0..+0x2740, ladder CLOSES here; lea-rip via 266960 x13
   rcx=0x140cfcdd8..0x140cfd738 globals stride 0xc8 -- continues
   s268..s273 0x140cf5fb0..0x140cfcd10 ladder, combined 154 globals,
   closes here; 266960 = C-owned splash_string_triple_release).
   Remaining 40 heads after the 2460B gap fbc50..fc5ec: sized-delete
   via 95c65c x10 (all edx=0x38; fields +0x28 x5/+0x80 x2/+0xf8 x1/
   +0x118 x2) + flag-gated string-destroy via 17b520 x28 (flag +0x20
   masks {1 x5,2,4,8,0x10,0x20,0x40,0x80,0x100,0x200,0x400,0x800,0x1000,
   0x2000,0x4000,0x8000,0x10000,0x20000,0x40000} rcx lea x19/mov x4 +
   flag +0x54 masks {1,2,4,8,0x10} lea; 43B high-bit ladder
   fd411..fd64a masks 0x80..0x40000) + flag-gated narrow-string via
   172450 x2 (flag +0x30 masks {1,2} lea[f+0x60]; 172450 = NOENTRY
   jmp-head -> 172de0). Lengths 40x 27B + 5x 29B + 5x 32B + 15x 38B +
   3x 41B + 12x 43B. NO 0x140c08b40 punch-through (80/80 =
   0x140bfce08, same as s257-s273). bfce08 run now i18917..i20356
   contiguous (s257+...+s274, 1440 entries). Gaps: 16 in-window
   NO-.pdata accessor regions + 24B boundary gap (391 jmp stubs;
   largest fbc50 gap 2460B 203x 17b520 -- gapless run s269-s273
   ends). No SYMBOLS-E rows minted s274 (0 owned, scan F empty
   x81); census-only, owner lane decides. */

/* E s275 (window i20357..i20436 0x1409fd68d..0x140a01d7e, 80 entries,
   unw 0x140bfce08 uniform): sized-delete via 95c65c x37 (edx census
   0x80 x14 / 0x38 x11 / 0x98 x5 / 0x60,0xb0,0xa0,0x14,0x70,0x10,0x90
   x1 each; fields +0x60..+0x1c8) + flag-gated via 17b520 x25 (flag
   +0x20 x12 incl. (a)-tail masks 0x80000/0x100000/0x200000 continuing
   s274 0x80..0x40000 ladder to 0x200000 + flag +0x70 NEW x12 masks
   0x1..0x800 step x2 + flag +0x60 x1) + flag-gated via 288f80 x2
   (flags +0x20/+0x30 mask 0x1 mov) + flag-gated via 1ad270 x3
   (flag +0x30 mask 0x1 mov; D-owned audio_holder_release_no_delete_b)
   + flag-gated via 28c490 x1 (flag +0x20 mask 0x1 mov; D-owned
   audio_holder_release_null_thunk) + vector-destroy via 95c928 x12
   (r9 dtors: 17b520 x2 (edx 0x10 r8 4, one D-owned a00d10
   audio_music_theme_strings_destroy lea-global) / 288f80 x2
   (edx 0x18 r8 0x1fa=506) / 28c490 x4 (edx 0x8 r8 0x10 x1 +
   edx 0x10 r8 2 x3) / 28dd60 x4 (edx 0x20 r8 3)). Lengths
   7x 29B + 30x 32B + 13x 38B + 10x 41B + 5x 43B + 9x 46B +
   3x 49B + 3x 42B. NO 0x140c08b40 punch-through (80/80 =
   0x140bfce08, same as s257-s274). bfce08 run now i18917..i20436
   contiguous (s257+...+s275, 1520 entries). Gaps: 27 in-window
   NO-.pdata accessor regions + 24B boundary gap (1188 jmp stubs;
   largest fdc7d gap 12307B, 1022 stubs: 509x17b520 + 506x288f80 --
   audio-holder accessor sea). No SYMBOLS-E rows minted s275
   (1 D-owned endorsed-inside a00d10 + 79 unowned, scan F s275);
   census-only, owner lane decides. */

/* E s276 (window i20437..i20516 0x140a01d7e..0x140a032cf, 80 entries,
   unw 0x140bfce08 uniform): sized-delete via 95c65c x41 (edx census
   0x30 x35 / 0x28 x2 / 0x20,0x80,0x10,0x18 x1 each; fields
   +0x40..+0x1a0; the 35-leg (0x30,+0xa0) block a02690..a03279 pairs
   1:1 with the flag ladder) + flag-gated via 17b520 x39 (flag
   +0x60 x3 masks 2/4/8 lea[f+0x68] continuing s275 a01d40 mask-1
   as 1/2/4/8 + flag +0x20 x33 (isolated singleton a02368 mask 0x1
   lea[f+0x28] + full 32-bit ladder a026b0..a03192 masks
   0x1..0x80000000 lea[f+0x30]) + flag +0x24 x3 masks 1/2/4
   lea[f+0x30]; all rcx lea). Lengths 37x 32B + 25x 43B + 14x 38B +
   4x 29B. NO 0x140c08b40 punch-through (80/80 = 0x140bfce08, same
   as s257-s275); no vector-destroy/mov-form/triple-release legs.
   bfce08 run now i18917..i20516 contiguous (s257+...+s276, 1600
   entries). Gaps: 44 in-window NO-.pdata accessor regions + 24B
   left boundary + 16B right boundary (170 jmp stubs; largest
   a01e20 gap 640B, 45 stubs: 12x28c490 + 12x8d1f40). CORRECTION:
   s275's "16B pad" before a01d7e is a 24B two-stub boundary gap
   (a01d66). No SYMBOLS-E rows minted s276 (0 owned, scan F s276
   empty x81); census-only, owner lane decides. */

/* E s277 (window i20517..i20596 0x140a032cf..0x140a04634, 80 entries,
   unw 0x140bfce08 uniform): sized-delete via 95c65c x67 (edx census
   0x88 x21 / 0x90 x15 / 0x60 x13 / 0x30 x9 / 0xa0 x9; fields
   +0x80..+0xa0; the 9-leg (0x30,+0xa0) alternation tail pairs 1:1
   with the +0x24 flag ladder, combined block 44 legs) + flag-gated
   via 17b520 x13 (flag +0x24 x11 masks 8..0x2000 lea[f+0x30] x10 +
   lea[f+0x40] x1 at a03619 -- continuation of s276 +0x24 ladder
   masks 1/2/4, combined 1..0x2000; flag +0x20 x2 masks 1/2
   lea {+0x38,+0x28}; all rcx lea). Lengths 67x 32B + 7x 43B +
   6x 38B. NO 0x140c08b40 punch-through (80/80 = 0x140bfce08, same
   as s257-s276); no vector-destroy/mov-form/triple-release legs.
   bfce08 run now i18917..i20596 contiguous (s257+...+s277, 1680
   entries). Gaps: 31 in-window NO-.pdata accessor regions + 16B
   left boundary + 12B right boundary (133 jmp stubs; largest
   a043cc gap 172B, 13 stubs: 11x17b520 + 1x29e310 NEW +
   1x8d0da0 NEW). No SYMBOLS-E rows minted s277 (0 owned, scan F
   s277 empty x81); census-only, owner lane decides. */

/* E s278 (window i20597..i20676 0x140a04634..0x140a07380, 80 entries,
   unw 0x140bfce08 uniform): sized-delete via 95c65c x46 (edx census
   0x10 x6 / 0xa0 x4 / 0x48/0x230/0x28 x3 / 0x60/0x88/0x58/0x38/0x98/
   0x70/0x198/0x218 x2 / 0xa8/0x220/0x1a8/0x258/0x510/0x278/0x248/
   0x2c0/0x260/0x2d8/0x388 x1; fields +0x20..+0xe0; 28x disp32 + 18x
   disp8) + flag-gated via 17b520 x25 (flag +0x20 x22 masks
   {1 x4,2 x2,4,8 x2,0x10,0x20 x2,0x40,0x80,0x200,0x400,0x800,
   0x1000 x2,0x2000,0x4000,0x10000} lea x15/mov x7 {mov+f+0x78 x4,
   mov+f+0xe8 x2, mov+f+0x80 x1} + flag +0x30 x2 masks {1,1}
   lea {+0x58,+0x50} + flag +0x40 x1 mask 1 lea[f+0x20]; rcx lea
   x18/mov x7) + vector-destroy via 95c928 x9 (elem-dtors
   17b520 x2 / 2bf4e0 NEW x4 (0x400 elems) / 8fce0 x2 (6 elems) /
   2c65d0 NEW x1 (4 elems); rcx {mov[f+0x30]+0x200 x2, mov[f+0xe0]
   x1, mov[f+0xe0]+0x6000 x1, mov[f+0xe0]+0x7f8b8 x1, mov[f+0x70]
   x1, mov[f+0x70]+0x6000 x1, mov[f+0x70]+0x7f8b8 x1, lea[f+0x30]
   x1}). Lengths 28x 32B + 18x 29B + 14x 38B + 8x 43B + 3x 49B +
   2x 41B + 2x 52B + 1x 46B + 1x 45B + 1x 54B + 1x 61B + 1x 42B.
   NO 0x140c08b40 punch-through (80/80 = 0x140bfce08, same as
   s257-s277); no mov-form/triple-release legs. bfce08 run now
   i18917..i20676 contiguous (s257+...+s278, 1760 entries). Gaps:
   51 in-window NO-.pdata accessor regions + 12B left boundary +
   339B right boundary (581 jmp stubs; largest a05d7a gap 1442B,
   97 stubs: 39x17b520 + 15x8d9470 + 15x1a9b20 NEW + 15x288f80).
   2 raw-rel32 byte-false-positives (a0697a/a069a3 E8-byte artifacts
   inside flag heads a0695b/a06989). No SYMBOLS-E rows minted s278
   (0 owned, scan F s278 empty x81); census-only, owner lane decides. */

/* E s279 (window i20677..i20756 0x140a07380..0x140a0b270, 80 entries,
   unw 0x140bfce08 uniform): sized-delete via 95c65c x50 (edx census
   0xc8 x19 / 0x28 x6 / 0xa0 x5 / 0x80 x5 / 0x90 x3 / 0x70 x3 / 0x60 x2
   / 0x30,0xb8,0x100,0x78,0xb0,0x40,0xf8 x1 each; fields
   +0x20..+0x170; 37x disp32 + 13x disp8) + flag-gated via 17b520 x24
   (flag +0x20 x20 masks {1 x3,2,4,8 x3,0x10 x3,0x20 x3,0x40 x2,
   0x80 x2,0x100 x2} lea x19/mov x1 -- two 8..100 octets; flag +0x30
   x2 masks {1,2} lea {+0x48,+0x58}; flag +0x60 x1 mask 1 lea[f+0x68]
   + flag +0x64 x1 mask 1 lea[f+0x68] -- NEW flag words) + vector-
   destroy via 95c928 x6 (elem-dtors 8d4a80 NOENTRY x1 (3 elems) /
   1a9b20 x3 (6 elems, +0x50/+0x80/+0xb0 ladder) / 2f5430 G-owned x2
   (58 elems, rcx=lea 0x140d04b60)). Lengths 37x 32B + 17x 38B +
   13x 29B + 4x 43B + 3x 41B + 2x 46B + 2x 49B + 2x 45B. NO
   0x140c08b40 punch-through (80/80 = 0x140bfce08, same as
   s257-s278); no mov-form/triple-release legs. bfce08 run now
   i18917..i20756 contiguous (s257+...+s279, 1840 entries). Gaps:
   38 in-window NO-.pdata accessor regions + 339B left boundary +
   32B right boundary (909 jmp stubs; largest a0790d gap 8163B,
   562 stubs: 143x17b520 + 82x89d180 + 66x2dde90 NEW + 40x89d850 --
   largest gap in the bfce08 run). 6 raw-rel32 byte-false-positives
   (a07394/a09cad/a0a5fd/a0a77d E8-byte + a0766f/a0ab6f E9-byte
   artifacts inside mov rcx loads). No SYMBOLS-E rows minted s279
   (0 owned, scan F s279 empty x81); census-only, owner lane decides. */

/* s280 (i20757..i20836, 0x140a0b270..0x140a0dea8): census-only, no new
   struct. 80 sighted-only glue heads (52 sized-delete via 95c65c +
   24 flag-gated (11x17b520 string + 12x slot-handle 30xxxx/311xxx +
   1x172450) + 4 vector-destroy via 95c928), all unw 0x140bfce08,
   0 owned (scan F s280 empty x81). 49 gaps, largest a0d576 1622B
   (130 stubs: 118x17b520 + 4x0d86f0 NEW). 1 raw-rel32
   byte-false-positive (a0dd34 E8-byte inside flag head a0dd18).
   No SYMBOLS-E rows minted s280; owner lane (EH/frame + accessor)
   decides. */

/* s281 (i20837..i20916, 0x140a0df7c..0x140a0fecf): census-only, no new
   struct. 80 sighted-only glue heads (3 sized-delete via 95c65c +
   74 flag-gated string-destroy via 17b520 + 3 vector-destroy via
   95c928), all unw 0x140bfce08, 0 owned (scan F s281 empty x81).
   30 gaps, largest a0ef9a 1419B (90 stubs: 72x17b520 + 6x89d180).
   1 raw-rel32 byte-false-positive (a0e441 E8-byte inside sized
   head a0e430). No SYMBOLS-E rows minted s281; owner lane
   (EH/frame + accessor) decides. */

/* s282 (i20917..i20996, 0x140a0ff3c..0x140a126d0): census-only, no new
   struct. 80 sighted-only glue heads (28 sized-delete via 95c65c +
   37 flag-gated string-destroy via 17b520 + 1 flag-gated slot-handle
   via 30d010 (flag +0x140 NEW word) + 14 vector-destroy via 95c928
   (elem-dtors 34cba0 G-owned x6 NEW / 17b520 x4 / 28c490 x3 /
   3458f0 x1)), all unw 0x140bfce08, 0 owned (scan F s282 empty
   x81). 33 gaps, largest a112ad 1019B (70 stubs: 13x28c490 +
   13x8d1f40 NOENTRY). 5 raw-rel32 byte-false-positives
   (a101b1/a10a76/a11281/a118e1 E8-byte mov[f+0xe8] disp artifacts +
   a1236f E9-byte rel32 artifact). Front flag words +0x50 (a10a5c)
   and +0x140 (a117fc) NEW this window. No SYMBOLS-E rows minted
   s282; owner lane (EH/frame + accessor) decides. */

/* s283 (i20997..i21076, 0x140a126f6..0x140a1558e): census-only, no new
   struct. 80 sighted-only glue heads (13 sized-delete via 95c65c +
   67 flag-gated string-destroy via 17b520, all lea rcx), all unw
   0x140bfce08, 0 owned (scan F s283 empty x81). 29 gaps, largest
   a12b74 3608B (286 stubs: 256x17b520 + 7x89d180). 3 raw-rel32
   byte-false-positives (a12a30 E8-byte lea[f+0xe8] disp artifact +
   a12b33 E9-byte rel32 artifact + a14c34 E8-byte rel32 artifact).
   No NEW flag word this window (set unchanged). No SYMBOLS-E rows
   minted s283; owner lane (EH/frame + accessor) decides. */

/* s284 (i21077..i21156, 0x140a15958..0x140a16b3e): census-only, no new
   struct. 80 sighted-only glue heads (74 sized-delete via 95c65c +
   5 flag-gated string-destroy via 17b520 + 1 flag-gated string-clear
   via 8dcbf0 (NOENTRY jmp-head -> 8edb20 pw_str_clear, C-owned;
   a16934 mov[f+0xc8] -- first 8dcbf0 leg in the E-lane crawl)), all
   unw 0x140bfce08, 0 owned (scan F s284 empty x81). 10 gaps, largest
   a15975 1035B (62 stubs: 12x2ed370 + 8x17b520 + 6x38c800 NEW).
   10 raw-rel32 byte-false-positives (a15ec9/a15ee6/a16045/a162fd/
   a16337/a165f8/a16615 E8-byte imm32 artifacts + a16170/a16570
   E8-byte rel32 artifacts + a1686f E9-byte rel32 artifact).
   Flag lea +0x90/+0xa0 NEW for the +0x20 word; no NEW flag word.
   Sizes 0x9d8/0xa00 largest to date in the bfce08 run. No SYMBOLS-E
   rows minted s284; owner lane (EH/frame + accessor) decides. */

/* s285 (i21157..i21236, 0x140a16b70..0x140a1837c): census-only, no new
   struct. 80 sighted-only glue heads (49 sized-delete via 95c65c +
   28 flag-gated string-destroy via 17b520 + 3 vector-destroy via
   95c928 (elem-dtors 3a6af0 G-owned x2 NEW / 17b520 x1)), all
   unw 0x140bfce08, 0 owned (scan F s285 empty x81). 36 gaps, largest
   a17150 368B (24 stubs: 7x17b520 + 4x89d180 + 2x8dcbf0).
   2 raw-rel32 byte-false-positives (a16c28/a16c45 E8-byte imm32
   artifacts). No NEW flag word (set unchanged; +0x40/+0x50/+0x60
   already cumulative). New gap target 394470 (J-owned
   definition_tree_destroy_all). No SYMBOLS-E rows minted
   s285; owner lane (EH/frame + accessor) decides. */

/* s286 (i21237..i21316, 0x140a184d0..0x140a1c5fb): census-only, no new
   struct. 80 sighted-only glue heads (31 sized-delete via 95c65c +
   45 flag-gated string-destroy via 17b520 + 4 vector-destroy via
   95c928 (elem-dtor 30d070 G-owned x4 NEW as elem-dtor)), all
   unw 0x140bfce08, 0 owned (scan F s286 empty x122). 41 gaps, largest
   a1b9cd 1919B (144 stubs: 105x17b520).
   4 raw-rel32 byte-false-positives (a18ec1/a19dca/a1b91a E8-byte
   disp32 artifacts + a1c433 E9-byte rel32 artifact).
   No NEW flag word (set unchanged; +0x20/+0x30 only this window).
   New gap targets 8c2f90/3d28a0/fee20/d9df0/3b2510/8c22b0/
   35c1d0/30eaa0/408fa0/408fc0. No SYMBOLS-E rows minted
   s286; owner lane (EH/frame + accessor) decides. */

/* s287 (i21317..i21396, 0x140a1cce4..0x140a1ff98): census-only, no new
   struct. 80 sighted-only glue heads (44 sized-delete via 95c65c +
   33 flag-gated string-destroy via 17b520 + 3 flag-gated slot-handle
   (30d010 x2 via flag +0xe0 NEW / 30eaa0 x1 via flag +0x78 NEW)),
   all unw 0x140bfce08, 0 owned (scan F s287 empty x112). 31 gaps,
   largest a1e6bd 2611B (213 stubs: 201x17b520).
   0 raw-rel32 byte-false-positives (clean window).
   Flag words +0x78/+0xe0 NEW this window (cumulative set extended
   to 18 words). New gap targets 4408c0/8bf880/8cb5a0 (+ new-in-
   glue-sea 95c788/2a82f0/8ce060/327c90/8da300/35c250/33d990).
   No SYMBOLS-E rows minted s287; owner lane (EH/frame + accessor)
   decides. */

/* s288 (i21397..i21476, 0x140a1ffb5..0x140a2404d): census-only, no new
   struct. 80 sighted-only glue heads (57 sized-delete via 95c65c +
   23 flag-gated string-destroy via 17b520), all unw 0x140bfce08,
   0 owned (scan F s288 empty x97). 16 gaps, largest a210f8 10352B
   (859 stubs: 846x17b520).
   2 raw-rel32 byte-false-positives (a201f5/a23e62 E8-byte disp32/
   rel32 artifacts over real sized heads a201eb/a23e51).
   No NEW flag word (set unchanged; +0x20/+0x30/+0x34 only this
   window). New gap targets 89dfb0/8bd010/8c6250/8c6170/8c60b0/
   8c5fc0/8c5f00/8c5e10/8c5d20/3dac60. No SYMBOLS-E rows minted
   s288; owner lane (EH/frame + accessor) decides. */

/* s289 (i21477..i21556, 0x140a2406a..0x140a25e99): census-only, no new
   struct. 80 sighted-only glue heads (73 sized-delete via 95c65c +
   5 flag-gated string-destroy via 17b520 + 2 vector-destroy via
   95c928), all unw 0x140bfce08, 0 owned (scan F s289 empty x117).
   36 gaps, largest a24b3d 1091B (68 stubs: 28x89d180).
   1 raw-rel32 byte-false-positive (a25a61 E8-byte disp32 artifact
   over real sized head a25a50).
   No NEW flag word (set unchanged; +0x30/+0x40 only this window).
   New gap targets 8bd530/8ceca0/492910/8be380/89df70/8be840/
   4bc8b0/8be5a0/8bd330/8ceac0/8bd1e0/8d1dc0/4bc760/8ce930/4bd240/
   8ce560/4bd1f0/4bc8d0/8bd540/4bc970/4bca00/8bd7f0/8bdd50/4bd260/
   8bd700/4bcce0/8bdde0/8bdee0/8bd0e0/4bcde0/8be440/8cebc0/4bc990/
   8be050/8c7d90/8ce9d0/8bcac0. No SYMBOLS-E rows minted s289;
   owner lane (EH/frame + accessor) decides. */

/* s290 (i21557..i21636, 0x140a25eb6..0x140a277e5): census-only, no new
   struct. 80 sighted-only glue heads (74 sized-delete via 95c65c +
   3 flag-gated string-destroy via 17b520 + 1 flag-gated string-clear
   via 8dcbf0 (NOENTRY jmp-head -> 8edb20 pw_str_clear, C-owned;
   a2765c mov[f+0x68] flag +0x20 -- first bfce08-crawl 8dcbf0 head
   leg since s284 a16934) + 2 vector-destroy via 95c928), all unw
   0x140bfce08, 0 owned (scan F s290 empty x98). 17 gaps, largest
   a266c2 1503B (85 stubs: 38x89d180).
   1 raw-rel32 byte-false-positive (a262eb E8-byte imm32 artifact
   over real sized head a262e1).
   No NEW flag word (set unchanged; +0x20/+0x88 only this window).
   New gap targets 8cee10/8bcde0/4cf240/8cefd0/8ceef0/4cf290/
   8bfa00/8bf8e0/4cf370/8c08c0/4cf3a0/8bba20/8bc610/8d1990/
   471f40 (+ near-first 8bcbd0/8bc880). No SYMBOLS-E rows minted
   s290; owner lane (EH/frame + accessor) decides. */

/* s291 (i21637..i21716, 0x140a27881..0x140a29fdd): census-only, no new
   struct. 80 sighted-only glue heads (31 sized-delete via 95c65c +
   40 flag-gated string-destroy via 17b520 + 9 vector-destroy via
   95c928), all unw 0x140bfce08, 0 owned (scan F s291 empty x116).
   35 gaps, largest a27d44 3008B (189 stubs: 51x89d180).
   1 raw-rel32 byte-false-positive (a29d70 E8-byte rel32 artifact
   over real sized head a29d5d).
   No NEW flag word (set unchanged; +0x20/+0x30/+0x40 only this
   window). New gap targets 8d0ed0/8cd600/4e5ab0/4e5b10/4e5b80/
   4e5bb0/34c920/4f1300/8bbea0/4f1390. No SYMBOLS-E rows minted
   s291; owner lane (EH/frame + accessor) decides. */

/* s292 (i21717..i21796, 0x140a29ffa..0x140a2d2e0): census-only, no new
   struct. 80 sighted-only glue heads (50 sized-delete via 95c65c +
   30 flag-gated string-destroy via 17b520), all unw 0x140bfce08,
   0 owned (scan F s292 empty x127). 46 gaps, largest a2b1f7 5317B
   (438 stubs: 426x17b520).
   3 raw-rel32 byte-false-positives (a2cce5 rel32-byte E8 over real
   flag head a2ccc8 + a2cd6f rel32-byte E9 over real sized head
   a2cd5c + a2d2cd disp32-byte E8 over real sized head a2d2bc).
   No NEW flag word (set unchanged; +0x20/+0x40/+0x50 only this
   window). New gap targets 8bbc50/512d00. No SYMBOLS-E rows minted
   s292; owner lane (EH/frame + accessor) decides. */

/* s293 (i21797..i21876, 0x140a2d2fd..0x140a2ed10): census-only, no new
   struct. 80 sighted-only glue heads (66 sized-delete via 95c65c +
   12 flag-gated string-destroy via 17b520 + 2 flag-gated slot-release
   via 311550), all unw 0x140bfce08, 0 owned (scan F s293 empty x124).
   43 gaps, largest a2e01c 584B (35 stubs: 7x89d180).
   15 raw-rel32 byte-false-positives (imm32/rel32 E8/E9 artifacts).
   NEW flag words +0x4c/+0xb0/+0x1e0 (cumulative set now 21 words).
   NEW head callee 311550 (i6634, 2 legs) + strict-0-hit gap cohort
   8f0800/8baea0/8bb060/8baef0/8bac20/8bab30/8ba760/8bb1d0/8bc860.
   Run-max sized-delete size now 0x4c20 (a2d840).
   No SYMBOLS-E rows minted s293; owner lane (EH/frame + accessor) decides. */

/* s294 (i21877..i21956, 0x140a2ed3c..0x140a313dd): census-only, no new
   struct. 80 sighted-only glue heads (47 sized-delete via 95c65c +
   21 flag-gated string-destroy via 17b520 + 1 flag-gated
   slot-release via 311610 + 11 vector-destroy via 95c928:
   2ddba0 x3 + 1b9f20 x3 + 8fce0 x3 + 17b330 x1 + 2c65d0 x1), all unw
   0x140bfce08, 0 owned (scan F s294 empty x114).
   33 gaps, largest a2f8ac 1872B (132 stubs: 39x17b520).
   15 raw-rel32 byte-false-positives (disp32/imm32/rel32 E8/E9 artifacts).
   No NEW flag word (set unchanged at 21 words; +0x20/+0x30/+0x40/
   +0x60/+0x70/+0xe0 only this window).
   NEW head callee 311610 (i6636, 1 leg) + strict-0-hit gap cohort
   1a93f0/8ba750/8ba430/570770/8f0a70/8ba500/8b3710/8ba220/8ba190/575c20.
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s294 max 0x930).
   No SYMBOLS-E rows minted s294; owner lane (EH/frame + accessor) decides. */

/* s295 (i21957..i22036, 0x140a31430..0x140a33720): census-only, no new
   struct. 80 sighted-only glue heads (54 sized-delete via 95c65c +
   22 flag-gated string-destroy via 17b520 + 4 vector-destroy via
   95c928: 8bbde0-NOENTRY x3 + 2dde00 x1), all unw 0x140bfce08,
   0 owned (scan F s295 empty x118).
   37 gaps, largest a3169e 4078B (320 stubs: 254x17b520 + 59x58aeb0-E-owned).
   5 raw-rel32 byte-false-positives (imm32/disp32 E8 artifacts in
   a329a8/a329c8/a32eef/a33044/a330ec).
   NEW flag words +0x3c/+0xc8/+0x120 (cumulative set now 24 words).
   NEW vec elem-dtor 8bbde0-NOENTRY (3 legs) + strict-0-hit gap cohort
   8b9760/8b9a10/8b9950/8bb190/8b8c70.
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s295 max 0x798).
   No SYMBOLS-E rows minted s295; owner lane (EH/frame + accessor) decides. */

/* s296 (i22037..i22116, 0x140a33888..0x140a35f02): census-only, no new
   struct. 80 sighted-only glue heads (53 sized-delete via 95c65c +
   27 flag-gated string-destroy via 17b520), all unw 0x140bfce08,
   0 owned (scan F s296 empty x113).
   32 gaps, largest a34974 1020B (74 stubs: 51x17b520 + 14x8d55f0-G-owned).
   1 raw-rel32 byte-false-positive (a33a34 rel32-byte E8 over real
   flag head a33a15).
   No NEW flag word (set unchanged at 24; +0x20/+0x30/+0x50/+0x70/
   +0x78 only this window). NEW gap targets
   8b86f0/5bd200-G-owned (+ loose 8b8830/8b8790 pre=5).
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s296 max 0x4a0 pair).
   No SYMBOLS-E rows minted s296; owner lane (EH/frame + accessor) decides. */

/* s297 (i22117..i22196, 0x140a35f22..0x140a3825c): census-only, no new
   struct. 80 sighted-only glue heads (45 sized-delete via 95c65c +
   35 flag-gated string-destroy via 17b520), all unw 0x140bfce08,
   0 owned (scan F s297 empty x108).
   27 gaps, largest a37980 2268B (175 stubs: 148x17b520).
   1 raw-rel32 byte-false-positive (a370ba imm32-byte E8 over real
   sized head a370b0).
   No NEW flag word (set unchanged at 24; +0x20/+0x38/+0x40/+0x30/
   +0x80 only this window). NEW gap targets
   5d2c10-G-owned/5d2b20-G-owned.
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s297 max 0x2e8 singleton a370b0).
   No SYMBOLS-E rows minted s297; owner lane (EH/frame + accessor) decides. */

/* s298 (i22197..i22276, 0x140a382b2..0x140a3b074): census-only, no new
   struct. 80 sighted-only glue heads (51 sized-delete via 95c65c +
   23 flag-gated string-destroy via 17b520 + 6 vector-destroy via
   95c928: 288f80 x4 + 2ed370 x1 + 8fce0-NOENTRY x1), all unw
   0x140bfce08, 0 owned (scan F s298 empty x131).
   50 gaps, largest a39a58 2316B (147 stubs: 40x89d180).
   7 raw-rel32 byte-false-positives (6 disp32-byte E8 over real
   (0xb0,+0xe8) sized heads a38da8/a38e04/a38e60/a38ebc/a391a8/a39204
   + 1 imm32-byte E8 over real sized head a3af00).
   NEW flag word +0x128 (cumulative set now 25 words; +0x40/+0xb0/
   +0x30/+0x128 only this window). NEW gap targets cohort of 69
   strict-0-hit entries (8c???? x18 + 8b???? x13 + 5f???? x30 +
   5d????/5e???? x2 + singletons 28dd10/8d0570/8d1850/8ebc10/
   8f0e80/8f1300).
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s298 max
   0x5e8 singleton a3af00).
   No SYMBOLS-E rows minted s298; owner lane (EH/frame + accessor) decides. */

/* s299 (i22277..i22356, 0x140a3b094..0x140a3d62c): census-only, no new
   struct. 80 sighted-only glue heads (29 sized-delete via 95c65c +
   28 flag-gated string-destroy via 17b520 + 23 vector-destroy via
   95c928: 8fce0-ret-stub x5 + 28dd60 x6 + 1a9b20 x3 + 23c1b0-F x2 +
   89d180 x2 + singletons 8d4a80-NOENTRY/2dde00/28c490-D/288f80/
   2ed370-G), all unw 0x140bfce08, 0 owned (scan F s299 empty x117).
   36 gaps, largest a3b98a 1494B (89 stubs: 24x89d180).
   5 raw-rel32 byte-phantoms over real heads (2 E8-path rel32-byte-1
   phantoms a3c95a/a3cc40 + 3 E9-path phantoms a3b380-lea-disp32 /
   a3cbb4/a3cbfa call-rel32-byte-2); every head has exactly ONE real
   E8 call per objdump (verified s299).
   NEW flag words +0x50/+0x70 (cumulative set now 27 words pending
   EH-lane verify; +0x50 seven-leg ladder masks 0x1..0x100 incl.
   mask-0x100 singleton a3c75c -- crawl-highest flag mask;
   +0x20/+0x60/+0x40/+0x30/+0x70 only otherwise this window).
   NEW gap targets cohort of 16 strict-0-hit entries (8c???? x9
   unowned + 8b???? x2 unowned (8b32a0/8b0e00) + 5f???? x5 G-owned
   (5f4ab0/5f4ad0/5f4a90/5f4af0/5f2e70)).
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s299 max
   0x4a0 singleton a3c469). Window-max vector count 506 (a3b730
   288f80 r8=0x1fa over mov[f+0x38] -- largest r8d-leg count in the
   bfce08 run s255-s299).
   No SYMBOLS-E rows minted s299; owner lane (EH/frame + accessor) decides. */

/* s300 (i22357..i22436, 0x140a3d652..0x140a3eea2): census-only, no new
   struct. 80 sighted-only glue heads (59 sized-delete via 95c65c +
   21 flag-gated string-destroy via 17b520), all unw 0x140bfce08,
   0 owned (scan F s300 empty x109).
   28 gaps, largest a3d7aa 598B (38 stubs: 15x17b520).
   7 raw-rel32 byte-phantoms over real sized heads (4 E9-path
   a3dcd0/a3dd16/a3dd36/a3ed5c + 3 E8-path a3ddda/a3de10/a3de30);
   every head has exactly ONE real E8 call per objdump (verified s300).
   No NEW flag word (cumulative mechanical set 22 words pending
   EH-lane confirm; +0x60 x7/+0x50 x4/+0x20 x4/+0x40 x3/+0x70 x3
   this window). ERRATA to s298/s299 text: +0x50 first s282 a10a5c
   and +0x70 first s275 a017b4 (objdump-verified s300) -- the
   s298 "25 words" / s299 "27 words NEW +0x50/+0x70" figures are
   superseded by the mechanical 22-word set; do not cite forward.
   0 NEW gap targets s300 (nearest 8b0e00 pre300shortform=3,
   NEW s299 carried).
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s300 max
   0x140 singleton a3e3ac). 0 vector heads s300 (95c928 pause;
   s299 506-elem a3b730 remains run-max r8d-leg count).
   No SYMBOLS-E rows minted s300; owner lane (EH/frame + accessor) decides. */

/* E s301 (window i22437..i22516 @0x140a3ef10; 80 entries unw 0x140bfce08,
   43x95c65c-sized + 37x17b520-flagged + 0x95c928-vector; 0 minted, owners=[]
   x110 scan F s301). NEW flag word +0x28 first appears this window (a3f6bc
   flag +0x28 mask 0x1 lea[f+0x50] ->14017b520, objdump-verified s301:
   mov 0x28(%rbp),%eax @a3f6c5, and $0x1,%eax @a3f6c8) -- the mechanical
   cumulative flag-word set s255-s301 is now 23 words
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/
   +0x54/+0x60/+0x64/+0x70/+0x78/+0x80/+0x88/+0xb0/+0xc8/+0x120/+0x128/
   +0x1e0}; +0x28 is NEW s301 (never a flag source s255-s300, lea target
   only). ERRATA to s300 text: the s300 "22 words / no NEW word" figure
   omits +0x28 and is superseded; the s298 "25 words" / s299 "27 words
   NEW +0x50/+0x70" figures remain superseded (s300 errata carried:
   +0x50 first s282 a10a5c, +0x70 first s275 a017b4, objdump-verified
   s300) -- do not cite forward. Crawl-highest flag mask now 0x10000
   (a3f592 flag +0x20 mask 0x10000 lea[f+0x38] ->14017b520, objdump-
   verified s301: and $0x10000,%eax @a3f59e, andl $0xfffeffff,
   0x20(%rbp) @a3f5a7 -- prior high 0x100 s299 a3c75c surpassed).
   0 NEW gap targets s301 (nearest 8cb280 pre301shortform=12).
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s301 max
   0x108 singleton a3fb30 mov[f+0x70]; window-min disp +0x60 a3f7ac
   edx=0x60, window-max disp +0x200 a40370 edx=0xc8). 0 vector heads
   s301 (second consecutive zero-vector window; s299 506-elem a3b730
   remains run-max r8d-leg count). 1 raw-rel32 phantom s301
   (a3fd7e inside a3fd6d, disp32 byte of mov 0xe8(%rbp),%rcx).
   No SYMBOLS-E rows minted s301; owner lane (EH/frame + accessor) decides. */

/* E s302 (window i22517..i22596 @0x140a40700; 80 entries unw 0x140bfce08,
   43x95c65c-sized + 37x17b520-flagged + 0x95c928-vector; 0 minted, owners=[]
   x107 scan F s302). No NEW flag word s302 -- the mechanical cumulative
   flag-word set s255-s302 stays at 23 words
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/
   +0x54/+0x60/+0x64/+0x70/+0x78/+0x80/+0x88/+0xb0/+0xc8/+0x120/+0x128/
   +0x1e0} (+0x28 NEW s301 a3f6bc, absent s302; +0x30 first s268, opening
   wide ladder x15 this window; +0x50 first s282 a10a5c, +0x70 first s275
   a017b4 -- both objdump-verified s300; the s298 "25 words", s299 "27 words
   NEW +0x50/+0x70" and s300 "22 words / no NEW word" figures remain
   superseded -- do not cite forward). Crawl-highest flag mask now 0x400000
   (a40bc8 flag +0x30 mask 0x400000 lea[f+0x20] ->14017b520, objdump-
   verified s302: mov 0x30(%rbp),%eax @a40bd1, and $0x400000,%eax @a40bd4,
   andl $0xffbfffff, 0x30(%rbp) @a40bdd -- prior high 0x10000 s301 a3f592
   surpassed).
   3 strict-0-hit gap targets NEW for the E lane s302 (8b31f0-C x2
   ui_ptr_ring_clear_and_delete_entries, 614790 x2 i10861 unowned,
   617450 x2 i10884 unowned -- pre302shortform=0 per e302_gapcheck DYN;
   1b9f20-B x1 tile_map_geometry_contour_block_destroy first E-lane
   sighting s302, 181 prior hits).
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s302 max
   0x100 singleton a418e0 mov[f+0xb0]; window-min disp +0x40 a40e20
   edx=0x48, window-max disp +0x1a0 a41290 edx=0xc8). 0 vector heads
   s302 (third consecutive zero-vector window; s299 506-elem a3b730
   remains run-max r8d-leg count). 0 raw-rel32 phantoms s302 (clean
   window; 80 raw hits for 80 heads).
   No SYMBOLS-E rows minted s302; owner lane (EH/frame + accessor) decides. */

/* E s303 (window i22597..i22676 @0x140a41b70; 80 entries unw 0x140bfce08,
   80x95c65c-sized + 0x17b520-flagged + 0x95c928-vector; 0 minted, owners=[]
   x130 scan F s303). FIRST all-sized window in the bfce08 crawl: 0 flag heads,
   0 vector heads (fourth consecutive zero-vector window). No NEW flag word
   s303 -- the mechanical cumulative flag-word set s268-s303 (e268..e303
   extract dumps; e255-e267 absent, carried) stays at 23 words
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/
   +0x54/+0x60/+0x64/+0x70/+0x78/+0x80/+0x88/+0xb0/+0xc8/+0x120/+0x128/
   +0x1e0} (+0x28 NEW s301 a3f6bc, absent s302/s303; +0x30 first s268,
   +0x50 first s282 a10a5c, +0x70 first s275 a017b4 -- the s298 "25 words",
   s299 "27 words NEW +0x50/+0x70" and s300 "22 words / no NEW word"
   figures remain superseded -- do not cite forward; crawl-highest flag
   mask remains 0x400000 s302 a40bc8, no flag heads s303 to supersede it).
   0 strict-0-hit gap targets s303 (9 in-window targets, nearest 617450
   pre303shortform=10, first E-lane sighting s302; 1b9f20-B x7 second
   E-lane sighting, 614790 absent s303).
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s303 max 0xf0
   singleton a42100 mov[f+0x60], min 0x60 x5; dominant 0xa8 x31 + 0xa0 x26;
   window-min disp +0x40 a41bfc edx=0xb8, window-max disp +0x318 a42d50
   edx=0x60 -- crawl-max disp? s301 max was +0x200; +0x318 exceeds it,
   documentary only, 95c65c ignores edx). 0 vector heads s303 (s299
   506-elem a3b730 remains run-max r8d-leg count). 4 raw-rel32 phantoms
   s303 (a41e18/a42259/a42740/a429c6 -- disp32/immediate byte phantoms;
   scan-E counts 85 raw hits for 81 heads (80 window + anchor),
   objdump resolves each head to exactly one real call).
   No SYMBOLS-E rows minted s303; owner lane (EH/frame + accessor) decides. */

/* E s304 (window i22677..i22756 @0x140a42e4c; 80 entries unw 0x140bfce08,
   48x95c65c-sized + 32x17b520-flagged + 0x95c928-vector; 0 minted, owners=[]
   x115 scan F s304). Flag heads return s304 after the s303 all-sized window:
   +0x60 wide ladder x22 (a43ae0..a4414e, masks 0x4..0x40000000) + +0x70 x5
   (a43890..a439a8, all lea[f+0x78]) + +0x64 x5 (a441ac..a442b9); all three
   words already in the 23-word set, so no NEW flag word s304 -- the
   mechanical cumulative set s268-s304 stays at 23 words
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/
   +0x54/+0x60/+0x64/+0x70/+0x78/+0x80/+0x88/+0xb0/+0xc8/+0x120/+0x128/
   +0x1e0} (+0x28 NEW s301 a3f6bc, absent s302/s303/s304; +0x50 first
   s282 a10a5c, +0x70 first s275 a017b4, +0x30 first s268 -- the s298
   "25 words", s299 "27 words NEW +0x50/+0x70" and s300 "22 words /
   no NEW word" figures remain superseded -- do not cite forward).
   Crawl-highest flag mask now 0x40000000 (a4414e flag +0x60 mask
   0x40000000 lea[f+0xe8] ->14017b520, objdump-verified s304:
   mov 0x60(%rbp),%eax @a44157, and $0x40000000,%eax @a4415a,
   andl $0xbfffffff, 0x60(%rbp) @a44163 -- prior high 0x400000 s302
   a40bc8 surpassed).
   1 strict-0-hit gap target NEW for the E lane s304 (8b31e0 x1
   i13651 unowned -- pre304shortform=0 per e304_gapcheck DYN;
   1b9f20-B x1 third E-lane sighting s304, 614790 x1 recurrence,
   5f45d0-G/8f71b0 x1 each, 8dbac0-E x3).
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s304 max
   0x140 singleton a4373c mov[f+0xa8]; window-min disp +0x60 a433dd
   edx=0xa8, window-max disp +0x318 a42e4c/a43399 edx=0xa0 -- ties
   the crawl-max disp s303 a42d50). 0 vector heads s304 (fifth
   consecutive zero-vector window; s299 506-elem a3b730 remains
   run-max r8d-leg count). 5 raw-rel32 phantoms s304
   (a43234/a43ae0/a43b15/a43ef0/a4414e -- disp32/immediate byte
   phantoms; scan-E counts 86 raw hits for 81 heads (80 window +
   anchor), objdump resolves each head to exactly one real call).
   No SYMBOLS-E rows minted s304; owner lane (EH/frame + accessor) decides. */

/* E s305 (window i22757..i22836 @0x140a442ee; 80 entries unw 0x140bfce08,
   54x95c65c-sized + 26x17b520-flagged + 0x95c928-vector; 0 minted, owners=[]
   x112 scan F s305). Flag heads continue s305 after the s304 return:
   +0x64 ladder x11 (a442ee..a44577, masks 0x80..0x100000) + +0x60 x8
   (a44d30..a44e84 x7 + a45072 x1) + +0x20 x3 (a45270/a45d40/a45d66,
   mov x2) + +0xb0 x3 (a458dc..a4593a, 47B) + +0x34 x1 singleton a4461c
   (mask 0x1, lea[f+0x68] -> 17b520); all five words already in the 23-word
   set, so no NEW flag word s305 -- the mechanical cumulative set
   s268-s305 stays at 23 words {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/
   +0x40/+0x48/+0x4c/+0x50/+0x54/+0x60/+0x64/+0x70/+0x78/+0x80/+0x88/+0xb0/
   +0xc8/+0x120/+0x128/+0x1e0} (+0x28 NEW s301 a3f6bc, absent
   s302/s303/s304/s305; +0x50 first s282 a10a5c, +0x70 first s275
   a017b4, +0x30 first s268 -- the s298 "25 words", s299 "27 words
   NEW +0x50/+0x70" and s300 "22 words / no NEW word" figures remain
   superseded -- do not cite forward).
   Crawl-highest flag mask remains 0x40000000 (s304 a4414e flag +0x60
   mask 0x40000000 lea[f+0xe8] ->14017b520, objdump-verified s304:
   mov 0x60(%rbp),%eax @a44157, and $0x40000000,%eax @a4415a,
   andl $0xbfffffff, 0x60(%rbp) @a44163 -- s305 high is 0x100000
   a44577 flag +0x64, objdump-verified s305).
   1 strict-0-hit gap target NEW for the E lane s305 (264df0 x2
   i5449 C-owned ui_confirm_dialog_destruct_head -- pre305shortform=0
   per e305_gapcheck DYN; 1ef380-G x1 first E-lane window sighting s305,
   8b31e0 x1 second E-lane sighting s305, 5f45d0-G/8f71b0 x3 each,
   8dbac0-E x17; 1b9f20-B/614790 x0 s305).
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s305 max
   0x140 x2 a44c0c mov[f+0xc8] / a458bc mov[f+0x210]; window-min disp
   +0x50 a44790 edx=0x100 / a44b70 edx=0x98, window-max disp +0x220
   (0xc8,+0x220) x4 -- documentary only, 95c65c ignores edx). 0 vector
   heads s305 (sixth consecutive zero-vector window; s299 506-elem
   a3b730 remains run-max r8d-leg count). 3 raw-rel32 phantoms s305
   (a44328/a44577/a45e30 -- disp32 byte phantoms; scan-E counts 84 raw
   hits for 81 heads (80 window + anchor), objdump resolves each head
   to exactly one real call).
   No SYMBOLS-E rows minted s305; owner lane (EH/frame + accessor) decides. */

/* s306 (window i22837..i22916 = 0x140a45e94..0x140a47174, 80 bfce08 EH
   glue heads sighted, 0 minted): 35 sized-delete via 95c65c (31x 32B +
   4x 29B disp8; size census 0xe8 x8 dominant, 0x98/0x60/0xe0 x3, pairs
   0x80/0x90/0xc8/0xf0 x2, 0x188 max a469e3 mov[f+0x100]; fields
   +0x58..+0x118, +0x100 x17 dominant repeat) + 45 flag-gated via 17b520
   (44 lea + 1 mov) + 0 vector via 95c928 (seventh consecutive zero-vector
   window). Flag ladders: +0x50 x25 (a46359..a469b5 masks 0x1..0x800000
   ascending + a47174 mask 0x1 tail, lea +0x58/+0x68/+0x78/+0x88) +
   +0x30 x14 (a46c9c..a46f28 masks {0x2..0x80,0x400..0x10000}) +
   +0x20 x4 (a45e94..a45fb0) + +0xa0 x2 (a46a7c/a46aa8, 44B pair,
   masks 0x1/0x2, lea +0x70/+0x58 -- NEW flag word s306; cumulative
   set now 24 words {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/
   +0x48/+0x4c/+0x50/+0x54/+0x60/+0x64/+0x70/+0x78/+0x80/+0x88/+0xa0/
   +0xb0/+0xc8/+0x120/+0x128/+0x1e0} (+0x28 NEW s301 a3f6bc, absent
   s302-s306; +0x50 first s282 a10a5c, +0x70 first s275 a017b4, +0x30
   first s268 -- the s298 "25 words", s299 "27 words NEW +0x50/+0x70"
   and s300 "22 words / no NEW word" figures remain superseded, and
   the s305 "23 words" figure is superseded by 24 from s306 forward --
   do not cite forward).
   Crawl-highest flag mask remains 0x40000000 (s304 a4414e flag +0x60
   mask 0x40000000 lea[f+0xe8] ->14017b520, objdump-verified s304:
   mov 0x60(%rbp),%eax @a44157, and $0x40000000,%eax @a4415a,
   andl $0xbfffffff, 0x60(%rbp) @a44163 -- s306 high is 0x800000
   a469b5 flag +0x50, objdump-verified s306).
   1 strict-0-hit gap target NEW for the E lane s306 (8adf70 x1
   i13597 no strict SYMBOLS row -- pre306shortform=0 per e306_gapcheck
   DYN; 89dd00-A/I x2, 1b9f20-B x1 (returns s306 after x0 s305),
   4bcde0 x2, 5f45d0-G/8f71b0 x1 each, 8dbac0-E x1; 8dcbf0 x0 s306
   after x13 s305).
   Run-max sized-delete size remains 0x4c20 (s293 a2d840; s306 max
   0x188 x1 a469e3 mov[f+0x100]; window-min disp
   +0x58 a4606c edx=0x60 / a4633c edx=0xe8, window-max disp +0x118
   (a462dc/a46503/a46a43, x3) -- documentary only, 95c65c ignores edx).
   0 vector heads s306 (seventh consecutive zero-vector window; s299
   506-elem a3b730 remains run-max r8d-leg count). 10 raw-rel32 phantoms
   s306 (9 in-window: a4633c/a466c4/a4675d/a46802/a46878/a468f1/a4696a/
   a46a23 sized-imm 0xe8 + a4670f E9-in-call-rel; +1 anchor a45e30
   disp32; scan-E counts 91 raw hits for 81 heads (80 window + anchor),
   objdump resolves each head to exactly one real call).
   No SYMBOLS-E rows minted s306; owner lane (EH/frame + accessor) decides. */
/* s307 (window i22917..i22996 a4719a..a488b2 + anchor a47174, all unw bfce08):
   cumulative flag-word census over e268..e307 extract2 dumps recounts 27 distinct
   words, NOT 24 (see PROGRESS-E s307 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}.  +0x68/+0x90 are NEW s307 (0 "(flag [f+.." lines
   pre-s307; objdump: a48150 flag+0x68 mask1 lea+0x70, a48290/a482df/a4830e/
   a4833d flag+0x90 ladder masks 1/2/4/8 lea {a8/b8/98/a8}); +0x140 (s282) and
   +0xe0 (s287/s294) are pre-s307 extract2-only words the s306 24-word prose
   set missed (grep "(flag [f+0x140]" pre-s307 x1 but not in the 24-set;
   +0xe0 never in the prose set). "+0x54" stays in the 24-set but no
   extract2 FLAG[+0x54] line was found s268..s307 (grep s307) -- carried,
   unverified either way (e255-e267 extract dumps absent).
   No SYMBOLS-E rows minted s307; owner lane (EH/frame + accessor) decides. */

/* s308 (window i22997..i23076 a488d2..a49e10 + anchor a488b2, all unw bfce08):
   cumulative flag-word census over e268..e308 extract2 dumps recounts 27 distinct
   words, SAME composition as s307 (see PROGRESS-E s308 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}.  s308 adds NO new word (0 legs +0x68/+0x90 this
   window; only +0x50 x1 a49228 mask1 lea+0x58 38B and +0x60 x1 a49500 mask1
   lea+0x90 41B, both known words, objdump-verified s308). Window shape: 78
   sized-delete via 95c65c (69x 32B + 9x 29B disp8; size census 0x200 x19
   dominant (a499fc..a49e10 mov[f+0xc0] x19 run, objdump-verified s308),
   0xa8 x10, 0xa0/0xc8 x8, 0x80 x7, 0x90 x6, 0x98 x4, 0x88 x3, pairs
   0x60/0x78/0x100/0xb0/0x58 x2, singletons 0x70/0xb8/0xe0; fields
   +0x40..+0x228, +0xc0 x22 dominant) + 2 flag-gated via 17b520 + 0 vector
   via 95c928 (ninth consecutive zero-vector window). 1 raw-rel32 phantom
   s308 (a48b70 disp32 0xe8; scan-E counts 82 raw hits for 81 heads (80
   window + anchor), objdump resolves each head to exactly one real call).
   No SYMBOLS-E rows minted s308; owner lane (EH/frame + accessor) decides. */

/* s309 (window i23077..i23156 a49e48..a4b078 + anchor a49e10, all unw bfce08):
   cumulative flag-word census over e268..e309 extract2 dumps recounts 27 distinct
   words, SAME composition as s308 (see PROGRESS-E s309 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}.  s309 adds NO new word (0 legs +0x68/+0x90 this
   window; +0x50 x19 ladder a4a5e8..a4aa5d masks 0x1..0x40000 lea {0x78/0x68
   alternating, a4a634 lea+0x58 mask 0x4 leg}, +0x20 x10 ladder a4a12c..a4a2ad
   masks 0x1..0x200, +0x30 x8 split (a4a2ec mask 0x1 + a4ab6c..a4ad5a masks
   0x1/0x2/0x4000..0x40000), +0x40 x1 a49fc0 mask 0x1 lea+0x48, +0x60 x2
   a4b01d/a4b043 -- all known words, objdump-verified s309; window-high mask
   0x40000 tied (+0x50 a4aa5d / +0x30 a4ad5a), below the 0x40000000 scaffold).
   Window shape: 40 sized-delete via 95c65c (37x 32B + 3x 29B disp8; size
   census 0xc8 x8 dominant, 0xe8 x7, 0x200 x5 (a49e48..a49f64 (0x200,+0xc0)
   run -- continuation of s308 x19, 24-head combined run), 0xa8 x4, 0x98 x3,
   pairs 0x80/0x90/0x140/0xf0 x2, singletons 0x70/0xc0/0x120/0xe0/0x118; fields
   +0x60..+0x160, +0xf0 x18 dominant) + 40 flag-gated via 17b520 (all lea,
   0 mov) + 0 vector via 95c928 (tenth consecutive zero-vector window).
   8 raw-byte phantoms s309 ((0xe8,+0xf0) x7 edx-imm + a4a65a rel32 self-count;
   scan-E counts 89 raw hits for 81 heads (80 window + anchor), objdump
   resolves each head to exactly one real call).
   No SYMBOLS-E rows minted s309; owner lane (EH/frame + accessor) decides. */

/* s310 (window i23157..i23236 a4b0a4..a4c34e + anchor a4b078, all unw bfce08):
   cumulative flag-word census over e268..e310 extract2 dumps recounts 27 distinct
   words, SAME composition as s309 (see PROGRESS-E s310 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}.  s310 adds NO new word (0 legs +0x68/+0x90 this
   window; +0x60 x6 (a4b0c1/a4b0e7/a4b27d/a4b2a3/a4b321/a4b347 masks
   0x4/0x8/0x1/0x2/0x4/0x8 lea {0x68/0x98/0x68/0x88/0x68/0x98}), +0x50 x4
   all mask 0x1 (a4b170/a4b410/a4b7d8/a4b9e8 lea {0x60/0x88/0x58/0x58}),
   +0x40 x2 (a4b5e0/a4c2cc mask 0x1 lea+0x48) -- all known words,
   objdump-verified s310; window-high mask 0x8 tied (+0x60 a4b0e7/a4b347),
   below the 0x40000000 scaffold).
   Window shape: 68 sized-delete via 95c65c (56x 32B disp32 + 12x 29B disp8;
   size census 0x200 x24 dominant (a4bfb0..a4c25c (0x200,+0xa0) x13 run +
   a4bcc0..a4bf04 (0x200,+0xb0) x9 run + a4c316/a4c34e (0x200,+0xd0) x2),
   0x80 x9, 0xa0 x8, 0xb0 x6, 0x98 x5, 0x2b0/0xc8/0x88 x4, 0x60 x2,
   singletons 0x70/0x90; fields +0x20..+0x150, +0xa0 x14 dominant) + 12
   flag-gated via 17b520 (all lea, 0 mov) + 0 vector via 95c928 (eleventh
   consecutive zero-vector window). 1 raw-byte phantom s310 (a4b7b8
   disp32 0xe8; scan-E counts 82 raw hits for 81 heads (80 window +
   anchor), objdump resolves each head to exactly one real call).
   No SYMBOLS-E rows minted s310; owner lane (EH/frame + accessor) decides. */

/* s311 (window i23237..i23316 a4c386..a4d410 + anchor a4c34e, all unw bfce08):
   cumulative flag-word census over e268..e311 extract2 dumps recounts 27 distinct
   words, SAME composition as s310 (see PROGRESS-E s311 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}.  s311 adds NO new word (0 legs +0x68/+0x90 this
   window; +0x40 x1 singleton (a4ccac mask 0x1 lea+0x48) -- all known words,
   objdump-verified s311; window-high mask 0x1 singleton (+0x40 a4ccac),
   below the 0x40000000 scaffold).
   Window shape: 79 sized-delete via 95c65c (79x 32B disp32, 0x 29B disp8;
   size census 0x200 x76 dominant (a4c386..a4d09e (0x200,+0xd0) x60 run +
   a4d104..a4d410 (0x200,+0xa0) x16 run, split by breakers a4cc60
   (0xb0,+0xd0) + a4cc8c (0x80,+0xe0) + flag a4ccac),
   0xb0 x2, 0x80 x1; fields
   +0xa0..+0xe0, +0xd0 x61 dominant) + 1
   flag-gated via 17b520 (1 lea, 0 mov) + 0 vector via 95c928 (twelfth
   consecutive zero-vector window). 3 raw-byte phantoms s311 (a4cb5a +
   a4cd5a call-rel 0xe8 + a4ccac flag call-rel 0xe8; scan-E counts 84 raw
   hits for 81 heads (80 window + anchor), objdump resolves each head to
   exactly one real call).
   No SYMBOLS-E rows minted s311; owner lane (EH/frame + accessor) decides. */

/* s312 window i23317..i23396 @0x140a4d448 (32B head: 0x140a4d448..0x140a4d468;
   window a4d448..a4e4ae, last end 0x140a4e4ce; next begin i23397 0x140a4e4da,
   12B right-boundary range -- objdump-verified s312). All 80 unw
   0x140bfce08; lengths 32Bx79 + 38Bx1. cumulative flag-word census over
   e268..e312 extract2 dumps recounts 27 distinct words, SAME composition
   as s311 (see PROGRESS-E s312 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s312 adds NO new word (0 legs +0x68/+0x90 this
   window; +0x40 x1 singleton (a4dd8c mask 0x1 lea+0x48) -- all known words,
   objdump-verified s312; window-high mask 0x1 singleton (+0x40 a4dd8c),
   below the 0x40000000 scaffold).
   Window shape: 79 sized-delete via 95c65c (79x 32B disp32, 0x 29B disp8;
   size census 0x200 x76 dominant (a4d448..a4dd18 (0x200,+0xa0) x42 run +
   a4ddca..a4e4ae (0x200,+0xd0) x34 run, split by breakers a4d510
   (0xb0,+0xa0) + a4dd40 (0xb0,+0xd0) + a4dd6c (0x80,+0xe0) + flag a4dd8c),
   0xb0 x2, 0x80 x1; fields
   +0xa0..+0xe0, +0xa0 x43 dominant) + 1
   flag-gated via 17b520 (1 lea, 0 mov) + 0 vector via 95c928 (thirteenth
   consecutive zero-vector window). 10 raw-byte phantoms s312 (a4dc50/7c/b4/
   e0/dd18/dd40 E9-phantoms + a4dd6c/ddca/de02/de3a E8-phantoms; scan-E counts
   91 raw hits for 81 heads (80 window + anchor), objdump resolves each
   head to exactly one real call).
   No SYMBOLS-E rows minted s312; owner lane (EH/frame + accessor) decides. */

/* s313 window i23397..i23476 @0x140a4e4da (32B head: 0x140a4e4da..0x140a4e4fa;
   window a4e4da..a4f5bc, last end 0x140a4f5dc; next begin i23477 0x140a4f5e8,
   12B right-boundary range -- objdump-verified s313). All 80 unw
   0x140bfce08; lengths 32Bx80 (all-sized window, first flag-free since s303).
   cumulative flag-word census over e268..e313 extract2 dumps recounts 27 distinct words, SAME composition
   as s312 (see PROGRESS-E s313 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s313 adds NO new word (0 flag heads this window;
   +0x68/+0x90/+0x40 absent this window; no window-high mask -- 0 flag legs).
   Window shape: 80 sized-delete via 95c65c (80x 32B disp32, 0x 29B disp8;
   size census 0x200 x78 dominant (a4e4da..a4ec6a (0x200,+0xd0) x39 run +
   a4ecec..a4f5bc (0x200,+0xa0) x39 run, split by breakers a4ec90/a4ef70
   (0xb0,+0xa0) x2),
   0xb0 x2; fields
   +0xa0..+0xd0, +0xa0 x41 dominant) + 0
   flag-gated via 17b520 + 0 vector via 95c928 (fourteenth
   consecutive zero-vector window). 0 raw-byte phantoms s313 (CLEAN window,
   joins s302/s287; scan-E counts 81 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   No SYMBOLS-E rows minted s313; owner lane (EH/frame + accessor) decides. */

/* s314 window i23477..i23556 @0x140a4f5e8 (32B head: 0x140a4f5e8..0x140a4f608;
   window a4f5e8..a50a00, last end 0x140a50a20; next begin i23557 0x140a50a38,
   24B right-boundary range -- objdump-verified s314). All 80 unw
   0x140bfce08; lengths 32Bx61 + 38Bx10 + 29Bx4 + 41Bx3 + 43Bx1 + 46Bx1.
   cumulative flag-word census over e268..e314 extract2 dumps recounts 27 distinct words, SAME composition
   as s313 (see PROGRESS-E s314 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s314 adds NO new word (15 flag heads this window:
   +0x20 x11 + +0x50 x4, window-max mask 0x80 tied a50014/a507dd;
   +0x68/+0x90/+0x40 absent this window).
   Window shape: 65 sized-delete via 95c65c (61x 32B disp32 + 4x 29B disp8;
   size census 0x200 x39 dominant (a4f5e8..a4f8a8 (0x200,+0xa0) x14 run +
   a4f920..a4feb4 (0x200,+0xb0) x25 run, legs split by breakers a4f8d0/a4fd90
   (0xb0,+0xb0) x2),
   + the (0x98,+0xd0) x11 run a5013c..a502f4; fields
   +0x60..+0x118, +0xb0 x27 dominant) + 15
   flag-gated via 17b520 (+0x20 x11 ladder a4feec..a50014 masks 0x1..0x80
   + tail a50590..a505dc masks 0x1..0x4; +0x50 x4 a50504/a5054a/a506e8/a507dd
   masks 0x1/0x2/0x8/0x80) + 0 vector via 95c928 (fifteenth
   consecutive zero-vector window). 0 raw-byte phantoms s314 (CLEAN window,
   joins s313/s302/s287; scan-E counts 81 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   No SYMBOLS-E rows minted s314; owner lane (EH/frame + accessor) decides. */

/* s315 window i23557..i23636 @0x140a50a38 (43B head is next window's i23637 @0x140a5200d;
   window a50a38..a51fed, last end 0x140a5200d; next begin i23637 0x140a5200d,
   0B right-boundary range -- objdump-verified s315). All 80 unw
   0x140bfce08; lengths 32Bx63 + 38Bx11 + 29Bx4 + 41Bx1 + 43Bx1.
   cumulative flag-word census over e268..e315 extract2 dumps recounts 27 distinct words, SAME composition
   as s314 (see PROGRESS-E s315 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s315 adds NO new word (13 flag heads this window:
   +0x50 x9 + +0x60 x4, window-max mask 0x80 a51fc2;
   +0x68/+0x90/+0x40 absent this window).
   Window shape: 67 sized-delete via 95c65c (63x 32B disp32 + 4x 29B disp8;
   size census 0xa8 x18 dominant,
   0xa0 x17, 0xf0/0x60/0xe8 x5, 0x78 x4, 0x98 x3, 0x70 x2,
   singletons 0x58/0xd8/0xe0/0x168/0x138/0x118/0x170/0x100; fields
   +0x60..+0x2d8, +0xd0 x11 dominant, +0xc0 x9) + 13
   flag-gated via 17b520 (+0x50 x9 ladder a51d14..a51fc2 masks 0x1..0x80
   + early a50b94 mask 0x8; +0x60 x4 a50a58/a50a9e/a51778/a5179e
   masks 0x1/0x2) + 0 vector via 95c928 (sixteenth
   consecutive zero-vector window). 9 raw-byte phantoms s315 (9 sized heads:
   a50db0/a50fc4/a5118d/a51b59/a51cf4/a51ea4/a51f10/a51f7c/a51fed;
   scan-E counts 90 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   No SYMBOLS-E rows minted s315; owner lane (EH/frame + accessor) decides. */

/* s316 window i23637..i23716 @0x140a5200d (32B head is next window's i23717 @0x140a5399c;
   window a5200d..a53970, last end 0x140a53990; next begin i23717 0x140a5399c,
   12B right-boundary range (1 stub jmp 17b520) -- objdump-verified s316). All 80 unw
   0x140bfce08; lengths 32Bx37 + 29Bx22 + 43Bx11 + 38Bx10.
   cumulative flag-word census over e268..e316 extract2 dumps recounts 27 distinct words, SAME composition
   as s315 (see PROGRESS-E s316 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s316 adds NO new word (21 flag heads this window:
   +0x50 x11 contiguous ladder a5200d..a52267 masks 0x100..0x40000 (direct
   continuation of the s315 +0x50 ladder a51d14..a51fc2 masks 0x1..0x80 --
   same host ladder, do not merge across sessions by adjacency alone)
   + +0x20 x10 (returns after absent s308-s315, last s307);
   window-max mask 0x40000 a52267; +0x68/+0x90/+0x40/+0x30/+0x60 absent this window).
   Window shape: 59 sized-delete via 95c65c (37x 32B disp32 + 22x 29B disp8;
   size census 0xc8 x13 dominant,
   0x90 x7, 0x20 x5, 0xe8/0x98/0x60 x4, 0xb8 x3, pairs 0x38/0x28/0x10 x2,
   singletons 0xe0/0xa8/0xf8/0xd0/0x88/0x30/0x50/0x18/0x58/0x140/0xb0/0x78/0x68;
   fields +0x20..+0x230, +0xc0 x7 dominant, +0x58 x4) + 21
   flag-gated via 17b520 (+0x50 x11 ladder a5200d..a52267 masks 0x100..0x40000
   + +0x20 x10 a52410..a53944 masks {0x1,0x2} pairs + 0x4 + 0x10) + 0 vector via 95c928 (seventeenth
   consecutive zero-vector window). 5 raw-byte phantoms s316 incl. anchor (4 window heads:
   a520ba/a52130/a521a6/a5221c, all mov $0xe8,%edx imm32 byte 0; + anchor a51fed imm32 byte 0,
   byte-identical to s315 phantom (ix));
   scan-E counts 86 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s316 (5 strict-0-hit, gap-lane only, no mint):
   6941f0 x24 NOENTRY 11B vtable-ptr setter (->0x140b13308), 695c40 x4 NOENTRY 11B
   vtable-ptr setter (->0x140ba3160), 695950 x1 i11598 67B ([rcx+0x38]/[rcx+0x28] free+zero),
   8afab0 x2 i13620 83B ([rcx]->8afb40 + sized-free 0x18), 1b14e0 x1 i3818 48B
   (rcx+0x50->95ebdc, [rcx]->95e88c); plus loose recurrence 8afb40 x3 i13621 (I-owned
   slot_array1504_clear_all_thread, pre316shortform=2 -- NOT a NEW target).
   No SYMBOLS-E rows minted s316; owner lane (EH/frame + accessor) decides. */

/* s317 window i23717..i23796 @0x140a5399c (46B head is next window's i23797 @0x140a5529c;
   window a5399c..a55262, last end 0x140a55290; next begin i23797 0x140a5529c,
   12B right-boundary range (1 stub jmp 17b520) -- objdump-verified s317). All 80 unw
   0x140bfce08; lengths 32Bx35 + 38Bx22 + 43Bx5 + 46Bx5 + 41Bx4 + 29Bx4 + 44Bx4 + 49Bx1.
   cumulative flag-word census over e268..e317 extract2 dumps recounts 27 distinct words, SAME composition
   as s316 (see PROGRESS-E s317 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s317 adds NO new word (41 flag heads this window:
   +0x20 x25 (a53a60..a54b68 masks 0x1..0x1000) + +0x60 x9 contiguous ladder
   a5506c..a55262 masks 0x1..0x8000 (returns after absent s316, last s315)
   + +0x80 x5 (a54428..a54781) + +0x70 x2 (a539f4/a53a1d);
   window-max mask 0x8000 a55262; +0x68/+0x90/+0x40/+0x30/+0x50 absent this window).
   Window shape: 39 sized-delete via 95c65c (35x 32B disp32 + 4x 29B disp8;
   size census 0xc8 x17 dominant,
   0x60 x8, 0xb8 x4, pairs 0xe8/0x100/0x90 x2,
   singletons 0xa0/0x70/0xf0/0x78;
   fields +0x60..+0x208, +0x208 x5 dominant, +0x1d0/+0x1f0 x4) + 41
   flag-gated via 17b520 (+0x20 x25 a53a60..a54b68 masks {0x1..0x1000 pairs}
   + +0x60 x9 a5506c..a55262 + +0x80 x5 + +0x70 x2) + 0 vector via 95c928 (eighteenth
   consecutive zero-vector window). 4 raw-byte phantoms s317 (4 window heads:
   a54408/a545b5/a54735/a54ffc, (i)/(iii) mov $0xe8,%edx imm32 byte 0; (ii)/(iv) mov 0xe8(%rbp),%rcx disp32 byte 0;
   anchor a53970 clean (edx=0xc8, no phantom));
   scan-E counts 85 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s317 (1 strict-0-hit, gap-lane only, no mint):
   6a6010 x1 i11689 39B ([rcx+0x40] free+zero [rcx+0x48]); plus loose recurrences
   8d28a0 x14 NOENTRY 11B vtable-ptr setter (->0x140b9fbd8, pre317shortform=173 -- NOT a NEW target),
   6941f0 x1 NOENTRY (first E-lane sighting s316, x24 then).
   No SYMBOLS-E rows minted s317; owner lane (EH/frame + accessor) decides. */

/* s318 window i23797..i23876 @0x140a5529c (29B head is next window's i23877 @0x140a596e0;
   window a5529c..a596ac, last end 0x140a596cc; next begin i23877 0x140a596e0,
   20B right-boundary range (1 stub jmp 17b520) -- objdump-verified s318). All 80 unw
   0x140bfce08; lengths 29Bx23 + 32Bx23 + 43Bx21 + 38Bx9 + 41Bx2 + 46Bx1 + 47Bx1.
   cumulative flag-word census over e268..e318 extract2 dumps recounts 27 distinct words, SAME composition
   as s317 (see PROGRESS-E s318 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s318 adds NO new word (34 flag heads this window:
   +0x20 x25 (a558c0..a55de3 masks 0x10..0x80000000 + 0x1/0x2 tail --
   ladder top 0x80000000 a55d47, NEW crawl-high, supersedes 0x40000000)
   + +0x60 x4 (a5529c/a552d6 masks 0x10000/0x40000 + a59651/a59677 masks 0x1/0x2)
   + +0x30 x4 (a56090/a59384..a593d0 masks 0x1/0x1/0x2/0x4 -- returns after absent s310-s317)
   + +0xa0 x1 (a58784 mask 0x1, 47B -- returns after absent s307-s317);
   window-max mask 0x80000000 a55d47; +0x68/+0x90/+0x40/+0x50/+0x70/+0x80/+0x28 absent this window).
   Window shape: 46 sized-delete via 95c65c (23x 32B disp32 + 23x 29B disp8;
   size census 0x10 x11 dominant,
   0x18 x5, 0xb0 x4, 0xe0/0x20/0xc8 x3, pairs 0x38/0x80/0x30 x2,
   singletons 0x98/0x2a0/0xa8/0x50/0x290/0x28/0x60/0x140/0x78/0x58/0x2b0;
   fields +0x30..+0x150, +0x50 x11 + +0xf0 x9 dominant) + 34
   flag-gated via 17b520 (+0x20 x25 a558c0..a55de3 + +0x60 x4 + +0x30 x4 + +0xa0 x1) + 0 vector via 95c928 (nineteenth
   consecutive zero-vector window). 2 raw-byte phantoms s318 incl. anchor (2 window heads:
   a55918/a55f5c, both call-rel32 byte 0 phantoms; anchor a55262 clean (mask 0x8000, no phantom));
   scan-E counts 83 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s318 (8 strict-0-hit, gap-lane only, no mint):
   8b0800 x3 i13633 202B, 6d14e0 x2 i11757 216B, 6d14c0 x1 i11756 27B,
   8af020 x1 i13605 63B, 8aef50 x1 i13603 15B (all no strict SYMBOLS row);
   plus 3 strictly-owned strict-0-hit: 6b1fa0 x1 i11725 C-owned mm_ui_destruct_cleanup_head,
   6e9430 x1 i11801 H/J-owned render_context988_dtor, 8b04b0 x1 i13630 H-owned
   render_ring378_header_cleanup_from_dtor -- all first E-lane sightings s318, record only.
   No SYMBOLS-E rows minted s318; owner lane (EH/frame + accessor) decides. */
/* s319 window i23877..i23956 @0x140a596e0 (38B head is next window's i23957 @0x140a5aa5f;
   window a596e0..a5aa3f, last end 0x140a5aa5f; next begin i23957 0x140a5aa5f,
   0B right-boundary range (empty) -- objdump-verified s319). All 80 unw
   0x140bfce08; lengths 32Bx48 + 38Bx19 + 29Bx13.
   cumulative flag-word census over e268..e319 extract2 dumps recounts 27 distinct words, SAME composition
   as s318 (see PROGRESS-E s319 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s319 adds NO new word (19 flag heads this window:
   +0x60 x9 (a59800/a59ac3/a59b21/a59b7f masks 0x1/0x2/0x4/0x8 + a5a500/a5a546/a5a77c/a5a7a2/a5aa19 masks 0x1/0x2/0x4/0x8/0x10)
   + +0x20 x6 (a5a25c..a5a3e8 masks 0x2/0x2/0x2/0x1/0x2/0x10 -- continues s318 contiguous word)
   + +0x40 x4 (a59f60..a5a012 masks 0x1/0x2/0x4/0x8 -- returns after absent s313-s318, last s312 a4dd8c);
   window-max mask 0x10 a5a3e8/a5aa19; crawl-high remains 0x80000000 s318 a55d47; +0x68/+0x90/+0x70/+0x80/+0x50/+0x30/+0xa0 absent this window).
   Window shape: 61 sized-delete via 95c65c (48x 32B disp32 + 13x 29B disp8;
   size census 0x80 x25 dominant,
   0xc8 x16, 0x78/0x100/0x98 x3, pairs 0x88/0x70/0xb0 x2,
   singletons 0xb8/0xa8/0x60/0x58/0x90;
   fields +0x60..+0x258, +0x130 x10 + +0x140 x8 + +0x240 x6 dominant) + 19
   flag-gated via 17b520 (+0x60 x9 + +0x20 x6 + +0x40 x4) + 0 vector via 95c928 (twentieth
   consecutive zero-vector window). 0 raw-byte phantoms s319 incl. anchor (clean window;
   scan-E counts 81 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s319 (1 strict-0-hit, gap-lane only, no mint):
   8b0c50 x2 i13638 228B I/C-owned ui_file_grid_rows_cleanup_and_clear_thread/ui_file_grid_rows_cleanup_and_clear
   (ring walk cmp [rcx+0x10]/divl [rcx+8] + per-elem frees [rbx+0x30]/[rbx+0x20]/[rbx+0x10] -> 9b6ac0; pre319shortform=0) -- first E-lane sighting s319, record only.
   No SYMBOLS-E rows minted s319; owner lane (EH/frame + accessor) decides. */
/* s320 window i23957..i24036 @0x140a5aa5f (32B head is next window's i24037 @0x140a5bffc;
   window a5aa5f..a5bfdc, last end 0x140a5bffc; next begin i24037 0x140a5bffc,
   0B right-boundary range (empty) -- objdump-verified s320). All 80 unw
   0x140bfce08; lengths 32Bx51 + 38Bx18 + 29Bx5 + 43Bx4 + 41Bx2.
   cumulative flag-word census over e268..e320 extract2 dumps recounts 27 distinct words, SAME composition
   as s319 (see PROGRESS-E s320 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s320 adds NO new word (24 flag heads this window:
   +0x60 x10 (a5aa5f/a5aa85/a5aae3/a5ab0e/a5ab71/a5ab9c masks 0x20/0x40/0x80/0x100/0x200/0x400
   + a5b070/a5b0b9 masks 0x1/0x2 + a5bf20/a5bf86 masks 0x1/0x2)
   + +0x40 x5 (a5b350/a5b396/a5b4b5/a5b693/a5b761 masks 0x1/0x2/0x4/0x8/0x10 -- continues s319)
   + +0x30 x4 (a5abf8..a5ac6a masks 0x1/0x2/0x4/0x8 -- returns after absent s319)
   + +0x20 x3 (a5bbe0..a5bc2c masks 0x1/0x2/0x4)
   + +0x70 x2 (a5aec0/a5af06 masks 0x1/0x2 -- returns after absent s319);
   window-max mask 0x400 a5ab9c; crawl-high remains 0x80000000 s318 a55d47; +0x68/+0x90/+0xa0/+0x50/+0x80/+0x28 absent this window).
   Window shape: 56 sized-delete via 95c65c (51x 32B disp32 + 5x 29B disp8;
   size census 0x80 x26 dominant,
   0x98 x9 + 0xc8 x9, 0x90 x3, pairs 0xa8/0x88/0x60 x2,
   singletons 0x68/0x100/0xb0;
   fields +0x48..+0x240, +0x190 x13 dominant) + 24
   flag-gated via 17b520 (+0x60 x10 + +0x40 x5 + +0x30 x4 + +0x20 x3 + +0x70 x2) + 0 vector via 95c928 (twenty-first
   consecutive zero-vector window). 0 raw-byte phantoms s320 incl. anchor (clean window;
   scan-E counts 81 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s320: none (0 strict-0-hit; smallest DYN prior-count
   8adf70 pre320shortform=15, recurrence only, record only).
   No SYMBOLS-E rows minted s320; owner lane (EH/frame + accessor) decides. */
/* s321 window i24037..i24116 @0x140a5bffc (38B head is next window's i24117 @0x140a5d516;
   window a5bffc..a5d4f0, last end 0x140a5d516; next begin i24117 0x140a5d516,
   0B right-boundary range (empty) -- objdump-verified s321). All 80 unw
   0x140bfce08; lengths 32Bx46 + 38Bx17 + 41Bx7 + 46Bx5 + 29Bx2 + 43Bx2 + 42Bx1.
   cumulative flag-word census over e268..e321 extract2 dumps recounts 28 distinct words, NEW +0x54 s321
   (the pre-s321 27-set did NOT contain +0x54 as a flag source -- 0 "(flag [f+0x54]" lines pre321,
   e321_mech-verified s321; see PROGRESS-E s321 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s321 ADDS ONE NEW word (+0x54 x5 a5c2a4/a5c2d6/a5c323/a5c3c9/a5c423;
   31 flag heads this window:
   +0x20 x16 (a5cb80 + a5d04c..a5d1d6 masks 0x1..0x200 + a5d440..a5d4f0 masks 0x1..0x10 -- continues s320 x3)
   + +0x60 x9 (a5c0d0 mask 0x4 + a5c918..a5ca85 masks 0x1..0x80 -- continues s320 x10)
   + +0x54 x5 NEW (a5c2a4..a5c423 masks 0x10/0x20/0x80/0x200/0x400)
   + +0x50 x1 singleton (a5c544 mask 0x8 -- returns after absent s317/s318/s319/s320; last s316);
   window-max mask 0x400 a5c423; crawl-high remains 0x80000000 s318 a55d47; +0x68/+0x90/+0xa0/+0x30/+0x40/+0x70/+0x80/+0x28 absent this window).
   Window shape: 48 sized-delete via 95c65c (46x 32B disp32 + 2x 29B disp8;
   size census 0xc8 x7 dominant,
   0x90 x6, 0xa0 x5, 0x80/0x60/0xe8 x4, 0x88/0x58/0xd8 x3, 0xc0 x2,
   singletons 0x78/0x180/0xb0/0x2f18/0x100/0x168/0x70;
   fields +0x68..+0x220, +0x1c0 x7 dominant) + 31
   flag-gated via 17b520 (+0x20 x16 + +0x60 x9 + +0x54 x5 + +0x50 x1) + 1 vector via 95c928 (a5cc5f, edx 0x58
   r8 0x87 = 135 elems over mov[f+0x40], elem-dtor 21aca0 -- breaks the twenty-one-window
   zero-vector run). 6 raw-byte phantoms s321 (edx=0xe8 x4 + mov[f+0xe8] x1 + call-rel32 x1;
   scan-E counts 87 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s321: 21acf0 (entry i4711, 36B, no strict SYMBOLS row;
   DYN pre321shortform=0; the 95c928-wrapper twin of the a5cc5f elem-dtor 21aca0 (i4710) --
   same 135-elem / 0x58-stride shape; record only).
   No SYMBOLS-E rows minted s321; owner lane (EH/frame + accessor) decides. */
/* s322 window i24117..i24196 @0x140a5d516 (32B head is next window's i24197 @0x140a5e610;
   window a5d516..a5e5e5, last end 0x140a5e610; next begin i24197 0x140a5e610,
   0B right-boundary range (empty) -- objdump-verified s322). All 80 unw
   0x140bfce08; lengths 32Bx31 + 38Bx20 + 43Bx13 + 29Bx10 + 41Bx6.
   cumulative flag-word census over e268..e322 extract2 dumps recounts 28 distinct words, SAME composition
   as s321 (see PROGRESS-E s322 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s322 adds NO new word (39 flag heads this window:
   +0x20 x16 (a5d516..a5d607 masks 0x20/0x40/0x80/0x100/0x200/0x400
   + a5d790..a5d90e masks 0x1/0x2/0x4/0x1/0x2/0x4/0x1/0x2/0x8/0x10 -- continues s321 x16)
   + +0x50 x16 (a5e2a3..a5e5e5 masks 0x1..0x8000 -- expands from s321 x1 singleton)
   + +0x60 x4 (a5d722 mask 0x1 + a5dab9/a5db60 masks 0x1/0x2 + a5db89 mask 0x10 -- continues s321 x9)
   + +0x70 x3 (a5d958..a5d9b6 masks 0x1/0x2/0x4 -- returns after absent s321; last s320 x2);
   window-max mask 0x8000 a5e5e5; crawl-high remains 0x80000000 s318 a55d47; +0x68/+0x90/+0x54/+0xa0/+0x28/+0x30/+0x40 absent this window).
   Window shape: 41 sized-delete via 95c65c (31x 32B disp32 + 10x 29B disp8;
   size census 0xe8 x7 dominant,
   0xc8 x5 + 0x80 x5, pairs 0xb0/0xb8/0x78/0x88/0x58/0xf8 x2,
   singletons 0x200/0x70/0xd0/0x148/0x170/0xc0/0x1b8/0x1c0/0xa0/0x98/0xa8/0xf0;
   fields +0x58..+0x190, +0xc0 x11 dominant) + 39
   flag-gated via 17b520 (+0x20 x16 + +0x50 x16 + +0x60 x4 + +0x70 x3) + 0 vector via 95c928 (first
   zero-vector window after s321's single vector head). 14 raw-byte phantoms s322 (rel32-operand x7 + edx=0xe8 x7;
   scan-E counts 95 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s322: 6e9da0 (entry i11802, 114B, A-owned mm_server_browser_query_dtor_release;
   DYN pre322shortform=0; record only).
   No SYMBOLS-E rows minted s322; owner lane (EH/frame + accessor) decides. */
/* s323 window i24197..i24276 @0x140a5e610 (32B head is next window's i24277 @0x140a60a44;
   window a5e610..a60a18, last end 0x140a60a38; next begin i24277 0x140a60a44,
   12B right-boundary range (1 stub) -- objdump-verified s323). All 80 unw
   0x140bfce08; lengths 32Bx67 + 29Bx13.
   cumulative flag-word census over e268..e323 extract2 dumps recounts 28 distinct words, SAME composition
   as s322 (see PROGRESS-E s323 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s323 adds NO new word (0 flag heads this window -- all-sized window;
   all of +0x20/+0x50/+0x60/+0x70 absent (last s322));
   window-max mask none; crawl-high remains 0x80000000 s318 a55d47; +0x68/+0x90/+0x54/+0xa0/+0x28/+0x30/+0x40 absent this window).
   Window shape: 80 sized-delete via 95c65c (67x 32B disp32 + 13x 29B disp8;
   size census 0x80 x32 dominant,
   0x98 x10, 0x88 x9, 0x38 x8, 0xb0 x4, 0xc8 x3 + 0x60 x3 + 0x50 x3,
   pairs 0x58/0xb8 x2,
   singletons 0x130/0x78/0x100/0xf0;
   fields +0x60..+0x888, +0x888 x19 dominant) + 0
   flag-gated via 17b520 + 0 vector via 95c928 (twenty-third
   consecutive zero-vector window; first all-sized window since s313/s303 -- flag absent entirely). 2 raw-byte phantoms s323 (mov disp32 0xe8 x2;
   scan-E counts 83 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s323: none (0 strict-0-hit; smallest DYN prior-count
   247ca0 pre323shortform=279, recurrence only, record only).
   No SYMBOLS-E rows minted s323; owner lane (EH/frame + accessor) decides. */
/* s324 window i24277..i24356 @0x140a60a44 (41B head is next window's i24357 @0x140a61e6b;
   window a60a44..a61e3d, last end 0x140a61e6b; next begin i24357 0x140a61e6b,
   0B right-boundary range (0 stubs) -- objdump-verified s324). All 80 unw
   0x140bfce08; lengths 46Bx51 + 41Bx11 + 38Bx10 + 32Bx4 + 43Bx4.
   cumulative flag-word census over e268..e324 extract2 dumps recounts 28 distinct words, SAME composition
   as s323 (see PROGRESS-E s324 item 3(a)):
   {+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s324 adds NO new word (flag words this window {+0x20 x29/+0x24 x24/+0x28 x23} -- all in set;
   +0x20 returns after absent s323; +0x28 returns after absent s302..s323; +0x68/+0x90/+0x54/+0x50/+0x60/+0x70 absent this window);
   window-max mask 0x80000000 x2 (a618f2 +0x24, a61e3d +0x20 -- ties crawl-high); crawl-high remains 0x80000000 s318 a55d47 (tied s324).
   Window shape: 4 sized-delete via 95c65c (4x 32B disp32 + 0x 29B disp8;
   size census 0x98 x2 dominant,
   singletons 0xc8/0x50 (0xc8 max a60d40 mov[f+0x358]);
   fields +0x188..+0x368) + 76
   flag-gated via 17b520 (76x lea, 0x mov) + 0 vector via 95c928 (twenty-fourth
   consecutive zero-vector window; flag-heavy window after s323 all-sized). 1 raw-byte phantom s324 (call rel32 0xe9 x1 at a61d0f;
   scan-E counts 82 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s324: none (0 strict-0-hit; smallest DYN prior-count
   89daf0 pre324shortform=553, recurrence only, record only).
   No SYMBOLS-E rows minted s324; owner lane (EH/frame + accessor) decides. */
/* s325 window i24357..i24436 @0x140a61e6b (29B head is next window's i24437 @0x140a63080;
   window a61e6b..a6305d, last end 0x140a6307a; next begin i24437 0x140a63080,
   6B right-boundary range (int3 pad, 0 stubs) -- objdump-verified s325). All 80 unw
   0x140bfce08; lengths 32Bx39 + 38Bx13 + 46Bx9 + 29Bx9 + 41Bx8 + 43Bx2.
   cumulative flag-word census over e268..e325 extract2 dumps recounts 29 distinct words (mechanical
   count; prose 29 incl. +0x54 excl. +0xe0 -- different compositions, same total, do not conflate;
   see PROGRESS-E s325 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xc8/+0x120/
    +0x128/+0x140/+0x1e0}. s325 ADDS +0x2c NEW (a61e6b..a6217e, x15 ladder; flag words this window {+0x2c x15/+0x20 x10/+0x60 x7} -- +0x2c new, others in set;
   +0x20 continues s324; +0x60 returns after absent s323/s324; +0x68/+0x90/+0x54/+0x50/+0x70 absent this window);
   window-max mask 0x80000 x1 (a6217e +0x2c); crawl-high remains 0x80000000 s318 a55d47 (tied s324, not s325).
   Window shape: 48 sized-delete via 95c65c (39x 32B disp32 + 9x 29B disp8;
   size census 0xc8 x13 + 0x60 x13 dominant,
   singletons 0x68/0xc (0xe0 max a62a80/a62a9d mov[f+0x60]; 0xc min x1 a62a37 mov[f+0x98]);
   fields +0x20..+0x240) + 32
   flag-gated via 17b520 (32x lea, 0x mov) + 0 vector via 95c928 (twenty-fifth
   consecutive zero-vector window; mixed window after s324 flag-heavy). 3 raw-byte phantoms s325 (disp32 0xe8 x2 at a6273d/a62c95; call rel32 0xe8 x1 at a6305d;
   scan-E counts 84 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s325: 89e540 x1 entry i13510 (strict-0-hit, pre325shortform=0, a62a57 gap; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s325; owner lane (EH/frame + accessor) decides. */
/* s326 window i24437..i24516 @0x140a63080 (38B head is next window's i24517 @0x140a64901;
   window a63080..a64840, last end 0x140a6485d; next begin i24517 0x140a64901,
   164B right-boundary range (13 stubs) -- objdump-verified s326). All 80 unw
   0x140bfce08; lengths 49Bx16 + 47Bx13 + 32Bx26 + 29Bx15 + 41Bx3 + 46Bx2 + 42Bx2 + 61Bx2 + 38Bx1.
   cumulative flag-word census over e268..e326 extract2 dumps recounts 31 distinct words (mechanical
   count; prose 31 incl. +0x54 excl. +0xe0 -- different compositions, same total, do not conflate;
   see PROGRESS-E s326 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xb4/+0xc8/+0xe8/+0x120/
    +0x128/+0x140/+0x1e0}. s326 ADDS +0xb4 and +0xe8 NEW (a6331c x4 ladder + a64120 x5 ladder respectively; flag words this window {+0xe8 x5/+0xb0 x4/+0xb4 x4/+0x20 x4} -- +0xb4/+0xe8 new, +0xb0/+0x20 in set;
   +0xb0 was already in the pre-s326 extract2 set (s305 a458dc/a4590b/a4593a prior ladder); +0x20 continues s325; +0x2c absent this window after s325 x15);
   window-max mask 0x20 x1 (a6426c +0xe8); crawl-high remains 0x80000000 s318 a55d47 (tied s324, not s325/s326).
   Window shape: 41 sized-delete via 95c65c (26x 32B disp32 + 15x 29B disp8;
   size census 0x28 x8 dominant,
   0x40 x6, 0x1b0/0x18/0x48 x4, 0x30/0x10 x3, 0x20 x2,
   singletons 0x148/0x50/0x58/0xb0/0xee0/0x988/0x790 (0xee0 max a647cc mov[f+0xc0]; 0x10 min x3);
   fields +0x20..+0x1d0) + 17
   flag-gated via 17b520 (14x lea + 3x mov) + 22 vector via 95c928 (elem-dtors 8d4a80 x12 + 8fce0 ret-stub x6 + 2dde00 x4;
   largest r8d 0xf3 x2 (a6391b/a63ccb, 243 elems, below s299 506-elem max) -- breaks the s322-s325 four-window zero-vector run).
   13 raw-byte phantoms s326 (disp32 0xe8 x2 at a638ea/a63c9a; mov/andl disp32 0xe8 x2 each at a64120/a641bb/a641f6/a64231/a6426c; call-rel32 byte1 0xe8 x1 at a6305d anchor;
   scan-E counts 94 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s326: 89e3b0 x3 NOENTRY + 794ad0 x1 entry i12606 (strict-0-hit, pre326shortform=0; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s326; owner lane (EH/frame + accessor) decides. */
/* s327 window i24517..i24596 @0x140a64901 (32B head is next window's i24597 @0x140a67550;
   window a64901..a67530, last end 0x140a67550; next begin i24597 0x140a67550,
   0B right-boundary range (0 stubs) -- objdump-verified s327). All 80 unw
   0x140bfce08; lengths 32Bx29 + 46Bx25 + 29Bx11 + 38Bx7 + 41Bx7 + 47Bx1.
   cumulative flag-word census over e268..e327 extract2 dumps recounts 33 distinct words (mechanical
   glob; incl. +0x54/+0xe0/+0x158 -- the s326 "mechanical excludes +0x54" sentence is superseded
   by the e327_mech glob recount, see PROGRESS-E s327 item 4(b) RESOLUTION note):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xb4/+0xc8/+0xe0/+0xe8/+0x120/
    +0x128/+0x140/+0x158/+0x1e0}. s327 ADDS +0x44 and +0x78 NEW (a64d4c x32 full 2^0..2^31 mask
   ladder + a64901 x6 ladder masks 0x1..0x20 over lea +0x40 respectively; flag words this window
   {+0x44 x32/+0x78 x6/+0x158 x1/+0x30 x1} -- +0x44/+0x78 new, +0x158/+0x30 in set;
   +0x158 already in the pre-s327 mechanical set per glob (a66165 first s327-window head, not the
   first-ever +0x158 flag head); +0x30 returns s327 x1 after absent s321..s326; +0x2c absent this
   window after s325 x15);
   window-max mask 0x80000000 x1 (a66137 +0x44); crawl-high remains 0x80000000 s318 a55d47 (tied
   s324 x2, s327 x1).
   Window shape: 40 sized-delete via 95c65c (29x 32B disp32 + 11x 29B disp8;
   size census 0x18 x10 dominant,
   0x20 x7, 0x30 x5, 0x40 x4, 0x38 x3,
   0x28/0x90/0x48/0xb0 x2, singletons 0x10/0xc8/0x58 (0xc8 max a67390 mov[f+0x28]; 0x10 min x1 a67008);
   fields +0x20..+0x238) + 40
   flag-gated via 17b520 (39x lea + 1x mov) + 0 vector via 95c928 (zero-vector window -- s326's
   x22 vector return does NOT continue s327; no r8d leg this window).
   2 raw-byte phantoms s327 (lea-disp32 0xe8 x1 each at a64e1b/a6511d;
   scan-E counts 83 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s327: none (0 strict-0-hit gap targets; smallest prior-count
   8af980 pre327shortform=3, previously sighted s45 -- do not mint).
   No SYMBOLS-E rows minted s327; owner lane (EH/frame + accessor) decides. */
/* s328 window i24597..i24676 @0x140a67550 (32B head is next window's i24677 @0x140a68959;
   window a67550..a68914, last end 0x140a68931; next begin i24677 0x140a68959,
   40B right-boundary range (3 stubs) -- objdump-verified s328). All 80 unw
   0x140bfce08; lengths 32Bx57 + 29Bx18 + 38Bx5.
   cumulative flag-word census over e268..e328 extract2 dumps recounts 33 distinct words (mechanical
   glob; incl. +0x54/+0xe0/+0x158 -- the s326 "mechanical excludes +0x54" sentence remains superseded
   by the e327_mech glob recount, see PROGRESS-E s327 item 4(b) RESOLUTION note):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xb0/+0xb4/+0xc8/+0xe0/+0xe8/+0x120/
    +0x128/+0x140/+0x158/+0x1e0}. s328 ADDS no NEW word (+0x20 was already in set, last s326 x4;
   +0x30 was already in set, last s327 x1):
   flag words this window {+0x30 x3/+0x20 x2} -- +0x30 x3 ladder masks 0x1/0x2/0x4 (a67d50/a67e36/a67e68);
   +0x20 x2 ladder masks 0x1/0x2 (a68150/a68176); +0x44/+0x78 absent this window after s327 NEW;
   window-max mask 0x4 x1 (a67e68 +0x30); crawl-high remains 0x80000000 s318 a55d47 (tied
   s324 x2, s327 x1; not tied s328).
   Window shape: 75 sized-delete via 95c65c (57x 32B disp32 + 18x 29B disp8;
   size census 0x38 x13 + 0x28 x13 co-dominant,
   0x18 x12, 0x20 x11, 0x48 x8, 0x90 x7, 0x30 x3, 0x40/0x5e8 x2, singletons 0x50/0x170/0x408/0x4a0 (0x5e8 max a67c60/a67c7d mov[f+0x78]/[f+0xa8]; 0x18 min x12);
   fields +0x20..+0x568) + 5
   flag-gated via 17b520 (5x lea) + 0 vector via 95c928 (zero-vector window -- s327 also zero-vector;
   no r8d leg this window; s326's x22 vector return does not continue).
   5 raw-byte phantoms s328 (mov-disp32 0xe8/disp8-0xe8 x1 each at a67b5c/a67f12 (disp32),
   a67c60/a67c7d (edx imm32 0xe8 byte in 0x5e8), a6835d (call-rel32 byte1 0xe8);
   scan-E counts 86 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s328: none (0 strict-0-hit gap targets; smallest prior-count
   8ce180 pre328shortform=15, previously sighted -- do not mint).
   No SYMBOLS-E rows minted s328; owner lane (EH/frame + accessor) decides. */
/* s329 window i24677..i24756 @0x140a68959 (29B head is next window's i24757 @0x140a69961;
   window a68959..a69920, last end 0x140a6993d; next begin i24757 0x140a69961,
   36B right-boundary range (3 stubs) -- objdump-verified s329). All 80 unw
   0x140bfce08; lengths 32Bx70 + 29Bx6 + 47Bx2 + 44Bx1 + 38Bx1.
   cumulative flag-word census over e268..e329 extract2 dumps recounts 34 distinct words (mechanical
   glob; incl. +0x54/+0xe0/+0x158 -- the s326 "mechanical excludes +0x54" sentence remains superseded
   by the e328_mech glob recount, see PROGRESS-E s328 item 4(b) RESOLUTION note):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc8/+0xe0/+0xe8/+0x120/
    +0x128/+0x140/+0x158/+0x1e0}. s329 ADDS +0xa8 NEW (a68dcc x1 singleton mask 0x1 over lea +0x30;
   flag words this window {+0xe0 x2/+0xa8 x1/+0x40 x1} -- +0xa8 new, +0xe0/+0x40 in set;
   +0xe0 was already in the pre-s329 extract2 set (s287/s294); +0x40 was already in the set (first s268-figure, last s320 x5);
   +0x20/+0x30 absent this window after s328 x2/x3;
   +0x44/+0x78 absent this window after s327 NEW;
   window-max mask 0x2 x1 (a6934f +0xe0); crawl-high remains 0x80000000 s318 a55d47 (tied
   s324 x2, s327 x1; not tied s329).
   Window shape: 76 sized-delete via 95c65c (70x 32B disp32 + 6x 29B disp8;
   size census 0x28 x18 dominant,
   0x18 x16, 0x48 x10, 0x40 x6, 0x10 x5, 0x30/0x58 x4, 0x408 x3, 0x1498/0x4a0/0x20 x2,
   singletons 0x148/0x60/0x68/0x50 (0x1498 max x2 a68aac/a68af8 mov[f+0x1b0] -- second-largest sized immediate pair in the bfce08 sized run after the s293 0x4c20 run-max; 0x10 min x5);
   fields +0x20..+0x1d0) + 4
   flag-gated via 17b520 (4x lea) + 0 vector via 95c928 (zero-vector window -- s328 also zero-vector;
   no r8d leg this window; s326's x22 vector return does not continue).
   2 raw-byte phantoms s329 (call-rel32 byte1 0xe9/0xe8 x1 each at a68959/a6985a;
   scan-E counts 83 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s329: 795130 x1 entry i12613 (strict-0-hit, pre329shortform=0; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s329; owner lane (EH/frame + accessor) decides. */
/* s330 window i24757..i24836 @0x140a69961 (32B head is next window's i24837 @0x140a6ad14;
   window a69961..a6ace8, last end 0x140a6ad08; next begin i24837 0x140a6ad14,
   12B right-boundary range (1 stub) -- objdump-verified s330). All 80 unw
   0x140bfce08; lengths 32Bx44 + 29Bx25 + 44Bx3 + 49Bx3 + 38Bx3 + 41Bx2.
   cumulative flag-word census over e268..e330 extract2 dumps recounts 34 distinct words (mechanical
   glob; incl. +0x54/+0xe0/+0x158 -- the s326 "mechanical excludes +0x54" sentence remains superseded
   by the e328_mech glob recount, see PROGRESS-E s328 item 4(b) RESOLUTION note):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc8/+0xe0/+0xe8/+0x120/
    +0x128/+0x140/+0x158/+0x1e0}. s330 ADDS no NEW word (+0x20/+0x90 were already in set,
   last s328 x2 / s307 NEW):
   flag words this window {+0x20 x5/+0x90 x4} -- +0x20 x5 ladder masks 0x1/0x2/0x4/0x8/0x10 (a6a5a0/a6a5d2/a6a607/a6a62d/a6a662);
   +0x90 x4 ladder masks 0x10/0x20/0x40/0x80 (a69ca3/a69cdb/a69d13/a69d4b); +0xe0/+0xa8/+0x40 absent this window after s329;
   window-max mask 0x80 x1 (a69d4b +0x90); crawl-high remains 0x80000000 s318 a55d47 (tied
   s324 x2, s327 x1; not tied s330).
   Window shape: 69 sized-delete via 95c65c (44x 32B disp32 + 25x 29B disp8;
   size census 0xc8 x24 dominant,
   0x78 x11, 0xa0 x6, 0x98 x5, 0x30/0x28 x4, 0x10/0x80 x3, 0x60 x2, singletons 0x408/0x4a0/0xa8/0x40/0x38/0x88/0xb0 (0x408 max a69a25 mov[f+0x50]; 0x10 min x3);
   fields +0x20..+0x348) + 9
   flag-gated via 17b520 (9x lea) + 2 vector via 95c928 (elem-dtor 8fce0 ret-stub x2 over edx 0x10 r8 0x15;
   run-breaks the s327-s329 zero-vector run; s299's 506-elem leg remains the run max).
   1 raw-byte phantom s330 (mov-disp32 0xe8 byte at a6ab00 (disp 0x1e8);
   scan-E counts 82 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s330: 8af690 x1 i13613, 8af750 x1 i13614, 8b33a0 x2 i13655, 8b33e0 x2 i13656, 8b3600 x2 i13659 (all strict-0-hit, pre330shortform=0; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s330; owner lane (EH/frame + accessor) decides. */
/* s331 window i24837..i24916 @0x140a6ad14 (32B head; window a6ad14..a6ba54,
   last end 0x140a6ba7a; next begin i24917 0x140a6ba7a, 0B right-boundary range
   (0 stubs) -- pefile-verified s331). All 80 unw 0x140bfce08; lengths
   32Bx50 + 29Bx10 + 46Bx11 + 41Bx6 + 38Bx3.
   cumulative flag-word census over e268..e331 extract2 dumps recounts 34 distinct words (mechanical
   glob; incl. +0x54/+0xe0/+0x158 -- the s326 "mechanical excludes +0x54" sentence remains superseded
   by the e328_mech glob recount, see PROGRESS-E s328 item 4(b) RESOLUTION note):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc8/+0xe0/+0xe8/+0x120/
    +0x128/+0x140/+0x158/+0x1e0}. s331 ADDS no NEW word (+0x70/+0x24 were already in set,
   first s275 a017b4 / first s268-figure word):
   flag words this window {+0x70 x18/+0x24 x2} -- +0x70 x18 ladder masks 0x1..0x20000 (a6afb1..a6b4f9);
   +0x24 x2 pair masks 0x1/0x2 (a6ba2e/a6ba54); +0x20/+0x90 absent after their s330 x5/x4 ladders;
   window-max mask 0x20000 x1 (a6b4f9 +0x70); crawl-high remains 0x80000000 s318 a55d47 (tied
   s324 x2, s327 x1; not tied s331).
   Window shape: 60 sized-delete via 95c65c (50x 32B disp32 + 10x 29B disp8;
   size census 0x78 x17 + 0xc8 x17 dominant co-,
   0xa0 x15, 0x18 x6, 0x80 x3, 0x58 x2 (0xc8 max co- x17; 0x18 min x6);
   fields +0x28..+0x348) + 20
   flag-gated via 17b520 (20x lea) + 0 vector via 95c928 (zero-vector window -- s330's x2 return does not continue;
   no r8d leg this window; s299's 506-elem leg remains the run max).
   2 raw-byte phantoms s331 (mov-disp32 0xe8 byte at a6b5d8/a6b741 (disp 0xe8 each);
   scan-E counts 83 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s331: none (0 strict-0-hit; smallest DYN prior-count 1e0530 pre331shortform=598; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s331; owner lane (EH/frame + accessor) decides. */
/* s332 window i24917..i24996 @0x140a6ba7a (38B head; window a6ba7a..a6cf80,
   last end 0x140a6cfa0; next begin i24997 0x140a6cfa0, 0B right-boundary range
   (0 stubs) -- pefile-verified s332). All 80 unw 0x140bfce08; lengths
   32Bx55 + 38Bx9 + 29Bx9 + 46Bx3 + 41Bx2 + 43Bx2.
   cumulative flag-word census over e268..e332 extract2 dumps recounts 34 distinct words (mechanical
   glob; incl. +0x54/+0xe0/+0x158 -- the s326 "mechanical excludes +0x54" sentence remains superseded
   by the e328_mech glob recount, see PROGRESS-E s328 item 4(b) RESOLUTION note):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc8/+0xe0/+0xe8/+0x120/
    +0x128/+0x140/+0x158/+0x1e0}. s332 ADDS no NEW word (+0x50/+0x24/+0x20 were already in set,
   first s282 a10a5c / first s268-figure words):
   flag words this window {+0x50 x12/+0x24 x2/+0x20 x2} -- +0x50 x12 ladder masks 0x1..0x800 (a6c710..a6c9c2);
   +0x24 x2 pair masks 0x4/0x8 (a6ba7a/a6baa0; continues s331 x2 low pair at the boundary);
   +0x20 x2 pair masks 0x1/0x2 (a6ca14/a6ca3a); +0x70 absent after its s331 x18 ladder;
   window-max mask 0x800 x1 (a6c9c2 +0x50); crawl-high remains 0x80000000 s318 a55d47 (tied
   s324 x2, s327 x1; not tied s332).
   Window shape: 64 sized-delete via 95c65c (55x 32B disp32 + 9x 29B disp8;
   size census 0xc8 x15 dominant,
   0xa0 x11, 0x80 x8, 0x60 x6, 0x58 x4, 0xe8 x3, 0x50 x3, 0x98 x2, 0x20 x1, 0x18 x1 (window-min x1),
   0x90 x1, 0xb0 x1, 0x88 x1, 0x78 x1, 0x70 x1, 0x198 x1 (window-max x1), 0xf0 x1, 0x148 x1, 0xf8 x1, 0xb8 x1 (20 distinct sizes);
   fields +0x28..+0x210) + 16
   flag-gated via 17b520 (16x lea) + 0 vector via 95c928 (zero-vector window -- s330's x2 return does not continue;
   no r8d leg this window; s299's 506-elem leg remains the run max).
   5 raw-byte phantoms s332 (disp32 0xe8 at a6c2f0/a6cf80 + imm32 $0xe8 at a6c7bc/a6c828/a6c974;
   scan-E counts 86 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s332: 73a4f0 x1 NOENTRY, 7b9620 x1 i12735 (B-owned
   simulation_render_holder_dtor), 7b9700 x1 i12736, 7b9720 x1 i12737, 7b9750 x1 i12738,
   89e2b0 x1 i13506, 89e0f0 x1 i13504 (all strict-0-hit, pre332shortform=0; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s332; owner lane (EH/frame + accessor) decides. */
/* s333 window i24997..i25076 @0x140a6cfa0 (32B head; window a6cfa0..a6deea,
   last end 0x140a6df0a; next begin i25077 0x140a6df0a, 0B right-boundary range
   (0 stubs) -- pefile-verified s333). All 80 unw 0x140bfce08; lengths
   32Bx78 + 47Bx2.
   cumulative flag-word census over e268..e333 extract2 dumps recounts 35 distinct words (mechanical
   count; prose 32 incl. +0x54/+0xd0 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s333 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc8/+0xd0/+0xe0/+0xe8/+0x120/
    +0x128/+0x140/+0x158/+0x1e0}. s333 ADDS +0xd0 NEW (a6d020/a6d06f x2 pair masks 0x1/0x2 lea +0x730/+0x740; flag words this window {+0xd0 x2} -- +0xd0 new;
   +0x50/+0x24/+0x20/+0x70 absent this window after s331/s332 ladders);
   window-max mask 0x2 x1 (a6d06f +0xd0); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, not s333).
   Window shape: 78 sized-delete via 95c65c (78x 32B disp32;
   size census 0xa8 x25 dominant,
   0x60 x17, 0xa0 x10, 0x88 x5, 0x50 x4, 0x68 x3, 0xc0/0x70 x2,
   singletons 0xb0/0x58/0xc8/0x1b0/0x238/0x140/0xe8/0x108/0x390/0x80 (0x390 max a6d1aa mov[f+0x198]; 0x50 min x4);
   fields +0xd8..+0x3010 (crawl-max sized disp +0x3010 a6deca)) + 2
   flag-gated via 17b520 (2x lea) + 0 vector via 95c928 (no elem-dtor legs s333 -- s330 x2 return does not continue).
   10 raw-byte phantoms s333 (window x9: disp32 0xe8 x1 at a6d12a (disp 0xe8) + imm32 0xe8 x1 at a6d16a (edx 0xe8) + call-rel32 byte1 0xe8 x3 at a6d35a/a6d55a/a6da5a + disp32 byte0 0xe8 x2 at a6d5ba (disp 0x2e8)/a6d8a2 (disp 0x3e8) + call-rel32 byte2 0xe8 x2 at a6ddbe/a6ddde; anchor x1 at a6cf80 disp32 0xe8 (disp 0xe8);
   scan-E counts 91 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s333: none (sole in-window gap target 17b520 x73 pre332shortform=7948, previously sighted; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s333; owner lane (EH/frame + accessor) decides. */
/* s334 window i25077..i25156 @0x140a6df0a (32B head; window a6df0a..a6fa4e,
   last end 0x140a6fa6e; next begin i25157 0x140a6fa7a, 12B right-boundary range
   (1 stub -> 17b520) -- pefile-verified s334). All 80 unw 0x140bfce08; lengths
   32Bx80.
   cumulative flag-word census over e268..e334 extract2 dumps recounts 35 distinct words (mechanical
   count; prose 32 incl. +0x54/+0xd0 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s334 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc8/+0xd0/+0xe0/+0xe8/+0x120/
    +0x128/+0x140/+0x158/+0x1e0}. s334 ADDS 0 NEW (0 flag heads this window -- all-sized window;
   flag words this window {} -- 0 NEW s334, mechanical count holds at 35 from s333;
   +0xd0/+0x50/+0x24/+0x20/+0x70 absent this window after s331/s332/s333 ladders);
   window-max mask n/a x0 (0 flag heads); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, not s334).
   Window shape: 80 sized-delete via 95c65c (80x 32B disp32;
   size census 0xa0 x26 dominant,
   0x60 x21, 0x68 x16, 0x90 x9, 0x88 x7,
   0x50 x1 singleton (0x50 min a6e16e mov[f+0x630]; 0xa0 max x26);
   fields +0x158..+0xfb8 (+0xfb8 window-max a6fa4e edx=0xa0; crawl-max sized disp +0x3010 s333 a6deca)) + 0
   flag-gated via 17b520 (0x lea / 0x mov) + 0 vector via 95c928 (no elem-dtor legs s334 -- s330 x2 return does not continue; s331/s332/s333/s334 x0).
   1 raw-byte phantom s334 (window x1: call-rel32 byte1 0xe8 x1 at a6e35a;
   anchor x0 at a6deea (no phantom s334);
   scan-E counts 82 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s334: none (sole in-window gap target 17b520 x330 pre332shortform=7982, previously sighted; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s334; owner lane (EH/frame + accessor) decides. */
/* s335 window i25157..i25236 @0x140a6fa7a (32B head; window a6fa7a..a71a44,
   last end 0x140a71a64; next begin i25237 0x140a71a80, 28B right-boundary range
   (2 stubs -> 89d180/89dfb0) -- pefile-verified s335). All 80 unw 0x140bfce08; lengths
   32Bx40 + 38Bx10 + 29Bx9 + 45Bx5 + 43Bx5 + 47Bx5 + 44Bx2 + 49Bx2 + 52Bx2.
   cumulative flag-word census over e268..e335 extract2 dumps recounts 36 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s335 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc8/+0xd0/+0xe0/+0xe8/+0x120/
    +0x128/+0x140/+0x150/+0x158/+0x1e0}. s335 ADDS +0x150 NEW (a703b0/a7066b/a706ba x3 ladder masks 0x1/0x2/0x4 lea +0x118/+0x128/+0x128; flag words this window {+0x70 x5/+0x90 x5/+0x20 x6/+0x30 x4/+0x150 x3} -- +0x150 new;
   +0xd0/+0x50/+0x24 absent this window after s332/s333 ladders);
   window-max mask 0x1000000 x1 (a6fe09 +0x70); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, not s335).
   Window shape: 49 sized-delete via 95c65c (40x 32B disp32 + 9x 29B disp8;
   size census 0x18 x10 dominant,
   0x10 x6, 0x20 x6, 0x30 x4, 0x98 x3,
   pairs 0x60/0x78/0xc8/0xe0/0x48 x2, singletons 0x38/0x40/0x68/0xb0/0x70/0xc/0x140/0x58/0xa8/0x90 (0x140 max a713f0 mov[f+0xe8]; 0xc min x1 a71100 mov[f+0x30]);
   fields +0x30..+0x3038 (crawl-max sized disp +0x3038 a6faf2 edx=0x98, supersedes +0x3010 s333 a6deca)) + 23
   flag-gated via 17b520 (23x lea / 0x mov) + 8 vector via 95c928 (17b520 x5 r8 2/5/2/3/5 edx 0x10 lea-form / 8fce0 x1 r8 0x15 edx 0x10 mov[f+0x40]+0x190 / 1f5330 x2 r8 0x140+0x3c edx 0x48 mov[f+0xd0]+0x470/+0x5f48 -- vector RETURN s335 after s331/s332/s333/s334 x0; no 288f80/2ed370 legs s335).
   6 raw-byte phantoms s335 (window x6: disp32-byte0 0xe8 x6 at a6fb32 (disp 0xfe8)/a70a54 (lea disp 0xe8)/a70ad3 (lea disp 0xe8)/a70b1a (mov disp 0xe8)/a713f0 (mov disp 0xe8)/a71463 (mov disp 0xe8);
   anchor x0 at a6fa4e (no phantom s335);
   scan-E counts 87 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s335: 195e00 x2 NOENTRY, 89d630 x2 i13481, 1d7c90 x1 i4306, 7cb5e0 x1 i12852 (I/A-owned), 7cb650 x1 i12853 (A-owned), 7cb6b0 x1 i12854 (A-owned), 89de80 x1 i13499 (I/A-owned), 89dd90 x1 i13497 (I/A-owned) (all strict-0-hit, pre334shortform=0; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s335; owner lane (EH/frame + accessor) decides. */
/* s336 window i25237..i25316 @0x140a71a80 (32B head; window a71a80..a73784,
   last end 0x140a737b2; next begin i25317 0x140a737be, 12B right-boundary range
   (1 stub -> 17b520) -- pefile-verified s336). All 80 unw 0x140bfce08; lengths
   29Bx32 + 46Bx16 + 38Bx10 + 43Bx9 + 32Bx8 + 41Bx3 + 44Bx2.
   cumulative flag-word census over e268..e336 extract2 dumps recounts 36 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s336 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc8/+0xd0/+0xe0/+0xe8/+0x120/
    +0x128/+0x140/+0x150/+0x158/+0x1e0}. s336 ADDS none (0 NEW words; flag words this window {+0x30 x30 extract2 (x23 via 17b520 + x7 via 8dcbf0)/+0x68 x7/+0xe8 x1/+0xa0 x1/+0x20 x1} -- +0x30 0x80000000 tie a72105 (lea +0xf0 -> 17b520; ties crawl-high s318 a55d47, still 0x80000000, does not exceed);
   +0x150/+0x70/+0x90 absent this window after s335 ladders);
   window-max mask 0x80000000 x1 (a72105 +0x30); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1).
   Window shape: 40 sized-delete via 95c65c (8x 32B disp32 + 32x 29B disp8;
   size census 0x60 x9 dominant,
   0x90 x5, 0x88 x5, 0x48/0xa8/0xa0 x4, 0x30/0x58/0x408 x2, singletons 0x78/0xe0/0x50 (0x408 max a72b80/a72bb8 mov[f+0x598]; 0x30 min x2 a71a80 mov[f+0xf8] + a72488 mov[f+0xc0]);
   fields +0x58..+0x610 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s336)) + 40
   flag-gated (33x via 17b520 (33 lea / 0 mov) + 7x via 8dcbf0 (+0x30 masks 0x800..0x20000, 7 lea / 0 mov) -- 8dcbf0 HEAD legs return s336 after gap-only s335) + 0 vector via 95c928 (absent s336; s335 x8 return does not continue; no 288f80/2ed370 legs s336).
   5 raw-byte phantoms s336 (window x5 across 4 heads: a72133 x2 (mov/andl disp32-byte0 0xe8 @a7213e/@a7214b) + a72f5d x1 (call-rel32 byte0 0xe8 @a72f70) + a7371a x1 (lea disp32-byte0 0xe8 @a73739) + a73784 x1 (lea disp32-byte0 0xe8 @a737a3);
   anchor x0 at a71a44 (no phantom s336);
   scan-E counts 86 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s336: 814780 x4 i13047, 8f47b0 x3 i15417 (I/A-owned), 71cc40 x1 i12027, 814750 x1 i13046, 8147b0 x1 i13048 (all strict-0-hit, pre335shortform=0; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s336; owner lane (EH/frame + accessor) decides. */

/* s337 window i25317..i25396 @0x140a737be (46B head; window a737be..a74674,
   last end 0x140a74691; next begin i25397 0x140a74691, 0B right-boundary range
   (tail end == next begin, no stub) -- pefile-verified s337). All 80 unw 0x140bfce08; lengths
   29Bx38 + 32Bx18 + 46Bx14 + 38Bx5 + 47Bx3 + 41Bx2.
   cumulative flag-word census over e268..e337 extract2 dumps recounts 36 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s337 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc8/+0xd0/+0xe0/+0xe8/+0x120/
    +0x128/+0x140/+0x150/+0x158/+0x1e0}. s337 ADDS none (0 NEW words; flag words this window {+0x68 x16/+0x30 x4/+0x80 x3/+0x60 x1} -- +0x68 0x80000000 tie a73ad4 (lea +0x188 -> 17b520; ties crawl-high s318 a55d47, still 0x80000000, does not exceed);
   +0xe8/+0xa0/+0x20 absent this window after s336 singletons; +0x80 RETURN after absent s318..s336 (last s317); +0x60 RETURN after absent s332..s336 (last s331));
   window-max mask 0x80000000 x1 (a73ad4 +0x68); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1, s337 x1).
   Window shape: 56 sized-delete via 95c65c (38x 29B disp8 + 18x 32B disp32;
   size census 0xc8 x54 dominant,
   singletons 0xe8/0x1a8 (0x1a8 max a73cc0 mov[f+0x80]; 0xe8 min x1 a73c2b mov[f+0x58]);
   fields +0x40..+0x90 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s337)) + 24
   flag-gated (24x via 17b520 (24 lea / 0 mov) -- 8dcbf0 head legs ABSENT s337 after the s336 x7 return) + 0 vector via 95c928 (absent s337 and s336 -- second consecutive zero-vector window; no 288f80/2ed370 head legs s337; 8fce0 carries x1 GAP leg only (a73fd8)).
   3 raw-byte phantoms s337 (window x2: a73c2b (mov imm32 byte0 0xe8 @a73c35) + a7425c (call-rel32 byte0 0xe9 @a7426f) + anchor x1 at a73784 (lea disp32 byte0 0xe8 @a737a3, the s336 tail phantom re-verified s337);
   scan-E counts 84 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s337: none (0 strict-0-hit gap targets s337; smallest DYN prior-count 6d14e0 pre336shortform=9 -- previously sighted; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s337; owner lane (EH/frame + accessor) decides. */

/* s338 window i25397..i25476 @0x140a74691 (29B head; window a74691..a78ec0,
   last end 0x140a78ee0; next begin i25477 0x140a78eec, 12B right-boundary range
   (1 stub -> 17b520) -- pefile-verified s338). All 80 unw 0x140bfce08; lengths
   32Bx27 + 43Bx12 + 46Bx10 + 38Bx7 + 29Bx6 + 41Bx6 + 44Bx4 + 47Bx2 + 49Bx2 + 52Bx2 + 61Bx1 + 45Bx1.
   cumulative flag-word census over e268..e338 extract2 dumps recounts 38 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s338 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc0/+0xc8/+0xd0/+0xe0/+0xe8/+0x118/+0x120/
    +0x128/+0x140/+0x150/+0x158/+0x1e0}. s338 ADDS 2 (2 NEW words; flag words this window {+0x20 x22/+0x40 x9/+0xa8 x4/+0x60 x3/+0x118 x2 NEW/+0xc0 x1 NEW/+0x28 x1} -- +0xc0 singleton mask 0x2 a74e20 lea +0x98 (NEW s338, between +0xb4 and +0xc8);
   +0x118 pair masks 0x1/0x2 a763f5/a7642d lea +0x48/+0x38 (NEW s338, between +0xe8 and +0x120);
   window-max mask 0x40000000 x1 (a7638e +0x20); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1, s337 x1; not tied s338).
   +0x68/+0x80/+0x30 absent this window after s337 ladders; +0x20 RETURN after absent s337; +0x40/+0xa8 RETURN after absent s337 (last s329); +0x28 RETURN after absent s325..s337 (last s324)).
   Window shape: 33 sized-delete via 95c65c (6x 29B disp8 + 27x 32B disp32;
   size census 0xc8 x20 dominant,
   0x48 x2/0x18 x2 + singletons 0xee0/0xe0/0x68/0xa8/0xa0/0x408/0x80/0x168/0x40 (0xee0 max a74790 mov[f+0x1b0]; 0x18 min x2 a7595c/a7598c);
   fields +0x40..+0xdd0 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s338)) + 42
   flag-gated (42x via 17b520 (42 lea / 0 mov) -- 8dcbf0 head legs ABSENT s338 after the s336 x7 return; x25 gap legs s338) + 5 vector via 95c928 (RETURN s338 after the s336+s337 zero run; 4 families: 1f5330 x2 (a76b58 r8 0x140=320 / a76bce r8 0x3c=60) + 8d4a80 x1 (a76ffb r8 0x4c=76) + 288f80 x1 (a7706b r8 0x1fa=506, TIES the s299 a3b730 crawl-max) + 2c65d0 x1 (a770d1 r8 0x4); no 8fce0/2ed370 head legs s338; 8fce0 x0 gap legs s338).
   2 raw-byte phantoms s338 (window x2: a7617f (lea disp32 byte0 0xe8 @a7619e) + a761e9 (lea disp32 byte0 0xe8 @a76208) + anchor x0 at a74674;
   scan-E counts 83 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s338: 4 strict-0-hit (89d790 x2 i13483, 89d890 x1 i13487, 831be0 x1 i13124, 831c70 x1 i13125 -- all pre337shortform=0 per DYN; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s338; owner lane (EH/frame + accessor) decides. */

/* s339 window i25477..i25556 @0x140a78eec (38B head; window a78eec..a7a942,
   last end 0x140a7a973; next begin i25557 0x140a7a9bf, 76B right-boundary range
   (4 stubs -> 2bc8a0/5f48c0/8d4a80/17b520) -- pefile-verified s339). All 80 unw 0x140bfce08; lengths
   38Bx33 + 49Bx9 + 41Bx9 + 43Bx8 + 32Bx7 + 44Bx4 + 46Bx4 + 29Bx3 + 52Bx2 + 47Bx1.
   cumulative flag-word census over e268..e339 extract2 dumps recounts 39 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s339 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/
    +0x60/+0x64/+0x68/+0x70/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc0/+0xc8/+0xd0/+0xd4/+0xe0/+0xe8/+0x118/+0x120/
    +0x128/+0x140/+0x150/+0x158/+0x1e0}. s339 ADDS 1 (1 NEW word; flag words this window {+0x30 x37/+0x20 x12/+0x80 x9/+0xd0 x3/+0x70 x3/+0x48 x2/+0xd4 x2 NEW} -- +0xd4 pair masks 0x1/0x2 a7933b/a793a3 lea +0x70/+0x98 (NEW s339, between +0xd0 and +0xe0);
   window-max mask 0x80000000 x1 (a7940e +0x80, TIES crawl-high); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1, s337 x1, s339 x1; not tied s338).
   +0x40/+0xa8/+0x60/+0x28/+0xc0/+0x118 absent this window after s338 ladders; +0x30 RETURN after absent s338 (last s337 x4 tail); +0x80 RETURN after absent s338 (last s337 x3); +0xd0 RETURN after absent s334..s338 (last s333 x2 pair); +0x70 RETURN after absent s336..s338 (last s335 x5)).
   Window shape: 10 sized-delete via 95c65c (3x 29B disp8 + 7x 32B disp32;
   size census 0x48 x3/0x408 x3 dominant,
   0x4a0 x2/0x178 x2 (0x4a0 max a79648/a796f8 mov[f+0x88]/[f+0xc8]; 0x48 min x3 a7945a/a7a070/a7a220);
   fields +0x50..+0x100 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s339)) + 68
   flag-gated (68x via 17b520 (68 lea / 0 mov) -- 8dcbf0 head legs ABSENT s339 after the s336 x7 return; x10 gap legs s339) + 2 vector via 95c928 (CONTINUES s339 after the s338 x5 return; 2 families: 8d4a80 x1 (a7a6cb r8 0x4c=76) + 2c65d0 x1 (a7a942 r8 0x4); no 8fce0/2ed370/288f80/1f5330 head legs s339; 8fce0 x0 gap legs s339).
   3 raw-byte phantoms s339 (window x3: a79c56 (lea disp32 byte0 0xe8 @a79c75) + a79e7d (lea disp32 byte0 0xe8 @a79e9c) + a79f18 (call-rel32 byte1 0xe8 @a79f34) + anchor x0 at a78ec0;
   scan-E counts 84 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s339: none (0 strict-0-hit gap targets s339; smallest DYN prior-count 8b40e0 pre338shortform=2 -- previously sighted; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s339; owner lane (EH/frame + accessor) decides. */

/* s340 window i25557..i25636 @0x140a7a9bf (42B head; window a7a9bf..a7c3e8,
   last end 0x140a7c417; next begin i25637 0x140a7c42f, 24B right-boundary range
   (2 stubs -> 17b520 x2) -- pefile-verified s340). All 80 unw 0x140bfce08; lengths
   38Bx35 + 43Bx18 + 32Bx12 + 29Bx5 + 46Bx5 + 41Bx3 + 42Bx1 + 47Bx1.
   cumulative flag-word census over e268..e340 extract2 dumps recounts 41 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s340 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/+0x58/+0x60/+0x64/+0x68/+0x70/+0x74/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc0/+0xc8/+0xd0/+0xd4/+0xe0/+0xe8/+0x118/+0x120/+0x128/+0x140/+0x150/+0x158/+0x1e0}. s340 ADDS 2 (2 NEW words; flag words this window {+0x20 x37/+0x70 x10/+0x74 x8 NEW/+0x58 x3 NEW/+0x60 x2 RETURN/+0x50 x1 RETURN/+0xa8 x1 RETURN} -- +0x74 ladder masks 0x1..0x80 a7b4ea..a7b5fd lea +0x320/+0x60/+0x50/+0x40/+0x138/+0x78/+0x128/+0xb8 (NEW s340, next to +0x70);
   +0x58 ladder masks 0x1000000/0x4000000/0x8000000 a7beac/a7bf13/a7bf3e lea +0x68/+0x68/+0x98 (NEW s340, between +0x54 and +0x60);
   window-max mask 0x8000000 x2 (a7b8a9 +0x70 + a7bf3e +0x58); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1, s337 x1, s339 x1; not tied s338, not tied s340).
   +0x30/+0x80/+0xd0/+0x48/+0xd4 absent this window after s339 ladders; +0x60 RETURN after absent s339 (last s338 x3 tail); +0x50 RETURN after absent s333..s339 (last s332 x12 ladder); +0xa8 RETURN after absent s339 (last s338 x4)).
   Window shape: 17 sized-delete via 95c65c (5x 29B disp8 + 12x 32B disp32;
   size census 0x38 x3/0xc8 x3/0xa0 x3 dominant,
   0x20 x2/0x48 x2 + singletons 0x280/0x198/0x18/0x128 (0x280 max a7aa80 mov[f+0x160]; 0x18 min x1 a7ab00 mov[f+0x20]; exact twin (0x20,+0x20) x2 a7ab29/a7ab62);
   fields +0x20..+0x178 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s340)) + 62
   flag-gated (62x via 17b520 (62 lea / 0 mov) -- 8dcbf0 head legs ABSENT s340 after the s336 x7 return; x16 gap legs s340) + 1 vector via 95c928 (CONTINUES s340 after the s339 x2; 1 family: 288f80 x1 (a7a9bf r8 0x1fa=506 over mov[f+0x38], TIES the s299 a3b730 + s338 a7706b 506-elem crawl-max x3); no 8fce0/2ed370/8d4a80/2c65d0 head legs s340; 8fce0 x0 gap legs s340).
   2 raw-byte phantoms s340 (window x2: a7ad18 (call-rel32 byte1 0xe8 @a7ad34) + a7bf13 (call-rel32 byte1 0xe8 @a7bf34) + anchor x0 at a7a942;
   scan-E counts 83 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s340: 1 strict-0-hit (211060 x2 NOENTRY, pre339shortform=0 -- record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s340; owner lane (EH/frame + accessor) decides. */
/* s341 window i25637..i25716 @0x140a7c42f (47B head; window a7c42f..a7df13,
   last end 0x140a7df30; next begin i25717 0x140a7df30, 0B right-boundary range
   (0 stubs) -- pefile-verified s341). All 80 unw 0x140bfce08; lengths
   46Bx31 + 41Bx16 + 32Bx15 + 29Bx7 + 38Bx6 + 47Bx3 + 43Bx2.
   cumulative flag-word census over e268..e341 extract2 dumps recounts 41 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s341 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/+0x58/+0x60/+0x64/+0x68/+0x70/+0x74/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc0/+0xc8/+0xd0/+0xd4/+0xe0/+0xe8/+0x118/+0x120/+0x128/+0x140/+0x150/+0x158/+0x1e0}. s341 ADDS 0 (0 NEW words; flag words this window {+0x40 x27 split 20 via17b520 + 7 via8dcbf0 (RETURN after absent s340; TIES crawl-high 0x80000000 at a7cd6b via8dcbf0 -- FIRST crawl-high tie via 8dcbf0) / +0x30 x13 via17b520 (RETURN after absent s340) / +0x70 x6 split 3 via8dcbf0 + 3 via17b520 / +0x20 x7 split 4 via17b520 + 3 via8dcbf0 / +0xa8 x3 via17b520 / +0x68 x2 via17b520 (RETURN after absent s338..s340)} -- +0x40 mega-ladder masks 0x4/0x8/0x10/0x40/0x80/0x100/0x200 via17b520 + 0x400/0x800/0x1000/0x2000/0x4000 via8dcbf0 + 0x8000..0x20000000 via17b520 + 0x40000000/0x80000000 via8dcbf0 a7c4ed..a7cd6b;
   window-max mask 0x80000000 x1 (a7cd6b +0x40 via8dcbf0, TIES crawl-high); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1, s337 x1, s339 x1, s341 x1 via8dcbf0-first; not tied s338, not tied s340).
   +0x74/+0x58/+0x60/+0x50 absent this window after s340 ladders (NEW words s340 first seen then); +0x40 RETURN after absent s340 (last s338 x9 via17b520); +0x30 RETURN after absent s340 (last s339 x37); +0x68 RETURN after absent s338..s340 (last s337 x16)).
   Window shape: 22 sized-delete via 95c65c (7x 29B disp8 + 15x 32B disp32;
   size census 0xc8 x12 dominant,
   0x48 x2/0x18 x2/0x60 x2 + singletons 0x40/0x88/0x128/0x3f00 (0x3f00 max a7df13 mov[f+0x50] -- second-largest sized edx in the crawl, below only the 0x4c20 s293 run-max; 0x18 min x2 a7d365 mov[f+0x2e8] / a7d3d7 mov[f+0x2f0]; exact twins (0x48,+0x78) x2 a7c991/a7d070 + (0xc8,+0x80) x2 a7d785/a7d9f6 + (0xc8,+0x90) x2 a7d7b1/a7d9ca);
   fields +0x50..+0x2f0 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s341)) + 58
   flag-gated (45x via 17b520 + 13x via 8dcbf0 (13+13 lea / 0 mov) -- 8dcbf0 head legs RETURN s341 after x0 head legs s337..s340 (the s336 x7 head return resumes s341 at x13); x13 gap legs s341) + 0 vector via 95c928 (ABSENT s341 after the s340 x1; 0 families over 0 heads; no 288f80/8fce0/2ed370 head legs s341; 8fce0 x0 gap legs s341).
   8 raw-byte phantoms s341 (window x8: a7cb2e (call-rel32 byte2 0xe9 @a7cb50) + a7cb7d (byte2 0xe9 @a7cba2) + a7cbcf (byte2 0xe9 @a7cbf4) + a7cbfd (byte2 0xe8 @a7cc22) + a7cc37 (byte2 0xe8 @a7cc5c) + a7d168 (lea disp32 byte0 0xe8 @a7d182) + a7d365 (mov disp32 byte0 0xe8 @a7d376) + a7d75c (call-rel32 byte1 0xe9 @a7d76f) + anchor x0 at a7c3e8;
   scan-E counts 89 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s341: none (0 strict-0-hit gap targets s341; smallest DYN prior-count 1b1410 pre340shortform=18 -- previously sighted; record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s341; owner lane (EH/frame + accessor) decides. */
/* s342 window i25717..i25796 @0x140a7df30 (29B head; window a7df30..a7f918,
   last end 0x140a7f938; next begin i25797 0x140a7f938, 0B right-boundary range
   (0 stubs) -- pefile-verified s342). All 80 unw 0x140bfce08; lengths
   32Bx50 + 38Bx8 + 43Bx8 + 29Bx7 + 47Bx4 + 41Bx2 + 46Bx1.
   cumulative flag-word census over e268..e342 extract2 dumps recounts 41 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s342 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/+0x58/+0x60/+0x64/+0x68/+0x70/+0x74/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc0/+0xc8/+0xd0/+0xd4/+0xe0/+0xe8/+0x118/+0x120/+0x128/+0x140/+0x150/+0x158/+0x1e0}. s342 ADDS 0 (0 NEW words; flag words this window {+0x30 x16 via17b520 CONTINUATION (low ladder masks 0x1..0x8000) / +0x150 x4 via17b520 RETURN (masks 0x1/0x2/0x4/0x8) / +0x34 x2 via17b520 RETURN (masks 0x1/0x2) / +0x68 x1 via17b520 (mask 0x1)} -- +0x30 ladder masks 0x1/0x8/0x10/0x20/0x2/0x40/0x80/0x100/0x200/0x4/0x400/0x800/0x1000/0x2000/0x4000/0x8000 a7e44c..a7e88a;
   window-max mask 0x8000 x1 (a7e88a +0x30, does NOT tie crawl-high); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1, s337 x1, s339 x1, s341 x1 via8dcbf0-first; not tied s338, not tied s340, not tied s342).
   +0x40/+0x70/+0x20/+0xa8 absent this window after s341 ladders; +0x150 RETURN after absent s336..s341 (last s335 x3); +0x34 RETURN after absent s341; +0x30 CONTINUES after x13 s341).
   Window shape: 57 sized-delete via 95c65c (7x 29B disp8 + 50x 32B disp32;
   size census 0x18 x12 dominant,
   0x58 x11/0x28 x7/0x30 x6/0x20 x3/0x68 x3/0x90 x2/0x40 x2/0x60 x2 + singletons 0x9cf8/0x938/0x500/0xc0/0x10/0x70/0x48/0x88/0xb0 (0x9cf8 max=NEW RUN-MAX a7df30 mov[f+0x50] -- supersedes the 0x4c20 s293 former run-max; 0x10 min x1 a7eb2a mov[f+0x198]; exact groups (0x18,+0x2c8) x5 a7edeb/a7ee6f/a7eef3/a7ef77/a7f07f + (0x18,+0x2d8) x2 + (0x20,+0x2c8) x2 + (0x28,+0x2c8) x2 + (0x28,+0x2d8) x3 + (0x90,+0x50) x2);
   fields +0x50..+0x1150 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s342)) + 23
   flag-gated (23x via 17b520 + 0x via 8dcbf0 (23 lea / 0 mov) -- 8dcbf0 head legs ABSENT s342 after the s341 x13 return; x2 gap legs s342) + 0 vector via 95c928 (ABSENT s342 after the s341 x0; 0 families over 0 heads; no 288f80/8fce0/2ed370 head legs s342; 8fce0 x5 gap legs s342 RETURN).
   1 raw-byte phantom s342 (window x1: a7f8cc (mov disp32 byte0 0xe8 @a7f8dd) + anchor x0 at a7df13;
   scan-E counts 82 raw hits for 81 heads (80 window + anchor))
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s342: none (0 strict-0-hit gap targets s342; smallest DYN prior-count 5f2e70 pre341shortform=4 -- previously sighted (G-owned strict row); record only, owner lane decides, do not mint).
   No SYMBOLS-E rows minted s342; owner lane (EH/frame + accessor) decides. */
/* s343 window i25797..i25876 @0x140a7f938 (32B head; window a7f938..a83b57,
   last end 0x140a83b74; next begin i25877 0x140a83b80, 12B right-boundary range
   (1 stub) -- pefile-verified s343). All 80 unw 0x140bfce08; lengths
   29Bx50 + 38Bx15 + 32Bx10 + 49Bx4 + 41Bx1.
   cumulative flag-word census over e268..e343 extract2 dumps recounts 41 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s343 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/+0x58/+0x60/+0x64/+0x68/+0x70/+0x74/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc0/+0xc8/+0xd0/+0xd4/+0xe0/+0xe8/+0x118/+0x120/+0x128/+0x140/+0x150/+0x158/+0x1e0}. s343 ADDS 0 (0 NEW words; flag words this window {+0x50 x7 via17b520 RETURN split two sub-ladders (masks 0x4/0x8/0x10/0x1 + 0x1/0x4/0x8) / +0x20 x7 via17b520 RETURN (masks 0x1/0x2/0x4/0x8/0x10/0x20/0x40) / +0x40 x2 via17b520 RETURN (masks 0x1/0x2)} -- +0x50 sub-ladders a7fc78..a7fcf9 + a808ec..a80974;
   window-max mask 0x40 x1 (a7ffd0 +0x20, does NOT tie crawl-high); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1, s337 x1, s339 x1, s341 x1 via8dcbf0-first; not tied s338, not tied s340, not tied s342, not tied s343).
   +0x30/+0x150/+0x34/+0x68 absent this window after s342 ladders; +0x50/+0x20/+0x40 RETURN after absent s342 (last s340 x1 / s341 x7 / s341 x27).
   Window shape: 60 sized-delete via 95c65c (50x 29B disp8 + 10x 32B disp32;
   size census 0xa8 x14 dominant,
   0xa0 x10/0x60 x5/0x20 x4/0x50 x4/0x88 x4/0x18 x3 + x2s 0xb0/0x1498/0x48/0x28/0x90/0x130 + singletons 0x148/0x30/0x38/0x10 (0x1498 window-max x2 a7fa64/a7fa84 -- does NOT update the 0x9cf8 s342 RUN-MAX; s343 second-largest; 0x10 min x1 a7feb0 mov[f+0x130]; exact groups (0xa8,+0x48) x14 a8024f..a80739 (largest exact group in the s255..s343 crawl) + (0xa0,+0x48) x10 a801ab..a80531 + (0x18,+0x28) x3 + (0x60,+0x48) x3 + (0x88,+0x48) x3 + (0x20,+0x28) x2 + (0x28,+0x28) x2 + (0x48,+0x28) x2 + (0x50,+0x48) x2);
   fields +0x28..+0xc00 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s343)) + 16
   flag-gated (16x via 17b520 + 0x via 8dcbf0 (16 lea / 0 mov) -- 8dcbf0 head legs ABSENT s343 after the s341 x13 return; x0 gap legs s343) + 4 vector via 95c928 (RETURN s343 after x0 s341 + x0 s342; 2 families (327a40-J x3 / 8d4a80-NOENTRY x1) over 4 heads; max r8 0x9b a837bb; no 288f80/8fce0/2ed370 head legs s343; 8fce0 x2 gap legs s343).
   0 raw-byte phantoms s343 (window x0 + anchor x0 at a7f918;
   scan-E counts 81 raw hits for 81 heads (80 window + anchor); e343_mech-verified raw==real for every head)
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s343: none strict-new (0 strict-0-hit gap targets s343; 2 E-silent targets 89d220 (i13472, pre343shortform=0, no strict SYMBOLS row in any lane file s343 -- record only, owner lane (J) decides, do not mint) + 884610 (i13319, pre343shortform=0, J-owned strict row surface130_clear_subobjects -- previously sighted by J/H/B; record only, owner lane decides, do not mint); smallest DYN prior-count otherwise 1b1410 pre343shortform=26 -- previously sighted; record only, owner lane decides, do not mint).
   NEW CRAWL-MAX gap s343: a80a74 11390B (921 stubs) supersedes the s318 a5617d 8771B max -- run-max UPDATED s343 (do not cite 8771B as crawl-max forward).
   No SYMBOLS-E rows minted s343; owner lane (EH/frame + accessor) decides. */
/* s344 window i25877..i25956 @0x140a83b80 (29B head; window a83b80..a84af3,
   last end 0x140a84b10; next begin i25957 0x140a84b1c, 12B right-boundary range
   (1 stub) -- pefile-verified s344). All 80 unw 0x140bfce08; lengths 29Bx80.
   cumulative flag-word census over e268..e344 extract2 dumps recounts 41 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s344 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/+0x58/+0x60/+0x64/+0x68/+0x70/+0x74/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc0/+0xc8/+0xd0/+0xd4/+0xe0/+0xe8/+0x118/+0x120/+0x128/+0x140/+0x150/+0x158/+0x1e0}. s344 ADDS 0 (0 NEW words; flag words this window {} -- 0 flag heads s344 (0 via17b520 + 0 via8dcbf0); e344_extract2_out.txt Counter() empty);
   window-max mask n/a (0 flag heads, does NOT tie crawl-high); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1, s337 x1, s339 x1, s341 x1 via8dcbf0-first; not tied s338, not tied s340, not tied s342, not tied s343, not tied s344).
   +0x50/+0x20/+0x40 absent this window after s343 RETURN ladders; +0x30/+0x150/+0x34/+0x68 absent this window after s342 ladders.
   Window shape: 80 sized-delete via 95c65c (80x 29B disp8;
   size census 0xa0 x35 dominant,
   0xa8 x14/0x60 x10/0x88 x10/0x90 x8/0x50 x3 (0xa8 window-max x14 over mov[f+0x30] x2 + mov[f+0x40] x11 + mov[f+0x50] x1 -- does NOT update the 0x9cf8 s342 RUN-MAX; 0x50 min x3 a84306/a84380/a8494b; exact groups (0xa0,+0x30) x34 a83b80..a842b9 (largest exact group in the s255..s344 crawl, supersedes the s343 (0xa8,+0x48) x14) + (0xa8,+0x40) x11 a8445b..a84a78 + (0x88,+0x40) x7 + (0x90,+0x40) x7 + (0x60,+0x40) x5 + (0x60,+0x30) x4 + (0x88,+0x30) x3 + (0xa8,+0x30) x2 + singletons (0x90,+0x30) a83d38/(0x50,+0x30) a84306/(0x50,+0x38) a84380/(0xa8,+0x50) a84432/(0x60,+0x50) a84560/(0xa0,+0x40) a84922/(0x50,+0x40) a8494b);
   fields +0x30..+0x50 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s344)) + 0
   flag-gated (0x via 17b520 + 0x via 8dcbf0 -- 8dcbf0 head legs ABSENT s344 after the s341 x13 return; x0 gap legs s344) + 0 vector via 95c928 (ABSENT s344 after x4 s343 RETURN; 0 families over 0 heads; no 288f80/8fce0/2ed370/327a40/8d4a80 head legs s344; 8fce0 x0 gap legs s344).
   1 raw-byte phantom s344 (window x1: a83c5c (call rel32 byte0 0xe9 @a83c6f) + anchor x0 at a83b57;
   scan-E counts 82 raw hits for 81 heads (80 window + anchor); e344_mech-verified raw==2 vs real==1 for a83c5c only)
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s344: none strict-new (0 strict-0-hit gap targets s344; 0 E-silent targets s344; smallest DYN prior-count 1d2510 pre344shortform=85 -- previously sighted (C-owned mm_dev_ui_element::dtor strict row); record only, owner lane decides, do not mint).
   Largest gap this window 68B (10 tied 68B gaps, each x5 (89d180 x2 + 1d22e0 x1 + 89d0e0 x1 + 1d2510 x1)) -- NOT the crawl-max; the s343 a80a74 11390B max stands (run-max UNCHANGED s344).
   No SYMBOLS-E rows minted s344; owner lane (EH/frame + accessor) decides. */
/* s345 window i25957..i26036 @0x140a84b1c (29B head; window a84b1c..a85f40,
   last end 0x140a85f60; next begin i26037 0x140a85f60, 0B right-boundary range
   (0 stubs) -- pefile-verified s345). All 80 unw 0x140bfce08; lengths
   32Bx43 + 29Bx11 + 52Bx11 + 47Bx6 + 38Bx4 + 45Bx2 + 43Bx2 + 44Bx1.
   cumulative flag-word census over e268..e345 extract2 dumps recounts 41 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s345 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/+0x58/+0x60/+0x64/+0x68/+0x70/+0x74/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc0/+0xc8/+0xd0/+0xd4/+0xe0/+0xe8/+0x118/+0x120/+0x128/+0x140/+0x150/+0x158/+0x1e0}. s345 ADDS 0 (0 NEW words; flag words this window {+0x80 x17 RETURN (masks 0x1/0x4/0x8/0x10/0x40/0x100/0x200/0x400/0x800/0x1000/0x2000/0x4000/0x8000/0x10000/0x20000/0x40000 a84e3c..a8589f lea +0xe0/+0x100/+0x208/+0x218/+0x1f8/+0x150/+0x278/+0x228/+0xf0/+0xd0/+0x110/+0x238/+0x160/+0x120/+0x140/+0x130 via17b520 + tail mask 0x1 a85bbc lea +0x60) / +0x40 x6 RETURN (masks 0x1/0x4/0x10/0x40/0x100/0x200 a8594c..a85b22 lea +0x58/+0x58/+0x58/+0x58/+0x78/+0x48 via17b520) / +0xb0 x1 RETURN (mask 0x1 a85c6c lea +0xa0 via17b520)} -- 
   window-max mask 0x40000 x1 (a8589f +0x80, does NOT tie crawl-high); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1, s337 x1, s339 x1, s341 x1 via8dcbf0-first; not tied s338, not tied s340, not tied s342, not tied s343, not tied s344, not tied s345).
   +0x50/+0x20 absent this window after s343 RETURN ladders; +0x30/+0x150/+0x34/+0x68 absent this window after s342 ladders; +0x80 RETURN after absent s340..s344 (last s339 x9, tied crawl-high then); +0x40 RETURN after absent s344 (last s343 x2); +0xb0 RETURN after absent s327..s344 (last s326 x4).
   Window shape: 54 sized-delete via 95c65c (11x 29B disp8 + 43x 32B disp32;
   size census 0xe0 x13 dominant,
   0x48 x8/0x58 x7/0x90 x6/0x78 x6/0x88 x5/0x50 x5/0x60 x2/0xd8 x1/0x70 x1 (0xe0 window-max x13 over mov[f+0xa0] x10 + mov[f+0x88] x3 -- does NOT update the 0x9cf8 s342 RUN-MAX; 0x48 min x8 a84d98/a85303/a853a3/a85637/a85687/a856d7/a85727/a85777; exact groups (0xe0,+0xa0) x10 a84db8..a85f08 + (0x48,+0x88) x7 a85303..a85777 + (0x90,+0x40) x6 a84b1c..a84cb6 + (0x78,+0x88) x5 + (0x88,+0x40) x5 + (0x50,+0x88) x4 + (0x58,+0xa0) x4 + (0xe0,+0x88) x3 + (0x58,+0xb8) x2);
   fields +0x40..+0xb8 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s345)) + 24
   flag-gated (24x via 17b520 + 0x via 8dcbf0 (24 lea / 0 mov) -- 8dcbf0 head legs ABSENT s345 after the s341 x13 return; x3 gap legs s345) + 2 vector via 95c928 (RETURN s345 after x0 s344; 1 family: 288f80 x2 (a84cdf/a84d2b edx 0x18 r8 0x1fa=506 over lea[f+0x580], TIES the s299 a3b730 + s338 a7706b + s340 a7a9bf 506-elem crawl-max -- tie-set now x5 heads / x4 windows); no 8fce0/2ed370 head legs s345; 8fce0 x0 gap legs s345).
   0 raw-byte phantoms s345 (window x0 + anchor x0 at a84af3;
   scan-E counts 81 raw hits for 81 heads (80 window + anchor); e345_mech-verified raw==real for every head)
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s345: none strict-new (0 strict-0-hit gap targets s345; 0 E-silent targets s345; smallest DYN prior-count 289f40 pre345shortform=16 -- previously sighted (D-owned audio_music_holder_map_destroy strict row); record only, owner lane decides, do not mint).
   Largest gap this window 131B (a859c8 x10) -- NOT the crawl-max; the s343 a80a74 11390B max stands (run-max UNCHANGED s345).
   No SYMBOLS-E rows minted s345; owner lane (EH/frame + accessor) decides. */
/* s346 window i26037..i26116 @0x140a85f60 (32B head; window a85f60..a8ce00,
   last end 0x140a8ce20; next begin i26117 0x140a8d240, 1056B right-boundary range
   (88 stubs, all jmp 17b520) -- pefile-verified s346). All 80 unw 0x140bfce08; lengths
   32Bx29 + 29Bx23 + 49Bx7 + 52Bx5 + 45Bx4 + 46Bx4 + 38Bx2 + 35Bx2 + 42Bx2 + 41Bx2.
   cumulative flag-word census over e268..e346 extract2 dumps recounts 41 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s346 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/+0x58/+0x60/+0x64/+0x68/+0x70/+0x74/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc0/+0xc8/+0xd0/+0xd4/+0xe0/+0xe8/+0x118/+0x120/+0x128/+0x140/+0x150/+0x158/+0x1e0}. s346 ADDS 0 (0 NEW words; flag words this window {+0x60 x2 RETURN (masks 0x1/0x2 a8611c/a8614e lea +0x78/+0x68 via17b520; last s340 x2 pair) / +0x30 x2 RETURN (masks 0x1/0x2 a8ab94/a8abbd lea +0xa0 via172450 -- NEW flag callee s346, NOENTRY jmp-head -> 172de0; last s342 x16 ladder via17b520)} --
   window-max mask 0x2 (a8614e +0x60 + a8abbd +0x30, does NOT tie crawl-high); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1, s337 x1, s339 x1, s341 x1 via8dcbf0-first; not tied s338, not tied s340, not tied s342, not tied s343, not tied s344, not tied s345, not tied s346).
   +0x80/+0x40/+0xb0 absent this window after s345 RETURN ladders; +0x50/+0x20 absent this window after s343 RETURN ladders; +0x150/+0x34/+0x68 absent this window after s342 ladders; +0x60 RETURN after absent s341..s345 (last s340 x2); +0x30 RETURN after absent s343..s345 (last s342 x16).
   Window shape: 52 sized-delete via 95c65c (23x 29B disp8 + 29x 32B disp32;
   size census 0xc8 x13 dominant,
   0x100 x5/0x90 x4/0xb8 x4/0xe0 x3/0x58 x3/0x60 x3/0x88 x3/0x70 x3/0x98 x2/0x40 x2/0x408 x1/0xa80 x1/0x9628 x1/0xc0 x1/0xb0 x1/0x48 x1/0x10 x1 (0x9628 window-max x1 a866db mov[f+0x30] -- does NOT update the 0x9cf8 s342 RUN-MAX (second-largest in crawl); 0x10 min x1 a8c630 mov[f+0x38]; exact groups (0xc8,+0xc0) x4 a8b790/a8b7e0/a8c7c0/a8c890 + (0xc8,+0xd0) x3 + (0xb8,+0x60) x3 + (0xe0,+0xa0) x2 + (0xc8,+0x60) x2 + (0x100,+0x60) x2 + (0xc8,+0xe0) x2 + (0x100,+0xd8) x2 + (0x70,+0x80) x2);
   fields +0x20..+0x130 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s346)) + 4
   flag-gated (2x via 17b520 + 2x via 172450 + 0x via 8dcbf0 (4 lea / 0 mov) -- 8dcbf0 head legs ABSENT s346 after the s341 x13 return; x7 gap legs s346) + 22 vector via 95c928 (8 families: 288f80 x6 (6 heads at r8 0x1fa=506 over lea[f+0x1d0] x2 + mov[f+0xb0]/mov[f+0x20]/mov[f+0xa0]/mov[f+0x50] -- TIES the s299 a3b730 + s338 a7706b + s340 a7a9bf + s345 a84cdf/a84d2b 506-elem crawl-max -- tie-set now x11 heads / x5 windows) / 8d4a80 x4 / 17b520-as-elem-dtor x4 / 2ddba0 x2 / 28c490 x2 / 8fce0 x2 (RETURN s346 after absent s343..s345 head legs) / 2c65d0 x1 / 8bbde0 x1; ties the s326 x22 vector-count window-max -- distinct families, do not merge; 8fce0 x0 gap legs s346) + 2 OTHER 35B via 95cd48 (NEW shape s346: a86280/a866a0 mov[f+0x30] edx 0xb20 r8d 0x20 -> 95cd48 (NOENTRY mov %r8,%rdx; jmp 190560); no strict row -- owner lane decides, do not mint).
   0 raw-byte phantoms s346 (window x0 + anchor x0 at a85f40;
   scan-E counts 81 raw hits for 81 heads (80 window + anchor); e346_mech-verified raw==real for every head)
   -- objdump resolves each head to exactly one real call).
   Gap targets first sighted by E s346: 22 strict-0-hit NEW targets (no strict SYMBOLS row in any lane file s346 + pre346shortform=0: 1beb00 (i3989, x1), 1beb40 (i3990, x1), 1dee70 (i4349, x1), 73a620 (i12331, x2), 86e070 (i13267, x2), 898090 (i13382, x2), 898260 (i13386, x14), 89a050 (i13398, x2), 89a0a0 (i13399, x4), 89b690 (i13434, x2), 89b6d0 (i13435, x2), 89bc70 (i13437, x2), 89bcc0 (i13438, x4), 89bf40 (i13441, x8), 89c4c0 (i13445, x2), 89c4e0 (i13446, x2), 89d2e0 (i13474, x2), 89d490 (i13478, x2), 8af400 (NOENTRY, x6), 8afe80 (NOENTRY, x6), 8be5b0 (i13897, x1), 8d2120 (i14266, x13) -- record only, owner lane decides, do not mint) + 10 E-silent-owned targets (pre346shortform=0 with strict rows in other lanes, incl. 1ad0e0-K mm_resource_list_delete_all x24 + 8ec7a0-E vec_buf96_clear_via_ptr_f0 x2; record only, owner lane decides, do not mint); smallest nonzero DYN prior-count 898190 pre346shortform=1 -- previously sighted (C-owned application_state_subobject_clear_trio_lists strict row); record only, owner lane decides, do not mint).
   Largest gap this window 6285B (a86c6a x397) -- NOT the crawl-max; the s343 a80a74 11390B max stands (run-max UNCHANGED s346). Second 2863B (a88caf x172); third 2825B (a89c83 x173).
   Right-boundary range 1056B (88 stubs, all jmp 17b520) is the s347 left-boundary candidate -- verify s347 (objdump-verified s346, e346_gap_0x140a8ce20.txt).
   S347 PREVIEW (pefile-only s346 via e346_extract_out.txt/e346_mech_out.txt): next-80 (i26117..i26196) unw census 78x 0x140bfce08 + 1x 0x140ca4084 + 1x 0x140c08b40; lens {29: 35, 38: 19, 32: 14, 41: 4, 49: 2, 52: 1, 45: 1, 80: 1, 46: 1, 42: 1, 77: 1}; first8 a8d240/a8d260/a8d300/a8d3a0/a8d3d0/a8d440/a8d4b0/a8d5a0 (all 29B); last end 0x140a91386; next-next begin i26197 0x140a913c4 (62B range between -- pefile-only s346, verify s347).
   No SYMBOLS-E rows minted s346; owner lane (EH/frame + accessor) decides. */
/* s350 window i26357..i26436 @0x140a94a06 (32B head; window a94a06..a9587c,
   last end 0x140a95896; next begin i26437 0x140a95896, 0B right-boundary range
   (0 stubs) -- pefile-verified s350). Mixed unwinds: 64x 0x140bfce08 +
   10x 0x140c8f510 (NEW s350 c8f510 micro-head family) + 2x 0x140cb3900 +
   2x 0x140c073d8 + 1x 0x140bfbbc8; lengths 41Bx19 + 25Bx9 + 26Bx8 + 32Bx6 +
   24Bx6 + 29Bx5 + 22Bx3 + 44Bx2 + 38Bx2 + 120Bx2 + 35Bx2 + 27Bx2 + 33Bx2 +
   23Bx2 + 28Bx2 + singletons 145B/159B/150B/37B/47B/131B/43B/45B.
   cumulative flag-word census over e268..e350 extract2 dumps recounts 41 distinct words (mechanical
   count; prose 33 incl. +0x54/+0xd0/+0x150 excl. +0xe0/+0x158 -- different compositions, do not conflate;
   see PROGRESS-E s350 item 3(a)):
   {+0x20/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44/+0x48/+0x4c/+0x50/+0x54/+0x58/+0x60/+0x64/+0x68/+0x70/+0x74/+0x78/+0x80/+0x88/+0x90/+0xa0/+0xa8/+0xb0/+0xb4/+0xc0/+0xc8/+0xd0/+0xd4/+0xe0/+0xe8/+0x118/+0x120/+0x128/+0x140/+0x150/+0x158/+0x1e0}. s350 ADDS 0 (0 NEW words; flag words this window {+0x3c x11 CONTINUES (last s295 x1 singleton a314f0 via17b520 -- now split 967cbc NEW x5 (a94bb5/a94bde/a94c07/a94c30/a94c59 masks 0x2/0x4/0x8/0x10/0x20 lea +0xb8/+0xd8 alternating) + 8dcbf0 RETURN x5 (a94cb2/a94cdb/a94d04/a94d2d/a94d56 masks 0x2/0x4/0x8/0x10/0x20 lea +0xb8/+0xd8) + 172450 x1 (a94b80 mask 0x1 mov +0xb0)) / +0x38 x6 RETURN (masks 0x1/0x2/0x4/0x8/0x10/0x20 a94f4e..a95027 mov + lea +0xa8/+0xd0/+0xb0 via172450; last s297 x8 ladder via17b520) / +0x30 x2 CONTINUES (masks 0x1/0x1 a94ef6 via967cbc mov +0x68 + a94f1c via8dcbf0 mov +0x68) / +0x20 x1 CONTINUES singleton (mask 0x1 a94a43 lea +0xa0 via172450; down from x10 s349 ladder) / +0xb0 x1 RETURN singleton (mask 0x1 a94aac lea +0x20 via16a5c0, 44B disp32; last s345 x1 singleton a85c6c via17b520)} -- 
   window-max mask 0x20 (a94c59 +0x3c via967cbc + a94d56 +0x3c via8dcbf0 + a95027 +0x38 via172450, does NOT tie crawl-high); crawl-high remains 0x80000000 s318 a55d47 (tied s324 x2, s327 x1, s336 x1, s337 x1, s339 x1, s341 x1 via8dcbf0-first; not tied s338, not tied s340, not tied s342, not tied s343, not tied s344, not tied s345, not tied s346, not tied s347, not tied s348, not tied s349, not tied s350).
   +0x50/+0x150/+0x34/+0x68 absent this window after s342 ladders; +0x80/+0x40 absent after s345/s348; +0x20 down-counts to singleton after s349 x10 ladder; +0x38 RETURN after absent s298..s349 (last s297 x8); +0x3c CONTINUES after absent s296..s349 (last s295 x1); +0xb0 RETURN after absent s346..s349 (last s345 x1).
   Window shape: 10 sized-delete via 95c65c (6x 32B disp32 + 4x 29B disp8;
   size census 0x78 x2 + 0x30 x2 + 0x58 x2 dominant tripods,
   singletons 0x40/0x20/0x60/0x18 (0x78 window-max x2 over mov[f+0xc0] x1 + mov[f+0x20] x1 -- does NOT update the 0x9cf8 s342 RUN-MAX; 0x18 min x1 a94b3c mov[f+0xb0]; exact groups none (0 twin groups s350);
   fields +0x20..+0xf0 (crawl-max sized disp remains +0x3038 s335 a6faf2 edx=0x98, unchanged s350)) + 21
   flag-gated (0x via 17b520 + 8x via 172450 + 1x via 16a5c0 + 6x via 967cbc NEW s350 (NOENTRY jmp-head -> 0x140976d90, no strict row -- owner lane decides, do not mint) + 6x via 8dcbf0 RETURNS (17 lea / 4 mov) -- 17b520 head legs ABSENT s350 (x0 s349 too); 967cbc head legs NEW s350) + 0 vector via 95c928 (ABSENT s350 after x0 s349; 0 families over 0 heads; no 288f80/8fce0/2ed370 head legs s350; 8fce0 x0 gap legs s350) + 49 OTHER (47 regex-OTHER + 2 pseudo-FLAG a951c8/a955ee; cb3900 TLS-pair x2 (a95098/a95129) + c073d8 TLS-state x2 + bfbbc8 bitfield x1 (a9578c) + c8f510 micro-heads x10 NEW s350 + bfce08 stream-single/jmp-tail/predicate heads x34 -- 25 jmp-tail heads carry ret OUTSIDE entry, call-bearing heads carry ret INSIDE; no strict row for 9a0d80/9a07cc/9a0d2c/9a0cb8/9a420c/9a4294/9a35cc/9a3804 -- record only, owner lane decides, do not mint).
   25 raw!=real heads s350 (24x jmp-tail heads raw E9 byte is the tail jmp (objdump resolves as jmp, 0 calls) + 1x a952fb raw 0xe8 disp32 byte in mov 0xe8(%rbp),%r8d; scan-E counts 101 raw hits for 81 heads (80 window + anchor); e350_mech-verified raw==2 vs real==1 for a952fb only)
   -- objdump resolves each head to its true call/jmp count).
   Gap targets first sighted by E s350: none strict-new (0 strict-0-hit gap targets s350; 0 E-silent targets s350; smallest DYN prior-count 967c5c pre350shortform=2 -- previously sighted (E-owned locale_holder_free2_7c5c strict row); record only, owner lane decides, do not mint).
   Largest gap this window 228B (a94e12 x19) -- NOT the crawl-max; the s343 a80a74 11390B max stands (run-max UNCHANGED s350).
   Right-boundary range 0B (0 stubs; window tail end a95896 == next begin i26437) is the s351 left-boundary candidate -- verify s351 (objdump-verified s350, e350_gap_0x140a95896.txt).
   S351 PREVIEW (pefile-only s350 via e350_extract_out.txt/e350_mech_out.txt): FINAL window (all remaining 45 entries) i26437..i26481 unw census 10x 0x140bf878c + 3x 0x140bfce08 + 1x each distinct 0x140bf87fc/0x140c0213c/0x140c0a67c/0x140c0aa84/0x140c0af10/0x140c0af78/0x140c11b48/0x140c129c4/0x140c12da0/0x140c166f0/0x140c16c70/0x140c16f94/0x140c194a0/0x140c19ccc/0x140c1a578/0x140c2396c/0x140c23fa8/0x140c27728/0x140c28dc0/0x140c28e48/0x140c28e74/0x140c28e98/0x140c28ebc/0x140c321ac/0x140c36854/0x140c36870/0x140c3b620/0x140c5645c/0x140c5ef94/0x140c5efb0/0x140cb2168/0x140cb25bc; lens {12: 6, 62: 6, 35: 5, 66: 3, 50: 3, 14: 3, 25: 2, 17: 2, 75: 2, 28: 2, 32: 1, 22: 1, 89: 1, 77: 1, 146: 1, 149: 1, 54: 1, 74: 1, 56: 1, 91: 1, 84: 1}; first8 a95896/a958af/a958d0/a958f0/a95940/a95950/a95970/a95990 (lens 25/25/32/12/12/17/22/89); last end 0x140a9633e (i26481 tail; NO i26482 exists -- .pdata ENDS s351).
   No SYMBOLS-E rows minted s350; owner lane (EH/frame + accessor) decides. */

/* Worker-E s351 (FINAL .pdata window i26437..i26481, 45 entries; .pdata ENDS i26481 -- no i26482):
   No new struct. Window = 0 flag-gated + 0 sized-delete + 4 vec-jmp-tails (95c928) + 41 other
   (9b6ac0 global-free family x22 incl. A-owned a95c10/a95f10 endorsed-inside + stream 95e88c jmp-tails x3 +
   lea-rip jmp-tails x9 + vtable-dispatch twins a95aa0/a95af0 + import-loops a961f8/a96254/a96300 +
   predicate a958d0) -- all sighted, 0 minted (scan-F owners=[] x42; endorsed-inside a95a40[A]/a95c10[A]/a95f10[D]).
   Vec crawl-max UPDATED s351: a95c50 (146B unw c194a0) destroys 2723 elems x 0x18B at &0x140d0a900
   via 95c928 (r9=&0x1401addb0 elem-dtor, r8=mov $0xaa3) -- exceeds prior 506-elem max (s299 a3b730)
   by 2217; cite 2723 from s351 forward. Remaining vec legs a95d10 (135 elems, edx 0x58+0x2f, r9=21aca0),
   a960c0 (64 elems, edx 0x30+0xa, r9=2f5430), a95f10 (4 elems, edx 0x10-0xc, r9=17b520).
   Gap targets first sighted by E s351: 1f68e0 x1 gap leg (0 prior hits, owners=[]) -- record only, owner lane decides, do not mint.
   9b6ac0 (i17157-adjacent callee) = aligned-free shim (rcx&~7; rcx=[rcx-8]; call 9aa8a4) -- objdump s351.
   95e88c (NOENTRY) = stream accessor (rcx+=8; rax=[rcx]; rax=[rax+0x20]; jmp *[0x140a97c10]) -- objdump s351.
   Largest gap this window 68B (a958fc x2) -- NOT the crawl-max; the s343 a80a74 11390B max stands (run-max UNCHANGED s351).
   Left-boundary range 0B (0 stubs; window head a95896 == prev tail end a95896) re-verified s351 (objdump, e351_gap_0x140a95896.txt).
   Right-boundary = EOF (tail end a9633e is the .pdata LAST end; NO i26482 exists) -- verify s352 provenance only (objdump-verified s351, e351_gap_0x140a9633e.txt).
   S351 FULL PREVIEW: .pdata crawl COMPLETE (26482 entries i0..i26481 windowed s255..s351 + pre-s255 E windows);
   final window i26437..i26481 unw census 10x bf878c + 3x bfce08 + 32 singleton unw (bf87fc/c0213c/c0a67c/c0aa84/c0af10/c0af78/
   c11b48/c129c4/c12da0/c166f0/c16c70/c16f94/c194a0/c19ccc/c1a578/c2396c/c23fa8/c27728/c28dc0/c28e48/c28e74/c28e98/c28ebc/
   c321ac/c36854/c36870/c3b620/c5645c/c5ef94/c5efb0/cb2168/cb25bc); lens {12:6, 62:6, 35:5, 66:3, 50:3, 14:3, 25:2, 17:2,
   75:2, 28:2, 32:1, 22:1, 89:1, 77:1, 146:1, 149:1, 54:1, 74:1, 56:1, 91:1, 84:1}; first8 a95896/a958af/a958d0/a958f0/
   a95940/a95950/a95970/a95990 (lens 25/25/32/12/12/17/22/89); last end 0x140a9633e (i26481 tail; NO i26482 -- .pdata ENDS).
   No SYMBOLS-E rows minted s351; owner lane (EH/frame + accessor) decides. */

/* Worker-E s352 (terrain pivot after .pdata crawl END; FOCUS voxel/terrain lane):
   s351 NOENTRY callees + the &0x140d0a900 2723-elem table identified (see PROGRESS-E s352).
   .pdata crawl COMPLETE re-verified s352 (26482 entries i0..i26481, last end 0x140a9633e, NO i26482).
   1. &0x140ce5e00 = byte-exact .data COPY of the entire .pdata stream (317784B, 26482 records,
      verified memcmp s352 (e352_scan_out.txt §D)). &0x140d0a900 = copy_base + 12522*12+8
      (i.e. 8 bytes into record i12522). a95c50's "2723 elems x 0x18" walk starts MID-record, so
      each 24B elem = {unw[i-1], begin[i], end[i]} for two consecutive .pdata indices -- the
      apparent "shifted unwind" is an artefact of the +8 base, NOT a corrupt table. Do NOT cite
      2723 as a registry/table length; cite as "2723 pairs of .pdata records from copy+150272".
      Init twin 0x1401f7a20 (C ui_steam_ugc_string_table_init, endorsed-inside) constructs it via
      95c9f8 (edx 0x18, r8 0xaa3, ctor 0x14020efe0, dtor 1addb0) and registers a95c50 via 95cce4.
   2. NOENTRY callees dispositioned s352: 0x14095e88c (E8x45+E9x3, stream accessor
      rcx+=8; rax=[rcx]; rax=[rax+0x20]; jmp *[0x140a97c10]) -- strict rows STAND
      (symbols.txt:8675 / SYMBOLS-C / SYMBOLS-D crt_vtable_slot20_tail_thunk family); E endorses,
      does NOT mint (s351 "0 strict row" was a short-form grep miss -- CORRECTED s352, see PROGRESS).
      0x1409b6ac0 (E8x13426+E9x3, aligned-free shim) -- strict rows STAND (crt_aligned_free,
      B/GHIDRA-B/symbols); E endorses, does NOT mint. Record-only per s351 instruction was based on
      the same short-form miss; corrected s352. */
struct e_runtime_function_pdata_copy {
    uint32_t begin_rva;   /* +0x00 .pdata begin RVA (copy at &0x140ce5e00, verbatim) */
    uint32_t end_rva;     /* +0x04 .pdata end RVA */
    uint32_t unwind_rva;  /* +0x08 .pdata unwind-info RVA */
};                        /* size 0x0c; 26482 of these = the .data copy; a95c50 walks pairs from +8 */
struct e_vec24_elem {
    const char* name;       /* +0x00 (1f7b30 elem[0]=r8 str) */
    void* str16_buf;        /* +0x08 str16 buffer (1addb0 frees this) */
    uint32_t str16_len;     /* +0x10 (1addb0 zeroes this; 1f7b30 stores strlen) */
    uint32_t _pad_14;       /* +0x14 */
};                          /* size 0x18; ctor 0x14020efe0 zeroes +8/+0x10 then 17b550; dtor 1addb0 frees +8, zeroes +0x10 */
struct e_string_table_full {
    uint8_t _pad_00[0x08];  /* +0x00..0x07 unknown (1f68fb clears ring at +0xb0 first) */
    struct { void* buf; uint32_t cap; uint32_t head; uint32_t count; } ring_08;   /* +0x08 (8db930 clear @1f6b61; stride 0x10 per 8db930) */
    uint8_t _pad_18[0x08];  /* +0x18..0x1f unknown */
    struct { void* buf; uint32_t cap; uint32_t head; uint32_t count; } ring_20;   /* +0x20/+0x28/+0x2c/+0x30 stride 0x18 (1f6b10 loop) */
    struct { void* buf; uint32_t cap; uint32_t head; uint32_t count; } ring_38;   /* +0x38/+0x40/+0x44/+0x48 stride 0x18 (1f6ab0 loop) */
    struct { void* buf; uint32_t cap; uint32_t head; uint32_t count; } ring_50;   /* +0x50/+0x58/+0x5c/+0x60 stride 0x20 (1f6a52 loop) */
    struct { void* buf; uint32_t cap; uint32_t head; uint32_t count; } ring_68;   /* +0x68/+0x70/+0x74/+0x78 stride 0x20 (1f6a00 loop) */
    struct { void* buf; uint32_t cap; uint32_t head; uint32_t count; } ring_80;   /* +0x80/+0x88/+0x8c/+0x90 stride 0x18 (1f6990 loop) */
    struct { void* buf; uint32_t cap; uint32_t head; uint32_t count; } ring_98;   /* +0x98/+0xa0/+0xa4/+0xa8 stride 0x18 (1f6910 loop) */
    uint8_t _pad_b0[0x08];  /* +0xb0 ring (8db930 @1f68fb; layout sighted only, not walked s352) */
};                          /* 1f68e0 frees [elem] per slot + zeroes [elem+8], then frees buf + zeroes header, per ring */
struct e_volcano_component_fields {
    uint8_t _pad_000[0x200];        /* +0x000..0x1ff unknown */
    float radius;                   /* +0x200 'radius' 55ffbe */
    float height;                   /* +0x204 'height' 560015 */
    struct e_str16_like heightmap_filename; /* +0x208 'heightmap filename' 56006c (setter 55fe30 uppercases + stores len @+0x210) */
    /* +0x210 len dword (inside str16 header per 55fee0) */
    float heightmap_size;           /* +0x218 'heightmap_size' 5600c3 -- FIELD TYPE: setter 2a6080 sighted, element width not walked s352; stored as float slot by analogy to neighbours, VERIFY before citing */
    float eruption_radius;          /* +0x224 'eruption_radius' 56011a (same caveat) */
    /* +0x228 'particle_effect' via 2a5990 (type not walked s352) */
    /* +0x22c 'particle_offset' via 2a6080 (same caveat) */
    /* +0x238 'particle_radius' via 2a5870 (same caveat) */
};                          /* tile-def volcano component; 55ff50 is the single-leg exchange (twins 560240/560400/5610b0 E rows stand) */

/* Worker-E s353 (volcano component field widths RESOLVED via setter-leaf walk;
   see PROGRESS-E s353 findings 1-2). This block SUPERSEDES the s352 VERIFY caveats on
   e_volcano_component_fields (+0x218/+0x224/+0x228/+0x22c/+0x238) and the "0x38 vs 0xa0"
   setter-node reading. Corrections are recorded here, not edited into the s352 block
   (append-only rule; Ghidra loader takes last struct wins per name -- check-in owner
   should prefer this corrected layout). All offsets objdump-verified s353
   (e353_scan_out.txt §A/§B/§D + e353_leaf_*.txt + e353_2aca70_full.txt).
   1. The four wrappers 2a5750/2a5870/2a5990/2a6080 are the C-owned
      ui_scene_property_entry_create_* family (strict rows STAND s353: symbols.txt +
      SYMBOLS-C.txt; wrappers walk appends ONLY the newly minted 2a61a0/2aca70 +
      the 7 NOENTRY leaf rows as `label` annotations -- see SYMBOLS-E s353 notes).
      Each wrapper = alloc node (95ca68 ecx 0x58/0x38/0x38/0xa0) + str16-key copy
      (17ca10 + 9a1120) + ONE typed ctor call (29e350/29ead0/29eef0/2a05e0) with
      r8=field addr, r9=leaf fn ptr, [rsp+0x20]=field addr, [rsp+0x28]=r9 leaf,
      rcx=alloc node, rdx=ctx+0x50/[rbx+0x58] -- then ring-push at ctx+8 via 8e2260.
      The leaf is NOT called by the wrapper; it is stored for later apply.
      0x38 = scalar-float node, 0xa0 = vec3 node, 0x58 = string node. Node sizes
      corroborate but do NOT prove field widths -- the LEAF store does (item 2). */
struct e_volcano_component_fields_v2 {
    uint8_t _pad_000[0x200];        /* +0x000..0x1ff unknown */
    float radius;                   /* +0x200 'radius' (2b6030 movss xmm1,[rcx+0x200] @2b6030; wrapper 2a5870) */
    float height;                   /* +0x204 'height' (2b6040 movss xmm1,[rcx+0x204] @2b6040; wrapper 2a5870) */
    struct e_str16_like heightmap_filename; /* +0x208 'heightmap filename' (55fe30 str16 setter, E row s352) */
    /* +0x210 len dword (inside str16 header per 55fee0) */
    float heightmap_size_xy[3];     /* +0x218..+0x223 'heightmap_size' vec3 (2aca30 movss xmm1/xmm2/xmm3 -> +0x218/+0x21c/+0x220 @2aca30/38/40; wrapper 2a6080) -- s352 float-scalar reading WRONG, corrected s353 */
    float eruption_radius;          /* +0x224 'eruption_radius' (2aca50 movss xmm1,[rcx+0x224] @2aca50; wrapper 2a5870) */
    uint8_t _pad_225[3];            /* +0x225..0x227 unknown (2aca60 mov dl,[rcx+0x229] is the NEXT field, not padding here) */
    int32_t particle_effect;        /* +0x228 'particle_effect' (2b6bf0 mov edx,[rcx+0x228] @2b6bf0; wrapper 2a5990) -- int32 store, NOT float/str16; s352 "type not walked" resolved s353 */
    float particle_offset[3];       /* +0x22c..+0x237 'particle_offset' vec3 (55ff30 movss xmm1/xmm2/xmm3 -> +0x22c/+0x230/+0x234 @55ff30/38/40; wrapper 2a6080) -- s352 scalar caveat WRONG, corrected s353 */
    float particle_radius;          /* +0x238 'particle_radius' (2b0100 movss xmm1,[rcx+0x238] @2b0100; wrapper 2a5870) */
    float _field_23c;               /* +0x23c neighbour scalar (2b0110 movss xmm1,[rcx+0x23c] @2b0110; sighted in leaf dump s353, name not walked) */
};                          /* tile-def volcano component; 55ff50 single-leg exchange (E rows stand). VERIFY caveats from s352 e_volcano_component_fields are RETRACTED s353. */
struct e_volcano_halo_fields {
    /* 0x1402aca70 (302B self i5882, unw 0x140c2b6d0; census E8x0 E9x0 qword x1
       @0x140b589e8; owners=[] strict pre-session s353) -- small host sharing the
       SAME field offsets as the volcano component but DIFFERENT keys, proving
       +0x218/+0x224 are per-type field slots, not volcano-only:
         'color' 0x140b88b9c -> [rbx+0x218] via 2a6080 (r9=&2aca30 vec3-float) @2acade
         'radius' 0x140b12e4c -> [rbx+0x224] via 2a5870 (r9=&2aca50 scalar-float) @2acb35
         'Render halo' 0x140b5dcc8 -> [rbx+0x229] byte via 2a5e90 (r9=&2aca60 mov dl,[rcx+0x229]) @2acb8c
       Layout of the halo object head (+0x218..+0x229) mirrors the volcano head
       (+0x218 vec3, +0x224 float) exactly; +0x229 byte sits directly after the
       +0x224 float (volcano leaf 2aca60 shares the byte slot at +0x229 in its
       own type -- same address, different component type). Do NOT merge types. */
    uint8_t _pad_000[0x218];
    float field_218_vec3[3];  /* +0x218 'color' via 2aca30 in halo; 'heightmap_size' in volcano */
    float field_224_scalar;   /* +0x224 'radius' via 2aca50 in halo; 'eruption_radius' in volcano */
    uint8_t field_229_byte;   /* +0x229 'Render halo' via 2aca60 (mov dl) @2aca60; volcano byte at same offset different type */
};                          /* 2aca70 host E s353 (see SYMBOLS-E row); field NAMES are per-host keys, offsets shared */
/* Worker-E s354 (remaining s353 next-step items closed; see PROGRESS-E s354).
   No new struct layouts minted this session -- the three s354 symbol rows
   (1adde0/20efe0/2a1570) are function bodies whose field effects are already
   covered by existing TYPES-E blocks (e_runtime_function_pdata_copy s352 covers
   the 2723-walk; e_volcano_component_fields_v2 s353 covers the volcano head).
   This block records the two small struct-relevant facts that do NOT belong
   in a struct definition, to keep them check-in-visible:
   1. vec24 element (0x18B): [elem+0]=?, [elem+8]=ptr freed by 1addb0,
      [elem+0x10]=len zeroed by 1addb0; ctor 20efe0 zeroes [elem+8]/[elem+0x10]
      then pw_str_reset_empty(elem+8). The 1adde0 sibling acts on the +0x10
      sub-object (ring at sub+0, ptr/len at sub+0/sub+8, dword sub+0x10).
      These are function effects, not a new struct -- see SYMBOLS-E s354 rows.
   2. ui_scene_property vec3-variant-B node head: [node+0]=0xb9d0b8 (1570) vs
      0xb16448 (05e0), [node+0x90]=0x1402a7a90 NOENTRY vec4-store leaf (1570)
      vs [rbp+0x68] field-addr (05e0) -- variant discriminator recorded in
      SYMBOLS-E s354; no node struct minted (owner lane C decides layout). */
/* Worker-E s355 (s353 remaining leaves closed; see PROGRESS-E s355).
   No new struct layouts minted this session -- the eight s355 symbol rows are
   NOENTRY setter leaves whose field widths are already covered by the s353
   blocks (e_volcano_component_fields_v2 / e_volcano_halo_fields). This block
   records the leaf-width corrections + one new concrete offset fact, to keep
   them check-in-visible:
   1. ui_scene_property vec3-variant-B apply leaf 2a7a90 is DOUBLE stride 8
      (movsd xmm1,[rcx+0x68] / xmm2,[rcx+0x70] / xmm3,[rcx+0x78] @2a7a90-9a;
      field span +0x68..+0x7f), NOT float/vec4. The s354 TYPES-E comment
      ("vec4-store leaf") and PROGRESS-E s354 finding 4 wording are retracted
      here by the append-only rule; SYMBOLS-E s354 row for 2a1570 is likewise
      superseded on this point by the s355 row for 2a7a90. Variant-A (2a05e0)
      has no constant leaf (field-addr load) -- unchanged.
   2. Screen-object scalars (host 2afda0 C-owned): [obj+0x238] Width
      (setter 2b0100, E s353) and [obj+0x23c] Height (setter 2b0110, E s355)
      -- the +0x23c slot is screen-height in its type; volcano _field_23c in
      e_volcano_component_fields_v2 is a DIFFERENT component at the same
      offset. Do NOT merge types (s353 halo/volcano precedent). No screen
      struct minted (C-lane decides layout).
   3. Trade-object byte flags (host 2b6c20, owners=[] strict s355): byte at
      +0x210 'is in ocean' (setter 2b6c00) and byte at +0x22c
      'is fluid trade sell' (setter 2b6c10) -- recorded as leaf-width facts;
      no trade struct minted (trade-lane decides layout). The +0x22c byte is
      NOT volcano particle_offset (float[3] at +0x22c in the volcano type). */
/* Worker-E s356 (heightfield-family rebuild head walk; see PROGRESS-E s356).
   No new struct layouts minted this session. This block records the two
   concrete offset facts recovered s356, to keep them check-in-visible:
   1. Oil-node ring on the world sub-object at [host+0xbaef0] (host =
      [this+0x10] of c_script_operators; shim 0x140734440 slot85 forwards
      rcx=arg2, rdx=host+0xbaef0 to builder 0x140311960):
      ring header at +0x1f0/+0x1f8/+0x1fc/+0x200 (buckets/cap/off/size, 8B
      ptr elems); node elem { double x@+0x00, y@+0x08, z@+0x10 are read via
      [elem+0x38] sub-ptr fields +0x00/+0x08/+0x10 in the builder; float
      r@+0x18; float oil@+0x20 scaled x10.0f [0x140bb4ad4] }. The builder
      writes {x,y,z,r,oil} keyed records; no oil struct minted (F/G lane
      decides the Lua table type).
   2. Terrain falloff ring on [rcx] in 0x140310740: header buckets@+0x2d0,
      cap@+0x2d8, off@+0x2dc, count@+0x2e0; node { double ex@+0x00,
      ey@+0x08, ez@+0x10; float radius@+0x18; float range@+0x1c }; weight =
      radius/(dist/range) max-reduced, clamped to 1.0f [0x140bb434c].
      Recorded as a field-width fact only -- no falloff struct minted
      (host type is B/I-lane; E claims the read offsets). */
/* --- session 357 additions: heightfield debug emitter + layer serializer (record-only, no struct minted) ---
   heightfield_debug_wireframe_emit 0x140313b10 (877B idx6655) reads the SAME layer-select
   model as get/add/set/bake (s34/s36): layer ptr = [hf + (sign-ext int32 [hf+0x60] + 1) * 16]
   (movslq @0x140313be0, inc, add %rax,%rax, mov (%rdi,%rax,8) @0x140313bf2) and [hf+0x64]
   @0x140313cfa-d08; cells float[(gy<<8)+gx] over a 256x256 walk (r14d outer 0..255
   @0x140313e15-1f, ebx inner 0..255 @0x140313e07-0f, index=(ebx<<8)+r14d @0x140313be9-ef --
   note ebx is the ROW (gy) and r14d the COLUMN (gx) in the (gy<<8)+gx addressing).
   Non-zero cells only (ucomiss vs 0.0f @0x140313bfe/@0x140313d10): world coords
   gx*1000-128000 / gy*1000-128000 (imul 0x3e8 @0x140313c09/@0x140313cab, sub 0x1f400)
   -> cvtsi2sd; heights scaled by /50.0 [0x140bb4bc8] and clamped (min vs -1.0
   [0x140bb50b0]; max vs 1.0 [0x140bb434c]); colour dword [rsp+0x30]=0xffffffff (layer A)
   / [rsp+0x34]=0xff000000 (layer B). Destination 0x1401c0d20 (H immediate_mode_debug_draw).
   heightfield_layer_buffers_serialize 0x140313eb0 (456B idx6656) hand-off slots at
   hf+0x30 / hf+0x40 / hf+0x50 (qword ptr + qword @+8, zeroed after hand-off): each nonnull
   slot is wrapped in a 0x10 block (alloc 0x14095ca68) {qword=0x140b83b98-ish header loads
   .rdata[0x140bb02b0]/[0x140b83b98] -- see SYMBOLS-E s357 row for the sequential-store note;
   +0x8 = slot ptr} and appended via 0x1408f4750 to mgr (rdx); then three 0x14020fba0 legs
   (0x100 x 0x100, mode 2) over a fresh aligned 0x10000 temp (0x1409b6adc/0x1409a0e90,
   freed 0x1409b6ac0). Caller c_scene::scene_init 0x1405e7b20 sets [hf+0x74]=1
   @0x1405e7edd right after the call (regen-request byte of 0x140314080, B row).
   Recorded as field-width/offset facts only -- NO new struct minted this session
   (hf type is B-owned; E claims the read offsets + call shapes). */
/* --- session 358 additions: ring-insert factories 310180/310330/310550/310aa0 (record-only, no struct minted) ---
   Four unowned .pdata heads adjacent to the heightfield family (idx6622-6626 band) walked s358
   (e358_scan.py sec A/B/D/F + objdump bodies e358_310180_full.txt / e358_310330_full.txt /
   e358_310550_full.txt / e358_310aa0_full.txt). NONE touches the heightfield six
   (312a90/312ca0/313010/313370/314080/314470) in body or at any caller window. They are
   vehicle-component ring-insert factories -- E records the field offsets only; host/ring
   types are B-lane (callers: lua-tick 339e20, heater 3f01f0, steam 40f3a0, unknown4 420410,
   tiledef 565420, logic-gate 3c72c0, water 3f1fa0 -- all B/G/D-owned rows stand).
   0x140310180 ring128_payload_ring_insert (417B idx6622, alloc 0x128 @0x1403101a2 via
   0x14095ca68): payload init -- byte 0 @+0x00; qword 0x3ff0000000000000 (double 1.0) at
   +0x08/+0x30/+0x58/+0x80/+0x88/+0xb0/+0xd8/+0x100; dword 0x42200000 (float 40.0) @+0x118
   @0x14031027d; dword -1 @+0x11c; zeros elsewhere. Ring hdr on rcx: buckets@+0x20,
   cap@+0x28, off@+0x2c, count@+0x30; grow-if-full 0x1408e2260 min 0x20; slot =
   ((off-1)+(count+1)) % cap (div @0x1403102d0); slot-assign 0x1408cd4c0 (sized free 0x128);
   return holder (rdx arg) via 0x1408eaef0 second-cursor assign.
   0x140310330 ring140_payload_ring_insert (532B idx6623, alloc 0x140 @0x14031035e):
   payload init -- dword 0 @+0x00; double-1.0 qwords @+0x08/+0x30/+0x58/+0x80/+0x88/
   +0xb0/+0xd8/+0x100; qword 0x3f800000 @+0x108 @0x14031042b; zeros to +0x138. Ring hdr:
   buckets@+0x38, cap@+0x40, off@+0x44, count@+0x48; holder block 0x10 {ptr@+0, refcount
   dword@+8} alloc @0x1403104aa; refcount decl/incl + sized frees 0x140+0x10 via 0x14095c65c;
   return via 0x1408eae40. Caller releases temp via 0x1403114f0 (decl/free 0x140 pattern).
   0x140310550 ringd0_payload_ring_insert (494B idx6624, alloc 0xd0 @0x14031057e, 4 args
   rcx=ring rdx=holder r8=src r9=tail): payload init -- double-1.0 qwords @+0x00/+0x28/
   +0x50/+0x78; qword -1 @+0xc0/+0xc8; then 16-qword copy from r8-src -> payload+0x00..0x7f
   (loop @0x140310630-655), 6-qword copy [r9+0x00..0x28] -> payload+0x80..0xa8, 16B stack
   copy [rsp+0x90] -> payload+0xc0. Ring at rcx+0xc8 {buckets@+0x00 cap@+0x08 off@+0x0c
   count@+0x10}; slot-assign 0x1408cced0 (sized free 0xd0); return via 0x1408ea910.
   0x140310aa0 ring40_weighted_elem_append (109B idx6626, rcx=ring-owner rdx=emitter):
   gates [rcx+0x390]!=0 @0x140310aa6, [rdx+0x68]!=0 @0x140310ab2, [rdx+0x70]!=0 @0x140310ab9;
   elem = 0x1408cb640(rcx+0x378) (40B stride, zero 3 qwords + 1.0f @+0x18/+0x1c);
   stores [elem+0x00]=[rdx+0x78], [elem+0x08]=[rdx+0x80], [elem+0x10]=[rdx+0x88],
   [elem+0x18]f32=[rdx+0x90]f32 * [[rdx+0x68]+0x14]f32, [elem+0x1c]f32=([elem+0x18])^2.
   Callers water x3 (rcx=0x8f8 bucket imm, rdx=&comp+0x7f0/0x6f0 emitters) + steam x5
   (rcx=r12/[rbp+0xc0], rdx=&comp+0x7c0) -- slot107/108 presence-emitter tails (B 35a240
   cmp [rcx+0x390] + ring40 gate verbatim). Recorded as offset facts only -- NO new struct
   minted this session (no ring-host type claimed; B/D/G lane decides). */
/* --- session 359 additions: interactable object fields (record-only, no struct minted) ---
   Four .pdata heads + inspector/common hosts adjacent to the heightfield family (idx6662-6668 band)
   walked s359 (e359_scan.py sec A/F + objdump bodies e359_314930_logical_full.txt /
   e359_314b20_logical_full.txt / e359_314e60_logical_full.txt / e359_315360_full.txt /
   e359_leaf_gap_314e10_e60.txt). NONE touches the heightfield six
   (312a90/312ca0/313010/313370/314080/314470) in body or at any caller window. They are
   interactable-object position-sync + inspector helpers -- E records the field offsets only;
   host type is tile-def/interactable lane (sole rel32 caller: exchange_interactables 91d420,
   E row at SYMBOLS-E:40).
   0x140314930 interactable_ctor_and_position_sync (490B idx6662, alloc 0x280 by caller
   91d420 @91d550): temp '' str16 copy (17ca10/9a1120, rdx=0x140ae18ee empty literal) then
   2a6a00; vtable stamp 0x140b18720 @31499b; zero +0x200..+0x27c; str16 reset at +0x240
   (17b550 @3149eb) + 'use' copy into +0x258 ([+0x260]=3); call 315360 @314a5d; tail sync.
   0x140314b20 (183B idx6663) / 0x140314be0 (225B idx6664, conditional 24B apply via
   1e7ce0 @314c08 -> [obj+0x68]/[obj+0x78]) / 0x140314cd0 (198B idx6665, str apply 1796e0
   @314ce8): all three end with the SAME position-sync tail: float[3] at +0x200/+0x204/
   +0x208 (stored x xmm1/xmm2/xmm3 in 314b20 @314b2f/3e/59; loaded in 314be0/cd0) multiplied
   by 0.5f [0x140bb413c] with xorps -0.0 [0x140bb6380] negation -> double[3] at
   +0x210/+0x218/+0x220 (negated halves) and plain float halves at +0x228/+0x230/+0x238.
   Runtime-synced members: +0x228/+0x230/+0x238 are cvtss2sd of the scaled floats (no flip)
   @314bab-bca (314b20) -- recorded as store map only; no semantic claim (owner lane decides
   whether +0x210.. are negated voxel coords or a mirrored copy).
   0x140314db0 interactable_label_str16_set (96B idx6666): str16 copy rdx -> [obj+0x258]
   (reserve 17ca10 @314dcf, copy 9a1120 @314de7, len->[obj+0x260] @314dec-ef), free src
   [rdx] via 9b6ac0 @314dfa. Passthrough leaf for inspector 'interaction label' leg.
   0x140314e60 interactable_inspector_exchange (1276B idx6667): 'size' -> [obj+0x200] via
   2a6080 (r9=&314da0 vtbl thunk); 'target logic id' -> [obj+0x240] via 2a5750;
   'interaction label' -> [obj+0x258] via 2a5750(r9=&314db0); 'type' via 2a64e0 getter/setter
   pair (+0x26c); named-arg legs via 2a4550 ('mechanical' edx=0, '*DEPRECATED* sleep' edx=1,
   'workbench' edx=2, 'purchase' edx=3, 'wardrobe' edx=4); 'use case' via 2a64e0 pair (+0x268);
   'always' edx=0, 'target active' edx=1, 'target inactive' edx=2, 'development only' edx=3
   (all via 2a4550); 'ignore purchased' -> [obj+0x271] byte via 2a5e90(r9=&314e50).
   NOENTRY leaves in the 314e10..314e60 gap (prev 314db0 ends 314e10, next 314e60):
   314e10 get [obj+0x268] int32 (mov eax,[rcx+0x268]; mov [rdx],eax), 314e20 set same slot,
   314e30 get [obj+0x26c], 314e40 set same slot, 314e50 set byte [obj+0x271] (mov dl).
   0x140315360 interactable_common_fields_exchange (436B idx6668): 2a7160 common-fields call
   @315384; 'size' via 1911f0 -> [obj+0x200]; 'target_object_id' via 190a90 -> [obj+0x240];
   'label' via 190a90 -> [obj+0x258]; int32 940a50 -> [obj+0x268] + 940ca0 -> [obj+0x26c];
   bytes 192ce0 -> [obj+0x270] 'is_purchased' + [obj+0x271] 'is_ignore_purchased'.
   Recorded as offset facts only -- NO new struct minted this session (no interactable type
   claimed; tile-def lane decides). *//* --- session 360 additions: heightfield layer-buffer elems + oil-config keys (record-only, no struct minted) ---
   Two unowned .pdata heads adjacent to the heightfield family (idx6646/6648-6650 band) walked s360
   (e360_scan.py sec A/B/C/F/G + objdump bodies e360_3126e0_full.txt / e360_3129f0_logical_full.txt /
   e360_312750_full.txt / e360_ctx_5e6940_3126e0.txt / e360_ctx_85f6a0_3129f0.txt). NEITHER touches the
   heightfield six (312a90/312ca0/313010/313370/314080/314470) in body (raw hits x0, sec C2) -- they are
   the layer-buffer constructor + stream copy UNDER the get/add/set family. E records the field offsets
   only; hf type is B-owned (owns get/add/set rows).
   0x1403126e0 heightfield_layer_buffer_ctor (107B idx6646, unw 0x140c34750): elem {float* buf@+0,
   int32 count@+8}; ctor zeroes hdr, frees old buf via 0x1409b6ac0 @31270c if nonnull, sets count=
   0x10000 (65536) @312718, aligned-allocs 0x40000B align 0x10 via 0x1409b6adc @312729, memsets via
   0x1409a0e90 @31273c. Host: c_scene ctor 0x1405e6940 _eh_vector_constructor_iterator 0x14095c9f8
   @5e73ae (rcx=hf+0x10, stride 0x10, count 2, ctor=&3126e0, dtor=&0x1402ed370) with hf at
   scene+0xbb3f0 (lea @5e737b) -- elems at hf+0x10 (layer0) / hf+0x20 (layer1), 256KiB zeroed each
   = 256x256 float grid (get/add cell 0..255). Dead-je recorded: hdr count zeroed @3126f4 before
   cmpl $0x10000 @3126fb, so je @312702 (memset-only reuse) is unreachable; every call reallocates.
   Sibling array at hf+0x30 (ctor 0x1402ad2b0, count 3, dtor 0x14008fce0) sighted @5e73b4-d4 only.
   0x1403129f0 heightfield_layer_buffers_stream_copy (head 31B idx6648 unw 0x140bf9458 + chunks
   312a0f/312a59 = logical 3129f0..312a8d): stream {cur@+8, rem@+0x10, mode@+0x14}; leg1 copies
   [hf+0x10] buf by n0=[hf+0x18]*4, leg2 [hf+0x20] buf by n1=[hf+0x28]*4, direction by mode byte
   (0 = stream->layer load, 1 = layer->stream save), cursor/rem advanced per leg, oversize leg skipped.
   Counts [hf+0x18]/[hf+0x28] are the 3126e0 elem counts (0x10000 normally). Sole caller dispatcher
   leg @862e57 (rcx=[r13+0xcd4b0], the SAME hf base as oil-serde leg 312750 @862e03).
   0x140312750 terrain_heightfield_oil_config_serde (661B idx6647, B/H/J rows stand -- endorsed-inside,
   NO mint s360): key->field map pefile-verified s360: 'oil_chunk_index' 0x140b64138 -> [hf+0x00] via
   0x1408f36c0 @312794; 'oil_data_src' 0x140b64168 -> [hf+0x60] dflt 0, 'oil_data_dst' 0x140b64158 ->
   [hf+0x64] dflt 1, 'oil_texture_src' 0x140b64188 -> [hf+0x68] dflt 0, 'oil_texture_dst' 0x140b64178 ->
   [hf+0x6c] dflt 1, 'oil_texture_upl' 0x140b641a0 -> [hf+0x70] dflt 2 (all via 0x1408f3920). Neighbours
   3125f0 terrain_height_sample_at_pos_wrap (G row stands) + 3122b0 falloff (G row stands) endorsed-inside.
   Recorded as offset facts only -- NO new struct minted this session (hf type B-owned; E claims offsets). */
/* --- session 361 additions: trade-object inspector leaves + variant-B apply thunk (record-only, no struct minted) ---
   The 3375B trade registrar host 0x1402b6c20 (idx5999, owners=[] strict pre-session,
   qword home 0x140b68408 = {2b6c20, 0x14008fce0}) + UI-scene variant-B ctor 0x1402a2500
   (2161B idx5746, owners=[]) walked s361 (e361_scan.py sec A-G + objdump bodies
   e361_2b6c20_full.txt / e361_2b6c20_head.txt / e361_2a7bf0_full.txt / e361_2a2500_head.txt /
   e361_ctx_5e6940_hf30.txt / e361_leaf_2b6bb0_bc0_bd0_be0.txt / e361_leaf_2a7a90_aa0.txt /
   e361_2ad2b0_full.txt). NONE touches the heightfield six (312a90/312ca0/313010/313370/
   314080/314470) in body -- trade/UI registrar leaves only. E records the field offsets
   only; host types are trade-lane / UI-scene-lane (B/F/G decide layouts).
   0x1402b6c20 trade_object_inspector (3375B idx5999, unw 0x140c2cacc): qword home is a
   one-entry vtable-ish pair {0x1402b6c20, 0x14008fce0 noop} @0x140b68408 (next qword is string
   bytes, not code) -- the registrar itself, not a method table entry. Raw outgoing (real legs
   objdump-verified at leaf windows; phantoms are lea disp32 fields): 17ca10 x40 + 9a1120 x40
   (str16 tmp build/copy per named-arg leg) + 2a4550 x33 (named-arg register) + 2a64e0 x4
   (getter/setter-pair register) + 2a5e90 x2 (byte-flag register) + 2a5750 x1 (str register) +
   2a7bf0 x1 (common-fields prologue). Key table in order (lea-verified s361, sec D):
   'type' 0x140ae2564 (via 2a7bf0 prologue @2b6c39) + 'fast travel'/'vista from'/'vista to'/
   'position'/'Loot'/'NPC'/'vehicle spawn'/'map label'/'fuel purchase' (all via 2a4550 named-arg
   legs, edx ascending) + 'Icon' 0x140b5fcc8 -> [obj+0x20c] int32 via 2a64e0(r9=&2b6060, r8=&2b6bb0)
   @2b6fdc + icon-kind enum values 'None'/'Cross'/'Wreckage'/'Terminal'/'Military'/'Heritage'/
   'Oil Rig'/'Industrial'/'Hospital'/'Science'/'Airport'/'Coastguard'/'Lighthouse'/
   'Hospital Ship'/'Refueler Plane'/'Ore'/'Ingot'/'Fish'/'Dollar' (all via 2a4550 on the Icon
   register) + 'is in ocean' 0x140b5fed8 -> [obj+0x210] byte via 2a5e90(r9=&2b6c00, E s355) @2b762c
   + 'string data' 0x140b5ff00 -> [obj+0x218] str via 2a5750(r9=&2b5f10) @2b768b
   + 'loot type' 0x140b5fef0 -> [obj+0x208] int32 via 2a64e0(r9=&2b6bd0, r8=&2b6bc0) @2b76ea
   + 'crate floating'/'chest sinking' (2a4550 on loot register) + 'Fluid Type' 0x140afa058 ->
   [obj+0x228] int32 via 2a64e0(r9=&2b6bf0 E s353, r8=&2b6be0) @2b77ea + 'Diesel'/'Jet Fuel'/
   'Crude Oil' (2a4550) + 'is fluid trade sell' 0x140b5ff38 -> [obj+0x22c] byte via 2a5e90
   (r9=&2b6c10, E s355) @2b793c. NO heightfield-six callees. Host NOT minted s361 (trade-lane
   decides -- E claims leaf labels only).
   NOENTRY leaves in the 2b6b8c..2b6c20 gap (prev 2b68c0 ends 2b6b8c, next 2b6c20):
   2b6bb0 get [obj+0x20c] int32 (mov eax,[rcx+0x20c]; mov [rdx],eax), 2b6bc0 get [obj+0x208],
   2b6bd0 set same slot (mov edx,[rcx+0x208]), 2b6be0 get [obj+0x228], 2b6bf0 set same slot
   (E s353 volcano_particle_effect_set_int32 -- SAME offset, DIFFERENT host type; do not merge),
   2b6c00 set byte [obj+0x210] (E s355), 2b6c10 set byte [obj+0x22c] (E s355).
   0x1402a2500 variant-B property-entry ctor (2161B idx5746, owners=[]): stores apply-pointer
   triple [node+0x80]=arg6 / [node+0x88]=&2a7aa0 / [node+0x90]=arg8 @2a2546-5f -- the variant-B
   apply slot. Sibling 0x1402a7a90 double3 apply (E s355, [node+0x90] in 2a1570 variant-B ctor)
   is the double3-store twin in the OTHER variant-B ctor; 2a7aa0 is the float36->double36 widen
   thunk (add $8,%rcx; jmp 0x1401796e0 float36_to_double36_matrix, E/I rows stand) -- do not merge.
   0x1402a7990 'parent id' str setter (253B idx5803, owners=[]) endorsed-inside only:
   F row (character_slot45_build_ui_fields 2a7bf0) already names it the +0x128/'parent id'
   str16 setter (uppercase-convert @2a7a00-15, reserve 17ca10 x2 + copy 9a1120 x2 + free
   9b6ac0 x2, store [rdi+0x128] @2a7a1d) -- E keeps record-only (0 mints), UI lane decides.
   hf+0x30 sibling array (ctor 0x1402ad2b0 ptr_ring_pair_zero_construct B-owned, count 3,
   dtor 0x14008fce0 noop) sighted s361 @5e73b4-d4 in 5e6940: generic zero-pair ctor, no
   terrain key -- record-only close; do NOT mint (B row stands; E does not re-claim).
   Recorded as offset facts only -- NO new struct minted this session (no trade/UI type
   claimed; trade/UI lanes decide layouts). */

/* --- session 362 additions: interactable + tile-marker vtable/destruct/probe heads (record-only, no struct minted) ---
   Four interactable .pdata heads after the s359 family (idx6669-6672: 315520/315a60/315b10/315cd0)
   + three tile-marker heads adjacent to trade host 2b6c20 (idx5997/5998/6000: 2b6760/2b68c0/2b7950)
   walked s362 (e362_scan.py sec A-G + e362_scan2.py sec A2-G + objdump bodies e362_315520_full.txt /
   e362_315a60_full.txt / e362_315b10_full.txt / e362_315cd0_full.txt / e362_315360_ref.txt /
   e362_2b6760_full.txt / e362_2b68c0_full.txt / e362_2b7950_full.txt / e362_leaf_gaps.txt /
   e362_ctx_56d500_315b10.txt / e362_ctx_91ebf0_2b6760.txt). NONE touches the heightfield six
   (312a90/312ca0/313010/313370/314080/314470) in body -- tile/object exchange + probe heads only.
   E records the field offsets only; host types are tile-def (interactable/marker) lane (B/F/G decide layouts).
   0x140315520 interactable_serialize_exchange_v2 (1132B idx6669, unw 0x140c34bc8): vt 0xb18870 [+0]=315520.
   Head call 2a7400 (slot42 serialize, F/I rows stand) @315548. Legs (mode [ctx+0x20] 0=xml / 1=stream):
   'size' float[3] +0x200 via 1911f0 @3155b6 (stream-12B arm @3155c2-d0); 'target_object_id' -> +0x240 str via
   8f7410 @31563a; 'label' -> +0x258 str via 8f7410 @315687; int32 +0x268 via 940a50 @3156c8; int32 +0x26c
   via 940ca0 @31574e; byte +0x270 'is_purchased' via 192ce0 @3157db; byte +0x271 'is_ignore_purchased' via
   192ce0 @315876; tail pos-sync float[3]+0x200 *0.5f [0x140bb413c] xorps -0.0 [0x140bb6380] -> double[3]
   +0x210/+0x218/+0x220 + float halves +0x228/+0x230/+0x238 @3158de-964. Write-arm twin of 315360 (190a90
   read) -- do not merge.
   0x140315a60 interactable_parent_attach_and_flag (161B idx6670, unw 0x140bf87f0): vt 0xb18870 [+1]=315a60.
   Body: 2a7670 slot43 publish (D/F rows stand) @315a70; if [obj+0x248]!=0 [obj+0x250]=vcall slot0(parent) @315a8e;
   if [obj+0x1e0]!=0 vcall slot0 + [rax+0x60] gate copy byte [rax+0x270]->[obj+0x1e8] @315ac5-cc; elif
   [obj+0x26c]==3 [obj+0x1e8]=([obj+0x270]==0) @315add-f0.
   NOENTRY gap leaf 0x140315990 (gap 315990..315a60, qword @0xb18890 vt slot4 [+0x20]): stream-serialize of
   bytes [obj+0x270] @315990-9ee + [obj+0x1e8] @3159fe-a2d via stream r8 {cur+8 rem+0x10 mode+0x14} -- beside
   minted 315520/315a60/314e60 in same table.
   0x140315b10 interactable_ring_probe_append (380B idx6671, unw 0x140c34c04): E8x2 @56d915 (LEG5 of
   56d500 collect host, E s147 row stands) + @750dfe (740f260 serializer-mode-pass host, B rows stand).
   Body: stack point from ref r8 (movups [r8] + movsd [r8+0x10] + float [r8+0x18] cvtps2pd *10000.0
   [0x140bb49d0] + addsd lanes @315b2f-ba2); probe obj {[rsp+0x48..] point, [rsp+0x100..] double[3] from
   elem +0x210/+0x218/+0x220, zero sentinel}; call 1873a0 @315c11 (NOENTRY probe -- sighted only, no row);
   if al: grow 8e14a0 max(2cap,0x20) @315c37, slot div @315c57, append {elem@+0, score [rsp+0x44] @+8} 16B
   @315c43-68. NOENTRY thunks in gap 315c90..315cd0: 315c90 jmp *[vt_obj250+0x108] (qword @0xb18828)
   + 315cb0 jmp *[vt_obj250+0x110] (qword @0xb18830) -- forwarders to [obj+0x250] target vtable slots,
   distinct slots, do not merge.
   0x140315cd0 interactable_destruct_body (121B idx6672, unw 0x140c34c1c): vt 0xb18720 [+0]=315cd0 slot0
   (COL 0x140bef030 per spawn 315d50 s149). Body: free [obj+0x258] @315cf7 + zero +0x260; free [obj+0x240]
   @315d0f + zero +0x248; call 2a6ef0 @315d1e (destruct common, C rows stand); if flags&1 free 0x280 via 95c65c
   @315d31. Distinct from tile-marker destruct 2b7950 (0x230 + [+0x218] only) -- do not merge.
   0x1402b6760 tile_marker_exchange_read (348B idx5997, unw 0x140c2ca64): E8x2 in 91ebf0
   (exchange_tile_markers, E row SYMBOLS-E:46: tag tile_markers elem 2b6760 container +0x180). Body:
   2a7160 common-fields @2b6783 (E s157 rows stand); 'marker_type' +0x200 via 93f5d0 @2b679d (E s225);
   'is_in_ocean' 0xb5fbe8 -> byte +0x210 via 192ce0 @2b67bb; '' temp then 'string_data' 0xb5fbd8 -> str
   +0x218 via 190a90 @2b6815; 'icon' +0x20c via 93f820 @2b6843 (E s225); if marker_type==9: 'loot_type'
   +0x208 via 93fa70 @2b6865 (E s226); elif ==14 (0xe): 'fluid_type' +0x228 via 93fcc0 @2b687e (E s226)
   + 'fluid_is_sell' 0xb5fc10 -> byte +0x22c via 192ce0 @2b689c.
   0x1402b68c0 tile_marker_serialize_exchange (716B idx5998, unw 0x140c2ca98): vt 0xb683f0 [+0]=2b68c0
   [+1]=2a7670 [+2]=2a77a0 [+3]=2b6c20 (trade inspector host s361). Body: 2a7400 @2b68e3; mode-gated legs
   'marker_type' +0x200 via 93f5d0 @2b6912; 'is_in_ocean' -> +0x210 via 192ce0 @2b69a2; 'string_data' ->
   +0x218 via 8f7410 @2b6a3f; 'icon' +0x20c via 93f820 @2b6a81; if ==9: +0x208 via 93fa70 @2b6b16.
   Write-arm twin of 2b6760 -- do not merge. NOENTRY leaves in gap 2b68c0..2b6c20: 2b6b90 get [obj+0x200]
   / 2b6ba0 set same slot ('type' pair, lea x4 each incl 2b6c20 + 3166f0 + 513e50 + 5167a0 hosts).
   0x1402b7950 tile_marker_destruct_body (87B idx6000, unw 0x140c2b97c): vt 0xb682a0 [+0]=2b7950 slot0
   (COL 0x140bf46a0 TD .?AUc_scene_object_tile_marker@@ per spawn 2b79b0 s152). Body: free [obj+0x218]
   @2b7970 + zero +0x220; call 2a6ef0 @2b7981; if flags&1 free 0x230 via 95c65c @2b7994.
   Recorded as offset facts only -- NO new struct minted this session (no interactable/marker type claimed;
   tile-def lane decides layouts). */
/* E s363 addendum (record-only offset facts -- NO new struct minted this session;
   tile-marker/render lane decides layouts. Prefix cmp-verified vs e363_types_preappend_backup.h.)
   0x1402b7ba0 tile_marker_ring_draw_pulsed (144B i6002 unw 0x140c2cca4; LOGICAL with
   2b7c30 loop 1062B i6003 + 2b8056 epilogue 102B i6004 -- chunks endorsed-inside):
   ring {buf@+0, cap@+8, head@+0xc, count@+0x10} (divl slot walk @2b7cc0-cd1);
   elem {+0x200 int32 marker_type, +0x204 float} (s362 2b6760/2b68c0 legs);
   argmap rcx=ring rsi, rdx=ctx r15, r8=arg r12, r9=sel r14 (caller 5691bb
   @569694-6a4: rcx=rsi+0x180, rdx=r15, r8=r14, r9=r13 -- note r8/r9 swap vs
   2b7ba0 spill order r12=r8/r14=r9; both recorded verbatim).
   Pulse: xmm8 = (sinf(time_ms*0.01f)>=0 ? 1.0f : 0.0f) [0x140bb3dd8=0.01f,
   0x140bb434c=1.0f]; highlight lerp factor 0.75f [0x140bb4230].
   Type colours (ARGB, jump table @2b8084, types 1..14): 1:ffffff80 2:ff64ff00
   3:ffff8000 4:ff0080ff 5:ffff0000 6:ff00c8ff 7:ff0078ff 8:ff05e61e 9:fffa0fa5
   10:ffb942f4 11:default(ffffffff @2b7cea) 12:ff7d0042 13:ff7d4200 14:ffff00ff;
   types 0/11 (0/0xb) divert @2b7cd9-df to 2b7e8d matrix-draw branch.
   Draw callees (NOENTRY sighted, lane decides): 1c2ee0 + 1c29a0; 17a260
   matrix4_mul_compose (B/H/I/J rows stand).
   0x1401873a0 mat_point_transform_if_overlap (16B head i3244 unw 0x140c0abd0;
   LOGICAL 1873a0..187573 chunks i3244/i3245/i3246/i3247/i3248 endorsed-inside):
   mat8x3-double {rows +0..+0x70, boxA@+0x80} x box {pt@+0, pt2@+0x18} x pt
   {double[3]@+0, float[3]@+0x18} -> pt in place iff aabb_overlap (187280,
   D row); helpers 17a3e0 transform_vec3d (E row). Sibling 187580 point-in-box
   sighted only. Mis-address correction: 0x14001873a0 does not exist.
   Recorded as offset facts only -- NO new struct minted s363. */
/* --- session 364 additions: 187xxx geometry-probe heads (record-only offset facts; NO new struct minted) ---
   Four heads walked s364 (e364_scan.py + objdump bodies e364_187580_full.txt / e364_187600_full.txt /
   e364_1878e0_full.txt / e364_187a00_full.txt):
   0x140187580 mat_point_in_box_bounds (127B i3249 unw 0x140bfb0f0): mat-box {min@+0x80/+0x88/+0x90,
   max@+0x98/+0xa0/+0xa8} x pt double3; sole caller 751d70 @758662 (rcx=[rbp+0x2a40], rdx=&[rbp+0x10]).
   0x140187600 obj_ray_frame_sphere_probe (730B i3250 unw 0x140c0ac2c): frame {center double3@+0,
   axisA f@+0x18, axisB f@+0x1c, axisC f@+0x20} x box {pt double3@+0, radius2 f@+0x18} -> out {hit
   double3@+0, normal float3@+0x18, radius f@+0x24}; consts 4.0 [0x140bb4728] / 0.5 [0x140bb4580];
   12 collect sites in 56d4e0 folded owner (E s147) + 4557ac/7f1400 outside.
   0x1401878e0 plane_segment_project_hit (274B i3251 unw 0x140c0ac64) + 0x140187a00 _f (227B i3252
   unw 0x140c0ac7c): plane/seg dir/outhit double3; eps guard FLT_EPSILON [0x140bb3cdc].
   0x140187193 ray_frame_sphere_hit_full-tail (233B i3242): NO row minted s364 -- folded tail of
   186bd5 body (census x0; store shape {hit@+0, tag@+0x18 r9, flag -1.0f@+0x20 [0xbf800000], score@+0x24}
   in predecessor @18713a-46 vs 187193 routing 1.0f @187254 -- two tails, do not merge).
   Recorded as offset facts only -- NO new struct minted s364. */
/* --- session 365 additions: OBB probe heads (record-only offset facts; NO new struct minted) ---
   Two heads walked s365 (e365_scan.py + objdump bodies e365_186ba0_18727c_full.txt / e365_187af0_full.txt):
   0x140186ba0 obb_segment_closest_hit (53B head i3240 unw 0x140c0ab74; LOGICAL 186ba0..18727b chunks
   i3240/i3241/i3242 endorsed-inside): obb box {lo double3 @+0/+8/+0x10, hi @+0x18/+0x20/+0x28} x seg
   {endpoints double3 @+0..+0x28} -> out {hit double3@+0, tag@+0x18, flag +-1.0f@+0x1c/+0x20, dist f@+0x24};
   init [r8+0x24]=0x7f7fffff @186bda, xmm8=FLT_MAX [0x140bb4e4c], r9d=0 @186bae; 6 plane legs
   (-1.0f: @186cfc/186f1b/18713e; +1.0f: @186df7/18701c/187254 -- two tails, do not merge).
   0x140187af0 obb8_centre_from_corner_set (1896B i3253 unw 0x140c0ac88): 8 corners double3 @+0x00..+0xa8
   stride 0x18 -> out {centre double3@+0, radius@+0x18}; consts 0.5 [0x140bb413c/0x140bb4580],
   1.001 [0x140bb4350]; sole caller 66d540 @66d5b9 (rcx=obj+8, out @[rsp+0x28], [rsp+0x40]=1.0f init).
   Recorded as offset facts only -- NO new struct minted s365. */
/* --- session 366 additions: box-segment solver heads (record-only offset facts; NO new struct minted) ---
   Two heads walked s366 (e366_scan.py + objdump bodies e366_188260_full.txt / e366_188610_full.txt):
   0x140188260 box_segment_barycentric_solve (938B i3254 unw 0x140c0accc): box edges double3 x seg
   {endpoints double3 @+0..+0x28} -> out double3 @r8 + best double3 @r9 + result float in xmm0 at ret;
   Gram guard eps 1e-5 [0x140bb3cf0]; fallback 1.0f [0x140bb434c]; |x| mask [0x140bb6310].
   0x140188610 box_segment_param_solve (904B i3255 unw 0x140c0acfc): box origin double3 {[rcx]..[rcx+0x10]}
   x seg fields @+0..+0x80 -> out hitpoint double3 @r8 {+0/+8/+0x10} + 3 param floats @+0x18/+0x1c/+0x20/+0x24;
   cross-Gram eps 1.19e-07 [0x140bb3cd8]; al=1 pass / al=0 fail; 7 caller sites (52ef40 pair + 74f260 proven).
   Recorded as offset facts only -- NO new struct minted s366. */
/* --- session 367 additions: stream-context C-string exchange head (record-only offset facts; NO new struct minted) ---
   One head walked s367 (e367_scan.py + objdump body e367_188e10_logical_full.txt):
   0x140188e10 stream_exchange_cstring (236B head i3262 unw 0x140bf9458; LOGICAL 188e10..188f38 chunks
   i3262/i3263/i3264 endorsed-inside): stream {cursor@+8, remaining@+0x10, mode@+0x14} x str16
   {buf@+0, len@+8, cap@+0xc}; mode==0 read (17b550 init + per-byte NUL loop @188e70-ecd), write arm
   188efc (len+1 guarded memcpy 9a1120 @188f17); 3 caller sites (3174e0 x2 + 941140 x1).
   Chunk verdicts (NOT minted s367): 188a43/188ac8 are mid-body chunks of anchored 1889c0
   net_stream_exchange_string16 (logical 1889c0..188b4c); 188c7a/188d50 are the read/write arms of
   anchored 188c60 stream_read_two_vec3f_to_doubles (logical 188c60..188e0d). Gap helpers 188b50
   (64B copy, E s97 row net_stream_block_copy_40 stands) + 188bb0 (128B copy, A/E/F/H/I rows stand)
   sighted s367, no new row. Recorded as offset facts only -- NO new struct minted s367. */
/* --- session 368 additions: tile-marker ring-append + UI-scene setter/ctor heads (record-only offset facts; NO new struct minted) ---
   Four heads walked s368 (e368_scan.py + objdump bodies e368_2b81b0_full.txt / e368_2a7890_full.txt /
   e368_2a7ab0_full.txt / e368_2a2500_full.txt + host ctx dumps):
   0x1402b81b0 tile_marker_bullet_ring_append (2917B i6006 unw 0x140c2cd2c): ring {buf@+0,cap@+8,head@+0xc,
   count@+0x10,guard@+0x18} elem 0x120B; 1.0f (rsi imm) init at +0/+0x28/+0x50/+0x78/+0x90/+0xb8/+0xe0/+0x108;
   sole caller 790850 @793944 (rdx=rcx+0x64d0, rcx+=0x4cc8).
   0x1402a7890 ui_scene_prop_name_str_set_lower (253B i5802 unw 0x140c2ac14): dest str16 buf@+0x110,len@+0x118;
   A-Z->a-z temp loop; registered for key 'name' (0x140ae2764) at 2a7bf0 @2a7c34-5f (+abe10/4f3d40/513e50 twins).
   0x1402a7ab0 ui_scene_prop_purchase_id_str_set_lower (253B i5804 unw 0x140c2ac14): byte-twin, dest buf@+0x1d8,
   len@+0x1e0; key 'purchase interactable id' (0x140b5d8f8) at 2a7bf0 @2a7d80-dab. Sibling 2a7990 (position,
   +0x128 dest) sighted via lea @2a7ca9, NOT walked -- gates s369.
   0x1402a2500 ui_scene_variantB_ctor_alloc_fields (2161B i5746 unw 0x140c2a098): vtbl stores @+0x00, apply-thunk
   ptr 2a7aa0 @+0x88, alloc 0x60 block (vtbl 0xb69120, flag $1 @+0x24); sole caller 2a63d0 @2a6468 (host record-only).
   Band 189200..18b040 verdicts (NOT minted s368): 1894fd (60B) is the tail chunk of anchored 1894a0
   mm_server_browser_format_server_address (logical 1894a0..18953e, %u.%u.%u.%u:%i); 189539 (5B) epilogue
   chunk endorsed-inside; 18aca0/18acf0/18ad20/18ad70/18ada0/18adf0 are network-callback dtors (qword-vtable
   homes 0xb7aa70/0xafdae0/0xb9.. , slot-shape [rcx]=vtbl + testb $1,+8 + optional 95c65c free) -- A/H lane owns;
   18afdc (100B) + 18b040 (11B) are the body/epilogue chunks of anchored 18afc0 close_notify (logical
   18afc0..18b04b) -- chunk-mint trap, do NOT mint. Recorded as offset facts only -- NO new struct minted s368. */
/* --- session 369 additions: setter twin + tile-marker sun/clock heads (record-only offset facts; NO new struct minted) ---
   Three heads walked s369 (e369_scan.py + e369_probe2.py + objdump bodies e369_2a7990_full.txt /
   e369_2b8d20_full.txt / e369_2b8d80_full.txt / e369_2b9010_full.txt + host ctx dumps):
   0x1402a7990 ui_scene_prop_parent_id_str_set_lower (253B i5803 unw 0x140c2ac14): dest str16 buf@+0x128,len@+0x130;
   A-Z->a-z temp loop; registered for key 'parent id' (0x140b5d850) at 2a7bf0 @2a7c8c-b7 (lea r8=&[rdi+0x128]).
   Setter family for host 2a7bf0 now COMPLETE (name 2a7890 + parent id 2a7990 + purchase id 2a7ab0, all E rows).
   0x1402b8d20 tile_marker_sun_info_get (95B i6007 unw 0x140c2cd98) + 0x1402b8d80 tile_marker_sun_angle_sample
   (478B i6008 unw 0x140c2cdb8): shared process-global TLS struct @0x140cff658 (24B {vec3 f64@+0x00, f64@+0x10}
   + byte flag @+0x18 per host cmpb [rax+0x18] @412493), lock word @0x140d030b4; 95c818/95c7b8 miss-init via
   -1 sentinel; 2b8d80 miss-path math (/40000.0, *0.01, clamp [0,1], +138750.0 wrap, sqrt via 9db3e4).
   LATENT INDEX BUG in 2b8d80 first lock: ebp=4 set @2b8daf but 2nd lock cmp (%rdi,%rbp,1) @2b8e14 after
   rbp:=296940 retval @2b8e76 -- slot index garbage on that path (recorded s369, no patch proposed).
   0x1402b9010 tile_marker_clock_state_init (94B i6009 unw 0x140bf87f0): 0x20B block {qword $1@+0x00, +0x10=5,
   +0x14=0x7f0 (2032), +0x18=arg edx, +0x08=(int)([296940]*3600*0.5f)}; hosts 5e7b20 @5e7c0a + 5f5c40 @5f5cf6.
   NOENTRY gap helpers (NOT minted -- no .pdata entry, containment None): 2a7aa0 9B thunk {add $8,%rcx; jmp 1796e0
   float36_to_double36_matrix (rows stand)} at 2a7aa0..2a7aa9 (lea-registered @2a254d in ctor 2a2500, E row stands);
   2a7bb0 53B flag helper {mov [rcx+0x1ec],%r9d; test r8b; bts edx / btr edx} at 2a7bb0..2a7be4 (lea @2a7dee in
   host 2a7bf0, stored [rsp+0x20] for 2a5ab0 legs 'halloween only'/'christmas only' @2a7e0b/@2a7e65). Recorded as
   offset facts only -- NO new struct minted s369. */
/* --- session 370 additions: tile-marker clock fraction pair (record-only offset facts; NO new struct minted) ---
   Two heads walked s370 (e370_scan.py + objdump bodies e370_2b9200_full.txt / e370_2b9250_full.txt + 5+1 host ctx dumps):
   0x1402b9200 tile_marker_clock_day_progress_frac (64B i6011 unw 0x140bf87fc): float getter {[clock+0x08] ms-accum /
   float((int)float(settings_day_length*3600))} -- reads clock+8 (mov @2b920e) + clock+0 tick_scale never read here;
   denom = settings dword at 296940() imul $0xe10 @2b921f then float round-trip cvttss2si @2b922a trunc.
   Hosts: 3c72c0 @3c8ee2 (rbx clock) + 6be1b0 x3 @6bed7f/@6c7605/@6c96bc (render traversal; x*2pi+sin legs via
   [0x140bb4830 f32 pi]) + 7a2e40 @7a4038 (lea [rdi+0xbaeb8] -- ANCHORED clock offset per SYMBOLS-G:134 2b9070 row).
   0x1402b9250 tile_marker_clock_accum_set_from_frac (59B i6012 unw 0x140bfa978): inverse setter
   {[clock+0x08] = (int)(float(settings_day_length*3600) * frac_xmm1)} (imul @2b9269, mulss xmm6 @2b9274,
   cvttss2si @2b927d, store @2b9282); sole host 855e20 @8593ae with rcx=lea [r15+0xccf78], xmm1=[rsi+0x10]
   (gate: singleton [+0x32] @85938d + [r12+0xa2] @859393 -- s370 ctx only; +0x32/+0xa2 semantics owned by A lane).
   Clock block layout (carried, now closed both directions): +0x00 tick_scale (2b9070 imul @2b9094) / +0x04 delta-accum /
   +0x08 ms-accum (2b9200 numerator / 2b9250 target / 2b9010 init) / +0x0c days / +0x10 months(5) / +0x14 years-leapbyte
   (2b9010 init @2b9044 0x7f0) / +0x18 arg dword (2b9010 @2b901c). NOENTRY gap byte-check s370:
   2b9240..2b9250 16B = {mov [rcx+0xc]=edx @2b9240, mov [rcx+0x10]=r8d @2b9243, mov [rcx+0x14]=r9d @2b9247, ret @2b924b}
   + 4x int3 -- a 12B days/months/years setter epilogue tail, NO .pdata entry, NOT minted (chunk-mint guard s367/s368/s369);
   2b928b..2b9290 5x int3 pad. Recorded as offset facts only -- NO new struct minted s370. */
/* --- session 371 additions: clock string formatters + pool/solve heads (record-only offset facts; NO new struct minted) ---
   Four heads walked s371 (e371_scan.py + objdump bodies e371_2b9870_full.txt /
   e371_2b9de0_full.txt / e371_2b9f20_full.txt / e371_2b9fb0_full.txt + host ctx dumps):
   0x1402b9870 format_clock_date_dmy_string (1392B i6014 unw 0x140c2cedc): date builder on the 2b9010 clock block --
   3x pw_str16_format_int (17c3a0) '%d' of [clock+0xc]+1 @2b98a6-b6 (days, 0-based to 1-based), [rbx+0x10]+1 @2b98bc-cc
   (months), [rbx+0x14] @2b98d9-e0 (years, no +1); '/' (0x140b851a4) joins + zero-pad loops (cmpl $4 len @2b9b32) +
   result -> out str16 r12 (zero/17b550 @2b9ccc-d8, appends @2b9ce4-d1b), ret rax=r12. Sole host serializer_b 7425a0
   @749012 rcx=[r15]+0xbaeb8 (anchored clock offset) @749020; output copied into a 0x20B save-node (frac float @+0x18
   via the 2b9200 inline maths @749032-62). DIFF vs anchored 2b9290 format_elapsed_time_hms (C rows stand): magic-divide
   H/MM/SS + 4x crt_snprintf (923b0) -- distinct, do not merge, do not re-mint 2b9290.
   0x1402b9de0 format_clock_fraction_hhmm_string (303B i6015 unw 0x140c2cfb8): HH:MM from day-fraction xmm1 -- clamp
   [0, 0.9999899864) (comiss @2b9e0d-24, const [0x140bb4348 f32 pefile s371]); hours=floor(frac*24.0 [0x140bb4b64]) @2b9e27-37,
   mins=floor(rem*60.0 [0x140bb4be8]) @2b9e4a-5a (floor_float 9d97d8 x2); 2x pw_str_format_unsigned (17c450) '%02u'
   (0x140b5ff30) + ':' (0x140b8ca68) join via 17ba80/17b9a0 -> out. Hosts 3d1180 x2 @3d1448/@3d175f with xmm1=[r12+0x418].
   Consumer of the 2b9200 fraction (E s370) -- feed/drain pair, do not merge.
   0x1402b9f20 pool256_elem90_init_all (136B i6016 unw 0x140c2d00c): pool {count@+0, buf@+8, cap@+0x10} -- zero @2b9f34-3a,
   free old buf (9b6ac0 @2b9f4f), cap=0x100 @2b9f58, buf=alloc(0x9000,align 0x10) via 9b6adc @2b9f5f-6e (256*0x90),
   loop i<cap: elem=buf+i*0x90 (lea 9x shl $4 @2b9f82-8a) -> 185f70 elem-init (3x 184fd0 + -1.0f @+0x20/+0x50/+0x80);
   dead je @2b9f3d-44 (cap just zeroed -- recorded, no defect claimed). Registered (lea x2) in ocean_wave_wrapper_ctor
   2bc5e0 @2bc636/@2bc653 with edx=0x18/r8d=0x400 for 95c9f8 arrays at wrapper+0/wrapper+0x6000 -- tension recorded verbatim.
   0x1402b9fb0 stage_frame_barycentric_solve_outputs (1080B i6017 unw 0x140c2d038): pure-math (0 callees) -- stage double3
   @(rdx) x frame r8 {pairs @+0..+0x70, floats @+0x18..+0x8c}; Gram/cross rows @2b9fbe-a0d6, eps guard 1.0e-07 [0x140bb3cd8]
   @2b9fce-e1, inv=1.0f[0x140bb434c]/det @2b9ff0-108, params u/v/w range [0,1] @2ba143/14c/1c5/1d5/1ff; stores world
   double3->[r9] @2ba283-2a8, float3 A->[stack0] @2ba30f-322, float3 B->[stack1] @2ba392-39b; al=1/0. Sole caller chunk
   2be295 @2be86a retry loop. Distinct from 188260/188610 (E s366) -- do not merge.
   NOENTRY gap (NOT minted): 2b9f10 count-getter {mov eax=[rcx+4] @2b9f10; ret @2b9f13} 17B region 2b9f0f..2b9f20;
   pads 2b9fa8..2b9fb0 + 2ba3e8..2ba3f0 8x int3. Band 2b9000..2ba700 now FULLY OWNED (2ba710/2ba7d0/2ba880/2babe0 anchored).
   Recorded as offset facts only -- NO new struct minted s371. */
/* --- session 372 additions: ocean wave eval/fill heads + NOENTRY gap record (record-only offset facts; NO new struct minted) ---
   Three heads + hosts walked s372 (e372_scan2.py + objdump bodies e372_2bcef0_full.txt /
   e372_2bcefe_full.txt / e372_2bcf7e_full.txt / e372_2bd0f0_full.txt + chain e372_chain_2bcef0_2bd095.txt
   + gap e372_gap_2b8f5e_2b9010.txt + hosts e372_3d1180_full.txt / e372_2be295_full.txt):
   0x1402bcef0 ocean_wave_spectrum_eval_step_first (14B i6027 unw 0x140c2d2b8): PROLOGUE FRAGMENT only
   {mov rax,rsp @2bcef0; sub rsp,0x98 @2bcef3; movaps xmm7 @2bcefa} then falls into i6028. Chain body:
   i6028 2bcefe (128B unw 0x140c2d2c4): stacked pair {x=[rsp+0xb0] @2bcf0e-29, y=[rsp+0xb4] @2bcf16}, len^2
   mulss/addss @2bcf37-41, sqrtss-guard (crt_float_sqrtf 9db3e4 @2bcf59), len<1.0e-07 ([0x140bb3ce0 f32 pefile s372])
   -> xorps xmm7 + jmp 2bd095 guard @2bcf6e-71; else movss [rbx+0xc010] @2bcf76 falls into i6029.
   i6029 2bcf7e (279B unw 0x140c2d2e4): [rbx+0xc014] @2bcf97, sqrtss-guard @2bcfbc-cc (9db3e4), xmm0=-1.0f
   [0x140bb50b0 pefile s372] @2bcfd5, divss legs @2bcfdd-fff (x/sqrt, y/sqrt, [rbx+0xc000] load @2bcff1), divss/d? @2bd01f,
   maxss/mulss @2bd023-27, crt_expf 9d9480 @2bd02b/@2bd07a x2 (symbols.txt:10138+E:4118), *0.001f [0x140bb3d78] @2bd030/45,
   xorps sign-mask [0x140bb6380] @2bd04e, [rbx+0xc004] multiply @2bd062, mulss @2bd091 -> 2bd095.
   i6030 2bd095 (44B unw 0x140c2d300) + i6031 2bd0c1 (40B unw 0x140c2d310): shared epilogue mulss [0x140bb413c] @2bd095,
   restore [rsp+0x90]/xmm11/xmm12/xmm6 @2bd0a0-b7, ucomiss ja @2bd0bf -> sqrtss @2bd0c4 or tail-jmp 9db3e4 @2bd0e4, ret @2bd0d4.
   Host 2bd350 (owners=[] strict s372 sec A) calls 2bcef0 @2bd435 (packed pair via unpcklps @2bd428-30, rcx=rdi) and @2bd471
   (negated pair, reads [rsi+0xc07c] @2bd455) -- chunk above the entry head is grid setup, not separately mintable.
   0x1402bd0f0 ocean_wave_table_fill_random_dirs (595B i6032 unw 0x140c2d320): MSEVC LCG imul $0x343fd/add $0x269ec3
   shr $0x10/and $0x7fff @2bd170-9d (rcx from *[rbx] seed), rejection x*x+y*y<1.0f (comiss [0x140bb434c] @2bd1da/@2bd29a),
   crt_logf 9da2b0 @2bd1e4/@2bd2a4 (symbols.txt:10144+E:4121), sqrtss-guard @2bd1f9-207 + @2bd2b1-c7 (9db3e4), scale -2.0f
   [0x140bb5298] + /32767.0 [0x140bb4d94]; 65x65 grid (cmp $0x41 @2bd2f2/@2bd2fe, idx=edi+r15*0x41 @2bd152-60), stride 0x70:
   pair A -> [rbp+0xc078+idx*0x70] @2bd21e-27, pair B -> [rbp+(esi+0x1b8)*0x70] @2bd2d2-ec. Sole host c_holoaudio_state_start
   2bd5a0 (symbols.txt:2993+D:882 stand) @2bd655 (rcx=rsi wrapper, after wrapper field-init stores +0xc018/1c/14/8/4 @2bd5d4-609
   + call 2bd6d0, before call 2bd350 @2bd65f). Distinct from 2bcef0 eval chain (fills, does not eval) and 2b9f20 (0x90 pool).
   NOENTRY gap 2b8f5e..2b9010 (178B, NOT minted -- chunk-mint guard): three xmm0-in/xmm0-out chunks with NO .pdata entries --
   (a) 2b8f60 clamp-frac: divsd/40000.0 [0x140bb4a08 f64=40000 pefile s372] @2b8f60, cvtsd2ss @2b8f70, 1-frac subss
   [0x140bb434c=1.0f] @2b8f68-77, clamp [0,1] comiss @2b8f7e-88, rets @2b8f8b/@2b8f8f; called x3 from 40f3a0 @412485/@41298d/@412ff8
   (movsd [rbp+0x18]/[rbp] -> xmm0, mulss result, then 2b8d20 sun-info byte gate) -- contexts e372_ctx_140412485_gap2b8f60.txt
   SHA 641b00a2 + e372_ctx_14041298d_gap2b8f60.txt SHA 740a7642 + e372_ctx_140412ff8_gap2b8f60.txt SHA 915789cf.
   (b) 2b8f90 secs->frac: comisd vs 40000 @2b8f90, jbe else xorps+ret @2b8f9a-9d, cvtsd2ss @2b8fa1, *2.241e-05 [0x140bb3d00]
   subss from 1.0f @2b8fac-bc, jmp crt tail 9bdfc0 @2b8fc8; called x1 @3f5ef7 (movsd [-0x38](rbp) -> xmm0).
   (c) 2b8fd0 29-scale: cvtsd2ss @2b8fd6, maxss vs 0 @2b8fe2, *0.001f/-1.0f [0x140bb50b0] @2b8fe6-ff6, /29.0 [0x140bb4b88]
   +add [0x140bb4b98] @2b8ffa-ffe, ret @2b9006; called x1 @3f3c1c (xmm0=xmm0-[-0x38](rbp) diff). Pads 2b8f5e-60/8fcd-d0/
   9007-10 int3. Recorded as offset facts only -- NO struct minted s372. */
/* E s373: 2a7000..2a9000 leftover band + ocean hosts (comment-only, no struct minted).
   Logger-base family (vtable 0x140b63be8, qword home 0x140b63be8):
   0x1402a8190 c_scene_logger_base_ctor (157B i5811 unw 0x140c2ad14): [obj]=lea 0x140b63be8 @2a81a7-ae;
   +0x08/+0x10/+0x18 zero @2a81b3-ba; str16 @+0x10 (17ca10 @2a81c5 + 9a1120 empty @2a81dc)
   and @+0x20 (17ca10 @2a81f1 + 9a1120 @2a8208); +0x30/+0x38/+0x40 zero @2a820e-16. Called x26
   (13x fn 0x14088ba90). Derived ctor 2a8ea0 stamps 0x140b73b60; 4600e0 stamps 0x140b96ff8.
   Tagged-dtor legs 2a8340 (0x48) / 2a8fb0 (0x58) re-stamp 0x140b63be8 then free +0x10/+0x20 (+0x48@2a8fb0).
   NOENTRY setters 2a8400 {mov %dl,0x218(%rcx) ret} / 2a8410 {movss %xmm1,0x21c(%rcx) ret} -- NOT minted (no .pdata).
   Volcanic fields (obj+0x200 str16, +0x208 len-copy, +0x210 zero, +0x218 bool, +0x21c float):
   2a8420 serialize (355B i5816, keys file_name/is_volcanic_additive/additive_factor) x2 from 91ab30;
   2a8590 deserialize (535B i5817, qword 0x140af14a8) -- S373 NOT minted (fallthrough-adjacent, staged s374);
   2a87f0 UI-build (234B, 'Is Volcanic Additive'/'Additive Factor' + lea 2a8400/2a8410) -- s373 record-only
   (qword home 0x140af14c0, E8x0 -- no direct caller; byte leg via scene_property_entry_create_c 2a5e90).
   2a88e0 dtor (102B, qword 0x140af1358, slot0 of spawn_construct per s155 row) -- s373 record-only.
   Ring-dispatch legs: 2a8ba0 (116B, *0x158 virtual per elem, E8x2 565420/8149c0) + 2a8c20 (100B,
   2104f0 drain + tail-jmp 89da60, E8x2 56d2a0/8153b0) + 2a8cc7 (438B body-block, E8x0 -- NOT minted s373).
   Ocean hosts (s372 queue (ii) closed s373 for 2bd350; 2bd6d0 record-only):
   2bd350 ocean_wave_grid_eval_all (591B i6033 unw 0x140c2d350): 0x41x0x41 loop, xmm12=3.90625
   [0x140bb48f0], xmm14=32.0 [0x140bb4b9c], xmm15=2pi [0x140bb49d8] (pefile s373); 2x 2bcef0 calls
   @2bd435/@2bd471 (unpcklps pack @2bd428-30), stores +0xc068..0xc074 (+flag leg +0xc040../+0xc088.. @2bd4c9-530).
   Hosts: 2bd5a0 @2bd65f (flag unset) + 2bec70 @2bef7e {rcx=rbx, edx=0 @2bef61 -- flag=0 leg} (ctx SHA 21561564).
   2bd6d0 (554B i6035 unw 0x140c2d398, E8x1 from 2bd5a0 @2bd617): 6x loop (r15=6 @2bd6fb) building FFT index
   tables at [rcx+0x7f8b8] (lea @2bd6e9): 20ff20 per-octave init @2bd714-27, alloc 9b6adc @2bd780,
   triangular index fill @2bd7a0-827, 95ca68 node @2bd841-46, 8f4750 @2bd89f -- RECORD-ONLY s373 (no mint;
   stage s374 IF ocean lane wants it). Fallthrough fragments NOT minted s373:
   2a70ca (25B tail rets from 2a6fec), 2a76bd (163B, next_gap=0 into 2a7760), 2a7760 (64B copy loop),
   2a77e3 (139B, next_gap=0 into 2a786e), 2a786e (27B epilogue), 2a7e80 (52B dtor, qword home 0x140b63a30
   vtable-slot member -- scene lane owns), 2a7ec0 (261B transform, E8x5 all fn 2a8001 -- chunk of the
   2a8001/2a7fd0 quicksort-ish ring, STAGED s374), 2a816f (21B split-tail of 2a8001, next_gap=12),
   2a8230 (189B, E8x2 88b310/88ba90 -- staged s374), 2a82f0 (77B, E9x37 NOENTRY host -- phantom class,
   record-only), 2a83b0 (69B qword 0x140af14b0, tail-jmp 20f8a0 -- scene lane), 2a87b0 (53B double-call
   21b7f0, qword 0x140af14c8 -- scene lane), 2a8c90 (55B prologue of 2a8cc7 chunk pair, E8x1 56d500 --
   NOT minted), 2a8e7d (26B epilogue tail of 2a8cc7), 2a8fb0 (129B dtor, qword x3 -- scene lane).
   Flag-word census UNCHANGED s373: 41 mechanical words, 0 NEW (logger/volcanic/ring/ocean bodies
   walk data fields +0x08..+0x220/+0xc0xx, not flag funclets). (chunk-mint guard s367-s372 holds.) */
/* E s374: transform-quicksort routine + ring-filter chunk + logger copy twin (comment-only, no struct minted).
   Transform routine (ONE logical fn, entry-headed @2a7fd0; fragments 2a8001/2a816f NOT minted):
   0x1402a7fd0 scene_ring_quicksort_by_transform_dist (49B i5808 unw 0x140c2acd4 + 2a8001 366B i5809 unw 0x140c2ace8
   + 2a816f 21B i5810 unw 0x140c2ad04): guard cmp hi,lo jae->2a816f @2a7ff8-ffb; pivot idx=((off+(lo+hi)/2)%cap)
   (divl [ring+0x08] @2a8021) -> dist via 2a7ec0 @2a8033;xmm6; Hoare partition (comiss @2a805e/@2a80a6, inc esi/dec edi
   loops @2a8063-86/@2a80b0-d7); 16B swap movups @2a8100-21; recurse 2a7fd0 @2a814e (stack-hi=edi @2a8141), tail jmp
   2a8010 @2a815b; epilogue ret @2a8183. Host: 88b310 @88b7ea (rcx=lea -0x40(rbp) local ring, rdx=lea 0x2f0(rsi),
   r8=lea 0x30(rbp) query, r9d=0, stack-hi=r9-1 -- ctx SHA 756e75c5). E8x2 total.
   0x1402a7ec0 scene_object_transform_dist_sq_eval (261B i5807 unw 0x140c2acc0) -- HELPER, minted s374 as own head
   (E8x5 all inside 2a8001): *0x130([rcx],&stack20) @2a7ee5 -> double3 {x,y,z}; 3x3 xf from [rbx+0x1c8..0x240]
   rows @2a7f11-77 (m1c8/m1e8/m208/m228; m1d0/m1f0/m210/m230; m1e0/m200/m220/m240), divsd w @2a7f8c-90, cvtpd2ps,
   minus query float2 [rdi]/[rdi+4], sq-sum @2a7fb3-bb -> xmm0. Transform block offsets +0x1c8..+0x240 recorded.
   Ring-filter chunk (ONE logical fn, entry-headed @2a8c90; fragments 2a8cc7/2a8e7d NOT minted):
   0x1402a8c90 scene_ring_collect_overlap_filtered (55B i5824 unw 0x140c2af28 + 2a8cc7 438B i5825 unw 0x140c2af44
   + 2a8e7d 26B i5826 unw 0x140c2af64): prologue cookie @2a8ca5-cb3; guard src-count==0 -> 2a8e7d @2a8cbe-c1; per elem
   idx=(off+i)%cap (divl [rsi+8] @2a8cf7), guard [elem+0x210] chain @2a8d01-17; ref dbl3 = floats [r15+0x18/1c/20]
   *10000.0 [0x140bb49d0 f64 pefile s374] + [r15] @2a8d3d-87; elem mat [rax+0x18..0x40] -> [rbp] @2a8d8d-c4 +
   9a1120 0x80 @2a8dc9; 1873a0 @2a8dfb; append {elem,float@+8} (grow 8e14a0 @2a8e1e, div @2a8e3e) @2a8e4a-4f.
   Sole host 56d500 @56d512 (rcx=tile+0x10 ring -- ctx SHA 8d50bcdc; the factored prelude leg of E s147 collect_all).
   Logger copy twin: 0x1402a8230 c_scene_logger_copy_ctor_from_src (189B i5812 unw 0x140c2ad40): [obj]=0x140b63be8
   @2a824f-56 (base vt KEPT, no overwrite); +0x08=[src+0x120] @2a8259-5f; str16 +0x10 from [src+0x110] (17ca10
   @2a827b + 9a1120 @2a8292); empty str16 +0x20 (17ca10 @2a82a7 + 9a1120 "" @2a82be); *0x130([src]) @2a82ce ->
   +0x30..+0x47. E8x2 {88b310 @88b509 alloc0x48, 88ba90 @88e8a5 alloc0x70 after spawn 2b05e0 -- ctx SHAs 9a54027c/2faffbe3}.
   Volcanic deserialize 2a8590 (535B i5817 unw 0x140c2adf0, qword @0x140af14a8 slot in table af1480..af14c8: 2a70f0/
   2a7130/2a7150/8fce0/8fce0/2a8590/2a83b0/2a77a0/2a87f0/2a87b0 -- pefile s374): E8x0/lea x0, keys file_name/is_volcanic/
   additive via 8f7410/192ce0/8f3de0 (+0x200/+0x218/+0x21c) -- RECORD-ONLY s374 (vtable-slot member; scene lane decides;
   pair of minted serialize 2a8420, same keys, bitfield-gated reads).
   Flag-word census UNCHANGED s374: 41 mechanical words, 0 NEW (transform/ring/logger bodies walk data fields
   +0x1c8..+0x248/+0x08..+0x40, not flag funclets; (chunk-mint guard s367-s373 holds). */
/* E s375: volcanic slot-table ownership resolved (comment-only, no struct minted).
   Table 0x140af1480 is slot37 of vt 0x140af1358 c_scene_object_static_mesh (COL @0x140af1350,
   TD .?AUc_scene_object_static_mesh@@ @0x140cd1b70, CD 0x140bf23e8 -- pefile s375 sec B;
   agrees E s155 vt pin). af1480 region slots37-46: 37=2a70f0 copy-if-valid (62B i5793, qword x18
   slot37 base), 38=2a7130 getter-base (32B NOENTRY gap, qword x30 slot38 base), 39=2a7150 setter-base
   (16B NOENTRY gap, qword x23 slot39 base), 40/41=8fce0 stubs, 42=2a8590 volcanic-deserialize
   (535B i5817, qword x1 static_mesh-only), 43=2a83b0 volcanic-publish (69B i5815, qword x1),
   44=2a77a0 slot44 base (NOENTRY, qword x24; .pdata END artefact of 2a7760 row -- record-only),
   45=2a87f0 volcanic-UI (234B i5819, qword x1), 46=2a87b0 codec-pair (53B i5818, qword x1),
   47+=8fce0 stubs (slot47+ in this vt = stubs per sec B s375 dump to 0x140af17f8 beyond next COL).
   Base-family slot37/38/39 impls shared across 18/30/23 scene-object vtables (sec B s375 lists);
   character vt 0x140b77470 slots38-45 = 2a7130/2a7400/2a7670/2a77a0/2a7bf0 (D s60/s375 agree).
   Volcanic field offsets (static_mesh obj, this+): +0x200 str16 file_name (len +0x208),
   +0x218 is_volcanic_additive bool, +0x21c additive_factor float -- matches e_static_mesh_obj
   lanes s155 (name_buf/name_len/byte218/lane21c); deserialize gated-read arms use stream ctx
   [rbx+0x20]/[rbx+0x24] bitfield + [rbx+0x10]/[rbx+0x18] stream ptrs (2a8590 walk s375).
   Flag-word census UNCHANGED s375: 41 mechanical words, 0 NEW (no flag funclets walked). */
/* E s376: physics-static family band 2a8fb0..2aa1f0 (comment-only, no struct minted).
   Construction-info dtor 2a8fb0 (129B i5828): slot0 of vt 0x140b73b60 (.?AUc_scene_object_construction_info_static_mesh@@ COL 0x140bd9d80),
   vt 0x140b73cf0 (physics_static_mesh), vt 0x140b7e220 (physics_static) -- frees {+0x48->+0x50, base-vt-ptr, +0x20->+0x28, +0x10->+0x18}, 0x58 delete.
   Physics classes: c_scene_object_physics_static vt 0x140b66650 (COL 0x140bd6cb8, TD .?AUc_scene_object_physics_static@@ 0x140cdda00);
   c_scene_object_physics_mesh_static vt 0x140b7ff48 (COL 0x140be50b8, TD .?AUc_scene_object_physics_mesh_static@@ 0x140cdbdb8).
   Shared heads (one .pdata head in both vts): slot0 dtor 2a9930 (free str16@+0x210/+0x218, base 2a6ef0, 0x258 delete);
   slot46 codec 2a98b0 (codec@+8, codec@+0x140, if [stream+0x14]==0 call *0x128 slot37). Other slots single-home per class:
   slot37 2a9830 (static, single-push) vs 2aa120-entry+4-chunks (mesh, per-child loop) -- do NOT merge;
   slot42 serialize 2a9590/2a9e80 + deserialize 2a9680/2a9f70 -- key pair file_name + dword@+0x220 + bool@+0x250
   ('is_kinematic' 0x140b5dc90 vs 'is_volcanic' 0x140b5dca8);
   slot45 UI 2a9420 (Is Kinematic + Physics Material enum default/lava) vs 2a9d10 (Is Volcanic + same enum).
   NOENTRY helpers in gap 2a93e5..2a9420 (record-only, NOT minted): 2a93f0 bool setter [rcx+0x250]=dl,
   2a9400 dword setter [rcx+0x220]=edx, 2a9410 dword getter [rdx]=[rcx+0x220] -- registered by slot45 heads.
   Enqueue helper 2a9340: alloc 0x10 node, event vt 0x140b17af0 event_destroy_convex_mesh, [node+8]=[obj+0x208], [body+0xc0]=0, ring push @ctx+0x30.
   Flag-word census UNCHANGED s376: 41 mechanical words, 0 NEW (no flag funclets walked; +0x220/+0x250 are class fields, not flag words). */

/* E s377 types note (comment-only, no new struct definitions).
   Covers band 2aa6c0..2ac260 walked s377 (physics_dynamic vt family +
   dual-ring scene helpers + editor overlay draw chain).
   Layouts referenced by s377 mints (offsets are as walked, not new claims):
   - c_scene_object_physics_dynamic (vt 0x140b1ef20, COL 0x140be8360,
     TD .?AUc_scene_object_physics_dynamic@@): slot37 @+0x128 = 2ac150,
     slot40 @+0x140 = 2abd70, slot42 @+0x150 = 2abfe0,
     slot44 @+0x160 = 2ac1c0, slot45 @+0x168 = 2abe10,
     slot46 @+0x170 = 2abd10, slot0 @+0x00 = 2ac220 (shared).
     Fields walked: [this+0x68..0x78] pos24 (slot37 target),
     [this+0x138] lazy-init guard dword (slot44), [this+0x200] physics
     body ptr, [this+0x208/+0x20c/+0x210] size vec3 f32 (slot42/slot45),
     [this+0x214] mass f32 (slot42/slot45). Size class 0x218 (see 2ac220
     free-this edx=0x218).
   - dual-ring scene container (rcx heads 2aa6c0/2aa790/2aa980):
     ring1 header {+0x00 buckets, +0x08 cap, +0x0c start, +0x10 count},
     ring2 nested at +0x18 {+0x00 buckets@+0x18, +0x08 cap@+0x20,
     +0x0c start@+0x24, +0x10 count@+0x28}. Element body ptr at
     [elem+0x208] (2aa790/2aa980) vs [elem+0x200] for physics_dynamic
     objects -- ring elems are the larger scene objects, dynamic objects
     carry body at +0x200; do not conflate.
   - editor overlay draw chain (2aad10/2aae94/2ab35c/2ab9b9): 16-entry
     ARGB color table at [rbp+0x60..0x9c] (4B each), built by 2aad10
     via 1d7b60 init x16 + immediates; consumers index table[(i+off)&0xf]
     (2aae94 @2ab05e-65, 2ab35c @2ab4f5-503). GL constants 14.0/-1.0/-3.0/
     -2.0 f32 @0x140bb4b10/0x140bb50b0/0x140bb5310/0x140bb5298 (pefile s377).
   - construction-info copy ctors 2aba30/2abb40: src legs
     [src+0x110/0x118/0x11c] str16#1, [src+0x120] dword, *0x130 triple,
     [src+0x210/0x218/0x21c] (2aba30) vs [src+0x200/0x208/0x20c] (2abb40)
     str16#2; dst [obj+0x08] dword, [+0x10/+0x18] str16#1,
     [+0x30/+0x38/+0x40] triple, [+0x48/+0x50] str16#2. */
/* E s378 types note (comment-only, no struct definitions).
   Covers band 2ac560..2ace50 walked s378 (ring3 collect + physics_dynamic
   construction-info + light_omni slot family).
   Layouts referenced by s378 mints (offsets are as walked, not new claims):
   - ring3 container (56d500 host [rdi+0x58]): single ring {+0x00 buckets,
     +0x08 cap, +0x0c start, +0x10 count}; elem body ptr trio at
     [elem+0x208/0x20c/0x210] f32 (centre/size of ring-elem object -- cf.
     dual-ring [elem+0x208] body ptr s377: DIFFERENT field (float trio here
     vs body pointer there) -- do not conflate). Query box 0x80 = centre f64[3]
     + extents f64[3] (10000.0 scale) @[r15].
   - c_scene_object_construction_info_physics_dynamic (vt 0x140afd990,
     COL 0x140bd4228): obj size 0x58; fields [obj+0x08] dword,
     [+0x10] str16 buf, [+0x18] len, [+0x30/38/40] *0x130 triple,
     [+0x48] size-x ([src+0x214] in copy-ctor = mass slot in source),
     [+0x4c] size-y ([src+0x208]), [+0x50] size-z ([src+0x20c]),
     [+0x54] dword ([src+0x210]). Dtor resets vt to base
     c_scene_object_construction_info@@ (0x140b63be8) and frees +0x20/+0x10.
   - c_scene_object_light_omni (vt 0x140b58880, COL 0x140bf5c18):
     size class 0x230; fields [this+0x200/208/210] pose triple (3 qwords
     from pose24), [+0x218/21c/220] color f32 trio (init 1.0f),
     [+0x224] radius f32, [+0x228] word 0x0101 (two bools),
     [+0x229] is_render_halo byte (low byte of +0x228 word).
     NOENTRY registration helpers in gap 2aca26..2aca70 (record-only):
     2aca30 vec3 setter [rcx+0x218/21c/220]=xmm1/2/3,
     2aca50 scalar setter [rcx+0x224]=xmm1,
     2aca60 byte setter [rcx+0x229]=dl -- registered by volcano_halo_exchange
     2aca70 (E s353). slot42 (2acba0) is deserialize-only single home
     @0x140b589d0 (slot_offset=42).
   Flag-word census UNCHANGED s378: 41 mechanical words, 0 NEW (no flag
   funclets walked). */
/* E s379 types note (comment-only, no struct definitions).
   Covers band 2acf90..2ade50 walked s379 (light_omni construction-info +
   light_spot slot family).
   Layouts referenced by s379 mints (offsets are as walked, not new claims):
   - c_scene_object_construction_info_light_omni (vt 0x140b1ca20,
     COL 0x140be7180): obj size 0x60; fields [obj+0x08] dword,
     [+0x10] str16 buf, [+0x18] len, [+0x30/38/40] *0x130 triple,
     [+0x48] color-x ([src+0x218] in copy-ctor), [+0x4c] color-y
     ([src+0x21c]), [+0x50] color-z ([src+0x220]), [+0x54] radius
     ([src+0x224]), [+0x58] byte is_render_halo ([src+0x229]).
     Dtor (2ad070) resets vt to base c_scene_object_construction_info@@
     (0x140b63be8) and frees +0x20/+0x10 pair only (no +0x48 str16#2);
     free size 0x60.
   - c_scene_object_light_spot (vt 0x140ba4088, COL 0x140bd0838):
     size class 0x510; fields [this+0x200/204/208] color f32 trio
     (init 1.0f), [+0x20c] range f32 (slot45 key 'radius', slot42/load
     key 'range'), [+0x210] fov f32 (init 1.0f rad; slot45 setter
     2ad500 clamps to [0.1, pi/2] after deg->rad *0.0174532923),
     [+0x214] byte 1 (bool init; slot46 deserialize tail 2ad2c0),
     [+0x218] str16 buf ptr (IES map path, default
     'graphics/ies/ies_default.txtr'), [+0x220] str16 len (init 0x1d=29),
     [+0x228] subobject ptr (via 194310 ctor, [+0x278]=1.0f),
     [+0x498] dword (= [+0x20c] copy, slot43), [+0x4a0] float
     (= 2* [+0x210] AND = clamp-setter mirror -- two writers, walked),
     [+0x4a8/4ac] product/range*fov, [+0x4e8/4f0] aux list A pair,
     [+0x4f8/500] aux list B pair (slot46 name-setter flushes A only;
     2ad410 flushes both).
     NOENTRY registration helpers in gap 2ad4ce..2ad530 (record-only):
     2ad4d0 vec3 setter [rcx+0x200/204/208]=xmm1/2/3,
     2ad4f0 scalar setter [rcx+0x20c]=xmm1,
     2ad500 clamp setter xmm1*=pi/180 clamp [0.1,1.57079637] ->
     [rcx+0x210]+[rcx+0x4a0] -- registered by slot45 2ad620.
     NOENTRY gap tail 2ad2a2..2ad330 (record-only): 2ad2b0 ctor-reinit
     micro (zero [+0]/[+8]), 2ad2c0 slot46 bool stream tail on
     [rcx+0x214] (vt +0x170 slot46 per sec B dump s379) -- registered?
     not walked as a pair this session; record-only.
   Flag-word census UNCHANGED s379: 41 mechanical words, 0 NEW (no flag
   funclets walked). */
/* s380 band 2ae000..2ae9f0 (8 mints; adjacent to s379 band 2acf90..2ade50):
   - c_scene_object_construction_info_light_spot (vt 0x140b7fa90, COL 0x140bf4b18
     TD .?AUc_scene_object_construction_info_light_spot@@ sig=1):
     copy_from 2ae000 (178B) copies [src+0x120]->[+0x08], str16 [+0x10] from
     [src+0x110/118/11c] -> [+0x18], virtual-triple -> [+0x30/38/40],
     [src+0x20c]->[+0x48]. Dtor slot0 is SHARED body 2ae0c0 (111B) -- also slot0
     of fire/tile_marker/dynamic_marker construction-info vts (4 homes, sec B
     s380); free 0x50.
   - c_scene_object_light_tube (vt 0x140ba7a78, COL 0x140bed2c0
     TD .?AUc_scene_object_light_tube@@ sig=1): slot0 = shared-base 2ac220 (57B,
     E s377-class; slot0 home NOT in this band), slot42 = 2ae270 (475B
     deserialize: [+0x200] vec3 color, [+0x20c] length, [+0x210] radius),
     slot43 = 2a7670 (shared base), slot44 = 2a77a0 (NOENTRY), slot45 = 2ae140
     (303B register: 'color' 2a6080 r8=&[+0x200] r9=2ad4d0, 'length' 2a5870
     r8=&[+0x20c] r9=2ad4f0, 'radius' 2a5870 r8=&[+0x20c] r9=2ae130 -- same
     offset twice, walked verbatim), slot46 = 2ad2c0 (NOENTRY, walked s379
     finding 6; vt home here too -- role still unproven, record-only).
     load_fields 2ae9f0 (345B): 'size'->[+0x200] 1911f0, 'is_static'->[+0x240]
     93eed0, 'length'->[+0x20c] 192ce0, 190a90 str16 -> [+0x210] (r8=
     'default_vehicle'), 'spawned_static_vehicle_id'->[+0x220] 8f36c0,
     'is_invisible_vehicle'->[+0x20d] 192ce0, E9 -> 2af000.
     draw 2ae600 (507B): ring walk [rcx+0x10] elems, gate [+0x1ec]/296940,
     color [+0x200/204/208] normalize-or-255, 17a260 + 1c2040 per elem.
   - c_scene_object_construction_info_light_tube (vt 0x140b131f0,
     COL 0x140be4678 TD .?AUc_scene_object_construction_info_light_tube@@
     sig=1): copy_from 2ae800 (369B) = base ctor + [+0x48]/[+0x50] zero +
     [+0x60..] 4x4 matrix 1.0-init (0x3ff0000000000000 at [+0x60/+0x88/+0xb0]),
     [src+0x120]->[+0x08], str16 [+0x10] -> [+0x18], vtriple -> [+0x30/38/40],
     5-dword tail [+0x48/4c/50/54/58] from [src+0x200/204/208/20c/210],
     4x4 qword tail copy loop; dtor slot0 2ae980 (111B, free 0xe0; 9-byte
     twin of shared 2ae0c0).
   NOENTRY gap helper in band (record-only): 2ae130 scalar setter
   [rcx+0x210]=xmm1 ret @2ae138 (registered by ae140 third leg r9=@2ae24a;
   containing()==NONE verified s380 verify sec 1 -- do not mint).
   Flag-word census UNCHANGED s380: 41 mechanical words, 0 NEW (no flag
   funclets walked). */
/* E s381 types note (comment-only, no struct definitions).
   Covers band 2af210/2af9b0/2afb00/2afb90 walked s381 (edit_grid str16 setter +
   construction-info edit_grid copy/dtor + screen slot44 body).
   Layouts referenced by s381 mints (offsets are as walked, not new claims):
   - c_scene_object_edit_grid (vt 0x140b0d2e0, COL 0x140bd2c88 TD
     .?AUc_scene_object_edit_grid@@ sig=1 -- scan3b s381): slot42 home
     @0x140b0d430 = 2aeb50 (C-owned), slot45 home @0x140b0d448 = 2af290
     (C-owned). Fields walked in band bodies: [+0x200] vec3 'size' (slot45
     key @2af2d9 -> registrar 2a6080 r8=&[+0x200] r9=&2af1d0 NOENTRY),
     [+0x20c] byte (setter 2af1f0), [+0x20d] byte (setter 2af200),
     [+0x210] str16 'default vehicle' ([+0x210] buf / [+0x218] len --
     setter here is the .pdata begin 2af210, lea x1 {2af290 @2af647}),
     [+0x240] dword 'size' enum (getter 2af270 / setter 2af280->2af000
     tail; registrar 2a64e0 @2af35c r8=&2af270 r9=&2af280).
     NOENTRY gap helpers in 2af1cc..2af290 (record-only, containing()==NONE
     verified s381 scan2 rerun): 2af1d0 size-tail (mov rax,[rcx];
     [rcx+0x240]=0; jmp *[rax+0x140] -- lea {2af290 @2af2f6}),
     2af1f0 byte-setter [rcx+0x20c]=dl ret @2af1f6 (lea {2af290 @2af5ef}),
     2af200 byte-setter [rcx+0x20d]=dl ret @2af206 (lea {2af290 @2af69f}),
     2af270 getter eax=[rcx+0x240]; [rdx]=eax; ret @2af278 (lea x2
     {2af290 @2af34e + 2afda0 @2afe08}), 2af280 setter [rcx+0x240]=edx;
     jmp 2af000 @2af286 (lea {2af290 @2af347}). All registered by slot45
     head 2af290 (C-owned) -- stay record-only per s373-s380 discipline.
   - c_scene_object_construction_info_edit_grid (vt 0x140b97790,
     COL 0x140bde9f0 TD .?AUc_scene_object_construction_info_edit_grid@@
     sig=1; string data immediately follows slot0 home in .rdata, no further
     vt slots): obj size 0x78 (alloc 0x78 @88d2ec/@88e1ab/@88e30d/@893eff host
     ctx s381); copy_from 2af9b0 (323B): base 2a8190, [+0x08] dword from
     [src+0x120], str16 [+0x10] from [src+0x110/118/11c] -> [+0x18],
     vtriple -> [+0x30/38/40], [+0x48/4c/50/54] from [src+0x200/204/208/240],
     str16 [+0x60] from [src+0x210/218/21c] -> [+0x68], byte [+0x58] from
     [src+0x20d], byte [+0x70] from [src+0x20c]. Dtor slot0 SHARED body
     2afb00 (129B) -- also slot0 of construction_info_interactable vt
     0x140b7b428 (COL 0x140bdd198, 2 homes); frees [+0x60] first then
     [+0x20]/[+0x10] pair, base-vt reset 0x140b63be8, free 0x78.
   - c_scene_object_screen (vt 0x140b51000, COL 0x140bc21e8 TD
     .?AUc_scene_object_screen@@ sig=1 -- scan3b s381): slot42 home
     @0x140b51150 = 2b0260 (C-owned), slot43 home @0x140b51158 = 2afd50
     (C-owned 42B wrapper @2afd50: call 2a7670 then E9 -> 2afb90 body),
     slot44 home @0x140b51160 = 2a77a0 (NOENTRY shared-base -- walked in
     slot dump s381 as non-begin; distinct from afb90 body). Screen slot44
     BODY 2afb90 publishes [+0x200] vec3 src ([rsp+0x28]=&[this+0x200]),
     [+0x210] aux box, [+0x230]/[+0x234] dims via 20fff0/20ff20, builds fixed
     quad buffer (8d09c0 edx=4 r8d=6, header 0x30003/0x10002, -1.0/1.0 vert
     floats, graph-index fill loop over [rsp+0x38] count) then 8fffc0.
   Flag-word census UNCHANGED s381: 41 mechanical words, 0 NEW (no flag
   funclets walked). */
/* E s382 types note (comment-only, no struct definitions).
   Covers band 2b0150/2b07d0/2b0c10/2b0d80/2b1040/2b1630..2b1930/2b1a90/2b1e70/2b1f30
   walked s382 (screen load/collect + logic_two_pos ctor/load/deserialize/setters/
   register/ticks).
   Layouts referenced by s382 mints (offsets are as walked, not new claims):
   - c_scene_object_screen (vt 0x140b51000, COL 0x140bc21e8 TD
     .?AUc_scene_object_screen@@ sig=1 -- e382_scan sec B2): slot0 home
     @0x140b51000 = 2b05a0 (C-owned), slot42 @0x140b51150 = 2b0260 (C-owned),
     slot43 @0x140b51158 = 2afd50 (C-owned wrapper), slot44 home
     @0x140b51160 = 2a77a0 (NOENTRY shared-base), slot45 @0x140b51168 = 2afda0
     (C-owned). Slot38/39 homes @0x140b51130/138 = 2a7130/2a7150 (NOENTRY
     s375 mints, validator watch open -- NOT screen-owned here, same addresses
     as logic_two_pos slot38/39 below; shared-base NOENTRY bodies, do not
     re-mint). Fields walked in band bodies: [+0x200] vec3 slot44 src,
     [+0x210] aux box, [+0x220] vec4 'width' (191b30 leg 2b0150 @2b0239,
     default (0,0,0,1) [0x140bb5d90 pefile s382]), [+0x230]/[+0x234] dims via
     20fff0/20ff20 (2afb90 body E s381), [+0x238] 'height' float,
     [+0x23c] 'resolution_x', [+0x234] 'resolution_y' (2b0150 legs -- NOTE
     [+0x238] is both height AND a slot44 quad dim here; do not merge by
     offset alone), [+0x240] 'width' via 93f120 (2b0150 first leg).
     Collect head 2b07d0 (573B): rings [+0]/[+8] cap/[+0xc] base/[+0x10] count;
     frame r8 quads [+0/8/10/18/1c/20]; elem screens [+0x238/23c] dims;
     scale 10000.0 [0x140bb49d0 f64 pefile s382], rot -0.1/+0.1
     [0x140bb5188/0x140bb4490 f64 pefile s382], -0.0 [0x140bb6380 pefile s382].
   - c_scene_object_logic_two_pos (vt 0x140b89f08, COL 0x140be6d00 TD
     .?AUc_scene_object_logic_two_pos@@ sig=1 -- e382_scan2 sec B): slot0 home
     @0x140b89f08 = 2b2240 (owners=[] strict s382, downstream band -- not
     minted s382), slot33 @0x140b8a010 = 2b1e70 (E s382), slot36 home
     @0x140b8a028 = 2b2070 (NOENTRY anim-done predicate, record-only),
     slot37 @0x140b8a030 = 2a70f0 (E/I-owned copy_if_valid_pos24),
     slot38/39 @0x140b8a038/040 = 2a7130/2a7150 (NOENTRY s375 mints),
     slot42 @0x140b8a058 = 2b1040 (E s382), slot43 @0x140b8a060 = 2a7670
     (shared-base begin), slot44 @0x140b8a068 = 2b1f30 (E s382), slot45
     @0x140b8a070 = 2b1a90 (E s382), slot46 home @0x140b8a078 = 2b14f0
     (NOENTRY gated-replay body, record-only). Tail string data follows
     slot46 home (meshes/equipment_rifle.mesh / equipment_rifle_ammo.mesh
     pefile s382 .rdata, no further vt slots).
     Fields walked: str16 [+0x200] 'target_a'/'target id a',
     [+0x210] 'target_b'/'target id b', [+0x220] 'target_movable' (data key;
     Editor key 'target movable'), [+0x230] 'target_triggered' (data key;
     Editor key 'trigger target when active'); [+0x240]+[+0x248] zero qword
     pairs (ctor 2b0c10 @2b0cd1-d8 -- likely pos/neg pointers, unproven);
     [+0x288] dword 0, [+0x28c] 1.0f-low qword, [+0x294] 0, [+0x29c] 1.0f-low,
     [+0x2a0] 'pos_index' dword (parity-toggled in slot33/44),
     [+0x2a4] 'pos_factor' float (anim factor, clamp [0,1] in slot44),
     [+0x2a8] 'anim_duration' dword/int (ctor 0x64=100 @2b0d39; slot44 step
     divisor 1.0f/[+0x2a8] -- zero-divide if node sets 0, unproven),
     [+0x2ac] 'anim_delay' dword, [+0x2b0] 'anim_delay_back' dword,
     [+0x2b4] behavior enum (load keyless 93f380 leg; get/set NOENTRY pair
     2b1a60/2b1a70; 'play once'/'play oscillate' subkeys via 2a4550),
     [+0x2b8] 'is_on' byte ('On by default' Editor key; slot33 toggle),
     [+0x2bc] current-position/delay dword (slot33 write-back; slot44
     decrement). Obj alloc 0x2c0 (host 91d7c0 @91d908 ctx s382: 95ca68(0x2c0)
     rcx=rax).
     Ctor 2b0c10 (367B): base 2a6a00, vt lea 0x140b89f08, str16 x4 zero+init
     17b550, zeroes [+0x240..0x280], 1.0f defaults [+0x28c/+0x29c], 100 at
     [+0x2a8], then 2b0d80 load. Load 2b0d80 (695B): 2a7160 + 4x ''-temp
     (0x140ae18ee pefile s382 EMPTY) + 190a90 legs + 8f36c0/8f3de0/192ce0/
     93f380 scalars. Deserialize 2b1040 (1190B): 2a7400 + 4x 8f7410 legs +
     gated [+0x2a0/2a4/2a8/2ac/2b0/2b8/2b4] legs.
     NOENTRY gap helpers in 2b14e6..2b1630 + 2b1a2d..2b1a90 + 2b206f..2b20b0
     (record-only, containing()==NONE verified s382 verify sec1): 2b14f0
     slot46 replay (gated [+0x2a4]/[+0x2bc]/[+0x2b8]/[+0x2a0] then jmp
     2b20b0 @2b1622), 2b1a30/40/50 dword setters [+0x2a8/2ac/2b0]=edx,
     2b1a60 getter [+0x2b4]->[rdx], 2b1a70 setter [+0x2b4]=edx, 2b1a80 byte
     setter [+0x2b8]=dl (all lea-registered by slot45 2b1a90), 2b2070
     slot36 predicate ([+0x2a0]==1 ? [+0x2a4]!=1.0f : [+0x2a4]!=0.0f;
     1.0f [0x140bb434c pefile s382]).
   Flag-word census UNCHANGED s382: 41 mechanical words, 0 NEW (no flag
   funclets walked). */
/* E s383 addendum (comment-only, no struct definitions):
   logic_two_pos downstream (after s382 block):
     2b20b0/2b2105/2b2210 (85B/267B/33B, i5940-i5942, unw
     0x140c2c0c0/d8/ec): ONE logical anim-apply body split across
     three consecutive .pdata entries (fall-through). Header
     2b20b0: cookie [0x140cb9010]; if [this+0x240]==0 -> shared
     epilogue 2b2210; else default vec4 [0x140bb5d90 (0,0,0,1)
     pefile s383] -> [rsp+0x20], rdx=&[+0x290], r9=&default.
     Mid 2b2105: 17b0c0 init; identity blocks [0x140bb5630]/
     [0x140bb60c0]/[0x140bb4640=1.0]; factor cvtps2pd([+0x2a4]);
     lerp [+0x250/258/260]<->[+0x268/270/278] as doubles -> stack;
     2a6f90 apply (rcx=[+0x240]). Epilogue 2b2210: cookie verify
     95c3a0 + ret. Callers: slot44 2b1f30 @2b1fc6, 56b960 @56bab8,
     slot46-gap tail-jmp @2b1622.
     2b2240 (169B i5943 unw 0x140c2c0fc) slot0 dtor: str16 frees
     [+0x230/220/210/200] reverse + base 2a6ef0 + free 0x2c0
     (vt 0x140b89f08 COL 0x140be6d00 sig=1 slot0 s383).
     2b2400/2b245a/2b27b5 (90B/859B/34B, i5945-i5947, unw
     0x140c2c180/1a0/c0): ONE logical ring-anim body (same split
     shape). Header: cookie; empty-ring guard [rcx+0x10]<=0 -> epilogue.
     Mid: per-elem divmod walk ([base+0xc]+idx)/[base+8]; color
     0xff378c2d / self 0xff14fa0a; 1c0d20 leg; target resolve via
     [r13] *0x0 -> [+0x220/200/210] + *0x130 -> [+0x250..278] +
     8f2da0 normalize; draw legs 1bfdb0 colors 0xff0000ff/
     0xffff0000. Epilogue 2b27b5 cookie+ret. Host 5691bb @569318.
     2b27e0 (111B i5948 unw 0x140c2b650) construction-info shared
     slot0 dtor: base vt reset [0x140b63be8 COL 0x140bd0b78] +
     guarded frees [+0x20]/[+0x10] + free 0x48; SEVEN slot0 homes
     (logic_audio/train_track/logic_multi_switch/logic/
     logic_rotation/logic_light/perch COLs s383) -- single shared
     body, claim body address only.
   logic_light (vt 0x140b815b8 COL 0x140bc71d8 TD
   .?AUc_scene_object_logic_light@@ sig=1 s383):
     Fields (from load 2b2850 + slot42 2b29a0 + slot45 2b2e30 +
     slot44 legs): [+0x200] str16 'target' (slot45 key 'target id a'
     via 2b1630 lowercase setter); [+0x208] len; [+0x210] target ptr
     (slot44 triple-hop root); [+0x218] byte 'is_on' (slot45 'On by
     default' via NOENTRY 2a8400); [+0x219] byte 'is_flashing'
     (slot45 'flashing' via NOENTRY 2b2e20); [+0x21c] dword
     'flicker_duration' (slot45 'flicker on duration' via NOENTRY
     2b2e00); [+0x220] dword 'flash_on_duration' (slot45 'flash on
     duration' via NOENTRY 2a9400); [+0x224] dword
     'flash_off_duration' (slot45 'flash off duration' via NOENTRY
     2b2e10); [+0x228] timer counter (slot44 dec/reset; slot46 replay);
     [+0x22c] counter (slot44 dec; slot46 replay). Obj alloc 0x230
     (slot0 2b3280 free 0x230 s383 -- next band, NOT minted s383).
     Load 2b2850 (323B i5949 unw 0x140c2c1d0): 2a7160 + 'target'
     190a90 leg + 192ce0 bytes x2 + 8f36c0 ints x3. Hosts 91db60
     (exchange_light_logic_nodes) @91dd4e/@91df72.
     Slot42 2b29a0 (771B i5950 unw 0x140c2b13c, home @0x140b81708
     slot42): 2a7400 + 8f7410 str16 + five gated legs (mode
     [stream+0x20], [stream+0x24] guards) -- SINGLE home, no
     serialize twin in this vt.
     Slot45 2b2e30 (566B i5951 unw 0x140c2c1ec, home @0x140b81720
     slot45): 2a7bf0 + six registrations (keys above; setters
     2b1630 + NOENTRY 2a8400/2b2e00/2b2e20/2a9400/2b2e10).
     Slot44 chain i5952-i5955 (2b30c0/310e/317e/31e0, home
     @0x140b81718 slot44 on header only): FOUR entries, one logical
     body. Header 2b30c0: [this+0x138]==0 -> 2a77b0; [+0x210]==0 ->
     epilogue; [+0x22c] counter dec/branch. Flicker leg 2b310e:
     ratio=([+0x21c]-ctr)/[+0x21c] divss @2b3122 (flicker_duration
     divisor, NO zero guard in entry -- observation only, cf.
     s382 finding 8 separate field), phase=(ratio-1.0)*10.0
     [0x140bb434c/4ad4 pefile s383], 9bdfc0 -> xmm6, 9b379c rand,
     /32767.0 [0x140bb4d94], comiss/setae dl, tail-jmp 2b31e0.
     Timer leg 2b317e: [+0x219]==0 -> ret; [+0x228] dec vs
     flash_off [+0x224] / reset += flash_on [+0x220]; dl=is_on flips.
     Apply 2b31e0: [+0x210] triple-hop *0x10/*0x18/*0x20 -> store
     dil to [+0x228] or [+0x214] (walked verbatim).
     NOENTRY gap bodies (record-only, containing()==NONE verified
     s383): 397B gap 2b2ca3..2b2e30 -- 2b2cb0 slot46 replay (home
     @0x140b81728 slot46; gated [+0x218]/[+0x219]/[+0x228]/[+0x22c]
     legs on stream r8 + ret @2b2ddc/df4) + setters 2b2e00
     [+0x21c]=edx, 2b2e10 [+0x224]=edx, 2b2e20 [+0x219]=dl (each lea x1
     from slot45 2b2e30); 90B gap 2b3066..2b30c0 -- 2b3070 slot33
     (home @0x140b816c0 slot33; toggle [+0x218], load [+0x21c]->[+0x22c]
     when was-0 semantics, jmp 2b31e0 @2b3092) + 2b30a0 slot35 (home
     @0x140b816d0 slot35; if dl!=[+0x218] jmp *0x108 else ret).
   Flag-word census UNCHANGED s383: 41 mechanical words, 0 NEW
   (no flag funclets walked). */
/* E s384 addendum (comment-only, no struct definitions):
   logic_light slot0 (vt 0x140b815b8 COL 0x140bc71d8 sig=1 s384):
     2b3280 (87B i5956 unw 0x140c2c278) scalar_deleting_dtor:
     guarded str16 free [+0x200] -> 9b6ac0 + zero [+0x208]; base
     teardown 2a6ef0; flags&1 free-this 0x230. NO base-vt reset
     (unlike construction_info shared 2b27e0). Obj alloc 0x230.
   logic_rotation (vt 0x140b01f28 COL 0x140bdb8e0 TD
   .?AUc_scene_object_logic_rotation@@ sig=1 off=0, s384 scan2):
     Fields (from load 2b34b0 + C heads 2b35d0/2b3a20/2b3bd0 +
     slot46 gap 2b3850 walk s384): [+0x200] str16 'target' (load
     key 'target'; slot45 key 'target id' via C 2b3a20); [+0x208]
     len/capacity pair; [+0x210] target ptr (slot44 root, header
     2b3bd0 guard [+0x210]==0 -> epilogue); [+0x218] float pose x
     (slot44 accum/wrap, slot46 12B-block leg 1); [+0x21c] float
     pose y (slot44, slot46 leg 1 second); [+0x220] float pose z
     (slot44, slot46 leg 1 third dword @+8 of 12B block);
     [+0x224] float delta_rotation.x (load key 'delta_rotation'
     via 1911f0; slot44 mul/add source; slot46 leg 2 x as 8B);
     [+0x228] float delta.y (slot44); [+0x22c] float delta.z
     (slot44; slot46 leg 2 third dword); [+0x230] float scalar
     (slot44 mul-leg factor @3c38 -- wind-speed factor? walked
     verbatim, name unproven); [+0x234] float/int block start
     (slot44 compose rdx=&[+0x234] @3d2e into 1769a0); [+0x258]
     byte 'is_on' (load 192ce0; slot33 gap toggle 2b3bb0 C;
     slot44 header guard; slot46 byte leg); [+0x259] byte
     'is_use_wind_speed' (load 192ce0; slot44 mul/add select;
     slot46 byte leg). Obj extent >=0x25a (slot0 2b3e80 free
     0x260 C-owned, LEFT ALONE s384).
     Load 2b34b0 (285B i5958 unw 0x140c2b110): 2a7160 + 'target'
     190a90 leg + 'delta_rotation' 1911f0 -> [+0x224] + 192ce0
     bytes 'is_on'->[+0x258] / 'is_use_wind_speed'->[+0x259]
     (defaults 0). Hosts 91dfa0 (exchange_rotation_logic_nodes,
     E-owned SYMBOLS-E:43) @91e18f/@91e3b2 (try + ring-iter legs).
     Slot44 chain: C-owned header 2b3bd0 (86B i5961, home
     @0x140b02088 slot44, LEFT ALONE) + E 2b3c26 (475B i5962
     unw 0x140c2c328) + E 2b3e01 (119B i5963 unw 0x140c2c340) --
     ONE logical body, three entries (cf. logic_light slot44
     E s383 finding 8). Header: cookie [0x140cb9010]->[rbp+0x37];
     [+0x210]==0 je epilogue; [+0x138]==0 -> 2a77b0; [+0x258]==0
     je epilogue; cmpb [+0x259] @3c1f (flags into 2b3c26).
     Mid 2b3c26: [+0x259]!=0 mul-leg (pose+=delta*scalar) else
     add-leg (pose+=delta); zero 3 vec3s via 175500 loop x3;
     1.0f translation row [-0x79/-0x69/-0x59]; 176f20 euler ->
     mat; 1769a0 compose(rdx=&[+0x234]); 9a1120 temp 0x80;
     cvtps2pd 3x3 staging -> pose doubles; 2a6f90 apply
     (rcx=[+0x210] target). Wrap/epilogue 2b3e01: per-axis
     single conditional +/-2pi [0x140bb49d8=6.2831855 pefile
     s384] on [+0x218/21c/220] (no loop -- walked verbatim);
     cookie verify 95c3a0 + ret (header je's also land @3e60).
     NOENTRY gap bodies (record-only s384, containing()==NONE
     verified s384 verify sec 1; C-owned virtual_* rows LEFT
     ALONE, do not re-mint): 476B gap 2b3844..2b3a20 -- 2b3850
     slot46 (home @0x140b02098 slot46; two gated 12B float-triple
     legs [+0x218/21c/220] + [+0x224/228/22c] on stream r8
     ([r8+0x14] mode, [r8+0x10]>=12 bounds, [r8+8] cursor +=12)
     + two gated byte legs [+0x258]/[+0x259] (sete-normalised
     0/1, ret @39a7/39da) + micro-heads 2b39e0 (3-float store
     [+0x224/228/22c] from xmm1/2/3, ret @39f8, NO callers --
     record-only) + 2b3a00 slot35-style setter [+0x258]=dl
     (C virtual_280 row) + 2b3a10 twin [+0x259]=dl ret @3a16
     (NO callers/qword -- record-only); 43B gap 2b3ba5..2b3bd0
     -- 2b3bb0 slot33 toggle (home @0x140b02030 slot33; C
     virtual_264 row; [+0x258]=(was==0) via sete @3bb0-c0).
   Flag-word census UNCHANGED s384: 41 mechanical words, 0 NEW
   (no flag funclets walked). */
/* E s385 addendum (comment-only, no struct definitions):
   logic_multi_switch fields (vt 0x140b80498 COL 0x140bcac60 TD
   .?AUc_scene_object_logic_multi_switch@@ sig=1 off=0, s385 scan2):
     Extent 0x2d8 (slot0 2b50a0 free 0x2d8; timers to [+0x2d0]+1).
     [+0x200..0x270] 8x str16 step 0x10 ('target_id_0..7' load
     2b40a0 loop x8 via 190a90; 'target id 1..8' slot45 keys
     2b4b30; each len word at +8: [+0x208/218/228/238/248/258/
     268/278]). [+0x280..0x2b8] ptr ring x8 (host zero-init
     91e5c5-f6 ctx s385 @91e5af-f6; slot34 vt+0x110 broadcast,
     slot35 vt+0x118 byte-setter, slot36 vt+0x120 any-query,
     slot44 vt+0x108 fire -- elem vcall semantics unproven
     read-only, do not name callees). [+0x2c0] int trigger
     remaining (load key 'trigger_on_delay' 2b40a0 tail via
     8f36c0; slot42 stream dword; slot44 dec @4fc8-d2; int
     setter gap-body 2b4b10 mov [this+0x2c4]=edx -- NO, see
     next: [+0x2c0] is dec-counter, [+0x2c4] is init).
     [+0x2c4] int trigger_on_delay init (8f36c0 load/slot42;
     slot45 key 'trigger on delay' -> gap setter 2b4b10
     [this+0x2c4]=edx; slot33 gap 2b4ed0 copies [+0x2c4]->[+0x2c0]
     when both counters <=0). [+0x2c8] int cooldown remaining
     (dec-counter slot44 @4fe0-f7; slot45 key 'cooldown time'
     -> gap setter 2b4b20 [this+0x2cc]=edx copies to [+0x2c8] on
     fire @5001-07). [+0x2cc] int cooldown_time init (load key
     'cooldown_time' via 8f36c0; slot42 stream dword).
     [+0x2d0] byte repeat/colour flag (slot42 stream byte
     sete-normalised 0/1 via gap 2b4630 tail; slot44 @4ff8 gate
     [+0x2d0]==0 skip-fire else reload+fire then zero @5017).
     Gap bytes [+0x138] children-apply gate ptr (slot44 head
     cmpq [+0x138]==0 -> 2a77b0 @4fb6-c3, mirror of
     logic_light 2b30c0/logic_rotation 2b3bd0 headers).
   Load 2b40a0 (625B i5966 unw 0x140c2c3bc): 2a7160 +
   target_id_ loop x8 (step 0x10, '%d' 0923b0 + concat via
   17ca10/9a1120) -> [+0x200..0x270] via 190a90 + timers
   'trigger_on_delay'->[+0x2c4] / 'cooldown_time'->[+0x2cc]
   via 8f36c0. Hosts 91e3e0 (exchange_hangar_door_logic_nodes,
   E-owned SYMBOLS-E:44) @91e606/@91e81b.
   Slot42 2b4320 (780B i5967 unw 0x140c2c418, home @0x140b805e8
   slot42): 2a7400 + same target_id_ loop via 8f7410 (gated
   stream) + timer pair mode0 8f36c0 / mode1 dword stream
   ([rbx+0x20] mode, [rdx+0x10]>=4 bounds, cursor [rdx+8]+=4).
   Slot45 2b4b30 (920B i5972 unw 0x140c2c474, home @0x140b80600
   slot45): 2a7bf0 + 10 pairs -- 'trigger on delay'->[+0x2c4]
   (gap setter 2b4b10, 2a5990), 'cooldown time'->[+0x2cc]
   (gap setter 2b4b20, 2a5990), 'target id 1..4' -> [+0x200/
   210/220/230] via two_pos setters 2b1630/1730/1830/1930
   (E s382, shared -- do not re-mint), 'target id 5..8' ->
   [+0x240/250/260/270] via NEW setters 2b4710/4810/4910/4a10
   (2a5750 registrar). Spaced keys here vs underscored load
   keys -- distinct literals walked verbatim.
   Setter quartet 2b4710/4810/4910/4a10 (253B ea unw
   0x140c2ac14): temp copy + A-Z->a-z lowercase loop
   (lea -0x41/cmp 0x19/add 0x20) + dst [+0x240/250/260/270];
   hosts 2b4b30 @2b4d9d/@2b4df4/@2b4e4b/@2b4ea2 + 314e60
   @314f2b (2b4710 only, interactable_inspector_exchange
   E-owned SYMBOLS-E:4182 -- head ctx only s385).
   Slot34 chain (vt home @0x140b805a8 slot34 on 2b4f00 ONLY):
   2b4f00 gate ([+0x2c0]>0 jg epilogue; [+0x2c8]>0 jg
   epilogue; else fall) + 2b4f16 broadcast x8 vt+0x110
   (null-skip) + 2b4f55 epilogue (add 0x28/ret).
   Slot35 2b4f60 (home @0x140b805b0): byte broadcast x8
   vt+0x118 (dl arg). Slot36 2b5050 (home @0x140b805b8):
   any-true query x8 vt+0x120 (al bool, nulls skipped).
   Slot44 chain (home @0x140b805f8 slot44 on 2b4fb0 ONLY):
   2b4fb0 head ([+0x138]==0 -> 2a77b0; dec [+0x2c0] ret;
   dec [+0x2c8] ret; [+0x2d0]==0 je epilogue; else
   [+0x2c8]=[+0x2cc] fall) + 2b500d fire x8 vt+0x108
   ([+0x2d0]=0 first) + 2b5045 epilogue (add 0x20/pop/ret).
   Slot0 2b50a0 (home @0x140b80498): 95c928 array-destroy
   8x str16 [+0x200..] stride 0x10 elem-dtor 17b520 + 2a6ef0
   + free 0x2d8 if flags&1. NO base-vt reset (walked).
   NOENTRY gap bodies (record-only s385, containing()==NONE
   verified s385 verify sec 1; DO NOT MINT per s373-s384
   staged decision, walk-on-claim only): 228B gap
   2b462c..2b4710 -- 2b4630 slot46 (home @0x140b80608 slot46;
   two gated dword legs [+0x2c0]/[+0x2c8] on stream r8
   ([r8+0x14] mode, [r8+0x10]>=4 bounds, cursor +=4) + byte
   leg [+0x2d0] (sete-normalised, ret @4701-0e); NOENTRY,
   owners=[] s385 scan3); 35B gap 2b4b0d..2b4b30 --
   2b4b10 int setter [+0x2c4]=edx ret @4b16 + 2b4b20 twin
   [+0x2cc]=edx ret @4b26 (lea-registered in 2b4b30
   @4b93/@4bea; NOENTRY, owners=[] s385 scan3 -- registration
   pair, mint ONLY if lane claims); 56B gap 2b4ec8..2b4f00 --
   2b4ed0 slot33 (home @0x140b805a0 slot33; reload-if-idle:
   [+0x2c0]<=0 && [+0x2c8]<=0 -> [+0x2c0]=[+0x2c4],
   [+0x2d0]=1, ret @4ef5; NOENTRY, owners=[] s385 scan3).
   Flag-word census UNCHANGED s385: 41 mechanical words, 0 NEW
   (no flag funclets walked). */

/* E s386: c_scene_object_logic_audio str16 plain setter trio (96B twins,
   shared unw 0x140c2bb98; NO lowercase loop -- contrast 253B lower quartet
   s385). Heads (all .pdata self, containing()==self verified s386):
   2b5f10 dst [+0x218] -- hosts slot45 2b6080 'start file' 0x140b5f998
   (lea @2b60e0/registrar 2a6610) + tile-marker host 2b6c20 'string data'
   0x140b5ff00 (lea @2b767c/registrar 2a5750, SAME slot, different class --
   reuse, do not merge hosts); 2b5f70 dst [+0x228] -- host 2b6080
   'loop file' 0x140b5f988 (lea @2b6137); 2b5fd0 dst [+0x238] -- host
   2b6080 'end file' 0x140b5fb80 (lea @2b618e). Normalised diff s386:
   1 dst lea line differs per adjacent pair, other 27 lines identical.
   Body per head: grow 17ca10 dst (edx=[src+0xc]) + gated copy 9a1120
   (r8d=[src+8]+1) + len [dst+8]=[src+8] + gated free 9b6ac0 src buf.
   NOENTRY gap 2b6030..2b6080 (80B, 41 non-int3 bytes s386; containing()==NONE)
   -- five micro-setters ALREADY E-labeled s353/s355 (SYMBOLS-E:4150/4151/
   4162/4163/4164 label rows stand, NOT re-minted s386): 2b6030 float
   [+0x200] (lea x3 {2b6080 @2b61e5 'range inner', 4f2b67, 55ffb0 -- shared
   leaf, distinct host types; label named for volcano role s353, audio role
   coexists -- do not merge hosts}), 2b6040 float [+0x204] (lea x3
   {2b623c 'range outer', 4f2bc6, 560007}), 2b6050 float [+0x208] (lea x1
   {2b6293 'audio gain'}), 2b6060 int32 [+0x20c] (lea x2 {2b6341
   'play duration', 2b6fc6 tile Icon getter/setter pair}), 2b6070 byte
   [+0x290] (lea x1 {2b62ea 'underwater affected'}). Slot45 host 2b6080
   key-map (spaced display keys, walked s386): 'start file'->[+0x218]/
   2b5f10, 'loop file'->[+0x228]/2b5f70, 'end file'->[+0x238]/2b5fd0,
   'range inner'->[+0x200]/2b6030, 'range outer'->[+0x204]/2b6040,
   'audio gain'->[+0x208]/2b6050, 'underwater affected'->[+0x290]/2b6070,
   'play duration'->[+0x20c]/2b6060. Flag-word census UNCHANGED s386:
   41 mechanical words, 0 NEW (no flag funclets walked). */
/* s387 comment-only (no struct definitions): tile-marker ring-draw split
   entries 2b7c30 (1062B i6003 unw 0x140c2ccc8) + 2b8056 (102B i6004 unw
   0x140c2ccfc) are fall-through chunks of tile_marker_ring_draw_pulsed
   2b7ba0 (E s363 SYMBOLS-E:4208) -- correcting rows appended s387, cite
   head+loop+epilogue together. Jump table @0x1402b8084 inside the
   epilogue entry tail (14x u32 imagebase-relative colour targets,
   types 1..14, type11->default). Ring layout walked s387:
   {buf@+0, cap@+8, head@+0xc, count@+0x10}; elem marker_type@[elem+0x200],
   float@[elem+0x204]. Constants pefile s387: 0.75f [0x140bb4230],
   pi/2 f64 [0x140bb4678], 1.6f [0x140bb4510]. NOENTRY gap
   2b6b8c..2b6c20 (148B, 71 non-int3 s387) micro getters/setters ALL
   already E-labeled s353/s355/s361/s362 (SYMBOLS-E:4154/4165/4166/4191/
   4192/4193/4194/4206/4207) -- sighted-only s387, NOT re-minted.
   Flag-word census UNCHANGED s387: 41 mechanical words, 0 NEW. */
/* s388 comment-only (no struct definitions): ocean-wave band i6027..i6040
   (2bcef0 spectrum-eval chain + 2bd6d0 octave builder + 2bd900 vec3-rotate
   5-entry chain). Two logical bodies split across .pdata entries:
   (1) 2bcef0 eval_step_first (E s372) = 2bcef0 head + 2bcefe mid + 2bcf7e
   main + 2bd095 epilogue-scale + 2bd0c1 epilogue -- correcting rows
   appended s388, cite all five together.
   (2) 2bd900 vec3_rotate_mode_dispatch NEW s388 = 2bd900 head + 2bdad2
   mode1-sinf + 2bdc2a shared epilogue + 2bdc71 mode1-exit + 2bdc9b
   copy-exit -- minted per-entry s388, cite all five together.
   Plus NEW 2bd6d0 octave_table_build6 (E s388, 6-octave u16 index builder).
   Wave wrapper fields walked s388: eval pair floats [wave+0xc010/+0xc014],
   scale [wave+0xc000], amp [wave+0xc004]; rotate double3 in/out triples,
   radius [wave+0xb3bc4], center [+0xb3bbc/+0xb3bc0], timebase [+0xb3bd8],
   mode [+0xb3bdc]; octave sub-tables at [wave+0x7f8b8] stride 0x10.
   Constants pefile s388: 1e-7 [0x140bb3ce0], -1.0 [0x140bb50b0],
   0.001/0.01/0.5/1.0/60.0/0.2/50.0/500.0/0.33/0.1 [0x140bb3d78/3dd8/
   413c/434c/4be8/3ff0/4bc8/4cb8/4088/3f50], +/-3.04159 [0x140bb5314/
   4814], +/-pi [0x140bb5328/4830], 100.0 f64 [0x140bb4870].
   Host 2bd6d0 re-sampled s388: owners=[] strict -- now CLAIMED s388
   (was record-only s387, full re-grep still due ~s392 for 2b6c20/
   3d1180/2be295). Gap 2bca30 weather_magnitude_range_check already
   I/symbols-owned -- sighted-only s388, NOT re-minted.
   Flag-word census UNCHANGED s388: 41 mechanical words, 0 NEW. */
/* E s389 comment-only (no struct definitions): band 2bdcb0..2bf5d0 walked.
   Split bodies: vec3-transform 2bdcb0 (head NEW) + 2bdda0 + 2bdeb4
   (correcting chunks; fields wave[+0xb3bc4 radius gate, +0xb3bbc/+0xb3bc0
   center, +0xb3bdc mode]; double3 in/out); subtable-scale 2bea20
   (head NEW) + 2bea41 + 2bebd8 (correcting; gate [rcx+0x7f8a8] ptr,
   scale [rcx+0x7f8b0]); B-owned 2bdfd0 logical body spans
   2bdfd0+2be057+2be1c9+2be295+2be91c+2be922+2be95b -- chunks
   record-only s389, NOT minted (lane B decides).
   Independent heads NEW s389: 2bebf0 wrap (calls 2bdfd0),
   2bf4e0 gated-free (lea x7), 2bf5d0 tornado field exchange
   (dst [+0x18/+0x30/+0x34/+0x38/+0x3c/+0x40/+0x44] named keys).
   NOENTRY gaps sighted-only s389 (validator watch open):
   2bec30 (*60.0 setter), 2bf520 (zero-fill 0x68B).
   Flag-word census UNCHANGED s389: 41 mechanical words, 0 NEW
   (no flag funclets walked). */
/* E s390 comment-only (no struct definitions): band 2c0ed8..2c3ab0 walked.
   Split bodies with correcting chunks minted s390:
   quad_corner_normalize_height 2c0de0 (E head SYMBOLS-E:1629) =
   2c0de0 + 2c0ed8 mid0 + 2c0ee5 tail (SYMBOLS-E:1645) + 2c14e2 len-epilogue
   + 2c153e epilogue -- cite all five together;
   terrain_polar_remap 2c1790 (B head stand) = 2c1790 + 2c17ca head-tail
   + 2c17f7 head-mid (E:1668) + 2c1924 leg_a (E:1666) + 2c1af7 leg_b
   (E:1667) + 2c1c7d tail (E:1665) -- correcting chunk 2c17ca minted s390,
   other chunks already E-minted. Fields walked: quad mesh doubles
   [+0x0/+0x8/+0x10/+0x18/+0x20/+0x28], clamp bound 1.0f [0x140bb434c],
   scale 3.0 [0x140bb4810]; polar head scales *1000.0f/*100.0f
   [0x140bb4ce4/4c18].
   Independent heads NEW s390: 2c1e20 weather noise texture dual load
   (keys 'graphics/noise/weather_1.txtr'/'weather_2.txtr',
   holders [+0x0/+0x28]); 2c1ef0 wind direction frame build (3x3 frame
   [rsp+0x30..0x50], outs rdx/r8); 2c2200 polar frame build (TLS idx4
   lazy-init x3, globals [0x140d06938/48, 0x140cfed18, 0x140d1cc98/c9c],
   altitude gates 128000/227535/186100/80000); 2c2750 three-point frame
   sample (calls 2c1ef0 sibling); 2c3390 vec3 clamp (bound 2.2f
   [0x140bb4714], 9bdfc0 x3); 2c35f0 patch-quad bilinear clamp (patch
   [+0xb8] stride 0xe8, count [+0xc8], head [+0xc4], divisor [+0xc0]);
   2c3ab0 flow sample b div wrapper (->2c3be0, neg+clamp/5.0f).
   Record-only chunks (NOT minted s390; heads owned by other lanes):
   weather applies 2c3910 (F) chunks 2c394b/2c39da and 2c39f0 (I) chunk
   2c3a15 -- cite heads symbols.txt:3099/3100 + SYMBOLS-F:885/I:2480;
   NOENTRY gap 2c1d50 zero-store qword x4 ([rcx+0..0x18]=0, ret) --
   sighted-only s390, owners=[] strict, callers 3c72c0 x2.
   Flag-word census UNCHANGED s390: 41 mechanical words, 0 NEW
   (no flag funclets walked). */
/* E s391 comment-only (no struct definitions): band 2c3d9e..2c6620 walked.
   Split bodies with correcting chunks minted s391:
   terrain_point_environment_sample 2c3d40 (B head stand, symbols.txt:3103
   +GHIDRA-B:93+SYMBOLS-B:778/788+SYMBOLS-I/J stand; 1098B afl-exact
   2c3d40..2c418a per SYMBOLS-J:753) = 2c3d40 head + 2c3d9e mid0
   + 2c3db8 mid1 (polar call 2c1790) + 2c3e33 ring-leg-A gate
   + 2c3e5a ring-loop-A (divl [rdi+0x80] @2c3e8f) + 2c3f65 ring-tail
   + 2c3f6d A-fragment (A-owned, singleton gates inside logical body)
   + 2c3ffd direction-tail (pow 9bdfc0, alt gate 40000.0)
   + 2c40da tail (ring-leg-B + quad call 2c0de0 @2c4106) -- cite all
   nine entries together; extent closes 2c418a ret. Fields walked:
   ctx floats [rcx+0xac/b0/b4], ring [rdi+0x78 entries/+0x80 cap/
   +0x84 head/+0x88 count], out floats [rbx+0..0x1c], div 10000.0f
   [0x140bb4d44], weight 0.2f [0x140bb3ff0], scale 0.3999f
   [0x140bb40cc] + 1e-4f [0x140bb3d18], alt 40000.0 f64 [0x140bb4a08],
   pow coeff 2.24e-05f [0x140bb3d00] + 5.36f [0x140bb4984].
   Independent head NEW s391: 2c4190 tile patch dual container reset
   (containers at [rcx+0x38]/[rcx+0x10], ring clear 8da7d0 x2 + free
   9b6ac0 x2; tail-jmp host 5f40a0 + 2 NOENTRY thunks).
   Debug-draw body (head NEW s391: tile_debug_draw_color_table_
   triangles 2c5a70) = 2c5a70 head (16-entry ARGB table @[rbp-0x40..-0x4]
   + 17th 0xffaaccff in mid; slot-init loop 1d7b60 x16 descending)
   + 2c5ba5 mid (per-tri 1bec10 x3) + 2c5ec2 legb (cross/normal,
   shading consts (-1,-3,-2), 1bee00 x1, sil flag skip) + 2c6463
   epilogue (cookie 95c3a0) -- correcting chunks minted s391, cite
   all four together; extent 2c5a70..2c64a8. Host 57a150 flag bit
   0x100 -> r9b (B:446/J:462 stand).
   Patch ctor/dtor pair NEW s391: 2c64b0 tile_patch_identity_matrix_ctor
   (0x168 elem, zero + 1.0-f64 seeds at [+0x68/90/b8/e0/e8/110/138/160],
   lea x3) + 2c65d0 tile_patch_subobject_container_dtor (free [obj+0x10]
   if [obj+0x18]!=0 + 8d0640 ring clear, lea x10); host 570800
   construct_array 95c9f8(elem 0x168,count 4,ctor=[rsp+0x20]=2c65d0,
   dtor r9=2c64b0) walked verbatim -- slot roles per call shape, 95c9f8
   signature not relitigated. Unowned callee 8d0640 (220B, 8d0630 call,
   stride-72 elems) named positionally in 2c65d0 row only.
   Independent head NEW s391: 2c6620 tile_patch_randomized_param_init
   (color bytes [rcx+0x44..46] pow 9bdfc0 x4, rand 9b379c x9 affine
   maps, mat compose 178570 x2, dst qwords [+0x180..190]->[+0x60..70],
   host 6ba0). Record-only A-fragment 2c3f6d stands (not re-minted).
   Flag-word census UNCHANGED s391: 41 mechanical words, 0 NEW
   (no flag funclets walked). */
/* E s392 comment-only (no struct definitions): band 2c6d39..2cc690 walked.
   Correcting chunks minted s392 (split-entry discipline as s389-s391):
   clock_scale_environment_entry_update 2c6ba0 (G head stand,
   symbols.txt:3110+G:155) = 2c6ba0 head (rand 2c6620 call @2c6c6a +
   wind sample 2bdfd0 @2c6cd1 + vcall [rax+0x128] @2c6d23) + 2c6d39 tail
   (ring legs stride 0x1d0, divl [rdi+8] @2c6dbd, decay 0.98f, jitter
   rand x3 + pow 9bdfc0, memcpy 9a1120) + 2c7314 epilogue (cookie
   95c3a0) -- cite all three together; extent 2c6ba0..2c7346.
   audio_lightning_flash_fade_update 2c88f0 (D head stand,
   symbols.txt:3114+D:600/1174) = 2c88f0 head (push/sub, jae skip
   @2c88fe) + 2c8904 tail (rand affine, stores [+0x2f8..304]) +
   2c898b mid (rand%3 ->[+0x28], sin/cos angle ->[+0x2c..4c]) +
   2c8a25 tick ([+0x310]=0.5f) + 2c8a3e epilogue (defaults 90000.0f/
   10000.0f, [rbx]++, *0.85f clamp) -- cite all five together;
   extent 2c88f0..2c8aa5.
   wind_float_ring_catchup_tick_Bcost 2c9700 (B head stand,
   symbols.txt:3116+B:1156) = 2c9700 head (stores [r9+0/8/0x10]->
   [rcx+0x40/48/50], loop call 8d02b0+2c90d0) + 2c9796 tail
   (stride-0x1d0 ring legs, divss @2c98c3, sqrt/angle/mat legs,
   ring-remove/free/shrink) + 2ca39c epilogue (cookie 95c3a0) --
   cite all three together; extent 2c9700..2ca3ba.
   cloud_patch_param_fill_positions 2ca6a0 (E head NEW s392) =
   2ca6a0 head (3 alloc blocks 0xfa0/0x3e80/0x3e80) + 2cac3a jitter
   (6 rand legs) + 2cae00 epilogue -- correcting chunks minted
   s392, cite all three together; extent 2ca6a0..2cae31.
   Independent heads NEW s392: 2c7940 tile_texture_gen_cloud_mesh
   (10000-quad/0x2710 LCG cloud mesh, allocs 40000/60000, texture
   bucket 9007a0 @2c7fbd; hosts 7350 + 790850); 2c8ce0
   cloud_mesh_load_and_scatter (7 cloud_02..08 mesh legs via
   8cb740/17ca10/20f8a0, scatter loop calls 2c90d0 + unowned
   8d02b0; hosts 5e7b20/5f5c40); 2c90d0 cloud_patch_scatter_one
   (inline LCG x3 on [+0x5c], idiv [obj+0x30] word, poly 9bc920
   x2, mat compose 178570 x2; hosts 8ce0 + 9700); 2ca3c0
   tile_patch_water_shader_param_init (0x140 obj, mat3 176860
   @[+0x118], 75.0f @[+0x13c]; hosts 5e6940/899440); 2ca540
   cloud_patch_param_ctor (pi/2 sin/cos, calls 2ca6a0 + 4x
   (20ff20+index-build); hosts 5e7b20/5f5c40); 2cae40/
   2cb040/2cb1a0/2cb300 cloud_patch_index_buffer_build[_b/c/d]
   (cb040/cb1a0 byte-twins differing only [+0x50] vs [+0x78];
   cb300 extra 2cc2d0 vertex-transform tail @2cb451; sole caller
   2ca540); 2cc690 cloud_patch_offset_accumulate (3 stride-5
   accumulate blocks, spawn counter [+0xc8]>=60, ring-pop legs;
   hosts 5ebd20/5f6910). RECORD-ONLY (no mint): 2cce50 gap body
   (1301B to 2cd355 ret, containing()==None, sole caller
   2cc690 @2cc89a -- clamp loop step [obj+0x13c]*0.5f) + 8d02b0
   head (sighted via 8ce0/9700) + 8d04b0 (sighted via 7940) --
   walk/mint only if a lane claims them (validator rejects gap
   heads per s375 watch discipline). Flag-word census UNCHANGED
   s392: 41 mechanical words, 0 NEW (no flag funclets walked). */
/* E s393 comment-only (no struct definitions): band 2cdf43..2cfc50 walked.
   Correcting chunks minted s393 (split-entry discipline as s389-s392):
   definition_mesh_append_one_pair_to_extract_variant 2cdf10 (E head stand,
   SYMBOLS-E:710 + symbols.txt:3127+I:277) = 2cdf10 head (51B, jbe-epilogue
   @2cdf3d) + 2cdf43 loop (569B: alloc 8cffc0 @2cdf79, 4x4 copies,
   divl slot rec56 stride 0x38 x3, aabb 185020 @2ce0c6, kind
   [rec+0x10c] 0/1/2 by r15-vs-[r13+{40,58,70}]) + 2ce17c epilogue
   (12B) -- cite all three together; extent 2cdf10..2ce188 = 632B.
   definition_mesh_group_record_append_loop 2ce2d0 (head stand,
   symbols.txt:3129+G:2207) = 2ce2d0 head (38B, jbe-epilogue @2ce2f0) +
   2ce2f6 body (352B: alloc 8cffc0 @2ce335, [rec]=lea[rcx+0x30], 4x4
   copies x2 re-reading r14, divl-by-[rbp+0x48] x2) + 2ce456 epi-
   logue (12B) -- cite all three together; extent 2ce2d0..2ce462 = 402B.
   definition_mesh_append_one_pair_to_extract 2cea60 (E head stand,
   SYMBOLS-E:315/709 + symbols.txt:3130) = 2cea60 head (84B staging,
   jbe-epilogue @2ceaae) + 2ceab4 loop (993B: slot_array_resize_28
   8e96e0 @2ceb58, vert mulss legs, tag-byte select vs (ff/9b/37,7d,3),
   idx resize_2 8ed3d0 x2 @2ceda4/cee08) + 2cee95 epilogue (7B) --
   cite all three together; extent 2cea60..2cee9c = 1084B.
   Independent heads NEW s393: 2ce470 definition_mesh_triangle_box_
   segment_test (1513B, 13 sites / 5 host fns stand, box_segment_param_
   solve 188610 @2ce9c4, zero-block helper @184fd0 x3-loop RECORD-ONLY
   below); 2cfc50 tile_patch_param_block_zero_init (85B, 0x74 block,
   1.0-bits @+0x30/44/58/6c; sole lea host editor ctor @899cef into
   95c9f8).
   RECORD-ONLY (no mint): 2cce50 gap body (1301B to 2cd355 ret,
   containing()==None, 2 callers s393: 2cc690 @2cc89a + 7425a0
   @746798 -- second caller found s393, clamp loop step
   [obj+0x13c]*0.5f) + 2cd4c0 gap micro (11B: [rcx]=-1, rax=rcx, ret;
   sole caller 2cd4d0 @2cd546 x3-loop) + 184fd0 gap micro (48B zero
   helper, ret @184fec; sole caller 2ce470 @2ce553 x3-loop) -- walk/
   mint only if a lane claims them (validator rejects gap heads per
   s375 watch discipline). Flag-word census UNCHANGED s393: 41
   mechanical words, 0 NEW (no flag funclets walked). */
/* E s394 comment-only (no struct definitions): band 2cfd8e..2dd477 walked.
   Correcting chunks minted s394 (split-entry discipline as s389-s393):
   surface130_subobj40_build_geometry 2cfcb0 (E head stand,
   SYMBOLS-E:715 + symbols.txt:3135+J:141, s66 21536B claim) = head
   2cfcb0 (222B, free x2 @2cfd3a/5e, imul-shape @2cfd8a) + cfd8e
   template/variant (1200B: movups shape-row x7, eax==0/==3 dispatch,
   resize_2 x9, jmp 2d4e1c @2d0230) + d023e alt-rot (2697B: xmm10=0,
   resize_28 x7/resize_2 x9) + d0cc7 color (2612B: ebx->color chain
   ff00a3ff/ff808000/ffff6000/ff000000/ffffffff, sin x3+x3) + d16fb
   main-emit (14113B: resize_2 x72/resize_28 x33, shared tail @2d4df0)
   + d4e1c tail-dispatch (47B: cmpb [rbp+0x120] je epilogue @2d5080)
   + d4e4b post-emit (645B: epilogue cookie+ret @2d5080-ac) -- cite
   all seven together; walked extent 2cfcb0..2d50ac(ret) = 21500B.
   surface130_subobj_b8_build_geometry 2d50d0 (E head stand,
   SYMBOLS-E:716 + symbols.txt:3136+J:142, s66 34000B claim) = head
   2d50d0 (205B, free x2 @2d5165/82, imul @2d5199) + d519d template/
   variant (4584B: resize_2 x51, jmp 2dd448 @2d636d) + d6385 alt-rot
   (114B: xmm12=0, ja 2dd436 @2d63ee, jmp-table [0x1402dd580]) +
   d63f7 main-emit (8751B: resize_2 x51/resize_28 x21) + d8626 color
   (2751B: color chain, sin x3+x3) + d90e5 second-emit (17233B:
   resize_2 x54/resize_28 x19, shared tail @2dd42d) + dd436 xmm-
   restore (18B) + dd448 tail-dispatch (47B: cmp r15b,[rbp+0x5f0]
   je epilogue @2dd555) + dd477 post-emit (297B: epilogue ret
   @2dd57e) -- cite all nine together; walked extent
   2d50d0..2dd57e(ret) = 34030B.
   RECORD-ONLY (no mint): 2dd5a0 (1049B, i6188, next unowned --
   s395 band head). Flag-word census UNCHANGED s394: 41 mechanical
   words, 0 NEW (no flag funclets walked). */
/* s395 E additions: surface130 tail band 2dd5a0..2de2ee.
   - 2dd5a0 INDEPENDENT (fresh prologue, ret @2dd57e precedes):
     ring header +0x08 divA, +0x0c baseIdx, +0x10 triCount(limit>2),
     +0x18 elemBase, +0x20 divB, +0x24 addTerm, +0x00 wordPtr
     (word(e)=*(u16*)(wordPtr+2*((e+addTerm)%divB)) -- computed
     inline @2dd651/66c/68a; elem stride 0x1c via imul @2dd668).
     Stack tri [rsp+0x60..]: v0[0..2] qword x3, v1/v2 at
     [rbp-0x70..-0x30] (walked s395).
   - 2ddc90 dst layout: +0x00 edx,+0x04 r8d,+0x08 r9d,+0x0c stack50,
     +0x10/+0x18 zero-then-strlen, +0x20 qword,+0x28 dword,
     +0x2c/+0x30/+0x34 floats, +0x38/+0x3c dwords, +0x40 qword,
     +0x48/+0x49 bytes, +0x50 zero, +0x58.. zero-block (0xa8 span).
   - 2dde00 clear: pairs (+0x68 ptr,+0x70 count) free-if-count,
     (+0x38,+0x40), +0x44 dword zero, subparts +0x28/+0x18/+0x08
     via 8d1070/8d1170/8d1290 edx=0; wrapper 2dde90 operates on
     this+0x58 subobj + [+0x10]/[+0x18] slot.
   - 2de260 group (142B walked): this+0x80 arr, +0x88 divisor,
     +0x8c startIdx, +0x90 count; key u16 in dx; hit -> 8cfa90
     (rcx+0x80, edx=r8d index).
   - 2de2f0 dst vec2: +0x00 x, +0x04 y(angle-remapped/normalized);
     src polar rdx: +0x00/+0x08 doubles, +0x10 double gate.
   RECORD-ONLY (no mint): 2dded0 NOENTRY gap id-mapper (707B gap
   @2ddecd..2de190; switch ((i32)*(u32*)rcx - 0x52) cmp 0x42 ja
   ret0, jmp-table [0x1402de084] RVA table 67 entries -> 67 mov-
   imm-ret legs @2ddef3..2de07e + ret0 @2de07f; E8 callers x7
   {6be1b0 scene_render_traversal x2 @6c152c/19c3, 727b00 @727d16,
   751d70 build_interaction_result_text @756346, 78ab50 x2
   @78ae30/b046, 78bfa7 @78c148} -- lane decides), 2de190 (206B,
   E8x3 {54a300 vehicle_sync_physics_apply_blob, 85f6a0 x2}), 2de5e0
   (234B settings lane, C/D/G), 2def20/2df210/2df6d0 (UI ctor-shape
   begins interleaved with C-owned UI vtables -- C lane, RECORD-ONLY
   s395). Flag census UNCHANGED s395: 41 mechanical, 0 NEW. */

/* s396 E additions: NONE minted. Band 2e5d10..2e724c audited RECORD-ONLY:
   every unowned .pdata begin is a fall-through/CORRECTING leg of an
   already-owned head (G text_glyph_quad_layout 2e5d10 chain to ret
   @2e5e89; B/G/H/I/J GL-upload chains 2e6850/2e6a40/2e6c30 to epilogues
   @2e6a36/2e6c26/2e6e66; G/I Lua close-wait 2e71c0 to ret @2e723e).
   NOENTRY gap bodies in 2df860..2e5d10 (E-lane C/G UI run): 2e34b0
   ((u8)[[rcx+0x68]->+0x70] setter), 2e3f50 (++*[rdx+0xe0] toggle),
   2e4350 (rcx=[rcx+0x18]; jmp 0x14024c460 trampoline), 2e5070 (131B+
   zero-fill, E8 caller 3c72c0 -- handed to lane).
   Flag census UNCHANGED s396: 41 mechanical, 0 NEW. */
/* s397 E additions: NONE minted. Band 2e7250..2f00cf audited RECORD-ONLY:
   every unowned .pdata begin is a fall-through/CORRECTING leg of an
   already-owned head (G lua_micro_map_* 2eb420/2eb730 chains to rets
   @2eb72a/@2eba36; G slot listen rings 2ecb60/2ecf20/2ed2c0 to rets
   @2ecbbe/@2ecf7e/@2ed312; G slot_floats integrate 2ed860 to ret
   @2ed96b; G/B physics_pos_sample_project 2eec20 chain to ret @2ef895;
   B/G vehicle_body_float_blend_masked 2ef8a0 chain to ret @2efdde;
   G/I terrain_slot_pair_blend 2efde0 chain to ret @2f0aee -- see
   PROGRESS-E s397 findings 1-2 for leg lists and endorsed-inside notes).
   NOENTRY gap bodies in band (handed to lanes, none minted):
   2ebfb0/2ebfc0 (12B zero-word + 828B struct copy, G-named ebfc0),
   2ec5c0/2ec5d0 (byte setter/clearer @+0x18), 2ec780/2ec790 (float
   setter/clearer @+0x18), 2ecbc0 (82B zero-fill @+0x18..+0x98),
   2ecd80 (73B vec-field copy src->dst+0x18), 2ecf80/2ed200/2ed4b0
   (+0x18 jmp trampolines to 2ec300/2ebfc0/2ec510), 2ed500 (48-caller
   zero-init + [obj+0x44]=20.0f), 2ed620 (13-leg [obj+0x0c+i*4]*60*10
   selector), 2ed780 (223B float integrator, ret @2ed85e), 2eda60
   (13-leg 0/1 mask), 2edaf0/2edb70 (13-leg blend selectors, B/G-owned),
   2ee040 (655B pair lerp, ret @2ee2ce), 2ee6b0 ([obj+0x20]!=0
   predicate, 43 callers), 2ee720 (13-leg weighted sum ->[rcx+0x34]).
   Flag census UNCHANGED s397: 41 mechanical, 0 NEW. */

/* s398 E additions: NONE minted. Band 2f0af0..2f8d40 audited RECORD-ONLY:
   every unowned .pdata begin is a fall-through/CORRECTING leg of an
   already-owned head (B/G/H water_plane_height_sample_2f75a0 chain to ret
   @2f7704; B/G/I water_surface_plane_query chain to ret @2f7912;
   G/I microhelper_vehicle_body_octree_insert chain to ret @2f892e -- see
   PROGRESS-E s398 findings 1-2 for leg lists and endorsed-inside notes).
   NOENTRY gap bodies in band (handed to lanes, none minted):
   2f0c30 (24B [rcx+0x20]-gated xyz setter), 2f1190 (32B [rcx+0x20]
   null-gated z-lerp), 2f1760 (49B settings-by-index selector,
   edx<=8 -> f32 const table), 2f1a10 (2326B settings/triple
   producer, edx 0..0x39 jmp-table @2f1ca0), 2f5450 (602B
   bitfield-pair producer, edx 0..0x1d jmp-table @2f5680),
   2f7930 (28B rax-chain setter tail of the 2f7913 gap),
   2f8cc0 (120B surface130_from_xml downstream selector).
   Flag census UNCHANGED s398: 41 mechanical, 0 NEW. */
/* s399 E additions: NONE minted. Band 2f8d40..3013c0 audited RECORD-ONLY:
   every unowned .pdata begin is a fall-through/CORRECTING leg of an
   already-owned head (G ptr_ring_remove_by_value 2fbc90 chain to ret
   @2fbd7f; B vehicle_body_particle_system_b_tick 2fbe90 chain to ret
   @2fc87c; B/G particle_tail_tick_pop_front 2fc880 chain to ret
   @2fcc7c; B vehicle_body_particle_system_a_tick 2fd4e0 chain to ret
   @2fdbb6; B particle_cfg_tick_update_spawn 2fdbc0 chain to ret
   @2fe203; B/G micro_particle_ring_spawn_cursor 2fe790 chain to ret
   @2fea46; G microhelper_particle_ring_spawn_cursor 2fea50 chain to
   ret @2fedf3; G microhelper_random_box_points_fill 300e60 chain to
   ret @3013b2 -- see PROGRESS-E s399 findings 1-4 for leg lists and
   endorsed-inside notes). NOENTRY gap bodies in band (handed to lanes,
   none minted): 2f9320 (816B slot_direction vec3 triple producer,
   [rcx+0x38] 0..0x42 jmp-table @2f95c8/@2f95f4 + [rcx+0xc] 0..5
   sub-table @2f9638; E8 x5, caller fns 7d6740 x2 / 4a3890 / 7dccd0 /
   7dd4cb), 2f9f20 (70B ternary code mapper, (rcx)/(+4)/(+8) 1/-1 ->
   0..5; E8 x1 from 7d6740 @7d7801).
   Flag census UNCHANGED s399: 41 mechanical, 0 NEW. */

/* s400 E additions: NONE minted. Band 3013c0..302620 audited RECORD-ONLY:
   every unowned .pdata begin is a fall-through/CORRECTING leg of an
   already-owned head (E/B/I/J 301900 chain to ret @301a31 (legs
   30191c/3019b3); G microhelper_particle_cloud_fill_b 301a40 chain to ret
   @301dec (legs 301aff/301dd4); G microhelper_particle_velocity_update_b
   301df0 chain to ret @302047 (legs 301e66/301ef0); D
   audio_object_spawn_particles 302050 chain to ret @302386 (legs
   3020cc/30237a); G microhelper_particle_velocity_update_c 302390 chain
   to ret @302615 (legs 302421/3024b0) -- see PROGRESS-E s400 findings
   1-5). Neighbour anchor 3013c0 microhelper_deferred_geometry_spawn_i
   (G-owned, untouched s400). Hosts re-sampled s400 (~s400 due, full
   dumps): 2b6c20 (3375B, owners=[] strict, qword 0x140b68408), 3d1180
   (1747B, owners=[] strict, qword 0x140b75438), 2be295 (1671B,
   owners=[] strict, no qword) -- all stay record-only until their lanes
   call. Flag census UNCHANGED s400: 41 mechanical, 0 NEW. */
/* s401 E additions: NONE minted. Band 302620..304840 audited RECORD-ONLY:
   every unowned .pdata begin is a fall-through/CORRECTING leg of an
   already-owned head (B/D particle_emitter_spawn_104 / audio_particle_named_spawn_b
   302620 chain to ret @302b9c (legs 302808/302b77); B/I/J particle_emitter_remove_104
   302ba0 chain to ret @303082 (legs 302bce/302db3/302dbb/30303f); G/J
   slot_particle_node_init_or_append / particle_ring72_append_from_src 303090 chain
   to ret @3033f8 (legs 303270/3033e3); G microhelper_particle_velocity_update
   304520 chain to ret @304762 (legs 30457c/30474a); G
   microhelper_particle_state_scan 304770 chain to ret @30483b
   (legs 3047ac/3047f3) -- see PROGRESS-E s401 findings 1-5 for leg lists
   and endorsed-inside notes). Neighbour anchor 304840
   microhelper_triple_ring_lazy_holder (G-owned, untouched s401).
   Hosts carried RECORD-ONLY s401 (next full re-grep ~s410): 2b6c20
   (3375B, owners=[] strict, qword 0x140b68408), 3d1180 (1747B,
   owners=[] strict, qword 0x140b75438), 2be295 (1671B, owners=[]
   strict, no qword) -- all stay record-only until their lanes call.
   Flag census UNCHANGED s401: 41 mechanical, 0 NEW. */
/* s402 E additions: NONE minted. Band 304840..307190 audited RECORD-ONLY:
   every unowned .pdata begin is a fall-through/CORRECTING leg of an
   already-owned head (F/G/I particle_color8_blend_clamp_f /
   micro_color8_blend_clamp 306660 chain to ret @3067c9 (legs 306682/30672f);
   B/F/G/I ring96_erase_compaction_67d0_Bcost /
   particle_ring_integrate96_lambda_* / microhelper_particle_ring_integrate96
   3067d0 chain to ret @306bce (legs 306801/306897/306b97); B/G/I/J
   particle_ring_integrate72_Bcost / microhelper_particle_ring_integrate72
   306d00 chain to ret @306f9a (legs 306d21/306f88); G/J
   slot_tri_ring_append_blend / particle_ring72_append_zeroed 306fa0 chain
   to ret @307183 (legs 306fd5/307173) -- see PROGRESS-E s402 findings 1-4
   for leg lists and endorsed-inside notes). Neighbour anchors 304840
   microhelper_triple_ring_lazy_holder (G-owned, census-only s402) and
   307190 microhelper_str16_temps_clear (G-owned, untouched s402).
   NOENTRY gap body 306bd0 (27B int3-bounded-site predicate, 13 E8 callers,
   first E-lane sighting s402 -- record only, owner lane decides, do not mint).
   Hosts carried RECORD-ONLY s402 (next full re-grep ~s410): 2b6c20
   (3375B, owners=[] strict, qword 0x140b68408), 3d1180 (1747B,
   owners=[] strict, qword 0x140b75438), 2be295 (1671B, owners=[]
   strict, no qword) -- all stay record-only until their lanes call.
   Flag census UNCHANGED s402: 41 mechanical, 0 NEW. */
/* s403 E additions: NONE minted. Band 307190..309160 audited RECORD-ONLY:
   every unowned .pdata begin is a fall-through/CORRECTING leg of an
   already-owned head (G microhelper_fixed_step_append 308780 chain
   to ret @30885c (legs 3087a6/30884d) -- see PROGRESS-E s403 finding 1
   for leg list and endorsed-inside note). Neighbour anchors 307190
   microhelper_str16_temps_clear (G-owned, census-only s403) and
   309160 microhelper_deferred_geometry_spawn_j (G-owned, untouched
   s403; i6577 7876B mega-body). Prefab-table head 307a00 name split
   G microhelper_particle_prefab_table_init vs I/J
   steam_workshop_holder_tile_populate* -- CONFLICTS stands, no E
   settlement (s403 finding 3). NOENTRY gap bodies in band: NONE
   (all 10 gaps pure int3, zero non-int3 bytes -- s403 finding 2,
   negative census). Hosts carried RECORD-ONLY s403 (next full
   re-grep ~s410): 2b6c20 (3375B, owners=[] strict, qword
   0x140b68408), 3d1180 (1747B, owners=[] strict, qword 0x140b75438),
   2be295 (1671B, owners=[] strict, no qword) -- all stay
   record-only until their lanes call.
   Flag census UNCHANGED s403: 41 mechanical, 0 NEW. */
/* s404 E additions: NONE minted. Band 309160..30e4e0 audited RECORD-ONLY:
   every unowned .pdata begin is a fall-through/CORRECTING leg of an
   already-owned head (G microhelper_deferred_geometry_spawn_l 30bb00
   chain to ret @30c133 (legs 30bb49/30bb72/30c111/30c11a); G
   microhelper_particle_ring_remove_first 30def0 chain to ret @30e0ce
   (legs 30dfd0/30e0c1); G microhelper_obstacle_fade_factor 30e260
   chain to ret @30e434/@30e4d8 (legs 30e296/30e2b1/30e3bd/30e3e5/
   30e435) -- see PROGRESS-E s404 findings 1-3 for leg lists and
   endorsed-inside notes). Neighbour anchors 309160
   microhelper_deferred_geometry_spawn_j (G-owned, census-only s404;
   i6577 7876B mega-body -- legs not walked) and 30e4e0
   microhelper_pose_apply_dispatch (G-owned, untouched s404).
   NOENTRY gap bodies in band: 30e190 (85B setter, E8x2) / 30e1f0
   (76B setter, E8x1) / 30e240 (21B setter, E8x1) -- all sole-caller
   85f6a0, no .pdata entry, RECORD-ONLY (s404 finding 4). Hosts
   carried RECORD-ONLY s404 (next full re-grep ~s410): 2b6c20
   (3375B, owners=[] strict, qword 0x140b68408), 3d1180 (1747B,
   owners=[] strict, qword 0x140b75438), 2be295 (1671B,
   owners=[] strict, no qword) -- all stay record-only until their
   lanes call.
   Flag census UNCHANGED s404: 41 mechanical, 0 NEW. */
/* s405 E additions: NONE minted. Band 30e4e0..314720 audited RECORD-ONLY:
   unowned leg-chains of already-owned heads (G
   microhelper_ring_capacity_ensure32 30f1a0 chain to ret @30f2d9
   (legs 30f20f/30f2af); E/I/symbols oil_node_table_build_from_ring
   311960 chain to ret @311c8c (legs 3119c5/311c7d); E/I/symbols
   heightfield_layer_buffers_stream_copy 3129f0 chain to ret
   @312a8c (legs 312a0f/312a59); B/E terrain_point_surface_sample
   314470 chain to ret @314713 (legs 3144c9/3146fb) -- see PROGRESS-E
   s405 findings 1-4 for leg lists and endorsed-inside notes).
   Independent unowned begins in band (NOT legs; RECORD-ONLY, no mint
   pending lane call + validator watch pass): thunk pair
   3113d0 (E9->8cd3d0, E8x2+E9x9) / 3113f0 (E9->8cd270, E8x2+E9x9);
   sized-release pair 311410 (0x30/0x10, E8x5+E9x15) /
   311470 (E9->8eafa0 edx=0, E8x1+E9x8); dec-refcount+free quintet
   311490 (0x128) / 3114f0 (0x140) / 311550 (0x28) / 3115b0 (0xd0)
   / 311610 (0x20) -- all 87B shape, dec [blk+8] + sized frees via
   95c65c + zero [rcx], owners=[] strict s405 (finding 5);
   vt-seed dtor 311670 (54B, E9x6, lea qword 0x140b59048 ->
   [rcx], call 2fbc90, zero [rcx+8]). Neighbour anchors 30e4e0
   microhelper_pose_apply_dispatch (G-owned, census-only s405;
   491B NOENTRY gap below it) and 314720
   c_scene_object_interactable::init_construct (E-owned, untouched
   s405). NOENTRY gap bodies in band: 491B-gap setters
   30e600/30e640/30e660/30e680/30e6b0/30e6f0/30e760/30e7a0/
   30e7c0 (E8x1 each, E8x2 for 30e7a0; sole callers 40f3a0 /
   3c72c0; finding 6) / 313e80 indexed getter (43B, E8x1 from
   6be1b0; finding 7) -- all no .pdata entry, RECORD-ONLY s405.
   Hosts carried RECORD-ONLY s405 (next full re-grep ~s410): 2b6c20
   (3375B, owners=[] strict, qword 0x140b68408), 3d1180 (1747B,
   owners=[] strict, qword 0x140b75438), 2be295 (1671B,
   owners=[] strict, no qword) -- all stay record-only until their
   lanes call.
   Flag census UNCHANGED s405: 41 mechanical, 0 NEW. */
/* s406 E additions: NONE minted. Band 314720..317310 audited RECORD-ONLY:
   owned interactable/tile_zone cluster 314720..316470 + 316bb0
   (census-only s406 -- E/I/symbols interactable_* heads 314930/
   314b20/314be0/314cd0/314db0/314e60/315360/315520/315a60/315b10/
   315cd0, E c_scene_object_interactable::init_construct 314720 +
   spawn_construct 315d50, D/I/symbols tile_zone load 315eb0 +
   save 315fe0, E/I/symbols finalize_bounds_matrix 316470, E
   tile_zone spawn_construct 316bb0 -- see PROGRESS-E s406).
   Unowned chain 316ed0 (55B head) + 316f07 (383B main leg) +
   317086 (26B epilogue leg) = one logical 464B body to ret
   @31709f (ring-divisor + matrix-transform append; RECORD-ONLY,
   no mint -- internal legs, E8x1 on head 316ed0 only from 56d500,
   zero refs on legs; finding 1).
   Independent unowned begins in band (NOT legs; RECORD-ONLY, no mint
   pending lane call + validator watch pass): tail-jmp pair
   316400 (77B, E9->316470, qword 0x140b4f3a0) / 316450 (31B,
   E9->316470, qword 0x140b4f3b0); float registrar 3166f0 (931B,
   qword 0x140b4f3e0, stores xmm1/2/3 -> tile_zone +0x204..22c via
   gap setters, names size/outer_scale/outer_offset/...);
   vslot wrapper 316aa0 (91B, call *vt+0 then *vt+0x60, byte
   [r+0x270] -> +0x1e8, qword 0x140b4f3d0); refcount dtor 316b00
   (135B, dec [blk+8] + sized frees 0x128/0x10/0x318 via 95c65c,
   qword 0x140b4f278); tiny wrapper 316b90 (23B, E8x1 from 40f3a0,
   call 8eaef0, ret this); vt-seed dtor 3170a0 (111B, lea
   0x140b63be8 -> [rcx], free +0x20/+0x10, sized free 0x78 if flag,
   qword 0x140b73c20); flag-name registrar 317110 (278B, E8x1 from
   9036df, strings description/short_description); ret-this
   wrapper 317230 (223B, E8x4, calls hash 317310) -- all owners=[]
   strict s406 (finding 2).
   NOENTRY gap bodies in band: jmp [rax+0x140] tail 314da0
   (lea-rip targets 314ecc/316755); byte/dword accessor quintet
   314e10 (get +0x268) / 314e20 (set +0x268) / 314e30 (get +0x26c) /
   314e40 (set +0x26c) / 314e50 (set byte +0x271) (lea-rip from
   314e60 cluster); flag-bit pair exchange 315990 (cmp +0x270/+0x1e8,
   qword 0x140b18890); vt+0x108/+0x110 forwarders 315c90/315cb0
   (qwords 0x140b18828/1830); vec3 get/set pair 3163c0 (dword get
   +0x204/208/20c, qword 0x140b4f3c0) / 3163e0 (float set +0x204/
   208/20c + jmp finalize, qword 0x140b4f3b8); float-set mortise
   316690 (+0x210/214/218 -> jmp finalize) / 3166b0 (+0x21c/220/224
   -> jmp) / 3166d0 (+0x228 ret) / 3166e0 (+0x22c ret) (lea-rip from
   3166f0) -- all no .pdata entry, RECORD-ONLY s406 (findings 3-4).
   Hosts carried RECORD-ONLY s406 (next full re-grep ~s410): 2b6c20
   (3375B, owners=[] strict, qword 0x140b68408), 3d1180 (1747B,
   owners=[] strict, qword 0x140b75438), 2be295 (1671B,
   owners=[] strict, no qword) -- all stay record-only until their
   lanes call.
   Flag census UNCHANGED s406: 41 mechanical, 0 NEW. */
/* s406 CORRECTION (body sizes only): quintet getters 314e10/
   314e30 are 9B, setters 314e20/314e40/314e50 are 7B; mortises
   3163e0/316690/3166b0 are 29B each, 3166d0/3166e0 are 9B each
   (see PROGRESS-E s406 addendum). Shapes unchanged. */
/* s407 E additions: NONE minted. Band 317310..31fa10 audited RECORD-ONLY:
   owned vehicle-definition load/postinit cluster 317310..31e330 +
   31edc0/31f210/31f900 (census-only s407 -- G md5_hash_object_buffer_fields
   317310, J vehicle_definition_populate_blob_ring48 3174e0,
   B/D/I/J tick_state_ctor_cluster_176a0/c_vehicle_definition::ctor
   3176a0 (CONFLICTS row stands), J vehicle_definition_load_file
   317f30, J/I vehicle_definition_init_with_flags(_thread) 318220
   (CONFLICTS row stands), B/J vehicle_definition_ctor_reset
   318310 (+A vehicle_editor_unrelated_qword_init alias),
   B/D/E/I/J vehicle_definition_xml_load 318e30 (CONFLICTS row
   stands), D/I/J vehicle_definition_audio_name_resolve 31a860,
   D/I audio_register_library_entry 31a980 (+J subobj alias at
   same head via 31a860), D/I vehicle_definition_type_extras
   31ab90, E/J vehicle_definition_load_microprocessor_meshes
   31b0e0, J vehicle_definition_postinit_ensure3 31b360,
   D/I/J vehicle_definition_postinit 31e330,
   D/I audio_sound_library_insert_or_get 31edc0,
   G scene_lua_build_fallback_sender_name 31f210,
   J component_slot64_clone_filtered 31f900,
   J vehicle_definition_voxels_render 31fa10 (band anchor,
   census-only s407) -- see PROGRESS-E s407).
   Independent unowned begins in band (NOT chains/legs -- all seven
   joint-walked clean with ret-inside-own-span + int3 pads, zero
   interior-branch hits (e407_scan2 interior s407 = 0); RECORD-ONLY,
   no mint pending lane call + validator watch pass):
   postinit-ensure mesh register fns called once each from
   vehicle_definition_postinit 31e330 (type-gated sub-register
   pattern shared with owned siblings 31a860/31b0e0/31b360):
   31b420 (2552B, E8x1 @31e7e7 fn 31e330, instrument-display mesh
   ladder: panel/dial/dial_dynamic/dial_backlight/gauge/.../
   seven_segment(+seg_1..6)/flip_button/radial/bar -- 27x
   (reserve 17ca10 + register 2cdd40 + memcpy 9a1120) triples +
   3x ensure 31a860); 31be20 (655B, E8x1 @31e813 fn 31e330,
   shell/cart/muzzle overrides: component_shell_l/xl/xxl_override
   + component_cart_l_spent + fx_muzzle_flash -- 5 triples + 4x
   ensure); 31c0b0 (5174B, E8x1 @31e7be fn 31e330, inventory
   outfit/equipment ladder: bomb_disposal/chest_rig/black_hawk/
   plate_vest/arctic/.../flaregun_ammo/flashlight/hose/night_
   vision/oxygen_mask/radio/.../whistle/space_suit/firefighter
   -- 53x (reserve + 20f8a0 + memcpy + free 9b6ac0) quads + 3x
   ensure); 31d4f0 (3054B, E8x1 @31e7fd fn 31e330, tank-track/
   coaster-wheel sub-register: tank_track_wide/medium/large/small
   + coaster_wheel_2/... -- 22x ensure 31a860 + 20x free 9b6ac0);
   31e0e0 (591B, E8x1 @31e95e fn 31e330, type-ring name resolve:
   5x ensure 31a860 ([def+0x768/778/788/798/7a8] gated) + ring-
   slot append loop divl [r14+8] @31e215/@31e283 + fallback
   183bc0 @31e30c when [def+0x2d08]==0, gated [def+0x2cf8]!=0,
   mode byte [rcx+0x40]==0 entry gate);
   name-resolver fns (scene/component def_ key lane): 31f460
   (817B, E8x1 @61232d fn 611c00, builds def_+<name@rcx+0x288>+
   _s_desc / def_+..._desc keys via 17ca10/17b9a0/20eca0 +
   2425b0 lookup; returns rdx arg); 31f7a0 (342B, E8x2
   @605a09 fn 6055b0 + @60b756 fn 60b610, single def_...+_s_desc
   key via 17b9a0/20eca0 + 2425b0; returns rdx arg) -- all owners=[]
   strict s407 (findings 1-2).
   NOENTRY gap body in band: flag-word predicate 31f9f0 (25B,
   rax=[rcx+0x2b8] @31f9f0; test $0x40,al ja @31f9f9 -> ret-1
   @31fa06; test $0x80,rax ja @31fa01 -> ret-1; else xor al,al
   ret @31fa05; sole E8 caller @80b1f3 fn 80ae40 (1825B),
   qword x0; pad @31f9e5-ef before, @31fa09-0f after) -- no
   .pdata entry, RECORD-ONLY s407 (finding 3).
   Hosts carried RECORD-ONLY s407 (next full re-grep ~s410): 2b6c20
   (3375B, owners=[] strict s407), 3d1180 (1747B, owners=[] strict
   s407), 2be295 (1671B, owners=[] strict s407) -- all stay
   record-only until their lanes call (census-only re-check s407).
   Flag census UNCHANGED s407: 41 mechanical, 0 NEW. */

/* s408 E additions: NONE minted. Band 31fa10..324850 audited RECORD-ONLY:
   owned heads (census-only s408 -- J vehicle_definition_voxels_render
   31fa10 (69B head of chain A, E8x1 @870438 fn 8701d0), G/I
   scene_comp_definition_mesh_build_paired 31fdd0 (364B head of chain B,
   E8x18), G/I scene_comp_definition_mesh_ring_compose 322f30 (102B head
   of chain C, E8x12), E definition_append_component_mesh 323270 (239B,
   E8x2 @33a2f1/@3a3208, s13/s15 corrected fwd), G scene_comp_definition_
   mesh_dual_matrix_append_4e0 323360 (793B, subobj +0x4e0, E8x45),
   G scene_comp_definition_mesh_dual_matrix_append_580 323680 (793B,
   subobj +0x580, E8x14), G/I scene_comp_definition_mesh_chained_
   append_580 323ff0 (814B, subobj +0x580, E8x9), G definition_mesh_list_
   record_append_loop 324610 (57B head of chain D, E8x1 @3996ba fn
   399230) -- see PROGRESS-E s408).
   Fragmented chains (all gap_from_prev==0, zero int3 pads inside chains;
   CORRECTING-style legs, NOT independent heads; RECORD-ONLY, no mint):
   chain A 31fa10(69B)->31fa55(20B)->31fa69(791B)->31fd80(8B)->
   31fd88(72B) logical 930B ret @31fdb1 + jt @31fdb4 (6 arms, ring-cap
   divl [rsi+0xb0] @31faef/@31fc3e, stride 0x3c (imul @31fafe/@31fc4d),
   mesh ctor 1bfdb0 @31fc22 / mesh-append 1be220 @31fd0b x6 loop,
   tail-call 327060 @31fd91); chain B 31fdd0(364B)->31ff3c(471B)->
   320113(67B)->320156(142B)->3201e4(760B)->3204dc(808B)->320804(9864B)->
   322e8c(159B) logical 2612B ret @320803, jt @320182 (index byte
   @322ef0, table @322e9c inside 322e8c chunk len159; 322e8c tail-jmp
   3201e4 @322e97; paired 17a260 x4 + 2ce190 x2 in 31ff3c, 2cdf10 x9 +
   322f30 x1 in 3204dc, 17a260 x48 + 2cdf10 x19 + 2ce190 x5 in 320804);
   chain C 322f30(102B)->322f96(701B)->323253(29B) logical 832B ret
   @32326f (subobj +0xb8/+0x40 select, offsets 0x430/0x860 in
   322f96, ring-cap divl [r15+8] @322fe3/@323020, 17a260 x1 +
   178570 x1 + 8cffc0 x1); chain D 324610(57B)->324649(15B)->
   324658(474B)->324832(8B)->32483a(12B) logical 566B ret @324845
   (guard [[rsi]+0]!=0 chains @324635/641, 8cffc0 x1 @324673,
   185020 x1 @3247b1, record-loop jmp @324817 jb 324670).
   Independent unowned single-chunk begins (ret-inside-own-span + int3
   pads; RECORD-ONLY, no mint pending lane call + validator pass):
   3239a0 (785B, E8x2 @33c4ff fn 33c467 + @34a1a9 fn 34a088, subobj
   [defrcx]+0x620 @3239f3, 17a260 x2 + 2ce190 x1); 323cc0 (814B, E8x13,
   subobj +0x4e0 @323d21, 17a260 x2 + 2cdf10 x1, twin of owned 323ff0
   +0x580 shape -- distinct body, do not merge); 324320 (751B, E8x3
   @7e4369 fn 7e0530 x2 + @8714a0 fn 8701d0, subobj +0x6c0 @3245ac,
   17a260 x4 + 2ce190 x1, type word [rcx+0x2ac] head-load @324356)
   -- all owners=[] strict s408 (findings 1-4).
   Hosts carried RECORD-ONLY s408 (next full re-grep ~s410): 2b6c20
   (3375B, owners=[] strict s408), 3d1180 (1747B, owners=[] strict
   s408), 2be295 (1671B, owners=[] strict s408) -- all stay
   record-only until their lanes call (census-only re-check s408).
   Flag census UNCHANGED s408: 41 mechanical, 0 NEW. */

/* s409 E additions: NONE minted. Band 324850..325850 audited RECORD-ONLY:
   owned rows (census-only s409 -- J slot_array60_bounds_accumulate
   324850 (467B, E8x7, divl [r9+0xb0] @3248db), B/J component_slot_
   find_default 324a30 (27B, E8x1 ->324a70), B/J component_slot_find_
   by_type 324a50 (29B, E8x4 ->324a70), B/I/J component_table_find_
   slot 324a70 (524B, E8x372 hot finder, no real outgoing), B/J
   component_table_find_by_name_pair 324c80 (230B, E8x10 ->9a1850 x2),
   B/J component_slot_matrix_build_from_entry 324d70 (492B, E8x10,
   identity-init head + jt cmp $5 @324de2), C chooser_entry_category_
   name 324fe0 (764B, E8x3 ->17ca10 x17), F/I/J spawn_slot_lookup_by_
   id_and_prefix8_f 3252e0 (179B, E8x4 ->9a1850 x1) -- PROGRESS-E s409
   finding 3(a)).
   Sole unowned begin 3253a0 (3716B, E8x2 fn 60b610 @60b71f + fn
   611c00 @6122ec; type word [rbx+0x2ac]-0x10 cmp $0x2c guard @325410,
   jt @325431 tab @326150 idx @326170, 17ca10-family string-builder
   x136: 17b550 x14 + 17ca10 x36 + 20e550 x7 + 9a1120 x50 + 9b6ac0 x29;
   ret @32614d + jt data @326150..@326223; containing(326224)==None)
   -- RECORD-ONLY, no mint (finding 1).
   NOENTRY gap bodies 324f60 (56B, sign-triple: edx bits 0/1/2 ->
   [rcx]/[rcx+4]/[rcx+8] via lea -1+2*x + cmova rs9d, ret @324f97) and
   324fa0 (60B, same core on [rcx+0x40] byte -> [rdx] triple, ret
   @324fdc) in the 132B gap after 324d70 -- RECORD-ONLY (finding 2).
   Frontier owned 326230 (2000B, E8x3 fn 31e330; sign-triple build
   @32626f..a3 helpers lea -1+2*x) with called legs 326a00 (902B,
   E8x1 @3262ae; bounds +/-0x100 init [rcx+0xc0..0xec], ring divl
   [r10+0xb0] @326ad8, 0x3c stride, flag-bit fixups [r9+0x38],
   ret @326d85) and 326d90 (720B, E8x1 @326650; ptr-array grow x2
   [rbx+0x48/60] via 8e2260, per-elem scale jt cmp $5 guard @326ee6,
   calls 327630 @326f96 + 327430 @326fa6, ret @327046) --
   RECORD-ONLY (finding 3(b)).
   NOENTRY gap body 327430 (328B incl jt @327570: [rcx]-9 cmp $0x39
   guard @327438 ja 32756d, 26 arms movl imm (9..0x3e) + incl/addl $3
   (rdx), default addl $2; jt data @327570..) in 514B gap after
   327060 -- RECORD-ONLY (finding 3(c)); owned 327060 (974B, E8x1
   @31fd91 chain-A tail, divl [r14+0x50] @327135) and 327630
   (begin @327630, called @326f96) census-only s409.
   Independent destructor 327c90 (70B, E8x0 E9x7 sites @a0fce7..
   @a26024 lea rax=@0x140b11798 -> [rcx] @327ca4, free [rcx+0x70]
   via 9b6ac0 @327cb6 when [rcx+0x78]!=0, ret @327cd5) --
   RECORD-ONLY (finding 3(e)); owned 327c00 (144B, E8x4+E9x3) /
   327ce0 (233B, E8x9) / 327f60 (197B, qword x68 table home) /
   328750 (9925B, E8x2) census-only s409.
   327f60-clique unowned begins (RECORD-ONLY, no mint):
   328050 (149B, key-match scan over [rcx+0x58] ring, div edi
   @328095, 0x40 stride, ret elem-or-0); 3280f0 (31B shim ->
   324a70 @328105); 328110 (65B, E8x4 fn 7fdf70, free [rcx+0x88]
   via 1dfc30 @32812f, zero +0x88/90/98); 328160 (1516B,
   affine-divsd @328244/248, sqrt-guard @328288, normalize gate
   @32829f, vtbl *0x258 @328321, tail stores [rcx+0x70..80]);
   NOENTRY gap getter/setter pair 328030 (13B clamp $0x32/[rcx+8])
   / 328040 (14B getter [rcx+0x3b0]) in the 43B pad after 327f60
   -- all RECORD-ONLY (finding 4).
   Hosts carried RECORD-ONLY s409 (next full re-grep ~s410 STILL
   OWED): 2b6c20 (3375B, owners=[] strict s409), 3d1180 (1747B,
   owners=[] strict s409), 2be295 (1671B, owners=[] strict s409)
   -- all stay record-only until their lanes call (census-only
   re-check s409).
   Flag census UNCHANGED s409: 41 mechanical, 0 NEW. */
