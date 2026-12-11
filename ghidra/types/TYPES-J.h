/* Worker J recovered layouts: core ring-array (circular buffer) containers.
   Plain C, no includes. Offsets in comments. Evidence: PROGRESS-J.md 2026-12-08
   (r2 pdf dumps in worker-J/scratch/). Field semantics NOT asserted beyond the
   functions cited.
   NOTE: TYPES-G.h already defines storm_str16 with the identical layout;
   pw_j_str16 below is the same 16-byte string under a J-prefixed name to avoid
   a duplicate-typedef collision in the merged Ghidra parse. */

typedef struct pw_j_str16 {
    char    *buf;   /* +0x00 heap buffer (min allocation 32B, see pw_str_reset_empty 0x14017b550) */
    uint32_t len;   /* +0x08 byte length excluding NUL */
    uint32_t cap;   /* +0x0c reserved capacity (pw_str_reserve 0x14017ca10) */
} pw_j_str16;       /* total 0x10 — game's own string type, NOT MSVC std::string (32B) */

/* Generic ring-array header, 0x18 bytes, embedded by value in owner objects.
   Instantiate per entry type T; resize helpers hardcode sizeof(T). Full catalog
   (53 funcs, scratch/resize_catalog.txt): verified 0x1408eb5b0 T=1, 0x1408ed3d0
   T=2, 0x1408e7fa0 T=4, 0x1408e2260 T=8, 0x1408e14a0 T=16, 0x1408e1930 T=24,
   0x1408e13a0 T=32, 0x1408e1820 T=36, 0x1408e1290 T=40, 0x1408e2470 T=56,
   0x1408e3f60 T=60, 0x1408e3b40 T=64, 0x1408e2360 T=72, 0x1408e5060 T=96.
   Valid elements occupy slots [head, head+count) mod capacity.
   Lookup = linear scan of that segment; there is no key hash.
   Head writers (2026-12-09 census, PROGRESS-J): resize/clear/ctor set 0.
   Nonzero-head writers exist ONLY on generic rings, in two forms:
   pop-front advance (head==cap-1 ? 0 : head+1, count--) — outlined
   slot_ptr_array_pop_front @0x1408d2320 (returns elem), advance-only
   @0x1408bc1a0 (T136) / @0x1408d3e90 (T8), pop-destroy @0x1408d3fa0,
   plus pop-if inlines; and prepend (head==0 ? cap-1 : head-1, count++) —
   outlined @0x14092d530 / @0x14094ac50 (T8) / @0x1408dba30 (T16 str16
   init) plus inlines. Definition rings still never write nonzero head.
   NOT a ring: a text-builder struct reuses {buf@0, cap@8, cursor@0xc,
   field@0x10} with monotonic cursor++ bounded append and NO wrap
   (0x1401cb7b0 family, callstack builder 0x1401cf9a0) — do not read
   its +0xc as a ring head. */
typedef struct pw_j_ring_array {
    void    *entries;   /* +0x00 entry array, capacity * sizeof(T) bytes */
    uint32_t capacity;  /* +0x08 slot modulus */
    uint32_t head;      /* +0x0c first valid slot; resize sets 0 (0x1408e19f5) */
    uint32_t count;     /* +0x10 number of valid entries */
    uint32_t field_14;  /* +0x14 never read/written by any examined function (pad?) */
} pw_j_ring_array;      /* total 0x18 */

/* Vehicle definition object (target of component+0x58 pointer), XML root
   element <definition> (vehicle_definition_element_load @0x140903290 searches
   tag "definition" @0x140b0eda0, then vehicle_definition_xml_load @0x140318e30
   fills this object). Size exactly 0x2d10 (alloc ecx=0x2d10 @0x140471740 and
   @0x140471ac0; max field touched by ctor @0x140318310 is the str16 at +0x2d00,
   ending at 0x2d10). The component editor embeds one
   at editor+0x1758 and resets it with the same ctor (editor virtual_16
   @0x14086e367). C++ class name NOT recovered; ctor stores no vptr. */
typedef struct pw_j_vehicle_owner_rings {
    void            *sibling_defs_00[8]; /* +0x00..0x3f: pointers to the 8 orientation copies of this definition (builders @0x1404715a0/0x140471a50 copy all 8 ptrs into each def at +0x00 after the loop; editor single def does mov [rdi],rdi self-store @0x140876242) */
    uint8_t          flip_flags_40;  /* +0x40 orientation flip bits = builder loop index 0..7 passed as stack arg5 byte and stored verbatim (0x140317f30 @0x140318001, 0x140318220 @0x1403182ba); bit0 flips dir codes 0/1, bit1 flips 2/3, bit2 flips 4/5 (component_table_find_slot 0x140324a70, direction_signs_from_owner_flags 0x140324fa0; post-init 0x14031e330 applies flips by mutating copies via 0x140326230). Writers in def cluster: ctor-reset 0 @0x14031834b, the two stores above; editor passes 0 (@0x140876230) */
    uint8_t          pad_041[0x07];
    pw_j_ring_array  surfaces48; /* +0x48, pointer ring (T=8) of 0x130 surface objects, XML tag "surfaces" (loader @0x140903ad0, clear @0x1408cb370) */
    pw_j_ring_array  buoyancy_surfaces60; /* +0x60, pointer ring (T=8) of 0x130 surface objects, XML tag "buoyancy_surfaces" (same loader/clear) */
    pw_j_ring_array  slots64;    /* +0x78, 64B entries, find via 0x140324a70; XML "logic_nodes" loader @0x140903f10 */
    pw_j_ring_array  named96;    /* +0x90, 96B entries, find via 0x140324c80; XML "couplings" loader @0x140904280 */
    pw_j_ring_array  bounds60;   /* +0xa8, 60B voxel entries, iterate via 0x140324850; XML "voxels"/"voxel" loader @0x140904610 */
    uint8_t          pad_0c0[0x50]; /* +0xc0.. voxel_min/voxel_max double accumulators (XML tags @0x140b64638/628, read in loader @0x140318f19+) .. +0x10f, incl owned polymorphic shape object ptr @+0xf0 replaced by post-init @0x14031e3bd/@0x14031ec61 (old destroyed via vcall slot0 arg=1) */
    float            centre_110[3]; /* +0x110/114/118 post-init averages of flagged voxel positions *0.25f (stores @0x14031eae7/0x14031eaef/0x14031eaf7, const @0x140bb403c=0.25f) */
    uint8_t          pad_11c[0x154]; /* +0x11c.. voxel bbox float pairs at +0x11c..+0x130 (flip-apply min/max @0x1403265cb-648) .. +0x26f unknown */
    uint8_t          name_list_flag_270; /* +0x270 bool: set by vehicle_definition_flag_by_name_list @0x140470dd0 @0x140470f9e if def name (lowercased) matches an entry of the T16 name ring at registry arg+0xf0; copies 1..7 of a set have it forced 0 in builders */
    uint8_t          pad_271[0x07];
    void            *deferred_target_278; /* +0x278 lazy cell for deferred create-object event (0x14020fff0): c_resource_object_target* (vptr 0x140ba4a68), zeroed by full ctor @0x140317922, NOT reset by ctor-reset 0x140318310 (no store); if non-null 0x14020fff0 early-outs. Only copy0 of a definition set gets it set (builders pass &firstdef+0x278 @0x1404719d2/@0x140471d04) */
    void            *deferred_ring_280;   /* +0x280 caller-supplied deferred-event T8 ring ptr stored into cell @0x140210029 by 0x14020fff0; zeroed @0x140317929 */
    pw_j_str16       registry_name_288; /* +0x288 str16 copied from loader arg in @0x1404715a0 @0x14047182b (len copy +0x290); compared lowercased by 0x140470dd0 */
    pw_j_str16       name_298;     /* +0x298 XML "name" @0x140ae2764 via 0x140190a90 @0x14031900b */
    int32_t          category_2a8; /* +0x2a8 XML "category" @0x140b64698 via 0x1409412a0 @0x14031902f */
    int32_t          type_2ac;     /* +0x2ac XML "type" @0x140ae2564 via 0x1409414e0 @0x140319041; post-init switch key 0..66 (0x14031e330, table @0x14031ecb0); ==0x2c gates extra XML fields @0x14031a483 */
    float            mass_2b0;     /* +0x2b0 XML "mass" @0x140aecd18 (next read @0x140319056+) */
    uint8_t          pad_2b4[4];
    uint64_t         flags_2b8;    /* +0x2b8 definition flags qword (zeroed @0x140317958); bits tested: 0x40 (@0x14031e606->+0x270), 0x80/0x800 (@0x140471430), 0x400 (@0x14031ebab shape alloc) */
    pw_j_str16       tooltip_properties_2c0; /* +0x2c0 str16, ctor inits "" @0x140318b74, XML tag "tooltip_properties" loader @0x140903580 */
    uint8_t          pad_2d0[0x2658]; /* +0x2d0..+0x2927: embedded 0xa0 subobjects at +0x3a0.. (see pw_j_embedded_struct_a0), name str16s at +0x760..+0x7a0, sign matrix +0x7b0.. — not expanded here */
    float            camera_fov_min_2928; /* +0x2928 XML "camera_fov_min" @0x140b66838 via 0x1408f3de0 @0x14031a419, default 1.22f (const 0x140bb43cc) @0x14031a3fe; ctor bits 0x3f9c28f6 @0x140318ccd */
    float            camera_fov_max_292c; /* +0x292c XML "camera_fov_max" @0x140b66868 via 0x1408f3de0 @0x14031a440, default 0.5f (const 0x140bb413c) @0x14031a42d; ctor qword 0x3f000000 @0x140318cdc */
    float            monitor_border_2930; /* +0x2930 XML "monitor_border" @0x140b66858 @0x14031a45c; ctor 0 (high half of qword @+0x292c) */
    float            monitor_inset_2934;  /* +0x2934 XML "monitor_inset" @0x140b669b8 @0x14031a47e; ctor qword 0 @0x140318ce7 */
    int32_t          weapon_type_2938;    /* +0x2938 XML "weapon_type" @0x140b66878 via xml_read_int_weapon_type 0x1409441f0 @0x14031a49d; gated type_2ac==0x2c; ctor 0 (low dword of qword 1 @+0x293c) */
    int32_t          weapon_class_293c;   /* +0x293c XML "weapon_class" @0x140b669e0 via 0x140944430 @0x14031a4af; ctor 1 @0x140318cee */
    int32_t          weapon_belt_type_2940; /* +0x2940 XML "weapon_belt_type" @0x140b669c8 via 0x140944670 @0x14031a4c1; ctor 0 (high dword of qword @+0x293c) */
    int32_t          weapon_ammo_capacity_2944; /* +0x2944 XML "weapon_ammo_capacity" @0x140b66a08 via int reader 0x1408f36c0 @0x14031a4df (default stack arg r12d); ctor 0 @0x140318cf9. No containing sub-struct boundary found: plain def tail scalars immediately before the def+0x2948 a0-array */
    uint8_t          pad_2948[0x320]; /* +0x2948..+0x2c67: a0-array x5 at +0x2948 (editor cleanup applicator) etc — not expanded here */
    uint8_t          weapon_ammo_feed_2c68; /* +0x2c68 XML "weapon_ammo_feed" bool reader 0x140192ce0 @0x14031a4fd; gated by type_2ac==0x2c @0x14031a483 */
    uint8_t          pad_2c69[3];
    int32_t          weapon_barrel_length_voxels_2c6c; /* +0x2c6c XML tag via 0x1408f36c0 @0x14031a502, default arg 8 @0x14031a509, ctor =8 @0x140318d06; gated type==0x2c */
    int32_t          weapon_breech_position_2c70[3]; /* +0x2c70 int3 via 0x140191910 @0x14031a52b tag "weapon_breech_position"; gated */
    int32_t          weapon_breech_normal_2c7c[3];   /* +0x2c7c int3 via 0x140191910 @0x14031a558; gated */
    float            weapon_cart_position_2c88[3];    /* +0x2c88 float3 via xml_read_float3 0x1401911f0 @0x14031a58f (3x 0x1408f3de0); gated; ctor word0=0x3ecccccd @0x140318d42 */
    float            weapon_cart_velocity_2c94[3];    /* +0x2c94 float3 via 0x1401911f0 @0x14031a5c0; gated; ctor word0=4.0f @0x140318d53 */
    float            rx_range_2ca0;     /* +0x2ca0 XML "rx_range" via 0x1408f3de0 @0x14031a5e2 (first field after weapon gate jne target) */
    float            rx_length_2ca4;    /* +0x2ca4 XML "rx_length" via 0x1408f3de0 @0x14031a609; ctor 1.0f @0x140318d6e */
    int32_t          rocket_type_2ca8;  /* +0x2ca8 XML "rocket_type" @0x140b66ac0 via int reader 0x1409448b0 @0x14031a628; ctor default 1 @0x140318d78; read cmp 0/1/2 in rocket cluster e.g. @0x140325433 */
    float            radar_range_2cac;  /* +0x2cac XML "radar_range" via 0x1408f3de0 @0x14031a63a */
    float            radar_speed_2cb0;  /* +0x2cb0 XML "radar_speed" via 0x1408f3de0 @0x14031a661 */
    float            rope_hook_offset_2cb4[3]; /* +0x2cb4 float3 via 0x1401911f0 @0x14031a690 tag "rope_hook_offset" */
    int32_t          engine_module_type_2cc0; /* +0x2cc0 XML "engine_module_type" @0x140b66b00 via 0x140944af0 @0x14031a6bf (lea r9,[def+0x2cc0] — indirect write, missed by disp32-store scans); ctor 0 via qword @0x140318d89; modular_engine switch key 0..28 (@0x14044409f, @0x1404429fd) */
    int32_t          steam_component_type_2cc4; /* +0x2cc4 XML "steam_component_type" @0x140b66b48 via 0x140944d30 @0x14031a6d1; ctor 0 qword @0x140318d90; steam switch key (owner=[this+0x58] @0x14040f488, cmp 0xf) */
    int32_t          nuclear_component_type_2cc8; /* +0x2cc8 XML "nuclear_component_type" @0x140b66b30 via 0x140944f70 @0x14031a6e3; ctor 0 */
    int32_t          tool_type_2ccc;    /* +0x2ccc XML "tool_type" @0x140b66b60 via 0x1409451b0 @0x14031a6f5 */
    int32_t          radar_type_2cd0;   /* +0x2cd0 XML "radar_type" @0x140b66b70 via 0x1409453f0 @0x14031a707; ctor 0 qword @0x140318d97 */
    int32_t          oil_component_type_2cd4; /* +0x2cd4 XML "oil_component_type" @0x140b66bc0 via 0x140945630 @0x14031a719; ctor 0 */
    int32_t          data_logger_component_type_2cd8; /* +0x2cd8 XML "data_logger_component_type" @0x140b66ba0 via 0x140945870 @0x14031a72b; ctor 0 qword @0x140318da4 */
    int32_t          rudder_type_2cdc;  /* +0x2cdc XML "rudder_type" @0x140b66c08 via 0x140945cf0 @0x14031a790 */
    float            piston_len_2ce0;   /* +0x2ce0 XML "piston_len" via 0x1408f3de0 @0x14031a730 */
    float            piston_cam_2ce4;   /* +0x2ce4 XML "piston_cam" via 0x1408f3de0 @0x14031a757 */
    int32_t          metadata_component_type_2ce8; /* +0x2ce8 XML "metadata_component_type" @0x140b66c18 via 0x140945ab0 @0x14031a77e; ctor 0 dword @0x140318d9e */
    int32_t          max_item_capacity_2cec; /* +0x2cec XML "max_item_capacity" via 0x1408f3920 @0x14031a7be default arg 0x10 @0x14031a7a9; ctor 0x10 @0x140318dab */
    pw_j_str16       lua_filename_2cf0; /* +0x2cf0 XML "lua_filename" @0x140b66c30 via 0x140190a90 @0x14031a815; ctor "" @0x140318dce */
    pw_j_str16       str_2d00;          /* +0x2d00 str16 init "" by ctor @0x140318de8; no reader at this offset found in xml_load tail parse */
} pw_j_vehicle_owner_rings; /* total 0x2d10 */

/* 48-byte entry of the subobject blob cache ring (stack ring in
   vehicle_definition_load_file @0x140317f92 [rsp+0x78], destroyed by
   slot_array48_clear_all @0x1408ea180 after post-init @0x1403181d0).
   Populated by blob_ring48_load_or_write @0x140903110 (grow via
   slot_array_resize_48 @0x1408e5280, T=48 lea [*2] shl 4 @0x1408e52a2);
   searched by vehicle_definition_subobj_ensure_by_name @0x14031a860
   (len @+0x08, memcmp @0x1409a1850). Clear frees BOTH string bufs + blob. */
typedef struct pw_j_blob_entry48 {
    pw_j_str16 name_00;       /* +0x00 reset-empty @0x1409031f1, freed+zeroed @0x1408ea1e7-1f4 */
    void      *blob_buf_10;   /* +0x10 blob consumed by embedded_struct_a0_apply_blob @0x1402cd680 on cache hit (entry+0x10 @0x14031a961); freed if len @+0x18 != 0 @0x1408ea1cc */
    uint32_t   blob_len_18;   /* +0x18 */
    uint32_t   pad_1c;
    pw_j_str16 str_20;        /* +0x20 reset-empty @0x140903209, buf freed @0x1408ea1ba (semantics unused by examined consumers) */
} pw_j_blob_entry48;

/* 56-byte ring entry (owner+0x240 array) = SFX entry. Fields from
   slot_array56_find_by_name @0x1403252e0 (str16@+0x00), indicator virtual_728
   @0x1403e7ed8-0x1403e7ef1 (+0x20/+0x28/+0x2c use), and the XML fill
   slot_entry56_sfx_from_xml @0x14028fa80 (tag strings verified). */
typedef struct pw_j_name_entry56 {
    pw_j_str16  name;        /* +0x00 XML "sfx_name" (buf, +0x08 len, +0x0c cap) */
    float       sfx_range_inner_10;  /* +0x10 XML "sfx_range_inner" (default 1.0f @0x14028fb29) */
    float       sfx_range_outer_14;  /* +0x14 XML "sfx_range_outer" */
    float       sfx_priority_18;     /* +0x18 XML "sfx_priority" */
    uint8_t     sfx_is_underwater_1c;/* +0x1c XML "sfx_is_underwater" (bool reader 0x140192ce0, default 1) */
    uint8_t     pad_1d[3];
    void       *array_20;    /* +0x20 pointer to array of 96B entries (indicator use); filled from XML by 0x1408fdac0 @0x14028fba0 */
    int32_t     count_28;    /* +0x28 divisor: idx=[entry+0x2c] % [+0x28] (indicator) */
    int32_t     index_2c;    /* +0x2c index into array_20 (indicator) */
    uint8_t     raw_30[8];   /* +0x30..0x37 (entry size 56); zeroed by loader inline init @0x1409038be (dword only) */
} pw_j_name_entry56;

/* 64-byte ring entry (owner+0x78 array), fields read by component_table_find_slot
   @ 0x140324a70 (code/key/type), engine virtual_512 @0x1403510d0 (int3@+0x20,
   re-checks type@+0x34), editor ring @ editor+0x17d0 (int3 match + str16 frees on
   delete), AND confirmed in owner context by slot_entry64_init @0x1402e4360 /
   slot_entry64_copy @0x140327b10 (used by the owner clone helper @0x14031f900,
   which reads [owner+0x78/0x80/0x84/0x88] explicitly). Init defaults:
   str_a="logic node" (len 10 @0x140b62788), str_b="" , everything else 0. */
typedef struct pw_j_slot_entry64 {
    pw_j_str16 str_a_00;         /* +0x00 XML "label" (fill @0x1402e47d9); editor delete: free buf @0x140875976, zero qword @+0x08; init @0x1402e43a2 memcpy "logic node"; copy @0x140327b25-4c */
    pw_j_str16 str_b_10;         /* +0x10 XML "description" (fill @0x1402e4867); editor delete: free buf @0x140875965, zero qword @+0x18; init @0x1402e43c9 memcpy ""; copy @0x140327b48-79 */
    int32_t  pos_20[3];          /* +0x20 XML "position" int3 (fill @0x1402e476c); compared as a triple vs caller int3 (engine @0x1403510e7-0x14035116b; editor @0x140875939/943/94d; copy movsd+dword @0x140327b7c-89) */
    int32_t  code_2c;            /* +0x2c XML "orientation" (fill @0x1402e4787): direction/face code 0..5: pairs (0,1)=axis0,(2,3)=axis1,(4,5)=axis2; owner flip_flags bit per axis swaps each pair (odd/even). Full remap decoded 2026-12-08, see PROGRESS-J. */
    int32_t  key_30;             /* +0x30 XML "mode" int (fill via 0x14093ff00 @0x1402e480c, tag @0x140b62798); compared when type_at_34 not in {2,3,4} */
    int32_t  type_34;            /* +0x34 XML "type" int (fill via 0x14093f120 @0x1402e4820, tag @0x140ae2564); always compared to caller's arg4 */
    int32_t  flags_38;           /* +0x38 XML "flags" int (fill @0x1402e4894); zeroed by init @0x1402e43db, copied by copy helper @0x140327b9e-a6 */
    uint32_t pad_3c;             /* +0x3c never written by init/copy/XML fill (entry size 64) */
} pw_j_slot_entry64;

/* 96-byte ring entry (owner+0x90 array). Lookup fields read by
   component_table_find_by_name_pair @ 0x140324c80 and its 90 inlined copies in
   modular_engine virtual_24 @ 0x140444080. Prefix DECODED 2026-12-08 from the
   append-init @0x1408cb0b0 (identity matrix, empty strings, type=0) + destroy
   @0x1408cb010 (frees ONLY the two string buffers) + editor virtual_96 case 0xa
   @0x140875b30-b8c (matches int4 key, writes int4, calls matrix setter). */
typedef struct pw_j_namepair_entry96 {
    int32_t     position_00[3];  /* +0x00 XML "position" int3 (fill @0x1402fa2a0); part of the int4 key matched as a 4-tuple by editor (cmp @0x140875b40-54) */
    int32_t     orientation_0c;  /* +0x0c XML "orientation" int (fill @0x1402fa2bb); key4[3]: also selects the matrix below (fill tail @0x1402fa402-409) */
    int32_t     alignment_10;    /* +0x10 XML "alignment" int (fill @0x1402fa2d6); zeroed by append-init @0x1408cb115; never read by any examined consumer */
    int32_t     mat3x3_14[9];    /* +0x14 signed 3x3 direction matrix: identity at init (1s @+0x14/+0x24/+0x34 @0x1408cb118/124/130); set from orientation_0c by direction_matrix3x3_from_code @0x1402fa430 (9 dword stores @0x1402fa532-551) */
    pw_j_str16  name_a;          /* +0x38 XML "coupling_type" (fill @0x1402fa32a); ptr, +0x40 len, +0x44 cap (init "" @0x1408cb137-15d) */
    pw_j_str16  name_b;          /* +0x48 XML "coupling_name" (fill @0x1402fa390); ptr, +0x50 len, +0x54 cap (init "" @0x1408cb163-189) */
    int32_t     type_58;         /* +0x58 discriminator: 0/1/2 in modular_engine probes; init 0 @0x1408cb18f; XML fill via 0x140940810 @0x1402fa3be, tag "coupling_gender" @0x140b63198 inside callee (atoi64 0x1409b7964 -> dword) */
    uint8_t     alignment_required_5c; /* +0x5c XML "alignment_required" bool (fill @0x1402fa3cc); word zeroed by append-init @0x1408cb192 */
    uint8_t     allow_bipolar_5d;      /* +0x5d XML "allow_bipolar_alignment" bool (fill @0x1402fa3e7); upper word +0x5e not written by append-init (entry size 96) */
    uint8_t     pad_5e[2];
} pw_j_namepair_entry96;

/* 60-byte ring entry (owner+0xa8 array) = voxel entry (XML "voxels"/"voxel"
   loader @0x140904610). Fields read by slot_array60_bounds_accumulate
   @0x140324850 and the voxel renderer @0x14031fa10. Append-init @0x1408caf70
   writes the SAME byte pattern as the T96 append-init for +0x00..0x38
   (zeros + identity-matrix 1s at +0x14/+0x24/+0x34 as qwords), i.e. the
   shared position/orientation/alignment/matrix prefix; the loader then
   overwrites from XML (position @0x14090474b, flags @0x14090476a,
   physics_shape @0x140904788, physics_shape_rotation matrix via 0x140192820
   @0x1409047d9, buoy_pipes @0x1409047e6). */
typedef struct pw_j_bounds_entry60 {
    int32_t  position_00[3];     /* +0x00 XML "position" int3 accumulated into owner bbox */
    int32_t  flags_0c;           /* +0x0c XML "flags" int; bit0 gates second bbox pair (0x140324850) */
    int32_t  physics_shape_10;   /* +0x10 XML "physics_shape" int */
    int32_t  mat3x3_14[9];       /* +0x14 XML "physics_shape_rotation" matrix (identity default); init 1s @+0x14/+0x24/+0x34 */
    int32_t  buoy_pipes_38;      /* +0x38 XML "buoy_pipes" int (init 0); renderer @0x14031fa10 tests bit i per face i (@0x14031fc51, rol ebx loop x6) */
} pw_j_bounds_entry60;

/* 28-byte vertex entry (elements of pw_j_surface_subobj78.ring_vertex_18).
   Append-init @0x1408cfc60 zeroes qword@+0x00, dword@+0x08=0, dword@+0x0c=-1,
   qword@+0x10=0, dword@+0x18=0 (@0x1408cfcae-cbf). FIELD DECODING
   2026-12-09 (worker-J 01:12 session, builder 0x1402d50d0): +0x00 pos
   float3 = vec3_transform_point_mat4x4 @0x1401784d0 output copied to entry
   (@0x1402db262-275, entry ptr via slot_array28_get_by_index 0x1408cfcd0);
   +0x0c packed colour dword via pack_4bytes_to_dword @0x1401763f0
   (@0x1402dbe70-87, bytes e.g. 0x28,0x28,0x28,0xff); +0x10 normal float3
   (movss xmm8/9/10 stores @0x1402dbe8b-97). Total exactly 0x1c. */
typedef struct pw_j_vertex_entry28 {
    float    pos_00[3];     /* +0x00 vec3_transform_point_mat4x4 output (@0x1401784d0, via get_by_index 0x1408cfcd0 @0x1402db262-275) */
    uint32_t colour_0c;     /* +0x0c pack_4bytes_to_dword 0x1401763f0 result dword (@0x1402dbe70-87); init -1 (0xffffffff) */
    float    normal_10[3];  /* +0x10 movss xmm8/9/10 stores @0x1402dbe8b-97 */
} pw_j_vertex_entry28;     /* total 0x1c */

/* 0x78-byte composite subobject inside each 0x130 surface element, at
   elem+0x40 (builder surface130_subobj40_build_geometry @0x1402cfcb0,
   flag=0 "surfaces") and elem+0xb8 (builder ..._b8... @0x1402d50d0,
   flag=1 "buoyancy_surfaces"); both called from
   surface130_build_subobjects_from_position @0x1402f9f70 with
   (sub, shape=field_38, trans_type=field_3c, mat4x4 stack copy, flag).
   Builders: copy mat4x4 arg to +0x30 (16 dwords), [sub+0x70]=shape,
   reset both rings, load per-shape template entry (global table
   0x140cf4210 + shape*0x70, 67 entries stride 0x70 — CORRECTED 2026-12-09:
   static init @0x140083ef0 fills all 67 via ceea0 x9 + cef60 x16 + cf1c0 x42,
   not just the first 9), then generate
   geometry: u16 indices into ring_00, 28B vertices into ring_18.
   trans_type is NOT stored in the subobject (verified: only [sub+0x70]
   scalar store in both builders); it selects a stack colour dword in
   the builders (0->0xffffffff, 1->0xff00a3ff, 2->0xff808000,
   3->0xffff6000, else 0xff000000 @0x1402d0cdd-0x1402d0d14). */
typedef struct pw_j_surface_subobj78 {
    pw_j_ring_array  ring_indices_u16_00; /* +0x00 T2 (uint16) ring header: entries/cap@+8/head@+0xc/count@+0x10; append slot_array_u16_append 0x1408db190, get 0x1408db1e0 */
    pw_j_ring_array  ring_vertex28_18;    /* +0x18 T28 ring header; append slot_array28_append_init_vertex 0x1408cfc60, get 0x1408cfcd0, resize slot_array_resize_28 0x1408e96e0 */
    float            mat4x4_30[16];       /* +0x30 4x4 matrix copied dword-by-dword from builder arg r9 (@0x1402cfd10 / @0x1402d5140 loops) */
    int32_t          shape_70;            /* +0x70 builder edx arg = surface130 field_38 ("shape"); stored @0x1402cfd2d / @0x1402d5158 */
    uint32_t         field_74;            /* +0x74 never stored by either builder (only [rsp+0x74] locals found); pad/unused as far as examined */
} pw_j_surface_subobj78;                  /* total 0x78 */

/* Deferred resource-create event/target objects (c_resource_manager_deferred).
   Enqueue: vehicle_definition_deferred_create_enqueue @0x14020fff0 (generic:
   ring, 4 int args, cell16) allocs target 0x10 {vptr 0x140ba4a68, created@+8=0}
   stored [cell], then event 0x20 {vptr base 0x140bb02b0 -> derived
   0x140b662d8, target@+8, ints@+0x10..} appended to ring.
   Drain: physics_wrapper_step_and_drain_deferred @0x1401a3bc0 (wrapper+0x30
   ring = app+0xcdac8 for the definition registry path: ring arg threaded
   factory 0x14084b0d0 -> 0x1405e7b20 (lea [r13+0xbba08] @0x1405e7d7d,
   r13=app+0x120c0) -> 0x14046ea00/0x14046fb20 -> builders).
   Execute (target flavour) @0x14020f4e0 calls
   resource_target_create_and_register 0x1401b2630(manager, w,h,ms,flag,
   "mm_resource_target") and stores result to [target+8]. For the builder
   call at @0x1404719f1/@0x140471d24 the ints are (128,128,4,0) =
   width,height,multisample,flag (mm_resource_target_init @0x1401ade30:
   width@[obj+0x2c]=max(w,1), height@[obj+0x30], name@+0x38; 1b2630 sets
   +0x4c=multisample, +0x54=flag). Clear after drain:
   slot_ptr_array_clear_all_dtors @0x14089da60 (vcall+0(elem,1) + free). */
typedef struct pw_j_deferred_event_create_target {
    void    *vptr;          /* +0x00 final 0x140b662d8 (2 slots: 0x140210ea0 dtor, 0x14020f4e0 execute); base store 0x140bb02b0 first */
    void    *target_08;     /* +0x08 pw_j_deferred_create_target* created in enqueue */
    int32_t  width_10;      /* +0x10 event arg2 (128 from definition builders) */
    int32_t  height_14;     /* +0x14 event arg3 (128) */
    int32_t  multisample_18;/* +0x18 event arg4 (4) */
    int32_t  flag_1c;       /* +0x1c stack arg5 (0) */
} pw_j_deferred_event_create_target; /* total 0x20 */

typedef struct pw_j_deferred_create_target {
    void *vptr;             /* +0x00 final 0x140ba4a68 (slots 0x140210fc0 / 0x14020f170); base store 0x140b62cf8 first */
    void *created_08;       /* +0x08 created resource obj ptr (execute result); target virtual_8 @0x14020f170 releases it via 0x1408d7ef0(arg+0xc0, [this+8]) then zeroes */
} pw_j_deferred_create_target; /* total 0x10 */

/* 0x130-byte surface object (elements of the owner+0x48 "surfaces" and
   owner+0x60 "buoyancy_surfaces" pointer rings; destroyed by
   0x140884610 + sized free 0x14095c65c(0x130) in slot_ptr130_array_clear_all
   @0x1408cb370). Fill from XML: surface130_from_xml @0x1402f8b30 (tags
   "position" @0x140b87550, "orientation" @0x140b62778). Renderer
   vehicle_definition_surfaces_render @0x140327060 reads int3@+0x00,
   subobject@+0x14 and dword@+0x3c (colour/type select 1/2/other). */
typedef struct pw_j_surface130 {
    int32_t  position_00[3];     /* +0x00 XML "position" int3 */
    int32_t  orientation_0c;     /* +0x0c XML "orientation" int */
    int32_t  field_10;           /* +0x10 XML "rotation" @0x140b5da60 via 0x140940150 @0x1402f8c5c */
    uint8_t  matrix_14[0x24];    /* +0x14 matrix subobject (fill via 0x1402fa0c0 @0x1402f8c92; renderer passes &this+0x14) */
    int32_t  field_38;           /* +0x38 XML "shape" @0x140b6316c via 0x140940390 @0x1402f8c6b */
    int32_t  field_3c;           /* +0x3c XML "trans_type" @0x140b63160 via 0x1409405d0 @0x1402f8c7a; renderer colour select */
    pw_j_surface_subobj78 subobj_40;   /* +0x40 composite subobject (cleared by 0x140884610 @0x140884666), built by surface130_subobj40_build_geometry 0x1402cfcb0 */
    pw_j_surface_subobj78 subobj_b8;   /* +0xb8 composite subobject (cleared by 0x140884610 @0x140884627), built by surface130_subobj_b8_build_geometry 0x1402d50d0; total 0x130 */
} pw_j_surface130;

/* 24-byte ring entry for slot_array24_insert_string_int @ 0x1401d6d70
   (simulation item-name maps; container embedded at owner+0x48). */
typedef struct pw_j_str_int_entry24 {
    pw_j_str16 name;             /* +0x00 string (move-copied from caller arg3) */
    int32_t    key_10;           /* +0x10 caller int key (never hashed on insert) */
    uint32_t   pad_14;           /* +0x14 (entry size 24) */
} pw_j_str_int_entry24;

/* 0xa0-byte embedded subobject inside the vehicle definition (instances at
   def+0x3a0,0x440,0x4e0,0x580,0x620,0x6c0,0x8a0-array,0xa80,0xb20,0xbc0,0xc60,
   0xd00,0x1430,0x14d0,0x1570,0x1610,0x16b0,0x1848-array x27,0x2948-array x5).
   Init embedded_struct_a0_init @0x1402cd4d0 (byte@+0=0, ptr/count pairs zeroed,
   ring headers @+0x40/+0x58/+0x70 zeroed, colour dwords @+0x88/+0x90/+0x98);
   reset embedded_struct_a0_reset @0x1402cd5c0 (frees ptr arrays at +0x08/+0x18/
   +0x40/+0x58/+0x70 when counts nonzero, calls 0x1408f75c0([sub+0x28], sub+0x30),
   zeroes byte +0x00). Post-init ensures named entries inside selected subobjects
   via vehicle_definition_subobj_ensure_by_name @0x14031a860. CORRECTION
   2026-12-09: the searched 48B-entry ring is NOT inside the subobject — it is
   an external stack ring48 in vehicle_definition_load_file ([rsp+0x78],
   populated @0x140903110 via 0x1403174e0, destroyed @0x1403181d0), or NULL
   in the by-name loader (cache always misses). The subobject's OWN rings
   +0x40/+0x58/+0x70 are T56 rings (grow slot_array_resize_56 0x1408e2470)
   appended by embedded_struct_a0_apply_blob @0x1402cd680 selected by
   word @src+0x78 in {0,1,2} (@0x1402cdb94-0x1402cdc75). */
typedef struct pw_j_embedded_struct_a0 {
    uint8_t          byte_00;    /* +0x00 cleared by reset @0x1402cd668, init 0 @0x1402cd4e1 */
    uint8_t          pad_01[7];
    void            *ptr_08;     /* +0x08 array ptr, count @+0x10 */
    uint32_t         count_10;
    uint32_t         pad_14;
    void            *ptr_18;     /* +0x18 array ptr, count @+0x20 */
    uint32_t         count_20;
    uint32_t         pad_24;
    void            *ptr_28;     /* +0x28 subobject ptr passed to 0x1408f75c0 with &this+0x30 */
    uint8_t          subobj_30[0x10];
    pw_j_ring_array  ring_40;    /* +0x40 header (entries/cap/head/count zeroed by init @0x1402cd500-510) */
    pw_j_ring_array  ring_58;    /* +0x58 header */
    pw_j_ring_array  ring_70;    /* +0x70 header */
    uint64_t         colours_88[3]; /* +0x88/+0x90/+0x98 colour dword pairs (init @0x1402cd543-5a2 via 0x1402cd4c0 x3) */
} pw_j_embedded_struct_a0;       /* total 0xa0 */

/* Definition-registry name entry (elements of the T8 ring at registry+0x30,
   registry embedded at app+0xbb670 per @0x1405e7d99). Finder
   vehicle_definition_registry_find_by_name @0x14046e640 matches
   active_44==1 && str16@+0x08 (buf+0x08/len+0x10). field_38 copied into
   def+0x2e0 by loaders @0x140471481. Rest unknown. */
typedef struct pw_j_registry_name_entry {
    uint8_t   pad_00[8];
    pw_j_str16 name_08;          /* +0x08 */
    uint8_t   pad_18[0x20];
    int32_t   field_38;          /* +0x38 copied to def+0x2e0 */
    uint8_t   pad_3c[8];
    int32_t   active_44;         /* +0x44 must ==1 to match */
} pw_j_registry_name_entry;

/* Intrusive doubly-linked list header used by the resource manager
   (0x1401bxxxx cluster). Node links live in the element itself:
   prev@+0x10, next@+0x18, list-owner ptr@+0x20 (set by
   intrusive_list_move_to_tail @0x1401ad130, which first unlinks the node
   from its current list; detach+destroy is 0x1401ad1a0). */
typedef struct pw_j_intrusive_list {
    void    *head;      /* +0x00 */
    void    *tail;      /* +0x08 */
    uint32_t count;     /* +0x10 */
    uint32_t pad_14;
} pw_j_intrusive_list;  /* total 0x18 */

/* One 0x60-byte queue block of the resource manager object (rcx in the
   0x1401bxxxx cluster; embedded at appstate+8 in game/component/tile
   editors, heap-pointed-to elsewhere; no plain RTTI TypeDescriptor found
   by strings). Three intrusive lists = lifecycle stages, plus a T8 ring
   in the gap slot: advance @0x1401b1b60 moves list0->list1 (elem vcall
   +8(elem,ctx)), destroy stage list2 is drained by 0x1401b19f0 (pop one:
   elem vcall+0x10 then detach-destroy) / 0x1401b1f60 (drain all);
   0x1401b20d0 destroys list2 + advances list0->list1 for blocks
   2/3/4/5 only, then destroys their gap rings (elem vcall+0x18).
   Blocks at manager +0x00,+0x60,+0xc0,+0x120,+0x180,+0x1e0; block at
   +0xc0 receives render targets (create helpers 0x1401b2630/27c0/2940/
   2ad0 append to +0xc0; element type mm_resource_target_base, vptr
   0x140b127f0, size 0x58), block at +0x00 is the find-or-create cache
   searched at +0x00/+0x18 by 0x1401b1510 (texture deferred-event
   callers via wrapper 0x1401b2530; elements are 0x68 plain structs with
   a string pointer, no RTTI vptr), block at +0x1e0 receives the 0x5b0
   objects from 0x1401b16c0 via wrapper 0x1401b2db0 (lea [mgr+0x1e0];
   element type mm_resource_program, vptr 0x140b14748). Block at +0x120
   receives mm_resource_buffer_index elements (vptr 0x140b0a120, size
   0x40) via create helper 0x1401b2c60; block at +0x180 receives
   mm_resource_geometry elements (vptr 0x140b16ac0, size 0x68) via
   create helper 0x1401b2d10. Block at +0x60 has no observed list append
   or gap-ring resize_8 producer in the whole binary (intrusive_list
   append @0x1401ad130 scan and resize_8 gap-offset scan both empty) and
   appears unused/reserved in this build. Final block at +0x288 receives
   mm_dev_ui_item_button_toggle elements (vptr 0x140b7c190, size 0xa8)
   constructed by 0x1401d46e0 (tile editor virtual_16 @0x140884d40
   appends to its gap ring +0x2d0). Gap-ring (block+0x48 T8) producers:
   02:10 resize_8-window census found +0x108 (render targets, e.g.
   0x14018d8e0), +0x168/+0x1c8/+0x228 (component virtual_960 retire
   appends), +0x2d0 (tile editor). 14:35 inlined-append census
   (scan_gap_inline.txt): every +0x168/+0x1c8/+0x228 component hit is a
   subobject-init pair (lea ring2 + [sub+0x10]=this @0x140398d2f+,
   append into rings at sub+0x100/sub+0xd0 — NOT into a manager gap
   ring), so those are REJECTED as manager producers; +0x108 physics
   events verified genuine (0x14019f2bb). No producer of any form
   (resize_8 or inlined) exists for gap rings +0x48 (block+0x00,
   find-or-create cache) or +0xa8 (block+0x60, unused). */
typedef struct pw_j_resource_queue_block60 {
    pw_j_intrusive_list list0_incoming;   /* +0x00 head/tail/count(+0x10) */
    pw_j_intrusive_list list1_live;       /* +0x18 */
    pw_j_intrusive_list list2_retiring;   /* +0x30 count@+0x40 rel */
    pw_j_ring_array     ring_gap;         /* +0x48 T8 ring (semantics undecoded) */
} pw_j_resource_queue_block60; /* total 0x60 */

/* Resource manager object layout (size >= 0x2e8; destructor-shaped
   clear-all @0x1401b2e90 touches ring@+0x2d0). Blocks 0..5 are
   pw_j_resource_queue_block60 at +0x00..+0x240. At +0x240 sits a
   three-ring block (0x48) instead of lists: ring_incoming@+0x240
   (pop-execute-move source, elem vcall+0x20(elem,manager,ctx) via
   0x1401b1880), ring_live@+0x258 (move destination), ring_retiring@
   +0x270 (pop-execute-destroy via 0x1401b1920: elem vcall+0x28 then
   scalar-deleting dtor). Final block60 at +0x288 (lists +0x288/+0x2a0/
   +0x2b8, gap ring@+0x2d0 freed in destroy-all @0x1401b3666-3687). */
typedef struct pw_j_resource_manager {
    pw_j_resource_queue_block60 blocks_00_60_c0_120_180_1e0[6]; /* +0x00..+0x240 */
    pw_j_ring_array ring_incoming_240;   /* +0x240 */
    pw_j_ring_array ring_live_258;       /* +0x258 */
    pw_j_ring_array ring_retiring_270;   /* +0x270 */
    pw_j_resource_queue_block60 block_288; /* +0x288..+0x2e8 */
} pw_j_resource_manager; /* total 0x2e8 */

/* 0x70-byte shape-template record (global table 0x140cf4210..0x140cf5ef0,
   stride 0x70, 67 records; static init @0x140083ef0). Nine 12-byte float3
   groups: inputs g0..g4 (zero-filled by ceea0; g4 zero in cef60, fifth
   input vec in cf1c0), computed g5..g8 (0..3 vec3s from
   shape_template_face_vec_from_3points @0x1402cf470 = cross-product based),
   mode dword@+0x6c (3 in cef60-set records, 0 in cf1c0/ceea0 records as
   observed; template dword+0x60 = g8.x tested by surface builders). */
typedef struct pw_j_shape_template_record70 {
    float    input_vecs_00[15];    /* +0x00 g0..g4 (5x float3) */
    float    computed_vecs_3c[12]; /* +0x3c g5..g8 (4x float3, zero-padded per builder) */
    int32_t  mode_6c;              /* +0x6c (3 for cef60 records) */
} pw_j_shape_template_record70; /* total 0x70 */

/* Cursor text buffer (JSON serializer scratch buffer used by the crash-report
   builder @0x1401d0d90 and its helpers @0x1401cbxxx). Not a ring_array: buf is a
   heap char array, cursor advances monotonically with capacity checks
   (cursor < cap) and NUL termination after each append; no wrap, no head.
   segment_count@+0x10 is the current indentation depth (2 spaces per level,
   appended by cursor_text_buffer_append_indent @0x1401cba40). */
typedef struct pw_j_cursor_text_buffer {
    char*    buf;            /* +0x00 heap char array */
    uint32_t cap;            /* +0x08 capacity in bytes */
    uint32_t cursor;         /* +0x0c current write position (NUL at cursor) */
    uint32_t segment_count;  /* +0x10 indentation depth / repeat count */
} pw_j_cursor_text_buffer; /* total >=0x14 */

/* Vehicle-body tick subobject at body+0x738 (target of
   threaded_tick_task::run @0x14049a1f0: rcx=*(self+0xb8)+0x738
   @0x14049a1f9-200, homed rsi in vehicle_body_water_terrain_tick
   @0x14048d5b0; builder vehicle_body_subobj_build_rings @0x140489520
   rcx=lea [body+0x738] @0x1404aac32, homed r15 @0x140489593).
   Two T8 pointer rings, built ONLY by 0x140489520 appends (grow
   slot_array_resize_8 max(2cap,0x20)) and cleared ONLY by
   vehicle_body_subobj_clear_rings @0x1404bca00 (which also clears the
   FREE-ONLY output ring at +0xab8: cap@+0xac0, head qword@+0xac4).
   Heads are loaded everywhere, stored ONLY as 0 (clear) or never
   written nonzero in any examined builder/tick/reset path; caps are
   0 or pow2>=32 by the standard grow rule (same caveat as generic
   rings if a non-grow caller appears - none found this session).
   Tick (0x14048d5b0) is read-only on both rings: Ring B gate
   [elem+0x58]->owner byte+0x7a @0x14048e1a6-1ae zeroes
   [elem+0xa0]/[elem+0xa4] per entry @0x14048e162/185; Ring A elems
   are 0x128 objects (init vehicle_body_ringA_elem_init128
   @0x140492810) whose float fields +0x18/+0x1c/+0x20/+0x24/+0x28 are
   mutated per tick (@0x14048dec2/ee3, @0x14048e00f-019) - element
   CONTENTS are per-tick state even though the ring headers are not.
   The +0xab8 ring (T48, 0x30 entries) is appended once per tick
   helper invocation when gated (@0x14048d918); reset
   vehicle_body_subobj_reset @0x14048ce90 frees its array.
   2026-12-09 17:10: both tick appends grow via slot_array_resize_48
   max(2cap,0x20) (@0x14048d918/@0x14048e0bd), heads only loaded;
   ctor @0x14049b070/reset @0x14048d090/clear @0x1404bca00 zero
   cap+head; reader vehicle_body_output_ring_accumulate
   @0x14048d170 recomputes (head+i)%cap 2x/entry (@0x14048d30b/376).
   Caps pow2-or-0, heads==0; masking extends to append+reader divs. */
typedef struct pw_j_vehicle_body_tick_subobj {
    pw_j_ring_array ringB_830;  /* +0x830 T8 ptr ring, 0xb8 elems (builder 0x14048ab51) */
    pw_j_ring_array ringA_848;  /* +0x848 T8 ptr ring, 0x128 elems (builder 0x140489a39) */
    uint8_t         pad_860[0x258]; /* +0x860..0xab7 incl. cleared-only rings @+0x860/+0x8a8/+0x920 (clear @0x1404bca00) and transform floats @+0x948..0xa88 (reset @0x14048ce90) - not expanded */
    pw_j_ring_array output48_ab8; /* +0xab8 T48 output ring (entries, cap@+0xac0, head@+0xac4, count@+0xac8) */
} pw_j_vehicle_body_tick_subobj;

/* Microprocessor component's logic-node tree node (this+0x1c0 in
   c_scene_vehicle_component_microprocessor; vtable @0x140b90a28,
   COL 0x140bcd928 -> TD ".?AUc_scene_vehicle_component_microprocessor@@",
   sizeOfThis 55592). Roots: virtual_968 @0x140395650 (slot121,
   add rcx,0x1c0; jmp dispatch_slot6) and virtual_1072 @0x140394e60
   (slot134; slot7 walk then slot8 broadcast with arg3=*(int*)(this+0x44c)
   @0x140394e79). Walkers 0x14038f470/550/630 iterate T8 ptr rings
   ring1@node+0x98 (cap@+0xa0/head@+0xa4/count@+0xa8), ring2@node+0xb0
   (cap@+0xb8/head@+0xbc/count@+0xc0) calling [elem vtable+0x30/+0x38/+0x40]
   (byte slots 6/7/8; sampled bodies are 6B/4B/3B stubs 0x14038a880/
   0x1400cb690/0x14008fcf0 on seat/modeng/micro - size/predicate queries),
   recursing into ring3@node+0xc8 (cap@+0xd0/head@+0xd4/count@+0xd8).
   Caps are pow2-or-0 with head==0 under every observed mutation (CORRECTED
   2026-12-09 15:03/15:04: subtree rings ARE appended by
   microprocessor_subobj_factory @0x1403919b0 via resize8 max(2cap,0x20) and
   consumed by reinit/clear/remove helpers; only the flip-builder's stack ring
   was proven here before that correction). Indirect callers of the roots via
   [reg+0x3c8] (virtual_968): 8 sites; via [reg+0x428] (virtual_1072):
   ONE site @0x1405b7ff6. CORRECTION to B 15:05: there is no separate
   c_vehicle_component_tree vtable @0x140b90df0/COL 0x140394840 - that
   address is microprocessor vtable slot120 (virtual_960 fn ptr). */
typedef struct pw_j_micro_tree_node {
    uint8_t         pad_00[0x98];
    pw_j_ring_array ring1_98;  /* +0x98 entries/cap@+0xa0/head@+0xa4/count@+0xa8 */
    pw_j_ring_array ring2_b0;  /* +0xb0 entries/cap@+0xb8/head@+0xbc/count@+0xc0 */
    pw_j_ring_array ring3_c8;  /* +0xc8 entries/cap@+0xd0/head@+0xd4/count@+0xd8 */
} pw_j_micro_tree_node; /* node at microprocessor+0x1c0 */

/* Slot 6/7/8 census close-out (2026-12-09 14:55): across all 69 core
   c_scene_vehicle_component_* vtables (COL scan, scratch/session_20261209_1453/
   scan_slots2.py), slot6 (+0x30) is a 6B `mov eax,type_id; ret` constant in
   64 classes and a shared stub in 5 (return_null_stub 0x14008fcf0 x1,
   analytics/dtor stub 0x1409a09cc x4); slot7 (+0x38) is return_this_stub
   0x1400cb690 in 66 classes and return_null_stub in 3 (base/basic/block);
   slot8 (+0x40) is return_null_stub in 68 classes and return_this_stub only
   for block. No slot6/7/8 body does per-tick work; the microprocessor tree
   walkers above therefore traverse type-id/identity queries only. The
   14:49 slot-3-only caveat is likewise closed for the threaded-tick entry
   chain: zero call [reg+0x10/0x20/0x18/0x30/0x38/0x40] sites in the
   depth-3 direct-callee closure (101 funcs) of threaded_tick_task::run. */

/* Slot 81/82 (+0x288/+0x290) shared component bodies (2026-12-09 15:00):
   in 68 of 69 core c_scene_vehicle_component_* vtables slot81 =
   component_get_voxel_bbox_min @0x14032b3e0 and slot82 =
   component_get_voxel_bbox_max @0x14032b400 (both read [this+0x58]
   owner def voxel int3s at +0xc0/+0xc8 and +0xcc/+0xd4). Microprocessor
   overrides them (0x140395ff0/0x140396050, flip-aware via owner byte
   +0x40); instrument_data_ui uses 0x1402e0950. Consumers in
   physics_scene_collider_add_and_register @0x1404a1bf0 treat the
   results as collider min/max corners. */
typedef struct pw_j_int3_double {
    double  x_00;   /* +0x00 voxel_min/max double */
    double  y_08;   /* +0x08 */
    int32_t z_10;   /* +0x10 int part (third component stored as dword pair by the getters) */
} pw_j_int3_double; /* 0x14 wire shape written by 0x14032b3e0/0x14032b400 (movsd + dword) */

/* Microprocessor source rings (this+0x358..+0x448, ten T8 ptr rings,
   stride 0x18) and tree node (this+0x1c0). Ctor 0x140461230 zeroes all
   ten headers ({0,0,head0,count0}); build func 0x140394f90 clears then
   fills them from definition slot64 entries by mode@+0x30/type@+0x34
   with grow resize8 max(2cap,0x20) (pow2 caps, heads 0). The tree
   node's own subtree rings (+0x98/+0xb0/+0xc8 relative) are built by
   0x14038fcf0 (called from ctor on this+0x148) and are NOT appended to
   by 0x140394f90; they ARE appended later by microprocessor_subobj_factory
   @0x1403919b0 (resize8 grow, see pw_j_micro_tree_root note below) — so
   walkers do traverse populated subtree rings in steady state. */

/* Microprocessor tree root + subtree node (2026-12-09 15:01 session, slices
   0x14038fcf0/0x14038fea0/0x14038ff40/0x14038ffb0, see PROGRESS-J).
   root at microprocessor+0x148, ctor microprocessor_tree_root_ctor
   (callers: micro ctor 0x140461230, builders 0x140393b10/0x140393c80
   (0x230 heap roots), editor). The +0x60/+0x68 fields are NOT a ring
   header: root_ctor inits them to a 16-dword zero array (alloc 0x40,
   per-dword zero loop @0x14038fe71-8e) and reinit zeroes the same
   16 dwords via [rax] stores @0x140390039-0xa1. Ring headers at
   +0x48/+0x1a0/+0x1b8 and subtree node at +0x78 (see pw_j_micro_tree_node,
   whose +0x98/+0xb0/+0xc8 subtree rings are zeroed by
   microprocessor_tree_node_ctor @0x14038fed7-0x14038ff0a — CORRECTED
   2026-12-09 15:03/15:04: they ARE appended by
   microprocessor_subobj_factory @0x1403919b0 via resize8 max(2cap,0x20)
   @0x14039196b/@0x140391de4; caps pow2-or-0, heads 0, so walkers may use
   wrap-once/masking with the head term retained).
   Rings at root+0x110/+0x128 are T8 ptr rings consumed by reinit/build
   helpers (0x1408c6690 clear, 0x1408c65d0 remove_at) - their ELEMENTS are
   created by microprocessor_subobj_factory 0x1403919b0 (allocs
   0xb8/0x108/0x1b8/0x4e8) and are appended via standard resize8 at
   0x14039196b/0x140391de4. */
typedef struct pw_j_micro_tree_root {
    uint8_t         pad_00[0x48];
    pw_j_ring_array ring_48;      /* +0x48 T8 ptr ring (0x58 elems, clear 0x1408c6410) */
    uint8_t         pad_60[0x18]; /* +0x60..0x77: 16-dword zero array at +0x60 (NOT a ring header) */
    pw_j_micro_tree_node subtree_78; /* +0x78 size 0x98; its embedded rings ring1@+0x98/ring2@+0xb0/ring3@+0xc8 (rel) are root+0x110/+0x128/+0x140 - do not redeclare here */
} pw_j_micro_tree_root;

/* Vehicle load-request ring entries (PROGRESS-J 15:32/15:33/15:40; ring T8
   ptr ring at owner+0x320 {entries@+0x320, cap@+0x328, head@+0x32c,
   count@+0x330}). Entry 0x98B allocated by vehicle_load_request_alloc
   @0x1405499b0 (636B).
   State machine on dword state_10 (15:40 CORRECTION: every value 1..5 has a
   verified writer -- the earlier "state 3 writer NOT located" note is
   superseded by PROGRESS-J 15:33; do not re-hunt it):
     1 fresh (alloc @0x140549bbd) -> 2 enqueue (network_outgoing_enqueue_
     vehicle_load_task @0x140549660, gate @0x1405496d0, store @0x1405496da)
     -> 4 poll-done (vehicle_load_request_poll_task_done @0x14054ba40,
     gate [state]==2 @0x14054baa4 + task done 0x14017d0a0, store
     @0x14054bab7; emits atype-0x29 event to queue+0x340)
     -> 5 finalize (scene_event type45 -> @0x140549e00 store @0x14054a053).
   State 5 handlers republish (type46 @0x14054a120, type47 @0x14054a300).
   Sidecar builders @0x1405d9450/@0x1405dbe70 also do 5->3 on the SAME
   ring entries (stores @0x1405da8c5/@0x1405dd1da, gates ==5) -- retry/
   requeue path; no consumer of state 3 found in ring context. */
typedef struct pw_j_vehicle_load_request_entry {
    uint8_t  flag_00;         /* +0x00 byte (alloc zeroed) */
    uint8_t  pad_01[3];
    int32_t  id_04;           /* +0x04 request id (alloc r12d @0x140549a78; matched [entry+0x4] in enqueue/45/46/47 handlers) */
    void    *body_408_08;     /* +0x08 ptr to 0x408 body object (0x1404be240 @0x140549a91); +0x1f0/+0x190 transform reads in builders */
    int32_t  state_10;        /* +0x10 state (see above) */
    uint8_t  pad_14[4];
    void    *task_18;         /* +0x18 load task ptr (0x128 c_vehicle_local_thread_task_load, vptr 0x140b0e630; set null in 45-handler @0x140549f47, polled by 0x14054ba40) */
    pw_j_str16 name_20;       /* +0x20 str16 (buf reused @0x140549f4b copy; swapped with enqueue arg @0x140549703-716) */
    int32_t  name_len_28;     /* +0x28 name length dword (=[name_20+8] mirror; compared @0x14054a00d) */
    uint8_t  pad_2c[4];
    int32_t  field_30;        /* +0x30 int (stack arg @0x140549b49) */
    uint8_t  pad_314[0x0C];   /* +0x34..0x3f (flags bytes at +0x44/+0x45/+0x47/+0x48 below; +0x38 mask arg read in drain) */
    uint32_t flags_40;        /* +0x40 dword (alloc r13d @0x140549bab) */
    uint8_t  flag_44;         /* +0x44 byte (stack arg @0x140549b54; builders test [rsi+0x46]==0 separately) */
    uint8_t  flag_45;         /* +0x45 byte (stack arg @0x140549b5f; state45 reads [rbx+0x45] @0x140549e7b) */
    uint8_t  flag_46;         /* +0x46 byte (alloc 0 @0x140549a15; tested @0x1405da838/@0x1405dd108) */
    uint8_t  flag_47;         /* +0x47 byte (stack arg @0x140549b9d) */
    uint8_t  flag_48;         /* +0x48 byte (stack arg @0x140549ba8) */
    uint8_t  flag_49;         /* +0x49 byte (alloc 1 @0x140549a19) */
    uint8_t  pad_4a[6];
    pw_j_str16 str_58;        /* +0x58 str16 (alloc "" via pw_str_reserve @0x140549a30; overwritten from caller str @0x140549b71-b92) */
    uint32_t len_68;          /* +0x68 dword (alloc str16 @0x140549a55; = [str_58 len]) */
    uint8_t  pad_6c[4];
    void    *field_70;        /* +0x70 qword (called on in alloc @0x140549a51) */
    void    *field_78_88[4];  /* +0x78..0x97 qwords (stack-arg copies @0x140549b28-3b; triples at +0x78/+0x80/+0x88) */
    uint8_t  flag_90;         /* +0x90 byte (stack arg @0x140549bb7) */
    uint8_t  pad_91[7];
} pw_j_vehicle_load_request_entry; /* total 0x98 */


/* Network packet queue (client_to_server_request side; appended 2026-12-09 15:35).
   Queue header is pw_j_ring_array shape {entries@+0, cap@+8, head@+0xc, count@+0x10}
   with T=8 ptr elements; the [owner+0x340] instance is GENERIC pop-front (heads
   advance nonzero, caps pow2-or-0). Packet objects: vptr@+0 (1-slot vtable),
   type dword@+0x8, payload from +0x10. Stream: {+0x8 cursor ptr, +0x10 remaining
   bytes, +0x14 mode byte (0=read,1=write)} -- the slot0 body signature is
   void packet(void *self, void *stream). Poller event (0x18):
   get_vehicle_state {vptr 0x140b66be0, type 0x29@+0x8, id@+0x10 dword}; its
   slot0 0x14021de90 is the shared dword io. Type-space gotcha: 0x29 in the
   server_to_client space (@0x140228c00 table) is play_equipment_sfx (0x38,
   vptr 0x140b93350), a DIFFERENT class with the same numeric type. */
typedef struct pw_j_packet_stream {
    uint8_t  pad_00[8];
    uint8_t *cursor_08;       /* +0x08 stream cursor (advanced by field size) */
    int32_t  remaining_10;    /* +0x10 remaining bytes (decremented) */
    uint8_t  mode_14;         /* +0x14 0=read, 1=write */
    uint8_t  pad_15[3];
} pw_j_packet_stream; /* >=0x18 */

typedef struct pw_j_client_to_server_get_vehicle_state {
    void    *vptr_00;         /* +0x00 = 0x140b66be0 (COL 0x140bd34a8) */
    int32_t  type_08;         /* +0x08 = 0x29 (client_to_server space) */
    uint32_t pad_0c;
    int32_t  id_10;           /* +0x10 vehicle id (poller stores [entry+0x4]) */
    uint32_t pad_14;          /* 0x18 total */
} pw_j_client_to_server_get_vehicle_state;

/* Vehicle-editor preview subobject (editor+0x2760) and its embedded micro
   tree root (sub+0x118), 2026-12-09 15:56. Ctor vehicle_editor_preview_
   subobj_ctor @0x1407ba570 (sole caller editor ctor path, rcx=lea
   [editor+0x2760]) zeroes +0x00.. headers, sets mode dwords +0x108/+0x10c/
   +0x110=1, and calls root ctor 0x14038fcf0 on lea [sub+0x118]. The slot7
   mode-9 pass @0x1407beb70 (rcx=subobj via wrapper [self+0xe7c]==9) therefore
   walks root rings at sub-relative offsets: root+0x48 -> sub+0x160,
   node ring1 (root+0x110/node+0x98) -> sub+0x228, ring2 (root+0x128/
   node+0xb0) -> sub+0x240, ring3 (root+0x140/node+0xc8) -> sub+0x258
   (not walked by mode-9; 0 hits for [r13+0x258]). Elements are factory objs
   (0x1403919b0 family; ctors e.g. 0x14038daf0 zero elem rings at +0x20 and
   +0x38 incl heads) appended via resize8 grow max(2cap,0x20) / generic
   append helper 0x1408f4750; link/prune funcs 0x1403916f0/0x140391b10 use
   remove_at 0x1408c65d0 and shrink cap/2. Caps pow2-or-0, heads==0 under
   every observed mutation; mode-9 DIVs can use wrap-once/masking there. */
typedef struct pw_j_vehicle_editor_preview_subobj {
    uint8_t pad_000[0x118];
    pw_j_micro_tree_root tree_root_118; /* +0x118 (0x230 heap-root shape) */
    uint8_t pad_rest[0x7380 - 0x118 - 0x230];
} pw_j_vehicle_editor_preview_subobj; /* >=0x7538, opaque tail */

/* pw_j_timing_entry98 -- 152B (0x98) timing/profiler entry in the app-level
   T152 ring at app+0x1a0 {entries@+0x1a0, cap@+0x1a8, head@+0x1ac, count@+0x1b0}
   (mode-9 tail @0x1407c0cab imul 0x98; consumers 0x1401db170/0x1401ddbb0/
   0x1407adf10). Fields observed: str16-ish name (buf read @[entry+0x00],
   len compared @[entry+0xc] in 0x1401ddc72; len mirror @+0x08),
   qword timestamps t0@+0x10, t1@+0x18,... pair-diffs in 0x1401db291/2ca,
   count dword @+0x90 (max 8 qword slots, gate cmp [entry+0x90],8
   @0x1407c0ce3). Layout beyond +0x20 not fully decoded; do not assume.
   Ring grower SOLVED (J 16:10): timing152_ring_append_init_batch
   @0x1401ac7e0 (209B) grows via slot_array_resize_152 max(2cap,0x20);
   all 4 callers pass lea [reg+0x1a0] (@14027d58d/@140839af6/@1408497e2/
   @14086e1e2). Caps pow2-or-min-0x20, heads only loaded; no nonzero-head
   writer found. J 2026-12-09 16:00, corrected 16:10. */

/* Route-graph ring headers + text-layout rings (J 2026-12-09 16:31, ring side
   of B 16:35 static steps (a)-(c)). Route graph object: octree/gather tree at
   +0xa0 (gather_ring_entries_in_aabb @0x1408e2ca0 arg; leaf node ring
   {entries@node+0x38,cap@node+0x40,head@node+0x44,count@node+0x48}, children
   at node+0x18 stride 8), source point ptr ring at +0x108 {entries@+0x108,
   cap@+0x110,head@+0x114,count@+0x118} walked read-only by
   route_graph_build_points_aabb @0x14057bae0 (div @0x14057bb4c); scalars
   radius@+0x268, radius_sq@+0x26c. Nearest-in-radius @0x14057b640 is
   FIRST-HIT (not nearest): AABB = point +/- [graph+0x268], returns first
   gathered entry with dist2 < [graph+0x26c]^2 gate @0x14057b71e. Contrast
   nearest_point_in_aabb20000 @0x14057c210 (true min-distance over +-10000
   box const @0x140bb4d44). Gather out-rings are stack T8 rings zeroed by
   callers; leaf append @0x1408e2bc0 uses standard ((head-1)+count)%cap
   append (head READ, never stored in body) -- keep (head+i) term, caps
   pow2-or-0 via resize8 max(2cap,0x20). Text layout: T16 line ring
   {entries@+0,cap@+8,head@+0xc,count@+0x10} grown via resize16 in
   text_layout_line_split @0x1401ba420 (3 sites @0x1401ba46e/6b7/77e);
   heads only loaded. Geometry object from create @0x1401b2d10 stored at
   draw_obj+0x28 in text_rebuild_from_utf8 @0x1401ba790. Sorted ptr set
   @0x1408bce20 is a T8 ring kept sorted by binary-search insert + bubble-up
   (grow resize8); heads only loaded. No new pw_j_ struct body: existing
   pw_j_ring_array shape covers all of the above. */

/* Route-graph build helpers (J 16:34): the graph object carries T16 rings at
   graph+0x8 (edge list via route_graph_add_edge @0x1405769d0: entries@+0x8,
   cap@+0x10, head@+0x14, count@+0x18; entries are {pt@+0x00, dist@+0x08}
   16B) and per-point T16 rings at point+0x28 (name tags via
   route_graph_attach_name_to_entry @0x14057b8f0 + "ocean_path" lattice
   appends in route_graph_build_links_from_entries @0x14057bae0; ring
   {entries@+0x28,cap@+0x30,head@+0x34,count@+0x38} relative to point).
   Grow is resize16 @0x1408e14a0 max(2cap,0x20) everywhere; heads only
   loaded. No new pw_j_ struct body: pw_j_ring_array covers the headers. */
/* text_geometry_buffer_init @0x1408d0120 buffer object (NOT a ring):
   {buf1@+0x00, cap1_bytes@+0x08, buf2@+0x10, cap2_bytes@+0x18,
    vertex_count@+0x20, index_count@+0x24} -- 0x28 bytes. The init zeroes
   buf/cap fields BEFORE the size compares, so its realloc fast path is
   dead (always free+realloc when size!=0). Recorded in findings only. */

/* J 17:12 notes (no new struct body; pw_j_ring_array covers the headers):
   overlay-head rings -- world+0x64b8 T624 {entries@+0x64b8,cap@+0x64c0,
   head@+0x64c4,count} (grower settled J 17:05); world+0x30 T8 ptr ring
   {entries@+0x30,cap@+0x38,head@+0x3c,count@+0x40} read by
   world_debug_nearby_entry_draw @0x140557310 (grower NOT located);
   entry+0x58 T8 ring in world_graph_debug_draw_entry @0x14057a150.
   Sibling tick @0x14048fd50 appends T56 records (0x38 stride) to rings on
   [obj+0xa0]/[obj+0xb0]/[obj+0xa8] subobjects and one T48 record to [obj]
   deref ring -- all grow max(2cap,0x20), heads only loaded. */
/* J 17:18 notes (no new struct body; pw_j_ring_array covers the headers):
   tick node slot arrays -- weights floats @node+0x98 (58 slots, idx*4) and
   positions float3 @node+0x188 (idx*12, i.e. +0x180/+0x184/+0x188 from the
   array base lea) are built ONCE at vehicle build by
   vehicle_body_slot_weights_build @0x140486db0 (+ twin @0x140488260), called
   from vehicle_body_subobj_build_rings @0x140489636/643 with rcx=self
   (= body+0x738 subobj). fa90/air only READ them per tick; the per-tick
   builder question (B 17:10 step (2b)) reduces to lookup
   vehicle_body_slot_axis_matrix_lookup @0x1402f1ce0 (58-entry axis table). */
/* J 17:34 notes (no new struct body; pw_j_ring_array covers the headers):
   sim render-core rings (B 17:31 camera trio + marker + crosshair, ring side):
   sim+0x3028 T8 ptr ring {entries@+0x3028,cap@+0x3030,head@+0x3034,
   count@+0x3038} walked (head+i)%cap by simulation_render_submit_core
   @0x1407b01a0 @0x1407b0810-850 into camera_marker_project_entry
   @0x14069ef90 (cap pow2 NOT proven -- do not mask); crosshair header via
   [self+0xf8]->[+0x78] {entries@+0x60,cap@+0x68,head@+0x6c} + field@+0x94
   read once by camera_crosshair_layout_update @0x140712710 @0x140712788-793
   (grower not located -- do not mask). Camera trio @0x1407b0421/441/450
   (rcx=self+0xce8) touch no ring headers: freefly @0x14071b630 / orbit
   @0x14071a170 are O(1) integrators; status @0x14071be90 allocs one 0x58
   event/frame enqueued via network_event_queue_enqueue @0x140236ed0. */

/* J 17:38 notes (no new struct body; pw_j_ring_array covers the headers):
   map pending ring (map+0xfe0 {entries@[+0xfe0],cap@[+0xfe8],head@[+0xfec],
   count@[+0xff0]}, T4 dwords, drained per camera_map_update_pass
   @0x1406a7a50 then freed-to-empty -- grower not located, do not mask);
   [map+0x88] T8 ptr ring {entries@[+0x98],cap@[+0xa0],head@[+0xa4],
   count@[+0xa8]} walked by map_pending_entry_dispatch @0x1406b0d50 (grower
   not located, do not mask); sim+0x3028 T8 ptr ring {entries@[+0x3028],
   cap@[+0x3030],head@[+0x3034],count@[+0x3038]} grown ONLY by inline append
   in simulation_marker_update_items @0x1407b6060 @0x1407b8baa (resize8
   max(2cap,0x20)) with inline shrink cap/2 @0x1407b8d38 -- pow2/head==0,
   masking valid (supersedes J 17:34 unproven note for this ring);
   crosshair T4 ring via [self+0xf8]->[+0x78] {entries@[+0x60],cap@[+0x68],
   head@[+0x6c]} + cursor dword @+0x94 (grower still not located -- do not
   mask). */

/* J 17:45 notes (no new struct body; pw_j_ring_array covers the headers):
   crosshair selector rings SOLVED -- the named-selector layout sub-object
   ([owner+0xf8]->[+0x78] on c_ui_photo_mode, and [elem+0x78] on every
   selector child) carries TWO rings: a T8 ptr ring of child items at
   +0x78 {entries@[+0x78],cap@[+0x80],head@[+0x84],count@[+0x88]}, a T4
   value ring at +0x60 {entries@[+0x60],cap@[+0x68],head@[+0x6c],
   count@[+0x70]} (ints via selector_ring_append_item_and_value
   @0x1408a9850, float bits via twin @0x1408a9260; both grow max(2cap,0x20)
   via resize8/resize4, count++ on both, livecount++ @+0x90), cursor
   dword @+0x94 + float offset @+0x98 (setters @0x1408acc60/@0x1408cf800/
   @0x1408cf900/@0x1408b57a0). Photo-mode owner child table @owner+0x78..
   0x140 (named_selector instances, final vptr 0x140b79498
   c_ui_element_named_selector<uint>, mid 0x140b92b70
   c_ui_element_composite_ext; photo virtual_8 @0x14070fb80 stores the
   +0xf8 child @0x140710b75). Caps pow2-or-0, heads==0 under observed
   mutation -- masking valid on the crosshair div @0x140712793 and the
   photo sync divs (ctor-zero not sliced, recorded).
   [map+0x88] show ring SOLVED -- same shapes, different object: the
   show-owner (map+0x88 deref) carries a T8 ptr ring at +0x98
   {entries@[+0x98],cap@[+0xa0],head@[+0xa4],count@[+0xa8]} appended ONLY
   by c_ui_element_map_context_menu::virtual_8 @0x140697790 (7 inline
   appends, resize8 max(2cap,0x20), head loaded only) and read-only
   walked by the 19 reader divs (prompt dispatch x11 + handlers/helpers
   x8). Caps pow2-or-0, heads==0 under observed mutation -- masking valid
   (ctor-zero not sliced, recorded). Supersedes J 17:38/17:39 unproven
   notes for both rings. */

/* 2026-12-09 17:53 addendum (comment only, no new struct body):
   - pw_j_vehicle_body_tick_subobj Ring-B elem (0xb8): the embedded ring
     at elem+0x18 is a T24 ring {entries@[+0x18],cap@[+0x20],head@[+0x24],
     count@[+0x28]} (tick div @0x14048eca2 over head=[rbx+0x24]/cap=[rbx+0x20],
     stride 24 via lea [rdx+rdx*2] @0x14048eca9 then [rax+rdx*8+0x8] =
     slot*3*8; CORRECTED 18:01 -- was misread as T12; +0x8 is the entry
     int field, not a second component). Builder zeroes the header
     inline @0x14048ab7f-87 AND grows it inline @0x14048ac86-add
     (resize24 @0x1408e1930 max(2cap,0x20), head loaded only) -- masking
     @eca2 NOW VALID (supersedes the 17:53 "needs elem-local grower /
     do not mask" note; the slot-weight builder's stack T12 ring
     @0x1404914c0 is a different ring -- do not conflate).
     Gate ptr [elem+0x58] (tick byte [gate+0x7a] @0x14048e1aa): builder stores
     the MATCHED node ptr on the match-loop hit (@0x14048ad36 je -> 0x14048b066
     rcx=[rdx+rax*8] -> jmp @0x14048ad47) and NULL on the miss fallthrough
     (@0x14048ad44 rcx=r13d=0) -- see PROGRESS-J 17:53 finding 5 (corrected).
   - c_ui_element_named_selector<uint> (final vptr 0x140b79498): ctor
     @0x1408aceb0 zeroes ONLY the +0x30 sub-ring; the selector T4 ring @+0x60
     and T8 ring @+0x78 headers are NOT zeroed there (alloc-zero reliance).
   - [map+0x88] show-owner: the ptr is stored by the map-object builder
     @0x1406a65a0 ([rsi+0x88]=rbx @0x1406a78d8, rsi=map rcx); the show-owner's
     +0x98 ring header IS zeroed inline at its 0xe0 alloc
     ([rbx+0x98]=0/[rbx+0xa0]=0/[rbx+0xa8]=0 @0x1406a781b-2d). */

/* 2026-12-09 18:01 addendum (comment only, no new struct body):
   - Traversal app rings (scene_render_traversal @0x1406be1b0, ctx r15=rbx
     @0x1406beb67): the four ctx rings @+0xb4d58 (T8 ptr), @+0xb49b0 (T0x1d0),
     @+0xb49c8 (T8), @+0xb4d20 (T8 ptr) have exactly ONE binary-wide ref each
     (the traversal reader load/div) and ZERO stores -- construction is
     alloc-zero (ctx is a large embedded object zeroed by its ctor family
     @0x140899440 incl. lea [rdi+0xb4d20] @0x1408994c3). No grower located;
     the 9 traversal DIVs stay div (do not mask on this evidence). The
     elem-local T0x1d0 ring {entries@[elem+0],cap@+8,head@+0xc,count@+0x10}
     uses resize_464 @0x1408f10e0 (imul 0x1d0 @0x1408f1102) -- explicit-cap
     helper, pow2 is caller policy; no mask claim from the helper alone.
   - Push family complete: all eight pushes (17:55 five + type-0 @0x140671b40
     @+0x168 + type-1 @0x140674370 @+0x228 + type-3 @0x140674870 @+0x270)
     supply max(2cap,0x20) at their own sites via resize232 @0x1408e4d00;
     the two non-standard resize232 sites are a shrink (cap/2, gated
     count<cap/2 && cap>0x20 @0x1405712dc-ec) and a next-pow2 round-up
     (shr/or/inc @0x14066fcdc-0b) -- both pow2-preserving. */

/* 2026-12-09 18:02 addendum (comment only, no new struct body):
   - render_simulation_subpass @0x1406aa040 DIV census (47 DIVs, all classified):
     14 local stack T8 rings (headers @rbp+0x0..0xf0 step 0x18 + @rbp-0x48/-0x30/-0x18;
     r14d=0 @0x1406aa37a) are filled ONLY via gather_ring_entries_in_aabb
     @0x1408e2ca0 (out ring grows resize8 max(2cap,0x20) @0x1408e2ddb-e9) and read
     with a count==0 guard before each DIV -- caps pow2-or-0, head==0 by zeroing;
     masking valid with the (head+i) term retained. 11 rsi (ctx6) DIVs read T0x68
     rings @rsi+0x0..0x108 step 0x18 (count-gated @0x1406ac030 etc.); T104 builders
     (@0x140302906 r14d=0x20 @0x140302836, @0x140596736) supply max(2cap,0x20) --
     recorded but the traversal 9-DIV "stay div" scope note (18:01) is NOT extended
     here without a computed-base check. 14 r12 (arg4) DIVs read the T0x5e0 ring
     ([rcx]=entries,[rcx+8]=cap,[rcx+0xc]=head; grow @0x140694130 resize1504
     max(2cap,0x20), 2 sites binary-wide). 2 nested DIVs @0x1406ab8be/abaee read
     elem+0x5c8/elem+0x5b0 ptr rings (T8; zeroed @0x1408dd767-7f; appends resize8
     max(2cap,0x20) @0x140544e25-36 cluster + @0x1408873f6-404 cmp-0x20 idiom).
     Callers: sim-core direct sites @0x1407b130b (r9=[sim+0x3c80] @0x1407b1291,
     arg5=lea [r15+0x988]) + wrapper @0x1407b5fd0 (r9=rbx=[r8+0x3c80],
     arg5=lea [rsi+0x138] @0x1407b6027) -- arg4/arg5 identities differ per caller,
     so "rsi rings" and "r12 ring" are caller-supplied objects, not fixed fields. */

/* 2026-12-09 18:10 addendum (comment only, no new struct body):
   - ctx6 (subpass arg5 / rsi) is a caller-supplied render-context object
     ([rbp+0x18b8] @0x1406aa0e0, deref [rsi+0x3c0] @0x1406aa0ee) -- NOT the
     simulation object (CORRECTED 18:10; caller A passes lea [r15+0x988]
     @0x1407b12d5, caller B lea [rsi+0x138] @0x1407b6027). Its T104 rings
     @ctx6+0x0..0x108 (11 headers) have growers ONLY at resize104's 5 sites
     (3 grow max(2cap,0x20) + 2 cap/2 shrinks) -- heads loaded only, caps
     pow2-or-0; the 11 rsi DIVs are mask-valid on that census (supersedes
     18:02 stay-div; policy call is B/human's). The sim ctor @0x1407a2a80
     zeroes [sim+0x3c80]=0 (arg4 T1504 ring ptr, @0x1407a2d5f) and
     dword[sim+0x3c40]=0x10100 (byte+0x3c42=1); the +0x3c88 subobj is
     sim_ctx6_subobj_init @0x1402a6a00 (vptr 0x140b63a30) -- unrelated to
     ctx6. r12 (arg4) ring ptr @sim+0x3c80 is replaced by the executor
     block @0x1407b82b1 (in the afl-merged 0x14018c2b0 region).
   - Nested elem rings of the 1504 entries (CORRECTED 18:10 verification --
     supersedes the same-session "T32, mask-valid" claim above): +0x5c8 is
     a T8 ptr ring (6 resize8 appenders, @0x140544e36 cluster -- but r14
     provenances at those sites are a physics caller arg (r8 @0x140544ccf)
     and the mp-large editor object (rcx @0x140884da0, disp +0xb5228), NOT
     proven 1504 entries; @8be stays mask-valid only on the zero-init basis
     + no nonzero writer, same honesty standard as traversal). +0x5b0 has
     TWO inline appenders @0x1405528bd/@0x140552986 writing 32B float entries
     (shl5, resize32 max(2cap,0x20)) into objects loaded from a ptr ring
     ([r12+0x40] div [r12+0x48] @0x140552203, gated [elem+0x570]!=0 &&
     [elem+0x300]==0) -- but the subpass reader @abaee dereferences
     8-byte POINTERS ([rax+rdx*8] -> [rdi+0x78] @0x1406abafe-02), and the
     1504 entry-provenance (append-init @0x140694130 callers) was NOT
     sliced, so whether the T32 float ring and the ptr-read ring are the
     same object is UNRESOLVED. @abaee stays DIV (do not mask on this
     evidence). Entry clear pair @0x1408ee050 clears both offsets
     (+0x5c8 via @0x1408e2a70, +0x5b0 via slot_ptr0xb0_array_clear_all
     @0x1408e2b10 freeing 0xb0 objects) -- consistent with ptr rings, in
     tension with the T32 float appenders; recorded as observed.
   - Heightfield (terrain_heightfield_get @0x140312a90 / _add @0x140312ca0):
     hf object mutex @+0x78; dirty ring T20 at hf+0xc8 (add appends,
     resize20 @0x1408e3c40, all grows max(2cap,0x20)); get has 3 callers
     (0x140314470, tick, script virtual_640 @0x140734470); add has 7
     (tick x3, 0x1403fxxxx x2, @0x14049ff75, holder-apply @0x1407943c6).
     Lock is held across the appends in every examined caller; dropping
     it remains a dynamic question (B 18:03 finding 4). */

/* Addendum 2026-12-09 18:19 (heightfield thread census + ctx6/nested/traversal
   provenance sharpening; no new struct body -- pw_j_ring_array covers the
   headers):
   - Heightfield caller threads (ring side only): get @0x140312a90 has exactly
     3 E8 sites (sample branch-A @0x14031455e, vehicle tick @0x14048e9af,
     script shim @0x140734499); add @0x140312ca0 has exactly 7 (water slot107
     @0x1403f279f/66d3, tick x3, chain @0x14049ff75, holder-apply @0x1407943c6).
     Resolved direct callers all sit under the serializer/tick_all host family
     (0x14054bb20 -> slot107 per-component dispatch; 0x1407425a0 serializer ->
     world-init pass @0x140770bf0) or behind the script shim (zero direct
     callers, vtable-only). The mutex (@hf+0x78) is held across the entire
     get read and across both add appends; dropping the get lock still needs
     the dynamic thread readout (script-shim thread unproven).
   - Ctx6 (subpass arg5) rings: grower census complete (3x max(2cap,0x20) +
     2x cap/2 shrink under resize104 @0x1408efa30, J 18:10) -- masking on the
     11 rsi DIVs rests on the grower census, NOT on a located ctor-zero (the
     render-ctx object at simcore-arg4+0x988 / wrapper arg rsi+0x138 ctor was
     not sliced; do not cite sim ctor @0x1407a2a80 for them).
   - Nested +0x5b0: entry-init @0x1408dd2c0 zeroes both nested headers
     ([rax]=0/[rax+8]=0/[rax+0x10]=0 @0x1408dd772-79 / @0x1408dd788-8f) and
     clear pair @0x1408ee050 frees both as ptr rings (0xb0 elems @0x1408e2b10),
     while the only located +0x5b0 appenders write 32B float entries on
     ptr-ring-loaded objects (@0x1405528bd/@0x140552986) -- same-object identity
     with the subpass ptr-read ring @abaee remains UNRESOLVED; @abaee stays DIV.
   - Traversal app rings (@+0xb4d58/+0xb49b0/+0xb49c8/+0xb4d20): the ctx object
     is the 0xccbe0 heap alloc memset-zeroed @0x1408979c5-d0 BEFORE its ctor
     @0x140898450 (which inits the +0xb4d20 header inline @0x1408994da-e1 and
     pair-ring @+0xb4d38 via @0x140545b10) -- alloc-zero basis for heads==0 is
     now construction-backed, but no grow site was located, so the 9 traversal
     DIVs stay DIV (caps could be set by a computed-base writer invisible to
     disp censuses). */

/* 18:23 addendum: radar surface rings + camera/winch +0x4b0 slot-pointer
   fields (PROGRESS-J 18:23; addresses in SYMBOLS-J). Radar tick
   @0x1403bc5e0 owns TWO T24 double3 rings on the component object:
   ring_478 at +0x478 {entries@+0x478,cap@+0x480,head@+0x484,count@+0x488}
   and ring_4b0 at +0x4b0 {entries@+0x4b0,cap@+0x4b8,head@+0x4bc,
   count@+0x4c0}; entry = 3 doubles (24B, stride (slot*3)*8 @0x1403be823-36).
   Ctor @0x1403b9e90 zeroes both headers (cap+head qwords) @0x1403ba0e4-eb /
   @0x1403ba11a-28 after installing radar vptr 0x140b9f438 @0x1403b9ecb.
   ring_4b0 sole grow: max(2cap,0x20) via resize24 @0x1408e1930 @0x1403be806
   (head loaded only) -- caps pow2-or-0, heads==0; clears free-if-cap +
   zero buf/cap @0x1403bc84d/@0x1403bcb07/@0x1403beefb. ring_478 grower
   not located in the tick slice (clear-only observed @0x1403be3fe-441) --
   do not extend pow2 to it. Camera slot3 @0x140363760 and winch slot3
   @0x1403e5240 use +0x4b0 as a resolved slot64-entry POINTER cache field
   (find_slot result store), NOT a ring: offset +0x4b0 is class-polymorphic. */

/* 2026-12-09 18:35 addendum (comment only, no new struct body):
   Slot-3 resolver family census (pefile walk over 98 component vtables):
   slot3 (+0x18) bodies calling component_table_find_slot are the NORM, not
   the exception -- camera (13 finds), winch (5), water (14), rope_hook (28),
   logic_gate (19), seat (11), engine (12), steam (13), connector (13),
   rx (13), handle (14) etc.; ~50 classes have a distinct find-calling slot3.
   Shared bodies: return-null stub (13 base/template classes), slot_array_resize
   helpers' UI siblings (non-components, rejected). Exceptions with NO find
   calls: microprocessor (50B placement hash in slot3), flag (222B). The
   slot-pointer cache fields (e.g. +0x4b0 on camera/winch) are class-owned
   resolved-entry pointers written at slot3 creation/rebind rate -- not rings.
   Subpass arg4 T1504 ring (grower @0x140694130, 2 sites) and ctx6 T104 rings
   (resize104 @0x1408efa30, 5 sites) are pow2/head==0 under the complete
   grower census -- the 32 arg4/ctx6 DIVs join the mask-valid list. */
/* 2026-12-09 18:38 addendum (comment only):
   Ctx6 resize104 grower set CLOSED (PROGRESS-J 18:38): all 5
   slot_array_resize_104 @0x1408efa30 sites window-verified -- grows
   pointer_emitter(0x140302915, floor r14d=0x20 @0x140302836), sibling
   0x140596763 (floor eax=0x20), generic @0x1408afa36 (floor eax=0x20);
   shrinks @0x140302c54/@0x1408b8a74 gated count<cap/2 && cap>0x20
   (edx=cap>>1). Heads loaded-only at every grow; resize104 zeroes head
   @0x1408efade. The 11 ctx6 rsi DIVs are mask-safe on the complete
   grower census (ctor-zero still not located -- do not cite sim ctor).
   Radar tick @0x1403bc5e0 heads/caps provenance (PROGRESS-J 18:38):
   ring_478 {entries@+0x478,cap@+0x480,head@+0x484,count@+0x488} is a
   T64 ring (entry stride shl 6 @0x1403bf0b5): ctor-zero @0x1403b9e90
   ({[rdi+0x478]=0,[rdi+0x480]=0 qword,[rdi+0x488]=0} @0x1403ba0e4-f2),
   count NEVER incremented in tick (gated cmp count<=8 @0x1403be460,
   cmp 0 @0x1403bf056; idx via div [r14+0x480] @0x1403bf0ac etc.),
   clears zero buf/cap/head @0x1403be413-419/0x1403bcb00/0x1403beedd-ee4.
   NO grower located in tick or whole-binary disp census -- caps stay
   DIV-ONLY (masking not extended); likely grown by radar ctor-path or
   a computed-base helper outside the tick. Six inline resize64
   (0x1408e3b40) sites in tick are STACK rings (@rbp+0x58 sites
   1-2, @rbp-0x78 site 4) + ctx ptr-rings ([rbx] sites 3/5, rbx=[rbp+0x4c8]
   copy), NOT ring_478. */

/* 2026-12-09 18:40 addendum (comment only, no new struct body):
   T96 census CLOSED (PROGRESS-J 18:40): all 13 slot_array_resize_96
   @0x1408e5060 sites are max(2cap,0x20) grows or cap/2 shrinks
   (gated count<cap/2 && cap>0x20) -- no explicit non-pow2 newcap
   exists. T96 caps are pow2-or-0 globally; heads load-only at grows.
   Nested 1504 +0x5b0/+0x5c8: entry-init @0x1408dd2c0 zeroes both as
   T8 ptr-ring headers; the 54e930 T32 float appends at +0x5b0 belong
   to a different object family (host+0x40 ptr-ring elems). @abaee/@8be
   DIVs stay DIV (no same-object appender proof). */

/* 2026-12-09 18:44 addendum (comment only, no new struct body):
   T96 floor residual closed (PROGRESS-J 18:44): @0x140596a3a's r9d is
   [r13+0x20] with r13==0 (xor @0x140596978, no intervening write;
   back-edge r9d=0x20 @0x1405970d5) -- max(2cap,0x20) verbatim, so T96
   pow2-or-0 is now register-complete at all 13 sites.
   Nested 1504 +0x5b0/+0x5c8 writer census (PROGRESS-J 18:44, negative
   for same-object): whole-binary resize8+lea window (3,060 resize8
   calls) finds only 6 genuine +0x5c8 ptr appends -- scene link
   0x140544ca0 (owner=[arg3], stamp [obj+0x3c8]), transition v16
   @0x14027dcb6 (ring r13+0x5f8 sub-ring), tile-editor v16
   @0x1408850bc x4 (r14 editor this, ring+0x560..0x5c8 fields) -- none
   takes a 1504-stride base; 46 imul-0x5e0 sites cluster only in
   append_init/resize1504/subpass/sim-core/1504 getters. No appender
   for entry+0x5b0/+0x5c8 on a 1504-stride base exists by disp-32 /
   resize-window census; @abaee/@8be stay DIV permanently. */

/* 2026-12-09 18:46 addendum (comment only, no new struct body; SUPERSEDES the
   18:44 addendum's nested-exclusion wording):
   T40 grower idiom CLOSED (PROGRESS-J 18:46): all 69 slot_array_resize_40
   @0x1408e1290 sites are max(2cap,0x20) grows or cap/2 shrinks (verbatim
   floor 0x20 at every site, incl. particle_state_tick_104's 0x28-ring append
   @0x140596d31). T40 caps pow2-or-0; the 0x28-ring append DIV joins the mask
   patch. Nested 1504 +0x5b0/+0x5c8 ptr rings ARE populated: sim-core
   fcn.1407b6060 appends (0x68 elems @+0x5c8, 0xb0 elems @+0x5b0) + removes via
   ADD-computed bases (add rdi,0x5b0 on imul-0x5e0 entry base) + resize8
   max(2cap,0x20)/cap>>1 -- @abaee/@8be + sim-core twins mask-valid with count
   guards. The T32 float writers @0x14054e930 remain a different family. */

/* 2026-12-09 18:50 addendum (comment only, no new struct body; B 18:47 steps
   (2a)/(2b) closed from the J side):
   - sim+0x3c80 lifecycle closed: ctor c_game_state_simulation @0x1407a2a80
     (sole E8 @0x14084baa4, rcx=0x3f00 alloc rax homed [rsp+0x50] ->
     rcx=rax @0x14084baa1, rdi=rcx @0x1407a2a8c, rsi=0 @0x1407a2aab) zeroes
     [rdi+0x3c80]=0 @0x1407a2d5f as part of the +0x3c48..+0x3c80 zero run;
     executor fcn.1407b6060 steals the slot per drain (@0x1407b82b1) and
     teardown @0x1407b9450 zeroes it @0x1407b9492/499. SAME sim object as
     the subpass arg4 readers (r13 sim this) -- B's "different object
     family" residual discharged.
   - Ring-B elem (0xb8, builder @0x140489520 inline init only): qword zero
     +0x00/+0x08, dword +0x10; embedded T24 vec3 ring @+0x18
     {entries@+0x18,cap@+0x20,head@+0x24,count@+0x28}; qword zero
     +0x30/+0x38, dword +0x40; ptrs +0x48 (node backlink, refcounted) /
     +0x50 / +0x58 (gateobj, NULL on builder miss); qword zero +0x60/+0x68;
     vec3_zero_12b x4 @+0x70..0xa0; qword +0xa0/+0xa8, dword +0xb0, byte
     +0xb4 zero. Tick reads: [elem+0xa0]/[+0xa4] zeroed in gate loop
     (@0x14048e162/185), [elem+0x58]->+0x7a gate, floats +0x70/74/78.
     Fields +0x00..+0x10/+0x30..+0x40/+0x50/+0x60/+0x68/+0xa8.. beyond
     zeroing not read in tick slice -- no semantics claimed. */

/* 18:55 addendum (comment only, no new struct body; pw_j_ring_array covers
   both headers): (a) the embedded T24 vec3 ring @elem+0x18 IS grown inline
   in the builder (@0x14048ac86-add, resize24 max(2cap,0x20), head loaded
   only) -- B 17:50 "never pushed / permanently excluded" was a census-scope
   miss (header addr cached in [rbp-0x20] at @0x14048ab77-7b, reloaded at
   @0x14048ac86; no lea [reg+0x18] at the grow site). Tick read @eca2
   (gate [rbx+0x28]!=0, div [rbx+0x20], [rbx+0x18] entries, +0x8 colour ->
   0x1402f1ce0) is mask-valid on standing terms. (b) Radar ring_478
   {entries@+0x478,cap@+0x480,head@+0x484,count@+0x488} is T64 grown inline
   in tick_slot107 @0x1403be6a8-c6 (rbx=lea [r14+0x478] @0x1403be3fe held
   across the walks; resize64 max(2cap,0x20)) from ctor-zero
   @0x1403ba0e4-eb -- the [rbp+0x58] stack T64 (r12 entries) is a different
   ring. Reader DIVs (5x div [r14+0x480] + [rbx+0x8] walks) mask-valid;
   heads never written nonzero. (c) Ring-B elem tick reads now censused
   full-extent: floats +0x70..+0x9c and backlinks +0x48/+0x50 are read;
   +0x00..+0x10/+0x30/+0x38/+0x40/+0xa8..+0xb4 are zeroed-never-read in
   tick -- no semantics claimed for them. */

/* 18:56 addendum: network packet-logger settings object (caller of
   network_packet_logger_init_setting_names @0x140237a90). vptr
   0x140af9830, COL 0x140bd7cc0, TD .?AUc_network_packet_logger@@.
   Body @0x140237a90 fills ~330 storm_str16 fields (lea [rdi+disp] +
   len dword @disp+8 + reserve 0x14017ca10 + memcpy 0x1409a1120) up to
   +0x47c0; each field is {char* buf@+0x00, u32 len@+0x08, u32 cap@+0x0c}
   at the lea base -- NOT a pw_j_ring_array (no entries/cap/head/count,
   0 div/resize in extent). The [rdi+0x3c80] str16 is one such field
   (sync_creative_menu_settings); it is NOT the sim+0x3c80 arg4 slot
   (different object). No struct body minted for the logger. */

/* 18:59 addendum (comment only, no new struct body): E s85 exclusion container
   probed read-only by tile_entry_find_nearest_holder_by_name @0x14057a3b0 and
   tile_entry_collect_holders_then_pick_random @0x14057a7a0 -- header shape
   {buckets@+0, cap@+8, head@+0xc, count@+0x10} (pw_j_ring_array-compatible,
   entries are 8B (gx,gy) pairs), heads loaded only, grower unlocated (callers
   pass stack/null arg7 in sliced windows; slot82 passes null). Do not mask
   either probe div. Traversal app rings @ctx+0xb49b0/+0xb49c8/+0xb4d20/+0xb4d58:
   census-complete negative (zero disp32 stores + zero ADD-computed formations +
   zero resize-window writers binary-wide, J 18:59 finding 3) -- heads==0 by
   alloc/ctor-zero @0x140898450, caps unproven, 9 DIVs stay div. */

/* 19:10 addendum (gateobj attribution; no new struct body -- pw_j_ring_array
   covers every header named). The tick gateobj [elem+0x58] is the builder's
   matched SOURCE-RING NODE (entries {ptr@+0, key@+8..0x14} in the T24 ring at
   subobj+0x7a0, J 19:10 finding 1): tick rcx==gateobj throughout e1a6..e720
   (single rcx write), so [gate+0x54]/[+0x58] ints, +0x79/+0x7a gate bytes and
   +0x70 successor are gateobj fields -- not nodeA/nodeB ([elem+0x48]/[+0x50]
   backlinks: refcount @+0x2c, lerp @+0x24/28, selector subobj @+0x30 only).
   Class NAME of the node is unrecovered (no vptr read this session) --
   field map only, do not mint a class name. [+0x7a] hysteresis writer is
   vehicle_body_source_node_gate_toggle @0x14049e850 (sole E8; B 19:05 concurs). */

/* 19:12 addendum (source-ring @subobj+0x7a0 coverage; no new struct body --
   pw_j_ring_array covers the header {entries@+0x7a0,cap@+0x7a8,head@+0x7ac,
   count@+0x7b0, T=24 entries {ptr@+0,key ints@+8/+0xc/+0x10/+0x14}}; its
   grower remains unlocated -- see PROGRESS-J 19:12 finding 3. The 0x70
   geometry block beside vehicle_body_slot_ring_node_attach @0x1402f5860
   {counter@+0x20, T28 ring @+0x10, T2 ring @+0x28} is a generic append
   primitive (5 callers), not node-class-specific -- do not type it as part
   of the source node. */

/* 19:16 addendum: source ring @tick-subobj+0x7a0 grower located (see PROGRESS-J
   19:16). Ring header {ptr entries@+0x7a0, uint32 cap@+0x7a8, uint32 head@+0x7ac,
   uint32 count@+0x7b0}; entry24 {void* cell@+0x00, int32 key0@+0x08, int32 key1@+0x0c
   (=0 from the qword-zero append), int32 key2@+0x10, int32 slot@+0x14}. Grower
   vehicle_body_octree_cell_register_source @0x1404829b0 (add r15,0x7a0 append);
   caps pow2-or-0, head==0. Sibling T24 at subobj+0x08 in the same fn is a
   different ring (vec entries) -- do not conflate. */

/* 19:20 addendum: octree register/attach census closure (see PROGRESS-J
   2026-12-09 19:20). vehicle_body_octree_register_wrapper @0x140483040 is a
   load-time forwarder (0..3 register calls gated by octree_register_count_query
   @0x140483460 return 0..2; int3 built by matrix transform of elem pos3).
   vehicle_body_slot_ring_node_attach @0x1402f5860: 0x70 block {dword counter@+0x20,
   T28 vertex ring @+0x10 {entries@+0x10,cap@+0x18,head@+0x1c,count@+0x20},
   T2 idx ring @+0x28 {entries@+0x28,cap@+0x30,head@+0x34,count@+0x38}}; all 27
   grows max(2cap,0x20) (r12d=0x20); append DIVs mask-valid, the 13
   [r8+rbx*8+0x10] reads are the fixed 58-entry terrain singleton table
   (0x140d04b60, stride 0x38) -- NOT rings, keep div. No new pw_j_ struct body
   (pw_j_ring_array covers the T2/T28/ptr headers). */

/* 19:35 addendum: drop-insert rings (see PROGRESS-J 2026-12-09 19:35).
   Cell ring (per 0x28 octree leaf cell): {ptr* entries@+0x00, u32 cap@+0x08,
   u32 head@+0x0c, u32 count@+0x10} + key int3 @+0x18, owner idx @+0x24
   (-1 host / i elem). Born zero in vehicle_body_octree_slot_drop_insert
   @0x140494c40 allocs (@0x140494e0e-29 elem, @0x140494f8e-ac host: full
   0x28 zero + explicit [rbx+0x8]=0 cap / [rbx+0x10]=0 count); grows ONLY
   via max(2cap,0x20) resize8 appends @0x140495087-93. Host ring @holder+0x78
   (holder = body+0x1218): {ptr* entries@+0x78, u32 cap@+0x80, u32 head@+0x84,
   u32 count@+0x88}, born zero in vehicle_body_ctor_fields @0x14049a390
   (@0x14049a85d/861/868, r14=0); grows via max(2cap,0x20) @0x1404950d3-e1;
   erase-shift/shrink in vehicle_body_fire_octree_maintenance @0x140493ba0
   (cap/2 gated count<cap/2 && cap>0x20). Both pow2-or-0, head==0 (heads
   loaded only in drop-insert @0x1404950a6/@0x1404950f6); cell+host DIVs
   join the standing mask patch. pw_j_ring_array covers both headers --
   no new pw_j_ struct body minted. Octree descent nodes (0x48, in
   @0x1408e8710) are NOT rings: {child ptrs@+0x08..+0x40, count@+0x40}. */


/* 19:37 addendum: fire load-time chain (see PROGRESS-J 19:37). Gap fns (not in
   afl.json): 0x140492bf0 vehicle_body_fire_spawn_from_config (arms on docobj
   byte+0x24; tags "count" @0x140ae23d0, "active_fire" @0x140b85380, fmt "%u"
   @0x140b915f8; 1 div [rbp-0x29] @0x140492e18 picks from a temp ptr array
   -- plain array modulo, NOT a ring div); 0x140910eb0 xml apply dispatch
   (tag "outer_compartment_fires" @0x140b85358 at sole ext caller
   @0x1404b0708) / twin 0x140910c70 remove dispatch (worker 0x140492b10,
   tag "pos" @0x140b1278c, always ret 1); 0x140493310 fire-count query is over
   a PLAIN 0x68-stride array {entries@+0, count@+8, seed@+0x10} -- NOT a
   pw_j_ring_array, do not type as a ring. Octree descent clear @0x1408bdcd0
   (8 root slots @+8..+0x40, subtree-free 0x1408e8880 + sized-free 0x48,
   [tree]=0) -- not a ring clear. Fire-maintenance tail appends @0x14049442d
   (rdi=ctx+0xa8 T8) / @0x140494508 (ctx6 [rbp+0x88] T16) / @0x140494553
   (rdi T8) all max(2cap,0x20) -- mask-valid on standing terms. No new
   pw_j_ struct body (pw_j_ring_array covers the T8/T16 headers). */

/* 19:40 addendum (see PROGRESS-J 2026-12-09 19:40). Fire-config chain ring
   notes: stream ring @node+0x18 (0x18 records {first@+0x00, timer@+0x04,
   active@+0x10 byte}) -- grows max(2cap,0x20) in ALL FOUR arms of
   stream_ring_deserialize_entries @0x140910730 (no forwarding grow exists);
   pow2-or-0, heads loaded only, 4 divs mask-valid (load/serialize only).
   Relink append ring = host ring @holder+0x78 (born-zero in
   vehicle_body_ctor_fields @0x14049a390 @0x14049a85d/861/868 -- NOT in
   tick-state ctor @0x14049aa70, whose rcx is body+0x738 tick block only).
   Fire-tail appends in vehicle_body_fire_octree_maintenance (ctx+0xa8 T8,
   ctx6 T16) max(2cap,0x20) verified; variant-dispatch singleton-table divs
   are fixed-table reads (stay div); register-walk playlist ring (vcall-ret
   +0x300 / [elem+0x58]+0x60) grower unlocated -- stay div. No new struct
   body (pw_j_ring_array covers all headers). */

/* 19:47 addendum (see PROGRESS-J 2026-12-09 19:47). Serializer-leg + playlist
   notes: the three timer-recorder legs (0x1408f36c0 settings_int_get_set_defaulted
   E8 x258 / 0x14093f120 xml_read_int_type E8 x13 hardcoded "type" / 0x140192ce0
   settings_bool_get_set E8 x263) are generic tree/stream field accessors over
   linked-list XML (node+0x30 list, next+0x58) -- NOT pw_j_ring_array consumers;
   census 0 divs/resizes/head stores each. Register-walk playlist (walk @0x1404934a0
   div @0x1404935aa): arm1 = microprocessor this+0x300 ring (slot36 return_this
   0x1400cb690, micro-only among 98 core vtables; header zero NOT in micro ctor
   @0x140461230 or base ctor @0x14033d820; grower unlocated); arm2 = [tick-elem
   +0x58]+0x60 ring (writer unlocated); both divs STAY DIV, heads read-only.
   No new struct body. */

/* 19:55 addendum (see PROGRESS-J 2026-12-09 19:55). Transform-trio note:
   type_code_to_float3_axis_vector @0x1402f8d40 (1366B) switches [rcx+0x38]
   (byte table @0x1402f92c4, 67 entries -> 11 classes @0x1402f9298) then
   [rcx+0xc] dir 0..5 (table @0x1402f9308) for class 0, else converts mat9
   [rcx+0x14] via 0x14017a9a0 and combines with sqrt-norm consts
   @0x140bb3fc0..42e4 into *rdx float3; default {0,1,0}. Census 0 divs/
   resizes/head stores. int_mat3x3_mul_mat3x3 @0x14017ab40 (358B, E8 x43)
   full 27-lane multiply, no callees. Both run at per-elem rate in the
   register walk (tick) + wrapper (load) trios -- O(1) math, no ring.
   Playlist grower sharpened-negative (walk div @0x1404935aa stays div):
   micro ctor @0x140461230 has NO +0x300 zero (only +0x358..+0x448 rings);
   base ctor @0x14033d820 has NO +0x300 zero (only +0xb8/+0x130 banks);
   resize8-lea[+0x300] census = 2 rejected sites. No new struct body. */

/* 19:53 addendum: tick-walk converter dead-store note. int_mat3x3_to_float_mat_convert
   @0x14017a9a0 zero-loops out+0/+0xc/+0x18 via vec3_zero_12b @0x140175500 (12B:
   [rcx]=0 qword, [rcx+8]=0 dword, returns rcx; ret @0x140175510.. NO .pdata --
   gap fn; E s98/F:630/H:511 concur "ZEROES, does NOT normalize") BEFORE its 9 movss
   lane stores overwrite all 36 bytes. Ints are XMM-resident before the loop
   (@0x14017a9c1-3a), so removal is safe for this callee alone; helper has 544
   callers and must stay. Recorded as micro-note only (B 19:51 finding 2 concurs);
   no struct body minted for the converter (int9 -> float9, 0x24 in / 0x24 out). */

/* 19:56 addendum (see PROGRESS-J 2026-12-09 19:56). Register-walk playlist
   grower census (B 19:54 step (2b)): BOTH arms closed negatively. Arm A
   (micro+0x300): micro ctor @0x140461230 (299B) zeroes only @+0x358..+0x448
   rings; base ctor @0x14033d820 zeroes only @+0xb8/@+0x130 banks -- NO +0x300
   store in either extent. The 9 resize8+0x300-window hits are virtual_848
   per-component ctx appends (ctx from caller stack arg [rsp+0x78], written by
   tick_all slot106 dispatch @0x14054c14c) + 1 rejected tile-editor stack-str16
   coincidence -- NOT micro+0x300. Arm B ([tick-elem+0x58]+0x60): tick elem is
   pair[0] of the caller pair ring at [r13+0x70] (tick_all walk @0x14054c6a0-d7;
   pair[1]=subobj, holder=pair[1]+0x1218); no [pair-elem+0x58] writer in the
   322-store vehicle-range census. Playlist div @0x1404935aa STAYS DIV on both
   arms; heads read-only (wrap-once valid). No new struct body. */

/* 20:01 addendum (see PROGRESS-J 2026-12-09 20:01). Tick pair ring at
   tick_all host+0x70: T16 ring {entries@+0x70,cap@+0x78,head@+0x7c,count@+0x80},
   16B pairs {pair[0]=elem, pair[1]=subobj}. Walk div [r13+0x78] @0x14054c6a8;
   teardown frees array + zeroes entries/cap/head @0x14054c6dc-f3 (count stale).
   Grower census-negative (resize16 pair-append, lea+0x70 resize windows,
   div-by-[+0x78] pair-shape, vehicle-range [+0x80] stores): stays DIV.
   Descriptor threaded tick_all -> finder @0x1404bd8e0 (arg5 scratch
   [rbp-0x68]) -> driver @0x14049be30, never derefed as a header in either. */

/* 20:03 addendum: tick_all pair ring at host+0x70 {entries@+0x70,cap@+0x78,head@+0x7c,count@+0x80}
   (16B pairs {elem,subobj}) vs octree HOST ring at host+0x78 (T8 ptrs, grown by
   vehicle_body_octree_cell_collect @0x140495e20): same holder object, adjacent-but-distinct
   headers 8 bytes apart -- the +0x78 offsets in 0x140495e20 are the HOST ring, never the
   pair ring. Pair ring has no located grower (J 20:03 census); pw_j_ring_array 0x18 header
   covers both shapes. No new struct body. */

/* 20:09 addendum (see PROGRESS-J 2026-12-09 20:09). Tick_all holder-pair-ring
   filler: remaining pre-walk/post-walk callees discharged (no [+0x70] writer):
   0x140491090 probe (17 E8, stack T28/T12 rings), 0x1404c02a0 prefilter (sole E8,
   rings at this+0x0/+0x30/+0xe8), 0x14054d060 history (sole E8, walks rdx ring;
   its [rax+0x70] stores are field-zero on [rbx+0x60] subobj, not holder),
   0x14054d990 connector (sole E8 rcx=holder; walks holder+0x28 own ring, 0
   resizes in true 851-insn extent), 0x14054ae50 damage (sole E8 rcx=holder;
   2 resize8 grows on [rdi+0x18] subobj ring). Finder leaf temp ring at
   elem+0x12a8 (holder+0x90) + host ring at holder+0x78 are born-zero in
   vehicle_body_ctor_fields @0x14049a81d-87d (owner band holder+0x10..+0x67 +
   host/temp headers, r14=0). Pair ring at holder+0x70 STILL has no located
   filler; @c6a8 DIV stays DIV. pw_j_ring_array covers all headers; no new
   struct body. */

/* 20:20 addendum (see PROGRESS-J 2026-12-09 20:20). World-tick holder callees:
   e4b00 @0x1405e4b00 reads ring at arg5=[rbp+0x110] (@+0xbade8 at worldtick
   site), holder is arg14=[rbp+0x158] read only via [holder+0x330];
   94680 @0x140594680 per-record slots [rdi+0x70/+0x78] are record fields
   (0x80 stride), holder arg11 read only via body ring +0x320..0x330;
   563f40 band-zero. Pair ring at holder+0x70 has no pre-tick_all writer
   (static-closed; DIV stays). Singleton @0x140d06810 is a tile-defaults
   config table (no ring fields); pw_j_ring_array covers the rings. */

/* 20:23 addendum (see PROGRESS-J 2026-12-09 20:23). Tick working rings
   (subobj body+0x738): Ring B @+0x830 {entries@+0x830,cap@+0x838,head@+0x83c,
   count@+0x840} and Ring A @+0x848 {entries@+0x848,cap@+0x850,head@+0x854,
   count@+0x858}, both T8 ptr rings. Ctor vehicle_body_tick_state_ctor
   @0x14049aa70 zeroes both headers ([rax]=0,[rax+8]=0 qword cap+head,
   [rax+0x10]=0) @0x14049ae19-46; sole builder vehicle_body_subobj_build_rings
   @0x140489520 appends with grow resize8 max(2cap,0x20) verbatim at all three
   sites (@0x140489a80 RingA1 lea [r15+0x848], @0x14048c02d RingA2, @0x14048ac11
   RingB lea [r15+0x830]); heads loaded only. Output T48 ring @+0xab8 zeroed
   @0x14049b070-7e in the same ctor. Tick @0x14048d5b0 reads RingA x6 divs
   [rsi+0x850], RingB x9 divs [rsi+0x838] (B 20:20 x5 corrected), zero header
   stores. Extra tick-local T64 append @0x14048f25f is on arg2-obj+0x360
   (rbx=lea [r12+0x360], r12=[rbp-0x20]=arg2 from threaded_tick_task
   [self+0xd0]), grow resize64 @0x14048f23b -- different object, do not
   conflate with subobj rings. Heightfield: grids selected per access by
   chunk=((zcell>>3)<<5)+(xcell>>3) vs count@[hf+0]: jb -> grid idx@[hf+0x64]
   else idx@[hf+0x60] (get @0x140312c48-5c / add lanes @0x140312e7a/@0x140312f2c);
   dirty T20 ring @hf+0xc8. pw_j_ring_array covers the headers; no new struct body. */

/* 20:31 addendum (see PROGRESS-J 2026-12-09 20:31). Tick working rings
   (subobj body+0x738, rsi=rcx in tick @0x14048d5b0): Ring B @+0x830
   {entries@+0x830,cap@+0x838,head@+0x83c,count@+0x840}, Ring A @+0x848
   {entries@+0x848,cap@+0x850,head@+0x854,count@+0x858}, T8 ptr rings.
   Sole writer = builder @0x140489520 (lea r14/rsi/r13 appends + resize8
   max(2cap,0x20)); ctor-zero = tick_state_ctor @0x14049aa70 @0x14049ae19-46
   (subobj object). Tick extent: ZERO disp stores to the band; RingA x6 /
   RingB x9 DIVs are read-only. B 20:25's definition-ctor zero basis
   (@0x1403176a0 [rdi+0x830]=0) is def+0x830, a different object -- do not
   cite for tick rings. Tick arg2-obj T64 ring @+0x360 (grow resize64
   @0x14048f23b): ctor-zero not sliced; keep DIV until sliced.
   Heightfield: idx_cur@[hf+0x60], idx_prev@[hf+0x64], count@[hf+0];
   select per access (chunk<count -> prev else cur); NO disp32 store to
   +0x60/+0x64 exists in 0x140300000-0x140800000 (writer computed-base).
   pw_j_ring_array covers the headers; no new struct body. */

/* 20:33 addendum (comment only): terrain heightfield layer indices are written
   by terrain_heightfield_commit_swap @0x140313370 (per-frame commit, swap at
   pending>=0x400) and terrain_heightfield_oil_config_serde @0x140312750
   (load/save defaults src=0/dst=1). J 20:31 "no DWORD store" negative is
   withdrawn -- both stores are [rbx+0x60]/[rdi+0x60] dword stores quoted in
   PROGRESS-J 20:33. Tick Rings A/B grower stands as builder @0x140489520
   (B 20:28 disp-form negative was alias-blind to lea'd bases). */

/* 20:36 addendum: (1) tick arg2 T64 ring @[arg2+0x360] -- arg2 =
   [tick_task+0xd0], set at task creation @0x1404bd7d9 from the submitter's
   stack slot, ultimately lea [world+0xbaef0] @0x1405eea62 (world_tick ->
   tick_all [rsp+0x58] -> [rbp+0x40] -> submit [rsp+0x20] -> task +0xd0).
   The +0x360 ring header is a zero-initialised temp (no embedded-object
   field writer exists binary-wide: zero lea+0x360/resize64 lookbacks and
   zero bbe50 disp stores); header {entries@+0x360,cap@+0x368,head@+0x36c,
   count@+0x370} covered by pw_j_ring_array. (2) ctx6 T16 ring (fire
   append @0x140494508, grow resize16 @0x1404944e4) = caller-supplied
   stack temp at fire stack-arg6 ([rbp+0x88]): tick_all stack local
   [rbp-0x60] zeroed @0x14054c21d, freed+zeroed on exit @0x14054c772-787;
   chain world_tick -> tick_all -> submit @0x1404bd8e0 -> core
   @0x14049be30 -> fire @0x140493ba0. Ctor-zero discharged for both. */

/* 20:49 addendum (comment only): heightfield regen leg -- commit_swap
   @0x140313370 gates regen on byte [hf+0x74]!=0 (@0x1403133b3); regen
   @0x140314080 clears it @0x1403143d4 (r14=hf). Setters of [hf+0x74]=1
   are world-init stores @0x1405e73f4/@0x1405e7edd on rbx=lea[...+0xbb3f0]
   (construction-time). Tick-state other rings: +0x8c0/+0x8d8/+0x8f0
   clear-only in tick (@0x14048d6f0-76c); +0x860/+0x868 are octree-helper
   args in builder (0x1408be660/0x1408e15a0), not ring headers written by
   appends; +0x920 unreferenced in tick+builder. No new struct body. */

/* 20:50 addendum (comment only): tick-state other headers resolved.
   +0x8c0/+0x8d8/+0x8f0 are ring-shaped headers {entries@+0, cap@+8,
   head@+0xc, count@+0x10} (ctor zeros @0x14049ae89-aec1; tick clear
   @0x14048d6f0-76c free+zero gated byte [rsi+0x950]==0; clear helper
   frees @0x1404bca46-aba) with NO appender found binary-wide on the
   tick-state subobject (lea census: 73 non-stack hits, all foreign
   objects; vehicle-cluster disp census: only ctor/clear/tick/output-
   accumulate hits). They stay clear-only workspace; do NOT mask (no
   consumer located). +0x920 is NOT a ring header: it is a refcounted
   shared-ptr slot (intrusive_shared_ptr_assign @0x1408ed0d0; node
   {ptr@+0, refcount@+0x8}, ctrl alloc 0x10 in ctor @0x14049aef7-f13).
   Sole subobj reader beyond ctor/clear is vehicle_body_output_ring_
   accumulate @0x14048d170 (@0x14048d48e: copies [sub+0x920] into the
   0x38 output object's +0x20 slot). +0x950 byte: reset sets 1
   @0x14048d0e2 / clears @0x14048d13a (r15b=0 path) -- gates the tick
   clear block; semantics beyond that not claimed. No struct body
   change: pw_j_vehicle_body_tick_subobj pad_860 already covers these. */

/* 2026-12-09 20:51 addendum (worker-J session 20:51): shared-ptr release twin + tick +0x8f0 pack-slot.
   intrusive_shared_ptr_release @0x140345970 (87B gap fn): slot release -- dec [node+0x8] refcount,
   sized-free 0xc payload @0x1403459a0 + 0x10 node @0x1403459a8 on zero, *[slot]=0 @0x1403459b5.
   E8 x10 + E9 x20 binary-wide. The tick-subobj +0x920 slot's clear path
   (vehicle_body_subobj_clear_rings @0x1404bca40) passes &[subobj+0x920] to it -- closing the
   "presumed by symmetry" gap left at J 20:50 finding 1. Node shape {ptr@+0, refcount@+0x8}
   as at intrusive_shared_ptr_assign @0x1408ed0d0.
   Tick stack pack: vehicle_body_water_terrain_tick stores &[subobj+0x8f0] -> [rbp+0x1e0]
   @0x14048dbf4 (beside [rbp+0x1a0]=&[rsi+0x7b8]) and NEVER reads [rbp+0x1e0] again in its
   1877-insn extent (fresh census this session: the store is the only [rbp+0x1e0] reference;
   the next calls are singleton getter 0x140296940 + admission @0x140946910 taking
   &[rbp+0x130]/&[rsi+0x7c0] args, neither touching [rbp+0x1e0]). Recorded as a dead stack-pack
   slot (or consumed via a computed stack read -- excluded in the tick extent; callee-side reads
   via rsp-relative would need the pack to be an outgoing-arg frame, which rbp-relative homes
   are not). No struct body changes. */

/* 2026-12-09 21:00 addendum -- network peer/player rings + host packet queue (comment only, no new struct body; pw_j_ring_array covers all four headers).
   api peer ring @api+0x190 {entries@+0x190, cap@+0x198, head@+0x19c, count@+0x1a0} T8 ptr (0x1a8 peer records, peer_id u16 @rec+0x80, steam_id @rec+0x140);
   player ring @api+0x1c0 {entries@+0x1c0, cap@+0x1c8, head@+0x1cc, count@+0x1d0} T8 ptr (same records, unconditional push in set_loaded);
   remote-player ring @api+0x1d8 {+0x1d8/+0x1e0/+0x1e4/+0x1e8} (0xc0 records, get-or-create, heads loaded only);
   host packet queue @holder+0x98 {entries@+0, cap@+8, head@+0xc, count@+0x10} relative to holder (0x30 pkt {type@+0, key@+4, steam@+8});
   ack queue @holder+0x100 (disconnect enqueue). All appends grow resize8 max(2cap,0x20), heads loaded
   except the pop-front drain @0x140189280 (head advances, free-if-empty/shrink cap/2). */

/* 21:11 addendum (register-walk playlist fallback resolved): the walk's
 * [elem+0x58]+0x60 fallback base is the vehicle definition; the playlist ring
 * is definition+0x60 (buoyancy_surfaces, T130 surface entries, XML loader
 * appends @0x140903ad0 via slot time of life; ctor clear @0x140318358;
 * postinit rebuild @0x14031ec2d flag1). Caps pow2-or-0 by the XML-append rule
 * (grow max(2cap,0x20)), heads==0 -- the fallback div @0x1404935aa is
 * mask-valid on standing terms; only arm A (micro+0x300) stays div. */

/* 21:15 addendum (worker-J, no new struct body): tick blend accessors --
   receiver is the RingA/B elem+0x30 sub-object: 13 floats @sub+0x0c..0x3c
   (selector band), gate float @sub+0x40 (elem+0x70 absolute); born-defaulted
   by vehicle_body_ringA_elem_init128 @0x140492810 (+0x74q=20.0f bits etc.,
   load-time only). a_eval mask {0,1,2,5,6,8,9} @0x1402edb38, b_eval mask
   {0,1,2,7,8,9} @0x1402edbb8 (pefile+manual section math, 21:15). Tick
   callees 0x140185020 (AABB compose), 0x1402bdfd0 / 0x1402c3af0 / 0x1402c3be0
   (terrain float probes) touch no pw_j_ring_array header (extent censuses
   21:15: 0 intdivs / 0 resizes / 0 head stores each). */

/* 21:25 addendum (env-ctx ctor/grower/shrink solved, B 21:14 (a)):
 * env ctx (embedded at world+0xbade8; menu twin world+0xb5050) =
 * pw_j_env_context below (size >=0xd0 at least; +0x50 gridN=0x100).
 * Ring @ctx+0x78 T=160: ctor env_ctx_ctor_zero_ring 0x1402c1d70 zeroes
 * entries/cap(+head qword)/count @0x1402c1dce-ddd; grower
 * slot_array160_append_init_env 0x1408d07f0 (resize160 0x1408e98f0
 * max(2cap,0x20)); shrink env_ctx_prune_expired_entries 0x1402c2d20
 * (shift-left + cap/2 resize160, free-if-empty; head NEVER written --
 * loaded only). Caps 0-or-pow2>=32, heads==0 => the 2c3d40 flag-leg
 * divs @0x1402c3e8f/@0x1402c40ef are MASK-ELIGIBLE on standing terms
 * (modulo B/human drafting the patch; != tick RingA/B). 512-float wind
 * table at ctx+0xb3be0 written by terrain_ctx_build_wind_table512
 * 0x1402bc5e0 (ctor-family, 4 callers) -- plain array, not a ring. */
typedef struct pw_j_env_context {
    uint8_t     pad_00[0x50];
    uint32_t    grid_n_50;       /* +0x50 = 0x100 (256) ctor @0x1402c1dc3; divisor of polar-remap %gridN idivs (0x1402c1790) -- NOT the ring cap */
    uint32_t    pad_54[6];
    pw_j_ring_array ring160_78;  /* +0x78 T=160 env emitters: entries@+0x78 cap@+0x80 head@+0x84 count@+0x88; grow 0x1408d07f0, shrink 0x1402c2d20, sample divs 0x1402c3e8f/40ef */
    float       scale_90;        /* +0x90 (ctx floats recomputed per tick in prune @0x1402c2e5b+; +0x94/+0x98/+0x9c/+0xa0/+0xa4 lerp targets) */
    float       scale_94;
    float       scale_98;
    float       scale_9c;
    float       scale_a0;
    float       scale_a4;
    float       flow_a8[3];      /* +0xac/+0xb0/+0xb4 flow/remap floats (prune writes @0x1402c2d85/df2/e48; samples read in 2c3d40 @0x1402c3d60-78) */
} pw_j_env_context; /* >=0xb8 (+0xb8.. zeroed by ctor @0x1402c1dfe beyond) */

/* 21:29 addendum (env-ring append census complete; extend pw_j_env_context):
 * append160 grower census (fresh E8+window scan J this session): env helper
 * slot_array160_append_init_env 0x1408d07f0 has 3 E8 sites in 2 funcs --
 * env_ctx_add_emitter_entry 0x1402c2b20 @0x1402c2b3e (rcx=ctx+0x78, world
 * embed via add_emitter wrapper 0x1407802a0 + scene_event_dispatch holder
 * [scene+0xce190]) and tornado XML loader 0x140900150 @0x14090027b/@0x140900593
 * (rcx caller-assembled stack arg [rsp+0x88]; caller gap fn
 * env_weather_overrides_xml_load 0x1402c3160 passes &[ctx+0x78] @0x1402c335a).
 * Twins are FOREIGN rings, do not join: 0x1408ba2b0 x10 (lea [r15/r14+0x38]
 * object rings in 0x140572640/0x14057abf0), 0x1408b3640 x10 (STACK-local rings
 * [rbp-0x70]/[rbp-0x18]/[rbp-0x20]), 0x1408d0cc0 x4 (event-dispatch subobj rings
 * [rax+0x318/+0x328/+0x1a0] via getter 0x14017b3b0). Clear helper
 * slot_array160_clear_all 0x1408d0740 (asymmetric zeroing like T96/T64 clears).
 * Head census in all 6 helpers (env append/prune + 3 twins + clear): ZERO stores
 * to [ring+0xc] (loads only: @0x1408d0827/0x1408ba2eb/0x1408b367b/0x1408d0cf2;
 * prune loads [rbp+0x84]); ctor zeroes head via qword cap+head @0x1402c1dd6.
 * Sample receivers: 2c3d40 x21 -- world/menu ctxs at +0xbade8/+0xb5050 via
 * prune legs, logic_gate via [rbp-0x78] holder ptr @0x1403c8b62, bd460 via
 * STACK-local r12=[rbp+0x1e8] @0x1404bd4f4 (same grow rule, not world embed).
 * Polar remap 0x1402c1790 is a plain float transform (%256 grid wrap), NOT a
 * ring -- B terrain_polar_remap name adopted. Register-walk arm-A (micro
 * this+0x300, slot36=0x1400cb690 ret-this @0x140b90b48) is a tree-node ptr ring
 * built by water virtual_960 appends (0x1403f1a00); walker div stays DIV
 * (see PROGRESS-J 21:29). */

/* 22:01 addendum (damage host-ring provenance; no new struct body -- headers are
 * pw_j_ring_array): engine slot107 damages spawn via slot_array_reserve_8
 * @0x1408cdf80 (grow resize8 max(2cap,0x20) @0x1408cdfa6, slot div @0x1408cdfc0)
 * into the T8 ptr ring at [host+0x1178] {entries@+0x1178,cap@+0x1180,
 * head@+0x1184,count@+0x1188} (host = caller arg5 [rbp-0x50] @0x14034e005/00c,
 * ctor-zero NOT traced) + shared_ptr90 attach (ctrl 0x10 {obj@+0,refs@+8},
 * twin @0x1408eb470); drained by particle_host_ring_maintenance_walk
 * @0x140308f20 (shift-left removes, cap/2 shrinks, heads never written on the
 * host ring). DISTINCT ring: the particle T96 ring @+0x38 inside
 * c_scene_particle_spawn_with_velocity_gate @0x1403050c0 advances head nonzero
 * via pop-front @0x1403067d0 (cmovne store [rbx+0x44] @0x140306844) -- keep
 * (head+i) there; do not mask. */

/* 22:08 addendum (damage host-ring ctor-zero RESOLVED; no new struct body --
 * headers are pw_j_ring_array): the engine damage host object is the holder
 * subobject embedded at world(c_scene)+0x4ce8 (fresh-alloc 0xbbbe0 world via
 * c_scene ctor @0x1405e6940, mov rsi,rcx @0x1405e6959, or app subobj). Its
 * ctor steam_workshop_holder_wide_ctor @0x1405f3ac0 (3 E8: world @0x1405e6e1d
 * rcx=lea [rsi+0x4ce8], editor @0x140897bb9 rcx=lea [rdi+0xb5890], menu
 * @0x1408995ad rcx=lea [rdi+0xb51d8] -- same holder TYPE at three embed
 * offsets) zeroes the T8 header {entries@+0x1178,cap@+0x1180,head@+0x1184,
 * count@+0x1188} plus sibling +0x1190 ring and 5 more quad headers
 * (+0x11a8/+0x11c0/+0x11d8/+0x11f0/+0x1208) @0x1405f3af1-ba6 -- HEADS=0 at
 * birth. Binary-wide disp32 census: ZERO stores to [+0x1184] (the head field
 * of this header) anywhere; the only other +0x1178-family stores are other
 * structs (@0x1403b6xxx component ctor vptr 0x140b6afe0 this-object, str16
 * cap presets @0x140238360, singleton fields @0x14036ddbc). Engine host
 * provenance: slot107 dispatcher @0x14054bb20 homes caller stack arg
 * [rbp+0x1f0] -> [rbp-0x20] @0x14054bbcb, filled from [rsp+0x50]=rbx=
 * lea [r13+0x4ce8] @0x1405ee9ee by the world tick caller @0x1405ebd20;
 * walker called with the same rcx @0x1405ee9f5. Caps pow2-or-0 + head==0
 * now proven for the +0x1178 host ring on the same terms as definition
 * rings (grow-only appends via reserve8 + ctor-zero); particle T96
 * pop-front ring @+0x38 still keeps (head+i). See PROGRESS-J 22:08. */

/* 22:11 addendum (output-ring + dispatch; no new struct body -- headers are
 * pw_j_ring_array): tick output ring at subobj+0xab8 is T48 (slot*0x30):
 * both appends in vehicle_body_water_terrain_tick @0x14048d5b0 grow via
 * slot_array_resize_48 @0x1408e5280 max(2cap,0x20) BEFORE the div
 * (@0x14048d918/div @0x14048d932; @0x14048e0bd/div @0x14048e0d7), heads only
 * loaded; reader vehicle_body_output_ring_accumulate @0x14048d170 walks it
 * read-only (2 divs/entry @0x14048d30b/@0x14048d376). Resize48 zero-cap leg
 * does NOT write head (stale head with cap==0; count gates apply) -- same
 * shape as the 22:01 slot_array160 clear. Particle spawn dispatch
 * @0x140306c80 is pure forwarding (double-deref [[slot]] + 6-arg repack ->
 * spawn @0x1403050c0): zero header stores, cannot introduce non-grow-first
 * caps; ring96 head discipline is the callee's grow-first legs
 * (@0x140305526-549/@0x140305ab5-ae5) + pop-front @0x1403067d0 head store
 * @0x140306844 (pop-front @0x1403067d0 is called ONLY on the walker dead-leg
 * element rcx=[[host+0x1178 elem]] @0x14030900d: its ring is [elem+0x38]
 * {entries@+0x38,cap@+0x40,head@+0x44,count@+0x48} -- the SAME ring class as
 * the spawn target rcx (which carries pos@+0x60): spawn appends load head
 * only, the walker pop-front store [rbx+0x44] advances head on dead elems.
 * Masking the spawn append divs keeps the (head+i) term; the pop-front walk
 * divs keep div (head advances nonzero there). See PROGRESS-J 22:11. */
/* J 22:31 addendum (worker-J session 2026-12-09 22:31 UTC): vec3 T24 elem ring
   {entries@+0x18,cap@+0x20,head@+0x24,count@+0x28} grown inline by builder
   @0x140489520; finder temp T12 ring at holder+0x90
   {entries@+0x90,cap@+0x98,head@+0x9c,count@+0xa0} grown only by leaf
   append @0x140495719. Covered by pw_j_ring_array; no new struct body. */

/* J 22:42 addendum (getter +0xbae60 ring; supersedes 22:41 "narrowed-eligible"
 * scope): the sole slot_array160_get_by_index caller ring is
 * traversal-arg2+0xbae60, NOT proven == world+0xbae60. Env feeder appends
 * world+0xbade8+0x78 (=world+0xbae60; world ctor @0x1405e6940 lea [rsi+0xbade8]
 * @0x1405e71eb -> ctor @0x1402c1d70). Giant arg2 x4 callers: [r14] value /
 * [r14+0x70] / [rsi+0x18] -- none is [ce190]+0x38. Header at +0xbae60
 * {entries,cap@+0x68,head@+0x6c,count@+0x70}: zero stores binary-wide;
 * 9 resize160 sites all max(2cap,0x20)/cap/2. Getter div STAYS DIV
 * (wrap-once only) until an arg2 caller proves the world identity.
 * pw_j_ring_array shape covers the header; no new struct body. */

/* J 23:33 addendum (parent-reader param2 entry rings; no new struct body --
 * headers are pw_j_ring_array shape at offsets): populate's 0xf0-stride
 * entry array (slot_array_f0_entry_array_reset @0x1408bc6e0, alloc count*0xf0)
 * carries per entry: subobj at +0x30 with TWO rings -- append ring @+0x0
 * {entries@+0x0,cap@+0x8,head@+0xc,count@+0x10} (T72 elems, appended in
 * vehicle_body_parent_a2_reader @0x1404aaf80 @36f via resize72) and clear ring
 * @+0xa8 {entries@+0xa8,cap@+0xb0,head@+0xb4,count@+0xb8} (cleared at af80
 * head @0x1404aafc5 + by slot_f0_entry_subobj_clear @0x1408dec80; zeroed in
 * the reset loop @0x1408bc82d-833). The af80 head-clear touches ONLY the
 * +0xa8 ring; the +0x0 append ring is born-zero in the reset loop
 * ([rcx]=0/[rcx+8]=0 qword/[rcx+0x10]=0 @0x1408bc7b1-b8 after add rcx,0x30)
 * and never cleared by af80. Inner parent-reader ring @ab0b3: fallback arm
 * reads definition+0xa8 voxels (T60 via slot_array60_append_init
 * @0x1408caf70); micro arm reads micro+0x318 (grower unlocated, stays div).
 * See PROGRESS-J 23:33 findings 1-2. */

/* J 23:45 addendum (premises (i)+(ii) for @ab0b3 discharged; no new struct
 * body -- headers are pw_j_ring_array shape): (ii) the definition voxel ring
 * header @def+0xa8 {entries@+0xa8,cap@+0xb0,head@+0xb4,count@+0xb8} is
 * born-zero in vehicle_definition_ctor @0x1403176a0 ([rcx+0xa8]=rsi(0)
 * @0x1403176ff, [rcx+0xb0]=rsi @0x140317706 covering cap+head qword,
 * [rcx+0xb8]=esi @0x14031770d) and re-zeroed on reset in
 * vehicle_definition_ctor_reset @0x140318310 (free-if-cap @0x140318376-85,
 * [rdi+0xa8]=0 @0x14031838a, [rdi+0xb0]=0 @0x140318391, qword [rdi+0xb4]=0
 * @0x140318397). (i) slot36 (+0x120) over all 69 core component vtables =
 * return_this 0x1400cb690 only for c_scene_vehicle_component_microprocessor;
 * return_null 0x14008fcf0 in the other 68 (pefile census this session) --
 * so the parent-reader/register-gate +0x318 micro arm fires iff the A2 elem
 * is the microprocessor. Fallback-arm divs @ab0b3/@b0821 are mask-eligible
 * arm-gated; micro-arm instances stay div. See PROGRESS-J 23:45. */

/* J 23:50 addendum (consumer ring birth quote; no new struct body -- headers
 * are pw_j_ring_array shape): the af80 inner consumer @0x14047ea70 appends to
 * hdr {array@[entry+0x60],cap@[entry+0x68],head@[entry+0x6c],count@[entry+0x70]}
 * where entry = 0xf0-stride param2 entry and consumer rcx = entry+0x30 subobj
 * (af80 mov rcx,r14 @0x1404ab145, r14=rdx @0x1404aafbf). So the ring is
 * subobj+0x30 {entries@+0x30,cap@+0x38,head@+0x3c,count@+0x40} inside the
 * 0xf0 entry. Born-zero in slot_array_f0_entry_array_reset zero loop
 * ([rcx+0x60]=0 @0x1408bc7d3, qword [rcx+0x68]=0 @0x1408bc7d7 cap+head,
 * [rcx+0x70]=0 @0x1408bc7db count, rcx=entry+0x30) and re-zeroed by
 * slot_f0_entry_subobj_clear @0x1408dec80 (@0x1408ded7a qword [rbx+0x6c]=0).
 * entry+0x90/+0x94/+0x98 = 0x100 and +0x9c.. = -0x100 bbox defaults in the
 * same loop are NOT a header. See PROGRESS-J 23:50 finding 1. */

/* J 2026-12-10 addendum (micro+0x318 grower solved; amends the 23:45 note
 * above -- "micro-arm instances stay div" is SUPERSEDED): the microprocessor
 * component's +0x318 header is a T60 ring on its embedded logic root
 * (root = this+0x148; root+0x1d0 == this+0x318). Born-zero in the root ctor
 * @0x14038fcf0 ([rdi+0x1d0]/[rdi+0x1d8]/[rdi+0x1e0] @0x14038fe08-16, rdi=root
 * via micro ctor lea rcx,[rbx+0x148] @0x14046124d). Rebuilt by
 * microprocessor_logic_rebuild_grid @0x1403921c0 (inline clear @0x14039230e-323,
 * then slot_array60_append_init @0x1408caf70 loop @0x140392340-343 writing
 * entry {i, 0, j, flag|1}). Caps pow2-or-0 (grow max(2cap,0x20) + resize60
 * head=0), heads==0 under every observed mutation. The af80/register-gate
 * divs @0x1404ab0b3/@0x1404b0821 are mask-eligible ARM-GATED on BOTH arms
 * (micro arm now proven; fallback def+0xa8 per 23:45). The cea00 +0x318 legs
 * are a DIFFERENT owner's T16 ring -- do not cite. Sibling root rings:
 * +0x188 T64, +0x1a0/+0x1b8 (same ctor zero band). See PROGRESS-J
 * 2026-12-10 00:23 findings 1-2. */

/* 2026-12-10 addendum (J): micro root rings +0x1a0 (A) / +0x1b8 (B) -- pw_j_ring_array {entries@+0x0,cap@+8,head@+0xc,count@+0x10}, T8 ptr rings of 0x130 surface entries (ctor 0x1402f8930). Born-zero in root ctor @0x14038fcf0 zero band (A @+0x1a0, B @+0x1b8 -- see obj_14038fcf0_rootctor.txt). Cleared at every rebuild by slot_ptr130_clear_all @0x1408cb370 (in 0x140392640 head; also destroyer @0x140394470 tails). Grown ONLY by microprocessor_grid_build_surface_containers @0x140392640 (alloc 0x130, shape @entry+0x38, orient @entry+0xc, pos @entry+0x00, matrix @entry+0x14 via 0x1402fa0c0): A = 2WH+2W+2H ptrs, B = WH ptrs (W=[root+0x40], H=[root+0x44]). Micro-relative: root+0x1a0 = micro+0x2e8, root+0x1b8 = micro+0x300 (playlist arm A). Root+0x1d0 (micro+0x318, T60) and root+0x188 (T64) are the rebuild_grid leg-2/leg-1 rings -- distinct headers, same zero band. No new struct body; pw_j_ring_array covers both headers. */

/* 2026-12-10 addendum (PROGRESS-J 2026-12-10 00:40 findings 1-2): the bf060 arg1
   owner is the 0x408 object built by vehicle_body_408_object_ctor @0x1404be240
   (called from vehicle_load_request_alloc @0x1405499b0 on every load-request
   alloc, old [entry+8] destroyed first @0x140549aa5-ab7). Its ten pair rings at
   +0x318/+0x330/+0x348/+0x360/+0x378/+0x390/+0x3a8/+0x3c0/+0x3d8/+0x3f0 (stride
   0x18 each: entries@+0x00,cap@+0x08,head@+0x0c,count@+0x10) are born-zero in
   the ctor band @0x1404be528-0x1404be5ea (qword cap+head=0 per ring), grown
   ONLY by cea00 @0x1404ceaa0 via resize16 @0x1408e14a0 max(2cap,0x20) with
   head LOAD dec-in-reg (zero [+0xc] stores in cea00/bf060). Caps pow2-or-0,
   heads==0 under every quoted mutation -- the ten pair-append divs are
   mask-eligible on standing terms (slot=(head+i)&(cap-1), head retained).
   Distinct from the af80 micro-arm +0x318 ring (0x3c stride, root+0x1d0 path). */

/* 2026-12-10 addendum (J, PROGRESS-J 00:47 findings 2-3): the 408-object @0x1404be240
   carries a ring at obj+0x0 {entries@+0x0,cap@+0x08,head@+0x0c,count@+0x10} (T8 ptr ring,
   born-zero @0x1404be261/264/268) in addition to the ten pair rings at +0x318.. above.
   Sole located reader: vehicle_load_request_state4_to5_finalize second-div loop
   @0x14054a070-08c (r8=[entry+0x8] 408-obj, count gate @54a061, call 0x1404a5830/elem).
   No grower located (Pattern-A mov rcx,[.+8]->resize8 = 0 hits binary-wide; Pattern-B
   10 hits all embedded-at-+8/stack/other-object, rejected) -- caps unproven, STAYS DIV.
   Distinct from the +0x318 pair rings and from the owner+0x320 registry ring. */

/* 2026-12-10 addendum (J, PROGRESS-J 01:35 findings 1-5): the 0x988 render-context
   object (alloc 0x988 @0x14074d36d / 0xee0 alloc @0x14074c4fd + init @0x140794b90 ->
   ctor @0x1406e8bc0) carries ~40 pw_j_ring_array headers stride 0x18 from +0x00 to
   +0x980, all born-zero in the ctor band (qword entries, qword cap+head, dword count).
   The nine push headers (+0x168 T232, +0x1b0 T232, +0x228 T232, +0x258 T232,
   +0x270 T232, +0x318 T200, +0x360 T200, +0x450 T128, +0x558 T60) grow only via their
   push fns' max(2cap,0x20) + reserve next-pow2; heads load-only at every grow/div;
   cleared by render_context_list_clear_all @0x1406e9430. Push rcx = ctx+0x988 base
   (giant r13=[rbp+0x110] arg2 object, reloaded verbatim; batch dispatch rcx varies
   by elem-kind -- per-site identity out of scope). Caps pow2-or-0, heads==0. */

/* 2026-12-10 addendum (J, PROGRESS-J 01:44 findings 1-3): vehicle-body particle
   rings. Body object (0x14f8 class, ctor fields @0x14049a390 + particle ctor
   @0x1404d31b0 + tick_state_ctor @0x14049aa70) carries four T56 pw_j_ring_array
   headers (T=56, resize @0x1408e2470 explicit-newcap):
   - body+0x620 main particle-B ring {entries@+0x620,cap@+0x628,head@+0x62c,
     count@+0x630}: born-zero @0x1404d3590/597/59e + tick qword @0x14049acb6;
     POP-FRONT (live head): pop-if drain in particle_system_b_tick @0x1402fbf37,
     appends @0x1402fc16e/34a/687 grow resize56 max(2cap,0x20) head-load-only.
     Do NOT drop head term.
   - body+0xff8 src_a T56 ring {+0xff8/+0x1000/+0x1004/+0x1008}: read-only in
     particle A (@0x1402fd751) + B src reads (@0x1402fc1b6/1c2); born-zero in
     ctor band @0x1404d31b0 ([rsi+0x638..]=0 span covers it via rsp-relative
     band -- exact +0xff8 store: tick-state zero-run qword [rsi+0x5d0..649]
     relative to tick block body+0x738; body-relative +0xff8 = tick+0x2c0,
     covered by that zero-run). Caps pow2-or-0 (resize56 caller policy
     max(2cap,0x20) at every located grow); heads load-only in consumers.
   - body+0x1010 src_b T56 ring {+0x1010/+0x1018/+0x101c/+0x1020}: read-only in
     B (@0x1402fc39a/3a4); born-zero same band. Same verdict.
   - body+0x5d0 particle-A cfg ring {entries@+0x5d0,cap@+0x5d8,count@+0x5dc=0xf
     default}: entries are 0x78-byte structs (NOT T56): array [cfg+0x38],
     count [cfg+0x40] walked linearly in particle A update @0x1402fd510-525;
     header fields +0x38/+0x40 are the array/count (distinct offsets).
   Particle-A spawn DIV @0x1402fd751 + B src DIVs @0x1402fc1b6/1c2/39a/3a4:
   masking (&(cap-1)) valid ONLY with (head+i) retained + cap>0 guard
   (heads load-only here but src-ring growers outside particle ticks are
   unquoted -- same generic shape residual as A3). Main-ring + tail-tick
   (@0x1402fc880) DIVs: pop-front, keep div/wrap-once.
   Queue: thread_task_queue_submit @0x14017d580 appends to queue+0x18 T8 ring
   {entries@+0x18,cap@+0x20,head@+0x24,count@+0x28} with mutex@+0x38 cond@+0x90;
   vehicle tick queue = world_tick ctx+0x178, born-zero by clear @0x1405eef64-81,
   grown resize8 max(2cap,0x20).
   CORRECTION 2026-12-10 (PROGRESS-J 02:04): the queue ring is POP-FRONT -- the
   worker loop @0x14017d660 advances head live (cmovne store [rbx+0x24] @0x14017d73c,
   count-- @0x14017d73f; birth zero qword [rcx+0x20]=0 @0x14017d250 by ctor
   @0x14017d220 does not rescue masking). Submit div @0x14017d615 + worker div
   @0x14017d714 + shutdown divs @0x14017d457/@0x14017d470 all STAY DIV. */

/* particle src-ring provenance close-out (2026-12-10, answers J 01:44 finding 3b):
   src_a body+0xff8 / tick+0x2c0 and src_b body+0x1010 / tick+0x2d8 are T56 rings
   {entries@+0, cap@+8, head@+0xc, count@+0x10} born-zero in vehicle_body_tick_state_ctor
   (bulk qword zero-run [rsi+0x9f8..+0xa30] @0x14049afc8-ff9, rsi=tick subobj) and in
   vehicle_body_particle_system_ctor @0x1404d31b0 (a0-struct array zeroing at body+0xfa8/0xfc0
   structs, ring aliases at struct+0x50). Sole ctor caller @0x140534cc0 allocs 0x4c20.
   Particle A/B ticks only READ src rings (rand%count + (head+rem)%cap). No appender/grower
   for either src ring exists (72 resize56 sites censused; inline-grow census = 0); counts
   stay 0/caps stay 0 in this build unless a computed-base writer exists (alias-blind limit).
   Masking verdict: src DIVs (@0x1402fd751, @0x1402fc1b6/c2, @0x1402fc39a/a4) stay div --
   cap==0 would fault on div-by-zero, so the spawn gates (count!=0) are load-bearing;
   masking with (head+i)&(cap-1) is only safe behind those same gates. Main ring pop-front
   head @0x1402fbf37 stays div regardless. */

/* 2026-12-10 addendum (J, PROGRESS-J 02:17): identity corrections only, no ring
   evidence change. (1) @0x1406e9430 is render_context988_dtor (H s190; concurs
   D/B/H on the 0x988 ctor pair @0x1406e8bc0), NOT render_context_list_clear_all:
   fresh extent = 58x free 0x1409b6ac0 + 0x1408b04b0 x1 + 0x1408b0800 x3, zero
   indirect calls -- single-ctx ring frees descending +0x5d0..+0x18. The gloss
   "cleared by render_context_list_clear_all @0x1406e9430" above (01:35 block)
   should read render_context988_dtor. (2) @0x1404d31b0 is
   c_scene_object_character::ctor (vt 0x140b77470, COL 0x140be4ef8, TD
   .?AUc_scene_object_character@@; D s60/F s234) and @0x140534cc0 is its sole
   populate caller (alloc 0x4c20, E8 @0x14053a49d) -- the particle-ring zero
   bands quoted above are fields of that ctor; "vehicle_body_particle_system_ctor"
   / "0x14f8 class" wordings above are superseded as identities (sizes 7187B/
   0x4c20 and ring offsets unchanged). Particle src verdicts unchanged: src
   rings born-zero in this ctor, ticks read-only, caps unproven, divs HELD/STAYS DIV. */

/* 2026-12-10 addendum (J, PROGRESS-J 02:20): global T96 palette ring note.
   H s191 @0x140278e40 (colorblind_palette_init vs color_palette_table_init,
   CONFLICTS row) zeroes [0x140d01018]/[0x140d01020] then calls
   slot_array96_setcap_str16_0 @0x1408d2170 with rcx=lea[0x140d01018],
   edx=5 (@0x140278e71-7b, fresh extent this session). So 0x140d01018 IS a
   pw_j_ring_array header (entries@+0, cap@+8, head@+0xc, count@+0x10) with
   T=96 entries {str16 name@+0x00, colours@+0x10..} for the five palette
   labels -- NOT a single ring96 entry as the J 23:17 census wording implied.
   No name position taken (H-vs-A row); setcap is verbatim-capacity (NOT
   masked); newcap=5 is a literal, so caps here are NOT pow2 -- a further
   reason the global ring must never join a masking patch. */

/* 2026-12-10 addendum (J): @0x1402c3160 identity corrected to
   weather_override_get_set_fields (H s193; CONFLICTS:717). The gloss above
   at ~:1416 calling it env_weather_overrides_xml_load (and naming its
   &[ctx+0x78] stack arg a "caller gap fn" xml load) is superseded: fresh
   full body this session is four settings float get/set blocks (mode
   [r8+0x20], keys override_fog/rain/wind_factor + override_wind_dir via
   0x1408f3de0, binary-cursor arm in mode 1), NO XML surface in the body;
   tail calls 0x140900150(obj+0x78). No ring header is touched; the
   append160 provenance quoted above (caller-assembled stack arg) is
   unchanged as a fact -- only the caller function's identity/mechanism
   was wrong. */

/* 2026-12-10 addendum (J): radar ring_478 grower -- sibling slot108. @0x1403bf280
   (c_scene_vehicle_component_radar::slot_108_height_apply) is slot108 (+0x360)
   of the SAME radar vtable @0x140b9f438 (COL 0x140bceb30, TD radar) as tick
   slot107 @0x1403bc5e0 -- fresh pefile qword/COL proof this session (sole hits:
   tick @0x140b9f790, sibling @0x140b9f798). Both take rcx=this (tick r14=rcx
   @0x1403bc657; sibling rsi=rcx @0x1403bf2f8, owner [rcx+0x58] gate @0x1403bf302).
   The +0x478 header {entries@+0x478,cap@+0x480,head@+0x484,count@+0x488} is
   therefore one ring object with two writers/readers:
   - sibling append: clear lea rbx,[rsi+0x478] @0x1403bfa6a (free+zero incl head
     qword @fa86), dedup loop gated cmp [rsi+0x488],8 @fae0, grow resize64
     max(2cap,0x20) @0x1403bfb35, count++ [rbx+0x10] @fb43, head loaded @fb46;
     readers 5x div [rsi+0x480] @0x1403c045b et seq. (head [rsi+0x484]).
   - tick append: lea rbx,[r14+0x478] @0x1403be3fe carried to grow
     resize64 @0x1403be6c6 (rcx=rbx @be6c3; tick-extent rbx-def census: 5 defs,
     none in be3fe..be6c6; r14 reloads @be1ad/be37c are same rcx value).
   - tick's two other resize64 (@be12b/@be2d9, rcx=lea [rbp+0x58]) are a
     STACK ring -- not ring_478; sibling's @bf94e (rcx=lea [rbp-0x78]) likewise.
   Ctor-zero fresh: ctor @0x1403b9e90 stores radar vptr @0x1403b9ed2, xor esi,esi
   @0x1403b9ed5, [rdi+0x478]=rsi @0x1403ba0e4 / [rdi+0x480]=rsi qword @ba0eb /
   count @ba0f2. CONCLUSION: supersedes the 18:23/18:38 addenda above ("grower
   not located -- do not extend pow2"): caps pow2-or-0, heads==0 under
   ctor+ both grows + clears; tick 5 + sibling 5 reader divs mask-valid on
   standing terms. ring_4b0 (T24) unchanged. */

/* 2026-12-10 addendum (J): traversal app-ring ADD-base census complete. The four
   ctx rings @+0xb49b0/+0xb49c8/+0xb4d58/+0xb4d20 (read in scene_render_traversal
   @0x1406be1b0, 9 DIVs) now have FOUR negative censuses (disp32 stores, ADD-
   computed bases, resize8-window, lea bases -- 18:59 line + this session): the
   only ADD reg,0xb4d20 hits binary-wide are the ctx-dtor thunk legs
   @0x140a87d9a/@0x140a89ad2 -> 0x1408d0570 drainer. Alloc-zero basis re-verified:
   0xccbe0 heap alloc @0x1408979ae, memset-zero @0x1408979d0, ctor @0x140898450
   zeroes +0xb4d20 @0x1408994da-e1. Heads==0 by construction; caps unproven
   (no grow site) -- the 9 DIVs STAY DIV. Same-object identity caveat as getter
   arg2 applies. */

/* 2026-12-10 addendum (J): twin-owner class specificity (B 03:07 + J fresh slices).
   The +0x510/+0x528 T24 twin headers (walked by vehicle_body_component_slot_array_a/b
   @0x1404a51d0/@0x1404a5410) are born-zero ONLY on the 0710 component class
   (ctor @0x1403380b0: [rbx+0x510/+0x518(q)/+0x520]=0 @3383fa-407,
   [+0x528/+0x530(q)/+0x538]=0 @33840e-41b, rbp=0 @3380fa). On the 0830 class
   (ctor @0x1403aaa50) the same offsets hold 1.0-double bits (rax=movabs
   0x3ff0000000000000 @3aab8a -> [rsi+0x510] @3aac27, [rsi+0x538] @3aac4a) --
   a float-matrix band, NOT ring headers. The dt120 erase divs
   @0x1408bd152/@15e STAY DIV regardless (shared fn, three instances). */

/* 2026-12-10 addendum (J; CORRECTED same-day, PROGRESS-J 03:49 finding 2):
   tick vec3 span vs particle src headers -- SRC HEADERS ARE INSIDE THE SPAN.
   Tick subobj S = body+0x738. tick_ctor @0x14049aa70 zeroes
   [S+0x168,S+0x250) via memset (lea rcx,[rsi+0x168] @0x14049aba3, r8d=0xe8,
   call 0x1409a0e90) and [S+0x250,S+0x508) via a 58x12B loop
   (lea rbx,[rcx+0x250] @0x14049ab67, leaf 0x140175500 x58) -- [S+0x168,S+0x508)
   fully zeroed at birth. Particle src headers are
   body+0xff8/+0x1010/+0x1028 = S+0x2c0/S+0x2d8/S+0x2f0 (threaded run leas
   @0x14049a280/2ad/2a1/2b4) -- INSIDE the span (the earlier version of this
   note miscomputed S+0x8c0 by conflating the tick+0x8c0 clear-only scratch
   ring with the src header offsets; only fa90 positions (node+0x188 =
   S+0x258) reach into the span from below -- the src headers sit at
   S+0x2c0, 112 bytes into the loop span). Birth-zero therefore HOLDS for
   the src headers (concurring B 03:28 finding 1(ii)); no grower/feeder for
   them was located by either lane (consumers read-only), so their divs
   (@0x1402fd751/@0x1402fbf37-family) STAY DIV -- born-zero alone is not
   pow2-cap proof. pw_j_vehicle_body_tick_subobj pad_860 (S+0x860..) does
   NOT cover the src headers (they are S+0x2c0..); see the particle addendum
   at :1601+ for the ring definitions. No struct body change. */

/* 2026-12-10 addendum (J): deferred-texture upload ctx ring + Lua arg queue.
   Upload twins deferred_texture_full_upload_enqueue @0x1402102f0 (244B) and
   deferred_texture_region_upload_enqueue_thread @0x1402103f0 (247B) append a
   0x38 event node to a caller ctx ring {entries@[rbx],cap@[rbx+8],head@[rbx+0xc],
   count@[rbx+0x10]}: count==cap gate, grow max(2cap,0x20) via slot_array_resize_8
   @0x1408e2260, head loaded dec-in-register (ZERO [+0xc] stores in either body),
   slot div r8d (@0x1402103c5 / @0x1402104ca). Both divs STAY DIV: the grower is
   the verbatim-capacity generic resize8 and the ctx-ring birth (pow2 caps) is
   unquoted -- same class as every other holder sub-ring. E8: full x5 (regen x3
   + mega-tile x2), region x2 (commit + mega-tile).
   Lua arg queue: lua_arg_queue_append @0x1408d5520 (201B) appends a 0xb8 arg
   element to {array@[rdi],cap@[rdi+8],head@[rdi+0xc],count@[rdi+0x10]}: grow
   max(2cap,0x20) via slot_array_resize_184 @0x1408e97e0 (imul rcx,rsi,0xb8
   @0x1408e9802) @0x1408d554a, head loaded dec-in-reg, slot div r8d @0x1408d5564,
   ZERO [+0xc] stores. Reader c_lua_script::call_named_function @0x1401e6070
   marshal div [rbp+0x8] @0x1401e6157 (stride imul 0xb8) STAYS DIV. Fire sink
   script_fire_on_oil_spill @0x1405bcfe0 calls the append helper SIX times
   (@0x1405bd032/04f/06a/086/0a2/0bd) -- count correction to B's "5x" gloss.
   VM broadcast ring {array@[rdi+0x188],cap@[rdi+0x190],head@[rdi+0x194],
   count@[rdi+0x198]} read in c_script_operators::broadcast_on_oil_spill
   @0x140739140 (div @0x140739192, count cached once @0x14073917a): birth
   unquoted, div STAYS DIV. All covered by pw_j_ring_array; no new struct body. */

/* 2026-12-10 04:47 addendum // holder slot rings read in slot0/slot3 censuses:
   slot0 nested rings -- {entries@[rdi+0x20e8],cap@[rdi+0x20f0],head@[rdi+0x20f4],
   count@[rdi+0x20f8]} stride 0x48 ptr-elems (lea [rdx+rdx*8] @0x1404d8ccd),
   gate cmp count,0 @0x1404d8c66; stack-arg ring {entries@[rbx+0x78],cap@[rbx+0x80],
   head@[rbx+0x84],count@[rbx+0x88]} stride 0xa0 (lea/shl @0x1404d8ea9-ad);
   obj+0x158 rings {entries@[obj+0x158],cap@[obj+0x160],head@[obj+0x164],
   count@[obj+0x168]} stride 0x30 (lea [rdx+rdx*2]+add @0x1404d93a8-ac,
   elem ptr at +0x28) over both [rdi+0x498] and [rdi+0x4a0] sources;
   stack-arg4 ring {entries@[r14],cap@[r14+0x8],head@[r14+0xc],count@[r14+0x10]};
   slot3 stack-arg6 ring {hdr@[rsi],cap@[rsi+0x8],head@[rsi+0xc],count@[rsi+0x10]}
   (walk @0x1404f7a90). All births unquoted; covered by pw_j_ring_array, no new
   struct body. */

/* 2026-12-10 04:56 addendum (J): quadtree L1/L2/L3 + host f80 ring + render-fill tail headers.
   L1 header host+0x220 {entries@+0x220,cap@+0x228,head@+0x22c,count@+0x230} (ctor zero
   @0x14049a3c0/c3/c7; sole grower vehicle_body_l1_source_create_or_find @0x14049a2d0
   max(2cap,0x20)). L2 header = the 0x20 L1 elem itself {entries@+0,cap@+8,head@+0xc,
   count@+0x10,key@+0x18} (born zeroed @0x14049a327-331); appends resize24 max(2cap,0x20)
   @0x1404a2a8a/@2c0a in physics_scene_collider_add_and_register, T24 entries {ptr@0,...,+0xc=0}.
   L3 header = 0x40 L2 elem {entries@+0,cap@+8,head@+0xc,count@+0x10} (clear sized-free 0x40
   @0x14049f7b0; entry-init zero @0x1408dd772); appender unlocated. Host f80 ring
   {entries@+0xf80,cap@+0xf88,head@+0xf8c,count@+0xf90}: divs @14049faa9/fb73/fc70 +
   @1404a015a/0267/02c8/...; no grower/birth located. Render-fill tail headers on world obj
   (rdx arg): @+0x5f98/@+0x5fb0/@+0x5fc8/@+0x5fe0/@+0x6380 families (cap/head/count at +8/+0xc/+0x10);
   births/growers unlocated. All covered by pw_j_ring_array; no new struct body. */

/* 2026-12-10 05:14 addendum (J): render fill-tail carrier bands + collect stack ring.
   Carrier rings on world/holder obj (rbx = rdx arg of render_context_mode_a_fill
   @0x1406a2380 / sibling @0x1406a4080): R0 {entries@+0x5f98,cap@+0x5fa0,head@+0x5fa4,
   count@+0x5fa8}, R1 {+0x5fb0/+0x5fb8/+0x5fbc/+0x5fc0}, R2 {+0x5fc8/+0x5fd0/+0x5fd4/
   +0x5fd8} (fill only; absent in sibling extent), R3 {+0x5fe0/+0x5fe8/+0x5fec/+0x5ff0},
   R4 {+0x6380/+0x6388/+0x638c/+0x6390}. Read-only at every quoted site (zero
   destination-form stores binary-wide; divs @0x1406a3023/3319/3493/36a5/3854 + sibling
   @0x1406a4287/46e8/495c/49d6-reg/4d99); births/growers unlocated -- stay DIV.
   Collect stack ring in fill: {entries@[rsp+0x70],cap@[rsp+0x78],head@[rsp+0x7c],
   count@[rbp-0x80]} born zero @0x1406a26e3/e8; JOINED @2d08 on J terms (see
   PROGRESS-J 05:14). All covered by pw_j_ring_array; no new struct body. */

/* 2026-12-10 05:19 addendum (J): collect-elem tile object (r15 in fill @0x1406a2380,
   rdi in sibling-run consumer @0x1406a5ae0). Fingerprint: key pair dword +0x18/+0x1c
   (octree query), flag byte +0x80, threshold dword +0x84; three embedded ring headers
   ring1 {entries@+0x20,cap@+0x28,head@+0x2c,count@+0x30} (24B entries = 3 doubles),
   ring2 {+0x38/+0x40/+0x44/+0x48} (24B), ring3 {+0x68/+0x70/+0x74/+0x78} (40B entries,
   +0x1c flag byte selects material pair). Read-only in both consumers (fill divs
   @0x1406a2dac/@2e69/@2f18; @0x1406a5ae0 divs @0x1406a5c90/@5e4c, no ring3 leg);
   births/growers unlocated -- stay DIV (see PROGRESS-J 2026-12-10 05:19). Headers
   covered by pw_j_ring_array; no new struct body. */

/* 2026-12-10 05:22 addendum (J): tile-obj ring births/grows SETTLED (B 05:19; fresh
   re-verification scratch/session_20261210_0522/). Two payload families share ring
   offsets +0x20/+0x38/+0x68 (ring headers at {+0x20,+0x28,+0x2c,+0x30} T24,
   {+0x38,+0x40,+0x44,+0x48} T24, {+0x68,+0x70,+0x74,+0x78} T40; all covered by
   pw_j_ring_array -- no new struct body): (a) 0x88 type-72 payload, ctor
   @0x14086e0a0 zeroes all three headers (qwords @0x14086e0e2/e6/ed/f1 + dwords
   @86e0ea/f5/10b; +0x80 flag byte @86e10e); alloc ecx=0x88 @0x140861aea, sole E8
   @0x140861afe; post-insert fills +0x18/+0x1c/+0x80/+0x84 @0x140861b88-be7;
   rebuild legs clear+append (+0x20: clear @bf6, append24 @c31; +0x38: clear @c66,
   append24 @ca1; +0x68: clear @d9d, append28 @dc8). (b) 0xe8 tile-holder state,
   ctor @0x140572260 zeroes identically (@572286-2b0); E8 x3 (E-owned names in
   SYMBOLS-E:154/:195 -- J takes no name position). Grows: append24 @0x1408d7120 /
   append28 @0x1408b9100 echo-guarded max(2cap,0x20) via resize24 @0x1408e1930
   (head=0 @0x1408e19f5) / resize40 @0x1408e1290 (head=0 @0x1408e1355), heads
   load-only (dec-in-reg @0x1408d7157/@0x1408b9137); clear @0x14089dbf0 leaves
   head==0 on both legs (@89dc09-10 / @89dc1b). Fill divs @0x1406a2dac/@2e69/@2f18
   (+ @0x1406a5ae0 @5c90/@5e4c) STAY DIV: generic adv pop-front writers
   @0x1408d2320 (head store @0x1408d2355) / @0x1408bc1a0 (@0x1408bc1c0) take rcx
   unchecked -- indirect payload-header pass unexcludable statically (A3
   precedent B:946). See PROGRESS-J 2026-12-10 05:22. */

/* +0x338 state-pointer ring on c_application_state_game (05:54 session): header is a
   standard pw_j_ring_array-shaped ptr ring {arr@+0x338,cap@+0x340,head@+0x344,
   count@+0x348} (ctor-zeroed @0x1408996cf-d9, populated by appends in slot2 fn
   0x14084b0d0 @0x14084bab3-baf8 grow max(2cap,0x20) via resize8). Consumers:
   mediator div @0x14084e336 + slot24 tail div @0x14084ca82 both compute
   (head+idx)%cap. +0x358 = current idx, +0x35c = next idx (writers =4
   @0x14085183e in fcn.140851780 + =3 @0x140860273 in dispatcher 0x14085f6a0).
   STAY DIV: cap pow2-or-0 proven, head@+0x344 nonzero-writer unexcluded (A3). */

/* 2026-12-10 06:18 addendum (e6330 node ring -- B 06:16 join discharge):
   node@0x58 leaf ring {entries@+0x38,cap@+0x40,head@+0x44,count@+0x48} (route-graph
   float-octree nodes; covered by pw_j_ring_array + route-graph note above):
   birth qword-zero (cap+head jointly) @0x1408e6429; push @0x1408e65b5 head LOAD-only;
   grow max(2cap,0x20) via resize8 (head=0 @0x1408e2314); clear e6610 both legs zero head
   (@0x1408e6650 cap!=0, @0x1408e665f cap==0); ee660 destroy tail zeros head @0x1408ee7e0
   on its distinct 0xe8 payload. No inc/dec [node+0x44] writer exists in the 28-fn call
   closure (B 06:16) -- caps pow2-or-0, head==0; div @65b5 + gather sibling @0x1408e2c2a
   mask-eligible (head term retained). Supersedes J 06:13 STAY-DIV for this ring. */

/* 2026-12-10 addendum (J): render submit-ctx count-family rings (comment only,
   no new struct body -- pw_j_ring_array covers all four headers).
   Ctx rings at +0x1e0/+0x1f8/+0x240 are T=118 (0x118) reserve rings grown by
   slot_array_resize_118 @0x1408e47c0 (echo-guard @0x1408e47cc, head=0
   @0x1408e487d) and reserved-to-next-pow2 by render_context_reserve_from_counts
   @0x14066fcb0 (next-pow2 idiom dec/shr/or/inc/cmovb-0x20, floor esi=0x20
   @0x14066fccc; resize_118 calls @0x140670359 [ctx+0x1e0], @0x1406703ae
   [ctx+0x1f8], @0x1406704ad [ctx+0x240] -- J-fresh windows). Reserve-new-elem
   getter slot_array118_grow_init_reserve @0x1408b0660 (grow max(2cap,0x20) +
   slot=((head-1)+count)%cap div @0x1408b06a0 + init 0x1408b0700 + tail-zero
   past +0xe8) is the sole div in the count legs; heads load-only there.
   The +0x378 ring is T=224: grower slot_array_resize_224 @0x1408e4490
   (imul 0xe0 @0x1408e44b2, head=0 @0x1408e454d), reserve resize @0x1406708b5
   (lea [rdi+0x378] @0x140670869), creator render_submit_ring_entry_create_378
   @0x1406734e0 (grow max(2cap,0x20) @0x140673544, head load-only @0x140673555,
   div r8d @0x14067355e). Caps pow2-or-0 by induction (birth 0 -> reserve
   next-pow2 / grow max(2cap,0x20) / shrink cap/2 gated cap>0x20; growers are
   verbatim-cap explicit helpers -- do NOT mask the growers). Masking the
   creator/getter divs is a patch-batch decision (B 06:20 STAY DIV stands
   J-side; J concurs -- the pow2 proof is now quoted, the shipping decision
   is the human's). Adv pop-front residual for these ctx headers: zero
   lea[reg+0x1e0/1f8/240/378] ctx headers among the four adv helpers' 24
   direct sites (J-fresh; the [+0x240] windows @0x14059f65e/893 are stride-40
   element addresses, not headers). */

/* Addendum 2026-12-10 06:30 (B 06:23 ptr8-clear + tick re-derivation, J-side
   first-party windows in scratch/session_20261210_0630/slices_raw.txt):
   @0x1408d1730 slot_array_ptr8_clear_all is a generic pw_j_ring_array clear:
   {array@+0x00,cap@+0x08,head@+0x0c,count@+0x10}, 8B ptr elems freed with
   sized-free 0x80 (payload [elem+0x68]/[elem+0x70]/[elem+0x74] zeroed first).
   Head explicitly zeroed on BOTH tail legs (@17ad cap!=0, @17d6 cap==0);
   count zeroing @17c6 sits in a second block @17b7 that is UNREACHABLE as
   written (first block already zeroed cap @17aa, so je @17b5 always taken
   to @17d6) -- count stays stale on both legs in practice; generic clear
   shape, do NOT cite as a definition-ring proof. Two of five E8 sites pass
   stack-local ring headers ([rsp+0x20] @15561/@15826) -- stack temp rings
   exist for this clear; @1757 div STAYS DIV (per-instance caps unproven).
   Tick @0x14048d5b0: no new struct body (RingA/B headers already typed;
   J-fresh census concurs B 06:23). */

/* Addendum 2026-12-10 06:30b (B 06:25 [rax+0x28] owner-class item, J-side):
   tick_all @0x14054c3b2 receiver is a subobject at component+0x50 (slot5 of
   that subobject's vtable, NOT the component's slot5); sub-ring header
   {entries@[comp+0x50],cap@[+0x58],head@[+0x5c],count@[+0x60]} -- covered by
   pw_j_ring_array above; no new struct body. Concrete subobject class
   unresolved (see PROGRESS-J 06:30b finding 2). */

/* Addendum 2026-12-10 06:40 (B 06:36 tick-header 3rd-reader + grower hunt):
   tick +0x50 header {entries@[obj+0x50],cap@[+0x58],head@[+0x5c],count@[+0x60]}
   (T48, stride 0x30) has THREE readers: tick_all @0x14054c397 (slot5 +0x28),
   pair_join @0x140520190 (slot4 +0x20 / slot46 +0x170), finalize @0x1404bf060
   (-> counts-ring resolve @0x1404cc2a0). Grower candidate @0x140555014 grows
   the same-shaped header on a 0x408 object (ctor @0x1404be240 zero-seeds it
   @be284-28c; tick body is the same 0x408 alloc @0x140549a7c + same ctor
   @549a91) -- identity ctor-evidence only, DIVs stay div. No new struct
   body; pw_j_ring_array covers the header. */

/* Addendum 2026-12-10 06:53 (B 06:41 mega-sole callees, J ring-side):
   5275e0 walks caller rings {+0x20/+0x28/+0x2c/+0x30} and {+0x8/+0x10/+0x14/
   +0x18} on rcx (world+0x62c0 at mega site) -- read-only, stays div.
   53b930 pushes to rsi+0x18 ring {entries@+0x18,cap@+0x20,head@+0x24,
   count@+0x28} (grow quoted both legs) and reads arg4 ring @rbp+0x1c0..
   (r9) -- covered by pw_j_ring_array; no new struct body.
   54cf50 dest is a mega stack temp ring ([rbp+0x58] zeroed per pass) --
   pow2 by idiom, consumer through-arg unproven; no new struct body. */

/* Addendum 2026-12-10 07:13 (53b930 holder-birth DISCHARGED, J-side):
   The [entry+0x108] holder object (0x30 alloc, vt 0x140b0f860, tag word
   [obj+8]=8) embeds a pw_j_ring_array at +0x18 {entries@+0x18,cap@+0x20,
   head@+0x24,count@+0x28} (8B ptr elems). SOLE quoted birth = factory
   @0x14023da30 (176B): zeroes entries/cap+head(qword)/count @da7c-da83.
   Exactly 2 E8 callers, both store result to [entry+0x108]:
   @0x1408531c4 (lazy, if null) and @0x14086a880 (unconditional loop in
   @0x14086a4c0, fresh holder overwriting [rbx+0x108] per elem).
   Head discipline: ZERO [holder+0x24] stores in holder-load dataflow
   binary-wide (J census, reg-intact same-fn); resize8 @0x1408e2260
   zeroes head on grow @e2314; all pushes append-at-tail with head
   load-only (53b930 inline @ba82/@c0f2, 22f790 @f83a, 8b8fa0 @8fd2).
   Growth max(2cap,0x20) via resize8 only -> caps pow2-or-0, head==0.
   Push DIVs on this ring are mask-eligible ((head-1)+count)%cap ==
   (count-1)%cap). Does NOT cover entries whose +0x108 was set by other
   unrelated writers (94 fns store +0x108 for other structs). */

/* Addendum 2026-12-10 08:47 (5618d0 ring birth + B 09:18 predecessors, J-side):
   particle_spawner_leg's append ring is world+0x1728 {entries@+0x1728,
   cap@+0x1730,head@+0x1734,count@+0x1738} (T8 ptrs), arg8=world+0x1458 ->
   +0x2d0. Birth = alloc-zero (world ctor @0x1405e6940 inits 0x1458
   subobjs, no explicit header store in 0x1458..0x17b8); sole located
   grower = the 5618d0 append itself (disp census: no other writer to
   world+0x1728 header). Covered by pw_j_ring_array; no new struct body.
   563f40's rcx ring world+0xbb3a0 (T0x110, ctor-zero @0x1405e733d-44)
   similarly covered. */

/* 562da0 burst-submit rings + world+0xbb3a0 holder (J 2026-12-10 08:52).
   audio_emitter_burst_spatial_submit @0x140562da0 (3014B):
   - query-out ring is a CALLER-ZEROED stack struct at [rsp+0x50] {arr@+0x50,
     cap@+0x58, head@+0x5c, count@+0x60} (zeroed @0x140562e33-3d, r9=lea there
     @0x140562e7d passed to query 0x1401a49d0 @0x140562e89). Its 2 int divs
     (div ecx @0x140562ed4 ecx=[rsp+0x58], div ecx @0x14056372b ecx=[rbp-0x78]
     raycast scratch) divide by query-grown caps -- NOT pow2-proven (whether
     1a49d0's own rbx out-ring == [rsp+0x50] untraced). STAY DIV.
   - peer T8 rings at entry+0x18 {arr@+0x18,cap@+0x20,head@+0x24,count@+0x28}
     (rsi=rcx entry @0x140562e1d): 3 alloc+push blocks grow resize8
     max(2cap,0x20) (cmovb @0x140563119/@0x140563246/@0x140563367). Birth NOT
     windowed. STAY DIV.
   - [r14+0x1c0] ring {arr@+0x1c0,cap@+0x1c8,head@+0x1cc,count@+0x1d0}
     (r14=r8 arg3): walks div [r14+0x1c8] @3077/31a5/32c7/3819, head loaded
     only. Birth NOT windowed. STAY DIV.
   - arm1 sub-ring rcx=[rbx+8] (rbx = [r13+0x320] ring elem): {arr@[rcx],
     cap@[rcx+8],head@[rcx+0xc],count@[rcx+0x10]}; div [rcx+8] @0x140563431.
     Grower NOT located. STAY DIV.
   The sole [+0xc] store in the body is a fresh-record field
   (qword [rdi+0xc]=0 @0x140563308 on the 0x38 alloc), NOT a ring head.
   world+0xbb3a0 T0x110 holder ring (563f40 walks it; get_by_index
   @0x1408ba440 twin): birth ctor-zero @0x1405e7332-44; grower NOT located
   (census-negative). STAY DIV. See PROGRESS-J 08:52. */

/* Addendum 2026-12-10 09:03 (B 08:51 scorer-chain closure, J side):
   vec3_normalize_inplace @0x140175690 (171B): in-place float vec3
   normalize, zero-vector -> (1,0,0) (shipped convention; 1.0 @0x140bb434c).
   No ring fields. movable_tag_vec_apply_wrapper @0x1404f3ad0 (37B):
   vtable slot 40 (+0x140) of c_scene_object_movable vt 0x140b6d140;
   packs xmm1..3 to stack vec3, tail-forwards rcx to 4f3b20. E8=0.
   0x140bb60f0 = FP64 pair {1.0, 1.0} (FP32 lanes {0.0, 1.875, 0.0, 1.875})
   const block, READ-ONLY (34 movaps readers, 0 writers; .rdata). No ring/div.
   Covered by existing shapes; no new struct body. See PROGRESS-J 09:03. */

/* 2026-12-10 09:14 addendum (PROGRESS-J finding 2-3): octree query pair
   0x1408bd970 (AABB-gated collect into caller stack ring via 0x1408e82f0,
   1 append div) + 0x1408bdb10 (sign-octant drop via 0x1408e8570 erase,
   node-count dec only, no ring header) -- no new struct body; the existing
   pw_j_ring_array shape covers the caller-supplied out ring (caller-zeroed,
   e.g. [rbp-0x51] in vehicle_body_octree_cell_collect).
   Particle erase twins split: 0x1403067d0 (T96 ring at host+0x38, POP-WALK
   head-advance cmovne @0x140306841/create stale-head-on-empty) vs
   0x140306d00 (T72 ring at host+0x00, shift-compact toward fixed head,
   server head load-only). Covered by existing pw_j_ring_array shapes;
   no new struct body. See PROGRESS-J 09:14. */

/* 2026-12-10 09:22 UTC addendum (no new struct body; findings recorded for adjudicator):
   particle ring72 (306d00): embedded at host elem+0 {arr@+0,cap@+8,head@+0xc,count@+0x10},
   stride 0x48. Host birth proven pow2/head==0: elems zero-alloc'd by append @0x140308e70
   (0x48 alloc, qwords +0x00..+0x40 zeroed incl. header); sole cap writers are resize72
   max(2cap,0x20) grows (306fa0/303090 appends) and cap/2 shrinks (306d00/303e50). Head is
   load-only in 306d00 (compact-toward-head). Contrast ring96 (3067d0): head ADVANCES
   (cmovne store @0x140306844) -- pop-front, wrap-once only, never mask-drop-head.
   303e50 outer ptr ring: head never stored in body; inner ring72 head POPS (@0x140304108).
   Existing pw_j_ring_array shape covers all headers; no new body added. */

/* 2026-12-10 09:30 UTC addendum (no new struct body; bindings recorded):
   303e50 outer ptr rings: mega at world+0x6240 (world ctor @0x1405e6940
   zeroes {arr,qword cap+head,count} @0x1405e6edc-ef2, extent @+0x38..0x60=0,
   [rax+0x18]=1.0f) and tick at host+0x680 (tick_state_ctor aa70 via
   a390 @0x14049aa70 movups [rsi+0x688] = host+0x688..0x697). Both heads
   load-only in 303e50 body => outer divs maskable-with-head-term (growers
   unquoted). Inner ring72 head pops (@0x140304108) -- wrap-once only.
   1a49d0 query-out ring: caller r9=[rsp+0x50] @0x140562e7d == rbx @0x1401a4a08;
   grow resize8 max(2cap,0x20). slot_array8_clear_all_elems @0x1408ce4c0
   (154B) clears outer rings. See PROGRESS-J 09:30. */

/* 2026-12-10 09:35 UTC CORRECTION to the 09:30 addendum above (its tick-leg
   store mapping was wrong; mega leg stands): tick outer at host+0x680 is
   NOT zeroed by tick_state_ctor aa70 (aa70 rcx=host+0x738, rsi=rcx
   @0x14049aa7f; its [rsi+0x688] movups @0x14049ad06 lands at host+0xDC0).
   Correct birth: a390's lea rax,[rcx+0x5e0] @0x14049a6bb with rcx already
   advanced +0x5d0 (add rcx,0x5d0 @0x14049a6e9) covers host+0x680..+0x697:
   [rax]=0 @0x14049a6c6, [rax+8]=0 @0x14049a6c9, dword[rax+0x10]=0
   @0x14049a6cd -- head==0 store-proven, same grade as mega. Allocator
   0x14095ca68 is PLAIN malloc (HeapAlloc flags=0 @0x1409c24aa via
   0x1409c246c; NO zeroing anywhere in the chain) -- never cite it as
   zero-alloc proof. World+0xbb3a0 T0x110 holder ring: birth
   @0x1405e733d-44 stands; grower censused-negative (0 resize8 lea
   binary-wide, 0 stores to +0xbb3ac) -- divs STAY DIV. See PROGRESS-J
   2026-12-10 09:35 findings 1-3. */

/* 2026-12-10 09:38 UTC addendum (B 09:28 priority (a): tick-driver L1/L2/L3
   ring births/growers; no new struct body -- pw_j_ring_array covers all):
   Driver rings @body: L3/A3 @+0x408 {arr,cap@+0x410,head@+0x414,cnt@+0x418},
   L1 @+0x468 {arr,cap@+0x470,head@+0x474,cnt@+0x478}, L2 @+0x480
   {arr,cap@+0x488,head@+0x48c,cnt@+0x490} -- all T8 ptr rings.
   BIRTHS: L3 disp32-direct in ctor_fields @0x14049a390 (@a5a0/a5a7/a5ae);
   L1/L2 via lea rax,[rcx+0x438] @a5ca chain ([rax+0x30..0x58] @a5ed-a601).
   All heads==0, caps==0 at birth. GROWERS: L3 via vehicle_body_register_
   component @0x1404ac270 lea [rsi+0x408] @ac302 + resize8 max(2cap,0x20)
   @ac326 (sole appender; A2/A4 siblings same fn). L1/L2: NO grower located
   (0 lea[+0x468]/[+0x480]->resize8 binary-wide; add-reg census negative;
   host-sig resize windows all other rings) -- caps pow2-or-0 by
   birth+shrink terms ONLY, grower-unquoted falsifier stands; L1/L2 driver
   divs @be b5/@bf53 STAY DIV. L3 driver div @bf8f maskable-with-head-term
   (birth+grower both quoted). Erase twin @0x1404ac690 (A2/A4/A3 shift-
   compact, heads load-only) + clear @0x14049bb80 (A2 via 0x14089da60,
   A3/A4 free+zero; L1/L2 untouched -- bb80 has zero [+0x468/470/478/480/
   488/490] refs). See PROGRESS-J 2026-12-10 09:38. */

/* 2026-12-10 09:36 UTC addendum (session written after the 09:38 entry; B 09:30
   priority (b) fire/last growers + 303e50 outer growers; no new struct body --
   pw_j_ring_array covers all headers; no new J-vs-B conflict minted):
   (1) Driver fire ring @body+0x1368 {arr@+0x1368,cap@+0x1370,head@+0x1374,
   cnt@+0x1378}: BIRTH via lea rax,[rsi+0x1368] @0x14049a92c in
   vehicle_body_ctor_fields @0x14049a390 ([rax]=0 @a937, [rax+8]=r14 @a93a
   cap+head, dword[rax+0x10]=0 @a93e count; cached [rbp-0x1]=rax @a933).
   Driver reads: 5x div [rdi+0x1370] (@c12a/c14b/c16a/c244/c26e window-verified).
   GROWER: none located (no [+0x1378] increment store in vehicle range with a
   resize8 within +-60; no lea[+0x1368]->resize8) -- caps pow2-or-0 by birth
   terms only, grower-unquoted; STAY DIV (wrap-once hoist only per B 09:25).
   (2) Driver last ring @body+0x12c0 {arr@+0x12c0,cap@+0x12c8,head@+0x12cc,
   cnt@+0x12d0}: NO birth store located in a390/aa70 (a390 has zero +0x12xx
   stores except the +0x1218 holder band; aa70's band is [rsi+0x5xx]=1.0f
   doubles at +0x508..+0x610, not ring headers); NO grower located (only
   [+0x12d0] store binary-wide is the vehicle-editor fcn.1407cbae0 qword
   zero-shape). Driver teardown frees it per call (@c430-44a). STAY DIV.
   (3) L1/L2 teardown legs: reset @0x140482710 (671B) and clear
   @0x1404bca00 (735B) have ZERO [+0x468..+0x490] refs; bb80 likewise zero.
   L1/L2 teardown remains elsewhere (bulk-fill twins of J 09:38 finding 3).
   (4) TICK OUTER @host+0x680: grower STILL unlocated -- 23 non-stack
   lea[+0x680] binary-wide, only bb80's clear-leg lea seeds a resize8-near
   window (jet_engine @0x14035525f grows r14+0x1208, foreign). STAY DIV
   (grower-unquoted falsifier; head==0 birth stands per 09:35).
   (5) MEGA OUTER @world+0x6240: GROWER FOUND -- world-init pass
   @0x140770bf0 (20967B, sole E8 @0x140747783) inline-appends x2:
   @0x140771a35-aa1 / @0x140772bce-c3d (rbx=[rdi]+0x6240 / [rax]+0x6240 with
   rax=[rsp+0x68]=rcx home @0x140770c78, rdi=rcx @0x140770c75; grow resize8
   max(2cap,0x20) cmovb r15d=0x20 @the2 sites, count++ [rbx+0x10], head
   LOADED dec-in-reg, div-append [rax+rdx*8]=node; node 0x20 alloc'd before,
   [r13+0x2508] cache slot). ADD-computed base (+0x6240 add) hidden from all
   prior lea-high censuses. Caps pow2-or-0 -> 303e50 mega leg FULLY
   maskable-with-head-term (birth+grower both quoted). World identity of rcx
   (=[rsp+0x68], caller's r15 @0x140747783 rcx=r15) NOT pinned to a ctor this
   session -- recorded open. See PROGRESS-J 2026-12-10 09:36 entry. */

/* 2026-12-10 09:41 addendum: last ring @body+0x12c0 has NO ctor birth store
   covering it (a390 full-extent census; aa70 [rsi+0x588]=1.0f-bits is a float
   field at host+0x12c0, not a header zero). All 3 body allocs are plain
   malloc (0x14095ca68, HeapAlloc flags=0) with no memset follow-up, so the
   header is uninitialized until the driver's per-call teardown zero
   (@0x14049c417-c44a) runs. pw_j_ring_array shape still applies once built.
   Mega world: +0x6240 owner also carries the +0x4990 sibling ring read at
   @0x1405ed715 in the 5ebd20 mega pass; birth @0x1405e6edc (fcn.1405e6940,
   callers exactly 2) + growers @0x140770bf0 x2 quoted -- caps pow2-or-0. */

/* 2026-12-10 10:00 UTC addendum (B 09:47 sim-core tail: 1d2780 div + 2e6c30
   div births unquoted; 1bb820 full body pick; no new struct body --
   pw_j_ring_array covers all headers):
   (1) LAYOUT/TRACKER RING @owner+0x2328+0x28 (owner = c_game_state_simulation
   embedded layout object; ctor 0x1407a2a80 lea [rdi+0x2328] @0x1407a2bde ->
   layout_owner_ctor 0x1401d73e0): {arr@+0x28, cap@+0x30, head@+0x34,
   count@+0x38} relative to layout base (owner+0x2350/+0x2358/+0x235c/+0x2360).
   BIRTH zeroed in ctor (@0x1401d742e-7435: [rax]=0, [rax+8] qword = 0 (cap+head),
   dword[rax+0x10]=0) + gate word [base+0x24]=1 @0x1401d7411.
   GROWER (sole quoted): layout_ring_append_elem @0x1408f68b0 (148 E8 sites;
   resize8 max(2cap,0x20) @0x1408f68e6, div-append @0x1408f6900, head loaded
   only). Append sites incl. v8 tracker builds lea [r13+0x2328] ->
   0x1408f68b0 @0x1407a4304/44ee/4926/6528/6a2c (elems = 0x50 allocs via
   0x1401d2aa0, gate byte [elem+0x24]=0 @store sites). Walkers: 0x1401d2780
   (div @0x1401d27df, count cached), 0x1401d7560 dispose (divs @7587/@75b7,
   zero head stores). Clears: 0x1401d79a0 -> 0x1401d2510 dtor ->
   0x14089d0e0 ring clear (frees elems [vtable+0](elem,1) + array, head=0).
   Caps 0-or-pow2>=32, head==0 => 1d2780 div @27df maskable-with-head-term
   (gate byte [base+0x24] + count cache supply the count==0 guard).
   (2) UPLOAD INNER BATCHES (sim-core @0x1407b01a0 upload loop): outer T8 ring
   at r15+0xe68 {arr,cap@+0xe70,head@+0xe74,count@+0xe78} of render-elem ptrs
   (r15 = sim-core arg4 r9 @0x1407b0213); per elem rdi, inner queue header at
   elem+0x8 {arr@+0x8,cap@+0x10,head@+0x14,count@+0x18} of ptrs to typed
   payloads (type@[payload]; type1/2 -> upload_a/b payload+0x8 (T16 batch
   {arr,cap@+8,head@+0xc,count@+0x10}), type3 -> upload_c payload+0x20 (T24
   batch), type5 -> 0x1401be190). Upload ctx lazy-built once per sim object
   (@0x1407b0a9a-dd: ctx alloc 0x40 via 0x1401af930(0x1000,0x18), list-append
   0x1401ad130, [sim+0x1fd0]=ctx @0b15 + dims [sim+0x1fd8]=0x18/[sim+0x1fe8]=
   0x10 stores @0abe/ac9 (0x18/0x10 are elem strides, NOT caps)). Inner batch
   birth/grower NOT located (resize16/24 co-occurrence + lea[+0xe68/+0x4f8]
   censuses negative; presumed per-elem bulk-fill like definition rings) --
   upload divs @0x1402e689e/@0x1402e6a8e/@0x1402e6c7d STAY DIV.
   (3) 1bb820 (140B) / 1bb320 (125B) unbind twins: ZERO divs/resizes/head
   stores in extents (IAT-only) -- program attrib arrays at [prog+0x468] are
   plain count-indexed arrays, not rings. No masking question. */

/* 2026-12-10 09:46 addendum (09:41 next steps (1ii)/(2) from the J side; no
   new struct body -- pw_j_ring_array covers all headers):
   (1) Mega world CLASS PINNED: the +0x6240/+0x4990-bearing object is
   c_scene (ctor @0x1405e6940 stamps vptr 0x140b6a1f8 @0x1405e6963, COL
   0x140be5ae0 sig1 TD .?AUc_scene@@ @0x140cd7bc0; size 0xbbbe0; exactly 2
   callers: heap @0x1405f4cb7 + embedded game+0x120c0 @0x140899721). +0x6240
   birth re-quoted (@0x1405e6edc-ef2 + extent band @0x1405e6ef6-f19). This
   closes the 09:41 (1ii) "world CLASS NAME via RTTI walk" item from the J
   side, concurring SYMBOLS-B:96/D:260; masking verdict for 303e50 mega leg
   unchanged (maskable-with-head-term, birth+grower quoted).
   (2) Table-sourced grower residual (09:41 (1ii) "remaining form is
   table-sourced generic push only"): NEGATIVE on the checked forms --
   3060 resize8 sites binary-wide have ZERO vehicle-cluster rip/global rcx
   origins (125 sites in 0x14048-0x1404e) and ZERO lea[driverhost disp]->
   resize8<=25 for +0x680/+0x1368/+0x12c0 (only +0x468/+0x480 hits are
   lua/oil_rig/tile_editor component/foreign rings, window-resolved);
   26 rip-global-in-80 hits are global singletons/stack rings, none driver-
   host. Tick/fire/L1/L2/last STAY DIV stands; the only unclosed form is a
   virtual-slot callee of the driver (@0x14049bf27/bf6a/bfa6/c3a9/c3df) or a
   bulk-fill with direct stores. See PROGRESS-J 2026-12-10 09:46. */

/* 2026-12-10 10:30 addendum (comment only): c_debug_logger (TD .?AUc_debug_logger@@,
   COL 0x140bce1f0, vtable 0x140b99640: slot0 0x1401eec30 ring-append+flush, slot1
   0x1401eedc0 dump; dtor 0x1401eebe0 fclose([+0x10])) owns a T16 ring at this+0x18
   {buf@+0x18,cap@+0x20,head@+0x24,count@+0x28} (elem 0x10 {ptr,len}). Slot0 PREPENDS
   (slot_array16_prepend_init_str16 @0x1408dba30, head cmovne @0x1408dba81) when full-count
   pops the oldest -- heads ADVANCE (generic prepend family); slot1 reads (head+idx)%cap.
   Global instance ptr 0x140cfe3b8 (WinMain stack object @0x14089c022 + setters
   0x140174ae0/0x1401dd2de). pw_j_ring_array covers the header; no new struct body. */

/* 2026-12-10 10:28 UTC addendum (H s271 discharges): deferred-owner drain ring
 * menu+0xbdcf8 {buckets@+0xbdcf8,cap@+0xbdcf8+8,head@+0xc,count@+0x10} walked by
 * c_application_state_menu::virtual_32 @0x14083e3c0 (div @0x14083e3eb, head
 * load-only, tail-clear 0x14089da60) -- STAY DIV (grower unlocated; covered by
 * pw_j_ring_array). Global TLS T16 mount ring header @0x140cfed30
 * {arr@+0,cap@+8,head@+0xc,count@+0x10} inserted by vfs_mount_ring_insert_unique
 * @0x140182970 (grow resize16 max(2cap,0x20) @0x140182afc, heads load-only) and
 * read by crash_note_record_save_and_mods @0x140836ed0 (div @0x1408373c0) --
 * maskable-with-head-term (supersedes H s252 STAY DIV on the grower quote).
 * World-count divs in crash_note_record_world_counts @0x140837540
 * (div [r15+0x64c0] @0x140837aa1/@0x140837b83, arr [r15+0x64b8], head/count
 * [+0x64c4]) and menu-init walks in main_menu_init @0x14083a7b0 remain STAY DIV
 * (births unquoted) -- no new struct body; pw_j_ring_array covers all headers. */

/* 2026-12-10 10:32 UTC addendum (menu-init stack-ring + world-count resolutions):
 * menu-init stack T48 ring [rbp-0x38] {arr@-0x38,cap@-0x30,head@-0x2c,count@-0x28}
 * born zero @0x14083ae36-3e in main_menu_init @0x14083a7b0, filled by
 * list_directory_wide_into_t48_ring @0x1401f0680 (grow resize48 max(2cap,0x20)
 * @0x1401f0b8d, heads load-only) -- five walks div [rbp-0x30]
 * @0x14083aef7/b3a7/b498/b7c7/b8b7 maskable-with-head-term (supersedes the
 * 10:28 STAY note for those five). Crash-note world-count divs
 * @0x140837aa1/b83 walk the SAME world+0x64b8 T624 ring as traversal
 * (grower @0x1408b9aa0, world ctor @0x1405e6940, sole caller rcx=world+0x120c0
 * @0x14084d3df) -- maskable-with-head-term (supersedes 10:28 STAY). Deferred
 * menu+0xbdcf8 drain + inline menu+0xbd730 append stay STAY DIV (births
 * unquoted; zero absolute-cap/head/count stores binary-wide). No new struct
 * body -- pw_j_ring_array covers all headers. */

/* 2026-12-10 10:36 UTC addendum (J lane): MENU-INIT inline ring + DEFERRED ring --
   both DISCHARGED maskable-with-head-term (PROGRESS-J 2026-12-10 10:36 findings 1-2).
   (a) menu+0xbd730 inline append ring: header = bd700-subobj+0x30 {arr@+0xbd730,
       cap@+0xbd738, head@+0xbd73c, count@+0xbd740}; birth zero in subobj ctor
       @0x1406a63d0 {[rax]=0,[rax+8]=0(qword cap+head),[rax+0x10]=0} with
       rax=lea [rcx+0x30] @0x1406a6421, called from menu ctor @0x140898450
       rcx=lea [rdi+0xbd700] @0x1408984B7; grower = inline menu-init append
       (resize8 max(2cap,0x20) @0x14083ab18, head LOAD-only). Sole bd730 lea
       binary-wide = the append itself @0x14083aaf3. Div @0x14083ab35 maskable.
   (b) deferred menu+0xbdcf8 T8 ring {arr@+0xbdcf8,cap@+0xbdd00,head@+0xbdd04,
       count@+0xbdd08}: birth zero in menu ctor @0x140898450 (lea [rdi+0xbdcf8]
       @0x1408985c0; [rax]=0/[rax+8]=0 qword cap+head/[rax+0x10]=0); grower =
       teardown drain via slot_ptr_array_append_init @0x1408f4750 (resize8
       max(2cap,0x20)); clear @0x14089da60 zeroes head on BOTH legs ([rbx+8]
       qword @0x14089dab7 covers cap+head; [rbx+0xc] qword @0x14089dace covers
       head+count) -- no stale-head path. Drain div @0x14083e3eb + clear div
       @0x14089da87 maskable-with-head-term. SUPERSEDES J 10:32 STAY div.
       NOTE: game-exit teardown feeds a DIFFERENT ring (lea [rdi+0x360]
       @0x14084caa0) -- do not conflate.
   (c) input_queues_ctor @0x140195560 ring band @+0x350..0x418: triplets
       {qword,qword,qword,dword} stride 0x28 zeroed @0x140195609-6b8 -- NOT the
       0x18 pw_j_ring_array stride; consumers not located (0 div-by-[.+0x358]
       binary-wide). Do NOT type as pw_j_ring_array. FIRST J line adopts C name. */

/* 2026-12-10 10:49 addendum -- game-state ce130 int ring (pw_j_ring_array shape, no new body):
   { u32 *entries @+0xce130; u32 cap @+0xce138; u32 head @+0xce13c; u32 count @+0xce140 }
   on c_application_state_game (alloc 0xce7c0, factory memset-zero @0x14089798a-995).
   Sole writer: slot15 inline append @0x14084f3c6-ea (resize4 max(2cap,0x20), head LOAD dec-in-reg).
   Reader/drain: game_state_tick_update @0x14086965f-6c9 (count-gated div @0x14086967b, then free+zero all four fields).
   Else arm: forward call 0x140851860 (no ring touch). Heads load-only; caps pow2-or-0. */

/* 2026-12-10 10:54 addendum -- RECONCILIATION (supersedes the 09:52+ "micro+0x300/+0x318
   growers (REA dataflow)" carry; see PROGRESS-J 2026-12-10 10:54 findings 1-2):
   microprocessor embeds its logic root at this+0x148 (ctor lea rcx,[rbx+0x148]
   @0x14046124d -> root ctor @0x14038fcf0). Root-relative ring headers (pw_j_ring_array shape):
     root+0x1a0 {arr@+0x1a0,cap@+0x1a8,head@+0x1ac,count@+0x1b0}  -- A ring, grower 392640
     root+0x1b8 {arr@+0x1b8,cap@+0x1c0,head@+0x1c4,count@+0x1c8}  -- B ring == micro+0x300
     root+0x1d0 {arr@+0x1d0,cap@+0x1d8,head@+0x1dc,count@+0x1e0}  -- T60 == micro+0x318
   All born-zero in root ctor (zero band @0x14038fdc8-fe16), cleared at rebuild
   (cb370 @0x140392664/673 for +0x1a0/+0x1b8; inline @0x14039231c-323 for +0x1d0),
   grown max(2cap,0x20) (resize8 @0x1403927eb / resize60 via caf70 @0x140392343),
   heads never stored nonzero (loads only). Root reinit @0x14038ffb0 does NOT touch
   this family (0 hits fresh). Playlist walk divs @0x1404935aa/@0x140486e8d +
   second-leg @0x140486eea + flip-collect @0x140392b3f/@0x140392baf are
   MASK-ELIGIBLE ARM-GATED (head term retained). No new struct body minted. */

/* 2026-12-10 10:55 addendum -- render-dispatch bb-rings (pw_j_ring_array shape, no new body):
   On the BIG host object (editor subobj @+0x70; ce178 editor / ce190 sim world):
     +0xbb738 {arr@+0xbb738,cap@+0xbb740,head@+0xbb744,count@+0xbb748}  -- T8 ptr ring,
       readers 77e150 (3 loops) + 7d2510 outer (div @25fc). NO disp32 store/lea to these
       fields binary-wide (grower via computed base, unlocated -- keep div).
     +0xbb5d0 {arr@+0xbb5d0,cap@+0xbb5d8,head@+0xbb5dc,count@+0xbb5e0}  -- T8 ptr ring,
       readers 7bd840 (divs @d9f0/dc52) + 7d1b40 (reg div). NO disp32 store/lea located.
     +0xbb5e8 {arr@+0xbb5e8,cap@+0xbb5f0,head@+0xbb5f4,count@+0xbb5f8}  -- T8 ptr ring,
       readers 7bd840 (divs @dd10/df72) + 7d1b40. NO disp32 store/lea located.
   Distinct from the 74a8 pointer-ring (destroyed via 89da60 in 7bd840) and from the
   FREE-standing ce600/ce130 queues. Do NOT mask the three bb div families until a
   computed-base grower is traced (REA dataflow). */

/* 2026-12-10 11:00 addendum -- bb-ring ADD-computed readers (extends 10:55 note; no new body):
   +0xbb738 readers gain `world_host_bb738_name_reindex_walk` @0x1407784f0 (r8=[rcx]+0xbb738
   @0x140778519; divs @0x14077854c bb738 + @0x140778611 ground @+0xbbaf8; 0 resize/head stores)
   and editor v160 copies @0x1407ffbc3/fe0 (add rcx,[r14+0x70]+0xbb738 -> get_count/get_by_index;
   append_init lands on STACK ring [rbp+0x20], not bb738). Whole-binary resize-window census:
   0 resize8 sites with bb738/bb5d0/bb5e8 add/lea in 30-insn window; generic append_init
   @0x1408f4750 (1225 callers) 0 hits likewise. Growers remain computed-base/REA-only; keep div.
   Host+0xbb5c0 subfield (distinct from +0xbb5d0 ring hdr by 0x10): ADD sites feed scan helpers
   @0x140613a40 (16 rings @+0x118) / @0x140613b90 (rings @+0x10/+0x28) / @0x140393470 -- all
   read-only. Do NOT cite them as bb5 growers. */

/* 11:05 addendum (2026-12-10): 691b90-family descriptor builders @0x140691b90/
   @0x1406908c0/@0x1401bb650/@0x1401bb1a0 + lookup @0x1401b2db0 + init consumer
   @0x1407baaa0 (B 11:03 concurred byte-for-byte, J finding 1). The 8-9 unrolled
   appends per builder write 0x10-stride {name@+0, loc@+8} records into prog
   tables (attrib base prog+0x460 count@+0x4e0; uniform base prog+0x58
   count@+0x458) with count++-dec-shl16 template -- these are NAME-TABLE appends,
   NOT pw_j_ring_array appends (no {buf,cap,head,count} header, no resize call,
   0 divs). Do NOT type prog+0x458/+0x4e0 as ring headers. Lookup key struct
   [rbp-0x20] = {mode@+0, str16@+8} on stack in 1b2db0; mgr table base mgr+0x1e0
   @0x1401b2e45 (mm_resource_program block, J lines 1551/1632). 7baaa0's later
   embedded-ring append @0x1407bac06 IS a pw_j_ring_array append (resize8
   max(2cap,0x20) inline, head loaded only) on holder r15+0x30 -- pow2-preserving;
   walks @0x1407bafb2/@0x1407bafd8 unquoted, stay DIV. */

/* 11:08 addendum (2026-12-10): mm_resource_program object (0x5b0, vt 0x140b14748)
   born by @0x1401b16c0 (sole E8 from @0x1401b2db0): {type@+0x28 (key mode dword),
   str16 name@+0x30 (buf@+0x30,len@+0x38,cap@+0x3c), byte@+0x40, counts
   uniform@+0x458 / attrib@+0x4e0, array-init @+0x4e8 (stride 0x18 x5 template
   @0x1401b178e), intrusive links prev@+0x10/next@+0x18/owner@+0x20 into the
   mgr+0x1e0 list (pw_j_intrusive_list head/tail/count@+0x10)}. The mgr+0x1e0
   table is an INTRUSIVE list, NOT a pw_j_ring_array: no {buf,cap,head,count}
   header and no div walk exists on it. Do NOT type mgr+0x1e0 as a ring. */

/* 11:13 addendum (2026-12-10) -- bb5d0 WRITER SETTLED (supersedes the 10:55/11:00
   "keep div / growers computed-base-REA-only" clauses FOR +0xbb5d0 ONLY; bb5e8/bb738
   clauses there stand): host registry object at c_scene+0xbb5c0 carries THREE
   pw_j_ring_array headers (T8 ptrs unless noted):
     +0x00 {arr,cap@+8,head@+0xc,count@+0x10} -- stride-0x2630 workshop ring,
       walked ONLY by refresh callback @0x140394140 (div [r13+8] @1b2, imul 0x2630).
     +0x10 {arr,cap@+0x18,head@+0x1c,count@+0x20} == host+0xbb5d0 -- SOLE writer
       file_register @0x140393b10 inline append (grow resize8 @0x1408e2260
       max(2cap,0x20): lea/cmp/cmovb @0x140393b7b-86; count++ @0x140393b9a;
       head LOAD-only @0x140393b9d; div-append @0x140393ba6). Born-zero in scene
       ctor @0x1405e6940 (lea [rsi+0xbb5c0] @0x1405e74ed; [rax]=0/[rax+8]=0
       qwords @0x1405e7507/50a covering arr/cap+head, count=0 @0x1405e750e).
       resize8 zeroes head every grow (@0x1408e2314) => head==0 always,
       caps pow2-or-0. Readers 613b90 ringA div @0x140613bcb + 7bd840 divs
       @0x1407bd9f0/@0x1407bdc52 + 7d1b40 divs @0x1407d2209/@0x1407d2267 are
       MASK-ELIGIBLE ((head+i)&(cap-1), count gates kept; recorded-not-joined).
     +0x28 {arr,cap@+0x30,head@+0x34,count@+0x38} == host+0xbb5e8 -- writer STILL
       unlocated (392f80/393b10/3934e0/394140/393ea0 all zero +0x28 stores fresh);
       born-zero in same ctor band (@0x1405e7512-521). Keep div.
   Scan drivers (init/load-rate only): scan @0x140392f80 (sole E8 @0x1405e7dab),
   rescan @0x1403934e0 (dirty-mark @0x140393545 then same file_register leg),
   refresh @0x140394140 (callback ptr, no direct E8). Local name rings in both
   scans use str16 append-init @0x1408db9c0 on STACK headers -- never bb rings.
   Do NOT extend bb5d0 masking to bb5e8/bb738. */

/* 11:27 addendum (2026-12-10) -- bb5e8 WRITER SETTLED (supersedes the 11:13
   addendum's "+0x28 writer STILL unlocated -- keep div" FOR bb5e8; bb738
   clause there stands): csv_register @0x140393c80 IS the registry+0x28
   appender. Its rcx chain is closed this session: refresh callback
   @0x140394140 receives rdx=task ctx [task+8]=registry (stored by
   register_task @0x1401f7560 [rbx+8]=rsi @0x1401f7591, rsi=r9=registry
   @0x14039340b), homes r15=rdx @0x140394181, passes rcx=r15 @0x1403943d6 to
   csv_register. There: dedup walk (cap [rcx+0x30] div @0x140393cc9, head
   [rcx+0x34], count [rcx+0x38], entries [rcx+0x28]) and miss append (grow
   max(2cap,0x20) cmovb @0x140393d63-6e -> resize8 @0x140393d75, count++
   @0x140393d84, div-append head loaded @0x140393d88). Heads load-only;
   resize8 zeroes head every grow => head==0, caps pow2-or-0 (born-zero
   @0x1405e7512-521). bb5e8 divs are MASK-ELIGIBLE ((head+i)&(cap-1),
   count gates kept; recorded-not-joined). Sole E8 @0x1403943d9 (refresh
   rate: registrant-callback only, not per-frame).
   bb738 holder narrowed (finding 2): readers deref a holder FIELD pointer
   ([rcx] in 7784f0/77e150, [r14+0x70] in 7d2510) -- the holder is NOT the
   0x3f00-byte sim object (0xbb738 > 0x3f00 arithmetically) and NOT its
   +0x38 subobject (@0x1407418a0 zeroes only +0x478..+0xca4). Holder-class
   ctor/birth still unlocated; bb738 STAYS DIV. The 187 mov-reg appender
   residual is settled negative (finding 3: zero sites whose rcx source
   homing mentions [reg+0x70]/bb5xx/bb738). */

/* 11:36 addendum (2026-12-10) -- bb738 HOLDER IDENTITY SETTLED (supersedes
   the 11:27 addendum's "holder-class ctor/birth still unlocated" clause;
   grower/birth-QUOTE clauses there stand): the bb738 holder is the
   world-embedded subobject at world+0x120c0 (ctor @0x1405e6940, alloc
   ecx=0xbbbe0). Reader arms all resolve to it: (i) 7d2510/7fdf70 read
   *(ce178obj+0x70) where *(world+0xce178) is the 0x9cf8 object from ctor
   @0x1407cbae0 ([rdi+0x70]=r9=world+0x120c0 @0x1407cbb64); (ii) 77e150 reads
   [sim+0x38] subobj field0 = rdx arg = world+0x120c0 ([rcx]=rdx @0x1407418af,
   rdx=r9=lea @0x14084ba8f); (iii) 7784f0 reads [741cf0 rcx]=[sim+0x38]
   field0 likewise. World-relative ring = world+0x120c0+0xbb738 =
   world+0xcd7f8 {arr@+0xcd7f8,cap@+0xcd800,head@+0xcd804,count@+0xcd808}
   (reader @0x1408552d3-fc). Holder ctor zero mentions of the ring fields
   (fresh census 686 insns: zero bb738-family hits; dtor @0x14089b730
   likewise) -- birth rests on alloc-zero only; grower unlocated; bb738
   divs STAY DIV. Do NOT mask on alloc-zero alone (standing rule). */

/* 11:45 addendum (2026-12-10) -- bb738 BIRTH HUNT CLOSED NEGATIVE at the
   instruction level on the settled holder): holder ctor @0x1405e6940
   full-extent census (686 insns fresh): max store disp +0xbbbc0 @0x1405e761f,
   ZERO bb738-family mentions (re-affirmed); scene_init @0x1405e7b20
   (1449B/302 insns, NEW J first line -- B owns c_scene::scene_init):
   ZERO bb738-family / cd7f8-family mentions, ZERO 89d990/5769b0 calls.
   Ring-init helper censuses fresh: ring_header_zero16 @0x14089d990
   E8 x30 sites all stack rcx; 0x1405769b0 E8 x2 stack; NEITHER ever
   receives the holder+0xbb738 pointer. World-relative census fresh:
   0xcd7f8/cd800/cd804/cd808 x1 each, ALL the reader walk @0x1408552d3-fc
   (r15=world; count [r15+0xcd808] @0x1408552d3 gate, head [r15+0xcd804]
   @0x1408552eb loaded, div [r15+0xcd800] @0x1408552f5, arr [r15+0xcd7f8]
   @0x1408552fc -- head LOAD-ONLY, no store). So bb738 birth rests on
   alloc-zero (0xbbbe0 alloc @0x1405f4ca1 / embedded @0x14089971a) +
   no-store census; grower still unlocated; bb738 divs STAY DIV (born-zero
   alone insufficient per standing rule). Do NOT mask. */

/* 11:49 addendum (2026-12-10) -- bb5e8 writer RE-CONFIRMED from fresh slices
   (adjudicates J 11:27 vs B 11:40/11:13 contradiction; no new struct body):
   csv_register @0x140393c80 miss-append FRESH-QUOTED: lea rcx,[r15+0x28]
   @0x140393d71 -> call resize8 @0x140393d75 (newcap max(2cap,0x20),
   cmovb @0x140393d6e); count++ [r15+0x38] @0x140393d84; head [r15+0x34]
   LOADS only @0x140393cc1/@0x140393d88 (zero head stores in 138-insn body).
   rcx=registry chain fresh: scan r9=r13 @0x14039340b -> register_task
   [rbx+8]=rsi @0x1401f7591 -> callback r15=rdx @0x140394181 -> rcx=r15
   @0x1403943d6 (sole E8 @0x1403943d9). Birth fresh: lea [rcx+0x28]
   @0x1405e7512 (rcx=host+0xbb5c0) + qword/dword zeros @0x1405e751a-21.
   bb5e8 (host+0xbb5c0+0x28) caps pow2-or-0, head==0 => MASK-ELIGIBLE.
   bb738 clause stands (STAYS DIV). */

/* 11:53 addendum (2026-12-10) -- bb738 GROWER SETTLED (B 11:50 priority pick (a)
   discharged; supersedes 11:45/11:49 "grower unlocated / STAYS DIV" for bb738):
   the +0xc8 ring of the host+0xbb670 subobject (= host+0xbb738) is grown ONLY by
   the two definition orientation-set builders (their sole-caller wrappers forward
   rcx unchanged): by-file @0x140471a50 (lea r12,[rcx+0xc8] @0x140471a9e, grow
   call resize8 @0x140471afb max(2cap,0x20)) and by-name @0x1404715a0 (lea
   rbx,[r14+0xc8] @0x140471729 with r14=rcx @0x1404715d9, grow @0x140471778).
   Caller chain fresh: scene_init lea rcx,[r13+0xbb670] @0x1405e7d76 ->
   scan_definitions @0x14046ea00 (rcx homed rbx @0x14046ea38, forwarded rbxx ->
   0x14046fb20 @0x14046ea6a scrub: [rbp+0x1a0] is the forwarded rcx) -> wrapper
   0x1404714b0/0x140471360 -> builders. Birth fresh: subobj ctor 0x1405f4760
   zeroes +0xc8 ({arr,cap+head,count}=0 @0x1405f47be-c5) on the scene object
   @0x1405e7582 (rcx=scene+0xbb670); destroy 0x1405f4830 @0x1405f4896->0x1408be940.
   Caps therefore pow2-or-0 and heads==0 in steady state => bb738 divs
   @0x1407d25fc, 77e150 x3, 7784f0 via 8bac00, world-relative @0x1408552f5 are
   MASK-ELIGIBLE on standing terms ((head+i)&(cap-1), count==0 guard kept).
   Do NOT revert to STAY DIV for bb738. Tile-editor arm (rcx=editor+0xb4f90)
   grows the ANALOGOUS +0xc8 ring of a DIFFERENT registered object (editor ctor
   0x140897a20 @0x140897ab2) -- same builder code, different host. The
   0x1403106ce residual is a stack ring [rbp+0xc8] (NOT bb738). No new struct
   body; bb738 row in pw_b_host_bb_rings_touched (TYPES-B) should be updated. */

/* 12:00 addendum (2026-12-10) -- bb5e8 + bb5d0 growers re-confirmed, B 11:57 concur:
   csv_register 0x140393c80 is the SOLE writer of reg+0x28 = host+0xbb5e8 (sole E8
   @0x1403943d9, rcx=r15=rdx-at-callback-entry=registry; inline grow max(2cap,0x20)
   @0x140393d63-75; birth-zero @0x1405e751a-21; heads LOAD-only) => bb5e8 MASK-ELIGIBLE.
   file_register 0x140393b10 is the SOLE writer of reg+0x10 = host+0xbb5d0 (E8 x2
   @0x1403932a3/@0x14039393b; grow max(2cap,0x20) @0x140393b7b-8c -- floor PRESENT,
   supersedes any "0,2,4,8 / NO floor" gloss; SYMBOLS-B:1282 corrected line stands).
   Refresh callback 0x140394140 roles corrected: rcx=r13 = watcher entries ring
   {arr@0,cap@+8,head@+0xc,count@+0x10} stride 0x2630; rdx=r15 = registry (csv rcx).
   Owner 80ea90 (1113B) is a FINDER consumer only: 12x lea rcx,[rbx+0xbb670] ->
   call 0x140471180 (definition_ring_find_definition_by_name_ci, 469B, walks reg+0xf8
   ring read-only, div @0x1404711d5); ZERO builder/scan/resize calls in extent.
   The whole host+0xbb* ring family is now closed on the write side. */

/* 12:10 addendum (2026-12-10) -- other-chain registry tail settled (PROGRESS-J 12:10):
   The remaining 4714b0 callers feed +0xc8 rings as follows (B 11:54/11:57 tail closed):
   - 46fb20 legs (@0x14047028c/@0x140470916): registry r13 reloaded from caller's
     stack-arg slot [rbp+0x1a0] (never written in 46fb20; census x2 reads) -- forwarded
     unchanged from 46ea00 rcx (rbx=rcx @0x14046ea38 -> call 46fb20 @0x14046ea6a). In the
     SCENE arm rcx=scene+0xbb670 @0x1405e7d76 => those two legs GROW host+0xbb738.
     ([rbp+0x1a8] is a SEPARATE local def-name temp, written @0x14047074e/7f1 -- do not
     conflate with the registry slot.)
   - 4c4010 arm: registry = arg8 stored [rbp+0x88] (rcx @0x1404c4487); arg1 (r12)
     is the 0x408 load object. 6/8 caller legs form host+0xbb670 into arg8
     ([owner+0x70]+bb670 x3, [owner+0xb85c0]+bb670 x3) => grow host+0xbb738 via
     the callee's +0xc8 ring; 2 legs (815189/89529f) pass non-bb670 arg8 (own
     registry / tile-editor +0xb4f90) => grow their own +0xc8 rings.
   - 554680 arm: registry = [[rbp+0x1e0]+0x38] (@0x140554bb5); [rbp+0x1e0] never
     written in-body (incoming stack-arg ptr). 5 caller legs; the two 726f30/727170
     legs form the scene triple in STACK args but the registry rides the arg+0x38
     field -- own-registry feeds, NOT claimed as bb738 writers this session.
   - 5493f0/4be600 arm: 4be600's registry r13 = incoming stack arg
     ([rbp+0x7f] @0x1404be639; 4be600 spills rcx->[rsp+8] @0x1404be60f -- r13 is NOT
     rcx). Sole producer 5493f0 forwards [[task+0xc0]+8] verbatim (@0x14054940c/427
     -> call @0x140549482). Task+0xc0 producer unwindowed => bb670 identity UNSETTLED
     here (recorded, does not affect any bb disposition).
   Net: host+0xbb738 writers = builders via scene_init/scan legs + 6/8 4c4010 legs;
   all three families use the identical max(2cap,0x20) grow + head-load-only append,
   so the bb738 MASK-ELIGIBLE verdict is unchanged (pow2-or-0, heads==0). No new
   struct body. */

/* 2026-12-10 12:07 addendum -- finder ring reg+0xf8 (host+0xbb768) grow basis
   settled + load-task [task+0xc0] producer settled (PROGRESS-J 12:07):
   - reg+0xf8 ring {arr@+0xf8, cap@+0x100, head@+0x104, count@+0x108}:
     born zero in bb670-subobject ctor 0x1405f4760 (@0x1405f47de-ec);
     appended ONLY by wrappers 471360 @0x1404713e8-42c and 4714b0
     @0x1404714d1-518 (inline grow resize8 max(2cap,0x20), head load-only);
     element = def ptr (0x2d10 object, destroy 0x1408be940 in 0x1405f4830).
     Heads==0, caps pow2-or-0 => finder div @0x1404711d5 MASK-ELIGIBLE.
   - c_vehicle_local_thread_task_load (0x128, vtable 0x140b0e630):
     [task+0xc0] = matched +0x320-ring request entry (0x98 object),
     stored by enqueue 0x140549660 @0x14054983d; run forwarder 0x1405493f0
     rcx=[[task+0xc0]+8] = the 0x408 body object ([entry+8] via 0x1405499b0
     @0x140549abf), NOT the bb670 definition registry. 4be600's "registry"
     arg on this arm is the per-request 0x408 body. */

/* 2026-12-10 12:18 addendum -- F s382/s383 apply-pair classification
   (PROGRESS-J 12:18): tile_entry_s2c77_apply_by_id @0x140781560 walks a
   caller-supplied T8 by-id ring at owner+0x1d8 {entries@+0x1d8,cap@+0x1e0,
   head@+0x1e4,count@+0x1e8} read-only (match [elem+0x80]==key16); owner =
   dispatcher arg3 = fixed_step arg2 (@0x14086a519) / network-tick stack slot.
   Grower NOT located (resize8/append-init lea-+0x1d8 census = 4 unrelated
   component sites) -- div @0x14078158b STAYS DIV. Sibling apply
   @0x140781630 (S2C78) is ring-free (world lookup + 0x1402c8ab0 call). */

/* 2026-12-10 12:24 addendum -- game-object registry ring game+0x18440
   (PROGRESS-J 12:24): header is STANDARD pw_j_ring_array at rcx+8 when the
   registry base is lea [game+0x18438]: {entries@[+8], cap@[+0x10], head@[+0x14],
   count@[+0x18]}; preceding dword [rcx] is an id counter incremented by the
   appender @0x140546360, NOT part of the ring header. Binary-search finder
   @0x140547050 (match [elem+0x98]==id); appender @0x140546360 grow
   resize8 max(2cap,0x20) with head load-only. Caps pow2-or-0, heads 0 =>
   finder div MASK-ELIGIBLE with count!=0 guard kept (cap==0#DE caveat stands). */


/* 2026-12-10 12:26 addendum (worker-J, light worker, objdump over
   session_20261209_0008/objdump_all.txt): audio music switch
   audio_music_switch_playlist_apply @0x1402895e0 (455B, indegree 3,
   sole caller settings_quality_selector @0x140289280 x3) -- its lone
   integer div @0x140289695 (div r10d) is a PLAIN-ARRAY tile modulo,
   NOT a pw_j_ring_array slot div: divisor r10d = [oldchan+0x28] (tile
   count, loaded @0x14028967f), dividend cycles
   r8d=[oldchan+0x2c]..+count-1 (count ecx=[oldchan+0x38] @0x140289678),
   indexed array base r11=[oldchan+0x20] with 12B stride
   (lea rcx,[rdx+rdx*2] @0x140289698, dword [r11+rcx*8+0x10] @0x14028969c),
   summoned into an offset sum (esi), gated by stack byte [rsp+0xf0]!=0
   + holder/oldchan null-gates + [oldchan+0x18]!=0 + played-count!=0.
   NO head/cap fields exist in this object shape (no
   {entries@+0,cap@+8,head@+0xc,count@+0x10} header is read); extent
   census: 1 intdiv, 0 resizes, 0 [+0xc] stores. Therefore NO masking
   question attaches to @0x140289695 -- it must STAY div (masking a
   tile-count modulo would corrupt the resume offset). This closes
   B 12:23 priority pick (a) (the 2895e0 interior) from the ring side:
   D s95/s270's chain (a chan with played>0 exists only via a successful
   load with tiles>0, so modulo>0 by construction) stands as recorded
   there; J concurs without a new #DE claim. Do NOT fold @695 into the
   standing mask patch. */

/* J 2026-12-10 12:36 addendum -- 85e920 case-8 persistent rings (game ctx
   r12 = rcx arg1 homed @0x14085e92x; offsets quoted fresh this session,
   bodies in PROGRESS-J 12:36 finding 1). ce320 head is NEVER stored in
   85e920 (load-only at the append div @0x14085f614); ce398 head ADVANCES
   on trim (@0x14085ee09 cmovne store) -- nonzero-head ring, wrap-once
   only. Births (game-ctx ctor zeroing) NOT quoted -- no mask claim taken
   for ce2f0/ce398/ce320 from grow evidence alone. The delta temp ring
   is a stack ring [rsp+0x30] born-zero per case8 tick (see finding 1).
   struct pw_j_case8_rings_note_shim { char _pad_ce2f0[0x10]; }
   pw_j_case8_rings_note_shim; */ 

/* J 2026-12-10 12:50 addendum -- 868780 drain rings on game object rdi
   (ctor @0x140899650 zeroes both @0x14089984a-6c; header map quoted fresh):
   ce350 {entries@+0xce350, cap@+0xce358, head@+0xce35c, count@+0xce360}
   T32 (slot*32: shl5 @0x140850ec4 append / shl5 @0x140869169 drain; grow
   resize32 @0x1408e13a0 appended in fcn.14084f550 @0x140850ea4; cleared by
   slot_array32_clear_all_str16_pair @0x14089d2f0). Entries hold two str16s
   {buf@+0,len@+8 @0x140850ed1-d8, buf@+0x10,len@+0x18 @0x140850ee3-f3}.
   ce368 {entries@+0xce368, cap@+0xce370, head@+0xce374, count@+0xce378}
   T40 (slot*40: lea*5*8 @0x14084db13 append / @0x140869203 drain; grow
   resize40 @0x1408e1290 appended in game virtual_48 @0x14084daf6; cleared
   by slot_array40_clear_all_str16_pair @0x14089d240). Entries {str16@+0x00,
   dword@+0x20} (init @0x14084db22-3d; voice id @+0x20 read @0x140869212).
   Both: caps pow2-or-0 (ctor-zero + max(2cap,0x20) grows), heads load-only
   in every observed mutation -- drain DIVs mask-valid (head term retained).
   Supersedes TYPES-J 12:36 note "births NOT quoted" for ce350/ce368 only;
   ce2f0/ce320 births remain unquoted (ce2f0 zero @0x1408997f4-807 and
   ce320 @0x140899820-32 ARE in the same ctor window -- see finding). */

/* J 2026-12-10 13:04 addendum -- ce398/ce3b8 header maps (births/growers/
   shrinks quoted fresh this session; bodies PROGRESS-J 13:04 findings 2-3):
   ce398 {entries@+0xce398, cap@+0xce3a0, head@+0xce3a4, count@+0xce3a8} T16
   (born zero @0x140899879-87 ctor; grow resize16 @0x1408e14a0 appended in
   85e920 case8 @0x14085ed94; trim head ADVANCES wrap-once @0x14085ee09 --
   ce398 NEVER joins head-drop masking; shrinks cap>>1 @0x14085ee2b).
   Entries {ms@+0 (174e40), val@+8 ([r14+0x10])} @0x14085edbc-cd.
   ce3b8 {entries@+0xce3b8, cap@+0xce3c0, head@+0xce3c4, count@+0xce3c8} T4
   dword ms vals (born zero @0x140899897-a5; grow resize4 @0x1408e7fa0
   appended in 86cfa0 @0x14086d4a4; trim head ADVANCES wrap-once
   @0x14086d4f9 -- never head-drop masking; shrinks cap>>1 @0x14086d51b).
   Both caps pow2-or-0 under every observed mutation. Supersedes TYPES-J
   12:36 note "births NOT quoted" for ce398/ce3b8 (and 12:50 note for
   ce2f0/ce320, re-quoted this session @0x1408997f4-847).
   Pop-queue {entries@+0x340, cap@+0x348, head@+0x34c, count@+0x350} T8 on
   the 868780 queue_owner object (rsi=rdx @0x1408687cb): fetch div
   @0x14086934d STAYS DIV (birth unquoted). Grower-side modern proof:
   enqueue append div @0x140236f88 in 236ed0 + poller lea [r14+0x340]
   @0x14054bae5 (r14=rdx) -- same object at both 868780 callers. */

/* 2026-12-10 13:10 addendum -- 266330 svc rings + 8d23b0 remove-at.
   svc object (arg1 rcx of 0x140266330, rsi): in T8 ptr ring @+0x00
   {arr,cap@+8,head@+0xc,count@+0x10}, out T8 ptr ring @+0x18
   {arr,cap@+0x20,head@+0x24,count@+0x28}, last_submit_ms@+0x30,
   anchor_ms@+0x34. Elem done-leg fields: str16 name @elem+0xe8
   {buf@+0xe8,len@+0xf0}, ready flag [elem+0xe0]. Both rings are
   pop/remove-front live-head queues (8d2320/8d23b0) -- wrap-once only,
   divs @266389/3db/407 STAY DIV (births unquoted). pw_j_ring_array
   covers both headers; no new struct body minted. */

/* J 2026-12-10 now6 addendum -- 266330 svc-owner ctor NEGATIVE + pop-queue
   birth. The fn following menu_async_op_poll_and_transfer @0x140266330,
   @0x1402664b0, is the mm_http_manager_task ctor (SYMBOLS-G:253 concurs):
   inlined mm_thread_task base (vt 0x140b6d360 store @0x1402664ca,
   [rcx+8]=0 @0x1402664cf is the ONLY ring-region zero, sync @+0x10,
   signal @+0x60 vt 0x140b10258, base vt 0x140b08b38 @0x140266514, str16
   resets @+0xb8/+0xc8/+0xe8, [this+0xd8]=0x50, [this+0xdc]=0x2710,
   final vt 0x140b02390 @0x14026656f). It never zeroes the svc header
   fields [svc+0x00/+0x08/+0x0c/+0x10/+0x18/+0x20/+0x24/+0x28/+0x30/+0x34]
   beyond [rcx+8]. Its 2 callers (@0x1402e70bb, @0x14059bf7b) build 0xf8
   tasks pushed into unrelated pool rings -- so the svc rings at
   owner+0x10 ({arr,cap@+8,head@+0xc,count@+0x10} relative to svc base)
   and owner+0x28 ({arr@+0x18,cap@+0x20,head@+0x24,count@+0x28}) still have
   NO located birth: divs @0x140266389/3db/407 STAY DIV (live-head
   pop/remove discipline in any case: pop_front @0x1408d2320 via
   slot_ptr_array_pop_front, remove_at @0x1408d23b0). Elem base type is
   mm_thread_task (0xb8 scalar-free @0x14017d1de; state [task+8] under
   [task+0x10] mutex; queued byte [task+0xb0]); the str16 @elem+0xe8/
   len@+0xf0 done fields are derived-http offsets -- elem class NOT pinned.
   Pop-queue {arr@+0x340,cap@+0x348,head@+0x34c,count@+0x350} on the api
   subobject at owner+0x280: BORN ZERO by ctor @0x14023e580 (sole caller
   @0x14027a644 lea [rdi+0x280]): word [subobj+0x338]=0 @0x14023e77c,
   dword [subobj+0x33c]=0 @0x14023e783, then lea rax,[subobj+0x340]
   @0x14023e789, [rax]=0 @0x14023e7a0 (arr), [rax+8]=0 qword @0x14023e7a3
   (cap+head), dword [rax+0x10]=0 @0x14023e7a7 (count); ticket at rax+0x18
   (subobj+0x358) init @0x14023e7c4/ce + [rbx+0x98]=0 @0x14023e7d4.
   pw_j_ring_array covers the header; mask terms per PROGRESS-J now6
   finding 3 (fetch div + push slot div pop-queue instance only). */

/* 13:20 CORRECTION (supersedes 13:17 serializer-holder paragraph below):
   holder = c_scene ([r15] where r15=7425a0 rcx=sim+0x38; sim ctor stores
   c_scene ptr at [sim+0x38] via subobj ctor @0x1407418af). All four rings
   born zero in c_scene ctor @0x1405e6940 @0x1405e6b38-6ba4. Dispositions:
   theme @+0x188 STAY DIV (T8 grower unlocated; helpers 5d3e00/5d3f80/5d5ae0/
   5d5510 only read it); 59bca0 pair @+0x1b8 MASK-UNBLOCKED instance-scoped
   (born-0 + inline grow @0x14059bd22 + pops); T36 @+0x1f0 MASK-UNBLOCKED
   instance-scoped (append-init @0x1408b8840 + resize36 @0x14059c2c4, subject
   to [comp+0x10]==c_scene identity caveat in PROGRESS-J 13:20); event ring
   @+0x1a0 STAY DIV (T56 grower unlocated; cleared each pass @0x140743543-59).
   Do NOT mask shared helpers globally. */

/* 13:17 addendum (comment only, no new struct body; pw_j_ring_array covers all headers):
   - appdata rings (266330 owner): ring1 @appdata+0x10 {arr@+0x10,cap@+0x18,
     head@+0x1c,count@+0x20} + ring2 @appdata+0x28 {arr@+0x28,cap@+0x30,
     head@+0x34,count@+0x38} + anchors last@+0x40 / ratchet@+0x44. Births
     zero in c_application_data_ctor @0x14027a4e0 @0x14027a516-52f; grow/shrink
     max(2cap,0x20)/cap>>1 quoted -- MASK-UNBLOCKED per-instance (head term
     RETAINED, pop advances head live). Supersedes the now6 "svc birth
     unquoted / STAY DIV" for these two instances only.
   - lua-script subobj @parent+0x660 (2e7250 owner): ring1 @sub+0x28
     {arr,cap@+0x30,head@+0x34,count@+0x38} + ring2 @sub+0x40
     {arr,cap@+0x48,head@+0x4c,count@+0x50} + anchor @sub+0x58. Births zero in
     lua_script_subobj_660_ctor @0x14038bde0 @0x14038be22-3c; parent class
     c_microprocessor_component_lua_script (vtable @0x140ba7598 slot10).
     2e7250 divs MASK-UNBLOCKED on standing terms (grow max(2cap,0x20) quoted
     @0x1402e72be-d0 + cap>>1 shrinks in pops).
   - serializer holder rings (59bca0/59c080 owner, rsi=[r15]+0x188 with
     r15=7425a0 rcx): theme ring @holder+0x188 {arr,cap@+0x190,head@+0x194,
     count@+0x198}, event ring @holder+0x1a0 {arr,cap@+0x1a8,head@+0x1ac,
     count@+0x1b0}, 59bca0 pair @holder+0x1b8 {arr@+0x1b8(rsi+0x30),
     cap@+0x1c0,head@+0x1c4,count@+0x1c8}, last-move anchor @holder+0x1e8
     (59bca0base+0x30; rsi=holder+0x188, rsi+0x30 is the 59bca0 base itself).
     59c080 ring @holder+0x1f0
     (rsi+0x68) {arr,cap@+0x1f8,head@+0x1fc,count@+0x200}, T36 entries.
     Births UNQUOTED (disp censuses negative) -- all holder divs STAY DIV;
     theme/event rings cleared to {arr=0,cap=0,head=0} each pass @0x140743543-59
     (cap could be non-pow2 between clears -- do not mask). SUPERSEDED by the
     13:20 CORRECTION above: births now quoted in c_scene ctor; theme/event
     STAY DIV for grower reasons only, pair/T36 MASK-UNBLOCKED. */

/* 13:29 addendum (comment only; pw_j_ring_array covers headers):
   - c_script_operators (vt @0x140b1d128, COL 0x140bd4cd8, TD
     ".?AUc_script_operators@@"): [this+0x10] = scene ptr c_scene* (proven
     by slot0/1/2 + slots 952..1032 derefs: [this+0x10]+0x188 theme walk,
     [this+0x10]+0x1f0 T36 append, [this+0x10]+0x210 counter). The
     sim-holder at sim+0x38 is a DIFFERENT object (holder+0x10 is a byte,
     c_scene ptr at holder+0x00): do not conflate. Script-operators
     instances are heap objects distinct from the embedded holder.
   - T36 entry (c_scene+0x1f0, stride 0x24): {float3-ish feet@+0x00
     (qword from r8), int id@+0x0c (=edx arg), age@+0x10 (consumer
     59c080: ==0 fires kind dispatch, >5 shift-removes, incremented per
     pass), float pair @+0x14/+0x18 (producer float lanes; consumer
     case legs read [entry+0x14]/[+0x18]/[+0x1c]), int aux@+0x1c,
     kind@+0x20 (0..5 switch key in 59c080 jump table)}. Append-init
     zeroes entry (36B zero-inits @0x1408b8890-9f); producers stamp
     kind + float lanes after append. MASK-UNBLOCKED per-instance
     (born-0 @0x1405e6b99-ba0 + sole grower 0x1408b8840 max(2cap,0x20);
     head term retained -- 59c080 shift-erase keeps head-relative div). */

/* 13:38 addendum (comment only; pw_j_ring_array covers headers):
   - app-world identity chain settled fresh: c_application_state_game ctor
     @0x140899650 (rdi=rcx) constructs the embedded c_scene at app+0x120c0
     via lea rcx,[rdi+0x120c0] @0x14089971a -> c_scene::c_scene @0x1405e6940
     @0x140899721. Sim factory passes r9=lea [r14+0x120c0] @0x14084ba8f into
     sim ctor -> holder38 ctor stores [sim+0x38]=r9 @0x1407418af. So
     [holder]==app+0x120c0==embedded c_scene (pointer identity, same object).
     B 13:36 "holder ctor never writes +0x188" is TRUE of holder38 ctor
     (stores by rdi+0x478.. and rcx+0x00/0x08/0x10/0x18/0x20 only) but does
     NOT discharge the world band: the band is born in c_scene ctor
     @0x1405e6b38-a4 (rdi=lea [rsi+0x188], rsi=rcx,this). Holder38 +0x10 is a
     BYTE (0x1407418b2), never the scene ptr -- distinct from
     c_script_operators [this+0x10]==c_scene* (13:29). Theme/event/pair/T36
     births all in that one c_scene band; theme/event growers remain
     unlocated (STAY DIV), pair/T36 mask per-instance stands.
   - event-ring (T56 @c_scene+0x1a0) appenders located this session
     (script-operators virtual_120 @0x1407270d0 + virtual_128 @0x1407275a7/
     692: rcx=lea [rbx+0x1a0] with rbx=[this+0x10], grow resize56
     max(2cap,0x20), stride 0x38) -- base identity [rbx+0x10] path is the
     same scriptops scene-ptr deref as T36 (virtual_120 window @0x14072703a
     @0x1407270a8). Grower now quoted but pusher-identity still rests on
     layout concurrence (no ctor-store quote for [this+0x10]) -- event divs
     move from "grower unlocated" to "grower quoted, identity-conditional";
     do NOT mask until the [this+0x10] setter (or dynamic falsifier) settles
     it. Theme T8 pusher: NO rcx=lea[+0x188] resize8/append site exists
     binary-wide outside stack locals (fresh exact-rcx census: 1 hit
     [rbp+0x188]); 13 window hits are component subobj_ptr appends
     (lea r8,[rdi+0x168/188/1a8..] element ptrs into a T8 ring). STAY DIV. */

/* 13:4x addendum (comment only; pw_j_ring_array covers headers):
   - T36 @c_scene+0x1f0: sole grower re-verified fresh -- slot_array36_
     append_init @0x1408b8840 (E8 exactly 6, all c_script_operators slots
     952/968/984/1000/1016/1032, each rcx=[this+0x10]+0x1f0). B 13:41
     "ring-C grower unlocated" is SUPERSEDED for grower identity; the
     [this+0x10]==c_scene setter leg remains the only conditional (same
     leg as event ring). Born-0 @0x1405e6b99-ba0 (c_scene ctor). Mask
     per-instance CONDITIONAL on setter falsifier (dynamic breakpoint
     @0x140733a1e reading rcx==c_scene+0x1f0); do NOT edit 8b8840 helper.
   - event ring @c_scene+0x1a0 (T56 stride 0x38): SIX scriptops append
     sites fresh (20-insn-window census of 72 resize56 sites): virtual_120
     @0x1407270d0, virtual_128 @0x1407275a7/692, virtual_136 @0x14072bb76,
     virtual_144 @0x14072cda9, virtual_176 @0x14072a9ef -- all rcx=
     [this+0x10]+0x1a0, grow max(2cap,0x20), count++ @+0x1b0, div by
     cap@+0x1a8, slot=((head-1)+count)%cap, imul 0x38. B 13:41 "ring-A
     grower NONE quoted" is SUPERSEDED for grower identity (same setter
     conditional as T36). Theme@+0x188 + world@+0x4cb0 growers remain
     unlocated (STAY DIV); virtual_176 head walks world+0x4cb0 ring
     (div [r10+0x4cb8] @0x14072a341) -- consumer only, fresh quote. */

/* 13:49 addendum (comment only; pw_j_ring_array covers headers):
   - Script-operators [this+0x10]==c_scene setter leg: factory pattern
     quoted fresh -- sim ctor @0x1407a2a80 (953B, sole E8 @0x14084baa4)
     stores [rcx+0x10]=r8 (app+0x8 embed) @0x1407a2a9d and builds holder38
     (rdx=r9=c_scene embed) @0x1407a2ab9-c0; sibling ctor @0x140831e60
     (602B, sole E8 @0x14084bbaa) stores [rcx+0x18]=r9 (c_scene embed
     lea[r14+0x120c0] @0x14084bb99) @0x140831e98 with [rcx+0x10]=r8
     (app+0x8) @0x140831e8a. Holder+0x10 is a BYTE zero @0x1407418b2 (not a
     scene ptr). Scriptops instances deref [this+0x10] as scene base in
     slot0 @0x140726f00, slot1 @0x140726e14, slot2 @0x140726e8a, v120 head
     @0x140726f56, v128 @0x1407271bc, v136 @0x14072ba0d -- identity rests on
     four-field layout concurrence; NO direct ctor-store quote for the
     scriptops +0x10 setter exists. T36/event mask entries stay CONDITIONAL
     on the dynamic falsifier. Theme pusher: add-form census fresh 0 hits;
     consumers all read-only (serializer drain, 5d2c40 switch, 5d3b40 walk,
     5d3610 broadcast). STAY DIV. */

/* 13:53 addendum (comment only; no struct body minted):
   - 741cf0 R9-provenance RESOLVED (B 13:47 finding-4 residual): r9 is a
     distinct app-sized object (>0x4ec8; [r9+0x4ec0], +0x218/220/228/280),
     NOT the sim+0x38 holder (~0xcb0 object, max +0xca4). Size-incompatible:
     holder cannot be the 741cf0 arg4. Ring-C 3116b0 chain R9==holder leg
     closed NEGATIVE-by-size; hp+0x1f0 homonymy stands.
   - Scriptops setter leg: holder38 ctor @0x1407418a0 is the SOLE binary-wide
     installer of vt 0x140b1d128 (1 text ref); its +0x10 is a byte zero and it
     never writes another scene ptr. Append-path scriptops this instances
     therefore cannot be holder instances with a garbage +0x10. Four-field
     layout concurrence (theme/event/T36/counter) stands; setter quote still
     unlocated; T36/event entries stay CONDITIONAL (dynamic falsifier). */

/* J 13:58 addendum: world+0x6568 hp-ring BIRTH QUOTED (B 13:53 next-step (a)).
   The +0x6378 subobject ctor @0x140545b10 zeroes rings at subobj+0x08/+0x20/
   +0x38; with base=world+0x6378 the +0x38 ring lands exactly at world+0x6568
   {arr@+0x6568,cap@+0x6570,head@+0x6574,count@+0x6578} (zero stores
   @0x140545b42-4a). Second caller @0x140899440 inits an analogous subobject
   at [rdi+0xb4d38] (same ctor, different base). hpctx at subobj+0x208 is
   NOT zeroed by the ctor (only passed to helpers 8e7790/8cbdc0 in 3116b0);
   its init is unquoted. c_scene/world ctor @0x1405e6940 (alloc 0xbbbe0)
   quotes the world ring-band births at +0x188/+0x1a0/+0x1b8/+0x1f0-relative
   rings and calls 545b10 on lea [rsi+0x6378]. */

/* J 14:01 addendum (CORRECTION to 13:58 hp-birth note; body unchanged):
   - 545b10 does NOT birth world+0x6568 (max reach base+0xC8 = world+0x6440).
     The hp header is born by the NEXT subobject ctor @0x1401a2850 on
     lea[rsi+0x64d0]: its +0x90 ladder ring zero-covers cap@0x6570/head@0x6574/
     count@0x6578 and the +0xa8 ring [rax]=0 re-covers count@0x6578/arr@0x6578;
     arr@0x6568 is the +0x90 ring's cap qword. All four fields zero-written;
     B 13:53 census-negative stands for disp32/lea/add forms (birth is
     subobject-relative). hp-ring masking stands on this corrected basis. */

/* J 14:06 addendum (790850 carrier births; no new struct body):
   - world+0x6398 T8 ptr ring {arr@+0x6398,cap@+0x63a0,head@+0x63a4,count@+0x63a8}
     is the rcx+0x20 ring of subobject ctor @0x140545b10 (base world+0x6378),
     born-zero @0x140545b36-3e; sole growers = 4 inline appends (scriptops
     virtual_400 @0x140727fc0 + @0x1405ec820/@0x140776b7e/@0x140776c72 windows),
     all resize8 max(2cap,0x20). Type45 div @0x140790f66 mask-unblocked.
   - world+0x6380 T8 ptr ring {arr@+0x6380,cap@+0x6388,head@+0x638c,count@+0x6390}
     is the rcx+0x08 ring of the same ctor (qword cap+head @0x140545b2b),
     born-zero; grower NOT located (sibling searches this session found only
     the 6398 appends) -- 6a4080 6380 divs STAY DIV until grower quoted.
   - world+0x64b8 T624 ring {arr@+0x64b8,cap@+0x64c0,head@+0x64c4,count@+0x64c8}
     born-zero in c_scene ctor @0x1405e70ab-b3 (rdi=lea[rsi+0x6478], header at
     rdi+0x40) + grow resize624 via slot_array624_append_init @0x1408b9aa0
     (sole E8 x2 @0x1405e70bb/c7 seeding 2 entries). 790850 64b8 divs x4 +
     traversal rotating_entry ring mask-unblocked (head term retained). */

/* J 14:12 addendum (world band close-out; no new struct body):
   - world+0x6398 T8 ring grower = generic forwarder @0x140546400 (its +0x20
     ring append is the sole located grower when rcx=world+0x6378); the four
     inline 0x5e8 appends grow the SIBLING world+0x6380 ring (base+0x8-rel).
     Both mask-valid on born-zero (545b10) + grower (head term retained).
   - world+0x5f98/+0x5fb0/+0x5fc8/+0x5fe0 T8 rings born-zero in the inline
     +0x5f28 ctor band (@0x1405e6e60-eb1, rcx+0x70/+0x88/+0xa0/+0xb8 leas);
     growers NOT located -> sibling carrier divs STAY DIV.
   - world+0x5ff8 subobject ctor @0x1405e7640 zeroes +0x00..+0x228 (a
     different object from the 5f98 band; do not conflate).
   - world+0x4cb0 T8 ring: no birth store and no grower located in any
     searched form (disp32/lea/add/resize-window census-complete negative);
     readers only -> STAY DIV. */

/* 14:17 addendum (PROGRESS-J 2026-12-10 14:17): sibling ring growers
   (world+0x5f98/5fb0/5fc8/5fe0) census-complete NEGATIVE -- no grower in any
   searched form (world-rel disp, subobj-rel triple-field, append-init
   rcx-formation, count-store follow-through from all 9 +0x5f28 formations).
   Divs @0x1406a4287/@46e8/@495c STAY DIV permanently (born-zero quoted
   @0x1405e6e60-b1; wrap-once only). Clear family for the +0x5f28 subobject
   (@0x1405f3c90, sole E8 @0x14089b9f7): ring@sub+0xb8=world+0x5fe0 elems 0xa8B
   (clear 0x1408b8c90), ring@sub+0xa0=world+0x5fc8 elems 0x40B (clear
   0x1408b8d60), ring@sub+0x88=world+0x5fb0 elems 0x70B (clear 0x1408b8e00),
   ring@sub+0x70=world+0x5f98 elems unquoted (clear 0x1408b8ed0). All four are
   full clears (destroy+sized-free+zero), not pop-front. */

/* J 14:30 addendum -- B 14:31 audio mgr ring (independent fresh re-derivation).
   Audio positional manager {vt@+0x00, device@+0x08=0, T16 holder ring @+0x10
   {arr@+0x10, cap@+0x18, head@+0x1c, count@+0x20}, 16-slot holder array
   @+0x28..+0xa8 (init 0x14095c9f8, NOT a ring), pose doubles @+0xa8..+0xd8,
   [.+0xe0]=0, blend obj @+0xe8}. Ctor @0x14028b0c0 (exactly 2 callers:
   game @0x1405e6d96 lea [rsi+0x1320], menu @0x140899620 lea [rdi+0xb9e08])
   ZEROES the ring header (arr @0x14028b0e2, cap+head qword @0x14028b0e6,
   count @0x14028b0ea) -- born-zero completes the mask proof:
   sole grower = 28b2e0 tail max(2cap,0x20) -> resize16 0x1408e14a0 @0x14028b53f
   (verbatim-cap, head=0 @0x1408e1556); NO head store in any quoted mgr-ring
   writer (append dec-in-reg @0x14028b553, walks load-only, clear 0x1408d1ea0
   leaves head stale on cap!=0 leg). Instance-scoped mask-eligible divs:
   28b2e0 append @0x14028b559, bfd0 scan @0x14028c0b4, b5c0 walks
   @0x14028b62b/@0x14028b708/@0x14028bcf9, clear @0x1408d1ec7. Generic
   helpers (8e14a0/8ec4d0/8d1ea0) NEVER masked globally. Covered by
   pw_j_ring_array shape (0x18 header) -- no new struct body minted. */

/* J 14:26 addendum -- B 14:21 pick (a) leaf + hpctx leg. No new ring struct.
   290020/290e40 share the 96B-engine array reached via [ctx+0x68]:
   {entries@+0x20, cap@+0x28, head@+0x2c, count@+0x30} stride 0x60
   (slot = 3*idx<<5 @0x14029009e-a6 / @0x140290ebc-ec4). Divs @0x14029009b
   and @0x140290eb8 STAY DIV: array birth/grower unquoted (no resize in
   either extent; head/count only loaded). Covered by pw_j_ring_array
   (0x18 header) -- no new body minted.
   hpctx: 3116b0's arg4 r9 is the +0x6378 subobject; [r9+0x208] is formed
   for helpers 8e7790 (rcx=@0x14031171a) and 8cbdc0 (rcx=@0x1403118bf) and
   read at [rcx+0xa8] by 8cbdc0 @0x1408cbe55. Neither ctor (545b10 reach
   base+0xf8; 1a2850 ladder to +0x1e0 on base+0x64d0) writes +0x208: the
   hpctx payload init is elsewhere (payload leg, not a ring leg). */

/* J 14:33 addendum -- B 14:31 follow-ups (independent fresh re-derivation).
   (a) 96B presence array @[ctx+0x68] STAY-DIV confirmed fresh: extents
   @0x140290020/@0x140290e40 hold 0 resize96-family calls; binary resize96
   census = 13 sites / 12 fns, all max(2cap,0x20)-grow or cap>>1-shrink
   (J 18:40 re-confirmation) -- T96 caps pow2-or-0 globally from zeroed
   starts; presence birth is computed-base (as before). NEW: gap producer
   @0x140625360 appends at ring [rdx+0xe8] (rdx=arg2 homed r13@0x1406253a1;
   grow @0x14062550a, div r8d @0x140625524, entry zero+str16@+0x30) --
   entry str16@+0x30 differs from cb0b0 entry96 names@+0x38/+0x48, so NOT the
   presence-array grower. (b) mgr T16 family re-confirmed: ctor @0x14028b0c0
   zeroes cap+head qword @0x14028b0e6; sole grower 28b2e0 tail
   @0x14028b52d-55d (div @0x14028b559); reader extents bfd0/b5c0/28b2e0 hold
   0 head stores @+0x1c. Instance mask terms unchanged (J 14:30).
   (c) scriptops holder38: vtable 0x140b1d128 installed exactly once
   @0x1407418b6-@0x1407418bd; ctor leaves BYTE[rcx+0x10]=0 @0x1407418b2;
   sim ctor @0x1407a2a80 calls holder38 @0x1407a2ac0 with rcx=this+0x38 and
   r9 in rdx. Setter leg still conditional (J 13:53 finding 3). */

/* J 14:35 addendum -- B 14:33 (290e40) follow-ups, fresh slices.
   (a) GUARD SHAPES (presence 96B array @[ctx+0x68] {arr@+0x20,cap@+0x28,
   head@+0x2c,count@+0x30}): 290020 div @0x14029009b is count-guarded
   (count!=0 @0x140290084, idx<count @0x14029008c); 290e40 div @0x140290eb8,
   290c10 divs @0x140290c94/@0x140290d5d have NO count/cap test -- sole
   pre-div guard is container!=0 ([dst+0x68]!=0). All STAY DIV (cap==0
   faults #DE identically under masking).
   (b) SPAWN PARAM (28b2e0 r8 entry): consumed as 288fc0 copy of
   str16@+0x00 (len@+8) + holder@lea[+0x10] (8ecde0), and [param+0x10]->
   [0]->[+0x8]/[+0x4] dwords @0x14028b39d/@0x14028b3ec (null-guarded).
   NO [param+0x48] read in callee (caller-side only). 290e40 passes bucket
   base &bkt[slot] (r8 leftover @0x140290ec4); sibling 290c10 passes
   &bkt[slot]+0x30 (recompute @0x140290cfb/@0x140290dab). 290020 passes
   elem-param-interior pointers ([r13+0x18]/[r13+0x30]/r13) -- so 28b2e0's
   r8 contract is NOT a single fixed offset: each caller supplies a
   pointer whose +0x10 holder is the channel param. Definition of the
   shared param struct is intentionally NOT minted (the +0x10 slot is a
   holder-pointer slot, dereferenced once, not a field offset that can
   be typed without walking its owner). */

/* J 14:46 addendum -- network peer record (0x1a8, heap) + api ctx rings.
   One peer record carries THREE T8 ptr rings sharing the pw_j_ring_array
   header {arr@+0,cap@+8,head@+0xc,count@+0x10}:
     peer+0xc0 {arr@+0xc0,cap@+0xc8,head@+0xcc,count@+0xd0}
     peer+0xd8 {arr@+0xd8,cap@+0xe0,head@+0xe4,count@+0xe8}
     peer+0xf0 {arr@+0xf0,cap@+0xf8,head@+0xfc,count@+0x100}
   All three ZEROED in network_peer_record_ctor @0x14023f780 (c0 @f7a6-ad,
   d8 @f7c1-c8, f0 @f7dc-e3) over base-zero ctor @0x14023f880. Growers:
   +0xc0 appended in flush-drain-moves @0x140240a70/@0x140240b2a (div
   @140240b50) + @0x140240640/@0x140240709 (div @140240723), both
   max(2cap,0x20) via resize8 with heads loaded only; +0xd8 appended by
   23ff80 light leg @0x140240011 (div @14024002b) + serialize tail-push
   @0x14023cc80/@0x14023d26f (div @14023d286); +0xf0 popped in both flush
   helpers, no direct grower quoted (serialize tail-push is generic).
   Consumers pop +0xd8/+0xf0 via slot_ptr_array_pop_front @0x1408d2320
   (heads ADVANCE live -- keep (head+i) term; do not assume head==0).
   Clears via slot_ptr_ring_clear_all_sized10 @0x1408d3f20 in dtor
   @0x1408df350 (full-clear: free array + zero arr/cap/count, head stale
   when cap!=0; head zeroed only on cap==0 leg @0x1408d3f8c).
   The api ctx (owner+0x280 in c_application_data) holds the self peer
   POINTER at [api+0x188] (zeroed @0x14023e6f3 in api ctor @0x14023e580,
   written only by self-peer factory @0x14023f6b0 @0x14023f702) and the
   peer table ring at api+0x190 {arr@+0x190,cap@+0x198,head@+0x19c,
   count@+0x1a0} (zeroed @0x14023e709-710, grown in insert @0x14023f930).
   Peer elem fields (partial, use-site only): peer_id u16@+0x80,
   name str16@+0x88 (len@+0x90), unknown dword@+0x118, steam_id qword@+0x140.
   Mask terms: peer-ring divs are mask-eligible instance-scoped (born-zero
   + max(2cap,0x20) grows, cap==0 guard via grow-if-full reload); generic
   helpers (resize8/pop-front/clear/serialize-push) STAY DIV. */

/* 2026-12-10 addendum (J 15:02): c_scene holder band world+0x188..0x210 (ctor
   0x1405e6940, rsi=world, r14=0 @0x1405e6978 sole writer -- fresh extent walk):
   four pw_j_ring_array headers -- A {arr@0x188,cap@0x190,head@0x194,count@0x198},
   A2 {arr@0x1a0,cap@0x1a8,head@0x1ac,count@0x1b0}, B {arr@0x1b8,cap@0x1c0,
   head@0x1c4,count@0x1c8} + tick anchor dword @0x1e8 (call 0x140174e40 @0x1405e6b89),
   C {arr@0x1f0,cap@0x1f8,head@0x1fc,count@0x200}; scalars @0x208/@0x210 zero.
   Serializer (0x1407425a0, rsi=[r15]=world+0x188) drains A2
   {arr@[rsi+0x18],cap@[rsi+0x20],head@[rsi+0x24],count@[rsi+0x28]} (div @0x140743527,
   stride-0x38 walk + free+zero @0x140743543-59 preserving count via JBE gate),
   walks A {arr@[rsi],cap@[rsi+8],head@[rsi+0xc],count@[rsi+0x10]} (div @0x14074357d,
   T8 ptrs), then calls 59bca0(rcx=rsi+0x30=ring-B) @0x1407435d9 +
   59c080(rcx=rsi+0x68=ring-C) @0x1407435eb. Birth leg CLOSED (B 14:55 concurred
   fresh J 15:02); A/A2/C growers unlocated => STAY DIV; B mask-UNBLOCKED stands.
   No new struct body; pw_j_ring_array covers all four headers. */

/* J 15:07 addendum (CORRECTION to 14:01 hp-birth note; bodies unchanged):
   - hp ring world+0x6568 head dword @0x6574 has NO zero store in ctor
     @0x1401a2850 (fresh 121-line full slice): ladder +0x90 ring writes
     qword @0x6568-0x656F + DWORD @0x6570-0x6573, +0xa8 ring writes qword
     @0x6578-0x657F -- bytes 0x6574-0x6577 (hp head) are the gap. Arr/cap/
     count are zero-written; head at ctor exit is malloc residue (alloc
     @0x1409b6adc quoted 127B plain aligned malloc, no zero-fill).
     First grow resets head=0 (resize8 @0x1408e2314) before any append
     slot use, so hp masking stands on grow-reset basis with head term
     retained. Do NOT cite 14:01 "all four zero-written" for hp. */

/* J 15:09 addendum (B 15:04 spawn builder; bodies covered by pw_j_ring_array):
   - @0x14026f980 builds THREE stack T4 dword rings per call
     {[rbp-0x38] arr, cap@-0x30, head@-0x2c, count@-0x28},
     {[rbp-0x50] arr, cap@-0x48, head@-0x44, count@-0x40},
     {[rbp-0x20] arr, cap@-0x18, head@-0x14, count@-0x10},
     zeroed at entry, grow resize4 max(2cap,0x20), freed at exit.
     Heads loaded only; caps pow2-or-0, heads==0 in-call. No mask minted
     (spawn-rate cold builder; 68 divs / 49 grows per call). Do NOT cite
     B 15:04 "~10 divs" for this body. */

/* J 15:35 addendum (container+0x338 ring behind world+0x4cc8; covered by
   pw_j_ring_array, no new struct body): the +0x338 header is born inline by
   the c_scene/app ctor callers right after c_vehicle_local_container_ctor
   (0x140549540 births the +0x320 ring only), NOT by 549540 itself.
   Instances: world+0x4cc8 (c_scene container @world+0x4990, inline zero
   @0x1405e6e07-12) and app+0xb6ae8 (app container @app+0xb67b0, formations
   @0x1405f5c56/@0x1405f6761/@0x1405f6b09). No grower located in any searched
   form (resize8/append-init -40-insn +0x338-dest census: 30 hits, ALL
   modular_engine virtual_1016 stack / foreign [r13+0x30] / editor stack --
   zero container feeds); divs touching this header STAY DIV (grower leg
   open; born-zero quoted, grower unquoted). Do NOT mint a mask for it. */

/* J 16:11 addendum (S2C 0xb7 queued-maker ring append; covered by
   pw_j_ring_array, no new struct body): inline queued maker
   s2c_offset_object_queued_maker_b7 @0x14022d980 appends a 0x98B
   offset_object (stamp 0xb7 @+0x8, vt 0x140b10158, id @+0x10, f64x16
   matrix @+0x18) to its rcx queue via the standard grow
   (resize8 @0x1408e2260, max(2cap,0x20)) + div-append slot quote;
   heads loaded only, zero head stores. Sole E8 sites
   @0x1405e04cf/@0x1405e0701 both pass rcx=[peer+0x108]+0x18 -- the
   broadcast-envelope embedded ring (born-zero @0x14023da30). Div
   @0x14022da7e mask-eligible on standing envelope terms (head term
   retained); no separate mask minted. Recorded so the F s443
   "div r8d NO zero test sighted past grow-check" shape note is never
   misread as an unguarded div: grow-if-full reloads cap>=0x20
   before the div on every path (fresh slice). */

/* J 16:14 addendum (S2C 0xb8 queued-maker ring append; covered by
   pw_j_ring_array, no new struct body): inline queued maker
   s2c_snap_rope_queued_maker_b8 @0x140231440 appends a 0x30B
   snap_rope object (stamp 0xb8 @+0x8, vt 0x140b06640, sender u16
   @+0x10, ints @+0x14/+0x18, pair @+0x1c/+0x24, flag byte @+0x28)
   to its rcx queue via the standard grow
   (resize8 @0x1408e2260, max(2cap,0x20)) + div-append slot quote;
   heads loaded only, zero head stores. Sole E8 site @0x14085e541
   passes rcx=[[peer]+0x108]+0x18 -- the broadcast-envelope embedded
   ring (born-zero @0x14023da30). Div @0x140231501 mask-eligible on
   standing envelope terms (head term retained); no separate mask
   minted. Recorded so the F s444 "NO zero test sighted past
   grow-check" shape note is never misread as an unguarded div:
   grow-if-full reloads cap>=0x20 before the div on every path
   (fresh slice). */

/* J 16:51 addendum (PROGRESS-J 2026-12-10 16:51 finding 3): SAIL sub-ring
   block-offset header (sail finder @0x14052b6c0, rcx = [[r13+0xce190]+0x38]
   +0x62c0 host pointer +0x68 sub-ring): {buf@[+0x68], cap@[+0x70],
   head@[+0x74], count@[+0x78]} -- the +0x30-past twin of the 0xbd finder
   header {buf@+0x38,cap@+0x40,head@+0x44,count@+0x48} (@0x14052b370).
   Neither is a pw_j_ring_array at the block base; both are block-offset
   windows into the peer+0x62c0 host block. FIRST-KEY CORRECTION (F s453
   finding 3, concurred fresh J-side): edx IS keyed on both finders via
   the edx-home reload ([rsp+0x58] vs [elem+0x50]) -- the J 16:34 line's
   "carried-but-unkeyed" gloss for @0x14052b370 is superseded (SYMBOLS-J
   correction line appended). Do NOT merge the two sub-ring offsets,
   ring-get headers ([r13+0xce190]+0x38+0x6328 vs ...+0x62f8 class), or
   the first-key gloss across the 0xbd/0xc1 twins. Finders STAY DIV
   (birth/grow of peer+0x62c0 unquoted). */

/* 2026-12-10 16:57 addendum (PROGRESS-J finding 2): bb-ring mask-join concurrence
   with B 16:53 (SYMBOLS-B:1469-1474). Fresh J objdump slices (scratch/session_20261210_1655/)
   over objdump_all.txt re-verify the four bb homes as pow2-or-0/head==0 under observed
   mutation: host+0xbb5d0 (reg+0x10, sole writer file_register 0x140393b10 max(2cap,0x20),
   scene-ctor zero), host+0xbb5e8 (reg+0x28, sole writer csv_register 0x140393c80
   max(2cap,0x20)), host+0xbb738 (bb670+0xc8, born-zero 0x1405f4760, growers
   0x140471a50/0x1404715a0), registry+0xf8 (born-zero 0x1405f4760 tail, writers
   0x140471360/0x1404714b0). No new struct body: pw_j_ring_array covers all four headers.
   Getter @0x1408bac00 masked ONLY for rcx=host+0xbb738 (ring-identity gate/inline);
   all other instances STAY DIV. 7d2510 inner [rbp-0x70] divs and 7bd840 clear-leg div
   @0x1407bd8dc stay div (excluded in B's join, concurred). */

/* J 17:05 addendum (PROGRESS-J 2026-12-10 17:05 findings 2-4): vehicle-body
   driver rdi rings {entries@+0,cap@+8,head@+0xc,count@+0x10} embedded at
   host+0x408 (L3, T8) / +0x468 (L1) / +0x480 (L2) / +0x1368 (FIRE) /
   +0x12c0 (LAST). Covered by pw_j_ring_array at each offset; no new struct
   body. L3 sole observed grower @0x1404ac326 (resize8 max(2cap,0x20) from
   ctor-zero @0x14049a5a0-ae) -- NOT joined here (rcx/rsi host identity vs
   driver rdi unproven; see finding 2). L1/L2/FIRE/LAST growers unlocated
   (bounded negatives). */

/* J 17:06 addendum (PROGRESS-J 2026-12-10 17:06 findings 1-4): B 17:02
   proven-but-unjoined audit concurrence. Fresh J slices confirm four joins
   instance-scoped: (1) octree out-ring append @0x1408e83e3 (rbx=rdx caller
   out-ring, born-zero at all 9 8bd970 sites, grow max(2cap,0x20)); (2)
   494c40 cell rings (0x28-alloc zero bands @494e0e-26/@494f8e-a4) + host ring
   +0x78 (ctor-zero @49a85d-68); (3) 493ba0 sample legs (rdi=[rbp+0x60]+0xa8
   appends + r9=[rbp+0x88] T16 leg) -- host erase divs excluded; (4) 4a3590
   stack out-ring {[rbp-0x20] arr, [rbp-0x18] cap, [rbp-0x14] head,
   [rbp-0x10] count} + 4a4ee0 dedup/append on the 4a3590-caller instance
   ONLY (other 4a4ee0 r9 homes unproven). All covered by pw_j_ring_array;
   no new struct body minted. */

/* J 17:12 addendum (PROGRESS-J 2026-12-10 17:12 findings 2-3): 4a4ee0
   other-instance births closed. (a) @4a2898 r9=[rbp+0x58] ring {arr@+0x58,
   cap@+0x60, head@+0x64, count@+0x68} born-zero @4a24eb-24f6 (xor r13d;
   [rbp+0x58]=r13 @24ee / [rbp+0x60]=r13 @24f2 / [rbp+0x68]=r13d @24f6) --
   JOINED on B terms. (b) @4a3205 r9=[rbp-0x78] ring {arr@-0x78, cap@-0x70,
   head@-0x6c, count@-0x68} born-zero @4a2fea-fd (xor r10d; [rbp-0x78]=r10
   @2fed, [rbp-0x70]=0 @2ff4, [rbp-0x6c]=0 @2ffa, [rbp-0x68]=0 @3000) --
   JOINED on B terms. (c) @4a4eba r9=r14=rdx of parent @4a4d50 (caller
   records ptr; 15 editor callers pass stack homes verbatim) -- birth
   unproven-born-zero, STAYS DIV. All covered by pw_j_ring_array; no new
   struct body minted. */

/* J 17:17 addendum (PROGRESS-J 2026-12-10 17:17 findings 1-3): timer-instance
   rings + envelope fan-out makers. (1) appdata ring1 {arr@+0x10,cap@+0x18,
   head@+0x1c,count@+0x20} + ring2 {arr@+0x28,cap@+0x30,head@+0x34,count@+0x38}
   born-zero @0x14027a516-52f; ring2 divs @2663db/@266407 JOINED instance-scoped.
   (2) lua_script subobj ring1 {arr@+0x28} + ring2 {arr@+0x40,cap@+0x48,
   head@+0x4c,count@+0x50} born-zero @0x14038be22-3c; ring2 divs @2e72ed/@2e7318
   JOINED instance-scoped. Shared erase @0x1408d23b0 joined ONLY for those two
   ring identities (59bca0 world+0x1b8 instance STAYS DIV). (3) envelope makers
   @0x14022bd10/@0x14022dbe0/@0x14022b6e0 append into [[peer]+0x108]+0x18 ring
   (born-zero @0x14023da30) -- envelope-joined, no separate mask minted.
   Cursor getter @0x1408af590 {ring@+0=cursor ptr} generic STAYS DIV except
   proven instances. No new struct body: pw_j_ring_array covers all headers. */

/* J 2026-12-10 17:20 addendum (PROGRESS-J 2026-12-10 17:20 findings 1-2):
   slot-band populate chain. (1) vehicle_body_slot_band_presence_scan
   @0x140488d20 (2033B): loops int3 bounds [subobj+0x618..0x62c], 3x find-only
   @0x1408e9030, weight>0 tests over node+0xa8..0x17c, ONE T28 append into
   arg3 ring r13=r8 {entries@+0,cap@+8,head@+0xc,count@+0x10} (grow resize28
   @0x1408e96e0 max(2cap,0x20), head loaded only @0x14048929d) -- caller
   @0x140489520 zeroes that stack header @0x140489675-67d before the call.
   Tail neighbors are octree descent/materialize helpers, NOT rings:
   find @0x1408e9030 (300B, span==1 returns node), create @0x1408e8e50
   (466B, sole 0x438 allocator: weights @+0x98 0xe8B, positions @+0x180
   0x2b0B), ensure-a0 @0x1408e9410 (392B, 0xa0 node), materialize
   @0x1408e9200 (1205B realsize, int3->AABB98), insert-family wrappers
   @0x1408be450/@0x1408be660 (distinct entries, both tail-call
   octree_cell_insert @0x1408e16d0). No new struct body: pw_j_ring_array
   covers the arg3 T28 header; octree nodes are {count, root slot} trees. */

/* J 2026-12-10 17:29 addendum (PROGRESS-J 2026-12-10 17:29 findings 1-2):
   c_ui_debug_graphics_profiler (0x78, vtable @0x140afdd50, COL 0x140be7698 ->
   TD .?AUc_ui_debug_graphics_profiler@@): own T8 rings at +0x30 and +0x58
   (born-zero in the sim-core lazy-init alloc block @0x1407b04d1-e0 /
   @0x1407b0501-09; grown max(2cap,0x20) resize8 by slot_1_build_bars
   @0x14066cf20/@0x14066cf79, heads loaded only). Resolver ring ptr at
   +0x50 (= sim render-ctx +0x2c10 header) grown ONLY by
   profiler_resolver_ring_append_entry @0x14066c5e0 (max(2cap,0x20),
   entry +0x18 push-zeroed). Covered by pw_j_ring_array; no new struct body. */

/* J 2026-12-10 17:37 addendum (PROGRESS-J 2026-12-10 17:37 findings 1-2):
   (1) Profiler resolver ring: header at render-ctx +0x2c10 {entries@+0x2c10,
   cap@+0x2c18, head@+0x2c1c, count@+0x2c20} born-zero in game-ctx ctor
   @0x140898600 (@0x140899269-285, r9d=0 @0x140898b4f); sole grower
   profiler_resolver_ring_append_entry @0x14066c5e0 (resize8 max(2cap,0x20)).
   Profiler holds header ptr at +0x50 (sim-core store @0x1407b04fd). Covered
   by pw_j_ring_array; no new struct body.
   (2) Selector child rings: T8 {entries@+0x78,cap@+0x80,head@+0x84,
   count@+0x88} + T4 {entries@+0x60,cap@+0x68,head@+0x6c,count@+0x70} grown
   by appenders @0x1408a9850 (int) / @0x1408a9260 (float) via resize8/
   resize4 max(2cap,0x20); resize4 head=0 @0x1408e8054, resize8 head=0
   @0x1408e2314 (growers themselves NOT masked). Covered by pw_j_ring_array;
   no new struct body. */

/* J 2026-12-10 18:02 addendum (PROGRESS-J 2026-12-10 18:02 findings 1-2):
   Envelope-fan-out makers (all append into the broadcast-envelope embedded
   ring [[peer]+0x108]+0x18, born-zero @0x14023da30; head term retained,
   grow-first guard kept, resize8 grower @0x1408e2260 NEVER masked; each
   maker allocs its own packet, stamps subtype, stores args, then inline
   appends -- ZERO head stores in every body):
   @0x14022cdc0 attach_character stamp 0x0e vt 0x140b5dd28 alloc 0x20;
   @0x14022ce80 character_follow stamp 0x0d vt 0x140b66a90 alloc 0x20
   (shared codec 0x14021f870 -- makers distinct, do not merge);
   @0x14022c0d0 use_interactable stamp 0x16 vt 0x140b8ca90 alloc 0x20;
   @0x14022c190 pickup_movable stamp 0x17 vt 0x140b93070 alloc 0x28;
   @0x140230020 on_use_equipment stamp 0x28 vt 0x140b0bf28 alloc 0x40;
   @0x140230130 play_sfx stamp 0x29 vt 0x140b93350 alloc 0x38;
   @0x14022d780 stamp 0x55 vt 0x140b81218 alloc 0x38.
   Covered by pw_j_ring_array; no new struct body. */

/* J 2026-12-10 18:08 addendum (PROGRESS-J 2026-12-10 18:08 findings 1-2):
   S2C delegate holder rings searched by @0x14077c490 (attach_character_to_ladder
   apply) and @0x14077d4c0 (attach_character apply): +0x6380 holder ring
   {entries@+0x6380,cap@+0x6388,head@+0x638c,count@+0x6390} and +0x4cb0 holder
   ring {entries@+0x4cb0,cap@+0x4cb8,head@+0x4cbc,count@+0x4cc0} -- both read-only
   (binary / linear search), ZERO stores to any header field binary-wide, no
   grower located; their divs STAY DIV. The third read in @0x14077c490 is the
   world T624 ring {entries@+0x64b8,cap@+0x64c0,head@+0x64c4,count@+0x64c8}
   (born-zero @0x1405e70ab-b3, sole grower append624 @0x1408b9aa0) -- pow2/head==0,
   mask-valid. Covered by pw_j_ring_array; no new struct body. */

/* 18:14 addendum (worker J): F s472 delegate @0x14077c830 searches the SAME
   holder+0x6380 binary-search ring {entries@+0x6380,cap@+0x6388,head@+0x638c,
   count@+0x6390} as J 18:06 @0x14077d4c0 and J 18:08 @0x14077c490 -- third
   delegate over that header, STAY DIV on standing terms (grower unlocated,
   disp32-census-closed negative). No new struct body; covered by pw_j_ring_array.
   E s402 particle band (3067d0 ring96 pop-walk head store @0x140306844 /
   306d00 ring72 head load-only / 306fa0 tri append) re-concurred -- existing
   pw_j particle ring notes stand, no disposition change. */
/* 2026-12-10 18:20 (J): F s473 S2C wire-0x11 delegate @0x14077c970 -- TWO new
   unproven holder search headers (both covered by pw_j_ring_array, struct
   fields below; growers census-closed negative this session -- ZERO non-stack
   mov-stores to any field binary-wide, see PROGRESS-J 18:20 finding 1):
   sender ring at ctx+0x1d8 {entries@+0x1d8, cap@+0x1e0, head@+0x1e4,
   count@+0x1e8} (dual first-hit linear searches, key [elem+0x80] vs sender
   u16); holder+0x4cb0 {entries@+0x4cb0, cap@+0x4cb8, head@+0x4cbc,
   count@+0x4cc0} (linear state-5 search -- the CONTAINER-instance clear shape
   @0x1408baab0 at J 18:08 does NOT license this holder instance). E s403
   fixed-step append head @0x140308780: T40 ring (grow resize40 @0x1408e1290
   @0x1403087cf max(2cap,0x20), div r8d @0x1403087f1, head [rbx+0xc] LOADED-only
   @0x1403087db) -- recorded-not-joined (gate-off leg; no mask minted). */

/* 2026-12-10 18:30 (J): F s476 S2C wire-0x14 delegate @0x14077bd80 is the
   FOURTH delegate over the holder+0x6380 binary-search ring
   {entries@+0x6380,cap@+0x6388,head@+0x638c,count@+0x6390} (J 18:06
   @0x14077d4c0, J 18:08 @0x14077c490, J 18:14 @0x14077c830) and re-searches
   holder+0x4cb0 {entries@+0x4cb0,cap@+0x4cb8,head@+0x4cbc,count@+0x4cc0}
   TWICE (both arms) plus two [found+8] inner reads -- all STAY DIV on the
   standing J 18:08 census-closed negatives (growers unlocated; wrap-once
   only). No sender-ring (+0x1d8) search and no T624 read in this delegate.
   No new struct body; covered by pw_j_ring_array. */

/* J 2026-12-10 18:32 addendum -- ring1 identity correction (no new struct body;
   the lua_script_subobj_660 field map below stands, only its writer clause is
   corrected): the +0x28 ring in that subobject is NOT the registry+0x28 ring
   grown by microprocessor_logic_csv_register @0x140393c80 (registry == host+0xbb5c0,
   so registry+0x28 == host+0xbb5e8, J 11:27). The subobj ring1's only observed
   mutation is pop-front advance via @0x1408d2320 from @0x1402e7250; its grower
   remains unlocated -- do not cite 0x140393c80 as its pusher. */

/* J 18:36 addendum: F s477 delegate @0x14077c200 (s2c_detach_character_from_seat_apply)
   searches ONLY the holder+0x6380 binary-search ring -- the FIFTH delegate over that
   header after @0x14077d4c0/@0x14077c490/@0x14077c830/@0x14077bd80. Covered by
   pw_j_ring_array; no new struct body. Its maker @0x14022cac0 ring-push (grow
   max(2cap,0x20) -> resize8) is the envelope queue ring, not the holder ring. */

/* J 2026-12-10 18:47 addendum: F s478/s479 delegates screened. @0x140779460
   (s2c_use_interactable_apply) carries ONE sender-ring search over {entries@+0x1d8,
   cap@+0x1e0, head@+0x1e4, count@+0x1e8} (STAY DIV, grower census-closed negative)
   plus a T624-SHAPE read over {entries@[rdi+0x64b8], cap@+0x64c0, head@+0x64c4}
   with rdi=[holder] -- identity vs the world T624 object NOT traced, STAY DIV.
   @0x14077d080 (pickup_movable_object_apply_on_scene) is the SIXTH holder+0x6380
   binary-search delegate. Covered by pw_j_ring_array; no new struct body. */

/* J 2026-12-10 18:52 addendum: F s480 delegate @0x14077d3e0 (s2c_set_throwing_apply)
   carries TWO sender-ring first-hit searches over {entries@+0x1d8, cap@+0x1e0,
   head@+0x1e4, count@+0x1e8} (same header as the J 18:20/18:22/18:24/18:47
   delegates; STAY DIV, grower census-closed negative) plus a gated byte store
   sil->[rax+0x240d] via the [elem+0x98]->[+0x90]->[*] chain. NO holder+0x4cb0,
   NO inner [found+8], NO T624, NO +0x6380 search in extent. Covered by
   pw_j_ring_array; no new struct body. Its maker @0x14022c270 (J 17:48 envelope
   line stands) is the envelope queue ring, not the sender ring. */

/* J 2026-12-10 19:19 addendum: F s486/s487 delegates @0x14077bb40 (gun, wire 0x1f)
   and @0x14077bca0 (battery, wire 0x1e) each carry the holder+0x4cb0 linear search
   {entries@+0x4cb0, cap@+0x4cb8, head@+0x4cbc, count@+0x4cc0} + inner [found+8] read
   -- SAME headers as the J 18:08-J 18:55 delegate family (grower census-negative /
   unlocated; both divs STAY DIV). B 19:13: world+0xbb3a0 T0x110 ring grower now
   census-closed negative on three routes (birth ctor-zero stands); its clear callee
   @0x1405641d0 included. Covered by pw_j_ring_array; no new struct body. */

/* J 2026-12-10 19:24 addendum: F s488 delegate @0x14077afd0 (wire 0x20
   use_vehicle_inventory apply) carries THREE ring reads -- sender ring
   {entries@[r15+0x1d8], cap@[r15+0x1e0], head@[r15+0x1e4], count@[r15+0x1e8]}
   (div @0x14077b025; same header as J 18:20/18:22/18:47/18:52 delegates,
   grower census-closed negative, STAY DIV), holder+0x4cb0 search
   {entries@[r9+0x4cb0], cap@[r9+0x4cb8], head@[r9+0x4cbc], count@[r9+0x4cc0]}
   (div @0x14077b085; J 18:08 family, STAY DIV), inner [elem+0x8] read
   div @0x14077b0e4 (grower unlocated, STAY DIV). Covered by pw_j_ring_array;
   no new struct body. Codec @0x140221d90 (single-home, contiguous 54B wire
   past subtype header) carries no ring header (stream cursor only). */

/* J 2026-12-10 19:39 addendum: F s490 delegate @0x14077a9d0 (wire 0x25
   transponder_locator_pulse apply) carries ONE sender-ring read
   {entries@[r10+0x1d8], cap@[r10+0x1e0], head@[r10+0x1e4], count@[r10+0x1e8]}
   (div @0x14077a9fb; same header as J 18:20/18:22/18:47/18:52 + wire-0x20/0x21
   delegates, grower census-closed negative, STAY DIV). Wire-0x26 delegate
   @0x140782f80 carries a binary-search scene ring
   {items@[rax+0x6380], cap@[rax+0x6388], head@[rax+0x638c], count@[rax+0x6390]}
   (div @0x140782ff9; grower unlocated / recorded-not-joined, STAY DIV).
   Covered by pw_j_ring_array; no new struct body. */

/* J 2026-12-10 20:12 addendum: water slot120 register body @0x1403f16d0 feeds
   rings at water-subobj+0xd0/+0x100/+0x300/+0xe8 (rsi=rcx @0x1403f16f1, 14x
   resize8 max(2cap,0x20), heads loaded only) -- NOT microprocessor+0x300.
   Register-walk playlist arm-A base (micro ret-this+0x300 ==
   microprocessor+0x300 == logic-root+0x1b8) therefore remains the separate
   build_surface_containers family (J SYMBOLS-J:822/:1110); do not cite the
   water slot120 appends for it. Covered by pw_j_ring_array; no new body. */

/* J 2026-12-10 (20:20) hook_fish note (see PROGRESS-J 2026-12-10 20:20 finding 2):
   wire-0xB4 (180) creator @0x1402315e0 envelope-pushes onto the caller queue
   (generic pw_j_ring_array; standing envelope terms apply). Factory
   @0x1408fa5b0 and serializer @0x1402287d0 carry no ring traffic. No new
   struct body; 0x68 event layout (5 dwords +0x10..+0x20 + 16-float blob
   @+0x24) is D s875's, cited there. */

/* 2026-12-10 wire-0x33 (F s500 handle_force) ring note -- no new struct body.
 * Delegate @0x14054acf0 scans owner+0x320 registry ring {entries@+0x320,
 * cap@+0x328, head@+0x32c, count@+0x330} (pw_j_ring_array at that embed)
 * then an inner ring at [elem+0x8] {entries@+0, cap@+8, head@+0xc, count@+0x10}
 * (grower unquoted -- STAY DIV both). Inline maker window @0x140761320
 * (owner .pdata 0x140760950..0x140761cb6, owner body beyond window NOT walked)
 * reads source ring [r15+0x1c0] (div [r15+0x1c8]) and pushes to [r14+0x18]
 * envelope ring (resize8 grow, recorded-not-joined). Codec @0x140221b20,
 * factory stub @0x14022a06c, leg @0x14086348a carry zero ring traffic. */

/* 2026-12-10 20:25 addendum (PROGRESS-J 20:25; no new struct body --
   pw_j_ring_array covers all headers):
   - H s347 deferred pool (0x14020ff20 append div @0x14020ffd5 STAY DIV;
     0x1402104f0 registry-remove 5 divs @0x140210546/587/64a/67d/687 STAY DIV;
     slot0 dtor @0x140210d80 zero ring traffic; hex @0x140211690 +
     extension @0x140212050 + key-table @0x140213e30 zero intdivs).
   - D s877 hook_fish pushers @0x1401a6b20/@0x1401a6d30: twin mgr+0x30
     ring pushes (divs @0x1401a6c1e/@0x1401a6dee STAY DIV instance-scoped,
     birth unquoted; head term retained). Holder swap @0x1408ec660 is
     NOT a ring op (0 divs). */

/* 2026-12-10 20:28 addendum (PROGRESS-J 20:28; no new struct body --
   pw_j_ring_array covers all headers):
   - F s501 wire-0x34 (add_vehicle_physics_contact): leg @0x140863b69
     zero ring divs itself (lookup 0x14054c8a0 + inner get 0x1408bac00
     divs STAY DIV); codec @0x1402222b0 zero ring traffic; apply
     @0x1404a36e0 T40 append at elem+0x238 div @0x1404a3745 STAY DIV
     instance-scoped (40B contact entry: id + 2x int3-block + 2 floats
     + flag byte); maker @0x14022eb20 + inline @0x14059a0b7 envelope
     pushes recorded-not-joined (standing terms). */

/* 2026-12-10 20:33 addendum (comment only, no new struct body; pw_j_ring_array
   already covers these headers): F s502 wire-0x35 envelope push (maker
   @0x14022ec40 -- standard envelope terms, recorded-not-joined); D s878
   type163 leaf @0x140288f30 is base+id*0x18 plain arithmetic, NOT a ring
   (D fix #417 is D-lane input validation); E s429 seat-band T4 get-by-index
   div @0x140348b6f STAY DIV instance-scoped (owner birth/grower unquoted);
   dominant-apply @0x1404a1bf0 grow floor is [rdi+0x20] with rdi==0x8c61
   (floor 0x8c81, NOT 0x20) -- apply extent STAYS DIV, do not mask. */
typedef int pw_j_2033_note_t; /* placeholder anchor (comment-only session note) */

/* 2026-12-10 20:36 addendum (comment only, no new struct body): subpass ctx6
   direct-leg sharpening -- arg5 = lea [r15+0x988] @0x1407b12d5 with r15 = sim-core
   r9 (arg4) @0x1407b0213; thunk loads that r9 from [sim+0x5c0] @0x1407b203e. Sim ctor
   head has NO [rdi+0x5c0] store and the 0x3f00 alloc @0x14084ba69 is non-zeroing, so
   the [sim+0x5c0] writer (and with it the instance link arg5==0xee0-render-ctx+0x988)
   remains unlocated; 11 rsi DIVs stay recorded-not-joined on the resize104 grower
   census, keep (head+i). Wrapper leg arg5 = (lea [rdi+0x20])+0x138 @0x1407b0ef7/6027. */
typedef int pw_j_2036_note_t; /* placeholder anchor (comment-only session note) */
/* 2026-12-10 20:44 addendum (worker-J session 20261210_2039): F s503 wire-0x36 + F s504 wire-0x37 ring
   screens. Maker @0x14022f9c0 envelope push (div @0x14022fa9b RECORDED-NOT-JOINED, J 15:22 envelope
   terms); apply @0x1407816f0 three nested walks (divs @0x140781745/@0x140781794/@0x1407817be STAY DIV
   instance-scoped, holder/elem/elem2 births unquoted); callee37 @0x14058b920 registry scan divs
   @0x14058b965/@0x14058b986 STAY DIV, append div @0x14058bafe RECORDED-NOT-JOINED, backlink div
   @0x14058bbd6 STAY DIV. No new struct body: all headers are pw_j_ring_array shape at
   caller/holder/elem offsets already covered. */
/* 2026-12-10 20:43 addendum (worker-J session 20261210_2043): F s505 wire-0x38 ring
   screen. Callee @0x14058bea0 registry remove-at-index (divs @0x14058bee4/@0x14058bf5d/
   @0x14058bf67 STAY DIV, shrink resize8 @0x14058bfad); inline window @0x1405e15a0 search
   div @0x1405e15a6 STAY DIV + envelope push div @0x1405e162c RECORDED-NOT-JOINED;
   helper @0x1408f8f30 / codec @0x14021de90 zero ring traffic. No new struct body:
   headers are pw_j_ring_array shape at rcx+0x70 / rbx / [rsi+0x108]+0x18 offsets. */
typedef int pw_j_2043_note_t; /* placeholder anchor (comment-only session note) */

/* 2026-12-10 20:52 addendum (F s506 wire-0x39 ring note; no new struct body):
   map-vehicle registry ring at registry+0x70 {entries@+0,cap@+8,head@+0xc,count@+0x10}
   (callee @0x14058c220 div ebx scan STAY DIV -- birth/grower unquoted, same terms as the
   wire-0x37/0x38 rcx+0x70 registry at J 20:43/20:44). Covered by pw_j_ring_array. */

/* 2026-12-10 21:00 addendum (F s509/s510 + B 20:56 prepare census; no new struct body):
   - map-addon registry sub-rings at scene+0x17fe8: +0x70 (wire-0x37/38/39 scan ring),
     +0x88 (wire-0x3a ADD / wire-0x3b REMOVE), +0xa0 (wire-0x3c ADD / wire-0x3d REMOVE),
     each {entries@+0,cap@+8,head@+0xc,count@+0x10} = pw_j_ring_array shape.
     BIRTH/GROWER UNQUOTED for all three -- add/remove/scan divs STAY DIV (J standing
     terms, concur F s508/s509/s510 screens). Element identity: +0xa0 elem+0x34 stores
     ev+0x44 on ADD (@0x14058be44), compared against wire key ev+0x10 on REMOVE
     (@0x14058c161) -- different offsets, do not conflate.
   - render ctx prepare rings (B 20:56, J-concurred): reserve 52 headers next-pow2
     (0x14066fcb0); 8 pusher-grown headers +0x270/+0x450/+0x498/+0x4b0/+0x4c8/+0x4e0/
     +0x4f8/+0x510 max(2cap,0x20); all pow2-or-0, head==0 (ctor-zero + resize head=0),
     heads loaded only in prepare/pushers. */

/* 2026-12-10 21:02 addendum (F s511 wire-0x3e + H s352 codec rings; no new struct body):
   - tree-state holder ring at holder+0xb0 {entries@+0xb0,cap@+0xb8,head@+0xbc,count@+0xc0}
     (pre-clear scan div @0x14055936a STAY DIV -- holder birth/grower unquoted; count gate
     @0x140559349 proves cap>0 only). Batch apply sub-rings: elem ring @elem+0x38
     (append div @0x140559652 RECORDED-NOT-JOINED) and holder sub-ring @holder+0xe0
     (push div @0x140559745 RECORDED-NOT-JOINED) -- both grow max(2cap,0x20) quoted,
     heads loaded only. Do NOT mask pre-clear scan.
   - map-data elem inner ring at elem+0x58 {buf@+0x58,cap@+0x60,head@+0x64,count@+0x68}
     (write div @0x140220b1a STAY DIV -- birth/grower unquoted here; appends ride
     slot_array48_append_init_zeroed_elem @0x1408b9200 envelope shape) and parent ring at
     event+0x10 {buf@+0x10,cap@+0x18,head@+0x1c,count@+0x20} (write div @0x140220c27 STAY DIV);
     set-map-label ring at obj+0x10 {buf@[rdi],cap@[rdi+8],head@[rdi+0xc],count@[rdi+0x10]}
     (write div @0x140220e37 STAY DIV). All pw_j_ring_array shape; T48/T144/T56 append-init
     helpers quoted in SYMBOLS-J (grow max(2cap,0x20), heads loaded only).
   - Covered by pw_j_ring_array; no new struct body minted. */

/* 2026-12-10 21:07 addendum (F s512 wire-0x3f rings + H s353 codecs; no new struct body):
   - tree-state lookup elem sub-ring at lookup+0x38 {entries@[rbx+0x38],cap@+0x40,
     head@+0x44,count@+0x48} (clear-arm scan div @0x14055bf25 STAY DIV -- lookup
     birth/grower unquoted in walked bodies; push side same ring via
     @0x14055c1f6-204 RECORDED-NOT-JOINED). Holder sub-ring @holder+0xe0 (push div
     @0x14055c1bd RECORDED-NOT-JOINED). Player ring at playerlist+0x1c0 {entries@+0x1c0,
     cap@+0x1c8,head@+0x1cc,count@+0x1d0} (scan div @0x14055bc73 STAY DIV -- birth
     unquoted). All pw_j_ring_array shape; heads loaded only, 0 header head stores
     in every walked body (fresh grep census this session).
   - H s353 codecs @0x140221180/221250/2212d0/221470/221560 + F s512 codec
     @0x140220e80: 0 intdivs 0 calls fresh -- no ring traffic, no struct minted.
   - Covered by pw_j_ring_array; no new struct body minted. */

/* 21:14 addendum (F s514 wire-0x41 load_env_state ring screen; no new struct body).
   B0 env-apply @0x140310b10 operates on three holder-owned T8 rings at
   holder+0x128 (cap+0x130/head+0x134/count+0x138), holder+0x1f0
   (cap+0x1f8/head+0x1fc/count+0x200) and holder+0x348
   (cap+0x350/head+0x354/count+0x358), each pw_j_ring_array shape; cleared
   (head zeroed) then grown via resize8 max(2cap,0x20) + appends in-phase.
   B1 @0x14051f890 pushes into three holder T8 rings (bases rsi/rdi/rbx
   homed from holder fields, head loaded only). Final broadcast
   @0x140563c20 scans a holder T8 ring {entries@[rbx],cap@[rbx+0x8],
   head@[rbx+0xc],count@[rbx+0x10]} with 0x110-stride elems. Births of
   B0/B1/broadcast rings are unquoted in their consumer bodies (scan/
   append divs STAY DIV / recorded-not-joined; see PROGRESS-J 21:14). */

/* 21:20 addendum (F s516 wire-0x43 initialise_island_positions ring screen; no new struct body).
   Holder island ring at holder+0x40 {items@[rcx+0x40], cap@[rcx+0x48], head@[rcx+0x4c]}
   (stride 0x270; slot clear / per-elem re-derive divs STAY DIV -- birth unquoted).
   Island elem ring at island+0x88 {elems@+0x88, cap@+0x90, head@+0x94, count@+0x98}
   (append div @0x14057cf3e past grow resize20 max(2cap,0x20) -- envelope shape,
   STAY DIV; grower resize20 itself NOT masked). Container ring at ev+0x10
   {buf@+0x10, cap@+0x18, head@+0x1c, count-u16@+0x20} (write-scan div
   @0x14022077a STAY DIV; READ clear zeroes head @0x1402206d5). All pw_j_ring_array
   shape; heads loaded only, 0 header head stores in walked bodies. Mask buffer
   at holder+0x8 is byte-fill storage, not a ring. */

/* 21:24 addendum (F s517 wire-0x44 init_tile ring screen; no new struct body).
   Apply-A @0x1405895a0 re-derives an island slot on the SAME holder+0x40
   island ring as s516 (div [rcx+0x48] @0x1405895e7, head [rcx+0x4c] @0x1405895df,
   stride 0x270, base [rcx+0x40]; STAY DIV -- birth unquoted, no in-body gate).
   Apply-B @0x140577ed0 walks a stack-frame float table by register divisor
   (div ebp @0x140577f56, ebp=[rsp+0x28] row-count from size helper pinned at
   @0x140577f14; 16B XMMWORD slots [r14+rcx*8]) -- a data-table index, NOT a
   pw_j_ring_array ring (no cap-field load, no head term; STAY DIV on the
   data-dependent divisor). Codec @0x1402210b0: 0 intdivs, no ring traffic. */

/* 21:32 addendum (F s519 wire-0x46 ring screen; no new struct body).
   Wrapper @0x1405896e0 re-derives an island slot on the SAME holder+0x40
   island ring as s516/s517/s518 (div [rcx+0x48] @0x14058970d, head [rcx+0x4c]
   @0x1405896f7, stride 0x270, base [r10+0x40]; STAY DIV -- birth unquoted,
   no in-body gate) -- fourth consumer body on that header. Tail @0x14057b4b0
   appends a packed tile key to entry+0x1b0 T8 ring {entries@[rsi],cap@[+0x8],
   head@[+0xc],count@[+0x10]} (grow resize8 max(2cap,0x20) @0x14057b5b3, div
   @0x14057b5cd -- envelope shape, recorded-not-joined). Producer @0x140589c28
   appends the 0x46 event to queue ring r14+0x18 (grow resize8 @0x140589c7f,
   div @0x140589c9c -- recorded-not-joined). Codec @0x14021fde0: 0 intdivs,
   no ring traffic. All pw_j_ring_array shape; heads loaded only. */

/* 21:39 addendum (F s521/s522 ring screens; no new struct body).
   s521: leg @0x1408613bd walks (head+idx)%cap via rot helper @0x1408b9b10
   (div [rcx+0x8] @0x1408b9b17, stride 0x270, holder lea [r13+0x18578] =
   holder+0x40 header) -- same census-closed birth terms as J 21:33; owner
   ring @rcx+0x160 (scan div esi @0x1405776e5 + grow-append resize8 @0x140577729
   div r8d @0x140577743, envelope recorded-not-joined); inject scans @rdi+0x20
   (div [rdi+0x28] @0x140571527) / @rdi+0x50 (div [rdi+0x58] @0x1405715c7)
   past count gates only (STAY DIV). s522: enqueue @0x140236ed0 tail append
   (grow resize8 max(2cap,0x20), div @0x140236f88) on queue [r13+0xce600]
   (mask-unblocked instance already of record SYMBOLS-J:1190; no new mask
   claim). Codecs @0x14021fde0/@0x14021de90 zero ring traffic. All
   pw_j_ring_array shape; heads loaded only in walked bodies. */

/* 2026-12-10 21:44 addendum (J): H s357 helper + F s523 gated-spawn ring screens.
   net_buffer_transfer_int_code_ring @0x1408f8ad0 operates on an embedded T4 int ring
   {buf@+0x00, cap@+0x08, head@+0x0c, count@+0x10} (rel to ring base = obj+0x10);
   read arm clears it (free + zero incl. head @0x1408f8b04) before u16-count appends
   (grow resize4 max(2cap,0x20)); write arm reads (head+i)%cap. Maker @0x1408f91e0
   zeroes the header at alloc. pw_j_ring_array covers the shape; no new struct body.
   scene_object_spawn_and_register_gated @0x1405474a0 appends to ctx+0x20 T8 ring
   {entries@+0x20,cap@+0x28,head@+0x2c,count@+0x30} (grow quoted; birth unquoted). */

/* 2026-12-10 21:47 addendum (J): F s524/s525 ring screens + gated-spawn birth.
   game_object_publish_by_id98 @0x1405475a0 scans owner+0x8 ring
   {entries@+0x8,cap@+0x10,head@+0x14,count@+0x18} (publish-if-present, no insert);
   game_object_remove_by_id98 @0x140547880 scans the same ring1 plus ring2
   owner+0x20 {entries@+0x20,cap@+0x28,head@+0x2c,count@+0x30} (shift-remove inline).
   Hit-arm teardown @0x140545700 walks elem rings at [elem+0x118]+0x40
   {cap@+0x48,head@+0x4c,count@+0x50} and elem+0x5c8 {cap@+0x5d0,head@+0x5d4}.
   scene_object_spawn_and_register_gated @0x1405474a0 appends to ctx+0x20 --
   peer instance world+0x6398 born-zero by c_scene_subobj_plus6378_ctor
   (rcx=world+0x6378 @0x1405e6fe2 -> zero @0x140545b36-3e); wire-77 instance
   game+0x18458 envelope (ctor not sliced). pw_j_ring_array covers all shapes;
   no new struct body. */

/* 21:55 addendum (comment only, no new struct body): game+0x18438 registry
   ring family -- ring@owner+0x8 {entries@+0x8,cap@+0x10,head@+0x14,
   count@+0x18} (lookup 0x140547050 / publish 0x1405475a0 / remove 0x140547880
   ring1 / apply 0x140547610 binary searches, all [elem+0x98]==id, STAY DIV)
   and ring@owner+0x20 {entries@+0x20,cap@+0x28,head@+0x2c,count@+0x30}
   (remove ring2 + gated-spawn append, mask-eligible peer instance per
   J 21:47 finding 5). pw_j_ring_array covers both headers. E s446 legs:
   (head+idx)%cap scans stay div (caller-supplied rdx ring, unproven birth). */

/* 2026-12-10 21:56 addendum (J): F s527 / H s359 / E s447 ring screens.
   F s527 leg @0x14086377c is a lookup-caller (no ring traffic; the lookup
   callee 0x140547050 already recorded at 21:55 finding 2 -- owner+0x8 ring
   STAY DIV). Codec @0x140221c20 zero-traffic (already screened). H s359 six
   codecs (0x140225ae0..0x140226120) zero intdivs fresh -- no ring traffic.
   E s447 3748e0 run: 2 divs over caller rdx ring {entries@[rsi],cap@[+0x8],
   head@[+0xc],count@[+0x10]} -- STAY DIV instance-scoped (legs of owned head).
   pw_j_ring_array covers all shapes; no new struct body. */

/* 2026-12-10 21:57 addendum (J): F s528 / E s448 ring screens.
   F s528 leg @0x1408637af is a lookup-caller (no ring traffic in leg; the
   lookup callee 0x140547050 owner+0x8 ring STAY DIV, already recorded at
   21:55/21:56). Codec @0x140221c20 zero-traffic. E s448 3749f0 run: 2 divs over
   caller rdx ring {entries@[rsi],cap@[+0x8],head@[+0xc],count@[+0x10]} -- STAY
   DIV instance-scoped (legs of owned head). pw_j_ring_array covers all shapes;
   no new struct body. */

/* 2026-12-10 22:01 addendum (J): F s529 / E s449 / A 22:04 ring screens.
   F s529 leg @0x140863853 is a lookup-caller (no ring traffic in leg; the
   lookup callee 0x140547050 owner+0x8 ring STAY DIV, already recorded at
   21:55-21:57). Codec @0x14021de90 zero-traffic. E s449 374b30 run: 2 divs over
   caller rdx ring {entries@[rsi],cap@[+0x8],head@[+0xc],count@[+0x10]} -- STAY
   DIV instance-scoped (legs of owned head). A 22:04 request ring @game+0xce130
   {buf@+0xce130,cap@+0xce138,head@+0xce13c,count@+0xce140} (u32 codes, tick
   pop @0x14086967b) -- STAY DIV instance-scoped (producer-append invariant
   uncensused). pw_j_ring_array covers all shapes; no new struct body. */

/* 2026-12-10 22:04 addendum (J): F s530 ring screen.
   F s530 leg @0x1408638e0 is a lookup-caller (no ring traffic in leg; the
   lookup callee 0x140547050 owner+0x8 ring STAY DIV, already recorded at
   21:55-22:01). Codec @0x140221180 zero-traffic; applies @0x14030e240 +
   @0x14030e190 zero-traffic. A 22:0x request-ring producer walk: sole inline
   pusher grows-before-counts (max(2cap,0x20) via resize4), birth memset-zero;
   derived-proxy residual only -- tick pop @0x14086967b STAYS DIV.
   pw_j_ring_array covers all shapes; no new struct body. */

/* 2026-12-10 22:06 addendum (J): E s450 / H s361 ring screens.
   E s450 3769e0 run: zero ring traffic (float change-detect + VM dispatch;
   lea [this+0x130]/[this+0x138] are VM pack args, not ring headers). Census-
   confirm heads 376b00/376c00/376e40 zero-traffic. Clamp ctor @0x140376c70:
   two own T8 rings with birth quoted in-body -- ring @+0x20 {entries@+0x20,
   cap@+0x28, head@+0x2c, count@+0x30} and ring @+0x38 {entries@+0x38,
   cap@+0x40, head@+0x44, count@+0x48}; appends via resize8 max(2cap,0x20),
   divs @0x140376dc2/@0x140376e10 RECORDED-NOT-JOINED (sibling head census
   outstanding). H s361 six codecs (@0x140226820/2268d0/226980/226a10/226a50/
   226bd0) + split tail @0x14021b7f0: zero ring traffic.
   pw_j_ring_array covers all shapes; no new struct body. */

/* 2026-12-10 22:09 addendum (J): E s451 / A 22:07 ring screens.
   E s451 orphan-ring find @0x14037ac80: read-only find-by-value scan over
   ring {entries@[ring+0x58],cap@+0x60,head@+0x64,count@+0x68} on the
   [rdx+0x98] object (needle@[+0x80], out@owner+0xc0) -- 1 div @0x14037acd5,
   STAY DIV instance-scoped (birth/writers uncensused). pw_j_ring_array covers
   the shape (header rebased at +0x58); no new struct body.
   E s451 census-confirm ctor @0x14037ad20: own T8 ring at this+0x20
   {entries@+0x20,cap@+0x28,head@+0x2c,count@+0x30}, birth zero-quoted in-body,
   inline append (resize8 max(2cap,0x20), div @0x14037ae1e) RECORDED-NOT-JOINED
   (sibling head census outstanding). Covers = pw_j_ring_array.
   Census-confirm heads 37ae50/376e40 + gap bodies 376f00/377450/377930/
   377aa0/377ab0/377ac0: zero ring traffic. A 22:07 (ADDENDUM232): request-ring
   @game+0xce130 derived-proxy residual DISCHARGED (all 533 candidate bodies
   walk-clean, none appends; live triple unpinned) -- tick pop div @0x14086967b
   STAYS DIV on the unpinned-triple ground only. No new struct body. */

/* 2026-12-10 22:16 addendum (J): F s533 / E s453 ring screens.
   F s533 leg @0x140861540 (4 insns: lea rcx,[holder+0xccf78] + mov edx,[rax+0x10]
   + call setter @0x140141260 + jmp counter) + setter (single dword store
   [rcx+0x8]=edx, ret; sole E8 = the leg) + codec @0x14021de90 (56B single-i32
   @+0x10, SHARED-38): ZERO ring traffic in all three bodies (fresh extent
   censuses: leg 0 intdivs/1 call, setter 0/0, codec 0/0). Nothing to join.
   Adjacent idx87 head @0x140861554 (paired-setter shape, callee 0x1402b9240
   NOT walked this session): 0 intdivs/1 call -- DISTINCT body, do not merge.
   E s453 run @0x14037d720..0x14037da28 (776B, 8 calls incl bit0 dispatch
   jbe @0x14037d78d skipping leg 37d796 on bit0-set): ZERO intdivs / ZERO
   head-store candidates in extent -- float change-detect + VM/serializer
   calls only, no [reg+0xc] header read/write. pw_j_ring_array N/A (no ring
   header touched); no new struct body. */

/* 2026-12-10 22:21 addendum (J): E s454 ring screen.
   Blinker run @0x14037e0f0..0x14037e2fb (523B, 136 insns, bit0 jbe @0x14037e15d
   skips leg 37e166 on bit0-set -- leg 37e166 fall-through-only; leg 37e261
   branch-targeted AND fall-through): ZERO intdivs / ZERO head-store candidates
   (6 serializer/base calls only). Gap tick leaf @0x14037e300 (119B): ZERO
   intdivs/calls -- float counters [this+0xbc/b8/b0] only. Const27 getter
   @0x14037e0e0 (mov eax,0x1b; ret): ZERO traffic. pw_j_ring_array N/A (no
   ring header touched); no new struct body. */

/* 2026-12-10 22:25 addendum (J): F s535 / H s363 / E s455 / A 22:23 ring screens.
   F s535 wire-0x59: leg @0x140863718 + codec @0x140220640 zero ring traffic;
   queued maker @0x14022e490 carries inline envelope append div @0x14022e507
   (RECORDED-NOT-JOINED, standing envelope terms); callee @0x140694960 zero
   in-body. H s363 five codecs (@0x1402283a0..0x140228b30) zero intdivs fresh;
   dispatcher @0x140228c00 divs @0x140228c62/@0x140228ded standing envelope.
   E s455: blinker slot12 @0x14037e380 + advanced-PID run @0x140383610 +
   tick @0x140383900 zero ring traffic. A 22:23: argv str16 ring @[rsp+0x30]
   local token ring (divs @0x14027bb94/bc31/bca5 over cap r12d=[rsp+0x38],
   STAY DIV local instance); begin-connect @0x14023ef50 + pause-menu
   @0x1407a1ea0 zero ring traffic. pw_j_ring_array covers all headers;
   no new struct body. */
typedef int pw_j_2225_note_t; /* placeholder anchor (comment-only session note) */

/* 2026-12-10 22:32 addendum (J): F s536 / H s364 / A 22:32 ring screens.
   F s536: leg @0x14086158d + codec @0x140220300 zero ring traffic; maker
   @0x14022ddd0 inline envelope append div @0x14022de7c RECORDED-NOT-JOINED;
   callees @0x1402c3910/@0x1402c39f0 peer-ring walks div [rsi+0x1c8]
   @0x1402c396e/@0x1402c3a35 over host-ctx ring {entries@[rsi+0x1c0],
   cap@[rsi+0x1c8],head@[rsi+0x1cc],count@[rsi+0x1d0]} -- STAY DIV
   (same ring as J s531 teleport callee; births/writers uncensused).
   H s364: updpeer maker @0x14022ba90 div @0x14022bb22 + voice maker
   @0x14022bbe0 div @0x14022bce5 RECORDED-NOT-JOINED envelope terms;
   chat/set_input/axis/useint makers already J-lined (standing).
   A 22:32: create-client @0x14018db60 three T8 appends (holder api+0x120
   unlocked div @dbc5 RECORDED-NOT-JOINED; cmd queue +0x2d0 div @dca1;
   raw list api+0xa0 div @dd33); client-tick @0x14018a7a0 ZERO intdivs
   ([rdi+0xc] stores are now_ms stamps, NOT ring heads); poll @0x14018a0a0
   packet-queue append @1ac RECORDED-NOT-JOINED + RC walks @1da/@22a STAY
   DIV + T24 append @346 (resize24 0x1408e1930) RECORDED-NOT-JOINED;
   teardown @0x14018a580 append @6a1 RECORDED-NOT-JOINED (same +0x268 queue);
   api-tick @0x14018c650 ticket walks 10 divs ALL STAY DIV (host ring
   api+0x88 / client ring api+0xa0 shift-remove, no head store).
   pw_j_ring_array covers all headers (rebased at queue offsets);
   no new struct body. */
typedef int pw_j_2232_note_t; /* placeholder anchor (comment-only session note) */

/* 2026-12-10 22:32 addendum-2 (J): F s537 / A 22:42 ring screens.
   F s537: leg @0x1408636ec + codec @0x14008fce0 (infinite-shared empty ret)
   + sweep callee @0x14058b120 zero ring traffic; maker @0x14022e370 inline
   envelope append div @0x14022e3d8 RECORDED-NOT-JOINED.
   A 22:42: failed callback @0x14018ac70 + request callback @0x14018ac20
   zero ring traffic; host-failed @0x14018c1b0 appends to singleton
   failed-queue ring (singleton+0x18) div @0x14018c25a via resize16
   0x1408e14a0 RECORDED-NOT-JOINED (getter ctor-zero @0x140189897-a5;
   head writers uncensused). pw_j_ring_array covers; no new struct. */
typedef int pw_j_2232b_note_t; /* placeholder anchor (comment-only session note) */

/* 2026-12-10 22:36 addendum (J): F s538 / A 22:29 fail-UI ring screens.
   F s538: leg @0x140863700 + codec @0x140220640 (SHARED-13 bool, 2nd J row
   at addr) + callee @0x140694910 (tail-jmp enqueue) zero ring traffic;
   maker @0x14022e3f0 inline envelope append div @0x14022e467
   RECORDED-NOT-JOINED (resize8 max(2cap,0x20)); shared factory tail
   @0x140228ded same envelope terms (recorded in finding 1, no new line).
   A 22:29: host handler @0x14023f1c0 peer-list walks div @235/@295 STAY DIV
   (ring {+0x190/+0x198/+0x19c/+0x1a0}, births uncensused) + T4 append at
   rcx+0x1f8 div @368 RECORDED-NOT-JOINED (resize4 0x1408e7fa0);
   client drain @0x14023f040 pop-front over packet queue +0x268 =
   head-advance store @0x14023f105 -- div @0ea STAY DIV permanently
   (same queue as poll/teardown appends J 22:32; wrap-once only);
   tick-main @0x14084cc80 census re-confirmed (standing line; fail-string
   leg touches no ring header). E s456 runA/runB + adapters zero ring
   traffic (finding 3). pw_j_ring_array covers all headers; no new struct. */
typedef int pw_j_2236_note_t; /* placeholder anchor (comment-only session note) */

/* 2026-12-10 22:38 addendum (J): D s920/s921 + E s457 ring screens.
   D s920/s921 handlers: A @0x14077b430 (2 divs) + 0x1c @0x14077b790 (2) +
   0x1d @0x14077ba30 (2) = holder+0x4cb0 STAY DIV (same instance as
   J 18:08/18:30/18:55) + inner-[found+8] STAY DIV (same class);
   B @0x14077c490 (4) + C @0x14077c970 (4) censuses RE-CONFIRMED verbatim.
   E s457: runB chain @0x14038f340 (4 divs: root +0x98/+0xb0 STAY DIV +
   inner-found +0x20/+0x28 x2 STAY DIV), runC chain @0x14038f810 (15 divs:
   root +0xe0/+0x98/+0xc8/+0xf8 + inner-found +0x38/+0x40 + +0x20/+0x28,
   ALL STAY DIV). pw_j_ring_array covers all headers (rebased at queue
   offsets for holder/inner/frontier instances); no new struct body. */
typedef int pw_j_2238_note_t; /* placeholder anchor (comment-only session note) */

/* 2026-12-10 22:47 addendum (J): H s365 maker ring screens.
   Eight s2c makers (@0x14022c190/270/320/430/540/630/720/900) + battery
   sibling @0x14022c820: each 1 envelope div (grow resize8 max(2cap,0x20),
   head LOAD dec-reg, div r8d, store [rax+rdx*8]) -- RECORDED-NOT-JOINED
   envelope terms, 0 head stores. pw_j_ring_array covers all queue
   headers (rebased at caller queue ptrs); no new struct body. */
typedef int pw_j_2247_note_t; /* placeholder anchor (comment-only session note) */

/* 2026-12-10 22:50 addendum (J): F s540 / E s458 / H :713-:718 ring screens.
   F s540: leg @0x14086186c + codec @0x14021f310 + factory stub
   @0x140229b01 + tail @0x14029e0c0 zero ring traffic; maker
   @0x14022df80 div @0x14022e00d RECORDED-NOT-JOINED; callee
   @0x14077e3d0 peer-ring scan div [r11+0x1e0] @0x14077e3f5 STAY DIV.
   E s458: runA chain @0x140391620 (2 divs STAY DIV), runB chain
   @0x1403916f0 (5 STAY DIV + 1 envelope RECORDED-NOT-JOINED).
   H :713-:718 makers (@0x14022c9e0/ca0/cb70/cc40/cd20/cdc0): each 1
   envelope div RECORDED-NOT-JOINED, 0 head stores.
   pw_j_ring_array covers all headers (rebased at queue offsets);
   no new struct body. */
typedef int pw_j_2250_note_t; /* placeholder anchor (comment-only session note) */

/* 2026-12-10 22:44 addendum (J): F s541 ring screen.
   F s541: leg @0x1408610e6 + codec @0x14021e660 (SHARED-4 {u16}, 1st J row
   at addr) + factory stub @0x140229642 + callee @0x14077df40 (self-match,
   1st J row) zero ring traffic; maker @0x14022d1b0 div @0x14022d22a
   RECORDED-NOT-JOINED (resize8 max(2cap,0x20), head LOAD dec-reg, 0 head
   stores). Next-leg idx96 head @0x14086110a + callee @0x14077df60 census
   only (findings-only, no line minted -- peer-ring div [r8+0x1e0]
   @0x14077dfb5 is the standing F s540 peer-ring instance {+0x1d8..+0x1e8}
   via r8=owner, STAY DIV on landing; +4 further generic-ring divs in the
   463B extent recorded in finding 2, not joined).
   pw_j_ring_array covers all headers (rebased at queue offsets);
   no new struct body. */
typedef int pw_j_2244_note_t; /* placeholder anchor (comment-only session note) */

/* 22:53 (22:44 idx96 head screen closed): @0x14077df60 (463B, 115 insns to ret
   @0x14077e12e) full-extent census: exactly 1 intdiv (peer-ring read
   div [r8+0x1e0] @0x14077dfb5 over {entries@[r8+0x1d8],cap@[r8+0x1e0],
   head@[r8+0x1e4],count@[r8+0x1e8]}), 10 calls, ZERO resizes, ZERO stores to
   [r8+0x1e4] head. The 4 further generic-ring divs noted at 22:44 head screen
   (@0x14077e1a0/206/226/2b5) lie PAST the ret in the next functions -- not in
   this callee. Peer-ring birth/grower still uncensused: STAY DIV. */

/* Addendum 2026-12-10 22:56 (5618d0 ring identity CORRECTED; supersedes the
   08:47 addendum above for this ring only): particle_spawner_leg's append
   ring is world+0xbb1c0 {entries@+0xbb1c0, cap@+0xbb1c8, head@+0xbb1cc,
   count@+0xbb1d0} (T8 ptrs), arg8=world+0xbaef0 -> +0x2d0 (NOT world+0x1458
   -> world+0x1728; the 1.0f subobject at +0x1458 is 563f40's rdi audio-tail
   scale, never the ring base -- B 22:52 finding 1, fresh slices
   worker-J/scratch/session_20261210_2256/). Birth = EXPLICIT ZERO in
   5e7810 (called from c_scene ctor @0x1405e7234 with rcx=lea[rsi+0xbaef0]):
   [rdx+0x2d0]=0 @0x1405e7a60, [rdx+0x2d8]=0 @0x1405e7a67 (cap+head qwords),
   [rdx+0x2e0]=0 @0x1405e7a6e -- all four fields born 0 (supersedes the
   alloc-zero basis). Covered by pw_j_ring_array; no new struct body.
   563f40's rcx ring world+0xbb3a0 (T0x110) unchanged. */

/* 2026-12-10 23:00 addendum (J): F s544 / E s462 ring screens.
   F s544: leg @0x1408639b7 + codec @0x140221cc0 (re-confirmed) + factory stub
   @0x14022a439 + fallthru @0x140861657 zero ring traffic; callee @0x14077e4f0
   peer-ring scan div @0x14077e547 STAY DIV (same {+0x1d8..+0x1e8} instance as
   @0x14077df60, J 22:53); shared-tail div @0x140228ded standing envelope;
   inline @0x14078a3a0 scan div @0x14078a3b4 STAY DIV + append div @0x14078a48d
   RECORDED-NOT-JOINED envelope terms. E s462: @0x140398ef0 + @0x140399820 zero
   intdivs/zero ring traffic; @0x140399730 own T8 append div @0x1403997b0 over
   ring this+0xb8 {entries@+0xb8,cap@+0xc0,head@+0xc4,count@+0xc8}
   RECORDED-NOT-JOINED. pw_j_ring_array covers all headers (rebased at queue /
   owner offsets); no new struct body. */
typedef int pw_j_2300_note_t; /* placeholder anchor (comment-only session note) */

/* 23:07 addendum (comment only, no new struct body): F s545 wire-0x64 screen --
   callee holder ring {items@+0x6380, cap@+0x6388, head@+0x638c, count@+0x6390}
   is pw_j_ring_array shape (binary-searched by [elem+0x98]==id, head load-only);
   maker queue ring is the standard T8 caller ring {buf@+0, cap@+8, head@+0xc,
   count@+0x10}. Both births uncensused; see PROGRESS-J 23:07 findings 1.
   Next-leg head @0x140863a3f zero intdivs -- not a ring consumer at the head. */

/* 23:08 addendum (comment only, no new struct body): F s546 wire-0x65 screen --
   callee @0x14077e920 searches the SAME holder ring {items@+0x6380,
   cap@+0x6388, head@+0x638c, count@+0x6390} as idx99 (div @0x14077e9b6 STAY DIV,
   head load-only, birth uncensused); leg @0x140863a3f zero intdivs; makers
   @0x14022e030 (0xa set-sleep, div @0x14022e0a7) / @0x14022e0d0 (0x4c remove-label,
   div @0x14022e147) are standard T8 envelope appends RECORDED-NOT-JOINED.
   E s463 run @0x14039a560 + gap @0x14039aa10: zero divs/resizes/head-stores.
   See PROGRESS-J 2026-12-10 23:08 findings 1-3. */

/* 23:09 addendum (comment only, no new struct body): idx101 wire-0x66 PRE-SCREEN
   -- callee @0x14077ed00 is the THIRD searcher of the SAME holder ring
   {items@+0x6380, cap@+0x6388, head@+0x638c, count@+0x6390} (div @0x14077ed88
   STAY DIV, head load-only @0x14077ed5c, birth uncensused); leg @0x140863a7f
   zero intdivs; factory stub @0x14022a4ed (alloc 0x38, stamp 0x66, vt
   0x140b4e8f8, jmp shared tail @0x140228dae) zero divs in stub. F s547 not yet
   landed -- codec/maker/semantics are F-lane, not screened here. See
   PROGRESS-J 2026-12-10 23:09 findings 1-2. pw_j_ring_array covers. */

/* 23:50 addendum (comment only, no new struct body): F s550 wire-0x69 screen --
   leg @0x140863d2a / thunk @0x14077fa80 carry NO ring traffic (thunk tail-jmps to
   remover @0x1405901a0 whose ring is {buf@[+0x20],cap@[+0x28],head@[+0x2c],
   count@[+0x30]} with divs @0x1405901e8/211/25b/e0/eb STAY DIV -- head-correct
   removal/shrink, birth uncensused, distinct instance from +0x6380 holder ring);
   maker @0x14022ee40 div @0x14022eeb7 RECORDED-NOT-JOINED (envelope append).
   PRE-SCREEN wire-0x6a: callee @0x14077faa0 linear-scans a THIRD uncensused ring
   {items@[+0xbf8],cap@[+0xc00],head@[+0xc04],count@[+0xc08]} (div @0x14077faf5
   STAY DIV, head load-only); leg @0x140863d4a + maker @0x14022eee0 (div
   @0x14022efcb) are head/envelope-append only. See PROGRESS-J 23:50 findings 2-4.
   pw_j_ring_array covers all three header shapes. */

/* 23:54 addendum (comment only, no new struct body): F s551 wire-0x6a FULL screen --
   codec @0x140222810 zero ring traffic (F owns layout); callee chain
   @0x14077faa0 linear-scans ring {items@[+0xbf8],cap@[+0xc00],head@[+0xc04],
   count@[+0xc08]} (div @0x14077faf5 STAY DIV, head load-only) -- J 23:50 finding 4
   stands verbatim. PRE-SCREEN wire-0x6b: leg @0x140863da5 zero intdivs; callee
   @0x14077fba0 (1783B) scans the SAME +0xbf8 ring (divs @0x14077fc25/@0x14077fc50
   STAY DIV, head load-only, gated remover tail @0x140780253 -> @0x1405901a0);
   factory stub @0x14022a6b3 (alloc 0x38, stamp 0x6b, vt 0x140b5fc38, jmp shared
   tail @0x140228dae) zero divs in stub. D s954 mount-singleton invariant
   (cap==0<=>count==0, origin dead-0) concurs J SYMBOLS-J:1097 maskable-with-head-term.
   See PROGRESS-J 23:54 findings 2-4. pw_j_ring_array covers. */

/* 23:56 addendum (comment only, no new struct body): H s372 seven-maker screen --
   queued makers (alloc+stamp+fill+inline envelope push, NO slot0 call): divs
   @0x140231204 (0x140231170 ae), @0x140231416 (0x140231350 b1), @0x140231501
   (0x140231440 b8, pre-existing J:1317 line stands), @0x1402315b5 (0x140231520
   b3), @0x140231701 (0x1402315e0 b4, pre-existing J:1421 line stands),
   @0x1402317c7 (0x140231720 b5), @0x1402318f5 (0x1402317f0 c2) all envelope-append
   form ((head-1)+count)%cap, head load-only, grow max(2cap,0x20) via resize8
   @0x1408e2260 (head=0-on-realloc @0x1408e2314) -- RECORDED-NOT-JOINED on standing
   envelope terms (head RETAINED, grow-first KEPT). Payload structs are H/F-lane;
   pw_j_ring_array covers the queue header. See PROGRESS-J 23:56 findings 3-5. */

/* 23:59 addendum (comment only, no new struct body): F s552 wire-0x6b FULL screen --
   codec @0x1402229d0 (5-lane stream codec, cmp [rdx+0x14] mode checks) ZERO intdivs/
   calls/resizes/head-stores (F owns layout); callee @0x14077fba0 divs @0x14077fc25/
   @0x14077fc50 over ring {items@[+0xbf8],cap@[+0xc00],head@[+0xc04],count@[+0xc08]}
   STAY DIV -- J 23:54 finding 3b stands verbatim (extent re-censused fresh: 2 intdivs,
   15 calls, 0 [.+0xc04] stores); inline producers @0x14059a5a5/@0x14059b9f5 (grow resize8
   @0x14059a588/@0x14059b9db, heads loaded only @0x14059a59b/@0x14059b9ec) are envelope
   appends RECORDED-NOT-JOINED. PRE-SCREEN idx107/wire-0x6c: leg @0x140863e1b 0 intdivs
   (0x140546e20 lookup + [rax+0xe8] x2 + vec helpers); factory stub @0x14022a6f2
   (alloc 0x40, stamp 0x6c, vt 0x140b95620, jmp shared tail) ZERO divs in stub.
   See PROGRESS-J 23:59 findings 2-3. pw_j_ring_array covers. */

/* 00:00 addendum (comment only, no new struct body): F s553 wire-0x6c FULL screen --
   leg @0x140863e1b 0 intdivs (lookup 0x140546e20 + [rax+0xe8] x2 + vec helpers);
   codec @0x140222b40 (4-lane stream codec) 0 intdivs/calls/resizes (F owns layout);
   vec helpers @0x140175530 (12B dword copy) / @0x140175e60 (24B qword copy) 0 divs;
   factory stub @0x14022a6f2 0 divs; inline producers @0x14075bf46/@0x14075ce5b/
   @0x14075d721 are envelope appends RECORDED-NOT-JOINED (grow resize8 quoted,
   heads loaded only). PRE-SCREEN idx108/wire-0x6d: leg @0x140863e8c 0 intdivs;
   callee @0x140778e50 head div @0x140778f35 over ring @+0x4cb0 STAYS DIV
   (birth uncensused). See PROGRESS-J 2026-12-11 00:00 findings 2-3.
   pw_j_ring_array covers all headers. */

/* 00:02 addendum (comment only, no new struct body): F s554 wire-0x6d FULL screen --
   codec @0x140221180 (SHARED-6 {i32,i32,bool-normalize}) 0 intdivs/calls/resizes
   (F owns layout; no J line -- F-first row owns it); factory stub @0x14022a735
   0 intdivs (inline slot0 then jmp push tail); queued maker @0x14022eff0 envelope
   push div @0x14022f086 RECORDED-NOT-JOINED (grow resize8 quoted, head loaded
   only); callee @0x140778e50 full extent 2 intdivs (ring-scan @0x140778f35 over
   ring @+0x4cb0 STAYS DIV birth uncensused; ray-index div @0x140779320 not a ring
   walk). PRE-SCREEN idx109/wire-0x6e: leg @0x140863ead 0 intdivs; callee head
   @0x14077f9d0 0 intdivs (field-stager to +0xba45c..0xba47c). See PROGRESS-J
   2026-12-11 00:02 findings 1-3. pw_j_ring_array covers all headers. */

/* 00:07 addendum (comment only, no new struct body): F s555 wire-0x6e FULL screen --
   codec @0x140222c40 (GAP-entry SINGLE-home {grp8-qword,i32x6}) 0 intdivs/calls/resizes
   (F owns layout; no J line -- F-first row owns it); factory stub @0x14022a772
   0 intdivs (SHARED-TAIL slot0 deferred, jmp 0x140228dae); queued maker @0x14022f0b0
   envelope push div @0x14022f17d RECORDED-NOT-JOINED (grow resize8 quoted, head loaded
   only); callee @0x14077f9d0 full extent 0 intdivs (field-stager to holder+0xba45c..0xba47c,
   dead [rsp+0x40] read / unread [rsp+0x20] lane -- F-lane frame facts, recorded in
   finding 2 only). PRE-SCREEN idx110/wire-0x6f: leg @0x140863efa 0 intdivs; callee
   @0x1407802a0 head ray-index div @0x140780352 (probe-length divisor, NOT a ring walk);
   following sibling @0x1407803e0 ring {items@[rcx+0xbae60],cap@[+0xbae68],head@[+0xbae6c],
   count@[+0xbae70]} div @0x1407803fe boundary only NOT walked -- do not cite as this
   callee. See PROGRESS-J 2026-12-11 00:07 findings 1-3. pw_j_ring_array covers. */

/* 00:13 addendum (comment only, no new struct body): F s556 wire-0x6f FULL screen --
   codec @0x140222db0 (GAP-entry SHARED-5 single-24B-block {movups/movsd}) 0 intdivs/calls/resizes
   (F owns layout; no J line -- F-first row owns it); factory stub @0x14022a7ad 0 intdivs
   (INLINE-slot0 in-stub serialize, jmp ring-push tail 0x140228db9); queued maker @0x14022f1a0
   envelope push div @0x14022f235 RECORDED-NOT-JOINED (grow resize8 quoted, head loaded only);
   callee @0x1407802a0 FULL extent 1 intdiv @0x140780352 (probe-length/ray-index arithmetic over
   the 0x1401a41b0 result, NOT a {buf,cap,head,count} walk -- no mask item); sibling @0x1407803e0
   is a DISTINCT ring walk {items@[rcx+0xbae60],cap@[+0xbae68],head@[+0xbae6c],count@[+0xbae70]}
   stride 0xa0 div @0x1407803fe -- birth/grower uncensused, STAYS DIV (wrap-once only).
   PRE-SCREEN idx111/wire-0x70: leg @0x140863f31 0 intdivs (sole call to sibling @0x1407803e0);
   following idx112 block @0x140863f46 boundary only NOT walked. See PROGRESS-J 2026-12-11 00:13
   findings 2-3. pw_j_ring_array covers. */

/* 00:15 addendum (comment only, no new struct body): F s557 wire-0x70 FULL screen --
   codec @0x14008fce0 (empty-ret GAP shared stub, 6386 qword hits -- direction by vt/factory/leg only,
   NO ring traffic); factory stub @0x14022a7f0 0 intdivs (INLINE-slot0 in-stub serialize, jmp ring-push
   tail 0x140228db9); queued maker @0x14022f250 envelope push div @0x14022f2b8 RECORDED-NOT-JOINED
   (grow resize8 quoted, head loaded only, header-only alloc 0x10 no field copies); callee
   @0x1407803e0 FULL extent 1 intdiv @0x1407803fe over ring @+0xbae60 stride 0xa0 (byte-clear @+0x38 per
   elem, count re-read per iter, sole guard count==0) -- birth/grower uncensused, STAYS DIV (wrap-once only).
   PRE-SCREEN idx112/wire-0x71 head @0x140863f46 boundary only NOT walked; its callee @0x140780430
   NOT walked. See PROGRESS-J 2026-12-11 00:15 findings 2-3. pw_j_ring_array covers. */

/* 00:16 addendum (comment only, no new struct body): F s558 wire-0x2 voice_message
   FULL screen -- codec @0x14021e380 (TRUE .pdata 0x14021e380-0x14021e503, 124 insns:
   2 unguarded str16 lanes @+0x10/+0x20 via 0x140188f40/0x1401889c0 + per-lane
   CONTINUE-on-short guards, bool-normalize @+0x4c) 0 intdivs/resizes/head-stores;
   factory stub @0x140228fb1 DEFERRED-slot0-via-shared-tail 0 ring traffic in stub;
   queued maker @0x14022bbe0 envelope push div @0x14022bce5 RECORDED-NOT-JOINED
   (grow resize8 quoted @0x14022bcc8, head loaded only -- standing J line @ SYMBOLS-J
   re-confirmed, not re-lined); leg @0x14085fd05 inline voice-apply: its sole intdiv
   @0x14085ffac idiv edi is a dispatcher-frame field divisor in the second per-sample
   DSP loop, NOT a {buf,cap,head,count} walk -- no mask item. PRE-SCREEN idx112/
   wire-0x71 (F s558 has NOT landed; fresh heading read PROGRESS-F ends s558 which is
   wire-0x2, idx112 still GAP): leg @0x140863f46 0 intdivs (sole call to callee
   @0x140780430); callee @0x140780430 FULL 0 intdivs (sole call append-init
   @0x1408cbab0: T=80 ring @holder+0xbb1a8, grow resize80 @0x1408e7a70 max(2cap,0x20),
   push div @0x1408cbaf0 stride 80B -- RECORDED-NOT-JOINED envelope terms, birth
   uncensused). PRE-SCREEN idx113/wire-0x72 head: leg @0x140863f72 0 intdivs (sole
   call to callee @0x1407804c0); callee head 296-insn extent 0 intdivs/0 head stores
   (divs @0x140780a3c+ belong to following fns @0x140780a10+ -- do not cite as this
   callee's; full extent owed to F s559). See PROGRESS-J 2026-12-11 00:16 findings 2-3.
   pw_j_ring_array covers the T80 header. */

/* 00:20 addendum (comment only, no new struct body): F s559 wire-0xa set_sleep
   FULL screen -- leg @0x14086189e (14 insns: bool@+0x10 cmove -> [r13+0xccf78]
   timer write, ONLINE byte [0x140cef64e] branch, 2 COUNTER-tail edges to callee
   @0x140694af0) 0 intdivs; codec @0x140220640 (SHARED-13 single-bool lane,
   ==1-normalize, stream {cursor@+8,rem@+0x10,mode@+0x14}) 0 intdivs/0 calls;
   factory stub @0x140229b78 INLINE-slot0 0 intdivs; queued maker @0x14022e030
   envelope push div @0x14022e0a7 RECORDED-NOT-JOINED (grow resize8 @0x14022e08d,
   head loaded only -- standing J:1650 re-confirmed, not re-lined); callee
   @0x140694af0 alloc-0x10 + dead-vt-then-live-vt stores + tail-jmp enqueue
   (no ring walk in callee body). No pw_j_ring_array surface new. See
   PROGRESS-J 2026-12-11 00:20 findings 1-2. */

/* 00:22 addendum (comment only -- no new struct body; type-8/type-0xc/type-3
   envelope payloads + outer-collection ring are A/H-lane, recorded in
   PROGRESS-J 2026-12-11 00:22 findings 2 only. Ring facts ring-side:
   outer-collection ring {entries@[+0],cap@[+0x8],head@[+0xc],count@[+0x10]}
   walked read-only (div @0x14023cce0) + push-appended (div @0x14023d286);
   envelope factories @0x14023d950/@0x14023da30 push onto caller queues with
   standing envelope terms. No pw_j struct minted for them here. */

/* 2026-12-11 00:25 addendum (F s560 ring screen, no new struct body): S2C
   tail-aliases idx7/90/153 share counter-tail @0x14085f978 (counter++ only,
   no [ev+0x10..] fetch); host idx31 shares counter-tail @0x14085d772.
   Factory pushes go through shared tail @0x140228dae (slot0 then envelope
   push) or inline-slot0 jmp @0x140228db9 -- standing envelope terms. The
   idx153 deserialize-create callee @0x1408f98f0 stamps 0x9a/vt 0x140affa10
   with zero ring traffic. Payload structs are F-lane. */

/* 2026-12-11 00:27 addendum (comment only -- no new struct body; F s561
   idx153 place_bomb payload 2xi32@+0x10/+0x14 is F-lane. Ring facts
   ring-side: shared codec @0x14021fde0 zero ring traffic; create-helper
   @0x1408f98f0 + sibling @0x1408f9950 (0x9b) zero ring traffic; push via
   @0x1408f4750 div @0x1408f4797 on standing envelope terms (grow-first,
   head load-only). No pw_j struct minted for them here. */

/* 2026-12-11 00:30 addendum (H s378 screen): vehicle_state_cache_ring_lookup @0x14023e210 scans
   {items@[owner+0x148], cap@[owner+0x150], head@[owner+0x154], count@[owner+0x158]} stride 0x20
   (div @0x14023e230, stride shl 5 @0x14023e238; count==0 -> miss). The cache ring's birth/grower is
   NOT in the api ctor slice (no +0x148/+0x150/+0x154/+0x158 header zero there -- +0x150 byte @0x14023e69a
   and +0x158 qword @0x14023e6a1 are adjacent scalars): birth uncensused, REA/dynamic only.
   mm_network_api (ctor @0x14023e580) births holder rings @+0x108/+0x120, peer @+0x190, remote @+0x1d8,
   pop-queue @+0x340, sibling @+0x3f8 all head==0 (qword cap+head zero stores, findings 3-7).
   No new struct body minted; api lifecycle payloads are A/H-lane. */
/* 2026-12-11 00:38 addendum (F s562-s564 + H s379 screens): create-helpers
   @0x1408f9950/@0x1408f99b0/@0x1408f97f0 and codecs @0x140226120/@0x14021de90/
   @0x140225c90 carry NO ring traffic (own censuses 0 intdivs); inline producers'
   envelope appends ride standing terms (holder [entry+0x108] ring births per
   J 07:13 factory join -- not re-derived). Host maker @0x1402309f0 append div
   @0x140230af4 RECORDED-NOT-JOINED (r14 ring birth uncensused). H s379: client
   handler @0x14023f3a0 zero intdivs; ring2 lookup @0x14023f660 div @0x14023f680
   RECORDED (twin of ring1 @0x14023f610). No new struct body minted;
   packet payloads are F-lane, api/packet bodies are A/H-lane. */

/* 00:40 addendum (comment only -- no new struct body; F s565 idx157
   spawn_impact payload + E s477 wheel_advanced pose bodies are F/E-lane.
   Ring facts ring-side: create-helper @0x1408f9860 zero ring traffic;
   queued maker @0x140230b20 div @0x140230c61 RECORDED-NOT-JOINED envelope
   (standing J line re-confirmed); leg @0x14086569c zero intdivs census;
   slot102 insert @0x1403ac870 div @0x1403ac8c8 RECORDED-NOT-JOINED.
   pw_j_ring_array covers the T8 headers. */
/* J 2026-12-11 00:42 addendum (H s380 ten bodies screened ring-side; no new
   struct body -- api peer/remote/player ring headers are pw_j_ring_array
   instances at api+0x190/+0x1d8/+0x1c0, born-zero per ctor @0x14023e580;
   peer-record 0x1a8 rings @+0xc0/+0xd8/+0xf0 born-zero per @0x14023f780;
   bodies' network semantics are A/H-lane, recorded in findings 2 only). */

/* 00:44 addendum (comment only -- no new struct body; F s566/s567 idx158/idx148
   helpers+codecs carry NO ring traffic (own censuses 0 intdivs); queued makers
   @0x140230c80/@0x14022bb40 append divs RECORDED-NOT-JOINED envelope terms;
   E s478 slot142 fused run @0x1403afe20 zero intdivs (run body is one logical
   pose-publish, afl-fused); H s381 api admin-action divs RECORDED instance-
   scoped on api ctor born-zero bands (finding 5); A 00:44 push legs
   @0x14018a50f/@0x140851dc5 RECORDED-NOT-JOINED envelope terms.
   pw_j_ring_array covers all T8/T4 headers. */

/* 00:50 J addendum (comment only, no new struct body): chart-history object
   {hist0@+0x100,hist1@+0x110,counts@+0x108/+0x118} behind
   chart_history_push_and_rebuild @0x1408d5b20 is a PLAIN dword-array chart
   container with a running max @+0x12c -- NOT a pw_j_ring_array (shift-push,
   no cap/head). Kernel refresh/tick @0x1401dc220/@0x1401dd770 touch no ring
   header. pw_j_ring_array covers all ring headers. */

/* 00:53 J addendum (comment only, no new struct body): F s568 idx162
   helper @0x1408f9ab0 + next-helper @0x1408f9b20 + codec @0x140226190
   carry NO ring traffic (fresh censuses 0 intdivs); queued maker
   @0x140230d30 append div @0x140230e1f RECORDED-NOT-JOINED envelope
   terms (grow max(2cap,0x20) @0x140230df4-05, head LOAD-only @0x140230e16,
   0 head stores). E s480 frag heads @0x1403b2450/2560/2620 zero-traffic
   census-confirm only. pw_j_ring_array covers all ring headers. */

/* 00:54 J addendum (comment only, no new struct body): A 00:51 kernel rings
   kernel+0x4980 (section-event T24 pop ring, head advances @0x1401ddb39),
   kernel+0x40d8 / kernel+0x49e8 (tick walk rings, divs @0x1401dd97a/@0x1401dd9ca)
   and H s382 global scissor ring @0x140cefe28 {buf,cap@+8,head@+0xc,count@+0x10}
   T16 are pw_j_ring_array instances; src ring in scissor pop_push likewise.
   H s382 dtors/codecs + A close-notify carry no ring traffic. */

/* 00:56 J addendum (comment only, no new struct body): A 00:54 tick
   helper rings -- timing ring @app+0x1a0 {entries@+0x1a0,cap@+0x1a8,
   head@+0x1ac,count@+0x1b0} T152 (db170 divs @0x1401db21c/275/2ac,
   standing J line @0x1401db170; birth/grower per timing152 census,
   heads load-only) and de8e0 dest 4-slot ring {buf@[rbx],cap@[rbx+0x48]}
   (div x10, birth uncensused -- keep (head+i), no mask join). db400 +
   sink @0x1401d5c20 carry no ring-header traffic (sink [+0xc] stores are
   sample-entry fields). F s569 payloads are F-lane. pw_j_ring_array
   covers all ring headers. */

/* 01:00 addendum -- F s570/H s383/E s481 screens are owner-lane (packets/UI/kernel are
   F/H/E/A-lane); no new struct body minted. Recorded ring facts only:
   (a) envelope maker @0x140230e50 + push @0x1408f4750 are pw_j_ring_array appends
       {items@+0,cap@+8,head@+0xc,count@+0x10} on standing envelope terms
       (RECORDED-NOT-JOINED; caller birth uncensused).
   (b) texture atlas index @0x140244e40: modulo over a plain atlas table
       {count-subject@rbp+0x154, base@rbp+0x148} -- NOT pw_j_ring_array, no mask item.
   (c) E s481 fused friction_block body @0x1403b3690.. (legs 3b388d/3b3b37) -- no
       pw_j_ring_array header read/written in walked extents; no struct body.
   See PROGRESS-J 2026-12-11 01:00 findings 2-4. */

/* 01:32 addendum (comment only, no new struct body): A ADDENDUM270 ctx
   rings -- app+0x1a0 ringA {buf@+0x1a0,cap@+0x1a8,head@+0x1ac,count@+0x1b0}
   T152 elem 0x98 (birth app base ctor @0x1401bc440 zero @0x1401bc4dd-f0,
   sole E8 @0x14089c3e7) + app+0x1b8 ringB {buf@+0x1b8,count@+0x1c0} plain
   array (mutex @0x1401bc4fa) are pw_j_ring_array instances (ringB has no
   div-by-cap consumer). Frame sole div [r14+0x1a8] @0x1408e095c +
   db170 divs @0x1401db21c/275/2ac + rebuild div @0x1401ddc5b now
   count<=cap proven (ctor-zero + grow-before-inc); mask-eligible with
   (head+i) retained, RECORDED-NOT-JOINED. Tile-editor stack staging
   rings [rbp+0x1a0]/[rbp+0x1b8] are separate instances (zero @0x14088d153-61,
   grow @0x14088d1ad, destroy @0x14089d0e0 @0x14088d287); do not fuse.
   F s578 codec @0x140226980 + H s388 app-data bodies are owner-lane.
   See PROGRESS-J 2026-12-11 01:32 findings 2-5. */

/* 01:39 addendum (comment only, no new struct body): F s579/s580
   delegates @0x1408fa500/@0x1408f9ee0 are packet factories (no ring).
   Maker @0x140231230 envelope append is pw_j_ring_array (caller birth
   uncensused, RECORDED-NOT-JOINED). H s389 audio-library hash ring
   {buckets@+0x2f70,cap@+0x2f78,head@+0x2f7c,count@+0x2f80} elem 0x18:
   probes @0x14027e514/@0x14027e744 count-gated, STAY DIV (grower
   0x1408d1f50 unquoted J-side). E s487 @0x1403ba320 appends join the
   +0xb8 clear-first family (@0x1402f13e0 @0x1403ba347, divs
   @0x1403ba38d/@0x1403ba3d2) on J 01:16 finding-2 terms.
   See PROGRESS-J 2026-12-11 01:39 findings 2-5. */

/* 2026-12-11 01:42 addendum: E s488 radar frag ring headers at
   comp+0xa0 {entries@+0xa0,cap@+0xa8,head@+0xac,count@+0xb0} (T4, div
   @0x1403bb075) and comp+0xb8 {entries@+0xb8,cap@+0xc0,head@+0xc4} (T16,
   @0x1403bb09a) and comp+0x4b0/+0x4c8 ring walks (@0x1403bb982/@0x1403bba01)
   are pw_j_ring_array instances; births uncensused, STAY DIV. D s978
   audio #DE div @0x1401ab833 over {entries@[rsi-0x20..] chan ring} is the
   standing voice-history ring. See PROGRESS-J 2026-12-11 01:42 findings 2-3. */

/* 2026-12-11 01:50 addendum (comment only, no new struct body):
   Audio-library cell ring @holder+0x2f70 {buckets@+0x2f70, cap@+0x2f78,
   head@+0x2f7c, count@+0x2f80}, elem 0x18 (T24): born-zero in holder-init
   @0x14028984e-5c (map ctor 0x14095c9f8(holder+0x20,0x18,0x1fa=506));
   per-cell grower slot_array24_append_init_audio_cell @0x1408d1f50
   (resize24 max(2cap,0x20), heads loaded only); clear sibling
   @0x1408d1fe0 frees/writes head=0 only on cap==0 leg (asymmetric shape).
   Covered by pw_j_ring_array. F idx176 queued-builder append ring is an
   ordinary T8 queue ring (grow quoted @0x1402313e8-f9), caller birth
   uncensused -- recorded in findings only. */

/* 01:52 addendum (no new struct body; findings 2-5 only):
   F s582 idx177 delegate/codec zero-traffic; inline append @0x1404f23ce and
   callee walks @0x1407775d8/@0x1407776c6 recorded on standing envelope terms;
   H s390 positional ring @mgr+0x10 joins stand (J :1253/:1264/:1397 lines);
   routing divs @0x14028a6cf/@0x14028a778 STAY DIV (hash-ring birth uncensused);
   E s489 frag heads zero-traffic census-confirms. Covered by pw_j_ring_array. */

/* 2026-12-11 now addendum (comment only, no new struct body):
   A274 teardown app+0xce5d0 transfer ring: exec appends @0x14084c9a3 /
   @0x14084ca23 + walk div [rdi+0x340] @0x14084ca82 stay on standing
   envelope terms (ring drains via pop-front, head live -- masking wrong
   without head term; standing J lines @0x14084c850 x3 cover). D981
   playlist timer +0x5c is a plain mgr scalar (not a ring header; recipe
   #24 v2 stores [rbp+0x5c]=0 @0x140289650 before the bail). Voice-history
   ring in @0x1401ab5e0: {entries=rbx-base, cap@+8, head@+0xc, count@+0x10},
   T16 stride shl 4, grow resize16 @0x1408e14a0; birth uncensused,
   recorded-not-joined. Covered by pw_j_ring_array. */

/* 2026-12-11 01:55 addendum (comment only, no new struct body):
   F idx178 inline maker @0x140231520 appends to caller ring r14
   {entries@[r14],cap@[r14+8],head@[r14+0xc],count@[r14+0x10]} (grow
   resize8 @0x140231598, div r8d @0x1402315b5) -- RECORDED-NOT-JOINED
   envelope, caller birth uncensused. E s490 sibling @0x1403c1380
   appends to the same-shaped rings rbx/rdi (5 resize8-div appends,
   heads loaded only) -- RECORDED, births uncensused. Covered by
   pw_j_ring_array. */

/* 2026-12-11 ~02:00 addendum (comment only, no new struct body):
   A ADDENDUM276 thread-task-queue pair re-confirmed ring-side (fresh
   size-bounded censuses): ctor @0x14017d220 birth ring {entries@+0x18,
   cap@+0x20, head@+0x24, count@+0x28} all zero (qword cap+head @0x14017d250);
   shutdown @0x14017d3c0 cancel-drain divs @0x14017d457/470 count-gated
   (cap==0 unreachable), teardown head-zero only @0x14017d54b. Queue ring
   remains POP-FRONT (worker @0x14017d660 advances head live @0x14017d73c,
   re-censused fresh: 1 div @0x14017d714, 1 store [rbx+0x24] @0x14017d73c,
   shrink resize8 @0x14017d771) -- all queue divs STAY DIV. Covered by
   pw_j_ring_array. */

/* 2026-12-11 ~02:05 addendum (comment only, no new struct body; covered by
   pw_j_ring_array): H s391 profiler build ring @this+0x30 {entries@[+0x30],
   cap@[+0x38], head@[+0x3c], count@[+0x40]} T8 -- ctor @0x14028c790 zeroes
   {buf=0 @0x14028c7ef, cap+head qword @0x14028c7f2, count @0x14028c7f6};
   appends grow resize8 max(2cap,0x20) + div-append @0x14028cae2, heads
   loaded only. D s983 destroy vecs: tile-vec T24 @0x1408d4d90 (divs
   @0x1408d4db7/@e47) + history-vec T16 @0x1408d8e40 (div @0x1408d8e67) --
   count-gated walks, free-if-empty else head-zero tail; STAY DIV terms. */

/* 2026-12-11 ~02:01 addendum (comment only, no new struct body; covered by
   pw_j_ring_array): E s491 logic-gate slot120 ring at [self+0xb8] (T8 ptr,
   clear @0x1402f13e0 zeroes head @0x1402f1402; 19x rebuild appends grow
   resize8 max(2cap,0x20), heads loaded only) + slot106 ring at
   deref([rsp+0x78]+0x300) T8 (grow resize8, head loaded only) + slot101
   read ring on arg r8 (birth uncensused, STAY DIV). F s584 delegate
   @0x1408fa5b0 zero ring traffic. */

/* 2026-12-11 ~02:06 addendum (comment only, no new struct body; covered by
   pw_j_ring_array): F s585 delegate @0x1408fa640 zero ring traffic (codec
   @0x1402288e0 also zero). D s984 poolB ring at mgr+0x30 {buf@[+0x30],
   cap@[+0x38], head@[+0x3c], count@[+0x40]} -- count-gated div @0x1401a9d17,
   birth/grower still owed, STAY DIV per-instance. */

/* 2026-12-11 ~02:10 addendum (comment only, no new struct body; covered by
   pw_j_ring_array): F s586 delegate @0x1408f92a0 + codec @0x1402201c0 zero
   ring traffic (maker @0x14022d860 append standing envelope). H s392 audio
   container at [emitter+0x68] {entries@[+0x20],cap@[+0x28],head@[+0x2c]} T60
   (stride *3<<5) -- STAY DIV (birth uncensused). E s492 logic-gate slot108
   ring at [rbp+0x118] {entries@[+0x50],cap@[+0x58],head@[+0x5c],count@[+0x60]}
   T20 (shl 5) + slot370-owned T8 read ring {+0x1c0/+0x1c8/+0x1cc/+0x1d0} --
   both STAY DIV (birth uncensused). A278 teardown pointer slots +0x9a20/28/30
   are NOT a ring header; window-state clear @0x1408c74c0 is standard T32
   clear_all (covered). */

/* 2026-12-11 (comment only, no new struct body; covered by pw_j_ring_array):
   H s393 ring instances: block+0x38 byte ring at [rsi+0x38] {entries@[+0x38],
   cap@[+0x40],head@[+0x44],count@[+0x48]} T8 -- STAY DIV (grower unquoted);
   bone-name table ring {buf@[+0x50],cap@[+0x58],head@[+0x5c],count@[+0x60]}
   T8 -- append RECORDED envelope-shape, resolve scans STAY DIV; UI-property
   rings at [rdi+0x28]/head[+0x34], [r14]/head[+0xc] (29ead0/2a1570/2a2500/
   2a61a0/2a7670 appends all RECORDED envelope-shape, births uncensused);
   cached-container twin scan rings at +0x20/+0x38 -- STAY DIV; scene-object
   children ring at node+0x1c0 {entries@[+0x1c0],cap@[+0x1c8],head@[+0x1cc],
   count@[+0x1d0]} T8 -- STAY DIV. F s587 delegate @0x1408f9350 zero ring
   traffic. E s493 fused band @0x1403cccf0..0x1403ce684 zero divs (no header). */

/* 2026-12-11 02:41 addendum (comment only, no new struct body; covered by
   pw_j_ring_array): F s593 idx188 group -- delegate @0x1408fa270 zero ring
   traffic (alloc 0x70 stamp 0xbd); codec @0x140227a20 zero-traffic stream
   lanes; inline owner @0x1405223b0 T8 append queue (resize8 grows quoted,
   queue birth uncensused -- appends RECORDED envelope-shape, scans STAY DIV
   per finding in PROGRESS-J 02:41). */

/* 2026-12-11 02:44 addendum (comment only, no new struct body; covered by
   pw_j_ring_array): no new ring surface this session -- A ADDENDUM293 +
   C 02:42 + G sess729/I s738/K s789 tails carry zero pw_j_ring_array
   header traffic (guard/hygiene/bookkeeping only; see PROGRESS-J 02:44). */

/* 2026-12-11 now7 addendum (comment only, no new struct body): H s397 spawn/collect
   ring appends + gizmo/collect in-ring walks screened (findings 3); F s594 idx189
   delegate/codec/leg zero-div in extent (finding 2). Ring headers at spawn rsi/r14,
   gizmo rcx/rsi, collect rcx/r12 + out rbx are pw_j_ring_array-shaped; births
   uncensused -- RECORDED/STAY DIV per findings, no header invariant change. */

/* 2026-12-11 02:47 addendum (comment only, no new struct body): E s498 band
   @0x1403d9f70..0x1403db420 bounded-censused ring-side -- only @0x1403daca0
   carries ring traffic (T8 append ring at comp+0xb8, ten inline appends,
   RECORDED envelope-shape, birth uncensused); other nine bodies 0 intdivs.
   D s994/s995 streaming-lane div EDX==0 pins concurred fresh (resume/history/
   tile divs STAY DIV, divisor-half only -- see PROGRESS-J 02:47). */

/* J 02:50 addendum (F s595 idx190 screen): delegate @0x1408fa380 + codec @0x140227630
   + leg @0x140867ae1 carry 0 intdivs / 0 head stores in their FULL extents (delegate
   31 lines/2 calls; codec 323 lines/0 calls; leg 139 lines/22 calls) -- no ring terms.
   Inline owner @0x14052ef40 window @0x140530900..b00: one QUEUED T8 append on queue
   rbx=[rsp+0x78] {buf,cap+0x8,head+0xc load-only,count+0x10}, div @0x140530a4b
   RECORDED-NOT-JOINED envelope-shape (birth uncensused). Next delegate @0x1408fa400
   (wire 0xc0) + memnext @0x1408fa6a0 (wire 0xc2) censused 0 intdivs/2 calls this session
   (boundary only -- not claimed as walks; F s596 owns idx191 on landing). */

/* 2026-12-11 02:51 addendum (comment only, no new struct body): E s499 band
   @0x1403dbf30..0x1403dd860 bounded-censused ring-side -- only @0x1403dcf20
   (door_dock slot108 publish) carries ring traffic: two (head+idx)%cap walks
   over owner rings at rsi+0x5b0 ({buf,cap+0x5b8,head+0x5bc,count+0x5c0}, 32B
   stride) and rsi+0x5c8 ({buf,cap+0x5d0,head+0x5d4,count+0x5d8}) -- STAY DIV
   (births cap-pow2 unproven; tail stores are a clear). Other six bodies
   0 intdivs. F s596 idx191/0xc0 delegate+codec+leg zero-div in extent;
   inline A/B QUEUED appends RECORDED envelope-shape -- see PROGRESS-J
   2026-12-11 02:51 findings 2-3. */

/* 2026-12-11 now12 addendum (comment only, no new struct body): F s597 idx192
   delegate @0x1408fa480 (34 lines, 0 intdivs/2 calls) + codec @0x140227a20
   (386 lines, 0 calls) + leg @0x140867edd (107 lines, 10 calls) zero-traffic;
   inline owner @0x1405223b0 tail append div @0x140522aa2 RECORDED envelope
   (grow max(2cap,0x20) quoted @0x140522a76-88, head load-only @0x140522a99,
   birth uncensused -- third leg of the s593 owner). E s500 slot134 fetch
   @0x1403dd860 walks the definition SFX56 ring (owner+0x240, stride 0x38):
   divs @0x1403dd8f4/@0x1403dd978 mask-eligible (pow2/head==0 per loader),
   inner [entry+0x28] div @0x1403dd99a STAYS DIV (content count, not cap).
   See PROGRESS-J now12. */

/* 2026-12-11 now13 addendum (comment only, no new struct body): H s398 pool
   @0x1402b1040..0x1402b40a0 -- only @0x1402b2400 (two_pos anim_update_objects)
   carries ring traffic: one (head+idx)%cap div @0x1402b24a0 over the rcx ring
   {entries@[r14],cap+0x8,head+0xc,count+0x10} (idx esi, xor-edx), 0 head stores,
   count-gated @0x1402b2451/jbe + loop @0x1402b278a. STAY DIV (ring birth/grower
   uncensused; wrap-once valid). Other 19 H-bodies 0 intdivs fresh (H s398
   censuses). F idx193 boundary delegate @0x1408fa500 (wire 0xaf, 0x18 alloc)
   0 intdivs/2 calls -- boundary census only, F owns idx193 on landing.
   Covered by pw_j_ring_array; no new struct body. See PROGRESS-J now13. */

/* now14 addendum (2026-12-11): F s598 idx193/0xc2 group screened ring-side --
   delegate @0x1408fa6a0 0 intdivs/0 head stores (zero ring traffic);
   queued builder @0x1402317f0 inline T8 append div @0x1402318f5 (envelope-shape,
   queue birth uncensused); codec @0x140225610 0 intdivs (stream lanes only).
   Covered by pw_j_ring_array; no new struct body. See PROGRESS-J now14. */

/* now15 (2026-12-11): E s501 first head @0x1403de9f0 envelope append on ring {entries@[rbx],cap@[rbx+8],head@[rbx+0xc],count@[rbx+0x10]} at body+0xb8 (RECORDED, birth uncensused); F s599 delegate @0x1408fa720 zero ring traffic. Covered by pw_j_ring_array; no new struct body. */

/* now16 (2026-12-11): H s399 pool heads @0x1402b4320..0x1402b6570 screened ring-side -- 18 ret-terminated heads 0 intdivs; tail-jmp dtors @0x1402b6470/@0x1402b6570 0 in-extent intdivs. Gap-neighbour @0x1402b6650 c_scene_object_logic_audio::spawn_construct carries a T8 envelope append on ring {entries@[r14],cap+8,head+0xc,count+0x10} (grow quoted @0x1402b66fd-70e, div @0x1402b672b; birth embed lea [rbx+0x168] @0x140568581, ctor uncensused) RECORDED-NOT-JOINED. Covered by pw_j_ring_array; no new struct body. See PROGRESS-J now16. */

/* now17 (2026-12-11): F s600 idx195/0xc4 delegate @0x1408fa780 zero ring traffic
   (0 intdivs/0 head stores, SERIALIZED-immediately); inline owner @0x14073b700
   carries scan div [rbp+0x1c8] @0x14073b793 STAY DIV (birth uncensused) + queued
   inline append div @0x14073b84c (grow max(2cap,0x20) quoted @0x14073b823-32,
   head load-only @0x14073b843) RECORDED envelope-shape. Covered by
   pw_j_ring_array; no new struct body. See PROGRESS-J now17. */

/* now18 addendum (2026-12-11, comment only, no new struct body): E s502 band
   screened ring-side -- 3e0090 (4x T8 appends @body+0xb8/+0x100) + 3e1de0 twin
   (2x) RECORDED envelope-shape; 3e07f0 fused appends (a)-(c) RECORDED, scans
   (d)(e) STAY DIV; 3e1240 find+shift-erase STAY DIV; 3e02b0/3e0610-boundary/
   3e1410/3e1570/3e16d0/3e1750/3e1780/3e1bc0/3e1c60/3e1da0/3e1ec0/3e1fd0/3e2000
   0 intdivs in extent. F s601 shared-append tail @0x140236c73 RECORDED
   envelope-shape (2 divs, grow quoted @0x140236c88-98; player-queue birth
   uncensused). B 03:08 apply_late arms ring-free (0 intdivs whole body).
   Covered by pw_j_ring_array; no new struct body. See PROGRESS-J now18. */

/* J now19 addendum (2026-12-11): F s602 C2S idx1 stub @0x140234f8e
   RECORDED envelope-shape (1 div @0x140235006, grow quoted
   @0x140234fda-fec, head load-only @0x140235000; queue birth uncensused).
   F602 host leg @0x140855fb0 STAY DIV (8 divs on stack ring
   {[rbp+0x80],cap [rbp+0x88]}; no head load in extent).
   E s503 re-verification carries no ring header (citation).
   Covered by pw_j_ring_array; no new struct body. See PROGRESS-J now19. */

/* J now20 addendum (2026-12-11): F s603 C2S idx2 stub @0x14023500e div-free
   in-stub (short-jmp to idx1 inline append; executed divs = idx1 inline
   @0x140235006 + shared stamp @0x140236ccb, standing now19 terms); host leg
   @0x14085646e 2 scan divs on game+0xcd030 ring STAY DIV; voice producer
   @0x1408691f0 scan div on game+0xce368 ring (stride-40 elems) STAY DIV;
   maker @0x14022bbe0 standing RECORDED terms re-confirmed (div @0x14022bce5).
   H s400: @0x1402b81b0 T=288 bullet ring append div @0x1402b82a0 RECORDED
   (grower 0x1408e7df0 = 288B resize, lea [rsi+rsi*8] shl5 @0x1408e7e12-1b),
   walk div @0x1402b8498 STAY DIV, physics-hit div @0x1402b8795 non-ring;
   @0x1402b80c0 nearest-pick scan + @0x1402b7ba0 pulsed-draw scan STAY DIV.
   E s504 band (3e2000/fused 3e2100/owned 3e2380/succ 3e38a0) 0 intdivs fresh.
   Covered by pw_j_ring_array; no new struct body. See PROGRESS-J now20. */

/* J now21 addendum (2026-12-11): post-now20 sweep carries no new ring
   surface -- A ADDENDUM314 / B 03:18 / C 03:18 / G sess736 / I s753 /
   K s806 are guard/hygiene/trigger re-runs (zero pw_j_ring_array bodies
   handed J-side; I s753 pw_j_ring hit is its own threading citation of
   setcap @0x1408d2170 + now19 terms, threading-neutral). F s604 / E s505 /
   H s401 still absent on fresh header greps (screen-on-landing open,
   not screened). Covered by pw_j_ring_array; no new struct body.
   See PROGRESS-J now21. */

/* J now22 addendum (2026-12-11): F s604 C2S idx3 group + E s505 band
   ring-screen notes. F604 stub idx3 @0x140235042 0 divs in-stub (jmp to
   idx1 inline append @0x140234fce; executed divs = idx1 @0x140235006 +
   shared stamp @0x140236ccb, 2 total, standing now19 terms); codec
   @0x140220640 0 divs (bool lane only); host leg @0x14085690f 0 intdivs
   fresh (str16-equal + [peer+0x98] gate lanes, no ring header read).
   E s505 band: fused tick 3e3ff0..3e4820 + heads 3e38a0/3e48d0/3e4d10/
   3e4d50/3e5050 all 0 intdivs fresh; ring-fetch 3e4ef0 3 divs STAY DIV;
   ring-push 3e5080 5 append divs RECORDED (grows max(2cap,0x20) quoted,
   births uncensused). Covered by pw_j_ring_array; no new struct body.
   See PROGRESS-J now22. */

/* J now23 addendum (2026-12-11): F s605 C2S idx4 group + E s506 band +
   H s401 pool ring-screen notes. F605 stub idx4 @0x14023507d 0 divs in-stub
   (jmp to idx1 inline append @0x140234fce; executed divs = idx1 @0x140235006 +
   shared stamp @0x140236ccb, 2 total, standing now19 terms); codec
   @0x140221c20 0 divs (i32+bool lanes); host leg @0x140856a45 0 intdivs
   fresh (pair-walk + maker enqueue, no ring header read).
   E s506 band: heads 3e5320/3e5510/3e5f90 + gap body 3e56d0 (jmp 8f75c0)
   all 0 intdivs fresh; ring-push 3e56f0 (2 divs on stack T32 header
   [rsp+0x50]) + triple-push 3e5fe0 (3 divs on arg rings at +0x18/+0x30/+0x48)
   RECORDED envelope (grows max(2cap,0x20) quoted verbatim, births
   uncensused J-side).
   H s401 pool :1175-:1194 (20 bodies incl. frag-heads 2bcef0/2bd900/
   2bdcb0/2bdfd0/2bea20 logical chains): 0 intdivs in every fresh extent
   (afl + logical), 0 head stores -- entirely div-free, no mask item.
   Covered by pw_j_ring_array; no new struct body. See PROGRESS-J now23. */

/* J now24 addendum (2026-12-11): F s606 C2S idx5 group ring-screen notes.
   F606 stub idx5 @0x1402350ba 0 divs in-stub (jmp 0x140234fc3 to shared
   INLINE block: slot0 call @0x140234fcc + envelope append grow
   max(2cap,0x20) + div @0x140235006 -> jmp shared store tail 0x140236cb1;
   executed divs = inline @0x140235006 + shared stamp @0x140236ccb, 2 total,
   standing now19 terms); codec @0x14021e870 0 divs (86 insns claimed,
   SHARED-2 {i32,i32,bool,block} leftovers); host leg @0x140856aac 0 intdivs
   (pair-walk via 0x1408af590 + maker 0x14022c190 enqueue; ring count snapshot
   [rbx+0x10] @0x140856abf is a linked-list cursor advance, no cap div in leg
   extent); reply maker @0x14022c190 envelope append div @0x14022c245
   standing RECORDED terms (SYMBOLS-J:1380/:1596).
   H s401 pool CORRECTION (now23 finding 4 was wrong for ONE body): re-census
   with (div|idiv) regex = 19/20 extents 0 intdivs EXCEPT terrain_polar_remap
   @0x1402c1790 with 16 idiv esi wrap legs (divisor = u16 gridN @ctx+0x6,
   gate >=2 @0x1402c17bd-c4) -- C-signed %N wraps, NOT pw_j_ring_array slot
   divs; STAY DIV. Covered by pw_j_ring_array where applicable; no new
   struct body. See PROGRESS-J now24. */

/* J now25 addendum (2026-12-11): E s507 band + F idx6 stub boundary notes.
   E s507 band (3e60d0..3e7910): fused slot108 3e6190 logical 0 intdivs
   (3 float divss are IEEE ops: e647a/e660b/e6667); fused slot142 3e69f0
   logical 0 intdivs/0 floatdivs in extent (ring-record alloc via callee
   0x1408cffc0 @3e6a3c, callee shape priced generically); cable-mesh 3e6d00
   0 intdivs (6 guarded float divss); slot107/40/succ/gaps div-free.
   F idx6 stub @0x1402350f3 0 divs in-stub (slot0 call in-stub + jmp
   0x140234fce to shared idx1 append: div @0x140235006 + shared stamp
   @0x140236ccb, 2 total, standing now19 terms); idx7 head boundary only.
   Covered by pw_j_ring_array where applicable; no new struct body.
   See PROGRESS-J now25. */

/* J now26 addendum (2026-12-11): F s607 C2S idx6 (wire 0x07 collect_loot)
   group ring-screen notes. Stub idx6 @0x1402350f3 already minted J now25
   (0 divs in-stub; executed divs = idx1-inline @0x140235006 + shared stamp
   @0x140236ccb, standing now19 terms); codec @0x14021de90 0 divs (17 insns,
   SHARED-38 single-i32 leftovers); host leg @0x1408569c2 0 intdivs (7 insns,
   apply-only call). Apply @0x140788f20 carries the group's ring surface:
   loot-ring bsearch div @0x140788f87 (head@+0x638c/cap@+0x6388/count@+0x6390
   on [[rcx]], items@+0x6380) STAY DIV (birth uncensused); peer fetch div
   [r15+0x1c8] @0x140789038 STAY DIV (api peer ring @+0x1c0, born-zero per
   ctor terms); inline give_rewards QUEUED append div @0x1407890c9 on queue
   rbx=[peer+0x108] {entries@+0x18,cap@+0x20,head@+0x24,count@+0x28} RECORDED
   envelope-shape (grow max(2cap,0x20) quoted @0x14078909c-af, queue birth
   uncensused); frame-copy inner div r13d @0x1407890ea STAYS DIV (content
   count, not a cap). Queued producer enqueue @0x140236ed0 div @0x140236f88
   standing RECORDED terms (mutex-ring append, grow quoted @0x140236f5d-6e).
   Covered by pw_j_ring_array where applicable; no new struct body.
   See PROGRESS-J now26. */

/* J now27 addendum (2026-12-11): F s608 C2S idx7 (wire 0x08 set_throwing)
   group ring-screen notes. Stub idx7 @0x14023512c 0 divs in-stub (slot0
   call in-stub + jmp 0x140234fce to shared idx1 append: div @0x140235006
   + shared stamp @0x140236ccb, 2 total, standing now19 terms); codec
   @0x140220640 0 divs (29 insns, SHARED-13 single-bool, standing J wire59/
   wire5d lines); host leg @0x140856b33 0 intdivs (22 insns: elem-fetch
   0x1408af590 + maker calls; peer ring @api+0x1c0 walk div lives in getter
   callee standing terms). Maker @0x14022c270 append div @0x14022c2fe
   RECORDED envelope terms standing (lines 1375/1597). QueuedA/B windows
   0 divs in-window; enqueue @0x140236ed0 div @0x140236f88 standing
   RECORDED terms. E s508 band: slot120 ring-push @0x1403e7c20 (4 divs,
   ring @this+0xb8, RECORDED envelope-shape, birth uncensused); slot91
   fetch @0x1403e7e90 inner div @0x1403e7edd STAYS DIV (content count);
   fused fetch @0x1403e7f00 SFX56 walks @+0x240 divs @0x1403e7fc4/@8093
   mask-eligible definition-ring terms (loader pow2/head==0) + inner
   @8054/@80b9 STAYS DIV. Rest of band 0 intdivs (float divss are IEEE ops,
   do not fold). Covered by pw_j_ring_array where applicable; no new
   struct body. See PROGRESS-J now27. */

/* J now28 addendum (2026-12-11): F s609 C2S idx8 (wire 0x09 repair_vehicle)
   group + H s402 env-ring bodies ring-screen notes. Stub idx8 @0x140235165
   0 divs in-stub (alloc 0x48 + stamp 9 + vt 0x140b1df50 + qword/dword seeds,
   jmp 0x140234fc3 REDIRECT into idx1-INLINE append: div @0x140235006 +
   shared stamp @0x140236ccb, 2 total, standing now19 terms); codec
   @0x140231a50 0 divs (119 insns scoped, SINGLE-home 5xi32+24B+i32 stream
   lanes, standing F row); host leg @0x140856b96 0 intdivs (37 insns:
   elem-fetch 0x1408af590 + maker calls; peer ring @api+0x1c0 walk div
   lives in getter callee standing terms). Maker @0x14022c320 append div
   @0x14022c408 RECORDED envelope-shape (grow max(2cap,0x20) quoted
   @0x14022c3da-eb, head load-only @0x14022c3fe, queue birth uncensused).
   H s402 env ring ctx+0x78 {entries,cap@+0x80,head@+0x84,count@+0x88},
   T=160 entries (stride (rem*5)<<5): ctor-zero @0x1402c1d70, append-init
   @0x1408d07f0 (resize160 @0x1408e98f0, grow max(2cap,0x20)), maintenance
   shrink cap/2 @0x1402c3105-16 -- caps pow2, heads zero by construction.
   Predicate @0x1402c2cb0 div @0x1402c2ce5, maintenance walks/shift
   @0x1402c2f2a/@f5d/@fb9/@3044/@3057, point-sample ring legs
   @0x1402c3e8f/@40ef: MASK-ELIGIBLE definition-style terms (count gates
   present; head term retained). Bilinear @0x1402c35f0 div @0x1402c363a
   on {entries@+0xb8,cap@+0xc0,head@+0xc4,count@+0xc8} T=232: STAY DIV
   (birth uncensused; count test present). Clock-entry @0x1402c6ba0 spawn
   div @0x1402c6c37 RECORDED envelope (grower @0x1408f10e0 T=464
   imul 0x1d0 @0x1408f1102, max(2cap,0x20) quoted @0x1402c6c0c-1d, head
   load-only @0x1402c6c29); ring-loop divs @0x1402c6dbd/@f90/@f9a STAY DIV
   (birth uncensused). Weather apply twins @0x1402c3910/@39f0 peer-ring
   divs @0x1402c396e/@3a35 already standing J peer-ring lines (STAY DIV
   via getter terms; spans re-walked above concur). Covered by
   pw_j_ring_array where applicable; no new struct body.
   See PROGRESS-J now28. */

/* now29 addendum (2026-12-11): mission-editor slot_1_init pushes onto two
   T8 ptr rings on the editor `this` object (rsi=rcx @0x140815f84):
   ring_b8728 {entries@[this+0xb8728], cap@[+0xb8730], head@[+0xb8734],
   count@[+0xb8738]} -- header formed as lea [rsi+0xb86f8] (rdi) + 0x30
   (@0x1408168b3/@0x140816a5f); born-zero by ui_interface_subobj_ctor
   @0x1406a63d0 ([rax]=0/[rax+8]=0 qword/[rax+0x10]=0), grown only by the
   quoted max(2cap,0x20) resize8 append @0x140816a63; and
   ring_b8bb0 {entries@[this+0xb8bb0], cap/head/count at +0xb8bb8/+0xb8bbc/
   +0xb8bc0} born-zero inline @0x140815b24-3a, pushed @0x14081f8bd.
   Caps pow2-or-0, heads==0 under observed mutation. Covered by
   pw_j_ring_array; no new struct body. See PROGRESS-J now29. */

/* now30 addendum (2026-12-11): F s610 idx9 group + H s403 scatter/catchup/
   vertex/offset + E s509 heater-slot121 + E s510 water slot134/120
   ring-screen notes. F610: stub REDIRECT (no in-stub div), leg walk via
   cursor getter + local-apply fanout walk @0x1405d5a50 div @0x1405d5a96
   STAY DIV (container birth uncensused; count gate present), maker append
   @0x14022c51f RECORDED envelope (standing line concurred). H403: scatter
   idiv @0x1402c9136 is a ctx-word count wrap (STAY DIV, not a ring cap);
   catchup T464 walks @0x1402c9878/@a0c2/@a158/@a208 STAY DIV (rcx-arg
   birth unproven) + env-ring leg @0x1402c99e3 MASK-ELIGIBLE (now28 env
   ctor/grow/shrink quotes carry); vertex div @0x1402cc36b STAY DIV
   (obj+0xb0 ring birth unproven, count gate present); offset append
   @0x1402ccb32 RECORDED envelope (grow quoted), walks/erase-shift
   @0x1402ccc97/@ccd32/@ccd8f/@ccd99 STAY DIV (rsi+0xb0 birth unproven).
   E509 heater slot121 push @0x1403efa0b/@a5b RECORDED envelope (grows
   quoted; births @+0xb8/+0x100 unproven). E510 water slot134 SFX walks
   @0x1403f13f4/@1554/@14d4/@15a6 MASK-ELIGIBLE (definition ring, E500
   tier; inners @157f/@15d1 STAY DIV content counts); water slot120
   register 14 pushes @0x1403f1748-class RECORDED envelope (grows quoted;
   births @+0xb8/+0xd0 unproven). Covered by pw_j_ring_array where
   applicable; no new struct body. See PROGRESS-J now30. */
/* now31 addendum (2026-12-11): F s611-s613 idx10/idx11/idx12 factory-stub +
   host-leg ring screens (0 intdivs in every stub/leg extent; executed divs
   stay on the standing shared-INLINE @0x140234fc3 / shared-append /
   shared-stamp terms and the maker lines @0x14022c9e0/@0x14022cac0) + H s404
   ring screens: glyph_quad_emit_six @0x1402e63b0 (8 divs, T24 batch grows
   quoted, RECORDED), close-wait @0x1402e71c0 (1 slot div, STAY DIV),
   reply-callback @0x1402e75b0 (1 fail-arm slot div, STAY DIV), transform-
   spawn @0x1402f6e60 (2 appends RECORDED + 8 grid-index divs STAY DIV;
   [rdi+0xc] stores there are grid counts, not ring heads), box-fill
   @0x140300e60 (2 appends RECORDED, resize40 grows quoted). Covered by
   pw_j_ring_array where applicable; no new struct body. See PROGRESS-J now31. */
/* now31b addendum: F s614 idx13 stub/leg screens (0 in-extent intdivs,
   standing shared terms) + E s512 zero-intdiv band citation (water
   slot142 fused pose / slot133 fa470, E sec L ZERO integer div sites;
   no pw_j_ring_array header quoted). No new struct body. See now31. */

/* now32 addendum: F-prescribed idx14 group pre-screen (stub @0x1402352e0
   REDIRECT 0 intdivs + host leg @0x1408570af 0 intdivs -- standing idx1-inline
   @0x140235006 + shared stamp @0x140236ccb terms only) + idx15 head peek
   @0x14023530f (alloc 0x28 stamp 0x10 vt 0x140ba4e90 REDIRECT-class head,
   0 intdivs in 12-insn window -- NOT screened as group). No new struct body.
   See PROGRESS-J now32. */
/* now33 addendum (2026-12-11 04:0x UTC): E s513 band ring screen -- torque ring at
   [this+0x340] {entries@+0x340,cap@+0x348,head@+0x34c,count@+0x350}, T=256 entries
   (resize256 @0x1408e4af0 shl 8), sole growers fcbc0 x4 max(2cap,0x20); fd250 rings
   [this+0xb8]/[this+0xe8] T8 via resize8. Divs unguarded at sites (E s513 secL);
   caps pow2-or-0 by grow rule, heads load-only in screened extents. No new struct. */

/* now34 addendum (2026-12-11): F s615 idx14 FULL-group ring screen (stub+codec+
   replycodec+leg zero-traffic; builder @0x14022cb70 standing RECORDED) + H s405
   particle pool :1298-:1315 ring screens (ring40 pop STAY DIV wrap-once; emitter+
   slot-node+tri+entry128+dir+effect appends RECORDED envelope-shape; colour
   idivs STAY DIV runtime divisors; extent inner pops STAY DIV; ring96 pop-walk
   STAY DIV; ring72 shift-compact mask-eligible NOT joined; 3050c0 ring96 spawn
   divs carry standing JOINED family terms; host-walk STAY DIV; deferred-spawn
   divs STAY DIV). pw_j_ring_array covers all headers; no new struct body.
   See PROGRESS-J now34. */

/* now35 addendum (2026-12-11): F s616 idx15 FULL-group ring screen (stub/leg/codec/ctor/reply
   zero in-extent intdivs beyond standing idx1-inline @0x140234fce-5006 + shared terms) +
   E s514 torque band ring screen (fd610 tick 3 unguarded intdivs over [this+0x340] ring
   {entries@+0x340,cap@+0x348,head@+0x34c,count-word@+0x350}; fused fdd40/fdd72/fde99 +
   fe0e0/fe135/fe15d/fe20a/fe4cd + gaps fe040/fe0d0 zero intdivs). pw_j_ring_array covers
   the torque header; no new struct body. See PROGRESS-J now35. */

/* now36 addendum (2026-12-11): F s617 idx16 FULL-group ring screen (stub REDIRECT
   + leg BUILDER fan-out + codec/reply zero in-extent intdivs beyond standing
   shared-INLINE @0x140234fce-5006 + shared terms; builder @0x14022cc40 grow/div
   @0x14022ccd7/@0x14022ccf4 standing RECORDED). pw_j_ring_array covers headers;
   no new struct body. See PROGRESS-J now36. */

/* now36b addendum (2026-12-11): H s406 pool :1316-:1335 ring screens (payload128/140/d0
   appends RECORDED envelope-shape with resize8 grows quoted; falloff max STAY DIV walk;
   weighted-append callee-div NO item at extent; env positional STAY DIV already-J-lined;
   hp scan/append STAY DIV already-J-lined; oil slot STAY DIV; buffer-ctor/wireframe/
   serialize/init-construct zero-intdiv NO ring item; hf get/add/sibling/commit/regen/
   sample standing J terms concur fresh where already lined) + E s515 band screens
   (fe540/febd0 zero intdivs, NO pw_j_ring_array header). No new struct body.
   See PROGRESS-J now36. */

/* now37 addendum (2026-12-11): F s618 idx17 FULL-group ring screen (stub
   @0x140235382 INLINE-slot0-in-stub zero-div; leg @0x14085729e zero-div; builder
   @0x14022cd20 inline push 1 div RECORDED-NOT-JOINED; codec @0x14008fce0 +
   reply @0x14021e660 zero-div NO ring item; queued78ec producer standing
   enqueue terms). pw_j_ring_array covers headers; no new struct body.
   See PROGRESS-J now37. */

/* now38 addendum (2026-12-11): E s516 torque/pump/sign band ring screens (pump
   slot134 def+0x240 0x38-stride table header {entries@+0x240,cap@+0x248,head@+0x24c,
   count@+0x250} STAY DIV unguarded-cap; pump slot120 five-lane T8 rings at
   this+0xb8/+0xd0/+0x100 RECORDED envelope-shape grows resize8 max(2cap,0x20);
   slot107 fused float divss constants NO int ring item; feff0/ff0b0/ff390/ff590/
   ffa60/ffb60/ffdf0/400230/4002c0/4006a0 + gap leaves zero intdivs NO ring item).
   pw_j_ring_array covers the def+0x240 + this+0xb8/d0/100 headers; no new struct
   body. See PROGRESS-J now38. */

/* now39 addendum (2026-12-11): F s619 idx18 FULL-group ring screen (stub
   @0x1402353b6 INLINE-slot0-in-stub zero-div; leg @0x1408572fc COMPOUND
   lookup-or-apply+builder zero-div; builder @0x14022cdc0 inline push 1 div
   RECORDED-NOT-JOINED; codec @0x14021fde0 + reply @0x14021f870 zero-div
   NO ring item; queued74/queued78 producers standing enqueue terms).
   pw_j_ring_array covers headers; no new struct body.
   See PROGRESS-J now39. */

/* now40 addendum (2026-12-11): F s620 idx19 FULL-group ring screen (stub
   @0x1402353ee INLINE-slot0-in-stub zero-div; leg @0x1408573a1 PURE pair-walk
   fan-out zero-div; builder @0x14022ce80 inline push 1 div RECORDED-NOT-JOINED;
   codec @0x14021fde0 + reply @0x14021f870 zero-div NO ring item; queued78
   producer standing enqueue terms) + E s517 sign band screens (400700/4009b0/
   400b30/402100/402140/40255e zero-intdiv; 400b50 slot76 two split-string
   [rbp-0x38] div lanes STAY DIV frame-local vector; 402192 float divss const
   300.0 @0x140bb4c80 NO int ring item; 402580/402630 successor head-only
   zero-div cit.) + H s407 pool screens (ring_probe/spawn/tile-spawn append
   divs STAY DIV standing rule; other 17 bodies zero intdivs incl. def
   ctor/init/reset NO ring header beyond standing def-ring map).
   pw_j_ring_array covers headers; no new struct body.
   See PROGRESS-J now40. */

/* now41 addendum (2026-12-11): H406 payload-tail re-window (now36 finding 4b
   discrepancy CLOSED): 310180 = 2 intdivs (append @0x1403102d0 + tail
   [rbx+0x28] @0x1403102fd); 310330 = 2 (append @0x140310498 + tail
   [rbx+0x40] @0x140310516); 310550 = 2 (append @0x1403106e8 + tail
   [rbx+0x8] @0x140310714, ret @0x14031073c inside extent); 310740 falloff =
   5 in-body (esi x4 + r14d @0x1403109df), NOT 6. All RECORDED envelope /
   STAY DIV terms unchanged; pw_j_ring_array covers the ring headers;
   no new struct body. E518 successor zero-div controls (402580/402630)
   cited now41. See PROGRESS-J now41. */

/* now42 addendum (2026-12-11): F s621 idx20 FULL-group ring screen (stub
   @0x140235426 INLINE-slot0-in-stub zero-div; leg @0x140857778 DIRECT-CALL
   delegate zero-div; delegate @0x140783f30 19 intdivs delegate-internal
   (T624-class @0x14078409a + flats) RECORDED/STAY-DIV; codec @0x14021de90
   shared-38 zero-div NO ring item standing lines; replycodec @0x14023c390
   zero-div control; replymaker @0x14023dae0 + currencymaker @0x14022d250
   1-div envelope controls; queued78 window standing enqueue terms).
   pw_j_ring_array covers headers; no new struct body.
   See PROGRESS-J now42. */

/* now43 appends (ring screens of landed F s622 / E s518 / H s408): no new struct body minted.
   - C2S 0x16 session ring {buf@+0x1c0,cap@+0x1c8,head@+0x1cc,count@+0x1d0} on the delegate arg
     (rdi=r8 session object @0x140788daf): read walked div [rdi+0x1c8] @0x140788dc2, heads load-only
     (harness pw_j_ring_array covers the header shape). STAYS DIV (instance caps unproven).
   - Electric slot120 rings @this+0xb8 (ring A) / @this+0xe8 (ring B): resize8 appends, heads
     load-only (fresh census 0 head stores) -- pw_j_ring_array shape, no new body.
   - Def nested ring @def+0x240 {buf@+0x240,cap@+0x248,head@+0x24c,count@+0x250} born-zero in
     def ctor @0x1403178fa-908 (qword [rdi+0x248]=rsi covers cap+head) -- same def-ring family
     as owner+0x240 SFX ring; entries 0x38 stride. */

/* now44 addendum (2026-12-11): ring screens of landed F s623/s624 + E s519/s520
   + H s409; pw_j_ring_array covers every header below; no new struct body.
   - C2S 0x17 session ring {buf@+0x1c0,cap@+0x1c8,head@+0x1cc} on the delegate arg
     (r14 session object @0x140788e48-5a): read walked div [r14+0x1c8] @0x140788e53,
     heads load-only. STAYS DIV (instance caps unproven).
   - Train slot127 rings: ring1 grows resize24 0x1408e1930 @0x14040549e (min 0x20),
     ring0 grows resize8 @0x1404054eb; owner table at [rbp+0x58] {buf@+0x90,
     count-divisor@+0x98, seed@+0x9c, count-gate@+0xa0} stride 0x60 -- composite
     table walk, NOT a pw_j_ring_array cap index (div [r8+0x98] @0x140405522 STAYS DIV).
   - Train slot120 (s520 instance of the s518 electric slot120 shape): registry
     rings @this+0xb8 / @this+0xe8 / @this+0x100, resize8 appends, heads load-only.
   - H s409 instance rings @component+0xb8 (logic-slots xfer buf@+0xb8/cap@+0xc0/
     head@+0xc4), first H owner ring at holder rdi (slot192 push buf@[rdi]/cap@+0x8/
     head@+0xc/count@+0x10, elem stride 0x80), def SFX ring again at
     {buf@rsi+0x240,cap@rsi+0x248} stride 0x38 (slot134 find x12), component rings
     @r15+0x308..0x314 (slot100 walk) and @r14+0x320..0x32c (slot68 emit walk) --
     STAYS DIV carried wherever instance caps are unproven.
   See PROGRESS-J now44. */

/* now45 addendum (2026-12-11): ring screens of landed F s625 + E s521;
   pw_j_ring_array covers every header below; no new struct body.
   - C2S 0x19 purchase_island: stub/leg zero-traffic hosts; builder 0x4a
     append onto [[peer]+0x108]+0x18 queue (resize8 max(2cap,0x20), heads
     load-only); apply walks world+0x64b8 T624 ring {buf@+0x64b8,cap@+0x64c0,
     head@+0x64c4,count@+0x64c8} stride 0x270 -- the J 16:58/17:05 proven
     pow2/head==0 ring. Inner entry-field div [r9+0x78] NEVER mask.
   - Train s521: slot68/slot93/slot106-leaf/408100-successor zero intdivs
     (controls); slot107/slot108 OWNED -- no J census, no claim.
   See PROGRESS-J now45. */

/* now46 addendum (2026-12-11): ring screens of landed F s626 + E s522;
   pw_j_ring_array covers every header below; no new struct body.
   - C2S 0x1a purchase_islands_all: stub/leg zero-traffic hosts (singleton
     write + rotating-entry + pair-walk leg has no in-extent intdiv);
     apply/builders are the already-recorded F625 bodies (same addresses,
     standing J lines) -- no new header in this group.
   - Train s522 band: helper 408100 + slot142 logical (408c00 + GAP tail
     408d3c) + slot0 dtor 408ee0 -- all ZERO intdivs (controls); sole
     "head" signals are the GAP-tail [.pdata] overlap artifact and the
     dtor/free zero-stores at +0x39c/+0x2c (not ring heads).
   See PROGRESS-J now46. */

/* now47 addendum (2026-12-11): D s1023 terrain-dir append twins ring screen;
   pw_j_ring_array covers the owner+0x30 header; no new struct body.
   - terrain_dir_node_append_30h @0x1401a7980 {buf@owner+0x30,cap@+0x38,
     head@+0x3c,count@+0x40}: tail-jmp slot_ptr_array_append_init @0x1408f4750
     @0x1401a7b15 over lea rcx,[rbx+0x30]; standing J line 1279 carries it.
   - twin @0x1401a7b20: INLINE shape of the same append on the same header
     (rcx homed rdi @0x1401a7b44; grow-if-full `lea edx,[r8+r8]`/0x20-floor/
     cmovb @-cb4-bf -> resize8 @0x1401a7cc6 rcx=lea [rdi+0x30]; count++
     [rdi+0x40] @-cd2-d4; head LOAD [rdi+0x3c] @-cd7 dec-in-reg; div r8d
     @-ce0; store [rax+rdx*8] @-ce7). NEW J line this session.
     RECORDED-NOT-JOINED on standing envelope terms (grow max(2cap,0x20)
     quoted, heads load-only; owner birth/ctor uncensused).
   See PROGRESS-J now47. */

/* now48 addendum (2026-12-11): ring screens of landed F s627 + E s523 +
   H s410; pw_j_ring_array covers every header below; no new struct body.
   - C2S 0x1b get_vehicle_data: stub/leg/codec zero-traffic hosts; apply
     @0x140787540 carries 8 divs -- lookup ringA {+0x4cb0/+0x4cb8/+0x4cbc/
     +0x4cc0} + ringB {+0x30/+0x38/+0x3c/+0x40} + peer {+0x1c0/+0x1c8/
     +0x1cc/+0x1d0} + sender {+0x148/+0x150/+0x154/+0x158} STAYS DIV
     (holder/session instances); stack T48 {buf@[rbp-0x20]} + T32
     {buf@[rbp+0x8]} + delivery append {buf@[r15]} RECORDED mask-eligible
     on quoted max(2cap,0x20) grows (births: stack zero @0x14078770a-e
     + delivery holder uncensused). Notify @0x1402370c0 zero-div.
   - Steam s523: stubs fa0/fc0 + int serializer 408fe0+409006+40b107
     (81x xml_int_reader @0x1408f3920) + steam ctor 40b460 -- ZERO intdivs;
     [rdi+0xc] hits are xml-node fields, NOT ring heads. No ring item.
   - H s410 pool: seat/engine slot120 registers (clear-zero @0x1402f13e0
     + resize8 max(2cap,0x20) appends, 11/12 divs RECORDED-NOT-JOINED);
     seat slot107 single div STAYS DIV ([rsi]-chain instance); engine
     slot134 def+0x240 cap divs STAYS DIV recorded (now43 falsifier);
     engine slot107 derived-modulo div STAYS DIV (non-ring).
   See PROGRESS-J now48. */

/* now49 addendum (2026-12-11): ring screens of landed F s628 + E s524 +
   H s411 pool; pw_j_ring_array covers every header below; no new struct body.
   - C2S 0x1c edit_vehicle: stub/leg/codec zero-traffic hosts; apply
     @0x140787fb0 carries 16 intdivs -- peer/sender instances
     {[rdi+0x1c0]/[r8+0x1c8]} + lookup ringB {+0x30/+0x38/+0x3c/+0x40} +
     ringA {+0x4cb0/+0x4cb8/+0x4cbc/+0x4cc0} + secondary {[r11+0x18]}
     + doubled-array {[r14+0x8]} + tile {[rdi+0x64c0]} + [rdi+0x8] +
     [rsi+0xf8] STAYS DIV (holder/session/world instances); sender-
     delivery append {buf@[rsi],cap@[rsi+0x8]} resize8 @0x140788be1
     max(2cap,0x20) RECORDED mask-eligible (birth uncensused).
   - Steam s524: slot121 seed float-only; slot127 builder 79 divs
     (paired resize24+resize8 appends @this+0x4c0 + anchor ring
     @this+0x130 clear-zero [rbx+0xc]=0 @0x14040b806 + def+0x98 walk)
     RECORDED; slot120 register 12 divs RECORDED; slot3 ctor 13x
     callee finds SCREENED; slot134 def+0x240 STAYS DIV (now43
     falsifier); slot135/slot4 zero-div; slot105 register 4 divs
     RECORDED; gap176 leaves zero-div (callback ANCHOR-MISS noted);
     slot92 successor single append RECORDED.
   - H s411 pool: jet slot120 (15 divs) + jet74 (8) + multi142 (6)
     appends RECORDED on quoted grows; jet107 (2 intdivs) + jet92 (1)
     + multi94 (2) + multi67 (2) STAYS DIV (provenance unpinned);
     jet100 stack ring STAYS DIV ([rdi+0xc] store is ptr field);
     jet108 dual rings @+0x408/+0x420 STAYS DIV; multibody slot3 +
     button slot134 def+0x240 STAYS DIV (now43 falsifier, entry-field
     divs NEVER mask); all other pool heads zero-div controls.
   See PROGRESS-J now49. */

/* now50 addendum (2026-12-11 04:57 UTC): F s629 C2S idx28 teleport group +
   E s525 steam successors 0x140414bc0/0x140415190/0x1404155f0 ring screens.
   F apply 0x140789180: THREE inline sender-delivery appends into ring
   {buf@[r13+0x18],cap@[r13+0x20],head@[r13+0x24],count@[r13+0x28]} (grow
   resize8 max(2cap,0x20) @0x1407895bc/@0x14078970f/@0x1407898aa; append divs
   @0x1407895d9/@0x140789729/@0x1407898c7, head LOAD dec-in-reg) -- mask-
   eligible envelope terms, RECORDED-NOT-JOINED (holder birth owed). All
   other apply divs STAY DIV (ringB/ringA/secondary/peer/gather/entry-field/
   tile walks; @0x140789a2c div esi is a midpoint, not a cap). Builders
   0x14022deb0 (0x5e sender) + 0x14022d780 (0x55 others) envelope appends
   re-confirmed quoted-grow, RECORDED-NOT-JOINED. E s525 slot100 successor
   @0x140414bc0: gather div r15d @0x140414f50 is a stack-temp cursor modulo
   (RECORDED-NOT-JOINED); append div @0x140414fac into {buf@[rbx],
   cap@[rbx+0x8],head@[rbx+0xc],count@[rbx+0x10]} grow resize48 max(2cap,0x20)
   @0x140414f8c -- mask-eligible quoted-grow, RECORDED-NOT-JOINED (rbx holder
   birth uncensused). Successors @0x140415190/@0x1404155f0 zero-div controls.
   No new struct body; pw_j_ring_array covers all headers. See PROGRESS-J now50. */

/* now51 addendum (comment only, no new struct body): F s630 gated-pair-walk leg
   fan-outs over [rdi+0x1c0] pair ring (helpers 0x1408afea0/ae90/89d1c0/af590,
   cursor getter 0x1408af590 fresh-windowed) -- read-only staging, 0 intdivs in
   extent; H s411 jet slot120 appends into this+0xb8 (9 grows max(2cap,0x20),
   ebp=0x20 @0x140352d29) RECORDED-NOT-JOINED (birth uncensused). pw_j_ring_array
   covers all headers named in findings 2-3. */

/* now52 addendum (comment only, no new struct body): F s631 sender-only leg
   @0x14085873d straight-line to maker 0x14022dbe0 (envelope append div
   @0x14022dc57, recorded-not-joined envelope terms already recorded);
   D s1026 vec3 twin @0x140175740 float-only, no ring header. pw_j_ring_array
   covers all headers named in findings 2-3. */

/* now53 addendum (comment only, no new struct body): E s526 nuclear band
   ring terms -- slot127 this+0x1f8 T24 ring {buf@[r14],cap@[r14+0x8],head@[r14+0xc],
   count@[r14+0x10]} + this+0x130 T8 ring {buf@[rbx],cap@[r13+0x138],head@[r13+0x13c],
   count@[r13+0x140]} appends (grow resize24/resize8, head LOAD dec-in-reg, envelope-shape);
   slot120/successor this+0xb8 T8 register rings (clear 0x1402f13e0 + quoted grows);
   def+0x90 named96 finds + def+0x240 named56 finds (definition terms, STAY DIV);
   entry-field divl [r8+0x28] NEVER mask. F s632 idx31 tail-drop: no leg header.
   pw_j_ring_array covers all headers named in findings 2-4. */

/* J now54 addendum (2026-12-11 05:08 UTC): H s412 ring-screen notes only --
   camera slot120 @0x140362f30 ring@this+0x100 (1 append div @0x140362fac) +
   ring@this+0xb8 (12 append divs @0x140362ff1-class, cleared by 0x1402f13e0);
   microhelper prefill @0x140372230 global-list find rings @[0x140d1ee28]+rbx
   (4 find divs, read-through) + append ring@r12+rbx resize16 x2;
   microcomp function ctor @0x1403762e0 (4 appends incl ring@rsi+0x38 div
   @0x14037646d) + memory ctor @0x1403776a0 (4 appends incl ring@r14+0x38 div
   @0x14037781d) -- all quoted-grow envelope terms, heads LOAD-only, births
   uncensused, RECORDED-NOT-JOINED. Microlog scans @0x1403748e0/a9f0/b30 +
   clamp ctor @0x140376c70 + camera slot3 @0x140363760 standing J lines
   concurred fresh (censuses byte-identical). pw_j_ring_array covers all
   headers named; no new struct body. */

/* J now55 addendum (comment only, no new struct body): F s633 idx32
   (stub @0x1402355ec INLINE alloc-0x10 zero-seed + leg @0x1408579ca
   GATED-SCAN) + F s634 idx33 (stub @0x140235620 REDIRECT alloc-0x30
   3-qword+byte-seed + leg @0x140857a91 LOOKUP+APPLY+FAN-OUT) ring-
   screens -- zero in-extent intdivs/head stores fresh; executed divs
   stay on standing shared-append @0x140234fce-heads div @0x140235006
   (+ makers @0x14022deb0/@0x14022d780 envelope terms concurred).
   Despawn walk @0x1405d48b0 div [r12+8] @0x1405d48f2 STAY DIV
   (generic ring walk, heads LOAD-only). D s1028 float-NaN lane
   (store3 @0x140175510 verbatim) -- no ring item. pw_j_ring_array
   covers all headers named; no new struct body. */

/* now56 addendum (2026-12-11): F s635 idx34 + E s527 ski/weapon ring screens.
   F idx34: stub @0x140235692 CTOR-CALL INLINE class (alloc 0xa0 + ctor 0x1402323a0 +
   INLINE slot0 + jmp shared-append @0x140234fce) -- opposite placement to idx33 REDIRECT;
   leg @0x140857cd4 UNGATED-SPAWN zero in-extent intdivs. No new struct.
   E s527 ski slot107/slot68 share a 0x90-stride ring family reachable via
   [rdi+0x2e8] entries / [rdi+0x2f0] cap / [rdi+0x2f4] head (div [rdi+0x2f0] sites) and a
   [rsi+0x300] view {entries@[rsi],cap@[rsi+8],head@[rsi+0xc]} whose only [+0xc] store is a
   header-zero clear @0x1404249cc (rbx==0) -- read-walk STAY DIV terms, births uncensused.
   Weapon slot120/slot67 cursor+T8 walks STAY DIV; weapon slot3/helper def-find family
   (cap [rsi+0x248]-class) STAY DIV. Covered by pw_j_ring_array; no new struct body. */

/* now57 addendum (2026-12-11): H s413 microcomp ctor appends reuse the standing
   @this+0x38 in-ring / @+0x20 out-ring envelope shape {entries@+0x38,cap@+0x40,
   head@+0x44,count@+0x48} with resize8 grows (pid/compwrite-bool/func8in/updown/
   advpid/compwrite-f32large ctors) -- RECORDED-NOT-JOINED quoted-grow terms.
   up_down slot12 T4/T8 walks ({[rbx+0x60]/[rbx+0x68]/[rbx+0x6c]}, {[rbx+0x78]/
   [rbx+0x80]/[rbx+0x84]}) STAY DIV. E s528 0x140430c37 div ecx is a cmovb-clamped
   field divide, NOT a ring slot. Covered by pw_j_ring_array; no new struct body. */

/* now60 addendum (2026-12-11): F s638 idx37 ring screen -- stub/codec/leg
   zero-div controls; spawn callee 0x1405467c0 appends onto the same
   [r15+0x18438] sink ring header shape {entries@+8,cap@+0x10,head@+0x14,
   count@+0x18} (RECORDED-NOT-JOINED). Covered by pw_j_ring_array; no new
   struct body. */

/* now61 addendum (2026-12-11): H s415 :1496-:1515 microprocessor/logic
   ring screen -- rebuild-collect @0x140394840 + slot-builder @0x140394f90 +
   lookup-remove @0x140391b10 censused fresh (append legs RECORDED-NOT-JOINED
   quoted-grow envelope terms; read/collect/source-scan/remove-shift legs
   STAY DIV); slot76-dispatch @0x140395660 peeked read-only for H s416.
   Covered by pw_j_ring_array; no new struct body. */

/* now62 addendum (2026-12-11): D s1034 cd020/cd030 ring screen -- cd020 ring
   {entries@[embed+0xcd018],cap@[+0xcd020],head@[+0xcd024],count@[+0xcd028]}
   (remove_at-style read/remove legs in fixed_step @0x14086a4c0, STAY DIV;
   shrink resize8 @0x14086c292) and cd030 ring
   {entries@[embed+0xcd030],cap@[+0xcd038],head@[+0xcd03c],count@[+0xcd040]}
   (read legs in host @0x140855e20 + fixed_step, STAY DIV; count-neighbour
   guard, births uncensused). Covered by pw_j_ring_array; no new struct body. */

/* now63 addendum (2026-12-11): E s530 rocket band + H s416 pool ring screens --
   rocket slot120 appends over ring @this+0xb8 (grow resize8 max(2cap,0x20))
   and slot127 rebuild over tail ring @this+0x780 (resize24) + head ring
   @this+0x130 (resize8, clear-zero head @0x140439bbf) RECORDED-NOT-JOINED;
   rocket slot134 def+0x240 SFX-ring cap divs STAY DIV carried (now43
   falsifier, count-guard @0x140438eb2); H composite slot67 @0x1403a3700
   STAYS DIV (provenance unpinned). Covered by pw_j_ring_array; no new
   struct body. */

/* now64 addendum (2026-12-11): D s1035 patched-image EH screen -- no ring
   item. Owners 2895e0/ab5e0 + callee 8d8cf0 carry UNW_FLAG_EHANDLER ->
   0x1409a0900 (D s1035 finding 2); cave PCs .pdata-uncovered by
   construction (finding 1). J-side fresh censuses (see PROGRESS-J now64):
   2895e0 tile-modulo div r10d @0x140289695 STAYS DIV (non-ring, standing
   SYMBOLS-J terms); ab5e0 3 divs standing; 8d8cf0 release-loop read div
   [rbx+0x8] @0x1408d8d97 STAYS DIV (count-gated read, grower uncensused).
   Covered by pw_j_ring_array; no new struct body. */

/* now65 addendum (2026-12-11): F s639/s640 C2S idx38/idx39 ring screens --
   zero new ring struct: idx38 (spawn_fish, REDIRECT @0x140235aa1 ->
   0x140234fc3) and idx39 (update_tile_state, INLINE @0x1402356ec + DIRECT
   jmp 0x140234fce) share standing idx1 envelope terms (div @0x140235006);
   idx39 callee 0x140589390 dedup ring {entries@[ctx+0x178],cap@[ctx+0x180],
   head@[ctx+0x184],count@[ctx+0x188]} 12B elems {u16 key@+0,i32 gx@+4,
   i32 gy@+8}, grow resize12 0x1408e5170 max(2cap,0x20) @0x14058945f,
   append div @0x140589479 mask-eligible-on-quoted-grow RECORDED-NOT-
   JOINED (grid birth uncensused), search div @0x140589415 STAYS DIV,
   bucket div [rcx+0x48] @0x1405893dd NEVER mask (not a ring cap).
   Covered by pw_j_ring_array; no new struct body. */

/* now66 addendum (2026-12-11): E s531 rocket tail + H s417 wheel pool ring
   screens -- zero new ring struct: E slot92 push ring {entries@[r13+0x30],
   cap@[r13+0x38],head@[r13+0x3c],count@[r13+0x40]} T8 grow resize8
   max(2cap,0x20) @0x14043d374, append div @0x14043d391 mask-eligible-on-
   quoted-grow RECORDED-NOT-JOINED (spawn-lane birth uncensused); E slot100
   ring @this+0x1a0 {buf@+0x1a0,cap@+0x1a8,head@+0x1ac,count@+0x1b0} T48 grow
   resize48 @0x14043d8f4/@0x14043de04, appends RECORDED-NOT-JOINED, 19e2d0
   index divs STAY DIV; E slot68 div [rdi+0x1a8] @0x14043e2c4 STAYS DIV
   (composite read); H wheel107 divs [rsi+0x8]/[rdi+0x338] + wheel68 divs
   [rdi+0x338] STAY DIV. Covered by pw_j_ring_array; no new struct body. */

/* now67 addendum (2026-12-11): F s641 C2S idx40 ring screen -- zero new ring
   struct: idx40 (get_vehicle_state wire 0x29, INLINE @0x140235724 + DIRECT
   jmp 0x140234fce) shares standing idx1 envelope terms (div @0x140235006);
   host leg makers 0x14022d3e0/0x14022d4a0 append divs @0x14022d474/
   @0x14022d534 stand RECORDED-NOT-JOINED (quoted max(2cap,0x20) grow,
   peer-queue birth uncensused). Codec 0x14021de90 zero ring traffic
   (standing line). Covered by pw_j_ring_array; no new struct body. */

/* now68 addendum (2026-12-11): E s532 flare band + F s642 C2S idx41 ring
   screens -- zero new ring struct: flare slot120 appends over ring
   @this+0xb8 (grow resize8 max(2cap,0x20), divs @0x140440a0f/@0x140440a57)
   RECORDED-NOT-JOINED (birth uncensused, SHARED-3 body); flare slot67
   UI-ctx divs @0x140440cf5/@0x140440d77/@0x140440f35/@0x140440fb7 STAY DIV
   (struct-field divisors, NOT pw_j_ring_array caps); F idx41 stub/leg
   zero divs (standing shared-append + apply/maker terms stand).
   Covered by pw_j_ring_array; no new struct body. */

/* now69 addendum (2026-12-11): F s643 C2S idx42 + E s533 modular slot120/121
   ring screens -- zero new ring struct: idx42 stub/leg zero divs (standing
   shared-append + maker :1570 terms stand); E s533 modular slot120 head +
   switch bodies 0x140442383/0x140442a14 append divs (16 + 72, all resize8
   max(2cap,0x20) quoted-grow, div r9d/r8d variable caps, 0 head stores)
   RECORDED-NOT-JOINED (ring @[rbx] birth uncensused); slot121 gap leaf
   zero divs. Covered by pw_j_ring_array; no new struct body. */

/* now70 addendum (2026-12-11): E s533 modular slot134/135/4 + H s418
   winch/indicator ring screens -- zero new ring struct: slot134 match
   walks over def SFX56 ring {buf@def+0x240,cap@+0x248,head@+0x24c,
   count@+0x250} div r12d (cap) STAY DIV def-finder read terms; found-leg
   [entry+0x2c]/[entry+0x28] divl NEVER; slot135 LOGICAL + slot4 gap leaf
   zero intdivs; winch slot107 zero intdivs; indicator slot107 idiv
   [rax+0x30]-1 entry-field NEVER; indicator slot87 zero intdivs.
   Covered by pw_j_ring_array; no new struct body. */

/* now71 addendum (2026-12-11): F s644 C2S idx43 + H s418 holder/clear-v2/
   serializer85 + connector/door-family slot107 ring screens -- zero new
   ring struct: idx43 stub/leg zero divs (standing shared-append @0x140235006
   + maker @0x14022e467 RECORDED terms stand); holder-ratio scan 39 intdivs
   STAY DIV read walks (4 [+0xc] clear-zero/free stores, no head writer);
   clear-v2 LOGICAL-to-ret 9 divs STAY DIV erase/drain (standing line);
   serializer85 ctx+0x1c0 scan div + append div @0x1403d8fc3 (standing line,
   head-range only); connector/door/dock/manual/sliding slot107 all zero
   intdivs. Covered by pw_j_ring_array; no new struct body. */

/* now72 addendum (2026-12-11): F s645 C2S idx44 + E s534 modular/tool
   band ring screens -- zero new ring struct: idx44 stub/leg zero divs
   (standing shared-append @0x140235006 + maker @0x14022e00d RECORDED terms
   stand; codec SHARED-38 zero divs); tool slot120 appends @this+0xb8 (x2)
   + @this+0x100 divs RECORDED-NOT-JOINED quoted-grow; E s534 modular
   slot108/142-LOGICAL/76/133/0 + tool slot142/3/76/68 + oil/tail gaps all
   zero intdivs. Covered by pw_j_ring_array; no new struct body. */

/* now73 addendum (2026-12-11): F s646 idx45 wire 0x2e ring screen -- stub
   INLINE-direct no-seed manufacture, bare-ret codec @0x14008fce0, UNGATED
   sender-state leg @0x140858c20 (2 insns, zero divs); executed div stays
   shared-append @0x140235006. index46 head @0x140235aa6 census-only.
   Covered by pw_j_ring_array; no new struct body. */

/* now74 addendum (2026-12-11): E s535 tool-END/oil_rig band + F s647 idx46
   ring screens -- zero new ring struct: oil_rig slot120 appends
   @this+0xb8 (x7) + @this+0xd0 (x3) RECORDED-NOT-JOINED quoted-grow;
   slot127 append @this+0x130 RECORDED (clear-zero head store @0x1404503e5);
   slot3 def-ring probe div [def+0x98] STAY DIV (field divisor, not cap);
   slot134 def SFX56 read walks STAY DIV + entry-field [r8+0x28] divl NEVER;
   tool slot0 ring @this+0x1b0 clear-zero only; slot135/slot76/slot93/
   slot67/slot68 LOGICAL zero intdivs; F idx46 stub REDIRECT+7-seeds/leg
   identity-gated finite apply zero divs (standing shared-append term).
   Covered by pw_j_ring_array; no new struct body. */
