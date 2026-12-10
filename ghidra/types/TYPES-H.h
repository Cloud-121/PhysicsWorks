/* Worker H types: rendering pipeline (stormworks64.exe, image base 0x140000000).
   Offsets/comments only recovered from cited disassembly; unconfirmed fields marked ?. */
/* s74 (2026-12-09) text-rebuild cluster + bg +0x68 computed-offset closure.
   Bodies: objdump_1ba790_s74.txt, objdump_1ba080_s74.txt, objdump_1ba420_s74.txt,
   objdump_1bab30_s74.txt, objdump_8d0120_s74.txt (worker-H/scratch).
   0x1401ba790 text_rebuild_geometry_from_str16(rcx=text_obj, rdx=pool_owner, r8=str16):
     text_obj: +0x08 maxWidth(float), +0x18 scale(float), +0x20 fontptr, +0x28 geometry*.
     pool_owner: sorted rings at +0x180 (erase) / +0x1c8 (insert x2).
     str16 caller string {buf@+0, len@+8} copied once (reserve+memcpy), cleared by scan tail.
   0x1401ba080 glyph records 0x20B: {fontptr@0, cp@8, advance_float@0xc, pen@0x10, wordIdx@0x18}.
   0x1401ba420 line records 0x10B: {start@0, len@4, width@8, wordIdx@0xc}.
   0x1401bab30 quads: verts 0x18B {x@0,y@4,z=0@8,u@0xc,v@0x10,pad@0x14}; glyph shorts +4/+6/+8/+0xa scaled.
   0x1408d0120 buffer_obj: {vptr@0,vcap@8,iptr@0x10,icap@0x18,vcount@0x20,icount@0x24}; header-zero-then-compare dead check.
   bg target +0x68 dword: direct C7 stores imm15 x44 (42 near bg-vt LEA, +2 unrelated), imm0 x44 (0 near-bg);
   SIB C7 +0x68 x517 (imm0 x127, imm15 x3, none near-bg except stack [rsp+0x68]=0 @0x140258e35);
   bg-fn memcpy dsts are stack string temps (sample @0x1408a048b), rep-string ops x0. No computed writer observed. */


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

/* --- 15:09 continuation: render-target pack (render_submit_pass arg5) ---
   Pack struct (0xf0 bytes) at render_state+0x2628 (main) / +0x2718 (subctx);
   menu-state analogue at menu+0x2b98. Built by render_target_pack_build
   @0x14066e3a0 (w/h at +0xc0/+0xc4; mode bytes +0xc8/c9/ca/da, ints +0xcc/dc,
   +0xd0/d4 gates, literals +0xe0=2/+0xe8=0x10). FBO pointer fields (all
   mm_resource_target* via factory 0x1401b2630 "mm_resource_target"):
     +0x00  blit DRAW target (slot [rcx] direct; writer OPEN - candidate
            @0x14066e210 pack+0x98 helper; never stored by builder)
     +0x08  slot20 'other' dst FBO (render_pass tail step iii)
     +0x10,+0x18,+0x20,+0x28,+0x30,+0x38,+0x40  other pack targets
     +0x78  multisample-class target (factory 0x1401b2940)
     +0x80  unconditional bind target? (read @0x1406d57fd bind via 0x1401adee0)
     +0x88  tail blit SRC + rebind draw FBO @0x1406d6604/6635
     +0x90  bind target @0x1406d5b0b/6517 (read twice)
     +0x98  sub-pack header (helper 0x14066e210 arg; lea @0x1406d6a23)
   Named-resource directory at render_state+0x2c10 (ring) / +0x2c28..0x2cc0
   (20 ptrs) is DISJOINT from the pack: 0x1406d30e0 resolver fills it; the
   dispatcher iterates only the +0x2c10 ring @0x1406ddadf and never reads
   +0x2c28 offsets on r13. Evidence: scratch/objdump_{6d30e0_fresh,
   66e3a0,66e3a0_tail}.txt, scan_h46.py. */

/* --- 15:11 continuation: pack+0x98 sub-target + pack_update (closes pack+0x00) ---
   render_target_pack_create_targets @0x14066e210 (rcx=subpack=pack+0x98):
     subpack+0x00 = FBO (factory 0x1401b2630, w=h=mode-table value
       0x200/0x400/0x800/0x1000 by r8d, type 4, stack 2)
     subpack+0x08/+0x0c/+0x10/+0x14 = value>>1 (halved dims)
   i.e. pack+0x98 is ONE downscaled mip target, NOT a writer of pack+0x00.
   render_target_pack_update @0x14066ec40 (pack, mgr, w, h, ...):
     sole sites @0x1406d2955 (+0x2628, app dims) / @0x1406d29ef (+0x2718,
     0x480x0x280) in render_state init/config 0x1406d16c0.
     Resize path (changed flag from w/h vs +0xc0/+0xc4 differ):
       erase+recreate all FBO fields; [pack+0x00] = multisample via
       0x1401b2940 @0x14066f187 (+ 0x1401aee70 x3), pack+0x88 @0x14066f214;
       conditional pack+0x00 rebuilds @0x14066f76a/@0x14066f8aa (multisample
       factory), gated on +0xcc!=2 && +0xc9==0 && [[pack+0x00]+0x58]==3.
     No-change path: config stores only (+0xc0..+0xec), no FBO recreation.
   Pack build (0x14066e3a0) never stores +0x00; first pack_update with
   changed dims is the first writer. Menu-state pack analogue at +0x2b98
   has no located builder (build fn has exactly 2 sites, both render_state);
   identity of menu+0x2b98 fields is NOT proven to be this struct.
   Evidence: scratch/objdump_{66e210,66ec40_full,66ec40_head,6d2955_update_sites}.txt. */

/* --- 15:14 continuation: menu-state embedding + multisample attach ring ---
   c_application_state_menu (alloc 0xccbe0, ctor 0x140898450 @0x1408979d8):
     vtable 0x140b4da60 (23 slots, slot7 render pass 0x140840690)
     +0x2f0  mm_camera_perspective (ctor 0x140194310, vt 0x140b03a70)
     +0x570  render-state subobject (ctor 0x140898600) -- SAME struct as
             the main render_state (99? fields): descriptors +0xc8..,
             packs +0x2628/+0x2718, debug FBOs +0x2808/+0x2898,
             ortho camera +0x2928 (vt 0x140b95578), ring +0x2c10.
             Menu arg5 (menu+0x2b98) = subobj+0x2628 = main pack.
             Init deferred: menu slot2 0x14083a7b0 @0x14083ad1c calls
             render_state_init_and_mark_dirty 0x1406d16c0(rcx=menu+0x570)
             which builds packs via 0x14066e3a0 @0x1406d232f/b6.
     +0x33e0 scene subobject (ctor 0x140899440)
     +0xbd700/+0xbdbd0.. UI/scene fields (0x1406a63d0, strings)
   mm_resource_target_multiple attach ring (target+0x48):
     { void *buckets; uint32_t cap@+0x50; uint32_t start@+0x54;
       uint32_t count@+0x58 } entries 12B { void *ptr; uint32_t fmt; }
     push fn 0x1401aee70 (grow max(32,2cap) via 0x1408e5170, divl slot);
     gen 0x1401aec00 walks count entries (divl cap per entry, format
     switch via [entry+8]-4 <=6 jump table, per-format byte sizes);
     release 0x1401aedd0 walks for glDeleteTextures.
     Pack+0x00 (multisample, factory 0x1401b2940 vt 0x140b5d438) gets
     fmt pushes 5,4,10 in pack_update @0x14066f195/a0/ab (tile: 4,3,9).
   Evidence: scratch/objdump_{898450_menu_ctor,898600,899440,1aee70,
   1aec00_gen,840690}.txt. */

/* --- 15:16 continuation: owning-state embedding of render-state + tonemap slot ---
   render_state_subobject_ctor @0x140898600 (shared, NOT menu-specific):
     E8 @0x1408984a4 in c_application_state_menu::ctor (+0x570),
     E8 @0x140899714 in c_application_state_game::ctor (+0xf238).
     Zeroed struct (offsets are render-state-relative, identical both):
       material slots +0xc8..+0x2c10 (base vt 0x140b86410 mm_material +
       per-slot derived vt; slot +0x1488 = c_material_tonemap via
       0x140897fd0 @0x140898b38; depth/downsample/opaque/editor/
       selection_widget/ssao verified by TD decode),
       pack pair +0x2628/+0x2718 (config literals only),
       debug pair +0x2808/+0x2898, ortho camera +0x2928 (vt 0x140b95578),
       named ring +0x2c10.
     No FBO creation; init deferred to 0x1406d16c0 (2 E8 callers
     @0x14083ad1c menu / @0x14084c688 game, both rcx = +0x570/+0xf238 base).
   Owning-state ctors (alloc wrappers in 0x1408979xx cluster):
     menu      @0x140898450 (alloc 0xccbe0)   vt 0x140b4da60, subobj +0x570
     game      @0x140899650 (alloc 0xce7c0)   vt 0x140b104a0, subobj +0xf238
     comp-edit @0x140899b30 (alloc 0x9628)    vt 0x140b9fd30, NO subobj
                                            (camera +0x2f0, editor-mat +0x4628)
     tile-edit @0x140897a20 (alloc 0xb8080)   vt 0x140bb01f0, NO subobj
                                            (parallel material registry
                                             ctor 0x140897cd0, slots at
                                             +0x08/+0x30/+0x58/+0x98/
                                             +0x130/+0x240, tonemap at +0x130)
   Consequence for pack+0x00 fresh-state question (15:14 finding 5):
   applies to exactly {menu, game} render-state instances; editor
   states never reach the render_submit_pass tail via a private pack.
   Evidence: scratch/objdump_{899440_full,897900_allocwrappers,
   897fd0}.txt; TD decode COL in scratch (pefile). */

/* --- 15:19 continuation: state census complete + array-construct helper ---
   c_application_state RTTI census (5 classes, exhaustive by TD scan):
     component_editor (vt 0x140b9fd30, ctor 0x140899b30, NO subobj)
     splash_screen    (vt 0x140b6c900, ctor 0x140897570, NO subobj)
     game             (vt 0x140b104a0, ctor 0x140899650, subobj +0xf238)
     menu             (vt 0x140b4da60, ctor 0x140898450, subobj +0x570)
     tile_editor      (vt 0x140bb01f0, ctor 0x140897a20, NO subobj)
   Character editor is NOT a c_application_state: it is
   c_game_state_character_editor (vt 0x140b1eba0, base vt 0x140b6ed18
   c_game_state), a nested subobject of the game state at game+0xce180
   (alloc 0x938 @0x14084bb8f, ctor 0x140831e60, sole caller @0x14084bbaa
   in fn 0x14084b0d0; args rdx=game-state r15, r8=game+8, r9=game+0x120c0).
   Fields: +0x08/+0x10/+0x18 = rdx/r8/r9, camera +0x20 (0x194310),
   blend vt +0x2a0 (0x140b9fbd8), UI +0x2f0 (0x1406a63d0),
   matrix bufs +0x7b8/+0x838/+0x8b8 (0x140273780). NO render-state
   subobject => char-editor draws via the game's render-state
   (game+0xf238); the {menu, game} pair remains the ONLY private
   render-state instances.
   array_construct_with_ctor @0x14095c9f8 (97 E8 callers):
     (base_rcx, stride_rdx, count_r8, elem_ctor_r9, dtor_rsp20)
     loop: call *rax where rax=r9 via [0x140a97c10] CRT trampoline
     (slot init 0x1409dcec0 `jmp *%rax`); writes byte 1 at [rsp+0x20]
     on completion. Tonemap use: 5 x pw_msvc_string at obj+0x58
     (stride 0x10, ctor 0x14017b430, dtor 0x14017b520).
   Evidence: scratch/objdump_{831e60_full,897570_splashctor,
   95c9f8_arrayctor}.txt; pefile TD/COL decode. */

/* --- 15:22 continuation: pack+0x00 correction + splash slot7 + gated rebuild
   *** CORRECTION to 15:09/15:11/15:14 pack+0x00 notes ***
   render_target_pack_build @0x14066e3a0 DOES store pack+0x00
   (factory 0x1401b2940 multisample, r9d=3, then attach pushes 5/4/10
   @0x14066e730/73c/74a/758; unconditional, no branch before it --
   contrast pack+0x40 gated by test %bl @0x14066e75d).
   The head dump (objdump_66e3a0.txt) ends before this store; the tail
   dump (objdump_66e3a0_tail.txt) contains it. Prior "never stored /
   null until first resize" claims are WRONG and withdrawn; the
   direct-blit null-guard proposal is withdrawn with them.
   pack_update @0x14066ec40 gated rebuild @0x14066f6ea dereferences
   pack+0x00 with NO null test before cmpl $3,0x58(%rdx) @0x14066f707.
   Reachable only after pack_build (sole callers are the two init
   sites @0x1406d2955/29ef, both immediately after pack_build), so
   latent fragility only, not a live crash. Flagged for completeness.
   Splash slot7 0x14083a410: own ortho path (glViewport IAT
   0x140a97738, clear 0xff000000 via 0x1401be190, camera aspect math
   vs [app+0x900], cam at splash+0x7a0, gated draw 0x1408397f0 when
   [splash+0xaf0]>=1.0f, tail-jmp 0x1401e4360). NO render_submit_pass.
   Evidence: scratch/objdump_{66e3a0_tail,1b2940,839b20_full,83a410_splashslot7,26cf10}.txt. */

/* --- 2026-12-09 15:26 wrapper-caller + slot+0x50 closure (PW_H) ---
   graphics_and_app_inner_init_wrapper @0x14089c690 (sole E8 caller
   @0x14089c314 in stormworks_winmain @0x14089bf90): graphics_context_init
   then app_inner_init_and_first_swap(inner=app+0x13d0). No backward branch
   reaches the call site; the winmain frame loop (@0x14089c330/388) is BELOW
   it. So slot2/render_state_init fire once at startup per state instance.
   c_application forwarder @0x14089cad0 = app slot+0x10 -> state slot+0x50
   (menu 0x140840850 late-tail, game 0x14084ea00 pre/post wrapper). The
   forwarder cluster maps app slots +0x00..+0x38 to state slots +0x40..+0x78;
   state slot2 (+0x10) has no forwarder. Prior H line's "slot2 dispatched via
   app slot+0x50" clause is withdrawn (see SYMBOLS-H CORRECTION 2). */

/* --- 2026-12-09 15:24 slot2-dispatch correction (PW_H) ---
   app_inner_init_and_first_swap @0x140897330 tail: factory slots +0x78/+0x80 on
   the inner object produce the two live states ([inner+0x9a30], [inner+0x9a20]);
   each is destroyed via its own slot0(1) before replacement, then state slot+0x10
   (init) is called on BOTH @0x140897497/@0x1408974bf. Slot2 frequency is therefore
   once per inner-init invocation (startup path via wrapper 0x14089c690), not
   per-frame. The c_application forwarder cluster's own slot+0x10 fragment
   (0x14089cad0) targets state slot+0x50 (menu 0x140840850 / game 0x14084ea00),
   correcting the 15:22 "forwarder slot+0x10 @0x14089cad0 target+0x50" wording:
   the +0x10 is the APP-side slot number, +0x50 the STATE-side slot number.
   Double-init guard: neither slot2 body tests render-state dirty byte +0x2bf0
   (grep of head+tail dumps); no once-guard exists in either body. */

/* --- 2026-12-09 15:29 GL-state trampolines + mesh helpers + slot50 subobj (PW_H) ---
   glCullFaceByMode @0x1401bddb0 (edx 0->GL_FRONT 0x404 IAT 0x140a976f8,
   1->GL_BACK 0x405, else no-op): 63 E8 sites (62 in dispatcher).
   glEnableDepthTest @0x1401bdde0 (GL_DEPTH_TEST 0xb44 enable/disable
   IAT 0x140a97700/0x140a97648): 31 E8 sites.
   glStateDepthTestMask @0x1401bde00 (depth test 0xb71 + glDepthMask
   IAT 0x140a976f0): 48 E8 sites. glStateBlend @0x1401be160 (GL_BLEND
   0x8037): 22 E8 sites. ALL unconditional tail-jmps, zero last-value
   caching -- body IS the function (dumps objdump_1bddb0.txt).
   mesh_draw_color_texture_attrib3 @0x1401bba60 (49 E8): Matrix4fv +
   Uniform1f + Uniform4f(colour/255) + ActiveTexture/BindTexture +
   3 attribs stride 0x18 + DrawElements, zero branches.
   mesh_draw_color_attrib2 @0x1401bb500 (14 E8, all in subpass): same
   minus texture, 2 attribs stride 0x10. Descriptor builder 0x1401bb650
   binds basic_shader_color_texture (attrib/uniform name strings
   @0x140b887f8..0x140b88a00). Evidence: objdump_1bba60/1bb500.txt.
   slot+0x50 subobjects: menu [menu+0xbd8e0] / game [game+0xcde80] are
   POINTER fields to mm_ui-class objects (UI ctor 0x1406a63d0 vt chain
   0x140b93570->0x140babb70->0x140b8afc8; base slots +0x98/+0xa0/+0xb8 all
   stub 0x1400cee90 xor-al-ret). Menu slots +0x40/+0x48/+0x50 tail/call
   +0x98/+0xa0/+0xb8 on the same proxy (args menu+0xbd750/+0xbdb90);
   game slots +0x40 (0x14084e670)/+0x48 (0x14084e6f0)/+0x50 (0x14084ea00)
   same-shape on [game+0xcde80] (args game+0xcdcf0/+0xce130) with
   fallback to [game+0x350].vt+0x40/+0x50 (args game+0x358/+0xce6b8)
   when proxy null and [[game+0xce150]+0x58]==0. Derived-vt targets
   NOT decoded (bounded negative) -- [subobj] vt is instance-specific.
   Writer evidence: game-side slot-like fn @0x140851994 stores
   mov %r15,0xcde80(%rsi) @0x1408519be after call [old.vt+0x80];
   menu-side ctor stores subobject at +0xbd700 via 0x1406a63d0
   @0x1408984ba, +0xbd8e0 proxy itself is a [menu+0xbd8e0] load in all
   3 disp32 hits (0x140840809/853/883) -- writer not located.
   Evidence: objdump_{menu_slot9_11,game_slot8_9,851900_cde80writer,
   6a63d0_ui_ctor}.txt; pefile COL/TD decode this session. */

/* 2026-12-09 15:32 worker-H: descriptor/mesh cluster + game/menu proxy fields.
   basic_shader_color_texture descriptor (built by 0x1401bb650; consumed by
   mesh_draw_color_texture_attrib3 @0x1401bba60 / _buffer @0x1401bb8b0):
     +0x08 program res ptr; +0x10/+0x18/+0x20 attrib holders
       (vertexPosition_in/vertexCoord0_in/vertexColor_in via [res+0x460]);
     +0x28/+0x30/+0x38/+0x40/+0x48 uniform holders
       (mat_view_proj/mat_world/textureDiffuse/alpha/multiply_color via [res+0x58]).
     NOTE attrib lookup stride: index (count-1)*16 + base(+0x80), uniforms
     index (count-1)*16 + base(+0x400) -- same 16B-entry arrays as ocean builder.
   Game proxy fields (slot+0x50/0x40/0x48 dispatches):
     [game+0xcde78] detach target A (cleared by 0x140851860 via vt+0x70);
     [game+0xcde80] proxy (cleared via vt+0x80; dispatched +0x98/+0xa0/+0xb8);
     [game+0xce150] mode-object ptr, dword mode at [obj+0x58] (0 vs 9 arms;
       compared @0x14084e6ac/77a/818/837/98a, never stored in slot bodies);
     [game+0x350] fallback object ptr (loads only in slot bodies @0x14084e6b2/
       83d/990/ea54; zero ctor stores in 0x140899650 window; dispatched
       vt+0x40/+0x50 with args game+0x358/+0xce6b8 when proxy null && mode==0).
     [game+0xcdcf0] proxy arg A (lea), [game+0xce130] proxy arg B (lea),
     [game+0xce6b8] fallback arg (lea). Menu mirror: [menu+0xbd8e0] proxy,
     args menu+0xbd750/+0xbdb90 (ctor UI block at menu+0xbd700 via 0x1406a63d0).
     Base vtables mm_ui_element 0x140b93570 / composite 0x140babb70 /
     mm_ui 0x140b8afc8 all stub +0x98/+0xa0/+0xb8 = 0x1400cee90 (verified raw);
     live targets are derived overrides (28-29 slot vtables), instance vptr
     never decoded -- do not cite base stub as live body. Installer for
     cde78/cde80/bd8e0 non-NULL values not located (7/3/3 disp32 hits, clears
     and loads only) -- bounded negative.
   Evidence: scan_h53.py/.txt, objdump_{1bb500,851900_full}.txt. */

/* --- GL-state cluster bodies (session 2026-12-09 15:33; scratch/objdump_1bdc00_glcluster.txt, objdump_1adf90.txt, objdump_1adc90.txt, objdump_1be880.txt) --- */
/*
 * pw_h_gl_state_trampoline: all tiny unconditional tail-jmp wrappers at
 * 0x1401bddb0..0x1401be190 (no pdata entries except be190/adf90; int3-padded).
 * No last-value cache in ANY body (whole body is the switch). Corrected identities:
 *  - 0x1401bde50 -> IAT [0x140a97630]=glDepthFunc (NOT ActiveTexture; 15:29 note wrong).
 *    ecx=0x200+(edx&7) compare enum; edx>7 -> ecx=0. E8 x2 dispatcher.
 *  - 0x1401be160 ecx=0x8037=GL_POLYGON_OFFSET_FILL (NOT GL_BLEND despite name).
 *    True GL_BLEND (0xBE2) toggle is 0x1401be110.
 *  - 0x1401be190: ColorMask(1,1,1,1)+DepthMask(1)+ClearColor(argb/255)+Clear(0x4100).
 *  - 0x1401adf90: ClearColor(argb)+ColorMask(1,1,1,1)+opt DepthMask(1)+BindFBO+Viewport+Clear(mask)+ClearColor(0,0,0,1).
 *    Dispatcher callers pass edx=(*rax) dword (premultiply table word as observed).
 *  - 0x1401be130: BlendFunc(blend_factor(edx), blend_factor(r8d)); 0x1401be9e0 maps 0->0,1->1,2->0x300,3->0x306,4->0x301,5->0x307,6->0x302,7->0x303,8->0x304,9->0x305.
 *  - 0x1401adc90: texture unit 0..10 -> 0x84C0+unit (idx0 also 0x84C0 fallthrough); >10 -> 0x84C0.
 *  - 0x1401be020: StencilOpSeparate(face, sfail, dpfail, dppass) via [0x140ce6fd8]; face/stack enums per body.
 */

/* --- 2026-12-09 15:38 [game+0x350] ring + mode word + stream-detach (PW_H) ---
   c_application_state_game (0xce7c0, vt 0x140b104a0) state ring @+0x338:
     +0x338 ring array ptr; +0x340 modulus/cap; +0x344 base offset;
     +0x348 count; +0x350 current element ptr (curptr, zeroed in ctor
     @0x1408996?? -- see below); +0x358 current idx dword; +0x35c next idx.
   Ring elements (built INLINE in slot2 0x14084b0d0, per D session27 +
   H raw vt decode this session):
     idx0 [game+0xce150] c_ui_pause_menu_interface (vt 0x140b08ca0,
       COL 0x140bd4728; alloc 0x128 @0x14084b823, [obj+0x58]=0 zero-init
       @0x14084b8d5, [obj+0xb8..0x10c] key-code table 1,2,3,6,7,4,5,11,
       12,8,9,10,21,22,23,24,27,17,18,15,19,20); mode field at +0x58
       (0 default; values observed 0/1/2/3/4/5/6/7/8/9 via 0x1407a1ea0
       sete branches); +0x11c dword cleared on idx{1,2,4} entry unless
       mode==1 (@0x14084e384-398); +0x68 -> +0x160 -> +0x70/+0x78
       subobjects (mode propagation targets in 0x1407a1ea0).
     idx1 [game+0xce190] c_game_state_simulation (vt 0x140b1b778);
     idx2 [game+0xce178] c_game_state_vehicle_editor (vt 0x140b524f8);
     idx3 [game+0xce180] c_game_state_character_editor (vt 0x140b1eba0);
     idx4 [game+0xce198] c_game_state_spawning (vt 0x140bb1e48,
       COL 0x140be98b8; alloc 0x500; slot8/9 stub 0x1400cee90);
     idx5 [game+0xce188] c_game_state_mission_editor (vt 0x140af1010).
   [game+0x350] is the CURRENT ring element (curptr): written ONLY by
   rotate_current_state 0x14084e2b0 @0x14084e347 (mov %rcx,0x350(%rbx))
   from ring_arr[(base+next)%cap]. Ctor 0x140899650 zeroes the ring
   header (arr/mod/base/count/curptr @0x1408996cf-d9 per D) and never
   stores a non-null +0x350 -- closes the 15:32 "no ctor store" negative:
   the store IS in rotate (transition), not ctor. Fallback dispatches
   in game slots +0x40/+0x48/+0x50 (@0x14084e6db/871, @0x14084ea80,
   slot11 0x14084e920 @0x14084e9cd) target [cur.vt+0x40/+0x48/+0x50/+0x58]
   only when [[game+0xce150]+0x58]==0 && cur!=null; per-element those
   slots are real bodies for sim/veh/char/mission and stub 0x1400cee90
   (xor al,al;ret) for spawning (idx4) -- stub hit returns 0 = unhandled,
   continuing the fallback chain. Mode word gating: ==0 enables the
   +0x350 fallback; ==9 arms the slot9 gated tail (@0x14084e77a +
   0x140250c40 detach + [vt+0x80] + 0x1407a1ea0(mode=0) + [modeobj+0x11c]
   =0x12c if mode!=esi); rotate clears +0x11c on idx{1,2,4} entry
   unless mode==1. Sole mode writer: pause_menu_mode_apply_and_store
   0x1407a1ea0 ([modeobj+0x58]=esi @0x1407a1f6a; esi = caller stack arg6
   [rsp+0x58] at entry; E8 x22, game-state/menu cluster). Mode==9
   branch inside 0x1407a1ea0 sets [ctx+0x190]=[[modeobj+0x68]+0x160]+0x70
   @0x1407a20bb and dispatches [sub.vt+0x78] twice (@0x1407a20cc/e0);
   mode==6 tail builds a string via 0x14020e550(len 0x4bf if heavyflag==0
   else 0x4c0) then 0x14025bda0 (@0x1407a2170-2219).
   stream_slot_detach_helper 0x140250c40 (142b): detaches a [+0x78]
   substream from owner slots +0x190/+0x188 (zeroes owner field, calls
   [sub.vt+0x80] with stack outbuf, frees outbuf[0] if count!=0). E8 x19
   (shared sim/editor/game-slot9 path). No GL, no pack access.
   rotate_current_state 0x14084e2b0 (401b): sole E8 caller @0x14084ddba
   (game slot6). Early-ret if next==current; stop-thread 0x14084df30 if
   cur==sim[ce190] && byte[+0x331]; exit [vt+0x20] / enter [vt+0x18]
   with r9=&game+0x358; +0x358=next; volumes enqueue gated [0x358]!=0;
   start-thread 0x14084e0f0 if new==sim && byte[+0x330]. H name =
   ring-rotate core of C/D/I names for this address (CONFLICTS row:
   C rotate_active_context_ring vs D audio_settings_save_and_enqueue_volumes
   vs I state_ring_dispatch_switch -- same body; H defers ring naming,
   adds field evidence).
   Evidence: scan_h54.py/.txt, objdump_{250c40,7a1ea0_head,7a1ea0_rest,
   7a1ea0_tail,84e2b0_rotate,game_ctor_full2,game_slot8_9,game_slot50}.txt;
   raw vt COL/TD decode (0x140b08ca0/0x140bb1e48/0x140b1eba0/0x140af1010/
   0x140b1b778/0x140b524f8/0x140b6ed18).
*/

/* --- appended 2026-12-09 15:39 UTC session (mode names / +0x11c / 250ac0) ---
   c_ui_pause_menu_interface (vt 0x140b08ca0, TD .?AUc_ui_pause_menu_interface@@) alloc 0x128 @0x14084b823:
     +0x58 int32 mode word (sole writer 0x1407a1ea0 @0x1407a1f6a; zero-init builder @0x14084b8d5)
     +0x68 ptr subobject (flags +0x194 mode==1 etc written by apply; its +0x160 field -> see below)
     +0x78 ptr (flag +0x9c = mode==2), +0x88 ptr (flag +0x88 = mode==3), +0x90/+0x98/+0xa0/+0xa8 ptrs (slot+0x128 dispatches)
     +0xb8..+0x114 int32 key-code table (22 entries builder @0x14084b8e4-b9ca; +0x118 qword=13, +0x120 float=0)
     +0x11c int32 fade-hold counter: slot3 0x1407a1da0 decrements per tick, clamps display to <=60,
            mode==9 forces eax=0x12c(300) each call @0x1407a1e23 WITHOUT storing until dec-write @0x1407a1e3b
            (so mode9 holds display 60 forever); rotate clears to 0 on idx{1,2,4} entry unless mode==1 @0x14084e398;
            slot9 sets 0x12c when mode!=esi @0x14084e821. Alpha = (counter clamped 60)*4.25 via slot30.
   Pause subobject chain (mode sinks): [[modeobj+0x68]+0x160] -> obj S; S+0x70 -> obj T;
     T+0x70 byte = (mode==9), T+0x78 -> obj U; U+0x68 byte=(mode==9), [ctx+0x190]=U when mode9 else cleared if equal @0x1407a1fdf-ff1.
     Slot30 (+0xf0) on T with r8b=[T+0x6c] = show/hide-style setter (called on change @0x1407a204c and again mode9 @0x1407a20a2).
   Event payload classes (apply @0x1407a1ea0, byte@+8 = sil):
     0x140b13308 c_event_logic_to_game (intermediate, overwritten) -> final stored 0x140b0afd8 c_event_logic_to_game_set_zoom (payload 0 when entering mode0 from nonzero; 1 when entering nonzero from 0 -- inverted-read: sil byte is NEW-mode bool, name is zoom)
     0x140ba3160 c_event_game_to_logic (intermediate) -> final stored 0x140b67778 c_event_game_to_logic_set_is_pause_menu_shown (payload 1 on exit-to-nonzero @0x1407a1f5b; payload sil on enter-zero path @0x1407a1efd =0)
     Sibling payloads: 0x140b5ad68 c_event_game_to_logic_set_is_simulation_paused, 0x140b879b8 c_event_game_to_logic_set_is_photo_mode (2-slot vtables).
   Mode values (physical names from sink bodies; 0 is idle/default):
     0 idle (slot9 fallback enabled, zoom+pause-shown events payload 0) | 1 S-flag+0x194 | 2 flag on [modeobj+0x78]+0x9c |
     3 flag on [modeobj+0x88]+0x88 | 4 child-replace on [modeobj+0x80] via 0x140264af0 (dl=mode==4 via slot+0x128 @0x1407a20f1) |
     5 four-child sync via 0x1406fdb70 (r9b=mode==5, gated +0x5c latch) | 6 confirm-dialog text on [[mode+0x68]+0x160] via 0x14025bda0 (0xffe6e6e6) |
     7 slot+0x128 on [modeobj+0x98] (dl=mode==7) | 8 slot+0x128 on [modeobj+0xa0] (dl=mode==8) | 9 substream attach ([ctx+0x190]=U, T+0x70/U+0x68=1, slot+0x78 x2)
   Confirm strings (runtime static table 0x140d0a900, builder fn 0x1401f7ce0, getter 0x1401f7a20, setter 0x1401f7b30):
     id 1215 (0x4bf) @0x1401ff3c4 str 0x140aea5a8 = "Are you sure you want to disconnect from this server?" (heavyflag==0)
     id 1216 (0x4c0) @0x1401ff3dd str 0x140aeaa48 = "Are you sure you want to quit to the main menu?" (heavyflag!=0)
   Geometry register (owner ring +0x1c8): elem = [stream+0x78]+0x98 (geometry object); stream+0x78 = subobject with
     +0xd0 tag (set from r8d @0x140250ae1), +0x70/+0xb8 source strings for 0x1401ba990 fill, +0x100/+0x101 variant bytes set by callers.
     Staging temp layouts: swap1 ([elem+0x28]<->[t+0x20] ptr, [elem+0x30]<->[t+0x28] dword, [elem+0x4c]=tag-from-[rsp+0x40], [elem+0x48]=0x18),
     swap2 ([elem+0x38]<->[t+0x30], [elem+0x40]<->[t+0x38], [elem+0x50]=tag-from-[rsp+0x44]).
*/

/* Program attrib table loop math (verified 2026-12-09 session, all three loops identical):
   mov eax,ebx; add rax,rax; mov ecx,[rdi+rax*8+0x468]  =>  byte offset 0x468 + i*16.
   Entries are 16B: dword attrib id at +0, 12B pad/aux at +4..15 (contents not read this session).
   Count bound [rdi+0x4e0] (dword). Loops: enable (funnel 0x1406de000 x6 sites, twin 0x1401bb820),
   disable (unbind 0x140678e60, funnel inline x6). Prior "8B/entry" phrasing in h_program_attrib_table_partial
   is superseded by this note: index scale is x2, byte stride is 16. */

/* Program attrib-table entry layout (verified 2026-12-09 15:46 session, mm_resource_program::create_and_link @0x1401b0250):
   attrib loop @0x1401b0590-5c0: name qword loaded at [rbx+(2*i+0x8c)*8] = base 0x460+16*i;
   glGetAttribLocation GLEW [0x140ce6e08] @0x1401b05a2 (program [rbx+0x50]);
   loc stored at [rbx+2*i*8+0x468] = 0x468+16*i @0x1401b05b1. So each 16B entry (base 0x460+16*i):
     +0x00 qword name ptr (attrib name string, e.g. vertexPosition_in)
     +0x08 dword glGetAttribLocation result (GL attrib index; store skipped if name null @0x1401b05a0)
     +0x0c dword pad/unused (never written in ctor; enable/disable loops read only +0x08)
   Uniform table analogue @0x1401b0550-57f: 8B pairs from +0x58 {qword name, dword loc via glGetUniformLocation [0x140ce6ea0]}.
   Count [obj+0x4e0] (attrib), [obj+0x458] (uniform). Enable/disable loops (funnel/tile/twin/unbind) read
   only the +0x08 dword — aux +0x0c is dead in every consumer; VAO-cache key = (program ptr or [prog+0x50] id, count).
   Tile funnel 0x1406e24b0 inlines the same loop math at 14 sites (enable @0x1406e2db7 [rsi+rax*8+0x468]). */

/* Shader compile error handling (verified 2026-12-09 session, scratch/objdump_prog_compile_s58.txt):
   create_and_link @0x1401b0250 calls load/compile helper @0x1401b0740 x3 (vertex@0x1401b03aa type 0x8dd9,
   geometry@0x1401b040a type 0x8b31, fragment@0x1401b0468 type 0x8b30). Helper tail @0x1401b10ee-113b:
   glCreateShader GLEW [0x140cec598](type=[rbp+0x910]) -> stored [out]; glShaderSource [0x140ce6f88];
   glCompileShader [0x140cec558]; glGetShaderiv(pname 0x8b81 GL_COMPILE_STATUS) [0x140ce6e88] -> [rbp-0x78];
   if status==0: glGetShaderInfoLog(0x800) [0x140ce6e48] @0x1401b1152, glDeleteShader [0x140cec5c0] @0x1401b115b,
   shader handle in *out NOT zeroed, returns 0. Callers: eax==1 -> log fetch @0x1401b03c3 (success log too);
   eax!=1 -> skip log-fetch only. create_and_link does NOT abort on helper failure: glCreateProgram @0x1401b0487
   (null -> early out @0x1401b0492), glAttachShader x3 UNCONDITIONAL @0x1401b04d7/e5/f1 (vertex gated on byte
   [this+0x40] @0x1401b04cc, geo/frag not), glLinkProgram @0x1401b04fa, link-status check @0x1401b0515/51b:
   failed -> log + glDeleteProgram [0x140cec5b8] @0x1401b053a, BUT [obj+0x50] handle retained (dangling) and
   uniform/attrib loops still run (retval ignored by dtor @0x1401b0700 which deletes program+shaders anyway).
   Net: failed compile/link leaves a deleted-but-stored program handle; renders via [prog+0x50] after failed link
   hit a freed GL name (undefined). Load-rate only; no per-frame cost in any body read. */

/* glGetError census (verified 2026-12-09 session, scratch/scan_h58.txt): rip-relative FF15/FF25 to IAT
   [0x140a97610] = 44 sites in 12 fns, ALL load/upload/build-rate, ZERO per-frame dispatcher sites:
   0x1401af090 x16 (renderbuffer upload, drain loops), 0x1401ad6d0 x6 (texture upload, drain per format),
   0x1401afbf0 x4 (geometry upload_if_changed, realloc path only), 0x1401ae120 x2, 0x1401ae810 x2,
   0x1401af3f0 x2, 0x1408d80b0/81e0/8310/83f0/8520/8600 x2 each (buffer upload cluster, realloc path only).
   Every site is a drain-until-zero loop (test eax; jne loop) -- clears the error slot, value discarded.
   No GLEW global for glGetError exists (IAT-imported only). Caller chains (scan_h59): texture upload 0x1401ad6d0
   <- slot8 load 0x1401ad350 x2; renderbuffer 0x1401af090 <- FBO gen 0x1401af2a0 x2; geometry/buffer uploads are
   vtable slot+0x18 (zero E8). So glGetError cost is bounded by load/realloc rate, not frame rate. */

/* --- appended 2026-12-09 15:51 UTC session (pause subobject classes + slot30 bodies) ---
   [modeobj+0x68] SOLVED: c_ui_pause_menu_main_panel (vt 0x140b000a0, TD .?AUc_ui_pause_menu_main_panel@@,
   alloc 0x198 in slot1 0x1407a1230 @0x1407a12f0, vtable stamped 0x140b93570->0x140babb70->0x140b92b70->0x140b000a0
   @0x1407a137f/ba/eb/fd, key fields copied from this+0xb8..+0x114 @0x1407a1400-44f, inserted into [this+0x30]
   ring @0x1407a14b1, [vt+8] @0x1407a14c2, [vt+0xe8](parent=this) @0x1407a14d6, stored [this+0x68] @0x1407a14dc).
   Fields: +0x190 dword=0 @0x1407a1460, +0x194 byte=0 @0x1407a1466 (mode-apply writes mode==1 sete there @0x1407a1f71);
   +0x160 = S (read by apply mode9 chain [[modeobj+0x68]+0x160]); slot1 never writes +0x160 -- S is installed by
   main_panel's own slot1 0x14079f410 (not read). Slot30 0x1407a0f40: 27 unconditional [child.vt+0xf0] calls
   (21 contiguous +0xa0..+0x140 step8, then +0x150/+0x158/+0x170/+0x178/+0x180/+0x188) + tail-jmp +0x148 child.
   [modeobj+0x78]: c_ui_element_save_game_dialog (vt 0x140b0a678, alloc 0xa0 @0x1407a15fa via helper 0x1406ea4a0
   @0x1407a162a, registered via 0x1408fade0 => stored [this+0x88] @0x1407a163e -- note offset +0x88, not +0x78;
   the +0x78 field holds the 0xa0 object returned by the helper before registration). Slot30 body 0x1406168c0
   SHARED with tooltip_content (vt 0x140b0a300) + location_thumbnail (vt 0x140b84c48): 6 calls +0x58..+0x80 + tail +0x88.
   [modeobj+0xa8]: c_ui_main_menu_settings_view (vt 0x140b63468, alloc 0x148 @0x1407a170a, registered => [this+0xa8]
   @0x1407a1843). Slot30 0x1406fd470: 11 calls (+0xe8/+0xf0 guarded +0xf8/+0x100/+0x108/+0xc0..+0xe0/+0x68/+0x70)
   + tail-jmp leaf 0x140251490 on +0xb0. Guard: +0xf8 child byte+0x1c!=0 forces arg 0 @0x1406fd4c0-c6.
   Pause slot30 0x1406055a0 (14b): jmp [[this+0x68].vt+0xf0] -- so slot3 alpha reaches main_panel fan-out intact.
   Leaf shared slot30 0x140251490 (120+ vts): [this+0x75]=r8b, [this+0x80]=1; child=[this+0x58];
   arg=(trunc([this+0x60]*255)&0xff)*(r8b/255)*255, zeroed if byte [this+0x74]==0; call child slot30;
   tail-jmp [this.vt+0x130]. Base mm_ui_element (vt 0x140b93570) slot30 = stub ret 0x14008fce0.
   Slot1 also builds: this+0x60 root (0x70 via 0x140246500, [vt+8]/[vt+0xe8] @0x1407a12ce/e5, stored +0x60 @0x1407a12e7),
   +0x80 (0xf0 via 0x140264410 => [this+0x80] @0x1407a16b9), +0x90/+0x98/+0xa0 (0xe8 via 0x14025b1c0 text elements).
   Evidence: scratch/objdump_{7a1230_slot1_s59,84b0d0_s59,slot30_680_s59,slot30_780_s59,slot30_a8_s59,
   pause_slot30_s59}.txt, scratch/scan_h62.py COL/TD decode (name @TD+0x10).
*/

/* --- appended 2026-12-09 15:57 UTC session (main_panel slot1, register helper, sibling slot30) ---
   main_panel slot1 c_ui_pause_menu_main_panel::slot1_build_children @0x14079f410 (6763b, slot-only,
   zero E8/E9): sole installer of S at [this+0x160]. S alloc 0x80 @0x1407a0777, vt chain
   0x140b93570(mm_ui_element)->0x140babb70(mm_ui_element_composite)->0x140b92b70(c_ui_element_composite_ext)
   ->0x140ba5cf0(c_ui_element_chat_box) @0x1407a07cc-d3/7f8/806; inline ring push [this+0x30] divl @0x1407a0853,
   [vt+8](ctx) @0x1407a0867, [vt+0xe8](this) @0x1407a0877, store [this+0x160]=S @0x1407a087d.
   Post-store inits: [S+0x78]=0 @0x1407a0884 (T's slot), [[S+0x70]+0x1c]=0 @0x1407a088c, [S+0x1c]=0 @0x1407a08ab,
   ctx+0x190 clear-if-equals-[S+0x70] @0x1407a0894-9d. So mode-apply T=[[modeobj+0x68]+0x160]+0x70 and
   U=[T+0x78] are sub-fields of this chat_box (T installed elsewhere; U zeroed here, set by mode9 path).
   Children stores: +0x98..+0x188 step-8 (slot30 fan-out list matches 1:1).
   ui_child_register_and_attach @0x1408fade0 (151b): grow owner+0x30 ring (max(0x20,2*cap) via 0x1408e2260),
   push child (divl slot @0x1408fae35), [child.vt+8](ctx) @0x1408fae49, [child+0x20]=owner @0x1408fae55,
   [child.vt+0xe8](owner) @0x1408fae59, return rax=child verbatim @0x1408fae64. E8 x~600 binary-wide.
   Consequence (15:51 caveat CLOSED): pause slot1 save-dialog: [this+0x78]=rbx @0x1407a15f0 (prebuilt object,
   vt chat? no -- save_game_dialog chain @0x1407a1577 vt 0x140b0a678) and [this+0x88]=rax(ret) @0x1407a163e
   where ret==arg r8==rbx (0x1406ea4a0-built same object) => +0x78 and +0x88 hold the SAME pointer.
   Mode-apply reads [modeobj+0x78] -- identical object to [this+0x88]. 0x1408fade0 does NOT wrap.
   Sibling slot30 owner: pause forwarder 0x1406055a0 shared by vt 0x140b08ca0 (pause iface) and
   vt 0x140b4b4d0 (research_information@c_ui_map_research_view, 37 slots, slot1 0x140605520 unread).
   Both forward [this+0x68].vt+0xf0. Evidence: scratch/objdump_{79f410_s60,8fade0_s60}.txt + qword census.
*/
   CORRECTION (2026-12-09 15:57 session, appended minutes after the block above -- the "SAME pointer"
   gloss in that block is WITHDRAWN): pause slot1 [this+0x78]=rbx @0x1407a15f0 (first 0xa0 alloc,
   save_game_dialog vt 0x140b0a678, inline ring push, no 8fade0) and [this+0x88]=rax @0x1407a163e
   (second 0xa0 alloc @0x1407a15fa, built by 0x1406ea4a0 -> load_game_view vt 0x140b81d10, then
   8fade0-registered) are DISTINCT objects. 8fade0 identity-return is real but its arg was the
   second alloc. Mode-apply [modeobj+0x78] = first object (save_game_dialog).
*/

/* --- appended 2026-12-09 15:56 UTC session (chat_box slot1 / T installer, research slot1, load-view slot30) ---
   c_ui_element_chat_box S (vt 0x140ba5cf0, alloc 0x80 in main_panel slot1 @0x1407a0777):
     slot1 0x14079edf0 (685b) builds THREE children:
       +0x58 alloc 0x60 inline-stamped rectangle 0x140b9d840 (colour 0xeb141616 @0x14079eed6, byte+0x5c=0xff);
       +0x60 alloc 0xb0 via non-chaining ctor 0x14024bd20 (scroll_container 0x140b75e48 @0x14024be07);
       +0x70=T alloc 0x80 via editbox ctor 0x140250680 (editbox 0x140b08e98 @0x140250736), byte+0x70=1 @0x140250782,
         dword+0x6c=0xff @0x14025077b, text=[obj+0x58] copy @0x140250754-76b.
     T fields read by mode-apply: T+0x1c (flag, zeroed by main_panel @0x1407a088c; apply sets =(mode==9) @0x1407a1fd6),
       T+0x70 byte (ctor=1; apply sets =al @0x1407a2017), T+0x78=U (apply [U+0x68]=al @0x1407a2017-region).
       Note [T+0x70] (byte, this session) vs [T+0x78] (U ptr) are adjacent distinct fields -- earlier prose
       "[S+0x78]=0 zeroes T's slot" (15:54) is S+0x78, NOT T+0x78; corrected here.
     S slot30 0x14079f0a0: call T slot30 @0x14079f0c0, call +0x60 slot30 @0x14079f0d4, tail +0x58 slot30 @0x14079f0f7.
   research_information (vt 0x140b4b4d0) slot1 0x140605520 (113b): SINGLE child -- alloc 0xb0 via 0x14024bd20
     (floats 0.025f/0 @0x14060553f-54d), registered 0x1408fade0, stored [this+0x68] @0x140605582.
     => [research+0x68] = scroll_container (vt 0x140b75e48, slot30 0x14024c6a0) -- same builder/vt as chat_box +0x60.
     Shared slot30 forwarder 0x1406055a0 therefore lands pause->main_panel slot30, research->scroll_container slot30.
   load_game_view (vt 0x140b81d10, [pause+0x88] second object) slot30 0x1406eae70 (117b):
     call +0x58 @0x1406eae90, call +0x90 @0x1406eaea7, call +0x60 @0x1406eaebb, tail-jmp +0x68 @0x1406eaede.
     Installers (slot1 0x1406ea550 head): +0x90 0xc8 via 0x140246ab0 @0x1406ea663; +0x58 0x60 via 0x140245660
     (rectangle 0x140b9d840 @0x14024570d). +0x60/+0x68 installers below head -- undecoded, not guessed.
   Evidence: scratch/objdump_{79edf0,79f0a0,605520,6eae70,6ea550}_s61.txt, scan_h63.py/.txt (E8/E9/qword censuses, all slot-only).
*/

/* H s62 (2026-12-09 15:58): editbox U chain + load-view +0x60 class closed.
 * c_ui_element_editbox (T, vt 0x140b08e98): +0x58 string, +0x60 dword, +0x68 byte-mode,
 *   +0x6c dword scale, +0x70 byte flag, +0x78 U ptr (editbox_content, 0x120).
 * U = c_ui_element_editbox::editbox_content (final vt 0x140b14050): byte+0x68 active=1,
 *   byte+0x102 opacity=0xff, word+0x100=0. Mode-apply writes U+0x68/U+0xd4/+0x64/+0x1d/+0xe8/+0x59.
 * c_ui_main_menu_load_game_view: +0x60 = c_ui_element_point_button (vt 0x140af39b8, 0x100 obj),
 *   +0x68 = scroll_container (0xb0, ctor 0x14024bd20); +0x98 helper obj via 0x140253070 (class not read).
 * scroll_container slot30 ring fields: buf+0x58 cap+0x60 head+0x64 count+0x68. */

/* H s63 (2026-12-09): load-view slot1 tail classes + TCP conflict review note.
   [load+0x98] (objdump_6ea550_tail_s62.txt @0x1406ea83b): c_ui_element_file_grid
     (vt 0x140afce80, COL .?AUc_ui_element_file_grid@@, slot1 0x140253490,
     slot30 0x140254420) built by ctor 0x140253070 (pdata ..0x140253259).
   ring-only child (registered @0x1406ea7d9 into load-view ring, no named field):
     c_ui_element_tool_shelf (vt 0x140b623e8, slot1 stub 0x14008fce0,
     slot30 0x140250fd0) built by ctor 0x140250d90 (pdata ..0x140250e4b).
   Nesting helper 0x14092ad80 (ring push + [vt+8], no +0x20/[vt+0xe8]):
     load-view nests [load+0x98] into [load+0x68] scroll_container @0x1406ea84c.
   CONFLICTS review @{0x1401ad350,0x1401ad6d0} vs worker K: no override exists;
   both worker pairs describe identical bodies (slot8 load+upload; decoded-texture
   GL upload). Recommend override picking K's method names (class-qualified,
   operation-accurate) over H's free/SQL names; H appends evidence lines, no race. */

/* H s64 (2026-12-09) file_grid slot1 + row builder + shared slot30 bodies (all UI-rate, no GL).
 * file_grid slot1 0x140253490 fields: +0x90 int cols, +0x94 float cell, +0x98 int,
 *   +0xb8/+0xbc ints (passed as stack arg to row builder for +0xf0/+0xf8), +0xc0 gate dword tail.
 *   Named stores: +0xe8 (0x1408d37c0 obj, [+0xd8]=fnptr 0x140254600, [+0xe0]=this),
 *   +0xf0/+0xf8 (row buttons), +0x100 (editbox), +0x108 (parent scroll owner for 8faff0),
 *   +0x110/+0x118 (group buttons), +0x70 (0x14024b170 obj), +0x78 (0x140244900 obj).
 * row builder 0x140253260: (container 0xa8 via 0x140247fa0) + (label 0xc8 via 0x140246ab0)
 *   + (button 0x100 via 0x14024a320 point_button); returns button; E8 x4 slot1-only.
 * shared slot30 0x140250fd0: ring {buckets+0x60,cap+0x68,head+0x6c,count+0x70}; owners
 *   tool_shelf vt 0x140b623e8 and data_table vt 0x140b1f558 (verified raw COLs s64).
 * file_grid slot30 0x140254420: rows {+0x58,+0x60,+0x64,+0x68}; C virtual_240 concurred. */

/* H s65 (2026-12-09) file_grid +0xe8 dropdown + show/refresh + nest/layout/spacer (UI-rate, no GL).
 * file_grid [this+0xe8] = c_ui_element_dropdown_list<uint> (vt 0x140b501d8, alloc 0x100, ctor 0x1408d37c0).
 *   dropdown fields (ctor): +0x08/+0x0c floats, +0x10 float, +0x14 float, +0x18 dword, +0x1c word=1,
 *     +0x28 float 1.0, +0x90 byte 0xff, +0x94 float, ring +0xa0..+0xd8 (zeroed), +0xd4 dword arg,
 *     +0xd8 file_grid fnptr (0x140254600 thunk), +0xe0 file_grid owner ptr, +0xe8 string, +0xf8 dword 0.
 *   Items ring in dropdown: buckets+0xa0, cap+0xa8, head+0xac, count+0xb0, 16B entries @+0xb8
 *     (refresh: [dd+0xd0]=0 selection reset, slot idx [dd+0xc4]%[dd+0xc0]).
 * file_grid fields touched: +0x58/+0x60/+0x64/+0x68 rows ring (show compaction), +0x90 cols cap,
 *   +0x94 cell float, +0x98 int, +0xb8/+0xbc ints, +0xc0 gate, +0xd8 dropdown-store dword (refresh arg),
 *   +0xe8 dropdown ptr, +0xf0/+0xf8 row buttons, +0x100 editbox, +0x108 parent, +0x110/+0x118 group btns,
 *   +0x120 mode dword (show dispatch 0/1/2), +0x138 tail-forward ptr, +0x11b per-row byte, +0x119 per-row byte.
 * row builder helpers: nest 0x140248890 (push label + store [cont+0x68]=label + tail row_layout),
 *   row_layout 0x140248900 (3 mode arms on [cont+0x9c]: 0/1, 2, 3; tail 0x140248f10 slot30 kick),
 *   spacer 0x140250e50 (rectangle 0xff27292a 0x60 obj, pushes [cont+0x30] ring + [cont+0x60] ring).
 * dropdown thunk 0x140254600: if [dropdown+0xe8]==0 ret else jmp show @0x140255830 (rcx<->rdx swap).
 * Evidence: scratch/objdump_{8d37c0_e8obj,254600,254620,255830_full,255a30,255cc0,255ee0,248890_248900,250e50}_s65.txt, scan inline E8/qword/LEA censuses s65. */

/* --- H s66: light setup fns are setup-only (no draw in body) + dropdown/mode-layout heads ---
   light_spot_flare_draw_setup @0x14068ac10 (190b): UseProgram+enable loop, Uniform1i(0),
     ActiveTexture(0)+BindTexture([r8+0x60]), tail UniformMatrix4fv. Zero draw calls.
     AMD gate precedes sole caller @0x1406dc570 (cmpb [r13+0x2d18] @0x1406dc515 + [r12+0xd9]).
   light_omni_volume_draw_setup @0x140688c00 (546b): UseProgram+enable, 2x Matrix4fv,
     4x Uniform1i, texture units 0..3 (divl fetch idx=[r9+0x54]%[r9+0x50]), 2x Uniform3f.
     Zero draw calls, ret. TWO callers: @0x1406dccd5 (AMD-gated) + @0x1406dcea4 (NO 0x2d18
     gate in preceding window -- second-site gate context unread; do not claim all omni
     draws are AMD-skipped).
   light_spot_volume_draw_setup @0x14068a590 (525b): UseProgram+enable, 2x Matrix4fv,
     4x Uniform1i, ActiveTexture(0/3)+BindTexture x2, 4x Uniform3f/1f tail incl.
     global float [0x140cfe3c4] += [0x140bb3e0c]=1/60 per call (time accumulator, bits
     0x4229cf observed -- recorded as memory-store addss, semantics = observed).
     Zero draw calls. Sole caller @0x1406dd018 AMD-gated (cmpb @0x1406dcf96).
   ocean_water_draw_setup_heavy @0x1406782b0 (1454b, 49 calls): UseProgram+enable,
     3x Matrix4fv (+0x140178570 fixup), 2x Uniform1i, textures 0/1/2, ~28 Uniform3f/1f
     (holders [+0x58..+0x110]), divss /255.0f x2, calls 0x1409b379c x2 (unidentified).
     Only branch: test rbp,rbp je skip @0x1406784bc. Zero draw calls, ret.
     TWO callers: ocean chunk @0x1406ddee7 + tile funnel @0x1406e3f5b.
   file_grid mode layouts 0x140255cc0 (m0,537b) / 0x140255a30 (m1,653b) / 0x140255ee0 (m2,537b):
     identical head gate (r8!=0 && [grid+0xd8]!=0, sel=([r8+0xac]+[r8+0xd0])%[r8+0xa8] divl,
     -1 cmp) + identical tail (string build/memcmp/[rax+0xf0]/free/tail 0x1408b24c0).
     Mode1 row loop additionally calls 0x140255450 x2. Mode2 has 2 rets vs 1. Physical
     mode names NOT assigned (no string evidence). E8 x1 each (show dispatch arms).
   dropdown_list slot1 @0x1408d3080 (1744b, slot-only): builds 9 children (5 inline push,
     1x 0x14024b170, 2x string-copy+register, final alloc tail unread beyond head window).
   scroll_container slot30 @0x14024c6a0 re-confirmed s66 (s62 clauses exact).
   Dropdown clear 0x1408d2bc0 / append 0x1408d2cd0 heads still UNREAD. */

/* --- H s67: dropdown clear/append + rand + file_grid mode row semantics (all UI-rate, no GL) ---
   dropdown fields (this=dropdown_list<uint> vt 0x140b501d8): +0x90 byte, +0x94 float,
     +0x98 backing element ptr,
     tombs ring @+0xa0 {buckets+0xa0,cap+0xa8,start/head+0xac,count+0xb0, 4B/entry idx dwords},
     items ring @+0xb8 {buckets+0xb8,cap+0xc0,start+0xc4,count+0xc8, 16B/entry {ptr,len}},
     +0xd0 selection dword, +0xd4 dword tag (append checks [dd+0xc8]==1 i.e. items-count==1 -> 0x140246f00).
     clear (0x1408d2bc0): release [this+0x98] via [vt+0x10], free tombs buckets, clear items via 0x1408db930,
       [this+0xd0]=0, alloc 0x98 backing (vt 0x140b5ded8), register, [vt+0x128], leaf slot30, tail [this.vt+0xf0].
     append (0x1408d2cd0): tombs push idx (4B), items push {str copy, len}, alloc 0x88 list_item row
       (vt 0x140b62160 .?AUlist_item@?$c_ui_element_dropdown_list@I@@, slot30 0x1408e0250),
       row string @+0x58, tag @+0x80 = [dd+0xd4], push backing rings +0x30/+0x58, height accum,
       [row.vt+0xf0] height-gated, tail [backing+0x88/+0x90].vt+0x110 + jmp 0x14024c770.
   msvcrt_rand_lcg @0x1409b379c: MSVC rand() (state[+0x28]*214013+2531011, (>>16)&0x7fff); E8 x605.
     Ocean setup: ((rand()&0x7fff) as float)/32767.0f [0x140bb4d94]=0x46fffe00 -> [0,1] Uniform pair.
   file_grid mode layouts: shared gate (dropdown sel via divl) + Loop A (-1 arm) + Loop B (name-match)
     + tail event (0x1408b24c0, fnptr 0x140254ed0 modes0/1, 0x140254f20 mode2).
     Mode0 LoopA: highlight iff byte [[row+0x120]]==0. Mode1 LoopA: highlight iff pred(row) && byte==0
       (pred = 0x140255450, unread). Mode2 fallback: all rows highlighted unconditionally.
     Row fields: +0x120 name-str ptr, +0x128 name-len dword. Physical mode names unassigned. */

/* --- H s68: file_grid mode1 predicate + dropdown backing/list_item classes (all UI-rate, no GL) ---
   file_grid_row_matches_search (0x140255450): args rdx=row base (fields +0xc8 name bytes,
     +0xd0 len, +0xe8 rfind base, +0xf0 len), r8=search MSVC string ptr; rcx input never read.
     (Row +0x120/+0x128 are LoopB fields on the same row object -- distinct offsets, same object.)
     Steps: (1) copy [row+0xc8] string (len [row+0xd0]) into local, lowercase A-Z via (c-0x41)<=0x19 test (+0x20)
       @0x1402554c2-d8; (2) strtok_r-like scan 0x14017bf60(rowstr, out_tok, "abcdefghijklmnopqrstuvwxyz0123456789 "
       @0x140b1a7e8) @0x1402554e9 -> token string @rbp-0x28; (3) strstr(token, search) @0x140255516
       -> hit = return 1 immediately @0x140255528;
     (4) else rfind '\' in [row+0x120] via 0x1409a5050 @0x140255560 backwards from end (len [row+0xf0]):
       split suffix on '.' via 0x14017c6e0 @0x14025564d (pred "." @0x140ae1f54);
       (5) same for '/' @0x140b851a4: stem/tail via 0x1409a5050 @0x1402555b0 + split @0x14017c6e0;
       pick larger index -> suffix after last separator; require strstr(suffix,search)!=NULL;
     (6) require strstr(stem_token, search)!=null @0x140255787 -> 1 else 0 @0x1402557ee.
     Tokens = strtok_r over charset incl space (alnum+space): filename/stem tokens, search-string
     substring test against stem+extension tokens, case-insensitive on row side only (search NOT lowercased).
     Sole callers: layout_mode1 LoopA @0x140255ac5, LoopB @0x140255b91, fallback @0x140255c90.
   dropdown backing [dd+0x98]: c_ui_element_dropdown_list<uint>::list_box (vt 0x140b5ded8,
     COL 0x140bdbf70 -> TD .?AUlist_box@?$c_ui_element_dropdown_list@I@@ raw decode s68).
     Slots: +0x00 0x140619850, +0x08 0x1408e0750 (slot1), +0xf0 0x140251490 (shared leaf slot30),
     +0x128 0x140251420, +0x130 0x1408e05c0. 39 plausible slots (0..38).
   list_item row [row]: vt 0x140b62160 (.?AUlist_item@?$c_ui_element_dropdown_list@I@@, re-verified s68).
     slot30 0x1408e0250 (109b): forward [this+0x68] slot30 unchanged @0x1408e0274, [this+0x70] unchanged
       @0x1408e0288, tail-jmp [[this+0x78].vt+0xf0] with r8=0 iff byte[this+0x84]==0 else raw @0x1408e0294-2b6.
     slot1 0x1408e02c0 (768b): builds +0x68 (0xc8 via 0x14024b170, colours 0xff5678c0/0xffb49140, stored
       @0x1408e03b1), +0x70 (0xc8 via 0x140246ab0 label, string from row+0x58 copy, stored @0x1408e04a2),
       +0x78 (0xc8 via 0x1402458e0, string "main_ui_rectangle_outline" @0x140b1b0d0, stored @0x1408e057f),
       pushes all into [this+0x30] ring, [vt+8]/[vt+0xe8] each, [this+0x14]=max([this+0x14],[child+0x14]).
     Shared body: qword 0x1408e0250 x33 vtables binary-wide (shared UI slot30 family).
   Evidence: scratch/objdump_{255450,8e0250,8e02c0,17bf60,17c6e0}_s68.txt. */

/* --- H s69: string16 ring clear + list_box slot1 (shared across 33 instantiations) ---
   string16_ring_clear_and_free @0x1408db930 (logical body to ret @0x1408db9b5, pdata
     fragmented 8db93c/994b/998a/99b6): ring {buckets+0x00,cap+0x08,start+0x0c,count+0x10},
     entries 16B {ptr+0x00,len+0x08}. Per-slot if [elem]!=0 free 0x1409b6ac0 + [elem+0x08]=0,
     divl cap per slot; then free buckets when cap!=0. E8 x171 + E9 x2 binary-wide.
     Dropdown clear uses it on items ring @dd+0xb8 (stride 0x10 confirmed).
   list_box slot1 @0x1408e0750 (shared body, qword x33 at slot+8 of every
     list_box<e_*,E,H,I,Umm_string,Uvec3_s32,window_resolution,...> vtable):
     head call ui_element_build_background_rectangle @0x1402511c0 (alloc 0x60 rectangle
       0xeb141616, floats [this+0x78/0x7c], -> [this+0x58], E8 x85 binary-wide);
     own 0x60 rectangle (0xeb141616, floats [this+0x10/0x14]) -> [this+0x88];
     alloc 0xb0 scroll_container via 0x14024bd20 -> 0x1408fade0 -> [this+0x90].
     Append rings @backing+0x30/+0x58 live inside the scroll_container (built by
     0x14024bd20), not the list_box object itself.
   Evidence: scratch/objdump_{8db930_window,8e0750_listbox_slot1,2511c0_full}_s69.txt,
     inline pefile E8/qword/COL censuses s69. */

/* --- H s70: rectangle slot30 + scroll_container slot1 residuals (16:35 "next step" closures) ---
   rectangle slot30 @0x140245430 (no pdata entry; E8/E9 x0, qword x3 owners):
     rectangle vt 0x140b9d840, icon_rectangle vt 0x140b12a08, image vt 0x140b78570 (all +0xf0).
     Body (14 instrs, ret @0x140245443): cmp byte[this+0x5c],r8b; je ret;
     [this+0x5c]=r8b; byte[this+0x1c]=(r8b!=0). No dispatch to children (leaf flag store).
     So bg-rectangle slot30 fan-outs terminate here (ui_element_build_background_rectangle
     rectangles all land in this 19-byte store).
   scroll_container slot1 @0x14024be20 (pdata 24be20-24c128; slot-only):
     builds [this+0x80] empty_scroll_receiver (alloc 0x58, vt 0x140b1abc0,
       slot30 0x14024bd10, slot1 stub), [this+0xa0] (alloc 0xb8 via 0x140244080,
       colour 0xff27292a) and [this+0xa8] scrollbar (alloc 0x78, vt 0x140b50070,
       slot30 0x140246760); ring-pushes receiver+scrollbar into [this+0x30]
       (divl idiom @0x14024bf19/@0x14024c0c8); tail-jmp scrollbar slot30 r8d=0.
     Append's backing rings @+0x30 = this +0x30 ring (receiver/scrollbar members);
     @+0x58 = scrollbar's own ring (built by scrollbar ctor chain, not slot1).
     Interior of 0x140244080 (+0xa0 child class) UNREAD -- recorded open, not guessed.
   Evidence: scratch/objdump_{245430_rectslot30,24be20_scrollslot1}_s70.txt. */

/* --- H s73: slot0 scalar-dtor clones + background ctor/pulse target (all UI-rate, no GL) ---
   slot0 template (57b, both pdata, unwind 0x140c1d7d4): call base dtor
     0x1401e0530(this) (ring this+0x30 clear via 0x14089da60, free buckets,
     restamp 0x140b93570); if flags&1 sized-free(size) via 0x14095c65c->
     0x14015a780. Instances: background 0x1402467a0 size 0x70 (qword x7
     slot0: bg/input_box/notification_icon/grid/unlock_group/
     section_properties/text_loading_icon); scrollbar 0x140246a70 size 0x78
     (qword x8 slot0: scrollbar/map_tooltip_content/research_information/
     vehicle_editor_paint_button/color_picker_paint_button/checkbox/
     microproc_selector_list_item/incapacitated_menu). Byte compare s73:
     52/57 identical, sole semantic diff = free-size imm (0x70 vs 0x78).
   background ctor 0x140246500 (217b, E8 x1 pause slot1): stamp chain to
     vt 0x140b5cc68; tail +0x60=stack colour, +0x64=0 counter, +0x68=15
     target (hardcoded), +0x6c=stack flag byte. 41 inline stamps identical
     (+0x68=$15; movl/qword $0,[reg+0x68] x0 near any bg-LEA, scan_h73c).
   pulse slot3 0x140246700 (85b, NO pdata; qword x1 @bg vt+0x18): counter
     steps 1/tick toward target gated by byte+0x6c, r8d=trunc((255.0f/
     target)*counter), tail-jmp [vt+0xf0]. Target-zero unreachable:
     target immutable post-build (toggles 0x14066b900/0x14069d850 write
     +0x64/+0x6c only). TU layout bg: +0x58 child ptr, +0x60 colour dword,
     +0x64 counter, +0x68 target=15, +0x6c on-flag byte, sizeof 0x70.
   Evidence: scan_h73{,b,c}.txt, objdump_{2467a0_bg_slot0,246a70_sb_slot0,
     246500_bgctor,246700_pulse,1e0530_dtorbase}_s73.txt (+ bgwin windows). */

/* --- H s72: shared slot30 second owner (all UI-rate, no GL) ---
   slot30 @0x140246760 (57b, pdata 246760-246791) qword x2: scrollbar vt
   0x140b50070+0xf0 (@0x140b50160) AND background vt 0x140b5cc68+0xf0
   (@0x140b5cd58); E8/E9 x0 (s72 census, scratch/scan_h72.txt). Background
   COL [vt-8]=0x140be5bf0 -> TD .?AUc_ui_element_background@@ (raw s72);
   C virtual_24 @0x140246700 + scrollbar virtual_240 concur. The +0x58
   forward dispatches differently per owner: background +0x58 = rectangle
   (vt 0x140b9d840, built slot1 @0x1402465e0, tail-jmp slot30 with
   r8b=(byte+0x6c!=0)); scrollbar +0x58 = capsule_vertical (vt 0x140b7afc0,
   built slot1 @0x1402467e0 via 0x140244080, plain-ret). Body: forward
   [[this+0x58].vt+0xf0] then byte[this+0x1c]=(r8b!=0); no null test.
   Both slot0s share body 0x1402467a0/0x140246a70-class ring? (qword census
   only; bodies not compared s72). Evidence: scan_h72.txt,
   objdump_{bg_slot1_2465e0,sb_slot1_2467e0}_s72.txt. */

/* --- H s71: scroll slot1 children classes + scrollbar/receiver slot30 (all UI-rate, no GL) ---
   [scroll+0xa0] class = c_ui_element_capsule_vertical (vt 0x140b7afc0, COL 0x140bd8998 ->
     TD .?AUc_ui_element_capsule_vertical@@; slot0 0x1402448b0, slot1 0x140244190,
     slot+0x20 0x140244520 draw (calls 0x1401bb820 + 0x1401bb8b0, texture [this+0xa0],
     alpha byte+0xac, disable loop @0x140244600-61c, UseProgram(0) tail -- C virtual_32 concurred),
     slot30(+0xf0) 0x140244710 (C virtual_240: byte+0xac==arg? ret : [this+0xac]=arg,
     byte+0x1c=(arg!=0) -- re-verified in s71 draw dump tail), slot+0x128 0x1402446c0,
     slot+0x130 0x1402446f0). Ctor 0x140244080 stamps mm_ui_element->composite->composite_ext->
     capsule_vertical; geometry subobj @+0x58 stamped mm_drawable_geometry<pos_uv_clr> vt
     0x140b0a440 then mm_drawable_geometry_quads<pos_uv_clr> vt 0x140b1a2d0 (both 1-slot
     vtables, slot0 0x1408de7f0 / 0x140244050); colour dword @+0xa8, alpha byte @+0xac=0xff.
     E8 x4 (@0x140246829/@0x14024bf9e/@0x14024d691/@0x14024dd71).
   scrollbar slot30 @0x140246760 (57b): forward [[this+0x58].vt+0xf0] then
     byte[this+0x1c]=(r8b!=0). No null test. Qword x2 (scrollbar vt + one sibling owner,
     sibling COL not decoded s71 -- count only).
   empty_scroll_receiver slot30 @0x14024bd10 (NO pdata; 10 bytes to ret): byte[this+0x1c]=(r8b!=0)
     only. Qword x1 @vt 0x140b1abc0+0xf0. Contrast rectangle slot30 (s70): receiver stores
     visible byte directly; rectangle caches scale byte +0x5c first.
   Evidence: scratch/objdump_{244080,246760_scrollbarslot30,24bd10}_s71.txt. */

/* s75: uniform-block binding (per-draw GetUniformBlockIndex "instance_data").
   Both instanced helpers (0x14092b630 funnel blocks 2/3, 0x14067f9e0 fish
   dispatcher chunk) call glGetUniformBlockIndex(prog, "instance_data" @0x140af96b8)
   -> glUniformBlockBinding(prog, idx, 0) per draw, then chunked
   glBindBufferRange(0x8a11, 0, buf, idx*stride, min(rem,1000)*stride) +
   glDrawElementsInstanced. No link-time cache: create_and_link @0x1401b0250
   resolves only uniforms (0x58 table, [0x140ce6ea0] @0x1401b056b) + attribs
   (0x460/0x468 tables, [0x140ce6e08] @0x1401b05a2); descriptor builders push
   name ptrs into those tables and never a block index. Program object has
   no block-index field located (uniform table is {name,loc} 8B pairs from
   +0x58, count at +0x458; attrib table 16B pairs from +0x460, count +0x4e0).
   Fix shape: resolve once at create_and_link (add {name,idx} table or one
   dword field) and bind point 0 once per program activation; chunk
   BindBufferRange stays per-chunk (matrix data changes per chunk).
   TexSubImage2D IAT [0x140a97628]: exactly 1 site (cooldown container slot1
   0x14020f7d0 @0x14020f823); no per-frame texture streaming exists. */

/* s76: deferred texture events (TexSub/TexImage pair) + full GL surface.
   c_resource_manager_deferred::event_update_object_texture_region (2-slot vt
   0x140b90260, COL 0x140bf44f8 -> TD .?AUevent_update_object_texture_region@
   c_resource_manager_deferred@@): slot0 0x140210f60 (scalar-deleting dtor,
   frees [this+0x10] gated on [this+0x18]!=0, sized-free 0x38), slot1
   0x14020f7d0 (108b; binds [[this+8]+8] tex, TexSubImage2D sub-rect
   x/y/w/h=[this+0x28/2c/30/34] fmt=[this+0x24] src=[this+0x10], unbind tail).
   Sibling event_update_object_texture (vt 0x140b4aad0, COL 0x140be2080):
   slot0 SAME 0x140210f60, slot1 0x14020f760 (identical head; TexImage2D
   IAT [0x140a97670] @0x14020f7b3, full image). Both slot1s slot-dispatched
   (E8/E9 x0), deferred-event/drain-rate, not per-frame.
   Fish descriptor tail (builder 0x14067fc90): 15 slot stores (attrib x3
   +0x10/18/20; uniform x12 +0x28..+0x80: mat_world_prev/next, flop,
   time_phase, anim_scale, anim_vertex_offset, light_phase, light_factor);
   define helpers on byte [slot+0x88] (VELOCITY_ENABLED gate) + byte
   [slot+0x89]=r9b (IS_ADDITIVE via 0x1401b0150 x2); output-descriptor
   pushes onto program [prog+0x4e8] ring {gnormal_light_factor_out,
   gcolor_out, gvelocity_out (gated [slot+0x88]!=0)}.
   Full-surface census (scan_h76.txt, bounded FF+load prefilter over 944
   names): 88 names with FF calls; the rest loader-stores-only (849 at
   exactly 2 stores). No DispatchCompute/MultiDraw/Indirect/BufferStorage/
   FenceSync/VertexAttribBinding/VertexAttribDivisor game sites;
   glMapBuffer loads=8 all in 0x1407fc5c0, glUnmapBuffer FF=4 same fn. */

/* s77: glActiveTexture 138 sites / glBindVertexArray 1 site RE-CONFIRMED (closes s76 caveat); glBindFramebuffer pass-boundary binds (0x1406e24b0 x5, 0x1406e66e0 x4, 0x1406d4b10 x2, sim core x1); present @0x140897404 inlined glfwSwapBuffers call [win+0x248] (startup init 0x140897330 + native Present slot +0x248 is GLFW platform fn ptr, not DXGI); glass fn 0x14008e620 is a GLFW platform query (IAT calls 0x140a974b0/a8/c8), not present. */
/* --- H s78: texture format maps corrected + present per-frame correction (no new GL cost) ---
   texture_set_raw_data_descriptor @0x1401ad4a0 (431b): edx switch sub1/sub1/cmp3:
     fmt1->1B/px, fmt2->4B/px, fmt5->16B/px (lea 0xd+rbx=3), fmt3/4/other SKIP copy.
   texture_upload_to_gl @0x1401ad6d0 (1425b): [image+0] switch sub/sub/sub/cmp2:
     fmt1=RGB ubyte (0x1903/0x1401, w*h), fmt2=RGBA ubyte (0x8c43|0x1908 by [img+4]),
     fmt3=Compressed per-mip loop (0x8c4f|0x83f3 by [img+4], levels=[img+0x20]),
     fmt5=float (0x881a/0x1908/0x1406, w*h<<3); fmt4/other=no TexImage.
     Tail: fmt!=3 && [tex+0x54]==2 -> glGenerateMipmap + >>2 counter add.
     Prior glosses numbering the compressed arm as fmt4 are WRONG (it is fmt3).
   Present: per-frame copy is in frame-loop tail fn 0x1408e08d0 @0x1408e1109
     (call *[win+0x248], win=[app+0xda0], guards [0x140ced670]/[win+0x1f8]);
     startup copy @0x140897404 in init fn 0x140897330. s77 "startup-only" withdrawn.
   move_owned_ptr_fields_to_list @0x1406bccd0 (1715b): detach-move of 9 owned ptr
     fields ([src+0x00..0x50] stride 0x10 x6 + [src+0xe188/e198/e1e8] x3) into 0x10
     wrapper nodes (vt 0x140bb02b0/0x140b83b98 stamps) pushed via 0x1408f4750 on
     list owner; lead pairs zeroed. No GL. Evidence: objdump_tex_s78.txt,
     objdump_1ad6d0_s78.txt, objdump_present_tail_s78.txt, objdump_6bccd0_s78.txt. */

/* --- H s79: deferred destroy-event wrapper + glBindTexture count + tile two-half (no new GL cost) ---
   event_destroy_object vt 0x140b83b98 (COL 0x140bc9160 -> TD 0x140cdfb60
     ".?AUevent_destroy_object@c_resource_manager_deferred@@"): slot0 0x140210d80
     (47b, shared x3 atlas/geometry/destroy; sized-free 0x10), slot1(+8) 0x14020f1c0
     (50b: unregister container via [cont].vt+8 then tail-jmp slot0(cont,1)).
   base event vt 0x140bb02b0 (COL 0x140bc3f40 -> TD ".?AUevent@c_resource_manager_deferred@@"):
     slot0 0x140210d50 (43b, sized-free 0x8), slot1 0x1409a09cc (26b, qword x260 shared, unbodied).
   => 0x1406bccd0's 0x10 nodes are destroy-events; drain (not the producer)
     unregisters+deletes held containers (geometry erasure off-caller, teardown-rate).
   glBindTexture IAT 0x140a97710: 144 FF15/25 raw / 142 disassembly (s23); withdraws s77 "165".
   tile_build_context_frustum_gated 0x1406e19e0 (sole E8 0x14088a5d5 in
     c_world_editor_render_pass): head=ring walks + ui quad appends (C half),
     tail=frustum planes + tile_region_element_push (H half); zero comiss in dump.
   Evidence: objdump_{210d50_slot0pair,20f1c0_destroyexecute,6e19e0_gate}_s79.txt. */

/* s80: occlusion-query / sync / compute census (scratch/scan_h80b.py/.txt).
   All query globals (__glewGenQueries 0x140cec3f0, __glewBeginQuery 0x140cec328,
   __glewEndQuery 0x140cec3b8, __glewDeleteQueries 0x140cec3a8, __glewGetQueryiv
   0x140cec498, __glewGetQueryObjectiv 0x140cec460, __glewGetQueryObjectuiv
   0x140cec480, __glewIsQuery 0x140cec4c0, indexed trio 0x140ceb070/088/0a0,
   i64v/ui64v 0x140ceafc8, QueryCounter 0x140ceafe8, NV occlusion family
   0x140cebde0/be08/be40/be58/be68/bea8) and sync globals (__glewFenceSync
   0x140ceadc8, ClientWaitSync/DeleteSync 0x140ceada0, WaitSync 0x140ceae08,
   IsSync 0x140ceadf8, GetSynciv 0x140ceade0): ZERO game-code sites each
   (GLEW loader store only). No GPU occlusion, no fence waits; CPU AABB cull only.
   Compute/multi-draw also loader-only: DispatchCompute 0x140ce8a80,
   MultiDrawArrays 0x140cebe98, MultiDrawElements 0x140cebeb8,
   BindImageTexture/MemoryBarrier 0x140cea9d0, DrawArraysInstanced 0x140ce7ba0.
   GenVertexArrays 0x140ceb1e0: loader + 1 game site @0x1401bda0c in
   graphics_context_init 0x1401bd750 (startup default VAO, paired with sole
   BindVertexArray site @0x1401bda18). DrawElementsInstanced 0x140ce7bb0:
   loader + 2 game sites @0x14067fc31 (tail frag 0x14067fbcf-0x14067fc46,
   after fish fn 0x14067f9e0) and @0x14092b771 (render_draw_mesh_indexed_b
   0x14092b630); both <=1000 chunks with BindBufferRange + per-draw
   GetUniformBlockIndex (standing cache proposal). */

/* --- H s81: file_grid mode bodies + tail callbacks + spacer/refresh/tail + fog uniform (no new GL cost) ---
   c_ui_element_file_grid layout modes (show/layout dispatch only; sole caller = show fragment):
     mode0 0x140255cc0 (537b, E8 @0x14025587b): gate dropdown+items non-null, sel divl,
       LoopA byte-gated, LoopB exact-match, tail cb 0x140254ed0.
     mode1 0x140255a30 (653b, E8 @0x140255871): same gate/LoopB + predicate 0x140255450
       (lowercase/tokenize/strstr; E8 x3 mode1-only) gating LoopA/LoopB/fallback; tail cb 0x140254ed0.
     mode2 0x140255ee0 (537b, E8 @0x140255867): LoopA=mode0, fallback unconditional 0xff,
       tail cb 0x140254f20 (name comparator).
   tail callbacks (fnptr in stack event {vt 0x140b867c8, cmpFn} -> 0x1408b24c0 helper, E8 x12):
     0x140254ed0 (68b, NO pdata): flag byte+0x1c then len dword+0xc0 comparator -> 0/1/2 (modes 0/1).
     0x140254f20 (465b, pdata): copy+lowercase both names, lexicographic walk -> 0/1/2 (mode2).
   spacer 0x140250e50 (379b, E8 x22): alloc 0x60 rectangle (vt 0x140b9d840 COL 0x140bed748 ->
     TD ".?AUc_ui_element_rectangle@@"), colour 0xff27292a, pushes [cont+0x30]+[cont+0x60] rings.
   refresh 0x140254620 (318b, E8 x16+E9 x2 s81 census): dropdown clear+refill, id 0xa99 head item.
   row-layout tail 0x140248f10 (213b, E8 x1+E9 x3): 255-scale trunc, [this+0x58]/[this+0x68] slot30 fanout.
   fog: no legacy glFog (no GLEW entry, no IAT slot); "fog_density" @0x140af7730 is a per-program
     uniform NAME (LEA x12 in 0x14067xxxx draw fns); locations resolved once in
     mm_resource_program::create_and_link via sole game site [0x140ce6ea0] @0x1401b0561.
   Evidence: scratch/scan_h81*.txt, objdump_{255cc0_full,255a30_full,255ee0_full,254ed0_cb,254f20_cb,
     250e50_spacer,254620_refresh,248f10_tail,uniformloc,fogdens_a,fogdens_b}_s81.txt. */

/* --- H s82: file_grid sort wrapper + mode setters + weather-override keys (no new GL cost) ---
   ring_sort_by_fnptr_comparator 0x1408b24c0 (326b, pdata 8b24c0-8b2606; E8 x12):
     unlocks delegate [event+0x38].vt+0x20 + zeroes it on every path (count<=1 @28,
     post-sort @25ea, leaf-segment in worker/recursive @8e4e..). Sort core:
     worker 0x1408e4e10 (252b, E8 x2) picks pivot = lo + (rand16 % (hi+1-lo)) via
     msvcrt_rand 0x1409b379c (s67) + idiv, swaps ring[lo]<->ring[mid], calls partition
     0x1408efe90 (308b, E8 x1); recursive 0x1408e4f10 (322b, E8 x4 self-2) recurses
     (lo,p)+(p+1,hi) with delegate lock [vt+0]/unlock [vt+0x20] bracketed per segment.
     Partition invokes [[ctx+0x38].vt+0x10](elemLo, elemMid/Hi) (0=less,1=greater,
     7 divl sites) -- the cmpFn unpacked from stack std::function event
     (vt 0x140b867c8 = std::function<e_sort_compare_result(file_thumbnail const&,...)>,
     COL 0x140beb080, raw decode s82) built by file_grid layout tails @0x140255e66 etc.
   file_grid mode field [grid+0x120] (ctor zeroed @0x1402531fa, prev-mode +0x124):
     mode0 handler 0x140253f20 (slot33 @vt+0x108): +0x110 button (label id 0xa95
       "Sort: None" @0x140b0e5a8, reg @0x140208578) -> set 0 @0x140253fad + show 0x140255830.
     mode2 handler (same fn): +0x118 button (id 0xa98 "Sort: A to Z" @0x140b0e5e0,
       reg @0x1402085c3) -> set 2 @0x14025402d + show.
     mode1 handler 0x140254060 (slot3 @vt+0x18): editbox [grid+0x100] text vs
       [grid+0x128] search string memcmp==0 @0x140254238 && [grid+0x120]!=1 ->
       set 1 @0x140254291 + show @0x1402542a2 (toggle-restore via +0x124 swap @0x140254316
       if [grid+0x130]!=edi). Label id 0xa96 "Sort: Active" @0x140b0e580 (reg @0x140208591)
       is the mode1-associated UI string; mode2="Sort: A to Z" (id 0xa98), mode0="Sort: None".
     NOTE: "Sort: Date" @0x140b0e600 (id 0xa97) has NO mode arm in show dispatch
       (mode switch @0x140255846-880 handles only 0/1/2+default-skip) -- recorded, not guessed.
   weather_override_get_set_fields 0x1402c3160 (547b, E8 x1 @0x1409281cd + E9 x2):
     four float fields {+0x94 fog, +0x9c rain, +0xa4 wind, +0xa8 wind_dir} with keys
     override_fog_factor/override_rain_factor/override_wind_factor/override_wind_dir
     (@0x140b60170/c0/a8/e0, LEA-verified s82); mode=[r8+0x20]: 0=settings lookup
     0x1408f3de0 default 0.0f (skipped when byte+0x24==1 && field!=0), 1=stream copy.
   Evidence: scratch/scan_h82*.txt, objdump_{8b24c0_full,8e4e10,8e4f10,8efe90,
     fogtoken_fn,modelabels_full,slot3_254060}_s82.txt. */

/* --- H s83: file_grid prev-mode field + Sort:Date + weather/settings entry dispatch ---
   file_grid [grid+0x120] mode (0 None / 1 Active / 2 A-to-Z, show dispatch 0x140255830
     arms 0->0x140255cc0, 1->0x140255a30, 2->0x140255ee0) and [grid+0x124] prev-mode:
     binary-wide disp32-0x124 census (scan_h83.txt: 215 raw -> 120 verified):
     grid-range (0x14025xxxx) mem accesses = exactly 5, all in the two setter fns
     0x140253f20 (writes @0x140253fa7/@0x140254027) and 0x140254060
     (write @0x14025428a, read @0x1402542fd, write @0x140254310). Show dispatch and
     all three layout arms read [grid+0x120] only. So +0x124 is a local swap
     partner of slot3's toggle-restore, written-but-never-consumed elsewhere.
   "Sort: Date" (id 0xa97 @0x140b0e600): registered @0x1402085aa (sole rip ref,
     objdump-verified; whole-.text rel32 sweep x1), no mode arm, no reader.
   weather/settings chain: settings_section_apply_dispatcher 0x1405eba00 (798b,
     E8 x2 @0x1409274c8/590 + E9 x1 @0x140927638) calls per-section entry fns with
     rcx=section, r8=ctx, stack arg=lea field. weather_settings_entry_dispatch
     0x140928050 (pdata fragments 25b/19b/36b — inlined template shape, not 3 fns):
     mode [rcx+0x20]==0 -> scan [r8+0x30] node chain for key "weather"
     @0x140b5c978 (@0x14092806e); match -> jmp weather_override_get_set_fields
     0x1402c3160 @0x140928101; no match -> ret. mode!=0 -> alloc 0x60 entry
     (0x1408ed140 x2, {+0x28}=1), call 0x1402c3160, insert into [rdi+0x30/0x38]
     tree, ret. mode==1 -> tail-jmp 0x1402c3160 @0x14092826c.
     Sibling 0x140928280 key "missions_global" @0x140ba4b98 -> jmp 0x140926d20;
     sibling 0x1409284c0 key "ocean" @0x140ba4d78 (same template, not bodied).
   Evidence: scratch/scan_h83.txt, scan_h83b.py (inline), objdump_weather_surround_s83.txt,
     objdump_showdispatch_s83.txt. */

/* --- H s84: settings-section trio bodies (missions_global / ocean / dispatcher fields) ---
   missions_global target 0x140926d20: mode0 node-chain scan for "tracked_fires"
     @0x140ba3d60 + "f" @0x140ae1f58, ring of 0x28 nodes applying 0x1405d68e0
     (pos @0x140b1278c / world_pos @0x140b73a10 / objective_id @0x140ba3d08);
     mode1 u16-count stream build via "%s: %s" template @0x140ae18ee.
   ocean dispatch 0x1409284c0 (key "ocean" @0x140ba4d78) -> apply 0x1402bca60:
     float/int fields at obj+0xb3bbc..0x7f8b4 (tsunami_* + ocean_time,
     keys listed on SYMBOLS-H data line 0x140b5ff50; +0xb3bdc key unlocated).
   tech_tree dispatch 0x1409286f0 (key "tech_tree" @0x140ba4d58) -> 0x140910170
     ("active_research" @0x140b7a9b0): head census only, full key list not claimed.
   settings_section_apply_dispatcher 0x1405eba00: 18 sequential section applies
     over one flat section object (rbp), offsets listed on its SYMBOLS-H UPDATE
     line; tail scalars version/script_ui_id_counter/dlc.
   Evidence: scratch/objdump_{missionsglobal_target,oceanapply,oceantemplate,
     settingsdispatcher,techtreeapply,missions_ringfn}_s84.txt. */

/* --- H s85: ocean tsunami_type + tech_tree keys + dispatcher section-key table ---
   ocean_apply_tsunami_fields 0x1402bca60 field [obj+0xb3bdc] (int) = "tsunami_type"
     @0x140b600b8, via ocean_tsunami_type_get_set 0x14094efb0 (E8 x1 sole
     @0x1402bce01; mode0 find-by-key 0x1408da990 + atoi 0x1409b7964, create path
     formats "%lld" @0x140ae2d18 via 0x1400923b0). Closes s84 unlocated-key note.
   tech_tree_apply_active_research 0x140910170: complete key list =
     "active_research" @0x140b7a9b0 + child-section "r" @0x140ae2194 (lea
     @0x1409101a2/@0x140910210/@0x1409103a8); "%s: %s" @0x140ae18ee is format only.
   settings_section_apply_dispatcher 0x1405eba00 section keys (offset->fn->key):
     0xbba08 game_data, 0x6478 tiles(+seed), 0x10 vehicles, 0x6378 dynamics,
     0xbade8 weather, 0xbb4d0 missions_global, 0x68a0 ocean, 0xbb670 tech_tree,
     0xbb5a8 cargo(+zone child, fn 0x140928930 1339b single-pdata body),
     0x62c0 ropes, 0xbaef0 env_data, 0xbb3a0 volcano_manager, 0xbb3c8
     mineral_manager, 0xbd8 wildlife(+fish_uid), 0xbb3f0 oil_spill,
     0x218 test_location(+vehicle/object), 0x188 scripts. Full lea sites on the
     SYMBOLS-H dispatcher UPDATE line.
   Evidence: scratch/scan_h85.py, scan_h85b.py,
     objdump_oceantype_fn_s85.txt, objdump_cargo_fn_s85.txt. */

/* --- H s86: dispatcher delegate table (16 section fns) + cargo holder (0x1b0) ---
   settings_section_apply_dispatcher 0x1405eba00 (18 applies, s84/s85 offsets).
   Section-fn -> delegate(s) (E8/E9 sites this session, scan_h86 + objdumps):
     0xbba08 0x140927640 game_data      -> 0x140297840 (E9 @0x1409276f1/@0x14092785c, E8 @0x1409277bd)
     0x6478  0x140927870 tiles(+seed)  -> 0x140579e60 + 0x140922ee0 (see below)
     0x10    0x140927c00 vehicles      -> 0x1405571f0 (E9 @0x140927cb1/@0x140927e1c, E8 @0x140927d7d)
     0x6378  0x140927e30 dynamics      -> 0x140546910 (E8 @0x140927edb/@0x140927fa0, E9 @0x140928043)
     0x62c0  0x140928e70 ropes         -> 0x14051f890 (E9 @0x140928f21/@0x14092908c, E8 @0x140928fed)
     0xbaef0 0x1409290a0 env_data      -> 0x140310b10 (E9 @0x140929151/@0x1409292bc, E8 @0x14092921d)
     0xbb3a0 0x1409292d0 volcano_mgr   -> 0x140918200 (E9 @0x140929386/@0x140929500, E8 @0x140929462)
     0xbb3c8 0x140929510 mineral_mgr   -> *(*[stack+0x60]) vcall slot0 only (no direct delegate)
     0xbd8   0x140929730 wildlife      -> inline fish_uid only (0x1408bb0c0 + 0x1408f36c0 + 0x140923110 + 0x140923650)
     0xbb3f0 0x140929b30 oil_spill     -> 0x140312750 (E9 @0x140929be1/@0x140929d4c, E8 @0x140929cad)
     0x218   0x140929d60 test_location -> 3x 0x1408fe900 ("vehicle"/"object"/"zone" targets @rbx+0x110/+0x128/+0x140)
     0x188   0x14092a0d0 scripts       -> 0x140926380 (E9 @0x14092a186/@0x14092a300, E8 @0x14092a262)
   (weather/missions_global/ocean/tech_tree/cargo delegates already in s83-s85.)
   Tiles delegate pair (0x140927870, mode0 scan finds "tiles" node @0x140ba4b20,
     then child keys "seed" @0x140b17bb0): seed int via 0x1408f36c0 @0x14092792e
     into *([stack+0x70]); idx=[seed?]... [rbx+0x4c]%[rbx+0x48] divl @0x140927938;
     0x140579e60(rcx=rbx-base+idx*0x270, r8=entry, r9=node) @0x14092794e = per-tile apply
     (pdata 579e60-57a144, 740b; keys discovered_tiles @0x140b93d60 / purchased_tiles
     @0x140b93dc8); then 0x140922ee0(rcx=entry, r8=node, stack=&next-elem) @0x140927975
     = 25b stub (iterate-helper tail; same pair in create path @0x140927ac6/@0x140927aed
     and mode1 path @0x140927bc5 + jmp @0x140927bf4). So tiles section = seed scalar +
     per-tile iterate over discovered/purchased tile ring (0x270 elems).
   mineral_mgr delegate: mode0 scan finds "mineral_manager" @0x140ba4f90; match ->
     call *(*[ctxarg+0x60]) @0x1409295be with (rcx=[stack+0x60] obj, rdx=ctx,
     r8=entry, r9=node); create path same vcall @0x140929683; mode1 tail ->
     jmp *(*[stack+0x60]) @0x140929726 (rex.W jmp *(%rax) @0x140929726 objdump-verified).
     No direct E8/E9 delegate exists; the concrete target is a vtable slot0 on the
     5th-arg stack object -- do not cite a delegate address for mineral_manager.
   wildlife inline (0x140929730, 40b head fragment): mode0 scan finds "wildlife"
     @0x140b51590 node rbx; match -> 0x1408bb0c0(lea [r13+0x20]) @0x1409297d7 (clear/reset),
     then fish_uid int into [r13+0x738] via 0x1408f36c0 @0x14092980b (mode0, gated
     byte [entry+0x24]==1 && field==0 skip @0x1409297e3-f0); mode1 stream copy of the
     same int @0x140929837-868 (remaining>=4, dir byte [stream+0x14]).
     Create path @0x14092989a: node allocs (0x1408ed140 x2) + 0x140923110("fish"
     group apply @0x14092313c) + 0x140923650(fishing_hotspots @0x14092367c) @0x14092987c/893.
     Fish/fishing-hotspot helpers appear ONLY in the create path, not the mode0/mode1
     field paths. Second fish_uid lea @0x140929977/@0x140929ab1 belong to the NEXT
     section fn (oil_spill 0x140929b30 window bleed in raw scan -- not wildlife keys).
   test_location (0x140929d60): NO struct delegate; mode0 scan finds node, then
     3x 0x1408fe900(rcx=entry, r8=node, r9="test_location", stack0=child-key,
     stack1=&[obj+0x110/+0x128/+0x140]) @0x140929e2a/e50/e76 with child keys
     vehicle @0x140b858f8 / object @0x140b91c40 / zone @0x140b92fb8 (lea-verified).
     Mode1 arm reuses the same 3x call shape @0x140929f68/f8e/fb4 (objdump-verified).
     0x1408fe900 = generic child-node normalizer (pdata 8fe900-8fefe6, 1766b;
     first lea "value" @0x1408feaa4).
   cargo holder object (0x1b0, ctor 0x1405cfa20 488b pdata 5cfa20-5cfc08; E8 x10
     binary-wide: 0x1405e9259/2cc, 0x1405ea237/2af, 0x140731a5c/8a, 0x140732aab/b19,
     0x140928a74/d46 -- G/B/K/G-script cargo spawn sites + cargo dispatch; qword x0):
     floats 1.0f at +0x18/+0x2c/+0x40/+0x54 (@0x1405cfa43/52/61/70); two "%s: %s"
     @0x140ae18ee string slots at +0x58/+0x68 (reserve+copy @0x1405cfa86-af);
     doubles 1.0 at +0x98/+0xc0/+0xe8/+0x110; float 10.0 (0x41200000) at +0x150;
     tail string slot at +0x170 via 0x14017b550 @0x1405cfbc0; zeroed rest.
     Apply 0x1405cfc10 (2059b pdata 5cfc10-5d041b; E8 x4 all in cargo dispatch
     @0x140928abe/ca1/d95/e48; qword x0): fields (holder=rdi, entry=rbx):
       +0x00 unique_id @0x140b85770 (0x1408f36c0 @0x1405cfc61; mode1 stream 4B @0x1405cfc76)
       +0x04 (NO lea key in body; mode0 via 0x140952290 @0x1405cfcc9 -- key string unlocated, do not cite)
       +0x08 vehicle_parent_id @0x140ba22f0 (0x1408f36c0 @0x1405cfd3e)
       +0x58 display_name @0x140ba23d0 (0x1408f7410 @0x1405cfda4, temp-string via 0x14017b550)
       +0x68 tags @0x140af3078 (0x1408f7410 @0x1405cfde8)
       +0x78 spawn_position_world @0x140ba3720 (vec3d 24B: mode0 0x140191470 @0x1405cfe63;
         mode1 24B stream copy @0x1405cfe78-ebb; zero-skip via ucomisd @0x1405cfe29-54)
       +0x18,-0x69(rsbp) parent_relative_transform @0x140b91a68 (identity-default
         stack temp from consts 0x140bb54d0/5520/5830/5d90 @0x1405cfec4-eec -> 0x140911670 @0x1405cff0a)
       +0x98 transform @0x140b86c30 (identity-default stack temp from consts
         0x140bb5630/60c0 @0x1405cff0f-4d -> 0x1408ffe60 @0x1405cff6e)
       +0x118 (NO lea key; mode0 via 0x140940ef0 @0x1405cff9b -- key string unlocated, do not cite)
       +0x120 zone_box @0x140ba3700 (6x double zero-skip @0x1405d0020-6b; mode0 0x140192af0
         @0x1405d0087; mode1 via 0x140188c60 @0x1405d0097)
       +0x150 zone_radius @0x140ba29e0 (float; mode0 0x1408f3de0 @0x1405d00d6 def 0.0;
         ctor default 10.0f; mode1 4B stream @0x1405d00dd)
       +0x154 dynamic_object_id @0x140b12cd0 (0x1408f36c0 @0x1405d0136)
       +0x164 global_vehicle_id @0x140ba37f8 (lea @0x1405d01a4; 0x1408f36c0 @0x1405d01b2)
       +0x160 global_group_id @0x140ba3768 (lea @0x1405d0212; 0x1408f36c0 @0x1405d0220)
       +0x170 vehicle_button_name @0x140ba3110 (0x1408f7410 @0x1405d0281; ctor slot @0x14017b550)
       +0x180 vehicle_button_position @0x140ba38e0 (vec3: mode0 0x140191910 @0x1405d02df;
         mode1 12B stream (2x f64 + f32) @0x1405d02f9-338)
       cargo_zone_import_cargo_type_string @0x140ba3820 (via 0x1408fe350 @0x1405d0361,
         key lea @0x1405d0354; field ptr [rsp+0x28]=lea [holder+0x190] @0x1405d033c-43)
       +0x1a8 show_zone_on_map @0x140ba2600 (byte; mode0 0x140192ce0 @0x1405d0387;
         mode1 1B stream @0x1405d039c-f3)
     Mode word [rbx+0x20] per field (0=settings lookup with byte+0x24==1-and-equal
     default-skip, 1=stream copy with direction byte [stream+0x14]); unique_id arm
     reads mode from [r8+0x20] (rbx=r8 pre-swap, same entry object).
   Delegate first-leas (this session): 297840 difficulty_settings @0x140297875/game_mode_settings
     @0x140297891/player_pos @0x1402978fb/day_tick @0x140297976; 51f890 ropes-group keys
     inactive_ropes/active_ropes/inactive_nets/active_nets @0x14051f904/91b/932/949;
     918200 volcanos/volcano @0x14091822c/2a0; 312750 oil_chunk_index/oil_data_src/
     oil_data_dst/oil_texture_src @0x14031277f/7e5/84b/8b0; 579e60 discovered_tiles/
     purchased_tiles @0x140579f17/35; 8fe900 "value" @0x1408feaa4.
   Evidence: scratch/scan_h86.py/.txt + scan_h86b.py,
     objdump_{tiles, mineral_wildlife, testloc, cargoctor, cargoapply, gamedata,
     ropes_env_volc, oil, scripts}_s86.txt. */

/* s87: cargo NO-lea keys located + mineral interface depth + env no-key proof.
   cargo holder +0x04 = "component_type" @0x140ba21f8 via shared helper
     component_type_get_set 0x140952290 (E8 x2: fn5cb390 + cargo @0x1405cfcc9;
     mode0 atoi @0x1409522e7 -> *field, create "%lld" @0x140ae2d18 @0x14095240f).
   cargo holder +0x118 = "zone_type" @0x140b644c8 via shared helper
     zone_type_get_set 0x140940ef0 (E8 x4: fn315eb0/315fe0/5cb390 + cargo
     @0x1405cff9b; same skeleton). Both helpers: find via 0x1408da990, create
     via 0x1408ed140 + 0x1408da900, gate byte [obj+0x498].
   mineral_manager: slot0 interface object = 5th-arg [rsp+0x60] inherited
     unchanged through scene_settings_section_dispatch 0x140927400 ->
     settings_section_apply_dispatcher 0x1405eba00 -> mineral 0x140929510
     (reads @0x1409295b0/683/726). Concrete class UNLOCATED (bounded neg):
     wrapper caller windows (fn5eac20 @0x1405eb2b0, fn5f4c50 @0x1405f4d5c/dc2,
     fn777700 @0x140777a5d) store r9 key but never the 5th arg in-window.
   env_data_apply 0x140310b10: ZERO string leas in full 2234b body (final).
     Rings obj+0x128/obj+0x208, 0x28-nodes (float 1.0f +0x18, +/-200.0 box
     via 0x140bb48a8), 0x70-nodes (apply 0x14030f1a0). No key census needed.
   Evidence: scratch/objdump_{comp_type,zonetype,envapply,dispatch_wrap}_s87.txt,
     scratch/scan_h87.txt. */

/* s88: mineral_manager concrete class SOLVED (closes s86/s87 bounded negative).
   c_scene (ctor 0x1405e6940, alloc 0xbbbe0) embeds c_mineral_manager at +0xbb3c8:
     ctor stores vt 0x140ba7038 (COL 0x140bc78d0, TD .?AUc_mineral_manager@@) at
     [obj+0xbb3c8] @0x1405e7365, zeroes +8/+0x10/+0x18, dword +0x20=0x4650.
   Dispatcher 0x1405eba00 passes arg5=&[rbp+0xbb3c8] (mov @0x1405ebbb8 -> E8 @0x1405ebbc0)
   to mineral fn 0x140929510, which vcalls slot0 of that embedded object:
     call *(%rax) @0x1409295be (mode0), @0x140929683 (create), jmp @0x140929726 (mode1),
     rax=[rcx], rcx=[rsp+0x60]=&field.
   slot0 = c_mineral_manager::slot0_apply_forward 0x140516ea0 (32b):
     forwards (entry=r8in, ctx, node=r9in, stack0=&[this+8]) -> minerals_section_apply.
   minerals_section_apply 0x1409143f0 (446b head frags): mode [rcx+0x20] template;
     mode0: "minerals" @0x140b90218 child-chain scan, then "r" @0x140ae2194 child scan,
     per child mineral_rock_ring_push 0x1408bb7d0 (stride 0x98, vt 0x140b170b0
     .?AUc_mineral_rock@@ slot0 0x140516c70) + [elem.vt+0] @0x14091451f;
     mode1 tail @0x14091478f: u16 count + per-elem [elem.vt+0] @0x1409148e2.
   CORRECTION to s87 framing: mineral arg5 is NOT an inherited pass-through host;
   it is the dispatcher's own field-pointer store (&obj+0xbb3c8). The wrapper->
   dispatcher arg1 (c_scene*: embedded state+0x120c0 via fn84b0d0/fn777700 paths,
   heap via fn5f4c50 save-thread task slot1) is the settings object; all wrapper
   callers converge on c_scene (fn5eac20 arg1=state+0x120c0 lea @0x14084b3b2;
   fn777700 arg5=[sim+0x38]=state+0x120c0 via sim ctor 7418a0 storing r9;
   fn5f4c50 rdi=ctor 0x1405e6940 result). c_scene vt 0x140b6a1f8 slot0 thunk
   0x1405f2e60->0x14058f920 is the BIRD spawn, unrelated (does not consume entry/node).
   Evidence: scratch/objdump_{mineral,9143f0,5eba00,5e6940}_s88.txt,
     objdump_{5eac20,5f4c50,777700,84b0d0}_s88.txt. */

/* H s89 (2026-12-09 18:2x): mineral-rock + fn777700 key identities.
   c_mineral_rock (vt 0x140b170b0 single-slot, slot0 0x140516c70, stride 0x98):
     +0x00 vptr | +0x08 8 doubles (transform block, passed as r9 to 0x1408ffe60) |
     +0x88 int "type" (settings_int_get_set 0x1408f3920, key @0x140ae2564) |
     +0x8c int "count" default 0x64 (settings_int_get_set_defaulted 0x1408f36c0, key @0x140ae23d0) |
     +0x90 float "cooldown" default 120.0f (settings_float_get_set 0x1408f3de0, key @0x140b90270).
     mode1: 4-byte verbatim stream copies via [entry+0x10] {ptr@+8,cnt@+0x10,dir@+0x14}.
   fn777700 @0x140777700 (scene_settings_section_dispatch wrapper-caller #4):
     E8 x5 = @0x140742245 (fn741cf0, key stack-built via "%s: %s" @0x140ae18ee+1 @0x14074221f,
       r9b=1), @0x14074276a (host 7425a0 serializer_b, same build @0x14074273e, r9d=0),
       @0x140790aad (fn790850 holder, same build @0x140790a84, r9d=0),
       @0x14084fd31 (fn84f550, key lea[rbp-0x31] pre-built, r9d=0),
       @0x14086de68 (fn86dd80, key stack-built @0x14086de3f, r9b=1).
     In all 5, [rsp+0x20]=lea key string; arg1 = &[obj+0x38] (.data qword) except
     @0x14086de68 (&[obj+0x38] via lea 0x38(%rdi)) -- all converge on the c_scene
     embedded at state+0x120c0 (finding 2). r9 byte (mode flag) = 1 at 742245/86de68,
     else 0. Evidence: scratch/windows_h89.txt, scan_h89.py/.txt,
     objdump_{516c70,8f36c0}_s89.txt. */

/* H s90 (2026-12-09 18:3x): transform-compare tail + [rbp-0x31] event key.
   settings_transform_double_compare_apply @0x1408ffe60 (NO pdata; E8 x10):
     mode [entry+0x20]==0 && byte [entry+0x24]==1: 16-double (0x80B) elementwise
       ucomisd compare [r9+0x00..0x78] vs [rsp+0x28] array; all-equal -> ret;
       any jp/jne -> rcx=[entry+0x18]; jmp 0x140192430 (chain-find apply).
     mode==1: rcx=[entry+0x10] stream, rdx=r9, jmp 0x140188bb0 (0x80B directional
       stream copy, dir byte [stream+0x14], advances ptr/cnt by -0x80).
     other modes: ret. Full body scratch/objdump_8ffe60_full_s90.txt.
   fn777700 @0x14084fd31 arg5 ([rsp+0x20]=lea [rbp-0x31]): NOT a format string.
     [rbp-0x31] = heap event obj (alloc 0x10 @0x14084f601/629): stamp base vt
     0x140ba3160 (c_event_game_to_logic) then derived vt 0x140b5ad68
     (c_event_game_to_logic_set_is_simulation_paused); byte+8 = paused flag
     (1 iff gate [0x14084f5f3] cmp [state+0xce390]==edi class passes, else 0).
     Same stack slot later reused as string {buf@-0x31,len@-0x29} (build
     @0x14084f98d-a4, copy @0x14084fdb5-dc7, free @0x14084fdee-f2).
     Evidence: scratch/objdump_84fd31_key_s90.txt. */

/* H s91 (2026-12-09 18:27): chain-find tail + fn777700 arg5 resolution.
   settings_string_chain_find_apply @0x140192430 (pdata frag 192430-192523; E8 x1 @0x1402a73cb, E9 x1 @0x1408fffa9):
     mode0 find: strlen(key) @0x140192462, walk [rdx+0x30] {name@+0x10,next@+0x58,sentinel 0x140cfe398}
       @0x140192490-4c8. Match -> fall @0x1401925f3: 16x settings_double_get_set 0x1408f40d0
       keys "00".."33" (pair-indexed @0x140ae2ce0/0x140b86cb0/.../0x140b86fe4), r9=&[field+8*i],
       default double from [rsp+0x70] array [rbx+8*i]. Chain-exhaust ([rdx+0x30]==0 @0x140192480
       or walk-out @0x1401924d3) -> @0x1401924e2: 4x4 qword copy (16 qwords=0x80B) [rsp+0x70]->field
       @0x1401924f0-515, jmp epilogue @0x140192806. Create arm @0x14019251c ([entry+0x498]!=0):
       name-node alloc 0x1408ed140 @0x140192545 + 0x60 node ({+0x28}=1 @0x140192591),
       insert [r15+0x30/0x38] @0x1401925c7-5ef, then same 16-double loop.
   settings_double_get_set @0x1408f40d0 (pdata 8f40d0-8f4154 frag; E8 x21):
     find [node+8] via 0x1408da990 @0x1408f4107, strtod 0x1409b8a0c @0x1408f4123 -> *field @0x1408f4128;
     create path @0x1408f41dc. Double analogue of int/float get-sets.
   fn777700 @0x140777700 arg5 (closes s90 residual): head saves r9b->[rsp+0x20] @0x140777705,
     rdx->[rsp+0x10] @0x14077770a, rcx->[rsp+0x8] @0x14077770f; body NEVER reads [rsp+0x20] as a
     string -- overwritten @0x140777a48 (mov %rax,0x20(%rsp), rax=[(*r12)] @0x140777a38) before
     sole wrapper call 0x140927400 @0x140777a5d (r9="scene" @0x140ba4a44, rdx=lea[rbp+0x67],
     rcx=lea[rsp+0x58]). The @0x14084fd31 event-object key ptr is a pass-through stack-slot
     value, not deref'd as a string inside fn777700. Evidence: scratch/objdump_{192430_tail,192430_tail2,777700_arg5,777700_full}_s91.txt. */

/* H s92 (2026-12-09 18:28): double get-set create arm + wrapper arg5.
   settings_double_get_set @0x1408f40d0 (E8 x21; head frag 8f40d0-8f4154, ret @0x1408f439e):
     find ([entry+0x498]==0): 0x1408da990 find -> strtod 0x1409b8a0c [node+8] (sentinel 0x140cfe398)
       -> *field; miss manual [ctx+0x30] walk -> strtod @0x1408f41cd or default [rsp+0xe0] @0x1408f41a3.
     create ([entry+0x498]!=0 @0x1408f41dc): equal-skip (ucomisd field vs default) @0x1408f41e1;
       name copy lea[entry+0x60] @0x1408f422b; "%f" @0x140ae2218 via 0x1400923b0 @0x1408f4266 into
       [rsp+0x30]; trailing 0/. strip (0x40 guard) @0x1408f4270-34d; second copy @0x1408f42de;
       insert 0x1408da900 @0x1408f431b; tailinsert [ctx+0x40/0x48] {node+0x20=ctx,+0x28=oldtail,+0x30=0}
       @0x1408f4320-85. Evidence: scratch/objdump_8f40d0_full_s92.txt, scan_h92.txt.
   scene_settings_section_dispatch @0x140927400 (E8 x4):
     arg5 = [rsp+0x60] forwarded unchanged to dispatcher 0x1405eba00 at all 3 sites
     (@0x1409274bd/c8 match, @0x140927582/590 create, @0x14092761f/638 mode1 tail-jmp);
     NEVER deref'd in this fn. The r9 key (rsi) IS string-deref'd (strlen @0x140927440,
     compare @0x140927490). Head save rsi->[rsp+0x20] @0x140927400 is caller-arg staging.
     Evidence: scratch/objdump_927400_full_s92.txt. */

/* s93: render tail-gate + light-pass helpers + int/float partners.
   Tail gate (render_submit_pass chunk 0x1406ddaa6): global dword [0x140cfe3a4]
   (file value 0x00294673; inc/store per call @0x1406ddad0) modulo 120 (0x78)
   via mul 0x88888889/shr 6; hit walks the 20-entry resolver ring
   {buckets@+0x2c10,cap+0x2c18,start+0x2c1c,count+0x2c20} with begin/end
   iterators [rsp-0x80]/[rsp-0x50] and discards each ring_elem_at_index_zero
   result (no draw). Then clears dirty byte [state+0x2bf0].
   Light-pass pairs (descriptor +0x1760 / +0x1ea0): setup (UseProgram +
   enable loop + Uniform1i/Matrix writes, zero draws) then bind+draw
   (units 0..5 with div-modulo ring fetch, Uniform2f/3f, BindBuffer,
   VertexAttribPointer stride 0x14, DrawElements). Jitter helper
   0x1406901b0 refreshes [desc+0x50] from rand()/32767 on alternate calls
   (toggle byte [0x140cc56a8], sete=(byte==0) @0x1406902b8).
   int get-set @0x1408f3920 (+twin @0x1408f3b80): "%lld" create, no strip;
   float get-set @0x1408f3de0: cvtps2pd + "%f"+strip (same as double s92). */

/* H s94 (2026-12-09 18:34): errtail + signed frame index.
   crt_gs_failure_wrapper @0x14095c4c8 (18b): ecx=8 -> __GSFailure @0x14095c4dc,
     which checks IsProcessorFeaturePresent (KERNEL32 [0x140a972b8]) via the
     guard-dispatch qwords at 0x140a97e00 (file qwords 0x140ce5ce0-class) and
     either int 0x29 fastfails (0xc0000409 STATUS_STACK_BUFFER_OVERRUN stored
     at 0x140ce5ce0) or fills _guard_ss_report-ish struct 0x140ce5d80 and calls
     terminator 0x14095c3c0. E8 x16 binary-wide; the get-set strip guards
     (float @0x1408f3fc3->0x1408f40bf, double @0x1408f4270-loop->0x1408f439f)
     tail-jump here only when the "%f" buffer length >= 0x40 -- unreachable
     for normal settings values (double "%f" of finite values < 30 chars;
     only inf/nan/huge exponents could trip it). Shared CRT, not H-lane code;
     recorded so the guard is not mistaken for a settings error path.
   render_state +0x2e60 (int32): seeded -1 by render_state_subobject_ctor
     @0x140899415; written per sim frame by sim core @0x1407b0780 from
     sim+0x3b4c; read signed in dispatcher chunk @0x1406dd3a1 (cmp/jge) and
     modulo-6 for the frame byte @0x1406dd9cc. Neighbours +0x2e64/+0x2e68
     written alongside @0x1407b07b3/7e6 from ring-index computations over
     sim+0x2938/0x2940 (units 0x50/0x54/0x58/0x60 ring headers) -- same
     per-frame phase-index triple. Editors/menu never write +0x2e60
     (state stays -1 -> diag path only). Evidence:
     scratch/{scan_h94b.py,scan_h94.txt,objdump_gate2e60_s94.txt,
     objdump_writer2e60_s94.txt,objdump_errtail_s94.txt}. */

/* --- s95: sim debug-gate triplet + render_state mode ladder --- */
/* c_game_state_simulation debug triplet (sim object base r14/rdi/r13 by site):
   +0x3b48 byte   seeded 0 @0x1407a2f43 in c_game_state_simulation init @0x1407a2e40
                  (r13=sim arg rcx; r15d=0 xor @0x1407a2ecd); byte stores only that one site
                  (anchored census scan_h95: 11 hits, only writer @0x1407a2f43). Tests: byte==0
                  in all three sim-core gates (@0x1407b0374, @0x1407b106d, @0x1407b1335).
   +0x3b4c int32  seeded -1 @0x1407a2f52 (same init); ONLY disp32 store binary-wide (anchored
                  census scan_h95: 1 store). Tests: !=-1 routes; value copied to rst+0x2e60
                  @0x1407b0779/780. NO other writer located statically (no other disp store,
                  no overlap disp32 0x3b49/4b/4d/4f hits) -- treat as set-once -1 sentinel
                  unless a computed-base writer exists (invalidates if found).
   +0x3b50 int32  seeded 0 via qword store @0x1407a2c5c in c_game_state_simulation::ctor
                  @0x1407a2a80 (rdi=this; covers +0x3b50/+0x3b54; ctor reads +0x3b48/+0x4c
                  from the zeroed ctor mem, writes neither -- init @0x1407a2e40 seeds them).
                  F2-cycle 0<->1 (dim) via c_game_state_simulation::debug_f2_cycle_handler
                  @0x1407b2110 @0x1407b21fd-207 (esi==0x31 && ebx==1); downstream values
                  2/3 tagged into [sim+0x1b04] bits 2/0 @0x1407b2250/2295 and prompt
                  strings (Vehicle Physics / Buoyancy Mesh / Buoyancy Volume).
   Gate shape (all three sim-core sites identical):
     if (byte[+0x3b48]==0 || [+0x3b4c]==-1) { if ([+0x3b50]==0) skip; }
     else proceed.  I.e. blending @0x1406a9930 (@0x1407b1335-36b), debug-pass host call
     @0x1405f1c10 (@0x1407b106d-b8), and the [r15+0x89c]=1.0f clamp (@0x1407b0374-3b2,
     requires [sim+0x1b04] bits 0x80|0x2000|0x200|0x10) all fire only when the triplet
     is armed ([+0x3b48]!=0 && [+0x3b4c]!=-1) OR [+0x3b50]>0.
   render_state phase/mode dwords (render_state base r13/rbx):
   +0x2e60 int32  seeded -1 @0x140899415; written @0x1407b0780 from sim+0x3b4c.
                  Readers: chunk 0x1406dd2de sign branch @0x1406dd3a1 (%6 frame byte
                  @0x1406dd9cc) + this ladder's mode family neighbours. Physical name
                  of sim+0x3b4c NOT assigned (see PROGRESS-H s94/s95) -- do not invent.
   +0x2e64 int32  seeded 0 (qword @0x14089941f covers +0x2e64/+0x2e68); written
                  @0x1407b07b3 from sim+0x2938 ring elem+0x10. Readers: ONLY the
                  six-stage ladder in render_submit_pass (cmp 1..6 @0x1406d5c8a/
                  6354/64c9/67b0/686e/694e). Early-finalize stage selector; 0/>6 =
                  full body. NOT a %6 operand (that is +0x2e60).
   +0x2e68 int32  seeded 0 (same qword); written @0x1407b07e6 from sim+0x2940 ring.
                  Readers: ONLY stage-4/5 ordinal compares (@0x1406d67ba/6878,
                  cmp [+0x2e68], r12d where r12d = current [r15+0x3d8] ring index).
                  Non-matching ordinal falls through to the mode-5/6 bodies.
   Rings: sim+0x2938 / sim+0x2940 are PTR-to-ring headers (loads @0x1407b0787/07ba:
                  [r14+0x2938]->r8, fields +0x48 buckets, +0x50 cap divl, +0x54 head,
                  +0x58 count, +0x60 addend; stride 24B: idx*3*8, value @+0x10).
                  Anchored 0x2938 census (scan_h95) is dominated by unrelated structs;
                  only the sim-core pair @0x1407b0787/07ba are this ring family. */
/* s96: +0x3b50 values 2/3 writer census + handler base string (PROGRESS-H s96). */
/* s96 block (+0x3b50 writer census; scan_h96.txt anchored disp32):
   sim+0x3b50 stores binary-wide: ctor seed mov [rdi+0x3b50],rsi @0x1407a2a80
   (rsi=xor-zero @0x1407a2aab, covers +0x3b50..+0x3b57) + handler toggle
   mov [rdi+0x3b50],ebx @0x1407b2207 (ebx=(old==0)). NO writer of 2/3 located.
   Handler state arms ==1/2/3 @0x1407b223f-36c are read-only on entry value;
   ==2 prompt "Debug Buoyancy Mesh" @0x140b0f770 (30 chars), ==3 "Debug
   Buoyancy Volume" @0x140b0f7d8 (32 chars) unreachable via located stores.
   Handler base string @0x140ae18ee is EMPTY (8B zero padding 0x140ae18e8-ef
   after "to UTF-8" @0x140ae18e0 -- first byte 0x00 verified). Build-empty +
   append-suffix shape: state 0/else stores/passes empty; 1/2/3 appends
   @0x140b0f798 (32) / @0x140b0f770 (30) / @0x140b0f7d8 (32).
   disp32 0x3b54: 9 hits, sim-family stores only @0x1407adca2 (imm -0x22c,
   fn 0x1407acc30) + @0x1407ae595 (readback, fn 0x1407adf10); overlap disp32
   0x3b52 = 0 hits (no unaligned +0x3b50 writer via +0x3b52 overlap). */

/* s97 block (PROGRESS-H s97): subpass nested-ring gates + sim+0x3c80 ctor-zero.
   render_simulation_subpass @0x1406aa040 nested rings (stride 0x5e0 entry):
     +0x5b0 ptr-ring {array@+0x5b0,cap@+0x5b8,head@+0x5bc,count@+0x5c0}:
       gate cmp 0,[entry+0x5c0] / jbe skip @0x1406ababa-ac2 BEFORE
       divl [r8+r9+0x5b8] @0x1406abaee; entry null-check [rdi+0x78] @0x1406abb02.
     +0x5c8 ptr-ring {array@+0x5c8,cap@+0x5d0,head@+0x5d4,count@+0x5d8}:
       gate cmp 0,[entry+0x5d8] / jbe skip @0x1406ab887-8bf BEFORE
       divl [r8+r9+0x5d0] @0x1406ab8be; entry null-check [rbx+0x48] @0x1406ab8d2.
   Both gates proven in H objdumps this session (s97); B 18:47 writer-side
   (executor appends via computed LEA bases, resize8 max(2cap,0x20) +
   gated cap/2 shrink) + entry-init zeroing complete the pow2-or-0 proof.
   c_game_state_simulation fields (ctor @0x1407a2a80):
     +0x3c80 ptr ring-header (ctor-nulled qword @0x1407a2d5f, rsi=0);
     +0x3c88 embedded c_scene_object_edit_grid (vt 0x140b0d2e0 stamped
       @0x1407a2dc5, ctor call 0x1402a6a00 @0x1407a2db8). */

/* H s98 (2026-12-09) core-GLEW census closure block -- scan_h98.
   The three core globals absent from scan_h76's glew_map2-derived set,
   now censused in the identical bounded form (FF15/FF25 + rip-load +
   loader-store, loader region 0x140985530-0x14099f955 excluded):
     glActiveTexture    [0x140ceb7a0] FF=138 loads=0 stores=2(loader)
     glBindVertexArray  [0x140ceb1c0] FF=1   loads=0 stores=2(loader)
       sole site @0x1401bda18 (graphics_context_init @0x1401bd750);
       SGIX sibling [0x140ce8fb8] FF=0 loads=0 -- VAO surface is the
       single init-time bind, full stop.
     glBindFramebuffer  [0x140ce95d8] FF=44  loads=6 stores=2(loader)
       loads are the slot20 dual-bind pairs (READ 0x8ca8 / DRAW 0x8ca9)
       in 0x1401ae700 / 0x1401aeef0 / 0x1401af800; FF tops
       0x1406e24b0 x5, 0x1406e66e0 x4. Control glGenerateMipmap
       [0x140ce9700] FF=4 reproduces s76 exactly (method validated).
   Consequence (recorded, no new cost claim): the "single VAO + per-draw
   attrib re-specification" proposal and the "138 ActiveTexture sites
   paired 1:1 with BindTexture" observation now rest on the bounded
   census form, closing the s76 caveat "their counts rest on prior
   sessions (138 sites / 1 site respectively, s23-s24)". */

/* H s99 (2026-12-09) texture-cluster adjudication block -- CONFLICTS rows
   0x1401ad4a0 / 0x1401ad6d0 (H free names vs I c_-prefixed names), settled
   first-party from the binary (scratch/objdump_1ad350_s99.txt,
   objdump_1ad650_s99.txt, objdump_1ad6d0_s99.txt; E8/qword/lea censuses):
     - mm_resource_texture vtable 0x140baddb8 (COL 0x140bd7ba0, TD
       .?AUmm_resource_texture@@ @0x140ce0088+0x10) has exactly FOUR slots:
       +0x00 0x1401add20, +0x08 0x1401ad350 (slot8 load, E8=0/qword=vt+0x08),
       +0x10 0x1401ad650 (slot10 release, fresh body this session:
       glDeleteTextures(1,&[this+0x28]) IAT [0x140a976a0] @0x1401ad666,
       counter dec via 0x1401ad020, [this+0xc]=0),
       +0x18 stub 0x14008fce0; +0x20 qword = 0 (null), +0x28 = string bytes.
     - 0x1401ad4a0 (pdata 1ad4a0-1ad64f, E8 x12 @0x1401b9e36/0x14020f33e/
       0x140247879/0x140252e6f/0x140603cab/0x14068f502/0x1407c5527/
       0x14080192a/0x140825a98/0x140845891/0x14084d62f/0x14084d6da, qword=0,
       lea=0) is NOT in that vtable: a free helper building the 0x28 image
       descriptor at [tex+0x30] (supersedes the stale SYMBOLS-H:183
       texture_image_object_build_pixels name; its own "NOT a promise
       slot+0x20 body" verdict stands).
     - 0x1401ad6d0 (pdata 1ad6d0-1adc81, E8 x2 @0x1401ad3fd/0x1401ad43d
       inside slot8 load, qword=0) is NOT in that vtable either: the GL
       upload free helper (glGenTextures/bind/sampler/TexImage2D switch).
     - The adjacent free helper 0x1401ad6a0 (pdata 1ad6a0-1ad6cc, between
       slot10's 0x1401ad650-691 body and the upload fn) binds a texture to
       an active unit (GlActiveTexture [0x140ceb7a0] + tail-jmp IAT
       glBindTexture [0x140a97710]) -- also not a vtable slot.
   Verdict for the overrides human: the free-function names
   (texture_set_raw_data_descriptor, texture_upload_to_gl) are the
   best-supported names for 0x1401ad4a0 / 0x1401ad6d0; I's
   mm_resource_texture::-prefixed forms misattribute non-slot helpers to
   the class. No code-layout change; no new cost claim. */

/* H s100 (2026-12-09) graphics-API + stall-surface closure block --
   first-party PE import enumeration + bounded censuses
   (scratch/scan_h100.py/.txt, scan_h100b.txt inline; binary SHA-256
   d854d698...86e0 verified):
     - Import directory: 11 DLLs, 373 imported names. OPENGL32.dll is
       the ONLY graphics API: 42 imports = 40 gl* (IAT 0x140a97600-
       0x140a97738) + wglGetCurrentDC [0x140a975f0] (FF=1 @0x14099ef9a)
       + wglGetProcAddress [0x140a975f8] (FF=2730, loader-only).
       GDI32.dll supplies the pixel-format/present family:
       DescribePixelFormat [0x140a97050] FF=3, ChoosePixelFormat
       [0x140a97058] FF=1, SetPixelFormat [0x140a97068] FF=2,
       SwapBuffers [0x140a97060] FF=1 (tail-jmp only, in the GLFW
       win32 shim @0x1400907bd). No d3d11/d3d12/dxgi DLL or name;
       raw-file counts d3d11=0/d3d12=0/dxgi=0/vkCreate=0/DrawIndexed=0.
       The sole "vulkan" raw hit is the GLEW extension-name string
       GL_NV_draw_vulkan_image; all 17 "present" hits are
       Is*Present / glPresentFrame*NV / "represented" prose / the
       "Collect Present" HUD string -- no DXGI Present exists.
     - Stall/readback/query surface (bounded census, game = outside
       loader 0x140985530-0x14099f955):
       glFinish/glFlush/glReadPixels: NO IAT slot AND no GLEW global
       (never loaded -- the s76 "zero-use families" list extends to
       these three). Query family glBeginQuery [0x140cec328] /
       glEndQuery / glGetQueryObject{iv,uiv,ui64v} / glClientWaitSync
       [0x140ceada0] / glWaitSync [0x140ceae08] / glFenceSync /
       glGetBufferSubData / glMemoryBarrier: all FF=0 loads=0
       stores=2 (loader-only). Readback present: glGetTexImage
       (IAT [0x140a97660]) FF=13 (11 call + 2 jmp; top fns
       0x1406e66e0 x3, 0x1407c4720 x2, 0x140840b50 x2) and glReadBuffer
       (IAT [0x140a97698]) FF=3. Controls reproduce s76 exactly:
       glDrawElements FF=84 (82 call + 2 jmp), glDrawArrays FF=7,
       glGetError FF=44 (all call). Verdict: the renderer has no
       synchronizing readback or GPU-query path in shipped code;
       the only readbacks are texture-sized (GetTexImage) and
       offscreen-target setup (ReadBuffer).
     - Present chain: frame loop @0x1408e1109 call *0x248(%rax)
       (win=[app+0xda0], GLFW guards verified against s78 dump:
       [0x140ced670] + [win+0x1f8], error fn 0x14008e2b0) -> GLFW
       win32 shim @0x1400907b1 (swap-interval retry on [win+0x280]
       via IAT [0x140cef408], then HDC [win+0x270] tail-jmp
       SwapBuffers IAT [0x140a97060]). One dynamic present per
       loop pass; SwapBuffers IAT count (1 jmp) is NOT the rate.
     - Wrapper vtable 0x140b83b98 decoded (s78 residual closed):
       COL 0x140bc9160 -> TD ".?AUevent_destroy_object@
       c_resource_manager_deferred@@" (name at TD+0x10). Exactly
       2 slots: +0x00 0x140210d80 deleting-dtor (base vt 0x140bb02b0
       stamp, 0x10 free on flag), +0x08 0x14020f1c0 slot1 execute
       (vcall+0x08, tail-jmp slot0). +0x10.. is string data.
       Same wrapper stamped by move_owned_ptr_fields_to_list
       @0x1406bccd0. TD name offset correction: c_scene_object_
       edit_grid TD 0x140ccc2e0 name is at TD+0x10, not TD+0x30
       (s97 gloss corrected; TD+0x30 is the next TD header).   */

/* H s101 (2026-12-09) frustum-plane family block --
   first-party bodies + censuses (scratch/scan_h101.py/.txt,
   objdump_{185d80,186ab0,2fa570,6df180,simcore_cull}_s101.txt;
   binary SHA-256 d854d698...86e0 verified):
     - Plane record (0x18 stride): { double d @+0x00;
       float nx @+0x08; float ny @+0x0c; float nz @+0x10; }
       padding @+0x14..0x17. Written ONLY by the two compute
       fns (0x1402fa570 trig / 0x1402fae20 basis) and zeroed/
       defaulted by 0x140185d80 (d=0, nx=1.0f, ny/nz=0) inside
       the x6 init loops (advance 0x18).
     - AABB record (0x30): { double minx/miny/minz @+0/+8/+10;
       double maxx/maxy/maxz @+0x18/+0x20/+0x28; } -- input to
       plane_vs_aabb_outside_test 0x140186ab0 (rcx) and output
       of aabb_compute_from_box_and_transform 0x140185020.
     - vec3_color_init_001 (B) at 0x140185d80 is the same bytes
       misread as a 0x10 vec3; all 8 E8 callers advance 0x18 and
       feed the plane fill -- plane interpretation wins.
     - Neighbours 0x140185f20 (1.0 double @+0x18) and
       0x140185f50 (1.0f @+0x18) are gap-fn defaults for wider
       records, NOT members of the plane-init family. */

/* H s102 (2026-12-09) texture-loader + network-name-field adjudication
   block -- first-party bodies + censuses (scratch/objdump_193490_s102.txt,
   objdump_1935c0_s102.txt, objdump_237a90_{3c80}_s102.txt; 26482-entry
   pdata census, binary SHA-256 d854d698...86e0 verified):
     - texture_stream_block_decode 0x140193490: NO pdata entry
       (prologue-less leaf, int3 @0x1401935b6); sole E8 @0x1401936d9.
       Stream {ptr@+8, remaining@+0x10, dir@+0x14} <-> 0x10 block
       {u32 format@+0, bool flag@+4, u16 w@+6, u16 h@+8}; dir==0
       reads, dir!=0 writes; tail-jmp advance 0x1408f43e0 = next
       block. Both H/K names denote it; H form preferred.
     - texture_image_file_load 0x1401935c0: pdata 1935c0-1937ed exact;
       E8 x5 (@0x1401ad3df/@0x1402c1e81/@0x1402c1ed5/@0x140560e62/
       @0x140560f88). Name copy -> cache 0x140183600 -> header
       0x1401937f0 -> TXTR magic + type==3 -> 0x140193490. H/K names
       synonymous; H form better scoped (cache precedes magic test).
     - fn 0x140237a90 +0x3c80 pair: NOT a ring/sim field. reg=rbx is
       the packet-logger string object: lea [rdi+0x3c80] @0x14023b424
       + dword [rdi+0x3c88]=0x1b @0x14023b41a + reserve 0x14017ca10
       @0x14023b42b + memcpy of "sync_creative_menu_settings"
       @0x140b14358 @0x14023b448 (len from [rdi+0x3c88] @0x14023b430).
       One of 328 name-str16 fields (stride 0x30); sole E8 caller
       @0x14023e961 in mm_network_api_ctor 0x14023e580 (ctor-time,
       pdata 237a90-23c09d / 23e580-23ea19 exact). Concurs J:586. */

/* H s103 (2026-12-09) three .data render counters -- anchored
   rip-relative censuses (scratch/scan_h103.txt; 26482 pdata ranges;
   binary SHA-256 d854d698...86e0 verified) + boundary-verified objdump
   windows (objdump_{spotvol_tail,jitter,tailwalk}_s103.txt):
   1. spot_volume_time_accumulator [0x140cfe3c4] float: exactly 3 true
      insns, all in light_spot_volume_draw_setup 0x14068a590 (movss load
      @0x14068a751 for a Uniform1f via [0x140ce7060] @0x14068a75f, movss
      load @0x14068a765, addss const [0x140bb3e0c]=1/60 @0x14068a76d,
      movss store @0x14068a78e). Read-modify-write +=1/60 per call; the
      uniform gets the pre-increment value (one-step lag). No other
      reader/writer binary-wide. File dword 0x4229cf is .data bleed
      (.data raw 0x2ce00 < virtual 0x66820; zero-fill at load).
   2. alternating_jitter_call_counter [0x140cfe3a0] u32 + toggle byte
      [0x140cc56a8]: exactly 3 insns to the counter (load @0x140690259,
      inc/store @0x14069026d/f, load @0x140690284) and 3 to the toggle
      (cmp @0x14069024b, cmp @0x1406902a7, sete @0x1406902b8), all inside
      render_pass_setup_alternating_jitter 0x1406901b0. Refresh branch
      (toggle!=0): counter increments; parity `and eax,1` reads the
      PRE-increment copy (@0x140690268) on refresh and the loaded value
      on reuse (@0x140690284) -- read-before-write. Toggle flips every
      call (sete), so refresh fires every other call.
   3. tail_resolver_walk_counter [0x140cfe3a4] u32: exactly 2 true insns
      (load r8d @0x1406ddab5, store @0x1406ddad0), both in the tail-walk
      chunk 0x1406ddaa6. Increments on EVERY tail visit before the
      %120 test; walk fires when pre-increment value %120==0 (0,120,...).
      No other access binary-wide. File dword 0x422973 is .data bleed.
   Aliases note: printed census hits count REX-prefixed decode aliases
   (the 9/4/3-printed form); true insn counts are 3/2/3 above. */

/* H s104 (2026-12-09) shader-compile + vfs-loader adjudications --
   fresh bodies (scratch/objdump_1b0740_s104.txt,
   objdump_1b0740_tail_s104.txt, objdump_183600_s104.txt; pdata
   exact 1b0740-1b130e / 1b0250-1b064e / 183600-1838c8; E8 censuses
   this session; SHA-256 d854d698...86e0 verified):
     - shader_prepend_version_and_compile 0x1401b0740: ONE stage
       per call. File read via 0x140183bc0 @0x1401b094d; source =
       "#version 330\n\n" @0x140b87c20 (14B memcpy @0x1401b098e)
       + "#define " @0x140b87d10 + name + " " + value + "\n" per
       define-ring entry (ring @[rbp+0x918], stride 0x20, divl
       @0x1401b09e4) + user source verbatim @0x1401b10d1-e2.
       "#include" @0x140b87d58 marker tested @0x1401b0b3c (strstr
       0x14099f958) with a 3-byte filter loop @0x1401b0bb0; NO
       recursive include resolution (no second file read).
       GL: Create [0x140cec598] @0x1401b10fb, ShaderSource
       [0x140ce6f88] @0x1401b1114, Compile [0x140cec558]
       @0x1401b111c, Getiv 0x8b81 [0x140ce6e88] @0x1401b1131,
       InfoLog [0x140ce6e48]/Delete [0x140cec5c0] on fail.
       E8 x3 sole, all in create_and_link. H name wins over K
       load_shader_source_with_includes (no recursion).
     - mm_resource_program::create_and_link 0x1401b0250: 3x
       0x1401b0740 compiles + CreateProgram/Attach x3/Link/
       GetProgramiv/BindFragDataLocation + uniform table
       (name@+0x58+16i, loc glGetUniformLocation [0x140ce6ea0])
       + attrib table (name@0x460+16i, loc@0x468+16i via
       glGetAttribLocation [0x140ce6e08], count [obj+0x4e0]).
       K load_and_compile_shaders omits link half. H name wins.
     - vfs_named_blob_try_load_by_kind 0x140183600: mutex-locked
       (this+0x98/0x9c), type 0..5 jump switch @0x1401836b7,
       key build 0x140182dd0, resolve 0x140182d10. Generic --
       no audio/texture specificity in body. E8 x13 callers.
       H's prior texture_file_cache_lookup_or_load RETRACTED;
       F/I generic form adjudicated best. */

/* H s105 (2026-12-09) camera-controller trio + sim+0xce8 owner block --
   first-party bodies (scratch/objdump_71b630_s105.txt,
   objdump_71a170_s105.txt, objdump_71be90_s105.txt,
   objdump_7b01a0_s105.txt; E8 censuses this session, SHA-256
   d854d698...86e0 verified; pdata multi-chunk bodies):
     - three E8 x1 sole callers, all in
       simulation_render_submit_core 0x1407b01a0 (@0x1407b0421/441/450),
       rcx=lea [r14+0xce8] (r14=rcx sim object @0x1407b0226) at all
       three sites (lea bytes @0x1407b041a/43a/449, binary-unique
       pattern); zero E9/qword for all three fns. ZERO direct GL
       calls in any of the three bodies (popcount of IAT/GLEW
       rip-indirect = 0 per body).
     - freefly 0x14071b630 (logical 71b630-71be81 via contiguous
       pdata chain): produces [self+0x310] dt-seconds, [self+0x2a0]/
       [self+0x2a4] rates, position doubles [self+0x1e0..0x1f8];
       arg10 byte (sim ctx byte [r15+0x83d] movzbl @0x1407b0412)
       gates the decay tail [self+0x2cc..0x2d4] (test @0x14071bc9d
       jne epilogue; when byte==0 the block runs via 0x1408d27c0).
     - orbit 0x14071a170 (logical 71a170-71af77): produces four
       0x80 double banks at self+0x330 / +0x830 / +0x5b0 / +0xab0
       (bank 4 gated by arg9 byte r9b->r13b: test @0x14071ad99 je
       skip; sim byte [sim+0x3c42] movzbl @0x1407b0426 r9d, ctor
       dword 0x10100 @0x1407a2d24 per B); each bank smoothed by
       0x140719f50; tail angle fields [self+0x2b8]/[0x2bc].
       Controller extent >= self+0xb30 (bank4 end); sim ctor next
       zero +0x1a10 = self+0xd28 -- size unclosed, do not cite.
     - status 0x14071be90: copies [self+0x330..0x3a0] +
       [self+0x2a0..0x2bc] scales into a fresh 0x58 event object
       (final vt 0x140b4fc00), enqueues via 0x140236ed0(arg2 queue).
       Unconditional alloc per invocation (no branch to the alloc
       site @0x14071c0f4 in the body).
     - ctor 0x140719bc0 (sole E8 @0x1407a2ad4, rcx=[sim+0xce8]):
       1.0-double identity-diagonal init through at least +0x160
       (extent open). [sim+0xce0]=1 seeded by sim ctor @0x1407a2ac6
       (separate byte, read @0x1407b02d5).
   No new pw_h_ struct: field offsets are recorded in SYMBOLS-H
   lines; a full controller layout needs the ctor tail + bank
   consumers (recorded open in PROGRESS-H). */

/* H s106 (2026-12-09) camera-controller layout closure --
   fresh bodies (scratch/objdump_719bc0_full_s106.txt,
   objdump_simctor_window_s106.txt, objdump_8d2880_s106.txt,
   objdump_8de590_s106.txt, objdump_194310_s106.txt,
   objdump_176860_s106.txt, objdump_71c210_s106.txt; pdata exact
   719bc0-719f47 / 719f50-71a16f / 71c210-71c3c9 / 176860-1768b9;
   E8 censuses this session; SHA-256 d854d698...86e0 verified):
     - camera_controller_object_ctor 0x140719bc0 (903b, straight
       line, E8 x1 sole @0x1407a2ad4): FULL extent [self,self+0xd1c).
       Sim embedding [sim+0xce8, sim+0x1a04); next sim zero
       [sim+0x1a10] @0x1407a2ada. Do NOT cite 0xd28 (that is
       self-relative to the next sim zero, includes 12B gap).
     - Four level subobjects (mm_camera_perspective, size 0x274):
       L0 @self+0x328, L1 @self+0x5a8, L2 @self+0x828, L3 @self+0xaa8
       (stride 0x280; 12B unwritten gap after each). Each: vt
       0x140b03a70 (2 slots: build_basis 0x140194680 / virtual_8
       0x140194bc0), 1.0-double matrix diag, +0x278 float = 1.0f at
       birth then overwritten by bank_update with blend+0x14.
       Ctor 0x140194310 (no pdata, E8 x61): base vt 0x140b0d4e8
       (mm_camera) + identity + [this+0x26c]=0.1f, [this+0x270]=
       1024.0f; last writes +0x270 dword -> size 0x274.
     - Orbit banks = level+0x08 (self+0x330/0x5b0/0x830/0xab0,
       0x80 doubles each); bank_update 0x140719f50 (E8 x4)
       recomputes level translation [level+0x68/0x70/0x78] by
       mode byte [self+0x1a6] (arm-A -40.0-scaled rows /
       arm-B [self+0x214]-weighted / arm-C freefly pos), stamps
       [level+0x278]=[self+0x1c4], tail-jmps slot0 basis build.
     - Embedded blend at [self+0x1b0..0x1e0) c_math_blend_value
       <float> (vt 0x140b9fbd8, 2 slots; size 0x30). Field map
       (self-relative): +0x1b0 vt, +0x1b8 blend+0x08=0, +0x1c0
       blend+0x10=0.0f, +0x1c4 blend+0x14=0.0f, +0x1c8 blend+0x18=0,
       +0x1cc blend+0x1c=20.0f (qword; +0x1d0 blend+0x20 high=0),
       +0x1d4 blend+0x24=0.0f (slot1 fabs>0.001 test + status ratio
       denominator), +0x1d8 blend+0x28=1.7f, +0x1dc blend+0x2c=2.
       Slot1 0x1408d2880 (23b, NO pdata, E8 x0): virtual-only.
     - Controller scalars: mode bytes +0x1a0/+0x1a2/+0x1a4/+0x1a5/
       +0x1a6/+0x1a7/+0x1a8 (all 0 at birth; writers unlocated);
       validity float +0x1ac (0 at birth); freefly pos doubles
       +0x1e0/+0x1e8/+0x1f0 (0); +0x1f8=0.25f, +0x1fc=0.035f,
       +0x200..+0x213=1.22173 x5, +0x214 (high dword of qword
       +0x210)=1.22173, +0x218=3.0f, +0x21c=10.0f; rates
       +0x2a0/+0x2a4 (0); decay +0x2cc (0); mat3 identity
       [self+0x2dc] via 0x140176860 (0x24); QPC stamp +0x308,
       dt +0x310; key bytes +0x314..0x317 (in +0x310 qword tail?
       NO — +0x310 dword-write covers, bytes +0x314.. are past
       the qword; ctor zeroes +0x310/+0x318 qwords, bytes see
       s105 freefly).
     - Unwritten-by-ctor gaps (do not assume zero without the
       sim alloc proof): +0x101..0x107, +0x19c..0x19f (orbit
       tail gate!), +0x1a9..0x1ab, 12B after each level,
       12B tail [self+0xd1c..0xd28 rel sim+0x1a04..0x1a10).
   No new pw_h_ struct field named beyond this comment block:
   offsets are recorded here + SYMBOLS-H lines; a .h struct
   would need the mode-byte writers (recorded open). */

/* H s107 (2026-12-09) camera-controller mode-byte writers + sim alloc --
   fresh bodies (scratch/objdump_mode_writer_s107.txt,
   objdump_mode_writer2b_s107.txt, objdump_mode_writer2_s107.txt,
   objdump_factory_s107.txt, objdump_alloc_s107.txt,
   objdump_memset_s107.txt; pdata exact 71b4c6-71b62a /
   71f9f0-71fd4c; E8 censuses this session; anchored disp32 census
   scratch/scan_h107.py/.txt over sim-frame 0xe84..0xe96 + self-relative
   cluster 0x19c..0x1ac/0x314..0x317; SHA-256 d854d698...86e0 verified):
     - Mode-byte WRITERS SOLVED: the orbit logical body's tail chunk
       @0x14071b4c6 (pdata 71b4c6-71b62a, E8 x0 zero -- fallthrough of
       orbit chunk 0x14071b451, logical body 71a170..71b62a) copies
       cfg bytes [cfg+0x108..0x10f] -> self mode bytes (scrambled order:
       +0x10a->+0x1a0 @5b0, +0x109->+0x1a2 @5bd, +0x10d->+0x1a3 @5ca,
       +0x108->+0x1a1 @5d7, +0x10b->+0x1a4 @5e4, +0x10c->+0x1a5 @5f1,
       +0x10e->+0x1a6 @5fe, +0x10f->+0x1a7 @60b) + cfg dwords
       +0x104/0x110/0x114/0x118/0x11c -> self+0x188/0x18c/0x190/0x194/
       0x198. Change-gated by +0x1a5/@519 and +0x1a4/@4be compares.
       +0x1a8 has NO writer here; its only post-birth writes are the
       sim-core word-zero @0x1407b03d1 (covers +0x1a7 equally).
     - cfg object (rsi at the writer): fields +0x104..+0x11c dwords,
       +0x108..0x10f bytes, +0x570-basis reads [rdi+0x570] at @1d9 --
       class unidentified (not named here); mode-byte setter side
       (who fills cfg) untraced.
     - Sim alloc NEGATIVE zero-fill: factory @0x14084ba69 does
       mov ecx,0x3f00; call operator-new 0x14095ca68 (malloc retry
       @0x14095ca82, NO memset) then ctor 0x1407a2a80 @0x14084baa4.
       Controller gaps hold heap residue at birth. The angle-block
       init 0x14071f9f0 (sole E8 @0x1407cd1f6, dst=owner+0xfe8) zeroes
       [dst+0x19c] -- aliasing to controller [self+0x19c] UNPROVEN.
     - Key bytes +0x314..+0x317: freefly reads only; tier-2 census
       = 1 load each, zero stores binary-wide. Input path unlocated
       (likely via cfg/other struct or computed base -- recorded open).
   No new pw_h_ struct: mode-byte offsets recorded here + SYMBOLS-H. */

/* H s109 (2026-12-09) camera-controller key bytes + editor_widget_move
   aliasing resolution -- fresh bodies (scratch/objdump_keywriter_s109.txt
   0x1409473a0-0x14094759b, objdump_keyhandler_s109.txt 0x14092cdf0-0x14092d52f,
   objdump_keycaller_s109.txt 0x1407b2ed0-0x1407b30fc, objdump_721850_full_s109.txt
   0x140721850-..., objdump_7cca80_head_s109.txt 0x1407cca80; anchored disp32
   census scratch/scan_h109.txt; SHA-256 d854d698...86e0 verified):
     - Key bytes +0x314..+0x317 WRITERS SOLVED: sole writer fn
       0x1409473a0 (E8 x1 @0x14092d50a), called from key-event handler
       0x14092cdf0 (E8 x1 sole @0x1407b30d8 in sim dispatcher
       0x1407b2ed0), rcx=lea [sim+0xce8] @0x14092d4f7. Per key: singleton
       0x14021abb0 pair compare (ebp,esi) + sete(edi==1) -> byte store.
       Supersedes s107 "readers only / input path unlocated" and s108
       tier-2 negative (anchored census missed the fn because its stores
       use rbx=rcx alias -- NOT a census bug, a s107 tier-2 cluster-range
       miss: 0x14094xxxx outside the 0x14071/0x1407a clusters scanned).
     - Angle-block aliasing NEGATIVE CLOSED: 0x14071f9f0 dst=[r14+0xfe8]
       with r14=rcx=this @0x1407ccac1 in 0x1407cca80 = c_editor_widget_move
       ctor (vt 0x140b86750). [dst+0x19c] is editor-widget +0x1184, NOT
       controller [self+0x19c]. Controller +0x19c birth writer STILL
       unlocated (heap residue, s107 stands) -- now the ONLY controller
       residual of this family.
     - cfg object (rsi at orbit tail): fields +0x104..+0x11c class still
       unidentified; cluster census (scan_h109) shows no other
       +0x109..+0x10f byte writer in 0x14071/0x1407a/0x14084b clusters.
       Setter side still open (recorded, not queued).
     - Editor-widget slot0 0x140721850: byte selects [this+0x14..0x17]
       are widget-local (r13=rcx), NOT controller key bytes -- do not
       conflate the two disp families (+0x14 vs +0x314 on different bases).
   No new pw_h_ struct field named beyond this comment block. */

/* H s110 (2026-12-09) cfg object + controller +0x19c gap -- fresh bodies
   (scratch/objdump_orbit_s110.txt 0x14071af80-0x14071b62a,
   objdump_ctrlctor_s110.txt 0x140719bc0-0x140719f47,
   objdump_simcore_wrapper_s110.txt 0x1407b1fc0-0x1407b2099,
   objdump_slot7_pre_s110.txt @0x1407b1f3c-51, objdump_719f50_s110.txt;
   SHA-256 d854d698...86e0 verified):
     - cfg object (rdx arg through render_slot_7 -> sim_core -> orbit):
       fields +0x80.. (0x80-byte camera state block copied to ctrl+0x80),
       +0x100 dword -> ctrl+0x200, +0x104/+0x110/+0x114/+0x118/+0x11c
       dwords -> ctrl+0x188/+0x18c/+0x190/+0x194/+0x198, mode bytes
       +0x108..+0x10f -> ctrl+0x1a1/+0x1a0/+0x1a2/+0x1a3/+0x1a4/+0x1a5/
       +0x1a6/+0x1a7 (mapping @0x14071b5a9-60b). Concrete cfg =
       [sim+0x5c0]+0x5e8 (ptr at sim+0x5c0 loaded @0x1407b1f43). Only
       writer family located for ctrl mode bytes +0x1a0..+0x1a7 is the
       cfg-apply fn 0x14071af80 tail; cfg-side setter of +0x108..+0x10f
       still open (input/settings path outside sim-core).
     - Controller [self+0x19c]: PROVEN ctor gap -- ctor 0x140719bc0
       writes +0x198 (dword 1.0f @0x140719d16) then +0x1a0 qword zero
       @0x140719d20, leaving +0x19c..+0x19f unwritten; birth = heap
       residue (s107). Orbit reads @0x14071a8c8/aee9/b1c4 (test 0 /
       cmp 2). No writer in orbit main (48 calls, none store +0x19c),
       freefly, or key_state_update. Binary-wide +0x19c dword stores
       0x140214248 / 0x1402794aa bases unproven (r14/rcx untraced).
       Subobject +0x19c-relative stores (mm_camera ctor 0x140194310)
       land at ctrl+0x4c4/+0x744/+0x9c4/+0xc44, not ctrl+0x19c.
     - render_slot_7 (vt slot7 0x140b1b7b0, fn 0x1407b1fc0): timed push
       on [rdx+0x1a0] @0x1407b1fd4-ec, cfg apply @0x1407b1f51, ring pop
       0x1407b1e50, sim_core call @0x1407b2070 gated [rdi+0x5c0]!=0
       (Sleep 10 when bl==0 @0x1407b2079-7e), ret @0x1407b2098.
   No new pw_h_ struct field named beyond this comment block. */

/* H s111 (2026-12-09 20:17 UTC) cfg producer + controller +0x19c
   provenance closure -- fresh bodies (scratch/objdump_{213e30,278e40,
   cfgcopy,74cc,74c470_head,6be2ac,21abb0_window,6fc3ca_window}_s111.txt;
   full-.text objdump census scratch/objdump_text_s111.txt; SHA-256
   d854d698...86e0 verified):
     - [ctrl+0x19c] writer: NONE in binary (discharges s110 residuals
       (i)+(ii)): the two dword-store candidates are proven non-controller:
       @0x140214248 is inside input_bindings_table_init @0x140213e30
       (this=[0x140d07a80] singleton via 0x14021abb0 @0x14021abf1, or a
       [rbx+0xb0] UI subobject; str16 keybind fields
       action_axis_ui_navigate_x etc.); @0x1402794aa is inside
       colorblind_palette_init @0x140278e40 (this=[0x140d01010] global,
       every store reloads [0x140d01018]; ARGB palette
       Classic/Deuteranopia/Protanopia/Tritanopia).
       Partial-width census: ZERO byte stores and ZERO word stores to
       [reg+0x19c..0x19f] binary-wide (objdump .text); zero movz/movsx
       forms in ctor/orbit. Birth = heap residue stands (s110).
     - camera_cfg_copy_to_ctx @0x1406d1270 (329b): dst<-src 0x120-byte
       copy; E8 x2 @0x14074ce07 (scene_traversal_context_build,
       dst=[rsi+0x5e8], src=[r14+0xac0]) + @0x1406be2ac
       (scene_render_traversal head, dst=[r13+0x5e8]).
       Src-side fill @0x14074cc53-cc3: 8x movups stack->src+0x00..0x80,
       movss->src+0x100 (=+0xbc0 less 0xac0), bytes 1/1/0 ->
       src+0x10f/0x108/0x10a (@0x14074ccdc-ec). Other cfg bytes inherit
       from src block home (unwound).
     - No new pw_h_ struct field named beyond this comment block. */

/* H s112 (2026-12-09 20:24 UTC) cfg src-home writer map -- fresh bodies
   (scratch/objdump_{74bae0,366650,194310,74c470,apply}_s112.txt;
   SHA-256 d854d698...86e0 verified):
     - holder+0xac0 block (0x120 cfg src for camera_cfg_copy_to_ctx):
       cfg+0x00..0x7f = builder identity/arm (0x14074bae0) then 74c470
       movups from 366650 out+8 @0x14074cc53-cc3; cfg+0x80..0xff =
       builder gated b40 mirror @0x14074c400; cfg+0x100 = 366650 lerp
       via [rbp+0x3f8]=out+0x278 @0x14074cccb; cfg+0x104 = builder
       FLT_MAX @0x14074bcfc / search distance @0x14074bfc4; cfg+0x108 =
       74c470 force-1 @0x14074cce4; cfg+0x109 = builder 0x101-word
       @0x14074bff6 / explicit 0 @0x14074c26c; cfg+0x10a = 74c470
       force-0 @0x14074ccec (builder calc @0x14074bd1e clobbered);
       cfg+0x10b/+0x10c = NO writer located (residue -> ctrl+0x1a4/1a5);
       cfg+0x10d = builder setne @0x14074bd36; cfg+0x10e = builder read
       @0x14074bd0f only (candidate writer 0x140742459 in 0x140741cf0,
       provenance open); cfg+0x10f = 74c470 force-1 @0x14074ccdc;
       cfg+0x110..0x11f = builder angles @0x14074bfff-c067 then 74c470
       qword-zero @0x14074ccf6/ccfd.
     - mm_camera out block: [out+0x26c]=0.1f, [out+0x270]=20100.0f
       (0x140366650 tail) never copied by 74c470 -- dead on this path.
     - No new pw_h_ struct field named beyond this comment block. */

/* H s113 (2026-12-09 20:26 UTC) cfg producer order + bce writers -- fresh
   bodies (scratch/objdump_7425a0_full_s113.txt,
   objdump_{74c470_callwin,74bae0_callwin,74b570,74b810}_s113.txt,
   objdump_text_s113.txt, scan_h113.txt; SHA-256 d854d698...86e0 verified):
     - Call order in 0x1407425a0 (28755b): per-object loop head
       0x140745a70 (cmp r12d,eax; je 0x14074621e @0x140745a73) ->
       builder 0x14074bae0 @0x140746221 (rcx=r15 holder) -> long body
       (world tick 0x1405ebd20 @0x1407462cb, holder matrix rewrites
       @0x140746a18/db2, 74b810 @0x140746ddb) -> traversal 0x14074c470
       @0x1407491c5 (rcx=r15, gated cmpb [rbp+0x910] @0x1407491aa).
       CFG reachability (objdump graph this session): builder reaches
       traversal (624-insn shortest path); traversal does NOT reach
       builder (36 nodes -- tail epilogue). So builder runs BEFORE
       traversal in the same pass; 74c470 force-writes (bc8=1/bca=0/bcf=1/
       bd0=0) clobber builder values on that path, and the builder b40
       mirror (@0x14074c3c5) snapshots pre-clobber matrix.
     - [holder+0xbce] (=cfg+0x10e) writers (complete disp-0xbce census
       over .text this session: 3 stores + 1 cmp + 1 read):
       (a) holder_bce_toggle_from_2408 @0x14078c7a0 (r13=rcx holder):
       [bce]==![state+0x2408] when [holder+0x4bd]!=0 (@0x1407907b1);
       (b) holder_bce_zero_on_clear @0x14076a210 (rcx holder, caller
       in 7425a0 @0x140743876 rcx=r15): [bce]=0 on clear arm
       @0x14076a2bf; (c) 0x140741cf0 @0x140742459 [rsi+0xbce]=1 is a
       DIFFERENT base (rsi=rcx wrapper, [rsi]=scene; sole caller
       @0x1407a3004 rcx=lea[r13+0x38]) -- NOT the cfg holder.
       0x140790f1a [r15+0xbce] toggle is wrapper-base (rcx=[sim+0xce190]
       +0x38) -- NOT the cfg holder either.
     - No new pw_h_ struct field named beyond this comment block. */

/* H s115 (2026-12-09 20:33 UTC) texture-resource cache pair adjudication --
   fresh bodies (scratch/objdump_{1b1510,1b2530}_s115.txt; SHA-256
   d854d698...86e0 verified; COL/TD raw decode this session):
     - mm_resource_texture vt 0x140baddb8 (COL 0x140bd7ba0, TD
       .?AUmm_resource_texture@@ @0x140ce0088, name at TD+0x10):
       slots +0x00 0x1401add20, +0x08 0x1401ad350 (slot8 load),
       +0x10 0x1401ad650 (slot10 release), +0x18 stub 0x14008fce0;
       +0x20 = 0 (null), +0x28 = string bytes. Length 4.
       Base mm_resource vt 0x140b5b2c8 (COL 0x140becff8, TD
       .?AUmm_resource@@): +0x00 0x1401ad0b0, rest stub.
     - texture object (0x68): vptr, refcount @+0x08, intrusive next
       @+0x18, type int @+0x38, name bytes @+0x40, name len @+0x48,
       sampler ints @+0x50/+0x54/+0x58, dims @+0x60/+0x64 (=1 at
       creation). Cache walks manager lists at +0x00 and +0x18.
     - texture_resource_load_by_name @0x1401b2530 destroys the caller's
       str16 buffer on both returns (free @0x1401b25f5 + zero @0x1401b260b
       after the find-or-create call) -- callers must not reuse it.
     - No new pw_h_ struct field named beyond this comment block. */

/* s116: ctx988 funnel-ring push family (all in 0x14067xxxx, skeleton grow+div+imul+init 0x1408b03f0):
   ring318 0x140673080 stride 0xc8 grow 0x1408e45a0 c1=[rbp+0x77] c2=[rbp+0x7f];
   ring348 0x1406732a0 stride 0xe0 grow 0x1408e4490 c1/c2=0 (movw 0);
   ring378 0x1406734e0 stride 0xe0 grow 0x1408e4490 c1=[rbp+0x77] c2=[rbp+0x87];
   ring390 0x140673750 stride 0xc8 grow 0x1408e45a0 c1=0 (movb);
   ring360 0x140673920 stride 0xc8 grow 0x1408e45a0 c1=[rbp+0x7f] (no c2).
   Init 0x1408b03f0 writes word$1@c0 (visible=1,c1=0) + c2=0; push bodies overwrite c1/c2.
   Funnel blocks 4/5 consume ring378 via mesh_draw_depth_anim 0x1406796c0 with cheap slot +0x2528;
   full slot +0x1f8 (r8b=1) has no located reader. */

/* H s117 (2026-12-09 20:38 UTC) resource-manager + timed-section adjudications --
   fresh bodies (scratch/objdump_resmgr_s117.txt, objdump_ad130_s117.txt,
   objdump_1ac120_s117.txt, objdump_1ac7e0_s117.txt, objdump_1bb820_s117.txt,
   objdump_1b2e90_s117.txt; SHA-256 d854d698...86e0 verified):
     - manager intrusive lists (pw_h_intrusive_list): head @+0x00/+0xc0..,
       tail @+0x08/+0xc8.., count @+0x10/+0xd0.. (stride 0x60 per list in drain);
       node links prev @+0x10, next @+0x18, owner @+0x20.
     - promise rings (advance at mgr+0x240: buckets+0x00/cap+0x08/start+0x0c/
       count+0x10, subring +0x18; step at mgr+0x270: +0x30/+0x38/+0x3c/+0x40):
       advance dispatch slot+0x20, step dispatch slot+0x28 then slot0(1) destroy.
     - timed section ring: buckets of 0x98 entries; entry name string @+0x00,
       sample pairs @+0x10 (start) / +0x18 (end), 16B stride, count @+0x90 max 8;
       ring push stack ptrs @+0x78, stack count @+0xf8, mutex/logic @+0x28.
     - ui batch execute_b: program holder at [batch+0x08]; attrib table
       @[holder+0x468] stride 16B, count @[holder+0x4e0] (cf funnel 8B stride).
     - No new pw_h_ struct field named beyond this comment block. */

/* H s118 (2026-12-09 20:40 UTC) UI slot30 family + generic ring helpers +
   GLEW globals adjudications -- fresh bodies
   (scratch/objdump_{6168c0,250fd0,246760,8e0750,8d2320,8e2260,8bce20,
   8d7ef0,8db930_full,8b24c0}_s118.txt, scan_h118.txt, scan_h118b.txt;
   SHA-256 d854d698...86e0 verified):
     - UI slot30 (+0xf0) shared bodies: fanout_7 (3 owners: save_game_dialog
       vt 0x140b0a678 / tooltip vt 0x140b0a300 / thumbnail vt 0x140b84c48,
       children +0x58..+0x80 + tail +0x88); tool_shelf/data_table ring
       (buf+0x60/cap+0x68/head+0x6c/count+0x70, no byte+0x1c store);
       scrollbar/background (+0x58 forward + byte+0x1c store);
       list_box slot1 (shared x33 vtables, builds bg rectangle +0x88 +
       scroll_container +0x90); leaf mm_ui_element slot30 (81 E8 + 8 E9
       direct, 123 qword -- alpha*scale into +0x58 child + +0x130 tail).
     - Generic ptr ring {buckets+0x00, cap+0x08, start+0x0c, count+0x10}:
       pop_front 0x1408d2320 (E8 x18), resize 0x1408e2260 (E8 x3060+E9 x5,
       verbatim-cap), sorted insert 0x1408bce20 (E8 x45+E9 x2, binary
       search + dedupe + bubble-up), sorted erase 0x1408d7ef0 (E8 x136+E9 x3
       on set at +0x48..0x58 with [node+8] refcount), string16 ring clear
       0x1408db930 (E8 x171+E9 x2, stride-16 {ptr,len}).
     - ring_sort_by_fnptr_comparator 0x1408b24c0 (E8 x12): lock delegates
       around range worker 0x1408e4e10 + recursive 0x1408e4f10; comparator
       via [elem.vt+0x10].
     - GLEW globals (anchored census): EnableVertexAttribArray FF15 x93,
       Uniform1i x160+8jmp, UniformMatrix4fv x247+13jmp, UseProgram
       x202+4jmp, DisableVertexAttribArray x114; loads x0 all; single
       loader store each (0x140999743/a69/c59/c78/705).
     - No new pw_h_ struct field named beyond this comment block. */

/* H s119 (2026-12-09 20:45 UTC) single-owner UI slot1/slot3 adjudications,
   background/scroll_container/editbox cluster -- fresh bodies
   (scratch/objdump_{2465e0,246700,245430,24bd10,24be20,24c6a0,2507b0,2508f0}_s119.txt,
   scan_h119.txt, scan_h119b.txt; SHA-256 d854d698...86e0 verified):
     - background (vt 0x140b5cc68, COL .?AUc_ui_element_background@@):
       slot1 0x1402465e0 (pdata, 275b) builds rectangle child into +0x58
       then tail-jmps own slot30 with gated byte+0x6c; slot3 pulse
       0x140246700 (NO pdata, 85b) counter +0x64 steps toward target +0x68
       (15 by construction, s73) gated by byte+0x6c, tail-jmps slot30 with
       trunc(255/target*counter); bg slot30 = shared 0x140246760
       (s71/s72/s118).
     - rectangle (vt 0x140b9d840) / icon_rectangle (0x140b12a08) / image
       (0x140b78570) slot30 = shared 0x140245430 (NO pdata, 20b):
       change-gated [this+0x5c]=r8b, [this+0x1c]=(r8b!=0) only on change.
     - empty_scroll_receiver (vt 0x140b1abc0, nested in scroll_container)
       slot30 = 0x14024bd10 (NO pdata, 10b): unconditional [this+0x1c].
     - scroll_container (vt 0x140b75e48): slot1 0x14024be20 (pdata, 776b)
       builds receiver +0x80 / capsule +0xa0 / scrollbar +0xa8 into +0x30
       ring, tail-jmps scrollbar slot30 with r8d=0; slot30 0x14024c6a0
       (pdata, 199b) forwards +0xa0 raw / +0xa8 gated (float+0x70>float+0x14)
       / +0x80 raw / ring +0x58, then byte+0x1c.
     - editbox (vt 0x140b08e98): slot1 0x1402507b0 (pdata, 309b) installs
       U=[this+0x78] via editbox_content ctor 0x14024f0d0, plain ret;
       slot30 0x1402508f0 (NO pdata, 90b) stores dword+0x6c=scale,
       U.byte+0x102=factor(gate byte+0x68 ? 0xff : 0x80), byte+0x1c.
     - No new pw_h_ struct field named beyond this comment block. */

/* H s120 (2026-12-09 20:48 UTC) research/pause/settings/chat/main-panel/
   file-grid slot1/slot30 adjudications -- fresh bodies
   (scratch/objdump_{605520,6fd470,79f0a0,7a0f40,254420}_s120.txt,
   scan_h120.txt, scan_h120b.txt; SHA-256 d854d698...86e0 verified):
     - research_information (vt 0x140b4b4d0, COL
       .?AUresearch_information@c_ui_map_research_view@@): slot1
       0x140605520 (pdata, 113b) alloc 0xb0 scroll_container via ctor
       0x14024bd20 (float 0.025f [0x140bb3e60] verified), register
       0x1408fade0, stored [+0x68]; slot30 = shared forwarder
       0x1406055a0 (NO pdata, 14b, gap 605591-6055b0).
     - pause_menu_interface (vt 0x140b08ca0, COL
       .?AUc_ui_pause_menu_interface@@): slot30 = same shared
       forwarder 0x1406055a0 -> main_panel slot30; qword census x2
       sole pair (pause @0x140b08d90, research @0x140b4b5c0).
     - settings_view (vt 0x140b63468): slot30 0x1406fd470 (pdata,
       335b) 11 slot30 calls (+0xe8/+0xf0/+0xf8-guarded/+0x100/+0x108/
       +0xc0/+0xc8/+0xd0/+0xd8/+0xe0/+0x68/+0x70), tail-jmp direct
       leaf 0x140251490 on [+0xb0].
     - chat_box (vt 0x140ba5cf0): slot30 0x14079f0a0 (pdata, 94b)
       calls [+0x70]/[+0x60], tail-jmp [+0x58].
     - main_panel (vt 0x140b000a0): slot30 0x1407a0f40 (pdata, 678b)
       27 calls + tail [+0x148]; execution order +0xc0 BEFORE
       +0xb0/+0xb8 (corrects s59 contiguous claim).
     - file_grid (vt 0x140afce80): slot30 0x140254420 (pdata, 477b)
       rows ring {+0x58/+0x60/+0x64/+0x68} gated per-row, null-tested
       +0x70/+0x78, show/hide transition (0x140255830 / 0x140252cb0
       hide loop), tail +0x110/+0x118/+0x100/+0x108 (+0xe8/+0xf0/+0xf8
       if dword+0xb8!=0), byte+0x1c epilogue.
     - No new pw_h_ struct field named beyond this comment block. */

/* H s121 (2026-12-09 20:50 UTC) single-owner UI slot1/slot3 batch +
   file_grid show-dispatch adjudications -- fresh bodies
   (scratch/objdump_{79edf0,79f410,7a1230,7a1da0,253490,253f20,254060,
   8d3080,8e02c0,8e0250,255830}_s121.txt, scan_h121.txt, scan_h121b.txt;
   SHA-256 d854d698...86e0 verified):
     - chat_box (vt 0x140ba5cf0): slot1 0x14079edf0 (pdata, 685b)
       builds [this+0x58] rect / [this+0x60] scroll_container (ctor
       0x14024bd20) / [this+0x70]=T editbox (ctor 0x140250680), T text
       via 0x1402509c0 (template @0x140ae18ee + ASCII table @0x140ba7e00);
       plain ret, no slot30 kick.
     - main_panel (vt 0x140b000a0): slot1 0x14079f410 (pdata, 6763b)
       23 op-new / 19 lang / 16 push / 6 register; installs S
       (chat_box) at [+0x160] sole store @0x1407a087d.
     - pause_menu_interface (vt 0x140b08ca0): slot1 0x1407a1230
       (pdata, 2915b) builds +0x60 root / +0x68 panel / +0x78
       save-dialog / +0x88 load-view / +0x80 / +0xa8 / +0x90/98/a0,
       tail-jmp slot30; slot3 0x1407a1da0 (pdata, 252b) alpha lerp
       [this+0x120] *0.2 toward mode target + [this+0x11c] fade-hold
       countdown (mode9 seeds 0x12c=300, clamp 60, *4.25f).
     - file_grid (vt 0x140afce80): slot1 0x140253490 (pdata, 1899b)
       4 rows (ids 0xa95/98/9c/9e) -> +0x110/118/f0/f8, editbox +0x100,
       dropdown +0xe8 (fnptr +0xd8=0x140254600, backptr +0xe0),
       refresh 0x140254620, gated footer +0x70/+0x78; slot33
       0x140253f20 (pdata, 309b) mode setters 0/2 via +0x110/+0x118
       buttons; slot3 0x140254060 (pdata, 789b) mode1 setter (search
       text vs [+0x128], [this+0x120]=1 @0x140254291, toggle swap
       [+0x124]<->[+0x120]); show 0x140255830 (pdata frag 6b, logical
       508b) mode dispatch 0/1/2 -> layouts cc0/a30/ee0 + prune/
       position loop + [+0x138] tail relayout.
     - dropdown<uint> (vt 0x140b501d8): slot1 0x1408d3080 (pdata,
       1846b) 9 children (head window read; final tail child beyond
       window, same as s66).
     - list_item<T> x33 (vt example 0x140b62160): slot1 0x1408e02c0
       (pdata, 768b) bg/label/outline at +0x68/+0x70/+0x78; slot30
       0x1408e0250 (pdata, 109b) forwards +0x68/+0x70 raw, gates
       +0x78 on byte[this+0x84] (cmove) tail-jmp.
     - No new pw_h_ struct field named beyond this comment block. */

/* H s122 (2026-12-09 20:56 UTC) frustum/texture/shader re-verifications --
   fresh censuses (scratch/scan_h122.txt, scan_h122b.txt; SHA-256
   d854d698...86e0 verified) + body re-reads
   (scratch/objdump_185d80_s101.txt, objdump_186ab0_s101.txt,
   objdump_2fa570_s101.txt head, objdump_193490_s102.txt,
   objdump_1935c0_s102.txt, objdump_1ad6d0_s99.txt head,
   objdump_1b0740_s104.txt head, objdump_183600_s104.txt,
   objdump_1b0250_s122.txt full):
     - frustum plane record (stride 0x18): {double d @+0x00,
       float n[3] @+0x08/+0x0c/+0x10}; default init
       0x140185d80 writes d=0, n=(1.0f,0,0) (qword@d, qword@+8
       0x3f800000, dword@+0x10=0); builder 0x1402fa570 writes six
       planes from camera (angle @cam+0x278, basis @cam+0x248..,
       eye @cam+0x68..), normals normalized via 0x140175690 x6;
       test 0x140186ab0 picks farthest AABB corner per normal sign,
       returns (d > dot) true=outside.
     - TXTR header block (0x10): {u32 format@+0, bool flag@+4
       (stored sete(byte==1)), u16 w@+6, u16 h@+8}; stream
       {ptr@+8, remaining@+0x10, dir@+0x14} (dir==0 read,
       !=0 write); converter 0x140193490 advances block stride
       0x10 then tail-jmps stream_advance 0x1408f43e0.
       8B file header via 0x1401937f0 (4 bytes + u32 @+4).
       Validation in loader 0x1401935c0: format 1..5, w/h nonzero
       pow2, w==h, [out+0x20]!=0 (level-ring count).
     - mm_resource_texture vt 0x140baddb8 (COL 0x140bd7ba0,
       TD .?AUmm_resource_texture@@, 4 slots): +0x00 0x1401add20,
       +0x08 0x1401ad350 (slot8 load), +0x10 0x1401ad650,
       +0x18 stub 0x14008fce0. Descriptor builder 0x1401ad4a0 and
       GL upload 0x1401ad6d0 are FREE functions (E8 x12/x2,
       zero qword) -- not vtable slots. Upload sampler consts:
       [0x140bb4d38]=9729.0f, [0x140bb4d40]=9987.0f,
       [0x140bb4d48]=10497.0f, [0x140bb4d9c]=33071.0f.
     - mm_resource_program vt 0x140b14748 (COL 0x140be8048,
       TD .?AUmm_resource_program@@, 4 slots): +0x00 0x1401b1310,
       +0x08 0x1401b0250 (create_and_link), +0x10 0x1401b0700,
       +0x18 0x1401b0640. Program object: handle @+0x50,
       stage handles @+0x44/+0x48/+0x4c, uniform names
       @+0x58+16*i (count +0x458), locs @+(i+6)*2*8+0x58;
       attrib names @0x460+16*i (count +0x4e0), locs
       @0x468+16*i; extra attach list @+0x4e8/+0x4f0 (count
       +0x560). Stage compiler 0x1401b0740 (1 stage/call):
       "#version 330\n\n" @0x140b87c20 + define-ring
       (stride 0x20, divl) + single file read via vfs
       0x140183bc0, "#include" marker scan only (no recursion).
     - vfs kind loader 0x140183600: generic kind-switched
       (kinds 0..5, jump table @0x1401838c0), mutex-guarded
       (counters @ctx+0x98/+0x9c); kind4 arm returns 0
       unconditionally; kinds 0/1/2/3/5 resolve via
       0x140182dd0 + 0x140182d10. No audio/texture branch.
     - No new pw_h_ struct field named beyond this comment block. */

/* s123: mm_resource_program extra-attach list + vfs kind census.
   Program object (alloc 0x5b0 in ctor 0x1401b16c0):
     vt @+0x00 = 0x140b14748 (COL 0x140be8048, TD .?AUmm_resource_program@@;
       slots +0x00 0x1401b1310 destroy, +0x08 0x1401b0250 create_and_link,
       +0x10 0x1401b0700 delete_gl_program, +0x18 0x1401b0640 reload)
     key type @+0x28 (dword), key str16 @+0x30 (ptr/len/capacity),
     has-geo byte @+0x40, stage handles @+0x44/+0x48/+0x4c,
     dirty dword @+0x54, program handle @+0x50.
     uniform name/loc tables @+0x58 (count +0x458),
     attrib name/loc tables @+0x460 (count +0x4e0).
     extra-attach list @+0x4e8: vector header {ptr@buf+0, cap@+0x08?...,
       count@+0x78 relative == [obj+0x560]}; elements 0x18 bytes
       {int32 loc @+0x00, char* name @+0x08} (element size 0x18 confirmed
       by vec ctor 0x14095c9f8 edx=0x18/r8d=5 and by consumer strides
       @0x1401b04a7/af: (rcx=3*i, [rbx+rcx*8+0x4f0] name, [rbx+rcx*8+0x4e8] loc)).
     Born EMPTY: ctor stores count 0 @0x1401b1794 and the vector header
     qwords are never independently written -- NO store to [reg+0x560]
     exists on any program base binary-wide (anchored census scan_h123:
     141 disp-0x560 mem ops, only consumer cmp @0x1401b04c1 in
     create_and_link; partial-width 0x55d/0x55e/0x55f dst-form = 0).
     The loop @0x1401b04a1-c7 therefore iterates zero times on every
     located path; the list is candidate-dead pending a dynamic
     [obj+0x560] nonzero observation (standing item now static-closed).
     Vec headers destroyed in dtor body 0x1401b1350: +0x598/+0x580/+0x568
     via 0x1408c74c0, +0x4e8 via 0x14095c928.
   vfs_named_blob_try_load_by_kind 0x140183600 kind census (13 sites):
     imm5 x7, imm3 x2 (steam_api.dll/steam_api64.dll literals),
     arg-forwarded x4 (wrapper 0x140183bc0 forwards its own dl).
     Kind4 (return-0 arm @0x1401837e4) is never passed imm at any direct
     site; upstream of the 4 forwarding sites unresolved this session.
     Jump table @0x1401838c0 dwords: {0x1836d5,0x1836d5,0x18376d,0x18376d,
     0x1837e4,0x1836d5} (file offsets -- RVA forms; add 0x140000000).
   No new pw_h_ struct field named beyond this comment block. */

/* s124: vfs kind census closure + application owner subobjects.
   c_application (COL 0x140bcbd40, TD .?AUc_application@@, vt 0x140b18980;
     template sibling mm_application<c_application_data> COL 0x140bdf0e0,
     TD .?AU?$mm_application@Uc_application_data@@@@, vt 0x140b98360):
     [this+0xdb0] = mm_resource_buffer_type template subobject
                    (vt 0x140ba7d80, COL 0x140bd4498,
                     TD .?AU?$mm_resource_buffer_type@$0IIJC@@@;
                     destroyed by restamping buffer vt 0x140b10b30 then
                     base mm_resource vt 0x140b5b2c8, free [sub+0x30]);
     [this+0xdf0] = mm_resource_program-family subobject (dtor body
                    0x1401b1350 destroys vecs +0x598/+0x580/+0x568/+0x4e8;
                    the 0x14089c51e call is teardown of c_application's
                    embedded program, not a buffer -- s123 open note closed).
     Teardown fn 0x14089c500 (pdata 89c500-89c56f): E9 x5 entries,
     tail-jmp 0x1401bea60 after restamps.
   COL idiom verified fresh this session: [COL+0x00]=1 (sig),
     [COL+0x04]=0 (undName off), [COL+0x0c]=pTypeDescriptor RVA;
     TypeDescriptor name at [TD+0x10]. (Earlier decode attempts that
     read pTD at +0x08 return garbage -- recorded to save rework.)
   vfs kind domain (0x140183600): kinds {0,1,2,3,5} live; kind4 arm
     (jump table @0x1401838c0 -> 0x1401837e4, return-0) unreachable at
     every imm/register-forwarded site (13 direct + 26 wrapper callers +
     texture-slot8 + wav + audio chains + program-key chains, all
     scanned this session). Residual computed-base legs: object field
     bytes [rdi+0x3c] (audio, site @0x1401ab2a6 in fn 0x1401aa310) and
     [rsi+0x28]/[rax+0x28] (shader, sites @0x1401b093c/@0x1401b0e25 in
     0x1401b0740) -- writers not located; program-key domain {0,1,5}
     (88 callers) makes the shader leg kind4-free unless a field write
     bypasses the key copy @0x1401b1713-15. No new pw_h_ struct field
     named beyond this comment block. */

/* H s125 (2026-12-09 21:12 UTC) vfs-kind field writers -- both s124
   computed-base caveats closed (scratch/scan_h125.py/.txt,
   scan_h125b.py/.txt, objdump_{1ab5e0,aa200,aa310win,aa900,1b16c0,
   1aff10,1ad200,1ac4f0,1ac6a0}_s125.txt; SHA-256 verified):
     - audio voice chan [chan+0x3c] (kind byte read @0x1401ab2a6 in
       audio_streaming_pools_update 0x1401aa310; rdi via slot holder
       [[r15+0x18]] @0x1401aaf6b/74, r15=lea[poolC+8]):
       writers = audio_voice_channel_create_with_kind5 0x1401ab5e0
       ([rcx+0x3c]=5 @0x1401ab67f, rcx=[[rsi]] deref; chan alloc 0x58
       @0x1401ab61e) and audio_voice_channel_alloc_zeroed 0x1401aa200
       (alloc 0x70 @0x1401aa225; qword zero [chan+0x38] @0x1401aa25b
       covers +0x3c => born 0). Binary-wide [reg+0x3c] imm stores
       (89): values {0,1,2,5,15,49,70,255,float-bits} -- NO 4.
       Audio-cluster register-source [reg+0x3c] stores = only the
       imm5 site. Domain {0,5}.
     - shader program [obj+0x28] (kind dword read
       @0x1401b093c/@0x1401b0e25 in shader_prepend_version_and_compile
       0x1401b0740): program-proximity fns = {0x1401aff10, 0x1401b16c0,
       0x1401b2db0} (vt 0x140b14748 stamp / ctor call); direct-form
       [reg+0x28] stores in them = 0. Alias stores: ctor 0x1401b16c0
       lea rcx,[obj+0x28] @0x1401b170a + mov[rcx]=[key+0] @0x1401b1715
       (domain {0,1,5}, s124); embedded ctor 0x1401aff10 via helper
       0x1401ad200 mov[rcx]=edx with edx=0 @0x1401aff90/0x1401ad21c
       (=> born 0; sole caller fn 0x1401bc440 @0x1401bc61a,
       rcx=lea[owner+0xdf0], name "basic_shader_line" @0x140b889c0 --
       the c_application embedded program, s124).
       Lone other [reg+0x28]=4 store @0x1401dde97 (fn 0x1401ddbb0)
       is mm_application_kernel_section_profiler (vt 0x140b05b40,
       COL 0x140bf4c70) string16 length -- not a kind.
     - Kind4 verdict (0x140183600): UNREACHABLE at every located
       site including all field-byte legs. No new pw_h_ struct field
       named beyond this comment block. */

/* H s126 (2026-12-09 21:28 UTC) frame-setup census + scissor stack +
   FBO texture generators -- fresh censuses (scratch/scan_h126.py/.txt,
   scan_h126b.py/.txt SHA-256 d854d698...86e0 verified) + bodies
   (scratch/objdump_{scissor,scissor2,scissor3,242a30,242b00,8d39a0,
   8e0610,481242,1ae120,1ae810,1af3f0,1df950}_s126.txt):
     - scissor ring (globals .data): {ptr @0x140cefe28, cap @0x140cefe30,
       head @0x140cefe34, count @0x140cefe38}; entry stride 0x10
       {x @+0x00, y @+0x04, w @+0x08, h @+0x0c} (dwords). True-enable
       byte [0x140cc3274]. Push 0x140242120 (pixel-convert vs
       [win+0x8f0/8f4/900], intersect top, divl per push), pop
       0x140242370 (shrink cap/2 when count<cap/2 && cap>0x20 via
       0x1408e14a0; free at 0), setter 0x140242450, next-slot
       0x1408d39a0 (grow max(2cap,0x20)), snapshot 0x140242a30 /
       restore 0x140242b00 (whole-stack save across UI draws;
       frame-loop reset fn 0x1408e0610 frees ring + clears byte +
       draws via 0x1401df950/0x1401dfb20 then restore).
       glScissor IAT [0x140a976d8] FF x6 all in this UI cluster;
       GL_SCISSOR_TEST=0xc11 enable/disable FF sites all in same
       cluster + frame-reset @0x1408e0691. No world-render consumer.
     - immediate-mode cluster extension: 0x140481242 (479b) and
       0x14048198b (2849b remaining) are pdata-fragment continuations
       of one logical body (prev-end==start, zero E8/E9/qword entry
       refs); do NOT cite as standalone entries (validator would
       reject 481242 as inside-function). Cluster bodies otherwise
       unchanged (s1/s23: 9 fns, glBegin/glVertex3d fixed-function).
     - FBO texture generators (free fns, slot8-only callers):
       0x1401ae120 (984b, E8 x2 in 0x1401ae530) switch [img+4] 1..10
       internalformats {0x81a6+0x1902 src0 type0x1405 (x2 arms),
       0x84fa/0x84f9, 0x88f0, 0x1908/0x1401, 0x1908/0x1406,
       0x8814/0x881a, 0x1903, 0x8227/0x8229/0x822d/0x822f} ->
       FramebufferTexture2D GLEW [0x140ce9688] @0x1401ae421 aff
       0x8ce0; 0x1401ae810 (1004b, E8 x2 in 0x1401aec00) _multiple
       sibling (format table not re-decoded); 0x1401af3f0 (680b,
       E8 x1 in 0x1401af6a0) mipmapped sibling + GenerateMipmap
       GLEW [0x140ce9700] @0x1401af5f1. Renderbuffer gen
       0x1401af090 (528b, E8 x2 in 0x1401af2a0) unchanged.
     - frame-setup literals: glEnable imm histogram (86 sites)
       {0xb71 DEPTH_TEST x45, 0xbe2 BLEND x13, 0xb44 CULL_FACE x10,
       0x8037 POLYGON_OFFSET_FILL x7, 0xc11 SCISSOR x5, 0xb90 STENCIL_TEST x2,
       0x864f x1, none x3}; glDisable (81) {0xb71 x42, 0xb44 x9,
       0xc11 x7, 0x8037 x7, 0xbe2 x5, 0xb90 x3, 0x809d x1, 0x864f x1,
       none x6}. glClear 18 sites (masks via wrappers 0x1401adee0/
       0x1401adf90/0x1401be190 + pass sites; no separate mask census).
       glViewport 44 sites (top tile fn 0x1406e66e0 x6). No new
       pw_h_ struct field named beyond this comment block. */

/* H s127 (2026-12-09 21:43 UTC) s126 micro-notes closed -- fresh
   verification (scratch/scan_h127{,b}.py/.txt SHA-256 verified,
   objdump_{1ae810,1ae120,1be1,1af3f0}_s127.txt):
     - GL_POLYGON_OFFSET_FILL bare-imm cluster (7 enable + 7 disable
       sites, all in editor/debug/state fns + tile funnel; NONE in
       render_submit_pass 0x1406d4de0 / funnel 0x1406de000):
       enables @0x140483dd5 (fn 0x140483d20), @0x1406e2d63 (fn
       0x1406e24b0 tile funnel, paired GL_BLEND 0xbe2 @0x1406e2d58),
       @0x1407e5dd3 (fn 0x1407e57d0 gated [r15+0x1808]!=0),
       @0x1407ef4c1 (fn 0x1407edfd0), @0x1407f00dd (fn 0x1407f00b0),
       @0x1408716c9 (fn 0x1408701d0), @0x14088a589 (fn 0x14088a4f0);
       disables @0x1404841cd, @0x1406e2ee9, @0x1407e67e4,
       @0x1407eff98, @0x1407f06af, @0x140871ef2, @0x14088a60c.
       Each enable immediately followed by glPolygonOffset FF with
       (-1.0f,-1.0f) @[0x140bb50b0] (x5) / (5.5f via xmm11 @0x1406e2d69,
       [0x140bb4990]=5.5f decoded) / gated xmm6 / reduced-form
       (-100.0f @0x140bb543c, -1.0f) @0x14088a58f-597 pair.
       Dispatcher path uses WRAPPERS instead: toggle 0x1401be160
       (ecx=0x8037, E8 x22) + tail 0x1401be180 (xmm swap, E8 x11);
       true GL_BLEND toggle sibling 0x1401be110 (ecx=0xBE2, E8 x18).
       No new pw_h_ struct field named beyond this comment block.
     - FBO _multiple generator 0x1401ae810 CLOSED: jump table
       @0x1401aebd4 (10 dwords, switch [img+8]-1); arm format table
       census-identical to single-target 0x1401ae120 (decoded in
       s127 scan + fresh objdump_1ae810_s127.txt); only structural
       diff = attachment-point table select @0x1401aeb04 (indexed by
       [img+4]) vs fixed 0x8ce0. String "target" @0x140b87b0c is the
       error-tag, not a format name (both gens @0x1401ae450/@0x1401aeb4d).
     - Census correction: glEnable 0xB44 CULL_FACE = 11 (not s126's
       10); glDisable 0xB44 = 10 (not s126's 9) -- s126 undercounted
       by one each (anchored scan_h127b (d) windows fresh). glEnable
       None-class = 2 (tail-jmps @0x1401c2506/@0x140242366, ecx
       inherited -- NOT bare sites); glDisable None = 4 (one is the
       0x1404819a9 fragment-head call inside continuation fn
       0x14048198b, no preceding ecx -- unverified arg, do not cite
       as 0xB44). */

/* H s129 (2026-12-09 22:02 UTC) s128 completion -- first-party
   re-verification (scratch/scan_h128.py/.txt + objdump_{1adee0,
   1adf90,1c2040,1c2300,481820,6deaf3,6dd2de}_s128/s129.txt):
     - target_bind_viewport 0x1401adee0 glClear mask bits:
       dl!=0 -> 0x4000 (GL_COLOR_BUFFER_BIT), r8b!=0 -> 0x100
       (GL_DEPTH_BUFFER_BIT), r9b!=0 -> 0x400 (GL_STENCIL_BUFFER_BIT);
       glClear(ebx) gated ebx!=0; all-zero triple = bind-only
       (5 sites in dispatcher: @0x1406d580c-class). 21 E8 sites
       recomputed: 0x4100 x1, 0x4000 x6, 0x4500 x1, 0x400 x4,
       0x500 x4, 0 x5 (see PROGRESS s129 finding 1).
     - target_bind_clear_color_argb 0x1401adf90: esi 0x4000 default,
       r8b!=0 -> 0x4100 (sites r8b=1 x9 / r8b=0 x4 of 13).
     - render_clear_color_and_depth_mask 0x1401be190: glClear(0x4100)
       unconditional tail; edx provenances: stack-imm store x13
       (values 0xff000000/0xff808080/0xff303030/0xff646464/
       0xffc8ba68/0xffaaaaaa) + [rdx+0x38] x1 @0x1407b0f3d.
     - Legacy None-class closures: 0x1401c2040 (ecx=0xb44 survives
       float block -> glDisable(0xb44) @0x1401c21e2); 0x1401c2300
       (ecx=0xb44 -> tail glEnable @0x1401c2506); 0x140481820 true
       entry (ecx=0xb71 @0x140481885 -> glDisable @0x1404819a9);
       dispatcher epilogue @0x1406d4dd6 (ecx=0xb90 stencil tail);
       0x1407bec58 head-inherited ecx, arg unresolved.
     - gaussian frag 0x1406deaf3: pdata CONFIRMS continuation
       (entry 0x1406deae0 -> fallthrough; E8-to-frag x0, E8-to-
       entry x4: @0x1406d9a2d/a59/dd2aa/dd773); clear1 mask =
       r12b?0x4100:0x4000 (@0x1406deb22/27/3a -> @0x1406deb6a),
       clear2 = 0x4000 unconditional (@0x1406decb8 -> @0x1406dece2).
     No new pw_h_ struct field named beyond this comment block. */

/* H s130 (2026-12-09 22:09 UTC) last None-class glDisable site closed --
   fresh objdump scratch/objdump_7beb70_s130.txt + pefile pdata/IAT
   decode (SHA-256 d854d698...86e0 verified):
     - vehicle_editor_slot7_mode9_pass @0x1407beb70 (pdata frags
       beb70-bebaa/bebaa-bebdc/bebdc-bebe9/bebe9-bebf1/bebf1-bec19
       contiguous, then bec19-c0150; E9 x1 sole @0x1407eb43a in
       render_slot_7 0x1407eb410 (vt 0x140b524f8 slot7 @+0x38,
       verified this session); E8 x0/qword x0): head glViewport
       [0x140a97738] @0x1407bebb7 + clear 0x1401be190(0xffc8ba68)
       @0x1407bebc9; gate [subobj+0x108]==0x13 @0x1407bebce
       (jne exit-tail @0x1407bebd6); ==0x13 arm mov ecx,0xb71
       @0x1407bebe4 survives save block to glDisable [0x140a97648]
       @0x1407bec58 (GL_DEPTH_TEST); xor ecx + glDepthMask(0)
       @0x1407bec5e/60. Fragment seam at 0x1407bec19 (mid save-block)
       is why s127/s128/s129 scans read this site as None/caller-
       inherited; it is in-fn-stamped. Do NOT symbolize 0x1407bec19.
     - None-class glEnable/glDisable census now fully closed
       (s127 2+4 -> s129 5/6 resolved -> s130 last site). glDisable
       0xB71 (GL_DEPTH_TEST) count 42 -> do-cite as 43 (finding 1).
     No new pw_h_ struct field named beyond this comment block. */

/* H s131 (2026-12-09 22:14 UTC) render depth/downsample/gaussian bodies --
   fresh dumps scratch/objdump_{92b380,1778a0,1e7ec0,68e030,6ddc20_full,
   6dee00}_s131.txt (SHA-256 d854d698...86e0 verified, 26,482 pdata ranges):
     - mesh_draw_ring3a8_single_attrib @0x14092b380 (pdata exact, E8 x1
       @0x1406d65d5): desc hooks {loc_matrix @[desc+0x28]+8,
       loc_attrib @[desc+0x10]+8}; geo {count @[geo+0x5c], vbo @[geo+0x60],
       ibo @[geo+0x64]}; ONE attrib idx3 stride 0x1c; indices ptr = id*2
       (r9 = rbp+r9 @0x14092b407-413); count fallback to [geo+0x5c].
     - matrix4x4_identity_init @0x1401778a0 / copy @0x1401778e0: NO pdata
       entries (gap micro-fns; prev pdata end 0x140177891, next start
       0x140177930). fx16 identity + 16-dword copy.
     - matrix_compose_from_elem_mats @0x1401e7ec0: dst/rcx, srcB/rdx,
       scale xmm2->xmm6, out r9; translation lerp at +0x30/+0x34/+0x38.
     - gaussian_blur_descriptor_draw_setup @0x14068e030: SETUP-ONLY
       (UseProgram+enable+Matrix+Uniform1i x2+Uniform1f tail-jmp);
       zero draws. Uniform1f global [0x140ce6ff8].
     - render_downsample_pass @0x1406dee00: ColorMask+BindFB+Viewport+
       Clear(0x4000) head, program [state+0x1e30], Uniform2f aspect
       GLEW [0x140ce7060], one quad DrawElements, disable+UseProgram(0).
     - render_ocean_and_ring_draw_pass @0x1406ddc20 head: Disable blend
       / Enable depth / DepthMask(1) / Enable 0x864f / slot20 / BindFB /
       Viewport; dil gate to tail @0x1406ddfbd; ocean slot [state+0x320].
     No new pw_h_ struct field named beyond this comment block. */

/* H s132 (2026-12-09 22:10 UTC) gaussian pass + draw pair + ocean tail --
   fresh dumps scratch/objdump_{6deae0,68e110,6ddc20}_s132.txt,
   SHA-256 d854d698...86e0 verified, 26,482 pdata ranges:
     - render_gaussian_blur_pass @0x1406deae0 (frag chain to
       0x1406dedf8): 2 sub-passes; boolean byte [rsp+0xa0] selects
       descriptor pair (A: +0x13e8/+0x1348, B: +0x1438/+0x1398);
       each sub-pass = clear + setup(0x14068e030) + draw(0x14068e110)
       + inline attrib-disable loop + UseProgram(0) + ColorMask +
       DepthMask(1). Clear masks: A = r12b?0x4100:0x4000, B = 0x4000.
     - gaussian_blur_draw_quad_and_unbind @0x14068e110: unit0 always,
       unit1 iff byte[desc+0x48]!=0; 2 attribs stride 0x14; one
       DrawElements per call; unbinds tail.
     - render_ocean_and_ring_draw_pass @0x1406ddc20 tail (0x1406ddf4d+):
       inline ocean disable loop, UseProgram(0), Enable 0xb44,
       Disable 0xb90/0xb71, DepthMask(0); dil!=0 skips ocean+ring to
       the 0x1406ddfbd restore tail (Disable 0x864f, Enable 0xbe2,
       CullFace(0x405) tail-jmp).
     No new pw_h_ struct field named beyond this comment block. */

/* H s133 (2026-12-09 22:27 UTC) instanced uniform-block per-draw resolve --
   fresh dumps scratch/objdump_92b630_s133.txt + s75 bodies re-read,
   raw .text E8 censuses this session, rom shader greps this session:
     - mesh_draw_instanced_uniform_block @0x14092b630 (pdata exact):
       block-name resolve per draw: GetUniformBlockIndex(prog, "instance_data"
       @0x140af96b8) [0x140ceb190] @0x14092b6eb + UniformBlockBinding(prog, idx, 0)
       [0x140ceb1b0] @0x14092b704. Chunk <=1000 via BindBufferRange [0x140ceb128]
       @0x14092b74d + DrawElementsInstanced [0x140ce7bb0] @0x14092b771.
     - fish_mesh_draw_with_uniform_block @0x14067f9e0 + tail frag
       0x14067fbcf (fallthrough, no entry refs): identical resolve
       @0x14067fba5/bbe + chunk loop @0x14067fc0d/31. rom fish.glslv has
       NO instance_data block (grep zero) -- resolve is no-op there.
       Block consumers (only std140 blocks in rom/):
       foliage_instanced.glslv:31, depth_instanced.glslv:10,
       depth_instanced_cheap.glslv:6 -- all { mat4 instance_world[1000]; }.
     - mm_resource_program::create_and_link @0x1401b0250 resolves only
       uniform/attrib locs at link; block index never cached at load.
     No new pw_h_ struct field named beyond this comment block. */

/* H s134 (2026-12-09 22:36 UTC) geometry index width + FBO status --
   fresh dumps scratch/objdump_1afbf0_s134.txt + objdump_{target_gen,multiple_gen,
   msaa_gen,mipmapped_gen}_s134.txt:
     - mm_resource_geometry::upload_if_changed @0x1401afbf0: vertex upload =
       [this+0x4c]*[this+0x48] bytes (stride*count), index upload = 2*[this+0x50]
       bytes (fixed u16). Usage 0x88e4 = GL_STATIC_DRAW both sides.
     - All 82 glDrawElements IAT [0x140a97658] sites + both
       glDrawElementsInstanced sites pass type=0x1403 (GL_UNSIGNED_SHORT) --
       no 0x1405 (GL_UNSIGNED_INT) draw exists in the binary. Index counts
       therefore address u16 elements; >65535-vertex meshes need index
       splitting upstream (not traced this session).
     - glCheckFramebufferStatus [0x140ce9620]: 4 FF15 sites, all slot8 gens,
       ecx=0x8d40, result discarded (no cmp/test) -- incomplete FBOs undetected.
     No new pw_h_ struct field named beyond this comment block. */

/* H s136 (2026-12-09 22:43 UTC) s135 GL-census correction --
   fresh scans scratch/scan_h136.py/.txt + loader windows
   scratch/objdump_glewloader_fb_s136.txt (SHA-256 d854d698...86e0
   verified, 26,482 pdata ranges):
     - glew_map2.txt (s135 source) omits 3 heavily-called globals
       present in glew_map.txt: glBindFramebuffer @0x140ce95d8
       (FF15 x40+FF25 x4), glActiveTexture @0x140ceb7a0 (FF15 x138),
       glAttachShader @0x140cec520 (FF15 x3); and mis-names
       glBindVertexArray @0x140ceb1c0 as glDeleteVertexArrays
       (FF15 x1 @0x1401bda18, init-time gen+bind pair).
     - Register-load call form (mov reg,[global]; call *reg):
       glGetUniformLocation @0x140ce6ea0 x1, glGetAttribLocation
       @0x140ce6e08 x1 (both create_and_link, load-rate);
       glGetUniformBlockIndex @0x140ceb190 x2 (per-draw, s133).
     - Corrected called-distinct-GLEW-global count: 51 FF-form
       globals (union recount, scan_h136_union.txt) + 3 reg-load-only
       = 54 of 2,608 union distinct; s135 "47 of 2365" superseded
       (map2 dropped/mis-keyed 4 FF globals; map1 glBindBuffer
       @0x140cec328 is an off-by-one ghost for @0x140cec338 x380).
       No new pw_h_ struct field named.
     - Fresh VAO evidence: fn 0x1401bd750 gen+bind once at
       [rdi+0xda8] (@0x1401bda0c/18) -- the sole BindVertexArray,
       confirming no per-draw VAO binds exist.
   Scratch: scan_h136.py/.txt, objdump_{glewloader_fb,1adf53_bindfb,
   1af0df_bindrb,1b0250_attach,1b0250_locres,1bd750_vao,
   92b630_blockidx,67f9e0_blockidx}_s136.txt. */

/* H s137 (2026-12-09 22:46 UTC) register-load completeness --
   fresh scans scratch/scan_h137b.py/.txt (single-pass rip-load census:
   every REX 8B/8D mod=00 rm=101 over .text, 20,676 distinct targets;
   byte-scan step 1), SHA-256 d854d698...86e0 verified, 26,482 pdata ranges:
     - 8 load-only (rip-load, zero FF15/FF25) union globals: the s136
       trio (glGetUniformLocation @0x140ce6ea0 x1, glGetAttribLocation
       @0x140ce6e08 x1, glGetUniformBlockIndex @0x140ceb190 x2) PLUS 5:
       glStencilOpSeparate @0x140ce6fd8 x1 (wrapper 0x1401be020,
       jmp *r11), glCreateShader @0x140cec598 x1 (compile helper
       0x1401b0740), glMapBuffer @0x140cec4d8 x4 (fn 0x1407fc5c0,
       GL_ARRAY_BUFFER 0x8892 / access 0x88b8), glDebugMessageCallbackARB
       @0x140ce8af0 x1 (graphics_context_init, callback 0x1401bd300),
       glGetStringi @0x140ce77b8 x1 (texture_upload_to_gl aniso probe).
     - Corrected totals: 59 called distinct GLEW globals of 2,608 union
       (51 FF-any + 8 load-only); s136 "54" superseded. @0x140ceb420
       (FF15 x1) is a loader-init wglGetExtensionsStringARB slot, NOT
       glGetStringi -- its s136 name withdrawn (see above).
     - glBindFramebuffer @0x140ce95d8: FF x44 + rip-load x3 = 47 refs
       (s98 "44+6=50" double-count corrected: 1 load per slot20 body).
     - First scan_h137.py (REX len assumed 6) found 0 loads and was
       discarded; s137b (len 7) reproduces all s136 sites exactly.
       No new pw_h_ struct field named.
   Scratch: scan_h137.py (discarded), scan_h137b.py/.txt,
   objdump_{be020_stencil,6d6180_callers,1b10ee,1bd979,1ad840,1ae74e,
   7fd082}_s137.txt + inline windows (7fd48f/97e/dd94, 1aef3e, 1af82a). */

/* H s138 (2026-12-09 22:50 UTC) debug-callback ring + drain-cost notes --
   fresh dumps scratch/objdump_{1bd300,1bd290,1bd750,8e08d0,1af090,8d80b0}_s138.txt,
   scan_h138.py/.txt, rom shader census this session:
     - pw_h_id_ring { buckets+0, cap+8, start+0xc, count+0x10 } singleton
       @0x140d066a8 via gl_debug_dedup_ring_singleton 0x1401bd290;
       gl_debug_message_dedup_callback 0x1401bd300 dedups GL debug ids
       (scans twice over the same ring; appends on miss except ids
       {0x20061, 0x20071, 0x20092} by the accumulating-subtraction
       arithmetic @0x1401bd34c/357/360 (sub 0x20061; sub 0x10; cmp 0x21)).
       No logging in body. KHR control @0x1401bd9aa: source=0x1100 (ALL),
       type=0x9148 (DEBUG_TYPE_ERROR), severity=0, count=0 (broad enable).
     - Frame-loop drain owners differ per site (s138 correction to s23/s14
       summaries): head drain 0x1401b20d0 owner=inner+0x9150 @0x1408e0928
       (unconditional, before mode switch); mode-4 arm drains
       0x1401b1f60+0x1401b1b60 owner=[inner+0x9a30]+8 @0x1408e09f9/a0d;
       mode-3 tail drain owner=[inner+0x9a30]+8 @0x1408e0b1b;
       mode-1 tail drain owner=[inner+0x9a30]+8 @0x1408e0dfb (then
       bounded pump loop 0x1401b19f0 owner=[inner+0x9a20]+8 @0x1408e0e4b,
       <=10ms); mode-0 tail drain owner=[inner+0x9a30]+8 @0x1408e0f5b;
       converge tail (modes 0,1,2,3 fallthrough @0x1408e0f60): modes
       0/1/2/3 -> 0x1408e0fb8 stats path, mode 4 -> 0x1408e0f84 slot+0x30
       on [inner+0x9a20] + drain owner=[inner+0x9a20]+8 @0x1408e0fa7,
       other values -> 0x1408e10a5 direct tail. Present @0x1408e1109 is
       after ALL of the above (single unconditional tail).
     - glGetError IAT [0x140a97610] x44 FF15, all load/realloc-branch
       drain loops; no per-frame sites (scan_h138.txt).
     - rom/graphics/shaders/: 90 programs (v+f pairs exactly), 0 .glslg
       files, 5 .glslh helpers; fxaa.glslf embeds own #version comment
       (define only). Geometry stage is existence-gated in
       mm_resource_program::create_and_link (byte [this+0x40] @0x1401b0367)
       and never present in shipped rom/.
     No new pw_h_ struct field named beyond this comment block. */

/* H s140 (2026-12-09 23:12 UTC) immediate-mode entry verification --
   fresh scan_h140.py/.txt + objdump_{481820,1bee00,1c0320_head,1c0880_head,
   483d20_head,496700_head,497c20_head}_s140.txt; binary SHA unchanged:
     - OPENGL32 IAT immediates this session: glBegin [0x140a97690] all 43
       sites imm 0x4 (GL_TRIANGLES); glMatrixMode [0x140a976d0] 0x1700 x43 +
       0x1701 x39 + 4 inherited-in-window (b9-absent sites @0x1401bee22/
       0x1401c066b/0x1401c0b16/0x140481621, in-fn set earlier -- bodies
       window-read, do not cite imm for those 4); glVertex3d [0x140a97668]
       x125 FF15, glEnd [0x140a976e0] FF15 x35 + FF25 x4, glColor4f
       [0x140a97650] x43. All 207 immediate-mode refs sit in 9 logical
       bodies: 1bee00(273B,E8x9), 1c0320(1398B,E8x3), 1c0880(1184B,E8x1),
       1c0d20(3869B,E8x41), 4811d0-logical(E8x2 from inside 48198b frag),
       481820-logical(E8x1@0x1404afe54), 483d20(12424B,E8x1),
       496700(5380B,E8x2), 497c20(5220B,E8x1) = 8 symbolized entries
       (+4811d0 recorded unnamed this session; frag 481242 belongs to
       4811d0 body, frag 48198b to 481820 body, both zero entry refs).
     - Colour decode const [0x140bb4c74]=255.0f pefile-verified this
       session (bytes 00007f43); [0x140bb434c]=1.0f (glLineWidth arg).
     - No D3D/Vulkan surface: no such imports (imports.txt); the only
       per-frame path remains the GLEW funnel/dispatcher (s135/s136).
   No new pw_h_ struct field named beyond this comment block. */

/* H s141 (2026-12-09 23:16 UTC) predecessor immediate-mode body --
   fresh dumps scratch/objdump_{4811d0,4824ac}_s141.txt + call-site
   windows @0x140481b59-0x140481bc9 this session; binary SHA unchanged:
     - legacy_immediate_mode_ring_triangle_draw @0x1404811d0
       (pdata 4811d0-481242/481242-481809/481809-481817): draws ONE
       immediate triangle per element of an arg5 ring {ptr@+0, cap@+8,
       head@+0xc, count@+0x10} (same layout class as the s138 debug
       ring), issuing GL_TRIANGLES (ecx=4) Begin / 3x Vertex3d / End /
       1x Color4f per mesh element. Vertices = normalize(1,-5,3) dir
       remap (0.5f [0x140bb413c]) + 4x4 double matrix at arg1+0x60 over
       0x1c-stride float verts at elem+0x10 (u16 ids via elem+0x28 /
       div elem+0x18, slots via ring ptr / div cap). Colour bytes from
       arg6 packed dwords, scaled by remap, branchless saturate
       0x1409d97d8, /255.0f. Two call sites only, both inside
       legacy_immediate_mode_fn_481820 (frag 48198b): site1 passes
       arg5=[inner+8]=481820's own arg5 + rcx=[rdi+0x8a8]; loop site2
       passes ring848[rem]+0xc8 as arg2 + arg6=normalize-word. Constants
       pefile-verified: [0x140bb5398]=-5.0f, [0x140bb4810]=3.0f,
       [0x140bb413c]=0.5f, [0x140bb434c]=1.0f, [0x140bb4c74]=255.0f.
       frag 481242/481809 = continuations, zero entry refs (fresh
       census this session). Sibling fn @0x1404824d0 window-read:
       own gate [rcx+0x90], fixed 58x (cmp $0x3a) loop, calls
       0x1401bec10 -- recorded as neighbour only, not bodied.
   No new pw_h_ struct field named beyond this comment block. */

/* s142 (2026-12-09) legacy fixed-58 spoke emitter + window-create hints.
   0x1404824d0 legacy_draw_fixed_58_slot_spokes(rcx=gate obj byte+0x90, rdx=base with
   float array @+0x98 stride 4 + vec3 array @+0x188 stride 0xc, r8=draw-context echo):
   fixed loop i<58 @0x1404826a8; hit -> 0x1402f1a10 int-vec3 build @rbp-0x70 + normalize,
   matrix assembly @rbp-0x60..+0x18 (0x18-stride planes of doubles: 10.0 @0x140bb5630,
   0.6435/0.645996 @0x140bb60c0, -0.9995/-1.0 @0x140bb4640, 0.5f scale @0x140bb413c),
   draw via 0x14017a260 + 0x1401bec10. Zero GL IAT in body.
   0x1401bd3f0 platform_window_create: rsi=monitor+0x2c (via 0x140094070); hints
   0x21002=[rsi+0xc], 0x21003=[rsi+0x10], 0x2100f=[rsi+0x14] via 0x140097470;
   fields [app+0x13c0/13c4/13c8] = {[rsi],[rsi+4],[rsi+0x14]}; swap-interval byte arg5. */

/* s143 (2026-12-09) legacy draw funnel bodies (s142-deferred heads completed).
   0x1401bec10 draw_transform_3pt_then_submit (pdata 1bec10-1bedf5, 485b, TRUE
   entry, 45 E8 callers, editor/debug surface only): double mat-vec
   (r8 4x4 doubles {0/8/0x10/0x20/0x28/0x30/0x40/0x48/0x50/0x60/0x68/0x70}
   x r9 triple {0/8/0x10}) -> stack A @rsp+0x48..0x58; arg6=*([rsp+0x130])
   triple x r8 -> stack B @rsp+0x30..0x40; arg7=[rsp+0x138] echoed to
   [rsp+0x20]; call 0x1401be220 @0x1401bedad. Zero GL in body.
   0x1401be220 draw_submit_3pt_with_colour (head-read only s143, NOT
   symbolized): vertex record on stack (cvtpd2ps r8/r9 triples ->
   rsp+0x40/0x70/0x78...; colour byte (*arg6) -> rsp+0x30);
   glUseProgram [0x140ce71d0] @0x1401be30c; loop i<[rcx+0x12d0] calling
   glEnableVertexAttribArray [0x140ce6da0] @0x1401be32c idx=[rcx+0x1258+i*16];
   glUniformMatrix4fv [0x140ce71b8] @0x1401be354/3cc (prog from
   [[rcx+0x13a8]+8] / [[rcx+0x13b0]+8]); colour /255.0f [0x140bb4c74]
   bytes -> glUniform4f [0x140ce7120] @0x1401be3b0; glBindBuffer
   [0x140cec338] (0x8892) @0x1401be3dd edx=[rcx+0xddc]. Tail NOT dumped.
   0x140097470 glfwWindowHint-class setter (PDATA-GAP fn, deliberately NOT
   symbolized): init guard [0x140ced670]==0 -> error 0x10001 via
   0x14008e2b0; dispatch cmp 0x21001 / table @0x1400976dc (0x20001..0x2000c)
   / cmp 0x22001 / table @0x14009770c (0x21002..0x21010) / cmp 0x23001 /
   table @0x140097748 (0x22002..0x2200c) / error "Invalid window hint
   0x%08X" @0x140ae1f08 ecx=0x10003. Int-class arms store edx verbatim to
   hint cells (0x21002->[0x140ced68c], 0x21003->[0x140ced690],
   0x2100f->[0x140ceda48]); bool-class arms (0x2100c->[0x140ced6b4],
   0x2100e->[0x140ced6bc]) normalize via test/setne. Sole callers:
   platform_window_create @0x1401bd4d9/e6/f3. Startup-only.
   0x1402f1a10 block (PDATA-GAP 0x1402f1a0a..0x1402f2320, deliberately NOT
   symbolized): THREE fns sharing bound cmp $0x39 (58 directions):
   (a) @0x1402f1a10 int-vec3 ctor (ret @0x1402f1c34, byte-table @0x1402f1ca0,
   dword-table @0x1402f1c38, 26 arms writing {-1,0,1} triples to rdx,
   default (0,1,0)); 12 E8 callers incl. 4824d0 @0x14048257a.
   (b) @0x1402f1ce0 float-vec3 builder (byte-table @0x1402f1f8c,
   dword-table @0x1402f1f24, arms with 0x3f3504f3=0.7071068,
   0x3f13cd3a=0.5773503 floats) -- head census only.
   (c) @0x1402f1fd0 int-permutation mapper (dword-table @0x1402f2234,
   arms write single dword 0..0x39) -- head census only. */


/* s144 (2026-12-09) 0x1401be220 body completion + direction-triple indexes.
   Body: scratch/objdump_1be220_s144.txt; census: scratch/scan_h144.txt (SHA-256 verified).
   pw_h_draw_record_obj (rcx=rdi of 0x1401be220, render-state/program owner):
     +0xddc buffer id (glBindBuffer __glewBindBuffer @0x140cec338, target 0x8892 GL_ARRAY_BUFFER);
     +0xe40 program handle (ecx for first glUseProgram @0x1401be30c);
     +0x1258 attrib location table (16B entries; glEnableVertexAttribArray index at +0x1258+2*i*8);
     +0x12d0 attrib count (compared against loop counter in BOTH loops);
     +0x13a0 attrib-descriptor ptr ([[obj+0x13a0]+8] = location for glVertexAttribPointer);
     +0x13a8 matrix-uniform-A ptr ([[obj+0x13a8]+8] = location; ptr = rdx+0x108);
     +0x13b0 matrix-uniform-B ptr ([[obj+0x13b0]+8] = location; ptr = stack+0x40);
     +0x13b8 colour-uniform ptr ([[obj+0x13b8]+8] = location; glUniform4f bytes/255.0f).
   Vertex record (stack, 0x60-ish stride fields at +0x30..+0x78): RGBA dword bytes at +0x30
   (from arg5/arg6 triple third word (rax) @0x1401be287); floats at +0x40/+0x54/+0x68/+0x70/+0x74/+0x78
   (difference of r8/r9 triples, cvtpd2ps); 1.0f at +0x7c. Draw = glDrawArrays(GL_POINTS=0,
   first=0, count=1) IAT [0x140a97680] @0x1401be416.
   s143 correction: 0x1401be220 E8 x238 binary-wide (not 1bec10-only); 1bec10 is 1 of 238 sites.
   Direction triple (pdata-gap 0x1402f1a0a..0x1402f2320, no .pdata entries; DO NOT symbolize):
   int-vec3 ctor @0x1402f1a10 (26 arms), float-vec3 builder @0x1402f1ce0 (E8 x3:
   @0x14048ecc1/@0x14048fb45/@0x140490955), index-mapper @0x1402f1fd0 (E8 x6:
   @0x1404832e2/@0x1404833a5/@0x14048794d/@0x14048bc45/@0x1404937c1/@0x140493858);
   all indexed by movslq (%rcx), cmp $0x39 (57). B/J name dispute (CONFLICTS.md:448-449)
   noted, no position taken. */

/* s145 (2026-12-09) CORRECTION to the s144 block above for 0x1401be220:
   glDrawArrays @0x1401be416 = glDrawArrays(GL_LINES=1, first=0, count=2)
   (ecx=1 via lea [rdx+1] @0x1401be40f after xor edx,edx @0x1401be40d;
   r8d=2 via lea [rdx+2] @0x1401be412; IAT [0x140a97680]). The s144
   "GL_POINTS=0, first=0, count=1" gloss in this file and in SYMBOLS-H
   is superseded -- see SYMBOLS-H s145 correction line. Vertex record:
   2 vertices are drawn (the r8-point record and the r9-r8 difference
   record built on the stack); mode 1 = GL_LINES pairs them as one
   segment, consistent with the 2-point record shape. glVertexAttribPointer
   @0x1401be407: index=[[obj+0x13a0]+8], size=3, type=0x1406 GL_FLOAT,
   stride=[rsp+0x20]=0xc, pointer-offset=[rsp+0x28]=rsi=0 (rsi zeroed
   @0x1401be312); r9d(=normalized arg4)=0 encoded. */

/* s146 (2026-12-09) GL query/readback family (scan_h146.py/.txt + scan_h146b.py/.txt;
   SHA-256 verified unchanged): binary-wide FF censuses of the query verbs.
   glGetTexImage IAT [0x140a97660]: FF15 x11 + FF25 x2 = 13 sites / 9 fns:
     0x140602cb0 x1 @0x140603007, 0x1406038a0 x1 @0x140603d98,
     0x1406e66e0 x3 @0x1406e6c80/76e7/8091, 0x1407c4720 x2 @0x1407c5680/5745,
     0x1407be050 FF25 @0x1407be105, 0x1407dd9d0 FF25 @0x1407dda89,
     0x1407fdf70 x1 @0x1408019eb, 0x140824490 x1 @0x140825cf1,
     0x140840b50 x2 @0x140843000/8459b6. Every site: level=0, format=0x1908
     GL_RGBA, type=0x1401 GL_UNSIGNED_BYTE, pixels on stack ([rsp+0x20]) or
     a 0x100000-byte buffer; unit 0 via 0x1401adc90(0)+glActiveTexture.
   glReadPixels: ZERO loader strings in .rdata (full .rdata byte search this
     session) -- no __glewReadPixels slot, no game readback via glReadPixels.
   glGetError IAT [0x140a97610]: FF15 x44 / 12 fns, texture/target ctors +
     6 dropdown-list UI fns (0x1408d80b0..0x1408d8600). Zero draw-funnel sites.
   glGetFloatv IAT [0x140a97640]: x1 @0x1401ad875 in texture_upload_to_gl,
     pname 0x84ff GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT (glcorearb.h:2863).
   glGetIntegerv IAT [0x140a97608]: x4 -- 0x821d GL_NUM_EXTENSIONS @0x1401ad829
     (aniso probe) + @0x14099c1f1 (GLEW loader), 0x821b GL_MAJOR_VERSION +
     0x821c GL_MINOR_VERSION @0x1401bd94b/95b in graphics_context_init (glcorearb.h:993-994).
   glGetString IAT [0x140a97620]: x5 -- 0x1f00 GL_VENDOR/0x1f01 GL_RENDERER/
     0x1f02 GL_VERSION @0x14027a85a/868/876 in fn 0x14027a810 (sole E8 caller
     @0x14089736a, app-inner init), 0x1f02 @0x14099bf0c (GLEW init), 0x1f03
     GL_EXTENSIONS @0x14099c261 (GLEW loader 0x14099c1b8).
   glReadBuffer IAT [0x140a97698]: x3 @0x1401ae62e/0x1401af30e/0x1401af785 --
     each xor ecx,ecx = GL_NONE (0x0) when [tgt+0x4c]==0, draw-buffer reset
     in mm_resource_target ctors; never a readback source select. */

/* s147 (2026-12-09) texture upload/parameter family + sync-flush negative
   (scan_h147.py/.txt; SHA-256 verified unchanged; fresh bodies
   objdump_{68c3d0,68c890,20f760,1af890}_s147.txt):
   Upload verbs (all setup-rate, zero frame-path sites):
     glTexImage2D IAT [0x140a97670] FF15 x13/5 fns; glTexSubImage2D IAT
       [0x140a97628] x1 sole (cooldown deferred slot1 0x14020f7d0);
       glCompressedTexImage2D GLEW [0x140ceb810] x1 sole (fmt3 arm);
       glGenTextures IAT x4; glDeleteTextures IAT x6/4 fns (1ad650 singleton
       decrement / 1add20 / 1ae680 x2 / 1aedd0 x2); glPixelStorei IAT x5
       (0x1401ad6d0 x3 pnames 0xcf5 values 4/4/4, 0x1401af3f0 x2);
       glTexParameterf IAT x9 (aniso/LOD float sets, load-rate);
       glGenerateMipmap GLEW [0x140ce9700]: x3 FF15 + x1 FF25 (tail-jmp
       helper 0x1401af890) -- 3 setup-rate + 1 tile-funnel 0x1406e24b0.
   Per-draw anomaly (the 8 TexParameteri sites outside setup fns):
     0x14068c3d0 (stride 0x18): unit0+unit1 binds then 2x TexParameteri
       each (0x2800/0x2801 = 0x2600 GL_NEAREST) before glDrawElements;
       0x14068c890 (stride 0x14): 2x TexParameteri against the ACTIVE
       texture (no prior bind) + unit0 bind + 2x TexParameteri.
       Both called from render_submit_pass (E8 x1 / x2). No state cache:
       identical (pnames, GL_NEAREST) re-set every invocation.
   Sync/flush negative (closes the stall hypothesis on this axis):
     glFlush/glFinish have NO GLEW global + NO loader string (full .rdata
     search x0) -- never loaded, never called. Fence family
     (glFenceSync [0x140ceadc8], glWaitSync [0x140ceae08], glDeleteSync
     [0x140ceadb8], glIsSync [0x140ceadf8], glGetSynciv [0x140ceade0],
     glClientWaitSync via shared 0x140ceada0, glMemoryBarrier
     [0x140cea9d8] + ByRegion [0x140ce8760], glGetBufferSubData
     [0x140cec440], glFlushMappedNamedBufferRange [0x140ce8dd8]):
     FF15/FF25 game x0 on every entry (loader stores only). */

/* s148 (2026-12-09) fixed-function state-setter family completion:
   IAT [0x140a97700]=glEnable, [0x140a97648]=glDisable, [0x140a976f0]=glDepthMask,
   [0x140a976b0]=glColorMask, [0x140a976b8]=glBlendFunc, [0x140a97630]=glDepthFunc,
   [0x140a976c0]=glStencilFunc, [0x140a97720]=glStencilMask, [0x140a97600]=glClearStencil,
   [0x140a97688]=glClearColor, [0x140a97730]=glClear, [0x140a976f8]=glCullFace,
   [0x140a97728]=glPolygonOffset, [0x140a97718]=glPolygonMode, [0x140a976c8]=glLineWidth,
   [0x140a97738]=glViewport, [0x140a976d8]=glScissor, [0x140a97618]=glDrawBuffer,
   [0x140a97698]=glReadBuffer. Census: scratch/scan_h148.txt (SHA-256 verified,
   pefile IAT names OK x19). Wrapper cluster (pdata-less leaves except bde00/be130/be190):
   bddb0 cullface {0:0x404,1:0x405} E8x63; bdde0 cull-enable {0xb44} E8x31;
   bde00 depth+mask {0xb71,1/0} pdata bde00-bde41 E8x48 (44 dispatcher + 4 editor);
   bde50 depthfunc {0x200..0x207,>7:0} E8x2; bdf00 stencil-enable {0xb90} E8x8;
   bdf20 stencilfunc {0x200..0x207,0xff,>7:0} E8x7; be020 stencilopsep
   (register-load [0x140ce6fd8]) E8x4; be0f0 depthclamp {0x864f} E8x4;
   be110 blend-enable {0xbe2} E8x18; be130 blendfunc-modes pdata be130-be15a E8x16;
   be160 polyoffsetfill {0x8037} E8x22; be180 polyoffset-tail E8x11;
   be190 clear-colour+depthmask pdata be190-be214 E8x14+E9x1;
   be9e0 blend-factor-enum E8x9 (be130x2/tilex3/simx2/menux2).
   All callers inside render_submit_pass logical fn except bde00's 4 editor
   sites + be9e0's 7 non-dispatcher sites. Zero last-value caches in any body. */

/* s149 (2026-12-09) program/uniform family completion:
   (scan_h149.py/.txt + scan_h149b.py/.txt; SHA-256 verified unchanged;
   windows objdump_{6de0b0,6784f9,6786d0}_s149.txt + @0x1407ddbd0/@0x140685af9 inline)
   glUseProgram GLEW [0x140ce71d0] FF15 x202+FF25 x4 = 206 / 125 logical fns;
     binds = mov ecx,[prog+0x50] (program handle field) -- ZERO immediate binds
     (the 2 raw-B9 candidates are glEnable(0xbe2) stamps in 0x1407ddbd0);
     unbinds = xor ecx,ecx (x119-120 by 32B classifier; +85 holder-load binds UNKNOWN);
     FF25 tails: 0x140678ea9 (unbind helper 0x140678e60, verified) + 3 others.
     Top: 0x1406aa040 x16, 0x1406e24b0 x14, 0x1406de000 x12 -- funnel/tile/subpass.
   glUniformMatrix4fv [0x140ce71b8] FF15 x247+FF25 x13 = 260 / 139 fns; loc =
     [[holder]+8] unconditional; 48B sentinel scan (cmp -1/test) x0/260.
     Window @0x1406de0b0: mov ecx,[rax+8]; lea edx,[r8+1] (count=1); xor r8d (transpose=0).
   glUniform1i [0x140ce7030] 168/72 (imm histogram 1/2/3/4/5 = 17/13/11/6/4,
     NONE-mem/reg x114); glUniform1f [0x140ce6ff8] 131/67; glUniform3f
     [0x140ce70b8] 92/40 (double->float cvtpd2ps per set, ocean/light setup fns);
     glUniform4f [0x140ce7120] 61/45 (colour/255); glUniform2f [0x140ce7060] 28/22
     (int/divss aspect pairs); glUniform3fv [0x140ce70e0] x3 (count=6, 0x140685a50
     cluster -- CORRECTS first-pass addr 0x140ce70d8 x0).
   NEGATIVES: all glProgramUniform* x0 (1i/1f/3f/Matrix4fv sampled + family);
     all vec forms x0 except 3fv (1fv/2fv/4fv/4iv/Matrix2fv/3fv/4dv);
     RIPLOAD (REX + non-REX 8B) x0 on every called uniform global.
   Every verb family now has a complete owner+arg statement (draw s143-145,
   query s146, texture s147, setters s148, program/uniform s149, FBO s126/s134,
   buffers s134). */

/* s150 (2026-12-09) buffer/attrib/VAO family completion:
   (scan_h150.py/.txt + loader-store decodes + fresh windows
   objdump_{1bc_vau,1b0250_attrib}_s150.txt)
   Called globals (GLEW pointer globals; loader store decoded first-party
   for every name -- map2 is the authority; map1 has 3 adjacent-slot errors):
     glBindBuffer [0x140cec338] FF15 x307+FF25 x73 = 380 / 100 logical fns
       (48B imm-stamp: 0x8892 x196 / 0x8893 x174 / 0x8a11 x10 / NONE x0);
       CORRECTS s01 "381" (loader store was counted; map1 addr 0x140cec328
       is the off-by-one ghost, true store @0x1409993ad).
     glBufferData [0x140cec350] x8 / 7 fns (realloc branches only);
       CORRECTS s01 "9" (loader store).
     glBufferSubData [0x140cec368] x9 / 8 fns (steady-state path);
       CORRECTS s01 "10" (loader store).
     glGenBuffers [0x140cec3d0] x5 / 4 fns; glDeleteBuffers [0x140cec398]
       x3 / 2 fns (geometry 0x1401afb40/0x1401afb80 + buffer cluster).
     glBindBufferRange [0x140ceb128] x2 (0x14067f9e0 / 0x14092b630);
       map2 true global (map1 shared 0x140ceb110 with glBindBufferBase).
     glMapBuffer [0x140cec4d8] REX-load x4 sole (0x1407fc5c0 stream path) +
       glUnmapBuffer [0x140cec4f0] FF15 x4 sole (same fn).
     glVertexAttribPointer [0x140ce7580] FF15 x206 / 91 fns;
       glEnableVertexAttribArray [0x140ce6da0] x93 / 74 fns;
       glDisableVertexAttribArray [0x140cec600] x114 / 64 fns.
       Enable/disable come in 2 shapes: (a) counter loops over
       [prog+0x468] capped [prog+0x4e0] (funnel/subpass/unbind-helper
       @0x1406de080: mov ecx,[rdi+rax*8+0x468]; call enable; inc; cmp
       [rdi+0x4e0]; jb) and (b) bespoke per-mesh loads. Counters written
       once in create_and_link @0x1401b0584/5b1 (GetAttribLocation walk
       @0x1401b05a2 register-load; +0x458 uniform counter walk @0x1401b0543
       GetUniformLocation register-load @0x1401b0561).
     glGenVertexArrays [0x140ceb1e0] x1 + glBindVertexArray [0x140ceb1c0] x1
       -- adjacent sites @0x1401bda0c/0x1401bda18 in graphics_context_init
       (ID to [app+0xda8], bind once); DeleteVertexArrays [0x140ceb1d0] x0.
     glDrawElementsInstanced [0x140ce7bb0] x2; glDrawArraysInstanced x0.
   NEGATIVES (FF15/FF25/REX + non-REX rip-load all x0):
     glCopyBufferSubData, glMapBufferRange, glGetBufferParameteriv,
     glGetBufferSubData, glBufferStorage, glNamedBufferStorage,
     glCreateBuffers, glIsBuffer, glVertexAttribBinding, glVertexAttribDivisor,
     glBindAttribLocation [0x140cec528 corrected addr], glGetActiveAttrib,
     glVertexAttribIPointer, glEnableVertexArrayAttrib(glDisableVertexArrayAttrib,
     glDrawArraysInstanced. No DSA, no mutable-storage, no per-instance
     divisors, no client-side attrib arrays (VertexAttrib* value setters:
     not censused here; no CC-site observed -- recorded as a bounded gap).
   glBindBuffer target note: the 196/174 split is balanced ARRAY/ELEMENT
   pairs per draw fn (bind-both/draw/unbind-both tail shape); the 0x8a11 x10
   class = uniform-block bind sites (instanced fns + buffer cluster). */

/* s151 (2026-12-09) constant-attrib setter sweep -- closes s150 finding 4:
   (scan_h151.py/.txt; SHA d854d698...86e0; 26,482 pdata ranges)
   36 core globals 0x140ce7210..0x140ce7578:
     1d/1dv/1f/1fv/1s/1sv, 2d/2dv/2f/2fv/2s/2sv, 3d/3dv/3f/3fv/3s/3sv,
     4Nbv/4Niv/4Nsv/4Nub/4Nubv/4Nuiv/4Nusv,
     4bv/4d/4dv/4f/4fv/4iv/4s/4sv/4ubv/4uiv/4usv.
   Every one: FF15 x0, FF25 x0, REX rip-load x0, non-REX rip-load x0,
   movabs-imm64 x0 (game AND all -- loader stores excluded by range
   check at 0x140985530..0x14099f955; loader addr verified first-party:
   lea str + store decode OK for all 36).
   Controls in the same pass: glVertexAttribPointer [0x140ce7580] FF15
   x206 / 91 logical fns (matches s150 exactly);
   IPointer/Getfv/L1d/I4i/1fARB all x0 (ARB form 1fARB closes via
   dedicated probe @0x140ceb8d0).
   Consequence: every vertex attrib is buffer-sourced through
   VertexAttribPointer; no constant/immediate attrib path exists in
   the binary. The s150 "bounded gap" sentence is discharged. */

/* s152 (2026-12-09) shader/program lifecycle family completion
   (scan_h152.py/.txt; SHA d854d698...86e0; 26,482 pdata ranges;
   controls glUseProgram x206 + glVertexAttribPointer x206/91 reproduce
   s149/s150/s151 exactly).
   Lifecycle verbs (all load-rate except the two instanced-block calls):
     glCreateShader [0x140cec598] RLOAD x1 @0x1401b10ee (compiler 0x1401b0740)
     glShaderSource [0x140ce6f88] FF15 x1 @0x1401b1114; glCompileShader
       [0x140cec558] FF15 x1 @0x1401b111c; glGetShaderiv [0x140ce6e88] x1
       @0x1401b1131 (0x8b81 COMPILE_STATUS)
     glCreateProgram [0x140cec580] FF15 x1 @0x1401b0487 (-> [prog+0x50])
     glAttachShader [0x140cec520] FF15 x3 @0x1401b04d7/e5/f1 ORDER:
       gated [rbx+0x44] (vertex, cmpb [rbx+0x40]) then [rbx+0x48]
       (geometry) then [rbx+0x4c] (fragment); ecx=[prog+0x50] all three
     glLinkProgram [0x140ce6f70] x1 @0x1401b04fa; glGetProgramiv
       [0x140ce6e38] x1 @0x1401b0515 (0x8b82 LINK_STATUS); failure leg:
       glGetProgramInfoLog [0x140ce6e18] @0x1401b0531 + glDeleteProgram
       [0x140cec5b8] @0x1401b053a
     glBindFragDataLocation [0x140ce7668] x1 @0x1401b04b9 loop over
       [prog+0x560]: edx=[rbx+edi*3*8+0x4e8], r8=[rbx+edi*3*8+0x4f0]
     glGetUniformLocation [0x140ce6ea0] RLOAD x1 @0x1401b0561 (uniform
       loop, names @+0x58+16*i count [prog+0x458]); glGetAttribLocation
       [0x140ce6e08] RLOAD x1 @0x1401b05a2 (attrib loop, names
       @0x460+16*i / locs @0x468+16*i count [prog+0x4e0])
     glDeleteShader [0x140cec5c0] x4: delete_gl_program @0x1401b071b
       (gated, gated by [this+0x40])/724/72d(unconditional) + compiler
       failure @0x1401b115b; glDeleteProgram [0x140cec5b8] x2:
       @0x1401b053a (link-fail) + @0x1401b070c (delete_gl_program,
       unconditional, [this+0x50])
     PER-DRAW (sole lifecycle-class per-draw calls):
       glGetUniformBlockIndex [0x140ceb190] RLOAD x2 @0x14067fba5
       (0x14067f9e0) + @0x14092b6eb (0x14092b630) -- resolved per draw,
       never at link (s75/s133 stand)
       glUniformBlockBinding [0x140ceb1b0] FF15 x2 @0x14067fbbe +
       @0x14092b704 (same two fns)
   OWNER NOTE: delete_gl_program 0x1401b0700 (pdata 1b0700-1b0740, ret
   @0x1401b073e) and shader_prepend_version_and_compile 0x1401b0740
   (pdata 1b0740-1b130f) are ADJACENT ranges; the s152 logical-fn chain
   (contiguous-end chaining) merges them into one 0x1401b0700..0x1401b130f
   span. Owners above cite the containing range; do not cite the merged
   span as one function (ret @0x1401b073e intervenes).
   NEGATIVES (FF15/FF25/RLOAD/NLOAD/IMM64 all x0 game AND all):
     glDetachShader, glGetActiveUniform, glGetActiveAttrib,
     glIsShader, glIsProgram, glValidateProgram,
     glShaderStorageBlockBinding (no SSBO path),
     plus full vec sweep: glUniform{1,2,3,4}{fv,iv} except 3fv x3
     (s149 stand), glUniformMatrix{2,3}fv, Matrix{2,3,4}dv,
     Matrix{2x3,2x4,3x2,3x4,4x2,4x3}fv (2x4 map2 0x140ce75b0 vs map1
     0x140ce75a8 alias both x0), and the full 51-name core
     glProgramUniform* family (s149 sampled 4 -> s152 all 51 x0).
   SYMBOLS-H:653 gloss correction: @0x1401b053a is glDeleteProgram
   ([0x140cec5b8]), NOT glBindFragDataLocation -- corrected s152. */

/* H s153: universal call-form closure over the full GLEW union + IAT.
   METHOD (scratch/scan_h153.py -> .txt; SHA-256 verified
   d854d698...86e0; 26,482 pdata ranges): single-pass byte census over
   .text keyed on the UNION of glew_map.txt + glew_map2.txt (2,608
   distinct globals) plus all 52 OPENGL32/GDI32 IAT slots from
   scratch/imports.txt = 2,660 candidate addresses. Forms per candidate:
   FF15 (call [rip]), FF25 (jmp [rip]), RLOAD (REX 8B/8D rip-load),
   NLOAD (non-REX 8B/8D rip-load, REX-alias positions excluded),
   STORE (REX/bare 89 rip-store), IMM64 (movabs reg,imm64 == candidate).
   Game = outside loader range 0x140985530..0x14099f955 (standing split).
   Pattern totals: FF15 9,327 hits -> 5,872 to candidates; FF25 306 ->
   190; RLOAD 44,235 pattern hits -> 15 to candidates; NLOAD 44,877
   pattern hits, 44,235 REX-alias excluded, 0 to candidates; IMM64
   1,728 pattern hits -> 0 to candidates; STORE REX 2,609 to candidates
   (ALL loader stores; game x0), bare 0.
   RESULT: 108 distinct candidates with game refs = 58 GLEW (50 FF-form
   + 8 load-only: GetAttribLocation 0x140ce6e08, GetUniformLocation
   0x140ce6ea0, StencilOpSeparate 0x140ce6fd8, GetStringi 0x140ce77b8,
   DebugMessageCallbackARB 0x140ce8af0, GetUniformBlockIndex
   0x140ceb190, MapBuffer 0x140cec4d8, CreateShader 0x140cec598 -- the
   s137 set reproduced exactly) + 50 IAT (40 OPENGL32 gl* slots
   0x140a97600..0x140a97738 + 10 GDI32 slots; the 2 wglGet* IAT slots
   are loader-FF only). BindFramebuffer 0x140ce95d8 = FF 40+4 + RLOAD
   x3 = 47 (sole FF+load hybrid, s137 stands). Controls reproduce
   s149-s152 exactly (UseProgram 202+4, VertexAttribPointer 206,
   BindBuffer 307+73, UniformMatrix4fv 247+13, ActiveTexture FF15
   x138). Loader lea/store adjudication: all 52 called GLEW addresses
   decode match=True (map2 store insn + lea string, first-party).
   s146 CORRECTION: glGetIntegerv game x3 (not x4) and glGetString
   game x3 (not x5) -- the extra sites @0x14099c1f1 / @0x14099bf0c /
   @0x14099c261 are GLEW-loader-range FF15s (bytes verified:
   ff1511b40f00 -> 0x140a97608; ff150eb70f00, ff15b9b30f00 ->
   0x140a97620), inside fns 0x14099bf00 glew_init_dispatch /
   0x14099c1b8; s146's init/loader-rate gloss stands, only the
   game/binary-wide total is split.
   NEVER-NAMED FAMILIES (family extracts over union names; game_total
   in ALL five forms): sampler-objects 18 names x0; query-objects 52
   x0 (incl. map1 glBeginQuery ghost slot @0x140cec328); conditional-
   render 6 x0; transform-feedback 36 x0; compute-dispatch 3 x0;
   hint/IsEnabled/GetBooleanv-named 12 x0 (core glHint/glIsEnabled/
   glGetBooleanv have NO GLEW rows in either map at all -- only
   EXT/indexed variants exist as names, all x0); misc client-state/
   push-pop 9 x0; drawrange/multidraw 28 x0; copyimage/texbuffer 10 x0
   (glCopyImageSubData DOES have GLEW rows, unlike CopyTex* -- x0 game
   either way); vertex-array DSA 12 x0; indirect-draw 16 x0.
   STORE NEGATIVE: no game code ever writes a GLEW fn-pointer global
   (loader is sole writer); every called GL address is called only in
   FF15/FF25/REX-load forms. The s137 sentence "58 of 2,608 union; no
   fourth form" is now proven, not sampled -- cite scan_h153.txt. */

/* H s154: present/swap-control refinement (see PROGRESS-H s154).
   SOURCE: scratch/scan_h154.txt + objdump_*_s154.txt this session.
   SHA-256 verified d854d698...86e0; 26,482 pdata ranges.

   GLFW win32 window fields (refines pw_h_glfw_window_fields):
     +0x40   qword context-current flag:
               !=0 = real context current -> swap fn goes straight to
               SwapBuffers tail; interval setter goes straight to the
               [0x140cef4b0]-gated tail-jmp. ==0 = dummy-ctx path with
               the 0x140091ef0(6,2)/(6,0) version probes + [cef400]
               retry/clamp logic (@0x140090746/@0x1400907e4).
     +0x248  swap_buffers fn ptr (0x140090740, stored @0x14009138c)
     +0x250  set_swap_interval fn ptr (0x1400907d0, stored @0x14009139a)
     +0x270  HDC (SwapBuffers arg; GetDC IAT [0x140a979c8] @0x140090fd3)
     +0x278  HGLRC (created @0x14009127a/@0x140091328)
     +0x280  int32 swap_interval (SOLE writer: setter @0x1400907e9;
               SOLE reader: swap retry loop @0x14009078d; anchored
               census GLFW-region disp0x280==2; init fn x0)

   GLFW-private WGL proc globals (.data, resolved in fn 0x140090910
   pdata 90910-90abf + continuation stores through 0x140091403):
     [0x140cef400] getSwapInterval-class: FF15 x3 (@0x14009077c swapfn,
       @0x140090820 setter, @0x140094830 getter fn 0x140094810);
       arg=&dword; ret<0 absent; dword!=0 present. Exact proc name
       NOT individually isolated this session (hedged name).
     [0x140cef408] retry proc: FF15 x1 sole @0x1400907a1 (loop
       abs([win+0x280]) times in dummy path). NOT an IAT slot --
       corrects s100 "via IAT" gloss.
     [0x140cef488] wglSwapIntervalEXT: FF25 x1 sole @0x140090847
       (tail-jmp, gated [0x140cef4b0]!=0); resolved lea
       "wglSwapIntervalEXT" @0x140ae10e0 @0x140090b78 -> store
       @0x140090b93. LIVE setter (vs dead __glew [0x140ceb7e0]).
     [0x140cef4b0] uint32 WGL_EXT_swap_control presence: cmp dword
       @0x140090836 (sole reader) / store @0x140090e78 (sole writer,
       from 0x14008cc60 query @0x140090e51). File dword is bleed.
     [0x140cef410]/[0x140cef418]: FF15 in getter fallbacks
       @0x140094864/@0x140094898/@0x1400948e9 (GetDC/apply class;
       names hedged, not censused as candidates this session).
   DEAD GLEW pair: [0x140ceb7c0] wglGetSwapIntervalEXT /
   [0x140ceb7e0] wglSwapIntervalEXT -- all forms x0 (loader only);
   do not cite as the vsync mechanism.

   SetDeviceGammaRamp IAT [0x140a97038]: FF15 x2 (CORRECTS s134 x1):
     @0x140093586 fn glfw_win32_gamma_readback 0x1400934e0 (probe:
       zero ramp + GetDeviceCaps 4/6 ratios, 25.4f @0x140bb4b6c);
     @0x140094308 fn glfw_win32_gamma_apply 0x140094170 (256-entry
       ramp copies @0x1400941e0-2f2 + apply [0x140a97030] @0x140094319).
   Third +0x248 site @0x14008cbca (fn 0x14008c880, context-creation
   tail after glClear-color query @0x14008cbb3 + ecx=0x4000 call
   @0x14008cbc5): creation-time swap, NOT a frame present (s03 stands,
   now with arg-setup quoted).
*/
