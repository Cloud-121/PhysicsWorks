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
