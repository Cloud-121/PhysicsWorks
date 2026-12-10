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
