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
