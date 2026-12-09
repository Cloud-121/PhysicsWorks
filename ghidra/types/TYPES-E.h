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
