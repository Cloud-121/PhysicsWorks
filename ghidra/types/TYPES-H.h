/* Worker H types: rendering pipeline (stormworks64.exe, image base 0x140000000).
   Offsets/comments only recovered from cited disassembly; unconfirmed fields marked ?. */

/* mm_resource_geometry (r2 RTTI class; ctor/bind in mm_resource_geometry::virtual_24 @ 0x1401afbf0).
   Evidence: PD at 0x1401afc08-0x1401afc52:
     cmp qword [rcx+0x28],0          ; CPU-side vertex/index data pointer (passed as glBufferSubData src)
     ebp = [rcx+0x48]                ; element count? (cached copy at +0x54)
     esi = [rcx+0x4c]                ; bytes-per-element / stride? (cached copy at +0x58)
     edx = [rcx+0x60]; ecx = 0x8892  ; GL_ARRAY_BUFFER bind: buffer id at +0x60
     upload size = esi*ebp if [this+0x54]!=ebp or [this+0x58]!=esi
   Order of count vs stride at +0x48/+0x4c not yet confirmed. */
struct mm_resource_geometry_partial {
    void *vfptr;              /* +0x00 */
    uint8_t pad_08[0x20];     /* +0x08..+0x27 unknown */
    void *cpu_data;           /* +0x28 checked non-null before bind/upload */
    uint8_t pad_30[0x18];     /* +0x30..+0x47 unknown */
    uint32_t count_or_stride; /* +0x48 */
    uint32_t stride_or_count; /* +0x4c */
    uint32_t cached_48;       /* +0x54 uploaded-count cache, compared before glBufferSubData */
    uint32_t cached_4c;       /* +0x58 uploaded-stride cache */
    uint32_t gl_buffer_id;    /* +0x60 bound with target 0x8892 (GL_ARRAY_BUFFER) */
};

/* GLEW function-pointer globals live in .data (0x140ce6xxx-0x140cfxxxx range);
   full name->address map: worker-H/scratch/glew_map2.txt (2,365 entries).
   The 42 statically imported OPENGL32 entry points (IAT 0x140a975f0..0x140a97738)
   are called via IAT and have NO GLEW pointer (e.g. glDrawElements IAT 0x140a97658,
   glBindTexture IAT 0x140a97710, glBindVertexArray has GLEW pointer 0x140ceb1c0). */

/* Render context passed as arg3 (r8) to render_submit_pass @0x1406d4de0 (saved to r15
   @0x1406d4e60) and as arg2 (rdx) to render_simulation_subpass @0x1406aa040.
   Evidence: pdf_6d4de0 in scratch/r2_5_clean.txt; float constants read via pefile
   (.rdata 0x140bb434c=1.0f, 0x140bb432c=0.99f, 0x140bb4dc8=100000.0f).
   Semantics beyond the noted compares are UNCONFIRMED. */
struct h_render_context_partial {
    uint8_t  flag_838;    /* +0x838 byte read (movzx) @0x1406db92f, paired with +0x83b */
    uint8_t  flags_839;   /* +0x839 flags byte: bit ORed @0x1407b05a2 in sim core (setae from comisd vs [r14+0x1080] accumulator) just before [G] Cull push. Was mislabeled pad. */
    uint8_t  pad_83a;
    uint8_t  flag_83b;    /* +0x83b cmp byte !=0 gate @0x1406db923 (block requires [ctx+0x8e4]>0.99f and [ctx+0x840]!=0) */
    uint8_t  pad_83c;
    uint8_t  flag_83d;    /* +0x83d cmp byte !=0 @0x1406d5893, sete into funnel arg byte var_48h */
    uint8_t  pad_83e[2];
    void    *ptr_840;     /* +0x840 tested non-null @0x1406d58a8 / @0x1406db91e; derefed +8 */
    uint8_t  pad_848[0x54];
    float    field_89c;   /* +0x89c loaded repeatedly (movss xmm2/xmm7 [r15+0x89c]) */
    uint8_t  pad_8a0[4];
    float    field_8a4;   /* +0x8a4 -> [rbp+0x70] at head @0x1406d4eb9 then overwritten by [rsi+0x900] path */
    uint8_t  pad_8a8[0x3c];
    float    quality_8e4; /* +0x8e4 scalar compared vs 1.0f @0x1406da360 (comiss xmm14=1.0) and vs 0.99f @0x1406db90e; 0..1-ish factor, exact meaning ? */
    uint8_t  pad_8e8[0x18];
    float    field_900;   /* +0x900 also present on arg2 (rsi) object @0x1406d4ea8; in overlay arg2+0x900 read @0x140832d01 */
    uint8_t  pad_904[0x7c];
    void    *ptr_980;     /* +0x980 cmp !=0 gate @0x1406dd4dd before aspect clamp (const 1.8f @0x140bb45c0) */
};

/* Program/material struct reached via [material+8] in render_unbind_program_disable_attribs
   @0x140678e60; mirror use in render_submit_draw_with_program_state @0x1406de000.
   Evidence: r2 pd @0x140678e60 (worker-H scratch, 2026-12-08 session). */
struct h_program_attrib_table_partial {
    uint8_t  pad_00[0x468];
    uint32_t attrib_ids[1]; /* +0x468 array base; indexed [rdi+i*8+0x468] (each entry 8B stride: id + pad?) */
    uint8_t  pad_470[0x70];
    uint32_t attrib_count;  /* +0x4e0 loop bound for enable (0x1406de000) and disable (0x140678e60) loops */
};

/* GLFW WGL window/platform function table. Pointer installed by fcn.140090f90
   @0x140091372-0x1400913c4 into struct in rdi. Field names at +0x240/+0x258/+0x260/+0x268 unknown. */
struct h_glfw_wgl_platform_table {
    void *fn_240;          /* +0x240 -> 0x1400906c0 */
    void *swap_buffers;    /* +0x248 -> glfw_platform_swap_buffers_wgl 0x140090740 */
    void *set_swap_interval; /* +0x250 -> glfw_platform_set_swap_interval_wgl 0x1400907d0 */
    void *fn_258;          /* +0x258 -> 0x140090860 */
    void *fn_260;          /* +0x260 -> 0x1400908b0 */
    void *fn_268;          /* +0x268 -> 0x1400908e0 */
};

/* mm_camera_perspective object fields touched by mm_camera_perspective::virtual_8 @0x140194bc0.
   Evidence: r2 pd @0x140194bc0 (2026-12-08). */
struct h_mm_camera_perspective_partial {
    uint8_t  pad_00[0x68];
    void    *field_68;     /* +0x68/+0x70/+0x78 qwords copied to out struct [rsi]/[rsi+8]/[rsi+0x10] */
    void    *field_70;
    void    *field_78;
    uint8_t  pad_80[0x1c8];
    float    field_248;    /* +0x248 scaled by sin/cos result (mulss @0x140194c5c) */
    uint8_t  pad_24c[8];
    float    field_254;    /* +0x254 mulss @0x140194c21 */
    float    field_258;    /* +0x258 mulss @0x140194c54 */
    uint8_t  pad_25c[4];
    float    field_260;    /* +0x260 mulss @0x140194c19 */
    uint8_t  pad_264[0x10];
    float    field_278;    /* +0x278 *0.5f @0x140194bcf (const [0x140bb413c]=0.5f) */
};

/* Render-state object passed as arg1 (rcx) to render_submit_pass @0x1406d4de0 and
   0x1406d30e0; in simulation_render_submit_core @0x1407b01a0 it is r13 = slot-7
   param3 (dispatcher forwards app_inner+8 from 0x1408e08d0 @0x1408e109b).
   Evidence: objdump 0x1406d16c0 init (dirty set @0x1406d26a1, cleared @0x1406ddb3d),
   0x14066c5e0 ring push, 0x1406d30e0 slot stores [arg1+0x2c28..0x2cc0]. */
struct h_render_state_partial {
    uint8_t  pad_2900[0x2990];
    uint64_t field_2990;      /* +0x2990 zeroed by init @0x1406d265f */
    uint64_t field_2998;      /* +0x2998 zeroed @0x1406d2666 */
    double   field_29a0;      /* +0x29a0 = -1.0 (0xbff0000000000000) @0x1406d2677 */
    uint8_t  pad_29a8[0x1f8];
    float    field_2ba0;      /* +0x2ba0 = -1.0f @0x1406d2633 */
    float    field_2ba4;      /* +0x2ba4 =  1.0f @0x1406d263e */
    float    field_2ba8;      /* +0x2ba8 = -1.0f @0x1406d2649 */
    float    field_2bac;      /* +0x2bac =  1.0f @0x1406d2654 */
    uint8_t  pad_2bb0[0x40];
    uint8_t  resources_dirty; /* +0x2bf0 set from sil by init @0x1406d26a1; cmp @0x1406d4e59 gates resolver; cleared @0x1406ddb3d at pass end; also read @0x1406d307f */
    uint8_t  pad_2bf1[3];
    uint32_t field_2bf4;      /* +0x2bf4 = edi in init @0x1406d26b6 */
    uint64_t time_2bf8;       /* +0x2bf8 = 0x140174e40() ms @0x1406d26af */
    uint8_t  pad_2c00[0x10];
    /* ring of named-entry pointers at +0x2c10 (see h_ptr_ring below); count read by sim core cmp [r13+0x2c20],0 @0x1407b0464 */
    void    *ring_buckets;    /* +0x2c10 */
    uint32_t ring_capacity;   /* +0x2c18 */
    uint32_t ring_start;      /* +0x2c1c */
    uint32_t ring_count;      /* +0x2c20 (never reset found; appends only) */
    uint8_t  pad_2c24[4];
    void    *resolved_entries[20]; /* +0x2c28..+0x2cc0 (20 slots, several gaps in store order; e.g. rain -> +0x2c28 @0x1406d314c) */
    uint8_t  pad_2cc8[0x50];
    uint8_t  amd_vega_workaround; /* +0x2d18 set by render_state_init_and_mark_dirty 0x1406d16c0 when GPU-name string (arg3+0x4ee8) contains "vega"@0x140b05fc4 or "amd"@0x140b06040 (strstr 0x14099f958) @0x1406d1795/17ba; read at 4 sites in render_submit_pass (@0x1406dc515/c6e/cf96/dd2cb) gating light-volume/flare draws */
};

/* Generic pointer ring buffer (buckets@+0, capacity@+8, start@+0xc, count@+0x10).
   Push: 0x14066c5e0 (allocates entry first); resize: 0x1408e2260 (copies in ring
   order, start=0; capacity 0 frees but leaves count). Used binary-wide. */
struct h_ptr_ring {
    void    **buckets;        /* +0x00 */
    uint32_t  capacity;       /* +0x08 */
    uint32_t  start;          /* +0x0c */
    uint32_t  count;          /* +0x10 */
};

/* mm_camera_perspective::virtual_8 @0x140194bc0 output (arg3, >= 0x24 bytes) and
   input vec2 (arg2). Direction = base[+0x248..] + trig*(colX)*in.x + trig*(colY)*(-in.y),
   normalized in place via 0x140175690 when squared length != 0. No projection/planes. */
struct h_camera_direction_out {
    uint64_t field_00;        /* copy of [this+0x68] */
    uint64_t field_08;        /* copy of [this+0x70] */
    uint64_t field_10;        /* copy of [this+0x78] */
    float    dir_x;           /* +0x18 normalized direction */
    float    dir_y;           /* +0x1c */
    float    dir_z;           /* +0x20 */
};
/* Timed-section ring embedded at owner+0x1a0 (owner = outer app object for app
   sections; dispatchers pass it as arg2). Push 0x1401ac940 / inlined pops stamp
   0x140174d60() times. Builder: c_application_state_game::build_timed_section_names
   @0x1408497d0 (slot byte+8, vtable 0x140b104a0). Frame loop zeroes entry+0x90
   counts + stack count [owner+0x298] at head @0x1408e08ef/0x1408e0973.
   Evidence: helpers 0x1401ac7e0/8c0/940/9b0, sim core pushes @0x1407b024b(5)/
   0x1407b05b1(6)/0x1407b0774(7). */
struct h_timed_section_entry {
    void    *name_bytes; /* +0x00 MSVC string ptr */
    uint32_t name_len;   /* +0x08 */
    uint32_t name_cap;   /* +0x0c (alloc size arg to 0x14017ca10) */
    uint8_t  pad_10[0x80]; /* +0x10..+0x8f: 8 sample pairs (16B stride, push stamps +count*16, pop stamps +0x18+count*16) */
    uint32_t sample_count; /* +0x90 incl on pop, zeroed per frame + on name set */
    uint8_t  pad_94[4];
}; /* 0x98 bytes */
struct h_timed_section_ring {
    struct h_timed_section_entry *buckets; /* +0x00 */
    uint32_t  capacity;    /* +0x08 ring divisor */
    uint32_t  start;       /* +0x0c */
    uint32_t  count;       /* +0x10 */
    uint8_t   pad_14[4];
    void     *sections;    /* +0x18 level-B section array (stride 0x58, see below) */
    uint32_t  section_count; /* +0x20 */
    uint8_t   pad_24[4];
    uint8_t   mutex_28[0x50]; /* +0x28 MSVC mutex (lock 0x14095e8d0 / unlock 0x14095e8f4) */
    void     *stack_ptrs[16]; /* +0x78 inline push stack */
    uint32_t  stack_count; /* +0xf8 */
}; /* >=0xfc bytes; embedded at owner+0x1a0 */
/* Level-B overlay sections (builder calls 1acaa0/1acbd0 x58 after ring names). */
struct h_timed_section_level_item {
    uint8_t  pad_00[0x10];
    void    *str_a_bytes; /* +0x10 */
    uint32_t str_a_len;   /* +0x18 */
    uint32_t str_a_cap;   /* +0x1c */
    uint8_t  pad_20[0x10];
    void    *str_b_bytes; /* +0x30 */
    uint32_t str_b_len;   /* +0x38 (also set to literal 4 by 1acaa0 tag path) */
    uint32_t str_b_cap;   /* +0x3c */
}; /* 0x40 bytes */
struct h_timed_section_level_section {
    struct h_timed_section_level_item *items; /* +0x00 */
    uint32_t item_count;  /* +0x08 */
}; /* stride 0x58 in array at ring+0x18 (remaining +0x10..0x57 unconfirmed) */

/* Frustum plane + AABB used by [G] Cull section in simulation_render_submit_core.
   Planes: camera_compute_frustum_planes @0x1402fa570 writes 6 at stride 0x18.
   AABB: subctx ([ctx+0xe60], 0x988 obj) +0x8a8, tested by plane_vs_aabb_outside_test @0x140186ab0. */
struct h_frustum_plane {
    double  d;       /* +0x00 plane constant (dot(n,p) compared vs d) */
    float   n[3];    /* +0x08 normal (normalized) */
};
struct h_aabb_d {
    double  lo[3];   /* +0x00 min xyz */
    double  hi[3];   /* +0x18 max xyz (selected when normal comp > 0) */
};

struct h_camera_basis_fields {
    float base_x;    /* this+0x248 */
    float base_y;    /* this+0x24c */
    float base_z;    /* this+0x250 */
    float negY_x;    /* this+0x254 coeff of trig*(-in_y) */
    float negY_y;    /* this+0x258 */
    float negY_z;    /* this+0x25c */
    float posX_x;    /* this+0x260 coeff of trig*(in_x) */
    float posX_y;    /* this+0x264 */
    float posX_z;    /* this+0x268 */
    float angle_278; /* this+0x278 half-angle input to trig helper 0x1409dbcb0 (*0.5f) */
};

/* 0x988-byte render context (ctor render_context988_ctor @0x1406e8bc0, dtor
   @0x1406e9430). Instances: embedded at render-context owner+0x00, heap subctx
   at owner+0xe60 (second instance, built in scene_traversal_context_build
   @0x14074c470), and stack instances in overlays. Consumed as r8 (rbx inside)
   by simulation_camera_render_prepare @0x1406d3860 and as arg3 of
   render_submit_pass. Evidence: objdump_6e8bc0.txt (defaults), PROGRESS-H
   23:27 entry (owner ctor 0x140794b90 window, prepare ring table). */
struct h_render_context988_ring_hdr {
    void    *buckets;   /* +0x00 element array base */
    uint32_t capacity;  /* +0x08 ring divisor (divl per element in prepare) */
    uint32_t start;     /* +0x0c */
    uint32_t count;     /* +0x10 */
}; /* headers at ctx+0x138..0x580 (23 prepare rings + 4 funnel-only rings at +0x318/+0x330/+0x348/+0x378 not in prepare) */
struct h_render_context988 {
    uint8_t  pad_00[0x5e8];
    double   matrix_5e8[16]; /* +0x5e8 16 qwords copied to stack camera+8 in sim core 2nd pass (@0x1407b06d0/@0x1407b0a20 loops) */
    uint8_t  pad_668[0x80];
    float    field_6e8;      /* +0x6e8 -> cam+0x218 before build_basis_from_matrix (subctx camera height/offset?) */
    uint8_t  pad_6ec[0x188];
    float    field_874;      /* +0x874 = 1.0f in ctor */
    float    field_878;      /* +0x878 = 3.0f in ctor */
    uint8_t  pad_87c;
    uint8_t  pad_87d[3];
    float    field_880;      /* +0x880 = 0.1f in ctor (movq imm32 0x3dcccccd; +0x884 = 0.0) */
    uint8_t  pad_884[4];
    float    field_888;      /* +0x888 = 0.8f in ctor */
    float    field_88c;      /* +0x88c = 1.0f in ctor */
    int32_t  field_890;      /* +0x890 = -1 in ctor */
    float    field_894;      /* +0x894 = 1.0f */
    float    field_898;      /* +0x898 = 1.0f */
    float    field_89c;      /* +0x89c = 1.0f ctor; sim core sets subctx+0x89c=1.0f @0x1407b09c5 before 2nd submit; read as uniform scale in funnel @0x1406de16f */
    uint8_t  own_scale_flag; /* +0x8a0 ctor 0; subctx builder sets 1 @0x14074d63e. prepare scale select + sim [G] Cull AABB-test gate */
    uint8_t  pad_8a1[3];
    float    own_scale;      /* +0x8a4 ctor 1.0f; subctx = src[+0x10c]/src[+0x110] @0x14074d64c; used when own_scale_flag */
    struct h_aabb_d aabb_8a8; /* +0x8a8..+0x8d7 six doubles; subctx filled from src+0x118 in 0x14074c470 */
    uint32_t tested_count;   /* +0x8d8 incl per element in prepare; never reset in prepare (ctor zeroes) */
    uint32_t visible_count;  /* +0x8dc += flag per element in prepare */
    float    field_8e0;      /* +0x8e0 = 8000.0f in ctor */
    float    quality_8e4;    /* +0x8e4 = 1.0f ctor; compared vs 1.0/0.99 in render_submit_pass (see h_render_context_partial) */
    uint8_t  pad_8e8[0x48];
    struct h_aabb_d union_aabb_930; /* +0x930 reset to +-DBL_MAX-ish each prepare tail, expanded from passing point-ring elements */
    uint8_t  union_any;      /* +0x960 set 1 by prepare tail when any point-ring element passes */
    uint8_t  pad_961[0x27];
}; /* 0x988 bytes */
/* Owner object (0xee0 bytes; ctor 0x140794b90 = B render_context_init): ctx988
   embedded at +0x00, second subobject at +0x988 (ctor 0x14074efd0(this+0x988)),
   subctx ptr at +0xe60 (zeroed by ctor; replaced/destroyed by 0x14074c470 and
   0x14089e2d0 per SYMBOLS-B), inline rings at +0xe68/+0xe80 zeroed by ctor. */
struct h_render_context_owner_partial {
    struct h_render_context988 ctx;       /* +0x000..+0x987 */
    uint8_t  sub_988[0x4d8];               /* +0x988..+0xe5f second subobject (layout beyond +0xe60 unconfirmed) */
    struct h_render_context988 *subctx;   /* +0xe60 */
};

/* Funnel ring element (render_submit_draw_with_program_state 0x1406de000 blocks;
   rings at ctx988 buckets +0x318 stride 0xc8, +0x330 stride 0xd8, +0x348 stride 0xe0,
   +0x378 stride 0xe0 (x2 blocks), +0x390 stride 0xc8 last block has NO plane test).
   Evidence: objdump_6de000.txt fetch/test/draw sequences. Producer of +0xc0/+0xc1/+0xc2
   NOT found this session (bounded: no byte stores in mode fills 0x1406a2380/0x14074e020
   dumps; traversal +0xc0 sites are scene-object fields, different struct). */
struct h_funnel_element_partial {
    void    *field_00;      /* +0x00 derefed [rax] -> [+8] geometry/program ptr tested non-null before draw */
    int32_t  field_08;      /* +0x08 passed as r8d to draw helpers (92b1f0/92b630/6796c0) */
    int32_t  field_0c;      /* +0x0c count override: if 0 use [geo+0x5c] (mesh_draw_textured pattern) */
    double   matrix_10[9];  /* +0x10.. matrix doubles fed to 0x1401e7ec0 with [+0x50] */
    uint8_t  pad_58[0x38];
    struct h_aabb_d aabb_90; /* +0x90 AABB tested vs 6 planes (0x140186ab0) in 5 of 6 blocks */
    uint8_t  flag_c0;       /* +0xc0 byte; funnel BLOCK1 compares +0xc2 first, +0xc0 not read in funnel */
    uint8_t  mode_c1;       /* +0xc1 != 0 -> glCullFace(GL_FRONT 0x404) before draw, glCullFace(GL_BACK 0x405) after */
    uint8_t  mode_c2;       /* +0xc2 block1 only: !=0 and funnel arg10 byte==0 -> skip element without plane test */
    uint8_t  pad_c3[5];
    void    *field_c8;      /* +0xc8 ptr, [+8] passed as stack arg to draw helpers */
    uint8_t  pad_d0[4];
    int32_t  field_d4;      /* +0xd4 stack arg */
    int32_t  field_d8;      /* +0xd8 index base + arg9 -> table lookup @0x1406de49f (block3) / stack arg */
    int32_t  field_dc;      /* +0xdc added to funnel arg9 int @0x1406de477 (block3) */
}; /* strides 0xc8..0xe0 per ring; fields beyond +0xc8 only in some blocks */
/* ctx988 containers NOT flagged by prepare but flag-gated in dispatcher by producer byte:
   buckets +0x1c8 (cmp +0xc0 @0x1406d7afc), +0x210 (@0x1406d7e7c), +0x528 (cmp +0x118 @0x1406d82ec).
   Prepare ring at buckets +0x450 DOES exist (divl cap+0x458 @0x1406d3f29, buckets add @0x1406d3f36,
   flag store elem+0x7c @0x1406d3fef) - prior "stack-AABB variant" header resolved. */

/* Producer census (2026-12-09): ctx988 rings are filled by per-ring push fns in
   0x14067xxxx (traversal/editor/character-editor callers) plus direct calls from
   editor build 0x1407e0530. Every flag-gated element starts visible=1 from its
   elem-init helper; prepare (sim only, sole caller sim core) overwrites with the
   frustum result for its 23 rings + ring450. Funnel rings (318/330/348/378/390)
   ignore +0xc0 and live-retest in the funnel. Ring330 (buckets+0x330/cap+0x338/
   start+0x33c/count+0x340, stride 0xd8) has NO located producer (2026-12-09
   bounded negative, see PROGRESS-H): binary-wide lea/add-imm 0x330 scan (62 fns,
   all non-producer), imul $0xd8 scan (only prepare/funnel/wrappers/resizers),
   E8+E9 caller sets of both d8 wrappers (8b0160<-4c8/4e0 fns, 8b02c0<-468 fn)
   and d8 grow 8e4170 closed, no qword/vtable pointers to wrappers. Reserve
   sizes it only when source count [holder+0x80] > cap (@0x140670761-7ad) and
   dtor frees it only if cap!=0 (@0x1406e98a3), consistent with count staying 0;
   funnel block2 (@0x1406de27c-356) is then a no-op loop. Indirect computed-
   pointer writer not excluded by these scans. Ring468 element has NO AABB/visibility flag:
   3 matrices at +0x10/+0x50/+0x90, mode bytes +0xd0/+0xd1 (fn 0x140676ac0). */
struct h_ctx988_ring_producer {
    uint32_t buckets_off;    /* ctx988 offset of ring header (buckets@+0, cap@+8, start@+0xc, count@+0x10) */
    uint32_t stride;         /* element stride (imul imm in push fn / wrapper) */
    uint32_t aabb_off;       /* AABB doubles offset in element (0x90 for most, 0x80 ring510/528 init layout, 0x340 ring570, 0x38 ring498, 0x58 ring4b0) */
    uint32_t flag_off;       /* visibility flag offset (0xc0 most, 0x118 rings 510/528, 0x370 ring570, 0x80 ring3f0, 0x68 ring498, 0x88 ring4b0, 0x7c ring450) */
    void *push_fn;           /* 0x14067xxxx constructor (or 0x1408bxxxx wrapper for 4c8/4e0 via 671740/671940) */
    void *elem_init;         /* 0x1408b03f0 (c8/e0), 0x1408b0700 (e8+), 0x1408b0060 (118/138), 0x1408afeb0 (570), or inline in push fn */
}; /* producer default: flag byte = 1 in all mapped cases above */

/* Menu-state ctx lifecycle (2026-12-09): c_application_state_menu::virtual_56
   0x140840690 ctor's a STACK ctx988 @rsp+0x50 every frame (0x1406e8bc0), fills it
   via menu_render_populate_context988 0x1406cd0b0 (sole caller), submits via
   render_submit_pass, then dtors it (0x1406e9430) - ring bucket allocations made
   by first pushes are freed the same frame. No prepare, no +0x68/+0x88 reads. */

/* Editor-build element consumed by render_push_elements_frustum_gated
   0x140830bc0: array at [holder+8], stride 0x48 (lea i*9<<3), count [holder2+0x10]. */
struct h_editor_build_elem_partial {
    uint8_t  pad_00[0x10];
    double   box_10[6];     /* +0x10 local box (6 doubles) -> AABB via 0x140185020(rdx=arg6 xform) */
    uint8_t  pad_40[0x10];  /* +0x28..+0x3f */
    uint16_t type_40;       /* +0x40 u16: 0->ring168, 1->ring228+ring318(c1=1), 3->ring270(+xmm gate)+ring318, other->ring318 group only per fn branches */
    uint8_t  pad_42[6];
}; /* stride 0x48 */

/* Scenegraph node consumed by scenegraph_frustum_collect_visible 0x1408e7bd0
   (traversal collect @0x1406c8a75 root = [0x14017b3b0 result]+0x840) and destroyed
   by scenegraph_node_destroy_recursive 0x1408e7d30 (node alloc/free size 0x98). */
struct h_scenegraph_node_98 {
    double   aabb_00[6];     /* +0x00 node AABB doubles (min xyz @+0/+8/+0x10, max @+0x18/+0x20/+0x28); tested as rcx in 0x140186ab0 */
    uint8_t  pad_30[8];      /* +0x30 */
    void    *child_38[8];    /* +0x38 non-null children recursed in order */
    void    *ring78_buckets; /* +0x78 ptr-ring header: buckets */
    uint32_t ring78_cap;     /* +0x80 */
    uint32_t ring78_start;   /* +0x84 */
    uint32_t ring78_count;   /* +0x88 */
    uint8_t  flag_90;        /* +0x90 set to 1 by destroy on parent @0x1408e7dc3 */
    uint8_t  pad_91[7];
}; /* size 0x98 */

/* Planes container passed as r8 to 0x1408e7bd0 (traversal: rbp+0xd0). */
struct h_planes_container {
    void    *planes;         /* +0x00 array of 0x18-stride planes {double d; float n[3]} */
    uint32_t count;          /* +0x08 plane count; 0 = test skipped entirely (@0x1408e7bf4 je c20) */
    uint32_t pad_0c;
};

/* Character-editor inner element for character_editor_element_push_frustum_gated
   0x140830ef0: stride 0x60 (lea idx*3 shl 5). Same inner-loop shape as tile fn
   0x1406e8360 over header [owner+0x540] stride-0x58 ring. */
struct h_char_build_elem_60 {
    void    *ptr_00;         /* +0x00 pushed to ring360 (unconditional) / ring1b0 gated / ring318 convergence */
    uint8_t  pad_08[8];
    void    *ptr_10;         /* +0x10 non-null -> also ring228 push (rdx=owner+0x3b8) */
    uint8_t  pad_18[8];
    void    *ptr_20;         /* +0x20 non-null -> also ring258 push (rdx=owner+0x3b8) */
    uint8_t  pad_28[8];
    double   box_30[6];      /* +0x30 local box -> AABB via 0x140185020 */
}; /* stride 0x60 */

/* Video settings block (2026-12-09): embedded at owner+0x1c8 in the apply fns
   0x1406f3870/0x1406f3d40 (r9 = block ptr there) and read by the settings
   serializer 0x1407acc30 as [owner+0x1c8] bit1 (vsync) @0x1407ad52a.
   Offsets below are block-relative (block base = owner+0x1c8). */
struct pw_h_video_settings_block {
    uint8_t  flags_00;      /* +0x00 bit1 (2) = VSync on (testb $2 in apply fns @0x1406f3897/0x1406f3d6f, formatter, serializer) */
    uint8_t  pad_01[0x1b];
    uint32_t int_1c;        /* +0x1c formatted with "%u" @0x140b915f8 by summary formatter 0x1408367b0 (via [r13+0x1c]) */
    uint8_t  pad_20[0x0c];
    uint32_t triple_2c;     /* +0x2c..+0x34 int triple compared for change in apply fns (owner+0x1f4/+0x1f8/+0x1fc); +0x34 = window-mode enum in formatter (1 -> " fullscreen", else " windowed") */
    uint32_t triple_30;
    uint32_t window_mode_34;
    uint8_t  pad_38[0x4c];
    uint32_t set70_84;      /* +0x84/+0x88/+0x8c written 0x46 (70) at 0x1406f3d40 exit @0x1406f4037-54 */
    uint32_t set70_88;
    uint32_t set70_8c;
}; /* apply fns copy 0x40 bytes from owner+0x120 over block+0x00 between their two vsync reads */

/* Inner app object (app+0x13d0) fields touched by application_frame_loop_and_present
   0x1408e08d0 (rsi) and window object (GLFW _GLFWwindow) fields. */
struct pw_h_inner_app_frame_fields {
    uint8_t  pad_00[0x10];
    uint32_t transition_pending_10; /* +0x10 nonzero -> mode-reset block @0x1408e1113 (sets +0x9a50=0 at exit) */
    uint8_t  pad_14[0x9a20 - 0x14];
    void    *prev_state_9a20;       /* +0x9a20 */
    void    *slot_9a28;             /* +0x9a28 */
    void    *cur_state_9a30;        /* +0x9a30 current app-state obj (vtable slots +0x28 update, +0x30 post-update, +0x38 render) */
    void    *obj_9a38;              /* +0x9a38 0xf0-byte obj (recreated in transition block) */
    void    *obj_9a40;              /* +0x9a40 0xd0-byte obj */
    void    *obj_9a48;              /* +0x9a48 0xd0-byte obj, mode2 arm */
    int32_t  mode_9a50;             /* +0x9a50 lifecycle mode 0..4 (writers: frame loop arms, 0x1408ef6f0 sets 2, init region 0x14089c3d0) */
    uint32_t deadline_ms_9a54;      /* +0x9a54 16ms-tick deadline vs time_ms 0x140174e40; writers: frame loop only + init @0x14089c460 */
};
struct pw_h_glfw_window_fields {
    uint8_t  pad_00[0x40];
    void    *context_40;            /* +0x40 nonzero after context creation (glfwSwapInterval branch @0x1400907e4) */
    uint8_t  pad_48[0x1f8 - 0x48];
    uint32_t has_context_1f8;       /* +0x1f8 zero-check before swap call [win+0x248] @0x1408e10ea */
    uint8_t  pad_1fc[0x248 - 0x1fc];
    void    *swap_buffers_fn_248;   /* +0x248 platform swap fn ptr (call *0x248(%rax) @0x1408e1109; stored at creation lea 0x140090740 @0x140091385) */
    void    *swap_interval_fn_250;  /* +0x250 platform swap-interval fn ptr = glfwSwapInterval impl 0x1400907d0 (lea @0x140091393, store @0x14009139d) */
    uint8_t  pad_258[0x18];
    void    *hdc_270;               /* +0x270 HDC passed to SwapBuffers IAT @0x1400907bd */
    uint8_t  pad_278[8];
    int32_t  swap_interval_280;     /* +0x280 stored interval (only writer glfwSwapInterval @0x1400907e9; read in platform swap @0x14009078d) */
};

/* Outer c_application object fields used by mode forwarders @0x14089c920-cbc0
   (slots +0x00..+0x38 of vtables 0x140b18980 / 0x140b98360) and slot48 toggles. */
struct pw_h_outer_application_fields {
    uint8_t  pad_00[0x9978];
    void    *toggle_obj_9978;       /* +0x9978 byte+0x24 toggled by forward_slot48 (code 0x30) when +0x9988==0 */
    void    *obj_9980;              /* +0x9980 second toggle target path (this+8 base) */
    uint8_t  flag_9988;             /* +0x9988 set to (r9d==1) by forward_slot48 when code_r8d==0x62 @0x14089cb27 */
    uint8_t  pad_9989[0x9a10 - 0x9989];
    void    *toggle_obj_9a10;       /* +0x9a10 byte+0x24 toggled when +0x9988!=0 */
    uint8_t  pad_9a18[0x9a20 - 0x9a18];
    void    *prev_state_9a20;       /* +0x9a20 forward target when mode not in {2,3} */
    void    *slot_9a28;             /* +0x9a28 */
    void    *cur_state_9a30;        /* +0x9a30 forward target when mode in {2,3} (mode read [this+0x9a50]-2<=1) */
};

/* Params object (r9) consumed by scene_load_build_and_finalize 0x140741cf0;
   caller 0x1407a3004 passes r9=[rbp+0x2ed8] from game_state_simulation_update. */
struct pw_h_scene_load_params {
    uint8_t  pad_00[0x1dc];
    uint32_t dist_mode_1dc;         /* +0x1dc selects near/far double pair written to scene+0xbadb8/c0: 1:(-1,500) 2:(500,1000) 3:(1000,1500) else (500,1000) */
    uint32_t field_1e0;             /* +0x1e0 copied to [scene+0x4998] */
    uint32_t field_1e4;             /* +0x1e4 copied to [wrapper+0xc0c] */
    uint8_t  pad_1e8[0x220 - 0x1e8];
    uint32_t count_220;             /* +0x220 nonzero gates 5eb350/5eb6a0 branches and the found-byte test at head */
    uint32_t result_228;            /* +0x228 written from [[wrapper]+0x6478] when scene.xml exists; copied to scene+0xbaed0/+0x498c */
    uint8_t  pad_22c[2];
    uint8_t  add_22e;               /* +0x22e if set: [scene+0xbbb28]+=1000000, [scene+0xbbb2c]+=1000, call 7784f0 */
    uint8_t  pad_22f[4];
    uint8_t  flag_233;              /* +0x233 if set: [wrapper+0xbce]=1 */
    uint8_t  pad_234[0x4ec0 - 0x234];
    uint64_t field_4ec0;            /* +0x4ec0 read at entry, stored to stack [rsp+0x20] @0x140741d21-28 (use untraced) */
};

/* Steam CallResult async job struct (2026-12-09): base = subobject+0x48 passed as
   rcx to steam_callresult_job_submit 0x1401f7560; for the scene-load mission job
   base = scene+0xbb518, so token at +0x38 is scene+0xbb550 (the sentinel polled
   by scene_load_build_and_finalize @0x140742078). Singleton interface object is
   *[0x140cc5690] via SteamInternal_ContextInit IAT 0x140a97be8 (vtable slots
   +0x00 submit, +0x20 poll/result, +0x98 cancel, +0xa0 attach). */
struct pw_h_steam_callresult_job {
    void    *user_callback;   /* +0x00 fn ptr stored @0x1401f758e (e.g. mission_async_completion_callback 0x1405d7100); called inline on sync-complete @0x1401f76fe */
    void    *owner;           /* +0x08 r9 arg stored @0x1401f7591 (subobject base, e.g. scene+0xbb4d0) */
    uint8_t  callback_base[0x10]; /* +0x10 CCallbackBase subobject passed to SteamAPI_RegisterCallResult @0x1401f776d */
    void    *result_or_handle; /* +0x20 stored @0x1401f7753 from singleton vtable+0x20 call result */
    void    *self_28;         /* +0x28 = base stored @0x1401f7757 */
    void    *run_fn_30;       /* +0x30 = steam_callresult_job_on_complete 0x1401f7320 @0x1401f7762 */
    int64_t  token_38;        /* +0x38 submit token; -1 = idle (stored @0x1401f7639, reset @0x1401f76db / on-complete @0x1401f74ee) */
};

/* Render-state shader descriptor slots (2026-12-09 census, scratch/scan_h25.txt):
   88 slots in h_render_state_partial (+0x60..+0x2618): 83 built by builder calls
   from render_state_init_and_mark_dirty 0x1406d16c0 (slot lea %r13 + call builder)
   plus 5 built inline in init. Builder layout: [slot+8]=program res (from lookup
   0x1401b2db0(mgr,5,name)), [slot+0x10..]=attrib/uniform holder ptrs appended into
   [res+0x460]/[res+0x58]. Inline layout is prog-at-slot: depth_fullscreen prog
   @+0x300 (base +0x2f8), bloom_filter @+0x1320 (base +0x1318), light_omni_heatmap
   @+0x1b00 (base +0x1af8), light_spot_volume_composite prog @+0x1d38 (base +0x1d30),
   downsample prog @+0x1e30 (base +0x1e28) — base = prog-8 matches builder layout;
   dispatcher lea bases +0x2f8/+0x1318/+0x1af8/+0x1d30 confirm. Consumers: main
   dispatcher body (r13 lea, most slots), funnel 0x1406de000 (r13, cheap depth set
   +0x2500/+0x2528/+0x2560/+0x2588-subfields/+0x25f8-subfields@[+0x2600/+0x2618]),
   chunk fns 0x1406ddc20 (ocean +0x320), 0x1406deae0 (gaussian +0x1348/1398/13e8/1438
   via %rbp=rcx), 0x1406dee00 (downsample prog +0x1e30 via %rbp=rcx).
   NO consumer found (candidate dead, bounded — see PROGRESS-H 2026-12-09 entry):
   +0x1f8 depth_anim (full, builder 0x140679540 r8b=1), +0x2a0 depth_animated_vertices
   (full, 0x140679eb0 r8b=1), +0x2d0 depth_instanced (full, 0x140679d80 r8b=1),
   +0xdf0 opaque_textured (0x140684910), +0x2028 underwater_plant (0x140691730),
   +0x2100 white_noise (0x140692860). Same builders also build copies into other
   objects (helper 0x1406d2790, descriptor fn 0x1406df570) — those copies' consumers
   were not traced this session and are separate from the render-state slots above. */
struct pw_h_render_state_descriptor_slot {
    void    *field_00;       /* +0x00 builder slots: first holder/zero-field (inline slots: prog-8 base -> this field is prior slot tail, e.g. depth_fullscreen base +0x2f8 field_00 overlaps prev slot gap) */
    void    *program_res;    /* +0x08 mm_resource_program* from 0x1401b2db0 lookup (inline: at slot_abs = base+8) */
    void    *holders[32];    /* +0x10.. attrib ([res+0x460] array) and uniform ([res+0x58] array) holder ptrs; count varies (ocean 32, ssao_blur 4) */
};

/* H session 2026-12-09 02:15: upload + program layouts (evidence in scratch/objdump_geom24.txt, objdump_prog8.txt). */
struct pw_h_mm_resource_geometry_partial {
    void    *data_ptr;          /* +0x28 vertex staging data ptr (freed after upload) */
    uint32_t vertex_count;      /* +0x30 vertex staging size/count gate (freed when nonzero) */
    void    *index_data_ptr;    /* +0x38 index staging data ptr */
    uint32_t index_count;       /* +0x40 index staging size/count gate */
    uint32_t width_cached;      /* +0x48 current width (cached compare lhs) */
    uint32_t height_cached;     /* +0x4c current height (cached compare lhs) */
    uint32_t width_prev;        /* +0x54 cached/previous width */
    uint32_t height_prev;       /* +0x58 cached/previous height */
    uint32_t binding_target;    /* +0x60 GL buffer object bound as GL_ARRAY_BUFFER (0x8892) / ELEMENT_ARRAY_BUFFER (0x8893) */
};
struct pw_h_mm_resource_program_partial {
    uint32_t program_id;        /* +0x50 glCreateProgram result */
    uint32_t vertex_shader_id;  /* +0x44 attached shader id (vertex, if [this+0x40]!=0) */
    uint32_t geometry_shader_id;/* +0x48 attached shader id (geometry) */
    uint32_t fragment_shader_id;/* +0x4c attached shader id (fragment) */
    uint32_t frag_data_count;   /* +0x560 count of glBindFragDataLocation entries */
    uint32_t uniform_holder_count; /* +0x458 count of glGetUniformLocation entries */
    uint32_t attrib_holder_count;  /* +0x4e0 count of attrib location entries */
};

/* mm_resource_geometry vtable + factory (2026-12-09, evidence: scratch/objdump_geom24.txt,
   objdump_1b2d67.txt windows, PE qword scan). Vtable @0x140b16ac0 (COL 0x140bf5498,
   TD ".?AUmm_resource_geometry@@" RVA 0xcd9048): 4 slots. Factory
   mm_resource_geometry_factory_get_or_create @0x1401b2d10 (0x97b, pdata ..2da7) is the
   sole store of this vtable (lea @0x1401b2d67); allocs 0x68 zeroed, [obj+8] refcount++,
   pool push owner+0x180. Upload dispatch is virtual slot +0x18 ONLY (zero E8/E9 callers
   of 0x1401afbf0; single qword ref is the vtable slot itself @0x140b16ad8). */
struct pw_h_mm_resource_geometry_vtable {
    void *scalar_deleting_dtor; /* +0x00 0x1401b1800: frees staging, base vtable 0x140b5b2c8 restore, free 0x68 if (flags&1) */
    void *gen_buffers;          /* +0x08 0x1401afb40: glGenBuffers(1,&[this+0x60]/[this+0x64]) */
    void *delete_buffers;       /* +0x10 0x1401afb80: glDeleteBuffers x2, zero [this+0x60] */
    void *upload_if_changed;    /* +0x18 0x1401afbf0: dirty-checked glBufferData/glBufferSubData, usage 0x88e4 */
};

/* Resource-manager owner struct (2026-12-09, evidence: scratch/objdump_1b1b60.txt,
   objdump_1b20d0.txt, objdump_1b1850.txt, frameloop windows). Two list families:
   intrusive doubly-linked lists (head/tail ptrs + count dword) consumed by slot+0x8
   callback drains, and stack lists (head ptr only + count dword) consumed by slot+0x10
   release drains. Count is always the dword immediately after the head pair. */
struct pw_h_intrusive_list {
    void    *head;      /* +0x00 first elem (elem+0x10=prev, elem+0x18=next) */
    void    *tail;      /* +0x08 last elem */
    uint32_t count;     /* +0x10 entries drained (decl per pop) */
    uint32_t pad_14;    /* +0x14 */
};
struct pw_h_stack_list {
    void    *head;      /* +0x00 stack top (pop-front via 0x1401ad1a0) */
    void    *pad_08;    /* +0x08 */
    uint32_t count;     /* +0x10: proven by every drain site (head+0xf0<->count+0x100, head+0x30<->count+0x40, head+0x90<->count+0xa0, ... catch-up loop increments count field itself) */
};
/* Owner (manager) absolute offsets proven by drain bodies:
   intrusive lists (slot+0x8 + unlink drains at 0x1401b1b60/0x1401b20d0):
     head+0xc0 tail+0xc8 count+0xd0 | head+0x00 tail+0x08 count+0x10 |
     head+0x60 tail+0x68 count+0x70 | head+0x120 tail+0x128 count+0x130 |
     head+0x180 tail+0x188 count+0x190 | head+0x1e0 tail+0x1e8 count+0x1f0 |
     head+0x288 tail+0x290 count+0x298 (only 1b1b60)
   stack lists (slot+0x10 release drains):
     head+0xf0 count+0x100 | head+0x30 count+0x40 | head+0x90 count+0xa0 |
     head+0x150 count+0x160 | head+0x1b0 count+0x1c0 | head+0x210 count+0x220 |
     head+0x2b8 count+0x2c8 (only pump 1b19f0)
   promise ring @+0x240 (buckets+0x240 cap+0x248 start+0x24c count+0x250;
     advance reads count+0x10 relative to ring base, step reads count+0x40).
   pointer rings with slot+0x18 upload dispatch (only 1b20d0 tail):
     buckets+0x228 cap+0x230 start+0x234 count+0x238 |
     buckets+0x168 cap+0x170 start+0x174 count+0x178 |
     buckets+0x1c8 cap+0x1d0 start+0x1d4 count+0x1d8.
   Geometry objects pool at owner+0x180 (factory push) — inside intrusive list
   head+0x180 family, consistent with slot+0x8 callback + slot+0x18 upload sharing
   the same element type. */

/* Resource-manager list helpers + promise/upload rings (2026-12-09, evidence:
   scratch/objdump_1ad130.txt, objdump_261250.txt, objdump_1ba790.txt, objdump_1b1510.txt).
   0x1401ad130 (98b, no pdata): splice-append elem (unlink from current list via
   elem+0x10/+0x18, link at tail, elem+0x20=owner list ptr, count++).
   0x1401ad1a0 (94b): unlink + zero links + count-- + tail-jmp slot+0x00(1).
   Both take rcx=list head struct (head+0/tail+8/count+0x10), rdx=elem.
   Sorted ptr rings (insert_unique 0x1408bce20 / erase 0x1408d7ef0):
   {buckets+0, cap+8, start+0xc, count+0x10} with binary-search insert.
   Upload rings in drain 0x1401b20d0 tail (+0x228/+0x168/+0x1c8): plain ptr rings
   (no search), slot+0x18(rcx-only) dispatch, freed after drain.
   GEOMETRY ring proven: owner+0x1c8 (sorted insert at 0x140261bf6/c4c in
   geometry_resource_build_and_register_upload, owner=[r13+8]).
   TEXTURE-consumer ring: 0x1401ba790 computes rsi=lea [rdx+0x180] (rdx=arg2
   stored to rdi @0x1401ba7ab) then inserts into lea [rsi+0x48] = arg2+0x1c8,
   and erases from set fields at [rsi+0x48..] via 0x1408d7ef0. Geometry
   consumer 0x1402618e0 inserts into lea [[r13+8]+0x1c8]. Both are absolute
   +0x1c8 from their respective holder objects; whether arg2-of-1ba790 and
   [r13+8]-of-2618e0 are the same owner object is UNPROVEN (different call
   clusters). Recorded as two sorted-ring sites sharing helper 0x1408bce20,
   same-owner question open.
   Promise ring @manager+0x240 elements: mm_resource_texture (vtable
   0x140baddb8: slot0 0x1401add20, slot8 0x1401ad350 load, slot10 0x1401ad650
   release, slot18 0x14008fce0 stub). Geometry promise participation unproven. */
struct pw_h_sorted_ptr_ring {
    void    *buckets;   /* +0x00 */
    uint32_t cap;       /* +0x08 (pow2, min 0x20) */
    uint32_t start;     /* +0x0c */
    uint32_t count;     /* +0x10 */
};
struct pw_h_mm_resource_texture_partial {
    uint32_t refcount;      /* +0x08 via global counter singleton */
    uint32_t size_bytes;    /* +0x0c (counter - at release) */
    void    *image_subobj;  /* +0x30 (0x28 bytes) */
    int32_t  key_type;      /* +0x38 */
    char    *name_buf;      /* +0x40 (str16 bytes) */
    uint32_t name_len;      /* +0x48 */
    uint32_t tex_id;        /* +0x28 glGenTextures/glDeleteTextures id */
    uint32_t dim_w;         /* +0x60 */
    uint32_t dim_h;         /* +0x64 */
};

/* Upload rings + promise-ring correction (2026-12-09 14:46, evidence:
   scratch/scan_h33.txt, objdump_1ad6d0_upload.txt, objdump_1ad350_range.txt,
   objdump_8d2320.txt, objdump_1b20d0_upload.txt).
   Sorted-insert census (helper 0x1408bce20, 45 sites / 30 fns):
     owner+0x1c8 (geometry, proven): 0x1402618e0 x2, 0x1401ba790 x2,
       0x1401de740 x2, 0x1401e0f70 x2, 0x1401e3ac0 x2, 0x1401e3df0 x2,
       0x140246fd0 x2, 0x140250ac0 x2, 0x14020f61a, 0x14020f68a,
       0x140837da0 x2, 0x1408386d0 x2, 0x140838e30 x2.
     owner+0x168 (sorted, NOT geometry): 0x1401d51b0, 0x1401d5c20,
       0x1401d60c0, 0x140243d50, 0x140244640, 0x14024bbb0, 0x14063dac0,
       0x140795745, 0x1405c1c90 x5, 0x1408d5b20, 0x14027dfd0.
       All sites: rcx = [holder+8] + 0x168 (add $0x168), rdx = element
       ([holder+0x60] or [rbx+0xc0] or texture field). Owner = dram
       manager at arg2+8 (same owner object as drain rcx). Element type
       unidentified: mm_resource_buffer vtable 0x140b10b30 slot+0x18 =
       stub 0x14008fce0; c_resource_object_* deferred wrappers have 2-slot
       vtables (slot+0x18 = string bytes, not dispatchable). +0x168
       elements therefore have a derived/other vtable with real slot+0x18.
     owner+0x228: NO sorted-insert site. Generic grow-push sites exist
       (51 with owner+0x228 lea/add in preceding 0x120 bytes, e.g.
       0x140352d00 building 0x228/0x248/0x288/0x2c0/0x2f8 sub-object
       address pushes into a local ring - objdump_352d00_228grow.txt) but
       none proven to write the DRAIN-STYLE header {buckets+0x228/
       cap+0x230/start+0x234/count+0x238} of a drain owner. Bounded
       negative: no producer for drain ring +0x228 located by lea/add,
       sorted-insert, or grow-window scans.
   Promise-ring correction: 0x1401ad4a0 texture_image_object_build_pixels
   (12 E8 callers, zero qword/lea refs) is NOT slot+0x20. Promise elements
   (advance 0x1401b1880 slot+0x20 / step 0x1401b1920 slot+0x28) remain a
   derived type with >=6 slots; textures enter only via slot+0x08
   intrusive callback + slot+0x10 release. 0x1408d2320 = generic
   ptr_ring_pop_front (wrap-aware, shrink cap/2). */

/* mm_resource_buffer family + c_resource_object_* containers (2026-12-09 14:50,
   evidence: scratch/scan_h37.txt, objdump_8d8520_bufupload.txt,
   objdump_8d80b0_cluster.txt, objdump_20f080_deferred.txt).
   Base mm_resource_buffer vtable 0x140b10b30 (TD .?AUmm_resource_buffer@@):
   slot+0x00 0x1401af8f0 scalar-deleting dtor (stores base vt 0x140b5b2c8, free 0x28),
   slots +0x08/+0x10/+0x18 = stub 0x14008fce0 (PA prior negative was base-only).
   Derived (all slot+0x08=gen, +0x10=release, +0x18=upload; gen/release bodies
   0x1408d8600/0x1408d81e0/0x1408d83f0 and 0x1408d8190 shared):
     vertex (vt 0x140b107f0, dtor 0x1401af9b0): upload 0x1408d8520 target 0x8892
     type@$0IIJC@@ (vt 0x140ba7d80, dtor 0x1408de930): same upload 0x1408d8520
     vertex_type<Umm_vf_pos/pos_clr/pos_uv/pos_uv_clr/pos_clr_normal>
       (vt 0x140b95108/0x140b644a8/0x140b61548/0x140b0bf98/0x140b01b28,
        dtor 0x1408de780): same upload 0x1408d8520
     instance (vt 0x140b079f0, dtor 0x1401afad0): upload 0x1408d80b0 target 0x8a11
     type@$0IKBB@@ (vt 0x140b6a688, dtor 0x1408de850): same 0x1408d80b0
     index (vt 0x140b0a120, dtor 0x1401afa60): upload 0x1408d8310 target 0x8893
     type@$0IIJD@@ (vt 0x140b79d40, dtor 0x1408de8c0): same 0x1408d8310
   Object layout (from ctor 0x1401af930 + upload/gen/release bodies):
     +0x00 vtable, +0x08 refcount, +0x0c size_bytes (counter sub at release),
     +0x10/+0x18/+0x20 intrusive links (list owner +0x20 via 0x1401ad130 append),
     +0x28 cached_count (dims-equal key), +0x2c GL buffer id,
     +0x30 staging ptr, +0x38 count, +0x3c stride. Size 0x40 (vertex dtor free).
   Upload shape (all three targets): bind target to [this+0x2c]; if
   [this+0x28]!=[this+0x38] realloc path: [this+0x28]=[this+0x38],
   glBufferData(target, [this+0x38]*[this+0x3c], [this+0x30], usage),
   "buffer" @0x140b4fd70 heap string + 2-site glGetError drain loop, free string;
   else (dims equal) glBufferSubData(target,0,size,[this+0x30]) only, jmp unbind
   (no glGetError). Then unbind, counter incl [+0x30] (upload count) via
   0x1401ad020. Gen bodies additionally set [this+0x28]=[this+0x38] and add
   [+0x04]++/[+0x0c]+=size; release zeroes [this+0x2c], decs [+0x04], subs [+0x0c].
   c_resource_object_* 2-slot containers (slot0 0x140210fc0/f00/d80 dtors by
   family, slot1 release_refs):
     texture vt 0x140b16b80 slot1 0x14020f0b0: erase(mgr, [c+8]) no-lea
     atlas vt 0x140ba5508 slot1 0x14020f0e0: [c+0x20] field, erase(mgr, ...)
     instance_buffer vt 0x140b724d8 slot1 0x14020f110: erase(mgr+0x120, [c+8])
     geometry vt 0x140b772e8 slot1 0x14020f140: erase(mgr+0x180, [c+8])
     target vt 0x140ba4a68 slot1 0x14020f170: erase(mgr+0xc0, [c+8])
     target_multisample container unlocated (TD .? reducible).
   Deferred events (2-slot, slot1=execute): geometry create 0x14020f4c0
   (factory 0x1401b2d10), vertex update 0x14020f600 (insert mgr+0x1c8),
   index update 0x14020f670 (insert mgr+0x1c8), target create 0x14020f4e0
   (factory 0x1401b2630 -> mm_resource_target vt 0x140b0b6e8, intrusive list
   manager+0xc0 -- NOTE: +0xc0 is an intrusive-list head, NOT the +0x228
   upload ring), target_multisample create 0x14020f570 (factory 0x1401b2ad0
   -> mm_resource_target_multisample vt 0x140b0dd98, slot+0x18 stub, list
   lea 0xc0(%rcx) @0x1401b2af7).
   Upload rings in drain 0x1401b20d0: +0x168 = mm_resource_buffer family
   (this section, SOLVED); +0x1c8 = mm_resource_geometry (prior); +0x228 =
   NO producer located (bounded negative; target family excluded -- their
   slot+0x18 is stub and their factories append to intrusive list +0xc0). */
struct pw_h_mm_resource_buffer_partial {
    void    *vtable;        /* +0x00 */
    uint32_t refcount;      /* +0x08 */
    uint32_t size_bytes;    /* +0x0c (counter - at release) */
    void    *link_next;     /* +0x10 intrusive */
    void    *link_prev;     /* +0x18 intrusive */
    void    *list_owner;    /* +0x20 (set by 0x1401ad130 append) */
    uint32_t cached_count;  /* +0x28 dims-equal key */
    uint32_t gl_id;         /* +0x2c */
    void    *staging;       /* +0x30 */
    uint32_t count;         /* +0x38 */
    uint32_t stride;        /* +0x3c */
};

/* mm_resource_target family slot map + promise slot+0x20 resolution
   (2026-12-09 14:53, evidence: scratch/scan_h38-40.txt,
   objdump_{1ae700,1b2f31,7c3a90}.txt).
   mm_resource_target vt 0x140b0b6e8 (TD .?AUmm_resource_target@@,
   COL 0x140bed020 -- NOTE: COL+8 is NOT the vtable; COL ptr sits at
   vtable-8): +0x00 0x1401ae7b0 dtor (frees [this+0x38], sized-free 0x58),
   +0x08 0x1401ae530 gen (glGenFramebuffers [0x140ce96e0] +
   glBindFramebuffer([0x140ce95d8], 0x8d40, [this+0x28])),
   +0x10 0x1401ae680 release (glDeleteFramebuffers [0x140ce9628]),
   +0x18 stub 0x14008fce0, +0x20 0x1401ae700 bind/blit (SHARED).
   mm_resource_target_multisample vt 0x140b0dd98 (TD
   .?AUmm_resource_target_multisample@@, COL 0x140bf0cf8):
   +0x00 0x1401af390, +0x08 0x1401af2a0, +0x10 0x1401af340,
   +0x18 stub, +0x20 0x1401ae700 (SAME body).
   Slot+0x20 = glBindFramebuffer(0x8ca8=GL_READ_FRAMEBUFFER,[this+0x28])
   then glBindFramebuffer(0x8ca9=GL_DRAW_FRAMEBUFFER,[other+0x28] or 0)
   then glBlitFramebuffer([0x140ce95f8]).
   CONSEQUENCE for promise advance (slot+0x20 dispatch @0x1401b18ac):
   if a promise element were a target, "advance" binds/blits instead
   of streaming; step slot+0x28 reads past both vtables (string bytes
   at +0x28 in .rdata, verified qword dumps) -- targets therefore
   CANNOT be promise elements. Promise element type remains a
   derived >=6-slot class, unidentified; texture/geometry/buffer/
   target families all positively excluded this session.
   GLEW globals (loader fn 0x140987820, lea+store adjacency):
     [0x140ce95d8] glBindFramebuffer   (store @0x14098783d)
     [0x140ce95e0] glBindRenderbuffer  (store @0x14098784d)
     [0x140ce95f8] glBlitFramebuffer   (store @0x14098786c, 4 call sites)
     [0x140ce9620] glCheckFramebufferStatus (store @0x14098788b)
     [0x140ce9628] glDeleteFramebuffers (store @0x1409878aa)
     [0x140ce96e0] glGenFramebuffers   (store @0x140987983)
   Upload ring +0x228 producer: bounded negative sharpened.
   All-four-header touchers (disp32 census scan_h40: 20 fns + drain):
   classified as color-table writes (0x1401d1e80), float constants
   (0x1402b05e0), qword zeroing (0x14045a690), generic ptr-ring INDEX
   readers divl [reg+0x230] (0x140569980/56a5d0/56adf0/56e049/56e890
   family + 0x1406d3860 ctx988 prepare), stack-double spills
   (0x1407425a0, 0x140761cc0, 0x140781df0/370), or the drain/teardown
   themselves. Only genuine +0x228 ring-append: 0x1407c3a90 on a
   mode-switch object (owner identity vs drain manager unproven).
   279 [reg+0x228] sites binary-wide; 15 in resource cluster, all
   classified; 21 SIB-form sites -- none in resource cluster with a
   drain-shaped header. Target family positively excluded as element
   type (slot+0x18 stub). HYPOTHESIS (dynamic-gated, not evidence):
   ring +0x228 never receives elements (dead queue, cf. ring330). */
struct pw_h_mm_resource_target_partial {
    void    *vtable;        /* +0x00 */
    uint32_t refcount;      /* +0x08 */
    uint32_t size_bytes;    /* +0x0c */
    void    *link_next;     /* +0x10 */
    void    *link_prev;     /* +0x18 */
    void    *list_owner;    /* +0x20 */
    uint32_t fbo_id;        /* +0x28 glGenFramebuffers id */
    uint32_t blit_w;        /* +0x2c (slot20 r8) */
    uint32_t blit_h;        /* +0x30 (slot20 r9) */
    void    *subobj38;      /* +0x38 (freed by dtor) */
    uint32_t field_4c;      /* +0x4c (release branch gate) */
    uint32_t field_54;      /* +0x54 (slot20 format bit10 gate, ==3) */
};

/* Promise-element hunt + full target slot map (2026-12-09 14:56,
   evidence: scratch/scan_h41.txt, scan_h42.txt, scan_h43.txt,
   scan_h44.txt, objdump_{blitcallers,af800,1aa300}.txt).
   COL-anchored enumeration (sig dword==1 at COL+0, TD RVA at COL+12,
   TD name at TD+0x10, vtable = COLptr-8 anchor): 1,851 vtables with
   >=1 pdata-start slot; 411 have >=6 consecutive slots with slot+0x20
   and slot+0x28 non-stub -- all UI-element (c_ui_*) / Bullet (bt*)
   shared-stub families, NONE resource-named.
   Complete mm_resource* vtable census (42 resource-named vtables):
   base mm_resource (0x140b5b2c8) length 4 (slot+0x20 = string qword
   0x6564757469746c61 "altitude"); texture (0x140baddb8) length 4
   (+0x20 = 0); geometry/program/buffers length 4; target length 5
   (+0x28 = string bytes); target_multisample length 5; 
   target_mipmapped (0x140b079a0) length 5 (+0x20 = 0x1401af800,
   +0x28 string bytes); target_multiple (0x140b5d438) length 5
   (+0x20 = 0x1401aeef0, +0x28 = 0x140bc6060 non-code pointer).
   Slot+0x20 blit bodies: target/multisample SHARED 0x1401ae700;
   mipmapped 0x1401af800; multiple 0x1401aeef0. All zero E8/E9,
   qword refs only at their vt+0x20 slots.
   0x1401aefa0 (mask 0x400) is NOT a slot: sole caller render_submit_pass
   @0x1406d6614, rcx=[r14], rdx=[r14+0x88]. Only directly-reached blit.
   Promise rings at manager+0x240/+0x258: NO producer found. Disp32
   census: 552 +0x240 sites/294 fns, 266 +0x250 sites; resource-cluster
   fns touching +0x240 are ONLY the consumers (1b1b60, 1b1f60, teardown
   1b2e90 head). No sorted-insert fn touches +0x240 (0 sites). The one
   pop-front+append pair in a +0x240 fn (0x1401aa310 @0x1401aaa80/a67)
   is input-poll code on a different owner (rings at +0x100/+0x18).
   CONCLUSION: manager promise rings are dead queues (never fed);
   advance/step never dispatch slot+0x20/+0x28 on any shipped element.
   Falsifiable dynamically: hardware watchpoint on manager+0x250/+0x268
   (counts) staying at 0. */

/* --- 14:59 continuation: render_submit_pass tail + texture slot8 ---
   render_submit_pass tail block @0x1406d65f8-6644 (r14 = 5th-arg inner
   object loaded @0x1406d4e63 from [rbp+0x2a60]):
     unbind 0x140678e60(lea [r13+0x130]) @0x1406d65ff
     blit_resolve_direct(rcx=[r14] SRC, rdx=[r14+0x88] DST, mask 0x400)
       @0x1406d6614  (rect [SRC+0x2c/+0x30])
     slot20([r14+0x88], other=[r14+8], r8b=0, r9b=0, stack byte 1)
       @0x1406d6632  (blit-with-format-word into DST)
     bind_viewport([r14+0x88], flags 0,0,0) @0x1406d6644
   Preceding ring-0x3a8 loop @0x1406d6538-65f2 consumes prepare flags
   (cmpb [elem+0xc0] @0x1406d657c); draw helper 0x14092b380 with
   descriptor lea [r13+0x130] (depth slot) @0x1406d65c9.
   Mode==1 finalize chunk 0x1406d4b10 (sole site @0x1406d5cb5,
   [r13+0x2e64]==1): bind FBO 0, viewport [app+0x8f0/+0x8f4], clear,
   slot20 on inner (r9 arg), unbind FBO, 7x debug-quad loop with
   descriptor lea [r15+0x1ea0] (render_state+0x1ea0) @0x1406d4d27.
   0x1406ddba0 (render_state, app, ctx): bind [ [ctx+0x828]+8 ] or 0,
   viewport from it or app, clear color 0xffaaaaaa.
   texture slot8 (0x1401ad350) live load path:
     get_or_create 0x1401b1510 walks manager lists [rcx] and
     [rcx+0x18] (next elem+0x18); key = type+0x38/name len+0x48/
     bytes+0x40/samplers+0x50..58; miss allocs 0x68, stamps
     0x140baddb8 @0x1401b1619, appends via 0x1401ad130 @0x1401b1693.
     loader 0x1401935c0(ctx=rdx forwarded) -> cache 0x140183600
     (mutex 0x14095e8d0/8f4, count+0x9c/cap+0x98) -> TXTR magic
     check ($0x52545854 @0x1401936ac) + type==3 -> 0x140193490.
   Evidence: scratch/objdump_{6d4b10,1adee0,1ad350_fresh,1b1510_v2,
   1935c0,183600,6ddba0}.txt, scan_h45.py (COL/TD recheck). */
