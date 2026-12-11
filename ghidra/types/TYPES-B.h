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

/* 2026-12-09 18:05 UTC (worker B): heightfield callers + water/air math touched
   fields only (no new pw_b_ struct):
   terrain_point_surface_sample @0x140314470: args (spatial_rcx, arg2_rdx,
   arg3_r8, heightfield_r9, point_rdi doubles x@+0/y@+8/z@+0x10,
   out_cached, out_height); *out_height=1.0f init; cached path returns
   cached+0x30; branch A get @0x14031455e stores h@out+0x20, h+20@out+0x40.
   c_script_operators::heightfield_get_shim @0x140734470: heightfield =
   [self+0x10]+0xbb3f0; XMM0 passthrough; vtable slot @0x140b1d3a8.
   Chain host 0x1405ebd20 (mega update) sole-calls 0x14054bb20 -> 0x1404bd8e0
   -> 0x14049be30 -> 0x14049e850 -> 0x14049f440 -> sample @0x14049fa34.
   fd50/air math: sqrt inline (sqrtss), sqrtf error-branch only; powf
   FUN_1409bdfc0 <=1/call fd50, <=2/call air (exclusive branches);
   FUN_1409db3e4/FUN_1409db318 fast-path to SQRT. */

/* 2026-12-09 18:09 UTC (worker B): heightfield caller surface touched fields only
   (no new pw_b_ struct; .pdata + E8 censuses complete):
   terrain_point_surface_sample E8 = 5 sites: water tick_slot107 @0x1403f25ec/
   447a/6611 (cached=[r14+0x4b0], hf=[rbp-0x10], outs 1.0f temps), 49f440
   @0x14049fa34, world_init_pass @0x1407729fa (r9=[rax]+0xbb3f0 hf embed,
   cached=[r13+0x1f8]). terrain_heightfield_add E8 = 7 sites (water x2 gated
   delta!=0, tick x3, 49f440 @0x14049ff75 hf=[rsp+0x68] tag=[rbp+0x248],
   holder-apply @0x1407943c6). Dispatch: tick_all_vehicle_components
   0x14054bb20 FF/2 *0x358 @0x14054c1b6 <- 0x1405ebd20 <- 0x1407425a0;
   world_init_pass 0x140770bf0 <- 0x1407425a0 sole E8 @0x140747783. */

/* 2026-12-09 18:11 UTC (worker B): world-init/water-cache touched fields only
   (no new pw_b_ struct):
   game_state_sim_setting_apply_switch @0x14076d150: code=int *param_5[0],
   flag byte param_5[3]; peer obj = **(param_3+0x90); cases 4/6/7/0x10/0x16/
   0xf/0x11/0x13/0x15/0x19/0x21/0x23/0x49; tail FUN_1406951a0(uVar8,uVar14,
   param_3+0x24c) when byte param_3+0x4d8 set.
   ring40 ring header {array@+0, cap@+8, head@+0xc, count@+0x10}, elem 0x28
   (zero 3 qwords + 1.0f @+0x18/+0x1c); grow hash_ring40_grow @0x1408e1290.
   shared_ptr block {ptr@+0, refcount@+8}: reset frees 0x30+0x10 at zero.
   terrain_heightfield_world_init_pass loop: serializer @0x1407476c5 back-edge,
   calls 0x140761cc0/0x14075fc60/0x140770bf0 per iteration; host fields
   hf@+0xbb3f0, a8@+0xbaef0, rdx@+0xbade8, rcx@+0x68a0, cached=[r13+0x1f8].
   water tick_slot107: cached surface slot @comp+0x4b0 (sentinel r15),
   hf=[rbp-0x10], out-temp 1.0f @[rsp+0x60], type gate [[comp+0x58]+0xecc]==0xf. */

/* 2026-12-09 18:16 UTC (worker B): water/radar slot107 + serializer loop touched fields only
   (no new pw_b_ struct):
   c_scene_vehicle_component_radar slot107 @0x1403bc5e0: self fields
   +0x478/+0x480/+0x484 (ring A header pair) and +0x4b0(array)/+0x4b8(cap)/
   +0x4bc(head)/+0x4c0(count) (ring B, 0x18-stride double3 entries);
   write pattern = free-old-if-cap!=0 then store 0, grow via FUN_1408e1930.
   c_scene_vehicle_component_water slot107 @0x1403f1fa0: field @+0x4b0 is a
   cached-surface POINTER (null=r15=0 sentinel; deref as cached+0x30
   {float@+0x24, float@+0x40}); read-only in body (18 loads/4 cmps, 0 stores).
   Serializer loop @0x1407476c5: owner RSI=[r15] (r15=serializer RCX holder),
   ring @RSI+0x6398 {array@+0x6398, cap@+0x63a0, head@+0x63a4, count@+0x63a8},
   per-entity RBX, child RCX=[RBX+0x90], counter [RBX+0xdc] clamp 0x3c. */

/* 2026-12-09 18:20 UTC (worker B): Branch-B + ring18 + water ctor/cache touched
   fields only (no new pw_b_ struct):
   serializer_entity_branchB_sharedptr_update @0x140776640: ent = *(param_5+0x210);
   type int @ent+0xc0 (0x17/0x18/0x19); timer float @ent+0xc4; active byte @ent+0xcc;
   shared-ptr header @ent+0x5c0 (obj@+0, refcount@+8; obj floats written @+0x18/20/28,
   live byte @obj+0x14); rate = *(float*)(DAT_140cf6000+type*200) denominator,
   *(float*)(DAT_140cf5ff8+type*200) numerator, scale *(int*)(*param_1+0xbaeb8)*0.016666668.
   ring18 header {array@+0, cap@+8, head@+0xc, count@+0x10}, elem 0x18 (3 doubles);
   grower takes new_cap verbatim (pow2 is caller idiom only).
   c_scene_vehicle_component_water ctor @0x1403f0a30 (size 0x970): vtable @0x140b148b0
   installed @+0x00; cached-surface ptr @+0x4b0 = NULL (r14=0 @0x1403f0d1e), byte @+0x4b8=0;
   embedded slot-owner @+0x3f0 via FUN_1402eca80. Tick reads [comp+0x4b0] as cached surface
   (null test); no populator located (see SYMBOLS-B updated line). */

/* 2026-12-09 18:21 UTC (worker B): [reg+0x4b0] store bodies + pose callee touched
   fields only (no new pw_b_ struct):
   vehicle_body_world_pos_from_matrix @0x1404e33a0: body=*(param_1+0x478);
   matrix doubles @body+0x18/20/28/38/40/48/58/60/68/80/88; input floats =
   (float[body+0x150]*1.2+float[body+0x154])*0.5 + float[param_1+0x246c]
   (+ optional *(param_1+0x2100)+0x58 floats @+0x824/828/82c); else-leg matrix
   floats @param_1+0x464c..0x4684 with -0.14/0.06 constants.
   component_table_find_slot @0x140324a70 (already B-named prior): table
   {array@+0x78, cap@+0x80, head@+0x84, count@+0x88}, elem 0x40 {int@+0x2c,
   int@+0x30, int@+0x34}, orientation gate byte @+0x40; returns elem ptr or 0.
   The two [rdi+0x4b0]=rax finder stores (@0x1403638b3/@0x1403e527e) write a
   component-slot pointer into a generic component's +0x4b0 field -- distinct
   field from the water cached-surface ptr (same offset, different class). */

/* 2026-12-09 18:22 UTC (worker B): camera/winch slot3 + subpass gather touched
   fields only (no new pw_b_ struct):
   c_scene_vehicle_component_camera slot3 @0x140363760: sibling ptrs resolved
   into self+0x160/1a0/3f0/410/430/450/470/490/4b0/4d0/4f0/590/5c8 (13 slots,
   keys (a,b,c) into component_table_find_slot(self+0x58 table)); +0x4b0 =
   find(2,1,1). Distinct field family from water +0x4b0 (slot107 cache).
   c_scene_vehicle_component_winch slot3 @0x1403e5240: sibling ptrs @+0x4b0
   (=find(0,1,0))/4d8/500/248/280. Offset +0x4b0 is per-class sibling cache.
   gather helpers @0x1408e2ca0/@0x1408e2bc0: out ring header {array@+0,
   cap@+8, head@+0xc, count@+0x10} (ptr elems, stride 8); grow =
   max(2cap,32) via ring_realloc_capacity @0x1408e2260 (verbatim-cap);
   append slot = ((head-1)+count)%cap (DIV), head read-never-stored.
   Node/leaf @param_5: box floats @+0x0..0xc, children ptrs @+0x18..0x38
   (stride 8), leaf ring {array@+0x38,cap@+0x40,head@+0x44,count@+0x48}.
   Subpass call: rcx = arg4-ring entry base (0x5e0 stride + off), rdx =
   stack out ring, r8/r9 = box ptrs [rbp-0x78]/[rbp-0x80]. */


/* 2026-12-09 18:33 UTC (worker B): subpass growers + slot-3 touched fields (no new pw_b_ struct).
   slot_array1504 hdr {array@+0x0,cap@+0x8,head@+0xc,count@+0x10}, elem 0x5e0;
   resize1504/resize104 verbatim-cap reallocs, head=0 on grow, cap=newcap;
   ctx6 T104 hdr @self+0x18 {array@+0x18,cap@+0x20,head@+0x24,count@+0x28}, elem 0x68;
   sibling T96 hdr @self+0x48 {array@+0x48,cap@+0x50,head@+0x54,count@+0x58} (grower resize96 not windowed);
   water slot-3 field map: siblings @+0x160..+0x510 (14, no +0x4b0), mode bytes @+0x4b9/+0x4ba,
   scalars @+0x5a0/+0x5ec/+0x638. */

/* 2026-12-09 18:36 UTC (worker B): ctx6/resize96 touched fields (no new pw_b_ struct).
   ctx6 T104 hdr {array@+0x0,cap@+0x8,head@+0xc,count@+0x10} elem 0x68
   (resize104 sites: append_104 fn hdr in rcx; spawn hdr @self+0x18
   {array@+0x18,cap@+0x20,head@+0x24,count@+0x28}; remove hdr @+0x18 same;
   append_default hdr in rcx; erase hdr in rcx).
   T32 nested (+0x5b0): hdr {array@+0,cap@+8,head@+0xc,count@+0x10} elem 0x20
   {d3@+0/+8/+0x10, f@+0x18}; writers @0x1405528bd/986 in fn @0x14054e930
   (obj = ring elem via @[r12+0x10] DIV [r12+0x18], type6 gate [rax+0xe7c],
   nested base @obj+0x28, tail float @[+0x72c]).
   Subpass reader entry: arg4 ring hdr r12 {array,cap@+8,head@+0xc}, stride
   0x5e0; nested +0x5b0 deref'd as ptr ring [rax+rdx*8] -> [rdi+0x78]
   (@0x1406abaf6-02) -- identity with T32 writers unresolved.
   resize96 hdr {array@+0,cap@+8,head@+0xc,count@+0x10} elem 0x60 :=
   append_96 self+0x48 {self[9]/self+0x50 cap/self+0x54 head/self[0xb] count}. */

/* 2026-12-09 18:40 UTC (worker B): nested arg4-entry provenance + T96 touched
   fields (no new pw_b_ struct).
   slot_array1504_entry_init @0x1408dd2c0: zero-born elem fields incl.
   +0x5b0 {array@+0x5b0,cap@+0x5b8,head@+0x5bc,count@+0x5c0?} and
   +0x5c8 {array@+0x5c8,cap@+0x5d0,head@+0x5d4} (zero qwords;
   @0x1408dd772/775 quoted). Only append-init @0x140694192/1d8 call it.
   arg4 rings = 0x18 heap hdr objects allocated @0x140861900/@0x1408627b6
   (0x14085f6a0-0x1408685cc mega-fn; Ghidra fragments to 509 B stub), stored
   [rbp+0x628]/[rbp+0x6d8], init'd by slot_array1504_append_init.
   T32 +0x5b0 writer objects (fn 0x14054e930): ptr-ring elems (hdr rcx
   {array@+0x10,cap@+0x18,head@+0x1c,count@+0x20}), type-6 gate
   [[obj+0x58]+0xe7c]==6, nested @obj+0x28, def @obj+0x58, world-pos
   doubles @obj+0x980..990 -- NOT 0x5e0 arg4 entries (identity unresolved).
   resize96 callers: 13 sites; T96 hdr {array@+0,cap@+8,head@+0xc,count@+0x10}
   elem 0x60; grows max(2cap,0x20) all windowed except @0x140596a3a r9d floor;
   1 cap/2 shrink @0x140306878. Caps pow2-or-0 (standing terms). */


/* 2026-12-09 18:44 UTC (worker B): T96 floor close + nested census touched
   fields (no new pw_b_ struct).
   particle_state_tick_104 @0x140596900: src T104 hdr {array@+0,cap@+8,
   head@+0xc,count@+0x10} elem 0x68 {d3@+0/+8/+0x10, fuse/newlife f@+0x18,
   life int @+0x1c (0x10e spawn), age f@+0x20, speed f@+0x24, range f@+0x2c};
   dst T96 hdr @param_14+0x48 {array@+0x48,cap@+0x50,head@+0x54,count@+0x58}
   elem 0x60 (type=0xe @+0, 1 @+4, d3 @+0x10..). T96 grow floor r9d=0x20
   (xor r13d @0x140596978 + lea r9d,[r13+0x20] @0x1405969a1; back-edge
   jb->0x1405969e0). Second append target ring (FUN_1408e1290) elem 0x28
   {d3@+0/+8/+0x10, f@+0x18}, hdr {array@+0,cap@+8,head@+0xc,count@+0x10}.
   vehicle_contact_spatial_pass @0x14054e930: host arg1 (r12) ptr ring
   {array@+0x10,cap@+0x18,head@+0x1c,count@+0x20}; pair objects r15/rbx
   type-6 gated [[obj+0x58]+0xe7c]==6; T32 appends @[obj+0x5b0] (T32 hdr
   {array@+0,cap@+8,head@+0xc,count@+0x10} elem 0x20 {d3,f@+0x18}).
   tick_all_vehicle_components @0x14054bb20: holder rings @+0x328 (vehicle
   ptrs {array@+0x328,cap@+0x330... } type-5 gate) and @veh+0x450
   (components); calls spatial pass with same holder arg1.
   Nested census (disp5b0): 1504-entry +0x5b0 {array@+0x5b0,cap@+0x5b8,
   head@+0x5bc} / +0x5c8 {array@+0x5c8,cap@+0x5d0,head@+0x5d4} are zero-born
   only; no writer exists (137/134/110/159 verified disp hits; only LEAs =
   spatial-pass T32 x2, entry-init zeroing, 0x1403698d0 debug dump). */


/* 2026-12-09 18:47 UTC (worker B): resize40 + subpass nested-rings touched
   fields (no new pw_b_ struct).
   slot_array_resize_40 hdr {array@+0x0,cap@+0x8,head@+0xc,count@+0x10} elem
   0x28; verbatim-cap realloc, head=0 on grow. 69 E8 sites / 42 fns; 62
   max(2cap,0x20) grows + 7 gated cap/2 shrinks (caps pow2-or-0; standing
   mask terms). Tick append target hdr in r15 {array@[r15],cap@[r15+8],
   head@[r15+0xc],count@[r15+0x10]} elem 0x28 {d3@+0/+8/+0x10, f@+0x18
   (radius), byte@+0x20=0, dword@+0x24}; append DIV @0x140596d4e.
   Subpass arg4 = sim+0x3c80 object (0x5e0 elem ring; render_slot_7 chain):
   nested ptr ring A @entry+0x5b0 {array@+0x5b0,cap@+0x5b8,head@+0x5bc,
   count@+0x5c0} elems 0xb0 (writer executor fn 0x1407b6060 @0x1407b866f);
   nested ptr ring B @entry+0x5c8 {array@+0x5c8,cap@+0x5d0,head@+0x5d4,
   count@+0x5d8} elems 0x68 (writer @0x1407b844f). Both zero-born by
   entry-init @0x1408dd2c0 (zero qwords @0x1408dd772/788), grown by resize8
   @0x1408e2260 max(2cap,0x20), heads load-only, cap/2 shrink gated cap>0x20
   -- caps pow2-or-0. Corrects 18:44 'never populated' (the writers use
   computed LEA bases, invisible to disp32 stores). sim+0x3c80 steal/replace
   + teardown @0x1407b9450. */


/* 2026-12-09 18:52 UTC (worker B): sim ctor +0x3c80 lifecycle touched
   fields (no new pw_b_ struct).
   c_game_state_simulation::c_game_state_simulation @0x1407a2a80 (953 B,
   .pdata ..0x1407a2e39): self=rcx/rdi; +0x00 base vtable 0x140b6ed18 then
   derived 0x140b1b778; +0x08/+0x10 ctor args; +0x18/+0x20/+0x28 zero;
   +0x38 holder ctor @0x1407418a0; +0x3c40 dword 0x10100 (byte +0x3c42=1);
   +0x3c48..+0x3c70 qwords zero; +0x3c78 byte zero; +0x3c80 arg4 slot =
   rsi(0) @0x1407a2d5f (single xor esi @0x1407a2aab); +0x3c88 subobj init
   @0x1402a6a00. Factory alloc 0x3f00 @0x14084ba69 -> [game+0xce190].
   Complete [reg+0x3c80] writer set: ctor null-seed + executor steal
   @0x1407b82b1 + teardown nulls @0x1407b9492/@99499 (fn 0x1407b9450). */

/* 2026-12-09 19:00 UTC (worker B): embedded vec3-ring + gateobj corrections
   (no new pw_b_ struct; supersedes B 17:50 vec3 note in-file).
   ring-B elem (0xb8, inline init in vehicle_body_rings_grow_and_populate
   @0x14048ab58): embedded T24 vec3 ring @elem+0x18
   {entries@+0x18, cap@+0x20, head@+0x24, count@+0x28}; header addr cached
   [rbp-0x20] @0x14048ab7b; grown inline @0x14048ac86-add (max(2cap,0x20) ->
   slot_array_resize_24 @0x1408e1930, slot div @0x14048acc2, head load-only)
   -- caps pow2-or-0, tick @eca2 mask-eligible. gateobj @elem+0x58:
   hit -> node ptr @0x14048b06a; miss -> NULL @0x14048ad44 (r13=0 by xor
   @0x14048ac83), then [rcx+0x10]=elem @0x14048ad4b writes [NULL+0x10] --
   builder null-write; tick derefs [gateobj+0x7a] @0x14048e1aa unguarded.
   */

/* 2026-12-09 19:05 UTC (worker B): gateobj = source-ring node class
   (touched fields only, no new pw_b_ struct; no class name claimed).
   Source ring @subobj+0x7a0 {array@+0x7a0, cap@+0x7a8, head@+0x7ac,
   count@+0x7b0}, 0x18 entries {node@+0, int12 key@+8/+0xc/+0x10/+0x14}.
   Node fields touched: +0x10 elem backlink (builder @0x14048ad4b),
   +0x24/+0x28 lerp floats, +0x2c refcount int, +0x30 embedded selector
   subobj, +0x30/34/38 int3 (tick @0x14048ebea-fd via [gate+0x58] reload
   @ebe6), +0x3c..0x64 int9 (builder @ad53-af04), +0x68 (toggle reader
   @0x14049ee63), +0x70 successor ptr (tick chain @e69e), +0x79/+0x7a
   gate bytes (tick @e695/e6a7; toggle writer FUN_14049e850 @ee49/55),
   +0x7b/+0x7c bytes (toggle @ee8f/99). Tick rcx==gateobj e1a6-e6a7
   (1 write, 0 calls) -- ints @+0x54/+0x58 @e61f/e62b are gateobj ints,
   NOT nodeA/nodeB (corrects SYMBOLS-B:498 node-field attribution).
   Sibling finder 0x14048c370 (null-guarded) vs builder scan (unguarded).
   Stale key: r14=[rbp+0x158] + r12d=ring-A idx carried into ring-B scan.
   */
/* 2026-12-09 19:07 UTC (worker B): gateobj class + stale-key refinement
   (touched fields only, no new pw_b_ struct; supersedes 19:05 stale-key
   mechanism in-file).
   Node class = vehicle-body source-ring node (subobj+0x7a0 ring, 0x18
   entries {node@+0, key int12@+8/+0xc/+0x10/+0x14}); fields as 19:05.
   Guarded finder @0x14048c370 (vehicle_body_source_ring_find_node_guarded,
   2 E8 sites in slot_weights builders @0x140486db0/0x140488260) vs builder
   inline scan @0x14048acf0-ad47 (unguarded). Toggle writer
   @0x14049e850 (vehicle_body_source_node_gate_toggle, sole E8 @0x14049c03b
   under 0x14049be30) is the only [+0x7a] hysteresis writer on this class.
   STALE-KEY CORRECTED: [rbp+0x158] written ONCE @0x14048a80c (last entry
   of ring @subobj+0x648 {(head-1)+count}%cap, gated [subobj+0x658]!=0;
   je @0x14048a7da skips it -> uninitialized key when count==0); loop head
   @0x14048a826 loads r14=[rbp+0x158]/r12=[rbp+0x160] ONCE, no back-edge
   reloads either (b06a hit jmp 0x14048ad47 skips the head; b07f path
   reloads r12d @0x14048b0a7 once). Key is FIXED for the whole ring-B pass
   -- false-match limb NOT supported; null-miss limb stands (elems whose
   int12 != the single key miss -> NULL gateobj). r12 key = [rbp+0x160]
   (copied entry dword 2), NOT ring-A index (19:05 corrected).
   Source-ring zeroing: ctor 0x14049aa70 @0x14049adba-c8 + clear
   0x1404bca00 @0x1404bcb70-89; appender unlocated (639-hit disp census,
   computed-base residual). imm64 finder/toggle/builder/tick = 0 (E8 only).
   */
/* 2026-12-09 19:11 UTC (worker B): attach callee + source-ring appender
   (touched fields only, no new pw_b_ struct; closes 19:07 residuals).
   Attach @0x1402f5860 (vehicle_body_slot_ring_node_attach): ring_block@rcx
   (rbx) {array@+0, cap@+8, head@+0xc, count@+0x10} of 8B ptrs to 0x70
   geometry blocks; block = {dword counter@+0x20 (alloc gate +6<0xffff),
   T2-idx ring @+0x28, T28 vertex ring @+0x10 (0x1c entries, sentinel
   word 0xffff@+0xd / byte 0xff@+0xf / dword -1@+0xc)} (T2/T28 offsets
   J-decoded SYMBOLS-J:601, adopted; B verified 0x70 alloc zero-span
   +0x00..0x68, resize8 grow max(2cap,0x20) @0x1402f591c-936, 41 DIVs,
   key*0.25 cvtdq2ps reads [r14]/[+4]/[+8], mode cmp esi,5 @0x1402f59a3).
   5 E8 sites incl. octree-box tail @0x1402f81b7 (B census; 19:07 had 4).
   Appender @0x1404829b0 (vehicle_body_source_ring_node_register):
   body@rcx(r15)/key@rdx(rsi)/slot@r8d(r12)/flag@r9b; octree legs on
   body+0x660 (lookup/insert 0x1408e15a0/0x1408be450, alloc 0x20
   {+0,+8 zero, +0x10 key qword, +0x18 key dword}) + body+0x6a8 second
   leg + bts [rbx]|=1<<slot @0x140482dea; T8 push @body+0x630.
   SOURCE-RING APPEND: `add r15,0x7a0` @0x140482e05 (computed hdr --
   invisible to disp32 censuses) -> grow resize24 max(2cap,0x20)
   @0x140482e19-2b, count++@[r15+0x10], slot div r8d @0x140482e48,
   entry 0x18 {node@+0, +0xc zeroed @e56, key qword@+8,
   key dword@+0x10, slot dword@+0x14}; gated node!=0
   @0x140482dfc-e03. Heads load-only; caps pow2-or-0 (sole grower).
   Finder/tick scan DIVs on this ring mask-eligible (per-site proof).
   6 E8 sites: fn @0x140483040 x4 (FUN_ in checkpoint) + slot_weights
   build @0x140486db0 x2. Helpers 0x1408be450/0x1402f5450 left FUN_.
   */
/* 2026-12-09 19:25 UTC (worker B): wrapper caller + attach DIV census
   (touched fields only, no new pw_b_ struct; discharges 19:14 (2a)/(2b)).
   Wrapper @0x140483040 (vehicle_body_octree_register_wrapper):
   subobj@rcx(rdi, forwarded) / elem@rdx(r13, int3x9 matrix @elem+0x30..0x50
   + bias @+0x18/1c/20) / grid@r8(rsi); float transform + slot lookup
   FUN_140483460 -> count r12d; fan-out 0-3 x register @0x1404829b0
   (leg gates cmp r12d,1 @257 / cmp r12d,2 @317; slot byte-tables
   @0x140483410/@0x14048340c + @0x140483434/@0x140483430; offset lookups
   FUN_1402f1a10/FUN_1402f1fd0). Sole caller slot_weights_build
   @0x140486e9d (rcx=r13 subobj, rdx=rdi elem, r8=[rsi] ring elem).
   Attach @0x1402f5860 DIV pairing: 27 resize grows all max(2cap,0x20)
   (r12d=0x20 via lea [r15+0x20] @58c9, r15=0); 28 append DIVs
   (div r8d x27 + div [rbx+8] x1) mask-eligible; 13 T56-read DIVs
   div [r8+rbx*8+0x10] after singleton_get @0x1402f2970 (table
   DAT_140d04b60, stride 0x30 x0x3a) PERMANENTLY EXCLUDED.
   Head stores: 5x mov [rdx+0xc],eax = vertex-entry sentinel, not heads.
*/

/* 2026-12-09 19:26 UTC (worker B): slot-lookup + helper flag leg touched
   fields (no new pw_b_ struct; discharges 19:25 (2a)/(2b)).
   octree_register_count_query @0x140483460 (1687 B): matrix int[9]@rcx,
   kind@edx 1..8 (jump table @0x140483480), int3@r8 {x,y,z}, out_a@r9,
   out_b@stack (param5). kind 2 dominant-axis + singleton table row
   (FUN_1402f2970, stride 0x24, row idx+0x88) -> *out_a/*out_b pair
   sums in 0x6..0x5d, returns 2; kinds 1/4/5 single-axis 0..5 ret 1;
   kinds 6/7/8 two-axis corners 0x1e..0x39 ret 1; no-match ret 0.
   Wrapper @0x140483040 consumes return as r12d count (cmp 1/2);
   return-2 reachable for kind==2 (both outs written).
   Helper flag (param_4, R9 char -> local_res20): gates ONLY the
   attach+find tail (attach @[param_1+0x8a8] + octree find-or-create
   FUN_1408e9030/8e50 on [param_1+200] + weight/pos stores
   [node+slot*4+0x98]/[node+slot*12+0x180..188] + accumulator
   [param_1+0x798] + slot_register). flag=1: both slot_weights_build
   sites (attach path taken, then caller finder-vs-fallback);
   flag=0: grower @0x140489c54 + variant_dispatch @0x14048cc03
   (accumulation only, attach tail skipped). */

/* 2026-12-09 19:28 UTC (worker B): lookup-caller + variant second-phase
   touched fields (no new pw_b_ struct; discharges 19:26 (2a)/(2b)).
   octree_register_walk @0x1404934a0 (1142 B): ctx_a@rcx(ctx_b@rdx,
   elem@r8 (r15); gate FUN_140327ce0(elem); playlist = vcall
   [elem+0x120](elem)->ret+0x300 else [elem+0x58]+0x60; count
   @[pl+0x10], cap @[pl+1], head @[pl+0xc]; per-elem transforms
   FUN_14017ab40/FUN_1402f8d40/FUN_14017a9a0 + normalize/floorf ->
   int3; count_query(local_f8, piVar3[0xe], &int3, &out_a(&[rsp+0x30]),
   &out_b(&[rsp+0x34])); consumption: if (ret != 0) out_a leg
   (FUN_1402f1a10 offset int3 + FUN_1402f1fd0 slot + FUN_140494c40(
   ctx_a, ctx_b, &pos3, *slot)) AND if (ret > 1) out_b leg (same shape,
   @0x1404937fe-883); outs zero-init before the call. Sole caller:
   tick_all_vehicle_components @0x14054c6cc (per-tick path).
   FUN_140494c40 (1274 B) = drop-site consumer, unread.
   variant_dispatch @0x14048c440 second phase (pseudo parent
   ev_adcddc70...): singleton table FUN_1402f2970 rows stride 0x30,
   counts @row+0x18, ring @row+8 (0x38-stride), cap @row+0x10,
   head @row+0x14; successor chain of 0x20 mini-nodes built from
   scanned segment; bit set local_50[1] |= 1<<slotbyte; shared tail
   FUN_1402f7f40 + helper(flag=0) + slot_register. Singleton DIVs
   fixed-table modulo -- excluded from mask patch. */

/* 2026-12-09 19:30 UTC (worker B): drop-insert + gate + cell-create
   touched fields (no new pw_b_ struct; discharges 19:28 (2a)/(2b)).
   Drop-insert @0x140494c40 vehicle_body_octree_slot_drop_insert:
   param_1 host@rcx(r12) {tree@+0x10, host ring array@+0x78
   (param_1[0xf]), cap@+0x80, head@+0x84, count@+0x88; per-elem
   0x68-stride array @*param_1}; param_2 ctx@rdx(r13) {elem ring
   array@+0x848, cap@+0x850, head@+0x854, count@+0x858};
   param_3 int3 key@r8(rdi) {qword@+0, dword@+8}; param_4 slot@r9d
   (r14d). Gate: count@[r13+0x858]==0 -> host path (lookup depth
   0x200 @0x140494f56, miss alloc 0x28 cell + create_insert
   @0x140494fcb, cell stamp {+0x18 key qword, +0x20 key dword,
   +0x24 = -1}); per-elem path (DIV [r13+0x850] @0x140494c9c,
   lookup depth 0x100, bit test (*cell & 1<<(slot&0x3f))).
   Dedup over cell ring {array@+0, cap@+8, head@+0xc, count@+0x10}
   -> entry alloc 0x18 {+0 slot, +8 cell backptr, +0x10 byte} ->
   cell-ring append (grow max(2cap,0x20) @0x140495087-93 DIV
   @0x1404950ad) + host-ring append (grow @0x1404950d3-e1 DIV
   @0x140495106, entry byte=+1 @0x14049511c). Heads load-only in
   this fn; cell cap/head init inside octree_cell_create_and_insert
   @0x1408bdbf0 (211 B, body unread) -- mask NOT claimed.
   Gate @0x140327ce0 matrix3x3_at30_is_signed_permutation:
   9 int32 @param+0x30..+0x50, abs + row/col sum==1 tests;
   callers = slot_weights_build + builder + tick walk.
   Callers of drop-insert complete = [walk x2, 0x140493ba0,
   0x1404a19d0, 0x1404f24e0] (latter 3 unread). */

/* 2026-12-09 19:34 UTC (worker B) touched fields -- octree create path + drop-insert callers.
   No new pw_b_ struct; field notes only.
   octree_cell_insert_recursive @0x1408e8710 (353 B): 0x48 interior node = {8 child ptrs @+0x8..+0x40, subtree cell count @+0x40 (int32)}; alloc-8 leaf {ptr @+0 = cell}. Recursion half 0x200->...->1 (~9 levels). tree count @[tree+0]++ per leaf insert (+ node @+0x40++ per level return).
   octree_cell_create_and_insert @0x1408bdbf0 (211 B): tree root slot = [tree+8] (lea rbx,[rcx+8] @0x1408bdc0b); null-root leg allocates a zeroed 0x48 root node INLINE here too ([rax+0x40]=0 @0x1408bdc26) -- same 0x48 node shape as the recursive helper. Call count @[root+0x40]++ after insert @0x1408bdcad.
   Cell object (0x28 alloc in drop_insert @0x140494f7d / @0x140494e31): {ring array @+0, ring cap @+8, ring head @+0xc, ring count @+0x10, key qword @+0x18, key dword @+0x20, owner idx @+0x24 (-1 host / elem idx)}. Header is fully zeroed at alloc (movups @0x140494f8e-9d); cap@+8/head@+0xc start 0. MASK VERDICT (19:34): recursive inserter touches only cell ptr + tree/node counts -- it never writes cell ring fields. Cell-ring caps pow2-or-0 (zero start + max(2cap,0x20) grows @0x140495087-93), heads load-only => drop-insert cell-ring DIVs mask-eligible. Host-ring @param_1+0x78 {array, cap@+0x80, head@+0x84, count@+0x88}: zero basis = holder ctor (unread this session), grow max(2cap,0x20) @0x1404950d3-e1 quoted; mask-eligible on stated basis.
   vehicle_position_all_octree_slots_register @0x1404a19d0: body fields {pos origin @+0x720/+0x724/+0x728 (floats), tree @+0xd98, octant-ptr base @+0xda0 (param_1+0xda0 non-null gate), drop host @+0x1218, drop ctx @+0x738}; slot loop 0..0x39 (58), bit=1<<slot.
   vehicle_grid_transform_drop_register @0x1404f24e0: self fields {grid id @+0x84, composed matrix @+0x40/+0x48/+0x50 (3 doubles), latch bytes @+0x65 (enable) / @+0x64 (done, set 1 -- one-shot), matrix floats @+0x88..0xc4 (11 floats incl +0x8c/90/94/98/9c/a0/a4/a8/ac/b0/b4/b8/bc/c0/c4)}; ctx2 fields {[ctx2+0x718]+0x18 matrix base, origin @+0x720/724/728 floats, tree @+0xd98, octant base @+0xda0, drop host @+0x1218, drop ctx @+0x738}; drop key = cell+0x10, slot hard-coded 2, bit gate (*cell & 4), searches downward 8 cells.
   vehicle_body_fire_octree_maintenance @0x140493ba0: holder fields {cell array @[param_1+0] (0x68-stride elems), elem count @param_1[1], tree root @param_1[2] (param_1+0x10 -- FUN_1408bdcd0 clear target), host ring {array@param_1[0xf]=+0x78, cap@+0x80, head@+0x84, count@param_1[0x11]=+0x88}, fire-age threshold cell @param_1[0x1d]}; ctx fields {elem ring {array@+0x848, cap@+0x850, head@+0x854, count@+0x858}, tree1 @+0x660, tree1 root slot @+0x668, tree2 @+0x6a8, tree2 root @+0x6b0, source ring {array@+0x7a0, cap@+0x7a8, head@+0x7ac, count@+0x7b0}}; 0x68 elem {life int @+0, wheel ptrs @+0x8..+0x48 (8), timer float @+0x64}; 0x18 drop entry {slot @+0, cell backptr @+8, byte @+0x10 (1=active}, fire age int @entry+4 (piVar1[1], threshold 299)}; fire node {vftable c_client_to_server_request_extinguish_vehicle_body_fire @+0, type 0x5b @+8, params @+0x10/+0x14}. Rate bound: <=3 drops/tick (uVar16<3 gate). */

/* 2026-12-09 19:43 UTC (worker B) touched fields -- fire tail + spawn chain + holder basis.
   No new pw_b_ struct; field notes only.
   vehicle_body_fire_octree_maintenance @0x140493ba0 tail legs (full pseudo parent
   ev_d49e09e9...): LAB_1404942fc source-ring age-reset uses param_2 source ring
   {array@+0x7a0, cap@+0x7a8, head@+0x7ac, count@+0x7b0} entries {node@+0, int12
   @+8/+0xc/+0x10/+0x14}, node byte [+0x7a]; on match piVar1[1] (age dword @entry+4)
   =0. Sample-grid leg: param_3+8 tree (lookup depth 0x100), holder rings
   param_1+0x15 {array@(plVar12=*plVar15 base), cap@param_1[0x17], head@+0xb4} and
   param_6 {array@*param_6, cap@param_6[1], head@+0xc, count@param_6[2]} 0x10 entries
   {obj@+0, obj+0x28@+8}; recovery via vcall+0x60 -> [obj+0x358]&0x40 gate /
   [obj+0x58] def ptr, vcall+0x88 -> [obj2+0x950] test, singleton+0x4a gates (x2).
   vehicle_body_fire_state_update @0x1404946d0: param_2 fire elem {age int @+0x58
   (param_2[0xb]+0), life @*param_2, floats @+0x5c/+0xc/+0x64, wheels @+0x8..+0x40};
   param_3 spread ctx {+8 tree/obj ptr}; param_4 matrix doubles @+0x18..+0x88 (+0x38
   row0, +0x40/48 row1, +0x58/60/68 row2, translations +0x78/80/88), floats
   @+0x98..0xac; param_5 target vec3 floats; param_6 = param_3+0x11a8 out slot.
   vehicle_body_fire_spawn_from_config @0x140492bf0: config obj param_3 {mode int
   @+0x20 (0=query/1=queue-pop), mode byte @+0x24 (1=name-list/0=direct), list hdr
   @+0x18, queue @+0x10 {ptr@+8, used@+0x10}}; host param_1 {midpoint floats
   @+0x5c/+0x60/+0x64 written at tail}; spawn cell 0x28 zeroed (same shape as
   drop-insert cells) + "active_fire" + FUN_14017c2c0 suffix strings.
   Dispatch twins @0x140910eb0/0x140910c70: config param_1 {mode @+0x20, byte @+0x24,
   alloc pool @+0x18+0x60}; list param_3 {head @+0x30, tail @+0x38, nodes 0x60:
   name ptr@+0, len@+0x10, owner@+0x20, prev@+0x50, next@+0x58, child-next@+0x58+0x30}.
   Holder basis (drop-insert host ring): vehicle_body_tick_state_ctor @0x14049aa70
   zero-runs the tick-state block (head bands @+0x00..+0x60 with depth dwords
   +0x20=0x400/+0x24=0x200, bands @+0x68..+0x158 zero, +0x160=1.0f bits, vec3-zero
   loop @+0x250 x0x3a, memset 0xe8 @+0x168, identity @+0x508..) -- the host ring
   param_1+0x1218 {array, cap@+0x1220, head@+0x1228, count@+0x122c} sits in the
   zero-run pattern; exact +0x1218 store offsets in the ctor tail not individually
   quoted this session (stated basis, recorded residual). */

/* 2026-12-09 19:44 UTC (worker B) touched fields -- remove worker + relink + stream ring + holder basis CORRECTION.
   No new pw_b_ struct; field notes only. SUPERSEDES the 19:43 holder-basis paragraph
   (tick-state ctor attribution was wrong object -- corrected below).
   vehicle_body_fire_pos_set_remove @0x140492b10 (218 B): node fields {pos vec3 (qword+dword
   12 B) @node+0x18/+0x1c/+0x20 -- zero-test in tree arm, read/write target in stream arm}; docobj
   fields {mode int @+0x20 (0=tree/1=stream), fresh byte @+0x24, xml ctx @+0x18, stream obj
   @+0x10 {cursor @+8, remaining @+0x10, dir byte @+0x14}}; stream 12 B = {qword@+0, dword@+8}.
   Always returns 1. First action = stream_ring_deserialize_entries(docobj, parent, name, node)
   with node+0x18 ring at stack arg 5 (@0x140492b22). No free/unlink.
   vehicle_relink_compartment_elements @0x140493120 (488 B): gather outer ring {array,
   cap@+8, head@+0xc, count@+0x10} (stack temps via FUN_1408bd810/970); container {array@+0,
   cap qword @+8 (plVar1[1]), head int @+0xc, count int @+0x10}; elem {backptr @+8 = container
   (written), active byte @+0x10 (append gate)}; out ring param_2 {array@*param_2, cap@param_2[1],
   head@+0xc, count@param_2[2]} 8-byte elems (verbatim grow). Dead-quotient DIV recorded.
   stream_ring_deserialize_entries @0x140910730 (1344 B): ctx {mode @+0x20, fresh byte @+0x24,
   pool @[+0x18]+0x60, stream @+0x10 {cursor@+8, remaining@+0x10, dir@+0x14}}; list param_3
   {head@+0x30, tail@+0x38}; 0x60 list nodes {name ptr@+0, len@+0x10, owner@+0x20, first-child
   @+0x30 (puVar5[6]), child-tail @+0x38 (puVar5[7]), next @+0x58 (puVar5[0xb])}; ring param_6
   {array@*param_6, cap@param_6[1], head@+0xc, count@param_6[2]} of 0x18 records {int32 @+0x00,
   int32 "timer" @+0x04, byte "active" @+0x10} (FUN_140492960 fills; tags quoted). Grow legs:
   explicit max(2cap,0x20) (tree arms) vs forwarding no-arg grow (fresh-stream rebuild leg) --
   mask NOT claimed.
   Holder basis CORRECTION: drop-insert host ring holder+0x78 {array@+0x78, cap@+0x80,
   head@+0x84 (packed +0x80 qword), count@+0x88} is born zero in vehicle_body_ctor_fields
   @0x14049a390 (holder=body+0x1218: lea @0x14049a81d, [rcx+0x78]=0 @0x14049a85d,
   [rcx+0x80]=0 @0x14049a861, [rcx+0x88]=0 @0x14049a868; r14=0 xor @0x14049a3bd) -- NOT in
   vehicle_body_tick_state_ctor @0x14049aa70 (that ctor zeroes tick_state=body+0x738 bands
   only: depth dwords +0xc8=0x400/+0xcc=0x200, ring bands +0x110..0x158, vec3 loop @+0x250
   x0x3a, memset @+0x168, identity @+0x508..; no +0x1218 store). The 19:43 TYPES paragraph
   attributing the host zero to the tick-state ctor is superseded by this block. Mask
   preconditions for host ring now instruction-quoted (born-zero + grows + load-only heads).
*/

/* 2026-12-09 19:47 UTC (worker B) touched fields -- stream timer record + grow verdict.
   No new pw_b_ struct; field notes only. SUPERSEDES the 19:44 stream-ring grow paragraph
   (the "forwarding no-arg grow" leg does not exist -- both sites pre-round).
   vehicle_body_fire_node_timer_serializer @0x140492960 (421 B): record param_1 {int32 @+0x00
   (first int, tagless tree leg via FUN_14093f120), int32 "timer" @+0x04 (@0x140b74e28),
   byte "active" @+0x10 (@0x140b6d3a8)}; ctx param_3 {mode int @+0x20 (0=tree/1=stream),
   fresh byte @+0x24, xml ctx @+0x18, stream obj @+0x10 {cursor@+8, remaining@+0x10,
   dir byte @+0x14}}; fresh-skip predicates: leg1 fresh&&*rec==0, timer fresh&&rec[1]==0,
   active fresh&&active==0. Stream legs: 4B ints gated remaining>3, 1B active gated
   remaining!=0 with (byte==1) normalize. Returns 1 always; no alloc/free.
   stream_ring_deserialize_entries @0x140910730: param_6 ring {array@*param_6, cap@param_6[1],
   head@+0xc, count@param_6[2]} of 0x18 records above. Grow verdict (CORRECTED): BOTH
   ring_realloc_capacity sites pre-round newcap=max(2cap,0x20) at the call site
   (@0x140910882 tree rebuild: lea+cmp r12d+cmovb, r12d=0x20 @0x14091084e;
   @0x140910b61 stream rebuild: lea+cmp r12d+cmovb, r12d=0x20 @0x140910b24).
   Grower @0x1408e2260 is verbatim-cap (no pow2, no floor; head=0 on drain @0x1408e2314).
   param_6 caps pow2-or-0; DIV-push mods mask-eligible. Do NOT mask the grower generically.
*/

/* 2026-12-09 19:46 UTC (worker B) touched fields -- fire erase legs + dedup + sweep + serializer legs.
   No new pw_b_ struct; field notes only.
   vehicle_body_fire_octree_maintenance @0x140493ba0 host ring (r13=host=param_1):
   {array @+0x78 (param_1[0xf]), cap dword @+0x80 (param_1[0x10]), head dword @+0x84,
   count dword @+0x88 (param_1[0x11])}; entry (0x18 alloc) {slot int @+0x00, age int @+0x04,
   cell backptr @+0x08, active byte @+0x10}; cell {+0x24 owner int (-1=orphan in leg1,
   elem idx in leg2)}. Erase legs 1/2 use r13+0x78 base; leg3 uses r13=param_1+0xf so
   {array@[r13], cap@[r13+8], head@[r13+0xc], count@[r13+0x10]} -- same ring, shifted base.
   Cell array param_1[1] count of 0x68 records {life int @+0x00, wheels[8] ptrs @+0x08..};
   ctx Ring-A {array@+0x848, cap@+0x850, head@+0x854, count@+0x858}; source ring
   {array@+0x7a0, cap@+0x7a8, head@+0x7ac, count@+0x7b0} 0x18 entries.
   vehicle_component_contrib_sweep @0x140493310: host {entries qword @+0x00 (*host),
   count dword @+0x08, seed dword @+0x10}; records 0x68 stride, summed dword @+0x00.
   Serializer legs: ctx {write-mode byte @+0x498 (0=read/!=0=write), pool @+0x60 on write};
   node {first-child list @+0x30, tail @+0x40/+0x48, next @+0x58 (+0xb qwords)};
   leg1 0x14093f120 hardcoded tag "type" @0x140ae2564; leg2 0x1408f36c0 param key;
   leg3 0x140192ce0 param key + bool literal @0x140ae221c. All 0 DIVs.
*/

/* 2026-12-09 19:49 UTC (worker B) touched fields -- sparse-grid teardown + sample-leg appends + walk lookups.
   No new pw_b_ struct; field notes only.
   sparse-grid owner (maintenance param_1+0x10 header): {count dword @+0x00,
   roots[8] ptrs @+0x08..+0x40}; internal node 0x48 {children[8] @+0x08.. (+0x40 count
   dword per 19:34)}; leaf cell 0x28 {ring0 {array@+0x00, cap@+0x08, head@+0x0c,
   count@+0x10}, key qword @+0x18, key dword @+0x20, owner int @+0x24 (-1 orphan /
   elem idx)} = drop-insert cell. Tree-clear call site: lea rcx,[r13+0x10] @0x140493d27.
   Fire sample-leg rings (maintenance): holder ring1 computed base rdi=[rbp+0x60]+0xa8
   {array@[rdi], cap@[rdi+8], head@[rdi+0xc], count@[rdi+0x10]} 8B ptr entries;
   param_6 ring {array@*r9, cap@[r9+8], head@[r9+0xc], count@[r9+0x10]} 0x10 entries
   {obj @+0x00, obj2 @+0x08}. Growers verbatim-cap: 0x1408e2260 (8B), 0x1408e14a0 (0x10B).
   Walk lookups: slot_offset_int3_from_code @0x1402f1a10 (code->int3 in {-1,0,1}^3),
   slot_code_permuted_from_code @0x1402f1fd0 (code->permuted code 0..0x39, default 1).
*/

/* 2026-12-09 19:51 UTC (worker B) touched fields -- walk transform trio + sparse-grid owner ctor.
   No new pw_b_ struct; field notes only.
   slot_direction_vec3_from_code @0x1402f8d40: entry param_1 {face code int @+0x0c,
   int3x3 matrix ints @+0x14..+0x34, kind/code int @+0x38}; out float3 @param_2.
   Kinds: 0..5/9..0x14 face-axis (inner face switch on +0x0c), 6 edge (0.7071),
   7/8 corner (0.57735), 0x15..0x42 weighted-row groups. Default (0,1,0).
   int_mat3x3_to_float_mat_convert @0x14017a9a0: in9 int32[9] -> out9 float[9]
   (9 cvtsi2ss; 3x vec3-zero calls FUN_140175500 before stores = dead stores).
   int_mat3x3_mul_mat3x3 @0x14017ab40: out int32[9] = a int32[9] * b int32[9],
   27 imuls, no calls.
   Walk trio order (anchored @0x1404935c1/cd/dc): mul(elem+0x30, [r14+0x14]) ->
   direction(r14) -> convert(elem+0x30); float mul over [rbx] follows.
   Sparse-grid owner header = holder(body+0x1218)+0x10 (roots @+0x18..+0x50,
   count @+0x10): zeroed in vehicle_body_ctor_fields @0x14049a390 holder band:
   [rax]=0 @0x14049a837 (count), [rax+0x48]=0 @0x14049a83a (root7),
   movups xmm0 x4 @[rax+8/+0x18/+0x28/+0x38] (roots0..6), qwords
   [rax+0x50/+0x58/+0x60]=r14 @0x14049a851-59 -- full +0x10..+0x67 band zero.
   r14=0 (xor @0x14049a3bd per 19:44). Holder base: lea rcx,[rsi+0x1218]
   @0x14049a81d, [rcx]/[rcx+8]=0 @0x14049a828-2b, then owner band, then host
   ring @+0x78/+0x80/+0x88 @0x14049a85d-68.
*/

/* 2026-12-09 19:54 UTC (worker B) touched fields -- walk gate/query re-verified + vec3-zero leaf.
   No new pw_b_ struct; field notes only.
   matrix3x3_at30_is_signed_permutation @0x140327ce0: param {int32 mat[9] @+0x30..+0x50};
   row/col abs-sums==1 all -> true else false. Walk gate: call @0x1404934d6 test al je ret @dd
   (once per walk call, elem=r8/r15). E8 x9 (8 builder-range + walk) this session.
   octree_register_count_query @0x140483460: (matrix int*, kind int, int3*, out_a*, out_b*);
   kinds 1/4/5 single-out ret1; kind2 both-outs ret2 (singleton stride-0x24 @idx+0x88);
   kinds 6/7/8 corner ret1; else ret0. Walk call @0x1404936f3 (edx=[r14+0x38],
   r9=&[rsp+0x30], r8=&[rsp+0x68], [rsp+0x20]=&[rsp+0x34], outs zeroed @36d7/e0).
   vec3_zero_12b @0x140175500 (no .pdata, 12B): {qword @+0x00=0, dword @+0x08=0} ret rcx;
   544 E8 sites / 231 caller fns (NOT convert-exclusive). Convert @0x14017a9a0: 9x cvtsi2ss
   then 3x zero-loop then 9x movss -- dead 36B zero stores, micro-waste only, no patch.
*/

/* 2026-12-09 19:56 UTC (worker B) touched fields -- tick callee closure + prepare drift + playlist stubs.
   No new pw_b_ struct; field notes only.
   vehicle_body_water_terrain_tick @0x14048d5b0: callers=[threaded_tick_task::run @0x14049a1f0] sole;
   callees 22/22 named (see SYMBOLS-B RE-CONFIRMED line). Decompile fails Backward normalization
   (re-confirmed; analyze summary parent ev_7f7f0699...).
   vehicle_body_tick_prepare FUN_14048ce90 (checkpoint-B FUN_ default this session, info
   ev_4ac24d03...; CONFLICTS.md:288 B vehicle_body_tick_prepare vs J vehicle_body_subobj_reset --
   left FUN_ deliberately): param_1=tick subobj {+0x948/+0x94c floats, +0x958..+0x980 qwords,
   +0x988 16-qword transform, +0xa08 16-qword, +0xa88..+0xab4 floats from [+0x910] deref +
   param_6/param_10 trios, output ring {array@+0xab8, cap@+0xac0, head-qword@+0xac4} freed+cleared,
   flag byte @+0x950, water subobj @+0x7c0, gate bytes [+0x614]/ints [+0x68]}. Heavy flag
   DAT_140cef64f==0 forces param_11=1 at entry (light mode runs else-leg +0x7d8/+0x7e8/+0x7ec).
   Walk playlist @0x1404934a0: ring header {entries@[r13], cap@[r13+8], head@[r13+0xc],
   count@[r13+0x10]}; resolve vcall slot36 [rax+0x120] (null->fallback [elem+0x58]+0x60,
   nonnull->ret+0x300); DIV (head+i)%cap @0x1404935aa stays DIV (grower unlocated both arms).
   Null stubs: @0x14008fce0 ret0 (c20000) vs @0x14008fcf0 xor eax,eax;ret (33c0c3, water slot36
   target); return-this @0x1400cb690 mov rax,rcx;ret. Caller ring tick_all @0x14054bb20
   {entries@+0x70, cap@+0x78, head@+0x7c, count@+0x80} DIV @0x14054c6a8 fresh candidate.
*/

/* 2026-12-09 19:58 UTC (worker B) touched fields -- tick_all caller ring grow + steam/logic dispatch census.
   No new pw_b_ struct; field notes only.
   tick_all holder ring {array@+0x70, cap@+0x78, head@+0x7c, count@+0x80} (r13=rcx holder):
   loop count-gated cmp [r13+0x80],0 @0x14054c68d; DIV [r13+0x78] @0x14054c6a8 head load-only;
   tail clear-all free + zero array/cap/head @0x14054c6e2-f3. Grower = vehicle_body_octree_host_ring_sync
   @0x140495270 on elem+0x1218 host ring {array@+0x78, cap@+0x80, head@+0x84, count@+0x88} (elem view):
   shrink gated count<cap/2 && cap>0x20 via ring_realloc_capacity @0x140495423; grow max(2cap,0x20)
   @0x14049552c-53a (r9d floor proven 0x20). Finder FUN_1404bd8e0 (Ghidra-fused 1367 B) params:
   param_1 holder ring {array@*param_1, cap@+8, head@+0xc, count@+0x10}, param_11 = tick_all ring hdr
   (lea [r13+0x70] @0x14054c295 -> [rsp+0x78] @0x14054c2d5). Steam vt base 0x140b03060 slot107=0x14040f3a0
   @0x140b033b8; logic_gate vt base 0x140b75010 slot107=0x1403c72c0 @0x140b75368; sole +0x358 site
   tick_all @0x14054c1b6 (FF /2 disp32 byte census = 1 site binary-wide).
*/

/* 2026-12-09 20:03 UTC (worker B) touched fields -- finder leaf temp ring.
   No new pw_b_ struct; field notes only.
   Temp ring (elem view): header at elem+0x12a8 {array@+0x12a8, cap@+0x12b0,
   head@+0x12b4, count@+0x12b8}; records 12 B {qword pos @+0x00 (from node+0x18),
   dword @+0x08 (from node+0x20)}. Leaf param_1 = elem+0x1218 host, ring band
   param_1+0x90 {array@+0x90, cap@+0x98, head@+0x9c, count@+0xa0} (same object).
   Grower grower_12B @0x1408e5170: verbatim-cap, malloc newcap*12 align 0x10,
   head=0 @0x1408e5235, cap=newcap @0x1408e5258; call sites pass max(2cap,0x20).
   Append DIV ((head-1)+count)%cap @0x140495719 (r8d=cap). Finder drains temp
   ring per elem via host_ring_sync then frees (cap@+0x12b0 gate); head zeroed
   at @0x1404bdccd (qword [rbx+0x9c]=0, rbx=elem+0x1218).
   tick_all holder ring {array@holder+0x70, cap@+0x78, head@+0x7c, count@+0x80}
   (16 B entries {ctx@+0x00, elem@+0x08}): NO store in tick_all body (census
   this session) -- filler callee still open (post-walk callees 54d060/54d990/
   54ae50/e930 candidates).
*/

/* 2026-12-09 20:09 UTC (worker B) touched fields -- holder-ring filler closed (callee discharge).
   No new pw_b_ struct; field notes only.
   Pair ring (tick_all holder, = world+0x4990 tick subobj via sole caller
   @0x1405ee808; header at world+0x4a00): {entries@+0x70, cap@+0x78, head@+0x7c,
   count@+0x80} -- NO writer in tick_all/finder/driver/any direct callee/
   upstream caller (fresh censuses this session); DIV @0x14054c6a8 STAYS DIV.
   tick_connector_pair_link @0x14054d990 (holder rcx): ring {array@+0x28,
   cap@+0x30, head@+0x34, count@+0x38}; elem cross-link field @+0x3d8
   (zeroed iter1, linked plVar[0x7b] on dot hit). vehicle_damage_event_apply
   @0x14054ae50: holder rings @+0x320/+0x4b0/+0x4c8/+0x4e0/+0x4f8; contact
   obj fields {+0x6ec float min-store, +0x400/+0x6f0 sign-flip stores};
   outbound ring hdr {array@+0x18, cap@+0x20, head@+0x24, count@+0x28}.
   54d060 body: template zero-store band [rax+0x18..0x98] on rax=[rbx+0x60]
   (r13=0 source) -- NOT holder. 495e20 @0x140495e20 writes host+0x78 ring
   {entries@+0x78, cap@+0x80, head@+0x84, count@+0x88} solely (J:647 concurs).
   Finder @0x1404bd8e0 param_11 descriptor = through-arg (stack slot forwarded
   to driver @0x14049be30, never derefed as header in either body).
*/

/* 2026-12-09 20:13 UTC (worker B) touched fields -- submit discharge + 54d060 spray identity.
   No new pw_b_ struct; field notes only.
   vehicle_body_tick_submit_all @0x1404bd460: param_1 body ptr-ring {array@*param_1,
   cap@+8, head@+0xc, count@+0x10} (DIV [r14+8] @0x1404bd512); per body gate
   [body+0x718]!=0; matrix floats body+0x2c8..0x304 -> matrix4_mul_compose
   @0x1404bd64e; flow floats body+0x14d0..0x14d8 ([body+0x14b8]==0 leg);
   task ptr @body+0x14b0 (0x110 alloc, vt threaded_tick_task @0x140b4c7f0).
   Sole site world_tick_all_systems @0x1405ebee3: rcx=[rcx+8] enter elem
   (gates [rcx+0x10]==5, [rax+0x10]!=0, byte[rcx]==0), rdx=[r15+0x178] queue,
   stack r13-fields incl [rsp+0x30]=[rcx+0x190].
   tick_spray_proximity_update @0x14054d060: param_2 ring {array@*param_2,
   cap@+8, head@+0xc, count@+0x10} (DIV [r14+8] x4); elem {flags@+0x24,
   active byte@+0x34, pos doubles @+0/+8/+0x10, radius floats @+0x18/+0x1c/+0x20,
   int key @+0x28 (pdVar+5), subobj ptrs [8]@+0x40, [10]@+0x50, [12]@+0x60,
   [13]@+0x68}; subobj spray-state {+0x18 array ptr, +0x20 dword, +0x28..0x40
   tail zeros, +0x235 byte, +0x2c float, +0x40 float}; 0x98-B zero band on
   [rbx+0x60] subobj +0x18..0x98 (Gate-A/no-pair leg); best-pair 0x84 copy
   [best+0x58]+0x18..0x94 -> [own+0x60]+0x18..0x94. Call site tick_all
   @0x14054c717: rdx=[rbp+0x50] = tick_all caller stack arg spilled @0x14054bc0d
   from [rbp+0x220] (rbp=lea[rax-0x198] @0x14054bb2f), rcx stale stamp (rsi).
   Pair-ring holder+0x70 (world+0x4a00): filler hunt CLOSED this session --
   bd460 discharges the last pre-tick_all upstream suspect; no writer exists
   in any executed-before-tick_all callee. DIV @0x14054c6a8 STAYS DIV.
*/

/* 2026-12-09 20:12 UTC (worker B) touched fields -- world callees + singleton.
   No new pw_b_ struct; field notes only.
   world_tick_all_systems @0x1405ebd20 segment <tick_all @0x1405eeacc>:
   holder = world+0x4990 (lea rsi @0x1405ee808); holder body ring
   {array@holder+0x328?, cap@+0x328 DIV @0x1405ebe2c/@ed734/@ed9d8,
   head@+0x32c, count@+0x330} iterated inline x3 (r15/r8/r10 bases).
   Pair ring holder+0x70 (world+0x4a00): ZERO stores in body; ring_realloc
   x8 on other objects ([rdi+8]/[rdi+0x18]/[r15+0x18]/[rbp-0x70] temp/
   [r14+0x18]/[rsi+0x18]); sole band store [rdi+0x74] rand-jitter timer
   @0x1405ec6be (rdi = per-object ctx {+0x61 gate byte, +0x68 float,
   +0x74 dword timer, +0x90 qword}).
   Stack-pack holder callees (pre-tick_all): 0x1405e4b00 @0x1405ec52a
   (ring @r13+0x78 array/+0x80 cap/+0x84 head/+0x88 count, r13 provenance
   OPEN), 0x140563f40 @0x1405ec5a8 (band-zero, discharged), 0x140594680
   @0x1405ee39e (rdi-ring stores [rdi+0x70]/[rdi+0x78], rdi==holder OPEN).
   Singleton getter @0x140296940: MSVC magic static -> &DAT_140d06810,
   init word DAT_140d0102c, ctor FUN_1402963c0 (unread), dtor FUN_140a95f50.
   Centroid walk @0x140946590 (user_defined): accum {x@+0,y@+8,z@+0x10
   doubles, weight float @+0x18}; node {center doubles @param_3[0xf..0x11],
   half-extent float @+0x12 qword-scaled, weight float @+0x13}.
*/

/* 2026-12-09 20:16 UTC (worker B) touched fields -- pair-ring hunt closed (e4b00/94680 identities) + singleton ctor.
   No new pw_b_ struct; field notes only.
   e4b00 ring object (arg5, worldtick==holder): {array@+0x78, cap@+0x80 (DIV @0x1405e4e42),
   head@+0x84, count@+0x88} -> holder+0x80/+0x88/+0x8c/+0x90 (neighbour of pair ring
   {array@+0x70, cap@+0x78, head@+0x7c, count@+0x80} = world+0x4a00). Records 0xA0 stride,
   float @record+0x44. Holder body ring {array@+0x320, cap@+0x328, head@+0x32c, count@+0x330}
   read by BOTH e4b00 ([holder+0x330]) and 94680 ([r10+0x320..0x330] lookup).
   94680 arg1 ring (world+0x5ff8): {array@*rsi, cap@+8, head@+0xc, count@+0x10};
   records 0x80 {id@+0x00, flags@+0x08, pos dbl @+0x10/+0x18/+0x20, vel dbl @+0x28/+0x30/+0x38,
   attach ptrs @+0x68(freed)/+0x70/+0x78 (per-record slots, NOT header)}.
   Singleton DAT_140d06810 (tile-defaults config): seed dwords @+0x48..+0x58
   (0x101/0x1000000/0x1000101/30000/0x1000000), sub-init @+0x5c, byte @+0x108=1;
   per-island blocks seed flags + tile XML paths (island12/arid_island_5_14/island_15/
   arid_island_26_14/island_43_multiplayer_base). Getter TLS: gs:[0x58] slot + init word
   DAT_140d0102c; dtor frees 2 globals via 0x1409b6ac0.
*/

/* 2026-12-09 20:20 UTC (worker B) touched fields -- world 18 closed + heightfield lock pairs + tick water surface.
   No new pw_b_ struct; field notes only.
   Heightfield object (param_1 of get/add): {+0x00 = chunk count dword (param_1[0]),
   +0x60 = grid A ptr (param_1[0x18] qword-indexed), +0x64 = grid B ptr (param_1[0x19]),
   +0x78 = _Mtx (param_1+0x1e dwords; lock @get 0x140312ac9 / unlock @0x140312c74),
   +0xc8 = deformation ring {array@+0xc8 (param_1+0x32), cap@+0xd0 (param_1[0x34]),
   head@+0xd4 (param_1[0x35]), count@+0xd8 (param_1[0x36])} records 0x14
   {ix@+0x00, iz@+0x04, delta@+0x08, height@+0x0c, stamp@+0x10} (grower 0x1408e3c40, max(2cap,0x20))}.
   Height grids: 256x256 floats; chunk select ((z>>3)*0x20+(x>>3)) < count ? B : A; cell (z*0x100+x).
   Tick body rings (vehicle_body_water_terrain_tick): {[rsi+0x838] cap x5 DIVs, [rsi+0x850] cap x6 DIVs}
   -- growers unwindowed, DIVs stay until quoted.
   Water admission node: {center doubles @node[0xf..0x11], half-extent float @node+0x12,
   weight float @node+0x13} (per 20:12 centroid note, re-confirmed in admission pseudo);
   apply slot arrays: weights float @node+0x98[58], positions @node+0x188[58] vec3.
   World tail callees (20:20): 0x14095e8d0 _Mtx_lock thunk (7B) -> mtx_do_lock 0x14095e6d0;
   0x1409d9728 floor; 0x1409db3e4 (159B); 0x1408cb920/ce2d0/de210/e7a70/eb510/ec420/927280 generic helpers.
*/

/* 2026-12-09 20:25 UTC session (worker-B): tick working rings + output ring +
   heightfield layer-select fields (touched fields only, no new pw_b_ struct).
   EVIDENCE: vehicle_body_water_terrain_tick @0x14048d5b0 (info ev_a9bac124...;
   worker-B/tickrings_20261209.txt band census + tickrings3 grow windows);
   ctor cluster @0x1403176a0 (callers ev_49757813...; tickrings4 full body);
   hf get parent ev_b0b05c5b... / add parent ev_fae29c66... + tail ev_efd4e8ac...
   Tick-state object (rsi=rcx in tick): ptr-ring B {array@+0x830, cap@+0x838,
   head@+0x83c, count@+0x840} and ptr-ring A {array@+0x848, cap@+0x850,
   head@+0x854, count@+0x858} are READ-ONLY in tick (zero stores/leas in the
   1600-insn union; DIVs gated count!=0 @0x14048dda3/@0x14048e129); born zero in
   FUN_1403176a0 ([+0x830]=0 @0x140317b85, [+0x838]=0 @b8c, [+0x850]=0 @b92,
   [+0x858]=0 @b99; heads [+0x83c]/[+0x854] in unquoted gap -- residual).
   Output ring (tick-local append target): header at tick-state+0xab8
   {array@+0xab8, cap@+0xac0, head@+0xac4, count@[+0xac8 via hdr+0x10]}, 0x30-byte
   records (6 doubles), grown via ring30_realloc_capacity @0x1408e5280 with
   call-site max(2cap,0x20) idioms @0x14048d906-d918 (grow1, rbx) and
   @0x14048e0af-bd (grow2, rdi re-lease @0x14048dfe3); append DIVs @d932/@e0d7
   mask-eligible (standing terms). Prepare FUN_14048ce90 frees+zeroes this
   ring per tick (+0x948..+0xac4 writes quoted; ZERO +0x830..0x860 stores).
   Heightfield object (param_1 uint-indexed): count@+0x00 (committed chunk
   count), layer table ptrs at +0x04+(idx*4), current layer index @+0x60
   (uint idx 0x18), previous layer index @+0x64 (uint idx 0x19), deformation
   ring header @+0xc8 {array@+0xc8, cap@+0xd0, head@+0xd4, count@+0xd8} (0x14
   records), mutex @+0x78. Select per access: chunk=((z>>3)*0x20+(x>>3));
   chunk<count ? previous : current. Swap writer open (tile-streaming). */
typedef struct pw_b_tick_working_rings_touched {
    uint8_t  pad_000[0x830];
    void    *ring_b_array_830;   /* +0x830 ptr-ring B (read-only in tick; born zero in ctor 176a0) */
    uint32_t ring_b_cap_838;     /* +0x838 DIV modulus x5 in tick */
    uint32_t ring_b_head_83c;    /* +0x83c head (load-only in tick) */
    uint32_t ring_b_count_840;   /* +0x840 gate (cmp!=0 @0x14048e129) */
    uint8_t  pad_844[4];
    void    *ring_a_array_848;   /* +0x848 ptr-ring A (read-only in tick; born zero) */
    uint32_t ring_a_cap_850;     /* +0x850 DIV modulus x6 in tick */
    uint32_t ring_a_head_854;    /* +0x854 head (load-only in tick) */
    uint32_t ring_a_count_858;   /* +0x858 gate (cmp!=0 @0x14048dda3) */
    uint8_t  pad_85c[0xab8 - 0x85c];
    void    *out_array_ab8;      /* +0xab8 output ring (0x30 records; grow1 rbx / grow2 rdi) */
    uint32_t out_cap_ac0;        /* +0xac0 (prepare frees+zeroes per tick) */
    uint32_t out_head_ac4;       /* +0xac4 (hdr+0xc) */
    uint32_t out_count_ac8;      /* +0xac8 (hdr+0x10) */
} pw_b_tick_working_rings_touched;

typedef struct pw_b_heightfield_select_touched {
    uint32_t chunk_count_000;        /* +0x000 committed chunk count (select boundary) */
    void    *layer_table_004;        /* +0x004 layer ptr table (idx+1)*4 addressing */
    uint8_t  pad_008[0x60 - 0x8];
    int32_t  current_layer_060;      /* +0x060 uint idx 0x18: streaming (<count==false) layer */
    int32_t  previous_layer_064;     /* +0x064 uint idx 0x19: committed (chunk<count) layer */
    uint8_t  pad_068[0x78 - 0x68];
    uint8_t  mutex_078[8];           /* +0x078 _Mtx (get/add lock pairs) */
    uint8_t  pad_080[0xc8 - 0x80];
    void    *defring_array_c8;       /* +0xc8 deformation ring (0x14 records) */
    uint32_t defring_cap_d0;         /* +0xd0 */
    uint32_t defring_head_d4;        /* +0xd4 */
    uint32_t defring_count_d8;       /* +0xd8 */
} pw_b_heightfield_select_touched;

/* 2026-12-09 20:28: tick working-band + heightfield layer fields. On the
   vehicle DEFINITION object (0x2d10, ctor_reset @0x140318310) the band
   tick reads as two ptr-rings is float physics params + reset qwords:
   +0x830 array qword (ctor zero @0x140317b85; reset [0x834]=0 @0x1403186f4
   covers 0x834..0x83b), +0x838 d = 0 (ctor @b8c), +0x83c d = 1.0f bits
   (reset @0x140318735), +0x840 d = 1.0f (reset @73f), +0x844 d = 100.0f
   (reset @749), +0x848 q = 1000.0f bits in lo dword (reset @753),
   +0x84c q = 1.0f bits (reset @75d), +0x850 q = untouched (0 from ctor
   @b92 array A -- wait: ctor @0x140317b92 writes [rdi+0x850]=rsi=0;
   reset does not store +0x850), +0x854 q = 0 (reset @6fb), +0x858 d = 0
   (ctor @b99), +0x85c = 0 (reset @768). Tick gates count!=0 (+0x858 /
   +0x840) before every DIV by cap (+0x850 / +0x838). No writer anywhere
   (binary census 911 band hits, 2,703,227 insns). */
typedef struct pw_b_def_tick_band_touched {
    void    *array_b_830;      /* +0x830 */
    uint32_t cap_b_838;        /* +0x838 (ctor 0; reset qword 0x834 covers) */
    float    param_83c;        /* +0x83c = 1.0f bits after reset */
    float    param_840;        /* +0x840 = 1.0f bits after reset (tick count gate) */
    float    param_844;        /* +0x844 = 100.0f */
    float    array_a_lo_848;   /* +0x848 lo = 1000.0f bits */
    float    param_84c;        /* +0x84c qword 1.0f bits */
    void    *cap_a_850;        /* +0x850 (ctor 0; reset leaves) */
    uint32_t head_a_854;       /* +0x854 (reset qword 0 covers) */
    uint32_t count_a_858;      /* +0x858 (ctor 0; tick gate) */
    uint32_t field_85c;        /* +0x85c = 0 after reset */
} pw_b_def_tick_band_touched;

/* Heightfield object (tick param_1; get @0x140312a90 / add @0x140312ca0 /
   commit_swap @0x140313370). Layer indices: +0x60 [0x18] current, +0x64
   [0x19] previous (defaults oil src=0/dst=1 via serde @0x140312750);
   +0x68 [0x1a] tex src, +0x6c [0x1b] tex dst, +0x70 [0x1c] tex active index,
   +0x00 pending counter (commit at >=0x400 then reset+swap+memset 0x40000),
   +0x74 [0x1d] regen flag, +0x04.. layer ptr table ((idx+1)*4), ring @+0xc8
   {array@0xc8, cap@0xd0, head@0xd4, count@0xd8} 0x14-record deformation ring
   (grower 0x1408e3c40). Chunk select per access: chunk<count ? previous : current. */
typedef struct pw_b_heightfield_layers_touched {
    uint32_t pending_000;      /* +0x00 commit counter */
    uint32_t layer_cur_060;    /* +0x60 [0x18] */
    uint32_t layer_prev_064;   /* +0x64 [0x19] */
    uint32_t tex_src_068;      /* +0x68 [0x1a] */
    uint32_t tex_dst_06c;      /* +0x6c [0x1b] */
    uint32_t tex_act_070;      /* +0x70 [0x1c] */
    uint32_t regen_flag_074;   /* +0x74 [0x1d] */
} pw_b_heightfield_layers_touched;

/* 2026-12-09 20:28 CORRECTION: the +0x830 band above (pw_b_def_tick_band_touched)
   belongs to the vehicle DEFINITION object (reset @0x140318310 float stamps).
   The TICK working rings live on the tick-state subobject at body+0x738
   (vehicle_body_tick_state_ctor @0x14049aa70): two ptr-rings
   {array@+0x830, cap@+0x838, head@+0x83c, count@+0x840} and
   {array@+0x848, cap@+0x850, head@+0x854, count@+0x858}, ALL born zero via
   aliased qword stores (lea[rsi+0x830]/[rsi+0x848] + [rax]/[rax+8]/[rax+0x10]
   @0x14049ae28-46). No float constants; no writer binary-wide. */
typedef struct pw_b_tick_working_rings_touched {
    void    *array_b_830;      /* +0x830 */
    uint32_t cap_b_838;        /* +0x838 (qword zero covers cap+head) */
    uint32_t head_b_83c;       /* +0x83c */
    uint32_t count_b_840;      /* +0x840 (tick gate cmp!=0 @0x14048e129) */
    void    *array_a_848;      /* +0x848 */
    uint32_t cap_a_850;        /* +0x850 (qword zero covers cap+head) */
    uint32_t head_a_854;       /* +0x854 */
    uint32_t count_a_858;      /* +0x858 (tick gate @0x14048dda3) */
} pw_b_tick_working_rings_touched;

/* 2026-12-09 21:10: heightfield regen flag lifecycle + tick cleared-scratch headers.
   [hf+0x74] (dword idx 0x1d) request byte: set=1 only at world-init
   (@0x1405e73f4 beside mutex init, @0x1405e7edd after layer memsets),
   tested in commit @0x1403133b3, cleared by regen itself @0x1403143d4.
   Tick-state +0x8c0/+0x8d8/+0x8f0 headers are CLEAR-ONLY in tick
   (free+zero under [rsi+0x950]!=0 gate @0x14048d6e3-ea; clears
   @0x14048d6f0-71a/@713-73e/@746-76c, heads at +0x8cc/+0x8e4/+0x8fc zeroed
   by tail stores); no grower, no consumer DIV located; +0x920 dead
   (prepare read @0x14048d48e only). Tick RingA/B pw_b_tick_working_rings_*
   basis CORRECTED: filled by builder 0x140489520 lea appends
   (grow max(2cap,0x20) @a6e-a80/@abff-ac11/@c01b-c02d) -- 20:28
   "no writer" gloss superseded; 15 DIVs mask-eligible. */
typedef struct pw_b_heightfield_regen_flag_touched {
    uint8_t  regen_request_074;   /* +0x74 [0x1d]: world-init=1, commit-tested, regen-cleared */
} pw_b_heightfield_regen_flag_touched;

typedef struct pw_b_tick_cleared_scratch_touched {
    void    *array_8c0;        /* +0x8c0 tick free+zero only (gate [self+0x950]!=0) */
    uint32_t cap_8c8;          /* +0x8c8 */
    uint32_t head_8cc;         /* +0x8cc (tail store [r12+0xc]=0 @0x14048d71a) */
    uint32_t count_8d0;        /* +0x8d0 (overlap; zeroed via tail stores) */
    void    *array_8d8;        /* +0x8d8 */
    uint32_t cap_8e0;          /* +0x8e0 */
    uint32_t head_8e4;         /* +0x8e4 ([r13+0xc]=0 @0x14048d73e) */
    void    *array_8f0;        /* +0x8f0 */
    uint32_t cap_8f8;          /* +0x8f8 */
    uint32_t head_8fc;         /* +0x8fc ([rsi+0x8fc]=0 @0x14048d76c) */
    void    *field_920;        /* +0x920 prepare-only read @0x14048d48e; no writer located */
    uint8_t  clear_gate_950;   /* +0x950 byte: 0 skips the three clears (je @0x14048e107) */
} pw_b_tick_cleared_scratch_touched;

/* 2026-12-09 21:11: blend-value subobject (tick accessor receiver, elem+0x30).
   Subobject at element+0x30: 13 selector floats @+0x0c..+0x3c (absolute
   elem+0x3c..+0x6c), [subobj+0x40] enable float (<=0 fast-out in
   edaf0/edb70, ==20.0f default at RingA init [+0x74] bits 0x41a00000),
   [subobj+0x8] position float (ed970 <=8.0f branch; 16.0f default [+0x114]),
   [subobj+0x38]=2 (byte [+0x124]); vftable c_math_blend_value<float> at
   elem+0xf8 [param_1[0x1f]]. Selector masks (counter-indexed jump tables,
   0xd entries): a_eval add idx {0,1,2,5,6,8,9}, b_eval add idx {0,1,2,7,8,9}. */
typedef struct pw_b_blend_value_subobj_touched {
    float    selector_floats_00c[13]; /* +0x0c..+0x3c (masked sums) */
    float    enable_040;              /* +0x40 gate (<=0 -> 0.0f fast-out) */
    float    pos_008;                 /* +0x08 (ed970: <=8.0f -> [0x40]) */
    uint8_t  field_038;               /* +0x38 byte = 2 (RingA init) */
} pw_b_blend_value_subobj_touched;

/* 2026-12-09 21:14 UTC session (worker B): terrain env ctx + tick RingB elem layouts from the remaining-callee closures. */
typedef struct pw_b_terrain_env_ctx_touched {
    /* Shared ctx for terrain_flow_sample_alt @0x1402c3af0 / terrain_flow_sample_b
       @0x1402c3be0 / terrain_point_environment_sample @0x1402c3d40 /
       terrain_wind_height_sample_a @0x1402bdfd0 (same ctx family, rcx passthrough):
       +0x06 ushort gridN (polar remap wrap divisor, % sites),
       +0x78 ptr max-blend ring array (160B elems), +0x80 dword cap,
       +0x84 dword head, +0x88 dword count (2c3d40 flag-leg loop),
       +0x90/+0x98/+0xa0 dword tail floats copied to out[+8]/[+4]/[+0x10],
       +0xa8 dword -> out[+0xc] (singleton-bit gated),
       +0xac/+0xb0/+0xb4 float remap params (a4/a5/a6),
       huge offsets (2bdfd0 wind ctx): +0xb3bbc/+0xb3bc0 double origin x/z,
       +0xb3bc4 float enable, +0xb3bd8 int clock base, +0xb3bdc int mode,
       +0xb3be0 float angle table[512]. Grower for +0x78 ring unlocated. */
    uint16_t grid_n_006;              /* +0x06 polar wrap divisor */
    void *ring_array_078;             /* +0x78 160B-elem max-blend ring */
    uint32_t ring_cap_080;            /* +0x80 divisor @0x1402c3e8f */
    uint32_t ring_head_084;           /* +0x84 */
    uint32_t ring_count_088;          /* +0x88 loop bound */
    float remap_a_0ac;                /* +0xac */
    float remap_b_0b0;                /* +0xb0 */
    float remap_c_0b4;                /* +0xb4 */
} pw_b_terrain_env_ctx_touched;

typedef struct pw_b_tick_ringB_elem_touched {
    /* Builder RingB elem (0xb8 alloc @0x14048ab5d, init @0x14048ab6c-ec):
       zero qwords +0x00..+0x58 (embedded vec3 hdr {+0x18,+0x20,+0x28}),
       +0x60/+0x68 qword pair zero, 4x12B vec3-zero @+0x70..+0x9f via
       0x140175500 @0x14048abc3, tail +0xa0/+0xa8 qwords, +0xb0 dword, +0xb4 byte.
       NO vftable stamp (plain data elem; RingA 0x128 elem differs). */
    uint64_t zero_000_058[12];        /* +0x00..+0x58 zero qwords */
    uint64_t pair_060_068[2];         /* +0x60..+0x6f */
    uint8_t  vec3_zero_070[48];       /* +0x70..+0x9f (4x 12B @175500) */
    uint64_t tail_0a0_0a8[2];         /* +0xa0..+0xaf */
    uint8_t  field_0b4;               /* +0xb4 byte = 0 */
} pw_b_tick_ringB_elem_touched;

/* Env-ctx (terrain environment object; embedded at world+0xbade8 via
   2c2d20 rcx @0x1405ecd5a, [rsi+0xb5050] @0x1405f6b3a, tick [rbp+8] for
   flow/wind legs; wind subobjects at world+0x68a0 / [rsi+0x200] /
   rcx+0x4040 / [rdi+0xae0]). Touched fields only (21:25 census):
   +0x06 gridN u16 (polar remap), +0x78 array / +0x80 cap / +0x84 head /
   +0x88 count 160B ring (grower ring160_realloc_capacity @0x1408e98f0,
   max(2cap,0x20) / cap/2; head load-only), +0x90..+0xa8 float pairs
   (lerped by 2c2d20), +0xac/+0xb0/+0xb4 float triplet refreshed per
   2c2d20 call (clock-derived), +0xb3bbc/+0xb3bc0 wind center floats,
   +0xb3bc4 enable, +0xb3bc8 cap, +0xb3bd0 countdown, +0xb3bd4 state,
   +0xb3bdc mode (read-only; default 0), +0xb3be0 512-float angle
   table (read-only in all windowed bodies), +0xc010..+0xc01c smoothing
   pairs, +0xc038 grid records (0x70 stride), +0x7f8b4 tick echo,
   +0x7f8b8 6-slot submit ring (2befe0), +0x34180 mutex (2ba7d0). */
typedef struct pw_b_env_ctx_touched {
    uint8_t  pad_000[0x06];
    uint16_t gridn_006;         /* +0x006 polar-remap grid dim */
    uint8_t  pad_008[0x78 - 0x08];
    void    *ring_array_078;    /* +0x078 160B elems */
    uint32_t ring_cap_080;      /* +0x080 pow2-or-0 */
    uint32_t ring_head_084;     /* +0x084 load-only in readers */
    uint32_t ring_count_088;    /* +0x088 */
    uint8_t  pad_08c[0x90 - 0x8c];
    float    float_pair_090[6]; /* +0x090..+0xa7 lerped pairs */
    float    float_ac_0ac;      /* +0x0ac clock-degree frac */
    float    float_b0_0b0;      /* +0x0b0 sin-derived */
    float    float_b4_0b4;      /* +0xb4 sin-derived */
    uint8_t  pad_0b8[0xb3ac8 - 0xb8];
    /* NOTE: wind island at +0xb3bbc.. spans ~0xb3e0 beyond the first
       0xb8 bytes; only offsets named. Total extent >= 0xb3e0+0x800
       (512 floats) + grid at +0xc038 -- object is the world subobject,
       not a standalone alloc in windowed code. */
} pw_b_env_ctx_touched;

/* 160B env-ring element (touched fields; 2c3d40 + 2c2d20 windows):
   +0x18/+0x20 world-pos doubles (call point), +0x38 active byte,
   +0x3c strength float, +0x4c radius float, +0x58 subobj ptr
   (8ec420-managed, freed on erase), +0x68 subobj ptr, +0x70 dword
   (free gate). Full 0xa0 layout NOT recovered. */
typedef struct pw_b_env_ring_elem160_touched {
    uint8_t  pad_000[0x18];
    double   pos_x_018;         /* +0x018 */
    uint8_t  pad_020[0x28 - 0x20];
    double   pos_z_028;         /* +0x028 (second dist leg @0x1402c3ebf) */
    uint8_t  pad_030[0x38 - 0x30];
    uint8_t  active_038;        /* +0x038 !=0 alive */
    uint8_t  pad_039[0x3c - 0x39];
    float    strength_03c;      /* +0x03c threshold vs 0 */
    uint8_t  pad_040[0x4c - 0x40];
    float    radius_04c;        /* +0x04c dist divisor */
    uint8_t  pad_050[0x58 - 0x50];
    void    *subobj_058;        /* +0x058 refcounted subobj */
    uint8_t  pad_060[0x68 - 0x60];
    void    *subobj_068;        /* +0x068 freed on erase */
    uint32_t field_070;         /* +0x070 !=0 gate for free */
    uint8_t  pad_074[0xa0 - 0x74];
} pw_b_env_ring_elem160_touched;

/* Worker-B 2026-12-09 (envappend): env-ctx ring append helper -- the env
 * ring's own append site (21:25 open residual closed). slot_array160_append_
 * init_env @0x1408d07f0 (215 B) grows via ring160_realloc_capacity
 * @0x1408e98f0 (max(2cap,0x20), count==cap guard), count++ [ring+0x10],
 * slot=((head-1)+count)%cap (head load-only), 160B entry init:
 *   +0x38 byte=1 (active), +0x40 float-bits 0x43340000 (180.0f),
 *   +0x44 qword-bits 0x3f800000 (1.0f), +0x4c float-bits 0x453b8000
 *   (3000.0f radius), +0x58 str16 zero-len/cap, +0x30 10.0f bits,
 *   +0x34 30.0f bits; all other qwords 0.
 * Callers: env_ctx_add_emitter_entry @0x1402c2b20 (rcx=ctx+0x78 @0x1402c2b3a,
 * then writes pos doubles into elem+0x18/+0x20/+0x28) + 0x140900150 x2.
 * Sibling push-back helpers (0x1408b3640, 0x1408ba2b0, 0x1408d0cc0) share
 * the grower but are NOT env-ring appenders (tile/history/addon callers).
 * Tick-state cleared-scratch headers @body+0x738 subobj +0x8c0/+0x8d8/+0x8f0:
 * freed+zeroed per tick under [tick+0x950]!=0 gate (@0x14048d6e3); no DIV
 * by their caps exists in tick (int DIV census this session: [+0x850]x6,
 * [+0x838]x9, [+0x20]x1, r8d x3 only). +0x920 prepare-read-only. */
/* Worker-B 2026-12-09 21:33: env emitter probe + raycast hit record +
 * executor case map (touched fields only).
 * env_ctx_find_free_slot_and_add_emitter @0x1407802a0: holder_rcx is a
 * pointer to the sim* slot; *holder+0x64d0 = physics wrapper (raycast
 * rcx), *holder+0xbade8 = env-ctx (2b20 rcx). Probe seg: {x,3000.0,z}
 * top / {x,0,z} bottom (3000.0 const [0x140bb4978]); pos[1] rewritten
 * to first free hit's y (0.0 default on miss) BEFORE the unconditional
 * env_ctx_add_emitter_entry append.
 * physics_raycast_all_hits_sorted @0x1401a41b0: out ring = T24 records
 * {+0x00 obj ptr (hit+0x1f8), +0x08/+0x10/+0x18 point doubles,
 * +0x20/+0x24/+0x28 normal floats, +0x2c dist2 float}; world =
 * *(wrapper+0x20) btSoftRigidDynamicsWorld; vcall+0x38 = rayTestAll.
 * Sim-core executor case map (0x1407b6060): switch table 0x1407b9208,
 * types 0..0x42; nested-ring cases 0x32/0x33/0x34, marker cases
 * 0x36/0x37, sim+0x3b30 cases 0x3f/0x40/0x41 (see PROGRESS-B 21:33).
 */
typedef struct pw_b_raycast_hit_record_touched {
    void    *hit_object_000;   /* +0x000 *(hit+0x1f8) */
    double   point_008[3];     /* +0x008 interpolated hit point */
    float    normal_020[3];    /* +0x020 hit normal */
    float    dist2_02c;        /* +0x02c squared distance (sort key) */
} pw_b_raycast_hit_record_touched;

typedef struct pw_b_env_emitter_probe_touched {
    double   seg_top_000[3];   /* +0x000 {pos.x, 3000.0, pos.z} */
    double   seg_bot_018[3];   /* +0x018 {pos.x, 0, pos.z} (ray seg pair) */
    double   pos_y_008;        /* +0x008 pos[1] rewritten from first free hit */
} pw_b_env_emitter_probe_touched;

/* Worker-B 2026-12-09 21:36: wheel_advanced slot107 raycast windows (touched
 * fields only). c_scene_vehicle_component_wheel_advanced::slot107_height_apply
 * @0x1403aca40 (vt 0x140b8de58 slot107=+0x358, qword read this session).
 * Gates: [this+0x08] mode (head @0x1403acb13; !=0 clears [this+0x450] +
 * lane float), [this+0x408] latch -> [this+0x450] (@ada-e1), [this+0x428]
 * angle clamp01 (forced 1.0f when latch==0), [this+0x462] seat-enable
 * (cmp @0x1403acb47; ==0 je 0x1403af3f6 skips BOTH raycasts; tail reads
 * [this+0x460]/[this+0x454]/[this+0x458] only). Caller ring (stack temp at
 * [rbp-0x28], freed/reused between the two sites): {array@[rbp-0x28],
 * cap@[rbp-0x20], head@[rbp-0x1c], count@[rbp-0x18]} 0x30 records
 * (pw_b_raycast_hit_record_touched); site2 prelude frees via FUN_1409b6ac0
 * when cap!=0 (@0x1403ad85c-868) then zeroes. Scan DIVs (int, census=4 in
 * fn): div r8d @0x1403ad5c9/@69b/@8ba/@991 with r8d=[rbp-0x20] (ring cap,
 * ring30-grown verbatim -- standing mask terms, NOT joined). Per-hit gates
 * (site1 r14-tested / site2 zero-tested): [elem+0xc0], [obj+0x10],
 * vcall+0x140, [obj+0x00]==2, elem-obj, [this+0x390] self-skip,
 * [elem+0xb8]. Accept writes hit point doubles -> [rbp-0x58/60/68],
 * dist2 [elem+0x2c] -> [rsp+0x74] (site2 gate: comiss @0x1403ad9a1).
 * Rate: slot107 via tick_all_vehicle_components call [r10+0x358] @0x14054c1b6
 * <- world_tick @0x1405eeacc = per-tick per wheel_advanced component. */

/* Worker-B 2026-12-09 21:37+: wheel_advanced slot107 TAIL views (touched
 * fields only). slot107 tail @0x1403ad9c5..0x1403af597: [this+0x390] =
 * shape owner (3 disp-0x390 hits: scan gates @660/956 + tail load @0xf0a1);
 * pose apply = memcpy 0x80 into [shape+0x18] (@0x1403af0b9) then
 * physics_pose_apply_push_set_transform @0x1401a6b20 (0x90 event node,
 * ring @owner+0x30 {array+0x30,cap+0x38,head+0x3c,count+0x40});
 * hinge push @0x1401a8d80 (0x110 node) heavy-gated via byte [0x140cef64f]
 * (@0x1403af10d cmp / je @114). Tail int DIVs=0; backward jumps=6 all
 * fixed-count (4x4 copy, 3x vec3-zero x2, 2 merge jumps @2d9/2f6).
 * Presence tail: 0x140290e40 @0x1403af1b5 + 0x14028ff10 @0x1403af1f4
 * (owner+0x68 heightfield ptr gated; stores +0x70/+0x74/+0x78..0xf8);
 * slot-node alloc 0x140308c50 @0x1403af22b -> [this+0x710] holder.
 * Seat-skip tail @0x1403af3f6: [this+0x460]/[+0x454]/[+0x458] only. */
typedef struct pw_b_wheel_slot107_tail_touched {
    void    *shape_owner_390;   /* +0x390 [this+0x390] pose-apply shape */
    void    *joint_398;         /* +0x398 [this+0x398] hinge joint (hinge-push rdx) */
    float    latch_450;         /* +0x450 mode-lane latch (head-gated) */
    float    susp_454;          /* +0x454 suspension integrator state */
    float    susp_vel_458;      /* +0x458 suspension velocity (divss 25.0f lane) */
    uint8_t  seat_enable_462;   /* +0x462 seat gate (0 -> skip both raycasts+tail) */
    void    *holder_710;        /* +0x710 slot-node holder (308c50/eb510/ce2d0) */
    float    out_808;           /* +0x808 output lane ([+0x58]+0x2b0 / [+0x3d4]) */
    uint8_t  scale_flag_80c;    /* +0x80c scale-getter gate byte */
    int32_t  scale_mode_814;    /* +0x814 scale mode (0/1/2 -> 1.0/0.1875/0.125) */
} pw_b_wheel_slot107_tail_touched;

/* Worker-B 2026-12-09 22:00+: slot108 sibling tails (touched fields only).
 * multibody slot108 0x14035a240 tail: presence 0x140290e40 @0x14035af46
 * (owner = rdi, mode dword [+0x70]=0/3 lane @f66/f6f gated on [+0x74]),
 * then 0x14028ff10 @0x14035af9b with quad writes [+0x78]=xmm9,+0x80=xmm10,
 * +0x88=xmm6 (movsd @f79/f83/f90), then gated ring40 0x1408cb640 @0x14035b004
 * (gate [rcx+0x390]!=0 && [rbx+0x380]!=0 && [rbx+0x388]!=0; record
 * {[rbx+0x390],[rbx+0x398],[rbx+0x3a0],([*[rbx+0x380]+0x14]*[rbx+0x3a8])^2}
 * @b009-b046). No slot-node 0x140308c50, no damage 0x1403050c0, no
 * pose/hinge event pushes in the whole body (linear census: 27 direct
 * calls, 0 int DIVs, 0 backward jumps).
 * force_emitter slot108 0x140341530: L1 bit-count loop @0x140341810-825
 * (bound r8d=[rdi+0x264] emitter count; mask [rdi+0x304]; edx=result count),
 * L2 interpolation loop @0x1403425b0-6a2 (bound r15d = table size from
 * 0x140340570 stack fill [rbp-0x20..-0x68]; per-iter: gated 290e40 @64c +
 * unconditional 28ff10 @68d; stride rbx+0x100, r14+4). Then two gated
 * ring40 appends @0x1403426da/@7ec (records {[+0x4d0..e0],(...)} /
 * {[+0x3d0..e0],(...)} quad-square tails @820-82e) + fixed presence
 * 290e40 @769 / frac 28ff10 @7c1 + re-entry frac @a14 after epilogue
 * @0x1403428be (shared @89b; re-entry @8bf jmp @a19). No slot-node, no
 * damage, no pose/hinge in either sibling; int DIVs=0 in both bodies.
 * Presence/frac callees are the family-standard O(1) helpers
 * (0x140290e40 / 0x14028ff10; cf G SYMBOLS-G:2206 for 28ff10 body). */
typedef struct pw_b_slot108_tails_touched {
    int32_t  mode_70;        /* +0x70/+0x74 mode pair (multibody: [rdi+0x70] write; force: presence-block base [rbx-0x70]) */
    int32_t  force_mask_304; /* +0x304 force-emitter L1 bitmask */
    int32_t  force_count_264;/* +0x264 force-emitter L1 bound (emitter count field) */
} pw_b_slot108_tails_touched;

/* Worker-B 2026-12-09 22:05+: engine slot107 tail (touched fields only).
 * c_scene_vehicle_component_engine::slot107_height_apply @0x14034df80
 * (vt 0x140b79ef0 slot107=+0x358, qword @0x140b7a248 verified head).
 * Presence blocks: owners rbx=[rdi+0x5f0] (block1) and rbx=[rdi+0x6f0]
 * (block2); mode dword [owner+0x70]=0/3 lane (cmova r13d @0x14034fc0e/c2),
 * mode2 dword [owner+0x74]; frac quad writes [owner+0x78..0x88] then
 * 0x14028ff10 unconditional @fc38/fceb. Byte gate [rdi+0x40d] (block2
 * pre-gate @fc44) + singleton [rax+0x33] float lane. Ring40 appends x2:
 * rcx=[r15+0x378] holder ring {array@+0x378,cap@+0x380,head@+0x384,
 * count@+0x388}; gate dword [r15+0x390]==0 (@fcf0); records
 * {[rdi+0x668],[+0x670],[+0x678], quad-square@+0x680} /
 * {[+0x768],[+0x770],[+0x778], quad-square@+0x780} with owner ptrs
 * [rdi+0x658]/[rdi+0x758]. Damage leg: 0x90 alloc @f762 + zero-init
 * (1.0f @node+0x50) + 0x1408ce210 push @f7c8 + stamp @f7d3-da, consumer
 * 0x1403050c0 @f837 (stream-ptr gated); audio 0x14028b2e0 @f88e
 * (rcx=[rdi+0x5d0]) + 0x1408ec420 release @f89a. Head/torso touched:
 * [rdi+0x3c0] period-derived gate value (derived-modulo div @e24f:
 * divisor from mul 0xcccccccd/shr4/inc of the value itself; guard
 * <=0x12c), [rdi+0x40c]/[+0x404]/[+0x400] period counters,
 * [rdi+0x408] angle-accum, [rdi+0x3e4] angle-offset, [rdi+0x3e0]
 * clamp lane, cylinder table weights [rdi+0x4a4..](idx 0..0xa,
 * step 0xd @eb15) + accumulators [rdi+0x53c..] + tails [rdi+0x4cc]/
 * [rdi+0x54c]; audio holder [rdi+0x5d0]. No slot-node 0x140308c50,
 * no pose/hinge event pushes, no raycasts in the body (full census).
 * int DIVs=1 (derived-modulo, non-ring); backward jumps=3 (one
 * fixed-bound table walk). */
typedef struct pw_b_engine_slot107_tail_touched {
    int32_t  period_gate_3c0; /* +0x3c0 derived-modulo gate value */
    float    clamp_3e0;       /* +0x3e0 clamp lane (mode-gated) */
    float    angle_off_3e4;   /* +0x3e4 angle offset accumulator */
    uint8_t  block2_gate_40d; /* +0x40d block2 byte gate */
    int32_t  period_cnt_400;  /* +0x400 period counter threshold */
    int32_t  period_cnt_404;  /* +0x404 period counter */
    int32_t  period_cnt_40c;  /* +0x40c period counter */
    float    angle_acc_408;   /* +0x408 angle accumulator (wrapped 6.0f) */
    void    *audio_5d0;       /* +0x5d0 audio channel holder */
    float    cyl_w_4a4[11];   /* +0x4a4 cylinder weights (fixed walk) */
    void    *presence_5f0;    /* +0x5f0 block1 presence owner base */
    void    *presence_6f0;    /* +0x6f0 block2 presence owner base */
    void    *ring40_378;      /* [r15+0x378] holder ring base (via r15) */
    int32_t  hold390;         /* [r15+0x390] holder enable dword */
} pw_b_engine_slot107_tail_touched;

/* Worker-B 2026-12-09 22:xx+: engine damage-stream queue (touched fields only).
 * slot_array_reserve_8 @0x1408cdf80 (92 B): ring8 header {array@+0x0,
 * cap@+0x8, head@+0xc, count@+0x10}; grow-if-full max(2cap,0x20) via
 * ring_realloc_capacity @0a6 (LEA EDX,[R8+R8] @95 / eax=0x20 @99 /
 * cmovb @a0); slot=((head-1+count_new)%cap), div r8d @c0; writes 0 to
 * the 8B slot, returns slot ptr in RAX (spill [rsp+0x30] dead).
 * shared_ptr90_attach_or_release @0x1408ce210 (184 B): slot=*slot is a
 * 0x10 ctrl {obj@+0x0, refcount@+0x8}; obj (0x90) ends { [+0x38]=ring
 * array ptr, [+0x40]=ring cap dword, [+0x44]=flag qword } freed on
 * decay (aligned_free @285 + sized_delete 0x90 @29d + 0x10 ctrl @2aa);
 * attach path allocs ctrl 0x10 @235 + assign_twin @0x1408eb470.
 * Engine caller: rcx=[r14+0x1178] @0x14034f74e (r14=[rbp-0x50] world
 * slot base) -- the reserve ring lives at holder+0x1178; obj stamp
 * *[rbx]=lea[r14+0x680] @f7d3-da (this+0x680 = engine quad owner).
 * Touched node fields (caller zero-init, engine @f762-f7bb / 308c50
 * @c94-f04 identical): [+0x50]=1.0f (0x3f800000), rest zero.
 * 3050c0 ring: param_1 ring96 {array@+0x38,cap@+0x40,head@+0x44,
 * count@+0x48} stride 0x60; frac accumulator [param_1+0x50] (float @+0x50
 * via param_1+10); counter [param_1+0x58]; seed doubles [param_1+0x78/80/88]
 * (+0xf/+0x10/+0x11 qwords); preset byte [[*param_1]+0x61] lane select;
 * record fields: pos doubles @+0x0/+0x8/+0x10, seed-pos @+0x18/+0x20/+0x28,
 * vel floats @+0x38/+0x3c/+0x40, param10 @+0x30 ([pd+6]), param11 @+0x34,
 * 1.0f @+0x44, jitter floats @+0x48/+0x4c, colors @+0x54/+0x58 via
 * 0x140306660, flags @+0x5c uVar12 / @+0x5d dead-mark. */
typedef struct pw_b_damage_queue_touched {
    void    *ring8_array;   /* +0x0 ring8 array (slot_array_reserve_8) */
    uint32_t ring8_cap;     /* +0x8 ring8 cap (pow2-or-0) */
    int32_t  ring8_head;    /* +0xc ring8 head */
    uint32_t ring8_count;   /* +0x10 ring8 count */
    void    *ctrl_obj;      /* ctrl+0x0 -> 0x90 obj */
    int32_t  ctrl_refs;     /* ctrl+0x8 refcount */
    void    *obj_ring38;    /* obj+0x38 sub-ring array */
    int32_t  obj_ring40cap; /* obj+0x40 sub-ring cap */
    uint64_t obj_flag44;    /* obj+0x44 decay-cleared flag */
    float    obj_init50;    /* obj+0x50 = 1.0f at alloc */
    void    *ring96_array;  /* 3050c0 param_1+0x38 array */
    uint32_t ring96_cap;    /* +0x40 cap */
    int32_t  ring96_head;   /* +0x44 head */
    uint32_t ring96_count;  /* +0x48 count */
    float    frac_acc_50;   /* param_1+0x50 frac accumulator */
} pw_b_damage_queue_touched;


/* Worker-B 22:04 packet-dispatch touched fields (from packetleg windows):
 * packet record (r12/rax): type dword @+0x8 (jump-table key, 1..0xc4),
 * payload doubles @+0x10/+0x18/+0x20 (type-111 env leg reads all three);
 * type-180 case reads ids @+0x10/+0x14/+0x18/+0x1c/+0x20/+0x24 (51 B min);
 * type-164 reads [r12+0x10] id + [r12+0x18]/[r12+0x34] ptrs.
 * dispatcher host (r13): sim ptr [[r13+0xce190]]; holder rcx = sim+0x38
 * after add; env-ctx inside holder @+0xbade8 (via 7802a0 [r14]+0xbade8).
 * jump table @0x1408682bc: 196 dwords, target = imagebase + dword. */

/* --- touched fields 2026-12-09 22:07 UTC (worker B): JOIN session for
   slot_array_reserve_8 + ring96-in-x3050c0 mask families; type-180 lane decode.
   No new pw_b_ struct; field notes only. --- */
/* ring ptr8 {array@[hdr+0x00], cap@[hdr+0x08], head@[hdr+0x0c], count@[hdr+0x10]}:
   slot_array_reserve_8 @0x1408cdf80 grows in-body max(2cap,0x20) via
   ring_realloc_capacity @0x1408e2260 (verbatim-cap, head=0 [rdi+0xc] @e2314,
   cap=newcap @e2337; JZ-ret @e226f, zero-cap free @e2341). Head [rbx+0xc] is
   LOAD-ONLY in reserve body @cdfb7 (dec-in-reg @cdfba, no store).
   Slots are 8B ptrs; returned slot zeroed @cdfcf. */
/* ring96 target {array@[rcx+0x38], cap@[rcx+0x40], head@[rcx+0x44],
   count@[rcx+0x48], frac@[rcx+0x50] float, counter@[rcx+0x58]} elems 0x60:
   both grows max(2cap,0x20) in-body (@537-549 via resize96 @0x1408e5060;
   @ad8-ae5 via resize96) with count==cap guards kept; resize96 verbatim-cap
   head=0 [hdr+0xc] + cap=newcap (ev_d1f1e6df...). Heads load-only in 3050c0
   (no [target+0x44] store); nonzero-head writers unlocated (dynamic falsifier). */
/* packet type-180 selector: dword [pkt+0x20] in {0,1,2,3} -- 0=lane0 create,
   1=no-create ([r15+0x1e8]=-1), 2=lane2 create gated [[r14]+0x268]!=0,
   3=lane3 sound+float-gated create. At most one create/packet. */

/* --- touched fields 2026-12-09 22:10 UTC (worker B): ring96 JOIN applied
   (nine divs in 0x1403050c0); slot_node_alloc_insert head discipline. --- */
/* ring96 target {array@[rcx+0x38], cap@[rcx+0x40], head@[rcx+0x44],
   count@[rcx+0x48]} elems 0x60: header head LOAD-ONLY in 3050c0 (8 loads
   @185/307/349/3f1/4fc/55e/a36/af2, dec-in-reg; ZERO header stores -- the
   @516/@94f/@fcb 0x3f800000 stores are ELEMENT+0x44). Both grows
   max(2cap,0x20) (G1 @526-549 ebp=0x20; G2 @ab5-ae5 ebp=[rdi+0x20]) via
   resize96 (verbatim-cap, head=0 [rdi+0xc] @e5121). Nine divs masked:
   ((head-1)+count) %cap -> &(cap-1); guards @532/@ad3 kept. */
/* slot_node_alloc_insert @0x140308c50 (222 B): ring touch ONLY via
   rcx+=0x1178 @c76 -> reserve8 (shared discipline); node 0x90 zero-init
   {[+0x50]=1.0f @cba}; backlink [obj]=holder+idx*0x68 @cfe; NO header
   store (head/cap/count untouched). */

/* --- touched fields 2026-12-09 22:13 UTC (worker B): tick output-ring JOIN (2 divs in
   vehicle_body_water_terrain_tick @0x14048d5b0); spawn-dispatch discharged. --- */
/* tick output ring {array@[RSI+0xab8], cap@[RSI+0xc0] (hdr+8), head@[RSI+0xc4]
   (hdr+0xc), count@[RSI+0xc8] (hdr+0x10)} elems 0x30: aliased RBX @8f3 (site A)
   and RDI @dfe3 (site B), SAME header. Both pushes grow-first max(2cap,0x20)
   via ring30_realloc_capacity (verbatim-cap, head=0 [hdr+0xc] @e5341, NOT
   masked); head LOAD-ONLY in tick (zero [+0xc] stores/1606 insns). Two divs
   masked: ((head-1)+count)%cap -> &(cap-1); guards @901/@e0aa kept. */
/* slot_particle_spawn_dispatch @0x140306c80 (116 B): NO ring-header touch --
   double-deref guard + stack repack ([rsp+0xb8] float dup @6ca5/@6cab) +
   sole call 3050c0 @6cea. Forwarding only; caps owned by 3050c0 grows. */

/* --- touched fields 2026-12-09 22:16 UTC (worker B): tick RingA/B JOIN (11 divs in
   vehicle_body_water_terrain_tick @0x14048d5b0); builder grow basis re-verified;
   vec3@eca2 EXCLUDED (element-count divisor, stays DIV). --- */
/* RingA {array@[RSI+0x848], cap@[RSI+0x850], head@[RSI+0x854], count@[RSI+0x858]}
   elems 8B ptrs (0x128 objects): div [RSI+0x850] x6 @dde6/dea7/ded0/def9/df49/dffa,
   head LOAD-only (zero [+0x854] stores/1606 insns), count gate cmp [RSI+0x858],0 @dda3.
   RingB {array@[RSI+0x830], cap@[RSI+0x838], head@[RSI+0x83c], count@[RSI+0x840]}
   elems 8B ptrs (0xb8 objects): div [RSI+0x838] x5 @e14f/e172/e195/ebbb/f419,
   head LOAD-only, count gate @e129. Both grows in builder @0x140489520:
   A1 lea [r15+0x848] @a39 grow max(2cap,0x20) @a6e-a80; B lea [r15+0x830] @ab51
   grow @abff-ac11; A2 lea [r15+0x848] @bfeb grow @c01b-c02d -- via
   ring_realloc_capacity @0x1408e2260 (verbatim-cap, head=0 @e2314, NOT masked).
   Eleven divs masked: (head+iter)%cap -> (head+iter)&(cap-1); gates kept. */
/* vec3 element divisor (EXCLUDED, stays DIV): div [rbx+0x20] @0x14048eca2 where
   rbx = RingB elem ([rax+rdx*8] @ebde): dividend [rbx+0x24] (elem index),
   divisor [rbx+0x20] (elem count field), array [rbx+0x18] @eca5. NOT a cap. */

/* --- touched fields 2026-12-09 22:18 UTC (worker B): fd50 x4 + air x1 JOIN (5 divs in
   vehicle_body_water_contact_force @0x14048fd50 + vehicle_body_air_contact_force
   @0x140490b50); ring38 grower basis re-verified; ring30/ring38 NOT masked. --- */
/* fd50 ring1 {array@[RDI],cap@[RDI+8],head@[RDI+0xc],count@[RDI+0x10]} 0x38 elems,
   RDI=[RBX+0xa0] @ff88: div r8d @ffc3 (41 f7 f0), head LOAD @ffb5 dec-in-reg,
   grow ring38 max(2cap,0x20) floor r9d=0x20 @ff4a/@ffa9. */
/* fd50 ring2 0x38, RDI=[RBX+0xb0] @0392: div @03eb, head @03c5, grow ring38
   floor r15d=0x20 @0399/@03b9. */
/* fd50 ring3 0x38, RDI=[RBX+0xa8] @05bc: div @061a, head @05ef, grow ring38
   floor r15d=0x20 @05c3/@05e3. */
/* fd50 ring4 {array@[RBX],cap@[RBX+8],head@[RBX+0xc],count@[RBX+0x10]} 0x30 elems,
   RBX=[RBX] @07eb: div @0846, head @0833, grow ring30 max(2cap,0x20) imm cmp
   @0820/call @0827. */
/* air ring {array@[RBX],cap@[RBX+8],head@[RBX+0xc],count@[RBX+0x10]} 0x30 elems,
   RBX=[RBX] (same *self header class as fd50 ring4, own object): div @100d,
   head @0ffa, grow ring30 max(2cap,0x20) floor eax=0x20 @0fe1/call @0fee. */
/* ring38_realloc_capacity @0x1408e2470 (247 B): verbatim-cap 0x38 grower,
   head=0 @e251e, cap=newcap @e2541, zero-newcap free @e254b. NOT masked.
   Five divs masked: ((head-1)+count)%cap -> &(cap-1); guards kept. */

/* --- touched fields 2026-12-09 22:21 UTC (worker B): builder-internal RingA/B reread JOIN
   (15 divs in vehicle_body_rings_grow_and_populate @0x140489520); grower NOT masked. --- */
/* RingA {array@[R15+0x848], cap@[R15+0x850], head@[R15+0x854], count@[R15+0x858]}
   elems 8B ptrs: div [R15+0x850] x10 @5bb/5e1/eb7/a02c/a1bf/a385/a4fa/a66f/a6bf/bfb0
   + append div r8d via r14=[R15+0x848] @a39/@a9d + via rsi=[R15+0x848] @bfeb/@c047.
   Head LOAD-only (ZERO [+0x854]/[+0x850] stores/2970 insns); count gates @5a3/@a69c kept.
   RingB {array@[R15+0x830], cap@[R15+0x838], head@[R15+0x83c], count@[R15+0x840]}
   elems 8B ptrs: div [R15+0x838] @a857 + div r10d (r10d=cap @aa59) @aa76
   + append div r8d via r13=[R15+0x830] @ab51/@ac2e. Head LOAD-only; gates @a83b/@aa4d kept.
   Both grows via ring_realloc_capacity @0x1408e2260 (verbatim-cap, head=0 @e2314,
   NOT masked) supplying max(2cap,0x20). Fifteen divs masked: (head+iter)%cap ->
   (head+iter)&(cap-1); guards kept. EXCLUDED: [rsi+8] x12 (other headers; one proven
   [R15+0x648] @a7fe), r8d others x11, stack rings, element-count divs -- NOT RingA/B. */

/* --- touched fields 2026-12-09 22:23 UTC (worker B): leaf append JOIN (1 div in
   vehicle_body_octree_temp_ring_collect @0x1404955f0); resize12 NOT masked. --- */
/* temp ring {array@[RBX],cap@[RBX+8],head@[RBX+0xc],count@[RBX+0x10]} 12B
   elems, RBX=lea [rcx+0x90] @0x1404956c7 (elem+0x12a8 in finder coords):
   div r8d @719 (41 f7 f0), head LOAD @70b dec-in-reg, grow-if-full
   count==cap @6e3 via ring12 grower @0x1408e5170 supplying max(2cap,0x20)
   @6e8-f6/call @6f9. Head LOAD-only (ZERO [+0xc] stores/91 insns in leaf);
   finder drain zeroes head [rbx+0x9c]=0 @0x1404bdccd/@0x1404bddc5. Grower
   verbatim-cap head=0 @5235 cap=newcap @5258 -- NOT masked. ONE div masked:
   ((head-1)+count)%cap -> &(cap-1); guard kept. Sibling finder rereads
   div [rbx+0x98] @dc7d/@dd70 (count-gated) NOT joined (one-family rule). */

/* --- touched fields 2026-12-09 22:26 UTC (worker B): env-ctx ring160 JOIN
   (9 divs: append x1 + sample x2 + maintainer x5 + predicate x1);
   grower/clear NOT masked. --- */
/* env ring {array@[CTX+0x78], cap@[CTX+0x80], head@[CTX+0x84], count@[CTX+0x88]}
   160B elems ((rem*5)<<5); header form: caller passes ctx+0x78 (@2c2b3a) or
   stack [rsp+0x88] (900150) -- same helper discipline:
   append div r8d @8d0830 (head LOAD @827 dec-in-reg, grow-if-full max(2cap,0x20)
   @805-16/call @816, guard @800 kept) -- ZERO [+0xc] stores/55 insns.
   sample div [rdi+0x80] @2c3e8f/@40ef (heads LOAD @3e80/@40e2, gates @3e3e/@40da)
   -- ZERO [rdi+0x84] stores/241 insns.
   maintainer div [rbp+0x80] @f2a/@f5d/@fb9/@044/@057 (heads LOAD
   @f20/@f53/@faf/@3030, gates @ed3/@3022 kept) -- ZERO [rbp+0x84] stores/247 insns;
   shrink cap/2 @3105-16, count==0 free @30ee-fd (head untouched).
   predicate div r11d @2ce5 (head LOAD @2ccf, count==0 out @2cbf kept).
   ctor {array=0 @1dd2, qword [ctx+0x80]=0 @1dd6 (cap+head), count=0 @1ddd}.
   grower ring160 @8e98f0 verbatim-cap head=0 @99b1 (zero-leg head untouched
   @99e8/f0); clear_all @8d0740 head zeroed both legs (qword @07bc covers
   cap+head / qword @07d0) -- divide @0767 NOT joined (generic, follow-up).
   NINE divs joined: ((head+iter)%cap) -> &(cap-1); append form is
   ((head-1)+count)%cap -> ((head-1)+count)&(cap-1); guards kept. */

/* --- touched fields 2026-12-09 22:31 UTC (worker B): heightfield deformation-ring JOIN
   (5 divs: add x2 + sibling x2 + commit x1); resize20 NOT masked. --- */
/* dirty ring {array@[HF+0xc8], cap@[HF+0xd0], head@[HF+0xd4], count@[HF+0xd8]}
   20B elems ((rem*5)*4); header form: add rdi,0xc8 @312ed2/@f78 (add) /
   @313236/@2db (sibling) / lea rbx,[r13+0xc8] @31385e (commit, r13=hf):
   add div r8d @312f10/@fb6 (head LOAD @f07/@fad dec-in-reg, grow-if-full
   max(2cap,0x20) @ee5-ef6/@f8b-f9c, guards @ee0/@f86 kept) -- ZERO [rdi+0xc]
   stores/216 insns; entry dword @+0x10=ebp tag.
   sibling div r8d @313274/@319 (heads LOAD @26b/@310, grows @249-25a/@2ee-2ff,
   guards @244/@2e9 kept) -- ZERO [+0xc] stores/211 insns; entry @+0x10=-1;
   sole caller set-shim @7344dc (rcx=[rcx+0x10]+0xbb3f0).
   commit div r8d @31389f (head LOAD @3896, grow @3871-87f floor r9d=0x20
   @37c9, guard @386c kept) -- erosion-loop append, entry @+0x10=-1; the
   [+0xc] hits @353d/@3542 are diffusion element floats, not head.
   hf birth (c_scene::c_scene band B): [hf+0xc8]=0 @5e740f, qword [hf+0xd0]=0
   @7416 (cap+head), dword [hf+0xd8]=0 @741d -- after defaults @73da-73f4 +
   mutex @73f8-7409. (Band A @71a5 = different subobject, do not cite.)
   grower slot_array_resize_20 @8e3c40 verbatim-cap head=0 @e3d05 (zero-leg
   head untouched @e3d3c/44); 313eb0 is NOT the hf ctor (texture helper).
   FIVE divs joined: ((head-1)+count)%cap -> &(cap-1); guards kept. */

/* --- touched fields 2026-12-09 22:33 UTC (worker B): finder temp-ring reread JOIN
   (2 divs @dc7d/@dd70, same-terms extension of leaf @719); resize12 NOT masked. --- */
/* temp ring (finder coords) {array@[RBX+0x90], cap@[RBX+0x98], head@[RBX+0x9c],
   count@[RBX+0xa0]} 12B elems; RBX=lea [r15+0x1218] @0x1404bdc27 (r15=elem
   from caller ring [r12] @9ee, r12=rcx holder @925) -- header base = elem+0x1218,
   ring @elem+0x12a8 (leaf coords rcx+0x90). rcx=rbx @dc4a/@dd4d passes the SAME
   base to finders 0x140495740/0x140495ae0 whose leaf appends write this ring:
   div1 div [rbx+0x98] @dc7d (f7 b3 98 00 00 00), head LOAD @dc70 + edi,
   gate cmp [rbx+0xa0],edi @dc68/jbe kept; div2 same bytes @dd70, head LOAD
   @dd63, gate cmp [rbx+0xa0],0 @dd5a/jbe kept. Stride *12 ((rem*3)*4 @dc8a).
   Heads ZERO at both drains (qword [rbx+0x9c]=0 @ccd/@dc5 both arms) and in
   dtors 0x1404bc760 @7e7 / 0x1404bcce0 @d7e (both arms); grower head=0 @5235.
   Caps pow2-or-0 via leaf max(2cap,0x20) @6e8-f6. TWO divs joined:
   ((head+iter)%cap)*12 -> ((head+iter)&(cap-1))*12; gates kept. */

/* --- touched fields 2026-12-09 22:43 UTC (worker B): clear-all + slot-getter
   generics JOIN (2 divs @0767/@08d7); grower NOT masked. --- */
/* ring160 header {array@[+0], cap@[+8], head@[+0xc], count@[+0x10]} 160B elems.
   clear_all @8d0740: gate cmp [rcx+0x10],0 @0753/jbe tail kept; loop head
   LOAD [rbx+0xc] @0760 + esi, div [rbx+8] @0767 (f77308), stride
   (rem*5)<<5 @076a-72; per elem free [elem+0x68] if [elem+0x70]!=0 @077a-8d
   + str16 clear 8ec420(elem+0x58) @079f. Tail cap!=0: free array @07b4 +
   qword [rbx+8]=0 @07bc (cap+head); cap==0: qword [rbx+0xc]=0 @07d0 (sole
   head store; array/count untouched, already 0 by discipline).
   getter @8d08d0: head LOAD [rcx+0xc] @08d0 + edx, div [rcx+8] @08d7
   (f77108), stride (rem*5)<<5 @08da-de; ZERO head stores; NO in-body gate.
   Sole ring instance proven: caller rcx=r14=lea [r15+0xbae60] @6c9a05,
   header {entries@+0xbae60,cap@+0xbae68,head@+0xbae6c,count@+0xbae70};
   birth world+0xbade8 env ctor (@5e71eb lea + @71f2 call; ctor zeros
   @1dd2/@1dd6/@1ddd) so +0xbade8+0x78=+0xbae60; sole feeder env-probe
   @780388/395 -> add-emitter +0x78 @2b3a -> append/grower160 pow2.
   TWO divs joined: (head+iter)%cap -> (head+iter)&(cap-1); gates kept. */

/* --- touched fields 2026-12-09 22:54 UTC (worker B): rbp78 assignment chain --
   getter JOIN WITHHELD correction (supersedes 22:43 provenance block). --- */
/* scene_render_traversal giant @0x1406be1b0 (60696 B, info ev_194525cb...):
   arg2 rdx homed SOLE store [rbp-0x78]=rdx @0x1406be24c (48895588), 38 loads
   in full 12287-insn sweep (worker-B/rbp78_trace3), incl getter @9a01.
   4 E8 callers: 74cee2 rdx=[r14]+rcx=[rbp-0x50]; 74d9fa rdx=[r14]; 7e0864
   rdx=[r14+0x70]+rcx=[r14+8]; 832e66 rdx=[rsi+0x18]+rcx=[rsi+8]. getter ring
   = arg2+0xbae60, NOT proven == world+0xbade8+0x78 env ring. div @08d7 STAYS
   DIV; clear_all @0767 JOIN stands. Concurs J 22:42/22:52 (independent). */

/* --- touched fields 2026-12-09 23:0x UTC (worker B): builder 648-family + 7A0 scan JOIN
   (6 divs @a7fe/@a92b/@a99d/@a9a7/@b798/@acfc); resize24 NOT masked. Vec3 correction noted. --- */
/* T24 ring @subobj+0x648 {array@[+0x648],cap@[+0x650],head@[+0x654],count@[+0x658]} 24B elems;
   r15=subobj (mov r15,rcx @0x140489593, builder entry). Div gates: @a7fe cmp [r15+0x658],0
   @a7d2/je; @a92b count r14d=[r15+0x658] @a913; @a99d/@a9a7 cmp r10d,[rsi+0x10]-1 @a97a-83;
   @b798 count mirror [rax=[rbp+0x2b0]+0x658] @b773. Heads [rsi+0xc] loads dec/add-in-reg
   (rsi=lea [r15+0x648] @a7e0/@b09c; NO rsi writes @b09c..b798 except @b09c). Ctor-zero:
   [rsi+0x648]=0 @0x14049acd9, qword [rsi+0x650]=0 @ace0 (cap+head), dword [rsi+0x658]=0 @ace7.
   Grower slot_register @0x140482ed0: add rbx,0x648 @fb5, grow max(2cap,0x20) @fd7-fe8.
   T24 ring @subobj+0x7a0 {array@[+0x7a0],cap@[+0x7a8],head@[+0x7ac],count@[+0x7b0]}:
   scan div [r15+0x7a8] @acfc, gate r10d=[r15+0x7b0] @acd9. Ctor-zero @adba/@adc1/@adc8.
   Grower cell_register @0x1404829b0: add r15,0x7a0 @e05, grow @e19-e2b.
   SIX divs joined: ((head-1)+count)%cap / ((head+iter)%cap) -> &(cap-1); gates kept.
   Vec3: T24 @RingB-elem+0x18 {entries@+0x18,cap@+0x20,head@+0x24,count@+0x28} -- @eca2/@acc2
   mask-eligible (CORRECTION; join held). */

/* --- touched fields 2026-12-09 23:06 UTC (worker B): vec3 T24 JOIN
   (4 divs @acc2/@b82a/@bbc8/@eca2, ONE RingB-elem+0x18 ring); resize24 NOT masked. --- */
/* vec3 header (builder coords RBX=[rbp-0x20]=lea [rax+0x18] @0x14048ab77/b):
   {entries@[RBX], cap@[RBX+8]=[elem+0x20], head@[RBX+0xc]=[elem+0x24],
    count@[RBX+0x10]=[elem+0x28]} 24B elems ((rem*3)<<3); RingB elem = 0xb8 alloc
   @0x14048ab58 (r8=0 @ab69): [rax+0x18]=0 @ab7f, qword [rax+0x20]=0 @ab83
   (cap+head), dword [rax+0x28]=0 @ab87. Appends: @acc2 (grow @ac96-a2, count++
   @acb6, head LOAD @acb9) + @b82a (grow @b7f7-b809, count++ @b81e, head @b821);
   reader @bbc8 ([r15+8], gate [r12+0x28] @bb9a, loop @bd89); tick @eca2
   ([rbx+0x20], gate [rbx+0x28]!=0 @ebe2, head @ec9d). Grower resize24 head=0
   @e1f5. FOUR divs joined: (%cap)->(&(cap-1)); gates kept. @bd44 [r12+0x30] ring is NOT vec3. */

/* --- touched fields 2026-12-09 23:10 UTC (worker B): grower-site append JOIN
   (@300a 648 + @e48 7A0, same headers as builder JOIN 23:08); resize24 NOT masked. --- */
/* 648 header (slot_register coords RBX=add rcx,0x648 @0x140482fb5):
   {array@[+0x648], cap@[+0x650], head@[+0x654], count@[+0x658]} 24B elems.
   Append @0x14048300a: bit-gate @fad-b3 + count==cap grow guard @fcb-d2 KEPT,
   grow max(2cap,0x20) @fd7-fe8, head LOAD [rbx+0xc] @ff4 dec-in-reg, div r8d,
   count++ @010. ZERO [+0xc] stores in fn (96 insns); ctor-zero @ace0 qword.
   7A0 header (cell_register coords R15=add rcx,0x7a0 @0x140482e05):
   {array@[+0x7a0], cap@[+0x7a8], head@[+0x7ac], count@[+0x7b0]} 24B elems.
   Append @0x140482e48: [rbp+0x60]!=0 gate @dfc-e03 KEPT, count==cap guard
   @e0c-e17 KEPT, grow max(2cap,0x20) @e19-e2b, count++ @e3a, head LOAD
   [r15+0xc] @e3e dec-in-reg. Entry24 {cell@+0x00,key0@+0x08,key1=0@+0x0c,
   key2@+0x10,slot@+0x14}. Ctor-zero @adc1 qword. Grower resize24 head=0 @e1f5.
   TWO divs joined: ((head-1)+count)%cap -> &(cap-1); gates kept.
   NOT joined (same fn, own families): @b2c 630-ring (ring8 grower), @c85
   [r15+8]-ring; @c12 singleton scan div permanently excluded. */

/* Worker B touched fields (23:11 sibling-append join, cell_register @0x1404829b0).
   630 header (cell_register RDI=lea [r15+0x630] @0x140482af1, r15=rcx subobj):
   {array@[rdi]=[sub+0x630], cap@[rdi+8]=[sub+0x638], head@[rdi+0xc]=[sub+0x63c],
   count@[rdi+0x10]=[sub+0x640]} 8B elems. Birth-zero in ctor @0x14049aa70:
   [rsi+0x630]=0 qword @acc4, [rsi+0x638]=0 qword @accb (cap+head), [rsi+0x640]=0 @acd2.
   Append @0x140482b2c: count==cap guard @aff/jne @b02 KEPT, grow max(2cap,0x20)
   @b04-b12 (cmovb edx,r13d(0x20) @b0b, ring8 grower @0x1408e2260 head=0 @e2314
   NOT masked), count++ @b20, head LOAD [rdi+0xc] @b23 dec-in-reg.
   sub+0x08 header {array@[r15+8], cap@[r15+0x10], head@[r15+0x14],
   count@[r15+0x18]} 24B elems. Birth-zero (rcx form before rsi homing @aa7f):
   [rcx]=0 @aa85, [rcx+8]=0 @aa88, qword [rcx+0x10]=0 @aa8c (cap+head),
   [rcx+0x18]=0 @aa90(count). Append @0x140482c85: count==cap guard @c50/jne @c53
   KEPT (inside cmp ecx,2 hit leg @c43), grow max(2cap,0x20) @c55-c68 (resize24
   @0x1408e1930 head=0 @e1f5 NOT masked), count++ @c77, head LOAD [r15+0x14] @c7b.
   Entry24 {vec@+0x00 movsd [rsi], i32@+0x08=[rsi+8], T56-elem ptr@+0x10=rdi}.
   TWO divs joined: ((head-1)+count)%cap -> &(cap-1); gates kept.
   NOT joined: @c12 singleton scan div [r13+0x10] permanently excluded. */

/* --- touched fields 2026-12-09 23:15 UTC (worker B): builder excluded-7 provenance CLOSED -- one arg-ring header @body+0x408, KEEP DIV. --- */
/* Vehicle-body arg-ring A3 (builder arg3 / parent-adjacent r8) {array@[+0x408],cap@[+0x410],
   head@[+0x414], count@[+0x418]} 8B elems; sibling A2 @body+0x3f0 {array@[+0x3f0],cap@[+0x3f8],
   head@[+0x3fc],count@[+0x400]}. Builder rsi lane: rsi=r8 @0x14048958d (spill [rax+0x18] @9527);
   [rbp+0x2c0] = arg3 home (rbp=entry_rsp-0x2a8 @953a => [rbp+0x2c0]=C+0x10=r8 shadow home); rsi reload
   [rbp+0x2c0] @489d0b = same ptr (no rsi write @589d..d0b). Excl7 divs @6b8/@d37/@ef1/@a063/@a1e4/@a3aa/@a51f
   = read-scan ((head+iter)%cap) gated by count!=0; fallback legs of preceding RingA divs @eb7/@a02c/@a1bf/@a385/@a4fa.
   Append owner: vehicle_body_arg_ring_append @0x1404ac2fa (lea rbx,[rsi+0x408] @ac302; grow resize8
   max(2cap,r14d) @ac318-326; div @ac340) -- r14d floor NOT in-body. Twin @0x1404ac28d (A2) has literal
   r14d=0x20 @ac2a9. Birth-zero: vehicle_body_ctor_fields @0x14049a390 {[rcx+0x408]=r14 @a5a0,
   qword [rcx+0x410]=r14 @a5a7 (cap+head), [rcx+0x418]=r14d @a5ae} + A2 via rax=lea[rcx+0x3f0] @a58a-9c.
   Verdict: all A2/A3 divs (builder 7 + parent @aac95 + helper appends + vehicle-band reads) KEEP DIV;
   falsifiers in SYMBOLS-B builder/parent/helper lines. */

/* --- touched fields 2026-12-09 23:20 UTC (worker B): A2/A3/A4 arg-ring JOIN -- register/scan/builder7/parent/clear (15 divs); resize8 NOT masked. --- */
/* Arg rings on vehicle body (rsi/rdi=body in register fn @0x1404ac270; rdi=body in scan fn @0x1404ac3d0):
   A2 {array@[+0x3f0],cap@[+0x3f8],head@[+0x3fc],count@[+0x400]} 8B elems;
   A3 {array@[+0x408],cap@[+0x410],head@[+0x414],count@[+0x418]} 8B elems;
   A4 {array@[+0x420],cap@[+0x428],head@[+0x42c],count@[+0x430]} 8B elems.
   Ctor-zero vehicle_body_ctor_fields @0x14049a390: A2 via rax=lea[rcx+0x3f0] @a58a
   {[rax]=r14 @a595,[rax+8]=r14 @a598 (cap+head),[rax+0x10]=r14d @a59c};
   A3 {[rcx+0x408]=r14 @a5a0, qword [rcx+0x410]=r14 @a5a7 (cap+head), [rcx+0x418]=r14d @a5ae};
   A4 {[rcx+0x420]=r14 @a5b5, qword [rcx+0x428]=r14 @a5bc (cap+head), [rcx+0x430]=r14d @a5c3} (r14=0 xor @a3bd).
   Register fn appends (floor mov r14d,0x20 @ac2a9; grows @ac2c2/@ac326/@ac37d max(2cap,0x20)):
   A2 div @ac2dc, A3 div @ac340, A4 div @ac397 (41 f7 f0 each) -- ((head-1)+count)%cap -> &(cap-1).
   Scan fn @ac3d0 stores: count-- [rdi+0x400] @ac4a4, cap-zero @ac4bb (count==0 frees @ac4b0);
   divs @ac426 (41 f7 f2) + @ac479/@ac483 (41 f7 f1) -- %cap -> &(cap-1). ZERO head stores.
   Builder excl7 divs [rsi+8] @6b8/@d37/@ef1/@a063/@a1e4/@a3aa/@a51f (f7 76 08) + parent
   div [rdi+0x410] @aac95 + clear-loop div [rbx+0x410] @bbba -- same join.
   Clear fns @0x14049bb80 (6 zero stores) + @0x1404bce00 (zero stores incl [rdi+0xc] @bd134)
   and ctor are the ONLY head writers -- all zero. Generic advance helpers
   @0x1408d2320/@0x1408bc1a0 have ZERO vehicle-band callers.
   Grower ring_realloc_capacity @0x1408e2260 head=0 @e2314 -- NOT masked. */


/* --- touched fields 2026-12-09 23:23 UTC (worker B): component slot-3 dispatch = creation-time only; vehicle tick ZERO indirect calls; parent single-div census. --- */
/* Component vtable byte+0x18 (slot 3) dispatch (worker-B/slot3fresh{,2,3}_20261209):
   modular vt @0x140ba9210 qwords slot0..9 fresh (slot3=0x140444080 @0x140ba9228,
   COL ptr @0x140ba9208=0x140beaf30). FF/2 +0x18 verified sites=195 binary-wide
   (mod01 disp8 only, mod10/sib=0); vehicle band 0x1402-0x1406 = 14 sites.
   Creation idiom: call [rax+8] -> call [rax+0x18] -> helper -> call [rax+0x10].
   vehicle_body_water_terrain_tick @0x14048d5b0 whole span 1875 insns/19 DIVs:
   indirect calls=0. threaded_tick_task::run @0x14049a1f0: 3 direct, 0 indirect.
   populate_parent @0x1404aaa00 (733 B): exactly 1 int div [rdi+0x410] @aac95
   (joined 23:20); callee @0x1404aaf80 is a SEPARATE fn (past parent end), open. */

/* --- touched fields 2026-12-09 23:32 UTC (worker B): af80 @068 JOIN; inner/param2 rings stay div. --- */
/* vehicle_body_parent_a2_reader @0x1404aaf80 (loop A2 read; inner T60 read; param2 append):
   outer A2 header on body {array@[+0x3f0],cap@[+0x3f8],head@[+0x3fc],count@[+0x400]} 8B ptrs
     div [rdi+0x3f8] @ab068 JOINED (head LOAD @05d, gate @054 kept; register fn 0x1404ac270
     grow max(2cap,0x20) @2b4-2c2 + ctor zero @a595-a59c).
   inner T60 header (dual arm) {array@[rdi],cap@[rdi+8],head@[rdi+0xc],count@[rdi+0x10]} 0x3c:
     rdi = vcall[elem+0x120](elem)+0x318 @089 else [elem+0x58]+0xa8 @095;
     div [rdi+8] @ab0b3 STAYS DIV (grower unlocated; zero stores in af80).
   param2 ring (r14=finalize arg4) {array@[r14],cap@[r14+8],head@[r14+0xc],count@[r14+0x10]} 0x48:
     append div r8d @ab36f STAYS DIV pending owner birth (grow max(2cap,0x20) @334-346 +
     resize72 head=0 @2425 quoted; af80 head free+zeroes [r14+0xa8]/[r14+0xb0]/[r14+0xb4] per call).
   Grower slot_array_resize_72 @0x1408e2360 (270 B verbatim-cap; head=0 @2425; zero-leg leaves
   head untouched) -- NOT masked. */

/* --- touched fields 2026-12-09 23:33 UTC (worker B): param2 entry-ring birth quoted;
   af80 @36f JOIN; af80 r14 store census; finalize arg10-array provenance. --- */
/* finalize arg10 array entry (0xf0 stride, bc6e0-built):
   entry { +0x0 ring72-hdrA {array,cap,head,count} (cbd0 destroy @0x1408bc738),
           +0x18 ring-hdrB (cbd0 destroy @0x1408bc72f),
           +0x30 ring72-hdrC = af80 param2 {array@[+0x30],cap@[+0x38],head@[+0x40],count@[+0x48]} (dec80 teardown),
           +0x60 sub-ring {array,cap,head,count} (dec80 frees),
           +0x78 sub-ring 0x38 elems (dec80 walk div [rbx+0x80]),
           +0x90/94/98=0x100, +0x9c/a0/a4=0xffffff00, +0xa8=array2, +0xb0=cap2, +0xb8=count2 }
   bc6e0 @0x1408bc6e0: early-out count==newcount @bc6fc; else destroy+free+
   aligned_alloc(newcount*0xf0,0x10) + per-entry zero (incl hdrC @bc7b1/b4/b8/bc).
   af80 @0x1404aaf80 r14 (=entry+0x30) stores = exactly {[+0xa8]=0 @aafda,[+0xb0]=0d @aafe1,
   [+0xb4]=0 @ab031,[+0x10]=count++ @ab364}; ZERO [+8]/[+0xc] stores; head LOAD @ab353.
   Append div @ab36f %cap -> &(cap-1) JOINED: grow max(2cap,0x20) @ab334-346 + resize72 head=0.
   dec80 @0x1408dec80 entry_ring96_teardown: frees [rcx+0xa8], zeroes +0xa8/+0xb0/+0xb4. */

# 2026-12-09 23:36 UTC session (worker B): inner T60 header hunt -- af80 @ab0b3 STAYS DIV.
# Dual-arm header (monomorphic div @0x1404ab0b3 + sibling @0x1404b0821):
#   rdi = vcall_result + 0x318 (micro arm)  else  def + 0xa8 (fallback arm)
#   {entries@[rdi], cap@[rdi+8], head@[rdi+0xc], count@[rdi+0x10]} 0x3c elems
#   def = [elem+0x58] (r15 @0x1404ab07f); vcall = [rax+0x120](elem) @0x1404ab083.
# Fallback grower class: hash_ring_append_3c_record @0x1408caf70 (E:349)
#   -> slot_array_resize_60 @0x1408e3f60 (head=0 @0x1408e400e, verbatim-cap);
#   loader @0x140904610 arg10 = xml_load lea [rsi+0xa8] @0x140318efe.
# Micro grower class: cea-fn @0x1404ceaa0 (lea rdi,[r12+0x318] @0x1404ceb59,
#   floor r14d=0x20 @0x1404ceaca, grow via resize16 @0x1408e14a0 head=0 @0x1408e1556,
#   div r8d @0x1404ceb95) + ctor band @0x140461bd0 ([+0x318] cap/head zero esi).
# Verdict: STAYS DIV (instance identity + def ctor unquoted; arm-gated shape needed).

/* 2026-12-09 23:39 session (worker B): trailing-sector ring headers read in
 * scene_render_traversal @0x1406be1b0 (read-only consumer; layouts only, NO
 * grower/cert claim -- see SYMBOLS-B tail-extent line). Headers are formed
 * off r15 (arg2 context, homed [rbp-0x78]) or rdi (current element); the
 * array/cap/head/count words sit at the listed r15/rdi-relative offsets.
 * Count gates are `cmp idx,count / je exit` before each div (quoted in
 * travtail windows); heads load-only in the giant (no [+0xc] stores in the
 * tail range -- travtail3 store census). Caps unproven pow2 => STAY DIV. */
struct pw_scene_render_traversal_ring_b4d20 {
    /* +0x00 array @0x1406cedb2  (ptr elems, stride 8) */
    /* +0x08 cap                  @0x1406cedab div [r15+0xb4d28] */
    /* +0x0c head                 @0x1406ceda0 load */
    /* +0x10 count                @0x1406cede0-c4 gate jbe */
    uint64_t array;
    uint32_t cap;
    uint32_t head;
    uint32_t count;
    /* r15 base = context; ring formed at [r15+0xb4d20] */
};
struct pw_scene_render_traversal_ring_elem {
    /* elem-local T0x1d0 header: {entries@[elem+0x0], cap@[elem+0x8],
       head@[elem+0xc], count@[elem+0x10]}; 5 div sites
       @0x1406cede9/ef1/f1b/f55/f88; stride imul 0x1d0 @0x1406cedef. */
    uint64_t entries;
    uint32_t cap;
    uint32_t head;
    uint32_t count;
};
struct pw_scene_render_traversal_ring_ba0a0 {
    /* ptr-elem cluster rings on r15: [+0xba098 array, +0xba0a0 cap,
       +0xba0a4 head, +0xba0a8 count] div @0x1406cf1ff idx@cf1e8;
       [+0xba0f8/+0xba100/+0xba104/+0xba108] @cf288;
       [+0xba128/+0xba130/+0xba134/+0xba138] @cf364;
       [+0xba110/+0xba118/+0xba11c/+0xba120] @cf435;
       [+0xba008/+0xba010/+0xba014/+0xba018] @d0148.
       Each: count word gated (cmp ebx/r14d/edi/ecx/ebx,<count>/je exit),
       head loaded eax=[r15+0xba0a4..], eax+=idx, xor edx, div [cap]. */
    uint64_t array;
    uint32_t cap;
    uint32_t head;
    uint32_t count;
};
struct pw_scene_render_traversal_ring_rdi {
    /* rdi-formed ring: {array@[rdi+0x38], cap@[rdi+0x40], head@[rdi+0x44],
       count@[rdi+0x48]} div @0x1406d0367, loop head 0x1406d0360,
       idx ebx from 0..count-1 (inc @d03a3, cmp @d03a5/jb @d03a8 KEPT). */
    uint64_t pad38_array;
    uint32_t pad40_cap;
    uint32_t pad44_head;
    uint32_t pad48_count;
};
struct pw_draw_temp_struct_zero_init_98 {
    /* @0x1406cd040 (C SYMBOLS-C:144 draw_temp_struct_zero_init, adopted
       verbatim SYMBOLS-only this session): 0x98-byte zero-init struct;
       byte +0x00; qword +0x08/+0x10/+0x20/+0x28/+0x38/+0x40/+0x50/+0x58/
       +0x68/+0x70/+0x80/+0x88; dword +0x18/+0x30/+0x48/+0x60/+0x78/+0x90.
       ctor-zero ONLY (no ring fields); sibling of menu-populate fn
       @0x1406cd0b0 (per-pdata-range band). */
    uint8_t byte00;
    uint64_t q08, q10;
    uint32_t d18;
    uint64_t q20, q28;
    uint32_t d30;
    uint64_t q38, q40;
    uint32_t d48;
    uint64_t q50, q58;
    uint32_t d60;
    uint64_t q68, q70;
    uint32_t d78;
    uint64_t q80, q88;
    uint32_t d90;
};

/* --- touched fields 2026-12-09 23:47 UTC (worker B): submit ctx988 rings
 * (menu-populate + render-submit session; JOIN x6 at per-element reads). --- */
/* render subcontext (ctx988, built by render_subcontext_init @0x1406e8bc0
 * user_defined; caps reserved by render_context_reserve_from_counts
 * @0x14066fcb0 user_defined to next-pow2(max(count,0x20))):
 *   ring318 {array@[+0x318],cap@[+0x320],head@[+0x324],count@[+0x328]} 0xc8
 *     resize200 @0x1408e45a0 (head=0 @e465d) @670755; div @de0e4 JOINED.
 *   ring330 {array@[+0x330],cap@[+0x338],head@[+0x33c],count@[+0x340]} 0xd8
 *     resize216 @0x1408e4170 (head=0 @e422d) @6707ad; div @de29d JOINED.
 *   ring348 {array@[+0x348],cap@[+0x350],head@[+0x354],count@[+0x358]} 0xe0
 *     resize224 @0x1408e4490 (head=0 @e454d) @670805; div @de41a JOINED.
 *   ring378 {array@[+0x378],cap@[+0x380],head@[+0x384],count@[+0x388]} 0xe0
 *     resize224 @6708b5; divs @de5ea/@de77a JOINED.
 *   ring390 {array@[+0x390],cap@[+0x398],head@[+0x39c],count@[+0x3a0]} 0xc8
 *     resize200 @67090d; div @de8f6 JOINED.
 *   ring360 sibling {array@[+0x360],cap@[+0x368],head@[+0x36c],count@[+0x370]}
 *     0xc8 resize200 @67085d (push-side reads mask-safe per B:518-520;
 *     not a submit-read header here).
 * Ctor: subcontext_init zeroes count words [rcx+0x328/340/358/388/3a0]=0
 * @e8e46/e5a/e6e/e96/eaa (+ whole-band zeros). Heads load-only in submit
 * + per-element bodies (zero [+0xc] stores, both censuses fresh).
 * Growers resize200/216/224 = new B names this session (checkpoint
 * user_defined; generic verbatim-cap helpers, NOT masked). */
struct pw_submit_ctx_ring_318 {
    uint64_t entries;   /* +0x318 */
    uint32_t cap;       /* +0x320 */
    uint32_t head;      /* +0x324 */
    uint32_t count;     /* +0x328 */
    /* stride 0xc8; grower slot_array_resize_200 @0x1408e45a0 */
};
struct pw_submit_ctx_ring_330 {
    uint64_t entries;   /* +0x330 */
    uint32_t cap;       /* +0x338 */
    uint32_t head;      /* +0x33c */
    uint32_t count;     /* +0x340 */
    /* stride 0xd8; grower slot_array_resize_216 @0x1408e4170 */
};
struct pw_submit_ctx_ring_348 {
    uint64_t entries;   /* +0x348 */
    uint32_t cap;       /* +0x350 */
    uint32_t head;      /* +0x354 */
    uint32_t count;     /* +0x358 */
    /* stride 0xe0; grower slot_array_resize_224 @0x1408e4490 */
};
struct pw_submit_ctx_ring_378 {
    uint64_t entries;   /* +0x378 */
    uint32_t cap;       /* +0x380 */
    uint32_t head;      /* +0x384 */
    uint32_t count;     /* +0x388 */
    /* stride 0xe0; grower slot_array_resize_224 @0x1408e4490 */
};
struct pw_submit_ctx_ring_390 {
    uint64_t entries;   /* +0x390 */
    uint32_t cap;       /* +0x398 */
    uint32_t head;      /* +0x39c */
    uint32_t count;     /* +0x3a0 */
    /* stride 0xc8; grower slot_array_resize_200 @0x1408e45a0 */
};

/* --- touched fields 2026-12-09 23:44 UTC (worker B): leaf-temp-ring
 * re-verify + @ab0b3/consumer classifier (no join taken this session;
 * leaf join already stands from 22:23, SYMBOLS-B:832). --- */
/* Temp ring T12 (leaf append + finder rereads JOINED 22:23/22:33):
 *   leaf hdr RBX=lea [rcx+0x90] {array@[RBX],cap@[RBX+8],head@[RBX+0xc],
 *     count@[RBX+0x10]} 12B; elem-hdr = elem+0x12a8 {array@+0x12a8,
 *     cap@+0x12b0,head@+0x12b4,count@+0x12b8}; finder coords RBX=elem+0x1218
 *     {array@[RBX+0x90],cap@[RBX+0x98],head@[RBX+0x9c],count@[RBX+0xa0]}.
 *   divs: r8d @0x140495719 (leaf append, JOINED), [rbx+0x98] @0x1404bdc7d/
 *     @0x1404bdd70 (finder rereads, JOINED). Grower resize12 @0x1408e5170
 *     head=0 @e5235 (NOT masked). Heads load-only; drains zero
 *     @0x1404bdccd/@0x1404bddc5; dtors zero @0x1404bc7e7/@0x1404bcd7e.
 * Consumer-af80 ring8 (NEW classifier, NOT joined this session):
 *   hdr = consumer-arg1+0x60 {array@[rbp+0x60],cap@[rbp+0x68],
 *     head@[rbp+0x6c],count@[rbp+0x70]} 8B ptr elems; grow-if-full
 *   max(2cap,0x20) -> resize8 @0x1408e2260 @0x14047eb1c; div r8d
 *   @0x14047eb36 ((head-1)+count)%cap). Consumer arg1 is af80's r14
 *   (param2 entry+0x30 ring owner) per mov rcx,r14 @0x1404ab145 before
 *   call @0x1404ab157 -- so the ring is entry+0x90 inside the 0xf0 entry
 *   (bc6e0 zeroed [entry+0x90]=0x100 @bc7f1-class per 23:33 quote; re-quote
 *   needed before any join -- holder, not header). */
/* CORRECTION 2026-12-09 23:52 UTC (worker B): the entry+0x90 framing above
 * is WITHDRAWN. Fresh bc6e0 quote (worker-B/consumerbirth_20261209.txt):
 * after `add rcx,0x30` @bc7a8 the zero stores land at [rcx+0x60]=0 @bc7d3,
 * qword [rcx+0x68]=0 @bc7d7 (cap+head), [rcx+0x70]=0 @bc7db -- i.e.
 * entry+0x90 array / entry+0x98 cap / entry+0x9c head / entry+0xa0 count
 * are ALL ZERO at birth. The 0x100/-256 stores @bc7f1-823 are the BBOX
 * sentinels at entry+0xc0.. (consumer clamps [rbp+0x90..0xa4] = entry+0xc0..).
 * Ring = entry+0x60-holder (subobj+0x30 ring). JOIN APPLIED at @eb36
 * (see SYMBOLS-B consumer UPDATED line). Grower resize8 head=0 @e2314
 * (NOT masked); dtor dec80 [rbx+0x6c]=0 @ded7a; early-out @bc6fa keeps 0. */
struct pw_af80_consumer_ring8 {
    uint64_t entries;   /* +0x60 rel consumer-arg1 (= entry+0x90) */
    uint32_t cap;       /* +0x68 */
    uint32_t head;      /* +0x6c */
    uint32_t count;     /* +0x70 */
    /* stride 8 (ptr); grower ring_realloc_capacity @0x1408e2260 */
};

/* --- touched fields 2026-12-10 00:0x UTC (worker B): consumer ring8
 * birth re-quote CORRECTION to the 23:44 framing (the prior cycle's
 * appended 23:52 correction block above is CONFIRMED by fresh windows
 * this session, re-quoted not trusted): --- */
/* Consumer hdr (arg1=entry+0x30 owner, rbp=[rcx] @ea8c in consumer):
 *   {array@[rbp+0x60] = entry+0x90, cap@[rbp+0x68] = entry+0x98,
 *    head@[rbp+0x6c] = entry+0x9c, count@[rbp+0x70] = entry+0xa0}
 * 8B ptr elems. Born ZERO (bc6e0 @bc7a8 rcx=entry+0x30: [rcx+0x60]=0
 * @bc7d3, qword [rcx+0x68]=0 @bc7d7 covers cap+head, [rcx+0x70]=0
 * @bc7db). Teardown dec80 @0x1408dec80 ([rbx+0x60]=0 @ded72,
 * [rbx+0x68]=0 @ded76, [rbx+0x6c]=0 @ded7a BOTH arms) + bc6e0 destroy
 * loop calls dec80(entry+0x30) @bc725 per entry before free/realloc.
 * The 0x100/-256 words @bc7f1-823 are BBOX sentinels at entry+0xc0..
 * (entry+0x30 = rcx base; [rcx+0x90] = entry+0xc0). The consumer's
 * clamp band [rbp+0x90..0xa4] = entry+0xc0..0xd4 reads those
 * sentinels, NOT the ring header. af80 [r14+0x60/68/6c/70] accesses
 * = 0 (265 insns).
 * Grower ring_realloc_capacity @0x1408e2260 (union 0x1408e2260..
 * 0x1408e235c, head=0 @e2314) NOT masked. div r8d @eb36 JOINED. */
struct pw_entry90_ring8 {
    uint64_t entries;   /* entry+0x90 (= consumer-arg1+0x60) */
    uint32_t cap;       /* entry+0x98 (= +0x68) */
    uint32_t head;      /* entry+0x9c (= +0x6c) */
    uint32_t count;     /* entry+0xa0 (= +0x70) */
    /* stride 8; grower ring_realloc_capacity @0x1408e2260 (NOT masked) */
};

/* --- touched fields 2026-12-10 00:31 UTC (worker B): vcall+0x120
 * frontier closed negative. Micro-arm T60 header (vcall-result+0x318)
 * has NO grower in image (slot36 sweep: 116 vtables, 8 targets, none
 * cea00-class; 59-site +0x318 census: only the 3 readers). The cea00
 * +0x318 header is a 0x10-PAIR ring on the bf060-owner type -- different
 * header, same offset. Fallback header (def+0xa8) mutators (caf70 /
 * resize60 / cach0-remove) never write the head; caps pow2-or-0.
 * Triple divs @ab0b3/@b0821/@b0c08 STAY DIV. --- */
struct pw_b_t60_dualarm_hdr {
    uint64_t entries;   /* +0x00 */
    uint32_t cap;       /* +0x08 */
    uint32_t head;      /* +0x0c -- never written by quoted mutators */
    uint32_t count;     /* +0x10 */
    /* stride 0x3c; readers af80/b07a0/b0ba0 (STAY DIV);
       fallback grower caf70->resize60; micro grower UNLOCATED */
};
struct pw_b_cea00_pair_hdr {
    uint64_t entries;   /* +0x00 rel owner */
    uint32_t cap;       /* +0x08 */
    uint32_t head;      /* +0x0c */
    uint32_t count;     /* +0x10 */
    /* stride 0x10 (pair); hdr offsets +0x318,+0x330,+0x348,+0x360,
       +0x378,+0x390,+0x3a8,+0x3c0,+0x3d8,+0x3f0 on cea00 owner;
       grower audio_ring_vec_0x10_grow @0x1408e14a0 (NOT masked) */
};

/* --- touched fields 2026-12-10 00:32 UTC (worker B): voxel-terrain census
 * (no new pw_b_ struct; heightfield/sample/commit layouts already in
 * TYPES-B.h from 20:20/20:28/21:10 blocks). Fresh this session:
 * terrain_point_surface_sample 0 int divs; terrain_heightfield_get
 * 0 int divs (2 fdivs); commit 1 int div @31389f (deformation ring,
 * joined 22:31). Sample <=1 get/call (0 on cached/below-water legs). --- */

/* --- touched fields 2026-12-10 00:36 UTC (worker B): cea00-owner birth
 * leg. The ten pair-ring headers (+0x318..+0x3f0 step 0x18) on the bf060
 * arg1 owner: caps pow2-or-0 (cea00 appends grow max(2cap,0x20) into the
 * verbatim-cap grower @0x1408e14a0: newcap==cap ret @e14ac, newcap==0
 * free-leg @e1583 leaves HEAD [+0xc] UNTOUCHED, grow leg zeroes head
 * [rdi+0xc]=0 @e1556). cea00/bf060 write nothing to the headers (533/604
 * insn censuses: [r12+*]=0, [r14+*=state word +0x180 only). Birth of the
 * headers (arg1 = [entry+8] @549f2b / [obj+8] @5de3ba field-derefs) still
 * unquoted -- 10 pair divs STAY DIV. Registry entry shape (owner+0x320
 * ring): {id@+4, arg1@+8, state@+0x10, old-task@+0x18, byte@+0x45}. --- */
struct pw_b_registry_entry_320 {
    uint32_t id;        /* +0x04 (match key in 549c30/549e00) */
    void *arg1;         /* +0x08 (bf060 arg1 / 545250 rdx / 4bfa60 rcx) */
    uint32_t state;     /* +0x10 (==4 gate in 549e00 @e71) */
    void *old_task;     /* +0x18 (destroyed vcall+0 edx=1, then zeroed) */
    uint8_t flag45;     /* +0x45 (byte copied to stack arg) */
    /* ring hdr at owner+0x320 {array,cap@+0x328,head@+0x32c,count@+0x330} */
};

/* ---- worker-B 2026-12-10 (cea00-owner birth quoted; JOIN APPLIED x10) ----
 * 0x408 vehicle-load owner object (ctor vehicle_load_object_ctor_408
 * @0x1404be240, alloc 0x408 at 16 sites; entry creator 0x1405499b0 fills
 * [entry+8] with it). Ten 0x10-pair rings at +0x318+0x18*k, k=0..9:
 *   { uint8_t *array @+0x318+0x18k;        // qword, ctor=0 @be528
 *     uint32_t cap    @+0x320+0x18k;       // ctor qword [array+8]=0 @be52f covers cap+head
 *     uint32_t head   @+0x324+0x18k;       // born 0; grower zero-leg preserves (==0)
 *     uint32_t count  @+0x328+0x18k }      // ctor dword=0 @be536
 * stride 0x18; append slot = ((head-1)+count) & (cap-1) after JOIN
 * (grow-if-full max(2cap,0x20) via audio_ring_vec_0x10_grow KEPT).
 * Class fingerprint: byte @+0x2a4 (ctor @be457; second bf060 path gates
 * [obj+8]+0x2a4 @5de184). State machine on the 0x98 entry @owner+0x320:
 * +0x10: 1 alloc (5499b0) -> 2 enqueue (549660) -> 4 promote (54ba40) ->
 * 5 finalize (549e00). */

/* ---- worker-B 2026-12-10 (owner+0x320 ring birth quoted; JOIN APPLIED x10) ----
 * Container object (ctor c_vehicle_local_container_ctor @0x140549540,
 * embedded at scene+0x4990 @0x1405e6df6 / game+0xb67b0 @0x1408995cc; E8=2).
 * Registry ring header at +0x320 { uint8_t *array @+0x320;
 *   uint32_t cap @+0x328; uint32_t head @+0x32c; uint32_t count @+0x330 }
 * stride 8 (ptrs to 0x98 entries). Born ZERO: lea rax,[rsi+0x320] @549627;
 * [rax]=0 @549633; qword [rax+8]=0 @549636 covers cap+head; dword
 * [rax+0x10]=count=0 @54963a (ebp=0 @54955a). Mutators: ONLY the 5499b0
 * append (grow max(2cap,0x20) @549bd7-e2 -> resize8, head LOAD+dec-in-reg,
 * count++ store @549bf6), the 549c30 erase (count-- @549da7; empty-leg
 * {[rsi]=0 @549db8,[rsi+8]=0=cap @549dbf} head untouched; shrink ->
 * resize8 @549dd8), and grower ring_realloc_capacity @0x1408e2260
 * (verbatim cap @e2337; grow leg head=0 @e2314; zero leg @e2341 frees +
 * {[rdi]=0 @e234b,[rdi+8]=cap=0 @e2353} head [+0xc] untouched == born 0).
 * ZERO stores to [+0x32c] in all five fns fresh (owner320 census). Walk
 * slot = (head+idx)&(cap-1) after JOIN (10 divs: 5499b0 append @549c02,
 * 549c30 x6 @549c85/cb5/ce1/d55/d82/d8c, 549e00 @549e56, 549660 @5496b4,
 * 54ba40 @54ba8a). NOT in family: 549e00 @54a07c div [r8+8] on the 0x408
 * entry-object's own ring (STAYS DIV). */
struct pw_b_container_registry_ring320 {
    uint64_t entries;   /* container+0x320 */
    uint32_t cap;       /* +0x328: pow2-or-0 (ctor 0 + grow max(2cap,0x20)) */
    uint32_t head;      /* +0x32c: born 0, never written == 0 */
    uint32_t count;     /* +0x330 */
    /* container vtable 0x140b51298 @549557; queues @+0x88/+0x178;
       inline task @+0x268 */
};

/* ---- worker-B 2026-12-10 (excl7 re-verify; builder [rsi+8] x12
 * PARTITION settled: 5 joined-648 stand; 7 excluded STAY DIV on two
 * OTHER headers; NO join spent this session) ----
 * 648-header JOIN (23:08) re-verified fresh: all five sites' last rsi
 * define = lea [r15+0x648] @a7e0 (x4) / @b09c (x1). No new join.
 * A-div @4896b8: rsi = builder arg3 = lea [rdi+0x408] @aac2b in parent
 * 0x1404aaa00 (vehicle_body_rings_populate_parent). Header
 * {array@+0x408, cap@+0x410, head@+0x414, count@+0x418}, 8B ptr
 * elems (stride [rax+rdx*8] @96be, vcall [rax+0xc0] @96c5). Sole
 * append owner 0x1404ac2fa (23:15). Birth/grower for +0x408 ring
 * UNQUOTED (parent window = leas only; builder never grows rsi --
 * 16 in-builder grower receivers r14/rbx/r13/[rsp+0x30]/[r12+0x30], 0
 * rsi). STAYS DIV pending vehbody-class ctor quote.
 * Cascade-six @489d37..@a51f: rsi = [rbp+0x2c0] FRAME SLOT (builder
 * 1111-node iterator cursor; dword def+0x30-1 @b12a, qword node-link
 * cursor @b65b, 0 @b84a, ebx @b8c2). Slots read as {array,cap@+8,
 * head@+0xc,count@+0x10} only inside the cascade walk (shared loop
 * idx edi @d30, gate cmp edi,[rsi+0x10] @a68a). Vcall cascade
 * +0xc0/+0x1a8/+0x1c8/+0x1a0/+0xa8/+0x1e0, matrix3x3 check 0x140327ce0
 * user_defined ev_f643a23c... between each. NOT a ring -- STAYS DIV
 * PERMANENTLY (no head/cap/count discipline exists).
 * Stack-ring [rsp+0x30] {array,cap@+0x38,head@+0x3c,count@+0x40}:
 * born {0,0,?,?,0} @aa7-cb5 (head unwritten == 0 stack-garbage-free by
 * construction? NO -- head word is unwritten stack; grower zeroes it
 * on first grow @e2314 class, and clear_all @be1b0 zeroes head @be285
 * on the cap==0 leg). Append divs @489af1/@489c6b + be1b0 drain div
 * @be1e7 JOIN-CANDIDATE next session (head discipline discharged by
 * grower+clear legs; count==0 gates @c5d/@c96 kept).
 * slot_array8_clear_all @0x1408be1b0 (B name this session,
 * user_defined): drain+free+zero twin of resize8. */


/* --- touched-fields 2026-12-10 (stackring session): builder stack ring +
 * sibling ring + A3 header + counter slot. All layouts re-quoted fresh
 * (worker-B/stackring{,2,3,4,5}_20261210.txt); offsets are header-relative. */
struct pw_b_builder_stack_ring_30 { /* [rsp+0x30] frame temp, 8B elems */
    void *array;        /* +0x00 [rsp+0x30] */
    uint32_t cap;       /* +0x08 [rsp+0x38] pow2-or-0 by induction */
    uint32_t head;      /* +0x0c [rsp+0x3c] LIVE pop-front @bb34: (old-1) mod cap */
    uint32_t count;     /* +0x10 [rsp+0x40] */
}; /* born x4 {0,0,0} @aa7/@af61/@cca/@bdb7; grown x6 resize8; divs STAY DIV */
struct pw_b_builder_sibling_ring_m38 { /* [rbp-0x38] frame temp, 8B elems */
    void *array;        /* +0x00 [rbp-0x38] */
    uint32_t cap;       /* +0x08 [rbp-0x30] */
    uint32_t head;      /* +0x0c [rbp-0x2c] load-only (0) in builder+dispatch */
    uint32_t count;     /* +0x10 [rbp-0x28] */
}; /* born @c0af {0,0,0} r13=0; grow edx=0x20 @c0df; cleared be1b0 @c266;
      divs @c0fa/@c218 MASK-CANDIDATE next session (dispatch excluded) */
struct pw_b_vehicle_body_a3_header { /* body+0x408 T8 arg-ring, 8B elems */
    void *array;        /* +0x408 */
    uint32_t cap;       /* +0x410 pow2-or-0 (register grows) */
    uint32_t head;      /* +0x414 born 0 @49a5a7 qword; builder load-only */
    uint32_t count;     /* +0x418 */
}; /* ctor @49a390 {{[+0x408]=0 @a5a0,[+0x410]=0q @a5a7,[+0x418]=0 @a5ae}};
      sibling A2 @+0x3f0 via lea @a58a; builder arg3 r8->rsi @589d */
struct pw_b_builder_counter_slot_48 { /* [rsp+0x48] NOT a ring */
    uint32_t counter;   /* +0x48 loop counter inc/cmp; [rsp+0x50]=match ptr */
}; /* no header shape, no grower, no div -- false lead closed */

/* --- touched-fields 2026-12-10 (siblingesi session): sibling ring JOINED
 * x2; dispatch ESI settled + count-gated grow. Re-quoted fresh
 * (worker-B/siblingesi{,2}_20261210.txt). */
struct pw_b_builder_sibling_ring_m38_v2 { /* [rbp-0x38] frame temp, 8B elems -- JOINED x2 */
    void *array;        /* +0x00 [rbp-0x38] */
    uint32_t cap;       /* +0x08 [rbp-0x30] pow2-or-0: 0 ->0x20 literal ->2^k */
    uint32_t head;      /* +0x0c [rbp-0x2c] ==0 always (born/grown/cleared 0; load-only) */
    uint32_t count;     /* +0x10 [rbp-0x28] */
}; /* born ONCE {[rbp-0x38]=r13 @c0af,qword [rbp-0x30]=0 @c0b3,[rbp-0x28]=r13d @c0bb}
      r13=0 xor @bb90; builder grow literal 0x20 @c0df; dispatch grow max(2cap,0x20)
      COUNT-GATED @849/84c, esi@855==0x20 by dataflow (inc-esi @5c0 dead);
      cleared be1b0 @c266 + re-zero @c27e-292; divs @c0fa/@c218 JOINED (mask);
      dispatch @c878/@c8b5 EXCLUDED (shared fn); lea escapes = 3 */

/* --- touched-fields 2026-12-10 (a3reopen session): A3 header v2 -- STAYS DIV. --- */
struct pw_b_vehicle_body_a3_header_v2 { /* body+0x408 T8 arg-ring, 8B elems -- STAYS DIV */
    void *array;        /* +0x408 */
    uint32_t cap;       /* +0x410 pow2-or-0 (register max(2cap,0x20) via resize8) */
    uint32_t head;      /* +0x414 born 0 @a5a7 qword; UNSAFE: pop-front adv helpers write live heads on this shape */
    uint32_t count;     /* +0x418 */
}; /* born ctor @49a390 {{[+0x408]=0 @a5a0,[+0x410]=0q @a5a7,[+0x418]=0 @a5ae}} r14=0 xor @a3bd;
      sole append register @ac270 floor 0x20 @ac2a9 grow @ac326; builder arg3 r8->rsi @589d,
      [rbp+0x2c0] home algebra ([rax+0x18]=r8 @9527, rbp=[rax-0x2a8] @953a); scan @ac3d0 A3 leg
      head-clean; clears @bc1c/@bd104 head-zero. adv1 @0x1408d2320 [rbx+0xc]=edx @2355 /
      adv2 @0x1408bc1a0 [rbx+0xc]=eax @1c0 = live pop-fronts (callers NEVER body+0x408 direct);
      seven builder divs STAY DIV (head==0 not quotable; indirect pass residual) */
struct pw_b_ring_adv_popfront_320 { /* generic {array,cap,head,count} pop-front helpers, 8B elems */
    void *array;        /* +0x00 */
    uint32_t cap;       /* +0x08 */
    uint32_t head;      /* +0x0c LIVE-WRITTEN (head+1 mod cap) by adv1/adv2 */
    uint32_t count;     /* +0x10 count-- per pop */
}; /* adv1 0x1408d2320 (133 B): slot=head%%cap div @2320+0x1d, next=(head==cap-1?0:head+1)
      cmovne @2351 store @2355; adv2 0x1408bc1a0 (106 B): eax=(head==cap-1?0:head+1) @1b9-1bd
      store @1c0, shrink jmp 0x1408e4bf0. Callers: adv1 rcx=elem+0x18/@[rcx] rings;
      adv2 rcx=[rdi+0x748] / owner+0x18 subobj. NEVER body+0x408 direct (18+2 E8 census) */

/* --- touched fields: 0x408-object obj+0x0 ring + pop-front adv heads (2026-12-10, worker-B obj408d) ---
   The 0x408-class object (ctor @0x1404be240, 0x408 B, stamp byte +0x2a4=4)
   carries at its +0x0 a GENERIC 8B ring header {array@+0x0,cap@+0x8,head@+0xc,
   count@+0x10} -- the SAME shape as vehbody A2/A3/A4, the builder stack ring,
   and every slot_array8_* helper. Born zero in the ctor low band:
     qword [rcx]=rsi @0x1404be261, qword [rcx+8]=rsi @be264 (cap+head),
     dword [rcx+0x10]=esi @be268, rsi=0 xor @be25f; then nine more identical
     zero triples on rax=rcx+0x18.. subobjects @be2ae..@be362.
   Readers (pure walks, ZERO [reg+0xc] stores): finalize @0x140549e00 loop
   (div [r8+8] @54a07c, r8=[rbx+8]) + builder bf060 @0x1404bf060 (nine div
   [r14+8] sites, r14=arg1) + per-elem finalize @0x1404a5830 (no divs at all,
   ZERO [reg+0xc] stores). NO quotable appender/grower with rcx==obj+0x0:
   bf060's sole resize8 call passes rcx=rbx (different ring); 549e00 frag has
   zero resize8 calls; whole-binary resize8 E8=3060 (shared grower).
   VERDICT (same standard as A3 01:05): STAYS DIV -- birth clean but the
   shape is generic and its pop-front writers are shared binary-wide.
   Pop-front advance helpers (the ONLY live [reg+0xc] writers on this shape
   besides builder @bb34 stack-ring leg):
     @0x1408d2320 slot_array8_pop_front_advance (133 B): [rbx+0xc]=edx @d2355.
     @0x1408bc1a0 slot_array8_pop_front_advance_shrink (106 B): [rbx+0xc]=eax
       @bc1c0 + count-- + shrink jmp @8e4bf0.
   Their 20 direct callers pass elem-field leas / [rdi+0x748] / owner+0x18 --
   ZERO body+0x408 and ZERO 0x408-this passes (obj408d E). Indirect/virtual
   pass remains unexcludable statically (recorded residual, both families).
   Remove-at-index @0x1408be090 slot_array8_remove_at_index (282 B): walks
   (head+idx)%cap, unlinks elem chain, shift-down, count--; head never
   written; shrink via resize8 when count<cap>>1 && cap>0x20. 3 callers. */

/* --- touched fields: render push family + AABB leaf (2026-12-10, worker-B pushfam) ---
   0x140185020 aabb_compute_from_box_and_transform (1681 B, 352 insns):
     out[6] doubles @rcx (min xyz @+0..+0x10, max xyz @+0x18..+0x28 -- zeroed first);
     xform_rdx = 3x4 double matrix, 12 words read @+0,+8,+0x10,+0x20,+0x28,+0x30,
       +0x40,+0x48,+0x50,+0x60,+0x68,+0x70 (disp set {0,8,16,32,40,48,64,72,80,96,104,112});
     box_r8 = mn/mx pair, 6 doubles @+0..+0x28 (disp set {0,8,16,24,32,40}).
     8 corner matvecs + 42 min/maxsd folds; ZERO int/FP divs, ZERO allocs.
     Init loop: 8x vec3_zero3 @0x140141c00 (1 static site, loop-carried) on
       stack vec3 temps stepping +0x18; cookie call @0x14095c3a0 x1/site.
   0x140141c00 vec3_zero3 (17 B): [rcx]=[rcx+8]=[rcx+0x10]=0, ret @+0x10.
   Push family (all: count==cap gated grow max(2cap,0x20) VERBATIM via
   stride grower, ONE div by cap reg, head dec-in-reg @div, ZERO back-branches,
   ZERO heap allocs; ctor for ctx+0x988 rings unquoted -- mask NOT claimed):
     671b40 e8_b   hdr ctx+0x168 {arr,cap@+0x170,head@+0x174,cnt@+0x178} stride 0xe8 grow @8e4d00 div r10d @671bc0 memcpy 0x80 x2 + pack x2
     672270 e8    hdr ctx+0x1b0 {arr,cap@+0x1b8,head@+0x1bc,cnt@+0x1c0} stride 0xe8 grow @8e4d00 div r10d @6722f0 (B:518 mask-safe site stands)
     673080 c8    hdr ctx+0x318 {arr,cap@+0x320,head@+0x324,cnt@+0x328} stride 0xc8 grow @8e45a0 div r10d @673100 (B:520 stands)
     673920 c8_b  hdr ctx+0x360 {arr,cap@+0x368,head@+0x36c,cnt@+0x370} stride 0xc8 grow @8e45a0 div r10d @6739a0 (B:510 stands)
     674370 e8_c  hdr ctx+0x2d8 {arr,cap@+0x2e0,head@+0x2e4,cnt@+0x2e8} stride 0xe8 grow @8e4d00 div r10d @6743f0 (NEW this session)
     6745e0 e8_t  hdr ctx+0x258 {arr,cap@+0x260,head@+0x264,cnt@+0x268} stride 0xe8 grow @8e4d00 div r10d @674660 (B:519 stands)
     674870 e8_tb hdr ctx+0x300 {arr,cap@+0x308,head@+0x30c,cnt@+0x310} stride 0xe8 grow @8e4d00 div r9d  @6748e7 (NEW; r9d variant)
     6755a0 quad  hdr ctx+0x450 {arr,cap@+0x458,head@+0x45c,cnt@+0x460} stride 0x80 grow @8e58d0 div r8d  @6755fb (B:521 stands)
     675a50 3c   hdr ctx+0x558 {arr,cap@+0x560,head@+0x564,cnt@+0x568} stride 0x3c grow @8e3f60 div r10d @675aab (NEW; no copies)
   0x140179da0 mat4_double_to_float16 (74 insns): 16x movsd [rdx+0..0x78] ->
     16x cvtpd2ps -> 16x movss [rcx+0..0x3c]; ZERO calls/divs/loops. Per e8/c8
     push: 2 calls (= 2x 128B packs). Whole-.text E8=118. */
struct pw_b_aabb6_doubles {
    double mn[3];       /* +0x00 out[0..2] */
    double mx[3];       /* +0x18 out[3..5] */
}; /* 185020 out; xform 3x4 @rdx (12 words); box mn/mx @r8 (6 words) */
struct pw_b_render_ctx_ring_hdr { /* generic {array,cap,head,count} in 0x988 ctx */
    void *array;        /* +0x00 hdr+0 */
    uint32_t cap;       /* +0x08 pow2-or-0 by grow idiom (ctor unquoted) */
    uint32_t head;      /* +0x0c dec-in-reg at div; born value unquoted */
    uint32_t count;     /* +0x10 count==cap grow gate */
}; /* instances: +0x168(e8_b) +0x1b0(e8) +0x258(e8_t) +0x2d8(e8_c) +0x300(e8_tb)
      +0x318(c8) +0x360(c8_b) +0x450(quad) +0x558(3c) -- strides 0xe8/0xc8/0x80/0x3c */

/* 2026-12-10 01:26 UTC (worker B): render subctx (0x988) push rings -- head==0
   invariant now quoted. render_subcontext_init @0x1406e8bc0 zeroes all 9 ring
   headers (array/cap/head/count all zero) and a whole-.text non-stack store
   census shows 0 stores to any of the 9 head offsets {+0x174,+0x1bc,+0x234,
   +0x264,+0x27c,+0x324,+0x36c,+0x45c,+0x564} outside the ctor (the only
   apparent +0x36c hits @0x94eb5 are a different struct). Caps are pow2-or-0 by
   the shared grower resize8 @0x1408e2260 (max(2cap,0x20), verbatim-cap
   early-out). So all 9 push divs join (mask): slot=(count-1)&(cap-1). Grower
   and clear_all are NOT masked (shared). Corrected header bases: ctx+0x228
   (674370), ctx+0x270 (674870), ctx+0x318 (673080); the other six stand
   (+0x168/+0x1b0/+0x258/+0x360/+0x450/+0x558). */

/* --- holder +0xca0 occupancy census addendum (2026-12-10, holder_ca0{,b}_20261210) ---
   SETTLED: cached_timestep_divisor_ca0 is FSM-only storage, never sourced
   from physics_timestep. Writers (direct [holder+0xca0] only): ctor 180.0f
   @0x140741ccc + serializer 60/120/180 immediates @0x140746664/0x140746678/
   0x140746697. Reader forcing it into the task: movss [[scene]+0x6778] (=task+0xb8)
   @0x1407466b5 on EVERY pass reaching submit (light or heavy). Consumer
   update_thread_task @0x1405e6870 divides 1.0/[task+0xb8] @0x1405e68cd but
   REPLACES it with constant 1/60 @0x1405e68e4 when DAT_140cef64f==0 (light).
   Countdown divisor_countdown_ca4: 1800 ctor -> 900 resets @0x140746626;
   decremented @0x14074648b only on gate==0 passes; gate!=0 freezes FSM.
*/

/* 2026-12-10 01:40 task-churn touched-fields addendum (fresh anchored census,
   worker-B/taskchurn2_20261210.txt + taskchurn3_20261210.txt): the per-vehicle
   threaded task is allocated FRESH every submit pass and destroyed before reuse:
   vehicle_body_tick_submit_all @0x1404bd460 does mov ecx,0x110 / call
   aligned-alloc @0x1404bd752-757, _Mtx_init @0x1404bd785, signal ctor
   @0x1404bd7a1, [task+0xb0]=0 @0x1404bd7a7, vtable threaded_tick_task @0x140b4c7f0
   @0x1404bd7b5, [task+0xb8]=body @0x1404bd7b8, byte [task+0xc0]=1 @0x1404bd7bf,
   args @+0xc8..0x108; previous task at body+0x14b0 destroyed via vcall[rax]
   edx=1 @0x1404bd84f (slot0 @0x1404bc720 frees the 0x110 block via 0x14095c65c
   iff edx&1); new task stored @0x1404bd851, queue-submit @0x1404bd85e.
   thread_task_queue_submit @0x14017d580: [task+0xb0]=1 @0x14017d59a, queue
   mutex lea [rcx+0x38] @0x14017d5a1, ring hdr {array@+0x18, cap@+0x20,
   head@+0x24, count@+0x28}, grow-if-full max(2cap,0x20) via ring_realloc_
   capacity @0x1408e2260 @0x14017d5fb, slot div r8d @0x14017d615. */
typedef struct pw_b_thread_task_queue_ring_touched {
    uint8_t  pad_000[0x18];
    void    *array_018;        /* +0x18 task-ptr array */
    uint32_t cap_020;          /* +0x20 capacity (DIV modulus, grow max(2cap,0x20)) */
    uint32_t head_024;         /* +0x24 head (read dec-in-reg at append) */
    uint32_t count_028;        /* +0x28 count */
} pw_b_thread_task_queue_ring_touched;

/* 2026-12-10 01:44 particle-ring touched-fields addendum (fresh anchored
   censuses, worker-B/particle751{,b,c,d}_20261210.txt): threaded-tick
   particle sources are READ-ONLY ring picks (heads never stored in the
   ticks); main particleB/tail rings are pop-front (head live).
   particleA cfg = body+0x5d0 FIXED array {arr@+0x38, count@+0x40} stride 0x78
     (spawn writes empty-flag slots; no grow, no ring header);
   particleA src = body+0xff8 {arr@+0, cap@+8, head@+0xc, cnt@+0x10} stride 0x38,
     accesses = gate-cmp + 2 loads + div + base, zero stores (read-only pick);
   particleB main = body+0x620 {arr@rsi, cap@+8, head@+0xc LIVE pop-front @fbf37,
     cnt@+0x10} grows via ring38 @0x1408e2470 (head=0 on realloc @0x1408e251e);
   particleB srcs = body+0xff8 (r15) / body+0x1010 (rbp) / body+0x1028 (r13),
     head loads only, zero stores (read-only picks, rand%count then %cap);
   tail frag @0x1402fc880 = separate entry, same pop-front class on rcx ring;
   queue (submit @0x14017d580) ring = {arr@queue+0x18, cap@+0x20, head@+0x24,
     cnt@+0x28}, grow via resize8 @0x1408e2260 (head=0 @2314); head discipline
     UNPROVEN (no [head] store in submit; consumer unlocated) => div @615 stays. */
typedef struct pw_b_particle_src_ring_touched {
    void    *array_000;        /* +0x00 */
    uint32_t cap_008;          /* +0x08 pow2-or-0 via ring38/resize8 grows (verbatim newcap) */
    uint32_t head_00c;         /* +0x0c read-only in ticks; zeroed on realloc; live only on pop-front mains */
    uint32_t count_010;        /* +0x10 (particleA: WORD count read via movzx) */
} pw_b_particle_src_ring_touched;

/* 2026-12-10 02:01 UTC (worker B): thread-task queue lifecycle -- consumer
   LOCATED, submit div permanently STAYS DIV (fresh anchored
   worker-B/queueconsumer9_20261210.txt; checkpoint-B renames
   thread_task_queue_worker_loop/ctor/shutdown readbacks user_defined).
   Queue object (queue base = submit rcx / ctor rcx / worker rbx):
   +0x00 thread handle (16B, ctor movups @d345) + +0x10 byte spawned-flag
   +0x18 void* array (task ptrs, stride 8) +0x20 u32 cap +0x24 u32 head
     (LIVE FIFO cursor) +0x28 u32 count +0x30 void* in_flight (worker only)
   +0x38 mutex (MSVC _Mtx, init edx=2 @d26c) +0x88 condvar object
     (signal ctor @d28c; broadcast lea [q+0x90] @d425/@631)
   +0xd8 byte shutdown flag (worker waits; shutdown sets 1 @d417)
   +0xe0 char* thread_name (strlen copy; freed @d4ec).
   submit @0x14017d580: slot=((head-1)+count)%cap div @615, grows via
   resize8 @0x1408e2260 (head=0-on-realloc @2314 -- NOT masked, shared).
   worker @0x14017d660: slot=head%cap div @714, head=(head==cap-1?0:head+1)
   stored @73c, count-- @73f, dispatch [task_vtbl+8]=run @786,
   [task+0xb0]=0 @78d, mutex [task+0x10] xchg [task+8],1 @7d9 +
   broadcast [task+0x68] @7e0. Ring is POP-FRONT: @615 mask-NOT-OK.
   ctor @0x14017d220: birth zeros (cap+head jointly zeroed by qword
   [rcx+0x20]=0 @d250); spawns worker via 0x1409b771c(r8=trampoline
   @0x140956750, r9=wrapper{[q],lea worker}).
   shutdown @0x14017d3c0: cancel-drain xchg state=2 divs @457/@470
   (also STAY DIV), array free + head reset 0 @54b (teardown only). */
typedef struct pw_b_thread_task_queue_touched {
    uint8_t  pad_000[0x18];
    void    *array_018;        /* +0x18 */
    uint32_t cap_020;          /* +0x20 */
    uint32_t head_024;         /* +0x24 POP-FRONT LIVE (worker store @0x14017d73c) */
    uint32_t count_028;        /* +0x28 */
    void    *inflight_030;     /* +0x30 worker-only current task */
    void    *mutex_038;        /* +0x38 _Mtx object (embedded) */
} pw_b_thread_task_queue_touched;
/* particle-source feeder addendum (worker-B/particlefeeder{,2,3}_20261210):
   body+0xff8/+0x1010/+0x1028 src rings: feeder/grower NOT located (ring38
   72-site rcx census shows no [reg+0xff8/0x1010/0x1028] lea; disp32 hits
   are stack-immediate false positives). Src-div caps remain UNPROVEN;
   particleA @751 + particleB srcs x5 stay HELD. */

/* 2026-12-10 02:06 particle src-ring birth hunt addendum (worker-B/bodyctor{,_4,_5,_6}_20261210.txt):
   vehicle body = 0x14f8 alloc (0x1404bd298/0x1404c73b0/0x1404c76a6 mov ecx,0x14f8).
   body ctor 0x14049a390 effective stores: 0x220..0x730 (+tick ctor call @+0x738,
   0x1218..0x13b0, 0x1478..0x14f0); GAP body+0x730..0x1218 except tick ctor.
   tick state @ body+0x738 (size 0x908 to tick+0x908, stores to tick+0xad8 in a
   second subobject); tick 0x3a-loop zeroes 12B entries at tick+0x250+0xc*k.
   particle src headers (body+0xff8/tick+0x2c0, +0x1010/tick+0x2d8, +0x1028/tick+0x2f0):
   NO birth store quoted in body ctor, tick ctor, reset 0x140482710, or 0x1403aaf20;
   whole-binary anchored hunt (25,384 fns) finds no body-class writer -- feeder
   writes via computed base or post-init populate path not yet located.
   Particle divs @751/@fc1b6/@fc1c2/@fc39a/@fc3a4/@fc4cb STAY HELD. */
typedef struct pw_b_particle_src_ring_touched_v2 {
    void    *array_000;        /* +0x00 */
    uint32_t cap_008;          /* +0x08 UNPROVEN (birth unlocated) */
    uint32_t head_00c;         /* +0x0c read-only in ticks */
    uint32_t count_010;        /* +0x10 */
} pw_b_particle_src_ring_touched_v2;

/* --- touched fields 2026-12-10 02:12 UTC (worker B): per-element submit
 * block/program structure (state-churn sizing; no join taken). --- */
/* render_submit_pass_per_element_submit @0x1406de000 (2782 B): six blocks,
 * each = [disable-loop(prev prog) + UseProgram(0) + UseProgram(next
 * [r13+SLOT]+0x50) + enable-loop + UniformMatrix4fv] then ring walk.
 * Slots: blk1 [r13+0x2508] ring318 c8; blk2 [r13+0x2568] ring330 d8;
 * blk3 [r13+0x2568] ring348 e0 (same slot as blk2, re-bound);
 * blk4 [r13+0x2530] ring378-first e0; blk5 [r13+0x2530] ring378-second e0
 * (same slot as blk4, re-bound); blk6 [r13+0x2600] ring390 c8 inline.
 * Program object: +0x50 program handle, +0x468 loc table (16B entries,
 * loc dword @+0x468+16*i in funnel loads via [base+rax*8+0x468] with
 * rax=idx*2), +0x4e0 attrib count. Attrib loops at every block boundary
 * (enable FF15 [0x140ce6da0] x6, disable FF15 [0x140cec600] x6 in fn).
 * Per-entry: elem+0x90 AABB (6 planes), elem+0xc1 cull byte,
 * elem+0xc2 mode byte (blk1 gate), elem+0xc count, elem+0x8 index-base,
 * elem+0xc8 mesh ptr, elem+0xd4/[0x48] instanced args (blk2/3),
 * elem+0xd8 blend base (blk4/5), elem+0xdc addend (blk3).
 * Helpers: draw_c @0x14092b1f0 (207 B, ring318), draw_b @(0x14092b630)
 * (407 B instanced, ring330/348), draw @0x1406796c0 (275 B, ring378x2),
 * inline tail in blk6. Compose @0x1401e7ec0 x4 (blk1/4/5/6). */

/* --- touched fields 2026-12-10 02:21 UTC (worker B): tick+0x738 reset ring
 * (vehicle_body_reset_tick_state @0x140482710, tick_state_ctor @0x14049aa70).
 * tick+0x738 {array@+0x00,cap@+0x08,head@+0x0c,count@+0x10} 8B elems,
 * body+0x1470. Birth zero (ctor qword [rax+8] covers cap+head).
 * Cleared (count-gated drain) by slot_array8_clear_all @0x1408be1b0 at
 * reset sites @0x140482828/@0x140482904 (div @be1e7). Tick never reads it.
 * Distinct from tick+0x830/848 working rings (STAY DIV, never filled). */
typedef struct pw_b_tick_reset_ring_738_touched {
    void    *array_000;        /* +0x00 */
    uint32_t cap_008;          /* +0x08 */
    uint32_t head_00c;         /* +0x0c */
    uint32_t count_010;        /* +0x10 */
} pw_b_tick_reset_ring_738_touched;

/* --- append leg 2026-12-10 02:22 UTC (worker B): tick+0x738 append in
 * vehicle_body_slot_weights_build @0x140486db0. Grow-if-full @0x140487ee7
 * (count==cap -> grow max(2cap,0x20) via @0x1408e2260 @0x140487efe), count++
 * @0x140487f0c, slot=((head-1)+count)%cap div r8d @0x140487f18 -- JOINED
 * (mask). Shared drain div @0x1408be1e7 NOT masked (pop-front instance). */

/* 2026-12-10 02:38: scene_render_traversal getter loop bound (worker-B). */
struct pw_b_traversal_getter_ring_touched {
    /* arg2 = [rbp-0x78] in giant @0x1406be1b0 (rdx homed @0x1406be24c, sole store);
       ring hdr = arg2+0xbae60: {array@+0x00, cap@+0x08, head@+0x0c, count@+0x10} 160B elems.
       Trip count recomputed per iteration via ring_count_get @0x14019dd90 (count = [hdr+0x10]);
       getter @0x1408d08d0 has NO in-body gate -- caller gate @0x1406c9a0f/test @9a14 + backedge @9bb6.
       Caps/head discipline for THIS instance unproven (22:54 withhold stands). */
    void *array_bae60;      /* +0xbae60 */
    uint32_t cap_bae68;     /* +0xbae68 */
    uint32_t head_bae6c;    /* +0xbae6c */
    uint32_t count_bae70;   /* +0xbae70 */
};

/* --- touched fields 2026-12-10 02:44 UTC (worker B): T24 erase family ring
 * headers (0x18-elem {array@+0x00,cap@+0x08,head@+0x0c,count@+0x10}).
 * Three DISTINCT instances of slot_array24_erase_at @0x1408bd120
 * (E8 = exactly 3 sites: @0x14048b845 / @0x1404a53ba / @0x1404a55fa):
 *  (1) tick+0x648 = body+0x738+0x648 (builder scan @b798 JOINED 23:08;
 *      erase @b845 after vec3 append2 @b82a). Birth zero in tick ctor
 *      @0x14049aa70 {qword [rsi+0x650]=0 @ace0 cap+head, [rsi+0x658]=0 @ace7}.
 *  (2) comp+0x510 ring in @0x1404a51d0 (grow resize24 @5286).
 *  (3) comp+0x528 ring in @0x1404a5410 (grow resize24 @54c1, twin of 2).
 * Erase body: 2 divs/step [hdr+8] @0x1408bd152/@15e, shift-left 24B copies,
 * count-- @18d, empty-leg frees {array,cap} @19e-1a3 (head untouched),
 * shrink resize24 @1c1. ZERO head stores. All erase divs STAY DIV
 * (distinct instances; per-instance head-birth for (2)/(3) unquoted).
 * Distinct from tick+0x738 8B ring (append @0x140487f18 JOINED 02:22,
 * fn @0x140486db0) and vec3 RingB-elem+0x18 ring ([rbp-0x20], append2
 * @0x14048b82a JOINED 23:06). */
typedef struct pw_b_tick648_t24_ring_touched {
    void    *array_000;        /* +0x00 (tick+0x648 / comp+0x510 / comp+0x528) */
    uint32_t cap_008;          /* +0x08 */
    uint32_t head_00c;          /* +0x0c */
    uint32_t count_010;        /* +0x10 */
} pw_b_tick648_t24_ring_touched;

/* --- touched fields 2026-12-10 03:07 UTC (worker B): twin-owner T24 ring birth
 * quotes (0x18-elem {array@+0x00,cap@+0x08,head@+0x0c,count@+0x10}).
 * Instance (2) comp+0x510 (0x1404a51d0 walk/grow/erase) and (3) comp+0x528
 * (0x1404a5410 twin) -- owner classes quoted this session:
 *  - c_scene_vehicle_component_0710_ctor @0x1403380b0 (alloc 0x710, E8 x2:
 *    factory @0x14046107c + twin factory @0x1404bc40f): BOTH headers born
 *    zero (rbp=0): [rbx+0x510]=0,[rbx+0x518]=0(qword cap+head),
 *    [rbx+0x520]=0,[rbx+0x528]=0,[rbx+0x530]=0(qword cap+head),
 *    [rbx+0x538]=0 @0x1403383fa..@0x14033841b. This is the clean T24 birth.
 *  - c_scene_vehicle_component_0830_ctor @0x1403aaa50 (alloc 0x830, E8 x2):
 *    same band BUT [rsi+0x510]=rax and [rsi+0x538]=rax are VTABLE pointers
 *    (lea 0x140b8de58@3aaa66 -> [rsi]; subobj stamps @3aaab5/@3aab1f) --
 *    layout coincidence, NOT ring arrays. +0x510/+0x528 offsets are
 *    class-specific; ring identity follows the object class, not the offset.
 * dt120 erase divs @0x1408bd152/@15e STAY DIV: the patch site is the shared
 * erase body serving three instances; a per-instance birth quote cannot
 * scope a mask on the shared body without rewriting other instances.
 * Growing for comp instances: 51d0 resize24 @0x1404a5286 / 5410 @0x1404a54c1
 * head=0 [rdi+0xc]=0 @0x1408e19f5 (verbatim-cap, 145 E8 sites, NOT masked).
 */
typedef struct pw_b_twin_owner_ring_touched {
    void    *array_000;        /* +0x510 rel (0710 ctor: born 0 @3383fa) */
    uint32_t cap_low_008;      /* +0x518 rel (born 0, qword with head) */
    uint32_t head_low_00c;     /* +0x51c rel (born 0) */
    uint32_t count_010;        /* +0x520 rel (born 0) */
    /* second ring at +0x18: {+0x528 array,+0x530 cap,+0x534 head,+0x538 count} born 0 @33840e..41b (0710) */
    void    *array2_018;       /* +0x528 rel */
    uint32_t cap2_low_020;     /* +0x530 rel */
    uint32_t head2_low_024;    /* +0x534 rel */
    uint32_t count2_028;       /* +0x538 rel */
} pw_b_twin_owner_ring_touched;

/* (2026-12-10) Per-element submit ctx rings (rbx = p6 / [rbp+0x6f]) and r13 helper-block slots.
 * ctx layout {array@+off, cap@+off+8, head@+off+0xc, count@+off+0x10}:
 *  ring318 off 0x318 stride 0xc8 draw mesh_c subobj r9=[rbp-0x79]? (sub-r13+0x2500) uni r13+0x2518 slot prog r13+0x2508
 *  ring330 off 0x330 stride 0xd8 draw mesh_b sub r13+0x2560 uni r13+0x2578 slot prog r13+0x2568
 *  ring348 off 0x348 stride 0xe0 draw mesh_b sub r13+0x2560 uni r13+0x2578 slot prog r13+0x2568 (meshpick [rbp+0x87]+[rsi+0xdc] clamp 0..2, [rsi+0xd8]*3)
 *  ring378 off 0x378 stride 0xe0 draw mesh (rcx=r13+0x2528) uni r13+0x2548 slot prog r13+0x2530 -- walked TWICE (B4 @de5c9..@de6b1 + B5 @de759..@de841) with identical args/seeds; B5 redundant (see SYMBOLS-B de000 line).
 *  ring390 off 0x390 stride 0xc8 inline draw (no plane test) slot prog r13+0x2600 uni r13+0x2618 sub r13+0x2620/+0x2608/+0x2610 attribs
 * Compose 0x1401e7ec0: FUN(rcx=entry+0x50 dst, rdx=entry+0x10 srcB, xmm2=[ctx+0x89c], r9=out identity buffer [rbp-0x49]) -- pure, writes out only.
 */
typedef struct pw_b_submit_ctx_ring_touched {
    void    *ring318_array_318;   /* +0x318 */
    uint32_t ring318_cap_320;     /* +0x320 */
    uint32_t ring318_head_324;    /* +0x324 */
    uint32_t ring318_count_328;   /* +0x328 */
    void    *ring330_array_330;   /* +0x330 */
    uint32_t ring330_cap_338;     /* +0x338 */
    uint32_t ring330_head_33c;    /* +0x33c */
    uint32_t ring330_count_340;   /* +0x340 */
    void    *ring348_array_348;   /* +0x348 */
    uint32_t ring348_cap_350;     /* +0x350 */
    uint32_t ring348_head_354;    /* +0x354 */
    uint32_t ring348_count_358;   /* +0x358 */
    void    *ring378_array_378;   /* +0x378 (walked twice B4/B5) */
    uint32_t ring378_cap_380;     /* +0x380 */
    uint32_t ring378_head_384;    /* +0x384 */
    uint32_t ring378_count_388;   /* +0x388 */
    void    *ring390_array_390;   /* +0x390 */
    uint32_t ring390_cap_398;     /* +0x398 */
    uint32_t ring390_head_39c;    /* +0x39c */
    uint32_t ring390_count_3a0;   /* +0x3a0 */
    float    alpha_89c;           /* +0x89c compose scale */
} pw_b_submit_ctx_ring_touched;
typedef struct pw_b_submit_prog_slots_touched {
    void    *prog_2508;  /* [r13+0x2508] B1 prog (off+0x50 = GL program) */
    void    *prog_2568;  /* [r13+0x2568] B2+B3 prog */
    void    *prog_2530;  /* [r13+0x2530] B4+B5 prog (same object both walks) */
    void    *prog_2600;  /* [r13+0x2600] B6 prog */
    void    *uni_2518;   /* [r13+0x2518] B1 uniform block */
    void    *uni_2578;   /* [r13+0x2578] B2/B3 uniform block */
    void    *uni_2548;   /* [r13+0x2548] B4/B5 uniform block */
    void    *uni_2618;   /* [r13+0x2618] B6 uniform block */
} pw_b_submit_prog_slots_touched;

/* ---- 2026-12-10 session (particle-feeder REA trace) ---- */
/* Source rings read-only in consumers; no static writer found.
   body+0xff8/+0x1010/+0x1028 (tick+0x2c0/+0x2d8/+0x2f0): headers
   {array@+0,+8 cap,+0xc head,+0x10 count}; threaded run leas only.
   Tick-ctor zeroes: memset tick+0x168..0x24f; vec3-zero loop
   tick+0x250..0x46d (12B entries, src words off-boundary); stores
   tick+0x508.. -- src header words at +0x2c0/+0x2d8/+0x2f0 never
   stored by body-ctor/tick-ctor/reset (fresh censuses). */

/* ---- 2026-12-10 session (quadtree per-leaf sizing) ---- */
/* terrain_quadtree_apply_surface_to_heightfield @0x14049f440 (.pdata
   0x14049f440..0x1404a00a4, 784 insns): THREE nested ptr-ring levels.
   Caller gate-toggle @0x14049e850 walks host ring @+0x1320
   {array@+0x1320,cap@+0x1328 div,head@+0x132c,count@+0x1330} behind
   byte-flag [rip] gate @e8f4 (==0 -> skip qttree entirely).
   L1 outer: rsi=lea[host+0x220] {array@+0x220,cap@+0x228,head@+0x22c,
     count@+0x230} elems = L2 sub-ring ptrs; phase-2 reloads absolute
     [r13+0x220/228/22c] (r13=host) divs @fa48/@fc0a/@fc3f/@ff9a.
   L2 sub: r8/r11 = L1 elem {array@+0,cap@+8,head@+0xc,count@+0x10}.
   L3 leaf: rbx = L2-derived ptr-ring {array@+0,cap@+8,head@+0xc,
     count@+0x10} 0x18-elems; inline shift-erase x2 + shrink grows.
   Phase-2 also walks finder elem-ring @host+0xf80 {array@+0xf80,
     cap@+0xf88,head@+0xf8c,count@+0xf90} (22:33 height-loop ring).
   Outer tail: bd330 drain @f7ab + free 0x40 + inline shift-erase.
   INT divs = 29 (7 float split out), all STAY DIV (nested heap-subobj
   headers; birth/grow/head discipline unquoted; count mutates mid-walk). */
typedef struct pw_b_quadtree_ring220_touched {
    void    *l1_array_220;     /* host+0x220 L1 array */
    uint32_t l1_cap_228;       /* host+0x228 */
    uint32_t l1_head_22c;      /* host+0x22c */
    uint32_t l1_count_230;     /* host+0x230 */
    uint32_t f80_cap_f88;      /* host+0xf88 finder elem-ring cap */
    uint32_t f80_head_f8c;     /* host+0xf8c */
    uint32_t f80_count_f90;    /* host+0xf90 */
} pw_b_quadtree_ring220_touched;
typedef struct pw_b_slot_array8_drain_touched {
    void    *array_000;        /* +0x00 */
    uint32_t cap_008;          /* +0x08 */
    uint32_t head_00c;         /* +0x0c (full-clear: zeroed @bd3ab/@bd3d4) */
    uint32_t count_010;        /* +0x10 */
} pw_b_slot_array8_drain_touched;

/* ---- bd1e0 owner + mega-host frame session ---- */
/* slot_array8_outer_drain_and_clear @0x1408bd1e0 (165 B): T8 outer
   ptr-ring array@+0 cap@+8 head@+0xc count@+0x10; per-elem bd330
   drain + sized-free 0x40; DOUBLE-CLEAR tail: leg A frees+zeros
   array+cap then falls into head-zero; leg B re-reads cap (dead
   free(nullptr) leg) + count=0; cap==0 path returns WITHOUT
   count-zero (stale count bug-shape). Head zeroed on all legs. */
typedef struct pw_b_slot_array8_outer_touched {
    void    *array_000;        /* +0x00 */
    uint32_t cap_008;          /* +0x08 */
    uint32_t head_00c;         /* +0x0c (zeroed @bd24b/@bd274 all legs) */
    uint32_t count_010;        /* +0x10 (zeroed only @bd264 cap!=0 leg-B) */
} pw_b_slot_array8_outer_touched;
/* vehicle_body_destroy_all_rings @0x1404bce00 (960 B): body teardown;
   body+0x220 header array@+0x220 cap@+0x228 head@+0x22c count@+0x230
   fed to bd1e0 @bd175. Offset coincidence with quadtree L1 (+0x220 on
   world/holder host) is class-specific -- different objects. */
typedef struct pw_b_body_destroy_ring220_touched {
    void    *array_220;        /* body+0x220 */
    uint32_t cap_228;          /* body+0x228 */
    uint32_t head_22c;         /* body+0x22c */
    uint32_t count_230;        /* body+0x230 */
    void    *task_14b0;        /* body+0x14b0 threaded tick task ptr */
} pw_b_body_destroy_ring220_touched;

/* ---- bcc60/bcd50 descriptor-pair + c01a0/c29b0 session ---- */
/* vehicle_body_ring_remove_at @0x1408bcc60 (226 B): T8 indexed
   remove-with-destroy over {array@+0,cap@+8,head@+0xc,count@+0x10};
   destroy elem via vehicle_body_destroy_all_rings + sized-free
   0x14f8, swap-with-last, count--, empty/shrink legs. Divs x4
   (@cc7b/@ccb6/@ccc9/@ccdf). Same header shape reused by bcd50. */
typedef struct pw_b_vehicle_body_ring_t8_touched {
    void    *array_000;        /* +0x00 */
    uint32_t cap_008;          /* +0x08 */
    uint32_t head_00c;         /* +0x0c (loaded, never written by bcc60/bcd50 cap!=0 legs) */
    uint32_t count_010;        /* +0x10 */
} pw_b_vehicle_body_ring_t8_touched;
/* vehicle_body_ring_clear_and_destroy @0x1408bcd50 (141 B): bulk
   clear+destroy; tail cap!=0 zeroes array+cap+head(qword)+count;
   cap==0 path head-zeroes only (count stale, bd1e0-shaped). */
typedef struct pw_b_vehicle_body_ring_clear_touched {
    void    *array_000;
    uint32_t cap_008;
    uint32_t head_00c;
    uint32_t count_010;
    uint8_t  pad_014[0x50 - 0x14];
    void    *second_array_050; /* +0x50 (c01a0 second-ring clear) */
    uint32_t second_cap_058;   /* +0x58 */
} pw_b_vehicle_body_ring_clear_touched;

/* ---- mega @6018/@5f10 clusters session (2026-12-10) ---- */
/* mega-host holder (rcx, saved [rbp]=rcx; rcx=[r15] at @0x14074625b sole
   caller): two drain-consume T-rings. Heads load-only in mega; drain
   tails free array + zero array/cap, head qword-zeroed ALL legs.
   NO grower / ctor band quoted (caps unproven) -> divs stay DIV. */
typedef struct pw_b_mega_cluster_a_touched {
    void    *array_6010;       /* holder+0x6010 */
    uint32_t cap_6018;         /* holder+0x6018 */
    uint32_t head_601c;        /* holder+0x601c */
    uint32_t count_6020;       /* holder+0x6020; stride 0x98 */
} pw_b_mega_cluster_a_touched;
typedef struct pw_b_mega_cluster_b_touched {
    void    *array_5f08;       /* holder+0x5f08 */
    uint32_t cap_5f10;         /* holder+0x5f10 */
    uint32_t head_5f14;        /* holder+0x5f14 */
    uint32_t count_5f18;       /* holder+0x5f18; stride 0x28 */
    uint8_t  flag_5f20;        /* holder+0x5f20; written mega @ee977, read giant */
    uint8_t  pad_5f21[0x5f28 - 0x5f21];
    /* +0x5f28: lea target in mega @ec077 -> 0x14058b200 */
    /* +0x5ff8: lea forms in mega/giant/caller fns (header alias, unresolved) */
} pw_b_mega_cluster_b_touched;

/* ---- mega feeder-decode session (2026-12-10) ---- */
/* holder +0x5f28 subobject (rcx to holder_marker_track_tween @0x14058b200):
   FIFTH holder sub-ring, distinct from cluster A (+0x6010) / cluster B
   (+0x5f08). T8 ptr-ring header at +0x70 relative; iterated read-only
   (tween/animation), ZERO header stores in body. Divs stay DIV
   (per-instance birth unquoted). */
typedef struct pw_b_holder_5f28_ring_touched {
    uint8_t  pad_000[0x70];
    void    *array_070;        /* subobj+0x70 == holder+0x5f98 */
    uint32_t cap_078;          /* subobj+0x78 == holder+0x5fa0 */
    uint32_t head_07c;         /* subobj+0x7c == holder+0x5fa4 (LOAD-only in tween fn) */
    uint32_t count_080;        /* subobj+0x80 == holder+0x5fa8 */
} pw_b_holder_5f28_ring_touched;
/* particle_state_tick_104 @0x140596900 param_14 (+0x5ff8 stack arg arm @ecfa4):
   dereferenced as T96 holder {[..+0x48]=array,[..+0x50]=cap,[..+0x54]=head,
   [..+0x58]=count} == holder+0x6040..+0x6050 -- a SIXTH distinct sub-ring,
   grown via slot_array_resize_96 @0x1408e5060 max(2cap,0x20) idiom quoted
   @0x140596a3a. NOT cluster A/B. (mega [rsp+0x68] plumbing quoted in
   prior sessions; the param_14->T96 mapping is body-quoted via [rbp+0x178]
   @0x140596a18 this session.) */
typedef struct pw_b_holder_6040_t96_touched {
    uint8_t  pad_000[0x48];
    void    *array_048;        /* +0x48 == holder+0x6040 */
    uint32_t cap_050;          /* +0x50 == holder+0x6048 */
    uint32_t head_054;          /* +0x54 == holder+0x604c */
    uint32_t count_058;        /* +0x58 == holder+0x6050 */
} pw_b_holder_6040_t96_touched;

/* ---- giant seventh-ring consumer session (2026-12-10) ---- */
/* scene_render_traversal @0x1406be1b0 (arg2=rdx -> rsi/[rbp-0x78]):
   r15 = arg2 (holder). READ-ONLY consumer of holder+0x5ff8 seventh ring
   {array@[arg2+0x5ff8],cap@[+0x6000],head@[+0x6004],count@[+0x6008]} stride
   0x80 via slot_array128_get_by_index @0x1408cd6a0 (sole E8 @0x1406c5be7);
   gate flag_bit_test(ctx+0x708,2) @c5ba8 + live-count recount @c6638.
   Flag byte holder+0x5f20: written mega @0x1405ee977 (sete on
   [mega_arg2+0x208]==1), read giant @c6ab0 ([r15+0x5f20]) / @cb225
   ([rax+0x5f20], rax=[rbp-0x78]=arg2). Zero stores to band in giant. */
/* absolute layout (fields as accessed from arg2 base): */
typedef struct pw_b_holder_5ff8_abs_touched {
    void    *array_5ff8;       /* arg2+0x5ff8 */
    uint32_t cap_6000;         /* arg2+0x6000 */
    uint32_t head_6004;        /* arg2+0x6004 */
    uint32_t count_6008;       /* arg2+0x6008; stride 0x80 */
    uint8_t  pad_600c[0x5f20 - 0x600c];
    uint8_t  flag_5f20;        /* arg2+0x5f20 (mega writer / giant reader) */
} pw_b_holder_5ff8_abs_touched;

/* heightfield dirty ring + drain header (worker B, 2026-12-10 kernel window;
   worker-B/hfkernel_20261210.txt). Anchor: hf obj = world+0xbb3f0 (shims
   0x140734470/0x1407344b0: rcx=[this+0x10]+0xbb3f0); ring hdr = hf+0xc8 =
   world+0xbb4b8 (E s37 layering, B concur this session). */
struct pw_b_hf_dirty_entry_20 {
    int32_t gx;       /* [elem+0x0] -- read by callee as [rdx] */
    int32_t gy;       /* [elem+0x4] -- DROPPED by mega drain (never loaded) */
    float   delta;    /* [elem+0x8] -> xmm2 at drain vcall */
    float   new_val;  /* [elem+0xc] -> xmm3 at drain vcall */
    int32_t tag;      /* [elem+0x10] -> stack [rsp+0x20] at drain; -1 = commit/set tag */
};
struct pw_b_hf_dirty_ring_hdr {
    struct pw_b_hf_dirty_entry_20 *array; /* [hdr+0x0]  hf+0xc8 / world+0xbb4b8 */
    uint32_t cap;                         /* [hdr+0x8]  hf+0xd0 / world+0xbb4c0 */
    uint32_t head;                        /* [hdr+0xc]  hf+0xd4 / world+0xbb4c4 (qword-zeroed with count) */
    uint32_t count;                       /* [hdr+0x10] hf+0xd8 / world+0xbb4c8 */
};
/* drain-side frees the whole array each mega pass (free @0x1405eccd5) then
   zeroes {array,cap} gated and {head,count} as one qword @0x1405eccea --
   birth of cap pow2 unquoted in B lane, drain div @0x1405ecc75 STAYS DIV. */

/* ---- deferred texture upload events (worker B, 2026-12-10 up2f0 window;
   worker-B/up2f0_20261210.{py,txt}). Two near-identical enqueue fns share
   the ctx-ring tail; they differ ONLY in the node fields below. Both
   alloc'd nodes are 0x38 B with a double vtable store (base event, then
   override -- first store dead). */
struct pw_b_deferred_tex_event_full {
    void *vftable;        /* +0x00 overwritten: 0x140bb02b0 (event) then
                             0x140b4aad0 (event_update_object_texture) */
    void *tex_ptr;        /* +0x08 = *arg2_rdx (null-gated) */
    void *list_link;      /* +0x10 splice-swapped with stack arg */
    int32_t count_word;   /* +0x18 count-swapped with stack arg+8 */
    int32_t target_1903;  /* +0x20 GL_TEXTURE_2D imm (full only) */
    int32_t height_r9d;   /* +0x24 = r9d arg (ebp) */
    int32_t width_stack;  /* +0x28 = stack arg [rsp+0x50] (full only) */
    int32_t zero_2c;      /* +0x2c = 0 (full only) */
    int32_t target_1903b; /* +0x30 GL_TEXTURE_2D imm */
    int32_t type_1401;    /* +0x34 GL_UNSIGNED_BYTE imm */
};
struct pw_b_deferred_tex_event_region {
    void *vftable;        /* +0x00 overwritten: 0x140bb02b0 (event) then
                             0x140b90260 (event_update_object_texture_region) */
    void *tex_ptr;        /* +0x08 = *arg2_rdx */
    void *list_link;      /* +0x10 splice-swapped with stack arg [rsp+0x80] */
    int32_t count_word;   /* +0x18 count-swapped */
    int32_t src_x_r8d;    /* +0x20 = r8d arg (region only) */
    int32_t height_r9d;   /* +0x24 = r9d arg (ebp) */
    void *buf_ptr;        /* +0x28 low dword = stack arg [rsp+0x60] (region) */
    int32_t src_y_stack;  /* +0x2c = stack arg [rsp+0x68] (region only) */
    int32_t target_1903;  /* +0x30 GL_TEXTURE_2D imm */
    int32_t type_1401;    /* +0x34 GL_UNSIGNED_BYTE imm */
};
/* ctx ring both enqueue into (rcx): {array@[+0x0], cap@[+0x8], head@[+0xc],
   count@[+0x10]} 8-byte ptr ring; grow max(2cap,0x20) via
   ring_realloc_capacity @0x1408e2260; slot div r8d @0x1402103c5/@0x1402104ca
   STAYS DIV (verbatim-cap grower family, birth pow2 unquoted). */
struct pw_b_deferred_tex_ctx_ring {
    void *array;          /* [hdr+0x0] */
    uint32_t cap;         /* [hdr+0x8] */
    uint32_t head;        /* [hdr+0xc] (loaded dec-in-reg at append) */
    uint32_t count;       /* [hdr+0x10] */
};

/* --- touched fields: drain vcall *0x260 (10 Dec 2026, E-lane target B-verified) ---
   c_script_operators (vt @0x140b1d128, COL 0x140bd4cd8): slot76 (+0x260) = broadcast_on_oil_spill.
   host = *(self+0x10): VM ptr ring {array@host+0x188, cap@host+0x190, head@host+0x194, count@host+0x198}
     iterated with cached count (esi=[host+0x198] once @0x14073917a), slot=(head+idx)%cap DIV @0x140739192.
   Per VM: rcx = elem+0x18 (script ctx), rdx = 64-bit {gx@+0, gy@+4} qword from drain elem [r14].
   Drain elem (20B dirty record, mega world+0xbb4b8->hf+0xc8): {gx@+0 int, gy@+4 int (NEVER loaded
     by drain; carried only inside rdx qword), delta@+8 float, new_val@+0xc float, tag@+0x10 int}.
   script_fire_on_oil_spill sink: ctx fields +0x80 (time_ms), +0x78 (error=5 when handler absent). */

/* --- touched fields: Lua named-handler dispatch cost (10 Dec 2026, B priority (b);
   worker-B/callnamed{,2,3}_20261210.{py,txt}). c_lua_script::call_named_function
   @0x1401e6070 (672 B): rcx=this, rdx=name str16, r8=args ring {array@+0x0,
   cap@+0x8, head@+0xc, count@+0x10} elem stride 0xb8, kinds 0..5.
   L = [this+0x8]; globals resolve via [L+0x18]->+0x40 register table (array-part
   [r8+0x10]+0x10 or hash-part bit-walk) then lua_getfield 0x140098120 (intern
   0x1400b5640 luaS_newlstr, hash O(1)) + index2addr 0x140097910 (nil sentinel
   0x140addd50, 16 zero bytes). Returns TRUE on missing handler / non-function /
   no-state / ok; FALSE only on pcall error (logged 0x1401e6430). No handler cache:
   every fire pays intern+get+marshal+pcall. This+0x78 (script ctx): error state
   written =5 by callers on FALSE; NOT a missing-handler marker. Only reader in
   the 47-caller census is 0x14059f180 (cmp [rcx+0x78],esi @59f1b1 gate). */
struct pw_b_lua_arg_elem_0b8 {
    int32_t  kind;        /* +0x00: 0 double,1 int(tag0x13<-+0x90),2 string,3 bool,4 int(tag0x13<-+0x98),5 table */
    uint8_t  pad_04[4];
    double   dbl;         /* +0x08..+0x87 region: kind0 reads +0x88 */
    int32_t  low_90;      /* +0x90: kind1 payload */
    int32_t  pad_94;
    int64_t  int_98;      /* +0x98: kind4 payload */
    void    *str_a0;      /* +0xa0: kind2 C-string (lua_pushstring) */
    uint8_t  pad_a8[8];
    uint8_t  bool_b0;     /* +0xb0: kind3 byte */
}; /* sizeof 0xb8 used by call_named_function marshal loop @0x1401e615c */
struct pw_b_lua_arg_queue {
    struct pw_b_lua_arg_elem_0b8 *array; /* +0x00 */
    uint32_t cap;                        /* +0x08 (divisor @0x1401e6157) */
    uint32_t head;                       /* +0x0c (loaded @6150) */
    uint32_t count;                      /* +0x10 (cached r14d @6115, loop bound) */
};


/* --- touched fields: octree/quadtree feeders (2026-12-10 04:22 worker-B) --- */
struct pw_b_octree_node_8q {
    void *child[8];           /* +0x00..+0x37 inline slots; [node] leaf payload when span==1 class; traversed by 0x1408e15a0/740/ae0 */
};
struct pw_b_collect_outring {
    void **array;             /* +0x00 */
    uint32_t cap;             /* +0x08 divisor @0x1408e2641 */
    uint32_t head;            /* +0x0c load-only in collect; 0 at render-fill entry */
    uint32_t count;           /* +0x10 */
};

/* --- collect out-ring head discipline (2026-12-10 JOIN; see SYMBOLS-B 0x1408e2570) --- */
/* pw_b_collect_outring.head (+0x0c) is 0 at every quadtree_range_collect entry:
   all 9 stack-ring callers zero {array,cap+head,count} at entry AND re-zero on
   their backedge free-then-zero block; the overlap forwarder passes its caller's
   ring through; grower @0x1408e2260 stores head=0 @0x1408e2314. Cap is pow2-or-0
   by max(2cap,0x20) induction from cap==0 at entry. */

/* 2026-12-10 worker-B: render giant seventh-ring loop tail-callee cost note.
   Loop body 0x1406c5be1..0x1406c6646 (545 insns, 102 direct calls, 0 int DIVs): top callees are
   0x140178880 x16 (ptr_at_offset_60, 5 B getter), 0x140175e40 x8 (vec3_store3, 18 B),
   0x1401763f0 x8 (pack4_bytes, 22 B), 0x140176200 x7 (vec3_add, 49 B), 0x140178730 x6
   (copy32_bytes), 0x140176240 x4, 0x140184ff0 x4 (vec3_concat6, 39 B), 0x14017b3b0 x4
   (ptr_value_get, 4 B). The only non-trivial callees recurring in-loop are matrix4_mul_compose
   @0x14017a260 x2 (83 insns, fixed 4-iter loop, 64 mulsd -- fresh census) and the push thunks
   (671b40 x2, 6d0c20 batch_count x1, 6745e0 x1, 675a50 x1). aabb_compute @0x140185020 does NOT
   appear in the loop (0 sites). Per-entry cost is the ~102-call walk itself; no alloc, no ring
   DIV, no repeated sub-loop hides in any single callee. Getter div @0x1408d08d7 STAYS DIV. */

/* ---- 2026-12-10 qtReach session (quadtree reach close) ---- */
/* L1 ring @host+0x220 {array@+0x220,cap@+0x228,head@+0x22c,count@+0x230}:
   birth-zero in vehicle_body_ctor_fields @0x14049a390 ([rax]=0 @a3c0,
   [rax+8]=0 @a3c3 covers cap+head jointly); ONLY quoted grower is
   vehicle_body_l1_source_create_or_find @0x14049a2d0 (E8 x2 in fn
   0x1404a1bf0): max(2cap,0x20) @a344-352 via ring_realloc_capacity
   @0x1408e2260 + append-div @a36c. Gate 0x14049e850 reads
   DAT_140cef64f @e8f4 (JE @e8fb skips walk) -- 29-div walk runs only
   when flag==1. 49f440 stores NO L1 head/cap (fresh census). */
typedef struct pw_b_vehicle_body_l1_source_touched {
    void    *l1_array_220;     /* host+0x220 */
    uint32_t l1_cap_228;       /* host+0x228 (pow2-or-0 by construction) */
    uint32_t l1_head_22c;      /* host+0x22c (0 at birth; never stored by 49f440) */
    uint32_t l1_count_230;     /* host+0x230 */
    void    *src_key_018;      /* L1 elem +0x18 dedup key (int32) */
} pw_b_vehicle_body_l1_source_touched;

/* pw_b_float_blend_pair_touched (2026-12-10 04:31 session): two float blocks blended by */
/* vehicle_body_float_blend_masked @0x1402ef8a0 -- lanes at +0xc..+0x48 step 4 (13 lanes); */
/* +0x44/+0x48 tails use [.+8] denominators. Touched by tick sites @0x14048f6e4/@0x14048f6fa. */

/* ---- 2026-12-10 particle-tick session (04:35 follow-through) ---- */
/* pw_b_particle_cfg_entry_touched: 0x78-byte fixed-array entry in the */
/* particle-A cfg ring (body+0x5d0, array @cfg+0x38, count dword @cfg+0x40). */
/*   +0x00 u16 age (inc per update), +0x02 u16 lifetime (rand%0x41+0x23 at spawn), */
/*   +0x04 u8 active flag (0=empty/dead test @0x1402fd545; spawn sets 1), */
/*   +0x08/+0x10/+0x18 f64 pos (CVTPS2PD adds), +0x20/+0x28/+0x30 f32 vel triples, */
/*   +0x38/+0x3c alpha-scale floats, +0x40..+0x4c quat/matrix floats, */
/*   +0x50 f32 angle (rand*3.1415927), +0x54/+0x58/+0x5c/+0x60 scale floats, */
/*   +0x64..+0x6c f32 velocity/60 writes, +0x70 u32 zero.                 */
/* pw_b_particle_src_ring_touched: 0x38-stride source rings body+0xff8/+0x1010 */
/* and trail ring body+0x1028 {array@+0, cap@+8, head@+0xc, count@+0x10}:       */
/* consumers (particle A/B) are read-only picks (head LOAD only); birth-zero  */
/* quoted via tick-ctor vec3-span overlap (03:28 alias verdict) but grower      */
/* discipline unquoted -- STAY DIV (caps unproven). Main ring body+0x620 is     */
/* pop-front (head store @0x1402fbf37 live) -- permanently STAY DIV.            */
typedef struct pw_b_particle_cfg_entry_touched {
    uint16_t age_000;       /* +0x00 */
    uint16_t lifetime_002;  /* +0x02 */
    uint8_t  active_004;    /* +0x04 */
    uint8_t  pad_005[3];
    double   pos_008[3];    /* +0x08..+0x20 (one component at +0x18) */
    float    vel_020[3];    /* +0x20..+0x2c */
    float    quat_030[8];   /* +0x30..+0x50 */
    float    angle_050;     /* +0x50 */
    float    scale_054[4];  /* +0x54..+0x64 */
    float    vel60_064[3];  /* +0x64..+0x70 */
    uint32_t zero_070;      /* +0x70 written 0 at spawn */
} pw_b_particle_cfg_entry_touched;

/* ---- 2026-12-10 twin-frag session (04:50 follow-through) ---- */
/* pw_b_particle_twin_touched: the emitter twin pair over host-embedded rings */
/* (host = [rsi+8] slot object in holder 0x140535d40; NOT vehicle body).        */
/*   A-twin cfg @host+0x1678 {arr@+0x38 (fixed 0x78 stride), count@+0x40} --    */
/*   update-only walk (frag1) + spawn from caller stack src ring (r12=r8,     */
/*   read-only pick, 5 refs, zero stores). B-twin main ring @host+0x16c8        */
/*   T38 pop-front {array@+0, cap@+8, head@+0xc LIVE (store @0x1402fc8fa),       */
/*   count@+0x10} -- divs STAY DIV permanently (pop-front class). Dispatch:     */
/*   per-world-tick upkeep 0x14053b930 (counter [ctx+0x424]++, gates mode/0x1e/ */
/*   interval/heavy-byte @0x14053b9b3) -> holder slot1 -> 0x1404eadc0 -> twin   */
/*   pair back-to-back (direct leg) or via gated prepass 0x1404e8910 when       */
/*   [host+0x208]==4. Src divs STAY DIV (stack-ring feeder discipline unquoted).*/
typedef struct pw_b_particle_twin_touched {
    void    *cfg_arr_1678_38;   /* host+0x1678+0x38 fixed array (0x78 entries) */
    uint32_t cfg_count_1678_40; /* host+0x1678+0x40 */
    void    *main_arr_16c8;     /* host+0x16c8+0x00 */
    uint32_t main_cap_16c8_8;   /* host+0x16c8+0x08 */
    uint32_t main_head_16c8_c;  /* host+0x16c8+0x0c (LIVE pop-front) */
    uint32_t main_count_16c8_10;/* host+0x16c8+0x10 */
} pw_b_particle_twin_touched;

/* slot0 update nested rings touched (B session 2026-12-10 04:53; all heads load-only in extent) */
typedef struct pw_b_slot0_rings_touched {
    uint32_t typepick_cap_20f0;   /* rdi+0x20f0 (div @0x1404d8cc7) */
    uint32_t typepick_head_20f4;  /* rdi+0x20f4 */
    void *ring_b_array_78;        /* rbx+0x78 (div @0x1404d8ea6) */
    uint32_t ring_b_cap_80;       /* rbx+0x80, cached r11d */
    uint32_t ring_b_head_84;      /* rbx+0x84, cached r10d */
    void *ring_158_array;         /* [rcx/obj+0x158] (divs @93a6/@9406) */
    uint32_t ring_158_cap_160;    /* +0x160, cached ebx */
    uint32_t ring_158_head_164;   /* +0x164, cached r11d */
    void *paren_ring_array_0;     /* r14=[rbp+0x288] stack arg4 (div @a0e1) */
    uint32_t paren_ring_cap_8;    /* [r14+8] */
    uint32_t paren_ring_head_c;   /* [r14+0xc] */
} pw_b_slot0_rings_touched;
/* holder spatial loop rings (post-slot walks; births unquoted) */
typedef struct pw_b_holder_spatial_loop_touched {
    void *walk_array_0;           /* [rbx] holder walk ring */
    uint32_t walk_cap_8;          /* [rbx+8] div @0x140535e15 */
    uint32_t walk_head_c;         /* [rbx+0xc] */
    uint32_t walk_count_10;       /* [rbx+0x10] live at @e00 */
    uint32_t hit_cap_850;         /* [r14+0x850] div @0x140535e3f */
    uint32_t hit_head_854;        /* [r14+0x854] */
} pw_b_holder_spatial_loop_touched;

/* ---- 2026-12-10 qtL2L3 session (49f440 L2/L3 births) ---- */
/* Nesting (raw-byte settled, qtL2L3c): L1 host+0x220 {array@+0x220,
   cap@+0x228,head@+0x22c,count@+0x230} x1 ptrs -> M objects (0x40):
   M header at +0 = L2 {array@+0,cap@+8,head@+0xc,count@+0x10} x1 ptrs
   -> N objects (0x20): N header at +0 = L3 {array@+0,cap@+8,head@+0xc,
   count@+0x10} x3 0x18 recs {ptr@+0,dword-pair@+8,dword@+0x10}; N+0x18
   dedup key. Builds in 4a1bf0 (remote-voxel-damage applier): M birth
   @a201d/@a202f-a204a, L1 grow inline @a2069, L2 via 49a2d0 @a352,
   L3 via resize24 @a2a8a/@a2c0a. f80 ring read-only in band. */
typedef struct pw_b_quadtree_l2l3_touched {
    void    *m_array_000;      /* M+0x00 L2 array */
    uint32_t m_cap_008;        /* M+0x08 */
    uint32_t m_head_00c;       /* M+0x0c */
    uint32_t m_count_010;      /* M+0x10 */
    void    *n_array_000;      /* N+0x00 L3 array */
    uint32_t n_cap_008;        /* N+0x08 */
    uint32_t n_head_00c;       /* N+0x0c */
    uint32_t n_count_010;      /* N+0x10 */
    int32_t  n_key_018;        /* N+0x18 dedup key (-1 at birth) */
} pw_b_quadtree_l2l3_touched;

/* ---- 2026-12-10 qtL2L3 re-verify (L1-only split settlement) ---- */
/* L1-only masking verdict: STAY DIV (all 29). L1 caps pow2-or-0 and
   head@+0x22c has ZERO stores binary-wide in the vehicle band, but the
   49f440 walk mutates caps/counts mid-walk (erase+shrink resize8 legs)
   and the divs interleave L1/L2/L3/f80 in shared bodies. L3 head==0 is
   NOT quotable: resize24 head=0 @0x1408e19f5 holds only at grow instants;
   generic pop-front adv writers (0x1408d2320 E8=18, 0x1408bc1a0 E8=2)
   have zero direct L1/L2/L3-header passes but indirect pass is
   unexcludable (A3 precedent B:946). Element stores [rax+rcx*8+0xc]=0
   @a2aae/@a2c2e in 4a1bf0 are L3-RECORD field writes, not ring heads. */
typedef struct pw_b_quadtree_l1_touched {
    void    *l1_array_220;     /* host+0x220 */
    uint32_t l1_cap_228;       /* host+0x228 pow2-or-0 (divisor in walk) */
    uint32_t l1_head_22c;      /* host+0x22c (0 stores band-wide; load-only) */
    uint32_t l1_count_230;     /* host+0x230 (walk gate @f4d1; mutated mid-walk) */
} pw_b_quadtree_l1_touched;

/* ---- 2026-12-10 filltail session (render fill tail carriers) ---- */
/* Five holder-band rings read-only in fill @0x1406a2380 (rbx=rdx holder):
   {+0x5f98,+0x5fa0,+0x5fa4,+0x5fa8} fifth ring (tween 58b200 consumer),
   {+0x5fb0..+0x5fc0}, {+0x5fc8..+0x5fd8}, {+0x5fe0..+0x5ff0},
   {+0x6380..+0x6390}. Zero stores binary-wide by disp; feeders via
   computed base/generic helper. Tile rings on collect-elem r15:
   {+0x20..+0x30},{+0x38..+0x48},{+0x68..+0x78}. */
typedef struct pw_b_fill_tail_rings_touched {
    void    *r0_array_5f98;    /* fifth ring array */
    uint32_t r0_cap_5fa0;      /* div @0x1406a3023 */
    uint32_t r0_head_5fa4;     /* load @0x1406a3019 */
    uint32_t r0_count_5fa8;    /* gate @0x1406a3010 */
    void    *r1_array_5fb0;
    uint32_t r1_cap_5fb8;      /* div @0x1406a3319 */
    uint32_t r1_head_5fbc;
    uint32_t r1_count_5fc0;
    void    *r2_array_5fc8;
    uint32_t r2_cap_5fd0;      /* div @0x1406a3493 */
    uint32_t r2_head_5fd4;
    uint32_t r2_count_5fd8;
    void    *r3_array_5fe0;
    uint32_t r3_cap_5fe8;      /* div @0x1406a36a5 */
    uint32_t r3_head_5fec;
    uint32_t r3_count_5ff0;
    void    *r4_array_6380;
    uint32_t r4_cap_6388;      /* div @0x1406a3854 */
    uint32_t r4_head_638c;
    uint32_t r4_count_6390;
} pw_b_fill_tail_rings_touched;


/* ---- 2026-12-10 @2d08 audit session (fill stack-out ring JOIN) ---- */
/* Stack-local collect out-ring in render_context_mode_a_fill @0x1406a2380:
   header {[rsp+0x70] array, [rsp+0x78] cap, [rsp+0x7c] head} + count
   [rbp-0x80]. Born zero in-fill (@26e3/@26e8/@26ed); address escapes ONLY
   via lea rdx,[rsp+0x70] @2791 to quadtree_range_collect @2799 (r15=rdx
   @2590). Collect appends via resize8 grow max(2cap,0x20) @2613-2624;
   head LOAD-only @2631; resize8 stores head=0 @2314, never stores count.
   Pick div @2d08 JOINED to &mask (head==0 + pow2 cap + count gates KEPT). */
typedef struct pw_b_fill_stack_outring_touched {
    void    *array_rsp70;      /* [rsp+0x70] */
    uint32_t cap_rsp78;        /* [rsp+0x78] divisor @0x1406a2d08 (pow2-or-0) */
    uint32_t head_rsp7c;       /* [rsp+0x7c] load @2d00 (==0 always) */
    uint32_t count_rbp80;      /* [rbp-0x80] gates @2ce7/@2f7a */
} pw_b_fill_stack_outring_touched;

/* ---- 2026-12-10 tileobj session (r15 tile-obj ring births) ---- */
/* r15 = quadtree leaf payload [node] @0x1408e260b in collect; consumed
   read-only in render_context_mode_a_fill legs @2dac/@2e69/@2f18.
   Two payload families share these offsets:
   - 0x88 type-72 payload (ctor 86e0a0): +0x20 ring (0x18 recs),
     +0x38 ring (0x18 recs), +0x68 ring (0x28 recs); +0x80 byte flag
     (fill leg select: !=0 -> A leg @2d85, ==0 -> B leg), +0x84 dword
     (fill B-leg compare vs [rbx+0xbbb28] @2e57).
   - 0xe8 tile-holder state (ctor 572260, E-owned): same three offsets
     zeroed, plus +0xc/+0x10 grid, +0x18 double, +0xc4 sea-floor.
   Births: all three headers (array,cap,head,count)==0 in BOTH ctors.
   Grows: echo-guarded max(2cap,0x20) in appends 8d7120/8b9100 (+8b9200
   for the +0x50 0x48-rec ring, not in fill scope); realloc growers
   8e1930/8e1290/8e5280/8e2260 store head=0 on realloc leg only.
   Appends: head LOAD-only dec-in-reg (8d7120 @7152, 8b9100 @9132).
   Clears: 89dbf0 full-zero both legs (head=0); 8b9170 (+0x50 ring)
   frees elems then full-zeroes @91d1-d8 / head-zero @91dd.
   Residual: generic pop-front adv writers 8d2320/8bc1a0 store
   head=(head+1)%cap -- zero direct payload passes fresh, indirect
   pass unexcludable (A3 standard). Tile divs STAY DIV. */
typedef struct pw_b_tile_obj_rings_touched {
    void    *a_array_20;       /* payload+0x20 (0x18 recs, x3) */
    uint32_t a_cap_28;         /* div @0x1406a2dac */
    uint32_t a_head_2c;
    uint32_t a_count_30;
    void    *b_array_38;       /* payload+0x38 (0x18 recs) */
    uint32_t b_cap_40;         /* div @0x1406a2e69 */
    uint32_t b_head_44;
    uint32_t b_count_48;
    void    *c_array_68;       /* payload+0x68 (0x28 recs, x5) */
    uint32_t c_cap_70;         /* div @0x1406a2f18 */
    uint32_t c_head_74;
    uint32_t c_count_78;
    uint8_t  flag_80;          /* fill leg select @2d85 (0x88 family) */
    int32_t  field_84;         /* fill B-leg cmp @2e57 */
} pw_b_tile_obj_rings_touched;

/* ---- 2026-12-10 builder_arg3 session (builder arg3 ring identity) ---- */
/* Builder arg3 (r8, homed [rbp-0x50]) == app+0xce5d0 ptr-ring header
   {array@+0,cap@+8,head@+0xc,count@+0x10} (serializer arg4 at all 3
   sites). Consumers: giant arg1 token (site1 @cede / site2 @d9f3),
   mode-A fill tile-base via rdi (div [rdi+0x30] @0x1406a26f6), footer
   drain via adv pop-front @0x14074dd19 into ctx+0xe80 ring. Head is
   ADVANCED by design (pop-front) -- never mask-eligible. */
typedef struct pw_b_builder_arg3_ring_touched {
    void    *array_000;      /* app+0xce5d0 */
    uint32_t cap_008;        /* app+0xce5d8 */
    uint32_t head_00c;       /* app+0xce5dc (adv-pop @0x14074dd19) */
    uint32_t count_010;      /* app+0xce5e0 (drain gate @0x14074dd08) */
} pw_b_builder_arg3_ring_touched;


/* ---- 2026-12-10 fillarg session (fill stack args + ce5d0 producer) ---- */
/* render_context_mode_a_fill @0x1406a2380 frame: rbp = entryrsp-0x288,
   8 pushes + sub 0x348, so MS x64 stack arg5 = [rbp+0x2b0], arg6 =
   [rbp+0x2b8]. Full census: ZERO reads of either (only [rsp+0x348]
   epilogue lea @0x1406a39c6). Builder mode-A call stores both args
   (@74dced/[rsp+0x28]=arg3-ring, @74dcf2/[rsp+0x20]=holder+0xc10) --
   both dead at callee. Live args: rcx ctx, rdx holder (rbx home),
   r8 arg3 app+0xce5d0 (rdi home; tile-base div [rdi+0x30] @26f6),
   r9 out. [rsp+0x60] home for r8 reused later as dword temp @37c5.
   app+0xce5d0 producer = scene_render_flag_set @0x14084c850 block
   appends @c960/ca29 (adv-pop ctx+0xe80 src rings -> 8e2260 grow ->
   append-div). Head LOAD-only there; drained by adv downstream. */
typedef struct pw_b_fill_stack_args_touched {
    void    *ctx_rcx;        /* arg1 */
    void    *holder_rdx;     /* arg2 (rbx home [rsp+0x68]) */
    void    *arg3_r8;        /* arg3 app+0xce5d0 ring (rdi home [rsp+0x60]) */
    void    *out_r9;         /* arg4 */
    void    *stack_arg5_2b0; /* [rbp+0x2b0] -- NEVER READ (builder holder+0xc10) */
    void    *stack_arg6_2b8; /* [rbp+0x2b8] -- NEVER READ (builder arg3 copy) */
} pw_b_fill_stack_args_touched;

/* ---- 2026-12-10 srf58 session (virtual slot + sweep consumer) ---- */
/* scene_render_flag_set @0x14084c850 sits at idx3 of the 23-slot vtable
   @0x140b104a0 (base refs 0 raw; idx2 84b0d0, idx4 84cbc0, idx6 update
   dispatch, idx7 render dispatch -- all virtual-only, callers=[]).
   Body: [rcx+0x331] latch gate @c86c, ce5d0 producer legs (current
   [r14+0x5c0] + pending [r14+0x5b8] ctx+0xe80 drains), tail vcalls
   ([rax+0x20] @ca5e, ring div [rdi+0x340] @ca82, [rax+0x10] @ca99),
   flag leg gated [rdi+0xce390]!=0 @cb30: DAT_140cef64f=1 @cb40,
   DAT_140cef64e=0 @cb47. Rate: virtual slot3, dispatch site unquoted. */
typedef struct pw_b_srf_vslot3_touched {
    uint8_t  latch_331;        /* [rcx+0x331] one-shot @c86c/c88a */
    void    *inner_ce190;      /* [rdi+0xce190] -> +0x5c0 cur / +0x5b8 pend */
    void    *ce5d0_ring;       /* app+0xce5d0 {array,cap,head,count} producer target */
    uint8_t  heavy_gate_ce390; /* [rdi+0xce390] gates DAT_cef64f=1 @cb30/cb40 */
} pw_b_srf_vslot3_touched;

/* tile_host_grid_sweep_full_flush @0x14058b120 (E name; B concurs):
   arg2 rdx homed rbp @b134, forwarded UNCHANGED to 2102f0 @b1c6, ZERO
   derefs in body. host rcx homed rsi @b137: 257x257 sweep via 8b9c60
   @b15c (cells [rsp+0x70/74]=-256..256), then 0x40000 zero buffer +
   2102f0(rcx=rbp, rdx=host+0x58, r9d=[host+0x68], stk=[host+0x6c]). */
typedef struct pw_b_sweep120_consumer_touched {
    void    *host_rcx_rsi;     /* arg1 host (sweep base, +0x58 tex, +0x68/+0x6c dims) */
    void    *arg2_rdx_rbp;     /* arg2 forwarded verbatim to 2102f0; never deref'd here */
    int32_t  cell_x_70;        /* [rsp+0x70] sweep outer -256..256 */
    int32_t  cell_y_74;        /* [rsp+0x74] sweep inner -256..256 */
} pw_b_sweep120_consumer_touched;

/* ---- 2026-12-10 slot3 session (slot3 dispatch census + 8b9c60) ---- */
/* Vtable @0x140b104a0 (23 slots): idx3=SRF, idx6=84d380, idx7=84e450.
   Dispatch census: lea-to-VT binary-wide = 1 (ctor install @89967c,
   `mov [rdi],rax`); scene_frame_update/update_dispatch/render_dispatch
   contain ZERO [reg+0x18] or [reg+0x30] indirect calls. [rsi+0x350]
   state object dispatched at +0x38 (idx7 shape) from update_dispatch
   @d78d (rip-call object) and render_dispatch @e5a5 (r10=[rcx],
   rcx=[rsi+0x350]). Slot3 dispatch site outside the 3 dispatchers. */
typedef struct pw_b_vtable_b104a0_touched {
    void    *slot0_00;         /* 89b260 */
    void    *slot2_10;         /* 84b0d0 */
    void    *slot3_18;         /* 84c850 scene_render_flag_set -- NEVER [reg+0x18]-called in dispatchers */
    void    *slot4_20;         /* 84cbc0 FUN_ */
    void    *slot6_30;         /* 84d380 game_state_update_dispatch */
    void    *slot7_38;         /* 84e450 game_state_render_dispatch ([reg+0x38] shape on [rsi+0x350] obj) */
    void    *state_350;        /* [rsi+0x350] state ptr; stores @84171f/@84e347 */
} pw_b_vtable_b104a0_touched;

/* 8b9c60 per-cell leaf: host rcx (rbx home), cellpair r8 ([rsp+0x18] home,
   [rsp+0x50] reload). host+8==0 -> alloc 0x28 via 95ca68 @b9c7a (only
   first-touch alloc). Sign-split clamp -> rect @[rsp+0x40] {x,y,span 0x80},
   key rdx=r10+clamped @b9cec, call 8e6160 @b9cf7. 0 indirect, 1 branch. */
typedef struct pw_b_cell_enqueue_touched {
    void    *host_rcx_rbx;     /* arg1 */
    int32_t  cell_lo_50;       /* [rsp+0x50] cellpair lo (sign-split @b9ca1) */
    int32_t  cell_hi_54;       /* [rsp+0x54] cellpair hi (sign-split @b9cb4) */
    int32_t  rect_x_40;        /* [rsp+0x40] clamped key x */
    int32_t  rect_y_44;        /* [rsp+0x44] clamped key y */
    int32_t  span_20;          /* [rsp+0x20] = 0x80 */
} pw_b_cell_enqueue_touched;


/* e2b0 rotate: holder rcx=rbx; box ring {array@[rbx+0x338], cap@[rbx+0x340],
   head@[rbx+0x344], idx1@[rbx+0x358], idx2@[rbx+0x35c], state@[rbx+0x350],
   latch@[rbx+0x330/331], cur@[rbx+0xce178], pending@[rbx+0xce190],
   scratch@[rbx+0xce6b8]}. slot3 dispatch call [rax+0x18] @e363 rcx=state,
   rdx=arg2 rbp, r8=arg3 rdi, r9=&idx1. old state call [rax+0x20] @e321. */
typedef struct pw_b_rotate_state_touched {
    void    *box_array_338;    /* [rbx+0x338] */
    uint32_t box_cap_340;      /* [rbx+0x340] div @e336 */
    uint32_t box_head_344;     /* [rbx+0x344] */
    void    *state_350;        /* [rbx+0x350] picked @e347, dispatched @e363 */
    uint32_t idx1_358;         /* [rbx+0x358] entry eax load @e2c4, cmp @e2d3 */
    uint32_t idx2_35c;         /* [rbx+0x35c] */
    uint8_t  latch_330;        /* [rbx+0x330] gate cleanup leg @e41d */
    void    *cur_ce178;        /* [rbx+0xce178] */
    void    *pend_ce190;       /* [rbx+0xce190] */
} pw_b_rotate_state_touched;

/* 8e6160 quad-ensure: tree rcx=rbp (count dword [rbp]++ @61ac), slot r8=rbx
   (node ptr store target), bounds rdx=r15 (root int-pair), point r9=r12
   (int-pair), span [rsp+0x80]=edi. span==1 -> leaf alloc ecx=edi @61a4.
   else node-missing -> 0x20 alloc+zero @61bd-cd, descend half=span>>1. */
typedef struct pw_b_quad_ensure_touched {
    uint32_t *tree_count_rbp;  /* [rbp]++ @61ac */
    void    **slot_r8_rbx;     /* [rbx] node ptr */
    int32_t  *bounds_rdx_r15;  /* [r15+0]/[r15+4] root pair */
    int32_t  *point_r9_r12;    /* [r12+0]/[r12+4] point pair */
    int32_t   span_stack80;    /* [rsp+0x80] edi, ==1 leaf gate @6194 */
} pw_b_quad_ensure_touched;

/* ---- 2026-12-10 boxfeed session (box-ring feeder for e2b0 rotate) ---- */
/* +0x338 box ring header {array@+0x338, cap@+0x340, head@+0x344, count@+0x348,
   state@+0x350, active-idx@+0x358, pending-idx@+0x35c}. Birth zero in ctor
   899650 @8996cf-d9 (cap+head jointly zeroed by one qword store @8996d2;
   idx1/idx2 NOT written -- born uninitialized). Fed inline x2 in slot2
   84b0d0 @84bab3/@84bb31 (grow 8e2260 max(2cap,0x20), append-div). Pending
   idx writers: 851780 [rsi+0x35c]=4 @85183e; orphan @860273 [r13+0x35c]=3.
   Readers: e2b0 cmp/div/write-back @e2d3/e336/e36d; fixed_step @86b0ae;
   network_session_tick @86d5e8. SRF tail walk @84ca61-ca9e iterates count
   elems via div [@+0x340] @ca82 + call [rax+0x10] @ca99 (slot2 shape). */
typedef struct pw_b_box_ring_feed_touched {
    void    *array_338;        /* [app+0x338] */
    uint32_t cap_340;          /* [app+0x340] */
    uint32_t head_344;         /* [app+0x344] */
    uint32_t count_348;        /* [app+0x348] (rsi+0x10 in slot2 feeds) */
    void    *state_350;        /* [app+0x350] */
    uint32_t active_idx_358;   /* [app+0x358] idx1 */
    uint32_t pending_idx_35c;  /* [app+0x35c] idx2 -- writers @85183e=4, @860273=3 */
    void    *pending_ce190;    /* [app+0xce190] ctor'd 7a2a80 obj appended first */
    void    *current_ce178;    /* [app+0xce178] ctor'd 7cbae0 obj appended second */
} pw_b_box_ring_feed_touched;


/* ---- 2026-12-10 e6330 session (float-twin quad-ensure pair cost model) ---- */
/* e6330 node {bounds@+0x00..0x0c (4 floats), parent@+0x10, children@+0x18[4],
   ring@+0x38 {array@+0x38, cap@+0x40, head@+0x44, count@+0x48}, empty-flag
   byte@+0x50}. Birth @6405-6449: alloc 0x58, ring {0 @6426, qword0 @6429
   (cap+head), count0 @642d}, flag=1 @6430, children zeroed @6434-40.
   Small-leg leaf 0x20 {bounds@+0..+0xc, parent@+0x10, sibling@+0x18} pushed
   into node ring @65b5 (head load-only @65ac, grow resize8 @659b).
   e6610 clear: 8f1da0 + 8f2550 + cap-gated free/zero (head zeroed on BOTH
   legs: cap+head qword @6650 / head qword @665f; count zeroed @6654 only
   on cap!=0 leg -- stale-count shape, destroy-time only).
   e67a0 free: 4 slots at node+0x18, span>2 recurse (shr/2 @67e4) else
   8ee660-dtor + sized-free 0xe8 @680e + sized-free 0x8 @681b. */
typedef struct pw_b_octree_float_node_touched {
    float   bounds_00[4];      /* widened/copied per insert */
    void   *parent_10;         /* [rax+0x10]=rbx @6449 */
    void   *children_18[4];    /* [node+0x18+idx*8] */
    void   *ring_array_38;     /* node+0x38 ring */
    uint32_t ring_cap_40;      /* [rbx+0x40] grow gate @6583 */
    uint32_t ring_head_44;     /* [rbx+0x44] LOAD-only @65ac */
    uint32_t ring_count_48;    /* [rbx+0x48] inc @65a9 */
    uint8_t  empty_flag_50;    /* [node+0x50] 1 at birth @6430, 0 on descend @64bd */
} pw_b_octree_float_node_touched;

/* e6330 small-leg leaf (0x20) pushed into the node's +0x38 ring. */
typedef struct pw_b_octree_float_leaf_touched {
    float   bounds_00[4];      /* copy @65c0-d7 */
    void   *parent_10;         /* [r14+0x10]=rbx @65db */
    void   *sibling_18;        /* [r14+0x18]=[rdx+0x20] @65df */
} pw_b_octree_float_leaf_touched;


/* ---- 2026-12-10 e6330 ring-push JOIN (audit close) ---- */
/* Node+0x38 ring: head@[node+0x44] is LOAD-only in every reachable writer.
   Birth {0 @6426, cap+head qword 0 @6429, count 0 @642d}; resize8 head=0
   @2314 on grow; e6610 clear zeroes head BOTH legs (@6650 qword / @665f);
   ee660 destroy-zeroes head @7e0 (rbp=xor ebp,ebp @67b) on its 0xe8 payload
   (distinct instantiation). No adv pop-front touches this ring class. */
typedef struct pw_b_octree_float_ring_joined {
    void    *array_38;   /* [node+0x38] */
    uint32_t cap_40;     /* [node+0x40] grow gate @6583 */
    uint32_t head_44;    /* [node+0x44] LOAD-only @65ac; zeroed @6429/@2314/@6650/@665f/@7e0 */
    uint32_t count_48;   /* [node+0x48] inc @65a9 */
} pw_b_octree_float_ring_joined;


/* ---- 2026-12-10 giantcount session (render-giant count-family census) ---- */
/* Count-family push legs reached ONLY via render_entry_child_batch_count
   @0x1406d0c20 (second full child loop, 31 giant sites): reserve via
   8b0660 (grow max(2cap,0x20) + div ((head-1)+count)%cap + 8b0700 init +
   tail-zero past 0xe8), then 4x memcpy 0x80 + 2x 179da0 pack + 2x 8d1620
   setcap per push. 6734e0 is an inline push (ring @ctx+0x378, grow
   slot_array_resize_224, div @355e). 8d1620 = verbatim-cap setcap
   (echo-guard je-ret; newcap*64 alloc; 1.0f-pattern init loop). */
typedef struct pw_b_giant_count_family_touched {
    uint32_t cap_1e8;      /* [@ctx+0x1e0 ring] cap (8b0660 divisor r8d) */
    uint32_t head_1ec;     /* [@ctx+0x1e0 ring] head LOAD-only @6a0-region */
    uint32_t cap_200;      /* [@ctx+0x1f8 ring] cap */
    uint32_t cap_248;      /* [@ctx+0x240 ring] cap */
    void    *entry_118;    /* 8b0660 return: 0x118-stride reserved entry */
    uint32_t setcap_newcap; /* 8d1620 edx arg (echo-guard cmp [rcx+8],edx @162f) */
} pw_b_giant_count_family_touched;

/* ---- 2026-12-10 tick census session (per-vehicle tick helper) ---- */
/* vehicle_body_water_terrain_tick @0x14048d5b0 (7914 B/162 blocks, sole
   caller threaded_tick_task::run @0x14049a1f0): ring-A loop bounded by
   [rsi+0x858] count (backedge cmp r14d,[rsi+0x858] @e11c-123, head
   [rsi+0x854] reloaded per div x6); ring-B loop bounded by [rsi+0x840]
   count (backedges cmp @f847/@dc47 [rsi+0x840], head triple [rsi+0x83c]
   reloaded per div x9 + vec3 div [rbx+0x20] @eca2 STAYS DIV);
   output pushes div r8d @d932/@e0d7/@f25f grow-first (JOINED family,
   standing). Selector loops fixed 0xd (cmp edx,0xd @d7d9/@f3d9-class).
   slot_array_ptr8_clear_all @0x1408d1730: ptr-ring {array@+0,cap@+8,
   head@+0xc,count@+0x10} 8B elems, 0x80 payload freed per entry. */
typedef struct pw_b_vehicle_tick_rings_touched {
    void    *ringA_array;    /* [rsi+0x848] tick-state */
    uint32_t ringA_cap;      /* [rsi+0x850] divisor x6 */
    uint32_t ringA_head;     /* [rsi+0x854] reloaded per div */
    uint32_t ringA_count;    /* [rsi+0x858] loop bound @e11c */
    void    *ringB_array;    /* [rsi+0x830] */
    uint32_t ringB_cap;      /* [rsi+0x838] divisor x9 */
    uint32_t ringB_head;     /* [rsi+0x83c] reloaded per div */
    uint32_t ringB_count;    /* [rsi+0x840] outer bound @f847 */
    void    *out_array_ab8;  /* [rsi+0xab8] output ring (0x30 recs) */
    uint32_t out_cap_ac0;    /* [rsi+0xac0] */
    uint32_t selector_bound; /* fixed 0xd per entry */
} pw_b_vehicle_tick_rings_touched;

/* ---- 2026-12-10 tickall callee inventory session ---- */
/* tick_all_vehicle_components @0x14054bb20 (3254 B/92 blocks, sole caller
   world_tick_all_systems @0x1405ebd20): 18 resolved direct callees + 2
   indirect ([r10+0x358] slot107 WSA @0x14054c1b6, [rax+0x28] @0x14054c3b2).
   Unwindowed targets windowed this session (see PROGRESS-B tickallcallees):
   0x1404c9210 tick_train_connector_sync ring {array@+0xc8,cap@+0xd0,
   head@+0xd4,count@+0xd8}; 0x1404ce0f0 rings at body+0xe8/+0x100/+0x130;
   0x1404c02a0 rings at this+0x00/+0x30/+0xe8. All STAY DIV. */
typedef struct pw_b_tickall_callees_touched {
    void    *sync_ring_c8_array;
    uint32_t sync_ring_d0_cap;
    uint32_t sync_ring_d4_head;
    uint32_t sync_ring_d8_count;
    uint32_t hf_ring_e8_count;
    uint32_t pre_walk_counter_180;
} pw_b_tickall_callees_touched;

/* ---- 2026-12-10 vcall28 session ([rax+0x28] dispatch in tick_all) ---- */
/* tick_all channel-0x33 sub-ring on type-5 body rbx=[entry+8] (entry+0x10==5):
   header {array@+0x50, cap@+0x58, head@+0x5c, count@+0x60} (div @(cap) @c397,
   count gates @c384/@c3b7 KEPT), records stride 0x30, receiver ptr at
   record+0x18, dispatched via vcall slot idx5 (+0x28) @0x14054c3b2 ZERO-ARG.
   Second reader 520190 walks identical header, dispatches +0x20/+0x170.
   Receiver concrete class UNPINNED (no builder stamps records; falsifier =
   breakpoint [rcx] vptr at @c3b2). STAY DIV on cap divisor. */
typedef struct pw_b_tick_subring50_touched {
    void    *array_50;
    uint32_t cap_58;
    uint32_t head_5c;
    uint32_t count_60;
    void    *receiver_18;   /* [record+0x18] -> vptr[0] -> call [vt+0x28] */
} pw_b_tick_subring50_touched;

/* ---- 2026-12-10 e0dfa session (tick +0x50 header: 3rd reader + producer
   census). Header {array@+0x50, cap@+0x58, head@+0x5c, count@+0x60} on the
   type-5 body (rbx in tick_all, rdi=r9 in 520190, r14 in 4bf060):
   records stride 0x30; rec+0x18 = receiver A (slot idx5 +0x28 tick,
   idx4 +0x20 in 520190), rec+0x20 = partner B (520190 only);
   rec+0x28 dword = kind tag (==8 gate @5201f5). 520190's idx46 (+0x170)
   acts on the idx4 RESULT objects ([ret+0x58]->+0xe74 type word).
   4bf060 passes the record ARRAY itself to 4cc2a0 as a counts ring.
   DISCHARGED lookalike: character link ring body+0x20e8 (stride 0x48,
   rec+0x18 = constraint payload, no vptr) -- NOT this header. */
typedef struct pw_b_tick_record_30 {
    uint8_t  raw_00[0x18];
    void    *ptr_a_18;    /* receiver: vcall [vt+0x28] tick / [vt+0x20] 520190 */
    void    *ptr_b_20;    /* partner: 520190 pair-join second operand */
    uint32_t kind_28;     /* tag dword (==8 gate in 520190 @0x1405201f5) */
    uint8_t  raw_2c[4];
} pw_b_tick_record_30;    /* size 0x30, static_assert by stride arithmetic */

/* ---- 2026-12-10 mega5ebd session (mega 0x1405ebd20 callee inventory).
   Mega indirect sites (2 total, frag-union 2929 insns): (i) call [rax+0x130]
   @0x1405ec124 idx38 -- receiver = [[world+0xbb9f8]->obj+0x90]->[0];
   gated [obj]==4 @ec0e1 + null @ec0f1/ec0fd; rdx=&[rbp+0xf0] vec2 arg;
   result read as vec3 ([rax]/[rax+8]/[rax+0x10] doubles) -> [world+0xbba90..a0].
   (ii) call r10 @0x1405eccaf -- r10=[vt+0x260] idx76 @ec63, rcx=r15=[rbp+0x80] arg;
   loop count [r13+0xbb4c8] div [r13+0xbb4c0] @ecc75, record reads [r9+idx*0x28+0x8..0x10].
   Both owner classes unpitched statically (dynamic vptr read falsifier).
   Inline wire-0x4d producer: alloc 0x28, tag 0x4d @+8, vt 0x140b9d320 (slot0 0x14021ffa0),
   [+0x10]=[tick+0x98], ring-append on [rdi+0x18] via 8e2260 @ecb58.
   Priced companions: 54cf50 type-5 holder transfer (0x738 appends);
   5d7d60 arg-ring sort/drain ([+0x258]/[+0x250] dispatches);
   5d48b0/5d5ae0 strfmt stamps (8d5520 builder + 174e40 time + [elem+0x98]);
   546360 alloc-0x5e8+append (536a80 build); 545eb0 head-gated stub. */
typedef struct pw_b_mega_indirect_sites {
    void    *singleton_chain_124_obj; /* [world+0xbb9f8] -> +0x90 -> [0] */
    void    *vec2_arg_f0;             /* rdx=&[rbp+0xf0] for [rax+0x130] */
    void    *r10_arg5_base;           /* r15=[rbp+0x80], rcx for call r10 */
    void    *r10_vt_260;              /* [vt+0x260] idx76 fn ptr @ec63 */
    uint32_t r10_loop_count;          /* [r13+0xbb4c8] */
    uint32_t r10_loop_cap;            /* [r13+0xbb4c0] div @ecc75 */
} pw_b_mega_indirect_sites;

/* 5275e0 / 53b930 / 54cf50 touched fields (2026-12-10 megasole census).
   5275e0: rcx=r14 ring pair {+0x08 array,+0x10 cap,+0x14 head,+0x18 count} (ringB)
   and {+0x20 array,+0x28 cap,+0x2c head,+0x30 count} (ringA); elem+0xc4 flag byte;
   sub-ring via [rsi]: {+0x28 array,+0x30 cap,+0x34 head} stride 0x20.
   53b930: rdi=cfg {+4 ready byte,+8 mode dword (0x44/0x43),+0x110 one-shot byte,
   +0x424 counter,+0x428 interval}; rbp=holder {+0x1c0 array,+0x1c8 cap,
   +0x1cc head,+0x1d0 count}; event obj 0x30 {+0 vtbl,+8=0x76}.
   54cf50 ring (mega stack [rbp+0x58] / editor [rsp+0x40]): {array@+0,cap@+8,
   head@+0xc,count@+0x10} ptr ring of [body+0x738] holders; freed per pass. */
struct pw_b_megasole_touched {
    void    *ringB_array;   /* r14+0x08 */
    uint32_t ringB_cap;     /* r14+0x10 div @52770a */
    uint32_t ringB_head;    /* r14+0x14 */
    uint32_t ringB_count;   /* r14+0x18 */
    void    *ringA_array;   /* r14+0x20 */
    uint32_t ringA_cap;     /* r14+0x28 div @5276a8 */
    uint32_t ringA_head;    /* r14+0x2c */
    uint32_t ringA_count;   /* r14+0x30 */
    uint32_t cfg_mode;      /* 53b930 rdi+8: 0x44 alloc leg, 0x43 copy leg */
    uint32_t cfg_counter;   /* 53b930 rcx+0x424 */
    void    *scratch_array; /* 54cf50 out-ring array @+0x58 (mega) */
    uint32_t scratch_cap;   /* +0x60 */
    uint32_t scratch_headcnt; /* +0x64/+0x68 qword pair */
} pw_b_megasole_touched;
/* ---- 2026-12-10 megasole52b session (52b230 erase walk + 52ebf0 teardown
   + 53b930 mode-0x43 leg + 4f1400 entry walks). 52b230: rcx ring pair
   {ringA @+0x08 {array@+8,cap@+0x10,head@+0x14,count@+0x18} (rsi=lea[rcx+8]),
    ringB @+0x20 {array@+0x20,cap@+0x28,head@+0x2c,count@+0x30}} (rsi=lea[rcx+0x20]);
   ptr-identity search for body r11=r9 arg4; counts CACHED (r10d/r8d at entry),
   caps/heads re-read per probe (div edi @275 / div r10d @2b4). On hit:
   52ebf0(elem,keep) then successor (head+idx)%cap string-free leg
   ([elem+0x18] ptr + [elem+0x20] len gate) + sized_delete(elem,0x148)
   + shift_erase(rsi,idx). 52ebf0: rec rbx=r9; [rec+0xc4]=1 flag-set;
   [rec]=head-ptr (1a5f50 release), [rec+8] via 8f75c0; endpoints
   [rec+0xe8] (A) / [rec+0x120] (B) with type word [[ep+0x58]+0xe74]
   (5 or 8..9 -> 7-byte name-compare vs 0x140b909c8 -> [ep+0x978]/+0x4a8
   vs [ep+0x940]/+0x4a0 select) + 4x vcall [vt+0x48] on embedded
   [ep+0x3b0/620/8b8/2d8]; link clears [rec+0xf0/128]->[+0x3d8],
   [rec+0xf8/130] self-zero, [rec+0x30]->[+0x4098], [rec+0x38/40]->[+0x3d8].
   53b930 0x43 leg: same holder ring [rbp+0x1c0] as 0x44 leg; event obj
   0x18 {+0 vtbl 0x140b84318,+8=0x9c,+0xc=0,+0x10=[rdi+0x98]} pushed to
   holder [rsi+0x18] ring {array@+0x18,cap@+0x20,head@+0x24,count@+0x28}.
   4f1400: arg1 r13 rings {+0x38/+0x40/+0x44/+0x48} and {+0x20/+0x28/+0x2c/+0x30}
   (ptr rings, [elem+8]<=1 gate); tick counters [arg1+0x390]/[+0x394]. */
struct pw_b_erase_teardown_touched {
    void    *ringA_array;   /* 52b230 rsi=[rcx+8], array@rsi */
    uint32_t ringA_cap;     /* [rsi+8] div @52b275 */
    uint32_t ringA_head;    /* [rcx+0x14] */
    uint32_t ringA_count;   /* [rcx+0x18] cached r10d */
    void    *ringB_array;   /* rsi=[rcx+0x20] */
    uint32_t rec_flag_c4;   /* 52ebf0 [rec+0xc4]=1 @ec19 (5275e0 gate byte) */
    void    *rec_head_00;   /* 52ebf0 [rec] head ptr */
    void    *rec_ep_a_e8;   /* endpoint A */
    void    *rec_ep_b_120;  /* endpoint B */
    uint32_t holder_count;  /* 53b930 [rbp+0x1d0] (0x43 + 0x44 legs) */
    void    *evt43_obj;     /* 0x18 event {+0 vt 0x140b84318,+8=0x9c} */
    uint32_t tick390;       /* 4f1400 [arg1+0x390] counter wrap 0x40 */
    uint32_t tick394;       /* 4f1400 [arg1+0x394] counter wrap 0x3c */
} pw_b_erase_teardown_touched;
/* ---- 2026-12-10 scratch4f1400 session (4f1400 [rsp+0x20] consumer window:
   J:966 verified; 54cf50 scratch consumer set = 7 legs; 5275e0 stack-arg
   lanes). Scratch ring (mega stack [rbp+0x58]): ptr ring of lea [body+0x738]
   holders, zeroed per pass (@ecfc7-cf), freed at pass end (@ef191-19e).
   4f1400: arg5 homed r14=[rbp+0xb0] @16ca, read-only header loads
   {+0 array,+8 cap,+0xc head,+0x10 count}; two walks (@1760-1775,
   @20ef-2104) probed by 491090 each; register r14 REUSED @2370 for a fresh
   0x18 alloc (stores @238d/2391 are NOT scratch-header writes).
   5275e0: prologue rbp=lea[rsp-0x378] => slot4 @[rbp+0x3a0]=[rsp+0x28]=scratch,
   slot5 @[rbp+0x3a8]=[rsp+0x30] dead-homed; scratch read once @28a44.
   52ef40 (12156 B) + 531ec0 (10296 B): mega-sole tails homing [rsp_orig+0x38]
   ([rbp+0x270]/[rbp+0x1a0]) -- lane arithmetic vs mega [rsp+0x28] OPEN. */
struct pw_b_scratch_consumer_touched {
    void    *scratch_array;  /* 54cf50 ring array @mega [rbp+0x58] */
    uint32_t scratch_cap;    /* @+8 (div @54d020 append; @4f1775/@4f2104 walks) */
    uint32_t scratch_head;   /* @+0xc */
    uint32_t scratch_count;  /* @+0x10 */
    void    *arg1_ring;      /* 4f1400 r13 (rcx) */
    uint32_t counter390;     /* [arg1+0x390] tick counter wrap 0x40 */
    uint32_t counter394;     /* [arg1+0x394] tick counter wrap 0x3c */
    void    *evt18_vtbl;     /* 4f1400 @238a lea-rip stamp on fresh 0x18 alloc */
    void    *s275_slot4;     /* 5275e0 [rbp+0x3a0] = [rsp_orig+0x28] = scratch */
    void    *s275_slot5;     /* 5275e0 [rbp+0x3a8] = [rsp_orig+0x30] dead home */
    void    *tail52_lane;    /* 52ef40 [rbp+0x270] = [rsp_orig+0x38] home load */
    void    *tail53_lane;    /* 531ec0 [rbp+0x1a0] = [rsp_orig+0x38] home load */
} pw_b_scratch_consumer_touched;

/* ---- 2026-12-10 megagap session (52ef40/531ec0 tail lanes + mega gap
   @eeb01..@eeb58 + 491090 probe). 52ef40: arg7 (lea [r13+0xbf8]) is a
   ptr-ring header {array@[+0],cap@[+8],head@[+0xc],count@[+0x10]} homed
   [rbp-0x40], consumed x3 via r11 loads @b7a/@c3f/@daf. arg6 (54cf50
   scratch) forwarded by mega and DROPPED (0 refs). 531ec0: arg7 (lea
   [r13+0xbade8]) is a work-buffer pointer (interior vec3 base: copies
   [rsi-0x10/-8/0] -> [rsi-0x970/-0x968/-0x960] @327d9-e8); walk is over
   arg1 ring {array@[r8+0x68],cap@[r8+0x70],head@[r8+0x74],count@[r8+0x78]}.
   491090 probe: transform+radius gate early-out @11b5, 6x helper 9d9728,
   octree 8e15a0 @13c1, pick div [rbx+0x850] @13f1, lerp divss [r10+0x38]. */
struct pw_b_megagap_tails_touched {
    void    *arg7_ring_arr;   /* 52ef40 [rbp-0x40] -> r11 loads @b7a/c3f/daf */
    uint32_t arg7_ring_cap;   /* div [r11+8] @b98 */
    uint32_t arg7_ring_head;  /* [r11+0xc] @b90 */
    uint32_t arg7_ring_count; /* [r11+0x10] gate @b7e */
    void    *buf_base;        /* 531ec0 rsi = arg7 buffer (interior ptr) */
    void    *buf_m10;         /* vec3 copy src [rsi-0x10] @327d9 */
    void    *arg1_ring_arr;   /* 531ec0 [r8+0x68] */
    uint32_t arg1_ring_cap;   /* div [r8+0x70] @31fa8 */
    uint32_t arg1_ring_head;  /* [r8+0x74] */
    uint32_t arg1_ring_count; /* [r8+0x78] gate @31f52 */
    double   probe_radius2;   /* 491090 [rcx+0x160]^2 gate @11b5 */
    uint32_t probe_pick_cap;  /* div [rbx+0x850] @13f1 */
} pw_b_megagap_tails_touched;

/* ---- 2026-12-10 lane594680 session (594680 arg10 / 5903c0 arg16 /
   53b930 arg7 scratch lanes). 594680: rbp=lea[rsp_orig-0x4d8] => arg10
   (mega [rsp+0x48]=lea[rbp+0x58]) at [rbp+0x520], homed [rbp+0xf8],
   consumed once @595f59 rcx->2ff810. arg11 ([rbp+0x528], mega
   lea[r13+0x4990]) walked x4 probed by 491090. 5903c0:
   rbp=lea[rsp_orig-0x3f] => arg10=[rbp+0x87] (mega lea[r13+0x10] ring
   walked via r13), arg16(scratch)=[rbp+0xb7] homed @5909a3 forwarded
   unread to 591820. 53b930: no rbp frame (rbp=r9 holder); entry-0xf8
   => arg7(scratch)=[rsp+0x130] forwarded to 535d40 @53c2c7. */
struct pw_b_scratch_lane594680_touched {
    void    *s594_arg10_home;   /* 594680 [rbp+0xf8] (arg10 scratch) */
    void    *s594_arg11_ring;   /* 594680 [rbp+0x528] (arg11 lea[r13+0x4990]) */
    void    *s590_arg16;        /* 5903c0 [rbp+0xb7] (arg16 scratch, forwarded) */
    void    *s590_arg10_ring;   /* 5903c0 r13 ring header {[r13+0x20],+0x28,+0x2c,+0x30} */
} pw_b_scratch_lane594680_touched;

/* ---- 2026-12-10 scratch535d40 session (535d40 scratch split + 591820
   hop-2 forwards). 535d40: rbp=rsp_orig-0xf => arg9=[rbp+0x4f]=scratch
   (rbx), forwarded to slots 0-3 (slot0 drops it; slot1=[rsp+0x48] ring
   header {+58,+60,+64,+68}; slot2 r14 arg; slot3 [rbp+0x80]). 591820:
   arg14(scratch)=[rbp+0x1a0] homed [rbp-0x38], forwarded x2 to
   5186e0/519ef0 at [rsp+0x38]; arg13 home [rbp+8] overwritten @d55
   (arg7 count) before @c5b header read -- NOT scratch. */
struct pw_b_scratch535d40_touched {
    void    *s535_arg9_ring;    /* 535d40 rbx=[rbp+0x4f] scratch (arg9) */
    void    *s535_slot1_home;   /* slot1 4eadc0 [rsp+0x58] (from [rbp+0x168]) */
    void    *s591_scratch_home; /* 591820 [rbp-0x38] (arg14 scratch) */
    void    *s591_arg13_home;   /* 591820 [rbp+8] (arg13, overwritten @d55) */
} pw_b_scratch535d40_touched;

/* --- 2026-12-10 07:39 UTC session (worker B): tick inlined legs touched fields --- */
struct pw_b_tick_inlined_legs_touched {
    /* Head @0x14048d5b0..d700 (rsi=rcx tick-state=subobj at body+0x738): singleton floats read to xmm13/15/8/7/6 from getters [rax+0xc8/a4/a8/ac/b0] @d64d-d691;
       stride clamp: xmm0=([rsi+0x948]-xmm7)/xmm6 clamp01 via maxss/minss consts 1.0@0x140bb434c, 0.5@0x140bb413c @d6a2-ca (+0xf4 mul @dd82, +0xf0 add @dd8a into [rsi+0xad0]) */
    float head_clamp_948;          /* +0x948 singleton-relative scratch consumed at head */
    /* Stride-decay loop @0x14048d7d0: r10d counter (bound from entry), mulss by xmm6 per iter, r14d/r15d clamp-decrement via cmovbe (cmp r15d,2/lea [r15-1]; cmp r14d,4/lea [r14-1]) -- NOT data-driven; stores r14d -> [rsi+0x918] @d805 */
    /* Centroid gate @0x14048d7fa: [rsi+0x68]!=0 -> centroid @0x140946590 (args rcx=[rsi+0x20], accum [rbp+0x10..0x28], r8=rcx+8, r9=[rsi+0x7c0], [rsp+0x20]=[rsi+0x988], [rsp+0x28]=[rsi+0x20]count, [rsp+0x30]=0, [rsp+0x40]=r10d) */
    double centroid_accum_x;       /* [rbp+0x10] */
    double centroid_accum_y;       /* [rbp+0x18] */
    double centroid_accum_z;       /* [rbp+0x20] */
    float  centroid_weight;        /* [rbp+0x28] -- gate: comiss<=0 @d85d -> skip to d960 */
    /* RingA elem (rdx, idx from [rsi+0x848]): int fields @+0xc/+0x10/+0x14/+0/+4/+8 cvtdq2ps*mulss(0.25@0x140bb403c) -> stack vec3 [rbp+0x10..0x28]; selector subobj @elem+0x30 (float selector band +0xc..0x3c, gate +0x40); outputs [elem+0x24]/[+0x28]/[+0x30]-selector-store */
    /* RingB elem (r15): zeroed accumulators [elem+0xa0]/[+0xa4] at head (stores @e162/e185); gateobj = [elem+0x58] (byte gates +0x7a @e1aa / +0x79 @e695); node fields int3 @+0x30/34/38, refcount @+0x2c, lerp @+0x24/28; vec3s @+0x70..0x9c (12 floats) matrix-mul vs tick doubles [rsi+0x988..+0x9f8] */
    /* Middle leg @e74a: r13/r15/rdi/r14 gates before 2f75a0/2bdfd0/2c3af0/2c3be0/312a90 -- wind gate comiss [rdi+8] vs 8.0@0x140bb4a88 @e77e; hf-get @e9af mulss by rip const; ed970 x2 gated [slot+0x40]>0 inline @ea77-80 */
    /* Tail: hf-add x3 @f799/f7c4/f82c (ucomiss delta gates @f75b/f7d9), accumulate-nearest x2 @f729/f750 (gated [r13+0x48]/[r14+0x48] deltas vs [rbp-0x68]), blend pair 2ef8a0 x2 @f6e4/f6fa (mask ebx), copies @f8f2/@f940 fixed 4x4 */
};

/* ---- 2026-12-10 07:43 UTC session (worker B): slot2 hop-2 scratch chain ---
   holder 535d40 slot2 setup: [rsp+0x48]=rbx scratch @f6b -> slot2 r13
   ([rbp+0x11b8] @ab4a, rbp=entry-0x1168); r14=[rbp+0x11a0] @ab16 = arg5
   object (NOT scratch; forwarded to 4cf540/50d890/4cf600/1a7250/50c310).
   5121a0: rbp=rsp_orig-0x28 (retaddr counted) => slot2 [S+0x28] scratch
   = arg6 = [rbp+0x58] = the WALKED ring (rsi, count cached r12d @221,
   div [rsi+8] @252, probe 491090 @263). [rbp+0x50]=[S+0x20]=r12 forwarded
   rcx->2ff810 / r9->5126a0 (NOT scratch). Corrects J:975's 5121a0
   [rbp+0x50] figure and B 07:39's 4cf540-scratch premise. */
struct pw_b_slot2_hop2_touched {
    void    *s2_scratch_r13;      /* slot2 r13 = [rbp+0x11b8], -> 5121a0 arg6 */
    void    *s2_arg5obj_r14;      /* slot2 r14 = [rbp+0x11a0], -> 4cf540 etc. */
    void    *s512_ring_rsi;       /* 5121a0 rsi = [rbp+0x58] scratch ring (walked) */
    void    *s512_fwd_r12;        /* 5121a0 [rbp+0x50] = [S+0x20] r12 (forwarded) */
} pw_b_slot2_hop2_touched;

/* ---- 2026-12-10 07:43 UTC session (worker B): prepare-band settlement ---
   Tick-state bands (rsi=rcx tick-state = body+0x738): three ring headers spaced 0x18
   apart {array@+0, cap@+8, head@+0xc, count@+0x10} (element stride
   unobserved -- no walk exists) at +0x8c0/+0x8d8/
   +0x8f0 (band2 count @+0x8f8 overlaps band2's byte after array... layout:
   band0 {array+0x8c0, cap dword +0x8c8, qword +0x8cc carries head+count},
   band1 {+0x8d8/+0xe0/+0xe4}, band2 {+0x8f0/+0xf8/+0xfc qword}). Born zero
   in ctor 49aa70; free+zeroed by tick's gated clear (@d6e3, gate +0x950)
   and by body destroyers 482710/4bca00. Tick stacks band2's header addr
   into admission struct field @[rbp+0x1e0] (lea @db82) -- struct fields
   write-only in tick. Gate byte +0x950 written ONLY by prepare
   (1 @d0e2 heavy arm / 0 @d13a else); light mode never set. */
struct pw_b_tick_prepare_bands_touched {
    void    *band0_hdr;      /* tick+0x8c0 (lea r12 @d6f0) */
    void    *band1_hdr;      /* tick+0x8d8 (lea r13 @d713) */
    void    *band2_hdr;      /* tick+0x8f0 (lea rax @db82 -> [rbp+0x1e0]) */
    unsigned char gate950;   /* tick+0x950 (cmp @d6e3; prepare set @d0e2/d13a) */
    void    *vel_src_910;    /* tick+0x910 ptr (prepare read @cfc8) */
    void    *admission_struct; /* [rbp+0x180..0x1e0] tick middle-leg stack struct */
} pw_b_tick_prepare_bands_touched;

/* ---- 2026-12-10 07:53 UTC session (worker B): 512ae0 per-hit leg + 5126a0 tail ----
   512ae0 @0x140512ae0 (329 B REA, 84 insns fresh): per-hit float leg of the
   5121a0 scratch walks (J-named mega_scratch_slot2_hop2_float_leg, concurred
   site-for-site). rcx=host homed rbx @b0e; r8=out1 homed rsi @b08; r9=out2
   homed rdi @b00; xmm1 in homed xmm6 @b0b->cvt @b47. Reads host subobj
   [rcx+0x208] (rax @aef, [rax+8] @b11) * 0.8f @0x140bb4250 @b16 * host+0x204
   @b21; vcall [rax+0x130] idx38 @b29 (rax=[rcx] @b1e, rdx=lea[rsp+0x20] @af6);
   chain clamps 0..1 (xmm4=1.0 @0x140bb434c @b3f) and 1.0-((x-10)/10) via
   1.0@0x140bb4640 @b99 + div10 @0x140bb47b0 @ba1; writes out2 vec3
   [rdi]/[rdi+4]/[rdi+8] @c00/c0c/c11 and out1 [rsi]=xmm3 @c1a. 1 indirect,
   0 int divs, 3 float divs (@b7d/@ba1/@bf3), 0 backedges. RAW E8 = 2, both
   in 5121a0 (@387 hit leg / @3ed exit leg); REA callers = [5121a0] sole.
   No ring-header read anywhere (no [reg+8] div, no [reg+0xc] head) --
   DISCHARGES the 07:43 "512ae0 entry window" pick: the leg is float-only.
   5126a0 @0x1405126a0 (1076 B REA / 1088 B to 512ae0, 227 insns): 5121a0's
   tail callee (sole E8 @0x14051260d, REA sole). ring {array@[rbx+0x360],
   cap@[rbx+0x368] x5 int divs, head@[rbx+0x36c], count@[rbx+0x370]} stride
   9*qword=0x48 (lea [rdx+rdx*8] @fe/shl 5 @705); head pick div @6cd,
   loop backedge cmp edi,[rbx+0x370] @a62/jb @840 KEPT (live-count). 4 direct
   calls (1a7320 @908 / 1a7810 @93d / 2ff810 @9cc / 2fe790 @a2f). All 5 divs
   STAY DIV (ring birth/head discipline unquoted). */
struct pw_b_512ae0_leg_touched {
    void    *host_rcx;       /* 512ae0 rcx -> rbx @0x140512b0e */
    void    *host_sub_208;   /* host+0x208 ptr (rax @aef, [rax+8] @b11) */
    float    host_204;       /* host+0x204 scale @0x140512b21 */
    void    *out1_rsi;       /* arg2 r8 -> rsi @b08; scalar [rsi] @c1a */
    void    *out2_rdi;       /* arg3 r9 -> rdi @b00; vec3 [rdi+0/4/8] @c00 */
    /* 5126a0 tail ring: */
    void    *ring_entry_48;  /* elem = [rcx+0x360][slot] (+0x98 double @744, +0xa0 dword @73e) */
    /* ring hdr rel host: array@+0x360 cap@+0x368 head@+0x36c count@+0x370 */
    float    tail_204;       /* host+0x204 movss seed xmm2 @dd */
} pw_b_512ae0_leg_touched;

/* 2026-12-10 07:57 UTC hop-3 (591820 -> 5186e0/519ef0 -> 51aed0) touched
   fields (worker-B/hop3_20261210b.txt anchored windows). 5186e0 frame
   rbp=rsp_orig-0x158: [rbp+0x180]=rsi arg5, [rbp+0x188]=r12 arg6,
   [rbp+0x190]=rbx arg7 SCRATCH -> home [rbp-0x78], forwarded unread to
   51aed0 rdx @0x140518a2b (call @a31); [rbp+0x198] arg8 -> [rbp-0x60],
   [rbp+0x1a0] arg9 -> [rbp-0x58], [rbp+0x1b0] arg11 r15. 519ef0 frame
   rbp=rsp_orig-0x58: [rbp+0x78]=arg5, [rbp+0x80]=arg6, [rbp+0x88]=arg7,
   [rbp+0x90]=arg8 SCRATCH -> [rsp+0x28] for 51aed0 @1b2, [rbp+0x98]=arg9,
   [rbp+0xa0]=arg10. 51aed0 frame rbp=rsp_orig-0x78: [rbp+0xc8]=arg5,
   [rbp+0xd0]=arg6 SCRATCH -> rdx to 2ff810 @0x14051b5c1 (spawn flag
   [rax+0x88]=1 @5d4), [rbp+0xd8]=arg7, [rbp+0xe0]=arg8, [rbp+0xe8]=arg9,
   [rbp+0xf0]=arg10 -> rcx to 2ff810 @5c8, [rbp+0xf8]=arg11 ring probed
   @0x14051b0b6 (div [rsi+8]). Offsets relative to each callee frame. */

/* pw_b_hop4_spawn_touched (2026-12-10 08:00 UTC): 2ff810/1a7320/1a7810/2fe790
   arg roles settled this session. 2ff810: rcx(rbx) = particle ring
   {array@[rbx],cap@[rbx+8],head@[rbx+0xc],count@[rbx+0x10],spread@[rbx+0x18]};
   rdx(r12) = forwarded-unread ctx (zero [r12+disp] derefs); r8(r13) = pos vec
   {+0/+8/+0x10 doubles}. 1a7320: rcx = owner ([rcx+0x30] push ring), rdx stored
   at rec+8. 1a7810: rcx = owner ([rcx+0x30] append ring), rdx stored at rec+8.
   2fe790: rcx = particle ctx {ring@[rcx+0x18],used@[rcx+0x28]}, rdx(rbp) = pos
   vec {[rbp],[rbp+8],[rbp+0x10]}. Offsets relative to each callee frame. */

/* pw_b_meshbuild_hop5_touched (2026-12-10 08:02 UTC): 2ff810 mesh-build
   callees' arg roles settled this session. 20ff20: rcx(rbx) = ring owner
   {array@[rcx],cap@[rcx+8],head@[rcx+0xc],count@[rcx+0x10]} -- READ+WRITTEN
   (count inc @ffc9, cap cmp, append store @ffdb, grow 8e2260 max(2cap,0x20));
   rdx(rdi) = cell {ptr@[rdx], owner@[rdx+8]}. On 2ff810 lanes rcx=r12=
   mega scratch -> first true header touch of scratch on this chain.
   8fffc0/9012e0: rcx(rsi) = owner forwarded unread (zero [rcx+disp]
   derefs); rdx(rbx) = holder {ptr@[rdx]} gated cmp [rdx],0; r8(rdi) =
   temp {buf@+0,+8,+0x10,+0x18,+0x20,+0x24} swapped into two 0x28 events
   (tags [ev1+0x24]=0x24 @8fffc0 / 0xc @9012e0). 8d09c0/8ce5a0: rcx(rbx) =
   stack temp {vbuf@+0,vcap@+8,ibuf@+0x10,icap@+0x18,count@+0x20,+0x24};
   cap1=arg2*36 (8d09c0) / arg2*12 (8ce5a0), cap2=arg3*2; echo-guarded
   free+alloc pairs. Offsets relative to each callee frame. */

/* tick-all census touched fields (2026-12-10 08:05): wind ring
   {array@+2(floatptr*),cap@+4(uint),head@+5(int),count@+6(floatbits)}
   stride 0x1d0 (FUN_1402c9700 legs); emitter ring @param_1+0xc
   {array@+0x60?? -- param_1+0xc header, cap@+0x10(uint),head@+0x12,0x90
   entries} (FUN_140593030); particle drain rings 0x38 @elem+0x24 and
   0x28 @elem+0x18 under outer {+0,+8,+0xc,+0x10} (FUN_1402ffdf0).
   Offsets relative to each callee frame; vehicle/physics/rendering lane only. */

/* pw_b_giant_census_touched (2026-12-10 08:08 UTC): two tick-all giants +
   their depth-2 particle pair. 5972f0: rcx(r15) detonate ring
   {array@[r15],cap@[r15+8],head@[r15+0xc],count@[r15+0x10]} 12B elems
   {id@+0, life@+4, u16@+8}; r9(rsi) = marker ring owner (binary-search
   ring @+0x10 {cap@+0x10,head@+0x14,count@+0x18} stride 8 by [elem+0x98]==id);
   r8(r14) copied; param4(plVar21) marker ring {array@plVar21[9],cap@plVar21[10],
   head@[plVar21+0x54],count@plVar21[0xb]} stride 0x60 records
   {type@+0(int32 bits), size@+0x40(float pfVar29[0x10]), pos doubles @+0x10..,
   vel floats @+0x34..[0xd/e/f], attach-id@+0x48(pfVar29[0x12]), gate byte@+0x45};
   param7 world sub-objects: slot8 ring @+0x1178 (spawn bodies), particle
   holders @+0x548/+0x888/+0x8f0/+0x958/+0x9c0/+0xa28/+0xc98 (0x90 records);
   param11 slot40 ring @+0x6e0 {array@+0x6e0,cap@+0x6e8,head@+0x6ec,count@+0x6f0}
   stride 0x28; param14 ptr ring @+0x300 {array@+0x300,cap@+0x308,head@+0x30c,
   count@+0x310}; param9 inner-scan ring header {cap@[+0xca floatbits],
   count@[+0xcc], array@[+200]} stride 8.
   55a880: rcx(rbx) holder {ringA @+0xc8 {array@+0xc8,cap@+0xd0,head@+0xd4,
   count@+0xd8} ptr-elems, ringB @+0xe0, ringC @+0xf8 stride 0xc8,
   ringD @+0x130, byte@+0x128 suppress flag, counter@+0x110 %30,
   smooth pos @+0x58..0x80}; arg9 env ptr r15 (gain@+8, mute byte@+0x180).
   3067d0: ring {buf@+0x38,cap@+0x40,head@+0x44,count@+0x48} stride 0x60,
   AABB @+0x08..+0x30, prev @+0x60..+0x78. 306d00: ring {buf@+0,cap@+8,
   head@+0xc,count@+0x10} stride 0x48, AABB @+0x18..+0x40. */

/* pw_b_sim_prepare_gates_touched (2026-12-10 08:17 UTC): sim-core prepare
   gates. sim+0x3c40 dword @ctor 0x1407a2d24 = 0x10100: byte+0x3c40=0,
   +0x3c41=1 (prepare-1 enable), +0x3c42=1 (orbit arg4 r9d @0x1407b0426 +
   axis-draw gate @0x1407b1019), +0x3c43=0. Prepare ctx (r8/rbx): +0x8a0
   valid byte, +0x8a4 scale float, +0x8d8 visited counter, +0x8dc visible
   counter; ring headers (array/cap/head/count) stride-sampled:
   +0x168 ring {+0x168,+0x170,+0x174,+0x178} stride 0xe8, AABB@elem+0x90;
   +0x488 ring {cap@+0x488,head@+0x48c} floats @+0/+4/+8/+0x18. 28 walks
   total, elem AABB offsets vary. */

/* pw_b_render_bind66e2_touched (2026-12-10 08:15 UTC): render target
   subview bind helper @0x14066e2f0 arg roles. rcx/rsi = subpack ptr
   ([rcx] = target ptr); r8d/edi = subview index 0..3 (+0x2c w, +0x30 h,
   +0x28 fbo on target). Submit loop @0x1406d6a40: bl=0..3, rdi stride
   0x350 per iter, [r14+0xd4] count gates per-element submit. Funnel
   @0x1406e2d97: r12b=0 once. Offsets relative to callee frame. */

/* pw_b_subpack_ctor_touched (2026-12-10 08:40 UTC): subpack ctor chain.
   render_target_pack (embedded in render_state at +0x2628 app-dims /
   +0x2718 0x480x0x280; menu state pack at +0x2b98 builder unlocated):
   pack+0x00 = tower target ptr (writer: pack_update gated leg only
   @0x14066f76f via 0x1401b2940; init build never stores it);
   pack+0x08..+0x90 = 15 factory targets (1b2630, same w/h pair sites);
   pack+0x98 = subpack {target@+0x00 (66e210 store @2c2), ebx>>1 copies
   @+0x08/+0xc/+0x10/+0x14}; pack+0xc0..+0xec config (0xe0=2, 0xe4,
   0xe8=0x10, bytes d9/da); pack+0xd0 = subpack mode word
   (create_targets r8d @ece7); pack+0xcc/+0xc9 tower gates.
   mm_resource_target (0x58 alloc @269e / 0x70 tower @29aa):
   vtable@+0x00, refcount@+0x08, name str16 @+0x38 (ade30 copy),
   fbo@+0x28 (zeroed @ae72), w@+0x2c=max(edx,1), h@+0x30=max(r8d,1)
   (ade30 @ae7f/ae89, independent cmovb clamps), format@+0x40,
   +0x48/+0x4c/+0x50/+0x54 factory extras, tower +0x58 type word
   (==3 gate @f707), ring @+0x48 {buf,cap,head,count} stride 0xc.
   Funnel tile ctx: r14 = tile+0xb6e88; subpack lea @+0x7d8 has no
   located writer (ctor 897cd0 stamps slots +0x08..+0xfd8, +0x7d8
   between +0x770/+0x7f0 stamps). Offsets relative to each object. */

/* pw_b_menu_pack_touched (2026-12-10): menu render-state embedding.
   c_application_state_menu (vt 0x140b4da60, COL 0x140bf4338 TD
   .?AUc_application_state_menu@@): +0x570 = embedded render_state
   subobject (ctor 0x140898600 sweep @0x1408984a4; zero-band pre-init
   of its packs at rel +0x2628/+0x2718: [+0x48..+0x74]=0, [+0xe0]=2,
   [+0xe4]=2, [+0xe8]=0x10, [+0xec]=1). +0x2b98 = render_state+0x2628
   main pack (submit arg5 lea [rsi+0x2b98] @0x140840750). slot2 task
   0x14083a7b0 (vt byte+0x10) calls render_state_init 0x1406d16c0
   with rcx=menu+0x570 @0x14083ad1c -> pack_build x2 (main app-dims,
   fixed 0x480x0x280). Game state embeds the same render_state at
   +0xf238 (ctor 0x140899650 call @0x140899714; init lea [r14+0xf238]
   @0x14084c66b). Offsets relative to each object. */

/* pw_b_tickall_depth2_touched (2026-12-10 08:40 UTC): depth-2 inventory
   anchors. world_tick_all_systems @0x1405ebd20 (13555 B/347) depth-1 =
   82 resolved callees (ev_7dcfdfd7...) + 2 virtuals ([rax+0x130]
   @0x1405ec124, r10 slot 0x260 @0x1405eccaf). Depth-2 = 203 only-
   depth-2 targets (193 non-CRT). Largest new depth-2:
   0x14053a0a0 FUN_ 6243 B/135 (callers 546400/5474a0/5ddc50; 31 callees);
   0x1405297e0 scene_marker_geometry_build (see SYMBOLS-B): param_3
   worldctx {owner@[1], channel int@[0xf], sentinel float@[0x18],
   path ring {array@*param3+8, cap@+0x30, head@+0x34, count@+0x10,
   stride 0x48}, origin doubles @param3[9/10/0xb], vel float3 @param3[3],
   done byte @param3[5]}; records 0x28 stride {pos3@+0/+4/+8, normal
   @+0x10/+0x14/+0x18}; deferred event 0x28 {vt, owner@+8, buf@+0x10,
   count@+0x18, stride 0x28@+0x24}. Offsets relative to callee frame. */

/* pw_b_tickalloc_spawn_touched (2026-12-10 08:27 UTC): kind-dispatch
   spawn anchors. 0x14053a0a0 scene_object_kind_dispatch_spawn
   (6243 B/135): obj {kind int@+8, wrapper*@+0x90 (0x38, realloc'd
   each call), +0x98 id, +0x120/+0x124/+0x128 gate triple, +0x140/+0x1c0
   vec3 pairs, +0x188/+0x1a0 kind words, +0x240 blob, flag byte @+0x1bc,
   +0x364 blob ref, kind-0x3b fields +0x574/+0x578/+0x57c/+0x588, kind-0x48
   +0x580/+0x584 float clamp [1,5], ctrl +0xc0==0x1c / +0xe8/+0xec/+0xf0
   !=-1 test, +0x510/+0x518 tail vec, +0x5e0 slot}; wrapper 0x38
   {0..+0x38 zeroed, +8 subobj (kind0x3b), +0x18/+0x30 slots};
   kind-0x49 record 0x70 {id@+4, pts doubles @+8/+0x10/+0x18 and
   +0x20/+0x28/+0x30 ( +/- 5*id114 offset), ring@+0x40 {arr,cap@+0x48,
   head@+0x4c,count@+0x50,stride 0x20}}. 0x140546400 spawn_and_register
   + 0x1405474a0 gated twin: ctx ring {arr@+0x20,cap@+0x28,head@+0x2c,
   count@+0x30}. Offsets relative to each object. */

/* pw_b_megasole599_touched (2026-12-10 08:44 UTC): 5991e0/59a5f0
   spawn-helper interiors behind 5972f0 (5088/5751 B, sole caller
   5972f0 @0x1405978f5/@0x140597944). Both heavy-gated at entry
   (5991e0 cmp byte [rip+0x7563e1],0 @0x140599267; 59a5f0
   cmp byte [rip+0x754fb3],0 @0x14059a695 + per-type table gate
   [rdx+rax+0xcc450c] @0x14059a6b1 stride 0x34). Shared rings:
   param_3 holder ring {arr@+0x1c0,cap@+0x1c8,head@+0x1cc,
   count@+0x1d0} ptr elems +0x108 peer subobj; peer event queue
   {arr@+0x18,cap@+0x20,head@+0x24,count@+0x28} grow 8e2260
   max(2cap,0x20); search list {arr@[ctx+800],cap@+0x328,
   head@+0x32c,count@+0x330} (5991e0 case5 / 59a5f0 case1);
   59a5f0 local id ring {arr@local_1a0,cap@+1,head@+0xc,
   count@+2} 0xc-stride {id,life,u16} dedup tombstone 0xffff.
   Event records: 0x66 damage_character 0x38 {vt@+0, stamp
   0x66@+8, id@+0x10, float@+0x14, flag byte@+0x18, pos3
   @+0x1c..}; 0x6b damage_fish 0x38 {vt 0x140b5fc38}; 0x34
   physics_contact 0x40 {vt, stamp 0x34@+8, mat3x3 @+0x1c..,
   size@+0x34, clamp@+0x3c}; impulse 0x30 {dup vt stamps,
   owner@+8, vec@+0x10..+0x24, flag=1@+0x28} pushed via
   8f4750 to [owner+0x30]. Offsets relative to each object. */

/* pw_b_buildleg_spawn_touched (2026-12-10 08:44 close + this session):
   build-leg family behind 0x14053a0a0 kind dispatch (per-spawn-event).
   0x140534cc0 (1050 B, kind 1): body 0x4c20 {phys ctx subobjs
   +0x4780/+0x49d0, peer +0xe70, ring @+0x2758 {arr,cap@+8,head@+0xc,
   count@+0x10}, skin id word @+0x23a8, pose lanes @+0x218../+0x238..}.
   0x1405352c0 (643 B, shared join): movable 0x3e8 at [holder+0x18]
   {phys ptr @+0x268, vtable slot0 retire, slot 0x138 virtual post,
   4-qword scatter rows @+0x88 stride 8, n=[preset+4]}.
   0x140535550 (532 B, kind 0x3a): skin spawn via holder+0x20
   shared-ptr slot {byte@+0x64/65/68/69, float@+0x6c(a)/+0x70(b),
   dword@+0x84/d8, xmm 64B @+0x88..0xc8, clamp floor 0.2 @0x140bb3ff8}.
   0x1405350e0 (472 B, kind 0x48): creature 0xde0 at [holder+0x10]
   {subobj @+0x208, anim table @+0x4a8, name slots @+0xd98/da0/da8,
   flag byte @+0x3f5}. 0x140535770 (454 B, kinds 0x39/3e/3f): holder
   {shared body @+0x18 via 5352c0, skin slot @+0x28}. Resolvers
   (gap, no-.pdata): 536590 ecx 0..0x50 -> {0x62,0x98..0xa2,0xa6,0xb0,0};
   5362f0 ecx-2 0..0x49 -> tag map (see SYMBOLS lines). Offsets
   relative to each object. */

/* pw_b_env_wind_entry_touched (2026-12-10): 0x1402bfa00 env_ring_entry_wind_step
   per-env-entry record (rdi). pos doubles @+0x0/+8/+0x10; vel-state doubles
   @+0x18/+0x20/+0x28; floats speed_lo @+0x30 (10.0 rebuild), speed_hi
   @+0x34 (30.0), fade byte @+0x38, fade f32 @+0x3c, fade timer @+0x40;
   shared audio ptr @+0x58, audio id @+0x60; spawn counter @+0x50
   (gate regs r15b=ray-hit-below, sil=posY-5>terrainH, not fields); local ring {arr@+0x68,cap@+0x70,head@+0x74,
   count@+0x78} 0x38-records {pos3 dbl @+0x0.., vel3 f32 @+0x18.., scale
   f32 @+0x24, life i32 @+0x28, x2 @+0x2c, tag bytes @+0x30..0x33};
   LCG seed @+0x98; age f32 @+0x94 (+0.01/call); impulse f32 @+0x44 (1.0),
   burst seed @+0x48. Offsets relative to entry. */

/* pw_b_editor85_spawn_sites_touched (2026-12-10): the 8 unattributed
   spawn-wrapper call sites resolved this session. Sites live inside two
   giant JT dispatchers whose Ghidra bodies fragment to head stubs
   (855e20: 540 B/8 vs .pdata 35580 B; 85f6a0: 509 B/7 vs 36652 B) --
   resolve_containing_procedure returns not_in_procedure for every site,
   REA procedure_callers omits both, E8+.pdata censuses are authority.
   855e20 (r15=game ctx): 7x call 546400 @85b45f/85b8a6/85beb6/85c3e6/
   85c788/85dcbd/85e1cb, JT wires 87/88/92/95/96/106/107, rcx=lea[r15+
   0x18438] (rbx in wire-92), preceded by 546360 create (tag 0x42/0x43/
   0x47/0x49) + post 53c8c0 ([obj+5]=1) / 17b3b0 ([rax]=[rcx] deref).
   85f6a0 (r13=game ctx): 1x call 5474a0 @86126a, wire 77, preceded by
   547320 (rcx=[r13+0x18438], edx=[rax+0x10], r8=rax+0x18). Caller of
   both dispatchers: 86a4c0 fixed-step (86cfa0 also for 85f6a0).
   Rate = packet-case rate per fixed-step pass, not per-tick. */

/* pw_b_audio_spawner5618d0_touched (2026-12-10): 0x1405618d0 audio ring-entry
   sound setup + particle spawner (rdi=rcx entry, 0x110 stride in 563f40's
   ring). bytes: sound-select @+0x48 (main gate !=0), @+0x60 timer word
   (0x100 armed @1a54, spawn cadence), @+0x61 burst-select, @+0x78
   sound-select latch (cleared @1a0c), @+0x80/@+0x88/@+0xa0 holder ptrs,
   floats @+0x20 (base scale), @+0x44 (divisor), @+0x64/6c/70 (smooth),
   @+0x6c=0x3e4ccccd (0.2) tail preset. T8 append ring (rbx=[rbp+0x90]+0x2d0):
   {arr@[rbx],cap@[rbx+8],head@[rbx+0xc],count@[rbx+0x10]} ptr-array;
   grow max(2cap,0x20) via 8e2260 (r15d floor), divs @0x14056239f/@0x1405623ce
   STAY DIV (birth/head discipline unquoted -- J:1037 records mask-eligible
   on standing terms, NOT joined here). Offsets relative to entry. */

/* pw_b_predecessors_touched (2026-12-10 08:49 UTC): predecessor + burst
   touched fields. 547320 owner ring {items@rcx+8, cap@+0x10, head@+0x14,
   count@+0x18} (rbx=owner+8 in body; binary search by [elem+0x98]==id,
   bubble re-sort by +0x98 on miss-insert). 53cb80 obj {type@+8==0x49,
   counter@+0x114, link@+0x118 ([link]->[+0x38] mirror), subobj@+0x90
   (->[+0x18] gate at [sub+0x260]==0xa3, [sub+0x3ac] mirror,
   [sub+0x364] scale, [sub+0x374] cubed out, [sub+0x268] flush gate)}.
   562da0 entry {pos@+8..+0x20 doubles, vertical @+0x44, scale @+0x68};
   query-out {arr@[rsp+0x50], mod@[rsp+0x58], head@[rsp+0x5c],
   count@[rsp+0x60]}; candidate {flags@+0x14 &7, block@+0x18 (0x80 copy),
   peer@+0xc0 (type word @+0)}; arm rings [r14+0x1c0] {arr@+0x1c0,
   cap@+0x1c8, head@+0x1cc, count@+0x1d0}; push rings [rsi+0x18]
   {arr@+0x18, cap@+0x20, head@+0x24, count@+0x28}. Offsets relative
   to each object. */
struct pw_b_predecessors_touched {
    void    *owner_ring_items;  /* 547320 [rcx+8] (rbx) */
    uint32_t owner_ring_cap;    /* [rbx+8] div @450/@45f */
    uint32_t owner_ring_head;   /* [rbx+0xc] */
    uint32_t owner_ring_count;  /* [rbx+0x10] */
    int32_t  elem_id98;         /* [elem+0x98] binary-search key */
    void    *obj_link118;       /* 53cb80 [obj+0x118] -> [rax+0x38] mirror */
    int32_t  obj_counter114;    /* [obj+0x114] */
    void    *subobj90;          /* [obj+0x90] -> [+0x18] gated subobj */
    int32_t  sub_tag260;        /* [sub+0x260]==0xa3 gate */
    float    sub_scale364;      /* [sub+0x364] cubed scale */
    void    *burst_entry;       /* 562da0 rcx/rsi entry */
    void    *query_arr;         /* [rsp+0x50] out array */
    uint32_t query_mod;         /* [rsp+0x58] div ecx @ed4 */
    uint32_t query_count;       /* [rsp+0x60] outer bound */
    uint32_t cand_flags14;      /* [cand+0x14]&7 gate @ef2 */
    int32_t  cand_type;         /* [peer+0xc0] type word (1/2/4/8 arms) */
};

/* pw_b_scorer_chain_touched (2026-12-10 08:51 UTC): scorer-chain interiors
   behind 53cb80 + 562da0 normalize. Tag leaves are gap functions (no
   .pdata owner) with two-level JTs: byte idx table -> dword RVA JT
   (base = image base, add rdx/r8). Writes: 4f9a20 -> out vec3 (3 floats,
   rcx out, edx tag); 4f9790 -> xmm0 scalar (ecx tag); default tag>0xb0
   scalar 40.0 @0x140bb4bb4, vec (0.95,0.95,0.95). Tag 0xa3: scalar 100.0
   @0x140bb4c18, vec (0.25,0.25,10.0). 4f3b20 target {scale@+0x364,
   out@+0x368/36c/370, gate ptr@+0x268, subobj@+0x200, subobj2@+0x208
   (->[+0x148] receiver, [+0x40]/[+0x50] packed doubles, slot5 vcall)};
   factor 0.5 @0x140bb413c. 175690 vec3 in-place {x@+0,y@+4,z@+8}:
   zero-len -> (1,0,0) (1.0 @0x140bb434c). Offsets relative per object. */
struct pw_b_scorer_chain_touched {
    float   tag_vec_out[3];     /* 4f9a20 out [rcx] (tag>0xb0 -> idx0 block) */
    float   tag_scalar_xmm0;    /* 4f9790 return xmm0 */
    float   apply_scale364;     /* 4f3b20 [target+0x364] */
    float   apply_out368;       /* [target+0x368] (=vec0*scale) */
    void   *apply_gate268;      /* [target+0x268] null -> epilogue only */
    void   *apply_sub200;       /* [target+0x200] -> [+0x148] leg1 receiver */
    void   *apply_sub208;       /* [target+0x208] -> [+0x148] leg2 receiver */
    float   factor05;           /* 0.5 @0x140bb413c (4f3b20 both legs) */
    float   norm_x;             /* 175690 [vec+0] in-place */
    float   norm_y;             /* 175690 [vec+4] */
    float   norm_z;             /* 175690 [vec+8]; zero-len -> (1,0,0) */
};

/* pw_b_depth3_touched (2026-12-10 09:04 UTC): depth-3 tick-all census
   touched fields. 3067d0/306d00 twin rings {arr@+0x38,cap@+0x40,
   head@+0x44,count@+0x48} stride 0x60, dead test float@+0x44 vs 0.0,
   shrinkers 8e5060 (67d0) / 8e2360 (6d00), sole caller 308f20.
   2ffdf0 outer ptr-ring {arr@+0,cap@+8,head@+0xc,count@+0x10} +
   inner 0x38/0x28 drains. 303e50 ring {arr@+0,cap@+8,head@+0xc,
   count@+0x10} stride-0x48 inner entries, dead [elem+2]==0, extent
   seeds at param+0x38.. (0x47efffffe0000000 neg / positive pair).
   495e20 sync rings: outer stride 0x68, local query ring, member
   ring @param+0x78 {arr@+0x78,cap@+0x80,head@+0x84,count@+0x88},
   +-9 cell gate. 4f3ad0 packet {[rsp+0x20..28]=xmm1/2/3 floats}
   -> 4f3b20 rdx. bb60f0 = {1.0,1.0} f64 identity pair (.rdata const).
   Offsets relative per object. */
struct pw_b_depth3_touched {
    void    *twin_arr38;        /* 3067d0/306d00 [ring+0x38] */
    uint32_t twin_cap40;        /* [ring+0x40] div */
    uint32_t twin_head44;       /* [ring+0x44] load-only */
    uint32_t twin_count48;      /* [ring+0x48] gate @67fb */
    float    twin_dead44;       /* [elem+0x44] comiss 0.0 @682c */
    uint32_t outer_count10;     /* 2ffdf0 [rcx+0x10] gate */
    float    extent_neg_lo;     /* 303e50 param+0x38 seed block */
    float    extent_pos_hi;     /* 303e50 param+0x50 seed block */
    int32_t  member_count88;    /* 495e20 [param+0x11 qwords] count */
    float    pkt_x;             /* 4f3ad0 [rsp+0x20] = xmm1 */
    float    pkt_y;             /* 4f3ad0 [rsp+0x24] = xmm2 */
    float    pkt_z;             /* 4f3ad0 [rsp+0x28] = xmm3 */
    double   ident_pair0;       /* bb60f0 +0 = 1.0 (f64 lane) */
    double   ident_pair1;       /* bb60f0 +8 = 1.0 (f64 lane) */
};

/* 495e20 query pair (09:14 J / this session B verification) */
struct pw_b_octree_query_pair_touched {
    /* 0x1408bd970: caller-supplied stack out ring (495e20 zeroes @95e60-6c) */
    void *arr;              /* +0x00 */
    int32_t cap;            /* +0x08 */
    int32_t head;           /* +0x0c */
    int32_t count;          /* +0x10 */
    /* 0x1408bdb10 key vec3 (rdx) */
    int32_t key_x;          /* +0x00 */
    int32_t key_y;          /* +0x04 */
    int32_t key_z;          /* +0x08 */
    /* tree node child slots scanned by bdb10 (bx = tree + octant*8) */
    void *child_slot8;      /* [node+0x08..] 8 qwords */
    int32_t tree_count;     /* tree+0x48 dec @bdb10 dba1 */
};

/* 0x14049be30 tick-driver rings (2026-12-10 tick-lane entry census) */
struct pw_b_tick_driver_rings_touched {
    /* L1 ptr ring @host+0x468 */
    void **l1_arr;          /* +0x468 */
    uint32_t l1_cap;        /* +0x470 div @0x14049beb5 */
    uint32_t l1_head;       /* +0x474 load-only in window */
    uint32_t l1_count;      /* +0x478 loop bound */
    /* L2 ptr ring @host+0x480 */
    void **l2_arr;          /* +0x480 */
    uint32_t l2_cap;        /* +0x488 div @0x14049bf53 */
    uint32_t l2_head;       /* +0x48c */
    uint32_t l2_count;      /* +0x490 */
    /* L3 ptr ring @host+0x408 */
    void **l3_arr;          /* +0x408 */
    uint32_t l3_cap;        /* +0x410 div @0x14049bf8f */
    uint32_t l3_head;       /* +0x414 */
    uint32_t l3_count;      /* +0x418 */
    /* fire ring @host+0x1368 (5 divs, [obj+0x358] gate) */
    void **fire_arr;        /* +0x1368 */
    uint32_t fire_cap;      /* +0x1370 */
    uint32_t fire_head;     /* +0x1374 load-only */
    uint32_t fire_count;    /* +0x1378 */
    /* last ring @host+0x12c0 (3 divs per elem, freed+zeroed @0x14049c430-44a) */
    void **last_arr;        /* +0x12c0 */
    uint32_t last_cap;      /* +0x12c8 */
    uint32_t last_head;     /* +0x12cc */
    uint32_t last_count;    /* +0x12d0 */
    void *driver_gate;      /* [host+0x718] head gate */
};

/* 0x140301900 party ring + 0x1404a3590 voxel-box (2026-12-10 bridge verification) */
struct pw_b_particle_ring40_touched {
    void **arr;          /* +0 */
    uint32_t cap;        /* +8 (div @0x140301946/@19ba/@1a0b) */
    uint32_t head;       /* +0xc MOVES on pop @0x140301967 */
    uint32_t count;      /* +0x10 loop bound */
    /* 0x28 entry: vel floats @+0x18/+0x1c/+0x20, pos doubles @+0/+8/+0x10, life @+0x24 */
};
struct pw_b_component_voxel_box_touched {
    int32_t min_adj[3];  /* stack locals @3590: slot81 vec + comp ints -1 */
    int32_t max_adj[3];  /* slot82 vec + comp ints +1 */
    /* out ring (stack @rbp-0x20..-0x10): arr/cap/head/count, 0x18 records */
};

/* 2026-12-10 driver L1/L2/L3 rings (vehicle_body_perframe_driver_Bcost @0x14049be30):
   headers born zero in vehicle_body_ctor_fields @0x14049a390 (qword stores quoted in SYMBOLS-B UPDATED lines).
   L1 {arr@+0x468, cap@+0x470, head@+0x474, count@+0x478} div @0x14049beb5
   L2 {arr@+0x480, cap@+0x488, head@+0x48c, count@+0x490} div @0x14049bf53
   L3 {arr@+0x408, cap@+0x410, head@+0x414, count@+0x418} div @0x14049bf8f
   L3 teardown in FUN_14049bb87 @0x14049bc09-c1d (free + zero cap/head). Growers: none located (STAY DIV). */
struct pw_b_tick_driver_L123_rings_touched {
    void **L3_arr;   /* +0x408 */
    uint32_t L3_cap;   /* +0x410 */
    uint32_t L3_head;  /* +0x414 */
    uint32_t L3_count; /* +0x418 */
    void **L1_arr;   /* +0x468 */
    uint32_t L1_cap;   /* +0x470 */
    uint32_t L1_head;  /* +0x474 */
    uint32_t L1_count; /* +0x478 */
    void **L2_arr;   /* +0x480 */
    uint32_t L2_cap;   /* +0x488 */
    uint32_t L2_head;  /* +0x48c */
    uint32_t L2_count; /* +0x490 */
};

/* 2026-12-10 fire/last growers (vehicle_body_perframe_driver_Bcost @0x14049be30):
   FIRE {arr@+0x1368, cap@+0x1370, head@+0x1374, count@+0x1378} divs
   @0x14049c12a/c14b/c16a/c244/c26e (5x re-derive same slot/elem, head
   load-only, ZERO head stores binary-wide classified). Birth: zero via
   lea rax,[rsi+0x1368] @0x14049a92c stores [rax]=0/[rax+8]=0-qword(cap+head-lo)/
   [rax+0x10]d=0 (r14=0 xor @0x14049a3bd) in vehicle_body_ctor_fields.
   Grower: NONE located (ring_realloc/30/38 prefilter 0 candidates;
   11 lea[+0x1368] sites all other objects; driver body 0 grows).
   LAST {arr@+0x12c0, cap@+0x12c8, head@+0x12cc, count@+0x12d0} divs
   @0x14049c38a/c3b9/c3f4 (3x/looped elem gated [elem+8]<1). Birth: NO
   ctor store exists (ctor band +0x1218-qword .. +0x1308 gap covers
   +0x1218..+0x1338s other fields; ZERO host+0x12c0..0x12d0 stores in
   ctor transitive map -- header bytes in ctor object are the +0x1218
   subobject's tail, not this ring). Drain+zero in driver tail itself
   @0x14049c427-44a (free if cap!=0, arr=0/cap=0/head-qword=0). Filler:
   only classified writer-of-cap shape is ring18 append
   @0x1408c76c0 (grow max(2cap,0x20) via ring18_realloc_capacity
   0x1408e1930 + div @0x1408c7700, 0x18 entries) whose vehicle-range
   lea[+0x12c0] callers are a DIFFERENT object's string-ring field
   (0x1403698d0 rdi=[rip] global @0x14036e556, fork @0x14036e61e..);
   driver-host filler UNLOCATED. Both STAY DIV (do not mask). */
struct pw_b_tick_driver_firelast_rings_touched {
    void **fire_arr;   /* host+0x1368 */
    uint32_t fire_cap;   /* host+0x1370 */
    uint32_t fire_head;  /* host+0x1374 */
    uint32_t fire_count; /* host+0x1378 */
    void **last_arr;   /* host+0x12c0 */
    uint32_t last_cap;   /* host+0x12c8 */
    uint32_t last_head;  /* host+0x12cc */
    uint32_t last_count; /* host+0x12d0 */
};

/* 2026-12-10 sim-core tail census (simulation_render_submit_core @0x1407b01a0
   depth-1 FUN_ remainders; SYMBOLS-only descriptives, checkpoint FUN_ left):
   1d75e0 (252 B/5, 54 insns, 0 divs, 0 backedges): viewport-size tracker
   rbx=rcx[+0x1c]=cache w / [+0x20]=cache h vs rdx(app)+0x8f8/+0x8fc; on
   change stores ints + doubles-as-floats [+0x508]=0/+0x50c=cvtsi2ss(w)/
   +0x510=0/+0x514=cvtsi2ss(h), slot0 vcall [rax] on lea[rbx+0x290] @0x1401d7675,
   then glEnable(0xb71)/glDepthMask(0)/glDisable? (0xb44) IAT sequence +
   call 1d2780 + jmp IAT tail. Sole sim-core site @0x1407b1d92 (rcx=lea
   [r14+0x2328], rdx=rsi) between glEnable/glDepthMask(1) restore and QPC.
   1be9e0 (84 B/13, 27 insns, gap leaf): enum->GL-constant resolver
   cmp edx,9/ja 0 + byte? dword JT @0x1401bea34 (base IMAGE): map
   {0->0, 1->1, 2->0x300, 3->0x306, 4->0x301, 5->0x307, 6->0x302, 7->0x304,
   8->0x303, 9->0x305}; sim-core sites @0x1407b1226 (edx=8) + @0x1407b1233
   (edx=6) feed glUniform1i-ish IAT @0x1407b123d. O(1).
   2e6c30 (567 B/8, 119 insns, owner fragment @0x1402e6c39..0x1402e6c66 only):
   texture-upload sibling of 2e6850/2e6a40; gate cmp [rdx+0x10],0/jbe
   @0x1402e6c4e-58 KEPT; bind 0x8892, slot div [rdi+8] @0x1402e6c7d (head
   [rdi+0xc]) once, then 1bb820 unbind + identity-mat + uniform binds +
   [rdi+0x4e0]-bounded attrib loop (8 qword-stride elems @+0x468) + unbinds.
   Sole site @0x1407b0f6b (rcx=lea[r14+0x1fd0], rdx+0x20) type-3 arm.
   Callee 1d2780 (288 B/18): gate cmp byte [rcx+0x24],0/je ret @0x1401d278b-9b;
   ring walk idx vs count [rcx+0x38] cached esi, slot div [rdi+0x30] @0x1401d27df
   (head [rdi+0x34]), live-byte [elem+0x24] gate, type JT legs, slot+0x78
   vcall @0x1401d2876 -- per-call O(count). Callee 1bb820 head (owner
   fragment 0x1401bb839 span): pre-loop param bytes + [rdi+0x4e0] loop @0x1401bb851. */
struct pw_b_simcore_tail_touched {
    /* 1d75e0 tracker object (rcx): */
    uint32_t vp_cache_w_01c;   /* +0x01c cached app w */
    uint32_t vp_cache_h_020;   /* +0x020 cached app h */
    uint8_t  subobj_290[0x278 - 0x20]; /* +0x290 sub-object (slot0 vcall receiver); pads to +0x508 */
    uint32_t vp_f_w_508;       /* +0x508 zeroed on change */
    float    vp_f_w_50c;       /* +0x50c cvtsi2ss(app+0x8f8) */
    uint32_t vp_f_h_510;       /* +0x510 zeroed on change */
    float    vp_f_h_514;       /* +0x514 cvtsi2ss(app+0x8fc) */
    /* app object (rdx) as read by 1d75e0: w @+0x8f8, h @+0x8fc, scale @+0x900 */
};

/* 2026-12-10 1bb820 full-body verification (C/H/I-held name, SYMBOLS-only
   cost facts; checkpoint FUN_ left): program object (rdi=[batch+8]):
   +0x50 = gl program id dword (glUseProgram arg @0x1401bb83e);
   +0x468 = attrib-loc table base, 16B/entry {dword loc @+0} -- sole writer
     @0x1401b05b1 in mm_resource_program::create_and_link @0x1401b0250
     (null-name entries keep prior/zero value: test @0x1401b059d je @5a0);
   +0x4e0 = attrib count dword (enable-loop bound, re-read per iter @bb865).
   Uniform holders on batch (rsi=rcx): [rsi+0x28]->[+8] = matrix loc
   (glUniformMatrix4fv @bb87b-82, ptr=arg+0x108); [rsi+0x38]->[+8] =
   int loc (tail-jmp glUniform1i @bb88e-8a5, val 0); twin 1bb320 uses
   [rsi+0x20] only. GLEW slots: UseProgram 0x140ce71d0 / EnableAttrib
   0x140ce6da0 / UniformMatrix4fv 0x140ce71b8 / Uniform1i 0x140ce7030. */
struct pw_b_program_obj_1bb820_touched {
    uint32_t   prog_id_050;        /* +0x050 gl program */
    uint32_t   attrib_loc_468[];   /* +0x468 table, 16B/entry, dword @+0 */
    uint32_t   attrib_count_4e0;   /* +0x4e0 */
};

/* 2026-12-10 mesh-draw family census (H-held names; SYMBOLS-only _Bcost
   descriptives, checkpoint FUN_ left): material/descriptor object (rcx=rdi):
   +0x08 = program ptr (from 1bb650 lookup result @0x1401bb6b0, [desc+8]);
   attrib-loc holders (program+0x460 table, 16B/entry, name@+0 loc@+8 --
   writer @0x1401b05b1 in create_and_link; count [prog+0x4e0]):
     desc+0x10 vertexPosition_in holder, +0x18 vertexCoord0_in, +0x20 vertexColor_in
     (1bba60/1bb8b0 read [[mat+0x10/18/20]+8] = loc dword @bbb51/bb7c/bbac--
      1bb500 reads [[mat+0x10]+8]/[[mat+0x18]+8] only);
   uniform-loc holders (program+0x58 table base-uniforms; count [res+0x458]):
     desc+0x28 mat_view_proj holder -> [[mat+0x30]+8] in 1bba60 @bba7f
       (1bb500: [[mat+0x28]+8] @bb52f-class; 1bb8b0: [[mat+0x30]+8] @bb8cf);
     desc+0x38 textureDiffuse -> 1bba60 [[mat+0x48]+8]; desc+0x40 alpha ->
       1bba60 [[mat+0x40]+8]; desc+0x48 multiply_color (unused by the three
       mesh-draw bodies fresh-censused -- slot reserved by descriptor build);
   geometry (rdx=rsi): 1bba60/1bb500: vbo@[+0x60] ebo@[+0x64] count@[+0x5c]
     (direct fields); 1bb8b0: vbo holder=[[geo+8]+0x2c]@[geo+8],
     ebo holder=[[geo+0x10]+0x2c]@[geo+0x10], count=[[geo+0x10]+0x38];
   texture (r8=rbx): gl id @[tex+0x28] (BindTexture 0xde1 @bb1009-class).
   Colour quad input = 4 stack bytes (caller [rsp+0x68..6b] / [rsp+0x70..73]
   in 1bb500) converted cvtdq2ps /255.0 (@0x140bb4c74 fresh). */
struct pw_b_mesh_draw_material_touched {
    uint32_t   prog_loc_vertexPosition_010; /* [desc+0x10]+8 loc dword */
    uint32_t   prog_loc_vertexCoord0_018;   /* [desc+0x18]+8 */
    uint32_t   prog_loc_vertexColor_020;    /* [desc+0x20]+8 */
    uint32_t   prog_loc_matviewproj_028;    /* desc+0x28 holder (1bb500 [[+0x28]+8]) */
    uint32_t   prog_loc_textureDiffuse_038; /* desc+0x38 -> [[mat+0x48]+8] in 1bba60 */
    uint32_t   prog_loc_alpha_040;          /* desc+0x40 -> [[mat+0x40]+8] in 1bba60 */
    uint32_t   prog_loc_multiplyColor_048;  /* desc+0x48 (unused by 3 bodies) */
};

/* 2026-12-10 descriptor-builder verification (adc90 + 1bb1a0 companions;
   SYMBOLS-only _Bcost descriptives, checkpoint FUN_ left):
   1bb1a0 basic_shader_color descriptor (desc rcx):
     +0x08 = program ptr (lookup result @0x1401bb200);
     attrib holders: desc+0x10 vertexPosition_in, desc+0x18 vertexColor_in
       (NO vertexCoord0_in -- 1bb650 has it at +0x18, shifting everything);
     uniform holders: desc+0x20 mat_view_proj, desc+0x28 mat_world,
       desc+0x30 alpha, desc+0x38 multiply_color
       (NO textureDiffuse -- 1bb650 has it at +0x38).
   1bb500 reads [[desc+0x28]+8] (mat_world entry of THIS layout -- the
   matrix uniform), [[desc+0x30]+8] (alpha holder, Uniform1f @bb539),
   [[desc+0x38]+8] (multiply_color holder, Uniform4f @bb594); attribs
   [[desc+0x10]+8] / [[desc+0x18]+8]. Subpass material = host+0x390
   (lea r13,[r15+0x390] @0x1406aa383; r15=sim-core r14+0x2b18 field
   passed as subpass rcx @0x1407b1308).
   adc90: no fields (pure unit->enum table, @0x1401adcec JT). */
struct pw_b_basic_shader_color_desc_touched {
    void    *program_008;              /* +0x008 mm program ptr */
    void    *holder_vertexPosition_010;/* +0x010 -> entry (+8 = loc) */
    void    *holder_vertexColor_018;   /* +0x018 -> entry */
    void    *holder_mat_view_proj_020; /* +0x020 -> entry */
    void    *holder_mat_world_028;     /* +0x028 -> entry (1bb500 matrix loc) */
    void    *holder_alpha_030;         /* +0x030 -> entry */
    void    *holder_multiply_color_038;/* +0x038 -> entry */
};

/* 2026-12-10 line-program birth verification (bc440 + aff10 + 1ad200;
   SYMBOLS-only _Bdesc descriptives, checkpoint FUN_ left):
   platform object (rcx=rdi in bc440): vt mm_platform_base then
   mm_platform_api @c590; mutex at +8 (edx=2 @c473), cond at +0x58
   @c47d (via rbx=this+8 homes), thread-task queue ctor at this+0xa8
   (name "http" @0x140b8698c @c49f); subobject 1af930 at this+0xdb0
   (edx=2 r8d=0xc @c5b7); embedded mm_resource_program at this+0xdf0
   (built by bc440 tail: stack str16 "basic_shader_line" len 0x11
   @c5e2/c5f3/c60c -> aff10 rcx=this+0xdf0 @c61a).
   mm_resource_program object (aff10 rcx=rdi): vt program @aff48;
   +0x28 subobject {kind0 dword @+0x28 (=0 via 1ad200 mov [rcx],edx
   @ad21c with edx=0), name str16 buf @+0x30 len @+0x38} (1ad200
   field rcx=program+0x28); zeroed: byte +0x40=0, qwords +0x44/+0x4c,
   dword +0x54, counts [prog+0x458]/[prog+0x4e0]=0 (uniform/attrib
   counts -- no descriptor slot holders appended); callback array at
   +0x4e8 via 95c9f8 @affe0; zero band +0x568..+0x5a8 @affe9-1f.
   Contrast 1bb650/1bb1a0 descriptors: those store [desc+8]=program
   from 1b2db0 lookup and append 7/8 holder slots; the line program
   IS the program object, born kind0 with no holder appends. */
struct pw_b_platform_line_program_touched {
    void    *vt_mm_platform_000;       /* +0x000 mm_platform_api vt after ctor */
    void    *embedded_program_df0;     /* +0xdf0 mm_resource_program (basic_shader_line) */
    uint32_t program_name_kind_28;     /* [program+0x28] kind dword (=0 born) */
    void    *program_name_buf_30;      /* [program+0x30] str16 buf */
    uint32_t program_name_len_38;      /* [program+0x38] str16 len (=0x11) */
    uint32_t program_uniform_count_458;/* [program+0x458] =0 */
    uint32_t program_attrib_count_4e0; /* [program+0x4e0] =0 */
};

/* 2026-12-10 bbdd0 verification (platform+0x2c8 audio device mgr subobject;
   SYMBOLS-only _Bcost descriptive, checkpoint FUN_ left; D audio semantics
   + I threading concurred, CONFLICTS:412 held):
   mgr (rdi): pool gains 1.0f at +0x10/+0x3d8/+0x420/+0x478;
   slot arrays via 95c9f8 eh_vector_constructor_iterator (rcx=base,
   edx=stride 0x28, r8d=count, r9=slot-ctor): poolA base mgr+0x18 cnt 24
   (lea r8d,[rdx-0x10] edx=0x28), poolB base mgr+0x3e0 cnt 1
   (lea r8d,[rdx-0x27]), poolC base mgr+0x428 cnt 2, poolD base mgr+0x480
   cnt 4 (rsi=0 so lea[rsi+2]/[rsi+4]); poolB ring zero at mgr+0x408
   {arr,cap-head qword,count} (rax=poolB+0x30 stores @bbe63-6a);
   voice-hash zero mgr+0x520..0x530, listener zero mgr+0x538/540,
   effect/filter span mgr+0x550/558/564/56c/574 zeroed;
   lock gate at mgr+0x580 (abs platform+0x848): mutex-init 95e8a0 edx=2
   @bbf35 + cond-init 95ebec @gate+0x50 @bbf3f + [gate+0x98]=0 @bbf45.
   slot entry (0x28 stride): dword id @+0, float gain @+4 (=1.0),
   ptr @+8, ptr @+0x10, ptr @+0x18, byte active @+0x20 (twin ctors
   0x1408ecc90/ecbb0/eca00/ec9c0, 56 B each). */
struct pw_b_audio_device_mgr_touched {
    float    poolA_gain_010;           /* +0x010 =1.0f @0x1401bbded */
    float    poolB_gain_3d8;           /* +0x3d8 =1.0f @0x1401bbe2c */
    float    poolC_gain_420;           /* +0x420 =1.0f @0x1401bbe7e */
    float    poolD_gain_478;           /* +0x478 =1.0f @0x1401bbeb1 */
    void    *voice_hash_520;           /* +0x520 zeroed @0x1401bbedb */
    uint32_t voice_hash_count_530;     /* +0x530 dword zeroed @0x1401bbee9 (rbx+0x110) */
    void    *listener_538;             /* +0x538 zeroed @0x1401bbeef */
    uint32_t listener_540;             /* +0x540 dword @0x1401bbef6 */
    uint64_t effect_span_550;          /* +0x550.. zeroed span @0x1401bbfc-17 */
    uint32_t gate_kind_580;            /* +0x580 mutex-init edx=2 @0x1401bbf35 */
    void    *gate_cond_5d0;            /* +0x5d0 (gate+0x50) cond-init @0x1401bbf3f */
    uint64_t gate_pending_618;         /* +0x618 (gate+0x98) =0 @0x1401bbf45 (abs platform+0x? gate+0x98) */
};

/* 2026-12-10 17d220-pick discharge (input queues object at platform+0x908;
   SYMBOLS-only _Bcost descriptive, checkpoint FUN_ left; C input_queues_ctor
   family concurred site-for-site fresh):
   queues (rcx in 195560, bc440 this+0x908): 8 joystick slots stride 0x58
   zeroed via 195510 (word @+0=0, qwords +4..+0x4c=0, dword +0x54=0);
   [+0x2c0]/[+0x2c8]=0; 5 axis-pair entries at +0x2d0 stride 0x18 zeroed via
   195550 (qwords at entry+4/+0xc); [queues+0x348]=0x3f800000 qword (1.0f
   low dword); sparse zero band +0x2d4..0x344 (rbp-relative @1955cd-605);
   ring-header band +0x350..+0x418 zeroed in {qword,qword,dword} triplets
   (0x28 stride: qwords at +0x350/358, dword +0x370 first triplet);
   axis floats [+0x48c]q/+0x494d=0; slot-index dwords: [+4]=0 then
   [+0x5c]=1,[+0xb4]=2,[+0x10c]=3,[+0x164]=4,[+0x1bc]=5,[+0x214]=6,
   [+0x26c]=7 (0x58 stride, slot+4 = own index); pointer array
   [+0x420..0x480]=0 (13 qwords) + byte [+0x488]=0. */
struct pw_b_input_queues_touched {
    uint16_t joy_slot0_word_000;     /* +0x000 word=0 @0x140195512 (slot0) */
    uint32_t slot_index_dword_004;   /* [+slot+4] own index 0..7 @0x1401956cd-70a */
    uint32_t axis_gain_348;          /* +0x348 low dword of 0x3f800000 qword @0x1401955c5 */
    void    *ring_band_350;          /* +0x350..+0x418 zeroed triplets @0x140195609-6b8 */
    void    *ptr_array_420;          /* +0x420..+0x480 qwords=0 @0x140195714-774 */
};

/* B seed84cc80 touched fields (2026-12-10): 6950a0 event record {vt@+0,
   flag byte@+8, str16@+0x10 (buf@+0x10,len@+0x18), tag dword@+0x20,
   u16@+0x24}; 84e450 render-dispatch state bytes +0x353/+0x354 latches,
   +0x2760 subobject, ce178 host ptr; 7bd840 rings +0x74a8 (destroyed+rebuilt)
   and +0xbb5d0/+0xbb5e8 families; 7d2510 outer ring +0xbb738..+0xbb748
   (arr/cap/head/count) + inner 0x160-stride stack ring. */
struct pw_b_seed84cc80_touched {
    void    *ev_vt_000;            /* +0x00 dup-stamped vt (second wins) @0x1406950ea */
    uint8_t  ev_flag_008;          /* +0x08 flag dl @0x140695134 */
    void    *ev_str_buf_010;       /* +0x10 str16 buf @0x1406950fd */
    uint32_t ev_str_len_018;       /* +0x18 str16 len @0x140695160 */
    uint32_t ev_tag_020;           /* +0x20 tag r9d (0xff0000dc imm dead) @0x14069512b */
    uint16_t ev_u16_024;           /* +0x24 zero @0x14069512f */
    uint8_t  state_latch_353;      /* state+0x353 gate byte @0x1407bd865 */
    uint8_t  state_latch_354;      /* state+0x354 gate+done byte @0x1407bd817 */
    uint8_t  state_done_156b;      /* state+0x156b done byte @0x1407d2f75 */
};

/* 2026-12-10 camera helpers behind the 84e450 render legs (SYMBOLS-only
   _Bcost descriptives, checkpoint FUN_ left; H perspective ctor + C
   ui_draw_matrix_compute concurred as mechanism):
   mm_camera_perspective base ctor 194310 (gap leaf, 617 B): vt
   0x140b0d4e8 @+0 (slot0/1 0x14008fce0), double band +0x08..+0x260
   (1.0 qwords rax / 0 rdx), float band 1.0f @+0x88..+0x144, tail
   +0x268 (0), +0x26c (0.1f), +0x270 (1024.0f); NO +0x278 write
   (wrapper 194650: [cam+0x278]=1.0f + vt 0x140b03a70).
   orthographic compute 194e00 (vt 0x140b95578 slot0, 1371 B):
   reads doubles +0x08..+0x80, writes float vec3s +0x248/+0x254/+0x260,
   ortho matrix @+0xc8 from bounds +0x26c..+0x284 (left/right/near/far
   shape: [+0x278]=left [+0x27c]=right [+0x270]=near [+0x26c]=far
   [+0x280]/[+0x284]=bottom/top by div pairing -- recorded as written),
   proj @+0x148 via 179b80, final @+0x88 via 178570. */
struct pw_b_camera_touched {
    void    *cam_vt_000;           /* +0x000 base vt 0x140b0d4e8 @0x140194319 */
    double   cam_mtx_d_008;        /* +0x008..+0x260 double band (1.0/0) */
    float    cam_mtx_f_088;        /* +0x088..+0x144 float band (1.0f/0) */
    uint32_t cam_268;              /* +0x268 =0 @0x14019455e */
    float    cam_26c;              /* +0x26c =0.1f @0x140194564 */
    float    cam_270;              /* +0x270 =1024.0f @0x14019456e */
    float    cam_278;              /* +0x278 ortho left (wrapper/ortho callers) */
    float    basis_248;            /* +0x248 float vec3 (194e00 writes) */
    float    ortho_c8;             /* +0xc8 ortho matrix base (r14) */
};

/* 2026-12-10 editor descriptor-draw helper 691d60 behind the 84e450 seed
   legs (SYMBOLS-only _Bcost descriptive, checkpoint FUN_ left; H s171/s172
   concurred site-for-site fresh -- independent B-side verification):
   desc { program@+0x08, attrib holders +0x10/+0x18/+0x20 (loc @holder+8),
   uniform holders +0x30 (matrix) / +0x40 (scale) / +0x48 (colour) };
   geo { vbo holder@+0x08 -> [[+0x08]+0x2c], ebo holder@+0x10 ->
   [[+0x10]+0x2c] bind, count@[[+0x10]+0x38] }; tex bind id @[tex+0x28].
   Born ctor-fill at host+0x7398 (vt 0x140b86410 -> 0x140b5c3e0 second-wins,
   [desc+8]=0) in owner 0x1407ba570 + sibling 0x1408147e0; populated by
   691b90 (body unwindowed). Sibling descriptors at +0x73e8 (1bb650-built)
   and +0x7438 (6908c0-built). */
struct pw_b_editor_desc_draw_touched {
    void    *desc_prog_008;        /* +0x08 program ptr (0 at ctor-fill) */
    void    *desc_attrib_010;      /* +0x10 attrib holder idx3 FLOAT */
    void    *desc_attrib_018;      /* +0x18 attrib holder idx2 FLOAT */
    void    *desc_attrib_020;      /* +0x20 attrib holder idx4 UBYTE-norm */
    void    *desc_uniform_030;     /* +0x30 matrix holder */
    void    *desc_uniform_040;     /* +0x40 scale holder */
    void    *desc_uniform_048;     /* +0x48 colour holder */
    void    *geo_vbo_holder_008;   /* rdx+0x08 -> [[+0x08]+0x2c] ARRAY buf */
    void    *geo_ebo_holder_010;   /* rdx+0x10 -> [[+0x10]+0x2c] ELEMENT buf, count @+0x38 */
    uint32_t tex_id_028;           /* tex+0x28 bind id @0x140691e0d */
};

/* 2026-12-10 descriptor-builder write side (691b90/6908c0/1bb650/1bb1a0 template;
   discharges 10:59 pick; extends pw_b_editor_desc_draw_touched above):
   shared program object (desc+0x08, from 1b2db0 lookup-or-build):
     attrib table @prog+0x460 { count dword @+0x80 (prog+0x4e0) }, entries 0x10
       stride {name cstr@+0x00, loc@+0x08} (loc filled inside 1b2db0; 691d60 reads [entry+8]);
     uniform table @prog+0x58 { count dword @+0x400 (prog+0x458) }, same entry shape.
   desc holders populated by the builders: +0x10/+0x18/+0x20 attribs,
   +0x28/+0x30/+0x38/+0x40/+0x48 uniforms (+0x50 in 6908c0 only).
   Builders: 691b90 microprocessor_editor edx=5 (8 slots), 6908c0 editor edx=5
   (9 slots), 1bb650 basic_shader_color_texture edx=0 (8), 1bb1a0
   basic_shader_color edx=0 (7). Init-rate only (RAW E8 x1/x3/x7/x5). */
struct pw_b_desc_program_touched {
    void    *prog_008;             /* desc+0x08 shared program (1b2db0 result) @0x140691bf3-class */
    void    *attrib_table_460;     /* prog+0x460 base; count @prog+0x4e0 */
    void    *uniform_table_058;    /* prog+0x58 base; count @prog+0x458 */
    char    *entry_name_000;       /* entry+0x00 name cstr ptr (append writes) */
    uint32_t entry_loc_008;        /* entry+0x08 location (691d60 reads holder+8) */
    uint32_t attrib_count_4e0;     /* prog+0x4e0 inc-per-append @0x140691bfe-class */
    uint32_t uniform_count_458;    /* prog+0x458 inc-per-append @0x140691c85-class */
};

/* 2026-12-10 host bb-ring family (discharge of 11:03 pick (a); extends
   pw_b_editor_desc_draw_touched -- host rings walked by 7bd840/7d2510/7d1b40):
   host-c108 object (state+0x70 / [ctx]) carries:
     bb738 ptr ring {arr@+0xbb738 cap@+0xbb740 head@+0xbb744 count@+0xbb748}
       -- readers: 77e150, 7d2510, 7fdf70 (computed base), 7784f0 (computed);
       appender UNLOCATED (generic candidates 8b8fa0/8f4750 off-target);
       born-zero unquoted.
     bb5c0 subfield array {rings at base+0x10/+0x28 = host+0xbb5d0/+0xbb5e8:
       ringA {arr@+0xbb5d0 cap@+0xbb5d8 head@+0xbb5dc count@+0xbb5e0},
       ringB {arr@+0xbb5e8 cap@+0xbb5f0 head@+0xbb5f4 count@+0xbb5f8}}
       -- born zero in c_scene ctor 5e6940 @5e74ed window; populated via
       scene_init 5e7b20 -> 392f80 @5e7dab (interior unwindowed);
       gate byte [holder+0xbb601] (cmp @7bd880 / store=1 @7be020).
     bbaf8 ground ring {arr@+0xbbaf8 cap@+0xbbb00 head@+0xbbb04 count@+0xbbb08}
       -- 0x10-stride elems; writer 778aa0 x3 via 8db9c0 (computed base).
   ctx-side map ring (613cc0/613fc0 insert into ctx+0x60):
     {arr@+0x60 cap@+0x68 head@+0x6c count@+0x70} ptr ring, grown via 8e2260.
   generic ptr ring (8b8fa0 append / 8bac00 get / 8f4750 store-append):
     {arr@+0x00 cap@+0x08 head@+0x0c count@+0x10}, grow max(2cap,0x20). */
struct pw_b_host_bb_rings_touched {
    void    *bb738_arr;            /* host+0xbb738 ptr ring arr */
    uint32_t bb738_cap;            /* host+0xbb740 ring div denom (STAY DIV) */
    uint32_t bb738_head;           /* host+0xbb744 */
    uint32_t bb738_count;          /* host+0xbb748 */
    void    *bb5d0_arr;            /* host+0xbb5d0 ringA arr (bb5c0+0x10) */
    uint32_t bb5d8_cap;            /* host+0xbb5d8 ringA cap (STAY DIV) */
    void    *bb5e8_arr;            /* host+0xbb5e8 ringB arr (bb5c0+0x28) */
    uint8_t  bb601_gate;           /* holder+0xbb601 gate byte (store=1 @0x1407be020) */
    void    *bbaf8_arr;            /* host+0xbbaf8 ground ring arr (0x10 elems) */
    uint32_t bbb00_cap;            /* host+0xbbb00 ground cap (STAY DIV) */
    void    *map_arr_060;          /* ctx+0x60 map ring arr (613cc0/613fc0) */
    uint32_t map_cap_068;          /* ctx+0x68 map cap */
};

/* 2026-12-10 392f80 interior addendum (bb5 write side, priority pick):
   registry object at host+0xbb5c0 (scene_init 5e7b20: lea rcx,[r13+0xbb5c0]
   @0x1405e7d9e -> call 392f80 @0x1405e7dab). scan_and_register @0x140392f80
   stores *reg=a2, reg[1]=a3, scans data/microprocessors, per file calls
   file_register @0x140393b10 which INLINE-appends a 0x230 entry to ring
   reg+0x10 {arr@+0x10 cap@+0x18 head@+0x1c count@+0x20} -- in host coords
   host+0xbb5d0 {arr@+0xbb5d0 cap@+0xbb5d8 head@+0xbb5dc count@+0xbb5e0}
   (613b90 ringA / 7bd840 rebuild ring). Grow: if count==cap EDX=2*cap
   (LEA EDX,[R8+R8] @0x140393b7b, NO 0x20 floor in this inline leg) ->
   ring_realloc_capacity @0x140393b8c; push DIV @0x140393ba6. Caps from
   ctor-zero: 0,2,4,8,... (pow2). bb5d0 DIV->mask UNBLOCKED (no other
   cap writer located; rescan 3934e0 reuses same file_register leg and
   only sets entry+0x22c=1 dirty bytes in its head loop @0x140393545).
   registry+0x28 (=host+0xbb5e8, 613b90 ringB) has NO writer in
   392f80/3934e0/393b10/394140 (394140 walks ring at param_1 {arr cap@+8
   head@+0xc count@+0x10} = reg+0x00 for Steam-workshop files and calls
   csv_register; 3945b0 8f4750 site rcx=own+0x30 excluded). bb5e8
   writer + bb738 appender still unlocated; both STAY DIV. Generic
   store-append 8f4750 growth CONFIRMED max(2cap,0x20) in assembly
   @0x1408f476c-77d (decompiler dropped EDX); reserve-append 8b8fa0
   same idiom @0x1408b8fc6. */

/* 2026-12-10 bb738target addendum (7fdf70 @0x1407fe459 kill + rescan-leg
   windows; extends pw_b_host_bb_rings_touched above):
   - 7fdf70's 8f4750 site @0x1407fe459 appends to a FRESH STACK ring at
     [rbp-0x30] (born-zero via 0x1405769b0 6-insn ctor @0x1405769b7-be),
     value = fresh 0xc8 component via 0x1404602e0 -- NOT host+0xbb738.
     The bb738 appender is outside 7fdf70 entirely; header birth unquoted.
   - 7d3570 @0x1407d36c4 / 7d6740 @0x1407da64d rescan legs call 3934e0
     (rcx=host+0xbb5c0) then 613b90 (reader) -- neither writes bb5e8.
   - imm32 byte censuses: 0xbb738 x8 (readers only), 0xbb5e8 x4 (readers
     only), 0xbb5c0 x11 (9 code + 2 .rdata non-code). Any filler for
     bb738/bb5e8 must use a pre-offset register base, invisible to
     disp/imm censuses. Both rings STAY DIV. bb5d0 mask-unblock (11:40)
     unchanged. */
/* 2026-12-10 targeted-appender census addendum (discharges 11:13 priority
   pick (b); extends pw_b_host_bb_rings_touched above):
   - Raw E8: 0x1408f4750 x1225 sites / 407 owners; 0x1408b8fa0 x11 sites
     [7d7347,7d75d2,fa215,fa222,ffc23,56df4,56ec1,57087,571ee,58cde,61b80];
     0x1408e2260 x3060 sites. rcx-form histogram (1236 aligned appender
     sites): lea-obj 956 (+0x30 x919 dominant, +0x20f0 x28, singletons),
     lea-stack 73, mov-reg 187 (register-carried residual), mov-mem 12,
     add-imm 8.
   - ZERO sites target host+0xbb738 or registry+0x28 (host+0xbb5e8). The
     sole bb-target-disp instruction within 25 insns of any appender call
     is `add rcx,0xbb738 @0x1407ffbc3` feeding count-getter 0x14019dd90
     (7fdf70 reader) -- 76 insns before its stack-ring 8b8fa0 @0x1407ffc23.
   - Newly quoted 8b8fa0 sites: 855e20 x5 (lea [r13+0x18]), 85f6a0 x1
     (lea [r12+0x18028]) -- local rings; REA callees for 855e20
     (ev_9977c0a1...) lack the 8b8fa0 edge (Ghidra body-cut; raw E8 wins).
   - bb-family owners hold 0 ring_realloc_capacity sites except 393b10
     @0x140393b8c (bb5d0 inline grow) + 7d1b40 @0x1407d1c71 (own ring).
   - Conclusion: bb738/bb5e8 writers are inline grows or pre-offset
     register appends in unwindowed owners (or non-E8 edges). Both rings
     STAY DIV (appender + header birth both unquoted). bb5d0 mask-unblock
     (11:40) unchanged. Next: dynamic breakpoint on appenders/grower with
     rcx watcher, or bb738 header-birth ctor quote. */

/* 2026-12-10 bb738birth addendum (discharges 11:17 pick (a); extends
   pw_b_host_bb_rings_touched above):
   - host+0xbb738 is the +0xc8 ring of the host+0xbb670 SUBOBJECT:
       subobj { ring@+0x00, ring@+0x18, ring@+0x30, field@+0x48 (ctor
       0x140462fa0), ring@+0xc8 = host+0xbb738, ring@+0xe0 = host+0xbb750,
       triplet@+0xf8, EH-vector 16 rings @+0x110 (0x18 stride) }
     ctor 0x1405f4760 zeroes +0xc8 @0x1405f47b2-c5 ([rax]=0/[rax+8]=0/
     [rax+0x10]=0, rdi=0 @4778), called from c_scene ctor
     lea rcx,[rsi+0xbb670] @0x1405e757b -> call @0x1405e7582. Second
     caller @0x140897ab2 (different host, rcx=[rdi+0xb4f90]).
   - dtor leg 0x1405f4830: lea [reg+0xe0]->0x1408be870 @4890 (sibling,
     elems 0x20, two owned ptrs), lea [reg+0xc8]->0x1408be940 @489d
     (+0xc8 destroy: elems 0x2d10 via 8846d0 + sized-free @8be996).
   - sibling +0xe0 WRITER located: inline grow+append in 0x140784e30
     @0x1407851ba (rdi=[r15]+0xbb750 @16a; max(2cap,0x20) @51a8-b7;
     count++ @51c8; div @51d4; store @51da). Owner has ZERO +0xc8 accesses.
   - +0xc8 GROWER candidate UNSETTLED: 0x140471a50 lea r12,[rcx+0xc8]
     @471a9e -> 0x2d10 alloc + 0x1403176a0 -> grow @471ae9-afb; twin
     0x1404715a0 @471729/778. rcx/r14 caller provenance unquoted.
   - bb738 mask precondition: birth-zero DONE (this addendum); grower
     pending the 471a50 caller census. STAY DIV until then. bb5e8
     birth already quoted inline (c_scene ctor @5e751a-21); writer
     still unlocated. bb5d0 mask-unblock (11:40) unchanged. */

/* 2026-12-10 471a50-chain grower addendum (discharges 11:50 pick (a);
   extends pw_b_host_bb_rings_touched above):
   - host+0xbb738 (+0xc8 ring of the host+0xbb670 subobject) WRITE SIDE
     CLOSED: grower chain 471a50 (via 4714b0) + 4715a0 (via 471360),
     sole-caller complete (REA + raw E8 x1 each). Both: lea [reg+0xc8]
     on entry rcx (471a50 r12 @471a9e unsaved; 4715a0 rbx=[r14+0xc8]
     @471729, r14=rcx @4715d9), 8x { alloc 0x2d10 + ctor 3176a0 },
     grow-if-full max(2cap,0x20) via ring_realloc_capacity (471afb /
     471778), slot div, store. Elems = 0x2d10 vehicle-definition
     objects (matches 8be940 destroy sized-free).
   - Registry coordinate == host+0xbb670 at both joins (instruction-
     quoted): scene_init lea rcx,[r13+0xbb670] @0x1405e7d76 -> 46ea00;
     save 784e30 lea rcx,[rax+0xbb670] @0x14078523a (rax=[r15]=scene)
     -> 4714b0, with identical ([scene+0x17e8], [scene+0xbba08]) arg
     pair. Chain above: 86a4c0 @86abe8 rcx=[rbx+0xce190]+0x38;
     84cc80 @84d0ee rcx=r14.
   - Caps: born 0 (5f4760, 11:50) -> first grow max(0,0x20)=0x20 ->
     0x40 -> 0x80 pow2. bb738 DIV->mask UNBLOCKED on bb5d0 terms.
   - Residual (does not affect disposition): other 4714b0 callers'
     registry provenances (46fb20 entry-rcx passthrough closes to
     bb670 via 46ea00; 4be600 [[rcx+0xc0]+8] two-deref; 4c4010
     [rbp+0x88] rax-sourced; 554680 [[rbp+0x1e0]+0x38]) -- whether
     non-bb670 registries also feed a +0xc8 ring is open.
   - bb5e8 (registry+0x28) writer STILL unlocated; STAY DIV. */

/* 2026-12-10 bb5e8-writer addendum (discharges 11:54 pick (c); extends
   pw_b_host_bb_rings_touched above):
   - registry+0x28 (=host+0xbb5e8) WRITER FOUND:
     microprocessor_logic_csv_register @0x140393c80 inline-appends a
     0x230 kind-3 entry to reg+0x28 {arr@+0x28 cap@+0x30 head@+0x34
     count@+0x38}: dedup scan (div @0x140393cc9, len+memcmp match on
     entry+0x220/+0x218), grow-if-full max(2cap,0x20) @0x140393d63-75
     via 0x1408e2260, count++ @0x140393d84, slot div @0x140393d92.
     Sole caller: file_refresh_callback @0x140394140 (mov rcx,r15
     @0x1403943d6 -> call @0x1403943d9), r15=rdx @0x140394181 =
     registry (scan/rescan register cb+owner via 0x1401f7560).
   - Birth re-quoted: c_scene ctor 0x1405e6940 lea rcx,[rsi+0xbb5c0]
     @0x1405e74ed, ringB zero @0x1405e751a-21 (cap starts 0).
   - CORRECTION: file_register @0x140393b10 growth DOES carry the
     0x20 floor (mov eax,0x20 @0x140393b7f, cmovc @0x140393b86) --
     supersedes the 392f80-interior addendum above (NO-floor /
     0,2,4,8 wording refuted). reg+0x10 caps 0->0x20->0x40 pow2.
   - bb5e8 DIV->mask UNBLOCKED (birth + sole grower + heads load-only
     in 0x140613b90 / 0x1407bd840 readers). bb5d0 unchanged. */

/* 2026-12-10 80ea90-window addendum (extends pw_b_host_bb_rings_touched):
   - FUN_14080ea90 (1113 B) is a READ-ONLY pyramid-kind -> definition lookup:
     RBX=[host+0x70]; RCX=RBX+0xbb670 (registry) fed ONLY to
     component_definition_lookup_by_name @0x140471180 (case-insensitive
     linear scan of registry ring {arr@+0xf8,cap@+0x100,head@+0x104,
     count@+0x108} -- the host+0xbb738 ring's READ side: host+0xbb670+0xf8
     = host+0xbb768 is NOT bb738 (+0xc8); the finder walks +0xf8, so this
     reader does not touch the +0xc8 ring header at all).
     Per-call cost = 1 temp str16 alloc/copy + O(count) scan with
     2 allocs+copies+frees per elem. Sole caller 0x14080ef30 (2 sites:
     3 discarded warmup finder calls + 1 live 80ea90 leg) under editor
     slot_12 / 0x1407f1400 -- editor-action-time, zero bb-ring writes.
   - No new ring header: +0xf8 registry ring basis remains the 471-chain
     born-zero + max(2cap,0x20) grown ring (11:54 settlement stands;
     this session adds only that 80ea90/80ef30 are readers, not writers).
   - Prior "80ea90 x12 formation owner" phrasing RETRACTED: the 12 hits
     are 12 case-arm LEAs inside one read-only fn, not 12 formation sites. */


/* 2026-12-10 seed84cc80b addendum (extends pw_b_host_bb_rings_touched):
   - registry+0xf8 ring ({arr@+0xf8, cap@+0x100, head@+0x104,
     count@+0x108}) -- finder's ring (471180 div @0x1404711d5):
     born-zero in 5f4760 tail ([RBX+0xf8]/[+0x100]/[+0x108] zeroed);
     written by exactly two appends: 4714b0 @0x1404714d1-f8 (once per
     call) + twin 471360 @0x1404713e8-40c -- both grow-if-full
     max(2cap,0x20) via 8e2260. Caps 0->0x20->0x40 pow2; heads
     load-only in finder. Finder DIV JOINS the mask batch.
   - scene_frame_update (84cc80) non-tick prefix (this session):
     settings obj = [app+0x138a0] (289280 +0x88 block); profiler
     section ctx = [arg2+0x1a0] (1acca0/1acee0/1acf80 begin/end);
     frame counter [app+0xcdb80]++; gate byte 0x140cef64f selects
     tick-state exit (86a4c0) vs non-tick exit (86cfa0 dispatch:
     drain queue [app+0xce600] via 694230/790850, eviction ring
     [app+0xce2f0] {arr@+0xce2f0 cap@+0xce2f8 head@+0xce2fc
     count@+0xce300} via 85f6a0/89d4d0/7425a0, timestamp ring
     [app+0xce3b8] {arr cap@+0xce3c0 head@+0xce3c4 count@+0xce3c8}
     trim-to-100 + interval calc). All appended counts quoted in
     the 12:xx session entry; TYPES field names remain provisional. */

/* 2026-12-10 f2895e0 addendum (extends pw_b_host_bb_rings_touched; the
   music-manager layout behind 289280's "settings" object -- D's
   audio_music_mgr_base @0x140d066c0 alias, re-derived fresh):
   - mgr (+0x0) tick dword = 0x3c (0x1402890a6 init store);
     gain f32 @+0x48; mood applied @+0x4c (=5 at init @0x140289131);
     current holder @+0x50 (qword, zeroed @0x1402890e7);
     +0x58 byte flag (zeroed @0x14028925f; set to 1 in 2895e0 @0x14028962b
     iff clear -> qword @+0x58 = 1, the fault-path src);
     +0x5c/+0x60 dwords (qword @+0x5c zeroed @0x14028924e; +0x60 zeroed
     in 2895e0 @0x140289621 before the theme copy);
     +0x64 = -1 @0x140289255; theme table @+0x8..+0x47 (5 entries,
     stride 0x10: ptr@+8, len@+0x10; lens 0x1a/0x1b/0x18/0x18/0x19,
     ptrs @+0x8/+0x18/+0x28/+0x38 ... entry id reads [mgr+id*0x10+8/0x10];
     tail copies in 289280: [+0x88..0x9f]->[+0x68..0x7f], [+0xa0]->[+0x80]);
     mood target @+0xa0; frame counters @+0x84 (caps 0x8ca0/0x11940);
     tier thresholds imul rcx,[mgr] x0x78/0x12c/0x258 vs [+0x5c].
   - chan (stream channel via [[mgr+0x50]]): fade f32 @+0x40, flag byte
     @+0x54, loaded byte @+0x55; tile ring: arr @+0x20, modulo @+0x28,
     head @+0x2c, count @+0x30, played @+0x38 (zeroed at create
     @0x1401ab654/@0x1401ab729 where r14d=0; inc'd @0x1401ab7a2 in the
     skip loop guarded by [chan+0x30]>offset && modulo>0 via the
     @0x1401ab78a div); src @+0x18 (alGetSourcei arg2).
   - NO new ring header: the +0x20 tile array is a D-owned audio ring
     (grower 0x1409596f0-class push, outside B lane); 2895e0 only reads
     it (resume-offset sum) and never writes +0x28. */

/* 2026-12-10 eviction-leg addendum (extends pw_b_host_bb_rings_touched;
   the three rings behind the 86cfa0 eviction loop, fresh this session):
   - ce6b8 logic-event queue (694230): ring fields at queue+0x00..0x10
     {arr@+0, cap@+8, head@+0xc, count@+0x10} + ticket mutex @+0x18
     (cond @+0x68 abs, serving @+0x18+0x80=+0xb0? -- recorded as the
     [RBX+0x98]/[RBX+0x9c] offsets with RBX=queue+0x18: serving
     counter @queue+0x118, next ticket @queue+0x11c; delivery destroys
     previous *out occupant via slot0 vcall(rdx=1) before the store).
     Birth/grower unquoted -- div stays.
   - ce2f0 eviction ring (89d4d0 + 86cfa0 slot div): {arr@+0xce2f0,
     cap@+0xce2f8, head@+0xce2fc, count@+0xce300}; elems are 0x30-byte
     records (sized-free 0x14095c65c EDX=0x30 @0x14089d50c-514) with a
     subobject at elem+0x18 torn down via 0x14089e050 before the free.
     Timestamp advance target [app+0xce490]. Birth/grower unquoted.
   - 85f6a0 ctx stack ring: header POINTER at [rbp+0xf0] (8af670 reads
     r8=[rcx] then hdr {arr@+0,cap@+8,head@+0xc,count@+0x10}); index
     dword [rbp+0xf8]; count snapshot dword [rbp+0x48] (from
     [ctxptr+0x10] at head @0x14085f770); records are packets with
     type dword @+8 (JT idx = type-1, 196 cases @0x1408682bc).
     Head frozen across the loop by construction (common exit
     @0x14085f978 increments only [rbp+0xf8]). */

/* 2026-12-10 85e920 addendum (extends pw_b_host_bb_rings_touched):
   - self-peer inqueue (api+0x188 record +0xc0): {arr@+0, cap@+8,
     head@+0xc, count@+0xd0 abs}. Types switch [elem+8] 7..13 (JT
     @0x14085f67c). Case8 pushes into ce2f0 eviction ring (89d4d0
     consumer) sorted by elem+0x10; case7 stamps [api+0x338].
   - ce398 timing ring: {arr@+0xce398, cap@+0xce3a0, head@+0xce3a4,
     count@+0xce3a8} 0x10-byte entries {ms@+0, val@+8}; trimmed to
     <=0xb4; used for ce3b0 rate scale. Not mask-proven.
   - ce320 load-request ring: {arr@+0xce320, cap@+0xce328,
     head@+0xce32c, count@+0xce330}; cases 12/13 push 8bb260-popped
     records. Birth/grower unquoted -- div stays. */
/* 2026-12-10 868780 tail addendum (extends pw_b_host_bb_rings_touched):
   - ce350 cstr-drain ring: {arr@+0xce350, cap@+0xce358, head@+0xce35c,
     count@+0xce360} 0x20-byte entries {name@+0, len@+8}; drained by
     868780 leg 7 via 237000 + 89d2f0 clear. Birth/grower unquoted -- div stays.
   - ce368 voice ring: {arr@+0xce368, cap@+0xce370, head@+0xce374,
     count@+0xce378} 0x28-byte entries; drained by 868780 leg 8 into
     send_voice_message(0x3) + 89d240 clear. Birth/grower unquoted -- div stays.
   - api pop-queue (param_2+0x340): {arr@+0x340, cap@+0x348, head@+0x34c,
     count@+0x350} inline wrap-once pop (no div) in 868780 leg 9; ticket
     mutex @+0x358, cond@+0x3a8, serving@+0x3f0, next@+0x3f4.
   - sim input-dirty block (sim+0x1a10..0x1a54): buttons pair @1a10/1a18,
     axes @1a20..1a3c (8 floats), move pair @1a40/1a48, flag bytes
     1a50(vec2-copy src)/1a51(buttons)/1a52(axis mask)/1a53(move)/1a54(full);
     ticket mutex @1a58, cond@1aa8, serving@1af0, next@1af4.
   - obj snapshot fields: input copy @obj+0x23b0..0x23f4, move @2400/2404;
     parent-transform ids @obj+0x2100/2168/2438/620; anim mirror @obj+0x460..477. */

/* 2026-12-10 ce350/ce368 birth census addendum (extends
   pw_b_host_bb_rings_touched; discharges the 12:47 last-entry priority
   pick (b)):
   - ce350 cstr ring birth: [app+0xce350]=0 @0x14089984a,
     [app+0xce358]=0 @0x140899851, [app+0xce360]d=0 @0x140899858
     (c_application_state_game ctor @0x140899650, rsi=0; head-hi in the
     cap qword store @899851) -- born zero. Sole word-writers in .text
     (imm32 census x7 incl 2 .rdata): 868780 drain reads @0x140869160
     (DIV [r13+0xce358])/@0x14086916d + clear 89d2f0 @0x1408691c2;
     84f550 append @0x140850e80 (LEA [r14+0xce350], grow -> 8e13a0
     @0x140850ea4); ctor @899650; dtor-leg 89b2c0 @0x14089b511
     (LEA [rsi+0xce350] -> clear 89d2f0). Grower = 84f550 inline:
     max(2cap,0x20) @0x140850e93-9e then 8e13a0 (0x20-entry explicit-
     cap realloc, head=0). Caps 0->0x20->0x40 pow2 -- mask precondition
     COMPLETE for ce350 (birth + grower quoted). Elem 0x20 B
     {buf@+0, len@+8, capstr@+0x10, len2@+0x18}.
   - ce368 voice ring birth (same ctor, consecutive stores):
     [app+0xce368]=0 @0x14089985e, [app+0xce370]=0 @0x140899865,
     [app+0xce378]d=0 @0x14089986c -- born zero. Sole word-writers
     (imm32 x7 incl 2 .rdata): 868780 voice drain @0x1408691fc
     (DIV [r13+0xce370]) + clear 89d240 @0x14086926f; 84d380 append
     @0x14084dad2 (LEA [rsi+0xce368], grow -> 8e1290 @0x14084daf6);
     ctor; dtor-leg 89b2c0 @0x14089b504. Grower = 84d380 inline:
     max(2cap,0x20), then slot_array_resize_40 @0x1408e1290 (0x28-entry
     explicit-cap realloc, head=0). Caps 0->0x20->0x40 pow2 -- mask
     precondition COMPLETE for ce368. Elem 0x28 B (clear frees
     [elem+0x10] + sized-free on [elem] gated [elem+8]!=0).
   - api pop-queue (param_2+0x340): shrink cap expr SETTLED this
     session: [RBX+0x10] compared < (cap>>1) @0x140869382-87 and
     cap>0x20 @0x140869389-8d, EDX=cap>>1 live at CALL 8e2260
     @0x140869392 (the 12:30/12:47 "unset-cap" note is superseded --
     EDX is set by SHR EDX,0x1 @0x140869382; 8e2260 takes explicit cap,
     head=0 -- shrinking preserves nothing about head; pop wrap-once
     @0x140869357-68 is div-free regardless of cap).
   - ce320 load-request ring (bonus, same census): born zero in same
     ctor band @0x14089982b-32 (LEA [rdi+0xce320]); consumers 868620
     (DIV [rbp+0xce328] @0x140868668) + 85e920 cases 12/13 pushes
     (8e2260 grow per 12:33); grower birth quoted, append-side grow
     idiom per 12:33 -- recorded, disposition unchanged. */

/* 2026-12-10 ce320/ce2f0 grower census addendum (extends
   pw_b_host_bb_rings_touched; discharges the 12:52 last-entry priority
   pick (a) POSITIVE -- both rings MASK-UNBLOCKED):
   - ce2f0 eviction ring {arr@+0xce2f0, cap@+0xce2f8, head@+0xce2fc,
     count@+0xce300}, 8-byte ptr entries (record ptrs, 0x30 B each,
     destroyed by 89d4d0 sized-free 0x30). Birth: zero triplet in
     ctor band @0x1408997f4 (LEA [rdi+0xce2f0])..@0x140899807.
     Sole grower = 85e920 case8 inline append @0x14085ecd5-1d:
     popped elem from 8bb260 @0x14085ecc3; grow-if-full
     max(2cap,0x20) @0x14085ecef-f6 (cmovb edx,r13d=0x20) ->
     ring_realloc_capacity @0x1408e2260 @0x14085ecfd (explicit cap,
     head=0); count++ @0x14085ed0b; slot DIV @0x14085ed17
     ([arr+rdx*8] store @0x14085ed1d); then insertion-sort loops
     with DIV [rdi+8] @0x14085ed3b/@0x14085ed50/@0x14085edae
     comparing [elem+0x10] descending. Caps 0->0x20->0x40 pow2 --
     mask precondition COMPLETE for ce2f0 (birth 12:52 + grower
     quoted this session). Pop side 89d4d0 @0x14089d4ea DIV-mod +
     wrap-once advance + half-shrink 8e2260 (edx unset per 12:30 --
     cap expr unquoted, shrink-only, does not break pow2 mask).
   - ce320 load-request ring {arr@+0xce320, cap@+0xce328,
     head@+0xce32c, count@+0xce330}, 8-byte ptr entries. Birth:
     zero triplet @0x14089982b-32 (LEA [rdi+0xce320], same ctor band).
     Sole grower = 85e920 cases12/13 inline append @0x14085f5d4-1a:
     popped elem from 8bb260 @0x14085f5cc; grow-if-full
     max(2cap,0x20) @0x14085f5e8-f4 (cmovb edx,eax=0x20) ->
     ring_realloc_capacity @0x1408e2260 @0x14085f5fa; count++ @
     0x14085f608; slot DIV @0x14085f614 ([arr+rdx*8] store
     @0x14085f61a). SHRINK AT POP: 8d3fa0 @0x1408d3fa0 (138 B/7,
     REA asm ev_c99fc971...) DIV [RCX+8] @0x1408d3fab, sized-free
     0x10 @0x1408d3fbc, wrap-once head advance @0x1408d3fc5-dd,
     count-- @0x1408d3fe0, count==0 -> free + zero arr/cap
     @0x1408d3feb-ffa; else half-shrink: EDX=R9D>>1 @0x1408d4007-a
     (R9D=cap reloaded @0x1408d3fcb), gates count<cap>>1 @0x1408d400c
     + cap>0x20 @0x1408d4011, tail-JMP 8e2260 @0x1408d401f with
     EDX=cap>>1 LIVE (explicit-cap, head=0 -- so a later grow to
     0x40 resets head; steady-state append DIV (count+head-1)/cap
     == wrap-once form, div-free when count<cap). Caps stay
     pow2-or-0 across grow (max(2cap,0x20) from born-0) and shrink
     (cap>>1 of pow2, floor 0x20) -- mask precondition COMPLETE
     for ce320 (birth 12:52 + grower quoted this session). Readers:
     868620 drain DIV [rbp+0xce328] @0x140868668 over
     {arr@+0xce320,cap@+0xce328,head@+0xce32c,count@+0xce330} +
     8d3fa0 pop @0x140868737, loop while count [rbp+0xce330]!=0
     @0x14086873c-43. Allocation site (0x10 deploy-record alloc)
     NOT quoted (bounded residual -- deploy-record ctor is outside
     this census). */

/* 2026-12-10 ce398/ce3b8+89d4d0/popq census addendum (extends
   pw_b_host_bb_rings_touched; discharges the 12:54 last-entry
   priority picks (a)+(c) and attempts (b)):
   - ce398 timing ring {arr@+0xce398, cap@+0xce3a0, head@+0xce3a4,
     count@+0xce3a8}, 0x10-byte entries {ms@+0, val@+8}. Born zero
     in ctor @0x140899650 band @0x140899879-87 (rsi=0 qword/dword
     stores, same band as ce350/ce368/ce320/ce2f0). Sole grower =
     85e920 case8 inline append @0x14085ed72-94: LEA RSI,[r12+
     0xce398]; grow-if-full lea edx,[r8+r8] @0x14085ed86, cmp edx,
     0x20 @0x14085ed8a, cmovb edx,r13d @0x14085ed8d -> CALL
     slot_array_resize_16 @0x1408e14a0 @0x14085ed94 (explicit cap);
     count++ @0x14085eda0-a2; slot DIV @0x14085edae; elem zero +
     ms=174e40() @0x14085edc2-c7, val=[r14+0x10] @0x14085edc9-cd.
     Trim while count>0xb4 @0x14085edd1-4d (wrap-once head adv,
     count==0 free+zero @0x14085ee12-22, else half-shrink EDX=
     cap>>1 @0x14085ee28-2b -> 8e14a0 @0x14085ee3b). Delta-ring
     temp is stack-local (grow 8e7fa0 @0x14085eed3 etc.), NOT a
     permanent ring. Readers: 84cc80 tick-tail delta DIVs
     @0x14084d122/12d (divisor [r14+0xce3a0]). Caps 0->0x20->0x40
     pow2 -- MASK PRECONDITION COMPLETE for ce398 (birth + grower
     + shrink quoted; shrink cap>>1 floor 0x20).
   - ce3b8 timestamp ring {arr@+0xce3b8, cap@+0xce3c0, head@+
     0xce3c4, count@+0xce3c8}, 4-byte (dword ms) entries. Born
     zero @0x140899897-a5 (same ctor band; rate-scale float init
     [rdi+0xce3b0]=0x41800000 @0x14089988d adjacent). Sole grower =
     86cfa0 inline append @0x14086d4a4: LEA RBX,[rsi+0xce3b8]
     @0x14086d47f; grow-if-full max(2cap,0x20) @0x14086d492-9e ->
     slot_array_resize_4 @0x1408e7fa0 @0x14086d4a4; count++ @0x14086d4b0-
     b2; slot DIV @0x14086d4be; store [arr+slot*4]=EDI @0x14086d4c4.
     Trim while count>100 (0x64) @0x14086d4c7-53e (wrap-once adv
     @0x14086d4e0-f9, count==0 free+zero except head-kept shape
     @0x14086d502-16 -- free gated cap!=0, qword head-count zero
     runs both paths per jc target @0x14086d530; half-shrink EDX=
     cap>>1 @0x14086d518-1b -> 8e7fa0 @0x14086d52b). Interval calc
     reuses cap DIVs @0x14086d561/56b. Caps 0->0x20->0x40 pow2 --
     MASK PRECONDITION COMPLETE for ce3b8.
   - 89d4d0 ce2f0 pop {arr@+0,cap@+8,head@+0xc,count@+0x10}
     (173 B/9, REA asm ev_7ae24d94... + capstone popq89d4 txt):
     head DIV @0x14089d4ea; optional 89e050 leg @0x14089d507 +
     sized-free 0x30 @0x14089d514; wrap-once adv @0x14089d521-33;
     count-- @0x14089d536; count==0 free+zero arr/cap (head kept)
     @0x14089d53c-54c; else half-shrink EDX=R9D>>1 @0x14089d55a-5d
     (R9D=cap reloaded @0x14089d519), gates count<cap>>1 @0x14089d55f-
     62 + cap>0x20 @0x14089d564-68 -> CALL 8e2260 @0x14089d56d with
     EDX=cap>>1 LIVE. The 12:30/12:54 "edx unset" note is
     SUPERSEDED -- cap expr = cap>>1 floor 0x20, same idiom as
     8d3fa0/868780-pop/ce398/ce3b8 trims. Callers complete =
     [0x14086a4c0, 0x14086cfa0] (REA ev_30417dbd...); RAW E8
     fresh x2 [@0x14086ad5f, @0x14086d35d] concurring. Closes the
     last unread cap expr in the ce-family.
   - api pop-queue (param_2+0x340) {arr@+0x340,cap@+0x348,head@+
     0x34c,count@+0x350} tick-server object (param_2 = rsi home,
     ticket block +0x358): 868780 is the ONLY ring-base former
     (LEA RBX,[rsi+0x340] @0x140869331 fresh both REA asm
     ev_00a75dbd... and capstone); fetch DIV MOV R9D,[rbx+0xc]/
     MOV R10D,[rbx+8]/DIV R10D @0x140869340-4d; wrap-once adv
     @0x140869357-68; count-- @0x14086936b; count==0 free
     9b6ac0 + zero arr/cap (head dword kept) @0x140869371-79;
     else half-shrink EDX=cap>>1 @0x14086937f-82 -> 8e2260
     @0x140869392 (EDX live); enqueue 236ed0 @0x14086939d; loop
     while count [rsi+0x350] @0x1408693a2-a9. Birth/grower NOT
     found: raw LEA[reg+0x340] census x304 binary-wide (popq89d4c
     txt) -- no other owner pairs ring touches with the
     {+0x358,+0x3a8,+0x3f0,+0x3f4} ticket block; the api ctor
     (param_2 class) is unidentified and its +0x340 zero band
     unquoted. Fetch DIV @0x14086934d STAYS DIV (grow side
     deduced absent from static evidence -- if a grower exists
     it uses a computed base, e.g. [holder]+0x340 via a
     subobject pointer this census cannot follow). */

/* 2026-12-10 13:03 UTC callers84 addendum (extends pw_b_host_bb_rings_touched;
   discharges the 12:57 priority pick (b) -- both 84cc80 callers priced):
   - game_state_update_dispatch (84d380, slot6 vt 0x140b104a0+0x30):
     RSI=game/ R15=ctx(RDX)/ R14=appdata(R8). Legs: 266330 timer svc
     (rcx=[r8+0x10]; [rsi+0x30/0x34] 2000/60000ms anchors; ring at
     [rsi+0x18] {arr,cap@+0x20,head@+0x24,count@+0x28} div @266407 --
     bio tail past @26644f unpriced); 1s crash pair ([0x140cfe394] vs
     174e40 @84d3b2); 869530 @84d41a unconditional; settings-child
     6fbc60 @84d43a ([rcx+0xd0]->[+0xa0]->[+0x60] ring div @6fbcae +
     vcall +0x138); %600 hash leg -> 86d7f0 @84d469 (cef64e byte);
     84cc80 gate: [rsi+0x350]!=[rsi+0xce190] OR byte[rsi+0x331]==0
     (@84d475-85 -- worker-live byte==1 with current==sim SKIPS to
     slot5); slot5 @84d514 ([rsi+0x350] current, vcall +0x28);
     ce600 drain 694230->7b6060 @84d572 loop; ccf00/ccf08 lazy picks
     (div [rsi+0xccec0] @84d604 / [rsi+0xccee8] @84d6af -- STAY DIV);
     sim legs 84df30/84e0f0 start-stop ([331]/sim+0x3010/[rsi+0x330]);
     7aec00 @84d746 (ce6b8 queue); Steam voice attach/teardown
     ([0x140cc56c8]/[0x140cc56b0] ctxs); sim+0x1afd one-shot zero
     band + [sim+0x590/598] destroys ([rax+0x450]); 7a1ea0 tag pick;
     voice ticket ([rax+0x48] get, >0x100 gate, TLS memcpy, ce368
     append -> 8e1290 div @84db10 -- 12:52 mask entry); anim-word
     leg (259450); rotate 84e2b0 @84ddba; 6d2790 @84ddd6; ce5a0
     walk div @84de07 + 89da60 (STAY DIV); evt slot0 destroy.
     NO new mask entry (ccf00/ccf08/ce5a0 births unquoted).
   - update_thread::tick (8496c0, slot1 vt 0x140b581b8 @ app+0xce1a0):
     r14=self; t0=174e40; ticket on [self+0xa0] (95e8d0/95ec38/
     95e8f4, serving [rbx+0x98]/next [rbx+0x9c]); CALL 84cc80
     (rcx=[self+0x88], rdx=[self+0x90], r8=[self+0x98],
     r9=[self+0x98]+0x280) @84975f; release ([rbx+0x98]++ +
     95ebc4 broadcast); NAKED SPIN 174e40-sub-cmp0x10-jb @8497a1-ab
     (16ms floor, ZERO Sleep/pause/yield -- 1 core 100% when
     [app+0x331]==1). Perf bug; fix shape = Sleep(1) tail or timed
     cond-wait on the same ticket CV (human patch-batch call; the
     sibling 0x14018c650 Sleep(1) form is the proven template).
   - 84cc80 axes separated: caller gate = threading ownership
     ([331] + current==sim); cef64f byte @84ce76 = heavy/light
     split (EXIT A 86a4c0 fixed-step vs EXIT B 86cfa0). Independent.
*/

/* 2026-12-10 13:07 UTC 266330-tail addendum (extends
   pw_b_host_bb_rings_touched; discharges the 13:03 priority
   pick (b) -- the last unpriced leg inside the 84d380 dispatch):
   - timer owner (RSI=RCX, two call sites with distinct rcx
     provenance: 84d380 rcx=[r8+0x10] settings ptr @84d3ad;
     83e420 rcx=[r8+0x10] appdata ptr, r8=R12 entry arg2 @83e486/
     83e49c -- whether the objects share this layout is UNVERIFIED,
     quoted site-local only): ring1 {arr@+0x00, cap@+0x08,
     head@+0x0c, count@+0x10} pending-input 8-byte ptrs; ring2
     {arr@+0x18, cap@+0x20, head@+0x24, count@+0x28} in-flight ops;
     [owner+0x30] last-move-ms (2000ms gate @266372-75);
     [owner+0x34] 60s anchor (ratchet @26635a-67, value unused
     downstream in 266330 -- recorded). Ring1 pick div @266389,
     ring2 tail-slot div @2663db (after max(2cap,0x20) grow @2663af-
     ba -> 8e2260), walk-slot div @266407. Births/ctors for both
     rings UNQUOTED -- divs STAY DIV (no mask entry).
   - task elem (0xf8 bytes per delete_task sized-free, A:601/
     G:320): [task+0x08] done/state int (read under [task+0x10]
     mutex by 17d0a0 @17d0f1); [task+0x10] mutex (ticket block;
     95e8d0 lock @17d0cc / 95e8f4 unlock @17d0fc, fail->95ef7c);
     str16 name at +0xe0 {buf@+0xe8, len@+0xf0 (dword at +0x28 of
     the rsp temp = elem+0xf0), cap@+0xf4}: wait -- the walk reads
     [elem+0xe0] as the len dword @26641e (cmp [rdi+0xe0],0) and
     [elem+0xe8] as buf @26644f and [elem+0xf0] as len @266431.
     Two dword reads 0x10 apart cannot both be the str16 len;
     recorded VERBATIM as shipped offsets (e0 gate dword, e8 buf
     ptr, f0 len dword) WITHOUT assigning a str16 layout -- the
     +0xe0 dword may be a refcount/state field whose zero skips
     the done branch. delete_task (8de500) frees bufs at +0xe8/
     +0xc8/+0xb8 (A:601) -- +0xe8 buf is therefore the name buf;
     +0xe0 vs +0xf0 semantics left open (dynamic settler).
   - walk dead-copy: stack str16 [rsp+0x20] {buf, len@+0x28}
     reserve(17ca10 len+1 @266442) + memcpy(9a1120 @26645e) +
     erase(8d23b0 @26646a) + free(9b6ac0 @266478) with NO read of
     the temp between copy and free (fresh window @266427-82).
     Proposed deletion shape recorded in PROGRESS (human
     patch-batch call; out-of-window consumer must be excluded
     first). Erase 8d23b0: head div @8d23ca, delete_task @8d23d9,
     shift 2 divs/step @8d23ff/09, count--, count==0 free+zero
     (head kept), else half-shrink EDX=cap>>1 -> 8e2260 @8d245c.
*/

/* 2026-12-10 13:10 UTC popqctor addendum (extends
   pw_b_host_bb_rings_touched; discharges the 13:07 priority
   pick (a) -- the pop-queue api ctor; supersedes the 12:57
   finding-4 "birth not found" note verbatim):
   - api subobject (owner+0x280; 23e580 called lea rcx,[rdi+0x280]
     @0x14027a644 by 0x14027a4e0 sole caller; poller 54ba40 site
     @0x1407b9e7b passes the same +0x280 subobject as rdx):
     {word@+0x338, tick@+0x33c, pop-queue ring {arr@+0x340,
     cap@+0x348, head@+0x34c, count@+0x350} born-zero @0x14023e77c-
     a7 (word@338/dword@33c/[rax]/[rax+8]/dword[rax+0x10] all 0,
     rbp=0), ticket block at subobj+0x358 (rbx=rax+0x18; 95e8a0
     edx=2 @0x14023e7c4 + 95ebec @0x14023e7ce + serving dword
     [rbx+0x98]=0 @0x14023e7d4); sibling ring at +0x3f8 zero
     @0x14023e7db-f9; [subobj+0x188]=0 @0x14023e6f3; byte
     [subobj+0x410]=0 @0x14023e7fc}. The 868780 consumer
     (rsi=rdx home @0x1408687cb per J:1178-class homing) reaches
     this subobject as param_2; fetch DIV @0x14086934d reads
     cap@[rbx+8] with rbx=lea[rsi+0x340] @0x140869331.
   - logic_event_queue_push (236ed0, 287 B/10): ring
     {arr@+0, cap@+8, head@+0xc, count@+0x10} on rcx (rsi home);
     ticket at ring+0x18 (rbx=lea[rcx+0x18] @0x140236ee8 --
     next@[rbx+0x9c]/serving@[rbx+0x98]/cond@[rbx+0x50]; the
     +0x18 shift of the ticket fields is identical in the
     ring-relative home (pop-queue: ticket at subobj+0x358 =
     ring+0x18) and the poller home (rcx=r14+0x340, ticket at
     +0x358 -- same subobject). Grow-if-full max(2cap,0x20)
     @0x140236f5d-68 -> ring_realloc_capacity 8e2260
     @0x140236f6e (EDX live, head=0); slot div r8d @0x140236f88
     ((head-1+count)%cap); store [rsi][rdx*8]=r14 @0x140236f8e.
     RAW E8 x379. Sole pop-queue grower (poller @0x14054baec is
     the only pop-queue push site quoted; 868780's 11 pushes go
     to the wire dest ring r15, distinct home).
     Caps 0->0x20->0x40 pow2 (born-0 + this grow + 8e2260
     head=0 + pop shrink cap>>1 @0x14086937f-82) -- fetch DIV
     @0x14086934d and push slot div @0x140236f88 (pop-queue
     instance) MASK-UNBLOCKED.
   - poller (54ba40, 210 B, user_defined
     vehicle_load_request_state2_to4_promote): owner ring
     {arr@+0x320, cap@+0x328, head@+0x32c, count@+0x330}
     div @0x14054ba8a (STAY DIV -- birth unquoted, different
     ring); gate byte [rip+0x7a3bad]==0 @0x14054ba9b; promote
     state 2->4 @0x14054bab7 + 0x18 alloc + stamp
     [rax+8]=0x29/vptr 0x140b66be0/[rax+0x10]=id + push
     236ed0(lea[r14+0x340]) @0x14054bae5-ec. Callers x3 fresh:
     86a4c0 rdx=rdi=[rbp-0x58] @0x14086afaa; 5ebd20 rdx=r12
     @0x1405eea0b; 7b9d2c rdx=lea[rbp+0x280] (rbp=[rsp+0x180])
     @0x1407b9e7b. Is_done via 17d0a0 @0x14054baae.
   - peer-register factory (23d950, 210 B/3): 0xD0 record
     (alloc @0x14023d966, [rax+8]=3, vptr lea[rip+0x94cbd7]);
     inline ring born-zero at [r14+0x18] {[rcx]=0/[rcx+8]=0/
     dword[rcx+0x10]=0 @0x14023d999-a0} + ticket init at
     rbx=[rcx+0x18] (95e8a0+95ebec+[rbx+0x98]=0 @0x14023d9b7-c7);
     [r14+0x10]=peer word @0x14023d9ce; inline append into
     holder ring (grow max(2cap,0x20) -> 8e2260 @0x14023d9f0,
     div @0x14023da0a); ret record; callers pass [rax+0x18] as
     the 868780 out-ring (wire queue) -- distinct home from
     the api subobject +0x340 ring (both recorded; the two
     +0x18 offsets must not be conflated).
*/

/* 2026-12-10 13:14 UTC owner266330 addendum (extends
   pw_b_c_application_data_touched; discharges the 13:10
   priority pick (a) -- the 266330 owner class; the
   266330 owner is c_application_data+0x10, the timer
   ring pair born INLINE in c_application_data_ctor
   27a4e0 (NOT in 23e580, whose receiver is appdata+0x280):
   - ring1 {arr@+0x10, cap@+0x18, head@+0x1c, count@+0x20}
     zero-inline @0x14027a516-51d (rbx=RDI+0x10: [rbx]=0,
     [rbx+8]=0 cap+head qword, dword [rbx+0x10]=0 count);
     sibling header +0x18..0x2f zero @0x14027a520-52f;
     anchors dword [rbx+0x30]=174e40() @0x14027a532-37
     (appdata+0x40 last-move), dword [rbx+0x34]=174e40()
     @0x14027a53a-3f (appdata+0x44 60s-ratchet).
   - ring2 {arr@+0x28, cap@+0x30, head@+0x34, count@+0x38}
     in 266330 RSI coords {arr@+0x18, cap@+0x20, head@+0x24,
     count@+0x28} (RSI=appdata+0x10); ring2 grow inline
     max(2cap,0x20) @2663af-ba -> 8e2260 (head=0).
   - caller homing: 84d380 rcx=lea[R8+0x10] @0x14084d3ad
     (R14=R8=c_application_data*); 83e420 rcx=lea[R8+0x10]
     @0x14083e4a0 (R12=R8, same gate family; R12+0x280 api
     calls @0x14083e4e5-52a). Slots: game vt @0x140b104a0
     slot6 @0x140b104d0 (ev_c0942189...); menu vt
     @0x140b4da60 slot5 @0x140b4da88 (ev_4c920185...).
   - owner construction: 27a4e0 sole caller 89c3d0
     (appdata embedded at app+0x13d8: rbx=app+0x13d0
     @0x14089c3f7, lea rcx,[rbx+8] @0x14089c40d); game
     ctor 899650 sole caller factory 8978c0 case2
     (alloc 0xce7c0 @0x140897907, memset, call @0x14089799a).
   - shrinks quoted fresh: 8d2320 pop-front half-shrink
     EDX=cap>>1 @0x1408d237f-92 (ev_8d66e742...); 8d23b0
     erase-at half-shrink EDX=cap>>1 @0x1408d244a-5c
     (ev_58c76125...); empty-free zeroes arr/cap, head
     kept (@0x1408d2366/6d, @0x1408d2439/43c).
   - siblings HELD (births unquoted): 2e7250 owner
     *(parent+0x660) via 38ba70 tail-jmp @0x14038bc4c
     (rings owner+0x28/+0x40; move gate count2<4
     @0x1402e7279-85); 59bca0 owner serializer RSI+0x30
     @0x1407435ce (rings owner+0x00/+0x18; gate count2<10
     @0x14059bcbf-d9) + 59c080 @owner+0x68 0x24-entry
     event ring (realloc 8e1820 stride36 head=0
     @0x1408e18e5, shrink @0x14059c2b2-c4).
   Caps 0->0x20->0x40 pow2 for appdata+0x10/+0x28 --
   divs @266389/3db/407 + 8d2320/8d23b0 instances
   MASK-UNBLOCKED (instance-scoped; helpers shared).
*/

/* 2026-12-10 13:17 UTC addendum (38ba70 owner walk): c_microprocessor_lua_script_component
   layout as quoted this session (plain C, offsets in comments).
   Component base (self = RCX in slot10 @0x14038ba70):
     +0x000 vftable (derived 0x140ba7598; COL @-8 = 0x140bd7950 -> TD 0x140ccd338)
     +0x020 ring8 A {arr@+0x20, cap@+0x28, head@+0x2c, count@+0x30} (ctor appends @0x14038b7d1-d5)
     +0x038 ring8 B {arr@+0x38, cap@+0x40, head@+0x44, count@+0x48} (ctor appends @0x14038b733-37)
     +0x148 working-copy SOURCE struct (0x21e B; copied per slot10 call to +0x430)
     +0x430 working-copy struct (dest of FUN_1402ebfc0 copy; dedup list @+0x450:
        entries 0x10-stride, count dword @+0x648, present byte @+0x64c)
     +0x650 name str16 (pw_str_reserve "" in ctor)
     +0x660 embedded c_microprocessor_lua_script (ctor FUN_14038bde0; see below)
     +0x9a0 byte (slot10 sets 1 then 0 around the poll)
     +0x9a8 qword (set by slot8 @0x14038b9b0)
     +0x9b0 dword (0 idle / 2 failed-onTick state)
     +0x9b8 str16 (pool-string copy target on onTick fail; len @+0x9c0)
     +0x9c8 dword (0x140174e40() timestamp on first poll)
     +0x9d0 dword (0 in ctor; written by slot8 param_3 store)
   Embedded c_microprocessor_lua_script (base = component+0x660; ctor @0x14038bde0):
     +0x000 vftable (c_lua_script 0x140b7c028 then derived 0x140b7a3b8)
     +0x028 ring1 {arr@+0x28, cap@+0x30, head@+0x34, count@+0x38} born-zero @0x14038be22-29;
        consumed by pop-front 0x1408d2320 in FUN_1402e7250; pusher/grower UNLOCATED (STAY DIV)
     +0x040 ring2 {arr@+0x40, cap@+0x48, head@+0x4c, count@+0x50} born-zero @0x14038be35-3c;
        grown inline max(2cap,0x20) by FUN_1402e7250; erased by 0x1408d23b0 (cap>>1)
        -> ring2 divs MASK-UNBLOCKED (instance-scoped)
     +0x058 dword anchor = FUN_140174e40() at ctor (@0x14038be44), last-move ms in 2e7250
     +0x1xx pool ring {arr@+0x10(self-relative reads), cap@+0x18, head@+0x1c, count@+0x20}
        (38ba70 fail copy index (head % cap) @0x14038bbe3)
     +0x350 dword onTick state (0 idle / 2 failed; set in slot10)
     +0x358 str16 name ("" in ctor; pool-string copy target; len dword @+0x360)
     +0x368 dword = 0 in ctor (@0x14038bf38)
   Vtable of component (base 0x140ba7598, 18 slots; COL 0x140bd7950):
     slot0 0x1400d9ec0 | slot1-3 stub 0x1400cee90 | slot4 0x14038bd70 |
     slot5 0x14038b870 (script save) | slot6-7 stub 0x14008fce0 |
     slot8 0x14038b9b0 (bind/init) | slot9 0x14038ba60 (tail-jmp [emb vt+8]) |
     slot10 0x14038ba70 (refresh+poll, tail-jmp FUN_1402e7250) | slot11 0x1401413b0 |
     slot12 0x14038bc60 ("Edit Script" UI) | slot13 stub | slot14 0x14032b6c0 |
     slot15 0x1400e7530 | slot16 0x14032b6c0 | slot17 stub 0x1400cee90
*/

/* 2026-12-10 13:2x UTC 59bca0-owner addendum (extends pw_b_host_bb_rings_touched;
   discharges the 13:17 priority pick (b) -- the 59bca0/59c080 owner class):
   - owner = *(holder+0x00)+0x188 (world+0x188), an embedded subobject of the
     simulation render holder (holder = c_game_state_simulation+0x38, ctor
     simulation_render_holder_ctor 0x1407418a0 sole caller sim_ctor 0x1407a2a80
     @0x1407a2ac0; serializer rcx=holder @0x140742625, RSI=[holder]+0x188
     @0x1407434ff-502; gate byte [holder+0xa69]==0 skips block @0x1407434f1-f9).
     Holder band +0x188..0x1ff is zeroed by the ctor's long zero run
     (@0x1407418d5..0x140741bd2 qword/dword/word stores); the two rings below
     are born-zero there. Their GROWERS both live in the serializer block
     @0x1407434f1..0x1407435eb (fresh capstone + REA asm ev_b979cd16):
     @0x14074350f count check, @0x140743520 div-pick per elem, 5d2c40 call
     @0x140743537, free+zero @0x140743549-59 (arr freed, arr=0, cap=0, head=0).
     Who FILLS the rings (push) is still unlocated statically -- the only
     quoted writers are the serializer drain/free legs and 59bca0's inline
     max(2cap,0x20) grow @0x14059bd1e; a computed-base pusher is the remaining
     residual (lua httpGet producer family -- dynamic settler).
   - owner+0x00 ring-A (ptr ring): {arr@+0x00, cap@+0x08, head@+0x0c,
     count@+0x10}; drained by serializer loop @0x140743520 (div [RSI+0x20]
     @0x140743527, stride 0x38 events) + freed-zeroed @0x140743543-59.
   - owner+0x30 ring-B (http-reply task ptrs): {arr@+0x18, cap@+0x20,
     head@+0x24, count@+0x28}; anchor dword @owner+0x30 (last-submit ms in
     59bca0). Consumer 59bca0 (see SYMBOLS-B entry). Holder coords: arr@
     holder+0x1a0, cap@+0x1a8, head@+0x1ac, count@+0x1b0.
   - owner+0x68 ring-C (event replay): {arr@+0x00, cap@+0x08, head@+0x0c,
     count@+0x10} stride 0x24. Consumer 59c080 (see SYMBOLS-B entry).
     Holder coords: arr@holder+0x1d0, cap@+0x1d8, head@+0x1dc, count@+0x1e0.
   - world ptr-ring walked by 5d2c40: {arr@+0x00, cap@+0x08, head@+0x0c,
     count@+0x10} on param_2 (world); lua script embed at elem+0x18.
   DISPOSITION: ring-B grow QUOTED inline in 59bca0 (max(2cap,0x20)) ->
   its divs are grower-backed; ring-C shrink quoted (8e1820) but grower
   UNLOCATED -> STAY DIV. Neither ring's born-zero proof is complete
   (holder ctor zero band is quotable per-field by address but the
   pushes that set nonzero caps were not isolated) -- do NOT mask
   either this session. Instance warning stands (helpers shared). */

/* 2026-12-10 13:36 UTC addendum (world+0x188 birth census; discharges 13:22
   priority pick (a) NEGATIVE with owner identity solved; SUPERSEDES the
   holder-band sentence in the 13:2x addendum above -- NOT a coexisting claim):
   CORRECTION: the 13:2x addendum's "Holder band +0x188..0x1ff is zeroed by
   the ctor's long zero run" is WRONG. Fresh FULL decode of 7418a0
   (world188a txt) shows the holder zero run covers holder+0x478..0x7d0;
   holder+0x188..0x1ff is NEVER written by 7418a0 (its only +0x28 call
   0x140794810 zeroes +0x00..0x160 of the +0x28 subobject). Three coord
   systems were conflated: holder-relative zero run @+0x478 ("holder coords"
   below) vs holder+0x188 (unwritten by this ctor) vs world+0x188 (the rings).
   Identity chain (all fresh-decoded this session):
   - app object (r14 at sole-caller site) owns:
       +0x120c0 = WORLD object base (lea r9,[r14+0x120c0] @0x14084ba8f;
         world is an embedded subobject of app, NOT a heap alloc; the
         0x3f00 alloc @0x14084ba69 is the sim object -- do not confuse)
       +0xce150 = sim ptr (stored @0x14084baac) ; +0xce190 = sim ctor ret
       +0xcdcd0/+0xcdcf0/+0xcdca0 = app-level rings (pass-b window; unrelated)
   - sim object = 0x3f00 alloc; sim ctor 0x1407a2a80(this=rcx, a2=rdx=[app+0xce5a0],
     a3=r8=[app+8], a4=r9=[app+0x120c0]) -- sole caller 0x14084b0d0 @0x14084baa4
     (REArcx=alloc439a69... fresh window); stores [sim+8]=a2, [sim+0x10]=a3 @7a2a99-9d,
     then add rcx,0x38; rdx=r9; call 7418a0 @7a2ab9-c0.
   - holder = sim+0x38 (ctor 7418a0): [holder+0x00]=WORLD PTR (=[app+0x120c0]);
     [holder+0x08]=vtbl 0x140b65220 (lea @7418bd) -- serializer r12=holder+8,
     vcall [r12 vt]+0x450 @743597-9a; [holder+0x10]=0 byte; [holder+0x18..0x20]=0;
     subobj @holder+0x28 (794810); flag word @holder+0xa68 (async; +0xa69 gate).
   - world+0x188 OWNER base: ring-A {arr@+0x188,cap@+0x1a8,head@+0x1ac,
     count@+0x1b0} (0x38-stride events; serializer @743520 div [RSI+0x20]
     = world+0x1a8; 741cf0 @742183/ac/1a8/1a0 same coords; arg to 5d2c40 =
     world+0x188 @7421a2); ring-B {arr@+0x1b8,cap@+0x1c0,head@+0x1c4,
     count@+0x1c8} + anchor @world+0x1d0 (59bca0 rcx=owner+0x30); ring-C
     {arr@+0x1f0,cap@+0x1f8,head@+0x1fc,count@+0x200} stride 0x24
     (59c080 rcx=owner+0x68).
   Quoted cap-writers (complete binary-wide, pass b/e/f censuses):
   - ring-B: born-UNQUOTED; grow max(2cap,0x20) in 59bca0 @59bd10-22 ->
     8e2260 (edx==0 leg zeroes cap @8e2341-53; grow leg head=0 @8e2314);
     shrink cap>>1 via 8d2320 @8d237f-92 + 8d23b0(erases); empty-free zeros
     arr/cap head-kept. Push side = 59bca0 move leg itself (pop ring-A ->
     append ring-B). Grower for ring-A = NONE quoted: only serializer/
     741cf0 drain free+zero (@743543-59 / @7421bb-de) + 8d2320 pop.
   - ring-C: born-UNQUOTED; shrink ONLY (8e1820 cap>>1 @59c2b2-c4, incl
     8e1820 edx==0 zero leg @8e1912-24) + empty-free zero arr/cap head-kept
     @59c2a9-ac. NO grower, NO pusher found anywhere (see PROGRESS).
   - world+0x188 band has NO disp32 birth stores: the +0x1a0..0x1b0 band
     is written only by drain free+zero over [holder]+0x188 bases; every
     +0x120c0-imm owner binary-wide has ZERO band accesses (pass c: 2 owners).
   DISPOSITION: all three rings STAY DIV. Mask precondition needs the
   app+0x120c0 world-ctor zero band (app ctor cluster @0x14084b0d0 head --
   next session's target (a)) + ring-A/ring-C pushers. Instance warning
   stands (8d2320/8d23b0/8e2260/8e1820 shared). */

/* 2026-12-10 13:41 UTC addendum (app-world ctor band; discharges 13:36
   priority pick (a) POSITIVE on born-zero for all three rings):
   BIRTH SETTLED: world = c_scene embedded at app+0x120c0; its ctor
   c_scene::c_scene @0x1405e6940 (callers complete [0x1405f4c50,
   0x140899650] @0x14089971a-721; app ctor sole caller [0x1408978c0])
   zeroes all three ring headers INLINE at LEA RDI,[RSI+0x188]
   @0x1405e6b38 (fresh asm ev_3a57e994..., RSI=world RCX):
   - ring-A world+0x188 {arr@+0x188, cap@+0x1a8(world+0x188+0x20 in
     owner coords; verbatim ctor: [RDI]=0 @b47, [RDI+8]=0 @b4a
     (cap+head qword), dword [RDI+0x10]=0 @b4e (count)} -- stride 0x38.
   - ring-B world+0x1b8 {arr@[RBX]=0 @b6a, cap+head @b6d, count @b71}
     with RBX=RDI+0x30 @b5e; anchor dword [RBX+0x30]=174e40() @b89-b8e
     (= world+0x1e8 in world coords -- fresh; do not confuse with
     world+0x1d0 owner-anchor shorthand).
   - ring-C world+0x1f0 {arr@[RAX]=0 @b99, cap+head @b9c, count @ba0}
     with RAX=RDI+0x68 @b91; adjacent [RDI+0x80]=0 @ba4, [RSI+0x210]=0 @bab.
   DISPOSITION: ring-B MASK-UNBLOCKED (born-zero here + inline grow
   max(2cap,0x20) @0x14059bd10-22 fresh + cap>>1 shrinks via
   8d2320/8d23b0 quoted 13:36). Ring-A + ring-C STAY DIV (growers/
   pushers unlocated; binary-wide disp census worker-B/
   world120c0_20261210.txt: disp 0x12248 x18 owners only
   {7425a0 serializer, 59bca0, 59c080}; disp 0x12268/78/88/98/a8/c8 x0).
   777700 (+0x188 reader) priced as save-serializer reader -- NOT a
   pusher (see SYMBOLS-B). Instance warning stands (shared helpers
   8d2320/8d23b0/8e2260/8e1820). */

/* 2026-12-10 13:47 UTC addendum (ring188push census; discharges 13:41
   priority pick (a) NEGATIVE with census arc closed):
   - CORRECTS the 13:36 pass-c/e method note: `hasimm(0x188)` there checked
     imm OPERANDS only; capstone puts lea [reg+disp] disp in mem.disp, so
     lea formations were invisible (808+ disp-0x188 mem sites exist, 794 in
     pass a; 265 taint-fmt fns here). The 13:36 "biased census" caveat was
     understated -- pass c's has120c0 filter had the same blind spot for
     lea [reg+0x120c0] (those DID appear via disp32 byte census, so the
     world-coord owners list in world120c0 txt stands; only the
     owner-coord lea census was blind).
   - Ring-A (world+0x188 {arr@+0x1a0,cap@+0x1a8,head@+0x1ac,cnt@+0x1b0}):
     pusher/grower STATICALLY UNLOCATED after lea-fix census (ring188push
     txt): 0 grower calls with fmt rcx target ring-A; 0 fmt stores to
     ring-A fields outside c_scene ctor birth (@0x1405e6b47-56) + serializer
     drain; arg-band intersect = 19 off-world owners (component ctors /
     evictions / zero-bands). STAY DIV (born-zero @5e6940 stands;
     precondition = grower identification only -- dynamic settler).
   - Ring-C (world+0x1f0 {arr@+0x1f0,cap@+0x1f8,head@+0x1fc,cnt@+0x200}):
     only fmt-grower hit is 3116b0 hp-table append @0x1403118f2 (RBX=
     [R15+0x1f0], R15=hp table arg r9) -- chain 3116b0 <- 5842b0 (R12=RDX
     home @0x1405842e2) <- 57da40 (rdx=[rbp+0x2e0] set once @0x14057db00)
     <- 741cf0 (r9=R13 home @0x140741d11; holder RSI=RCX @d1a; world load
     R14=[RSI] @0x140741ea3). Worldptr set confined to [holder]=worldptr
     @7418a0 (13:36) => cannot prove R12==sim+0x38; 3116b0 is a homonymous
     hp-table ring (stride differs), NOT ring-C. STAY DIV stands.
   - 88ba90 stack-ring hits ([rbp+0x1b8]/[rbp+0x188] @0x14088e1f1/@571)
     are frame-local rings (zero-init inline ev_c87ee986) -- recorded so
     they are never mistaken for world-band growers. Instance warning
     stands (shared helpers 8e2260/8f4750/8b8fa0/8e1820). */

/* 2026-12-10 13:53 UTC addendum (741cf0 R9-provenance; discharges 13:47
   priority pick (a) POSITIVE-with-correction; SUPERSEDES the 13:47
   "R9==holder UNRESOLVED" sentence above where they conflict):
   - 741cf0 param_4 (R9->R13) = 7a2e40 stale slot1 arg home [rbp+0x2ed8]
     (SOLE body writer @0x1407ac436 AFTER the call site @0x1407a3004;
     [rbp+0x2ef0] arg5 home has ZERO writers in body) -- NOT the holder
     (rcx=lea[sim+0x38] is holder; r9 is a spill home). param_4 object
     fields: [r13+0x220] gate int, [r13+0x228] counter, [r13+0x4ec0]
     qword, [r13+0x1dc/0x1e0/0x1e4] ints, [r13+0x22e/0x233] flag bytes
     {r13=param_4}: a LARGE object, not sim+0x38 (0xca4 B) nor world.
   - 3116b0 ring POSITIVELY RE-HOMED: arg4 chain 741cf0 stack-arg7
     (world+0x6378) -> 57da40 [rbp+0x2e0] (sole store @0x14057db00) ->
     5842b0 RDX -> R12 (sole home @0x1405842e2) -> r9 @0x14058448e ->
     3116b0 R15 (sole home @0x1403116d6); append target lea[r15+0x1f0]
     @0x1403118ce = WORLD+0x6568 tile-heightpoint ring. NOT ring-C
     (world+0x1f0). 5842b0 arg4 (57da40 [rbp+0x10] scratch, 16x rewritten)
     never reaches 3116b0. RING-C STAY DIV stands (grower static-
     unreachable; dynamic settler = hw watchpoint [world+0x200]).
   - NEW bounded question (no disposition change): world+0x6568 hp-ring
     birth (c_scene ctor @5e6940 band) -- birth census closes the 3116b0
     append-div mask precondition; next-session priority pick (a).
   Instance warning stands (shared helpers 8e2260/8d2320/8d23b0). */

/* 2026-12-10 13:53 UTC (hp6568 birth census) addendum -- discharges the
   13:53 "NEW bounded question: world+0x6568 hp-ring birth" NEGATIVE:
   - c_scene ctor 0x1405e6940 (fresh REA asm ev_3a57e994... 686 lines +
     capstone hp6568 txt 685 insns): mem-disp {0x6568,0x6570,0x6574,
     0x6578} = 0, add-reg imm = 0. Band: 0x6360 triple-zero @6fc6,
     0x6378 -> CALL 0x140545b10 (tile subobject ctor, its +0x78 ring =
     world+0x63f0), 0x6478 inline tree (ring @world+0x64a0), 0x64d0 ->
     CALL 0x1401a2850, 0x66c0 -- NO formation/store at world+0x6568.
   - 0x140545b10 callees complete = [0x1405e6940, 0x140899440]; body
     220 B writes only rcx+0x0..0xa8 -- zero +0x1f0/+0x208/+0x6568 forms.
   - Binary-wide: raw imm32 0x6568 = 0, 0x6574 = 0, 0x6570 = 3x stack
     (rsp+0x6570 @0x14000978e/@0x14000a0ef + 1 misaligned), 0x6578 = 1
     (5ef420 lea [rdi+0x6578] @0x1405ef863, RDI=RCX entry-homed object,
     READ pass -- homonym priced-negative, not world).
   - 26,482-owner taint sweep (hp6568c): 1 owner with hits (5ef420);
     ZERO [world+0x6378+0x1f0/+0x208] stores outside 3116b0's own append.
   DISPOSITION: world+0x6568 hp-ring STAYS DIV (append @0x14031190c
   grow max(2cap,0x20) @0x1403118e1-f2 fresh-quoted, birth unquoted).
   Instance warning stands (shared helpers 8e2260/8d2320). */

/* 2026-12-10 14:05 UTC addendum (dispatch790850 cost census; discharges the
   hp6568 priority pick (b) via (a) -- the 790850 depth-1 fresh surface):
   - Body 0x140790850..0x14079445e (15375 B/392; capstone 3197 insns +
     REA asm ev_ed9ed7e8...). Head: R15=RCX holder @0x1407908c5,
     R12=[rbp+0x380] event @8e0, switch call [rax+8] @8fe, JT RVA
     0x794460 @915 (67 entries, 66 distinct; types 6+0x24 -> default
     0x140794405). Rate = per popped ce6b8 event (callers 86a4c0/86cfa0
     drain loops), zero idle.
   - Holder field writes (fresh heads): byte [r15+0x49c] type1,
     [r15+0x49f] type2, [r15+0x7d8] type4, [r15+0x7d9] type0x1a,
     [r15+0xa68] toggle type0x39, [r15+0xa58..] type0x1b camera copy
     (2e6e70 into holder+0x7e0 @793422). World deref r15=[holder]
     base for +0x64b8/+0xbb9f8/+0xbaeb8/+0x17c8 legs.
   - Ring carriers touched (all divs STAY DIV -- births unquoted):
     world+0x64b8 {arr@+0x64b8, cap@+0x64c0, head@+0x64c4} stride 0x270
     (divs @92e7c/@93033/@93dd2/@940a6); +0x6398 ring (div @90f66);
     +0x4cb0 ring (divs @91125/@93a1c/@93b5c); temp rings at
     +0xe0/+0xf8 ([r12] type0x2f), +0x30 ([rdi] type0x3b), +0x1c0
     ([rsi] type0x19), nested +0x408/+0x410 ([rsi] types 0x23/0x3f).
   DISPOSITION: all 19 intdivs STAY DIV (blocklist); no mask minted.
   Instance warning stands (shared helpers 95ca68/9b6ac0/17ca10). */

/* 2026-12-10 14:05 UTC addendum (slot107 tick census; discharges the
   dispatch790850 priority pick (b) RTTI sweep -- fresh in-lane surface found):
   - Fish-finder slot107 @0x14045a690 (1748B/25): fields self+0x1a8 enable,
     self+0x170 counter, self+0x184 gain, self+0x148 timer subobj (2f11b0),
     self+0x26c state, self+0x268 grid cap (DIV carrier @0x14045aaaa --
     STAY DIV, birth unquoted), output band self+0x1c8..0x248 (flags/angle/
     len/depth at +0x1c8/1cc/1d0/1d4). vt 0x140b5ea48.
   - Pump slot107 @0x1403ff670 (1000B/26): enable [+0x160->+0x260], rate
     fields [+0x200 counter, +0x214 gain, +0x25c scale], emit subobj
     [+0x280] (290e40/28ff10), timer [+0x1d8], state [+0x2f0], pos
     [+0x2f8..+0x308], tail [+0x238]=[+0x19c]*60. vt 0x140b67860.
   - Heater slot107 @0x1403f01f0 (961B/37): counter [+0x1b8]/period
     [+0x1bc] (strength-reduced /5, NOT a ring), level [+0x1c0], holder
     shared_ptr [+0x1c8] (310180/8eaef0 attach, 95c65c release), timer
     [+0x170], smoothing [+0x1d8/d0]. vt 0x140b88db8.
   - Gyro slot107 @0x1403b4410 (1689B/41): counter [+0x340]/period
     [+0x344], timer [+0x2c8], inputs [+0x160/180/1a0/1c0], clamped copy
     [+0x31c..328], outputs [+0x200/238/270/2a8], prev [+0x32c/330/334].
     vt 0x140b9d330.
   - Scope slot107 @0x14045e340 (18B): [self+0x3e0] = ([self+0x410]!=0).
     vt 0x140b78c88. Fire slot107 = stub 0x14008fce0 (vt 0x140b64b00).
   DISPOSITION: fish DIVs STAY DIV (3 new blocklist sites); pump/heater/
   gyro/scope BOUNDED O(1), no fix. Instance warning stands. */

/* 2026-12-10 14:10 UTC addendum (slot107 parachute+monitor combined
   small pass; discharges priority pick (a) -- component-tick class CLOSED):
   - Parachute slot107 @0x140346170 (1724B/31): pose ints [+0x18/1c/20],
     dist vec vs [+0x98/a0/9c], latch [+0x16d], seen-bit [+0x16c],
     anchor [+0x188/190/198], vel [+0x174..], counter [+0x180] (to 30),
     gain [+0x170] (+/-0.025 clamp [0,1]), spring scale [+0x168],
     enable byte [+0x160], gated mode [self+8]<=1 (CMOVBE @0x140346219).
     vt 0x140b98950. intdiv=0 fdiv=9 calls=5 alloc=0 backedges=0.
     Heavy-only terminal 1a7980 @0x140346759 (cef64f gate).
   - Monitor slot107 @0x1403682d0 (1009B/27): flag [+0x4b0->+0x4f0],
     owner ptr [+0x58] (+0xb8 int), timer subobj [+0x160] (2f11b0),
     sync band [+0x3f8 flags / +0x3fc..410 floats], source ints
     [+0x148/14c/154/158], gate bytes [+0x150/15c], holder [+0x3f0],
     pose ints [+0x18/1c/20], height int [+0x188], gain [+0x19c],
     presence subobj [+0x510] (290e40/28ff10), mode dword [+0x580],
     ring ptr [+0x578], ring payload [+0x588/590/598], sq-scale [+0x5a0].
     vt 0x140b7e240. intdiv=0 fdiv=1 calls=5 alloc=0 backedges=0.
     8cb640 ring push gated ([owner+0x390] && [+0x578] && [+0x580]).
   DISPOSITION: both BOUNDED O(1); NO fix. Sonar @0x1403c1e80 remains
   CONFLICTS:1107 D-vs-I held (not priced). Component-tick class CLOSED. */

/* 2026-12-10 14:12 UTC addendum (sim subpass depth-1 helpers priced;
   fresh seed inside render_simulation_subpass @0x1406aa040):
   - render_subpass_tile_height_draw @0x1406ae440 (1225B/23): ctx+0x3d0
     material for draw leg; camera floats +0x248/250 (facing), pos doubles
     +0x68/78; gate *(ctx+0x4f8) selects clamp vs scale path in b0740.
     intdiv=0 fdiv=2 calls=15 alloc=0 backedges=6 (16-dword copies).
   - render_subpass_matrix_place @0x1406b0740 (965B/26): mat16 floats
     [6]/[7] = offset pair, [0..5] = basis; camera +0x248/250 facing,
     +0x278/27c/280/284 clamp box, doubles +0x68/78 pos, +0x284 corner.
     intdiv=0 fdiv=4 calls=9 alloc=0 backedges=4.
   - render_subpass_matrix_place_inverse @0x1406b0b10 (566B/15): quat-mat
     inverse via 0x1401779c0 (E float_mat4x4_inverse, 1/det @177d2e, no
     singular guard); camera pos subtracted from mat[12/14].
     intdiv=0 fdiv=2 calls=7 alloc=0 backedges=4.
   - mesh_draw_attrib_uniforms @0x140692300 (400B/1): material uniform
     locs [[+0x30]+8] matrix, [[+0x40]+8]/[[+0x48]+8]/[[+0x50]+8]/
     [[+0x58]+8] floats, [[+0x60]+8] float2 (arg9 lo/hi); geometry
     buffers [+0x60]=ARRAY 8892 / [+100]=ELEMENT 8893 / count [+0x5c];
     texture [+0x28] on texobj. intdiv=0 fdiv=0 calls=16 backedges=0.
     Sibling of mesh_draw_color_texture_attrib3 @0x1401bba60 (H:260
     concurred) -- distinct body, do NOT merge.
   DISPOSITION: all four BOUNDED O(1) per call (matrix compose + 1 draw
   for 692300/ae440 legs); NO fix. Subpass caller rates dynamic-sized. */

/* 2026-12-10 14:18 UTC addendum (slot107 remaining sweep priced;
   machine RTTI sweep vt+0x358 over all 69 component classes -- the
   "exhausted" class claim CORRECTED: 11 bodies were uninventoried as
   function entries in every SYMBOLS A-K file):
   - connector slot107 @0x1403d6790 (978B/45): defmode [def+0xe7c]
     7/8/5, linked [+0x950] subobj (drives +0xb3c/+0x228/+0x280/+0x358),
     lamp gate [def+0x2b8]&0x100000, timer [+0x97c], decay counter
     [+0x930]/gain [+0x944], ce64f-gated pin leg (@+0x58+0xe7c==5 ->
     1a8670 x2). heavy-only pin apply, same discard family as
     parachute. intdiv=0 fdiv=1 calls=6 backedges=0. vt 0x140b5bd98.
   - door slot107 @0x1403da2e0 (1075B/42): pos ints [+0x18/1c/20],
     door state [+0x1e8], decay [+0x1c8]/gain [+0x1dc], pose point
     [+0x268..278], presence [+0x1f0] (290e40/28ff10 when mid-band
     (0.1,0.9) of def-normalized [+0x120] vs [def+0xdfc/e00]*0.25),
     mode [+0x260/264]. intdiv=0 fdiv=4 calls=9 backedges=2
     (bounded count loops @3a366/@3a36f tails). vt 0x140b6c110.
   - door_dock slot107 @0x1403dc970 (1441B): same door skeleton,
     lamp [+0x570]=[+0x328], normalized angle = [+0x120]/1.5707964
     (@dcb6a), 1a8cc0 angvel 100.0 vs door 1a8670 10000.0. intdiv=0
     fdiv=4 calls=9 backedges=0. vt 0x140b05688.
   - door_manual slot107 @0x1403df1d0 (822B): pose [+0x300..310],
     1a8cc0 fixed 100.0 (0x42c80000), no 296940 decay leg, presence
     fixed (1.0,1.0) amps. tJMP tail -> 28ff10 @df501 counted as
     backedge (tail-call, not a loop). intdiv=0 fdiv=1 calls=3.
     vt 0x140b19450.
   - door_manual_sliding slot107 @0x1403dfbe0 (785B): door skeleton
     via 1a8670 10000.0, sliding norm via def+0xdfc/e00. intdiv=0
     fdiv=1 calls=5 backedges=0. vt 0x140b19cb8.
   - flag slot107 @0x14045e990 (2077B/432ins): double-mat point
     (17a9a0/17a260), fixed do-while x3 vec-init (@eb60/eb70 tails =
     3-iter vec3 zero), 11 divss (8 in one normalize @efa1-0a0 + 2
     @ecd5/ee17 + mid-tail @f107 loop to @eed0 -- bounded matrix
     normalize, NOT ring slot). intdiv=0 divany=11 calls=8
     alloc=0 backedges=3. vt 0x140afeae8.
   - friction_block slot107 @0x1403b26e0 (3115B/43): grid walk
     arr=[rbp-0x40] cap R12D=[rbp-0x38] @2a22, count R11D=[rbp-0x30]
     @2a35, entries 0x18 stride (lea [r8+r8*2]+add -> *6 qwords),
     DIV R12D @2a55/@2b14 -- ring-slot class, STAY DIV (birth/
     grower unquoted; cap from 1a41b0 query @2a1d). 1 free (9b6ac0),
     ce64f-gated 1a7b20/1a7980 terminal pair (same heavy discard
     family) + 308c50/8eb510/8ce2d0/3050c0 node legs. intdiv=2
     fdiv(double)=3 calls=15 backedges=3. vt 0x140b734e0.
   - rudder slot107 @0x1403e2380 (5407B): input [+0x220] sign
     [+0x170], PD smooth [+0x270] via 2f11b0 rate 0.0999, output
     clamped to def [+0xe68..e6c] -> [+0x274], random basis
     (9d8b80/9dac20) + pose point, 1a7980 x6 terminal fan (heavy
     terminals, NO cef64f gate quoted in head -- recorded as
     fan shape, gate question dynamic). intdiv=0 fdiv=5 calls=19
     alloc=0 backedges=1 (3-iter vec zero). vt 0x140b51b58.
   - rx slot107 @0x140436770 (1900B): out [+0x908]=0 head, timer
     [+0x158] (2f11b0), decay [+0x180]/gain [+0x194] -> [+0x9e0],
     pose doubles [+0x910..920] AND [+0x9b0..9c0] (dual store),
     trig pack 9d97d8/9d8600/9da6b0. intdiv=0 fdiv=2 calls=18
     backedges=0 loop-free. vt 0x140b6f4f0.
   - stabilizer slot107 @0x1403b51b0 (140B): timer [+0x168] (2f11b0
     gate 0.01), dual-flag gate [DAT_cfe3ac && DAT_cfe3ad] (NOT
     cef64f -- distinct global pair, recorded), mode [self+8]==0,
     mat3 17a9a0 + terminal fan. intdiv=0 calls=4 backedges=0.
     vt 0x140b83450.
   - winch slot107 @0x1403e60d0 (182B): if [+0x148]!=0:
     2efde0(pump-emit-shaped) -- one call, zero locals beyond
     stack packet [rbp-0x88..-0x18] zero-init. intdiv=0 calls=2
     backedges=0. vt 0x140ba1920.
   DISPOSITION: connector/door x4/flag/rudder/rx/stabilizer/winch
   BOUNDED O(1) per tick, NO fix; friction_block 2 intdivs STAY DIV
   blocklist (1a41b0-query cap, birth unquoted). Nuclear @0x140420410
   + weapon @0x140429b60 slot107s already SYMBOLS-held (unknown4 /
   weapon_publish cluster) -- B takes no position; 8 sweep hits
   size=None = inherited-or-nonentry slots (base/basic/block/
   basic_dynamic/door_custom/handle/sign -- never claimed as bodies).
   Component-tick class now CLOSED for real (all 69 vt+0x358 slots
   machine-classified). Instance warning stands. */

/* pw_b_slot107_indicator_rope (2026-12-10 14:21 addendum): the two
   rtti107sweep4 residues the 14:18 pass silently absorbed into its
   "8 size=None" sentence. Both are full .pdata slot107 bodies,
   inventoried nowhere as function entries before this session.
   - indicator slot107 @0x1403e8720 (REA-body 2848B/68; .pdata 284B
     head-frag only; vt 0x140b50450+0x358): mode-dispatched tick.
     mode [self+8]==0 copy [+0x170]->[+0x148]; mode==1 blink counter
     [+0x36c] vs [+0x370] -> latch [+0x1b0]->[+0x150]; defmode
     [[self+0x58]+0xe78] 0..7,9,10,11 fraction leg (2f11b0);
     mode10 slot fetch 8cc7b0 + 9d97d8 floorf([+0x170]+0.5);
     modes7/8 + mode11 ([+0x368]+/-0.0035): 296940-decay presence
     290e40([+0x250]); mode6: 9b379c() % ([[self+0x2b8]+0x30]-1)
     idiv @0x1403e8ed9 (guarded >1; 16-bit dec bx -- STAY DIV
     blocklist; divisor is a linked count, NOT a ring cap) ->
     290020 mode-6 fan-out (3056B/203, depth-2 leaf queued);
     tail 8cb640 push gated [ctx+0x390]==0&&[+0x2b8]!=0&&[+0x2c0]!=0.
     intdiv=1 fdiv=3 calls=15 backedges=2.
   - rope_hook slot107 @0x1403b8850 (1423B/52; vt 0x140b6afe0+0x358):
     double-mat point -> [+0x1290..12a0]; symmetric link legs via
     [self+0xa98]/[self+0xaa0] into [+0x1d8]/[+0x220] (mode<5 set,
     >=5 clear; +0x1f0/+0x1a8 shapes); [+0x3a8]&&defmode==0 ->
     [+0x1288]=1; defmode==7 wind sample 2bdfd0 -> [+0x12ac];
     defmode==10 [+0x12b0]=[+0x3a8]; length frac over
     [+0xcb0/cb4/cb8] divss clamped; 296940 decay; point recomputed
     fresh; presence 290e40([+0xab0]) gated [+0xb20] in {0,3};
     tail-JMP 28ff10 @0x1403b8dda. intdiv=0 fdiv=2 calls=4.
   DISPOSITION: both BOUNDED O(1) per tick, NO fix; indicator
   mode-6 idiv STAY DIV. Component-tick class now closed for real
   REALLY (69/69 slots incl. this correction; 10 stub + 8 None +
   11@14:18 + 2 here + prior bodies + nuclear/weapon held).
   Instance warning stands. */

/* 2026-12-10 14:31 UTC (worker B): positional-sound play leaf + channel-create touched fields.
   No new pw_b_ struct; field notes only. Evidence: REA infos ev_24cf0160...(290020) +
   slot107_fanout{,2,3,4}_20261210.txt (capstone, worker-B/). Audio lane: D owns this family
   (SYMBOLS-D:149/504/784/792/1017, CONFLICTS:805 D-vs-I); B records the vehicle-lane boundary
   (indicator mode-6 caller) and the ring-cap shape only.
   Library entry (0x60 stride, from [lib+0x20] array): {str16 @+0x00 (len@+0x08), str16 @+0x18
   (len@+0x20), str16 @+0x30 (len@+0x38), pos/dbl @+0x48 (gain factor), float @+0x4c (ratio denom),
   dword @+0x54 (channel [rax+0x54] min-scan input in create legs)} -- offsets are entry-relative
   from the div slot base (r13 = array + rem*0x60).
   Channel (0x70 alloc in 28b2e0): {pos doubles @+0x18/+0x20/+0x28, dist_min @+0x30, dist_max @+0x34,
   gain @+0x38 (clamp01), pitch-count int @+0x3c =(int)([[entry+0x10]]+8 * pitch), field40 @+0x40,
   flag44 byte @+0x44, freq int @+0x4c =[[entry+0x10]]+4, byte @+0x50=0, dword @+0x54=0,
   flag58 byte @+0x58, mgr backptr @+0x60, holder slot @+0x68 (8ec420 key)}.
   Positional mgr ring (28b2e0 tail): {array@[rbp+0x10], cap@[rbp+0x18], head@[rbp+0x1c],
   count@[rbp+0x20]} 0x10 entries {holder-ctrl @+0x00, mgr @+0x08}; grow max(2cap,0x20) via
   ring10_realloc_capacity @0x1408e14a0, slot div r8d @0x14028b559.
   Emitter (param_1 of 290020): {+0x60 mgr ptr (create arg1), +0x68 library base ptr,
   +0x70 mode dword (0/1/2/3), +0x74 mid-mode dword, +0x78/80/88 pos doubles,
   +0x90 gain float, +0x94 pitch/level float, +0x98/+0xc8 blend objs (8d27c0 tick),
   +0xa8/+0xd8 blend targets, +0xac/+0xdc blend params, +0xb0/+0xe0 zeroed-on-snap,
   +0xf8 crossfade frac (28ff10 wheel)}.
   Blend obj (8d27c0): {+0x08/+0x0c stored ints, +0x10 target, +0x14 rate, +0x18 cur,
   +0x1c max, +0x20 delta, +0x24 err}.
   Head-div shape (290020 @09b): slot=((head@[lib+0x2c]+idx)%cap@[lib+0x28])*0x60 --
   THE ONLY int div in 290020; divisor zero guarded only by count [lib+0x30]>idx (cap>=count
   invariant unquoted; library builder unlocated). STAY DIV (see PROGRESS-B 14:31). */

/* 2026-12-10 14:33 UTC addendum (presence-query mode4 verification): emitter/dst object 290e40
   {+0x00 holder slot (assign target), +0x08 ctrl word ([rax+8] back-store @f5e),
   +0x60 mgr ptr (28b2e0 arg1), +0x68 library/container ptr (gate + probe base),
   +0x70 mode dword (=1 here; 290c10 legs use 3/1), +0x74 kind dword (=4 here),
   +0x78/80/88 pos doubles (src[0..2] copy), +0x90 scaleA float (xmm2 saved),
   +0x94 scaleB float (xmm3 saved)}.
   Library container (r10=[dst+0x68]): {+0x10 f0, +0x14 f1, +0x18 f2, +0x1c flag byte,
   +0x20 buckets array, +0x28 cap divisor, +0x2c head (idx addend), +0x30 count (290020 only)}.
   Bucket entry (0x60 stride from array+rem*0x60): {+0x00/+0x08/+0x10 elem64 ptr chain
   (guards @ecf/edb/ee4), +0x48 gain factor float}.
   STAY-DIV note: 290e40 div @0x140290eb8 guards on [dst+0x68]!=0 ONLY (no count/cap test);
   cap==0 faults iff the library builder ever leaves cap 0 with a container present.
   See PROGRESS-B 2026-12-10 14:33 entry. */

/* worker-B addendum (2026-12-10 14:33 presence sibling verification / audio blend + cef-pair lifecycle):
 * 2911f0 blend obj touched fields: +0x00 holder A, +0x08 holder B, +0x10 holder C,
 * +0x18..0x20 copy (param3 triple), +0x78/80/88 pos, +0x90/+0x94 dist bounds,
 * +0x98/+0x9c smoothed fields, +0xc4 param9, +0xd8 state. 28fd10 emitter pairs:
 * holders (+0x00,+0x08),(+0x20,+0x28),(+0x40,+0x48),(+0x10,+0x18),(+0x30,+0x38),(+0x50,+0x58), tail +0x70.
 * 23ff80 scene object: +0x150 gate, +0x188 ring base (+0xd8 sub-ring), +0x190/+0x1a8/+0x1c0/+0x1d8 clears,
 * +0x1b0/+0x1b4 ring headers, +0x1cc zero form, +0x138/+0x140 refcounted payloads. დაბ
 */
struct pw_b_blend_state_2911f0_touched {
    void *holder00;        /* +0x00 */
    void *holder08;        /* +0x08 */
    void *holder10;        /* +0x10 */
    void *pos18_28[3];     /* +0x18..0x30 copy from param_3 */
    float gate70;          /* +0x70 */
    float pos78;           /* +0x78 */
    float pos80;           /* +0x80 */
    float pos88;           /* +0x88 */
    float dist90;          /* +0x90 dist_min */
    float dist94;          /* +0x94 dist_max */
    float sm98;            /* +0x98 smoothed */
    float sm9c;            /* +0x9c smoothed */
    uint32_t param_c4;     /* +0xc4 stack param9 */
    uint32_t state_d8;     /* +0xd8 state 0..3 */
};
struct pw_b_audio_emitter_pairs_touched {
    void *hold00, *own08;    /* pair A */
    void *hold20, *own28;    /* pair B */
    void *hold40, *own48;    /* pair C */
    void *hold10, *own18;    /* pair D (out-of-order in body) */
    void *hold30, *own38;    /* pair E */
    void *hold50, *own58;    /* pair F */
    uint32_t tail70;         /* +0x70 zeroed at body tail */
};
struct pw_b_scene_render_clear23ff80_touched {
    void *gate150;           /* +0x150 byte gate */
    void *ring188;           /* +0x188 ptr (sub-ring at +0xd8) */
    void *ring190, *ring1a8, *ring1c0, *ring1d8; /* clear targets */
    uint32_t ring1b0_count;  /* +0x1b0 count dword */
    uint32_t zero1b4;        /* +0x1b4 */
    uint32_t zero1cc;        /* +0x1cc */
    void *payload138;        /* +0x138 refcounted, freed 0x188 */
    void *payload140;        /* +0x140 refcounted, freed 0x358 */
    uint8_t heavy_cef64f;    /* global DAT_140cef64f (checked @ffab) */
    uint8_t heavy_cef64e;    /* global DAT_140cef64e (cleared @019a) */
};

/* 2026-12-10 cef64e/cef64f writer census CLOSED (B-side decode of the 14:42-flagged
   6th cef64e writer + 240640/240a70 gloss correction). Globals:
     DAT_140cef64e (byte) -- 6 writers, ALL quoted:
       @0x14024019a MOV [cef64e],0        (23ff80 tail clear, imm)
       @0x14083a849 MOV [cef64e],BL       (fn 0x14083a7b0)
       @0x14083f22c MOV [cef64e],1        (fn 0x14083e420, imm)
       @0x14084657c MOV [cef64e],R12B     (fn 0x140846300)
       @0x14084cb47 MOV [cef64e],BPL      (SRF 0x14084c850, gated [app+0xce390]!=0)
       @0x14088f9e6 MOV [cef64e],0        (giant FUN_14088ba90 window, imm) -- THIS SESSION
     DAT_140cef64f (byte) -- writers quoted:
       @0x1402401a1 MOV [cef64f],0        (23ff80 tail, UNIQUE imm-zero for cef64f)
       @0x14084cb40 MOV [cef64f],1        (SRF, gated same +0xce390 byte)
       @0x14088f9df MOV [cef64f],DIL      (giant, register-sourced; DIL live-across-calls hazard
                                          recorded verbatim -- value dynamic-only)
       + app-band reg-stores @83a843/83f226/84428e/84434b (14:42 census, not re-derived)
   Non-writers (full-body scans this session): 0x140240640 (sole ref CMP [cef64f],BL @24066c),
   0x140240a70 (zero cef stores; ring walk [RSI+0x190] DIV [RSI+0x198] @240ab1).
   Refresh helper 0x14023ed20 (206 B/7): callers [846300, 84c850, 88ba90]; head calls
   18d8e0 + 8dae10 on [RSI+0x138]. Distinct from 0x14023edf0 (337 B/1, Steam-ctx lookup). */

/* 2026-12-10 296940 settlement (discharges the 14:42 giant-DIL dynamic settler).
   singleton object at DAT_140d06810 (lazy thread-safe init via MSVC _Init_thread_*
   guards at 0x140d0102c; accessor 0x140296940 returns &DAT_140d06810).
   Giant cef-pair store @0x14088f9df MOV [cef64f],DIL has TWO entries:
     main block @0x14088f959 and duplicate @0x14088fc7f (jmp @0x14088fce1),
   both MOV EDI,1 exactly once before the shared store; intervening callees
   17ca10 (PUSH/POP RDI), 9a1120 (no EDI), 296940 fast path (no EDI) and its
   first-call init subtree 2963c0 (PUSH/POP RDI in 296ba0/2969a0) all preserve
   EDI -- so DIL==1 at the store on both paths, static proof, no dynamic needed. */

/* 2026-12-10 rudder slot107 cef64f-gate settlement (discharge of the 14:18
   finding-3 residual "whether all six 1a7980 sites are cef64f-gated").
   Body 0x1403e2380 (5407 B, vt 0x140b51b58 slot107 @0x140b51eb0):
     entry MOV R15,R9 @0x1403e23f4 (bytes 4d8bf9) -- R15B is param_4(a4) low byte,
     NOT a zero constant; the three CMPs compare [cef64f] against it:
       A: CMP @0x1403e2b57 (44 38 3d f1ca9000) -> JZ @0x1403e2bb2 ->0x1403e2cdb
          (+ JNZ @0x1403e2bbf [self+0x178]!=0 -> same) guards CALL 1a7980
          @0x1403e2c29 (def+0x2cdc==2 arm) and @0x1403e2cd6 (else arm, via
          JMP @0x1403e2c9d / fallthrough @0x1403e2c9f)
       B: CMP @0x1403e3133 (44 38 3d 15c59000) -> JZ @0x1403e319e ->0x1403e3350
          (+ JNZ @0x1403e31ab) guards sequential CALLs @0x1403e324c/@0x1403e32dc/
          @0x1403e3340 (three terrain-dir appends, then JMP @0x1403e3345)
       C: CMP @0x1403e376d (44 38 3d dbb9000) -> JZ @0x1403e37e4 ->0x1403e3840
          (+ JNZ @0x1403e37ed) guards CALL @0x1403e383b
   Light mode (cef64f==0, R15B left byte compared equal->JZ taken) skips ALL SIX.
   Pseudocode confirms (bVar11 = DAT_140cef64f != 0; if (bVar11 && [self+0x178]==0)
   around every FUN_1401a7980 call). 1a7980 = terrain_dir_node_append_30h
   (G SYMBOLS-G:2203): light-mode rudder ticks emit zero nodes (no alloc).
   Sibling negative: the serializer http pump 0x14059bca0 contains ZERO
   cef64e/cef64f references (fresh full-assembly scan); its entry gate is the
   holder+0xa69 async word (@0x1407434f1), so ring traffic is flag-independent. */

/* 2026-12-10 14:55 UTC addendum (world+0x188 birth B-side RE-VERIFICATION;
   discharges the 14:51 "owner BIRTH remains the one open leg" residue at the
   instruction level; SUPERSEDES the SYMBOLS-B:1432 sentence "owner BIRTH
   (world+0x188 band) remains the one open leg" -- the band IS born in
   c_scene::c_scene, quoted fresh twice independently (REA asm + capstone)):
   Identity chain re-verified fresh this session (REA info readbacks:
   c_scene @0x1405e6940 ev_84fc017c..., simulation_render_holder_ctor
   @0x1407418a0 ev_f1f16ad0..., sim ctor @0x1407a2a80 ev_a51d7a6c...,
   factory @0x14084b0d0 ev_829c8138... FUN_ 6006 B):
   - c_scene::c_scene @0x1405e6940 (3321 B/9; callers complete this session
     ev_e12900f9... = [0x1405f4c50, 0x140899650]): RSI=RCX=this (world)
     @0x1405e6959, single `xor r14d,r14d @0x1405e6978` zero source.
     Pre-band zeros @[RSI+0x140..0x180] qword/dword pairs @af9-b31, then
     `lea rdi,[rsi+0x188] @0x1405e6b38` (world+0x188 owner base):
       ring-A {arr@[RDI]=0 @b47, cap@+8=0 @b4a, count dword@+0x10=0 @b4e,
         extra qword @+0x18=0 @b52 / @+0x20=0 @b56 / dword @+0x28=0 @b5a}
       (world coords: arr@+0x188 cap@+0x190 head@+0x194 count@+0x198
        -- CORRECTION to the 13:41 addendum's world-coord labels
        {cap@+0x1a8,head@+0x1ac,count@+0x1b0}: those are OWNER coords
        (owner=world+0x188) mixed into world coords; the serializer
        actually divides by [RSI+0x20] = world+0x1a8 -- see below)
       ring-B: rbx=rdi+0x30 @b5e (world+0x1b8); {[RBX]=0 @b6a,
         cap@+8=0 @b6d, count@+0x10=0 @b71} then anchor block
         rax=rbx+0x18 (world+0x1d0) {[RAX]=0 @b7e,[RAX+8]=0 @b81,
         [RAX+0x10]=0 @b85}, `call time @b89; [RBX+0x30]=eax @b8e`
         (world+0x1e8 anchor stamp)
       ring-C: rax=rdi+0x68 @b91 (world+0x1f0); {[RAX]=0 @b99,
         cap@+8=0 @b9c, count@+0x10=0 @ba0}; adjacent [RDI+0x80]=0
         @ba4 (world+0x208), [RSI+0x210]=0 @bab.
     REA asm ev_70f6c296... (686 lines) + anchored capstone
     (worker-B/world188birth_20261210.{py,txt} + world188birth2) agree
     instruction-for-instruction on every store above.
   - Holder link (unchanged, re-verified): sim ctor ADD RCX,0x38; MOV RDX,R9;
     CALL holder_ctor @0x1407a2ac0; holder_ctor [rcx]=rdx @0x1407418af
     (holder+0x00 = *world = app+0x120c0, prior sessions).
   - Serializer owner formation FRESH (REA asm ev_c25ec3f1... 6158 lines):
     `CMP byte [R15+0xa69],0 @0x1407434f1 / JZ done @34f9` (R15=holder),
     `MOV RSI,[R15] @34ff / ADD RSI,0x188 @3502` (RSI = world+0x188),
     drain loop over ring-A {arr@[RSI+0x18]=world+0x1a0,
       cap@[RSI+0x20]=world+0x1a8, head@[RSI+0x24], count@[RSI+0x28]}
       (DIV [RSI+0x20] @3527; free+zero arr/cap/count @3543-59),
     pop loop ring-B-owner {arr@[RSI], cap@[RSI+8], head@[RSI+0xc],
       count@[RSI+0x10]} (DIV [RSI+8] @357d),
     `LEA RCX,[RSI+0x30] @35ce / CALL 59bca0 @35d9` (ring-B base
       world+0x1b8), `LEA RCX,[RSI+0x68] @35de / CALL 59c080 @35eb`
       (ring-C base world+0x1f0).
     Callers complete this session: 59bca0 ev_b094881a... = [0x1407425a0]
     sole; 59c080 ev_654bab1d... = [0x1407425a0] sole.
   DISPOSITION: birth leg CLOSED (all three ring headers born-zero in
   c_scene::c_scene at the quoted stores; caps 0 at birth). Ring-B mask
   verdict from 13:41 STANDS on this birth (born-zero + inline
   max(2cap,0x20) grow @0x14059bd10-22 + cap>>1 shrinks). Ring-A/ring-C
   growers/pushers remain unlocated (13:47/13:53 negatives stand) --
   STAY DIV. No new mask minted this session. */

/* 2026-12-10 15:01 UTC addendum (2895e0 interior + SYMBOLS repair note):
   - FUN_1402895e0 (settings mode-apply; sole caller = settings selector
     289280 per REA callers count 1 this session) now priced head-to-tail:
     mode field @settings+0x4c (JZ no-op @0x140289610 same-mode exits
     immediately, zero callees), on transition sets +0x60=0, +0x58 latch,
     threshold publish via *[settings+0x50]+0x40/+0x54, optional bounded
     sample-sum loop over table A (count@[A+0x38], cap@[A+0x28] divisor
     @0x140289695 with NO cap guard, buckets@[A+0x20], head@[A+0x2c],
     12-byte stride) + 2 import-thunk sample gets, then mode-indexed
     string copy (len@[settings+mode*16+0x10], src@+8 via 17ca10/9a1120)
     and playlist create 1ac4f0(rcx=value-ctx+0x2c8) + publish 8d8b90 +
     temp release 8d8cf0. Steady-state cost O(1) early-out; transition
     cost O(count). DIV @695 STAYS DIV (builder unlocated, same rule).
   - SYMBOLS-B.txt format lesson (recorded 15:01): ' | ' inside evidence
     text splits fields and the 3 wrapped entries (1025/1296/1298) were
     REJECTED as bad-address; all three re-issued single-line above
     (last-line-wins). Write evidence with commas/semicolons only.
   - 48d5b0 census refreshed (callers sole 49a1f0, 22 callees listed in
     SYMBOLS; decompilation still Backward-normalization-blocked). */


/* 2026-12-10 15:04 UTC addendum (REJECTED rows 3-10 repair + boundary verdicts):
   - Validator form (PhysicsWorks/scripts/symbols.py): function entries must
     start a .pdata function (owner == va); interior addresses take kind=label.
     Last line wins per address within a file. Names must pass NAME_RE and
     avoid DEFAULT_NAME_RE (FUN_/LAB_/DAT_/fcn./sub. etc.).
   - Repaired pairs (entry function + interior label):
     0x140463280 microprocessor_slot0_giant_body (46006B/1; callers
       [0x14046ea00]; does NOT call rebuild_and_collect 0x140394840) +
       0x14046a110 microprocessor_slot0_giant_midstream (mid-stream bytes,
       standalone decode adc edx,ecx; never an entry).
     0x14082be00 c_game_state_mission_editor_mid_tail (1689B/43; callers
       [0x140824490]) + 0x14082c490 c_game_state_mission_editor_slot_tail
       (epilogue pops pop rdi/r14/r13/r12, ret @0x14082c498; vtable slot14
       dispatches into this tail -- shipped shape, no callable claim).
     0x14026f980 env_packet_slot_append_Bcost (4156B/129; sole caller
       0x14053a0a0; callees 0x14026cf10/0x1408e7fa0/0x1409b6ac0; two dword
       ring appends + palette-tail picks) + 0x1402700f0
       env_packet_slot_palette_tail (mid-leg mov [rbp-0x18],rax).
     0x1404ac270 vehicle_body_register_component (341B/14; two appends
       @+0x3f0/+0x408 grow-on-full, DIV-mod slots) + 0x1404ac2fa
       vehicle_body_arg_ring_append_site (second-append vcall site).
   - Re-issued accepted names (single-line, last-line-wins):
     0x140178880 field_60_address_get (5B lea rax,[rcx+0x60]),
     0x14017b3b0 dereference_first_qword (4B mov rax,[rcx]),
     0x14048c370 vehicle_body_source_ring_find_node_guarded (202B/12,
       DIV ESI @0x14048c3c5, 0x18-stride ring, hit-attach @0x14048c42f),
     0x1408e14a0 ring10_realloc_capacity (255B/10, verbatim-cap, NOT masked).
   - All int divs at these bodies STAY DIV (temp/ring births unquoted;
     same standing rule as every prior blocklist entry). */

/* 2026-12-10 15:14 UTC addendum (funnel tile-ctx +0x7d8 writer): tile_state subobject at +0xb6e88 (the funnel r14 = rcx arg; sole funnel caller c_world_editor_render_pass @0x14088a602 rcx=tile+0xb6e88). */
struct pw_b_tile_ctx_subpack_touched {
    /* offsets from tile+0xb6e88 base; subpack ptr passed to bind helper = base+0x7d8 */
    void *target_7c8;    /* +0x7c8: 1b2630(w=[rsi+0x8f0],h=[rsi+0x8f4]) @0x1406dfa35 (df570) / @0x1406e18aa (e1700, rsi=r14) */
    void *target_7d0;    /* +0x7d0: tower 1b2940 @0x1406dfaf6 (df570) / @0x1406e1998 (e1700) */
    void *target_7d8;    /* +0x7d8: 1b2630(0x400x0x400,mm_resource_target) @0x1406df8ee SOLE r14-base writer binary-wide */
    /* +0x7e0: 16-byte matrix constant copy @0x1406df8fd (movdqa [0x140bb5a30]) immediately after +0x7d8 store */
    void *target_7b0;    /* +0xb0 rel: 1b2630(app dims) @0x1406df969 */
};

/* 2026-12-10 15:23 UTC addendum (ring-A/C grow census): world ring headers at world+0x188/+0x1b8/+0x1f0
   (map pw_b_host_bb_rings_touched / app-world band; born-zero in c_scene::c_scene @0x1405e6b47-ba0 per 13:41).
   Ring-B mask-unblocked (13:41); ring-A/C grow expressions still unlocated (this session's computed-base census
   found no world-base grower; only stack-local triple in 0x14088ba90 excluded). STAY DIV stands for A/C. */

/* 2026-12-10 15:50 UTC addendum (friction raycast temp ring): stack-local ring30 header
   {array@+0, cap@+8, head@+0xc, count@+0x10} in three frame-relative homes:
   friction_block [rbp-0x40] (cap@[rbp-0x38], head@[rbp-0x34], count@[rbp-0x30]),
   wheel slot107 [rbp-0x28] (cap@[rbp-0x20], head@[rbp-0x1c], count@[rbp-0x18]),
   env probe [rsp+0x30] (cap@[rsp+0x38], head@[rsp+0x3c], count@[rsp+0x40]).
   Sole filler = physics_raycast_all_hits_sorted @0x1401a41b0 grow max(2cap,0x20) -> ring30 @0x1408e5280.
   Born-zero at every home quoted 15:50; head==0 invariant (grower zeroes head, no other head store).
   Scan divs at friction/wheel/env are mask-unblocked site-by-site (patch pending, see PROGRESS). */

/* 2026-12-10 15:52 UTC addendum (raycast-ring mask JOIN APPLIED): the three stack-local
   ring30 headers above are now JOINED into the standing mask batch site-by-site
   (friction divs @0x1403b2a55/@0x1403b2b14, wheel divs @0x1403ad5c9/@0x1403ad69b/
   @0x1403ad8ba/@0x1403ad991, env div @0x140780352; all div -> and (cap-1), head term
   retained, al/count guards KEPT, grower @0x1408e5280 NOT masked). Fresh census this
   session: head refs are load-only + tail-zero at every home (friction [rbp-0x34]:
   load @0x1403b2a42 + zero @0x1403b329b; wheel [rbp-0x1c]: loads @0x1403ad5b4/@693/
   @8a9/@989 + tail zero @0x1403af3ce; env [rsp+0x3c]: load @0x140780342 + tail zero
   @0x1407803b8). Patch terms in SYMBOLS-B 15:52 lines. No struct change. */

/* 2026-12-10 15:58 UTC addendum (wheel tail residual discharged): the 15:52 join's one
   declared residual -- a possible head store in the wheel tail @0x1403ad9c5..end outside
   [rbp-0x1c] spelling -- is CLOSED by the fresh body-complete census
   (worker-B/wheeltail_20261210.{py,txt}, 2222 insns, single ret @0x1403af597). Header
   {arr@[rbp-0x28],cap@[rbp-0x20],head@[rbp-0x1c],count@[rbp-0x18]} refs are exactly:
   head loads @0x1403ad5b4/@0x1403ad693/@0x1403ad8a9/@0x1403ad989 + zero stores
   @0x1403ad86b/@0x1403af3ce; cap stores @0x1403ad420/@0x1403ad868/@0x1403af3ca + loads
   @0x1403ad5c5/@0x1403ad61e/@0x1403ad8b6/@0x1403ad911; count birth @0x1403ad424 +
   gates @0x1403ad5aa/@0x1403ad688/@0x1403ad89f/@0x1403ad97e. No [reg-0x28..0x18] alias
   stores, no [rsp+0x88..0xd0] band refs, no movss/movaps stores land on the header.
   Head==0 at every div is proven over the whole body (not only to @0x1403ad991).
   The 15:52 patch terms unchanged; no struct change. */

/* 2026-12-10 16:03 UTC addendum (26f980 packet-slot cap provenance): the three
   stack-temp dword rings in env_packet_slot_append @0x14026f980 are
   {arr,cap,head,count} at [rbp-0x38] (cap@[rbp-0x30],head@[rbp-0x2c],count@[rbp-0x28]),
   [rbp-0x50] (cap@[rbp-0x48],head@[rbp-0x44],count@[rbp-0x40]) and [rbp-0x20]
   (cap@[rbp-0x18],head@[rbp-0x14],count@[rbp-0x10]). All born-zero (xor rcx @0x14026f9a3 /
   xor eax @0x14026ff28 per instantiation); sole grower slot_array_resize_4
   @0x1408e7fa0 via max(2cap,0x20) (edi=0x20 seed @0x14026f9bb, cmovb clamp; first-grow
   mov edx,edi). 65 cap divs mask-unblocked with head term retained (ring@-0x50 head
   advances manually @0x14026fe8b); 3 data/count divs (@0x14026fe41/@0x14026fe59/
   @0x14026fee1, dividend=[rbp+0x48]) STAY DIV. Grower NOT masked. No struct change. */

/* 2026-12-10 16:53 UTC addendum (bb-ring family JOIN): the host bb-ring headers
   walked by the 613b90/7d2510/7bd840/7d1b40 readers are {arr,cap,head,count}
   dword rings at host+0xbb5d0 (cap@+0xbb5d8,head@+0xbb5dc,count@+0xbb5e0),
   host+0xbb5e8 (cap@+0xbb5f0,head@+0xbb5f4,count@+0xbb5f8), host+0xbb738
   (cap@+0xbb740,head@+0xbb744,count@+0xbb748) and registry+0xf8
   (cap@+0x100,head@+0x104,count@+0x108 rel). All born-zero (c_scene ctor
   @0x1405e7507-21 for bb5 pair; 5f4760 @0x1405f47be-c5/@47de-ec for bb738/+0xf8)
   and grown only via max(2cap,0x20) -> ring_realloc_capacity @0x1408e2260
   (file_register @0x140393b7b-8c, csv_register @0x140393d63-75,
   471a50 @0x140471ae9-afb, 4715a0 @0x140471766-778, 4714b0 @0x1404714e7-f8),
   so caps are pow2-or-0 and every reader div ((head+idx)%cap) is maskable
   with the head term retained. 613b90 (57 insns) and 471180 (133 insns)
   bodies are header-store-free (heads load-only). Excluded: 7bd840 clear-leg
   ring @[rcx+0x74a8], 7d2510 inner [rbp-0x70] stack ring, 7d1b40 non-bb divs.
   Getter 8bac00 masked for the bb738 instance only (ring-identity gated).
   Patch terms in SYMBOLS-B bbjoin lines. No struct change. */

/* 2026-12-10 17:0x UTC addendum (proven-but-unjoined audit join): 8bd970's
   callee 8e82f0 append div @0x1408e83e3, drop-insert 494c40 divs
   @0x140494e96/@0x140495016 (dedup) + @0x1404950ad/@0x140495106 (appends),
   fire-maintenance 493ba0 sample-leg appends @0x14049442d/@0x140494508/
   @0x140494553, and enumerate out-ring divs @0x1404a366b/@0x1404a5006/
   @0x1404a5069 are MASK-UNBLOCKED + JOINED (head term retained everywhere;
   grower NOT masked). Proofs re-verified fresh this session: 8bd970
   out-ring born-zero at all 7 caller sites incl. back-edge re-zeros;
   494c40 cell rings born-zero at both 0x28 allocs (creator 8bdbf0 never
   touches the cell header) + host ring born-zero in ctor_fields holder
   band @0x14049a85d-868; 493ba0 heads load-only body-wide (sole [rdi+0xc]/
   [r9+0xc] refs are the three append loads) with host-ring erase divs
   explicitly EXCLUDED (cap stores @0x140493cf7/eb7 write a computed
   shrink cap, unproven pow2); 4a4ee0 out-ring born-zero per 4a3590 call.
   Driver L1/L2/L3/FIRE/LAST + 301900 remain STAY DIV (no grower quoted;
   301900 head moves on pop). Patch terms in SYMBOLS-B audit lines. */

/* 2026-12-10 17:17 UTC (worker B): 266330/2e7250 ring2 + 8d23b0 erase instances
   JOINED. Ring2 layouts: 266330 owner {arr@+0x18,cap@+0x20,head@+0x24,count@+0x28}
   born-zero in 27a4e0; 2e7250 owner+0x40 {arr@+0x40,cap@+0x48,head@+0x4c,count@+0x50}
   born-zero in 38bde0 (embedded lua_script at component+0x660). Heads load-only
   in both pollers and in 8d23b0; growers 8e2260 max(2cap,0x20) quoted fresh.
   59bca0 instance EXCLUDED (grower head=0 leg unquoted). Patch terms in
   SYMBOLS-B 17:17 lines. */

/* 2026-12-10 17:16 UTC: vehicle octree node (alloc 0x438 in
   vehicle_octree_create_node_in_span @0x1408e8e50; find twin
   vehicle_octree_find_node_in_span @0x1408e9030 never allocs).
   Children ptrs at +0x00..+0x38 (idx bits z:0x08/y:0x10/x:0x20),
   refcount int @+0x40, depth int @+0x44, zero band +0x48..0x88,
   float 1.0 @+0x90, weights float[58] @+0x98 (0xe8 B),
   positions float3*58 @+0x180 (0x2b0 B); total 0x438. These are
   the arrays fa90/air read per admitted node (weights >1e-5 gate;
   positions stride 12). Written once per slot at build by the
   three slot_weights_build* fns; zero-born here/ctor. */
typedef struct pw_b_vehicle_octree_node_touched {
    uint8_t  children_000[0x40];      /* +0x00..0x38 8 child ptrs */
    int32_t  refcount_040;            /* +0x040 incremented on create-descend */
    int32_t  depth_044;               /* +0x044 */
    uint8_t  pad_048[0x90 - 0x48];
    float    unit_090;                /* +0x090 = 1.0f at alloc */
    uint8_t  pad_094[0x98 - 0x94];
    float    weights_098[58];         /* +0x098..0x17f (0xe8 B) */
    float    positions_180[58 * 3];   /* +0x180..0x42f (0x2b0 B) */
} pw_b_vehicle_octree_node_touched;

/* 2026-12-10 17:20 UTC worker B session: sim render core depth-1 camera/overlay touched fields only (no new pw_b_ struct).
   depth-1 callee indexes of simulation_render_submit_core @0x1407b01a0 (59 callees): camera trio @this+0xce8
   (0x14071b630 freefly / 0x14071a170 orbit / 0x14071be90 status-event -- already in TYPES-B), crosshair
   @0x140712710 (0 resolved callees; DIV-mod header +0xf8 read-only noted 17:20 finding 4), timing overlay
   @0x14066cbb0 (bars at self+0x30/+0x58 rings, labels via pw_string_copy_from_entry @0x14066c580), subpass
   wrapper @0x1407b5fd0 {+0x3c80 subobj, +0x2b18 owner} -> render_simulation_subpass @0x1406aa040,
   debug overlay @0x1406a9930 (flag bits 0x20000/0x40000/0x40), world debug overlay @0x1405f1c10 (flags
   0x1000/0x200/0x10000/0x4000/0x400/0x8000/0x100000/0x200000/0x400000/0x80000).
   camera object @this+0xce8 (touched this session): mode bytes +0x1a0..+0x1a8 (orbit flags), yaw +0x2a0,
   pitch +0x2a4, pos doubles +0x1e0/+0x1e8/+0x1f0, smoothed pos +0x280/+0x288/+0x290, fov smoothing
   +0x214/+0x218/+0x21c, view mat +0x220, bank objs -8 at +0x328/+0x828/+0x5a8/+0xaa8, bank state +0x330..+0x3a0.
   Fresh mat helpers this session: camera_controller_bank_update @0x140719f50, camera_controller_compose_bank
   @0x14071c210, matrix3x3_double_to_quaternion_f @0x1408f2da0, quaternion_to_matrix3x3_d @0x14017af50,
   double_vec3_normalize_in_place @0x140175fb0, value_noise_sample_2d @0x1401e6ed0,
   pw_string_copy_from_entry @0x14066c580, float_mat3x3_mul_compose @0x1401773a0 (103 callers, CONFLICTS:164 held). */

/* 2026-12-10 17:20 UTC worker B session: sim render core depth-1 camera/overlay touched fields only (no new pw_b_ struct).
   depth-1 callee indexes of simulation_render_submit_core @0x1407b01a0 (59 callees): camera trio @this+0xce8
   (0x14071b630 freefly / 0x14071a170 orbit / 0x14071be90 status-event -- already in TYPES-B), crosshair
   @0x140712710 (0 resolved callees; DIV-mod header +0xf8 read-only noted 17:20 finding 4), timing overlay
   @0x14066cbb0 (bars at self+0x30/+0x58 rings, labels via pw_string_copy_from_entry @0x14066c580), subpass
   wrapper @0x1407b5fd0 {+0x3c80 subobj, +0x2b18 owner} -> render_simulation_subpass @0x1406aa040,
   debug overlay @0x1406a9930 (flag bits 0x20000/0x40000/0x40), world debug overlay @0x1405f1c10 (flags
   0x1000/0x200/0x10000/0x4000/0x400/0x8000/0x100000/0x200000/0x400000/0x80000).
   camera object @this+0xce8 (touched this session): mode bytes +0x1a0..+0x1a8 (orbit flags), yaw +0x2a0,
   pitch +0x2a4, pos doubles +0x1e0/+0x1e8/+0x1f0, smoothed pos +0x280/+0x288/+0x290, fov smoothing
   +0x214/+0x218/+0x21c, view mat +0x220, bank objs -8 at +0x328/+0x828/+0x5a8/+0xaa8, bank state +0x330..+0x3a0.
   Fresh mat helpers this session: camera_controller_bank_update @0x140719f50, camera_controller_compose_bank
   @0x14071c210, matrix3x3_double_to_quaternion_f @0x1408f2da0, quaternion_to_matrix3x3_d @0x14017af50,
   double_vec3_normalize_in_place @0x140175fb0, value_noise_sample_2d @0x1401e6ed0,
   pw_string_copy_from_entry @0x14066c580, float_mat3x3_mul_compose @0x1401773a0 (103 callers, CONFLICTS:164 held). */

/* 2026-12-10 17:32 UTC worker B session: subpass grid-draw touched fields (no new pw_b_ struct).
   render_subpass_grid_draw @0x1406ae910 (sole caller render_simulation_subpass @0x1406aa040):
   camera floats +0x278/+0x27c (X span min/max) and +0x280/+0x284 (Z span) -- same ortho-camera
   block noted at TYPES-B:295 (holder+0xa58..0xa64 = cam+0x278..0x284); pos doubles +0x68 (X) /
   +0x78 (Z) added to spans. Draw ctx chain: ctx+0x3d0 (mesh ctx), ctx+0x500 -> +0x2e0/+0x410
   objects (FUN_1401bba60 args 2/3). draw helper @0x1401be220 (CONFLICTS:473 held, note-only):
   attrib array ctx+0x1258 stride 0x10 count ctx+0x12d0, uniforms via ctx+0x13a0/+0x13a8/+0x13b0/+0x13b8,
   VBO ctx+0xddc. */
/* worker-B 2026-12-10 17:3x UTC touched-fields addendum (no new pw_b_ struct):
 * [owner+0xf8]+0x78 T4 selector ring {entries@+0x60 (stride 4), cap@+0x68, head@+0x6c,
 *   count@+0x70, cursor@+0x94} -- sole growers 0x1408a9850/0x1408a9260 max(2cap,0x20)
 *   -> resize4 0x1408e7fa0; reader 0x140712710 div @0x140712793 JOINED (head retained).
 * c_ui_debug_graphics_profiler self rings {arr@+0x30 cap@+0x38 head@+0x3c count@+0x40}
 *   and {arr@+0x58 cap@+0x60 head@+0x64 count@+0x68} -- append divs @0x14066cf3d/@0x14066cf96
 *   JOINED (grow-first max(2cap,0x20) -> 8e2260); source ring [self+0x50] read div
 *   @0x14066ce0b STAYS DIV (grower unquoted). */

/* 2026-12-10 worker B (timing source-ring grower census): c_ui_debug_graphics_profiler
 * [self+0x50] = renderstate+0x2c10 source ring {arr@+0x2c10, cap@+0x2c18, head@+0x2c1c,
 * count@+0x2c20} (ptr-elems, 8B). Born-zero in render_state_ctor 0x140898600
 * (@0x14089927e/281/285, r9=0). Assigned at sim-core lazy-init:
 * [profiler+0x50] = lea [renderstate+0x2c10] @0x1407b04fd. Readers: 66cbb0 read div
 * @0x14066ce0b + slot3 66d120 divs @0x14066d180/@0x14066d1dc (all STAY DIV).
 * Sole clear: 0x14089a760 head (add rcx,0x2c10 -> 8b0ba0). Grower/pusher UNLOCATED
 * binary-wide (33 lea formations, 3 non-world pairs -- see PROGRESS-B 17:39 entry).
 * Timestamp owner (ctx+0x1a0) is a DIFFERENT object: {arr@+0x18, count@+0x20,
 * mutex@+0x28, 0x58-stride channels}; its family never touches +0x50. */

/* 2026-12-10 17:5x UTC (worker B) timing source-ring (renderstate+0x2c10) join addendum:
   ring {arr@+0x2c10, cap@+0x2c18, head@+0x2c1c, count@+0x2c20} (ptr elems).
   Birth: render_state ctor 0x140898600 zero triplet @0x14089927e-285 (fresh ~17:5x).
   Sole pusher: 6d30e0 via 66c5e0 (grow max(2cap,0x20) -> 8e2260 @0x14066c663, div @0x14066c67d),
   gated by 6d4de0 [rcx+0x2bf0]!=0 @0x1406d4e59; identity via sim-core R13=R8
   (lea[R13+0x2c10] -> [elem+0x50] @0x1407b04f6/fd; call RCX=R13 @0x1407b09a4).
   Readers joined: 66cbb0 @0x14066ce0b + slot3 @0x14066d180/@0x14066d1dc (AND cap-1, head retained).
   Destroyer 8b0ba0 via 0x14089a760 stands (17:47). Supersedes the 17:47 born-zero-only note. */

/* 2026-12-10 18:0x UTC (worker B) T4 sibling-ring (+0x78) join addendum:
   selector pair-object {T4 ring@+0x60 {entries@+0x60 (4B), cap@+0x68, head@+0x6c, count@+0x70},
   T8 ring@+0x78 {entries@+0x78 (8B), cap@+0x80, head@+0x84, count@+0x88}, livecount@+0x90}.
   Birth: child ctor 0x1408c7760 zeroes both headers qword-wise (r8=0 @0x1408c77a6:
   [rcx+0x60/68/70/78/80/88] @0x1408c7817-82e) -- heads born 0, ZERO head stores in either
   appender (8a9850 int / 8a9260 float twin, full dumps worker-B/sibling_ring_20261210.txt).
   Growers KEPT verbatim: T8 -> ring_realloc_capacity 0x1408e2260 (head=0 @0x1408e2314 fresh
   REA ev_33b8e357...); T4 -> FUN_1408e7fa0 (head=0 @0x1408e8054 fresh REA ev_68d0f463...).
   Append divs JOINED (AND cap-1, head retained, grow-first kept): 8a9850 @0x1408a99d7/@0x1408a9a15,
   8a9260 @0x1408a93e4/@0x1408a9422. CONFLICTS:2248/:2265 held untouched. */
/* 2026-12-10 18:0x UTC addendum (worker B): vehicle_body_slot_ring_node_attach @0x1402f5860
   rings joined this session (28 append divs; 13 T56 fixed-table divs excluded).
   Per-block 0x70 geometry block: dword counter @+0x20, T28 vertex ring @+0x10
   {arr@+0x10,cap@+0x18,head@+0x1c,count@+0x20} stride 0x1c, T2 idx ring @+0x28
   {arr@+0x28,cap@+0x30,head@+0x34,count@+0x38} stride 2; ptr-ring @rbx
   {arr@[rbx],cap@[rbx+8],head@[rbx+0xc],count@[rbx+0x10]} stride 8.
   Heads load-only in 2f5860 (zero ring-head stores); resizer head=0 legs:
   resize8 @0x1408e2314, resize_T2 @0x1408ed47d, resize_T28 @0x1408e978e (fresh REA).
   T56 singleton table @0x140d04b60 (58 entries, stride 0x38) is NOT a ring home. */

/* 2026-12-10 18:28 UTC (worker B) ring1 grower addendum:
   embedded c_microprocessor_lua_script (component+0x660) ring1
   {arr@+0x28,cap@+0x30,head@+0x34,count@+0x38} (8B ptr elems).
   Birth: ctor 0x14038bde0 @0x14038be22-29 (fresh). Grower/pusher:
   microprocessor_logic_csv_register @0x140393c80 (sole caller
   microprocessor_logic_file_refresh_callback @0x140394140 param_2):
   dedup walk head%cap @0x140393cc9, grow max(2cap,0x20) @d63-d75
   -> 8e2260 KEPT, append dec-in-reg div @d92. Caps pow2-or-0.
   Consumer: async_timer_move_walk @0x1402e7250 read div @0x1402e7294
   (count!=0 gate) + pop-front slot_array8_pop_front_advance
   @0x1408d2320 head-advance @0x1408d2355 + halve-shrink @2389-92.
   VERDICT: head advances normally -> ring1 divs STAY DIV (do not
   mask; 17:17 per-instance exclusion confirmed). Census:
   worker-B/ring1_pusher_20261210.txt. */


/* 2026-12-10 19:05 UTC (worker B) 5618d0 birth addendum: T8 append ring
   {arr@[rbx],cap@[rbx+8],head@[rbx+0xc],count@[rbx+0x10]} is world+0x1728
   {arr@+0x1728,cap@+0x1730,head@+0x1734,count@+0x1738} (rbx=[rbp+0x90]+0x2d0
   @0x14056235d-64; [rbp+0x90]=arg8=world+0x1458 via 563f40 [rsp+0x100]->
   [rsp+0x38] @0x140563fc4 + tick-all lea r15,[r13+0x1458] @0x1405ec443).
   Birth: world ctor 0x1405e6940 builds +0x1458 (lea @0x1405e6d9c, [rbx]=0
   @6da7, [rbx+8]=1.0f bits @6daa, subobjs +0x10/+0x130/+0x250, +0x17c8);
   header fields +0x1728..+0x1738 have NO explicit store in ctor (fresh
   census: zero hits) -- alloc-zero only (fresh alloc 0xbbbe0 @0x1405f4ca1
   plain, no memset; app-embedded lea [rdi+0x120c0] @0x14089971a).
   Grower: 5618d0 append @0x140562385 max(2cap,0x20) is the sole located
   grower (r15d=0x20 @0x14056232c fresh); heads load-only, grower head=0.
   VERDICT: append divs @0x14056239f/@0x1405623ce JOINED (AND cap-1, head
   retained, grow-first kept; 8e2260 NOT masked). Supersedes the STAY DIV
   sentence in pw_b_audio_spawner5618d0_touched above for these two divs. */

/* 2026-12-10 19:13 UTC (worker B): world+0xbb3a0 ring census-negative note.
   Layout (563f40 rcx = lea [world+0xbb3a0] @0x1405ec4fc):
     +0xbb3a0 arr (qword)   +0xbb3a8 cap (dword)   +0xbb3ac head (dword)
     +0xbb3b0 count (dword)  element stride 0x110
   Birth: world ctor @0x1405e6940 lea rax,[rsi+0xbb3a0] @0x1405e7332;
   [rax]=r14 @0x1405e733d; [rax+8]=r14 @0x1405e7340; dword [rax+0x10]=r14d
   @0x1405e7344 (r14=0).
   Grower census (worker-B/bb3a0grower_20261210.txt): 3060 E8 sites to
   ring_realloc_capacity 0x1408e2260 (0 with bb3a0 window) + 55 disp
   touches binary-wide, all reads, zero header stores outside birth.
   Read divs: 563f40 @0x140563fab + loop2 @0x140564035 + clear callee
   0x1405641d0 div @0x140564216 (callers 563f40-loop2 + 0x1405e5820
   @0x1405e58fa). VERDICT: STAY DIV (caps unproven; computed-base bulk
   fill formally unexcluded). */
struct pw_b_world_bb3a0_ring_touched {
    /* offsets +0xbb3a0.. relative to world base; see comment above */
    void *arr;        /* +0xbb3a0 */
    uint32_t cap;     /* +0xbb3a8 */
    uint32_t head;    /* +0xbb3ac */
    uint32_t count;   /* +0xbb3b0 */
};

/* 2026-12-10 19:45 UTC (worker B): game+0xce130 int-ring layout (game_state_tick_update drain).
   Ring: { arr@+0xce130 (dword codes, stride 4), cap@+0xce138, head@+0xce13c, count@+0xce140 }.
   Birth: factory memset 0xce7c0 (J:1108, cited); grower slot15 appender
   @0x14084f230 max(2cap,0x20) -> resize4 0x1408e7fa0 (verbatim-cap, head=0 @0x1408e8054).
   Drain: 869530 div [R14+0xce138] @0x14086967b JOINED (AND cap-1, head retained,
   count gate KEPT); tail free+zero arr/cap/head @0x1408696a6-c9, count KEPT.
   Voice-ring divs by [R8+0x68] x10 in the same body EXCLUDED (settings-holder rings,
   births unquoted -- not this layout). */
struct pw_b_game_ce130_ring_touched {
    uint32_t *arr;    /* +0xce130 */
    uint32_t cap;     /* +0xce138 */
    uint32_t head;    /* +0xce13c */
    uint32_t count;   /* +0xce140 */
};

/* 2026-12-10 19:51 UTC (worker B): voice-ring holder layout (869530 census-negative).
   Holder = [game+0xce2e0] == ui_root([game+0xce150]) + 0xa8, sole store @0x14084ba62
   in factory FUN_14084b0d0. Children +0xd8+{0x88..0xd0} each carry a ring descriptor
   at child+0x78: { arr@+0x60, cap@+0x68, head@+0x6c, count@+0x70, cursor@+0x94 }
   (descriptor-relative; child-relative arr at child+0x78+0x60). Reads: slot =
   (cursor+head) % cap -> arr[slot] into [tick+0x56..0x208] fields x10. Holder+0xc0
   sibling object feeds blend_clamp_snap_value reads (+0xf8/+0x100/+0x108 -> +0x90).
   VERDICT: STAY DIV (grower/birth unlocated on all static routes; caps unproven).
   Leaf sibling 6fbc60 walks {arr@[R9+0x78],cap@[+0x80],head@[+0x84],count@[+0x88]}
   via holder+0xd0 -> +0xa0 -> +0x60 -- same header family, different base view. */
struct pw_b_voice_holder_ring_touched {
    uint32_t *arr;    /* desc+0x60 */
    uint32_t cap;     /* desc+0x68 */
    uint32_t head;    /* desc+0x6c */
    uint32_t count;   /* desc+0x70 */
    uint32_t cursor;  /* desc+0x94 */
};

/* 2026-12-10 20:56 UTC (worker B) prepare ctx rings (render_subcontext 0x988 / whole ctx):
   27 ring headers read by simulation_camera_render_prepare @0x1406d3860, each
   { arr@cap-8 (qword), cap@cap (dword), head@cap+4 (dword), count@cap+8 (dword) }
   for cap in {0x140,0x158,0x170,0x188,0x1a0,0x1b8,0x1e8,0x230,0x248,0x260,0x278,
   0x3b0,0x3c8,0x3e0,0x3f8,0x458,0x488,0x4a0,0x4b8,0x4d0,0x4e8,0x500,0x518,0x560,
   0x578,0x590,0x5a8}. Strides vary per ring (0xe8/0xf0/0xf8/0x118/0x70/0xb8/0xd8/
   0x80/0x3c...). Birth: render_subcontext_init @0x1406e8bc0 zeroes all headers
   (cap qword covers cap+head). Grow: reserve @0x14066fcb0 next-pow2 for 19 of
   them; traversal pushers max(2cap,0x20) for the other 8 (arr +0x270/+0x450/
   +0x498/+0x4b0/+0x4c8/+0x4e0/+0x4f8/+0x510). Heads load-only in prepare
   (counters at ctx+0x8d8/ctx+0x8dc). Caps pow2-or-0, heads==0. Window 0x1406d3860. */

/* 2026-12-11 02:52 UTC (worker-B): stepSimulation per-call neighbor fields quoted
   fresh this session (REAs ev_4b4dfe0a 0x140134890 body, ev_eb543263 0x140133a60 body).
   Addenda only -- existing pw_b_bt_dynamics_world_touched fields stand. */
/* pw_b_bt_activation_pass_touched: per-body fields touched by slot35
   btDiscreteDynamicsWorld::update_activation_states @0x140134890 (rigid bodies,
   count [world+0x1c4] array [world+0x1d0] 8-byte stride). */
struct pw_b_bt_activation_pass_touched {
    /* 0x1a0 */ uint32_t body_flags;        /* bit0/1 gate ([body+0x1a0] and 3) */
    /* 0x1b0 */ int32_t  activation_state;  /* 0..5; ==2 idle-skip, ==4 skip, ==5 sticky */
    /* 0x1b8 */ double   idle_time;         /* += dt while moving-test passes; zeroed when still; >2.0 defers wake */
    /* 0x248 */ int32_t  deactivation_count;/* +=2 on the activation==2 zero-transform path */
    /* 0x390..0x3e0 */ double transform_a[6]; /* sqrlen vs [body+0x4d8] gate; zeroed on deactivation */
    /* 0x4d8 */ double   a_speed_sq;        /* compared vs sqrlen(+0x390) */
    /* 0x4e0 */ double   b_speed_sq;        /* compared vs sqrlen(+0x3b0) */
    /* 0x460..0x4a0 */ uint64_t force_block_qwords[8]; /* slot29 clear_force_accumulators zeroes; slot43 accumulates +0x460/+0x470 */
};
/* pw_b_bt_dynamics_world_touched addendum fields (slot4 post_step_world_dispatch):
   +0x80   ptr arg2 forwarded to per-item [item]+0x10 calls (world field, unread semantics)
   +0x21c  int32 action_count; +0x228 ptr action_array (8-byte stride) */
/* Global: byte 0x140cef5ed = slot13 bit4 of slot4-returned object:
   written in stepSimulation @0x140134077 (SHR 4 / AND 1), read once per
   update_activation_states call @0x1401348c4. Nonzero forces activation:=1. */

/* 2026-12-11 (worker-B): btDiscreteDynamicsWorld / btSoftRigidDynamicsWorld
   vtable slot numbering RESOLVED (supersedes the 02:35 off-by-two dispute).
   True bases (ctor-stamped): discrete vptr @0x140ae7058 (COLptr
   [0x140ae7050]=0x140bbf970, TD @0x140cc9140 .?AVbtDiscreteDynamicsWorld@@),
   soft vptr @0x140ae7710 (COLptr [0x140ae7708]=0x140bc0000, TD
   @0x140cc9398 .?AVbtSoftRigidDynamicsWorld@@). Index = (addr-base)/8.
   Key occupants (both worlds unless noted): slot4(+0x20) get_collision_
   configuration 0x1400d9bc0 (MOV RAX,[RCX+0x80];RET, inherited from
   btDynamicsWorld vt @0x140ae6f40 COL 0x140bbfa40 TD .?AVbtDynamicsWorld@@);
   slot5(+0x28) post_step_world_dispatch disc 0x140133a60 / soft 0x14015a040;
   slot12(+0x60) stepSimulation 0x140133e90 (dyn slot12 = purecall
   0x1409a09cc); slot19(+0x98) synchronizeMotionStates 0x140133dd0;
   slot25(+0xc8) get_collision_object_array_size 0x140138f50 ([world+0x1a4]);
   slots26/27(+0xd0/+0xd8) get_collision_object_by_index 0x140138f60
   ([world+0x1b0][idx]); slot28(+0xe0) disc 0x1400e8110 (MOV EAX,2) / soft
   0x140159b30 (MOV EAX,4); slot29(+0xe8) clear_force_accumulators
   0x140133ba0; slot34(+0x110) disc 0x1401364b0 / soft 0x140159e30;
   slot38(+0x130) update_activation_states 0x140134890;
   slot39(+0x138) internalSingleStep disc 0x1401341a0 / soft 0x140159e80;
   slot41(+0x148) apply_swapped_transforms 0x140133860;
   slot42(+0x150) apply_late_update_to_bodies 0x140136570 (10,567 B);
   slot43(+0x158) apply_gravity_damping 0x140133c10;
   slot45(+0x168) updateActions thunk 0x140132ae0 -> 0x140134810.
   Soft-only diffs vs discrete: slots 0,5,7,9,11,28,34,39. */
struct pw_b_bt_world_vtable_touched {
    void *slot00_dtor;              /* +0x00 disc 0x140133620 / soft 0x140159d10 */
    void *slot04_get_collision_configuration; /* +0x20 0x1400d9bc0: return [this+0x80] */
    void *slot05_post_step_world_dispatch;    /* +0x28 disc 0x140133a60 / soft 0x14015a040 */
    void *slot12_step_simulation;   /* +0x60 0x140133e90 (inherited, both) */
    void *slot19_synchronize_motion_states; /* +0x98 0x140133dd0 */
    void *slot25_get_collision_object_array_size; /* +0xc8 0x140138f50: [this+0x1a4] */
    void *slot26_27_get_collision_object_by_index; /* +0xd0/+0xd8 0x140138f60: [this+0x1b0][idx] */
    void *slot29_clear_force_accumulators; /* +0xe8 0x140133ba0 */
    void *slot38_update_activation_states; /* +0x130 0x140134890 */
    void *slot39_internal_single_step; /* +0x138 disc 0x1401341a0 / soft 0x140159e80 */
    void *slot41_apply_swapped_transforms; /* +0x148 0x140133860 */
    void *slot42_apply_late_update_to_bodies; /* +0x150 0x140136570 */
    void *slot43_apply_gravity_damping; /* +0x158 0x140133c10 */
    void *slot45_update_actions_thunk; /* +0x168 0x140132ae0 -> 0x140134810 */
};
/* btDynamicsWorld fields touched by the slots above (addenda to
   pw_b_bt_dynamics_world_touched): +0x80 collision_configuration ptr
   (getter slot4 returns it; dyn ctor zeroes @0x140132a25, disc ctor does
   not store it in-window -- writer unlocated); +0x1a4 collision-object
   count (slot25); +0x1b0 collision-object array (slots26/27). */
/* 2026-12-11 cfg80 leg addenda (worker-B). btCollisionConfiguration @0x140ae55f0
   (COL 0x140bbd900, TD .?AVbtCollisionConfiguration@@) and
   btDefaultCollisionConfiguration @0x140ae5638 (COL 0x140bbda48): COLLISION-
   CONFIG vtables. Their slot13 (+0x68) = factory/membership bodies
   0x1400f1620 / 0x1400d8730, slot25 (+0xc8) = shared 0x1400d8e30.
   [world+0x80] (btCollisionWorld field): getter idx4 0x1400d9bc0 /
   setter idx3 0x1400d9bb0 on btCollisionWorld+btDynamicsWorld(+disc/soft
   inherited); dyn ctor zero @0x140132a25; setter has no static callers. */
struct pw_b_bt_collision_configuration_touched {
    void *slot13_create_collision_algorithm; /* +0x68 base 0x1400f1620 / default 0x1400d8730 */
    void *slot25_create_collision_algorithm2; /* +0xc8 shared 0x1400d8e30 */
};

/* 2026-12-11 08:00 UTC +0x68/c8 correction block (supersedes slot-numbering in pw_b_bt_collision_configuration_touched above; offsets are vtable byte offsets, not object fields).
   True vptr bases file-read (pefile COL-chain): btCollisionConfiguration @0x140ae55f0 (COL 0x140bbd900), btDefaultCollisionConfiguration @0x140ae5638 (COL 0x140bbda48),
   btCollisionWorld @0x140ae4fb0 (COL 0x140bbc240), btDynamicsWorld @0x140ae6f40 (COL 0x140bbfa40), btDiscreteDynamicsWorld @0x140ae7058 (COL 0x140bbf970), btSoftRigidDynamicsWorld @0x140ae7710 (COL 0x140bc0000).
   idx13 (+0x68): base-cfg=0x1400f1620 factory; def-cfg=0x1400d8730 membership; coll=0x1400de1a0 scalar-deleting dtor; dyn=_guard_check_icall stub; disc/soft=0x140134a60 add_collision_object.
   idx25 (+0xc8): both cfg classes=0x1400d8e30 create_collision_algorithm; disc/soft=0x140138f50 get count [RCX+0x1a4]; coll=0x140bbcc50 (RTTI-adjacent data, not code -- table boundary). */
struct pw_b_bt_vtable_idx13_idx25_census_touched {
    void *idx13_cfg_base;   /* +0x68 base @0x140ae5658 -> 0x1400f1620 */
    void *idx13_cfg_def;    /* +0x68 def  @0x140ae56a0 -> 0x1400d8730 */
    void *idx13_world_disc; /* +0x68 disc @0x140ae70c0 -> 0x140134a60 */
    void *idx25_world_disc; /* +0xc8 disc @0x140ae7120 -> 0x140138f50 */
    void *idx25_cfg_both;   /* +0xc8 base @0x140ae56b8 / def @0x140ae56c0 -> 0x1400d8e30 */
};
/* 2026-12-11 03:01 UTC idx15 (+0x78) census block (worker-B). True vptr bases file-read (TD names at TD+0x10):
   btCollisionConfiguration @0x140ae55f0 (COL 0x140bbd900), btDefaultCollisionConfiguration @0x140ae5638 (COL 0x140bbda48),
   btCollisionWorld @0x140ae4fb0 (COL 0x140bbc240), btDynamicsWorld @0x140ae6f40 (COL 0x140bbfa40),
   btDiscreteDynamicsWorld @0x140ae7058 (COL 0x140bbf970), btSoftRigidDynamicsWorld @0x140ae7710 (COL 0x140bc0000).
   idx15 (+0x78): base-cfg=0x1400f1790 scalar-deleting dtor (47 B, stamps 0x140ae4620);
   def-cfg=0x1400d8b20 clone/initialize (772 B, RCX src/RDX dst/R8 factory, stamps 0x140ae4a58);
   coll=0x1400ddb90 convex-cast-filtered (200 B, threshold-gated stack struct + [[world+0x1b0]]+0x10 call);
   dyn=0x1409a09cc purecall stub (25 B); disc/soft=0x140134c20 addAction (254 B, action-array append).
   apply_late [+0x78]: 12 sites, all call [r8+0x78] with RCX=[+0x20] result, RDX=[rbp-0x20] ptr, XMM2 double
   (first site @0x14013677f unguarded by r12b; other 11 r12b-gated). None of the six satisfies the site contract
   as a config-class receiver; receiver identity stays with the dynamic [world+0x80] read. */
struct pw_b_bt_vtable_idx15_census_touched {
    void *idx15_cfg_base;   /* +0x78 base @0x140ae5668 -> 0x1400f1790 dtor */
    void *idx15_cfg_def;    /* +0x78 def  @0x140ae56b0 -> 0x1400d8b20 clone */
    void *idx15_world_coll; /* +0x78 coll  @0x140ae5028 -> 0x1400ddb90 cast */
    void *idx15_world_dyn;  /* +0x78 dyn   @0x140ae6fb8 -> 0x1409a09cc purecall */
    void *idx15_world_disc; /* +0x78 disc  @0x140ae70d0 -> 0x140134c20 addAction (soft @0x140ae7788 same) */
};
/* 2026-12-11 slot4 phase-ii idx2 census block (worker-B). True vptr bases file-read (TD names at TD+0x10):
   btCollisionConfiguration @0x140ae55f0 (COL 0x140bbd900), btDefaultCollisionConfiguration @0x140ae5638 (COL 0x140bbda48),
   btCollisionWorld @0x140ae4fb0 (COL 0x140bbc240), btDynamicsWorld @0x140ae6f40 (COL 0x140bbfa40),
   btDiscreteDynamicsWorld @0x140ae7058 (COL 0x140bbf970), btSoftRigidDynamicsWorld @0x140ae7710 (COL 0x140bc0000).
   idx2 (+0x10): base-cfg=0x1409a09cc purecall stub; def-cfg=0x1400f0770 4-byte getter (MOV RAX,[RCX+0x20];RET);
   coll/dyn/disc/soft=0x1400da7f0 shared forwarder (43 B live body: CALL [[this+0x78]]+0x38 with RDX=[this+0x28],
   telemetry begin @0x140163430 / end jmp @0x140163350; ignores incoming RDX).
   slot4 phase-ii @0x140133b57 CALL [RAX+0x10]: RCX=[world+0x228] array item, RDX=[world+0x80] DIRECT read
   (bypasses [+0x20] getter); item class has NO COL/vptr for btCollisionObject/btRigidBody/btSoftBody in this
   binary (TD strings orphaned @0x140cc7308/@0x140cc90c0/@0x140cc92f0, zero COL RVA refs, worker-B/slot4phase2d) --
   receiver identity stays with the dynamic [world+0x80] read. */
struct pw_b_bt_vtable_idx2_census_touched {
    void *idx2_cfg_base;   /* +0x10 base @0x140ae5600 -> 0x1409a09cc purecall */
    void *idx2_cfg_def;    /* +0x10 def  @0x140ae5648 -> 0x1400f0770 get [this+0x20] */
    void *idx2_world_coll; /* +0x10 coll @0x140ae4fc0 -> 0x1400da7f0 idx7-forward (dyn/disc/soft same) */
};
/* 2026-12-11 apply_late kind-arms census block (worker-B). Jump table @0x140138eb8 (10 dwords rel):
   kind3->0x14013668b, 4->0x140136877, 5->0x140136fff, 6/9->0x140137ff7, 7->0x140138a5d,
   8/10/11->0x140138e29 epilogue, 12->0x14013852a. Per-arm census (fresh capstone, kindarms_20261211.txt):
   kind4: 2x(0x1400d4970+0x1400cb690) legs, 3x[+0x20] fetch, 2x[+0x78] (@0x140136bb4/@0x140136ef4);
   kind5: 4 legs, 2x call r10 via [rcx+0x20], 5 fetches, 0x[+0x78];
   kind7: counted cb690 loop x3 + 2 cb690 sites, 4 fetches, 2 r10 (+0x20 idx4, +0x80 idx17);
   kind12: counted loop, 1 cb690 site, 6 fetches, 3 r10 (+0x88 idx18, +0x80 idx17, +0x90 idx19).
   Whole body: 28 fetches, 0 null-tested; tail @0x140138dc9 unchecked [rcx+0x80] (idx17).
   Receiver constraint set = {idx4, idx13, idx15, idx17, idx18, idx19, idx25} on the [+0x20] result;
   all settle on the single dynamic [world+0x80] read. Helpers: 0x1400cb690 identity (MOV RAX,RCX;RET),
   0x1400d4970 3x3 matrix-pair builder. Arm entries are interior to 0x140136570 (no per-arm functions). */
struct pw_b_bt_apply_late_kind_arms_census_touched {
    void *kind4_entry;    /* @0x140136877 2 legs, 3 fetches, 2x [+0x78] */
    void *kind5_entry;    /* @0x140136fff 4 legs, 2 r10([rcx+0x20]), 5 fetches */
    void *kind7_entry;    /* @0x140138a5d counted loop, r10 idx4+idx17 */
    void *kind12_entry;   /* @0x14013852a counted loop, r10 idx18+idx17+idx19 */
    void *tail_dispatch;  /* @0x140138e26 call r10 via [rcx+0x80] idx17, scale @0x140bb47b0 */
    void *helper_id;      /* 0x1400cb690 identity RCX */
    void *helper_builder; /* 0x1400d4970 matrix-pair builder (207 B) */
};
/* 2026-12-11 [+0x18] setter-hunt census block (worker-B/indirect setter leg).
   Validated [+0x18] call/jmp census: 197 = 195 call + 2 jmp @0x1408ee990/@0x1408fdab7;
   byte-pattern and sweep censuses agree (192 in-both, 5 REX-framed each way).
   Bands: Bullet-band 115, vehicle-band 2 (@0x1404bae6b/@0x1404bb625), app-band 2
   (@0x1408441db/@0x14084e363), other 78. Register-loaded variant: 11 hits, all
   Bullet factory-tag shapes (sentinel R8D=1). wrapper_init @0x1401a36a0 bounded
   body: [+0x18] calls 0, +0x80 stores 0 (indirects: [rip+IAT], [rax], [r8],
   [rax+0x88] @0x1401a3864, [rax+0x90] @0x1401a3957). No site provably has a world
   receiver; [world+0x80] stays ctor-zero on static evidence. */
struct pw_b_bt_setter18_hunt_census_touched {
    void *setter;          /* 0x1400d9bb0 idx3 (+0x18) cells @0x140ae4fc8/@0x140ae6f58/@0x140ae7070/@0x140ae7728 */
    void *wrapper_init;    /* 0x1401a36a0: callers @0x1405e7c20/@0x1405f5d4f/@0x140815fa6/@0x140889cb5 */
    void *vehiclesites;    /* @0x1404bae6b @0x1404bb625 (vptr-load provenance, no world) */
    void *appsites;        /* @0x1408441db @0x14084e363 (same) */
};

/* 2026-12-11 03:22 UTC disc-ctor fallback-solver block (worker-B). Full-body
   read of btDiscreteDynamicsWorld ctor @0x1401333f0 (547 B, 113 insns
   ev_d39b094c...): fallback window @0x1401334dc-0x140133522. R10=R9 @0x1401333fc
   is stored [RBX+0x190] @0x140133433 (=caller solver); CMP [RBX+0x190],0
   @0x1401334dc (bytes 4839b390010000): nonzero -> JNZ 0x140133520 (XOR AL,AL ->
   [RBX+0x211]=0 @0x140133522 supplied-solver flag); zero -> INC [0x140cef654]
   @0x1401334e5, 0x180 alloc CALL [0x140cc36d8] @0x1401334f3, CALL solver ctor
   0x1401281c0 @0x14013350b, MOV [RBX+0x190],RAX @0x140133515, MOV AL,1
   @0x14013351c -> [RBX+0x211]=1 (fallback-built flag). CORRECTION: the 0x180
   object is the btSequentialImpulseConstraintSolver (0x1401281c0 stamps
   0x140ae6c70 then 0x140ae6c08), NOT a dispatcher -- supersedes SYMBOLS-B:79
   gloss "dispatcher alloc 0x180 -> world+0x190". Next block unconditional:
   0x70 island-mgr alloc @0x14013352e-36, vptr 0x140ae5790 @0x140133541 ->
   [RBX+0x198] @0x14013357c; 0x98 callback alloc @0x14013358a-9a, stamps
   0x140ae6f28 then 0x140ae6f10, copies [RBX+0x190]->[RAX+0x10] @0x1401335a5/c4
   (solver backref), RDI(=RDX arg)->[RAX+0x30] @0x1401335d3 -> [RBX+0x188].
   COL/TD file-verified (COL+0xc TD RVA): 0x140ae6c70=.?AVbtConstraintSolver@@
   (COL 0x140bbf750, TD RVA 0xcc9050), 0x140ae6c08=
   .?AVbtSequentialImpulseConstraintSolver@@ (COL 0x140bbf710, TD RVA 0xcc9010).
   The +0x188/+0x190/+0x198 offsets are world fields, NOT vtable indices
   (idx49/50/51 qwords are RTTI-name bytes). Soft ctor @0x140159b40 passes
   R9=[wrapper+0x18] (wrapper path dead fallback); direct R9==0 caller none
   located this session. */
struct pw_b_bt_disc_ctor_fallback_touched {
    void *solver_field_190;   /* +0x190 solver ptr (R9-supplied or fallback-built 0x1401281c0) */
    uint8_t solver_defaulted_211; /* +0x211 =1 iff fallback built the solver, 0 iff supplied */
    void *island_mgr_198;     /* +0x198 island-manager ptr (0x70 alloc, vptr 0x140ae5790) */
    void *solver_callback_188;/* +0x188 callback obj (0x98 alloc; +0x10 solver backref, +0x30=RDX arg) */
    void *solver_ctor;        /* 0x1401281c0 btSequentialImpulseConstraintSolver ctor (0x180 object) */
};
/* FUN_140815f50 bounded census (2026-12-11 03:26 UTC): full 37996 B linear decode
   (worker-B/f815f50_20261211.py/.txt). Zero direct calls to disc ctor 0x1401333f0,
   setter 0x1400d9bb0, getter 0x1400d9bc0, soft ctor 0x140159b40, solver ctor
   0x1401281c0; one wrapper_init call @0x140815fa6 (rcx=this+0x688, r8d=0, r9d=0);
   zero [mem+0x18] indirect branches; zero qword-ptr indirect calls; sole +0x80
   store is stack-local [rbp+0x80] @0x1408179c4. Checkpoint FUN_ left. */
struct pw_b_bt_f815f50_wrapper_caller_touched {
    void *wrapper_subobject_688; /* rcx=this+0x688 at the wrapper_init call @0x140815fa6 */
};


/* Solver-ctor caller census (2026-12-11 03:35 UTC, B-side REA-verified):
   Resolved direct callers of btSequentialImpulseConstraintSolver ctor @0x1401281c0
   are exactly two (procedure_callers complete ev_f7176cba...):
     - btDiscreteDynamicsWorld ctor @0x1401333f0, call site @0x14013350b (fallback solver-install; world+0x190)
     - physics_scene_wrapper_init @0x1401a36a0 (wrapper+0x18 solver build)
   Disc-ctor resolved callers (procedure_callers complete ev_0cf0d454...):
     exactly { soft ctor @0x140159b40 } sole -- passes R9=[wrapper+0x18] (supplied solver),
   so the disc-ctor fallback branch is dead on every resolved path. */
struct pw_b_bt_solver_ctor_callers_touched {
    void *disc_ctor_fallback_site;  /* 0x14013350b inside @0x1401333f0 */
    void *wrapper_init_site;        /* inside @0x1401a36a0 */
};

/* pw_b_mission_editor_state_touched -- append 2026-12-11 (FUN_140815f50 identity leg):
   owner c_game_state_mission_editor, vtable @0x140af1010 (COL @0x140af1008=0x140be6a60,
   TD .?AUc_game_state_mission_editor@@ @0x140ce5b88). slot_1_init @0x140815f50 (37996 B)
   touches (offsets VERIFIED in pseudocode head/tail this session; sizes are minima):
     +0x00 vptr (slot array above)
     +0x08 ptrA (passed to mesh/UI helpers as *(this+8))
     +0x10 ptrB (passed as *(this+0x10))
     +0x3b8..0x3c8  matrix-copy dest (copied from +0x5e8..0x5f8)
     +0x5bc float scaled *0.25; +0x5c0 = 20000.0f; +0x5c8 = ~1.22f
     +0x5e8..0x5f8  matrix-copy src (3 qwords)
     +0x688 physics wrapper embedded (physics_scene_wrapper_init target; 0x1e8+ size per wrapper struct)
     +0xd0 mesh_A slot (unit_cube_centred.mesh load dest)
     +0x4040 subobject (FUN_1402bd5a0 target)
     +0x10064 = 1.2f; +0x10068 = 3.0f; +0x1006c = tiny float
     +0xb7be0..0xb7bf4 six scaled-float stores (FUN_1409bdfc0 pairs)
     +0xb8598 mesh slot (sky_sphere.mesh)
     +0xb85c0 ptr read at head (lVar2)
     +0xb86f0 = param_5 stored verbatim
     +0xb86f8 registry ptr (FUN_1408f6930 arg; also *(ui_obj+0x20))
     +0xb8728 ring header (array+8/cap+8? ring_realloc_capacity push of ui_obj)
     +0xb8730 cap; +0xb8734 start; +0xb8738 count
     +0xb8748 occluder/registry object (FUN_1402628d0 + FUN_1401deeb0 targets)
     +0xb8bc8 ui_mission_editor_interface object ptr (0x168 alloc)
     +0xb8c08 lookup result (FUN_1408f6930); +0xb8c10/+0xb8c18 = +0x58-offset guarded copies
     +0xb8c28 subobject (FUN_1407216d0 target)
     +0xb8e18 mesh slot (rotation_widget.mesh); +0xb8e24.. flags (word 0x101 at +0xb8e28)
     +0xb8e70..0xb8ef8 32 double constants (identity/+-1.05 pattern)
     +0xb9000 mesh slot (unit_cube_centred.mesh #2)
     +0xb9210..0xb9240 seven widget-id slots (0x96,0x97,0x98,0x99,0x9a,0x9b,0x92b)
   NOTE: object spans at least to +0xb9248 (~756KB) -- a very large game-state object.
   The 0x168 UI object's own vtable stamps (mm_ui_element/composite/ext/mission_editor_interface)
   and its +0x158=param_2 backptr addr are recorded in SYMBOLS-B 0x140815f50 UPDATE line.
*/

/* --- appended 2026-12-11 03:40 UTC (slot_1_init unresolved-call leg) --- */
/* c_ui_mission_editor_interface 0x168 object built in slot_1_init:
   vtable stamps mm_ui_element(0x140b93570) -> mm_ui_element_composite(0x140babb70)
   -> c_ui_element_composite_ext(0x140b92b70) -> c_ui_mission_editor_interface(0x140ba6628);
   slot1 (+0x8) = 0x14066a050(this, this+0xb8748). Field +0x108 = sub-object ptr
   (written only inside 0x14066a050 @0x14066aedb); field +0x158 = param_2 (r14).
   c_ui_mission_editor_load_vehicle_view (the +0x108 sub-object, 0x170 alloc):
   vtable 0x140b04768 COL 0x140bf5030; slot1 = 0x140620d50, slot39 (+0x138) = 0x140621580. */

/* --- appended 2026-12-11 05:10 UTC (cea00-owner birth leg) ---
 * bf060 owner (rcx=r14, field-deref [owner+8] at both callers
 * @0x140549f2b / @0x1405de3ba): vehicle-shaped ring owner with
 * outer ptr-ring {array@+0x00,cap@+0x08,head@+0x0c,count@+0x10}
 * (8B elems, div [r14+8] @bf0e2/@bf298/@bf343) and per-elem
 * A3 body-ring @+0x408 {array,cap@+0x410,head@+0x414,count@+0x418}
 * (divs @bf10a/@bf133/@bf368/@bf450/@bf492/@bf5f4 -- SAME headers
 * as the 23:20 A2/A3/A4 JOIN set; bf060 itself does not touch the
 * 648/7A0 bands). Its ctor (pair-ring band zeroing) NOT located:
 * the vehicle_body_ctor_fields @0x14049a390 band (+0x310..+0x400)
 * belongs to the 0x14f8 vehicle alloc (tick subobj @+0x738 built
 * @a817) -- qword zero runs @a510-a564 + MOVUPS @a56e-a583 zero
 * heads of rings @+0x348..+0x3f0, but ring@+0x318 cap@+0x320 is
 * OVERWRITTEN by qword 0x3f800000 @a4d4 (cap born 1073741824,
 * head@+0x324 zeroed as its high dword) and rings @+0x330/+0x344
 * carry 1.0f-bits array words -- float-default field pattern, NOT
 * ring headers. Do not cite vehicle_ctor_fields as the cea00
 * owner's birth basis. cea00 pair-rings (0x10 elems):
 *   base+0x318 cap+0x320 head+0x324 count+0x328
 *   base+0x330 cap+0x338 head+0x33c count+0x340
 *   base+0x348 cap+0x350 head+0x354 count+0x358
 *   base+0x360 cap+0x368 head+0x36c count+0x370
 *   base+0x378 cap+0x380 head+0x384 count+0x388
 *   base+0x390 cap+0x398 head+0x39c count+0x3a0
 *   base+0x3a8 cap+0x3b0 head+0x3b4 count+0x3b8
 *   base+0x3c0 cap+0x3c8 head+0x3cc count+0x3d0
 *   base+0x3d8 cap+0xe0  head+0x3e4 count+0x3e8  (cap@+0x3e0)
 *   base+0x3f0 cap+0x3f8 head+0x3fc count+0x400
 * Growers: resize16 @0x1408e14a0 verbatim-cap head=0 (cea00 legs);
 * bf060 outer/A3 readers/grower ring8 @0x1408e2260 (@bf16e append).
 */
