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

/* H s155: timing / sync / message-queue surface (see PROGRESS-H s155).
   SOURCE: scratch/scan_h155.out.txt + objdump_{174d60,8e08d0,92060_poll,
   90910_resolve,7b1fc0}_s155.txt this session.
   SHA-256 verified d854d698...86e0; 26,482 pdata ranges.

   Timer wrappers (game, QPC-based, TLS-guarded freq):
     time_ns_qpc @0x140174d60 (pdata 174d60-174e38): guard dword
       0x140d06950, freq qword 0x140d1ee40; QPF IAT [0x140a972d8]
       @0x140174d9a (once); QPC IAT [0x140a97078] @0x140174dbd;
       signed cvtsi2sdq/divsd/mulsd 1e9 [0x140bb4b70] @0x140174df8,
       clamp comisd vs 9.223372036854776e18 [0x140bb4ca0]
       @0x140174e0e-1c (negative-wrap branch @0x140174e14-28),
       cvttsd2si. E8 x549/263 owners (frame-path: frame loop x3,
       sim-core x6, scene-load x26).
     time_ms_since_start @0x140174e40 (pdata 174e40-174ec6): guard
       0x140d1ee38, base qword 0x140cff628; steady = time_ns_qpc x1
       + mul 0x431bde82d7b634db shr 0x12 minus base @0x140174ea6-b8.
       E8 x169/94 owners (frame loop x6 @0x1408e0987/b45/b4c/e21/e28/e54
       -- head snapshot ebx reused across all mode arms).
     Frame-loop pacing: deadline [inner+0x9a54] advanced by 0x10
       (16 ms units in ms-clock) per busy-wait iteration; waits are
       vcall+0x28 loops @0x1408e0a60/0x8e0ad0/0x8e0d40/0x8e0db0/0x8e0f10
       -- NO Sleep anywhere in 0x1408e08d0 (grep-verified).

   Sleep surface (IAT [0x140a971b8]): FF15 x11 + FF25 x3 = 14 sites,
     11 owners, RLOAD/NLOAD x0. Args: 1 x5 (network tick tail
     0x14018c650, http 0x1401903d4 via 10, scene-load 0x140741cf0,
     save-sched 0x140777700 x2, 0x140643060, 0x1402e723f), 10 x3
     (http poll 0x1401903d4, auth poll 0x14023d320, sim slot7
     0x1407b1fc0 gated), 100 x1 (steam sign-in poll 0x14027be90),
     60000 x1 (0x1401cc8b0 auth/token wait@lea), lea-1 x2
     (0x14077848b, 0x14018ca87-class reg), reg x1 (0x14084c850),
     GAP tail-jmps x2 (0x14017ca80 mirror-thunk, 0x14017ce10 slot1
     default -- E8 x0, vtable-only).
     Sim slot7 Sleep(10) @0x1407b207e: fires when bl==0 where bl =
       byte [obj+0xeb1] read @0x1407b205b BEFORE sim-core call
       (obj = [this+0x5c0]); [this+0x5c0]==0 also falls to Sleep path
       @0x1407b2048 je. So Sleep(10) is the sim-idle throttle, not
       frame pacing.

   Message pump (100% GLFW region 0x14008c460..0x140097008):
     PeekMessageW [0x140a979a0] FF15 x5 / DispatchMessageW
     [0x140a978e8] x2 / TranslateMessage [0x140a979a8] x2 /
     GetMessageTime [0x140a97a98] x1 -- zero game sites.
     Poll fn 0x140092060: Peek(hwnd=0? via [0x140cee5a8] helper-window
     HDC chain @0x140092253, msgFilterMin/Max=0, wRemoveMsg=1
     [rsp+0x20]=1 @0x1400922c5) @0x1400922cd, Translate @0x1400922e4,
     Dispatch @0x1400922ee, Peek again @0x14009230d, loop while
     ret!=0 (drain-to-empty). QPF cache @0x14009231b.

   Wait/sync thread verbs (all off frame path):
     WaitForSingleObject [0x140a97170] FF15 x8: thread-task waits
       0x1401cca73 x3 + 0x1401ccb20-logical x2 + CRT 0x1409c7444/0x1409cba78.
     WaitForSingleObjectEx [0x140a975d8] x2 + SleepConditionVariable*
       [0x140a97568/0x140a97570] x2 ea. -- all in CRT lock/thread
       helpers 0x14095exxx-0x14096xxxx. Zero render sites.

   GLFW-private DWM proc table (fn 0x140091740-class resolver chain,
   dwmapi.dll module [0x140cef3f8] loaded @0x14009162d):
     [0x140cef400] DwmIsCompositionEnabled -- FF15 x3 (swapfn
       @0x14009077c, setter @0x140090820, getter @0x140094830);
       store @0x140091662, lea @0x140ae1768 @0x140091644.
       SUPERSEDES s154 hedged getSwapInterval gloss.
     [0x140cef408] DwmFlush -- FF15 x1 sole @0x1400907a1 (swapfn
       dummy-path retry loop, abs([win+0x280]) iterations);
       store @0x14009167d, lea @0x140ae1780 @0x14009165b.
     [0x140cef410] DwmEnableBlurBehindWindow -- FF15 x2 @0x140094898/
       @0x1400948e9 (getter fallbacks); store @0x140091698,
       lea @0x140ae1790.
     [0x140cef418] DwmGetColorizationColor -- FF15 x1 @0x140094864;
       store @0x1400916a5, lea @0x140ae17b0.
     Resolver chain also loads shcore.dll [0x140cef420] ->
       SetProcessDpiAwareness [0x140cef428] / GetDpiForMonitor
       [0x140cef430], ntdll.dll [0x140cef438] -> RtlVerifyVersionInfo
       [0x140cef440]; xinput [0x140cef3b0]/[0x140cef3b8] via
       [0x140cef3a8] -- all window-init rate, no per-frame calls
       censused this session beyond the 7 FF sites above.
     Consequence: dummy-context swap retry = DwmFlush waits while
     real-context play (win+0x40!=0) never reaches them (s154 bare
     tail @0x1400907bd stands).
*/

/* s156 shader-asset audit + REJECTED remap notes.
   Disk census (game/rom/graphics/shaders/, 185 files / 95 bases):
   - Binary names (84 distinct "graphics/shaders/<n>" literals, 84 hits, s156 fresh):
     every one has BOTH .glslv and .glslf on disk (no missing stage files).
   - Disk-only bases (no binary literal): cloud, editor_voxel, minimap,
     opaque_flat, planet_occluder, tile_mapping_edge_pass (+ 5 .glslh headers:
     depth_utils 112 users, lighting_common 12, ocean_common 5,
     environment_lighting 3, shadow_common 2; all #include targets exist).
     "minimap" binary hit is RTTI .?AUc_ui_element_minimap_notification_panel@@;
     "cloud" hits are meshes/cloud_*.mesh -- neither is a shader-program name.
   - .glslg: binary suffix string exists x1 (in create_and_link) but ZERO
     .glslg files on disk; geometry stage compile is gated on [obj+0x40]
     (s152) -- shipped programs are .glslv/.glslf (+ .glslh) only.
   - No shader file contains a "#version" directive (only fxaa.glslf comments
     mentioning #version 120/130 inside #if FXAA_GLSL_* blocks); the engine
     prepends "#version 330\n\n" (14B) in shader_prepend_version_and_compile
     @0x1401b0740. All 180 .glslv/.glslf files contain "void main"; none empty.
   - Largest: fxaa.glslf 39596B, ocean.glslf 19228B. fxaa's #version mentions
     are comments (lines 454/474), inactive under the 330 prepend.
   REJECTED remap (s156): 9 of 11 rejected H rows are strict-pdata begins that
   the validator chains into a logical function (contiguous end==begin); the
   validator's notion of "function entry" = logical-chain head. 2 rows are
   true interiors with no pdata begin at the address.
   Canonical hosts: 0x1406ddaa6/0x1406dd2de -> 0x1406d4de0;
   0x1400907b1 -> 0x140090740; 0x14071b4c6 -> 0x14071af80;
   0x1406deaf3 -> 0x1406deae0; 0x14067fbcf -> 0x14067f9e0;
   0x14099c1b8 -> 0x14099bf00 (all chain frags, now labels);
   0x14084ba69 -> 0x14084b0d0; 0x1407b03d1 -> 0x1407b01a0 (true interiors, now labels).
*/

/* s157 glDrawElements full-arg census notes.
   scan_h157.txt (fresh this session): glDrawElements IAT [0x140a97658]
   FF15 x82 + FF25 x2 = 84 sites / 82 owners (0x140680c00 + 0x1406e66e0 x2 ea).
   (Corrects the s134 SYMBOLS line's implication that 82 is the total --
   82 FF15 + 2 tail-jmps; the line's type claim now verified at all 84.)
   Args: type imm 0x1403 GL_UNSIGNED_SHORT everywhere (84/84, windows
   @0x140685bb9 + @0x14068619b for the tails). mode imm 0x4 GL_TRIANGLES
   x41 vs struct-mem [r9+4] x43 (material mode field; objdump-verified
   lea form @0x1401bbbc1). count = [geo+0x5c] / [[buf+0x10]+0x38] mem
   (~41) or reg count-arg with [geo+0x5c] fallback (x41, test/cmov
   @0x140680e93-97). indices r9 = 0 / reg offset; x43 UNKNOWN-class is
   trace-window artifact (set >96B back), NOT a proven nonzero index.
   Instanced: DrawElementsInstanced [0x140ce7bb0] FF15 x2 only
   (@0x14067fc31 fish chunk loop min(1000,remaining), edi+=0x3e8;
   @0x14092b771). DrawElementsIndirect [0x140ce9560] x0 all forms.
   No patch-sizing change: mode/mem counts do not alter the standing
   dirty-ring / VAO / state-cache proposals; recorded so the draw
   census is finally arg-complete, not mode/count-sampled.
*/

/* s158 glDrawArrays full-arg census notes.
   scan_h158.txt (fresh this session): glDrawArrays IAT [0x140a97680]
   FF15 x7 sole (FF25/RLOAD x0), owners 7 logical fns (all x1).
   Args (Win64 ecx,edx,r8d = mode,first,count; gl.h): first==0 at all 7
   (xor edx,edx + lea). mode imm GL_LINES=1 x2 (0x1401be416 count 2;
   0x1402e69b8 count [ring+0x10]), GL_TRIANGLE_FAN=6 x3 (quad trio,
   count 4), GL_TRIANGLES=4 x2 (0x1402e6a40/6c30, count [ring+0x10]).
   0x1402e6xxx trio: census-identical upload skeleton (early-out
   [ring+0x10]==0, BindBuffer, BufferSubData @0x140cec368 x1 ea,
   setup 0x1401bb320/0x1401bb820, const-matrix uniforms, 2-3 attribs)
   differing only in setup helper / texture bind / mode; sole E8
   caller each = simulation_render_submit_core kind-switch
   @0x1407b0f22-31 ([elem+0] selector). Quad trio 0x1401d18a0/b60/cf0:
   program-state owned by caller (setup 0x1401bb500-family), 1/2/2
   attribs stride 0x14 off 0/0xc, E8 x15/x12/x1, generic UI callers.
   DrawArraysInstanced/MultiDrawArrays/Indirect/EXT: x0 all forms.
   No patch-sizing change; recorded so the non-indexed draw surface
   is arg-complete alongside s157 glDrawElements.
*/

/* s159: glVertexAttribPointer full-arg shape (worker-H, scan_h159).
   206 FF15 sites / 91 logical owners (s150 count reproduces exactly).
   index: [[holder]+8] mem-load x206 (link-time loc table [prog+0x468], count [prog+0x4e0]).
   size: float lea([zeroed-base]+2/3/4) x172; ubyte imm4 x30 + lea([zeroed]+4) x4.
   type: 0x1406 GL_FLOAT x172 paired normalized=0 (xor r9d); 0x1401 GL_UNSIGNED_BYTE x34 paired normalized=1.
   stride [rsp+0x20] imm: 0x1c x70, 0x14 x43, 0x18 x30, 0x34 x18, 0x24 x11, 0x10 x10, 0x20 x9, 0x2c x7, 0x28 x6, 0xc x2.
   pointer [rsp+0x28]: imm offset x197 (0/0xc/0x10 dominant) + reg x9 (xor-zeroed bases; 1be407 rsi=0 loop counter).
   Enable x93/74 owners, Disable x114/64 owners: counter loops over the same table (funnel @0x1406de200, unbind @0x140678e80 verified).
   IPointer/Divisor: FF x0 (s150 negatives re-verified raw-.text).
*/

/* s160: glBindBuffer + glUniformMatrix4fv full-arg shapes (worker-H, scan_h160*).
   BindBuffer [0x140cec338]: 380 sites (307 FF15 + 73 FF25), target imm-stamp
   at ALL (0x8892 GL_ARRAY_BUFFER x196, 0x8893 GL_ELEMENT_ARRAY_BUFFER x174,
   0x8a11 GL_UNIFORM_BUFFER x10), buffer xor-zero x190 (117 FF15 + all 73
   FF25 tails) / mem-load x190 FF15 ([geo+0x60] / [geo+0x64] / [holder+0x2c]).
   Matrix4fv [0x140ce71b8]: 260 sites (247 FF15 + 13 FF25), loc mem-load
   [[holder]+8] at ALL, count lea[r8+1] x244 / tile r12d=1 x8 (objdump
   @0x1406e2fbd mov $1,%r12d) / stack-mem x7+esi x1 (depth-anim twin
   @0x14067970c), transpose xor-zero x260, ptr reg/lea/mem (no NULL proof).
   No other buffer target / transpose=1 / count>1-ever-proven site exists.
*/

/* s161: glActiveTexture + glBindTexture full-arg shapes (worker-H, scan_h161*).
   ActiveTexture GLEW [0x140ceb7a0]: 138 FF15 sites / 77 logical owners, ecx =
   texture_unit_to_gl_enum(0x1401adc90) return x129 (dist 7..10B) + imm 0x84c0
   x4 (target-gen fns) + saved-enum reg x3 (ebp/ebx/r14d restore-selects) +
   mem [rbp-0x38] x2 (tile-readback frame slot). No FF25/load form needed.
   BindTexture IAT [0x140a97710]: 144 sites (128 FF15 + 16 FF25) / 79 owners,
   ecx imm 0xde1 GL_TEXTURE_2D at ALL; edx xor-zero unbind x11 (3 FF15 + 8
   FF25 tails) vs mem-load x133 ([+0x28] x46 / [+0x48] x32 / [+rdi*4] x19 /
   [+0x50] x18 / [+0x60] x12 / [+0] x6).
   Pairing: 140/144 BT preceded by AT in-owner (108 <=16B); 4 unpaired BT are
   the deferred texture-update owners 0x14020f760/0x14020f7d0 (bind+unbind,
   inherited unit). texture_unit_to_gl_enum args: imm 0..5 x124/129 +
   forwarded edx/esi x3 + lea-computed x2. No UNKNOWN arg at any site.
*/

/* s162: scalar-uniform + glUseProgram full-arg shapes (worker-H, scan_h162).
   Uniform{1i,1f,2f,3f,4f,3fv} + UseProgram: loc mem-load [[holder]+8] at ALL
   483 sites (168+131+92+61+28+3); UseProgram ecx = xor-zero unbind x113 vs
   [reg+0x50] mem-bind x93 (1x [rcx+0xe40]). Win64 fp args: 1f value=xmm1;
   2f=(xmm1,xmm2); 3f=(xmm1..3); 4f=(xmm1..4 + [rsp+0x20] shadow for the 4th
   fp component -- colour /255.0f shape verified @0x140680c73-cd4).
   Uniform1i value: xor0 x52 / imm1-5 x54 / imm-1 x2 (@0x1406906c4-class,
   objdump-verified) / movzx-stack-byte bucket x~50 / setne x3 / reg-fwd x5.
   Uniform1f value: stack-mem x87, obj-mem x13, xmm-fwd x24, rip-const x7
   (3.90625e-06/100.0/5e-4/0.5 consts pefile-decoded). Uniform3f set classes:
   obj-mem x63, double->float x24, stack x4. ProgramUniform{1i,1f,3f,M4fv} x0.
*/

/* s163: glDrawElements indices-arg + glUniform4f 4th-component trace closure
   (worker-H, scan_h163). DrawElements [0x140a97658]: mode ecx==4 at ALL 84
   sites (imm4 x40 / lea[r9+4]-over-zero x43 / chained-lea mul x1 @0x14092b342);
   indices r9 = NULL (xor r9d,r9d) x44 / 2*entry-arg-chunk-base x40 (add r9,r9,
   r9 from [rsp+0x60]). Uniform4f [0x140ce7120]: 4th component via [rsp+0x20]
   shadow store at ALL 61 sites (xmm0-routed x55 / xmm4-direct x3 / xmm6-mirror
   x3); xmm4-reg loads = 255.0f divisor staged from [0x140bb4c74].
*/

/* s164: Enable/DisableVertexAttribArray + instanced-draw arg shapes
   (worker-H, scan_h164). Enable [0x140ce6da0] FF15 x93/74 owners, Disable
   [0x140cec600] FF15 x114/64 owners: ecx mem-load at ALL 207 sites --
   mov ecx,[base+rax*8+0x468] x205 (link-table loc @+0x468+16*i, count
   [prog+0x4e0]; bases rdi/rsi/r14/rbx/r12/r13/r15) + legacy
   [rdi+rax*8+0x1258] x2 (@0x1401be32c Enable / @0x1401be43d Disable in
   draw_submit_3pt_with_colour 0x1401be220, count [obj+0x12d0]). ALL 207
   are counter-loop bodies (jb back-edge, inc+cmp+jb over [base+count]);
   ZERO straight-line/imm/regfwd/UNKNOWN. DrawElementsInstanced
   [0x140ce7bb0] x2: mode imm4, type imm0x1403, count entry-arg r15d
   ([geo+0x5c] fallback when 0), indices 2*entry-arg, instances
   min(1000,remaining) chunk ebx. BindBufferRange [0x140ceb128] x2:
   (0x8a11, 0, [buf+0x2c], base+stride*cursor, size=stride*chunk).
   UniformBlockBinding [0x140ceb1b0] x2: ([holder+0x50], GetUniformBlockIndex
   return, 0). GetUniformBlockIndex [0x140ceb190] REX-load x2: name literal
   "instance_data" @0x140af96b8, program [holder+0x50], per-invocation.
*/

/* s165: camera_angle_block owner + edx stamp closures (worker-H).
   camera_angle_block_init 0x14071f9f0 (pdata 71f9f0-71fd4c; E8 x1 sole
   @0x1407cd1f6): sole caller is inside c_game_state_vehicle_editor::slot_1
   builder 0x1407cca80 ("slot_1_build_ui_objects", B CONFLICTS name), r14 =
   that fn's rcx-this (mov %rcx,%r14 @0x1407ccac1); dst = [editor+0xfe8].
   The +0xfe8 block is an embedded angle block (0x1f4 bytes written), NOT the
   sim camera controller: [dst+0x19c]=0 qword @0x14071fc5d is
   [editor+0x11e4] — a different field from [ctrl+0x19c] (sim+0xce8+0x19c), so
   the controller +0x19c birth-writer residual (s110/s111: proven unwritten
   by ctor, heap residue) is now closed negatively: the only
   [.+0x19c]=0-qword writer in the binary targets the editor object, not the
   controller. The c_editor_widget_move ctor is the NEIGHBOR fn 0x1407cc910
   (pdata 7cc910-7cca7e), NOT the big fn @0x1407cca80: it stamps vt
   0x140b86750 (.?AUc_editor_widget_move@@, COL 0x140bf4aa0) @0x1407cc931,
   subobject at +0x20 = mm_material (0x140b86410) then
   c_material_selection_widget (0x140b8ec68) stamps. s107/s109's
   SYMBOLS-H:559/:564 attribution of the stamp to 0x1407cca80 is corrected:
   0x1407cca80 does NOT stamp 0x140b86750; it stamps mm_dev_ui_* subobjects
   (0x140b8a0e8/0x140b69120-leas @0x1407ceb22/bc6 class) and is the
   vehicle-editor slot1 UI builder (CONFLICTS B form adopted here as the
   accurate role; H's prior c_editor_widget_move_ctor-at-7cca80 is superseded).
   The 0x1407cc910 ctor's 5 E8 callers construct widget-move subobjects at
   editor+0x1828/+0x1a10/+0x1bf8/+0x1de0 (predecessor fn @0x1407cc700-window
   @0x1407cc727-74e) + [r14+0xb8c28] @0x140815ba4 (sim-family editor owner).
   edx stamp: mm_resource_program_get_or_create 0x1401b2db0's last
   unclassified caller @0x1406d1fbb in render_state_init_and_mark_dirty
   0x1406d16c0 is mov $5,%edx @0x1406d1fb3 (imm5, fresh window
   scratch/objdump_edx_downsample_s165.txt) — domain {0,1,5} complete. */

/* s166: WGL context creation (GLFW-static, startup-only) + occlusion negative.
   PFD (dummy ctx, stack [rsp+0x20] in 0x140090910): +0x00 nSize=0x28,
   +0x04 flags=0x25 (PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_GENERIC_FORMAT-class
   bits recorded as encoded 0x25), +0x08 iPixelType(word)=0x1800, rest zeroed.
   Context-attrib array ([rsp+0x50] in 0x140090f90): int32 pairs terminated by 0:
   0x2091 MAJOR / 0x2092 MINOR / 0x2094 FLAGS / 0x9126 PROFILE_MASK (glext.h:1391)
   / 0x31b3=1 (no-error leg, encoded) / 0x2097,0x2098 (reset/debug legs, encoded;
   values 0x8252 LOSE_CONTEXT / 0x8256 STRATEGY / 0x8261 NO_RESET per glext.h:2561-63).
   Pixel-format template (.rdata 0x140bb5c60, 10 pairs copied to [rbp-0x80] in
   0x14008ff30): attribs 0x2010,0x2013,0x2015..0x2024 ladder (values at runtime
   from cfg/win fields; template pairs recorded as encoded in PROGRESS-H s166).
   GLFW hint globals: ced688=RED_BITS(21001)/ced68c(21002)/ced690(21003)/
   ced694/698/69c/6a0/6a4/6a8/6ac/6b0 + bools ced6b4/6b8/6bc + ceda48(2100c)/
   ceda10(22001)/ceda14(2200d)/ceda18(22002)/ceda1c(22003)/ceda20(22006,bool)/
   ceda24(22008,bool)/ceda28(2200c,bool)/ceda2c(2200a)/ceda30(22005)/ceda34(2200b)/
   ced704(2200e,bool)/ced708(23001,bool)/ceda40(23003,bool). Defaults set by
   0x14008e607: ced688=8, ced68c=8, ced690[0..3]={8,8,0x18,8} from 0x140bb5970,
   ced6c0=ced6f0=ced6fc=ced700=ced708=1. Game writes only via 0x1401bd3f0:
   [ced688]=[cfg+8] direct + hints (0x21002,[cfg+0xc]), (0x21003,[cfg+0x10]),
   (0x2100f,[cfg+0x14]). Occlusion query globals (46): never called (s166 census). */

/* s167: remaining fixed-function setter arg-censuses (worker-H).
   glDepthMask [0x140a976f0] x97: ecx = mov cl,1 x52 / xor x44 /
   movzx r12b x1 (tile @0x1406e3311). glLineWidth [0x140a976c8] x43:
   xmm0 = movaps-from-xmm6 x22 / movss [0x140bb434c]=1.0f x15 /
   movaps-forward x6; all inside s140 immediate-mode bodies.
   glViewport [0x140a97738] x44: (0,0,mem,mem) x41 (w/h from [app+0x8f0]/
   [app+0x8f4] or [tgt+0x2c]/[tgt+0x30]) / (0,0,0x400,0x400) x2 readback /
   halved-dims arith x1 @0x14066e391.
   glCullFace [0x140a976f8] x20: ecx imm 0x405 x12 / 0x404 x8 at ALL sites
   (s148 struct-derived gloss retracted; funnel sites are imm pairs).
   glPolygonOffset [0x140a97728] x11: xmm0/xmm1 =
   (mem,reg) x5 / (mem,mem) x3 incl. funnel [rax]/[rax+4] struct pair /
   (reg,reg) x2 / (0,0) x1; point const [0x140bb50b0]=-1.0f.
   glColorMask [0x140a976b0] x13: (movzx-byte, movzx-byte, movzx-byte, 1)
   x11 + r12b-byte x2 (tile @0x1406e3307/@0x1406e3bda) -- first three
   components byte-derived, NOT (1,1,1,1) (s148 gloss corrected). */

/* s168: remaining IAT-verb arg-censuses (worker-H, scan_h168.txt).
   All 42 OPENGL32 IAT slots now have latest-line census statements
   (15 newly FULL-ARG this session + 11 first H lines + 5 already FULL).
   Blend dispatch 0x1401be9e0 (10-arm table, modes 0..9 ->
   1,0x300,0x306,0x301,0x307,0x302,0x304,0x303,0x305,0x303; >9->0):
   every BlendFunc pair is two table outputs. DepthFunc wrapper
   0x1401bde50 / StencilFunc wrapper 0x1401bdf20: 8-arm imm tables
   0x200..0x207 + >7->0 (zero is not a GL enum -- wrapper artifact).
   Enable/Disable bool-select wrappers 0x1401bdde0/41/50/60/70-cluster:
   mov $cap,%ecx; test dl; jmp/call Enable else Disable.
   TexParameteri per-draw owners 0x14068c3d0/0x14068c890 re-issue
   (0x2800/0x2801, 0x2600) NEAREST pair per draw (filter reset).
   Blit stack filter imm 0x2600 at all 4 sites. PixelStorei alignment
   4 at all 5 sites (one site lea-encoded [rcx+2], rcx=2 arm).
   Known traced-limits (recorded, not claimed): TexParameterf int
   args ecx/edx uncensused; TexSubImage2D/GetTexImage stack ptr args
   untraced; LoadMatrixf rcx x27 loop-carried residue. */

/* s169: last IAT arg-level residues closed (worker-H, scan_h169).
   glTexParameterf [0x140a97678] x9: ecx imm 0xde1 x9; edx imm
   0x2800/2801/2802/2803 x2 ea + 0x84fe x1; xmm2 float consts from
   .rdata ladder [0x140bb4d38]=9729.0/[0x140bb4d3c]=9985.0/
   [0x140bb4d40]=9987.0/[0x140bb4d48]=10497.0/[0x140bb4d9c]=33071.0
   (pefile-decoded; encodings 00041846/00041c46/000c1c46/00042446/
   002f0147) + one minss-clamp vs glGetFloatv 0x84ff cap.
   glLoadMatrixf [0x140a976e8] x86: rcx matrix ptr at all sites --
   lea [base+0xc8]/[base+0x88] x66 + add-arith x12 (rdi+=0x88) +
   mem stack-slot x6 + 2 DECODEFAIL objdump-pinned (mov rcx,r13 /
   mov rcx,[rsp+0x38]). s168 x27 nodef residue DISCHARGED.
   glTexImage2D [0x140a97670] x13 stack: height/border/format/type/
   pixels at [rsp+0x20/28/30/38/40] stamped at all 13 (NULL pixels
   x9 gens / image ptr x3 upload / [rbx+0x10] x1 deferred).
   glTexSubImage2D [0x140a97628] x1: same deferred stamp, 8-arg.
   glGetTexImage [0x140a97660] x13: [rsp+0x20] buffer ptr classified
   (rax/r13/rdi + 2 FF25 tail-jmp mem loads). No arg-level gaps remain
   on the 42-slot IAT surface. */

/* s170: legacy-draw + direction-table adjudications (worker-H, scan_h170{,b,c,d}).
   draw_submit_3pt_with_colour @0x1401be220 obj fields (rcx=rdi):
     +0xe40 program int ([[obj+0xe40]] loaded @0x1401be277 -> ecx UseProgram),
     +0x12d0 attrib count (loop bound @0x1401be316/334,427/445),
     +0x1258+16i attrib index table (enable @0x1401be325 / disable @0x1401be436),
     +0x13a8->[+8] MVP loc, +0x13b0->[+8] model loc, +0x13b8->[+8] colour loc,
     +0x13a0->[+8] attrib0 loc, +0xddc buffer id ([obj+0xddc] @0x1401be3d2).
     Vertex record on stack: two float triples ([rsp+0x40..0x78], diff+base)
     + colour DWORD @[rsp+0x30] (byte /255.0f [0x140bb4c74]).
   draw_transform_3pt_then_submit @0x1401bec10: r8=4x4 doubles (stride rows
     0x20: offsets 0/8/0x10, 0x20/0x28/0x30, 0x40/0x48/0x50, 0x60/0x68/0x70),
     r9=triple A, arg6 [rsp+0x130]=triple B, arg7 [rsp+0x138] echoed @[rsp+0x20].
   Direction triple (pdata-gap, LABELs): 1a10 slot_int_vec3_from_index
     (byte-table @0x1402f1ca0 -> dword @0x1402f1c38, 26 arms, int triples,
     default (0,1,0)); 1ce0 slot_float_vec3_from_index (byte @0x1402f1f8c ->
     dword @0x1402f1f24, 26 arms, float triples 1.0/0.7071068/0.5773503,
     default (0,1,0)); 1fd0 slot_index_permuted_lookup (dword @0x1402f2234
     direct, 58 arms, involution perm, default 1). All: rcx=&idx dword,
     rdx=out, ret=out, zero callees. */

/* s171: sampled-qualifier closures (worker-H, scan_h171). Chain facts:
   - glfw swap canonical entry 0x140090740 (chain 90740-90794 + 90794-907b1 +
     907b1-907c4; tails 0x140090794/0x1400907b1 are label-form only).
   - orbit canonical entry 0x14071af80 (chain ...-0x14071b62a; frag
     0x14071b4c6 label-only).
   - scenegraph collect thunk 0x1408bbcd0 is pdata-less (8B: mov r9,rcx;
     jmp 0x1408e7bd0); destroy wrapper 0x1408bbce0 (pdata 8bbce0-8bbd39)
     is reached only via 2 jmp thunks in the 0x140a300xx island.
   - scene_traversal_element_transform_build 0x1406d07e0 spans frags
     6d07e0-6d0834 + 6d0834-6d0a91 + 6d0a91-6d0aa1 (ret @0x1406d0aa0),
     dispatching to ring pushes 0x140671dc0/0x140674370/0x1406745e0 +
     0x140673080 x2 by elem type word [elem+0x40]. */

/* s172: editor_descriptor_draw_helper_7398 caller-object bases (worker-H, scan_h172{,b,c,d}).
   - Helper @0x140691d60 rcx is ALWAYS lea [base+0x7398] at all 18 E8 callers:
     bases r14 (chain 0x1407bd480) / rsi (0x1407be110-0x1407bd840 chains) /
     r13 (0x1407beb70 + 0x1407c0d70) / rdi (0x1407c1250) / rbp (0x1407c14b0).
     The 0x7398 field is embedded in the large editor/component object --
     NOT render-state +0x2028 (s26 negative, now census-wide over 18/18).
   - r15 relay: at @0x1407bdae4/@0x1407bde04, r15 = lea [rsi+0x7398]
     (chain 0x1407bd840; r15 callee-saved, zero post-lea writers), then
     mov rcx,r15 immediately before the call.
   - Bases are entry-arg derived: r13=mov r13,rcx @0x1407bebb2,
     rsi=mov rsi,rcx @0x1407bd874, rbp=mov rbp,rcx @0x1407c151f. */

/* s173: ring378 teardown + monitor/gamma fns + alive mipmap helper (worker-H, scan_h173).
   render_ring378_clear_and_free_header @0x1408b04b0 (156b): ring378 hdr
     = ctx988+0x378 {buckets+0, cap+8, start+0xc, count+0x10}; elem stride 0xe0.
     Per-elem: if dword[elem+0xd0]!=0 && qword[elem+0xc8]!=0 free([elem+0xc8])
     then zero [elem+0xc8]/[elem+0xd0]. Tail frees buckets + zeroes header
     (cap!=0 arm zeroes {+0,+8,+0x10}, cap==0 arm zeroes start+0xc).
   glfw_win32_gamma_readback @0x1400934e0 (10-frag chain to 0x140093800):
     builds 0x158 monitor struct {name ptr+0, dims[+0x10/+0x14], wide names
     +0x90 (win+4 copy) / +0xd0 (arg2+4 copy), mb names +0x110/+0x130,
     flag[+0x150]=1 iff [win+0x144] bit27}. CreateDCW IAT [0x140a97038]
     (NOT SetDeviceGammaRamp -- s154 IAT label wrong, pefile-corrected s173);
     SetDeviceGammaRamp is IAT [0x140a97030] used only in gamma_apply @94170.
   texture_generation_helper_1af890 @0x1401af890: unit0 bind of [tex+0x48]
     then tail-jmp glGenerateMipmap [0x140ce9700] FF25; sole E8 caller
     render_submit_pass chunk @0x1406d9702 (rcx=[r12+0x78]). */

/* s174: UI slot1 builders closed (worker-H, objdump_pause_slot1_79f410_s174.txt,
   objdump_research_slot1_605520_s174.txt, objdump_loadgame_slot1_6ea550_s174.txt).
   c_ui_pause_menu_main_panel (0x198, vt 0x140b000a0): slot1 @0x14079f410 builds
     +0x98 (0x58 elem) / +0x110 (0xc8 label 0x140246ab0) / +0x150 (0x99 elem) /
     +0xa0 (0x78 vt 0x140b623e8 via 0x1408fade0 into +0x98) / +0xa8,+0xb0,+0xb8,+0xe0
     (0x140263820+0x1408faff0 under +0xa0) / +0x160 (chat_box vt 0x140ba5cf0,
     TD .?AUc_ui_element_chat_box@@).
   research_information (vt 0x140b4b4d0): slot1 @0x140605520 (113b) installs
     +0x68 = 0xb0 c_ui_element_scroll_container (ctor 0x14024bd20, final vt
     0x140b75e48) via attach 0x1408fade0; slot30 0x1406055a0 forwards [this+0x68].
   c_ui_main_menu_load_game_view (vt 0x140b81d10): slot1 @0x1406ea550 (window to
     0x1406ea900): +0x68 = same 0xb0 scroll_container; +0x60 editbox (0x140250d90)
     attached into +0x68; +0x98 wrapper 0x140253070 into +0x68 via 0x14092ad80.
   ocean settings: [obj+0xb3bdc] key = "tsunami_type" @0x140b600b8 (s174). */

/* s175: settings-dispatch + load-game/cooldown/DWM-resolver closures (worker-H,
   scan_h175 + objdump_{missions_928280,tech_9286f0,loadgame_slot1_tail,
   dwm_resolver_91410,cooldown_20f7d0,cooldown_slot0_210f60}_s175.txt).
   missions_global_settings_entry_dispatch @0x140928280 (chain to 0x1409284bd):
     weather template, key "missions_global" @0x140ba4b98, target
     missions_global_apply_tracked_fires 0x140926d20 (jmp @...33a E9,
     call @...416 E8, jmp @...4b8 E9). Closes s83 head-only gloss.
   tech_tree_settings_entry_dispatch @0x1409286f0 (chain to 0x140928925):
     same template, key "tech_tree" @0x140ba4d58, target
     tech_tree_apply_active_research 0x140910170. First symbolization.
   c_ui_main_menu_load_game_view slot1 @0x1406ea550 (pdata exact to
     0x1406ea99c): [this+0x60] sole store @0x1406ea944 = 0x140 point_button
     (builder 0x140263820/ctor 0x14024a320, SYMBOLS-H:333) -- NOT the
     editbox (editbox attaches under +0x68 @0x1406ea7d9, separate child).
     slot1 tail ends jmp [this.vt+0xf0] @0x1406ea995 after vt+0x128 call.
   event_update_object_texture_region (vt 0x140b90260, COL 0x140bf44f8
     64-bit VA qword at [vt-8], TD RVA @COL+12 = 0xccf4c0): slot0
     0x140210f60 frees [this+0x10]/restamps base vt 0x140bb02b0 (event);
     slot1 @0x14020f7d0 = sole TexSubImage2D site. COL decode method:
     +12 pTypeDescriptor RVA (inline name @TD+0x10), +16 CHD RVA.
   glfw_win32_resolve_dll_proc_tables @0x140091410 (chain to 0x14009173e,
     sole E8 @0x1400920b2): 7-module resolver (winmm/user32/dinput8/
     xinput1_x loop/dwmapi/shcore/ntdll) -> [cef380..cef440] .data globals;
     dwmapi block @0x140091644-6ac resolves cef400/408/410/418. */

/* s177: audio mgr + monitor enum evidence (no new struct layouts; field notes only).
   audio mgr (rcx) @0x1401ac120: +0x38 poolA slots stride 0x28 x24 (byte flag @+0, source id @-0x20 rel),
   +0x3d8 poolB ctx, +0x420 poolC ctx, +0x538 shared state, +0x548 last-QPC qword,
   +0x580 ticket-lock obj (+0x98 count/+0x9c head). OpenAL IATs: alGetSourcei [0x140a97768],
   alGetError [0x140a977b0], alSourcei [0x140a97800] (OpenAL64.dll, pefile this session).
   GLFW monitor enum @0x140093800: cached array [0x140ceda68]/[0x140ceda70]; DISPLAY_DEVICEW 0x348. */

/* s178: 0x1406bccd0 evidence (no new struct layouts; vt/COL notes only).
   destroy-event pair stamped by 0x1406bccd0 @0x1406bccf2/f9 + 0x1402104f0
   @0x1402105bf/c6 + 0x140299a70 @0x140299a97/9e: [ev]=0x140bb02b0
   (COL 0x140bc3f40 64-bit VA at [vt-8] -> TD 0x140cd6ac0
   .?AUevent@c_resource_manager_deferred@@), [ev+8]=0x140b83b98
   (COL 0x140bc9160 -> TD 0x140cdfb60
   .?AUevent_destroy_object@c_resource_manager_deferred@@),
   [ev+0x10]=owned ptr field. Push callee 0x1408f4750 (ring grow
   max(2cap,32) @0x1408f476c-477d, slot (start-1+count)%cap div @0x1408f4797).
   Producer-only: slots zeroed after push; execution is off-call. */

/* s179: buffer upload usage correction (no new layouts).
   mm_resource_buffer slot+0x18 bodies @0x1408d8520 (vertex, target 0x8892),
   @0x1408d8310 (index, 0x8893), @0x1408d80b0 (instance, 0x8a11): all three
   realloc arms pass usage 0x88E4 (GL_STATIC_DRAW) to glBufferData [0x140cec350].
   Vertex/index encode it as lea +disp over the just-loaded target ecx
   (0x8892+0x52 @0x1408d856a; 0x8893+0x51 @0x1408d835a); instance uses the
   explicit mov $0x88e4,%r9d @0x1408d80fa. The s50 "0x8840" gloss read the
   vertex lea's sign backwards; no 0x8840 usage exists in any body. */

/* s180: 0x1407fc5c0 PLY-export readback evidence (no new struct layouts; field notes only).
   geometry holder read by the export blocks: [geo+0x58] vertex count (stride-0x1c
   records), [geo+0x5c] index count (u16 triples, count/3), [geo+0x60] ARRAY buffer id,
   [geo+0x64] ELEMENT buffer id (all four export blocks bind 0x8892 GL_ARRAY_BUFFER
   even for index data). Mapped record stride 0x1c: 6 floats @+0..+0x18 (two vec3s,
   second transformed by the 0x160-stride matrix at [rbx+0x08..0x78] in block 2) +
   3 bytes @+0x0c/0x0d/0x0e (colour, reordered to r/g/b stack slots). Index blocks:
   u16[3k..3k+2] + running vertex base ([r14+0x58] / [rax+0x58] chain). PLY strings:
   header @0x140b10618..0x140b10858, vtx fmt "%f %f %f %f %f %f %u %u %u\n" @0x140b10820,
   face fmt "3 %u %u %u\n" @0x140b108b8, path ".ply" @0x140b10594 + "export/" @0x140b105b0.
   glMapBuffer [0x140cec4d8] register-load x4, glUnmapBuffer [0x140cec4f0] FF15 x4,
   crt_fprintf_wrapper 0x140099260 x19. No null-guard after any map return. */

/* s181: 0x1406038a0 template-thumbnail builder evidence (worker-H, objdump_6038a0_s181.txt).
   Ring (r9/r14): {+0 buckets, +8 cap, +0xc start, +0x10 count}; slot=(start+i)%cap
     (divl @0x1406038fd), elem stride 0x10 {ptr+0 (str buf), len16+8}.
   Tag weights -> edi bitmask: "Environment Mod" @0x140ba3d48 +1 (strcmp),
     "Mission" @0x140bad370 +2, "Vehicle" @0x140b9d830 +4, "Microcontroller" @0x140ba6a30 +8,
     "Language" @0x140b9fe90 +0x10, "Mod" @0x140ba5488 +0x20 -> jump table
     (index @0x140603f4c, RVA tbl @0x140603f2c, dec/cmp $0x1f ja exit @0x140603a2c-31):
     1 env, 2 mission, 3 mission_env, 4 vehicle, 8 controller, 16 language, 32 mod
     (template_*.png @0x140ba5cb8/5b50/5e50/5e18/5f40/5f10/6060); other combos = no-op.
   Local fmt3 desc at rbp+7: {+0 fmt=3, +8 ptr, +0x10 len, +0x18 w(tex [r12+0x60]),
     +0x1a h(tex [r12+0x64]), +0x1c pitchw(round4 w*4/4)}; const fill 0xff20160f
     via set_pixel 0x1401932c0 loop, then GetTexImage overwrites (dead fill when
     w/h == tex dims). Caller desc (r8/r15) blended at hardcoded 512x512
     (cmp $0x200 @0x140603e9f/ead): get 0x140193150 / set 0x1401932c0, no bounds
     check, signed ((h-1-y)*w+x)*4 -- OOB if caller desc < 512 in either dim.
   Float 255.0 @0x140bb4c74 (pefile). Temp desc fields @desc+0x18/+0x1a words. */

/* s182: 0x140602cb0 placeholder-thumbnail PNG writer evidence (worker-H, objdump_602cb0_s182.txt).
   Args: rcx mgr->[rbp+0x40]/rdi, rdx ctx->[rbp+0x60]/rbx, r8 holder->rsi (upload vcall lea [rsi+8]),
     r9 texmgr->r14 (rcx of 0x1401b2530 @0x140602f12; scratch after @0x14060300d).
   Local fmt3 desc at [rbp-0x28]: {+0 fmt=3, +8 ptr (alloc 0x1409b6adc), +0x10 len,
     +0x18 w([r15+0x60]), +0x1a h([r15+0x64]), +0x1c pitchw(round4 w*4/4)}; const fill
     0xff20160f via set_pixel 0x1401932c0, w/h-bounded, then GetTexImage overwrites (dead fill).
   Listing ring at [rbp+0x48]: {+0 cap([rbp+0x50]), +8 start?.. recorded: [rbp+0x50] zero-init
     @0x140602d29, [rbp+0x54] read @0x140603260 as walk start, [rbp+0x58] count (zero-init
     @0x140602d2d, zero in-body stores; callee-store via list_directory_wide r8 ptr UNRESOLVED)}.
   Strings: "thumbnails" wide @0x140ba5a70, "png" @0x140ba5780, "thumbnails/" @0x140ba59b8,
     "thumbnails/Default_Thumbnail.png" @0x140ba5ac0, "graphics/placeholder_file.txtr" @0x140b19be8,
     ".png" @0x140b0f468, "/" @0x140b92fc0, "." @0x140ae1f54.
   Mode split: cmp [rbp+0x58],0 jne 0x140603201 @0x140603010-14 (jne dead in-body);
     ==0 arm writes Default_Thumbnail.png via 0x1401f3300 @0x140603065. */

/* s183: 0x140602cb0 listing-ring liveness RESOLVED (worker-H, objdump_{602cb0,1f0680}_s183.txt).
   Listing ring at [rbp+0x48] in 602cb0 == callee out-ring (r8/r15 in 1f0680):
     {+0 buckets(ptr), +8 cap(dword), +0xc start(dword), +0x10 count(dword)}.
   In 602cb0 frame: buckets=[rbp+0x48], cap=[rbp+0x50], start=[rbp+0x54], count=[rbp+0x58].
   Zero-init @0x140602d25-2d; callee increments count @1f0b9c (no clear-at-entry: append semantics).
   Elem stride 0x30: {+0 str16 path, +0x20 mtime qword, +0x28 attr byte, +0x29 dir byte}.
   Callee args (1f0680): rcx gate/rsi, rdx dir-str16/r14, r8 out-ring/r15, r9 exclude-str16/r13,
     stack20 sort_flag (602cb0 passes 0), stack28 include_dirs (passes 0).
   Exclude: last-'.' extension == [r13] content => skip (@1f0a02-0b12); 602cb0 passes "png" @0x140ba5780.
   Sort comparator @0x1401f0ec0: descending by elem+0x20 qword (mtime); object vt 0x140b6ab60 @+0.
   Sort call sites: inside 1f0680 @1f0d59 (gated [rbp+0x310]) + inside 602cb0 @603245 (always).
   Mode split in 602cb0: cmp count,0 jne @603201 (taken iff listing-1 non-empty);
     ==0 arm writes Default_Thumbnail.png then re-lists into SAME ring @60319d. */

/* s184: thumbnail-builder residuals DISCHARGED (worker-H, objdump_*_s184.txt).
   Upload vcall: [tex.vt+8] @0x140603cbf / @0x140602f2b == mm_resource_texture::slot8_callback_load
     0x1401ad350 (vt 0x140baddb8 slot+8); texture_upload_to_gl 0x1401ad6d0 is synchronous,
     dims from decoded image header [img+6]/[img+8] -> [tex+0x60]/[tex+0x64], NOT the
     512x512 descriptor staged by texture_set_raw_data_descriptor 0x1401ad4a0.
   Shipped assets (rom/graphics/, read this session): template_*.png (7 files) IHDR all
     512x512 colortype 6; placeholder_file.txtr = TXTR fmt3 128x128 (dword+4=3, +0x10=128,
     +0x14=128) 21925B.
   Caller descs for 0x1406038a0 blend: 0x1407c59a9 -> 512-built (@0x1407c56dc 0x2000200);
     0x140801a51 -> 512-built via 0x1407dd9d0 (@0x140801a3a, desc+0x18=0x2000200);
     0x140825d09 -> texture-native ([tex+0x60]/[tex+0x64] @0x140825b11-23 / @0x140825c17-29,
     both from placeholder_file.txtr 128x128 in the traced arm);
     0x140845a0b -> texture-native ([r12+0x60]/[r12+0x64] @0x14084591b-38).
   list_directory_wide r9 arg: INCLUDE filter (keep extension==[r13]); equality falls through
     to push @0x1401f0b2e, mismatch jnes to skip @0x1401f0ce1. 602cb0 passes "png" both times.
   Listing flow in 602cb0: listing-1 count decides arm; listing-2 runs ONLY on count==0 arm
     (after PNG write) into the same [rbp+0x48] ring (append, but nothing to append onto). */

/* s185: sim-core batch-trio lane (worker-H, scratch/objdump_2e6850_s185.txt).
   0x1402e6850 draw_batch_gl_upload_lines / 0x1402e6a40 draw_batch_gl_upload_triangles
   (487B twins; differ only in glDrawArrays mode imm 1 vs 4 @0x1402e69b8/0x1402e6ba8).
   Args: rcx->rsi obj (lea [r14+0x1fd0] at caller), rdx->rdi ring (elem+8).
   Ring {+0 buckets, +8 cap, +0xc head, +0x10 count}; early-out count==0 -> ret.
   Upload: BindBuffer(0x8892, [[obj+0x10]+0x2c]) GLEW [0x140cec338]; BufferSubData
     [0x140cec368] ptr = buckets + (((head + [obj+0x18]*count) % cap) << 4),
     size = [obj+0x18]*count (divl @0x1402e689e / @0x1402e6a8e -- per-batch, not per-elem).
   Setup: 0x1401bb320(rcx=obj+0x2e8, rdx=obj+0x20) = UseProgram([[obj+0x2e8]+0x50])
     + Enable loop over [prog+0x4e0] + tail-jmp UniformMatrix4fv; then identity
     UniformMatrix4fv / Uniform1f=[[obj+0x318]+8] 1.0f / Uniform4f=[[obj+0x320]+8] 1.0f4.
   Attribs x2: idx3 float size3 type 0x1406 stride 0x10 ptr 0; idx4 ubyte size4
     type 0x1401 (normalized) stride 0x10 ptr 0xc; locations [[obj+0x2f8]+8]/[[obj+0x300]+8].
   Draw: glDrawArrays(mode, 0, [ring+0x10]) IAT [0x140a97680]; teardown Disable loop
     over [prog+0x4e0] (locs [prog+0x468+16*i]) + UseProgram(0) + BindBuffer(0x8892, 0).
   Caller: simulation_render_submit_core 0x1407b01a0 kind switch @0x1407b0f22-31
     (kind=[elem+0]-1: 0->0x1402e6c30 textured, 1->triangles, 2->lines, 3->subpass,
     5->clear-colour 0x1401be190). CONFLICTS B sim_terrain_upload_a/b refuted (s185). */

/* s186: three adjudication bodies (worker-H, scratch/objdump_{1aca10,8d87b0,92060,1e7ec0}_s186.txt).
   0x1401aca10 timed_section_ring_reserve_sections(ring, n): locked resize only.
     ring+0x28 = mutex (try-lock 0x14095e8d0, tail-unlock 0x14095e8f4);
     arr = ring+0x18 {buckets@+0, count@+8} stride 0x58.
     Callee 0x1408d87b0(arr,n): n==count -> ret; else free old elems'
     [+0x10] strings via 0x1409b6ac0 + clear 0x1408d8970(elem,0), free buckets,
     alloc n*0x58 via 0x1409b6adc, zero-fill new. No pop/return/copy.
     CONFLICTS D ring_pop_under_lock REFUTED (s186); H concurred.
   0x140092060 glfw_win32_poll_events() init+drain: hints -> resolver
     0x140091410 -> key names 0x140091740 -> DPI chain -> RegisterClassExW
     (wndproc 0x140094b90) -> helper window [0x140cee5a8] -> device-notify
     [0x140cee5b0] -> ONE drain (Peek/Translate/Dispatch) -> QPF cache.
     CONFLICTS I/K class-init-only REFUTED as whole-fn claim (s186).
   0x1401e7ec0 matrix_compose_from_elem_mats(dstA, srcB, scale, out):
     mul 0x1401779c0 + fix 0x140178570 x2 + helpers 0x1408f2b90/0x14017b0c0/
     0x14017ae10, basis consts [0x140bb54d0]=(1,0,0,0) [0x140bb5520]=(0,1,0,0)
     [0x140bb5830]=(0,0,1,0) [0x140bb5d90]=(0,0,0,1), 16-dword copy,
     translation lerp at +0x30/+0x34/+0x38 by scale (xmm2->xmm6).
     CONFLICTS G lua_matrix_lerp REFUTED (s186); H concurred. */

/* s187: GLFW win32 WGL init cluster adjudications (worker-H).
   0x140090910 glfw_wgl_resolve_proc_table_and_dummy_ctx: LoadLibraryA
     opengl32 -> 7x GetProcAddress (cef450/458/460/468/470/478/480) ->
     dummy ctx (GetDC helper-wnd, PFD 0x25/0x1800, Choose/SetPixelFormat,
     CreateContext/MakeCurrent via cef450/478) -> ARB procs via cef460.
     Sole caller context dispatcher @0x140096490 (kind 0x36001 gate).
   0x140090f90 glfw_win32_create_context_wgl(win,cfg,share):
     GetDC->[win+0x270], choose/describe/set pixel format, version gates
     on cfg{0,8,c,10,14,18,1c,20,24}, attribs [rsp+0x50] -> cef4a8 or
     legacy cef450/480 -> [win+0x278] + slots +0x240..+0x268.
     Sole caller @0x1400964a2. G pixel-format name = first third only.
   0x140094810: DWM blur gate (cef400 IsCompositionEnabled, cef418
     GetColorizationColor, cef410 EnableBlurBehindWindow); NO cursor/clip.
     H "swap_interval" suffix is a misnomer -- rename candidate
     glfw_win32_dwm_blur_behind_apply (s170, re-endorsed s187).
   0x140097470 label (no pdata): glfwWindowHint switch, 12-arm low table
     @0x1400976dc + mid/high tables; zero lua. Do not cite as fn entry. */

/* s188: readback-capture twins + program load-by-name + tile render/capture (worker-H).
   0x1407be050 / 0x1407dd9d0: fmt3-512 desc builders. desc(r9) {+0 fmt=3,
     +8 pixels, +0x10 len 0x100000, +0x18 packed 0x2000200 (512|512<<16),
     +0x1c word 0x800}. Helper-first (7be110/ddbd0 render), then
     ActiveTexture(0)+BindTexture+tail glGetTexImage into desc pixels.
     Texture source: 7be050 [[src+0x70a0]+0x48]; 7dd9d0 [[[src+0xba8]+8]+0x48].
     K concurred both (build_thumbnail / build_workshop_preview, s188).
   0x1401b2db0 (manager, type_edx, name_str16_r8): builds key {type@[-0x20],
     name copy@[-0x18]} via double str16 copy, calls create_from_key
     0x1401b16c0(mgr+0x1e0, key), frees temps + caller name storage.
     NO probe/dedup in body; C load_by_name preferred (s188).
   0x1406e66e0: tile ctx build (camera+ctx988+AABB+ring push) -> single
     glDrawElements leg -> BindFramebuffer-default -> 3x glGetTexImage
     readbacks. Neither C ui_draw nor H readback name complete alone (s188). */

/* s189: mesh-draw + cfg-copy + DLL-resolver adjudications (worker-H).
   0x1406796c0 mesh_draw_depth_anim(desc, geo, id, count, mat, matB, loc):
     UniformMatrix4fv x2 ([[desc+0x28]+8]/[[desc+0x30]+8]) + BindBuffer
     ARRAY [geo+0x60]/ELEMENT [geo+0x64] + VertexAttribPointer x2
     (stride 0x34, idx3 off 0 / idx4 off 0x24, both GL_FLOAT) +
     DrawElements(GL_TRIANGLES, count|geo+0x5c, GL_UNSIGNED_INT).
     Builder 0x140679540(desc, mgr, variant_r8b): variant 1 ->
     "depth_anim" @0x140af7ed8 (slot render-state+0x1f8), variant 0 ->
     "depth_anim_cheap" @0x140af7e90 (slot +0x2528); descriptor slots
     +0x10 vertex_position_in, +0x18 vertex_bone_weights_in,
     +0x20 mat_view_proj, +0x28 mat_world, +0x30 bone_matrices.
     Sole callers funnel blocks 4/5 @0x1406de6b1/@0x1406de841 (cheap slot).
     B render_draw_mesh_indexed = underscope (s189).
   0x14092b630 mesh_draw_instanced_uniform_block(desc, geo, id, count, ...):
     Uniform4f ([[desc+0x20]+8]) + Bind ARRAY/ELEMENT + UNIFORM 0x8a11
     [stack+0x2c] + VertexAttribPointer (stride 0x1c) + per-draw
     GetUniformBlockIndex("instance_data" @0x140af96b8) at [[desc+8]+0x50]
     + UniformBlockBinding(, ,0) + chunked BindBufferRange/DrawElements-
     Instanced (<=1000/chunk). Sole callers funnel @0x1406de33d/@0x1406de4fc.
   0x1406d1270 camera_cfg_copy_to_ctx(dst, src): byte-exact 0x120 copy
     (32 qwords +0x00..0xff, dwords +0x100/+0x104, bytes +0x108..+0x10f,
     dwords +0x110..+0x11c); ret dst. Both sites write ctx988+0x5e8.
     B matrix_block_copy_120 exact-mechanism, H preferred (s189).
   0x140091410 glfw_win32_resolve_dll_proc_tables(): 7 DLLs
     (winmm/user32/dinput8/xinput-fallback/dwmapi/shcore/ntdll) ->
     proc globals cef380..cef440. Sole caller @0x1400920b2. */

/* s190: thunk / mode2 / dtor / bind-draw adjudications (worker-H).
   0x14089c620 application_frame_loop_thunk(app): rcx=app+0x13d0,
     rdx=app, jmp 0x1408e08d0. No pdata record (gap micro-fn
     between 0x14089c5b0-61f and 0x14089c630-686). Sole callers
     WinMain @0x14089c361/@0x14089c383. H preferred over C
     frame_tick_thunk (s190).
   0x1408ef6f0 application_mode2_transition(inner, app): vcall
     [inner+0x9a30].vt+8 (build_timed_section_names), installs
     0xd0 mm_thread_task (vt 0x140b6d360 -> final
     thread_task_state_create vt 0x140b1e920, signal subobj
     mm_signal vt 0x140b10258 at +0x60) at [inner+0x9a48],
     enqueues via 0x14017d580([inner+0x9a38]), sets
     [inner+0x9a50]=2. I state_manager_build_state_create_task
     refuted (names the enqueued class, not this fn) (s190).
   0x1406e9430 render_context988_dtor(ctx): descending cap-gated
     bucket frees +0x5d0..+0x18 (58x free 0x1409b6ac0), helpers
     0x1408b04b0 (ring378) + 0x1408b0800 x3 (stride-0x118 elems).
     Zero GL, zero list walk. J list_clear_all refuted (s190).
   0x140691080 render_pass_bind_named_textures_and_draw(desc, geo,
     mat, tex, ...): 6 texture-unit legs (0..5; unit4 gated
     [mat+0x58]==3, units1/2 divl table [mat+0x54]%[mat+0x50])
     + Uniform3f [[desc+0x58]+8] + BindBuffer via buffer holders
     [[[geo+8]+0x2c]/[[geo+0x10]+0x2c]] + 2x VertexAttribPointer
     (stride 0x14) + DrawElements(count [[geo+0x10]+0x38]).
     Both callers use desc slot +0x1ea0. I generic setup refuted
     (s190). */

/* s191: four adjudication bodies (worker-H, scratch/objdump_*_s191.txt).
   0x140242120 scissor_stack_push_rect(win, x1,y1,x2,y2 floats):
     win {+0x8f0 w, +0x8f4 h, +0x900 aspect}; const 0.5f @0x140bb413c,
     1.0f @0x140bb434c (pefile-decoded).
     Global scissor ring @0x140cefe28 {buckets, cap@+8 [0x140cefe30],
     head@+0xc [0x140cefe34], count@+0x10 [0x140cefe38]}; elem stride
     0x10 {x,y,w,h dwords}. Push = intersect-with-top then append via
     ring_next_slot 0x1408d39a0; then glScissor(top) + glEnable(0xc11).
     No pop path in body (C detach refuted, s191).
   0x140278e40 colorblind_palette_init: global table @0x140d01018,
     labels Classic @0x140ba9a68 / Deuteranopia @0x140b51630 /
     Protanopia @0x140b517b0 / Tritanopia @0x140b51788 /
     Unambiguous @0x140b517d8 (pefile-decoded); entries 0xffAARRGGBB
     immediates; sole caller magic-static accessor 0x140279810.
   0x1406f3d40 video_settings_apply_block_alt(owner, rdx, r8,
     settings r9->r14): 0x40B copy settings+0x1c8 -> owner+0x120..0x160;
     int cache fields settings+0x1f4/+0x1f8/+0x1fc (mode=[+0x1fc]);
     vsync bit = settings+0x1c8 bit1; exit writes 0x46 to
     settings+0x84/+0x88/+0x8c (unconditional). Mode arms 0/1 via
     glfw error helper 0x14008e2b0 (strings @0x140ae1f28/@0x140ae1ee8).
     Twin primary 0x1406f3870 differs (UI-getter gates, tail-jmp).
     Sole caller dispatcher 0x1406fe940 mode0 arm @0x1406fe96f.
   0x14092cdf0 camera_controller_key_event_handler(sim, ...):
     keybind singleton via 0x14021abb0 -> [0x140d07a80] table (pairs
     at singleton+0x610, +0xdf8, +0xe50, +0x980, +0x1008, +0x24a8,
     +0x2500, +0x2558, +0x25b0, +0x2768, +0x27c0 offsets observed);
     sim key flags +0x1afa..+0x1afe, +0x1b0a, +0x1afc, +0x3c78;
     event objects vt qwords [0x140ba3160]=0x140695c50 etc.
     (code pointers, pefile-decoded -- NOT strings); queue
     helper 0x140236ed0. Sole caller sim_key_dispatch
     0x1407b2ed0 @0x1407b30d8. */

/* s192: video-settings apply gate closure. Entry loads of [settings+0x1f4/+0x1f8/+0x1fc]
   (pending tail ints of the 0x40B block at settings+0x1c8) precede the block copy
   settings+0x1c8 -> owner+0x120..0x160; the gate re-loads the SAME settings object and
   compares -- tautological post-copy on traced paths in both twins (0x1406f3870 primary /
   0x1406f3d40 alt). Zero stores to the three tail ints exist in either twin (anchored
   cluster census: 4 loads + comparator cmp @0x1406fdcd2 only). Equality ownership =
   settings_block_matches_pending @0x1406fdc00 (pending [owner+0xc0]+0x120..0x154 vs live
   [settings+0x1c8..0x1fc], gate bytes [rcx+0x5c]/[rcx+0x60]). Alt exit stamp:
   [settings+0x84/+0x88/+0x8c]=0x46 unconditional @0x1406f4037-54 (reader not located). */

/* s193: four adjudication bodies (worker-H, scratch/objdump_*_s193.txt, scan_h193.txt).
   0x1405eba00 settings_section_apply_dispatcher(section, ctx, ...):
     gated [section+0x8]==4 @0x1405eba8d; "version" @0x140b86ae8 handle +
     18 section applies (subobjs at +0xbba08/+0x6478/+0x10/+0x6378/+0xbade8/
     +0xbb4d0/+0x68a0/+0xbb670/+0xbb5a8/+0x62c0/+0xbaef0/+0xbb3a0/+0xbb3c8/
     +0xbd8/+0xbb3f0/+0x218/+0x188 via 0x140927640..0x14092a0d0) +
     "script_ui_id_counter" @0x140ba5010 -> [section+0x210],
     "dlc" @0x140ba4fc8 -> [section+0xbbbc0]. F serialize refuted.
   0x1402c3160 weather_override_get_set_fields(obj, ctx, ...):
     float fields +0x94/+0x9c/+0xa4/+0xa8, keys override_fog_factor
     @0x140b60170 / override_rain_factor @0x140b601c0 / override_wind_factor
     @0x140b601a8 / override_wind_dir @0x140b601e0 via 0x1408f3de0;
     NaN-safe zero guards; tail 0x140900150(obj+0x78) "tornados"
     @0x140b601f8. J xml_load refuted.
   0x140248900 ui_container_row_layout(container, ctx):
     mode [this+0x9c] 0/1 vs 2/3; size from child [this+0x68] +
     pads 0.0255 @0x140bb3e64 / 0.085 @0x140bb3f28 / 0.04 @0x140bb3ea4
     / 0.5 @0x140bb413c; siblings [this+0x58]/[this+0x60] via slot+0x110;
     tail-jmp 0x140248f10. Wrapper 0x140248890 installs child.
     D generic form underscope (H preferred complete).
   0x1408367b0 build_video_settings_summary_string(settings):
     "%ux" [settings+0x2c]x[settings+0x30] + " fullscreen" @0x140b13df8 /
     " windowed" @0x140b13e50 ([settings+0x34]==1) + " vsync" @0x140b13e38
     (bit1) + " view_distance " @0x140b13fd8 + [settings+0x1c] %u;
     sink 0x1401cc590("graphics" @0x140b13fb0, built). A crash_note refuted. */

/* s194: seven adjudication bodies (worker-H, scratch/objdump_*_s194.txt, scan_h194.txt).
   0x1402467a0 bg slot0 / 0x140246a70 sb slot0: shared 57b scalar-deleting-dtor
     template (base dtor 0x1401e0530, sized-free 0x70 vs 0x78); 7/8 vt owners
     fresh RTTI. Neither C single-owner form complete; mechanism concurred.
   0x14024f0d0 editbox_content_ctor: vt chain mm_ui_element 0x140b93570 ->
     mm_ui_element_editbox 0x140b8b7b8 -> editbox_content 0x140b14050;
     leaf fields +0x68/+0x102/string[+0x108] alphabet @0x140b1a230.
     A base-class form refuted as sufficient (H complete).
   0x1402485e0 slot32 / 0x1402486c0 slot40: tooltip draw slots, vt+0x20/+0x28
     (C virtual_32/40 = byte offsets = H slot indices; same slots).
     Scissor suspend via [0x140cc3274] + ring [0x140cefe28]; gates byte+0xa1
     inverted between them. I _thread refuted.
   0x1405d6ab0 ring_populate: copy src ring -> [subobj+0xb0], then
     0x1405d73b0 x2 modes 4/1 on "data/missions" @0x140ba3cf0. G refuted.
   0x1405d6f10 async_kickoff: stack ring ["Mission" @0x140bad370,
     "Environment Mod" @0x140ba3d48] -> Steam job submit cb 0x1405d7100.
     G directory-scan refuted.
   0x1405d7100 completion_callback: ring stride 0x2630, Steam vtable+0x240
     bit2 + +0x248 fetch (0x200 buf), append +"/playlist" @0x140ba3ec8.
     G path-collect refuted.
   0x1405d73b0 list_populate_by_mode: cmp ebx,4 arms via 0x1401f0680,
     tail dedupe + 0x110 record + 0x1405d6310 insert. G scan refuted. */

/* s195: seven adjudication bodies (worker-H, scratch/objdump_*_s195.txt, scan_h195.txt,
   SHA d854d698...86e0 verified unchanged).
   0x1401aa200 audio_voice_channel_alloc_zeroed: 0x70 alloc, zeroes incl qword @+0x38
     (kind born 0), [+0x50]=15.0f bits 0x41700000, 0x10 holder ([holder]=chan),
     register 0x1408eca40 x2, ring append [owner+0x100]. D hash-insert refuted.
   0x1401ab5e0 audio_voice_channel_create_with_kind5: 0x58 alloc, [+0x3c]=5 stamp,
     name-string copies, divl ring loop, refill 0x1401a9940 (r8b=5), OpenAL tail
     alSourceStop/alGetError/alSourcei(0x1009/0x1007/0x1026)/alSourceQueueBuffers(1)/
     alSourcef/alSourcePlay (IAT fresh-decoded). D file-stream refuted (no fopen).
   0x1401acaa0 timed_section_set_item_and_tag: lock [ring+0x28] 0x14095e8d0/8f4 pair,
     imul $0x58 section stride, ensure 0x1408d8970, item+0x10 copy, [+0x38]=4,
     tag "Idle" @0x140b87ae8 @item+0x30. I _thread refuted (mutex only).
   0x1401acbd0 timed_section_set_item_tag_string: same lock pair, item+0x30 copy only,
     [+0x38]=len. I _thread refuted. 58 build sites.
   0x14020e550 static_string_lookup_or_copy: id*24 table 0x140d0a900 via 0x1401f7a20,
     [tbl+rbx+0x10]==0 -> 0x14017b4a0 copy; else len+memcpy. F localized refuted
     (verbatim static copy, no locale surface).
   0x14024a210 highlight_arrow::slot32_draw: vt 0x140b8bdb0 COL 0x140bda658 ->
     TD 0x140ccbc10 .?AUc_ui_element_highlight_arrow@@; slot +0x20. Unconditional
     scissor suspend (no this-byte gate), helper 0x1401df950, ring restore.
     C virtual_32 = same slot (byte offset), H retained. I _thread refuted.
   0x1408f3920 settings_int_get_set: int32 skeleton, gate byte [entry+0x498],
     find 0x1408da990 -> atoi 0x1409b7964 -> *field; create "%lld" @0x140ae2d18
     + insert 0x1408da900 + [ctx+0x40] list tail (twin @0x1408f3b80 full-read).
     A defaulted-enum refuted (plain int32*, caller-supplied default [rsp+0xe0]). */
/* s196: eight adjudication bodies (worker-H, scratch/objdump_*_s196.txt, scan_h196.txt,
   SHA d854d698...86e0 verified unchanged). COL method correction: MSVC TD name is an
   inline char array at TD+0x10 (NOT a pointer); pTD_RVA is at COL+12 (dwords:
   sig,off,cd,pTD,pCHD,pSelf). scan_h196 first pass misread TD+0x10 as a pointer;
   corrected decodes below are from the inline-string read (controls: char-editor and
   menu TDs reproduce).
   0x1401f7560 steam_callresult_job_submit(job, ring, cb, owner):
     [job]=cb @0x1401f758e, [job+8]=owner @0x1401f7591, init +0x48 via 0x1401f7160;
     singletons via SteamInternal_ContextInit IAT [0x140a97be8] over
     [0x140cc5690]/[0x140cc5660]/[0x140cc56c8]; submit vtable+0x00 @0x1401f7637 ->
     token [job+0x38] @0x1401f7639; token==-1 -> inline cb @0x1401f76e3-6fe;
     else optional ring walk (divl @0x1401f7660, vtable+0xa0 @0x1401f7687 gated
     [ring+0x1c]==0 @0x1401f7647), poll vtable+0x20 @0x1401f76a8; null -> cancel
     vtable+0x98 @0x1401f76d5 + token=-1 @0x1401f76db + inline path; success ->
     RegisterCallResult IAT [0x140a97bc8] @0x1401f776d, run fn 0x1401f7320 @[job+0x30].
     A ugc-query / C dir-enum / K ugc-tags REFUTED (no UGC-query or FS surface).
   0x140741cf0 scene_load_build_and_finalize(wrapper, mgr, arg, params):
     [rsp+0x20]=[params+0x4ec0] @0x140741d21 (use untraced); probe gated
     [params+0x220]!=0: "working"+"/scene.xml" -> 0x1401f0220 @0x140741dd9;
     flags [scene+0xbbbc0] from [0x140cfe3a8..ad]; rings 0x110/0x38/0x270 divl;
     !found arm: [scene+8]=4 + heavy-gated 5d6ab0/5d6f10/5887f0/58ef60 +
     INLINE wait {RunCallbacks IAT [0x140a97bb8]; Sleep IAT [0x140a971b8]}
     while [scene+0xbb550]!=-1 @0x140742078-9b; tail near/far by [params+0x1dc],
     [scene+0x4998]=[params+0x1e0], [wrapper+0xc0c]=[params+0x1e4], tiny.xml
     register @0x140742543. A/K thread-task REFUTED (direct E8, busy-wait inline).
   0x1407c3a90 mode_switch_ring228_append_builder(mode_obj, ...):
     head gates stack esi/ebx + 0x1401e5190 + [obj+0x108]==0x13; ring leg:
     factory 0x14038e320 @0x1407c3bfe, lea rbx=[rdi+0x228] @0x1407c3c30,
     grow 0x1408e2260 @0x1407c3c54, div slot @0x1407c3c6e, store @0x1407c3c74,
     0x1403739f0 @0x1407c3c91. Caller gate [rcx+0xe7c]==9 @0x1407f6c96.
     B vehicle-editor slot12 REFUTED (mode9 is caller gate, not slot).
   0x140821660 mission_editor_build_and_render: vt 0x140af1010 slot7/+0x38
     (qword @0x140af1048 sole), COL 0x140be6a60 -> TD .?AUc_game_state_mission_editor@@.
     Combined build+pass pdata 821660-824482: glViewport/clear/depth head,
     ctx988 ctor @0x140821844, planes via 0x140185d80+0x1402fa570 @0x140821d56/78,
     gated pushes 0x140830bc0 x10, submit 0x1406d4de0 x1 @0x140823964,
     dtor @0x14082441b. B render_slot_11 REFUTED (slot11=0x140829450).
   0x140831e60 c_game_state_character_editor::ctor: base vt 0x140b6ed18 ->
     leaf 0x140b1eba0 (COL 0x140bee9e8 -> TD inline name fresh); camera +0x20
     via 0x140194310, blend vt @+0x2a0, UI +0x2f0 via 0x1406a63d0, 3x -1
     matrix buffers via 0x140273780 x5. Sole caller alloc 0x938 @0x14084bbaa.
     H ::ctor vs B ::c_game_state_character_editor = spelling only.
   0x140840690 c_application_state_menu::virtual_56: vt 0x140b4da60 slot7/+0x38
     (qword @0x140b4da98 sole), COL 0x140bf4338 -> TD .?AUc_application_state_menu@@.
     Full menu slot: viewport/clear/depth/vcall [menu+0x2f0]/stack ctx988
     ctor/popuplate 0x1406cd0b0/submit 0x1406d4de0/blend/UI/dtor.
     B menu_background_render REFUTED as sufficient (leg 2 of 8).
   0x140175500 vec12_zero3: 12B zeroer (xor/[rcx]/[rcx+8]/ret=rcx), NO pdata
     (gap fn). E8 x544. B/E/H spelling-only dispute; validator risk noted.
   0x1409b379c msvcrt_rand_lcg: MSVC rand LCG 0x343fd/0x269ec3, (x>>16)&0x7fff.
     pdata 9b379c-9b37c5 exact. E8 x605. H specific retained, A generic OK. */
/* s197 adjudication blocks (CONFLICTS rows @0x1408ffe60, @0x140188bb0,
   @0x14017b2b0, @0x14084d380, @0x14084e2b0, @0x140839b20; bodies fresh this
   session, SHA d854d698...86e0; scratch/scan_h197.py/.txt + objdump_*_s197.txt).
   0x1408ffe60 settings_transform_double_compare_apply(entry, ctx, node, vec):
     mode dword [entry+0x20] (rcx): ==0 && byte[entry+0x24]==1 ->
       16-lane ucomisd vec[0..0x78] vs stack-prev [rsp+0x28]; equal -> ret
       (skip); diverge -> rcx=[entry+0x18], jmp 0x140192430.
     mode==1 -> rcx=[entry+0x10], rdx=vec, jmp 0x140188bb0.
     else ret. NO pdata entry (gap fn; E8 x10). Binary: mode1 arm is the
     stream-copy delegate; mode0 arm is compare-then-apply.
   0x140188bb0 stream_copy128_directional(stream, buf):
     if dword[stream+0x10] < 0x80 ret; dir byte[stream+0x14]==0 ->
     buf <- stream@[stream+8] (8 movups pairs, 0x80B); else stream <- buf;
     then qword[stream+8]-=0x80, dword[stream+0x10]-=0x80. NO pdata
     (gap fn; E8 x4 + E9 x3). Matrix use is caller context (0x8ffe60 mode1
     passes r9 0x80B transform); body is generic bulk-move.
   0x14017b2b0 flags_bit_test(flags, bit): dword bit test
     (1u << (bit&31)) & *flags != 0 via shl-cl + test + seta. NO pdata
     (gap fn; E8 x82). B/F/H spelling-only dispute.
   0x14084d380 game update dispatch: vt 0x140b104a0 slot+0x30 (byte-offset
     virtual_48 = index 6). A game_state_update_dispatch concurred; H
     virtual_48_or_update_dispatch retired (numbering conflation).
   0x14084e2b0 ring rotate: exit [cur.vt+0x20], new=[ring338+idx344+idx35c
     mod cap340]->[+0x350], enter [new.vt+0x18]; tail save+enqueue volumes
     gated [+0x358]!=0. C rotate_active_context_ring concurred complete;
     D audio form is tail-only.
   0x140839b20 splash slot2: vt 0x140b6c900+0x10 (byte virtual_16 = index
     slot2; same slot, numbering only). Never builds render-state. */
/* s198 adjudication blocks (CONFLICTS rows @0x14089c920/980/9c0/a10/a70/ad0/b10/bc0,
   @0x1406dd2de, @0x140721850, @0x14095c9f8, @0x140840800/850, @0x14084ea00; fresh
   bodies+census this session, SHA d854d698...86e0; scratch/scan_h198.py/.txt +
   objdump_*_s198.txt). All 13 are same-slot/same-body synonyms:
   c_application vt 0x140b18980 == mm_application vt 0x140b98360 (8 slots each,
   identical qwords): slot0/byte0 89cbc0->state+0x40, slot1/byte8 89cb10->+0x48,
   slot2/byte16 89cad0->+0x50, slot3/byte24 89ca70->+0x58, slot4/byte32 89ca10->+0x60,
   slot5/byte40 89c9c0->+0x68, slot6/byte48 89c980->+0x70, slot7/byte56 89c920->+0x78.
   Unified forwarder shape: mode=[app+0x9a50]-2<=1 ? [app+0x9a30] : [app+0x9a20];
   r8=app+8, r9=orig r8; tail/call [target.vt+forwarded]. C virtual_N = byte offset;
   H forward_slotXX = forwarded state slot; F slot15 (89c920) counts differently --
   own index from vt start is 7 on both vts fresh.
   0x1406dd2de: pdata frag chain 6d695c-6dd2de/6dd2de-6ddaa6/6ddaa6-6ddb97/6ddba0-6ddc15
   = ONE fn render_submit_pass @0x1406d4de0; chunk is interior (label only).
   0x140721850: vt 0x140b86750 slot0 (COL 0x140bf4aa0 -> .?AUc_editor_widget_move@@).
   0x14095c9f8: MSVC array-new ctor loop (E8 x103); ctor ptr deref [0x140a97c10] @95ca3b.
   Menu vt 0x140b4da60 slot9/byte72 840800 (+0xa0 fwd), slot10/byte80 840850 (+0xb8 fwd),
   both null-gated on [menu+0xbd8e0]. Game vt 0x140b104a0 slot10/byte80 84ea00:
   cde80-leg ([vt+0xb8]) + current-state leg ([[+0x350].vt+0x50]). */
/* s199 texture-parameter surface (fresh census this session; SHA d854d698...86e0;
   scratch/scan_h199 census inline + objdump_{68c3d0,68c890,3d0caller,890caller,paramwin_a,paramwin_b}_s199.txt).
   glTexParameteri IAT [0x140a976a8] FF15 x38 game: FBO gens 0x1401ae120 x13 + 0x1401ae810 x13
   (load-time, per-arm wrap/filter tables s126/s127), draw fns 0x14068c3d0 x4 + 0x14068c890 x4
   (PER-DRAW, below), texture_upload_to_gl 0x1401ad6d0 x3 (0x813d base-level + 0x2800/0x2801
   wrap consts), mipmapped gen 0x1401af3f0 x1. glTexParameterf IAT [0x140a97678] FF15 x9
   (upload x5 + mipmapped x4, load-time only, zero per-draw). glPixelStorei [0x140a97638] FF15 x5
   (upload x3 + mipmapped x2, load-time). glTexImage2D [0x140a97670] FF15 x13 (load-time).
   glCompressedTexImage2D GLEW [0x140ceb810] FF15 x1 (upload fmt3 arm, load-time).
   glTexSubImage2D [0x140a97628] FF15 x1 (cooldown, s75). glGenerateMipmap GLEW [0x140ce9700]
   FF15 x4 (upload, mipmapped gen, @0x1401af890, tile funnel @0x1406e24b0 pass-rate).
   Per-draw reset shape in the two additive draws: after BindTexture, always
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S 0x2800, GL_CLAMP_TO_EDGE 0x2600);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T 0x2801, GL_CLAMP_TO_EDGE 0x2600);
   i.e. pname/value are compile-time constants -- the call cannot change what a
   correctly-initialized texture already has, and texture_upload_to_gl sets wrap/
   filter from [tex+0x50]/[tex+0x54] codes at load. A "filter-state cache" for these
   two fns would only need to skip when the bound texture's params already match;
   the safe static fix is to hoist the pair to upload time (same clamp/linear values
   the upload arm writes for code 0) -- dynamic texture-kind occupancy decides
   whether any texture reaching these draws carries different params (all 8 sites
   here are unconditional, no tex-null or kind guard in 68c890; 68c3d0 guards only
   the whole bind/draw block on tex pointers @68c48a/496, not the param values).
   mesh_draw_additive_hud_two_texture_params @0x14068c3d0 (builder @0x14068c620,
     "graphics/shaders/additive_hud" @0x140afccb0): unit0 tex=[rsi+0x48], unit1 tex=[rdi+0x48].
   mesh_draw_additive_lava_two_texture_params @0x14068c890 (builder @0x14068ca46,
     "graphics/shaders/additive_lava" @0x140afcd00): unit0 param pair issued BEFORE its
     BindTexture @68c948 (applies to whatever was previously bound on unit0), repeated
     after bind @68c96c/982. */
/* s200 CONFLICTS adjudication block (fresh bodies this session; SHA d854d698...86e0;
   scratch/scan_h200.py/.txt + objdump_{777700,790850,7a2a80,84b0d0,851860,899650}_s200.txt).
   All six pending (H) CONFLICTS rows discharged: @0x140777700 (A/G glosses, H retained),
   @0x140790850 (B complete, H subset), @0x1407a2a80/@0x140899650 (spelling-only),
   @0x14084b0d0 (B structural, H render-leg retained), @0x140851860 (B/H same legs, H preferred).
   Misread traps recorded this session:
   - @0x1408519be is a CLEAR (NULL store with r15=xor-zero), not an install -- prior
     "replace fn" framing in SYMBOLS-H:267 already corrected, re-verified fresh.
   - Holder for 0x140790850 is sim+0x38 wrapper ([sim+0xce190]+0x38), NOT the serializer
     r15 holder; [r15+0xbce] here is a wrapper field, same offset different base (s113).
   - 0x1406d16c0 has exactly 2 E8 callers binary-wide (menu slot2 + game slot2 body
     @0x14084c688); 0x140898600 (pure zeroing render-state ctor) is called from both
     ctors (menu+0x570 @0x1408984a4, game+0xf238 @0x140899714) -- init deferred to slot2. */
struct pw_h_s200_holder_apply_packet_touched {
    uint8_t  f_049c;   /* 0x49c: packet byte case @0x140790928 */
    uint8_t  f_049d;   /* 0x49d: packet byte case @0x140790f04 */
    uint8_t  f_049f;   /* 0x49f: packet byte case @0x14079093a */
    uint8_t  f_04a0;   /* 0x4a0: packet byte case @0x140790ef2 */
    uint8_t  f_07d8;   /* 0x7d8: packet byte case @0x140790ad6 (adjacent to mode byte) */
    uint8_t  f_07d9;   /* 0x7d9: mode byte @0x140793416; 0 -> mode A (eb1=1/Sleep), 1 -> mode B */
    uint8_t  f_0a68;   /* 0xa68: toggle-if-equal @0x140793474-47e */
    uint8_t  f_0bce;   /* 0xbce: toggle-if-equal @0x140790f10-1a (H subset leg) */
    uint8_t  f_07e0[0x80]; /* 0x7e0: 128B struct copy via 0x1402e6e70 @0x14079342e */
    uint32_t f_0a58;   /* 0xa58..0xa64: four dwords from packet+0x280.. @0x140793433-468 */
};
struct pw_h_s200_game_detach_touched {
    void *f_ce178;     /* 0xce178: char-editor subobject; flags +0xe0c/+0xe10/+0xe11/+0xe12..e1a zeroed @0x14085188a-927 */
    void *f_ce188;     /* 0xce188: editor subobject; bytes +0xb92a0..a2,+0xb92a9 zeroed @0x140851935-959 */
    void *f_cde78;     /* 0xcde78: detach via [vt+0x70] @0x14085197f, [obj+0x1e]=0, NULL @0x14085198d */
    void *f_cde80;     /* 0xcde80: detach via [vt+0x80] @0x1408519ad, [obj+0x1e]=0, NULL @0x1408519be (CLEAR) */
    void *f_ce190;     /* 0xce190: sim*; +0x3010 gate @0x1408519cc, +0x1a58 mutex drain, +0x590/+0x598 detach-and-clear */
};
/* Slot2 body @0x14084b0d0 = slot2/byte+0x10 of c_application_state_game vt 0x140b104a0
   (qword @0x140b104b0 sole; COL 0x140bf4210 -> TD .?AUc_application_state_game@@).
   Ctor @0x140899650 stamps base vt 0x140afefd8 (mm_application_state) then leaf vt
   0x140b104a0; sole E8 @0x14089799d. Sim ctor @0x1407a2a80 stamps base vt 0x140b6ed18
   then leaf vt 0x140b1b778 (.?AUc_game_state_simulation@@); sole E8 @0x14084baa4. */

/* s201: texture-unit forwarded legs closed (worker-H, scratch/scan_h201.txt +
   objdump_{ae500,7b0cde,66e2f0,66e2f0_full,68e8b0,68e8b0_tail}_s201.txt; SHA
   d854d698...86e0 verified). texture_unit_to_gl_enum @0x1401adc90 unit domain
   is {0,1,2,3,4,5} at EVERY E8 site (129): imm/xor x124 (s161) + saved-enum
   x3 + sim-core esi=1 (@0x1407b0c7d mov $1,%esi -> @0x1407b0cde) + ae500
   edx=2/3 (dispatcher @0x1406d6c0b/c24) + bindunit edx=0 x2 (@0x1408019bd/
   @0x14084598d xor edx) + 66e2f0 lea[r8+4]=4 gated r8==0 (@0x14066e300-309;
   tile r12b=0, dispatcher bl in 0..3 loop) + 68e8b0 lea[rbx+1] counter
   1..5 (cmp $5 @0x14068e902). Helpers: texture_bind_active_unit 0x1401ad6a0
   (bind [tex+0x28]) / texture_unbind_active_unit 0x1401ae500 (bind 0) --
   same adc90+ActiveTexture head, opposite tails. 66e2f0 subview bind:
   r8d==0 -> unit4 unbind + adf90(-1); r8d!=0 -> FBO bind; common halved
   viewport tail. 68e8b0 multi-texture draw: unit0 + loop units 1..5 over
   ring {buckets+0,cap+8,head+0xc,count+0x10}, Uniform1i=ebx+1 per elem.
   Next session: the s201 dynamic items in PROGRESS-H s201 (exact next step). */
/* s202: sim-tick vs render chain separation (worker-H,
   scratch/scan_h202.txt + scan_h202b.txt +
   objdump_{7425a0_full,86cfa0_full,86a4c0_full,84cc80_full,74c470_full,
   832b30_full,86a_site1,86c_site,mega_ctxbuild_call,ctx_trav1,ctx_trav2,
   overlay_head}_s202.txt; SHA d854d698...86e0 verified).
   Graphics API surface (fresh pefile import census this session):
   11 DLLs; OPENGL32.dll x42 (IAT 0x140a975f0..0x140a97738) + GDI32.dll x10
   (SwapBuffers 0x140a97060). No d3d11/d3d12/dxgi/vulkan DLL, no
   DrawIndexed/Present/vkCmd string (s01 finding stands, re-verified).
   Tick chain (zero GL IAT sites in every body, fresh census):
     0x1408496c0 game thread -> 0x14084cc80 tick main
       -> 0x14086cfa0 network_session_tick (light, DAT_140cef64f==0)
          E8 x1 @0x14086d3fe -> 0x1407425a0 serializer
       -> 0x14086a4c0 game_state_fixed_step (heavy, flag!=0)
          E8 x2 @0x14086adff/0x14086b044 -> 0x1407425a0 serializer
   Serializer @0x1407425a0 (0x7053B, pdata single range): only GL-adjacent
   leg is gated traversal build (cmp [rbp+0x910],0 -> call 0x14074c470);
   otherwise sim/network/save/audio (OpenAL listener pair sole IAT sites).
   Render chain (the actual GL submission):
     0x14074c470 scene_traversal_context_build (E8 x1 sole, gated above)
       -> 0x1406be1b0 scene_render_traversal x2 (@0x14074cee2/@0x14074d9fa)
     0x140832b30 char-editor slot6 (logical owner; frag1 tail-jmp
       0x14073a500 @0x140832c7b, frag2 @0x140832c80 overlay body)
       casts/heads: glViewport/glEnable/glDepthMask + ctx788 ctor +
       0x1406be1b0 @0x140832e66 + 0x1406d4de0 @0x140832e96
     0x1406d4de0 render_submit_pass (E8 x6 sole: sim-core 0x1407b01a0 x2,
       editor 0x1407e0530, mission-editor 0x140821660, overlay-logical
       0x140832b30, menu 0x140840690) -- sole direct-GL head in submit is
       glStencilMask x7 + glClearStencil + glClear (fresh IAT census);
       draws go depth-2 via per-element submit (B census stands).
   Present: unchanged (GLFW [win+0x248] -> SwapBuffers tail @0x1400907bd;
   per-frame call @0x1408e1109, s100/s154 stand). No D3D/Vulkan present
   path exists anywhere in the binary. */
struct pw_h_s202_tick_chain_touched {
    void *f_sim;        /* +0x38 holder wrapper passed as serializer rcx leg */
    uint8_t f_gate;     /* [rbp+0x910] in serializer: gates ctxbuild call */
    uint32_t f_r8d;     /* serializer arg3: 3 or [gate+0x58] gated [sim+0x1afb]==0 */
};
/* s203: audit-pending gl* data slots + non-H render-lane CONFLICTS rows
   (worker-H, scratch/scan_h203.txt + scan_h203b.py +
   objdump_{6d0c20,6cd040,6e8220,6be1b0_head,6d4de0_head,6de000_head,
   6d3860_head,832c80}_s203.txt; SHA d854d698...86e0 verified).
   Data slots (NOT functions; _IAT_thread/_GLEW_thread suffixes refuted):
     glTexSubImage2D   IAT 0x140a97628  FF15 x1 @0x14020f823 (cooldown update)
     glTexImage2D      IAT 0x140a97670  FF15 x13 (ae120 x4, ae810 x4,
                       ad6d0 x3, af3f0 x1, 20f760 x1)
     glTexParameteri   IAT 0x140a976a8  FF15/FF25 x38 (ae120 x13, ae810 x13,
                       68c3d0 x4, 68c890 x4, ad6d0 x3, af3f0 x1)
     __glewGenerateMipmap GLEW 0x140ce9700 FF15 x3 + FF25 x1 (ad6d0, af3f0,
                       af890 tail-jmp, tile funnel 6e24b0)
   Render-lane entries adjudicated (all E8 sole-caller censused fresh):
     0x1406be1b0 scene_render_traversal (B concurred; E8 x4)
     0x1406d4de0 render_submit_pass (B/H agreed; E8 x6 sole)
     0x1406de000 render_submit_draw_with_program_state / B per-element
       submit synonym (E8 x3 sole, all in 6d4de0)
     0x1406d3860 simulation_camera_render_prepare (B/H; J cull-prepass
       synonym; E8 x2 sole in sim core)
     0x1406d0c20 render_entry_child_batch_dispatch (push dispatcher;
       B 'count' refuted as sufficient; E8 x31 in traversal span)
     0x1406cd040 draw_temp_struct_zero_init (B concurred; 0x98B zeroer;
       E8 x2 sole)
     0x1406e8220 render_gadget_mesh_draw_list_walk (J concurred;
       compose+ring168-push walker; C ui-draw form refuted; E8 x2 sole
       in 6e19e0 tile build)
     0x140832c80 slot7 overlay frag (B render_scene_overlay concurred
       as body form; DISTINCT vt slot7 entry, cf. slot6 832b30)
   Char-editor vt 0x140b1eba0 fresh slots: slot6/+0x30=0x140832b30,
   slot7/+0x38=0x140832c80 (qword @0x140b1ebd8). slot7 enters frag2
   directly; slot6 tail-forwards 0x14073a500 into the same region. */
struct pw_h_s203_touched {
    void *f_data_slot;   /* IAT/GLEW gl* pointer slots above (data, not fn) */
    uint8_t f_gate;      /* [rbp+0x910] serializer gate (unchanged, s202) */
};

/* s204: duplicate ring378 walk corroboration + throwing operator new
   (worker-H, scratch/scan_h204.txt + objdump_{6de000,6796c0,92b630,1e7ec0,simalloc}_s204.txt;
   SHA d854d698...86e0 verified). funnel @0x1406de000 blocks 4/5 are the
   same walk: header {buckets@+0x378, cap@+0x380, head@+0x384, count@+0x388}
   stride 0xe0, program slot [r13+0x2530], uniform slot [r13+0x2548],
   draw desc [r13+0x2528]; B4 loop @0x1406de5d3-0x1406de6b9 and B5 loop
   @0x1406de763-0x1406de849 are instruction-identical modulo branch targets
   and rip displacements (56 insns each, first-party diff). B2/B3 distinct
   rings 330 (0xd8) / 348 (0xe0) share slot [r13+0x2568] -- batching only.
   operator_new_throwing @0x14095ca68: malloc-retry loop, NO zero-fill;
   c_game_state_simulation 0x3f00 alloc @0x14084ba69 therefore births
   heap residue in ctor-unwritten controller bytes. */
struct pw_h_s204_ring378_header {
    void *buckets;       /* +0x378 */
    uint32_t cap;        /* +0x380 (divisor in both walks) */
    uint32_t head;       /* +0x384 */
    uint32_t count;      /* +0x388 */
    /* stride 0xe0, elem AABB @+0x90, mode bytes @+0xc0/+0xc1/+0xc2 */
};

/* s205: frustum core + funnel ring-push producers adjudication
   (worker-H, scratch/scan_h205.txt + objdump_{185d80,186ab0,2fa570_full,2fa570_head,6df180,ring318,ring348,ring378,ring390,ring360,8b03f0}_s205.txt;
   SHA d854d698...86e0 verified, 26482 pdata ranges).
   Plane record (0x18 stride): {double d @+0x00, float n[3] @+0x08/+0x0c/+0x10};
   default via plane_vec4_init_default @0x140185d80 (gap micro-fn, no pdata):
   [rcx]=0, [rcx+8]=1.0f bits, [rcx+0x10]=0 -- plane0 seed before
   camera_compute_frustum_planes @0x1402fa570 fills all six (normalize x6).
   Test plane_vs_aabb_outside_test @0x140186ab0: AABB {6 doubles min@+0/+8/+0x10
   max@+0x18/+0x20/+0x28} vs one plane; ret (d > dot) = fully outside.
   Push producers (all: grow max(2cap,0x20), div slot, init 0x1408b03f0
   [word $1 @+0xc0], matrices via 0x140179da0 x2, AABB @+0x90):
     ring318 @0x140673080 hdr+0x318 stride 0xc8 grow200 c1/c2 from stack
     ring348 @0x1406732a0 hdr+0x348 stride 0xe0 grow224 c1=c2=0 (movw)
     ring378 @0x1406734e0 hdr+0x378 stride 0xe0 grow224 c1/c2 from stack
     ring390 @0x140673750 hdr+0x390 stride 0xc8 grow200 c1=c2=0 (movb)
     ring360 @0x140673920 hdr+0x360 stride 0xc8 grow200 c1 from stack, no c2
   Ring header {buckets@+0, cap@+8, head@+0xc, count@+0x10} relative to hdr. */
struct pw_h_s205_plane18 {
    double d;          /* +0x00 */
    float n[3];        /* +0x08/+0x0c/+0x10 */
};
struct pw_h_s205_ring_header {
    void *buckets;     /* +0x00 */
    uint32_t cap;      /* +0x08 */
    uint32_t head;     /* +0x0c (loaded only in pushers) */
    uint32_t count;    /* +0x10 */
};

/* s206: tile/context + texture-load + program/link + keymap adjudications
   (worker-H, scratch/scan_h206.txt + objdump_{6e19e0,1b2530,1b0250,91740,
   1b1510,6e19e0_caller,91740_caller}_s206.txt; SHA d854d698...86e0 verified,
   26482 pdata ranges). Tile build @0x1406e19e0: pdata 6e19e0-6e24a5;
   head=UI batch (matrix 0x80B copy to [r13+0x5e8], divl x9, elem gates
   +0x228/+0x214/+0x104), tail=frustum (planes@stack +0x100 stride 0x18,
   AABB via 0x140185020 x4, ring168 push 0x140671b40 x4). Texture load
   @0x1401b2530: key {type@[-0x28], name@[-0x20], flags@[-0x10], a5@[-0xc],
   a6@[-0x8]} -> find_or_create @0x1401b1510 (probe 2 chains, node 0x68,
   key@[node+0x38], refcount@[node+8], insert 0x1401ad130). Program
   @0x1401b0250: vt+0x08 @0x140b14750; stages g(0x8dd9)->[this+0x44] gated,
   v(0x8b31)->[this+0x48], f(0x8b30)->[this+0x4c], prog->[this+0x50];
   strings .glslg/.glslv/.glslf @0x140b87bf8/bd4/c48. Keymap @0x140091740:
   tables 0x140cee5c8 (0x400w) + 0x140cee9c8 (0x2baw), inverse i<0x200. */
struct pw_h_s206_tex_key {
    int32_t type;      /* [-0x28] = edx */
    void *name;        /* [-0x20] tempB str16 ptr */
    int32_t flags;     /* [-0x10] = r9d */
    int32_t arg5;      /* [-0x0c] */
    int32_t arg6;      /* [-0x08] */
};
struct pw_h_s206_tex_node {
    void *vt;          /* +0x00 (stashed twice in ctor) */
    int32_t refcnt;    /* +0x08 (incl on hit @0x1401b16af) */
    /* +0x38 key copy: type@+0x00, name@+0x08, len@+0x10, flags@+0x18, a5@+0x1c, a6@+0x20 */
    int32_t f60;       /* +0x60 = 1 */
    int32_t f64;       /* +0x64 = 1 */
};

/* s207: video-apply alt + inner-init/swap adjudications
   (worker-H, scratch/scan_h207.txt + objdump_{6f3d40,897330,6fe940,89c690,
   6f3870}_s207.txt; SHA d854d698...86e0 verified, 26482 pdata ranges).
   Video alt @0x1406f3d40: pdata 6f3d40-6f4066; settings arg r9/r14 block
   @+0x1c8 (0x40B), tail ints +0x1f4/+0x1f8/+0x1fc, vsync bit1 @+0x1c8;
   owner arg rcx/rbx live block @+0x120..0x160; app rdx/r15 win @+0xda0.
   Window arm mode==0 windowed / ==1 fullscreen; vsync tail via
   TlsGetValue IAT 0x140a97498 + slot+0x250; exit stamp 0x46 @+0x84/88/8c.
   Inner-init @0x140897330: pdata 897330-8974ef (447b); inner rcx/rdi,
   app rdx/rsi; win @[app+0xda0], viewport @[app+0x8f0/+0x8f4];
   states @[inner+0x9a20/+0x9a30] (factories slot+0x80/+0x78, slot0
   deletes, slot+0x10 init); tail-jmp tick 0x140174d60 @0x1408974ea. */
struct pw_h_s207_video_block {
    uint8_t  head[0x40];     /* +0x00 (bit1 of +0x00 = vsync, from settings+0x1c8) */
    /* +0x2c tail ints (settings+0x1f4/+0x1f8/+0x1fc = block+0x2c/+0x30/+0x34) */
    int32_t  w;              /* block+0x2c */
    int32_t  h;              /* block+0x30 */
    int32_t  mode;           /* block+0x34 (0 windowed, 1 fullscreen) */
    /* settings-view extras: +0x84/+0x88/+0x8c exit stamp 0x46 @0x1406f4037-54 */
};

/* s208: ring228/ring270/quad85 push fns + shader define-pair + basic-color
   + foliage-instanced load + geometry factory adjudications
   (worker-H, scratch/objdump_{674370,674870,6755a0,afe60,b1460,bb1a0,
   67f140,b2d10}_s208.txt + scan_h208.txt; SHA d854d698...86e0 verified,
   26482 pdata ranges). Push headers: ring228 {array@+0x228,cap@+0x230,
   head@+0x234,count@+0x238} stride 0xe8 (div by r10d=cap);
   ring270 {array@+0x270,cap@+0x278,head@+0x27c,count@+0x280} stride 0xe8
   (div by r9d=cap); quad85 {array@+0x450,cap@+0x458,head@+0x45c,
   count@+0x460} stride 0x80 (shl 7, div by r8d=cap). Define pair
   @0x1401afe60: out {str@+0x00/+len@+0x08, str@+0x10/+len@+0x18} copied
   from two sources with guarded frees. Finalise @0x1401b1460: len-gated
   copies into out+0x00 and out+0x10 fields. Basic-color init
   @0x1401bb1a0: prog->[holder+8], attribs @+0x460 stride-16, uniforms
   @+0x58 stride-16. Foliage load @0x14067f140: prog->[slot+8], defines
   VELOCITY_ENABLED->[slot+0x98], CLIP_PLANE/WIND_ANIMATION via 1b0150/
   1b0050. Geometry factory @0x1401b2d10: 0x68 alloc zeroed, base vt
   0x140b5b2c8 then geometry vt 0x140b16ac0, refcount@[obj+8], insert
   pool+0x180 via 0x1401ad130. */
struct pw_h_s208_ring_e8_header {
    void *array;      /* +0x00 */
    int32_t cap;      /* +0x08 (divisor) */
    int32_t head;     /* +0x0c (loaded only in push fns) */
    int32_t count;    /* +0x10 */
};
struct pw_h_s208_define_pair {
    void *name_ptr;   /* +0x00 */
    int32_t name_len; /* +0x08 */
    void *value_ptr;  /* +0x10 */
    int32_t value_len;/* +0x18 */
};

/* s209: video-dispatch-by-mode + text-rebuild-into-existing + app-forward cluster
   (worker-H, scratch/objdump_{6fe940_full,1ba990,89c900}_s209.txt +
   scan_h209.txt; SHA d854d698...86e0 verified, 26482 pdata ranges).
   Dispatcher @0x1406fe940: mode=[owner+0x60] {0,1,2,3,4} over settings
   blocks [owner+0xc0/+0xc8/+0xd0/+0xd8]; modes write settings, no tab.
   Text rebuild @0x1401ba990: caller geom r8 {buf@+0x00,cap@+0x08,
   buf2@+0x10,cap2@+0x18,counts@+0x20/+0x24}; 3-stage scan/lines/quads.
   Forward cluster @0x14089c9xx: app {stateA@[app+0x9a20], stateB@
   [app+0x9a30], mode@[app+0x9a50]}; own vt slots +0x00..+0x38 forward
   to target vt +0x40..+0x78 (fwd40 tail-jmp, fwd70 tail-jmp).
*/
struct pw_h_s209_text_geom {
    void *buf_a;      /* +0x00 (count*0x18 bytes) */
    int32_t cap_a;    /* +0x08 */
    void *buf_b;      /* +0x10 (count*12 bytes) */
    int32_t cap_b;    /* +0x18 */
    int32_t cnt_a;    /* +0x20 (count*4 stored) */
    int32_t cnt_b;    /* +0x24 */
};
struct pw_h_s209_app_forward {
    void *state_a;    /* +0x9a20 (mode other) */
    void *state_b;    /* +0x9a30 (mode 2/3) */
    int32_t mode;     /* +0x9a50 */
};

/* s210: sim key-dispatch / F2 handler / widget-move ctor / program-key-create
   adjudications (worker-H, scratch/objdump_{7b2ed0,7b2110,7cc910,1b16c0}_s210.txt
   + scan_h210.txt; SHA d854d698...86e0 verified, 26482 pdata ranges).
   Sim vt 0x140b1b778 (COL 0x140bee530 -> .?AUc_game_state_simulation@@):
   slot9/byte+0x48=0x1407b2110, slot15/byte+0x78=0x1407b2ed0 (fresh qword decodes).
   Key dispatch @0x1407b2ed0: singleton-pair mask (0x14021abb0) -> filters
   0x1401e4f40(sim+0x1b20)/0x1406b0080(sim+0x2b18) -> push87 arm (ring sim+0x1fb0)
   / 0x1406aeed0 arm / clear [sim+0x3c30] / fallthrough 0x14092cdf0(sim).
   F2 handler @0x1407b2110: tries [sim+0x25b0]vt+0x50, [sim+0x1d00]vt+0xa0 -> ret1;
   else fallback 0x14092bf50, 0x62->byte[sim+0x1b09], 0x31+F2 toggle [sim+0x3b50]
   (0<->1 only) + prompt arms (strings @0x140b0f770/798/7d8).
   Widget ctor @0x1407cc910: vt 0x140b86750 (.?AUc_editor_widget_move@@) slot0=
   0x140721850; subobjs mm_material 0x140b86410 + c_material_selection_widget
   0xb8ec68 @[this+0x20]; max disp +0x1c4; NO +0x9c98 stores (those live in caller
   fn 0x1407cbae0 tail @0x1407cc895-904).
   Program create @0x1401b16c0: 0x5b0 alloc, vt 0xb5b2c8->0xb14748
   (.?AUmm_resource_program@@); key {type@[rdi],bytes@[rdi+8],len@[rdi+0x10]} ->
   [obj+0x28] type / +0x30.. string; spawn 0x14095c9f8 @obj+0x4e8; insert 0x1401ad130. */
struct pw_h_s210_program_key {
    int32_t type;      /* +0x00 (@[rdi] -> [obj+0x28]) */
    void *bytes;       /* +0x08 (@[rdi+8] -> string body) */
    int32_t len;       /* +0x10 (@[rdi+0x10] -> [obj+0x38]) */
};
struct pw_h_s210_widget_move {
    void *vt;          /* +0x00 = 0x140b86750 */
    float f10;         /* +0x10 = 1.0f */
    uint8_t b1b;       /* +0x1b = 0 */
    /* +0x20 mm_material then c_material_selection_widget subobject stamps;
       +0xf0/+0x118/+0x140/+0x168 = 1.0 doubles; zero band +0xf8..+0x1c0 */
};

/* s211: create-window / key-table / slot-vec3 / thumbnail / settings-compare /
   float-get-set / GLEW-slot adjudications (worker-H, scratch/objdump_97170{,_tail},
   objdump_{213e30_head,213e30_full,2f1a10,2f1ce0,6038a0,6fdc00,6fdc00_caller,
   8f3de0,97170_caller,glew_loaders}_s211.txt + scan_h211.txt; SHA d854d698...86e0
   verified, 26482 pdata ranges).
   Create-window @0x140097170: w@ecx,h@edx,title@r8->cfg+8 "Stormworks" default,
   share@r9->[win+0x40]; hint block ced688..(6x loop); alloc 0x390 win
   {next@cede a60, w@+0x28,h@+0x2c,title@..., flags 0x34001@+0x74}.
   Key-table @0x140213e30: entries 0x58 stride, name str16@+0x00, defaults
   +0x08/+0x0c..., spawn 0x14095c9f8 header; 88x lookup 0x14020e550.
   Slot vec3 @0x1402f1a10 (label, no pdata): idx@[rcx]<=0x39 dispatch byte
   @2f1ca0/dword @2f1c38 -> int triple @rdx; float twin @0x1402f1ce0.
   Thumbnail @0x1406038a0: name-score bits (+1 env/+2 mission/+4 vehicle/
   +8 micro/+16 language/+0x20 mod) -> template_*.png under graphics/;
   tex w@[r12+0x60] h@[r12+0x64] words; const 0xff20160f fill; 512 blend.
   Settings compare @0x1406fdc00: mode@[rcx+0x60] {0:15-dword+5-float,
   1:5-float /100 abs>0.001, 2:0x1406f5870, 3:0x1406f7750}; ret1=modified.
   Float get-set @0x1408f3de0: ctx@[rdx] chain+0x30, flag@[rcx+0x498],
   key@r8, field@r9; "%f" @ae2218 format+trim in SET arm.
   GLEW slots @cede 6da0/7030/71b8/71d0: single loader stores (aa1418/
   aa1648/aa1758/aa1770 names); call counts 93/168/260/206 (fresh). */
struct pw_h_s211_window_cfg {
    int32_t w;        /* cfg+0x00 (@[rbp-0x50]) */
    int32_t h;        /* cfg+0x04 */
    const char *title;/* cfg+0x08 ("Stormworks" @b88c18 default) */
    void *share;      /* [win+0x40] */
    /* hint block: ced688/698/6a8/6b8 + ced6d0 loop (6 iters) + ceda20/10/40/30 */
};
struct pw_h_s211_key_entry {
    void *name_ptr;   /* +0x00 (str16 key name) */
    int32_t name_len; /* +0x08 */
    int32_t def_a;    /* +0x0c */
    int32_t def_b;    /* +0x10 */
    /* stride 0x58; entry0 action_axis_ui_navigate_x, ... */
};
struct pw_h_s211_settings_cmp {
    uint8_t gate;     /* +0x5c ([rcx+0x5c]==0 -> ret0) */
    int32_t mode;     /* +0x60 {0,1,2,3} */
    void *block0;     /* +0xc0 live block (mode0 walk +0x120..+0x154) */
    void *block2;     /* +0xd0 (mode2 -> 0x1406f5870) */
    void *block3;     /* +0xd8 (mode3 -> 0x1406f7750) */
};

/* s212: nine divergent-base I-pair adjudications (worker-H, scratch/objdump_{
   90740,907d0,483d20,68a590,68c3d0,68c890,6901b0,6e24b0,71f9f0}_s212.txt +
   scan_h212.txt; SHA d854d698...86e0 verified, 26482 pdata ranges; pefile
   floats 1/60 @bb3e0c, 255.0 @bb4c74, 32767.0 @bb4d94, -pi/2 @bb51c4,
   +pi/2 @bb44f8, -pi @bb5328, mesh str @b07088 all fresh-verified).
   Swap @90740: win {ctx@+0x40, HDC@+0x270, interval@+0x280}; interval
   @907d0: TLS win via [0x140cee510] -> [win+0x280], tail [cef488].
   Polygon @483d20: mode@[this+0x944] {0,1,2}; ring @+0x738/+0x740/+0x744.
   Spot @68a590: desc holders +0x20..+0xa8, acc [0x140cfe3c4] +=1/60.
   Mesh draws @68c3d0 (stride 0x18, 3 attribs) / @68c890 (stride 0x14,
   2 attribs): colour /255.0, TexParameteri 0x2800/0x2801=0x2600.
   Jitter @6901b0: toggle [0x140cc56a8], counter [0x140cfe3a0],
   rand/32767.0 -> [desc+0x50], parity Uniform1f.
   Tile @6e24b0: 14x UseProgram inline, 4x enable loops, 0 funnel calls.
   Angle @71f9f0: dst 0x1f4 {+0x10 mesh, +0x28 desc, +0x19c=0 gate}. */
struct pw_h_s212_swap_win {
    void *ctx;      /* +0x40 (0 = dummy-ctx path) */
    void *hdc;      /* +0x270 (SwapBuffers arg) */
    int32_t interval; /* +0x280 */
};
struct pw_h_s212_jitter_desc {
    float jitter;   /* +0x50 (rand/32767.0f [0x140bb4d94], refresh calls only) */
    /* toggle byte [0x140cc56a8]; counter [0x140cfe3a0] pre-inc parity */
};
struct pw_h_s212_angle_block {
    void *mesh_out; /* +0x10 (0x14020f8a0 dst) */
    void *desc_loc; /* +0x28 (0x140678940) */
    float m11c;     /* +0x11c sin(-pi/2) */
    uint64_t gate;  /* +0x19c = 0 */
    /* extent 0x1f4; stride texel consts per s95/s165 stand */
};

/* s213: eight I-pair adjudications (worker-H, scratch/objdump_{678e60,6deae0,
   719bc0,1be160,67f9e0,1afbf0}_s213.txt + loaders + scan_h213.txt; SHA
   d854d698...86e0 verified, 26482 pdata ranges; pefile IAT names
   glEnable @a97700 / glDisable @a97648 / glGetError @a97610 /
   wglGetProcAddress @a975f8 fresh-verified; strings glBindBuffer
   @aa1200 / glActiveTexture @aa09d8 fresh-verified).
   Unbind @678e60: loop i < [prog+0x4e0] over [prog+0x468] entries.
   Gaussian @6deae0: slots {+0x1348,+0x1398,+0x13e8,+0x1438} + state+0x2850;
   clearA r12b?0x4100:0x4000, clearB 0x4000.
   Cam ctor @719bc0: extent 0xd1c; levels +0x328/+0x5a8/+0x828/+0xaa8
   (stride 0x280); +0x19c 4B hole unwritten (heap residue).
   Toggle @1be160: ecx 0x8037 POLYGON_OFFSET_FILL (sibling 1be110 0xBE2 BLEND).
   Fish @67f9e0: "instance_data" @af96b8 per-draw resolve; 1000-chunk loop.
   Geom @1afbf0: vtx {data@+0x28, ids@+0x60/@+0x64, dims +0x48..0x5c},
   idx {data@+0x38, count@+0x50, 2B/elem}; usage 0x88e4 STATIC. */
struct pw_h_s213_geom {
    void *vertex_data;  /* +0x28 ([+0x30] staging flag) */
    void *index_data;   /* +0x38 */
    uint32_t vcount;    /* +0x48 */
    uint32_t vstride;   /* +0x4c (bytes) */
    uint32_t icount;    /* +0x50 (2B/elem) */
    uint32_t vcount_mirror; /* +0x54 */
    uint32_t vstride_mirror; /* +0x58 */
    uint32_t icount_mirror; /* +0x5c */
    uint32_t vtx_id;    /* +0x60 (ARRAY_BUFFER object) */
    uint32_t idx_id;    /* +0x64 (ELEMENT_ARRAY_BUFFER object) */
};
struct pw_h_s213_gaussian_slots {
    /* desc slots state-relative: +0x13e8/+0x1348 (sub-pass A),
       +0x1438/+0x1398 (sub-pass B); shared arg state+0x2850 */
};

/* --- s214 append (bulk I-pair adjudication batch, defined fresh) --- */
struct pw_h_s214_ocean_ring_desc {
    /* state+0x320 ocean descriptor consumed by render_ocean_and_ring_draw_pass;
       +0x2c00 area: byte @+0x2c08 gate (cmp %bl); ring header stride 0x90,
       elem+0x80 visible byte */
};
struct pw_h_s214_downsample_desc {
    /* state+0x1e30 downsample program res (desc base +0x1e28);
       +0x1e48 matrix holder, +0x1e50 int holder, +0x1e58 vec2 holder */
};
struct pw_h_s214_cam_cfg_apply {
    /* ctrl+0x80.. matrix band; ctrl+0x200 dword; ctrl+0x188..0x198 tail dwords;
       ctrl+0x1a0..0x1a7 mode bytes from cfg+0x108..0x10f */
};
struct pw_h_s214_dwm_ptrs {
    /* .data proc ptrs: +0x400 DwmIsCompositionEnabled, +0x408 DwmFlush,
       +0x410 DwmEnableBlurBehindWindow (resolver stores @0x140091662/67d/698) */
};

/* --- s215 append (bulk I-pair adjudication batch, defined fresh) --- */
struct pw_h_s215_gaussian_desc {
    /* gaussian descriptor (rcx): +0x08 program holder ([[desc+8]+0x50] UseProgram);
       +0x10/+0x18 attrib-loc holders (idx 3/2); +0x20 matrix holder;
       +0x28/+0x30 int holders (0/1, second gated); +0x38/+0x40 float holders;
       +0x48 byte second-texture/unit1 gate */
};
struct pw_h_s215_debug_ring {
    /* gl_debug singleton ring @0x140d066a8: +0x00 buckets (u32*),
       +0x08 cap, +0x0c start, +0x10 count; TLS guard @0x140d1c8c8 */
};
struct pw_h_s215_camera_key_bytes {
    /* ctrl key bytes: +0x314..+0x317 (ungated pairs), +0x318..+0x320
       (gated on ctrl+0x1a4/+0x1a5); mode bytes +0x1a0..+0x1a7 */
};
struct pw_h_s215_holder_cfg {
    /* holder cfg block +0xac0..+0xbdf: identity doubles @+0xac0..,
       +0xbc4 FLT_MAX seed, +0xbc8 word / +0xbca byte, +0xbcd setne byte,
       +0xbe0 mirror byte; gates [state+0x2408], [[state+0x2100]+0x718] */
};
struct pw_h_s215_program_vt {
    /* mm_resource_program vt 0x140b14748: +0x00 destroy 0x1401b1310,
       +0x08 create_and_link 0x1401b0250, +0x10 delete_gl 0x1401b0700,
       +0x18 reload_with_lock 0x1401b0640; object size 0x5b0;
       vec[+0x598/+0x580/+0x568] via 0x1408c74c0, vec[+0x4e8] via 0x14095c928,
       str[+0x30] (bytes@+0x30? len@+0x38) */
};

/* --- s216 append (bulk I-pair adjudication batch, defined fresh) --- */
struct pw_h_s216_target_img {
    /* target image object (rcx/rbx): +0x00 texture id (GenTextures out),
       +0x04 format-key dword (switch: 1..10 plain @1ae120-class,
       4..10 mipmapped @1af3f0-class), +0x08 base/filter field
       (TexParameteri 0x813d value: 0 plain / [this+8] mipmapped) */
};
struct pw_h_s216_program_handles {
    /* mm_resource_program handles: +0x40 geometry-present byte,
       +0x44 geometry shader, +0x48 vertex shader, +0x4c fragment shader,
       +0x50 program object; vt 0x140b14748 slots +0x00/+0x08/+0x10/+0x18 */
};
struct pw_h_s216_instance_buffer {
    /* mm_resource_buffer instance/type object: +0x28 cached count,
       +0x2c buffer id, +0x30 data ptr, +0x38 count, +0x3c stride;
       target 0x8a11, usage 0x88e4; shared slot+0x08 bodies via
       vts 0x140b07a00 / 0x140b6a698 */
};

/* --- s217 append (bulk I-pair adjudication batch, defined fresh) --- */
struct pw_h_s217_dwm_ptrs {
    /* .data DWM proc ptrs resolved at 0x140091662/67d/698:
       [0x140cef400] DwmIsCompositionEnabled, [0x140cef408] DwmFlush,
       [0x140cef410] DwmEnableBlurBehindWindow; module [0x140cef3f8] */
};
struct pw_h_s217_scissor_ring {
    /* scissor ring globals: [0x140cefe28] ptr, [0x140cefe30] cap,
       [0x140cefe34] head, [0x140cefe38] count; entry stride 0x10
       (x,y,w,h dwords); saved enable byte [0x140cc3274] */
};
struct pw_h_s217_scissor_snapshot {
    /* snapshot out object (rcx/rbx): +0x00 ring ptr, +0x08 cap,
       +0x0c head, +0x10 count, +0x18 saved enable byte (@0x140242af1) */
};
struct pw_h_s217_legacy_spokes {
    /* legacy draw obj: +0x90 gate byte (cmp @0x1404824f7);
       slot floats at aabb_base+0x98+i*4 (i<0x3a, @0x1404826a8) */
};
/* --- s218 append (bulk I-pair adjudication batch, defined fresh) --- */
struct pw_h_s218_target_obj {
    /* mm_resource_target object (rcx/rbx): +0x28 framebuffer id,
       +0x2c width, +0x30 height, +0x54 format-key dword (==3 depth-class
       gate in slot20); multisample sibling adds +0x48 renderbuffer ptr,
       +0x4c depth-rb flag, +0x54 samples flag */
};
struct pw_h_s218_renderbuffer_obj {
    /* renderbuffer descriptor (rb_rcx_rbx): +0x00 renderbuffer id
       (GenRenderbuffers out), +0x04 storage-key dword
       (1=0x88f0 depth+stencil / 2=0x881a / 3=0x1908 / 4=0x8814 multisample
       per switch @0x1401af100-117) */
};
struct pw_h_s218_swap_ctrl {
    /* GLFW WGL swap-control state: [0x140cef488] wglSwapIntervalEXT proc
       ptr (resolved @0x140090b93), [0x140cef4b0] EXT-present dword
       (written @0x140090e78, gated @0x140090836); dead GLEW twin
       [0x140ceb7e0] loader-only */
};
struct pw_h_s218_camera_bank {
    /* camera_controller level bank (r8): +0x68/+0x70 translation doubles,
       +0x78 third translation, +0x278 blend copy; ctrl fields +0x1a0..
       +0x1a7 mode bytes, +0x1c4 dword, +0x1e0/+0x1e8/+0x1f0 freefly pos,
       +0x214 float scale; consts [0x140bb5318]=-40.0, [0x140bb50b0]=-1.0f */
};
/* --- s219 append (bulk I-pair adjudication batch, defined fresh) --- */
struct pw_h_s219_debug_ring {
    /* GL debug dedup singleton ring @0x140d066a8 (accessor
       gl_debug_dedup_ring_singleton @0x1401bd290):
       +0x00 buckets ptr, +0x08 cap qword, +0x10 count dword
       (+0x0c start dword packed in cap+start qword per s138 layout);
       TLS guard dword @0x140d1c8c8 (slot 4 via gs:0x58), init
       zeroes +0x00/+0x08/+0x10, atexit leaf @0x140a959f0 */
};
struct pw_h_s219_ring3a8_draw {
    /* ring-0x3a8 element (mesh_draw_ring3a8_single_attrib @0x14092b380
       caller @0x1406d657c-65d5): +0x00 holder ptr (-> +0x08 geometry),
       +0x08 id (r8d), +0x0c count (r9d, 0=[geo+0x5c] fallback),
       +0x10/+0x50 matrices, +0xc0 prepare flag byte; geometry object:
       +0x5c count, +0x60 ARRAY buffer id, +0x64 ELEMENT buffer id */
};
struct pw_h_s219_glew_zero_slots {
    /* data slots adjudicated s219 (all loader-store-only / IAT):
       __glewBufferSubData @0x140cec368 (9 FF15 sites),
       __glewUnmapBuffer @0x140cec4f0 (4 FF15 sites, PLY export),
       __glewGenVertexArrays @0x140ceb1e0 (1 FF15 site, startup),
       __glewVertexAttrib1d @0x140ce7210 (0 sites, 36-name family head),
       __glewVertexAttribIPointer @0x140ce7b80 (0 sites),
       glGetString IAT @0x140a97620 (5 FF15 sites, init-rate) */
};
/* --- s220 append (bulk I-pair adjudication batch, defined fresh) --- */
struct pw_h_mm_resource_program_vtable {
    /* mm_resource_program vt @0x140b14748 (COL ptr [vt-8]=0x140be8048):
       +0x00 destroy_program 0x1401b1310 (scalar-deleting wrapper:
       dtor_body 0x1401b1350 then sized-free 0x5b0 when flags&1),
       +0x08 create_and_link 0x1401b0250, +0x10 delete_gl_program
       0x1401b0700, +0x18 reload_with_lock 0x1401b0640 */
    void *slot0_destroy_program;
    void *slot08_create_and_link;
    void *slot10_delete_gl_program;
    void *slot18_reload_with_lock;
};
struct pw_h_mm_resource_program_embedded_layout {
    /* embedded program at c_application+0xdf0 (ctor
       mm_resource_program_embedded_ctor @0x1401aff10, sole caller
       @0x1401bc61a lea [owner+0xdf0]): +0x00 vt (base 0x140b5b2c8 then
       program 0x140b14748), +0x28 kind dword born 0 via 0x1401ad200,
       +0x40..+0x54 handles zero, +0x458/+0x4e0 counts zero,
       +0x4e8 callback vec (0x14020efe0/0x1401addb0, 0x18*5),
       +0x568/+0x580/+0x598 vecs zero */
};
struct pw_h_s220_glew_zero_slots {
    /* data slots adjudicated s220:
       __glew_wglGetSwapIntervalEXT @0x140ceb7c0 (0 refs, DEAD;
       live getter [0x140cef400]),
       __glew_wglSwapIntervalEXT @0x140ceb7e0 (0 refs, DEAD;
       live setter [0x140cef488]),
       glGetFloatv IAT @0x140a97640 (1 FF15 site, aniso cap @
       texture_upload_to_gl 0x1401ad875),
       glReadBuffer IAT @0x140a97698 (3 FF15 sites, target gens
       gated [tgt+0x4c]==0) */
};
/* --- s221 append (final three CONFLICTS remainders adjudicated, defined fresh) --- */
struct pw_h_s221_deferred_texture_event {
    /* deferred texture event objects (slot1 execute @0x14020f760 full /
       @0x14020f7d0 region): +0x00 vt (event_update_object_texture vt
       0x140b4aad0 slot0 0x140210f60 / _region vt 0x140b90260),
       +0x08 holder (-> +0x08 texture ptr -> +0x28 texture id),
       +0x10 pixels ptr, +0x20 w/xoff, +0x24 fmt/yoff, +0x28 h,
       +0x2c border, +0x30 format, +0x34 type */
};
struct pw_h_s221_operator_new_body {
    /* throwing operator new @0x14095ca68 (60B): retry loop over
       malloc thunk 0x1409b6ab8 -> HeapAlloc wrapper 0x1409c246c
       (flags 0, no zero-fill) + new-handler 0x1409b932c;
       handler-0 -> abort legs 0x14095d234 / 0x140169e70 + int3;
       never returns NULL; E8 x5786 binary-wide */
};
struct pw_h_s221_funnel_blocks {
    /* per-element submit @0x1406de000 six blocks: each =
       disable-loop [0x140cec600] over [prog+0x468]/[prog+0x4e0]
       + UseProgram(0) + UseProgram([slot+0x50]) + enable-loop
       [0x140ce6da0] + UniformMatrix4fv [0x140ce71b8], then ring
       walk (318 slot+0x2508 / 330+348 slot+0x2568 / 378x2 slot+0x2530
       / 390 slot+0x2600); ctx rings at rbx+0x318..0x3a0 */
};
/* s222 text-rebuild + serializer mechanism adjudications (fresh bodies/censuses this session) */
struct pw_h_s222_text_rebuild_body {
    /* 0x1401ba790 (503B): rcx=text_obj (font +0x20, geom +0x28), rdx=pool
       owner (erase set owner+0x180, insert ring owner+0x1c8), r8=str16
       {buf,len@+8} temp-copied; scan 0x1401ba080 -> measure 0x1401ba420
       (lines) -> bufinit 0x1408d0120(4*lines,6*lines) -> quad 0x1401bab30
       -> erase old geom 0x1408d7ef0 -> factory 0x1401b2d10 (lines!=0 only)
       -> sorted-insert x2 0x1408bce20 + staging swaps (+0x38/+0x40/+0x50,
       then +0x28/+0x30/+0x4c, +0x48=0x18); E8 x61/E9 x5/qword x0 */
};
struct pw_h_s222_serializer_gate {
    /* 0x1407425a0 serializer (28753B): E8 x3 (fixed_step x2 + session_tick),
       sole render link = cmp [rbp+0x910],0 @0x1407491aa -> gated
       scene_traversal_context_build 0x14074c470 @0x1407491c5 (E8 x1 sole);
       ZERO GL/GDI indirect sites, ZERO render strings; A/B name sufficient,
       D/G names aspect glosses only */
};
/* --- s223 append (cull-prepass + batch-begin + ring168/558 push adjudications, defined fresh) --- */
struct pw_h_s223_cull_prepass {
    /* 0x1406d3860 cull prepass: ctx rbx=r8; camera fov gate [ctx+0x8a0]
       -> xmm6=[cam+0x900] else [ctx+0x8a4]; stack cam copy
       (0x140194310 + 0x80B memcpy); planes local [rsp+0x50] 6x0x18
       via 0x140185d80 x6 + 0x1402fa570; per-ring visible byte
       [entry+0xc0] + counters [ctx+0x8d8]/[ctx+0x8dc]; callers
       sim core gated [sim+0x3c41]!=0 (1st) + r12b test (2nd) */
};
struct pw_h_s223_batch_begin {
    /* 0x1401bb320 batch begin: desc rcx -> prog [desc+8];
       UseProgram([prog+0x50]) + enable loop i<[prog+0x4e0]
       over [prog+0x468+16*i] + tail UniformMatrix4fv
       ([[desc+0x20]+8], 1, 0, ctx+0x108). NO texture/disable leg.
       Twin end 0x1401bb820 (disable loop + Uniform1i tail). */
};
struct pw_h_s223_ring168_push {
    /* 0x140671b40 push hdr ctx+0x168 {buf@+0,cap@+8,head@+0xc,
       count@+0x10} stride 0xe8; grow 0x1408e4d00 max(2cap,0x20);
       slot div cap (head loaded only); entry {mesh@+0,id@+8,
       id2@+0xc,matA@+0x10,matB@+0x50,AABB dbl@+0x90..0xb8} */
};
struct pw_h_s223_ring558_push {
    /* 0x140675a50 push hdr ctx+0x558 {buf@+0,cap@+8,head@+0xc,
       count@+0x10} stride 0x3c; grow 0x1408e3f60 max(2cap,0x20);
       slot div cap; entry {ptA flt@+4/+8/+0xc, ptB flt@+0x10/
       +0x14/+0x18, byte@+0x1c=1, colour@+0x20/+0x24/+0x28,
       flt@+0x2c/+0x30/+0x34, bytes@+0x38/+0x39} */
};

/* s151: text-layout trio + graphics_context_init formal adjudications (CONFLICTS
   rows 380/381/384/396). Layouts re-verified first-party this session; see
   PROGRESS-H s151 findings 1-4. */
typedef struct pw_h_text_glyph_record_20 {
    /* 0x20 bytes per record, written by text_layout_utf8_glyph_scan @0x1401ba080 */
    void *font_glyph;      /* +0x00 lookup result 0x1401b9630 */
    uint32_t codepoint;    /* +0x08 */
    float advance;         /* +0x0c (short in source glyph, via 0x1401b8d90) */
    void *pen;             /* +0x10 text_obj+0x30+depth*5 class */
    uint32_t word_index;   /* +0x18 */
} pw_h_text_glyph_record_20;
typedef struct pw_h_text_line_record_10 {
    /* 0x10 bytes per record, text_layout_line_break_and_measure @0x1401ba420 */
    uint32_t start;        /* +0x00 */
    uint32_t end;          /* +0x04 */
    float width;           /* +0x08 */
    uint32_t word_index;   /* +0x0c */
} pw_h_text_line_record_10;
/* graphics_context_init @0x1401bd750 (1305b): gate-fail returns 1 before any
   MessageBox; window-fail (both 1bd3f0 calls) -> teardown + MessageBox
   "Failed to create GLFW window" @0x140b88bd0; GL<3.2 -> MessageBox.
   Audio pre-leg 0x1401abbd0(app+0x2c8) result discarded (tested value is
   the 0x14008e5f0 gate @0x1401bd79a). Default state block @0x1401bd9b0-9fa:
   enable(0xb44 cull) cullface(0x405) enable(0xbe2 blend)
   blendfunc(0x302,0x303) enable(0xb71 depth) depthfunc(0x201)
   disable(0x809d multisample); sole GenVertexArrays+BindVertexArray pair
   @0x1401bda0c/18 (ID at [app+0xda8]). */
/* s224: render_subcontext_init @0x1406e8bc0 (1929b, fresh body scratch/scan_h224.txt):
   0x988-byte render subcontext, zero-fill 0x18-stride groups to +0x5e0,
   subobject +0x5e8 via 0x1406e9350, ring inits at +0x7d4/+0x7f8 via 0x140176860,
   defaults +0x874..0x8e4 (1.0f/3.0f/0.1f/0.8f/-1/byte0/1.0f/AABB0/counters0/8000.0f/1.0f).
   Paired dtor 0x1406e9430. No new struct fields beyond s146 ctx988 notes. */
/* s225: c_game_state_vehicle_editor ctor @0x1407cbae0 (3621b, fresh body
   scratch/scan_h225.txt): this 0x9cf8 bytes (factory alloc @0x14084bb01);
   base vt 0x140b6ed18 (c_game_state) -> final vt 0x140b524f8
   (c_game_state_vehicle_editor, TDs fresh); camera @+0x78 (vt 0x140b03a70,
   ctor 0x140194310); materials @+0x948/+0x9a0/+0xa58; box widget @+0xfe8
   (0x140b02b20); rotation labels @+0x1fc8 (0x140b8b508); widget-move x4
   @+0x1828/+0x1a10/+0x1bf8/+0x1de0 (ctor 0x1407cc910); logic @+0x1588
   (0x14038fcf0); mode9 @+0x2760 (0x1407ba570). Tail zero block
   @0x1407cc895-904 (interior, no entry): [this+0x9c98..0x9cf0] zeroed,
   qword 7 @+0x9cc8/+0x9ce8, words @+0x9cb0/+0x9cd0 -- [this+0x9ca0]=NULL
   at birth (P61 initial leg). No new struct fields: editor layout owned
   by A/B/D; H records only the tail-block ownership + vt/TD decodes. */
typedef struct pw_h_editor_tail_submit_slots {
    void *slot_9c98; /* +0x9c98 zero @0x1407cc895 */
    void *create_job_9ca0; /* +0x9ca0 zero @0x1407cc89c (NULL at birth) */
    void *slot_9ca8; /* +0x9ca8 zero @0x1407cc8a3 */
    uint16_t word_9cb0_lo; /* +0x9cb0 qword 0 @0x1407cc8aa + word 0 @0x1407cc8c3 */
    uint64_t pad_9cb2[1]; /* +0x9cb2..+0x9cbf untouched by tail block */
    void *slot_9cc0; /* +0x9cc0 zero @0x1407cc8b1 */
    uint64_t seven_9cc8; /* +0x9cc8 = 7 @0x1407cc8b8 */
    uint16_t word_9cd0_lo; /* +0x9cd0 zero @0x1407cc8ca/@0x1407cc8e3 */
    uint64_t pad_9cd2[1]; /* +0x9cd2..+0x9cdf untouched */
    void *slot_9ce0; /* +0x9ce0 zero @0x1407cc8d1 */
    uint64_t seven_9ce8; /* +0x9ce8 = 7 @0x1407cc8d8 */
    void *slot_9cf0; /* +0x9cf0 zero @0x1407cc8ea */
} pw_h_editor_tail_submit_slots;
/* s226: map pending-prompt cluster (fresh bodies scratch/scan_h226.txt):
   0x1406b0080 map_input_key_dispatch (1106b, pdata 6b0080-6b04d2): keypress-gated
   dispatch, sole caller 0x1407b2ed0 @0x1407b2fde; [map+0x4f8] map-mode gate,
   [map+0xb30] mode cell cycled/wrapped mod 5-or-6 (singleton+0x31), arms via
   0x14021abb0 bind pairs +0xf0/148/1a0/1f8/250, [[map+0x88]] show-ring reset
   {entries@+0x98,cap@+0xa0,head@+0xa4,count@+0xa8} div-mod walk, tail camera
   snapshot [map+0xb0..0xc8] + vcall+8 on [map+0x5d8] -> [map+0xb00..0xb10].
   0x1406b04e0 map_pending_code_push (600b): mode [map+0xb30] 0..5 (table
   @0x1406b0720 fresh-decoded) -> int32 codes {1,28,29,30,31,3} appended to
   T4 ring @map+0xfe0 {entries@+0xfe0,cap@+0xfe8,head@+0xfec,count@+0xff0},
   grow max(2cap,0x20) via 0x1408e7fa0 x6, slot ((head-1)+count)%cap div.
   0x1406b0d50 map_pending_code_prompt_dispatch (4080b): 32-way switch on
   prompt code (table @0x1406b1cc0 fresh-decoded 32 entries); show-ring
   prelude [[map+0x88]+0xdc]=1,+0xd0/+0xc8/+0xc0=0 + elem-byte+0x1c clears
   (11 divs @+0xa0 + 1 @[map+0x518]); event legs queue 0x140236ed0:
   fast_travel type 0x22 @0x1406b169d, ban_steam_id 0x47 @0x1406b173f/17e1,
   teleport_vehicle 0x1d @0x1406b18f0/196b, purchase_island 0x19 @0x1406b19fc,
   begin_research 0x46 @0x1406b1be7, map_vehicle_pressed 0x59 @0x1406b1c2a,
   tail play_sound type 1 (default) / 9 (code 0xc) jmp @0x1406b1cb9.
   [map+0x37c] zoom clamp [100,100000-class], [map+0x38c]=0.2f/1.0f.
   No new struct fields: map-object layout owned by B/J; H records the
   pending-ring header + event type/vt decodes (TDs fresh-verified). */
/* s227: render_context_mode_a_fill collect stack ring (fresh bodies
   scratch/scan_h227.txt + scan_h227b.txt, pdata 6a2380-6a3a11 exact
   5777b/1185 insns, SHA d854d698...86e0 this session): stack ptr ring
   {array@rsp+0x70, cap@rsp+0x78, head@rsp+0x7c, count@rbp-0x80} born
   zero (xor r10d @0x1406a26e0; cap+head qword @26e8), sole grower
   quadtree_range_collect @0x1408e2570 (E8 x1 @0x1406a2799, 2x2 loop,
   span 0x80), pick slot=(head+esi)%cap div @0x1406a2d08 with count
   gates @2ce7/@2f7a KEPT -- JOINED on B 04:29 collect terms (head==0
   at every pick: head store-free in body except tail zero @39b2;
   caps pow2-or-0 via collect grow max(2cap,0x20) @2613-21 + resize8
   head=0 @2314; stack-local one-family discharged: 11 cell sites
   total). Tile-base div @26f6 + r15 rings @2dac/@2e69/@2f18 + five
   holder carriers @3023..@3854 STAY DIV (B 05:13). No new persistent
   struct fields: the ring is a stack local; tile-obj layout owned
   by B/E. H records the header + join terms only. */
typedef struct pw_h_collect_stack_ring {
    void **entries; /* rsp+0x70 */
    uint32_t cap;   /* rsp+0x78 (cap+head qword zero @26e8) */
    uint32_t head;  /* rsp+0x7c (load-only in body) */
    uint32_t count; /* rbp-0x80 (mirror of ring+0x10) */
} pw_h_collect_stack_ring;
/* s228: c_application_state_game update-thread object + context-switch
   pair fields touched (fresh bodies scratch/scan_h228b.txt +
   scan_h228c.txt, frag-union pdata df30=[13215..13217] 444b /
   e0f0=[13218..13220] 436b, SHA d854d698...86e0 this session; helper
   bodies 0x14017cd90/0x14017ccc0 fresh in scan_h228.txt).
   Thread object @app+0xce1a0 (embedded update_thread, vtable
   0x140b581b8 per TYPES-B): +0x08 HANDLE (join target @0x14017cdfb
   tail jmp 0x14017ca90 on [obj+8]; start stores handle @0x14017cd4a),
   +0x10 handle-valid dword (start gates store @0x14017cd37 cmp),
   +0x18 started byte (set 1 @0x14017cd54), +0x20 mutex (lock
   0x14095e8d0 @0x14017cdb9 / unlock 0x14095e8f4 @0x14017cde5 in stop
   helper), +0x70 stop byte (set 1 in stop @0x14017cde1, cleared 0 in
   start @0x14017ccd8). App flags: +0x330/+0x331 update-thread state
   bytes (df30 clears +0x331 @0x14084df5f BEFORE promote; e0f0 sets
   +0x331=1 @0x14084e284 before tail-jmp start; update_dispatch reads
   [app+0x331]/[app+0x330] @0x14084d6fa/715 + [sim+0x3010] @0x14084d6f3
   to pick stop-vs-start arm). Render-ctx slots sim+0x5b8 (pending) /
   sim+0x5c0 (current) + sim guard fields +0x3b48(byte)/+0x3b4c(dword,
   -1 sentinel)/+0x3b50(dword) owned by B (pw_b_simulation_render_holder
   +0x580/+0x588 and ctx layout); H records only: guard semantics are
   SKIP-inverted (triplet !=0 && ==-1 / >0 skips pending+current walk,
   always-legs app rings +0xce5a0/+0xce5d0 still drain), ctx ring at
   ctx+0xe80 {array@+0xe80, cap@+0xe88, head@+0xe8c, count@+0xe90}
   walked slot=(head+i)%cap div + vcall+8(elem, app+8) then
   ptr_ring_destroy 0x14089da60 + slot_replace_destroy_old(...,0). */
typedef struct pw_h_app_game_thread_obj_touched {
    uint8_t pad_000[8];
    void    *handle_008;        /* +0x08 thread HANDLE (join/start) */
    uint32_t handle_valid_010;  /* +0x10 nonzero after start */
    uint8_t  pad_014[4];
    uint8_t  started_018;       /* +0x18 =1 after successful start */
    uint8_t  pad_019[7];
    uint8_t  mutex_020[0x50];   /* +0x20 SRWLOCK-class mutex */
    uint8_t  stop_byte_070;     /* +0x70 stop flag byte */
} pw_h_app_game_thread_obj_touched;

/* s229: settings-int-key template family (fresh bodies
   scratch/scan_h229.txt: ocean 0x14094efb0 frag-union
   [16925..16927] 582b/150 insns, component 0x140952290 frag-union
   [16991..16993] 582b, template sibling 0x14094d640 frag-union
   [16892..16894] 582b; SHA d854d698...86e0, 26482 ranges. Byte
   identity 94.7%/94.5%/94.3% pairwise (551/550/549 of 582 bytes):
   ONE template, three key strings (tsunami_type @0x140b600b8,
   component_type @0x140ba21f8, template key in 0x14094d640 -- key
   string not needed for layout). Shared layout:
   obj+0x498 mode byte (0=read: find+atoi, nonzero=create-if-differs),
   ctx+0x30 chain head, node+0x58 next, node+0x08 value string ptr,
   node+0x10 key len, node+0x28/+0x30 tree links on create,
   ctx+0x40/+0x48 tree head/tail pointers.
   Call set (direct only, zero indirect/div/spawn):
   0x1408da990 find-by-key x1, 0x1409b7964 atoi x2 (direct + chain),
   0x1408ed140 alloc-copy x2, 0x1400923b0 format "%lld" @0x140ae2d18 x1,
   0x1408da900 insert x1, 0x14095c3a0 cookie x1.
   Field arg (r9->r15) is int32*: read arm writes atoi result,
   miss writes default dword [rsp+0xd0] (caller stack arg
   [rsp+0x20] per caller windows: ocean ebp, cargo r14d, second 0).
   Ocean instantiation: field = ocean+0xb3bdc (tsunami_type);
   component instantiation: holder+0x04 (cargo arm) + apply-site
   field (second caller fn 0x1405cb390, r9=rsi). */
typedef struct pw_h_settings_int_key_template_touched {
    uint8_t  pad_000[0x30];
    void    *chain_head_030;    /* +0x30 chain-walk head (ctx) */
    uint8_t  pad_038[8];
    void    *tree_head_040;     /* +0x40 tree head ptr (create link) */
    void    *tree_tail_048;     /* +0x48 tree tail ptr (create link) */
    uint8_t  pad_050[0x448];
    uint8_t  mode_byte_498;     /* +0x498 0=read, !=0=create path */
} pw_h_settings_int_key_template_touched;

/* s230: remaining render-lane no-H rows + template sibling
   (fresh bodies scratch/scan_h230.txt; SHA d854d698...86e0,
   26482 ranges):
   menu-msg 0x140846630 single pdata [13198] 6516b -- ring in
   [api+0x188] (buf +0xc0, cap +0xc8, head +0xcc, count +0xd0),
   msg type at +8 (6/7/16/17 arms), container +0x690 fade byte,
   game +0xbdcf4/+0xbdcf0/+0xbdbc0 fade-state fields.
   queue-drain 0x140868620 frag-union [13250..13252] 338b --
   app ring +0xce320 (cap +0xce328, head +0xce32c, count
   +0xce330), entry type +8 (0xc/0xd arms), entry +0x10/+0x18/
   +0x28/+0x30/+0x38 payload words, app+0x16a50 enqueue subobj,
   app+0xce190 sim-context ptr (0xd arm rcx).
   app-dtor 0x14089ce60 single pdata [13468] 297b -- inner
   object: vt 0x140b98360 stamp, member ptrs +0x9a20/+0x9a28/
   +0x9a30/+0x9a38/+0x9a40/+0x9a48, subobj +0x5010, tail
   subobj +0x8 (-> 0x14027d2f0). Outer app reaches it as
   app+0x13d0 (caller 0x14089c480 @0x14089c48d).
   hair_mesh 0x14094d640 frag-union [16892..16894] 582b --
   third instantiation of the s229 settings-int-key template
   (key "hair_mesh" @0x140b511a0, field appearance+0x44);
   layout identical to pw_h_settings_int_key_template_touched. */
typedef struct pw_h_app_inner_touched {
    uint8_t  pad_000[8];
    void    *tail_subobj_008;   /* +0x8 -> tail jmp 0x14027d2f0 */
    uint8_t  pad_010[0x5000];
    uint8_t  subobj_clear_5010[0x110]; /* +0x5010 -> call 0x1408dd020 */
    uint8_t  pad_5120[0x4900];
    void    *member_9a20;       /* +0x9a20 slot0-delete(1) */
    void    *member_9a28;       /* +0x9a28 slot0-delete(1) */
    void    *member_9a30;       /* +0x9a30 slot0-delete(1), game-state slot */
    void    *member_9a38;       /* +0x9a38 queue-shutdown + free 0xf0 */
    void    *member_9a40;       /* +0x9a40 slot0-delete(1) */
    void    *member_9a48;       /* +0x9a48 slot0-delete(1) */
} pw_h_app_inner_touched;

typedef struct pw_h_queue_drain_ring_touched {
    uint8_t  pad_000[0xce320];
    void    *buf_ce320;         /* ring entry ptr array */
    uint32_t cap_ce328;         /* ring capacity (divisor) */
    uint32_t head_ce32c;        /* ring head index */
    uint32_t count_ce330;       /* ring live count */
    uint8_t  pad_ce334[8];
    void    *sim_ctx_ce338;     /* (caller-side neighbouring ring, 86ab9a window) */
} pw_h_queue_drain_ring_touched;
/* s231: tile-editor virtual_56 render pass (0x14088a4f0) touched fields.
   Fresh body scan_h231.txt; this struct is offsets only, no size claim
   beyond max touched offset. Self = c_application_state_tile_editor. */
typedef struct pw_h_tile_editor_render_touched {
    uint8_t  pad_000[0x2f0];
    void    *camera_2f0;        /* +0x2f0 vcall slot0 target object (rsi) */
    uint8_t  pad_2f8[0xae0-0x2f8];
    uint8_t  byte_ae0_tilepass_arg; /* +0xae0 r9 for tile pass 6e24b0 */
    uint8_t  pad_ae1[0xb5310-0xae1];
    uint8_t  subobj_b5310[0x10];    /* +0xb5310 rcx for 71ced0 leg */
    uint8_t  pad_b5320[0xb53f8-0xb5320];
    uint8_t  subobj_b53f8[8];    /* +0xb53f8 rcx for subobject debug draw */
    uint8_t  pad_b5400[0xb5670-0xb5400];
    uint8_t  byte_b5670_box_gate;  /* +0xb5670 box gate byte (&& +0xb7e7b) */
    uint8_t  pad_b5671[0xb5a0-0xb5671];
    uint8_t  subobj_b5a0[8];    /* +0xb5a0 rcx for 1d75e0 tail */
    uint8_t  pad_b5a8[0xb6e68-0xb5a8];
    uint8_t  tileobj_b6e68_touched; /* +0xb6e68 r9 for tile build 6e19e0 (obj ptr) */
    uint8_t  pad_b6e69[0xb6e80-0xb6e69];
    void    *selfptr_b6e80;     /* +0xb6e80 r9 self arg + null gate for 71ced0 leg */
    uint8_t  pad_b6e88[0xb6e88-0xb6e88];
    uint8_t  tileobj_b6e88_touched; /* +0xb6e88 rcx for tile build/pass */
    uint8_t  pad_b6e89[0xb7e79-0xb6e89];
    uint8_t  byte_b7e79_flags_select; /* +0xb7e79 cmove: 0xffffffff vs 0xfffffeff */
    uint8_t  byte_b7e7a_tilepass_byte; /* +0xb7e7a -> [rsp+0x28] for 6e24b0 */
    uint8_t  byte_b7e7b_box_gate1;
    uint8_t  byte_b7e7c_depth_toggle;
    uint8_t  byte_b7e7d_sphere_gate1;
    uint8_t  byte_b7e7e_sphere_gate2;
} pw_h_tile_editor_render_touched;

/* Stack ctx988 at rbp+0x30 in 0x14088a4f0 (ctor 6e8bc0 @0x14088a5a9,
   dtor 6e9430 @0x14088a9bd): same 0x988 layout as s114/s146 notes.
   Tile build receives it as stack arg [rsp+0x28] (6e19e0) and tile
   pass as [rsp+0x20] (6e24b0). No new fields. */

/* s232 block: per-mesh draw census (verified first-party, scan_h232.txt +
   scan_h232b.txt). No new persistent layout; touched-field notes only. */

/* mm_resource_geometry (as consumed per draw in 0x14092b* cluster):
   +0x5c dword index count (fallback when count arg == 0)
   +0x60 dword ARRAY_BUFFER id (bind 0x8892)
   +0x64 dword ELEMENT_ARRAY_BUFFER id (bind 0x8893)
   Holder-buffer form (0x14092b2c0): [[holder]+0x2c] = buffer id,
   [[ibuf_holder]+0x38] = index count. */

/* Program descriptor (as consumed by 0x1406dee00 + funnel enables):
   +0x50 dword program handle (glUseProgram arg)
   +0x468 dword attrib loc[] (16B/entry), +0x4e0 dword attrib count.
   Enable loop in 0x1406dee00: i<[prog+0x4e0] glEnableVertexAttribArray
   ([prog+0x468+i*16]); mirrored disable loop before tail UseProgram(0).
   Same table as funnel 0x1406de000 / unbind 0x140678e60 (s221). */

/* Downsample render-state holes (0x1406dee00 scratch only):
   +0x1e30 inline downsample program ptr, +0x1e38/+0x1e40 attrib locs,
   +0x1e48 matrix loc ptr, +0x1e50 sampler loc ptr, +0x1e58 vec2 loc ptr,
   +0x2858/+0x2860 quad buffer holders ([[holder]+0x2c] ids),
   +0x2a30 identity matrix (lea rbp+0x2a30 passed to UniformMatrix4fv). */

/* s233 block: timed-section 0x98 ring + tile readback legs (verified
   first-party, scan_h233.txt + scan_h233b.txt). Touched offsets only. */

/* Timed-section entry ring (0x1401ac8c0 consumer family):
   header {[+0] array, [+8] cap, [+0xc] head} stride 0x98;
   entry {[+0] name ptr, [+8] name len, [+0x90] dword zero}.
   Setter is UNLOCKED (no mutex calls); locked siblings 1acaa0/1acbd0
   take [ring+0x28] mutex via 0x14095e8d0 (fresh x1 ea.). */

/* Tile capture pass 0x1406e66e0 scratch (rbp-relative, stack ctx):
   +0x60 mm_camera_perspective (ctor 194310), +0x168 matrix slot,
   +0x2f0 ctx988 (ctor 6e8bc0 @6889, dtor 6e9430 @81ab),
   -0x70..-0x40 sub-batch rings {array,cap(+0x68? via -0x68),count},
   -0x20 moon-classify result (-1 = none -> skip sub-batch leg). */
/* Draw-leg batch ptrs on ctx arg (r13=[rbp-0x58]):
   leg1 [r13+0x718] prog [batch+0x50], attribs [batch+0x468] count [batch+0x4e0];
   leg2 [r13+0x748] same shape. Uniform locs [r13+0x728]/[r13+0x730]/[r13+0x758]. */
/* s234 block: map-input trio + app mode-enter slot3 + profiler build/pulse
   (verified first-party, scan_h234.txt + scan_h234b.txt). Touched offsets only. */

/* Map object (0x1406af760/960/a70 consumers):
   +0x18 dword input-mode kind (1/3/5 branches in 6af760, ==1 snapshot in 6afa70)
   +0x20/+0x28/+0x30 vec3 snapshot src -> +0xb8/+0xc0/+0xc8
   +0x61 byte gate==1, +0x60 byte gate==0, +0x64 dword -> [map+0xd0] (==5 leg)
   +0x88 show-ring owner ptr {+0x98 entries@+0,+0xa0 cap,+0xa4 head,+0xa8 count,
     +0xc0/+0xc8/+0xd0 zeroed, +0xdc byte=1}
   +0xb0 byte live-snapshot flag, +0xb20 display ptr {+0x248 control,+0x28c mode}
   +0xb30 dword pending-mode index (6b0080 producer), +0xb34 byte cleared by 6afa70
   +0x4f8 byte non-map-mode gate, +0x508 dword -1 test, +0x5d4 byte, +0x5d8 camera obj
   +0xb00/+0xb08/+0xb10 hover vcall result, +0xba0 anchor (mode_set 2nd arg)
   +0xfe0 pending-code ring {.entries@+0(u32), cap@+8, head@+0xc, count@+0x10}
*/

/* c_application_state_game mode-enter slot3 (0x14084c850 touched):
   +0x331 byte update-running latch (stop leg clears), +0x338 ring {arr,cap@+0x340,
     head@+0x344,count(next)@+0x348}, +0x350 current element ptr, +0x358 its arg
   +0x360 deferred-world arg, +0x120c0 scene arg, +0xcdca0 UI arg
   +0xce190 sim ptr {+0x4e0 task ptr, +0x5b8/+0x5c0 ctx ptrs (+0xe80 ring,+0xe90 count)}
   +0xce1a0 thread obj {+0 stop helper}, +0xce390 byte heavy-flag gate,
   +0xce5d0 app deferred ring {entries@+0,cap@+8,head@+0xc,count@+0x10}
   app+0x280 network api (teardown/restart/compat args), app+0x13528/13648/13768 env-top
   globals: [0x140cef64f] heavy flag, [0x140cef64e] online flag (rip stores @cb40/47)
*/

/* c_ui_debug_graphics_profiler (vt 0x140afdd50, TD .?AUc_ui_debug_graphics_profiler@@):
   +0x1c byte pulse-open gate (slot3 head), +0x20 loaded-parent ptr (set @055f)
   +0x30 bar ring A {arr@+0,cap@+8,head@+0xc,count@+0x10}, +0x50 timing ring ptr
     {arr@+0,cap@+8,head@+0xc,count@+0x10, elem+0x18 ns qword},
   +0x58 bar ring B (same header shape), +0x60/+0x64 ring B index fields,
   +0x68 dword bar count, +0x70 total-text elem {+0x78 str16 buf,+0x80 len},
   +0x78 str16 (header/total). Bar elem 0x88: vt stamps transient->final.
*/
/* ---- H s235: graphics-profiler vt family touch set (66cbb0/66d120 s234 stand) ----
   c_ui_debug_graphics_profiler (0x78 bytes, vt 0x140afdd50, TD .?AUc_ui_debug_graphics_profiler@@):
   +0x1c byte open-flag (F11; slot3 early-out), +0x30 ring header (UI rows),
   +0x50 ring header (timing samples ns), +0x58 string {+0x58 buf, +0x60 len, +0x64 ?},
   +0x68 dword bar count, +0x70 total-text elem (str16 at +0x78). Slot0 dtor frees
   [+0x58] if [+0x60]!=0 then zero [+0x64], base dtor 0x1401e0530, sized-free 0x78
   if flags&1 (66d4d0 fresh). Bar elem (0x88): +0x10 float width-scale,
   +0x58 width/colour elem {+0x10 width float, +0x30 packed colour dword},
   +0x68 text elem {+0x78 str16 buf, +0x80 len}, +0x70 stored colour (keep arm).
   Row-init (66c580): copies [row+0x10] len + [row+8] bytes into stack str16
   {[out+0]=buf, [out+8]=len} via reserve(len+1)/memcpy(len+1).
*/

/* ---- H s236: generic ring/matrix/stub touch set (8f4750/89da60/179da0/17a260/1ac9b0/08fce0) ----
   Generic T8 ptr ring (shared header, 0x14 bytes used): {buckets@+0x00, cap@+0x08,
     head@+0x0c, count@+0x10}; push (8f4750): grow-if-full resize8 0x1408e2260
     max(2cap,0x20), count++ stored, slot=(head-1+count)%cap div r8d @8f4797,
     [buckets+slot*8]=value, ret value. Destroy (89da60): per-elem slot0(elem,1)
     gated elem!=0, free buckets, zero buckets/cap/count (cap!=0 arm) or head
     qword (cap==0 arm).
   Timed-section ring owner (1ac9b0 pop): push stack @+0x78 (ptrs), depth count
     @+0xf8; entry {samples@+0x18 (16B slots, cap 8), sample-count@+0x90}.
   mat4 pack (179da0): float out[16] @0x00..0x3c <- double in[16] @0x00..0x78,
     16x cvtpd2ps, rax preserved = out. 4x4 double mul (17a260): out[16] doubles
     identity-preinit, 4 iters of 4 mul-add quads, out = A[rdx+0x20-rows] * B[r8]
     (B/H compose vs J multiply_out synonyms), ret rax=out.
   Shared stub (08fce0): 3-byte ret $0 (c2 00 00), no pdata entry, label kind;
     qword x6386 vtable slots binary-wide. */

/* ---- H s237: vec-leaf + ring-resize touch set (1751b0/175b50/175e40/175e60/176060/1763f0/1784d0/8e14a0/8e4d00/8e7fa0) ----
   Gap micro-leaves (no pdata entry, tested as function kind per s213 precedent;
   REJECTED grep 0 rows at all six addrs this session):
   float vec2 copy (1751b0): float out2 @0x00..0x04 <- float src2, rax=out.
   float vec3 scale (175b50): float out3 <- [r8] scalar * a3, rax=out.
   double vec3 set (175e40): double out3 @0x00/0x08/0x10 <- xmm1/xmm2/xmm3.
   double vec3 copy (175e60): double out3 <- double src3 (3x qword), rax=out.
   double distance (176060): (rcx,rdx double3) -> sqrt(sum sq) in xmm0;
     guard arm @17609e tail-jmps sqrt helper 0x1409db318 (sum<0/NaN).
   pack4 (1763f0): byte out4 @0x00..0x03 <- dl/r8b/r9b/[rsp+0x28].
   float mat3x4 transform (1784d0, pdata 152b): float out3 <- sparse3x4 mat
     (rows at +0x00/+0x10/+0x20, trans at +0x30/+0x34/+0x38) * point3; only
     12 of 16 mat slots read. Sibling squared-dist @1760b0 distinct.
   Generic T4/T16/T232 ring resize family (shared control shape:
   newcap==cap ret / newcap==0 free+zero / alloc newcap*stride 0x1409b6adc /
   ring-order copy (2-seg if wrapped) 0x1409a1120 / free old 0x1409b6ac0 /
   head=0 / store ptr+cap; header {buckets@+0, cap@+8, head@+0xc, count@+0x10}):
   8e7fa0 stride 4 (shl 2; E8 x466+E9 x1), 8e14a0 stride 16 (shl 4; E8 x213+E9 x1),
   8e2260 stride 8 (s028/s032 context control E8 x3060), 8e4d00 stride 0xe8
   (imul; E8 x19, render push rings). Callers pass edx=max(2cap,0x20). */
/* s238 (worker-H): UI composite slot cluster + colour/capture/deferred helpers.
   mm_ui_element_composite vt 0x140babb70 (COL [vt-8]=0x140bd6ac8,
   TD .?AUmm_ui_element_composite@@ @0x140ce59c8): slot0 1e04f0 dtor,
   slot1 08fce0 stub, slot2 1df7a0 detach, slot3 1df890 update,
   slot4(+0x20) 1df950 draw, slot5(+0x28) 1dfb20 update-children,
   slot6(+0x30) 1dfd90 hit-test, slot7(+0x38) 1dfe60 hit-test-b,
   slot8(+0x40) 1dff30 drag-bounds, slot11(+0x58) 1e0200.
   Child ring header (all composite slots): {buckets@+0x30, cap@+0x38,
   head@+0x3c, count@+0x40}; visibility byte [child+0x1c].
   Project helper 1e03d0(parent,child,outx,outy,...): vcall+0xe0 base pos
   + child+8/+0xc + alignment switch child+0x18 (0..7 / 0..5, 0.5f).
   Colour element (1e0f70): packed@+0x94 (mirrored +0x60), dirty@+0x64,
   geometry@+0x58, ring ptr@+0x78; owner geometry ring @[owner+8]+0x1c8.
   Capture ctx (1e5190): captured@+0x1e0, word@+0x1e8, dword@+0x1ec,
   ctx50@+0x50, ctx490@+0x490. Deferred holder (8f75c0): {ptr@+0, aux@+8}
   -> 0x10 event {vt@+0 (bb02b0->b83b98), payload@+8} on owner ring. */
/* --- s239 composite-slot siblings + pointer dispatch + deferred geometry pair --- */
/* mm_ui_element base vt 0x140b93570 (COL 0x140bde1f0 TD .?AUmm_ui_element@@):
   +0x00 slot0_scalar_deleting_destructor 0x1401df6d0 (43b)                    */
/* mm_ui_element_composite vt 0x140babb70 (COL 0x140bd6ac8 TD .?AUmm_ui_element_composite@@):
   +0x20 slot4_children_draw 0x1401df950 (s238) | +0x28 slot5_children_update 0x1401dfb20 (519b chain)
   +0x30 slot6_hit_test_reverse 0x1401dfd90 (196b) | +0x38 slot7_hit_test_reverse_b 0x1401dfe60 (196b)
   +0x40 slot8_drag_bounds_update 0x1401dff30 (s238)                            */
/* child ring header (self+0x30): +0x30 buckets ptr,+0x38 cap,+0x3c head,+0x40 count (div modulo) */
/* child elem: +0x1c visible byte gate; +0x10/+0x14 size floats; vt dispatches +0x28(slot5)/+0x30(slot6)/+0x38(slot7) */
/* navctx (ui_pointer_hit_and_dispatch rcx): +0x1d8 focused ptr, +0x1e0 captured ptr, +0x1e8 word clear,
   +0x488 hit-test-skip byte; app arg rdx: +0x900 scale float (vs 1.0f @0x140bb434c, 0.5f @0x140bb413c) */
/* deferred geometry events (0x28 alloc each): vertex vt 0x140b6abe8 (COL 0x140bc9f30), index vt 0x140b6e558 (COL 0x140bed070);
   ev+8=*holder container, ev+0x10/ev+0x18 swapped with temp buffers, ev+0x20 count-from-temp, pushed via 0x1408f4750 */

/* --- s240 slot_array_resize_<T> family (11 fresh bodies; decimal-stride names preferred) ---
   Generic verbatim-cap ring realloc, one pdata entry per T (all 6-frag contiguous chains,
   head frag 21b): same-cap early-ret; newcap==0 -> free buckets (0x1409b6ac0) + zero
   ptr/cap (head store in zero leg is the stale-head shape recorded by J/F for 512);
   else _aligned_malloc(newcap*T,0x10) via 0x1409b6adc, wrap-aware memcpy drain
   (1-2 segments via 0x1409a1120, ring-order from head), free old, [hdr+0xc]=0 head reset,
   [hdr+8]=newcap. NO pow2 forcing, NO minimum inside the helper -- caller supplies newcap
   (sampled callers all max(2cap,0x20) grows / cap>>1 shrinks; caps pow2-or-0 only under
   caller idiom, per-helper proofs B/J-owned standing terms).
   Header: {void* buckets@+0, uint32 cap@+8, uint32 head@+0xc, uint32 count@+0x10}.
   T map (fresh alloc arithmetic this session): 12 (3<<2 @8e5170) | 24 (3<<3 @8e1930)
   40 (5<<3 @8e1290) | 48 (3<<4 @8e5280) | 56 (imul 0x38 @8e2470) | 72 (9<<3 @8e2360)
   96 (3<<5 @8e5060) | 160 (5<<5 @8e98f0) | 184 (imul 0xb8 @8e97e0) | 512 (shl 9 @8ed4d0)
   9776 (imul 0x2630 @8f1500). Hex-stride spellings (ring18/ring30/ring38/ring12/ring160/
   ring_queue_0x200/ring_grow_2630) are the same bodies; decimal preferred (s237 trio +
   this session). C ring_grow_48byte_entries @8e2360 REFUTED (72 not 48). G lua_arg_queue
   @8e97e0 REFUTED as identity (generic realloc, 3 callers). */

/* s241: octree/quadtree family partial layouts (H first lines; mechanisms fresh-verified
   scratch/scan_h241.txt this session). 3-axis pair: nodes 0x40B inline 8 children
   (offsets 0..0x38, bit3=x bit4=y bit5=z), leaves 8B payload ptrs, tree {count,root-slot}.
   3-axis insert twin allocs 0x40 via lea ecx,[r13+0x40] @0x1408e172a if slot null.
   2D point lookup @0x1408e2770: ptr-children at {0,8,0x10,0x18} ONLY (x/y bits 8/0x10),
   leaf = [node] payload @0x1408e2795, stack keypair @[rsp+0x60], half=signed span>>1 @0x1408e27a8.
   2D range collect @0x1408e2570: out ptr-ring {arr@+0,cap@+8,head@+0xc,count@+0x10},
   grow max(2cap,0x20) -> resize8 @0x1408e2624, append slot ((head-1)+count)%cap div @0x1408e2641
   (head LOAD-only, zero stores to [+0xc]). 2x2 fan-out, 4 inline child qwords.
   2D gather @0x1408e2bc0: leaf ring {arr@[node+0x38],cap@[node+0x40],head@[node+0x44],
   count@[node+0x48]}, out ring {arr@[rdi],cap@[rdi+8],head@[rdi+0xc],count@[rdi+0x10]},
   push div @0x1408e2c66; NO AABB test in body.
   2D int ensure @0x1408e6160: host {count@+0}, node 0x20B zeroed (4 ptr-children {0,8,0x10,0x18}
   by nodeptr+off), leaf allocs span bytes via ecx=edi (1B at span==1), [rbp+0] count++.
   2D float insert @0x1408e6330: node 0x58B {bounds@+0/+4/+8/+0xc,
   parent@+0x10, children@+0x18+idx*8 idx 0..3, embedded ring hdr @+0x38
   {arr=0,cap+head qword=0,count=0}, empty byte @+0x50}, elem 0x20B
   {bounds@+0/+4/+8/+0xc,parent@+0x10,payload@+0x18}, grow max(2cap,0x20) floor r15d=0x20,
   push div @0x1408e65b5, halfwidth*=0.5f const @0x140bb413c (0.5f fresh). */

/* --- s242 dispatcher + slot-ring clear/pop/resize family (7 fresh bodies; H first lines) ---
   App vtable @0x140b104a0 (c_application_state_game, COL* @vt-8 = 0x140bf4210,
   TD .?AUc_application_state_game@@): slot7(+0x38) @0x140b104d8 = render_dispatch
   @0x14084e450 (8-frag chain, 541b). Dispatcher forwards to [state+0x350]-vt+0x38
   with (state, ctx, arg, app+0x358, app+0xf238, app+0xce6b8); ctx-switch legs call
   discard @0x14084df30 (pre, guarded) / cleanup @0x14084e0f0 (post, guarded) (s228).
   App fields touched: +0x350 current state, +0x358 dispatch arg block, +0xf238,
   +0xce178 right-state probe, +0xce190 simulation ptr, +0xce5d0 drain ring,
   +0xce6b8 dispatch arg, +0x331 started byte, +0xce599 tail-flag byte,
   +0xcdca0 tail object. Ring header (generic): {void* arr@+0, uint32 cap@+8,
   uint32 head@+0xc, uint32 count@+0x10}.
   Pop-front advance @0x1408bc1a0 (106b): head=(head==cap-1?0:head+1), count--,
   free-if-empty (arr=0/cap=0, head stale), else if count<cap/2 && cap>0x20 tail-jmp
   slot_array_resize_136 @0x1408e4bf0 (0x88=136B stride, imul @0x1408e4c12).
   WRITES HEAD LIVE -- blocks head==0 masking for its ring family (with @0x1408d2320).
   f0 entry reset @0x1408bc6e0 (401b): exact-count; elem 0xf0B {rings @+0x0/+0x18
   cleared via 0x1408bcbd0, subobj @+0x30 cleared via 0x1408dec80 on teardown;
   subobj zero band on init: rings @+0x0/+0x18 zero, @+0x30+0x60 ring zero,
   bbox +0x90..+0xa4 = {0x100,0x100,0x100,-0x100,-0x100,-0x100}}.
   Clear-all twins: @0x1408cb010 96B elems (str16 pairs @+0x38/+0x48, div @cb037,
   free+zero each, free array or head-zero-if-cap0) | @0x1408cb1c0 64B elems
   (str16 pairs @+0x0/+0x10, div @cb1e7) | @0x1408cb370 8B ptr ring of 0x130B
   objects (surface130_clear 0x140884610 + sized-free(ptr,0x130), div @cb397).
   All three: 1 div per elem, STAY DIV (clear-all walks). String-array resize
   @0x1408d1070 (241b): {arr@+0,count@+8} 0x20-elems {str16 @+0/+8, str obj @+0x10
   ctor 0x14017b550, subring @+0x10 clear 0x1408d1500}, exact-count, 0 divs. */
/* s243: thread-object / thread-task-queue layouts (fresh bodies scratch/scan_h243.txt).
   mm_thread_object (vt 0x140b115d8, TD .?AUmm_thread_object@@ @0x140cda788):
   {u32 handle@+0x08, u32 tid@+0x0c, u32 started@+0x10 (join-zeroed @cac4-c7,
    ctor-set @17d34f), mutex@+0x20, u8 stop@+0x70 (set @cde1 under lock),
    str16 name{ptr@+0x78,len@+0x80}}. Base dtor tail @0x14017cc60 requires
    started==0 else noreturn abort 0x1409b75b8. Slots: 0 stub 08fce0,
    1 = 0x14017ce10, 2 stub; vt has 3 slots only (slot3+ are TD-name bytes).
   mm_thread_task (vt 0x140b6d360, TD .?AUmm_thread_task@@ @0x140cd5ac0,
   size 0xb8-eq via sized-free @d1e1): {vptr@+0x0, u32 state@+0x8
   (0=queued via 17d010, 1=done via worker xchg @d7d9, 2=cancelled via
   shutdown xchg @17d4c0), mutex@+0x10, mm_signal@+0x60 {vt, cv@+0x68},
   u8 queued@+0xb0 (1 at submit @d59a unlocked, 0 after execute @d78d)}.
   Slot0 = deleting-dtor pair head @0x14017d1c0; slot1 = execute (stub here).
   thread_task_queue (embedded, size >=0xf0): {handle block @+0x0 (same
   +0x08 tid / +0x10 started shape -- ctor @17d345/34f, join via 17ca90),
   ring{ptr@+0x18, cap@+0x20, head@+0x24 LIVE-written by consumer @d73c,
   count@+0x28}, in-flight task@+0x30, mutex@+0x38, mm_signal@+0x88
   {vt@+0x88, cv@+0x90}, u8 shutdown@+0xd8, str16 name@+0xe0}.
   Worker spawn (ctor @17d220): heap 0x10 wrapper {queue, fn=17d660}
   -> trampoline 0x140956750 via 0x1409b771c @d313.
   global_render_counter block @0x140d07a40 (guard @0x140d02030): dword
   counter array; +0x1c = uploaded-element counter (geom), +0x08/+0x20 =
   texture inc/dec pair -- adjusted at resource birth/death/upload only. */
/* s244: count-family 0x118 ring element + reserve (0x140672700/672990/672c50 pushes,
   0x1408b0660 reserve, 0x1408e47c0 resize_118).
   Element 0x118 (280B): +0x00 elem ptr, +0x08 =0, +0x10/+0x50 two 0x40 matrix
   blocks (double->float16 packs), +0x90..0xb8 AABB-ish doubles (672700/672990
   only; 672c50 has NO such block), +0xc4 float, +0xc8 int, +0xd4/+0xd5 bytes
   (672700/672c50) or +0xd8 squared-dist float (672990 only) + +0xdc byte,
   +0xe0 float (672c50 only) / +0xe4 (init), +0xe8/+0xf8 sub-arrays via
   0x1408d1620 setcap, +0x108 int, +0x10c int (-1 default in reserve tail),
   +0x110 float. Reserve tail zeroes +0xe8..+0x110 band; elem init
   0x1408b0700 sets visibility flag +0xc0=1 (element head, H:88).
   Ring header {buckets@+0, cap@+8, head@+0xc, count@+0x10}: reserve head
   LOAD-only; resize head=0 normalize @0x1408e487d. Div @0x1408b06a0 STAYS DIV. */
/* s245: physics-event node + slot-ring block + logic-event queue + hash-ring pair
   (fresh bodies scratch/scan_h245.txt).
   event_set_constraint_hinge_set_frames node (0x110 alloc @0x1401a8d80):
   {vptr@+0x0 (base event vt 0x140b560a8 -> derived vt 0x140b9b960, TDs fresh
   .?AUevent@mm_physics_scene@@ / .?AUevent_set_constraint_hinge_set_frames@
   mm_physics_scene@@), joint ptr@+0x08, matrixA double[16]@+0x10,
   matrixB double[16]@+0x90}; pushed into dispatch ring at owner+0x30
   {buckets@+0x30, cap@+0x38, head@+0x3c LOAD-only, count@+0x40}.
   Slot-ring block (0x70 zeroed @0x1402f5860 empty/overflow legs):
   {u64@+0x00, u64@+0x08, T28 vertex ring@+0x10 {buckets@+0x10,cap@+0x18,
   head@+0x1c,count@+0x20}, u16 counter@+0x20 (checked +6<=0xffff),
   T2 idx ring@+0x28 {buckets@+0x28,cap@+0x30,head@+0x34,count@+0x38},
   u64 tail@+0x40..0x68 zeroed}. Vertex elem 0x1c: floats @+0/+4/+8,
   dword -1@+0xc, word 0xffff@+0xd, byte 0xff@+0xf, floats @+0x10/+0x14/+0x18.
   Logic-event queue owner (0x140694230): ring{buckets@+0,cap@+8,head@+0xc
   LIVE-written @0xe2,count@+0x10} in queue struct; sync block at owner+0x18
   {mutex@+0x18, condvar@+0x68 (owner+0x50), generation@+0x98, submitted@+0x9c}.
   Hash rings: header {buckets@+0,cap@+8,head@+0xc,count@+0x10}; 0x28 elem
   append (0x1408b9100, zero @+0/+8/+0x10 only); 0x30 elem clear
   (0x1408b9170: free if [elem+0x18]!=0, zero [elem+0x20] -- NOT +0x18). */
// s246 blocks (H session 246, 2026-12-10): profiler finish cell, heightfield plane sample, T60 append, T56 particle tail, f0 subobj clear.
typedef struct pw_h_profiler_timing_owner_partial {
    void *entries;      // +0x18 qword: entry array base (outer = base + idx*0x58)
    int32_t count;      // +0x20 dword: outer count gate (idx < count)
    uint8_t _pad28[4];  // +0x24..0x27
    // +0x28: plain mutex (acquire 0x14095e8d0 @0x1401ace73, tail-release 0x14095e8f4 @0x1401aced0)
    // outer entry stride 0x58 {stamp_array_ptr@+0, samples@+8 (inner idx = samples-1, slot = inner*64)}
} pw_h_profiler_timing_owner_partial;
typedef struct pw_h_heightfield_plane_partial {
    float origin_x;     // +0x00
    float origin_z;     // +0x04
    int32_t cols;       // +0x08 dword (extent = cols * cell_x)
    int32_t rows;       // +0x0c dword (extent = rows * cell_z)
    float cell_x;       // +0x10
    float cell_z;       // +0x14
    uint8_t flat_flag;  // +0x18 byte: !=0 -> fast path returns plane_h
    int32_t plane_h;    // +0x2c dword: fast-path height bits copy to *out
    // +0x40: has-grid flag (==0 -> fail)
    // +0x48: cell array base; cell stride 0x88 {h@+0x70 double-ish, fx@+0x78, fz@+0x80, scale@+0x7c}
} pw_h_heightfield_plane_partial;
// T60 append ring header (same generic shape): {buckets@+0, cap@+8, head@+0xc, count@+0x10}, elem 0x3c.
// T56 particle elem stride 0x38 (imul @0x1402fc8db); pop head LIVE-written @0x1402fc8fa.
// f0 subobj rings: @+0xa8 {arr,cap@+0xb0,head/count@+0xb4}, @+0x78 {arr,cap@+0x80,head@+0x84,count@+0x88} elem 0x38,
//   @+0x60 {arr,cap@+0x68,head/count@+0x6c}; 8 ptr slots @+0x20..+0x58 step 8 (tree-clear 0x1408f0bc0, sized-free 0x40);
//   lead {arr@+0, cap@+8, count@+0x10} with head@+0xc zeroed only on the [rbx+8]==0 leg @0x1408dede8.
/* s247: slot-direction tables, cfg-particle elem, T24/T40 append + erase layouts (scan_h247.txt).
   Direction fn 0x1402f8d40: type {code@+0x38 dword (0..0x42), face@+0xc dword (class0 0..5),
   matrix@+0x14 (passed to 0x14017a9a0)}; byte table @0x1402f92c4 (67B: classes 0..10),
   RVA tables @0x1402f9298 (11 entries, base imagebase) / @0x1402f9308 (6 entries).
   Out float3 {x@+0, y@+4, z@+8} at rdx.
   Cfg-particle elem 0x78 (0x1402fdbc0 tail): {age u16@+0, life u16@+2 (via [rcx-0x66]),
   alive byte@+4, pos double[3]@+8, vel float@+0x18..0x20, damp-scaled tails@+0x24..};
   cfg {arr@+0x38, count@+0x40 dword, spread@+0x48 float}; src ring {buckets@+0, cap@+8,
   head@+0xc, count@+0x10} elem 0x18 (lea*3).
   T24 append ring header {buckets@+0,cap@+8,head@+0xc LOAD-only,count@+0x10} elem 0x18
   zeroed full; grower resize24 0x1408e1930 (head=0 normalize).
   T40 append ring header same shape, elem 0x28 {zero@+0/+8/+0x10, 1.0f@+0x18, 1.0f-pair@+0x1c};
   grower resize40 0x1408e1290. Clear twin @0x1408cb6b0 walks div-per-elem.
   Erase fn 0x1408bd120: same T24 header, head LOAD-only @0x1408bd140. */
typedef struct pw_h_slot_direction_type_partial {
    int32_t face_code;  // +0x0c dword: class0 inner switch 0..5 (default -> {1,0,0})
    // +0x14: matrix block base (lea rcx,[rdx+0x14] -> 0x14017a9a0)
    int32_t type_code;  // +0x38 dword: 0..0x42 outer class via byte table @0x1402f92c4
} pw_h_slot_direction_type_partial;
typedef struct pw_h_particle_cfg_elem78_partial {
    uint16_t age;       // +0x00 word (inc @0x1402fdc2a)
    uint16_t life;        // +0x02 word (cmp @0x1402fdc35)
    uint8_t alive;       // +0x04 byte (cleared @0x1402fdc3b on expiry)
    // +0x08: pos double[3] @+8.. (complex of lanes; vel floats @+0x18..0x20 addsd-integrated)
    // orientation block @+0x20..0x4c written by sin/cos leg on spawn/orient path
} pw_h_particle_cfg_elem78_partial;
// T24/T40 ring headers (generic): {buckets@+0, cap@+8, head@+0xc, count@+0x10};
// append head LOAD-only (dec-in-reg); erase head LOAD-only @0x1408bd140.
/* s248: slot_array8 ptr-ring remove, sparse-grid owner, slot160 append, pop-front free16, list_item dtor (scan_h248.txt).
   T8 ptr ring header {buckets@+0, cap@+8, head@+0xc, count@+0x10} elem = ptr (erase 0x1408be090 head LOAD-only;
   pop-front 0x1408d3fa0 head LIVE-written @d3fdd). Erase chain node {next@+0x18, prev@+0x10} sized-free 0x20.
   Sparse-grid owner {root[8]@+0x08..+0x40 step 8, count@+0 dword}; destroy callee 0x1408e8880(size 0x200).
   T160 ring header same shape, elem 0xa0 {dword0@+0, 1.0@+8, zeros, 1.0@+0x30, 1.0@+0x58, 1.0@+0x80};
   grower ring160_realloc 0x1408e98f0. Pop-front sized-free imm 0x10 unconditional.
   List_item dtor obj 0x88: {str16 ptr@+0x58, len@+0x60}; base dtor 0x1401e0530. */
typedef struct pw_h_slot_array8_ring_partial {
    void **buckets;     // +0x00
    int32_t cap;        // +0x08 dword
    int32_t head;       // +0x0c dword (LOAD-only in erase @be09f; LIVE in pop-front @d3fdd)
    int32_t count;      // +0x10 dword
} pw_h_slot_array8_ring_partial;
typedef struct pw_h_sparse_grid_owner_partial {
    int32_t count;      // +0x00 dword (zeroed @bdd2b)
    // +0x08..+0x40: 8 root cell pointers step 8
} pw_h_sparse_grid_owner_partial;
// T160 elem 0xa0: dword @+0x00 zero, doubles 1.0 @+0x08/+0x30/+0x58/+0x80, zeros elsewhere (slot_array160_push_back_init_a0).
// List_item (dropdown, 0x88): str16 ptr @+0x58, str16 len @+0x60 (zeroed by dtor @ee014).
/* s249: holder assign/release family (scan_h249.txt).
   0x4a0 ctx object (destroy 0x1408d4cd0): {subclear@+0x60, str ptr@+0x488, str len@+0x490};
   slot replace stores new after destroy (null leg pure store).
   Refcounted holder pair (assign fns 0x1408d9250/0x1408ec420/0x1408eca40): holder {payload@+0 ptr,
   refcount@+8 dword (dec/inc at assign, destroy at 0)}; payload 0x70 sized-free imm (ec420 @ec496,
   eca40 @ecada); holder sized-free imm 0x10. Twin destroy callees: ec420 -> 0x1401ad270(+0x68) +
   0x1408d9470(+0x10); eca40 -> 0x1408d8d70(+0x18) + 0x1408d8d70(+0x00). d9250 derefs src slot rdx=[rdx]
   then tail-jmps generic assign 0x1408eccd0; null leg dec + sized-frees imm8/imm0x10, dst zero only.
   Cone-twist payload (0x1408da430): holder {payload@+0}; payload {subobj@+0x18 slot0-dispatch};
   sized-free imm 0x120; dup [payload+0x18]=0 stores @da45d/@da465.
   Frag2 clear-walk @0x1408ec4d0 (T38 ring): {buckets@+0, cap@+8, head@+0xc, count@+0x10} elem +0x38
   {ptr@+0x18 freed, ptr@+0x20 zeroed}; div per elem @ec4f7. */
typedef struct pw_h_refcounted_holder_pair_partial {
    void *payload;      // +0x00: 0x70 payload (assign/release destroy leg)
    int32_t refcount;   // +0x08 dword: dec on release, inc on store; destroy at 0
} pw_h_refcounted_holder_pair_partial;
typedef struct pw_h_ctx4a0_partial {
    // +0x60: sub-object cleared via 0x1408ed1f0
    // +0x488: owned string ptr (freed via 0x1409b6ac0 if nonnull)
    // +0x490: string len (zeroed @0x1408d4d05)
} pw_h_ctx4a0_partial;
// Cone-twist payload 0x120: {subobj ptr @+0x18 (slot0 deleting-dispatch edx=1, then zeroed x2)}.
// T38 clear ring (frag2 @0x1408ec4d0): elem 0x38 {ptr@+0x18, ptr@+0x20};
typedef struct pw_h_t38_clear_ring_partial {
    void **buckets;     // +0x00
    int32_t cap;        // +0x08 dword (divisor @0x1408ec4f7)
    int32_t head;       // +0x0c dword (zeroed via qword @0x1408ec53b on cap==0 leg)
    int32_t count;      // +0x10 dword
} pw_h_t38_clear_ring_partial;
/* s250: lua index2addr / CRT vfprintf wrapper / ticket gate / VFS copyout / UI elem init (scan_h250.txt).
   lua_index2addr (0x140097910, no .pdata, 106b int3-bounded): L {top_limit@+0x10, stack_arr@+0x20->{base}, extra@+0x18};
   idx zones: >0 arr+idx*16 (dummy 0x140addd50 on overflow), negative split at 0xfff0b9d8, node0 byte+0xa check.
   crt_vfprintf_wrapper (0x140099260, 68b): lock via 0x14008df20 ([rax] stream), va_list stack buf rsp+0x60, core 0x1409ad5bc.
   ticket gate (0x140174fb0, 70b): {condvar@+0x50, ticket@+0x98 dword inc}; trylock 0x14095e8d0, signal 0x14095ebc4, unlock-tail 0x14095e8f4.
   VFS cache (0x140183bc0/0x140183600): cache {ticket@+0x9c inc, bound@+0x98 cmp}; resolver takes mode byte + temp/out str16.
   UI text elem (0x1401b9fd0): header {f64 1.0@+0, qword0@+8/+0x10, f@+0x18=1.0, qword0@+0x20/+0x28}; elems 4x5B @+0x30 {i32=-1@+0,u8=0@+4} via 0x1401ba070. */
typedef struct pw_h_lua_state_index_partial {
    // +0x10: stack top limit ptr (unsigned compare @0x140097925)
    // +0x18: pseudo-index extra base (+0x40 result @0x14009794a)
    // +0x20: ptr to {base ptr @+0} -- elem stride 0x10 (16B TValue-class nodes)
} pw_h_lua_state_index_partial;
typedef struct pw_h_ticket_gate_partial {
    // +0x50: signal target (lea @0x140174fd7 -> 0x14095ebc4)
    int32_t ticket;       // +0x98 dword: inc @0x140174fd1 (advance leg)
} pw_h_ticket_gate_partial;
typedef struct pw_h_ui_text_elem5_partial {
    int32_t v0;           // +0x00: -1 init (ctor 0x1401ba070)
    uint8_t v1;           // +0x04: 0 init
} pw_h_ui_text_elem5_partial;
typedef struct pw_h_ui_text_member_block_partial {
    // +0x00: qword 0x3f800000 (float pair {0.0,1.0})
    // +0x08/+0x10/+0x20/+0x28: zero qwords; +0x18: 1.0f
    pw_h_ui_text_elem5_partial elems[4];  // +0x30: 4x5B init via 0x1401ba070 loop @0x1401ba010
} pw_h_ui_text_member_block_partial;
/* s251: flag-bit helpers / deflate stream / mount singleton / ring count / value noise / lua arg queue (scan_h251.txt).
   Flag helpers: 32b dword {flags@+0} (set/clear 0x14017b2d0 bts/btr 5-bit mask, no-store clear),
   64b qword twin test 0x14017b300 (shl 6-bit mask, seta).
   Deflate stream state 0x4df78 (alloc via indirect rax fallback 0x14017d850, window 0x7080,
   byte +0x84==1 finish check); io_len(ptr) in/out via [rdx].
   Mount singleton ring @0x140cfed30 {arr@+0,cap@+8,head@+0xc,count@+0x10} elem 0x10 {strptr@+0,len@+8};
   TLS guard slot4 dword @0x140d00714; getter 0x140182900 (112b); push-unique frag2 0x140182970.
   Ring header {buckets@+0,cap@+8,head@+0xc,count@+0x10} -- count getter 0x14019dd90 = [rcx+0x10].
   Value-noise scale pair {sx@+0,sy@+4} i32; extra r9/stack args unused in body.
   Lua arg elem 0xb8 {tag doubles 1.0@+8/+0x30/+0x58/+0x80, zeros, str16@+0xa0}; queue header ring shape. */
typedef struct pw_h_ring_header_partial {
    void *buckets;      // +0x00
    int32_t cap;        // +0x08 dword (divisor @0x1408d5564)
    int32_t head;       // +0x0c dword (LOAD-only in append @d555b)
    int32_t count;      // +0x10 dword (getter 0x14019dd90)
} pw_h_ring_header_partial;
typedef struct pw_h_mount_ring_singleton_partial {
    void *arr;          // +0x00 @0x140cfed30 (16B str16 entries)
    int32_t cap;        // +0x08 @0x140cfed38 (divisor @0x140182a5c/@b1b)
    int32_t head;       // +0x0c @0x140cfed3c
    int32_t count;      // +0x10 @0x140cfed40
} pw_h_mount_ring_singleton_partial;
typedef struct pw_h_lua_arg_elem_b8_partial {
    // +0x08/+0x30/+0x58/+0x80: 1.0 doubles (0x3ff0000000000000 init @0x1408d5578+)
    // +0x98: tag qword field of consumer shape (writers at call sites, not this push fn)
    // +0xa0: str16 {ptr@+0xa0,len@+0xa8} zeroed + str-reset 0x14017b550 @0x1408d55d5
} pw_h_lua_arg_elem_b8_partial;
typedef struct pw_h_value_noise_scale_pair_partial {
    int32_t sx;         // +0x00 (divss divisor @0x1401e753a)
    int32_t sy;         // +0x04 (divss divisor @0x1401e7569)
} pw_h_value_noise_scale_pair_partial;
/* s252: inflate stream wrapper / mount dedup-insert / user-folder / VFS read-resolve-exists-write-ensure / subview bind (scan_h252.txt).
   Inflate stream object 0xab10: {next_in-ish@+0 dword=0, avail@+0x2af8=0, state@+0xab0c=1, +0x2b00=1, +0x2b08=0xf};
   stack ctx @rbp-0x60 {src@-0x60, avail@-0x58 dword, dst@-0x50, *io_len@-0x48 dword, produced@-0x44}.
   Mount ring global @0x140cfed30 {arr@+0x140cfed30,cap@+0x140cfed38,head@+0x140cfed3c,count@+0x140cfed40}
   (same header as s251 getter; push-unique elem 0x10 {strptr@+0,len@+8,cap@+0xc}).
   Lock-cache ticket block (183350/183e00/183600/1838e0 family): {condvar@+0x50, serving@+0x98 dword, claim@+0x9c dword};
   lock held only for claim/serve legs, probe/read/mkdir runs unlocked (release-before-work).
   Resolve modes cl: 0="system/", 1="rom/", 2/3=identity, 5="rom/"+mount-search(last-hit wins, no break), >5=tail normalize.
   Exists-check jt @0x1401835e0: {0,1,5}->0x1401833ee, {2,3}->0x14018349b, {4}->0x140183529; eax 0=exists/1=missing.
   Subview bind tail: h operand w-derived (r9d=half-w @0x14066e37e) -- shipped form, not claimed bug. */
typedef struct pw_h_inflate_stream_ctx_partial {
    void *src;            // @rbp-0x60 (r8 stored @0x14017dd6d)
    uint32_t avail;       // @rbp-0x58 dword (r9d @0x14017dd67)
    void *dst;            // @rbp-0x50 (rcx stored, never null-checked @0x14017dd8d)
    uint32_t *io_len;     // @rbp-0x48 dword ptr ([rdx] in, written on success @0x14017de41)
    uint32_t produced;    // @rbp-0x44 (written by core 0x14017da90)
} pw_h_inflate_stream_ctx_partial;
typedef struct pw_h_vfs_lock_cache_partial {
    // +0x50: condvar (95ec38 wait / 95ebc4 signal via lea [rbx+0x50])
    int32_t serving;      // +0x98 dword: cmp target (claim wait) / inc on serve
    int32_t claim;        // +0x9c dword: inc on entry (@0x140183398+ family)
} pw_h_vfs_lock_cache_partial;
typedef struct pw_h_vfs_path_pair_partial {
    void *ptr;            // +0x00 str16/blob payload ptr
    uint32_t len;         // +0x08 dword len (read/write target @0x140182d88 / @0x140182ede)
    uint32_t cap;         // +0x0c dword (reserve cap @0x140182b3d family)
} pw_h_vfs_path_pair_partial;
typedef struct pw_h_render_subview_dims_partial {
    uint32_t fbo;         // +0x28 (BindFramebuffer edx @0x14066e349, nonzero arm only)
    uint32_t w;           // +0x2c (half-w reused for h @0x14066e373)
    uint32_t h;           // +0x30 (read only on nonzero arm @0x14066e352)
} pw_h_render_subview_dims_partial;
/* s253: VFS write/resolve family / audio buffer trio / user-folder wide base / spatial drain arm (scan_h253.txt).
   Write-ticket block 1838e0 (same 95e-family as s252): {condvar@+0x50, serving@+0x98, claim@+0x9c};
   mode chain 0/1->write, 2/3->write, 4->al=0 no-I/O, >=5->al=1 no-I/O; wb literal @0x140ae7948.
   Audio buffer obj 0x14 {id@+0 u32, frames@+4, freq@+8, size@+0xc, valid@+0x10 u8}; formats MONO16=0x1101, STEREO16=0x1103.
   User-folder wide base 1f43e0: override probe 1f4350 ({ptr@+0,len@+8} wide str16, len==0 = unset);
   SHGetFolderPathW [0x140a97860] csidl 0x801a; sentinel "\\" @0x140b93040 wide-len 12.
   Spatial drain ctx ring @[rdx+0x1d8] {arr@+0x1d8,cap@+0x1e0,head@+0x1e4,count@+0x1e8}; elem word@+0x80 key, ptr@+0x98,
   state pair @[r8+0xeec0..eec8/eed0]; cell quantize *0.001 [0x140bb4260] + 0.5 [0x140bb4580] + *1000 [0x140bb4938]. */
typedef struct pw_h_audio_buffer_obj_partial {
    uint32_t id;          // +0x00: alGenBuffers out / alBufferData ecx
    uint32_t frames;      // +0x04: size>>1 (mono) or >>2 (stereo)
    uint32_t freq;        // +0x08: sample rate ([rsp+0x20] stack arg to alBufferData)
    uint32_t size;        // +0x0c: byte size (2*ch*frames @0x1401a9677)
    uint8_t valid;        // +0x10: 1 after upload if alGetError==0, else 0 (@0x1401a9817/@983a)
} pw_h_audio_buffer_obj_partial;
typedef struct pw_h_user_folder_base_partial {
    // Wide str16 out via 8edbb0/93b5e0; override cached by 1f4350 (len@+8==0 means unset @0x1401f4412)
    // narrow twin @0x140182b90 is a SEPARATE body (SHGetFolderPathA [0x140a97878], x1 caller) -- do not merge
} pw_h_user_folder_base_partial;
typedef struct pw_h_vfs_write_ticket_partial {
    // +0x50: condvar (95ec38/95ebc4); +0x98: serving (inc on serve); +0x9c: claim (inc on entry)
    // Local re-declaration of s252 lock-cache shape under write-lane offsets (identical fields).
} pw_h_vfs_write_ticket_partial;
/* s254: physics-event record pair (0x30 zero-gated / 0x18 tier2) + named-bool accessor + app teardown legs + WAV bidirectional leaves (scan_h254.txt).
   Record 0x1a7320 (0x30): {vt(0x140b8eb88 event_set_impulse)@+0, payload@+8, vecA(12B qword+dword)@+0x10, vecB@+0x1c, flag@+0x28};
   zero-gate on vecA (3x ucomiss vs 0.0, NaN allocates). Dead stamp base vt 0x140b560a8 recorded.
   Record 0x1a7810 (0x18): {vt(0x140aef448 event_set_activate)@+0, payload@+8, zero@+0x10};
   ring owner [rcx+0x30] {buf@+0,cap@+8,head@+0xc,count@+0x10}; grow 8e2260 max(2cap,0x20).
   Named-bool 192ce0: mode byte [ctx+0x498]; read uses find 8da990 + "true"@0x140ae221c 5B compare; write allocs 0x38 node via 8ed140.
   App teardown 1bea60: legs app+0x908->1bc010, app+0x2c8->1bbf60, app+0x1a0 rings, app+0xa8->17d3c0, app+8 locks; no stamp/self-free.
   WAV leaves 193d50 (RIFF12: 7 bytes + dword@+4) / 193f20 (fmt16: 4 words + 2 dwords): stream {cursor@+8, remaining@+0x10, mode@+0x14}; pdata-less -- file as label. */
typedef struct pw_h_event_record_30_partial {
    void *vt;          // +0x00: 0x140b8eb88 (TD .?AUevent_set_impulse@mm_physics_scene@@, COL 0x140bc2320)
    void *payload;     // +0x08: rdx stored verbatim (@0x1401a7390)
    double vec_a_lo;   // +0x10: movsd [rdi] (@0x1401a7394)
    uint32_t vec_a_hi; // +0x18: dword [rdi+8] (@0x1401a73a0); vecA gate reads floats @+0/+4/+8 of src
    double vec_b_lo;   // +0x1c: movsd [rsi] (@0x1401a73a3)
    uint32_t vec_b_hi; // +0x24: dword [rsi+8] (@0x1401a73ac)
    uint8_t flag;      // +0x28: stack byte [rsp+0x50] (@0x1401a73b7)
} pw_h_event_record_30_partial;
typedef struct pw_h_event_record_18_tier2_partial {
    void *vt;          // +0x00: 0x140aef448 (TD .?AUevent_set_activate@mm_physics_scene@@, COL 0x140bf3a10)
    void *payload;     // +0x08: rdx (@0x1401a784c)
    uint64_t zero;     // +0x10: 0 (@0x1401a7850)
} pw_h_event_record_18_tier2_partial;
typedef struct pw_h_wav_stream_ctx_partial {
    void *cursor;      // +0x08: transfer cursor (inc/add on success legs only)
    uint32_t remaining; // +0x10: guarded vs 1/2/4 before each field transfer
    uint8_t mode;      // +0x14: 0=read cursor->out, !=0=write out->cursor (write dead on sole WAV caller)
} pw_h_wav_stream_ctx_partial;
typedef struct pw_h_riff_hdr12_partial {
    uint8_t tag[4];    // +0x00..+0x03: byte legs @0x140193d50 (+0/+1/+2/+3)
    uint32_t size;     // +0x04: dword leg (guard 4 @0x140193e22)
    uint8_t fourcc[4]; // +0x08..+0x0b: byte legs (+8/+9/+0xa/+0xb)
} pw_h_riff_hdr12_partial;
typedef struct pw_h_wav_fmt_partial {
    uint16_t format;   // +0x00: word leg (guard 2 @0x140193f2c)
    uint16_t channels; // +0x02: word leg (guard 2 @0x140193f60)
    uint32_t rate;     // +0x04: dword leg (guard 4 @0x140193f96)
    uint32_t byte_rate; // +0x08: dword leg (guard 4 @0x140193fc8)
    uint16_t block;    // +0x0c: word leg (guard 2 @0x140193ffa)
    uint16_t bits;     // +0x0e: word leg (guard 2 @0x14019402a)
} pw_h_wav_fmt_partial;
/* s255 blocks: stream16 exchange, blob ptr/len, host packet queue, particle rings */
struct h255_net_stream_desc { /* {cursor@+8, remaining@+0x10, mode@+0x14}; buf base implied by cursor start */
  void *pad0;          /* +0x00 unobserved in 1889c0/188f40 bodies */
  uint8_t *cursor;     /* +0x08 */
  int32_t remaining;   /* +0x10 */
  uint8_t mode;        /* +0x14: 0=read, !=0=write */
};
struct h255_str16 { /* string16 operand of 1889c0 */
  char *buf;           /* +0x00 */
  int32_t len;         /* +0x08 */
  int32_t cap;         /* +0x0c (header shape per F/G call-site walks) */
};
struct h255_blob_ptr_len { /* blob operand of 188f40 */
  void *ptr;           /* +0x00 */
  uint32_t len;        /* +0x08 */
};
struct h255_host_packet_queue { /* queue operand of 189280 (caller holder+0x98) */
  void **arr;          /* +0x00 */
  int32_t cap;         /* +0x08 */
  int32_t head;        /* +0x0c: LIVE-written on pop @189311 */
  int32_t count;       /* +0x10 */
  uint8_t pad18[8];    /* +0x14.. (mutex at +0x18) */
  uint8_t mutex[0x18]; /* +0x18 plain mutex (95e8d0/95e8f4) */
};
struct h255_packet_payload_30 { /* tier-2 payload freed by 189280 stale-out leg */
  void *vptr;          /* +0x00 */
  void *pad8;          /* +0x08 unobserved */
  void *pad10;         /* +0x10 unobserved */
  void *ptr18;         /* +0x18 freed when len20!=0 @189357 */
  int32_t len20;       /* +0x20 */
}; /* sized-free 0x30 @18936d */
struct h255_ptr_ring_common { /* generic {arr,cap,head,count} used by fe790/ff810/ffdf0 legs */
  void *arr;           /* +0x00 */
  int32_t cap;         /* +0x08 */
  int32_t head;        /* +0x0c */
  int32_t count;       /* +0x10 */
};
struct h255_particle_spawn_obj_90 { /* 0x90 alloc in ff810 @ff890 */
  struct h255_ptr_ring_common ringB; /* +0x00 stride-0x38 child ring (grow 8e2470) */
  uint8_t pad18[0x10]; /* +0x18.. */
  uint8_t geom30[0x10]; /* +0x30 ensure-geometry slot (20ff20) */
  uint8_t geom40[0x10]; /* +0x40 ensure-geometry slot (20ff20) */
  double aabb_min[3];  /* +0x58 pos-spread min (movups+movsd @ff948/4c) */
  double aabb_max[3];  /* +0x70 pos+spread max (@ff970/74) */
  uint8_t flag88;      /* +0x88 =0 @ff922 */
}; /* ~0x90; exact tail unobserved beyond +0x88 */
struct h255_particle_child_38 { /* ring-B elem in ff810, stride 0x38 (imul @ffc14) */
  double pos[3];       /* +0x00 copied from spawn pos @ffbc0-b38 */
  float vel18;         /* +0x18 */
  float vel1c;         /* +0x1c */
  float vel20;         /* +0x20 */
  int32_t lifetime24;  /* +0x24 = (rand mod 0xf)+0xf @ffcf2 */
  uint8_t pad28[8];    /* +0x28..+0x30 */
  int32_t pad30;       /* +0x30 zeroed @ffc27 */
};
struct h255_particle_outer_elem { /* outer elem of ffdf0 (ring ptrs) */
  struct h255_ptr_ring_common ringA; /* +0x00? buckets@+0 stride 0x38 inner (head@+0xc live) */
  struct h255_ptr_ring_common ringB; /* +0x18 stride 0x28 inner (head@+0x24 live) */
  int32_t count28;     /* +0x28 */
};
/* ============ s256 (worker-H, 2026-12-10) ============ */
/* network_outgoing_state_serializer_a @0x14085f6a0 (36652b self):
   pdata 0x14085f6a0-0x1408685cc. Incoming event-dispatch loop:
   pop via 0x1408af670(stack+0xf0 ring) -> msg r12; wire type = [msg+8]-1
   cmp 0xc3 ja default-cont; JT @0x1408682bc unsigned-RVA table, 0xc4 entries
   (idx -> base+RVA), idx 0x07/0x5a/0x99 -> default tail 0x14085f978.
   Per-case converge 0x14085f978: inc [rbp+0xf8] counter, jmp loop head
   0x14085f7ad. Sole callers 0x14086ad53 (fixed_step 0x14086a4c0) +
   0x14086d343 (session_tick 0x14086cfa0). 3 int divs inside case bodies. */
struct pw_h_net_dispatch_ring_pop { /* pop helper shape (0x1408af670) */
  void *arr;        /* +0x00 */
  uint32_t cap;     /* +0x08 */
  uint32_t head;    /* +0x0c */
  uint32_t count;   /* +0x10 */
};
/* network_host_peer_drain @0x140851de0 entry leg (frag2 0x140852eb0 separate):
   peer ring api+0x190 {arr+0x190,cap+0x198,head+0x19c,count+0x1a0};
   per-peer incoming ring peer+0xc0 {arr,cap+8,head+0xc,count+0xd0};
   peer session record fields touched: +0x80 peer_id, +0x88 name str16,
   +0x90, +0xa0 loaded, +0xa2/+0xa3 auth bytes, +0x140 steam id. */
struct pw_h_net_peer_record_head {
  uint8_t _pad00[0x80];
  uint16_t peer_id;      /* +0x80 */
  uint8_t _pad82[6];
  void *name_buf;        /* +0x88 (str16) */
  uint32_t name_len;     /* +0x90? (len at +0x90 seen via [r13+0x90]) */
  uint8_t _pad94[0x0c];
  uint8_t loaded;        /* +0xa0 */
  uint8_t pad_a1;
  uint8_t auth_a2;       /* +0xa2 */
  uint8_t auth_a3;       /* +0xa3 */
};
/* mesh temp buffer (reserve36/12 twins, 181b each):
   {buf1@+0, cap1_bytes@+8, buf2@+0x10, cap2_elems@+0x18,
    n1@+0x20, n2@+0x24}. reserve36: cap1=n1*36; reserve12: cap1=n1*12;
   both cap2=n2*2. Echo-guarded free+alloc on cap change (align 0x10). */
struct pw_h_mesh_temp_buffer {
  void *buf1;        /* +0x00 */
  uint32_t cap1;     /* +0x08 bytes */
  void *buf2;        /* +0x10 */
  uint32_t cap2;     /* +0x18 elements*2 */
  uint32_t n1;       /* +0x20 */
  uint32_t n2;       /* +0x24 */
};
/* geometry event pair @0x1408fffc0: events 0x28B:
   {vt@+0, holder@+8, temp_qword@+0x10, temp_dword@+0x18,
    tag@+0x20 (from temp+0x20 / temp+0x24), kind@+0x24 (0x24 on ev1 only)}.
   ev1 vt 0x140b6abe8 TD event_update_object_geometry_vertex@c_resource_manager_deferred
   slot0=0x140210f00 slot1=0x14020f600; ev2 vt 0x140b6e558 TD ..._index slot1=0x14020f670. */
/* host entry destroy @0x1408dea40 (135b): entry object rcx;
   member ring @rcx+0xe8 {buf@+0x100 (abs +0x1e8), count@+0x108};
   clears via 0x14095c928(elem_size 0x20/0x18, dtor 0x14018e090 / 0x14018e060). */
/* ============ s257 (worker-H, 2026-12-10) ============ */
/* steam_user_context_accessor @0x140189400 (25b): returns
   *SteamInternal_ContextInit(&desc@0x140cc56c8) -- User023 ctx
   (desc q0 = initializer 0x1401893d0). Mirror: friends accessor
   0x140189450 desc 0x140cc56b0 -- distinct desc, do not merge. */
/* steam_ugc_context_initializer @0x1401895d0 (39b): desc-callable
   factory: *ctx = FindOrCreateUserInterface(GetHSteamUser(),
   "STEAMUGC_INTERFACE_VERSION017"), no null test. Desc @0x140cc5690
   q0 = this fn; 0 E8 callers, descriptor-invoked only. */
/* mm_network_global_stats singleton @0x140d06780 (TLS-once getter
   0x140189630, 163b): mutex@+0x00 (_Mtx_init edx=2), counters
   zeroed as qwords @+0x50/+0x58/+0x60/+0x68:
   queued@+0x50, received@+0x54, overflow@+0x58, sent@+0x5c,
   polled@+0x60, clients@+0x64, hosts@+0x68, host_sessions@+0x6c.
   Guard dword @0x140d1cda8. */
struct pw_h_net_global_stats {
  uint8_t mutex[0x50];       /* +0x00 _Mtx (init edx=2 @0x140189680) */
  int32_t queued;            /* +0x50 */
  int32_t received;          /* +0x54 */
  int32_t overflow;          /* +0x58 (add @0x1401897b9) */
  int32_t sent;              /* +0x5c */
  int32_t polled;            /* +0x60 */
  int32_t clients;           /* +0x64 */
  int32_t hosts;             /* +0x68 */
  int32_t host_sessions;     /* +0x6c */
};
/* mm_network_stats_add_overflow_bytes @0x140189760 (118b): getter x2 +
   lock 0x14095e8d0 + add [stats+0x58],ecx + tail-jmp unlock. NO ret. */
/* mm_network_steam_session_query @0x140189b80 (206b): *out=0 first;
   desc {0x10,8,steam_id} on stack; ctx 0x140cc5728 (q0 init
   0x140189600); vcall [iface+0x28]; result 4/5 -> 0 (gone);
   result 3 && [rsp+0xb4]>0 -> *out=[rsp+0xb4] else *out stays 0; ret 1. */
/* mm_network_object_client_mark_session_failed @0x14018a010 (143b):
   client mutex @+0x210; if byte[+0x262]==0 { byte=1; dword[+0x264]=reason }
   NO ret (tail-jmp unlock). Reason consumed by client tick entry. */
/* ============ s258 (worker-H, 2026-12-10) ============ */
/* mm_network_object_client_teardown_notify @0x14018a580 (533b):
   stats clients-- [stats+0x64]; alloc 0x20 type-2 packet {type@+0,
   reason@+4} -> queue @client+0x268 (mutex @+0x280); Steam close
   vcall [iface+0x18] desc {0x10,8,[client+0x10]} result discarded;
   byte[client+0x261]=1 under mutex @client+0x210. */
struct pw_h_net_client_obj_teardown {
  uint8_t unk00[0x10];          /* +0x00 */
  uint64_t steam_target;        /* +0x10 close-session target */
  uint8_t mid[0x261-0x18];      /* +0x18 */
  uint8_t disconnected;         /* +0x261 (=1 at 0x14018a746) */
  uint8_t failed_latched;       /* +0x262 (see 0x14018a010) */
  /* +0x210 mutex, +0x268 packet queue in full client layout */
};
/* host session entry @stride 0x200 (create 0x14018ae40, 379b):
   key u16@+0x00 (trunc of inc [host+4]), steam_id@+0x08,
   tick10@+0x10, tick14@+0x14, close_stamp@+0x18, pending_word@+0x1c
   (write-only in host tick), closed byte@+0x20,
   inbound[8] stride 0x18 @+0x28 (ctor 0x14018dfa0),
   outbound[8] stride 0x20 @+0xe8 (ctor 0x14018dfc0),
   scratch@+0x1e8, len@+0x1f0, queued_total@+0x1f8. */
struct pw_h_net_host_session_entry {
  uint16_t key;                 /* +0x00 */
  uint16_t pad02;
  uint32_t pad04;
  uint64_t steam_id;            /* +0x08 */
  int32_t tick_last_inbound;    /* +0x10 (60s liveness) */
  int32_t tick_last_query;      /* +0x14 (1s cadence) */
  int32_t close_notify_ms;      /* +0x18 */
  int32_t pending_query_word;   /* +0x1c write-only in tick */
  uint8_t closed;               /* +0x20 */
  uint8_t pad21[7];
  uint8_t inbound[8*0x18];      /* +0x28 */
  uint8_t outbound[8*0x20];     /* +0xe8 */
  void *scratch_ptr;            /* +0x1e8 */
  uint32_t scratch_len;         /* +0x1f0 */
  uint32_t pad1f4;
  int32_t queued_total;         /* +0x1f8 */
};
/* mm_network_object_host_session_entry_close_notify @0x14018afc0
   (139b): if byte[entry+0x20]==0 { send type2 (0x140189a70);
   [entry+0x18]=now_ms; byte[+0x20]=1; 8x clear @+0xe8 stride 0x20;
   dword[entry+0x1f8]=0; } rcx unused. */
/* mm_network_object_host_remove_session_entry @0x14018b050 (1039b):
   find-by-key (u16@+0x00) in host ring {buf@+0x10,cap@+0x18,
   head@+0x1c,count@+0x20} stride 0x200; miss=silent ret;
   hit: stats sess--, Steam close, 3x 0x200 temp swap-remove,
   destroy 0x1408dea40 last, count--, shrink, type-1 push host+0x98. */
/* mm_network_object_host_tick @0x14018bbc0 (1461b): state@+0x00
   (0 pop->1, 1 cmd-loop + per-entry flush/query/overflow/60s,
   2 expiry->teardown); host ring @+0x10 stride 0x200, pending
   key-ring @+0x28 {buf,cap@+0x30,head@+0x34,count@+0x38},
   cmd ring @+0x98 (mutex @+0xb0). Ret 1 live / 0 dead. */
/* mm_network_object_host_mutex_dtor_and_queue_clear @0x14018c310
   (46b, EH funclet, NO ret): save host+0x18 (mutex @host+0xb0) to
   EH record, call mutex-dtor 0x14095e88c, tail-jmp clear_a
   0x1408db510. Twin @0x14018c340 -> clear_b 0x1408db5d0. */
/* ============ s259 (worker-H, 2026-12-10) ============ */
/* mm_network_reassembly_buffer element (0x18 stride, eh-vector):
   ctor 0x14018dfa0 zeroes {buf@+0 qword, total_len@+8 dword,
   tail qword@+0x10}; +0xc high lane untouched by ctor.
   dtor 0x14018e060 (46b): if total_len!=0 && buf!=0 { free(buf);
   buf=0; len=0; } -- zeroing inside free fallthrough only.
   Used at host entry+0x28 x8 and client+0x18 x8. */
struct pw_h_net_reassembly_elem {
  void *buf;                 /* +0x00 */
  uint32_t total_len;        /* +0x08 */
  uint32_t tail0c;           /* +0x0c (ctor leaves high half) */
  uint64_t received_seq;     /* +0x10 */
};
/* mm_network_channel_queue element (0x20 stride, eh-vector):
   ctor 0x14018dfc0 zeroes {buf@+0 qword, cap@+8 qword (covers
   head@+0xc), count@+0x10 dword, qword@+0x18}; +0x14 pad lane
   untouched by ctor. dtor 0x14018e090 (20b trampoline) ->
   ring_queue_0x10_ptr_len_clear 0x1408db390.
   Used at host entry+0xe8 x8 and client+0xd8 x8. */
struct pw_h_net_channel_elem {
  void *buf;                 /* +0x00 ring {ptr,len} elems 0x10 */
  uint64_t cap_head;         /* +0x08 cap@+8, head@+0xc */
  uint32_t count;            /* +0x10 */
  uint32_t pad14;            /* +0x14 (ctor leaves high half) */
  uint64_t tail18;           /* +0x18 */
};
/* mm_network_client_queue_container_dtor @0x14018e110 (91b, NO ret):
   block = client+0x268; cmd queue @block+0x68 (mutex block+0x80,
   clear_c 0x1408db790), packet queue @block+0x00 (mutex block+0x18,
   tail-jmp clear_a 0x1408db510), in that order.
   mm_network_object_client_dtor @0x14018e1a0 (244b, sole ret
   @0x14018e293): unregister vt 0x140b9f918 @+0x348 then vt
   0x140b9fc78 @+0x338 (each gated testb$1 @+8 -> IAT [0x140a97bc0]),
   container dtor @+0x268, mutex dtor @+0x210, frag-ring clear
   @+0x1f0 (0x1408db2f0), scratch free @+0x1d8/+0x1e0 iff
   len!=0 && ptr!=0 (in-fallthrough zero), eh-iters outbound
   @+0xd8 (0x20 x8 e090) + inbound @+0x18 (0x18 x8 e060).
   Client object size 0x358 (holder sized-free arg).
   mm_network_client_holder_release @0x14018e2a0 (118b):
   holder {ptr@+0, refcount@+8} 0x10; null holder -> ret;
   plain dec [holder+8]; at zero: client dtor (obj) +
   sized-free(obj,0x358) + sized-free(holder,0x10); slot nulled
   whenever holder was non-null (both refcount paths). */
/* ============ s260 (worker-H, 2026-12-10) ============ */
/* steam_controller_context_initializer @0x1401895a0 (39b): descriptor
   init at 0x140cc5710 slot0: ctx = FindOrCreateUserInterface(
   GetHSteamUser(), "SteamController008"); [ctx_slot]=iface.
   IAT [0x140a97bd0]=SteamAPI_GetHSteamUser,
   [0x140a97bb0]=SteamInternal_FindOrCreateUserInterface. */
/* mm_network_object_client_poll_intake @0x14018a0a0 (835b):
   head writes [client+4]=tick_ms unconditionally. ch0xf len1
   byte1 (state1->2 only): 0x20 type0 packet to queue @client+0x268
   (mutex client+0x280), then replay pre-connect frag ring
   @client+0x1f0 {buf,cap@+0x1f8,head@+0x1fc,count@+0x200,
   byte_total@+0x208} of 0x18 {buf,len@+8,chan@+0x10} via
   reassemble_deliver, free+clear ring, holder destroy; byte2 ->
   mark_session_failed(6). ch<=7 state1: frag append with 0x2000000
   byte_total cap (over -> clear + mark(4)); state2: direct
   reassemble_deliver. Sole caller poll @0x14018c62c. */
/* mm_network_object_client_reassemble_deliver @0x14018a3f0 (388b):
   slot = client+0x18+channel*0x18 (0x18 reassembly elems);
   feed 0x1401898f0(slot,data,len,out); complete -> stats
   0x1401896e0 + 0x20 type1 packet {data@+8,len@+0x10} push
   client+0x268 (mutex client+0x280). Callers: poll-intake
   replay @0x14018a204 + direct @0x14018a3bd only. */
/* mm_network_object_client_tick @0x14018a7a0 (1148b, ret al):
   state@+0x00 (0 await-connect cmd, 1 connecting, 2 connected,
   3 closing); stamps +0x04 connect/last, +0x08 resend (1s),
   +0x0c query (1s); target @+0x10; outbound queue @+0xd8
   (8x0x20 channels), queued_total @+0x1e8 (overflow gate
   0x10000000); cmd/packet queue @+0x268 (mutex +0x280); latch
   byte @+0x262 / reason @+0x264 under mutex @+0x210.
   Cmd pops 0x140189020 x5. al=1 live / al=0 teardown legs.
   Sole caller api-tick @0x14018c809. */
/* mm_network_object_client_on_session_request @0x14018ac20 (68b):
   cb slot1 of vt 0x140b7aa58 (slot0 0x14089d210, slot1 THIS,
   slot2 0x1408db2c0, slot3 0x14018aca0). Size==0x10 guard,
   steam_id=[cbdata+8]; this-0x328==client base, client target
   @client+0x10; match -> ContextInit 0x140cc5728 + tail
   vcall [vt+0x10](cbdata). */
/* mm_network_object_host_poll_intake @0x14018b460 (914b, al ret):
   state==1 gate; find-by-steam in host ring @+0x10 stride
   0x200 (steam_id@+8); ch0xf len1: byte0 join (create
   0x14018ae40 on miss + 0x30 type0 to cmd @+0x98, stamp
   entry+0x10=tick_ms, send mode1 0x140189a70), byte2 pending-
   close push @host+0x28, byte3 stamp only; ch<8: stamp
   entry+0x10 + feed reassembly 0x1401898f0(entry+0x28+
   ch*0x18) -> complete: stats + 0x30 type2 push. al=1
   consumed / al=0 dropped. Touched: entry+0x10 last-inbound
   (3 intake writers); entry+0x14 never written by intake.
   Sole caller poll @0x14018c560. */
/* mm_network_object_host_teardown @0x14018b930 (645b):
   stats hosts--@+0x68, per-entry sessions--@+0x6c + Steam
   close vt+0x18, ring clear 0x1408db200(host+0x10) (host+0x28
   untouched fresh), 0x30 type4 cmd {reason@+0x10} push
   host+0x98, stopped byte [host+0x91]=1 (mutex host+0x40).
   Key counter [host+4] never reset here. Callers: host tick
   state2 + api shutdown. */
/* ============ s261 (worker-H, 2026-12-10) ============ */
/* mm_network_api @vt 0x140ba2e90 (slot0 0x14008fce0 empty, slot1 tick
   0x14018c650, slot2 shutdown 0x14018cab0; base vt 0x140b115d8 slot1
   0x14017ce10 Sleep(1) default): api+0x88 host raw ring {buf,cap@+0x90,
   head@+0x94,count@+0x98}; api+0xa0 client raw ring {buf,cap@+0xa8,
   head@+0xac,count@+0xb0}; api+0xb8 mutex; holder rings: host
   @+0x108 {cap@+0x110,head@+0x114,count@+0x118}, client @+0x120
   {cap@+0x128,head@+0x12c,count@+0x130}; failed queue @+0x120-class
   (getter 0x140189860). Poll holds +0xb8 across Steam drain
   (12ch loop, vcall+8 ReceiveMessages, stats+0x60 per msg,
   client-scan then host-scan); tick per-element lock/release +
   failed-drain close_notify + Sleep(1) tail; shutdown holds
   +0xb8 across all teardowns. Host obj flags: +0x90 stop-requested,
   +0x91 stopped; client flags +0x260/+0x261 mirror (obj mutexes
   host+0x40 / client+0x210). Holder {obj@+0,ref@+8} 0x10B;
   disowned host obj 0x188B/client 0x358B sized-freed. */
/* mm_network_api_remove_host/client_object (340b twins): RAII
   +0xb8 held across scan/shift-remove of raw ptr ring; NO object
   free (caller destroys). Standalone entries, do not merge. */
/* ============ s262 (worker-H, 2026-12-10) ============ */
/* Steam context descriptor family (slot0 factories + accessors):
   desc {slot0_init@+0, iface@+8 (filled at runtime, 0 on disk),
   pad@+0x10, slot1@+0x18 (next desc's slot0 -- overlap data,
   do not read as this desc's field)}.
   Friends desc 0x140cc56b0 {init 0x140189420, iface@+8};
   accessor 0x140189450: ContextInit(desc) -> *result.
   Utils desc 0x140cc5660 {init 0x140189470} -- UNIQUE: user=0
   (xor ecx), no GetHSteamUser; version "SteamUtils010".
   MMServers desc 0x140cc56f8 {init 0x140189540}
   "SteamMatchMakingServers002"; Apps desc 0x140cc56e0
   {init 0x140189570} "STEAMAPPS_INTERFACE_VERSION008";
   NetMsg desc 0x140cc5728 {init 0x140189600}
   "SteamNetworkingMessages002" (poll @0x14018c370 target);
   Controller desc 0x140cc5710 {init 0x1401895a0} (s260);
   User desc 0x140cc56c8 {init 0x1401893d0} (s257 control).
   All factories: [rbx]=FindOrCreateUserInterface(user,ver)
   stored VERBATIM, zero null test (recorded shipped shape).
   IAT: GetHSteamUser 0x140a97bd0, FindOrCreate 0x140a97bb0,
   ContextInit 0x140a97be8 (steam_api64.dll, pefile-fresh). */
/* s263 block (session 263 adjudications; evidence scratch/scan_h263.txt) */

/* mm_thread_object (thread start/proc family, s263 findings 1-2, sibling of s1341-1344 join/dtor) */
typedef struct pw_h_mm_thread_object_partial {
    void *vtbl;                 /* +0x00 */
    /* thread handle pair: movups store at +8 (handle x2) @0x14017cd4a; stored only on success path */
    void *handle_qw0;           /* +0x08 */
    void *handle_qw1_or_count;  /* +0x10: cmp [obj+0x10],0 jne detach @0x14017cd37-3a */
    uint8_t running;            /* +0x18 =1 after successful create @0x14017cd54 */
    void *mutex;                /* +0x20 guard mutex (lea rdi=[obj+0x20], lock 0x14095e8d0 @0x14017ce60) */
    /* ... */
    uint8_t stop_byte;          /* +0x70 =0 in start @0x14017ccd8; polled !=0 in proc @0x14017ce89 */
    const char *name_str;       /* +0x78 SetThreadDescription input via 0x14017cb00 @0x14017ce36 */
} pw_h_mm_thread_object_partial;

/* resource_target_create_and_register 0x1401b2630 (s263 finding 3):
   mgr+0xc0 intrusive list head (lea r12=[rcx+0xc0] @0x1401b2657); object 0x58 via 95ca68;
   init 0x1401ade30(obj,w,h,&name); vt 0x140b0b6e8 mm_resource_target; fields {+0x48=0,+0x4c=multisample_r9d,+0x50=0,+0x54=flag_stack}; refcount [obj+8]++; three name temps (17ca10+9a1120 x3) freed on every exit. */

/* mm_physics_scene_object_compound_shape (s263 finding 4):
   obj 0x1c8; vt 0x140b71698 (COL 0x140befb00, TD @0x140cd6408, slot0=0x14019bcf0 only -- qwords +8 onward are string bytes);
   zeroed ring headers at +0x148/+0x160/+0x168/+0x180/+0x198/+0x1b0 ({buf@+0,cap@+8,count@+0x10}); shape-handle field at +0x160 (create via ptr [0x140cc36d8], ec=0xc0 edx=0x10; old released via [vt+0](1) before store);
   global counter [0x140cef654]++. */

/* cone-twist constraint record (s263 finding 5):
   obj 0x120; fields {+0=bodyA,+8=shapeA,byte[+0x10]=1,+0x18=0}; frameA 16q at +0x20 (r9), frameB 16q at +0xa0 (stack ptr); event 0x10 (vt 0x140b7c4c8 wins over dead 0x140b560a8), [+8]=obj. */

/* render_state_update 0x1406d2790 frag1 (s263 finding 6; frag2 0x1406d30e0 is the resolver):
   head dt: now=174e40; dt64=now-[state+0x2bf8] (signed-abs via shr/or/mulss @0x1406d27e1-ef) -> [state+0x2bf4]=max(1,dt_ms scaled 1000.0f [0x140bb4ce4]); [state+0x2bf8]=now;
   mode byte [r14]&4 seta @0x1406d284b; pack_update 0x14066ec40 x2 @0x1406d2955/29ef (w/h=[app+0x8f0/8f4], then lit 0x480/0x280);
   byte-gated descriptor rebuilds (skip-if-equal) + texture gates 0x14067f800/0x140680260/0x14067e760 x2 ea.
*/

/* host object 0x188 (s264 findings 1,4,7; client twin 0x358 s259/s264 finding 6):
   head 0x40 zeroed by ctor (qword[0] covers key counter +0x04 -- sole reset point);
   dword+8, qwords +0x10/+0x18, dword+0x20, qwords +0x28/+0x30, dword+0x38;
   mutex@+0x40; word flags@+0x90; container@+0x98 {packet ring@+0 (buf/cap/head/count),
   packet mutex@+0x18, cmd ring@+0x68, cmd mutex@+0x80}; session-entry ring@+0x10;
   callbacks @+0x168 (136, final vt 0x140b80410) / +0x178 (696, final vt 0x140b09618);
   dtor order: unregister 696, unregister 136, container dtor, mutex dtor,
   cond string free (len@+0x30/buf@+0x28), qword[+0x34]=0, entry-ring clear. */

/* host cmd-queue container (s264 finding 2; base = host+0x98):
   cmd ring@+0x68 (=host+0x100), cmd mutex@+0x80 (=host+0x118), packet mutex@+0x18 (=host+0xb0),
   packet ring@+0 (=host+0x98). Dtor: cmd-mutex dtor, clear_a(cmd ring), packet-mutex dtor, tail clear_b(packet ring).
   EH funclet twin 0x14018c340: packet-mutex dtor + tail clear_b (no ret). */

/* api holder rings (s264 findings 4-5):
   host: ring@api+0x108 {buf@+0x108,cap@+0x110,head@+0x114,count@+0x118}, raw list@api+0x88, api mutex@api+0xb8;
   client: ring@api+0x120 {buf@+0x120,cap@+0x128,head@+0x12c,count@+0x130}, raw list@api+0xa0.
   count-first append (inc before div slot), holder 0x10 {obj@+0,refcount@+8}. */

/* client object 0x358 (s264 finding 6; twin of host above):
   head 0x18 qwords [0]/[8]/[0x10]; inbound eh-vectors@+0x18 (0x18 stride x8, ctor 18dfa0/dtor 18e060),
   outbound@+0xd8 (0x20 stride x8, ctor 18dfc0/dtor 18e090); scratch trio via +0xd8:
   ptr@+0x1d8, len dword@+0x1e0, queued_total dword@+0x1e8; frag ring@+0x1f0 {buf,cap,head,count,byte_total};
   mutex@+0x210; failed latch word@+0x260/byte@+0x262/dword@+0x264; packet queue@+0x268 + mutex@+0x280;
   cmd queue@+0x2d0 + mutex@+0x2e8; callbacks @+0x338 (136, final vt 0x140b7aa58) / +0x348 (696, final vt 0x140afdac8). */
/* s265 (2026-12-10) audio teardown + UGC job quartet.
   Bodies: scratch/scan_h265.txt (worker-H/scratch).
   0x1401abf80 audio_device_shutdown (mgr, SHA d854d698...86e0):
     ticket @mgr+0x580 {claim@+0x9c, serving@+0x98, cv@+0x50}; dev@+0, ctx@+8;
     delete pools mgr+0x18 x24 (0x28 stride) / mgr+0x3e0 x1 / mgr+0x428 x2 / mgr+0x480 x4;
     IAT [0x140a97778] alDeleteSources, [0x140a977b0] alGetError (discarded),
     [0x140a977b8] alcMakeContextCurrent, [0x140a977d0] alcDestroyContext, [0x140a97810] alcCloseDevice.
     Tail-jmp only from 0x14089c5b0 @0x14089c61a. Handles never nulled fresh.
   0x1401bc010 audio_device_string_fields_clear (queues=mgr+0x908):
     8 str16 slots stride 0x18 {buf@+0, len@+8, head-qword@+0xc?} at
     +0x360/+0x378/+0x390/+0x3a8/+0x3c0/+0x3d8/+0x3f0/+0x408; free via 9b6ac0 when len!=0,
     zero buf+len inside fallthrough; unconditional qword[+0x414]=0 @0x1401bc045.
   UGC job 0x48 (0x1401c36c0 ctor / 0x1401c36f0 label completion):
     vt 0x140b718c8 COL 0x140be8a00 TD CCallResult<workshop_create_item_request,CreateItemResult_t>;
     {vt@+0, byte@+8=0, tag dword@+0xc=0xd4b, handle@+0x10, self@+0x18, completion@+0x20,
      done byte@+0x28=1, failed byte@+0x29, result@+0x30 (0x18 bytes)}.
     Completion ctx desc 0x140cc5690 q0=0x1401895d0 (UGC initializer, s257).
     create-item registrar 0x1401c3730 slot+0x148 edx=0x8bea2; submit-item 0x1401c37b0
     slots +0x150/+0x158(fnptr)/+0x160/+0x178/+0x180/+0x188/+0x190/+0x1f0, completion 0x1401c3710 (0x10 bytes).
     IAT [0x140a97be8] ContextInit, [0x140a97bf0] UnregisterCallResult, [0x140a97bc8] RegisterCallResult. */
/* s266 (2026-12-10) crash-reporter quintet.
   Bodies: scratch/scan_h266.txt (worker-H/scratch).
   Crash state block 0x21dcc0 @ DAT_140d1c8d0 (accessor 0x1401cc130):
     *DC -> state_base; field map (state-relative):
       +0x00 alloc'd base (VirtualAlloc 0x21dcc0 @0x1401cc20e -> [state]);
       +0x08 worker thread handle (CreateThread 0x1401ccb20 gate @0x1401cc4ee);
       +0x10/+0x18/+0x20 events (dump-ready / dump-done / send-done);
       +0x28 critsec (InitializeCriticalSection @0x1401cc234);
       +0x50 prev unhandled-filter, +0x58 prev vectored-handler;
       +0x60 tick stamp (GetTickCount64 @0x1401cc23a);
       +0x68 lock dword / +0x6c guard / +0x70 started byte (init guard =1 @0x1401cc572);
       +0x72 user-folder wide path (SHGetFolderPathW 0x801a copy, cap 0x104);
       +0x27a module-path wide (GetModuleFileNameW cap 0x104);
       +0x37e steam-id string (per A pins);
       +0x10ba0c module-log count / +0x10ba10 summary[0] / +0x10bb90 location[0];
       +0x10bd10 full-JSON buffer (cap 0x100000);
       +0x21bd10 small-summary buffer (cap 0x1000);
       +0x21cd10 wide path base (log suffix builds);
       +0x21cf18 full-JSON file path (ced70 tail);
       +0x21d120 minidump file path;
       +0x21d740 saved CONTEXT (0x4d0 bytes) / +0x21dc10 EXCEPTION_RECORD (0x98);
       +0x21dca8 has_exception byte / +0x21dca9 dump-valid byte;
       +0x21dcb0 reason ptr / +0x21dcb8 fault thread id;
       +0xeca00 module array stride 0x110 (<=256) / +0xffa00 count qword / +0xffa04 count dword (module names MBCS, forced NUL @name[0x103]).
     IAT (pefile-fresh): [0x140a97118] VirtualAlloc, [0x140a974b0] InitializeCriticalSection,
       [0x140a97860] SHELL32!SHGetFolderPathW, [0x140a970d0] CreateDirectoryW,
       [0x140a97138] GetModuleFileNameW, [0x140a974d8] GetModuleHandleW,
       [0x140a971b0] CreateEventW, [0x140a97210] CreateThread, [0x140a97248] SetThreadStackGuarantee,
       [0x140a972b0] SetUnhandledExceptionFilter, [0x140a97220] AddVectoredExceptionHandler,
       [0x140a970c8] GetTickCount64, [0x140a971a8] CreateToolhelp32Snapshot,
       [0x140a97218] Module32FirstW, [0x140a97268] Module32NextW, [0x140a974d0] WideCharToMultiByte,
       [0x140a974f8] MultiByteToWideChar, [0x140a97178] CreateFileW, [0x140a97110] WriteFile,
       [0x140a971f0] CloseHandle, [0x140a97b88] dbghelp!MiniDumpWriteDump,
       [0x140a97250] GetCurrentProcessId, [0x140a97108] GetCurrentProcess,
       [0x140a97288] GetSystemTime, [0x140a97170] WaitForSingleObject, [0x140a971d0] SetEvent.
   Init 0x1401cc1d0: guard byte[state+0x70]==0 -> VirtualAlloc(0x21dcc0) -> [state];
     critsec +0x28; dirs <user>\Stormworks (+ \crashes); events +0x10/+0x18/+0x20;
     gated CreateThread(0x80000, worker 0x1401ccb20) iff all 3 events non-null;
     SetThreadStackGuarantee(0x10000); 6 handlers: SetUnhandledExceptionFilter(0x1401cc760)->+0x50,
     AddVectored(0x1401cc780)->+0x58, set_terminate(0x1401cc7f0), _set_purecall(0x1401cc820),
     _set_invalid_param(0x1401cc880), signal(0x16, 0x1401cc850); byte[state+0x70]=1.
   Worker 0x1401ccb20 (chain-union 179b, no symbol minted): Wait(+0x10, INF) ->
     ccbe0 dump -> SetEvent(+0x18) -> CreateThread(0x40000, 0x1401d11b0 trampoline) ->
     0x1401d11d0 -> Wait(30000) + CloseHandle -> SetEvent(+0x20) -> Wait(+0x10) loop.
   Trampoline 0x1401d11b0 (18b): call 0x1401d0d90; xor eax; ret.
   Dump writer 0x1401ccbe0 (963b, no args): zero counts + valid byte; titles 0x1401cd140;
     Toolhelp enum <=256 stride 0x110; backtraces 0x1401cdb30; CreateFileW(state+0x21d120);
     MiniDumpWriteDump flags 0x1024, EXCEPTION_INFORMATION {TID @+0x21dcb8,
     ExceptionRecordPtr &EXCEPTION_RECORD@+0x21dc10 iff valid +0x21dca8 else NULL (cmove),
     ContextPtr &CONTEXT@+0x21d740}; symbolize 0x1401cdd70 + legs ce120/ce4d0;
     JSON build 0x1401ced70; .log write (last <=256 module lines + CRLF).
   JSON builder 0x1401ced70 (3120b self; next-head 0x1401cf9a0 SEPARATE fn 455b,
     census E8 x1 sole @0x1401cf532 owner ced70 — do not chain-merge):
     buffer {ptr@state+0x10bd10, cap@+0x100000}; appenders cbaa0(key)x19/cbc80(member)x10/
     cbbe0 x8/cb5b0(u64-dec)x5/cb7b0(escape)x5/d05a0 x5/cbe50(hex64)x3/cbf70(seconds)x1;
     GetSystemTime time_utc; CreateFileW(state+0x21cf18) + WriteFile + CloseHandle (disk only).
   JSON send 0x1401d0d90 (1044b): small buffer {ptr@state+0x21bd10, cap@+0x1000};
     host geometa.co.uk (len 0xd) 0x140172fb0; client 0x1401c6780 (alloc 0x338);
     0x140172de0 timeouts 0x14 (20s) x3 fields; post 0x1401cb470 (r9=body);
     status [result+0x20]==0xc8 gate; parse 0x1401d06e0 (body [result+0x58] len>=0x10 deref);
     uploads 0x1401d0870 x3: .json @0x140b8eb70 / .log @0x140b90fa8 / .dmp @0x140b8ec50;
     cleanup frees 0x60 node + 0x128 conn, vt-release [rax](1). */

/* s267 H adjudications (appended types block; worker-H/scratch/types_s267_block.h) */
/* mm_application_kernel_section_network (0x1401db830 slot0 builder): self fields
   +0x38 send-chart / +0x40 recv-chart / +0x48 loss-chart (stored @0x1401dbfc6/
   @0x1401dc0ee/@0x1401dc204 fresh); parent arg r8 ring @+0x28. vt 0x140b1bc50
   slot0=self. Chart scale const 0.0009765625f @0x140bb3d74 (0x1000-chunk
   KB divisor at init). */
/* editbox show (0x1401e2280, vt slot15 x2 homes 0x140b14050/0x140b8b7b8):
   this {+0x68 active, +0xc0->+0x44 copy, +0xdc->+0x64 copy, +0xe8 shown-once,
   +0x30 zeroed, +0xb8 initial-text ptr, +0xcc maxlen dword};
   ctx {+0x198 gate, +0x199 set-on-exit(this path)}; Utils desc 0x140cc5660. */
/* c_debug_logger (2-slot vt 0x140b99640 {slot0,eec30, slot1,eedc0}):
   this {+0x10 FILE*, +0x18 ring {buf@+0,cap@+8,head@+0xc,count@+0x10},
   elem 0x10 {ptr@+0,len@+8}, +0x38 dump-out string}.
   slot0 append+flush (mode edx==3 flush leg); slot1 dump-to-buf. */
/* VFS write (0x1401f1320 gate, 0x1401f0ee0 flag0 wrapper):
   gate {submit@+0x9c, serving@+0x98, CV@+0x50, mutex@+0}; data {ptr@+0,len@+8};
   mode wide L"wb" @0x140b85100 (binary, fresh bytes 77 00 62 00). */

/* s268 H adjudications (appended types block; worker-H/scratch/types_s268_block.h) */
/* VFS read pair (0x1401f1650 copy-out wrapper over 0x1401f1900):
   wrapper {zero temp {ptr@[rsp+0x20],len@[rsp+0x28]}, call reader,
   reserve+memcpy+NUL into out16 (rdi=r8-arg), free temp};
   reader gate {submit@+0x9c,serving@+0x98,CV@+0x50,mutex@+0},
   data {ptr@+0,len@+8}, flag r9b (0=user-base join, !=0=full path),
   mode wide L"rb" @0x140b8511c (binary, fresh bytes 72 00 62 00).
   Ticket shape (shared reader/writer/deletes): acquire-submit-CVwait-
   unlock @acquire, resolve+I/O unlocked, finish-inc98-notify-unlock. */
/* VFS delete chain (0x1401f3910 build -> 0x1401f3a80 gated tree ->
   0x1401f4770 recursive walk; 0x1401f3c20 gated single ->
   0x1401f4260 DeleteFileW/SHFileOperationW flag dispatch dl):
   3910 {convert@394e, base@395b, concat@396c, copy-temp, delegate@3a32};
   3a80 {pre round-trip convert@3acf/adc, ticket, '\\'->'/' normalize
   @3b80-90, re-widen@3ba1, walk@3bad};
   4260 {dl==0 DeleteFileW IAT [0x140a971e8] @430f; dl!=0
   SHFileOperationW IAT [0x140a97850] @42ee, op=3 FO_DELETE,
   flags word 0x654 @42be}. */

/* s269 H adjudications (override accessor + recursive delete + blob transfer pair + string ring) */
/* TLS static narrow str16 at 0x140d04ad0 (guard 0x140d03050, TLS slot edx=4):
   getter 0x1401f4350 double-checked-lock; dtor 0x140a95c10 (atexit);
   len@[static+8] gates override branch in resolve_user_data_path 0x1401f43e0
   (sole E8 x2 @0x1401f440d/4417). */
/* Recursive wide delete 0x1401f4770: gate rcx->r15, wide path wstring rdx->rdi
   {buf@+0,len@+0x10,cap@+0x18}; seed string [rbp-0x50]; FindFirst path+L"\*"
   @0x140b93030 (L"\*" fresh); attrib byte [finddata+0x30]&0x10 == dir leg
   (dot/dotdot skips vs L"." @0x140b928d8 / L".." @0x140b928b8), self-call
   @0x1401f4a2f; file leg DeleteFileW; tail FindClose + RemoveDirectoryW(orig)
   + SetCurrentDirectoryW(seed). IATs (pefile fresh): FindFirstFileW
   [0x140a970e0], FindNextFileW [0x140a97100], RemoveDirectoryW [0x140a97128],
   FindClose [0x140a97168], DeleteFileW [0x140a971e8], SetCurrentDirectoryW
   [0x140a97230], GetLastError [0x140a974f0] (cmp 0x12 NO_MORE_FILES). */
/* Blob transfer ctx (shared 0x1401f6ed0 read / 0x1401f7050 write twins):
   ctx {blob_ptr@+0, blob_len@+8, stream@+0x10, obj@+0x18, mode@+0x20,
   flagbyte@+0x24}; blob/out {ptr@+0,len@+8}. Modes: 0 = obj-string leg
   (6ed0: convert via 0x14093c3b0 into temp then copy-out; 7050: append into
   [obj+0x488] len@[obj+0x490] + tail memcpy), 1 = ctx-blob leg (stream slice
   [stream+8]-[[stream]] / ctx realloc+memcpy; 7050 mode1 also installs
   0x18 wrapper {ctx@+0,buf@+8,len@+0x10,flagbyte@+0x14} at [ctx+0x10]). */
/* String ring (0x1401f7160): header {buckets+0,cap+8,start+0xc,count+0x10,
   tail_dword+0x18, tail_byte+0x1c}, elem 0x10B {buf@+0,len@+8,cap@+0xc};
   grow max(32,2*cap) via 0x1408e14a0; dst cleared via 0x1408db930 first. */

/* s270 H adjudications (appended types block; worker-H/scratch/types_s270_block.h) */
/* Host set-loaded (0x140852eb0): game rcx->r15, api rdx->r12, peer r8->r13.
   peer {stage@+0x118=2, vehicle@+0x98, name@+0x88, session@+0x108 (lazy via
   0x14023da30), steam_id@+0x140, admin@+0xa2, auth@+0xa3, loaded@+0xa0};
   api player ring @+0x1c0 {buf@+0,cap@+8,head@+0xc,count@+0x10} (uncond push);
   steam rings @+0x2a0/+0x320 {buf,cap@+8,head@+0xc,count@+0x10}. Tail-jmp
   0x14022e670 (ocean-wave s2c maker) @0x140855e0e -- no ret in body. */
/* C2S applier (0x140855e20): game rcx->r15, arg2 rdx->r14, api r8->rdi,
   envelope r9->r13 {sender_u16@+0x10, queue@+0x18 {count@+0x10}};
   sender peer via 0x14023f610(rdi,[r13+0x10]); inner switch ([obj+8]-1<=0x6f)
   JT @0x14085e75c; chat case2: sender name @peer+0x88, admin byte @peer+0xa2,
   peer_id u16 @peer+0x80. Sole ret @0x14085e758; 10 head divs (token legs). */
/* Outgoing builder (0x140868780): game rcx->r13, arg2 rdx->rsi, out r8->r15;
   sim=[game+0xce190], sync @sim+0x1a58 {mutex@+0,CV@+0x50,serving@+0x98,
   submit@+0x9c}; dirty flags @sim+0x1a51(0x64)/+0x1a52 bits(0x65)/+0x1a53(0x01);
   local player via [game+0xcdab8]->[[+0x90]] (type4 gate). Emits via
   0x140236ed0 into out ring; sole ret @0x1408694f0; 3 drain divs. */
/* Sysinfo notes (0x140836410): sysinfo rcx->r15, str16 fields (ptr,len):
   gpu_a@+0/+8, gpu_b@+0x10/+0x18, opengl@+0x20/+0x28, cpu@+0x30/+0x38,
   os@+0x48/+0x50. Keys cpu/gpu/opengl/ram/os via note-set 0x1401cc590;
   ram via format 0x14027a3d0. Zero divs/file-IO. */
/* Tile-editor slot22 (0x14088ba90): this rcx->r14, request rdx->r12,
   container r8->r13, event r9d (dec, cmp 0x41, JT @0x1408903e4).
   vt 0x140bb01f0 slot22 @0x140bb02a0; COL 0x140bc34c0. Case1 dialog:
   OPENFILENAME [rbp+0x300] size 0x98; Resave case: MessageBoxW +
   AllocConsole/freopen CONOUT$ leg. Sole ret @0x1408903e2, exit @0x1408903a0;
   39 ring-slot divs. */

/* s271 H adjudications (appended types block; worker-H/scratch/types_s271_block.h) */
/* Crash-note writers (0x140836ed0 save/mods 1648b sole-ret; 0x140837540 world-counts
   2133b sole-ret; both note-set 0x1401cc590 consumers, zero file I/O fresh):
   caller slot6-dispatch 0x14084d380 @0x14084d3b2-df: time_ms vs [0x140cfe394]
   >=0x3e8 (1000ms) gate, rcx=r14 (arg2/r8) for 836ed0, rcx=[rsi+0x120c0] for
   837540 (world-relative fields inside: +0x4cc0/+0x40 vehicles, [rbp+0x67]
   objects source +0x63a8, tiles tail).
   836ed0 game fields: save@{+0x218}, seed@+0x228 u32, base_tile@+0x270,
   players@+0x420/+0x3f4, playlist@+0x250; network from DAT_140cef64e/f bytes;
   dlc bits from [0x140cfe3a8..0x140cfe3ac]; mods walk over TLS ring
   {buckets@[0x140cfed30], cap@[0x140cfed38], head@[0x140cfed3c], count@[0x140cfed40]}
   (div by cap @0x1408373c0 STAYS DIV). */
/* Menu slot2 init (0x14083a7b0, vt 0x140b4da60 slot2/+0x10, COL 0x140bf4338):
   head clears DAT_140cef64f/DAT_140cef64e @0x14083a843/849 (overrides.txt:16
   concurred); body = UI builds + exe/DLL checks (exe/server.exe/stormworks*.exe/
   smartsteamemu) + arid_island_* entries + audio getters 6f49d0-class + autosave/
   benchmark gates. 13624b/3115 insns, 6 divs STAYS DIV. */
/* Menu deferred drain (0x14083e3c0, vt slots 4/+0x20 AND 6/+0x30 both = THIS):
   ring @menu+0xbdcf8 {buckets+0,cap+8,start+0xc,count+0x10}, elem vcall [vt+8]
   (elem, menu+8) per elem, count re-read per iter; tail-jmp clear 0x14089da60. */
/* Update-thread tick (0x1408496c0, vt 0x140b581b8 slot1): self {sync@+0xa0
   (mutex@+0, CV@+0x50, serving@+0x98, submit@+0x9c), tick-args @+0x88/+0x90/+0x98};
   ticket-wait tickmain(0x14084cc80) done-notify; 16ms spin tail @0x1408497a1. */
/* Keyboard dispatch (0x14084e6f0, game vt 0x140b104a0 slot9/+0x48): gates
   DAT_140cef64f + [[game+0xce198]+0x4f8]==3; [game+0xcde80] slot+0xa0 first;
   mode [[game+0xce150]+0x58]==9 enter/escape legs; [game+0x350] slot+0x48;
   escape 0x3c -> 0x140851860; arg3+0x233 sim-mask clear vs bindings 0x14092dc10. */
/* Pending-mode enqueue (0x140851780): game {queue@+0xce6b8, mode-src@[0xce150],
   sim@[0xce190] byte+0x3c30 cleared, next_state@+0x35c=4}; two 0x10 events
   vt 0x140b5ad68/0x140b879b8 byte+8=0 via 0x140236ed0; middle 0x1407a1ea0 apply. */
/* s272 menu forwarders + game slot15 + state factories (2026-12-10):
   menu vt 0x140b4da60 (COL 0x140bf4338 TD .?AUc_application_state_menu@@):
   slot8 0x140840880 (NO pdata, gap neighbor prev fn 0x140840800-842 next
   0x1408408d0-8f3) null-gated [this+0xbd8e0] -> [vt+0x98](this+0xbd750,
   this+0xbdb90); slot11 0x1408408b0 / slot12 0x1408408c0 (NO pdata, same gap)
   ungated: rcx+=0xbd700 -> jmp 0x1401e55d0 / 0x1401e5190.
   game vt 0x140b104a0 (COL 0x140bf4210 TD .?AUc_application_state_game@@)
   slot15 (+0x78) 0x14084f230: settings-pair probe mask (5x 0x14021abb0) ->
   0x1401e4f40; mode[[game+0xce150]+0x58]==0 -> [game+0x350] slot+0x78;
   else reset 0x140851860 or push 10 into game+0xce130 ring; tail
   0x14092e3f0 + sim ticket sync @sim+0x1a58. 1 div (ring slot) STAY DIV.
   mgr vt 0x140b18980 (COL 0x140bcbd40 TD .?AUc_application@@):
   slot15 0x140897290 alloc 0xa80 transition ctor (vt chain
   0x140afefd8 mm_application_state -> 0x140b00550 transition ->
   0x140b15180 c_application_transition; cam+0x328, UI+0x5c8);
   slot16 0x1408974f0 alloc 0xb20 splash (calls 0x1401f5340 + 0x140278050,
   ctor 0x140897570 vt 0x140b6c900); slot17 0x1408978c0 by-type factory
   (ids 1..5 -> 0xb20/0xccbe0/0xce7c0/0x9628/0xb8080 ctors; log via
   0x140836bd0). Inner-init 0x140897330: slot+0x80 -> [inner+0x9a20],
   slot+0x78 -> [inner+0x9a30], slot+0x10 on both. */

/* s273 app-lifecycle quartet (2026-12-10):
   menu slot0 scalar-deleting dtor 0x14089a560 (84b, vt 0x140b4da60
   COL 0x140bf4338 TD .?AUc_application_state_menu@@): dtor 89a5c0,
   flag&1 gate, flag&4 -> sized leg call stub 0x14008fce0 (ret 0,
   no-op fresh) edx=0xccbe0; else free 0x1409b6ac0 (op-delete head).
   WinMain 0x14089bf90 (1087b): stack app @rbp-0x40, logger @rsp+0x50
   vt 0x140b99640 -> global 0x140cfe3b8, fps poll 0x14027a3a0 +
   div 1000/var @0x14089c350 (sole div); wrapper-fail jne @0x14089c31b
   skips loop + shutdown helper, joins cleanup fallthrough @0x14089c3af.
   Inner ctor 0x14089c3d0 (173b): outer [app]=mm_platform vt
   0x140b65068 (COL 0x140be23c0), inner @app+0x13d0 interim
   0x140b98360 (mm_application<c_application_data>) -> final
   0x140b18980 (c_application, COL 0x140bcbd40); slots +0x9a20..48=0,
   +0x9a50=4, +0x9a54=time_ms. Zero divs.
   Shutdown helper 0x14089c5b0 (111b, tail-jmp exit): [app+0x15e8]=0,
   save 279fa0, teardown 89cc00(app+0x13d0), [app+0xdf0]+0x10,
   097780([app+0xda0]), gated 08dfa0 if [ced670]!=0, jmp abf80(app+0x2c8). */

/* s274: UI virtual_312 trio + octree pair + holder-assign pair (fresh bodies scan_h274.txt) */
/* c_ui_mission_editor_load_vehicle_view (vt 0x140b04768, slot39/+0x138 = virtual_312 @0x140621580) */
/*   virtual_312(this_rcx_r14, arg_rdx_rsi, flag_r8b_ebx): 15203b/3502 insns, sole ret @0x1406250e2.
   Homes: r14=this @0x1406215bb, rsi=arg2 @0x1406215b4, ebx=flag @0x1406215b0.
   Listings: listdir 0x1401f0680 x4 (@0x140621813/0x140622321/0x1406224ff/0x1406226b9:
     data/vehicles/tmp wide @0x140ba7398 / rom/data/preset_vehicles_advanced/ @0x140ba7540 /
     data/vehicles + data/preset_vehicles_advanced via user-base 0x1401f43e0 @0x1406224c6 /
     data/backups/vehicles @0x140ba76b8) + ugc-query 0x1401f7560 x1 @0x14062226a.
   Ring divs (6, STAY DIV): @0x1406218cb/0x140622164/0x1406227ab/0x1406230cb/0x140623b2a/0x14062453a.
   Dispatch: E8 x0 (vtable-only). slot+0x138 sites binary-wide: 39x [rax+0x138] + 6x [rdx+0x138] raw fresh;
     incl helper 0x1406fbc60 ring (elems [rcx+0xd0]->+0xa0->+0x60, call [rax+0x138] @0x1406fbcc3, div [r9+0x80] @0x1406fbcae,
     callers @0x14083ecb3 / @0x14084d43a gated [x+0x1c]!=0) AND editor-exit direct @0x14081fafc (owner 0x14081fa70)
     AND vehicle pulse @0x1407d36a2 (owner 0x1407d3570). */
/* c_ui_element_set_group_dialog (vt 0x140afbba8, slot39/+0x138 = virtual_312 @0x1406260e0) */
/*   virtual_312(this_rcx): NO .pdata gap body 200b/32 insns, sole ret @0x1406261a7, int3 pad to next head @0x1406261b0.
   Float layout only: child+0xc stores via [this+0xa8]=0,[+0xb8],[+0xb0],[+0xd8]?(gated),[+0xf0],[+0xc0],[+0xd0],[+0xc8];
   base [0x140bb4fc4], consts @0x140bb4f00/3ec0/3f10/3f50/4ecc/3f94, abs mask [0x140bb6310] -> [this+0x14].
   Zero calls. E8/E9 x0, qword x1 @0x140afbce0 (vt slot39). */
/* c_ui_vehicle_editor_load_microprocessor_view (vt 0x140b17410, slot39/+0x138 = virtual_312 @0x1406325f0) */
/*   virtual_312(this_rcx): 9281b/2111 insns, sole ret @0x140634a30.
   Listings: listdir 0x1401f0680 x3 (@0x140632786/0x1406331cc/0x140633d2e:
     data/microprocessors/tmp @0x140ba7c48 / data/microprocessors @0x140b72f18 /
     data/backups/microprocessors @0x140ba7cc0) + ugc-query 0x1401f7560 x1 @0x1406349b8 (tail) + user-base x3.
   Ring divs (4, STAY DIV): @0x14063283a/0x1406332ba/0x140633b8a/0x140633e1a. E8 x0 (vtable-only, same dispatch family). */
/* octree (vehicle host tree [tree+0x48]=count, [tree+8..]=8 octant slots) */
/*   octree_cell_collect_within_bbox(tree_rcx_r13, out_ring_rdx_rsi, lo_r8_r15, hi_r9_r14):
     3-frag chain 406b/92 insns, sole ret @0x1408bdb05. Gate hi>=-0x200 / lo<0x200 else early ret;
     triple 0x400-step loops (bounds 0x800) calling range-collect 0x1408e82f0 @0x1408bda87.
     Out ring = CALLER-supplied stack ring (callers zero cap/head/count). ZERO divs (callee holds 1 append div @0x1408e83e3 STAY DIV).
     E8 x9 fresh (owners 495e20 x2, 496580 x2, +5x1). */
/*   octree_cell_drop_if_present(tree_rcx_rsi, key3_rdx_rdi{int3}):
     211b/61 insns, sole ret @0x1408bdbe2. Octant idx from key sign bits (not/shr1f @0x1408bdb30-51);
     negative arms -> -512 sentinel vec3 [rsp+0x30..38]; gated erase call 0x1408e8570 @0x1408bdb9c ([rsp+0x20]=0x200),
     dec [tree+0x48], all-8-zero child scan -> sized-free edx=1. ZERO divs. E8 x3 fresh (all in 495e20 family). */
/* audio holder (0x10 holder {inner_ptr+0, refcount+8}; 0x14 inner {.., valid_byte+0x10}) */
/*   holder_assign_14(slot_rcx_rsi, new_holder_rdx_rbx): 10-frag chain 405b/87 insns, sole ret @0x1408ecddf.
     E8 x0 / E9 x2 (tail-jmp from 0x1408d93b0 @0x1408d93f8 + 0x1408ecde0 @0x1408ecdf6). Callable entry (prologue @0x1408ecd40).
     Refcount dec [rax+8]; zero-ref: [inner+0x10]!=0 -> alDeleteBuffers [0x140a977a0] @0x1408ecd8f + alGetError [0x140a977b0]
     + clear; sized-free inner 0x14 / holder 0x10; store new + inc [rbx+8]. ZERO divs. */
/*   holder_release_14(slot_rcx_rdi, src_ptr_rdx): 5-frag chain 149b/42 insns, sole ret @0x1408ece74.
     Head derefs rdx @0x1408ecde6 -> nonzero tail-jmps holder_assign_14; null leg inline dec/free. ZERO divs.
     E8 x49 + E9 x4 fresh (load/play rate). 0x1408d93b0 sibling alloc-wrapper (189b) tail-jmps same assign. */

/* s275: platform base ctor + xml attr get/write + dev-ui root/layout + language-option build + slot138 dispatch + audio-slider quintet (fresh bodies scan_h275.txt/.twin) */
/* platform base 0x1401bc440 (this_rdi; derived 0x14089c3d0 overwrites [this]=0x140b65068 s273):
   stamp1 vt 0x140b87988; subobj+8 {mutex@+0 edx2, cond@+0x50, qword+0x98=0};
   http string this+0xa8 = "http"@0x140b8698c; globals 0x140cc36c0/c8/d8/d0 <- 0x140190550/560;
   subobj+0x1a0 {ring buf/cap/head-count zero, mutex@+0x28 edx2, +0xf8..120 zero};
   audio mgr this+0x2c8 via 0x1401bbdd0; [this+0x8e8]=1,[+0x8f0..8fc]=1,[+0x900]=1.0f;
   subobj+0x908 via 0x140195560; stamp2 vt 0x140b59148; [this+0xda0]=0;
   timer this+0xdb0 via 0x1401af930(2,0xc) + vt 0x140b95108;
   line-prog this+0xdf0 = "basic_shader_line"@0x140b889c0 via 0x1401aff10. E8 x1 (derived ctor). */
/* xml attr 0x140190a90(cfg_rbx,node_rsi,attr_rdi,out_r14,default@rsp+0x90):
   mode byte[cfg+0x498]!=0 -> WRITE leg (equal-out memcmp guard, tree insert via 8ed140+8da900);
   else READ: fast 0x1408da990 hit -> copy; miss -> [node+0x30] chain walk (+0x58 next,
   len-guarded byte cmp, no memcmp) -> hit copy / DEFAULT {buf,len@8,cap@c} copy;
   len>0x2000 scratch-truncate via temp{0x2001} -> [out+8]=0x2000. E8 x90. ZERO int divs. */
/* dev-ui root 0x1401d73e0(this_rbx): vt chain 0x140b69120->0x140b8a0e8->0x140b7d470;
   {[+8]=0,[+0x10]=6,[+0x18]=0,[+0x20]=0,word[+0x24]=1,byte[+0x26]=0,ring@+0x28 zero};
   sub+0x40 via 0x1401d7a00; sub+0x290 via 0x140194310 + vt 0x140b95578 + floats[-1,1,-1,1]@+0x278..284;
   tail [+0x518]=0,[+0x520]=0,[+0x528/530]=0,[+0x538]=0. E8 x5. */
/* dev-ui layout 0x1401d7560(layout_rbx): ring {buf@c28,cap@c30,head@c34,count@c38};
   pass1 slot=((head+i)%cap) div[cap]@7587 -> call [vt+0x18]; pass2 div@75b7 -> call [vt+8];
   heads loaded only, count re-read each iter (live-count). 2 INT DIVS STAY DIV. E8 x6. */
/* language-option build 0x1406f9320(row_rdi,ctx_rsi,name_rbx,unused_r13,cat@stack50,flag@58,fn@60):
   name->[row+0x98], cat->[row+0xa8], flag->[row+0xac]+[[row+0x90]+0x1c], fn->[row+0xb0], [row+0xc8]=ptr;
   helper 0x1406f7d10([row+0x90],ctx,unused); cat switch: steam"steam"@b76194 col ff20160f [c0]=3 |
   save"save"@b9b8a0 col ff27292a [c0]=4 (+float/label ids 221/222) | messages"messages"@b1a5e8 col ff27292a [c0]=1;
   tail: [[row+0x90]+8]=0.1f (steam/msg), 0x140246f00([row+0x68],ctx,name);
   gate fn==[row+0xb0] && cat==[stack78] -> colour ff5678c0 else 0 -> jmp 0x140244640([row+0x60],ctx,col).
   ZERO rets (tail-jmp exit). E8 x3. */
/* slot138 dispatch 0x1406fbc60(settings_rdi,ctx_rbp,arg_rsi): ring r9=[[[rcx+0xd0]+0xa0]+0x60]
   {items@+0x78,cap@+0x80,head@+0x84,count@+0x88}; if count==0 ret;
   loop: slot=(head+i)%cap div[cap]@bcae STAY DIV -> call [vt+0x138](elem,ctx,arg);
   count+ring re-resolved each iter (live-count). E8 x2 (menu v40 / game slot48, both gated vis). */
/* audio-slider quintet (all: rcx=[[this+OFF1]+0x90] -> call 0x14024ea40 -> divss /100.0f@0x140bb4c18; E8 x1 ea menu virtual_16; ZERO int divs):
   6f49d0 OFF1+0x70 -> D master_pct (snap+0x64 -> 289de0 consumer);
   6f4a60 OFF1+0x78 -> D sounds_pct (snap+0x68, [snap+0x64]*[snap+0x68] vcall operand);
   6f4a90 OFF1+0x80 -> D env_pct (snap+0x6c -> 28dc50);
   6f4a00 OFF1+0x88 -> D music_pct (snap+0x70 raw + clamp01(m*xmaster)->289590);
   6f4a30 OFF1+0x90(double) -> D voice_pct (snap+0x74 then DISCARDED). Callee 24ea40: slider clamp01 over {+0x68 min,+0x6c max,+0x70 step,+0x74 mult}. */
/* s276 batch (dev-ui paint/clear, ease step, layout append, wide moves, xml dispatch, callback forwarder):
   layout paint 0x1401d2780(col_rdi,ctx_r15,trav_r14,arg4_ebp): frag-chain 344b;
   gate byte[col+0x24]; ring {buckets@+0x28,cap@+0x30,head@+0x34,count@+0x38 cached esi};
   slot=((head+i)%cap) div@27df STAY DIV; elem vis byte[elem+0x24];
   JT1 [elem+0x10] (r9d = [col+0x20]-[elem+0x20] or >>1); JT2 [elem+0x10]-1 (r8d = [col+0x1c]-[elem+0x1c] or >>1);
   vcall [elem.vt+0x78](elem,ctx,trav, [elem+0x18]+r9d+stack80). E8 x2 + E9 x1. */
/* ptr-ring clear 0x14089d0e0(ring_rdi): header {buckets+0,cap+8,head+0xc,count+0x10};
   slot=((head+i)%cap) div@107 STAY DIV -> iff elem call [elem.vt+0](elem,1);
   tail iff cap!=0 free buckets (0x1409b6ac0) + zero buf/cap; head zero; 2nd free arm dead.
   E8 x32 + E9 x137. */
/* ease step 0x1408d27c0(anim_rbx): vel[+0x24] abs&eps 0.001f@bb3d78;
   snap iff |vel|<=eps OR target[+0x1c]<cur[+0x18]: {[+0x14]=[+0x10],[+0x20]=[+0x10],[+0x24]=0,[+0x18]=0};
   else iff cur!=0 call 0x140930a70(anim,cur@t20,mode[+8]@t28,kind[+0xc]@t30,&cur+0x20,&vel+0x24) -> [+0x14];
   elapsed[+0x18]+=1.0f@bb434c. E8 x57. ZERO int divs. */
/* layout append 0x1408f68b0(layout_rcx,elem_rdx): backlink [elem+8]=[layout+8];
   ring@layout+0x28 {buckets,cap@+8,head@+0xc,count@+0x10}; grow max(2cap,0x20) via 0x1408e2260;
   slot=((head-1)+count)%cap div r8d@6900 STAY DIV; store elem; return elem. E8 x148. */
/* wide moves (dst_rbx,a_r9,src_rax): 0x1408f6d50 SSO-len leg: len=[src+0x10], select cmp cap[src+0x18]<8;
   0x1408f6e50 raw-wstr leg: inline wcslen scan (word stride 2), no len field;
   both: call 0x1408dcb70(a,bufptr) temp, 32B movups to dst, temp reset {len0,cap7,word0}. E8 x24 / x2. */
/* xml dispatch 0x1408f7410(ctx_rbx,arg_r14,key_rbp,field_rdi,tmp_rsi@rsp60): frag-chain 152b;
   mode[ctx+0x20]==0: iff flag[ctx+0x24]==1 && len eq && memcmp 0x1409a1850==0 skip; else 0x140190a90([ctx+0x18],arg,key,field,tmp);
   mode==1: 0x1401889c0([ctx+0x10],field) (callee flag [stream+0x14] picks u16 read/write legs). E8 x112. */
/* callback forwarder 0x1408fdab0(cb_rcx): NO-pdata leaf in .text gap (11B): rax=rcx; rcx=[cb+0x10]; jmp [rax+0x18].
   vt 0x140b515a8 slot1 home (slot0 thunk 0x14089d210 jmp [vt+8]); ctor [cb+0x10]=container, [cb+0x18]=handler.
   TD class name relayed from A (COL decode did not parse clean fresh -- do not cite as verified). */
/* s277 batch (subfield scans, descriptor builders, render dispatch pair, xml find-or-create,
   ortho camera compute, time-of-day unpack -- fresh bodies scan_h277.txt):
   subfield scan 16rings 0x140613a40(ctx_r14,arg_rbp,host_r8): headers rdi=r8+0x118 step 0x18 x16
   {cap@[rdi],head@[rdi+4],count@[rdi+8],arr@[rdi-8]}; slot=((head+i)%cap) div@a87 STAY DIV;
   gate strcmp-shape [[elem]+0x288] vs "microprocessor"@b1bc10 (call 9db4a0) + flags [elem+0x2b8]
   masks 0x20000000/0x80; hit -> 613cc0(ctx,arg,elem); tail 60e7a0(@[ctx+0x78]+0xb0,1) + jmp 24c770(@+0xa8).
   E8 x2. ZERO stores (read-only). */
/* subfield scan 2rings 0x140613b90(ctx_r14,arg_rbp,host_rbx=r8): ringA {arr@+0x10,cap@+0x18 div@bcb,
   head@+0x1c,count@+0x20} + ringB {arr@+0x28,cap@+0x30 div@bfb STAY DIV,head@+0x34,count@+0x38};
   per elem -> 613fc0(ctx,arg,elem); tail = 16ring tail. E8 x3. ZERO stores. */
/* descriptor builders (desc_rdi,ctx_rbx): temp str16 -> reserve 17ca10 + memcpy 9a1120 ->
   prog=1b2db0(ctx,5,path) -> [desc+8]=prog; attrib base prog+0x460 count@+0x80 (16B slots);
   uniform base prog+0x58 count@+0x400; each append stores name-ptr in prog table + handle in desc.
   7438: "graphics/shaders/editor"@afd8c0, 9 slots (vertexPosition/Color/Normal_in,
   mat_view_proj/mat_world, override_color_1/2/3, is_preview). E8 x3.
   7398: "graphics/shaders/microprocessor_editor"@afde38, 8 slots (vertexPosition/Coord0/Color_in,
   mat_view_proj/mat_world, textureDiffuse, alpha, multiply_color). E8 x1. ZERO int divs both. */
/* render dispatch pair (owner 84e450 game_state_render_dispatch):
   clear-then-rebuild 7bd840(host_r8): clear leg div[rbx+8]@8dc; ring1 bb5c0-family
   {cap@+0xbb5d8 div@9f0/dc52(mask-eligible per J writer, recorded-not-joined),count@+0xbb5e0} +
   ring2 {cap@+0xbb5f0 div@dd10/df72 STAY DIV,count@+0xbb5f8}; per elem identical legs
   194310/194e00/1adf90/691d60/690ac0 x2 ea + GL IAT. 5 divs. E8 x1. 2050B chain.
   terrain pass 7d2510: gate count[r8+0xbb748]==0 quick-exit; outer {arr@+0xbb738,cap@+0xbb740
   div@25fc STAY DIV,head@+0xbb744,count@+0xbb748} + inner stack 0x160-stride {cap@[rbp-0x70]
   div@2df7/2e36 STAY DIV}; sin/cos pairs + 31fdd0 pair + 194310/194e00/1adf90 legs. E8 x1. */
/* xml find-or-create 8fd210(cfg_r15,doc_rsi=r8,settings@rsp60): mode byte[cfg+0x498];
   read==0: len-guarded byte walk of doc list [r8+0x30] (+0x58 next) for "save_data"@b50380,
   hit -> jmp tail; miss -> ret WITHOUT loader @2bc. write!=0: alloc 0x60 node 8ed140,
   zero {+0,+8,+0x20,+0x30,+0x40}, [+0x28]=1, name {[+0]=ptr,[+0x10]=len}, link tail
   {head@+0x30,tail@+0x38}; tail @395: 2782f0(settings,cfg) load. E8 x2. ZERO divs. */
/* ortho camera 194e00(cam_rsi): vt 0x140b95578 slot0; COL@vt-8 0x140be1d38 TD
   .?AUmm_camera_orthographic@@ (fresh-decoded). doubles [cam+8/+0x10/+0x18], [+0x48/+0x50/+0x58],
   [+0x28/+0x30/+0x38]; 1.0@bb4640; out float matrix [cam+0x248]; 6 divss (scale divides);
   calls 1783e0/179b80/17a260/178570/95c3a0. E8 x23 + E9 x1. ZERO int divs. */
/* time-of-day unpack 739340(host_rbp,out_day_rdi,out_a_rsi,out_b_r9,out_c@stack28):
   scene r11=[host+0x10]; day[+0xbaec4], month[+0xbaec8], year[+0xbaecc];
   Gregorian magic (0x66666667/0x51eb851f/0x16d) -> computed -> [out_day];
   raw copies -> [out_a]/[out_b]/[out_c]. vt 0xb1d558 slot8. E8 x0. ZERO calls/divs. */
/* s278 batch (platform ctors pair, three ring primitives, render-host find builder --
   fresh bodies scan_h278.txt + scan_h278b.txt):
   input queues ctor 0x140195560(queues_rbx): gap sub-ctors 195510 (0x58 slot zero:
   word[+0]=0,{+4,+0xc..+0x4c}=0,[+0x54]=0) x8 stride 0x58 + 195550 (0x18 band:
   [+4,+0xc]=0) x5 stride 0x18 @+0x2d0; [this+0x348]=1.0f qword; ring band
   +0x350..+0x418 {qword,qword,dword} stride 0x28 zeroed; slot-index dwords
   [+4]=0,[+0x5c..+0x26c step 0x58]=1..7; ptrs [+0x420..+0x480]=0,+0x488 byte=0.
   E8 x1 (base ctor 1bc440 @58a). No divs. Gap helpers minted no H lines. */
/* audio mgr ctor 0x1401bbdd0(mgr_rdi, graft platform+0x2c8): gains 1.0f
   [+0x10/+0x3d8/+0x420/+0x478]; array-init 95c9f8 x4 {A: stride 0x28 count 0x18
   ctor 8ecc90 dtor 1bc330 @+0x18; B: ctor 8ecbb0 dtor 1bc360 x1 @+0x3e0 +
   ring@+0x408 zero; C: ctor 8eca00 dtor 1bc3a0 x2 @+0x428; D: ctor 8ec9c0
   dtor 1bc3e0 x4 @+0x480}; voice-hash zero [+0x520..]; EFX zero span;
   lock [+0x580] mutex 95e8a0 + CV 95ebec@+0x50 + [+0x98]=0. E8 x1. */
/* T8 append-reserve 0x1408b8fa0(ring_rbx): hdr {arr+0,cap+8,head+0xc,count+0x10};
   grow-if-full max(2cap,0x20) -> resize8 8e2260; count++; slot=((head-1)+count)%cap
   div@fe0 STAY DIV; ret &arr[slot], NO store. Frag2 @8ff0 tween: resize 8e1290
   + 0x28B zero-init slot. E8 x11 (frag1 register). */
/* T8 get-by-index 0x1408bac00(ring_rcx,idx_edx): NO-pdata leaf 18B between heads
   8babd1(end 8babfd) and 8bac20; slot=(head+idx)%cap div@ac07 STAY DIV;
   ret arr[slot]. E8 x67. Neighbours (no H mint): 8bac20 clear E9x2,
   8bac60 spatial_remove_handle (F) E8x2. */
/* T16 append-init 0x1408db9c0(ring_rdi): hdr {arr+0,cap+8,head+0xc,count+0x10};
   grow max(2cap,0x20) -> resize16 8e14a0; count++; slot=((head-1)+count)%cap
   div@ba04 STAY DIV; elem16 zero {+0,+8} + ctor 17b550(elem); ret elem. E8 x117. */
/* render-host find 0x1407d1b40(ctx_rsi,arg_rbx,host_ra? r8_rbp): alloc 0x1a8 UI
   elem (vt chain 0xb93570/babb70/b92b70/ba90b0), append host+0x3f8 ring (resize8,
   div@1c8e), vcall+8; colour/applier fan-out (254620x3,618d80,619710,627980,
   [rax+0x138], 9x [objvt] setters); s277 scans 613a40(host+0xbb670) +
   613b90(host+0xbb5c0); 10x key loop (471180 lookup, div@2122, type gates,
   register div@21b3 + 60c510); twin finds bb5d0 {arr bb5d0 cap bb5d8 div@2209
   head bb5dc count bb5e0; str16 [elem+0x218] len [elem+0x220] vs key 9a1850@222b}
   + bb5e8 {div@2267, 9a1850@2289}; hit re-resolve div@23df/@2419/@24cc + 60c510;
   tail 804b10x2 + "01_block" build. 12 divs STAY DIV. E8 x1 (7cca80). */
/* s279 batch (chat enqueue + shared dtor + password/general-tab builds +
   peer-label + logic executor -- fresh bodies scan_h279.txt):
   logic chat event 0x28 (alloc 95ca68): vt b13308(dead)->aeace0(wins, COL bde080
   TD c_event_logic_to_game_chat_message); str16 A {+8 ptr,+0x10 len} from rdx,
   str16 B {+0x18 ptr,+0x20 len} from r8 (17ca10+9a1120 len+1, empty-skip);
   tail-jmp 236ed0(queue,node). E8 x1. No divs.
   shared scalar-deleting dtor 695ed0(this_rbx,flags_edi): free [this+8] via
   9b6ac0 if non-null, [this+0x10]=0, [this]=ba3160 (base game_to_logic),
   flags&1 -> sized-free 0x20 via 95c65c; ret this. Homes: vt b54320
   (COL bf2e40 TD debug_spawn_vehicle) slot0 + vt b881d0 (COL be0350 TD
   spawn_test_location) slot0 -- SAME body, canonical name F-home. E8 x0.
   password view build 704880(self_r12,arg_r15): slot0 vt b0e3c0 (COL bc4be0
   TD c_ui_main_menu_multiplayer_password_view); elems 0x58(vt chain
   b93570/babb70/b92b70)->8f4750, 0x88("stormworks"@b91078+"Enter server
   password:"@b06ef0 via 258520)->[self+0x88], 0xc8 text-input 246ab0->
   [self+0x90], buttons 263820 x2 (arrow_left@ba5290->[self+0x98],
   action_tick@b1a8d0->[self+0xa0]). E8 x0. No divs.
   general_tab virtual_8 64b580(tab): slot1 vt b7acb0 (COL bc9fc8 TD
   general_tab@c_ui_playlist_script_editor); help rows: "Default Game
   Commands"@ba9790 + ?reload_scripts/?kick/?ban/?add_admin/?remove_admin/
   ?add_auth/?remove_auth/?save + lua overview + g_savedata explainer;
   17ca10/9a1120 x32, 6420d0 x21, 95ca68 x10, 9b6ac0 x35; tail-jmp 24c770.
   E8 x0. No divs.
   peer desynced label 796b40(peer,token,r8,id): div@cad [r8+8] subholder,
   div@ce5 [r14+0x1e0] 2af0-ring; match [entry+0x68]==[peer+0x80]; legs
   246f00 x3 + 247140 x3 + 9a1850 x3 + 17c2c0 x2 ("+%d"@b0812c) + 246fd0 x2;
   selects slow@b08154/synced@b0816c/desynced@b081a8; >=50 exit. 2 divs
   STAY DIV. E8 x1 (executor @8f08).
   logic executor 7b6060(sim_r13,arg2_r14,arg3_rdi,arg4_r9): type=[r12.vt+8]()
   cmp 0x42 ja->tail, JT@b9208 jmp rcx@60e4; 195 direct calls/62 distinct +
   8x [rax+0x128]; nested rings +0x5b0/+0x5c8 appends @844f/866f removes
   @8894/8a0f (resize8 grow/shrink, heads loaded-only); peer-label
   796b40@8f08. 60 divs STAY DIV (nested mask-valid per J, recorded-not-
   joined). E8 x1 (84d380 @572). */
/* s280 batch (route thunk + wardrobe handler + research/inventory applies +
   mission-editor key dispatch + 2 wire factories -- fresh bodies scan_h280.txt):
   route thunk 0x140735c90(r10=[owner+0x10]): slot=([+0x64c4]%[+0x64c0]) div @ca0,
   rcx=[+0x64b8]+slot*0x270, jmp astar 0x14057c410. GAP (no pdata), vt slot148
   @0x140b1d5c8 (c_script_operators COL bd4cd8). 1 div STAY DIV.
   wardrobe handler 0x140769f20(holder,ctx,body,out): gauntlet @f68-fc3 (memcpy
   +23f8->+2400 narrow tail), clear byte+274=0 @ffd + [+24d8]+6c=0, leave-evt
   vt b4d3e8 imm17 enqueue [ctx+340], pilot-evt vt b87a88 (dead stamp b13308)
   2 str16 @+10/+20 enqueue; tail-jmp 53d950. 0 divs.
   begin-research 0x140783450(holder,peers,req): mode [req+10]: 1->finder 46e640
   (bb670 ring), 0->scan bb6a0 ring; gates def48/bb680/budget bb2c vs def3c;
   alloc 28 push-before-fill bb670 ring, budget-=def3c, fan-out 22fd80+22d250/peer.
   4 divs STAY DIV (@4d5/@51a/@5c3/@633).
   inventory-item 0x140783690(holder,peers,id,item): binsearch ring 6380 by
   [elem+98]==id (div @705), veh gates, table cf5fe8+item*c8, finder 3252e0,
   [veh+4208/4200/4254] stores, flag legs 290e40/290c10, record 8cb640 tail.
   3 divs STAY DIV (@705/@7a9/@7c9).
   mission key dispatch 0x140829190(self,input,code,pressed): OR d89..->b92aa/
   b92a9, 6x getter 21abb0 compares (2808..29c0) -> b92a3..a8 = pressed, focused
   [b88d8] vcall +a0 early-ret1, keys 1b/18/2b/3d(mode bc==1f)/41 -> callees.
   vt slot6 @af1028+0x30 (COL be6a60). 0 divs.
   manual-door factory 0x1408f9560(stream): alloc 30, tag 92 @+8, vt b823a0
   (TD set_manual_door, q0 2257f0), zero payload, exchange call. 0 divs.
   audio-mood factory 0x1408fa500(stream): alloc 18, tag af @+8, vt b66b88
   (TD set_audio_mood, q0 21de90), zero [ev+10], exchange call. 0 divs.
   Frag2 @8fa550 is a distinct factory (tag b3, vt b6b580) -- not merged. */

/* ---- s281 block (2026-12-10, session 281): creature-sit driver, inventory-use switch,
   c2s use-workbench/edit-vehicle applies, save-dialog children, load-object clear,
   peer-record block dtor. Offsets verbatim from scan_h281 bodies. ---- */

/* creature_sit_update_driver @0x1407632d0: holder=rcx(r15,[rsp+0x60] inner=[holder]),
   rdx/r8 unused, r9=peer ctx (r12), stack[rbp+0x300]=body (r14), r13=[body+0x210].
   Seat ring at holder+0x6398 {buckets@6398, cap@63a0 div @0x14076349b, head@63a4, count@63a8};
   id ring holder+0x6378 (0x140546e20 ids); binsearch ring holder+0x6380 {buf@6380 cap@6388 div edi @0x1407643f7}
   by [elem+0x98]; terrain ring holder+0xbb268 {buckets@bb268, cap@bb270 div @0x140764034, head@bb274, count@bb278}
   stride 0x28; peer ring {buckets@+0x1c0, cap@+0x1c8 div @0x1407641ee, head@+0x1cc, count@+0x1d0};
   state4 ring body+0x440 {buckets@440, cap@448 div @0x1407645ec/769, head@44c, count@450} stride 0x50.
   Body fields used: +0x3c8 state, +0x3cc, +0x3d0/3d4, +0x3d8..3e8 pos vec,
   +0x3f0 clamp[1,2], +0x3f4, +0x470/478/480/488/490/498/4a0 ids+ptrs,
   +0x460/468 link slots, +0x43c, +0x440 ring head. Sub+0x98 id, +0x3f4/+0x404/+0x408/+0x414/+0x418 vitals.
   Placement gate 0x140769710(holder, body) @0x140764430. */

/* inventory_use_apply_dispatch @0x14076d150: elem=r8(r13), src=stack77(r14)=[rbp+0x77];
   veh: [elem+0x90]->[veh] (esi default 0); r12b=[elem+0x4d8]; switch key [src+0]
   (key-4 cmp 0x45 ja default @0x14076d1d4-df; byte table @0x14076d9f8, dword table @0x14076d9c8);
   item idx = [src+0]*0xc8 stored [rsp+0x30] @0x14076d1ad-b4; byte field writes:
   [elem+0x3ed]=[src+0xc], [rbx(holder? rcx)+0xc5c]=[src+0xc], [rbx+0xbcf]=[src+0xc],
   [rbx+0xbc0]=0x3dcccccd(0.1f)/0x3e4ccccd(0.2f), [rbx+0xc64]=[src+0xc], [rbx+0xc68]=0,
   [elem+0x4d9]=[src+0xc], [elem+0x3f0]=0 gate. cef64f global reads @0x14076d35c/5db/8c5. */

/* apply_c2s_use_workbench_request @0x140783f30 (2-frag chain 6292B): frag1 entry,
   frag2 @0x140784e30 same arg frame (own ret @0x1407857c4). Rings: peer {+0x1c0 cap+0x1c8
   div @0x140783fb9}, c2s-hash {buf@+0x64b8 cap@+0x64c0 div @0x14078409a head@+0x64c4},
   stride-0x270 elems (per s280 route thunk twin). Workbench ctx via 0x14056adf0
   (24-ring key lookup, no owner check). Save path via 0x1404c9060 (segs
   "working"/"/vehicle_groups/"/"%u"/".xml" per E s92, EXTRA fresh 423B).
   'vehicle' str16 @0x140b858f8 @0x1407849d9/ad3. */

/* apply_c2s_edit_vehicle_request @0x140787fb0 (3540B): rcx, rdx=request(r14),
   r8=api(rdi), r9=game, stack20, stack28=(u16)sender, stack30=request(rsi).
   Loader 0x1404c8710 @0x1407881ab; seat 0x140769590 @0x14078869d; path 0x1404c9060
   @0x1407886de; 'vehicle' @0x140788875/961; clear 0x1408df050 @0x140788cfe;
   grow 0x1408e2260 @0x140788be1. */

/* c_ui_element_save_game_dialog @0x14079e330: vt 0x140b0a678 (34 slots, q0=0x14064b1f0,
   slot1=THIS @vt+8, slot2=0x140242ce0, slot3=0x14079e9b0). COL 0x140be9fc8
   TD .?AUc_ui_element_save_game_dialog@@. Children: label->[this+0x70] (id 0xe,
   colour 0xff5678c0), editbox->[this+0x58] (0x80 alloc), buttons via 0x140263820.
   Tail-jmp [rax+0xf0] @0x14079e9a4 (NO ret). */

/* vehicle_load_object_clear_members @0x1408df050 (759B, obj 0x408): str16 frees
   descending: +0x3f0(len+0x3f8,cap+0x3fc) .. +0x318(len+0x320) -- 12 head frees
   @0x1408df070..df21e (len!=0 gate, zero ptr+len+cap), then sub-clears
   8bb990/89e050/89dfb0/8c08c0/8bf8e0/8bfa00 + 4cf290/8bcd50 + 5 more frees.
   Rets @0x1408df33a/346. Ctor sibling 0x1404be240 (calls clear via 0x1405499b0? per A pin). */

/* network_peer_record_block_dtor @0x1408df350 (415B, record 0x1a8): tail cleanup
   0x1408d3c20(record+0x188) @0x1408df36b (134B); str buf@+0x170 len@+0x178 free iff
   len!=0 @0x1408df373-382, zero +0x17c; pair ring {cap@+0x150 div @0x1408df3ba}
   stride 0x20, frees @0x1408df3e1/407; queue clears 0x1408d3f20 x3 @0x1408df434/466/498
   + frees @0x1408df443/475/4a7/4c7; tail-jmp 0x1408eca40 @0x1408df4ea (NO ret).
   Caller (remove 0x14023fba0 / retire 0x14023f6f0) sized-frees the record itself. */

/* ---- s282 block (2026-12-10, session 282): sim-init giant, mode9 subobj ctor/register
   pair, editor giants (slot6 update, slot12 dispatch, slot20 command dispatch),
   dispatch interior tail-store label. Offsets verbatim from scan_h282 bodies. ---- */

/* c_game_state_simulation::virtual_8 @0x1407a2e40 (39405B/8085 insns, ret @0x1407ac82c):
   vt 0x140b1b778 (slot0 0x1407b9410, slot1=THIS @0x140b1b780, slot2 0x1407ac830).
   COL 0x140bee530 TD .?AUc_game_state_simulation@@. Args rcx=this(r13),
   rdx(rsi), r8, r9(rbx); [this+0x30]=r9 @0x1407a2ef5. Scene-load callee
   0x140741cf0 @0x1407a3004 (2209B). Env predicate 0x1402c2cb0 @0x1407a4075.
   FULLCHAIN: 74 distinct callees, 1532 direct calls, 0 int divs.
   Init-pass only (vt-only reachability, E8 x0). */

/* vehicle_editor_mode9_subobject_ctor @0x1407ba570 (1319B/256 insns, ret @0x1407baa96):
   subobj=rcx(r14), arg2=rdx(rdi), arg3=r8(rbp), arg4=r9(rsi), arg5=stack.
   [sub+0x00..0x48] zeroed; str16 resets 0x14017b550 x4 (sub+0x40 @5d2/e3/fc
   + @8c1); [sub+0x98]=arg5 @0x1407ba60a (SOLE writer of +0x98);
   logic-owner ctor 0x14038fcf0 on lea[sub+0x118] @0x1407ba66a (subtree
   rings at sub+0x160/228/240/258 per J pin); allocs 0x14095c9f8 x2;
   camera ctor 0x140194310 @0x1407ba910; str16 copy 0x14017ca10/0x1409a1120
   @aa5d/a7a; tail stamps [sub+0x74a0]=rsi / +0x74a8=rdi / +0x74b0=rbp /
   +0x74b8/+0x74c0 stack args. 0 divs. Sole caller editor ctor 0x1407cbae0
   @0x1407cc88f (rcx=lea[editor+0x2760]). Size >=0x7740 (B pin). */

/* sim_context_98_doctrine_register @0x1407baaa0 (1578B, NO ret, tail-jmp
   0x1407c9760 @0x1407bb0c5): owner=rcx(r14), arg2=rdx(rbx), arg3=r8(r13),
   arg4=r9. [owner+0x74c8]=r9, [owner+0x74d0]=1.0f. Descriptor builds:
   0x140691b90(lea[owner+0x7398]) @0x1407baaf0, 0x1406908c0(lea[owner+0x7438])
   @0x1407bab03, 0x1401bb650(lea[owner+0x73e8]) @0x1407bab16, all with
   mgr rdx=[owner+0x74b0]. [owner+0x98] loads-only (writer is sibling ctor
   above). Obj ring-push into [[owner+0x98]+0x30] (grow 0x1408e2260, div
   @0x1407bac23); 10-iter lookup divs @0x1407bafb2/@0x1407bafd8.
   3 divs STAY DIV. Sole caller 0x1407cca80 @0x1407ce4cc (rcx=owner+0x2760). */

/* c_game_state_vehicle_editor vtable 0x140b524f8 (COL 0x140bc6cb8 TD
   .?AUc_game_state_vehicle_editor@@): slot0 0x1408141b0, slot1 0x1407cca80,
   slot2 0x1407d2fe0, slot3 0x1407d3570, slot4 0x1407d4000, slot5 0x1407d64f0,
   slot6 0x1407d6740 (=virtual_48, byte +0x30), slot7 0x1407eb410 (render),
   slot12 0x1407f6c10 (=virtual_96, byte +0x60), slot20 0x1407fdf70
   (=virtual_160, byte +0xa0). Mode dword [this+0xe7c] (9 = mode9 legs). */

/* c_game_state_vehicle_editor::virtual_48 @0x1407d6740 (16673B/3812 insns,
   ret @0x1407da860): this=rcx(rsi), arg2=rdx(r13), arg3=r8(rdi), arg4=r9(r15),
   r12=[rbp+0xac0] stack arg. Head: 0x1407f43b0 @0x1407d67a6, 0x1407d6520
   @0x1407d67ae, 0x140811950(sec=lea[this+0x448]) @0x1407d67c0,
   0x1408111a0(r9=lea[this+0x3f8]) @0x1407d67d8; mode9 leg 0x1407be7b0
   (lea[this+0x2760]) @0x1407d67fa on [this+0xe7c]==9. FULLCHAIN 605 calls /
   122 distinct (8f4750 x28 own-ring appends lea[rsi+0x20f0] per B pin).
   4 divs STAY DIV (@0x1407d6aa9 [rsi+0x1800], @0x1407d6e21/@4a r8d,
   @0x1407d7263 [rbp+0x98]). Per-frame editor update (slot6), NOT render. */

/* c_game_state_vehicle_editor::slot_12_large_dispatch @0x1407f6c10
   (16584B/3725 insns, ret @0x1407facd7): vt slot12 @0x140b52558.
   Mode9 head 0x1407c3a90 @0x1407f6cbf (sole caller). Creation pairs
   +0x3c0/+0x3f8 @0x1407f8e4c/61 + @0x1407f9425/3a w/ factory 0x1404605a0 x2.
   FULLCHAIN 298 calls / 90 distinct. 33 divs STAY DIV (ring-slot family:
   +0x20f8 x2, +0x2110 x2, +0x1800, +0x1818, r15d x7, r14d x5, [r13+8],
   [r13+0xb0], [r14+8], [r14+0xb0], r12d x2, r8d x3, [rbp-0x60] x2, ecx x2).
   Editor input/selection action, NOT per-frame render. */

/* c_game_state_vehicle_editor::virtual_160 @0x1407fdf70 (19596B pdata;
   code to decoded_end 0x1408029c9, ret @0x1408029bb, JT data from
   0x1408029bc): vt slot20 @0x140b52598. this=rcx(r14), arg2=rdx(rbx),
   arg3=r8(r13), arg4=r9(r12), cmd=[rbp+0x3b8]. Mode9: cmp [this+0xe7c],9
   jne miss @0x1407fdfc4 -> 0x1407c4720(this+0x2760) @0x1407fdfde, al!=0
   -> tail 0x140802989. Cmd JT: (cmd-2) cmp 0x8f ja 0x140802976 @0x1407fdff4,
   table @0x1408029bc, jmp rcx @0x1407fe010; 41 converge jmps to 0x140802976.
   FULLCHAIN 843 calls / 237 distinct, 0 divs. bb738 READ-only leg
   (@0x1407ffbc3-class, dedup ring [rbp+0x20]); NOT the bb738 grower. */

/* network_remote_player_tail_store_from_packet @0x140862fc5 (LABEL, interior
   of dispatcher 0x14085f6a0-0x1408685cc; wire-5 JT case): lookup
   0x14023f660 key=(u16)[ev+0x14] @0x140862fc5-c9, null->skip; hit copies
   [peer+0xa4]=[ev+0x18] .. [peer+0xb8]=[ev+0x2c] (6 dwords) @0x140862fd6-3012,
   then [game+0xce190]+0x3c43=1 @0x14086301f. Only writer of remote-player
   tail (+0xb8 desync metric). NOT a function entry (REJECTED.txt row 2). */
/* ---- s283 block (2026-12-10, session 283): server-list-entry trio (shared slot3/ctor/
   build/dtor), sim+0x38 render-holder ctor, workbench frag2 append-writer, game tick
   update + rogue predicates. Offsets verbatim from scan_h283 bodies. ---- */

/* server_list_entry vtable 0x140b80178 (COL 0x140be6050 TD
   .?AUserver_list_entry@tab_join@c_ui_main_menu_multiplayer_view@@):
   slot0 0x140704500 (scalar-deleting dtor, SECOND home @0x140b6ba60),
   slot1 0x140700be0 (=virtual_8 build, byte +0x08), slot3 0x1401df890
   (generic children update, SHARED in 172 tables), slot4 0x1401df950. */

/* ui_element_update_children_slot24 @0x1401df890 (186B/56 insns, ret @0x1401df949):
   this=rcx(rbx), arg2=rdx(rbp), arg3=r8(rsi). Children ring {buf@+0x30,
   cap@+0x38 div @0x1401df8c7, head@+0x3c, count@+0x40}; per child gate
   byte[child+0x1c]!=0 -> vcall [child.vt+0x18] @0x1401df8e1. Parent pos:
   byte[this+0x48] -> [this+0x10]=[parent+0x10] (@0x1401df8fa-90b,
   parent=[this+0x20]); byte[this+0x49] -> [this+0x14]=[parent+0x14]
   (@0x1401df91f-930). NO direct calls (indirect only). */

/* server_list_entry build @0x140700be0 (2283B/502 insns, NO ret, tail-jmp
   [rax+0x110] @0x1407014c4): self=rcx(r14), arg2=rdx(r15). 10x op-new
   0x14095ca68 (0x60 elem head @0x140700c36 vt 0xb93570 chain); appends via
   0x1408f4750 x5; loc-id 0x245 (Server Name) @0x140700d84 (A pin).
   Tail rcx=[self+0x58], rdx=arg2. */

/* server_list_entry dtor @0x140704500 (57B/17 insns, ret @0x140704538):
   self=rcx(rdi), flags=edx(ebx). Base destroy 0x1401e0530(self) @0x140704514;
   flags&1 -> sized-free 0xb8 via 0x14095c65c @0x140704526. Object size 0xb8. */

/* simulation_render_holder_ctor @0x1407418a0 (1099B/177 insns, ret @0x140741cea):
   holder=rcx(rdi), owner=rdx. [holder]=owner @0x1407418af; [holder+8]=
   vt 0x140b1d128 (script operators) @0x1407418bd; sub-ring init
   0x140794810(holder+0x28) @0x1407418cf; zero band +0x478..+0xca4;
   mutex holder+0x590 (0x14095e8a0) + cond holder+0x5e0 (0x14095ebec);
   word[holder+0x7d8]=0x100 @0x140741b9f; ortho camera embed
   0x140194310(holder+0x7e0) @0x140741baf. Defaults: [holder+0x488]=0x12c,
   [holder+0x490]=0x39b78034, [holder+0x54c]=-1, word[holder+0xa68]=1
   (async default) @0x140741be6, [holder+0xc80]=0x3c, ring hdr +0xc88=0,
   [holder+0xca0]=180.0f @0x140741ccc, [holder+0xca4]=1800 @0x140741cd6.
   Sole caller sim ctor 0x1407a2a80 @0x1407a2ac0 (rcx=sim+0x38). */

/* host_bb670_sibling_e0_append_writer @0x140784e30 (2452B/578 insns, ret
   @0x1407857c3; FRAG2 of chain-headed fn 0x140783f30, same arg frame):
   ctx=rcx(r15), arg2=rdx, arg3=r8, arg4=r9(r13), arg5=stack
   ([rbp+0x120]=(u16?) request r14). Workbench ring {buf@+0xe8,
   cap@+0xf0 div x4, head@+0xf4, count@+0xf8}; checksum field
   [scene+0xbbb28] (scene=[ctx]). Neighbour rings: bb670 query ring
   ([scene+0xbb670], 0x1404710f0 @0x14078515c), bb750 sibling ring
   (grow 0x1408e2260 @0x1407851ba, div r8d @0x1407851d4), hash ring
   {buf@[scene+0x64b8], cap@+0x64c0 div, head@+0x64c4, stride 0x270},
   peer ring {buf@[r13+0x1c0], cap@+0x1c8 div @0x140785533}. Vehicle-load
   0x408 object via 0x1404be240 @0x140785395. Wire-0xaa maker
   0x14022d300 @0x140785729. 9 divs STAY DIV. */

/* game_state_tick_update @0x140869530 (3367B/757 insns, ret @0x14086a256):
   game=rcx(r14), ctx=rdx(rdi), arg=r8(r13). ce130 int ring {buf@+0xce130,
   cap@+0xce138 div @0x14086967b, head@+0xce13c, count@+0xce140};
   ce2e0 holder harvest (10x div [r8+0x68] @0x140869dfa..feb ->
   r13 fields +0x56/+0x57/+0x5c/+0x5d/+0x58/+0x200/+0x204/+0x208/+0x90/+0x94);
   rogue gate: singleton byte+0x52 @0x14086a015 && [sim+0x3c72]!=0 ->
   (active=1@stack0x20, arg5=0@stack0x28) else (0,1) @0x14086a02b-3c,
   call 0x1405ca750([game+0xce160], ctx, game+0xcdac8) @0x14086a052.
   Sole caller dispatch 0x14084d380 @0x14084d41a. 11 divs STAY DIV. */

/* rogue_run_active_pred_a @0x14086d660 (97B/24 insns, rets @6b9/@6c0):
   game=rcx. TRUE iff [game+0x358]==0 && [sim+0x3c30]==0 &&
   ([sim+0x2b08]+0x84==0 || +0x85!=0) && [sim+0x3c72]==0 &&
   [sim+0x3c73]==0 && [singleton+0x3b]!=0 (sim=[game+0xce190]).
   Gates: +0x3c30, singleton +0x3b (twin B: +0x3c70, +0xa). */

/* rogue_run_active_pred_b @0x14086d6d0 (104B/28 insns, rets @72f/@737):
   game=rcx(rbx). TRUE iff [game+0x358]==0 && [singleton+0xa]!=0 &&
   [sim+0x3c70]==0 && ([sim+0x2b08]+0x84==0 || +0x85!=0) &&
   [sim+0x3c72]==0 && [sim+0x3c73]==0. Twin of pred-A; do NOT merge. */

/* ---- s284 block (2026-12-10, session 284): render-pack trio + render-state pair +
   camera ctor + mesh-draw trio + descriptor builder + blend mapper + target factory.
   All 12 formal-pending CONFLICTS rows discharged. Offsets verbatim from scan_h284. ---- */

/* render_target_pack_create_targets @0x14066e210 (211B/56 insns, ret @0x14066e2e2):
   subpack=rcx(rdi=pack+0x98), mgr=rdx(rsi), size_code=r8d. Ladder:
   r8d 0/1->0x200 @0x14066e257, 2->0x400 @0x14066e242, 3->0x800 @0x14066e250,
   4->0x1000 @0x14066e249 (else-branch by sub-chain @0x14066e225-240).
   temp str16 'mm_resource_target' (len 0x12) -> 0x1401b2630(mgr,ebx,ebx,r9d=4,
   stack20=2,&temp) @0x14066e2bd; [subpack]=rax @0x14066e2c2;
   [subpack+8/+0xc/+0x10/+0x14]=ebx>>1 @0x14066e2c5-cd. 0 divs.
   Sites: build @0x14066e48d (pack+0x98) + update @0x14066ece7 ([rbx+0xd0]). */

/* render_state_init_and_mark_dirty @0x1406d16c0 (4297B/921 insns, ret @0x1406d2788):
   obj r13. Packs: +0x2628 (app dims) @0x1406d232f, +0x2718 (0x480x0x280)
   @0x1406d23b6 via 0x14066e3a0. Tail: [obj+0x2bf0]=sil dirty @0x1406d26a1,
   [obj+0x2bf8]=time 0x140174e40 @0x1406d26a8, [obj+0x2bf4]=edi @0x1406d26b6,
   defaults [obj+0x29a0]=-1.0dbl, [obj+0x2b94]=0.1f. 1 div @0x1406d26f7. */

/* render_state_subobject_ctor @0x140898600 (3645B/713 insns, ret @0x14089943c):
   substate=rcx(rbx). [state]=0x140b86410 then 0x140b8fc00 @0x140898631/641;
   ~70 slots stride pattern (each [slot]=r13 + [slot+8]=0, then per-slot vt
   @0x140898660..0x1408990d9). Callees {0x140897fd0 @0x140898b38,
   0x140194310 @0x1408991cc}. 0 divs. Sites menu+0x570 @0x1408984a4 /
   game+0xf238 @0x140899714. */

/* mm_camera_perspective_ctor @0x140194310 (gap leaf, ret @0x140194578):
   cam=rcx. [cam]=0x140b0d4e8 @0x140194319; [cam+8]=[cam+0x30]=1.0dbl
   @0x140194326/32a; +0x10..+0x208 zero/1.0f identity band (1.0f stamps
   @0x140194369/b0/c4/c8/dc/f0/104/108/11c/130/144). 0 calls, 0 divs.
   E8 x61 incl wrapper 0x140194650 + 898600 @0x1408991cc. */

/* render_target_pack_build @0x14066e3a0 (2194B/520 insns, ret @0x14066ec31):
   pack=rcx(r13), mgr=rdx(r15), w=r8d(r12d), h=r9d(edi). Config +0xc0..+0xec
   (w/h +0xd0 @0x14066e41a, [pack+0xe0]=2, [pack+0xe8]=0x10 @0x14066e463):
   subpack 0x14066e210(pack+0x98) @0x14066e48d; 15x 1b2630 creates;
   tower 0x1401b2940(mgr,w,h,3) @0x14066e72b. 4 divs STAY DIV
   (@806/@810 [rbp+0x78], @956/@9fc r8d ring slots). */

/* render_target_pack_update @0x14066ec40 (3668B/917 insns, ret @0x14066fa93):
   pack=rcx(rbx), mgr=rdx(r13), w=r8d(esi), h=r9d(r15d). Size-code gate
   [rbp+0x67]vs[pack+0xd0] @0x14066ecb9: on change release
   0x1408d7ef0([mgr+0xc0],[pack+0x98]) @0x14066ecd1 + recreate via
   0x14066e210 @0x14066ece7. w/h flag @0x14066ecef-f7. 29 divs STAY DIV
   (16x div ecx + 6x div r8d + 4x div [rbx+0x50]/[rbx+0x68] + windows).
   92 calls/10 distinct (8d7ef0 x21, str x20ea, 1b2630 x16, tower x3). */

/* mesh_draw_color_attrib2 @0x1401bb500 (333B/75 insns, NO ret tail-jmp
   [0x140cec338] @0x1401bb646): material=rcx(rbx), geo=rdx(rdi), matrix=r8(r9),
   scale xmm3->xmm6. UniformMatrix4fv [[mat+0x28]+8] GLEW [0x140ce71b8]
   @0x1401bb529; Uniform1f [[mat+0x30]+8] [0x140ce6ff8] @0x1401bb539 (xmm3);
   RGBA byte quad @0x1401bb547-574 (movzx/cvtdq2ps/divss 255.0, [0x140bb4c74]).
   E8 x14. Sibling buffer/attrib3 share +0x30 base but differ (+0x38/+0x40). */

/* basic_shader_color_texture_descriptor_build @0x1401bb650 (460B/107 insns,
   ret @0x1401bb81b): desc=rcx(rdi), mgr=rdx(rbx). Shader str
   'basic_shader_color_texture' @0x140b88960 @0x1401bb68f -> prog
   0x1401b2db0(mgr,0,&str) @0x1401bb6ab -> [desc+8]=prog. 8 slot appends:
   attribs (prog+0x460 ring, [rdx+0x80] ctr): vertexPosition_in@[desc+0x10]
   @0x1401bb6d0, vertexCoord0_in@[desc+0x18] @0x1401bb6fe,
   vertexColor_in@[desc+0x20] @0x1401bb72c; uniforms (prog+0x58 ring,
   [rdx+0x400] ctr): mat_view_proj@[desc+0x28] @0x1401bb757, mat_world@[desc+0x30]
   @0x1401bb782, textureDiffuse@[desc+0x38] @0x1401bb7ad, alpha@[desc+0x40]
   @0x1401bb7d8, multiply_color@[desc+0x48] @0x1401bb803. E8 x7. */

/* mesh_draw_color_texture_buffer @0x1401bb8b0 (417B/92 insns, NO ret tail-jmp
   @0x1401bba4a): mat=rcx(rdi), arg2=rdx(rsi), tex=r8(rbx). Matrix
   [[mat+0x30]+8] @0x1401bb8d6, scalar [[mat+0x38]+8] @0x1401bb8e9, bind
   0x1401adc90 x1, buffer GLEW [0x140ceb7a0] @0x1401bb953. E8 x10. */

/* mesh_draw_color_texture_attrib3 @0x1401bba60 (405B/89 insns, NO ret tail-jmp
   @0x1401bbbee): mat=rcx(rdi), geo=rdx(rsi), tex=r8(rbx). Matrix
   [[mat+0x30]+8] GLEW [0x140ce71b8] @0x1401bba86, scalar [[mat+0x40]+8]
   [0x140ce6ff8] @0x1401bba99, bind 0x1401adc90, attrib GLEW [0x140ceb7a0].
   E8 x49 (22 in subpass 0x1406aa040). Hottest of trio. */

/* blend_factor_from_mode @0x1401be9e0 (gap leaf 84B incl JT, rets @bea00..33):
   mode=edx. edx>9 -> 0 @0x1401bea31. JT IMAGE_BASE-relative @0x1401bea34:
   0:0, 1:1(GL_ONE), 2:0x300(GL_SRC_COLOR), 3:0x306(GL_SRC_ALPHA_SATURATE),
   4:0x301(GL_ONE_MINUS_SRC_COLOR), 5:0x307(GL_ONE_MINUS_DST_COLOR),
   6:0x302(GL_SRC_ALPHA), 7:0x304, 8:0x303, 9:0x305. 0 calls/divs. E8 x9. */

/* mm_resource_target_multiple_factory @0x1401b2940 (387B/110 insns,
   ret @0x1401b2ac2): mgr=rcx(r12=mgr+0xc0), w=edx(edi), h=r8d(ebx),
   samples=r9d(esi), name=stack [rbp+0x50](r15). name str16 x3 copies;
   alloc 0x70 0x14095ca68 @0x1401b29ae; init 0x1401ade30(obj,w,h,&name)
   @0x1401b2a39; [obj]=vt 0x140b5d438 @0x1401b2a46; ring zeros
   [obj+0x48]/[+0x50]/[+0x58]/[+0x60] @0x1401b2a49-55; [obj+0x68]=samples
   @0x1401b2a59; inc [obj+8] @0x1401b2a6f; register 0x1401ad130(mgr+0xc0,obj)
   @0x1401b2a79. E8 x6. */
/* s285 block: option-(ii) mechanism-divergent re-adjudications (7 rows).
   Fresh bodies scratch/scan_h285.txt this session (SHA d854d698...86e0). */

/* vec3_normalize_in_place @0x140175690 (171B/44 insns, ret @0x14017573a):
   vec=rcx(rbx). Loads [vec+8]=x @0x14017569e / [+4]=y @0x1401756ab / [+0]=z
   @0x1401756b9; len2 mulss/addss @0x1401756be-d6; ucomiss 0,len2 ja ->
   fallback call 0x1409db3e4 @0x1401756eb else sqrtss @0x1401756e2; comiss
   len,0 jbe -> (1,0,0) leg [0x140bb434c]=1.0f @0x140175707; else 3x divss
   @0x1401756f8/fc/700; store-back [vec]/[+4]/[+8] @0x140175716/71b/720.
   E8 x192. 0 int divs. */

/* ui_draw_batch_execute_b_render @0x1401bb820 (140B/35 insns, NO ret,
   tail-jmp [0x140ce7030]=glUniform1i @0x1401bb8a5): batch=rcx(rsi),
   ctx=rdx(rbp), prog=rdi=[rcx+8] @0x1401bb834. glUseProgram
   [0x140ce71d0] @0x1401bb841 ecx=[prog+0x50]; enable loop i<[prog+0x4e0]:
   ecx=[prog+0x468+16*i] (rax=2i then *8) @0x1401bb856 ->
   glEnableVertexAttribArray [0x140ce6da0] @0x1401bb85d (16B stride;
   J 8B reading refuted); glUniformMatrix4fv [0x140ce71b8] @0x1401bb882
   loc=[[batch+0x28]+8], r9=ctx+0x108; tail glUniform1i loc=[[batch+0x38]+8].
   E8 x44. */

/* c_application_state_menu::ctor @0x140898450 (430B/94 insns,
   ret @0x1408985fd): obj=rcx(rdi). [obj]=vfptr 0x140afefd8 @0x140898466;
   base 0x1408976a0(obj+8) @0x14089846d; [obj]=vt 0x140b4da60 @0x14089847a;
   embeds: 0x140194310(obj+0x2f0) @0x140898484 (+[cam+0x278]=1.0f),
   0x140898600(obj+0x570) @0x1408984a4, 0x140899440(obj+0x33e0) @0x1408984b1,
   0x1406a63d0(obj+0xbd700) @0x1408984be; ringhdr zero band +0xbdbd0..+0xbdd28
   (4x 0x14017b550); tail 0x140739ed0(obj+0xbdd28) @0x1408985ed. E8 x1 @0x1408979d8. */

/* c_math_blend_value_float::slot1_is_moving @0x1408d2880 (gap leaf 23B:
   0x1408d2880-0x1408d2896, ret @0x1408d2896): this=rcx.
   return fabsf(*(float*)(this+0x24)) > 0.001f;
   movss [rcx+0x24] @0x1408d2880; andps [0x140bb6310]=0x7fffffff @0x1408d2885;
   comiss [0x140bb3d78]=0.001f @0x1408d288c; seta al @0x1408d2893.
   vt 0x140b9fbd8 slot1 @0x140b9fbe0. E8/E9 x0. NO-.pdata gap. */

/* settings_int_get_set_defaulted @0x1408f36c0 (CHAIN 598B/159 insns,
   ret @0x1408f3915): doc=rcx, node=rdx(rdi), key=r8(rsi), field=r9(r15),
   default=stack [rsp+0xe0]. Mode gate byte[doc+0x498]==0 @0x1408f36db:
   read leg find 0x1408da990 @0x1408f36f7 -> atoi 0x1409b7964 @0x1408f3713
   -> [field]=eax @0x1408f3718; write leg (mode!=0) default/store @0x1408f37c6.
   E8 x258. Sibling 0x1408f3920 settings_int_get_set distinct -- do NOT merge. */

/* steam_callresult_job_on_complete @0x1401f7320 (566B/154 insns,
   ret @0x1401f7555): job=rcx(r14), result=rdx(rsi), failed=r8b.
   Gates r8b!=0 @0x1401f733f / [result+8]!=1 @0x1401f7348 -> fail leg
   @0x1401f7521 (vcall [iface+0x98] @0x1401f7537); live: count=[result+0xc]
   loop with ring grow 0x1408f1500 + div r8d slot @0x1401f73a6 + ctx-init
   SteamInternal_ContextInit [0x140a97be8] @0x1401f73bd; token [job+0x38]:
   ==0x32 -> inc [job+0x40] + build 0x1401f7160/deliver 0x1401f7560 @0x1401f7459/7470;
   !=-1 -> vcall +0x98 @0x1401f74e8 + [job+0x38]=-1 @0x1401f74ee; tail
   user callback *[job+0x00]([job+0x08]) @0x1401f7501. E8/E9/qword x0 (vt-only). */

/* text_geometry_buffer_init @0x1408d0120 (181B/55 insns, ret @0x1408d01d4):
   buf=rcx(rbx), vcount=edx, icount=r8d(esi). Header {+0x00 vptr,+0x08 vcap,
   +0x10 iptr,+0x18 icap,+0x20 vcount,+0x24 icount}; zero caps @0x1408d0141-4b
   then cmp-vs-needed @0x1408d015b/8c always-realloc when nonzero (dead check);
   vbytes=24*vcount (edi=(3*edx)<<3) @0x1408d0155-158, ibytes=2*icount
   @0x1408d0189; alloc/free 0x1409b6adc/0x1409b6ac0 (align 0x10) x2. E8 x28. */

/* death_screen_state_transition_notify @0x14076a210 (350B/77 insns,
   ret @0x14076a36d): holder=rcx, queue=stack [rsp+0x60]. Edge latch byte
   holder+0x4bd vs r9b @0x14076a233/240; clear leg holder+0xbce=0 @0x14076a2bf
   (r9b==0 arm only); allocs 0x14095ca68 (0x10 x4 + 0x18 x1), queue pushes
   0x140236ed0 x4 + tail-jmp. E8 x2 (@0x140743876, @0x14076a5bd). */
/* s286 block: CONFLICTS-refresh first-H adjudications (7 rows).
   Fresh bodies scratch/scan_h286.txt this session (SHA d854d698...86e0).
   Prior s285 lines 1617-1624 carry their own TYPES-H s285 block (8 rows,
   12:50 CONFLICTS regen) -- not duplicated here. */

/* audio_create_stream_source @0x1401ac4f0 (430B/106 insns, ret @0x1401ac68d):
   mgr=rcx(rbp), out=rdx(r14), arg3=r8(r15), filename=str16* stack [rsp+0xd0](rsi),
   resume=[rsp+0xd8], fade=[rsp+0xe0], gain=[rsp+0xe8], loop=[rsp+0xf0].
   Ticket gate=mgr+0x580 (lock 0x14095e8d0 @0x1401ac534, claim [gate+0x9c]++,
   wait cv 0x14095ec38, unlock 0x14095e8f4 @0x1401ac577 BEFORE create);
   [out]=0; temp=str16 copy of filename @[rsp+0x60]; create
   0x1401ab5e0(rcx=mgr+0x420, rdx=arg3, r9=&temp,
   stack {out, loop byte, gain, fade, resume}) @0x1401ac61d UNLOCKED;
   finish turn serve++ [gate+0x98] + notify 0x14095ebc4; free src; ret out.
   E8 x1 sole @0x14028975f. 0 divs. */

/* fs_write_bin_and_delete_original @0x1401f0f90 (909B/248 insns,
   ret @0x1401f130c): gate=rcx(rsi), path=rdx([rbp-0x59]), data=r8(rdi),
   out=r9(unused beyond entry). Encode: copy data -> encoder 0x14017d880
   (mul/shr size est, allocs) -> header 0x140184de0 + blob {hdr16, origlen,
   payload}; name=path+".bin" @0x140b93020; write 0x1401f1320(gate, &name,
   &blob, flag0) @0x1401f1184; second ticket turn on gate (acquire
   @0x1401f11be, NOT held across build): delete-path=user-base 0x1401f43e0 +
   concat 0x1408f6d10; DeleteFileW IAT 0x140a971e8 (KERNEL32) @0x1401f124f
   on ORIGINAL (no .bin); finish serve++; ret write-result r13b (delete
   unconditional fresh). E8 x5. 0 divs. */

/* c_event_logic_to_game::slot0_dtor @0x140695540 (47B/14 insns,
   ret @0x14069556e): evt=rcx(rbx), flags=dl. [evt]=base vt 0x140b13308
   (RTTI .?AUc_event_logic_to_game@@) @0x14069554d; if flags&1 sized-free
   0x10 via 0x14095c65c @0x140695561; ret this. E8/E9 x0, qword x27 vt
   homes (incl derived set_voice_chat vt 0x140ba3ef0 slot0). Sibling
   0x140695830 (0x20 free) distinct -- do NOT merge. */

/* network_state_applier @0x14085e920 (3448B/848 insns, ret @0x14085f67b):
   game=rcx(r12), arg2=rdx, api=r8(rsi). self=[api+0x188]; if null or
   [self+0xd0]==0 -> tail; inqueue=self+0xc0 {arr,cap,head,count};
   loop idx<count: elem=arr[(head+idx)%cap] div @0x14085e9a9;
   switch [elem+8] JT @0x14085f67c cases 7..13 (7->0x14085e9d3 compat,
   8->0x14085ecbd pop-to-ce2f0, 9->0x14085ec95 tick-adopt gated
   [0x140cef64f]==0, 10->0x14085f0ac players, 11->0x14085f19a vehicles,
   12/13->0x14085f5c6 pop-to-ce320); tail clear 0x1408d3f20(self+0xc0)
   @0x14085f65b. E8 x2 (@0x14086ab1d, @0x14086d0f3). 15 divs STAY DIV. */

/* ptr_ring_get_by_index @0x1408af670 (NO-.pdata gap leaf 24B,
   ret @0x1408af687): hdr_ptr=rcx, idx=[rcx+8]. hdr=[rcx];
   return hdr.arr[((hdr.head + idx) % hdr.cap)] (div [hdr+8] @0x1408af67c);
   pure get, no store. Next sibling destroyer @0x1408af690 distinct.
   E8 x38. 1 div STAY DIV. */

/* ring_queue_remove_at @0x1408bb260 (179B/64 insns,
   rets @0x1408bb2ef/@0x1408bb312): ring=rcx(rbx) {arr,cap,head,count},
   idx=edx(r11d); removed=arr[(head+idx)%cap] div @0x1408bb27a RETURNED;
   shift successors down (2 divs/step @0x1408bb2a1/2ab); count--;
   count==0 -> free arr + zero arr/cap (head kept); else shrink cap/2 via
   0x1408e2260 iff count<cap/2 && cap>0x20. E8 x24. 3 divs STAY DIV. */

/* ptr_ring_clear @0x1408d3f20 (CHAIN entry leg 128B, rets
   @0x1408d3f8b/@0x1408d3f9f): ring=rcx(rbx) {arr@+0,cap@+8,head@+0xc,
   count@+0x10}; for i<count: free0x10(arr[(head+i)%cap] div @0x1408d3f4a)
   via direct 0x14095c65c; if cap!=0 free arr + zero arr/cap/count
   (head kept); cap==0 -> head=0 only. E8 x20. 1 div STAY DIV (entry leg).
   Frag2 pop-front @0x1408d3fa0 distinct body -- do NOT merge. */
/* s287 block: first-party RE-VERIFICATION of the s285 eight rows (SYMBOLS-H
   :1617-:1624, whose PROGRESS entry was never written). Fresh bodies
   scratch/scan_h287b.txt + scratch/objdump_*_s287.txt this session
   (SHA d854d698...86e0, 26482 ranges). Prior s285 TYPES block stands
   verbatim (7135-7201); this block records only verified deltas. */

/* vec3_normalize_in_place @0x140175690 (171B/44, ret @0x14017573a):
   verified float-divss x3 @0x1401756f8/fc/700, int divs ZERO (s285
   "0 int divs" concurred; first census pass misread divss as div).
   sqrt fallback call 0x1409db3e4 @0x1401756eb on ja leg; (1,0,0)
   fallback @0x140175707 (xmm8=1.0f [0x140bb434c]). E8 x192. */

/* ui_draw_batch_execute_b_render @0x1401bb820 (140B/35, NO ret,
   tail-jmp glUniform1i [0x140ce7030] @0x1401bb8a5): enable-loop
   stride 16B fresh (mov eax,ebx; add rax,rax; mov [prog+0x468+rax*8]
   @0x1401bb851-856) -- J 8B reading refuted fresh. E8 x44. */

/* c_application_state_menu::ctor @0x140898450 (430B/94, ret
   @0x1408985fd): dual vt stamps 0x140afefd8 @0x140898466 ->
   0x140b4da60 @0x14089847a (raw COL 0x140bf4338 fresh; slot2
   0x14083a7b0, slot7 0x140840690). E8 x1 @0x1408979d8. */

/* c_math_blend_value_float::slot1_is_moving @0x1408d2880 (gap leaf
   23B/5 insns, ret @0x1408d2896): fabsf([this+0x24])>0.001f via
   andps [0x140bb6310]=0x7fffffff @0x1408d2885 + comiss
   [0x140bb3d78]=0.001f @0x1408d288c. Blend vt 0x140b9fbd8 slot1
   sole qword @0x140b9fbe0 fresh. E8/E9 x0. NO-.pdata gap. */

/* settings_int_get_set_defaulted @0x1408f36c0 (CHAIN 598B/159,
   ret @0x1408f3915): mode gate byte[doc+0x498]==0 @0x1408f36db;
   read: find 0x1408da990 @0x1408f36f7 -> atoi 0x1409b7964
   @0x1408f3713 -> [field]=eax @0x1408f3718; write: equal-skip
   cmp @0x1408f37cd, "%lld" 0x1400923b0 @0x1408f384f, insert
   0x1408da900 @0x1408f38ab. E8 x258. 0 divs. */

/* steam_callresult_job_on_complete @0x1401f7320 (566B/154, ret
   @0x1401f7555): 1 int div @0x1401f73a6 STAY DIV (ring slot);
   token cmp 0x32 @0x1401f741a -> incl [job+0x40] @0x1401f7423 +
   build 0x1401f7160/deliver 0x1401f7560; cancel vcall+0x98 +
   [job+0x38]=-1 @0x1401f74ee; tail callback *[job] @0x1401f7501.
   E8/E9/qword x0 (vt-only). */

/* text_geometry_buffer_init @0x1408d0120 (181B/55, ret
   @0x1408d01d4): dead-cap-check re-verified (zero caps @
   0x1408d0141-4b then cmp/je @0x1408d015b/18c taken only at 0).
   24*vcount / 2*icount allocs. E8 x28. */

/* death_screen_state_transition_notify @0x14076a210 (350B/77,
   ret @0x14076a36d): queue gate [rsp+0x60]!=0 @0x14076a227;
   edge latch [holder+0x4bd] vs r9b @0x14076a233/240; clear leg
   [holder+0xbce]=0 @0x14076a2bf (r9b==0 arm only). E8 x2.
   0 divs. */

/* s288 block: resolver named-cache census (scan_h288b.txt)
   render_state resolver block (render_state+0x2c10..): ring hdr
   {buckets@+0x2c10, cap@+0x2c18, head@+0x2c1c, count@+0x2c20};
   20 cached ptrs +0x2c28..0x2cc0 step8 (rain..omni volumes per
   s54/s288 name map); float pair +0x2cc8/+0x2ccc (ctor-seeded,
   render_state_update-refreshed); matrix src +0x2cd8 (16 dwords).
   Entry (0x20, push @0x14066c5e0): {kind dword@+0 (0),
   str16@+8 (ptr,len@+0x10), payload qword@+0x18 (0, never written)}.
   No field reader on render_state base binary-wide (s288 census);
   sole consumers: 1/120 discarded walk + simcore count-cmp @0x1407b0464
   + header-address event enqueue lea @0x1407b04f6. */
/* s289 block: sim-core profiler lazy-init + resolver-ring consumer trace
   (scratch/objdump_simcore_enqueue_s289_win.txt, objdump_66cbb0_s289.txt,
   objdump_66d120_s289.txt, objdump_66c540_s289.txt, scan_h289.py/.txt;
   SHA d854d698...86e0, 26482 ranges). Refines s288 block (7135+); prior
   s288 entries stand verbatim, this block records deltas only. */

/* c_ui_debug_graphics_profiler (0x78 alloc @0x1407b047b; final vt
   0x140afdd50, COL 0x140be7698 TD .?AUc_ui_debug_graphics_profiler@@;
   transient stamps mm_ui_element 0x140b93570 -> composite 0x140babb70
   -> final during simcore init @0x1407b048b/@0x1407b04c7/@0x1407b04ec):
   +0x00 vt ptr (final 0x140afdd50)
   +0x1c byte open/visible flag (slot3 gate @0x14066d156; word=1 transient
        @0x1407b04b2 then byte=0 @0x1407b056a -> starts closed; F11 toggle
        site not traced s289)
   +0x20 owner backptr = sim+0x1b20 @0x1407b055f
   +0x30 composite subobject ring hdr {arr@+0x30,cap@+0x38,head@+0x3c,
        count@+0x40} zeroed @0x1407b04d9-e0 (own bar elems appended here
        by slot1 via r14=lea [this+0x30])
   +0x48 word (=0 at init @0x1407b04e3), +0x4a dword (=0 @0x1407b04e7)
   +0x50 EXTERNAL ring-hdr pointer = &render_state+0x2c10
        (lea @0x1407b04f6, store @0x1407b04fd) -- RESOLVER ring, not owned
   +0x58 OWN ring hdr {arr@+0x58,cap@+0x60,head@+0x64,count@+0x68}
        (slot1 appends via r15=lea [this+0x58] @0x14066cdd0; slot3 loops
        i<count @0x14066d1c9; slot0 dtor frees arr [this+0x58] @0x14066d4f4)
   +0x70 footer/total text elem ptr ([this+0x70]=footer @0x14066d07a)
   Slots: +0x00 dtor 0x14066d4d0, +0x08 build(bars) 0x14066cbb0,
   +0x10 base 0x1401df7a0, +0x18 pulse(text) 0x14066d120,
   +0x20/+0x28/+0x30/+0x38/+0x40 base UI slots (fresh qword dump s289).
   Sole located ctor-call: simcore vcall+8 @0x1407b055c (synchronous). */

/* resolver ring (render_state+0x2c10) as consumed by profiler:
   hdr {arr@+0x2c10, cap@+0x2c18, head@+0x2c1c, count@+0x2c20};
   push base rdi=lea [render_state+0x2c10] @0x1406d30ff (resolver
   0x1406d30e0), push fn 0x14066c5e0 (entry 0x20 {kind@+0=0,
   strptr@+8, strlen@+0x10, payload@+0x18=0 store @0x14066c645}).
   slot1 (0x14066cbb0) reads hdr count/head/cap/arr + entry str only;
   slot3 (0x14066d120) additionally sums/reads entry+0x18 i64
   (@0x14066d18b/@0x14066d1e7) -> ms via /1e6 [0x140bb4ae0].
   s289 census (scan_h289.txt): no located writer of resolver
   entry+0x18 besides push-zero; timed [r8+rcx*8+0x18] stamps
   (@0x1407b0291-class, 4 sites in simcore) target 0x98-stride timed
   entries of the disjoint owner+0x1a0 ring. Cached ptrs
   +0x2c28..0x2cc0 still field-unread (s288 census stands). */

/* sim object profiler fields (simulation_render_submit_core
   0x1407b01a0; r14=sim, r13=render_state/r8, rsi=arg2/rdx):
   +0x2318 cached profiler elem ptr (gate cmp @0x1407b0457, store
        @0x1407b0563) -- lazy singleton, once per sim state
   +0x1b20 UI owner object; ring hdr at owner+0x30 =
        {arr@+0x1b50, cap@+0x1b58, head@+0x1b5c, count@+0x1b60}
        (grow rcx=lea [rsi+0x30] @0x1407b0526; B +0x1b50 concurred)
   owner+0x50 (sim+0x1b70) passed as rdx to slot1 vcall @0x1407b0552. */

/* s290 block: profiler visible-byte genericity + nav dispatch tail
   (scratch/scan_h290.py/.txt, objdump_ui_base_slots_s290.txt,
   objdump_1e4100_s290.txt, objdump_simcore_full_s290.txt +
   objdump_simcore_tail_s290.txt, objdump_66cbb0_s290.txt;
   SHA d854d698...86e0, 26482 ranges). Refines s289 block (TYPES-H
   s289 profiler entry stands: vt 0x140afdd50, +0x1c byte, +0x50
   external ring). This block records deltas only. */

/* mm_ui_element (base of profiler/composite hierarchy):
   TD .?AUmm_ui_element@@ (raw COL decode fresh s290:
   final profiler COL 0x140be7698 hierarchy bases
   [self mdisp=2, composite mdisp=1, mm_ui_element mdisp=0];
   composite COL 0x140bd6ac8 TD .?AUmm_ui_element_composite@@;
   mm_ui COL 0x140bde1f0 TD .?AUmm_ui_element@@):
   +0x00 vt ptr
   +0x08/+0x0c/+0x10/+0x14 pos floats (ctor chain 0x1401df700
        stores xmm1/xmm2/xmm3/stack40 there)
   +0x18 dword arg (stack48)
   +0x1c WORD visible/pad pair: byte+0x1c = VISIBLE flag
        (birth word=1 in every ctor chain: 0x1401df700
        @0x1401df734, twins 0x1401e0590/0x1401e0740/
        0x1401e0be0/0x1401e29c0, slot1 child @0x14066ce57,
        simcore profiler @0x1407b04b2); byte+0x1d = pad/focus
        neighbour (focus byte lives at +0x1d on OTHER objects
        per nav-focus 0x1401e4100 @0x1401e4247/426b/428e --
        do not conflate); byte+0x1e = 0 at birth.
        Readers (byte-cmp, fresh census): generic composite
        walks 0x1401df890 @0x1401df8d2, 0x1401df950
        @0x1401dfa82, 0x1401dfb20-class @0x1401dfb82,
        0x1401dfd90 @0x1401dfdd2, 0x1401dfe60 @0x1401dfea2,
        0x1401dff30 @0x1401dffc3, 0x1401e0200 @0x1401e0262 +
        profiler override 0x14066d120 @0x14066d156.
   +0x20 parent/backptr (0 at birth)
   +0x28 float =1.0f at birth
   Composite adds ring hdr at +0x30 {arr@+0x30, cap@+0x38,
        head@+0x3c, count@+0x40}; +0x48/+0x49 parent-pos
        inherit bytes; +0x4a dword arg.
   Profiler instance: simcore clears byte+0x1c=0 after lazy
   build (@0x1407b056a) so slot3 never fires on located paths;
   singleton cached at [sim+0x2318] (sole sim-base pair
   @0x1407b0457/@0x1407b0563; disp-0x2318 census x10 fresh).
   Generic dispatch that WOULD reach it: owner+0x30 ring walk
   via slot+0x18 (0x1401df890) on visible children; nav tail
   0x1401e4100 @0x1401e4316-320 gated (t-[navctx+0x4a8])>0x10.
   No profiler-specific setter located (UI-cluster byte
   stores: simcore 7b01a0 x14 other-objects, F2 7b2110 x4
   [*[sim+0x2ae0/2ae8]], 7b3100 x9, 7b6060 x31 -- none via
   [sim+0x2318]). */

/* navctx (0x1401e4100 ui_navigation_maintain_focus rcx=rbx):
   +0x50 generic-update r8 arg anchor (lea [navctx+0x50])
   +0x1d8 focused elem ptr; +0x1e8 gate byte (collect arm);
   +0x1f0/+0x1f8 focus scratch (zeroed @0x1401e430f);
   +0x4a8 last-generic-update stamp (16ms throttle).
   Focus byte at [focused+0x1d] (enter=1 @0x1401e426b,
   leave=0 @0x1401e4247/428e) -- distinct from visible +0x1c. */
/* s291 block: app graphics-init tail + render subctx +0x5e8 block + pool list + timed pair.
   Offsets from fresh bodies scratch/objdump_{1bd750,6e8bc0,1b2d10,1ac9b0,1ac940}_s291.txt
   + gap windows scratch/objdump_{6e9350_gap,1ad130_gap}_s291.txt (this session). */

/* app object (graphics_context_init 0x1401bd750 field pins) */
typedef struct h291_app_graphics_fields {
    /* +0x2c8 audio manager (audio_device_init callee, result discarded) @0x1401bd789 */
    /* +0x8    subobject A (slot+8 vcall arg rdx=lea[app+8]) @0x1401bdacb */
    /* +0xda8  default VAO id (GenVertexArrays/BindVertexArray once) @0x1401bda00-18 */
    /* +0xdb0  subobject B (slot+8 vcall rcx) @0x1401bdaf8 */
    /* +0xde0  ptr to {flag@+0, float@+0xc/+0x10/+0x14 = 1.0f x3} @0x1401bdad5-ef */
    /* +0xdf0  embedded program obj: uniform-name slots [r8+0x460] owner ring,
               [r8+0x58] slots, name-table ptrs @+0x5b0/+0x5b8/+0x5c0/+0x5c8
               (vertexPosition_in/mat_view_proj/mat_world/color) */
} h291_app_graphics_fields;

/* render subcontext 0x988 (ctor 0x1406e8bc0); +0x5e8 block 0x120 (init 0x1406e9350) */
typedef struct h291_render_subctx_block5e8 {
    double d0_00;    /* +0x00 = 1.0  @0x1406e935c */
    double d0_28;    /* +0x28 = 1.0  @0x1406e935f */
    double d0_50;    /* +0x50 = 1.0  @0x1406e9383 */
    double d0_78;    /* +0x78 = 1.0  @0x1406e9387 */
    double d0_80;    /* +0x80 = 1.0  @0x1406e938b */
    double d0_a8;    /* +0xa8 = 1.0  @0x1406e9392 */
    double d0_d0;    /* +0xd0 = 1.0  @0x1406e93e1 */
    double d0_f8;    /* +0xf8 = 1.0  @0x1406e93e8 */
    /* all other qwords +0x08..+0x118 zero; dword +0x11c = 1.0f @0x1406e9422 (0x120 total) */
} h291_render_subctx_block5e8;
/* subctx defaults band (ctor tail @0x1406e90cc-9334): +0x73c/+0x758/+0x75c = 1.0f,
   +0x770 = 0x3a03126f, +0x774 = 0x3e19999a, +0x78c = 0xf0, +0x7b4 = -1,
   nested rings @+0x7d4/+0x7f8 (0x140176860), +0x81c = 0x42960000,
   +0x874 = 1.0f, +0x878 = 3.0f, +0x880 = 0.1f, +0x888 = 0.8f, +0x88c = 1.0f,
   +0x890 = -1, +0x894/+0x898/+0x89c = 1.0f, +0x8a0 byte 0, +0x8a4 = 1.0f,
   AABB zero +0x8a8..+0x8d0, +0x8e0 = 0x45fa0000, +0x8e4/+0x8ec/+0x908 = 1.0f */

/* intrusive pool list (append-with-unlink 0x1401ad130) */
typedef struct h291_intrusive_list {
    void *head;      /* +0x00 */
    void *tail;      /* +0x08 */
    uint32_t count;  /* +0x10 (inc on append @0x1401ad16d/@0x1401ad18f) */
} h291_intrusive_list;
typedef struct h291_intrusive_elem {
    /* +0x00 vtable (geometry vt 0x140b16ac0 for factory elems) */
    /* +0x08 refcount dword (factory inc @0x1401b2d8f) */
    void *prev;      /* +0x10 */
    void *next;      /* +0x18 */
    void *owner;     /* +0x20 = list ptr @0x1401ad169/@0x1401ad18b */
} h291_intrusive_elem;

/* timed-section pair (push 0x1401ac940 / pop 0x1401ac9b0) */
typedef struct h291_timed_entry {
    /* samples: open n @+16n+0x00 (push @0x1401ac99c), close n @+16n+0x18 (pop @0x1401ac9dd);
       8 pairs max (+0x00..+0x88), count dword @+0x90, stride 0x98 */
} h291_timed_entry;
typedef struct h291_timed_ring {
    void **arr;      /* +0x00 (0x98-stride entries) */
    uint32_t cap;    /* +0x08 (push div @0x1401ac96a) */
    uint32_t head;   /* +0x0c */
    /* +0x78 ptr-array (depth stack of entry ptrs); depth dword @+0xf8
       (push inc @0x1401ac954, pop dec @0x1401ac9f6) */
} h291_timed_ring;

/* --- s292 additions (worker-H, 2026-12-10) ---
   Offsets from fresh bodies scratch/objdump_1ad1a0_gap_s292.txt
   + scratch/objdump_7418a0_s292.txt + scratch/objdump_7418a0_mid_s292.txt
   + scratch/objdump_7418a0_site_s292.txt (this session). */

/* remove-and-delete twin of intrusive append (0x1401ad1a0; list layout as h291_intrusive_list) */
typedef struct h292_intrusive_remove_node {
    /* +0x00 vtable (slot0 scalar-deleting dtor target, tail-jmp @0x1401ad1fb with edx=1) */
    /* +0x10 prev, +0x18 next, +0x20 owner -- all zeroed on remove @0x1401ad1e6-ee
       (before the deleting-dtor jump, so the dtor never sees list links) */
} h292_intrusive_remove_node;

/* simulation render holder (ctor 0x1407418a0, sim+0x38 subobject) -- s292 site pin */
typedef struct h292_sim_render_holder_s292 {
    /* +0x00 owner/world ptr ([rdi]=rdx @0x1407418af) */
    /* +0x08 script-operators vtable 0x140b1d128 @0x1407418bd */
    /* +0x7e0 ortho camera embed (ctor 0x140194310 @0x140741baf, vt 0x140b95578
       @0x140741bbb, matrix floats -1/1/-1/1 @cam+0x278..0x284) */
    /* +0xa68 word = 1 (async flag) @0x140741be6 */
    /* +0xa88 ring (0x140176860 @0x140741c04-0b) */
    /* +0xac0 block5e8-planar subobject 0x120 (init 0x1406e9350 @0x140741c17-1e:
       SAME 0x120 double-defaults block as subctx+0x5e8, second field home) */
    /* +0xbe0 byte (sil) @0x140741c23; +0xbe4 ring (0x140176860 @0x140741c2a) */
    /* +0xc88/+0xc90/+0xc98 ring hdr zero; +0xca0 = 180.0f; +0xca4 = 1800 (s283 pins) */
} h292_sim_render_holder_s292;
/* s293 block: render ring headers (batch ctx), batch-dispatch loop, gadget setup/draw, program kind field.
   Evidence: scratch/objdump_{672270,6745e0,6d0460_full,685010,685110,1ad200}_s293.txt (fresh this session). */
struct pw_h_render_ring_e8_hdr_1b0 {   /* at ctx+0x1b0; push 0x140672270, grow 0x1408e4d00 (max(2cap,0x20)) */
    void *entries;      /* +0x00 */
    int32_t cap;        /* +0x08 (r10d; pow2-or-min-0x20 by grow-first induction) */
    int32_t head;       /* +0x0c (only loaded in push; dec-in-register) */
    int32_t count;      /* +0x10 */
}; /* 0x14 */
struct pw_h_render_ring_e8_hdr_258 {  /* at ctx+0x258; push 0x1406745e0 (typed) -- identical header shape */
    void *entries;      /* +0x00 */
    int32_t cap;        /* +0x08 */
    int32_t head;       /* +0x0c */
    int32_t count;      /* +0x10 */
}; /* 0x14 */
struct pw_h_render_ring_e8_entry {    /* stride 0xe8, ctor 0x1408b0700; fields touched by 672270/6745e0 */
    void *elem;         /* +0x00 */
    int32_t a8;         /* +0x08 */
    int32_t a_c;        /* +0x0c */
    /* +0x10..+0x8f: two 4x4-matrix compose outputs (0x140179da0 x2) via 0x80B stack buf */
    double pos_x;       /* +0x90 (6745e0: camera-relative mid at +0x90..+0xb8) */
    double pos_y;       /* +0x98 */
    double pos_z;       /* +0xa0 */
    double pos_w;       /* +0xa8 */
    /* +0xb0/+0xb8 further pos lanes */
    float f_c4;         /* +0xc4 */
    int32_t d_c8;       /* +0xc8 */
    int32_t d_cc;       /* +0xcc (672270) */
    int32_t d_d0;       /* +0xd0 (672270 only) */
    uint16_t w_d4;      /* +0xd4 (672270 zero; 6745e0 byte @+0xd5) */
    float dist2;        /* +0xd8 (6745e0 typed only: cvtpd2ps of squared camera distance) */
    uint8_t b_dc;       /* +0xdc */
    uint8_t b_dd;       /* +0xdd (672270 zero) */
    float f_e0;         /* +0xe0 (6745e0 only) */
}; /* 0xe8 */
struct pw_h_batch_mesh_hdr {          /* *param_1 of 0x1406d0460: ptr ring, stride 0x48 (rdi=r12*9) */
    void *entries;      /* +0x00 ([rax] -> r8 base @6d048e, entries @+0x18 via compose arg) */
    /* count at [r8+0x10] (gate @6d04a3); per-elem type word at elem+0x40 (movzx @6d0530) */
}; /* header size not pinned */
struct pw_h_gadget_subobj {           /* rcx of 685010/685110 (editor gadget descriptor) */
    void *prog_holder_8;    /* +0x08 -> rdi: prog @+0x50, attrib table @+0x468 count @+0x4e0 */
    void *loc_10;           /* +0x10 -> [loc+8] attrib0 location (685110) */
    void *loc_18;           /* +0x18 -> [loc+8] attrib1 location */
    void *loc_20;           /* +0x20 -> [loc+8] matrix uniform (685010) */
    void *loc_28;           /* +0x28 -> [loc+8] matrix uniform (685110) */
    void *loc_30;           /* +0x30 -> [loc+8] color uniform */
    void *loc_38;           /* +0x38 -> [loc+8] vec3 uniform */
    void *loc_40;           /* +0x40 -> [loc+8] scalar uniform (685010 xmm6) */
    void *loc_48;           /* +0x48 -> [loc+8] scalar uniform (685010 tail) */
    void *loc_50;           /* +0x50 -> [loc+8] bool uniform (flag^1) */
}; /* 0x58 */
struct pw_h_program_kind_field {      /* field at program+0x28; init 0x1401ad200 */
    int32_t kind;       /* +0x00 (embedded ctor passes 0) */
    /* str16 name @+0x08: ptr @+0x08, len @+0x10 */
}; /* 0x18 */
/* s294: render submit-context ring cluster (+0x78..+0x418) — push family + cull-prepass pairing.
   All headers share shape {arr@+0, cap@+8, head@+0xc, count@+0x10} (0x18). Stride/grower per ring:
   +0x78 : stride 0x80, slot append via 0x1408b0ac0 (no grow/div in push fn), elem {ptr@0,0@8,count@0xc,mat16@0x10..0x50}
   +0x168: stride 0xe8, grow resize232 0x1408e4d00, imul 0xe8
   +0x1b0: stride 0xe8, grow resize232 (s293 672270)
   +0x228: stride 0xe8, grow resize232 (s294 674370)
   +0x258: stride 0xe8, grow resize232, typed dist2 @+0xd8 (s293 6745e0)
   +0x270: stride 0xe8, grow resize232 via r9d variant, typed leg (s294 674870)
   +0x2d8: stride 0xe8 (B:958 early note; corrected header +0x228 per B:962 -- do not use 0x2d8)
   +0x318: stride 0xc8, grow resize200 0x1408e45a0, entry flag word @+0xc0, c1@+0xc1, c2@+0xc2 (s294 673080)
   +0x348: stride 0xe0, grow resize224 0x1408e4490 (J:366)
   +0x360: stride 0xc8, grow resize200 (673920, H-lined s13-era)
   +0x378: stride 0xe0 x2 div sites in funnel, _indexed submit arms (J:358)
   +0x390: stride 0xc8 (J:358 correction vs B 0x200)
   +0x3a8: stride 0xc8, grow resize200 (s294 673b30)
   +0x3c0: stride 0xc8, grow resize200 (s294 673d40)
   +0x3d8: stride 0xc8, grow resize200 (s294 673f50)
   +0x3f0: stride 144 (lea9+shl4), grow resize144 0x1408e4380, identity 1.0f qword @+0x10, AABB @+0x50
           (s294 674160); prepass flag byte @+0x80 (vs +0xc0 for c8/e8 families)
   Cull-prepass (0x1406d3860 sim_camera_cull_prepass): per ring walks slot div + stride, plane loop
   j=0..5 call 0x140186ab0(AABB@entry+0x90 (or +0x50 for +0x3f0), plane_j), verdict byte -> [entry+0xc0]
   (+0x80 for +0x3f0), counters [ctx+0x8d8] total / [ctx+0x8dc] visible. Funnel 6de000 re-tests
   planes 0..5 per element then reads [entry+0xc1] vs arg byte for glCullFace mode (s294 fresh:
   je skip @6de12c -> test al,al / je 6de1db @6de13d-3f; cmp [rsi+0xc1],r14b / je @6de145-4c). */
/* s295: sim_camera_cull_prepass 0x1406d3860 full walk table (4775b pdata 6d3860-6d4b07). Planes @rsp+0x50
   (6 x 0x18 {double d; float n[3]}), counters [ctx+0x8d8] total / [ctx+0x8dc] visible (never reset in fn).
   Call walks (186ab0, AABB@+0x90 unless noted): hdr buckets -> stride/flag:
   168/e8/c0, 180/f0/c0, 198/f8/c0, 1e0/118/c0, 1b0/e8/c0, 498/70/AABB+38/flag+68,
   4b0/b8/AABB+58/flag+88, 4c8/d8/c0, 4e0/d8/c0, 4f8/e8/c0, 510/288(lea9<<5)/AABB+80/flag+118,
   450/128/AABB STACK@rsp+20 (entry+48/58/68 + ctx trans)/flag+7c,
   3f0/144/AABB+50/flag+80, 228/e8/c0, 240/118/c0, 258/e8/c0, 270/e8/c0,
   138/256/c0, 150/256/c0, 3a8/c8/c0, 3d8/c8/c0, 3c0/c8/c0, 570/3b8/AABB+340/flag+370.
   Inline walks (point/box float dot6, no call): 480/36/flag@+20(ea), 558/3c/flag@+1c,
   588/70/flag@+58 (+0x5c extent scaled by const [0x140bb413c]).
   Tail: union AABB [ctx+0x930..958] reset to +-DBL_MAX, byte [ctx+0x960]=0;
   point ring 5a0 stride20 flag@+c expands union; ring270 re-walk (2nd div cap+278)
   flag-gated (+c0!=0) expands union w/o counters. NOT walked: funnel 318/330/348/378/390,
   1c8/210/288/2a0/360, +0x78 ring80 (no flag slot; push 6763c0 traversal-only). */

/* s296: batch_dispatch type0 double-push + batch_count sibling + submit inline walks + holder packet/tile + map pass + debug overlay + descriptor twin + tile ctx + tiny helpers */
typedef struct h296_batch_child_elem_48 { /* 0x48 stride, type word at +0x40 */
  void *ptr;          /* +0x00 elem ptr [rsi+rdi*8] */
  uint16_t type;      /* +0x40 type word (0/1/2/3) */
} h296_batch_child_elem_48;
typedef struct h296_batch_ring_hdr { /* child ring via [rcx] / [rcx+0x68] */
  void *array;        /* +0x68 (batch_count) / via [rcx] (batch_dispatch) */
  int32_t cap;        /* +0x70 count gate in 6d0c20 [rcx+0x70] */
  int32_t head;       /* +0x74-class */
  int32_t count;      /* +0x70-class gate [r8+0x10] in 6d0460 */
} h296_batch_ring_hdr;
/* 6d0460 type0: 671b40 (hdr+0x168 e8) OR 672270 (hdr+0x1b0 e8) by flag, THEN 673080 (hdr+0x318 c8);
   types1/2 second pass + type0-only 673080 leg. 6d0c20: 672c50(+0x1f8)/672990(+0x240)/672700(+0x1e0)
   then 6734e0(+0x378 e0) for type0/type1. Disjoint rings, intentional dual-fill. */
/* holder rings (6a5ae0): {array@+0x5f68,cap@+0x5f70,head@+0x5f74,count@+0x5f78} stride ptr;
   second {array@+0x64b8,cap@+0x64c0,head@+0x64c4} stride 0x270 imul. elem key u32@+0x18 | u32@+0x1c<<32. */
/* map pending ring (6a7a50): {array@map+0xfe0,cap@+0xfe8,head@+0xfec,count@+0xff0} dword codes. */
/* slot_array1504 hdr: {array@+0,cap@+8,head@+0xc,count@+0x10} stride 0x5e0 grow max(2cap,0x20) via 0x1408efb30. */
/* glyph rec (1b9630): 0x20 stride {cp@+0} in array@[font+8] cap@[font+0x10] off@[font+0x14]. */
/* contour elem (1b9f20): 0x18 {ptr@+0, qword@+8, dword@+0x10, dword@+0xc empty-leg zero}. */

/* s297: font atlas cursors + holder carrier rings + tile-ctx slot table.
   Evidence: scratch/objdump_{1b96a0,6a4080,6df570}_s297.txt + scratch/scan_h297.txt (fresh this session). */
/* font atlas (1b96a0): two atlas bitmaps 0x1000000 (16MiB @0x1401b98d7) + 0x4000000 (64MiB @0x1401b9cd8),
   grid 0x1000x0x1000; cursor pair [rbp+0x1d8]=x / [rbp+0x1e0]=y (+4 advance, clamped 0x1000 @9af4-b23);
   glyph ring r13 {arr@[r13]=r10d words, cap@[r13+8], head@[r13+0xc], count@[r13+0x10]} (divs @99b9/@9bd8);
   append ring r14 {arr@[r14], cap@[r14+8], head@[r14+0xc], count@[r14+0x10]} stride 0x20 (div @9bac, grow 8e13a0 max(2cap,0x20));
   scale xmm7=96.0f [0x140bb4c14], uv xmm9=1/4096 [0x140bb3d34]. */
/* holder carriers (6a4080, rbx=holder): 8 ptr rings {arr,cap,head,count} at
   +0x5f98/+0x5fa0/+0x5fa4/+0x5fa8 (R1 @4287), +0x5fe0/+0x5fe8/+0x5fec/+0x5ff0 (R2 @46e8),
   +0x5fb0/+0x5fb8/+0x5fbc/+0x5fc0 (R3 @495c), +0x30/+0x38/+0x3c/+0x40 (R5 @4a72),
   +0x4cb0/+0x4cb8/+0x4cbc/+0x4cc0 (R6 @4ac7), +0x6380/+0x6388/+0x638c/+0x6390 (R7 @4d99),
   +0x5f68/+0x5f70/+0x5f74/+0x5f78 (R8 @5019, shared header with tile leg 6a5ae0);
   + R4 register-cap walk arr [rbx+0x6380] (div r13d @49d6, cdq/sar mid @49c7-cc);
   + R9-R12 ring r13 {arr@[r13+0x68], cap@[r13+0x70], head@[r13+0x74]} stride 0x28 (lea*5),
     divs @5104/@525d/@564a/@57fd. All (head+idx)%cap STAY DIV. */
/* tile ctx (6df570, r14=ctx): program slots +0x718 ptr / +0x720,+0x728,+0x730,+0x738 loc ptrs
   (tile_mapping_height_pass); +0x748 ptr / +0x750,+0x758,+0x760,+0x768 (tile_mapping_land_pass);
   target slots +0x7b0,+0x7b8,+0x7c0,+0x7c8,+0x7d0,+0x7d8 (mm_resource_target ptrs);
   +0x7e0..+0x7ef = (2,2,2,2) int32 vec from [0x140bb5a30]; +0x7f8/+0x800 identity-buffer ptrs;
   mesh registry slots from +0xac0 (72 meshes/* via 20f8a0). Funnel consumer: lea +0x7d8 -> 66e2f0. */

/* s298: mode-2 compact-loop entry + key-bindings copy + controls refresh + mipmapped factory + subview bind arms.
   Evidence: scratch/objdump_{6fe940,6fee10,6f5460,1b27c0,66e2f0}_s298.txt + scratch/scan_h298.txt (fresh this session). */
/* key-binding entry (mode-2 compact @6fe x135 stride 0x58; copy 6fee10 same stride):
   str16 name @-0x20 (live) / len @-0x18; str16 second @-8 / len @+0;
   live fields +0x28..+0x53 (dwords -0x10,-0xc,+0,+8,+0xc,+0x10,+0x14,+0x18,+0x1c,+0x20,+0x24,+0x28,+0x2c + bytes +0x30..+0x33);
   DEFAULT-mirror slots read by compact loop: +4,+0xc,+0x14,+0x24,+0x1c, byte +0x29 -> live +0,+8,+0x10,+0x20,+0x18, byte +0x28.
   Entry base per copy: rbx=src+0x20 (entry0). */
typedef struct h298_keybind_entry_58 {
  pw_j_str16 name;      /* +0x00 live name (copy src[-0x20]) */
  uint32_t   len2;      /* +0x18 live len */
  uint16_t   pad;       /* +0x1c */
  void      *ptr2;      /* +0x20 second string ptr (copy src[-8]) */
  uint32_t   len2b;     /* +0x28 second len */
  uint32_t   pad2;      /* +0x2c */
  uint8_t    bytes4[4]; /* +0x30..+0x33 */
} h298_keybind_entry_58;
/* settings object (6fe940/6f5460 consumer): live block +0x50 flags (bit0/bit1), +0x56 word, +0x58 dword,
   +0x7c float (*100 slider0), +0x80 float (slider1 raw), +0x78 byte (controls byte), +0x90 dword,
   +0x94 byte, +0x120 int (segmented), +0x1b0/+0x1b8 str16; tab object carries +0x70/+0x78/+0x80/+0x88/+0x90/+0x98/+0xa0 children, cache +0xa8/+0xac. */
/* mm_resource_target_mipmapped (1b27c0): alloc 0x58, vt 0x140b079a0 (COL 0x140be9ff0 TD .?AUmm_resource_target_mipmapped@@),
   [+0x48]=0, [+0x4c]=8 (mip count), [+0x50]=caller flag stack5, refcount [+0x8]. Siblings: 1b2630 single vt 0x140b0b6e8 [+0x4c]=ms/[+0x54]=flag; 1b2940 multiple vt 0x140b5d438 alloc 0x70 [+0x68]=samples. */
/* subview bind (66e2f0): target {fbo@+0x28, w@+0x2c, h@+0x30}; arg0: r8d==0 clear-arm (unit4 unbind + 1adf90), !=0 full bind+viewport; common tail viewport = ((sub&1)*w/2, (sub>>1)*w/2, w/2, w/2) -- h w-derived as shipped. */
/* s299 block: 6fe730 twin full body + 6eec20 rows ring + mipmapped slot chain + 8e1290 grower.
   Evidence: scratch/objdump_{6fe730,6fe730_mode2,6eec20,1af7d0,1af6a0,1af800,8e1290}_s299.txt
   + scratch/scan_h299.py/.txt (fresh this session; SHA d854d698...86e0, 26482 ranges;
   controls funnel E8x3 / vec3norm E8x192 / resize8 E8x3060 reproduce s291-s298). */

/* video-settings twin dispatch owner (6fe730 @0x1406fe730, switch [owner+0x60]):
   tab object = [owner+0xd0] (mode2 rbx @0x1406fe7b9; mode2 tail rcx=[rsi+0xd0] @8e5);
   alt 6fe940 same slot (s298). Settings fields written mode2: +0x50 flag bits,
   +0x7c/+0x80 floats, +0x78 byte, +0x120 int (as s298 block). Mode2 ring reads:
   [[tab+0x70]+0x78] bit0 ring, [[tab+0x78]+0x78] bit1 ring, [[tab+0x80]+0x90] slider0,
   [[tab+0x88]+0x90] slider1, [[tab+0x90]+0x78] byte ring, [[tab+0x98]+0x78] int ring
   (div caps [ring+0x68] / [ring+0xa8]). */

typedef struct h299_axis_rows_ring {
    void **rows;      /* +0x78 ring array (row ptrs) */
    int32_t cap;      /* +0x80 (divisor @0x1406eec50) */
    int32_t head;     /* +0x84 ((head+idx)%cap) */
    int32_t count;    /* +0x88 (loop bound @0x1406eec34) */
} h299_axis_rows_ring;
/* row: vcall slot +0x140 (rax=[row] @0x1406eec61, call [rax+0x140] @0x1406eec64) with ctx rdx. */

/* mm_resource_target_mipmapped vt 0x140b079a0 (COL 0x140be9ff0 TD .?AUmm_resource_target_mipmapped@@ name@TD+16 fresh):
   slot+0x00 0x1401ae7b0 shared target dtor;
   slot+0x08 0x1401af6a0 slot8_create_and_generate (GenFramebuffers+Bind, callee 1af3f0, JT bytes by [this+0x4c] 4..10, mip loop by [+0x50]);
   slot+0x10 0x1401af7d0 slot10_bind_and_detach (DeleteFramebuffers [this+0x28], gated counter dec);
   slot+0x18 0x14008fce0 ret0 stub (bytes c20000, no pdata);
   slot+0x20 0x1401af800 slot20_bind_and_blit (READ/DRAW blit mask 0x2600).
   Fields: [+0x28] FBO id, [+0x2c] w, [+0x30] h, [+0x48] tex-desc ptr (1af3f0 rcx), [+0x4c] format/mip-count (factory 8; slot-modes gate), [+0x50] mip count, [+0xc] byte counter. */

typedef struct h299_mipmapped_target_fields {
    void *vt;         /* +0x00 = 0x140b079a0 */
    uint32_t reserved_8; /* +0x08 refcount (factory inc @0x1401b28e4) */
    uint32_t byte_counter; /* +0x0c (slot8 adds bytes; slot10 decs counter block) */
    /* +0x28 FBO, +0x2c w, +0x30 h, +0x48 tex desc qword, +0x4c format, +0x50 mip count */
} h299_mipmapped_target_fields;

/* ring40 grower 0x1408e1290 (hdr {arr@+0, cap@+8, head@+0xc, count@+0x10}, stride 0x28=40):
   no-op cap-equal, free-zero cap0, else alloc newcap*40 + 1/2-seg wrap copy, head=0.
   R9 per-elem ring {arr@[elem+0x68], cap@[elem+0x70], head@[elem+0x74], stride 0x28} in 6a4080
   (r13=elem via [rbx+0x5f68] slot; [rbp+0x100] packet slot reloads) -- grower 8e1290 invoked
   from elem-creation paths (zero 6a* owners in census), caps pow2-or-0 by grow induction. */
/* s300 block: shared slot0 dtor body + single-target vt chain + 1b2630 re-discharge.
   Evidence: scratch/objdump_{1ae7b0,1af390,1ae530,1ae680,1ae700,1b2630}_s300.txt
   + scratch/scan_h300_run2.txt (fresh this session; SHA d854d698...86e0, 26482 ranges;
   controls funnel E8x3 / vec3norm E8x192 / resize8 E8x3060+E9x5 reproduce s291-s299). */

/* mm_resource_target vt 0x140b0b6e8 (COL 0x140bed020 TD .?AUmm_resource_target@@ name@TD+16 fresh):
   slot+0x00 0x1401ae7b0 slot0_scalar_deleting_destructor (free [+0x38], stamp base vt 0x140b5b2c8, sized-free 0x58);
   slot+0x08 0x1401ae530 slot8_gen_framebuffer (Gen+Bind, attach legs [+0x4c]/[+0x54], byte JT @0x1401ae658);
   slot+0x10 0x1401ae680 slot10_release_framebuffer (DeleteFramebuffer + gated DeleteTextures + counter sub);
   slot+0x18 0x14008fce0 ret0 stub;
   slot+0x20 0x1401ae700 slot20_bind_and_blit (SHARED with multisample vt; fresh qword census x2).
   Mipmapped vt 0x140b079a0 (COL 0x140be9ff0): slot0 SHARES 1ae7b0; slot+8/+0x10/+0x20 are the s299 bodies.
   Multiple vt 0x140b5d438 (COL 0x140bd8eb8 TD .?AUmm_resource_target_multiple@@): slot0 OWN 1af010 (0x70 shape);
   slot+8 1aec00 / slot+0x10 1aedd0 / slot+0x20 1aeef0 (B/J lane) -- task graph complete.
   Multisample vt 0x140b0dd98: slot0 own 1af390 (twin of 1ae7b0, sized-free 0x60); slot+0x20 SHARES 1ae700.
   Dtor base stamp 0x140b5b2c8 (COL 0x140becff8 TD .?AUmm_resource@@; slots [1ad0b0, stub x3]). */

typedef struct h300_target_vt_slot {
    void *slot0;   /* +0x00 scalar deleting dtor */
    void *slot8;   /* +0x08 create/gen */
    void *slot10;  /* +0x10 release/detach */
    void *slot18;  /* +0x18 0x14008fce0 ret0 stub */
    void *slot20;  /* +0x20 bind/blit */
} h300_target_vt_slot;
/* dtor frees [this+0x38] (name buf) via 0x1409b6ac0 gated nonnull, zeroes [+0x40] inside gate,
   stamps base vt 0x140b5b2c8, sized-free (edx bit0): 0x58 base+mipmapped / 0x60 multisample.
   Fields shared by slot8/slot10: [+0x28] FBO, [+0x2c] w, [+0x30] h, [+0x48]/[+0x50] tex descs,
   [+0x4c] ms/format, [+0x54] second-slot flag, [+0xc] byte counter. */

/* single-target factory 0x1401b2630 re-discharged (CONFLICTS:400): census E8 x43 fresh
   {20f4e0 x1, 66e210 x1, 66e3a0 x15, 66ec40 x16, 6df570 x4, 6e1700 x3, 7bb0d0 x2, 884d40 x1};
   body 3-copy name / alloc 0x58 / init / vt stamp / fields / register / frees -- H/J stand. */

/* s301 block: multiple + multisample vt chains completed (s300 (b) opens closed).
   Evidence: scratch/objdump_{1af010,1aec00,1aedd0,1aeef0,1af2a0,1af340}_s301.txt
   + scratch/scan_h301.txt (fresh this session; SHA d854d698...86e0, 26482 ranges;
   controls funnel E8x3 / vec3norm E8x192 / resize8 E8x3060+E9x5 reproduce s291-s300).
   All six censuses: E8/E9 x0, qword x1 sole at the vt slot (vt-only dispatch). */

/* mm_resource_target_multiple vt 0x140b5d438 (COL 0x140bd8eb8 TD
   .?AUmm_resource_target_multiple@@ tdRVA 0xccd5c0; factory stamp 1b2940 @0x1401b2a3f):
   slot+0x00 0x1401af010 slot0_scalar_deleting_destructor (ring-buckets free [+0x48]/[+0x50]
     gated + [+0x54]=0 unconditional + name free [+0x38]/[+0x40] gated + base stamp
     0x140b5b2c8 + sized-free 0x70);
   slot+0x08 0x1401aec00 slot8_gen_framebuffer (Gen+Bind, per-entry attach ring walk
     count [+0x58] / cap [+0x50] / start [+0x54] / buckets [+0x48] entry 12B, 1 div per
     entry, JT @0x1401aedac fmt4..10 -> w*h x{4,8,1,1,2,2,4}, glDrawBuffers count table
     @0x140adf7f8, [+0x68] depth leg, status discarded, unbind tail-jmp);
   slot+0x10 0x1401aedd0 slot10_release_framebuffer (DeleteFramebuffer + per-entry
     DeleteTextures IAT + [+0x68] leg + counter sub);
   slot+0x18 0x14008fce0 ret0 stub;
   slot+0x20 0x1401aeef0 slot20_bind_and_blit (r8b<<0xe + bit8 if r9b + bit10 if [this+0x68]==3
     + forced bit10 cleared when [rsp+0x80]==0; READ/DRAW blit mask 0x2600).
   +0x28 = 0x140bc6060 (.rdata pointer, vt end). */

/* mm_resource_target_multisample vt 0x140b0dd98 (COL 0x140bf0cf8 TD
   .?AUmm_resource_target_multisample@@ tdRVA 0xce0b80; factory stamp @0x1401b2bcf):
   slot+0x00 0x1401af390 slot0_scalar_deleting_destructor (s300; sized-free 0x60);
   slot+0x08 0x1401af2a0 slot8_gen_framebuffer (s301 CORRECTION of H:305's
     `multiple::slot8_gen_framebuffer_msaa` -- this vt slot is multisample's; Gen+Bind +
     up to 2x renderbuffer_upload 0x1401af090 legs gated [+0x4c]/[+0x54] samples [+0x58]
     + draw/read reset + status + unbind);
   slot+0x10 0x1401af340 slot10_release_framebuffer (DeleteFramebuffer + up to 2x
     DeleteRenderbuffers GLEW [0x140ce9650]; NO counter-block legs -- shape delta);
   slot+0x18 0x14008fce0 ret0 stub;
   slot+0x20 0x1401ae700 slot20_bind_and_blit SHARED with base (s300 qword x2).
   +0x28 string bytes (vt end). */

/* Object-size pins (sized operator delete edx in slot0, flag bit0):
   base+mipmapped 0x58 (1ae7b0) / multisample 0x60 (1af390) / multiple 0x70 (1af010).
   Shared fields: [+0x28] FBO, [+0x2c] w, [+0x30] h, [+0x38] name buf, [+0x40] name len,
   [+0x48]/[+0x50] attachment descs (multiple: ring hdr at +0x48 buckets/+0x50 cap/+0x54
   start/+0x58 count entry 12B {ptr,fmtdword@+8}), [+0x4c] ms gate, [+0x54] second gate
   (base/multisample) / ring start (multiple), [+0x58] samples (multisample) / ring count
   (multiple), [+0x60] depth desc (multiple), [+0x68] depth fmt (multiple), [+0xc] bytes. */
/* s302 block: texture-attach trio (slot8 callees) + ring118 push trio (batch-fn legs).
   Evidence: scratch/objdump_{1ae120,1ae810,1af090,672700,672990,672c50}_s302.txt
   + scratch/scan_h302.txt (fresh this session; SHA d854d698...86e0, 26482 ranges;
   controls funnel E8x3 / vec3norm E8x192 / resize8 E8x3060+E9x5 reproduce s291-s301).
   Censuses fresh: 1ae120 E8x2 (owner 1ae530), 1ae810 E8x2 (owner 1aec00),
   1af090 E8x2 (owner 1af2a0), 672700 E8x1 + 672990 E8x1 + 672c50 E8x2 (owner 6d0c20 frags);
   E9/qword x0 on all six. */

/* target texture descriptor (img arg of 1ae120/1ae810; single: [this+0x48]/[this+0x50]
   in slot8 1ae530; multiple: ring-entry 12B {id@+0, fmt@+8} + depth lea[this+0x60]):
   +0x00 uint32 texture id (GenTextures target, BindTexture source)
   +0x04 int32 format tag 1..10 (1ae120 switch; default ja -> @0x1401ae427 arm)
   +0x08 int32 format tag 1..10 (1ae810 switch; multiple shape -- the tag lives at +8
         where single reads +4; both twins share the descendent item... recorded as shipped)
   JT @0x1401ae4d0 (1ae120, 10 dwords RVA-from-IB) / @0x1401aebd4 (1ae810);
   per-arm: TexImage2D (internalformat/type pairs 0x81a6/0x1902+0x1405 x2,
     0x84fa/0x84f9->0x88f0, 0x1908/0x1401, 0x1908/0x1406, 0x8814/0x881a,
     0x1903->0x8227/0x8229/0x822d/0x822f) + TexParameteri mirror (0x2800/0x2801
     = 0x2600 GL_CLAMP) + FramebufferTexture2D GLEW [0x140ce9688] + "target"
     name-string build [0x140b87b0c] + glGetError drain IAT [0x140a97610]. */

/* renderbuffer descriptor (rb arg of 1af090; multisample slot8 lea[this+0x48]/[this+0x50]):
   +0x00 uint32 renderbuffer id (GenRenderbuffers/BindRenderbuffer 0x8d41 target)
   +0x04 int32 format tag (switch chain @0x1401af0fa-117: 1->@af23c, 4->@af1df,
     5->@af17f, 6->@af11d RenderbufferStorageMultisample 0x8814 @af131, else @af280
     status tail-jmp) + FramebufferRenderbuffer GLEW [0x140ce9658]. */

/* ring118 entry (stride 0x118 via reserve 0x1408b0660; pushes 672700/672990/672c50):
   +0x00 void *elem (pushed arg stored at reserve return @672768/9f4/cb4)
   +0x08 qword 0 (zero store @67276d/a00/cb9)
   +0x10..+0x40 matrix A 4x4 float (pack 0x140179da0 of ctx-translated 0x80B copy)
   +0x50..+0x80 matrix B 4x4 float (second pack)
   +0x90..+0xb8 double AABB 6x (672700/672990 only; 672c50 SHORT form has NO block)
   +0xc4 float, +0xc8 dword, +0xd4/+0xd5 bytes (672700/672c50),
   +0xd8 float dist2-squared (672990 only, computed @672b59-ba9), +0xdc byte,
   +0xe0 float (672c50), +0xe8/+0xf8 sub-array hdrs (setcap 0x1408d1620 x2),
   +0x108 dword, +0x10c dword, +0x110 float (tail fields all three).
   Reserve 0x1408b0660: grow-if-full (max(2cap,0x20) via 0x1408e47c0) + inc-count/
   dec-head/add/div cap @0x1408b06a0 (STAY DIV, delegated) + imul 0x118 + ctor
   0x1408b0700 (flag word=1 @+0xc0) + zero-init [+0xe8..0x110] (@0x10c=-1).
   Ring headers: 1e0 (672700, E8x1), 240 (672990, E8x1), 1f8 (672c50, E8x2)
   inside batch fn 0x1406d0c20 (frags 0x1406d0c4d/0x1406d0f80). */
/* s303 block: subpass draw/place family + marker entry fields + R9 ring.
   Evidence: scratch/objdump_{692300,693520,6ae440,6b0740,6b0b10,69ef90,
   8cb640,8b9100,8b8fa0,1bba60}_s303.txt + scratch/scan_h303.txt (fresh this
   session; SHA d854d698...86e0, 26482 ranges; controls funnel E8x3 /
   vec3norm E8x192 / resize8 E8x3060+E9x5 reproduce s291-s302).
   Censuses fresh: 692300 E8x1 (owner 6aa040), 693520 E8x1 (owner 6d16c0),
   6ae440 E8x3 + 6b0740 E8x4 + 6b0b10 E8x5 (subpass family), 69ef90 E8x2
   (map-pass 6a7a50 + sim-core 7b01a0); E9/qword x0 on all six. */

/* stars descriptor (frag2 builder 692490-69265c chained after draw 692300;
   consumer stars_draw_setup 0x140692730, H-owned): [slot+8] program res
   ("graphics/shaders/stars" @0x140afe0d0), [slot+0x10] vertex_position_in holder,
   [slot+0x18] vertex_color_in holder, [slot+0x20] mat_world, [slot+0x28]
   mat_view_proj, [slot+0x40] camera_position, [slot+0x48] additive_factor,
   [slot+0x50] animation_tick, [slot+0x58] height_fade_factor. */
struct pw_h_stars_descriptor_slot {
    void *field_00;
    void *program_res;   /* +0x08 "graphics/shaders/stars" */
    void *holders[32];   /* +0x10.. positions above */
};

/* volcanic_ash descriptor (693520, sole caller init 6d16c0): [slot+8] program
   res ("graphics/shaders/volcanic_ash" @0x140afea30), [slot+0x10/+0x18/+0x20]
   attribs vertex_position_in/vertex_color_in/vertex_normal_in,
   [slot+0x28] texture_heightmap, [+0x30] texture_noise, [+0x38] mat_view_proj,
   [+0x40] mat_world, [+0x48] anim, [+0x50] heightmap_min, [+0x58] heightmap_max,
   [+0x60] volcano_height, [+0x68] eruption_radius; out-elem ring @+0x4e8
   (entry kind dwords: 1 @+0x4e8-ish, name "gnormal_light_factor_out" @0x140af8030
   then "gcolor_out" @0x140af8000). */
struct pw_h_volcanic_ash_descriptor_slot {
    void *field_00;
    void *program_res;   /* +0x08 */
    void *holders[32];
};

/* marker entry (69ef90 args: entry_rcx, app_rdx, camera_r8, t_xmm3):
   +0x88/+0x90/+0x98 src doubles, +0xa0/+0xa8/+0xb0 prev doubles,
   +0x08/+0x0c scaled out floats (app scale [app+0x900]);
   camera matrix r8+0x1e0..0x220, facing triple +0x248/0x24c/0x250. */
struct pw_h_marker_entry_partial {
    uint8_t pad_00[0x08];
    float   out_x;       /* +0x08 */
    float   out_y;       /* +0x0c */
    uint8_t pad_10[0x78];
    double  src_88;      /* +0x88 */
    double  src_90;      /* +0x90 */
    double  src_98;      /* +0x98 */
    double  prev_a0;     /* +0xa0 */
    double  prev_a8;     /* +0xa8 */
    double  prev_b0;     /* +0xb0 */
};

/* R9 per-element ring (inside holder elem, walked by 6a4080 R9-R12):
   header at elem+0x68 {buckets@+0x68, cap@+0x70, head@+0x74, count@+0x78},
   stride 0x28, elem point doubles @+0/+8/+0x10, mode byte @+0x1c,
   type dword @+0x18. Grower = slot_array_resize_40 0x8e1290 (69 sites,
   elem-creation paths only; zero 6a* owners). NO appender in the 0x28
   family writes this header (s303 bounded negative: all 41 8cb640 sites
   write owner-board+0x378 or stack-local rings; 720 lea/add+0x68
   candidates binary-wide, zero followed within 14 insns by appender E8).
   Caps pow2-or-0 by grow induction; membership UNPROVEN (B-coordinated). */
struct pw_h_r9_per_elem_ring {
    void    *buckets;    /* +0x68 */
    uint32_t cap;        /* +0x70 */
    uint32_t head;       /* +0x74 */
    uint32_t count;      /* +0x78 */
};
struct pw_h_r9_elem_28 {
    double  px;          /* +0x00 */
    double  py;          /* +0x08 */
    double  pz;          /* +0x10 */
    int32_t type_18;     /* +0x18 (R11 switch) */
    uint8_t mode_1c;     /* +0x1c (R10 je gate) */
};

/* s304: map show-ring + display setters + refresh event + rect query.
   Layouts read fresh from scratch/objdump_{697790,6980e0,69d390,69d850,
   6a65a0,6950a0,8e6090}_s304.txt bodies this session. */
struct pw_h_show_ring_t8 {          /* [owner+0x88] ring, header @owner+0x98 */
    void    *entries;   /* +0x98 */
    uint32_t cap;       /* +0xa0 */
    uint32_t head;      /* +0xa4 (loaded only, dec-in-reg; zero head stores) */
    uint32_t count;     /* +0xa8 */
};
struct pw_h_map_display {           /* rcx=rbx in 69d390/69d850 */
    uint32_t legend_50;    /* +0x50 */
    void    *subobj_58;    /* +0x58 (+0x1c enable, +0x6c flag, +0x64/+0x68) */
    uint32_t step_d8;      /* +0xd8 (6980e0 stepped scan decrement) */
    /* 7 blend channels stride 0x30 @+0xe0..+0x200 {cur,prev,snap,target,err} */
    int32_t  mode_28c;     /* +0x28c */
    void    *sel_240;      /* +0x240 (mode==2 vcall+0x128) */
    void    *sel_248;      /* +0x248 (mode==4) */
    void    *sel_250;      /* +0x250 */
    void    *sel_258;      /* +0x258 */
    void    *sel_260;      /* +0x260 (mode==3) */
    void    *sel_268;      /* +0x268 (mode==9) */
    void    *sel_270;      /* +0x270 (mode==8) */
};
struct pw_h_refresh_event_28 {      /* alloc 0x28 in 6950a0 */
    void    *vt;          /* +0x00 (0x140b75fa8 second-wins) */
    uint8_t  flag;        /* +0x08 (dl copy) */
    uint16_t str16_len;   /* +0x18 (second str len) */
    uint32_t tag;         /* +0x20 (r9d; 0xff0000dc dead store first) */
};
struct pw_h_rect_pair {             /* {lo,hi} dwords passed to 8e6090 */
    int32_t lo;           /* +0x00 */
    int32_t hi;           /* +0x04 */
};

/* ===== s305 block: ui base ctor + minimised map + settings child + R9 exclusions ===== */
struct pw_h_ui_base_elem {            /* 6a63d0 ui_element_base_ctor blueprint (fresh) */
    void    *vt;          /* +0x00 chain 0x140b93570->0x140babb70->0x140b8afc8 mm_ui final */
    uint8_t  unk_08[0x10];
    uint32_t field_18;    /* +0x18 = 4 */
    uint16_t field_1c;    /* +0x1c = 1 */
    uint8_t  field_1e;    /* +0x1e = 0 */
    void    *field_20;    /* +0x20 = 0 */
    float    field_28;    /* +0x28 = 1.0f */
    /* T8 ring at +0x30 {arr @+0x30, cap @+0x38, head @+0x3c, count @+0x40} all 0 */
    uint16_t field_48;    /* +0x48 = 0 */
    uint32_t field_4a;    /* +0x4a = [rsp+0x58] (caller scratch) */
    /* four sub-vtable stamps at rcx+0x50 base: +0x60/+0xa0/+0xf0/+0x128-ish (see s305 finding 1) */
    /* zero band +0x128..+0x1a8; camera subobj at +0x200 (194310, vt 0x140b95578) */
    uint16_t field_488;   /* r8+0x488 = 0x100 */
    void    *field_490;   /* r8+0x490 = 0 */
    void    *field_498;   /* r8+0x498 = 0 */
};
struct pw_h_map_holder_minimised {    /* holder rcx in 6aeed0/6af0e0 */
    uint8_t  minimised_4f8; /* +0x4f8 toggle/set byte (GT26 producer) */
    void    *subobj_b20;    /* +0x90/+0xb20/+0xb38 siblings (+0x1c enable bytes) */
    float    camx_37c;      /* +0x37c clamped [100,100000] in 6aeed0 ==0 arm */
    uint32_t mode_38c;      /* +0x38c = 1.0f */
    int32_t  sel_508;       /* +0x508 != -1 gate for +0x52a */
    uint8_t  flag_52a;      /* +0x52a out flag */
    uint8_t  flag_5d4;      /* +0x5d4 singleton gate */
    uint8_t  pending_b18;   /* +0xb18 copy-arm gate */
    uint8_t  modeflag_1001; /* +0x1001 singleton-derived (6aeed0) */
};
struct pw_h_settings_child_elem {     /* 6eb7c0 settings_child_element_ctor */
    uint32_t field_18;    /* +0x18 = 4 */
    uint16_t field_1c;    /* +0x1c = 1 */
    float    field_28;    /* +0x28 = 1.0f */
    /* T8 ring at +0x30 zeroed; second T8 at +0xc0 zeroed */
    float    field_60;    /* +0x60 = 1.0f */
    uint16_t field_74;    /* +0x74 = 0xff00 */
    uint32_t field_130;   /* +0x130 = 2 */
    uint32_t field_134;   /* +0x134 = 0x1e (30) */
    uint8_t  flag_138;    /* +0x138 = dl (ctor arg) */
    /* lang strings (20e550 ids 0x1c8/0x1c9/0x1ca) at +0x140/+0x150/+0x160 */
};
/* R9 s305: per-elem header {buckets@+0x68, cap@+0x70, head@+0x74, count@+0x78}
   STILL has no identified writer: lane census 916 stores, zero header-tuple
   stores to holder-elem bases; base ctor 6a63d0 spells no +0x68..+0x78 stores.
   Membership UNPROVEN (B-coordinated, unchanged). */

/* R9 s306 (whole-binary leg): 16,470 mov-family stores at disp
   {0x68,0x70,0x74,0x78,0x5f68,0x5f70,0x5f74,0x5f78} across all 26,482 pdata
   ranges; ZERO carry a holder-header disp32; ZERO have a base flowing from a
   [reg+0x5f68] load within 12 or 48 insns (control: the same walk finds 6
   per-elem header LOADS in 0x1406a4080 itself). Only 4 ranges contain any
   0x5f68-family mem op (mega-range 0x140001da0 all-stack stores; 6a4080;
   6a5ae0 frags). Per-elem header formation remains unspelled: bulk-zero via
   computed base or unquoted elem ctor. Membership UNPROVEN (B-coordinated). */

/* ===== s307 block: batch-begin re-verify + R9 computed-base formation leg =====
   Evidence: scratch/objdump_1bb320_s307.txt + scratch/scan_h307.txt +
   scan_h307_run.txt (fresh this session; SHA d854d698...86e0, 26,482 ranges;
   controls funnel E8x3 / vec3norm E8x192 / resize8 E8x3060 reproduce s291-s306). */

/* ui_draw_batch_begin_a @0x1401bb320 (125B pdata-exact, rets=0 tail-jmp):
   rdi=[rcx+8] program; UseProgram [0x140ce71d0] ([rdi+0x50]) @bb341;
   enable loop i<[rdi+0x4e0] over [rdi+16*i+0x468] -> EnableVertexAttribArray
   [0x140ce6da0] @bb35d; tail UniformMatrix4fv [0x140ce71b8]
   (loc=[[rsi+0x20]+8], ptr=[rbp+0x108]) @bb396. Enable-side pair-start;
   no texture/disable surface (CONFLICTS:413 B unbind refuted fresh). */

/* R9 s307 (computed-base leg): all 69 grower 0x1408e1290 E8 sites pass a plain
   header pointer in rcx (mov rcx,rbx-class); ZERO form rcx via lea+0x68 and
   ZERO via [reg+0x5f68]-deref in 24-insn pre-call windows. Appenders sampled:
   8cb640 rcx=owner+0x378 (lea/add), 8b9100 rcx=mov, 8b8fa0 rcx=stack locals.
   Per-elem header formation has NO located writer in spelled OR computed
   lea/deref forms; residual = bulk-zero with no header displacements, or an
   unquoted elem ctor. Membership UNPROVEN (B-coordinated, unchanged). */

/* ===== s308 block: four stale DIV rows re-verified on fresh bodies =====
   Evidence: scratch/objdump_{1b2940,1b2db0,1be9e0,6bccd0}_s308.txt +
   scratch/scan_h308.txt + scan_h308_run.txt (fresh this session; SHA
   d854d698...86e0, 26,482 ranges; controls funnel E8x3 / vec3norm E8x192 /
   resize8 E8x3060 reproduce s291-s307). */

/* mm_resource_target_multiple_factory @0x1401b2940 (387B pdata-exact):
   esi=r9d samples -> [+0x68]; ebx=r8d h, edi=edx w; alloc 0x70; init
   1ade30(obj,w,h,&namecopy); vt 0x140b5d438; ring zeros [+0x48..+0x60];
   register mgr+0xc0. Sibling of 1b2630 (0x58 single) / 1b27c0 (mipmapped). */

/* mm_resource_program_get_or_create @0x1401b2db0 (217B pdata-exact):
   key {type ebx=[rbp-0x20], str16 tempB=[rbp-0x18]}; forward
   1b16c0(mgr+0x1e0, &key) @0x1401b2e50; frees tempA/tempB/caller name.
   No cache probe here (get-or-create lives in 1b16c0). 88 init-shape sites. */

/* blend_factor_from_mode @0x1401be9e0 GAP LEAF (no .pdata; next 0x1401bea60):
   cmp edx,9 / JT @0x1401bea34 10x int32 RVA-from-IMAGE_BASE;
   0->0, 1->1, 2->0x300, 3->0x306, 4->0x301, 5->0x307, 6->0x302,
   7->0x304, 8->0x303, 9->0x305 (GL enum consts); >9->0. Pure O(1) leaf.
   SYMBOLS-H:280 idx7/8 pair was swapped -- corrected s308. */

/* move_owned_ptr_fields_to_list @0x1406bccd0 (1715B pdata-exact):
   rcx=src (rdi), rdx=deferred owner (rbx). Leg1: 11 singleton wraps
   (alloc 0x10, vt 0x140b83b98 wins, push 8f4750, zero pair). Leg2:
   46 direct 2104f0(owner, &field) + loops x155/x105/x67. Produce-only;
   zero destroy execution. Callers: menu 0x14083e390 / game 0x14084caaa. */

/* ===== s309 block: six stale DIV rows re-verified on fresh bodies =====
   Evidence: scratch/objdump_{1ba990,1be220,68a590,691080,6de000,6e24b0}_s309.txt +
   scratch/scan_h309.txt + scan_h309_run.txt (fresh this session; SHA
   d854d698...86e0, 26,482 ranges; controls funnel E8x3 / vec3norm E8x192 /
   resize8 E8x3060+E9x5 reproduce s291-s308). */

/* text_rebuild_into_existing_geometry @0x1401ba990 (409B pdata-exact):
   rdi=r8 caller geom; str16 copy (len=[rdx+8]) -> scan 1ba080 -> lines
   1ba420 -> inline caller-geom resize (count*0x18/[rdi+8], count*12/
   [rdi+0x18]) -> quads 1bab30. Zero factory/pool leg. */

/* draw_submit_3pt_with_colour @0x1401be220 (605B pdata-exact):
   ONE 2-vertex GL_LINES segment: records from r9-r8 doubles + colour
   dword/stack bytes/255; UseProgram [obj+0xe40] + enable loop
   [obj+0x1258+16*i]/[obj+0x12d0] + 2x Matrix4fv + Uniform4f +
   BindBuffer/VAP + DrawArrays(1,0,2) + disable loop + UseProgram(0).
   Not a quad. 238 call sites, debug/editor clusters. */

/* light_spot_volume_draw_setup @0x14068a590 (525B pdata-exact):
   SETUP ONLY (no draws): UseProgram+enable loop [prog+0x468]/[0x4e0] +
   Matrix4fv x2 + Uniform1i x4 + ActiveTexture(0/3)+BindTexture x2 +
   Uniform3f x3 + Uniform1f/Uniform1i + accumulator RMW [0x140cfe3c4]
   += 1/60f. Sole caller @0x1406dd018 (AMD-gated). */

/* render_pass_bind_named_textures_and_draw @0x140691080 (520B):
   6 texture-unit binds (units 1/2/4 via divl table walks on
   [rbp+0x50] cap) + Uniform3f + holder-sourced binds ([[geo+8]+0x2c]/
   [[geo+0x10]+0x2c]) + 2x VAP stride 0x14 + 1x DrawElements. Tail-jmp
   unbind. 2 pass sites, both descriptor slot +0x1ea0. */

/* render_submit_draw_with_program_state @0x1406de000 (2782B, 627 ins):
   6 blocks (rings 318/330/348/378x2/390): disable-loop + UseProgram(0)
   + UseProgram(next) + enable-loop + Matrix4fv per boundary, live
   plane re-test 0x140186ab0 x5 per entry. B4/B5 instruction-identical
   walks of ring378 (div [rbx+0x380] @de5ea/@de77a) -- duplicate stands.
   12 UseProgram sites fresh. E8 x3 sole dispatcher. */

/* tile_editor_render_pass_inline @0x1406e24b0 (7535B, 1467 ins):
   14 inlined UseProgram sites fresh-grepped (6e2da3..6e41af);
   0 calls to funnel 6de000 / unbind 678e60 / submit 6d4de0 in body.
   First block = 4-iteration prove-once teardown/rebuild loop.
   Sole caller c_world_editor_render_pass @0x14088a602. */

/* ---- s310 block: fresh-body re-verifications (68c3d0/68c890/6901b0/1bea60/6d0c20/6d3860) ---- */
/* mesh_draw_additive_hud_two_texture_params @0x14068c3d0: desc rcx->rbx
   [[desc+0x30]+8] matrix loc, [[desc+0x48]+8]/[[desc+0x50]+8] float locs,
   [[desc+0x58]+8] colour loc; tex0 r8->rsi [tex+0x48] unit0 handle,
   tex1 r9->rdi unit1 handle; geo rdx->rbp: [geo+8]+0x2c ARRAY holder,
   [geo+0x10]+0x2c ELEMENT holder, [[geo+0x10]+0x38] index count.
   Vertex stride 0x18, 3 attribs. Builder "graphics/shaders/additive_hud" @0x140afccb0 @0x14068c620. */
/* mesh_draw_additive_lava_two_texture_params @0x14068c890: desc rcx->rdi
   [[desc+0x38]+8] float loc, [[desc+0x40]+8] colour loc; tex r8->rbx
   [tex+0x48]; geo rdx->rsi same holder shape; stride 0x14, 2 attribs.
   Builder "graphics/shaders/additive_lava" @0x140afcd00 @0x14068ca46. */
/* render_pass_setup_alternating_jitter @0x1406901b0: desc rcx->rsi
   [[desc+8]+0x50] program, [[desc+8]+0x468] attrib array / +0x4e0 count loop head,
   [[desc+0x20/28/30/38/48]+8] uniform locs, [desc+0x50] jitter float;
   globals toggle byte [0x140cc56a8], counter [0x140cfe3a0], 32767.0f [0x140bb4d94]. */
/* app_teardown_member_legs @0x1401bea60: app rcx->rdi; legs on
   app+0x908 (string-fields), app+0x2c8 (device mgr), [app+0x1a0]+0x28 lock,
   app+0x1a0+0x18 ring, app+0xa8 task, [app+8]+0x50 condvar, app+8 mutex. No vtable/self-free. */
/* render_entry_child_batch_dispatch2 @0x1406d0c20: owner rcx {array@[rcx+0x68], count@[rcx+0x70]},
   elem stride 0x48, type word [elem+0x40]; pushes to 672700/672990/672c50/6734e0. */
/* sim_camera_cull_prepass @0x1406d3860: ctx r8->rbx {+0x8a0 scale gate byte, +0x8a4 alt scale,
   +0x8d8/+0x8dc counters, +0x930.. union AABB}; cam src r9->rdi {[cam+8] 0x80 matrix copy,
   [cam+0x278] dist, [cam+0x24c] quarter-scale}; app rdx {[app+0x900] scale0}.
   28 ring walks (see s295 table); ret @0x1406d4b06. */
/* ---- s311 block: fresh-body re-verifications (6dd2de/6d4de0/6d16c0/6a63d0/1bb320/1be9e0) ---- */
/* render_submit_pass @0x1406d4de0: canonical dispatcher head; pdata chain
   6d4de0-6d695c | 6d695c-6dd2de | 6dd2de-6ddaa6 | 6ddaa6-6ddb97 (36255B union).
   Interior label @0x1406dd2de = signed-frame-index chunk (branch [state+0x2e60],
   dirty-flag [state+0x2bf0] clear in chain tail). Do NOT symbolize fragments. */
/* render_state_init_and_mark_dirty @0x1406d16c0: state r13=rcx; pack subobjs
   +0x2628 (app w/h [app+0x8f0]/[app+0x8f4]) + +0x2718 (0x480x0x280);
   dirty-tail flags [state+0x2bf0]=sil, [state+0x2bf4]=edi, [state+0x2bf8]=time64. */
/* ui_element_base_ctor @0x1406a63d0: elem rcx; vt chain mm_ui_element
   (0x140b93570) -> mm_ui_element_composite (0x140babb70) -> mm_ui (0x140b8afc8);
   T8 ring @+0x30; sub-vts @+0x50/+0xa0/+0xd8; camera @+0x200 (0x140194310);
   top floats @+0x278..284 = -1/1/-1/1. Ret @0x1406a6598. */
/* ui_draw_batch_begin_a @0x1401bb320: desc rcx->rsi, ctx rdx->rbp;
   program [[desc+8]+0x50] UseProgram, attrib array [prog+0x468] count [prog+0x4e0]
   enable loop, tail_jmp UniformMatrix4fv loc [[desc+0x20]+8] ptr [ctx+0x108]. */
/* blend_factor_from_mode @0x1401be9e0: gap-leaf JT dispatcher edx 0..9 -> GL const
   {0,1,0x300,0x306,0x301,0x307,0x302,0x304,0x303,0x305}; JT @0x1401bea34. */
/* ---- s312 block: fresh-body re-verifications (1bd750/1b2d10/1ba790/6755a0/6e8bc0/6af760) ---- */
/* graphics_context_init @0x1401bd750: app rcx->rdi,w edx->r15d,h r8d->esi,flags r9d->r14d;
   audio-leg [app+0x2c8], default VAO [app+0xda8], embedded program [app+0xdf0],
   uniform slots +0x5b0/+0x5b8/+0x5c0/+0x5c8. Ret @0x1401bdc68, al=1 on every fail leg. */
/* mm_resource_geometry_factory_get_or_create @0x1401b2d10: pool rcx->rbx; geometry obj
   0x68 (vt chain 0x140b5b2c8 -> 0x140b16ac0, refcount [obj+8]=inc); pool ring @pool+0x180
   insert via 0x1401ad130. Unconditional alloc -- no cache lookup in body. */
/* text_rebuild_geometry_from_str16 @0x1401ba790: text rcx->r14 {+0x28 geometry slot},
   pool rdx->rdi (ring @pool+0x180), str16 r8->rbx; scan 1ba080, measure 1ba420,
   bufinit 8d0120, quads 1bab30, erase 8d7ef0, factory 1b2d10, insert x2 8bce20. */
/* render_quad85_push_element @0x1406755a0: ctx rcx {ring @ctx+0x450 {array@+0,cap@+8,
   head@+0xc,count@+0x10}, elem stride 0x80}; grow 8e58d0 max(2cap,0x20), div cap @5fb,
   identity packs +0x8..., pos6 @entry+0x48..0x70, byte @+0x7d, float @+0x78. */
/* render_subcontext_init @0x1406e8bc0: ctx rcx->rbx 0x988B; zero band ..+0x5e0, sub-init
   6e9350 @+0x5e8, defaults +0x73c=1.0f/+0x758/+0x770/+0x78c=0xf0/+0x7b4=-1/+0x81c,
   nested rings 176860 @+0x7d4/+0x7f8, band +0x874..+0x8e4, ret rax=ctx @933b. */
/* map_input_mode_branch_apply @0x1406af760: map rcx->rbx {+0x18 mode, +0x20/28/30 vec3,
   +0x60/61 gate bytes, +0x88 show ring, +0xb0 flag, +0xb8/c0/c8 vec3 dest, +0xfe0 pending
   ring}; singleton 296940 x2, mode_set 69d850 x2, divs @826/@8a8/@943. */

/* ---- s313 block: fresh-body re-verifications (6e19e0/832c80/483d20/6e66e0/92b1f0/6038a0) ---- */
/* tile_build_context_frustum_gated @0x1406e19e0 (2757B, 615 ins):
   ctx copy-in 128B @[rbp+0x250]->[r13+0x5e8]; per-elem gates byte[elem+0x228],
   dword[elem+0x1ec], singleton 296940 flag [rax+0x104]; vcall [rax+0x130];
   builds 675a50(rcx=lea[elem+0x218]), 675f00, 6e8220; 9 divs (rings
   [r14+0x78]/[r14+0xa8]/[r14+0x18]/[r10+8]). Sole caller 88a4f0 (tile editor). */
/* c_game_state_character_editor::slot7_render_overlay_frag @0x140832c80 (609B):
   viewport [app+0x8f0]/[app+0x8f4], colour 0xff646464, Enable 0xb71,
   DepthMask 1; slot0 vcall @[owner+0x20]; stack 988B subctx 6e8bc0 @[rbp+0xd0],
   flags [rbp+0x7d8], matrix copy [owner+0x28] 0x80 -> [rbp-0x50];
   spawn 6be1b0 + dispatcher 6d4de0 (stack [frame+0x2628]); tail 1e4360 @[owner+0x2f0];
   teardown 6e9430. Vtable-only (qword @0x140b1ebd8), E8 x0. */
/* editor_polygon_pass_immediate_body @0x140483d20 (12424B, 2735 ins):
   colours [rsp+0x44..0x50]; head Enable 0x8037/PolygonOffset/Disable 0xb71/
   DepthMask 0; ring count [rcx+0x944]; helpers 2f2970 x48, 483b20 x39;
   submits 1bec10 x5 + 1be220 x6; mid legacy block MatrixMode/LoadMatrixf/
   LineWidth/Begin/Color4f/Vertex3d/End IATs @484755-7eb. 33 divs
   ([r14+0x740]/[r14+0x638]/r14d-class). Sole caller 7e57d0. */
/* tile_render_then_triple_readback_capture @0x1406e66e0 (6962B, 1632 ins):
   3 cycles of Viewport 1024x1024 + program [[ctx+0x718]+0x50]/[[ctx+0x748]+0x50-class]
   + attrib loop [prog+0x4e0]/[prog+0x468] + ring walk stride 0xe8 div [rbp+0x460]
   + geo BindBuffer [geo+0x60]/[geo+0x64] + single VAP stride 0x1c + DrawElements
   + GetTexImage (0xde1,0,0x1908,0x1401) into [img+8]; name probes moon/arid/
   test_tile/arid_island_28_6/ice_shelf/arctic/island_*_*/volcano; palette legs
   6e4220/6e4510/6e4a90/6e6330. 27 divs. Sole caller 891180. */
/* mesh_draw_geo_single_attrib_fallback @0x14092b1f0 (207B tail-jmp):
   desc {matrix loc [[desc+0x20]+8], attrib loc [[desc+0x10]+8]};
   geo {bufA [geo+0x60], bufE [geo+0x64], count-fallback [geo+0x5c]};
   UniformMatrix4fv(stackarg5) + 2 binds + 1 VAP (idx3,0x1406,stride0x1c)
   + DrawElements(4,count,0x1403,2*id) + unbinds (tail-jmp last). */
/* build_template_thumbnail_desc_blend @0x1406038a0 (1740B):
   src ring {arr@+0,cap@+8,head@+0xc,count@+0x10} stride 0x10, div cap @38fd;
   'Environment Mod' match @ba3d48; desc r12 512x512 (factory 1b2530 +
   1ad4a0(type2,0x200), w@[r12+0x60],h@[r12+0x64], handle@[r12+0x28]);
   pxbuf align16 @9b6adc, const 0xff20160f fill via 1932c0; readback
   GetTexImage into pxbuf; CPU blend 512x512 via 193150 getpx / 1932c0 setpx,
   alpha gate byte[+0x82], /255.0f [0x140bb4c74]. */

/* ---- s314 block: fresh-body re-verifications (179da0/17a260/1e7ec0/1751b0/176060/1784d0) ---- */
/* mat4_double_to_float16 @0x140179da0 (370B): out rcx (float16 @+0x00..0x3c,
   rax=out), in rdx (double16 @+0x00..0x78); 16x movsd->cvtpd2ps->movss pack,
   xmm6-15 spill. Pure leaf, zero calls. */
/* matrix4_mul_compose @0x14017a260 (379B): out rcx (double16, I pre-init,
   rax=out), a rdx (read +0x20 rows onward = transposed source), b r8;
   4-row loop 16 mulsd+12 addsd/row. Pure leaf, zero calls/divs. */
/* matrix_compose_from_elem_mats @0x1401e7ec0 (401B): dst rcx->rbx,
   srcB rdx->rsi, scale xmm2->xmm6, out r9->rdi; stage callees
   1779c0/178570 x2/8f2b90/17b0c0/17ae10/95c3a0; const rows
   [0x140bb5d90]=(0,0,0,1), [0x140bb54d0/5520/5830]=(1,0,0,0)/(0,1,0,0)/(0,0,1,0);
   translation lerp @+0x30/+0x34/+0x38. Zero lua/GL/strings. */
/* float_vec2_copy @0x1401751b0 (gap leaf, 14B): out rcx, src rdx (2 floats),
   rax=out. Ret @0x1401751bd; sibling len leaf @0x1401751c0 distinct. */
/* double_vec3_distance @0x140176060 (gap leaf): a rcx, b rdx (3 doubles ea);
   subsd/mulsd/addsd -> sqrtpd inline (sum>=0) else tail-jmp 1409db318.
   Squared-distance sibling @0x1401760b0 distinct (no sqrt). */
/* float_mat3x4_transform_point @0x1401784d0 (152B): out rcx (3 floats,
   rax=out), mat rdx sparse-3x4 (rows @+0/+0x10/+0x20, trans @+0x30/+0x34/+0x38;
   +0x0c/+0x1c/+0x2c never read), point r8 (3 floats). */

/* ---- s315 block: fresh-body re-verifications (174fb0/17b2d0/17b300/17ca90/183350/183bc0) ---- */
/* ticket_gate_advance_and_release @0x140174fb0 (70B, pdata self): gate rcx->rbx;
   lock 14095e8d0, trap 14095ef7c on failure, inc dword [gate+0x98] (advance),
   lea [gate+0x50] -> signal 14095ebc4, tail-jmp unlock 14095e8f4. Sole caller @0x14086015b. */
/* flag_bit_assign @0x14017b2d0 (gap leaf, 41B): flags rcx (int32*), bit edx,
   value r8b; set leg bts+store ret @2e2; clear leg mask test, no-store ret @2f8
   when already clear else btr+store. *flags = value ? (*flags|bit) : (*flags&~bit). */
/* qword_flag_bit_test @0x14017b300 (gap leaf, 20B): qflags rcx (uint64*), bit edx;
   rax=1ull<<(bit&63); return ([qflags]&rax)!=0 via seta. 64-bit twin of 17b2b0. */
/* mm_thread_object_join_thread @0x14017ca90 (97B, pdata self): HANDLE join;
   [obj+8]==0 -> trap(1), self -> trap(5), 16B handle copy -> wait 140963f70,
   fail -> trap(2); zero [obj..0x10] + byte [obj+0x10]=0 on success. */
/* audio_file_exists_lock_check @0x140183350 (680B, pdata self): lock rcx->rbx,
   mode dl->r15, name r8->rdi; ticket claim/wait/unlock; JT @0x1401835e0
   {[0,1,5]=@33ee,[2,3]=@349b,[4]=clear @3529,>5=clear}; resolve 140182dd0 +
   fopen "rb" @0x140ae21a8 probe (0=exists/1=missing), NEVER reads bytes;
   input string destroyed on every exit. */
/* fs_read_file_via_lock_cache_copyout @0x140183bc0 (293B, pdata self):
   wrapper: temp str16 path copy -> 140183600(rcx verbatim, dl type, &temp,
   &tempout); success copyout with NUL terminator into out r9, failure frees
   tempout; src destroyed both paths. rcx passed verbatim (no +8 adjust). */

/* s316 (2026-12-10): mm_resource_target* slot bodies re-verified fresh (scratch/objdump_*_s316.txt, scan_h316.txt).
   Vt slots fresh COL/TD decodes: mm_resource_target vt 0x140b0b6e8: slot0 0x1401ae7b0, slot8 0x1401ae530 (gen+bind+2 helper attaches 0x1401ae120 + JT size buckets @0x1401ae658), slot10 0x1401ae680 (FBO+tex deletes), slot18 stub 0x14008fce0, slot20 0x1401ae700 (shared w/ multisample).
   mm_resource_target_multiple vt 0x140b5d438: slot0 0x1401af010 (free [this+0x48] ring, size 0x70), slot8 0x1401aec00 (gen+ring helper 0x1401ae810 + glDrawBuffers [0x140ce6d80] + JT @0x1401aedac), slot10 0x1401aedd0, slot20 0x1401aeef0 (mask r8b<<14 + r9b-gated 0x100 + [this+0x68]==3-gated 0x400 + stack-arg5 cmove; frag2 @0x1401aefa0 sibling variant mask 0x400).
   mm_resource_target_multisample vt 0x140b0dd98: slot0 0x1401af390 (size 0x60), slot8 0x1401af2a0 (helper 0x1401af090 rb attaches, no counter calls), slot10 0x1401af340 (FBO+RB deletes [0x140ce9650]), slot20 = 0x1401ae700 SAME as single.
   mm_resource_target_mipmapped vt 0x140b079a0: slot0 0x1401ae7b0 (shared), slot8 0x1401af6a0, slot10 0x1401af7d0, slot20 0x1401af800 (mask esi=r8b<<14, no r9b/depth legs -- mipmapped-only variant).
   Layout pins fresh: +0x28 FBO id, +0x2c w, +0x30 h, +0x38 subobj ptr, +0x40/+0x48/+0x50 attachment slots, +0x4c/+0x54 format enums, +0x58 multisample count/+0x68 depth format; counters +0xc byte-size, +0x24 global. IAT fresh resolves: [0x140a97618]=OPENGL32!glDrawBuffer, [0x140a97698]=glReadBuffer, [0x140a976a0]=glDeleteTextures. */

/* s317 block — nine formal-pending fresh-body re-verifications (CONFLICTS 15:51 snapshot).
   Shapes pinned fresh this session from scratch/objdump_*_s317.txt + scratch/scan_h317.txt.
   No new struct minted: each block records the verified field layout behind the adjudicated names. */

/* ---- 0x14078c7a0 dispatcher state (s113/s317 pins) ---- */
/* holder (rcx -> r13): [holder+0x4bd] gate byte; [holder+0xbce] toggle mirror byte;
   [holder+0xc5c]/[holder+0xc64] tail-gate bytes; [holder+0x520] subobj ptr.
   state (r15 = [[holder+0xbb9f8]+0x90]): [state+0x28c] mode dword (2/7 skip, 1 tail-arm);
     [state+0x2100] null-gate qword; [state+0x2408] toggle byte (inverted each allowed tail pass).
   player (r14+0x1f0 deref): [player+0xa2] admin byte; [player+0xa3] auth byte (either -> al/cl=1).
   singleton (0x140296940 result): [+0x3a] gate byte; [+0x48]/[+0x49] tail-gate bytes.
   Dispatcher is 16547B; toggle leg is ONE tail arm (0x140790795-0x1407907b1), not the whole body. */

/* ---- 0x14025bda0 text-element colour slots (s317 pins) ---- */
/* elem (rcx -> rsi): [+0x88] copied text buffer; [+0x90] copy length dword; [+0x98] inner text child.
   inner (child): [+0x68..0x6b] ARGB bytes (bl at +0x68, al at +0x69, dl at +0x6a, r8b at +0x6b — low-to-high).
   Copy source (r8 -> rdi): [+0] buffer ptr; [+8] length; [+0xc] capacity (reserve arg). */

/* ---- 0x140248890 container attach slots (s317 pins) ---- */
/* container (rcx -> rsi): [+0x30] child ring header base (lea rcx+0x30 -> ring-push 0x1408f4750);
     [+0x68] last-attached child ptr (NOT a string field — A correction concurred).
   child (r8 -> rbx): [+0x20] parent backptr (qword store of container);
     vt+0x08 init slot (child, ctx); vt+0xe8 parent-slot (child, container). */

/* ---- 0x1406e9350 0x120 defaults block (s317 gap-leaf pins) ---- */
/* block (rcx): doubles +0x00=+0x28=+0x50=+0x78=+0x80=+0xa8=+0xd0=+0xf8 = 1.0 (0x3ff0000000000000);
     all other qwords +0x08..+0x118 = 0; [+0x118] dword 0; [+0x11c] float 1.0f (0x3f800000);
     returns rcx. Two field homes: subctx+0x5e8 (owner 0x1406e8bc0 @0x1406e9097)
     and sim-holder+0xac0 (owner 0x1407418a0 @0x140741c1e) — same block type, distinct homes. */

/* ---- 0x14066cbb0 profiler vt (s317 COL/TD fresh) ---- */
/* vt 0x140afdd50 slots: [+0x00] 0x14066d4d0 (dtor); [+0x08] 0x14066cbb0 THIS slot1_build_bars;
     [+0x10] 0x1401df7a0; [+0x18] 0x14066d120 (slot3 text rebuild); [+0x20] 0x1401df950; [+0x28] 0x1401dfb20.
   COL [vt-8] = 0x140be7698 (COL32 sig1/off0/cdOff0); TD .?AUc_ui_debug_graphics_profiler@@.
   this (rcx -> rsi): [+0x30] own ring hdr A; [+0x50] resolver-ring hdr ptr (arr/cap@+8/head@+0xc/count@+0x10);
     [+0x58] own ring hdr B. Entry (0x20 resolver elems): kind@+0, str16@+8, payload@+0x18 (never read here). */
/* s318 block — two NO-H address gaps filled with first-adjudication lines (CONFLICTS 15:51 snapshot).
   Shapes pinned fresh this session from scratch/objdump_{1bbc00,1bbf60}_s318.txt + scratch/scan_h318.txt.
   No new struct minted: each block records the verified field layout behind the adjudicated names. */

/* ---- 0x1401bbc00 app-tick guarded-clear fields (s318 pins) ----
   outer-app (rcx -> rbx), seven guarded buffer clears (ptr , len-dword, tail-zero qword):
     [+0xc68,+0xc70,+0xc74], [+0xc80,+0xc88,+0xc8c], [+0xc98,+0xca0,+0xca4],
     [+0xd10,+0xd18,+0xd1c], [+0xcf8,+0xd00,+0xd04], [+0xcc8,+0xcd0,+0xcd4],
     [+0xce0,+0xce8,+0xcec]; plus unconditional [+0xd94]=0 (qword) + [+0xd9c]=0 (dword).
   Gated leg shape: len!=0 -> free(ptr) 0x1409b6ac0, ptr=0, len=0; tail-zero always stores 0.
   Callers: frame loop 0x1408e08d0 modes1/0 (@0x1408e0d92/@0x1408e0e9a) + owner 0x1407ac920 (@0x1407ac947). */

/* ---- 0x1401bbf60 audio-mgr teardown field homes (s318 pins; cf. ctor bbd0 s278) ----
   mgr (rcx -> rdi): lock @+0x580 (destroy 0x14095e88c), cond/lock @+0x5d0 (destroy 0x14095ebdc);
     poolC-teardown home mgr+0x420 (0x1401bc190); poolB ring home mgr+0x3d8+0x30 (0x1408d8fc0);
     poolB slot-array mgr+0x3e0 (0x14095c928, dtor 0x1401bc360, stride 0x28, count 1);
     poolA slot-array mgr+0x18 (0x14095c928, dtor 0x1401bc330, stride 0x28, count 0x18=24).
   Sole code caller 0x1401bea60 @0x1401bea82 (rcx=app+0x2c8); E9 thunks @0x1409e6f18/@0x1409e7104 (owner None). */

/* s319: R9 holder-elem creation -- holder ring formation excluded in all spelled forms.
   Evidence: scratch/scan_h319{,b,c,d,e,f,g,h,i,j,k}.py+run.txt (fresh this session;
   SHA d854d698...86e0, 26482 ranges; controls funnel E8x3 / vec3norm E8x192 /
   resize8 E8x3060+E9x5 reproduce s291-s318) + scratch/objdump_{holderctor,subringctor,
   74dd3bwin,5e6e_win}_s319.txt. */
/* e2e0 ctx ring (74c470, rsi=ctx): hdr at ctx+0xe80 {buckets@+0xe80,cap@+0xe88,head@+0xe8c,count@+0xe90};
   append block @0x14074dd0f: lea rbx,[rsi+0xe80] + grow-if-full resize8 0x1408e2260 @0x14074dd3b
   (max(2cap,0x20), r13d=0x20 @0x14074dd02) + ring store [arr+slot*8]=rdi @0x14074dd5b where
   rdi = pop-front of ctx ring r15 via 8d2320 @0x14074dd19 (drain loop [r15+0x10]!=0);
   the ONLY resize8 site with holder-field proximity binary-wide (1/3060) -- CONTEXT ring, not holder ring. */
/* holder ring (6a4080/6a5ae0 consumers): {buckets@+0x5f68,cap@+0x5f70,head@+0x5f74,count@+0x5f78}
   on the HOLDER object (rbx holder). Raw .text disp32 census (fresh s319): 0x5f68 = 2 hits
   (consumer loads @0x1406a5022/@0x1406a5b99, ZERO stores); 0x5f70 = 3 (2 consumer divs +
   @0x140008b89 [rsp+0x5f70] stack FP); 0x5f74 = 2 (consumer loads); 0x5f78 = 4 (3 consumer +
   @0x1401a0b04 cmovb-shaped FP inside 1a0ae0 append body). 0x5f28 = 14 (10 lea formations:
   5e6940 inline zero-band, 5ebd20, 6a2380, 6a4080 x2, 6a5b28 x2, 74c470, 790850 add-form,
   89b730; + 2 rdata float-coincidence bytes); 0x5f30 = 6 (4 lea + 2 mega-range stack FPs).
   Per-elem sub-ring {buckets@elem+0x68,cap@elem+0x70,head@elem+0x74,count@elem+0x78}:
   reads-only in R9-R12; ZERO tuple stores on 5f68-derived bases whole-binary. */
/* c_scene +0x5f28 member block (ctor 0x1405e6940 @0x1405e6e23): inline zero-band at
   lea rcx,[rsi+0x5f28]: dword[rcx]=0 + movups xmm0 x2 (+0x8/+0x18) + qword/dword zero run
   +0x28..+0x68 + four inline 0x18-ring headers rel +0x70/+0x88/+0xa0/+0xb8 (each
   {qword=0,qword=0,dword=0}). Member at scene+0x5ff8 (= +0x5f28+0xd0) via 0x1405e7640:
   463B straight-line defaults block (zero band + sentinel +0x68=-1/+0x78=0xffffffff +
   12x 1.0-double-bits stores + byte +0x200=1), sole caller scene ctor @0x1405e6ec0. */
/* holder ctor 7418a0 zero band ends +0xca4 (max store disp fresh); sub-ring ctor 794810
   sole site holder+0x28 @0x1407418cf. NEITHER forms the +0x5f68 holder ring. */

/* s320 block — five render-lane entry adjudications (CONFLICTS 15:51 snapshot).
   Shapes pinned fresh this session from scratch/objdump_*_s320.txt + scratch/scan_h320.txt.
   No new struct minted: each block records the verified field layout behind the adjudicated names. */

/* ---- 0x140794b90 ee0 render context (s320 pins) ----
   ctx (rcx -> rbx, 0xee0 bytes, fresh alloc at both callers):
     +0x000..+0x987 embedded 0x988 subcontext (via 0x1406e8bc0);
     +0x988..+0xeb8 tail block (via 0x14074efd0, lea rcx,[rbx+0x988] @0x140794ba3);
     +0xe60 qword 0; +0xe68 ring hdr {arr@+0xe68,cap@+0xe70,head+cnt dword@+0xe78};
     +0xe80 ctx ptr-ring {arr@+0xe80,cap@+0xe88,head@+0xe8c,count@+0xe90,
       pad@+0xe98}; +0xeb0 word 0 @0x140794bf5; +0xeb2 byte 0 @0x140794bfc;
     +0xeb8 qword 0 @0x140794c02; +0xec0 qword 0x3f800000 @0x140794c09;
     +0xec8 dword 0; +0xed0/+0xed8 qwords 0. Returns ctx (rax=rbx). */

/* ---- 0x1405e7810 wide world-ctx subobject (s320 pins) ----
   obj (rcx -> rdx, span ~0x398): zero band +0x00..+0x138 (0x18 groups);
     twin block A at +0x140 (add rcx,0x140 @0x1405e7906): +0x78 ring hdr zero,
       byte [+0x90]=1 @0x1405e794e, zero pair [+0x98] @0x1405e797b,
       dword [+0xa0]=0, dword [+0xa4]=0x44800000 (1024.0f), dword [+0xa8]=0x40800000 (4.0f);
     zero [+0x1f0..+0x200] @0x1405e79a0; twin block B at +0x208 (lea @0x1405e79b5,
       identical shape incl [+0xa4]/[+0xa8] floats); tail zero run
       +0x2b8..+0x390 (0x18 groups) @0x1405e7a4b. Homes: scene ctor @0x1405e7240,
       tile-editor ctor @0x140897bcb, menu-wrapper ctor @0x1408995bf. */

/* ---- 0x1401a2850 scene subobject ring ladder (s320 pins) ----
   obj (rcx): qwords +0x00..+0x28 = 0 (edx=0 by construction @0x1401a2862, arg never read);
     ring hdrs {arr@+0,cap@+8,head+cnt dword@+0x10} at rel
     +0x30,+0x48,+0x60,+0x78,+0x90,+0xa8,+0xc0,+0xd8,+0xf0,+0x108,+0x120,
     +0x138,+0x150,+0x168,+0x180,+0x198,+0x1b0,+0x1c8 (0x18-stride ladder);
     tail qword +0x1e0=0, word +0x1e8=0. Scene home: world+0x64d0 (sole scene-leg
     site @0x1405e712b); the +0x90/+0xa8 rel rings land world+0x6560/+0x6578. */

/* ---- 0x1408e13a0 T32 ring resize (s320 pins) ----
   ring (rcx -> rdi): {buf@+0,cap@+8,head@+0xc,count@+0x10}; elem stride 32
   (shl 5 at alloc/copy sites @0x1408e13c9/@0x1408e1402/@0x1408e1437/@0x1408e144a).
   Equal-cap early-out @0x1408e13ac; zero-cap clear leg @0x1408e1483 (free, buf=0, cap=0);
   grow/shrink copy preserves modulo order (head-segment + wrapped-tail memcpy legs,
   head reset dword [rdi+0xc]=0 @0x1408e1456 before free). */

/* ---- 0x1407b1fc0 sim render slot7 state (s320 pins) ----
   vt 0x140b1b778 (TD .?AUc_game_state_simulation@@): slot7 @0x140b1b7b0 = THIS.
   self (rcx -> rdi): [+0x5c0] ctx ptr (test @0x1407b203e; null -> Sleep leg);
     ctx byte [+0xeb1] tapped BEFORE sim-core call @0x1407b205b (nonzero -> Sleep(10) tail).
   ctx (rdx -> rsi, rbx=rdx+0x1a0): timed-stamp ring hdr at ctx+0x1a0
     {slot count dword @ctx+0x298 ([rbx+0xf8])}; stamp entries via [rbx+rax*8+0x78].
   Callees: 0x1401ac940(ch4 stamp) @0x1407b1fec, 0x1407b1e50(ring pop) @0x1407b1ff4,
     0x140174d60(timestamp) @0x1407b1ff9, sim-core 0x1407b01a0 @0x1407b2070 (rdx=rsi forwarded).

/* s323: R9 holder-elem bulk-formation closure (s319 residual, final narrowing).
   Bulk helpers binary-wide (E8 census, scan_h323): memset 0x1409a0e90 x266,
   memcpy 0x1409a1120 x14495, rep stosb/stosd x11/x31, rep movsb x15350.
   Lane (7 pdata ranges touching disp 0x5f68/0x5f28/0x5f30):
   {0x1405e6940, 0x1405ebd20, 0x1406a2380, 0x1406a4080, 0x1406a5b28,
    0x14074c470, 0x14089b730}: memset x0, rep stos/movs x0; memcpy x50
   (6a4080 x42 packet field copies / 6a2380 x5 / 74c470 x2 @0x14074d532/54b
   matrix copies r8=0x80 / 5e6940 x1) -- none writes an elem header.
   Lane direct callees calling memset (whole-binary one-level): exactly
   {0x140313370 (memset @0x1403133ec, rcx=[rbx+rcx*8], r8=0x40000, ring-swap
   leg -- rcx is a [rbx]-buffer slot, rbx != holder), 0x140576ed0 (below),
   0x140593030 (memset @0x1405936fb, rcx=[rsp+0x38]+idx*0x2c*[r13+0x50]<<3 --
   r13 never written in body, stack-derived base)}.
   grid_cell_find_or_append ring (distinct from holder ring):
     hdr {buckets@+0x00, cap@+0x08, head@+0x0c, count@+0x10}; elem stride 0x180
     (slot*3<<7); append: memset(elem+8,0,0x144) + [elem]=key(rcx=rsi base),
     [elem+8]=0x64, [elem+0x150]=0x43fa0000, [elem+0x154]=0x43480000,
     zeros @+0x34/+0x14c/+0x158/+0x160/+0x168/+0x170/+0x178.
     rcx sites: [r8+0x40]/[r8+0x64b8]+idx*0x270+0x190 (idx=(head+count)%cap
     via [r8+0x48]/[r8+0x64c0] divs), lea[arg+0x190] -- NEVER holder+0x5f68.
   Holder ring (s319 stands): hdr {buckets@holder+0x5f68, cap@+0x5f70,
     head@+0x5f74, count@+0x5f78}; elem sub-hdr {+0x68,+0x70,+0x74,+0x78}:
     precise elem-store census = 0 (lane-wide, dest-reg tracked,
     buckets-only tracking identical), elem loads = 13 (firing control).
   Alloc-return tuple census (fresh s323): allocs 0x1409b6adc/0x14095ca68
     E8x6220; owners with >=3-of-{0x68,0x70,0x74,0x78} tuple stores on
     alloc-return-derived regs = 67, ALL lane=False (top 0x140251a40,
     0x14030ff70, 0x140619040, 0x14062d8d0, 0x140643b30, 0x14066a050,
     0x1406fbd80, 0x140704db0 + 59 more off-lane) -- none is a holder factory.
   Residual: bulk/memset through a computed base with NO disp32 and no
   5f68-derived register (fully register-computed address) is not excluded
   by any disp-based census; no such pattern observed in any lane fn
   windowed (s323 finding 1). Stated, not hidden. */
/* s324: mm_thread_object / mm_thread_task family + flag-bit leaves (fresh bodies
   scratch/objdump_{17b2d0,17b300,17ca90,17cc60,17ccc0,17cd90,17ce20,17d0a0,
   17d1c0,17d580}_s324.txt; census scratch/scan_h324.txt; SHA d854d698...86e0,
   26482 pdata ranges; controls funnel 6de000 E8x3 / vec3norm 175690 E8x192 /
   resize8 8e2260 E8x3060+E9x5 (reproduce s291-s323)).
   Flag-bit leaves live in the pdata GAP before 0x14017b330 (prev range
   0x14017b1f0-0x14017b289 -- fresh PDATA line prints prev=(5370262000,
   5370262153) = 0x14017b1f0-0x14017b289 (0x14017b289 = 5370262153)):
     flag_bit_assign @0x14017b2d0: 41B/15 insns, rets @0x14017b2e2/@0x14017b2f8.
       set leg: bts r9d,edx + [rcx]=r9d (always stores).
       clear leg: shl-mask test, jbe skip (NO store when bit clear), else
       btr + [r10]=r9d store via r10 (ecx clobbered by shift).
     qword_flag_bit_test @0x14017b300: 20B/7 insns, sole ret @0x14017b313.
       shl rax,cl (64-bit, count masked 63) + test [r8],rax + seta al.
     Sibling pair-init leaf @0x14017b320 (in dump windows, NOT adjudicated):
       mov [rcx],rdx; rax=rcx; mov [rcx+8],r8; ret @0x14017b32a.
   mm_thread_object (thread wrapper) layout/offsets used by the family:
     +0x00 vptr (dtor stores base vt 0x140b115d8 @0x14017cc74;
          COL 0x140bc8d18 TD .?AUmm_thread_object@@ fresh decode)
     +0x08 handle block {+0x00 handle, +0x08 tid, +0x10 started dword}
          -- join rcx IS lea[obj+8] @0x14017cded (stop tail-jmp @0x14017cdfb);
          stop-thread tail-calls join with that block pointer.
     +0x10 started (dtor guard jne -> join-required noreturn @0x14017ccab)
     +0x18 byte started (set by start @0x14017cd54)
     +0x20 mutex (lock 0x14095e8d0 / unlock 0x14095e8f4 / dtor 0x14095e88c)
     +0x70 stop byte (start clears @0x14017ccd8; stop sets=1 under lock
          @0x14017cde1; trampoline polls @0x14017ce89)
     +0x78 name ptr (dtor frees @0x14017cc80; trampoline descends via
          0x14017cb00 @0x14017ce36)
     +0x80 name len qword (dtor zeroes @0x14017cc87)
   start @0x14017ccc0 (195B/52 insns ret @0x14017cd67): alloc 0x10 ctx
     {obj@+0x00, proc 0x14017ce20@+0x08} (lea rip->0x14017ce20 @0x14017cce7),
     beginthreadex wrapper 0x1409b771c @0x14017cd1c (proc 0x140956750),
     16B handle-block store [rbx+8] @0x14017cd4a, started byte @0x14017cd54.
   trampoline @0x14017ce20 (203B/54 insns, tail-jmp qword [rax+0x10]
     @0x14017cedf): name descend 0x14017cb00([obj+0x78]) @0x14017ce36,
     slot0 call qword [rax] @0x14017ce41 (init), loop {lock; test stop;
     unlock; slot1 call qword [rax+8] @0x14017ce9d (tick); relock @0x14017ceb7},
     exit: unlock + tail-jmp slot2 qword [rax+0x10] @0x14017cedf (shutdown).
     ZERO Sleep/wait/CV in 203B fresh (lock-poll only; pacing in slot1 bodies).
     Base vt 0x140b115d8 slots fresh: [0]=0x14008fce0 [1]=0x14017ce10
     [2]=0x14008fce0 (derived thunks override; proc dispatches on [rbx] vt).
   stop @0x14017cd90 (120B/29 insns, no ret): lock -> [obj+0x70]=1 ->
     unlock -> tail-jmp join(lea[obj+8]). ZERO CV signal fresh.
   join @0x14017ca90 (97B/30 insns ret @0x14017cacf): guards trap(1)/(5)/(2)
     via 0x14095efb8 (tid==0 / self / wait-fail), INFINITE wait (edx=0
     @0x14017caac via 0x140963f70 on stack-copied block), success zeroes
     16B block + started byte.
   dtor @0x14017cc60 (93B/26 insns ret @0x14017ccb6): vt reset + name free
     iff [obj+0x78]!=0 + len zero + mutex dtor + started guard
     jne -> 0x1409b75b8 noreturn @0x14017ccb7.
   mm_thread_task:
     slot0/vt 0x140b6d360 (COL 0x140bf6680 TD .?AUmm_thread_task@@ fresh;
     slot1 0x14008fce0 stub): virtual_0 @0x14017d1c0 (52B/16 insns)
       = flags&1 gate -> sized-free(this,0xb8) 0x14095c65c @0x14017d1e1,
       calls dtor-body 0x14017cf50 @0x14017d1cf first.
     +0x08 state dword (read under lock by is_done @0x14017d0f1)
     +0x10 mutex (lock 0x14095e8d0 / unlock 0x14095e8f4)
     +0xb0 queued byte (push stores 1 BEFORE lock @0x14017d59a)
     is_done @0x14017d0a0 (119B/31 insns): lock spans exactly [task+8]
       test; setne bl; unlock; movzx eax,bl.
   thread_task_queue (push @0x14017d580, 219B/61 insns, tail-jmp unlock):
     +0x18 buckets / +0x20 cap / +0x24 head / +0x28 count / +0x38 mutex /
     +0x90 CV (broadcast 0x14095ebc4 @0x14017d631).
     grow max(2cap,0x20) via resize8 0x1408e2260 @0x14017d5fb on
     rcx=lea[queue+0x18]; count inc+store @0x14017d609 BEFORE slot div
     @0x14017d615; head +0x24 LOAD-ONLY (eax=[rsi+0x24] @0x14017d60c, zero
     stores fresh -- J:858 correction concurred).
     set-state 0x14017d010(task,0) @0x14017d625 after append store @0x14017d61c. */

/* s325: math-leaf helpers re-verified (0x14017xxxx cluster; CONFLICTS
   :141/:142/:152/:169/:177/:180 discharged afresh on fresh bodies).
   0x1401751b0 (float_vec2_copy) and 0x140176060 (double_vec3_distance) are
   GAP LEAVES (no .pdata self; s213-s216 precedent): their objdump windows
   (scratch/objdump_{1751b0,176060}_s325.txt) also contain int3-padded
   sibling leaves -- findings rest only on insns to their own rets.
   sibling @0x1401751c0 = vec2 length (sqrtss guarded), @0x1401751f0 =
   vec2 squared-length. sibling @0x1401760b0 = double vec3 squared-
   distance (no sqrt) -- distinct from 176060. */
/* ticket_gate_advance_and_release @0x140174fb0 (70B/20 insns, rets=0,
   jmp tail): gate { +0x50 condvar (signal 0x14095ebc4), +0x98 dword
   serving counter (inc under lock) } mutex at gate base (lock
   0x14095e8d0 / unlock tail-jmp 0x14095e8f4); job block [rsp+0x20]=rcx,
   flag byte [rsp+0x28] 0->1 stack-only; error leg -> 0x14095ef7c trap. */
/* float_vec2_copy @0x1401751b0 gap leaf (6 insns + ret @1401751bd):
   [rcx]=[rdx], [rcx+4]=[rdx+4] (dword copies), rax=rcx. */
/* double_vec3_distance @0x140176060 gap leaf: dx/dy/dz subsd, 3x mulsd,
   2x addsd, ucomisd 0,sum ja -> tail jmp sqrt helper 0x1409db318,
   else sqrtpd ret @14017609d. Returns distance in xmm0. */
/* float_mat3x4_transform_point @0x1401784d0 (152B/36 insns): out(rcx),
   mat(rdx) 3 rows stride 0x10 (only offsets +0x0c/+0x1c/+0x2c skipped),
   point(r8). out0 uses mat+0x00/+0x10/+0x20 + trans +0x30; out1 uses
   +0x04/+0x14/+0x24 + trans +0x34; out2 uses +0x08/+0x18/+0x28 + trans
   +0x38. 12 mulss, 3 trans adds. rax=rcx. */
/* mat4_double_to_float16 @0x140179da0 (370B/74 insns): in(rdx) 16
   doubles +0x00..0x78 -> out(rcx) 16 floats +0x00..0x3c via cvtpd2ps;
   rax=rcx. Pure pack leaf, zero calls. */
/* matrix4_mul_compose @0x14017a260 (379B/83 insns): out(rcx) identity-
   pre-init, a(rdx advanced +0x20), b(r8); 4-iter loop, 16 mulsd+12
   addsd per iter; out = A^T * B row-major (B/J operand glosses = same
   arithmetic, opposite naming). rax=rcx. Zero calls/divs. */

/* s326: VFS filesystem helpers re-verified (0x140182900-0x140183e00 cluster;
   CONFLICTS :226/:228/:229/:230/:231/:233/:235/:236 discharged afresh on fresh
   bodies). All cost terms sit inside the standing file-IO/VFS families
   (ticket-gated lock-cache loader 0x140183600 + wrappers); mount-ring layout
   and ticket-gate fields recorded below. */
 /* vfs_mount_ring_get @0x140182900 (112B/27 insns, entry leg; frag @0x140182970
   is the insert twin, NOT part of this fn): MSVC TLS-guarded static getter,
   guard dword [0x140d00714], static header @0x140cfed30
   {buckets(+0x00), cap(+0x08), head(+0x0c), count(+0x10)} -- 16B entries,
   zeroed @0x140182937-45; atexit callback lea @0x140a95940. Returns
   lea 0x140cfed30. Resolve mode5 probe: slot (head+count+idx)%cap via
   div [ring+0x08] @0x140182f40, entry string at [ring+idx*0x10]. */
 /* get_user_stormworks_folder @0x140182b90 (383B/89 insns): SHGetFolderPathA
   IAT [0x140a97878] CSIDL 0x801a; appends "/Stormworks/" (len 0xc) via
   join 0x14017b9a0; fail leg "" empty (0x140ae18ee). */
 /* vfs_read_file_bytes_rb @0x140182d10 (181B logical, 3-frag pdata): whole-file
   "rb" read into str-payload pair {buf(+0x00), len(+0x08)}; fopen-null -> al=1;
   success al=0 after fclose. */
 /* vfs_resolve_path_by_mode @0x140182dd0 (1403B/375 insns, 1 intdiv):
   modes 0="system/"+name, 1="rom/"+name, 2/3=name verbatim, 5="rom/"+name +
   mount-probe loop (last-hit-wins, count==0 early-out), default tail at
   0x1401832d1 (backslash->'/' normalize 0x14017bcd0). Double-check: modes
   offered to 0x1401838e0 write gate are 0/1 -> write, 2/3 -> write,
   5 -> return-0 no-write, 4/other -> return-1 (fresh this session). */
 /* audio_file_exists_lock_check @0x140183350 (680B/189 insns): ticket gate
   {+0x50 CV (signal 0x14095ebc4), +0x98 serving, +0x9c ticket next} mutex at
   base; JT @0x1401835e0 [0,1,5]->armA [2,3]->armB [4]->clear; fopen-probe
   only (zero read calls). esi 0=exists / 1=missing. */
 /* fs_write_file_via_lock_cache_checked @0x140183cf0 ENTRY leg (272B to ret
   @0x140183dff): temp data copy (align16) + temp path copy + inner
   0x1401838e0 @0x140183dad + sete invert. frag2 @0x140183e00 is the SEPARATE
   ensure-parent fn below -- do NOT merge. */
 /* write_file_via_resolved_path_unchecked @0x1401838e0 (736B/205 insns):
   ticket gate (same {+0x50 CV, +0x98, +0x9c}); mode gate verbatim: 0/1 and
   2/3 -> resolve+fopen-"wb"+fwrite-whole+close; 5 -> xor al,al no-write;
   4/other -> mov al,1 no-write. NO mkdir leg (parent creation is 183e00). */
 /* vfs_ensure_parent_directory @0x140183e00 (741B/210 insns): ticket gate;
   resolve; last-'/' scan (0x1409a5050); parent build 0x14017bc40; modes
   0/1/2/3 -> mkdir 0x1401840f0; mode5 -> NOOP (parent freed, no mkdir);
   mode4/other -> free-only. src string destroyed every exit. */

/* s327: stream-exchange + mount-insert + host-pop + steam-context/stats
   helpers re-verified (0x140182970 + 0x1401889c0-0x140189760 cluster;
   CONFLICTS :227/:253/:256/:257/:260/:267/:269/:271 discharged afresh on
   fresh bodies). All cost terms sit inside the standing serialize /
   network-tick / VFS families; layouts recorded below. */
 /* vfs_mount_ring_insert_unique @0x140182970 (532B/123 insns, 2 intdivs):
   global mount ring header @0x140cfed30 (BSS)
   {buckets(+0x00), cap(+0x08), head(+0x0c), count(+0x10)} -- 16B entries,
   MSVC TLS guard dword [0x140d00714] (BSS), atexit lea @0x140a95940.
   Dedup scan slot (head+idx)%cap div [ring+0x08] @0x140182a5c; append
   slot ((head-1)+count_new)%cap div @0x140182b1b; grow max(2cap,0x20)
   via resize16 0x1408e14a0. ZERO head stores in body (loads only). */
 /* net_stream_exchange_string16 @0x1401889c0 (396B/118 insns, 3-frag):
   stream {cursor(+0x08), remaining(+0x10), mode(+0x14)},
   str16 {buf(+0x00), len(+0x08), cap(+0x0c)}. Read: u16 len guarded
   remaining>=2, cap (len-1)<=0x1fff, per-byte loop with grow
   0x14017ca10(len+1). Write entry: u16 len + memcpy bulk x2. */
 /* net_buffer_transfer_blob_ptr_len @0x140188f40 (219B/69 insns):
   same stream, blob {ptr(+0x00), len(+0x08)}. Read: u32 len (0 if
   remaining<4), free-old + aligned-alloc 0x10 BEFORE remaining check
   (no null test on result), copy iff len<=remaining. Write: u32 +
   memcpy. */
 /* mm_network_object_host_packet_queue_pop_or_clear @0x140189280
   (293B/87 insns, 1 intdiv): queue {arr(+0x00), cap(+0x08), head(+0x0c),
   count(+0x10)}, mutex @+0x18. Pop slot head%cap div @0x1401892f6;
   LIVE head advance store @+0x0c; count==0 frees arr + zeroes arr/cap
   (head preserved); shrink via resize8 0x1408e2260; stale-out payload
   {ptr@+0x18, len@+0x20} freed before *out=elem; popped slot ptr NOT
   zeroed (count-gated). */
 /* steam_user_context_accessor @0x140189400 (25B/6 insns): ContextInit
   IAT [0x140a97be8] on desc 0x140cc56c8 {q0 init 0x1401893d0, q1@+8};
   returns *result.  */
 /* steam_ugc_context_initializer @0x1401895d0 (39B/11 insns):
   GetHSteamUser IAT [0x140a97bd0] + FindOrCreate IAT [0x140a97bb0]
   with "STEAMUGC_INTERFACE_VERSION017" @0x140b853f8; store [ctx], no
   null test. Descriptor 0x140cc5690 {q0=self, q1@+8}. */
 /* mm_network_global_stats_accessor @0x140189630 (163B/37 insns):
   TLS-guarded singleton @0x140d06780 (BSS) {mutex@+0x00,
   counters +0x50 queued/+0x54 received/+0x58 overflow/+0x5c sent/
   +0x60 polled/+0x64 clients/+0x68 hosts/+0x6c host-sessions};
   guard dword [0x140d1cda8] (BSS); init zeroes +0x50..+0x6c qword pairs
   @0x140d067d0/d8/e0/e8; atexit lea @0x140a95970. */
 /* mm_network_stats_add_overflow_bytes @0x140189760 (118B/29 insns,
   tail-jmp unlock): edi=ecx; getter x2; lock 0x14095e8d0;
   add [stats+0x58],edi @0x1401897b9; tail-jmp unlock 0x14095e8f4. */

/* s328: network host/client session helpers re-verified (0x140189b80 +
   0x14018a010-0x14018c310 cluster; CONFLICTS :273/:274/:277/:280/:281/:282/
   :286/:288 discharged afresh on fresh bodies). All cost terms sit inside
   the standing network-tick / serialize / VFS families; layouts recorded
   below. */
 /* mm_network_steam_session_query @0x140189b80 (206B/46 insns):
   [out]=0 first; desc {0x10,8,steam_id} on stack; ContextInit
   [0x140a97be8] on ctx desc 0x140cc5728 (NetworkingMessages, q0=
   0x140189600 fresh); vcall [rax+0x28] query; result 4/5 -> 0;
   result==3 && outbuf+4>0 -> *out=outbufword (only store);
   else 1 with *out still 0. Callers: client/host tick 1s polls. */
 /* mm_network_object_client_mark_session_failed @0x14018a010 (143B/33):
   lock client+0x210; if byte[+0x262]==0 { byte=1; dword[+0x264]=reason
   }; tail-jmp unlock. NO Steam send / ring clear. */
 /* mm_network_object_client_teardown_notify @0x14018a580 (533B/141, 1 div):
   (1) stats clients-- [stats+0x64] under stats mutex (getter x2);
   (2) alloc 0x20 type2 {type@+0=2, reason@+4}; (3) enqueue packet queue
   client+0x268 {arr+0, cap+8, head+0xc, count+0x10, mutex+0x18} under
   queue mutex (grow 0x1408e2260, slot div @0x14018a6a1) -- game-thread
   drain; (4) Steam close vcall slot+0x18 ctx 0x140cc5728 desc
   {0x10,8,[client+0x10]}, result discarded; (5) byte[client+0x261]=1
   under client+0x210 mutex (sole +0x261 writer); (6) unique_ptr release
   0x1408db690. */
 /* mm_network_object_host_create_session_entry @0x14018ae40 (379B/100,
   1 div): stats sessions++ [stats+0x6c] BEFORE append; host ring
   {buf@+0x10, cap@+0x18, head@+0x1c, count@+0x20} stride 0x200; grow
   max(2cap,0x20) via 0x1408ed4d0; count-first append slot div
   @0x14018aeef; zero head word[+0]/qwords[+8/+0x10/+0x18]/byte[+0x20];
   inbound[8] @+0x28 stride 0x18 ctor 0x14018dfa0 dtor 0x14018e060 via
   eh-vector 0x14095c9f8; outbound[8] @+0xe8 stride 0x20 ctor
   0x14018dfc0 dtor 0x14018e090; totals scratch[entry+0x1e8]/
   sent[+0x1f0]/counted[+0x1f8] zeroed; key (u16)++[host+4] @0x14018af84
   NO collision scan; conn@+8, tick@+0x10/+0x14. Entry:
   {key+0, conn+8, last_inbound_ms+0x10, last_query_ms+0x14,
   close_stamp_ms+0x18, poll_pending+0x1c, marked+0x20}. */
 /* mm_network_object_host_session_entry_close_notify @0x14018afc0
   (139B/36, 3-frag): rcx NEVER read; if byte[entry+0x20]!=0 ret;
   else send ctl {2} 0x140189a70([entry+8],2) result discarded;
   dword[+0x18]=now; byte[+0x20]=1; 8x outbound clear 0x1408db390
   (entry+0xe8+i*0x20) + qword zero ring+0x18; dword[entry+0x1f8]=0.
   Touches NEITHER +0x10/+0x14/+0x1c. No lock (TOCTOU noted A:902). */
 /* mm_network_object_host_remove_session_entry @0x14018b050 (1039B/271,
   7 divs): find by (u16)key div scan @0x14018b0a5 cmp [elem]==key;
   miss silent ret (no side effects); stats sessions-- [stats+0x6c];
   Steam close vcall slot+0x18 desc {0x10,8,conn}; swap-remove 3x 0x200
   copies (hit->temp, last->hit, temp->last); destroy last 0x1408dea40;
   count--; empty-free inline / shrink grow cap>>1 via 0x1408ed4d0 iff
   new<cap/2 && cap>0x20; tail type1 packet {1,key@+4} -> holder+0x98
   ring under host+0xb0 mutex (grow 0x1408e2260). */
 /* mm_network_object_host_tick @0x14018bbc0 (1461B/414, 9 divs):
   state dword[host+0]; cmd queue @host+0x98 {arr+0,cap+8,head+0xc,
   count+0x10,mutex+0x18} pop 0x140189150; pkt {type+0,key+4,
   payload+8,len+0x10,chan+0x18 (+0x20,+0x28)}; state0: type0->
   stats hosts++ [stats+0x68]+state=1+repop, type1->free+ret0,
   unknown->repop LEAK; state1: type1->state=2+mark-all+stamp[host+8],
   type2->deliver flush 0x140189c50 gate closed==0, type3->close;
   pending-close ring @host+0x28 {buf,cap+0x30,head+0x34,count+0x38}
   driver removed+freed unconditional (producer external);
   per-entry: flush 0x140189d80, overflow [entry+0x1f8]>0x10000000 ->
   add 0x140189760+close, query 1s cadence [entry+0x14] -> 0x140189b80
   ([entry+0x1c]=out WRITE-ONLY, type3 self-enqueue pending@+0x28
   never read), liveness 60s [entry+0x10]>0xea60 -> remove; state2:
   expiry [entry+0x18]>1s -> remove, [host+8]>1s -> 0x14018b930+ret0;
   other->1. */
 /* mm_network_object_host_mutex_dtor_and_queue_clear @0x14018c310
   (46B/13, NO ret): EH funclet; rcx+0x18 (packet-container mutex @
   host+0xb0 rel) -> unwind record [rsp+0x38/0x40] BEFORE mutex-dtor
   0x14095e88c; tail-jmp ring clear 0x1408db510(host+0x98). Twin
   @0x14018c340 -> clear_b 0x1408db5d0. Unwind-only (E9x4 CRT). */

/* s329: network api-tick + ctor/dtor tail re-verified (0x14018c650 +
   0x14018dfa0-0x14018e2a0 cluster; CONFLICTS :291/:299/:300/:301/:302/
   :303/:304/:305 discharged afresh on fresh bodies). All cost terms sit
   inside the standing network-tick / serialize / VFS families; layouts
   recorded below. */
 /* mm_network_api::tick_process_peer_rings @0x14018c650 (1117B/324,
   NO ret tail-jmp Sleep, 10 divs): vt 0x140ba2e90 slot1 (COL
   0x140bca910 TD .?AUmm_network_api@@); time_ms 0x140174e40 -> poll
   0x14018c370; HOST ring @api+0x88 {buf+0,cap+8,head+0xc,count+0x10}
   (bound [api+0x98]) per-elem lock api+0xb8 + div-fetch + host-tick
   0x14018bbc0, al0 shift-down(2div)+count--+free/shrink(0x1408e2260
   iff new<cap/2&&cap>0x20), unlock/relock per-elem (never held across
   tick bodies); CLIENT ring @api+0xa0 (bound [api+0xb0]) mirror
   client-tick 0x14018a7a0; FAILED leg under api+0xb8 + failed-ring
   mutex (getter 0x140189860+0x18): holder match (2 divs) + per-host
   session scan (div, [entry+8]==steam) -> close_notify 0x14018afc0
   (entry,now); clear failed ring (free iff cap, head=0); tail-jmp
   KERNEL32!Sleep(1) [0x140a971b8]. */
 /* mm_network_reassembly_buffer_ctor @0x14018dfa0 (21B/7):
   0x18 elem {buf@+0 qword=0, total_len@+8 dword=0 (+0xc untouched),
   recv+seq@+0x10 qword=0}; ret rcx. eh-vector inbound x8. */
 /* mm_network_channel_queue_ctor @0x14018dfc0 (25B/8):
   0x20 ring {buf@+0,cap@+8,head@+0xc,count@+0x10 dword=0 (+0x14
   untouched),+0x18} zeroed; ret rcx. eh-vector outbound x8. */
 /* mm_network_reassembly_buffer_dtor @0x14018e060 (46B/16):
   if dword[+8]!=0 && [buf]!=0 { free(buf); [0]=0; [+8]=0 INSIDE
   fallthrough } (ptr==0 leaves fields). eh-iterator elem dtor. */
 /* mm_network_channel_queue_dtor @0x14018e090 (20B/6):
   pure trampoline -> ring_queue_0x10_ptr_len_clear 0x1408db390(rcx). */
 /* mm_network_client_queue_container_dtor @0x14018e110 (91B/26,
   NO ret): block=client+0x268; mutex-dtor(block+0x80) -> clear_c
   0x1408db790(block+0x68 cmd ring) -> mutex-dtor(block+0x18) ->
   tail-jmp clear_a 0x1408db510(block packet ring). EH unwind stores
   on [rsp+0x20..0x78]. Sole caller client-dtor @0x14018e1fb. */
 /* mm_network_object_client_dtor @0x14018e1a0 (244B/59):
   0x358 obj; unregister callbacks @+0x348 (vt 0x140b9f918, flag+0x350)
   then @+0x338 (vt 0x140b9fc78, flag+0x340) via IAT [0x140a97bc0]
   SteamAPI_UnregisterCallback gated testb$1; container dtor
   0x14018e110(+0x268); mutex-dtor(+0x210); frag-clear(+0x1f0);
   scratch free iff len@+0x1e0!=0&&ptr@+0x1d8!=0 (zero inside
   fallthrough); eh-iters (+0xd8,0x20,8,e090)+( +0x18,0x18,8,e060).
   Client twin of host dtor 0x14018e320 modulo fields. */
 /* mm_network_client_holder_release @0x14018e2a0 (118B/33):
   holder {ptr@+0,refcount@+8} 0x10 in slot; if holder==0 bare ret;
   PLAIN dec [holder+8] (no atomic); if zero: obj!=0 -> client-dtor
   0x14018e1a0 + sized-free(obj,0x358); holder-free(0x10);
   slot=[rbx]=0 on both refcount paths (nonnull holder). */

/* s330: bool-field + WAV leaves + subobj ctor re-verified (0x140192ce0 +
   0x140193d50/0x140193f20 pdata-less leaves + 0x1401a2850; CONFLICTS
   :310/:314/:315/:330 discharged afresh on fresh bodies). All cost terms
   sit inside the standing load/save-field / WAV-load / subobj-create
   families; layouts recorded below. */
 /* apply_named_bool_field @0x140192ce0 (679B/209, 3-frag chain):
   ctx {mode@+0x498 byte (0=read,!=0=write), allocpage@+0x60};
   node tree head {first@+0x30, tail@+0x48, [+0x40]};
   leaf 0x38 {key@+0 (buf ptr), val@+8 (lit ptr), klen@+0x10,
   vlen@+0x18, owner@+0x20, next@+0x28, prev@+0x30};
   read: find(node,key) else chain-walk else default[rsp+0x60];
   write skipped iff *out==default. callees find 8da990 x1,
   alloc 8ed140 x3. zero divs. */
 /* audio_wav_read_header12 @0x140193d50 (pdata-less leaf, 464B window
   to pad, rets f01/f14): stream {cursor@+8, remaining@+0x10,
   dir@+0x14 (0=read)}; out 12B {tag0..3@+0, size u32@+4,
   fourcc0..3@+8}; per-leg guard remaining<width jb-skip;
   advance cursor/remaining only on success; last-leg dec/inc
   swap shipped. sole caller 193960 @193a1a. */
 /* audio_wav_read_fmt16 @0x140193f20 (pdata-less leaf, 321B code,
   rets 404a/4060): same stream shape; out fmt16 {format u16@+0,
   channels u16@+2, rate u32@+4, byte_rate u32@+8, block u16@+0xc,
   bits u16@+0xe}; word/dword guards 2/4; shortfall -> shared
   ret (no error); caller value-gates fail closed. sole caller
   193960 @193b99. twin of header12 -- distinct widths. */
 /* c_scene_subobj_plus64d0_ctor @0x1401a2850 (494B/121): obj_rcx;
   edx internally zeroed @2862 (arg overwritten, never read);
   qwords +0x00..+0x28=0; 0x18-stride ring ladder {buf@+0,
   cap@+8, head@+0xc/count@+0x10 via qword+dword} at rel
   +0x30/+0x48/+0x60/+0x78/+0x90/+0xa8/+0xc0/+0xd8/+0xf0/+0x108/
   +0x120/+0x138/+0x150/+0x168/+0x180/+0x198/+0x1b0/+0x1c8;
   tail [+0x1e0] qword + [+0x1e8] word zero; ret rax=rcx.
   scene home world+0x64d0 @5e712b. zero callees/divs. */

/* s331: cone-twist create + hinge-frames push + audio fill/load re-verified
   (0x1401a64c0 + 0x1401a8d80 (2-frag chain, frag2 excluded) +
   0x1401a9890 + 0x1401a9940; CONFLICTS :338/:347/:353/:354 discharged
   afresh on fresh bodies). All cost terms sit inside the standing
   constraint-create / hinge-event / raw-upload / load-wrapper families;
   layouts recorded below. */
 /* mm_physics_scene_create_constraint_cone_twist @0x1401a64c0
   (312B/82, sole ret @65f7): payload 0x120 {body@+0, shape@+8,
   byte1@+0x10, zero@+0x18, frameA 32q@+0x20, frameB 32q@+0xa0..0x19f
   (overruns alloc by 0x80, shipped)}; wrapper 0x10 {vptr
   event_create_constraint_cone_twist@+0 (after transient base stamp),
   payload@+8}; ring @ctx+0x30 {buf@0, cap@+0x38, head@+0x3c,
   count@+0x40}; grow max(2cap,0x20) 8e2260, div-append @65d7 STAY DIV;
   returns payload (not wrapper). */
 /* physics_hinge_frames_push @0x1401a8d80 (frag1 288B/86 incl frag2,
   ret @8e9f; frag2 1a8ea0-1a8ecb SEPARATE deleting-dtor tail, excluded):
   node 0x110 {vptr event_set_constraint_hinge_set_frames@+0 (after
   transient base stamp), joint@+8, frameA 32q@+0x10, frameB 32q@+0x90};
   ring @rcx+0x30 {buf@0, cap@+8, start@+0xc, count@+0x10};
   grow max(2cap,0x20) 8e2260, div-append @8e82 STAY DIV. */
 /* audio_buffer_fill_raw_pcm @0x1401a9890 (161B/40, sole ret @9930):
   buffer_obj {al_id@+0, frames@+4, freq@+8, size@+0xc, valid@+0x10};
   mono frames=size>>1, AL format 0x1101 hardcoded; error leg:
   alGetError USED @98f8, delete@990a/valid=0@9916; 3 discarded
   alGetError (@98b1/@98c5/@9910). zero divs. */
 /* audio_buffer_load_from_string_with_flag @0x1401a9940 (199B/56, sole
   ret @9a06): holder_slot -> [[slot]] obj double-deref; wrapper 0x14
   {id@+0,frames@+8,size+valid tail} zeroed; holder-assign 8d93b0
   unconditional (no cache test); name temp copy then decode 1a9550
   (flag r8b forwarded); caller name buffer freed at tail. */

/* s332: audio shutdown + profiler pop + string-fields clear re-verified
   (0x1401abf80 + 0x1401ac9b0 + 0x1401bc010; CONFLICTS :367/:375/:458
   discharged afresh on fresh bodies). All cost terms sit inside the
   standing app-exit / timed-section-close / app-teardown families;
   layouts recorded below. */
 /* audio_device_shutdown @0x1401abf80 (408B/95, sole ret @ac107):
   mgr {device@+0x00, ctx@+0x08, pools @+0x18/+0x3e0/+0x428/+0x480
   (stride 0x28, ids), ticket_blk@+0x580 {serving@+0x98-rel,
   claimed@+0x9c-rel, cv@+0x50-rel}}; ticket claim/release around
   31x alDeleteSources + alcMake/Destroy/Close; handles never nulled
   (dangle stale). */
 /* profiler_ring_stamp_and_pop @0x1401ac9b0 (82B/21, sole ret @aca01):
   ring_owner {stack@+0x78 (ptr array), depth@+0xf8}; entry 0x98
   {samples@+0x00 (push closes @+0x00+16n) / @+0x18 (pop closes
   @+0x18+16n), sample_count@+0x90 (+0x94..+0x97 pad unclaimed)};
   pop: count=[owner+0xf8], entry=stack[count-1], conditional
   end-stamp if count8<8, inc entry count unconditionally,
   dec owner depth. push twin @0x1401ac940 (div @ac96a STAY DIV). */
 /* audio_device_string_fields_clear @0x1401bc010 (376B/71, rets
   bc175/bc187): mgr+0x908 base; 8 str16 slots stride 0x18 at
   +0x408/+0x3f0/+0x3d8/+0x3c0/+0x3a8/+0x390/+0x378/+0x360
   {buf@+0, len@+8, pad_qword@+0xc..+0x13 zeroed per-slot high lane};
   head qword @+0x414 zeroed unconditionally; frees via 0x1409b6ac0 x8
   inside len!=0 falls. */

/* s333: geometry factory + text-layout cluster + graphics init re-verified
   (0x1401b2d10 + 0x1401ba080/0x1401ba420/0x1401ba790/0x1401bab30 +
   0x1401bd750; CONFLICTS :436/:443/:444/:445/:447/:467 discharged afresh
   on fresh bodies). All cost terms sit inside the standing
   geometry-create / text-rebuild / startup-once families; layouts
   recorded below. */
 /* mm_resource_geometry @0x1401b2d10 (151B/40, sole ret @2da6):
   obj 0x68 {vptr@+0x00 (base 0x140b5b2c8 -> geometry 0x140b16ac0),
   refcount@+0x08 (inc after stamps), pool links @+0x10/+0x18/+0x20
   + fields +0x28..+0x60 zeroed}; pool owner ring at +0x180. */
 /* text glyph record @0x1401ba080 (919B/272, sole ret @ba416):
   0x20B {font@+0x00, cp@+0x08, advance@+0x0c = 0x1401b8d90(),
   pen@+0x10 = text+0x30+r13d*4+idx*4 (+0x30 base), wordIdx@+0x18};
   glyph ring {entries,count}; str16 {buf@+0x00,len@+0x08};
   font obj [text+0x20] gated null at head. */
 /* text line record @0x1401ba420 (875B/247, rets @ba76b/@ba78a; 3 divs
   @ba496/6d1/73d): 0x10B {start@+0x00,end@+0x04,width f@+0x08,
   pad@+0x0c = wordIdx+1}; line ring {entries@+0,cap@+8,head@+0xc,
   count@+0x10}; grow 0x1408e14a0 resize16 max(2cap,0x20) x3 sites. */
 /* text rebuild @0x1401ba790 (503B/140, sole ret @ba986): text obj
   {geometry@+0x28}; pool owner+0x180 ring; geometry staging fills
   {+0x38,+0x40,+0x48=0x18,+0x4c,+0x50}; sorted-insert 0x1408bce20 x2
   via pool+0x180+0x48; bufinit 0x1408d0120 (4*lines, 6*lines). */
 /* glyph quad build @0x1401bab30 (1371B/313, sole ret @bb08a; 2 divs
   @bab9b/ac9c): text obj {hscale@+0x00, halign int@+0x04, boxW f@+0x08,
   valign int@+0x0c, maxLineW f@+0x10, totalH f@+0x14,
   lineH f@+0x18, font@+0x20}; glyph-ring 0x20B as above; line-ring
   0x10B as above; vert stride 0x18 {x@+0,y@+4,z@+8=0,scalar@+0xc,
   uv@+0x10/+0x14}; italic when byte [pen+4]!=0 (0.3f shear
   [0x140bb4074]); horiz table @0x1401bb08c (9 entries, cmp 8/ja),
   vert table @0x1401bb0b0 (9 entries, cmp 8/ja). */
 /* graphics_context_init @0x1401bd750 (1305B/322, sole ret @bdc68):
   app {audio@+0x2c8 (0x1401abbd0 result discarded @bd790),
   defaultVAO@+0xda8 (ONE GenVertexArrays @bda0c + Bind @bda18),
   subobjA@+0xdf0 {emb slots +0x5b0 "vertexPosition_in",
   +0x5b8 "mat_view_proj", +0x5c0 "mat_world", +0x5c8 "color"},
   subobjB@+0xdb0, vec@+0xde0 {[0]=0,[8]=0,[0xc..14]=1.0f x3}};
   gate 0x14008e5f0 @bd795 tested (al=1 on fail-success-skip);
   window-create 0x1401bd3f0 x2 tested; GLEW 0x14099ef20;
   version gate 0x821b/0x821c >=3.2; GL11 default state @bd9b0-9fa. */

/* s334: UGC CCallResult job cluster 0x1401c36c0..0x1401c37b0 (CONFLICTS:478-:481 re-verified s334). */
struct pw_h_ugc_create_job_48 { /* 0x48 bytes; ctor 0x1401c36c0; vptr 0x140b718c8 -> COL 0x140be8a00 TD .?AV?$CCallResult@Uworkshop_create_item_request@mm_api_steam@@UCreateItemResult_t@@@@ */
    void *vptr;            /* +0x00 */
    uint8_t state_byte;    /* +0x08 zeroed by ctor */
    /* +0x09..+0x0b pad */
    uint32_t type_tag;     /* +0x0c = 0xd4b (CreateItemResult_t class tag) */
    uint64_t old_call_handle; /* +0x10 prior async handle (guarded UnregisterCallResult) */
    void *self_ptr;        /* +0x18 = obj (self-store in register tails) */
    void *completion_fn;   /* +0x20 = 0x1401c36f0 (create, 0x18 copy) or 0x1401c3710 (submit, 0x10 copy); 0 at ctor */
    uint16_t done_word;    /* +0x28 = 0 at ctor; completion: byte+0x28=1(done), byte+0x29=failed */
    /* +0x2a..+0x2f pad */
    uint8_t result18[24];  /* +0x30..+0x47 completion copy (0x18 create / 0x10 submit) */
    /* submit twin also stores start-update handle at +0x40 (0x1401c3a44) */
};

/* s335: crash-reporter state block + cursor-ctx (CONFLICTS:485-:490 re-verified s335; accessor 0x1401cc130, init 0x1401cc1d0, writer 0x1401ccbe0, payload 0x1401ced70, send 0x1401d0d90). */
struct pw_h_crash_state { /* 0x21dcc0 bytes; VirtualAlloc'd by init @0x1401cc20e; static zero block @0x140d1c8d0 is the accessor's 0x70-byte head only — body via [state] ptr */
    void *alloc_base;        /* +0x00 = VirtualAlloc result [state] @0x1401cc214 */
    void *worker_thread;     /* +0x08 CreateThread(worker 0x1401ccb20, stack 0x80000) @0x1401cc4ee */
    void *event_crash;       /* +0x10 CreateEventW #1 @0x1401cc483 (Waited by worker loop @0x1401ccb37/b7) */
    void *event_dump_done;   /* +0x18 CreateEventW #2 @0x1401cc497 (SetEvent by worker @0x1401ccb5a) */
    void *event_send_done;   /* +0x20 CreateEventW #3 @0x1401cc4ab (SetEvent by worker @0x1401ccba8) */
    /* +0x28 critical section (InitializeCriticalSection @0x1401cc234; size per CRT) */
    /* ... */
    void *prev_filter;       /* +0x50 SetUnhandledExceptionFilter prev @0x1401cc51b */
    void *prev_vectored;     /* +0x58 AddVectoredExceptionHandler prev @0x1401cc52c */
    uint64_t start_tick_ms;  /* +0x60 GetTickCount64 @0x1401cc23a stored @0x1401cc240 */
    uint8_t init_guard;      /* +0x70 =1 @0x1401cc572 (0-check jne done @0x1401cc1f3) */
    wchar_t user_path[260];  /* +0x72 SHGetFolderPathW->state+0x72 cap 0x104 @0x1401cc270; prefix for "Stormworks" + "\crashes" joins */
    wchar_t module_path[260];/* +0x27a GetModuleFileNameW->state+0x27a cap 0x104 @0x1401cc430/46c */
    /* steam_id string at +0x37e (payload application.steam_id; send summary steam_id leg @0x1401d0f88) */
    int32_t module_count;    /* +0xffa04 Toolhelp enum count cap 0x100 @0x1401ccc90-97; count store @0x1401cccaa */
    /* module records (0x110 stride) at +0xeca00: {qword base?, dword size?, wchar name[0x104] @+0xc} @0x1401cccb8-cccd5 */
    /* summary string at +0x10ba10 (zeroed @0x1401ccc26; count dword +0x10ba0c gates .log append @0x1401cce6c) */
    /* location string at +0x10bb90 (zeroed @0x1401ccc2d) */
    /* json buffer +0x10bd10 (payload cap 0x100000 @0x1401cedb8; send small-summary reuses SAME base+0x10bd10? NO — send uses state+0x21bd10 cap 0x1000 @0x1401d0dd5/de1; distinct buffers, do not merge) */
    wchar_t log_path[260];   /* +0x21cd10 wide path base for .log join @0x1401cce79 */
    wchar_t dump_path[260];  /* +0x21d120 CreateFileW target @0x1401ccd5c */
    uint8_t ctx_buf[0x21d740 - 0x21d120]; /* +0x21d120..+0x21d740 gap (CONTEXT record @+0x21d740) */
    /* CONTEXT @+0x21d740 passed as MiniDump Context ptr @0x1401ccd96-9d */
    int32_t exc_record;      /* +0x21dc10 EXCEPTION_RECORD* (gated by valid byte +0x21dca8) @0x1401ccda2 */
    uint8_t has_exception;   /* +0x21dca8 gate byte (cmove NULL @0x1401ccdd4) */
    uint8_t dump_valid;      /* +0x21dca9 = bool(MiniDumpWriteDump ret) @0x1401cce0e; zeroed @0x1401ccc1f */
    /* reason string ~+0x21dcb0 (payload crash.reason); crashing thread id dword +0x21dcb8 (MiniDump ThreadId @0x1401ccdae) */
    wchar_t json_path[260];  /* +0x21cf18 CreateFileW target for payload file @0x1401cf90f */
    /* NOTE offsets +0x21bd10 (send scratch) vs +0x10bd10 (payload) are DISTINCT state-relative buffers */
};
struct pw_h_cursor_json_ctx { /* stack ctx built by payload @0x1401ced70 + send @0x1401d0d90 */
    char *ptr;               /* +0x00 buffer base */
    uint64_t cap;            /* +0x08 = 0x100000 (payload) / 0x1000 (send) */
    uint32_t len;            /* +0x0c cursor */
    uint32_t depth;          /* +0x10 indent depth (cap 0x10 guard in appenders) */
    uint32_t flags;          /* +0x14 first-char flag */
    /* +0x15..+0x24 depth-flag bytes */
};
/* s336: mm_ui_element(/composite) vtable slots 0,4,5,6,7,8 (CONFLICTS:504/:508-:512 re-verified s336; bodies 0x1401df6d0/0x1401df950/0x1401dfb20/0x1401dfd90/0x1401dfe60/0x1401dff30). Vtables read fresh this session via COL+TD_RVA (TD name @TD+16): base 0x140b93570 -> COL 0x140bde1f0 TD .?AUmm_ui_element@@; composite 0x140babb70 -> COL 0x140bd6ac8 TD .?AUmm_ui_element_composite@@. Slot indices = byte-offset/8. */
struct pw_h_ui_element_vtable { /* base vt 0x140b93570; composite vt 0x140babb70 inherits slots verbatim where not overridden (fresh reads this session) */
    void *slot0_scalar_deleting_dtor;  /* +0x00 base=0x1401df6d0 / composite=0x1401e04f0 (fresh pdata 1e04f0-1e0530 52b: lea composite vt + tail-chain via callee 0x1401e0530 + sized-delete 0x14095c65c; census E8/E9 x0 qword x1 @0x140babb70 -- neighbour cited only, not adjudicated/minted this session) */
    void *slot1;                       /* +0x08 = 0x14008fce0 (noop-class stub, fresh) in both */
    void *slot2_detach_children;       /* +0x10 base=stub 0x14008fce0 / composite=0x1401df7a0 (CONFLICTS:506, next pool; NO H line yet) */
    void *slot3_shared_composite;      /* +0x18 base=stub / composite=0x1401df890 (CONFLICTS:507; H lines :1597/:1647 s283/s290) */
    void *slot4_children_draw;         /* +0x20 base=stub / composite=0x1401df950 THIS s336 */
    void *slot5_children_update;       /* +0x28 base=stub / composite=0x1401dfb20 THIS s336 */
    void *slot6_hit_test_reverse;      /* +0x30 base=0x14008fcf0 / composite=0x1401dfd90 THIS s336 */
    void *slot7_hit_test_reverse_b;    /* +0x38 base=0x14008fcf0 / composite=0x1401dfe60 THIS s336 */
    void *slot8_drag_bounds_update;    /* +0x40 base=stub / composite=0x1401dff30 THIS s336 (FORWARD ascending walk fresh; s238 'REVERSE-ORDER' gloss corrected s336) */
    void *slot9;                       /* +0x48 = 0x1400cee90 in both (fresh) */
    void *slot10;                      /* +0x50 = 0x1400cee90 in both (fresh) */
    void *slot11_children_overlay;     /* +0x58 base=0x14008fcf0 / composite=0x1401e0200 (CONFLICTS:513 K/C/I; fresh body scratch/objdump_1e0200_s336.txt pdata self 338b/86 insns ret @0x1401e034c, E8/E9 x0 qword x521 -- neighbour cited as chain-context only, NOT adjudicated/minted this session; slot index 11 confirmed by vt slot read) */
};
struct pw_h_ui_element_composite { /* self (rcx) for slots 4-8; offsets from fresh bodies s336 */
    /* +0x00 vtable ptr */
    float pos_x;             /* +0x10 projected parent origin (project helper 0x1401e03d0 arg) @0x1401dfab6-class */
    float pos_y;             /* +0x14 */
    uint32_t colour_packed;  /* +0x4a bg colour for slot4 quad (r8d @0x1401dfa03) */
    uint8_t has_bg;          /* +0x4d slot4 own-bg gate (cmp @0x1401df998) */
    void **child_buckets;    /* +0x30 ring bucket array base (slots 4/5/6/7/8 identical) */
    uint32_t child_cap;      /* +0x38 ring capacity divisor (div sites @dfa77/dfb77/dfdc7/dfe97/dffb8) */
    uint32_t child_head;     /* +0x3c ring head index */
    uint32_t child_count;    /* +0x40 ring count (slots 4/5/8 ascending; 6/7 count-1 descending) */
};
struct pw_h_ui_element_child { /* child ptrs from ring; gate byte+0x1c != 0 in all five bodies fresh */
    /* +0x00 vtable ptr (dispatched +0x20/+0x28/+0x30/+0x38/+0x40/+0x48/+0x50 per slot) */
    float w;                 /* +0x10 size (slot8 AABB + centre) */
    float h;                 /* +0x14 size */
    uint8_t visible;         /* +0x1c gate byte (cmp je next @dfa82/dfb82/dfdd2/dfea2/dffc3) */
};
struct pw_h_ui_drag_record { /* 0x18 alloc via 0x14095ca68 @0x1401e00ca in slot8; zeroed 3 qwords @0x1401e00d9-0e0 then filled */
    void *child;             /* +0x00 = 0 fresh then overwritten by tail-store leg @0x1401e017f (ring tail [rdx]=rbx child) */
    float centre_x;          /* +0x08 = px + 0.5*w @0x1401e0129 */
    float centre_y;          /* +0x0c = py + 0.5*h @0x1401e012f */
    float half_w;            /* +0x10 = 0.5*w @0x1401e0149 */
    float half_h;            /* +0x14 = 0.5*h @0x1401e014f */
};
/* Slot-8 ring arg (rdi stack arg @0x1401dff90 [rsp+0x108] reads): {ptr@+0x00, cap@+0x08, start@+0x0c, count@+0x10} standard pw_msvc ring shape; grow via 0x1408e2260 max(2cap,0x20) -- 0x8e2260 is the shared generic ring-resize (s296-era), NOT a slot8-local helper. */
/* Project helper 0x1401e03d0 (fresh body scratch/objdump_1e03d0_s336.txt pdata self 1e03d0-1e04e8 280b/69 insns ret @0x1401e04af, E8x27; neighbour citation only): calls parent vcall+0xe0 for base pos, adds child+8/+0xc, alignment switch on child+0x18 (0/0.5/full fractions of [self+0x10/0x14] sizes). All five slots call it exactly once per visible child. */
/* GL teardown in slot4 own-bg leg (fresh): prog=[drawctx+0xa8]; for i<[prog+0x4e0]: glDisableVertexAttribArray([prog+i*16+0x468]) via GLEW [0x140cec600]; then glUseProgram(0) via GLEW [0x140ce71d0] @0x1401dfa50 -- same disable-all+useProgram(0) pattern as render_unbind_program_disable_attribs 0x140678e60 (s236/s238), now also in UI slot4. */
/* s337: settings singleton + mm_ui_element(_composite) slots 2/3/11 re-verified
   (CONFLICTS:863/:513/:514/:515/:521; bodies 0x14026cf10/0x1401df700/0x1401df7a0/
   0x1401df890/0x1401e0200; fresh vt decode: base 0x140b93570 COL 0x140bde1f0
   TD .?AUmm_ui_element@@, composite 0x140babb70 COL 0x140bd6ac8
   TD .?AUmm_ui_element_composite@@). */
struct pw_h_settings_singleton { /* static block &0x140cff680, accessed via settings_singleton_accessor @0x14026cf10 (DCLP, guard dword 0x140d02038, TLS slot4 via gs:[0x58]); init fn 0x14026cf90 (sole E8 from accessor, 1185b) zeroes head + [single+0x48..]=-1 qwords @0x14026cfeb-43-class, then 32x dword stamps via 0x1408d22a0 (body shape, semantics not walked) */
    uint8_t pad_00[0x48];
    int64_t sentinel_48;  /* +0x48 = -1 lanes @0x14026cfeb-43 fresh (eight qword lanes +0x48..+0x78 step8 recorded in dump head only) */
};
struct pw_h_ui_element_constructed_fields { /* self (rcx) after ui_element_base_ctor_chain @0x1401df700 */
    void *vtable_base;       /* +0x00 = base 0x140b93570 then restamped composite 0x140babb70 @0x1401df74b-752 */
    float pos_x;             /* +0x08 xmm1 @0x1401df713 */
    float pos_y;             /* +0x0c xmm2 @718 */
    float pos2_x;            /* +0x10 xmm3 @71d (project-helper origin; slot3 inherit target) */
    float pos2_y;            /* +0x14 stack40 @722-728 (project origin; slot3 inherit target) */
    uint32_t field_18;       /* +0x18 [rsp+0x48] dword @72d-731 */
    uint16_t visible_word;   /* +0x1c = 1 @734 (visible byte+0x1c=1, pad+0x1d=0) */
    uint8_t pad_1e;          /* +0x1e = 0 @73a */
    uint8_t pad_1f;
    uint64_t field_20;       /* +0x20 = 0 @740 (slot3 parent ptr read here) */
    float field_28;          /* +0x28 = 1.0f bits @744 */
    /* children ring at +0x30: {buckets@+0x30, cap@+0x38, head@+0x3c, count@+0x40} -- zeroed @75d-764; same ring in slots 2/3/4/5/6/7/8/11 */
    uint16_t sign_word_48;   /* +0x48 = 0 word @767 then sign bytes [+0x48]/[+0x49] from comiss vs xmm3/xmm1 @783/790 */
    uint32_t field_4a;       /* +0x4a [rsp+0x50] @76b-76f (slot4 packed colour home) */
};
/* Slot2 detach @0x1401df7a0: walk1 nulls ctx+0x188/+0x190 on child-match then vcall+0x10(child,ctx); walk2 (NO byte+0x1c gate) vcall+0x00(child,1); then free buckets when cap!=0 (zero buckets/cap/count @857-85f) else head=0 @865. 2 divs (one per walk) STAY DIV. */
struct pw_h_ui_detach_ctx { /* rdx arg to slot2 */
    uint8_t pad_00[0x188];
    void *focus_188;         /* +0x188 nulled on child match @0x1401df7ef */
    void *focus_190;         /* +0x190 nulled on child match @0x1401df7ff */
};
/* Slot11 search @0x1401e0200: FORWARD ascending (inc esi @0x1401e0314) -- distinct from slot6/7 reverse (count-1). Inside-rect gate (comiss x4 vs rectmin r14=[rsp+0xc0]/rectmax rbp=r9, child w/h [+0x10/0x14]) -> vcall+0x60(child) slot12 test al -> return child; else vcall+0x58(child slot11, rect args) test rax -> return. Project helper 0x1401e03d0 (fresh 280b/69 insns ret @0x1401e04af, E8x27) called once per visible child. 1 div STAY DIV. */
/* s338: guarded label/colour setters + editbox gamepad legs + sound-from-field + nav-maintain
   (CONFLICTS:522/:523/:524/:525/:526/:527; bodies 0x1401e0ee0/0x1401e0f70/0x1401e18e0/
   0x1401e2280/0x1401e3660/0x1401e4100; fresh vt decode: editbox_content 0x140b14050
   COL 0x140be6400 TD .?AUeditbox_content@c_ui_element_editbox@@ slot15=THIS,
   mm_ui_element_editbox 0x140b8b7b8 COL 0x140be9908 TD .?AUmm_ui_element_editbox@@ slot15=THIS). */
struct pw_h_ui_guarded_label { /* dst (rcx) shared by string-set 0x1401e0ee0 + colour-set 0x1401e0f70 */
    void *vtable_base;       /* +0x00 */
    /* +0x30 label/geometry object passed to rebuild 0x1401ba790 / 0x1401ba990 */
    uint8_t pad_30[0x28];
    void *geom_58;           /* +0x58 geometry ptr swapped by colour-set via 0x1408bce20 (0x18-stride fields +0x28/+0x38 in geom) */
    uint32_t colour_60;      /* +0x60 packed copy @0x1401e0fcd (colour-set) */
    uint8_t dirty_64;        /* +0x64 byte cleared @0x1401e0fd0 */
    /* +0x78 str16 buf ptr (string-set writes; colour-set reads for rebuild) */
    uint8_t pad_78[8];
    uint32_t str_len_80;     /* +0x80 stored len @0x1401e0f48 (string-set guard cmp vs [src+8] @0x1401e0f03) */
    /* +0x94 packed colour bytes (guard cmp x4 @0x1401e0f93-class) */
    uint32_t colour_94;
};
struct pw_h_ui_editbox_gamepad { /* editbox (rcx) for fetch 0x1401e18e0 + show 0x1401e2280 */
    uint8_t pad_00[0x30];
    uint32_t cursor_30;      /* +0x30 shown=0 @0x1401e22b8 / fetched=len @0x1401e1a4c */
    uint8_t flag_40;         /* +0x40 =1 on fetch success @0x1401e1a4f */
    uint32_t len_copy_44;    /* +0x44 <-- [+0xc0] on show @0x1401e229f/a5 */
    uint8_t pad_45[0x23];
    uint8_t active_68;       /* +0x68 show gate !=0 @0x1401e228a */
    /* str16 at +0xb8: {buf@+0xb8, len@+0xc0}; maxlen +0xcc clamp/show arg */
    void *str_buf_b8;
    uint32_t str_len_c0;
    uint32_t maxlen_cc;      /* +0xcc fetch clamp min @0x1401e1939-41 / show stack arg @0x1401e22f0 */
    uint32_t len_dc_copy;    /* +0xdc --> [+0x64] on show @0x1401e22a8 */
    uint8_t in_gamepad_e8;   /* +0xe8 fetch gate !=0 @0x1401e18ff / show gate ==0 then =1 @0x1401e2296/b1 */
};
/* Editbox ctx (rdx): byte+0x198 gates Steam show @0x1401e22bf; byte+0x199=1 set on show exit (except inactive gate bypasses ret with NO store fresh @0x1401e2294->230b); fetch requires initial byte[rdx]!=0 @0x1401e1915. Utils ctx 0x140cc5660 via IAT [0x140a97be8]=SteamInternal_ContextInit; slots +0xa8 length / +0xb0 fetch / +0xa0 show (A pins). */
/* Sound-from-field @0x1401e3660: holder temp [rsp+0x48]={ptr,ref@+8} frame object released by plain dec (sized-free 0x14095c65c sizes 8/0x10 @0x1401e36ab/b8); NO pitch/filter write after ac300 @0x1401e368d. Nav-maintain @0x1401e4100: candidates ring {buckets@[rbp-0x20], cap@[rbp-0x18], head@[rbp-0x14], count@[rbp-0x10]}; focused [navctx+0x1d8], pending [navctx+0x1f8] gated [navctx+0x1f0], collect gate byte[navctx+0x1e8], throttle stamp dword[navctx+0x4a8] vs time 0x140174e40; 4 divs STAY DIV. */
/* s339: nav render + keyboard/mouse/pointer steps + value-noise twins
   (CONFLICTS:528/:529/:530/:531/:532/:533; bodies 0x1401e4360/0x1401e5190/
   0x1401e52e0/0x1401e55d0/0x1401e6ed0/0x1401e74e0; fresh GL imports
   glDisable [0x140a97648] / glDepthMask [0x140a976f0] / glEnable [0x140a97700];
   fresh consts 1.0f [0x140bb434c], 2.0f [0x140bb4698], 0.5f [0x140bb413c],
   -0.0f sign mask [0x140bb6380], hash 43758.546875 [0x140bb4da4] +
   12.9898/78.233/137.315/7.693/6.0/15.0/10.0 fresh decodes). */
struct pw_h_navctx { /* rcx in 0x1401e4360 render + 0x1401e5190/52e0/55d0 steps (rsi/rbx homes) */
    uint8_t pad_00[0x10];
    float scale_w_10;        /* +0x10 = 2*scale or 2.0f-bits @0x1401e43a1/b3 (render); read *0.5f in steps */
    float scale_h_14;        /* +0x14 = 2.0f or 2.0/scale @0x1401e43c2/ba (render); read *0.5f in steps */
    uint8_t pad_18[0x1b0];
    void *focused_1d8;       /* +0x1d8 focused elem (1e4100 maintain + 1e55d0 store @56f2; byte+0x1d focus flag via +0x68/+0x70) */
    void *captured_1e0;      /* +0x1e0 captured elem (1e5190 forward +0xb0 @51ec / release +0x80 @522c; 1e52e0 press store @53d6) */
    uint16_t word_1e8;       /* +0x1e8 word cleared FIRST in 1e5190 @51b0 + 1e55d0 @55f4 (1e52e0 does NOT clear it) */
    uint32_t dword_1ec;      /* +0x1ec dword cleared @51bc (1e5190 first) */
    uint8_t pad_1f0[0x10];
    void *vt_200;            /* +0x200 subobj whose [rax] vcall begins render @43da/4429; +0x200 arg to both draws */
    uint8_t pad_208[0x270];
    float half_neg_478;      /* +0x478 = -0.5*scale_w @43ec (render halfs; +0x47c=-0.5*scale_w @43fe, +0x480=-0.5*scale_h @4412, +0x484=+0.5*scale_h @440a) */
    uint8_t byte_488;        /* +0x488 press-edge byte (1e52e0 gate @5363 store @536f; 1e55d0 hit-test gate @5689) */
};
/* Nav render @0x1401e4360: GL pair glDisable(0xb71)+glDepthMask(0)+glDisable(0xb44) before draws,
   glEnable(0xb71)+glDepthMask(1)+tail-jmp glEnable(0xb44) after; draws slot4 0x1401df950 then
   slot5 0x1401dfb20 with identical args (rcx=navctx, rdx=app, r8=navctx+0x50, r9=navctx+0x200,
   stack halfs). NO ret in 410B (tail-jmp exit fresh). */
/* Kbd-capture @0x1401e5190: code [rsp+0x70]==0 -> mouse step 0x1401e52e0 @5206; flag edi==1 ->
   captured vcall+0x80 + byte[captured+0x1e]=0 @5239 + [navctx+0x1e0]=0 @523d. */
/* Mouse step @0x1401e52e0 (749B 5-frag): press leg vcall+0x88 @54a0 + byte[focused+0x1e]=1 @54b2;
   release leg vcall+0x90 @5593 + byte[captured+0x1e]=0 @55a5 (null-guarded); focus flag
   byte+0x1d cleared @551b on hit-change release leg. Pointer step @0x1401e55d0 (603B):
   NO edge gate; dispatch focused vcall+0xc0 @57e3; ret=(byte+0x488!=0 && +0x1e0!=0). */
/* Value-noise twins (discriminator = sqrt/normalize legs):
   - gradient @0x1401e6ed0 (1508B): dims {sx@+0,sy@+4} + seed r9d USEd (ebp @f26);
     2x floor 9d97d8, 4x sqrt-normalize (sqrtss/9db3e4 pairs @ffd-152), 8x sin-hash
     (9dac20+9d9b34, consts 12.9898/78.233/137.315/7.693), hash*43758.546875 [0x140bb4da4],
     (2h-1) remap, falloff cubic 6.0/15.0/10.0. Sole caller frag 0x14071bcab of
     camera_freefly_update chain 0x14071b630-0x14071be81, dims {0x200,0x200} fresh.
   - plain @0x1401e74e0 (1127B): dims {sx@+0,sy@+4}; r9d/stack args spilled UNUSED @4e3-e7;
     2x floor, 8x sin-hash corners, bilinear+falloff; NO db3e4/sqrtss legs fresh.
   Do NOT merge. */
struct pw_h_noise_dims {
    int32_t sx;              /* +0x00 scale_x @0x1401e6ee8 / @0x1401e74fb */
    int32_t sy;              /* +0x04 scale_y @0x1401e6eed / @0x1401e7500 */
};
/* s340 block: finite-validate / matrix-compose / binding-collapse / debug-logger / fs-probe layouts (fresh bodies scratch/objdump_*_s340.txt). */
/* transform_finite_validate @0x1401e7ce0: const double triple at rcx (lanes +0x00/+0x08/+0x10); per lane fpclass 0x1409cc2c4 -> cmp ax,1 fail, then ucomisd self setp fail; ret 1 pass / 0 fail. Failing = zero/Inf/NaN; passing = normal+denormal. */
typedef struct pw_h_finite_triple {
    double lane0; /* +0x00 */
    double lane1; /* +0x08 */
    double lane2; /* +0x10 */
} pw_h_finite_triple;
/* matrix_compose_from_elem_mats @0x1401e7ec0: rcx=dstA (rbx), rdx=srcB (rsi), xmm2=scale (xmm6), r9=out (rdi); mat4 ops 1779c0/178570/8f2b90/17b0c0/17ae10; const rows [0x140bb54d0]=(1,0,0,0), [5520]=(0,1,0,0), [5830]=(0,0,1,0), [5d90]=(0,0,0,1); translation lanes +0x30/+0x34/+0x38 lerp. */
/* binding_script_vm_str_op_collapse @0x1401ec260: state rcx, ring rdx, out r8, flag r9b; ring elem tag 0xa immediate; str16 churn reserve/memcpy/free; shrink guard 1408e13a0 when count>0x20. */
/* c_debug_logger: FILE* @+0x10; ring @+0x18 {buf@+0x18, cap@+0x20, head@+0x24, count@+0x28, elemsize 0x10 {ptr@+0, len@+8}}; out str16 @+0x38 (slot1 dump target, seed "Last log messages:\n" @0x140b92888). vtable 0x140b99640: slot0 1eec30 append+flush (mode==3), slot1 1eedc0 dump-to-buf. */
/* fs_probe_file_open_read_close @0x1401f0220: gate rcx (rbx) { serving@+0x98, submit@+0x9c, cv@+0x50 }; path str16 rdx (rsi); wide resolve + 2x '/'->'\\' passes (cmpw 0x2f @f0320/f0360); _wfopen_s-class 1409afc4c mode L"rb" @0x140b8511c; fclose-class 1409b0454; ticket finish inc [+0x98] on both legs. */
typedef struct pw_h_fs_gate {
    uint8_t _pad50[0x50]; /* +0x00..+0x4f (cv obj @+0x50) */
    uint8_t _cv[0x48];    /* +0x50..+0x97 */
    uint32_t serving;     /* +0x98 */
    uint32_t submit;      /* +0x9c */
} pw_h_fs_gate;
/* s341 block: fs-cluster layouts (fresh bodies scratch/objdump_*_s341.txt). Ticket-gate struct reuses pw_h_fs_gate (s340); no redefinition here (would collide). */
/* list_directory_wide @0x1401f0680: gate rcx (rsi), dir str16 rdx (r14), out T48 ring r8 (r15), exclude-ext str24 r9 (r13 {ptr,len}), sort flag stack+0x20 ([rbp+0x310]), include-dirs flag stack+0x28 ([rbp+0x318]). Ring header {buf@+0x00, cap@+0x08, head@+0x0c, count@+0x10}; grow 1408e5280 max(2cap,0x20); append slot=((head-1)+count)%cap (div @0x1401f0baa, head loaded @0x1401f0ba0 dec-in-reg). */
typedef struct pw_h_dir_entry_t48 {
    pw_msvc_string path;  /* +0x00 */
    uint64_t mtime_unix;  /* +0x20 FILETIME->unix magic @0x1401f0b3b-66 */
    uint8_t attr;         /* +0x28 */
    uint8_t is_dir;       /* +0x29 */
} pw_h_dir_entry_t48; /* stride 0x30; hdr {buf@+0, cap@+8, head@+0xc, count@+0x10} */
/* write_file_copy_data @0x1401f0ee0: mgr rcx (rbp), path rdx (rsi), data r8 (rdi); temp str16 {buf@[rsp+0x20], len@[rsp+0x28]}; writer 1401f1320 flag=0. */
/* fs_write_bin_and_delete_original @0x1401f0f90: gate rcx (rsi), path rdx ([rbp-0x59]), data r8 (rdi), r9 unused fresh. Blob {md5 hdr16@+0x00 via 184de0, origlen@+0x10, payload@+0x14 deflate 17d880}; name=path+'.bin' [0x140b93020]; write flag=0 @0x1401f1184; DeleteFileW IAT [0x140a971e8] @0x1401f124f second ticket unconditional. */
typedef struct pw_h_bin_sidecar_blob {
    uint8_t md5_hdr[16];  /* +0x00 md5(payload) via 0x140184de0 */
    uint32_t orig_len;    /* +0x10 */
    uint8_t payload[];    /* +0x14 deflate stream */
} pw_h_bin_sidecar_blob;
/* write_file_at_virtual_path @0x1401f1320: gate rcx (rdi), path rdx (r15), data r8 (r14), flag r9b (r12b); flag!=0 abs / flag==0 user-base 1f43e0+concat; fopen _wfopen_s 9afc4c mode wide L"wb" [0x140b85100] hex 77006200 fresh; fwrite 9b188c 0x1000 chunks. */
/* read_entire_file_at_user_path_copy_out @0x1401f1650: mgr rcx passthrough, path rdx passthrough, out str16 r8 (rdi); temp {[rsp+0x20] buf, [rsp+0x28] len}; callee 1401f1900. */
/* read_bin_sidecar_or_original @0x1401f16f0: mgr rcx (r13), base rdx (r15), out r8 (r12); binname=base+'.bin'; binbuf {[rbp-0x38], len [rbp-0x30]}; origbuf {[rbp-0x48], len [rbp-0x40]}; hdr16 [rbp-0x18], tmp16 [rbp-0x28]; sidecar leg len>=0x14 + memcmp16 @0x1401f1800 + inflate 17dd50 @0x1401f1848; fallback leg read-orig 1401f1900 @0x1401f1861; both r9d=0 flag-0. */
/* s342 H fs-cluster tail: ticketed whole-file read + temp/user writes + tree copy + image loadflip.
   (plain C, no includes; fs gate reuse: {+0x50 CV, +0x9c submit, +0x98 serve}). */

/* tick: acquire lock 0x14095e8d0, submit [gate+0x9c]++/CV-wait 0x14095ec38(gate+0x50) until submitted==[gate+0x98],
   unlock 0x14095e8f4; finish = relock + [gate+0x98]++ + notify 0x14095ebc4 + unlock. Short turns, unlock precedes I/O. */

/* 0x1401f1900 read_entire_file_at_user_path blob out {+0x00 buf, +0x08 len} */
struct h_fs_blob { void *buf; uint32_t len; }; /* out +0/+8 pins @0x1401f1b75/78 */

/* 0x1401f1ce0 temp-workshop write: gate = arg2 rdx->rbx; arg1 rcx saved [rbp-0x59] unused for gate */
struct h_fs_temp_path { void *out_rcx; void *gate_rdx; const void *rel_r8; const void *data_r9; }; /* data {+0 buf, +8 size} @0x1401f1f14-1b */

/* 0x1401f1fa0 copy-tree stack ring (T32 collect) */
struct h_fs_t32_ring { void **buckets; uint32_t cap; uint32_t head; uint32_t count; }; /* grow 0x1408e13a0 @0x1401f26bc; push div @0x1401f26e3 */

/* 0x1401f2e60 image load out dims via *r9/*stack */
struct h_fs_image_dims { uint32_t w; uint32_t h; }; /* stores @0x1401f317d/181; flip div w @0x1401f314c */

/* 0x1401f3300 generated blob stack {+0 buf, +8 len} from 0x1401f3d50 */
struct h_fs_gen_blob { void *buf; uint32_t len; }; /* fwrite edx=1 r8d=len @0x1401f34bc/c2; free gated @0x1401f34dc */

/* s343 H fs temp/delete cluster: encoded-temp write + user-rel deletes + temp-path query.
   (plain C, no includes; fs gate reuse: {+0x50 CV, +0x9c submit, +0x98 serve}). */

/* tick: acquire lock 0x14095e8d0, submit [gate+0x9c]++/CV-wait 0x14095ec38(gate+0x50) until submitted==[gate+0x98],
   unlock 0x14095e8f4; finish = relock + [gate+0x98]++ + notify 0x14095ebc4 + unlock. Short turns, unlock precedes I/O. */

/* 0x1401f3570 encoded-temp write: gate rcx->rdi; src-desc rdx->r15 (gen via 1f3d50); rel r8->r12; out-path wstring r9->rsi (move-leg @0x1401f3653-3663) */
struct h_fs_encoded_temp_write { void *gate; const void *src_desc; const void *rel; void *out_path; }; /* blob {buf,len} stack [rsp+0x20/28] @0x1401f3613; wide wb @0x140b85100; sil ret @0x1401f3768 */

/* 0x1401f37a0 / 0x1401f3910 user-rel wrappers: convert 17b5c0 + base 1f43e0 + concat 93b400 -> joined [rsp+0x50]; copy to temp [rsp+0x28] (SSO/heap); delegate 1f3c20 (file, flag r15b) / 1f3a80 (tree) */
struct h_fs_user_rel_delete { void *mgr; const void *rel_path; uint8_t flag; }; /* file ret discarded @0x1401f38cd; tree ret ignored (void) */

/* 0x1401f3a80 gated tree-delete wrapper: pre round-trip wide->narrow 8dcc90 @0x1401f3acf + narrow->wide 17b6b0 @0x1401f3adc; in-place '\\'->'/' normalize @0x1401f3b80; delegate 1f4770 @0x1401f3bad */
struct h_fs_tree_delete_path { void *gate; void *path_str16; }; /* ret ignored; walk lives in callee 1f4770 */

/* 0x1401f3c20 gated single-path delete: flag r8b->r14b; widen 8dcc90 @0x1401f3cc3; delegate shell-delete 1f4260 @0x1401f3cd0; al preserved movzx edi,al @0x1401f3cd5 */
struct h_fs_gated_delete { void *gate; void *path_str16; uint8_t flag; }; /* bool ret @0x1401f3d1c */

/* 0x1401f3e90 get-temp-path-wide: out wstring rcx->rbx; GetTempPathW ecx=0x104 rdx=&[rsp+0x30] @0x1401f3ec7 via IAT [0x140a97158]; (ret-1)>0x103 @0x1401f3ee1 -> empty assign [0x140ae18ec] */
struct h_fs_temp_path_out { void *out_wstring; }; /* seed SSO empty @0x1401f3ecf-ed6; rax=rbx ret @0x1401f3f28 */

/* s344 H fs delete-shell/userbase/recursive-delete + circular-progress/string-table cluster:
   (plain C, no includes; fs gate reuse: {+0x50 CV, +0x9c submit, +0x98 serve} in callers only). */

/* 0x1401f4260 flag-dispatch delete: path wstring rcx->rdi; use_shell dl (test @0x1401f4287); shell leg widen 8dcc90 @0x1401f4293 + SHFILEOPSTRUCTW op=3 @0x1401f42b1 flags 0x654 @0x1401f42be via IAT [0x140a97850]; plain leg DeleteFileW IAT [0x140a971e8] @0x1401f430f */
struct h_fs_delete_shell { void *path_wstring; uint8_t use_shell; }; /* bool ret movzx bl @0x1401f4322; sole caller 1f3c20 @0x1401f3cd0 */

/* 0x1401f4350 TLS override accessor: guard [0x140d03050], static narrow str16 [0x140d04ad0] ({buf@+0,len@+8,cap@+0x10}); slow init 17b550 @0x1401f43a1 + atexit 0x140a95c10 @0x1401f43ad */
struct h_vfs_override_static { void *buf; uint32_t len; uint32_t pad; void *cap_view; }; /* len@+8 gates 1f43e0 @0x1401f4412; sole owner 1f43e0 x2 */

/* 0x1401f43e0 user-base resolve: out wstring rcx->rbx (rdx ignored); override hit -> convert 17b5c0 @0x1401f4422; miss -> SHGetFolderPathW [0x140a97860] csidl 0x801a @0x1401f4443 + concat L"\Stormworks\" [0x140b93040] len 0xc via 93b5e0 @0x1401f44e4; fail -> empty [0x140ae18ec] @0x1401f4521 */
struct h_vfs_user_base { void *out_wstring; }; /* rax=rbx ret @0x1401f4539; E8x48 binary-wide */

/* 0x1401f4770 recursive wide delete walk: gate rcx->r15 (passthrough to self-call); path wstring rdx->rdi; saved-cwd seed [rbp-0x50]; len guard (len-1)<=0x100 @0x1401f4817; pattern path+L"\*" [0x140b93030] @0x1401f4831; dir-bit only test @0x1401f487f */
struct h_fs_recursive_tree_walk { void *gate; void *path_wstring; void *saved_cwd_seed; }; /* FindFirst/Next/Close + DeleteFileW + RemoveDirectoryW + SetCurrentDirectoryW; E8x2 (wrapper + self) */

/* 0x1401f4b80 circular progress 32-seg build: holder rcx->rsi; xmm1 start-float, xmm2 sweep-float (negated xorps [0x140bb6380] @0x1401f4be8); target [[rcx+8]+0x30] @0x1401f4bff; seg verts stride 0x18 @r14+0x1c; centre from [+0x48..+0x54] *0.5 [0x140bb413c]; angle step pi [0x140bb4830]=3.14159.. *0.03125 [0x140bb3e84]; loop ebp 0..0x20 (33 trips) @0x1401f4d48 */
struct h_ui_circular_progress_holder { void *inner; float x0; float x1; float y0; float y1; uint32_t word58; }; /* +0x48/+0x4c/+0x50/+0x54 floats, +0x58 word; callers 1f4db0 (vt-slot0 [0x140b8d270]) + 27dfd0 */
struct h_ui_circular_segment_vert { float a; float b; float c; uint32_t word58; float d; float e; }; /* 0x18 stride stores @0x1401f4d20-40 (r14-4..r14+0x10) */

/* 0x1401f68e0 string-table full clear: table rcx->rbx; ring8db930(rcx+0xb0) @0x1401f68fb; six embedded legs {buf,cap,head,count} @(0x98/a0/a4/a8) (0x80/88/8c/90) (0x68/70/74/78) (0x50/58/5c/60) (0x38/40/44/48) (0x20/28/2c/30); tail 8db930(rcx+8) @0x1401f6b61 */
struct h_string_table_ring { void *buf; uint32_t cap; uint32_t head; uint32_t count; }; /* stride 0x18 (lea*3) or 0x20 (shl5) per leg; divl %cap x6; entry jmp-stub a95c40 */

/* s345 H blob-transfer / string-ring / Steam-job cluster: mode ctx + callresult job + static table.
   (plain C, no includes; holder {stream+0x10, obj+0x18, mode+0x20, flagbyte+0x24}; blob {ptr+0, len+8}). */

/* 0x1401f6ed0 blob->string: holder rcx->r14; out rdx->rdi {buf+0, len+8}; mode0 temp str16 [rsp+0x30] + convert 93c3b0 @0x1401f6f2a; mode1 slice [stream+8]-[[*stream]] @0x1401f6f40/@0x1401f6fe9 */
struct h_blob_ctx_to_string { void *blob0; uint32_t bloblen; void *pad8; void *stream; void *obj; uint32_t mode; uint8_t flagbyte; }; /* blob0+0, len+8, stream+0x10, obj+0x18, mode+0x20 */
struct h_blob_out { void *buf; uint32_t len; }; /* realloc-if-len-differs + memcpy; modes>1 no-op */

/* 0x1401f7050 string->blob: ctx rcx->rdi; src rdx->rsi {ptr+0, len+8}; mode0 append [obj+0x488]/[0x490] + tail-jmp memcpy @0x1401f70b9; mode1 ctx realloc + 0x18 wrapper {@+0=ctx,@+8=ctxbuf,@+0x10=len,@+0x14=flagbyte} @0x1401f7114-48 -> [ctx+0x10] */
struct h_blob_ctx_from_string { void *buf; uint32_t len; void *wrap; void *obj; uint32_t mode; uint8_t flagbyte; }; /* buf+0, len+8, wrap+0x10, obj+0x18, mode+0x20, flag+0x24 */

/* 0x1401f7160 string-ring copy: dst rcx->rdi, src rdx->r14; rings {buf+0,cap+8,head+0xc,count+0x10,tail+0x18 dword,tailbyte+0x1c}; elem stride 0x10 {buf+0,len+8,cap+0xc} */
struct h_str16_ring { void *buf; uint32_t cap; uint32_t head; uint32_t count; uint32_t tail18; uint8_t tail1c; };
struct h_str16_ring_elem { void *buf; uint32_t len; uint32_t cap0c; }; /* 0x10 stride, shl4 @0x1401f71b4 */

/* 0x1401f7560 UGC-query submit job: job rcx->rbx; filter rdx->r15 ring; cb r8->rdi [job]; owner r9->rsi [job+8]; subring job+0x48 (copy 1f7160 @0x1401f7589); token [job+0x38]; handle [job+0x20], self [job+0x28], handler [job+0x30]=&1f7320; type r12d ([filter+0x18]!=0?6:0) @0x1401f7595-a4 */
struct h_steam_job { void *cb; void *owner; void *ccb10; uint64_t handle20; void *self28; void *handler30; uint64_t token38; uint32_t page40; }; /* +0x00 cb, +0x08 owner, +0x10 CCB, +0x20 handle, +0x28 self, +0x30 handler, +0x38 token, +0x40 page, +0x48 subring, +0x64 tagflag */

/* 0x1401f7320 completion: job rcx->r14 (h_steam_job); result rdx->rsi {status+8==1, count+0xc}; elem stride 0x2630; GetQueryUGCResult vcall+0x28 @0x1401f73d2; ReleaseQuery vcall+0x98 @0x1401f74e8/@0x1401f7537; paginate ==0x32 via [job+0x40]++ @0x1401f7423 */
struct h_steam_job_result_elem { uint8_t opaque2630[0x2630]; }; /* ring elem stride 0x2630, imul @0x1401f73ab */

/* 0x1401f7a20 static string table get-or-init: TLS slot4 guard [0x140d02034]; table &0x140d0a900 (2723 x 0x18 elems, ctor 20efe0/dtor 1addb0); query-ring zeros 0x140d1a848..0x140d1a8a8 + str-init &0x140d1a898 @0x1401f7af2; atexit 0xa95c50 */
struct h_static_str_table_elem { void *lit; void *buf; uint32_t len; }; /* stride 0x18: {ptr+0, buf+8, len+0x10}; setter 1f7b30 neighbour */

/* s346 H string-table setter/lookup + dual-read-parse + deferred-destroy + mesh-register cluster.
   (plain C, no includes; static table &0x140d0a900 x2723 stride 0x18; mgr ring {buckets+0x18,cap+0x20,head+0x24,count+0x28}). */

/* 0x1401f7b30 setter: table rcx, idx edx movsxd, src r8; elem=rcx+idx*0x18 {[elem]=src lit @0x1401f7b4b, buf+8 via reserve 17ca10 @0x1401f7b67, len+0x10 strlen @0x1401f7b60}; tail-jmp memcpy @0x1401f7b84 */
struct h_static_str_table_elem346 { void *lit; void *buf; uint32_t len; uint32_t pad14; }; /* stride 0x18, len+1 memcpy */

/* 0x14020c2b0 dual: holder rcx->r12, ctx rdx->rbx ([rbx+8] gate), path r8->rsi, type r9d->edi; type==4 -> 1f1900 @0x14020c30e else 183bc0 @0x14020c3a4; parse doc [rbp-0x28] {buf+0,len+8 @0x1401f6ed0-shape, streamword, ...}; meta-dispatch 8f71e0 @0x14020c481 stack20=r12 */
struct h_dual_io_doc { void *buf; uint32_t len; uint32_t streamw; void *stream10; void *obj18; uint32_t mode20; uint8_t flag24; }; /* doc args at 8f71e0: rcx=&doc, rdx=filebuf, r8=stream-or-0 */

/* 0x14020e550 lookup: out rcx->rdi, id edx; slot rbx=id*24; getter 1f7a20 x3; len==0 -> 17b4a0 copy @0x14020e593 else reserve+memcpy @0x14020e5b4/c7; doneflag [rsp+0x20]=1 @0x14020e5cd */
struct h_static_str_lookup_out { void *buf; uint32_t len; }; /* out str16 shape {buf+0,len+8} */

/* 0x14020efe0 elem ctor: rcx=elem; [elem+8]=0,[elem+0x10]=0 @0x14020eff3-f6 + 17b550(elem+8) @0x14020effa; lea-registered in 95c9f8 at 1affcf/1b177c/1f7a6b */
struct h_vec24_elem346 { void *lit; void *buf; uint32_t len; }; /* 0x18 stride, ctor zero+reset (dtor 1addb0 frees buf) */

/* 0x14020f1c0 slot1: event rcx->rbx {container+8}; call [container.vt+8](container,mgr) @0x14020f1d0; null-guarded tail-jmp [container.vt+0](container,1) @0x14020f1e9; vt 0x140b83b98 slot0=210d80 slot1=THIS; next pdata 0x14020f200 separate string-builder */
struct h_event_destroy_object { void *vt; void *container; }; /* +0x08 container; slot0 0x140210d80 restamp+free0x10 */

/* 0x14020f8a0 get-or-create: mgr rcx->r15 ring {buckets+0x18,cap+0x20,head+0x24,count+0x28}; key r8->rsi {buf+0,len+8,cap+0xc}; holder r9->r12 (**holder early-out @0x14020f8c5); entry 0x58 {...+0x48 str16 key, +0x50 len}; wrapper 0x10 {entry+0,0+8} @0x14020f9a9; load_mesh 2106f0 @0x14020fa06 ignored; divs @0x14020f8f4/@0x14020f930/@0x14020fa47 */
struct h_named_mesh_mgr { uint8_t pad18[0x18]; void **buckets; uint32_t cap; uint32_t head; uint32_t count; };
struct h_named_mesh_entry { uint8_t opaque48[0x48]; void *keybuf; uint32_t keylen; uint32_t keycap; }; /* 0x58 entry: key str16 at +0x48 */
struct h_named_mesh_wrapper { void *entry; uint32_t zero8; }; /* 0x10 wrapper via 8ec660 */
/* s347 H deferred-queue / event-destroy-vt / extension-predicate / key-table cluster.
   (plain C, no includes; ring header {buckets+0,cap+8,head+0xc,count+0x10}; deferred evt 0x10 {vt+0,target+8}). */

/* 0x14020ff20 get-or-create: ring rcx->rbx, cell rdx->rdi ([cell]=container @0x14020ff6e, [cell+8]=owner rcx @0x14020ff3f); container 0x10 vt 0x140b62cf8->0x140b772e8 (+8=0) @0x14020ff52-66; event 0x10 vt 0x140bb02b0->0x140b68cf8 (+8=container) @0x14020ff86-9a; inline append grow max(2cap,0x20) 8e2260 @0x14020ffbb, div @0x14020ffd5 */
struct h_deferred_geo_cell { void *container; void *owner; };
struct h_deferred_geo_event { void *vt; void *target; }; /* vt 0x140b68cf8 slot0=210d80 slot1=twin-side; twin 20fff0 evt 0x20 */

/* 0x1402104f0 field-drain: owner rcx->r13 (registry ring owner+0x18 {+0,+8,+0xc,+0x10}, count [owner+0x28]); field rdx->r14 (**field target); holder {items+8,count+0x10,stride 0x48}, slot tests [entry+8]<=1 @0x140210596; release evt 0x10 vt 0x140bb02b0->0x140b83b98 (+8=slotptr) -> 8f4750 push ring0 @0x140210604; shift divs @0x14021067d/687, shrink 8e2260 @0x1402106ce */
struct h_deferred_registry_ring { void **buckets; uint32_t cap; uint32_t head; uint32_t count; }; /* header at owner+0x18 */
struct h_deferred_holder { uint8_t flag0; uint32_t pad4; void *items8; uint32_t count10; }; /* items stride 0x48 (first qword per slot) */

/* 0x140210d80 slot0 dtor: self rcx->rbx; restamp [self]=0x140bb02b0 @0x140210d94; dl&1 -> sized-free 0x10 via 95c65c @0x140210da1; vt homes 0x140b83b98/0x140b68cf8 slot0 (fresh qwords this session) */
struct h_event_destroy_obj347 { void *vt; void *target; }; /* 0x10 obj; slot1 20f1c0 calls container vt+8 then tail slot0 */

/* 0x140211690 hex: out rcx->rsi {buf+0,len+8}, bytes rdx->rbp, count r8 IGNORED fresh; fixed 20-byte loop @0x1402116cd, table 0x140b75ab8 '0123456789ABCDEF' fresh */
struct h_hex_out { void *buf; uint32_t len; }; /* per-nibble reserve-append 17ca10 @0x1402116fa/727 */

/* 0x140212050 extension: path rcx->rbx {buf+0,len+8} (len zeroed both exits @0x1402122e3/30a); last-dot walk 9a5050 vs '.' @0x140ae1f54 @0x1402120a0; substr 17bc40 @0x1402120c6; 12 NUL-inclusive prefix cmps .xml/.ogg/.mesh/.phys/.anim/.glslv/.glslf/.glslh/.txtr/.png/.txt/.bin */
struct h_path_str16_347 { void *buf; uint32_t len; }; /* temp substr [rbp-0x18] freed both legs; al=1/0 ret */

/* 0x140213e30 key-table init: table rcx->r14 (135 entries x 0x58, bulk-ctor 95c9f8 @0x140213e8e ctor 218880/dtor 21aca0); entry {name str16 @+0x08?, cat+0x14, lookup-str16 @+0x18, len+0x20, slotA+0x28/2c/30/34, slotB+0x38/3c, -1 pair+0x40/48, flags+0x50}; generated hotkeys 'action_hotkey_'+'%d' @0x140b11400/0x140b84bdc loop cmp 0x30 @0x140216843; singleton &0x140d07a80 getter 21abb0 */
struct h_key_table_entry { void *namebuf; uint32_t namelen; uint32_t cat14; void *str18buf; uint32_t len20; uint32_t slotA28; uint32_t slotA2c; uint32_t slotA30; uint32_t slotA34; uint32_t slotB38; uint32_t slotB3c; uint64_t m1_40; uint64_t m1_48; uint32_t flags50; }; /* stride 0x58; ctor 218880 defaults cat=5, 106/106/9/9, 49/49, -1/-1, 0x01000000 */
/* s348 H key-table getter / transform codec / blob compress / item-subserialize / chat cluster.
   (plain C, no includes; stream {cursor+8, remaining+0x10, mode@+0x14}; str16 {buf+0,len+8}). */

/* 0x14021abb0 singleton getter: guard [0x140d1a8ac], table &0x140d07a80 (135x0x58), init 213e30 @0x14021abf1, lock 95c818/unlock 95c7b8, atexit 95cce4; returns table ptr (rax) */
struct h_key_table_singleton348 { uint8_t storage_0xce80; }; /* 135-byte-stride entries below; getter only */

/* 0x14021b7f0 transform codec: stream rcx->rbx {cursor@+8, remaining@+0x10, mode@+0x14}; out rdx->rsi 0x78B (12 doubles: [0..0x58] 9 lanes, gaps +0x18/+0x38 never stored fresh, +0x60/68/70 tail); local identity seed [0x140bb5d90]={0,0,0,1} fresh @0x14021b827; wire 24B vec + 16B mat, gated >=0x18/>=0x10 */
struct h_stream_cursor { void *cursor8; uint32_t remaining10; uint8_t mode14; };
struct h_transform_block_78 { double lane00; double lane08; double lane10; double gap18; double lane20; double lane28; double lane30; double gap38; double lane40; double lane48; double lane50; double gap58; double tail60; double tail68; double tail70; }; /* 0x78: gap58/gaps never stored fresh per E pin concurred */

/* 0x14021ce40 compress / 0x14021cf70 decompress: blob pair {buf+0,len+8}; core 17d880 deflate / 17dd50 inflate; bound max(len*0x6e/100+0x80, len+len/0x7c00*5+0x85) fresh @0x14021ce73-a8; out = u32 origlen header + payload; decompress header [in] u32 trusted @0x14021cfa3, alloc(header,0x10) unchecked @0x14021cfc9 */
struct h_blob_pair348 { void *buf; uint32_t len; }; /* scratch {ptr,len} on stack in both fns */

/* 0x14021d3f0 c2s item subserialize gap leaf (NO .pdata): sub rcx->r9 {i32@+0,+4,+8, bool@+0xc, i32@+0xd unaligned, i32@+0x14, bool@+0x18} span 0x19; stream rdx mono-mode @+0x14, silent short-read skip (I32@+0 read-zero lane @0x14021d3fd) */
struct h_c2s_item_sub19b { int32_t f00; int32_t f04; int32_t f08; uint8_t bool0c; int32_t f0d; int32_t f14; uint8_t bool18; }; /* 0x19 span; bools ==1-normalized both legs */

/* 0x14021dc30 chat serialize slot0 (vt 0x140b4d678 fresh slot0=THIS, COLptr 0x140be9878): self rcx->rbx {str16 text@+0x10, str16 sender@+0x20}, stream rdx->rdi; 2x 1889c0 (call + tail-jmp), NO ret in 50B */
struct h_chat_msg348 { void *vt; uint8_t pad08[8]; void *text_buf10; uint32_t text_len18; void *sender_buf20; uint32_t sender_len28; }; /* str16 blocks at +0x10/+0x20 via helper args */
/* s349: S2C single-home exchange codecs + shared-dword codec (fresh bodies
   21dc70/21de90/21ded0/21dfe0/21e160/21e2c0). stream = {cursor@+8 (u8*),
   remaining@+0x10 (i32), mode@+0x14 (u8; 0=read, !=0=write)} -- fresh in all six.
   Per-field silent-skip on remaining<width (cascade continues), except the
   transponder tail lanes which short-RETURN. Bool lanes ==1-normalized on both
   arms (read side collapses the wire byte to 0/1 in the object). */
struct pw_h_s2c_set_popup_event_s349 { /* alloc 0x58, vt 0x140b5bc50 slot0 0x14021dc70 (TRUE .pdata 541B) */
  uint8_t _hdr[0x10]; /* +0x00 type/vt -- codec never touches */
  void *_str10_buf; uint64_t _str10_len; /* +0x10 str16 text -- net_str16_exchange 0x1401889c0 */
  uint8_t bool20; uint8_t bool21; uint8_t _pad22[6]; /* +0x20/+0x21 ==1-norm */
  void *_str28_buf; uint64_t _str28_len; /* +0x28 str16 */
  int32_t f38; int32_t f3c; int32_t f40; int32_t f44; int32_t f48; int32_t f4c; int32_t f50; /* +0x38..+0x50 */
  uint8_t _slack54[4]; /* +0x54..0x57 unwritten by codec; end +0x54 */
};
struct pw_h_s2c_peer_data_event_s349 { /* alloc 0x18, vt 0x140b7b340 slot0 0x14021ded0 (GAP) */
  uint8_t _hdr[0x10];
  uint16_t peer_u16; /* +0x10 */
  uint8_t bool12; uint8_t bool13; /* +0x12/+0x13 ==1-norm; end +0x14, slack 4B */
};
struct pw_h_s2c_door_seal_event_s349 { /* alloc 0x20, vt 0x140b64690 slot0 0x14021dfe0 (GAP) */
  uint8_t _hdr[0x10];
  int32_t f10; int32_t f14; int32_t f18; /* +0x10/+0x14/+0x18 */
  uint8_t bool1c; uint8_t bool1d; /* +0x1c/+0x1d ==1-norm; end +0x1e, slack 2B */
};
struct pw_h_s2c_magall_event_s349 { /* alloc 0x30, vt 0x140b7b2d8 slot0 0x14021e160 (GAP) */
  uint8_t _hdr[0x10];
  double dbl10; /* +0x10 (12B block with f18) */
  int32_t f18; int32_t f1c; int32_t f20; int32_t f24; /* +0x18/+0x1c/+0x20/+0x24 */
  uint8_t bool28; /* +0x28 ==1-norm; end +0x29, slack 7B. NOTE: wire order is
                     block/f1c/f20/bool28/f24 -- bool@+0x28 streams BEFORE
                     i32@+0x24 (offset order != wire order). */
};
struct pw_h_s2c_transponder_event_s349 { /* alloc 0x28, vt 0x140b8a318 slot0 0x14021e2c0 (GAP) */
  uint8_t _hdr[0x10];
  double dbl10; /* +0x10 (12B block with f18) */
  int32_t f18; int32_t f1c; int32_t f20; /* end +0x24, slack 4B. Self homed in r8
                                           (not r9 as in the other four GAP codecs). */
};
/* shared dword codec 0x14021de90 (GAP, 38 vt homes): payload i32@+0x10 only;
   end +0x14. Per-class allocs vary (0x18 typical; see F:433 for the 0x10 case). */
struct pw_h_shared_dword_packet_s349 { uint8_t _hdr[0x10]; int32_t dword10; /* +0x10 */ };
/* s350: s2c player-connected / shared-u16 / set-input-ai / repair-vehicle / shared-u16i32 / add-vehicle ctor */
struct pw_h_s2c_player_connected_event_s350 { /* alloc per F:574 wire-0x03 family, vt 0x140b6b6b8 slot0 0x14021e510 (.pdata) */
  uint8_t _hdr[0x10];
  uint16_t u16_10; /* +0x10 */
  uint8_t _str18[0x10]; /* +0x18 str16 via 0x1401889c0 (16B slot assumed per family; codec writes str16 only) */
  uint8_t bool28; uint8_t bool29; uint8_t bool2a; /* +0x28/+0x29/+0x2a ==1-norm; end +0x2b */
};
struct pw_h_shared_u16_packet_s350 { /* alloc 0x18 typical, 4 vt homes slot0 0x14021e660 (GAP) */
  uint8_t _hdr[0x10];
  uint16_t u16_10; /* +0x10; end +0x12, slack 6B at alloc 0x18 */
};
struct pw_h_s2c_set_input_ai_event_s350 { /* alloc 0x48, vt 0x140b82410 slot0-head 0x14021e760 (GAP) -> tail 0x14021ad20 */
  uint8_t _hdr[0x10];
  int32_t i32_10; /* +0x10 (head lane) */
  uint8_t block14[0x30]; /* +0x14..+0x43 tail bool block (per A/F pins, attributed) */
  uint8_t bool44; /* +0x44; end +0x45, slack 3B at alloc 0x48 */
};
struct pw_h_s2c_repair_vehicle_event_s350 { /* alloc 0x48, vt 0x140b10f90 slot0 0x14021ea40 (GAP) */
  uint8_t _hdr[0x10];
  uint16_t u16_10; /* +0x10 */
  int32_t f14; int32_t f18; int32_t f1c; int32_t f20; int32_t f24; /* +0x14..+0x27 */
  uint8_t blk28[0x18]; /* +0x28..+0x3f 24B block (movups+movsd) */
  int32_t f40; /* +0x40; end +0x44, slack 4B */
};
struct pw_h_shared_u16i32_packet_s350 { /* alloc 0x18 exact, 4 vt homes slot0 0x14021f310 (GAP) */
  uint8_t _hdr[0x10];
  uint16_t u16_10; /* +0x10 */
  int32_t i32_14; /* +0x14; end +0x18 == alloc (EXACT FIT) */
};
struct pw_h_s2c_add_vehicle_event_s350 { /* alloc 0xe0, vt 0x140b62d30 slot0-codec 0x14021fa00, ctor 0x14021f920 (.pdata) */
  uint8_t _pad[0x8];
  uint64_t wire_stamp_2b; /* +0x08 = 0x2b */
  double one10; /* +0x10 = 1.0 (movabs 0x3ff0...) */
  uint64_t zero18[2]; /* +0x18/+0x20 */
  uint64_t zero28[2]; /* +0x28/+0x30 */
  double one38; /* +0x38 = 1.0 */
  uint64_t zero40[3]; /* +0x40/+0x48/+0x50 + +0x58 (4 qwords total with next) */
  uint64_t zero58; /* +0x58 */
  double one60; /* +0x60 = 1.0 */
  uint64_t zero68[3]; /* +0x68/+0x70/+0x78 + +0x80 below */
  uint64_t zero80; /* +0x80 */
  double one88; /* +0x88 = 1.0 */
  uint8_t str90[0x10]; /* +0x90 str16 init 0x14017b550 */
  uint8_t strA0[0x10]; /* +0xa0 str16 init 0x14017b550 */
  uint64_t zeroB0[5]; /* +0xb0..+0xd7 */
  uint16_t zeroD8; /* +0xd8; ctor end +0xda */
};
/* s351: shared-two-i32 / workbench-inv / set-inv / offset-object / shared-3xi32 / add-hud-notification payloads */
struct pw_h_shared_two_i32_packet_s351 { /* 15 vt homes slot0 0x14021fde0 (GAP); codec end +0x18, alloc per home (unwalked) */
  uint8_t _hdr[0x10];
  int32_t f10; /* +0x10 */
  int32_t f14; /* +0x14; end +0x18 */
};
struct pw_h_s2c_update_workbench_inventory_event_s351 { /* alloc 0x30 per F:1145, vt 0x140b4d390 slot0 0x14021fe50 (GAP) */
  uint8_t _hdr[0x10];
  uint64_t q10; /* +0x10 */
  int32_t f18; int32_t f1c; int32_t f20; int32_t f24; int32_t f28; /* +0x18..+0x2b; end +0x2c, slack 4B */
};
struct pw_h_s2c_set_inventory_event_s351 { /* vt 0x140b57920 slot0-head 0x14021ff90 (GAP) -> tail 0x1408f80f0; alloc per A/F pins (unwalked) */
  uint8_t _hdr[0x10];
  uint8_t blob10[0x10]; /* +0x10 embedded blob ring head (tail owns lanes per F:1066 pins, attributed) */
};
struct pw_h_s2c_offset_object_event_s351 { /* alloc 0x98 EXACT per F:1169, 2 vt homes slot0 0x1402201c0 (GAP) -> tail 0x140188bb0 */
  uint8_t _hdr[0x10];
  int32_t f10; /* +0x10 (head lane) */
  uint8_t pad14[4]; /* +0x14..+0x17 */
  uint8_t matrix18[0x80]; /* +0x18..+0x97 tail 80B matrix (per F:1169 pins, attributed); end +0x98 == alloc */
};
struct pw_h_shared_three_i32_packet_s351 { /* 4 vt homes slot0 0x140220200 (GAP); codec end +0x1c, alloc per home (unwalked) */
  uint8_t _hdr[0x10];
  int32_t f10; /* +0x10 */
  int32_t f14; /* +0x14 */
  int32_t f18; /* +0x18; end +0x1c */
};
struct pw_h_s2c_add_hud_notification_event_s351 { /* alloc 0x38 per F:1056, vt 0x140bb1c38 slot0 0x1402202a0 (.pdata) */
  uint8_t _hdr[0x10];
  uint8_t str10[0x10]; /* +0x10 str16 via 0x1401889c0 */
  uint8_t str20[0x10]; /* +0x20 str16 via 0x1401889c0 */
  int32_t f30; /* +0x30; end +0x34, slack 4B */
};
/* s352: shared-transform24-bool / give-rewards / shared-single-bool / initialise-map-data pair / set-map-label payloads */
struct pw_h_shared_transform24_bool_packet_s352 { /* 2 vt homes slot0 0x1402203d0 (GAP); codec end +0x29 <= alloc 0x30 per A:975/F:870 pins */
  uint8_t _hdr[0x10];
  uint8_t block10[0x18]; /* +0x10 24B transform block (movups+movsd), guard rem>=0x18 */
  uint8_t bool28; /* +0x28 */
  uint8_t _pad29[7]; /* +0x29..+0x2f slack to alloc 0x30 */
};
struct pw_h_s2c_give_rewards_event_s352 { /* alloc 0x30 per A:1055/F:1058, vt 0x140b1c2d0 slot0 0x1402205d0 (GAP) -> tail 0x1408f8300 */
  uint8_t _hdr[0x10];
  uint8_t bool10; /* +0x10 ==1-normalized */
  uint8_t _pad11[7]; /* +0x11..+0x17 */
  uint8_t ring18[0x14]; /* +0x18 ring head (tail owns lanes per A/F pins, attributed); header to +0x2c */
};
struct pw_h_shared_single_bool_packet_s352 { /* 13 vt homes slot0 0x140220640 (GAP); codec end +0x11 <= alloc 0x18 per A/F/E/D home pins */
  uint8_t _hdr[0x10];
  uint8_t bool10; /* +0x10 ==1-normalized both arms */
  uint8_t _pad11[7]; /* +0x11..+0x17 slack to alloc 0x18 */
};
struct pw_h_map_data_elem_s352 { /* 0x90B elem, codec slot0-elem 0x1402208e0 (.pdata chain) in parent 0x140220b60 ring @event+0x10 stride 0x90 */
  uint8_t str00[0x10]; /* +0x00 str16 via 0x1401889c0 */
  uint64_t q10; /* +0x10 */
  int32_t f18; int32_t f1c; int32_t f20; /* +0x18/+0x1c/+0x20 */
  uint8_t _pad24[4];
  uint8_t sub28[0x18]; /* +0x28 sub-blob via 0x1408f84e0 (ring hdr; lanes per F:567 pins, attributed) */
  uint8_t sub40[0x18]; /* +0x40 sub-blob via 0x1408f84e0 */
  uint8_t _pad58[0x30]; /* +0x58 inner ring {buf@+0x58,cap@+0x60,head@+0x64,count@+0x68} + pad to +0x88 */
  uint8_t bool88; /* +0x88 ==1-normalized */
  uint8_t _pad89[3];
  int32_t f8c; /* +0x8c; end +0x90 == elem size per E:507/F:567 pins */
};
struct pw_h_s2c_initialise_map_data_event_s352 { /* alloc 0x40 per E:506, vt 0x140ba0aa8 slot0 0x140220b60 (.pdata) -> tail 0x1408f8820 */
  uint8_t _hdr[0x10];
  uint8_t ring10[0x18]; /* +0x10 ring {buf@+0x10,cap@+0x18,head@+0x1c,count@+0x20} stride 0x90 elems */
  uint8_t tail28[0x18]; /* +0x28 tail block via 0x1408f8820 (per E:506 pins, attributed) */
};
struct pw_h_s2c_set_map_label_event_s352 { /* vt 0x140b8aa90 slot0 0x140220d70 (.pdata self); item codec 0x140220c70 attributed */
  uint8_t _hdr[0x10];
  uint8_t ring10[0x14]; /* +0x10 ring {buf@+0x10,cap@+0x18,head@+0x1c,count@+0x20} stride 0x38 items */
};
/* s353: shared-blob-thunk / shared-two-int32-bool / set-camera-position / set-net-stats / set-peer-transform / set-animation-state payloads */
struct pw_h_shared_blob_thunk_slot_s353 { /* slot0 0x140220e70 (GAP) tails to blob 0x140188f40; slot end +0x20 == alloc per F pins */
  uint8_t _hdr[0x10];
  uint8_t blob10[0x10]; /* +0x10 {ptr@+0x10,len@+0x18} u32-prefixed via tail */
};
struct pw_h_shared_two_int32_bool_packet_s353 { /* 6 vt homes slot0 0x140221180 (GAP); codec end +0x19 <= alloc 0x20 per A/E/F pins */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10 */
  int32_t i14; /* +0x14 */
  uint8_t bool18; /* +0x18 ==1-normalized */
  uint8_t _pad19[7]; /* +0x19..+0x1f slack to alloc 0x20 */
};
struct pw_h_s2c_set_camera_position_event_s353 { /* alloc 0x2c per E/F pins, vt 0x140b05c30 slot0 0x140221250 (GAP) */
  uint8_t _hdr[0x10];
  uint8_t block10[0x0c]; /* +0x10 12B (8B+4B), guard rem>=0xc */
  uint8_t block1c[0x10]; /* +0x1c 16B (movups), guard rem>=0x10; end +0x2c */
};
struct pw_h_s2c_set_net_stats_event_s353 { /* vt 0x140b76530 slot0 0x1402212d0 (GAP) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10 */
  uint16_t w14; /* +0x14 */
  uint8_t _pad16[2];
  int32_t i18; int32_t i1c; int32_t i20; int32_t i24; int32_t i28; int32_t i2c; /* +0x18..+0x2f; end +0x30 */
};
struct pw_h_s2c_set_peer_transform_event_s353 { /* alloc 0x38 per E/F pins, vt 0x140b4b478 slot0 0x140221470 (GAP); wire order != offset order */
  uint8_t _hdr[0x10];
  uint8_t block10[0x18]; /* +0x10 24B block, guard rem>=0x18 (wire 2nd) */
  uint16_t w28; /* +0x28 u16, guard rem>=2 (wire 1st) */
  uint8_t _pad2a[2];
  int32_t i2c; /* +0x2c (wire 3rd) */
  int32_t i30; /* +0x30 (wire 4th); end +0x34 <= alloc 0x38 */
};
struct pw_h_s2c_set_animation_state_event_s353 { /* alloc 0x20 per E/F pins, vt 0x140b4c920 slot0 0x140221560 (GAP); wire order == offset order */
  uint8_t _hdr[0x10];
  uint16_t w10; /* +0x10 */
  uint16_t w12; /* +0x12 */
  uint16_t w14; /* +0x14 */
  uint8_t bool16; /* +0x16 ==1-normalized */
  uint8_t bool17; /* +0x17 ==1-normalized */
  uint8_t bool18; /* +0x18 ==1-normalized */
  uint8_t bool19; /* +0x19 ==1-normalized */
  uint8_t _pad1a[6]; /* +0x1a..+0x1f slack to alloc 0x20 */
};
/* s354: shared/single-home net-stream codec payloads discharged fresh (CONFLICTS:618-:623).
   All GAP bodies (no .pdata): stream = {uint8_t* cursor @+8; int32_t remaining @+0x10; uint8_t mode @+0x14 (0=read, !=0=write)}; obj header 0x10 (vptr+id+pad) precedes payload. */
struct pw_h_shared_i32_bool_event_s354 { /* SHARED-5 homes incl vt 0x140b1cc68 mod_file_download slot0 0x140221c20 (GAP); alloc 0x18 per A/F pins */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10 */
  uint8_t bool14; /* +0x14 ==1-normalized; end +0x15 <= alloc 0x18 */
  uint8_t _pad15[3];
};
struct pw_h_s2c_respawn_character_event_s354 { /* single-home vt 0x140ae9988 slot0 0x140221cc0 (GAP); alloc 0x30 per A/E pins; wire order u16-first */
  uint8_t _hdr[0x10];
  uint16_t w10; /* +0x10 (wire 1st) */
  uint8_t _pad12[6];
  uint8_t block18[0x18]; /* +0x18 24B (movups+movsd), guard rem>=0x18 (wire 2nd); end +0x30 == alloc 0x30 */
};
struct pw_h_shared_sync_health_event_s354 { /* SHARED-2 homes vt 0x140b73ba8 c2s + 0x140b930c0 s2c slot0 0x140222140 (GAP); alloc 0x28 per A/F pins; bit-transparent dword lanes */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10 */
  uint8_t bool14; /* +0x14 ==1-normalized */
  uint8_t _pad15[3];
  int32_t i18; int32_t i1c; int32_t i20; int32_t i24; /* +0x18..+0x27; end +0x28 == alloc 0x28 */
};
struct pw_h_s2c_add_vehicle_physics_contact_event_s354 { /* single-home vt 0x140baf030 slot0 0x1402222b0 (GAP); alloc 0x40 per F pin (exact-fit); D audio identity refuted by TD fresh */
  uint8_t _hdr[0x10];
  int32_t i10; int32_t i14; int32_t i18; /* +0x10..+0x1b */
  uint8_t block1c[0x0c]; /* +0x1c 12B (movsd +0x1c, dword +0x24), guard rem>=0xc */
  uint8_t block28[0x0c]; /* +0x28 12B (movsd +0x28, dword +0x30), guard rem>=0xc */
  int32_t i34; /* +0x34 */
  uint8_t bool38; /* +0x38 ==1-normalized (read/write short asymmetry fresh) */
  uint8_t _pad39[3];
  int32_t i3c; /* +0x3c tail; end +0x40 */
};
struct pw_h_s2c_add_vehicle_damage_event_s354 { /* single-home vt 0x140b83960 slot0 0x1402224d0 (GAP); alloc 0x30 per A/D/E/F pins; D audio identity refuted by TD fresh */
  uint8_t _hdr[0x10];
  int32_t i10; int32_t i14; /* +0x10..+0x17 */
  uint8_t block18[0x0c]; /* +0x18 12B (movsd +0x18, dword +0x20), guard rem>=0xc */
  int32_t i24; int32_t i28; /* +0x24..+0x2b */
  uint8_t bool2c; /* +0x2c ==1-normalized (write-short skips normalize fresh) */
  uint8_t bool2d; /* +0x2d ==1-normalized (read-short reaches normalize @0x1402226bd fresh); end +0x2e <= alloc 0x30 */
  uint8_t _pad2e[2];
};
struct pw_h_shared_spawn_fish_event_s354 { /* SHARED-2 homes vt 0x140b6adb0 s2c + 0x140b831e8 c2s slot0 0x1402226d0 (GAP); alloc 0x40 per A/F pins (exact-fit) */
  uint8_t _hdr[0x10];
  int32_t i10; int32_t i14; /* +0x10..+0x17 */
  uint8_t block18[0x18]; /* +0x18 24B (movups+movsd), guard rem>=0x18 */
  uint8_t block30[0x0c]; /* +0x30 12B (movsd +0x30, dword +0x38), guard rem>=0xc */
  int32_t i3c; /* +0x3c tail; end +0x40 == alloc 0x40 */
};
/* s355: shared/single-home net-stream codec payloads discharged fresh (CONFLICTS:624-:629).
   All GAP bodies (no .pdata): stream = {uint8_t* cursor @+8; int32_t remaining @+0x10; uint8_t mode @+0x14 (0=read, !=0=write)}; obj header 0x10 (vptr+id+pad) precedes payload. */
struct pw_h_shared_24b_block_event_s355 { /* SHARED-5 homes incl vt 0x140b6d710 strike_lightning slot0 0x140222db0 (GAP); alloc 0x28 per A/F pins (exact-fit) */
  uint8_t _hdr[0x10];
  uint8_t block10[0x18]; /* +0x10 24B (movups+movsd), guard rem>=0x18; end +0x28 == alloc 0x28 */
};
struct pw_h_s2c_spawn_meteor_event_s355 { /* single-home vt 0x140b79ab0 slot0 0x140222e00 (GAP); alloc 0x40 per A/F pins */
  uint8_t _hdr[0x10];
  uint8_t block10[0x18]; /* +0x10 24B (movups+movsd), guard rem>=0x18 */
  uint8_t block28[0x0c]; /* +0x28 12B (movsd +0x28, dword +0x30), guard rem>=0xc */
  int32_t i34; /* +0x34 */
  uint8_t bool38; /* +0x38 ==1-normalized (write-short skips normalize fresh); end +0x39 <= alloc 0x40 */
  uint8_t _pad39[7];
};
struct pw_h_s2c_meteor_impact_event_s355 { /* single-home vt 0x140ba07d0 slot0 0x140222f30 (GAP); alloc 0x30 per A/F pins */
  uint8_t _hdr[0x10];
  uint8_t block10[0x18]; /* +0x10 24B (movups+movsd), guard rem>=0x18 */
  int32_t i28; /* +0x28 */
  uint8_t bool2c; /* +0x2c ==1-normalized (write-short skips normalize fresh); end +0x2d <= alloc 0x30 */
  uint8_t _pad2d[3];
};
struct pw_h_s2c_spawn_volcanic_eruption_event_s355 { /* single-home vt 0x140b6e468 slot0 0x140223010 (GAP); alloc 0x18 per A/F pins (exact-fit); NAMESAKE of finding 1's c2s volcano home -- different body */
  uint8_t _hdr[0x10];
  uint64_t q10; /* +0x10 single qword, guard rem>=8; end +0x18 == alloc 0x18 */
};
struct pw_h_s2c_sync_creative_menu_settings_event_s355 { /* single-home vt 0x140b11278 slot0 0x140223050 (GAP); alloc 0x38 per A/F pins; 33 bools wire order swaps +0x21/+0x22 */
  uint8_t _hdr[0x10];
  uint8_t bools[0x21]; /* +0x10..+0x30 (33B), each ==1-normalized, wire order +0x10..+0x20,+0x22,+0x21,+0x23..+0x30; end +0x31 <= alloc 0x38 */
  uint8_t _pad31[7];
};
struct pw_h_shared_spawn_emp_event_s355 { /* SHARED-2 homes vt 0x140b72e38 c2s + 0x140ba7d70 s2c slot0 0x140223de0 (GAP); alloc 0x38 per A/F pins */
  uint8_t _hdr[0x10];
  uint8_t block10[0x18]; /* +0x10 24B (movups+movsd), guard rem>=0x18 */
  int32_t i28; int32_t i2c; int32_t i30; /* +0x28..+0x33; end +0x34 <= alloc 0x38 */
  uint8_t _pad34[4];
};
/* s356: spawn-explosion / shared vec3+i32 / set-master-data-tail / update-map-zone / add-map ctors (CONFLICTS:630-:635).
   GAP codecs (223ed0/223f90/224020): stream = {uint8_t* cursor @+8; int32_t remaining @+0x10; uint8_t mode @+0x14 (0=read, !=0=write)}; obj header 0x10 (vptr+wireid8) precedes payload. */
struct pw_h_s2c_spawn_explosion_event_s356 { /* single-home vt 0x140b879f0 slot0 0x140223ed0 (GAP); alloc 0x30 per A/F pins (exact-fit) */
  uint8_t _hdr[0x10];
  uint8_t block10[0x18]; /* +0x10 24B (movups+movsd), guard rem>=0x18 read @0x140223edc-ef / write @0x140223ef8-fb, advance @0x140223f12-17 only on taken lane */
  int32_t i28; /* +0x28, guards @0x140223f24-27/@0x140223f35-38 -> ret 0x140223f82 on short (whole remainder abandoned, no next lane) */
  int32_t i2c; /* +0x2c tail, guard @0x140223f50-53 -> ret; rets @0x140223f6e(read done)/@0x140223f82; end +0x30 == alloc 0x30 */
};
struct pw_h_shared_vec3_i32_event_s356 { /* SHARED-4 homes vt 0x140b5b310 s2c spawn_chaff + 0x140afa070 c2s spawn_meteor + 0x140b6aaa8 c2s spawn_rogue_wave + 0x140b97dd8 c2s spawn_whirlpool, slot0 0x140223f90 (GAP); alloc 0x30 per A/F pins; F s381 correction (qword=4, not s380 qword=1) concurred fresh */
  uint8_t _hdr[0x10];
  uint8_t block10[0x18]; /* +0x10 24B (movups+movsd), guards rem>=0x18 @0x140223f9c-9f/@0x140223fbb-be -> lane2 test @0x140223fde on short (cascade CONTINUES) */
  int32_t i28; /* +0x28 tail, guard rem>=4 @0x140223fde-e1 -> ret @0x140224010 on short; rets @0x140223ffc/@0x140224010; end +0x2c <= alloc 0x30 (4B slack) */
};
struct pw_h_shared_set_master_data_event_s356 { /* SHARED-2 homes vt 0x140b9dfe8 s2c set_master_data + 0x140b91850 c2s set_master_data, slot0 0x140224020 (GAP) tail-trampoline: mov rax,rdx @0x140224020 / lea rdx,[rcx+0x10] / mov rcx,rax / jmp 0x1408f89d0 @0x14022402a (15B body, no ret); pair helper 0x1408f89d0 GAP: stream-in-rcx pair codec {i32@pair+0, i32@pair+4} swapped-arg; alloc 0x18 per A/F pins (exact-fit) */
  uint8_t _hdr[0x10];
  int32_t i10; int32_t i14; /* payload @+0x10/+0x14 via helper (obj+0x10 as pair base); end +0x18 == alloc 0x18 */
};
struct pw_h_s2c_update_map_addon_zone_event_s356 { /* single-home vt 0x140b77618 slot0 0x1402241b0 (TRUE pdata 0x1402241b0-0x14022426f 191B); alloc 0x40 per A/F pins; str16 field is pw_msvc_string-shaped 0x10B at +0x28 (ptr/len/cap) */
  uint8_t _hdr[0x10];
  uint8_t block10[0x18]; /* +0x10 24B, guard cmp rem,0x18 @0x1402241ba jb skip-string @0x1402241fd (lane skipped, string lane still runs -- cascade) */
  uint8_t str28[0x10]; /* +0x28 16B str16 via helper 0x1401889c0 @0x140224204 (stream rbx->rcx, [obj+0x28]->rdx); variable wire length, no fixed end */
  int32_t i38; /* +0x38, guards @0x140224212-15/@0x140224222-25 -> ret-spill @0x140224264 (SHORT CHAIN-BREAK: skips i3c) */
  int32_t i3c; /* +0x3c tail, guard @0x14022423c-3f -> shared ret @0x140224264-26e; fixed-lane end +0x40 == alloc 0x40 (exact-fit) */
};
struct pw_h_s2c_add_map_vehicle_event_s356 { /* single-home vt 0x140b02968 slot0 codec 0x1402242f0 (ctor is 0x140224270 TRUE pdata 119B; alloc 0x68 in helper 0x1408f8d40, exact-fit codec end per F s504) */
  uint8_t _hdr[0x10]; /* +0x00 vptr 0x140b02968, +0x08 wire 0x37 */
  int32_t i10; /* +0x10 zeroed by ctor */
  uint8_t block18[0x18]; /* +0x18..+0x2f zeroed (qwords @+0x18/+0x20/+0x28) */
  uint8_t field30[8]; /* +0x30 zeroed */
  int32_t i38; /* +0x38 zeroed */
  float f3c; /* +0x3c = 1.0f (0x3f800000) ctor @0x1402242ac */
  uint16_t w40; /* +0x40 word 0 @0x1402242b3 */
  uint8_t _pad42[6];
  uint8_t str48[0x10]; /* +0x48 str16 init via 0x14017b550 @0x1402242c2 (ctor) */
  uint8_t str58[0x10]; /* +0x58 str16 init via 0x14017b550 @0x1402242d3 (ctor); end +0x68 == alloc 0x68 */
};
struct pw_h_s2c_add_map_object_event_s356 { /* single-home vt 0x140b56328 slot0 codec 0x1402244e0 (ctor is 0x140224450 TRUE pdata 133B; alloc 0x80 in helper 0x1408f8e60, exact-fit codec end per F s507) */
  uint8_t _hdr[0x10]; /* +0x00 vptr 0x140b56328, +0x08 wire 0x3a */
  uint8_t zero10_47[0x38]; /* +0x10..+0x47 zeroed qwords/dwords by ctor */
  int32_t i48; /* +0x48 = -1 ctor @0x140224492 (exchanged LAST on wire per F s507/maker note) */
  uint64_t q4c; /* +0x4c zeroed @0x140224499 */
  uint8_t _pad54[4];
  uint8_t str58[0x10]; /* +0x58 str16 init via 0x14017b550 @0x1402244a8 */
  uint8_t str68[0x10]; /* +0x68 str16 init via 0x14017b550 @0x1402244b9 */
  uint64_t q78; /* +0x78 = 0x3f800000 qword-shape (1.0f bits in low dword, high dword 0) @0x1402244bf; span +0x78..+0x7f; end +0x80 == alloc 0x80 */
};
/* s357: vehicle-body-motion / shared motion (2 homes) / grounded-motion / add-local-research / shared research (3 homes) / set-unlocked-research stub (CONFLICTS:636-:641).
   Stream = {uint8_t* cursor @+8; int32_t remaining @+0x10; uint8_t mode @+0x14 (0=read, !=0=write)}; obj header 0x10 (vptr+wireid8) precedes payload. */
struct pw_h_s2c_set_vehicle_body_motion_state_event_s357 { /* single-home vt 0x140b02468 slot0 0x140224ad0 (TRUE pdata 370B); alloc 0x28 per maker 0x1408f9240 fresh (wire 0x81) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards rem>=4 @0x140224ae9-ec/@0x140224af9-fc jb lane2-test @0x140224b13 on short (cascade) */
  int32_t i14; /* +0x14, guards @0x140224b19-1c/@0x140224b29-2c jb ring-lane @0x140224b43 on short */
  void *ring_buf; /* +0x18 grow-buffer ptr via 0x1408d41c0 @0x140224bb7; cap/head in ring header per s356 class (not re-derived) */
  int32_t /* +0x1c..+0x1f ring header (head/cap positions per s356 class; do not cite offsets beyond use) */;
  uint32_t cnt20; /* +0x20 u16 count (word at +0x20, dword zero @0x140224b70 on clear) */
  /* wire after +0x22: count x 0x30B elems via 0x140224900 (read @0x140224bda / write @0x140224c21); count==0/missing-rem uses zeroed count (read @0x140224bab); count-1>0x7fff reject @0x140224bbc-c7 */
};
struct pw_h_shared_motion_event_s357 { /* SHARED-2 homes vt 0x140b70810 s2c set_dynamic_motion_state (wire 0x82) + 0x140ba0488 s2c set_wildlife_motion_state (wire 0x84), slot0 0x140224c50 (GAP); alloc 0x40 per makers 0x1408f9400/0x1408f94f0 fresh */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guard rem>=4 @0x140224c5c-5f/@0x140224c6d-70 jb next-lane on short */
  int32_t i14; /* +0x14, guards @0x140224c8e-91/@0x140224c9f-a2 jb 24B-test @0x140224cba on short */
  uint8_t block18[0x18]; /* +0x18 24B (movups+movsd), guards rem>=0x18 @0x140224cc0-c3/@0x140224cde-e1 jb 16B-test @0x140224d06 on short */
  uint8_t block30[0x10]; /* +0x30 16B tail, guard rem>=0x10 @0x140224d06-09 jb ret @0x140224d38 BEFORE mode dispatch; end +0x40 == alloc 0x40 */
};
struct pw_h_s2c_grounded_motion_event_s357 { /* single-home vt 0x140b87118 slot0 0x140224d40 (GAP); alloc 0x58 per maker 0x1408f9470 fresh (wire 0x83) */
  uint8_t _hdr[0x10];
  int32_t i10; int32_t i14; /* prefix lanes @+0x10/+0x14 (guards @0x140224d4c-75/@0x140224d7e-a7) */
  uint8_t block18[0x18]; /* @+0x18 24B (mode @0x140224daa, guard @0x140224db0-d4) */
  uint8_t block30[0x10]; /* @+0x30 16B (mode cmp @0x140224df6 BEFORE rem guard @0x140224dfc -- unlike shared sibling) */
  int32_t i40; /* +0x40, guards @0x140224e32-35/@0x140224e43-46 jb lane5 @0x140224e5e on short */
  int32_t i44; /* +0x44, guards @0x140224e64-67/@0x140224e75-78 jb 12B-test @0x140224e90 on short */
  uint8_t tail48[0xc]; /* @+0x48 12B both-or-nothing (double @+0x48 + dword @+0x50), single rem>=0xc guard @0x140224e90-93 jb ret; end +0x54 <= alloc 0x58 (4B slack) */
};
struct pw_h_s2c_add_local_research_event_s357 { /* single-home vt 0x140b57778 slot0 0x140224ee0 (TRUE pdata 171B); alloc 0x30 per maker 0x1408f9090 fresh (wire 0x7d) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x140224ef9-fc/@0x140224f09-0c jb str16-lane @0x140224f4b on short (cascade) */
  int32_t i14; /* +0x14, reloaded-rem guard @0x140224f23-26 jb str16-lane BEFORE mode retest @0x140224f28 */
  uint8_t str18[0x10]; /* +0x18 16B str16-shaped via subcall 0x1401889c0 @0x140224f52 (unconditional, no rem-guard at site) */
  int32_t i28; /* +0x28 tail, guard cmp [rbx+0x10],4 @0x140224f57-5b jb ret @0x140224f80 BEFORE mode dispatch @0x140224f5d; fixed end +0x2c inside alloc 0x30 */
};
struct pw_h_shared_research_event_s357 { /* SHARED-3 homes vt 0x140b0dc70 s2c remove_local_research (0x7e) + 0x140b7ed00 s2c unlock_research (0x7f) + 0x140b74b40 c2s begin_research, slot0 0x140224f90 (GAP) tail-jmp str16; alloc 0x28 per s2c makers 0x1408f9100/0x1408f9170 fresh */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x140224fa1-a4/@0x140224fb1-b4 jb str16-tail @0x140224ff7 on short */
  int32_t i14; /* +0x14, reloaded-rem guard @0x140224fcd-d0 jb str16-tail BEFORE mode retest @0x140224fd2 */
  uint8_t str18[0x10]; /* +0x18 16B str16-shaped (ptr@+0x18,len@+0x20 for makers); tail-jmp @0x140224ff7-ffe (add rdx,0x18; mov rcx,r8; jmp 0x1401889c0) -- NO trailing i32 */
};
struct pw_h_s2c_set_unlocked_research_event_s357 { /* single-home vt 0x140b0dd28 slot0 0x140225010 (GAP adapter stub 15B tail-jmp 0x1408f8ad0); alloc 0x28 per maker 0x1408f91e0 fresh (wire 0x7a) */
  uint8_t _hdr[0x10];
  uint8_t ring10[0x18]; /* +0x10 embedded int ring {buf@+0x10, cap@+0x18, head@+0x1c, count@+0x20} per A:1051 pin + maker zeros @0x1408f9213-1b; wire = u16 N + N*i32 via helper (variable) */
};
/* s358: on-use-inventory-equipment / shared play-equipment-sfx (2 homes) / use-rope-hook / shared itemsub (3 homes) / set-manual-door / shared vec (3 homes) (CONFLICTS:642-:647).
   Stream = {uint8_t* cursor @+8; int32_t remaining @+0x10; uint8_t mode @+0x14 (0=read, !=0=write)}; obj header 0x10 (vptr+wireid8) precedes payload. */
struct pw_h_s2c_on_use_inventory_equipment_event_s358 { /* single-home vt 0x140b0bf28 slot0 0x140225240 (TRUE pdata 193B); alloc 0x40 per maker 0x140230020 fresh (wire 0x28) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards rem>=4 @0x140225250-53/@0x140225261-64 jb str-lane @0x1402252a6 on short (cascade) */
  int32_t i14; /* +0x14, reloaded-rem guard @0x14022527c-7f jb str-lane BEFORE mode @0x140225281 */
  uint8_t item18[0x1c]; /* +0x18 itemsub/str field via CALL 0x14021d3f0 @0x1402252aa (unconditional); span +0x18..+0x33 */
  uint8_t block34[0xc]; /* @+0x34 12B tail (double @+0x34 + dword @+0x3c), combined rem>=0xc guard @0x1402252af jb shared-ret; end +0x40 == alloc 0x40 */
};
struct pw_h_shared_play_equipment_sfx_event_s358 { /* SHARED-2 homes vt 0x140b63648 c2s play_equipment_sfx (wire 0x52) + 0x140b93350 s2c play_equipment_sfx (wire 0x29), slot0 0x140225310 (TRUE pdata 304B); alloc 0x38 per s2c maker 0x140230130 fresh */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x140225329-2c/@0x140225339-3c jb str16 @0x14022537b on short */
  int32_t i14; /* +0x14, reloaded-rem guard @0x140225353-56 jb str16 BEFORE mode @0x140225358 */
  uint8_t str18[0x10]; /* +0x18 16B str16-shaped via CALL 0x1401889c0 @0x140225382 (unconditional) */
  uint8_t b28; /* +0x28 bool (sete-normalize @0x140225387-8e; read-short normalizes, write-short rets untouched @0x1402253b5) */
  int32_t i2c; /* +0x2c layout dword (f32 bits from maker; raw i32 in codec), guards @0x1402253e3-e6/@0x1402253f3-f6 */
  int32_t i30; /* +0x30 tail layout dword, reloaded-rem guard @0x14022540d-10 jb ret BEFORE mode @0x140225412; fixed end +0x34 <= alloc 0x38 */
};
struct pw_h_s2c_use_rope_hook_event_s358 { /* single-home vt 0x140b7ec50 slot0 0x140225440 (TRUE pdata 460B); alloc 0x58 per maker 0x140230250 fresh (wire 0x22) */
  uint8_t _hdr[0x10];
  uint16_t u10; /* +0x10, guards rem>=2 @0x140225450-53/@0x140225463-66 jb lane2 @0x140225480 on short */
  int32_t i14; /* +0x14, guards @0x140225486-89/@0x140225497-9a jb lane3 @0x1402254b2 */
  int32_t i18; /* +0x18, guards @0x1402254b8-bb/@0x1402254c9-cc jb 12B @0x1402254e4 */
  uint8_t block1c[0xc]; /* @+0x1c 12B (double @+0x1c + dword @+0x24), guards rem>=0xc @0x1402254ea-ed/@0x140225506-09 */
  int32_t i28; /* +0x28, reloaded-rem guard @0x14022552c-2f jb str @0x140225556 BEFORE mode @0x140225531 */
  uint8_t item2c[0x1c]; /* +0x2c itemsub/str field via CALL 0x14021d3f0 @0x14022555a (unconditional); span +0x2c..+0x47 */
  uint8_t b48; /* +0x48 bool (sete-normalize @0x14022555f-67; write-short rets untouched @0x140225590) */
  uint8_t block4c[0xc]; /* @+0x4c 12B tail (double @+0x4c + dword @+0x54), combined rem>=0xc guard @0x1402255bd-c0; end +0x58 == alloc 0x58 */
};
struct pw_h_shared_itemsub_event_s358 { /* SHARED-3 homes vt 0x140b6b558 s2c reload_ammo_belt + 0x140b6e838 s2c load_fish (wire 0xc2) + 0x140bae8b0 s2c load_coal, slot0 0x140225610 (TRUE pdata 466B); alloc 0x50 per load_fish maker 0x1402317f0 fresh */
  uint8_t _hdr[0x10];
  uint16_t u10; /* +0x10, guards rem>=2 @0x140225620-23/@0x140225633-36 jb lane2 @0x140225650 on short */
  int32_t i14; /* +0x14, guards @0x140225656-59/@0x140225667-6a */
  int32_t i18; /* +0x18, guards @0x140225688-8b/@0x140225699-9c */
  int32_t i1c; /* +0x1c, guards @0x1402256ba-bd/@0x1402256cb-ce (dword slicing of the rope-hook 12B zone) */
  int32_t i20; /* +0x20, guards @0x1402256ec-ef/@0x1402256fd-00 */
  int32_t i24; /* +0x24, guards @0x14022571e-21/@0x14022572f-32 jb str @0x140225774 on short */
  int32_t i28; /* +0x28, reloaded-rem guard @0x14022574a-4d jb str BEFORE mode @0x14022574f */
  uint8_t item2c[0x1c]; /* +0x2c itemsub/str field via CALL 0x14021d3f0 @0x140225778 (unconditional); span +0x2c..+0x47 */
  uint8_t b48; /* +0x48 bool tail (sete-normalize @0x14022577d-85; read-taken normalizes inline @0x1402257ad-b0, write-short rets untouched @0x1402257bc); fixed end +0x49 <= alloc 0x50 */
};
struct pw_h_s2c_set_manual_door_event_s358 { /* single-home vt 0x140b823a0 slot0 0x1402257f0 (GAP); alloc 0x30 per makers 0x140230600/0x1408f9560 fresh (wire 0x92) */
  uint8_t _hdr[0x10];
  uint16_t u10; /* +0x10, guards rem>=2 @0x1402257fd-01/@0x140225811-18 jb lane2 @0x140225833 on short */
  int32_t i14; /* +0x14, guards @0x14022583c-40/@0x14022584e-52 */
  int32_t i18; /* +0x18, guards @0x140225874-78/@0x140225886-8a */
  int32_t i1c; /* +0x1c, guards @0x1402258ac-b0/@0x1402258be-c2 */
  int32_t i20; /* +0x20, guards @0x1402258e4-e8/@0x1402258f6-fa */
  int32_t i24; /* +0x24, guards @0x14022591c-20/@0x14022592e-32 jb bool1 @0x14022594e on short */
  uint8_t b28; /* +0x28 bool (sete-normalize @0x14022594e-53; write-short skips cleanup to bool2-head @0x1402259df) */
  uint8_t b29; /* +0x29 bool tail (sete-normalize on both entry paths @0x1402259ac-b1/@0x1402259df-e6; read-short reaches normalize-store @0x140225a03); end +0x2a <= alloc 0x30 */
};
struct pw_h_shared_vec_event_s358 { /* SHARED-3 homes vt 0x140b05db0 c2s spawn_coal + 0x140b61970 c2s launch_glowstick + 0x140ba36a0 s2c launch_flare (wire 0x93), slot0 0x140225a10 (GAP); alloc 0x38 per s2c makers 0x1402306f0/0x1408f95c0 fresh */
  uint8_t _hdr[0x10];
  uint8_t block10[0x18]; /* @+0x10 24B (movups+movsd), guards rem>=0x18 @0x140225a1c-1f/@0x140225a38-3b jb lane2 @0x140225a5e on short */
  uint8_t block28[0xc]; /* @+0x28 12B (double @+0x28 + dword @+0x30), guards rem>=0xc @0x140225a64-67/@0x140225a7e-81 jb tail @0x140225aa4 on short */
  int32_t i34; /* +0x34 raw-i32 tail (maker f32 bits; no float interpretation in codec), reloaded-rem guard @0x140225aa4-a7 jb ret BEFORE mode @0x140225aa9; end +0x38 == alloc 0x38 */
};
/* s359: set-vehicle-tooltip / set-vehicle-data / set-vehicle-team / shared spawn-projectile (2 homes) / spawn-impact / detonate-bomb (CONFLICTS:669-:674).
   Stream = {uint8_t* cursor @+8; int32_t remaining @+0x10; uint8_t mode @+0x14 (0=read, !=0=write)}; obj header 0x10 (vptr+wireid8) precedes payload. */
struct pw_h_s2c_set_vehicle_tooltip_event_s359 { /* single-home vt 0x140b60cc8 slot0 0x140225ae0 (GAP); alloc 0x28 per factory maker 0x1408f9670 fresh (wire 0x96) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guard rem>=4 @0x140225ae6 jb str-tail @0x140225b14 on short (copy skipped only) */
  uint8_t str18[0x10]; /* +0x18 str16-shaped via tail-jmp 0x1401889c0 @0x140225b1b (ALWAYS runs); span +0x18..+0x27; end +0x28 == alloc 0x28 */
};
struct pw_h_s2c_set_vehicle_data_event_s359 { /* single-home vt 0x140b66830 slot0 0x140225b20 (GAP); alloc 0x20 per makers 0x140230880/0x1408f96d0 fresh (wire 0x97) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards rem>=4 @0x140225b2d-31/@0x140225b42-46 jb lane2 on short (preserve-seed) */
  int32_t i14; /* +0x14, read arm xor ecx @0x140225b68 then guard @0x140225b6a-6e jb store-zero @0x140225b85 (zero-on-short) */
  uint8_t b18; /* +0x18 bool (sete-normalize @0x140225ba8-ad; read-short normalizes, write-short rets untouched @0x140225be0); end +0x19 <= alloc 0x20 */
};
struct pw_h_s2c_set_vehicle_team_event_s359 { /* single-home vt 0x140b9f9b8 slot0 0x140225c10 (GAP); alloc 0x18 per factory maker 0x1408f9730 fresh (wire 0x98) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards rem>=4 @0x140225c1d-21/@0x140225c2f-33 jb lane2 on short (preserve-seed) */
  int32_t i14; /* +0x14 tail, read xor ecx @0x140225c52 + guard @0x140225c54-58 jb store-zero @0x140225c6f; end +0x18 == alloc 0x18 */
};
struct pw_h_shared_spawn_projectile_event_s359 { /* SHARED-2 homes vt 0x140b099a0 c2s spawn_projectile (wire 0x5e) + 0x140b61d88 s2c spawn_projectile (wire 0x9d), slot0 0x140225c90 (GAP); alloc 0x50 per s2c makers 0x1402309f0/0x1408f97f0 fresh */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x140225c9c-9f/@0x140225cad-b0 jb lane2 @0x140225cc8 on short */
  int32_t i14; /* +0x14, guards @0x140225cce-d1/@0x140225cdf-e2 jb 24B @0x140225cfa on short */
  uint8_t block18[0x18]; /* @+0x18 24B (movups+movsd), guards rem>=0x18 @0x140225d00-03/@0x140225d1e-21 */
  uint8_t pair30[0xc]; /* @+0x30 12B (double @+0x30 + dword @+0x38), guards @0x140225d4c-4f/@0x140225d68-6b */
  uint8_t pair3c[0xc]; /* @+0x3c 12B (double @+0x3c + dword @+0x44), guards @0x140225d94-97/@0x140225db0-b3 jb tail @0x140225dd6 on short */
  int32_t i48; /* +0x48 raw dword, guards @0x140225ddc-df/@0x140225ded-f0 jb ret on short */
  int32_t i4c; /* +0x4c raw dword tail, reloaded-rem guard @0x140225e08-0b jb ret BEFORE mode @0x140225e0d; end +0x50 == alloc 0x50 */
};
struct pw_h_s2c_spawn_impact_event_s359 { /* single-home vt 0x140b8e370 slot0 0x140225e40 (GAP); alloc 0x68 per makers 0x140230b20/0x1408f9860 fresh (wire 0x9e) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x140225e4d-51/@0x140225e62-66 */
  int32_t i14; /* +0x14, guards @0x140225e88-8c/@0x140225e9a-9e */
  uint8_t block18[0x18]; /* @+0x18 24B, guards @0x140225ec0-c4/@0x140225edf-e3 */
  uint8_t pair30[0xc]; /* @+0x30 12B (double+i32), guards @0x140225f12-16/@0x140225f2f-33 */
  uint8_t pair3c[0xc]; /* @+0x3c 12B (double+i32), guards @0x140225f60-64/@0x140225f7d-81 */
  int32_t i48; /* +0x48 raw dword, guards @0x140225fae-b2/@0x140225fc0-c4 */
  uint8_t b4c; /* +0x4c bool (sete-normalize @0x140225fe0-e5; write-short skips to u16-head @0x140226055) */
  uint16_t pad4d; /* +0x4d pad byte before u16 lane */
  uint16_t u4e; /* +0x4e, guards rem>=2 @0x140226042-45/@0x140226055-58 */
  int32_t i50; /* +0x50, guards @0x140226078-7b/@0x140226089-8c */
  int32_t i54; /* +0x54, guards @0x1402260aa-ad/@0x1402260bb-be */
  uint8_t pair58[0xc]; /* @+0x58 12B tail (double+i32), reloaded-rem guard @0x1402260d6-d9; end +0x64 <= alloc 0x68 */
};
struct pw_h_s2c_detonate_bomb_event_s359 { /* single-home vt 0x140b591f8 slot0 0x140226120 (GAP); alloc 0x18 per factory maker 0x1408f9950 fresh (wire 0x9b) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards rem>=4 @0x14022612c-2f/@0x14022613d-40 jb lane2 @0x140226158 on short (preserve-seed) */
  uint16_t u14; /* +0x14 tail, reloaded-rem guard cmp eax,2 @0x140226158-5b jb ret BEFORE mode @0x14022615d (no-store-on-short); end +0x16 <= alloc 0x18 */
};
/* s360: play-sfx (0xa3) / pfx-play-once (0xa4) / shared vehicle-weapon-detonate+hook-fish+attach (0xa6/0x6e) / sync-creature-state (0xab) / play-creature-sfx (0xac) / set-input-buttons (0xa7) (CONFLICTS:675-:680).
   Stream = {uint8_t* cursor @+8; int32_t remaining @+0x10; uint8_t mode @+0x14 (0=read, !=0=write)}; obj header 0x10 (vptr+wireid8) precedes payload. */
struct pw_h_s2c_play_sfx_event_s360 { /* single-home vt 0x140b9f360 slot0 0x140226190 (GAP); alloc 0x48 per makers 0x140230d30/0x1408f9ab0 fresh (wire 0xa3) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards rem>=4 @0x14022619c-9f/@0x1402261ad-b0 jb 24B @0x1402261c8 on short (copy skipped only) */
  uint8_t block18[0x18]; /* @+0x18 24B (movups+movsd), guards rem>=0x18 @0x1402261ce-d1/@0x1402261ec-ef */
  int32_t i30; /* +0x30, guards @0x14022621a-1d/@0x14022622b-2e */
  int32_t i34; /* +0x34, guards @0x14022624c-4f/@0x14022625d-60 */
  int32_t i38; /* +0x38, guards @0x14022627e-81/@0x14022628f-92 */
  int32_t i3c; /* +0x3c, guards @0x1402262b0-b3/@0x1402262c1-c4 jb ret @0x14022630e */
  int32_t i40; /* +0x40 tail, reloaded-rem guard @0x1402262dc-df; end +0x44 <= alloc 0x48 (4B slack) */
};
struct pw_h_s2c_pfx_play_once_event_s360 { /* single-home vt 0x140b71540 slot0 0x140226310 (GAP); alloc 0x38 per factory maker 0x1408f9b20 fresh (wire 0xa4) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards rem>=4 @0x14022631c-1f/@0x14022632d-30 jb 24B @0x140226348 on short */
  uint8_t block18[0x18]; /* @+0x18 24B, guards rem>=0x18 @0x14022634e-51/@0x14022636c-6f */
  int32_t i30; /* +0x30, guards @0x14022639a-9d/@0x1402263ab-ae jb ret @0x1402263f8 */
  int32_t i34; /* +0x34 tail, reloaded-rem guard @0x1402263c6-c9; end +0x38 == alloc 0x38 */
};
struct pw_h_shared_vehicle_weapon_detonate_event_s360 { /* SHARED-3 homes vt 0x140b14710 s2c vehicle_weapon_detonate (wire 0xa6) + 0x140b567e8 c2s attach_to_scope + 0x140b77ce0 c2s hook_fish (wire 0x6e), slot0 0x140226400 (GAP); alloc 0x28 per s2c factory maker 0x1408f9bd0 fresh */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x14022640c-0f/@0x14022641d-20 */
  int32_t i14; /* +0x14, guards @0x14022643e-41/@0x14022644f-52 */
  int32_t i18; /* +0x18, guards @0x140226470-73/@0x140226481-84 */
  int32_t i1c; /* +0x1c, guards @0x1402264a2-a5/@0x1402264b3-b6 jb ret @0x140226500 */
  int32_t i20; /* +0x20 tail, reloaded-rem guard @0x1402264ce-d1; end +0x24 <= alloc 0x28 */
};
struct pw_h_s2c_sync_creature_state_event_s360 { /* single-home vt 0x140b608f0 slot0 0x140226510 (GAP); alloc 0x48 per makers 0x140230ef0/0x1408f9d50 fresh (wire 0xab) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x14022651c-1f/@0x14022652d-30 */
  int32_t i14; /* +0x14, guards @0x14022654e-51/@0x14022655f-62 */
  int32_t i18; /* +0x18, guards @0x140226580-83/@0x140226591-94 */
  uint8_t block20[0x18]; /* @+0x20 24B, guards rem>=0x18 @0x1402265b2-b5/@0x1402265d0-d3 */
  int32_t i38; /* +0x38, guards @0x1402265fe-601/@0x14022660f-12 */
  int32_t i3c; /* +0x3c, guards @0x140226630-33/@0x140226641-44 */
  int32_t i40; /* +0x40, guards @0x140226662-65/@0x140226673-76 jb ret @0x1402266c0 */
  int32_t i44; /* +0x44 tail, reloaded-rem guard @0x14022668e-91; end +0x48 == alloc 0x48 */
};
struct pw_h_s2c_play_creature_sfx_event_s360 { /* single-home vt 0x140b66310 slot0 0x1402266d0 (GAP); alloc 0x18 per makers 0x140231000/0x1408f9dc0 fresh (wire 0xac) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards rem>=4 @0x1402266dc-df/@0x1402266ed-f0 jb byte1 @0x140226708 on short */
  uint8_t b14; /* +0x14 byte (raw movzx copy @0x140226717-1a, NO sete-normalize fresh), guards rem>=1 */
  uint8_t b15; /* +0x15 byte tail (raw copy @0x140226749-4c), reloaded-rem guard @0x14022673a-3d; end +0x16 <= alloc 0x18 */
};
struct pw_h_s2c_set_input_buttons_event_s360 { /* single-home vt 0x140b4c9e8 slot0 0x140226770 (GAP); alloc 0x28 per factory maker 0x1408f9c30 fresh (wire 0xa7) */
  uint8_t _hdr[0x10];
  uint16_t u10; /* +0x10, guards rem>=2 @0x14022677c-7f/@0x14022678f-92 jb q18 @0x1402267ac on short */
  uint16_t pad12; /* +0x12..+0x17 pad unexchanged (recorded fresh, matches maker zero-init) */
  uint64_t q18; /* +0x18, guards rem>=8 @0x1402267b2-b5/@0x1402267c4-c7 jb ret @0x140226814 */
  uint64_t q20; /* +0x20 tail, reloaded-rem guard @0x1402267e0-e3; end +0x28 == alloc 0x28 */
};
/* s361: set-input-axis (0xa8) / set-input-move (0xa9) / shared detach+setfishing+synctree (0x6c/0xae) / update-drill-rod-constraints split head+tail (0xb0, tail 0x14021b7f0) / component-drill-rod-constraint (0xb1) / snap-rope (0xb8) (CONFLICTS:681-:686).
   Stream = {uint8_t* cursor @+8; int32_t remaining @+0x10; uint8_t mode @+0x14 (0=read, !=0=write)}; obj header 0x10 (vptr+wireid8) precedes payload. */
struct pw_h_s2c_set_input_axis_event_s361 { /* single-home vt 0x140ba83c8 slot0 0x140226820 (GAP); alloc 0x18 per factory maker 0x1408f9c90 fresh (wire 0xa8) */
  uint8_t _hdr[0x10];
  uint16_t u10; /* +0x10, guards rem>=2 @0x14022682c-2f/@0x14022683f-42 jb byte @0x14022685c on short */
  uint8_t b12; /* +0x12 raw byte @0x14022686b-6e (NO normalize fresh), guards rem>=1 @0x140226862-65/@0x140226874-77 */
  uint8_t pad13; /* +0x13 pad unexchanged */
  int32_t i14; /* +0x14 tail, reloaded-rem guard @0x14022688e-91; end +0x18 == alloc 0x18 */
};
struct pw_h_s2c_set_input_move_event_s361 { /* single-home vt 0x140b5fcc0 slot0 0x1402268d0 (GAP); alloc 0x28 per makers 0x1408f9cf0/0x14022c000 fresh (wire 0xa9) */
  uint8_t _hdr[0x10];
  uint16_t u10; /* +0x10, guards rem>=2 @0x1402268dc-df/@0x1402268ef-f2 jb q14 @0x14022690c on short */
  uint16_t pad12; /* +0x12..+0x13 pad unexchanged; qword lanes unaligned @+0x14/+0x1c (maker 2xf32x2 fill fresh) */
  uint64_t q14; /* +0x14, guards rem>=8 @0x140226912-15/@0x140226924-27 jb ret @0x140226974 */
  uint64_t q1c; /* +0x1c tail, reloaded-rem guard @0x140226940-43; end +0x24 <= alloc 0x28 (4B slack) */
};
struct pw_h_shared_i32_12b_event_s361 { /* SHARED-3 homes vt 0x140b650e0 c2s detach_from_ladder + 0x140b81778 c2s set_fishing_state (wire 0x6c) + 0x140b99678 s2c sync_tree_velocity (wire 0xae), slot0 0x140226980 (GAP); alloc 0x20 per s2c factory maker 0x1408f9e80 fresh */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards rem>=4 @0x14022698c-8f/@0x14022699d-a0 jb 12B @0x1402269b8 on short */
  uint8_t block14[0xc]; /* @+0x14 12B (movsd+dword), combined guard rem>=0xc @0x1402269b8-bb; end +0x20 == alloc 0x20 (+0x11..+0x13 pad unexchanged) */
};
struct pw_h_s2c_update_drill_head_s361 { /* single-home vt 0x140b10fd0 slot0 HEAD 0x140226a10 (GAP, tail-jmp @0x140226a4b to TRUE tail 0x14021b7f0-0x14021ba26); alloc 0x98 per makers 0x1408f9ee0/0x140231230 fresh (wire 0xb0); FULL codec wire is variable-by-tail, head-only fields below */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10 head only, combined rem>=4 test @0x140226a16-1b jb tail-setup @0x140226a44 on short (copy skipped, tail runs) */
  uint8_t sub18[0x80]; /* @+0x18 subobject exchanged by TAIL 0x14021b7f0 (24B+16B lanes in, 8x f64 stores @sub+0x60..+0x88-equiv fresh; maker seeds incl 1.0 @+0x18/+0x40/+0x68/+0x90) -- full subobject layout NOT pinned beyond tail stores this session, do not invent */
};
struct pw_h_s2c_component_drill_event_s361 { /* single-home vt 0x140b8b550 slot0 0x140226a50 (GAP); alloc 0x30 per makers 0x1408f9f90/0x140231350 fresh (wire 0xb1); TD singular 'constraint' verbatim */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards rem>=4 @0x140226a5d-61/@0x140226a6f-73 */
  int32_t i14; /* +0x14, guards @0x140226a92-96/@0x140226aa4-a8 */
  int32_t i18; /* +0x18, guards @0x140226ac7-cb/@0x140226ad9-add */
  int32_t i1c; /* +0x1c, guards @0x140226afc-b00/@0x140226b0e-b12 jb 12B @0x140226b2b */
  uint8_t block20[0xc]; /* @+0x20 12B, guards rem>=0xc @0x140226b31-35/@0x140226b4e-52 */
  uint8_t b2c; /* +0x2c bool VALUE-NORMALIZED both dirs (sete precompute @0x140226b76-7b; read normalize @0x140226b98-a5; write-short NO normalize fresh); end +0x2d <= alloc 0x30 */
};
struct pw_h_s2c_snap_rope_event_s361 { /* single-home vt 0x140b06640 slot0 0x140226bd0 (GAP); alloc 0x30 per makers 0x1408fa040/0x140231440 fresh (wire 0xb8) */
  uint8_t _hdr[0x10];
  uint16_t u10; /* +0x10, guards rem>=2 @0x140226bdd-e1/@0x140226bf1-f5 jb i14 @0x140226c10 on short */
  int32_t i14; /* +0x14, guards @0x140226c16-1a/@0x140226c28-2c */
  int32_t i18; /* +0x18, guards @0x140226c4b-4f/@0x140226c5d-61 */
  int32_t i1c; /* +0x1c, guards @0x140226c80-84/@0x140226c92-96 */
  int32_t i20; /* +0x20, guards @0x140226cb5-b9/@0x140226cc7-cb (clean decode fresh, contra F:741 boundary worry) */
  int32_t i24; /* +0x24, guards @0x140226cea-ee/@0x140226cfc-d00 jb bool @0x140226d19 */
  uint8_t b28; /* +0x28 bool VALUE-NORMALIZED both dirs (sete precompute @0x140226d19-1e; read normalize @0x140226d3b-48; write-short NO normalize fresh); end +0x29 <= alloc 0x30 */
};
/* s362: sync-rope (0xba) / create-rope (0xb9) / destroy-rope (0xbb) / shared create-net+net-release (0xbc/0xbf) / shared sync-net+sync-sail (0xbd/0xc1) / net-capture (0xbe) (CONFLICTS:687-:692).
   Stream = {uint8_t* cursor @+8; int32_t remaining @+0x10; uint8_t mode @+0x14 (0=read, !=0=write)}; obj header 0x10 (vptr+wireid8) precedes payload. */
struct pw_h_s2c_sync_rope_event_s362 { /* single-home vt 0x140b0c000 slot0 0x140226d80 (GAP); alloc 0x40 per factory maker 0x1408fa110 fresh (wire 0xba) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x140226d8c/@0x140226d9d */
  int32_t i14; /* +0x14, guards @0x140226dbe/@0x140226dcf */
  int32_t i18; /* +0x18, guards @0x140226df0/@0x140226e01 */
  int32_t i1c; /* +0x1c, guards @0x140226e22/@0x140226e33 */
  int32_t i20; /* +0x20, guards @0x140226e54/@0x140226e65 */
  int32_t i24; /* +0x24, guards @0x140226e86/@0x140226e97 */
  int32_t i28; /* +0x28, guards @0x140226eb8/@0x140226ec9 */
  int32_t i2c; /* +0x2c, guards @0x140226eea/@0x140226efb */
  int32_t i30; /* +0x30, guards @0x140226f1c/@0x140226f2d */
  int32_t i34; /* +0x34, guards @0x140226f4e/@0x140226f5f */
  int32_t i38; /* +0x38 tail, reloaded-rem guard @0x140226f7a-7d jb ret BEFORE mode @0x140226f7f; end +0x3c <= alloc 0x40 */
};
struct pw_h_s2c_create_rope_event_s362 { /* single-home vt 0x140b06fc8 slot0 0x140226fb0 (GAP); alloc 0x40 per factory maker 0x1408fa0a0 fresh (wire 0xb9) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x140226fbd/@0x140226fcf */
  int32_t i14; /* +0x14, guards @0x140226ff8/@0x14022700a */
  int32_t i18; /* +0x18, guards @0x140227030/@0x140227042 */
  int32_t i1c; /* +0x1c, guards @0x140227068/@0x14022707a */
  int32_t i20; /* +0x20, guards @0x1402270a0/@0x1402270b2 */
  int32_t i24; /* +0x24, guards @0x1402270d8/@0x1402270ea */
  int32_t i28; /* +0x28, guards @0x140227110/@0x140227122 */
  int32_t i2c; /* +0x2c, guards @0x140227148/@0x14022715a */
  int32_t i30; /* +0x30, guards @0x140227180/@0x140227192 */
  int32_t i34; /* +0x34, guards @0x1402271b8/@0x1402271ca */
  int32_t i38; /* +0x38, guards @0x1402271f0/@0x140227202 */
  uint8_t b3c; /* +0x3c bool VALUE-NORMALIZED on taken lanes (sete precompute @0x14022722b; read normalize @0x140227271-78; write-short SKIPS normalize -> @0x1402272b1 fresh) */
  uint8_t b3d; /* +0x3d bool (sete @0x14022728c; read normalize @0x1402272dc-e3; write-short SKIPS normalize -> @0x1402272ef fresh) */
  uint8_t b3e; /* +0x3e bool (sete @0x1402272f4; read normalize @0x14022733d-44; write-short RETS @0x1402273a6 WITHOUT normalize fresh) */
  uint8_t b3f; /* +0x3f bool tail (sete r8b @0x140227354; read normalize @0x14022739b-a2 ret @0x140227381; write-short RETS WITHOUT normalize fresh); end +0x40 == alloc 0x40 */
};
struct pw_h_s2c_destroy_rope_event_s362 { /* single-home vt 0x140b8a218 slot0 0x1402273b0 (GAP); alloc 0x40 per factory maker 0x1408fa180 fresh (wire 0xbb) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x1402273bd/@0x1402273cf */
  int32_t i14; /* +0x14, guards @0x1402273f2/@0x140227404 */
  int32_t i18; /* +0x18, guards @0x140227427/@0x140227439 */
  int32_t i1c; /* +0x1c, guards @0x14022745c/@0x14022746e */
  int32_t i20; /* +0x20, guards @0x140227491/@0x1402274a3 */
  int32_t i24; /* +0x24, guards @0x1402274c6/@0x1402274d8 */
  int32_t i28; /* +0x28, guards @0x1402274fb/@0x14022750d */
  int32_t i2c; /* +0x2c, guards @0x140227530/@0x140227542 */
  int32_t i30; /* +0x30, guards @0x140227565/@0x140227577 */
  int32_t i34; /* +0x34, guards @0x14022759a/@0x1402275ac */
  uint8_t b38; /* +0x38 bool VALUE-NORMALIZED both dirs (sete @0x1402275ce; read normalize @0x1402275eb-f8 ret @0x1402275fc; write-short NO normalize fresh); end +0x39 <= alloc 0x40 */
};
struct pw_h_shared_20i32_event_s362 { /* SHARED-2 homes vt 0x140b7a9a8 s2c create_net (wire 0xbc) + 0x140b77d38 s2c net_release (wire 0xbf), slot0 0x140227630 (GAP); alloc 0x60 per BOTH factory makers 0x1408fa1f0/0x1408fa380 fresh */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x14022763c/@0x14022764d-region; 20x i32 @+0x10..+0x5c step4 total (own extraction x20) */
  int32_t i14; /* +0x14 */
  int32_t i18; /* +0x18 */
  int32_t i1c; /* +0x1c */
  int32_t i20; /* +0x20 */
  int32_t i24; /* +0x24 */
  int32_t i28; /* +0x28 */
  int32_t i2c; /* +0x2c */
  int32_t i30; /* +0x30 */
  int32_t i34; /* +0x34 */
  int32_t i38; /* +0x38 */
  int32_t i3c; /* +0x3c */
  int32_t i40; /* +0x40 */
  int32_t i44; /* +0x44 */
  int32_t i48; /* +0x48 */
  int32_t i4c; /* +0x4c */
  int32_t i50; /* +0x50 */
  int32_t i54; /* +0x54 */
  int32_t i58; /* +0x58 */
  int32_t i5c; /* +0x5c tail, reloaded-rem guard @0x1402279ec-ef jb ret BEFORE mode @0x1402279f1; end +0x60 == alloc 0x60 */
};
struct pw_h_shared_24i32_event_s362 { /* SHARED-2 homes vt 0x140b17390 s2c sync_net (wire 0xbd) + 0x140b830c0 s2c sync_sail (wire 0xc1), slot0 0x140227a20 (GAP); alloc 0x70 per BOTH factory makers 0x1408fa270/0x1408fa480 fresh */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10; 24x i32 @+0x10..+0x6c step4 total (own extraction x24) */
  int32_t i14; /* +0x14 */
  int32_t i18; /* +0x18 */
  int32_t i1c; /* +0x1c */
  int32_t i20; /* +0x20 */
  int32_t i24; /* +0x24 */
  int32_t i28; /* +0x28 */
  int32_t i2c; /* +0x2c */
  int32_t i30; /* +0x30 */
  int32_t i34; /* +0x34 */
  int32_t i38; /* +0x38 */
  int32_t i3c; /* +0x3c */
  int32_t i40; /* +0x40 */
  int32_t i44; /* +0x44 */
  int32_t i48; /* +0x48 */
  int32_t i4c; /* +0x4c */
  int32_t i50; /* +0x50 */
  int32_t i54; /* +0x54 */
  int32_t i58; /* +0x58 */
  int32_t i5c; /* +0x5c */
  int32_t i60; /* +0x60 */
  int32_t i64; /* +0x64 */
  int32_t i68; /* +0x68 */
  int32_t i6c; /* +0x6c tail, reloaded-rem guard @0x140227ea4-a7 jb ret BEFORE mode @0x140227ea9; end +0x70 == alloc 0x70 */
};
struct pw_h_s2c_net_capture_event_s362 { /* single-home vt 0x140b79820 slot0 0x140227ee0 (GAP); alloc 0x90 per factory maker 0x1408fa2f0 fresh (wire 0xbe); mat3-role subobject @+0x6c init via 0x140176860 in maker */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10, guards @0x140227eec/@0x140227efd; 21x i32 @+0x10..+0x60 step4 total (own extraction x21; E:1097 20x figure REFUTED fresh -- see SYMBOLS line) */
  int32_t i14; /* +0x14 */
  int32_t i18; /* +0x18 */
  int32_t i1c; /* +0x1c */
  int32_t i20; /* +0x20 */
  int32_t i24; /* +0x24 */
  int32_t i28; /* +0x28 */
  int32_t i2c; /* +0x2c */
  int32_t i30; /* +0x30 */
  int32_t i34; /* +0x34 */
  int32_t i38; /* +0x38 */
  int32_t i3c; /* +0x3c */
  int32_t i40; /* +0x40 */
  int32_t i44; /* +0x44 */
  int32_t i48; /* +0x48 */
  int32_t i4c; /* +0x4c */
  int32_t i50; /* +0x50 */
  int32_t i54; /* +0x54 */
  int32_t i58; /* +0x58 */
  int32_t i5c; /* +0x5c (20th i32 lane, store @0x1402282ad) */
  int32_t i60; /* +0x60 (21st i32 lane, store @0x1402282df) */
  uint64_t q64; /* +0x64, guards rem>=8 @0x140228306/@0x140228318; store @0x140228312 */
  uint8_t block6c[0x24]; /* @+0x6c 36B (movups+movups+dword @+0x8c), combined guard rem>=0x24 @0x140228334-37 jb ret BEFORE mode @0x140228339; end +0x90 == alloc 0x90 */
};
/* s363 block: s2c wire codecs 0xc0/0xb4/0xb5+0x6b-shared/0xc3/0xc4 + ring dispatcher (0x1402283a0/7d0/8e0/9a0/b30/c00).
   Layouts from fresh objdumps scratch/objdump_{2283a0,2287d0,2288e0,2289a0,228b30,228c00_head,228c00_tail,188b50}_s363.txt
   + factory makers scratch/objdump_{8fa400,8fa5b0,8fa640,8fa720,8fa780}_s363.txt (alloc/stamp/vt pins only). */
struct pw_h_s2c_create_sail_event_s363 { /* single-home vt 0x140b9fc68 slot0 0x1402283a0 (GAP); alloc 0x68 per factory maker 0x1408fa400 fresh (wire 0xc0) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10; 21x i32 @+0x10..+0x60 step4 (own extraction x21 stores @0x1402283b7..0x14022879f; tail @+0x60 reloaded-rem guard @0x14022878e before mode @0x140228793) */
  int32_t i14; /* +0x14 */
  int32_t i18; /* +0x18 */
  int32_t i1c; /* +0x1c */
  int32_t i20; /* +0x20 */
  int32_t i24; /* +0x24 */
  int32_t i28; /* +0x28 */
  int32_t i2c; /* +0x2c */
  int32_t i30; /* +0x30 */
  int32_t i34; /* +0x34 */
  int32_t i38; /* +0x38 */
  int32_t i3c; /* +0x3c */
  int32_t i40; /* +0x40 */
  int32_t i44; /* +0x44 */
  int32_t i48; /* +0x48 */
  int32_t i4c; /* +0x4c */
  int32_t i50; /* +0x50 */
  int32_t i54; /* +0x54 */
  int32_t i58; /* +0x58 */
  int32_t i5c; /* +0x5c (20th lane) */
  int32_t i60; /* +0x60 (21st lane, tail); end +0x64 <= alloc 0x68 */
};
struct pw_h_s2c_hook_fish_event_s363 { /* single-home vt 0x140ba4b90 slot0 0x1402287d0 (GAP, ret-less tail-jmp); alloc 0x68 per factory maker 0x1408fa5b0 fresh (wire 0xb4); 64B block via tail-jmp 0x140188b50 */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10; 5x i32 @+0x10/+0x14/+0x18/+0x1c/+0x20 (stores @0x1402287ec/81f/852/885/8b8; lane5 @+0x20 reloaded-rem guard @0x1402288a6-a9 before mode @0x1402288ab) */
  int32_t i14; /* +0x14 */
  int32_t i18; /* +0x18 */
  int32_t i1c; /* +0x1c */
  int32_t i20; /* +0x20 */
  uint8_t block24[0x40]; /* @+0x24 64B (add rdx,0x24 @0x1402288d0 + jmp 0x140188b50; helper: rem>=0x40 else silent no-op, 4x movups both dirs); end +0x64 <= alloc 0x68 */
};
struct pw_h_net_stream_exchange_2i32_12b_shared_s363 { /* SHARED 2-home codec: s2c set_fishing_state vt 0x140b627b0 + c2s spawn_drill_rod_storage vt 0x140b9bab0, slot0 0x1402288e0 (GAP); alloc 0x28 per s2c factory maker 0x1408fa640 fresh (wire 0xb5; c2s factory counterpart pins only) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10 (rem>=4 guarded) */
  int32_t i14; /* +0x14 (rem>=4 guarded) */
  uint8_t block18[0x0c]; /* @+0x18 12B {qword @+0x18 (movsd), dword @+0x20}: combined guard rem>=0xc @0x14022894a-4d jb ret BEFORE mode @0x14022894f; end +0x24 <= alloc 0x28 */
};
struct pw_h_s2c_generate_fish_event_s363 { /* single-home vt 0x140b66370 slot0 0x1402289a0 (GAP); alloc 0x30 per factory maker 0x1408fa720 fresh (wire 0xc3) */
  uint8_t _hdr[0x10];
  uint16_t u10; /* +0x10 (rem>=2 guarded, store word @0x1402289ba) */
  uint8_t _pad12[2]; /* +0x12 (alignment; not exchanged) */
  int32_t i14; /* +0x14; 5x i32 @+0x14..+0x24 (stores @0x1402289f2/a27/a5c/a91/ac6) */
  int32_t i18; /* +0x18 */
  int32_t i1c; /* +0x1c */
  int32_t i20; /* +0x20 */
  int32_t i24; /* +0x24 */
  int32_t i28; /* +0x28 (read-zero tail: xor ecx,ecx @0x140228aef before guard @0x140228af1; short-stream leaves 0); end +0x2c <= alloc 0x30 */
};
struct pw_h_s2c_set_char_orient_event_s363 { /* single-home vt 0x140b09de8 slot0 0x140228b30 (GAP); alloc 0x20 per factory maker 0x1408fa780 fresh (wire 0xc4) */
  uint8_t _hdr[0x10];
  int32_t i10; /* +0x10 (rem>=4 guarded) */
  uint64_t q14; /* +0x14 (rem>=8 guarded, store @0x140228b7f) */
  uint8_t bool1c; /* +0x1c sete-normalized 0/1 (precompute @0x140228ba3-a8); end +0x1d <= alloc 0x20 */
  uint8_t _pad1d[3]; /* +0x1d (tail slack, never exchanged) */
};
struct pw_h_network_event_ring_s363 { /* ring arg of network_event_ring_serialize 0x140228c00 (TRUE pdata 10964B); stream arg {cursor@+8, remaining@+0x10, mode@+0x14} */
  void *buf; /* +0x00 (elem ptr array) */
  uint32_t cap; /* +0x08 (divisor in div-index @0x140228c62 / append-div @0x140228ded) */
  uint32_t head; /* +0x0c */
  uint32_t count; /* +0x10 */
};
/* s364 block: s2c makers (chat 0x30/wire1, update_peer 0x18/0x8e, voice 0x50/2, set_input 0x60/7, set_input_axis 0x18/0xa8, use_interactable 0x20/0x16) --
   fresh bodies scratch/objdump_{22b6e0,22ba90,22bbe0,22bd10,22bf30,22c0d0}_s364.txt (TRUE-.pdata self ranges, full bodies read)
   + factory stubs scratch/objdump_factory_*_s364.txt (alloc/stamp/vt pins only) + vt COL/TD decodes this session. */
struct pw_h_s2c_chat_message_maker_s364 { /* maker 0x14022b6e0 (E8x13), codec slot0 0x14021dc30 vt 0x140b4d678; alloc 0x30 exact-fit */
  uint64_t subtype; /* +0x08 = 1 (wire); header [obj+0x00]=vt */
  uint8_t _hdr00[8];
  uint64_t str_r8_ptr; /* +0x10 str16 copy of r8-arg (text/sender naming per-arg NOT asserted -- body order only) */
  uint32_t str_r8_len; /* +0x18 */
  uint64_t str_rdx_ptr; /* +0x20 str16 copy of rdx-arg */
  uint32_t str_rdx_len; /* +0x28 */
};
struct pw_h_s2c_update_peer_data_maker_s364 { /* maker 0x14022ba90 (E8x4), codec slot0 0x14021ded0 vt 0x140b7b340; alloc 0x18, wire 0x8e, end +0x14 */
  uint8_t _hdr[0x10];
  uint16_t peer_id; /* +0x10 (u16 from edx) */
  uint8_t flag_r8b; /* +0x12 */
  uint8_t flag_r9b; /* +0x13 */
};
struct pw_h_s2c_voice_message_maker_s364 { /* maker 0x14022bbe0 (E8x3), codec slot0 0x14021e380 vt 0x140b51ac0; alloc 0x50, wire 2, end +0x4d */
  uint8_t _hdr[0x10];
  uint8_t blob[0x10]; /* +0x10 str16 blob (assign 0x14017b3c0 from rdx at +0x10) */
  uint8_t _o18[8];
  uint32_t a8d; /* +0x30 (from r8d) */
  uint32_t a9d; /* +0x34 (from r9d) */
  float f38; /* +0x38 (stack [rsp+0x70]) */
  uint32_t trip3c; /* +0x3c (from ptr-arg [rcx]) */
  uint32_t trip40; /* +0x40 (from ptr-arg [rcx+4]) */
  uint32_t trip44; /* +0x44 (from ptr-arg [rcx+8]) */
  float f48; /* +0x48 (stack [rsp+0x80]) */
  uint8_t b4c; /* +0x4c (stack byte [rsp+0x88]) */
};
struct pw_h_s2c_set_input_maker_s364 { /* maker 0x14022bd10 (E8x1), codec slot0 0x14021e720 vt 0x140b07dc0; alloc 0x60, wire 7, end +0x5d */
  uint8_t _hdr[0x10];
  uint16_t peer_id; /* +0x10 (u16 from edx) */
  uint8_t payload18[0x48]; /* +0x18..+0x5f: movups 16B + 12xi32 + 5xbool verbatim from inputblock r8 (src +0x00..+0x44 = 69B copied) */
};
struct pw_h_s2c_set_input_axis_maker_s364 { /* maker 0x14022bf30 (E8x1), codec slot0 0x140226820 vt 0x140ba83c8; alloc 0x18 EXACT-FIT, wire 0xa8 */
  uint8_t _hdr[0x10];
  uint16_t peer_id; /* +0x10 (u16 from edx) */
  uint8_t axis; /* +0x12 (byte from r8b) */
  uint8_t _pad13;
  float val; /* +0x14 (from xmm3 f32) */
};
struct pw_h_s2c_use_interactable_maker_s364 { /* maker 0x14022c0d0 (E8x1), codec slot0 0x14021e7a0 vt 0x140b8ca90; alloc 0x20, wire 0x16, end +0x19 */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx) */
  int32_t interactable_id; /* +0x14 (from r8d) */
  uint8_t flag; /* +0x18 (from r9b) */
};
/* s365 block: s2c makers (pickup_movable 0x28/0x17, set_throwing 0x18/0x18, repair_vehicle 0x48/0x19, use_vehicle_button 0x40/0x1a, button_float 0x30/0x1b, tank_level 0x30/0x1c, hopper_level 0x30/0x1d, gun 0x30/0x1f; battery 0x30/0x1e sibling walked for context, not commissioned) --
   fresh bodies scratch/objdump_{22c190,22c270,22c320,22c430,22c540,22c630,22c720,22c900,22c820}_s365.txt (TRUE-.pdata self ranges, full bodies read)
   + ring stubs scratch/objdump_factory_wire{17,18,19,1a,1b,1c,1d,1e,1f}_*_s365.txt (alloc/stamp/vt pins only) + vt COL/TD decodes this session. */
struct pw_h_s2c_pickup_movable_maker_s365 { /* maker 0x14022c190 (E8x1), codec slot0 0x14021e870 vt 0x140b93070; alloc 0x28 EXACT-FIT, wire 0x17, end +0x28 */
  uint8_t _hdr[0x10];
  int32_t object_id; /* +0x10 (from edx verbatim, NOT sender) */
  int32_t item_id; /* +0x14 (from r8d) */
  uint8_t flag; /* +0x18 (from r9b) */
  uint8_t _pad19[3];
  int32_t blk1c; /* +0x1c (stack20 ptr [rcx]) */
  int32_t blk20; /* +0x20 (stack20 ptr [rcx+4]) */
  int32_t blk24; /* +0x24 (stack20 ptr [rcx+8]) */
};
struct pw_h_s2c_set_throwing_maker_s365 { /* maker 0x14022c270 (E8x1), codec slot0 0x14021e9a0 vt 0x140b7b300; alloc 0x18, wire 0x18, end +0x13 */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx) */
  uint8_t val; /* +0x12 (byte from r8b) */
  uint8_t _pad13[5];
};
struct pw_h_s2c_repair_vehicle_maker_s365 { /* maker 0x14022c320 (E8x1), codec slot0 0x14021ea40 vt 0x140b10f90; alloc 0x48, wire 0x19, end +0x44 */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx) */
  uint8_t _pad12[2];
  int32_t f14; /* +0x14 (from r8d) */
  int32_t f18; /* +0x18 (from r9d) */
  double pair1c; /* +0x1c (pair stack20 movsd) */
  int32_t pair24; /* +0x24 (pair stack20 dword) */
  uint64_t blk28; /* +0x28 (blk stack28 qword0) */
  uint64_t blk30; /* +0x30 (blk stack28 qword1) */
  uint64_t blk38; /* +0x38 (blk stack28 qword2) */
  int32_t f40; /* +0x40 (stack30 dword) */
};
struct pw_h_s2c_use_vehicle_button_maker_s365 { /* maker 0x14022c430 (E8x1), codec slot0 0x14021ec00 vt 0x140b8bd00; alloc 0x40, wire 0x1a, end +0x39 */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx) */
  uint8_t _pad12[2];
  int32_t f14; /* +0x14 (from r8d) */
  int32_t f18; /* +0x18 (from r9d) */
  double pair1c; /* +0x1c (pair stack20 movsd) */
  int32_t pair24; /* +0x24 (pair stack20 dword) */
  uint8_t bool28; /* +0x28 (stack30 byte) */
  uint8_t _pad29[3];
  int32_t trip2c; /* +0x2c (triple stack28 dword0) */
  int32_t trip30; /* +0x30 (triple stack28 dword1) */
  int32_t trip34; /* +0x34 (triple stack28 dword2) */
  uint8_t bool38; /* +0x38 (stack38 byte) */
};
struct pw_h_s2c_button_float_maker_s365 { /* maker 0x14022c540 (E8x4), codec slot0 0x14021ee90 SHARED-4 vt 0x140b01550; alloc 0x30 EXACT-FIT, wire 0x1b */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx; callers pass 0xffff sentinel fresh) */
  uint8_t _pad12[2];
  int32_t key; /* +0x14 (from r8d) */
  int32_t index; /* +0x18 (from r9d) */
  double pair1c; /* +0x1c (pair stack60 movsd) */
  int32_t pair24; /* +0x24 (pair stack60 dword) */
  float f28; /* +0x28 (movss stack68) */
  int32_t stack2c; /* +0x2c (stack70 dword) */
};
struct pw_h_s2c_tank_level_maker_s365 { /* maker 0x14022c630 (E8x2), codec slot0 0x14021ee90 SHARED-4 vt 0x140b0f818; alloc 0x30 EXACT-FIT, wire 0x1c */
  uint8_t _hdr[0x10];
  uint16_t sentinel; /* +0x10 = 0xffff imm (edx ignored) */
  uint8_t _pad12[2];
  int32_t key; /* +0x14 (from r8d) */
  int32_t index; /* +0x18 (from r9d) */
  double pair1c; /* +0x1c (pair stack50 movsd) */
  int32_t pair24; /* +0x24 (pair stack50 dword) */
  float f28; /* +0x28 (RAW movss stack58) */
  int32_t stack2c; /* +0x2c (stack60 dword) */
};
struct pw_h_s2c_hopper_level_maker_s365 { /* maker 0x14022c720 (E8x26), codec slot0 0x14021ee90 SHARED-4 vt 0x140af12b8; alloc 0x30 EXACT-FIT, wire 0x1d */
  uint8_t _hdr[0x10];
  uint16_t sentinel; /* +0x10 = 0xffff imm (edx ignored) */
  uint8_t _pad12[2];
  int32_t key; /* +0x14 (from r8d) */
  int32_t index; /* +0x18 (from r9d) */
  double pair1c; /* +0x1c (pair stack50 movsd) */
  int32_t pair24; /* +0x24 (pair stack50 dword) */
  float f28; /* +0x28 (cvtsi2ss of stack58 int -- CONVERT, distinguishes vs tank raw movss) */
  int32_t stack2c; /* +0x2c (stack60 dword) */
};
struct pw_h_s2c_gun_maker_s365 { /* maker 0x14022c900 (E8x2), codec slot0 0x14021f030 SHARED-2 vt 0x140af7b70; alloc 0x30, wire 0x1f, end +0x2c (no +0x2c store) */
  uint8_t _hdr[0x10];
  uint16_t sentinel; /* +0x10 = 0xffff imm (edx ignored) */
  uint8_t _pad12[2];
  int32_t key; /* +0x14 (from r8d) */
  int32_t index; /* +0x18 (from r9d) */
  double pair1c; /* +0x1c (pair stack50 movsd) */
  int32_t pair24; /* +0x24 (pair stack50 dword) */
  uint32_t raw28; /* +0x28 (RAW dword stack58 -- no movss/cvt) */
};
struct pw_h_s2c_battery_level_maker_s365 { /* sibling context only (NOT commissioned s365): maker 0x14022c820 (E8x2), codec slot0 0x14021f030 SHARED-2 vt 0x140afd110; alloc 0x30, wire 0x1e, NO +0x2c store fresh */
  uint8_t _hdr[0x10];
  uint16_t sentinel; /* +0x10 = 0xffff imm */
  uint8_t _pad12[2];
  int32_t key; /* +0x14 (from r8d) */
  int32_t index; /* +0x18 (from r9d) */
  double pair1c; /* +0x1c (pair stack50 movsd) */
  int32_t pair24; /* +0x24 (pair stack50 dword) */
  float f28; /* +0x28 (RAW movss stack58) */
};
/* s366 block: s2c attach/detach makers (attach_seat 0x30/0x14, detach_seat 0x18/0x15, detach_ladder 0x28/0x10, attach_scope 0x28/0x12, detach_scope 0x18/0x13, attach_character 0x20/0x0e) --
   fresh bodies scratch/objdump_{22c9e0,22cac0,22cb70,22cc40,22cd20,22cdc0}_s366.txt (TRUE-.pdata self ranges, full bodies read)
   + ring stubs scratch/objdump_factory_wire{0e,10,12,13,14,15}_*_s366.txt (alloc/stamp/vt pins only) + vt COL/TD decodes this session (scratch/vt_s366.txt). */
struct pw_h_s2c_attach_seat_maker_s366 { /* maker 0x14022c9e0 (E8x1), codec slot0 0x14021f1a0 single-home vt 0x140b83910; alloc 0x30, wire 0x14, end +0x2c (4B tail unwritten) */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx) */
  uint8_t _pad12[2];
  int32_t f14; /* +0x14 (from r8d) */
  int32_t f18; /* +0x18 (from r9d) */
  int32_t stack20_1c; /* +0x1c (stack20 dword [rsp+0x60]) */
  double pair20; /* +0x20 (pair stack28 movsd) */
  int32_t pair28; /* +0x28 (pair stack28 dword [rax+8]; NO separate +0x28 zero -- tail store only) */
};
struct pw_h_s2c_detach_seat_maker_s366 { /* maker 0x14022cac0 (E8x1), codec slot0 0x14021f310 SHARED-4 vt 0x140b80988; alloc 0x18 EXACT-FIT, wire 0x15 */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx) */
  uint8_t _pad12[2];
  int32_t f14; /* +0x14 (from r8d) */
};
struct pw_h_s2c_detach_ladder_maker_s366 { /* maker 0x14022cb70 (E8x1), codec slot0 0x14021f3b0 single-home vt 0x140b924b0; alloc 0x28, wire 0x10, end +0x24 */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx) */
  uint8_t _pad12[2];
  int32_t f14; /* +0x14 (from r8d) */
  int32_t trip18; /* +0x18 (r9 triple dword0 [rsi]) */
  int32_t trip1c; /* +0x1c (r9 triple dword1 [rsi+4]) */
  int32_t trip20; /* +0x20 (r9 triple dword2 [rsi+8]) */
};
struct pw_h_s2c_attach_scope_maker_s366 { /* maker 0x14022cc40 (E8x1), codec slot0 0x14021f730 single-home vt 0x140b06a88; alloc 0x28 EXACT-FIT, wire 0x12 */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx) */
  uint8_t _pad12[2];
  int32_t f14; /* +0x14 (from r8d) */
  int32_t f18; /* +0x18 (from r9d) */
  double pair1c; /* +0x1c (pair stack20 movsd) */
  int32_t pair24; /* +0x24 (pair stack20 dword [rax+8]) */
};
struct pw_h_s2c_detach_scope_maker_s366 { /* maker 0x14022cd20 (E8x1), codec slot0 0x14021e660 SHARED-4 vt 0x140b961e0; alloc 0x18, wire 0x13, end +0x12 (sender-u16-only) */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx; sole arg beyond ring) */
  uint8_t _pad12[6];
};
struct pw_h_s2c_attach_character_maker_s366 { /* maker 0x14022cdc0 (E8x1), codec slot0 0x14021f870 SHARED-2 vt 0x140b5dd28; alloc 0x20, wire 0x0e, end +0x1c (grow-max via ebp=0x20) */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx) */
  uint8_t _pad12[2];
  int32_t tgt14; /* +0x14 (from r8d) */
  int32_t arg18; /* +0x18 (from r9d) */
};
/* s367 block: s2c follow/currency/init-state/sync-physics/teleport/offset makers (follow 0x20/0x0d, currency 0x18/0x62, init_state 0x28/0x2d, sync_physics 0x28/0x2f, teleport 0x38/0x55, offset_vehicle 0x98/0xb6) --
   fresh bodies scratch/objdump_{22ce80,22d250,22d3e0,22d4a0,22d780,22d860}_s367.txt (TRUE-.pdata self ranges, full bodies read)
   + ring stubs scratch/objdump_factory_wire{0d,62,2d,2f,55}_*_s367.txt (alloc/stamp/vt pins only; wire0xb6 JT lands on accessor series, no stub pin) + vt COL/TD decodes this session (scratch/vt_s367.txt). */
struct pw_h_s2c_follow_character_maker_s367 { /* maker 0x14022ce80 (E8x1), codec slot0 0x14021f870 SHARED-2 vt 0x140b66a90; alloc 0x20, wire 0x0d, end +0x1c (grow-max via ebp=0x20) */
  uint8_t _hdr[0x10];
  uint16_t sender; /* +0x10 (u16 from edx) */
  uint8_t _pad12[2];
  int32_t tgt14; /* +0x14 (from r8d) */
  int32_t arg18; /* +0x18 (from r9d) */
};
struct pw_h_s2c_set_currency_maker_s367 { /* maker 0x14022d250 (E8x9), codec slot0 0x14021fde0 SHARED-x15 vt 0x140b5e208; alloc 0x18 EXACT-FIT, wire 0x62 */
  uint8_t _hdr[0x10];
  int32_t f10; /* +0x10 (FULL dword from edx -- NOT u16 sender fresh) */
  int32_t f14; /* +0x14 (from r8d) */
};
struct pw_h_s2c_init_state_maker_s367 { /* maker 0x14022d3e0 (E8x1), codec slot0 0x14021ffa0 SHARED-6 vt 0x140b79bc8; alloc 0x28 EXACT-FIT, wire 0x2d */
  uint8_t _hdr[0x10];
  int32_t vehicle_id; /* +0x10 (FULL dword from edx fresh) */
  uint8_t _pad14[4];
  void* blob_ptr; /* +0x18 (filled by blob_assign 0x14017b3c0; maker zeroes qword first @0x14022d42b) */
  int32_t blob_len_lo; /* +0x20 (dword zeroed @0x14022d42e; callee-owned fill, high dword not written in maker) */
  uint8_t _pad24[4];
};
struct pw_h_s2c_sync_physics_maker_s367 { /* maker 0x14022d4a0 (E8x1), codec slot0 0x14021ffa0 SHARED-6 vt 0x140b94718; alloc 0x28 EXACT-FIT, wire 0x2f; instruction twin of init_state (different stamp/vt -- do not merge) */
  uint8_t _hdr[0x10];
  int32_t vehicle_id; /* +0x10 (FULL dword from edx fresh) */
  uint8_t _pad14[4];
  void* blob_ptr; /* +0x18 (blob_assign 0x14017b3c0; maker zeroes @0x14022d4eb) */
  int32_t blob_len_lo; /* +0x20 (dword zeroed @0x14022d4ee) */
  uint8_t _pad24[4];
};
struct pw_h_s2c_teleport_player_maker_s367 { /* maker 0x14022d780 (E8x5), codec slot0 0x14021ffe0 single-home vt 0x140b81218; alloc 0x38, wire 0x55, end +0x31 */
  uint8_t _hdr[0x10];
  uint16_t peer; /* +0x10 (u16 from edx) */
  uint8_t _pad12[6];
  uint64_t xf18; /* +0x18 (xf qword0 [r8]) */
  uint64_t xf20; /* +0x20 (xf qword1 [r8+8]) */
  uint64_t xf28; /* +0x28 (xf qword2 [r8+0x10]) */
  uint8_t flag; /* +0x30 (byte from r9b) */
  uint8_t _tail31[7];
};
struct pw_h_s2c_offset_vehicle_maker_s367 { /* maker 0x14022d860 (E8x3), codec slot0 0x1402201c0 SHARED-2 vt 0x140b85828; alloc 0x98 EXACT-FIT, wire 0xb6 */
  uint8_t _hdr[0x10];
  int32_t id; /* +0x10 (FULL dword from edx fresh) */
  uint8_t _pad14[4];
  double matrix18[16]; /* +0x18 (4x4 f64; maker writes DEAD identity prefill @0x14022d8a7-0x14022d8f0 then overwrites all 16 qwords from r8 @0x14022d900-0x14022d925) */
};
// s368: CONFLICTS :725-:730 S2C queued-maker batch (offset-object b7, set-time-of-day 57, play-emote-index 5f, set-sleep 0a, remove-map-label 4c, update-tree 3f) -- TRUE-.pdata self-heads each, 1 div ring-append each
typedef struct s2c_offset_object_event_b7 {
    /* +0x00 */ void *vt_0x140b10158; /* slot0 0x1402201c0 SHARED-2 offset codec */
    /* +0x08 */ uint64_t wire_stamp; /* 0xb7 */
    /* +0x10 */ int32_t id; /* edx; DEAD zero @0x14022d9c3 overwritten @0x14022da14 */
    /* +0x18 */ double xf_4x4[16]; /* 16x f64 caller matrix; DEAD identity pre-fill overwitten by 16-qword copy @0x14022da20-45 */
} s2c_offset_object_event_b7_t; /* alloc 0x98 exact-fit */

typedef struct s2c_set_time_of_day_event_57 {
    /* +0x00 */ void *vt_0x140aff548; /* slot0 0x14021de90 SHARED x38 single-i32 codec (H s349) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x57 */
    /* +0x10 */ int32_t time_value; /* edx FULL dword; DEAD zero overwritten */
} s2c_set_time_of_day_event_57_t; /* alloc 0x18, 4B tail slack */

typedef struct s2c_play_emote_index_event_5f {
    /* +0x00 */ void *vt_0x140b6a450; /* slot0 0x14021f310 SHARED-4 u16+i32 codec (H s350) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x5f */
    /* +0x10 */ uint16_t sender_peer; /* edx movzx; DEAD zero overwritten */
    /* +0x14 */ int32_t emote_index; /* r8d; DEAD zero overwritten */
} s2c_play_emote_index_event_5f_t; /* alloc 0x18 exact-fit */

typedef struct s2c_set_sleep_event_0a {
    /* +0x00 */ void *vt_0x140b64508; /* slot0 0x140220640 SHARED x13 single-bool codec (H s352) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x0a */
    /* +0x10 */ uint8_t flag; /* edx byte (movzbl); DEAD zero overwritten; codec end +0x11 */
} s2c_set_sleep_event_0a_t; /* alloc 0x18, 7B tail slack */

typedef struct s2c_remove_map_label_event_4c {
    /* +0x00 */ void *vt_0x140b1eb78; /* slot0 0x14021de90 SHARED x38 single-i32 codec (H s349) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x4c */
    /* +0x10 */ int32_t label_id; /* edx FULL dword; DEAD zero overwritten; maker RETURNS obj ptr */
} s2c_remove_map_label_event_4c_t; /* alloc 0x18, 4B tail slack */

typedef struct s2c_update_tree_event_3f {
    /* +0x00 */ void *vt_0x140b128a0; /* slot0 0x140220e80 single-home codec */
    /* +0x08 */ uint64_t wire_stamp; /* 0x3f */
    /* +0x10 */ int32_t type; /* edx */
    /* +0x14 */ uint64_t key_obj; /* r8 FULL qword UNALIGNED (spills +0x18..+0x1c) */
    /* +0x1c */ int32_t val; /* r9d (overlaps qword tail lo dwords of +0x18) */
    /* +0x20 */ int32_t stack60;
    /* +0x24 */ uint16_t stack68; /* codec end +0x26 */
} s2c_update_tree_event_3f_t; /* alloc 0x28, 2B tail slack */
/* s369 H: add-tile (wire 0x45), clear-fow (0x5c), weather-stepping (0x5d), time-of-day-stepping (0x59), wind-dir-stepping (0x8a), wind-direction (0x89) makers. */

typedef struct s2c_add_tile_event_45 {
    /* +0x00 */ void *vt_0x140ba3640; /* slot0 0x140221180 SHARED-6 codec */
    /* +0x08 */ uint64_t wire_stamp; /* 0x45 */
    /* +0x10 */ uint32_t grid_lo; /* edx lo dword */
    /* +0x14 */ uint32_t grid_hi; /* 5th-arg stack dword */
    /* +0x18 */ uint8_t stamp_byte; /* r8b */
} s2c_add_tile_event_45_t; /* alloc 0x20, 7B tail slack (end +0x19) */

typedef struct s2c_clear_fow_event_5c {
    /* +0x00 */ void *vt_0x140b4ca38; /* slot0 0x14008fce0 empty-ret shared stub */
    /* +0x08 */ uint64_t wire_stamp; /* 0x5c */
} s2c_clear_fow_event_5c_t; /* alloc 0x10, header-only, exact-fit (no payload) */

typedef struct s2c_set_weather_stepping_event_5d {
    /* +0x00 */ void *vt_0x140b7a9c8; /* slot0 0x140220640 SHARED-13 bool codec */
    /* +0x08 */ uint64_t wire_stamp; /* 0x5d */
    /* +0x10 */ uint8_t flag; /* edx byte */
} s2c_set_weather_stepping_event_5d_t; /* alloc 0x18, 7B tail slack (end +0x11) */

typedef struct s2c_set_time_of_day_stepping_event_59 {
    /* +0x00 */ void *vt_0x140b72480; /* slot0 0x140220640 SHARED-13 bool codec */
    /* +0x08 */ uint64_t wire_stamp; /* 0x59 */
    /* +0x10 */ uint8_t flag; /* edx byte */
} s2c_set_time_of_day_stepping_event_59_t; /* alloc 0x18, 7B tail slack (end +0x11) */

typedef struct s2c_set_wind_direction_stepping_event_8a {
    /* +0x00 */ void *vt_0x140b8cbd8; /* slot0 0x140220640 SHARED-13 bool codec */
    /* +0x08 */ uint64_t wire_stamp; /* 0x8a */
    /* +0x10 */ uint8_t flag; /* edx byte */
} s2c_set_wind_direction_stepping_event_8a_t; /* alloc 0x18, 7B tail slack (end +0x11) */

typedef struct s2c_set_wind_direction_event_89 {
    /* +0x00 */ void *vt_0x140b4e500; /* slot0 0x14021de90 SHARED-38 i32 codec (raw dword exchange) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x89 */
    /* +0x10 */ float direction; /* xmm1 f32 stored raw */
} s2c_set_wind_direction_event_89_t; /* alloc 0x18, 4B tail slack (end +0x14) */
/* s370 H: add-vehicle-physics-contact (wire 0x34), add-vehicle-damage (0x35), sync-creative-menu-settings (0x88), purchase-fuel-from-vehicle (0x36), remove-map-object (0x3b), remove-map-line (0x3d), add-local-research (0x7d), on-use-inventory-equipment (0x28) makers. */

typedef struct s2c_add_vehicle_physics_contact_event_34 {
    /* +0x00 */ void *vt_0x140baf030; /* slot0 0x1402222b0 single-home codec (H s354) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x34 */
    /* +0x10 */ int32_t f0; /* edx */
    /* +0x14 */ int32_t f4; /* r8d */
    /* +0x18 */ int32_t f8; /* r9d */
    /* +0x1c */ int32_t triple_a[3]; /* stack triple A dwords */
    /* +0x28 */ int32_t triple_b[3]; /* stack triple B dwords */
    /* +0x34 */ float gain; /* stack float */
    /* +0x38 */ uint8_t flag; /* stack byte */
    /* +0x3c */ float pitchish; /* stack float */
} s2c_add_vehicle_physics_contact_event_34_t; /* alloc 0x40, exact-fit (end +0x40) */

typedef struct s2c_add_vehicle_damage_event_35 {
    /* +0x00 */ void *vt_0x140b83960; /* slot0 0x1402224d0 single-home codec (H s354) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x35 */
    /* +0x10 */ int32_t id; /* edx */
    /* +0x14 */ int32_t aux; /* r8d */
    /* +0x18 */ int32_t triple[3]; /* r9 triple dwords */
    /* +0x24 */ float f24; /* stack float */
    /* +0x28 */ float f28; /* stack float */
    /* +0x2c */ uint8_t flag_b1; /* stack byte */
    /* +0x2d */ uint8_t flag_b2; /* stack byte */
} s2c_add_vehicle_damage_event_35_t; /* alloc 0x30, 2B tail slack (end +0x2e) */

typedef struct s2c_sync_creative_menu_settings_event_88 {
    /* +0x00 */ void *vt_0x140b11278; /* slot0 0x140223050 single-home codec (H s355) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x88 */
    /* +0x10 */ uint8_t settings_bytes[33]; /* +0x10..+0x30; wire order has +0x21/+0x22 swapped; store order +0x20,+0x22,+0x21,+0x27,+0x23 */
} s2c_sync_creative_menu_settings_event_88_t; /* alloc 0x38, 7B tail slack (end +0x31) */

typedef struct s2c_purchase_fuel_from_vehicle_event_36 {
    /* +0x00 */ void *vt_0x140b53948; /* slot0 0x140224030 single-home codec (NO H entry yet) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x36 */
    /* +0x10 */ int32_t idx; /* edx */
    /* +0x14 */ int32_t idx2; /* r8d */
    /* +0x18 */ int32_t idx3; /* r9d */
    /* +0x1c */ float f1c; /* stack float */
    /* +0x20 */ int32_t i20; /* stack dword */
    /* +0x24 */ int32_t i24; /* stack dword */
    /* +0x28 */ void *vec_qwords[3]; /* stack-vec-ptr 3 qwords */
} s2c_purchase_fuel_from_vehicle_event_36_t; /* alloc 0x40, exact-fit (end +0x40) */

typedef struct s2c_remove_map_object_event_3b {
    /* +0x00 */ void *vt_0x140afab08; /* slot0 0x14021de90 SHARED-38 i32 codec (H s349) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x3b */
    /* +0x10 */ int32_t id; /* edx FULL dword */
} s2c_remove_map_object_event_3b_t; /* alloc 0x18, 4B tail slack (end +0x14) */

typedef struct s2c_remove_map_line_event_3d {
    /* +0x00 */ void *vt_0x140ba4fc0; /* slot0 0x14021de90 SHARED-38 i32 codec (H s349) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x3d */
    /* +0x10 */ int32_t id; /* edx FULL dword */
} s2c_remove_map_line_event_3d_t; /* alloc 0x18, 4B tail slack (end +0x14) */

typedef struct s2c_add_local_research_event_7d {
    /* +0x00 */ void *vt_0x140b57778; /* slot0 0x140224ee0 single-home codec (H s357) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x7d */
    /* +0x10 */ int32_t id; /* edx */
    /* +0x14 */ int32_t kind; /* r8d */
    /* +0x18 */ void *str16_buf; /* str16 buffer ptr @+0x18 (len @+0x20=[src+8]) */
    /* +0x20 */ int32_t str16_len; /* [r9+8] */
    /* +0x28 */ int32_t stack_arg; /* [rsp+0x70] */
} s2c_add_local_research_event_7d_t; /* alloc 0x30, 4B tail slack (end +0x2c) */

typedef struct s2c_on_use_inventory_equipment_event_28 {
    /* +0x00 */ void *vt_0x140b0bf28; /* slot0 0x140225240 single-home codec (H s358) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x28 */
    /* +0x10 */ int32_t id; /* edx */
    /* +0x14 */ int32_t item; /* r8d */
    /* +0x18 */ uint8_t vec24[24]; /* r9 vec: 16B @+0x18 + 8B movsd @+0x28 (overlap-free) + 4B @+0x30 */
    /* +0x30 */ int32_t vec_tail; /* [r9+0x18] (inside vec24 span; see maker) */
    /* +0x34 */ int32_t stack_triple[3]; /* stack-triple ptr dwords */
} s2c_on_use_inventory_equipment_event_28_t; /* alloc 0x40, exact-fit (end +0x40); fields +0x18..+0x33 vec-copy span, +0x30 overlap note */

/* s371: play-equipment-sfx / set-manual-door / spawn-impact / play-sfx / sync-creature-state / play-creature-sfx makers (CONFLICTS:745-:750) */
typedef struct s2c_play_equipment_sfx_event_29 {
    /* +0x00 */ void *vt_0x140b93350; /* slot0 0x140225310 shared-2 codec (H s358) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x29 */
    /* +0x10 */ int32_t id; /* edx */
    /* +0x14 */ int32_t item; /* r8d */
    /* +0x18 */ void *str16_buf; /* str16 buffer ptr @+0x18 (len @+0x20=[src+8]) */
    /* +0x20 */ int32_t str16_len; /* [r9+8] */
    /* +0x28 */ uint8_t flag_byte; /* stack byte [rsp+0x70] */
    /* +0x2c */ float f2c; /* stack float */
    /* +0x30 */ float f30; /* stack float */
} s2c_play_equipment_sfx_event_29_t; /* alloc 0x38, 4B tail slack (end +0x34) */

typedef struct s2c_set_manual_door_event_92 {
    /* +0x00 */ void *vt_0x140b823a0; /* slot0 0x1402257f0 single-home codec (H s358) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x92 */
    /* +0x10 */ uint16_t sender_word; /* edx word */
    /* +0x14 */ int32_t a; /* r8d */
    /* +0x18 */ int32_t b; /* r9d */
    /* +0x1c */ uint8_t vec12[12]; /* stack vec12: 8B movsd @+0x1c + 4B @+0x24 */
    /* +0x28 */ uint8_t flag1; /* stack byte */
    /* +0x29 */ uint8_t flag2; /* stack byte */
} s2c_set_manual_door_event_92_t; /* alloc 0x30, 6B tail slack (end +0x2a) */

typedef struct s2c_spawn_impact_event_9e {
    /* +0x00 */ void *vt_0x140b8e370; /* slot0 0x140225e40 single-home codec (H s359) */
    /* +0x08 */ uint64_t wire_stamp; /* 0x9e */
    /* +0x10 */ int32_t id; /* edx */
    /* +0x14 */ int32_t kind; /* r8d */
    /* +0x18 */ void *vec24_qwords[3]; /* r9 vec 3 qwords */
    /* +0x30 */ int32_t triple1[3]; /* stack60-ptr triple dwords */
    /* +0x48 */ float f48; /* stack float (overwrites zero init) */
    /* +0x4c */ uint8_t flag; /* stack byte */
    /* +0x4e */ uint16_t sentinel; /* IMMEDIATE 0xffff store (overwrites zero init; no stack read) */
    /* +0x50 */ int32_t i50; /* stack dword (overwrites -1 init) */
    /* +0x54 */ int32_t i54; /* stack dword */
    /* +0x58 */ int32_t triple2[3]; /* stack90-ptr triple dwords */
} s2c_spawn_impact_event_9e_t; /* alloc 0x68, 4B tail slack (end +0x64) */

typedef struct s2c_play_sfx_event_a3 {
    /* +0x00 */ void *vt_0x140b9f360; /* slot0 0x140226190 single-home codec (H s360) */
    /* +0x08 */ uint64_t wire_stamp; /* 0xa3 */
    /* +0x10 */ int32_t id; /* edx */
    /* +0x18 */ void *vec24_qwords[3]; /* r8 vec 3 qwords */
    /* +0x30 */ float f30; /* xmm3 float */
    /* +0x34 */ float f34; /* stack float */
    /* +0x38 */ float f38; /* stack float */
    /* +0x3c */ float f3c; /* stack float */
    /* +0x40 */ float f40; /* stack float */
} s2c_play_sfx_event_a3_t; /* alloc 0x48, 4B tail slack (end +0x44) */

typedef struct s2c_sync_creature_state_event_ab {
    /* +0x00 */ void *vt_0x140b608f0; /* slot0 0x140226510 single-home codec (H s360) */
    /* +0x08 */ uint64_t wire_stamp; /* 0xab */
    /* +0x10 */ int32_t id; /* edx */
    /* +0x14 */ int32_t state; /* r8d */
    /* +0x18 */ int32_t flag; /* r9d */
    /* +0x20 */ void *vec24_qwords[3]; /* stack60-ptr 3 qwords */
    /* +0x38 */ int32_t i38; /* stack dword */
    /* +0x3c */ int32_t i3c; /* stack dword */
    /* +0x40 */ int32_t i40; /* stack dword */
    /* +0x44 */ int32_t i44; /* stack dword */
} s2c_sync_creature_state_event_ab_t; /* alloc 0x48, exact-fit (end +0x48) */

typedef struct s2c_play_creature_sfx_event_ac {
    /* +0x00 */ void *vt_0x140b66310; /* slot0 0x1402266d0 single-home codec (H s360) */
    /* +0x08 */ uint64_t wire_stamp; /* 0xac */
    /* +0x10 */ int32_t id; /* edx */
    /* +0x14 */ uint8_t kind; /* r8b */
    /* +0x15 */ uint8_t sub; /* r9b */
} s2c_play_creature_sfx_event_ac_t; /* alloc 0x18, 2B tail slack (end +0x16) */

/* --- H s372 block: s2c fishing/tree maker envelopes (CONFLICTS:751-:757) --- */
typedef struct s2c_sync_tree_velocity_event_ae {
    /* +0x00 */ void *vt_0x140b99678; /* slot0 0x140226980 SHARED-3 (H s361); TD .?AUc_server_to_client_event_sync_tree_velocity@@ @0x140ccc530 */
    /* +0x08 */ uint64_t wire_stamp; /* 0xae */
    /* +0x10 */ int32_t id; /* edx */
    /* +0x14 */ int32_t vec_d0; /* r8 dword0 */
    /* +0x18 */ int32_t vec_d4; /* r8 dword1 */
    /* +0x1c */ int32_t vec_d8; /* r8 dword2 */
} s2c_sync_tree_velocity_event_ae_t; /* alloc 0x20, exact-fit (end +0x20) */

typedef struct s2c_drill_rod_constraint_event_b1 {
    /* +0x00 */ void *vt_0x140b8b550; /* slot0 0x140226a50 single-home (H s361) */
    /* +0x08 */ uint64_t wire_stamp; /* 0xb1 */
    /* +0x10 */ int32_t kind; /* edx (host legs pass 1/2; demo of 3 site classes in H s372) */
    /* +0x14 */ int32_t a; /* r8d */
    /* +0x18 */ int32_t b; /* r9d */
    /* +0x1c */ int32_t stack60; /* [rsp+0x60] dword */
    /* +0x20 */ double vec12_lo; /* stack68 ptr qword */
    /* +0x28 */ int32_t vec12_hi; /* stack68 ptr dword@+8 */
    /* +0x2c */ uint8_t byte; /* [rsp+0x70] */
} s2c_drill_rod_constraint_event_b1_t; /* alloc 0x30, 3B tail slack (end +0x2d) */

typedef struct s2c_snap_rope_event_b8 {
    /* +0x00 */ void *vt_0x140b06640; /* slot0 0x140226bd0 single-home (H s361) */
    /* +0x08 */ uint64_t wire_stamp; /* 0xb8 */
    /* +0x10 */ uint16_t sender_word; /* edx word */
    /* +0x14 */ int32_t a; /* r8d */
    /* +0x18 */ int32_t b; /* r9d (overlaps vec12 slot? no: +0x18 is esi fill; vec12 starts +0x1c) */
    /* +0x1c */ double pair_lo; /* stack60 ptr qword */
    /* +0x24 */ int32_t pair_hi; /* stack60 ptr dword@+8 */
    /* +0x28 */ uint8_t byte; /* [rsp+0x68] */
} s2c_snap_rope_event_b8_t; /* alloc 0x30, 7B tail slack (end +0x29) */

typedef struct s2c_assign_fishing_movable_event_b3 {
    /* +0x00 */ void *vt_0x140b6b580; /* slot0 0x140220200 SHARED-4 HOME pin (H :2000) */
    /* +0x08 */ uint64_t wire_stamp; /* 0xb3 */
    /* +0x10 */ int32_t id_a; /* edx (-1/-1 clear form at @0x140774927) */
    /* +0x14 */ int32_t id_b; /* r8d */
    /* +0x18 */ int32_t chr_id; /* r9d */
} s2c_assign_fishing_movable_event_b3_t; /* alloc 0x20, 4B tail slack (end +0x1c) */

typedef struct s2c_hook_fish_event_b4 {
    /* +0x00 */ void *vt_0x140ba4b90; /* slot0 0x1402287d0 single-home (H :2069) */
    /* +0x08 */ uint64_t wire_stamp; /* 0xb4 */
    /* +0x10 */ int32_t f10; /* edx */
    /* +0x14 */ int32_t f14; /* r8d */
    /* +0x18 */ int32_t f18; /* r9d */
    /* +0x1c */ int32_t f1c; /* [rsp+0x70] */
    /* +0x20 */ int32_t f20; /* [rsp+0x78] */
    /* +0x24 */ float blob16d[16]; /* 64B copy [rsp+0x80]; DEAD identity pre-fill overwritten first */
} s2c_hook_fish_event_b4_t; /* alloc 0x68, 4B tail slack (end +0x64) */

typedef struct s2c_set_fishing_state_event_b5 {
    /* +0x00 */ void *vt_0x140b627b0; /* slot0 0x1402288e0 SHARED-2 (H s363 :2070) */
    /* +0x08 */ uint64_t wire_stamp; /* 0xb5 */
    /* +0x10 */ int32_t f10; /* edx ([rdi+0x98] at caller) */
    /* +0x14 */ int32_t f14; /* r8d ([rsi+0x10] mode) */
    /* +0x18 */ int32_t block12_d0; /* [r9+0] */
    /* +0x1c */ int32_t block12_d4; /* [r9+4] */
    /* +0x20 */ int32_t block12_d8; /* [r9+8] */
} s2c_set_fishing_state_event_b5_t; /* alloc 0x28, 4B tail slack (end +0x24) */

typedef struct s2c_load_fish_event_c2 {
    /* +0x00 */ void *vt_0x140b6e838; /* slot0 0x140225610 SHARED-3 (H s358 :2041) */
    /* +0x08 */ uint64_t wire_stamp; /* 0xc2 */
    /* +0x10 */ uint16_t id_word; /* edx word */
    /* +0x14 */ int32_t a; /* r8d */
    /* +0x18 */ int32_t b; /* r9d */
    /* +0x1c */ double pair_lo; /* stack60 ptr qword */
    /* +0x24 */ int32_t pair_hi; /* stack60 ptr dword@+8 */
    /* +0x28 */ int32_t stack68_dw; /* [rsp+0x68] */
    /* +0x2c */ uint8_t itemsub24[24]; /* stack70 ptr movups/movsd/dword (+0x2c..+0x43); byte@+0x44 overlaps tail */
    /* +0x48 */ uint8_t byte; /* [rsp+0x78] */
} s2c_load_fish_event_c2_t; /* alloc 0x50, 7B tail slack (end +0x49) */

/* s373: C2S slot0 serialize codecs (CONFLICTS :758-:766). All nine are vtable-only
   slot0 bodies (E8/E9 x0 fresh); .pdata heads on set_input/voice/dbgveh/dbgchar/creature,
   gap entries on chat/anim/netstats/sync-item (prev .pdata ..232679, next 2339b0). */
typedef struct c2s_set_input_event {
    /* +0x00 */ void *vt_0x140b58de8; /* slot0 this; TD set_input @0x140cd75f8 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ uint8_t inputblock[0x48]; /* 0x14021b0d0(self+0x10) */
    /* +0x58 */ int32_t f58; /* directional i32 */
} c2s_set_input_event_t; /* extent +0x5c */

typedef struct c2s_send_chat_message_event {
    /* +0x00 */ void *vt_0x140b7c3a0; /* slot0 this; TD send_chat_message @0x140ce2db0 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ uint8_t str16[16]; /* 0x1401889c0 tail-jmp (buf/len/cap) */
} c2s_send_chat_message_event_t; /* extent +0x20 */

typedef struct c2s_send_voice_message_event {
    /* +0x00 */ void *vt_0x140b61de8; /* slot0 this; TD send_voice_message @0x140cd3120 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ uint8_t blob[16]; /* 0x140188f40(self+0x10) */
    /* +0x20 */ int32_t f20; /* directional i32 + 3 continuation lanes */
} c2s_send_voice_message_event_t; /* extent +0x24 (+continuation) */

typedef struct c2s_debug_spawn_vehicle_event {
    /* +0x00 */ void *vt_0x140b9e5c8; /* slot0 this; TD debug_spawn_vehicle @0x140cd61a0 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ uint8_t matrix80[80]; /* 0x140188bb0(self+0x10) */
    /* +0x90 */ uint8_t str16[16]; /* 0x1401889c0 tail-jmp */
} c2s_debug_spawn_vehicle_event_t; /* extent +0xa0 */

typedef struct c2s_debug_spawn_character_event {
    /* +0x00 */ void *vt_0x140b83950; /* slot0 this; TD debug_spawn_character @0x140ccd540 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ uint8_t matrix80[80];
    /* +0x90 */ uint64_t f90;
    /* +0x98 */ int32_t f98;
    /* +0x9c */ int32_t f9c;
    /* +0xa0 */ uint8_t f_a0_bool;
    /* +0xa4 */ int32_t fa4;
} c2s_debug_spawn_character_event_t; /* extent +0xa8 */

typedef struct c2s_spawn_creature_event {
    /* +0x00 */ void *vt_0x140b9e600; /* slot0 this (SHARED-2 with debug_spawn_animal vt 0x140b8a268) */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ uint8_t matrix80[80];
    /* +0x90 */ int32_t f90;
    /* +0x94 */ int32_t f94;
} c2s_spawn_creature_event_t; /* extent +0x98 */

typedef struct c2s_set_animation_state_event {
    /* +0x00 */ void *vt_0x140b872f8; /* slot0 this; TD set_animation_state @0x140cd5500 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ uint16_t f10_u16;
    /* +0x12 */ uint16_t f12_u16;
    /* +0x14 */ uint8_t f14_bool;
    /* +0x15 */ uint8_t f15_bool;
    /* +0x16 */ uint8_t f16_bool;
    /* +0x17 */ uint8_t f17_bool;
} c2s_set_animation_state_event_t; /* extent +0x18, wire 8B */

typedef struct c2s_set_net_stats_event {
    /* +0x00 */ void *vt_0x140b8eec8; /* slot0 this; TD set_net_stats @0x140ce2e98 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ uint64_t f10_qword;
    /* +0x18 */ int32_t f18;
    /* +0x1c */ int32_t f1c;
    /* +0x20 */ int32_t f20;
} c2s_set_net_stats_event_t; /* extent +0x24, wire 20B */

typedef struct c2s_sync_item_slot_event {
    /* +0x00 */ void *vt_0x140b60168; /* slot0 this; TD sync_item_slot @0x140cde590 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ int32_t f10;
    /* +0x14 */ int32_t f14;
    /* +0x18 */ uint8_t itemsub24[24]; /* 0x14021d3f0 tail-jmp (H s348) */
} c2s_sync_item_slot_event_t; /* extent +0x30 */

/* s374 C2S codec pool (CONFLICTS:767-:774) -- wire layouts walked fresh this session */
typedef struct c2s_collect_dynamic_item_event {
    /* +0x00 */ void *vt_0x140b63400; /* slot0 this; TD collect_dynamic_item @0x140ce4880 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ int32_t f10;
    /* +0x14 */ uint8_t itemsub24[24]; /* 0x14021d3f0 call (H s348) @0x1402339e6 */
    /* +0x30 */ int32_t f30;
    /* +0x34 */ int32_t f34;
    /* +0x38 */ uint8_t itemsub24b[24]; /* 0x14021d3f0 tail-jmp @0x140233a68 */
} c2s_collect_dynamic_item_event_t; /* extent +0x50 */

typedef struct c2s_on_use_inventory_equipment_event {
    /* +0x00 */ void *vt_0x140b55f58; /* slot0 this; TD on_use_inventory_equipment @0x140ccf810 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ int32_t f10;
    /* +0x14 */ uint8_t itemsub24[24]; /* 0x14021d3f0 call @0x140233ca6 */
    /* +0x30 */ double f30_dbl;
    /* +0x38 */ int32_t f38;
} c2s_on_use_inventory_equipment_event_t; /* extent +0x3c */

typedef struct c2s_use_rope_hook_event {
    /* +0x00 */ void *vt_0x140b6d308; /* slot0 this; TD use_rope_hook @0x140cdf730 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ int32_t f10;
    /* +0x14 */ int32_t f14;
    /* +0x18 */ double f18_dbl;
    /* +0x20 */ int32_t f20;
    /* +0x24 */ int32_t f24;
    /* +0x28 */ uint8_t itemsub24[24]; /* 0x14021d3f0 call @0x140233de4 */
    /* +0x44 */ uint8_t f44_bool;
    /* +0x48 */ double f48_dbl;
    /* +0x50 */ int32_t f50;
} c2s_use_rope_hook_event_t; /* extent +0x54 */

typedef struct c2s_load_fish_event {
    /* +0x00 */ void *vt_0x140b5c5d8; /* slot0 this (SHARED-3: reload_ammo_belt 0x140b4a9b8 + load_coal 0x140af8a58); TD load_fish @0x140ce43d0 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ int32_t f10;
    /* +0x14 */ int32_t f14;
    /* +0x18 */ int32_t f18;
    /* +0x1c */ int32_t f1c;
    /* +0x20 */ int32_t f20;
    /* +0x24 */ int32_t f24;
    /* +0x28 */ uint8_t itemsub24[24]; /* 0x14021d3f0 call @0x140233fd2 */
    /* +0x44 */ uint8_t f44_bool;
} c2s_load_fish_event_t; /* extent +0x48, SHARED-3 body */

typedef struct c2s_set_manual_door_event {
    /* +0x00 */ void *vt_0x140b1ca50; /* slot0 this; TD set_manual_door @0x140cccab0 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ int32_t f10;
    /* +0x14 */ int32_t f14;
    /* +0x18 */ int32_t f18;
    /* +0x1c */ int32_t f1c;
    /* +0x20 */ int32_t f20;
    /* +0x24 */ uint8_t f24_bool;
    /* +0x25 */ uint8_t f25_bool;
} c2s_set_manual_door_event_t; /* extent +0x26, NO-.pdata gap */

typedef struct c2s_launch_flare_event {
    /* +0x00 */ void *vt_0x140af4310; /* slot0 this; TD launch_flare @0x140cda7b0 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ uint8_t bytes24[24];
    /* +0x28 */ double f28_dbl;
    /* +0x30 */ int32_t f30;
    /* +0x34 */ int32_t f34;
    /* +0x38 */ int32_t f38;
    /* +0x3c */ uint8_t f3c_bool;
    /* +0x3d */ uint8_t f3d_bool;
    /* +0x3e */ uint8_t f3e_bool;
    /* +0x3f */ uint8_t f3f_bool;
    /* +0x40 */ uint8_t f40_bool;
    /* +0x41 */ uint8_t f41_bool;
} c2s_launch_flare_event_t; /* extent +0x42, NO-.pdata gap */

typedef struct c2s_place_bomb_event {
    /* +0x00 */ void *vt_0x140b58670; /* slot0 this; TD place_bomb @0x140cdfb18 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ int32_t f10;
    /* +0x14 */ int32_t f14;
    /* +0x18 */ double f18_dbl;
    /* +0x20 */ int32_t f20;
    /* +0x24 */ uint8_t f24_bool;
    /* +0x28 */ int32_t f28;
    /* +0x30 */ uint8_t matrix80[80]; /* 0x140188bb0 tail-jmp @0x1402346fa */
} c2s_place_bomb_event_t; /* extent +0x80, NO-.pdata gap */

typedef struct c2s_spawn_grenade_event {
    /* +0x00 */ void *vt_0x140afd178; /* slot0 this; TD spawn_grenade @0x140cd3ea0 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ uint8_t bytes24[24];
    /* +0x28 */ double f28_dbl;
    /* +0x30 */ int32_t f30;
} c2s_spawn_grenade_event_t; /* extent +0x34, NO-.pdata gap */
/* s375 C2S JT-series codec pool (CONFLICTS:775-:782) — fresh bodies this session.
   Stream ctx shared shape: {+0x08 cursor ptr, +0x10 remaining dword, +0x14 mode byte}
   (0=read, nonzero=write in these bodies; batch @0x140234dd0 mode==1 is write arm).
   Object envelope: +0x00 vt ptr, +0x08 wire stamp qword; payload from +0x10. */

typedef struct c2s_damage_raycast_event {
    /* +0x00 */ void *vt_0x140b4a0e8; /* slot0 this; TD damage_raycast @0x140cd6a80 */
    /* +0x08 */ uint64_t wire_stamp; /* 0x63 */
    /* +0x10 */ uint8_t blockA24[24];
    /* +0x28 */ uint8_t blockB24[24];
    /* +0x40 */ int32_t f40;
} c2s_damage_raycast_event_t; /* extent +0x44 <= alloc 0x48, NO-.pdata gap */

typedef struct c2s_set_input_buttons_event {
    /* +0x00 */ void *vt_0x140b5fd48; /* slot0 this (SHARED-2: move vt 0x140b0f618); TD set_input_buttons @0x140cd1580 / move @0x140cd2fb0 */
    /* +0x08 */ uint64_t wire_stamp; /* 0x64 buttons / 0x66 move */
    /* +0x10 */ uint64_t f10;
    /* +0x18 */ uint64_t f18;
} c2s_set_input_buttons_event_t; /* extent +0x20 == alloc 0x20, SHARED-2, NO-.pdata gap */
typedef struct c2s_set_input_move_event {
    /* +0x00 */ void *vt_0x140b0f618; /* slot0 this (SHARED-2 twin); TD set_input_move @0x140cd2fb0 */
    /* +0x08 */ uint64_t wire_stamp;
    /* +0x10 */ uint64_t f10;
    /* +0x18 */ uint64_t f18;
} c2s_set_input_move_event_t; /* extent +0x20, SHARED-2 body */

typedef struct c2s_set_input_axis_event {
    /* +0x00 */ void *vt_0x140b64618; /* slot0 this; TD set_input_axis @0x140cdb9c0 */
    /* +0x08 */ uint64_t wire_stamp; /* 0x65 */
    /* +0x10 */ uint8_t f10_byte;
    /* +0x11 */ uint8_t gap3[3]; /* unexchanged */
    /* +0x14 */ int32_t f14;
} c2s_set_input_axis_event_t; /* extent +0x18 == alloc 0x18, NO-.pdata gap */

typedef struct c2s_weld_drill_rods_event {
    /* +0x00 */ void *vt_0x140b6e318; /* slot0 this; TD weld_drill_rods @0x140cdc4a0 */
    /* +0x08 */ uint64_t wire_stamp; /* 0x69 */
    /* +0x10 */ uint8_t transform_prefix[128]; /* via 0x14021b7f0(stream,obj+0x10) -- wire prefix, exact split inside helper not walked fresh */
    /* +0x90 */ int32_t f90;
    /* +0x94 */ int32_t f94;
    /* +0x98 */ uint8_t f98_byte;
    /* +0x99 */ uint8_t f99_byte;
} c2s_weld_drill_rods_event_t; /* lanes end +0x9a <= alloc 0xa0, TRUE-.pdata */

typedef struct c2s_unweld_drill_rods_event {
    /* +0x00 */ void *vt_0x140b50d58; /* slot0 this; TD unweld_drill_rods @0x140cd7b20 */
    /* +0x08 */ uint64_t wire_stamp; /* 0x6a */
    /* +0x10 */ int32_t f10;
    /* +0x14 */ uint8_t f14_bool; /* ==1-normalized */
    /* +0x15 */ uint8_t f15_byte;
    /* +0x16 */ uint8_t f16_byte;
} c2s_unweld_drill_rods_event_t; /* extent +0x17 <= alloc 0x18, NO-.pdata gap */

typedef struct c2s_update_fishing_lure_event {
    /* +0x00 */ void *vt_0x140afa5b8; /* slot0 this; TD update_fishing_lure @0x140cdb0d0 */
    /* +0x08 */ uint64_t wire_stamp; /* 0x6d */
    /* +0x10 */ int32_t f10;
    /* +0x14 */ int32_t f14;
    /* +0x18 */ int32_t f18;
    /* +0x1c */ uint8_t hole4[4]; /* unexchanged */
    /* +0x20 */ uint8_t block24[24];
} c2s_update_fishing_lure_event_t; /* extent +0x38 == alloc 0x38, NO-.pdata gap */

typedef struct c2s_snap_rope_event {
    /* +0x00 */ void *vt_0x140b5dec8; /* slot0 this; TD snap_rope @0x140ce3c90 */
    /* +0x08 */ uint64_t wire_stamp; /* 0x6f */
    /* +0x10 */ int32_t f10;
    /* +0x14 */ int32_t f14;
    /* +0x18 */ int32_t f18;
    /* +0x1c */ int32_t f1c;
    /* +0x20 */ int32_t f20;
    /* +0x24 */ uint8_t f24_bool; /* ==1-normalized */
} c2s_snap_rope_event_t; /* extent +0x25 <= alloc 0x28, NO-.pdata gap */

/* s376: CONFLICTS :783-:787 commission pool (logic queue push + chat-err + sync-creative maker + sync-tree-velocity producer + message registry). All TRUE-.pdata self-heads fresh (scan_h376.txt). */

/* logic_event_queue_push @0x140236ed0 (ticketed ptr-ring push, generic). queue arg rcx = owner base; sync block at queue+0x18. */
typedef struct h_logic_event_queue_sync {
    /* +0x00 mutex (0x14095e8d0 lock / 0x14095e8f4 unlock) */
    uint8_t mutex[0x50];
    /* +0x50 condvar (0x14095ec38 wait / 0x14095ebc4 broadcast) */
    uint8_t condvar[0x48];
    /* +0x98 */ int32_t published;
    /* +0x9c */ int32_t reserved_next;
} h_logic_event_queue_sync_t; /* offsets relative to queue+0x18 */

/* ring header at queue+0x00: { void *buckets; int32_t cap@+8; int32_t head@+0xc; int32_t count@+0x10 } */
/* chat_error_enqueue_to_game_queue @0x140237000: wire-0x2 send_chat_message event (0x20 alloc): */
/*   +0x00 vt 0x140b7c3a0 (TD c_client_to_server_request_send_chat_message, slot0 0x1402319f0) */
/*   +0x08 uint64 stamp 2; +0x10 str16 buf (ctor 0x14017b550); +0x18 uint32 len (from str16+8) */

/* sync_creative maker @0x140237370: wire-0x48 C2S event (0x38 alloc, vt 0x140b52280 slot0 0x140232bb0): */
/*   +0x10..+0x30 33 bytes straight order (edx,r8b,r9b + stack [rsp+0x60..0x148]) */

/* sync_tree_velocity producer @0x1402378a0: wire-0x68 S2C event (0x18 alloc, vt 0x140b5ff68 slot0 0x14021de90): */
/*   +0x10 int32 edx (dead-zero store overwritten @0x1402378d2/d5) */

/* network_message_registry_register @0x140237a90: 330 str16 fields stride 0x30: */
/*   entry { const char *buf; uint32_t len; +0x0c.. pad/entry-tail zeroed by entry ctor 0x140237a50 } */

/* s377: CONFLICTS :788-:793 commission pool (S2C-update slot0 + type0xc slot0 + C2S-env slot0 + outer-collection + C2S-env factory + broadcast factory). 23c270/23cc80/23d950/23da30 TRUE-.pdata self-heads fresh; 23c1e0/23ca90 NO-.pdata GAP heads fresh (scan_h377.txt). Stream descriptor throughout: {cursor@+8, remaining@+0x10 (u32), mode@+0x14 (u8, 0=read else write)}; ring header {buckets@+0x00, cap@+8, head@+0xc, count@+0x10}. */

/* c_network_message_server_to_client_update @0x14023c1e0 (outer type 8, alloc 0x30, vt 0x140b0f860 slot0, GAP): */
/*   +0x00 vt; +0x08 uint32 stamp 8; +0x10 int32 lane0; +0x14 int32 lane1; +0x18 embedded ring (batch 0x140228c00) */

/* c_network_message_server_to_client_set_vehicle_data @0x14023c270 (outer type 0xc, alloc 0x50, vt 0x140b73c50 slot0, TRUE .pdata): */
/*   +0x00 vt; +0x08 uint32 stamp 0xc; +0x10 int32 lane; +0x18/+0x28/+0x38 blob-pair fields (helper 0x140188f40); +0x48 bool b0; +0x49 bool b1 (==1-normalized on read lanes) */

/* c_network_message_client_to_server_request @0x14023ca90 (outer type 3, alloc 0xd0, vt 0x140b8a558 slot0, GAP): */
/*   +0x00 vt; +0x08 uint32 stamp 3; +0x10 uint16 sender_peer_id; +0x18 inner ring */
typedef struct h_c2s_envelope_inner_ring {
    void *buckets;        /* +0x00 */
    int32_t cap;          /* +0x08 */
    int32_t head;         /* +0x0c */
    int32_t count;        /* +0x10 */
} h_c2s_envelope_inner_ring_t;

/* network_message_outer_collection_serialize @0x14023cc80 (TRUE .pdata 0x14023cc80-0x14023d30c): queue=ring arg, stream arg; JT @0x14023d2c8 types 1..17 */
/* network_envelope_create_and_enqueue @0x14023d950 (TRUE .pdata, alloc 0xd0 type-3 factory): */
/*   +0x30 sync block { mutex@+0x00 (init 0x14095e8a0 edx=2), condvar@+0x50 (init 0x14095ebec), published@+0x98 qword-zero } */
/* network_broadcast_envelope_create_and_enqueue @0x14023da30 (TRUE .pdata, alloc 0x30 type-8 factory): */
/*   +0x10 int32 a2 (edx); +0x14 int32 a3 (r8d); +0x18 embedded ring zeroed */

/* s378: CONFLICTS :794-:799 commission pool (vehicle-cache lookup + mm_network_api lifecycle: ctor/dtor/disconnect/begin-host/begin-client). 23e580/23ea20/23ed20/23edf0/23ef50 TRUE-.pdata self-heads fresh; 23e210 NO-.pdata GAP body fresh (scan_h378.txt). Api object (mm_network_api, vt 0x140ba2e90, TD .?AUmm_network_api@@ @0x140ce3838) offsets below are api-relative. Ring header throughout: {buckets@+0x00, cap@+8, head@+0xc, count@+0x10}. */

/* vehicle_state_cache_ring_lookup_by_id @0x14023e210 (owner-relative ring @owner+0x148, GAP): */
/*   ring { items@+0x148, cap@+0x150, head@+0x154, count@+0x158 }; elem stride 0x20, id dword @elem+0x00 */

/* mm_network_api @0x14023e580 (ctor, TRUE .pdata 0x14023e580-0x14023ea19, 1177B): */
/*   +0x00 vt (base 0x140b115d8 overwritten by 0x140ba2e90); +0x20 mutex (0x14095e8a0 edx=2); +0x70 stop byte 0; +0x78 str16 'network' */
/*   +0x88/+0xa0 queue-ring pairs; +0xb8 mutex (0x50 span to +0x108); +0x108 host-holder ring; +0x120 client-holder ring */
/*   +0x138 host holder slot; +0x140 client holder slot; +0x148 qword-zero flag; +0x150 byte flag */
/*   +0x158 scratch buf ptr; +0x160 scratch len (0xa00000); +0x168 target-or-self SteamID u64; +0x16c bitfield (AND-preserved); +0x170 dword 0 */
/*   +0x174 peer_limit =10; +0x178 str16 name {buf,len@+0x180,cap@+0x184}; +0x188 self-peer ptr */
/*   +0x190/+0x1a8/+0x1c0 peer-ring pairs (buf pairs); +0x1d8 remote-player ring; +0x1f0 self-peer store slot; +0x1f8 pending buf; +0x200 pending len */
/*   +0x210 embedded server_config (defaults 0x140241d10, dtor 0x140241ed0) */
/*   +0x338 word/dword zero band; +0x340 pop-queue ring {arr,cap@+0x348,head@+0x34c,count@+0x350}; +0x358 ticket block {mutex@+0x00(via rbx), condvar@+0x50, serving@+0x98 qword 0} */
/*   +0x3f8 sibling ring; +0x410 byte 0; +0x414 qword 0 (+0x418 download-bytes dword); +0x420 str32 {buf,len@+0x428,cap}; +0x430 packet-logger subobj (registry tables, 330 fields stride 0x30) */

/* mm_network_api_dtor @0x14023ea20 (TRUE .pdata 0x14023ea20-0x14023ed16, tail-jmp 0x140242090): stop 0x14017cd90 + WSACleanup [0x140a97b50]; holder drains @+0x108/+0x120 (div loops); +0x188 self-peer (0x1a8 block); +0x178 str16 buf free (len zeroed, cap stale) */
typedef struct h_mm_network_api_ring {
    void *buckets;        /* +0x00 */
    int32_t cap;          /* +0x08 */
    int32_t head;         /* +0x0c */
    int32_t count;        /* +0x10 */
} h_mm_network_api_ring_t;

/* mm_network_api_disconnect_cleanup @0x14023ed20 (TRUE .pdata, 206B): fresh host create+move into +0x138; [+0x33c]=0; [+0x148]=0 qword; [+0x150]=1; clear ring @+0x190; SteamID add via 0x14023e090(+0x210) */
/* network_session_begin_as_host @0x14023edf0 (TRUE .pdata, 337B): [+0x168]=own SteamID; [+0x428]=0 + str32@+0x420 cleared; [+0x148]=0/[+0x150]=1; session 0x14023f6b0 + self-peer 0x14023f930 -> [+0x1f0], peer[+0xa0]=1/[+0x118]=2; handshake 0x14023d590(peer+0xc0); [+0x41c]=2 */
/* network_session_begin_client_connect @0x14023ef50 (TRUE .pdata, 226B): [+0x168]=target SteamID; fresh client create+move into +0x140; clear ring @+0x190; [+0x41c]=0/[+0x428]=0 + str32@+0x420 cleared; [+0x148]=0/[+0x150]=1 */

/* s379: CONFLICTS :800-:805 commission pool (client drain + host/client packet handlers + ring1/ring2 peer lookups + self-peer factory). 23f040/23f3a0/23f6b0 TRUE-.pdata self-heads fresh; 23f1c0 FRAGMENTED .pdata (7 frags, logical 0x14023f1c0..0x14023f396) fresh; 23f610/23f660 NO-.pdata GAP bodies fresh (scan_h379.txt). Api offsets are api-relative (mm_network_api @0x14023e580 layout, s378 block). */

/* network_session_drain_client_packet_queue @0x14023f040 (TRUE .pdata 0x14023f040-0x14023f1bf, 383B, tail-jmp 0x14018d0c0): */
/*   guard [api+0x140]!=0 && [[api+0x140]]!=0; queue @[[api+0x140]]+0x268 {buckets@+0x00,cap@+0x08,head@+0x0c,count@+0x10} */
/*   sync block @queue+0x18 (mutex 0x14095e8d0/0x14095e8f4 bracket, handler 0x14023f3a0 UNLOCKED); pop div @0x14023f0ea; copy-out 0x1408db690 */

/* network_session_host_packet_handler @0x14023f1c0 (FRAG .pdata 7 frags, logical 470B to tail-jmp 0x14023f930): */
/*   inner=[rdx] (r11), type=[inner] @0x14023f1cf: 0->tail peer-create (word[+4] id, qword[+8] ptr); 1->push word[+4] to pending ring @api+0x1f8 {buckets,cap@+8,head@+0xc,count@+0x10} dword elems */
/*   2->scan peer ring @api+0x190 {buf@+0x190,cap@+0x198,head@+0x19c,count@+0x1a0} key word[rec+0x80]==word[inner+4]; counters rec+0x11c/rec+0x120, api+0x14c; desc {hdr+0x18,*hdr+0x18,[hdr+0x20],0} -> 0x14023cc80(rec+0xc0) */
/*   3->same scan then [rec+0x138]=[inner+0x28] */

/* network_session_client_packet_handler @0x14023f3a0 (TRUE .pdata 0x14023f3a0-0x14023f60c, 620B): */
/*   inner=[rdx] (r8), type=[inner] @0x14023f3bb: 1->[self+0x11c]/[api+0x14c]/[self+0x120] counters via hdr+0x10, desc {hdr+8,*hdr+8,[hdr+0x10],0} -> 0x14023cc80(self+0xc0), [api+0x41c]=2 */
/*   2->reason [inner+4]: 4 firewall len 0x178 lit 0x140b19180, 5 timeout len 0xf lit 0x140b19098, 6 disconnected len 0x18 lit 0x140b19060, else unknown len 0x18 lit 0x140b190c0; str32 @api+0x420, [api+0x41c]=4 */
/*   0->create-self-peer 0x14023f6b0, [api+0x41c]=3, desc {0x10,8,[api+0x168]} + name-copy [api+0x178] -> handshake 0x14023d590(self+0xd8) */

/* network_player_lookup_by_peer_id @0x14023f610 (NO .pdata GAP, ret @0x14023f652): ring1 @api+0x1c0 {buf@+0x1c0,cap@+0x1c8,head@+0x1cc,count@+0x1d0}, key word[elem+0x80]==(u16)dx; div @0x14023f630 */
/* network_remote_player_lookup_by_peer_id @0x14023f660 (NO .pdata GAP, ret @0x14023f6a2): ring2 @api+0x1d8 {buf@+0x1d8,cap@+0x1e0,head@+0x1e4,count@+0x1e8} (+0x18 twin of ring1), key word[elem+0x80]; div @0x14023f680 */
typedef struct h_network_peer_ring_lookup_hdr {
    void *buckets;        /* ring1 +0x1c0 / ring2 +0x1d8 */
    int32_t cap;          /* +0x08 (api+0x1c8 / api+0x1e0) */
    int32_t head;         /* +0x0c (api+0x1cc / api+0x1e4) */
    int32_t count;        /* +0x10 (api+0x1d0 / api+0x1e8) */
} h_network_peer_ring_lookup_hdr_t;

/* network_session_create_self_peer_record @0x14023f6b0 (TRUE .pdata 0x14023f6b0-0x14023f77f, 207B): alloc 0x1a8 + ctor 0x14023f780; retire old [api+0x188] via 0x1408df350 + sized-free 0x1a8; store [api+0x188]=new; word[new+0x80]=0; str16@new+0x88 "host" (len dword[new+0x90]=4); dword[new+0x118]=0; byte[new+0x1a0]=1 */

/* s380: network peer/player record family (0x1a8 peer, 0xc0 remote) */
typedef struct h_network_peer_record_1a8 {
    uint64_t q00_q30[7];        /* +0x00..+0x37 zero by base ctor */
    uint32_t d38;               /* +0x38 zero (bytes +0x3c..+0x3f unwritten) */
    uint64_t q40_q50[3];        /* +0x40..+0x57 */
    uint8_t b58;                /* +0x58 (bytes +0x59..+0x5f unwritten) */
    uint32_t d60; uint16_t w64; uint32_t d66; uint64_t q6a; uint32_t d72; uint16_t w76; /* +0x60..+0x77 */
    uint64_t holder78;          /* +0x78 holder release target (remote remove) */
    uint16_t peer_id_80;        /* +0x80 key word */
    /* +0x82..+0x87 pad */
    uint64_t name_buf_88;       /* +0x88 str16 buf */
    uint32_t name_len_90;       /* +0x90 */
    uint64_t q98;               /* +0x98 (peer vehicle ptr in disconnect) */
    uint32_t d_a0;              /* +0xa0 (covers a0..a3) */
    uint8_t flag_a1;            /* +0xa1 active filter byte (count_active_peers) */
    uint8_t flag_a2;            /* +0xa2 (remote get-or-create flag2) */
    uint8_t flag_a3;            /* +0xa3 (remote get-or-create flag3) */
    /* +0xa4.. base-zero continues: qwords +0xa4/+0xac/+0xb4 zero; last byte +0xbb */
    uint64_t q_a4; uint64_t q_ac; uint64_t q_b4; /* +0xa4..+0xbb */
    /* +0xbc..0xbf unwritten by base ctor */
    /* +0xc0/+0xd8/+0xf0: three embedded ptr rings {buf,cap,head,count} 0x18 stride (peer ctor) */
    /* +0xc0 ring (self outbound), +0xd8 ring (inbound flush source), +0xf0 ring */
    uint64_t q_108;             /* +0x108 holder ptr (disconnect type4 target) */
    uint64_t q_110; uint64_t q_118; uint64_t q_120; /* +0x110..+0x127 (q118 zeroed by insert) */
    uint32_t d_128;             /* +0x128 last-send bytes (client flush) */
    uint64_t q_130; uint32_t d_138; /* +0x130/+0x138 */
    uint64_t q_140;             /* +0x140 steam_id (insert stamp) */
    uint64_t q_148; uint64_t q_150; uint32_t d_158; uint64_t q_160; /* +0x148..+0x167 */
    uint32_t d_168;             /* +0x168 = 0x101 at peer ctor */
    uint8_t b_16c;              /* +0x16c */
    uint64_t q_170; uint64_t q_178; uint32_t d_180; uint64_t q_188; uint64_t q_190; uint32_t d_198; uint8_t b_1a0; /* +0x170..+0x1a0 */
    /* remote record alloc size 0xc0 ends at +0xbb (peer 0x1a8 continues above) */
} h_network_peer_record_1a8;
typedef struct h_network_api_rings {
    void *host_holder;          /* +0x138 (dec; host dtor 0x14018e320) */
    void *client_holder;        /* +0x140 (dec; client dtor 0x14018e1a0) */
    uint32_t bytes_sent_148;    /* +0x148 cumulative */
    uint8_t session_live_150;   /* +0x150 teardown gate */
    void *scratch_158;          /* +0x158 stream scratch (client flush) */
    void **peer_ring_190;       /* +0x190 buf; cap+0x198 head+0x19c count+0x1a0 */
    void **vehicle_queue_1a8;   /* +0x1a8 buf; cap+0x1b0 head+0x1b4 */
    void **player_ring_1c0;     /* +0x1c0 buf; cap+0x1c8 head+0x1cc count+0x1d0 */
    void **remote_ring_1d8;     /* +0x1d8 buf; cap+0x1e0 head+0x1e4 count+0x1e8 */
    void *self_peer_188;        /* +0x188 (peer record 0x1a8) */
    uint32_t state_41c;         /* +0x41c session state (client handler) */
    /* +0x340: ring cleared by teardown via 0x1408d3f20 */
} h_network_api_rings;

/* s381: CONFLICTS:816-:823 host flush + chat/Lua admin actions + partial tail dtor */
typedef struct h_network_player_record_1c0 {
    uint16_t peer_id_80;        /* +0x80 peer key word (find by word==peer_id) */
    uint64_t name_buf_88;       /* +0x88 str16 name buf (chat broadcast concat src) */
    uint8_t admin_flag_a2;      /* +0xa2 add/remove_admin store; sender gate at applier callers */
    uint8_t auth_flag_a3;       /* +0xa3 add/remove_auth store */
    void *envelope_108;         /* +0x108 holder/envelope; +0x18 ring = chat enqueue target 0x14022b6e0 */
    uint64_t steam_id_140;      /* +0x140 steam id (admin/ban/auth queue values) */
} h_network_player_record_1c0;
typedef struct h_network_api_admin_queues {
    void **disconnect_peer_queue_1f8; /* +0x1f8 u32 queue {buf@+0,cap+8,head+0xc,count+0x10} kick/ban append (grow 0x1408e7fa0) */
    void *server_config_210;    /* +0x210 config (steam-add 23e090 / is_listed 23e150 base) */
    void **admin_steam_queue_2a0; /* +0x2a0 qword queue {buf,cap+0x2a8,head+0x2ac,count+0x2b0} */
    void **ban_steam_queue_2b8; /* +0x2b8 qword queue (ban insert; grow 0x1408e2260) */
    void **auth_steam_queue_318; /* +0x318 qword queue {count+0x328} (add_auth append / remove_auth shift) */
    void **client_holder_ring_120; /* +0x120 holder ring (partial-tail clear 0x1408dafd0) -- host/client naming per A addendum, H records offset only */
    void **host_holder_ring_108; /* +0x108 holder ring (partial-tail clear 0x1408db0b0) */
} h_network_api_admin_queues;

/* s382: CONFLICTS:851/:852/:853/:858/:729/:665/:634/:619 config dtor + player release + api tail + scissor pop_push + battery push + 3 GAP codecs */
typedef struct h_server_config_embedded {
    void *str0_ptr_00;          /* +0x00 str16 ptr (len+0x08) free iff nonnull */
    void *str1_ptr_18;          /* +0x18 str16 ptr (len+0x20) free iff nonnull */
    void *str2_ptr_30;          /* +0x30 str16 ptr (len+0x38) free iff nonnull */
    void *str3_ptr_50;          /* +0x50 str16 ptr (len+0x58) free iff nonnull */
    void **queue_90;            /* +0x90 buf; cap+0x98 headcount qword+0x9c */
    void **queue_a8;            /* +0xa8 buf; cap+0xb0 headcount qword+0xb4 */
    void **queue_c0;            /* +0xc0 buf; cap+0xc8 headcount qword+0xcc */
    void *sub_d8;               /* +0xd8 sub-clear 0x1408d3d40 */
    void *sub_f0;               /* +0xf0 sub-clear 0x1408d3d40 */
    void **queue_108;           /* +0x108 auth buf; cap+0x110 headcount qword+0x114 */
} h_server_config_embedded;
typedef struct h_network_player_holder_obj {
    uint64_t name_buf_88;       /* +0x88 str free iff nonnull (len word+0x90 zeroed) */
    void *holder_78;            /* +0x78 holder (&holder tail 0x1408eca40, edx=0) */
} h_network_player_holder_obj;
typedef struct h_global_scissor_ring {
    void **buf_28;              /* 0x140cefe28 global buf (rect elems 0x10 stride) */
    uint32_t cap_30;            /* 0x140cefe30 cap (divisor in loop) */
    uint32_t idx_34;            /* 0x140cefe34 head/idx */
    uint32_t count_38;          /* 0x140cefe38 count */
} h_global_scissor_ring;
typedef struct h_s2c_set_vehicle_battery_level_evt {
    uint16_t broadcast_10;      /* +0x10 = 0xffff (maker overwrite) */
    int32_t i32_14;             /* +0x14 a (r8d) */
    int32_t i32_18;             /* +0x18 b (r9d) */
    uint64_t pair_1c;           /* +0x1c 8B from triple ptr */
    int32_t i32_24;             /* +0x24 [triple+8] */
    float f32_28;               /* +0x28 float (stack58) */
} h_s2c_set_vehicle_battery_level_evt;
/* s383: server-list-entry UI vslot legs + texture/rounded-rect UI + shared S2C codecs (first-commissioned fresh; offsets verbatim from bodies). */
typedef struct h_server_list_entry_obj {
    void *handler50;            /* +0x50 child forwarded by slot0x100 @0x242d74 */
} h_server_list_entry_obj;
typedef struct h_ui_parent_links {
    void *link188;              /* parent ctx +0x188 cleared iff ==self in detach @0x242d10 */
    void *link190;              /* parent ctx +0x190 cleared iff ==self in detach @0x242d00 */
} h_ui_parent_links;
typedef struct h_ui_texture_slot_obj {
    void *slot60;               /* +0x60 resolved slot ptr [[ctx+0x148]+idx*0x20]+0x18 @0x244f1b-20 */
    char *str68_ptr_len;        /* +0x68 cached string bytes (17ca10/9a1120) @0x244e8a-a3 */
    uint32_t len70;             /* +0x70 cached len (compare gate @0x244e60) */
    uint8_t bounds78[16];       /* +0x78 xmmword bounds [res+0x14] @0x244f24-29 */
} h_ui_texture_slot_obj;
typedef struct h_ui_rounded_rect_obj {
    float x10;                  /* +0x10 pos x (gate @0x24605c) */
    float y14;                  /* +0x14 pos y (gate @0x246071) */
    void *quad60;               /* +0x60 passed to sorted-insert tail @0x24609e */
    float auxb0;                /* +0xb0 stack-float gate @0x246078 */
} h_ui_rounded_rect_obj;
typedef struct h_s2c_shared_u16_6i32_evt {
    uint16_t u16_10;            /* +0x10 sender */
    int32_t i32_14;             /* +0x14 */
    int32_t i32_18;             /* +0x18 */
    int32_t i32_1c;             /* +0x1c */
    int32_t i32_20;             /* +0x20 */
    int32_t i32_24;             /* +0x24 */
    int32_t i32_28;             /* +0x28 (tail; bits raw, floats only in makers) */
} h_s2c_shared_u16_6i32_evt;
typedef struct h_s2c_shared_u16_7i32_evt {
    uint16_t u16_10;            /* +0x10 sender */
    int32_t i32_14;             /* +0x14 */
    int32_t i32_18;             /* +0x18 */
    int32_t i32_1c;             /* +0x1c */
    int32_t i32_20;             /* +0x20 */
    int32_t i32_24;             /* +0x24 */
    int32_t i32_28;             /* +0x28 */
    int32_t i32_2c;             /* +0x2c tail (streamed; s280/s471 correction stands) */
} h_s2c_shared_u16_7i32_evt;
typedef struct h_s2c_attach_seat_evt {
    uint16_t u16_10;            /* +0x10 sender (SECOND on wire) */
    int32_t i32_14;             /* +0x14 (FIRST on wire) */
    int32_t i32_18;             /* +0x18 */
    int32_t i32_1c;             /* +0x1c */
    int32_t i32_20;             /* +0x20 */
    int32_t i32_24;             /* +0x24 */
    int32_t i32_28;             /* +0x28 */
} h_s2c_attach_seat_evt;
typedef struct h_s2c_detach_ladder_evt {
    uint16_t u16_10;            /* +0x10 sender */
    int32_t i32_14;             /* +0x14 */
    uint64_t qword18;           /* +0x18 12B block low */
    int32_t i32_20;             /* +0x20 12B block high */
} h_s2c_detach_ladder_evt;
typedef struct h_s2c_attach_scope_evt {
    uint16_t u16_10;            /* +0x10 sender */
    int32_t i32_14;             /* +0x14 */
    int32_t i32_18;             /* +0x18 */
    int32_t i32_1c;             /* +0x1c */
    int32_t i32_20;             /* +0x20 */
    int32_t i32_24;             /* +0x24 tail */
} h_s2c_attach_scope_evt;
typedef struct h_s2c_shared_u16_2i32_evt {
    uint16_t u16_10;            /* +0x10 sender */
    int32_t i32_14;             /* +0x14 */
    int32_t i32_18;             /* +0x18 tail */
} h_s2c_shared_u16_2i32_evt;
typedef struct h_s2c_id_blob_evt {
    int32_t id10;               /* +0x10 id lane (silent-skip on short) */
    void *blob18_ptr;           /* +0x18 blob ptr (via 188f40 helper) */
    int32_t blob20_len;         /* +0x20 blob len dword */
} h_s2c_id_blob_evt;
/* s384: text-element + label lane + colour-apply + file-grid/capsule ctors + pulse/set-active (first-commissioned fresh; offsets verbatim from bodies). */
typedef struct h_ui_text_elem {
    float fx10;                 /* +0x10 draw-info x (slot1 @0x246cc3 / slot4 @0x246e23) */
    float fy14;                 /* +0x14 draw-info y (slot1 @0x246cb6 / apply @0x247197) */
    void *str58_ptr;            /* +0x58 cached str16 bytes (246f2c) */
    uint32_t len60;             /* +0x60 cached len (gate @0x246f14) */
    uint32_t colour68;          /* +0x68 colour dword (apply copies to +0xb0 @0x24715e) */
    uint8_t alpha6c;            /* +0x6c alpha byte (slot4 /255 @0x246e57) */
    float a70;                  /* +0x70 layout (slot1 pair @0x246ccb) */
    float a74;                  /* +0x74 layout */
    uint32_t a78;               /* +0x78 dword */
    uint8_t flag7c;             /* +0x7c second-pair gate (slot1 @0x246d1e) */
    uint8_t subobj80[0x28];     /* +0x80 draw-info block (0x1ba790 target) */
    void *texa8;                /* +0xa8 texture obj (slot4 quad / slot2 free gate @0x246c20) */
    uint32_t b0;                /* +0xb0 colour copy (apply @0x24715e) */
    uint8_t b4;                 /* +0xb4 zeroed in apply @0x247168 */
} h_ui_text_elem;
typedef struct h_ui_element_capsule_tooltip_obj {
    uint8_t pulse70;            /* +0x70 pulse-active byte (gate @0x2483ff, clear @0x2485b5) */
    uint8_t alpha71;            /* +0x71 alpha from colour>>24 (ctor @0x248070) */
    uint8_t ease72;             /* +0x72 easing low byte */
    uint8_t ease73;             /* +0x73 easing high byte */
    float pos74;                /* +0x74 eased pos out (pulse store @0x248561) */
    float base78;               /* +0x78 pos base */
    uint32_t dur80;             /* +0x80 pulse duration (counter compare @0x248442) */
    uint32_t counter84;         /* +0x84 pulse counter (inc @0x248412) */
    uint32_t colour88;          /* +0x88 colour dword (ctor @0x248081) */
    uint32_t active8c;          /* +0x8c active dword (set-active @0x248864) */
    uint32_t width90;           /* +0x90 eased width out (pulse @0x2484cd) */
    float anchor94;             /* +0x94 anchor (mode offsets @0x248583) */
    float anchor98;             /* +0x98 anchor */
    uint32_t mode9c;            /* +0x9c mode 0..3 (switch @0x248556) */
    uint16_t word_a0;           /* +0xa0 =0x100 (ctor @0x2480ac) */
} h_ui_element_capsule_tooltip_obj;
typedef struct h_file_grid_row_obj {
    float x08;                  /* +0x08 pos x */
    float y0c;                  /* +0x0c pos y */
    float w10;                  /* +0x10 */
    float h14;                  /* +0x14 [rsp+0x70] */
    uint32_t flag18;            /* +0x18 =1 */
    uint16_t flag1c;            /* +0x1c =1 */
    uint8_t zero1e;             /* +0x1e =0 */
    uint32_t one28;             /* +0x28 =1.0f bits 0x3f800000 */
    uint8_t sign48;             /* +0x48 sign byte (0>w comiss) */
    uint8_t sign49;             /* +0x49 sign byte (0>h comiss) */
    uint32_t arg4a;             /* +0x4a [rsp+0x58] */
    uint32_t arg58;             /* +0x58 [rsp+0x98] */
    uint8_t ff5c;               /* +0x5c =0xff */
    uint32_t arg80;             /* +0x80 [rsp+0x90] */
    void *str88_ptr;            /* +0x88 str16 bytes */
    uint32_t str90_len;         /* +0x90 str16 len */
    void *arg98;                /* +0x98 [rsp+0x88] */
} h_file_grid_row_obj;
/* s385: capsule slot0 + rotation draw + press-guard + pause-label + slider family + base-pulse + loading ctor + save-slot build (first-commissioned fresh; offsets verbatim from bodies). */
typedef struct h_ui_rotation_image_obj {
    float scale14;              /* +0x14 scale (draw @0x249a70) */
    void *str58_ptr;            /* +0x58 image str16 bytes (draw r8 @0x249c9e) */
    uint32_t len60;             /* +0x60 cached len */
    float colour74;             /* +0x74 colour dword (draw @0x249cb1) */
    float angle70;              /* +0x70 angle (sin/cos @0x249aee/afb) */
    uint8_t alpha88;            /* +0x88 alpha byte (draw /255 @0x249c93) */
} h_ui_rotation_image_obj;
typedef struct h_ui_point_button_press_obj {
    uint8_t press1e;            /* +0x1e pressed/suppress byte (guard @0x24abb9) */
    void *child50;              /* +0x50 child (slot+0x100 call @0x24abd9) */
    uint8_t enablea0;           /* +0xa0 enable gate (guard @0x24abaa) */
    uint32_t markeda4;          /* +0xa4 =1 press mark (@0x24abe2) */
    void *soundctxe8;           /* +0xe8 sound arg (0x1e3660 rdx @0x24ac01) */
} h_ui_point_button_press_obj;
typedef struct h_ui_slider_obj {
    float w10;                  /* +0x10 track width (setter span @0x24e9c9) */
    void *child60;              /* +0x60 thumb child (setter [rax+8] @0x24e9db) */
    float min68;                /* +0x68 min (getter @0x24ea4c / setter clamp) */
    float max6c;                /* +0x6c max (getter @0x24ea56) */
    float step70;               /* +0x70 step (quantize gate @0x24ea6e) */
    float pos74;                /* +0x74 fraction pos (getter read @0x24ea72; setter store @0x24ea18) */
    void *fmt78;                /* +0x78 format str16 (refresh rdi @0x24eb42) */
    void *container90;          /* +0x90 relayout target (refresh tail @0x24eba9) */
    void *label98;            /* +0x98 label elem (refresh set-text @0x24eb3b) */
} h_ui_slider_obj;
typedef struct h_ui_element_base_pulse_obj {
    float cur60;                /* +0x60 current x (lerp store @0x2513de) */
    float cur64;                /* +0x64 current y (lerp @0x2513f1) */
    float cur68;                /* +0x68 current z (lerp @0x251404) */
    float tgt6c;                /* +0x6c target pair (movsd @0x2513ae) */
    uint8_t scale75;            /* +0x75 scale byte -> tail r8d @0x2513d0 */
    uint8_t mode81;             /* +0x81 mode byte (target pick @0x251385) */
} h_ui_element_base_pulse_obj;
typedef struct h_ui_save_slot_view_obj {
    void *namee8;               /* +0xe8 save name str bytes (append rdx @0x25257d) */
    uint32_t lenf0;             /* +0xf0 save name len (@0x252543) */
    uint8_t pending119;         /* +0x119 =1 pending store (@0x2525c7) */
} h_ui_save_slot_view_obj;
/* s386: file-list hit-test/create family + pause create twins + relabel tail + help-ring sum + async poll (first-commissioned fresh; offsets verbatim from bodies). */
typedef struct h_ui_file_list_container_obj {
    void *ring58_buf;           /* +0x58 row ring buf (hit-test @0x2552ea / register @0x8fb11e) */
    uint32_t ring58_cap60;      /* +0x60 ring cap/divisor (div [rsi+0x60] @0x2552e7) */
    uint32_t ring58_head64;     /* +0x64 ring head */
    uint32_t ring58_count68;    /* +0x68 ring count (loop bound @0x255394) */
    float row_h70;              /* +0x70 row height/step (create @0x2578a1 / gap-height @0x2570d3) */
    float row_step78;           /* +0x78 row step (frag2 cursor @0x257c15) */
    void *inner80;              /* +0x80 inner container (row-create rsi @0x257858) */
    uint32_t pick_d0;           /* +0xd0 pick state (hit-test gate/test @0x255340, store 3 @0x2553b0) */
} h_ui_file_list_container_obj;
typedef struct h_ui_file_list_row_obj {
    float y0c;                  /* +0x0c row y (hit-test rowY @0x2552f2) */
    void *child88;              /* +0x88 child (hit [child+0x1c] @0x25533c) */
    uint32_t id90;              /* +0x90 dword arg5 (store @0x257987) */
    float h14;                  /* +0x14 row height (hit rowH @0x255303) */
    uint8_t flag11a;            /* +0x11a suppress byte (hit gate @0x255325) */
    uint8_t flag11b;            /* +0x11b hit-mark byte (hit set @0x255335, clear @0x255387) */
    void *name70_ptr;           /* +0x70 name str16 (copy @0x257934) */
    void *desc80_ptr;           /* +0x80 desc str16 (copy @0x257968) */
} h_ui_file_list_row_obj;
typedef struct h_ui_pause_confirm_obj {
    float height14;             /* +0x14 abs height (relabel store @0x25c339) */
    void *child98;              /* +0x98 child ([[c+0x98]+0xc] @0x25c2cd, [..+0x14] read @0x25c2db) */
    void *childa0;              /* +0xa0 child ([[c+0xa0]+0xc] @0x25c2bf) */
    void *childa8;              /* +0xa8 child (gap store @0x25c2f3) */
    void *childb8;              /* +0xb8 child (zero store @0x25c2b1) */
    void *childd0;              /* +0xd0 child (creep store if present @0x25c31f) */
    void *childd8;              /* +0xd8 child (creep store + dl=1 @0x25c30c) */
} h_ui_pause_confirm_obj;
typedef struct h_ui_help_ring_owner_obj {
    void *arr78;                /* +0x78 ring buf (sum @0x266225) */
    uint32_t cap80;             /* +0x80 ring cap/divisor (div [rbp+0x80] @0x26621f) */
    uint32_t head84;            /* +0x84 ring head */
    uint32_t count88;           /* +0x88 ring count (loop bound @0x266210) */
} h_ui_help_ring_owner_obj;
typedef struct h_ui_help_ring_elem_inner_obj {
    float top14;                /* +0x14 top (wide-add [rbx+0x14] @0x26626f) */
    void *hit58;                /* +0x58 hit-test child (slot+8 @0x266264) */
    void *hit88;                /* +0x88 hit-test child (slot+8 @0x266244) */
    void *hitb8;                /* +0xb8 hit-test child (slot+8 @0x266255) */
    uint8_t skip_e8;            /* +0xe8 skip byte (wide-add leg @0x266231) */
} h_ui_help_ring_elem_inner_obj;
typedef struct h_ui_async_poll_owner_obj {
    void *ring1_arr00;          /* +0x00 ring1 buf (pick @0x26638c) */
    uint32_t ring1_cap08;       /* +0x08 ring1 cap/divisor (div @0x266389) */
    uint32_t ring1_head0c;      /* +0x0c ring1 head */
    uint32_t ring1_count10;     /* +0x10 ring1 count (submit gate @0x26636a) */
    void *ring2_arr18;          /* +0x18 ring2 buf (@0x26640a) */
    uint32_t ring2_cap20;       /* +0x20 ring2 cap/divisor (divs @0x2663db/@0x266407) */
    uint32_t ring2_head24;      /* +0x24 ring2 head (loads only @0x2663d2/@0x266400) */
    uint32_t ring2_count28;     /* +0x28 ring2 count (walk gate @0x2663ed) */
    uint32_t last_move30;       /* +0x30 last-move ms (@0x266372 read, @0x2663e6 store) */
    uint32_t anchor34;          /* +0x34 60s ratchet (@0x26635a) */
} h_ui_async_poll_owner_obj;
typedef struct h_ui_async_poll_elem_obj {
    void *done_ptr_e0;          /* +0xe0 done-len gate dword [elem+0xe0] (@0x26641e) */
    void *name_e8;              /* +0xe8 done-name bytes (dead-copy src @0x26644f) */
    uint32_t len_f0;            /* +0xf0 done-name len (dead-copy len+1 @0x266431) */
} h_ui_async_poll_elem_obj;
/* s387: http-manager task ctor/dtor + env packet builder rings + settings ctor/load/save/reset cluster (first-commissioned fresh; offsets verbatim from bodies). */
typedef struct h_http_task_obj {
    uint32_t unk08;             /* +0x08 zeroed in ctor (@0x2664cf) */
    uint8_t sync10[0x50];       /* +0x10 mutex@+0x10 (95e8a0 edx=2 @0x2664e3) + signal@+0x60 vt 0x140b10258 + CV@+0x68 (95ebec @0x266500) */
    uint8_t unk_b0;             /* +0xb0 byte zero (@0x266506) */
    void *str_b8_buf;           /* +0xb8 str16 buf (17b550 reset @0x266525; free @0x2665d0) */
    uint32_t str_b8_len;        /* +0xc0 str16 len (zeroed @0x2665d5) */
    void *str_c8_buf;           /* +0xc8 str16 buf (reset @0x266539; free @0x2665b8) */
    uint32_t str_c8_len;        /* +0xd0 str16 len (zeroed @0x2665bd) */
    uint32_t id_d8;             /* +0xd8 default id 0x50 (@0x26653f) */
    uint32_t timeout_dc;        /* +0xdc timeout_ms 10000 (low half of qword 0x2710 @0x266549) */
    uint32_t status_e0;         /* +0xe0 status (high half of qword @0x266549, =0) */
    void *str_e8_buf;           /* +0xe8 str16 buf (reset @0x266562; free @0x2665a0) */
    uint32_t str_e8_len;        /* +0xf0 str16 len (zeroed @0x2665a5) */
} h_http_task_obj;
typedef struct h_settings_obj {
    uint32_t flags00;           /* +0x00 flags (ctor 0 @0x277d49; reset bits0/1 clr bit2 set @0x278862; loader int def0 @0x278337) */
    uint8_t muted04;            /* +0x04 muted_sfx (ctor dword 0x1010000 @0x277d4b; reset word0 @0x27888e; loader bool def0 @0x278395) */
    uint8_t muted05;            /* +0x05 muted_music (same sites) */
    uint8_t hud_clock06;        /* +0x06 hud_pinned_clock (ctor byte via 0x1010000; reset word 0x101 @0x2788e6; loader bool def1 @0x2784d8) */
    uint8_t hud_names07;        /* +0x07 hud_pinned_player_names (same) */
    uint32_t hud_labels08;      /* +0x08 hud_pinned_data_labels int (ctor 1 @0x277d52; reset 1 @0x2788f3; loader def1 @0x278547) */
    uint32_t hud_hints0c;       /* +0x0c hud_pinned_keybind_hints (ctor 1 @0x277d59; reset dword1 @0x2788ec; loader bool def1 @0x278529) */
    uint8_t hud_hide0d;         /* +0x0d hud_pinned_hide_chat (loader bool def0 @0x27850e; ctor/reset do not write -- reset NEVER writes +0xd per D:1199) */
    uint8_t vid_tut0e;          /* +0x0e video_tutorials (loader def0 @0x27857d) */
    uint8_t tut_done0f;         /* +0x0f tutorial_completed (loader def0 @0x278562) */
    uint8_t autosave_dis10;     /* +0x10 autosave_disabled (ctor byte0 @0x277d60; reset byte0 @0x278901; loader def0 @0x278598) */
    float vol_master14;         /* +0x14 volume_master (ctor/reset 1.0f; loader def 0.0f @0x2783cc) */
    float vol_sounds18;         /* +0x18 volume_sounds (ctor/reset 1.0f; loader def 0.0f @0x2783e8) */
    float vol_env1c;            /* +0x1c volume_environment (ctor/reset 1.0f; loader def 0.0f @0x278404) */
    float vol_music20;          /* +0x20 volume_music (ctor/reset 1.0f; loader def 0.0f @0x278420) */
    float vol_voice24;          /* +0x24 volume_voice (ctor/reset 1.0f; loader def 1.0f @0x27843c) */
    uint8_t mouse_smooth28;     /* +0x28 mouse_smoothing (ctor/reset byte1; loader bool def1 @0x27869f) */
    float mouse_sens2c;         /* +0x2c mouse_sensitivity (ctor 0x3e4ccccd=0.2f @0x277d8b; reset 0x3dcccccd=0.1f @0x278867; loader def 0.0f @0x278356) */
    float mouse_aspect30;       /* +0x30 mouse_aspect (ctor/reset 1.0f; loader def 1.0f @0x27837a) */
    uint32_t fov_fp34;          /* +0x34 fov_first_person (ctor/reset 70; loader def 70 @0x278648) */
    uint32_t fov_fpveh38;       /* +0x38 fov_first_person_vehicle (ctor/reset 70; loader def 70 @0x278666) */
    uint32_t fov_tp3c;          /* +0x3c fov_third_person (ctor qword 0x46 @0x277da7 covers +0x40 too; reset dword70 @0x278887; loader def70 @0x278684) */
    float phys_ts40;            /* +0x40 physics_timestep float (ctor int-bits 70 via qword; reset int-0 @0x2788fa; loader def 0.0f @0x278720; reader snap exact {60,120,180} else 0 @0x278228-49) */
    uint8_t wildlife44;         /* +0x44 wildlife (ctor/reset byte1; loader bool def1 @0x27873b) */
    uint32_t data_ver48;        /* +0x48 data_version (ctor/reset 5; loader def0 @0x278457; reader version dispatch @0x2781ae) */
    void *resume50_buf;         /* +0x50 resume_save_name str16 (ctor 17b550; reset empty-assign @0x2788ca; loader def "" @0x2784ab) */
    uint32_t resume50_len;      /* +0x58 resume len */
    void *issue60_buf;          /* +0x60 issue_id str16 (ctor 17b550 @0x277dd6; reset locale copy @0x278993; loader def "" @0x278603; locale tail src @0x2787d4) */
    uint32_t issue60_len;       /* +0x68 issue len (locale gate cmp @0x2787ca) */
    uint8_t editor_pref70[0x60];/* +0x70 editor_preferences subobj (ctor 277940 @0x277de0; loader 8fd3c0 @0x2785ac) */
    uint32_t cam_mode_d0;       /* +0xd0 third_person_camera_mode (ctor 0 @0x277de6; reset 0 @0x27890c; loader 93dbd0 @0x2786b1) */
    uint8_t def_appear_d4;      /* +0xd4 default_appearance present byte (ctor 1 @0x277e41 + 273780; loader 8fd750 @0x2786c8) */
    uint8_t appear_fill_d5[0x80];/* +0xd5..+0x154 ctor -1 qword fill @0x277df3-2b + zero tails @0x277e33-3d */
    uint32_t slot_veh154;       /* +0x154 editor_autosave_slot_vehicle (ctor zeroed @0x277e49; reset qword0 @0x278905; loader def0 @0x2786e6) */
    uint32_t slot_micro158;     /* +0x158 editor_autosave_slot_microprocessor (reset qword covers; loader def0 @0x278704) */
    void *lang160_buf;          /* +0x160 language_file_name str16 (ctor empty-copy @0x277e68; reset empty @0x278922; loader def "" @0x278792) */
    uint32_t lang160_len;       /* +0x168 language len */
    uint32_t lang_store170;     /* +0x170 language_file_store (ctor/reset 1; loader def1 via 8f3920 @0x2787c5) */
} h_settings_obj;
/* s387: env packet builder stack rings (26f980): three T4 dword rings at [rbp-0x38]{arr,cap@-0x30,head@-0x2c,count@-0x28} + [rbp-0x50]{arr,cap@-0x48,head@-0x44 manual-advance @0x26fe7e,count@-0x40} + [rbp-0x20]{arr,cap@-0x18,head@-0x14 teardown-only,count@-0x10}; grower 0x1408e7fa0 max(2cap,0x20) edi-seed @0x26f9bb; cap-divs mask-eligible per J:1315, data/count divs STAY DIV (fresh split in s387 finding 3). Read-mode ctx dl=0 [rsp+0x60] (278050 @0x278176), write-mode dl=1 (277eb0 @0x277ef5); both via 0x140190570 + node-build 0x1408fd210; field loader 2782f0 sole caller 8fd210 @0x8fd39d. */
/* s388: application-data lifecycle + graphics-config persistence cluster (first-commissioned fresh; offsets verbatim from bodies). */
typedef struct h_vec70_block {
    void *s10_buf;              /* +0x10 guarded-free slot (free iff dword +0x18!=0 @0x140278e0f-1e; zeroed on free) */
    uint32_t s18_len;           /* +0x18 len (zero branch zeroes qword +0x1c @0x140278e33) */
    /* +0x20 count zeroed on free path @0x140278e28 */
    void *vec28_buf;            /* +0x28 str16_vector ring buf (8d6f20 resize-clear @0x140278e09) */
    void *vec38_buf;            /* +0x38 str16_vector ring buf (8d6f20 @0x140278dfd) */
    void *ring48_buf;           /* +0x48 ptr_ring_0x28_strpair_buf (8d2a90 clear @0x140278df1) */
} h_vec70_block;
/* Absolute offsets from dtor args (clear_a arg=container+0x50, clear_b arg=container+0x4ed8): ring +0x108, vecs +0xf8/+0xe8, str16 +0xd0 (via origin math); clear_a frees +0x160/+0x168,+0x60/+0x68,+0x50/+0x58 rel; clear_b frees +0x48/+0x50,+0x30/+0x38,+0x20/+0x28,+0x10/+0x18,+0x00/+0x08 rel. */
typedef struct h_graphics_cfg {
    uint32_t flags00;           /* +0x00 flags (hub def 0x7e @0x14027a15f; loader loop or 0x30/0x40 + inc +0x44 @0x140279b84/bcf) */
    uint32_t shadow_q04;        /* +0x04 shadow_quality (ctor 4 @0x140279930; hub def 4 @0x14027a1c2) */
    uint32_t shadow_r08;        /* +0x08 shadow_resolution (ctor 3 @0x140279937; hub def 3 @0x14027a1e0) */
    uint32_t ssao0c;            /* +0x0c ssao_quality (ctor 2 @0x140279929; hub def 2 @0x14027a1a4) */
    uint32_t lightvol10;        /* +0x10 light_volume_quality (ctor 2 @0x14027995c; hub def 2) */
    uint32_t tree14;            /* +0x14 tree_quality (ctor 2 @0x140279963; hub def 2) */
    uint32_t monitor18;         /* +0x18 monitor_quality (ctor 2 @0x14027996a; hub def 2) */
    uint32_t view1c;            /* +0x1c view_distance (ctor 0x1f40 @0x140279946; hub clamp [4000,20000] @0x14027a363-76) */
    uint32_t shake20;           /* +0x20 camera_shake (ctor 0x64 @0x14027994d; hub clamp <=100 @0x14027a383-88) */
    uint64_t aa24;              /* +0x24 antialiasing_mode (ctor qword 1 covers +0x24/+0x28 @0x14027993e) */
    uint32_t fps28;             /* +0x28 fps_limit_level (same qword; =0) */
    uint32_t resx2c;            /* +0x2c resolution_x (defaults: monitor-rect copy @0x1402799ce-d3; loader force 0x500 @0x140279bf7) */
    uint32_t resy30;            /* +0x30 resolution_y (defaults copy @0x1402799d6-d9; loader force 0x2d0 @0x140279bff) */
    uint64_t winmode34;         /* +0x34 window_mode (ctor qword 1 covers +0x34/+0x38 @0x140279954) */
    uint32_t palette38;         /* +0x38 color_palette */
    uint32_t blood3c;           /* +0x3c blood_level */
    uint32_t parts40;           /* +0x40 particles_level */
    uint32_t version44;         /* +0x44 version (ctor qword 0xa @0x140279971; loader tag-loop counter) */
    uint32_t writekey48;        /* +0x48 write_key stamp (rand probe @0x140279d01-17) */
} h_graphics_cfg;
/* TLS palette table @0x140d01010 (accessor 0x140279810, guard 0x140cff620, init 0x140278e40): sel-ptr @+0x00 (hub writes base+palette*0x60 @0x14027a35b), vec base @[tls+8], len/cap word. Element stride 0x60: name ptr +0, name_len +8, argb dwords +0x10..+0x54. */
/* c_application_data 0x5008 (ctor 0x14027a4e0): settings @+0x50 (0x140277d30), network api @+0x280 (0x14023e580), piracy subobj @+0x4f38 (vt 0x140b747d0, name piracy @0x140b51af0), callback subobj @+0x4fe8 (vt 0x140b76560, register iff byte+8 bit0), countdown @+0x4fe0, graphics defaults @+0x1c8 (independent copy from h_graphics_cfg file); rings @+0x10/+0x28, anchors @+0x40/+0x44=time_ms. Dtor 0x14027d2f0 reverse-teardown (see finding); scalar-dtor 0x14027d2b0 sized-free 0x5008. */
/* s389: audio library / music-holder cluster (first-commissioned fresh; offsets verbatim from bodies). */
typedef struct h_audio_library_entry {
    void *name_buf;             /* +0x00 str16 data ptr ([entry+8] len, [entry+0xc] cap; ctor 288f40 zeroes, copy 288fc0/assign 289030 memcpy len+1) */
    uint32_t name_len08;        /* +0x08 name len (assign copy [dst+8]=[src+8] @0x14028906b) */
    uint32_t name_cap0c;        /* +0x0c name cap (reserve edx @0x140289040) */
    void *holder10;             /* +0x10 refcounted holder ptr (8ecde0 assign target @0x14028906e / 8d9470 release in dtor 288f80 @0x140288f96) */
} h_audio_library_entry;
/* holder: fixed 506-entry array [holder+0x00..0x2f58] stride 0x18 (bulk 27e980 sole writer via 289030), hash ring header @holder+0x2f70 {buckets ptr +0x2f70, cap +0x2f78, head +0x2f7c, count +0x2f80} (probe 27e4b0/27e6e0 div r12d @0x14027e514/65d, @0x14027e744/8f8); holder embeds: game scene+0x17c8 -> holder=scene+0x17e8=app+0x138a8 (leaf 288f30 base), music holder-init 2897b0 builds map at holder+0x20 (95c9f8 elem 0x18 buckets 0x1fa hash 288f40 dtor 288f80), [holder+0x18]=0x140d066c0 shared music globals. */
/* music mgr (289280/2895e0/289590): +0x00 tick rate (init 60 @0x1402890a6 per D), +0x48 music_gain (set-gain store @0x140289594, switch seed load @0x1402896db), +0x4c current_id (guard cmp @0x140289610), +0x50 holder slot ([*[mgr+0x50]] chan: +0x18 src ptr, +0x20 buckets, +0x28 cap/divisor, +0x2c head, +0x38 played, +0x40 fade_dur, +0x4c/+0x4e flags?, +0x50 state, +0x54 fade_flag, +0x55 alive), +0x58 song0_str16 byte0 (id-indexed theme strings id*16 @+0x08/+0x10), +0x5c counter_elapsed, +0x60 counter_other, +0x68..0x7f prev-snapshot (tail copy @0x140289565-83), +0x80 prev_mode, +0x84 frame_counter (caps 0x8ca0/0x11940), +0x88..0x9f live snapshot, +0xa0 mode. */
/* c_application_transition vt 0x140b15180 (COL 0x140be0a98 TD .?AUc_application_transition@@): slot7=0x14027e330 render_viewport_setup_gl (timed-section viewport/clear setup), slot0=0x140898030, slot1=0x14027d580, slot2=0x14027d600, slot5=0x14027dfd0, slots23-25=0x14027e480/490/4a0; remainder noop 0x14008fce0. */
/* s390: positional audio manager / channel cluster (first-commissioned fresh; offsets verbatim from bodies). */
typedef struct h_audio_channel {
    void *name_buf0;            /* +0x00 str16 data (entry copy 288fc0 @0x14028b363), name_len08 +0x08, name_cap0c +0x0c */
    void *entry_holder10;       /* +0x10 refcounted holder (chan+0x10 in create @0x14028b444 assign) */
    double pos18;               /* +0x18 pos x (r9+0 copy @0x14028b369) */
    double pos20;               /* +0x20 pos y */
    double pos28;               /* +0x28 pos z */
    float dist_min30;           /* +0x30 dist_min (stack arg) */
    float dist_max34;           /* +0x34 dist_max (stack arg; gain_calc denom leg) */
    float gain38;               /* +0x38 gain clamp01 (create @0x14028b321-398) */
    int32_t pitch_num3c;        /* +0x3c (int)(freq*pitch) (create @0x14028b3ae-cd; bdd0 divss numerator @0x28bf24) */
    float field40;              /* +0x40 field40 stack arg */
    uint8_t flag44;             /* +0x44 flag44 byte */
    uint8_t pad45;              /* +0x45..+0x47 pad (zero in create) */
    uint32_t frames4c;          /* +0x4c buffer.frames or 0 (@0x14028b3ec-404) */
    uint8_t playing50;          /* +0x50 playing byte (remove stop gate @0x28b224) */
    uint8_t pad51;              /* +0x51..+0x53 */
    float gain54;               /* +0x54 per-chan attenuation factor (bfd0 write; c1b0 scan compare) */
    uint8_t flag58;             /* +0x58 flag58 byte (lowpass gainhf leg @0x28ae97-class) */
    uint8_t pad59;              /* +0x59..+0x5f */
    void *mgr_backptr60;        /* +0x60 [mgr+8] device mgr (@0x14028b419) */
    void *holder68;             /* +0x68 holder-field ptr (zeroed @0x28b426; c1b0 &chan+0x68 stack arg @0x28c24c) */
} h_audio_channel;
/* c_audio_positional_manager (ctor 0x14028b0c0, vt 0x140b7cf98 COL 0x140bc44a8 TD .?AUc_audio_positional_manager@@): +0x00 vt (single slot 28b210 remove), +0x08 device ptr (write 0 in ctor @0x14028b0de; [mgr+8] device base everywhere), +0x10 ring array ptr, +0x18 ring cap dword (qword zero covers cap+head @0x14028b0e6), +0x1c ring head, +0x20 ring count, +0x28..+0xa7 16-slot holder array (95c9f8 @0x28b10b elem 28c480/dtor 28c490), +0xa8/+0xb0/+0xb8 listener doubles, +0xc0..+0xd8 zero range, +0xe0 dword 0, +0xe4 sounds_gain (NO ctor write; seeded 1.0f game @0x5e7bd3 / menu @0x5f5cc8 per D; mulss readers @0x28be9a/@0x28c244), +0xe8 embedded c_math_blend_value_float_ (blend vt @+0x118/+0x100: [blend+8]=? see ctor: +0x110=1.0f/+0x114=1.0f qword/+0x120=1.0f/+0x124=1.7f/byte+0x12c=2). */
/* env subslot (start 289fb0 / stop 28a160 / set-gain 28d7e0 consumers): +0x00 sound_id dword, +0x04 seek_offset dword (stop zeroes @0x28a1f7; start seek leg @0x28a0df), +0x08 gain float ([sub+8] xmm3 to 289870 @0x289fea), +0x0c playing byte (start gate @0x289fca/stop clear word @0x28a1f1 covers +0x0c/+0x0d), +0x0d seek_pending byte (start clear-only tail @0x28a0d1; NO writer located — dead tail stands per D/I), +0x0e loop byte (start stack byte @0x289fe2), +0x10 positional_mgr ptr, +0x18 holder field (assign 8d9250 @0x28a008 / release 1a9b40 @0x28a229). Count @[[sub+0x10]+0x2fa8] inc @0x28a04d / dec @0x28a232. */
/* sync block ([dev+0x580]): ticket lock helpers 95e8d0 lock / 95ec38 CV-wait / 95e8f4 unlock / 95ebc4 signal / 95ef7c throw; gens +0x98 serving / +0x9c ticket (snapshot inc-wait @0x289918-942 class); AL writes in plays (289870/289a10/289bb0) + stop (28a2b0) + routing (28a610) + lowpass (28ad80/28af80) all execute OUTSIDE the turn (release-before-work idiom, fresh-verified this session). */

/* s391: audio env layer / emitter / profiler-bar cluster (first-commissioned fresh; offsets verbatim from bodies). */
/* env layer (ctor-subslots 0x14028d120 on layer rcx; update 0x14028d410 frag-head/logical ..0x28d7d8; stop 0x14028d2d0 frag-head ..0x28d360; sibling 0x14028d360 SEPARATE): +0x00 enable byte (update cmp @0x28d561), +0x04..+0x08 float range pair (term3 @0x28d511-16), +0x0c..+0x30 float field cluster ([+0x10] fade base, [+0x14]/[+0x24]/[+0x25] gate bytes, [+0x18]/[+0x1c]/[+0x20]/[+0x28]/[+0x2c]/[+0x30] term range floats, [+0x34]/[+0x38]/[+0x3c] crossfade thresholds @0x28d5c1-728), +0x40 floor float (maxss @0x28d531), +0x44 add float (@0x28d50c), +0x48 write-only/local float (store @0x28d56d, mulss reader @0x28d5b7), +0x4c write-only float (sole store @0x28d54d, 0 readers fresh), +0x50 latch byte (stop sets 1 @0x28d351; update gate @0x28d41d; mgr-ctor zeroes per layer), +0x58 layer gain scale (set-gain mulss @0x28d847; seeded 1.0f ALL layers in mgr-ctor incl L1 @0x28db24 bytes c74668 — D fix#143 premise refuted s391), +0x60..+0x11f six subslots stride 0x20: [+0]=sound_id dword, [+8]=gain float ([sub+8]=gain*[layer+0x58]), [+0xc]=playing byte, [+0xd]=seek_pending byte, [+0xe]=loop byte, [+0x10]=mgr backptr qword. */
/* env manager (ctor 0x14028da40, frame env=rsi=rcx): +0x00 vol_state holder qword ([env]=rbp @0x28dc1a), L1@+0x10 (patch window @0x28dac8-db33: [+0x64]=0/+0x68=1.0f are L1+0x54/+0x58), L2@+0x130 (patch @0x28db4f-ba0), L3@+0x250 (patch @0x28dbce-dc35) — layer stride 0x120. */
/* emitter (ctor 0x14028fbc0 58ins / release 0x14028fd10 337B): +0x00/+0x20/+0x40 map heads (95c9f8 elem10 cnt2 ctor 28a530/dtor 28c490); holder pairs (+0x00,+0x08)/(+0x20,+0x28)/(+0x40,+0x48)/(+0x10,+0x18)/(+0x30,+0x38)/(+0x50,+0x58) {holder ptr, owned ptr}; +0x68 publisher dword (zero @0x28fc38; D:1134 publisher census stands elsewhere); +0x70 release-cleared dword (@0x28fe4e); +0x90/+0x94 pitch 1.0 pair (release does NOT touch); +0x98 blend vt 0x140b9fbd8 embed A (+0xb4=20.0f @0x28fc82, +0xbc/qword bitfields), +0xc8 blend vt embed B (identical qword store @0x28fcaa); +0xe4=10.0f @0x28fcbf, +0xf8 dword 0. */
/* sfx descriptor (load 0x14028fa80): +0x00 name string16 (sfx_name), +0x10 range_inner f32 (dflt 1.0f), +0x14 range_outer f32 (dflt 10.0f), +0x18 priority f32 (dflt 0.5f), +0x1c underwater byte, +0x20 array_20 (8fdac0 fill). */
/* sound bar (ctor 0x14028dd80 / dtor 0x14028e060): +0x48/+0x49 sign bytes, +0x68 stack_80 dword, +0x70 name string16 buf, +0x78 name len dword (zeroed after free @0x28e084); sizeof 0x80. */
/* profiler bars: c_ui_channel_bar sizeof 0x90 vt 0x140b7b438 (slot0 28c750 dtor / slot1 28c4d0 build; children [+0x50/58/60/68] + label [+0x70]); c_ui_positional_channel_profiler sizeof 0xe8 vt 0x140ba87f8 (slot0 28d0e0 / slot1 28c820; ring @+0x30 {arr,cap+0x38,head+0x3c,count+0x40}, title [+0x58], mgr [+0xe0]); c_ui_audio_environment_manager_profiler sizeof 0x140 vt 0x140b86ff0 (slot0 28f810 / slot1 28e150; vol [+0x50], mgr [+0x58]). */
/* s392: audio emitter play/presence cluster + settings singleton cluster (first-commissioned fresh; offsets verbatim from bodies). */
/* emitter (ctor 0x14028fbc0 / release 0x14028fd10 / update-pitch 0x14028ff10 frag-head logical ..0x290019 / play-positional 0x140290020 3056B / play-looped 0x140290c10 modes1-3 / play-once 0x140290e40 mode4 / dispatch-gap 0x140290f90 NO-.pdata): +0x00/+0x08 holder pair A, +0x10/+0x18 holder pair B, +0x20/+0x28 holder pair C, +0x30 count dword (update-pitch gate), +0x40/+0x48 holder pair D (looped flag!=0 target), +0x50/+0x58 holder pair E, +0x60 positional mgr ptr (28b2e0 rcx readback @0x290d2e/@0x290f43), +0x68 library ring ptr {+0x20 buckets ptr, +0x28 cap/divisor, +0x2c head dword, +0x30 count dword, +0x10/+0x14/+0x18 spawn f-fields, +0x1c spawn byte}, +0x70 mode dword (0 idle/1 once/2 mid/3 looped-start; update/dispatch gates here), +0x74 kind dword (looped=1, once=4, dispatch test {4,5}->3), +0x78/+0x80/+0x88 pos triple (src copy / chan publish +0x18/20/28), +0x90 gain/level scale (UNCLAMPED store; consumed as 290020 xmm2 weight + spawn gain factor), +0x94 pitch/level field (UNCLAMPED; finalise clamp[0.1,4.0] -> chan+0x3c pitch count), +0x98 blend embed A vt 0x140b9fbd8, +0xac blend-B gain factor (290020 finalise mul @0x290a60), +0xc8 blend embed B vt, +0xdc blend-A gain factor (finalise mul @0x290938), +0xf8 crossfade frac clamp01-sloped (update-pitch accumulator; idx=(count-1)*frac). Library slot stride 0x60: name str16s at +0x00/+0x18/+0x30 (lanes keyed by mode), len dwords +0x08/+0x20/+0x38, gain float +0x48 (spawn pack factor). */
/* blend value (update 0x1402911f0): +0x00 start holder, +0x08 owned, +0x10 loop holder, +0x18 owned, +0x20 end holder, +0x28 owned, +0x48 loop pos-ptr (r8=&[blend+0x48] spawn @0x291610), +0x60 temp chan slot stack-arg build, +0x68?? (pos src r8 triple source at caller), +0x78/+0x80/+0x88 pos triple (publish to chan+0x18/20/28 @0x291939-53), +0x90 dist_min base, +0x94 dist_max base, +0x98 smoothed gain field (clamp01 publish -> chan+0x38), +0x9c smoothed pitch field (clamp publish -> chan+0x3c via buffer freq), +0xa0 f-field (spawn stack @0x2913ec-class), +0xb8 flag float (fabs-vs-eps gate @0x2916a2), +0xbc saved pitch float, +0xc0 flag dword, +0xc4 param9 store (@0x291229), +0xc8/+0xcc temp floats, +0xd8 state dword (0 idle/1 start/2 loop/3 end), +0xe0 mgr backptr (28b2e0 rcx @0x29142b-class), +0xe8 loop byte (spawn stack byte @0x2913dc-class). */
/* settings singleton @0x140d06810 (accessor 0x140296940 magic-static, thunk 0x140296910 5B jmp, ctor 0x1402963c0, defaults 0x140296ba0, reset 0x1402969a0, proto-copy 0x140296cc0, +0x48 accessor 0x1402968f0, +0x104 accessor 0x140296920): head +0x00 day_length dword (dflt 0x1e), +0x04 night_length dword (dflt 0x1e), +0x08 infinite_money byte, +0x09 unlock_all_islands byte, +0x0a creative_menu/settings_menu byte, +0x10 base_island str16 (ptr/len@+0x18/cap@+0x1c; dflt island12.xml), +0x20 str16 (ptr/len@+0x28; dflt arid_island_5_14.xml; NO serializer key -- persistence gap per A findings), +0x30..+0x41 flag byte run (despawn_on_leave +0x30, unlock_all_components +0x31, host_lock +0x32, infinite_batteries +0x33, infinite_fuel +0x34, engine_overheating +0x35, ceasefire +0x36, infinite_ammo +0x37, no_clip +0x38, dev_goto/map_teleport +0x39, vehicle_spawning +0x3a, photo_mode +0x3b, respawning +0x3c, cleanup_vehicle +0x3d, clear_fow +0x3e, override_weather +0x3f, override_time +0x40, override_wind +0x41; defaults dwords 0x10100/0x100/0x1010000/1 in 296ba0 @0x296c30-45), +0x48 settings block (8-byte-head stamps 0x101/0x1000000/0x1000101/0x7530/0x1000000; bytes: +0x48 third_person, +0x49 third_person_vehicle, +0x4a vehicle_damage, +0x4b player_damage, +0x4c npc_damage, +0x4d sharks, +0x4e megalodon, +0x4f lightning, +0x53 auto_refuel, +0x58 map_show_players, +0x59 map_show_vehicles, +0x5a show_3d_waypoints, +0x5b show_name_plates), +0x104 seasonal-flags dword (2969a0 dl-gated date writer: bit0 month9-day>=0x18 or month10-day==1, bit1 month11-day>=8; accessor +0x104 readers via membership probe 17b2b0 only), +0x108 byte 1 (ctor stamp @0x296423). Proto blocks (ctor tail): mode0 @0x140cefdd0, mode1 @0x140cf5f60, mode2 @0x140cf41c0, mode2-alt @0x140cefe40 (host-start select via [view+0x139] @0x84647b-82); runtime-initialised, NOT literal bytes. */
/* settings constants table (init 0x140295db0, 42x float fields stride 4): +0x00 gravity (dflt 10.0), +0x04 air_drag_factor_linear_pressure (0.05), +0x08 air_drag_factor_quadratic_pressure (0.1), +0x0c air_drag_factor_linear_suction (0.025), +0x10 air_drag_factor_quadratic_suction, +0x14 air_falloff_power_pressure (0.6), +0x18 air_falloff_power_suction (0.4), +0x1c drag_factor_linear_pressure (15.0), +0x20 drag_factor_quadratic_pressure (17.0), +0x24 drag_factor_linear_suction (12.0), +0x28 drag_factor_quadratic_suction (5.0), +0x2c falloff_power_pressure (2.5), +0x30 falloff_power_suction (0.3), +0x34 water_drag_factor (1.0), +0x38 air_drag_factor (0.2), +0x3c.. air_speed_threshold onward x26 more (full key census in s392 scan: air_high_speed_*, buoyancy_* x5, vehicle_*_damping/friction, air/water_density, compartment factors, wave/viscous/slamming/lift, buoyancy_damping pair, sonar/radar noise trio). Helper 0x1408f3de0(cfg,cfgmap,key,&field,default). */
/* env lowpass fanout (0x14028d360): holder layer subslots walks +0x60 x3 and +0xc0 x3 stride 0x20, slot+0x18 holder chain 3-deref -> source_id dword -> 28af80(blend_base, id, gainhf xmm2 forwarded), callers mega 7425a0 x3 with layers @obj+0x1468/1588/16a8, blend base @obj+0x1408 (= positional mgr+0xe8). */
/* sfx stem helper (0x14028cf80): out str16 (ptr@+0x00/len@+0x08/cap@+0x0c), src path str16 (r8); backward '/' scan then '.' strip then stem copy; sole caller 28cb40 @0x28ccf1. */

/* s393: anim blob/bone/pose cluster + scene-object base/slot cluster (first-commissioned fresh; offsets verbatim from bodies). */
/* anim stream temp (parse 0x140298210 out; block parse 0x140298b50 stack @rsp+0x60): cursor {blob ptr @-0x30 (rsp-rel), ptr @-0x28, remaining @-0x20, mode dword @-0x1c=0} skipping 4B magic @0x140298247-77; +0x00 track table array (8ffc50, stride 0x38, count @+0x08), +0x10 PhaseB array (8eb9e0 resize, stride 0x58, u32 count cap-fill 0x8000 @0x140298399), +0x20 PhaseC array (8d1170, stride 0x20, cap @0x140298475), +0x30 PhaseD array (8d1070, stride 0x20, cap @0x140298565), +0x40 PhaseE array (8eb900, stride 0x8c @0x140297fb0, cap @0x140298651). Resize-before-cap: count read then resize(count) BEFORE 0x8000 compare in every phase (crafted-count alloc hazard inside helpers stands per F/K). Sampler helper 0x1402986f0 (775B sibling, keyframe bracketing + lerp via 17b0c0) -- separate entry, do NOT merge with parser. */
/* anim block (parse 0x140298b50 / gate 0x140298a70): +0x00 present byte (gate clears @0x140298a8c, parse sets 1 @0x140298b8a), +0x08 array (8d1290 resize, 0x188-stride copies), +0x18 ring {buf,cap,head,count} (8d1170 resize, 0x20-stride name copies), +0x28 ring (8d1070 resize, 0x20-stride fill + 0x28-stride subring 8d1500), +0x38 ringA {buf@+0x38,cap@+0x40 div @0x140298de4,head@+0x44,count@+0x48} (count set ONLY via 8d1070 side effect, NO direct store fresh), +0x50 read-only @0x14029915e-class, +0x68 array (8d0fd0 resize @0x140298bd6, 0x48-stride sentinel fills 0x7fefffffffffffff @0x140298bdb-e9). Gate callers: file arm 298a70 (VFS dl=5 @0x140183600, al==0 parse) + embedded arm 4e9710 (@0x1404e98fd decompressed .rdata) -- closed 2-caller world fresh, zero wire-fed paths. */
/* bone name table (append 0x140299b20 / resolve 0x140299c00): +0x00 ??, +0x08 rest-bones array ptr (stride 0x188, len u32 @+8, name @+0), +0x10 rest_count dword (resolve gate @0x140299c59), +0x50 intern ring buf (cap @+0x58 div @0x140299c4a/6d, head @+0x5c, count @+0x60); node 0x18 {buf @+0x00, len @+0x08, index @+0x10 (born 0, resolve miss leaves 0 -- bone 0, guarded consumers skip)}. */
/* skeleton asset (blend 0x14029a110): +0x08 rest array (stride 0x188, matrix16 f32 @+0x10, count @+0x10 dword), +0x28 track headers array (stride 0x20: bone-key count @+0x18, keys ptr @+0x10, bone_id dword @+0x00(key)), +0x30 track_count dword. Out buffer: rest_count matrices stride 0x40, NO capacity parameter (P47 general half stands). Sampler callee 0x1402986f0 x2 per bone pair. */
/* emote subobj (assign gap 0x14029e0c0): lanes +0x100/+0x108/+0x110/+0x118 field ptrs (dword id @[lane]), +0x70 default field, +0x1b8/+0x1c0 reset slots (miss-all copy from +0x70), +0x1c8 assigned field (null arm zeroes), field+0x18 word zeroed on assign. */
/* c_scene_object base (base-init 0x1402a6c50 / sim-ctx6 0x1402a6a00 / exchange 0x1402a7160): vt 0x140b63a30 (COL 0x140bdd068 TD .?AUc_scene_object@@ sig=1 fresh); identity lanes +0x08/+0x30/+0x58/+0x80 doubles 1.0 (0x3ff0000000000000), +0x88/+0xb0/+0xd8/+0x100 (base-init only), +0x140/+0x168/+0x190/+0x1b8 (r14 lanes, base-init only); pos24 home copy @+0x68/+0x70/+0x78 (src24 [rsi+0/8/0x10] both copies @0x1402a6e84-b6), dup @+0xe8/+0xf0/+0xf8; str16 @+0x110 (exchange id dest; base-init r9-pair copy), subobj @+0x128 (17b550 init), +0x120 tag dword (base-init edi store), str16 @+0x1d8 (exchange purchase_id dest; default empty ""), byte[+0x1e8]=1, dword[+0x1ec] (exchange seasonal_flags dest via 8f36c0), byte[+0x1f0]=0, qword[+0x1f8]=-1; gate dword @+0x130 (slot43 arm), gate ptr @+0x138 (slot43 store). transform temp on exchange stack = identity consts (see body). */
/* slot map (c_scene_object vt 0x140b63a30 slots = byte offsets /8): slot37 (+0x128) = 0x1402a70f0 copy_if_valid_pos24_to_local (validate 1e7ce0 then 3-qword copy to +0x68/70/78); slot38 (+0x130) = 0x1402a7130 virtual_304_get_world_position GAP (movups/movsd +0x68/78 -> out; shared address on 30 vts incl character 0x140b77470 COL 0x140be4ef8); slot43 (+0x158) = 0x1402a7670 slot43_publish_parent (gate +0x130, store +0x138, child ring @gate+0x1c0, matrix copy -> +0x140). Character vt 0x140b77470 (COL 0x140be4ef8 TD .?AUc_scene_object_character@@ sig=1): slot38/43 same ptrs fresh. */
/* logic rotation (apply 0x1402a6f90 / children 0x1402a77b0): node ring @+0x1c0 {items ptr, cap @+0x1c8 div @0x1402a77ff/83f, head @+0x1cc, count @+0x1d0}; child matrix16 @child+0x140 (17a260 build @0x1402a781b); pose doubles [pose+0x00..0x60] (3x3 staging 0x60/70 + cvtpd2ps 0x00..0x50); slot+0x128/+0x138 vcalls on obj. Recursive self-call @0x1402a784f. */
/* UI property entries: vec3-B ctor 0x1402a1570 (node vt 0xb9d0b8, [+0x88]=rbp+0x60 field, [+0x90]=lea 2a7a90 vec4-store leaf, [+0x98]=rbp+0x70 value, key spill [rsp+0x20]=r9); variantB ctor 0x1402a2500 (vt 0xb8c8d8, [+0x80]=rbp+0x60, [+0x88]=lea 2a7aa0 apply-thunk, [+0x90]=rbp+0x70, field block 0x60 vt 0xb69120 word$1 @+0x24); creation entry 0x14029ead0 (vt 0xb9b628, [+8]=ctx, [+0x20/28/30]=stack args, icon 0x88 via 1d3120 @ctx+0x28 ring + [owner+0x10], second 0x90 via 1d3610). Lowercase setters: name 0x1402a7890 dest str16 @+0x110 len @+0x118 (twin parent_id 2a7990/next-pool + purchase_id 2a7ab0); per-byte A-Z->a-z loop @0x2a7900-15-class. File dialog 0x1402a4db0: vt 0x140b937f8 COL 0x140bc75c0 TD .?AUc_properties_element_file@@ slot2 (noop slot1 08fce0, next 2a5130); OPENFILENAMEA stack @rsp+0x60 {lStructSize 0x98 @+0x00, lpstrFilter All Files @0x140b5d810, lpstrInitialDir rom @0x140b5d80c, nMaxFile 0x104, flags 0x1800-class}; CWD save/restore via 9b85d0/SetCurrentDirectoryA IAT [0x140a971a0], GetOpenFileNameA IAT [0x140a97010]. */

/* s394: scene-object derived cluster (logger ctors, static_mesh + physics_static vt slots, ring sort/collect/drain, pairwise lowercase setters; first-commissioned fresh, offsets verbatim from bodies). */
/* lowercase setters (parent-id 0x1402a7990 / purchase-id 0x1402a7ab0): dest str16 name @+0x110 (s393 2a7890), parent @+0x128 len @+0x130, purchase @+0x1d8 len @+0x1e0; each string arg {buf @+0, len dword @+8}; per-byte A-Z->a-z loop (lea -0x41 / cmp 0x19 / ja skip / add 0x20); callers register via lea r9 in host build 0x1402a7bf0 -> creator 0x1402a5750 (LEA x1 each, direct callers zero). */
/* transform distance (eval 0x1402a7ec0 / quicksort 0x1402a7fd0): holder slot+0x130 writes double3 {x,y,z} @out; transform block @[rbx+0x1c8..0x240] (3x3 rows + translation @+0x228/230/240, w row @+0x200-ish verbatim per dump); eval fdivsd x2 @0x2a7f8c/90, cvtpd2ps, query float2 @[rdi]/[rdi+4]; quicksort pivot ((off+((lo+hi)>>1))%cap) + Hoare partitions + 16B swaps, self-recurse @0x2a814e, tail-loop jmp 0x2a8010; ring 16B elems {ptr@+0, f32@+8} with hdr {items @+0x00, cap @+0x08 div sites, head @+0x0c, count @+0x10}. */
/* logger construction-info family: base vt 0x140b63be8 (COL 0x140bd0b78 TD .?AUc_scene_object_construction_info@@, slot0 0x1402a8340 fresh); base ctor 0x1402a8190 {vt@+0x00, tag dword@+0x08, str16 @+0x10 len @+0x18, str16 @+0x20 len @+0x28, zero@+0x30/38/40, size 0x48}; copy ctor 0x1402a8230 same layout (src @+0x110/+0x118/+0x120 copies, virtual *0x130 tail fills +0x30..0x47); derived ctor 0x1402a8ea0 (2a8190 call then vt swap -> 0x140b73b60 static_mesh COL 0x140bd9d80, extra str16 @+0x48 len @+0x50, size 0x58); dtor 0x1402a8fb0 slot0 on vts 0x140b73b60/0x140b73cf0/0x140b7e220 (frees +0x48/+0x20/+0x10 bufs, resets vt -> base, flags&1 free-this 0x58). */
/* static_mesh derived (vt 0x140af1358 COL 0x140bd9a68 TD .?AUc_scene_object_static_mesh@@): slot42 (+0x150 byte 0x140af14a8) = 0x1402a8590 volcanic_deserialize {file_name str16 @+0x200 len @+0x208, is_volcanic_additive byte @+0x218, additive_factor f32 @+0x21c}; slot43 (+0x158 @0x140af14b0) = 0x1402a83b0 volcanic_publish (2a7670 then 20f8a0 r8=&[this+0x200] r9=&[this+0x210]); slot45 (+0x160 @0x140af14c0) = 0x1402a87f0 build_volcanic_ui_fields (2a7bf0 base + 'Is Volcanic Additive'@[+0x218] + 'Additive Factor'@[+0x21c], NOENTRY setters 2a8400/2a8410); slot46 (+0x168 @0x140af14c8) = 0x1402a87b0 transform_codec_pair (21b7f0 on &[this+8] then &[this+0x140]); spawn 0x1402a8950 size 0x220 {[+0x200] file-key str16, [+0x210] qword 0, [+0x218] byte 0, [+0x21c] 1.0f 0x3f800000} three-temp chain T1/T2/T3 + 2a6c50 + 20f8a0 r8=&[obj+0x200]; NOENTRY setters 2a8400/2a8410 are bare lea targets inside serialize (not entry-pinned here). */
/* physics_static derived (vt 0x140b66650 COL 0x140bd6cb8 TD .?AUc_scene_object_physics_static@@): slot42 serialize 0x1402a9590 {+0x210 file_name str16, +0x220 dword material default 0, +0x250 is_kinematic byte default 0, via 190a90/93ec80/192ce0 after 2a7160 exchange}; slot45 (+0x168 byte 0x140b667b8) = 0x1402a9420 build_kinematic_ui_fields (2a7bf0 base + 'Is Kinematic' @[+0x250] NOENTRY 2a93f0 + 'Physics Material' 2a64e0 getter 2a9410/setter 2a9400 + enum 'default'=0/'lava'=1 via 2a4550); destroy-convex enqueue 0x1402a9340 (body @[container+0x208], clear [body+0xc0], node 0x10 {vt event_destroy_convex_mesh @0x140b17af0, body@+8} into ctx ring @[rdx+0x30]). */
/* ring helpers: dispatch 0x1402a8ba0 (per-elem virtual *0x158 @[rax+0x158]); drain 0x1402a8c20 (per-elem 2104f0 on elem+0x210, tail-jmp destroy 89da60); collect-overlap 0x1402a8c90 (elem+0x210 chain guard, ref scale 10000.0 f64 @0x140bb49d0, matrix6 copy @+0x18..0x40, overlap 1873a0, append 16B {elem, f32} grow 8e14a0). */
/* s395: scene-object physics derived cluster (physics_static vt 0x140b66650 COL 0x140bd6cb8, physics_mesh_static vt 0x140b7ff48 COL 0x140be50b8, physics_dynamic vt 0x140b1ef20 COL 0x140be8360, construction-info physics twins; first-commissioned fresh, offsets verbatim from bodies). */
/* physics_static derived (vt 0x140b66650): slot37 (+0x120 byte 0x140b66778) = 0x1402a9830 copy_if_valid_and_push_pose {validate 1e7ce0, copy pos24 -> [+0x68/0x70/0x78], gated pose-push via body @+0x208 + 17a4d0 equality on @[body+0x18] then 1a6b20}; slot42 (+0x150 byte 0x140b667a0) = 0x1402a9680 kinematic_deserialize {file_name str16 @+0x210, dword @+0x220, is_kinematic byte @+0x250, 2a7400 head, gated mode0/mode1 legs via 93ec80/8f7410/192ce0}; slot46 (+0x170 byte 0x140b667c0) = 0x1402a98b0 transform_codec_pair SHARED with mesh_static vt @0x140b800b8 {21b7f0 on &[this+8] + &[this+0x140], stream-byte [stream+0x14] gated slot37 dispatch *0x128}; slot0 (+0x00 @0x140b66650 + mesh @0x140b7ff48) = 0x1402a9930 scalar_deleting_dtor SHARED {free [obj+0x210] str16 -> [obj+0x218]=0, base_teardown 2a6ef0, flags&1 free-this 0x258}. Shared slot46/slot0 heads serve BOTH physics vts (one head, two class homes each -- fresh slot reads). */
/* physics_mesh_static derived (vt 0x140b7ff48): slot37 (+0x120 byte 0x140b80070) = 0x1402aa120 copy_if_valid_push_pose_mesh LOGICAL 0x1402aa120..0x1402aa1e8 (5 frags) {validate 1e7ce0, copy, per-child loop over body @+0x208 ring {buckets @+0x10, cap @+0x18 div @0x2aa198, head @+0x1c, count @+0x20} with 17a4d0 equality then 1a6b20 push per child}; slot42 (+0x150 byte 0x140b80098) = 0x1402a9f70 volcanic_deserialize {byte-near-twin of 2a9680 except key is_volcanic @0x140b5dca8}; slot45 (+0x168 byte 0x140b800b0) = 0x1402a9d10 build_volcanic_ui_fields {2a7bf0 base + Physics Material enum (default/lava) + Is Volcanic @[+0x250] via 2a5e90 NOENTRY 2a93f0 / material NOENTRY trio 2a9400/2a9410 record-only}; slot42 serialize twin 0x1402a9e80 (same keys, is_volcanic 190a90/93ec80/192ce0 after 2a7160). Distinct from physics_static slot37/42/45 heads (is_kinematic vs is_volcanic keys; single-push vs per-child loop) -- do NOT merge. */
/* dual-ring helpers: finalize+dispatch 0x1402aa6c0 LOGICAL (2a91f0 static + 2a9bc0 mesh bodies, then virtual *0x158 per elem over ring1 {buckets@+0,cap@+8,head@+0xc,count@+0x10} + ring2 {buckets@+0x18,cap@+0x20,head@+0x24,count@+0x28}); enqueue-destroy+drain 0x1402aa790 (ring1 -> 2a9340 each, ring2 body @+0x208 -> 1a58e0 guarded, then 89da60 ring1 call + ring2 tail-jmp); collect-overlap 0x1402aa980 LOGICAL 908B (query box f64 scale 10000.0 @0x140bb49d0, mat24 [body+0x168..] ring1 vs [body+0x28..] ring2, overlap 1873a0, append 16B {elem@+0, f32@+8} to out ring grow 8e14a0 max(2cap,0x20), intdivs x4 @0x2aa9ea/@0x2aab35/@0x2aab78/@0x2aacb9). Distinct from single-ring collect 2a8c90 / dispatch 2a8ba0 / drain 2a8c20 (CONFLICTS:1047-1049) -- do NOT merge ring heads. */
/* editor overlay head (vt-only, no class members): color-table head 0x1402aad10 (388B .pdata self, 16x 1d7b60 init on [rbp+0x60..0x9c] + 16x ARGB immediates to same table, xmm12=0.5 f64 @0x140bb4580; fallthrough gap-0 into sibling draw entries 2aae94/2ab35c/2ab9b9 -- NOT minted here; REJECTED :508-510 rows cite those interior addresses as OTHER workers rejects, this entry is the clean .pdata head). */
/* construction-info physics twins: base 0x1402a8190 (CONFLICTS:1039) then vt-swap; physics_static copy-ctor 0x1402aba30 (vt 0x140b7e220 COL 0x140bf24e8, src str16 legs @+0x110/+0x118/+0x11c and @+0x210/+0x218/+0x21c, *0x130 tail fills +0x30..0x40, size 0x58); physics_mesh_static copy-ctor 0x1402abb40 (vt 0x140b73cf0 COL 0x140bcfc20, IDENTICAL src legs @+0x210 -- E s377 '+0x200 leg' claim REFUTED fresh this session; twins differ ONLY by vt lea). slot0 dtor shared 0x1402a8fb0 (CONFLICTS:1051) on both vts (fresh slot0 = 2a8fb0 both). */
/* physics_dynamic derived (vt 0x140b1ef20): slot37 (+0x128 byte 0x140b1f048) = 0x1402ac150 copy_if_valid_push_pose {validate 1e7ce0, unconditional copy, body @+0x200 nonnull -> 1a6b20 NO equality pre-check (contrast static/mesh)}; slot40 (+0x140 byte 0x140b1f060) = 0x1402abd70 set_size_vec3_scaled {raw sx/sy/sz -> [+0x208/0x20c/0x210], half-doubles (sx*0.5 f32 @0x140bb413c) -> [body@+0x200 +0x148]+0x40/+0x50 via unpcklpd; zero outgoing calls fresh; LEA-registered r9 in slot45 @0x1402abf60}; slot42 (+0x150 byte 0x140b1f070) = 0x1402abfe0 size_mass_deserialize {2a7400 head, size @+0x208 (all-zero skip via ucomiss vs 0 [xmm6], 1911f0 mode0 / 12B stream mode1), mass @+0x214 (8f3de0 mode0 default 0 / 4B stream mode1); deserialize-only head, NO serialize pair in vt block}; slot44 (+0x160 byte 0x140b1f080) = 0x1402ac1c0 publish_transform {[+0x138]==0 -> 2a77b0 recursion once, then 0x80B matrix copy [this+8..0x88) <- [body@+0x200 +0x18..] 4x4 qword loop}; slot45 (+0x168 byte 0x140b1f088) = 0x1402abe10 build_size_mass_ui_fields {NO base call: name@+0x110 via 2a5750+2a7890, position@+0x68 via 2a61a0, rotation@+8 via 2a63d0, size@+0x208 via 2a6080+2abd70, Mass@+0x214 via 2a5870 NOENTRY 2abe00 record-only}; slot46 (+0x170 byte 0x140b1f090) = 0x1402abd10 transform_codec_pair {21b7f0 x2 on &[this+8] + &[this+0x140], body @+0x200 nonnull -> 21c590 third leg}; slot0 = 0x1402ac220 scalar_deleting_dtor (fresh scan_h395: vt slot0 = 2ac220 -- NEXT pool :1075, NOT minted this session). Gap helpers abde0/abe00 (following slot40, in .pdata gap to 2abe10) are slot45 getter/setter pair, record-only, NOT claimed. */
/* s396: scene-object light/physics-derived cluster (physics_dynamic vt 0x140b1ef20 COL 0x140be8360, ladder vt 0x140b16be0 COL 0x140bc10f0, light_tube vt 0x140ba7a78 COL 0x140bed2c0, consinfo_physics_dynamic vt 0x140afd990 COL 0x140bd4228, light_omni vt 0x140b58880 COL 0x140bf5c18, consinfo_light_omni vt 0x140b1ca20 COL 0x140be7180, light_spot vt 0x140ba4088 COL 0x140bd0838, base consinfo vt 0x140b63be8 COL 0x140bd0b78, volcano-halo descriptor qword @0x140b589e8; first-commissioned fresh, offsets verbatim from bodies). */
/* shared slot0 dtor (one head, three class homes): 0x1402ac220 scalar_deleting_dtor {2a6ef0 base + flags-and-1 free-this 0x218, NO str16 free} SHARED by physics_dynamic vt 0x140b1ef20 slot0 + ladder vt 0x140b16be0 slot0 + light_tube vt 0x140ba7a78 slot0 (all fresh slot0 reads = 2ac220). Distinct from physics_static shared slot0 2a9930 (str16 free [+0x210] + 0x258 free, CONFLICTS:1058) -- do NOT merge. */
/* consinfo_physics_dynamic (vt 0x140afd990, slot0 = 2ac8b0 scalar_deleting_dtor {base-vt reset -> 0x140b63be8 construction_info, guarded frees [+0x20]->[+0x28]=0 and [+0x10]->[+0x18]=0, flags-and-1 free-this 0x58; NO str16#2 free}); copy_ctor 0x1402ac7d0 {2a8190 base, vt->0x140afd990, [+0x08]=[src+0x120], str16 [+0x10] from [src+0x110/118/11c], *0x130 triple -> [+0x30/38/40], size vec3 [+0x48]=[src+0x214], [+0x4c]=[src+0x208], [+0x50]=[src+0x20c], [+0x54]=[src+0x210]}. Distinct from static/mesh consinfo copy ctors 2aba30/2abb40 (str16#2 leg) -- do NOT merge. */
/* ring3 collect: 0x1402ac560 LOGICAL 611B (entry 57B + chunk 528B + epilogue 26B) {single ring {buckets@+0,cap@+8 div @0x2ac609,head@+0xc,count@+0x10}, elem f32 trio [elem+0x208/20c/210], mat24 negated*0.5 (mask @0x140bb6380) + raw doubles, query box 0x80 center [q]/extents*10000.0 (f64 @0x140bb49d0), overlap 1873a0, append 16B {elem@+0,dist@+8} grow 8e14a0, intdivs x2}. Host 56d500 ring3 +0x58 (E-side). Distinct from dual-ring collect 2aa980 (CONFLICTS:1065) -- do NOT merge collect heads. */
/* light_omni (vt 0x140b58880, COL 0x140bf5c18): slot0 = 2ace10 scalar_deleting_dtor {2a6ef0 + flags-and-1 free-this 0x230, NO str16 free}; destruct_body_thunk = 2ace50 (18B spill+sub/add+tail-jmp 2a6ef0, NO vt home, E9x2 EH sites only -- distinct from slot0 dtor, do NOT merge); slot42 (+0x150 byte 0x140b589d0) = 2acba0 fields_deserialize {2a7400 head, color->[this+0x218] (1911f0/stream12B), radius->[this+0x224] (8f3de0/stream float), is_render_halo->[this+0x229] (192ce0/stream byte); deserialize-only single home, NO serialize twin}; construct = 2ac920 construct_with_strings {2a6c50 base + vt 0x140b58880, color trio [+0x218/21c/220]=1.0f, [+0x224]=stack radius, word [+0x228]=0x101, pose re-store [+0x200/208/210]}. Offsets [+0x218/+0x224/+0x229] mirror volcano_halo_exchange 2aca70 (keys color/radius/Render halo, register direction) -- same offsets, different keys/direction, do NOT merge heads. Consinfo light_omni (vt 0x140b1ca20, COL 0x140be7180): copy_ctor 2acf90 {2a8190 + vt 0x140b1ca20 + [+0x08]=[src+0x120] + str16 [+0x10] + *0x130 triple + [+0x48..54]=[src+0x218..224] + byte [+0x58]=[src+0x229]}; slot0 = 2ad070 scalar_deleting_dtor {111B byte-twin of 2ac8b0, free-this 0x60} (successor of 2acf90 at gap-0 but DISTINCT head -- ret boundary + own census, NOT a continuation chunk). */
/* light_spot (vt 0x140ba4088, COL 0x140bd0838, size class 0x510): slot0 = 2ade50 scalar_deleting_dtor {free str16 [+0x218] -> [+0x220]=0, 2a6ef0, flags-and-1 free-this 0x510}; slot42 (+0x150 byte 0x140ba41d8) = 2ad8e0 fields_deserialize {2a7400, color->[this+0x200], range->[this+0x20c], fov->[this+0x210], texture str16->[this+0x218] via 17b550/8f7410; deserialize-only}; slot43 (+0x158 byte 0x140ba41e0) = 2ad330 publish_aux_data {2a7670 CALLED (called-not-homed, contrast dynamic slot44 override), [+0x498]=[+0x20c], [+0x4a0]=2*[+0x210], 20fa80 on [+0x218]/[+0x4e8], 20fff0 edx=0x100/[rsp]=2, trig 9dbcb0([+0x210]) * [+0x20c] -> [+0x4a8/+0x4bc]; ZERO-stores [+0x4ac]=0 qword / [+0x4b8]=0 / [+0x4c0]=0 / [+0x4c8]=0 (rax zeroed @0x2ad3c7 -- product only in xmm0)}; slot45 (+0x168 byte 0x140ba41f0) = 2ad620 fields_register {2a7bf0 base, color->[+0x200] via 2a6080+2ad4d0 NOENTRY, radius->[+0x20c] via 2a5870+2ad4f0 NOENTRY, fov->[+0x210] via 2a5870+2ad500 NOENTRY (deg-rad 0.0174532923 @0x140bb3e18, clamp [0.1,1.57079637] @0x140bb3f50/44f8), IES Map->[+0x218] via 2a6610+2ad530 slot46 TRUE head}; NOENTRY gap helpers 2ad4d0/2ad4f0/2ad500 + volcano gap setters 2aca30/2aca50/2aca60 are record-only, NOT claimed. flush 2ad410 {dual-leg [+0x4e8/+0x4f0] and [+0x4f8/+0x500], alloc 0x10, pair-literal [rax]=0x140bb02b0 then [rax]=0x140b83b98 SECOND-WINS as-walked (semantics unproven), [rax+8]=list, 8f4750 push, zero pair}; slot46 2ad530 name_setter {str16 [+0x218] from name, single-leg flush of [+0x4e8] only + zero, 20fa80 re-register, free temp}; load_fields 2ad7b0 {2a7160 exchange, UNGATED color/range/fov reads (1911f0/8f3de0 x2) + texture via 190a90 with EMPTY-string key temp (lea 0x140ae18ee fresh = bytes 00 00...), distinct from gated slot42}; construct 2ad0e0 {2a6c50 + vt 0x140ba4088, color [+0x200/204/208]=1.0f, [+0x20c]=stack range, [+0x210]=1.0f, byte [+0x214]=1, str16 [+0x218]=ies_default 0x140b5dcd8, camera subobj [+0x228] vt 0x140b03a70 [+0x278]=1.0f, init block [+0x4a8..508]}; draw 2adb20 draw_aux_gizmo_quad_ring {255.0 normalize-or-raw color bytes +0xff, setup 1c2ee0, center quad 1bec10 with 5.0 f64 @0x140bb4740, 16-facet loop angle=(idx/15.0)*2pi sin/cos-class 9d8b80/9dac20 scaled by 2*trig(fov/2)*range, 3x 1bec10 per facet; editor-overlay rate via host 569980}. Key discipline: 'radius' in slot45-register vs 'range' in load/deserialize at same [+0x20c] -- per-key strings, do NOT merge. Distinct from light_omni heads (vt 0x140b58880, 0x230 class, no ies/subobject) -- do NOT merge light heads. */
/* s397 block (worker-H, CONFLICTS:1095-:1114 first commissions; offsets verified fresh s397). */
/* consinfo_light_spot (vt 0x140b7fa90, COL 0x140bf4b18, size class 0x50): copy 0x1402ae000 {2a8190 base, vt->0x140b7fa90, [+0x08]=[src+0x120], str16 [+0x10] from [src+0x110/118/11c], *0x130 vcall triple -> [+0x30/38/40], [+0x48]=[src+0x20c]}; slot0/shared 0x1402ae0c0 scalar_deleting_dtor {base vt 0x140b63be8, guarded frees [+0x20]->[+0x28]=0 and [+0x10]->[+0x18]=0, flags-and-1 free-this 0x50} SHARED by fire vt 0x140b14328 (COL 0x140bd8698) + light_spot vt 0x140b7fa90 + tile_marker vt 0x140b7fc40 (COL 0x140bf79b8) + dynamic_marker vt 0x140b94828 (COL 0x140bd8648) -- claim is the BODY address only, do NOT split. Twin-shape of light_omni consinfo copy 2acf90 (s396). */
/* light_tube (vt 0x140ba7a78, COL 0x140bed2c0, size class 0x218): slot0 = 2ac220 shared physdyn dtor (s396 finding 1, free 0x218); slot42 (+0x150 byte 0x140ba7bc8) = 2ae270 fields_deserialize {2a7400 head, color->[this+0x200] (1911f0/stream12B), length->[this+0x20c] (8f3de0/stream float), radius->[this+0x210] (8f3de0/stream float); deserialize-only single home, NO serialize twin}; slot45 (+0x168 byte 0x140ba7be0) = 2ae140 fields_register {2a7bf0 base, color->[+0x200] via 2a6080+2ad4d0 NOENTRY, length->[+0x20c] via 2a5870+2ad4f0 NOENTRY, radius->[+0x20c] SAME offset via 2a5870+2ae130 NOENTRY; NOENTRY helpers 2ad4d0/2ad4f0/2ae130 record-only}; spawn 2ae450 spawn_construct {alloc 0x218 unchecked, T1/T2 str16 temps from [r15], 2a6c50(obj,&pos,idx,&T2) direct base, vt 0x140ba7a78, [+0x200/204/208]=1.0f, [+0x20c]=stackfloat0 [rbp+0x50], [+0x210]=stackfloat1 [rbp+0x58], byte [+0x214]=1, ring-append grow 8e2260}; load 2ae9f0 load_fields_from_node {2a7160 exchange, 'size'->[+0x200] via 1911f0, 93eed0->[+0x240] KEYLESS (no r8 lea -- do NOT invent a key), 'is_static'->[+0x20c] via 192ce0 byte (CORRECTION vs E s380 prose pairing), 'default_vehicle' str16->[+0x210] via 190a90 with ''-key temp (lea 0x140ae18ee), 'spawned_static_vehicle_id'->[+0x220] via 8f36c0, 'is_invisible_vehicle'->[+0x20d] via 192ce0, E9 tail-jmp 2af000 apply_mode_sizes (no ret in self range)}; draw 2ae600 draw_aux_gizmo_quad_ring {frame 0x190 + cookie, ring walk div [rcx+8] @0x2ae666, skip gate [elem+0x1ec] via 296940/[rax+0x104], color 255-normalize-or-raw bytes + 0xc8 alpha, quad const blocks @0x140bb5630/@0x140bb60c0 (0x3ff00000 lanes), length branch jne @0x2ae778 consumes gate flags as-walked (semantics unproven), 17a260 + 1c2040 per elem; editor-overlay rate via host 569980}. Consinfo light_tube (vt 0x140b131f0, COL 0x140be4678, size class 0xe0): copy 2ae800 {2a8190 + vt 0x140b131f0, [+0x48]=0/[+0x50]=0, matrix prefill [+0x60..] 1.0 doubles at +0x60/88/b0/d8 then 4x4 tail-copy overwrites from [src+0x60], [+0x08]=[src+0x120], str16 [+0x10], *0x130 triple, color+length+radius [+0x48..58] from [src+0x200..210]}; slot0 = 2ae980 scalar_deleting_dtor {111B byte-twin of 2ae0c0 (9B diff: vt lea + free-size edx), free-this 0xe0}. Key discipline: 'radius' at [+0x20c] in slot45-register vs [+0x210] in slot42-deserialize at same field name -- per-key strings, do NOT merge. Distinct from light_spot heads (s396) -- do NOT merge light heads. */
/* edit_grid (vt 0x140b0d2e0, COL 0x140bd2c88, size class 0x278): apply_mode_sizes 2af000 {mode=[obj+0x240], JT 7 modes (1:(7.5,7.5,15) 2:(22.5,20.5,57.25) 3:(16.5,6.0*,18.5) 4:(36.5,10,35) 5:(0.75,0.25,1.75) 6:(36.5,20.5,36.5) 7:(5,6.0*,25); *=shared mid 6.0 @0x2af100) -> [+0x200/204/208], halves*0.5f, -0.0 neg lo lanes, 6-double box [rsp+0x20..48], 1856c0(obj+0x248, obj+8, &box)}; str16_setter_210 2af210 {17ca10 reserve + gated 9a1120 copy + len [+0x218]=[src+8] + guarded src-free; TRUE head, LEAx1 @0x2af647 in slot45 registrar 2af290, NO vt home}; construct_spawn 2af790 {alloc 0x278 unchecked, T1/T2 from namepair [rbp+0x50], ebx=[r8], 2a6c50(obj,&pos,tag,&T2), vt 0x140b0d2e0, zero [+0x200..20c], str16-init [+0x210]/[+0x230] via 17b550, [+0x240]=ebx mode, apply_mode_sizes 2af000, ring-append grow 8e2260}. Consinfo edit_grid (vt 0x140b97790, COL 0x140bde9f0, size class 0x78): copy 2af9b0 {2a8190 + vt 0x140b97790, zero [+0x48/50], str16-init [+0x60] via 17b550, [+0x08]=[src+0x120], str16#1 [+0x10], *0x130 triple, tail [+0x48/4c/50/54] from [src+0x200/204/208/240], str16#2 [+0x60] from [src+0x210/218/21c], byte [+0x58]=[src+0x20d], byte [+0x70]=[src+0x20c]}; slot0/shared 2afb00 scalar_deleting_dtor {str16#2 free [+0x60]->[+0x68]=0 FIRST, base vt 0x140b63be8, guarded frees [+0x20]/[+0x10], flags-and-1 free-this 0x78} SHARED by interactable vt 0x140b7b428 (COL 0x140bdd198) -- claim is the BODY address only. */
/* screen (vt 0x140b51000, COL 0x140bc21e8, size class 0x248): slot42 (+0x150) = 2b0260 C-owned serialize (NOT claimed here); slot43 (+0x158 byte 0x140b51158) = afd50 wrapper {2a7670 + tail-jmp afb90} C-owned virtual_344 (NOT claimed); slot44 (+0x160) = 2a77a0 shared publish head (NOT claimed); publish-body afb90 (no vt home, E9x1 from afd50) slot44_publish_geometry {20fff0(stream,[this+0x230],[this+0x234],4,aux-mode,[&this+0x200]), 20ff20(stream,&[this+0x210]), 8d09c0 buf(4,6), header (1,0x30003,0x10002), quad floats -1.0/1.0, index fill loop, 8fffc0(stream,&[this+0x210],&buf), 2 guarded frees}; load 2b0150 load_fields_from_node {2a7160 exchange, 93f120->[+0x240] KEYLESS (no r8 lea), 'width'->[+0x238] float (8f3de0, dflt 0), 'height'->[+0x23c] float, 'resolution_x'->[+0x230] int (8f36c0), 'resolution_y'->[+0x234] int, 'background_color'->[+0x220] vec4 (191b30, dflt (0,0,0,1) @0x140bb5d90); CORRECTION vs E s382 prose pairing (width vec4 / +0x240 width)}; spawn 2b05e0 spawn_construct {alloc 0x248, T1/T2, 2a6c50, vt 0x140b51000, quad-zero [+0x200..218], quad-1.0f [+0x220..22c], [+0x230]=[rbp+0x68]/[+0x234]=[rbp+0x70] ints, [+0x238]=[rbp+0x58]/[+0x23c]=[rbp+0x60] floats, [+0x240]=[rbp+0x50] int, ring-append}; collect 2b07d0 collect_visible_quad_projections {frame 0x190+cookie, ring walk div [r12+8] @0x2b088a, quad scaled *10000.0 f64 @0x140bb49d0, rot -0.1/+0.1 f64 @0x140bb5188/@0x140bb4490, neg dims -0.0 mask, 9a1120 + 1873a0 test, out-ring push 16B {elem,float} grow 8e14a0 div @0x2b09a8; NO draw calls}. */
/* logic_two_pos (vt 0x140b89f08, COL 0x140be6d00, size class 0x2c0): construct 2b0c10 construct_spawn {''-temp (lea 0x140ae18ee) + 2a6a00(obj,&temp), vt 0x140b89f08, str16-init [+0x200/210/220/230] via 17b550 x4, zero [+0x240..280], dword [+0x288]=0, [+0x28c]=1.0f-low, [+0x294]=0, [+0x29c]=1.0f-low, [+0x2a4]=0, [+0x2a8]=100, [+0x2b0]=0, byte [+0x2b8]=0, [+0x2bc]=0, tail-call/init 2b0d80}; load 2b0d80 load_fields_from_node {2a7160 exchange, 'target_a'->[+0x200]/'target_b'->[+0x210]/'target_movable'->[+0x220]/'target_triggered'->[+0x230] str16 legs via 190a90 with ''-temps, 'pos_index'->[+0x2a0] 8f36c0, 'pos_factor'->[+0x2a4] 8f3de0, 'anim_duration'->[+0x2a8], 'anim_delay'->[+0x2ac], 'anim_delay_back'->[+0x2b0], 'is_on'->[+0x2b8] byte 192ce0, 93f380->[+0x2b4] KEYLESS (no r8 lea)}. Slot0 = 2b2240 (next pool :1124, NOT claimed here; fresh slot0 read = 2b2240). */
/* s397 corrections (descriptive, no code change): (i) 2ae9f0 is_static keys [+0x20c] via 192ce0 (93eed0/[+0x240] keyless) -- E s380 pairing superseded; (ii) 2b0150 width keys [+0x238], background_color keys vec4 [+0x220], 93f120/[+0x240] keyless -- E s382 pairing superseded; (iii) screen afb90 wrapper afd50 sits at slot43 (+0x158), NOT slot44 -- E s381 slot gloss superseded as naming only. */

/* s398 block (worker-H, CONFLICTS:1115-:1134 first commissions; offsets verbatim from bodies). */
/* logic_two_pos (vt 0x140b89f08, COL 0x140be6d00, size class 0x2c0): slot42 2b1040 deserialize {2a7400, str16 legs target_a->[+0x200]/target_b->[+0x210]/target_movable->[+0x220]/target_triggered->[+0x230] via gated-stream 8f7410, scalars pos_index[+0x2a0]/pos_factor[+0x2a4]/anim_duration[+0x2a8]/anim_delay[+0x2ac]/anim_delay_back[+0x2b0]/is_on byte[+0x2b8] gated, keyless 93f380 tail [+0x2b4]; NO serialize twin}; slot46 body 2b14f0 (330B NOENTRY gap, record-only NOT claimed). str16 setters 2b1630/1730/1830/1930 {temp copy + per-byte A-Z->a-z lowercase loop (lea -0x41/cmp 0x19/add 0x20) + dst copy + src-free; dsts [+0x200]/[+0x210]/[+0x220]/[+0x230] lens +8}; slot45 2b1a90 register {2a7bf0 base, target id a/b->[+0x200/210]+setter200/210, target movable->[+0x220]+setter220, anim duration->[+0x2a8]/delay fwd->[+0x2ac]/delay back->[+0x2b0] via NOENTRY 2b1a30/40/50, behavior enum via 2a64e0 (getters 2b1a60/70 NOENTRY, play once=0/play oscillate=1), is_on bool->[+0x2b8] via NOENTRY 2b1a80, On by default->[+0x230]+setter230}; slot33 2b1e70 mode tick {mode[+0x2b4]: 0=vcall slot36 early-out + pos_index[+0x2a0] toggle -> delay [+0x2bc]=[+0x2b0]/[+0x2ac]; 1=edge toggle is_on[+0x2b8] + same select; target[+0x248] -> tail [vt+0x118](dl=1)}; slot44 2b1f30 anim tick {lazy 2a77b0 if [+0x138]==0, step=1.0f/anim_duration[+0x2a8], timer[+0x2bc] dec-ret, pos_factor[+0x2a4] integrate clamp [0,1] by pos_index, anim_apply 2b20b0, slot36 edge + setter tail-jmp dl}; slot36 predicate body 2b2070 (0x?B NOENTRY gap between 2b206f and 2b20b0, record-only NOT claimed). anim_apply_position 2b20b0 FRAG-HEAD 0x1402b20b0..0x1402b2231 {gate [+0x240]!=0, basis builds 17b0c0/17af50, factor [+0x2a4] f64 lerp a=[+0x250/258/260] b=[+0x268/270/278] -> stack, apply 2a6f90}; scalar_deleting_dtor 2b2240 {[+0x230/220/210/200] frees reverse, 2a6ef0, flags&1 free 0x2c0}. anim_update_objects_header 2b2400 FRAG-HEAD 0x1402b2400..0x1402b27d7 {ring div [r14+8], debug-helper 1c0d20 per elem, self-socket draws 1bfdb0 x2 + pose/basis legs; editor/update host 5691bb}. Editor draw helpers 1c0d20/1bfdb0 record-only callees, NOT claimed here. */
/* consinfo shared slot0 (vt homes x7): scalar_deleting_dtor_shared 2b27e0 {base-vt reset -> 0x140b63be8, frees [+0x20]/[+0x10], flags&1 free 0x48} SHARED by logic_audio 0x140b60f30 / train_track 0x140b64600 / logic_multi_switch 0x140b6ac00 / logic 0x140b6f300 / logic_rotation 0x140b7c218 / logic_light 0x140b85a10 / perch 0x140b8e8e8 consinfo vts (all fresh slot0 = 2b27e0) -- claim is the BODY address only. */
/* logic_light (vt 0x140b815b8, COL 0x140bc71d8, size class 0x230): load 2b2850 {2a7160, ''-temp str16 'target'->[+0x200], is_on[+0x218]/is_flashing[+0x219] bytes, flicker_duration[+0x21c]/flash_on[+0x220]/flash_off[+0x224] ints}; slot42 2b29a0 deserialize {2a7400, gated legs same fields, NO serialize twin}; slot45 2b2e30 register {2a7bf0, target id->[+0x200] via shared lowercase setter 2b1630, On by default->[+0x218] via NOENTRY 2a8400, flicker on->[+0x21c] via NOENTRY 2b2e00, flashing->[+0x219] via NOENTRY 2b2e20, flash on->[+0x220] via NOENTRY 2a9400, flash off->[+0x224] via NOENTRY 2b2e10}; slot44 header 2b30c0 FRAG-HEAD ..0x1402b31e0 {lazy 2a77b0, target[+0x210] gate, timer[+0x22c] dec, flicker: sin(2.0f @0x140bb4698)*10.0 vs rand/32767 -> dl, flash countdown [+0x228] wrap [+0x224]+[+0x220], all legs tail-jmp apply_state 2b31e0}; slot33 body 2b3070 + slot35 body 2b30a0 (NOENTRY gap, record-only NOT claimed). slot44_apply_state 2b31e0 {target[+0x210] three-stage [vt+0x10]->[+0x228] / [vt+0x18]->[+0x214] / [vt+0x20]->[+0x214] byte stores}; scalar_deleting_dtor 2b3280 {[+0x200] str16 free, 2a6ef0, flags&1 free 0x230}. */
/* logic_rotation (vt via COL 0x140bdb8e0 TD .?AUc_scene_object_logic_rotation@@, slot42 home 2b35d0 fresh read = slot42 next-pool): load 2b34b0 {2a7160, ''-temp 'target'->[+0x200], delta_rotation vec3->[+0x224] via 1911f0, is_on[+0x258] byte, is_use_wind_speed[+0x259] byte}. */
/* logic_multi_switch (vt via COL 0x140bcac60 TD .?AUc_scene_object_logic_multi_switch@@, slot0 2b50a0 + slot42 2b4320 fresh reads next-pool): load 2b40a0 {2a7160, 8x loop idx 0..7: sprintf '%d' 923b0 + strlen + temps (17b550/17ca10/9a1120) + ''-temp + 'target_id_' prefix concat -> 190a90 into [+0x200+idx*0x10] str16 stride 0x10, trigger_on_delay->[+0x2c4], cooldown_time->[+0x2cc]}. */

/* s399 block (worker-H, CONFLICTS:1135-:1154 first commissions; offsets verbatim from bodies). */
/* logic_multi_switch (vt 0x140b80498, COL 0x140bcac60, size class 0x2d8): slot42 2b4320 deserialize {2a7400, 8x loop idx 0..7: sprintf '%d' 923b0 + strlen + temps (17b550/17ca10/9a1120) + ''-temp + 'target_id_' prefix concat -> 8f7410 into [+0x200+idx*0x10] str16 stride 0x10 gated flag (or dword[rbp-0x69]=1 temp), frees x4/iter; trigger_on_delay[+0x2c4] gated 8f36c0/stream4, cooldown_time[+0x2cc] gated 8f36c0/stream4; NO serialize twin in this head}; slot45 2b4b30 register {2a7bf0 base, trigger on delay->[+0x2c4] via 2a5990+2b4b10 NOENTRY, cooldown time->[+0x2cc] via 2a5990+2b4b20 NOENTRY, target id 1->[+0x200]+2b1630 (s398 shared lowercase), id2->[+0x210]+2b1730, id3->[+0x220]+2b1830, id4->[+0x230]+2b1930, id5->[+0x240]+2b4710, id6->[+0x250]+2b4810, id7->[+0x260]+2b4910, id8->[+0x270]+2b4a10 (all via 2a5750)}; lowercase setters 2b4710/4810/4910/4a10 {temp copy + per-byte A-Z->a-z loop + dst copy + src-free; dst lens +8}; slot34 2b4f00 gate_query {if [this+0x2c0]>0 or [this+0x2c8]>0 ret; else 8x [+0x280] ptr array -> [vt+0x110] calls}; slot35 2b4f60 setter_broadcast {8x [+0x280] -> [vt+0x118](dl)}; slot36 2b5050 any_target_active_query {8x [+0x280] -> [vt+0x120] early-out ret1}; slot44 2b4fb0 anim_tick {lazy 2a77b0 if [+0x138]==0, timer[+0x2c0] dec-ret, cooldown[+0x2c8] dec-ret, both zero+flag[+0x2d0]: [+0x2c8]=[+0x2cc], [+0x2d0]=0, 8x [+0x280] -> [vt+0x108] calls}; scalar_deleting_dtor 2b50a0 {array-free 95c928(rcx=this+0x200, edx=0x10, r8d=8, r9=0x14017b520), 2a6ef0, flags&1 free-this 0x2d8}. Key discipline: 'trigger on delay'/'cooldown time' UI labels in slot45-register vs 'trigger_on_delay'/'cooldown_time' keys in load/deserialize/gated legs at same fields [+0x2c4]/[+0x2cc] -- per-key strings, do NOT merge. Distinct from logic_two_pos heads (s398) -- do NOT merge. */
/* logic_audio (vt 0x140b78910, COL 0x140be84c0, size class 0x388): ctor 2b54a0 {''-temp + 2a6a00 base, vt 0x140b78910, [+0x210]=0, str16-init x4 [+0x218]/[+0x228]/[+0x238]/[+0x248] via 17b550, zero qwords [+0x258]/[+0x270]/[+0x288], [+0x298] init 291010, load-tail 2b5600}; load 2b5600 {2a7160 exchange, ''-temps + 190a90 start_filename->[+0x218]/loop_filename->[+0x228]/end_filename->[+0x238], range_inner[+0x200]/range_outer[+0x204]/audio_gain[+0x208] via 8f3de0 default 0.0, audio_underwater_affected[+0x290] 192ce0, play_duration[+0x20c] 8f36c0 default 0}; save slot42 2b5830 {2a7400, zeroed-temp 17b550 + 8f7410 start/loop/end gated legs, gated scalars range_inner/range_outer/audio_gain (ucomiss-eq-0 skip), underwater byte gated, play_duration int gated}; plain setters 2b5f10/5f70/5fd0 {reserve 17ca10([src+0xc]) + gated memcpy([src+8]+1) + len [dst+8]=[src+8] + src-free/len-zero; NO lowercase loop}; virtual_0_dtor 2b6430 wrapper {slot0-body 2b6470 call, flags&1 free-this 0x388}; slot0_body 2b6470 {blend-destruct 2b6570(this+0x298) FIRST, 3x pair teardowns (8d9470 helper + guarded frees) [+0x278]/[+0x260]/[+0x248], scalar guards [+0x238]/[+0x228]/[+0x218] reverse, tail-jmp 2a6ef0}. */
/* c_math_blend_value_f (logic_audio member at [+0x298], vt stamp 0x140b9fbd8): destruct_body 2b6570 {vt restamp [this+0xa8]=0x140b9fbd8, 3x pair teardowns [+0x60]/[+0x48]/[+0x30] (8d9470 helper + guarded frees), 8ec420(ring+0x20,0) / 8ec420(ring+0x10,0) / tail-jmp 8ec420(this,0)}. */
/* s400 (2026-12-11) s399-nominated pool CONFLICTS:1155-:1174 fresh-body block.

   Tile-marker object fields (this=0x1402b6760/68c0 exchange pair + 2b7950 destruct):
     +0x200 dword type tag (9 -> [this+0x208] leg via 93fa70; 0xe -> [this+0x22c] fluid_is_sell leg)
     +0x20c dword (93f820 exchanged field)   +0x210 byte is_in_ocean (192ce0)
     +0x218 str16 string_data (190a90 read / 8f7410 write)  +0x220 len (zeroed by destruct)
     +0x228 dword (type-0xe leg 93fcc0)      +0x22c byte fluid_is_sell (192ce0)
     sizeof 0x230 (destruct free-this edx=0x230 @0x2b798c).
     vt 0x140b682a0 c_scene_object_tile_marker (COL 0x140bf46a0 TD .?AUc_scene_object_tile_marker@@;
     slot0 destruct 2b7950, slot42 = serialize 2b68c0 @home+0x150).
   Sun-info singleton block @0x140cff658 (magic-static guard 0x140d030b4, TLS slot 4):
     24B zero-init (movups+movsd @0x2b8d58/5f); byte flag at [block+0x18]=0x140cff670
     (set externally, tested @0x2b8e0b); sample writes out[0]=0/out[8]=sun/out[0x10]=0.
   World-clock object (2b9010 init / 2b9070 tick / 2b9200 frac / 2b9250 set):
     +0x00 qword low 1 (@init) / +0x04 prev-delta accum / +0x08 day accum (frac numerator)
     +0x0c day-of-month 0-based / +0x10 month (0-based seed 5) / +0x14 year (seed 0x7f0=2032)
     +0x18 init arg echo (edx). ivals: sing*3600 (0xe10) via settings singleton 296940.
     tick month-days: bt 0xad5 mask {0,2,4,6,7,9,11} -> 31; Feb (m==1) -> 29 iff ([+0x14]&3)==0 else 28;
     else 30. override gate = singleton byte [+0x40]==0 enables [+8] accumulation.
   Pulsed ring draw (logical 2b7ba0..2b80bc): ring header {buckets[+0],cap[+8],head[+0xc],
     count[+0x10]} at ring obj; elem group dword [elem+0x200]; special groups 0/0xb;
     pulse factor from time_ms(174e40)*0.01f -> 9dac20 test.
   Ocean thread object (2ba3f0 ctor): size class large (fields to +0x34278);
     base vt 0x140b115d8 at +0, final vt 0x140b65cd0 (+0x00);
     +0x78 name str16 'ocean_wave'; +0x88 pre-signalled=1; +0x8c time float;
     +0x90 rdx ptr; +0x98 250.0f; zero blocks +0x9c/+0x809c/+0x1009c/+0x1809c/+0x2009c (5x0x8000);
     +0x28168 r8 / +0x28170=0 / +0x28178=0 / grid words @+0x2817a;
     +0x3417c=9.8f; mutex @+0x34180; cv @+0x341d8; mutex2 @+0x341d0/+0x34220;
     +0x34270 player r9. Slot0 init_devices 2ba640 / slot2 shutdown 2ba710 operate
     [+0x280a0..+0x280c0 devices] + [+0x280e0..+0x28160 buffers].
*/
/* s401 (2026-12-11) s400-nominated pool CONFLICTS:1175-:1194 fresh-body block.

   Ocean wrapper object (2bc5e0 ctor / 2bc8a0 teardown / 2bd5a0 start; scene+0x68a0
   game leg, app+0x200 menu leg). Embedded ocean thread object at +0x7f920
   (vt 0x140b65cd0 c_scene_ocean_wave_update_thread_object; slots 0=2ba640
   init / 1=2ba880 tick / 2=2ba710 shutdown).
     +0x6000 pool256 A (elements 0x1080 x 0x70 via 2bf520)  +0x7f8a8 ptr / +0x7f8b0 scale
     +0x7f8b8 octave table slots (6 level entries, +0x10 stride)
     +0xc000/+0xc004 9.8f-class seeds; +0xc008 timed-mid; +0xc010/+0xc014 centre;
     +0xc018/+0xc01c pair; +0xc020 250.0f freq denom; +0xc030 self-base cmov slot
     +0xc038 grid records (0x70 stride): +0x38/+0x40/+0x48 doubles,
       +0x50/+0x54/+0x58 dwords, +0x68/+0x6c/+0x70/+0x74 products, +0x78/+0x7c dirs,
       +0x88/+0x90/+0x98/+0xa0 flag-fill leg.
     +0xb3aa0 mutex / +0xb3b48 cv / +0xb3af8 cv2 (field handshake pair)
     +0xb3ba0..+0xb3bd4 wind params (vec3 seeds 0.0117647/0.0196078/0.0235294,
       amp +0xb3bc4 / max +0xb3bc8 / counter +0xb3bd0 / state +0xb3bd4 /
       mode +0xb3bdc / centre +0xb3bbc/+0xb3bc0); +0xb43e0 curve input.
     +0xb3be0 512-entry float table (wrapper-ctor fill, 0x200 iters).
     +0xb3bb8 started byte (set by start 2bd5a0, cleared by teardown 2bc8a0).
     +0x7f990 stop byte (thread object +0x70) / +0x7f9a8 ready byte (object +0x88).
   Tick chain: start 2bd5a0 -> signal 2ba7d0 + tail 2bec70;
     2bec70 -> 2befe0 (mutex handshake + halving copy) + 2bd350 (grid, on-change)
     + tail 2ba7d0; slot1 tick 2ba880 -> 2babe0 compute (0x73870 copy + signal).
   Env ctx (2c1d70 ctor): header N word at +0x6 (polar gate), sub-rings +0x10/+0x28,
     +0x50=0x100 seed; bade8 = scene-side instance.
   Tornado exchange (2bf5d0): 8 named fields base_pos/top_pos/base_radius_inner/
     base_radius_outer/is_active/active_factor/lifespan/intensity.
*/
/* s402 (2026-12-11) s401-nominated pool CONFLICTS:1195-:1214 fresh-body block.

   Env ctx object (scene instance at +0xbade8, menu instance at +0xb5050;
   ctor 2c1d70 s401). Env ring header at +0x78 (shared by append 2c2b20 /
   predicate 2c2cb0 / maintainer 2c2d20 / point-sample 2c3d40):
     +0x78 entries array (160B stride: (rem*5)<<5)   +0x80 cap (divisor)
     +0x84 head (LOAD-only in every reader; never stored in readers)
     +0x88 count
     +0x90/+0x94, +0x98/+0x9c, +0xa0/+0xa4 lerp pairs (maintainer lerps
       toward the +0x94-class lane by 0.01 when singleton byte [+0x3f]
       override_weather is set; point-sample copies them out under the
       same [+0x3f] gate @0x2c3f86)
     +0xac day-frac float (magic-div 0x128a1800 of clock*0x128a, ->[+0xac])
     +0xb0/+0xb4 sin/cos float pair (month/accum legs, settings*0xe10)
     elem: +0x00/+0x08/+0x10 mirror pos doubles / +0x18/+0x20/+0x28 pos
       doubles (+0x20 = clamp(posY+750,750,3000) at append) /
       +0x38 active byte (predicate + expiry gate) / +0x3c expiry float /
       +0x40 180.0f bits / +0x44 1.0f bits / +0x58 str16 /
       +0x68 heap ptr (guarded free on erase) / +0x70 len / +0x74 zero /
       +0x80 deferred geometry (20ff20/8fffc0 legs at append).
   Append = slot_array160_append_init_env 0x1408d07f0 (rcx=ctx+0x78);
   grower/shrinker = ring160_realloc_capacity 0x1408e98f0
   (max(2cap,0x20) grow; cap/2 shrink when count<cap/2 and cap>0x20,
   empty -> free array). Predicate 2c2cb0 early-outs on count==0.
   Singleton overrides read by point-sample: byte [+0x41] -> out[+0xc]
   = [+0xa8]; byte [+0x3f] -> out[+8/+4/+0x10] = [+0x90/+0x98/+0xa0].
   Weather apply twins (2c3910 A / 2c39f0 B): agg stores [+0xa4]=stack,
   [+0x94]=xmm2, [+0x9c]=xmm3 (A) / [+0xa8]=xmm2 (B) BEFORE the online
   byte [0x140cef64f]==0 gate; peer ring {entries@[+0x1c0],cap@[+0x1c8],
   head@[+0x1cc],count@[+0x1d0]} at api obj, gates byte[elem+0xa0]==0 /
   dword[elem+0x118]==2 / ptr[elem+0x108]!=0 -> maker 0x14022ddd0
   (rcx=ptr+0x18, xmm1=[agg+0x9c], xmm2=[agg+0x94], xmm3=[agg+0xa4],
   stack=[agg+0xa8]). No null test before [elem+0xa0] (recorded).
   Flow samples (ctx = env ctx): alt 2c3af0 / B 2c3be0 share the
   pos-pair + remap 2c1790 skeleton ({x,z} floats + ctx [+0xac/b0/b4]);
   div wrapper 2c3ab0 = clamp01(flow-B(flag=0)/5.0f).
   Tile patch object (0x168 class; identity ctor 2c64b0 / subobj dtor
   2c65d0 / random-init 2c6620 / clock-entry 2c6ba0):
     identity ctor zero-fills +0..+0x168, 1.0-double lanes at
     +0x68/+0x90/+0xb8/+0xe0/+0xe8/+0x110/+0x138/+0x160 (8 diag);
     subobj dtor frees [+0x10] (guarded) + [+0x18]=0 + 8d0640 tail;
     random-init writes mat [+0x180/188/190], color dword [+0x1b8],
     grey dword [+0x1bc], rand floats [+0x1a4/a8/ac] (0.03+rand*0.02),
     [+0x198/9c/a0]=0.03f-bits, [+0x1c0/c4/c8] rand lanes,
     [+0x1b0]=150+rand*150, composes [+0x100..0x13c], copies
     [+0x180^]->[+0x60/68/70] + 4x4 blocks.
   Clock-entry ring (obj at rcx): {array@[+0],cap@[+8],head@[+0xc],
     count@[+0x10], tail-index@[+0x40], spawn-state bytes [+0x38/39/3a],
     countdown [+0x3c], sampler ptr [+0x30], thresh f64 [+0x20],
     tick_scale = [rdx] (int); elem stride 0x1d0, [+0x1b0] range float,
     [+0x1b4] accumulated, [+0x224] rand seed (rand/32767*3+4.5),
     [+0x180/188/190] position doubles}.
   Debug-draw (2c5a70): 16-entry ARGB stack table at [rbp-0x40..-4]
     (0xffe8f1ff first, 0xffaaccff last); leg-A tri draws vs leg-B
     (flag sil) normal/edge draws; IAT flush [0x140a97730/00/f0].
*/
/* s403 (2026-12-11): sky/cloud/lightning/transform-apply batch -- CONFLICTS:1243-:1262.
   Layout pins from fresh bodies (scratch/objdump_*_s403.txt); names/types only, no server objects. */
typedef struct pw_sky_setup_obj_s403 {
    /* +0x00/+0x28/+0x50: 0x40d3880000000000 double seeds (matrix-a); +0x08..+0x48 zeros;
       +0x10/+0x18/+0x20: lightning_state mesh handles (2c81f0 r9 targets) */
    double matrix_seed[8];      /* +0x00 (staggered with zeros, see body) */
} pw_sky_setup_obj_s403;
typedef struct pw_lightning_obj_s403 {
    /* +0x00/+0x04: count pair (fade gate cmp [obj] vs [obj+4]); +0x08: armed byte (play);
       +0x28..+0x44: fade scalars [+0x2f8/2fc/300]=v*100, [+0x304]=v*10000 (2c88f0);
       +0x50..+0xd8 step8: 18 sfx handles close/mid/far 01..06 (2c81f0);
       +0x1c8/1d0/1d8 + +0x2e0/2e8/2f0: pos doubles (2c8ab0); +0x308 armed, +0x310 1.0f */
    uint32_t count0;            /* +0x00 */
    uint32_t count4;            /* +0x04 */
    uint8_t  armed8;            /* +0x08 */
    uint8_t  pad09[0x2f0];
    float    fade2f8;           /* +0x2f8 */
    float    fade2fc;           /* +0x2fc */
    float    fade300;           /* +0x300 */
    float    fade304;           /* +0x304 */
    uint8_t  armed308;          /* +0x308 */
    float    gain310;           /* +0x310 */
} pw_lightning_obj_s403;
typedef struct pw_cloud_patch_param_s403 {
    /* +0x20: armed byte (2ca540); +0x38: position buffer ptr (2ca6a0, 9b6adc);
       +0x40: count 0xfa0 (2ca6a0 gate); +0x50/+0x78: idx nil-gates (2cb040 [+0x50] vs 2cb1a0 [+0x78]);
       +0x1c8: scatter remainder word (2c90d0 idiv dx store) */
    uint8_t  armed20;           /* +0x20 */
    void    *pos_buf38;         /* +0x38 */
    uint32_t pos_count40;       /* +0x40 */
} pw_cloud_patch_param_s403;
typedef struct pw_cloud_obj_s403 {
    /* +0x00/+0x04: 1.0f seeds (2c8ce0); +0x38: 3000.0f-class bits 0x453b8000;
       +0x5c: LCG seed/state (2c8ce0 store r9d, 2c90d0 *0x343fd+0x269ec3) */
    float    seed0;             /* +0x00 */
    float    seed4;             /* +0x04 */
    uint32_t scale38;           /* +0x38 (0x453b8000) */
    uint32_t lcg5c;             /* +0x5c */
} pw_cloud_obj_s403;
/* cloud index builders (2cae40/2cb040/2cb1a0/2cb300): staged word buffer
   8d0120(r8d=0x17700 twins, 0x7f1a for _d) + node vt 0x140bb02b0 -> 0x140b6e558;
   quad fill cmp 0xfa00 (0x17700 twins) 6 words/iter. _b gate [obj+0x50]==0 vs
   _c gate [obj+0x78]==0 (sole fresh delta, address-normalized diff). */
/* transform applies (2cb4b0/2cba40/2cbe30/2cc2d0): caller 2cd360 dispatcher;
   matrix-A head-row 1424B/300ins (175690 staging, 0.99f/0.01f arms, vt ->0x140b6abe8);
   matrix-C 999B ([obj+0x14] scale, 4x loop) precedes matrix-B 1179B ([obj+0x18] 12-entry)
   in address order (letters follow C naming); vertex 956B ([obj+0xcc]=0, 8d0120 staged,
   [obj+0xb0] nested walks, divss 0.03f @0xbb3e80, 1 intdiv ring slot). */
/* cloud offset accumulate (2cc690): 1969B head-row; tail gap head 0x1402cce50 is
   NO-.pdata record-only (containing()==None) -- NOT a function row; 5 ring divs
   (div r8d @2cca2c/ccd32, div [rbx+8] @2ccc97/ccd8f/ccd99), STAYS DIV. */
/* s404 (2026-12-11): transform-dispatch/mesh-test/UI-audio/http/particle batch -- CONFLICTS:1263-:1280
   + 1285/1289/1291/1296/1297. Layout pins from fresh bodies (scratch/objdump_*_s404.txt). */
typedef struct pw_scene_object_s404 {
    /* +0x48/+0x70/+0x98: dispatcher count gates (2cd360 jbe legs);
       +0x118/+0x128/+0x138: built matrix m128 + tail float (2cd360 stores);
       +0x14/+0x18: matrix-C/B scales (s403 findings 17/18); +0xcc: vertex zero (s403 finding 19) */
    uint32_t gate48;            /* +0x48 */
    uint32_t gate70;            /* +0x70 */
    uint32_t gate98;            /* +0x98 */
    float    mat118[2];       /* +0x118 (m128 low) */
} pw_scene_object_s404;
typedef struct pw_definition_mesh_s404 {
    /* +0x08: idx word ptr; +0x10: word count (cmp 2 + esi+=3 loop);
       +0x18: vert base stride 0x1c (r14/r12/r13 imul 0x1c @0x2ce529/537/544);
       vertex {f32[3] @+0/+4/+8, id dword @+0xc (hit store @0x2cea3b)} */
    void    *idx8;              /* +0x08 */
    uint32_t word_count10;      /* +0x10 */
    void    *verts18;           /* +0x18 */
} pw_definition_mesh_s404;
typedef struct pw_ui_audio_element_s404 {
    /* +0x68: play-ctx ptr (289bb0 r9 @0x2dee19); +0x70/+0x78: float ptrs or 1.0f default;
       +0x98: gate-owner ptr ([+0x1e] byte); +0xa0: latch byte (0x2dee84 store);
       +0xa8: fnptr-chain owner (1a9b40/8d9250 legs) */
    uint8_t  latch_a0;          /* +0xa0 */
    void    *owner98;           /* +0x98 */
    void    *chain_a8;          /* +0xa8 */
} pw_ui_audio_element_s404;
typedef struct pw_micro_record58_s404 {
    /* +0x00: str16 "logic node" len@+0x08=0xa; +0x10: str16 "" len@+0x18=0;
       +0x20/+0x28/+0x30: zero qwords; +0x38: zero dword (2e4360) */
    void    *str0;              /* +0x00 */
    uint64_t len8;              /* +0x08 */
    void    *str10;             /* +0x10 */
} pw_micro_record58_s404;
typedef struct pw_lua_script_http_state_s404 {
    /* +0x28/+0x30/+0x34: pool ring {arr,+8 cap,+0xc head,+0x10 count} (2e7090 push, 2e7250 pop);
       +0x40/+0x48/+0x4c/+0x50: active ring {arr,cap,head,count} (2e71c0 gate, 2e7250 cap-4);
       +0x58: register stamp (2e72f8); child {+0xc8/+0xd0/+0xd8/+0xe0/+0xe8/+0xf0 strings/id/kind} */
    uint32_t pool_count10;      /* pool+0x10 rel. +0x28 base -> abs +0x38 */
    uint32_t active_count50;    /* +0x50 */
    uint32_t stamp58;           /* +0x58 */
} pw_lua_script_http_state_s404;
typedef struct pw_vehicle_body_particle_cfg_s404 {
    /* A-tick cfg (2fd4e0): +0x38: fixed array base stride 0x78; +0x40: count;
       elem word-age@+0x00, word-life@+0x02-class, vel floats, flag@+0x04-class;
       B-tick main ring (2fbe90): {arr@+0,cap@+8,head@+0xc,count@+0x10} stride 0x38,
       elem flag@+0x24, vel floats @+0x18/1c/20; body offsets +0x620/+0xff8/+0x1010/+0x1028/+0x5d0/+0x11c0 */
    void    *arr38;             /* cfg+0x38 (A) */
    uint32_t count40;           /* cfg+0x40 (A); B-ring count rel. +0x10-class */
} pw_vehicle_body_particle_cfg_s404;
/* glyph quad (2e63b0): inner ring node+0x20 {arr@+0,cap@+8,head@+0xc,count@+0x10},
   rec stride 0x18 {f32 xy @+0/+4, tag @+0xc, uv @+0x10/14}; node alloc (2e67b0) 0x40 {-1@+0x38}.
   height slot (2ed970): pos f32@+8 gate 8.0f, fast val @+0x40.
   battery slot (2f11b0): sub@+0x20 ptr, frac-int@+0x28, scale@+0x3c, gate get 296940 byte@+0x33. */
/* s405 (2026-12-11): particle-ring/spawn batch -- CONFLICTS:1298-:1315. Layout pins from fresh bodies (scratch/objdump_*_s405.txt). */
typedef struct pw_particle_ring40_s405 {
    /* +0x00: arr; +0x08: cap; +0x0c: head (MOVES @0x301967); +0x10: count;
       elem stride 0x28: pos doubles @+0/+8/+0x10, vel floats @+0x18/1c/20, life/flag @+0x24 */
    void    *arr0;              /* +0x00 */
    uint32_t cap8;              /* +0x08 */
    uint32_t head_c;            /* +0x0c */
    uint32_t count10;           /* +0x10 */
} pw_particle_ring40_s405;
typedef struct pw_particle_emitter104_s405 {
    /* +0x18: ring hdr {arr@+0x18,cap@+0x20,head@+0x24,count@+0x28} stride 0x68;
       obj: byte@+0x90=1, byte@+0x91 scale-flag, clamp01 float@+0x94, pos qwords @+0x38/40/48,
       frac @+0x30, color floats @+0x68..7c */
    uint32_t cap20;             /* ring hdr +0x20 (obj) */
    uint32_t count28;           /* ring hdr +0x28 (obj) */
    float    clamp94;           /* +0x94 */
} pw_particle_emitter104_s405;
typedef struct pw_particle_ring72_s405 {
    /* ring72 {arr@+0,cap@+8,head@+0xc (load-only in 306d00),count@+0x10} stride 0x48;
       elem: flag/life @+0x24, vel floats @+0x18.. (303090 copy path), zero-init block (306fa0) */
    void    *arr0;              /* +0x00 */
    uint32_t cap8;              /* +0x08 */
    uint32_t head_c;            /* +0x0c */
    uint32_t count10;           /* +0x10 */
} pw_particle_ring72_s405;
typedef struct pw_particle_ring96_s405 {
    /* ring96 embedded {arr@+0x38,cap@+0x40,head@+0x44 (ADVANCES @0x306844),count@+0x48} stride 0x60;
       elem: pos doubles @+0/+8/+0x10, copy-back @+0x18/20/28, vel @+0x38/3c/40, life @+0x44, life-scale @+0x48;
       host (3050c0): pos @+0x60/68/70, counter @+0x58, gate byte [[obj]+0x61] */
    void    *arr38;             /* +0x38 */
    uint32_t cap40;             /* +0x40 */
    uint32_t head44;            /* +0x44 */
    uint32_t count48;           /* +0x48 */
} pw_particle_ring96_s405;
typedef struct pw_particle_host_rings_s405 {
    /* host (308f20): ring A @+0x1178 {arr@+0x1178,cap@+0x1180,head@+0x1184,count@+0x1188};
       ring B @+0x1190 (count @+0x11a0); slot obj alive test [obj+0x48]==0;
       slot entries stride 0x68 via idx (308c50/308d30 backlink this+idx*0x68);
       0x90 node: defaults zeroed, dword @+0x50 = 1.0f bits (308c50/308d30) */
    void    *arr1178;           /* +0x1178 */
    uint32_t cap1180;           /* +0x1180 */
    uint32_t head1184;          /* +0x1184 */
    uint32_t count1188;         /* +0x1188 */
} pw_particle_host_rings_s405;
typedef struct pw_particle_extent_outer_s405 {
    /* outer (303e50): ptr ring {arr@+0,cap@+8,head@+0xc,count@+0x10} stride 8 (ptrs);
       bounds doubles @+0x38..0x60 (sentinels 0x47efffffe0000000 / neg); float pad @+0x18;
       inner ring72 per-elem (head pops @0x304108); hosts: body+0x680 / world+0x6240 */
    void    *arr0;              /* +0x00 */
    uint32_t cap8;              /* +0x08 */
    double   bmin38;            /* +0x38 */
    double   bmax50;            /* +0x50 */
} pw_particle_extent_outer_s405;
/* entry128 (30d090): ring {arr@+0,cap@+8,head@+0xc,count@+0x10} stride 0x80 ([e]=7, [-1 sentinel]);
   dir ring (30d1e0): host+0x48 {arr@+0x48,cap@+0x50,head@+0x54,count@+0x58} stride 0x60;
   effect obj (30d9b0): 0x90 {dword[+0]=1, dword[+0x38]=-1, word[+0x3c]=1} + vt stores 0x140b6d720/0x140b724b0;
   colour8 (306660): out bytes [0..3], alpha [+3]=0xff. */
/* s406 (2026-12-11): payload-ring + heightfield batch -- CONFLICTS:1316-:1335. Layout pins from fresh bodies (scratch/objdump_*_s406.txt). */
typedef struct pw_payload_ring128_s406 {
    /* ring hdr embedded: arr@+0x20, cap@+0x28, head@+0x2c, count@+0x30 (310180);
       payload 0x128: byte@+0=0, 1.0-double qwords @+8..; holder via rsi */
    void    *arr20;             /* +0x20 */
    uint32_t cap28;             /* +0x28 */
    uint32_t head2c;            /* +0x2c */
    uint32_t count30;           /* +0x30 */
} pw_payload_ring128_s406;
typedef struct pw_payload_ring140_s406 {
    /* ring hdr: arr@+0x38, cap@+0x40, head@+0x44, count@+0x48 (310330);
       payload 0x140: dword@+0=0, 1.0-doubles @+8..; second 0x10 alloc leg */
    void    *arr38;             /* +0x38 */
    uint32_t cap40;             /* +0x40 */
    uint32_t head44;            /* +0x44 */
    uint32_t count48;           /* +0x48 */
} pw_payload_ring140_s406;
typedef struct pw_payload_ringd0_s406 {
    /* ring hdr standalone ptr: arr@rbx+0, cap@+8, head@+0xc, count@+0x10 (310550);
       payload 0xd0: 1.0-double@+0, 0@+8; src rbx=r8, tail r9 */
    void    *arr0;              /* +0x00 */
    uint32_t cap8;              /* +0x08 */
    uint32_t head_c;            /* +0x0c */
    uint32_t count10;           /* +0x10 */
} pw_payload_ringd0_s406;
typedef struct pw_falloff_ring_s406 {
    /* host: buckets@+0x2d0, cap@+0x2d8, off@+0x2dc, count@+0x2e0 (310740);
       elem weight float@+0x1c; owner +0x378 ring40 leg (310aa0 gates [owner+0x390]) */
    void    *buckets2d0;        /* +0x2d0 */
    uint32_t cap2d8;            /* +0x2d8 */
    uint32_t count2e0;          /* +0x2e0 */
} pw_falloff_ring_s406;
typedef struct pw_env_holder_rings_s406 {
    /* holder rdi: three T8 rings @+0x128/+0x1f0/+0x348 {arr,cap@+8,head@+0xc,count@+0x10};
       caps @+0x130/+0x1f8/+0x350; heads zeroed at clear (310b10) */
    void    *arr128;            /* +0x128 */
    uint32_t cap130;            /* +0x130 */
    void    *arr348;            /* +0x348 */
} pw_env_holder_rings_s406;
typedef struct pw_heightpoint_table_s406 {
    /* hp table (3116b0): ring @+0x1f0 {arr,cap@+8,head@+0xc,count@+0x10};
       ctx @+0x208 (gather/insert spatial); node 0x28 {pos d@+0/8/10, f@+0x18=1.0f,h2,f@+0x20/24 accum} */
    void    *arr1f0;            /* +0x1f0 */
    uint32_t cap1f8;            /* +0x1f8 */
} pw_heightpoint_table_s406;
typedef struct pw_oil_node_table_s406 {
    /* table (311960): cursor ptr@+0x10 (16B steps, tag 0x45@+8), ring ptr@+0x18;
       host ring arr@+0x1f0, cap@+0x1f8, head-ish@+0x1fc */
    void    *cursor10;          /* +0x10 */
} pw_oil_node_table_s406;
typedef struct pw_hf_buffer_elem_s406 {
    /* layer buffer elem (3126e0): buf ptr@+0, count@+8 (0x10000);
       hf object: pending count@+0, layer idx pair @+0x60(cur)/+0x64(prev),
       tex idx @+0x68/6c/70, regen byte@+0x74, SRW @+0x78,
       dirty ring @+0xc8 {arr@+0xc8,cap@+0xd0,head@+0xd4,count@+0xd8} stride 0x14 */
    void    *buf0;              /* +0x00 */
    uint32_t count8;            /* +0x08 */
    uint32_t pending0;          /* hf+0x00 */
    uint32_t layer_cur60;       /* hf+0x60 */
    uint32_t layer_prev64;      /* hf+0x64 */
    uint8_t  regen74;           /* hf+0x74 */
} pw_hf_buffer_elem_s406;
typedef struct pw_hf_stream_s406 {
    /* stream (3129f0/312750): cur@+8, rem@+0x10, mode byte@+0x14 (0=load,1=save);
       hf block counts (elems, <<2 bytes): block1 @+0x18 (buf@+0x10), block2 @+0x28 (buf@+0x20) */
    void    *cur8;              /* +0x08 */
    uint32_t rem10;             /* +0x10 */
    uint8_t  mode14;            /* +0x14 */
} pw_hf_stream_s406;
/* dirty rec (312ca0/313010/313370): 0x14 {f32 gx,gy,delta,new @+0..+0xc, tag i32 @+0x10};
   add tag=ebp (caller tag), set/commit tag=-1. cell: gxz = round(pos/1000+128) wrap-256,
   idx=(gy<<8)+gx, chunk=((gy>>3)<<5)+(gx>>3); layer select chunk<[hf+0] -> prev(+0x64) else cur(+0x60). */
/* s407 (2026-12-11): interactable + tile-zone + vehicle-definition batch -- CONFLICTS:1336-:1355. Layout pins from fresh bodies (scratch/objdump_*_s407.txt). */
typedef struct pw_interactable_s407 {
    /* 0x280 object (vt 0x140b18720, TD .?AUc_scene_object_interactable@@ slot0=315cd0);
       pos-sync triple: float[3] @+0x200..0x208, neg-doubles @+0x210..0x220,
       float-halves @+0x228..0x238 (0.5f*pos, signmask negation on doubles) */
    float    pos_f200[3];       /* +0x200 */
    double   pos_neg210[3];     /* +0x210 */
    double   pos_half228[3];    /* +0x228 */
    void    *target_str240;     /* +0x240 str16 {ptr,len@+8,cap@+0xc} */
    void    *label_str258;      /* +0x258 str16 (default 'use' 0x140b64198) */
    int32_t  type268;           /* +0x268 */
    int32_t  walk26c;           /* +0x26c (==3 purchase fallback in 315a60) */
    uint8_t  purchased270;      /* +0x270 is_purchased */
    uint8_t  ignore_purchaser271; /* +0x271 is_ignore_purchased */
    uint8_t  flag1e8;           /* +0x1e8 attach-computed byte (315a60) */
} pw_interactable_s407;
typedef struct pw_tile_zone_s407 {
    /* 0x318 object (vt 0x140b4f278, TD .?AUc_scene_object_tile_zone@@ slot0=316b00,
       slot42=315fe0 save); +0x200 reverb dword, +0x204 size vec3,
       +0x210 outer_scale, +0x21c outer_offset, +0x228 reverb_gain f,
       +0x22c reverb_amount f, +0x230 1.0f64 latch, +0x2b0..0x308 box
       corners/extents doubles (finalize 316470), +0x310 zero dword;
       NOTE +0x200/+0x204 collide with interactable fields -- distinct class */
    int32_t  reverb200;         /* +0x200 */
    float    size204[3];        /* +0x204 */
    float    outer_scale210[3]; /* +0x210 */
    float    outer_offset21c[3];/* +0x21c */
    float    reverb_gain228;    /* +0x228 */
    float    reverb_amount22c;  /* +0x22c */
    double   latch230;          /* +0x230 = 1.0 */
} pw_tile_zone_s407;
typedef struct pw_vehicle_definition_s407 {
    /* 0x2d10 definition object (ctor 3176a0 + reset 318310 + load 318e30);
       rings {arr,cap,head,count} 0x18B @+0x48(surfaces)/+0x60(buoyancy)/
       +0x78(logic)/+0x90(couplings)/+0xa8(voxels inline); flip byte @+0x40
       (init stack-arg5 orientation 0..7); vox f64-pairs @+0xc0/+0xcc/+0xd8/+0xe4;
       holder cells @+0x178/+0x190/+0x1a8 (0x18: str16 + sub@+0x10)/+0x1c0/
       +0x1d0/+0x1e0 str16; audio str16s @+0x148(start)/+0x158(loop)/+0x168(end)/
       +0x1c0(start_b)/+0x1d0(loop_b)/+0x1e0(end_b), gain f @+0x238;
       render f @+0x830(seat_render)/+0x83c(buoy_radius); force vec @+0x850;
       fields @+0x2ac (ctor zero)/+0x880 stamp floats; lua str16 @+0x2cf0 */
    uint8_t  flip40;            /* +0x40 */
    void    *surfaces48;        /* +0x48 */
    void    *buoyancy60;        /* +0x60 */
    void    *logic78;           /* +0x78 */
    void    *couplings90;       /* +0x90 */
    void    *voxels_a8;         /* +0xa8 buf, cap@+0xb0, head/count@+0xb4 */
    void    *audio_start148;    /* +0x148 str16 */
    float    bias2ac;           /* +0x2ac */
    float    audio_gain238;     /* +0x238 */
    float    seat_render830;    /* +0x830 */
    float    buoy_radius83c;    /* +0x83c */
} pw_vehicle_definition_s407;
/* probe-append (315b10): ref float lanes [r8+0x18]/[r8+0x1c]/[r8+0x20] *10000.0
   (f64 @0x140bb49d0) + double bases; ring append {elem@+0, score f@+8} 16B;
   div r8d slot @0x315c57 count-gated percent-cap (STAYS DIV). */
/* interactable vt 0x140b18870 (second table, after 0x140b18720 object-class vt):
   [+0]=315520 [+1]=315a60 [+2]=2a77a0 [+3]=314e60 [+4]=315990; qword slots
   @0x140b18848=314be0 / @0x140b18858=314cd0 / @0x140b18860=314b20 / @0x140b18888=314e60. */
/* s408 (2026-12-11): definition audio/mesh + component-base batch -- CONFLICTS:1356-:1375. Layout pins from fresh bodies (scratch/objdump_*_s408.txt). */
typedef struct pw_def_cache_map48_s408 {
    /* cache ring48 probed by ensure 31a860 + register 31a980: div-mod by +8,
       head/base @+0xc, count @+0x10; entries 48B {str16 name@+0, payload@+0x10} */
    void    *arr;               /* +0x00 */
    int32_t  mod;               /* +0x08 (divisor) */
    int32_t  base;              /* +0x0c (head) */
    int32_t  count;             /* +0x10 */
} pw_def_cache_map48_s408;
typedef struct pw_def_audio_fields_s408 {
    /* vehicle_definition (0x2d10) audio str16s + register out-slots (edc0 tail x6):
       start@+0x148->out+0x178, loop@+0x158->+0x190, end@+0x168->+0x1a8,
       start_b@+0x1c0->+0x1f0, loop_b@+0x1d0->+0x208, end_b@+0x1e0->+0x220;
       each gated by len dword at field+8 != 0 */
    void    *audio_start148;    /* +0x148 str16 */
    void    *audio_loop158;     /* +0x158 str16 */
    void    *audio_end168;      /* +0x168 str16 */
    void    *audio_start_b1c0;  /* +0x1c0 str16 */
    void    *audio_loop_b1d0;   /* +0x1d0 str16 */
    void    *audio_end_b1e0;    /* +0x1e0 str16 */
} pw_def_audio_fields_s408;
typedef struct pw_scene_comp_mesh_src_s408 {
    /* scene-component definition mesh source: float16 basis @+0x7b0..0x7ec
       (widened cvtps2pd in 31fdd0/323ff0/322f30), flip byte @+0x7f0,
       ring ptr @+0x580 (323ff0 chained append target via [rcx]+0x580) */
    float    basis16[16];       /* +0x7b0 */
    uint8_t  flip7f0;           /* +0x7f0 */
} pw_scene_comp_mesh_src_s408;
typedef struct pw_component_base_s408 {
    /* c_scene_vehicle_component_base shared layout (slot1 setter 327dd0,
       slot2 alloc 327f60, slot4 clamp 328030, voxel 32b3e0/400):
       definition ptr @+0x58, int-array hdr {arr@+0x70,count@+0x78,mode@+0x60..0x6c},
       clamp field @+0x08 (min_u32(v,50)) */
    int32_t  clamp08;           /* +0x08 */
    void    *definition58;      /* +0x58 */
    int32_t  mode60[4];         /* +0x60..0x6c */
    int32_t *arr70;             /* +0x70 */
    int32_t  count78;           /* +0x78 */
} pw_component_base_s408;
typedef struct pw_comp_tree_rings_s408 {
    /* component tree rings (slot3 clear 32d490 / slot4 dec 32d140 / slot7-8):
       four ptr-rings {buckets,cap,head,count} 0x18B @+0xb8/+0xc0/+0xc4/+0xc8,
       @+0xd0/+0xd8/+0xdc/+0xe0, @+0xe8/+0xf0/+0xf4/+0xf8 (float, +0x30 dword),
       @+0x100/+0x108/+0x10c/+0x110, @+0x118/+0x120/+0x124/+0x128;
       elem fields +0x20/+0x28 (counter @+0x28 for dec ring) */
    void    *ring_b8;           /* +0xb8 buckets */
    int32_t  ring_c0_cap;       /* +0xc0 */
    int32_t  ring_c4_head;      /* +0xc4 */
    int32_t  ring_c8_count;     /* +0xc8 */
    void    *ring_d0;           /* +0xd0 */
    void    *ring_e8;           /* +0xe8 (float ring) */
    void    *ring_100;          /* +0x100 */
    void    *ring_118;          /* +0x118 */
    int32_t  count140;          /* +0x140 (slot7 count / slot8 bound) */
} pw_comp_tree_rings_s408;
/* direction signs (324f60): out[0]=(bit0?-1:+1) [inverted via ~], out[1]=(bit1?-1:+1),
   out[2]=(bit2?-1:+1); perm test (327ce0): int32[9] @+0x30 abs row/col sums==1.
   slot_array56 (3252e0): hdr {arr@+0x240,cap@+0x248,head@+0x24c,count@+0x250} stride 0x38. */
/* frag discipline s408: 31b0e0 (E8x1 postinit) is SEPARATE fn after 31ab90 tables;
   320804..322e8c is SEPARATE fn after 31fdd0 ret (zero callers); 323270 is SEPARATE
   fn after 322f30 ret; 31f210 (E8x8) is SEPARATE fn after 31edc0 ret @31f210 --
   none minted as gap heads here (entries are the CONFLICTS heads only). */

/* s409 pool (CONFLICTS:1376-:1395 first-H commissions; lua + force-emitter component lane):
   lua vt 0x140b65110 (.?AUc_scene_vehicle_component_lua@@ COL 0x140be3ad0 TD 0x140cdbe60):
     slot182=33c1d0 (296B, gate [self+0x340], publish 323360), slot183=33c300 (296B twin,
     publish 323680), slot188=33c930 (851B ray, gate [self+0x1d8]), slot192=33d050 (735B
     pose-record ring {arr@+0 cap@+8 head@+0xc count@+0x10} stride 0x80, elem+0/+4 =
     arg_r8d/arg_r9d, +0x10/+0x18 pose doubles).
   lua_script vt 0x140b93680 (.?AUc_component_lua_script@@ COL 0x140bf0bc8 TD 0x140cd0088):
     slot0=33d9b0 slot1=1e5ee0 slot2=32ee50 slot3=32e3d0 install_api_globals (2674B,
     [this+8]-8 backlink, ~68 lua registrations).
   lua_base ctor 3380b0: base 33d820 ([self]=0x140b17ca8, zero +0xb8..+0x140) then
     [self]=0x140b91d00 -> 0x140b65110; subobj [self+0x148] vptr 0x140b7c028 -> 0x140b93680.
   force_emitter vt 0x140b7c948 (.?AUc_scene_vehicle_component_force_emitter@@ COL 0x140bc5930
     TD 0x140cdd750): slots 67=345070 68=343360 76=33fda0 87=344450 92=33e5b0 100=342a20
     107=340920 108=341530 134=33e050 137=3454e0 142=343930 (qwordx1 each fresh).
   logic_slots xfer 32d700: comp ring {arr@+0xb8 cap@+0xc0 head@+0xc4 count@+0xc8},
     doc mode byte [doc+0x24] (0=load xml->comp, NZ=save comp->xml), tags
     logic_slots@0x140b69630 / slot@0x140b501c8, child vcall+0x80 both legs.
   shared-ptr blk (345970): node {inner@+0 (0xc free), refcount@+8 int32, slot@+0x10 blk (0x10 free)};
     slot ptr zeroed after dec.
   frag discipline s409: 33d8a0 (dyn-base ctor) is SEPARATE fn called by 33d820 -- not merged;
     340920/341530 split at ret 34152f (frag chain crosses pool heads); 342a20/343360 split
     at ret 34335f; 341530 tail block @342890-342a19 is INSIDE slot108 (jumps to epilogue
     @34289b, ret @3428be); 33e050 tail blocks @33e3ca-505 jump back to legs, ret @33e3c9. */

/* s410 pool (CONFLICTS:1396-:1415 first-H commissions; parachute/seat/engine + axis-label lane):
   parachute vt 0x140b98950 (.?AUc_scene_vehicle_component_parachute@@ COL 0x140bd21c0
     TD 0x140cd58d0): slot91=345a70 (211B pose-name 2-pair copy src+0x798/7b0 ->
     self+0x1a0/1b8, holder tail 8ecde0, NO ret), slot76=345ca0 (1148B logical
     serialize: base 32d590, scale@b63f30 [self+0x168] vs 0.5f, input_bool/is_open/
     parachute_factor/... keys @b6adc0-b6af70), slot107=346170 (1724B logical
     height-apply: ints [self+0x1c/20]*0.25f @bb403c, /60 f64 lane, drag lane gated
     cef64f @34669d, latch [self+0x170]=min(...,1.0f), tail 2921f0(self+0x1a0)),
     slot142=346830 (1704B logical dual-lane publish 323360 + matmuls + norm 175690).
   seat vt 0x140b0aa80 (.?AUc_scene_vehicle_component_seat@@ COL 0x140bd6dd0
     TD 0x140cd1f28): slot120=347ba0 (921B clear 2f13e0(self+0xb8) + 11x grow-min32
     8e2260 + 11 div slots), slot92=348170 (1303B logical: gate [def+0x7f8]==4,
     converts 17a9a0 x3, kin lane cmp cef64f @3483b8), slot107=3487d0 (1682B: ints
     *0.25f pose + ring lanes, sole div [ring+8] @348b6f), slot142=349e70 (1399B
     logical: gates [self+0x148]==0, memcpy x3, publish bracket 323360/323680/3239a0),
     slot147=34c7d0 (267B: base 32bc20 -> seated_id @b6ba28 + seated_peer_id @b6ba18
     inserts, peer -1 cmove from [self+0x1618]).
   engine vt 0x140b79ef0 (.?AUc_scene_vehicle_component_engine@@ COL 0x140bf62f0
     TD 0x140cdaec8): slot91=34d260 (143B rand%3 (0x55555556 magic, NOT intdiv)
     bucket (idx*3+0x39)*8 into self+0x5d8/5e0/5e8, holder tail 8ecde0, NO ret;
     distinct from parachute twin 345a70 -- do NOT merge), slot134=34d2f0 (641B:
     two keyed ring56 probes engine@/starter@, hit store [self+0x7a4], tail-jmp loop
     @34d56b, NO ret in self), slot120=34d620 (925B: clear(self+0xb8) + 4 inserts
     @+0x148..1c0 + 7 holders @ring+0xd0, 12 div slots; distinct from seat twin
     347ba0), slot3=34d9c0 (725B: 12x table-find 324a70 -> self+0x158..), slot107=
     34df80 (7853B: period counters +0x400/404/40c, angle wrap 2pi @bb49d8, derived-
     modulo div ecx=floor(v/20)+1 @34e24f (magic 0xcccccccd; NOT ring), vcall
     [rax+0x20] @34f556), slot68=34ff30 (605B identity-frame debug 1c0d20),
     slot142=350190 (1974B logical: early-out chain [[self+0x58]+0x510], 2 trig
     builds /60.0f @bb4be8 @35039b, publish 323360), slot76=350af0 (1492B logical
     serialize keys @b6bb88/b6ba48/...), slot74=3511c0 (1294B error rows:
     inline-built 'Electric not connected'/'Missing On/Off'/'Missing Number').
   axis labels (render/UI lane): 34b580 scene_comp_axis_label_build (828B, ret
     @34b898 + int3 @34b899 + jump-table DATA @34b89c targets 34b5c4/614/664/6b4/
     704/754/7a4/7f1 -- table bytes are DATA not code; axis>7 -> empty @ae18ee;
     sole E8 @3495e1 owner 349330), 34bad0 build_character_axis_label (1788B, single
     ret @34be84; gate [ctx+idx*0x10+0x11a8]==0 -> empty; flag r9b twins idx0-3
     literal-only vs literal+desc; idx>=5 '[axis %d]' sprintf legs; sole E8
     @769a30 owner 7699c0. I c_ui_keybind_label_format gloss REJECTED as identity
     (ctx axis-table keyed, UPDATE-thread sync formatting concurs). */
/* s411 pool (CONFLICTS:1416-:1435 first-H commissions; jet/multi/button + audio lane):
   jet vt 0x140b93f68 (.?AUc_scene_vehicle_component_jet_engine@@ COL 0x140bcbb90
     TD 0x140cde1f0): slot76=3525a0 (1500B logical serialize: base 32d590, bit0
     spawn_particles->[self+0x4d8], bit2 input_f32/input_f32_2/input_bool keys
     @b6bed0/b6bf00/b6adc8, outs @b6bef0/bf20/bf10, fluids/temp/rps/prop/fire
     @b6b630..b6bd1c), slot120=352d00 (717B clear 2f13e0(self+0xb8) + 9x
     grow-min32 8e2260 + 9 div slots), slot107=3534c0 (12763B height-apply:
     22 fpdivs + 2 intdivs + 4x audio_positional_mode_apply 3517c0 legs),
     slot92=3566a0 (1529B: gate [[self+0x58]+0xed4]==4, matrix copy
     [arg+0xc0]->self+0x148/158/170, 0.25f pose legs, 1 div @356b2c),
     slot100=356ca0 (2018B: def==4 gate, clear self+0x1a0 ring, 0.001f gate
     @bb3d78, 3x vec3zero, matrix block, 2 divs), slot108=3576b0 (311B:
     mode gate [[self+0x58]+0xed4] in {0,1,2}, two ring walks @+0x420/+0x408
     via per-elem 357880, divss tail [self+0x1bc]/stack), slot142=357c80
     (1435B matmul x6 + publish 323360), slot74=3582d0 (1078B error rows
     Electric not connected/Missing Input).
   audio_positional_mode_apply 3517c0 (2500B TRUE-.pdata, E8x4 sole owner
     jet107: mode ladder sub edx,1 x3 je arms + cmp edx,1 arm4; [chan+0x44]
     clamp +/- @bb3ec0 vs 1.0f @bb434c; listener legs 28b2e0 x9 + 8ec420 x18
     + indirect call r8 x4 -- NOT tickets).
   multibody vt 0x140b0ddf0 (.?AUc_scene_vehicle_component_multibody@@ COL
     0x140bf7758 TD 0x140ce3458): slot3=359090 (672B: 7x find 324a70 ->
     self+0x198..0x2c8, gate [owner+0x2b8]&0x4000, pumpjack/oil_rig temps),
     slot94=359540 (2463B logical: head gate byte [cef64f]==0, sin/cos x2 +
     converts x4 + composes x2), slot108=35a240 (3628B logical: 19 fpdivs,
     jmp rcx dispatch @35a353), slot67=35b0d0 (1416B ratio rows 1:1..1:32,
     2 divs), slot142=35ba80 (850B logical: matmul x4 + trig + publish pair).
   button vt 0x140b765f0 (.?AUc_scene_vehicle_component_button@@ COL
     0x140bd8f70 TD 0x140cd9980): slot76=35c7a0 (2210B serialize keys
     hold_duration..key_anim_value @b6c790..b6cb10), slot134=35d1d0 (660B:
     two keyed probes button/button2, 6 divs), slot74=35d5f0 (821B error
     rows), slot107=35d930 (2340B: inc [self+0x544], byte lanes +0x198/27b/27d,
     4 fpdivs, bytes past ret @35e237 are DATA not code), slot67=35f920
     (1009B %1.1f sec rows), slot133=35fd30 (2734B logical: label legs
     On/locked/Starting/<3>Off/value/value2 + vcalls [rax+0x2a8]/[rax+0x420]).
   All 19 component slots: E8x0/E9x0/qwordx1 sole vtable slot / LEAx0,
   sync caller-thread (I _thread refuted per-fn in SYMBOLS-H evidence). */

/* s412: CONFLICTS:1436-:1455 first-commissions (19 addrs, :1442 skipped-H-line-present).
   Render-lane recheck this session: render_submit_pass 0x1406d4de0 + funnel 0x1406de000 +
   unbind 0x140678e60 H lines re-read fresh (SYMBOLS-H) -- names stand (funnel arg mapping,
   unbind E8x82/3-pdata-fns, tail blit @0x1406d6614); no render symbol changes this session.
   Camera vt 0x140b5e570 (COL 0x140bcbb50, TD .?AUc_scene_vehicle_component_camera@@):
     slot3 @0x140363760 (13x 324a70 finds -> +0x160..0x5c8 stores), slot74 @0x140363a00,
     slot76 @0x140363330 (chain to 36374a), slot120 @0x140362f30 (13 grow/div legs).
   Monitor vt 0x140b7e240 (COL 0x140bd0cf8, TD .?AUc_scene_vehicle_component_monitor@@):
     slot74 @0x140367dc0, slot107 @0x1403682d0 (loop-free, 1 fpdiv), slot142 @0x1403686d0 (chain).
   Microprocessor logic-node vtables: input_video 0x140b9d9f8 slot14 @0x1403748e0 (+0xb8 vcalls),
     output_audio 0x140b08c18 slot10 @0x1403749f0 (+0xd0), input_audio 0x140b190e8 slot14
     @0x140374b30 (+0xc8) -- identical 155B/48ins ring-scan skeleton, 2 divs each.
   Microprocessor component_function vt 0x140b09fa8: slot5 @0x140376590, slot10 @0x1403769e0
     (247B change-detect, zero ring traffic). Ctors (factory 0x14038e320 sole E8 each):
     function 0x1403762e0 (vt 0x140b09fa8), clamp 0x140376c70 (vt 0x140af8d08),
     memory 0x1403776a0 (vt 0x140b10d00); base vt 0x140b5fff0 all three.
   Button dtor-clear 0x140360820 (337B, NO ret: tail-jmp 0x14033da90 @0x14036096c;
     sole E8 wrapper 0x1403607e0 sized-free 0x548). Marker pair 0x1403619c0 (1583B, Set A/B
     label legs). Camera angle 0x140366e40 (1094B, E8x1 @0x140364772 owner 0x140363e20).
   Microhelper prefill 0x140372230 (725B, E8x1 @0x140369914 owner 0x1403698d0, grid
     global 0x140d1ee28). All 19 are FIRST H lines (SYMBOLS-H s412 append); divs counted
   NOT joined (count-gated ring-mod slots). */

/* s413: CONFLICTS:1456-:1475 first-commissions (20 addrs, all zero-H-head fresh-verified).
   Property vtables (shared slot14 @0x140378920, 96B, zero+reserve+memcpy):
     property_number vt 0x140affff0 COL 0x140bed9d8 slot14 @0xb00060;
     property_toggle vt 0x140b16188 COL 0x140beb4f0 slot14 @0xb161f8;
     property_slider vt 0x140b83ad0 COL 0x140bef960 slot14 @0xb83b40.
   Orphan ring-find callback 0x14037ac80 (147B chain, 1 div): LEA-stored fn@+0xb8/out@+0xc0
     pairs in builders 0x140379580 (@0x140379ddc) + 0x14037a6f0 (@0x14037aa71); ring @owner+0x98
     fields +0x58 base/+0x60 cap/+0x64 head/+0x68 count/+0x80 needle, out @owner+0xc0.
   Microprocessor ctors (factory 0x14038e320 sole E8 each, base vt 0x140b5fff0):
     property_selector 0x14037ad20 (vt 0x140b802a8, sub output_f32 0x140b102e8, str value @+0x90);
     pid 0x14037c1c0 (vt 0x140b6db78, subs input_f32 0x140b7c800 x2 + input_bool 0x140b17138
       + output_f32 0x140b102e8, strings @+0x138/+0x150/+0x168);
     composite_write_bool 0x14037f360 (vt 0x140b72500, subs input_composite 0x140b7c590 +
       input_bool 0x140b17138 + output_composite 0x140b7bb68);
     composite_write_f32 0x14037fdd0 (vt 0x140b75808, subs input_composite + input_f32
       0x140b7c800 + output_composite -- DISTINCT sub-vt from bool twin);
     function_8_inputs 0x140381610 (vt 0x140b7dce8, 9 ring appends);
     up_down 0x1403820a0 (vt 0x140b98090, 4 %g strings);
     advanced_pid 0x140383220 (vt 0x140b13410, 7 appends);
     composite_write_f32_large 0x1403839e0 (vt 0x140b86f40, 32x idx-init 0x140375a90 loop).
   Serialize slot5s (qwordx1 vtable, head 0x1403738b0 + 909540/9099d0 legs):
     pid 0x14037c4e0 vt 0x140b6db78 slot5 @0xb6dba0 (kp/ki/kd + te/pe/pes);
     capacitor 0x14037d720 vt 0x140b0c7c0 COL 0x140bca418 slot5 @0xb0c7e8 (ct/dt/c1/c2/p);
     blinker 0x14037e0f0 vt 0x140b0a7e0 COL 0x140be9d20 slot5 @0xb0a808 (on/off/c);
     up_down 0x1403823f0 vt 0x140b98090 slot5 @0xb980b8 (r/i/min/max/is);
     advanced_pid 0x140383610 vt 0x140b13410 slot5 @0xb13438 (in1..in6 + te/pe/pes).
   Label slots: pid slot13 0x14037c9b0 (P/I/D %f legs) vt slot13 @0xb6dbe0;
     blinker slot12 0x14037e380 (On/Off Duration %1.1f sec) @0xb0a840;
     up_down slot12 0x140382700 (Increment/Reset/Clamp/Min/Max) @0xb980f0;
     up_down slot13 0x140382a80 (increment/reset value/clamp/Range, Enabled cmove) @0xb980f8.
   Event type-stub 0x14037e970 (6B mov eax,0x1c;ret, NO .pdata): qwordx4 homes --
     sign vt 0x140b57bd8 slot6 @0xb57c08; photo vt 0x140b72670 slot1 @0xb72678;
     push_to_toggle vt 0x140b87160 slot0 @0xb87160; audiovol vt 0x140ba0110 slot1 @0xba0118.
   All 20 are FIRST H lines (SYMBOLS-H s413 append :2742-:2761); divs counted NOT joined. */
/* s414 (2026-12-11) worker-H: CONFLICTS:1476-:1495 pool -- composite_write_large
   slot10 pair + bool-ctor family + pulse label + shared 0x34 stub + lua_script
   comp/subobj + bridge_audio + slot50/graph/tree dispatch + logic-slot-owner +
   xml_load + grid relink/ensure-chain. All fresh-body this session (capstone
   scan_h414 + per-head dumps); NO-.pdata stub discipline + frag-head logical
   chains recorded; divs counted NOT joined (standing publish-invariant rule).
   Composite_write_large slot10s (staging-copy twins, DISTINCT bodies):
     f32_large 0x140383f30 vt 0x140b86f40 COL 0x140bf67f8 slot10(byte+80) @0xb86f90
       (frag-head 1088B/230ins; LOGICAL 1857B/428ins to 0x140384671, ret @38436f
       mid-chain + cold jmp 0x14089e8d0 tail); helper 0x1409d97d8 round(+0.5f
       @0x140bb413c) cvtt03/04 dec -> clamp [0,0x1f]; per-channel gated lanes
       [self+0x128/0x148/0x168/0x188..] + [self+0x9fc] test.
     bool_large 0x140385270 vt 0x140b54728 COL 0x140bda120 slot10 @0xb54778
       (899B/206ins self, ret @3855f2); same staging head [self+0x88]->[self+0x970]
       + 8x movups [0x8c..]->[0x974..] + round/clamp; 7 bitfield legs ->
       callees 0x1403853c4/400/472/4e4/556/5c8/63d-class. Do NOT merge twins.
   Bool_large ctor 0x140384f20 (828B, vt 0xb54728 = slot10 vt above; sub input_composite
     0xb7c590 @+0x50; idx-init 0x140374d30; 4 appends div @38510d-class).
   Function_bool ctors (factory 0x14038e320 sole E8 ea., base vt 0xb5fff0):
     bool_4_inputs 0x1403878b0 (vt 0xb976f8 COL 0xbe04f0; subs input_bool 0xb17138
       @+0x50/+0x90/+0xd0-class; 5 appends div @387a46-class);
     bool_8_inputs 0x1403880e0 (vt 0xb5b088 COL 0xbf4120; subs input_bool @+0x50..;
       9 appends div @388311-class; geometry twin of f32 func8in 0x140381610,
       bool-vt distinct).
   Pulse slot13 label 0x140388f90 (772B): vt 0xb6bd30 COL 0xbf4f28 slot13(byte+104)
     @0xb6bd98; mode dword [self+0x50]: "on -> off" @0xb72950 / "off -> on" @0xb72940
     + "mode" @0xb62798 tag rows / "always" @0xb643a8 leg; reserve 0x14017ca10 x12.
   Shared 0x34 stub 0x14038a880 (6B mov eax,0x34;ret @38a885, NO .pdata; int3 pad
     to next fn @38a890 -- do NOT mint gap head; next fn is float-timer tick):
     qwordx4 homes -- modular vt 0x140ba9210 slot6(byte+48) @0xba9240;
     debug_spawn_animal vt 0xb8a798 slot1 @0xb8a7a0; remove_map_label_render_data
     vt 0xb7fba0 slot1 @0xb7fba8; rtf vt 0xb8ed68 slot0 @0xb8ed68. One sentinel,
     four vtables (cf. s413 event stub 0x14037e970 discipline).
   Lua_script family:
     comp ctor 0x14038b510 (859B, vt 0xba7598 COL 0xbd7950; sub input_composite
       0xb7c590 @+0x50; embedded subobj ctor 0x38bde0 @38b700 (lea [r14+0x660]);
       4 appends div @38b754-class + pred 0x1402ebf40 x2);
     slot10 tick 0x14038ba70 (481B, slot10(byte+80) @0xba75e8; register
       0x1402ebfc0(list@+0x430, +0x148) @38ba9f; subobj @+0x660; dedup array
       [list+0x20] 0x20-scan @38bacc-e3, count @[list+0x218], flag @[list+0x21c];
       live byte [self+0x9a0]; stamp [sub+0x368]=time 0x140174e40; "onTick"
       @0xb62ff4 resolve 0x1401e6070 @38bba5; gated ring copy div [sub+0x18]
       @38bbe3; tail jmp 0x1402e7250 @38bc4c -- NO ret in self range);
     subobj ctor 0x14038bde0 (361B; vt 0xb7c028 then 0xb7a3b8; ring pair @+0x28
       {arr@+0x28/cap@+0x30/head@+0x34/count@+0x38} BORN-ZERO here (1293-corrected
       J1391) + @+0x40; stamp [+0x30]=time; color block @+0x60 via 0x140194310 +
       8 immediates 0xff1a1905/322d0a/505050/1a4628/c8c8c8/15586b/2d3e58/5c6e8b;
       str tail [self+0x358] reserve/memcpy src @0xae18ee). E8x2 callers
       {0x38b700 (comp ctor), 0x1406430aa (owner 0x140643060)}.
   Bridge_audio ctor 0x14038daf0 (347B, vt 0xb503a8 COL 0xbe6b40; subs:
     input_audio 0xb190e8 @+0x50 + output-class 0xb08c18 @+0xb8, both 0x1402ec4b0
     init; owner backlinks [sub+8]=self; 2x self-append div @38dbe3/38dc2c
     single-elem [rax+rdx*8] stores). E8x2 {0x38f0bc@38efa0, 0x391a00@3919b0}.
   Slot50/graph/tree dispatch:
     slot50 helper 0x14038f340 (frag-head; LOGICAL 290B/84ins to 0x38f462):
       [child vt+0x50](child,0) UNCONDITIONAL @38f356 before [child+0x18] gate;
       owner rings @+0x98/+0xb0 search divs @38f3a5-class x4; matched slot50
       inline @38f447. E8x13 hosts (38f120/38f221/391780frag/391b10/391e10/
       7c3a90/7c7740/7c7f90).
     tree slot6 0x14038f470 (218B, E8x1-self+E9x1-root @395657): rings
       +0x98{cap@+0xa0/head@+0xa4/count@+0xa8} div @38f49a + +0xb0{cap@+0xb8/
       head@+0xbc/count@+0xc0} div @38f4da; [elem vt+0x30] x2; recurse E8 @38f52b.
     tree slot7 0x14038f550 (218B twin, [vt+0x38] @38f58e/5ce; E8x2 self+root
       @394e74 owner 394e60).
     tree slot8 0x14038f630 (254B, [vt+0x40](elem,ctx,arg3) @38f684/6c4;
       E8x1-self+E9x1-root @394e98 owner 394e60).
     graph eval runC 0x14038f810 (frag-head; LOGICAL 710B/182ins to 0x38fad6):
       4 phases owner +0xe0(C)/+0x98(A)/+0xc8(B)/+0xf8(D), sub-array @+0x38
       mod +0x40; divs x16 @38f84a-class; [r9+0x68] slot13 @38f885 +
       [rax+0x60] slot12 @38f8fb/980-class. E8x2 {38fa11-self-frag, 396b67@396aa0}.
   Logic-slot-owner ctor 0x14038fcf0 (427B self 38fcf0-38fe9b): empty-str init
     src @0xae18ee; "Microcontroller" @0xba6a30->[self+0x20]; "No description set."
     @0xba7640->[self+0x30]; dims [+0x40/+0x44]=2/2; node ctor 0x14038fea0(lea+0x78)
     @38fdc2; ring headers zeroed (+0x48/+0x1a0/+0x1b8/+0x1d0 classes). E8x5
     {393b48@393b10, 393d2a@393c80, 461254@461230, 7ba66a@7ba570, 7cc6a2@7cbae0}.
   Xml_load 0x140390850 (630B): ebx=r9d type, rdi=r8 path, rsi=rdx mgr, r12=rcx root;
     type==4 -> 0x1401f1900(mgr,path,flag=0) @3908af text-body copy; else node-text
     leg [rdi]/[rdi+8] + 0x140183bc0 @390943 -> ok; reinit 0x14038ffb0(root) @390962;
     alloc 0x4a0 0x14095ca68; head 0x140190570/0x1408d4cd0; 5-slot buffer legs
     (190790/memcpy); parse 0x14090cee0 @390a42 (r9="microprocessor" @0xb1bc10,
     stack root). E8x1 sole @7c71c0 owner 7c4720.
   Grid chain:
     relink 0x140391620 (frag-head; LOGICAL 201B/55ins to 0x3916e9, tail-jmp
       0x14038f120(rcx+0x78) @3916e4 -- NO ret): req ring @+0x48{buf@+0x48/cap@+0x50/
       head@+0x54/count@+0x58}; [req+0x50]==0 -> ensure-class 0x3916c0/0x3916f0
       @391670 else ring+0x128 [elem+8]==[req+0x50] -> [req+0x48]; divs
       @391657/6a5. E8x9+E9x2 (thunks 7c86f3/7c8883 owners).
     ensure-child 0x1403916f0 (frag-head; LOGICAL 701B/191ins to 0x3919ad):
       containers sub+0x110 (remove 0x1408c65d0 x2) + sub+0x128 (0x140390ca0 x2
       when [elem+0x18]!=0); slot50 0x38f340 x2 @391807/8c7-class; factory
       0x1403919b0(sub,edx=[rec+0x30],r8d=[rec+0x34]); append grow @39196b +
       div-append @391985; divs x6 @391746-class. E8x3 {391670@391638frag,
       7c481a+7c6b1b@7c4720}.
   All 20 are FIRST H lines (SYMBOLS-H s414 append :2762-:2781); divs counted NOT joined. */
struct pw_h_s414_placeholder { uint32_t _unused; }; /* s414 block is comment-only like s413; no new C struct minted (layouts above are prose offsets) */

/* s415 (2026-12-11) s414-nominated CONFLICTS:1496-:1515 commissions (3919b0..
   395650). Bodies: scratch/objdump_*_s415.txt + *_logical_s415.txt (scan_h415).
   3919b0 microprocessor child factory (347B self): r8d switch {0,1,6,7,8}
     -> alloc sizes {0xb8,0xb8,0x1b8,0x4e8,0x108} via 0x14095ca68, each arm
     edx==1 selects alternate ctor (10 ctors 38cdb0..38dd80-class); else null.
     E8x1 sole @39191a (ensure-child s414). G type-list concurs fresh.
   391b10 lookup+remove-by-id (758B self): ring @+0x48{buckets/cap@+0x50/
     head@+0x54/count@+0x58} scan div @391b54 for key==edx; remove legs over
     rings +0x110/+0x128 (0x1408c65d0/0x140390ca0 x2 ea.) + slot50 0x38f340 x2.
     E8x1 sole @7c6bdf. Divs x8.
   3921c0 grid rebuild (frag-head; LOGICAL 533B/154ins to 3923d5): call
     build-surfaces 0x392640 @3921e2; clear placed container sub+0x188 via
     0x8cb1c0; flip-signs 0x392540 x3 legs. E8x3 {394ed0,7f79a4,804c80}. Divs x2.
   392540 flip-signs (256B self 392540-392640, ret @39263f -- .pdata frag chain
     392540+392640 is TWO fns, do NOT merge): sign (arg^1)*2-1 (xor @39255c);
     imul pos int3 over sub+0x1d0 (imul @3925bb) + second walk; tail call
     flip-surfaces 0x392ae0 @39262b. E8x5+E9x1 (3923e0 flag-transition legs).
   392640 build-surface-containers (1175B self): clears T8 rings root+0x1a0/
     +0x1b8 via 0x8cb370 @392664-class; 7 alloc/build arms (95ca68/2f8930/
     grow-8e2260/2fa0c0 x7 ea.); append slots div x7. E8x1 sole @3921e2.
   392ae0 flip-surfaces (self 736B + frag2 to 392e21; LOGICAL 833B/252ins --
     CORRECTS 736B glosses): collect ptrs A sub+0x1a0 + B sub+0x1b8 into stack
     temp ring (grow 8e2260); per surface130 elem pos int3 *= signs + orientation
     remap jt @392da8-class; frees temp (9b6ac0 x3). E8x1 sole @39262b.
   392f80 scan+register (1249B self): "data/microprocessors/" @0xb72f00 +
     Microprocessor/xml legs; sole listdir helper 0x1f0680; file-register
     0x393b10 x1. E8x1 sole @5e7dab (scene_init). Divs x3.
   393470 NO-.pdata gap setter (97B/29ins, ret @3934d0, int3 pad to 3934e0):
     twin rings rcx+0x10{cap@+0x18} div @39348b + rcx+0x28{cap@+0x30} div
     @3934bb, both legs [elem+0x14]=0 (@393496/@3934c6). E8x1 sole @7d7088.
   3934e0 scan-rescan (1584B self 3934e0-393b10, ret @393b0f -- frag chain
     +393b10 is TWO fns, do NOT merge): head mark *(entry+0x22c)=1 @393545;
     dir legs + file-register/notify. E8x2 {7d36e4,7da66d}. Divs x3.
   393b10 file-register (363B self): slot-owner ctor 0x38fcf0 x1 + alloc/growptr
     + notify 0x393ea0; ZERO file-IO callees (K no_file_io concur). E8x2
     {3932a3,39393b}. Div x1.
   393c80 csv-register (533B self): slot-owner ctor + notify; ZERO file-IO.
     E8x1 sole @3943d9 (refresh). Divs x2.
   393ea0 rebuild-notify (669B self): reinit 0x38ffb0 @393ed3; dual-path read
     0x1f1900 vs 0x183bc0 @393fac (kind dispatch); parse 0x90cee0
     ("microprocessor" @0xb1bc10). E8x3 {393901,393c5c,393e4b}. NO divs.
   394140 file-refresh callback (806B self): test rdx,rdx je ret @394465 head;
     listdir 0x1f0680 sole helper + csv-register 0x393c80 leg. E8x0/E9x0/
     qwordx0/LEAx2 {39340e,393abc} -- fn-ptr registration, NO direct callers.
   394470 def destroy-all (319B self): free ptr array @+0x1d0 gated [+0x1d8]!=0
     @394489; ring clears +0x1b8/+0x1a0 (8cb370 x2). E8x4 {4618c1,814404,
     81497a,8c63a6}; raw E9x9 are .rdata false-positives (owners None).
   3945b0 heading virtual_8 (556B self, vt 0xb18a80 COL 0xbee178 TD
     c_ui_properties_element_microprocessor_main_heading slot1 @0xb18a88):
     alloc 0x80 child (ecx=0x80 @3945cd), "Edit Microcontroller" @0xb72f58 +
     "action_dots" @0xb72f48; zero fmt/settext. SUB note: slot1 of heading vt.
   394840 rebuild-collect (1474B self, microprocessor vt 0xb90a28 slot120
     byte+960 @0xb90de8): head slot-builder 0x394f90 @394850; 23 div walks.
     qwordx1 vtable-only. Divs x23.
   394e60 slot7-root dispatch (61B self, vt slot134 byte+1072 @0xb90e58):
     call slot7 0x38f550(this+0x1c0) @394e74; r8d=[this+0x44c]; tail-jmp
     slot8 0x38f630 @394e98 (NO ret in range).
   394eb0 finalize-flags (frag-head; LOGICAL 212B/50ins to 394f84): calls
     relink 0x391620 + rebuild 0x3921c0 on self+0x148 (@394ec4/ed0) + flag-apply
     0x3923e0-class. E8x7. Div x1 @394f1a.
   394f90 logic-slot-builder (1715B self): 10 source-ring clears (8bcf90 x2,
     8c61b0 x2, singles) + 10 alloc/grow arms (95ca68/8e2260 x10). E8x1 sole
     @394850 (394840 head). Divs x11.
   395650 slot6-root thunk (NO .pdata; 12B add rcx,0x1c0 @395650; jmp
     0x38f470 @395657; int3 pad; prev fn ENDS @395643 ret @395642, next
     .pdata @395660 slot76-dispatch -- separate fn, do NOT mint gap head):
     microprocessor vt slot121 byte+968 @0xb90df0. qwordx1 vtable-only.
   Microprocessor vt anchors verified this session: vt 0x140b90a28 (COL
     0x140bcd928, TD c_scene_vehicle_component_microprocessor): slot120
     0x140394840, slot121 0x140395650, slot134 0x140394e60.
   All 20 are FIRST H lines (SYMBOLS-H s415 append :2782-:2801); divs counted NOT joined. */
struct pw_h_s415_placeholder { uint32_t _unused; }; /* s415 block is comment-only; no new C struct minted (layouts above are prose offsets) */

/* s416 (2026-12-11) s415-nominated CONFLICTS:1516-:1535 commissions (395660..
   3a5170). Bodies: scratch/objdump_*_s416.txt + *_logical_s416.txt (scan_h416).
   395660 slot76 dispatch (frag-head; LOGICAL 1256B/336ins to 395b48, rets
     3959af/b1d/b2f): 7 ring divs @395714-class; microprocessor vt 0xb90a28
     slot76 byte608 @b90c88 (COL 0xbcd928). F preferred; J virtual_608 synonym.
   399230/399820 slot142 pose (1270B/1927B selves): inventory vt 0xb70c30
     slot142 byte1136 @b710a0; basic_dynamic vt 0xb8c360 slot142 @b8c7d0.
   39a560 slot145 tick (frag-head LOGICAL 1192B/234ins): SHARED by light vt
     0xb77780 slot145 @b77c08 AND light_dynamic vt 0xb9a3c0 slot145 @b9a848 --
     do NOT cite as light-only. G preferred; J census_confirm synonym.
   39b6a0/39c370 light slot148 (1806B self) / slot142 (frag LOGICAL 1068B,
     1 fpdiv @39c5da): light vt 0xb77780 slots 148/142 @b77c20/b77bf0.
   39d010 ldyn slot107 (1252B self, NO ret in range, 2 fpdivs @39d15b/1d2):
     light_dynamic vt 0xb9a3c0 slot107 byte856 @b9a718.
   39d500/39dd30/39e520/39ea60 ldyn slot148 (2084B) / slot142 (frag LOGICAL
     2028B, 1 fpdiv) / slot87 (1340B) / slot68 (frag LOGICAL 1208B):
     light_dynamic vt 0xb9a3c0 slots @b9a860/b9a830/b9a678/b9a5e0.
   39f6a0 marker text append (1567B self): E8x1 sole @3a4496 owner 3a4410.
   3a1ed0 comp slot76 (1103B self): composite vt 0xb99090 slot76 @b992f0.
   3a23a0 comp slot107 (frag LOGICAL 2808B/630ins, 2 fpdivs, jmp rcx x2):
     composite vt slot107 @b993e8.
   3a2ea0 grid xform (505B self): E8x1 sole @6cc1eb owner 6be1b0 traversal.
   3a3220 comp slot142 (frag LOGICAL 1241B, 1 fpdiv): composite vt @b99500.
   3a3700 comp slot67 (2445B self, 5 divs, call [rax] x1): composite vt @b992a8.
   3a4aa0 comp slot74 (1058B self): composite vt @b992e0.
   3a4ed0 quadrant append (660B self): E8x1 sole @3a31cd owner 3a31b5; tail
     past ret @3a5129..3a5164 unreached by walk (recorded).
   3a5170 grid append variant (996B self): E8x1 sole @3a4149 owner 3a4090.
   All 20 are FIRST H lines (SYMBOLS-H s416 append :2802-:2821); divs counted NOT joined. */
struct pw_h_s416_placeholder { uint32_t _unused; }; /* s416 block is comment-only; no new C struct minted (layouts above are prose offsets) */
/* s417 (2026-12-11) s416-nominated CONFLICTS:1536-:1555 commissions (3a72b0..
   3bf280). Bodies: scratch/objdump_*_s417.txt + *_logical_s417.txt (scan_h417).
   Wheel vt 0x140af8290 (COL 0x140bd9aa8 TD wheel): slot76 @af84f0 (3a72b0),
   slot92 @af8570 (3a7730), slot107 @af85e8 (3a8310), slot68 @af84b0 (3a9f70 frag),
   slot142 @af8700 (3aa450 frag).
   Wheel-advanced vt 0x140b8de58 (COL 0x140bd71b8 TD wheel_advanced): slots
   76/92/102/107/68/142/143 @b8e0b8/b8e138/b8e188/b8e1b0/b8e078/b8e2c8/b8e2d0;
   ctor 3aaa50 (E8x2 {4605a0,4bb890} alloc 0x830; band +0x510/+0x538 = 1.0-double
   bits movabs 3aab8a, NOT vt ptrs per J871); slot102 ring append div @3ac8c8.
   Friction vt 0x140b734e0 slot107 @b73838 (3b26e0, 2 divs @3b2a55/2b14);
   gyro vt 0x140b9d330 slot107 @b9d688 (3b4410 frag, logical 1689B);
   stabilizer vt 0x140b83450 slot107 @b837a8 (3b51b0 frag, head 140B + logical
   1491B); rope_hook vt 0x140b6afe0 slot107 @b6b338 (3b8850, NO ret in self).
   Radar vt 0x140b9f438 (COL 0x140bceb30): slot107 @b9f790 (3bc5e0, 24 intdivs),
   slot108 @b9f798 (3bf280, 19 intdivs); ring_478 {arr@+0x478,cap@+0x480,
   head@+0x484,count@+0x488} + ring_4b0 {arr@+0x4b0,cap@+0x4b8,head@+0x4bc,
   count@+0x4c0}. clear-twin 3b7fc0 (E8x1 sole @4c61bc owner 4c5b70).
   All 20 are FIRST H lines (SYMBOLS-H s417 append :2825-:2844); divs counted NOT joined. */
struct pw_h_s417_placeholder { uint32_t _unused; }; /* s417 block is comment-only; no new C struct minted (layouts above are prose offsets) */

/* s418 (2026-12-11) s417-nominated CONFLICTS:1556-:1575 commissions (3c1e80..
   3f8900). Bodies: scratch/objdump_*_s418.txt + *_logical_s418.txt (scan_h418).
   Sonar vt 0x140b8fd78 (COL 0x140be0328 TD sonar): slot107 @b900d0 (3c1e80,
   10701B self, 39 divs). Clear-v2 3d3ab0: frag chain 3d3ab0-3d4050, LOGICAL
   to ret @3d4024 1396B/9 divs; frag 3d4050-3d6784 is NEXT separate fn.
   Connector vt 0x140b5bd98 slot107 @b5c0f0 (3d6790, 978B, cef64f @3d68d4).
   Serializer85 head-range 3d8ec0-3d8ff0 (304B, 2 divs) + tail-leg ctor
   3d8ff0-3d9075 distinct; rings ctx+0x1c0, entry+0xa0 gate, tag 0x85.
   Door vt 0x140b6c110 slot107 @b6c468 (3da2e0, 1075B); dock vt 0x140b05688
   slot107 @b059e0 (3dc970, 1441B); door_manual vt 0x140b19450 slot107
   @b197a8 (3df1d0, 822B NO-ret tail-jmp 28ff10 @3df501); sliding vt
   0x140b19cb8 slot107 @b1a010 (3dfbe0, 785B) -- four DISTINCT slot107 bodies.
   Magall vt 0x140af4400 slot107 @af4758 (3e07f0, 2636B, 5 divs).
   Rudder vt 0x140b51b58 slot107 @b51eb0 (3e2380, 5407B, cef64f @3e2b57).
   Winch vt 0x140ba1920 (COL 0x140bcaf68): slot3 @ba1938 (3e5240, 5 finds
   -> +0x4b0/+0x4d8/+0x500/+0x248/+0x280), slot107 @ba1c78 (3e60d0, 182B),
   slot142 @ba1d90 (3e69f0 frag LOGICAL 644B).
   Indicator vt 0x140b50450 (COL 0x140bc2d60): slot107 @b507a8 (3e8720 frag
   LOGICAL 2896B, idiv @3e8ed9), slot87 @b50708 (3ebfe0 frag LOGICAL 6276B).
   Heater vt 0x140b88db8 slot107 @b89110 (3f01f0, 961B).
   Water vt 0x140b148b0 (COL 0x140be70b0): slot120 @b14c70 (3f16d0, 1092B,
   14 divs), slot3 @b148c8 (3f1b20, 1123B, 14 finds), slot107 @b14c08
   (3f1fa0, 23044B self, 0 intdivs, 28 fpdivs), slot76 @b14b10 (3f8900 frag
   LOGICAL 2214B).
   All 20 are FIRST H lines (SYMBOLS-H s418 append :2845-:2864); divs counted NOT joined. */
struct pw_h_s418_placeholder { uint32_t _unused; }; /* s418 block is comment-only; no new C struct minted (layouts above are prose offsets) */

/* s419 (2026-12-11) s418-nominated CONFLICTS:1576-:1595 commissions (3ff670..
   4622f0). Bodies: scratch/objdump_*_s419.txt + *_logical_s419.txt (scan_h419).
   Pump vt 0x140b67860 (COL 0x140beaec8 TD pump): slot107 @b67bb8 (3ff670
   frag LOGICAL 1000B, 3 fpdivs). Steam vt 0x140b03060 (COL 0x140be3690 TD
   steam): slot107 @b033b8 (40f3a0, 21072B self, mode table @414590, 34 fpdivs).
   Weapon vt 0x140afe1f0 (COL 0x140bc3e30 TD weapon): slot142 @afe660
   (42fd80 frag LOGICAL 410B, mode [[self+0x58]+0x2938] switch); submodes
   edx=[owner+0x293c]: mode2 42ff20 LOGICAL 2294B -> sub4 431000 (4658B) +
   sub56 432240 (5519B); mode47 430820 LOGICAL 956B; mode3 433f00 LOGICAL
   3254B (guard mode==3). Rx vt 0x140b6f4f0 slot107 @b6f848 (436770, 1900B).
   Modular_engine vt 0x140ba9210 (COL 0x140beaf30): slot3 @ba9228 (444080,
   32300B self, variant [[rcx+0x58]+0x2cc0] cmp 0x1c + table @44be38, 90 divs),
   slot107 @ba9568 (44bef0, 5721B, variant table @44d52c/@44d4fc, 3 divs +
   23 fpdivs). Nuclear vt 0x140b7f058 (COL 0x140bdd350 TD nuclear): slot107
   @b7f3b0 (420410, 4424B, mode [[rcx+0x58]+0x2cc8] arms) -- CORRECTS A
   unknown4/unknown5 class stems (44bef0 vt reads modular_engine, not a
   second unknown class; the two bodies are DISTINCT variants tables, do not
   merge). Tool vt 0x140b5a400 slot107 @b5a758 (44f380, 1426B, div @44f4eb).
   Oil_rig vt 0x140b8ef28 slot87 @b8f1e0 (459bc0 frag LOGICAL 919B).
   Fish_finder vt 0x140b5ea48 slot107 @b5eda0 (45a690, 1748B, 3 divs).
   Flag vt 0x140afeae8 slot107 @afee40 (45e990, 2077B, 11 fpdivs).
   Factory 4605a0 (3216B self/3515B logical incl 461230 frag; type
   [def+0x2ac] cmp 0x42 + jt @461124; E8x8 fresh owners) + microproctor
   461230 (299B; base 33d820 + vt 0x140b90a28 COL 0x140bcd928 + inner 38fcf0
   + 10 T8 headers @+0x358..+0x430; E8x2) + comp2337 461bd0 (1823B; vt
   0x140b03060 stamp -- steam vt lea fresh; E8x2) + extended 4622f0 (552B;
   vt 0x140b7f058 stamp -- nuclear vt lea fresh; E8x2).
   All 20 are FIRST H lines (SYMBOLS-H s419 append :2865-:2884); divs counted NOT joined. */
struct pw_h_s419_placeholder { uint32_t _unused; }; /* s419 block is comment-only; no new C struct minted (layouts above are prose offsets) */
