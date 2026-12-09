/* Worker B recovered layouts (vehicle/physics/rendering lane).
   Plain C, no includes. Offsets in comments. Base types (uintptr_t etc. are
   provided by /root/PhysicsWorks/ghidra/types/00-base.h as int32_t/uint8_t...).
   Evidence: see PROGRESS-B.md 2026-12-08 entries (r2 asm for component tables;
   REA/Ghidra pseudocode ev_21d081154c77bd7d370698a9dda8f121845263d41fa09f1d684e3ba59f2e8d9e
   for render_scene_overlay arguments). Field semantics beyond offset/use are NOT asserted. */

/* Component slot table header fields used by component_table_find_slot
   (0x140324a70): table ptr at +0x78, capacity +0x80, start index +0x84,
   count +0x88. Entries are 64 bytes. Owner is the vehicle DEFINITION
   object ([component+0x58]; vehicle_definition_ctor_reset @0x140318310,
   size 0x2d10), NOT a per-vehicle holder: rings at def+0x48/+0x60/+0x78/
   +0x90/+0xa8/+0x240 are filled once by XML loaders
   (vehicle_definition_xml_load @0x140318e30; logic_nodes loader
   @0x140903f10 inline-grow via slot_array_resize_64, couplings loader
   @0x140904280 via slot_array96_append_init), grow max(2cap,0x20), so
   caps are 0 or pow2 >=32 and heads are always 0 for definition rings
   (heads written only by ctor/clear/resize to 0). Entry64 XML fields
   (slot_entry64_from_xml @0x1402e4730): label str16 @+0x00, description
   str16 @+0x10, position int3 @+0x20, orientation @+0x2c, mode @+0x30,
   type @+0x34, flags @+0x38. */
typedef struct pw_b_component_slot_entry {
    uint8_t  raw[0x2c];          /* +0x00..0x2b label/description str16s + position int3 @+0x20 */
    int32_t  direction_raw;      /* +0x2c orientation: switch 0..5 feeds computed direction code */
    int32_t  key_a_at_30;        /* +0x30 mode: optional key compare (when flag arg set) */
    int32_t  key_b_at_34;        /* +0x34 type: always-compared key */
    uint8_t  reserved[8];        /* +0x38 flags (entry size 64) */
} pw_b_component_slot_entry;

/* Vehicle definition object ([component+0x58], size 0x2d10; no vptr).
   Only fields verified this session (REA asm of ctor_reset @0x140318310,
   xml_load @0x140318e30) plus J-corroborated offsets are named. Ring
   headers are 0x18 B {entries@+0, cap@+8, head@+0xc, count@+0x10}
   relative to each ring start. Flip/orientation byte +0x40 is set once
   at init (ctor-reset stores 0 @0x14031834b; loaders store the builder
   orientation index) and never mutated after postinit. */
typedef struct pw_b_vehicle_definition_touched {
    uint8_t  pad_000[0x40];
    uint8_t  flip_byte_040;      /* +0x040 orientation index 0..7, immutable after init */
    uint8_t  pad_041[0x48 - 0x41];
    uint8_t  surfaces_ring_048[0x18];  /* +0x048 T130 surfaces ring */
    uint8_t  buoyancy_ring_060[0x18];  /* +0x060 buoyancy surfaces ring */
    void    *logic_nodes_entries_078; /* +0x078 T64 entries ptr */
    uint32_t logic_nodes_cap_080;     /* +0x080 pow2>=32 or 0 */
    uint32_t logic_nodes_head_084;    /* +0x084 always 0 */
    uint32_t logic_nodes_count_088;   /* +0x088 */
    void    *couplings_entries_090;   /* +0x090 T96 entries ptr */
    uint32_t couplings_cap_098;       /* +0x098 pow2>=32 or 0 */
    uint32_t couplings_head_09c;      /* +0x09c always 0 */
    uint32_t couplings_count_0a0;     /* +0x0a0 */
    uint8_t  pad_0a4[0x2ac - 0xa4];
    int32_t  type_id_2ac;        /* +0x2ac definition type (factory switch key, cmp 0x42) */
    uint8_t  pad_2b0[0x2cc0 - 0x2b0];
    int32_t  engine_module_type_2cc0; /* +0x2cc0 modular-engine variant switch key */
} pw_b_vehicle_definition_touched;

/* Flag byte consulted by component_table_find_slot: byte at table+0x40 feeds
   the computed direction code. No owner struct recovered; named only as a
   field offset to avoid inventing a full layout. */

/* Component name-pair table fields used by component_table_find_by_name_pair
   (0x140324c80): table ptr +0x90, capacity +0x98, start +0x9c, count +0xa0.
   Entries are 96 bytes (couplings). Each name is a 16-byte storm_str16 view
   {buf@+0, len u32@+8, cap u32@+0xc} (pw_str_reserve @0x14017ca10 layout,
   worker J): name_a at +0x38 (buf)/+0x40(len)/+0x44(cap), name_b at
   +0x48/+0x50/+0x54, type discriminator int32 at +0x58. NOTE: this is NOT
   the 32-byte pw_msvc_string in 00-base.h (MSVC std::string); conflating
   them increases offsets. The find is a LINEAR ring scan from start over
   count entries ((start+i)%cap per entry), not a hash probe by key.
   Entry96 XML fields (slot_entry96_coupling_from_xml @0x1402fa260):
   position int3 @+0x00, orientation @+0x0c, alignment @+0x10,
   direction mat3x3 @+0x14 (identity on append_init), coupling_type str16
   @+0x38 (= name_a), coupling_name str16 @+0x48 (= name_b), coupling_gender
   int @+0x58 (= type_id), alignment_required bool @+0x5c,
   allow_bipolar_alignment bool @+0x5d. */
typedef struct pw_b_component_name_pair_entry {
    uint8_t  raw[0x38];          /* +0x00..0x37 position/orientation/alignment + mat3x3 @+0x14 */
    void    *name_a_buf;         /* +0x38 coupling_type storm_str16 buf */
    uint32_t name_a_len;         /* +0x40 storm_str16 len */
    uint32_t name_a_cap;         /* +0x44 storm_str16 cap */
    void    *name_b_buf;         /* +0x48 coupling_name storm_str16 buf */
    uint32_t name_b_len;         /* +0x50 storm_str16 len */
    uint32_t name_b_cap;         /* +0x54 storm_str16 cap */
    int32_t  type_id;            /* +0x58 coupling_gender: compared to caller type arg */
    uint8_t  reserved[4];        /* +0x5c alignment_required, +0x5d allow_bipolar (entry size 96) */
} pw_b_component_name_pair_entry;

/* storm_str16 (16 bytes): the string type used by pw_str_reserve
   @0x14017ca10 / pw_str_assign_cstr @0x14017b4a0 / pw_str_reset_empty
   @0x14017b550 / mm_string_destroy @0x14017b520. Fresh zeroed instance
   heap-allocs a >=0x20 buffer on first reserve (no SSO buffer). */
typedef struct pw_b_storm_str16 {
    char    *buf;                /* +0x00 heap buffer (aligned_malloc/realloc) */
    uint32_t len;                /* +0x08 length (bytes/chars incl. semantics per caller) */
    uint32_t cap;                /* +0x0c capacity, pow2 >= 0x20 after reserve */
} pw_b_storm_str16;

/* render_scene_overlay (0x140832c80) arg1 object, fields actually touched in
   its pseudocode. NOT a complete class layout. */
typedef struct pw_b_render_overlay_arg1 {
    uint8_t  pad_000[8];         /* +0x00 */
    void    *ptr_008;            /* +0x08 : passed as arg1 to FUN_1406be1b0 */
    uint8_t  pad_010[8];         /* +0x10 */
    void    *ptr_018;            /* +0x18 : passed as arg2 to FUN_1406be1b0 */
    uint8_t  embedded_obj_020[8];/* +0x20 : object whose vtable slot 0 is called with this=arg1+0x20 */
    uint8_t  blob_028[0x80];     /* +0x28 : 128 bytes memcpy'd (FUN_1409a1120) into local stack buffer */
    uint8_t  pad_0a8[0x1f0];     /* +0xa8..0x297 */
    float    field_298;          /* +0x298 : copied to a local feeding FUN_1406be1b0 setup */
    uint8_t  pad_29c[0x54];      /* +0x29c..0x2ef */
    uint8_t  field_2f0[8];       /* +0x2f0 : address passed to FUN_1401e4360(arg1+0x2f0, arg2) */
} pw_b_render_overlay_arg1;

/* c_game_state_character_editor vtable @ 0x140b1eba0 (22 slots, 0x140b1eba0..
   0x140b1ec48 in .rdata; RTTI COL ptr @ 0x140b1eb98 -> COL 0x140bee9e8 ->
   TypeDescriptor 0x140cd5198 ".?AUc_game_state_character_editor@@").
   Slot 7 (0x140b1ebd8) = render_scene_overlay @ 0x140832c80. Its arg1 object
   IS c_game_state_character_editor: pw_b_render_overlay_arg1 above is that
   class's touched fields only (complete layout NOT recovered). Constructor
   @ 0x140831e60: +0x00 vftable, +0x08/+0x10/+0x18 ctor args 2-4,
   +0x20 embedded mm_camera_perspective (the object whose vtable slot 0
   render_scene_overlay calls via arg1+0x20), +0x2a0 c_math_blend_value<float>. */
typedef struct pw_b_character_editor_vtable {
    void *slot_00; /* 0x140b1eba0 -> 0x1408363b0 */
    void *slot_01; /* -> 0x1408320c0 */
    void *slot_02; /* -> 0x140832400 */
    void *slot_03; /* -> 0x140832410 */
    void *slot_04; /* -> 0x140832620 */
    void *slot_05; /* -> 0x140832640 */
    void *slot_06; /* -> 0x140832b30 */
    void *slot_07_render_scene_overlay; /* -> 0x140832c80 */
    void *slot_08; /* -> 0x140832ef0 */
    void *slot_09; /* -> 0x140832f30 */
    void *slot_10; /* -> 0x14008fce0 (shared default/pure stub) */
    void *slot_11; /* -> 0x140833340 */
    void *slot_12; /* -> 0x140833490 */
    void *slot_13; /* -> 0x14008fce0 */
    void *slot_14; /* -> 0x140833510 */
    void *slot_15; /* -> 0x140833600 */
    void *slot_16; /* -> 0x14008fce0 */
    void *slot_17; /* -> 0x14008fce0 */
    void *slot_18; /* -> 0x14008fce0 */
    void *slot_19; /* -> 0x14008fce0 */
    void *slot_20; /* -> 0x140833700 */
    void *slot_21; /* -> 0x1400cee90 */
} pw_b_character_editor_vtable;

/* render_scene_overlay arg2: only +0x8f0/+0x8f4 touched (glViewport w/h). */
typedef struct pw_b_render_overlay_arg2 {
    uint8_t  pad_000[0x8f0];     /* +0x000..0x8ef */
    int32_t  viewport_w;         /* +0x8f0 : glViewport width arg */
    int32_t  viewport_h;         /* +0x8f4 : glViewport height arg */
} pw_b_render_overlay_arg2;

/* c_game_state_simulation vtable @ 0x140b1b778 (22 slots; COL ptr @
   0x140b1b770 -> 0x140bee530, per prior session). Slot 0 is the scalar
   deleting destructor shape (0x1407b9410: calls FUN_1407b9450, frees
   0x3f00 bytes when flag&1). Slot 1 = 0x1407a2e40 (39,405 B one-time
   init). Slot 2 references "working"/"component_mod_assets". Slots 3/4
   (0x1407ac920 / 0x1407aca70) reset/teardown-shaped. Slots 5/6, 13,
   16-19 are the shared stub 0x14008fce0. Slot 7 =
   c_game_state_simulation::render_slot_7 (0x1407b1fc0, see SYMBOLS-B). */
typedef struct pw_b_simulation_vtable {
    void *slot_00; /* 0x140b1b778 -> 0x1407b9410 */
    void *slot_01; /* -> 0x1407a2e40 game_state_simulation_update (init) */
    void *slot_02; /* -> 0x1407ac830 */
    void *slot_03; /* -> 0x1407ac920 */
    void *slot_04; /* -> 0x1407aca70 */
    void *slot_05; /* -> 0x14008fce0 (shared stub) */
    void *slot_06; /* -> 0x14008fce0 (shared stub) */
    void *slot_07_render; /* -> 0x1407b1fc0 c_game_state_simulation::render_slot_7 */
    void *slot_08; /* -> 0x1407b20a0 */
    void *slot_09; /* -> 0x1407b2110 */
    void *slot_10; /* -> 0x1407b2440 */
    void *slot_11; /* -> 0x1407b2470 */
    void *slot_12; /* -> 0x1407b28a0 */
    void *slot_13; /* -> 0x14008fce0 */
    void *slot_14; /* -> 0x1407b29b0 */
    void *slot_15; /* -> 0x1407b2ed0 */
    void *slot_16; /* -> 0x14008fce0 */
    void *slot_17; /* -> 0x14008fce0 */
    void *slot_18; /* -> 0x14008fce0 */
    void *slot_19; /* -> 0x14008fce0 */
    void *slot_20; /* -> 0x1407b3100 (11,027 B; role unresolved) */
    void *slot_21; /* -> 0x1407b5eb0 (121 B flag test) */
} pw_b_simulation_vtable;

/* c_application_state_game primary vtable @ 0x140b104a0 (22 slots; COL ptr
   @ 0x140b10498 -> COL 0x140bf4210 -> TypeDescriptor 0x140cdcc60
   ".?AUc_application_state_game@@"). Slot 6 = game_state_update_dispatch
   (0x14084d380), slot 7 = game_state_render_dispatch (0x14084e450, calls
   current c_game_state slot 7 via this+0x350). Current-state pointer is at
   app+0x350; simulation-state pointer at app+0xce190; event queue context
   at app+0xce6b8; render args app+0x358 / app+0xf238 are passed through. */
typedef struct pw_b_application_game_vtable {
    void *slot_00; /* 0x140b104a0 -> 0x14089b260 */
    void *slot_01; /* -> 0x1408497d0 */
    void *slot_02; /* -> 0x14084b0d0 (game-state factory) */
    void *slot_03; /* -> 0x14084c850 scene_render_flag_set */
    void *slot_04; /* -> 0x14084cbc0 */
    void *slot_05; /* -> 0x14008fce0 (shared stub) */
    void *slot_06_update_dispatch; /* -> 0x14084d380 */
    void *slot_07_render_dispatch; /* -> 0x14084e450 */
    void *slot_08; /* -> 0x14084e670 */
    void *slot_09; /* -> 0x14084e6f0 */
    void *slot_10; /* -> 0x14084ea00 */
    void *slot_11; /* -> 0x14084e920 */
    void *slot_12; /* -> 0x14084eac0 */
    void *slot_13; /* -> 0x14008fce0 */
    void *slot_14; /* -> 0x14084eb90 */
    void *slot_15; /* -> 0x14084f230 */
    void *slot_16; /* -> 0x14008fce0 */
    void *slot_17; /* -> 0x14008fce0 */
    void *slot_18; /* -> 0x14008fce0 */
    void *slot_19; /* -> 0x14008fce0 */
    void *slot_20; /* -> 0x14008fce0 */
    void *slot_21; /* -> 0x14008fce0 */
} pw_b_application_game_vtable;

/* Pointer ring header embedded at render-context +0xe80 (and elsewhere).
   Evidence: ptr_ring_destroy_elements_and_free @0x14089da60 pseudocode;
   render_context_promote_pending asm (DIV [ring+8] index). Same layout at
   whole-ctx +0x5b8 (array/cap/start/count) holding 0x180-byte entries
   (pw_b_render_ctx_ring_entry_180), indexed in scene_traversal_context_build. */
typedef struct pw_b_ptr_ring {
    void    *array;     /* +0x00 elements array (freed on destroy) */
    uint32_t capacity;  /* +0x08 modulus for index computation */
    int32_t  start;     /* +0x0c ring start index */
    uint32_t count;     /* +0x10 live element count */
} pw_b_ptr_ring;

/* 0xee0-byte scene render context (3808 B), allocated by
   scene_traversal_context_build @0x14074c470 / FUN_1407e0530 via
   FUN_14095ca68(0xee0), freed by render_context_slot_replace_destroy_old
   @0x14089e2d0 with size 0xee0. Only fields actually touched in evidence
   are named; rest is opaque scene-traversal fill. */
typedef struct pw_b_render_context_ee0 {
    uint8_t  pad_000[0x5e8];     /* +0x000..0x5e7 */
    uint8_t  matrix_subobj_5e8[0x78]; /* +0x5e8 camera/matrix subobject: FUN_14071af80(sim+0xce8, ctx+0x5e8) copies matrices from it; FUN_1406d1270(ctx+0x5e8) in builder */
    uint8_t  pad_660[0x328];     /* +0x660..0x987 */
    uint8_t  embedded_988[0x4d8];/* +0x988 embedded subobject (FUN_140794c40 called on destroy); extent to +0xe60 is offset evidence only, true size unknown */
    void    *subctx_ptr_e60;     /* +0xe60 ptr to 0x988-byte subcontext (destroyed/freed 0x988 in slot_replace) */
    uint8_t  subobj_e68[0x18];   /* +0xe68 FUN_1408af690 called on destroy */
    pw_b_ptr_ring ring_e80;      /* +0xe80 element ring (vtable+8 on promote, slot0+free on destroy) */
    uint8_t  subobj_e98[0x18];   /* +0xe98 FUN_1408d4aa0 called on destroy */
    uint8_t  reserved_eb0[1];    /* +0xeb0 */
    uint8_t  mode_flag_eb1;      /* +0xeb1: =1 iff holder byte at sim+0x811 (pw_b_simulation_render_holder+0x7d9) == 0 (scene_traversal_context_build @0x14074ce0c); that byte defaults to 1 at holder construction and is set only by packet type 0x1a (simulation_render_holder_apply_packet case 0x1a). eb1=1 selects render_context_mode_a_fill (no traversal calls in builder) and gates render_slot_7 Sleep(10) (sampled pre-submit) */
    uint8_t  pad_eb2[0x2e];      /* +0xeb2..0xede (total object 0xee0) */
} pw_b_render_context_ee0;

/* c_game_state_simulation render-context handoff fields (touched fields
   only). Pending slot +0x5b8 / current slot +0x5c0 hold pw_b_render_context_ee0*.
   Mutex at +0x5c8 (cond var at +0x618 = mutex+0x50, counters at +0x660/+0x664
   = mutex+0x98/+0x9c per render_context_promote_pending asm). +0xce8 is the
   matrix destination updated on promote. App-level sim pointer at
   c_application_state_game+0xce190. */
typedef struct pw_b_simulation_render_slots {
    uint8_t  pad_000[0x5b8];        /* +0x000..0x5b7 */
    void    *pending_ctx_5b8;       /* +0x5b8 next pw_b_render_context_ee0* (cleared + promoted on render thread) */
    void    *current_ctx_5c0;       /* +0x5c0 active pw_b_render_context_ee0* (param_4 of simulation_render_submit_core) */
    uint8_t  pad_5c8[0xce8 - 0x5c8];/* +0x5c8 sync block (mutex/cond/counters) */
    uint8_t  matrix_dest_ce8[0x100];/* +0xce8 matrix block written by FUN_14071af80 on promote */
} pw_b_simulation_render_slots;

/* Embedded sub-object at c_game_state_simulation+0x38 (3248 B if it ends
   where the next member ctor at sim+0xce8 begins; size >= 0xca8 proven by
   ctor writes, exact end is inference). Constructed by
   simulation_render_holder_ctor @0x1407418a0 (sole caller: sim ctor, RCX =
   sim+0x38), destroyed by simulation_render_holder_dtor @0x1407b9620
   (sole caller: c_game_state_simulation::destructor_body with RCX = sim+0x38).
   This is the param_1 ("holder") of network_outgoing_state_serializer_b
   @0x1407425a0 and scene_traversal_context_build @0x14074c470: both
   serializer callers pass sim+0x38 explicitly (game_state_fixed_step asm
   LEA RCX,[RAX+0x38] @0x14086ad9e / ADD RCX,0x38 @0x14086b040 where
   RAX/RCX = *(app+0xce190); network_session_tick LEA R10,[RAX+0x38]
   @0x14086d37e). Its pending slot holder+0x580 is therefore
   c_game_state_simulation+0x5b8 and current slot holder+0x588 is sim+0x5c0;
   mutex holder+0x590 = sim+0x5c8, cond holder+0x5e0 = sim+0x618, wait
   counters holder+0x628 = sim+0x660. Class name unresolved (no vtable at
   +0x00; +0x00 is an owner/app pointer). Only touched fields named. */
typedef struct pw_b_simulation_render_holder {
    void    *owner_app_000;      /* +0x000 = *holder: owner pointer passed to ctor (sim ctor param_4); builder/serializer deref it (+0x4970 float, +0x5f28 ptr, +0xbb9f8, +0xbba90 doubles) */
    uint8_t  script_operators_008[0x10]; /* +0x008 embedded c_script_operators (vtable assigned in ctor at +0x08; byte +0x10 = 0 in ctor) .. +0x017 */
    uint8_t  pad_018[0x460];     /* +0x018..0x477 */
    uint8_t  timing_478[8];      /* +0x478 last-frame timestamp qword (builder: ctx+0xed0/ed8 derivation; serializer decrements companion counters) */
    uint8_t  pad_480[0x14];      /* +0x480 (counter reset value int at +0x488 = 300 in ctor) */
    uint8_t  flags_494;          /* +0x494 flag byte (builder timing-mode tests; packet case 1/2/9/10/13/14 in apply_packet write +0x494/+0x495/+0x496/+0x497/+0x49c/+0x49f cluster) */
    uint8_t  flags_495_49f[0xc]; /* +0x495..0x4a0 flag bytes (incl. +0x49c,+0x49d,+0x49e,+0x49f read by builder/serializer) */
    uint8_t  pad_4a1[0xdf];      /* +0x4a1..0x57f */
    void    *pending_ctx_580;    /* +0x580 next 0xee0 render context (sim+0x5b8): PUBLISHED here by scene_traversal_context_build tail (slot_replace @0x14074df5a, RCX = holder+0x580) */
    void    *current_ctx_588;    /* +0x588 active 0xee0 render context (sim+0x5c0) */
    uint8_t  sync_590[0x248];    /* +0x590 mutex (sim+0x5c8) / cond at +0x5e0 (sim+0x618) / wait counters at +0x628 (sim+0x660); ends at +0x7d8 */
    uint8_t  mode_bytes_7d8;     /* +0x7d8 replicated byte: ctor word write 0x0100 sets it 0; packet type 4 in apply_packet sets it from packet payload byte+8. Adjacent to +0x7d9, no builder read found this session */
    uint8_t  mode_byte_7d9;      /* +0x7d9 replicated bool (sim+0x811): default 1 (ctor word 0x0100 @0x140741b9f); ONLY other writer found is apply_packet case 0x1a (packet payload byte+8). Builder: ==0 -> ctx eb1=1 + render_context_mode_a_fill, !=0 -> eb1=0 + mode_b_init + 2 traversals. Serializer: !=0 -> outgoing_state_serializer_mode_pass; ==0 force-flags type 6/0x11 scene objects */
    uint8_t  pad_7da[6];         /* +0x7da..0x7df */
    uint8_t  ortho_camera_7e0[0x288]; /* +0x7e0 embedded mm_camera_orthographic, size 0x288 (ctor trailing fields at holder +0xa58..0xa64 = cam+0x278..0x284; apply_packet case 0x1b copies packet+8 struct here via FUN_1402e6e70 and packet dwords +0x280..0x28c to holder +0xa58..0xa64). CORRECTS earlier 0x2e0 size, which overlapped the fields below */
    uint8_t  physics_async_flag_a68; /* +0xa68: ctor word store 0x0001 @0x140741be6 => async default ON (1). Serializer segment B @0x1407466f4: !=0 skips immediate thread_task_queue_wait + post-step calls (they run next pass in segment A @0x14074360a, which waits the previous task, times it into ring +0xc88, then runs the same post calls). ONLY other writer found (bounded: complete assembly greps of ctor/serializer/apply_packet) is apply_packet case 0x39 (jump-table index 55, table @0x140794460): CMP [holder+0xa68],R13B(0) @0x140793474; SETZ AL; MOV [holder+0xa68],AL -- toggles 0<->1, payload ignored */
    uint8_t  pad_a69[7];         /* +0xa69..0xa6f (ctor word store also zeroes +0xa69) */
    void    *field_a70;          /* +0xa70 ring/array header start (ctor zeroes it; serializer LEA [R15+0xa70] passed as arg to FUN_1405ebd20 @0x1407462cb) */
    uint8_t  field_a78[8];       /* +0xa78 qword (ctor zeroes it; MOVSD read as double @0x140746235 for a 20000-cap compare) */
    uint8_t  pad_a80[0xac0 - 0xa80]; /* +0xa80..0xabf (ctor zeroes +0xa80 qword, constructs object at +0xa88) */
    void    *delta_ring_array_c88; /* +0xc88 ring of int64 FUN_140174d60 (QPC ns) deltas between serializer passes (push asm @0x140743636-0x14074369e); averaged by the adaptive-divisor block @0x1407464d0-0x14074661e */
    uint32_t delta_ring_cap_c90;  /* +0xc90 capacity (DIV-mod index @0x1407464d9) */
    int32_t  delta_ring_start_c94;/* +0xc94 start index */
    uint32_t delta_ring_count_c98;/* +0xc98 entry count (EBX load @0x14074649e) */
    uint8_t  pad_c9c[0xca0 - 0xc9c];
    float    cached_timestep_divisor_ca0; /* +0xca0 one of 60.0f/120.0f/180.0f (bits 0x42700000/0x42f00000/0x43340000); selected in serializer @0x140746664/0x140746678/0x140746697, copied to task+0xb8 @0x1407466b5 */
    int32_t  divisor_countdown_ca4; /* +0xca4 passes until next divisor re-evaluation: ctor 1800 (0x708), decrement @0x14074648b, on zero re-evaluate + reset 900 (0x384 @0x140746626) */
} pw_b_simulation_render_holder;

/* c_game_state_vehicle_editor vtable @ 0x140b524f8 (23 slots 0..22; COL ptr
   @0x140b524f0 -> COL 0x140bc6cb8 -> TypeDescriptor 0x140ccaea0
   ".?AUc_game_state_vehicle_editor@@"; object size 0x9cf8 from slot-0
   deleting destructor freeing 0x9cf8). Slot 7 (@0x140b52530) =
   c_game_state_vehicle_editor::render_slot_7 @0x1407eb410. Slot 1 = UI-object
   builder @0x1407cca80 (not the ctor; ctor @0x1407cbae0). String "slider_b"
   follows slot 22 @0x140b525b0. */
typedef struct pw_b_vehicle_editor_vtable {
    void *slot_00_scalar_deleting_destructor; /* 0x140b524f8 -> 0x1408141b0 (frees 0x9cf8) */
    void *slot_01_build_ui_objects;           /* -> 0x1407cca80 */
    void *slot_02; /* -> 0x1407d2fe0 */
    void *slot_03; /* -> 0x1407d3570 */
    void *slot_04; /* -> 0x1407d4000 */
    void *slot_05; /* -> 0x1407d64f0 */
    void *slot_06; /* -> 0x1407d6740 */
    void *slot_07_render; /* -> 0x1407eb410 c_game_state_vehicle_editor::render_slot_7 */
    void *slot_08; /* -> 0x1407f4290 */
    void *slot_09; /* -> 0x1407f4420 */
    void *slot_10; /* -> 0x1407f4340 */
    void *slot_11; /* -> 0x1407f5900 */
    void *slot_12; /* -> 0x1407f6c10 */
    void *slot_13; /* -> 0x14008fce0 (shared stub) */
    void *slot_14; /* -> 0x14008fce0 */
    void *slot_15; /* -> 0x1407face0 */
    void *slot_16; /* -> 0x14008fce0 */
    void *slot_17; /* -> 0x14008fce0 */
    void *slot_18; /* -> 0x14008fce0 */
    void *slot_19; /* -> 0x14008fce0 */
    void *slot_20; /* -> 0x1407fdf70 */
    void *slot_21; /* -> 0x140813870 */
    void *slot_22; /* @0x140b525a8 -> 0x140813d60 (45 B); "slider_b" string follows at 0x140b525b0 */
} pw_b_vehicle_editor_vtable;

/* c_game_state_vehicle_editor touched fields only (size 0x9cf8 proven by
   slot-0 free; layout otherwise opaque). Ctor @0x1407cbae0 assigns base then
   derived vtable, embedded mm_camera_perspective at +0x78. Slot-7 dispatcher
   @0x1407eb410: mode int at +0xe7c == 9 selects the pass on subobject +0x2760,
   else builds a fresh 0xee0 render context into owned slot +0x9cf0. */
typedef struct pw_b_vehicle_editor_touched {
    uint8_t  pad_000[0x78];      /* +0x000..0x077 (vftable +0x00, ctor args +0x08/+0x10) */
    uint8_t  camera_078[0xdf4];  /* +0x078 embedded mm_camera_perspective (extent inferred to +0xe7c only as next named field; true size unknown) */
    int32_t  mode_e7c;           /* +0xe7c : ==9 -> vehicle_editor_slot7_mode9_pass(owner+0x2760) */
    uint8_t  pad_e80[0x1ee0];    /* +0xe80..0x275f */
    uint8_t  subobj_2760[0x9cf0 - 0x2760]; /* +0x2760 mode-9 pass arg (fields to subobj+0x7398 seen in vehicle_editor_slot7_mode9_pass) */
    void    *owned_ctx_9cf0;     /* +0x9cf0 pw_b_render_context_ee0* slot (render_context_build_into_owned_slot; cleared first in destructor_body) */
} pw_b_vehicle_editor_touched;

/* 0x988-byte subcontext at *(render_ctx+0xe60); only fields touched by
   simulation_render_submit_core's frustum test / second submit are named.
   Writers (2026-12-08 23:29 session): allocated fresh per builder run in
   scene_traversal_context_build mode B, zeroed/defaulted by
   render_subcontext_init @0x1406e8bc0 (+0x8a0=0, +0x8a4=1.0, AABB=0,
   +0x88c/+0x894/+0x89c=1.0); +0x828/+0x8a0/+0x8a4/+0x8a8.. set by the
   builder; matrix block at +0x5e8 (incl. +0x6e8) filled at traversal entry
   by matrix_block_copy_120 @0x1406d1270 (dest=dest+0x5e8, copies 0x120
   bytes incl. src+0x100 -> dest+0x100 = +0x6e8). */
typedef struct pw_b_render_subcontext_touched {
    uint8_t  pad_000[0x5e8];     /* +0x000..0x5e7 */
    uint8_t  matrix_5e8[0x100];  /* +0x5e8 4x4 matrix (matrix_block_copy_120 dest block, 0x120 bytes total from +0x5e8) copied into stack mm_camera_perspective for prepare/2nd submit */
    float    field_6e8;          /* +0x6e8 = block+0x100: copied from src block+0x100 by matrix_block_copy_120; read by submit core into stack camera local_100 */
    uint8_t  pad_6ec[0x828 - 0x6ec]; /* +0x6ec..0x827 */
    uint8_t  field_828[8];       /* +0x828 qword: builder copies selected ring entry qword [0x29] (entry+0x148) here */
    uint8_t  pad_830[0x83b - 0x830]; /* +0x830..0x83a */
    uint8_t  flags_83b[3];       /* +0x83b..0x83d: traversal entry writes stack-arg bytes 12/13/14 here (builder passes 0,0,mode_flag) */
    uint8_t  pad_83e[0x89c - 0x83e]; /* +0x83e..0x89b (incl. +0x870/+0x878/+0x880/+0x884/+0x888/+0x894 written by builder in mode B) */
    float    field_89c;          /* +0x89c set to 1.0f immediately before gated 2nd submit (also init'd 1.0) */
    uint8_t  flag_8a0;           /* +0x8a0: init 0; builder sets 1 unconditionally in mode B block; read by submit core (bVar9 gate), simulation_camera_render_prepare (CMP [R8+0x8a0] @0x1406d3896) and render_submit_pass (CMP [R15+0x8a0] @0x1406d4ea0) */
    uint8_t  pad_8a1[3];         /* +0x8a1..0x8a3 */
    float    field_8a4;          /* +0x8a4: init 1.0; builder sets entry+0x10c/entry+0x110 ratio (1.0 if denom<=0) */
    double   aabb_8a8[6];        /* +0x8a8 min/max xyz doubles copied by builder from selected ring entry +0x118..+0x140; tested by aabb_plane_separated_test against 6 camera planes */
    uint8_t  pad_8d8[0x988 - 0x8d8]; /* +0x8d8..0x987 (total 0x988) */
} pw_b_render_subcontext_touched;

/* 0x180-byte entry in the whole-ctx ring at ctx+0x5b8 (pw_b_ptr_ring layout:
   array +0x5b8, capacity +0x5c0, start +0x5c4, count +0x5c8), stride 0x180.
   Builder picks one entry (nearest-selected loop, index local_568) and copies
   its +0x118.. AABB etc. into the fresh subcontext. Only touched fields. */
typedef struct pw_b_render_ctx_ring_entry_180 {
    void    *ptr_000;           /* +0x000: builder derefs it (+0x4e8 timestamp store FUN_140174e40 result) */
    uint8_t  pad_008[0x10c - 8];
    float    ratio_num_10c;     /* +0x10c numerator float for subctx+0x8a4 ratio */
    float    ratio_den_110;     /* +0x110 denominator float (ratio only if > 0) */
    double   aabb_118[6];       /* +0x118..+0x147 min/max xyz -> subctx+0x8a8.. */
    uint8_t  field_148[8];      /* +0x148 qword (entry[0x29]) -> subctx+0x828 */
    uint8_t  pad_150[8];        /* +0x150..0x157 */
    int32_t  id_158;            /* +0x158 (entry[0x2b] as int) arg to FUN_14054c8e0 lookup */
    int32_t  field_15c;         /* +0x15c arg to FUN_14054c8e0 lookup */
    uint8_t  pair_160[16];      /* +0x160/+0x168 (entry[0x2c]/[0x2d]) copied to stack pair passed to FUN_14054c8e0 */
    uint8_t  pad_170[0x180 - 0x170];
} pw_b_render_ctx_ring_entry_180;

/* Counts array at simulation_render_holder+0x704 (sim+0x73c), 0x35 uint32_t
   consumed by render_context_reserve_from_counts (subctx vectors) and
   rewritten by render_context_counts_writeback after traversal site2.
   Whole-ctx counts live at holder+0x630 (builder qword idx 0xc6). Standalone
   view only; holder layout around it (sync block) is in
   pw_b_simulation_render_holder. */
typedef struct pw_b_render_counts_touched {
    uint32_t counts_704[0x35];  /* +0x704..+0x7d3 (next named holder field is mode byte +0x7d8) */
} pw_b_render_counts_touched;

/* Physics scene wrapper (param_1 of physics_scene_wrapper_init
   @0x1401a36a0; embedded at c_scene+0x64d0, also pointed to by
   *(update_task+0xc0) in c_scene::update_thread_task @0x1405e6870).
   Only fields touched by that
   init / update path are named. +0x20 holds the btSoftRigidDynamicsWorld*
   (0x360-byte allocation, ctor @0x140159b40) whose vtable slot 12
   (+0x60) is btDiscreteDynamicsWorld::stepSimulation @0x140133e90.
   +0x1e8 is the stepping flag byte set 1 before the step call and 0
   after in update_thread_task (asm @0x1405e68c0/@0x1405e691a); +0x1e0
   receives the FUN_1401a4d30 result at wrapper init. */
typedef struct pw_b_physics_scene_wrapper_touched {
    void    *field_000;     /* +0x000 alloc 0xb0 via FUN_1400f0f50 (wrapper init) */
    void    *field_008;     /* +0x008 alloc 0x5150 via FUN_1400d7db0; passed as world ctor arg (broadphase object) */
    void    *field_010;     /* +0x010 alloc 0x108 via FUN_1400cc4f0; passed as world ctor arg */
    void    *field_018;     /* +0x018 alloc 0x180 via FUN_1401281c0; passed as world ctor arg */
    void    *world_020;     /* +0x020 btSoftRigidDynamicsWorld* (0x360 B); store asm @0x1401a383e */
    void    *field_028;     /* +0x028 FUN_1408da260 object (param_1[5]); +0x40/+0x48 in it copied from wrapper +0x10/+0x08 */
    uint8_t  pad_030[0x1e0 - 0x30];
    void    *field_1e0;     /* +0x1e0 FUN_1401a4d30(wrapper, ...) result at init */
    uint8_t  stepping_flag_1e8; /* +0x1e8 set 1 pre-step / 0 post-step by c_scene::update_thread_task */
    uint8_t  pad_1e9[7];
} pw_b_physics_scene_wrapper_touched;

/* btDiscreteDynamicsWorld touched fields (double-precision Bullet;
   world object is the 0x360-byte btSoftRigidDynamicsWorld allocation).
   stepSimulation @0x140133e90: accumulator double localTime at +0x200,
   fixedTimeStep double at +0x208, collision objects count int +0x0c /
   array ptr +0x18, rigid bodies count +0x1c4 / array +0x1d0 (slot19
   loop), actions count +0x21c / array +0x228 (updateActions), mode byte
   +0x212 (slot19 branch) and +0x23c (stepSimulation maxSubSteps==0 path
   and sync helper dt choice). btSoftRigid adds: soft bodies count int
   +0x274 / array +0x280, soft solver ptr +0x350. */
typedef struct pw_b_bt_dynamics_world_touched {
    uint8_t  pad_000[0x0c];
    int32_t  collision_object_count_00c; /* +0x00c */
    uint8_t  pad_010[0x18 - 0x10];
    void    *collision_object_array_018; /* +0x018 */
    uint8_t  pad_020[0x1c4 - 0x20];
    int32_t  rigid_body_count_1c4;       /* +0x1c4 */
    uint8_t  pad_1c8[0x1d0 - 0x1c8];
    void    *rigid_body_array_1d0;       /* +0x1d0 */
    uint8_t  pad_1d8[0x200 - 0x1d8];
    double   local_time_200;             /* +0x200 stepSimulation accumulator remainder */
    double   fixed_time_step_208;        /* +0x208 */
    uint8_t  pad_210[0x21c - 0x210];     /* incl. byte +0x212 slot19 mode branch */
    int32_t  action_count_21c;           /* +0x21c */
    uint8_t  pad_220[0x228 - 0x220];
    void    *action_array_228;           /* +0x228 */
    uint8_t  pad_230[0x274 - 0x230];     /* incl. byte +0x23c */
    int32_t  soft_body_count_274;        /* +0x274 btSoftRigid only */
    uint8_t  pad_278[0x280 - 0x278];
    void    *soft_body_array_280;        /* +0x280 btSoftRigid only */
    uint8_t  pad_288[0x350 - 0x288];
    void    *soft_solver_350;            /* +0x350 btSoftRigid: btDefaultSoftBodySolver* */
} pw_b_bt_dynamics_world_touched;

/* c_scene::update_thread_task nested struct (TD ".?AUupdate_thread_task@c_scene@@"
   @0x140cd96e0; vtable @0x140b8c958, slot0 scalar-deleting-dtor frees 0xd8,
   slot1 = run @0x1405e6870). Embedded in c_scene at byte +0x66c0 (ctor
   c_scene::c_scene @0x1405e6940: param_1[0xcd8] qword idx). Total size 0xd8.
   CORRECTS pw_b_c_scene_touched: +0xb8/+0xc0/+0xc8/+0xd0 are task fields,
   i.e. c_scene offsets +0x6778/+0x6780/+0x6788/+0x6790. The task queue
   container is the NEXT c_scene member at task+0xd8 (scene+0x6798);
   thread_task_queue_submit @0x14017d580 pushes the task there. Scene byte
   at task+0x1c8 (scene+0x6888) is the physics-task-active flag set/cleared
   by the serializer block @0x1407466ae/0x140746716 (not part of this struct). */
typedef struct pw_b_update_thread_task_touched {
    void    *vftable_000;       /* +0x000 c_scene::update_thread_task::vftable @0x140b8c958 */
    int32_t  complete_flag_008; /* +0x008: thread_task_queue_wait @0x14017d120 waits (cond at +0x68) while ==0 */
    uint8_t  pad_00c[0x10 - 0x0c];
    uint8_t  mutex_010[0x68 - 0x10]; /* +0x010 mutex locked by thread_task_queue_wait (FUN_14095e8d0) */
    uint8_t  cond_068[0xb0 - 0x68];  /* +0x068 cond var waited on in thread_task_queue_wait (FUN_14095ec38) */
    uint8_t  submitted_flag_0b0;     /* +0x0b0 set 1 by thread_task_queue_submit @0x14017d580 */
    uint8_t  pad_0b1[0xb8 - 0xb1];
    float    timestep_divisor_0b8; /* +0x0b8 (scene+0x6778): ctor 180.0f (0x43340000, param_1[0xcef]); serializer stores cached holder+0xca0 (60/120/180) @0x1407466b5. Fixed dt = 1.0/this only in heavy mode (DAT_140cef64f!=0), else constant 1/60 */
    uint8_t  pad_0bc[0xc0 - 0xbc];
    void    *physics_wrapper_0c0;  /* +0x0c0 (scene+0x6780): pw_b_physics_scene_wrapper_touched*; ctor 0, serializer stores LEA scene+0x64d0 @0x1407466bd-0x1407466c4 */
    void    *sync_owner_0c8;       /* +0x0c8 (scene+0x6788): +0x1a0 sub-object used as lock token (FUN_1401acca0/acee0/acf80/ace40); serializer stores [RBP-0x8] (its param RDX saved @0x140742621) @0x1407466cb-0x1407466cf */
    int32_t  step_time_numerator_0d0; /* +0x0d0 (scene+0x6790): stepSimulation arg2 = (double)(float)(int)this/60.0f ([0x140bb4be8]=60.0f); ALWAYS 1: ctor MOV [RBX+0xd0],1 @0x1405e71ac and serializer MOV [scene+0x6790],EAX=1 @0x1407466d6-0x1407466db. No other writer found (bounded search) */
    uint8_t  pad_0d4[0xd8 - 0xd4];
} pw_b_update_thread_task_touched;

/* c_application_data (TD ".?AUc_application_data@@" @0x140cdf290; vtable
   @0x140b18bf0, COL @0x140bce2a0, slot0 = scalar-deleting dtor
   @0x14027d2b0 frees 0x5008). Ctor c_application_data_ctor @0x14027a4e0
   (sole caller c_application_ctor @0x14089c3d0 per worker A) constructs
   settings_save_data_ctor @0x140277d30 at +0x50 and mm_network_api at
   +0x280. This object is the serializer's 9th arg (gate object):
   [app+0xce238] stored by app-game slot2 @0x14084b0d0, passed via
   update_thread (+0x98) -> scene_frame_update arg3 -> tick arg3 ->
   serializer arg9. Only touched fields named; extent 0x5008. */
typedef struct pw_b_c_application_data_touched {
    uint8_t  pad_000[0x48];
    uint8_t  entered_flag_048;   /* +0x048: factory @0x14084b16e sets =1 */
    uint8_t  settings_byte_049;  /* +0x049: factory copies *(byte*)(singleton_140296940()+8) here @0x14084b17c */
    uint8_t  flag_04a;           /* +0x04a: factory stores 0 @0x14084b180 */
    uint8_t  online_flag_04b;    /* +0x04b: factory copies DAT_140cef64e (online) here @0x14084b18b */
    uint8_t  pad_04c[0x50 - 0x4c];
    uint8_t  settings_save_data_050[0x1c8]; /* +0x050 settings save_data (settings_save_data_ctor @0x140277d30; loader FUN_1402782f0 keys at same offsets: physics_timestep float +0x40 => container+0x90; hud_pinned_data_labels int +0x08 => container+0x58). Extent unresolved past +0x170 rel. */
    uint8_t  pad_218[0x218 - 0x218]; /* (anchor) */
    void    *save_name_str_218;  /* +0x218 str16 ptr (len at +0x220): factory autosave memcmp @0x14084c11d */
    uint32_t save_name_len_220;  /* +0x220 str16 len */
    uint32_t pad_224;
    int32_t  field_228;          /* +0x228: factory stores EAX @0x14084b3c9; sim slot1 stores [world+0x6478] (worker G); read in game_state_fixed_step */
    uint8_t  pad_22c[0x280 - 0x22c];
    uint8_t  network_api_280[0x5008 - 0x280]; /* +0x280 embedded mm_network_api (ctor @0x14023e580); peer_limit at api+0x174 = container+0x3f4 (worker A). Serializer arg4 = container+0x280 */
    /* tail: +0x4fe0 countdown dword (ctor computes (rand%20+15)*3600 @0x14027a794; fixed_step decrements), +0x4fe8 sub-object (vtable writes 0x140b76560/0x140b515a8 in ctor) -- inside network_api_280 range above, named here only in comment */
} pw_b_c_application_data_touched;

/* c_application_state_game::update_thread nested struct (TD
   ".?AUupdate_thread@c_application_state_game@@" @0x140ce1568; vtable
   @0x140b581b8, COL ptr at vtable-8 (0x140b581b0) = 0x140bf5f80,
   slot0 stub 0x14008fce0, slot1 = update_thread tick @0x1408496c0).
   Embedded in c_application_state_game at byte +0xce1a0 (app ctor
   @0x140899650 LEA vtable @0x1408997a7, RBX=app+0xce1a0). Only the three
   outward pointers at +0x88/+0x90/+0x98 are touched by the slot1 body;
   they are app-relative fields +0xce228/+0xce230/+0xce238, zeroed in app
   ctor (@0x1408997b1) and stored by app-game slot2 @0x14084b0d0
   (@0x14084b143/14a/151). */
typedef struct pw_b_app_game_update_thread_touched {
    uint8_t  pad_000[0x88];
    void    *app_owner_088;      /* +0x088 (app+0xce228): = app itself (factory stores R14=self) */
    void    *arg2_obj_090;       /* +0x090 (app+0xce230): factory arg2 (RBX); scene_frame_update arg2 */
    void    *app_data_098;       /* +0x098 (app+0xce238): factory arg3 (R13) = c_application_data*; scene_frame_update arg3, +0x280 passed as arg4 */
} pw_b_app_game_update_thread_touched;

/* Vehicle-body tick object (param of vehicle_body_water_terrain_tick
   @0x14048d5b0, reached as *(threaded_tick_task+0xb8)+0x738 =
   c_scene_vehicle_body+0x738 from c_scene_vehicle_body::
   threaded_tick_task::run @0x14049a1f0). Only the two per-vehicle pointer
   rings indexed in that body are named; everything else is opaque.
   Ring A: array@[RSI+0x848], cap@[RSI+0x850], start@[RSI+0x854] (dword;
   compared as int32 loop counter), count@[RSI+0x858]. Loop @0x14048ddd0:
   R14D (entry index) from 0 while R14D < count; per entry the slot
   (start+R14D)%cap is recomputed with DIV at 0x14048dde6 (+5 more DIVs
   for field writes: 0x14048dea7, 0x14048ded0, 0x14048def9, 0x14048df49,
   0x14048dffa). Entries are pointers; fields +0x00..+0x14 are int32s
   read as floats (x0.?? scale at [0x140bb403c]), outputs written at
   entry+0x24/+0x28/+0x30.
   Ring B: array@[RSI+0x830], cap@[RSI+0x838], start@[RSI+0x83c] (dword),
   count@[RSI+0x840]. Outer loop head @0x14048e144 recomputes
   (start+R15D)%cap with DIV three times per entry (0x14048e14f,
   0x14048e172, 0x14048e195) to fetch fields +0xa0/+0xa4/+entry,
   then two more DIVs in the tail (0x14048ebbb, 0x14048f419).
   Back-edge: CMP R15D,[RSI+0x840] / JC 0x14048e144 @0x14048f847-84e.
   Entry objects deref *(entry+0x58) then byte [obj+0x7a] gates the body.
   Output ring: array@[RSI+0xab8] header (array+0, cap+8, start+0xc,
   count+0x10), 0x30-byte entries (LEA [RDX+RDX*2] SHL 4).
   Heightfield object (terrain_heightfield_get/add @0x140312a90/
   0x140312ca0): mutex at param1+0x78 bytes (uint idx 0x1e), count at
   uint idx 0 (+0x00), current-index dword at uint idx 0x18 (+0x60),
   previous-index at uint idx 0x19 (+0x64), layer ptr table at
   uint idx+1 (*(param1 + ((idx+1)*4))), 256x256 float layer
   (idx = y*0x100+x, cells 1000 m, bounds |x|,|z| <= 128000,
   y in [-10000,10000]), entry ring at uint idx 0x32 (+0xc8 array,
   0x34 cap, 0x35 start, 0x36 count), 0x14-byte dirty entries. */
typedef struct pw_b_vehicle_body_tick_rings_touched {
    uint8_t  pad_000[0x830];
    void    *ring_b_array_830;   /* +0x830 pointer-ring array (entries = pointers) */
    uint32_t ring_b_cap_838;     /* +0x838 ring B capacity (DIV modulus) */
    uint32_t ring_b_start_83c;   /* +0x83c ring B start (dword) */
    uint32_t ring_b_count_840;   /* +0x840 outer-loop bound */
    uint8_t  pad_844[0x848 - 0x844];
    void    *ring_a_array_848;   /* +0x848 pointer-ring array */
    uint32_t ring_a_cap_850;     /* +0x850 ring A capacity (DIV modulus) */
    uint32_t ring_a_start_854;   /* +0x854 ring A start (dword) */
    uint32_t ring_a_count_858;   /* +0x858 ring A loop bound (CMP R14D,[RSI+0x858]) */
} pw_b_vehicle_body_tick_rings_touched;

/* Per-vehicle tick task (c_scene_vehicle_body::threaded_tick_task nested
   struct, size 0x110, TD ".?AUthreaded_tick_task@c_scene_vehicle_body@@"
   @0x140cd8e18, vtable @0x140b4c7f0: slot0 = 0x1404bc720, slot1 = run
   @0x14049a1f0; slot bytes ev_cd3ae3dd...). Allocated 0x110 per vehicle per
   serializer pass by vehicle_body_tick_submit_all @0x1404bd460 (creates via
   mm_thread_task base init @+0x00, mutex @+0x10, signal@+0x60, submitted
   byte +0xb0 = 0, then assigns this vtable). Previous task at body+0x14b0
   is destroyed via vcall+0 before assignment; new task submitted via
   thread_task_queue_submit. Run passes (body+0x738, task+0xd0, +0xd8,
   +0xc8?? see asm) -- exact arg register map in PROGRESS-B (asm ev_45797ccd...).
   Fields touched by run: +0xb8 body ptr (set by submitter @+0xb8 slot =
   puVar4[0x17]), +0xc0 particle-enable byte (=1 set by submitter, puVar4+0x18
   byte), +0xc8/+0xd0/+0xd8/+0xe0/+0xe8/+0xf0/+0xf8/+0x100/+0x108 stack args
   for vehicle_body_water_terrain_tick (submitter stores its own stack args
   in_stack_30/38/40/48/50/58/60/68/70/78 into +0xc8..+0x108... mapping is
   decompiler-shifted; treat offsets as approximate past +0xc0). */
typedef struct pw_b_threaded_tick_task_touched {
    uint8_t  pad_000[0x10];
    uint8_t  mutex_010[0x68 - 0x10];   /* +0x010 mm_thread_task mutex */
    uint8_t  cond_068[0xb0 - 0x68];    /* +0x068 cond var */
    uint8_t  submitted_flag_0b0;       /* +0x0b0 mm_thread_task submitted flag */
    uint8_t  pad_0b1[0xb8 - 0xb1];
    void    *vehicle_body_0b8;         /* +0x0b8 c_scene_vehicle_body* (submitter puVar4[0x17]) */
    uint8_t  particle_enable_0c0;      /* +0x0c0: submitter sets 1; run gates FUN_1402fd4e0/FUN_1402fbe90 on !=0 */
    uint8_t  pad_0c1[0x110 - 0xc1];    /* +0x0c1..0x10f tick args (decompiler mapping approximate) */
} pw_b_threaded_tick_task_touched;

/* Vehicle component tree node (c_vehicle_component_tree, embedded at
   owner+0x1c0; root wrappers dispatch_slot6_query_root @0x140395650 /
   dispatch_slot7_and_broadcast_root @0x140394e60 live in vtable
   @0x140b90df0 slots 0/13). Three ptr rings (array/cap/start/count at
   +0x00/+0x08/+0x0c/+0x10 relative): ring1 @+0x98 (cap +0xa0, start +0xa4,
   count +0xa8), ring2 @+0xb0 (cap +0xb8, start +0xbc, count +0xc0),
   ring3 @+0xc8 (cap +0xd0, start +0xd4, count +0xd8). dispatch_slot6_query
   @0x14038f470 calls vtable+0x30 (slot 6) on rings 1+2, recurses into ring3;
   dispatch_slot7_query @0x14038f550 same with +0x38 (slot 7);
   dispatch_slot8_broadcast @0x14038f630 same with +0x40 (slot 8, args
   arg2/arg3). Slot-6 sampled bodies are 6-byte size constants (modular
   0x14038a880 returns 0x34; seat 0x1400e7cc0 returns 1) -- slot 6 is a
   size query, NOT a per-tick update. Owner class at +0x1c0 unresolved
   (COL ptr 0x140394840 bytes not yet decoded as data). */
typedef struct pw_b_vehicle_component_tree_touched {
    uint8_t  pad_000[0x98];
    void    *ring1_array_098;    /* +0x098 ptr ring 1 */
    uint32_t ring1_cap_0a0;      /* +0x0a0 */
    int32_t  ring1_start_0a4;    /* +0x0a4 */
    uint32_t ring1_count_0a8;    /* +0x0a8 */
    uint8_t  pad_0ac[0xb0 - 0xac];
    void    *ring2_array_0b0;    /* +0x0b0 ptr ring 2 */
    uint32_t ring2_cap_0b8;      /* +0x0b8 */
    int32_t  ring2_start_0bc;    /* +0x0bc */
    uint32_t ring2_count_0c0;    /* +0x0c0 */
    uint8_t  pad_0c4[0xc8 - 0xc4];
    void    *ring3_array_0c8;    /* +0x0c8 ptr ring 3 (recursion targets) */
    uint32_t ring3_cap_0d0;      /* +0x0d0 */
    int32_t  ring3_start_0d4;    /* +0x0d4 */
    uint32_t ring3_count_0d8;    /* +0x0d8 */
} pw_b_vehicle_component_tree_touched;

/* Vehicle definition tree region (definition object at def; touched by
   c_vehicle_definition::destroy_all_rings_and_tables @0x140394470 and by
   apply_flip_to_slot_entries @0x140392ae0). slot ring (T64) @+0x188
   (array +0x188, cap +0x190, start +0x194, count +0x198; header base for
   slot_ring_destroy @0x1408cb1c0), ptr ring @+0x1a0 (array +0x1a0, cap
   +0x1a8, start +0x1ac, count +0x1b0), ptr ring @+0x1b8 (array +0x1b8,
   cap +0x1c0, start +0x1c4, count +0x1c8), trailing array @+0x1d0 (count
   +0x1d8, start +0x1dc). NOTE: these are definition-side rings and are
   SEPARATE from the per-vehicle tick rings A/B (+0x830/+0x848 on the
   tick object) and from pw_b_vehicle_definition_touched's +0x78/+0x90
   rings (different object view; offsets here are def-relative per the
   destroyer/flip pseudocode). Slot entries in the flip walk carry:
   position ints [0..2] @+0x00..+0x08, direction code [3] @+0x0c,
   recomputed code [4] @+0x10, direction matrix @+0x14 (FUN_1402fa0c0). */
typedef struct pw_b_vehicle_definition_tree_touched {
    uint8_t  pad_000[0x188];
    void    *slot_ring_array_188;   /* +0x188 T64 slot ring */
    uint32_t slot_ring_cap_190;     /* +0x190 */
    int32_t  slot_ring_start_194;   /* +0x194 */
    uint32_t slot_ring_count_198;   /* +0x198 */
    uint8_t  pad_19c[0x1a0 - 0x19c];
    void    *ptr_ring1_array_1a0;   /* +0x1a0 */
    uint32_t ptr_ring1_cap_1a8;     /* +0x1a8 */
    int32_t  ptr_ring1_start_1ac;   /* +0x1ac */
    uint32_t ptr_ring1_count_1b0;   /* +0x1b0 */
    uint8_t  pad_1b4[0x1b8 - 0x1b4];
    void    *ptr_ring2_array_1b8;   /* +0x1b8 */
    uint32_t ptr_ring2_cap_1c0;     /* +0x1c0 */
    int32_t  ptr_ring2_start_1c4;   /* +0x1c4 */
    uint32_t ptr_ring2_count_1c8;   /* +0x1c8 */
    uint8_t  pad_1cc[0x1d0 - 0x1cc];
    void    *tail_array_1d0;        /* +0x1d0 */
    uint32_t tail_count_1d8;        /* +0x1d8 */
    int32_t  tail_start_1dc;        /* +0x1dc */
} pw_b_vehicle_definition_tree_touched;

/* Vehicle logic-slot object (owner of the logic-node ring at +0x2d0 and the
   per-type slot rings at +0x358..+0x430; touched by
   c_vehicle_logic_slot_builder @0x140394f90 and
   c_vehicle_logic_slot_rebuild_and_collect @0x140394840) and the slot objects
   it allocates. Only touched fields/rings named; owner class name and full
   layout unresolved (tree vtable @0x140b90df0, owner TD not yet decoded).
   Logic-node source ring: array +0x2d0, cap +0x2d8, start +0x2dc,
   count +0x2e0, 0x40-byte entries (key_a@+0x30 mode, key_b@+0x34 type).
   Per-type slot rings (0x18-byte headers {array, cap, start, count}):
   +0x358 bool-in (count +0x368), +0x370 bool-out (+0x380),
   +0x388 f32-in (+0x398), +0x3a0 f32-out (+0x3b0), +0x3b8 composite-in
   (+0x3c8), +0x3d0 composite-out (+0x3e0), +0x3e8 (+0x3f8),
   +0x400 (+0x410), +0x418 (+0x428), +0x430 (+0x440). Flat collected ring
   at +0xb8 (array +0xb8, cap +0xc0, start +0xc4, count +0xc8/200).
   Slot objects: vftable +0x00, entry backptr +0x10 (logic-node entry),
   value fields +0x20/+0x28 (zeroed by clear/update slots; f32 ring also
   +0x30/+0x38/+0x40/+0x44 with +0x40/+0x44 set 1.0f on update),
   counter +0x28 decremented per tick on composite slots. */
typedef struct pw_b_vehicle_logic_slot_owner_touched {
    uint8_t  pad_000[0xb8];
    void    *flat_ring_array_0b8;    /* +0xb8 collected slot-object ring */
    uint32_t flat_ring_cap_0c0;      /* +0xc0 */
    int32_t  flat_ring_start_0c4;    /* +0xc4 */
    uint32_t flat_ring_count_0c8;    /* +0xc8 (param+200) */
    uint8_t  pad_0cc[0x2d0 - 0xcc];
    void    *logic_nodes_array_2d0;  /* +0x2d0 0x40-byte logic-node entries */
    uint32_t logic_nodes_cap_2d8;    /* +0x2d8 */
    int32_t  logic_nodes_start_2dc;  /* +0x2dc */
    uint32_t logic_nodes_count_2e0;  /* +0x2e0 */
    uint8_t  pad_2e4[0x358 - 0x2e4];
    void    *bool_in_array_358;      /* +0x358 */
    uint32_t bool_in_cap_360;        /* +0x360 */
    int32_t  bool_in_start_364;      /* +0x364 */
    uint32_t bool_in_count_368;      /* +0x368 */
    void    *bool_out_array_370;     /* +0x370 */
    uint32_t bool_out_cap_378;       /* +0x378 */
    int32_t  bool_out_start_37c;     /* +0x37c */
    uint32_t bool_out_count_380;     /* +0x380 */
    void    *f32_in_array_388;       /* +0x388 */
    uint32_t f32_in_cap_390;         /* +0x390 */
    int32_t  f32_in_start_394;       /* +0x394 */
    uint32_t f32_in_count_398;       /* +0x398 */
    void    *f32_out_array_3a0;      /* +0x3a0 */
    uint32_t f32_out_cap_3a8;        /* +0x3a8 */
    int32_t  f32_out_start_3ac;      /* +0x3ac */
    uint32_t f32_out_count_3b0;      /* +0x3b0 */
    void    *composite_in_array_3b8; /* +0x3b8 */
    uint32_t composite_in_cap_3c0;   /* +0x3c0 */
    int32_t  composite_in_start_3c4; /* +0x3c4 */
    uint32_t composite_in_count_3c8; /* +0x3c8 */
    void    *composite_out_array_3d0;/* +0x3d0 (plVar1 = obj+0x3d0 in collector) */
    uint32_t composite_out_cap_3d8;  /* +0x3d8 */
    int32_t  composite_out_start_3dc;/* +0x3dc */
    uint32_t composite_out_count_3e0;/* +0x3e0 */
} pw_b_vehicle_logic_slot_owner_touched;

typedef struct pw_b_vehicle_logic_slot_touched {
    void    *vftable_000;           /* +0x000 c_vehicle_logic_slot_* (input/output bool/f32/composite) */
    uint8_t  pad_008[8];            /* +0x008 zeroed at alloc */
    void    *logic_entry_010;        /* +0x010 backptr to 0x40-byte logic-node entry (puVar8[2] = entry) */
    uint8_t  pad_018[8];
    uint64_t value_020;              /* +0x020 value payload (zeroed by slot3 clear; bool 0x3f800000=1.0f on slot1 update) */
    uint64_t value_028;              /* +0x028 second value/counter (zeroed on clear; decremented on slot4 for composite ring) */
} pw_b_vehicle_logic_slot_touched;

/* c_scene_vehicle_component_microprocessor (ctor @0x140461230, 299 B).
   Chain: FUN_14033d820 extended-base ctor (zeroes +0xb8..+0x148 ring headers)
   -> *this = microprocessor vftable @0x140b90a28 (LEA @0x140461243)
   -> FUN_14038fcf0 inner ctor at this+0x148 -> zeroes logic-ring headers
   +0x358..+0x430 (matches pw_b_vehicle_logic_slot_owner_touched rings:
   array/cap/dword-count triples) and tail word/qword/dword at
   +0x448/+0x44c/+0x454. Base chain FUN_14033d8a0 (c_scene_vehicle_component_base
   ctor, 226 B) sets base/dynamic vtables and a storm_str16 at +0xa8.
   The "tree vtable" @0x140b90df0 is the tail of the base vtable (slots 40+);
   tree walkers dispatch via derived slots 6/7/8. */
typedef struct pw_b_microprocessor_component_touched {
    void    *vftable_000;           /* +0x000 c_scene_vehicle_component_microprocessor::vftable @0x140b90a28 */
    uint8_t  pad_008[0x148 - 0x08]; /* +0x008..0x147 base/extended fields (extended ctor zeroes +0xb8..+0x148) */
    uint8_t  inner_148[0x358 - 0x148]; /* +0x148 inner object (FUN_14038fcf0) .. +0x357 */
    /* logic rings @+0x358..+0x43f: see pw_b_vehicle_logic_slot_owner_touched */
    uint8_t  logic_rings_358[0x448 - 0x358];
    uint16_t word_448;              /* +0x448 word zeroed by ctor */
    uint8_t  pad_44a[2];
    void    *field_44c;           /* +0x44c qword zeroed by ctor (slot7_and_broadcast root reads *(int*)(self+0x44c) as arg3) */
    int32_t  field_454;           /* +0x454 dword zeroed by ctor */
} pw_b_microprocessor_component_touched;

/* Vehicle-body tick state embedded at c_scene_vehicle_body+0x738
   (vehicle_body_tick_state_ctor @0x14049aa70, called by vehicle-body ctor
   FUN_14049a390 as FUN_14049aa70(param_1+0x738); ctor writes through
   qword idx 0x15b = byte +0xb58 rel. to tick state, i.e. body+0x1290;
   no explicit size store found). Touched fields only:
   ring headers are pw_b_ptr_ring {array@+0, cap@+8, start@+0xc, count@+0x10}
   relative. Ring B (array tick+0x98 = body+0x830, cap +0xa0, start +0xa4,
   count +0xa8) and ring A (tick+0x110 = body+0x848, cap +0x118,
   start +0x11c, count +0x120) are ZEROED by this ctor (cap/start/count
   0 in pseudo; array 0). Their destroyers are FUN_1408c7c70 / FUN_1408bdf20
   (called from vehicle_body_reset_tick_state @0x140482710 and the
   duplicate teardown FUN_1404bca00, both with LEA [body+0x848] /
   [body+0x830] into destroyers which DIV-mod walk and free elements).
   Grow writer FOUND (2026-12-09 15:11 session): vehicle_body_rings_grow_and_populate
   @0x140489520 (called with tick state body+0x738) grows BOTH rings with
   max(2cap,0x20) -- ring A sites @0x140489a6e-a80 and @0x14048c01b-c02d, ring B
   site @0x14048abff-ac11 (asm ev_c8d89e47...) -- so caps are pow2-or-min-0x20
   and DIV->AND-mask is safe in vehicle_body_water_terrain_tick. Parent chain:
   vehicle_world_load_request_forward @0x1405493f0 (vtable DATA @0x140b0e638)
   -> vehicle_world_finalize_and_populate_bodies @0x1404be600 (per-body loop,
   entry stride 0xf0) -> vehicle_body_rings_populate_parent @0x1404aaa00
   (per-body finalize; grower call with body+0x738). No non-pow2 cap writer
   of A/B was located.
   Also touched (body-relative in reset): tick-state start body+0x738
   (FUN_1408be1b0 resettable ring called twice), reset rings at
   body+0x860/+0x8a8 (FUN_1408ce950/FUN_1408cebe0), output ring
   body+0xab8, config pair at body+0x20/+0x28.
   Owner body size >= 0x14f4 (ctor writes to +0x147c etc.). */
typedef struct pw_b_vehicle_body_tick_state_touched {
    uint8_t  pad_000[0x98];        /* tick+0x000..0x097 (body+0x738..0x7cf) */
    void    *ring_b_array_098;     /* tick+0x098 = body+0x830 */
    uint32_t ring_b_cap_0a0;       /* tick+0xa0 = body+0x838: ctor 0 */
    int32_t  ring_b_start_0a4;     /* tick+0xa4 = body+0x83c: ctor 0 */
    uint32_t ring_b_count_0a8;     /* tick+0xa8 = body+0x840: ctor 0 */
    uint8_t  pad_0ac[0x110 - 0xac];
    void    *ring_a_array_110;     /* tick+0x110 = body+0x848 */
    uint32_t ring_a_cap_118;       /* tick+0x118 = body+0x850: ctor 0 */
    int32_t  ring_a_start_11c;     /* tick+0x11c = body+0x854: ctor 0 */
    uint32_t ring_a_count_120;     /* tick+0x120 = body+0x858: ctor 0 */
} pw_b_vehicle_body_tick_state_touched;

/* c_vehicle_local_thread_task_load (TD ".?AUc_vehicle_local_thread_task_load@@"
   @0x140ce1ab0; 2-slot vtable @0x140b0e630: slot0 scalar-deleting dtor
   @0x140549490 frees 0x128, slot1 execute @0x1405493f0). Size 0x128
   (dtor sized free @0x14054951d). Only fields touched by execute
   (13-arg rebuild) + dtor frees are named; ++task object layout:
   +0x00 vftable, mm_thread_task base (+0x10 mutex / +0x60 signal /
   +0x68 cond / +0xb0 submitted), then load args: +0xb8 mgr-ptr source
   (execute arg0 = *(*(this+0xc0)+8)), +0xc0 nested ptr,
   +0xc8/+0xd0 path str16 (buf/len freed by dtor), +0xd8/+0xe0 second
   str16, +0xe8/+0xf0/+0xf8/+0x100 ptrs, +0x108 dword, +0x110 ptr,
   +0x120 dword, +0x124/+0x125 bytes. Allocator
   network_outgoing_enqueue_vehicle_load_task @0x140549660 fills these
   from its args and submits via thread_task_queue_submit. */
typedef struct pw_b_vehicle_local_thread_task_load_touched {
    void    *vftable_000;           /* +0x000 c_vehicle_local_thread_task_load::vftable @0x140b0e630 */
    uint8_t  pad_008[0xb8 - 0x08];  /* mm_thread_task base fields (+0x10 mutex, +0x60 signal, +0x68 cond, +0xb0 submitted) */
    void    *field_0b8;             /* +0xb8 execute arg2 source */
    void    *nested_0c0;            /* +0x0c0 execute arg0 = *(nested+8) (mgr/container) */
    void    *path1_buf_0c8;         /* +0x0c8 storm_str16 buf (len +0xd0) freed by dtor */
    uint8_t  pad_0d0[8];
    void    *path2_buf_0d8;         /* +0x0d8 storm_str16 buf (len +0xe0) freed by dtor */
    uint8_t  pad_0e0[8];
    void    *ptr_0e8;               /* +0x0e8 execute arg3 */
    void    *ptr_0f0;               /* +0x0f0 execute arg4 */
    void    *ptr_0f8;               /* +0x0f8 execute arg5 */
    void    *ptr_100;               /* +0x100 execute arg6 */
    void    *ptr_108;               /* +0x108 execute arg7 */
    void    *ptr_110;               /* +0x110 execute arg9 (this+0x110 passed as arg) */
    uint8_t  pad_118[0x120 - 0x118];
    uint32_t dword_120;             /* +0x120 execute arg11 */
    uint8_t  byte_124;              /* +0x124 execute arg12 */
    uint8_t  byte_125;              /* +0x125 execute arg13 */
    uint8_t  pad_126[0x128 - 0x126];
} pw_b_vehicle_local_thread_task_load_touched;

/* Next vtable after the load task: c_scene_vehicle_component_ladder
   (TD ".?AUc_scene_vehicle_component_ladder@@" @0x140ce2878; COL @0x140be8338,
   COL ptr @0x140b0e650). Head @0x140b0e658: slot0 0x14033dd10 (57 B
   deleting dtor, frees 0xc0), slot1 0x140327dd0 set_definition,
   slot2 0x140327f60 allocate_slot_array, slot3 stub, slot4 0x140328030,
   slot5 0x14032b7e0, slot6 0x140378770, slot7 0x1400cb690, slot8+ stub.
   Recorded so the load-task vtable region is not misread as one large
   vtable again. */
typedef struct pw_b_ladder_component_vtable {
    void *slot_00_dtor;            /* 0x140b0e658 -> 0x14033dd10 */
    void *slot_01_set_definition; /* -> 0x140327dd0 */
    void *slot_02_allocate_slot_array; /* -> 0x140327f60 */
    void *slot_03;                 /* -> 0x14008fce0 stub */
    void *slot_04;                 /* -> 0x140328030 */
    void *slot_05;                 /* -> 0x14032b7e0 */
    void *slot_06;                 /* -> 0x140378770 (6 B) */
    void *slot_07;                 /* -> 0x1400cb690 */
} pw_b_ladder_component_vtable;

/* c_scene_vehicle_component_microprocessor high slots (vtable @0x140b90a28,
   COL ptr @0x140b90a20 = 0x140bcd928 -> TD 0x140ccf708
   ".?AUc_scene_vehicle_component_microprocessor@@"). Slot 120 (+0x3c0,
   byte offset 960) = rebuild_logic_slots_and_collect @0x140394840; slot 121
   (+0x3c8) = c_vehicle_component_tree::dispatch_slot6_query_root @0x140395650.
   The prior "tree vtable @0x140b90df0" is this same vtable at slot 121, not a
   separate vtable (no COL-ptr slot precedes it; qword @0x140b90de8 is slot
   120's value). Slots 110-119 are 0x14032d1d0..0x14032d2a0 accessor helpers.
   Only the +0x3c0/+0x3f8 pair is named here; full 148-slot layout lives in
   PROGRESS-B. Getter slot 7 (@0x1400cb690, 4 B identity) returns this. */
typedef struct pw_b_microprocessor_high_slots_touched {
    uint8_t  pad_000[0x3c0];
    void    *slot_120_rebuild_logic_slots; /* +0x3c0 -> 0x140394840 (1474 B; sole rcx=self dispatch after creation/load) */
    void    *slot_121_tree_slot6_root;     /* +0x3c8 -> 0x140395650 (12 B: dispatch_slot6_query(self+0x1c0)) */
    uint8_t  pad_3d0[0x28];
    void    *slot_127_tree_slot7_broadcast_root; /* +0x3f8 -> 0x140394e60 (61 B: dispatch_slot7+slot8 on self+0x1c0) */
} pw_b_microprocessor_high_slots_touched;

/* Logic-owner sub-object at microprocessor this+0x148 (c_vehicle_logic_slot_owner_ctor
   @0x14038fcf0, 427 B; rings zeroed here + in microprocessor ctor). Size 0x230
   (alloc sites FUN_140393b10/c80). Touched fields only: inner object at +0x00
   (FUN_14038fea0 nested init), str16 name @+0x20 ("Microcontroller"), str16
   description @+0x30 ("No description set."), dwords @+0x40/+0x44 = 2/2,
   int array @+0x60 (0x40 = 16 dwords alloc'd), flat ring @+0xb8
   ({array,cap,start,count} = {+0xb8,+0xc0,+0xc4,+200}), logic-node source
   ring @+0x2d0 (64 B entries), per-type slot rings @+0x358..+0x430 (see
   pw_b_vehicle_logic_slot_owner_touched). Rebuild/collect operates on this
   sub-object (param = this+0x148). */
typedef struct pw_b_microprocessor_logic_owner_touched {
    uint8_t  inner_000[0x20];      /* +0x000 inner sub-object (FUN_14038fea0) */
    void    *name_buf_020;         /* +0x020 storm_str16 buf (len +0x28) */
    uint32_t name_len_028;         /* +0x028 */
    uint32_t name_cap_02c;         /* +0x02c */
    void    *desc_buf_030;         /* +0x030 storm_str16 buf (len +0x38) */
    uint32_t desc_len_038;         /* +0x038 */
    uint32_t desc_cap_03c;         /* +0x03c */
    int32_t  dword_040;            /* +0x040 = 2 (ctor) */
    int32_t  dword_044;            /* +0x044 = 2 (ctor) */
    uint8_t  pad_048[0x60 - 0x48];
    void    *int_array_060;        /* +0x060 array of 16 dwords (ctor _aligned_malloc 0x40) */
    uint8_t  pad_068[0xb8 - 0x68];
    void    *flat_ring_array_0b8;  /* +0xb8 collected slot-object ring */
    uint32_t flat_ring_cap_0c0;    /* +0xc0 */
    int32_t  flat_ring_start_0c4;  /* +0xc4 */
    uint32_t flat_ring_count_0c8;  /* +200 */
    /* +0x2d0 logic-node ring and +0x358.. rings: see pw_b_vehicle_logic_slot_owner_touched */
    uint8_t  remaining_0cc[0x230 - 0xcc];
} pw_b_microprocessor_logic_owner_touched;

/* Logic-file entry (0x230 B, alloc'd by microprocessor_logic_file_register
   @0x140393b10 / microprocessor_logic_csv_register @0x140393c80, init'd by
   c_vehicle_logic_slot_owner_ctor @0x14038fcf0). Touched fields:
   +0x00 inner, +0x20 name str16 (set from caller path/name), +0x30 desc
   str16, +0x40/+0x44 = 2/2, +0x210 timestamp qword (csv dedup compare),
   +0x218 str16 buf ptr (name copy), +0x220 name len, +0x228 dword,
   +0x22c found/active byte. Kind dword @+0x228? No: kind stored at
   entry qword 0x45 (=+0x228? see pseudo: puVar3[0x45]=4 file / =3 csv;
   qword idx 0x45 = byte +0x228). */
typedef struct pw_b_microprocessor_logic_entry_touched {
    uint8_t  inner_000[0x20];
    uint8_t  name_str16_020[0x10];  /* +0x020 {buf,len,cap} */
    uint8_t  desc_str16_030[0x10];  /* +0x030 {buf,len,cap} */
    int32_t  dword_040;             /* +0x040 = 2 */
    int32_t  dword_044;             /* +0x044 = 2 */
    uint8_t  pad_048[0x210 - 0x48];
    uint64_t timestamp_210;         /* +0x210 stamp (csv register keeps max) */
    void    *name_copy_buf_218;     /* +0x218 copied name buffer */
    uint32_t name_copy_len_220;     /* +0x220 */
    uint32_t kind_228;              /* +0x228 = 4 (file) / 3 (csv) */
    uint8_t  active_22c;            /* +0x22c byte */
    uint8_t  pad_22d[0x230 - 0x22d];
} pw_b_microprocessor_logic_entry_touched;

/* Vehicle load-request entry (0x98 B, alloc'd zeroed by
   vehicle_load_request_alloc @0x1405499b0, ring @owner+0x320: cap@+0x328,
   start@+0x32c, count@+0x330, array@+0x320; owner = c_application_state_game
   embedded at +0x16a50). Touched fields (from finalize @0x140549e00 /
   republish @0x14054a120 / enqueue @0x140549660 pseudocode): +0x04 id,
   +0x08 vehicle-build object ptr (FUN_1404bf060 target, per-body ring at
   +0x10 count), +0x0c byte (set 2 after enqueue in builders), +0x10 state
   (1 fresh alloc -> 2 queued/enqueued; 3 = RE-MARK of a state==5 entry
   only, distance/timeout-gated in both sidecar builders -- never written
   before the enqueue require-1 gate; 4 worker-built -> 5 finalized),
   +0x18 load-task ptr (0x128
   c_vehicle_local_thread_task_load, destroyed vcall+0,1 on finalize),
   +0x20 buffer ptr, +0x28 buffer len/cap. */
typedef struct pw_b_vehicle_load_request_entry_touched {
    uint8_t  pad_000[0x04];
    int32_t  vehicle_id_004;        /* +0x004 */
    void    *vehicle_obj_008;        /* +0x008 FUN_1404bf060 target */
    uint8_t  pad_00c_byte;           /* +0x00c set 2 post-enqueue */
    uint8_t  pad_00d[0x10 - 0x0d];
    int32_t  state_010;              /* +0x010 = 1/2/3/4/5 */
    uint8_t  pad_014[0x18 - 0x14];
    void    *load_task_018;          /* +0x018 0x128 task */
    void    *buffer_020;             /* +0x020 copied token buffer */
    uint32_t buffer_len_028;         /* +0x028 */
    uint8_t  remaining_02c[0x98 - 0x2c];
} pw_b_vehicle_load_request_entry_touched;

/* Vehicle-editor mode-9 sub-object (editor+0x2760; see
   pw_b_vehicle_editor_touched.subobj_2760). Touched fields from
   vehicle_editor_slot7_mode9_pass @0x1407beb70 asm+pseudocode (this
   session): +0x108 mode word (==0x13 gates the per-component pass;
   head CMP [r13+0x108],0x13),
   +0x160/+0x168/+0x16c/+0x170 ptr ring (array/cap/head/count),
   +0x228/+0x230/+0x234/+0x238 ptr ring, +0x240/+0x248/+0x24c/+0x250 ptr
   ring, +0x98 dispatch target ptr, +0x3b0 clear byte (slot12 helper),
   +0x70f8/+0x7398 camera-ish subobjects (head vcalls).
   Per-entry objects reached via rings carry: +0x20 byte (selection
   test), +0x38 ptr ring {array@+0x38, cap@+0x40, head@+0x44, count@+0x48},
   +0x20 ptr ring {array@+0x20, cap@+0x28, head@+0x2c, count@+0x30},
   +0x48 dword. Timing ring at pass-arg app (+0x1a0 array/+0x1a8 cap/
   +0x1ac head/+0x298 frame counter, 0x98-stride entries) is on the
   APP object, not this sub-object -- see pw_b_vehicle_editor_touched. */
typedef struct pw_b_vehicle_editor_mode9_subobj_touched {
    uint8_t  pad_000[0x98];
    void    *dispatch_target_098; /* +0x098 (mode9 tail: FUN_1401e4360 arg) */
    uint8_t  pad_0a0[0x108 - 0xa0];
    int32_t  mode_word_108;       /* +0x108 == 0x13 gates pass */
    uint8_t  pad_10c[0x160 - 0x10c];
    void    *ring160_array;       /* +0x160 */
    uint32_t ring160_cap_168;     /* +0x168 */
    int32_t  ring160_head_16c;    /* +0x16c */
    uint32_t ring160_count_170;   /* +0x170 */
    uint8_t  pad_174[0x228 - 0x174];
    void    *ring228_array;       /* +0x228 */
    uint32_t ring228_cap_230;     /* +0x230 */
    int32_t  ring228_head_234;    /* +0x234 */
    uint32_t ring228_count_238;   /* +0x238 */
    void    *ring240_array;       /* +0x240 */
    uint32_t ring240_cap_248;     /* +0x248 */
    int32_t  ring240_head_24c;    /* +0x24c */
    uint32_t ring240_count_250;   /* +0x250 */
    uint8_t  pad_254[0x3b0 - 0x254];
    uint8_t  clear_byte_3b0;      /* +0x3b0 cleared by slot12 mode9 helper */
} pw_b_vehicle_editor_mode9_subobj_touched;

/* Per-entry object in mode-9 rings (touched fields only). */
typedef struct pw_b_mode9_ring_entry_touched {
    uint8_t  pad_000[0x20];
    uint8_t  sel_byte_020;        /* +0x020 selection test byte */
    uint8_t  pad_021[0x38 - 0x21];
    void    *ring38_array;        /* +0x38 inner ptr ring array */
    uint32_t ring38_cap_040;      /* +0x040 */
    int32_t  ring38_head_044;     /* +0x044 */
    uint32_t ring38_count_048;    /* +0x048 */
    uint32_t dword_048b;          /* +0x048 dword field (entry+0x48 nonzero test) */
} pw_b_mode9_ring_entry_touched;

/* Ptr-ring erase-at-index header (FUN_14089d9a0, renamed
   ptr_ring_erase_at_index this session). Same pw_b_ptr_ring layout
   (array@+0/cap@+8/start@+0xc/count@+0x10). Erase semantics: destroy
   element via vcall slot0(elem,1) if non-null, shift-compact successors
   (2 DIVs per shift step), count--; free+zero when count hits 0; else
   shrink to cap/2 via ring_realloc_capacity when count<cap/2 && cap>0x20
   (cap/2 of a pow2 cap stays pow2; min-0x20 floor preserved). Sole
   caller: editor slot-12 dedup @0x1407f6c10 (2 sites). */
typedef struct pw_b_ptr_ring_erase_header_touched {
    void    *array_000;     /* +0x000 */
    uint32_t capacity_008;  /* +0x008 pow2-or-min-0x20 (grow idiom) */
    int32_t  start_00c;     /* +0x00c */
    uint32_t count_010;     /* +0x010 decremented by erase */
} pw_b_ptr_ring_erase_header_touched;

/* Vehicle-editor mode-9 entry ring header (entry+0x18 base;
   vehicle_editor_entry_ring_append @0x1407ba3f0 this session).
   RBX=entry+0x18; array@+0x00, cap@+0x08, start@+0x0c, count@+0x10
   relative to RBX (i.e. entry+0x18/+0x20/+0x24/+0x28). Grow:
   max(2cap,0x20) via LEA EDX,[R8+R8]; MOV EAX,0x20; CMP; CMOVB.
   Nodes are 0x10-byte (alloc FUN_14095ca68(0x10) @0x1407ba411) with
   fields node+0x00/+0x04/+0x08/+0x0c. The F3 (entry+0x20) and F2
   (entry+0x38) pass rings are the same header shape at different
   bases (entry+0x20: array entry+0x20/cap+0x28/head+0x2c/count+0x30;
   entry+0x38: array entry+0x38/cap+0x40/head+0x44/count+0x48) --
   all pow2 by the same grow idiom. */
typedef struct pw_b_vehicle_editor_entry_ring_touched {
    void    *ring18_array;  /* entry+0x18 (RBX+0x00) */
    uint32_t ring18_cap_020;/* entry+0x20 (RBX+0x08) */
    int32_t  ring18_head_024;/* entry+0x24 (RBX+0x0c) */
    uint32_t ring18_count_028;/* entry+0x28 (RBX+0x10) */
    uint8_t  pad_02c[0x38 - 0x2c];
    void    *ring38_array;  /* entry+0x38 */
    uint32_t ring38_cap_040;/* entry+0x40 */
    int32_t  ring38_head_044;/* entry+0x44 */
    uint32_t ring38_count_048;/* entry+0x48 */
} pw_b_vehicle_editor_entry_ring_touched;

/* Editor mode-9 subobj rings +0x160/+0x240 + app timing ring (this session).
   Layouts asm-verified in vehicle_editor_slot7_mode9_pass @0x1407beb70:
   subobj+0x160: array@0x160 cap@0x168 head@0x16c count@0x170 (DIV 0x1407bf923, guard CMP [r13+0x170],0);
   subobj+0x240: array@0x240 cap@0x248 head@0x24c count@0x250 (DIV 0x1407c02ae, guard CMP [r13+0x250],0);
   app timing: array@app+0x1a0 cap@+0x1a8 head@+0x1ac framecount@+0x298 stride 0x98 (DIV 0x1407c0cab, always-run tail).
   Caps pow2-or-min-0x20 (see SYMBOLS-B 0x1407beb70 line). */
typedef struct pw_b_mode9_subobj_rings_touched {
    void    *ring160_array;  /* subobj+0x160 */
    uint32_t ring160_cap;    /* subobj+0x168 */
    int32_t  ring160_head;   /* subobj+0x16c */
    uint32_t ring160_count;  /* subobj+0x170 */
    uint8_t  pad_174[0x240 - 0x174];
    void    *ring240_array;  /* subobj+0x240 */
    uint32_t ring240_cap;    /* subobj+0x248 */
    int32_t  ring240_head;   /* subobj+0x24c */
    uint32_t ring240_count;  /* subobj+0x250 */
} pw_b_mode9_subobj_rings_touched;

/* Vehicle-editor mode-9 sub-object ctor @0x1407ba570 (1319 B; sole caller
   editor ctor @0x1407cbae0). Constructs the sub-object at editor+0x2760
   (the receiver of vehicle_editor_slot7_mode9_pass): zeroes ring headers,
   embeds logic owner (c_vehicle_logic_slot_owner_ctor at param_1+0x23
   qwords = byte +0x118), plants mm_drawable_geometry(_quad) vtables,
   builds a 0x140-count array of 0x48-byte elements at +0x470 (qword idx
   0x8e), installs mm_camera_orthographic at byte +0x7c0 (qword idx 0x1f8?
   puVar1 = param_1+0xe1f qwords = byte +0xf8*8 = +0x7c0), installs
   materials, stores args, seeds flags 7, reserves str16 at +0xea5.
   Touched fields only; total size >= 0xeb8 qwords (0x7740). */
typedef struct pw_b_vehicle_editor_mode9_subobj_ctor_touched {
    uint8_t  pad_000[0x118];
    uint8_t  logic_owner_118[0x230];   /* +0x118 c_vehicle_logic_slot_owner_ctor */
    uint8_t  pad_348[0x7c0 - 0x348];
    uint8_t  ortho_camera_7c0[0x288];  /* +0x7c0 mm_camera_orthographic (extent per ctor fields +0x27c/+0x284 = cam+0x3f8/+0x400; conservative 0x288) */
} pw_b_vehicle_editor_mode9_subobj_ctor_touched;

/* Vehicle-editor create-from-selection helpers classified 2026-12-09 ~16:08 UTC.
   All editor-action-time (slot-20 dispatched / mode-1 gated); none per-frame.
   0x140807ad0 vehicle_editor_create_from_selection_full(longlong *editor):
   iterates editor[0x279] selection ring + component rings at +0x3f0/+0x400,
   placement test FUN_14080ae40, registration FUN_1404602e0(200B objects).
   0x14080c5c0 vehicle_editor_create_component_and_place(editor, src, ctx,
   *errcode): errcodes 0x1a (placement gate FUN_14080b700), 0x1b (vtable+0x120
   null / alloc null), 0x1c (commit FUN_1404c1f90); field copy +0x34..+0x4c.
   0x1407fc1c0 vehicle_editor_mirror_target_lookup(editor, int *grid):
   editor+0xe80 mirror plane (1/2/3) selects axis origin editor+0xe98/+0xe9c/
   +0xea0; grid snapped x0.25, 3x3 mirror matrix at entry+0x2c8; target ring
   editor+0x13c8/+0x13d0..., selected-set ring +0x1810/+0x1818/+0x181c/+0x1820
   searched linearly for FUN_1404aca40 parent. No new struct: fields above are
   touched offsets on the existing editor object (see mode-9/editor structs). */

/* Vehicle-editor slot-7 mode-8 / slots 21-22 / placement fields touched
   2026-12-09 16:11 UTC. Editor-action-time only; none per-frame steady.
   vehicle_editor_mode8_facing_gizmo_pass @0x1407f00b0: ring header at
   editor+0x13b0 {array@+0x13b0, cap@+0x13b8, head@+0x13bc, count@+0x13c0},
   parent matrix @ editor+0x13c8 -> +0x190..+0x208 doubles, facing ref
   editor+0xe0/+0xe8/+0xf0 doubles, gate byte editor+0xfe0==1, mode int
   editor+0xe7c==8 (in slot7_render_pass). Entries 0x18 bytes: int3 pos
   @+0/+4/+8 (x0.25 snap), dir int3 @+0xc/+0x10/+0x14.
   c_game_state_vehicle_editor::slot_21_is_ready @0x140813870: byte
   editor+0xe11, int* editor+0xe50 (deref ==1). slot_22 @0x140813d60:
   double+dword buffers editor+0xfac/+0xfb4 and +0xfb8/+0xfc0.
   vehicle_editor_placement_overlap_test @0x14080ae40: ring A header
   param_2 {array@+0, cap@+8, head@+0xc, count@+0x10} of 8-byte body
   ptrs; ring B at logicSub+0x1d0 or compDef+0xa8, 0x3c-stride voxels
   (int3); body octree at body+0x3a8 (root ptr +0x3b0); parent matrix
   doubles at *(grid+4)+0x2c8..+0x300; mat3x3 ints param_5[0..8].
   vehicle_editor_placement_rebuild_and_validate @0x140805230: editor
   +0x13b0 ring (freed/rebuilt), anchors +0x12f8/+0x1300/+0x1308 doubles,
   body rings +0x13c8/+0x13d0, component rings +0x3f0/+0x400, stack
   octree roots local_b0[8]. No new pw_b_ struct minted; touched-fields
   note only (editor object layout unchanged). */

/* Gadget submitter + placement Phase-B gate (2026-12-09 16:14 UTC).
   vehicle_editor_gadget_submit @0x140810ab0: render sub-object at
   editor+0x948 {+8 -> shader/list block (count +0x4e0, stride-0x10 ints
   at +0x468, program at +0x50), +0x10/+0x18 attrib program ptrs,
   +0x20 uniform ptr, +0x28 matrix uniform ptr, +0x30 color uniform ptr,
   +0x38/+0x40/+0x48/+0x50 uniform ptrs}; list_owner *list_owner ->
   linked list (count at +0x10, entries 0x48 stride, gate short at +0x40);
   mesh: +0x5c index count, +0x60 vbo, +0x64 ibo.
   vehicle_editor_placement_phaseB_gate @0x14080b700: editor extents
   floats +0xd70/+0xd74/+0xd78, offsets doubles +0xcb8/+0xcc0/+0xcc8;
   comp matrix ints at [6]/[7]/[8]/[9]/[10] qwords and +0x34/+0x3c/
   +0x44/+0x4c; bbox via vtable+0x288/+0x290.
   Timestamp ring (D family, wrapped in update_thread_task::run):
   owner+0x18 array (stride 0x58/channel), count@+0x20 channels,
   mutex +0x28; entry: cells 0x40-stride, +0x28 counter, +0x30 head-stamp,
   +0x48 1s-rate. No new pw_b_ struct minted; touched-fields note only. */

/* render_submit_pass_per_element_submit @0x1406de000 (2026-12-09 16:15 UTC).
   p1 app ctx: +0x2508/+0x2518, +0x2568/+0x2578, +0x2530/+0x2548, +0x2600/+0x2618,
   +0x2620 shader-program ptr pairs {subobj@+0x2508.. (program +0x50, uniform
   list: count +0x4e0 int, location ints at +0x468 stride 0x10)}; p6 item ctx:
   three ring families -- header A {array@+0x318, cap@+0x320, head@+0x324,
   count@+0x328, stride 0xC8}, header B {array@+0x378, cap@+0x380,
   head@+0x384?, count@+0x388, stride 0xE0}, header C {array@+0x390,
   cap@+0x398, head@+0x39c, count@+0x3a0, stride 0x200}; entries: mesh ptr
   @+0x00 (-> mesh: idxcount@+0x5c, vbo@+0x60, ibo@+0x64),
   count@+0x08, a4@+0x0c, matrices @+0x10.. (blend src +0x50/qword10,
   dst +0x10/qword2 via FUN_1401e7ec0), AABB doubles @+0xC8..,
   bytes +0xC1 (cull-face flag) / +0xC2 (frustum-skip flag), alpha float
   param_6+0x89c. render_draw_mesh_indexed @0x1406796c0: subobj +0x10/+0x18
   attrib ptrs, +0x28/+0x30 uniform ptrs. _b @0x14092b630: +0x20 uniform4f ptr,
   instancing via 0x8a11 buffer at meshctx+0x2c (stride +0x3c), chunks of 1000.
   No new pw_b_ struct minted (p6 item-ctx layout overlaps the render-context
   views already in this file); touched-fields note only. */

/* 2026-12-09 16:19 UTC: mission-editor render_slot_11 @0x140821660 (vtable
   @0x140af1028 slot 11) + menu_background_render @0x140840690 (app-menu vtable
   @0x140b4da60 slot 9) touched fields only (no new pw_b_ struct):
   slot11 self: +0x350 vcall obj, +0x3b8/+0x3c0 floats, +0x4040 arg obj,
   +0xb8 axis mode (0/1/2), +0xb85b0 byte flag, +0xb86d8 ptr, +0xb9158 ptr,
   +0xb9278 gate ptr, +0xb8be6 byte, +0xb8c28/+0xb8e10/+0xb8ff8 gizmo objs,
   +0xb8598 ring owner.
   menu self: +0x2f0 embedded obj (vcall+0, arg app+0x900), +0x2f8/+0x33e0
   prepare args, +0x568 dword, +0x570 submit ctx, +0xbdd28 submit arg4 ctx,
   +0xbd700 FUN_1401e4360 arg; app: +0x8f0/+0x8f4 viewport, +0x900 dword,
   +0x1a0 timing ring (cap +0x1a8, head +0x1ac, stride 0x98) for slot11.
   Soft-pair twins @0x140156330/_a vs @0x1401555f0/_b: identical 1081 B
   templated body, work-list entries 16 B {bodyA,bodyB}, doubling alloc via
   PTR_FUN_140cc36d8 (init 0x800/0x80 entries); differ ONLY in the depth==0
   resolve leaf: _a -> FUN_140145c10 (1230 B, 8-corner deviation), _b ->
   FUN_140145170 (1246 B, stack btSoftClusterCollisionShape broadphase). */

/* 2026-12-09 16:24 UTC: mission slot13 @0x140829190, menu ungated forwards,
   soft flush callee, sim submit core touched fields only (no pw_b_ struct):
   mission self: +0xb92a3..+0xb92a8 key-held bytes (6 bindings via getter
   0x14021abb0 fields +0x2808/+0x2860/+0x28b8/+0x2910/+0x2968/+0x29c0),
   +0xb92a9/+0xb92aa OR bytes from input bytes param2+0xd88..+0xd8f,
   +0xb88d8 focused ptr, +0xb8748/+0xb8b88 forward args,
   +0x5d0/+0x5d8/+0x5e0 camera doubles, +0xb9280/+0xb9288/+0xb9290 reset
   doubles, +0xb9278 gizmo ptr, +0xbc mode int (0x1f gate).
   menu self: +0xbd700 UI root (slots +0x58/+0x60 ungated forwards).
   soft: header-fnptr free @0x14015a7f0 derefs [arg-8] to PTR @0x140cc36c8
   (thunk_FUN_1409aa8a4 indirection); callers 212 incl flush @0x14014be30.
   sim core @0x1407b01a0: self +0x10 resource mgr, +0xce8->b630/a170/be90
   three-phase, +0x1790 camera, +0x1b20/+0x1b50/+0x1b60 debug-profiler ring,
   +0x2318 lazily-allocated profiler element, +0x2938/+0x2940 DIV rings
   (stride 0x18, fields +0x48/+0x50/+0x54/+0x58/+0x60), +0x3028 ring
   {array@+0x3028, cap@+0x3030, head@+0x3034, count@+0x3038} (DIV-mod,
   FUN_14069ef90 per entry, skipped when ctx+0xeb1 set), +0x3b48/+0x3b4c/
   +0x3b50 alpha gate, +0x3c41/+0x3c42/+0x3c70 flags, +0x2300 one-shot init
   byte (alloc 0x40 vertex buffer + FUN_1401bb650/1bb1a0), ctx +0xe60 subctx
   {+0x8a0 gate, +0x8a8 AABB, +0x5e8 matrix, +0x6e8 proj}. */

/* 2026-12-09 16:22 UTC: mission-editor slot10 update @0x1408200b0 + slot12
   forward @0x140829450, menu slots @0x140840880/800/850, soft flush
   @0x14014be30 touched fields only (no new pw_b_ struct):
   mission self: +0x4040 FUN_1402bec70 arg, +0x6b8 ring {array@+0x6b8,
   cap@+0x6c0, head@+0x6c4, count@+0x6c8} (vcall+8 per elem then destroyed),
   +0xb8ba8 tick counter, +0xb8bc8->+0x70->+0xc0 vcall+0x128 owner,
   +0xb8748 forward arg ctx, +0xb86e4 flag, +0xb86f8 FUN_1401e4100 arg,
   +0xb8bf0 ring {array@+0xb8bf0, cap@+0xb8bf8, head@+0xb8bfc,
   count@+0xb8c00} vcall+0x128 per entry, +0xb8b88 int ring
   {array@+0xb8b88, cap@+0xb8b90, head@+0xb8b94, count@+0xb8b98}
   FUN_140824490 per entry then freed, +0xb9278 gizmo target ptr
   (modes by *(int*)(self+0xb8) 0/1/2, matrix fields +0x34..+0x70),
   +0xb85f8 tail ring {array@+0xb85f8, cap@+0xb8600, head@+0xb8604,
   count@+0xb8608}, +0x90/+0x98 workshop CCallResult ptrs (0x48 free),
   +0xb9208 autosave counter (>0x708 -> "data/missions_tmp/autosave"),
   +0xb9210..+0xb9240 [+0x120] slot-0 call owners.
   mission slot12 self: +0xb88d8 focused ptr, +0xb8748/+0xb8b88 args.
   menu self: +0xbd8e0 focused-element ptr (slots +0x40/+0x48/+0x50),
   +0xbd750 traversal ctx, +0xbdb90 queue ctx (forwarded verbatim).
   soft block (world+0x270): count@+0x274 (param+4), array@+0x280
   (param+0x10); per body: max-fields +0x40c (iterations), +0x478
   (force ctx), force-entry array +0x750 / count +0x744, entry bytes
   +0x140 (done flag). flush loops: vcall+8/+0x10/+0x18 phases. */

/* 2026-12-09 16:33 UTC: sim submit-core depth-1 + tail touched fields only
   (no new pw_b_ struct):
   subpass 0x1406aa040 self: +0x390/+0x3d0/+0x458 subobjs (bb820/bb500),
   +0x4f8 gate byte; param_4 ring ctx (array@+0, cap@+8, head@+0xc,
   count@+0x10, stride 0x5e0, subrings +0x340/+0x3a8/+0x410/+0x478);
   param_6 ctx gates +0x91 / (param_5==5 mode), ring families stride 0x68
   (entry dist2 @+0x30 vs 156000.0 gate, mat @+0x40/+0x48) and stride 0x5e0.
   wrapper 0x1407b5fd0: self+0x2b18 subpass self, self+0x3c80 mode arg,
   ctx+0x138 camera arg; glDepthMask(0)+glEnable(0xbe2) before call.
   debug overlay 0x1406a9930: flags *param_4 bits 0x20000/0x40000/0x40;
   ring ctx array@+0x40, cap@+0x48, head@+0x4c, stride 0x270;
   entry fields +0x70/+0x78/+0x7c, +0x58/+0x60/+0x64, +0x68/+0x80.
   collision debug 0x1401d7cd0: self[3]+0x20 ring owner (count +0xc,
   array +0x18, soft count +0x274, soft array [owner+0x50]).
   sim core tail: +0x2b10/+0x2ac0/+0x29e8 flag objs (+0x1c byte),
   +0x2af0 ring {array+0x58,cap+0x60,head+100,count+0x68},
   +0x2ad0 owner {+0x50 dirty,+0x51,+0x68,+0x138,+0x140,+0xe8,+0xf8},
   +0x3b30 marker ring {array@+0x3b30,cap@+0x3b38,head@+0x3b3c,
   count@+0x3b40} entries {+0x1c vis,+0x68 str,+0x70 len,+0x78..0x88 pos,
   +0x90,+0x98,+0xa8,+0xb8 dist,+0xbc,+0xc0,+0xc4,+0xc5}; +0x38 lookup
   owner rings +0x30/+0x38/+0x3c/+0x40 and +0x6380/+0x6388/+0x638c/+0x6390
   and +0x4cb0/+0x4cb8/+0x4cbc/+0x4cc0 (binary search by key +0x98).
   UI helpers: ui_root +0x488 press byte (qword +0x91), +0x1e0 captured,
   +0x1d8/+0x1e8/+0x1ec fields (C navctx); child +0x8/+0xc/+0x10/+0x14/+0x18
   layout floats+align (both helpers same struct). */

/* 2026-12-09 16:35 UTC: sim-core tail callees touched fields only (no new pw_b_ struct):
   marker place 0x1407958d0: ring owner param_1 (array@+0x58, cap@+0x60,
   head@+0x64, count@+0x68, ptr entries); entry {+0x8 screenX, +0xc screenY,
   +0x14 yOff, +0x1c visible, +0x60 drawObj, +0x80 id short, +0x84 alpha};
   source entry param_4 {+0 id short, +0x8/+0x10/+0x18 posA doubles,
   +0x20/+0x28/+0x30 posB doubles, +0x38 colorFlag byte}; camera owner
   param_6 {+0x68/70/78 pos, +0x1c8..0x240 matrix4, +0x248/24c/250 facing};
   singleton (0x140296940) +0x5b marker-enable byte; scale float at
   app_ctx+0x900. set-text 0x140246f00 ctx {+0x58 str16 buf, +0x60 len,
   +0x68 style, +0x7c shadowFlag, +0x70..0xa0 layout floats}; apply
   0x140247140 rebuilds draw obj at ctx+0x80 via FUN_1401ba790.
   color apply 0x140244640 obj {+0x58 colorObj, +0x60 mesh, +0xa8 argb}.
   route gather 0x14057c410: graph {+0xa0 octree root}, node pool
   (pages@+0, pageCount@+8 u32, count@+0xc int, 0x30-byte nodes,
   g@+0x18 float, h@+0x1c float), heap ring param_4 is debug overlay's
   local (array@0, cap@+8, head@+0xc, count@+0x10, 8-byte float2 entries).
   octree node (gather 0x1408e2ca0): aabb float4 @+0, children ptrs
   @+0x18.. stride 0x10, leaf ring {array@+0x38, cap@+0x40, head@+0x44,
   count@+0x48} of 8-byte ptrs to entries {pos float2 @+0, extents @+8}.
   thunk 0x140735c90: owner+0x10-> ring {array@+0x64b8, cap@+0x64c0,
   head@+0x64c4}, stride 0x270. */

/* 2026-12-09 16:52 UTC: route-graph + text-rebuild touched fields only (no new pw_b_ struct):
   route graph (0x14057b640/780/bae0): octree root @graph+0xa0; half-box
   float @+0x268, radiusSq float @+0x26c, minSize float @+0x104,
   insert params @graph+0xf8 (ptr) / +0x100 (float); entry ring
   {array@+0x108, cap@+0x110, head@+0x114, count@+0x118} of ptr entries
   {pos float2 @+0x18 (via *entry), name ptr @+0x20, name len @+0x28,
   neighbor ring {array@+8, cap@+0x10, head@+0x14, count@+0x18}};
   AABB ring @graph+0x70 {array, cap@+0x78, head@+0x7c, count@+0x80},
   entries floats @+0xc/+0x10. ensure-point node 0x40 B zeroed.
   text rebuild (0x1401ba790): text_obj {font*@+0x20, geometry*@+0x28,
   maxWidth float @+0x8, scale float @+0x18}; pool owner sorted sets
   @pool+0x180 (erase) / +0x1c8 (insert); geometry obj fields
   +0x28/+0x30/+0x38/+0x40/+0x48(=0x18)/+0x4c/+0x50.
   glyph record 0x20 B {fontPtr@0, codepoint@8, advance@0xc(float),
   penBase@0x10, wordIdx@0x18}; line record 0x10 B {start@0,end@4,
   width@8,pad@0xc}; quad buffer 0x18 B/vertex {x,y,z floats};
   buffer_obj header {buf@0, capBytes1 u32@+8, buf2@+0x10, capBytes2
   u32@+0x18, count1 int@+0x20, count2 int@+0x24} -- NOTE init zeroes
   caps before compare, so allocs always run (see PROGRESS). */

/* 2026-12-09 16:36 UTC: world-build + route-lattice touched fields only (no new pw_b_ struct):
   world build 0x140741cf0: world = *param_1; working flag *(param_4+0x220),
   probe state *(param_4+0x228) -> world+0x228/+0xbaed0/+0x498c; flag pack
   DAT_140cfe3a8..ad (3 pairs) -> world+0xbbbc0; graph ring world+0x64b8
   {array, cap+0x64c0, head+0x64c4} stride 0x270, exactly 2 built;
   build entry ring world+0xbb3a0 {array, cap+8, head+0xc, count+0x10}
   stride 0x110 via FUN_140560dc0; tail filter ring world+0xbb6a0 (ptr
   stride 8, fields +0x44/+0x48/+0x50/+0x58); fog pair world+0xbadb8/c0
   doubles by param_4+0x1dc (1/2/3); ready byte *(param_1+0xa69)=1.
   route node: pos float2 @+0 (param deref), neighbor edge ring
   {array@+0x10, cap@+4 floats, head@+5, count@+6} entries {ptr@0,
   cost float@+4}; tag ring {array@+0x28, cap@+0x30, head@+0x34,
   count@+0x38} entries 0x10 {ptr,len}; flags@+0x20 bit0, str ring @+0x28.
   lattice: bounds ints param_1+0x28/+0x2c (half), +0x30/+0x34 (origin),
   AABB ring param_1+0x70 {array, cap+0x78, head+0x7c, count+0x80}
   entries floats @+0xc/+0x10; tile 1000.0 world units, jitter text
   "ocean_path" len 10 in node str ring @+0x28 (FUN_1408e14a0 grow).
   buffer-init census: all 26 callers fresh/stack or heap-new 0x28;
   no persistent buffer_obj reuse (see PROGRESS 16:36). */

/* 2026-12-09 16:37 UTC: tile/world-build touched fields only (no new pw_b_ struct):
   loaded tile 0x3f0 (FUN_140575c50): registry ring param_1 {array@0,cap+8
   (uint+1),off+0xc,count+0x10}; entry {str@0/len@+8, tiledef subobj@+0x10
   (c_scene_tile_definition), zeroed dests[7] ptrs @+0x2a0 (puVar10+0x54..),
   shallows[4] @+0x310 (0x30-elem rings), contours[10] @+0x350 (0x18-elem)}.
   tiledef (0x140565160): vftable@0, 24 containers +0x10..+0x248 stride 0x18
   (byte @+0x100 =1), ptr/len pairs @+0x258/+0x268; id counter @+8 written by
   0x14056b3a0 ids into each entry +0x120 across ~14 rings.
   source temp (0x1405767b0): 0x150 zeroed str pairs, shallow blocks @+0x150
   (4 x 0x30 ctors FUN_1405768f0), contour blocks @+0x210 (10 x 0x18 ctors
   FUN_1405769b0).
   layer src (0x140564260): ringA {array@0,cap+8,off+0xc(1),count+0x10(2)}
   12 B elems; ringB {array@+0x18(3),cap+0x20(4),off+0x24,count+0x28(5)} u16.
   contour src (0x140564670): ring {array@0,cap+8,off+0xc,count+0x10(2)}
   20 B elems (5 dwords), quads = count>>2.
   entry build (0x140560dc0): entry 0x110 ring world+0xbb3a0; str16 @+0x28
   (buf)/+0x30(len uint); tex handle @+0x50; dims @+0xbc/+0xc0 (ushort pair
   from local_62), size @+0xd0, buf @+0xc8 (param_1+200); fractal buf @+0xe0,
   size @+0xe8. sky obj (0x1402c7350): matrices @param_1 (0x40d388... consts),
   mesh @+0x80 (param_1+0x10), sun/moon tex handles @+0x88..+0x118 stride 0x10
   (param_1+0x11..0x23), quad handle @+0x128 (param_1+0x25), color float3
   @+0x23c(param_4)/+0x24c(param_5) mirrors to +0x47..+0x49 qwords. */

/* 2026-12-09 16:44 UTC: loader element + heap/pool touched fields only (no new pw_b_ struct):
   shallow block 0x30 (0x1405768f0/0x1402ddba0): ringA {array@0, cap@8,
   dword@0x10}, ringB {array@0x18, cap@0x20, dword@0x28}, tail qword@0x24
   zeroed by dtor; contour block 0x18 (0x1405769b0/0x1401b9f20): single
   ring {array@0, cap@8, dword@0x10}; generic pair (0x1402ad2b0): two
   zeroed qwords. source temp (0x1405767b0/0x140576910): 7 manual shallow
   blocks +0x00..+0x150 step 0x30, EH shallows[4] @+0x150, contours[10]
   @+0x210 (CORRECTS 16:40 "10 str16 pairs" -- 11 shallow blocks total).
   overlap sink (0x1408e2570): out ptr ring param_2 prepend slot
   (head-1+count)%cap DIV-mod; heap (0x1408b9690/9460): key floats
   node+0x18 (g) / +0x1c (h), DIV-mod compares + RAW swaps, head==0
   invariant at sole caller (gather stack ring). pool destroy
   (0x1408f0170): count@+0xc decremented per set bitmap bit.
   collision-debug (0x1401d7cd0): param_1 {ctx@0, +0x10/+0x18 handles,
   radius float@+0x24}; wrapper param_1[3] {body ring {array@+0x18,
   count@+0xc} via +0x20, constraint count@+0x274 via +0x20}; body
   {pos doubles@+0x70/78/80, flags@+0x1a0, shapeType@+0x1b0,
   shape@+0x188, +0x1f0}. */

/* 2026-12-09 16:53 UTC: collision-debug gates + world ring touched fields only (no new pw_b_ struct):
   sim gate (0x1407b01a0 @0x1407b10bd): mask dword sim+0x1b04 (bits 0x80/0x2000),
   pre-gates sim+0x3b48 byte / sim+0x3b4c int / sim+0x3b50 int; radius float ctx+0x24
   =500.0f from [0x140bb4cb8]; mode byte param_3 = (mask&0x2000)!=0. mission gate
   (0x140821660 @0x14082433c): byte editor+0xb92ab, mode=1 constant. debug ctx stack obj:
   {vftable@0 (btIDebugDraw 0x140b5b990 then mm_physics_debug_renderer 0x140b75d70),
   app@+8, camera@+0x10, wrapper@+0x18, flag@+0x20, radius@+0x24}. world graph ring
   (traversal @0x1406c8189 / thunk 0x140735c90 / build 0x14057bae0): header at world+0x64b8
   {array@+0x64b8, cap@+0x64c0, head@+0x64c4, count@+0x64c8 implied}, entry stride 0x270,
   entry+0x40 rings, entry+0x10 rings; cap pow2 unproven (grow writer not located). */

/* 2026-12-09 16:57 UTC (worker B): world+0x64b8 ring header census + traversal
   predicate touched fields only (no new pw_b_ struct): CORRECTS the 16:53
   "cap pow2 unproven (grow writer not located)" -- extended census shows NO
   grow writer exists at all: zero stores to +0x64b8/+0x64c4 anywhere in .text,
   every +0x64c0 hit (46) is a DIV/load read, zero ring_realloc_capacity sites
   (3060 censused) touch the header. So the ring is a fixed 2-entry table
   (every consumer loops idx<2: 0x1405e80d0 @0x1405e81bd, 0x1405f1c10
   @0x1405f1c8f; single-entry in 0x1405f2e80/0x140578f80) populated at world
   build over a pre-existing array via computed pointers (world hop
   [op+0x10]+0x64b8 @0x1407314c8/da, @0x140732230/242; header {array@0,
   cap@8, head@0xc in header coords} = {+0x64b8,+0x64c0,+0x64c4} in world
   coords). Masking (&(cap-1)) remains unjustified (no pow2 proof possible --
   there is no grow to prove non-pow2 either; cap is a fixed construction
   value). Traversal predicate (0x140575990): first dword of the copied
   ptr-ring element ==1 gates the per-entry body @0x1406c8212/19. */

/* 2026-12-09 17:00 UTC (worker B): world-graph consumer neighbors + rings A/B mask
   precondition closure. Touched fields only (no new pw_b_ struct):
   world object param_1 of the four consumers (0x1405e80d0 teardown,
   0x1405e8ad0 addon instantiate, 0x1405f1c10 debug overlay, 0x1405f2e80 tile height):
   ring header @+0x64b8 {array@+0x64b8, cap@+0x64c0, head@+0x64c4} stride 0x270
   (fixed 2-entry table, no grow writer -- 16:57); embedded physics wrapper @+0x64d0
   (world_teardown_clear FUN_140546180 arg3, scene_init chain); holder rings
   @+0x62a8 (free+zero), @+0x6378, @+0xbd8, @+0xbb3a0 {array, cap+0xbb3a8,
   head+0xbb3ac, count+0xbb3b0} stride 0x110, @+0x4cb0 {array, cap+0x4cb8,
   head+0x4cbc, count+0x4cc0} ptr ring, @+0x49a0/+0x49b8/+0x49d0/+0x49e8 header
   rings (free+zero on teardown), audio chain @+0xbb3b8, deferred holders
   @+0x6490/+0x5f80/+0xbb420/+0xbb430/+0xbb440 (2 qwords each, queued via
   FUN_1408f4750 then zeroed), addon holder temp @world+0x218 (build holder
   from path, name str16 @+0x218/+0x220), id ring @+0x248 {array, cap+0x250,
   head+0x254, count@+600}, world flags *(world+0x228), *(world+0x220),
   debug ring @+0x6380 {array,cap+0x6388,head+0x638c,count+0x6390} and
   @+0x6398 {array,cap+0x63a0,head+0x63a4,count+0x63a8} (dist<1000000.0 gate),
   @+0xbb5a8 {array,cap+0xbb5b0,head+0xbb5b4,count+0xbb5b8}, @+0x610/[0x620]
   0x28-stride entries, addon ring @+0xbb670 region (traversal build side).
   Rings A/B (tick state, see pw_b_vehicle_body_tick_state_touched): cap writes
   are ctor-zero (XOR R14D @0x14049aa82; stores @0x14049ab17-25 tick+0x110..0x120
   and LEA-fed zero stores @0x14049ae19/33) or grower max(2cap,0x20) at the
   three populate sites -- pow2-or-min-0x20 final. */

/* 2026-12-09 17:06 UTC (worker B): sim debug mask + overlay head touched fields
   only (no new pw_b_ struct): sim = c_game_state_simulation. Mask word
   *(uint32_t*)(sim+0x1b04) is the *flags argument of world_debug_overlay_pass
   @0x1405f1c10 (stack arg [RSP+0x20]=LEA [R14+0x1b04] @0x1407b10a9; RBX reused
   as mask ptr for the collision-draw TESTs @0x1407b10bd-cb) AND the *param_6
   argument of world_subobject_debug_draw @0x140568fa0 (bit 0x40 gates its loop
   family; bit 0x100 gates the FUN_1402aad10 head; bit 0x800 gates the
   world_graph_debug_draw_entry @0x14057a150 4x0x168 outline loop). Overlay
   pre-gates: sim+0x3b48 byte, sim+0x3b4c int==-1, sim+0x3b50 uint (resource
   counts; JBE skip). Ring01 head: world ring @+0x64b8 (fixed 2-entry);
   per-entry ptr ring @entry+0x58 {array@0x58, cap@0x60, head@0x64,
   count@0x68}, elem[3]/[4] tile ints *1000.0 window +-500.0 vs camera
   doubles param_3+0x68 (x), param_3+0x78 (z); elem+0x20 ptr -> subobj.
   Tick output ring (vehicle_body_water_terrain_tick @0x14048d5b0): stack
   header RDI {array@0, cap@8, head@0xc, count@0x10}, 0x30 entries, grow via
   ring30_realloc_capacity @0x1408e5280 caller-supplied cap (this site
   pow2-proven: max(2cap,0x20); binary-wide ring30 NOT pow2-forced). */

/* 2026-12-09 17:10 UTC (worker B): debug-render pass + water-contact touched
   fields only (no new pw_b_ struct): c_world_editor_render_pass (0x14088a4f0)
   self: subobject ptr @+0xb53f8 (the world_subobject_debug_draw receiver),
   self-highlight ptr @+0xb6e80, tile ctx @+0xb6e88, flags bytes
   @+0xb7e79 (color 0xffffffff vs 0xfffffeff select), @+0xb7e7b/@+0xb7e7c
   (depth/gated draws), @+0xb7e7d/@+0xb7e7e (sphere gate), doubles
   @+0xb7e88/90/98 (sphere center), float @+0xb5670/74 (box gate+size);
   ctx param_2: viewport dims @+0x8f0/+0x8f4, fov/int @+0x900 (vcall arg).
   Its flags arg to 0x140568fa0 is a STACK dword (all-bits-on), NOT sim+0x1b04.
   Water contact: apply_all_58 (0x14048fa90) slots 0..57: weight floats
   @a2+0x98+idx*4 (>1e-5 gate), position floats @a2+0x188+idx*12,
   matrix @a3 (3x4). Contact force (0x14048fd50) self param_1 (tick state):
   float @+0x12/+0x13 (damping/denominator), floats @+0x84/88/8c (body
   origin), @+0x94 (drag coeff), ring headers @param_1[0x14]=this+0xa0,
   @param_1[0x15]=this+0xa8, @param_1[0x16]=this+0xb0 (0x38 entries, grow
   via ring38_realloc_capacity @0x1408e2470 caller-cap verbatim),
   @*param_1=this+0 (0x30 entries, grow via ring30_realloc_capacity
   @0x1408e5280); all four grow sites here pass max(2cap,0x20) (pow2 by
   caller idiom; neither helper forces pow2). Entry 0x38 out-params:
   pos doubles @+0/+8/+0x10, slots @+0x18.. (float mid pairs reused),
   vec floats @+0x20/+0x24/+0x28, +0x2c. Entry 0x30 (this+0 ring):
   pos @+0/+8/+0x10, force doubles @+0x18/+0x20/+0x28. Overlay markers
   (0x140557310): receiver world+0x10, ptr ring header at world+0x30
   {array, cap@+0x38, head@+0x2c, count@+0x30 (param coords +0x20/+0x28/
   +0x2c/+0x30)}; elem: matrix 3x4 @+0xe8..+0x114, origin doubles
   @+0x70/78/80 (distance test), tag ptr @+0xe0 (null->red, *(+0x10)==5
   ->green, else cyan); flags word = sim+0x1b04 (bit 0x1000 gates body). */

/* 2026-12-09 17:14 UTC (worker B): water-octree admission + air sibling touched
   fields only (no new pw_b_ struct): vehicle_water_octree_admission
   (0x140946910) params: ctx (unused in body beyond recursion passthrough),
   self = tick state (vehicle_body_water_terrain_tick receiver), node = octree
   node ptr {children[8] @+0x0 step 8, center doubles @+0x78/+0x80/+0x88
   (local), half-size float @+0x90, weights floats @+0x98+idx*4 (58),
   positions floats @+0x188+idx*12 (58)}, water = surface object {byte @+0x18
   (flat mode), floats @+0x1c/+0x20/+0x24 (flow vec, flat mode), float @+0x28
   (upper bound - 100.0 margin in fast path), float @+0x2c (lower bound),
   float @+0x28..0x2c water params, tile extents @+0x10/+0x14/+0x18?? -- see
   water_surface_plane_query: origin floats @+0/+4, tile w/h ints @+8/+0xc,
   cell size floats @+0x10/+0x14, tile stride 0x88 base ptr @+0x48}, m4 = 3x4
   double matrix (rows at [0..2]/[4..6]/[8..10], translation [0xc/d/e]),
   depth uint (halved per level), lo/hi/hi2 float interval args (lo is
   ALSO the out_level written by the query -- in/out). Air gate byte:
   *(self+0x9c)!=0 in vehicle_body_air_contact_apply_all_58. Air force
   (0x140490b50) self fields: +0x3c/+0x6c floats, +0x7c/+0x80 floats,
   +0x94 float, +0x64 (100 decimal in pseudo = 0x64) threshold float,
   matrices param_1[1]/param_1[2], camera ptr param_1[3]+0x68 doubles.
   NOT verified: node byte at +0x9c is on SELF (tick state), confirmed in
   air apply head; water byte +0x18 confirmed in query head. */

/* 2026-12-09 17:10 UTC (worker B, second session this cycle): fd50 ring-1
   floor + air-tail touched fields only (no new pw_b_ struct; extends the
   17:10/17:14 blocks above): vehicle_body_water_contact_force ring1
   (@self+0xa0, 0x38 entries): floor register R9D=0x20 literal @0x14048ff4a
   (only R9D write in the head; rings 2/3 use R15D=0x20 @0x140490399/
   @0x1404905c3, ring4 compares imm 0x20 @0x140490820). Air force
   (0x140490b50) tail: self=this+0 ring (*self = 0x30 entries, same header
   as fd50 push4: array@+0, cap@+8, head@+0xc, count@+0x10): floor in EAX
   immediate 0x20 @0x140490fe1, grow ring30 @0x140490fee, push DIV R8D
   @0x14049100d, entry stride 3<<4=0x30, writes doubles at +0x18/+0x20/
   +0x28 (matches fd50 0x30 entry layout). Both sites: cap==0 reaches grow
   first (count==cap==0), DIV never sees cap 0. */

/* 2026-12-09 17:19 UTC (worker B): deferred-teardown drain + centroid walk
   touched fields only (no new pw_b_ struct): world_deferred_teardown_drain
   (0x1406bccd0) param_1 = world object: 11 single-ptr owner slots (ptr +
   companion qword each) at byte +0x00/+0x08, +0x10/+0x18, +0x20/+0x28,
   +0x30/+0x38, +0x40/+0x48, +0x50/+0x58, qword idx 0x1c31/0x1c32 (+0xe188),
   0x1c33/0x1c34 (+0xe198), 0x1c3d/0x1c3e (+0xe1e8), 0x1dd3/0x1dd4 (+0xee98),
   0x1dd5/0x1dd6 (+0xeea8) -- each queued as a 0x10 deferred
   event_destroy_object {vftable, payload-ptr} via FUN_1408f4750 (95 B).
   Field-hash teardown FUN_1402104f0 (queue, field): hash header at
   queue+0x18 {array@+0x18, cap@+0x20, start@+0x24, count@+0x28}; per-field
   single-ptr queue FUN_1408f75c0 (95 B) and stride-0x48 table drain
   FUN_140299a70 (174 B: entries @+0x68 count @+0x70). Global 0x168-stride
   template table DAT_140cff578 (105 entries, TLS-init FUN_1404fb7b0)
   drained at +0xc0 offset for 0x69 entries.
   Centroid walk (0x140946590) param_2 accumulator: doubles {x@+0, y@+8,
   z@+0x10} + float weight @+0x18; tick stack accum at [RBP+0x10];
   water obj = tick+0x7c0; node root+8; m4 stack copy [RBP+0x130].
   Node layout (shared with admission): children[8] @+0, center doubles
   @+0x78/+0x80/+0x88, half float @+0x90, ??? @+0x98 weights (58 floats,
   fa90/air consumers), positions @+0x188 (58*3 floats). Centroid walk
   reads only center/half +qword 0x13 (weight float @node+0x98 float-view
   of qword idx 0x13) -- do not confuse with fa90 weight array base. */

/* 2026-12-09 17:31 session (worker B): sim-core camera trio touched fields only (no new pw_b_ struct).
   camera object (this+0xce8 in sim): timer last-time @+0x308 (qpc ns), delta float @+0x310,
   key bytes pan/yaw @+0x314..+0x317, speed-scale flag @+0x1a7 + value @+0x200,
   integrate accumulators @+0x2a0/+0x2a4, matrix inputs @+0x330..+0x3a0 (doubles),
   status sub-obj ptr @+0x1b0 (vcall+8 gate), mode floats @+0x1ac/+0x1c0/+0x1c4/+0x1d4.
   marker entry (param_1 of 0x14069ef90): src doubles @+0x88/+0x90/+0x98, prev @+0xa0/+0xa8/+0xb0,
   byte+0x1c visible via *(param_1+0x68)+0x1c, outputs @+0x8/+0xc, angle @+0xcc.
   crosshair-layout owner (param_1 of 0x140712710): stored pair @+0x10/+0x14, fallback ptr @+0x20,
   live bytes @+0x48/+0x49, gadget ptrs @+0x148/+0x150/+0x158/+0x160/+0x168/+0x170/+0x178/+0x180,
   table header via *(param_1+0xf8): array @+0x60, cap @+0x68, head @+0x6c (DIV-mod, cap pow2 unproven). */

/* 2026-12-09 17:33 UTC (worker B): octree 58-slot builder + map-pass touched
   fields only (no new pw_b_ struct): node (octree elem, 0x128-class):
   weights float[58] @+0x98 (slot*4), positions float3[58] @+0x180
   (slot*12: x@+0x180 y@+0x184 z@+0x188); builders write ONE slot per call
   (vehicle_body_slot_weights_build @0x140486db0 / _alt @0x140488260 /
   _helper @0x1404914c0): weight = FUN_1402f18d0(slot_id) return (xmm9),
   pos = int3 scaled by -size + FUN_1402f2970 offset elem+0x20/24/28;
   accumulator [body+0x798] (total weight) incremented per write;
   vehicle_body_octree_slot_register (body+0x648 ring: array@+0x648,
   cap@+0x650, head@+0x654, count@+0x658; 0x18 entries {cell, packed
   slot/param4, param4}) gated on octree_cell_lookup(body+0x6a8, pos3)
   bit (1<<(slot&0x3f)). Ctor-zero (FUN_14049aa70) memsets +0x168..0x250
   (0xe8=232 B = 58 floats) and zeroes 58 vec3s @+0x250 via FUN_140175500
   x58 -- so builder arrays start zeroed; tick-state ctor is NOT the writer
   of nonzero values. map_obj (camera_map_update_pass @0x1406a7a50):
   mode byte +0x4f8 (0=LOD-event branch, !=0=project branch), live-flag
   targets via *(+0xb38/+0xb40/+0xb48)+0x1c, pending ring header
   @+0xfe0 {array, cap@+0xfe8, head@+0xfec, count@+0xff0}, marker entry
   ptr @+0x90, camera sync subobj +0xba0, lerp float +0x378 (rate +0x38c),
   tile idx @+0x1010, hover vec @+0x1004/+0x1008, hover-live byte +0x100c.
   align note: builder loop is CALLER-side (grow_and_populate iterates);
   per-call cost O(1) + 2 octree find-or-create lookups (FUN_1408e9030 /
   FUN_1408e8e50) -- load-time only, not per-tick. */

/* 2026-12-09 17:38 UTC (worker B): map pending prompt + ringA blend touched
   fields only (no new pw_b_ struct): map_obj (camera_map_update_pass
   0x1406a7a50 / map_pending_code_prompt_dispatch 0x1406b0d50 receiver R15):
   mode/layer code int @+0xb30 (0..5 seen; fdoor push codes 1/28/29/30/31/3
   via 0x1406b04e0), display ptr @+0xb20 (-> map_display_mode_set receiver:
   legend int @+0x50, mode int @+0x28c, sub-objs @+0x58/+0x240/+0x248/
   +0x250/+0x260/+0x268/+0x270/+600, blend channels stride-0x30 @+0xe0..
   +0x200 {target@+0, cur@+0x4, prev@+0x10, delta@+0x14, snap@+0x08});
   show-ring owner ptr @+0x88 {array@+0x98,cap@+0xa0,head@+0xa4,count@+0xa8,
   entries ptrs, live byte @elem+0x1c, dirty byte @+0xdc, floats @+0xc0/
   +0xc8/+0xd0 zeroed on prelude, dir bytes @+0xdd/+0xde sign floats
   @+0x8/+0x10/+0x14}; pending int ring @+0xfe0 {array@+0xfe0, cap@+0xfe8,
   head@+0xfec, count@+0xff0} (4-byte codes, drained+freed per pass);
   camera target doubles @+0xae8/+0xaf0/+0xaf8 (mode store 20.0@+0xaf0 or
   100000.0bits 0x40f388...) + mirrored @*(map+0x90)+0x88/0x90/0x98;
   hover-select ptr @+0x510 ring {array@+0x510,cap@+0x518,head@+0x51c,
   count@+0x520} (dword code 0xb head read), lerp rate float @+0x38c
   (0.2f/1.0f), zoom clamp float @+0x37c [100,100000], island/special
   targets @(map+0x4c8/0x4d8) vs @(map+0x4e0/0x4f0) (mode==5 selects latter),
   live flag byte @+0x5d4, camera mgr ptr @+0x5d8 (vcall+8 target),
   sound queue owner = arg5 R12 ([RBP+0x7f]), net queue = arg3+0x5c0.
   ringA elem (0x140492810, 0x128 B): ints @+0xc/+0x10/+0x14 (tick reads,
   scaled by XMM12), floats @+0x18/+0x1c/+0x20 (tick reads), write floats
   @+0x24/+0x28 (tick stores transform results), selector sub-obj @+0x30
   {13 floats @+0x3c..+0x6c abs, gate float @elem+0x70 (=sub+0x40)},
   float @+0x38 (tick reads /const), head floats @+0x88..+0xc8 zeroed,
   embedded ring header @+0xc8 {array,cap,head,dword@+0xd8} zero,
   ptrs @+0xe0/+0xe8 zero, dword @+0xf0 zero;
   blend sub-obj @+0xf8 (c_math_blend_value<float>, 0x30 B):
   vfptr 0x140b9fbd8, dword @+0x100 (blend+0x08)=0, floats @+0x108
   (blend+0x10)=20.0f, @+0x10c qword (blend+0x14)=20.0f-bits,
   @+0x114 (blend+0x1c)=16.0f, @+0x118 qword (blend+0x20)=20.0f-bits
   (slot1 test reads blend+0x24 = elem+0x11c high dword),
   @+0x120 (blend+0x28)=1.7f, byte @+0x124 (blend+0x2c)=2. */

/* 2026-12-09 17:42 UTC (worker B): map input chain + ring-B inline elem
   touched fields only (no new pw_b_ struct): map_obj (camera_map_update_pass
   0x1406a7a50 receiver) key/mouse handlers:
   map_input_mode_branch_apply (0x1406af760): mode-source int @+0x18
   (1/3/5 arms), live byte @+0xb0, copied vec3 src @+0x20/28/30 -> dst
   @+0xb8/c0/c8, scalar @+0x64 -> +0xd0 (code-5 arm), click-drag bytes
   @+0x61 (held) / @+0x60 (locked); mode_set calls: mode 2 (arm1, gated
   singleton+0x51 && disp-mode==0), mode 1 (arm3).
   map_input_click_place_apply (0x1406af960): gated disp-mode==0; string
   ids 0x1b4/0x77a, colors 0xffe6e6e6/0xff0037ff; mode_set mode 4.
   obj_b30_state_push (0x1406b04e0, F name concurred): mode int @+0xb30
   (0..5 -> pending codes {1,0x1c,0x1d,0x1e,0x1f,3} via table @0x1406b0720;
   >5 no-op), display ptr @+0xb20 (mode 8 -> mode_set 0 reset), pending
   ring @+0xfe0 {array@+0xfe0,cap@+0xfe8,head@+0xfec,count@+0xff0} grow
   via 0x1408e7fa0 max(2cap,0x20).
   map_input_mouse_move_apply (0x1406afa70): map-mode byte @+0x4f8 gate,
   hover-live byte @+0x5d4, select id int @+0x508 (-1 = none -> hover flag),
   camera mgr ptr @+0x5d8 (vcall+8), keyboard-capture subobj @+0xb50,
   axis byte @+0xb34 (0 here, 1 in key dispatch).
   map_input_key_dispatch (0x1406b0080): same map_obj; b30 cycle Mod is
   6 minus (singleton+0x31!=0) (6 or 5); keymap bind pairs resolved via
   FUN_14021abb0 slots @+0xf0/148/1a0/1f8/250 (+0xe8/140/198/1f0/248);
   handled-return 1.
   ring-B elem (0xb8 B, INLINE init in grow_and_populate @0x14048ab51 --
   NO ctor function; contrast ring-A 0x140492810 ctor): qwords @+0x00..
   +0x58 zero, qwords @+0x60/+0x68 zero (with vec3-ring header embedded
   @+0x18: {array@+0x18,cap@+0x20,head@+0x28,count@+0x2c} within the zero
   span), 4 vec3s @+0x70..+0xa0 zeroed via FUN_140175500 loop (stride
   0x0c, count 4), qwords @+0xa0/+0xa8 zero, dword @+0xb0 zero, byte
   @+0xb4 zero; allocated once per populate call, appended to ptr-ring
   @body+0x830 (grow 0x1408e2260), backlink ptr @elem+0x48 -> node
   ([rbp+0x168]) with node refcount @node+0x2c inc on link. */

/* 2026-12-09 17:45 UTC (worker B): remaining mode-set callers + ring-B
   tick surface touched fields only (no new pw_b_ struct):
   game_reset_teardown_alternate_apply (0x140851860, F/D name concurred,
   checkpoint-B annotate ev_830954bf...): game obj fields (param_1):
   editor ptrs @+0xce178 (bytes @+0xe0c..0xe1a zeroed) / @+0xce188
   (bytes @+0xb92a0..a9 zeroed), detach ptrs @+0xcde78 (vcall+0x70,
   rdx=game+0xcdcf0, byte[obj+0x1e]=0, null store) / @+0xcde80
   (vcall+0x80, rdx=game+0xcdcf0, r8=game+0xce130, same zero+null),
   sim ptr @+0xce190 (bytes: +0x3010 mode_set gate -> 0x1406aeed0(sim+0x2b18)
   + mode_set(*(sim+0x3638)); +0x3c70 photo/kbd gate; +0x3c30 clear;
   ticketed sync @+0x1a58 zeroing struct @+0x1a10..+0x1a48 with dword
   @+0x1a51=0x101ff01; cleanup ptrs @+0x590/@+0x598 slot0x450 + null),
   state ptr @+0xce150 (dword @+0x58 sub-state compare),
   queue @+0xce6b8 (0x10 events via 0x140236ed0: photo-mode vt /
   paused vt, payload byte @ev+8), session param_3 (+0x233 gate;
   fields +8=2, +0x4ea8=2, byte+0x4eac=1 on the session-leg).
   c_event_logic_to_game_executor (0x1407b6060, F name SYMBOLS-only,
   checkpoint-B left FUN_ -- conflict with G/J recorded): 67-case
   switch on event vtable slot1 code (table 0x1407b9208); sim fields
   used at the 2 mode_set cases: bytes @sim+0x3c74/+0x3c70 (outer
   gate), byte @sim+0x3010 + disp-mode @*(sim+0x3638)+0x28c (inner
   gate), map obj @sim+0x2b18 (0x1406aeed0).
   vehicle_body_water_terrain_tick ring-B surface (tick obj RSI;
   elem = ptr-ring @body+0x830 entries, 0xb8 B): ptr-ring header
   {array@+0x830, cap@+0x838, head@+0x83c, count@+0x840} (count guard
   @e129, index [RSP+0x58], back-edge @f83a); head triple DIVs
   @e14f/e172/e195 write int0 -> {float accum A @elem+0xa0,
   float accum B @elem+0xa4} then fetch elem; gate byte
   [gateobj+0x7a] (gateobj = [elem+0x58], read with R15=elem @e1a6 --
   a ptr field DISTINCT from the builder's elem+0x48 node backlink;
   its writer was NOT located this session (builder zero span
   +0x00..+0x58 may or may not cover it) -- do not conflate); elem vec3 floats
   12x @+0x70..+0x9c (through matrix RSI+0x988..0x9f8); nodeA ptr
   @elem+0x48, nodeB ptr @elem+0x50 (selector receivers = node+0x30,
   gate float @node+0x70 = subobj+0x40, divisor @node+0x38 = subobj+8,
   floats @node+0x3c..+0x6c via af0/b70/ed970; R15/R14 swap to chained
   successor nodes ([rax+0x48]/[rax+0x50] via [gateobj+0x70]->[+0x10]
   chain @e69e-e6e2) on the taken branch, so selector receivers are
   node+0x30 of nodeB-or-successor, not statically one fixed node); node fields:
   refcount int @+0x2c (clamp>=1), ints @+0x54/@+0x58 (sum, scaled
   to out+0x2c), int3 @+0x30/34/38 (via [RBX+0x58] chain @ebea),
   bytes @+0x79/@+0x7a gates, lerp pair @+0x24/@+0x28; embedded
   vec3 ring @elem+0x18 {array@+0x18,cap@+0x20,head@+0x24,count@+0x28}
   (DIV @eca2 cap @+0x20 -- grow writer UNCENSUSED, exclude from any
   mask patch); accum RMWs @elem+0xa0/@elem+0xa4 (@f0d0/@f117 adds,
   @f419 final add); tail output entry (0x40 stride) fields
   @+0x0 sum / +0x8,+0x10,+0x18 doubles / +0x20/24/28 floats /
   +0x2c scaled int sum / +0x30 nodeA / +0x38 nodeB.
   Output rings: @tick+0xab8 0x30-entries (pushes @d932 centroid +
   @e0d7 ring-A -- site-mask-safe, proved 17:03 + this session);
   @[R12+0x360] 0x40-entries (R12=[RBP-0x20], push @f25f, grow
   0x1408e3b40 max(2cap,0x20) @f23b -- site-mask-safe);
   embedded vec3 ring above EXCLUDED. */

/* 2026-12-09 18:0x UTC (worker B): embedded vec3-ring + gateobj writer
   resolution (touched fields only, no new pw_b_ struct):
   ring-B elem (0xb8 B, inline-init in grow_and_populate @0x14048ab58):
   +0x18 embedded vec3 ring {array@+0x18, cap@+0x20, head@+0x24,
   count@+0x28} -- CORRECTED head offset: tick read @0x14048ec9d loads
   head from [rbx+0x24] and count gate reads [elem+0x28] @ebe2 (17:45
   block above said head@+0x28/count@+0x2c from the qword-zero view --
   the dword view is head@+0x24/count@+0x28). Grow census this session:
   ZERO stores to [reg+0x24], ZERO count bumps to [reg+0x2c] other than
   node-refcount incs @0x14048aa2b/@0x14048ac49 on the +0x48 backlink
   target's +0x2c -- the embedded ring is never pushed to by the
   builder; tick DIV @eca2 over cap @elem+0x20 stays UNMASKED forever
   (no pow2 grow to prove; count structurally builder-only).
   +0x58 gateobj ptr: zeroed @0x14048ab9f, LINKED @0x14048ad47
   (`mov [rdi+0x58],rcx`, rdi=elem, rcx=r13 linked node) with reciprocal
   `mov [rcx+0x10],rdi` @0x14048ad4b; builder then reads gateobj ints
   @+0x3c/0x40/0x44/0x4c/0x50. DISTINCT from elem+0x48 node backlink
   (@0x14048ac40) and from elem+0x50 nodeB ptr. Tick gate reads
   byte [gateobj+0x7a] @0x14048e1aa. Writer = builder link block,
   load-time only; no per-tick writer (binary-wide +0x58 non-stack
   stores: 22 total, in-area only ad47 nonzero).
   Traversal gates: flag_bit_test @0x14017b2b0 (bit test on uint32 flag
   word); tile_entry_world_pos_from_ints @0x140572360 (entry int-pair
   @+0xc/+0x10 *1000.0 + double @+0x18 -> out[3] doubles). */

/* 2026-12-09 17:50 UTC (worker B): traversal deeper-body + 0x67 render-ring
   push family touched fields only (no new pw_b_ struct):
   scene_render_traversal (0x1406be1b0) deeper body @0x1406c82c7 onward:
   composed matrices [rbp+0x1ef0/1f08/1f20/2b90] feed iterated child walks:
   ring @r15+0x10 (walk1: alpha pick [elem+0x218]?[r14+0xc0]:[elem+0x21c],
   gate [elem+0x210] ptr via 0x1408ba730) -> batch_dispatch @0x1406d0460;
   ring @r15+0x70 (walk2: gate byte [elem+0x228], floats _+0x224/bytes
   +0x229, matrix @elem+0x218 via 0x140175b50, vcall slot 0x130, matrix
   @elem+0x200) -> 0x140675a50 @+0x200 (ui_draw_batch_append_quad, H/I);
   ring @r15+0x88 (walk3: gate byte [elem+0x214], vec3 @elem+0x230,
   AABB via aabb_expand_from_pos_extent @0x1406d10f0 with extent floats
   @elem+0x20c/210 + doubles @elem+0x470/478, vcall [[elem+0x228]]).
   Child entry (0x48 stride, in batch_dispatch/count): ptr @+0x0,
   type short @+0x40 (0..3 dispatch), elem obj ptr @+0x0 (per-entry).
   Render-ring push family (ctx = 0x988 render context; headers are
   {array, cap@+8, head@+0xc, count@+0x10} relative to header base):
   e8 ring A @ctx+0x1b0 (render_ring_e8_push_element 0x140672270,
   stride 0xe8, grow 0x1408e4d00 verbatim-cap);
   c8 ring @ctx+0x318 (render_ring_c8_push_element 0x140673080, stride
   0xc8, grow 0x1408e45a0);
   c8 ring B @ctx+0x360 (render_ring_c8_push_element_b 0x140673920,
   stride 0xc8, header LEA [rcx+0x360] @0x140673956, grow idiom
   max(2cap,0x20) @0x140673975-83 -- MASK-SAFE at this site);
   e8 ring typed @ctx+0x258 (render_ring_e8_push_element_typed
   0x1406745e0, stride 0xe8, dist2 @entry+0xd8);
   quad ring @ctx+0x450 (render_quad85_push_element 0x1406755a0,
   stride 0x80, grow 0x1408e58d0, count @+0x460);
   ui quad ring @ctx+0x558 (0x140675a50, stride 0x3c, grow 0x1408e3f60).
   Grow helpers 0x1408e4d00 (0xe8) / 0x1408e45a0 (0xc8): take new_cap
   verbatim (no pow2 internal) -- masking requires per-site max(2cap,0x20)
   proof; only 0x140673920 site proven this session.
   vec3d_copy24 @0x140670fe0: 3-qword copy src->dst.
   aabb_expand_from_pos_extent @0x1406d10f0: out[3] = pos +/- scale*extent
   expanded by 2*halfsize*scale (min/max clamped to center). */

/* 2026-12-09 17:54 UTC (worker B): push-family mask closure + sim-core
   depth-1 unclassified callees touched fields only (no new pw_b_ struct):
   Grow idioms window-proven this session (REA assembly): e8 push A
   @ctx+0x1b0 (0x140672270): LEA EDX,[R10+R10] @6722c5 / MOV EAX,0x20
   @6722c9 / CMP+CMOVC @6722ce-d3 / CALL 0x1408e4d00 @6722d6 / DIV R10D
   @6722f0; e8 typed @ctx+0x258 (0x1406745e0): @674635-46, DIV @674660;
   c8 @ctx+0x318 (0x140673080): @6730d5-e6, DIV @673100; quad @ctx+0x450
   (0x1406755a0): LEA EDX,[R8+R8] @6755d0 / MOV EAX,0x20 @6755d4 /
   CMP+CMOVB @6755d9-de / CALL 0x1408e58d0 @6755e1 / DIV R8D @6755fb.
   All four caps are 0-or-pow2>=0x20 by induction (ctx-zero headers +
   max(2cap,0x20) grows, count==cap grow-first) -- the whole push family
   is mask-safe per-site (joins 0x140673920 @ctx+0x360 proven 17:50).
   Sim-core callees classified (simulation_render_submit_core @0x1407b01a0,
   51 resolved callees complete ev_ce06230c...): vec3_color_init_001
   @0x140185d80 (vec3 = {0,1.0f,0}); blend_clamp_snap_value @0x14024ea40
   (lo@+0x68/hi@+0x6c/step@+0x70/factor@+0x74 clamp-snap); sim_terrain_
   upload_a/b @0x1402e6850/@0x1402e6a40 (sole caller sim core; bind 0x8892
   + DIV-mod buffer-data + unbind loop, gated param_2[2]!=0 heads);
   camera_struct_copy_270 @0x1402e6e70 (0x278 block copy, 8 callers);
   sim_debug_axis_draw_calls @0x1402fb3c0 + sim_timing_overlay_build
   @0x14066cbb0 (SYMBOLS-only; sites/gates in sim core not window-read);
   resource_buffer_vertex_create @0x1409008b0 (0x40 alloc +
   mm_resource_buffer_vertex_type<mm_vf_pos_clr> vtable + push
   @param_1+0x120); timestamp_ring_mark_phase @0x1401ac940 (QPC phase
   stamp into 0x98-stride timing ring; D stamp family).
   render_simulation_subpass_wrapper @0x1407b5fd0 confirmed: blend-state
   setup then render_simulation_subpass(+0x2b18,...). */

/* 2026-12-09 17:57 UTC (worker B): sim-core call-site windows + subpass
   DIV census touched fields only (no new pw_b_ struct):
   sim_debug_axis_draw_calls gate: byte [sim+0x3c42]==0 @0x1407b1019
   (JNE skip @0x1407b1021); r14 = c_game_state_simulation (MOV R14,RCX
   @0x1407b0226), rsi/param = render ctx (param_2), r15 = param_4.
   sim_timing_overlay_build reach: COMPUTED_CALL @0x1407b055c
   (CALL [rax+8] on fresh 0x98 element, vtable assigned in-window
   @0x1407b04f3 via LEA RAX,[rip+0x34d85d]; pushed to ring @rsi+0x30
   with max(2cap,0x20) grow @0x1407b0518-2a + DIV r8d @0x1407b0544).
   render_simulation_subpass @0x1406aa040 (17403 B, 396 blocks):
   47 DIV sites; sampled [r12+8] index DIVs @0x1406aa540/640/67a use
   (head+idx)%cap with stride imul 0x5e0; stack rings zeroed per entry
   ([rbp]=[rbp+8]=0, [rbp+0x10]=0) then 0x1408e2ca0 growers -- caps
   are stack-fresh, NOT the ctx-ring pow2 discipline; no mask claim. */

/* 2026-12-09 18:00 UTC (worker B): c_ui_debug_graphics_profiler element + sim byte.
   Element object (0x78 alloc @0x1407b0478 in simulation_render_submit_core):
   final vtable 0x140afdd50 (COL 0x140be7698 -> TD .?AUc_ui_debug_graphics_profiler@@):
   slot0 0x14066d4d0, slot1(+8) 0x14066cbb0 sim_timing_overlay_build,
   slot2 0x1401df7a0, slot3 0x14066d120, slot4 0x1401df950, slot5 0x1401dfb20,
   slot6 0x1401dfd90, slot7 0x1401dfe60, slot8 0x1401dff30, slot9 0x1400cee90.
   Intermediate vtables installed during construction (overwritten):
   0x140b93570 (mm_ui_element base: slot0 0x1401df6d0, stubs 0x14008fce0),
   0x140babb70 (mm_ui_element_composite: slot0 0x1401e04f0, slot2 0x1401df7a0).
   Stored at sim+0x2318 (@0x1407b0563); lazy gate CMP [sim+0x2318],0 @0x1407b0457.
   sim+0x3c42 byte (inside dword @sim+0x3c40 = 0x00010100 at ctor @0x1407a2d24,
   so byte = 0x01): read at @0x1407b0426 (MOVZX -> camera orbit arg) and
   @0x1407b1019 (CMP 0 gates sim_debug_axis_draw_calls). Defaults 1 (suppressed). */

/* 2026-12-09 18:03 UTC (worker B): profiler slots + fa90 slot normal + heightfield census.
   c_ui_debug_graphics_profiler vtable @0x140afdd50 slots (18:00 walk):
   slot0 0x14066d4d0 dtor, slot1 0x14066cbb0 build (once),
   slot2 0x1401df7a0 = mm_ui_element_composite::slot2_detach_children (generic,
     child ring @+0x30 {array@+0x30, cap@+0x38, head@+0x3c, count@+0x40}),
   slot3 0x14066d120 text_rebuild override (pulse; sums [this+0x50] ring +0x18
     qwords -> ms, calls graphics_profiler_bar_set_time per bar on [this+0x58]),
   slot4 0x1401df950 children_draw (generic; own-bg when byte+0x4d),
   slot5 0x1401dfb20 children_update (generic, vcall+0x28/child),
   slot6 0x1401dfd90 hit_test_reverse (vcall+0x30), slot7 0x1401dfe60 same (vcall+0x38),
   slot8 0x1401dff30 drag_bounds_update (0x18 drag-record alloc on hit),
   slot9 0x1400cee90 return_zero_stub (3 B).
   graphics_profiler_bar_set_time @0x14066c940: bar text elem @bar+0x68
   {buf@+0x78, len@+0x80}, width float @([bar+0x58]+0x10), colour @([bar+0x58]+0x30).
   slot_index_normal_lookup @0x1402f1ce0: in uint32 slot idx (0..0x39),
   out float[3] quantized normal (0x3f800000 axis / 0x3f3504f3 diag2 /
   0x3f13cd3a diag3 families); callers tick/fa90/air only.
   terrain_heightfield_get callers = [0x140314470, tick, 0x140734470];
   terrain_heightfield_add callers = [tick, holder_apply_packet] (partial cov). */
