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
