/* Worker D (audio) recovered layouts. Plain C, no includes.
   Offsets observed in stormworks64.exe (image base 0x140000000). */

// One generated AL buffer. Allocated 0x14 bytes (0x1401a9940 @0x1401a9964).
struct audio_buffer_obj {
    uint32_t buffer_id;      /* +0x00 ALuint, written by alGenBuffers(1, this) */
    uint32_t frames;         /* +0x04 samples: size>>1 mono16 / size>>2 stereo16 */
    uint32_t freq;           /* +0x08 sample rate */
    uint32_t size_bytes;     /* +0x0c */
    uint8_t  valid;          /* +0x10 nonzero after successful alBufferData */
    /* size 0x14 */
};

// Refcounted holder pointing at an audio_buffer_obj. Allocated 0x10 bytes
// (0x1408d93b0). Channel/source slots hold a pointer to this.
struct audio_buffer_ref {
    struct audio_buffer_obj *buffer; /* +0x00 */
    int32_t refcount;                /* +0x08 decremented by 0x1401a9a10 / 0x1408d9470 */
    /* size 0x10 */
};

// One pooled OpenAL source slot, stride 0x28 in the device manager pools.
// Verified in init 0x1401abbd0, play 0x1401a9aa0, scans 0x1401ac120/0x1401ac300.
struct audio_source_slot {
    uint32_t source_id;                    /* +0x00 */
    float gain_cached;                     /* +0x04 last gain passed to play/set-gain */
    struct audio_buffer_ref *holder;       /* +0x08 embedded buffer-holder field (qword) */
    float *pool_gain_ptr;                  /* +0x10 = pool base P (device+0x10/0x3d8/0x420/0x478);
                                              float at [P+0] multiplied into AL_GAIN
                                              (0x1401a9aa0 @0x1401a9ac1, 0x1401aa1b0 @0x1401aa1dd,
                                              0x1401a9c40 @0x1401a9de6). RESOLVED session24:
                                              init 0x1401abbd0 writes [SLOT+0x10]=P
                                              (@0x1401abd24 poolA etc.); P float ctor-set 1.0f
                                              in 0x1401bbdd0, poolA overwritten by master
                                              0x140289de0 @0x140289e74. */
    void *playback_holder;                 /* +0x18 channel-holder field (poolB/D grab
                                              0x1408d9070: slot+0x18 -> holder -> 0x30 obj,
                                              obj+8 backptr written @0x1408d91b0; also set
                                              for poolA in 0x1401ac300 tail @0x1401ac44f via
                                              0x1408d92c0). Zeroed by slot ctors. */
    uint8_t active;                        /* +0x20 nonzero while playing (poolA scans) */
    /* stride 0x28; SLOT0 = pool P + 8 */
};

// EFX effect slot, 0x0c bytes. Init helper 0x1401aba70.
struct audio_effect_slot {
    uint32_t aux_slot_id;   /* +0x00 alGenAuxiliaryEffectSlots target */
    uint32_t effect_id;     /* +0x04 alGenEffects target; used by 0x1401abaf0 */
    uint32_t effect_type;   /* +0x08 AL_EFFECT_REVERB=1 / EQUALIZER=12 / DISTORTION=3 */
};

// Device manager embedded at c_application+0x2c8 (ctor 0x1401bbdd0,
// init 0x1401abbd0, shutdown 0x1401abf80, per-frame 0x1401ac120,
// dtor 0x1401bbf60). Size at least 0x620.
// Per-pool layout (session24): float pool_gain at P+0 (ctor 1.0f), then
// n slots of 0x28 starting at P+8. Pool ends butt exactly:
// poolA P+0x10 (24 slots -> +0x3d8), poolB P+0x3d8 (1 slot -> +0x408),
// poolC P+0x420 (2 slots -> +0x478), poolD P+0x478 (4 slots -> +0x520).
struct audio_device_mgr {
    void *alc_device;                    /* +0x00 ALCdevice* */
    void *alc_context;                   /* +0x08 ALCcontext* */
    float pool_a_gain;                   /* +0x10 P float = effective master (0x140289de0) */
    struct audio_source_slot pool_a[24]; /* +0x18 one-shot sources (slots at +0x18+i*0x28) */
    float pool_b_gain;                   /* +0x3d8 P float, ctor 1.0f, no writer found */
    struct audio_source_slot pool_b;     /* +0x3e0 single absolute (non-relative) source */
    /* +0x408 poolB playback ring header {ptr+0x408, modulo+0x410, base+0x414,
       count+0x418} (ring at poolB_P+0x30 in 0x1401a9c40: idx divl 0x38(rsi)
       @0x1401a9d17; entries are 8-byte cells -> holder -> 0x30 playback chan
       {buf_holder*+0, slot*+8, pos f32 +0x10/14/18, range+0x1c, gain+0x20,
       loop byte+0x24, played offset+0x28, erase-flag byte+0x2c}; inserter
       CONCLUSIVE negative session27 (PROGRESS-D session25/27): whole-text
       lea+0x408 (44) + add reg,0x408 (13) all other structs; mega +0x408
       leas are net-stream objs; no [reg+0x2c8] device-ptr loads in audio
       ranges; count [mgr+0x418] never written outside ctor/dtor -- ring
       stays empty, a9c40 skips @0x1401a9ce9; legacy/dead poolB.
       Consumption 0x1401a9c40 erases finished entries via ring-erase
       0x1408d8ed0 @0x1401a9efa (cell release 0x1408d91d0 frees 0x30 chan +
       holder) -- unreachable while ring empty. */
    float pool_c_gain;                   /* +0x420 P float, ctor 1.0f, no writer found */
    struct audio_source_slot pool_c[2];  /* +0x428 streaming sources */
    float pool_d_gain;                   /* +0x478 P float, ctor 1.0f, no writer found */
    struct audio_source_slot pool_d[4];  /* +0x480 streaming sources */
    /* +0x520 voice-channel ring header (poolC base +0x100: ptr+0x520,
       modulo+0x528, base+0x52c, count+0x530). Scanned by 0x14028a610 loop2
       (arg2=[mgr+8]+0x420 @0x14028b5fc) and cleaned by 0x1401aa310 head
       (holder refcount [entry+8]==1 @0x1401aa3a0 -> stop [chan+0x30] slot
       via 0x1408d8ad0 @0x1401aa3ba, release both chan rings, compact).
       Entry identity = audio_voice_channel by layout match (slot*+0x30
       test, positional byte+0x64, float+0x68 clamp in a610; inserter not
       found -- no lea +0x520/+0x100 push site by displacement grep).
       +0x538 listener position float[3] (rdx arg to 0x1401a9c40
       @0x1401ac26e and 0x1401aa310 @0x1401ac287, lea 0x538(rbp)). */
    /* +0x540..0x547 unused/unknown */
    int64_t last_time_ns;                /* +0x548 time_qpc_ns() at last update */
    struct audio_effect_slot fx_reverb;  /* +0x550 AL_EFFECT_REVERB */
    uint32_t lowpass_filter_id;          /* +0x55c single shared AL_FILTER_LOWPASS */
    uint32_t fx_enabled;                 /* +0x560 set to 1 at init */
    struct audio_effect_slot fx_equalizer; /* +0x564 AL_EFFECT_EQUALIZER (underwater EQ) */
    struct audio_effect_slot fx_distortion;/* +0x570 AL_EFFECT_DISTORTION (underwater) */
    /* +0x580 ticket/condvar lock object (~0xa0 bytes):
       +0x50 condition variable, +0x98 serving ticket, +0x9c next ticket
       (relative to lock base). Helpers 0x14095e8d0/e8f4/ec38/ebc4. */
    uint8_t lock_object[160];            /* +0x580 */
    /* total >= 0x620 */
};

// Positional-audio channel object (partial; fields as touched by
// 0x14028a610, 0x14028ad80, 0x14028bdd0, 0x14028b210, 0x14028c390, 0x14028bfd0).
// NOTE: +0x30 is a float (dist_min), not a pointer -- corrected this session
// from 0x14028c390 @0x14028c41e-426 (movss [rbx+0x30]/[rbx+0x34]).
struct audio_positional_channel {
    double pos_x;             /* +0x18 */
    double pos_y;             /* +0x20 */
    double pos_z;             /* +0x28 */
    float dist_min;           /* +0x30 falloff near range (0x14028c390) */
    float dist_max;           /* +0x34 falloff far range (0x14028c390, 0x14028bfd0) */
    float gain_scale;         /* +0x38 multiplied after clamp01 (0x14028c390 @0x14028c450) */
    int32_t pitch_numerator;  /* +0x3c used as AL_PITCH numerator in 0x14028bdd0 */
    float field_40;           /* +0x40 multiplier in 0x14028bfd0 attenuation */
    float attenuated_gain;    /* +0x54 written by 0x14028bfd0 (movss [rdi+0x54]) */
    uint8_t field_58;         /* +0x58 underwater flag read in 0x14028ad80 */
    uint8_t flag_64;          /* +0x64 routing/reverb-send flag read in 0x14028a610 hash scan */
    void *holder_68;          /* +0x68 CORRECTED 2026-12-09 session21: nested holder* to the
                                 pool slot -- zeroed qword @0x14028b426 in create 0x14028b2e0,
                                 dereferenced [[[chan+0x68]]] to slot in 0x14028bdd0
                                 @0x14028bea3/@0x14028bee5, released via no-delete holder
                                 release 0x1401ad270(chan+0x68) in 0x1408ec420 @0x1408ec467.
                                 The float clamp [0.015,0.5] at +0x68 @0x14028a7b5-ba-be is in
                                 0x14028a610's loop2 over the DEVICE+0x420 hash (arg2 =
                                 [mgr+8]+0x420 @0x14028b5fc), whose entry pointee layout
                                 (+0x30 slot*, +0x64 byte, +0x68 float) matches the voice
                                 channel -- identity vs this struct UNRESOLVED, do not merge.
                                 Prior "env_gain float" reading was that hash pointee.
                                 RESOLVED 2026-12-09 session23: the hash pointee IS
                                 audio_voice_channel -- creator 0x1401aa200 allocs 0x70,
                                 zero-inits +0x30 slot / +0x64 byte / +0x68 float and
                                 inserts the holder into the poolC+0x100 hash @0x1401aa296-2f8;
                                 a610 reads the same three fields on the same pointee. */
    /* other fields not recovered */
};

// Environment layer object (0x120 bytes, built by 0x14028d120; layers at
// env_mgr+0x10/+0x130/+0x250 from 0x14028da40). Update 0x14028d410.
struct audio_env_layer {
    uint8_t enable_00;        /* +0x00 if 0, [this+0x48] forced to 1.0 (0x14028d410) */
    float range_04;           /* +0x04 */
    float range_08_min;       /* +0x08 */
    float range_0c;           /* +0x0c */
    float fade_10;            /* +0x10 crossfade weight in 0x14028d410 */
    uint8_t flag_14;          /* +0x14 */
    float field_18;           /* +0x18 */
    float field_1c;           /* +0x1c range base vs +0x18/+0x20 */
    float field_20;           /* +0x20 vs 8000.0/27000.0 in 0x14028d410 */
    uint8_t flag_24;          /* +0x24 */
    uint8_t flag_25;          /* +0x25 */
    float field_28;           /* +0x28 */
    float field_2c;           /* +0x2c */
    float field_30;           /* +0x30 */
    float thresh_34;          /* +0x34 compared vs computed gain [this+0x4c] */
    float thresh_38;          /* +0x38 */
    float thresh_3c;          /* +0x3c */
    float min_gain_40;        /* +0x40 maxss floor for [this+0x4c] */
    float add_44;             /* +0x44 added before clamp in 0x14028d410 */
    float gain_48;            /* +0x48 computed gain A */
    float gain_4c;            /* +0x4c computed gain B */
    uint8_t disabled_50;      /* +0x50 if nonzero 0x14028d410 returns immediately; set to 1 by stop-all 0x14028d2d0 @0x14028d351 */
    /* +0x58 float multiplier read by 0x14028d7e0 ([rcx+0x58]) */
    float field_58;           /* +0x58 */
    /* +0x60..+0x11f: 6 subchannel slots, stride 0x20 (see below) */
};

// One env subchannel slot (stride 0x20 at layer+0x60, also walked by
// 0x14028d360 at [holder+0x60] and [holder+0xc0]).
struct audio_env_subchannel {
    uint32_t sound_id;        /* +0x00 library id, set by ctor 0x14028d120, read by start 0x140289fb0 */
    uint32_t byte_offset;     /* +0x04 seek offset applied as AL_BYTE_OFFSET on start if +0x0d; zeroed on stop */
    float gain_out;           /* +0x08 [slot+8] = gain * [layer+0x58] (0x14028d7e0); ctor sets 1.0 then d7e0(0) */
    uint8_t state_0c;         /* +0x0c playing flag: set by start 0x140289fb0, cleared (as word with +0x0d) by stop 0x14028a160 */
    uint8_t state_0d;         /* +0x0d seek-pending: if set at start, AL_BYTE_OFFSET=+0x04 applied and byte cleared */
    uint8_t loop_flag_0e;     /* +0x0e loop byte passed to play 0x140289870; ctor sets 1 (0x14028d120) */
    void *holder_chain_10;    /* +0x10 -> [+8] is device mgr (lock at mgr+0x580) */
    void *source_holder_18;   /* +0x18 -> [[this]] source slot (alSourcef AL_GAIN) */
    /* stride 0x20 */
};

// Positional manager (c_audio_positional_manager): `this` of 0x14028bdd0 /
// arg1 of 0x14028c390. Identity corrected 2026-12-08 session9/10: NOT the
// env manager (env layers live at env_mgr+0x10/+0x130/+0x250). Evidence:
// 0x14028bdd0 slots lea r14,[rcx+0x28] @0x14028bdf5, device mgr [this+8]
// lock +0x580 @0x14028be16-1a, master gain [this+0xe4] @0x14028be9a.
struct audio_positional_manager {
    void *vtable;                 /* +0x00 = 0x140b7cf98, exactly ONE slot (0x14028b210 remove_channel); COL 0x140bc44a8 @ vtable-8 */
    struct audio_device_mgr *device_mgr; /* +0x08 lock at +0x580 */
    uint8_t hash_10[0x18];        /* +0x10 channel hash (buckets/mask/count), zeroed in ctor 0x14028b0c0 */
    void *channel_ptrs[16];       /* +0x28 env/positional channel holders, ctor 0x14095c9f8 elem 0x14028c480 */
    double listener_x;            /* +0xa8 read by 0x14028c390, zeroed in ctor @0x14028b111;
                                     WRITERS FOUND 2026-12-08 session15: in mega-fn 0x1407425a0,
                                     movsd [rax+0x13c8] @0x1407481ee / +0x13d0 @0x1407481fc /
                                     +0x13d8 @0x14074820a (rax=[r15]=game obj; positional embed
                                     gameobj+0x1320 proven @0x1407467c2, so +0xa8/+0xb0/+0xb8 here),
                                     sourced from local doubles [rbp-0x30/-0x60/-0x40] built
                                     @0x140747fc4-df (also stored to gameobj+0x4940/48/50) */
    double listener_y;            /* +0xb0 */
    double listener_z;            /* +0xb8 */
    float orient_f32[8];          /* +0xc0..+0xdf EIGHT FLOATS (not doubles -- corrected session15):
                                     movss [rax+0x13e0..0x13fc] @0x140748213-24e (gameobj+0x13e0 =
                                     mgr+0xc0), computed @0x140748104-255 from [r15+0xa88..0xaa8]
                                     fields; ctor zeroed the same span as qwords */
    float field_e0;               /* +0xe0 (was dword_e0): movss [rax+0x1400] @0x14074825c from
                                     [rbp+0x38] (sum built @0x1407480c3-ff); ctor-zeroed @0x14028b142 */
    float master_gain_e4;         /* +0xe4 multiplied into gain in 0x14028bdd0 @0x14028be9a; NOT written by ctor (zero-init by allocator?) */
    /* embedded c_math_blend_value_float_ base at +0xe8 (ctor @0x14028b148-18c):
       vfptr at blend+0x18 = this+0x100 (vtable 0x140b9fbd8, EXACTLY 2 slots:
       virtual_0 scalar-deleting-dtor 0x1408de590 free size 0x30, virtual_8
       0x1408d2880 returns fabsf(float[this_vfptr+0x24]) > 0.001f i.e. reads
       mgr+0x124 = blend+0x3c); blend-relative fields: +0x20 qword=0
       (this+0x108), +0x28=1.0f, +0x2c/+0x30 qword=1.0f pair, +0x34=10.0f,
       +0x38 qword=1.0f pair, +0x40=1.7f (0x3fd9999a), byte+0x44=2,
       word+0x48=0 (this+0x130/0x131 dist-scale flags). Standalone blend
       size is 0x30 (dtor free) but embedded here it spans to +0x48+. */
    uint8_t blend_e8[0x48];       /* +0xe8..0x12f */
    uint8_t dist_scale1_130;      /* +0x130 if set, 0x14028c390 dist*=4.0 (@0x14028c40d); ctor-zeroed as blend tail word; WRITER FOUND session15: movzx eax,[gameobj+0x4930]; mov [gameobj+0x1450],al @0x1407467b2-b9 immediately before positional update 0x14028b5c0 @0x1407467c9 (same rcx object, embed +0x1320 @0x1407467c2). Source byte gameobj+0x4930: UPDATED session16 -- complete .text grep for [reg+0x4930] and lea/add imm 0x4930 finds ONLY the read @0x1407467b2, the zero-write @0x1407d3e6c (vehicle-editor exit, which also zeroes neighbours [rbx+0x48f8] qword @0x1407d3e76, [+0x4900] dword @0x1407d3e84, [+0x4908] qword @0x1407d3e7d -- those displacements likewise have no other writers), and rsp stack leas. No set-to-1 writer by displacement/immediate exists in the shipped binary; either set via computed base/struct copy (unfound) or NEVER SET (dead x4 scaling, cf. dead seek-pending byte) */
    uint8_t dist_scale2_131;      /* +0x131 if set, dist*=4.0 again (@0x14028c41a); ctor-zeroed; sole byte write to [reg+0x1451] in .text is @0x1405ec1ce inside 0x1405ebd20 (r13 object, source byte [veh+0x274] via chain [r13+0xbb9f8]->[+0x90]->[0]); correspondence r13+0x1451 == positional+0x131 (embed +0x1320) NOT verified -- flagged, do not over-claim */
    /* size >= 0x132 */
};
/* Embeds (session16): game object at +0x1320 (ctor sites 0x1405e6940/
   0x140899440-family; update call lea [r15+0x1320] @0x1407467c2); menu
   object at +0xb9e08 RELATIVE TO THE WRAPPER EMBED (ctor lea
   rcx,[rdi+0xb9e08]; call 0x14028b0c0 @0x140899619-620 in 0x140899440,
   whose this is the wrapper embed at menu_root+0x33e0 -- see SESSION22
   correction below; dtor 0x14089add0 @0x14089adf9). Menu update wrapper 0x1405f6910
   calls d410 x3 then 0x14028b5c0 @0x1405f6971 with NO listener-double
   writes in its head; all six [reg+0xb9e08] lea sites in .text checked
   (0x1405f5e75 arg2 to 0x1405591a0, 0x1405f675a stack struct for
   0x14056b960, 0x1405f696a update, 0x1405f6b10 stack struct, ctor, dtor):
   menu listener doubles +0xa8/+0xb0/+0xb8 appear to stay ctor-zeroed
   (0,0,0) in menu mode -- no menu listener writer found.
   SESSION19 UPDATE: the two menu stack-arg callees that receive the
   positional ptr -- 0x14056b960 (stack arg @0x1405f6768, call
   @0x1405f677f) and 0x1402c2d20 (stack arg var_30h @0x1405f6b17, call
   @0x1405f6b41) -- contain NO [reg+0xa8/+0xb0/+0xb8] displacement writes
   (objdump range scans; only hit is a [rbp+0xb0] stack local in
   0x1402c2d20 @0x1402c2df2). 0x14056b960 is a generic scene-snapshot
   builder (ring loops, vtable getters, float copies to +0x234..).
   SESSION21 UPDATE (SUPERSEDED by SESSION22 correction below): v16/v40
   heads prove r13=rcx (menu root this) @0x14083a81f/@0x14083e491.
   SESSION22 CORRECTION: there is ONE menu positional mgr and ONE env
   mgr. The wrapper 0x1405f6910 is called with rcx=[menu_root+0x33e0]
   (lea rcx,[r13+0x33e0] @0x14083ea6f, call @0x14083eaa5 in v40), so
   wrapper-relative +0xb9e08 (positional) == root+0xbd1e8 (v16/v40 bdd0
   @0x14083db6b/@0x14083e706, v24 stop-all @0x14083e2ef, [+0xe4] writes
   @0x14083db64/@0x14083e6ff) and wrapper-relative envmgr +0xb9a98 ==
   root+0xbce78 (v16 dc50 lea @0x14083db47; layers +0xbce88/bcfa8/bd0c8).
   Ctor 0x140899440's this is that wrapper embed, not the root. The
   prior "second instance / diff 0x3e0" framing was wrong (actual diff
   0xbd1e8-0xb9e08 = 0x33e0, exactly the wrapper embed offset).
   Listener doubles at root+0xbd1e8+0xa8 still have no found writer
   (session19 wrapper-caltee scans). */

// Inline ring/vector header used twice in the stream channel (at +0x00
// played-history, 0x10-byte entries; at +0x20 tile list, 0x18-byte entries).
// Append logic @0x1401ab5e0 0x1401ab7b5-0x1401ab7f9: if count(+0x10)==size(+0x08)
// grow via 0x1408e14a0(max(size*2,0x20)); count++; idx=(base(+0x0c)+count-1)%size.
struct audio_ring_vec_hdr {
    void *entries;      /* +0x00 */
    uint32_t modulo_08; /* +0x08 div divisor for idx */
    uint32_t base_0c;   /* +0x0c index base added before modulo */
    uint32_t count_10;  /* +0x10 appended count / loop bound */
    uint32_t field_14;  /* +0x14 */
};

// One tile-list entry (stride 0x18, vector at stream_channel+0x20).
// RESOLVED 2026-12-08 session11/12: this is NOT the sound-library entry
// (whose +0x10 is a buffer holder*, copy ctor 0x140288fc0). Tile entry+0x00
// is the tile filename (copied @0x1401ab85f-867, loaded via 0x1401a9940
// @0x1401ab87b), +0x08 its string length, +0x10 its decoded byte length
// (subtracted in the skip loop @0x1401ab796 and summed in resume
// @0x14028969c). Populated by playlist XML load 0x14093c5c0 (sole caller
// 0x1401ab5e0 @0x1401ab70f, stack arg5 = &chan+0x20) -> 0x14094d260 ->
// 0x1409596f0, which reads XML attrs per <tile> node: "file_name" ->
// +0x00 via 0x140190a90, "data_size" -> +0x10 via 0x1408f36c0 (default 0
// on missing attr). byte_len is therefore author-supplied (shipped XMLs:
// 2646000 = 15s stereo16 @44.1k), never validated against the decoded
// buffer size at load time (see PROGRESS-D 2026-12-08 23:18 fix #25).
struct audio_tile_entry {
    const char *filename; /* +0x00 */
    uint32_t filename_len;/* +0x08 */
    uint32_t byte_len;    /* +0x10 decoded PCM bytes; resume/skip sums */
    uint32_t field_14;    /* +0x14 */
};

// One played-history entry (stride 0x10, vector at stream_channel+0x00),
// appended @0x1401ab803-81b: +0x00 = [chan+0x38] played count at append,
// +0x08 holder slot zeroed then filled by 0x1401a9940 @0x1401ab87b (rcx=&entry+8).
struct audio_played_history_entry {
    uint32_t played_count; /* +0x00 */
    uint32_t field_04;
    struct audio_buffer_ref *holder; /* +0x08 */
};

// Sound-library entry (stride 0x18, array index (id+2) in 0x140289870;
// copy ctor 0x140288fc0 sole caller 0x14028b2e0 @0x14028b363). Distinct
// from audio_tile_entry despite same size: +0x10 is a holder pointer.
struct audio_sound_library_entry {
    char *name;                        /* +0x00 mm_string data */
    uint32_t name_len;                 /* +0x08 */
    uint32_t field_0c;
    struct audio_buffer_ref *holder;   /* +0x10 assigned via 0x1408ecde0(&dst+0x10) @0x140289013 */
};

// Refcounted holder for a stream channel (0x10 bytes, same shape as
// audio_buffer_ref but pointee is the 0x58 channel). Refs are held by the
// pool slot field (slot+0x18) and by music_mgr+0x50. Release helpers
// 0x1401a9fd0 (slot variant: first clears [chan+0x18]=0 @0x1401a9ff2) and
// 0x1408d8cf0 (generic) dec [holder+8]; at 0 they destroy the channel:
// tile-vec dtor 0x1408d4d90(chan+0x20) frees per-entry filename strings +
// array, history-vec dtor 0x1408d8e40(chan) releases each entry buffer
// holder via 0x1408d9470 (incl. alDeleteBuffers) + frees array, then free
// chan 0x58 and holder 0x10, clear the field. Assign helpers 0x1408d8b90 ->
// tail 0x1408ecb20 release old and inc [new+8] @0x1408ecb9d.
struct audio_stream_channel_ref {
    struct audio_stream_channel *channel; /* +0x00 */
    int32_t refcount;                     /* +0x08 */
    /* size 0x10 */
};

// Streaming channel object allocated 0x58 bytes by 0x1401ab5e0 (music/env
// stream start), stored at music_mgr+0x50 while playing.
// Layout from alloc zeroing @0x1401ab61e-65f plus holder-chain writes
// @0x1401ab675-76a ([rcx+0x18]=0, [rcx+0x3c]=5, +0x38=0, +0x40=arg68,
// +0x44=0, +0x48=arg70, +0x4c=arg78, +0x55=1) and resume @0x140289678-6ad.
struct audio_stream_channel {
    struct audio_ring_vec_hdr history_vec; /* +0x00 played-history vector (0x10 entries) */
    void *source_slot_18;   /* +0x18 zeroed at alloc; resume derefs [rax+0x18]->source_id @0x1402896ad-c6, gated nonzero */
    struct audio_ring_vec_hdr tile_vec; /* +0x20 tile-list vector (0x18 entries); fields +0x20 ptr/+0x28 modulo/+0x2c base/+0x30 count */
    uint32_t field_34;      /* +0x34 */
    uint32_t tile_played_38;  /* +0x38 played count gate (@0x140289678); inc'd per tile skipped @0x1401ab7a2 */
    uint32_t field_3c_init5;  /* +0x3c set to 5 @0x1401ab67f on channel creation; meaning unknown */
    float fade_duration_40;   /* +0x40 = arg68h float (0x1401ab5e0 head); fade step = dt/[+0x40]
                                 in 0x1401aa310 tail @0x1401ab33e (fade-out) / @0x1401ab460 (fade-in);
                                 overwritten on the OLD channel at playlist switch @0x140289640
                                 (=switch fade float xmm3) and to 20.0f in 0x140289280 head @0x1402892xx */
    float fade_level_44;      /* +0x44 current fade level 0..1: set 0.0/1.0 by gain branch
                                 @0x1401ab9a6/9c7, ramped in 0x1401aa310 by dt/[+0x40] */
    float base_gain_48;       /* +0x48 = arg70h float; AL_GAIN = [+0x44]*[+0x48]*[[slot+0x10]] @0x1401ab363/48b */
    uint8_t field_4c;         /* +0x4c = arg78h byte; also written in 0x140289280; read in refill @0x1401ab137/a6 */
    uint32_t fade_state_50;   /* +0x50 state machine in 0x1401aa310 tail: 0=fading-in (ramp up to 1,
                                 @0x1401ab475-47c sets 1), 1=playing, 2=fading-out (ramp down to 0
                                 then stop+release @0x1401ab39d-3dc); init in 0x1401ab5e0 gain branch */
    uint8_t fade_out_54;      /* +0x54 set by switch code @0x14028964c / 0x140289280 head; polled
                                 @0x1401ab3e6 (state1) and @0x1401ab44d (state0): requests fade-out */
    uint8_t alive_55;         /* +0x55 init 1 (read by 0x140289280 @0x1402892db as channel-alive);
                                 cleared on fade-out completion @0x1401ab39d/@0x1401ab447 and
                                 at refill restart @0x1401ab158 */
    /* size 0x58 */
};

// Music globals block initialised by 0x140289090 at 0x140d066c0.
// String fields are mm_string-like (ptr/length/capacity).
// Expanded this session from 0x140289280 (per-frame state machine):
// [this+0]=60 (ticks/sec divisor), counters/thresholds, target vs applied.
/* 0x10-byte mm_string: verified stride 0x10 in 0x1402895e0 (@0x1402896fa
   len dword at entry+0x10 relative to array base +0x08, ptr qword at +0x08
   relative) and dtor 0x140a00d10 (count=4). */
struct audio_mm_string10 {
    char *data;               /* +0x00 */
    uint32_t length;          /* +0x08 */
    uint32_t capacity;        /* +0x0c */
};

struct audio_music_globals {
    uint32_t ticks_per_sec;               /* +0x00 @0x140d066c0 = 0x3c=60, used as *120/*300/*600 in 0x140289280 */
    uint32_t header_04;                   /* +0x04 */
    struct audio_mm_string10 theme_paths[4]; /* +0x08 main @0x140d066c8, low @+0x18, mid @+0x28, high @+0x38; index = playlist_id 0..3 in 0x1402895e0 */
    float music_gain;                     /* +0x48 @0x140d06708 = 1.0f */
    int32_t mood;                         /* +0x4c @0x140d0670c = 5; actually now-playing playlist_id: 0..3 = theme_paths index, 5 = sentinel none/default (0x1402895e0 guard @0x140289610) */
    struct audio_stream_channel_ref *current_channel; /* +0x50 @0x140d06710 zeroed at
                                              init. CORRECTED 2026-12-08 session16:
                                              this is a refcounted HOLDER*, not the
                                              channel: [[this+0x50]] is the channel
                                              (e.g. [chan+0x40]=20.0f @0x1402892be via
                                              rax=[mgr+0x50], rcx=[rax]). Refs held by
                                              mgr field and pool slot+0x18 (see
                                              audio_stream_channel_ref) */
    uint8_t fade_flag_58;                 /* +0x58 @0x140d06718 byte */
    uint32_t counter_5c;                  /* +0x5c @0x140d0671c++ per call when mood==5 */
    uint32_t counter_60;                  /* +0x60 @0x140d06720++ per call otherwise */
    int32_t current_mood;                 /* +0x64 @0x140d06724 = -1 */
    /* +0x68..0x7f applied params: tail of 0x140289280 copies [+0x88]/[+0x98] here */
    uint8_t applied_params[24];           /* +0x68 */
    int32_t mood_applied;                 /* +0x80 @0x140d06740 = [this+0xa0] copied at tail of 0x140289280 */
    uint32_t mood_timer_84;               /* +0x84 @0x140d06744 counters vs 36000/72000 frames */
    float target_param_88;                /* +0x88 @0x140d06748 compared vs 80.0f [0x140bb4c08] */
    /* +0x8c..0x97 unknown */
    float target_param_98;                /* +0x98 @0x140d06758 compared vs 5.0f */
    uint8_t flag_9c;                      /* +0x9c */
    uint8_t flag_9d;                      /* +0x9d */
    int32_t mood_target;                  /* +0xa0 @0x140d06760 switch index 0,1,2,3,5 in 0x140289280.
                                             Writers: menu virtual_40 (=1 @0x14083f189), 289280 timer resets (=2 @0x1402894a6, =3 @0x1402893e1),
                                             net mood receiver @0x140860657 via mgr ptr [game+0x138a0] after UNSIGNED clamp [0,4] of
                                             event+0x10 by 0x1408f6920 @0x140860646 (mood=0 reachable -> playlist_id 5 path, see PROGRESS-D) */
    /* size >= 0xa4 */
};

// 0x30-byte channel object pointee of the second holder at source_slot+0x18
// in the 0x1408d9070 TU (poolB grab). Nested-holder release resolved
// 2026-12-08 23:00: releasing the channel holder calls
// 0x1408d9470(rcx=this_obj) because +0x00 is an embedded holder field.
struct audio_channel_obj_30 {
    struct audio_buffer_ref *buffer_holder; /* +0x00 dec'd/freed via 0x1408d9470(rcx=this) */
    struct audio_source_slot *slot_backptr; /* +0x08 written @0x1408d91b0 (0x1408d9070 tail);
                                               compared vs &poolB SLOT0 in 0x1401a9c40 @0x1401a9eb4-bb */
    float pos[3];                           /* +0x10/14/18 (listener-relative in 0x1401a9c40
                                               dist calc @0x1401a9d38-78; copied to AL_POSITION
                                               @0x1401a9dbf via xmm2/xmm3/stack) */
    float range;                            /* +0x1c squared-compare cutoff @0x1401a9d5b-7b */
    float gain;                             /* +0x20 multiplied by [[SLOT+0x10]] pool float */
    uint8_t loop;                           /* +0x24 AL_LOOPING select @0x1401a9df9-0d */
    uint8_t pad_25[3];
    uint32_t played_offset_frames;          /* +0x28 += freq*dt (wrapper freq @0x1401a9e38-50) */
    uint8_t erase_flag;                     /* +0x2c if nonzero entry erased @0x1401a9ea1-a9 */
    /* size 0x30 (sized-free in 0x1408ecbf0 @0x1408ecc49) */
};

// Settings struct audio-relevant fields (loader 0x1402782f0, sole caller
// 0x1408fd210). EMBED: c_application+0x58 -- lea rcx,[rbx+0x58] @0x140897508
// in c_application.virtual_128 (0x1408974f0) passing rcx=settings to
// 0x140278050 @0x14089750f (verified session15). Volume CONSUMERS still not
// pinned: the per-frame gain blocks in 0x140790850 @0x140793547/5a5/602 read
// floats [gameobj+0xbacc0/+0xbacc4/+0xbb3c0] which have NO direct-displacement
// writers anywhere in .text (objdump grep complete) -- set via computed base
// or struct copy; mapping to settings+0x14..0x24 unverified.
// UPDATED session16: app tick 0x1408e08d0 head (160 insns) contains no
// settings consumers (device update only). In mega 0x140790850 the float
// [r12+0x10] is broadcast to env layer multipliers: [gameobj+0x14c0] (L1
// +0x58), [+0x15e0] (L2 +0x58), [+0x1700] (L3 +0x58) and master [+0x1460]
// (envmgr+0x08) @0x1407934d2-f1, right after the 0x14028bdd0 call
// @0x1407934ca; r12+0x08/+0x14 are multiplied for the tail stream gain
// @0x14079364b-652. r12 is a per-frame snapshot struct whose filler was
// not traced; do not equate its fields with settings volumes yet. The
// bacc0/bacc4/bb3c0 gain blocks are gated by byte [gameobj+0x15d8]
// @0x14079352c/58d/5ec = envmgr+0x180 = env layer2 +0x50 (disabled_50) by
// layout arithmetic -- coupling noted, intent unverified.
// Partial: only audio offsets recovered; struct is larger.
struct audio_settings_fields {
    uint8_t muted_sfx;         /* +0x04 "muted_sfx" @0x140b50938 default 0 */
    uint8_t muted_music;       /* +0x05 "muted_music" @0x140b50928 default 0 */
    /* +0x06..+0x13 other (non-audio) fields */
    float volume_master;       /* +0x14 "volume_master" @0x140b50cf8 default 0.0f passed; getter 0x1408f3de0 stores default verbatim on missing key in read mode (byte[cfg+0x498]==0) @0x1408f3ebc -- see PROGRESS-D session 2026-12-08 23:05 */
    float volume_sounds;       /* +0x18 "volume_sounds" @0x140b50bb0 default 0.0f passed */
    float volume_environment;  /* +0x1c "volume_environment" @0x140b50d38 default 0.0f passed */
    float volume_music;        /* +0x20 "volume_music" @0x140b50d18 default 0.0f passed */
    float volume_voice;        /* +0x24 "volume_voice" @0x140b50d90 default 1.0f [0x140bb434c] */
    /* CONSUMERS RESOLVED 2026-12-09 session19: the five volumes are copied
       (in struct order master/sounds/environment/music/voice) into
       c_event_game_to_logic_set_audio_volumes events by creator
       0x140695dd0. Caller @0x14084e3f4 proves the offset mapping: it passes
       settings_save_to_xml(settings=rdi+0x50) and then floats
       [rdi+0x64..0x74] (=settings+0x14..0x24) to the creator. The event is
       enqueued on the logic queue (0x140236ed0) and dispatched in mega
       0x140790850 case 28 @0x140793499 (event payload +8/+0xc/+0x10/+0x14/
       +0x18). Case-28 uses: master->poolA gain fn 0x140289de0 +
       music gain clamp01(music*master) stored to music_globals+0x48;
       sounds->positional master_gain_e4 [gameobj+0x1404] before bdd0;
       environment->env layer multipliers + envmgr master [gameobj+0x1460];
       voice (+0x18) NOT read in case 28 (voice gain product is
       [rsi+0x74]*[rsi+0x64] at playback @0x1408600a9-b6, rsi identity
       unresolved). r12 in mega 0x140790850 is the EVENT object (arg7,
       popped by 0x140694230 in callers 0x14086a4c0/0x14086cfa0), not a
       settings snapshot struct -- prior r12-snapshot framing corrected.
       The [gameobj+0xbacc0/+0xbacc4/+0xbb3c0] float factors in case 28
       still have no displacement writers (holders at +0xbacb0/+0xbacb8/
       +0xbb3b8); mapping to settings fields unverified. */
    /* size >= 0x28. Reset fn 0x140278840 sets ALL five volumes to 1.0f
       @0x140278894-8b0 (and muted word+4=0 @0x14027888e), so the
       missing-file path is NOT silent; only an existing save.xml whose
       save_data node lacks individual volume_* keys yields 0.0 via the
       read-mode getter default (see PROGRESS-D 2026-12-08 23:18). */
};

// Volume-state object passed as arg1 to audio_poolA_set_master_gain
// 0x140289de0. Game embed: gameobj+0x17c8; menu embed: menu+0xb9ec8
// (both proven by call sites @0x140793499 / @0x14083db18). The +0x18 field
// is the music-globals pointer in both embeds (gameobj+0x17e0 pointee is
// the 0x140d066c0 block whose +0x48/+0x50 case-28 writes; menu+0xb9ee0 is
// the known music mgr ptr field). Earlier fields unrecovered.
struct audio_volumes_state {
    uint8_t field_00[0x10];   /* +0x00..0x0f unrecovered */
    uint8_t mute_byte_10;     /* +0x10 if nonzero, 0x140289de0 forces poolA gain 0 (@0x140289e04); likely a muted_sfx copy, semantics from fn only */
    uint8_t field_11[3];
    float master_gain_14;     /* +0x14 stored verbatim from arg float @0x140289dff before mute check */
    struct audio_music_globals *music; /* +0x18 gameobj+0x17e0 / menu+0xb9ee0 */
    /* size >= 0x20 (arg1 passed by address of embed) */
};

// c_event_game_to_logic_set_audio_volumes (0x20 bytes, RTTI TD
// 0x140cd0008, vtable 0x140ba0110, virtual_8 returns 28). Creator
// 0x140695dd0; dispatched in mega 0x140790850 case 28 @0x140793499.
// Payload order = settings volume order (proven session19).
struct audio_set_volumes_event {
    void *vtable;              /* +0x00 = 0x140ba0110 */
    float volume_master;       /* +0x08 -> poolA gain + music clamp01(music*master) */
    float volume_sounds;       /* +0x0c -> positional master_gain_e4 */
    float volume_environment;  /* +0x10 -> env layer multipliers + envmgr master */
    float volume_music;        /* +0x14 */
    float volume_voice;        /* +0x18 NOT read by case 28 */
    /* size 0x20 (dtor free 0x20 @0x140695fac) */
};

// c_server_to_client_event_voice_message (0x50 bytes, vtable
// 0x140b51ac0 single slot 0x14021e380 serializer, type id 2 stored at
// +0x08 as qword by factory @0x140228fc3). Creator 0x14022bbe0; receive
// factory in server->client switch @0x140228fb1; apply handler = type-2
// case @0x14085fd05 in mega 0x14085f6a0 (jump table RVA 0x8682bc idx1).
struct audio_voice_message_event {
    void *vtable;              /* +0x00 */
    uint64_t type_id;          /* +0x08 = 2 (factory qword store) */
    void *voice_data;          /* +0x10 serialized field via 0x140188f40 @0x14021e397; passed as rdx to Steam decompress vfunc @0x14085fd56 (mm_string-like data ptr, len at +0x18) */
    uint32_t voice_data_len;   /* +0x18 dword; r8d to decompress @0x14085fd51 */
    uint8_t field_1c[4];
    void *field_20;            /* +0x20 serialized via 0x1401889c0 @0x14021e3a3 (string init 0x14017b550 at +0x20 in factory @0x140228fe8) */
    uint8_t field_28[8];
    uint32_t sample_rate_30;   /* +0x30 dword (serializer @0x14021e3ba); stack arg to decompress @0x14085fd39 and r9d (rate) to upload 0x1401aa090 @0x1408600bb */
    uint16_t speaker_id_34;    /* +0x34 word; player lookup via 0x14023f660 @0x14085fdc3 */
    uint16_t field_36;
    float field_38;            /* +0x38 float; positional gain formula (x-15.0)/range... @0x14085febc-cb; also stored to chan-copy+0x50 @0x140860138 (chain identity unresolved) */
    float rel_pos_3c[3];       /* +0x3c..0x47 float3 relative position (serializer double+dword @0x14021e44a-456; creator 3 dwords from ptr @0x14022bc81-88); written to voice channel +0x58/5c/60 @0x14085fe1e-2e */
    float field_48;            /* +0x48 float (serializer dword @0x14021e48e); -> chan+0x68 @0x14085fe0e and xmm2 arg to 0x1401aa070 @0x14086013d */
    uint8_t field_4c;          /* +0x4c byte; -> chan+0x64 @0x14085fdf5-fe (byte==1 selects positional resample branch @0x14085feb2) */
    /* size 0x50 (factory alloc @0x140228fb1 / creator @0x14022bc02) */
};

// Voice channel object reached via player+0x78 holder chain in the
// type-2 handler ([[player+0x78]] pointee @0x14085fdfb). NOT
// audio_positional_channel (offsets differ in meaning). Layout completed
// 2026-12-09 session21 from the four upload/gain/pos/flags helpers, all
// taking rcx=&player+0x78 field (r14) and dereferencing field->holder->chan:
// 0x1401aa090 PCM upload (ring push at +0x00), 0x1401aa1b0 set gain via
// [chan+0x30] slot, 0x1401aa180 set position doubles at +0x38/40/48,
// 0x1401aa070 set flags byte+0x64 / float+0x68.
struct audio_voice_channel {
    struct audio_ring_vec_hdr packet_ring; /* +0x00 ring of 8-byte holder cells: arr+0,
                                 modulo+8, base+0xc, count+0x10; push in
                                 0x1401aa090 GROWS when count==modulo
                                 (0x1408e2260 max(2*mod,0x20) @0x1401aa0e1-fe)
                                 so it never overwrites a live cell (fix #36
                                 eviction-leak hypothesis REFUTED session22);
                                 consumption releases all cells in the
                                 0x1401aa310 head cleanup @0x1401aa3dc-445 */
    uint8_t field_14[4];
    struct audio_ring_vec_hdr packet_ring2; /* +0x18 second cell ring: ptr+0x18,
                                 modulo+0x20, base+0x24, count+0x28; cells
                                 released via 0x1401a9a10 in the same
                                 0x1401aa310 cleanup @0x1401aa420-445, ring
                                 destroyed via 0x1408d8d70(chan+0x18) */
    uint8_t field_2c[4];
    void *source_slot_30;      /* +0x30 pool slot* dereferenced by set-gain 0x1401aa1b0
                                 (chain field->[holder]->[chan+0x30]; [slot+4]=gain,
                                 alSourcef(AL_GAIN, gain**[slot+0x10]) @0x1401aa1d6-e4) */
    double pos_38;             /* +0x38 absolute position doubles written by
    double pos_40;             /* +0x40 0x1401aa180 @0x1401aa190-a3 (3 qword copies) */
    double pos_48;             /* +0x48 */
    float field_50;            /* +0x50 range float; creator default 15.0f (qword
                                 0x41700000 store @0x1401aa267 in 0x1401aa200); overwritten
                                 from event +0x38 @0x140860121-138 */
    float sort_key_54;         /* +0x54 voice priority sort key written per frame in
                                 0x1401aa310 gain loop: clamp([+0x50]/dist_to_listener,
                                 xmm8=0.0f @0x1401aa500, xmm9=1.0f [0x140bb434c] @0x1401aa504)
                                 @0x1401aa61c-657; zeroed+skipped when queued bytes
                                 (sum wrapper+0xc over ring@+0x00 cells) <= 0x1000 AND
                                 [+0x30]==0 @0x1401aa598-5a6; then bubble-sorted desc
                                 @0x1401aa671+ (swap via 0x1408eca40) */
    float rel_pos_58[3];       /* +0x58/5c/60 relpos floats from ev+0x3c/40/44
                                 @0x14085fe1e-2e; read back + added to listener pos
                                 @0x1408600d6-0f7 (corrected uint32->float) */
    uint8_t positional_64;     /* +0x64 byte from ev+0x4c @0x14085fdfe; ==1 positional
                                 resample/dither/noise branch @0x14085feb2, ==0 skips to
                                 upload @0x14086000f (own-voice skip @0x14085fe4b) */
    uint8_t field_65[3];
    float field_68;            /* +0x68 float from ev+0x48 @0x14085fe0e / 0x1401aa070;
                                 pitch divisor (int)([x]*1920.0 [0x140bb4cf8] + 128.0
                                 [0x140bb4c40]) @0x14085ff12-27 AND noise threshold
                                 term xmm7=(xmm13-[x])*10.0 [0x140bb4ad4] @0x14085fee7-f0 */
    /* size 0x70: alloc in creator 0x1401aa200 @0x1401aa225-228 (ecx=0x70), zero-inits
       both ring headers (+0x00 @0x1401aa23a-241, +0x18 @0x1401aa244-254), +0x30 slot,
       pos doubles +0x38/40/48, +0x50=15.0f, +0x64 byte, +0x68 float; holder {chan,0}
       assigned to caller out-field via 0x1408eca40 @0x1401aa296 and inserted into the
       poolC (device+0x420) hash @+0x100 @0x1401aa29b-2f8. Locked wrapper
       0x1401ac6a0 (sole caller of 0x1401aa200 @0x1401ac73b); its callers in mega
       0x14085f6a0 @0x14085f159 (rcx=[rbp+0x88]+0x2c8) and @0x1408601e0
       (rcx=[rbp-0x80]+0x2c8) assign the result to player+0x78 via 0x1408eca40
       @0x14085f15f-166 / @0x1408601e6-ed. */
};

// c_application_state_game state-ring fields (RTTI ctor 0x140899650,
// vtable 0x140b104a0) -- recovered session25 from mediator 0x14084e2b0
// (full dump) + whole-text +0x35c store census (only 5 stores in .text;
// 3 are other structs: float 0.1f @0x1406a68e3, int arrays @0x1403262f9 /
// @0x140797524).
struct audio_game_state_ring_fields {
    void *ring_arr_338;        /* +0x338 state-object ring array (zeroed in ctor
                                 @0x1408996cf-d9 with mod+0x340/base+0x344/count+0x348) */
    uint32_t ring_mod_340;     /* +0x340 ring modulo (divisor in mediator @0x14084e336) */
    uint32_t ring_base_344;    /* +0x344 ring base added to next-index @0x14084e324-336 */
    uint32_t ring_count_348;   /* +0x348 */
    void *current_obj_350;     /* +0x350 current state object ptr (mediator stores
                                 ring[(base+next)%mod] here @0x14084e347; compared vs
                                 [this+0xce178]/[this+0xce190] subobjects) */
    int32_t current_idx_358;   /* +0x358 applied state index; mediator copies
                                 +0x35c here @0x14084e36d after exit slot+0x20 on old
                                 obj / enter slot+0x18 on new obj (both vcall with
                                 r9=&this+0x358 out-field @0x14084e314/356) */
    int32_t next_idx_35c;      /* +0x35c requested next index USED AS RING OFFSET:
                                 idx=(base+next)%mod @0x14084e32c-343. Writers (2, both
                                 game-root): =4 @0x14085183e in fn 0x140851780 (after
                                 enqueueing two 0x10 logic events on queue +0xce6b8 via
                                 0x140236ed0 + call 0x1407a1ea0; sole callers
                                 @0x14085141b/@0x140851428); =3 @0x140860273 inside
                                 network_event_ring_dispatcher 0x14085f6a0 (when
                                 word[r15+0x338]==word[r12+0x10] after call
                                 0x1405f2640). Initial 0 (qword zero @0x1408996e6).
                                 Physical meaning of indices 0/1/2/4 still unresolved
                                 (84e2b0 clears [[this+0xce150]+0x11c] for 1/2/4 unless
                                 [[[this+0xce150]+0x58]==1 @0x14084e379-398; nonzero
                                 current zeroes sounds+env in volumes enqueue). */
    /* State ring push order (session27, factory 0x14084b0d0 slot2, INLINE
       ring pushes -- no 0x1408f4750 calls): idx0=[+0xce150] 0x128 pause-menu
       iface (vt 0x140b08ca0, into +0xcdcd0 ring @0x14084ba35); idx1=sim
       [+0xce190] ctor 0x1407a2a80 (into +0x338 ring @0x14084baf8); idx2=
       [+0xce178] ctor 0x1407cbae0 @0x14084bb75; idx3=[+0xce180] ctor
       0x140831e60 @0x14084bbf7; idx4=spawning [+0xce198] 0x500 vt
       0x140bb1e48 @0x14084bcb2; idx5=[+0xce188] ctor 0x140815850
       @0x14084bd51. slot+8 called on all ring states @0x14084bdd2.
       next_idx writers map to ring offsets: =4 -> idx4 spawning (via
       0x140851780 from 84f550 cases 25/26); =3 -> idx3 (dispatcher type6
       @0x140860206). Tiny 0x90 workforce objs (UI finals) go to +0xcdca0
       ring, not +0x338. NOTE poolB feeder (session27 CONCLUSIVE negative):
       whole-text lea +0x408 (44 sites) + add reg,0x408 (13) + mega
       +0x408 net-stream objs + no [reg+0x2c8] device loads in audio ranges;
       poolB ring count [mgr+0x418] never written outside ctor/dtor --
       poolB ring stays empty (a9c40 skip @0x1401a9ce9), legacy/dead. */
};

/* session28 additions: stop/start lifecycle + ticket protocol + stamp ring.
   Game-root [331] = update-thread-running flag (ctor word 0x01 @0x1408996b3
   => [330]=1,[331]=0). Writers: stop 0x14084df30 clears @0x14084df5f AFTER
   join; start 0x14084e0f0 sets @0x14084e284 BEFORE spawn tail-jmp; dtor fn
   0x14084c850 clears @0x14084c88a after inline stop. Worker live iff
   current==sim && byte[[sim]+0x3010]!=0 && [330]!=0 (reconcile @0x14084d6e6).
   Tickmain single-flight: main fallthrough only when ![331] or !sim-current. */
struct timestamp_ring_owner {
    uint8_t pad_00[0x18];
    void *entries_18;          /* +0x18 array ptr, entry stride 0x58 */
    uint32_t count_20;         /* +0x20 */
    uint8_t pad_24[4];
    uint8_t lock_28[0xa0];     /* +0x28 ticket lock: +0x48 owner TID, +0x4c recursion,
                                  +0x50 condvar obj, +0x98 serving, +0x9c next */
};
/* Device ticket lock @mgr+0x580 (helpers 0x14095e8d0 acquire->0x14095e6d0,
   0x14095e8f4 release, 0x14095ec38 cv-wait, 0x14095ebc4 serving-advance+signal):
   audio callers release the underlying lock before their bodies and only
   advance serving after (ac6a0 @0x1401ac727/763, ac120 @0x1401ac197/2af,
   a610 @0x14028a6a7/a931). Ticket order is preserved; mutual exclusion of
   hash bodies is NOT provided by this lock. */

/* session29 additions: voice-hash capacity (fix #51) + state identities.
   Voice hash @poolC+0x100 (mgr+0x520): ctor 0x1401bbdb zeroes {arr+0x100,
   mod+0x108 (qword), count+0x110 (dword)} @0x1401bbedb-e9; device init
   0x1401abbd0 touches NO hash field (sources/filters/effects only) -- hash
   starts empty, first insert grows 0->0x20 @0x1401aa2b2-b9. aa200 grow is
   the ONLY 0x1408e2260 call on this header (aa310's 4 grows are chan rings
   /vec0x10, not the hash). aa310 DOES shrink/realloc the hash (see CORRECTION below) (shift-remove
   @0x1401aa480-b6 + count-- only, no realloc call on +0x100). Count is
   dword [poolC+0x110]; aa310 reads it into r15d at 5 sites
   (@0x1401aa360/4ed/661/70b/f3c) without re-reading under any lock. So the
   cross-thread realloc hazard is two-sided (grow+shrink; see CORRECTION below)
   creations (startup); after that inserts never realloc. Remaining hazard
   is count/bucket mutation mid-scan (shift-remove/shrink vs a610/aa310 scans),
   not allocator tearing. Preallocating 0x20 in ctor closes even that.
   State ring (game root +0x338, RTTI session29): idx0 pause-menu iface
   [+0xce150], idx1 c_game_state_simulation [+0xce190] (vt 0x140b1b778,
   TD .?AUc_game_state_simulation@@ 0x140ccad90), idx2
   c_game_state_vehicle_editor [+0xce178] (vt 0x140b524f8, TD 0x140ccaea0),
   idx3 c_game_state_character_editor [+0xce180] (session28), idx4
   c_game_state_spawning [+0xce198], idx5 c_game_state_mission_editor
   [+0xce188] (vt 0x140af1010, TD 0x140ce5b88). Mediator volume gate:
   current_idx!=0 zeroes sounds+env (idx2/idx4/idx5 + idx0-pause when
   entered) -- only idx3 joiner and boot idx0 hear ambience. sim+0x3010:
   28 whole-text refs, 0 displacement stores, 0 stores in sim/game clusters
   ([+0x300c..0x300f] overlap = 0 hits); sim ctor 0x1407a2a80 initializes
   ranges +0x1a10..+0x3c88 only (no +0x3010 write, no bulk memset in ctor
   head/mid) -- byte is most likely set via computed base or struct copy
   (same caveat class as gameobj+0x4930 / menu listener doubles), NOT
   proven always-zero. Do not claim [331] never sets on this alone. */

/* session29 CORRECTION (same session, post-verification): aa310 DOES realloc
   the voice hash on shrink: after shift-remove @0x1401aa480-b6, if count==0
   teardown frees buckets (@0x1401aa4c5, arr=0/mod=0 @0x1401aa4ca-d1); elif
   count<mod/2 && mod>0x20 halve via 0x1408e2260(rcx=hash,edx=mod>>1)
   @0x1401aa4e0-e3. 0x1408e2260 is generic resize (alloc/memcpy/free).
   So realloc hazard is two-sided (insert-grow worker vs cleanup-shrink
   main); prealloc alone insufficient -- snapshot/hold-lock needed. */

/* session30 additions:
   - c_application_state_game int-ring at +0xce130 {arr+0xce130, mod+0x138,
     base+0x13c, count+0x140} (drained by 0x140869530 @0x14086965f-6a4 into
     0x14084f550 r9d). ONLY immediate pusher into this ring with game-root
     displacement is imm10 in game slot15 0x14084f230 @0x14084f40a (grow
     0x1408e7fa0 inline). Values 25/26 (spawning requests via 0x140851780)
     are register stores (not immediates) -- push sites still unfound;
     whole-text *4-immediate census in 14084-14086 = imm10 @0x14084f40a +
     imm30 @0x140840b31 (different ring: game+0xbdb90 ctx).
   - Voice-chan queue note: F's request_code_context pattern (byte+0x199,
     qword+0x1a0, ring+0x440) for game ctx game+0xcdcf0 -> ring game+0xce130
     matches the same gates in 0x14084f399-3aa (byte+0xcde89==0 =
     ctx+0x199, qword+0xcde90==0 = ctx+0x1a0) -- do not re-derive.
   - Settings snapshot identity RESOLVED (session30): the r8 snapshot arg to
     0x14086a260 is the inner-app+8 object (same embed as c_application+0x58
     settings via [r8+0x64..74] = settings+0x14..0x24 with settings at +0x50).
     869530's volumes ORIGINATE from UI getters (0x14024ea40/div100/clamp01),
     wrapper stores them into the snapshot -- so snapshot is a write-back
     cache of the settings struct, not an independent volumes source.
   - sim+0x3010: enter (0x1407ac830) and exit (0x1407ac920) dumps contain
     NO +0x3010 write; ctor callees contain only string memcpy calls
     (0x1409a1120 with small string lens). Setter remains unfound
     (computed-base/struct-copy not excluded). */

/* session31 additions: dual-holder emitter object walked by
   0x14055a880 (stride 0xc8; entry arrays below). Audio-relevant
   fields proven by holder-chain + gain writes:
     +0x08 positional mgr ptr (rcx for 0x140289870 @0x14055b231/42d)
     +0x10 holder* channel A (sound 0x53 play @0x14055b235, stop @0x14055b2af)
     +0x18 holder* channel B (sound 0x55 play @0x14055b431, stop @0x14055b4aa)
     +0x20 float dist-gain clamp01 result (0x14055ca60 -> [rbx+0x20] @0x14055b1de)
     +0x24 float dist-factor (1-x)^2 * scale @0x14055b3e2, else 0 @0x14055b48a)
     +0x28 ptr to sub-object with pos doubles +0xa8/0xb0/0xb8 (copied to stack pos @0x14055b15d/361)
     +0x58/+0x5c/+0x60/+0x64 smoothed float pos (lerp toward +0x70/78/80 target, 0.99 snap @0x14055b5be-c6)
     +0x68 float smooth alpha (+0.01 step [0x140bb3dd8], clamp [0,1] @0x14055b5ef-606)
     +0x70/+0x78/+0x80 double target pos (written @0x14055b61f-628)
   Holder object (r15=[rbp+0x90] in 55a880): float gain scale +0x08,
   byte mute gate +0x180 (0x14055b30f/401/50b) -- identity unresolved.
   Restart object for 0x1402ded20: byte +0xa0 latch, ptr +0x98 ->
   byte +0x1e, float ptrs +0x70/+0x78 (derefs else 1.0), ptr +0x68
   sound-obj arg, holder field +0xa8. No merge with 55a880 object. */

/* session32 additions:
   - 55a880 ring headers PROVEN (session32 full dumps):
     rcx game root: ringA @+0xc8 {arr+0xc8,mod+0xd0,base+0xd4,count+0xd8}
       (lea rdi,[rcx+0xc8] @0x14055a8ff; count cmp [rcx+0xd8] @0x14055a8f2;
       walk @0x14055a920-94a) -- holds ctor/dtor-queue objs (vtable chain
       0x140bb02b0/0x140b83b98 overwritten in ctor @0x14055a976-79; entries
       gate dword[entry+0x114]>0 @0x14055a94a, fields +0x120/+0x128 queue,
       +0x130/+0x150 zeroed). NOT plain emitters.
     rcx game root: ringB @+0xe0 {arr+0xe0,mod+0xe8,base+0xec,count+0xf0}
       (count [rbx+0xf0] @0x14055ae89; walk @0x14055aebc-ed8).
     rcx menu holder @+0xb9f40 (game frame: [r13+0xbaca0]=+0xbaca0 top-level
       array +0xbaca0, env mgr arg r13+0x1458 @0x1405ec443; menu frame:
       [rsi+0xb9f40] = wrapper @+0xb8620):
       ringC @+0xf8 {arr+0xf8,mod+0x100,base+0x104,count+0x108} stride 0xc8
       (@0x14055abb0-bf8, @0x14055aff5-b024; entry gate byte[entry+0x88] @0x14055b02b).
     rcx: ringD @+0x130 {arr+0x130,mod+0x138,base+0x13c,count+0x140} (entries
       passed to 0x14055e770 @0x14055ad85-c9, ring freed if count==0 @0x14055adec-f4).
     +0x110: rotation counter (%30 @0x14055ae6e-7d), gates a 39-call/value sub-walk.
     rcx: byte@+0x128 = (byte DAT_140cef64f==0) @0x14055a8dc-e6.
     Entry fields proven: +0x04 float (10.0*0.2 scale, [0x140bb4ad4]=10.0,
       [0x140bb3ff0]=0.2 pefile), +0x68/70/78... doubles smoothed.
   - c_ui_properties_element_audio_play_once (vtable 0x140b7a468, COL
     0x140bc27c0, TD .?AUc_ui_properties_element_audio_play_once@@ -- single
     inheritance, CHD numBase=0 @0x140be0c70; slots 0..37, slot37=0x1402ded20
     RESTART @0x140b7a590, slot0=0x1402deeb0, slot1=0x1402deb10 clone-156).
     Ctor 0x1402de9f0 (object size 0xb0, sole caller factory 0x1408ca6e0
     @0x1408ca76e; vtable chain mm_ui_element 0x140b93570 -> 0x140babb70 ->
     c_ui_element_composite_ext 0x140b92b70 -> c_ui_properties_element
     0x140aff558 -> audio_play_once @0x1402dea91-98; fields +0x58=0.28f
     [0x3e8f5c29], +0x5c=0.1f [0x3ccccccd], +0x60=0x80ffffff, +0x68=r8,
     +0x70=r9, +0x78=stack, string clone @+0x80, byte+0xa0=0 @0x1402deadd).
     Factory 0x1408ca6e0 (3 callers @0x1403ee85f/995/@0x1403fbe24 -- all in
     0x1403exxxx/0x1403fxxxx UI builders, NOT dispatched via vtable slots).
     Restart obj == this element (0x2ded20 this+0x98/+0xa8/+0x68/+0x70/78/
     +0xa0 fields all set in ctor 2de9f0 @0x1402dea9b-dd).
   - 0x1405e80d0 remainder: two-loop stride-0x270 ring walk (@0x1405e81ac,
     reset-helper calls @0x1405e8244), ring @+0x64b8 {arr@+0x64b8,...} push
     (@0x1405e8264-96ff4750), holder queue (+0xbb420/+0xbb430/+0xbb440 cells ->
     free via list @0x1405e85f1-60 @0x1408f4750-style), ring @+0x62a8 batch
     clear @0x1405e86b9-d9; ret @0x1405e8704 (size 0x640, spans 0x5e80d0-0x5e8704). */

/* session33 additions (slot37 census):
   - [vtbl+0x128] census (session33_out.txt): 792 indirect call [reg+0x128] sites
     whole-text (rax 776, r9 11, rdx 4, r8 1); 0 sites in factory UI ranges
     0x1402d-0x14030/0x1403e-0x14040; 0 sites with factory/vtable-0x140b7a468 ref
     in prior 60 insns. Bucketed by MB: 0x1406xxxxx 451, 0x1407xxxxx 119,
     0x1405xxxxx 95, 0x1408xxxxx 81. In tick-relevant ranges: frame tick 1
     (@0x1408e2163, on [rdx+0x98] obj via mov rax,[rcx] then [rax+0x128], r8b=1 +
     dl=(byte[rcx+0x81]==0) -- a DIFFERENT object's slot37, not element dispatch);
     tickmain area 2 (@0x14084fe21/ffee, rcx=[r14+0xce150]+0x88 UI-root object,
     rdx=&game+0xcdcf0 -- slot37 on the pause-UI subobject, not audio_play_once);
     mega790850 30; mega85f6a0 area 6 (@0x14086996b rcx=[[ce150]+0x78]+0x80,
     @0x14086a082/a3 rcx=[[ce150]+0x68]+0xb0/+0xb8 gated current==[ce178]
     vehicle-editor, @0x14086a1c4/e9/218 sibling paths). NONE proven to dispatch
     to c_ui_properties_element_audio_play_once::slot37 (0x1402ded20): every site's
     receiver derivation differs from the factory ring (owner+0x8). Base slot37
     mm_ui_element::slot37 = 0x14032e3d0 (head @session33_out: builds handler
     table, stores [rcx+8]-8=rcx -- generic element event handler, NOT a no-op
     stub 0x14008fce0). c_ui_properties_element slot37 = stub 0x14008fce0, so
     audio_play_once's override is the ONLY non-stub slot37 in its ctor chain --
     reachability requires a vcall [vtbl+0x128] on a factory-built element from
     code not isolated this session. Factory pushes into owner+0x8 ring
     (@0x1408ca786-c9: grow 0x1408e2260 on [r14+0x8], idx=((count-1)+base)%mod --
     layout {arr+0x8,mod+0x10,base+0x14,count+0x18} relative owner save), owner
     r14 = rcx arg; callers pass rcx=r15 (@0x1403ee85f/995) / r14 (@0x1403fbe24),
     identity unresolved. */
/* session34 additions:
   - 55a880 ringB walk @0x14055aeb0-0x14055aff5: entries rsi=[[rbx+0xe0]+idx*8],
     gate dword[rsi+0x48]>0; per sub-entry: byte->float/255.0 ([0x140bb4c74]=255.0
     pefile) @0x14055afb6-c6, pos via nested ring rsi+0x00 ({arr,mod+8,base+0xc})
     + doubles rsi+0xb8/c0/c8, call 0x1403049a0(rcx=[[r8+r9*8+8]] if !=0 &&
     [rcx]!=0, rdx=&pos[rsp+0x50], r8=&[rsp+0x40], xmm3=4.0 [0x140bb4908],
     stack float=byte/255) @0x14055afdd. Same call shape in ringC walk
     @0x14055b13a (rcx=[entry+0x90] deref, byte[entry+0x88] gate @0x14055b02b,
     float=edx/255.0).
   - 55a880 ringC walk #1 @0x14055abd0-0x14055ad60: idx div [rbx+0x100] +
     imul 0xc8 @0x14055abea; matrix copy (32B) from [r11+0x98]+0x18 into
     entry+0x08 @0x14055ac08-45; doubles smoothed:
     [r11+0x68/70/78] -=/+= combinations of [r11+4]*10.0*0.2 *
     [r10+0x20/28/30] and [r10+0/8/10]*xmm9 @0x14055ac47-f4; then [r10] *=
     [r11+4] scale @0x14055acfa-d53.
   - 55a880 ringD drain @0x14055ad6d-dc: gated byte DAT_140cef64f!=0; entries
     16B stride in [rbx+0x130] ring (arr+0x130,mod+0x138,base+0x13c,count+0x140;
     idx*2 bytes); per entry calls 0x14055e770(rcx=[rdx+rcx*8],
     rdx=[rdx+rax*8+0x8], r8d=[...+0xc], r9d, stack r13) @0x14055adc9; then
     frees arr via 0x1409b6ac0 @0x14055adec (ring emptied every call).
     0x14055e770 itself: gated same DAT byte; walks ring at [rsp+0x70]+0x1c0
     ({arr+0x1c0,mod+0x1c8,base+0x1cc,count+0x1d0}), for entries with
     byte[entry+0xa0]==0 calls 0x14022e170(rcx=[entry+0x108]+0x18,
     r8=[r15+0x50], r9d=r14d, stack {word 0, ebx}) @0x14055e7fb.
   - 55b146 audio section re-verified: 0x14055f330(rcx=rbx) @0x14055b149,
     listener doubles [[rbx+0x28]+0xa8] -> stack, 0x1402c3d40 @0x14055b18f,
     dist-gain 0x14055ca60(rcx=rbx,rdx=&pos) @0x14055b1c2, squared clamp01
     -> [rbx+0x20] @0x14055b1c7-de. Floats: [0x140bb4c74]=255.0,
     [0x140bb4908]=4.0, [0x140bb4558]=0.4 (f64), [0x140bb4490]=0.1 (f64). */
/* session35 additions:
   - 0x1403049a0 is a lazy-init particle-spawn REGISTRAR, not a position
     updater (CORRECTS session34 provisional typing): if [rcx+8]==0 it
     allocs 0x60 (zeroed + dword+0x34=1.0f + dword+0x58=0x50) into [rcx+8],
     ring-pushes rcx into the new object's ring @+0x00 (grow 0x1408e2260)
     and pushes [rcx+8] (r14) into ring [[rcx+0x10]]; then falls through
     (rcx=[rdi+8], stack float*=0.1f [0x140bb3f50]) tail-jmp 0x140302050.
     Sibling 0x140304af0 same shape with 0x98 alloc (extra zeroed +0x58..0x88,
     float stack arg movzx-normalized, tail at 0x140304cxx unread).
   - 0x140302050 = particle-emitter spawn loop (entry after int3 pad to
     0x14030204f; direct callers: NONE -- reached only by tail-jmp from
     3049a0/304af0-family): rcx obj fields +0x38/40/48 = pos doubles,
     +0x50 = stack float, +0x54 = xmm3, count = clamp01-ish
     (int)(stackfloat*0.5 [0x140bb413c] + [rcx+0x30]) capped 0x1000-[rcx+0x28];
     per particle: ring push 0x38-byte entry into rcx+0x18 vec (grow
     0x1408e2470), then 10x CRT rand 0x1409b379c (~9 in loop body + tail
     cdq/idiv [rcx+0x58]=0x50) computing random pos doubles
     (rand/32767.0 [0x140bb4d94] * spread - spread/2 sign mask [0x140bb6380]
     + center [r14]), random vel floats (rand/32767*0.1 [0x140bb3f50]
     -0.05 [0x140bb3ec0] + [r15+0/4/8]), life floats (rand/32767 + 0).
     Cost scales with spawn count (up to 0x1000 particles/call).
   - Factory owner (0x1408ca6e0 rcx): ring at owner+0x08 {arr+0x08,mod+0x10,
     base+0x14,count+0x18} inline-pushed (grow 0x1408e2260 @0x1408ca7a5,
     idx=((count-1)+base)%mod @0x1408ca7b8-c2) + subobject [owner+0x28]
     slot0 vcall @0x1408ca776-783. Callers: fn 0x1403ed870 (r15=r8 arg,
     r14=rdx, rsi=rcx; gates [rsi+0x58]+0xe78==3/0xb) and fn 0x1403fafc0
     (r14=r8, rdi=rdx, rsi=rcx; gates [rsi+0x58]+0xecc 0x15/0x16/0x1d).
     Owner class unresolved (do not name). Sibling factory 0x1408ca7f0
     (0x90 alloc, ctor 0x1402e19f0) has identical owner-ring push. */

/* session36 additions:
   - Registrar/spawner stack-arg PINNED (0x1403049a0 -> 0x140302050): registrar
     writes 0.1f [0x140bb3f50] to [rsp+0x88] (its frame) = spawner arg6; spawner
     count reads arg5 [rsp+0xf0] = caller byte/255 slot, untouched. Count =
     trunc(arg5*0.5[0x140bb413c] + [rcx+0x30] frac) capped 0x1000-[rcx+0x28],
     frac remainder stored back; count==0 exits before any rand. From 55a880
     callers (byte<=255 => arg5<=1.0): <=1 particle/call/site/frame under the
     frac<1 invariant (init 0 @alloc). The 0x1000 cap / 10-rand loop is NOT
     reachable at volume from 55a880 -- fix #61 downgraded for this family.
     Sibling 304af0->302620: byte arg5 normalized (movzx/store byte), arg6 =
     clamp01 float -> [rcx+0x94]; count=trunc(arg6*0.2[0x140bb3ff0]+frac)
     capped 0x400-[rdi+0x28]; color path RGB bytes/255*0.2, scale 50/400 by
     [rcx+0x91]==arg5-byte. Callers: 304af0 x3 (@0x14030d592 byte0,
     @0x14030d602, @0x1404f1a85 byte1).
   - RingB byte source (55a880 @0x14055afb6): eax=BYTE[rax+r10*2] where rax=
     [rsi+0x18] 16B-entry array (div [rsi+8] @0x14055af02, shl 4 @0x14055af07),
     r10d = dword[[rsi+0x38] + r9*8] (r9 = idx*2 from div [rsi+0x40] @0x14055af02-0f
     chain)... precise: r9d=remainder of ([rsi+0x44]+edi)/[rsi+0x40] doubled
     @0x14055aee2-ef; r10d=[ [rsi+0x38] + r9*8 ] @0x14055aef6; byte =
     BYTE[ [rsi+0x18] + r10*2 ] @0x14055afb6. So ringB sub-entry intensity is a
     byte from a per-rsi byte array indexed by a dword from a per-rsi dword
     array -- bounded [0,255] by construction.
   - Builder RTTI (supersedes "owner unresolved"): 0x1403ed870 =
     c_scene_vehicle_component_indicator::virtual_536 (vtable 0x140b50450
     slot67/+0x218, COL 0x140bc2d60, TD 0x140ce48c8); 0x1403fafc0 =
     c_scene_vehicle_component_water::virtual_536 (vtable 0x140b148b0
     slot67, COL 0x140be70b0, TD 0x140ce2048). Both zero direct callers;
     [vtbl+0x218] census = 4 sites (@0x1405b2131 inventory/UI dispatch,
     @0x1407fa1e0 + x2 @0x14080255e/63a state-enter dispatch) -- none proven
     to reach the builders (receivers are [r14+0x1550]/[rbx+0x8] state
     objects, not indicator/water components). [this+0x58] mode sub-object
     class still open. Slot37 (audio_play_once) walk: 0 computed-offset
     [reg+reg*8+0x128] call forms whole-text; 57 jmp [rax+0x128] tail sites
     exist (mostly save/load serializer tails) -- none isolated as the
     element update walk. */

/* session37 additions:
   - OWNER-RING SLOT37 WALK FOUND (closes session33-36 hunt, partially):
     0x1408cacf0 ui_element_owner_ring_slot37_broadcast iterates owner ring
     {arr+0x08,mod+0x10,base+0x14,count+0x18} (div @0x1408cad2e) and calls
     [vtbl+0x128] per element @0x1408cad42 with forwarded rdx/r8/r9 saved at
     entry (r15/r14/rbp). Same ring the factories push into (0x1408ca6e0
     @0x1408ca7a5-c9) -- so slot37 restarts via this broadcast, not a computed
     offset. Whole-text censuses this session: call/jmp [reg+0x128] = 849
     (792 call + 57 jmp), 0 in TRUE UI ranges 0x1402d-0x14031/0x1403e-0x14041,
     22 call sites in factory TU 0x1408b-0x1408e; call/jmp [reg+reg*8] indexed
     forms = 1 total whole-text, 0 in UI/factory ranges; mov reg,[reg+0x128]
     loads = 431 (3 in TRUE UI ranges, all stack slots, none followed by a
     call) -- the broadcast shape above is the only ring-walk form found.
     Two other sampled factory-TU slot128 sites (@0x1408b1900, @0x1408c05f0)
     are attach-time init vcalls (r8b=1, rdx=0, rcx=rbx just pushed into a
     +0x30 ring and stored [rdi+0x98]) -- NOT the broadcast; do not confuse.
   - BUILDER CONTROL FLOW CORRECTED: in both slot67 builders the factory
     call 0x1408ca6e0 executes BEFORE the mode compare (@0x1403ee85f then
     cmp [rax+0xe78],0xb @0x1403ee87f; @0x1403fbe24 then cmp [.+0xecc],0x1d
     @0x1403fbe40). Prior "gated by" framing was backwards. deref of
     [this+0x58] has NO null check in either builder -- installer of the
     +0x58 pointee still unresolved (see below).
   - [this+0x58] MODE SUB-OBJECT: indicator ctor 0x1403e79c0 and water ctor
     0x1403f0a30 both call extended_base ctor chain 0x14033d820 ->
     0x14033d8a0 (c_scene_vehicle_component_dynamic_base, vtable 0x140b70138)
     which ZEROES [this+0x58] @0x14033d8f3. Neither derived ctor stores to
     [reg+0x58] (only [rsp+0x58] stack locals; whole-TU census of
     mov [reg+0x58],reg in 0x1403e-0x140400000 = 48, all stack/zero/other-obj
     shaped in windows checked). So mode fields +0xe78 (indicator) /
     +0xecc (water) live on a pointee installed post-ctor (deserialize/load
     path, candidate store @0x1403403f0 mov [rcx+0x58],rdx unchecked) --
     class still unresolved; ctors have 2 direct callers (indicator:
     @0x140460ade/0x1404bbe13).
   - Embedded slot-object vtables in indicator ctor (COL-walked): +0x158/
     +0x178 = 0x140b51918 c_vehicle_logic_slot_input_f32@@, +0x198 =
     0x140b7f8e8 c_vehicle_logic_slot_input_bool@@, +0x1b8 = 0x140b894d8
     c_vehicle_electric_slot@@; water adds +0x140b72620
     c_vehicle_fluid_slot@@. Base chain: 0x14033d820 = c_scene_vehicle_
     component_extended_base (vtbl 0x140b17ca8), 0x14033d8a0 = dynamic_base.
   - BASE SLOT37 0x14032e3d0 (mm_ui_element::virtual_296) body pinned:
     handler-table builder (dozens of lea fn-pair stores to stack table
     @0x14032e409-6xx), calls 0x14017ca10/0x1409a1120/0x1401e6330 string
     builds + 0x1409b6ac0 frees, ret @0x14032ee41; next fn at 0x14032ee60.
     It is a generic UI handler installer, NOT an update tick -- reinforces
     that audio_play_once slot37 override runs only via the 0x1408cacf0
     broadcast (cadence = broadcast callers, still to census).
   - SPAWNER 302620 LOOP TAIL: 10 rand/particle exact (census @0x140302890..
     0x140302aa4); entry stride 0x68; floats pefile: [0x140bb3ef0]=0.06f,
     [0x140bb3e80]=0.03f, [0x140bb4b50]=20.0f. Fix #61/#62 unchanged. */

/* session44 additions:
   - OWNER-RING SLOT37 BROADCAST CLOSED (supersedes session37 "cadence unmeasured"):
     whole-text direct call/jmp census for 0x1408cacf0 = exactly 2 E8 calls,
     0 jmp (session44.py->session44_out.txt):
       (i) @0x1407be830 in vehicle_editor_properties_update (0x1407be7b0, ret
           @0x1407be9d8): rcx=&[rdi+0xa8] owner, rdx=arg2(rbx), r8=[rdi+0x98]+0x50,
           r9=[rdi+0x74a0]+0x17c8. rdi=rcx this; head calls 0x1407c2b10, gated
           0x140390ca0 when [this+0x108]==0x13, then 0x1401e4100([this+0x98]).
           Sole direct caller: veh-editor slot6 @0x1407d67fa (rcx=[rsi+0x2760],
           gated dword[this+0xe7c]==9 -- editor mode 9 only).
       (ii) @0x1407d702b in veh-editor virtual_48 (0x1407d6740, ret @0x1407da860):
           rcx=&[rsi+0x8f0] owner, rdx=r13 arg2, r8=&[rsi+0x448], r9=[rsi+0x70]
           +0x17c8. Virtual-only (sole abs-ptr @0x140b52528 = vehicle_editor
           vtable 0x140b524f8 slot6/+0x30, COL 0x140bc6cb8).
     Both sit in the vehicle-editor update path and fire unconditionally once
     per virtual_48 call (plus once per mode-9 sub-update) -- cadence is
     "whenever the vehicle editor is the active state", not global per-frame.
     Fix #64 throttle candidate therefore only matters inside the editor UI;
     in-game/menu cost is zero (no other callers).
   - SLOT37 LATCH SEMANTICS (0x1402ded20, full dump session45): the early-out
     is NOT "already playing": head cmp BYTE[this+0xa0],0 jne latch @0x1402ded47
     ; cmp BYTE[[this+0x98]+0x1e],0 je latch @0x1402ded5b; latch @0x1402dee79-84:
     BYTE[this+0xa0] = BYTE[[this+0x98]+0x1e] (mirror write every call).
     So +0xa0 is a level-mirror of the trigger byte at [[this+0x98]+0x1e]:
     while trigger==1, every broadcast after the first takes jne -> latch
     (cheap: 2 loads + mirror, NO OpenAL). OpenAL work (alGetSourcei poll,
     conditional alSourceStop, 0x140289bb0 play, holder release) runs only
     on the rising edge (trigger 0->1 with +0xa0==0), plus replays when the
     previous source is not AL_PLAYING. Fix #64's proposed latch-dirty-check
     is ALREADY the implementation -- withdraw the poll-skip part; remaining
     cost is the broadcast div/mod per element per virtual_48 call.
   - [this+0x58] MODE SUB-OBJECT INSTALLER: census (session44/45/46):
     setter-shaped store @0x1403403f0 (mov [rcx+0x58],rdx + [rcx+0x268]=
     [rdx+0x85c]) is virtual_8 of c_scene_vehicle_component_force_emitter
     (sole abs-ptr @0x140b7c950, vtable 0x140b7c948 slot1, COL 0x140bc5930),
     ZERO direct call/jmp callers -- generic scene-component setter, NOT
     proven on indicator/water vtables (their slot1s are their own fns).
     Indicator ctor 0x1403e79c0 + water ctor 0x1403f0a30 are called ONLY from
     the two type-switch factory fns @0x140460ade (switch A, jmp common tail
     @0x140461084) and @0x1404bbe13 (switch B, ret-per-case): common tail
     @0x140461084-122 writes [obj+0x18]=root128, [obj+0x28]=dword qword,
     [obj+0x80]=r15d, vcalls slots +0x8/+0x18/+0x10/+0x38/+0x3c0/+0x3f8 --
     NO [reg+0x58] store anywhere in switch+tail dumps. Whole-range
     non-stack mov [reg+0x58],reg in 0x1403e-0x14040 = 3 sites (fresh-obj
     zero @0x1403e0559 rcx=0, stack [rbp+0x58] float @0x1403e9e15, stack
     [rbp+0x58] rax @0x1403ee201) -- none installs the mode pointee.
     Mode-field stores whole-text: [reg+0xe78] mov/movss = 2 sites
     (@0x140215f10 r14+0xe78=esi in a string-init block, @0x14074130e
     movss [rbp+0xe78] stack frame) -- neither is the indicator [+0x58]
     pointee by any base evidence; [reg+0xecc] = 1 site (@0x14073f5d3
     [rbp+0xecc] stack vec init). So +0xe78/+0xecc are written only via
     computed bases / deserialization struct copys (or never in this build:
     if the +0x58 pointee is never installed, virtual_536's first
     cmp [rax+0xe78] @0x1403ed8b2 null-derefs -- fix #65 exposure stands,
     now with factory-switch evidence that construction alone never
     installs it). Reads: [reg+0xe78] x15 in 0x1403e range (all cmp/mov
     reads incl. builder ==3/==5-via-ecx/==6/==0xa/==0xb chain),
     [reg+0xecc] x34 in 0x1403f range. */

/* session49 additions:
   - [+0x58] INSTALLER RESOLVED (supersedes sessions 40-46 "unresolved" framing):
     indicator vt 0x140b50450 and water vt 0x140b148b0 SHARE slot1 (+0x8) =
     0x140327dd0 (5 bytes: mov [rcx+0x58],rdx; ret), the plain setter on
     dynamic_base/extended_base too. Switch-A factory 0x1404605a0 (entry
     after int3 pad @0x140460591-9f; type=dword[rcx+0x2ac], cmp 0x42, jt
     idx*4+0x461124) common tail @0x140461084 dispatches [rax+0x8] with
     rdx=rsi=factory arg1 @0x140460aaa-b0 -- so switch-A-built components get
     [+0x58]=arg1 (callers: @0x1404c001c rcx=rax from 0x140471180(r15,...),
     @0x1407f8dc2 rcx=[r13+0x18] -- arg1 identity varies, do not name class).
     Switch-B factory 0x1404bb890 (type=edx) NEVER dispatches slot1 (census
     0x1404bb890..0x1404bc420 call [reg+0x8]=0, no direct 0x140327dd0 calls;
     indicator case ctor @0x1404bbe13 then bare ret) -- switch-B-built
     components keep [+0x58]=0 (base ctor zero @0x14033d8f3). Force-emitter
     slot1 0x1403403f0 (+0x268 cache) is a different class's override.
   - UNCHECKED [+0x58] DEREFS (same null exposure, broader than virtual_536):
     indicator slot3 virtual_24 0x1403e7d80 (rbx=[rcx+0x58] @0x1403e7d8f, no
     test, 4x 0x140324a70(rcx=rbx)); indicator slot5 0x1403e9270
     (edx=[rcx+0x58] @0x1403e9271 then [rdx+0x2b8]/[rdx+0xe78], recon entry
     mid-insn @0x1403e926b-71 in dump -- head offset approximate, body logic
     sound); water slot5 0x1403fafa0 (rax=[rcx+0x58], [rax+0xecc] bt mask);
     shared slot65 0x140328040 ([rax] then [rcx+0x3b0]), slot66 0x14033a2d0
     (rcx=[rcx+0x58] -> 0x140323270), slot71 0x140328050 ([rax+0x88...] ring
     probe, zero test on mode dword not on ptr). Loaded-before-test is the
     pattern everywhere; a switch-B component hitting any of these faults.
   - EDITOR neighbours (step b): 0x1407be9e0 full body = 6x slot128
     ([vtbl+0x128]) fan-out to [[this+0xa0]+0x60] sub-objects +0xf0/f8/b8/
     100/110/108 with rdx=[this+0x98]+0x50; 0x1407c2b10 head = byte-flag
     OR-reductions from [rdx+0xd88..0xd8f] into [rcx+0x3b1/3b2...];
     0x1407c28d0 head = float lerp on [rcx+0x7380/7384/7388/738c] with
     consts [0x140bb413c]=0.5f/[0x140bb403c]; 0x1407c1b10 = large prologue
     (11 pushes, sub 0xe0) body not dumped. No audio/OpenAL in any head
     window -- editor-UI plumbing only, low priority stands. */

/* session50 additions (CORRECTS session49 [+0x58] switch-B claim):
   - Switch-B components DO get [+0x58] installed. Session49's census
     searched only INSIDE factory 0x1404bb890 (call [reg+0x8]=0 there).
     Both factory callers dispatch slot1 on the return value immediately,
     in REGISTER-indirect form invisible to displacement censuses:
       wrapper B1 0x1404bab50 (entry after pad @0x1404bab44-4f):
         r10=[[r14]+0x8] @0x1404bae3d; call r10 @0x1404bae47 (rcx=r14 new
         obj, rdx=rdi def); then +0x260 vcall @0x1404bae62, slot3 @0x1404bae6b,
         0x140327de0 @0x1404bae71, attach 0x1404bc540 @0x1404bae7f.
       wrapper B2 0x1404bb330 (entry after pad @0x1404bb32e-2f):
         r9=[[rsi]+0x8] @0x1404bb5f7; call r9 @0x1404bb601 (rcx=rsi, rdx=rdi);
         same +0x260/slot3/helper/attach tail @0x1404bb61c-639.
     Each wrapper fn contains exactly ONE load+call-reg slot1 site
     (session51 census). Ctor direct callers stay exactly 2/ctor
     (indicator 0x1403e79c0: @0x140460ade A, @0x1404bbe13 B; water
     0x1403f0a30: @0x140460b71 A, @0x1404bbeb1 B) -- both paths install.
     Switch-A remains: tail [rax+0x8] @0x1404610b0 with rdx=rsi=arg1
     (rcx saved @0x1404605b9; type=[rcx+0x2ac] @0x1404605be). Pointee
     identity differs by path (A: arg1 object w/ mode fields; B: rdi def
     entry from hash find) -- flag, do not merge classes.
   - CONSEQUENCE: fix #65/#67/#68 null-deref exposure is WITHDRAWN for
     indicator/water on both factory paths. Unchecked [+0x58] derefs
     (session49 census) remain a code smell but are unreachable-with-null
     via construction; only a future path that skips both wrappers
     would re-expose them. Do not add null guards blind. */

/* session53 additions (cheap objdump censuses, base 0x140000000):
   - dist_scale2_131 PROVEN (supersedes "candidate only" framing above):
     writer @0x1405ec1ce `mov BYTE [r13+0x1451],al` in fn 0x1405ebd20
     (r13=rcx this @0x1405ebd9f); chain rax=[r13+0xbb9f8] guarded
     dword[rax]==4, rcx=[rax+0x90], rcx=[rcx], al=BYTE[rcx+0x274]
     (fallback al=0 via xor eax,eax @0x1405ec1c5 when chain empty);
     gameobj positional embed +0x1320 proven in same fn:
     lea [r13+0x1320] @0x1405ebe72/stack @0x1405ec013, so +0x1451 =
     positional+0x131 (embed_relative 0x131). Companion +0x1450 write
     (positional+0x130, source gameobj+0x4930) is in mega 0x1407425a0
     @0x1407467b2-b9 immediately before positional update 0x14028b5c0
     @0x1407467c9 -- separate fn, do not merge the two writers.
     Sole direct caller of 0x1405ebd20 = mega 0x1407425a0 @0x1407462cb
     (rcx=[r15] gameobj). NOTE 0x1405ebd20 itself never calls
     0x14028b5c0/0x14028bdd0 (80 direct-call census, session57).
   - Case-28 gain trio (gameobj-relative): float scales +0xbacc0/
     +0xbacc4/+0xbb3c0 and holder ptrs +0xbacb0/+0xbacb8 each have
     EXACTLY ONE whole-text displacement reference -- the case-28
     handler reads @0x140793547/5a5/602/54f/5ad. NO store, NO lea/add
     imm form exists (session54/56 censuses). +0xbb3b8 holder differs:
     5 refs in fn 0x1405e80d0 @0x1405e8564-b4 (reads) + 1 zero-store
     @0x1405e85e0 `mov [rsi+0xbb3b8],r15` (r15=0 per session55 head
     movzx path -- this-session dump shows r15d zeroed via xor r13d
     @0x1405e81ac; do not claim the register value beyond that dump).
     Same computed-base caveat as sim+0x3010/gameobj+0x4930 applies to
     the other five fields; +0xbb3b8's setter beyond the zero-store
     is likewise unfound. Holder chain shape in case 28: field ->
     holder{chan*,ref} -> chan{holder*@+0x10 -> pool gain float},
     AL_GAIN=0x100a written unconditionally (IAT 0x140a977f8).
   - Stream channel +0x3c (init 5 @0x1401ab67f, write via holder
     chain rcx=[[rsi]] after 0x1408d8c30 holder alloc @0x1401ab66a-b2):
     read as BYTE at tile-load time @0x1401ab2a6 `movzx r8d,BYTE
     [rdi+0x3c]` (rdi=chan) and passed as arg3 flag to
     0x1401a9940 -> 0x1401a9550 decode-mode decoders 0x140183600
     (ext @0x140b87228 match) / 0x140193960. Value 5 is the
     stream-tile decode mode; voice path passes 0. NOT AL_LOOPING
     (looping set in 0x1401a9aa0 alSourcei 0x1007). No other
     chan+0x3c reader/writer found in 0x1401a-0x1401b census beyond
     the init write and this read (46 hits total, rest stack/other
     structs -- see session53_out.txt).
   - Attach helper 0x1404bc540 (both switchB wrappers call it last):
     pure loader plumbing -- def-ring (stride 0x3c @[r8+0xa8]) matrix
     transform probe into owner hash [r15+0x3a8] via 0x1408e15a0,
     register-or-destroy; fallback 0x1404ac270. No audio calls. */

/* session58 (2026-12-09): case-28 gain trio WRITERS RESOLVED + mood fix
   insertion points re-verified raw. Supersedes the session53 (15:38)
   "trio never written by displacement / fix #71" framing for TWO of
   three floats; the third is now also resolved (see below). All
   offsets are game-object relative unless stated (game = [r15] in
   mega 0x140790850, r13 in 0x1405ebd20 @0x1405ebd9f).

   - Dual-holder updater 0x14055a880 writes the FIRST TWO scales:
     game caller passes rcx = game+0xbaca0 (lea rcx,[r13+0xbaca0]
     @0x1405ec43c, call @0x1405ec486); callee rbx=rcx @0x14055a8d9.
     Channel A: gain clamp01(dist^2) -> [rbx+0x20] @0x14055b1de
     (= game+0xbacc0); holder [rbx+0x10] (= game+0xbacb0) plays
     sound 0x53 (0x140289870 @0x14055b235) / stops @0x14055b2af.
     Channel B: factor (([rbp+0x90]-5.0)/45.0) -> [rbx+0x24]
     @0x14055b3e2 (= game+0xbacc4); holder [rbx+0x18]
     (= game+0xbacb8) plays sound 0x55 LOOP @0x14055b431 / stops
     @0x14055b4aa; zero-store [rbx+0x24]=0 @0x14055b48a.
     Positional mgr ptr = [rbx+0x8] (= game+0xbaca8); listener
     doubles from [[rbx+0x28]+0xa8] (positional mgr via holder);
     scale/mute from r15=[rbp+0x90] (env-mgr holder object passed
     as stack arg: [r15+8]=scale float, byte[r15+0x180]=mute gate
     @0x14055b1ff/308/3fa/504). Menu caller uses a DIFFERENT
     receiver (rcx=[rsi+0xb9f40] @0x1405f6ae5) -- its writes do
     NOT touch the game trio; do not merge receivers.
   - Single-holder ring updater 0x140563f40 writes the THIRD scale:
     sole caller @0x1405ec5a8 (rcx=rbx=game+0xbb3a0, lea
     @0x1405ec4fc). Ring header at game+0xbb3a0 {arr+0xbb3a0,
     mod+0xbb3a8, base+0xbb3ac, count+0xbb3b0 (cmp @0x1405ec5b2),
     holder+0xbb3b8 (=ring+0x18), gain_float+0xbb3c0 (=ring+0x20)}.
     Walks 0x110-stride entries (div [rbx+8] @0x140563fa4..002
     pre-pass 0x1405618d0; dist-max 0x140562a40 @0x140564048),
     writes clamp01(max^2) -> [rbx+0x20] @0x140564070
     (= game+0xbb3c0, the case-28 third multiplier read @0x140793602);
     holder [rbx+0x18] plays sound 0x86 via 0x140289870
     @0x1405640d1 (mute/scale via rdi=[rsp+0x108]: byte+0x180 /
     float+8 @0x140564099-bb) / stop 0x140564146 + release
     0x1401a9b40 @0x140564156; gain write @0x14056419e.
     DISPLACEMENT CAVEAT (why session53 missed it): whole-text
     [reg+0xbb3c0] has exactly ONE ref (the case-28 read); the
     writer uses [rbx+0x20] with rbx=lea[game+0xbb3a0] -- same
     computed-base class as the register-indirect slot1 dispatch
     (session50). [reg+0xbacc0/+0xbacc4] likewise each have only
     the case-28 read whole-text; writers use [rbx+0x20/+0x24]
     with rbx=lea[game+0xbaca0]. Future "never written" claims
     must census lea-derived receiver writes, not only game-base
     displacements.
   - Fix #71 WITHDRAWN: all three scales have live per-frame
     writers (55a880 x2 via baca0, 563f40 x1 via bb3a0; both
     reached every 0x1405ebd20 frame, sole caller mega
     0x1407425a0 @0x1407462cb). Case-28 therefore multiplies
     env master by LIVE distance gains (not ctor zeros). Holder
     identities now: +0xbacb0=sound 0x53 holder, +0xbacb8=sound
     0x55 loop holder, +0xbb3b8=sound 0x86 holder. +0xbb3b8
     teardown reads/zero-store in 0x1405e80d0 unchanged.
   - Mood=0 guard insertion (fix #30, re-verified raw session58):
     in 0x1402895e0, fade setup ends @0x14028964c (byte[chan+0x54]=1),
     then [rbp+0x5c]=0 @0x140289650; resume block @0x140289657-6db
     (byte [rsp+0xf0] gate) then theme copy @0x1402896fa-720.
     Guard: cmp r15d,4; jae after @0x140289650 (before resume
     block), release via 0x1408d8cf0(rcx=lea[rbp+0x50]
     @0x140289768-shape), jump to epilogue @0x14028977f. Keeps
     [mgr+0x4c]=5 set @0x14028961a (correct sentinel); skips
     resume-sum div [rax+0x28] @0x140289695 (also #DE-safe when
     old chan dead) and the memcpy-from-1 @0x140289720.
   - Empty-playlist bail (fix #43, re-verified raw session58):
     playlist load call 0x14093c5c0 @0x1401ab70f, return ignored
     (next @0x1401ab715 frees temp, no eax test). Bail check
     insertion: test eax,eax @0x1401ab714 (nop slot) -- on false
     jump to tail @0x1401aba26-area epilogue ONLY after also
     guarding the unconditional div [rcx+0x28] @0x1401ab833
     (test [chan+0x28],0; je bail) since load-success with zero
     tiles leaves modulo 0 too. ab5e0 always returns al=0
     (xor al,al @0x1401aba26); caller 0x1401ac4f0 *out=0
     @0x1401ac584, ignores return @0x1401ac622, LINK via
     0x1408d8b90 handles null (session16) -- bail is null-safe.
     Also free the 0x58 chan + holder on bail (alloc @0x1401ab61e)
     to avoid leak (holder assigned early @0x1401ab66a). */

/* session59 (2026-12-09): [veh+0x274] / +0x131 source chain RESOLVED to
   c_scene current-character holder. Supersedes session58 "still open"
   step (a); no change to fix #70 (+0x131 half closed in session53).
   All offsets game/scene-relative unless stated (game r13 in
   0x1405ebd20 @0x1405ebd9f; scene embed game+0x120c0 per ctor
   0x140899721, so game+0xbb9f8 = scene+0xa9d38 by embed arithmetic
   ONLY if the r13 object == game-root+0x120c0 scene -- r13 is the
   game object passed to per-frame mega (rcx=[r15] @0x14074625b);
   scene-relative value recorded as arithmetic, not asserted as a
   live alias).

   - bb9f8 chain (ebd20 @0x1405ec0de-e1/c7, re-verified raw):
     rax=[game+0xbb9f8]; require rax!=0 && dword[rax]==4;
     rax=[rax+0x90]; rax=[rax]; byte = [rax+0x274];
     fallback eax=0 when any link null/non-4.
     Parallel reads in same block: int grid [rcx+0x108]/[rcx+0x10c]
     (rcx=[[bb9f8]+0x90] deref) scaled by 1000.0 ([0x140bb4938] f64,
     pefile-verified) + virtual [vt+0x130](rcx, &out3) doubles
     [rax+0/+8/+0x10] -> game+0xbba90/98/a0; dword [deref+0x28c]
     -> game+0xbbaa8 (fallback: absolute dword [0x28c] @0x1405ec199 --
     unguarded ds read, flagged not fixed).
   - bb9f8 class: c_scene (vtable 0x140b6a1f8, COL 0x140be5ae0,
     TD .?AUc_scene@@ @0x140cd7bc0, pefile). Scene ctor 0x1405e6940
     stores bb9f8=0 (r14=0 sentinel @0x1405e6978/@0x1405e759c);
     scene-init 0x1405e7b20 stores bb9f8=0 @0x1405e7b6c (rdi=0).
     Live stores (2, both WORD[state+0x338]-gated):
     @0x1405f284b [rbx+0xbb9f8]=rdi (fn entry 0x1405f2640,
     rbx=rcx @0x1405f2668) and @0x1405f2cd2 [r14+0xbb9f8]=rbx
     (same fn family, r14 base @0x1405f2cd2 ctx; receivers NOT
     merged -- different registers, do not assume same object).
     Byte[rdi/rbx+0x4d8]=1 accompanies both stores.
   - Accessors at c_scene tail (after pad @0x1405f2e1b):
     0x1405f2e20 get_current_character_deref90 (bb9f8->+0x90->deref
     with dword==4 gate, else 0) and 0x1405f2e50 raw [rcx+0xbb9f8].
     Both have ZERO abs-ptrs in image (pefile scan); reach is
     virtual/computed. 0x1405f2e60 (add rcx,0xbd8; jmp 0x14058f920)
     is c_scene vtable slot0 (sole abs ptr @0x140b6a1f8).
   - +0x130 dispatch: rcx = deref obj (bb9f8->+0x90->deref);
     rax=[rcx]; call [rax+0x130](rcx, &out3) @0x1405ec124.
     Deref object's class/vtable NOT identified (runtime obj;
     grid-int shape +0x108/+0x10c matches the +0x130 caller shape
     at 0x1407652f1 but class remains open -- do not name).
   - byte+0x274 (on deref obj): readers = ebd20 only (movzx
     @0x1405ec1c7); writers (whole-text BYTE [reg+0x274], 4):
     init-zero @0x1404d32f9 (rsi+0x274=r15b, ctor block
     +0x260=1/+0x288=edi), clear @0x14053de48 (rbx+0x274=r13b,
     beside [rbx+0x28c]=r13d/@0x14053de5f), set-1 @0x140769d60
     (rbx+0x274=1 in 0x140769c90 when [rdi+0xf70] live-chain &&
     [rdi+0x1610]!=0; fn gates [rbx+0x288]==0 @0x140769cdb &&
     byte[rbx+0x2448]!=0 @0x140769ce8), clear-0 @0x14076a00d...
     @0x140769ffd (r8+0x274=0 when [r8+0x288]==0 &&
     byte[r8+0x2448]!=0). Semantics = character skin/avatar
     active flag (writer fn 0x140769c90); exact gameplay meaning
     (which skin state) NOT claimed beyond live set/clear.
   - Grid const: [0x140bb4938]=1000.0 (f64) scales both grid
     ints in ebd20 AND in 0x1402a732d/354 (same pair shape);
     0x1407652d0/e2 uses xmm11 load (value at that site not
     re-verified this session -- do not assume 1000.0 there). */

/* session60 (2026-12-09): deref-object class + fix #74 sharpened +
   emitter distance helpers. VA base 0x140000000.

   - Deref object at [[c_scene+0xbb9f8]+0x90] = c_scene_object_character
     (pefile COL 0x140be4ef8, TD .?AUc_scene_object_character@@;
     vtable 0x140b77470, 60+ slots). Chain re-verified raw ebd20:
     rax=[game+0xbb9f8] @0x1405ec0c1, dword==4 gate, rcx=[rax+0x90]
     @0x1405ec0e7, rcx=[rcx] @0x1405ec0f7 (deref), grid ints
     [rcx+0x108]/[rcx+0x10c] @0x1405ec103/114, call [vt+0x130]
     @0x1405ec124 (rax=[rcx] @0x1405ec11a, rdx=&[rbp+0xf0]).
     Slot38 (+0x130) = 0x1402a7130: copies doubles [obj+0x68/70/78]
     (movups [rcx+0x68] + movsd [rcx+0x78]) to out [rbp+0xf0]; caller
     then adds grid*1000.0 (f64 [0x140bb4938]=1000.0) to each ->
     game+0xbba90/98/a0 listener doubles @0x1405ec14a-5c. So +0x108/
     +0x10c are grid/cell indices (1000-unit cells), NOT serializer
     fields. 0x1407652c3/d5 site is the SAME shape (r14=deref,
     xmm11=f64 1000.0 @0x14076513e) -- NOT a serializer: rdi there is
     a ring object with [rdi+0x718] entries; call 0x140493960
     @0x14076534e consumes the position. 0x1402a7321 site reads
     [rdi+0x108/10c] inside a cfg writer (byte[rbx+0x498]==1 gate
     @0x1402a7306) -- serializer-shaped but receiver is rdi (caller
     object), NOT proven same class; do not merge.
     Ctor 0x1404d31b0 (entry after pad @0x1404d31a1-ac): writes
     [rsi]=0x140b77470 @0x1404d3278-7f, byte[+0x274]=0, dword[+0x28c]=0,
     [+0x260]=1, qword[+0x26c]=3, embedded blend_vt 0x140b9fbd8 at
     +0x290+0x178 (=obj+0x408) @0x1404d3448-4f, qword[+0x194]=15.0f
     bits @0x1404d3464, dword[+0x1a0]=1.7f, byte[+0x1a4]=2.
     c_scene vtable 0x140b6a1f8 is 1-slot (slot0 0x1405f2e60 only;
     qwords after are string bytes) -- scene itself has no +0x130.
     +0x90 holder-pointer store sites: no displacement store found
     in character-create ranges this session (computed-base suspected,
     same caveat class); bb9f8 pointee creation not isolated.

   - Fix #74 SHARPENED (supersedes session59 "absolute dword [0x28c]"):
     ebd20 @0x1405ec199 bytes 8b 04 25 8c 02 00 00 = mov eax,[0x28c]
     absolute. It is the FALLBACK for dword[game+0xbbaa8] when the
     bb9f8 chain is null/non-4 (je/jne @0x1405ec16f/174/180/188 ->
     0x1405ec199), taken on EVERY frame the chain is broken (scene
     ctor/init store bb9f8=0 @0x1405e759c/@0x1405e7b6c; chain live
     only after 0x1405f284b/0x1405f2cd2 stores). If reached, it
     faults (process addr 0x28c). Second walk @0x1405ecfe7 is
     PROTECTED (xor edi,edi @0x1405ec00c + ring walk consumes rdi as
     stack arg) -- no absolute read there. Reachability: HIGH in any
     session where current-character chain is absent during
     0x1405ebd20 frames (menu/loading/editor?). Still verify-first
     (dynamic).

   - Emitter distance helpers (55a880 ring walks + 563f40):
     0x14055ca60 = spatial-hash best-gain search (floorf grid
     0x1409d9728, query 0x1408e2570, per-hit 0x140557cb0);
     returns float max-keep falloff. 0x14055f980 = same search
     tracking MIN dist2, returns sqrt(min) to [r13+0] + al flag.
     0x140562a40 = per-entry angular score (byte[rcx+0x61] gate,
     NOT byte+0x88; atan2 via 0x1409d7f8c, pi [0x140bb4830],
     byte-table [rcx+0xe0] interp, pow 0x1409bdfc0). 0x14055f330 =
     ring@+0xe0 prune (dword+0x48==0 erase + [0x50]/[0x54] dedup via
     0x1408ba040). 0x1405618d0 head = sound-id setup (0x21/0x22/
     0x23/0x24/0x25 by bytes +0x48/+0x61 + holder-chain gates).
     Consts pefile: f64 0.002 [0x140bb4290], 0.5 [0x140bb4580],
     500.0 [0x140bb48f8], 1.0 [0x140bb4640], 1000.0 [0x140bb4938],
     10.0 [0x140bb47b0]; f32 255.0 [0x140bb4c74], 16.0 [0x140bb4b30],
     60.0 [0x140bb4be8], pi [0x140bb4830], 2.0 [0x140bb4698],
     0.5 [0x140bb413c], 10.0 [0x140bb4ad4], 0.7 [0x140bb41fc],
     0.3 [0x140bb4074], 100.0 [0x140bb4c18], 0.25 [0x140bb403c],
     5.0 [0x140bb4960], 50.0 [0x140bb4bc8], -10.0 [0x140bb541c],
     500.0 [0x140bb4cb8]. */


/* session61 (2026-12-09): bb9f8 install timing vs ebd20 first frame +
   0x1405618d0 full body. VA base 0x140000000.

   - bb9f8 INSTALL (answers session60 step (a); decides fix #75 gate):
     c_scene+0xbb9f8 current-character ptr: ctor zero @0x1405e759c,
     scene-init zero @0x1405e7b6c (live defaults). TWO installers,
     both dispatcher-driven (mega 0x14085f6a0), both CONDITIONAL:
     (i) 0x1405f2640 (sole call @0x140860256 type6/join, rcx=
     [r13+0x120c0] scene, r9=r15, r8=r14, rdx=rbx): ring scan
     word[entry+0x80]==r14w @0x1405f269b -> binary search over
     [scene+0x6390] ring (div [rcx+0x6388] @0x1405f2705) ->
     dword[entry+0x98]==r11d @0x1405f270d; miss/family-empty ->
     hash fallback 0x140547320(rcx=&[rbx+0x6378], edx=r11d)
     @0x1405f274a; found-null -> ret 0 @0x1405f2935 (bb9f8 UNTOUCHED).
     Install guard: cmp word[rsi+0x338],r14w @0x1405f2841; jne skip
     @0x1405f2849 -- store [rbx+0xbb9f8]=rdi @0x1405f284b ONLY on
     match; also [[rsi+0x1f0]+0x98]=rdi @0x1405f2859,
     byte[rdi+0x4d8]=1 @0x1405f2860. Caller then tests word[
     r15+0x338]==word[r12+0x10] @0x140860263 before set-state-3
     @0x140860273 (same session27 type6 join) -- install and state
     switch co-fire, but a null/family-mismatch return leaves
     bb9f8 at its prior (possibly 0) value.
     (ii) 0x1405f2950 (sole call @0x140853071, rcx=[r15+0x120c0],
     r9w=word[r13+0x80]): ring scan word[entry+0x80]==r15w
     @0x1405f29b5 (rdi=0 on empty/exhausted @0x1405f29c4), then
     filter [rcx+0x6388] ring by [rbx+0x8]==1 + [rbx+0x128] vs
     [rbx+0x430] @0x1405f2a53-7d (DAT_140cef64e gate); miss ->
     alloc 0x1405464e0(rcx+0x6378) @0x1405f2aad + 0x140266a40
     @0x1405f2abc. Install guard identical:
     cmp word[rsi+0x338],r15w @0x1405f2cc8; jne skip; store
     [r14+0xbb9f8]=rbx @0x1405f2cd2, [[rsi+0x1f0]+0x98]=rbx,
     byte[rbx+0x4d8]=1 @0x1405f2ce7. Caller stores ret to player
     [r13+0x98] @0x140853076 regardless.
     Consequence: nothing installs bb9f8 before the first
     0x1405ebd20 frame in a fresh scene -- installers run only on
     dispatcher type6 (join) and the @0x140853071 player path,
     i.e. AFTER scene load begins ticking. ebd20's absolute
     fallback @0x1405ec199 therefore fires on every pre-install
     frame. NO gate before the ebd20 call in mega 0x1407425a0
     (sole caller @0x1407462cb inside fn 0x1407425a0, entry
     @0x1407425a0; callers @0x14086adff/b044/d3fe tick paths):
     the call is unconditional within its block (preceded only by
     stack-arg setup @0x14074629b-c8; cl-byte @0x140746283 is an
     ARG, not a skip). Second walk @0x1405ecfe7 lowercase: xor
     edi,edi fallback @0x1405ed00c -- protected, as session60 said.
     Fix #75: static reachability now PROVEN (pre-install frames
     exist by construction); remaining doubt is only whether the
     game actually runs ebd20 before any install in live sessions
     (load order: scene ctor -> tickmain/mega could precede the
     first type6 dispatch). Dynamic confirmation still advised
     before applying, but the static "always installed first"
     escape hatch is closed. Keep #75 as one-instruction fix.

   - 0x1405618d0 FULL BODY (answers session60 step (b); ret
     @0x140562a3d, next fn 0x1405618d0's tail 0x140562a40):
     entry r12d=0 (zero reg), rdi=rcx entry, head sound-id select
     0x21/0x22/0x23 @0x140561926-961 (session60), then THREE
     near-identical particle-spawn blocks (gated tail
     @0x140561a10+): each does get-or-create via 0x1408cdf80(
     rcx=&[rsi+0x1178]) @0x140561c24/d78/ec4 -> rbx, alloc 0x90
     (0x14095ca68) @0x140561c31/d85/ed1, zero-fill obj with r12
     (ALL qwords 0, dword[+0x48]=0, dword[+0x50]=1.0f 0x3f800000,
     byte[+0x54]=0, dword[+0x58]=0), attach 0x1408ce210(rcx=rbx,
     rdx=obj) @0x140561c94/de8/f34, backptr write:
     [[rbx]+0]=&[rsi+0x8f0] @0x140561ca6 / &[rsi+0x9c0]
     @0x140561dfa / &[rsi+0xa28] @0x140561f46, then spawner
     0x1403050c0 @0x140561d01/e55/fa1 (rcx=deref [[rbx]] chain
     null-guarded @0x140561cb1/cb9,e05/e0d,f51/f59; rdx=&[rdi+8];
     r8=&[rbp-0x68]; r9=&[rbp-0x5c]; stack float pairs
     {[rsp+0x50/48]=xmm7=[rdi+0x20]*xmm10,
     [rsp+0x40..20]=&{1.0f-structs}}). Third block tail:
     0x140308780(rcx=rsi, rdx=&[rdi+8], xmm3=xmm6, xmm2=50.0
     [0x140bb4bc8], stack dword[rsp+0x20]=1) @0x140561fc0-fb5
     then jmp 0x140562083. Post-spawn tail @0x140561fca+:
     cmp byte[rdi+0x61],0 @0x140561fca; if set: smoothing
     xmm0=[rdi+0x68]*0.001[0x140bb3d78]+[rdi+0x6c]->[rdi+0x6c],
     [rdi+0x64]=[rdi+0x68], xmm0=0.05[0x140bb41d0]/[rdi+0x44]
     @0x140561ff3-fb; then clamp [rdi+0x70] to [xmm8=0,xmm6=1]
     @0x140562083-91. Channel A: gain=[rdi+0x70]; if >0 and
     [rdi+0x100] holder empty -> positional create 0x14028b2e0(
     rcx=r15=[rbp+0xa0], rdx=&[rsp+0x70], r8=&[r13+0xc98],
     r9=&[rdi+8], stack {float [rsp+0x20]=[rdi+0x20]*5.0
     [0x140bb4960], [rsp+0x28]=[0x140bb4d44], [rsp+0x30/38]=1.0,
     [rsp+0x40]=[0x140bb4250], bytes +0x48/50=1}) @0x140562118,
     assign holder [rdi+0x100] via 0x1408ec420 @0x140562130 +
     [rdi+0x108]=[rbx+8] @0x140562139, release temp @0x140562144;
     elif live holder: [chan+0x38]=gain @0x140562168 +
     pos doubles [rdi+8/10/18]->[chan+0x18/20/28] @0x140562181-91;
     else (gain<=0, live): slot0 vcall stop @0x1405621b4 +
     release 0x1408ec420 @0x1405621bb. Distance gate:
     listener [ [r13+0x8]+0x538 ] @0x1405621c8 vs entry pos
     [rdi+8/10/18] -> dist2 @0x140562214-24; range=[rdi+0x20]
     +50.0 [0x140bb4bc8] @0x140562230, squared vs dist2
     @0x140562242-49. Channel B holder [rdi+0xf0]: if dist<
     range and empty -> b2e0(r8=&[r13+0xc80], stack gain
     [rdi+0x20], const [0x140bb40d4], range) @0x1405622a4,
     assign @0x1405622bc; if dist>=range and live -> stop
     vcall @0x1405622f4 + release @0x1405622fb. Tail C holder
     [rdi+0x98]: gain smoothed [rdi+0x6c] @0x140562304-17;
     empty -> alloc 0x20 holder-cell @0x140562335 (1.0f @+0x18);
     else dec refcount / free-0x20+0x10 inline path
     @0x14056247d-a3, store [rdi+0x98]=r12; then [chan+0x18]=
     [rdi+0x6c]^2 @0x1405624b9-c5. Byte[rdi+0x61] branches
     @0x14056252d/ @0x1405626b2 (je) add two more 0x1403050c0
     spawns (@0x1405625ee / @0x140562752) with pos offsets
     -[0x140bb47b0]f64 @0x14056257a; byte!=0 tail computes
     xmm5=[rdi+0x20]*1.5[0x140bb44b0] @0x14056260a and second
     spawner via rcx=[rdi+0x88] @0x14056266f. Byte[rdi+0x48]==0
     TRUE tail @0x1405627f5: [rdi+0x6c]=0.2f (0x3e4ccccd)
     @0x1405627f5, spawner 0x1403050c0 x2 (@0x140562900 holder
     [rdi+0x80]; @0x140562a04 holder [rdi+0xa0] gated
     dword[rdi+0xa8]!=0 @0x140562905, pos=[rdi+8/10/18]+
     [rdi+0xac/b0/b4] @0x140562961-9b, gain 15.0 [0x140bb4b24]
     @0x1405629b4).
     Perf note: per entry per call this fn does up to 5 spawner
     calls (0x1403050c0) + up to 2 b2e0 creates + holder churn;
     563f40 calls it once per ring entry per frame (pre-pass).
     No direct OpenAL (all via b2e0->poolA). Entry fields now
     complete: +0x08/10/18 pos doubles, +0x20 range/scale float,
     +0x44 divisor, +0x48 byte, +0x61 byte, +0x64/68/6c/70 floats,
     +0x78 latch byte, +0x80/+0x88/+0x98/+0xa0 holders,
     +0xa8 dword, +0xac/b0/b4 pos-offset floats, +0xf0/+0x100
     channels B/A. */

/* session62 (2026-12-09): voice gain carrier [rbp+0xc8] resolved +
   tickmain rdx identity. VA base 0x140000000.
   - Voice playback gain: rsi=[rbp+0xc8] @0x1408600a2;
     xmm1=[rsi+0x74]*[rsi+0x64] @0x1408600a9-ae -> aa1b0 @0x1408600b6.
     Carrier chain: mega head [rbp+0xc8]=[rbp+0x1c48] @0x14085f747-74e
     (stack arg); dispatchers pass [rsp+0x28]: heavy 86a4c0 r15=r8-arg
     @0x14086a515, light &event+0x18 @0x14086d326. Offsets +0x64/+0x74
     on the +0x8 carrier = settings+0x14/+0x24 (app+0x58 embed proven
     @0x140897508) = volume_master*volume_voice. ONLY volume_voice
     consumer in binary. PoolC float device+0x420 stays 1.0 by design
     (aa1b0 identity multiply) -- fix #46 voice half withdrawn (#78).
   - [rbp-0x80]=rdx (app root; lock base rcx=[rbp-0x80] @0x1408601ce)
     is a DIFFERENT object from [rbp+0xc8] (volumes carrier). Tickmain
     rdx = frame-tick r14 outer app via dispatch (slot+0x30 @0x1408e0b09,
     r8=&[rsi+0x8] inner+8); worker mirror rdx=[update_task+0x90]
     (install site unfound, computed-base caveat). Heavy r8 beyond
     tickmain entry (worker [task+0x98]) + light event+0x18 layout:
     open, net-lane F territory; recorded, not chased. */

/* session63 (2026-12-09): tickmain r8 carrier chain CLOSED both paths;
   session62 light-carrier claim CORRECTED. VA base 0x140000000.
   - Frame math (verified by arithmetic on dumps): tickmain entry R,
     homes [R+0x10]=rdx, [R+0x18]=r8, [R+0x20]=rbx written pre-publish;
     7 pushes (0x38) + mov rbp,rsp => [rbp+0x48]=R+0x10 (rdx-home; read
     @0x14084d054 mov rsi,[rbp+0x48] BEFORE lock-local reuse @0x14084d16b+),
     [rbp+0x50]=R+0x18 (r8-home; sole read @0x14084d0e4). Tickmain
     r12=r8 @0x14084cca9, r13=r9 @0x14084cca6, rsi=rdx @0x14084ccac.
   - Light: tickmain r8=r12 @0x14084ce97 -> 86cfa0 r13=r8 @0x14086cfbc ->
     [rsp+0x28]=r13 @0x14086d321 -> mega [rbp+0x1c48]=caller[rsp+0x28]
     (mega rbp=R-0x1c18 after 8 pushes + lea [rsp-0x1bd8]) -> [rbp+0xc8].
     The [rsp+0x20]=&[rbx+0x18] @0x14086d326 is mega arg5 -> [rbp+0x1c40]
     stored [rbp+0xf0] @0x14085f75e-761 (event+0x18 queue ptr, net lane),
     r9=&[game+0xce5d0] @0x14086d32b, r8=rbp @0x14086d332. Session62's
     "light carrier = &event+0x18" conflated arg5/arg6; corrected here.
   - Heavy: tickmain r8=[rbp+0x50] @0x14084d0e4 -> 86a4c0 r15=r8
     @0x14086a512, saved [rbp-0x48] @0x14086a515, reloaded @0x14086a7c4/
     @0x14086ad0d/@0x14086afc5, forwarded [rsp+0x28]=r15 @0x14086ad3d.
     Early r15 reads are carrier-relative ([r15+0x4fe0] @0x14086a55d,
     [r15+0x58] @0x14086adb9); late r15=[rbp-0x70]=game @0x14086b1f6
     (leas [r15+0xce5d0] @0x14086b279+) -- two lives, do not merge.
   - Dispatch side certain: frame tick lea r8,[rsi+8] @0x1408e0b02
     (also @0x1408e0ada/@0x1408e0a6a slot+0x28 arms) -> dispatch
     r14=r8 @0x14084d39e -> tickmain r8=r14 @0x14084d4a6, r9=&[r14+0x280]
     @0x14084d49f, rdx=r15 @0x14084d4a9. Carrier = inner-app+8;
     +0x50 = settings embed (app+0x58); +0x64/+0x74 = volume_master/
     volume_voice. Voice gain = master*voice on BOTH paths (fix #78 holds).
   - Worker mirror: update_task @game+0xce1a0 (vtable 0x140b581b8,
     slot1 tick @0x1408496c0 @0x14084975f reads [task+0x88/+0x90/+0x98];
     r9=&[[task+0x98]+0x280] @0x14084974a). Ctor zeroes +0x88/+0x90/+0x98
     @0x1408997b1-bf + queue-head [task+0xa0]+0x98=0 @0x1408997ed.
     Dtor/free @0x140849640 frees [task+0x88] + zeroes +0x88/+0x90/+0x94.
     NO live install of the three fields found by displacement in
     ctor/start-wrapper/thread-start ranges (computed-base caveat, same
     class as sim+0x3010). Trampoline 0x14017ce20: slot0 init
     @0x14017ce41, slot1 loop @0x14017ce9d, slot2 tail-jmp @0x14017cedf.
   - Voice event creator 0x14022bbe0 re-verified: alloc 0x50, type qword
     [ev+8]=2 @0x14022bc14, vtable 0x140b51ac0 @0x14022bc26, fields
     [ev+0x30]=r8d(rate) @0x14022bc62, [ev+0x34]=ebp(speaker) @0x14022bc66,
     [ev+0x38]=stack float @0x14022bc6a-70, dwords [ev+0x3c/40/44] from
     ptr @0x14022bc76-8b, [ev+0x48]=stack float @0x14022bc8f-98,
     byte[ev+0x4c] @0x14022bc9e-a6; ring push @0x14022bcaa-cb. */
/* session70 additions (2026-12-09 16:14 UTC):
   - positional +0xe4 (master_gain_e4) seeding: ctor 0x14028b0c0 never writes it.
     Game: scene-init 0x1405e7b20 [r13+0x1404]=1.0f @0x1405e7bd3 (+0x1408/+0x140c=1.0f
     blend head @0x1405e7bde/e9, +0x1418=device ptr @0x1405e7bf4); r13+0x1320=positional
     embed, so +0x1404=+0xe4, +0x1418=+0xf8 (af80 lock-owner ptr writer found).
     Menu: menu-init 0x1405f5c40 [r15+0xb9eec/f0/f4]=1.0f @0x1405f5cc8/d3/de
     (wrapper frame; root+0xbd2cc/d0/d4; positional wrapper+0xb9e08 -> +0xe4).
     Whole-text [reg+0x1404] stores = 3 (seed, case-28 @0x1407934ba, unrelated).
     Menu v16 stores r15d -> +0xe4 @0x14083db64 before bdd0; menu v40 stores 0 @0x14083e6ff.
   - device-init 0x1401abbd0 null sequence: alcOpenDevice @0x1401abc79 -> [r14] untested
     @0x1401abc7f; alcCreateContext @0x1401abca8 -> [r14+8] untested @0x1401abcae;
     alcMakeContextCurrent @0x1401abcbc unchecked; alcGetIntegerv(0x20003) @0x1401abcdf
     discarded. Fix #80.
   - abaf0 (0x1401abaf0) 18 sites closed: a610 loop2 x5 @0x14028a7d9..83d (slot @+0x570,
     params {1,2}=clamp([chan+0x68],0.015,0.5), {3}=8000.0 [0x140bb4d30], {4,5}=3600.0
     [0x140bb4d18]); 0x14028a9a0 x3 @0x14028aa69/86/b0 (@+0x550); EQ 0x14028ab50 x10
     @0x14028abeb..ace4 (@+0x564, consts incl param7=3000.0 [0x140bb4d0c] @0x14028ac85,
     param10=6000.0 [0x140bb4d28] @0x14028acd7, param2=200.0 [0x140bb4c60], param4=500.0 [0x140bb4cb8]).
   - poolD voice distance triple (aa310 @0x1401aae68-aa8): MAX_DISTANCE=chan+0x50 (15.0
     default), REFERENCE=MAX*0.2 (xmm7=[0x140bb3ff0]=0.2 loaded @0x1401aa72d),
     ROLLOFF=1.0 (xmm9=[0x140bb434c] @0x1401aa504); LINEAR model 0xd003.
   - raw-PCM library path: 0x14031edc0 sole caller of 0x14027e6e0; 0x1401a9890 callers
     closed at 2 (@0x1401aa156, @0x14027e82d). rom/audio = 881 ogg + 5 xml + attributes.txt,
     no .wav shipped.
   - NOTE: worker-D/TYPES-D.h (54 lines) is stale; live file is /root/stormworks-re/types/TYPES-D.h. */

/* session73 additions (2026-12-09 16:22 UTC):
   - menu v16 (0x14083a7b0) +0xe4 provenance CLOSED: r15d @stores 0x14083db2b/32/39/40/64
     is 0 on ALL paths. Sole r15 write in tail [0x14083c40e..0x14083db6b] = xor r15d,r15d
     @0x14083c40e (after holder free @0x14083c401-411); all other tail r15 refs are STORES
     r15->stack ([rsp+0x40]/[rsp+0x48]/[rsp+0x60]=r15 null-holder inits). Jumps into tail
     from <0x14083c416 = only je @0x14083c404->0x14083c416 (post-xor fallthrough).
     Gate @0x14083d5c3: cmp BYTE [0x140cfe3aa],0; je ->0x14083da6b feeds db2b with 0;
     nonzero path (string builds) converges to da6b still 0. => menu v16 zeroes sounds+env
     +positional gains every call, like v40; [rbp-0x60] reload @0x14083b8fd dead-end here.
   - raw-PCM caller chain: 0x14031edc0 sole direct caller = vehicle_definition_postinit
     0x14031e330 tail @0x14031ec68-74 (rcx=rdi def, rdx=r14 caller-rdx, r8=r13 caller-r9,
     r9=r15=&[rbp+0x7f] flag byte from caller [rsp+0x20]). edc0 body (dumped @edc0..ef41):
     rbx=rcx, r15=rdx, r14=r8, rsi=r9; gates r9!=0 @ede3 + [r9+0x10]>0 @edef; ring walk
     div [rsi+8] @ee07 stride 0x30; ".ogg" @0x140b87228 cmp @ee27; on match calls
     0x14027e6e0(rcx=r14,rdx=&[rsp+0x40],r8=elem+0x10,r9=&[rsp+0x30]) @eeb0 then registers
     result into [rbx+0x258] via 0x1408d1f50 @eebf + copies @eec7-efc. Post-loop tails
     @ef4a/e73/9c/bc/e5/0e.. call 0x14031a980(rdx=[rbx+0x178..0x220] vecs, r8=[rbx+0x148..],
     r9=r15, stack r14/rsi) gated on [rbx+0x150..0x1e8]!=0 -- audio per-def dispatch.
     Caveat: edc0 r9 FLAG-POINTER semantics: [rbp+0x7f] is the address of the CALLER's
     [rsp+0x20] byte (frame-relative), never dereferenced in edc0 head; do not claim the
     flag's meaning. The 5 postinit callers (XML paths x2 + editor/game x3) pass
     rcx=def, rdx=ctx, r8=[def+0x95f0], r9=[def+0x4680] -- edc0 r8/r15 therefore def+0x95f0/
     ctx-derived. Worker-D/TYPES-D.h stale stub untouched. */

/* session78 additions (2026-12-09 16:25 UTC):
   - edc0 (0x14031edc0) tail CLOSED: ret @0x14031f20f. [rbx+0x250] walk (outer ebp<
     count@+0x250; ring hdr arr@+0x240/mod@+0x248/base@+0x24c; entry stride 0x38;
     inner edi<[entry+0x30], next=([entry+0x2c]+edi)%[entry+0x28]; subarr=[entry+0x20]
     stride 0x30) has THREE 0x14031a980 sites gated sub+0x08 @0x14031f0c9 (r8=subarr),
     sub+0x20 @0x14031f123 (r8=subarr+0x18), sub+0x38 @0x14031f185 (r8=subarr+0x30);
     each reloads ring hdr after call (a980 clobbers). Plus 6 fixed arms = 9 sites,
     census-exact (sole callers of a980).
   - 0x14031a980 audio_register_library_entry: register/resolve only, ZERO OpenAL.
     Dual probe (own hash @a9bd-aa10 then 27e4b0 @e510) + mm_string copies both paths;
     found/miss differ only in len source (r14d vs [r15+0x8]).
   - library split: 0x14027e4b0 = by-filename get-or-create (miss -> 0x1401a9940 @e5ac,
     flag5; 524 sites incl bulk preload 0x14027e9d5..0x140288efe); 0x14027e6e0 =
     by-decoded-buffer (miss -> decoder 0x1400cb460 @e7f9 + raw fill 0x1401a9890 @e82d;
     1 site edc0 @eeb0). Same [mgr+0x2f70] hash. Load-time only; do not profile edc0/a980
     expecting frame cost. Fix #83. */

/* session81 additions (2026-12-09 16:30 UTC):
   - bulk preload fn 0x14027e980 (entry after int3 pad, ret @0x140288f2a):
     rdi=rcx holder (volumes-state+0x20), rbx=rdx device-arg; stack frame
     ~0x5ee0+0x1c18 (lea rbp,[rsp-0x5de0] + call 0x1409d6c10 probe + sub rsp,rax;
     rbp+0x00..0x5e18 locals, 1490 distinct offsets). 506 generated blocks,
     deltas 0x54(x458)/0x51(x34)/0x52(x9)/0x4f(x3)/0x50(x1), span 0xa529.
     Per block: 0x14017b4a0(&stack_mmstring at [rbp+0x5e00+n*8]-style slot,
     nameVA) builds mm_string from .rdata C-string; r9=rax(result),
     r8=rbx (CONSTANT after single add rbx,8 @0x14027e9c1 -- r8 is NOT
     per-entry incremented; do not model r8 as a walk cursor);
     0x14027e4b0(rcx=rdi, rdx=&stack_out[rbp+0x2e70+n*0x18], r8=rbx, r9);
     copy 0x140289030(rcx=[rdi+idx*0x18], rdx=out) where idx*0x18 runs
     0x00,0x18,0x30,...,0x2ec8 (dest stride 0x18 over holder+0x00..0x2ec8);
     dtor 0x140288f80(&out). Stack-out stride 0x18 ([rbp+0x2e70] first,
     [rbp+0x5dc8] last).
   - names: 506 lea-rdx refs, 505 unique strings (manual PE parse):
     audio/ui/sfx_gen_interact.ogg @0x140b52938 x2 (block idx0 dest+0x00
     and idx5 dest+0x90 -- duplicate registration, copy is idempotent
     on same name), audio/misc/sfx_hud_examine_2, audio/ui/...,
     audio/fx/servo_small_*, audio/fx2/stormworks_*, audio/fx4/*,
     audio/creature/{cat,deer,largedog,sheep,zombie,crocodile,tortoise}_*
     ending tortoise_alert_07 @0x140b5aee0. All .ogg; 881 oggs on disk
     (session78 census) vs 505 bulk names -- remainder are music tiles
     (61) + per-def library inserts (edc0/27e6e0) + 289pp play path.
     Load cost: each MISS in 27e4b0 full-file decodes via 0x1401a9940
     (flag5) synchronously on the init call stack; bulk runs ONCE per
     game-init AND once per menu-init (could double-decode if both
     inits run in one process -- holder identity differs: game
     [scene+0x17c8]+0x20 vs menu wrapper+0xb6ae8+0x20, do not merge).
   - 0x140289030 audio_library_entry_copy: dst{mm_string@+0, holder@+0x10}
     stride-0x18 array copy (alloc via [src+0xc] cap, memcpy len+1,
     [dst+8]=[src+8], 0x1408ecde0 holder assign). 506 sites, bulk-only.
     Distinct from 0x140288fc0 copy-ctor (sole caller 0x14028b2e0).
   - callers: game scene-init 0x1405e7b20 @0x1405e7b8a (sole caller
     @0x14084b5c6) and menu-init 0x1405f5c40 @0x1405f5c78 (sole caller
     @0x14083ac48); both BEFORE alDistanceModel/env-ctor in their init
     tails. No OpenAL in bulk fn itself (decode goes through 27e4b0).
     Fix #84 (load-time only, verify-first). */

/* session85 (2026-12-09 16:38): MENU-vs-GAME HOLDER IDENTITY ANSWERED --
   two DISTINCT embedded holders, two DISTINCT [mgr+0x2f70] hashes;
   the ONLY shared state is the TLS-singleton music global block.
   Holder-init 0x1402897b0 (entry @0x1402897b0, ret @0x14028986f):
   rdi=rcx holder; TLS guard [0x140d06928] (cmp/jle @0x1402897d6,
   one-time 0x140289090 @0x1402897f3 + atexit @0x1402897f8); then
   UNCONDITIONALLY per call: [holder+0x18]=0x140d066c0 @0x140289811-18
   (music global base -- SHARED) and map ctor 0x14095c9f8(holder+0x20,
   keysize 0x18, buckets 0x1fa=506, hash 0x140288f40, elem-dtor
   0x140288f80) @0x14028981c-846, zero [map+0x2f70/+2f78/+2f80]
   @0x14028984e-62. So each embedded holder gets its OWN hash map
   whose header lands at holder+0x20+0x2f70. Whole-text direct-call
   census for 0x1402897b0 = exactly 2 sites: scene ctor 0x1405e6940
   @0x1405e6ddc (rcx=[rsi+0x17c8], rsi=scene rcx, right after the 3x
   0x14028dca0 env sub-arrays @0x1405e6db1/dc2/cf) and menu wrapper
   ctor 0x140899440 @0x1408995d9 (rcx=[rdi+0xb6ae8], rdi=menu wrapper,
   beside env 0x14028dca0 x3 @0x1408995f9/606/613). Bulk preload
   0x14027e980 census also exactly 2 (game @0x1405e7b8a rcx=[rsi+0x20]
   rsi=[r13+0x17c8]; menu @0x1405f5c78 rcx=[r14+0x20] r14=[rcx+0xb6ae8]):
   i.e. each init passes ITS OWN holder+0x20 as rcx. 27e4b0's hash lives
   at [rcx+0x2f70] (probe: count [rcx+0x2f80] @0x14027e4e3, mod
   [rcx+0x2f78], base [rcx+0x2f7c], buckets [rcx+0x2f70]) -- holder-
   relative, NOT global. CONCLUSION for fix #84: if menu-init and
   game-init both run in one process, each does a FULL 506-miss
   decode into ITS OWN hash (no cross-init hit possible). Remaining
   unknown is only whether menu->game transition re-runs game-init
   (dynamic/lifecycle, out of lane) -- the static answer is: the
   hashes are distinct objects, full stop. Case-28 master call
   re-verified raw: rcx=[r15]+0x17c8 @0x140793499-9c -> 0x140289de0
   (game volumes-state = the scene holder above); positional embed
   [r15]+0x1320 @0x1407934c0-c3. Do NOT merge menu/game holders. */

/* session86 (2026-12-09 16:42): ASSET CENSUS + PROVISIONAL-BODY CLOSES.
   Asset refs (strings scan over exe): 542 audio/... path-like strings,
   0 referenced-but-missing .ogg/.wav on disk; 344 on-disk oggs not
   string-referenced (footsteps def-resource loads via J-lane defs,
   equipment/propulsion by computed names -- do NOT claim dead).
   Music XMLs: all 61 tiles present, sizes present (see PROGRESS).
   0x140327de0 virtual_24_helper full body decoded session86 (see
   SYMBOLS-D refined line; int-array resize/merge, callers=4).
   0x140327f60 slot2 = mode-set + resize setter (supersedes
   "likely unregister" gloss; [this+0x60..6c]=mode, [this+0x70] array).
   0x1403050c0 spawner head+cont decoded ([rcx+0x60/68/70] pos copy,
   byte+0x61 gate, 0x60-stride ring, counter [rcx+0x58]++); full ret
   not isolated -- provisional, do not merge with 302050/302620. */

/* session87 (2026-12-09 16:50): BUFFER-LOAD FAILURE PATHS (a9550 leak + decode gates).
   audio_buffer_obj (0x14): +0 u32 buffer_id (alGenBuffers out @0x1401a9588 FIRST),
   +4 u32 frames, +8 u32 freq, +0xc u32 size_bytes, +0x10 u8 valid.
   a9550 (.ogg via 183600 then 0x1400cb460 fallback; .wav via 193960):
     - SUCCESS: [obj+0xc]=size, [obj+4]=frames (shr1 mono / shr2 stereo ONLY --
       channels==1 ->0x1101, ==2 ->0x1103, else [obj+4] NEVER WRITTEN (stale/zero
       from wrapper alloc) and format stays MONO16 0x1101), [obj+8]=freq,
       alBufferData, valid=1; alGetError!=0 -> alDeleteBuffers+valid=0 (clean).
     - NO-SUFFIX EXIT @0x1401a9856: frees ONLY the name mm_string; the pre-gen'd
       buffer id is NEVER deleted and valid stays 0 -- LEAK per failed load
       (fix #6 left half-open in session1; now proven with addresses).
       Same leak shape on OGG-decode-fail fallback success? No -- fallback
       @0x1401a96ff still reaches alBufferData+valid path (buffer consumed).
       OGG 183600 al==0 (mode>5/invalid) -> buffers built from empty path
       @0x14018382d return 0 -> a9550 fallback uses [rbp-0x29] frame out
       (zeroed) -> size 0 alBufferData (no-op), valid=1 (silent garbage buffer).
   WAV parser 193960 gates: RIFF/WAVE magic @0x140193a1f-69, fmt word==1 &&
     channels-1<=1 (ja @0x140193bc9) && sample_rate-22000<=27000 (0x6978 @0x140193bd8)
     && bits==16 @0x140193bdf -- channels>2 REJECTED here (contrast OGG above).
     data chunk: [r14+8]=r9d size @0x140193c7b, alloc+memcpy guarded cmp eax,ebx
     @0x140193cb7/c0 (size vs remaining file bytes, no underflow).
   a9890 raw fill: always MONO16, frames=size>>1, valid=1, error->delete (clean);
     callers exactly 2 (voice aa090 + library 27e6e0).
   183600 is io/cache (ticket lock + "rom/" path build + "rb" fread via 182d10),
   NOT a vorbis decoder -- vorbis decode lives behind 0x1400cb460/a9940 chain.
   flag byte (r8b) values: 5=stream-tiles (chan+0x3c), 0=raw/library; 183600
   switch jt [rdx+r15*4+0x1838c0] with ja>5 default-fail. */

/* session88 (2026-12-09 16:53): VORBIS DECODE CHAIN + POSITIONAL PLAY SIBLINGS.
   OGG decode (embedded stb_vorbis-style, NOT a library import):
     0x1400cb460 audio_ogg_decode_to_pcm16(data_bytes, offset, &channels_u32,
       &rate_u32, &pcm_out): stack stream-info 0x770B memset 0x1409a0e90 @0x1400cb4ac;
       0x1400c7940 stream-open @0x1400cb4e8 (fail -> -1 @0x1400cb687);
       0x1400c7730 channel-info @0x1400cb565: [rbx+0]=rate -> *r9out @0x1400cb57c-7e,
       [rbx+4]=channels -> *r8out @0x1400cb56a-74; initial cap = channels<<12<<1
       bytes (0x1400cb570-88, alloc 0x1409b6ab8); loop 0x1400cb3b0 blocks, grow x2
       via 0x1409ada48 @0x1400cb5e1 on overflow; *stack-pcm-out = decoded s16 buffer
       @0x1400cb60f; RET = total frames (ebp), NOT a status code (fail=-1/-2).
     0x1400cb3b0 audio_ogg_decode_block(stream, channels, out, capacity_frames):
       channels==1 (edx==1): 0x140ca400 next-block @0x1400cb3e5 -> 0x140cae80 mono
       float->s16 @0x1400cb411; else 0x140ca400 @0x1400cb418 -> 0x140cb140
       interleave @0x1400cb445. Capacity clamp both paths (cmovg / imul+idiv).
     0x1400ca400 decode-next: byte[rcx+0x5c]!=0 -> [rcx+0x9c]=2, ret 0 @0x1400ca417-29;
       else 0x1400c66a0 @0x140ca455 + 0x1400c68b0 @0x1400ca4a5 + 0x1400c7440 @0x1400ca4bd,
       channel ptr array rebuild @0x140ca4cc-f6 ([rbx+0x764]=frames_this_block).
     0x140cae80 audio_ogg_mono_to_s16 / 0x140cb140 interleave: gate
       (src==dst && src<=2 && dst<=6) -> per-channel 0x140ca540/0x140ca950 decode;
       else min(src,dst) downmix: float + 384.0f [0x140bb4c98 f32=384.0] -> s16
       clamp (add 0x8000 / cmp 0xffff / sar-and clamp idiom), zero-fill missing
       dst channels (rep stos @0x140cb37b / memset @0x140cb119). So >2ch decodes
       are downmixed to min(src,dst) <= ... -- cb460 reports RAW channels from
       [rbx+4] regardless, a9550 then labels >2 as MONO16 with frames unset
       (session87 #3 stands; the downmix does not fix the a9550 label).
   Callers of cb460 = exactly 2: a9550 @0x1401a966b (size=chan*frames*2) and
   27e6e0 @0x14027e7f9 (size=chan*frames*2 -> a9890 MONO16 raw fill; a9890
   ignores channel count entirely, frames=size>>1). 27e6e0 miss path:
   cell 0x1408d1f50 @0x14027e788 -> 0x14 wrapper -> holder 0x1408d93b0 @0x14027e7bc
   -> cb460 -> a9890 @0x14027e82d. 27e4b0 (file path) uses a9940->a9550->cb460.
   Positional play siblings (all -> ac300 poolA, NO alGetError in any of the three):
     - 289870 (id-indexed, 40 callers): entry=(id+2)*0x18 into holder array;
       NO live-holder gate; pitch=clamp(arg,[0,4.0f]) @0x140289964 -> AL_PITCH
       @0x140289976; DIRECT_FILTER 0 @0x140289989; AUX_SEND 0 @0x1402899a3.
     - 289a10 (holder-indexed, 3 callers @0x1402c8bc7/1e/64): gates [r8]/[[r8]]
       @0x140289a3e-4d (the only sibling WITH a live gate); pitch=1.0f constant
       @0x140289afb; same filter-zeroing @0x140289b1d/b38.
     - 289bb0 (name-indexed, 1 caller 2ded20): string copy @0x140289c0e-21 ->
       27e4b0(rcx=[mgr+0x20]) @0x140289c37; gain=clamp01 @0x140289c70,
       pitch=clamp [0,4.0f] @0x140289c5f; ac300 loop=0 @0x140289c88; filter-zeroing
       @0x140289d1d/d30/d4b. All three wrap pitch/filter writes in the
       [dev+0x580] ticket lock (enter/release @...906/947 style) and release
       BEFORE the AL writes in 289870 (acquire @0x140289906, release @0x140289947,
       then alSourcef) -- lock does not cover the AL calls.
   ac300 poolA play (6 callers): ticket-lock released BEFORE scan @0x1401ac387;
   scan1 first-free active @0x1401ac397, scan2 same-holder cmp @0x1401ac3b9,
   else slot0 steal @0x1401ac3c9; alSourceStop+err @0x1401ac3d9/df, assign
   0x1408ecde0 @0x1401ac3ec+err, AL_BUFFER @0x1401ac416+err, active=1 @0x1401ac422,
   8B cell link 0x1408d92c0 @0x1401ac44f, a9aa0 play-write @0x1401ac469
   (gain*[[slot+0x10 pool float]] @0x1401a9ac1, LOOPING @0x1401a9aea, Play
   @0x1401a9af8, tail-jmp alGetError @0x1401a9b08 -- 3 flushes, 3rd is tail-jmp),
   holder assign 0x1408d9250 @0x1401ac47a; tail relock no-op @0x1401ac48d-ae. */

/* session89 (2026-12-09 16:57): ac300 6TH CALLER + OGG CHANNEL CENSUS (fix #88 CONFIRMED).
   0x1401e3660 audio_object_play_sound_from_field: entry after int3 pad
   @0x1401e365b-5f, ret @0x1401e36cb. rcx=this(obj), rdx=holder-or-null
   (+0x188/+0xf0/+0xf8 fields of caller), r8=[caller-rsi] device.
   Gates rdx!=0 (@0x1401e3663 je) and r8!=0 (@0x1401e366d je epilogue);
   then ac300(rcx=r8=[rsi], rdx=&[rsp+0x48] zero holder slot,
   xmm2=[rcx+0x28] this-gain float @0x1401e3685, r9d=0 loop=0) @0x1401e368d;
   tail releases returned holder ([rbx+0x8]-- @0x1401e369d, free 8B+0x10B
   via 0x14095c65c @0x1401e36ab/b8). Census: 1 direct ac300 site (the
   6th), 11 direct callers of itself (3 in 0x1401e38/39 on [rbx+0x188],
   8 in 0x14024a/0x14024b/0x14024d/0x14024e on [rbx+0xf0/+0xf8] --
   twin trigger fns 0x1401e37xx / 0x14024a9xx shape: state-2 write,
   ring push div idiom, then r8=[rsi], rdx=[rbx+off], call 3660;
   both gate byte[this+off] (@0x1401e37ff byte+0x170 / @0x14024a94f
   byte+0xa0). 0 abs-ptrs (direct-only). No pitch/filter tail (unlike
   289870/289a10/289bb0) -- play-only, gain from this+0x28.
   OGG channel census (881 files under rom/, ffprobe; full table in
   worker-D/session89_ogg_channels.tsv): 95 mono (ALL audio/fx4) +
   786 stereo; 0 files >2ch; 0 probe fails; ALL under audio/ (top dir).
   By subdir: creature 351stereo, fx 56st, fx2 91st, fx3 56st, fx4
   95mono+26st, fx5 93st, fx6 14st, footsteps 20st, elevator 3st,
   misc 7st, music 61st, ui 8st.
   Exe string refs: 537 unique audio/*.ogg strings, ALL present on
   disk (74 mono fx4 + 463 stereo). Bulk preload 0x14027e980 (506 lea
   refs / 505 unique): 74 mono + 431 stereo -- bulk goes through
   27e4b0->a9940->a9550 (format-correct), NOT 27e6e0.
   27e6e0 (raw path, sole caller edc0 @0x14031eeb0, edc0 sole caller
   postinit @0x14031ec74): decodes via cb460 then a9890 MONO16 always.
   Since 786/881 shipped oggs are stereo, ANY stereo sound reaching
   edc0 plays wrong (mono relabel, double frames, half pitch). Whether
   edc0-path sounds include stereo is STILL unproven (vec source is
   def-embedded bytes [rbp]/[rbp+8] @0x14027e7f9, not filenames --
   cannot stat without def parsing). Fix #88 CONFIRMED as a real
   exposure class (stereo is the overwhelming shipped norm), fix
   trigger still verify-first per edc0-source census. */

/* session90 (2026-12-09 17:00): OPENAL FUNCTION-COMPLETENESS CENSUS (289 sites).
   Method (session90.py/session90b.py): session31 IAT method (32 slots
   0x140a97748..0x140a97840, call/jmp sites) = 289 sites; containing-fn =
   nearest entry below site among (all direct-call targets UNION all
   int3-followers UNION SYMBOLS-D entries). 47 containing entries:
   42 KNOWN (in SYMBOLS-D at session start; incl. 0x1408ecd40 shared tail),
   5 FLAGs resolved below. NOTE the method caveat: int3-followers include
   mid-instruction garbage decodes in data pads (e.g. @0x14031ed80-edc0) --
   containing() picks the nearest BELOW, so a garbage follower inside a fn
   range only mis-attributes if it is the greatest candidate below a site;
   verified below that none of the 5 FLAGs is such an artifact (all 5 have
   clean ret+int3 precedents and real callers/vtable slots).
   FLAG 0x140289590 audio_env_holder_set_gain (NEW audio fn): entry after
   ret+int3 @0x14028958f; [rcx+0x48]=gain; chain [rcx+0x50]->[.]...->
   [chan+0x18] (3 null gates); [chan+4]=gain; alSourcef(AL_GAIN 0x100a,
   [chan], gain*[[chan+0x10]]) + tail-jmp alGetError. Sole caller menu
   v16 @0x14083dbb4 (rcx=[r13+0xb9ee0], gain=clamp01(xmm8*xmm9)).
   Session31 nearest-symbol attributed its AL site to 0x140289280
   (nearest D symbol below) -- the "+0x310 tail" mis-attribution.
   FLAG 0x14028a9a0 audio_effect_slot0_apply_params (NEW audio fn):
   entry after int3 @0x14028a991-9f; ticket-lock on [[rcx+0x10]+0x580];
   clamp01(xmm1)->[+0], clamp01(xmm2)->[+4]; slot0=[rcx+0x10]+0x550:
   abaf0 p3=[+4], p4=0.2f [0x140bb3ff0], p5=[+0]*10.0+0.1f
   ([0x140bb4ad4] / [0x140bb3f50]); alAuxiliaryEffectSloti(slot_id
   from [dev+0x550], 1, [dev+0x554]) + alGetError; tail relock.
   Sole caller @0x14075a93b (fn 0x14075a490, rcx=[rsi]+0x1408).
   SYMBOLS-D line 19 already named it in prose (abaf0 caller list)
   but never as an entry.
   FLAG 0x1407425a0 (A/B network_outgoing_state_serializer_b; D adopts
   A/B, adds audio datum only): ONLY AL sites are listener block
   @0x140748461-82 (alListener3f 0x1004 + alListenerfv 0x100f on
   0x140175690-normalized triples, x/z negated via signmask
   [0x140bb6380]=0x80000000). Callers fixed_step/session_tick.
   FLAG 0x140790850 (A/G dispatch_game_to_logic_event; D adopts):
   ONLY 8 AL sites = case-28 tail 4 gain chains @0x140793529-6b7.
   FLAG 0x14083e420 (C/H menu virtual_40 slot5; D aligns): ONLY 2
   AL sites = inline gain @0x14083e73f-82 (twin of 289590, holder
   [r13+0xb9ee0]). Menu span census: v16 has ZERO direct AL.
   Result: every OpenAL IAT site is now in a named fn (47/47);
   0 unattributed audio functions remain by this method. */

/* session92 (2026-12-09 17:05): VOICE-PACKET + STREAMING-REFILL BUFFER LIFECYCLE
   (fresh angle per session90/91 step (e); objdump+pefile, no r2. Note:
   session91 left NO files/symbols -- its dumps were redone here as
   session92/92b and renumbered to avoid colliding with an empty
   session91 slot; do not cite a session91 artifact.)
   Voice producer (worker thread): dispatcher mega85f6a0 @0x1408600cb
   (sole caller of aa090, census=1) -> aa090 per packet: 8B ring cell +
   0x14 wrapper + holder (0x1408d93b0) + a9890 (alGenBuffers @0x1401a98bf
   IAT 0x140a97820 + alBufferData MONO16 @0x1401a98ed IAT 0x140a97790 +
   3x alGetError incl. a discarded no-gen guard @0x1401a98b1); ring@+0x00
   grows doubles (min 0x20, 0x1408e2260 @0x1401aa0fe) with NO
   eviction/drop -- unbounded while aa310 is stopped.
   Voice consumer (main thread, ac120 -> aa310): hash@+0x100 count gate
   [rcx+0x110] @0x1401aa360; cleanup for dword[entry+8]==1 releases BOTH
   rings via a9a10 (alDeleteBuffers IAT 0x140a977a0 @0x1401a9a52 when
   valid) then shift-removes; sort by [chan+0x54] desc (bubble, swap via
   0x1408eca40); per channel: alGetSourcei AL_BUFFER poll @0x1401aa7a5,
   unqueue loop while unqueued-id != current-buffer-id (alSourceUnqueue-
   Buffers IAT 0x140a977d8 @0x1401aa811 + a9a10 release per buffer, jam-
   prone while playing), then ONE queue per frame of ring head
   (alSourceQueueBuffers IAT 0x140a97818 @0x1401aaa52), processed-push
   via 0x1408d2320 ring@+0x18, alSourcei PLAYING @0x1401aaa1f.
   Stream refill (same aa310, poolC/D tiles): history check via
   cmp [rax+r13*8+0x10] vs byte-gap [rsp+0x34] @0x1401ab300-313; when
   gap < 0x1aeaa0 (1764000 B = 10.0s stereo44.1k / 20.0s mono44.1k)
   full-tile decode a9940 @0x1401ab2b5 INLINE (census=22 callers total:
   aa310 refill, ab5e0, 27e4b0, 0x1402c8370-cluster x17, 0x140839bd3)
   + queue + alGetError. a9940 single-caller-of-a9550 shape unchanged
   (session87). Fix #92 speculative queue-drain: a9890 reuses buffers
   from a free-list keyed by rate/size-class (drop the per-packet
   alGenBuffers+alBufferData), drop stale >N queued packets in aa090
   ring instead of growing -- verify-first (measure voice packet rate
   and aa090/aa310 thread split before proposing; no code proposal
   until the 32-cap propagation in aa310 is pinned). Buffer census:
   alGenBuffers=2 sites (a9550, a9890 -- the ONLY two generators in the
   binary), alBufferData=3, alDeleteBuffers=7, alGetError=128 total
   IAT sites (objdump grep '# 0x140a977b0'). */

/* session93 (2026-12-09 17:08): VOICE PACKET PROVENANCE CLOSED (objdump only).
   Dispatcher mega85f6a0 type-2 case @0x14085fd05 (jump-table index 1,
   pefile-verified): event r12=[rbp-0x48] via peek 0x1408af670 @0x14085f7db,
   type dword[event+8]=2. Per packet: holder [rbp-0x10] = 0x5000-byte buf
   via 0x14017b360 @0x14085fd15 (grow-or-reuse, frees old when size differs);
   size dword [rbp-0x40]=0 init @0x14085fd1a, then Steam voice fetch:
   rcx=[0x140cc56c8 singleton]->[rax]->vtable+0x58 r10 @0x14085fd24-30,
   args rcx=singleton, rdx=qword[event+0x10], r8d=dword[event+0x18],
   r9=[rbp-0x10] buffer, stack {[rbp-0x8]=count0, &[rbp-0x40]=size_out,
   dword[event+0x30]=rate} @0x14085fd34-5b; ret 4 -> clear+retry loop
   @0x14085fd63-b3 (bounded by ret!=4), last ret!=0 -> abort to
   0x14086016f (no upload). So size+rate are EVENT-supplied (net payload),
   unclamped in the case body; rate dword[event+0x30] -> aa090 r9d.
   DSP before upload: per-sample <<2 clamp @0x14085fe80-a6 (only when
   dword[chan+0x64]==1 gate @0x14085feb2) + pitch-normalize loop
   @0x14085ff60-f7 (xmm6=clamp(( [event+0x38]-15.0f [0x140bb4b24])/
   500.0f[0x140bb4cb8],0,2.0f[0x140bb4698])+1.0f)*1.5f[0x140bb44b0]
   @0x14085febc-edf; pitch int = cvttss2si([chan+0x68]*1920.0[0x140bb4cf8]+
   128.0[0x140bb4c40]) @0x14085fee7-f27). Then per packet: aa1b0 gain
   @0x1408600b6 (AL_GAIN unconditional), aa090 upload @0x1408600cb
   (r8d=[rbp-0x40] steam size, r9d=[event+0x30] rate, rdx=&[rbp-0x10]),
   aa180 pos @0x14086011c, [chan+0x50]=[event+0x38] @0x140860138,
   aa070 @0x14086014d (byte[event+0x4c]->chan+0x64, [event+0x48]->
   chan+0x68) -- the a610 distortion-flag pair.
   Voice chan (0x70, aa200): +0x00 ring_hdr{arr,mod,base,count}
   (pending packets, unbounded), +0x18 ring_hdr (processed),
   +0x30 volume_obj* (= slot chain target of aa1b0/aa310 queue),
   +0x38/40/48 pos doubles, +0x50 float init 15.0f @0x1401aa267
   (overwritten per packet from [event+0x38]), +0x58/5c/60 floats
   (pos triplet addends @0x1408600d6), +0x64 byte positional,
   +0x68 float (gain-like; a610 clamps [0.015,0.5] for distortion).
   aa310 queue tail @0x1401aaa50-b90: alSourceQueueBuffers @0x1401aaa52
   + alGetError, processed-push via 0x1408d2320 ring@+0x18, then
   alSource3f(POSITION=0x1004, pos@+0x38/40/48) @0x1401aab13,
   alSourcef(MAX_DISTANCE=0x1023, [chan+0x50]) @0x1401aab51,
   alSourcef(REF_DISTANCE=0x1020, [chan+0x50]*xmm7) @0x1401aab6b,
   alSourcef(ROLLOFF=0x1021, xmm9) @0x1401aab82 -- pos/distance writes
   EVERY queued packet (not per frame). Voice-join case @0x140860180:
   ac6a0 create @0x1408601e0 (rcx=[rbp-0x80]+0x2c8) + link
   0x1408eca40 @0x1408601ed -- channel alloc on join, not per packet.
   Fix #92(b) buffer-reuse candidate remains verify-first; packet
   rate now bounded by Steam fetch (size<=0x5000 holder cap =
   10240 frames mono16 @ rate). */

/* session94 (2026-12-09 17:10): TRIGGER IDENTITIES + MUSIC TILE CHECK.
   Trigger A (SYMBOLS 0x1401e37f0, sound field +0x188) = slot17/+0x88 of
   mm_ui_element_button_push vtable 0x140b1dcf0 (COL 0x140be0ae8,
   TD 0x140ce1f70 .?AUmm_ui_element_button_push@@; sole lea ctor-store
   @0x1401e2a5b). Slot18=0x1401e38b0 (state 0, sound +0x190, id +0x16c);
   slot13=0x1401e3970 (state 1, sound +0x180, gate byte+0x1e==0);
   slot14=0x1401e39d0 (state 0, no sound) -- all gate byte+0x170,
   state [obj+0x174], forward [vt+0x110]. Ctor region 0x1401e2xxx.
   Trigger B (SYMBOLS 0x14024a940, sound field +0xf0) = slot17 shared by
   THREE vtables, all sig=1 mdisp=0 cdOff=0: c_ui_element_point_button
   0x140af39b8 (COL 0x140be1188 TD 0x140cd0548, lea @0x14024a3bf),
   c_ui_element_point_button_toggle 0x140b95d30 (COL 0x140bdde60
   TD 0x140cdfba8, lea @0x14024d595) and c_ui_element_drag_button
   0x140b9af30 (COL 0x140bea450 TD 0x140cd8468, lea @0x14024e398).
   Slot18 differs: B1/B3 0x14024aa20 (id +0x98, cap +0x9c<30, state
   [obj+0xa4]=1 @0x14024aac5) vs B2 0x14024da20 (aff0 call, ids
   +0x90/+0x120 sub-objects). aff0 0x14024aff0 = colour-state applier
   (modes [obj+0xa4]-1: 0->(+0xb8,+0xac,+0xc4), 1->(+0xbc,+0xb0,+0xc8),
   else (+0xb4,+0xa8,+0xc0); byte-compare to [obj+0x58]+0x60 dword,
   write-if-differ @0x14024b076; then [obj+0x68]+0x60 dword compare).
   Sound-holder fields +0x188/+0x190/+0x180 (A) and +0xf0 (B) have no
   isolable writer (whole-text stores 167/308/249 all other structs;
   ctor stores unproven) -- holders installed by computed-base path.
   Object sizes >=0x198 (A, +0x190 field) / >=0xf8 (B, +0xf0 field) --
   do NOT claim alloc sizes.
   Music tiles: ALL 61 data_size == decoded PCM bytes (ffprobe frames*
   ch*2): main 11x2646000 (15.0s 44.1k stereo) + 188996 (1.071s);
   space 9x2880000 (15.0s 48k stereo) + 576000 (3.0s); mood_low/mid/
   high 12x2646000 + 1x2116800 (12.0s) each. Shipped data consistent;
   fix #25 (validate data_size) stays robustness-only for mods. */


/* session95 (2026-12-09 17:14): DIVISION-BY-ZERO AUDIT of the audio update
   paths (scripts session95/95b/95c; full dumps session95b_out.txt +
   session95c_out.txt). Census: 65 div-class in 0x1401a9-0x1401ac, 23 in
   0x14028a-0x14028e, 1 in 0x140289xxx (resume), 6 in 0x1401e3xxx (ring
   pushes in triggers). Verdicts:
   - INTEGER ring divs: every site is inside a loop whose head tests the
     ring count ([+0x110]/[+0x20]/[+0x40] count dword) == 0 -> exit, and the
     ring invariant count>0 => modulo>0 holds (grow sets modulo>=0x20 on the
     push paths aa090 @0x1401aa0e1-f8 / aa200 @0x1401aa2ae-b9 / b2e0
     @0x14028b52d-53f; ctor-zeroed headers only reach divs under count>0,
     which is unreachable while modulo==0). Sites verified individually:
     a9c40 @0x1401a9d17 (count gate cmp [rsi+0x40] jbe @0x1401a9ce9-ec),
     aa310 cleanup/sort/queue/refill (gates @0x1401aa360-36a, @0x1401aa50d-510),
     a610 loop1 @0x14028a6cf / loop2 @0x14028a778 (gates cmp ebp,r15d je
     @0x14028a6c0-c3 / @0x14028a765-768 with r15d=[rsi+0x110]),
     b5c0 @0x14028b62b/@0x14028bcf9 (cmp [r14+0x20] jbe),
     bfd0 @0x14028c0b4 (test eax je @0x14028c064-066),
     v0 @0x14028b298 (cmp [r14+0x20] jbe @0x14028b27e-282),
     b2e0 @0x14028b559 (push-path grow, same as aa090).
     The ONLY unguarded integer div in the lane remains ab5e0 @0x1401ab833
     (fix #43) + its sibling skip-loop @0x1401ab78a is count-guarded.
   - FLOAT divss: benign by construction except three config-shaped spots:
     (a) c390 @0x14028c432 denom ([chan+0x34]-[chan+0x30]) unguarded ->
         inf/NaN (see SYMBOLS-D c390 line; fix #12 extension);
     (b) bfd0 @0x14028c059/@0x14028c147 denom [chan+0x34]^2 unguarded ->
         same shape;
     (c) d410 @0x14028d4f6 denom ([+0x28]-[+0x2c]) UNGUARDED (sibling terms
         at @0x14028d47d/@0x14028d53a/@0x14028d599 all add eps
         [0x140bb3d18]=1e-4 -- the diff term is the odd one out; gated only
         by byte[+0x24]!=0 @0x14028d4cc-d3). Result flows through clamp01
         @0x14028d4fa-509 (comiss ja unordered-false on NaN) into gain_4c --
         silent wrong gain, no crash (float div never traps).
     All other float divs: guarded (fade-out @0x1401ab3f0-f9 comiss>0),
     eps'd, const-denominator (300.0 @0x140bb4c80 ad80, 27000.0 d410,
     1e9 ac120), or inf-clamped (fade-in @0x1401ab460, sortkey
     @0x1401aa621).
   - 2895e0 resume div @0x140289695: guarded by played-count!=0 +
     slot!=0, NOT modulo!=0 -- but unreachable with modulo==0 (see SYMBOLS-D
     2895e0 line). NOT a second #43.
   Fix #96 (human review): add eps [0x140bb3d18] to the d410 diff denom
   @0x14028d4f6 (one addss, mirrors the other three terms); optionally
   explicit min==max guards in c390/bfd0. No behavior change on any
   non-degenerate config. */

/* session96 (2026-12-09 ~17:17): NUMERIC-RANGE AUDIT of AL gain/pitch/filter
   writes (scripts session96.py/session96b.py -> session96_out.txt/
   session96b_out.txt; pefile float consts). Question: which AL float writes
   can exceed their documented range, and do the values reaching them already
   guarantee the range? Answer splits into CLAMPED-BY-CONSTRUCTION and
   UNCLAMPED, below. No new crash found; two verify-first items (fix #97).
   - CLAMPED (positive controls, do not re-claim as bugs):
     * bdd0 gain: c390 returns clamp01 @0x14028c448-470 (two comiss clamps),
       then * [mgr+0xe4] @0x14028be9a. NOTE [mgr+0xe4] is NOT clamped by bdd0
       itself -- the clamp lives in the case-28 store @0x1407934ba (raw sounds)
       and menu stores @0x14083db64/@0x14083e6ff; range of +0xe4 depends on
       those writers (unverified here -- value-tracked taint needed).
     * c1b0 gain: c390 clamp01 @0x14028c23f * [mgr+0xe4] @0x14028c244 ->
       ac300 -> a9aa0 (gains through pool float; a9aa0 itself unclamped, see
       below). Same +0xe4 caveat.
     * 563f40 playback: clamp01 scratch @0x140564060-070 stored [rbx+0x20];
       steady product knob*[rbx+0x20] @0x140564169 bounded [0,knob].
     * 289870 pitch: clamp01-arg [0,4.0] @0x140289954-64 (maxss xmm0=0 +
       minss [0x140bb4908]=4.0 pefile).
     * 289bb0 pitch+gain: both clamp01 @0x140289c53-70 (pitch [0,4.0], gain
       [0,1.0]).
     * a610 loop2 distortion EDGE/GAIN: clamp [chan+0x68] to [0.015,0.5]
       maxss [0x140bb3df4]=0.015 / minss [0x140bb413c]=0.5 @0x14028a7b5-be
       (pefile-verified; xmm7/xmm8 loads @0x14028a743/74b).
     * ad80 factor: clamp(1-dist/300.0, 0.1, 1.0) @0x14028ae70-8f
       (consts [0x140bb4c80]=300.0, [0x140bb3f50]=0.1, 1.0 [0x140bb434c],
       all pefile-verified).
     * case-28 music gain: clamp01(music*master) @0x140793659-65d.
     * 28a9a0 params: clamp01 both inputs @0x14028aa31-51.
     * voice DSP gain (85febc): maxss/minss clamp around ([ev+0x38]-15.0)/500
       -- bounded by construction (xmm14/xmm15/xmm9 are loop-invariant
       register-held values set earlier in the dispatch; not re-derived here).
   - UNCLAMPED (fix #97 candidates):
     * a9aa0 / aa1b0 / 289590 gain product: [slot+4]=gain, AL_GAIN=
       gain*[[slot+0x10] pool float] with NO clamp in any of the three
       writers (a9aa0 @0x1401a9ac1/ac8, aa1b0 @0x1401aa1d6/e4, 289590
       @0x1402895bc/c7). Safety depends entirely on callers: 289590's sole
       caller clamps (menu v16 @0x14083db9a-9e); aa1b0's sole caller does NOT
       (dispatcher @0x1408600a9-ae: [rsi+0x74]*[rsi+0x64] raw). Pool floats are
       ctor 1.0 (only poolA moves, via 289de0 @0x140289e74 -- master from
       settings event, itself unclamped at the event store). OpenAL AL_GAIN
       accepts any float (negative = phase-invert, >1 = boost; not UB), so
       this is a robustness asymmetry, not a crash. Voice path is the only
       unclamped-by-construction per-packet writer.
     * a9c40 poolB gain: [rdi+0x20] raw @0x1401a9dcb -> AL_GAIN @0x1401a9dea,
       no clamp; unreachable while poolB ring empty (session27). Record only.
     * aa310 stream gains: fade_level[+0x44]*base_gain[+0x48]*pool @0x1401ab363-
       37c and ab5e0 @0x1401ab9b4/9d7 -- base_gain = arg70 from switch (2895e0
       xmm3 = 0/5/10/15/20/30.0 fade durations, NOT gains -- wait: base_gain
       [+0x48] = arg70h float from ac4f0 stack; the 2895e0 xmm3 is fade), no
       clamp in fn. Values are code constants; no player-controlled input.
     * aa310 MAX/REF/ROLLOFF: [chan+0x50] (event+0x38 per packet, 15.0 default
       @0x1401aa267) -> AL_MAX_DISTANCE @0x1401aab51, *xmm7 -> REF @0x1401aab6b,
       xmm9 -> ROLLOFF @0x1401aab82 (and twin block @0x1401aae77/e91/ea8) --
       NO clamp in fn; negative [chan+0x50] (malformed sender) -> negative
       distances (OpenAL linear model: driver-dependent, typically no audible
       crash). Sender-side clamp is net-lane F (event creator @0x140856xxx).
     * Lowpass GAINHF (ad80/af80): factor clamp01 in ad80, then *(byte? 
       [blend+0x2c]:1.0) @0x14028ae97-a2 -> alFilterf @0x14028aeb1; af80 reads
       [blend+0x2c] directly @0x14028b007 -> alFilterf @0x14028b017 (xmm2 arg
       from d360 IGNORED for the value -- correction to prior af80 gloss).
       [blend+0x2c] = positional+0x114, ctor 1.0 (double-dword store
       0x3f800000 @0x14028b17c), NO writer found in .text by displacement.
       If it ever exceeded 1.0, GAINHF>1 on the shared filter (still legal
       OpenAL float). No evidence it moves; recorded, not claimed live.
     * Voice pitch divisor (85ff12): edi = 2*(int16)([chan+0x68]*1920.0+128.0)
       via movzx/neg/movsx/sub @0x14085ff37-48; zero requires
       (uint16)(x*1920+128)==0 i.e. x*1920+128 in {0,-65536,...} mod 65536 --
       NOT reachable for x in [0.015,0.5] (a610 clamp) where edi in [~316,2176]
       and for the pre-clamp raw values x in {0} gives edi=512. idiv edi
       @0x14085ffac therefore cannot #DE on any clamped value; unclamped
       adversarial x (sender-supplied ev+0x48 float) would need cvttss2si
       truncation to hit the window -- verified only, no fix proposed.
   Net: no new crash-class finding. The range table above is the deliverable;
   fix #97 (human review) = optionally clamp01 the aa1b0 product at the
   dispatcher store @0x1408600a9-ae (mirrors case-28/289bb0 idiom) OR clamp
   [chan+0x50] at the aa310 queue head -- both robustness-only, measure
   first (settings UIs already clamp sliders 0..100 -> 0..1 at the wrapper
   @0x14086a2d9-f1, so shipped values are in-range). */

/* session97 additions:
   - positional+0xe4 (master_gain_e4) lifecycle CLOSED: ctor 0x14028b0c0
     never writes it (blend block @0x14028b148-18c: +0x110=1.0f qword@0x14028b17c
     covers +0x110/+0x114, +0x118/+0x11c partially -- +0xe4 untouched, +0x114
     ctor 1.0 via qword). Game seed: scene-init 0x1405e7b20 [r13+0x1404]=1.0f
     @0x1405e7bd3 (game+0x1320 embed -> +0xe4), then case-28
     [rcx+0x1404]=eax(ev+0xc=sounds) @0x1407934ba. Menu: init 0x1405f5c40
     [r15+0xb9eec]=1.0f @0x1405f5cc8 (wrapper+0xb9e08 -> +0xe4), then v16
     [rcx+0xe4]=r15d(==0, xor @0x14083c40e) @0x14083db64 / v40
     [rcx+0xe4]=r14d(==0, xor @0x14083e6af) @0x14083e6ff, both before bdd0.
     Readers: bdd0 mulss [r15+0xe4] @0x14028be9a, c1b0 mulss [rsi+0xe4]
     @0x14028c244 -- the ONLY two +0xe4 reads in audio ranges; NO clamp on
     the mulss (range = whatever the store carried). Whole-text
     [reg+0x1404] stores = 3 (seed, case-28, unrelated int-table
     @0x14036eeac); [reg+0xb9eec] = 1 (menu seed); root+0xbd2cc = 0
     (menu e4 stores go through rcx=lea[root+0xbd1e8] then [rcx+0xe4]).
     Lea census: game +0x1320 = 68 sites (none store +0xe4/+0x114 in 26-insn
     window -- all pass positional ptr to callees), menu-root +0xbd1e8 = 3
     (2 store e4), menu-wrapper +0xb9e08 = 6 (none store).
   - blend+0x2c (positional+0x114): ctor 1.0f only. Whole-text
     [reg+0x1434]/[reg+0xbd2fc]/[reg+0xb9f1c] stores = 0 each; [reg+0x114]
     stores (84) all other structs; audio-range [reg+0x2c] stores (58)
     classified other-struct/stack except ctor @0x14028b17c [rax+0x2c]=1.0f
     qword and env-layer @0x14028dade/db66/dbe6 (different objects).
     Readers in audio: af80 movss [rbp+0x2c] @0x14028b007 -> alFilterf
     GAINHF @0x14028b017 (d360 xmm2 forwarding dead for value); ad80
     [rbp+0x2c] byte[chan+0x58] branch @0x14028ae9d; a610 tail
     [r14+0x2c]->[r14+0x38] @0x14028a8fa-900 (positional+0x120 copy -- a610
     blend tail, [r14+0x28] itself written there @0x14028a8f4). So
     GAINHF>1 unreachable by displacement; computed-base installer STILL
     not excluded. Range ownership for e4: game = case-28 sounds verbatim
     (settings-sourced, UI-clamped upstream); menu = 0 (mute-on-init).
     */

/* session99 (worker-D TYPES-D.h append): Lua sfxPlay* chain.
   Lua C funcs (G sess61): 0x140333300 sfxPlayOnce (1054B), 0x140333720 sfxPlayLoop (1054B),
   0x140333b40 sfxUpdate (914B), 0x140333ee0 sfxStop (407B). Registration in
   c_component_lua_script::install_api_globals (G name; D line 217 old mm_ui_element::
   virtual_296 superseded by G sess82) handler pairs at [rbp+0x1c0..0x1f8]:
   sfxPlayOnce@0x140b6a088->333300, sfxPlayLoop@0x140b6a0c8->333720,
   sfxUpdate@0x140b6a0b8->333b40, sfxStop@0x140b6a0f8->333ee0.
   Handlers 333300/333720 are byte-twins except name string + vcall slot (0x530 vs 0x538);
   both: argc gate ==10 (cmp ecx,0xa @3333d8/3337f8, jne Wrong-number-of-args),
   arg1 int (tag 0x13 fastpath else 0x1400be590 tonumber, edx=r14d) -> slot idx gate edx<4 in receiver,
   arg2 int id (rsi, tag 0x13 else tonumber) -> receiver r8d library index,
   arg3/4/5 doubles -> relpos floats in r9 struct {xmm13,xmm12,xmm11} @[rbp-0x49],
   arg6..10 doubles -> xmm10,xmm9,xmm8,xmm7,xmm0 stack floats to receiver
   [rsp+0x20..0x40] = dist_min, dist_max, gain, pitch, field40 (b2e0 arg5..9).
   Receiver class c_scene_vehicle_component_lua (vtable 0x140b65110, COL 0x140be3ad0):
   slot166 byte+0x530 = 0x14033b7a0 (PlayOnce), slot167 byte+0x538 = 0x14033b970 (PlayLoop,
   twin except byte[rsp+0x48]=1 loop vs 0), slot168 byte+0x540 = 0x14033bb40 (Update),
   slot169 byte+0x548 = 0x14033bd20 (Stop), slot165 byte+0x528 = 0x14033b700 (get-volume?:
   returns float capped: if byte[accessor+0x33]!=0 -> 1.0 else max(0,(300-dist)/300)*[entry+0x3c];
   caller unidentified this session -- do not name beyond shape).
   Base vtable 0x140b91d00 slots 165-169 = 0x1409a09cc stub (pure-virtual). Derived-only.
   Component sfx state: ctx=[comp+0x58] (slot1 setter), library ring {@ctx+0x258 arr, +0x260 mod,
   +0x264 base, +0x268 count} 0x18 entries; positional mgr=[comp+0x1d0]; matrix doubles
   [comp+0x1e8..0x258] (4x3? 3 rows x 4 cols); holders [comp+0x678 + idx*0x10] (4 slots),
   mgr backptr [comp+0x680 + idx*0x10]. Slot166/167 gate edx<4 + r8d<count, world pos =
   M*relpos(r9 floats), div (base+r8d)%mod @0x14033b895 guard-counted, b2e0 create @911/bae1,
   install holder via 0x1408ec420 @92a/bafa + store mgr [rdi+8]->[comp+0x680+..] @933/bb03.
   Slot168 update mutates live chan ([holder]->chan): dist_min=xmm3(arg5), dist_max=[rsp+0x50](arg6),
   pos doubles, gain clamp01([rsp+0x58])(arg7)->+0x38, pitch clamp([rsp+0x60],0.1..4.0)(arg8)->+0x3c recompute.
   Slot169 stop: vcall [mgr] slot0 @0x14033bd57, 0x1408ec420 release holder @bd62, zero mgr @bd67.
   Fix #96 reachability UPGRADE: Lua sfxPlayOnce/Loop/Update pass dist_min/max + gain/pitch
   raw (only b2e0 clamps gain; dist pair unchecked) -> degenerate Lua args feed c390/bfd0
   NaN path. Still verify-first (Lua script authors can already crash via other means), but
   no longer misconfiguration-only-in-defs; priority bump for #96(b) guard noted, no new number.
   Handler ret shape: push bool result (al!=0) + type 1 (mov [r8+8],1; add [rbx+0x10],0x10), ret 1.
   Body also does dead name-string alloc/free (0x14017ca10+0x1409a1120 "sfxPlayOnce", time_qpc
   0x140174d60 discard) x2 per call -- G-lane perf nit, recorded not claimed.
*/

/* session100: EFX spatial classifier (0x14075a490) + slot165 correction.
 * Classifier caller: mega 0x1407425a0 @0x1407480be (rcx=r15 wrapper, rdx=&[rbp+0xe0] pos from [r15+0xa70/a78/a80] doubles).
 * Grid: gx=floorf(x*0.001+0.5)*1000 etc; cell ints [rsp+0xf0/f4]; combined vs 156000.0 [0x140bb4de0];
 * ring header at gameobj+0x64b8 {arr, mod+0x64c0, base+0x64c4}; lookup 0x140578f80 (cell finder, bounds [rcx+0x28..0x34], returns cell via 0x1408e2770 or 0).
 * Cell: ring at [cell+0x20] {arr+0x1a8, mod+0x1b0, base+0x1b4, count+0x1b8}; entry rdx >= 0x310.
 * Entry fields: +0x200 u32 gate (==0 required), matrix doubles +0x230..0x280 (3x3), translations +0x298/+0x2a0/+0x2b0,
 *   bounds +0x2b8/+0x2c0/+0x2c8/+0x2d0/+0x2d8 (doubles), spans +0x2e0/+0x2e8/+0x2f0/+0x2f8/+0x300/+0x308 (doubles),
 *   weights +0x228/+0x22c (floats).
 * Accumulators: xmm15 (max factor), xmm8 (weight228 max), xmm9 (weight22c max); init 0 (cell) / 1.0 (no-cell arm @0x14075a8e0).
 * Tail stores: [game+0x1478]=xmm15 (envmgr embed+0x20), [[wrapper]+0x1598]=xmm15 (layer1+0x10), [[wrapper]+0x16b8]=xmm15 (layer3+0x10).
 * Effect tail: 28a9a0(rcx=wrapper+0x1408 blend base, xmm1=xmm9, xmm2=xmm8) then tail-jmp ab50(rcx=wrapper+0x1408).
 * slot165 (0x14033b700): c_scene_vehicle_component_lua vtable 0x140b65110 slot165 = charge-factor query;
 *   Lua handler 0x140333150 "slotElectricGetChargeFactor" (G sess61); NOT audio. Session99 sfx reading withdrawn.
 */

/* session101: a610 tail blend smoothing + device-update lock scope + classifier tail consumers.
 * a610 rcx = positional+0xe8 blend base (r14 @0x14028a63f mov r14,rcx). Tail @0x14028a8a8:
 *   target = (bytes[blend+0x48]==0 && [blend+0x49]==0) ? 1.0f [0x140bb434c] : 0.025f [0x140bb3e60];
 *   [blend+0x28]=target @0x14028a8f4 (positional+0x110) when |target-prev|>0.1f [0x140bb3f50]
 *     (or prev unchanged -- store still runs: @0x14028a8f4 is past jbe @0x14028a8ee);
 *   [blend+0x38]=[blend+0x2c] @0x14028a8fa-900; [blend+0x3c]=target-[blend+0x2c] @0x14028a906-90a.
 *   Early-out je @0x14028a8d7 (target==prev, ucomiss) skips BOTH mirrors.
 *   Readers of blend+0x28/+0x38: none by displacement in audio game-frame
 *   ([reg+0x1430]=66 hits all other-struct/rsp lea; [reg+0xb9f18]=0; [reg+0x110]=2336
 *   all-struct noise). blend+0x3c (positional+0x124) read by virtual_8
 *   0x1408d2880 movss [rcx+0x24] @0x1408d2880 (vfptr-rel) and game+0x1444 (4 hits:
 *   [rcx+0x1444] @0x1407d445d, [r14+0x1444] x3 @0x1407f1fbc/fe2/270e -- consumers
 *   outside audio lane, not traced). So only blend+0x3c has a proven consumer;
 *   blend+0x28/+0x38 mirrors are write-only by every found path (ctor + a610).
 * Device update 0x1401ac120: ticket-lock acquire/release pair @0x1401ac155/197
 *   RELEASED before poolA scan; tail re-acquire @0x1401ac2a1 after aa310 call
 *   @0x1401ac28e. So aa310 (incl. refill load @0x1401ab2b5) runs UNLOCKED.
 *   aa310 body has ZERO ticket-lock calls (session15_aa310.txt census).
 *   Callers of ac120 = 6 sites (28a160 @0x14028a27f + tick x5).
 * Classifier stores: [game+0x1478] (envmgr+0x20) 72 hits other-struct/rsp;
 *   [game+0x1598]=layer1+0x10 read by d410 @0x14028d5fb/6d7/763 (crossfade t);
 *   [game+0x16b8]=layer3+0x10 same reads. Layer2+0x10 never written by classifier.
 */

/* session102: failed-load wrapper zero-state + bdd0 0/0 NaN pitch reachability.
 * audio_buffer_obj (0x14) factory 0x1401a9940 zero-inits {id=0, frames=0, freq=0,
 *   size=0, valid=0} @0x1401a9973-7c, installs holder immediately, then calls
 *   0x1401a9550 WITHOUT testing the result. Failed loads therefore leave a live
 *   holder whose wrapper freq==0 (a9550 no-suffix exit @0x1401a9856; OGG-fallback
 *   cb460 -1/-2 returns @0x1400cb687/676 flow raw into size math @0x1401a9677).
 * Positional create 0x14028b2e0: [chan+0x3c]=(int)((float)freq*pitch_mult)
 *   @0x14028b3cd via the same [entry+0x10] chain -- freq==0 => numerator 0.
 *   Lua Update 0x14033bb40 recomputes identically @0x14033bcfd (edx default 0).
 * bdd0 pitch block @0x14028bee2-bf30: divss [chan+0x3c]/(float)freq @0x14028bf24
 *   unguarded => 0/0=NaN -> alSourcef(AL_PITCH,NaN) @0x14028bf30 (NOT +inf --
 *   session101 gloss corrected). Gate is live-slot only (r9 test @0x14028bef2).
 * a9890 @0x1401a98d0/dc: frames=size>>1, MONO16 unconditional (fix #88 stands);
 *   cb460 negative-frame guard absent at BOTH callers (a9550 @0x1401a9677,
 *   27e6e0 @0x14027e808).
 */

/* session103 (2026-12-09): MUSIC VOLUME -> STREAM GAIN CHAIN.
 * [0x140d06708] (music_mgr+0x48, float) init 1.0f @0x140289246 (sole
 * absolute ref whole-text). Runtime writers (via mgr ptr): menu v16
 * 0x140289590 ([holder+0x48]=xmm2 @0x140289594, sole caller
 * @0x14083dbb4, xmm2=clamp01(xmm8*xmm9) UI getters /100 @0x14083db8e-9e);
 * menu v40 inline @0x14083e746 ([rax+0x48]=clamp01(xmm7*xmm8), UI
 * getters via 0x14024ea40 /100.0 [0x140bb4c18] @0x14083e56c/5ee);
 * case28 volumes @0x14079366c ([rax+0x48]=clamp01([r12+0x14]*[r12+0x8])
 * = music*master, event layout ev+8=master,+0xc=sounds,+0x10=env,
 * +0x14=music,+0x18=voice per creator 0x140695dd0). All three also
 * write [slot+4] + alSourcef(AL_GAIN) immediately (audible at once).
 * Stream channel base_gain [chan+0x48] is seeded ONLY at create:
 * 2895e0 xmm6=[mgr+0x48] @0x1402896db -> ac4f0 -> ab5e0 [chan+0x48]
 * @0x1401ab752. aa310 re-reads [chan+0x48] only in fade states 0/2
 * (@0x1401ab363/@0x1401ab48b mulss) and refill gain @0x1401ab2b5 path;
 * state1 steady @0x1401ab3e6 je-skip writes no gain. No writer of
 * [chan+0x48] found outside ab5e0 creation (displacement census:
 * chan-frame +0x48 stores in aa310/ab5e0 ranges = creation only).
 * => slider change after stream start is immediate via slot+4 but
 * NOT persisted into base_gain; next fade/refill frame recomputes
 * from stale creation-time gain (fix #105, verify-first).
 */

/* session104 (2026-12-09): SETTINGS MUTE BYTES + CASE-28 ASYMMETRY.
 * Loader 0x1402782f0 full dump: muted_sfx->settings+0x04 @0x14027837f-395,
 * muted_music->settings+0x05 @0x14027839a-3b0 (bool getter 0x140192ce0,
 * default byte 0). Carrier frames: settings=app+0x58 => app+0x5c/+0x5d;
 * snapshot carrier (inner+8, session63) => +0x54/+0x55. Evidence: muted_*
 * STRING addrrefs whole-text = loader only (@0x1402783a3/@0x140278388).
 * Bounded [reg+0x54/+0x55] census (mega85f6a0/tickmain/ui-snaps/menu ranges)
 * = 1 stack-local rsp+0x54, 0 BYTE reads; [reg+0x5c/+0x5d] hits there are
 * other structs (mega phone ctrl @0x14085fe26/[+5c] float @0x1408600de;
 * 869530 UI-element reads -> [r13+0x56/57/5d/5c] @0x140869e72/ea8). NO
 * proven reader of either muted byte in any volume path dumped.
 * Case-28 re-dumped full (@0x1407934b2-6b7): sounds raw->e4 (no mute,
 * no master), env [r12+0x10] broadcast verbatim, trio holder gains gated
 * by byte[game+0x15d8] @0x14079352c/58d/5ec (=envmgr+0x180=layer2+0x50
 * disabled_50 -- env-layer-disable coupling, NOT a settings mute),
 * music clamp01(master*music) UNGATED (no byte test in block). Master
 * gate is [vol_state+0x10] inside 0x140289de0 @0x140289e04-0a (distinct
 * struct from settings; audio_volumes_state, game+0x17c8/menu+0xb9ec8).
 * Voice gain site @0x1408600a2: no mute test in 80-insn fore window
 * (rsi=[rbp+0xc8], [rsi+0x74]*[rsi+0x64] -> aa1b0). Menu getters
 * 0x1406f49d0/a00/a30/a60/a90 all = getter 0x14024ea40/100.0, no mute.
 * => muted_sfx/muted_music have no proven consumer; if the UI mute
 * toggles (untraced) zero the SLIDER values themselves, mutes would work
 * -- do not claim dead until the toggle path is traced. Fix #106.
 * 289de0 arg1=[vol_state] rcx: case28 game+0x17c8 @0x14079349c, menu
 * v16 menu+0xb9ec8 @0x14083db18, menu v40 menu+0xb9ec8 @0x14083e68f.
 */


/* session105 (2026-12-09): MUTE AUDIT CLOSE (fix #106).
 * Settings object (loader 0x1402782f0 rbx): muted_sfx->+0x04, muted_music->+0x05,
 * volumes master/sounds/env/music/voice -> +0x14/+0x18/+0x1c/+0x20/+0x24.
 * Key strings: muted_sfx 0x140b50938, muted_music 0x140b50928, volume_master
 * 0x140b50cf8, volume_sounds 0x140b50bb0, volume_environment 0x140b50d38,
 * volume_music 0x140b50d18, volume_voice 0x140b50d90. Rip-ref census = 1 each
 * (loader only); absolute-pointer census = 0 (no save-table entries).
 * Ctor 0x140277d30: [rcx+0x4]=0x1010000 (muted bytes 0), vols 1.0f, [+0x10]=0.
 * Reset 0x140278840: WORD [rcx+0x4]=0, vols 1.0f (session104 stands).
 * BYTE stores to settings muted bytes in 0x140278/0x14083 ranges = 0
 * (fields written via getter stack-arg path only -- no direct writer).
 * Menu volume chain: slider objs [rbx+0x70/78/80/88/90]->[.+0x90] -> value fn
 * 0x14024ea40 (min/max/step/pos @+0x68/6c/70/74) -> /100 clamp01 -> snapshot
 * [r12+0x64..74] (r12=r8 carrier, session110) -> writers. Getters
 * 0x1406f49d0/a00/a30/a60/a90 each 1 caller (v16); v40 inline.
 * Menu vol_state (289de0 rcx): TWO fields -- init seeds wrapper+0xb6ae8
 * ([r14+0x10]=0, [r14+0x14]=[rdi+0x64] @0x1405f5c94-9b, rdi=r9 carrier);
 * v16/v40 pass root+0xb9ec8 -- its +0x10 writer NOT found ([reg+0xb9ed8]=0
 * whole-text). Do not merge the two volume-state fields.
 * Gate fn 0x14024ead0 = element-enabled test ([[rcx+0x60]+0xa0] && [+0x1e]);
 * menu v40 inline twin @0x14083e61c-682 gates the whole apply block (all-fail
 * -> mute arm @0x14083e791). NOT a mute toggle; writes no settings field.
 * => muted_sfx/muted_music have no proven consumer and no direct writer
 * outside the loader/getter path. If the in-game mute toggles zero the
 * slider element values (untraced element-apply path), the bytes are
 * correctly redundant mirrors. Fix #106 verify-first downgraded: do NOT
 * gate the five apply sites on the bytes until the toggle path is traced.
 */

/* session106 (2026-12-09): MUTE SETTER TRACE + A610 SCAN COST (fix #106/#108).
 * Element-apply chain 0x14024eb10 (3 refs): reads value via 0x14024ea40
 * @0x14024eb46, builds temp string (0x14017b550/0x14017c240 @0x14024eb5d-76),
 * guarded-assigns via 0x140246f00 (len+memcmp @0x140246f20-35, census 230)
 * to [elem+0x98], tail-jmps 0x140248900 geometry relayout (census 61,
 * tail 0x140248f10 color/alpha sync). NO +0x74 pos store, NO settings
 * write in eb10/6f00/8900/8f10. Pos writes live in eb10 CALLERS:
 * [rcx+0x74]=(1.0f/([this+0x10]-[handle+0x10]))*clamped @0x14024e8d3
 * (fn 0x14024e890, C virtual_248) then jmp eb10 @0x14024e8d8;
 * drag fn 0x14024e940 (entry after int3 @0x14024e93f) [rbx+0x74] @0x14024ea18
 * then jmp eb10 @0x14024ea37; 0x1405fa1b8 [rdi+0x74] then call @0x1405fa1ca.
 * => mute-by-slider-zeroing would be a caller-drag write, NOT eb10; mute
 * toggle element itself still not found (no key table, session105 stands).
 * Fix #106 stays verify-only/downgraded; do NOT gate apply sites.
 * A610 (sole caller 0x14028b5c0 @0x14028b60a): ticket-lock released
 * @0x14028a6a7 before BOTH ring scans (loop1 @0x14028a6c0, loop2
 * @0x14028a765); aa310 shift-remove @0x1401aa480 (2 divs/step) is
 * therefore unprotected vs these scans (fix #51/#102 hazard stands).
 * Loop2 flagged writes: abaf0 p1/p2 = clamp([chan+0x68],0.015,0.5)
 * (stored [r14+8] per iter @0x14028a7c3), p3=8000.0, p4=p5=3600.0 --
 * constants to ONE global slot3 ([mgr+0x570]); merging loop1+loop2 is
 * final-state preserving (per-source filter writes independent,
 * last-flagged p1/p2 still last). Fix #108 verify-first.
 * Voice position writes (aa310 @0x1401aaeb-b6b): movsd [chan+0x38/40/48]
 * -> alSource3f 0x1004 @0x1401aab13 + alGetError @0x1401aab19,
 * alSourcef 0x1023 [chan+0x50] @0x1401aab51, alSourcef 0x1020 @0x1401aab6b
 * -- unconditional per queued channel per frame (refines fix #93).
 * Floats pefile session117-118: [0x140bb3ea4]=0.04, [0x140bb3e64]=0.0255,
 * [0x140bb3f28]=0.085, [0x140bb3de8]=0.01275, [0x140bb4eac]=-0.01275,
 * [0x140bb4ed0]=-0.02725, [0x140bb3e30]=0.02.
 */

/* session107 (2026-12-09): VOL_STATE MUTE BYTE + STREAM GAIN WRITER + FLUSH CENSUS (fixes #109/#110, #105 strengthened).
 * vol_state+0x10 (289de0 mute test @0x140289e04): ONLY writers found are
 * init zero-stores -- game mov BYTE [rsi+0x10],dil @0x1405e7ba1 (rsi=lea
 * [r13+0x17c8] @0x1405e7b7c, edi=0 via xor edi,edi @0x1405e7b6a) and menu
 * mov BYTE [r14+0x10],r12b @0x1405f5c94 (r14=lea [rcx+0xb6ae8] @0x1405f5c56,
 * r12d=0 via xor r12d,r12d @0x1405f5c60). Censuses: game-frame [reg+0x17d8]
 * stores = 0 (25 refs total, all other structs incl. div-modulo fields
 * @0x1408731fb/0x140883d81); menu-root [reg+0xb9ed8] = 0 refs; wrapper
 * [reg+0xb6af8] = 0 refs; lea-window (+40 insns) +0x10 stores: only the two
 * inits among 35 game leas [reg+0x17c8] + 5 wrapper leas [reg+0xb6ae8].
 * Master seed re-pinned same blocks: game [rsi+0x14]=[r12+0x64]
 * @0x1405e7ba5-baa (r12=r9 snapshot @0x1405e7b4f); menu [r14+0x14]=[rdi+0x64]
 * @0x1405f5c98-9b (rdi=r9 @0x1405f5c67). Conclusion: mute branch never taken
 * on found paths; a computed-base/struct-copy setter is not excluded
 * (load-form [holder]->+0x10 not censused) -- fix #110, do not apply blind.
 * Stream base_gain [chan+0x48] (fix #105): stores in 0x1401a9000-0x1401ac000
 * = 3 heap stores only: aa180 voice pos @0x1401aa1a3, aa200 voice zero-init
 * @0x1401aa263, ab5e0 create movss [rcx+0x48],xmm6 @0x1401ab752 (rcx=[[rsi]]
 * stream chan, xmm6=[rbp+0x70] arg70). Wider 0x1401a-0x1401c: all other
 * [reg+0x48] stores are [rsp]/[rbp] stack or unrelated objects. Readers:
 * fade mulss @0x1401ab363/@0x1401ab48b only. Premise strengthened (single
 * writer in all searched frames); computed-base writer outside searched
 * frames not excluded. #105 stays verify-first but is now probable-bug.
 * alGetError census (128 sites, IAT comment match; 4 rex.W jmp tails at
 * @0x1401a9b08/@0x1401aa1ee/@0x1401abadc/@0x1402895d1 all discarded):
 * USED = 2 exactly -- a9550 @0x1401a981c (test @0x1401a9822 -> delete+valid=0)
 * and a9890 @0x1401a98f8 (test @0x1401a98fe -> delete+valid=0), both
 * post-alBufferData guards. DISCARDED = 126 (result never tested/read
 * before eax overwrite; @0x1402dedc2 false-positive-corrected: sete there
 * tests the alGetSourcei out-param [rsp+0x60] @0x1402dedc8, not eax).
 * Top discarded buckets (nearest symbol): aa310 30, abbd0 15, a9c40 10,
 * ab5e0 9. Any deletion must preserve error-flag semantics for the 2 used
 * guards (nothing between them and their alBufferData clears the flag).
 */

/* session108 (2026-12-09): LOAD-FORM CENSUS DECIDING #105/#110 (closes session107 step (a)).
 * #105 stream base_gain: [.+0x50] load-form census (audio ranges, 30 loads) + forward
 * derivation => ZERO [derived+0x48] stores. Whole-text FloatStore48 provenance
 * (3053 stores): ARG 2784 / LOADother 87 / LEA 40 / MOVREG:* -- zero LOAD50/LOAD18.
 * 120-insn div-chain of 44 audio-range stores: sole +0x50 hit @0x1401b2739 is a
 * stack-frame slot (mov eax,[rbp+0x50] @0x1401b25bf; r14=op-new ret @0x1401b26a3).
 * Strict named-reg walks of the 3 mgr+0x48 writers: each walks [mgr+0x50] once,
 * writes [slot+4] only, never [chan+0x48]. Sole chan+0x48 writer = creation
 * movss [rcx+0x48],xmm6 @0x1401ab752. #105 CONFIRMED-static-bug (residual:
 * memcpy-whole-struct / stride-computed writers not censused, none observed).
 * #110 vol_state+0x10 mute byte: forward taint from all 42 lea-vol_state sites
 * (35x 0x17c8 + 5x 0xb6ae8 + 2x 0xb9ec8) => derived+0x10 BYTE stores = exactly 2
 * (proven-zero inits @0x1405e7ba1/@0x1405f5c94). Arg-call scan: vol_state passes
 * as r8 to env-ctor 0x14028da40 (stores to [env+0x00] @0x14028dc1a; r8 ->
 * layer-ctor 0x14028d120 sub+0x10 holders @0x14028d19b-20a), 0x140291a10
 * (reads [r8+0x410..41c] -- different object), 0x1405591a0 (reads [r8+0x800..80c]).
 * Memcpy windows after lea sites land on unrelated mm_string fields. Holder-init
 * spills never reload vol_state. 289de0 mute branch never taken (residual:
 * registry self-ref via env+0x00 holder field). #105/#110 ready for review.
 * Env holder identity (new): vol_state embed IS the sound-library holder;
 * env+0x00=[vol_state] (0x14028da40 r8), sub+0x10=[vol_state] per subchannel
 * (0x14028d120), so [[sub+0x10]+8] in 0x14028d7e0 = vol_state+8 = device mgr
 * (seeded @0x1405e7b96/@0x1405f5c8b). Do not merge 0x140291a10/0x1405591a0 r8
 * objects with vol_state (offsets +0x410/+0x800 exceed the embed).
 */

/* ---- session127/128 (2026-12-09): listener path + IAT census (NEW angle per session90/107 standing step) ----
 * Method: existing worker-D/objdump_text.txt only (session127.py/session127_out.txt, session128.py inline).
 * No r2 this session. VA base 0x140000000.
 * Listener: world_simulation_step_dispatch 0x1407425a0 (A/B-owned; D audio-adjacent datum only).
 * Entry after int3 pad @0x14074259f (mov rax,rsp @0x1407425a0); direct callers = 3
 * (@0x14086adff/b044 game_state_fixed_step + @0x14086d3fe network_session_tick -- prior G/A lines;
 *  this session's scan found the same 3 E8 sites, 0 other refs).
 * Listener block @0x140748264-482 (all raw this session):
 *  - pos: xmm7=cvtpd2ps(xmm14) @0x140748332, xmm8=cvtpd2ps(xmm13) @0x140748337,
 *    xmm6=[rbp-0x10] @0x1407483d4; stored [r12+0x800]=xmm8(z?) @0x1407483ca,
 *    [r12+0x804]=xmm6(y) @0x1407483d9, [r12+0x808]=xmm7(x?) @0x1407483e3 (r12=[rbp-0x8] ctx;
 *    axis order as stored, do not rename). alListener3f(ecx=0x1004, xmm1=xmm8, xmm2=xmm6,
 *    xmm3=xmm7) @0x140748470 -- UNCONDITIONAL, inside ticket-lock hold (see below).
 *  - orientation: two vec3 locals [rbp-0x60..-0x58] and [rbp-0x40..-0x38] built @0x140748264-358
 *    from [r15+0xa88/+0x90/+0x94/+0x98/+0x9c/+0xa0/+0xa4/+0xa8] floats (matrix rows)
 *    addss/mulss-blended by xmm15; xmm15=xorps 0 @0x140748276 in the second half, and in the
 *    first half xmm15 rebuilt @0x140748136 (xmm12*xmm9 + [r15+0xa98] + xmm10*xmm9) where
 *    xmm9=movsd [rbp+0x20] @0x140747821 (cf. const path xmm9=10.0 [0x140bb4ad4] @0x140747293 --
 *    which branch feeds the listener half is NOT resolved this session; do not merge).
 *    Both vecs normalized in place via 0x140175690 (vec3_normalize_in_place, H-owned:
 *    len<=0 -> (1,0,0) fallback @0x140175707-13; sqrt guard @0x1401756da-e2) @0x1407483ed/fa.
 *    Then x/z negated (signmask [0x140bb6380]=0x80000000, pefile -0.0 bits) into the 6-float
 *    array [rbp+0x7d0..0x7e4] @0x14074840f-459: at=[-x,+y,-z] of vec1, up=[-x,+y,-z] of vec2.
 *    alListenerfv(ecx=0x100f, rdx=&[rbp+0x7d0]) @0x140748482 -- also UNCONDITIONAL.
 *  - ticket-lock: rbx=lea [r12+0x848] @0x140748362 (r12=[rbp-0x8]); acquire 0x14095e8d0
 *    @0x14074837a, ticket++ [rbx+0x9c] @0x14074838b-94, wait serving [rbx+0x98] via
 *    0x14095ec38 @0x1407483a9. RELEASE 0x14095e8f4 @0x1407483c1 -- i.e. normalize + listener
 *    writes run AFTER release (lock NOT held across the AL writes; the re-acquire @0x140748494
 *    / inc [rbx+0x98] @0x1407484a5 / signal @0x1407484af is the post-block serving++ handshake,
 *    same idiom as ac120/a610). No dirty-check on pos or orientation: a static camera re-pays
 *    2 normalize calls + 2 listener AL calls + 6 sign-flip stores per step, inside the sim step
 *    (per-step, not per-render-frame -- caller cadence is G/A-owned).
 *  - menu: whole-text census for ecx=0x1004 (AL_POSITION) / 0x100f (AL_ORIENTATION) immediates
 *    in menu range 0x14083a000-83f500 = ZERO hits (session128 scan). No menu listener reset
 *    found by immediate -- do NOT claim "menu never resets listener" beyond this scan
 *    (a computed-immediate or indirect path was not censused).
 * IAT census (session127_out §A, whole .text): all 32 OpenAL64 imports have >=1 site;
 * counts: alGetError 128, alSourcei 36, alSourcef 29, alSourceStop 19, alGetSourcei 10,
 * alSource3i 8, alDeleteBuffers 7, alSource3f 6, alAuxiliaryEffectSloti 4, alSourcePlay 4,
 * alSourceQueueBuffers 4 (3x in aa310/ab5e0 + 1), alGenSources 4, alDeleteSources 4,
 * alBufferData 3 (a9550 x2 + a9890), alDistanceModel 2, alFilterf 2 (ad80/af80),
 * alGenBuffers 2, alSourceUnqueueBuffers 2, listener 1+1, alEffectf 1 (abaf0 @0x1401abb12),
 * alEffecti 1 (aba70 @0x1401abaa1), alFilteri 1 (abbd0 @0x1401abed2, type 0x8001),
 * alGenEffects 1, alGenFilters 1, alGenAuxiliaryEffectSlots 1, alcGetIntegerv 1
 * (@0x1401abcdf, param 0x20003, n=[r12-3], out seeded r13d @0x1401abcc8),
 * alcOpenDevice/CreateContext/DestroyContext/CloseDevice 1 each, alcMakeContextCurrent 2.
 * alSource3i sites: 3x 0x20006 sends-off (289870-family/289a10/289bb0 @0x1402899a3/b38/d4b),
 * 2x a610 loop sends (@0x14028a72f/89b), a2b0 @0x14028a38a, ad80 @0x14028af14 (aux0),
 * af80 @0x14028b056 (aux+filter) -- all param 0x20006 (AL_AUXILIARY_SEND_FILTER) with
 * slot/filter in r8/stack; no new sends.
 * See PROGRESS-D session127 fix #112 (listener dirty-check, verify-first).
 */

/* session129 (2026-12-09): voice-channel lifetime + device-teardown completeness (NEW angle: removal path).
 * aa200 creator re-dumped raw (0x1401aa200..310): alloc 0x70 chan zero-inits
 * {[chan+0]=0,[+8]=0,[+0x10]=0,[chan+0x18]=0,[+0x20]=0,[+0x28]=0,[+0x30..48]=0,
 * [+0x50]=0x41700000 (qword bits = 15000.0f f32 pair),[+0x58]=0,[+0x60]=0,[+0x64]=0,[+0x68]=0};
 * 0x10 holder {chan, dword+8=0}; insert holder via 0x1408eca40(rcx=holder@rdx-chain) x2
 * (mgr first @0x1401aa296, then after ring push re-publish [mgr]=holder @0x1401aa2f8);
 * ring push on mgr+0x100: idx=(base+count)%mod div @0x1401aa2d9 stride8 (grow 0x1408e2260).
 * NOTE: holder+0x8 is the removal STATE (aa310 cmp ==1 @0x1401aa3a0) and stays 0 at birth.
 * aa310 removal arm (head @0x1401aa357 rsi=mgr, rbx=mgr+0x100): ring scan over
 * [mgr+0x110] count (div @0x1401aa38d); gate holder!=0 && dword[holder+8]==1;
 * drain [chan+0x30] via 0x1408d8ad0(mgr+0x58) @0x1401aa3ba, drain chan+0x00-ring
 * (0x1a9a10 per-entry @0x1401aa3e2-400) + clear 0x1408d8d70 @0x1401aa405, drain
 * chan+0x18-ring same @0x1401aa420-445, holder released 0x1408eca40(&slot) @0x1401aa462,
 * shift-remove @0x1401aa480-b6 (2 divs/step), shrink-guard 0x1408e2260 @0x1401aa4e3.
 * Writer census: dword [reg+0x8]=1 stores in 0x1401a9-0x1401ae = ZERO (only the cmp
 * @0x1401aa3a0 matches) -- removal state appears never set (scoped: whole-text
 * cmp [reg+0x8],1 = 448 hits dominated by 0x13 tag checks; load-form writers not censused).
 * 8d8d70 (ring clear): per-entry free via 0x1408d9470 + 0x14095c65c(8B) @0x1408d8dae-bb,
 * tail frees arr via 0x1409b6ac0 and zeroes {arr,mod,count} @0x1408d8dd0-dc (or base only
 * when mod==0 @0x1408d8de1) -- removal-arm drains are CLEAN, not leaks.
 * device-teardown 0x1401abf80 (entry after pad @0x1401abf7f): ticket-lock acquire/release,
 * 24x alDeleteSources+alGetError (mgr+0x18 x24 stride0x28, mgr+0x3e0 x1, mgr+0x428 x2,
 * mgr+0x480 x4) @0x1401ac010-09c, alcMakeContextCurrent(0)/DestroyContext([mgr+8])/
 * CloseDevice([mgr]) @0x1401ac0a0-b3, serving++ handshake. NO voice-hash free, NO ring
 * free, NO pool-float zeroing (mgr struct left holding pointers after CloseDevice).
 * Census: 0 direct callers, 0 abs-ptr hits in the exe image. Do NOT claim the fn is
 * dead -- computed/indirect reachability not isolated. Voice leak on a mid-game
 * teardown-reinit cycle only; not a steady-state leak (aa200 append-only otherwise).
 * See PROGRESS-D session129 fix #113.
 */

/* session130 (2026-12-09 18:31 UTC): voice lifetime load-form census + teardown reachability.
   Holder+0x8 is a refcount (dec @0x1408eca6b/73, inc on assign), NOT a removal flag:
   aa310's cmp [holder+8],1 @0x1401aa3a0 tests refcount==1 (sole remaining ref = mgr
   itself has released / about to). Writers of value 1 to a holder+8: NONE in audio
   ranges (64 stores all other fields); whole-text imm1 = 510 other-struct sites.
   Holder lifecycle: aa200 create {chan,0} -> refcount 1 via assign incs; player
   release (0x1408eca40 with null) decs to 1 -> aa310 cleanup arm fires. So the arm
   IS reachable in principle (last-ref), trigger = player-holder release, not a
   state store. Teardown 0x1401abf80 reached only via app-cleanup tail jmp @0x14089c61a
   (WinMain exit @0x14089c3a9); deletes sources + destroys context, frees NO voice
   rings/holders -- leak on shutdown only (process exit follows immediately:
   @0x14089c3b3 cleanup + CRT exit @0x14089c3c4-3c9), so no reinit-cycle leak exists
   on the found path. Fix #113 refined accordingly. */

/* session136 (2026-12-09 18:34 UTC): voice-disconnect release path / player object.
   Player object (0xc0, alloc in lookup 0x14023fa20 @0x14023fa94-99, ctor 0x14023f880):
     +0x78 voice-channel holder field (eca40 assign/release; aa200/ac6a0 create writes it,
           0x14023fe40/0x140242000 release it with NULL -> dec refcount -> aa310 arm @0x1401aa3a0
           tests refcount==1 -> drain both voice rings + holder free + shift-remove).
     +0x80 word player id (lookup/removal key), +0x88 ptr (freed + zeroed @0x14023fead/ebe,
           @0x14024200d-20), +0x90 ptr (zeroed @0x14023febe/@0x140242020 before sized-free 0xc0
           @0x14023fed5-dd / bulk destroy 0x140241ed0 frees [+0x108..0x110] ring, +0xf0/+0xd8
           sub-objects, strings +0xc0/+0xa8/+0x90/+0x50/+0x30/+0x18/+0x0 -- holder +0x78 itself
           NOT freed by destroy, freed by release fns only).
   Release entry points (all proven entries, int3-pad precedents):
     0x14023fe40 audio_player_remove_by_id (ring scan by word id, sole caller mega
       @0x14086021f case @0x140860206 after 0x1406944a0, edx=word[event+0x10]).
     0x140242000 audio_player_object_release (single-object, 0 direct callers, 2 jmp sources
       @0x1409f4537/@0x140a8f257 = vtable/computed discharge).
     0x140241ed0 audio_player_object_destroy (bulk teardown; caller @0x14023eb88 + 2 jmps).
     0x14023f040 audio_player_registry_refresh (NOT a voice release: ticket-locked snapshot
       refresh @[rcx+0x140]+0x268, 3 callers incl. menu v40 @0x14083e4ed / light tick
       @0x14086d01e; zero [.+0x78]/eca40 refs in body).
   Fix #113 CLOSED: disconnect releases player+0x78 -> refcount 1 -> aa310 arm drains.
   No setter missing; no pool-leak on leave. See PROGRESS-D session136.
 */

/* session145/148 (2026-12-09 18:46 UTC): stream history-ring lifecycle.
   History vec (chan+0x00 {arr,mod+0x08,base+0x0c,count+0x10}, 0x10 entries
   {u32 tile_idx+0x00, u32 pad+0x04, holder*+0x08}) is a BOUNDED CACHE:
   - create append (ab5e0 @0x1401ab7b5-87b): grow max(2*mod,0x20) on full,
     idx=((base-1)+count)%mod, entry holder slot ZEROED @0x1401ab80e (overwrite
     without release -- safe only because refill eviction already removed the
     occupant; on a fresh channel count<mod so no occupant).
   - refill eviction (aa310 @0x1401ab010-134): find entry by tile-id
     ([entry+0x00]==r13d @0x1401ab06f), a9a10 release @0x1401ab088, shift-compact
     (movups 16B @0x1401ab0e8-ed), count--, shrink-to-half grow @0x1401ab12f
     (mod>0x20 && count<mod/2) or free-all @0x1401ab110 when count==0.
     0x1408d9470 @0x1401ab0ac after a9a10 is a safe no-op (field zeroed).
   - history-skip: refill scan @0x1401ab1f0-20d compares [entry+0x00] vs new
     tile idx, je @0x1401ab202 jumps to queue path (no re-decode when cached).
   Net: no unbounded growth; the session92 refill cost is one decode per
   cache-miss tile boundary, not per frame. 0x1408e14a0 grow body session145. */

/* session149 (2026-12-09): sfx descriptor pair (per-locale/environment looping sfx).
   Loader 0x14028f850 fills audio_sfx_loop_descriptor (0x60); loader 0x14028fa80 fills
   audio_sfx_full_descriptor (0x20 header) and nests the 0x60 via cfg-deserializer
   0x1408fdac0 (embed offset unpinned -- the +0x20 stack arg at @0x14028fb91 is the
   likely nested-descriptor pointer). Fields below are loader-proven; playback-side
   readers of the filenames/floats are the next-step target (cf. PROGRESS-D session149 (b)). */
typedef struct audio_sfx_loop_descriptor {
    /* +0x00 */ void *filename_start;      /* mm_string ptr (len at +0x08) -- sfx_filename_start @0x140b5b5b8 */
    /* +0x08 */ uint32_t filename_start_len;
    /* +0x0c */ uint32_t pad0c;
    /* +0x10 */ void *pad10;               /* unwritten by loader @0x14028f850 (stride gap to +0x18) */
    /* +0x18 */ void *filename_loop;       /* mm_string ptr (len at +0x20) -- sfx_filename_loop @0x140b5b5e8 */
    /* +0x20 */ uint32_t filename_loop_len;
    /* +0x24 */ uint32_t pad24;
    /* +0x28 */ void *pad28;
    /* +0x30 */ void *filename_end;        /* mm_string ptr (len at +0x38) -- sfx_filename_end @0x140b5b5d0 */
    /* +0x38 */ uint32_t filename_end_len;
    /* +0x3c */ uint32_t pad3c;
    /* +0x40 */ void *pad40;
    /* +0x48 */ float sfx_gain;                          /* sfx_gain dflt 1.0f */
    /* +0x4c */ float loop_start_time;                   /* sfx_loop_start_time dflt 0.75f */
    /* +0x50 */ float loop_blend_duration;               /* sfx_loop_blend_duration dflt 10.0f */
    /* +0x54 */ float volume_fade_speed;                 /* sfx_volume_fade_speed dflt 1.0f */
    /* +0x58 */ float pitch_fade_speed;                  /* sfx_pitch_fade_speed dflt 1.0f */
    /* +0x5c */ uint32_t pad5c;
} audio_sfx_loop_descriptor;

typedef struct audio_sfx_full_descriptor {
    /* +0x00 */ void *sfx_name;              /* mm_string ptr (len at +0x08) -- sfx_name @0x140b5b790 */
    /* +0x08 */ uint32_t sfx_name_len;
    /* +0x0c */ uint32_t pad0c;
    /* +0x10 */ float range_inner;          /* sfx_range_inner dflt 1.0f */
    /* +0x14 */ float range_outer;          /* sfx_range_outer dflt 10.0f */
    /* +0x18 */ float priority;             /* sfx_priority dflt 0.5f */
    /* +0x1c */ uint8_t underwater_affected;/* sfx_is_underwater_affected dflt 1 */
    /* +0x1d */ uint8_t pad1d[3];
    /* +0x20 */ void *nested_loop_descriptor; /* presumed: passed to 0x1408fdac0 @0x14028fb91 -- UNPINNED, do not rely */
} audio_sfx_full_descriptor;

/* Updater 0x14028f0b0 holder-chain fields (proven by @0x14028f131/3c2/42c/f5de):
   holder = [[rcx+0x50]] (rcx = updater arg1); active counter ulong at holder+0x2fa8
   (same +0x2fa8 as session23 env stop/start); crossfade inputs float[holder+0x28]
   (outer?), [holder+0x2c] (cur), [holder+0x30] (inner?); per-slot (stride 0x60 from
   holder+0x68) float at slot+0x10 (base gain) and flag bytes slot+0x14/+0x15
   (pair-read selecting id 0x32 vs caller esi @0x14028f5e5-ec); slot cached gain is
   [holder+0x58]->+0x10 (written unconditionally). Library entry (bulk registry,
   assign 0x140289030): {mm_string @+0x00, dword @+0x08 copied verbatim, holder* @+0x10}. */

/* session154/155 (2026-12-09 18:53 UTC): sfx updater string consumers + descriptor playback negative.
   0x1401e0ee0 mm_string_set_if_different(dst,ctx,src): dst fields +0x78 char*, +0x80 len dword,
   +0x30 label obj (0x1401ba790 refresh). Early-out when len equal AND memcmp(0x1409a1850) equal --
   so the per-frame string builds in 0x14028f0b0/0x14028cb40 are ALREADY dirty-gated at the
   destination; the caller-side alloc/free churn is the only waste (fix #117 refined, below).
   0x14028f0b0 label = "g: <active_count> / <slot15>" where active=[holder_obj+0x2fa8] ulong @0x14028f131
   formatted "%u"@0x140b915f8 (0x14028f14f), slot const 15 (0xf) @0x14028f245; keys passed as
   (rcx=[holder+0x60], rdx=arg2, r8=built_string) @0x14028f2b5-b9.
   0x14028cb40 label = "<idx>: <stem>" (idx "%u" @0x14028cc3f, ": " @0x140ae78c8 @0x14028cc7c,
   stem from 0x14028cf80 basename-minus-ext); empty arm = "<idx>: empty" @0x14028ce94.
   Both updaters: sole caller each = mega 0x1407aec00 (game virtual_48 @0x14084d746) @0x1407af23c/f24f,
   rcx=[rdi+0x2308]/[rdi+0x2310], rdx=&[rdi+0x1b70]; ZERO direct OpenAL calls in either body
   (call census session155: f0b0 gains = 14x 0x1401e0f70 only; cb40 = string helpers + 2x 0x1401e0f70).
   Descriptor filenames (sfx_filename_start/loop/end @+0x00/0x18/0x30 of the 0x60 loop desc) have
   NO reader in either updater body (dumps session154/155) and NO other consumer found this
   session -- playback of sfx descriptors, if any, is via an unisolated path (fix #118 premise
   stands as load-only evidence; do not claim the descriptors are dead -- computed dispatch not
   excluded). Full-descriptor embed: 0x38-stride entry in "sfx_datas" ring (0x140903730), full
   header (name/ranges/priority/underwater) at entry+0x00..0x1c, nested 0x60 loop descriptor
   reached via cfg-deserializer 0x1408fdac0 ("sfx_layers"@0x140b5b808/"sfx_layer"@0x140b5b818);
   exact embed offset inside 0x38 still unpinned (entry+0x20 stack arg @0x14028fb91 presumed). */

/* --- session156: mood chain re-verification (fix #30 byte pin + address correction) --- */
/* Lua setAudioMood(p, mood) 0x1405a6790: [ev+0x10]=r13d UNCLAMPED @0x1405a694a, [ev+8]=0xaf.
   Receiver case 175 @0x14086063c: clamp [0,4] unsigned via 0x1408f6920, then
   [music_mgr+0xa0]=clamped @0x140860657, [music_mgr+0x84]=edi @0x140860664.
   mood==0 -> 0x140289280 je 0x140289542 (r8d=5, xmm3=15.0f [0x140bb4b24]) -> 0x1402895e0.
   2895e0 preamble stores before copy: [mgr+0x4c]=5, [mgr+0x60]=0 @0x140289621,
   byte[mgr+0x58]=1 (if clear), [mgr+0x5c]=0 @0x140289650.
   Theme entry for id: ptr [mgr+id*0x10+8], len [mgr+id*0x10+0x10] (stride 0x10,
   entries main/space/low/mid/high at +0x08/+0x18/+0x28/+0x38 from 0x140289090).
   id=5: len=[mgr+0x60]=0 (copy 1 byte), ptr=qword[mgr+0x58]=0x1 deterministically
   (pad +0x59..5b zero-fill-tail global; +0x5c/+0x60 zeroed) -> memcpy @0x140289720 faults.
   Fade consts (pefile): 15.0f [0x140bb4b24], 30.0f [0x140bb4b98], 5.0f [0x140bb4960],
   10.0f [0x140bb4ad4]. */

/* --- session157: device-init failure contract (fix #80 reframed) --- */
/* Exe 0x1401abbd0: alcOpenDevice(NULL) @0x1401abc79 -> [mgr+0] @0x1401abc7f
   UNTESTED; alcCreateContext([mgr+0],{0x20003,4,0}) @0x1401abca8 -> [mgr+0x8]
   @0x1401abcae UNTESTED; alcMakeContextCurrent @0x1401abcbc ignored;
   alcGetIntegerv(dev,0x20003,&n,1) @0x1401abcdf DISCARDED.
   alc* call sites binary-wide: open=1, create=1, makeCurrent=2
   (init @0x1401abcbc + teardown @0x1401ac0a0). No retry, no log, no
   failure exit -- init runs to ret @0x1401abf65 unconditionally.
   Downstream exe: NO source-id==0 guard anywhere (ac120 poll gate is the
   active byte @0x1401ac1f5 only; ac300/a9aa0 pass [slot+0] raw).
   OpenAL64.dll = OpenAL Soft (base 0x180000000); verified NULL/no-context
   behavior (objdump session158/160):
     alcMakeContextCurrent(NULL): test rcx @0x18001cdba -> tail 0x18001ce60
       clears TLS current, returns AL_TRUE (mov al,1 @0x18001cee9).
     alGenSources/alGenBuffers no-context (TLS fetch 0x1800237a0 -> NULL):
       jmp epilogue ret (0x180016420 / 0x180008754) -- out array UNWRITTEN
       (exe slots keep ctor 0).
     alcCreateContext(NULL dev): lookup 0x1800263e0 @0x18001c798 -> NULL ->
       0x18001cc67, err 0xa001 (ALC_INVALID_DEVICE) xchg'd @0x18001ccd7,
       returns NULL (xor eax @0x18001cd0c).
     alcGetIntegerv(NULL dev): err 0xa004 @0x18001ea39, out untouched.
     alSourcePlayv: no-context jmp 0x1800189a4 @0x18001855f; id 0 handle
       miss (dec/shr6/bt @0x180018635-69) silently skipped.
   => failed init = silent no-audio, no crash (errors flushed by exe's own
   discarded alGetError). fix #80 reframed: (a) use alcGetIntegerv result
   to size EFX (real minor bug), (b) early-out+log (diagnosability only). */

/* --- session163: decoder/upload contract (fixes #87/#88/#103/#122) ---
   Wrapper obj (0x14, zero-init a9940 @0x1401a9973-7c): [0]=buffer id (alGenBuffers),
   [4]=frames, [8]=freq, [0xc]=size bytes, [0x10]=valid byte.
   cb460 (ogg): rcx=data, edx=offset, r8=&ch_out, r9=&rate_out, stack pcm_out.
     ret eax = frames @0x1400cb62a | -1 @0x1400cb687 | -2 @0x1400cb676.
     ch_out/rate_out written only @0x1400cb574/57e (post header-init 0x1400c7730).
   a9550 OGG arm: size = ch*frames*2 @0x1401a9677 UNCHECKED (frames<0 => huge size);
     fmt: ch1 MONO16 frames=size>>1, ch2 STEREO16 frames=size>>2, ch>2 MONO16 label
     + stale frames @0x1401a96c7; freq = eax[[rbp+0x67]] @0x1401a9686 (slot never
     stored in a9550 body; stale-stack unless cb460 reached @cb57e).
   193960 WAV arm: out struct {ptr+0, size+8, ch+0xc, rate+0x10} in a9550 frame at
     [rbp+0x17..0x27]; gates format==1, ch in {1,2}, rate [22050,49050], bits==16;
     ret al 0 ok / 1 fail -- a9550 ignores it @0x1401a97b2; ch slot [rbp+0x23] not
     zero-init (only size/freq zeroed @0x1401a9768/6c) => fail => freq 0, size 0,
     ch garbage, alBufferData still called, valid=1 @0x1401a9817.
   27e6e0 raw arm: cb460 @0x14027e7f9 unchecked imul @0x14027e808; ch slot
     [rsp+0xa0] aliases wrapper ptr @0x14027e79a; a9890 MONO16 unconditional.
   a9890: frames=size>>1 @0x1401a98d0, MONO16 @0x1401a98dc, freq=r9d @0x1401a98e5.
   rom/audio census (session163): 881 .ogg, 5 .xml, 1 .txt, 0 .wav. */

/* --- session164-167: 0x140183600 mode table (closes session163 step (c)) ---
   183600(lock=rcx, mode=dl, rdx=path_str, r8=out_bytes, r9) ret al: 0=ok,1=fail (all 13
   callers `test al,al; jne fail`). Jump table @0x1401838c0 (pefile, base 0x140000000):
   [0]=[1]=[5]->0x1401836d5, [2]=[3]->0x14018376d (byte-identical arm bodies: 17b550 tmp
   init, 182dd0 resolve, 182d10 fread, free path, ticket tail), [4]->0x1401837e4.
   mode>5 -> 0x140183831 ret al=1; [path+8]==0 @0x140183680 -> ret al=1 (empty path).
   mode4 -> clears [out]=0,[out+8]=0 @0x14018381c-829, ret al=0 (no observed caller passes 4).
   Lock: 95e8d0 acquire (95e6d0 core: [lock] state, [0x48] owner tid, [0x4c] recursion);
   seq gate [lock+0x9c]++ entry @0x140183652, spin while !=[lock+0x98] via 95ec38
   @0x140183660-672; [lock+0x98]++ on every exit (5 sites). Success tails clear the
   consumed path struct ([rdi]=free @0x140183753-760, [rdi+8]=0).
   182dd0(mode=cl, path=rdx, out=r8): m0->"system/"@0x140b85160; m1->"rom/"@0x140b85140;
   m2/m3->identity copy @0x1401830e0; m5->"rom/" + 182900 mount search (div step+8
   @0x140182f40, fopen tries @0x140183061-078) else default; m>=6->17bcd0(out,tmp,
   "\\"@0x140ae3210,"/"@0x140b851a4) @0x1401832d1. Out {ptr+0,len+8}.
   182d10(path=rcx, out=rdx): fopen "rb"@0x140ae21a8 @0x140182d24; NULL->al=1 @0x140182db8;
   else size+alloc+fread->out{ptr,size+8}, ret al=0 @0x140182dab. Callers=2 (183600 only).
   Audio flag census (session166): a9940 callers=22: imm5 x20 (incl. create @0x1401ab87b),
   imm1 x1 @0x140839bd3, variable byte [rdi+0x3c] x1 @0x1401ab2a6-2b5. 183600 direct
   sites=13: imm5 x7, imm3 x2 (menu @0x14083be5e/c061), variable x4 (a9550 r15b, 193960 bl,
   +2 internal). Mode does NOT change the al contract -> fixes #87/#88/#122 premises
   unchanged (session163). Modes here are FILE-source kinds, not cache tiers. */


/* --- session169-171: aa090 upstream voice PCM producer (closes session164 step (c)) ---
   Receiver (dispatcher mega 0x14085f6a0 voice case @0x14085fd05):
   holder {ptr+0,len+8} @[rbp-0x10]: 17b360(cap 0x5000) @0x14085fd15 (rdi=0);
   SteamInternal_ContextInit (IAT 0x140a97be8) ctx 0x140cc56c8 @0x14085fd24;
   DecompressVoice slot [rax+0x58] @0x14085fd30/5b (A thunk @0x13b401840):
   rcx=this, rdx=[ev+0x10], r8d=[ev+0x18], r9=holder ptr, [rsp+0x20]=cap,
   [rsp+0x28]=&outlen[rbp-0x40], [rsp+0x30]=[ev+0x30] rate (6th stack arg, as-shipped).
   ret==4 -> grow 17b360(required) @0x14085fd6a retry loop (no iter cap);
   ret!=0 -> free 17b360(0) @0x140860175. Own-voice skip @0x14085fe38-61 BEFORE pass1.
   DSP in-place on holder ptr: pass1 clamp(int16<<2) @0x14085fe80-a6 count=outlen/2;
   pass2 (byte+0x64==1): gain*1.5@0x140bb44b0, rand 0x1409b379c + idiv edi
   (2*(int16)(x*1920+128)) @0x14085ffac, noise 0x1401e74e0 @0x14085ffcc per sample.
   Upload under [app+0x848] ticket (0x140174f30 @0x140860026 / 0x140174fb0 @0x14086015b):
   aa1b0 @0x1408600b6 -> aa090(rdx=&holder deref [r14] @0x1401aa150) @0x1408600cb
   -> aa180 @0x14086011c -> [chan+0x50]=[ev+0x38] @0x140860138 -> aa070 @0x14086014d.
   17b360(holder,cap): cap==cur ret; free old; cap!=0 alloc align16 {ptr,cap}; cap0=free.
   Sender: capture in 0x14084d380 (Start +0x38 @0x14084d78d, poll Available +0x48
   @0x14084d949, GetVoice +0x50 dl=1 @0x14084da45 into TLS buf @0x140d06770/78,
   rate +0x60 @0x14084da5b -> elem+0x20); relay creator 0x14022bbe0 x3
   @0x1408567a0/a84c/8ea (rcx=[r13+0x108]+0x18, rdx=&pkt+0x10, r8d=[pkt+0x20] rate,
   r9d=word[speaker+0x10]). No OpenAL capture anywhere; Steam owns codec.
   Variable a9940 flag @0x1401ab2a6 = aa310 refill descriptor byte [rdi+0x3c], NOT voice. */

/* session173-176 additions (2026-12-09 19:2x UTC): 0x140182900 mount-table selection --
   getter 0x140182900 (TLS guard dword 0x140d00714, gs:0x58 slot4; inits ring
   {arr=0x140cfed30, mod=0x140cfed38, base=0x140cfed3c, count=0x140cfed40}; atexit
   0x140a95940->0x1408db930 clear; ret &ring @0x140182964) + inserter 0x140182970
   (dedup by len+memcmp 0x1409a1850, grow max(2*mod,0x20) via 0x1408e14a0,
   append (base+count-1)%mod; callers=4 @0x140297f74/0x140600d98/f3c/0x140846cb1).
   Mode5 probe (182dd0 @0x140182e30): out="rom/"+path @0x140182ed; idx0=count
   @0x140182f1d jbe->1832d1 if 0; loop r15d=0..count-1: entry=((base+idx0)%mod)
   div [ring+8] @0x140182f38-40, cand=entry_str+"/"+path @0x140182f6c/fb9/fcc,
   fopen(cand,"rb" 0x140ae21a8) 0x1409afcac @0x14018306b, fclose 0x1409b0454,
   HIT copies cand->out @0x140183085-a1 but LOOP CONTINUES (next idx @0x1401830c0
   inc r15d, cmp vs count @0x1401830c8, jb @0x1401830d5) -- LAST hit wins, no early
   exit; exhausted->1832d1 shared tail (mm_string_replace_all 0x14017bcd0
   rcx=out,rdx=&tmp,r8="\\" 0x140ae3210,r9="/" 0x140b851a4 @0x1401832e6; 17bcd0 =
   find/replace-all of --from in --in with --to, 32 callers).
   Fix #126: 182dd0 mode5 fopen-probe loop -- hoist/early-exit vs last-hit-wins
   semantics (human call; bundle with fix #84/#85 preload path). */

/* session177 addition (2026-12-09 19:3x UTC): fix #75 absolute-read audit --
   whole-text absolute-operand census (objdump 'ds:0x...' + '[0x...]') = 91
   hits, of which 8 have address <0x100000: ds:0x48 x3 (@0x1402914a4,
   @0x1402915c7, @0x14050b13e -- null-holder fallbacks of form
   'mov r8d,[rax+0x48] else mov r8d,ds:0x48; rdx=rsi/r15', followed by
   [rdx+0x4c] reads), ds:0x4c x1 (@0x1403c2007, twin of the 0x48 shape:
   'mov r8d,[rdx+0x4c] else ds:0x4c; then [rdx+0x48]'), ds:0x1288 x1
   (@0x140528a84 cmp BYTE,0 then lea [rax+0x1290] -- rax-based, suggests
   dropped-base), ds:0x8 x1 (@0x14059ba5c movss xmm0,ds:0x8 -- unconditional,
   likely dropped rip-base), ds:0x8c x1 (@0x140648db4 movss xmm2,ds:0x8c --
   fallback of '[rax+0x8c]' else-branch, then [rax+0x88] read),
   ds:0x28c x1 (@0x1405ec199 ebd20, fix #75). All 8 share the shape
   register-relative fast path with an absolute fallback/default read at
   the same displacement -- consistent with a dropped base register
   (compiler/merge artifact) rather than 8 independent intentional
   low-address reads. Sibling fallback in same ebd20 block:
   @0x1405ec1c5 xor eax,eax (protected, +0x131). game+0xbbaa8 field:
   exactly 2 [reg+0xbbaa8] refs whole-text (stores @0x1405ec190/1a0), no
   displacement reader found (computed-base readers not excluded). */

/* session178-184 (2026-12-09): session177 absolute-operand census reachability
   audit CLOSED for all 7 siblings (method: objdump windows + .pdata
   RUNTIME_FUNCTION lookup via pefile + abs-ptr .rdata scan + register-write
   census; scratch session178.py..session184_out.txt in worker-D/).
   Completeness: 91 absolute hits total, exactly 8 below image base (same 8).
   .pdata containing fns (authoritative entries, supersede naive ret-scan):
     A1/A2 ds:0x48 -> 0x1402911f0..0x140291a0e (2078b, sole caller @0x1402b6418)
     B  ds:0x4c   -> 0x1403c1e80..0x1403c484d (10701b; 0 direct callers;
                       sole .rdata abs-ptr @0x140b900d0 vtable-shaped)
     C  ds:0x48#3 -> chunk 0x14050afbd..0x14050b1cd (528b) in fn 0x14050aae0
                       (sole caller @0x140535f9c; chunk has 0 callers/jumps)
     D  ds:0x1288 -> 0x1405275e0..0x1405297d7 (8695b; sole caller @0x1405eeb01)
     E  ds:0x8    -> 0x14059a5f0..0x14059bc98 (5800b; sole caller @0x140597944;
                       block @0x14059ba0c reached by je @0x14059b7f7)
     F  ds:0x8c   -> 0x140648c60..0x140649034 (980b; entry bytes c48..c5f are
                       jump-table DATA -- ret-scan 0x140648c48 is WRONG;
                       callers @0x14081f8e9 call + @0x14081f926 tail-jmp)
   Fallback-object provenance (the fix-relevant datum):
     A1 (state==3, holder [rdi+0x20]==0 je @0x140291496): rdx=rsi;
        xor esi,esi @0x1402912d3 is the ONLY rsi write in fn => rdx==0.
        After ds:0x48 @0x1402914a4: [rdx+0x4c] @0x1402914ba GUARANTEED null.
     A2 (state==1, holder [rdi]==0 je @0x1402915b9): same rsi==0;
        [rdx+0x4c] @0x1402915de GUARANTEED null after ds:0x48 @0x1402915c7.
     B  (holder [rsi]==0 je @0x1403c1ff9): rdx=r14;
        xor r14d,r14d @0x1403c1f23 ONLY r14 write entry..site => rdx==0.
        After ds:0x4c @0x1403c2007: [rdx+0x48] @0x1403c200f GUARANTEED null.
        (B's later rax=r14 sites @0x1403c2106/2153 are value stores, safe.)
     C  (holder [rsi+0xdb0]==0 je @0x14050b133): rdx=r15; r15 has NO write
        in chunk before site (only restore @0x14050b1b9) => live-in, NO zero
        proof. Next op cmp r8d,[rdx+0x4c] @0x14050b149. CLASS: unresolved.
     D  (rax=[rsi+0x120]; [rsi+0xe8]==0 je->@0x140528a7f; test rax je skip
        @0x140528a82): cmp BYTE ds:0x1288,0 @0x140528a84 with rax PROVABLY
        NON-NULL; else-arm only leas [rax+0x1290]/[rax+0xbb0] (no deref).
        Absolute compare is FIRST/ONLY fault on that edge. Twin precedent:
        [rsi]==0 -> je @0x140529712 skip (no deref) in same fn.
     E  (block @0x14059ba0c: rax=[rbx+0xd0]; test je @0x14059ba0c skip;
        reads [rax+0x78/80/88] @0x14059ba15-33 BEFORE ds:0x8 @0x14059ba5c):
        rax PROVABLY NON-NULL on block edge; absolute read is first fault.
        Note: call 0x140175690 @0x14059ba57 result discarded (dead-call
        candidate, not pursued -- owner lane).
     F  (mode esi=[rsp+0x80]; cmp 5 ja @0x140648d0e -> ds:0x8c @0x140648db4):
        reachable ONLY esi>5; afterwards rax=rdi=0 (edi zeroed @0x140648c88,
        only write) and [rax+0x88] @0x140648dd2 faults AFTER the absolute
        read. esi<=5 arms read [rax+0x8c] via holders [rbx+0xb8..0xe0].
        Mode>5 caller reachability unproven (likely dead default).
   Ratio-guard shape (A/B): numerator (int)[obj+0x48 or 0x4c], denominator
   (int)[obj+0x4c or 0x48], divss, comiss vs 1.0/300-class const -- same
   holder-ratio idiom as ebd20's sibling checks; the null-holder edge is a
   structural property of the idiom, not 3 independent typos (session177
   already recorded the pattern-level shape).
   Recorded so future workers do not re-audit: fixes #128 (A1+A2+B
   guaranteed-null group) and #129 (C/D/E/F owner-lane note) supersede
   session177's "reachability NOT audited" placeholder. ebd20 #75 remains
   the only site with a proposed one-insn patch (dynamic gate stands). */

/* --- session185 (2026-12-09 19:40 UTC): alGetSourcei seeding contract + c1b0 dead poll --- */
/* IAT alGetSourcei=0x140a97768 (10 sites), alGenBuffers=0x140a97820 (2 sites),
   alGenSources=0x140a977c0 (4 sites, all abbd0 init). Dll contract (pefile
   alGetSourcei @0x180017300): no-context -> jmp epilogue @0x18001733b (out
   UNWRITTEN); invalid source -> miss @0x180017392 (out unwritten); valid ->
   helper write @0x1800173e3. So exe seed == value on every failure path.
   Poll seeds (all proven 0): a9c40 [rsp+0x90] @0x1401a9f50 (cmp 0x1012
   @0x1401a9f67); aa310 drain [rsp+0x30]=r13d @0x1401aa794 (r13d=0 xor
   @0x1401aa35a; cmp vs buffer id @0x1401aa7f8, je exit-drain); aa310 refill
   [rsp+0x34]/[rsp+0x38]=r13d @0x1401aaf7c/9f (cmp 0 jle skip @0x1401aafbd);
   aa310 finishes [rbp+0x67]=r13d @0x1401ab4d5/545 (cmp 0x1012 @0x1401ab4f1/561);
   ac120 [rsp+0x70]=r15d @0x1401ac1fa (r15d=0 xor @0x1401ac143; cmp 0x1012
   @0x1401ac218); 2895e0 [rsp+0xe0]=r12d @0x1402896b1 (r12d=0 xor
   @0x14028961e; add esi,[rsp+0xe0] @0x1402896d4); ded20 [rsp+0x60]=0
   @0x1402deda8 (sete on cmp 0x1012 @0x1402dedc8-d0). 9/10 fail-safe.
   EXCEPTION c1b0 @0x14028c319: [rsp+0x68]=ebp @0x14028c309 (ebp=0 xor
   @0x14028c226), lea @0x14028c30d, call + alGetError @0x14028c31f -- slot
   NEVER read after (whole-fn census: 2 refs total). Dead read, fix #130.
   Gens are seed-free but birth-zeroed: alGenSources out = slot+0 dword
   (poolA @0x1401abd18/34, poolB @0x1401abd82/9a, poolC @0x1401abdc8/e3,
   poolD @0x1401abe38/54 -- ctor-zero per prior record, NOT re-dumped here);
   alGenBuffers out = wrapper+0 (a9890 @0x1401a98bf, a9550 @0x1401a9588;
   a9940 zero-init @0x1401a9973, aa090 zero-init @0x1401aa131-38). Gen-fail
   leaves id 0 deterministically; used alGetError tests (a9550 @0x1401a981c,
   a9890 @0x1401a98f8) catch the follow-on alBufferData error.
   See PROGRESS-D session185 fixes #130/#131. */

/* session190 block (2026-12-09 19:42 UTC): env-layer disable latch lifecycle.
   [layer+0x50] (audio_env_layer.disabled_50): set=1 by 0x14028d2d0 tail
   @0x14028d351 (14 call sites, all state-exit paths); cleared=0 ONLY by
   sim exit 0x1407ac920 (@0x1407aca21/28/2f via game-frame +0x14b8/+0x15d8/
   +0x16f8, frame = game+0x1468/1588/16a8 layers) and ctor birth-zero
   (0x14028db9c/@0x14028dc31, r14==0 proven xor @0x14028da94). Menu frames
   (root+0xbced8/bcff8/bd118, wrapper+0xb9af8/b9c18/b9d38): 0 mov refs
   whole-text -- no displacement clearer (computed-base not excluded).
   d410 disabled path @0x14028d7c7 = bare ret (gain freeze, not ramp-down).
   [layer+0x4c]: sole store @0x14028d54d in d410, 0 float readers in
   layer-frame (0x14028xxxx) and game-frame (+0x14b4/+0x15d4/+0x16f4)
   -- write-only cache. [layer+0x48]: d410-internal (3 mulss reads
   @0x14028d604/@0x14028d6cf/@0x14028d75b), 0 external readers.
   Lock census init window 0x1401abbd0..0x1401ac120: e8d0=4, e8f4=4,
   ebc4=2, ec38=2 (session190). */


/* session200 block (2026-12-09 19:47 UTC): menu env-latch lifecycle (fix #132 WITHDRAWN).
   Menu vtable 0x140b4da60 (COL 0x140bf4338): slot2/+0x10=0x14083a7b0 (v16),
   slot3/+0x18=0x14083e2a0 (v24 exit: d2d0 x3 @0x14083e2c5/d4/e3 + b1a0),
   slot5/+0x28=0x14083e420 (v40 per-frame). v16 (.pdata 0x14083a7b0..0x14083dce8)
   contains the init-tail call 0x1405f5c40 @0x14083ac48 UNCONDITIONALLY
   (only jcc in [a7b0,ac48) = jne @0x14083ab05->0x14083ab25 ring-grow skip;
   0 jumps over ac48). Init-tail calls env-ctor 0x14028da40 @0x1405f5cb5.
   Env-ctor latch zeros (r14d=0 xor @0x14028da94): L1 BYTE [env+0x60]=r14b
   @0x14028db20 (L1@env+0x10 => +0x60=L1+0x50); L2 BYTE [env+0x180]=r14b
   i.e. [rbx+0x50] @0x14028db9c (rbx=env+0x130); L3 BYTE [rbx+0x50]=r14b
   @0x14028dc31 (rbx=env+0x250). CAUTION: [env+0x50] qword 0x3dcccccd
   @0x14028db06 is L1+0x40 float pair, NOT the latch (byte there is 0xCD).
   Held-state enter: setter 0x140897330 calls slot+0x10 on held [9a20]/[9a30]
   @0x140897497/4bf after slot+0x80 app-enter @0x140897413 -- every menu
   (re)entry via setter re-runs v16 init-tail, hence env-ctor re-zero.
   Per-frame menu env update is v40 inline d410 x3, not v16's dc50 tail
   (v16 dc50 @0x14083db51 runs at enter only). Bulk preload 0x14027e980
   @0x1405f5c78 also re-runs per enter (hash-hit copies after first load).
   Fix #132 (menu latch clear) WITHDRAWN: re-entry re-runs env-ctor by
   construction; no displacement clearer needed on enter path. Game sim-exit
   clearer @0x1407aca21-2f unchanged. */


/* session209-211 block (2026-12-09 19:53 UTC): listener blend resolution + profiler pair + ded20.
   Listener block in mega 0x1407425a0 @0x140748264-482 RESOLVED: xmm15=xorps 0
   @0x140748276 (only xmm15 write in [748264,74835e)) so every mulss-by-xmm15
   collapses: up_vec [rbp-0x40..]=[+0xa94,+0x98,+0xa9c] raw, at_vec
   [rbp-0x60..]=[+0xa88,+0x8c,+0x90] raw; pos from [rbp-0x30/-0x60/+0x10]
   doubles (cvtpd2ps @0x140748332/337). NEITHER xmm9 load feeds the listener:
   const 10.0 [0x140bb4ad4] @0x140747293 lives only in neighbour-ring spawn
   loops (mulss @0x1407473bd/432 vs gain 0.8 [0x140bb4250]/1.0), destroyed by
   movsd [rbp+0x20] @0x140747821 (vehicle-pos getter 0x1404e33a0 output);
   listener xmm9 is rewritten @0x1407482be (movaps xmm10). Alt entry
   @0x140747ea9 (r13==0): xmm9=xorps 0 @0x140747ed2 -> @0x1407480dc..178 blend
   collapses to raw rows, then [rax+0x13f8]=xmm9 @0x140748245 stores 0.
   Fix #112 premise refined: no branch to resolve; dirty-check must compare
   [r15+0xa88..0xaa8] + pos inputs. Profiler pair 0x1401acf80/acee0 (158b ea):
   locked QPC-ns (0x140174d60) timestamp stamps into ring-keyed-by-*[+0x18]
   entries {start+idx*64, end+8+idx*64}, 64/63 call sites, zero AL -- the
   @0x14084ce71/0x1407477e7/0x1407484cc calls are timing markers, not audio.
   ded20 0x1402ded20 (393b, 0 direct callers): poll-then-refresh wrapper
   (stop-if-playing + 289bb0 replay + latch [obj+0xa0]=[[obj+0x98]+0x1e]).
   See PROGRESS-D session209 fixes #135/#136. */


/* session212 CORRECTION to session209 block above: ded20 identity is
   c_ui_properties_element_audio_play_once::virtual_296 (session32, vtable
   slot37 0x140b7a590, COL 0x140bc27c0) -- its unconditional 289bb0 replay
   @0x1402dee28 is the by-design play-once fire on config flip, NOT a
   redundant refresh; session209 fix #136 WITHDRAWN. acf80/acee0 names
   restored to session28 timestamp_ring_stamp_end/start (SYMBOLS last-wins
   lines session212); listener-collapse finding 1 stands. */

/* session213 (2026-12-09): EFX slot wiring audit -- NO swapped-args bug.
   audio_effect_slot_init 0x1401aba70 bind order (rcx,r8d,edx) =
   alAuxiliaryEffectSloti([slot+0xc aux], 1=AL_EFFECTSLOT_EFFECT, [slot+4 effect])
   @0x1401abac1-c1 (r8d=[rdi+4], edx=1, ecx=[rdi]); alEffecti AL_EFFECT_TYPE=0x8001
   @0x1401abaa1; DLL enum table (0x180078510): AL_EFFECT_REVERB=1/EQUALIZER=12/
   DISTORTION=3/AL_EFFECT_TYPE=32769/AL_EFFECTSLOT_EFFECT=1/GAIN=2/SEND_AUTO=3.
   All four rebind sites use identical (aux_id,1,effect_id): aba70 @0x1401abacc,
   a610 loop2 @0x14028a858 (([dev+0x570],1,[dev+0x574])), 28a9a0 @0x14028aacb
   (([dev+0x550],1,[dev+0x554])), ab50 @0x14028acff (([dev+0x564],1,[dev+0x568])).
   Param is stored nowhere -- the exe never binds AL_EFFECTSLOT_GAIN (2): aux
   gains stay dll-default 1.0 on the gameplay path (minor datum). Effect struct
   {+0 aux_id,+4 effect_id,+8 type}; mgr spans slot0@+0x550 slot1@+0x564 slot2@+0x570,
   filter @+0x55c, owned flag +0x560=1 -- no other slot writer found. */

/* session214 (2026-12-09): EFX param-value audit -- ids correct, values in-range.
   Sole alEffectf funnel abaf0 0x1401abaf0 (ecx=[slot+4] @0x1401abb0f, site
   @0x1401abb12 IAT 0x140a97828), 18 direct calls. DLL enum table (VA 0x180079000..,
   16B ptr+value): REVERB DENSITY=1..DECAY_HFLIMIT=13; EQUALIZER LOW_GAIN=1..
   HIGH_CUTOFF=10; DISTORTION EDGE=1/GAIN=2/LOWPASS_CUTOFF=3/EQCENTER=4/
   EQBANDWIDTH=5; EFFECTSLOT EFFECT=1/GAIN=2/SEND_AUTO=3.
   Slot0 REVERB via 28a9a0 @dev+0x550: p3=clamp01(arg2), p4=0.2 [0x140bb3ff0],
   p5=clamp01(arg1)*10+0.1 [0x140bb4ad4]/[0x140bb3f50] in [0.1,10.1]; p1,2,6..13
   never written. Slot1 EQ via ab50 @+0x564 constants {0.2,200[0x140bb4c60],
   1.0[0x140bb434c],500[0x140bb4cb8],1.0,1.0,3000[0x140bb4d0c],1.0,0.2,
   6000[0x140bb4d28]} (p10=6000 corrects 7000 gloss). Slot2 DISTORTION via a610
   loop2 @+0x570: p1/p2=clamp([chan+0x68],0.015[0x140bb3df4],0.5[0x140bb413c]),
   p3=8000[0x140bb4d30], p4=p5=3600[0x140bb4d18]. All setters ticket-release
   before writes (28a9a0 @0x14028aa27, ab50 @0x14028abc9, a610 @0x14028a6a7). */

/* session218 (2026-12-09): alGetError full-function audit -- fix #109 precondition met.
   All 128 sites (IAT 0x140a977b0) scanned to function end (session215_out.txt,
   2854040 insns): verdicts USED=2 (@0x1401a981c a9550, @0x1401a98f8 a9890 --
   both test eax @+1: test eax,eax; je skip -> alDeleteBuffers + valid=0),
   killed=118, fn-end-nokill=7 (all 7 raw-verified DISCARDED session216:
   0x1401a9910 err-tail store, 0x1401aa1ee/0x1401abadc/0x1402895d1 tail-jmps,
   0x1401ab57b aa310 finish loop, 0x1405641a4 563f40 epilogue, 0x1408d8b2a 8d8ad0 loop),
   ded20 @0x1402dedc2 FALSE POSITIVE (sete tests [rsp+0x60] out-param).
   DISCARDED total 126. Tail-jmp helpers: caller-side census (session217,
   24 call sites: a9aa0 x1 @0x1401ac469, aa1b0 x1 @0x1408600b6, aba70 x3 init,
   289590 x1 @0x14083dbb4, abaf0 x18) -- NO caller tests eax after return.
   Deletion safety (fix #109): error flag persists until next read; the 2 used
   guards each read immediately after their own alBufferData with no intervening
   flush site between BufferData and test (@0x1401a97fc->@0x1401a981c,
   @0x1401a98ed->@0x1401a98f8) -- deleting any discarded flush cannot change
   their outcome. Top discarded buckets: aa310 30, abbd0 15, a9c40 10, ab5e0 9. */

/* ================= session219: pitch/looping census =================
   AL_PITCH writers (5, census complete): 289870 [0,4.0] @0x140289976,
   289a10 const 1.0 @0x140289b0a, 289bb0 clamp-via-xmm6 @0x140289d1d,
   28a2b0 const 1.0 reset @0x14028a35c, 28bdd0 divss unclamped @0x14028bf30.
   AL_LOOPING writers (7): a9aa0 @0x1401a9aea, a9c40 @0x1401a9e0d,
   aa310 @0x1401aaa1f/@0x1401aad08/@0x1401ab2c5 (const 0),
   ab5e0 @0x1401ab939 (deletable, no flush) + @0x1401ab9f6 (keep).
   OpenAL64 alSourcef pitch arm @0x180013686 (ieee: 0.0 STORES @0x1800136d9,
   NaN -> jb err @0x1800140dc, pitch field unchanged = stale survives).
   No pitch cache: [slot+4] gain cache has no pitch twin; bdd0 recomputes
   pitch per frame from [chan+0x3c] (writers: b2e0 @0x14028b3cd only for
   channel numerator) / freq ([holder+8], fallback 0 via r13d). */

/* ================= session223: pooled-source state inheritance =================
   Per-pool play-path write matrix (histogram-pinned, session223_out.txt):
   poolA (ac300+a9aa0): BUFFER@ac416 + GAIN@a9ac8 + LOOPING@a9aea only.
     Pitch/filter/aux written ONLY by post-ac300 fix-up (289870 family:
     PITCH+DIRECT0+AUX0) or c1b0/ad80 (filter+aux, no pitch at create).
     Splash @83a28f + 3660 @1e368d: NO fix-up -> inherit prior pitch/
     filter(shared lowpass)/aux(slot0 send) across Stop+grab+Play.
   poolB (8d9070+a9c40): BUFFER+POSITION(a9dbf)+GAIN(a9dea)+LOOPING(a9e0d).
     Pitch/filter/aux NEVER written -> dll defaults forever.
   poolC (ab5e0): BUFFER+QUEUE+LOOPING+BYTE_OFFSET(ab97e)+GAIN. Same defaults.
   poolD (aa310 queue): LOOPING(0)+POSITION+MAX/REF/ROLLOFF(aab51/6b/82,
     aae77/e91/ea8)+RELATIVE=0 per queue @aade2 (init=1 @abe58).
   Resets: ONLY 28a2b0 (pitch1.0@a34d + DIRECT0@a36f + AUX0@a38a, then
   Stop+BUFFER=0). Dll Stop (@0x1800193d0) writes state 0x1014@19658/bf +
   zeroes +0xc8/+0xd0@196df-e6 only; Play tail (@0x180018750-777) same
   shape -- no pitch/filter store in either dumped tail.
   RELATIVE init: A=1@abd38 B=0@abd9d C=1@abde5 D=1@abe58. */

/* ================= session230: AL_GAIN range + pool-float census =================
   GAIN sites (18, census complete): a9aa0@a9ac8 a9c40@a9dea aa1b0@aa1e4
   aa310@ab37c/ab4a4 ab5e0@ab9e0 289590@895c7 289de0loop@89ea7 bdd0@8bed3
   d7e0@8d8f3 55b@5b351/5b54d 563f40@6419e case28x4 menu@83e77c.
   Shape everywhere: [slot+4]=pre-pool; *= [[slot+0x10]]; alSourcef(GAIN).
   [slot+4] readers in 0x1401a9000-0x1401ae000 = 0 (write-only cache).
   Dll gain arm @0x18001373d (0x100a->jtab[6]): 0.0 stores @+0x4, jb err
   @0x180013762 on neg/NaN (field unchanged), NO ceiling (360.0 cell
   @0x180076188 belongs to 0x1001/0x1002 arms). Pitch twin session219.
   Clamped [0,1]: music x3 (case28/menu v40/v16-via-289590), c390 internal
   (clamp01 atten * gain_scale then re-clamp [0,1.0] @28c455-6d).
   Raw: a9aa0/aa1b0/a9c40 args, aa310 fade products (seed-dependent),
   ab5e0 seed, 289de0 master (slider-bounded upstream only), d7e0/55b/563f40
   layer fields ([layer+0x58] store not in 28xxxx = 0; [mgr+0xe4] writer
   not isolated -- 2 reads @28be9a/28c244, 0 positional-range stores).
   Pool floats: ctor 1.0f x4 @bbded/bbe2c/bbe7e/bbeb1; B/C/D never written
   after ctor in audio ranges (0 movss stores); A via [app+0x2d8] mirror. */

/* ================= session233: gain-field lifecycles + aux-param census =================
   [positional+0xe4] CLOSED: ctor 0x14028b0c0 untouched; game seed
   [game+0x1404]=1.0f @0x1405e7bd3, menu [wrapper+0xb9eec]=1.0f @0x1405f5cc8;
   per-apply: case-28 [game+0x1404]=[r12+0xc] raw sounds @0x1407934ba (NO
   clamp/master), menu v16/v40 =0 @0x14083db64/@0x14083e6ff. Reads bdd0
   @28be9a + c1b0 @28c244 only. Whole-text +0x1404 stores=3, +0xb9eec=1.
   [env-layer+0x58] CLOSED w/ L1 GAP: mgr-ctor 0x14028da40 seeds L2/L3
   [rbx+0x58]=1.0f @28dba0/28dc35; layer-ctor 0x14028d120 never writes +0x58;
   L1(env+0x10,+0x58=env+0x68) NEVER seeded (patch window @28da94-db33 has
   no +0x58 store; L1 latch [rsi+0x60] @28db20 IS seeded -- session200-208
   correction stands, do not re-derive) -- starts allocator-value until
   first case-28 [game+0x14c0]=[r12+0x10] @7934d9 (same breath +0x15e0/
   +0x1700/+0x1460 @7934e1/e9/f1) or menu zero @83e6b2 (v40) / @83db2b
   (v16, root+0xbcee0). Reader: d7e0 mulss [rbx+0x58] @28d847 -> [sub+8].
   Fix #143 verify-first (suggest [rsi+0x68]=0x3f800000 in L1 patch window).
   Case-28 block @0x140793499 is INSIDE mega 0x140790850 (switch, r12=
   [rbp+0x380] caller arg) -- not a fn entry, do not symbolize.
   Aux params COMPLETE: alGetSourcei x10 = STATE(0x1010)x6 (finish polls
   cmp 0x1012) + BUFFER(0x1009)x1 @1aa7a5 (queue dedupe cmp @1aa7f8) +
   BYTE_OFFSET(0x1026)x2 @1aaf8e/@2896c8 + QUEUED(0x1016)x1 @1aafb1.
   alDistanceModel x2 both 0xd003 (LINEAR_CLAMPED) @5e7bb2/@5f5c9f.
   alSource3f x6 all POSITION(0x1004). NO AL_VELOCITY(0x1006) writer
   anywhere; listener velocity never written -- Doppler permanently 0. */

/* ================= session234: aa310/poolC queue accounting =================
   Queue=4 (@aaa52/@aad39 voice, @ab2f0 poolC refill, @ab968 ab5e0) /
   Unqueue=2 (@aa811 voice, @aafda poolC) / Gen=2 / Delete=7 (all
   holder-release). AL_BUFFERS_PROCESSED(0x1015): 0 sites whole-text.
   Voice drain gates: BUFFER poll @aa7a5 + identity cmp [rcx] @aa7f8 (je skip
   @aa7fb) then Unqueue(1) @aa811 + release 1a9a10 @aa84e + loop re-test
   [rax+0x28]>0 @aa920 -> jmp aa780. PoolC refill gates: BYTE_OFFSET @aaf8e
   (r12d) + QUEUED @aafb1 >0 -> Unqueue(1) @aafda; tile lookup @ab010
   (cmp ebx,eax je found @ab03a) -> 1a9a10 @ab088 (delete if valid @1a9a52)
   + 8d9470 @ab0ac (next-entry holder, DISTINCT from 1a9a10 slot) +
   shift-remove @ab0c0-fc + shrink @ab11f. Refill decision @ab15f:
   remaining = len - BYTE_OFFSET; >=0x1aeaa0 (1752352) skip; cached-hit
   scan @ab1f0-202 je @ab2fc skips a9940; miss appends + a9940 @ab2b5
   (result untested) + Queue [wrapper+0] null->0 @ab2f0; window loop
   @ab300-313 jb @ab192. Dll: Queue @0x1800189f0 / Unqueue @0x180019790:
   TLS-ctx null -> epilogue ret (0x180018e94 / 0x180019aa6), outputs
   unwritten; id-0 handle-miss silently dropped @0x180018aa5.
   .pdata CAUTION: 1a9a10 = split entries (0x1401a9a10..a24 20b +
   a24..a37 19b + a37..a81 74b chunks; body to ret @a92); 8d9470 is one
   entry (..0x1408d94f2). Do not cite 1a9a10 as a 20-byte fn. Fix #145
   documentation only; #116 premise re-verified (cache consumed+deleted
   per tile today). */

/* ================= session238-240: distance-arm dll semantics + buffer-load tails =================
   [chan+0x50] (voice range) -> dll alSourcef arms (OpenAL64.dll @0x180013550 inner setter,
   jump tbl @0x18001410c / byte tbl @0x180014158, pefile-verified this session):
     0x1020 REFERENCE_DISTANCE -> arm @0x180013806: [src+0x1c]=xmm1 @0x180013834
     0x1021 ROLLOFF_FACTOR    -> arm @0x1800137c3: [src+0x24]=xmm1 @0x1800137f1
     0x1023 MAX_DISTANCE      -> arm @0x180013780: [src+0x20]=xmm1 @0x1800137ae
   Every arm: count gate (1|6 floats else -> 0x1800136a0 err), then
   `movss (%rcx),%xmm1; xorps %xmm0,%xmm0; comiss %xmm0,%xmm1; jb 0x1800140dc`
   (jb taken iff value<0 OR unordered/NaN) -> err 0xa003 @0x1800140dc-e8, field UNCHANGED
   (stale survives). NO ceiling compare in any of the three arms (contrast the
   360.0 @0x180076188 ceiling in the 0x1001/0x1002 arms @0x180013614/6ed). 0.0 STORES (comiss<0
   false at 0) -- MAX=0 / REF=0 / ROLLOFF=0 are dll-legal and stored.
   Exe queue tails (both, byte-identical shape): xmm6=[chan+0x50] @0x1401aab42/@0x1401aae68,
   0x1023 @0x1401aab51/@0x1401aae77, REF=xmm6*xmm7 @0x1401aab5d/@0x1401aae83 (xmm7=0.2f
   [0x140bb3ff0] @0x1401aa72d, single load), 0x1021=xmm9 @0x1401aab82/@0x1401aaea8
   (xmm9=1.0f [0x140bb434c] @0x1401aa504, single load), each + discarded alGetError.
   [chan+0x50] writers: ZERO stores in [aa200,aa310) U [aa310,ab5e0); sole writer is the
   dispatcher `movss [rax+0x50],xmm0` @0x140860138 (chain [[r14]]->[[ ]], xmm0=[ev+0x38]).
   Exe a9550 (.pdata ..0x1401a9885): Gen @0x1401a9588; OGG 183600 test-al jne fallback
   @0x1401a9649-4b, cb460 @0x1401a966b UNCHECKED -> imul @0x1401a9677, freq @0x1401a9686,
   size @0x1401a96b4, BufferData @0x1401a96f7; WAV 193960 @0x1401a97b2 IGNORED ->
   reads @0x1401a97b7-ea, BufferData @0x1401a97fc; valid=1 @0x1401a9817, USED guard
   @0x1401a981c (test @0x1401a9822) -> delete @0x1401a982e + valid=0 @0x1401a983a.
   Exe a9890 (.pdata ..0x1401a9931): discarded @0x1401a98b1, Gen @0x1401a98bf,
   MONO16 @0x1401a98dc, BufferData @0x1401a98ed, valid=1 @0x1401a98f3, USED guard
   @0x1401a98f8 (test @0x1401a98fe) -> delete @0x1401a990a + valid=0 @0x1401a9916.
   Callers: a9550=1 (a9940), a9890=2 (aa090, 27e6e0), 183600=13, 193960=1 (a9550),
   cb460=2 (a9550, 27e6e0), a9940=22. Fixes #87/#88/#97(b)/#122 premises re-verified raw. */


/* ================= session242-245: dll BufferData gates + listener setter arms =================
   alBufferData wrapper @0x180007000 (40B): caller stack-arg freq [rsp+0x70]->[rsp+0x20]
   @0x180007015-19 -> call inner @0x1800070a0. Inner: ecx=id->r14d, edx=format->edi,
   r8=data->r12, r9d=size->r15d @0x1800070c1-c9; TLS ctx call 0x1800237a0 @0x1800070d0,
   null -> epilogue @0x180007309. Handle lookup (id-1 shr6/bt) miss err 0xa001
   @0x1800072bf. PROVEN gate: size signed-negative `test r15d; jns @0x180007181`
   @0x18000715e-161 else err 0xa003 @0x18000716d. Three stack-slot gates
   @0x180007181-1fd ([rsp+0xb0] cmp1 / [rsp+0xb8] and-0xfffffff0 / and7 cmp4, err 0xa003)
   EXIST but operand-to-freq SLOT MAP UNPROVEN -- polarity unresolved, do NOT cite as
   freq rejection (44100 would fail a naive freq reading). Format: scan 46-entry table
   @0x180073a70..0x180073be0 x8B (pefile: 0x1101 idx1, 0x1103 idx9); miss err 0xa002
   @0x1800072a4. Helper @0x180006660: cell gates @0x180006682/68a (err 0xa004 @0x180006b49),
   dispatch @0x1800066ae (err 0xa002 @0x1800066f3), size div/remainder @0x1800068a2/a8
   (err 0xa003 @0x1800068b9), overflow 0x7fffffff/r14d @0x1800068d1-d6 (err 0xa005
   @0x1800068ed), size==0 no-copy reuse @0x180006a07, memcpy 0x18006dba4 @0x180006a3c,
   stores @0x180006b00-b35: [rbx+0x28]=[rsp+0xd8], [rbx+0x18]=[rsp+0xd0],
   [rbx+0x1c]=[rsp+0xf8] (freq slot among these UNPROVEN which), [rbx+0x20]=frames,
   [rbx+0x38]=0, [rbx+0x3c]=frames. Exe tuples (3 sites, freq=[rsp+0x20] stack arg all):
   a9550 OGG @0x1401a96f7 / WAV @0x1401a97fc / a9890 @0x1401a98ed. USED guards
   @0x1401a981c/@0x1401a98f8 delete on ANY dll error.
   Listener: alListener3f @0x18000e920 dispatch sub 0x1004 je @0x18000ea8e (POSITION
   0x1004, stores [lst+0x250/254/258] @0x18000eadd-ee) / cmp 2 je @0x18000e9b6 (VELOCITY
   0x1006, stores [lst+0x25c/260/264] @0x18000e9f9-a0a -- exe NEVER passes 0x1006,
   unreachable); each arm _fdtest (dll IAT 0x180072608 = api-ms-win-crt-math _fdtest)
   triple `test ax; jg err 0xa003` @0x18000e9c2-d4 / @0x18000ea9a-ad. alListenerfv
   @0x18000ef30: 0x1004/0x1006 -> alListener3f delegate @0x18000ef8a; gain/MPS-class ->
   alListenerf @0x18000ef72; 0x100f (exe @0x14074847d) -> inline arm cmp 0x100f
   @0x18000f028 -> @0x18000f04c (UN-DUMPED, store offsets unproven). alListenerf
   @0x18000ece0: gain arm @0x18000ee02 (comiss<0 jb @0x18000ee08 + _fdtest @0x18000ee19,
   store [lst+0x280] @0x18000ee28); MPS arm @0x18000ed68 (range [0x18007560c/610],
   store [lst+0x284] @0x18000ed7e) -- no exe importer. Exe pair @0x140748470 (3f,
   ecx=0x1004 POSITION) + @0x140748482 (fv, ecx=0x100f ORIENTATION, rdx=&[rbp+0x7d0])
   in mega 0x1407425a0; sign-flip const [0x140bb6380]=-0.0f (pefile 0x00000080). */

/* ================= session247-248: BufferData freq-slot map + fv-orientation stores =================
   Wrapper alBufferData @0x180007000 (pdata ..0x180007028): entry-EQU=caller-rsp-0x40.
   `mov [rsp+0x70],eax` @0x180007013 reads caller [old+0x30]=freq; `mov eax,[rsp+0x20]`
   @0x180007019 writes inner 5th-arg slot [old+0x20]. `movl $0,[rsp+0x28]` @0x18000700d
   zeroes inner 6th-arg (flags) slot [old+0x28]. Inner @0x1800070a0 (= alBufferStorageSOFT
   export; pdata ..0x180007335): EQU=entry-rsp(=ret-span 0x48); pushes r12/r14/r15 + sub 0x70
   -> rsp=EQU-0x88. Inner [rsp+0xb0] @0x180007181 = EQU+0x28 = FREQ; [rsp+0xb8] @0x1800071ad
   = EQU+0x30 = FLAGS. Gates: freq<1 (signed) -> err 0xa003 @0x18000718f-a3 str 0x180073c88
   "Invalid sample rate %d"; (flags&0xfffffff0)!=0 -> err 0xa003 str 0x180073ca0 "Invalid
   storage flags 0x%x" @0x1800071b5-cf; (flags&7)==4 -> err 0xa003 str 0x180073cc0
   "Declaring persistently mapped storage..." @0x1800071d9-f3. Exe flags always 0 (wrapper
   zero) -> both pass by construction. Freq identity cross-proven: helper @0x180006660
   spills r8d->[r11+0x18] @0x180006667 (r11=entry-rsp) = helper-frame [rsp+0xd0]; single
   ref store `[rbx+0x18]=[rsp+0xd0]` @0x180006b0a-11 -> cell+0x18=freq. Inner leaves r8=freq
   intact to helper call (r8-dest scan: only load @0x180007181 + err lea @0x180007192/1be/1e2).
   Exports (pefile): alBufferData @0x180007000, alBufferSamplesSOFT @0x180007030,
   alBufferStorageSOFT @0x1800070a0, alBufferSubDataSOFT @0x180007340. Exe 32 OpenAL imports
   (session248) contain alBufferData only -- no Storage/SubData import.
   Listener fv inline ORIENTATION @0x18000f04c (inside alListenerfv pdata 0x18000ef30..
   0x18000f230): _fdtest (dll IAT 0x180072608) on [rsi+0/4/8/c/10/14] @0x18000f05b/080/0a5/
   0c4/0e3/102, each `jg @0x18000f1bd` -> err 0xa003 str 0x180075540 "Listener orientation
   out of range" @0x18000f1bd-c9. Stores `[lst+0x268/26c/270/274/278/27c]=[rsi+0/4/8/c/10/14]`
   @0x18000f111-40; update call 0x18000e0a0 @0x18000f15b or dirty [lst+0x288]=0 @0x18000f162.
   Listener err strings (pefile): pos 0x1800754d8 @0x18000eb8a, vel 0x1800754f8 @0x18000ea3c,
   3f-dispatch 0x180075518 @0x18000e9a2, fv-dispatch 0x180075568 @0x18000f038, NULL 0x1800741a8
   @0x18000efd6. Full listener cell map: pos +0x250/254/258, vel +0x25c/260/264,
   ori(at)+0x268/26c/270 + ori(up)+0x274/278/27c, gain +0x280, MPS +0x284, dirty +0x288. */

/* ===== session250-253 block (2026-12-09): voice Decompress retry + L1+0x58 zero-init.
   Voice type-2 case @0x14085fd05 (inside mega 0x14085f6a0): holder [rbp-0x10]
   {ptr@0, cap@8} init 0x14017b360(cap=0x5000) @0x14085fd15; size_out [rbp-0x40]=0
   @0x14085fd1a; Steam singleton [0x140cc56c8] -> [[rax]] vtable+0x58 -> r10
   @0x14085fd24-30; call r10 @0x14085fd5b (rdx=[ev+0x10] data, r8d=[ev+0x18] len,
   r9=[rbp-0x10] buffer, [rsp+0x20]=[rbp-0x8] flag word, [rsp+0x28]=&size_out,
   [rsp+0x30]=[ev+0x30] expected rate). eax==4 -> @0x14085fd5e-61 jne exit;
   retry: 0x14017b360(rcx=&holder, edx=[rbp-0x40]=reported bytes) @0x14085fd66-6a
   then re-fetch @0x14085fdad, je loop @0x14085fdb3 -> @0x14085fd63. NO counter/
   cap in the loop; termination relies on Steam returning !=4 (0 success /
   other error). Capacity DOES grow each retry (fix #34(i) corrected: not a
   fixed-cap spin; unbounded-growth spin only if Steam keeps returning 4 with
   increasing reported sizes). 0x14017b360(dtor-shaped grow-or-reuse helper):
   cmp [rcx+8],edx je ret @0x14017b36f-72; free old via 0x1409b6ac0 @0x14017b37c;
   edx!=0 -> alloc 0x1409b6adc(rcx=edx,edx=0x10) @0x14017b395, [rcx]=ptr @0x14017b39a,
   [rcx+8]=edx @0x14017b39d; edx==0 -> free-only (ptr=cap=0) @0x14017b389.
   Abort paths: eax!=0 -> @0x14086016f (17b360 edx=0 free @0x140860175) jmp
   dispatcher next @0x14085f978; speaker-null @0x14085fdd1 -> same abort;
   chain-null @0x14085fde5/ef -> @0x14086016b (holder free there, not dumped).
   Floor callback @0x1409b6adc is operator-new-sized (edx=0x10 align arg).
   L1+0x58 zero-init (fix #143 verify): factory allocs game 0xce7c0 @0x140897973-78
   / menu 0xccbe0 @0x1408979ae-b3 via 0x1409b6adc, then ZERO-FILL via 0x1409a0e90
   (memset body: movzx edx,dl; r9=0x0101010101010101*dl @0x1409a0e96-a0; SSE
   movups/movaps/movntps stores; ret @0x1409a0f5b) with edx=0,r8d=size
   @0x14089798a-995 / @0x1408979c5-d0 -- calloc semantics, NOT raw malloc.
   Game ctor 0x140899650: vt store 0x140b104a0 @0x14089967c (after base-ctor
   0x1408976a0 @0x140899676 which zeroes head fields); menu ctor 0x140898450:
   vt 0x140b4da60 @0x140898473. Sole callers @0x14089799d (game) / @0x1408979d8
   (menu). Therefore envmgr (embedded game+0x1458 / menu+0xb9a98) starts
   all-zero; L1+0x58==0.0f guaranteed (not heap garbage). Fix #143 premise
   upgraded from 'heap garbage possible' to '0.0 guaranteed'; latent (case-28
   masks). Base ctor 0x1408976a0 head zeroes [rcx+0..0x40] ring fields
   @0x1408976b8-715 -- struct-copy/field-init, not a full-object memset. */

/* ===== session255-257 block (2026-12-09): device lifecycle completion.
   Init 0x1401abbd0 (934b): 2 lock tests only, 0 handle tests; Open->[mgr]
   @0x1401abc7f, Create->[mgr+8] @0x1401abcae, GetIntegerv out dead.
   Filter Gen @0x1401abebb unflushed before alFilteri @0x1401abed2.
   Caller 0x1401bd750 @0x1401bd790 ignores init (tests 0x14008e5f0 instead).
   Shutdown 0x1401abf80 (408b): lock released before deletes; 31 deletes;
   MakeCurrent(0)/Destroy/Close @0x1401ac0a0-b3; NO effect/filter/buffer
   deletes (no imports), NO handle nulling (stale dangle, fix #151).
   Sole reach: tail-jmp 0x14089c5b0 @0x14089c61a (lea rcx,[rdi+0x2c8]).
   Ctor 0x1401bbdd0 (391b): pool floats x4, 4 pool-specific slot ctors
   (0x1408ecc90/ecbb0/eca00/ec9c0 counts 24/1/2/4), hash zero mgr+0x520,
   EFX span zero, lock init. Sole caller @0x1401bc540 (rcx=app+0x2c8).
   Dll (base 0x180000000): alcDestroyContext @0x18001d120 / alcCloseDevice
   @0x18001de20 binary-search handle lists ([0x18012b458]/[0x18012b550]);
   NULL/stale = pointer-compare miss, no deref before match (tails
   @0x18001d283/@0x18001e1be undumped -- debt). Close busy err 0xa001
   @0x18001decb. alGenEffects @0x18000a780 / GenAux @0x180004f10 /
   GenFilters @0x18000d660: TLS-null -> epilogue, outputs unwritten
   (@0x18000ab0e/@0x1800053cc/@0x18000d9f2). lea-indirect for
   abbd0/abf80/bbdd0 = 0 (no indirect lifecycle dispatch). */

/* ===== session259-261 block (2026-12-09): dll miss tails + error-cell map.
   Destroy @0x18001d120 (485b): miss @0x18001d1b6/c2 -> tail @0x18001d283:
   ebx=0xa002 (ALC_INVALID_CONTEXT), xchg -> GLOBAL 0x18012b44c @0x18001d2d4,
   jmp shared epilogue @0x18001d26f ret @0x18001d282. NO al/eax materialised
   on miss OR match path (eax undefined both) -- do NOT cite AL_FALSE.
   Close @0x18001de20 (1158b): miss @0x18001deb6/c2 -> tail @0x18001e1be:
   edi=0xa001 (ALC_INVALID_DEVICE), xchg -> GLOBAL @0x18001e1fe, unlock,
   xor %al,%al @0x18001e214 (AL_FALSE), ret @0x18001e22e. Busy arm
   ([dev+8]==1 @0x18001decb): 0x180026b60(dev,0xa001) -> PER-DEVICE
   [dev+0x9c] xchg @0x180026bbd (global only when dev==NULL @0x180026bb6),
   xor al,al @0x18001def1. Success mov $1,%al @0x18001e1ba.
   MakeCurrent @0x18001cda0 (340b): miss 0xa002->GLOBAL @0x18001ce53 +
   xor al,al @0x18001ce59; success mov $1,%al @0x18001cee9.
   alDeleteSources @0x180015e60 (490b): TLS-null -> epilogue @0x18001601d;
   lookup (id-1)shr6/bt/imul0xf8 @0x180015f30-67 miss -> 0xa001 via
   0x18000b2c0(ctx,0xa001,"Invalid source ID %u"@0x180075f98,id) @0x180015f88,
   per-id skip, ret @0x180016030. No id deref before table test.
   alGetError @0x18000b540 (224b): ctx cell [ctx+0xe8] xchg @0x18000b5df;
   TLS-null -> log "Querying error state on null context" @0x1800749d0 +
   CONST eax=0xa004 @0x18000b5d6 (never the alc cells).
   alcGetError @0x18001e2b0 (106b): [dev+0x9c] xchg @0x18001e2d8 else
   GLOBAL 0x18012b44c xchg @0x18001e30b, ret old value. EXE: NOT IMPORTED
   (32-import set; neighbours alGetError@0x140a977b0 .. alcCreateContext@
   0x140a97838). 124 alGetError sites read [ctx+0xe8] only.
   Error-cell map: global alc=0x18012b44c; per-device=[dev+0x9c];
   per-context=[ctx+0xe8]; log gate=[0x180129dd0]>=2; debug-break gates:
   alc family byte [0x18012b430] vs al family byte [0x18012b3ee].
   Exe abf80: 4 alDeleteSources sites 0 tested; Destroy next mov [mgr]
   @0x1401ac0b0; Close next nop @0x1401ac0b9; test @0x1401ac0cc = lock
   helper 0x14095e8d0 @0x1401ac0c7 (NOT AL). Double-shutdown benign-
   by-accident all 3 legs (fix #151 refined). */


/* ===== session263-268: integer-divide census (audio lane) =====
   Whole-.text div/idiv = 13,785 (div 13,607 / idiv 178). Audio lane = 218
   (audio_*/play_positional anchors + playlist/populate ranges).
   Local zero-guards: 8 of 820 attributed sites (GUARDED 6 + GUARDED-MEM 2);
   all other audio divs are ring/hash modulo behind:
     ctor zero -> grow max(2*cap,0x20) before insert -> count>0 gate.
   Divisor==0 needs cap==0 with count>0: excluded by construction.
   ONLY live exposure: stream-channel tile-modulo [chan+0x28] in ab5e0
   (div @0x1401ab78a + @0x1401ab833), 2895e0 resume (@0x140289695),
   aa310 refill (@0x1401ab16b/@ab1c9). [chan+0x28] writer NOT isolated
   (playlist-load range has 208 [reg+0x28] stores, none channel-shaped
   tied to [chan]); ab5e0 ctor zeroes it and ignores load al (@ab714 nop).
   Ogg idiv @0x1400cb42f: divisor = vorbis channels [rbx+4]; needs
   channels==0 + capacity<0: latent. Clamp 0x1408f6920: cmov, no div. */

/* ===== session270-271: [chan+0x28] tile-modulo writer isolated =====
   Sole writer chain: ab5e0 ctor [chan+0x28]=0 @0x1401ab64c
   -> 93c5c0 success (al=1 @0x14093c6e3 even on no-tiles)
   -> 94d260 found audio_tile (else plain ret, vec untouched)
   -> 9596f0 push: grow max(2cap,0x20) via 8e1930 @0x14095983c
      BEFORE count++ @0x140959848 (cap>=0x20 iff count>=1)
   -> 8e1930 [hdr+8]=new_cap @0x1408e1a18 (zero-arm @0x1408e1a34).
   Empty paths (load-fail / no-node / zero-tiles) leave cap==0:
   ab5e0 div @0x1401ab833 #DEs (fix #43 live, precondition discharged).
   div @0x1401ab78a safe by insert invariant; resume @0x140289695 +
   refill @0x1401ab16b/ab1c9 safe by create-or-die publication.
   93c5c0 entry bytes verified via pefile (48 89 5c 24 10 55 56 57...);
   stored dump_text sweep starts mid-prologue @0x14093c5c2 -- all cited
   addrs are true-decode insn starts from @0x14093c5c0. */


/* ===== session274-276: lock hold-scope census (audio lane) =====
   Helpers: 95e8d0 ACQ thunk (xor edx,edx; jmp 95e6d0; NO .pdata entry,
   bytes 33 d2 e9.. @0x14095e8d0), 95e6d0 core (361B: [rcx] bits btr 8,
   owner-tid [rcx+0x48] vs IAT 0x140a97180, recursion [rcx+0x4c]; ret 0/2/3),
   95e8f4 REL (dec [rcx+0x4c]; zero -> [rcx+0x48]=-1 + wake IAT 0x140a97c10),
   95ebc4 SIG (wake only), 95ec38 WAIT (84B; 95e884 unlock + 95e8d8 relock
   around [rip] futex call), 95ef7c lock-fail (abort: 3x sub ecx je arms ->
   ret-paths, else 0x1409b1a2c + int3).
   App848 factored pair (SOLE sites @0x140860026/@15b, mega 85f6a0):
     174f30 WAIT-half: ACQ + ticket++ [lock+0x9c] + WAIT serving==ticket
       via 95ec38 on [lock+0x50] + REL; ret al=1. 174fb0 ADVANCE-half:
       ACQ + serving++ [lock+0x98] + SIG(95ebc4) + tail-jmp REL(95e8f4).
     Held window: 174f30 -> getter 5f2e20x2 -> aa1b0 -> aa090 -> aa180 ->
       aa070 -> 174fb0 (fix #157 hoist candidate inside window).
   Ticket pattern (68 fns whole-text; 22 audio-lane fns verified):
     ACQ+ticket+++WAIT+REL, ALL work unlocked, tail ACQ+serving+++SIG+REL.
     Zero-lock audio bodies: a9aa0 a9c40 aa090 aa180 aa070 aa1b0 a9940
     a9550 a9890 ab5e0 2895e0 28c390 28d410 28d970 28d2d0 ded20 aa200 aa310.
     CORRECTION: 28af80/28ad80 release BEFORE AL (REL @aff9/@ae07) -- the
     session8 'held across' gloss is refuted.
   Plain-mutex contrast (held-across by design, non-ticket):
     23f040 ring-pop on [reg+0x18] (ACQ @f0ab, pop, REL @f149/@f185);
     1aca10/1acaa0/1acbd0/1acca0 on [rcx+0x28] (1aca10: work @aca6e
     between ACQ @aca43 and tail-jmp REL @aca86); profiler ace40/acee0/acf80.
   Census: ACQ=280 REL=276 SIG=104 WAIT=82 whole-text; 137 fns any-helper,
     68 with ACQ+WAIT, 71 with SIG. ~212 ACQ sites are plain pairs.
   Ret-scan: sole ret after tail REL in all 23 scanned fns (no stranded
     serving). Loop check: only bdd0 (per-slot, by construction) + one
     183600 arm-join flagged; all other ACQs straight-line. */

/* session278 block (io variants + float-div census):
   - 183350 exists-check: jt @0x1401835e0 {0,1,5->armA 1833ee, 2,3->armB 18349b (identical), 4->183529 clear}; arms fopen("rb"@0x140ae21a8)+fclose only, eax=esi (0=exists,1=not) @0x140183494; m4/>5 eax=1 @0x14018359c. 13 callers all test eax.
   - 1838e0 write: no jt; m0/1->ac6, m2/3->a21 (identical write arms: fopen("wb"@0x140ae7948)+9b188c fwrite+fclose), m4->9dc al=0, >=5->997 al=1. 7 callers, 6 ignore al.
   - 183e00 normalize-mkdir: slash-strip vs "/"@0x140b851a4, 17bc40 prefix-copy, 1840f0 recursive CreateDirectoryA (GetLastError==0xb7 @0x14018413b). EAX undefined at ret -- void-shaped.
   - 183bc0 wrapper (26 callers, non-audio): forwards dl to 183600 @0x140183c36. 183600 jt @0x1401838c0 {0,1,5 armA,2,3 armB,4 clear} pefile re-verified.
   - Float-div (divss/divsd) whole-lane: 318 hits = 26 const-mem (all nonzero in correct width; divsd f64: 1861@bb4950, 100@bb4870, 1e6@bb4ae0 -- f32 reads of these are 0.0, width misread trap) / 4 field-mem (aa310 fade x2 known; 2c9354 [rsi], 2c9bcf [rbx+1c0] emitter-lane) / 288 reg (audio-core 17, denom-origin scanned session280 Q2: aa621 sqrt-guarded, adf90 const-255@bb4c74, bf24 pitch, c059/c147 bfd0, c432 c390, cc0e cb40 sibling (fix #103 family), d410 x7 eps/threshold-guarded).
   - Caller test discipline table: 183350 13/13 test eax; 183600 13/13 test al; 1838e0 1/7 (183cf0 only); 183e00 0/4 by design (eax undefined). */


/* ===== session282-285 block (2026-12-09): OpenAL context/TLS audit =====
   DLL context model (OpenAL64.dll, base 0x180000000):
   - alcMakeContextCurrent @0x18001cda0: non-NULL arg resolves handle via
     0x1800262f0 (list @0x18012b458/460, lock 0x18012b4f0, per-id via 0x180026b60);
     then xchg -> GLOBAL current @0x18012b548 @0x18001ce6a, and TLS swap:
     gs:0x58 -> [0x18012fd08] index -> [rcx+0x10] slot @0x18001ce71-8c; refcounts
     via lock xadd -1 (free 0x1800222d0+0x180069750 on last). NULL arg: same
     store of 0 (arg stored @0x18001cdb1, xchg @ce6a) -> "no current" on thread.
   - Current getter 0x1800237a0 (out-ctx ptr in rcx): TLS read
     ([gs:0x58]+[0x18012fd08]<<3 -> +0x10); non-null -> lock xadd +1, ret packed
     {ctx}. NULL TLS -> FALLBACK: [0x18012b548] (=global current) under lock
     @0x180023802-817. So API call with NULL TLS ctx gets the GLOBAL current
     context, refcounted (+1 per fetch, -1 on release). 129 call sites to
     237a0 in session158 dump.
   - alcGetCurrentContext @0x18001d310: TLS value, else [0x18012b548] @0x18001d33e
     (same fallback).
   - alcProcessContext @0x18001cf00: gated by byte [0x180129dd4] @0x18001cf0f
     (je ret @cf16 when 0). Exe has ZERO imports of Process/Suspend/GetCurrent/
     SetThreadContext (pefile: only 32 IAT names; strings alcSetThreadContext/
     alcGetProcAddress/alcProcessContext/alcGetThreadContext = 0 hits in exe;
     alcMakeContextCurrent string = 1 hit = import name only).
   Exe side:
   - MakeCurrent sites = 2 whole-text (@0x1401abcbc init, @0x1401ac0a0 teardown
     NULL). Device create chain: c_application ctor 0x1401bbdd0? No -- creation:
     direct caller of 0x1401bd750 = @0x14089c6a2 (c_application vthunk @0x14089c690,
     then @0x1401bd790 lea rcx,+0x2c8 -> abbd0). Vtable absolute-ptr scan = 0 hits
     (computed/reloc reach, consistent with prior notes). Main-thread by
     construction (app-state init on tick thread; bd750 also installs globals).
   - Zero MakeCurrent hits inside every zero-lock audio body (289870/289a10/
     289bb0/a9940/a9550/a9890/aa090/aa1b0 + a9c40 head; session282 Q4).
   - Worker-tree AL sites exist (mega85f6a0 case28 no; 790850 x8; a9c40 chunks
     x6; 8d9070 x5) -- all get global fallback, hence functional but
     unserialized: they race main thread's TLS-current context refcount and,
     during teardown NULL-store window, can see NULL global and silently drop.
   - Teardown: abf80 MakeCurrent(0) @0x1401ac0a0 then Destroy/Close. Voice
     packets arriving during/after teardown resolve ctx==NULL and drop
     (fail-safe, no crash shape proven). Process pinning would remove the race
     but loses nothing observable (exe never calls Process anyway).
   Do NOT re-census MakeCurrent sites, do NOT propose per-thread MakeCurrent
   (fix #161). */

/* ===== session286 block (2026-12-09): AL_GAIN slot-deref null audit =====
   18 AL_GAIN sites (session230 census). Every site derefs [slot+0x10]
   (pool float) unguarded after the slot chain -- no site tests that load,
   and NO writer ever nulls it:
   - slot ctor 0x1408ecc90 (and twins): [rcx+0x10]=0 @eccb1, [rcx]=0,
     [rcx+4]=1.0f, [rcx+0x20]=0. Ctor zero is the only 0 window.
   - device init 0x1401abbd0 overwrites +0x10=pool base per pool on every
     slot (@abd24 poolA [rdi+rbx+0x18]=rdi, @abd8e poolB, @abdd4/@abe44):
     +0x10 = P (pool gain float addr). Never cleared afterwards
     (teardown deletes sources only, session255).
   So ([[slot+0x10]]) null-deref requires a slot that bypassed init --
   none exists on found paths (all slot arrays ctor+init paired).
   Ungated slot-chain sites and their invariants:
   - a9aa0 @0x1401a9ab1: NO test at all (rcx deref'd directly). Callers
     pass only ac300-resolved slots (first-free/same-holder/slot0) --
     safe by construction, not self-guarded.
   - aa310 fade @0x1401ab368/@ab490 ([rcx+0x4] store, rcx=[rdi+0x18]):
     NO test before [rcx+0x4]/[rcx+0x10]. Safe iff state 0/2 implies
     active slot (state set at create @ab5e0 with slot assigned;
     completion @ab39d-3dc clears alive via 1a9fd0). Latent shape
     only if a future path sets fade state without a slot.
   - 289de0 loop @0x140289e90: [rdi] pool-ptr deref'd unguarded, but
     rdi walks the ctor+init'd poolA array (24 slots) -- same class.
   Gated sites (3-deref chain vs 2-deref): aa1b0 (3, incl. slot test
   @1c8), bdd0 @bea3-bebc (3 tests), 563f40 @64172-185 (3), 55a880 A
   @b323-33b + B @b523-537 (3), d7e0 @d8ca-dd (3), 289590 @59599-5b1
   (3 incl slot), menu v40 @e74b-763 (3), case-28 @93560-569 (slot
   test @3569). Voice setters aa070/aa180: 2-deref, both tested,
   no slot deref at all (aa070 writes [chan+0x64/68]).
   Dispatcher r14=&player+0x78 pre-tested @fde2/fdeb before
   aa1b0/aa090/aa180/aa070 -- the ONE live unguarded-looking sequence
   (aa1b0 before aa090 queue) is in fact pre-gated by that head test.
   Do NOT propose null-guards on [slot+0x10] (would be dead checks);
   a defensive slot test in a9aa0/aa310-fade is optional hardening
   only, verify-first.                                        */

/* session287: WAV parser 193960 bounded-chunk-walk audit.
   Cursor=[rbp-0x18], remaining=ebx<->[rbp-0x10] seeded from 183600 out
   size @0x140193a6f/[rbp-0x28]->[rbp-0x10] @0x140193a08-0b. Loop gate
   cmp ebx,8/jae @0x140193c1c-1f (needs >=8B for tag+size).
   Headers BOUNDED: tag bytes each cmp ebx,1 jb-skip @0x140193aa5..ae7,
   size dword cmp ebx,4 @0x140193afd/b5b; readers 193d50 (cmp 1/4 per
   field) + 193f20 (cmp 2/4 per field) guard every deref vs [stream+0x10].
   Skips UNBOUNDED (unsigned): fmt arm after 193f20 call:
   edx=r9d-0x10 (r9d=declared fmt size), rdi+=edx, ebx-=edx
   @0x140193b9e-c19 with NO cmp vs ebx (only test edx==0 @0x140193ba9);
   unknown arm: eax=r9d, rdi+=rax, ebx-=r9d @0x140193c0c-19, no cmp.
   Oversize declared size (>remaining) wraps ebx to huge -> loop gate
   passes -> tag/size reads walk past the 183600 heap buffer (OOB read
   in 193960 body itself, @0x140193aaa/b02 derefs). Requires malformed/
   adversarial .wav (declared chunk size > actual file tail); shipped
   files consistent. Accepted-fmt path also falls through to the same
   loop gate @0x140193bf3->c1c, so a bad fmt-variant/chunk after a good
   fmt can still underflow.
   Data payload CLAMPED: [out+8]=declared r9d @0x140193c7b, alloc
   declared @0x140193ca3, copy iff declared<=remaining @0x140193cb7-cc
   (else alloc'd buffer left uninitialized, size field still declared);
   caller a9550 ignores al -> uploads declared size over zero/garbage
   PCM; dll remainder/overflow gates + USED alGetError backstop.
   [rbp-0xc] (r13b, copy-direction selector) written once (=0 @0x140193a0e),
   read @0x140193a7b/bee -> always read-mode in this fn; readers' write
   arms dead here. Do NOT claim bounded walk for 193960; header readers
   ARE bounded. Fix #165 (clamp skips + test al in a9550) verify-first. */


/* session288: OGG/Vorbis parser boundedness audit (mirror of session287 WAV).
   Stream struct (0x770, stack in cb460 @rsp+0x20, heap copy for decode):
   +0x00 rate dword (c2680 -> [rsi] @c7c51, 0->fail), +0x04 channels dword
   (id byte -> [rsi+4] @c7c2a), +0x08 bitpos?, +0x18/+0x20/+0x28 packet bufs,
   +0x30 callback ctx (0=memory mode in cb460 @cb4d0), +0x38 tell base,
   +0x40 CURSOR ptr, +0x48 base ptr, +0x50 END ptr (data+len @cb4cb),
   +0x58 len dword, +0x5c byte (streaming flag: ca400 early-out if !=0),
   +0x60 total samples, +0x80 scratch base, +0x90/+0x94 scratch cap used/cap,
   +0x98 EOF flag (helpers set =1), +0x9c error code, +0xa8/+0xac window
   sizes (1<<nibble), +0xb0 codebook count, +0x3f8 channel float* array
   (16 slots), +0x5e0 version/len?, +0x5e4 bytes, +0x6e3 flags,
   +0x6e4 bitcnt byte, +0x6e8 packet-pos (-1=none), +0x6ec ?, +0x6f0 ?,
   +0x6f4 bitbuf, +0x6f8 bitcnt, +0x6fa?, +0x764/+0x768 decode window.
   Byte readers (c2ab0 capture scan, c2680 read32, c2e70 read_byte) EVERY
   deref guarded cmp cursor<end (jae/jb -> EOF flag + byte 0): truncated
   file = value fail-closed, NO OOB read (contrast 193960 skip wrap).
   c2830 skip: cursor+=n then cmp<end sets EOF, cursor NOT clamped
   (detect-not-wrap; callers pass flagbyte<=255 / packet len).
   c7940 gates: channels 1..16 (0 fail @c7c2f, >16 err5 @c7c3a),
   rate>0 (read32 zero fail @c7c55), window nibbles 6..13 @c7cd6/e5,
   codebook/comment allocs capacity-gated @c7df4/c7e8e/c7f01.
   cb3b0 multi idiv edi @cb42f: edi=channels!=1 branch, <=16 by gate,
   negative-capacity path only; mono never divides.
   cb460 grow: signed esi (samples*ch) cmp/jle @cb5d0, doubling realloc
   @cb5e1, alloc-fail -> -2; overflow needs >2^31 samples (~13h mono).
   Shipped: 881 ogg all valid (1ch x95, 2ch x786; 44100x606/48000x275;
   4469..1350617 B). Fixes #122/#165 unchanged (caller-half + WAV-half);
   OGG internal walk bounded -- do NOT claim unbounded OGG parse. */

/* session290: refill decode inside device ticket TURN (not mutex).
   Lock identities (all = ticket lock object with cv@+0x50/serving@+0x98/
   next@+0x9c): device mgr+0x580 where mgr=app+0x2c8 => app+0x848;
   voice tail rsi=app+0x848 (same object, session274 'distinct' gloss
   corrected); 289870 rbx=[mgr+8]+0x580 (mgr+8=device). IO lock is a
   DIFFERENT object at app+8 (183600 rcx), fields +0x50/+0x98/+0x9c =
   app+0x58/a0/a4. ac120 holds TURN (not mutex) across aa310 sync refill
   decode a9940@ab2b5 (history-miss only @ab202); ac4f0 conversely
   releases mutex AND turn completes before ab5e0 load (REL only).
   Fix #7 premise refined: decode cost = main-frame + device-turn stall
   for all 22 device-ticket claimants incl voice tail. */

/* session291-294: lightning sfx init turn context (closes session290 flag).
   0x1402c81f0 (1774b, .pdata ..0x1402c88de): rcx=obj->rdi, rdx->rbx (device),
   r8->r14. ZERO lock-helper sites (95e8d0/f4, 95ec38, 95ebc4, 174f30/b0 census 0).
   3x 0x14020f8a0(r14, rbx+8, &keystr, &obj+0x10/+0x18/+0x20) with mesh keys
   meshes/lightning_state_01.mesh @0x140b60598 / _02 @0x140b60578 (@83b3) /
   _03 @0x140b605e0 (0x20f8a0 ring-scan insert, 467b, lock-free).
   Then 18x a9940(rcx=&obj+0x50..0xd8 step8, rdx=rbx+8, r8b=5, r9=&keystr):
   audio/fx5/lightning_close_01..06, _mid_01..06, _far_01..06 (.ogg 106-263KB).
   Callers (2 whole-text): game @0x1405e7d58 rcx=[r13+0x778] (after 2ca540 @d46),
   menu @0x1405f5e2b rcx=[r15+0xb4a08] (after 2ca540 @e19). Ancestor lock census
   (5e7b20/5f5c40/2c7350/2ca540/2c8ce0/20f8a0/27e980/27e4b0/a9940): all ZERO.
   Contrast session290: refill decode INSIDE device turn (ac120 claim..advance);
   this init decode is OUTSIDE any device turn -- sole serialization is the
   183600 io ticket claimed inside a9550 OGG arm @0x1401a9644 (rcx=r12=a9940 rdx
   =rbx+8=app+8 shape). Do NOT cite 2c81f0 as turn-held; do NOT fold into fix #7. */


/* session295-306: lightning-init re-entry reuse (closes session291-294 flag).
   a9940 (199b, ..0x1401a9a07): alloc 0x14 wrapper @0x1401a9964 (95ca68),
   zero [rax]/[rax+8]=0, byte[rax+0x10]=0 @0x1401a9975-7c, then
   8d93b0(holder, wrapper) @0x1401a9986 UNCONDITIONALLY -- no [holder]
   content test, no cache lookup (contrast 27e4b0 hash @0x14027e537).
   8d93b0 non-null arm: alloc 0x10 holder {ptr,refcount1? @+8=0} then
   jmp 8ecd40 (assign): decrefs old holder ([old+8]-- @0x1408ecd5d);
   at 0: if byte[buffer+0x10] (valid) -> alDeleteBuffers(IAT 0x140a977a0)
   @0x1408ecd8f + alGetError flush, clear valid, free buffer (edx=0x14
   via 95c65c @0x1408ecda7/c65c=jmp 15a780) + holder (edx=0x10); then
   [slot]=0 @0x1408ecdc3, [slot]=new + [new+8]++ @0x1408ecdcf-d2.
   Null arm (8d93b0 @0x1408d93fd): same decref/delete inline @0x1408d9405-56.
   So re-load REPLACES: old wrapper survives iff externally refcounted
   (ac300 copies holder @0x1401ac3ec/8ecde0, 289a10 temp @rsp+0x80);
   else deleted exactly once. Zeroing window [slot]=0 between old-free
   and new-store @0x1408ecdc3 is the only no-buffer instant (play fn
   289a10 null-skips @0x140289a41/4a -- silent, bounded; not claimed
   audible).
   2c81f0 (1774b): 3x 20f8a0 mesh keys + 18x a9940(r8b=5) @0x1402c8370..
   0x1402c88c2 into [rdi+0x50..0xd8] (close/mid/far 01..06). NO slot
   read/test in fn (census session300: every [rdi+..] is lea arg).
   Callers: game 5e7b20 @0x1405e7d58 (rcx=[r13+0x778]), menu 5f5c40
   @0x1405f5e2b (rcx=[r15+0xb4a08]); tails have NO early-out (5f5c40
   straight-line seeds incl 27e980 bulk @0x1405f5c78; 5e7b20 likewise;
   parents 83a7b0/84b0d0 single ret each). Parents reachable only
   virtually (0 direct call/jmp, 0 lea whole-text) -> fresh-object
   per entry vs embedded re-entry statically inseparable (session200
   menu-reentry claim stands as the re-entry witness; frequency
   unproven). Embedded audio objects: game+0x778 (inside 0xce7c0 game
   obj), menu+0xb4a08 (inside 0xccbe0 menu obj); ctor 5f3590 registers
   [obj+0x10/0x50/0x80/0xb0] sub-ptrs (95c928) -- holder slots live at
   +0x50 HEADER (first 0x10 holder is the +0x50 slot itself, NOT a
   sub-object; do not misread 5f3590 as per-slot registration).
   Play: 2c8ab0 (sole caller 140781630, game rcx=[rdx+0x778]
   @0x140781679; r8=[rdx+0x17c8] vol_state, rdx+=0x64d0 ctx) picks
   close/mid/far by dist2 (f64 4.0e6 @0x140bb4b00 <3500m^2 gate,
   12.25e6 @0x140bb4b18), rand%5 (9b379c, 0x66666667 div5) offsets
   +0xa/+0x10/+0x16 -> byte slots +0x50..+0xd8 EXACTLY the init range
   (max far: (4+0x16)*8=0xd8 @0x1402c8c48) -- no OOB slot; 289a10
   (437b) null-chain skips failed loads silently; 2c8ab0 tail frees
   only its stack temp (dec [rax+8] @0x1402c8c77), embedded holder
   untouched. Fade consumer 2c88f0 (2 callers 5ec437/5f6a0c):
   [rcx] vs [rcx+4] schedule, [rcx+0x310] decay *0.85 fugitive,
   bytes +0x8/+0x308 -- SAME lightning object (game+0x778/menu+
   0xb4a08), slots at +0x50 are the buffer holders within it.
   Fix #171 (optional skip-if-valid in 2c81f0 before a9940) is
   perf-only; do NOT fold into #7 (init-time, no turn held). */


/* session308 (2026-12-09 21:53 UTC) -- mount-ring writers + voice fetch derefs.
   Ring header rip-relative at 0x140cfed30 {arr+0x00, mod+0x08, base+0x0c, count+0x10};
   getter 0x140182900 (7 sites), inserter 0x140182970 dedup-append (4 sites:
   @0x140297f74 loop over [rdi+0xe8]; @0x140600d98 single concat;
   @0x140600f3c loop over [rcx+0x68] gated byte+0xf0; @0x140846cb1 single concat);
   resolver 0x140182dd0 mode5 last-wins loop @0x140182f30..0x1401830d5,
   empty-ring early-out @0x140182f1d-21. Count is data-driven, deduped,
   3 of 4 sites clear first -> vanilla live count expected 0..2.
   Voice fetch @0x14085fd1d-30: ContextInit result + iface ptr derefed
   untested (mov rcx,[rax] @fd2a; mov rax,[rcx] @fd2d; mov r10,[rax+0x58] @fd30);
   retry re-fetch same shape @0x14085fd6f-ad; abort tail @0x14086016f not covering fetch.
   See PROGRESS-D.md session308 entry. */

/* session311: stop-helper reset matrix + bdd0/d7e0 rendezvous shapes.
   audio_dual_holder_universal_stop (0x140559210): holder-A [obj+0x10] and
   holder-B [obj+0x18] are the sound-0x53/sound-0x55-loop objects of 0x14055a880
   (callers game &menu+0xbaca0/+0xbd320 pass the whole dual-emitter struct).
   Both arms: 3-null-gated Stop + flush + 0x1401a9b40 no-delete release
   (second arm tail-jmps the release). NO pitch/filter reset.
   audio_pool_slots_stop_detach (0x1408d8ad0): up to 4 pool slots stride 0x28:
   Stop + BUFFER=0 + active=0 + chan+0x30 backptr clear. NO pitch/filter reset.
   a9b40 (0x1401a9b40) clears [[holder]]+0 backptr only; frees 8B obj + 0x10
   holder at refcount 0; NEVER calls OpenAL (no alDeleteBuffers).
   bdd0 (0x14028bdd0): TWO ticket rendezvous per live slot (claim @be33,
   advance @bf44) -- gain+pitch run between them UNLOCKED; ad80 after #2.
   d7e0 (0x14028d7e0): ONE rendezvous per call (claim @d876, advance @d90d),
   gainless early-out paths still pay 1 (no dirty-check on [sub+8]). */


/* session314: .pdata-owner census of all 289 OpenAL IAT call+jmp sites
   (IAT 0x140a97748..0x140a97848, 32 imports by name). 49 owners, 0 ownerless.
   Only non-audio-named owners: mega 0x140790850 (8 sites, case-28 gain trio
   @0x140793581/5dd/63c/6ab + 4 flushes) and mega 0x1407425a0 (2 sites,
   listener @0x140748470/482) -- both already attributed inside.
   Per-owner alGetError: aa310 30/63, abbd0 15/32, ab5e0 9/18, poolB-cf2 6/12.
   No hidden audio functions exist in other workers' code (statically closed).

   .pdata FRAGMENTS (unwind chunks, NOT entries -- 0 callers, fallthrough-only):
   - poolB update 0x1401a9c40..0x1401a9fa1 (865b, single entry @c40, single
     ret @fa0): c40(18b prologue) c52(160b head: out-of-range stop
     Stop@cb7/BUFFER=0@cce/a9bb0@ce2) cf2(558b loop: grab 8d9070@d87,
     POSITION@dbf GAIN@dea LOOPING@e0d Play@e1c erase@efa) f20(32b
     epilogue-branch) f40(97b tail: STATE poll@f5b, detach@f93).
     Loop: enter fallthrough @cec->cf2, iterate jmp @f02->d10, exit jbe @cec->f20.
   - 74b refcount-zero free tails (identical shape, holder reg differs):
     @0x1401a9a37 (parent 0x1401a9a10), @0x1408ecd74 (parent shared tail
     0x1408ecd40), @0x1408ece19 (parent 0x1408ecde0 inline arm).
     Shape: wrapper test -> valid-byte gate -> alDeleteBuffers+flush ->
     valid=0 -> free(0x14) -> free(0x10). */


/* session321: OpenAL parameter census (all 289 sites, objdump+pefile).
   alSourcei(36): BUFFER 0x1009 x14, DIRECT_FILTER 0x20005 x8, LOOPING 0x1007 x7,
   SOURCE_RELATIVE 0x202 x5, BYTE_OFFSET 0x1026 x2.
   alSourcef(29): GAIN 0x100a x17 (+far @ab9e0 = GAIN branch), PITCH 0x1003 x5,
   MAX_DIST 0x1023/REF_DIST 0x1020/ROLLOFF 0x1021 x2ea.
   alGetSourcei(10): STATE 0x1010 x6, BYTE_OFFSET 0x1026 x2, BUFFER 0x1009 x1,
   PROCESSED 0x1016 x1. USED 9/10 (sole dead = c1b0 @0x14028c319, fix #130).
   alSource3i(8): AUX_SEND_FILTER 0x20006 x8. alSource3f(6): POSITION 0x1004 x6.
   alFilterf(2): GAINHF=2. alListener3f/fv: 0x1004/0x100f. alDistanceModel: 0xd003 x2.
   Counts all 1 (Gen/Delete lea sites = drained-loop-count+1 == 1).
   AuxSloti send index = 1 at all 4 sites. PoolD queue writes RELATIVE=0
   @0x1401aade2 (only 0x202=0 site; pool init writes 1, poolB absolute).

   a9550 dispatch (CORRECTION to session~20 line-642 gloss): CONTAINS via
   SSE strstr 0x14099f958; second test sub/cmp-1 @0x1401a95ac-b1 (and WAV
   twin @9757-5c) is DEAD (offset -1 unreachable post-NULL-test). No end/len
   check. ".ogg" anywhere -> Vorbis arm; ".wav" anywhere -> WAV arm; else
   no-suffix leak exit @0x1401a9856. Case-sensitive (uppercase leaks).
   edc0 @0x14031edc0 gate is PREFIX (5-byte loop from offset 0 @ee20-36). */


/* session323: edc0 / a980 / 212050 provenance (objdump+pefile).
   Ring entry (0x30 stride, base=[rsi], idx slot):
     +0x00 char* name (hash key; copied to local mm_string for 27e6e0)
     +0x08 u32 name_len
     +0x10 u8* data (cb460 source; offset at +0x18)
     +0x18 u32 data_offset/len ([rbp+8] in 27e6e0, rbp=entry+0x10)
     +0x20 char* gated_ptr (compared from offset 0 vs ".ogg\0";
           writer = def builder, J-lane; NOT in postinit/edc0)
   Ring header {+0 base,+8 modulus,+0xc head,+0x10 count}, passed as
   edc0 r9 (rsi). Postinit: r15=[rbp+0x7f]=caller arg7 [R+0x30] value
   @0x14031e371, forwarded mov r9,r15 @0x14031ec68. Frame: entry rsp R,
   8 pushes, rbp=R-0x4f. Arg5 byte [rsp+0x20]=R+0x20, arg6 ptr [rsp+0x28].
   a980 (0x14031a980..0x14031ab8b): name-keyed 27e4b0 register, NO gate.
   212050: last-dot + substr(17bc40) + NUL-inclusive compare = true
   suffix test; 3 callers. Template for fix #87 leg 3. */


/* session330: bfd0 [chan+0x54] lifecycle + c390 range trace (objdump+pefile).
   c390 (0x14028c390..0x14028c47b): factor clamp [0,1] @0x14028c43e-4d
     (xmm0=1.0), *gain_scale [chan+0x38] @0x14028c450, floor comiss
     @0x14028c455 (ja @c468), ceiling comiss xmm0(1.0),xmm1 @0x14028c468
     => return in [0,1.0] for finite inputs; NaN only via denom==0.
   bfd0 (0x14028bfd0, 2 callers b2e0 @0x14028b4b0 / b5c0 @0x14028b637):
     base = max(dmax^2-dist2,0)/dmax^2 * [chan+0x40] @0x14028c054-05e
     (quadratic, cvtpd2ps, no sqrt); *0.5 [0x140bb413c] per strictly-
     louder same-id competitor (cell-ptr self-exclude @0x14028c0cb);
     store [chan+0x54] @0x14028c198 unconditional.
   [chan+0x40]: create-verbatim @0x14028b3d9 (no clamp; cf. [chan+0x38]
     clamp01). [chan+0x54]: create-seed 0; Lua Update never touches
     +0x40/+0x54 (@0x14033bc27/2d writes +0x30/+0x34 only).
   Consumers (3 NaN fates): b5c0 kill = exact 0.0 only (ucomiss jp+jne
     @0x14028b665-66a; NaN kept); b5c0 play gate byte+0x44/finish @
     0x14028b687-69b; b2e0 max-scan ordered comiss @0x14028b4dc/508
     (seed FLT_MAX [0x140bb4e4c]=0x7f7fffff). See fix #96 refinement. */

/* session332-338 (2026-12-09 22:24 UTC): poolA steal bookkeeping.
   ac300 grab (0x1401ac300): Stop @ac3d9 -> ecde0(&slot+8) @ac3ec ->
   BUFFER @ac416 -> 8B cell alloc @ac434 -> 8d92c0(&slot+0x18,cell)
   @ac44f (allocs 0x10 {cell,0}, tail-jmp 8eccd0: dec old holder
   @ecced, free cell+holder if 0 @ecd06/15 WITHOUT clearing cell[0],
   [slot+0x18]=new @ecd22/2e) -> [cell[0]]=slot @ac45c -> a9aa0
   @ac469 -> 8d9250(arg5=&caller_out_field,&slot+0x18) @ac47a
   (arg5 home = caller [rsp+0x20] = ac300 [rsp+0x90]).
   Slot layout (ctor 8ecc90): +0 id, +4 gain=1.0f, +8 buffer-holder,
   +0x10 pool-base P, +0x18 playback-holder, +0x20 active byte.
   ac120 finish: 1a9b40(&slot+0x18) @ac254 CLEARS cell[0]=0 @1a9b59
   before dec/free -- bdd0 walk then sees 0 and skips (3 tests).
   Steal path (8eccd0/8d9250) never clears cell[0].
   Owner fields holding the holder: chan+0x68 (positional, via c1b0
   arg5 &chan+0x68 @c254), subslot+0x18 (env, via 289fb0 8d9250
   @28a008), emitter [rbx+0x10]/[rbx+0x18] (55a880/563f40), temp
   fields (splash/3660, released immediately). After steal, owner
   refcount >=1 keeps holder+cell alive; [[[owner_field]]] walks in
   bdd0 @bea3-bebc / d7e0 @d8c1-e8 / 55a880 @b323-33d / 563f40
   @6416e-85 resolve to the STOLEN slot and write gain (+pitch in
   bdd0) to the new occupant's source until owner replays/stops.
   b5c0 order: bfd0 loop @b620 -> kill/play scan @b650 -> c1b0
   @bcb6 -> bdd0 @bcd8 (rewalk happens after rebinds in-frame;
   stale only for chans c1b0 skipped: beaten-max @bca2 jbe /
   byte+0x44 gate @b687). See PROGRESS session332-338 + fix #183. */


/* session341-343 (2026-12-09 22:28 UTC): cell[0] reader map + fix #183 pair requirement.
   Works txn-verified raw (session341_out/session342_out/session343_out):
   - bdd0 gain+pitch, d7e0, 55a880 A/B, 563f40 resolve [[[owner]]] 3-deref with a null
     test per deref; cleared cell[0]=0 -> pitch je @0x14028bef2 skips too. 289870/289a10
     read only NEW cell (r14=[r15] @0x1402898c5). ac300 scan2 @0x1401ac3b9 compares
     [slot+8] buffer holder, NOT [cell] -- clear-store cannot affect reuse.
   - 289fb0 seek tail @0x14028a0d5-dc: 3 derefs, ZERO tests -- the ONE reader the
     #183 clear would fault (stolen + seek-pending). Fix #183 ships as clear(8eccd0)
     + 3 tests(289fb0) pair, or not at all.
   - Assign family: 8eccd0 @0x1408eccd0 sole clear site for poolA path (2 tail-jmp
     callers @0x1408d9266/@0x1408d92fe); inline null arms @0x1408d92a8 (8d9250),
     @0x1408d9336 (8d92c0), @0x1408d9396 (8d9350) same shape/no-clear -- optional.
   - b2e0 78-site census: arg48/field40 + arg38/gain both verbatim xmm stores at
     every site (only [chan+0x38] clamp01'd inside b2e0 @0x14028b321); discharges
     fix #96(b)(ii) premise question. See PROGRESS session341 + fixes #183/#185. */


/* session346 (2026-12-09 22:39 UTC): #157 purity + byte+0xd dead-seek closures.
   Works txn-verified raw (session346_out/session347_append.py):
   - 0x1405f2e20 (40B): [rcx+0xbb9f8] -> dword==4 -> [rax+0x90] -> [rax], null-tested,
     ret 0 on any null. Pure, no stores/calls/locks. 5 direct callers whole-text
     (voice x2 @860061/72, mega @75817d/863166/864219). Fix #157 hoist discharged.
   - Env subslot ctor 0x140289f80 (callback r9 in ring-init 0x14028dca0 @28dcc2/e4,
     edx=0x20/r8d=3): xor edx; [rcx+4]=edx; word[rcx+0xc]=dx (zeroes playing+seek);
     [rcx+0x10]=rdx; [[rcx+0x18]]=rdx. byte+0xd NEVER written nonzero anywhere
     (whole-text 28-hit census: 3 non-audio copy/state stores + @a0d1 clear);
     289fb0 seek tail (@a053/@a0e8 BYTE_OFFSET) unreachable dead code.
     Fix #183 pair retracted -> clear-only eligible in 0x1408eccd0.
   - BYTE_OFFSET 0x1026 census=4: reads @1aaf86/@2896c1, create-reset @1ab977,
     dead seek @28a0e3. See PROGRESS session346 + fixes #157/#183/#186. */

/* ---- session348-352 (fix #140 inheritance matrix + dll setter acceptance) ----
   poolA (0x1401ac300 grab + 0x1401a9aa0 play) inheritance, byte-complete:
   grab writes Stop/BUFFER/gain/LOOPING/Play ONLY. Finish (ac120
   @0x1401ac222-254) BUFFER=0 + 0x1401a9b40 release -- pitch/filter survive.
   +--------------+--------+--------+--------+------------------------------+
   | caller       | PITCH  | DIRECT | AUX    | note                         |
   +--------------+--------+--------+--------+------------------------------+
   | 289870       | clamp  | 0      | 0,0,0  | full overwrite post-return   |
   | 289a10       | 1.0f   | 0      | 0,0,0  | full overwrite               |
   | 289bb0       | clamp  | 0      | 0,0,0  | full overwrite               |
   | 28c1b0 (c1b0)| NEVER  | filter | aux0   | via ad80; pitch hole (fix#140)|
   | 1e3660       | NEVER  | NEVER  | NEVER  | inherits all                 |
   | splash 83a28f| NEVER  | NEVER  | NEVER  | inherits all                 |
   +--------------+--------+--------+--------+------------------------------+
   c1b0 callers: b2e0 @0x14028b51c (next: 8e14a0 assign -- pitch inherits
   until first bdd0) / b5c0 @0x14028bcb6 (next: bdd0 @0x14028bcd8).
   Dll acceptance (OpenAL64.dll):
   - alSourcef wrapper @0x18001a130 -> inner @0x180013550 (jump table
     byte @0x180014158 / idx @0x18001410c): PITCH 0x1003 -> arm
     @0x180013686 (store cell+0), GAIN 0x100a -> arm @0x18001373d
     (store cell+4). Both: comiss 0,value; jb reject (negative AND
     NaN rejected, stale kept; NO _fdtest, NO upper bound => +inf
     stored). Bounded arms exist elsewhere (360.0 @0x180076188 for
     cell+0x14 arm @0x180013614; 1.0 @0x1800731d0 for cell+8 arm
     @0x1800138ed).
   - alSourcei wrapper @0x18001a480 -> inner @0x180014630: DIRECT_FILTER
     0x20005 arm @0x180014f8f: lookup 0x180013460 miss -> err 0xa003
     @0x18001501e (cell unchanged); id 0 -> unity defaults
     cell+0x98=1.0,+0x9c=1.0,+0xa0=5000.0,+0xa4=1.0,+0xa8=250.0
     @0x180015046-76 ([0x180076180]=250.0). Invalid filter id can
     never be stored; inherited DIRECT is always the live shared
     filter object (id valid) or 0/unity.
   See PROGRESS session348 + fixes #140/#187. */

/* session354-361 (2026-12-09 22:52 UTC): voice DSP manual gain + dll LINEAR model.
 * Dispatcher-head register consts (mega 0x14085f6a0, only writes head..gain):
 *   xmm13 = 1.0f [0x140bb434c] @0x14085f778
 *   xmm14 = 500.0f [0x140bb4cb8] @0x14085f781
 *   xmm15 = 0.0 @0x14085f78a (xorps); xmm9 = 2.0f [0x140bb4698] @0x14085f78e
 * Voice positional gain (byte[chan+0x64]==1 only):
 *   xmm6 = clamp01( ([ev+0x38] - 15.0f[0x140bb4b24]) / 500.0 )   ; maxss xmm15 / minss xmm9
 *   xmm6 = (xmm6 + 1.0) * 1.5f [0x140bb44b0]
 *   noise thresh xmm7 = (1.0 - [chan+0x68]) * 10.0f [0x140bb4ad4]  ; ev+0x48 in [0.015,0.5] clamped channels
 *   per-sample: buf = clamp16( buf*gain ) + smoothing + dither; noise(xmm13) > xmm7 => buf /= 3
 *   pitch divisor edi = 2*(int16)( [chan+0x68]*1920.0f[0x140bb4cf8] + 128.0f[0x140bb4c40] )
 * PoolD queue (aa310 tails, both paths): MAX=[chan+0x50]=ev+0x38, REF=MAX*0.2f (xmm7 [0x140bb3ff0]=0.2),
 *   ROLLOFF=1.0f (xmm9 [0x140bb434c]); model AL_LINEAR_DISTANCE_CLAMPED 0xd003.
 * Dll mixer per-model dispatch @0x180029c43 (ecx=model; src+0x1c=REF,+0x20=MAX,+0x24=ROLLOFF,xmm6=dist,xmm11=0):
 *   0xd000 (NONE/0)            -> gain 1
 *   0xd001 (INVERSE)           -> REF/dist pow path @0x18002a213 (not dumped)
 *   0xd002 (LINEAR)            -> clamp(dist,REF,MAX); pow(clamped/REF, -ROLLOFF), call 0x18006dbe0=powf @0x180029cfc
 *   0xd003 (LINEAR_CLAMPED)    -> clamp(dist,REF,MAX); powf(clamped/REF) @0x180029ee9..f02 same clamp+jump;
 *                                 exe value is 0xd003 (alDistanceModel sites, session233) => pow(clamp(d,0.2R,R)/(0.2R), -1)
 *   clamp is maxss(-1 reflected?) via maxss xmm11(0),xmm6 then minss MAX @0x180029cad-cb2;
 *   ja past MAX -> @0x180029e54 (gain path with dist clamped to MAX).
 * Consequence: positional voice = manual (0.5..1.5)*(0.5..3.0) [ev+0x38 in ~15..515] x scalar
 *   [rsi+0x74]*[rsi+0x64] x poolC-float(=1.0) x dll pow(clamp(d,REF,MAX)/REF,-1) -- double attenuation;
 *   ev+0x38=15 => MAX=15, REF=3: silent beyond d>=15 (pow=1/5 at REF boundary... clamped dist>=REF => gain<=1,
 *   at d>=MAX gain=1/MAX*REF=0.2). ev+0x38<=15 => clamp01 term =0 => manual gain 1.5x floor.
 * Fix candidates in PROGRESS-D #188 (not applied).
 */

/* session363 block: voice pitch divisor + normalize fates (scratch session363_out.txt). */
/* Voice pass-2 pitch: ecx=cvttss2si([chan+0x68]*1920.0f[0x140bb4cf8]+128.0f[0x140bb4c40])
 *   @0x14085ff27; r15w=neg16(lo16 ecx), edi=(int16)ecx-(int16)r15w @0x14085ff37-48.
 *   edi=0 iff v=(int16)ecx in {0,-32768} (neg16(-32768)=-32768 wraps). Reachable:
 *   NaN/+-inf [chan+0x68] (cvtt indefinite 0x80000000 -> v=0), trunc(x*1920+128) mod 65536
 *   in {0,32768} (e.g. x=17.0 exactly -> v=-32768), x in (-129/1920,-127/1920).
 *   idiv edi @0x14085ffac has NO zero test; pass-2 gate is only outlen>=2 (test
 *   0xfffffffe,edx @0x14085ff2e-31, edx=[rbp-0x40]). Fix #190.
 * Sender ev+0x48: relay1/3 non-pos = 0.0 (xorps xmm4 @0x14085666a -> [rsp+0x30] @777f/8ce);
 *   relay2 positional = xmm12(1000.0 [0x140bb4ce4] @0x14085f797) - [r8+0x14] @0x140856812.
 *   No clamp on the relay path. [r8+0x14] semantics = net lane F (un-traced).
 * vec3_normalize_in_place 0x140175690 fates: len2=sum-sq; comiss len,0 jbe (1,0,0) @f3-f6.
 *   zero->(1,0,0); NaN comp->len NaN->jbe taken (unordered CF=ZF=1)->(1,0,0);
 *   inf len->finite comps 0, inf comp NaN. Listener use @0x1407483ed/3fa signed-flip @74840c+.
 */

/* session365 additions (device-init failure chain, fix #80/#192):
   - abbd0 (934b): exactly 2 test eax (lock helpers @abc27/abf0d); Open @abc79->[r14]
     @abc7f, Create @abca8->[r14+8] @abcae, MakeCurrent @abcbc, GetIntegerv @abcdf
     out [rsp+0x30] write-only (seed @abcc8 + lea @abccd, never read); GenFilters
     @abebb unflushed before Filteri @abed2; sole caller 0x1401bd750 @bd790 ignores.
   - dll legs (exe inputs): Open backend-absent 0xa004->global @d4c3/d503 -> NULL
     @d509; Create NULL-dev 0xa001->global @cc84/ccd7 -> NULL @cd0c; MakeCurrent(NULL)
     -> AL_TRUE detach @cda0/cee9; GetIntegerv count1 @e990 (exe-irrelevant);
     Destroy/Close NULL -> list-miss no-deref. aba70 callers = 3, all in abbd0.
   - alcGetError NOT imported (dll export @0x18001e2b0); exe strings for device
     failure = 0. Fix #80(a) use-GetIntegerv-result higher value than (b). */

/* ---- session367: WAV parser cursor audit (0x140193960) ----
   Dual counters: stream {ptr,[+0x8] cursor,[+0x10] remaining i32} guarded reads
   (193d50/193f20, per-field cmp/jb) vs main {rdi/[rbp-0x18] cursor, ebx/[rbp-0x10]
   remaining u32}; main guards test ebx only, never rdi.
   Escape shapes (capped sim session367g): fmt size 0 / 0xfffffff0, JUNK size
   1000-truncated / 0xfffffff8 -- ebx stays small-positive, rdi goes ~4GB OOB,
   subsequent guarded id reads are OOB reads. Data copy clamped @0x140193cb7-b9.
   Write arm @0x140193b07 dead ([rbp-0xc]=0 @0x140193a0e). Shipped wav=0. Fix #165. */

/* session368: relay2 speaker ring-holder (feeds ev+0x48 = 1000.0-[holder+0x14], fix #190).
   Holder = [[arg3(r15)+0xcd030] ring slot] (fetch @0x1408566b2-d5; null slot -> r9).
   Layout (reads in relay window): +0x10 float range (relay1 divisor @0x140856616,
   relay2 ev+0x38 @0x14085683c); +0x14 float (relay2 ev+0x48 subss @0x140856812);
   +0x18/+0x1c/+0x20 float position; +0x24 dword speaker id (gate @0x140856710-27:
   -1 or own [r13+0x80] -> positional, else plain).
   Writers: whole-text [reg+0xcd030] stores = 0 (callee-fill via lea @0x14086c8f0);
   candidates vetted: @0x1408689b3 REFUTED (fresh 0x18 type-0x65 event);
   @0x140869648 UNPROVEN ([r14+0xce150] +0x10/+0x14 from [rdi+0x900], range [2.0,+inf)).
   edi==0 bands (ev+0x48): cell-exact [holder+0x14]=983.0; 55 in [0,2000] sweep; NaN/inf. */

/* ---- session369-381 (2026-12-09 22:52): speaker ring writer hunt (closes session368 debt) ---- */
/* Heavy fn 0x14086a4c0 (game_state_fixed_step): per-frame speaker-ring maintenance.
   - Eviction loop @0x14086c630: ring @[r15+0xcd048], entries -> [r11]->obj (r12);
     id-match scan @0x14086c670 over [r15+0x120d0] ring; mode-5 gate on [rsi+0xe0];
     erase via 0x1408cc4e0 @0x14086c774 when holder null/refcount==1; else copy arm.
   - Copy arm @0x14086c77e-820: dest = [rsi+0x148] ring entry (0x30 stride);
     +0x00/+0x04 dword, +0x08 double, +0x10 DWORD, +0x14 BYTE (from [r12+0x14]),
     +0x18/+0x20/+0x28 qwords -- verbatim copies from r12 (cd048 pointee).
   - cd030 eviction @0x14086c8f0-ca53: ring [r15+0xcd030] refcount==1 drain
     (dec @0x14086c93a, free 0x30+0x10 @0x14086c988/995, shift-remove @0x14086c9e0-ca42).
   - Alloc blocks: @0x14086be55 (0x30 type5 vt 0x140b76530 -> [r13+0x108]+0x18 ring,
     +0x10 DWORD from [rax+0xce55c], +0x14 WORD) and @0x14086bf97 (0x38 type 0xb
     vt 0x140b4b478 -> [r12+0x18] ring). Neither writes relay floats.
   - ZERO movss [reg+0x10]/[reg+0x14] float stores in the whole fn.
   Relay holder ([r15+0xcd030] ring, read in dispatcher mega 0x14085f6a0):
     +0x10 FLOAT (divss divisor relay1 @0x140856616; ev+0x38 source relay2 @0x14085683c),
     +0x14 FLOAT (subtrahend relay2 @0x140856812: ev+0x48 = 1000.0 - [r8+0x14]),
     +0x18/+0x1c/+0x20 FLOAT pos, +0x24 DWORD speaker-id (gate @0x140856710-27).
     NO float writer found (948 +0x10 / 1080 +0x14 movss stores whole-text censused;
     mega-vicinity only @0x14085caa9 + @0x14086962b/648 vetted session368).
     => Different struct from copy-arm dest (BYTE +0x14 vs FLOAT +0x14). Do not merge.
   Tickmain r8 (carrier arg3): home [rsp+0x18] @0x14084cc85 -> [rbp+0x50] @0x14084d0e4.
     Dispatch: frame-tick lea [rsi+8] @0x1408e0b02 -> dispatch r14 @0x14084d39e ->
     tickmain r8 @0x14084d4a6 (verbatim inner-app+8). Worker: r8=[task+0x98]
     @0x140849743 (install displacement-negative; session28/63 stands).
   0x1408cc4e0 ring-erase: dec [holder+8] @0x1408cc513, free 0x30+0x10 @0x1408cc531/53e,
     shift-remove @0x1408cc562-594, shrink tail-jmp 0x1408e2260 @0x1408cc5d9. Callers=3.
*/

/* ---- session383 (2026-12-09 23:24): lightning flash object lifecycle ----
   Ctor 0x1402c8070 (entry after int3 pad @0x1402c806d-6f, ret @0x1402c81ee;
   distinct from loader 0x1402c81f0 whose head window overlaps in dumps):
   [obj+0x04]=0xf @0x1402c8082 (flash cycle length); ring-inits
   0x14095c9f8: (+0x10, edx=8, r8d=3) @80a9, (+0x50, r8d=6) @80df,
   (+0x80, r8d=6) @8101, (+0xb0, r8d=6) @8123 (holder triples close/mid/far);
   [obj+0x28]=0 @80af; 0x140176860(&[obj+0x2c]) @80ba; name @0x140b60548
   string via 0x1402ac920(&[obj+0xe0]) @81a5 ([obj+0xe0] = pos-holder
   derefed every play as [[obj+0xe0]] @0x1402c8af5).
   Fade defaults: [+0x310]=0.5f @81ab, [+0x2f8/2fc/300]=100.0f @81b5/bf/c9,
   bytes [+0x8]/[+0x308]=0 @81d3/d7. Callers=2: game [rsi+0x778] @0x1405e6c5c,
   menu [rdi+0xb4a08] @0x1408994bd.
   Fade update 0x1402c88f0 (pad @88e9-ef, ret @8aa4): gate [obj]vs[obj+4]
   jae->pure-decay @88fe; rebuild v=(rand&0x7fff)/32767.0*0.99999+1e-5
   @8909-3b -> [+0x2f8/2fc/300]=v*100*900, [+0x304]=v*10000 @8956-6e;
   %5 block @8976-8a25: [+0x28]=rand%3, trig [+0x2c/34/44/4c], zero
   [+0x30/38/48], [+0x3c]=1.0f; last-tick override 90000/10000 @8a3e-66;
   [obj]++ @8a69-6d; decay [+0x310]*=0.85/call @8a77, clear-on-<1e-4
   @8a87-98. Callers=2 (@0x1405ec437 game, @0x1405f6a0c menu).
   Play 0x1402c8ab0 reset head @8ad3-eb ([obj]=0, bytes=1, [+0x310]=1.0f)
   synchronizes the fade; sole caller chain 781630 (1 caller @0x1408643f9)
   -> net dispatch case, game-side strike position. Menu lightning has
   load+fade but NO play (no 2c8ab0/781630 ref on menu obj; whole-text
   [reg+0xb4a08] refs = 6, none a play call). Do not merge game/menu objs.
*/

/* ---- session384 (2026-12-09 23:32): env-stop ac120 amplification ----
   a160 (0x14028a160) cost stack per PLAYING subchannel stop:
   ticket rendezvous (ACQ @0x14028a1a7 + advance @0x14028a245) + Stop/flush
   @0x14028a219/21f + release 0x1401a9b40 @0x14028a229 + counter dec
   @0x14028a232 + FULL ac120 @0x14028a27f (its own rendezvous pair + dt
   @0x1401ac1a4-e7 + poolA x24 poll @0x1401ac20c + poolB 0x1401a9c40
   @0x1401ac275 + aa310 @0x1401ac28e). ac120 direct sites whole-text = 6
   (tick x5 in 0x1408e08d0 + a160 sole non-tick site). Cadences:
   d7e0 gain-death @0x14028d842 (per-frame-class flap bound: stop+ac120
   alternating with fb0 start+ac300 grab) and d2d0 exit @0x14028d309/339
   (up to 6 subs x 3 layers = 18 a160/ac120 per exit; d2d0 callers = 15
   virtual_24 exits/dtors). Negative bounds: a2b0 (0x14028a2b0..510 census),
   559210, 8d8ad0, abf80 (0x1401abf80..ac11f) contain ZERO ac120 calls;
   fb0 start (0x140289fb0) likewise never calls ac120. Fix #197 (verify-first):
   drop a160 tail ac120; slot reuse is ac300-grab-side, tick ac120 covers
   the same arms next frame. Fix #9 does NOT subsume this (eps-crossing
   still pays a160+ac120).
*/

/* ---- session385-389 (2026-12-09 23:31): buffer lifecycle census + voice-create decode ----
   IAT gen/delete census whole-text (session385_out, pefile 32-import map):
   alGenBuffers @0x140a97820 = 2 sites (a9550 @0x1401a9588 first-after-homing,
   a9890 @0x1401a98bf); alDeleteBuffers @0x140a977a0 = 7 (a9550 USED guard
   @0x1401a982e, a9890 USED guard @0x1401a990a, a9a10 @0x1401a9a52, helpers
   @0x1408d942c/b1, assign-tail @0x1408ecd8f/e34); alGenSources @0x140a977c0
   = 4 (abbd0 loops @0x1401abd18/b82/dc8/e38); alDeleteSources = 4 (abf80
   @0x1401ac018/038/058/088). No third buffer owner; fix #87 surface unchanged.
   Voice-create blocks (retires "unknown-case" @0x14085f159): absent-create
   ring scan [r13] div [r13+0x18] stride 0x20 -> mm_string -> 0x14023fa20
   lookup (census=2) -> ac6a0 create -> [player+0x78] assign via 8eca40;
   join block identical shape via 17b450 name. Lookup result untested before
   +0x78 store both sites (23fa20 find-or-create? open). Asset scan corrected
   (session389): rom/audio 881 OGG = ch2 786 / ch1 95, rates 44100x606 +
   48000x275, 0 WAV shipped; session388 idx+9 counts are a version-field
   artifact -- do not cite. Stereo->a9890 relabel bound: 27e6e0 size =
   ch*frames*2 (@0x14027e808-0c) into MONO16 a9890; raw-arm routing via
   edc0 [entry+0x20] gate unproven (J-lane provenance). Fixes #88/#199.
*/

/* ---- session391 (2026-12-09 23:34): 23fa20 find-or-create contract (closes session385 open) ----
   0x14023fa20 network_remote_player_get_or_create (.pdata ..0x14023fb9b, 0x17b):
   ring api+0x1d8 {arr,mod+0x1e0,base+0x1e4,count+0x1e8}; scan word[rec+0x80]==dx
   @0x14023fa7c. Hit @fb86 -> recompute slot @fb91 jmp shared tail @fb61.
   Miss/count==0 -> alloc 0xc0 (095ca68, NEVER returns NULL: retry loop
   @95ca87-8a, new-handler @95ca73-7d, int3 trap stubs @95ca92-9e) + memset
   @fab1 + base ctor 23f880 @fab9 (rax=this @f920) + push (grow floor
   mod>=0x20 @fad8-df, so div @faff/fb91 never by zero on found paths).
   Create-only stamps: +0x80 id @fb09, name string +0x88/+0x90 @fb13-3e,
   flag bytes +0xa1=r9b @fb44, +0xa2=arg5([rsp+0x70] callee) @fb50,
   +0xa3=arg6([rsp+0x78]) @fb5b. Hit restamps NOTHING.
   Shared tail @fb61 (both arms): frees caller name buffer [rdi] via
   0x1409b6ac0 @fb69 + [rdi+8]=0 @fb6e (move semantics), rax=rbx @fb72,
   single ret @fb85. => return always non-NULL; mega create sites
   (@85f144 absent, @8601cb join) store [rbx+0x78] untested safely.
   Supersedes session385-389 block "(23fa20 find-or-create? open)" and
   agrees session136 block + A SYMBOLS-A:668 addendum. Fix #200.
*/


/* ---- session393-400 (fix #190 sender leg): relay2 holder +0x14 writer chain --
   Relay holder = [[game+0xcd030] ring] entry (0x30 obj), fetched @0x1408566b2-d5
   (null cell -> r9d=0 @6da -> [r8+0x14] would fault; ring walk pre-checks
   holder/[obj]/[obj+8]!=0 @c65a-7b3-shape in light tick).
   Creation (ONLY path): light-tick copy block @0x14086c77e-816 --
     grow 0x1408e5280 @c79b when [rdi+8]==0 (rdi=cd030-slot obj ring),
     new-entry init: [rcx+0x8]=0 @c7c3, [rcx+0x10]=0 DWORD @c7c7,
     [rcx+0x14]=1 BYTE @c7ca, [rcx+0x18/20/28]=0 qwords @c7ce-d6,
     then field copy from cd048 pointee r12 ([r11] of r14=game+0xcd048 ring):
     [+0]=[r12] @c7de, [+4] @c7e5, [+8] qword @c7ef, [+0x10] DWORD @c7f9,
     [+0x14] BYTE @c802, [+0x18/20/28] qwords @c80a/813/81c.
   cd048 entries: pool of 0x38 objs (vtable 0x140b4b478). Sole creators:
     (a) @0x14086bf92 (light tick): alloc 0x38, [rax+8]=0xb @bfc7?,
     zero +0x10/18/20/28/2c @bfba-cb, then [r15+0x10]=[r14] @bfd7,
     [+0x18]=[r14+8] @bfdf, [+0x20]=[r14+0x10] @bfe7, [+0x2c]=edi=[r14+0x30]
     @bfeb, [+0x30]=esi=[r14+0x34] @bfef -- qword/dword copies, never floats.
     (b) factory @0x14022a0a7: alloc 0x38, [rax+8]=0xb @a0bb, vt @a0c3,
     zero +0x10/18/20 (r14=0) @a0cd-d5, word+0x28=0 @a0d9, [+0x2c]=0 @a0de.
   Record ctor 0x14023f880: qword-zero +0x10..+0x70 @f89b-cc, string-init
     @+0x88, holder [rax]=0 @f8e0 (rax=&rec+0x78), word+0x80=0 @f8e3.
   Censuses closing the leg: movss[mreg+0x14] in 0x14086b000..0x140870000 = 0;
   xmm stores to record +0x10/+0x14 in 0x14023f000..0x140241000 = 0;
   0x30-family @14086be50 writes +0x14 as WORD peer-id @be8b (guard-code, not
   the relay holder -- different pool [r13+0x108]+0x18 ring; do not merge).
   => [holder+0x14] as float is 0.0 (byte 0) or 1.4e-45 (byte 1); [holder+0x10]
   is a DWORD copy (record qword low half). ev+0x48 = 1000.0-[holder+0x14]
   = 1000.0 always (edi=39168, safe). #DE bands from fix #190 reachable only
   via malformed ev+0x48 sender bits, never via honest relay2.
   Supersedes session368 "NO float writer found" open status for +0x14;
   [holder+0x10] DWORD-copy finding new (relay1 divisor @0x140856616 reads
   [rbx+0x10] dword as float -- same byte-copy caveat, range==0.0 bits).
   Fix #201 (documentation): #190 guard downgraded to malformed-sender-only.
*/


/* ---- session402-407: lowpass routing raw re-dumps + positional/shutdown censuses --
   0x14028ad80 (audio_channel_apply_lowpass_filter): full body 0x14028ad80..0x14028af80
     (pefile .pdata), ticket REL @0x14028ae07 before any AL; 3 IAT sites total
     (alFilterf/alSourcei/alSource3i), ZERO alGetError. gainhf =
     clamp(1-dist/300.0, 0.1, 1.0) * (chan+0x58 byte ? [blend+0x2c] : 1.0),
     [0x140bb4c80]=300.0f, [0x140bb3f50]=0.1f (session405 pefile).
     chan+0x58 byte writers: 0x14028962b (=1 if currently 0), 0x14028b416
     (=al from [rsp+0xc0]), 0x1402892d0 (=0). blend+0x2c (=pos+0x114) writers
     in 0x14028xxxx: only ctor 0x14028b17c (1.0) -- no non-ctor displacement
     writer found (whole-text [reg+0x114] stores = 80, all other structs;
     [reg+0x2c] stores in range = 4 incl. envmgr ctor constants) -- the
     >1.0 GAINHF path is statically dormant (fix #97 second half unchanged).
   0x14028af80: same 3-site shape, value [blend+0x2c] @0x14028b007 (caller
     xmm2 dead for value). Both fns write the SINGLE shared filter mgr+0x55c
     (session1 finding 3 stands: last-writer GAINHF audible on all routed
     sources; per-frame unconditional, fix #3/#91 family).
   Positional instances: ctor 0x14028b0c0 callers = 2 (@0x1405e6d96 game+0x1320,
     @0x140899620 menu+0xb9e08); update 0x14028b5c0 callers = 2 (@0x1407467c9,
     @0x1405f6971). No third instance in .text (direct-call census). d360
     holders: game layers +0x1468/+0x1588/+0x16a8 (rcx), blend rdx=game+0x1408
     (=pos+0xe8) -- 3 calls per mega frame, each walking 6 subchannels.
   Shutdown 0x1401abf80 IAT census inside fn: alDeleteSources x4 sites,
   alGetError x4, alcMakeContextCurrent/Destroy/Close x1 each; imports
   alDeleteEffects/alDeleteFilters DO NOT EXIST in the 32-import IAT
   (pefile session402_out); alDeleteBuffers exists (7 sites elsewhere),
   0 in shutdown. Nothing to add -- ctx destroy frees dll-side.
   alGetError: 128 raw IAT lines = 124 call + 4 rex.W jmp tail-flushes
     (@0x1401a9b08/@0x1401aa1ee/@0x1401abadc/@0x1402895d1); strict USED = 2
     (@0x1401a981c, @0x1401a98f8). Corrects session107/254 '126 total' wording
     (call-only count); fix #109 scope = 126 deletable flush sites.
   Supersedes: nothing (all prior D lines on these fns stand; lock-held gloss
   in session96-line for af80 remains corrected by session274 line -- raw
   dumps this session re-confirm RELEASE-before-AL for both ad80/af80).
*/

// ---- session410-415 (Worker D): AL_MAX_GAIN/AL_MIN_GAIN contract (2026-12-09 23:52 UTC) ----
// Exe writes NEITHER param (0 hits for 0x100e immediates whole-text, session410_out).
// Dll float-setter @0x180013550 dispatch is TWO-LEVEL: arm = jtab[ byte[param-0x1002] ],
// byte table @0x180014158, jtab @0x18001410c (session412 decode; session411 one-level superseded):
//   0x100d AL_MIN_GAIN  byte7  -> arm @0x180013849 stores cell+0xc (neg/NaN rejected)
//   0x100e AL_MAX_GAIN  byte8  -> arm @0x18001388c stores cell+0x10 (neg/NaN rejected, no ceiling)
//   byte 18 -> invalid arm @0x180013596 (err 0xa002); params 0x1011..0x1014 all land there
//   (no AL_GAIN_LIMIT_SOFT source param in this build; mixer soft-limit vs 1000.0 instead).
// Source-init defaults (block @0x180010a10, session415 window):
//   pitch cell+0x00=1.0 @0x180010a93 | gain cell+0x04=1.0 @0x180010ad7 (movq covers +0x4/+0x8)
//   min-gain cell+0xc=0.0 @0x180010adf (ebp=0) | max-gain cell+0x10=1.0 @0x180010ae2
//   ref-dist cell+0x1c=1.0 @0x180010ac2 | max-dist cell+0x20=FLT_MAX @0x180010ac9
//   rolloff cell+0x24=1.0 @0x180010ad0 | model cell+0x68=0xd002 @0x180010b0f
// Mixer clamp (session413 window @0x18002a459):
//   xmm3=[src+0xc] min, xmm2=[src+0x10] max, xmm4=listener gain [ctx+0xa0]
//   xmm0 = maxss(xmm10, xmm3); xmm0 = minss(xmm2, xmm0)   @0x18002a471/487
//   xmm0 *= [src+0x98]; xmm0 *= xmm4;
//   if (xmm0 > 1000.0 [0x180076a3c]) stash=1000.0 else stash=xmm0
//   per-channel loop @0x18002a504+ repeats maxss/minss with same xmm3/xmm2.
// Consequence: every exe gain >1.0 is clamped to 1.0 in the mixer (voice manual lift
// 1.5-4.5x inaudible above carrier threshold; see PROGRESS fix #203).


// ---- session416-425 (Worker D): listener MPS + aux-slot + shared-filter defaults (2026-12-09 23:50 UTC) ----
// Exe NEVER writes listener MPS 0x20004 (exact-token census 0 hits, session425_out;
// sanity control 0x20005 = 8 hits). Ctx listener cells (session247 map extended):
//   +0x280 gain (setter i/f @0x18000ee28, getter @0x18000e512), +0x284 MPS (mps_preserved below)
//   +0x290 snapshot ptr (init 0 @0x180021ab0, publish xchg @0x18000e14d), +0x288 dirty word.
// Dll ctx-init defaults (window @0x180021a80-b7, session417_out):
//   [ctx+0x270]=-1.0 @0x180021a80 | [ctx+0x280]=1.0 @0x180021a9b (gain)
//   [ctx+0x284]=1.0 @0x180021aa5 (MPS, movq pair covers +0x284/+0x288 lo)
// MPS setter arm @0x18000ed68 (alListenerf @0x18000ece0): accept iff
//   FLT_MIN [0x18007560c]=0x00008000 <= v <= FLT_MAX [0x180075610]=0x7f7fffff
//   (comiss jb both bounds; NaN rejects via unordered jb); store [ctx+0x284] @0x18000ed7e;
//   err str @0x180075490 "Listener meters per unit out of range" 0xa003 @0x18000edb0.
//   (session424_out A corrected reads; session417 wrong-offset reads superseded.)
// MPS getter @0x18000e50a: mov [ctx+0x284]->eax, store *(float*)rsi @0x18000e518 (verbatim).
// Snapshot builder @0x18000e0a0: [snap+0x30]=[ctx+0x280] @0x18000e13b, [snap+0x34]=[ctx+0x284]
//   @0x18000e144; publish xchg snap->[ctx+0x290] @0x18000e14d; mixer-side snapshot *reader*
//   of the MPS slot NOT isolated (scoped negative, session416: 0x284(% loads = setter/getter/
//   snapshot/init/analyzer/stride-copy only).
// Aux-effect-slot object (0x1e8, init 0x180002e80; alloc sites @0x1800051f3/281):
//   +0x00 float gain = 1.0 @0x180002eea (getter param2 @0x1800054dc returns verbatim;
//     setter f @0x180004045 accepts [0,1.0] only, ceiling const [0x1800731d0]=1.0 @0x180004034;
//     err "Effect slot gain out of range" @0x1800730a0)
//   +0x04 byte send_auto = 1 @0x180002ef0 (i-setter param3 @0x18000473d mov %r15b,0x4(%r14),
//     jbe-clamped 0/1; err "Effect slot auxiliary send auto out of range" @0x180072f98)
//   +0x08 qword effect_obj = 0 (EFFECT bind store @0x180004646 mov %r11,0x8(%r14); i-setter param1 legit)
//   +0x10 dword effect_id = 0 @0x180002ef4 | +0x80/+0x118 backend ptrs | +0x88 dirty byte
//   +0x98 float = 1.0 @0x180002f2b | +0x9c byte = 1 @0x180002f35 (unidentified pair, do not merge)
//   +0x134 float = 1.0 @0x180002f9b (movq pair) | +0x138 handle id @0x18000308a
//   Exe binds param1 only (4 sites) => gain/send_auto stay 1.0/1 forever (session213 stands).
// Shared lowpass filter object (0x28+ fields, alloc 0x18000cd60; sites @0x18000d913/957):
//   +0x00 type = 0 @0x18000cde9 | +0x04 = 1.0 @0x18000cdb8 (GAINLF)
//   +0x08 = 1.0 @0x18000cdc8 (GAINHF) | +0x0c = 5000.0 @0x18000cdd1 (CUTOFF, 0x459c4000)
//   +0x10 = 1.0 @0x18000cddb (DIRECT) | +0x14 = 250.0 @0x18000cde2 (OUTPUT, 0x437a0000)
//   +0x18 vtable | +0x20 handle id. Re-init 0x18000ce00 repeats stores; vtables (corrected
//   session424_out B): LOWPASS=1 @0x180074ca0, BANDPASS=2 @0x180074ce0, HIGHPASS=3 @0x180074d20,
//   null @0x180074d60 (stubs @0x18000cd40). Exe writes GAINHF only => others stay default forever.
// Effect factory @0x1800743d0 stride 0x10 (enum +0x00, ctor +0x08; session424_out C):
//   0x0->0x180068f40, 0x8000->0x180041b90, 0x1 REVERB->0x180041c00, 0xa->0x180038160,
//   0x2->0x180039330, 0xb->0x18003a2c0, 0x3 DISTORTION->0x18003b470, 0x4->0x18003c1b0,
//   0xc EQUALIZER->0x18003cd30, 0x5->0x1800393a0, 0x6->0x18003d6d0, 0x9->0x18003eb50,
//   0x8->0x18003f420, 0x7->0x1800455d0, 0x9001/0x9000->0x18003ae00.
//   Support table @0x1800744e0 stride 0x18 (enum +0x04, name C-str +0x08; session424_out D):
//   name-string rows (0x8000"reverb", 0x1"autowah", 0xa"chorus", 0x2"compressor", 0xb"distortion",
//   0x3"echo", 0x4"equalizer", 0xc"flanger", 0x5"fshifter", 0x6"modulator", 0x9"pshifter",
//   0x8"vmorpher", 0x7"dedicated", 0x9000"dedicated") -- NAMES ARE NOT ENUMS (dll enum table
//   proves REVERB=1/DISTORTION=3/EQUALIZER=12; session422 raw parse superseded).
//   Re-init 0x180009b90 copies 0x68B from ctor object: +4..+0x6c = params image, +0x70 vtable,
//   +0x00 type (stores @0x180009bec-c7a). Per-effect param values NOT dumped (optional debt).

/* ---- session427-433: effect default images (OpenAL64.dll) ---- */
/* Factory "ctors" are lazy-static getters returning template singletons
   (REVERB 0x18012a218, DISTORTION 0x18012a1d8, EQUALIZER 0x18012a1e8); zero stores.
   Re-init 0x180009b90: call [backend_vt+0x10](backend,&buf) fills 0x68B buf;
   copy buf->[obj+4..+0x6c]; [obj+0x70]=[backend_vt+0x18](backend) (param vtable);
   [obj]=type. Param image base (setter rcx) = obj+4. */
/* REVERB (type1): builder 0x180042e60, setter 0x180040c60 (table @0x180040ed4),
   param vtable @0x1800f6ab0. buf offsets (= obj offset - 4):
   +0x00 DENSITY 1.0 [0,1]; +0x04 DIFFUSION 1.0 [0,1]; +0x08 GAIN 0.32 [0,1];
   +0x0c GAINHF 0.89 [0,1]; +0x10 DECAY_TIME 1.49 [0.1,20]; +0x14 DECAY_HFRATIO 0.83 [0.1,2];
   +0x18 REFLECTIONS_GAIN 0.05 [0,3.16]; +0x1c REFLECTIONS_DELAY 0.007 [0,0.3];
   +0x20 LATE_REVERB_GAIN 1.26 [0,10]; +0x24 LATE_REVERB_DELAY 0.011 [0,0.1];
   +0x28 AIR_ABSORPTION_GAINHF 0.994 [0.892,1]; +0x2c ROOM_ROLLOFF_FACTOR 0.0 [0,10];
   +0x30 DECAY_HFLIMIT flag byte =1 (param 13 via int slot @0x180040f40, NOT float setter).
   Tail (unidentified): +0x38 qword 1.0, +0x54/+0x5c qword 0.25-pairs, +0x64 5000.0, +0x68 250.0. */
/* DISTORTION (type3): builder 0x18003b5d0, setter 0x18003b150, param vtable @0x1800f5ed0.
   +0x00 EDGE 0.2 [0,1]; +0x04 GAIN 0.05 [0.01,1]; +0x08 LOWPASS_CUTOFF 8000.0 [80,24000];
   +0x0c EQCENTER 3600.0 [80,24000]; +0x10 EQBANDWIDTH 3600.0 [80,24000]. */
/* EQUALIZER (type12): builder 0x18003cf80, setter 0x18003c9e0 (table @0x18003cc00),
   param vtable @0x1800f62a0. buf order is PERMUTED vs param order:
   +0x00 LOW_CUTOFF 200.0 [50,800] (p2); +0x04 LOW_GAIN 1.0 [0.126,7.943] (p1);
   +0x08 MID1_CENTER 500.0 [200,3000] (p4); +0x0c MID1_GAIN 1.0 (p3);
   +0x10 MID1_WIDTH 1.0 [0.01,1] (p5); +0x14 MID2_CENTER 3000.0 [1000,8000] (p7);
   +0x18 MID2_GAIN 1.0 (p6); +0x1c MID2_WIDTH 1.0 [0.01,1] (p8);
   +0x20 HIGH_CUTOFF 6000.0 [4000,16000] (p10); +0x24 HIGH_GAIN 1.0 (p9). */
/* Exe no-op writes vs these defaults (session427-433):
   ab50 EQUALIZER: 8/10 equal defaults (only LOW_GAIN/HIGH_GAIN 0.2 move);
   a610 DISTORTION: p3/p4/p5 constants equal defaults (only p1/p2 move);
   a9a0 REVERB: all 3 writes move. Feeds fix #100 (dirty-check). */
