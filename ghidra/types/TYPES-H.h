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
