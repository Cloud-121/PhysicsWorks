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
/* ---- session440 (Worker D): app-tick neighbours of the audio update ---- */
/* App tick 0x1408e08d0 (H/I conflict row stands): rsi=inner app (rcx), r14=outer app (rdx).
   Mode dword [rsi+0x9a50] 0..4 @0x1408e09b0-be (sub-chain -1/-1/-1/cmp1);
   deadline [rsi+0x9a54] vs eax=time_ms(0x140174e40) @0x1408e0987-8c; 0x20ms clamp @9a0-aa;
   per-arm pacing loops add [9a54],0x10 (16) @0x1408e0a74/d54 etc.
   Exactly ONE audio_device_update (0x1401ac120) per tick:
     mode4 @0x1408e0a2f -> drainer 0x1409495c0 @0x1408e0a41
     mode3 @0x1408e0aaa -> drainer            @0x1408e0abc
     mode2 @0x1408e0c84 -> drainer            @0x1408e0c96
     mode1 @0x1408e0d8a -> hook 0x1401bbc00   @0x1408e0d92 (rcx=outer r14)
     mode0 @0x1408e0e92 -> hook 0x1401bbc00   @0x1408e0e9a
   Mode4 head only: call [0x140a97bb8] @0x1408e09e8 = SteamAPI_RunCallbacks (pefile IAT
   steam_api64.dll!SteamAPI_RunCallbacks; import fact only, no callback semantics claimed).
   Per-arm pre/post vcall pairs [rax+0x8]/[rax+0x10] on outer app + [9a20]/[9a30] slot+0x28
   loops + slot+0x30 (mode1 @0x1408e0de9 / mode0 @0x1408e0f49) -- shared tick skeleton,
   not audio-specific (C/H lanes own). */
/* Drainer 0x1409495c0 = C c_application::drain_input_event_queues (D concurs, no new name):
   entry after int3 @0x1409495bc-bf; rbx=rcx queues owner ([outer+0x908]), r15=rdx outer,
   r14=r8 inner (vtable target [r14]). 412 insns, rets @0x140949c42/@c51.
   Ring headers {arr,cap,head,count} (offset triples, all div-mod walks):
     R1 +0x360/+0x368/+0x36c/+0x370 stride 4B -> vcall [vt+0x00] @0x140949624 (r8d=code)
     R2 +0x378/+0x380/+0x384/+0x388 stride 8B pairs -> [vt+0x08] @0x140949699 (code/press)
     R3 +0x390/+0x398/+0x39c/+0x3a0 stride 8B -> [vt+0x10] @0x140949704
     R4 +0x408/+0x410/+0x414/+0x418 stride 8B -> [vt+0x20] @0x140949783 (4-arg: r8/r9/[rsp+0x20])
     R5 single coalesce -> [vt+0x18] @0x14094980d gated [rbx+0x48c]==0 && [rbx+0x490]==0.0f
        && [rbx+0x494]!=0 (ucomiss jp/jne @c9-cb7), zero-after @811/818; r8=&[rbx+0x2c0]
     R6 +0x3a8/+0x3b0/+0x3b4/+0x3b8 stride 8B -> [vt+0x28] @0x14094986c held-scan
        (bytes [rbx+idx*0x58]!=0 && [+1]!=0 @851/857)
     R7 +0x3f0/+0x3f8/+0x3fc/+0x400 stride 12B triples (lea [rdx+rdx*2] @8d7)
        -> [vt+0x38] @0x14094990c gated bytes [r8]/[r8+1] @8e6/ef; else 8-slot flag-row
        stride 0x58 bytes +0x1/+0x59/+0xb1/+0x109/+0x161/+0x1b9/+0x211/+0x269 @921-989
        (eax reset 0 @912, inc @97c -- C-lane shape, no bug claim)
     R8 fixed 8 slots stride 0x58 -> [vt+0x30] @0x1409499ed (bytes [rdi]/[rdi+1] @9d0/d5)
     R9 +0x3c0/+0x3c8/+0x3cc/+0x3d0 stride 8B -> [vt+0x40] @0x140949a43 (r9=&[rbx+0x2d0] @a17)
     Float gates: |[rbx+0x34c]|>1e-5 [0x140bb3cf0] (andps [0x140bb6310] @a93) -> [vt+0x58] @ab2,
        zero [34c] after; 5-slot axis pairs stride 0x18 from [rbx+0x2e0] count 5 @b44,
        norm2>1e-5 @ae7, mode [rdi-0x10]==0->[vt+0x48] @b37 / ==1->[vt+0x50] @b17 else none,
        zero qword [rdi-4] @b3a; |[rbx+0x358]/[+0x35c]| norm2>0.01 [0x140bb3dd8] @b7d
        -> [vt+0x68] @ba0, zero qword [358] @ba3
     R10 +0x3d8/+0x3e0/+0x3e4/+0x3e8 stride 8B -> [vt+0x60] @0x140949bef (r8=&[rbx+0x350] @bc f? rsi @b55)
   Every ring: free arr via 0x1409b6ac0 (x8) + arr=0/cap=0/head=0 (drain-and-clear).
   ZERO OpenAL/IAT/lock/audio calls in body (calls = 12 vcall sites + 8 frees). Div sites x8
   @94960d/67d/6ed/76b/83a/8d1/a2b/bd7 (count-gated entry, unconditional div per element). */
/* Scene gate -> submitter (B lane, D periphery only):
   Caller mega 0x1405ebd20 (D SYMBOLS:254) ring walk @0x1405ebe20-ef2: type-5 gate
   [rcx+0x10]==5 @ebe3e, [rax+0x10]!=0 @ebe55, byte[rcx]==0 @ebe5f; sole submit site
   @0x1405ebee3 call 0x1404bd460 (rcx=elem [rcx+8], rdx=[r15+0x178] queue, 10 stack args:
   [r13+0x17c8]/[+0x1320]/[+0x4990]/[+0xbb3f0]/[+0x4ce8]/[+0xbaeb8]/[+0xbaef0]/[+0xbade8]/
   [rcx+0x190]/[+0x68a0] @ebe6b-ede). Audio emitter update 0x140563f40 @0x1405ec5a8 is
   downstream in same mega (NOT in submitter).
   Submitter 0x1404bd460 = B vehicle_body_tick_submit_all (CONFLICTS B/I-thread row stands):
   entry after int3 @0x1404bd45d-5f, ret @0x1404bd8db (257 insns; sibling @0x1404bd8e0 separate).
   Ring {arr+0x0,cap+0x8,head+0xc,count+0x10} on rcx (r14); div [r14+0x8] @0x1404bd512 x1.
   Per body rbx: gate [rbx+0x718]!=0 @51d; 16 floats [rbx+0x2c8..0x304] -> doubles -> stack
   [rbp-0x30..+0x48] @52b-63d; matrix4_mul_compose 0x14017a260 @64e (B/I/J row, D concurs B);
   if [rbx+0x14b8]==0 @656: terrain_point_environment_sample 0x1402c3d40 @67e (r9b=1)
     + 0x1402c35f0 @6a2 -> blend (1.0f[0x140bb434c]-x @6a7-af)*sample[rbp-0x74/-78/-7c]
     -> [rbx+0x14d0/d4/d8] @6d6-ed; else zero flow xmm2/xmm3 @6d0-d3.
   vehicle_body_tick_prepare 0x14048ce90 @74d (rcx=[rbx+0x738], r8b=([14b8]!=0), xmm3=[14c0]).
   Task alloc per gated body per tick: ecx=0x110 call 0x14095ca68 @752-57; vt 0x140b6d360 @763
   overwritten 0x140b4c7f0 @7ae; [rdi+8]=0 @76d; mtx_init 0x14095e8a0 @785 (edx=2);
   cnd_init 0x14095ebec @7a1; byte[b0]=0 @7a7; [rdi+0xb8]=rbx @7b8; byte[c0]=1 @7bf;
   8 args [rsp+0x60]+[rbp+0x1f0..220] -> [rdi+0xc8..108] @7c6-834; old [rbx+0x14b0]
   vcall[rax](edx=1) destroy @83b-84f; store [rbx+0x14b0]=new @851; push 0x14017d580 @85e
   (rcx=r13 queue, rdx=task). ZERO audio/OpenAL calls (10 call sites, session438 census).
   Float consts (pefile, session439): [0x140bb434c]=1.0f, [0x140bb4260]=0.001 (f64),
   [0x140bb4580]=0.5 (f64), [0x140bb3cf0]=1e-5f, [0x140bb3dd8]=0.01f, [0x140bb4938]=1000.0 (f64). */
/* session450 (2026-12-10): 1bbc00 body-closed + 441/443/444-449 reconciliation */
typedef struct audio_post_audio_modes1_0_fields {
  /* 0x1401bbc00 (319B, ret @0x1401bbd3e): clear-style hook, zero audio/OpenAL/lock calls.
     7 guarded frees via 0x1409b6ac0, each arm cmp count!=0 -> free(ptr), ptr=0, count=0.
     Fields as {ptr,count} pairs under rcx=outer app (rbx): */
  void *buf_c68;  uint32_t cnt_c70;  /* free @0x1401bbc1e */
  void *buf_c80;  uint32_t cnt_c88;  /* free @0x1401bbc46 */
  void *buf_c98;  uint32_t cnt_ca0;  /* free @0x1401bbc6e */
  void *buf_d10;  uint32_t cnt_d18;  /* free @0x1401bbc96 */
  void *buf_cf8;  uint32_t cnt_d00;  /* free @0x1401bbcbe */
  void *buf_cc8;  uint32_t cnt_cd0;  /* free @0x1401bbce6 */
  void *buf_ce0;  uint32_t cnt_ce8;  /* free @0x1401bbd0e */
  uint64_t z_c74; uint64_t z_c8c; uint64_t z_ca4; /* unconditional zero-stores */
  uint64_t z_d1c; uint64_t z_d04; uint64_t z_d4; uint64_t z_ec;
  uint64_t z_d94; uint32_t z_d9c;
  /* sole callers: app-tick modes1/0 @0x1408e0d92/@0x1408e0e9a + @0x1407ac947 (census=3, session450). */
} audio_post_audio_modes1_0_fields;
/* session441 voiceblock (@0x14085f002..0x14086029d inside 0x14085f6a0): no new fields;
   corroborates SYMBOLS-D:139-141/160/191/318/323/324 (aa090/aa180/aa070/ac6a0 sites).
   session443 0x14055a880: hold-chain r15=[rbp+0x90] @0x14055ae0d, mute byte +0x180,
   gain float +0x8; [rbp+0x90] setter unresolved (computed-base above @0x1405ec486/@0x1405f6ae5). */

/* session457 (2026-12-10): 55a880 arg9 (&env_mgr) triple-duty + 563f40 arg map + 5641d0 */
typedef struct audio_dual_channel_arg9_env_slot {
  /* 55a880 (0x14055a880..0x14055b66b) arg9 slot [rbp+0x90] == caller [rsp+0x40].
     Prologue: lea rbp,[rax-0x48] @0x14055a89b => [rbp+0x90] = entry_rsp+0x48 = arg9.
     Game caller: lea r15,[r13+0x1458] @0x1405ec443; mov [rsp+0x40],r15 @0x1405ec44a.
     Menu caller: lea rcx,[rsi+0xb9a98] @0x1405f6aa5; mov [rsp+0x40],rcx @0x1405f6aac.
     Census = 2 sites (@0x1405ec486 / @0x1405f6ae5). Roles per entry:
       (i) env-mgr ptr: r15 cached @0x14055ae0d (no back-edge reloads it);
           reads float [+0x8] @0x14055b20e, byte [+0x180] @b1ff/308/3fa/504
           (env+0x180 == env layer2 +0x50 disabled_50, session190 census).
       (ii) play out-holder: lea rdx,[rbp+0x90] @b22a/b426 -> 0x140289870
           (mov [rdx],0 @0x140289891); inline release @b248-282/@b444-47e
           (dec+free 8/0x10) then slot = r13 @b282/@b47e.
       (iii) dist float out: lea rdx,[rbp+0x90] @b396 -> 0x14055f980
           (movss [r13+0],xmm0 @0x14055fda8, ret @0x14055fe26);
           read movss [rbp+0x90] @b3b3 for (x-5.0)/45.0 falloff.
     563f40 (0x140563f40..0x1405641ca): frame 0xc0 => [rsp+0x108]=arg9
     (caller [rsp+0x40]=game+0x17c8 via lea rax,[r13+0x17c8] @0x1405ec56b);
     [rsp+0x100]=arg8, [rsp+0x110]=arg10, [rsp+0x118]=arg11.
     5618d0 (0x1405618d0..0x140562a3e): [rbp+0x88]=arg7, [rbp+0x98]=arg8
     (lea rbp,[rax-0x58] @0x1405618e8); allocs=5 ca68 / frees=4 c65c branch-gated.
     5641d0 (0x1405641d0..0x140564258): ring-max early-exit; div ebp @0x140564216
     is div-by-[rcx+8] cap (#96-family latent; count==0 gate @0x1405641f8-fa). */
  void *env_mgr_or_holder; /* +0x00 arg9 slot value (role cycles per above) */
} audio_dual_channel_arg9_env_slot;

/* session462 (2026-12-10): OpenAL dll cost anatomy + server boundary + alGetError composition.
   Exe census session462_out.txt (session462.py): 289 OpenAL IAT sites whole-.text,
   49 .pdata owners; alGetError 128 = 124 call + 4 jmp (@1401a9b08/aa1ee/abadc/2895d1),
   follow: 116 DISCARD + 6 NOP + 2 TEST-used (@1401a981c a9550, @1401a98f8 a9890) + 4 JMP.
   Deletable = 126 (fix #109). Param surfaces (edx imm within 14 insns):
     alSourcef(29): 0x100a GAIN x17, 0x1003 PITCH x5, 0x1023/1020/1021 x2ea (voice dist 3),
       1x merged-epilogue (ab5e0 @1401ab9e0, edx=0x100a set @1401ab993 before jmp merge @1401ab9b8).
     alSourcei(36): 0x1009 BUFFER x14, 0x1007 LOOPING x7, 0x20005 DIRECT x8, 0x202 RELATIVE x5,
       0x1026 BYTE_OFFSET x2.
     alSource3i(8): all 0x20006 AUX_SEND. alSource3f(6): all 0x1004 POSITION (poolB 1 + init 3 + aa310 2).
     alGetSourcei(10): 0x1010 STATE x6, 0x1026 x2, 0x1009 x1, 0x1016 x1; USED 9, DEAD 1 (c319 -> #130).
   Fragment owners (chunks, NOT entries; do NOT symbol as functions):
     a37(2 sites, inside a9a10), c52(4)/cf2(12)/f40(4) (inside a9c40), ecd74(2)/ece19(2)
     (inside ecd40/ecde0) -- session314 framing stands; .pdata extents in session462_out.
   Odd owners already flagged session90 (do NOT re-flag): 790850 case-28 x4 gain,
     83e420 menu-v40 x1 gain, 2ded20 slot37 poll/stop, 7425a0 listener pair, 5e7b20/5f5c40 distance-model.
   DLL anatomy (OpenAL64.dll @180000000, objdump read-only; session462_out):
     alGetError 18000b540..b620 ret @b61e: anchor 1800237a0 @b559; null->log@1800749d0+
       IsDebuggerPresent/DebugBreak (gated [18012b3ee]) + CONST 0xa004 @b5d6;
       valid->xchg [ctx+0xe8] @b5df -> eax @b612; tail lock-xadd dec @b5b8/b5f4,
       release 1800222d0+_aligned_free (180069750->180072590) only on last ref.
     alSourcef 18001a130..a2a0 ret @a2a0: anchor @a155; _Mtx_lock(ctx+0x108)@a17c +
       _Mtx_lock(ctx+0x28)@a19d (2 pairs); handle (id-1 shr6/bt/imul0xf8)@a1aa-f6 miss->0xa001@a241;
       dispatch 180013550@a22b; unlock x2 @a24a/256; xadd tail.
     alGetSourcei 180017300..1744e ret @1744e: anchor @1732b; _Mtx_lock(ctx+0x28)@1734c ONLY (1 pair);
       lookup@173359-9e miss->0xa001@1733f9, NULL-out->0xa003@1733b5; dispatch 180012cd0@1733e3; unlock@173402.
     alSourceStop 1800193a0 thunk->1800193d0 (anchor@193fb, lock(ctx+0x28)@194b7).
     alListener3f 18000e920 (anchor@e959, lock(ctx+0x108)@e97d; 0x1004@ea8e, 0x1006@e9b6 unreachable).
     anchor 1800237a0: TLS [gs:0x58+idx*8]@237bd-cf; fast lock-xadd inc@237dd; slow mutex@237f2-37 on 18012b4f0.
     thunks: 18006b56f->1800721e0=_Mtx_lock, 18006b575->1800721e8=_Mtx_unlock (MSVCP140).
     release 1800222d0: xchg drains [rdi+0x168]/[rdi+0x170]@2231b/33d + frees -- last-ref only.
   => Fix #109 per-site saving = 1 anchor (TLS+2 atomics) + 1 xchg (discarded flush);
      per gain-write pair (srcf+flush) = 3 anchors + 2 lock pairs total. Do not over-claim.
   Server boundary: server64.exe (11,572,736 B) imports NO OpenAL64.dll (8 DLLs, 0 al*/alc*);
     client stormworks64.exe imports OpenAL64.dll x32. All audio/DLL cost is client-only;
     server-side audio fixes do not exist. (strings: server .ogg x537 likely asset/data, no OpenAL.) */

typedef struct openal_ctx_error_cell_18000b540 {
  /* per-context error cell [ctx+0xe8] (dll ctx+0xe8); alGetError xchg-takes it.
     Alc cells separate: global 18012b44c, per-device [dev+0x9c] (session259). */
  uint32_t err_e8; /* ctx+0xe8 */
} openal_ctx_error_cell_18000b540;

/* session464 (2026-12-10): 563f40 arg9 identity CLOSED = audio_volumes_state at
   game+0x17c8 (supersedes session457 "env-mgr-shaped" note; session461 env-layer-offset
   readings of [rdi+0x180]/[rdi+8] measured on the vol_state base, NOT env bases).
   Raw refs: session464_out.txt (563f40 full body + 289870 full body + 5618d0 full
   body + caller window + [reg+0x17c8] census), session465_out.txt (game-init head,
   case28 window, [reg+0x180] BYTE-store census, movss+0x8 census, r12/rbx defs).
   - vol_state writer set (game): [rsi+0x08]=device+0x2c8 @0x1405e7b96 (rsi=lea
     [r13+0x17c8] @e7b7c, rbx=[r14+0x2c8] lea @e7b8f); [rsi+0x2fa8]=0 @e7b9a;
     [rsi+0x10]=dil(0) @e7ba1; [rsi]=0 @e7bb8 (@e7bb8 mov [rsi],edi). Only [rsi+0x08]
     is a pointer at init; case-28 never stores to it (no movss +0x08 in 793xx).
   - 563f40 arg9 fields: +0x08 float-bits read @0x1405640a7 (gain play leg) and
     @0x140564164 (steady-state knob) = device-ptr low dword as float -- tiny if
     low bits small (denorm ~1e-38), arbitrary if canonical low bits -- hazard
     shape recorded, NOT claimed live (requires low-bits value at runtime).
     +0x180 BYTE gate @0x140564099/@0x1405640a0 + @0x14056415b = vol_state+0x180
     -- NO proven writer in the byte-store census (30 sites whole-text, none in
     the vol_state frame; computed-base not excluded). Do NOT merge with
     envmgr+0x180 (=layer2+0x50): different base objects.
   - arg8 = [rsp+0x100] = caller [rsp+0x38]=lea [r13+0x1320] @0x1405ec55a = positional
     mgr (game+0x1320, ctor 0x14028b0c0); feeds 289870 rcx @0x1405640c9 (→
     [rcx+0x08] device @0x1402898bc) and 55f980-path holder. arg10 = [rsp+0x110] =
     caller [rsp+0x48]=r15=lea [r13+0x1458] @0x1405ec443 (env mgr, r15 provenance via
     session458; no r15 def between ec443 and the store) -- 563f40 arg10 = env mgr
     CONFIRMED for the game site. Menu has NO 563f40 call (sole caller=1, jmp=0,
     session465 census); menu twin machinery = 55a880 (its arg9=&env @menu+0xb9a98).
   - 289870 stack args (post-sub rsp offsets = entry+0x60): [rsp+0xa0] (entry+0x40)
     read @0x1402898b0 as r9d loop byte = caller [rsp+0x28] (byte 1, set @0x1405640b6);
     [rsp+0xa8] (entry+0x48) read @0x140289954 as pitch float (clamp01 maxss 0 /
     minss [0x140bb4908]=4.0f) = caller [rsp+0x30] (xmm1=1.0f @0x140564064/b0) --
     i.e. 563f40 passes pitch=1.0 always on this site; holder zero @0x140289891
     + DIRECT 0x20005=0 @0x140289989 + AUX 0x20006=0 @0x140289999/a3 + ticket-lock
     pair (0x14095e8d0 @0x140289906 + @0x1402899b7, release via 0x14095e8f4).
   - 5618d0 bundle: 563f40 [rsp+0x100] (arg8) is BOTH [rbp+0x88] (rsi) and
     [rbp+0x98] (r13) -- the TWO positional-mgr args are the same object; its
     11-arg tail to 0x140562da0 forwards [rbp+0xa8] (arg11=game+0xbade8-holder?
     @--) and [rbp+0x80] (563f40 arg7=game+0x64d0) -- identities in this ledger
     as-read only; callee heads + 562da0 body NOT dumped. 0x1405618d0..0x140562a3d
     ret @0x140562a3d, call census (session464): 3050c0 x8, 8ec420 x6, 95ca68 x5,
     8cdf80 x4, 8ce210 x4, 95c65c x4, 308c50 x3, 8eb510 x3, 8ce2d0 x3, 28b2e0 x2,
     8ea7b0 x2, rest singles. NO 289870/563f40-chain AL here -- all device work
     is in 563f40 itself (289870 + gain write) and 562da0 (out of scope).
   - [reg+0x17c8] census: 46 whole-text refs, 35 lea (session464_out E) -- matches
     TYPES session122 35-game-lea count; no NEW instance shape.
   Fix deltas (note only, NO new numbers): #91 premise unchanged (#91's 563f40 leg
   now reads vol_state+0x08 bits, not a knob -- dirty-check still valid); #96
   denom-guard family gains nothing here (no div by +0x08 in 563f40; the
   @0x14056412a fallthrough compares comiss 0,xmm0 -- NaN-safe jb); #106/#110
   mute-byte framing UNCHANGED in substance (vol_state+0x10 still zero-init only;
   the NEW +0x180 byte is a second unproven-mute candidate, no writer found --
   verify-first, do not gate writes on it). */

typedef struct audio_volumes_state_17c8 {
  /* game+0x17c8 / menu+0xb9ec8 volumes-state holder (session464 identity chain).
     Existing TYPES audio_volumes_state covers +0x10 mute_byte/+0x14 master/+0x18
     music-ptr; this block adds the +0x08 device-ptr and +0x180 unknown byte only. */
  uint32_t field_00;      /* +0x00 zero-init dword @0x1405e7bb8 (mov [rsi],edi) */
  void *device_mgr;       /* +0x08 = device+0x2c8 @0x1405e7b96 (NOT a float knob!) */
  uint8_t mute_byte_10;   /* +0x10 zero-init only (dil=0 @0x1405e7ba1; see audio_volumes_state) */
  /* +0x14 master float @0x140289dff, +0x18 music globals ptr, +0x2fa8 active-channel
     counter (session7/31) -- already in audio_volumes_state, do not duplicate. */
  uint8_t byte_180;       /* +0x180: 563f40 mute gate @0x140564099; no proven writer */
} audio_volumes_state_17c8;

/* session472 (2026-12-10): 563f40 FRAME CORRECTION + game+0x370 closure.
   Retracts session464 finding 2a/2b readings (see audio_volumes_state_17c8 note):
   563f40 prologue: saves [rsp+8/10/18], 7 pushes (rbp/rsi/rdi/r12/r13/r14/r15)
   @0x140563f4f-58, sub rsp,0x80 @0x140563f5a => post-sub = entry-0xB8.
   Caller->callee post-sub mapping (+0xC0): caller [rsp+0x38]->callee [rsp+0xf8]
   (game+0x370, ZERO uses), [rsp+0x40]->[rsp+0x100] (vol_state, 289870 rcx),
   [rsp+0x48]->[rsp+0x108] (r15=env-mgr, gate rdi), [rsp+0x50]->[rsp+0x110]
   (positional, rsi listener [rsi+0xa8]), [rsp+0x58]->[rsp+0x118] (rbp).
   563f40 gate reads: [rdi+0x180] @0x140564099 + [rdi+0x8] @0x1405640a7 with
   rdi=env-mgr => env+0x180 (layer2+0x50) + env+0x8 scale cell. env+0x8 has
   ZERO writes in env-ctor 0x14028da40 (whole-ctor census, session471).
   game+0x370: scene sub-object, ctor 0x1405f3250 (1.0-double cells at
   +0/+0x28/+0x50/+0x78, rings at +0x88/+0xd8, [this+8]=0 @0x1405f327b only
   +0x8 store); menu twin at menu+0xb4600. [scene+0x378] direct writers = 0
   (70 whole-text [reg+0x378] writes, filtered census session468); candidate
   zero-helper @0x1405e7af3 base UNPINNED. 289870 rcx census=40: shapes
   [rcx+0x10]/[rbx+0x8]/[rbx+0x17c8]/[rsp+0x100](vol_state)/[reg+0x2120]-ptr-cell
   /rbx/[r14+0x13888] -- all vol_state-or-holder, none game+0x370.
   Do NOT cite session464: arg8=game+0x370-deviceptr, [vol_state+8]-as-float,
   vol_state+0x180 mute candidate. Fixes #91/#106/#110/#112 notes only. */
typedef struct audio_game_370_subobject {
  /* scene+0x370 / menu+0xb4600 sub-object (session472 shape only) */
  double cell_00;       /* +0x00 = 1.0 (0x3ff0000000000000) @0x1405f3276 */
  void *field_08;       /* +0x08 = 0 @0x1405f327b (only writer in ctor) */
  /* +0x28/+0x50/+0x78 = 1.0-double cells; +0x88/+0xd8 = 5-entry rings
     (0x14095c9f8, elem 0x1402ad2b0); rest zero-filled to +0x1b0 in ctor. */
} audio_game_370_subobject;

/* session476 block: 562da0 emitter-burst tail (sole caller 5618d0 @0x140562032).
   Frame: lea rbp,[entry_rsp-0x1e8]; sub rsp,0x2b0 (0x498 below entry).
   Args: rcx=entry, rdx/r8/r9 saved r12/r15/r14, stack20/28/30 -> [rbp+0x210/218/220]
   (callee [rsp+..] mapping per session473_out F: [rbp+0x220] read @0x140562eae/3151).
   Gate: BYTE [0x140cef64f]!=0 else immediate cookie-ret (302 refs whole-text). */
typedef struct audio_emitter_burst_entry_562da0 {
  /* rcx=entry (5618d0 rdi); fields read in 562da0 head */
  float field_44;       /* +0x44 window base (xmm2=([+0x44]-10)*[+0x68]+10 @0x140562e41-57) */
  float field_68;       /* +0x68 burst gain/lifetime (caller decay @0x140561fdc-ea) */
  float field_6c;       /* +0x6c decay accumulator (caller +=[+0x68]*0.001) */
  double pos_08;        /* +0x08..+0x20 position doubles copied to query out @0x140562e5b-68 */
  /* candidate (rax from query out arr): +0xc0 type-obj ptr (r12), +0x14 flags (&7 gate) */
} audio_emitter_burst_entry_562da0;
/* Type arms on [r12] (candidate+0xc0 pointee type dword): 1@0x14056339e 2@0x14056327e
   4@0x14056303c 8@0x140563166; arms 2/4/8 push 0x38 type-0x66 objs (vt 0x140b4e8f8,
   [+0x10]=ebx from [[chain]+0x98], [+0x14]=3.0f, word[+0x18]=1, [+0x2c]=1.0);
   arm1 submits per-entry via 0x14022eb20 (body not dumped). pow<1.0 skips all arms.
   Div sites: @0x140562ed4 (ecx=out mod), @0x140563431 (arm1 [rcx+8]), @0x14056372b (raycast count). */
/* 1a7320 queue obj (0x30): {vt 0x140b8eb88 @+0x0, candidate* @+0x8, movsd @+0x10,
   dword @+0x18, movsd @+0x1c, dword @+0x24, byte @+0x28} pushed to [owner+0x30] ring. */
typedef struct audio_score_queue_obj_30 {
  void *vt;             /* +0x00 = 0x140b8eb88 */
  void *candidate;      /* +0x08 = rdx */
  double field_10;      /* +0x10 = movsd [rdi] */
  uint32_t field_18;    /* +0x18 = dword [rdi+8] */
  double field_1c;      /* +0x1c = movsd [rsi] */
  uint32_t field_24;    /* +0x24 = dword [rsi+8] */
  uint8_t field_28;     /* +0x28 = stack byte */
} audio_score_queue_obj_30;

/* session479 block: 1a7320/22eb20 downstream envelopes (ZERO OpenAL in dumped
   consumer bodies -- do NOT cite as audio submit cost).
   1a7320 obj vt 0x140b8eb88: 2 slots only (slot2+ = string data
   "meshes/survivor_male_halloween_undead__n..."). slot0 dtor 0x1401a91f0
   re-stamps base vt 0x140b560a8. slot1 consumer 0x1401a1550 reads
   [obj+8]->[+0xb8] holder, gates [ho+0x1a0]&0x800/&3, calls 0x14019a220.
   19a220: pure-double transform over [rcx+0x3e0..560], no calls, 2 callers.
   22eb20 obj (0x40, type 0x34) vt 0x140baf030: slot0 serializer 0x1402222b0
   (stream {+8 ptr,+0x10 len,+0x14 dir} <-> obj [+0x10..0x3c]); sibling
   22ec40 obj (0x30, type 0x35) vt 0x140b83960 slot0 0x1402224d0.
   cef64f (0x140cef64f) writers = 8 whole-text: session-mode byte
   (teardown=0 @0x1402401a1, menu-build=bl @0x14083a843, connect=dil
   @0x14083f225/@0x14084428d/@0x14084434a, host=1 @0x140846575,
   tick-gated=1 @0x14084cb40, state-switch=dil @0x14088f9df); paired
   cef64e writes adjacent. Semantics named by A/B/E/G workers (network
   host/heavy vs offline) -- D records writer census only. */
typedef struct audio_score_queue_obj_30_v2 {
  void *vt;             /* +0x00 = 0x140b8eb88 (2-slot) */
  void *candidate;      /* +0x08 = rdx */
  float vec_10[3];      /* +0x10..+0x18 (movsd+dword) */
  float vec_1c[3];      /* +0x1c..+0x24 */
  uint8_t flag_28;      /* +0x28 stack byte */
} audio_score_queue_obj_30_v2;
typedef struct audio_emitter_env_22eb20 {
  void *vt;             /* +0x00 = 0x140baf030 (slot0 serializer 0x1402222b0) */
  uint32_t type_08;     /* +0x08 = 0x34 */
  int32_t id_10;        /* +0x10 = edx (raycast flag / caller edx) */
  int32_t id_14;        /* +0x14 = r8d */
  int32_t id_18;        /* +0x18 = r9d */
  float vec1_1c[3];     /* +0x1c..+0x24 = [stack60] triple */
  float vec2_28[3];     /* +0x28..+0x30 = [stack68] triple */
  float gain_34;        /* +0x34 = stack70 float */
  uint8_t flag_38;      /* +0x38 = stack78 byte */
  float pitchish_3c;    /* +0x3c = stack80 float */
} audio_emitter_env_22eb20;

/* session481 block: 1a1660 twin consumer + 2224d0 serializer + 1a1550 rax hazard.
   1a1660 obj (0x38, vt 0x140b6d120 = {slot0 0x1401a9220 dtor (re-stamp
   0xb560a8, sized-free 0x38), slot1 0x1401a1660}; slot2+ = "rot_x..." string).
   Fields: +0x00 vt, +0x08 holder* (ctor rbp/rbx), +0x10..0x18 tripleA (f32x3),
   +0x20 out-ptr (0 or ptr-to-triple), +0x28/+0x2c/+0x30 tripleB (f32x3).
   Tail states on [ho+0x1b0]: 2/5 = dist-gated write of [ho+0x1b8] (thresh
   [0x140bb41fc]=0.7f, scale [holder+0xc]); else direct triple copy via
   [obj+0x20] deref (NULL-hazard if [obj+0x20]==0 -- write to [rcx]=[0]).
   19a220 (0x14019a220..366): ZERO rax/rcx writes in body -- rax-preservation
   is a codegen accident, NOT an ABI guarantee (see fix #215b).
   1a1810: inline double math over [obj+0x10..0x18] -> [ho+0x480/488/490],
   no calls, vt UNPINNED. 1a18d0 (vt 0xb8e3f8 slot1): clamp [cand+0xb0/b4]
   doubles into [ho+0x4a0/4a8], leaf. 2224d0: full serializer over
   obj [+0x10/+0x14/+0x18(12B)/+0x24/+0x28/+0x2c/+0x2d] (len-gated).
   ho-state ([[obj+8]+0xb8] pointee): +0x1a0 flags (0x800 gate, &3 gate),
   +0x1b0 state dword (1 default-write, 4/5 preserved, 2/3 in 1a1660 logic),
   +0x1b8 ptr (0 clear in 1a1550; triple-ptr/0 in 1a1660 dist arm). */
typedef struct audio_score_obj_38_1a1660 {
  void *vt;             /* +0x00 = 0x140b6d120 */
  void *holder;         /* +0x08 ([[+0x8]+0xb8] = ho) */
  float triple_a[3];    /* +0x10..0x18 */
  void *out_ptr;        /* +0x20 (0 or ->triple; NULL-hazard in copy arm) */
  float triple_b[3];    /* +0x28..0x30 (second f64 source) */
} audio_score_obj_38_1a1660;
typedef struct audio_emitter_env_22ec40 {
  void *vt;             /* +0x00 = 0x140b83960 (slot0 serializer 0x1402224d0, 1-slot) */
  uint32_t type_08;     /* +0x08 = 0x35 */
  int32_t id_10;        /* +0x10 */
  int32_t id_14;        /* +0x14 */
  float vec_18[3];      /* +0x18..0x20 (12B) */
  int32_t field_24;     /* +0x24 */
  int32_t field_28;     /* +0x28 */
  uint8_t flag_2c;      /* +0x2c bool */
  uint8_t flag_2d;      /* +0x2d bool */
} audio_emitter_env_22ec40;

/* session485: ticket protocol (fix #175 premise) -- helpers:
   0x14095e8d0 thunk -> 0x14095e6d0 core (361B): [rcx] state bits btr 8,
     owner-tid [rcx+0x48] vs GetCurrentThreadId (IAT 0x140a97180), recursion [rcx+0x4c]++/@e721,
     returns eax 0/2/3 (abort arms @e805/e80c -> callers 0x14095ef7c).
   0x14095e8f4 (19B+pad): sub [rcx+0x4c],1; jne skip; or [rcx+0x48],-1; LeaveCriticalSection (IAT 0x140a974b8).
   0x14095ebc4 (19B): vtable signal [rax+0x18] (CV object at lock+0x8).
   0x14095ec38 (84B): unlock via 0x14095e884 (or [rcx+0x48],-1/dec [rcx+0x4c]), OS wait (IAT 0x140a97c10 family, 927 refs), relock 0x14095e8d8.
   0x140174f30/0x140174fb0: factored claim/advance pair (1 site each whole-text, voice tail only).
   Whole-text census: ACQ 280 / REL 253 / SIG 104 / WAIT 82; owners with >=2 ACQ = 78 of 138 ticket owners (session484_out).
   bdd0 lock @ [mgr+8]+0x580 (rdi): fields +0x98 serving, +0x9c next-ticket, +0x50 cv, +0x48 owner-tid, +0x4c recursion.
   Merge shapes (fix #175): per-slot fold advance into claim, or per-fn hoist claim before loop @0x14028bdf5/advance after @0x14028bf90.
   ad80 keeps its own pair (@0x14028adc2/@0x14028af28) -- out of #175 scope. */

/* session486: device-mgr teardown split (fix #217) -- ctor 0x1401bbdd0 allocs:
     poolA vec @mgr+0x10 (24 slots, elem 0x1408ecc90, [vec]=1.0f @0x1401bbded),
     poolB vec @mgr+0x3d8 (1 slot, elem 0x1408ecbb0) + ring hdr @+0x408/410/414,
     poolC vec @mgr+0x420 (2 slots, elem 0x1408eca00) + hash hdr @+0x520/528/530,
     poolD vec @mgr+0x458 (4 slots, elem 0x1408ec9c0),
     effect/filter ids @+0x538..574 = 0, ticket lock @mgr+0x580 (95e8a0/95ebec).
   Dtor 0x1401bbf60 frees (zero AL): lock (95ebdc/95e88c), C/D via 0x1401bc190
     (8d8a50 buckets + 95c928 x2 slot arrays), poolB ring via 0x1408d8fc0,
     poolA/B slot arrays via 95c928. AL shutdown 0x1401abf80 frees NO exe memory
     (31x DeleteSources + detach/destroy/close only). App dtor tail 0x1401bea60:
     bc010(app+0x908) @0x1401bea75 then bbf60(app+0x2c8) @0x1401bea82.
   bc010 (clear of app+0x908 vecs) is NOT the mgr dtor -- do not merge.
   Order precondition (untraced gate): abf80 before bbf60 frees; tick-join unknown. */

/* session488: app-teardown order + tick-join gate (fix #218, closes #217 finding-4 debt).
   WinMain 0x14089bf90 loop-exit @0x14089c330-393 -> 277eb0 @c3a0 (config save, no join)
   -> 89c5b0 @c3a9 (AL shutdown via abf80 tail-jmp) -> 89c480 @c3b3 -> jmp 89c500
   (89c505 body) -> tail-jmp bea60 @c56a -> bbf60 exe free. ORDER: abf80 BEFORE bbf60.
   Join primitives: 17cd90 stop (lock +0x20, [obj+0x70]=1 @cde1, jmp 17ca90) census=3
   (@84c885 game dtor, @84df53, @23ea34); 17ca90 join (HANDLE [obj+0x8],
   WaitForSingleObjectEx IAT 0x140a975d8 @cab8, self-check GetCurrentThreadId 0x140a97180).
   Game vtable 0x140b104a0: slot0 89b260->89b2c0, slot3 84c850 (JOIN: cmp [331] @c86c
   -> 17cd90(ce1a0) @c885 -> clear [331] -> env-stop x3), slot4 84cbc0, slot6 84d380.
   App fns (89c5b0/89cc00/89c505) contain ZERO 17cd90; 17cc60 (slot0-body ce1a0 leg
   @89b5e2) is a dtor requiring pre-joined handle, NOT a join. [9a38] 17d3c0 task is
   app+0x9a38, NOT game+0xce1a0. RESIDUAL: slot0->slot3 link (89b2c0 middle) untraced. */

// === session497: game slot0/slot3/slot4 teardown disjointness (fix #219) ===
// Game vtable 0x140b104a0: slot0 0x14089b260 -> 0x14089b2c0 (member teardown, NO join),
// slot3 0x14084c850 (join via 17cd90 iff [game+0x331]!=0, then env-stop x3 + positional-stop),
// slot4 0x14084cbc0 (join via 0x14084df30 iff [331]!=0, then ring-vcall drains).
// slot0 body 0x14089b2c0 window: zero [331]/slot3/slot4/17cd90/17ca90 refs; ce1a0 leg =
// lock-destroy on [rdi+0xa0] (95ebdc/95e88c) + 0x14017cc60 @0x14089b5e2.
// 0x14017cc60: HANDLE dword at [obj+0x8] (via lea [rbx+0x8] cmp @0x14017ccab);
// null -> ret, live -> 0x1409b75b8 + int3 trap @0x14017ccb7-bc. No +0x70 set, no wait.
// Exit deletes dispatch slot0 only: 0x14089cc00 @0x14089ce33 ([9a30]), 0x140897330
// @0x140897430 ([9a20]) / @0x14089745d ([9a30]). Safety requires prior slot3/slot4 join
// (unproven); violation = loud int3 abort via 17cc60, not silent corruption.
// Direct censuses (session497): 84c850=0, 84cbc0=0, 89b260=0, 89b2c0=1 (@89b26f);
// abs hits: 84c850/84cbc0/89b260 = 1ea (vt slots), 89b2c0 = 0.

// === session499-505: pre-delete join trace (fix #220) ===
// 89cc00 (inner=[app+0x13d0], switch [inner+0x9a50] 0..4, 153 insns cc00-ce52):
//   modes 3/4 @cc46: [rax+0x18] on [9a20] @cc5d, reload, jmp cda9 [rax+0x20] @cda9;
//   mode2 @cc6f: slot0 [9a48] @cc83, [9a38] 17d3c0+free0xf0 @cc9b/ca8, slot0 [9a20] @ccd6,
//     [rax+0x18] on [9a20->rdi] @ccfe, jmp cda9;
//   mode0 @cd25: slot0 [9a40] @cd39, [9a38] @cd51/5e, slot0 [9a20] @cd8c, [rax+0x20] @cda9;
//   mode1 @cd10: jmp cdb3 (1b2e90/1b1f60 on [9a20]+8);
//   common tail @cdcc: slot0 [9a20] @cde5, slot0 [9a28] @ce02, [rax+0x18] on [9a30] @ce1c,
//     slot0 [9a30] @ce38, [0x140cfe3b8]=0 @ce46. Zero direct 17cd90/84df30/[331]/ce1a0.
// 897330 (sole caller 89c690 @c6bd): factoryA(0xb20, vt b6c900)->[9a20], factoryB(0xa80,
//   vt b15180)->[9a30]; slot0-deletes are wrapper dtors (8980b0/898030), no trap.
// Game provenance: dispatcher 8978c0 (mgr vt slot17) t3 alloc 0xce7c0 ctor 899650 (vt b104a0)
//   @89796e/799d -- who stores it into [9a20]/[9a30] NOT traced (vcall [rax+0x88] census=45).
// Wrapper slots: A vt b6c900 slot3=83a110 (join-refs=0), slot4=08fce0; B vt b15180 slot3/4=08fce0.
// Game vt b104a0 slot3(+0x18)=84c850 JOIN, slot4(+0x20)=84cbc0 JOIN (pefile re-verified).

// === session507-509: slot provenance (fix #221) ===
// Inner mgr (vt 0x140b18980, stamped @0x14089c465) slots +0x9a20/28/30/38/40/48,
// mode dword +0x9a50, deadline +0x9a54:
//   ctor 0x14089c3d0: all slots=0 (eax stores @c426..c449), mode=4 @c450.
//   897330 (sole caller 89c690 @c6bd): [9a20]=factoryA 0xb20 (slot16 8974f0),
//     [9a30]=factoryB 0xa80 (slot15 897290) -- wrappers, no game.
//   tick 0x1408e08d0 (rsi=inner, r12=0 @e08ec, r15d=1 @e09b6): switch [9a50]:
//     mode4 leg: [rax+0x28] loops on [9a20] (NOT [9a30]) -- asymmetry vs modes 3/2/1;
//     mode3 leg: loops on [9a30], THEN slot0-delete [9a48] edx=1 @e0cc2, task [9a38]
//       17d3c0+free0xf0 @e0cda/e7, move [9a28]->[9a20] with slot0-delete of OLD [9a20]
//       edx=1 @e0d13, store [9a50]=3 @e0d1c (mirrors 89cc00 mode2 arm);
//     mode2 leg: [rax+0x30] on [9a30] tail-call legs, then 8ef6f0 arm (task) @e0e6b;
//     mode1 leg: slot0-delete [9a40] edx=1 @e0ec6, [rax+0x20] on [9a20] @e0ede
//       (game slot4 join-shape IF game there), [9a50]=1 @e0ef1;
//     dispatcher: [rsi+0x10]!=0 gate @e110f/1116 -> call [rax+0x88] rcx=rsi @e1134
//       (mgr slot17 = 8978c0 create-by-type), slot0-delete old [9a28] @e1152,
//       store NEW -> [9a28] @e1155. Type = [inner+0x10] runtime -- UNPINNED.
//       Whole-text: sole such call (others are [9a20]/[9a30]-obj slot17 stubs).
//   8ef6f0 (sole caller mode2 leg @e0e6b): task 0xd0 -> [9a48], [9a38] arm 17d580, mode=2.
//   89ce60 (7 callers): stamps vt b98360, slot0-deletes ALL 5 slots edx=1, stores 0.
//   89cc00 mode0 @cd25 / mode2 @cc6f: slot0-delete [9a40]/[9a48], task, slot0-delete
//     [9a20], move [9a28]->[9a20], then [rax+0x18]/[rax+0x20] on NEW [9a20].
//   GAME IN [9a28] IFF [inner+0x10]==3 at @e110f -- not yet pinned. Game ctor
//   899650 sole caller @89799d (t3 leg); alloc sizes whole-text census=1 each (ce7c0).

// === session511-517: [inner+0x10] type-dword closure (fix #222) ===
// Inner mgr (vt 0x140b18980 `c_application`, stamped @0x14089c465; inner=outer+0x13d0):
//   [inner+0x10] = dispatcher type dword, read ONCE per tick @0x1408e110f
//     (r8d mov), gated je-skip @0x1408e1116, then CLEARED @0x1408e1120
//     (rbp=lea [rsi+8] @0x1408e111c, [rbp+8]=r12d=0) BEFORE the slot17 call
//     @0x1408e1134 -- consume-on-use, one-shot.
//   Initial value 0: sub-init 0x14027a4e0 (data obj vt 0x140b18bf0
//     `c_application_data`, called @0x14089c411 with rcx=inner+8) zeroes
//     [data+8]=0 @0x14027a4fd == [inner+0x10]. (Drafts' "@0x14027a51d" is
//     [data+0x10+0x10]=inner+0x28 -- different dword, do not cite.)
//   Whole-exe writer census (sessions511-517, objdump_text 2,854,040 insns):
//     * [reg+0x10] DWORD stores = 7,320 (2,844 fns); filtered 172 -> base-def
//       provenance: 0 inner-form hits (no lea [x+0x13d0] def, no [outer+0x13d0]
//       load chain into a +0x10 store).
//     * All-form [reg+0x10]/[reg+0x13e0] = 12,721; inner-slot-fn hits = 2
//       (session513: task-obj +0x10 lock inits, not inner+0x10).
//     * [outer+0x13e0] stores = 5 whole-text, ALL zero (session512/514/516/517):
//       @0x1407d5231 (r15d=xor0), @0x140807a83 (edi=xor0), @0x140808f74 (imm0),
//       @0x140814426 (esi=xor @0x140814275 -- only esi def), @0x1407cc517
//       (QWORD rbx=xor0 @0x1407cc353 = whole-object zero sweep, not a setter).
//     * mgr vt slots 0..17 (heads + extents): NO [this+0x10]=arg setter;
//       slots 1/3/4/5/7/8/9/10/11/12/13 are [9a20]/[9a30] forwarders
//       (call [rax+0x40..0xa8] on slots), slot0/2 mode-forwarders, slot14
//       clear-all, slots 15/16 factories, slot17 dispatcher 0x1408978c0.
//     * data vt 0x140b18bf0 (`c_application_data`): slot0 only entry
//       0x14027d2b0 (16 insns, no +0x8 store); no setter method exists.
//     * tick caller thunk 0x14089c620 (jmp @0x14089c62a): rcx+=0x13d0 only,
//       no stores; fn 0x14089c690 likewise 0 stores.
//     * Inner ctor fn 0x14089c3d0 itself: 0 [+0x10] stores (session514 E) --
//       the zero comes from the sub-init call, not the tail.
//   CONCLUSION: static value-set of [inner+0x10] = {0}. The dispatcher leg
//   @0x1408e1134 is statically dead (gate je taken every tick); its result
//   store [9a28]=rax@0x1408e1155 would store 0 (dispatcher returns 0 for
//   type 0: xor eax @0x1408978fa) even if entered. Game object (type 3)
//   therefore NEVER reaches [9a28] via any traced static writer; #220/#221's
//   conditional trap chain is MOOT unless a writer outside this census
//   (memcpy/whole-object sweep at runtime, deserialize, JIT) exists --
//   that remainder is UNTRACKED, not disproven. Do NOT claim the game state
//   is unreachable at runtime; DO claim no static writer exists.

// === session519-520: loader-chain .pdata-bounded re-dump (fix #223) ===
// .pdata extents (raw pefile session520): 183600..1838d8 (728B), 193960..193d4f
// (1007B), 182dd0..18334b, 182d10..182d37 (39B head; full ret @182dab/db8),
// a9550..a9885 (821B), a9890..a9931 (161B), cb460..cb54a head (234B; full ret
// @cb653, fail -1@cb687/-2@cb676), a9940..a9a07 (199B).
// 183600 mode switch: cmp r15d,5/ja default @1836b7-bb, jt [rdx+r15*4+1838c0]
// @1836c8-d3, entries 0/1/5->1836d5, 2/3->18376d, 4->1837e4 (pefile table read).
// Arms A/B call 182dd0(path) then 182d10(tmp,out) and return its al; 182d10:
// fopen "rb" @182d1d (0x1409afcac @182d24), NULL->al=1 @182db8-bd, fread
// 0x1409b09a8 @182d99, fclose 0x1409b0454 @182da1, success al=0 @182dab.
// a9550 .ogg arm polarity: loader al==0 (success per 182d10) -> jne @a9649-4b
// TAKEN to @a96ff (free strings, jump @a9729 to valid block) -- NO alBufferData
// on that arm; [rbp+0x17] pcm ptr stays 0-init @a95bb, freed never; valid=1
// @a9817 + USED guard @a981c. Therefore missing .ogg (fopen fail, al=1) also
// lands in cb460 fallback arm @a9651 (rcx=[rbp-0x19] empty bytes) -- cb460
// -1 fail unchecked -> huge size. BOTH loader outcomes fail-open; see #223.
// cb460 tail: *pcm_out [r12]=decoded @cb60f BEFORE c9ff0 cleanup @cb613;
// success eax=frames @cb62a; grow fail frees + -2 @cb654-676; 0x770B stream
// struct on stack @cb4ac. Callers: a9550 @a966b + 27e6e0 @e7f9 only.
// 27e4b0 miss tail @e5b1-621: no wrapper-valid check before 0x1408ecde0 cache.

// === session522: classifier per-axis fallback factor decoded (fix #229) ===
// fn 0x14075a490 entry ring walk, per entry rdx. Local coords (doubles):
//   xmm7 = local x, xmm6 = local y, xmm5 = local z (matrix block lines
//   @0x14075a621-6b1: [rdx+0x230..0x280] 3x3 * relpos [rdi]+trans [0x298/2a0/2b0]).
// Bounds (entry doubles): inner lo/hi x=[0x2b0]/[0x2c8], y=[0x2b8]/[0x2d0],
//   z=[0x2c0]/[0x2d8]; outer lo/hi x=[0x2e0]/[0x2f8], y=[0x2e8]/[0x300],
//   z=[0x2f0]/[0x308] (outer pair loaded into xmm10/xmm12/xmm14 on the
//   transition path @0x14075a70f/737/75f; xmm1/xmm11/xmm13 = outer lo).
// Gate A (inner box, @0x14075a6a1-f7): 6 comisd, jb (CF=1) to fallback
//   @0x14075a6fd on ANY lo/hi violation; jae (CF=0,ZF=1) at the last
//   (z_hi>=z) with all prior non-jb -> fully-inside arm @0x14075a8ce
//   (xmm8=maxss(,[0x228]), xmm9=maxss(,[0x22c]), xmm15=1.0). NaN coords:
//   comisd sets CF=ZF=PF=1 -> jb taken at first compare -> fallback, where
//   every span comisd also jb-taken -> entry skipped @0x14075a8c7 (safe).
// Gate B (outer box, @0x14075a705-768): 6 comisd, jb -> skip @0x14075a8c7
//   (entry contributes nothing). Post-condition entering factors:
//   outer_lo <= coord <= outer_hi on all axes (NaN excluded by gate).
// Per-axis factor (x @0x14075a773-d6 shown; y/z identical shapes):
//   lo-side (inner_lo > coord): f = (coord-outer_lo)/(inner_lo-outer_lo)
//     divss @0x14075a797, denom Wlo = inner_lo-outer_lo (UNGUARDED).
//   hi-side (coord > inner_hi): f = 1-(coord-inner_hi)/(outer_hi-inner_hi)
//     divss @0x14075a7c5, denom Whi = outer_hi-inner_hi (UNGUARDED).
//   inside (else): f = 1.0 (xmm2=xmm4=1.0 @0x14075a7d3).
//   y divss @0x14075a7f7/@0x14075a825, z @0x14075a857/@0x14075a882 -- same
//   forms. Denominators are entry-data (spatial volumes), NOT guarded by
//   any test or eps in the fn; inner==outer on a side gives div-by-zero ->
//   f = +/-inf or NaN, then minss @0x14075a896-89a propagates: minss with
//   NaN returns the SECOND operand (xmm2 initially), so a single NaN axis
//   is silently masked (x NaN -> xmm2 stays NaN? minss xmm2,xmm3: if xmm3
//   NaN, result = xmm2 (the x factor); if xmm2 NaN result = xmm3 ... ordering
//   @a896 minss xmm2,xmm3 then minss xmm2,xmm0(z): earlier NaN can be
//   replaced, later NaN replaces -- final xmm2 NaN iff z-factor NaN, else
//   finite min of the non-NaN ones; inf factors saturate minss to the finite
//   others. Recorded raw; no crash (float div never traps).
// Accumulate (per contributing entry): f = min(Wx,Wy,Wz) -> xmm0=xmm1
//   copies; w8accum xmm8 = max(xmm8, f*[rdx+0x228]) @0x14075a8b9;
//   w9accum xmm9 = max(xmm9, f*[rdx+0x22c]) @0x14075a8c2;
//   xmm15 = max(xmm15, f) @0x14075a8ac/be. Fully-inside entry: f:=1.0
//   via maxss with raw weights @0x14075a8ce-d7. No-cell/empty-ring: all 0.
// Tail: [game+0x1478]/[[rsi]+0x1598]/[[rsi]+0x16b8] = xmm15 (layer+0x10
//   crossfade t, consumed by d410 @0x14028d5fb/d6d7/d763 -- session101).
//   Call @0x14075a93b: rcx=[rsi]+0x1408 (positional+0xe8 blend), xmm1=xmm9
//   (w1 accum), xmm2=xmm8 (w0 accum) -- CONFIRMED by movaps @a911/a918.
// 28a9a0 (slot0 @dev+0x550): clamp01(xmm1)->[rbp+0] @0x14028aa34-40 is
//   w1agg = clamp01(xmm9); clamp01(xmm2)->[rbp+4] @aa45-51 is w0agg =
//   clamp01(xmm8). Writes: p3=LOWPASS_GAIN? (param 3) = w0agg @aa61-69;
//   p4 = 0.2 [0x140bb3ff0] @aa79-86; p5 = w1agg*10.0 [0x140bb4ad4] + 0.1
//   [0x140bb3f50] @aa96-b0 (range [0.1,10.1]); alAuxiliaryEffectSloti
//   slot0 @aacb + flush @aad1. So the spatial classifier drives slot0
//   param5 over a 100:1 range from w1agg, param3 = w0agg in [0,1].
// ABI note: 28a9a0 homes blend+0x10 (device) at [rbp+0x10] @aa56;
//   [rbp+0]/[rbp+4] are blend-base floats +0x00/+0x04 (SAME qwords the
//   a610 tail reads as [r14+0x2c] siblings -- blend+0x00/+0x04 = the
//   clamp01(w1)/clamp01(w0) caches; NOT written by a610).

/* session523 (2026-12-10): edc0 raw-arm routing closed (fix #88 leg).
   Gate @0x14031ee20-36: 5-byte PREFIX test (incl NUL) on [entry+0x20]
   from offset 0 vs ".ogg" @0x140b87228 (rcx=r12=0; cmp rcx,5).
   Entry (0x30, ring [rsi] arr / [rsi+8] modulo / [rsi+0xc] base /
   [rsi+0x10] count @ee00-10, idx=(base+i)%mod @ee07):
     +0x00 char* name (decoded name, hash key for 27e6e0 @ee55-81)
     +0x08 u32 len
     +0x10 data ptr/base for cb460 source (r8=[rsi]+0x10+idx*0x30 @ee99-a0;
         cb460 rcx=[rbp] edx=[rbp+8] @0x14027e7f2/f5 -- in-memory bytes,
         NOT a filename)
     +0x18 u32 offset (unset by dumped code; layout per session323)
     +0x20 char* gated ptr (compared from offset 0; in cfg-node layout
         0x140903290 this field holds the doc ptr @0x1409033fd -- layout
         of edc0 entries NOT pinned here; prefix semantics are
         layout-independent)
   27e6e0 MISS tuple raw: cb460 @0x14027e7f9 UNCHECKED eax ->
   size=ch*[rsp+0xa0]*frames*2 @e808/80c -> a9890 @e82d MONO16.
   Definition serializer keys (pefile): "audio_filename_start"
   @0x140b64810 -> def+0x148 @0x1403191fd/20a (getter 0x140190a90);
   "audio_filename_loop" @0x140b64858 -> def+0x158 @0x140319266;
   "audio_filename_end" @0x140b64840 @0x1403192cf.
   Asset census (executable, this session): 43 distinct
   audio_filename_* values in rom/data/definitions/**; ALL
   "audio/..." paths, 0 bare, 0 starting ".ogg", all 43 stereo
   (Vorbis channel byte = header+10). => raw arm unreachable for
   shipped defs; file arm (a980->27e4b0->a9550) is the shipped path.
   Do NOT re-census; reopen only on a ".ogg"-leading gated string. */

/* session524 (2026-12-10): 1a49d0 full-body spatial query (supersedes
   session476 "head only" note). .pdata 0x1401a49d0..0x1401a4d29 (0x359);
   entry after int3 pad @0x1401a49c9-cf, ret @0x1401a4d28.
   Frame: lea rbp,[rsp-0x3c0] @0x1401a49e0, sub rsp,0x4c0 @0x1401a4ae8;
   cookie [rbp+0x3a0]; xmm6 saved [rsp+0x4b0].
   Args: rcx->r13 (holder; only [r13+0x20] read, twice @bea/@c85),
   rdx->r15 (pos double[3]), xmm2 vertical (cvtss2sd -> [rbp-0x70] low
   qword @0x1401a4ab7 + [rbp-0x50] @0x1401a4abc), r9->rbx (out ring),
   stack20 @[rbp+0x420]=0x7f (both callers), stack28 @[rbp+0x428]=0xff.
   Stack query ctx at [rbp+0x40] (size ~0x388+; ctor 0x1400d8780
   @0x1401a4acd stamps vt 0x140ae4a80 then loops cb690 (ret/rcx echo
   stub @0x1400cb690: mov rax,rcx; ret) over 3x0x20 blocks at +0x10/+0x90;
   fields: [rbp+0x230]=4 @af3, [rbp+0x1e0]=4 @be0, [rbp+0x288] counter
   inc x2 @b59/b7f, [rbp+0x1c8]/[rbp+0x1d8]=&[rsp+0x50] (out-vec ptrs),
   matrix copies [rbp-0x40..+0x10]->[rbp+0x50..0xa0] @b87-bb9,
   pos -> [rbp+0x20] (movups [r15] @bc0) + [rbp+0xb0] copy,
   [r15+0x10] movsd -> [rbp+0x30]/[rbp+0xc0] @bd5/d9.
   Pre-query table churn at [rsp+0x50]: ae5db8/dword 0x23 -> ae6008 ->
   ae4df8 (consts [0x140bb60f0]={1.0,1.0} f64 @a61, [0x140bb5630]=
   {1.0,0.0} f64 @a6d, [0x140bb4400]=0.04 f64 @a78) -> ae4ef8/dword 8
   @a8c/a91 (final vt [rsp+0x50]=0x140ae4ef8 before ctor call; slots
   {0x1400d9fa0,0x140103bf0,0x1400f9b00,0x1400f9cc0,0x1400f9ca0,
   0x1400fcb30} pefile qwords).
   Helper obj [rbp+0x390]: malloc(0x80) via fn-ptr [0x140cc36d8]
   (init 0x14015a790: aligned alloc via [0x140cc36c0] init 0x14015a750,
   header store [rbx-8]; ecx=0x80 @0x1401a4b11 via lea ecx,[rdx+0x70]
   edx=0x10) @0x1401a4b14; if ret!=0 ctor 0x1400ceeb0 @0x1401a4b2c
   (vt ae45f8->ae44f0->ae47c0, zero fields +0xc/18/28/34/40/54/60/70,
   bytes +0x20/+0x48/+0x68=1, gate [rcx+0x10]<2 -> inc cef654 + malloc
   0x50 @0x1400cef20) else [rbp+0x390]=0 @b33. Free: vcall slot0
   (edx=0) @0x1401a4cb2 on helper, then if helper!=0 inc cef650 +
   free via [0x140cc36d0] (init 0x14015a7f0: jmp [rcx-8] -> [0x140cc36c8]
   init 0x14015a780 jmp CRT) @0x1401a4cbb-cc6. NOTE: cc36d0/d8 are
   .data fn-ptr globals (RVA 0xcc36d0/d8), NOT IAT (IAT is 0x140a97xxx).
   Execute: rcx=[[r13+0x20]] vt, call [rax+0x40] (slot8) @0x1401a4c03
   args (rdx=&ctx, r8d=[rbp+0x420], r9d=[rbp+0x428]); fills
   [rbp+0x380]=arr, [rbp+0x374]=count. Finalize: call [rax+0x48]
   (slot9) @0x1401a4c90 (rdx=&ctx only). Slot tables at runtime =
   [[holder+0x20]] vtable (identity unproven; holder arg1 differs per
   caller: 562da0 arg4=r14 @0x140562026; 59a5f0 arg5 [rbp+0x280] @670).
   Teardown: call 0x1400f1820(rcx=&ctx) @0x1401a4cd1 (vt ae5690
   {0x1400f17c0,0x1400d8710,0x1400d8730,0x1400d8770,0x1400d8b20,
   0x1400d8e30}; frees [ctx+0x340] if byte+0x348!=0 via cc36d0 +
   inc cef650 @0x1400f1851-57, zeroes; then [ctx+0x238] if byte+0x240
   @0x1400f188a, zeroes).
   Out ring (rbx=r9): {void** arr +0x00, u32 mod +0x08, u32 base +0x0c,
   u32 count +0x10} (8B cells). Loop @0x1401a4c20: jle skip if
   count<=0 @c0e; per i: p=[arr+i*8] (arr=[rbp+0x380]), q=[p+0x1f8]
   @c2b, skip if q==0 @c35; grow if count==mod (cmp ecx,r8d @c3e ->
   edx=max(2*mod, r15d=3), call 0x1408e2260 @c51); idx=((base-1)+
   newcount)%mod via inc count @c5f, eax=[base]-1+count @c62-67,
   div r8d @c6b (r8d reloaded [rbx+8] post-grow @c59; mod>=3 on this
   path: grow floor 3 / caller-zeroed-then-grown); [arr_out+idx*8]=q
   @c71. Return: setne bl (count!=0) @c98, movzx eax,bl @cf4.
   ZERO OpenAL: 11 calls listed in SYMBOLS-D session524 line; no IAT
   0x140a97xxx refs in body (census this session).
   Callers zero the out ring: 562da0 [rsp+0x50/58/60]=0 @0x140562e33-3d
   (arr/mod/count; base at +0x5c read post-call @0x140562e9e),
   59a5f0 [rsp+0x58/60/68]=0 @0x14059a6ec-707 (out at [rsp+0x58]).
   Both consume mod via div post-call (562da0 div ecx @0x140562ed4;
   59a5f0 div r8d @0x14059a7a8) -- mod==0-with-count>0 unreachable by
   grow-floor (same conclusion as session479 div family). */
struct audio_spatial_query_out_ring {
    void **arr;        /* +0x00 cells of [candidate+0x1f8] ptrs */
    uint32_t mod;      /* +0x08 divisor ring cap (>=3 when count>0) */
    uint32_t base;     /* +0x0c ring base (idx uses base-1+count) */
    uint32_t count;    /* +0x10 live entries; return = (count!=0) */
};


/* session525 block: arm1 callees of 0x140562da0 (296940 / 4c1c90 / 4c2e60), fix #232 */
typedef struct pw_lazy_static_guard_d06810 {
    /* 0x00 */ double pad0; /* placeholder offsets are guard-dword @0x140d0102c (separate global), object @0x140d06810 */
} pw_lazy_static_guard_d06810;
/* call_once anatomy (0x140296940, 0x5f): guard state dword *0x140d0102c (-1=constructing),
   TLS thread-id fast path gs:0x58, ctor 0x1402963c0 (sole caller), atexit 0x14095cce4,
   lock/unlock 0x14095c818/0x14095c7b8. Returns &0x140d06810. Arm1 reads BYTE [obj+0x4a] @0x1405633a3. */
typedef struct pw_ring_hdr_0x14 {
    /* +0x00 */ void **arr;      /* 8-byte cells */
    /* +0x08 */ uint32_t mod;    /* cap (divisor) */
    /* +0x0c */ uint32_t base;   /* ring base */
    /* +0x10 */ uint32_t count;
} pw_ring_hdr_0x14;
/* 4c1c90 out: double[6] = {min0,min1,min2,max0,max1,max2} seeded +/-inf (0x7fefffffffffffff / 0xffefffffffffffff),
   per-entry matrix from entry+0x348..0x378 (0x80 clone) + floats entry+0x2c8..0x304 step 4 (16 floats, cvtps2pd). */
/* 4c2e60 segment arg (rbx): { p0 double[3] @+0x00, p1 double[3] @+0x18 } transformed via query+0x190 matrix (0x140178d90);
   out ring (rsi): pw_ring_hdr_0x14 with 0x48-byte hit records:
   +0x00 double xyz (hit payload), +0x08 dword, +0x10 ptr(r13), +0x18 double xyz (cell ints packed),
   +0x20 dword z-cell, +0x28 ptr(r13), +0x30 ptr, +0x38 float sort-key, +0x3c/+0x40/+0x44 dwords.
   consts pefile: [0x140bb4728]=4.0 f64 (endpoint scale), [0x140bb413c]=0.5f (floorf bias). */

/* session528 block: dll error-path pricing (0x18000b2c0 set_error helper + gates), fixes #91/#103/#109/#112 */
typedef struct openal_error_helper_18000b2c0 {
    /* alloc 0x100 align16 @0x180069760, zero-fill @0x18006dbaa, vsprintf IAT __stdio_common_vsprintf @0x180072730,
       heap-grow @0x18000b1c0 on overflow, strlen walk, log gate [0x180129dd0]>=2 -> printer 0x18004ae70 (fmt @0x180074990),
       trap gate [0x18012b3ee] -> IsDebuggerPresent@0x180072088/DebugBreak@0x180072090,
       lock cmpxchg [ctx+0xe8] @0x18000b46b, optional handler callback (flags [ctx+0x1d0]&4, ecx=0x1224 @0x18000b4c9),
       _aligned_free IAT 0x180072590 @0x18000b4e8. 554 call/jmp sites whole-dll. */
    uint32_t err_code;      /* edx arg (0xa001/0xa002/0xa003/0xa004...) */
} openal_error_helper_18000b2c0;
/* Gate globals (dll base 0x180000000): log_level dword @0x180129dd0 = 1 (in-raw .data; ALSOFT_LOGLEVEL env parse
   @0x180026c23-ca6 via strtol IAT 0x180072550, clamp<=4; >=2 enables print);
   al-trap byte @0x18012b3ee = 0 (in-raw; ALSOFT_TRAP_AL_ERROR parse @0x18002747a, value "true"/strtol==1);
   alc-trap byte @0x18012b430 = BSS-zero (ALSOFT_TRAP_ALC_ERROR @0x1800275a7/d0);
   global alc cell @0x18012b44c (BSS). Exe: ALSOFT strings = 0 hits; SetEnvironmentVariableW sites = 2 (CRT loops
   @0x1409cf2f4/@0x1409d5606, no ALSOFT literal) -> gates exe-unreachable, user-armable via environment.
   alGetError @0x18000b540: anchor 0x1800237a0 + xchg [ctx+0xe8] @0x18000b5df (valid) / CONST 0xa004 @0x18000b5d6 (null),
   log gate [0x180129dd0]>=2 @0x18000b569 + trap gate [0x18012b3ee] @0x18000b590 on null arm only; NO _Mtx_lock either arm. */

/* session531 block: 8ebf10 descent + #43 chain + mood clamp trigger set, fixes #30/#43/#96/#232 */
/* 0x1408ebf10 (pdata stub 0x42 tail only; body to ret @0x1408ec1f3): octree descent, ZERO div,
   calls 0x140187280 (overlap test) @0x1408ec0f0 + self @0x1408ec132. Entry: r8->[rsp+0x18] @ebf10,
   rcx->[rsp+0x8] @ebf15, [r9]->[rsp+0x68] @ebf29; [r9]==0 -> ret @ebf34. cellSize==1 ([rsp+0x158]==1
   @ebf42-49) -> tail-jmp 0x1402924c0 @ebf71 (undumped). Else ebp!=1 descent: outer loop over
   cellSize/2 steps @ec000-ec19c, inner 2x2 @ec024-17f (esi=2 @ec03c), segment endpoints biased
   -0.5 [0x140bb413c] @ebfc1, cells tested @ec0f0, recursion r9=&[r12+idx*8] @ec109 (r12=[rsp+0x68]
   ring arr, ebx idx stride4 @ec145), r8=r13=[rsp+0x140] forwarded @ec02f/ec0ff. Body stores ONLY
   to [rsp+0x..] locals ([rsp+0x50] depth counter @ec01b/171) -- NOTHING to any ring header;
   r8 out-ring ptr never reloaded after entry swap. => 4c2e60 hit-ring [rsp+0x40] mod floor UNPROVEN
   (count gates @4c34e6/@4c33e3 only). Float const pefile: [0x140bb413c]=0.5f. */
/* #43 chain (fresh dumps session532/533): 93c5c0 ret0 @93c691 / ret1-always @93c6e3;
   94d260 vec-untouched rets @94d3f7 (empty list) / @94d30c (exhausted); 9596f0 epilogue @959b90;
   ab5e0 eax-untested (nop @ab714) + unconditional div [rcx+0x28] @ab833. */
/* Mood clamp @860646: 0x1408f6920 unsigned [0,4]; passing set {0,1,2,3,4}; only 0 dangerous. */
typedef struct broadphase_descent_8ebf10 {
    /* arg4 r9 = ring hdr ptr {arr@[r9], ...}; cellSize stack dword [rsp+0x158] (1 -> leaf engine 2924c0) */
    uint32_t cell_size; /* ebp */
} broadphase_descent_8ebf10;


/* ==== session535-538 (2026-12-10): cellSize==1 leaf 0x1402924c0 + hit-ring floor PROVEN ====
   0x1402924c0 broadphase_cell_leaf_emit_hit (.pdata ..0x140292652, 402b; entry after int3 pad
   @0x1402924bc-bf following prev fn ret @0x1402924bb; ret @0x140292651):
     args: rcx = cell {+0x08/+0x0c/+0x10 int XYZ, +0x14 flags dword}, rdx = world/segment,
           r8 = out ring {+0x00 arr, +0x08 mod/cap, +0x0c base, +0x10 count} (8B cells).
     gate: eax=[rcx+0x14]; test al,1 ja build @0x140292501; test al,2 ja build;
           test al,4 jbe ret @0x1402924ed; cmp BYTE [rsp+0xc0],0 je ret @0x1402924fb
           ([rsp+0xc0] = caller stack byte arg -- identity per descent frame, recorded as-read).
     AABB: ints [rcx+0x10]/[+0xc]/[+0x8] cvtdq2pd, lo = v-0.5 / hi = v+0.5
           (f64 const 0.5 [0x140bb4580] pefile-verified) -> stack lo [rsp+0x50..]/hi [rsp+0x68..];
           zero-init out [rsp+0x28..0x48]; call 0x140187280(rcx=&lo, rdx=world) @0x140292592;
           test al; je ret @0x140292599.
     emit: alloc 0x28 via 0x14095ca68 @0x1402925a4 -> rbx; zero [rbx]/[rbx+8]/[rbx+0x10];
           ring push: ecx=[rdi+0x10] count, r8d=[rdi+0x8] cap; if count==cap:
           edx=max(2*cap, 0x20) (lea edx,[r8+r8] @0x1402925ca; cmp edx,0x20/cmovb @0x1402925d3-d5)
           -> call 0x1408e2260 @0x1402925db; reload ecx/r8d post-grow;
           inc count @0x1402925e7; idx=((base-1)+count)%cap (div r8d @0x1402925f5, r8d reloaded
           post-grow @0x1402925e3) -> [arr+idx*8]=rbx @0x1402925fb; [rbx+0x20]=rsi (cell src);
           copy [rsp+0x40..] -> [rbx+0xc] @0x140292603-08; point float copies [rsp+0x28/30/38]
           cvtpd2ps -> [rbx]/[rbx+4]/[rbx+8] @0x14029260c-33. epilogue restore + ret.
     calls in body = {0x140187280, 0x14095ca68, 0x1408e2260} ONLY. ZERO IAT/OpenAL.
     sole incoming edge whole-text: jmp @0x1408ebf71 from 0x1408ebf10 (cellSize==1 arm).
   0x140187280 aabb_overlap_test_3d (.pdata ..0x140187392, 288b): 6x comisd axis separations
     over double lo/hi blocks (+0/+8/+0x10 mins, +0x18/+0x20/+0x28 maxs); miss -> xor al,al
     ret @0x140187312; hit -> ret @0x140187323. Used by descent @0x1408ec0f0 + leaf @0x140292592.
   0x1408e2260 ring grow (8B entries; .pdata stub, body to ret @0x1408e2340):
     if newcap==[vec+8] je ret @0x1408e226f; if newcap==0 je @0x1408e2341; alloc newcap*8 via
     0x1409b6adc; copy live span [base..base+count wrap] via 0x1409a1120 x3; free old via
     0x1409b6ac0; [vec+0xc]=0, [vec]=newptr, [vec+8]=newcap. Twin of 0x1408e14a0 (0x10-entry).
   0x1408ebf10 descent -> leaf chain (closes session531 finding-1 caveat):
     cellSize arg = stack [rsp+0x28] at every frame (caller @0x1404c33af writes 0x200;
     recursion writes sar(ebp/2) @0x1408ec107 -> [rsp+0x28] @0x1408ec124). Descent body
     contains ZERO divs and ZERO ring-header stores (stores = [rsp+..] locals + [rsp+0x50]
     counter only); the ONLY ring writer is the leaf. r8 out-ring: entry store [rsp+0x18]
     @0x1408ebf10 (callee-saved spill, never reloaded on the ebp!=1 path because r8 is
     forwarded as r13=[rsp+0x140] @0x1408ec02f -> r8=r13 @0x1408ec0ff; [rsp+0x140] is the
     caller's r8 spill slot in the descent frame -- same pointer, different slot). Leaf tail-jmp
     preserves r8 (rdi=r8 @0x1402924da) untouched across the jmp.
   Hit-ring floor verdict (4c2e60 @33fe/@340a/@3509 div r11d=[rsp+0x48]):
     caller zero-inits ring @0x1404c308b-99 BEFORE call @0x1404c33cd; count becomes >0 only via
     leaf pushes, each grow-floored to cap>=0x20; post-call reads gated cmp ebx,1 jbe @0x1404c33e3
     + test ebx,ebx; je @0x1404c34e8. count>0 => cap>=32 => div by zero UNREACHABLE.
     Session531's "floor UNPROVEN" caveat is SUPERSEDED (mod IS floored, by the leaf grow).
     Do NOT claim session531 finding-1 open; do NOT mint a new #96 number for 2924c0/8ebf10.
   Neighbours (NOT this fn, no .pdata entry at these addrs -- do not symbol as entries):
     @0x140292660 (zero-init helper, no .pdata), @0x140292670 (copy helper, no .pdata),
     @0x140292690 (float scale helper, no .pdata). Next .pdata entries @0x1402926e0/@0x1402927b0/
     @0x140292850 are separate fns (out of scope).
*/

/* ==== session542 (2026-12-10): aa310 poolC poll anatomy + detach census + fade matrix ====
   PoolC loop (2 slots stride 0x28, r15=poolC+8): active byte [slot+0x20] gate
   @0x1401aaf60, then per frame: alGetSourcei(BYTE_OFFSET 0x1026) @0x1401aaf8e
   (r12d) + alGetSourcei(BUFFERS_PROCESSED 0x1016) @0x1401aafb1, each + discarded
   alGetError (@0x1401aaf94/b7). r12d consumed @0x1401ab182 (remaining =
   tile_byte_len - r12d vs 0x1aeaa0 threshold @0x1401ab176) on BOTH processed==0
   and processed>0 paths -- BYTE_OFFSET poll is the pre-buffer trigger, NOT waste.
   Drain single-shot: 1x alSourceUnqueueBuffers @0x1401aafda when processed>0
   (@0x1401aafc2 jle skip), history-id search @0x1401ab010-045, release a9a10
   @0x1401ab088, cursor advance @0x1401ab134-15c. Voice drain in same fn loops
   (@0x1401aa924 ja -> @0x1401aa780); poolC does not (fix #236, verify-first).
   Detach tails (SOURCE_STATE polls, finish-detection): poolC x2 @0x1401ab4e5,
   poolD x4 @0x1401ab555, poolB tail chunk @0x1401a9f40 poll @0x1401a9f5b
   (chunk of logical 0x1401a9c40, NOT an entry -- session314).
   Fade gain matrix: state0 (fade-in) + state2 (fade-out) write gain/frame
   @0x1401ab37c/@0x1401ab4a4; state1 (playing) byte+0x54==0 skips write
   @0x1401ab3ea. Create denom safety @0x1401ab993-9de (dur<=0 incl NaN ->
   state1; fade-out denom >0 via @0x1401ab3f0-f9 guard).
   Census: 289 OpenAL sites (alGetError 128, alGetSourcei 10), aa310 heaviest (63).
*/

/* ==== session543-546 (2026-12-10): listener second-half collapse + velocity absence + menu pose gap ====
   Listener vec construction (mega 0x1407425a0, A/B-owned; D datum only):
     [rbp-0x60]=xmm6 / [rbp-0x5c]=xmm10 / [rbp-0x58]=xmm12 @0x14074834d-58 (vec A)
     [rbp-0x40]=xmm3 / [rbp-0x3c]=xmm9  / [rbp-0x38]=xmm11 @0x14074833c-47 (vec B)
     second blend xmm15=0 @0x140748276 -> vecA/vecB = raw [r15+0xa88..0xaa8] rows
     (mulss-by-0 x6 @0x14074827a/b5/ca/e6/fe + @0x140748307/325); first-half blend
     (xmm15 @0x140748136, xmm9=[rbp+0x20]) feeds [rax+0x13c8..0x1400] only.
     normalize 0x140175690 x2 @0x1407483ed/3fa: len2 @0x1401756be-d6, sqrtss,
     comiss len,0 jbe @0x1401756f3-0f6 -> (1,0,0) @0x140175707-13 ([0x140bb434c]=1.0);
     NaN comp -> len NaN unordered jbe TAKEN -> (1,0,0) (session363 fate table).
     signmask [0x140bb6380] bits 00000080 = -0.0 (pefile session544); xorps @0x14074840c/429/439/456.
     stores [r12+0x800/804/808] @0x1407483ca/d9/e3; alListener3f(0x1004) @0x140748470;
     alListenerfv(0x100f,[rbp+0x7d0]) @0x140748482. Lock [r12+0x848] rel @0x1407483c1 before writes.
   Absences (session545 whole-text ecx-immediate censuses, objdump_text.txt):
     mov ecx,0x1006 (AL_VELOCITY) = 0 hits; ecx 0x1004/0x100f in 0x140800000..0x140900000 = 0 hits.
     Menu voice enqueue 0x1401ac6a0 callers @0x14085f159/@0x1408601e0 write NO listener state.
   Distance model: alDistanceModel(0xd003) @0x1405e7bb2 (game init 0x1405e7b20) +
     @0x1405f5c9f (menu init 0x1405f5c40) -- no alGetError after either (session90/127 stands).
   Do NOT claim: menu resets listener; velocity written; xmm15 blend feeds listener vecs.
*/

/* ==== session548 (2026-12-10): bdd0 inf-pitch fate chain ====
   bdd0 (0x14028bdd0) pitch block @0x14028bee2-bf30: source r9=[[chan+0x68]]->0, hole gate ONLY test @beef je @bf37.
   freq: [chan+0x10] null -> r8d=0 @bf0b; else r8d=[ [chan+0x10] ]+8 @bf05 (NO zero test).
   pitch = cvtsi2ss([chan+0x3c]) / cvtsi2ss(r8d) @bf14/bf1f/bf24 -> alSourcef(PITCH) @bf30 (no flush).
   chan+0x3c (b2e0 @b3ae-cd) = (int)(freq_at_create * pitch_mult[rsp+0xa8]); gain clamped, pitch_mult NOT.
   freq==0 shapes (wrapper+8): valid-empty (a9940 zero @9975-7c + a9550 loader-fail @96ff skips @96df copy) => 0/0 NaN;
   null holder at create/update => 0; numerator>0 + freq==0 at update (swap) => +inf; cvtt inf @b3c8 -> INT_MIN -> -inf.
   Dll pitch arm @0x180013686 -> @6c9: comiss 0,val jb err @6d3 (neg/NaN), else store (%rdi)=val @6d9 (+inf STORED).
   Rejected: err 0xa003 @0x1800140dc via set_error @0x18000b2c0 (alloc+vsprintf, session528).
   Mixer @0x18002a80a pitch -> step: *@90b; >255.0 [0x1800f4a10] -> 0xff000 steps @918; else *4096.0 [0x1800f4a14] @91f cvt+min1 @92c-935.
   AL_PITCH census (whole-text edx=0x1003): exactly 5 sites (@996f clamped, @9b03 1.0f, @9d16 xmm6, @a355 1.0f reset, @bf28 bdd0 computed).
   c1b0 pitch tail @0x14028c2f1-c325: GetSourcei+flush ONLY (no pitch write); census 2 (@b51c/@bcb6).
   Do NOT claim: NaN stored; +inf unbounded; bdd0 freq-gated; c1b0 pitches. #91 key=(+0x3c,freq), skip freq==0.
*/

/* ==== session550 (2026-12-10): gain-chain numeric closure (c390 -> +0xe4 -> slot+4 -> dll) ====
   c390 (0x14028c390) clamp trace @0x14028c41e-470 (raw session550_out): factor divss @c432;
   clamp1 comiss factor,0 ja @c448 @c43e (NaN -> fallthrough floor xorps @c443 = 0);
   ceiling comiss 1.0,factor ja-skip @c448-4b else movaps 1.0 @c44d (+inf -> 1.0);
   * [chan+0x38] @c450; clamp2-floor comiss ja @c468 @c455 else xorps 0 ret @c45a-467;
   ceiling comiss xmm0(1.0),prod jbe ret @c468-6d else movaps. Finite return [0,1.0] incl.
   equal-range (0/0 -> 0.0). NaN gain_scale zeroed at b2e0 create clamp01 @b32d-344.
   SESSION95 CORRECTION: equal-range returns 0.0, NOT NaN (floor xorps overwrites factor NaN).
   [mgr+0xe4] (positional sounds master): ctor-untouched; game seed 1.0 @0x1405e7bd3,
   menu seed 1.0 @0x1405f5cc8; game case-28 raw @0x1407934ba; menu v16/v40 proven-0
   @0x14083db64/@0x14083e6ff; readers exactly 2 (bdd0 @be9a, c1b0 @c244).
   Snapshot filler: settings-sync fn 0x140869530 clamp01s all five (comiss @0x140869adf-b49,
   NaN->0) after 24ea40 [min,max] /100; settings path @0x14084e3f4 / restore @0x140850aa2
   trust fields (fix #26 = malformed-save only). Dll gain arm @0x18001375b: comiss jb err
   @0x180013762-65 (neg/NaN reject 0xa003), store @0x18001376b no ceiling; mixer [0,1] clamp
   @0x18002a459-494. bdd0 gain = c390 * +0xe4 * [[slot+0x10]] -> [slot+4] @bebc -> alSourcef @bed3.
   Do NOT claim: c390 returns NaN on equal-range; +0xe4 writer unknown; snapshot unclamped (shipped).
*/


/* ==== session552 (2026-12-10): poolC refill gate + loop byte ([chan+0x4c]) ====
   Gate @0x1401ab15f-188: idx=((base [chan+0x2c] + played [chan+0x38]) mod cap
   [chan+0x28]) div @ab16b; byte_len=[tile_arr+idx*0x18+0x10] @ab17c;
   remaining=(byte_len - BYTE_OFFSET r12d) unsigned @ab182;
   cmp remaining,0x1aeaa0(1764000); jae skip->fade @ab31d.
   1764000 B = 10.0s stereo16@44.1k (44100*4*10), 20s mono16, 66.7% of
   shipped 2646000B tile (refill 5s in, 10s ahead). PROCESSED arm @aafbd-c2
   jle->@ab15f (same gate). Refill tail: r8d=0x1aeaa0+(r12d-edx) mod2^32
   @ab192-95 (next-tile offset), cascade loop-back @ab30d-313 (jb->@ab192).
   Loop byte [chan+0x4c]: create store @ab761 from arg78; advance arms
   @ab137 (drain, inc+die@ab158 alive=0) / @ab1a6 (refill, jae bail);
   wrap arms div-mod. Provenance: 2895e0 [rsp+0x40]<-[rsp+0xf8] @28972a-32
   <- 289280 [rsp+0x20]: playlist0=0, playlists1-3=1 (inline @2893b1/@289476
   + shared @289555). Resume byte separate ([rsp+0x28], mood1=1 else 0).
   Fade order: refill @ab18e..313 BEFORE fade dispatch @ab31d (no fade gate).
   Do NOT claim: #236 gap (refuted by margin); uniform music loop; fade-gated refill.
*/

/* ==== session555 (2026-12-10): poolC fade dispatch + a9fd0 release closure ====
   Dispatch @0x1401ab31d: ecx=[chan+0x50]; 0->@ab44d fade-in, 1->@ab3e6 playing,
   2->@ab33a fade-out, >=3 -> @ab4b0 (no gain write, no stop; frozen no-op).
   xmm10=dt (movaps xmm3 @aa353), xmm8=0.0 (xorps @aa500), xmm9=1.0 ([0x140bb434c]
   @aa504, pefile 0x3f800000). IAT: ab37c/ab4a4=alSourcef, ab382/ab3aa/ab3c1=
   alGetError, ab3a4=alSourceStop, ab3bb=alSourcei(0x1009 BUFFER=0).
   State1 @ab3e6: byte[+0x54]==0 -> @ab4b0; else comiss [+0x40],0 jbe -> @ab407
   immediate-stop (Stop+BUFFER=0+slot=0+a9fd0, alive @ab447 AFTER release);
   else [+0x50]=2 @ab3fb + jmp @ab4b0 (transition frame: NO gain write).
   State0 @ab44d: byte[+0x54]!=0 -> [+0x50]=2 @ab453 + jmp @ab4b0 (same delay);
   else level+=dt/[+0x40] @ab460-6a; comiss level,1.0 jb @ab487 else level=1.0
   @ab475 + state=1 @ab47c (NaN level unordered -> jb NOT taken -> forced 1.0).
   State2 @ab33a: level-=dt/[+0x40] @ab34c; comiss 0,level jb keep @ab355 else
   level=0 @ab357 (NaN: CF=1 -> jb TAKEN -> NaN kept); gain write @ab37c;
   completion ucomiss level,0 jp @ab391 / jne @ab397 -> @ab4b0 (NaN: jp taken,
   zombie slot forever, #96 leg); exact 0.0 -> alive=0 @ab39d BEFORE Stop @ab3a4.
   Gain = [chan+0x44]*[chan+0x48]*[[slot+0x10]] -> [slot+4] + alSourcef (both arms).
   a9fd0 @0x1401a9fd0..aa067: [chan+0x18]=0 @a9ff2, dec [holder+8] @aa002,
   destroy 0x1408d4d90/0x1408d8e40 + free 0x58/0x10 on zero, [field]=0 @aa051.
   [chan+0x18] invariant: create assign @ab915, sole zero-store a9fd0 (also clears
   slot-active @ab3c7/@ab42d first) -> fade derefs @ab35f/@ab487 safe; #163 closed-negative.
   Create seeds (ab5e0): [+0x40]=dur xmm7 @ab738, [+0x48]=base xmm6 @ab752, state=1
   @ab658 default, dur>0 -> state0/level0 @ab99d/a6 (ebx=xor0 @ab952), dur<=0 -> state1/
   level1.0 @ab9ba/c7. 289280 head: [+0x40]=20.0 @2892be + byte[+0x54]=1 @2892cc.
   Fade dur consts (pefile): 30.0/5.0/10.0/15.0/0.0 arms in 289280.
   Do NOT claim: fade-out always terminates; transition-frame gain write; #163 live.
*/

/* ==== session557 (2026-12-10): aa310 voice/poolD section @aa71b..@aaf60 byte pin ====
   Loop head @aa71b: r14d=r13d=0, r12d=0x20 grow-floor, gate count [rsi+0x110]
   @aa724 je @aaf4c; xmm7=0.2f [0x140bb3ff0] @aa72d once.
   Dispatch per chan rax=[[[rsi+0x100]]]: [rax+0x30]==0 -> created-drain @aa92f;
   else [rax+0x28]==0 -> @aa9ba. Drain @aa780: alGetSourcei(0x1009) @aa7a5+flush;
   FRONT id via div [chan+0x20] @aa7e6 chain [[[cell]]]->[.] @aa7f5-f8;
   cmp r8d,front je @aa9ba @aa7fb (equality=empty); unqueue @aa811+flush;
   a9a10 @aa84e; cell free 8d9470 @aa896 + free(8) 95c65c @aa8a3; head cmovne
   @aa8be; count-- @aa8c4; zero->free arr 9b6ac0 @aa8d3; shrink-half 8e2260
   @aa8f6 (guards count<mod/2 && mod>0x20); loop-back ja @aa924. Created-drain
   @aa92f: ebx walk a9a10 @aa95b over ring0, destroy ring@+0x18 8d8d70 @aa9a0.
   Queue gate @aa9ba: (r14+4)<count jb @aaee7 else dispatch:
     [chan+0x30]==0 -> tail2 @aabc2; [chan+0x10]==0 -> next @aaf36;
     else tail1 @aa9f0: frog div [chan+0x8] @aaa0a, LOOPING=0 @aaa1f NO flush,
     Queue @aaa52+flush (untested), push 8d2320 @aaa80 + grow-floor 0x20 @aaa94-9b
     via 8e2260 @aaaa3, POSITION 3f(0x1004,cvtp[+0x38/+0x40/+0x48]) @aab13,
     MAX=[+0x50] @aab51 REF=*0.2 @aab6b ROLL=1.0 @aab82 (+flush ea), loop-back
     [chan+0x10]!=0 jne @aa9f0 @aabb3-b7. NO Play, NO RELATIVE.
   Tail2 grab @aabc2: sum wrapper[+0xc] over [chan+0x10] cells @aabe0-c03;
     sum<=0x1000 jbe @aaf36 @aac0e-15 (SAME sum/const as sort-skip @aa58f-9d).
     Scan A: first BYTE[slot+0x80]==0 @aac28-33 (poolD slot0 id @rsi+0x60,
     P float @rsi+0x58). Scan B: active slots, QWORD cmp [r15],rax @aac4f
     (wrapper-ptr vs slot-id qword [rdx] @aac4c -- effectively-never-match;
     steal = fallthrough xor ecx @aac5f slot0). Grab @aac61: rbx=ecx*5,
     r12=slot base; Stop @aac71+flush; 8ecde0(&holder,r15) @aac88;
     BYTE[+0x80]=1 @aac8d; sever [oldchan+0x30]=0 @aaca2-aa; 8eca40(&[+0x78],
     [rdi+r13*8]) @aacba; [chan+0x30]=r12 @aacc6. Then frog+LOOPING @aad08,
     Queue @aad39+flush, push 8d2320 @aad67 + grow @aad90, RELATIVE=0
     alSourcei(0x202) @aade2+flush, POSITION @aae39, MAX/REF/ROLL
     @aae77/91/ea8, Play @aaed9+flush, jmp @aaf39.
   Last-4 suppression @aaee7: frog; [chan+0x30] null -> @aaf39 plain;
     else Stop @aefc+flush + 8d8ad0(rcx=[rsi+0x58],rdx=slot) @aaf2f.
     r13d==0 on this leg (sort-exit; @aa9d0 reseed is fallthrough-only).
   Channel tail @aaf39: inc r14d, cmp [rsi+0x110], jb @aa740 (header reload).
   Census: 32 div sites (ring-index, count-gated heads) + 16 alGetError DISCARD
     flushes @aa7ab/a817/aaa58/aab19/aab57/aab71/aab88/aac77/aad3f/aade8/
     aae3f/aae7d/aae97/aaeae/aaedf/aaf02 -- inside fix #109's 126, no renumber.
   IAT: 97768 GetSourcei, 977b0 GetError, 977a8 Source3f, 977f8 Sourcef,
     97758 Play, 977c8 Stop, 97800 Sourcei, 97818 Queue, 977d8 Unqueue.
   Do NOT claim: tail1 plays/writes RELATIVE; grab predicate != sort predicate;
   scan-B match live; drain capped per frame.
*/

/* ---- session559 addendum (worker-D, 2026-12-10): voice producer whole-body ----
   aa200 creator (ret @aa309): [out]=0 @aa21a; alloc 0x70 @aa225;
   ring@+0x00 {arr,mod,count} @aa23a-241; ring@+0x18 @aa244/[+0x18,+0x20,+0x28];
   [+0x30]=0 slot; [+0x38/40/48]=0 pos; [+0x50]=0x41700000 qword @aa267
   (=15000.0f float + +0x54 0.0f -- tails MAX=[+0x50] REF=*0.2 seed baseline);
   [+0x58]=0, [+0x60]=0, byte[+0x64]=0, [+0x68]=0; holder 0x10 {chan,0} @aa280,
   eca40(out,holder) @aa296; hash insert pool+0x100: grow max(2*mod,0x20)
   e2260 @aa2bf, count++ @aa2cb, frog div @aa2d9 (grow-floored, #96 family),
   cell=[arr+idx*8]=0 @aa2e8 then eca40(cell,holder-or-0) @aa2f8. ZERO AL.
   ac6a0 wrapper (ret @ac799): ticket [mgr+0x580] claim @ac6de, ticket++
   @ac6f9, WAIT 95ec38 @ac717, RELEASE 95e8f4 @ac727 BEFORE aa200 @ac73b
   (rcx=mgr+0x420), tail advance serving++ @ac763 + SIG @ac76d; abort int3
   @ac7a9. census=2 (@85f159/@8601e0).
   aa090 upload (ret @aa173): null-chain gates @aa0b1-c3 (drop silent);
   8B cell @aa0c9 + ring@+0x00 push (grow @aa0fe, frog div @aa118 grow-floored);
   0x14 wrapper @aa122 (valid=0 @aa138) + holder d93b0 @aa142; fill a9890
   @aa156 (MONO16, size>>1). ZERO direct AL. census=1 @8600cb.
   aa070 (ret @aa08e, no .pdata row): byte[+0x64]=dl @aa080, float[+0x68]=xmm2
   @aa089, NO calls. census=1 @86014d.
   aa180 (ret @aa1a7, no .pdata row): pos qwords -> [+0x38/40/48] @aa190-a3,
   NO calls. census=1 @86011c.
   aa1b0 (ret @aa1f5): chain x3 to slot [+0x30]; [slot+4]=xmm1 @aa1d6 (written,
   never compared -- fix #93 gain-leg site); alSourcef(GAIN) @aa1e4 IAT
   0x140a977f8 + tail-jmp alGetError IAT 0x140a977b0 @aa1ee. census=1 @8600b6.
   Abs-ptr scans: 0 hits for all six (direct-call only). Do NOT claim:
   [chan+0x50] uninit at tails (seeded 15000.0); aa200/aa090 div mod==0 live
   (grow-floored); aa070/180 .pdata bounds (none). Fix #244. */


/* ---- session561 addendum (worker-D, 2026-12-10): emitter distance helpers ----
   55ca60 (ret @0x14055d247, .pdata ..0x14055d248): spread xmm2->xmm10 @cac4,
   pos rdx->r13, holder rcx->r14; 8x floorf 0x1409d9728 @cb55-cc0c with
   *500/500 (mulsd-divsd [0x140bb48f8]=500 f64) round-trip + grid consts
   0.002 [bb4290] / 0.5 [bb4580]; grid gate cells in [-256,256) (+/-128000)
   @cc47-78 + [r14+0x90]!=0 test @cc37; query 0x1408e2570 @ccf7
   (rcx=[r14+0x88], [rsp+0x30]=0x100) 2x2 cells @cc90-cd1c; hit walk @cd31:
   count gate je phase2 @cd29, box [cell+0xd8..0xe8] comisd @cd7e-cdb2,
   0x140557cb0 @cdd4 max-keep @cdd9; phase2 ringC {[r13+0xf8] arr,+0x100 mod,
   +0x104 base,+0x108 count} @cdf3: 4-unroll @ce50 (div esi @ce55/cef9/cf9c/d040,
   byte+0x88 gate, range2=(byte/255[bb4c74]*spread)^2, comisd jbe skip, divsd,
   sqrt/sqrtsd+9db318, 1.0[bb4640]-sqrt maxkeep) + tail @d11d (div r14d @d121).
   ZERO IAT/lock. Callers: @9194 (559170 spread16 [bb4b30]), @b1c2 (55a880
   spread100 [bb4c18]), @7650ee (owner 7632d0 spread60 [bb4be8]). abs=0.
   55f980 (ret @fe26, .pdata ..fe27): radius xmm3 saved [rax+0x20]; out rdx->r13;
   same grid (8x floorf) box +/-radius; query @fbde; walk @fc30: div r14d @fc55,
   box @fc69, inner div [rcx+0x8] @fd1c, min-keep @fd53-58, early-exit xmm4=[rbp+0x80]^2
   @fd5b; miss bl=0 @fd89 (stale xmm0 store @fda8 harmless, caller tests al @b3ab
   first); hit sqrt @fd98/9db3e4 @fda1, bl=1 @fda6, store [r13]=sqrt @fda8.
   RADIUS: xmm3=50.0 [0x140bb4bc8] @0x14055b389 caller-side; [rsp+0x20]=5.0
   [bb4960] miss-threshold ([rbp+0x78]^2 @fc18); [rsp+0x28]=5.0 early-exit floor
   ([rbp+0x80]^2 @fc29). Caller falloff (x-5)/45 @b3bb-bf ([bb4bb8]=45).
   ZERO IAT/lock. Caller census=1 @b3a0. abs=0.
   55f330 (ret @f443; .pdata 0x14055f330..0x14055f3a8 FRAGMENT head): ring
   {[+0xe0] arr,[+0xe8] mod,[+0xec] base,[+0xf0] count}; divs @f36a/f3c8/f3f7
   count-gated; pass1 erase +0x48==0 @f37b via 8ba040 @f38a; pass2 O(N^2) dedup
   {[+0x50] dword,[+0x54] dword} @f401-0a erase @f411. Reaches: direct @b149
   (55a880) + tail-jmp @f324 owner 0x14055f120 (..f329). ZERO IAT/lock. abs=0.
   559170 (ret @919d, .pdata ..919e): 24B pos copy [rdx]->stack @9174-8e,
   spread xmm2=16.0 [0x140bb4b30] @9181, call 55ca60 @9194. direct=0 jmp=0;
   abs-ptr=1 @0x140b05478 FALSE inside anim-string table (neighbours ASCII).
   Owner UNRESOLVED (computed dispatch) -- do NOT name, do NOT call dead.
   557cb0 (sole caller 55ca60 @cdd4): head dumped to cap only, tail unpinned.
   Fix #245. */

/* session564: 557cb0 whole-body byte-pin (closes session561 head-cap/tail-unpinned todo; extends fix #245).
   0x140557cb0..0x1405581a9 (.pdata), 350 insns, ret @0x1405581a8, int3 @0x1405581a9.
   Cell layout (rcx->rbx): +0x00 posf32* r13 (x at +0/+4/+8 stride 16 via slot*16),
   +0x08 modA r12d, +0x0c baseB r15d, +0x18 byte* r9, +0x38 idx* r10/rbp (dword array),
   +0x40 modC ebp/esi, +0x44 baseIdx edi/ebx, +0x48 count r14d, +0xb8/+0xc0/+0xc8 origin f64.
   Args: rcx=cell, rdx=pos f64[3] (relpos vs origin -> xmm9/xmm10/xmm11 f32), xmm2=spread -> xmm8.
   Head: xmm6=best=0, xmm7=1.0 f64 [0x140bb4640], xmm12=255.0f [0x140bb4c74], count=[cell+0x48].
   Unrolled >=4: esi=(count-4)/4+1 @d6d-70, covered [rsp+0xd0]=4*esi; 4 entries/head @d90,
   back-edge @805a jne 0x140557d90. Per entry: idx=(base+k) mod modC (div ebp @d95/e46/ef6/fa7),
   r8=[idxTable+2*idx] @daa, slot=(r8+baseB) mod modA (div r12d @db2/e63/f13/fc4),
   byte=[bytePtr+r8*2] (@db5) -- NO byte==0 gate (byte 0 -> range2 0 -> comiss skip);
   dist2 vs [r13+slot*16+{0,4,8}]; range2=(byte/255*spread)^2 (divss xmm12 x4 @def/ea0/f50/001);
   comiss range2>xmm2dist2 @dfd jbe skip; divss dist2/range2 x4 @e02/eb3/f63/014 (range2>0 by gate);
   sqrtss x4 @e11/ec2/f72/023, 9db3e4 fallback x4 @e1a/ecb/f7b/02c on ucomiss ja (reload r9/r10 @e1f-23);
   (1-xmm7sqrt) cvt + max-keep xmm6 @e39-3e.
   Post-unrolled: ecx=covered @060, cmp ecx,count @067 jb 0x140558094 (tail) else jmp ret-best @06c.
   Count<4: test count @074 je zero-ret @168 (xorps xmm0), else reload r9/r15d/r12d/r13 @07d-8c,
   [rsp+0xd8]=r9, ecx=0 fallthrough to tail @094.
   Tail <4/leftover @094-157: esi=[rbx+0x40], rbp=[rbx+0x38], ebx=[rbx+0x44]+ecx, r14d-=ecx (edi),
   1 entry/iter loop head @0a6, back-edge @15d jne 0x1405580a6; div esi @0aa, div r12d @0c8,
   byte via r9 (reload [rsp+0xd8] after 9db3e4 @135), divss @105/@118, sqrtss @127, 9db3e4 @130, max-keep @14f-54.
   Census: int div x10, divss x10, sqrtss x5, 9db3e4 x5, comiss x10, ucomiss x5, divsd/sqrtsd/comisd 0,
   lock/cmpxchg/xadd 0, ZERO OpenAL/IAT. Sole caller 55ca60 @cdd4 (rcx=cell [rdi+r8*8], rdx=&[rbp-0x70],
   xmm2=xmm10 spread), max-keep @cdd9. Abs-ptr LE64=0. Next fn @0x1405581b0 (push rbp...). */

/* session566-568: c_tree_manager (holder class for 55ca60/55f980/55f330/557cb0; closes session561
   "559170 owner unresolved" + "55f120 holder identity" todos; extends fixes #245/#246, new #247 doc).
   Vtable 0x140b05478 (1 slot) sits between clothing-catalog strings in .rdata BY LAYOUT LUCK:
   [vt-8]=COL 0x140bf5b10 (sig=1, tdRVA 0xccd418 -> TD 0x140ccd418 '.?AUc_tree_manager@@',
   pcdRVA 0xbda410) -- pefile-verified session567. slot0 = 0x140559170 (gain wrapper, spread 16.0).
   slot1+ qwords are string bytes, NOT code -- the vtable genuinely has ONE slot; do NOT read
   further slots. Ctor 0x1405589b0 (.pdata ..8e85, ret @8e84) census=2: game embed this+0xbaca0
   @0x1405e71de-e5 (owner 5e6940), menu embed this+0xb9f40 @0x140899626-2d (owner 899440).
   Dtor 0x140558e90 (.pdata ..9162, ret @9161) census=6 (2 direct + 4 thunk jmps >0xa3xxxx/0xa8xxxx).
   Holder layout (this-relative, from ctor zero-stores + 55ca60/55f980/55f120/558e90 reads):
   +0x00 vptr 0x140b05478; +0x10/+0x18/+0x20/+0x28 qwords zeroed; +0x30 sub-obj (17b550 @8a5a,
   lock-like); +0x48 vec zero; +0x58 qword=0 then dword0 @8e1f; +0x5c=1.0f @8e23; +0x60 q=0;
   +0x64=1.0f @8e2b; +0x68 dword=0x3f800000 (1.0f) @8a84 (ctor head);
   +0x70/+0x78/+0x80 qwords zero; +0x88 QUERY RING header zeroed (dword+2 movups @8aa9-b4; read by
   55ca60 @ccf7 via 8e2570 rcx=[holder+0x88]); +0xb0 cell-ring arr / +0xb8 mod / +0xbc base /
   +0xc0 count (558e90 walk @8ec5-ff); +0xc8 accessor base (559330 returns this+0xc8);
   +0xe0 ring arr / +0xe8 mod / +0xec base / +0xf0 count (55f330+55f120); +0xf8 ringC arr /
   +0x100 mod / +0x104 base / +0x108 count, entries stride 0xc8, cell sub-obj at entry+0x90
   (55ca60 phase2 + 558e90 @8f4a). Cell layout: +0x00 posf32* / +0x08 modA / +0x0c baseB /
   +0x10 cmp-dword / +0x18 byte* (refcount pairs) / +0x38 idx* / +0x40 modC / +0x44 baseIdx /
   +0x48 count / +0xb8..0xc8 origin f64 / +0x118 byte flag / +0x138 byte flag (55f120).
   559170 slot0 dispatch: census direct=0, NO call [rax] in 899440/5e6940/55a880 bodies
   (session567 section C: only IAT alSource* calls in 55a880) -- reachability OPEN (computed
   base or truly uncalled; do NOT claim either). 55f120 (154 insns) sole caller 55a880 @ae2d
   gated by BYTE [0x140cef64f]==0. 559330 census=3 (game @741f5e result unused, menu @5f6701,
   @862a70). Fix #247. */

/* session570-571: spatial-hash query+insert 0x1408e2570 (the 55ca60/55f980 phase-1 search helper;
   .pdata 0x1408e2570..0x1408e25a7 is a 0x37 FRAGMENT -- real body runs to ret @0x1408e276b,
   fragmented rows continue to 0x1408e276c; do NOT cite .pdata size).
   Args (Win64): rcx=hash table (r11; [rcx+0x88] = holder query ring in 55ca60/55f980, header
   {arr+0x00,mod+0x08,base+0x0c,count+0x10} zeroed by ctor 5589b0), rdx=out ring ptr (r15;
   SAME header shape, caller stack), r8=&cellkey pair {lo,hi} dwords, r9=&keypair {lo,hi},
   stack20=out elem ptr, stack28=&keys pair, stack30=cellsize dword (0x100 in all 10 external
   callers sampled; 1 takes the insert-only arm; 0x80 @6a2799 -- NEVER literal 1 externally).
   Entry: rax=[rsp+0xc0] (arg5 slot area post-sub: frame push r15 + sub 0x90), r10=[rax],
   saved [rsp+0x50]; null -> je 0x1408e2762 ret @276b (no stores). Bounds: [r13]=[rsp+0xc8]
   lo-key vs [r9] jl->ret @25b8; [r13+4] vs [r9+4] jl->ret @25c5; ebp=[rsp+0xd0] cellsize
   added: [r13]+ebp vs [r8] jge->ret @25de-e3; [rdx]+ebp vs [r8+4] jge->ret @25e9-f0.
   cellsize==1 arm @2603: ecx=[r15+0x10] count, r8d=[r15+0x8] mod, rbx=[r10] elem; if
   count==mod: edx=max(2*mod,0x20) @2613-21 -> call 0x1408e2260 @2624 (ring grow); reload
   count/mod; eax=[r15+0xc] base; count++; [r15+0x10]=count; idx=(base-1+count) div r8d
   @2641 (the ONLY div in body; grow-floored: post-grow mod>=0x20; pre-grow count==mod with
   mod==0 impossible since count==0==mod grows first -- mod==0 unreachable on this arm);
   [arr+idx*8]=elem @2647; jmp epilogue @274d (restore r12/rdi/rsi/rbx/rbp/r13/r14/r15).
   cellsize!=1 arm @2650: 2x2 recursion -- eax=ebp/2 (signed sar after cdq/sub @2658-67),
   esi=row counter [rsp+0xc0] init 0, loop @2690: r14d=eax>>1 (rowhalf), edi=col counter,
   ebx=0; inner @26b0 x2 (r12d=2 countdown @270d): ecx=[r13]+r14d, eax=(ebx>>1)+[r13+4],
   keys[0]=ecx [rsp+0x48], keys[1]=eax [rsp+0x4c]; rcx=[r10+edi*8] elem (r10 restored
   [rsp+0x50] @26f9 per iter), stack20=elem, stack28=&keys, stack30=edx=cellsize/2;
   rdx=r15 UNCHANGED, rcx=r11 hash UNCHANGED, r8=&keys, r9=&savedkeys -- self-call @26ea;
   ebx+=ebp, edi+=2, r12--; outer: esi++, eax+=ebp [rsp+0x40], cmp esi,2 jb @2690.
   => out ring r15 is passed by pointer to all 4 subcells; inserts ACCUMULATE (count/mod/
   base in r15 header updated per insert @2639/2647). Callers zero-seed the out ring ONCE
   before their 2x2 loop and never re-zero inside (55ca60 @cc1d/26/2f; 55f980 @fb1a/23/2c
   qword zeros) -- verified raw session570. Body has no miss/overwrite branch: [stack20]
   elem read via [rax] is unconditional once bounds pass; only the null-rax entry gates.
   Sibling 0x1408e2770 (ret @27a1/@282e/@283a, 3 rets) + 0x1408e2840 allocator shape
   (alloc 0x95ca68, [rax]=r15, [rbx]=rax, inc [rbp]) NOT dumped -- do not merge.
   Census: 8e2570 direct call/jmp = 11 (8 in 55xxxx emitter zone + @6a2799 + @8b9865 +
   self @26ea owner-fragment 8e2650), abs LE64 = 0. ZERO OpenAL/IAT/lock in body
   (calls: 8e2260 x1 @2624, self x1 @26ea; IAT refs 0; rip-consts 0). Fix #248/#91/#96. */

/* D session573-574: tile-grid quadtree siblings 0x1408e2770 / 0x1408e2840 / 0x1408e2950
   (+ 0x1408e2a70 ring-clear-68 and 0x1408e2b10 slot-ptr-array-clear pinned incidentally).
   Same node family as 0x1408e2570 (session570-572) but DIFFERENT tree: node = 4 child
   pointers {+0x00,+0x08,+0x10,+0x18} (0x20 B), leaf payload stored directly.
   8e2770 lookup: args rcx=table(rbp) rdx=cell_pair(r15) r8=&node_slot(r14=[r8]) r9=&key_pair
   stack20(dword @[rsp+0x70] post-sub 0x30)=cellsize. NULL node -> ret 0 @282f.
   cellsize==1: ret [r14] payload @2795. else half=cellsize/2 (signed cdq/sub/sar @27a8-b5);
   child_off = ([cell+4] >= key[1]+half ? 0x10 : 0) | ([cell] >= key[0]+half ? 0x8 : 0)
   via cmovge @27dd-ec (ecx/r8d seeds 0); rax=[r14+off]; r8=&slot (rax+r8d @27f0-f7);
   clamped keypair [rsp+0x60]=cmovl(r10d,r11d) [rsp+0x64]=cmovl(ebx,edi) @27fa-280d;
   stack20=half @27cd; self-call @2811. 42 callers, cellsize 0x100 x4 / 0x80 x37.
   8e2840 insert: args rcx=table(rbp) rdx=payload(r15) r8=cell_pair(r12) r9=&node_slot(rbx)
   stack20=&key_pair stack28(dword @[rsp+0x88] post frame)=cellsize. ==1: alloc 8B
   0x14095ca68 @2879, [rax]=payload, [rbx]=rax, inc [rbp] @2889. !=1: node=[r9]; if null
   alloc 0x20 zeroed @289d-28b1 [rbx]=node; half signed @28b9-bc; off cmovge 0x8/0x10 vs
   [r12]/[r12+4] @28e0-f1; clamped keys [rsp+0x30/34]; [rsp+0x28]=half; [rsp+0x20]=&keys;
   self-call @292c. 19 callers, cellsize 0x100 x1 (@55ba66) / 0x80 rest ([rsp+0x28] literal).
   8e2950 teardown: rcx=table(r15) rdx=&slot_array(rsi) r8d=span(r14d); ebp=4 @296f;
   span>2 recurse (r8d>>1 UNSIGNED shr @2995 -- differs from signed halvings above);
   span<=2 payload rbx=[rdi]: free fields +0x68/+0x38/+0x20 (0x1409b6ac0) gated by
   counts +0x70/+0x40/+0x28 @29ba-2a11, zero +0x74/+0x44/+0x2c, call 0x1408b9170([rbx+0x50])
   @29d9, free [rbx] @2a15, sized-free payload 0x88 @2a26, sized-free node 0x20 @2a33.
   8e2a70 ring-clear-68: rcx=ring; loop count over [rbx+0x10] elems: div [rbx+0x8] @2a97
   (count-gated: loop entered only if count>0 via cmp @2a8b jbe; mod==count==0 shape
   unreachable -- count>0 implies mod>=1 in grow-floored rings; still listed in #96 family
   as count-gated, no new number), sized-free elem 0x68 0x14095c65c @2aa8; then free arr
   0x1409b6ac0 if mod!=0 @2ab4-b9 x2 (double-free-shaped second check @2acb re-reads [rbx+8]
   AFTER first free zeroed it -- benign, guarded); zero header. TWO rets @2af2/@2b06.
   8e2b10 slot-array-clear: loop count, div [rbx+0x8] @2b37 (count-gated same shape),
   elem rdi=[arr+idx*8]; free [rdi+0x40] via 0x1409b6ac0 @2b54 + zero pair +0x48; sized-free
   elem 0xb0 @2b5d-65; free arr if mod!=0 @2b71-82, recheck @2b89-9e benign. Elem size 0xb0.
   All five: ZERO OpenAL/IAT/lock. Session573-574_out.txt. */


/* session576-578: 55a880 decay-dispatch gate arm @ae34+ CLOSED (the !=0 twin of 55f120; fix #250).
   Gate (55a880 @0x14055ae14-61): if [holder+0x110]!=0 skip to @ae66 (counter %30 @ae66-7d).
   Else: cmp BYTE [0x140cef64f],0 @ae24 -- ==0: rdx=[rbp+0x60](caller arg3), rcx=holder,
   call 0x14055f120 @ae2d (decay-only, tail-jmp 55f330 @f324); !=0: stack {[rsp+0x20]=[rbp+0x78],
   [rsp+0x28]=[rbp+0x80], [rsp+0x30]=[rbp+0x88], [rsp+0x38]=r15=env-arg9} @ae34-55, r9=[rbp+0x70],
   r8=r13, rcx=holder(rbx), rdx=[rbp+0x60], call 0x14055e830 @ae61. Both arms converge @ae66.
   55a880 frame (entry rsp=rax; rbp=[rax-0x48] @a89b): [rbp+0x60]=arg3(r8), +0x68=arg4(r9),
   +0x70=caller stack20, +0x78=stack28, +0x80=stack30, +0x88=stack38, +0x90=stack40(env).
   r13 at @ae5e: r9 @a8d3 -> vt 0x140b83b98 @a90d (ringA) -> [rbp+0x68] @aaa1 -> [rbp+0x60] @ad85
   (only if ringD count>0 loop entered) -> [rbp+0x68] @add8 (if drained). So r8 = arg4 on the
   empty-ringD AND drained paths, arg3 only mid-ringD (gate is AFTER the drain -- arg4 in practice).
   byte[holder+0x128]=(cef64f==0) @a8dc-e6 rewritten EVERY call; readers: 55e830 @eb6e,
   0x14055c0c0 @c109, 0x14055d250 @d634 (all suppress the 55e770 submit when !=0).
   55e830 (0x14055e830..ret @f11c, .pdata ..f11d; sole caller @ae61, abs=0): same rbp-frame
   prologue family (mov [rax+..] saves, lea rbp,[rsp-0x48] @e84b, sub 0x148): rbp=entry-0x88.
   Arg slots: [rbp+0x98]=arg2->55f450 rdx @ed14 + r15 @edbf (NOT 2bdfd0-context: 2bdfd0 rcx=r12=
   arg5 [rbp+0xb8] @e960/b0/14/72/ebd0); [rbp+0xa0]=arg3 (/55&c440 rax @eb5d); [rbp+0xa8]=arg4
   (55dde0 stack28 @eb4e->@eb58, 55f450 r8 @ed0d/efcb); [rbp+0xb0]=arg5-subring ptr (tail phase
   @f023: {arr+0x8,mod+0x10,base+0x14,count+0x18}, [rax+0x40]/[rax+0x50] pos, float>0.8 [bb4250]
   + rand%50 -> 55f450; rdi=[rbp+0xa8] @f03c forwarded as r8); [rbp+0xb8]=arg6->r12;
   [rbp+0xc0]=55a880 [rbp+0x70] (2c3d40 rcx @e8e9/eeef -- layer-pos query ctx, NOT env);
   [rbp+0xc8]=55a880 arg8 (55dde0 stack30 @eb32->@eb46). NOTE xmm7=0.0 ALWAYS (xorps @e874,
   sole other write = epilogue restore @f0f4): phase-B mulsd xmm7 @ee28/49/6f/81/9f contribute
   NOTHING (dead multiply-by-zero terms -- compiler kept them because xmm7 is a saved reg
   zeroed for the phase-A [rsp+0x50] writes @e963/b9/1c/7a); phase-A extent
   (4x 2bdfd0 corners @e978/e9ce/ea2c/ea8a vs [cell+0xe0]+2.0 [bb46a0]) is the LIVE comparison
   (max-keep xmm6 @e9db/ea39/ea97 -> seta byte[rbp+0x90] @eab6). Bytes: per-subentry
   [cell+0x18]+2*idx walk identical to 55f120 (saturation 0xff -> flag|1 + [cell+0x118]=1 +
   [cell+0x138]=1 + 55bc20(edx=3) @eca1; rand%25 @ecd8/e8a2 -> 55f450 spawn @ed56 else
   55c440 @ed8c sole-caller kill); ringB phase has NO 55f330 tail-jmp (55f330 only via
   55f120 @f324 + 55a880 @b149). 55e770 (ret @e821; callers @adc9/@c125/@d64f/@eb91): cef64f
   entry gate @e77a (no-op if 0), ring @arg2+0x1c0 walk, byte[entry+0xa0]==0 ->
   0x14022e170 @e7fb (0x28 wire-0x3f net obj, ZERO OpenAL -- charge to net lane, E s80).
   55e830 callees all ZERO OpenAL/IAT/lock by census (2c3d40 env-sample B-owned; 2bdfd0
   matrix sampler B-owned; rand 9b379c; 55dde0/55bc20/55c440/55c4f0/55bce0/55f450 55xxxx
   zone spawn/kill helpers -- bodies NOT dumped, do not claim semantics beyond call sites).
   Divs 55e830 x6 + 55e770 x1: all count-gated/grow-floored family (loops entered on count>0
   or count==mod-gated) -- NO new #96 numbers. Fix #250. Files: session576_out.txt,
   session577_out.txt. */


/* session579-580: 55xxxx spawn/kill/notify callees of 55e830 CLOSED (fix #251).
   55f450 (0x14055f450..0x14055f979, ret @f978; callers @ed56/@efec/@f0d5 all in 55e830):
   emitter pos = [rcx+0x70/78/80]*5.0 [bb4740] + [stack20 pos]; box +-10.0 [bb47b0];
   8x floorf 9d9728 + 2x2 8e2570 grid gate [-256,256) (+-128000); leg1 hit->55c150,
   leg2 miss->55c2c0. Returns al (0 = failed latch in 55e830, 1 = spawned).
   55c150 (0x14055c150..c2bf): if [cell+0x48]==0 push cell->[holder+0xe0 ring]
   (grow 8e2260 @c1a3, div @c1bd); byte=arg5; push slot {idx,qword 0} into
   [cell+0x38 ring] (grow 8e14a0 @c1ea, div @c204); alloc 0x18 particle pt
   (vt b534d0->b5fcd8) + holder 0x10 -> 8e6c70(&slot+8); [slot_qword]+0x10 =
   [rsp+0x88]+0x11c0 UNGUARDED @c28b (null-safe only because 8e6c70 just stored it);
   then 55bc20(edx=1) @c2a7. 55c2c0 (0x14055c2c0..c431): ringC idx-search,
   byte[entry+0x88]=arg3, same 0x18+0x10 alloc -> 8e6c70(&entry+0x90),
   [entry_qword]+0x10 = [rsp+0x70]+0x11c0 UNGUARDED @c401, 55bce0(edx=1) @c413.
   55dde0 (0x14055dde0..e761): SPAWN builder. Guards !cell/idx-bounds/flagbit1.
   orient row = 0x140cefbd0[(idx&7)*0x40] (RUNTIME .data table -- never cite as consts).
   ringC cap 0x32 evict: head [entry+0x98] -> 1a5d10 @e005 + swap-remove 0xc8 row.
   push slot init (+8/+30/+58/+80 = 1.0d, +88=word, +0=type, +4=point-field),
   memcpy 0x80, scale by [+4]. If byte+88: particle pair alloc, 8e6c70, GUARDED
   [[slot]]+0x10 store. Voice: close old ([cell+0x28] idx -> 1a5710 @e392 + null;
   [cell+0x38] erase 8ba520 @e3e5), flag|=2 + [118/138]=1, pos3 tail @e426-e4b8,
   1a5b10 spawn (alloc 0x1c8 scene obj vt b71698) -> [slot+0x98], 1a6b20 attach
   (0x90 phys obj), 19ba40 add (0x80 scene obj + force [160]+0x10), phys setters
   1a73e0(dirty-checked)/1a76a0/1a7600 (all alloc 0x10/0x18 ev + ring push @rcx+0x30),
   jitter pitch, vol mute-gate @e663, play 28b2e0 @e6cd, guarded holder install
   8ec420 @e6e6 (no free), [holder+0x50]=[playret+8] @e6ef, local free @e6fa.
   ZERO al*/alc* in 55dde0 body -- audio cost is downstream in 28b2e0->ac120 path.
   55bc20 (head bc20..bc40 + body bc40..bcd1 + tail bcd1..bcdb): cef64f gate @bc2a;
   ring @stack20+0x1c0 walk, byte[a0]==0 -> 22e170 (0x28 wire 0x3f) @bcb4.
   Census: bf6b(frag,edx=2), c2a7(55c150,1), c4d6(55c45e,2), eca1(55e830,3),
   f26f(55f120,2), 913a1(mega,2). 55bce0 (0x14055bce0..be3c): cef64f gate @bd03
   (in-body only); alloc 0x20 NEW wire vt aedc60 update_tree_dynamic @bd92, push
   into [[entry+0x108]+0x18 ring]. Census: c413(55c2c0,1), c56c(55c4f0,2),
   c9d2(55c590,2/3), ef81(55e830,3).
   55c440 full 0x14055c440..c4f0 (frag c45e..c4e5 is continuation): idx-bounds ret,
   byte=0, optional 8ba520 erase (idx==-1 search vs explicit), then 55bc20(edx=2).
   Census=1 (@ed8c). 55c4f0 full 0x14055c4f0..c586 (frag c518..c57b continuation):
   count==0 ret, idx-search stride 0xc8 cmp [entry+0]==id, byte+88=0, 55bce0(edx=2).
   Census=2 (@eee5, @913fb mega). Divs total this session: f450 x3 + dde0 x9 +
   bc20 x1 + bce0 x3 + c440 x1 + c4f0 x1 = 18, ALL count-gated/grow-floored
   family (no new #96 number). Allocator 95ca68 = operator new (never-null:
   retry loop 9b6ab8/9b932c, int3 on failure @ca98/ca9d -- null-write hazard
   in 55c150/55c2c0 is UNREACHABLE via OOM). Holder assign 8e6c70: dec/insert
   with null-insert accepted (slot=0 left if holder null -- callers always pass
   fresh alloc, so holder chain non-null on the unguarded stores).
   55c590 (0x14055c590..ca57, callers 5ebd20 x2 only): sibling query (8x floorf +
   2x2 8e2570) + per-hit 557930 + ringC-vs-point match loop (byte+38 gate,
   dist2<16.0 [bb4b30] @c95f, byte0x88 decay-sub 0x19 -> 55bce0 edx=2/3 @c9d2).
   bce0 cef64f gate makes 55c590's online call a no-op offline. Fix #251.
   Files: session579_out.txt, session580_out.txt. */

/* session582: 557930 per-hit helper CLOSED (fix #252).
   557930 (0x140557930..7ca2, .pdata frags ..795c/..7c97/..7ca2, ret @ca1):
   MUTATING sibling of 557cb0. Args rcx=hitcell(r14), rdx=queryring(r8),
   r8=ctx(rdi). No spread/float arg: xmm9=16.0f [bb4b30] @7986 radius^2.
   Outer: query-ring [rdx] count [rdx+0x10] (div [rdx+0x8] @799b) ->
   hitcell r12=[rdx+0x0]; [r12+0x10]==0 skip. Inner: hitcell points
   stride 0x40, byte[pt+0x38]!=0 skip @79c8, relpos -= [r14+0xb8/c0/c8].
   Innermost: cell ring [r14+0x38] count [r14+0x48], div [r14+0x40] @7a2b
   + div [r14+0x8] @7a48, dist2<16.0 @7a77 -> mark byte[pt+0x38]=1 @7a98.
   Decay: idx via div @7aa5, byte=[r14+0x18][slot*2]: >0x19 sub 0x19 @7ac5;
   <=0x19 zero @7b62. Submit ONLY if [0x140cef64f]!=0: ctx-ring @rdi+0x1c0
   walk (div [rdi+0x1c8] @7af3/7b84) byte[a0]==0 -> 22e170 edx=3 (>0x19) /
   edx=2 (<=0x19) @7b52/7be3 (0x28 wire-0x3f, SAME as 55bc20 -- never 55bce0).
   Tail: byte now 0 -> 8ba520(&[r14+0x38],ebp) @7c14 erase, ebp NOT inc'd
   (loop re-tests @7c1d; ring-invariant shape, not claimed as bug).
   Divs x11 (@799b/79bf/7a2b/7a48/7a8b/7aa5/7af3/7b16/7b84/7ba7/7bf4) all
   count-gated/grow-floored -- NO new #96. ZERO OpenAL/IAT/lock.
   Caller: 55c590 @c84a ONLY (rcx=hit, rdx=r12 query, r8=r15 ctx; box comisd
   x6 gate @7ed-83e precedes). OFFLINE (cef64f==0): decay+erase STILL run
   (correction to any 557930-no-op reading; the session580 finding-6
   offline sentence covers only 55c590->55bce0). #91 key must include
   byte-mark + decay bytes + cef64f. Never
   File: session582_out.txt. */


/* session583: 289280 caller-rate pin CLOSED (fix #253).
   289280 (0x140289280..58f, ret @58e, next fn 289590): census=2 direct
   (@84ce64 in 84cc80, @83f19d in menu v40 83e420; abs=0). Counters:
   [mgr+0x5c]++ iff [mgr+0x4c]==5 else [mgr+0x60]++ @9286-97 (per CALL).
   Short gates: [5c] vs [0]*0x78/0x12c/0x258 @9381/391/4ba (120/300/600
   ticks). Long timers: [84]++ only on the mood-3/4 fallthroughs
   @93be/483, reset at hardcoded 0x8ca0=36000 @93cc / 0x11940=72000
   @9491 (== 600/1200 x [0]=60, NOT computed from [0]). [0]=0x3c stored
   once in init 289090 @90a6 (global 140d066c0); no other writer found
   in init window (dword+well beyond not censused -- treat as fixed 60
   until a writer is proven). Caller rates: worker 8496c0 spin to 16ms
   (174e40 cmp 0x10 @97a8) + dispatch 84d380 gate ([350]/[331] @d475-85)
   -> 84cc80; menu v40 via 8e08d0 tick accumulator +0x10 @a74/9a54.
   Both 16ms-quantized => 60Hz assumption holds statically; dynamic
   frame-hitch/menu-poll-stall is the only remaining desync. Fixes
   #13/#52: convert to QPC deltas only if dynamic measurement shows
   >1-frame stalls in menu; do NOT scale hardcoded 36000/72000 by [0]
   without also scaling the gate immediates. File: session583_out.txt. */

/* session584: emitter offline dispatchers + gather walkers (2026-12-10). */
struct audio_emitter_holder_spawn_gate { /* holder rcx/rsi/rbx in 55c0c0/55d250 */
    /* +0x88 quadtree root (0x14055d499), +0x90 subring {arr+0x90,mod+0x98..} @d3ec (test je @d3f6) */
    /* +0xf8 ringC {arr+0xf8,mod+0x100,base+0x104,count+0x108} phase2 @d712-734 */
    /* +0x114 dword spawn counter (inc @55c12a/@d654, read @d606 as 55dde0 r9d) */
    /* +0x128 BYTE gate: 0 => 55e770 net-submit after spawn (@55c109/@d634 cmp jne skip); writer 55a880 @a8dc (cef64f==0) */
};
struct quadtree_gather_node { /* nodes walked by 8e2bc0/8e2ca0, owner-lane types */
    /* +0x00..0x0c float AABB {minX,minY,maxX,maxY} tested @8e2cb4-d11 (contains/overlap) */
    /* +0x18 four child ptrs stride 8 (recurse @8e2bf0/@8e2d50); +0x38 leaf ring {arr+0x38,mod+0x40,base+0x44,count+0x48} */
};

/* session585: shipped tile data_size exactness + closed Lua/OpenAL surfaces (fix #255).
   Tile entry (stride 0x18, vec at chan+0x20 in 1ab5e0):
     +0x00 file_name mm_string buffer ptr (attr file_name @b5dbd8 -> 190a90)
     +0x10 data_size dword PCM bytes (attr data_size @b52988 -> 8f36c0, default 0)
   Shipped: main 11x2646000+188996; mood_* 12x2646000+2116800 ea; space 9x2880000+576000.
   All 61 == ffprobe duration*rate*ch*2 (2ch; 44100 main/mood, 48000 space).
   Lua audio surface: server.setAudioMood ONLY (reg block 59da4b->5a6790).
   OpenAL surface: 32 imports / 167 dll exports; other 135 unreachable
   (no proc-address name strings in exe; alListenerf = alListenerfv substring). */
struct audio_tile_entry_18 { /* 9596f0 push @959814, stride 0x18 */
    /* +0x00 file_name (mm_string buf ptr), +0x10 data_size PCM bytes */
};

/* session587: profiler/timing ring cluster 0x1401ac7e0..0x1401ace40 -- NOT audio.
   Lives beside audio_device_mgr (1abbd0/ac120) but serves frame-timing spans:
   owner+0x1a0 ring {+0x00 arr(0x98 entries),+0x08 modulo,+0x0c base,+0x78 ptr-ring,
   +0xf8 count}; entry {+0x00 name mm_string,+0x08 len,+0x90 time-count, times@+0x18};
   child table at owner+0x18 {outer stride 0x58 {+0x10 name,+0x18 len,+0x30.. inner
   stride 0x40 {+0x30 name,+0x38 len/tag}} behind plain mutex owner+0x28.
   Fns: 1ac7e0 init-entries, 1ac8c0 set-name, 1ac940 push-ts, 1ac9b0 stamp-pop,
   aca10 pop-under-lock (named s274), acaa0 set-name+Idle, acbd0 set-name,
   ace40 finish-entry. ZERO OpenAL/IAT in all 7 new bodies (session587_out.txt). */
struct audio_profiler_timing_ring_owner { /* rcx in 1ac7e0/8c0/940/9b0 (=holder+0x1a0 at call sites) */
    /* +0x00 entry arr (stride 0x98), +0x08 modulo (divisor), +0x0c base dword,
       +0x78 ptr-ring of live entries, +0xf8 live count */
    /* +0x18 child outer arr (stride 0x58), +0x20 child count, +0x28 plain mutex */
};
struct audio_profiler_timing_entry_98 { /* stride 0x98 */
    /* +0x00 name mm_string buf ptr, +0x08 name len dword, +0x90 time-cell count (<8 gate),
       +0x18.. time cells (8-qword pairs {stamp,pad}) */
};
struct audio_profiler_child_outer_58 { /* stride 0x58 at [owner+0x18] */
    /* +0x00 inner arr ptr, +0x08 inner count, +0x10 name, +0x18 name len, +0x30 zeroed */
    /* inner stride 0x40: +0x00 start-stamp slot, +0x30 name, +0x38 len/tag (4=Idle) */
};

/* session588-590: 1a8xxx run 0x1401a8000..0x1401a9530 -- NOT audio.
   39 .pdata entries: 18 envelope-event ring-pushers (1150..8d80 subset)
   + 21 dtors/ring-clearers (8ea0..9524). All pushers: alloc event via
   0x14095ca68 (sized by class: 0x18/0x20/0x28/0x110), stamp base vt
   0x140b560a8 (.?AUevent@mm_physics_scene@@, COL 0x140bf6d40) then derived
   vt (COL/TD session590), [evt+0x08]=arg2 ptr, payload stores @+0x10..,
   ring-push into [owner+0x30] via grow 0x1408e2260 (max(2cap,0x20)) +
   div [ring+8] POST-GROW (idx from reloaded cap) -- grow-floored family,
   NOT new #96. ZERO OpenAL/IAT/divss in all 39 (session588_out.txt).
   Derived classes (RTTI TD names, session590_out.txt):
   1a8090 event_set_collision_masks, 1a8140 set_object_rope_rest_length,
   1a81f0 set_object_rope_node_impulse, 1a82b0 .._node_velocity,
   1a8370 set_object_ghost_ignore_collisions, 1a8430 .._ghost,
   1a84f0 set_constraint_silder_linear_limits, 1a85b0 .._angular_limits,
   1a8670 set_constraint_slider_power, 1a8730 .._power_angular,
   1a87f0 cone_twist_limits, 1a88d0 cone_twist_damping,
   1a8980 fixed_set_frames (0x110), 1a8aa0 ball_socket_pivot_a,
   1a8b50 ball_socket_feedback, 1a8c00 hinge_angular_limits,
   1a8cc0 hinge_power, 1a8d80 hinge_set_frames (0x110; CONFLICTS B/G/I/J).
   Owner ring header at +0x30: {+0x00 arr,+0x08 cap,+0x0c head,+0x10 count}
   (same shape as A-lane ptr rings, SYMBOLS-A:199/487). Tail dtors:
   sized-free immediates {8:..,10:..,18:..,20:1a9130,18:1a9160,90:1a9190,
   28:1a91c0,30:1a91f0,110:1a93c0}; 1a93f0..1a94e0 = vec destroyers.
   D mints NO names here (physics lane owns; cf. 1a8d80/1a8ea0 conflicts). */
struct audio_1a8xxx_physics_event_ring_owner { /* rcx in pushers; +0x30 ring */
    /* +0x30+0x00 arr, +0x30+0x08 cap (divisor), +0x30+0x0c head, +0x30+0x10 count */
};
struct audio_1a8xxx_physics_event_common { /* every pusher alloc, base vt 0x140b560a8 */
    /* +0x00 vptr (base then derived stamp), +0x08 arg2 ptr, +0x10 payload... */
};

/* session591: (A) 559170 slot0 dispatch CLOSED-NEGATIVE + (B) 0x88 payload field-pair typing.
   A: 791 plain-slot0 indirect calls whole-text, 0 with embed/vtable provenance; 34/34 embed
   sites direct-call tree fns; vt-refs=2 (ctor/dtor). 559170 spread-16 wrapper has no dispatch
   site -- do not price it. NOTE 559290 stub (lea rax,[rcx+0xc8]; ret @0x140559297, NO .pdata
   entry, int3-padded) duplicates named 559330 body -- fragment, do not symbol.
   B: payload 0x88 (alloc @0x140861aea ecx=0x88, sole ctor 0x14086e0a0 @0x140861afe, census=1):
     +0x00 mm_string16 {ptr@+0x00, len@+0x08} (ctor reserve+memcpy "" @0x140ae18ee; teardown
       frees [rbx] @0x1408e2a15-22, zero +0x08; type-72 name via 0x14017b870 @0x140861bea)
     +0x10 qword id (ctor zero @0x14086e0da; codec/wire arm -- NOT typed D-side beyond zero-init)
     +0x18 dword (ctor zero qword @0x14086e0de; type-72 fill [rec+0x1c] @0x140861b93-96)
     +0x1c dword (fill [rec+0x20] @0x140861ba4-a7)
     +0x20 RING-A {arr@+0x20, cap@+0x28, head@+0x2c(dword in qword@+0x28), count@... } -- ctor
       zeroes +0x20/+0x28 qwords + dword +0x30 @0x14086e0e2-ea (count @+0x30); teardown frees
       [rbx+0x20] gated [rbx+0x28]!=0 @0x1408e29fa-0d, zero +0x2c @0x1408e2a11; fill rebuild via
       0x14089dbf0 @0x140861bef + 0x1408d7120/0x140175e60 copies from [rec].+0x28 sublist.
     +0x38 RING-B {arr@+0x38, cap@+0x40, head@+0x44, count dword@+0x48} -- ctor +0x38/+0x40
       qwords + dword +0x48 @0x14086e0ed-f5; teardown frees [rbx+0x38] gated [rbx+0x40]!=0
       @0x1408e29df-f2, zero +0x44 @0x1408e29f6; fill [rec].+0x40 sublist @0x140861c5f-c66.
     +0x50 HASH-RING (48B elems) {buckets@+0x50, cap@+0x58, off@+0x5c, count@+0x60} -- ctor
       qwords +0x50/+0x58 + dword +0x60 @0x14086e0f8-100; cleared ONLY via 8b9170(elem-stride
       0x30, [elem+0x18] string free) @0x1408e29d5 (teardown) + @0x140861cda (type-72 refill);
       elem +0x18 is a freeable ptr (8b9170 @0x1408b91aa-b3). NOT a string pair -- s573-574
       "payload pair-fields (+0x68/+0x70, +0x38/+0x40, +0x20/+0x28) = {ptr,count}" is RETRACTED
       for +0x50 (it is a ring header; +0x68/+0x70 pair stays RING-C as below).
     +0x68 RING-C {arr@+0x68, cap@+0x70, head@+0x74(qword-zero @0x1408e29d1), count dword@+0x78}
       -- ctor +0x68/+0x70 qwords + dword +0x78 @0x14086e103-10b; teardown frees [rbx+0x68]
       gated [rbx+0x70]!=0 @0x1408e29ba-cd, zero +0x74 @0x1408e29d1. (Distinct from RING-A/B:
       three sibling rings, same {arr,cap,head,count} shape at bases 0x20/0x38/0x68.)
     +0x80 byte flag (ctor byte 0 @0x14086e10e; fill [rec+0x88] via movzbl @0x140861bb5-bc
       -- E s46: bool-normalized ==1 on wire read; D fill stores raw byte)
     +0x84 dword (ctor 0 @0x14086e115; fill [rec+0x8c] @0x140861bcd-d3)
   Owner: type-72 case-local alloc in dispatcher 0x14085f6a0 -- NO vtable, plain ctor (E s46
   concurred); do NOT merge with the 0x90 initialise_map_data wire element (2208e0 family).
   Fresh evidence: session591_out.txt (ctor + teardown arm + fill window + 8b9170 head). */

/* session592: aa310 head byte-pin -- cleanup purge + sort-key compute + gnome sort.
   aa310 @0x1401aa310..0x1401aa71b head (was prose-only; now whole-body):
   entry: rsi=rcx (mgr420 base), r13d=0, r12d=0, r15d=[rcx+0x110] count @aa360;
   count==0 -> je @aa4fd (skip cleanup AND sortkey+bubble both; voice loop @aa71b
   re-tests r15d @aa724 je @aaf4c -- double gate, zero-cost idle frame).
   CLEANUP @aa380..aa4ed (7 divs, 8 calls): per i: slot = div([rbx+0xc]+i,[rbx+0x8])
   @aa38d (rbx=rcx+0x100 hash ring {arr+0x00,cap+0x08,base+0x0c,count+0x10});
   holder=[arr+slot*8]; if !holder or [holder+8]!=1 -> i++ @aa4ea (KEEP);
   else PURGE: chan=[[holder]]; if [chan+0x30]!=0 8d8ad0 stop-all @aa3ba;
   drain ring@+0x00 cells via a9a10 @aa3ea-400 (div [rdi+8] @aa3ea) + 8d8d70 destroy
   @aa405; drain ring@+0x18 via a9a10 @aa428-43f (div [rdi+0x20] @aa428) + 8d8d70
   @aa445; eca40(&slot) @aa462 (release holder, [slot]=0 if refcount hits 0 via
   ecd40 path); shift-compact survivors @aa480-b1 (2 divs/step @aa48d/497);
   count-- @aa4b3-4b6; shrink/free tail @aa4b9-e8 (free arr if count==0 @aa4c5,
   else 8e2260 shrink @aa4e3 when count<cap/2 && cap>0x20 @aa4d3-de);
   loop tail RELOADS r15d=[rsi+0x110] @aa4ed cmp/jb @aa380 -- count re-read.
   PURGE gate semantics: [holder+8]==1 is refcount==1 (sole owner), NOT a removal
   flag (no writer stores 1 to holder+8 in audio ranges -- session129/130 stands);
   object lives only in hash slot; purge frees holder+chan+rings wholesale.
   SORTKEY @aa4fd..aa66b (3 div templates, 1 call): edi=0; xmm8=0 xorps @aa500,
   xmm9=1.0 [0x140bb434c] @aa504; per edi: slot=div([rsi+0x10c]+edi,[rsi+0x108])
   @aa52a; chan=r10=[[arr+slot*8]]; sum r9d over [chan+0x10] cells of
   [[wrapper]+0xc] bytes @aa560-58d (div [chan+8] r14d @aa566/cell, null-chain->0);
   if sum<=0x1000 @aa58f-96 AND [chan+0x30]==0 @aa598-9d -> [chan+0x54]=0-bits
   @aa5a2, skip-to-next @aa65f (NO key compute); else key: rbx=chan,
   pos doubles [rbx+0x38/+0x40/+0x48] cvtpd2ps vs listener [rbp+0x6f] floats
   {+0/+4/+8} @aa5b3-5eb -> dist2 f32 @aa5ef-ff; guard ucomiss 0,dist2 @aa606:
   ja (0>dist2, i.e. dist2<0 or NaN-unordered) -> sqrtf helper 0x1409db3e4 @aa617,
   else sqrtss @aa60e; key=[chan+0x50]/sqrt @aa61c-21 -> [chan+0x54] @aa625;
   SECOND div @aa634 RE-FETCHES same slot chan then clamp: xmm0=[chan+0x54],
   maxss xmm8(0) @aa64d, minss xmm9(1.0) @aa652, store @aa657; edi++ tail
   reloads r15d @aa661. NOTE triple fetch of same slot (chan = @aa53f, @aa5ab
   r12-remainder, @aa641 re-div) -- 2 ring divs/channel minimum when eligible.
   NaN dist2: ucomiss ja NOT taken on unordered (CF=1,ZF=1,PF=1 -> ja needs CF=0)
   -> sqrtss(NaN)=NaN -> key=NaN -> maxss/minss NaN-propagation -> [chan+0x54]=NaN
   (clamp does NOT sanitize NaN; maxss returns second operand on NaN src1... here
   xmm0=NaN is src1: maxss NaN,0 -> 0? -- recorded as-read: key NaN fate depends on
   NaN-payload; dist2 NaN needs NaN pos/listener -- malformed-only, no fix).
   BUBBLE=GNOME @aa671..aa70b (2 div templates, 4 eca40/swap): ebx=0 @aa671;
   if r15<=1 -> @aa71b skip @aa674-78; edi=1 @aa67e; per compare: r10d=[rsi+0x10c]
   +ebx @aa683-8a, r11d=[rsi+0x108]; slot_hi=div(r10d+1,r11d) @aa69a -> r14=&arr[..],
   chan_hi=r8=[[r14]]; slot_lo=div(r10d,r11d) @aa6b3 -> r15=&arr[..], chan_lo=rax=[[r15]];
   comiss [chan_hi+0x54], [chan_lo+0x54] @aa6c0-c6: jb (hi<lo) -> SWAP @aa6d2-fe:
   eca40(&tmp,[r14]-holder) @aa6da, eca40(r15,[r14]) @aa6e6, eca40(r14,tmp) @aa6f2,
   eca40(&tmp,0)@aa6fe (4 refcounted assigns incl 2 dec/inc pairs + possible
   ecd40 buffer-delete leg); then if ebx!=0 {ebx--; edi--} @aa703-09 (gnome step-back);
   else (hi>=lo): ebx++; edi++ @aa6cc-ce. Tail: r15d reload @aa70b cmp edi,r15d
   jb @aa683. PROVEN GNOME (insertion-via-backtrack), not pure bubble: already-sorted
   = n-1 compares; worst = n(n-1) compares (reverse-sorted), 2 divs/compare,
   4 eca40/swap. Sort DESCENDING (larger key first: swap when hi<lo). NaN keys:
   comiss unordered -> CF=1 -> jb TAKEN -> swap fires on every NaN compare
   (NaN entries bubble to front; terminates -- edi/ebx arithmetic is key-independent).
   Swap cost: eca40->ecd40 releases old holder (dec; if 0: alDeleteBuffers if
   wrapper valid @ecd34 + free wrapper/holder) -- in practice holder refcount>1
   (hash+tmp) so swap leg is 2x dec + 2x inc, no free; still 4 calls/compare-swapped.
   Fix #50 REFINED (not bubble): hoist (base+ebx)/mod recomputation is the cheap win;
   dirty-skip only valid if pos+range+queue-sum all unchanged (4 inputs, see entry). */
struct audio_voice_hash_ring { /* at [mgr420+0x100]; divisor fields +0x108/+0x10c in mgr frame */
    /* +0x00 arr (holder ptrs), +0x08 cap/mod, +0x0c base/head, +0x10 count */
};
struct audio_voice_channel_sortkey { /* chan = [[holder]]; +0x54 float key */
    /* doubles @+0x38/+0x40/+0x48 pos; +0x50 range f32; +0x54 key=clamp(range/dist,0,1);
       +0x30 slot backptr (0=unslotted -> key 0 when queued<=0x1000); rings @+0x00/+0x18 */
};

/* session594: ac120 turn + dt consumers (9c40 advance + aa310 fade).
   Device mgr (app+0x2c8): +0x548 int64 prev_qpc_ns (dt base, set @ac1e7);
   ticket lock at +0x580 {+0x00 SRW, +0x48 owner_tid, +0x4c refcount,
   +0x50 condvar, +0x98 serving, +0x9c next_ticket} (acquire e8d0->e6d0
   @ac155, wait ec38 @ac187, rel e8f4 @ac197/@ac2c2, signal ebc4 @ac2b9).
   dt = min(delta/1e9f, 1.0f); negative delta -> unsigned-halving @ac1c2.
   Stream channel (0x58, ab5e0): +0x40 fade_duration_f32 (writer 2895e0
   @640 from xmm3 in {0,5,10,15,30}; 0=instant cut by design),
   +0x44 fade_gain (ramp acc), +0x48 base_gain, +0x50 state (0=up,1=hold,
   2=down), +0x54 fade_out_flag (set @64c), +0x55 alive (cleared on
   teardown @ab39d/@ab447). Fade step=dt/[+0x40] @ab33e(down)/@ab460(up);
   HOLD+flag0 writes nothing @ab3ea. PoolB slot (mgr+0x3d8 frame):
   +0x08 src_id, +0x20 holder, +0x28 active byte (mgr offsets +8/+0x20/+0x28
   from poolB base; poolA slots are +0/+8/+0x20 from pool base -- different).
   PoolB advance: cursor[rdi+0x28] += frames[wrapper+8]*dt @9e43-50;
   null-chain fallback += dt*0.0f @9e5c (frozen). */
struct audio_device_ticket_lock {
    /* +0x00 SRW lock; +0x48 uint32 owner_tid; +0x4c int32 refcount;
       +0x50 condvar; +0x98 serving_ticket; +0x9c next_ticket; size >=0xa0 */
};
struct audio_stream_channel_fade {
    /* +0x40 float fade_duration; +0x44 float fade_gain; +0x48 float base_gain;
       +0x50 int32 state; +0x54 uint8 fade_out; +0x55 uint8 alive; size 0x58 */
};

/* session595-599: address-adjacency screens beside device mgr (ad-zone texture,
   VFS wrappers, UI profiler). mm_resource singleton (0x140d07a40, getter
   0x1401ad020): +0x08 dword refcount-ish (inc @0x1401ad370, dec @0x1401ad671),
   +0x20 dword byte-account (sub [tex+0x0c] @0x1401ad67c); rest zeroed @init.
   mm_resource_texture (vt 0x140baddb8: slot0 0x1401add20 dtor, slot1
   0x1401ad350 load, slot2 0x1401ad650 delete): +0x28 gl tex id,
   +0x30 src obj ptr (freed 0x28 after upload @0x1401ad481), +0x38 dword w?,
   +0x40 path mm_string buf, +0x48 path len dword, +0x54 fmt dword,
   +0x60/0x64 dims (from decode [rbp-0x2a/28] @0x1401ad3ec/f3).
   VFS wrapper out pair (0x140183bc0 frame): {+0x00 buf ptr [rsp+0x28],
   +0x08 size dword [rsp+0x30]} written by 0x140183600, copied to out
   mm_string on je arm @0x140183c43-6b.
   c_ui_positional_channel_profiler (vt 0x140ba87f8: slot0 0x14028d0e0,
   slot1 0x14028c820 build; ctor 0x14028c790): obj size 0xe8,
   +0xe0 positional mgr ptr (=game+0x1320 embed @0x1407a3f8d),
   +0x30 bar ring {arr,base,mod,count}, +0x50/+0x58/+0x60 child slots.
   c_ui_channel_bar (vt 0x140b7b438: slot0 0x14028c750, slot1 0x14028c4d0):
   children at +0x50/58/60/68 (0x38 nodes) + +0x70 (0x98 node). */
struct texture_resource_singleton {
    /* +0x08 int32 count; +0x20 int32 byte_account; size >=0x38 */
};
struct mm_resource_texture_obj {
    /* +0x28 uint32 gl_id; +0x30 void *src_obj; +0x38 uint32 w;
       +0x40 char *path_buf; +0x48 uint32 path_len; +0x54 uint32 fmt;
       +0x60 uint32 width; +0x64 uint32 height; size >=0x68 */
};
struct vfs_load_out_pair {
    /* +0x00 void *buf; +0x08 uint32 size */
};
struct c_ui_positional_channel_profiler_obj {
    /* +0x30 bar ring; +0x50/+0x58 child ptrs; +0xe0 void *positional_mgr; size 0xe8 */
};
struct c_ui_channel_bar_obj {
    /* +0x50/+0x58/+0x60/+0x68 node ptrs (0x38 ea); +0x70 node ptr (0x98) */
};


/* ---- session601-604: listener + pitch fate (worker-D) ----
   Listener per-frame block (mega 0x1407425a0, owner A/B; audio datum only):
   pos doubles -> f32 via cvtpd2ps @0x140748332/337 -> xmm7/xmm8 -> [r12+0x800/804/808]
   & alListener3f 0x1004 @0x140748470; at/up f32 triples [rbp-0x60]/[rbp-0x40] built from
   [r15+0xa88..0xaa8] rows (2nd lerp set xmm15=0 @0x140748276 -> base rows), normalized in-place
   by 0x140175690 @0x1407483f1/fa, x/z negated via [0x140bb6380] into [rbp+0x7d0..0xe4]
   -> alListenerfv 0x100f @0x140748482. No velocity write anywhere (exe 0x1006 census = setsockopt
   @0x1401c4fb3 only). Dll: POSITION arm ctx+0x250 / VELOCITY arm ctx+0x25c (unreachable) /
   ORIENTATION arm ctx+0x268..0x27c, all _fdtest-gated, err 0xa003 stale-retain.
   Pitch (AL_PITCH 0x1003, alSourcef): 5 exe sites. 289870/289bb0 = clamp01..4 caller pitch
   [0x140bb4908]=4.0 (callers 289fb0=1.0 [0x140bb434c], 563f40); 289a10/a2b0 = literal 1.0 reset.
   bdd0 env leg = [chan+0x3c]/[holder+8] divss @0x14028bf24; divisor r8d = freq (fallback r13d=0
   @0x14028bdef when holder chain null -> +Inf pitch -> dll pitch setter 0x180011e80 type-1 store,
   no finiteness gate (contrast gain arm); aux-API 9-series unchained. Numerator [chan+0x3c] writers
   not isolated (fix #239 dirty-check key). Freq sources: .ogg cb460 [rbx+4] @0x1400cb56a/574 ->
   wrapper+8; .wav 193960; raw a9890 arg r9d @0x1401a98e5. */
struct listener_frame_block {
    /* stack [rbp+0x7d0..0x7e4]: at(-x,y,-z) up(-x,y,-z) from 175690-normalized triples;
       [r12+0x800..0x808]: f32 listener pos. Dll ctx: +0x250 posf3, +0x25c velf3 (never written),
       +0x268 orientf6. */
};
struct pitch_write_sites {
    /* 0x1003: 289870 clamp(pitch,0,4) @0x140289976; 289a10 lit 1.0 @0x140289b0a;
       289bb0 clamp(pitch,0,4) @0x140289d1d; a2b0 lit 1.0 @0x14028a35c;
       bdd0 [chan+0x3c]/freq @0x14028bf30 (freq fallback 0 -> +Inf, dll accepts). */
};

/* session606: chan+0x3c pitch numerator -- writer census CLOSED (supersedes session601 step-(d) "one remaining unpinned input") */
typedef struct audio_positional_channel_0x70 {
    /* +0x00 library entry copy (0x18 {name,holder}) via 0x140288fc0 @0x14028b363 */
    /* +0x18/+0x20/+0x28 pos doubles from r9 @0x14028b369-377 */
    float dist_min_30;      /* +0x30 from [rsp+0x90] @0x14028b37c-385 */
    float dist_max_34;      /* +0x34 from [rsp+0x98] @0x14028b38a-393 */
    float gain_scale_38;    /* +0x38 clamp01(arg38) @0x14028b321-398 */
    int32_t pitch_numerator_3c; /* +0x3c = (int)(cvtsi2ss(freq)*pitch_mult[rsp+0xa8]) @0x14028b3ba-cd;
                                   freq = [[[entry+0x10]]+8] (null->0); pitch_mult UNclamped at create.
                                   ONLY writers: this create store + Lua update 0x14033bcfd
                                   (clamp [0.1,4.0] there). a610 tail @0x14028a90a [r14+0x3c] is
                                   blend+0x3c (positional+0xe8 base), NOT this field. */
    float field40_40;       /* +0x40 verbatim arg48 [rsp+0xb0] @0x14028b3d9 (bfd0 multiplier) */
    uint8_t flag44_44;      /* +0x44 arg50 byte */
    int32_t zero_48;        /* +0x48 = 0 @0x14028b3e9 */
    int32_t frames_4c;      /* +0x4c = buffer frames [wrapper+4] or 0 @0x14028b3fd-404 */
    uint8_t zero_50;        /* +0x50 byte = 0 @0x14028b407 */
    float attenuation_54;   /* +0x54 float, seeded 0 @0x14028b40b, written by bfd0 */
    uint8_t flag58_58;      /* +0x58 arg58 byte @0x14028b416 */
    void *device_mgr_60;    /* +0x60 = [mgr+8] @0x14028b419 */
    void *pb_holder_68;     /* +0x68 holder* ZEROED @0x14028b426 (session21 correction stands) */
} audio_positional_channel_0x70; /* sizeof 0x70 alloc @0x14028b34b */
/* bdd0 pitch read (session606): rdx=[rsi] chan @0x14028bee2 (rsi=[r14] holder @0x14028bedf);
   gain slot chain rcx=[rbx+0x68]->[rcx]->[rcx] @0x14028bea3-bebc -> SLOT; pitch source r9=[rcx]
   @0x14028beec gate test r9 @0x14028beef-f2 ONLY; freq r8d=[[rdx+0x10]+8] @0x14028bef4-bf05
   fallback r13d=0; numerator eax=[rdx+0x3c] @0x14028bf0e; divss @0x14028bf24; pitch @0x14028bf30. */
/* freq field sources (session606): wrapper+8 written by a9550 fallback @0x1401a96e2
   (eax=[rbp+0x67] cb460 rate), WAV arm @0x1401a97ea ([rbp+0x27] 193960 freq), a9890 @0x1401a98e5 (r9d verbatim);
   zero-init @0x1401a9975-7c (a9940 wrapper birth). Valid-empty wrappers keep freq==0 (session519-520). */

/* ---- session607 (worker-D, 2026-12-10): emitter pitch field [emitter+0x94] ----
   Emitter struct (rcx/rdi/rbx across 28fbc0/28fe70/28ff10/290c10/290e40/290020):
   +0x00..+0x58 six holder pairs torn down by 0x14028fd10 (read [pair], holder [pair+8],
        vtbl[0] call, 0x1408ec420 clear, [pair+8]=0);
   +0x60 positional mgr ptr (b2e0 rcx); +0x68 library ring {arr+0x20,mod+0x28,base+0x2c,
        count+0x30,byte flag+0x1c}; +0x70 state dword (0/1/3/4, 0=released);
   +0x74 substate dword (1 looped c10 / 4 once e40); +0x78..+0x88 pos doubles[3];
   +0x90 gain float; +0x94 pitch float (session607 subject); +0x98/+0xc8 vtable-ish
        (0x140b9fbd8); +0xa0/+0xa8 zero; +0xb4=20.0f(0x41a00000); +0xbc/+0xb0 zero;
   +0xc0=1.6f?? (0x3fd9999a f32=1.6) byte+0xc4=2; +0xe4=10.0f(0x41200000);
   +0xf0=1.6f byte+0xf4=2; +0xf8 smooth float (28ff10 clamp01 accum, init 0).
   Pitch writers (complete for this struct; whole-text [reg+0x94] census):
   ctor 0x14028fbc0 +0x94=1.0 imm @0x14028fc5c | 28ff10 [rcx+0x94]=xmm2 raw @0x14028ff98
   | 290c10 [rdi+0x94]=xmm3 raw @0x140290c55 | 290e40 [rdi+0x94]=xmm3 raw @0x140290e8c.
   Readers: 290020 create x10 [rsp+0x38] raw (@1c2/3e5/5c2/783/8d0/9f7/b37/cd2/d9b/ef5
        shapes; create-arm sites) + refresh x3 clamp[0.1,4.0] (@8e8/a10/b4f).
   Caller pitch provenance (session607d census): c10 xmm3=prev xmm8/xmm7/xmm2/xmm14/
        xmm12/xmm13/xmm10 (21 sites, sampled: xmm8=1.0 [0x140bb434c] @0x14035da1c via
        movaps; xmm3=[rsp+0x88] verbatim @0x140783868); e40 xmm3=[rsp+0x60] verbatim
        (fe70 @0x14028fe98) or prev xmm6/xmm8/xmm11/xmm10/xmm12/xmm13/xmm9 (37 sites,
        sampled: xmm8=slope |xmm6|/span clamped [0,0]xmm14/xmm15 @0x1403a9a3c-41;
        xmm11=[obj+0x364] @0x1403e8ede accumulated @0x14040667b); ff10 xmm2=prev
        xmm6/xmm7/xmm8/xmm10 (34 sites, 1x const 1.0 @0x1403429f1).
   Pitch-shaped gain neighbours: 28ff10 gain xmm1 clamp01'd via [rcx+0xf8];
        290020 gain [rdi+0x90]*[entry+0x48] (*[rdi+0xdc] etc.) clamp01'd on refresh.
   Constants (pefile f32): [0x140bb3f50]=0.1, [0x140bb4908]=4.0, [0x140bb4698]=2.0,
        [0x140bb434c]=1.0, [0x140bb4f44]=-0.1, [0x140bb6310]=signmask 0x7fffffff x4. */

/* ---- session612 (worker-D, 2026-12-10): indicator pitch chain + FIFTH emitter writer ----
   Indicator (c_scene_vehicle_component_indicator, vt 0x140b50450, alloc 0x378 via
   0x1403e79c0; embedded emitter at +0x250 via 0x14028fbc0 @0x1403e7b88):
   +0x1e0 dist int; +0x1f4 dist-scale float; +0x200 gate float (1-x);
   +0x208/+0x220 strings ('-1.0'@0x140b757d8 / '1.0'@0x140b86ad0 via 0x1402de4d0);
   +0x238/-alarm-path string ('audio/fx3/stormworks_warningalarm.ogg'@0x140b75898);
   +0x250 embedded audio_emitter (0x14028fbc0); +0x350 'warning1' string (@0x140b757f0);
   +0x358 pointee ptr (SEPARATE struct, ctor 0x140405100 zeroes it; dtor 0x140405080);
   +0x360 volume float (ctor 1.0 @0x1403e7bd4; key @0x140b5b298 'volume');
   +0x364 pitch float (ctor qword 1.0 @0x1403e7bde; key @0x140b75a2c 'pitch');
   +0x368 volume-smooth float (clamped [0,xmm7] in 8baf @0x1403e8cde; stream-ratio in 408000);
   +0x374 muted byte; +0x2c0 play-state dword (0/3 -> e40 arm).
   Pointee ([rdi+0x358], rax-based in 0x140406370): +0x364 pitch-accum float
   (step in 406370), +0x368 accum float -- SAME offsets, DIFFERENT object; do not merge.
   Emitter [emitter+0x94] writers (FIVE, supersedes session607 four):
   ctor 0x14028fc5c=1.0 | ff10 0x14028ff98 raw | c10 0x140290c55 raw |
   e40 0x140290e8c raw | indicator 0x1403e8fb4 raw (xmm11=[rdi+0x364] @0x1403e8ede,
   rbx=[rdi+0x250] @0x1403e8ee7, before 290020 @0x1403e8fbd).
   406370 step: xmm1=clamp(|xmm8*xmm9-xmm7|/3,[0,1]) (*(>3)*0.25 @0x140406660);
   pitch+=xmm1*xmm5 @0x140406673-67b, xmm5=2*[veh+0x894] (r11=[rdi+0x58] @0x140406437);
   xmm9=clamp01(1-[rdi+0x200]) @0x1404064a1-b7; decay 0.995 [0x140bb4330] @0x1404065e1.
   Constants (pefile): [-0.1]=0x140bb4f44 [session607]; here: 0.001=0x140bb3d78,
   0.5=0x140bb413c, 0.0035=0x140bb3da0, 60000=0x140bb4db0, 0.25=0x140bb403c,
   300=0x140bb4c80, 1.0=0x140bb434c, 0.995=0x140bb4330, 3.0=0x140bb4810, pi=0x140bb4830,
   60=0x140bb4be8, 2pi=0x140bb49d8, 0.99=0x140bb432c (406370 tail check @0x14040677a).
   Functions: 0x1403e8110 accessor (vt 0x140b506b0 slot0, COL unresolved);
   0x1403e8baf/0x1403e8de2 = MSVC boundaries inside indicator update (NOT standalone
   entries -- no callers/abs-ptrs; fallthrough from 0x1403e88f9 @0x1403e887c);
   0x140406370 accumulator (vt 0x140b96ac0); 0x140408000 warning voice (vt 0x140b96ac8);
   0x140405100 pointee ctor; 0x140405080 pointee destroy (vt 0x140b8cd70). */

/* ---- session613 (worker-D, 2026-12-10): [veh+0x894]=wheel_radius + cb460 overflow bound ----
   Vehicle field +0x894 (float): 'wheel_radius' key @0x140b65a40.
   Ctor seeds: 0.25 (0x3e800000) @0x1403187a8 in 0x140318310; 1.0 (0x3f800000)
   @0x1406e922e in 0x1406e8bc0 (with [+0x890]=-1). Accessor bind: lea
   r9,[rsi+0x894] @0x140319bac + default 1.0 [0x140bb434c] + key @0x140b65a40
   -> 0x1408f3de0 @0x140319bc6 (interior NOT dumped; owner-lane).
   Streaming writers (owner-lane physics, none clamped): 0x14074c470
   [rsi+0x894]=[r12+0x900] @cb3c/@cda7 + [rax+0x894]=xmm11 @d964 (rax=[rsi+0xe60]);
   bulk copy 0x1407e0530 [rbp+0x894]=cvtpd2ps([rbp+0xa80]) @e11c5.
   Consumers: 406370 movss xmm5 @406479 (xmm5=2*[+0x894] pitch step) +
   mulss @406cc5 (rotation term, +/-1 sign-selected); 405b47-family mulss
   @405bbd (same shape); 408c00 compare @408c74 (no store); vehicle-update
   struct-copy loads (0x1403a7730-family -- consumers). Whole-text census
   [reg+0x894]=34 hits (session613) -- do not re-census; do not cite a
   physics-deserialize copy as an audio writer. CONFLICTS B-vs-I @318310 /
   B-vs-E @318e30 stand (owner-lane arbitrates; D claims no name).
   Config domain wheel_radius>0 (0.25/1.0 defaults); stream domain
   unvalidated (0x8f3de0 reader / 74c470 copies) -- #239 +inf arm
   reachable-by-config only via crafted stream values.
   cb460 grow (0x1400cb460..ret): loop @cb5c0: ebp+=frames @cb5c3,
   esi+=ch*frames @cb5c7-ca (imul/add, no jo), lea cap-check
   [esi+r15(ch<<12)] vs r14d jle @cb5cc-d3, SINGLE doubling add r14d,r14d
   @cb5d5 -> realloc (2*r14d bytes) null->-2 @cb676/@cb654. cb3b0 returns
   <=capacity samples/call (r9d=r14d-esi headroom @cb5f4-01; mono min
   @cb3ea, multi cap/ch via idiv @cb42f gated @cb428) => esi<=r14d
   invariant. Overflow needs >2^31 samples/one call (>6.8h stereo @44.1k)
   -- unreachable: shipped corpus 881 .ogg / 76,183,378 B / max 1,350,617 B
   (item: stormworks_lappingwater_loop.ogg). #167 grow guards dead code;
   hardening (if ever) at entry beside size read @cb51b. Callers
   @0x1401a966b (a9550) / @0x14027e7f9 (27e6e0) read -1/-2 UNCHECKED into
   imul size (inside #88/#122). ch==0 -> idiv @cb42f #DE-adjacent
   malformed-stream leg (#229 class). */


/* session614: settings_get_float (0x1408f3de0) read arm + trans_conn_type int getter.
   Mode byte [cfg+0x498] = ctor arg (0=read, 1=write; store @0x1401905e8 in 0x140190570).
   Read arm: node-map lookup (0x1408da990) @0x1408f3e17, miss -> list scan
   [map+0x30] nodes {key@+0x0/len@+0x10, value@+0x8, next@+0x58} @0x1408f3e69-eb3;
   hit (either path) -> strtod-family (0x1409b8a0c thunk -> 0x1409b8998) then
   cvtsd2ss -> movss [out],xmm1 VERBATIM @0x1408f3e3f/@0x1408f3ef2 (no clamp,
   no finite/sign test); miss -> movss [out],[rsp+0xe0] default verbatim
   @0x1408f3ebc. 451 callers. Parse helpers: 0x1409b8a0c (strtod, endptr=NULL),
   0x1409b7964 (strtol base10 @0x1409b79b8 -> 0x1409ae4dc).
   0x140942030 = settings_get_trans_conn_type_int: hardcoded key
   'trans_conn_type' @0x140b65a50, sole caller @0x140319ba7 -> [veh+0x87c],
   miss -> 0. NOT a wheel_radius reader (corrects session613 wording).
   D call sites (out == field, no post-clamp): wheel_radius @0x140319bc6
   (out=[rsi+0x894], key @0x140b65a40, dflt 1.0); indicator pitch @0x1403e8324
   (out=[rdi+0x364], key @0x140b75a2c 'pitch', dflt 1.0); volume twin
   @0x1403e82ae (out=[rdi+0x360], key @0x140b5b298, dflt 1.0).
   Floor (if wanted, inside #97) belongs at these call sites, not in the getter.
   Warning-voice divisor 0x140408000: comiss [obj+0x364] vs 0.001f @0x140408038,
   jbe 0-arm @0x14040803f -- unordered (NaN) takes the branch (CF|ZF=1), so the
   guard rejects NaN/+inf/<=0.001 before divss [obj+0x368]/pitch @0x14040807c.
   Enqueue rings [mgr+0x30]: 1a8670 (alloc 0x20, vt 0x140b560a8/0x140b64398,
   payload +8/+0x10/+0x14/+0x18) div @0x1401a8709; 1a7810 (alloc 0x18, vt
   0x140b560a8/0x140aef448, payload +8/+0x10=0) div @0x1401a788f -- both
   grow-floored (cap seed 0x20, grow 0x1408e2260). #96 counted only. */ */

/* ===== session615 (2026-12-10): indicator vt enclosure + enqueue RTTI reconciliation =====
   .pdata-verified entries; scratch worker-D/session615.py, session615c.py, session615d.py, session615_out.txt, session615_ctor.txt
   - c_scene_vehicle_component_indicator vt: ptrslot 0x140b50448 -> COL 0x140bc2d60 (TD @+16 name .?AUc_scene_vehicle_component_indicator@@);
     vt base 0x140b50450, 159 slots to next ptrslot 0x140b50948. slot0=0x1403ef7f0 (dtor-shape), slot76=0x1403e8110 (accessor),
     slot75=0x1403ef090 (.text code ptr -- the qword session612 misread as a COL). ctor 0x1403e79c0 stamps [this]=0x140b50450 @0x1403e79d5.
     Embedded sub-object vts stamped by ctor: +0x158/+0x178=0x140b51918 (c_vehicle_logic_slot_input_f32),
     +0x198=0x140b7f8e8 (c_vehicle_logic_slot_input_bool), +0x1b8=0x140b894d8 (c_vehicle_electric_slot).
   - enqueue ring owner [mgr+0x30]: {arr@+0x00, cap@+0x08, head@+0x0c, count@+0x10} (grow 0x1408e2260, floor 0x20);
     event common: {vt@+0x00 (base 0x140b560a8 then derived), payload@+0x08, flag/qword@+0x10, pitch-float@+0x14 (1a8670 only), stack-float@+0x18 (1a8670 only)}.
     Derived vts: 0x140b64398 (event_set_constraint_slider_power, dtor 0x1401a9130 free 0x20, slot1 0x1401a22c0),
     0x140aef448 (event_set_activate, dtor 0x1401a9160 free 0x18, slot1 0x1401a1b30). Base dtor 0x1401a8ea0 free 0x08.
     Owner class = mm_physics_scene (E/F/I physics names govern; D audio_* names session614 superseded -- see PROGRESS #268).
*/

/* ===== session617 (2026-12-10): physics-event vt1 consumers (owner-lane, D evidence only) =====
   Scratch: worker-D/session617.py, session617_vt1.txt (610 lines: 1a22c0 + 1a1b30 + 1a8670 + 1a7810 + 408000 bodies)
   - vt 0x140b64398 (event_set_constraint_slider_power@mm_physics_scene, COL 0x140bc9b38):
     slot0 = dtor 0x1401a9130 (stamp base 0x140b560a8 + free 0x20 if dl&1);
     slot1 = 0x1401a22c0 apply (NO .pdata entry; int3 pad @0x1401a22b5-bf -> entry,
     ret @0x1401a2302): holder=[[ev+0x8]+0x18]; f64(ev+0x14)->[holder+0x8d0],
     f64(ev+0x18)->[holder+0x8c8], byte(ev+0x10)->[holder+0x8c0]. Zero calls/IAT.
   - vt 0x140aef448 (event_set_activate@mm_physics_scene, COL 0x140bf3a10):
     slot0 = dtor 0x1401a9160 (stamp base + free 0x18 if dl&1);
     slot1 = 0x1401a1b30 apply (NO .pdata entry; int3 pad -> entry, ret @0x1401a1ba9):
     dual chain [[ev+8]+0xb8] and [[ev+0x10]]->[+0xb8]; gates [ho+0x1a0]&3,
     state [ho+0x1b0] sub-4/cmp-1 preserve-if-4/5 else =1, [ho+0x1b8]=0. Zero calls/IAT.
     CONFLICTS row 301 (F apply_f vs I apply_thread) -- D takes no arbitration.
   - warning-voice 0x140408000 payload map (corrects session615 gloss):
     divisor guard comiss [obj+0x364] vs 0.001f [0x140bb3d78] @0x140408038 jbe 0-arm;
     ratio xmm0=[obj+0x368]/[obj+0x364] @0x14040807c -> 1a8670 stack_arg -> [ev+0x18] @0x1401a86d1;
     [ev+0x14] (1a8670 xmm3) = sign([obj+0x58]+0x40 inverted) * (60000.0f[0x140bb4db0]*pitch*clamp01(1.0-[obj+0x200]))
     @0x140408089-0ad. Neither float reaches an AL write downstream (vt1 copies only).
   - sibling leaves (dumped, not symbolled): 0x1401a2310 (twin apply -> +0x8f0/+0x8e8/+0x8e0),
     0x1401a2360 (5-float matrix-ish -> +0x360..0x390 + 1.0 @+0x370), 0x1401a23d0 (+0x378),
     0x1401a1bb0 (state2/5 dist-gated copy, 0.01f [0x140bb3dd8] abs-mask [0x140bb6310]),
     0x1401a1c50/1c90/1ce0 (ho accumulators +0x560/570/580/590, inc [ho+0x248]).
     All ZERO OpenAL in dumped windows. Gap fns have NO .pdata entries (nearest
     1a2200..1a22b5 / 1a23f0..1a2497 and 1a1980..1a1a34 / 1a1d60..1a1dd7) -- do not cite .pdata sizes.
*/


/* session618: EFX funnel split + blend struct + call-order contract (VA exe base 0x140000000) */
/* abaf0 funnel 0x1401abaf0 (218b): sole alEffectf site @0x1401abb12; 18 calls = a610 DISTORTION x5/chan/frame @0x14028a7d9..83d + a9a0 REVERB x3 @0x14028aa69/86/b0 + ab50 EQ x10 @0x14028abeb..ace4; REVERB+EQ per-frame unconditional via 75a490 (sole caller mega @0x1407480be); EQ x10 constant immediates {0.2,200,1.0,500,1.0,1.0,3000,1.0,0.2,6000} */
struct audio_blend_value_float { /* embedded @positional_mgr+0xe8, ctor 0x14028b0c0 @0x14028b148-b18c; vfptr @+0x18 (mgr+0x100) vt 0x140b9fbd8 */
  uint32_t pad00[6]; /* +0x00..+0x17 (undecoded) */
  void *vfptr; /* +0x18 = mgr+0x100 */
  uint32_t pad20; /* +0x20 = mgr+0x108 */
  float f28; /* +0x28 = mgr+0x110 ctor 1.0 @0x14028b163; a610 smoother [mgr+0x28] current @0x14028a8cc */
  float f2c; /* +0x2c = mgr+0x114 ctor qword 1.0 @0x14028b17c (writes +0x2c/+0x30 pair); readers af80 @0x14028b007, ad80 @0x14028ae9d gated, a610 tail copy @0x14028a8fa->[mgr+0x38]; NO per-frame writer found */
  float f30; /* +0x30 = mgr+0x118 (qword pair with f2c); a610 [mgr+0x30]=0 reset @0x14028a8f0 >0.1-gated */
  float f34; /* +0x34 = mgr+0x11c ctor 10.0 @0x14028b16a */
  float f38; /* +0x38 = mgr+0x120 ctor 1.0 @0x14028b184; a610 copy dest @0x14028a900 */
  float f3c; /* +0x3c = mgr+0x124 a610 target-prev @0x14028a90a */
  float f40; /* +0x40 = mgr+0x128 ctor 1.7 @0x14028b171 */
  uint8_t byte44; /* +0x44 = mgr+0x12c ctor 2 @0x14028b178 */
};
/* mega game-mode audio order @0x1407467c9..746839: b5c0 (a610+bfd0+c1b0/ad80) -> d360 x3 (af80, holders game+0x1468/1588/16a8, blend base game+0x1408=mgr+0xe8) -> d410 x3; af80 blend GAINHF wins frame (ad80 per-channel overwritten pre-mix) */

/* session619: per-frame call-rate pricing for the three hot audio loops (VA exe base 0x140000000) */
/* env soup 0x14028d410 (gap fn, ret @0x14028d7d7): gate byte[+0x50] @d427; 8 divss (3 eps-guarded @d47d/d53a/d599 denom +1e-4 [0x140bb3d18], 1 const 27000 [0x140bb4d88] @d49f, 1 unguarded @d4f6 byte[+0x24]-gated, 3 pre-guarded crossfade @d5db/d6b5/d741); fanout 6x d7e0 @d619..696 or d970 @d7b2. Census: d410=14 calls+1 jmp; d7e0=16 calls+2 jmps. Steady game frame: 3 layers x 6 subslots = 18 d7e0 (each: edge eval @d821-47 + [sub+8] store @d847 + 2 ticket pairs + alSourcef @d8f3 + poll @d8f9, no dirty test) = 36 pairs + 18 AL writes/frame */
struct audio_env_subslot { /* stride 0x20 @layer+0x60..0x100 (d120 ctor) */
  int32_t sound_id; /* +0x00 */
  int32_t byte_offset; /* +0x04 (a160 stop stores 0 @0x14028a1f7) */
  float gain; /* +0x08 (d7e0 store @0x14028d84c = gain*[layer+0x58]) */
  uint8_t playing; /* +0x0c word with +0x0d */
  uint8_t saved_silent; /* +0x0d (d7e0 edge: !=0 && gain>=eps -> start 289fb0) */
  uint8_t loop_flag; /* +0x0e =1 (d120 @d1a6) */
  void *holder_chain; /* +0x10 */
  struct audio_env_subslot_holder *holder; /* +0x18 */
};
/* positional 0x14028bdd0 loop @be00..bf90: 16 slots [mgr+0x28] stride 8; live slot = 2 ticket pairs (@be33/77, @bf44/62) + c390 @be95 + alSourcef GAIN @bed3 + poll @bed9 + pitch divss @bf24 (unguarded, #103) + alSourcef PITCH @bf30 + ad80 @bf82 (2nd sqrt). c390: sqrtpd @c3e7 (fallback call 0x1409db318 @c3f0), divss @c432 denom [chan+0x34]-[chan+0x30] unguarded (NaN return re-pinned). Callers: c390=2 (bdd0, c1b0), ad80=2 (bdd0, c1b0), bdd0=4 */
/* emitter ring 0x140563f40: loop0 setup 5618d0 (4462b, sole caller) gated per-entry; loop1 distmax 562a40 @4048 early-exit @404d (sqrtpd+atan2+pow per entry, gate byte[+0x61]==0 -> 0 cheap); 562a40 callers=3 (563f40, 5641d0 @4227 (callers 0x1405e58fa, 0x140747548), 562da0 @f1c); 5641d0 consumers: pow @5e58ff / square*0.5-maxss [game+0xc7c] @74754d-66 */
/* file path: 183600 = VFS read (NOT ogg decode): jt @1838c0 cases 0,1,5->A(1836d5), 2,3->B(18376d), 4->clear(1837e4); arms call 182dd0+182d10. 193960 WAV walker: fmt gate @bbb-df, skip @c0c-19 unbounded (add rdi,r9d / sub ebx,r9d) -- #165 site; data alloc+bounded memcpy @ca3/ccd */

/* session620: 5618d0 gate-pricing + cb460 internals + 8d27c0 smoother.
 * 5618d0 (0x1405618d0..0x140562a3e, sole caller 563f40 @0x140563fe6 loop0):
 *   head select: byte[entry+0x78]!=0 @0x140561926 (cleared @1a0c) -> 308c50 x3 ids 0x21/0x22/0x23 by [+0x48]/[+0x61]
 *   main gate: byte[+0x48]==0 @0x140561a10 -> tail @7f5 ([+0x6c]=0.2, 3050c0 @2900 holder[+0x80] / @2a04 holder[+0xa0]+[+0xa8]!=0, gain 15.0)
 *   byte[+0x60]!=0: [+0x70]+=0.001 @1a39; comiss 1.0 jb @2080; else 4x spawner blocks (0x90 alloc, backptrs +0x888/8f0/9c0/a28) + 308780 @1fc0 (50.0)
 *   byte[+0x61]!=0: burst 562da0 @2032 (cef64f-gated inside) + decay divss 0.64/[+0x44] @1ffb (#96 leg, unchanged)
 *   clamp [+0x70]=clamp01 @2088-91; create1 b2e0 @2118 (gain>0 @20a4, holder-empty @20ae, lib [r13+0xc98], dist_min=[+0x20]*5.0, dist_max=10000.0, arg 0.8)
 *   create2 b2e0 @22a4 (range ([+0x20]+50)^2>dist2 @2246, holder-empty @224f, lib [r13+0xc80], dist_min=[+0x20], dist_max=[+0x20]+50, arg 0.4)
 *   listener doubles for create2 range: [[[r13+8]]+0x538/540/544] @21c4-d6 (r13=[rbp+0x98] value as-read)
 *   whole-text: b2e0=78 (2 here), 3050c0=54 (8 here), 8d27c0=57; 5618d0 in-body: 3050c0 x8, 8cdf80 x4, 95ca68 x5, 8ce210 x4, 308c50 x3, b2e0 x2, 562da0 x1; ring-insert divs @239f/3ce grow-floored
 * cb460 (entry .pdata head ..0x1400cb54a truncated, real ret @0x1400cb653):
 *   c7940 stream-open @4e8 (sole caller); c7730 chan-info @565 -> [r14]=channels @574 (non-optional), [rsi]=rate @57e (null-tested @577)
 *   cap r15d=channels<<0xc @570, malloc cap*2 @580-8b (NULL -> ret-2 @654-76); loop @5ac-608
 *   grow: signed tests @5cc-d3 (jle fit) / realloc r14*=2 @5d5-e1 -- int32 wrap >2^30 samples (malformed-only, #167)
 *   success-0-frames exit @60c (*[r12]=rdi @60f, ret ebp=0 @62a) -- callers' imul size=0 safe
 *   cb3b0 (ret @0x1400cb45e): mono clamp cmovg @3ee; multi idiv edi @42f SOLE int div in chain (edi=channels; 0ch header -> #DE conditional, malformed-only)
 *   cb460 divs=0, cb140 divs=0; c7940/c7730 vorbis internals owner-lane (behind malformed shapes)
 * 8d27c0 (0x1408d27c0..0x1408d2868): rcx=smoother obj; deadband |[+0x24]|<=0.001 @27d5 -> snap @283d ([+0x10]->[+0x14]/[+0x20], [+0x24]=0, [+0x18]=0)
 *   ramp: interp 930a70 @281b (57 callers, generic) -> [+0x14]=ret @2820, [+0x18]+=1.0 @2825; a610 tail @a910 call UNCONDITIONAL (je @a8d7 lands ON call; deadband @a8d9 only gates [+0x30]=0 reset @a8f0)
 *   rcx for a610 = mgr+0x18 (@a8c8) -> reads the [mgr+0x28..0x3c] blend block; ZERO EFX/OpenAL writes
 */

/* session623: 0x1401a8xxx zone is mm_physics_scene event enqueue/dtors, NOT audio.
   Enqueue thunks (18) share: alloc 0x18/0x20/0x28/0x110 via 0x14095ca68, [ev+0]=0x140b560a8
   (event@mm_physics_scene) then [ev+0]=derived vt, [ev+8]=payload, payload fields by type,
   ring push at [mgr+0x30] via 0x1408e2260 grow (cap>=0x20 floor), div r8d post-grow = grow-floored.
   Derived types pinned session628: collision_masks, rope_rest_length, rope_node_impulse,
   rope_node_velocity, ghost_ignore_collisions(+_ghost), constraint_slider_linear/angular_limits,
   slider_power(+angular), cone_twist_limits/damping, fixed_set_frames, ball_socket_pivot_a,
   ball_socket_feedback, hinge_angular_limits, hinge_power, hinge_set_frames.
   Vtable slot0 dtors 0x1401a8ea0..0x1401a9530 (base-stamp + sized free 0x14095c65c / holder release).
   Audio asset strings: 537 audio/*.ogg all RIP-referenced (506 in bulk-preload 0x14027e980). */

/* session635-637: 0x14049b1f0 audio_vehicle_door_crash_sounds_register (NEW angle: door-audio contract).
   .pdata 0x14049b1f0..0x14049b9a0 (1968b). Sole direct caller @0x1404bf461 (owner 0x1404bf060,
   abs64=0). Args: rcx->rsi veh (out base), rdx->r15 mgr (r8=mgr+8 passed to 27e4b0), r8->r14 lib holder.
   veh sound slots stride 0x18 at +0x1380: {name_ptr+0x0, len+0x8, holder+0x10} x10:
     0: +0x1380 door_open_03 @0x140b85390 (len 0x25/0x26)
     1: +0x1398 door_open_02 @0x140b85418 (0x25/0x26)
     2: +0x13b8 crash_small_01 @0x140b853d0 (0x27/0x28) -- slots at veh+0x1380+0x18*i, names verified raw
     3: +0x13d0 crash_small_02 @0x140b85480
     4: +0x13e8 crash_small_03 @0x140b85458
     5: +0x1400 crash_small_04 @0x140b856f8
     6: +0x1418 crash_large_01 @0x140b856c0
     7: +0x1430 crash_large_02 @0x140b85748
     8: +0x1448 crash_large_03 @0x140b85720
     9: +0x1460 crash_large_04 @0x140b85780
   Per-block chain: 17ca10(namebuf,len) -> 9a1120 memcpy -> 27e4b0(lib,&out,mgr+8,&namebuf)
     -> copy entry name+len to veh slot (17ca10/9a1120 gated len!=0) -> 8ecde0(holder assign)
     -> 8d9470 release temp holder + 9b6ac0 free temp name ptr. Decode-on-miss inside 27e4b0
     (1a9940) is init/registration time, NOT per door-open. ZERO OpenAL/IAT writes.
   Tail: veh+0x408 ring {arr,mod+0x410,base+0x414,count+0x418}; if count==0 skip @0x14049b955-957;
     else idx=(base+i)%mod @0x14049b963 (count-gated, grow-floored family, no new #96);
     vcall [elem-vt]+0x2d8(rcx=elem,rdx=mgr,r8=lib) @0x14049b97d -- consumer body owner-lane.
   Twin refs in game-init 0x14084b0d0 (veh+0x138a8 lib base, game slots +0xce770/+0xce788):
     door_open_03 @0x14084c4b4 + door_open_02 @0x14084c58f only (2 of the 10; crash clips NOT
     re-registered there) -- same 27e4b0 cache-hit path, no decode either. */
/* --- worker-D session639-641 (2026-12-10): 49b1f0 tail slot+0x2d8 consumer identity ---
   Registrar 0x14049b1f0 tail walks veh ring [veh+0x408]{arr+0x408,mod+0x410,base+0x414,count+0x418}
   @0x14049b94f..0x14049b985 and calls [elem-vt]+0x2d8(rcx=elem,rdx=mgr r15,r8=lib r14) @0x14049b97d.
   elem = c_scene vehicle COMPONENT (4bf060 consumer ring [veh+0x408] @0x1404bf100 uses same elem type;
   slot+0x158 accessor @0x1404bf11e is the base stub 0x14008fcf0 xor eax,eax;ret for 68/70 classes).
   slot+0x2d8 (idx91) census (session640-641, 70 component vtables):
     base no-op 0x14008fce0 (c2 00 00 ret) ......... 56 classes (ALL 5 door classes included)
     tiny lib-sink stubs (no .pdata row, DO NOT symbol):
       lua 0x140338750 [rcx+0x1c8]=r8;ret | jet_engine 0x140352b80 [rcx+0x480]=r8;ret |
       train 0x140405820 [rcx+0x348]=r8;ret | solid_rocket 0x140438e30 [rcx+0x890]=r8;ret
     overrides (true .pdata, ZERO direct callers exe-wide, ZERO OpenAL in all):
       engine         0x14034d260 ..2ef  %57-bucket copy -> comp+0x5d8 (tail-jmp 8ecde0)
       steam          0x14040f160 ..1fd  gate [c+0x58]+0x2cc4==0; %57 copy -> comp+0xac0
       nuclear        0x140420330 ..3cd  gate [c+0x58]+0x2cc8==1; %57 copy -> comp+0x458
       parachute      0x140345a70 ..b43  NO slice: lib+0x798/0x7b0 -> comp+0x1a0/0x1b8
       modular_engine 0x140441ed0 ..fa1  gates ([c+0x58]+0x2cc0 bt 0x20c0001 + [c+0x630]+0x268==0);
                                            %57 copy -> [c+0x630]+0x268
       indicator      0x1403e7e90 ..efd  NO lib/audio: 3252e0 subobject state -> comp+0x304
         (%57 slice: 9b379c tick imul 0x55555556 -> bucket idx 0x39+3*k, lib entry at
          [lib+idx*8] stride 0x18 {str+0,len+8,holder+0x10}; copy via 17ca10/9a1120 len-gated
          + 8ecde0 holder assign -- same proof shape as 49b1f0 blocks, NO new #96.)
     non-vtable slots (2): block slot91=0x0 (never dispatched: null-vt elem would crash at the
       [rax] load itself, pre-existing shape); basic/base reads are string bytes past short vts.
   DOOR result: door/door_manual/door_manual_sliding/door_dock/door_custom ALL take the base
   no-op 0x14008fce0 -- the tail dispatch is a NO-OP for every door component; door_open_*
   holders at [veh+0x1380..] are registered ONLY by the 10 straight-line blocks, never played
   through this slot. slot+0x2d8 is a per-component SOUND-SLOT REGISTRAR (idx91), not a play leg.
   Only TWO `call [reg+0x2d8]` sites exe-wide: 49b1f0 tail @0x14049b97d + 0x1405b31a2
   (Lua-value dispatch, rcx=[rsi+8], rdx=rbx, r8d=r14d, r9=&name -- different contract). */

/* --- worker-D session643-651 (2026-12-10): [veh+0x1380..] holder-READER play path (NEW angle) ---
   Slot map (from 49b1f0 body, session644): stride 0x18 {name+0,len+8,holder+0x10}:
     name disps  [0x1380,0x1398,0x13b8,0x13d0,0x13e8,0x1400,0x1418,0x1430,0x1448,0x1460]  (slot1->2 gap 0x20, rest 0x18)
     holder disps[0x1390,0x13a8,0x13c8,0x13e0,0x13f8,0x1410,0x1428,0x1440,0x1458,0x1470]
   Session637's 951-site "[reg+0x1380..0x1478] reader" census is a displacement-regex artifact
   (replicated exactly session643): top owners 0x140531ec0 (r14+0x1450..1478 doubles) and
   0x14052ef40 (rsi+0x1458..1478 doubles) are physics/scene structs, 0 play-helper calls each;
   rsp/rbp stack-frame hits (0x140001da0 rsp+0x1380.., 0x140463280/6b20c0 rbp) likewise. NOT door readers.
   REAL door play legs (positional create 0x14028b2e0, r8 = veh slot entry):
     (a) vehicle 0x14049e850: slot0 [rdi+0x1380] @0x14049f19c/1ff, slot1 [rdi+0x1398] @0x14049f34a/389;
         gate bytes elem+0x7a/7b/7c (7c=played latch set @..f07e / cleared @..f24a).
     (b) game object 0x14085f6a0 case: selector byte[r12+0x1c]!=0 -> [r13+0xce770] @0x14085fb0d else
         [r13+0xce788]; game slots {name@+0xce770,len@+0xce778,holder@+0xce780} / {+0xce788,+0xce790,+0xce798}
         registered by 0x14084b0d0 @0x14084c4eb/@0x14084c5c6; also zeroed by 899650/89b2c0 (dtor-shaped).
   Crash slots 2..9: NO reader found (no play call with r8=&[veh+0x13b8..0x1470]; 0x1407f6c10's 15x
   289870 plays use library IDs {3,4,5,6,7,8} via [rsi+0x2120], rcx=[rsi+0x2120] -- NOT veh slots;
   0x1407f4420 @0x1407f53de [rdi+0x1398] is a BYTE flag (door-open state), not the slot name ptr).
   Do NOT re-census displacements 0x1380..0x1478 as door readers. */

/* session657 additions (dist-scale chain closed + menu embed + 5618d0 divs; base 0x140000000):
   - dist_scale2_131 (+0x131): LIVE. Writer `mov BYTE PTR [r13+0x1451],al @0x1405ec1ce`
     in 0x1405ebd20 (r13=rcx @0x1405ebd9f, sole caller mega 0x1407425a0 @0x1407462cb
     rcx=[r15] gameobj). Embed proven same-fn: lea [r13+0x1320] @0x1405ebe72 (+11 sites)
     => [r13+0x1451] == positional+0x131. Source: al = BYTE[veh+0x274] via guarded chain
     [r13+0xbb9f8](dword==4) -> [+0x90] -> [0] -> [+0x274] @0x1405ec1b1-c7, fallback 0.
     Supersedes the stale "candidate only / NOT verified" wording on dist_scale2_131 above
     (session53 TYPES block already recorded PROVEN; struct comment kept for history).
   - dist_scale1_130 (+0x130): DEAD-by-displacement. Writer copy in mega:
     movzx eax,[gameobj+0x4930] @0x1407467b2; mov [gameobj+0x1450],al @0x1407467b9
     (=positional+0x130 via embed +0x1320 @0x1407467c2) before 0x14028b5c0 @0x1407467c9.
     Whole-text [reg+0x4930] census (session657, session619_text.txt) = 4 lines: 2x rsp lea
     (unrelated frame), the read above, zero-write @0x1407d3e6c (editor exit). No set-1
     writer by displacement/immediate; computed-base setter not excluded (caveat stands).
     Ctor zero: word[blend+0x48]=0 @0x14028b18c (blend=positional+0xe8).
   - Menu positional embed: menu-wrapper+0xb9e08 (ctor 0x14028b0c0 called
     @0x140899620 lea rcx,[rdi+0xb9e08] in 0x140899440). Distinct from music-mgr ptr
     [menu+0xb9ee0]. Game embed: gameobj+0x1320.
   - 5618d0 ring divs @0x14056239f/@0x1405623ce: grow-floored via 0x1408e2260 @0x140562385
     (mod reloaded @0x14056238d before div; count-gated push). No new fix (fix #96 family).
   - 562a40 .pdata split (..0x140562a5f + 0x140562a5f..) is EH chunks of one fn
     (ret @0x140562d7f, SYMBOLS line270) -- 0x140562a5f is NOT an entry. */

/* session658-664 (2026-12-10): music-switch crash chain, fade consumer,
   veh+0x274 census, score-queue body. VA base 0x140000000.
   Extends (does not edit) earlier music/fade blocks. */

   - Music mgr (global 0x140d066c0, .data BSS: raw_end VA 0x140ce5e00 <
     block VA, so unwritten bytes are zero): +0x48 music_gain f32,
     +0x4c playing_id i32, +0x50 current-holder ptr (ref obj),
     +0x58 byte fade-pending flag (pad +0x59..+0x5b zero unless
     written -- no writer in 0x1402895e0 window; init zeroes
     byte[+0x58] @0x14028925f and qword[+0x5c] covering +0x5c/+0x60
     @0x14028924e), +0x5c/+0x60 i32 counters, +0x80 mood_applied,
     +0x84 mood_timer, +0xa0 mood_target. Playlist mm_string stride
     0x10 at +0x08 (ptr 0x140289716 / len at +0x10 0x1402896fa):
     id0 main@+0x08, id1 mood_low@+0x18, id2 mood_mid@+0x28,
     id3 mood_high@+0x38 (init @0x14028913b..239); id5 aliases
     +0x58 (ptr=qword[+0x58], len=[+0x60]) -- NOT a real entry.
   - Stream chan (0x58, audio_stream_channel): +0x40 fade_duration
     f32 (writer 0x140289640 switch / 0x1401ab738 create),
     +0x44 fade_gain f32 init 0 @0x1401ab743, +0x48 base_gain f32,
     +0x4c loop byte, +0x50 fade_state i32 (create=1 @0x1401ab658;
     aa310 dispatch @0x1401ab31d: 0=fade-in, 1=playing, 2=fade-out;
     stores in aa310..ab5e0 =2 x2 @0x1401ab3fb/453, =1 @0x1401ab47c
     + create -- NO state-0 writer in that range, reachability of
     fade-in arm unresolved), +0x54 fade-out-request byte (word
     cleared with +0x55 at create @0x1401ab65f; set by switch
     @0x14028964c), +0x55 alive byte (create=1 @0x1401ab76a;
     cleared at fade completion @0x1401ab39d/447) -- 289280 tests
     byte[chan+0x55]!=0 as channel-alive @0x1402892e5/353/412.
     Holder refcount at [holder+8]: mgr field and poolC slot hold
     independent refs (create link 0x1408d8c30 @0x1401ab66a; slot
     release 0x1401a9fd0 @0x1401ab3dc/442) -- releasing mgr ref
     (0x1408d8cf0) does NOT kill an in-progress fade.
   - veh+0x274 BYTE-width census COMPLETE (whole-text, session662):
     1 read @0x1405ec1c7 (ebd20 dist chain, session657) + 4 writes:
     ctor-zero @0x1404d32f9 (c_scene_object_character ctor),
     clear-r13b @0x14053de48 (beside [+0x28c]=0 @0x14053de5f),
     set-1 @0x140769d60 gated @0x140769d46-5e, clear-0
     @0x140769ffd gated @0x140769fe1-ff. 79 all-width hits /
     34 write-shaped are other structs -- do not re-census by
     displacement. Class/semantics per session59/60 blocks above.
   - Score-queue obj (0x30, vt 0x140b8eb88 @0x1401a738d):
     +0x08 candidate ptr, +0x10/+0x14/+0x18 dir triple f32,
     +0x1c/+0x20/+0x24 out triple f32, +0x28 stack byte.
     Producer 0x1401a7320 early-outs iff dir==(+0,+0,+0) exactly
     (session662 body; NaN allocates).

/* session666-668 (2026-12-10): fade-state-0 writer RESOLVED -- ab5e0 tail is
   the SOLE state-0 (fade-in) writer on the music path.
   - ab5e0 early [chan+0x50]=1 @0x1401ab658 (+ word[+0x54]=0 @0x1401ab65f)
     is provisional zero-init, overwritten by the tail decision on every
     path through create (no ret/jmp-out @0x1401ab658..@0x1401ab99d).
   - Tail gate: comiss arg68(xmm7=[rbp+0x68] @0x1401ab733),0
     @0x1401ab998; jbe @0x1401ab99b -> state=1 @0x1401ab9ba, level=1.0
     (0x3f800000) @0x1401ab9c7 = no-fade playing.
     Else (arg68>0): state=ebx @0x1401ab99d, level([chan+0x44])=ebx
     @0x1401ab9a6, [slot+4]=ebx @0x1401ab9a9, gain*0.0 @0x1401ab9b4 --
     ebx is xor-zero on BOTH entry paths (@0x1401ab952 null-chain ok-arm,
     @0x1401ab956 null-arm) with no ebx write in between, so state=0,
     level=0.0 = fade-in from silence (aa310 @0x1401ab44d ramps
     [chan+0x44]+=dt/[chan+0x40] to 1.0 -> state=1 @0x1401ab47c).
   - NaN arg68: comiss unordered (ZF=PF=CF=1) -> jbe taken -> no-fade
     state=1. -0.0: comiss equal (ZF=1) -> jbe taken -> no-fade.
   - Duration chain (all pefile-verified floats): 289280 xmm3 ->
     2895e0 xmm7 ([rsp+0x30] @0x14028973c) -> ac4f0 [rsp+0xe0]->[rsp+0x28]
     @0x1401ac5fd -> ab5e0 [rbp+0x68]=[chan+0x40] fade_duration
     @0x1401ab738. Values: 5.0 [0x140bb4960], 10.0 [0x140bb4ad4],
     15.0 [0x140bb4b24] (mood0/default id5 @0x140289542), 30.0
     [0x140bb4b98]; xorps 0.0 arms @0x140289451/525/535 = no-fade.
   - Uniqueness within the music create/update pair: whole-text
     [reg+0x50] imm stores outside aa310/ab5e0 (505 hits) are other
     structs/stack; inside aa310 the only [rdi+0x50] imm stores are
     =2 x2 @0x1401ab3fb/453 and =1 @0x1401ab47c; the only reg-store
     [rcx+0x50],ebx in either fn is @0x1401ab99d. Creator census is
     single-chain: ab5e0 <- ac4f0 @0x1401ac61d <- 2895e0 @0x14028975f
     <- 289280 x3. Supersedes the session658-664 TYPES note
     "NO state-0 writer in that range, reachability unresolved" --
     fade-in IS live for every positive-duration mood switch.
   - Note: [chan+0x40] is BOTH fade-in divisor (state0 @0x1401ab460)
     and fade-out duration (state2 @0x1401ab33e, rewritten by switch
     @0x140289640). A chan created with dur D fades in over D, holds,
     then fades out over the switch-written dur (independent).
*/

/* session673-675 (2026-12-10): 0x140930a70 easing/spring interpolator --
   whole logical body pinned from D lane (audio call-site only).
   - Logical fn 0x140930a70..ret @0x1409313c5 (jump table @0x1409313c8,
     6 entries 0..5 pefile-verified -> 0x140930ac3/0x140930deb/
     0x140930f0d/0x140930fbc/0x140931287/0x14093115a). .pdata row
     0x140930ffa is a FRAGMENT head (frags 930ffa/931050/931073/
     9310b4); do NOT cite the 1418b .pdata size as extent.
   - Signature (from 4 identical caller windows): rcx=ctx obj,
     xmm1=t (elapsed), r8=&base float, r9=&delta float,
     [rsp+0x20]=target float (audio: wrapper [rcx+0x1c]),
     [rsp+0x28]=mode dword, [rsp+0x30]=kind dword. Returns interpolated
     float in xmm0. Mode dispatch: [rsp+0x88] (caller's [rsp+0x28]
     slot after sub 0x50+push = mode) test/je linear @0x14093139c;
     else [rsp+0x90] (kind) cmp 5 ja -> per-kind polynomial/trig arms.
   - Whole-text callers = 4: @0x14034f4c1 (0x14034df80),
     @0x1404ce8fa (0x1404ce646), @0x1404da892 (0x1404d8b50),
     @0x1408d281b (audio smoother 0x1408d27c0 @ mgr+0x18). The "57
     callers" in session620 prose belongs to 8d27c0, NOT 930a70.
   - Audio leg arm NOT pinned (honest bound): a610 tail writes
     NEITHER [mgr+0x20]=mode NOR [mgr+0x24]=kind (session675 grep;
     writes only +0x28/+0x30/+0x38/+0x3c) -- both are init-fixed
     constants forwarded verbatim by wrapper 8d27c0. mode==0 =>
     linear @93139c; mode!=0 + kind<=5 => table arms (pow/sin/cos
     possible); kind>5 => ja @931287 poly-subdispatch. Do NOT claim
     kind==1-linear or trig-unreachable from audio without the
     init writer.
   - Divss: 20 total, 0 integer div. 11 floored by maxss against 1.0
     [0x140bb434c] (t/dur clamped >=1.0); 9 raw divss-by-[rsp+0x80]
     (duration stack arg). Owner-lane generic -- NO fix #96 number.
   - NEXT fn 0x1409313e0 is a near-clone (identical prologue @9313e6-ea,
     1154b row) -- separate logical fn, NOT dumped, do not merge.
   - Helper 0x14093cf20 (poly arm @9312aa/310/345/35e) has NO .pdata
     row (gap 93cf11..93cff0) and exactly 4 callers, all inside
     930a70's kind-4 arm -- deliberately NOT symbolled here.
*/

/* ===== session677-684 (2026-12-10): positional blend smoother init -- #281 discharge ===== */
/* Blend subobject at positional_mgr+0xe8; smoother object = blend+0x18 (a610 lea rcx,[r14+0x18] @0x14028a8c8).
   Offsets below are BLEND-relative unless marked smoother-relative (smoother = blend+0x18). */
struct c_math_blend_value_float_smoother_map_D { /* smoother-relative (rcx of 8d27c0/930a70) */
  /* +0x00 */ void *rcx_obj;          /* unused by wrapper except passthrough */
  /* +0x08 */ int32_t mode;           /* = blend+0x20; ctor 0 (qword @28b15f); 930a70 [rsp+0x88] */
  /* +0x0c */ int32_t kind;           /* = blend+0x24; ctor 0 (high dword of same qword); 930a70 [rsp+0x90] */
  /* +0x10 */ float target;           /* = blend+0x28; ctor 1.0f @28b163; a610 tail @a8f4 */
  /* +0x14 */ float current_out;      /* = blend+0x2c; ctor 1.0f (qword @28b17c low); wrapper writes @2820/2842 */
  /* +0x18 */ float elapsed;          /* = blend+0x30; ctor 0; a610 zeroes @a8f0; wrapper +=dt @2825-2d */
  /* +0x1c */ float duration;         /* = blend+0x34; ctor 10.0f @28b16a; 930a70 [rsp+0x80] divisor */
  /* +0x20 */ float base;             /* = blend+0x38; ctor 1.0f @28b184; a610 @a900; wrapper r9? see 930a70 args */
  /* +0x24 */ float delta;            /* = blend+0x3c; ctor 0.0 (qword @28b184 high); a610 @a90a; 930a70 [r9] */
};
/* Positional ctor 0x14028b0c0 blend pins: [blend+0x18]=vt 0x140b9fbd8 @28b15b; QWORD[blend+0x20]=0 @28b15f
   (mode=kind=0); [blend+0x28]=1.0f; [blend+0x34]=10.0f; [blend+0x40]=0x3fd9999a; BYTE[blend+0x44]=2;
   QWORD[blend+0x2c]=1.0f; QWORD[blend+0x38]=1.0f; WORD[blend+0x48]=0. NOTE: [mgr+0x20] channel count
   (b5c0 r14=pos) is a DIFFERENT field from [blend+0x20] smoother mode (a610 r14=blend). */
/* Generic setter 0x1408d28b0 (NO .pdata row; soler caller 0x1406c1a04 owner 0x1406be1b0, r9d=0):
   [rcx+8]=r9d(mode), [rcx+0xc]=[rsp+0x28](kind, caller stack14 unpinned), [rcx+0x20]=[rdx],
   [rcx+0x1c]=xmm2, [rcx+0x28]=0x3fd9999a, BYTE[+0x2c]=2, [+0x18]=0, [+0x24]=0.0.
   NOT used by positional mgr (inline ctor instead). Do NOT symbol as function entry. */
/* 930a70 dispatch order: mode=[rsp+0x88] test @930a95 je linear @93139c BEFORE kind cmp @930aa6;
   positional instance mode=0 => linear leg always: xmm4 = t*[r9]/duration(10.0)+[rbx]. */

/* ===== session686-691 (2026-12-10): aa310 ring-mod div census + refill divisor latch ===== */
/* aa310 (0x1401aa310..0x1401ab5d7) divides by ring caps using edx remainder as index.
   Pool mgr (rsi=rcx): +0x100 arr ptr, +0x108 MOD (divisor), +0x10c base, +0x110 count.
   Count>0 tested at every loop head (r15d=[rcx+0x110] @aa360 test/je, @aa50d, @aa674 cmp1,
   @aa724) BEFORE any [rsi+0x108]/r10d/r11d div -- pool divs are count-guarded.
   No store-shaped [reg+0x108] writer in audio ranges (session690 census).
   Chan (rdi, stream chan 0x58 from ab5e0): +0x8 cap, +0xc base, +0x10 count,
   +0x20 arr, +0x28 refill MOD, +0x2c refill base, +0x30 advance MOD/count,
   +0x38 refill cursor, +0x4c loop byte (create arg78 @ab761), +0x55 alive.
   Grow helper 0x1408e14a0(rcx=obj, edx=newcap): cmp edx,[obj+0x8] je ret; test edx,edx
   je free-path (cap=0); else realloc+copy, [obj+0x8]=esi @8e1579. Callers floor newcap
   at 0x20 (aa310 @ab21f cmovb, ab5e0 @ab7cd) -- post-grow cap>=0x20>0 so div safe.
   LATCH (#283 verify-first): [chan+0x28]/[chan+0x30] are zeroed at create
   (ab5e0 [rcx]=0/[rcx+0x8]=0 rcx=chan+0x20 @ab641-650 covers +0x28/+0x30; alloc
   0x14095ca68 is plain malloc, no zeroing) and have NO writer in aa310/ab5e0.
   Refill divides by them @ab16b/b1c9 (+0x28) and @ab143/b1b1 (+0x30, loop-byte arm
   only) gated only by play-state poll @af60..afc2, not divisor test. Producer is
   likely the a9e40 grow family ([rdi+0x28]=counter @a9e50/68/9e) -- NOT traced
   here; do not claim reachable-unzeroed or safe without that trace.
   Holder sub-ring divisors [r8+0x8]@aaa0a, [r8+0x20]@aa842/aa94f, [r11+0x20]@aa7e6
   have no local test; reached only via live-holder derefs -- invariant-owned. */

/* ===== session693-694 (2026-12-10): refill divisor writer reconciliation (#284) ===== */
/* Stream chan (0x58, ab5e0) tile vec at chan+0x20: {+0 arr, +0x8 CAP (=chan+0x28),
   +0xc base, +0x10 COUNT (=chan+0x30)}. Sole cap writer: 9596f0 push grows via
   8e1930 BEFORE count++ (edx=max(2cap,0x20) @95982e-3c, count++ @959848-4a);
   8e1930 body to ret @8e1a3d stores [hdr+8]=esi @8e1a18 (zero-arm @8e1a34) --
   .pdata row 0x8e1930..0x8e1945 is a FRAGMENT, do not cite row extent.
   Count is push-only: 0 decrement stores in aa310/ab5e0/9596f0-read-arm.
   Create zeroes vec (@ab649/64c/650), load al ignored (nop @ab714; 93c5c0
   returns 1 even on no-tiles @93c6e3) -> empty load leaves cap=count=0 ->
   unconditional div @ab833 #DEs (fix #43 load-bearing). Live channels always
   have cap>=0x20, count>0: refill divs @ab16b/ab1c9 (+0x28) and @ab143/ab1b1
   (+0x30) are create-or-die safe; do NOT add aa310 guards (#283 -> #284).
   DISAMBIGUATION: [rdi+0x28] stores @a9e50/68/9e live inside poolB update
   0x1401a9c40 (no entry at a9e40; call census 0) on the poolB channel object
   (played-frames cursor vs [rax+0x4] @a9e7c) -- NOT the stream chan. Same
   displacement, different base/struct; do not merge in future greps.
   RESIDUE (verify-first, no fix minted): poolC gate @af79 rdi=0 fallthrough
   on null holder; refill reads [rdi+0x2c] after @afc2 jle -- reachability
   (active slot + null holder) unproven, invariant suggests unreachable. */

/* ===== session696-697 (2026-12-10): poolC null-holder lifecycle (#285) ===== */
/* Pool slot (0x28, ctor 0x1408eca00 C / 0x1408ec9c0 D / 0x1408ecbb0 B):
   +0x00 u32 source_id, +0x04 float gain_cached=1.0, +0x08 buffer_holder*,
   +0x10 pool_backptr, +0x18 stream_holder*, +0x20 u8 active.
   aa310 gate base r15=mgr420+0x8: [r15+0x18]=stream_holder, [r15+0x20]=active.
   Creator ab5e0 publishes active=1 @0x1401ab8f0 BEFORE stream link
   0x1408d8b90(&slot+0x18) @ab908 (+ backlink @ab915); buffer-holder link
   ecde0(&slot+8) @ab8b9 precedes both. Release order is active=0 first
   (@ab3c7/@ab42d/@ab511/@ab581, 8d8b30) then a9fd0 nulls [slot+0x18].
   Gate null fallthrough rdi=0 @af79 faults at [rdi+0x10] @afe9 /
   [rdi+0x38] @ab15f before any refill div. Single-thread unreachable;
   game worker (8496c0 tick -> 84cc80 @84975f) vs main tick (ac120
   releases @ac197 before aa310) makes it a latent cross-thread race.
   Fix candidate #285 (rides #43): move @ab8f0 after @ab915, or skip
   slot on rdi==0 at gate. Do not merge +0x8/+0x18 holder fields. */

/* session701 (2026-12-10): ALC thread-affinity pin (NEW angle, fixes #286).
   OpenAL64.dll SHA 7d477990da8e03afc7ab0058b65f5ac686a00ff3f89c30b5029469f280f3147c
   (OpenAL Soft, ImageBase 0x180000000, 167 exports). Game imports 32 fns only:
   NO alcGetCurrentContext / alcProcessContext / alcSuspendContext.
   alcMakeContextCurrent RVA 0x1cda0; success tail @0x18001ce65 xchg's the
   global default [0x18012b548] AND writes TLS [gs:0x58+idx*8+0x10].
   alcGetCurrentContext RVA 0x1d310: TLS slot else global default 0x18012b548.
   alGetError RVA 0xb540: null TLS+default -> returns 0xa004 (AL_INVALID_OPERATION);
   else xchg [ctx+0xe8] error state. alSourcePlay RVA 0x184f0 (same GetContext stub).
   Game side: exactly 2 alcMakeContextCurrent sites -- init @0x1401abcbc
   (ctx=[mgr+8]) and shutdown NULL @0x1401ac0a0. Context made current ONLY on
   the init (main/app-ctor) thread. Worker thread (update_thread tick 0x1408496c0,
   started via 0x14017ccc0 on app+0xce1a0) has empty TLS -> falls back to the
   global default = same ctx object, mutated cross-thread with no game lock held
   (ac4f0 drops [mgr+0x580] @0x1401ac577 before ab5e0; ac120 drops @0x1401ac197
   before aa310). Shutdown NULL clears TLS+default on the shutdown thread;
   worker al* thereafter fail 0xa004. Fix #286 (verify-first): per-thread
   alcMakeContextCurrent([mgr+8]) at worker-thread entry (0x14017ce20 slot1 /
   8496c0 head) + clear at exit, or move music create leg to the main-tick
   dispatch only (84d4af gate already exists). Do NOT claim silent no-op:
   fallback hits the correct ctx; the defect is unsynchronized cross-thread
   mutation + invisible errors (124 alGetError results discarded). */

/* ===== session702-704 (2026-12-10): shutdown join-order trace (closes session701 finding 5 / fix #286(b)) ===== */
/* WinMain exit order (raw session702/704): flag loop exit @89c395 ->
   277eb0(save) @89c3a0 -> 89c5b0 @89c3a9 (89cc00 @89c5dd: slot+0x18/+0x20
   dispatch on held [9a20]/[9a30] BEFORE slot0 deletes; game vt slots ARE
   the joins iff ptr is game) -> tail-jmp abf80 @89c61a (MakeCurrent(NULL)
   @ac0a0) -> 89c480 @89c3b3 -> jmp 89c500 @89c4ac -> 89c505 head @89c505
   -> jmp bea60 @89c56a (bc010 @bea75, bbf60 @bea82). Early-exit jne @89c31b
   (89c690 al!=0) SKIPS 89c5b0: abf80 + bbf60 skipped, 89ce60 slot0-deletes
   all five held ptrs (join iff game ptr present -- mode/[9a50]=4 ctor
   value from 89c3d0 @89c450, arms 3/4 via 8e08d0 @8e0d1c/c58).
   Join primitives: 17cd90 sets [obj+0x70]=1 @17cde1 (trampoline 17ce20
   polls @17ce89) then jmp 17ca90 (WaitForSingleObjectEx via 963f70 @cab8;
   null/self traps). Slot0 (89b260->89b2c0) joins NOTHING (session703
   full-body scan: lea-only refs); its ce1a0 leg 17cc60 @89b5e2 traps
   (int3) on live HANDLE. [331] writers (session703): =1 ONLY in
   84e0f0 start @84e284 (+0xce1a0 thread start tail-jmp 17ccc0 @e29f);
   =0 in 84c850 slot3 @c88a + 84df30 wrapper @df5f (both after 17cd90).
   84df30 has NO [331] test itself (unconditional 17cd90 @df53) -- all 4
   callers gate (@cbe0 slot4/@d70a sim-switch/@e300 rotate/@e4f1 render).
   Fix #286(b) CLOSE: where the game object actually lives in the held
   slots, the worker is joined before MakeCurrent(NULL); 286(i)/(ii)
   standalone premise unchanged (worker still un-ctx'd during normal
   operation) -- do NOT re-open the exit-order question. */

/* ===== session706 (2026-12-10): game-worker 16ms throttle spin priced (fix #288) ===== */
/* Worker loop: trampoline 17ce20 (slot0 17cb00 init @17ce36, slot0 call
   [rax] @17ce41, loop lock[+0x20] 95e8d0 @17ce60 / poll [+0x70] @17ce89 /
   unlock / slot1 [rax+8] @17ce9d / relock @17ceb7 / jmp @17cec0; exit
   jmp [rax+0x10] @17cedf) -> slot1 8496c0: t0=174e40 @8496d5 (esi),
   tickmain 84cc80 @84975f, done++ @849780 serving, SPIN @8497a1-ab:
   call 174e40; sub esi; cmp 0x10; jb self -- no pause/Sleep/yield,
   whole-text pause=0 (session706). 174e40 fast: 174d60 @174ea6 +
   mul 0x431bde82d7b634db shr 0x12 @174eae-b4 - base [cff628] @174eb8.
   174d60: QPC IAT a97078 @174dbd, freq IAT a972d8 @174d9a cached
   [d1ee40], ticks/freq * [bb4b70]=1e9, 2^63 guard [bb4ca0], cvtt @174e2b.
   Contrast (session706): spin @23d422 (fn 23d320) sleeps 10ms/iter
   (Sleep IAT a971b8 @23d41c, ecx=0xa) + 5000ms deadline lea [rax+0x1388]
   @23d3ff; app tick deadline 8e0987/8e0e54 uses jae/jb exits around
   1bbc00 polls (not a naked spin). Sleep census=11 sites whole-text.
   17ce10 Sleep(1) thunk (ecx=1; jmp [a971b8] @17ce15) has NO .pdata
   row -- deliberately NOT symbolled; the worker spin never calls it.
   Spawner 17ccc0 census=2 calls + 1 tail-jmp 84e29f (game); other
   starts @23e9df (@23e9dc other-thread obj) / @2bd672 (rsi+0x7f920).
   Affected: any [331]==1 game session burns one full core in the spin
   windows between ticks (all the time not inside 84cc80/ac120). */

/* session708 (2026-12-10 08:52 UTC): OpenAL device-open failure path.
   audio_device_manager (c_application+0x2c8):
     +0x00 ALCdevice* device     -- alcOpenDevice result, stored @0x1401abc7f UNTESTED
     +0x08 ALCcontext* context   -- alcCreateContext result, stored @0x1401abcae UNTESTED
   Failure chain (static, raw session708_out.txt): NULL device ->
   alcCreateContext(NULL) -> NULL ctx (err 0xa001 dll-side) -> MakeCurrent(NULL)
   ret TRUE no-op -> GetIntegerv discarded -> 31x alGenSources + 3 effects + 1 filter
   all no-ctx no-ops (ids stay 0/unwritten) -> pools publish active slots anyway.
   Consequence shapes recorded (not claimed live-visible):
     - pool play sites use [slot+0] == 0 unchecked (alSourceStop @0x1401ac3d9 etc.)
     - teardown 0x1401abf80 passes NULL ctx/dev to alcDestroyContext @0x1401ac0aa /
       alcCloseDevice @0x1401ac0b3 untested (dll returns FALSE, error discarded)
     - no device-failed flag exists anywhere in the manager (0x620 fields all written)
   App-init wrapper 0x1401bd750: calls abbd0 @0x1401bd790, RETURNS al=1 ONLY on the platform-failure arm (mov al,1 @0x1401bdc49 reached
   solely via je @0x1401bd79c when 0x14008e5f0==0); success arm zeroes al @0x1401bdb11
   and jmps past it. WinMain @0x14089c314-31b early-exit therefore fires on platform
   failure only, never on audio-open failure (abbd0 return never tested).
   REJECTED-line corrections appended: 0x1405f5c40 (true entry; 0x1405f5c54 was
   inside), 0x14085f6a0 (true entry; 0x14086063c case175 inside), 0x14050aae0
   (true entry; 0x14050afbd chunk inside). */

/* --- session709: thread tick throttle shapes (3-way census, closes session706 optional) ---
   All three 17ccc0-threads share trampoline 0x14017ce20 (lock [obj+0x20], poll
   stop byte [obj+0x70] @0x14017ce89, slot1 call [rax+8] @0x14017ce9d). Their slot1
   throttles DIFFER (per-tick body census, session709_out.txt):
     game    slot1 0x1408496c0 (vt 0x140b581b8): NAKED busy-spin 16ms floor (174e40
             seed @0x1408496d5 + spin @0x1408497a1-ab; Sleep=0). ONE CORE BURNED. #288.
     other   slot1 0x14018c650 (vt 0x140ba2e90, ctor 0x14023e580 final vptr @0x14023e606):
             Sleep(1) tail EVERY iteration: time seed 174e40 @0x14018c66a -> work
             0x14018c370 @0x14018c677 -> ring drains -> ecx=1 @0x14018ca6a -> jmp
             [Sleep IAT 0x140a971b8] @0x14018ca86. Census 174e40=1, Sleep=1.
     subobj  slot1 0x1402ba880 (vt 0x140b65cd0, ctor 0x1402ba3f0 final vptr @0x1402ba459,
             object at parent+0x7f920): BLOCKING condvar wait 0x14095ec38 on [self+0x341d8]
             looped while [self+0x88]==0 @0x1402ba8fa-906 -> audio legs -> publish memcpy
             0x73870=473200B [self+0x28170]<-[self+0x28168] @0x1402ba95c-96c -> [self+0x88]=1
             @0x1402ba978 -> tail-jmp unlock 0x14095e8f4 @0x1402ba9c7. Census 0/0.
   Base thread class vt 0x140b115d8 slot1 = 0x14017ce10 Sleep(1) thunk (no .pdata row,
   NOT symbolled) -- the siblings' defaults are sleep/block; the game spin is the outlier.
   Whole-text Sleep census now 14 (11 call + 3 jmp incl. 17ce10/18ca86/17ca80-thunk region).
   Fix #288 scope: game tick ONLY. Subobj per-wake copy (473200B) is owner-lane (audio publish).
*/

/* --- session711: subobj thread (vt 0x140b65cd0, @ parent+0x7f920) semantics ---
   slot0 0x1402ba640 INIT (trampoline @0x14017ce41, once before loop):
     GetCurrentThread IAT a971d8 @ba649 -> SetThreadPriority(1) IAT a97140 @ba657;
     5x alloc-obj 0x1401658f0 (0xd0 bytes) -> [+0x280a0..+0x280c0 step 8] @ba65d..68d;
     6x alloc-buf 0x1409b6adc(0x8000=32KB) -> [+0x280e0..+0x28160 step 0x20] @ba6a3..6fb.
   slot2 0x1402ba710 TEARDOWN (trampoline tail-jmp [rax+0x10] @17cedf):
     5x guarded vcall [ptr+0xb0] @ba728..77c on [+0x280a0..+0x280c0];
     6x free 0x1409b6ac0 @ba789..7b9 + tail-jmp @ba7be. Exact inverse.
   slot1 tick 0x1402ba880 (see session709) -- producer/trigger chain (session711):
     producer 0x1402ba7d0 (sole caller 2bd5a0 @bd693, once at parent start):
       lock [self+0x34180] 95e8d0 @ba80b; [self+0x8c]=xmm1 @ba830;
       [self+0x34270]=rsi(player) @ba838; [self+0x88]=0 @ba83f;
       signal cv [self+0x341d8] 95ebc4 @ba84c; unlock-tail 95e8f4 @ba869.
     steady state: parent 0x1402befe0 waits [parent+0x7f9a8] (==subobj +0x88)
       on cv [parent+0xb3b48] 95ec38 @bf05a -- re-signals via 2ba7d0 per frame.
     ctor 0x1402ba3f0 pre-signals: [self+0x88]=1 @ba463 (first tick skips wait).
     consumer wake: tick signals [self+0x34228] 95ebc4 @ba986 after publish.
   workfn 0x1402babe0 (6.6KB, sole caller tick @ba937, xmm1=[self+0x8c]):
     HRTF-style DSP: [rbx+0x28168] src-ptr reads (10+ sites), [rbx+0x3417c]=9.8f,
     [rbx+0x98]=250.0f; writes [+0x1809c/+0x2009c] fields + 6 buffers; guarded
     sqrt/div; gates cmp [self+0x28178],0 @bb964/bbd98. ZERO lock/memcpy/alloc.
   helper 0x1402ba9e0 (no .pdata): zero-fill of [player+off..] via [self+0x34270]
     indexing (0x30-count unrolled loop @ba9f0..babd2); called ctor @ba624 + workfn.
   parent start 0x1402bd5a0: starts 17ccc0 @bd672 then pre-signals 2ba7d0 @bd693
     (xmm1=cvtsi2ss([parent+0x7f8b4]), r8=[parent+0x6000]); tail-jmp 2bec70.
   parent teardown 0x1402bc8a0: [0x7f990]=1 (stop), [0x7f9a8]=0 (clear flag),
     signal [0x7f9f8] @bc964, join 17ca90 @bc979. Guarded by [0xb3bb8].
   Publish buffer 0x73870 = 473200 B (~0x8000 x ~14.5 floats -- 5 device blocks);
   lazy-alloc'd once by tick @ba948-955, memcpy @ba96c. Flags: [+0x28178]=ready,
   [+0x88]=has-work (0=idle/waiting, 1=ready). No D-lane fix minted (owner-lane).
*/

/* --- session713: holoaudio producer handshake (2bec70/2befe0/2ba7d0 tail-jmp) ---
   The tick condvar handshake is now byte-closed at both ends (session713_out.txt):
     volumes fn (4 callers, r8d=counter+1 @5ece33/@5f69b9/@820127/@88a002)
       -> 0x1402bec70 wind-tick update (.pdata ..befd6, 870B): state machine over
          [+0xb3bc4/c8/d0/d4/dc] + [+0xb43e0] (gain 0.009, step 0.000556f);
          calls 2befe0 @bee36; stores [+0x7f8b4]=r8d @bee3b;
          invalidates [+0xc030..c01c] via 2bd350 @bef7e when pos drift @bef33-57;
          TAIL-JMP -> 0x1402ba7d0 (jmp @befd1; xmm1=counter/60.0, divss [bb4be8]=60.0 @befaa)
       -> 2befe0 field-build (.pdata ..bf4d1, 1265B): sole caller 2bec70 @bee36.
          FIRST waits [parent+0x7f9a8]==1 under [parent+0xb3aa0] lock, on cv
          [parent+0xb3b48] (95ec38 @bf05a) -- == subobj+0x34228 (tick signals @ba986):
          the ['tick published'] poll, NOT a negative/spurious wait.
          Then: [+0xc030] install (pmov @bf070-82); 6-level table copy @bf089-b4b2
          (esi 0x41,0x21,0x11,0x9,0x5,3; reads [rdx+rdi+0xc038/40/48] doubles,
          writes f32 tmp; alloc 9b6adc @bf0f1 oct>0 only); node swap 0x28
          (95ca68 @bf415; vt 0x140b6abe8 @bf437) + ring push 8f4750 @bf476
          (ring [rsp+0xc8]; push head: grow 8e2260 @f477d, div %mod @f4797).
          Census whole: 8 calls, 0 memcpy, 0 jmps, 1 int3 tail (lock-fail path @bf4c9).
     2ba7d0 (tail-jmp OR direct call): lock [+0x34180]; [+0x8c]=xmm1;
       [+0x34270]=r8 ([parent+0x6000] or parent when [+0xc030]!=parent);
       [+0x88]=0; signal cv [+0x341d8] (95ebc4 @ba84c); unlock tail.
   Parent-rel == subobj-rel (subobj @ parent+0x7f920):
     [+0xb3aa0]=sub+0x34180 (mutex), [+0xb3af8]=sub+0x341d8 (tick cv),
     [+0xb3b48]=sub+0x34228 (consumer cv), [+0x7f9a8]=sub+0x88 (ready flag),
     [+0x7f920+0x8c]=[parent+0x7f9ac] (time) -- parent never writes +0x7f9ac whole-text.
   Teardown mirror (2bc8a0): stop [+0x7f990]=1, clear [+0x7f9a8]=0,
     signal [+0xb3af8] @bc95d (wakes TICK, not producer -- producer wakes via
     the consumer cv), join, then 2bf560 dtor (sole caller @bc9a4):
     cv dtor 95ebdc x2 ([+0x34220] @bf588, [+0x341d0] @bf5a1) + mutex dtor
     95e88c ([+0x34180] @bf5b8) + tail-jmp 17cc60.
   Lifecycle: ctor 2ba3f0 -> slot0 2ba640 -> tick 2ba880 -> slot2 2ba710 -> dtor 2bf560.
   CONFLICTS 778/779 (B/I wind names vs D holoaudio names): field reads are ALL
   wind [+0xb3b..]/[+0xc0xx] -- both framings true; owner-lane B arbitrates name,
   D evidence (handshake + tail-jmp + 6-level copy) stands either way.
   Fix #292 = documentation only (no code change). No new perf/bug claim:
   the 2befe0 wait is the correct consumer-wake poll; per-update cost is the
   table copy (bounded, owner-lane holoaudio) -- rate remains live-optional.
*/

/* session721 (2026-12-10): VORBIS TRIAD RETURN CONTRACTS (sessions 715-720 scratch, re-verified).
   c66a0 audio_vorbis_packet_info: .pdata 5 chunks 0x1400c66a0..0x1400c68a7; boolean
     (0 @0x1400c6770/677e + err0x23 @0x1400c6825/682f, 1 @0x1400c688f/68a6); head
     [stream+0x764]=0 @0x1400c66bb, gate [stream+0x98]!=0 -> fail @0x1400c66c2.
   c68b0 audio_vorbis_window_overlap: .pdata 0x1400c68b0..0x1400c743c; boolean, sole
     ret @0x1400c742f (1 @0x1400c7400; 0 err0x15 @0x1400c6f67/6f71 jmp 0x1400c7405).
   c7440 audio_vorbis_overlap_add: .pdata 5 chunks ..0x1400c7723; SAMPLE DELTA
     (0 @0x1400c76f2/76fe; delta=r10d-ebp @0x1400c7715/7722, [stream+0x70c]+=delta).
   c7730 audio_vorbis_channel_info: .pdata ..0x1400c77e7; short-circuit c66a0->c68b0->c7440,
     returns c68b0-boolean (c7440 discarded @0x1400c77d5 -- prime semantics, correct).
   ca400 keeps c7440 delta: r11d @0x1400ca4c9, [stream+0x768]=r11d+r10d @0x1400ca4fd.
   cb460 ignores c7730 ret @0x1400cb565 (reads [stream+4]/[stream+0] @0x1400cb56a/57c);
     sole writers of stream+0 (rate) / stream+4 (channels) = c7940 @0x1400c7c51 / @0x1400c7c2a.
     [rcx] movss stores in c68b0/c7440 = PCM buffers via [stream+0x378] tables, NOT fields.
   Call censuses: c66a0/c68b0/c7440 n=2 (c7730+ca400), c7730 n=1 (cb460). Fix #293 hygiene. */

/* ===== session722 voice upload/gain whole-body byte-pin (2026-12-10) =====
   .pdata (pefile-verified): aa090 0x1401aa090..0x1401aa174 (228b, ret aa173),
   aa1b0 74b (ret aa1f5), aa200/23f6b0/23f780/85f6a0 verified; aa070/aa180/23f660 have NO .pdata rows (tiny leaf fns, int3-pad entries).
   aa090 ring push (_ring@+0x00 of voice chan): header {base+0, mod+8, base_idx+0xc,
   count+0x10}; grow max(2*mod,0x20) via 0x1408e2260 when count==mod BEFORE push
   (aa0e1-106); idx = ((base_idx-1)+count') % mod via div (aa10f-118);
   NO eviction/release of overwritten cell (ring grows unbounded per voice chan;
   consumer-pop side is aa310-family cleanup, census session722).
   aa1b0: [slot+4]=gain raw; alSourcef value = gain * *pool_float(slot+0x10 ptr);
   pool-float deref has no null test (session286 note stands).
   Voice packet chain (mega 0x14085f6a0, sole cnts): DecompressVoice thunk slot+0x58
   @fd5b (ret 4 loop @fd63, 0 ok, else drop @86016f) -> player find 0x14023f660
   (ring walk div by [+0x1e0] @f680, id word cmp [+0x80]) -> chan+0x78 field r14 ->
   DSP-A @fe80: per-sample shl2+sat0x7fff linear x4 (test r10d=0xfffffffe, edx=len);
   optional DSP-B freq block @fecb (divss xmm14, clamp [bb4b24]) ->
   aa1b0 gain=[c+0x74]*[c+0x64] @600a9 -> aa090(size=[rbp-0x40], rate=[ev+0x30]) @600cb
   -> pos add [chan+0x58/5c/60] @600d6 -> aa180 @6011c -> [chan+0x50]=[ev+0x38] @60138
   -> aa070(byte=[ev+0x4c], xmm2=[ev+0x48]) @6014d -> PCM free 0x140174fb0 @6015b.
   aa200 chan ctor: [chan+0x50]=0x41700000 qword (15000.0f) @aa267 -- prior
   "15.0f" gloss CORRECTED (0x41700000 = 15000.0f as f32). */

/* ===== session723 aa310 consumer-pop (voice packet ring -> poolD queue) (2026-12-10) =====
   .pdata (pefile-verified): aa310 0x1401aa310..0x1401ab5d7; 8d2320 ..0x1408d23a5;
   8d8d70 ..0x1408d8dfa; 8d8ad0/a9a10/a9fd0/8eca40/8e2260/8e14a0 re-verified.
   Voice chan (0x70): ring@+0x00 {arr+0,mod+8,base+0xc,count+0x10} packet cells
   (8B {holder*}), ring@+0x18 {arr+0x18,mod+0x20,base+0x24,count+0x28} PCM cells,
   [+0x30] poolD slot* (0=unbound), [+0x50] 15000.0f seed (ctor) / ev+0x38,
   [+0x54] sort key. Retirement (kind [hash cell+8]==1 @aa3a0): drain both rings
   via a9a10 (deleting release) THEN 8d8d70 destroy (loop+cells free8) -- double-walk.
   Sort key: bytes=sum(wrap+0xc over ring@+0x00); <=0x1000 && slot==0 -> key=0 skip;
   else key=clamp([+0x50]/sqrt(dist2 to listener float3 [arg2 refs], neg sqrt->9db3e4 @aa617),0,1) @aa621-657.
   Queue: slot!=0: AL_BUFFER poll @aa7a5 vs ring2 head id @aa7ee-f8; mismatch ->
   Unqueue(1) @aa811 + a9a10 tail @aa84e + ring2 pop-front inline (@aa896 d9470+free8,
   base @aa8c1, count-- @aa8c4, empty-free @aa8d3, shrink e2260 @aa8f6). slot==0:
   drain ring2 a9a10 @aa95b + destroy @aa9a0; if bytes>0x1000 grab poolD slot
   (scan active [mgr+0x80+idx*0x28] @aac30, same-id [[slot+0x18]] @aac46, else slot0;
   stop @aac71, ecde0 assign @aac88, active @aac8d, [chan+0x30]=slot @aac99-cuaca via eca40 @aacba + [chan+0x30]=slot @aacc6)
   then queue head buf: 8d2320 pop ring@+0x00 @aad67 -> push ring@+0x18 @aad6f (grow e2260 @aad90),
   LOOPING=0 @aad01->aad08, QueueBuffers @aad39, RELATIVE=1 @aade2, POSITION @aae39,
   MAX=[+0x50] @aae77, REF=[+0x50]*0.2 [0x140bb3ff0]=0.2f @aae83-91 (3000 for seed),
   ROLLOFF=1.0 @aaea8, Play @aaed9. slot!=0 top-4 leg queues same way @aaa52/aab13.
   Refill leg unchanged (session692/693): BYTE_OFFSET @aaf8e, PROCESSED @aafb1,
   Unqueue @aafda, advance vs 0x1aeaa0=1764000 bytes (882000 frames mono16) @ab176,
   history evict @ab060, load a9940 @ab2b5, queue @ab2f0. */

/* ---- session724: poolD slot layout + [chan+0x30] lifecycle (worker-D) ----
   poolD slot (mgr420-relative, stride 0x28, base mgr+0x60):
     +0x00 uint32 id (alSource id dword; [slot] read at Stop/BUFFER/Play sites)
     +0x08 holder* buffer holder (ecde0 target @aac88; scanB compares [slot+8] value)
     +0x18 holder* playback holder {chan*, refcount} (eca40 target @aacba; sever chain head)
     +0x20 uint8 active (scanA @aac30, detach tails @ab540, 8d8ad0 [rbx] with rbx=slot+0x20)
   8d8ad0(rcx=mgr+0x58, rdx=target slot base): single-slot targeted: match rdi==rdx,
     active!=0 -> Stop+BUFFER=0+active=0+[[[slot+0x18]]+0x30]=0; inactive/null-holder -> advance (no sever).
   Grab sever @aacaa: [[[slot+0x18]]+0x30]=0 BEFORE eca40 replaces slot+0x18, then publish @aacc6.
   RELATIVE tail2 = 0 (xor r8d @aadd8) -- corrects SYMBOLS session897-line "RELATIVE=1". */
/* ---- session725: pool grab flush symmetry + dll AL_BUFFER queue semantics (worker-D) ----
   EXE grabs (all Stop+flush then holder assign then BUFFER=buf-or-0):
     poolA ac300: Stop@ac3d9 ecde0@ac3ec BUFFER@ac416 (NO pre-flush, NO queue in fn)
     poolB 8d9070: Stop@d90da ecde0@d90ed BUFFER@d9118 (NO pre-flush, NO queue in fn)
     poolC ab5e0: Stop@ab8a6 ecde0@ab8b9 BUFFER=buf@ab8e4 active@ab8f0 link@ab908 BUFFER=0@ab923 LOOPING@ab932 Queue@ab968
     poolD aa310 grab: Stop@aac71 ONLY (session724) -> residual = #296 (queue appends behind victim leftovers)
   DLL (OpenAL64.dll SHA256 7d477990..., ImageBase 0x180000000):
     alSourcei@0x18001a480 -> int setter 0x180014630 (.pdata ..0x180015834); dispatch cmp 0x1003/@14697,
       byte table @0x1800157e8 idx=param-0x1004, jtab @0x1800157c4; 0x1009->byte2->arm @0x18001485b.
     AL_BUFFER arm @0x18001485b: value==0 -> r14=0, state 0x1012->0x1014 @14965, type=0x1030 @149db,
       [src+0xe0]=0 @149e9, FREE old queue list @14a10-36 (dec ref+free per node) = FULL FLUSH.
       value!=0 -> lookup buffer (err 0xa003 if missing @148e0; err 0xa004 if in-use @14918),
       alloc 1-node queue, type=0x1028 @149c7, [src+0xe0]=newnode @149e9 after FREEING old queue = REPLACE.
       guard: state 0x1012/0x1013 (PLAYING/PAUSED) -> jbe @1497d -> err 0xa004 @14a9a (MUST Stop first; all grabs stop).
     QueueBuffers@0x1800189f0: rejects type==0x1028 (single) @18aff err 0xa004; else appends at TAIL
       (walk [src+0xe0] @18b76-94, link @18e2c-4e, type=0x1029 @18e21) = APPEND behind leftovers.
     Unqueue@0x180019790: requires type==0x1029 @198f2; pops head [src+0xe0] @19a20-2f (N at a time).
     Stopv@0x1800193d0: writes state [src+0xd8] + offsets [src+0xc8/d0]=0 @196df-e6 ONLY;
       NEVER touches queue head [src+0xe0] or type [src+0xd4] (whole-body grep) = queue SURVIVES Stop.
     Getter AL_BUFFER @0x180012df6 (byte2): type!=0x1028 or head null -> 0 @12e3e; else [head+0x10]+0x58 id @12e32.
   Consequence: BUFFER=0 (or BUFFER=new) is a complete queue flush/replace; Stop alone flushes nothing.
   Fix #296 premise (dll half) PROVEN; poolC already flushes (#11 pair redundant but safe). */

/* ---- session726: settings-volume apply chain consolidated map (worker-D) ----
   Sender (enqueue 0x140695dd0, SYMBOLS line125): 5 floats master/sounds/environment/
     music/voice stored [event+0x08/0c/10/14/18].
   Game case-28 (mega 0x140790850 @0x140793499, .pdata ..0x14079456c):
     master [ev+0x08] -> 289de0(rcx=game+0x17c8, rdx=app r14, xmm2) @0x1407934ad;
       289de0: [vol+0x14]=raw, byte[vol+0x10]!=0 -> gain=0, ticket on [app+0x848]
         released @0x140289e67-6a, [app+0x2d8]=gain, 24-slot loop
         [slot+4]=gain + alSourcef(AL_GAIN,gain*[[slot+0x10]]) + flush, NO clamp.
     sounds [ev+0x0c] -> dword[game+0x1404] @0x1407934ba (= positional+0xe4,
       embed game+0x1320) RAW before bdd0 @0x1407934ca.
     environment [ev+0x10] -> broadcast to env layer+0x58 x3 + envmgr+0x08
       @0x1407934d9-f1, then d410 x3 @0x140793506/515/524.
     3x mute-gated single-slot legs (byte[game+0x15d8]=envmgr+0x180):
       leg1 * [game+0xbacc0] -> holder [rbx+0xbacb0] chain @0x140793547-587;
       leg2 * [game+0xbacc4] -> holder [rbx+0xbacb8] chain @0x1407935a5-5e3;
       leg3 * [game+0xbb3c0] -> holder [rcx+0xbb3b8] chain @0x140793602-642.
       Each: gain=(mute?0:[game+0x1460])*factor, [slot+4]=gain,
       alSourcef(AL_GAIN,gain*[[slot+0x10]]), flush. No clamp01 on legs.
     music [ev+0x14]*[ev+0x08] clamp01 [0x140bb434c]=1.0f -> [music+0x48]
       (music=[game+0x17e0]=0x140d066c0+0x48=0x140d06708) + live slot chain
       [chan+0x18] @0x140793659-6b1. voice [ev+0x18] NOT read in case-28.
   Menu v16 (0x14083a7b0 .pdata ..0x14083dce8):
     getters 0x1406f49d0/4a60/4a90/4a00/4a30 -> xmm9/xmm7/xmm6/xmm8/xmm10
       @0x14083dad8-db06; [snap+0x64]=xmm9 @db0a is the FIRST store, log order
       is NOT field order (snap+0x64/68/6c/70/74 = master/sounds/env/music/voice
       by offset arithmetic only, getter identities unpinned);
     289de0(rcx=menu+0xb9ec8 vol_state, master=xmm9) @0x14083db1f;
     28dc50(env mgr menu+0xbce78) @0x14083db51 -> d410 x3 @28dc64/73/8c(tail-jmp);
     [music+0x48]=clamp01(xmm8*xmm9) via 289590(rcx=[menu+0xb9ee0]) @0x14083dbb4
       (289590: [holder+0x48] + slot chain, sole caller);
     snapshot tail: [snap+0x6c]=xmm6 @db24, [snap+0x68]=xmm7 @db56,
       [snap+0x70]=xmm8 @dba6, [snap+0x74]=xmm10 @dbb9 (voice snapshot only).
   Menu v40 (0x14083e420 .pdata ..0x14083f9f5):
     store [snap+0x64]=xmm7 @e688 BEFORE 289de0 @e69c (xmm7=master, movaps @e696);
     28d410 x3 direct @e6ce/e6dd/e6ec (NO 28dc50 wrapper call);
     [snap+0x6c]=xmm11 @e6a1, [snap+0x68]=xmm10 @e6f1, [snap+0x70]=xmm8 @e738,
       [snap+0x74]=xmm9 @e788 (voice snapshot only);
     music INLINE twin @e746-82 (no 289590 call): [holder+0x48]=clamp01(xmm7*xmm8)
       @e746, slot chain @e74b-65, alSourcef @e77c + flush @e782.
   Voice (game per-packet only, sessions62-63): [carrier+0x74]*[carrier+0x64]
     =(volume_voice*volume_master) via aa1b0 @0x1408600b6 per packet, unclamped;
     no menu voice apply step exists; no volume_voice listener write exists.
   EFX (sessions213-214/426 re-verified): aba70 (.pdata ..0x1401abae3) callers=3
     in abbd0 (types 1/12/3 -> mgr+0x550/564/570); abaf0 (.pdata ..0x1401abbca)
     E8=18 (a610 x5 + 28a9a0 x3 + ab50 x10), sole alEffectf @abb12.
   Rel32 recount (session726_out.txt): 289de0 E8=3/E9=0, 289590 E8=1/E9=0,
     aba70 E8=3/E9=0, abaf0 E8=18/E9=0, 28dc50 E8=1, abbd0 E8=1 @0x1401bd790. */

/* ---- session727: session726 recovery + 6f49d0-family getter bodies (worker-D) ----
   DEAD-SESSION NOTE: session726 (apply chain, fixes #300/#301) completed its
     dump + SYMBOLS/TYPES appends but crashed at session726_progress_append
     on provider failover (run.log: free-usage-limit); PROGRESS-D had NO
     session726 header and NO fix #300/#301. This session re-verified the
     load-bearing claims raw (session727_verify726_out.txt, 545 lines) and
     re-appends the recovered entry; SYMBOLS lines 905-907 + TYPES session726
     block were already on disk and are NOT duplicated.
   GETTER BODIES (all .pdata-exact, sole E8 caller = menu v16 each):
     6f49d0 ..49f1: [rcx+0x70]->[+0x90], call 24ea40, /100.0f [bb4c18] -> xmm9
       -> [snap+0x64] @83db0a -> 289de0 master  = MASTER (consumer-proven)
     6f4a60 ..4a81: [rcx+0x78]->[+0x90], call 24ea40, /100 -> xmm7
       -> [snap+0x68] @83db56  = SOUNDS (offset-synthesis only)
     6f4a90 ..4ab4: [rcx+0x80]->[+0x90], call 24ea40, /100 -> xmm6
       -> [snap+0x6c] @83db24  = ENV (offset-synthesis only)
     6f4a00 ..4a24: [rcx+0x88]->[+0x90], call 24ea40, /100 -> xmm8
       -> [snap+0x70] @83dba6 + 289590 music leg  = MUSIC (consumer-proven)
     6f4a30 ..4a54: [rcx+0x90]->[+0x90] (double load @4a34/3b), call 24ea40,
       /100 -> xmm10 -> [snap+0x74] @83dbb9 DISCARDED  = VOICE (elimination only)
   All five: same shape (sub rsp,0x28; two derefs; call 0x14024ea40; divss by
     [0x140bb4c18]=100.0f pefile; add rsp,0x28; ret). Only the FIRST deref
     offset differs (0x70/78/80/88/90 step 8). Menu v16 is the ONLY caller of
     any of the five (rel32 census session727: each total=1, E8, @83da.. sites).
     rcx chain @83dac2-c9: rax=[r13+0xbdbb8]; rbx=[rax+0xc8]; rcx=rbx per call.
   FIELD-ORDER VERDICT (supersedes session726 "UNPINNED" caveat in part):
     master + music are consumer-proven; sounds/env/voice rest on snapshot
     offset arithmetic (+0x64..0x74 = fields 1..5 in sender order) + consumer
     elimination. Getter bodies do NOT carry field names -- do not cite
     getter execution order as field order. Settings percents are stored
     0..100 and divided by 100.0f here (menu path only; game case-28 reads
     the already-normalized event floats [ev+0x08..0x18]). */

/* ---- session728: menu v40 volume source inlined + v16/v40 apply-shape deltas (worker-D) ----
   MENU V40 FLOAT SOURCE (closes session727 finding-6 / step-(c) first optional):
     fn 0x14083e420 (.pdata ..0x14083f9f5 pefile, session728_out.txt) inlines the
     five 6f49d0-family getter bodies -- ZERO 0x1406f4* calls in the fn (whole-fn
     census session728_v40full.txt). Same settings chain as v16 getters:
       rax=[r13+0xbdbb8] @e52f; rbx=[rax+0xc8] @e536
       [rbx+0x70]->[+0x90] ->rdi @e53d-41  (6f49d0 OFF1)
       [rbx+0x88]->[+0x90] ->r14 @e548-4f  (6f4a00 OFF1)
       [rbx+0x90]->[+0x90] ->r15 @e556-5d  (6f4a30 OFF1, double-load preserved)
       [rbx+0x78]->[+0x90] ->[rsp+0x40] @e592-9d (6f4a60 OFF1)
       [rbx+0x80]->[+0x90] ->rbx @e5bd-c4  (6f4a90 OFF1)
     Each: call 0x14024ea40 ui_slider_value_mapped @e567/e5a5/e5ce/e5e9/e604
     (reads [rcx+0x68/6c/70/74] min/max/step/cur, session105 line; tick-like math
     incl a call @24ea96), divss /100.0f [0x140bb4c18] pefile @e577/e5ae/e5d7/
     e5f2/e60d, clamp01 maxss(0)/minss(1.0f [0x140bb434c] pefile).
     Registers: xmm7=master (chain1), xmm10=sounds (chain4), xmm11=env (chain5),
     xmm8=music (chain2), xmm9=voice (chain3). Snapshot stores (r12=snap):
       [+0x64]=xmm7 @e688 ->289de0 @e69c; [+0x6c]=xmm11 @e6a1;
       [+0x68]=xmm10 @e6f1; [+0x70]=xmm8 @e738; [+0x74]=xmm9 @e788 DISCARDED.
     => sounds/env/voice identities now ladder+slot-proven (same OFF1->slot map
     as v16 getter calls), not elimination-only. Voice-no-apply holds in BOTH
     menu receivers (v16 @dbb9, v40 @e788).
   V40 APPLY SHAPE (all gated by the 5x mute test @e61c-82, see below):
     env = 28d410 x3 inline @e6ce/dd/ec (rcx=menu+0xbce88/0xbcfa8/0xbd0c8);
     ZERO 28dc50 calls in v40 fn (v16 has exactly 1 @db51).
     zero stores: [rcx+0x58]=0 @e6b2 with rcx=menu+0xbce88 == [menu+0xbcee0],
     [menu+0xbd000] @e6b6, [menu+0xbd120] @e6bd, [menu+0xbce80] @e6c4
     -- IDENTICAL 4-word set to v16 @db2b-40 (r15d=0). Sounds: [rcx+0xe4]=0
     @e6ff rcx=menu+0xbd1e8 then 28bdd0 @e706 (== v16 @db64/db6b).
     music: inline twin @e729-82 (clamp01(xmm7*xmm8) @e729-33, [rax+0x48]
     @e746 rax=[menu+0xb9ee0] @e73f, chan chain + alSourcef @e77c + flush @e782)
     -- ZERO 289590 calls in v40 (v16 has 1 @dbb4). Tick 289280 @83f19d in v40.
   V40 MUTE GATE (NEW; v16 has ZERO cmpb 0xa0/0x1e sites in whole fn):
     five objects checked in order rdi,r14,r15,[rsp+0x40],rbx (the five chain
     heads): a=[obj+0x60]; if [a+0xa0]!=0 && [a+0x1e]!=0 -> jne @e688 (APPLY =
     fallthrough path applies? NO: jne jumps TO apply block @e688; BOTH
     [a+0xa0]==0 OR [a+0x1e]==0 fall through to next object) ... last object:
     [a+0xa0]==0 -> je @e791 (SKIP ALL), [a+0x1e]==0 -> je @e791 (SKIP ALL).
     I.e. applies run iff ANY of the five objects is "active" ([+0xa0]&[+0x1e]);
     if none active, ALL applies incl snapshot stores are skipped (jump @e791
     xor r14d; jmp @e794 -> post-apply 6fd5c0 @e7a8). Recorded AS-READ: the
     polarity reads inverted vs a naïve "mute" guess -- do not relabel without
     tracing [obj+0x60]/[+0xa0]/[+0x1e] semantics (owner-lane UI objects).
   V16 WHOLE-FN CENSUS (session728_v16full.txt, 3353 lines): 28dc50=1 @db51,
     28d410=0, 289590=1 @dbb4, 289de0=1 @db1f, 28bdd0=1 @db6b, 24ea40=0 direct,
     divss=0, maxss/minss=1 pair (music product @db9a-9e only), gate cmpb=0,
     289280=0 (tick is v40-only). NO v16 re-dump needed; v16 apply tail window
     @83dac0-dc10 already in session728_out.txt. */

/* ---- session729: slider value/set pair + gate gap helpers (worker-D) ----
   CONTEXT: session728 step (c) named "[+0xa0]/[+0x1e] gate-object semantics
     (UI lane)" optional-only; this session took the D-lane SLIVER of that
     backlog -- the two slider mappers the menu volume chain calls (24ea40
     reads, 24e940 writes) plus the gate helpers (24ead0/24eaf0) -- because
     sessions105/106/550 pinned both mappers in prose but 24e940 never got a
     SYMBOLS entry and 24ea40's on-curve (step>0) branch was glossed as
     "(1/step)*lerp via sqrt-call" (WRONG callee id; see below). UI-object
     field SEMANTICS ([obj+0x60]/[+0xa0]/[+0x1e] owners) remain owner-lane;
     D records branch shapes only. No new crash claimed; no fix minted.
   SLIDER FIELDS (both mappers, rcx=slider elem):
     [+0x68] min f32, [+0x6c] max f32, [+0x70] step f32, [+0x74] pos f32
     (fraction in [0,1] when on-curve; linear leg treats pos as fraction).
     [+0x60] child/knob obj* (24ead0 gate + 24e940 knob write), [+0x10]
     own handle float (24e940 knob range input).
   0x14024ea40 READ (get): linear xmm1 = min + (max-min)*pos @ea5b-77;
     if step>0 (comiss@ea6e, jbe-skip covers <=0 AND NaN): xmm1 =
     (float)(int trunc via 9d97d8)((1.0f[bb434c]/step)*xmm1 + 0.5[bb413c]) * step
     @ea7d-9e = quantize(xmm1, step). Clamp ordered [min,max] @eaa3-b5
     (NaN -> min). Ret xmm0. E8=84. Consts pefile: [bb434c]=1.0f, [bb413c]=0.5f.
   0x14024e940 WRITE (set): inverse -- quantize VALUE xmm2 to step grid
     ((1.0f/step)*xmm2+0.5 -> 9d97d8 -> *step @e977-92), clamp [min,max]
     @e99b-ad (NaN -> min), knob [rax+0x8] clamped avg @e9db/f3-f8,
     pos[+0x74] = (1.0f/range)*knob @ea0f-18, tail-jmp eb10 @ea37.
     E8=68 + E9=4. eb10 (session106) never writes pos -- confirmed: the
     pos store @ea18 is the LAST write before the jmp, in 24e940 itself.
   0x1409d97d8 = CRT float->int trunc helper (MSVC __ftol-ish): no .pdata
     (ret @0x1409d9853), E8=287 + E9=1 whole-text, absLE64=0. NOT a sqrt.
     Both mappers call it ONLY on the step>0 path (1 site each @ea96/e98a);
     step<=0/NaN takes the raw linear/value leg with zero calls. Do NOT
     symbol separately (CRT TU); cite as "9d97d8 trunc" in D evidence.
   GATE HELPERS (gap fns, NO .pdata rows -- do not symbol as entries):
     24ead0: [rcx+0x60]->[+0xa0] && [+0x1e] -> al=1 @ead0-e8. E8=3
       (7da559/57b/59d in 7d6740..7da861), abs=0. v40 inline twin
       @e61c-82 (5x direct cmpb, no call) re-verified raw.
     24eaf0: [rcx+0x88] && [+0x1c] @eaf0-b04. E8=0, absLE64=2
       (@aec8d0/@b5b650, identical vt tails) = vtable-only reachability.
   SESSION105 GLOSSES CORRECTED (record-as-read, do not propagate):
     "1.0/step * ((max-min)*pos+min) via sqrt-call @ea96" -- the callee at
     @ea96/e98a is 9d97d8 (trunc), not sqrt; and the step>0 test @ea6e/e971
     (comiss+jbe) gates BOTH the trunc call AND the quantize multiply --
     on step<=0 the mappers are pure linear/value paths. The "(1/step)*lerp"
     shorthand omits the +0.5 rounding bias + trunc + *step requantize. */

/* ---- session730: tile attr-miss kept-entry + downstream boundedness (worker-D) ----
   CONTEXT: sessions98/270/585 pinned 9596f0 push + grow + #43 empty-vec #DE
     and shipped-XML exactness, but never the malformed-<tile> fate: push
     happens BEFORE attr fill @959814-860, both getter returns ignored, so a
     <tile> missing file_name joins as empty-string entry and missing
     data_size joins as byte_len=0 -- COUNTED, never skipped. Non-<tile>
     children ARE skipped (@95991e). First <tiles> sibling wins; later
     duplicate <tiles> ignored (outer search @9597c6 only on mismatch).
   ATTR GETTERS (generic XML, audio use here):
     190a90 (string): fast 8da990; hit reserve+memcpy @190b9d; miss copies
       caller default string @190bc4 (9596f0 default = zeroed local
       @95987c-94 => empty filename, len 0).
     8f36c0 (int): fast 8da990 -> atoi 9b7964 @8f3713; miss stores caller
       stack default @8f3793 (9596f0 passes 0 @9598ec => byte_len 0).
       Non-numeric data_size -> atoi 0 (same zero fate).
   DOWNSTREAM OF byte_len=0 / empty-name (all bounded, no crash):
     - create skip loop ab5e0 @ab781-7b3: edx=0; cmp+jbe not taken for
       remaining>0; sub 0 (no progress); [chan+0x38]++/index++ bounded by
       count -> consumed, loop ends. Played index @ab833 counts it.
     - a9940("") via ab5e0 @ab87b -> a9550 open-fail valid-empty wrapper
       (#223 family); QueueBuffers uses [wrapper+0] untested (@ab968,
       session234) -> deleted-id/invalid-value discard dll-side. Silent tile.
     - aa310 drain advance INDEPENDENT of byte_len: processed>0 unqueue
       @aafda -> evict @ab060-134 -> cursor @ab134-156 (loopbyte wrap by
       count / else +1 bounded, alive=0 @ab158 at end). byte_len read ONLY
       by prefetch gate @ab17c (remaining=byte_len-BYTE_OFFSET unsigned;
       0-len current + BYTE_OFFSET>0 => huge => skip prefetch this frame;
       after drain-advance the next tile's gate self-heals).
     - resume sum (2895e0 @289695) sums 0 for the bad tile: offset math
       stays consistent (0 bytes consumed).
   Shipped data unaffected: 61/61 tiles carry both attrs, byte_len ==
   ffprobe PCM bytes (sessions585/730). Malformed-XML-only exposure
   (modded playlists). Fix #304 (verify-first, low): skip zero entries in
   9596f0 read arm (after fill @959902: if byte_len==0 && filename_len==0
   decrement count / do not count) -- reviewer shape only, not applied. */


/* session731: texture-data cell (mm_resource_texture sibling of session595 ad350/ad6d0) + audio env profiler UI */
struct mm_texture_data_cell { /* 0x28 alloc @0x1401ad4ce; installed at [texture+0x30] @0x1401ad544, prev freed first */
    uint32_t fmt;          /* +0x00 edx format arg (1/2/4 uploadable) */
    uint8_t  field_4;      /* +0x04 zeroed @0x1401ad4df */
    uint8_t  pad_5;        /* +0x05 */
    uint16_t width;        /* +0x06 r8w stored @0x1401ad54a */
    uint16_t height;       /* +0x08 r9w stored @0x1401ad54f */
    uint32_t pad_a;        /* +0x0a..0xf */
    void    *ring_arr;     /* +0x10 array ptr (cells of 0x10 {ptr,len}) */
    int32_t  ring_mod;     /* +0x18 capacity/divisor @0x1401ad5f2 (floored 0x20 via 0x1408e2260) */
    int32_t  ring_base;    /* +0x1c dec/add slot math @0x1401ad61e-623 */
    int32_t  ring_count;   /* +0x20 inc @0x1401ad619 (0 until successful upload push) */
    uint32_t pad_24;       /* +0x24..0x27 */
};
struct mm_texture_buffer_cell { /* 0x10 alloc @0x1401ad58f; owned copy, NO refcount (bytes copied in ad4a0) */
    uint8_t *pixels;       /* +0x00 buffer from 0x1409b6adc @0x1401ad5cd */
    int32_t  byte_len;     /* +0x08 edi = w*h*fac (signed wraps >2^31; alloc+memcpy consistent) */
    uint32_t pad_c;        /* +0x0c */
};
struct c_ui_audio_environment_sound_bar { /* 0x80 obj; vt 0x140b971c0 TD c_ui_audio_environment_sound_bar; ctor 0x14028dd80 */
    void    *vt;           /* +0x00 */
    float    f_08;         /* +0x08 xmm1 */
    float    f_0c;         /* +0x0c xmm2 */
    float    f_10;         /* +0x10 xmm3 */
    float    f_14;         /* +0x14 stack70 */
    int32_t  i_18;         /* +0x18 =0 */
    uint16_t w_1c;         /* +0x1c =1 */
    uint8_t  b_1e;         /* +0x1e =0 */
    uint32_t pad_1f;       /* +0x1f..0x27 (qword +0x20 =0) */
    float    f_28;         /* +0x28 =1.0f */
    /* +0x30 zero 0x18 ring {arr,len,mod} (mm_string-shaped, cleared by ctor) */
    uint8_t  sign_48;      /* +0x48 = (xmm3>0) @0x14028de14 */
    uint8_t  sign_49;      /* +0x49 = old||(xmm1>0) @0x14028de21 */
    int32_t  id_68;        /* +0x68 stack80 @0x14028de35 */
    char    *name_ptr;     /* +0x70 mm_string cloned ptr @0x14028de50-5f */
    int32_t  name_len;     /* +0x78 */
    void    *child_50;     /* +0x50 graphic node (de90) */
    void    *child_58;     /* +0x58 graphic node (de90) */
    void    *child_60;     /* +0x60 label node via 0x1401e0be0 (de90) */
};

/* session732: c_ui_audio_environment_manager_profiler layout (UI lane; ctor 0x14028e0c0, builder 0x14028e150).
   Offsets are obj-relative (raw session732; base mm_ui_element/composite layout per session731 dd80 block).
   +0x00 vtable* (final 0x140b86ff0)
   +0x08 float 0.03      (imm 0x3cf5c28f @0x14028e0d7)
   +0x0c float -0.03     (imm 0xbcf5c28f @0x14028e0de)
   +0x10 float 0.8       (imm 0x3f4ccccd @0x14028e0e5)
   +0x14 float 1.05      (qword imm 0x000000003f866666 @0x14028e0ec; +0x18=0.0)
   +0x1c word 1; +0x1e byte 0; +0x20 qword 0; +0x28 float 1.0
   +0x30 zero ring header {arr@+0x30, mod@+0x38, count@+0x40} (composite child ring; NOT written by ctor beyond zero)
   +0x48 word 0 (sign flags, cf. dd80 byte+0x48/+0x49 computed there; here zero-seeded + [+0x4a]=0)
   +0x50 void* vol_state  (=rdx arg; sole caller passes &game+0x17c8 audio_volumes_state)
   +0x58 void* env_mgr    (=r8 arg; sole caller passes &game+0x1458 audio environment manager)
   +0x60.. child widgets linked by builder e150 ([this+0x60] first graphic node, [this+0x138]/+0x120/+0x128 bars; see session731)
   NOTE: ctor stores rdx/r8 but builder e150 reads [this+0x10/+0x14/+0x60/+0x68/+0x98...] (38 r15 accesses, ZERO [+0x50]/[+0x58] reads in extent) -- the two back-pointers are consumed elsewhere (update/dtor slots, UI lane); do not claim dead stores.
   Sibling ctor 0x14028c790 (c_ui_positional_channel_profiler, 139b) is the same template with float seeds {0.03,-1.15,0.8,0.8} and [obj+0xe0]=rdx (session598). */

/* ===== session733: positional range defaults + degenerate NaN fates (NEW angle: shipped-data range audit) =====
 * Emitter-def descriptor (audio_sfx_full_descriptor_load 0x14028fa80, .pdata ..0x14028fbbb):
 *   [desc+0x10] float sfx_range_inner  default 1.0f  [0x140bb434c] @0x14028fb0e  (attr @0x140b5b7c8)
 *   [desc+0x14] float sfx_range_outer  default 10.0f [0x140bb4ad4] @0x14028fb32  (attr @0x140b5b7b8)
 *   [desc+0x18] float sfx_priority     default 0.5f  [0x140bb413c] @0x14028fb56  (attr @0x140b5b7f8)
 *   [desc+0x1c] byte  sfx_is_underwater_affected default 1 @0x14028fb7a (bool getter 0x140192ce0)
 * Getters: 0x1408f3de0 float (missing-key -> stored default verbatim @0x1408f3ebc, session109);
 * XML attr overrides are UNVALIDATED (no post-load clamp in fa80 body @0x14028fa80-fbbb).
 * 290020-class create sites feed [rdx+0x10]/[rdx+0x14] verbatim to b2e0 dist_min/dist_max.
 * Listener orientation (mega 0x1407425a0, for the record): [rbp-0x60]/[rbp-0x40] float triples
 * normalized in-place via 0x140175690 x2 @0x1407483ed/3fa (zero/NaN -> (1,0,0) fallback
 * @0x140175707-713, H-owned vec3_normalize_in_place), x/z negated via signmask [0x140bb6380]
 * (0x80000000 bits, pefile-verified this session) -> [rbp+0x7d0..] -> alListenerfv(0x100f)
 * @0x140748482; alListener3f(0x1004) @0x140748470 pos from doubles (cvtpd2ps @0x140748332/337).
 * Both writes unconditional per step under ticket-lock [r12+0x848] (acquire @0x14074837a,
 * release BEFORE writes @0x1407483c1, re-acquire after @0x140748494). No degenerate orientation
 * vector reachable from defaults (zero-fallback covers it). No fix minted for listener.
 */

/* ===== session734: shipped-XML sfx_range sweep + bfd0 NaN-arm harness (closes #306 gates) =====
 * Shipped corpus (session734_xml.py, full parse of game/rom, 3244 .xml):
 *   <sfx_data> elements 409 in 223 files (312 more files hold only empty <sfx_datas/>).
 *   Presence: both range attrs x396; inner-only x4 (inner 2,2,2,3 -> outer defaults 10.0);
 *   outer-only x9 (outer 5 -> inner defaults 1.0); neither x0; unparseable numerics x0.
 *   Effective pairs (missing -> fa80 defaults inner 1.0 / outer 10.0): DEGENERATE = 0.
 *   min inner_eff = 1.0; min (outer-inner) = 3.0; pairs (1,5)x128 .. (1000,2000)x9.
 *   -> fix #306(i) entry-point clamp is behavior-preserving on shipped data.
 * bfd0 NaN arm (session734_nan.c harness, encodings objdump-verified):
 *   [chan+0x34]==0: numerator max(0-dist2,0)=0 (maxss(0,neg)=0 @0x14028c054), NaN born at
 *   divss @0x14028c059 (0/0=0xffc00000); also maxss(0,NaN)=NaN per SDM src-operand rule
 *   (dest=0/src=NaN -> NaN -- the maxss does NOT rescue). mulss propagates (0*NaN=NaN);
 *   [chan+0x54]=NaN @0x14028c198 unconditional. Competitor comiss @0x14028c150: jbe-skip on
 *   any NaN operand -> halve never fires for NaN chan/competitor. b5c0 kill0(NaN)=0 (KEPT).
 */


/* ===== session737: OpenAL64.dll no-device/no-context semantics (discharges #289 (a)/(b)) =====
 * Shipped dll SHA-256 7d477990da8e03afc7ab0058b65f5ac686a00ff3f89c30b5029469f280f3147c, base 0x180000000.
 * Every al-entry head: ctx = TLS fetch 0x1800237a0(&stack); test ctx,ctx; NULL -> jmp ret-epilogue
 * (output array untouched). Pins: alGenSources 0x180016050 @0x18001608b->0x180016420;
 * alGenBuffers 0x180008420 @0x18000845b->0x180008754; alGenEffects 0x18000a780 @0x18000a7bb->0x18000ab0e;
 * alGenFilters 0x18000d660 @0x18000d69b->0x18000d9f2; alSourcei 0x18001a480 @0x18001a4b7->0x18001a5df;
 * alSourcePlay wrapper 0x1800184f0 -> body 0x180018520 @0x18001855f->0x1800189a4;
 * alDeleteSources 0x180015e60 @0x180015e98->0x18001601d. Count<=0 legs identical (jmp epilogue).
 * alcCreateContext 0x18001c730: device lookup 0x1800263e0([rsp+0x128]) NULL -> je @0x18001c7a9 ->
 * err 0xa001 tail @0x18001cc67 -> xor eax,eax @0x18001cd0c (NULL ctx). Also [dev+8]==1 / byte[dev+4]==0 -> same.
 * alcMakeContextCurrent 0x18001cda0: test rcx,rcx @0x18001cdba; NULL -> je @0x18001ce60 (ebx=-1) ->
 * clears current ctx, mov al,1 @0x18001cee9 = AL_TRUE. Non-NULL+bad -> al=0 @0x18001ce59.
 * alcGetIntegerv 0x18001e990: device lookup NULL -> size<=0/null-out arm @0x18001e9f4 err 0xa004, out untouched.
 * alcDestroyContext 0x18001d120 / alcCloseDevice 0x18001de20: sorted-array lookup miss (NULL) ->
 * err 0xa001 + xor al,al (FALSE) @0x18001e214 -- safe no-ops on the failed-open manager.
 * Exe side (gate (b) closed): slot ctors zero [+0] id ([rcx]=edx=0 @0x1408ecc9c poolA / @0x1408ec9cc poolD;
 * sibling ctors ecbb0/eca00 same shape) via 0x14095c9f8 arrays in mgr_ctor 0x1401bbdd0
 * (A x24 @0x1401bbe12, B x1 @0x1401bbe52, C x2 @0x1401bbea2, D x4 @0x1401bbed5); effect/filter ids
 * ctor-zeroed [mgr+0x550]/[+0x558]/[+0x55c]/[+0x564]/[+0x56c]/[+0x570]/[+0x574] @0x1401bbf00-17.
 * abbd0 gen sites write ids ONLY via the gen calls (rdx=slot+0 @0x1401abd10 / [rbx+0x8] reads @0x1401abd34 --
 * no other [+0] store in the gen loops), so failed open => every id == 0 exactly. Fix #289 test-on-stores
 * (@0x1401abc7f / @0x1401abcae) is sufficient; no test-after-gen variant needed. Teardown 0x1401abf80
 * replays the same zero-id deletes + alcMakeContextCurrent(0)/Destroy([mgr+8])/Close([mgr]).
 */


/* session738: positional rolloff / OpenAL distance-model audit (exe base 0x140000000, dll base 0x180000000) */
/* exe writes: alDistanceModel(0xd003) x2 @0x1405e7bb2/@0x1405f5c9f; alSourcef MAX_DISTANCE(0x1023) x2, REFERENCE_DISTANCE(0x1020) x2, ROLLOFF_FACTOR(0x1021) x2 -- ALL in aa310 poolD tails @0x1401aab51/6b/82 + @0x1401aae77/91/ea8. ZERO 0x1022 (cone) writes exe-wide. */
/* values: MAX=[voice chan+0x50] (birth 15000.0 @0x1401aa267, dispatcher overwrite [ev+0x38]->+0x50 @0x140860138); REF=MAX*0.2f ([0x140bb3ff0] xmm7 @0x1401aa72d); ROLLOFF=1.0f ([0x140bb434c] xmm9). NaN/negative store only; dll rejects <0/NaN keeping defaults. */
/* poolA positional (c1b0 @0x14028c265 -> ac300 -> a9aa0 @0x1401ac469): NO 0x1020/21/23 write ever; source keeps dll defaults (src+0x20 MAX=FLT_MAX 0x7f7fffff, src+0x1c REF=1.0, src+0x24 ROLLOFF=1.0 @0x180010ac2-d0; per-source model src+0x68=0xd002 @0x180010b0f; ctx model ctx+0xec default -1 @0x180010a75). Exe c390 gain is sole falloff. */
/* dll setters (alSourcef -> 0x180013550 jump table @0x18001410c/@0x180014158): 0x100a GAIN->src+0x4 @0x18001376b; 0x1020 REF->src+0x1c @0x180013834; 0x1021 ROLLOFF->src+0x24 @0x1800137f1; 0x1023 MAX->src+0x20 @0x1800137ae; all comiss<0 reject (jb->err), no upper clamp (REF inf-cap-arm @0x180076188=360.0 does not apply to 0x1020). */
/* dll mixer update (owner 0x1800294d9..0x180029e6e; dispatch @0x180029c43): model select ecx=[src+0x68] (r13=src) else [r14+0xb4] @0x180029c36-3c (r14 base NOT pinned this session -- ctx+0xec is the alDistanceModel store @0x18001ae49, so r14=ctx+0x38 would make +0xb4 addr ctx+0xec; recorded as-read, base caveat). Accepted set alDistanceModel @0x18001ae00: eax=model-0xd001 cmp5 jbe OR model==0 -> models {0,0xd001..0xd006}; else err0xa003 "Distance model 0x%04x out of range" [0x1800769b0] @0x18001ae12-21. Dispatch sub-chain @0x180029c73-99 (each je): 0xd002->@0x18002a1f4, 0xd003->@0x180029f08, 0xd004->@0x180029ee9, 0xd005->@0x180029cbe, 0xd006->fallthrough @0x180029c9f; 0xd001->@0x180029c68->@0x18002a213; 0->xmm6=REF @0x180029c5d (no atten). Byte-true formulas (src+0x1c REF, src+0x20 MAX, src+0x24 ROLLOFF, gain stash xmm10/[rsp]): d001@d002a213/d002@a1f4 REF/(REF+rolloff*(dist(_clamped)-REF)) @0x18002a241 divss (d002 clamps dist [REF,MAX] maxss/minss @0x18002a202-07, ja->e54 only if REF>MAX degenerate); d003 LINEAR @0x180029f08: factor=max(1-(dist-REF)*rolloff/(MAX-REF),0) @0x180029f51 divss + @f5a maxss (NO dist clamp; >1 inside REF as-read -- dll quirk, unreachable-with-effect noted in PROGRESS); d004@ee9 clamp dist [REF,MAX] then pow arm @0x180029cbe: powf(clamped/REF,-rolloff) @0x180029cf0/cfc *gain -- i.e. clamped pow-inverse; d005@aux0bcbe same pow on raw dist; d006@c9f clamp [REF,MAX] (ja e54 if REF>MAX) then same pow arm. CORRECTS session354/189 gloss "0xd003 LINEAR_CLAMPED pow": 0xd003 is the LINEAR arm (f08); the pow/clamped-pow arms are 0xd004/d005/d006 tokens in dispatch order. Exe never writes per-source model; src default 0xd002 @0x180010b0f, ctx model 0xd003 -- whichever resolves, session738 finding 1 (poolA pinned-gain-1 / poolD per-packet trio) is unaffected. */
/* voice net (rolloff=1): IF resolved model is d002 (per-source default): dll factor = REF/clamp(dist,REF,MAX) => 1.0 (dist<=REF), 0.2*range/dist (REF<dist<MAX), 0.2 (dist>=MAX) with REF=0.2*range, MAX=range. IF d003 (ctx): factor = 1-(dist-0.2range)/(0.8range) floored 0 (1.0 at REF, 0 at MAX). Session354 net curve assumed d003-as-pow; byte-true d003-linear curve differs mid-range -- #188 live-measure gate UNCHANGED (which arm resolves per source is the measure). Exe manual 1.5*(1+clamp((range-15)/500,0,2)) + scalar [carrier+0x74]*[carrier+0x64] @aa1b0 still multiply. */
/* tail RELATIVE: pool init A/C/D RELATIVE=1 @0x1401abd34/@0x1401abde5/@0x1401abe58, B=0 @0x1401abd9d; tail2 grab @0x1401aadd8 writes RELATIVE=0 before POSITION; tail1 does NOT (keeps 1). No per-frame distance re-write in either tail beyond first queue (MAX/REF/ROLLOFF written once per played packet in tails, i.e. per queue-leg execution). */


/* ===== session739-742: env-manager profiler vt 0x140b86ff0 slots + builder/update (owner-lane UI, D records) =====
 * vt 0x140b86ff0 (COL 0x140bdadc0, TD .?AUc_ui_audio_environment_manager_profiler@@ @0x140cccb28, pefile hdr {1,0,0,0xcccb28,0xbe9d98,0xbdadc0}):
 *   slot0 0x14028f810 scalar-deleting dtor (.pdata ..0x14028f849): call 0x1401e0530 @f824; flags&1 -> free(0x140) @f836.
 *   slot1 0x14028e150 build-children (.pdata ..0x14028f0a7, 3927b): see SYMBOLS-D session739-742 line. CORRECTS session731 slot0 gloss.
 *   slots2-8 0x1401df7a0/890/950/b20/d90/e60/ff30 = generic mm_ui_element slots (vt 0x140b93570 COL 0x140bde1f0: slot0 0x1401df6d0, slots1-5 stub 0x14008fce0 ret, slot6-7 0x14008fcf0).
 *   slots9,10,12,19-23,25,26 = 0x1400cee90 (xor al,al; ret -- false-return stub, NO .pdata row); slots13,14,15,16,17,18,24 = 0x14008fce0 (ret, NO .pdata row);
 *   slot11 0x1401e0200, slot27 0x1401e0360, slot28 0x1401e03c0 (no row) = remaining base slots; slot29+ qwords = string bytes ('Battle carriage 33' etc.) -- vt ENDS at slot28.
 * profiler obj (0x140): [+0x50]=volumes-state ptr (ctor @0x14028e140, caller @0x1407a3f5a [game+0x17c8]); [+0x58]=env-mgr ptr (ctor @0x14028e144, [game+0x1458]);
 *   [+0x130]=g:-label node (e150 @e302 0x1401e0be0), [+0x138]=Global bar (e150 @e3a3 dd80), [+0x60]=head graphic node (e150 @e23f 0x38 node);
 *   bar ptr array: [this+0x68..0xe8] stride 8 (3 groups x 5 slots: named@+0x18, unnamed@[+0]) + [this+0x98]/[this+0xa0]/[this+0xa8] (group1 named trio heads? -- f0b0 reads [this+0x98]/[this+0xa0]/[this+0xa8] directly + [this+0xe0]/[this+0xe8]/[this+0x120]/[this+0x128]);
 *   floats [this+0x10]=bar height base (e150 head xmm1 @e1d1), [this+0x14]=y base (xmm2 @e1c3); string field [prof+0x138]+0x70 = label mm_string (f0b0 @f27c).
 * builder e150: 36 dd80 executions (see SYMBOLS); y=cursor xmm6 init 0.12 [0x140bb3f78], +0.055 [0x140bb3ed0]/unnamed-bar step, +0.075 [0x140bb3f10]/group gap; bar arg floats: named bars xmm3=[this+0x10]*0.5 [0x140bb413c], xmm2=-xmm6 (xorps xmm11=-0.0 [0x140bb6380] signmask); unnamed bars xmm1=0, xmm2=-xmm6, xmm3=[this+0x10]; colors: Global 0xff640096, group0 0xff146414, group1 0xff641414, group2 0xff141464, unnamed 0xff323232; head node color 0xff808080 [rbp+0xb0] @e297; label node args {0.7 [0x140bb41fc], 0.0004 [0x140bb3d4c], id 3} @e2a7-bd. Loop counters: [rbp-0x70]=rsi=3 @e3f0 (loopA), =3 @e8ac (loopB); [rbp-0x30]=3 @e2c8 (loopC, never rewritten -- decrements to 0 across loopC only). r13/rsi ptr walk +0x8/iter from [this+0x68]/[this+0xb0]/[this+0xf0].
 * update f0b0 (1882b, sole caller @0x1407af23c 16ms-throttled): reads [this+0x50]->+0x2fa8 (active count, x1/24 [0x140bb3ea8]=0x3d2aaaab), [this+0x58] env-mgr floats at +0x28/+0x2c/+0x30 (altitude clamp01 eps 1e-4 [0x140bb3d18], divss @f449), +0x58/+0x5c, +0x17c/+0x178, loop r14+=0x20 from base [this+0x58]: floats +0x78/+0xd8/+0x198/+0x1f8/+0x2b8/+0x318 offset by rax (=[this+0x58] value), active-byte pairs (+0x7c/+0x7d etc.) select color byte 0x32 vs 0xff (cmovne 0xff @f383 pattern); writes [bar+0x58]+0x10 = value*[bar+0x10] after 0x1401e0f70 color-set on [bar+0x60] x14. String churn: 'g: ' [0x140b5b328] + count via '%u' [0x140b915f8] + ' / ' [0x140b5b5cc] rebuilt every call (5x 0x14017ca10 + 7x 0x1409a1120 + 4x 0x14017b550) to [this+0x138]+0x70.
 * base vt 0x140b93570 (mm_ui_element): COL 0x140bde1f0; slot0 0x1401df6d0, slots1-5 0x14008fce0 (ret), slots6-7 0x14008fcf0 -- profiler overrides slot0/slot1 only beyond base. sound_bar vt 0x140b971c0 COL 0x140be9e00 TD c_ui_audio_environment_sound_bar (session731 stands).
 */

/* ===== session743: MSVC STL sync primitives (e6d0 lock core / e8d8 owning / e8f4 unlock / ebc4 wake / ebdc destroy / ebec ctor / ec38 wait) =====
 * Layout (sync block, e.g. device mgr+0x580 @0x1401bbf6e lea rbx,[rcx+0x580]):
 *   +0x00 dword state (bit8 = reentrant-ok @e6f1 btr / @e7e8 test 0x100)
 *   +0x08 qword ops-vtable ptr -> ops table (SRW 0x140a995c8 vs CS 0x140a995f8; slot0 lock/slot8 try/slot0x10 timed/slot0x18 wake-or-release/slot0x20 destroy):
 *     SRW table {0x14095eb38, 0x14095eb88, 0x14095eb2c, 0x14095eb20, 0x14008fce0}
 *     CS  table {0x14095eb60, 0x14095eba4, 0x14095eb2c, 0x14095eb20, 0x14008fce0}  (pefile-read; slot2/3/4 shared)
 *   +0x48 dword owner TID (GetCurrentThreadId IAT 0x140a97180; -1 = none @e8fe/e884)
 *   +0x4c dword recursion count (inc @e721/e8e7, dec @e8f8/e888)
 *   ticket fields (CALLER-owned, not core): +0x98 serving, +0x9c next-ticket, +0x50 condvar (embedded CV obj: [cv]=ops, [cv+8]=native CV_INIT via ctor ebec tail-jmp IAT 0x140a97588)
 * Dispatch: [0x140a97c10] qword = 0x1409dcec0 (jmp rax stub, bytes ff e0) -- NOT an IAT slot (no import FT equals a97c10; pefile import walk). All ops calls are call [0xa97c10] with rax=slot fn ptr.
 * Refs: e6d0 361B core (ret 0/2/3: 2=timeout @e805 only with timeout!=NULL, 3=already-owned @e80c when recursion<=1 && ![sync]&0x100); e8d8 27B owning re-acquire (no SRW); e8f4 38B unlock (dec; zero->release only); ec38 84B wait (cee50 handle -> e884 release-for-wait -> slot0 sleep -> e8d8 re-acquire, ret 0 always); ebc4 24B wake-one (slot0x18); ebdc 14B destroy tail (slot0x20, NO row); ebec 74B CV ctor (variant byte [0x140ce653c] BSS + flag [0x140ce6b38] BSS select ops table, else exit 0x1409b1a2c); ef7c 60B lock-fail exit dispatch (1/2->6, 3->0, 4->1).
 * Censuses (whole-text session743): e8d0 call=280, e6d0 call=0/jmp=1, e8f4 call=253/jmp=23, ebc4 call=104, ec38 call=82, ebdc call=27, ef7c call=276. Audio-range e8d0 sites=44 (1a9-1b0 + 28a-28d).
 */

/* ===== session744: sync native init/dtor + ops slotfn identities + variant selectors =====
 * Native-init e648 (100B, sole caller e8a0 @e8b3, rcx=[sync+8]): variant dword [0x140ce653c]
 * (BSS; whole-text refs=2 reads only -- e648 @e64c + ebec @ebf0; NO store found in exe text):
 *   0/1: [0x140ce6b38]!=0 -> mutex-SRW ops 0x140a99490, tail InitializeSRWLock (IAT ..75b8) @e67e
 *        else           -> mutex-CS  ops 0x140a99460, tail InitializeCriticalSectionEx(spin=0xfa0=4000,flags=0) (IAT ..7598) @e69f
 *   2:   mutex-CS directly @e660->e685.  else: exit 0x1409b1a2c @e6a6.
 * [0x140ce6b38] is a CRT proc-pointer cell (BSS; sole store @0x140964791 = GetProcAddress result
 * for 'TryAcquireSRWLockExclusive'@0x140a99dc0 -- delayed-store pattern, lags one iteration;
 * 'ReleaseSRWLockExclusive'@0x140a99de0 is stored by the NEXT store). After CRT init NONZERO
 * => e648/ebec take SRW-flavoured tables by default (ce653c==0). No exe-text writer for ce653c.
 * Dtor e88c (18B NO-ROW tail, census call=45/jmp=3): rcx+=8; slot4 destroy via [0xa97c10] @e897.
 * Mutex ops tables (pefile qwords):
 *   SRW 0x140a99490 = {e6c4 AcquireSRW?(jmp [a975a8] empty-name import), e854 try, e854 try, e878 ReleaseSRW, 08fce0 nop}
 *   CS  0x140a99460 = {e6b8 EnterCS, e83c TryEnterCS, e83c TryEnterCS, e86c LeaveCS, e6ac DeleteCS}
 * CV ops tables (session743 SRW/CS labels INVERTED vs slot bodies -- corrected session744):
 *   0xa995c8 (CS-flav) = {eb38 SleepCV-CS(INF), eb88 SleepCV-CS(timed,bool), eb2c WakeCV, eb20 WakeAllCV, 08fce0}
 *   0xa995f8 (SRW-flav)= {eb60 SleepCV-SRW(INF), eba4 SleepCV-SRW(timed,bool,r9=0), eb2c WakeCV, eb20 WakeAllCV, 08fce0}
 * Slot-index caution: e6d0/e8f4/ec38/ebc4 index [ops+slot] slot 0/8/0x10/0x18/0x20 --
 * ebc4 loads [rax+0x18]=slot3=eb20 WakeAll on BOTH tables (session743 'wake-one' name misnomer).
 * Gap slotfns (NO .pdata rows, label-only): e6ac/e6b8/e6c4/e86c/e878/e88c/eb20/eb2c/96486c.
 * True-row slotfns: e83c, e854, eb38, eb60, eb88, eba4 (function lines session744).
 * ebec variant: 0/1&ce6b38!=0 -> 0xa995f8 SRW-flav; 0/1&==0 -> 0xa995c8 CS-flav; 2 -> 0xa995c8.
 */

/* session745 (2026-12-10): allocator failure-leg + used-alGetError census.
 * Whole-text (objdump_text.txt): alcOpenDevice x1 @0x1401abc79, alcCreateContext x1 @0x1401abca8,
 * alcMakeContextCurrent x2 (init @0x1401abcbc, shutdown NULL @0x1401ac0a0), alcGetIntegerv x1
 * @0x1401abcdf (out [rsp+0x30] never read), alGenSources x4 sites (loops), alGenBuffers x2,
 * alGenEffects x1, alGenAuxiliaryEffectSlots x1, alGenFilters x1, alSourceQueueBuffers x4.
 * alGetError: 124 call sites + 4 tail-jmp sites; ONLY 2 call sites test eax immediately after
 * (a9550 @0x1401a981c, a9890 @0x1401a98f8 -- both post-alBufferData delete-on-error legs).
 * All other 122 discard the return (flush-only; result feeds nothing).
 * DLL (OpenAL64.dll SHA 7d477990da8e..., base 0x180000000):
 *  - alSourceQueueBuffers @0x1800189f0: per-buffer loop head @0x180018bda: idx0 -> rbx=0 marker @0x180018be1 je @0x180018c50 (allocs queue node with buffer=0 @0x180018ca4 xor eax); invalid nonzero id -> error 0xa001 @0x180018c46 abort whole call (queued prefix rolled back @0x180018d60). id 0 queued as empty node, never dereferenced, never played. No crash.
 *  - alGenBuffers @0x180008420: no-ctx -> jmp ret @0x18000845b (out untouched); alloc-fail -> 0xa005 @0x180008621 + ret with out UNWRITTEN (id stays ctor 0).
 *  - alBufferData @0x180007000 -> body @0x1800070a0: id-0 / invalid -> 0xa001 @0x1800072b5 leg, no store.
 *  - alGetError @0x18000b540: ctx!=0 -> xchg [ctx+0xe8] save/restore @0x18000b5df (read-and-clear); ctx NULL -> returns 0xa004 @0x18000b5d6 synthetic every call WITHOUT clearing (no ctx to clear).
 * Exe consequence: with a failed/null device, the 2 used-leg tests read a PERMANENT 0xa004 each -- a9550/a9890 always take delete+valid=0 (correct-by-accident: buffer genuinely unusable). Fix #314.
 */

/* session746-747 (2026-12-10): EFX BINDING AUDIT -- aux-send 4th-arg semantics.
   Exe census (session746_out.txt, whole-text IAT): alAuxiliaryEffectSloti x4
   (init 0x1401aba70 @0x1401abacc; a610 slot2 @0x14028a858; a9a0 slot0
   @0x14028aacb; ab50 slot1 @0x14028acff -- ALL edx=1, r8d=[slot+4] effect id,
   ecx=[slot+0] aux id, +alGetError each); alEffecti x1 (0x1401aba70
   @0x1401abaa1, edx=0x8001 type); alEffectf x1 funnel 0x1401abaf0
   @0x1401abb12 (18 call sites: a610 x5 slot2, a9a0 x3 slot0, ab50 x10 slot1 --
   session747_out.txt (d)); alFilteri x1 (init @0x1401abed2, type 1 LOWPASS);
   alFilterf x2 (ad80 @0x14028aeb1, af80 @0x14028b017, GAINHF=2);
   alSource3i x8 (5 send-clear + a610 x2 + ad80 + af80); alSourcei
   DIRECT_FILTER(0x20005) x8.
   Dll (OpenAL64.dll @0x180000000): alAuxiliaryEffectSloti @0x180004390 prop
   1 -> aux-bind helper 0x180003190(rcx=ctx,rdx=slot, r8=&effect_id):
   id==0 (or ==cur) clears [slot+0x10]=0 + zeroed 0x80B send block @0x1800032d9;
   nonzero -> factory-create effect obj (null->0xa005 @0x1800032bd), copy
   0x6cB effect params into slot @0x18000333d-37c, [slot+0x7c]=type,
   [slot+0x80]=effectobj (old released @0x180003411). Effect-type table
   @0x1800744e0 stride 0x18 {dword0=idx, dword+4=token, name@+8}; alEffecti
   matches token (cmp [rdx+4],edi @0x18000a540): tok0x8000=reverb(0),
   tok1=autowah(1), tok0xa=chorus(2), tok2=compressor(3), tok0xb=distortion(4),
   tok3=echo(5), tok4=equalizer(6), tok0xc=flanger(7), tok5=fshifter(8),
   tok6=modulator(9), tok9=pshifter(10), tok8=vmorpher(11), tok7+tok0x9000=
   dedicated(12,13). EXE INIT TYPES: slot0=1, slot1=12(0xc), slot2=3 -- all
   THREE token-valid in the dword+4 table (no 0xa003). WARNING, unresolved
   conflict: session427-433 (SYMBOLS-D line 623) pinned slot1's param builder
   as EQUALIZER @0x18003cf80 (setter @0x18003c9e0) from builder-level
   evidence, which contradicts a naive token->factory reading of the table.
   This session723-747 pair does NOT re-pin the factory dispatch; the token
   table above is recorded as-read only. Builder evidence (427-433) governs
   param semantics; token identity flagged for a dll-internals pin.
   alSource3i @0x180017d80 -> core setter 0x180014630(rsp+0x70={v0,v1,[rsp+0xe0]=v2}):
   0x20006 -> 0x180015289 (count 3 or 6 else 0xa002; v0=aux slot id
   [ctx+0x78] lookup else 0xa003 "Invalid effect ID"; v0>= [ctx+0xb0] sends-cap
   else 0xa003 "Invalid send %u" @0x180075e90; v1=send filter via 0x180013460
   else 0xa003 "Invalid filter ID %u" @0x180075258; filter params copied into
   send record [src+0xb0]+slot*0x20 +{0x8..0x18} @0x1800154bc-e2 (defaults
   1.0/1.0/5000/1.0/0.5 when v1==0); arglist[2] (v2) stored AS the send gainhf
   float @0x180015504 (movss xmm0,[filter+0x14] -> send+0x18) -- the 4th
   stack arg IS the send lowpass gainhf, not padding.
   0x20005 -> 0x180014f8f: v0 (=arglist[0]) filter lookup 0x180013460 else
   0xa003; v0==0 -> defaults {1.0,1.0,5000,1.0,const@0x180076180} into
   [src+0x98..0xa8] @0x180015046-0a6; else copy [filter+4..0x14] @0x180015078-a0.
   BUG (fix #315): exe send 4th args -- ad80: [rsp+0x20]=edx=2 (leftover
   alFilterf param @0x14028aea6) -> dll send gainhf=2.0f; af80:
   [rsp+0x20]=ecx=[dev+0x55c] filter-id int -> dll send gainhf=float-bits of
   small int (~1e-41); a610 x2 + 4 send-clear sites: [rsp+0x20]=r12d/ebp/r15d
   register leftovers, r12d never zeroed in fn -- delta values UNPINNED.
   Send-clear sites pass r8d(aux)=0 with 4th=register garbage: dll loads
   v0=0 aux -> skips lookup, copies DEFAULT filter params into send0 record
   @0x1800154bc -- clear is still a clear (aux 0), gainhf garbage lands in a
   dead record. Direct legs (0x20005) are value-correct everywhere (session747 c2).
   Send records never read back exe-side (no alGetSource3i in exe -- IAT census). */

/* session749 (2026-12-10): EFFECT FACTORY DISPATCH PINNED -- closes #316.
   alEffecti @0x18000a460: lookup eff obj; param 0x8001 @0x18000a517 ->
   support gate: walk @0x1800744e0 stride 0x18, cmp dword+4 vs token
   @0x18000a540; on match cmpb flags @(0x18012b3e0+idx) @0x18000a548;
   nonzero -> 0x180009b90(token) @0x18000a561-63; miss/zero-flag ->
   0xa003 @0x18000a56a (str @0x180074868). Names at +8 NEVER read on
   this path; entry idx is only a flags index. Non-0x8001 params ->
   vtable dispatch @0x18000a598.
   NOTE support-table token mapping vs factory mapping DIFFER; factory
   table @0x1800743d0 (stride 0x10, keyed by token at +0) is authoritative:
   row8 enum=0xc -> getter 0x18003cd30 -> EQ template 0x18012a1e8
   (vt 0x1800f6530: [+0x0]=0x180038100,[+0x8]=0x18003cdb0,
   [+0x10]=0x18003cf80 builder,[+0x18]=0x18003cff0 -> paramtbl @0x1800f62a0
   [+0x10]=0x18003c9e0 EQ setter [session749b]). Slot1 token 12 = live
   EQUALIZER; the "flanger" name at support entry7 is allow-list only.
   dll SHA256 7d477990... re-verified raw session749. */

/* session751-755 (2026-12-10): SUPPORT-FLAGS WRITER PINNED -- closes the
   #317 reopen condition. CORRECTION to the session750 block above: its
   gate gloss ("nonzero flag -> re-init") is INVERTED. Raw alEffecti
   @0x18000a540-55c (session755_out.txt): token match + flags[idx]==0 ->
   je 0x18000a561 (factory 0x180009b90); flags[idx]!=0 -> continue scan;
   end-of-table + token!=0 -> 0xa003 @0x18000a56a; token==0 -> re-init
   unconditionally (r8b path @0x18000a55c). flags==1 means EXCLUDED.
   Support table layout (session754_out.txt (a)): rows at 0x1800744d0,
   stride 0x18: {char name[16] @+0x00, i32 idx @+0x10, i32 token @+0x14}.
   15 rows: eaxreverb/0/0x8000, reverb/1/1, autowah/2/0xa, chorus/3/2,
   compressor/4/0xb, distortion/5/3, echo/6/4, equalizer/7/0xc,
   flanger/8/5, fshifter/9/6, modulator/10/9, pshifter/11/8,
   vmorpher/12/7, dedicated/13/0x9000, dedicated/13/0x9001.
   alEffecti view @0x1800744e0 is the same rows shifted 0x10 (token @+4).
   Writer: fn 0x180026bd0 (.pdata 0x180026bd0..0x180027ddd) excludefx
   block @0x180027b08..0x180027c49: key via 0x18002f1b0 @0x180027b18,
   value split on ',' (0x2c) @0x180027ba3, each token strncmp-matched
   (call *[0x1800727a0] @0x180027c0e) vs names @0x1800744d0.., on match
   flags[idx]=1 @0x180027c1c (r13=0x18012b3e0 @0x180027b88, idx via
   movslq 0x10(%rbx) @0x180027c18). Sole indexed writer in dll (census
   session751_out.txt (e)/(h) + session752: 3 base refs total).
   Registration: sole direct caller wrapper 0x180020e90 @0x180020ea2;
   wrapper lea-registered x5 into guard 0x18012b568 via 0x18006b55d
   (@0x18001d490 alcOpenDevice-path, @0x18001eaf4, @0x18001f8a8,
   @0x1800240d8, @0x1800241e8) = lazy once-init on first device op.
   Exe sets nothing: stormworks64.exe has 0 hits for excludefx/ALSOFT/
   alsoft.ini/default-reverb (session754_out.txt (g)); dll reads them
   itself (ALSOFT_LOGLEVEL etc. in same fn, session754_out.txt (b)).
   Reader 0x180009cb0 (sole caller @0x180027d74): flags[0]==0 -> token
   0x8000 @0x180009d1e; else token=(flags[1]==0) @0x180009d27-2d, then
   0x180009b90. Byte 0x18012b3ee (flags+14) is the trap-error flag
   (writers @0x18002747a/@0x1800275a7, readers @0x18000b450/@0x18000b590),
   NOT a support flag (no row has idx 14). dll SHA256 7d477990...
   re-verified raw session751. */

/* --- session760-763 (2026-12-10): HTTP parse family closed (D-lane; NOT audio) ---
 * 0x1401c73d0 audio_http_status_line_parse {entry .pdata 0x1401c73d0..0x1401c7c19, 2121b}
 *   offsets (rbp-relative temps): in-stream rbx=rdx [rbp+0x30] (c4990 reads [ctx]);
 *   out-struct r9->r14: pw_msvc_string @+0x00 (field1), @+0x28 (field2), int32 @+0x20 (stoi result
 *   via 0x1409ae7b8 @0x1401c7770/0x1401c7a84; 0x64==100 sentinel @0x1401c787a gates 2nd round);
 *   arg r8->rdi: string view ([rdi] ptr, +0x10 len, +0x18 cap, SSO 0x10) for CONNECT check.
 *   frag 0x1401c7730 = field2 stoi+assign leg; frag 0x1401c7940 = field1 re-fetch + stoi leg.
 *   helpers: 0x1401c4990 line-reader (reads byte via [vt+0x18], stops at 0x0a);
 *            0x14093c8c0 status-tag fetch {in: buf rdx, len r8, out vec rbx; null-guards
 *            global [0x140cff590] -> al=0 @0x14093c8ee}; 0x1408d6b80 vec-dtor.
 * 0x1401caae0 audio_http_response_dispatch {entry .pdata 0x1401caae0..0x1401cb111, 1585b}
 * 0x1401c84d0 audio_http_request_build_dispatch {entry .pdata 0x1401c84d0..0x1401c880b, 827b}
 *   chain: 0x14094abf0 (47b frag, sole @0x14094ac15) -> c84d0 -> caae0 x2 -> c73d0 -> {c4990, 93c8c0}.
 *   literals: http:// @0x140b8d6d8 prepend +7 @0x1401c85c8; POST @0x140b8c81c; status regex
 *   (HTTP/1\.[01]) (\d{3})(?: (.*?))?\r?\n @0x140b8dbb0 (TLS once-init @0x1401c74f1, not chased).
 * Census-format note: bare 'call 0xADDR' (objdump) vs '# 0xADDR' (IAT/comment) -- session761
 * used '#'-form for direct calls and got 0; session762 grep bare-form corrected: c73d0=1, c4990=8.
 * Lane note: this family references NO al*/alc* IAT (verified in-body call list session760);
 * keep in D only as the sessions715-721 c7940 closure; no fix minted, no audio claim.
 */

/* session765-768: scene-object logic-audio / tile-zone content fields (vehicle component definitions)
   NOTE: +0x200..+0x22c offsets are SHARED numbers across two classes -- never merge. */
typedef struct audio_logic_audio_def { /* c_scene_object_logic_audio, vt 0x140b78910 slot42 pair 5600/5830, obj >= 0x298 (ctor zeroing to +0x290) */
    void *vfptr;              /* +0x000 vt 0x140b78910 */
    /* ... base scene-object fields 0x1402a7160 ... */
    float range_inner;        /* +0x200 key range_inner @0x140b5f6a8 default 0.0 */
    float range_outer;        /* +0x204 key range_outer @0x140b5f948 default 0.0 */
    float audio_gain;         /* +0x208 key audio_gain @0x140b5f800 default 0.0 (CONTENT default, not settings) */
    int32_t play_duration;    /* +0x20c key play_duration @0x140b5f958 default 0 */
    uint32_t field_210;       /* +0x210 zeroed by ctor @0x1402b5510 (meaning unknown) */
    struct pw_msvc_string start_filename; /* +0x218 key start_filename @0x140b5f698 */
    struct pw_msvc_string loop_filename;  /* +0x228 key loop_filename @0x140b5f688 */
    struct pw_msvc_string end_filename;   /* +0x238 key end_filename @0x140b5f7f0 */
    uint8_t audio_underwater_affected;    /* +0x290 key audio_underwater_affected @0x140b5f968 bool default 0 */
} audio_logic_audio_def;
typedef struct audio_tile_zone_def { /* c_scene_object_tile_zone, vt 0x140b4f278 slot42 pair 15eb0/15fe0, size 0x318 (dtor free @0x140316b6a) */
    void *vfptr;              /* +0x000 vt 0x140b4f278, slot0 0x140316b00 */
    /* ... base fields ... */
    /* +0x200 reverb block via 0x140940ef0 (key set NOT pinned this session) */
    float vec3_204[3];        /* +0x204 size key @0x140b9062c via 0x1401911f0, defaults 0 */
    float outer_scale;        /* +0x210 key outer_scale @0x140b64478 -- COLLIDES in NUMBER with logic_audio +0x210, different object */
    float outer_offset;       /* +0x21c key outer_offset @0x140b64468 (vec3 tail beyond shown fields) */
    float audio_reverb_gain;  /* +0x228 key audio_reverb_gain @0x140b64488 default 0.0 */
    float audio_reverb_amount;/* +0x22c key audio_reverb_amount @0x140b644e8 default 0.0 */
    /* +0x310 embedded ring head (dtor @0x140316b16 lea rdi,[rcx+0x310]) */
} audio_tile_zone_def;
/* session769-778: logic_audio tick consumer + publish chain (closes session765 open end) */
typedef struct audio_logic_audio_runtime { /* runtime sub-object at c_scene_object_logic_audio+0x298, size 0xe8 -> obj end 0x380; vt stamped by 0x1402b6570 @2b6570 */
    void *start_holder;      /* +0x00 holder; [holder+0x48]=buffer_len, [holder+0x4c]=buffer_end sentinels for ratio divss */
    void *loop_holder;       /* +0x08 */
    void *end_holder;        /* +0x10 */
    void *slot_18;           /* +0x18 */
    double pos_x;            /* +0x78 (pos triple from obj+0x68, copied @ start of 2911f0) */
    double pos_y;            /* +0x80 */
    double pos_z;            /* +0x88 */
    float dist_min;          /* +0x90 lerp-clamped vs stack arg; create dist_min */
    float dist_max;          /* +0x94 */
    float gain_smooth;       /* +0x98 tick gain accumulator (clamp01 step) */
    float gain_smooth2;      /* +0x9c (0.1 threshold @bb3f50) */
    float gain_a0;           /* +0xa0 */
    void *stream_a8;         /* +0xa8 stream object; stream_empty check @ end arm via vcall +0x8 */
    float gain_b8;           /* +0xb8 current gain (1.0 init @5e53) */
    float gain_bc;           /* +0xbc end-gain (1.0 init @5e5e) */
    float delta_c0;          /* +0xc0 */
    float delta_cc;          /* +0xcc (1-gain_b8) */
    uint32_t state_d8;       /* +0xd8: 0 idle, 1=start-playing, 2=loop, 3=end */
    uint8_t underwater_e8;   /* +0xe8 flag from publish/ctor */
} audio_logic_audio_runtime;
/* session779: audio_filename_*_b + audio_data + audio_base_pitch + +0x138 gate */
typedef struct audio_vehicle_definition_audio_fields { /* c_vehicle_definition @0x140318e30 load block (def base rsi); all mm_string 0x10 slots except gain float */
    char _pad_148[0x148];
    void *audio_filename_start;      /* +0x148 key @0x140b64810 (session523) */
    void *audio_filename_loop;       /* +0x158 key @0x140b64858 */
    void *audio_filename_end;        /* +0x168 key @0x140b64840 */
    void *audio_filename_start_b;    /* +0x1c0 key @0x140b64898 -> @0x140319338 NEW */
    void *audio_filename_loop_b;     /* +0x1d0 key @0x140b64880 -> @0x1403193a1 NEW */
    void *audio_filename_end_b;      /* +0x1e0 key @0x140b648c0 -> @0x14031940a NEW */
    float audio_gain;                /* +0x238 key @0x140b5f800 default 0.0 via 0x1408f3de0 */
} audio_vehicle_definition_audio_fields;
typedef struct audio_scene_object_gate { /* base c_scene_object @0x1402a6a00/2a6c50 ctors; +0x138 parent/gate ptr probed by tick slot44 */
    uint32_t field130;               /* +0x130 publish-enabled dword (ctor 0 @2a6b25/2a6d7f; 7670 gates on !=0) */
    void *parent138;                 /* +0x138 set by slot43 0x1402a7670 @2a76ad (vcall [r9] result) or ctor 0 @2a6b40/2a6d9a */
    double world_matrix_140[16];     /* +0x140..+0x1c0 identity-ish (1.0 diag @3ff0... in ctors); refilled by 7670 16-qword copy @2a7770 and by 2a77b0/2a6f90 child walk; NOT the value compared by tick (tick only tests +0x138!=0) */
    void *children_1c0;              /* +0x1c0 ring ptrs; count +0x1d0, head +0x1cc, cap/div +0x1c8 (2a77b0 walk) */
    uint32_t child_head_1cc;         /* +0x1cc */
    uint32_t child_cap_1c8;          /* +0x1c8 divisor */
    uint32_t child_count_1d0;        /* +0x1d0 */
} audio_scene_object_gate;
/* indicator component audio descriptors (0x1403e8110 bit1): +0x200 dec_point int, +0x208/220 min/max via 0x140908240, +0x350 audio_data string, +0x360 volume f32 def1.0, +0x364 pitch f32 def1.0, +0x374 infrared byte; 3f8900 fluid/rsc: +0x930 audio_base_pitch f32 def1.0 */

/* session780: _a/_b registration + audio_base_pitch consumer */
typedef struct audio_definition_audio_registration { /* c_vehicle_definition via edc0 tail x6; six independent len!=0 gates, no a/b selection branch */
    char *out_178;  /* +0x178 <- def+0x148 audio_filename_start  @0x14031ef65 (gate [def+0x150]!=0) */
    char *out_190;  /* +0x190 <- def+0x158 audio_filename_loop   @0x14031ef8e (gate +0x160) */
    char *out_1a8;  /* +0x1a8 <- def+0x168 audio_filename_end    @0x14031efb7 (gate +0x170) */
    char *out_1f0;  /* +0x1f0 <- def+0x1c0 audio_filename_start_b @0x14031efe0 (gate +0x1c8) */
    char *out_208;  /* +0x208 <- def+0x1d0 audio_filename_loop_b  @0x14031f009 (gate +0x1d8) */
    char *out_220;  /* +0x220 <- def+0x1e0 audio_filename_end_b   @0x14031f032 (gate +0x1e8) */
} audio_definition_audio_registration;
/* audio_base_pitch consumer (fluid mega-tick 0x1403f1fa0, r14=obj): [obj+0x930]*[obj+0x8f8] -> xmm7 @0x1403f31e9/@32e4 -> [rsp+0x20] stack arg to 0x140290f90 @0x1403f320f (ecx=[r14+0x7f0]) and xmm2 to audio_emitter_update_pitch 0x14028ff10 @0x1403f323e/@3339 (ecx=[r14+0x7f0]/[r14+0x6f0], xmm3=0) -> stored [emitter+0x94] @0x14028ff98 as crossfade weight for 0x140290020 xmm2; NEVER AL_PITCH (0x1003 census=5, none here). Serialize default 1.0 unclamped (0x1403f8900 @0x1403f8b56) flows into gain product; dll gain arm accepts >=0, mixer clamps [0,1]. */

/* session781: OpenAL IAT completeness (289 sites / 49 .pdata rows / 43 named entries; 6 unnamed rows = fragments, see below) */
typedef struct audio_openal_iat_entry_781 { /* IAT 0x140a97748..0x140a97840, 32 imports from OpenAL64.dll (pefile); census session781_out.txt: alGetError 128, alSourcei 36, alSourcef 29, alSourceStop 19, alGetSourcei 10, alSource3i 8, alDeleteBuffers 7, alSource3f 6, ... alcOpenDevice/CreateContext/MakeCurrent/Destroy/Close/GetIntegerv 1 each. Zero orphan sites (every site resolves to a .pdata row). Frag rows (NOT entries): 0x1401a9a37 (in a9a10), 0x1401a9c52/0x1401a9cf2/0x1401a9f40 (in poolB c40), 0x1408ecd74 (in ecd40 family), 0x1408ece19 (in ecde0 family). No dynamic al*/alc* lookup: exe GetProcAddress(IAT 0x140a97500, 101 sites) full census session834 (bands: egl/gles 17, wgl 7, win32-init 17, osmesa 7, crc-sync 42, misc 7, other-early 2, crt-late 2 = 101) -- zero OpenAL (session834_out.txt 92/92; supersedes the raw '102 sites' count, which included a non-call comment match); raw counts of alSourcePlay/alcOpenDevice string bytes in exe = 1 each (import name only). */
    void *fn_ptr; /* +0x00 IAT slot */
} audio_openal_iat_entry_781;

/* session782: holder-cell layout + 27e4b0 caller census + positional-play ctor + fluid vtable slot */
typedef struct audio_holder_cell { /* 0x18 stride; written by a980 @0x14031aa63-94 (both arms) + game v16 @0x14084c4e8-528; released via 0x1408d9470 on +0x10 */
    char *name;        /* +0x00 copied from result [result+0] if [result+0xc]!=0 */
    uint32_t len;      /* +0x08 = [result+0x8] */
    uint32_t cap;      /* +0x0c NOT copied from result (17ca10 alloc on cell) */
    void *subobj;      /* +0x10 assign 0x1408ecde0(rcx=cell+0x10, rdx=result+0x10) -- refcounted holder sub-object, NOT a bare AL id */
} audio_holder_cell;
/* def-side cells (edc0 lea rdx): +0x178 start / +0x190 loop / +0x1a8 end / +0x1f0 start_b / +0x208 loop_b / +0x220 end_b -- stride 0x18 matches cell. Runtime playback CONSUMES the +0x10 subobj via the positional-play family (positional_play_by_name 0x140289bb0 -> 27e4b0 lookup @0x140289c37; 0x14028b2e0 ctor alloc 0x70/head @0x14028b363/gain[+0x38]/pitch[+0x30]/rolloff[+0x34]); the six out-slot CONSUMER fns (which emitter instance plays which slot) were NOT isolated this session -- holder-offset census is whole-exe noisy (234 lea-fns, mostly serialize/ref-delete arms: 3176a0 zero-init-delete, 8846d0 dtor-release, 3b6c4c/6a2120/3e842a/thunk-spam false positives). publish_copy 0x1402b5c10 (logic_audio) registers THREE cells from [r14+0x218/228/238] names @0x1402b5c94/ce5/d36 (r8=rbx+8 keys) -- a DIFFERENT class (logic_audio), NOT the vehicle-def out-slots; do not merge. door cells on game state: [r14+0xce770]=stormworks_door_open_03.ogg @0x140b85390, [r14+0xce788]=_02.ogg @0x140b85418 (v16 @0x14084c4e0/c5bb); play select by [r12+0x1c]!=0 @0x14085faae-bd -> 28b2e0 @0x14085fb0d (78 callers exe-wide -- generic ctor, not door-private). */
/* fluid vtable: 0x1403f1fa0 sole qword @0x140b14c08; neighbours 0x1403f8900 @0x140b14b10 (serialize), 0x14032dxxx run @0x140b14c20.., one-off 0x1403f1f90 @0x140b14b80; NO COL qword in +-0x200 backward scan (all .text ptrs) -> class name unpinned. [reg+0x930] movss x6 exe-wide: fluid x2 + serialize x1 + foreign x3 (481e4d read, 48d363 write +=, 7cde92 read) -- foreign bases are other classes, do not merge. */

/* session784 CORRECTION: 0x1403f1fa0 (23044b) + 0x1403f8900/8932 serialize are c_scene_vehicle_component_water (vt 0x140b148b0 slots 107/76; ctor 0x1403f0a30 installs @0x1403f0a6e; COL 0x140be70b0 TD .?AUc_scene_vehicle_component_water@@; CHD 0x140be8ca0 base-array 0x140bdccb8 PMDs ce2048/cd3f60/cca858/cda4f8). Prior TYPES/session780 'fluid' naming for these two fns is SUPERSEDED -- audio bytes ([obj+0x930] x [+0x8f8] -> 28ff10 [emitter+0x94] blend weight, never AL_PITCH) stand verbatim. Embedded [this+0x148]/[this+0x180] vt 0x140b72620 = c_vehicle_fluid_slot (COL 0x140bd12b8, 6 slots) -- separate subobject, do not merge with the water object. */

/* session785: 0x14028ff10 xmm2 provenance + 0x140290020 xmm2 fate.
   ff10: [emit+0x90]=xmm1 gain (clamped caller-side), [emit+0x94]=xmm2 RAW @0x14028ff98.
   All 34 ff10 call sites define xmm2 before the call (session785_out.txt):
   33x movaps from live regs (xmm6/7/8/9/10/11/12/13/14/15) + 1x movss 1.0f [0x140bb434c] @0x1403429f1.
   290020: xmm11=xmm2 @0x140290062; mulss @0x140290940/@0x140290a82/@0x140290b9f into [chan-holder+0x38]
   gain slots; @a82 mul is post-clamp. Third site @0x1403e8fbd: xmm2=fade weight xmm7 (indicator).
   No AL_PITCH in either body. Do not cite [emit+0x94] as pitch without a caller that writes AL_PITCH. */


/* session786 (2026-12-10): vehicle-definition audio out-cells + registration
   chain + play-consumption negative. Object = c_vehicle_definition (0x2d10,
   ctor 0x1403176a0 ..0x140317f2c; J identity concurs, B tick_state gloss
   superseded for the audio fields -- do not merge with tick +0x738 subobj).
   Fields (offsets from def base; loader strings via 0x140318e30 session779,
   out-cells via ctor + edc0):
     +0x148/+0x150  mm_string audio_filename_start    (ptr/len)
     +0x158/+0x160  mm_string audio_filename_loop
     +0x168/+0x170  mm_string audio_filename_end
     +0x178         holder cell out_start   {char* name; u32 len; u32 cap; void* subobj@+0x10}
     +0x190         holder cell out_loop    (same 0x18 shape)
     +0x1a8         holder cell out_end
     +0x1c0/+0x1c8  mm_string audio_filename_start_b
     +0x1d0/+0x1d8  mm_string audio_filename_loop_b
     +0x1e0/+0x1e8  mm_string audio_filename_end_b
     +0x1f0         holder cell out_start_b
     +0x208         holder cell out_loop_b
     +0x220         holder cell out_end_b
     +0x238         float audio_gain (loader default 0.0 @0x14031943b)
     +0x240/+0x248/+0x250  ring header {arr, mod, count} (edc0 ring-entry leg f037+)
   Ctor init (rsi=0): each cell lea+zeroed+17b550, subobj zeroed; cell addrs parked
   [rsp+0x38..0x90] for reset leg. Registration chain (sole path):
   ctor 3176a0 -> init 318220 @3182d8 -> postinit 31e330 -> edc0 31edc0 @31ec74
   -> a980 31a980 x9 (x6 straight-line + x3 ring-entry) -> 27e4b0 file arm.
   Play consumption (session786 filtered censuses, session786_out.txt):
   play-adjacent (+-25) = 10 hits, all other-struct; lea-to-play = edc0 x6 only;
   b2e0 r8 (78 sites) ZERO slot disps; 289870 rdx (40 sites) always stack temp;
   3660 +0x190 hit = UI button field (different struct). Verdict: name/library-
   keyed consumption only (registrations populate holder map; players query by
   name/ID); computed-base (add r8,imm x23) base-provenance NOT traced -- do
   not claim cell-direct playback without tracing one such base to def+0x178. */

/* session787 (2026-12-10): b2e0 r8 computed-base discharge (session786
   finding-3 bound closed). r8 = SOURCE library entry {mm_string@+0x00,
   len@+0x08, cap@+0x0c, holder*@+0x10} copied into new chan+0x00 by
   0x140288fc0 (.pdata ..0x14028902c; sole callee of b2e0 @0x14028b363):
   string copy 17ca10/9a1120 + holder assign 8ecde0(&dst+0x10,&src+0x10)
   @0x140289013. b2e0 then reads entry+0x10 chain: freq [[entry+0x10]]+8
   @0x14028b39d-b3ae -> [chan+0x3c]=(int)(freq*pitch_mult); frames
   [[entry+0x10]]+4 -> [chan+0x4c]. Extended 60-insn chase, all 78 sites
   (session787_out.txt):
     36x lea r8,[base+disp] -- ZERO disp in {178,190,1a8,1f0,208,220};
        ring forms [rdi/rsi/rax/rcx + idx*8] x19 (idx*0x18 via 288f30
        mul/shl legs), lane fields [r13+0x30/0x18] x3, [rdi+0x30/60/48/18]
        x4 (blend 2911f0), [rdi+0x5d8/6b8/1380/1398] door/component slots.
     23x add r8,imm|reg -- imm 0x558..0x2f60; bases are [rcx+0x48]
        descriptor loads (@0x14035185d/load [rcx+0x48] + 0x6c0), [rdi+0x480]
        (@0x14035514d), [rsp+0x70] holder (@0x1403c2549) etc. -- NEVER a
        definition object (def ctors: heap 0x2d10 alloc x2, stack x2,
        embedded+0x1758 x1; def-init chain 317f30->318220->31e330->edc0
        passes the DEF pointer end-to-end, never a b2e0 entry pointer).
     11x mov r8,reg -- rax from 288f30 ring-entry lea (mega x5 @0x140865fxx,
        rcx=[r13+0x138a8] library base + id*0x18 via 288f37), rax from
        [r14]/[rcx] holder-chain loads (@0x1408666a8/68be/69ae/6bad),
        rax from 0x140289f30 return (@0x1403f5d12 water tick).
      8x homed -- r13/rdi/rax/rsi homed in fn heads (290020 cluster
        r13=entry ring @0x14029006x; 290e40 r8=ringwalk [r10+0x20]+idx*0x20
        @0x140290ebc-c4; 2921f0 rdi=arg entry; water r12 homed).
   Verdict: ZERO of 78 reach def+0x178..+0x220. The six def cells are
   registration-side only; playback is name/library-keyed (289bb0->27e4b0)
   or ring-entry-keyed (289870 id+2), never def-cell-direct. Do NOT
   re-census +0x178..+0x220 displacements for playback (bounds now
   complete: disp census s786, lea census s786=6 edc0-only, base chase
   here). ac300 FIRST-vs-SECOND re-pinned: ticket queue (add r8,0x20
   stride loop, cmp ecx,0x18) FIRST scan [rbp+0x38] inactive-byte
   @0x1401ac397; SECOND scan [rbp+0x20]+0x18 holder-match @0x1401ac3b0;
   both loops test ecx<0x18 with ecx starting 0 -- loop bounds identical,
   slot-0 steal @0x1401ac3c9 only when both scans return slot 0.
*/

/* session788 (2026-12-10): bulk-preload slot map COMPLETE + footstep/elevator
   playback closure. Full decode (session788_out.txt): 506 iterations of
   0x14027e980 (row ..0x140288f2b, 42411b), 505 distinct 0x18 slots
   0x18..0x2f58 holder-relative, each written once; idx0 writes holder+0x00
   (mov rcx,rdi @0x14027e9de -- no lea). Holder >= 0x2f70 bytes; hash header
   @+0x2f70 (buckets+0x70/mod+0x78/base+0x7c/count+0x80) sits immediately
   after the last slot cell (0x2f58+0x18=0x2f70) -- array then header in one
   embedded object; menu/game holders are DISTINCT objects (session85).
   File-order anomalies (compiler block reorder of fx6): idx5 +0x90 dup
   interact before idx6 +0x78 continues; idx57-60 fx6 @+0x2ee0..2f28 then
   fx2 resumes +0x558; idx155/156 fx6 @+0x2f40/2f58 then creature +0xe28.
   27e4b0 (554b) copies name->out-entry and RETURNS it (rax=rsi @0x14027e63e);
   it stores ONLY cell-len [rbx+8] @0x14027e5d7 + out [rsi] @0x14027e5da/e8 --
   never a holder slot. Bulk slots are a PARALLEL cached-name array; the
   hash at +0x2f70 is what 289bb0 probes by name (sole caller 0x1402ded20
   @0x1402dee28, r9=[rbx+0x68] sound obj name, rcx=rsi positional mgr).
   Footstep leg (owner 0x1403fd610 ..0x1403fdd39, class UNPINNED): tick
   accumulator [this+0x33c] wraps at 1.0f, idx=tick%10 (0x55555556 @0x1403fd8d4),
   entry=holder+0x20+((idx+0x70)*3)*8 = holder+0x2e8+idx*0x18 (stride form,
   disp census blind to it), b2e0 @0x1403fd94a with rcx=[this+0x2e8] (COMPONENT
   field, coincidental disp). Dry set played random-of-10 per wrap. WET set:
   10 files on disk, 0 exe byte-refs (raw count 0 each), 0 bulk entries --
   dead content (or mod/XPath-only); do not claim wet/dry surface switch.
   Elevator slots (+0x2a0/0x2b8/0x2d0): NO holder-relative reader found
   (add-reg,0x20 census: 1188 sites, 2 slot reads, both math fns -- session788d);
   play-adjacent disp hits were component-field coincidences (0x1403e8fcf
   indicator fn [rdi+0x2b8] ptr +0x14 float mul @0x1403e91cc; 0x1407f6c10
   [rdx+0x2b8] flags test al&0x40 @0x1407f8487). Elevator playback, if any,
   is name/hash-keyed (289bb0 shape) or via a computed stride not in the
   footstep form -- UNPROVEN, do not claim a leg. Exe-only strings outside
   bulk (32): crash_large/small x8, door_open_02/03, warningalarm, siren,
   whistle, lightning x14 (referenced elsewhere / by-def, not bulk).
   On-disk-not-in-bulk: 376 (61 music tiles + 315 by-def/XPath/computed).
*/

/* session789 (2026-12-10) CORRECTS session788 block above: (1) footstep owner
   0x1403fd610 class = c_scene_vehicle_component_torque (slotVA 0x140b71c88,
   vt 0x140b71930 idx107, COL 0x140be27b0 TD .?AUc_scene_vehicle_component_torque@@).
   (2) Footstep slot math: r8=argbase([rsp+0x188])+0x20+(idx+0x70)*24 =
   argbase+0xAA0+24*idx -- SESSION788's 'holder+0x2e8+idx*0x18' is WRONG
   (0x20+0x70*24=0xAA0 not 0x2E8). argbase holder-relation UNPROVEN.
   (3) Elevator: stride-triple scan (fixed, footstep control K=0x70 found):
   127 play calls scanned, 4 triples total, 0 elevator-form (slot0 in
   {0x2a0,0x2b8,0x2d0}); exe-wide elevator-form triples = 0. Form arithmetic:
   with +0x20, slot0=0x20+24K: elevator slots need K=26.67/27.67/28.67 (never
   integer); without +0x20: 28/29/30 but no site uses it. Elevator playback
   remains UNPROVEN (name/hash-keyed only if live). Wet set: raw count 0 for
   all 10 filenames and bastnames (session789 V4) -- stands. */

/* session790 (2026-12-10): torque slot107 arg20 traced to bulk holder; 'footstep'
   identity for 0x1403fd610 REFUTED (session788/789 gloss corrected again).
   Dispatch: tick_all_vehicle_components 0x14054bb20 (.pdata ..0x14054c7d6) sole
   call [r10+0x358] @0x14054c1b6 (whole-text census 1). Chain: world_tick_all
   0x1405ebd20 r13=rcx app @0x1405ebd9f; [rsp+0x40]=lea [r13+0x17c8] @0x1405eea7f
   (tick_all arg9) -> spill [rbp+0x1e0]->[rbp+0x18] @0x14054bbb5 -> dispatch
   [rsp+0x98]=[rbp+0x18] @0x14054c120 (torque arg20, callee [rsp+0x188]: push rdi;
   sub rsp,0xe0). argbase = app+0x17c8 = vol-state EMBED; holder = embed+0x20.
   Torque r8 = embed+0x20+(idx+0x70)*24 = holder+0xA80+24*idx (0x70*24=0xA80;
   embed-rel slot0 0xAA0). Bulk idx116..125: crank_squeak_1..4, steam_hiss_loop,
   speargun, pistol, smg, rifle, gunshot_0. foot_dry_00..09 (holder+0x2E8..,
   idx31..40) NOT played by torque via this leg; their player remains UNPINNED
   (consumption, if live, is 289bb0 name-keyed or another fn). Do NOT cite
   torque as the footstep player. Other torque args: arg5=[veh+0x718],
   arg6=&[veh+0x720], arg16=world [rsp+0x58]=app+0xBAEF0 spill. */

/* session791 (2026-12-10): foot_dry player census -- NEGATIVE, no static player.
   289870 grid: entry(rcx,id) = rcx+(id+2)*0x18 (@0x14028989c-a7); with rcx=embed
   (app+0x17c8) entry = &cell(id)+0x10, cell(k)=holder+k*0x18 (holder=embed+0x20);
   ac300 reads holder word [entry+0x10] (@0x1401ac3ec/@0x1401ac3f7-407), so id plays
   bulk cell id exactly. Foot cells idx31..40 need id 29..38. Census (session791_out.txt):
   289870 immediates {1,2,3,4,5,6,7,8,83,85,134}; env subchannels seeded ids 10..27
   (28da40: L1 10..15, L2 22..27, L3 16..21 -> 28d120 sub+0 -> 289fb0 [rcx] -> 289870);
   mega 765ca0 tables {500..503} (tortoise_alert) + {54,55,56} (injury/pain);
   289a10 sole caller chain = lightning 2c8ab0 (ring +0x50..0xd8, thunder);
   ac300-direct (splash field, 1e3660 UI-button fields) = field entries, not bulk.
   Dynamic ids [r12+8] @7936d9 / [rbp+0x70] @7c2bb6 have no static 29..38 path.
   Conclusion: foot_dry_00..09 (holder+0x2E8..0x3C0) have NO proven static player;
   if live, playback is name-keyed (289bb0/27e4b0) -- UNPROVEN. Do not re-census. */

/* session792 (2026-12-10): shipped-audio census (disk vs exe vs defs), no code.
   Disk: 887 files / 76,188,377 B under rom/audio (881 .ogg + 5 music XML + attributes.txt).
   Refs: 505 distinct bulk-preload paths (27e980, session788) + 61 XML tile files (5 playlists)
   + 32 exe-only paths (537 exe audio strings total) + 176 def-XML-referenced .ogg (buzzer.xml etc.).
   Missing-on-disk: bulk 0, exe-string 0, XML-tile 0 (session792_out.txt cats B/C/E).
   True orphans (basename nowhere in exe strings nor any shipped text file): 107 .ogg / 11,774,751 B
   (session792b_out.txt): fx3 37, fx2 35, footsteps wet 10, propulsion 8, fx4 7, fx 5, creature 2,
   ui 2, fx6 1. Largest: stormworks_lappingwater_loop 1,350,617 B, horror_ambience_1 899,276 B,
   boathittingwater_loop 760,332 B. These are never loaded (no preload cost, NOT a perf fix);
   shipped dead weight / authoring leftovers. Bare-name exe strings = '.ogg'/'.wav' suffixes only,
   so no 289bb0 bare arm reaches them. attributes.txt = CC-BY credit for tree_fire.ogg (not audio).
   Do NOT re-census disk/exe/defs for orphans; reopen only if a shipped def/XML gains one of the
   107 basenames. */
/* session793 (2026-12-10): shipped .ogg format census vs exe codec assumptions, no code.
   Parse: pure struct walk of all 881 .ogg (OggS pages + Vorbis id header + comment header).
   Uniformity: ALL 881 files version=0, blocksize byte=0xB8, framing_bit=1, brmax=brmin=0,
   brnom>0, vendor='Xiph.Org libVorbis I 20150105', exactly 1 comment (encoder=...).
   Channels: 95 mono (ALL in audio/fx4/) + 786 stereo; rates 606@44.1k + 275@48k (space_theme
   tiles 10@48k, creature set mostly @48k, rest mixed). Durations via granulepos: 0 parse
   errors, 0 missing durations, total 3057s; 9 files <0.1s (start/click transients, normal).
   Joins (session793e): bulk 505 distinct = 74 mono (fx4) + 431 stereo, 0 missing on disk;
   bulk decoded PCM = 181.2 MB (26.2 MB on disk); music tiles 61 (all stereo, disjoint from
   bulk) PCM = 157.4 MB; all-disk PCM = 515.4 MB. Exe side: a9550 format select
   @0x1401a96b8/96c9 handles ch==1||ch==2 exactly = shipped range -> MONO16/STEREO16 upload
   correct for every shipped file; ch>2 fallthrough is mod-only (fix #6 family unchanged).
   Music tile data_size in the 5 XMLs == granule-decoded PCM bytes for all 61 tiles (verified
   byte-exact session793): tile advance math agrees with the embedded decoder.
   Decoder: embedded Vorbis in exe (0x1400cb460 wrapper + 0x1400c7940/0x1400c7730/0x1400c9ff0/
   0x1400cb3b0 inner) -- exe imports NO vorbis DLL; OpenAL64.dll imports no ogg/vorbis either.
   Do NOT re-census formats; reopen only if a shipped .ogg gains ch>2, a new rate, or a
   non-libVorbis vendor, or a future exe build drops the embedded decoder. */


/* session794 block: Wine minidump parse rules + crash.dmp (149253B, Wine 11.0) fault pin.
   ThreadList entry 48B {ThreadId,SuspendCount,PriorityClass,Priority,Teb(8),Stack{Start(8),Size(4),Rva(4)}@+24,ThreadContext{Size(4),Rva(4)}@+40}.
   ExceptionStream {ThreadId(4),align44,EXCEPTION_RECORD64(152)@+8,LOCATION_DESCRIPTOR(8)@+160}; ExceptionAddress@record+16, params@record+32, ctx descriptor@stream+160 (1232B@RVA 0x24235 here). ThreadList ctx copy is dump-time, NOT at-fault.
   Fault: tid1272 AV READ(-1) @0x14074dba7 in owner 0x14074c470..0x14074e016 (0 al* calls; listener in 0x1407425a0 instead). Rip==FaultIP, Rsp=0x91fe860, Rbp=0x91fe960 (in-stack rspOff 0x15f0/rbpOff 0x16f0).
   Audio threads healthy at dump (tids 364/396/400 OpenAL64 stacks, 388 mmdevapi). OpenAL64.dll = Soft 1.20.1 ts1589187156 sha256 7d477990...147c. See session794j_out.txt. */
/* session795 block: device/mixer sample-rate pin (exe base 0x140000000; dll base 0x180000000).
   Device object (OpenAL64.dll): +0xc = rate_hz (seeded 44100 = 0xac44 at 0x18001d5c8 alcOpenDevice,
   0x18001f99c, 0x180024bb9 config-reopen; +0x10 update_period_ms=0x372=882, +0x14=0xa56=2646 mxframes,
   +0xa0=0x100, +0xa4=0x40 block_frames; backend may override +0xc unless r8d==2 arms @0x180023d86/dc2).
   alcGetIntegerv @0x18001e990 -> GetIntegerv worker 0x180023850 dev branch (dev=[rcx+8]==2):
   0x1007 (ALC_FREQUENCY) -> [dev+0xc] @0x180023d7c-7f; 0x1008 -> [dev+0xc]/[dev+0x10] @0x180023da4-7;
   0x1009 -> gated ALC_INVALID_DEVICE @0x180023dcb; 0x1010 -> [dev+0xa8] @0x180023ddf, 0x1011 -> [dev+0xac] @0x180023dec;
   jt @0x180024028 (decoded session795). 0x20003 (MAX_AUXILIARY_SENDS) arm @0x180023f91-99 -> [dev+0xb0]
   (the exe's sole query target; result discarded exe-side in dead [rsp+0x30]).
   alBufferData @0x180007000 -> inner 0x1800070a0 -> 0x180006660: gates freq<1 reject (0x180007189 cmp $1),
   freq&0xfffffff0!=0 reject (0x1800071b8), freq&7==4 reject (0x1800071dc-1e) -- 44100=0xAC44 and 48000=0xBB80
   both pass (0xAC44&0xF0=0x40 -> gate fires only when (freq&0xfffffff0)!=0 on the [rsp+0xb8] copy; see session795
   finding 4 for the slot arithmetic note); format table @0x180073a70: 0x1101->{ch0,bps1}, 0x1103->{ch1,bps1}
   (session795 pefile read); buffer_obj +0x18 = freq stored @call 0x180011111 copy to voice +0x2dc.
   Mixer (owner 0x1800294d9..): step = (float)[voice+0x2dc]/[dev+0xc] @0x18002a8f4-a902 * pitch @0x18002a90b,
   comiss >255.0f [0x1800f4a10] -> 0xff000 clamp @0x18002a918, else *4096.0f [0x1800f4a14] -> cvtss2si -> [voice+0x2f4] @0x18002a935.
   Voice +0x2dc re-seeded 1.0f (0x3f800000) each block @0x18002b06e (ratio=1 fallback when unbound).
   alGet* seconds @0x180011890: 0x1024 -> ([voice+0x2c4]*1/4096 + [voice+0x2c0])/... @0x180011a83-a81; the pitch
   product in the mixer is the resample-ratio consumer (session604 step walk). Exe side: ZERO $0xac44/$0xbb80
   immediates whole-text; poolC refill threshold 0x1aeaa0=44100*4 @0x1401ab176 (9.1875s @48k stereo vs 10.0s @44.1k).
   See session795_out.txt. */

/* session796 (2026-12-10): OpenAL Soft mixer distance-model select CLOSED (exe base
   0x140000000, dll base 0x180000000). Dispatches session738's open r14-base question.
   Mixer owner 0x180029480 (sole direct caller 0x18002d8de, gated [voice+0x84]!=0):
   rcx=[rdi+0x10] voice, rdx=&[voice+0x10]? -- r13=rdx at entry (0x1800294dd mov rdx,r13)
   is the ALsource object; rax=[r8+0x240] is ctx, r14=ctx+0x250 @0x1800294d2.
   Per-source: REF=[src+0x1c]=1.0 @0x180010ac2, MAX=[src+0x20]=FLT_MAX @0x180010ac9,
   ROLLOFF=[src+0x24]=1.0 @0x180010ad0, pd=[src+0x64]=0 word @0x180010b0b (bp=0),
   model=[src+0x68]=0xd002 @0x180010b0f. Ctx: [ctx+0xec] birth 0xd002 @0x18002196a,
   alDistanceModel stores ecx->+0xec @0x18001ae49 after validate {0,0xd001..0xd006}
   (lea -0xd001; cmp 5; jbe / model==0 @0x18001ae00-0d); [ctx+0xb0] (=r14+0xb4 field)
   = ctx pd byte (ctx-init zero; positive-definite flag).
   Select @0x180029c29-c3c: cmp b,[ctx+0xb0],r15b(0); je -> ecx=[ctx+0xec] @0x180029c3c;
   jne -> ecx=[src+0x68] @0x180029c36. I.e. pd-equal (both 0 at birth) -> CTX model;
   pd-differ -> per-source model. [src+0x64] writers (dll-wide): birth word 0 @0x180010b0b,
   0x202 setter byte setne(val) @0x180014727 (validate n==1||n==6, val<=1), copy-helper
   verbatim movzbl @0x180015a23-27. [src+0x68] writers: birth 0xd002 only (exe never
   writes; no AL_SOURCE_DISTANCE_MODEL param exists in exe vocabulary session314).
   Exe 0x202 writes (5, session796 census): init A=1 @0x1401abd29-38, B=0 @abd92-9d,
   C=1 @abdd8-e5, D=1 @abe49-58, tail2 grab 0 @aadd8-e2. Hence poolA/C pd=1 -> per-source
   0xd002 with REF=1/MAX=FLT_MAX -> factor identically 1.0 (session738 finding 1 stands:
   c390 sole falloff; poolA never receives trio writes). PoolD tail1 (no 0x202 write,
   keeps init pd=1) -> per-source 0xd002 inverse-clamped REF/(REF+rolloff*(clamp-REF))
   @0x18002a202-41 with REF=0.2*range, MAX=range, ROLLOFF=1.0. PoolD tail2 (pd=0) ->
   ctx arm [ctx+0xec]=0xd003 LINEAR @0x180029f08: max(1-(dist-REF)*rolloff/(MAX-REF),0)
   @0x180029f51/f5a (MAX==REF ucomiss eq -> gain=REF @0x180029f28-2b). PoolB pd=0 ->
   ctx 0xd003 LINEAR but REF=1/MAX=FLT_MAX -> factor ~1.0 (1-(dist-1)/(FLT_MAX-1) ~ 1).
   So alDistanceModel(0xd003) @0x1405e7bb2/@0x1405f5c9f is LIVE for pd==0 sources
   (tail2 voices, poolB) and DEAD for pd==1 sources (poolA/C, tail1 voices) -- #188 is
   now two curves, not one: tail1 inverse-clamped vs tail2 LINEAR (agree at REF=1.0;
   at MAX: 0.2 vs 0.0). Do NOT re-derive the select; live loudness measure still gates
   any curve-removal proposal. Absolute-vs-relative position ([src+0x64] dual role):
   pd=1 also means listener-relative dll-side (position transform @0x180029acd branch).
   See session796_out.txt. */

/* session797 (2026-12-10): OpenAL Soft mixer GAIN consumer pinned BOTH populations
   (dll base 0x180000000). Setter (inner 0x180013550): GAIN 0x100a -> [src+0x04]
   @0x18001376b, only neg/NaN gate (jb @0x18001375b-65), NO ceiling -- the 360.0
   const [0x180076188] belongs to the 0x1001 arm @0x180013614 (->[src+0x14]) only.
   MIN_GAIN 0x100d -> [src+0x0c] @0x180013849, MAX_GAIN 0x100e -> [src+0x10]
   @0x18001388c, same gate. Src birth (0x180010a10): pitch=1.0 @0xa93, gain=1.0
   @0x180010ad7 (movq qword), min=0 @0x180010adf (mov ebp), max=1.0 @0x180010ae2,
   REF=1.0/MAX=FLT_MAX/ROLLOFF=1.0 @ac2/c9/ad0. Exe never writes 0x100d/0x100e
   (session797 census 0/0) and has NO alListenerf import: listener gain [ctx+0x280]
   stays birth 1.0 @0x180021a9b forever; 0x20004 (MPS) cell [ctx+0x284] birth 1.0
   @0x180021aa5, arm @0x18000ed68 bounded [FLT_MIN,FLT_MAX] -- the two alListenerf
   arms share the ctx cell pair, neither reachable from the exe.
   Mixer centre 0x180029480 (r13=src, r14=ctx+0x250): clamp @0x18002a459-487
   xmm0=maxss([src+0x0c],.) then minss([src+0x10],.); * [src+0x98] @a48b (stereo-pair
   1.0 at birth-copy) * listener [ctx+0x2f0]=[r14+0xa0] @a468/a494 (copy of
   [ctx+0x280] @0x18002852b); >1000.0 -> 1000.0 store @a49d else product @a4a6;
   per-channel loop @a504 repeats maxss/minss; aux path @0x18002a7d4 multiplies
   [aux+0x04] by [src+0x04] with only a minss-vs-1000 backstop.
   Mixer centred 0x18002b230 (rdi=src, rbp=[r8+0x240]=ctx, r14=ctx-holder):
   IDENTICAL clamp @0x18002b366-379 (maxss [rdi+0x04] floored at [rdi+0x0c],
   minss [rdi+0x10]) * [rdi+0x98] @b381 * [ctx+0x2f0] ([r14+0xa0] after add
   @2b358) @b389, inline 1000-cap @b392/39c; per-channel loop @2b3d0 multiplies
   by listener then minss-vs-1000. Dispatch @0x18002d8bc/e5: [voice+0x84]!=0 ->
   29480 else 2b230 (1 caller each, census session797). [voice+0x2f0]=1 qword
   @0x18001115d is voice MOTION gain, NOT src gain -- do not merge. Net: every
   exe gain >1.0 (manual 1.5..4.5x voice lift, slider products) is hard-clamped
   to 1.0 in BOTH populations; the #188 ceiling term is now proven pool-wide.
   See session797_out.txt. */

/* session798 (2026-12-10): play_once name-play failure legs pinned end-to-end
   (chain: broadcast 0x1408cacf0 slot37 'call [rax+0x128]' @0x1408cad42 ->
   ded20 0x1402ded20 -> 289bb0 0x140289bb0 -> lookup 0x14027e4b0 -> ac300
   0x1401ac300 -> a9aa0. Sole direct caller of 289bb0 = ded20 @0x1402dee28
   (census 1); broadcast callers = 2 (@0x1407be830 rcx=[rdi+0xa8] r9=[rdi+0x74a0]+0x17c8
   r8=[rdi+0x98]+0x50; @0x1407d702b rcx=[rsi+0x8f0] r9=[rsi+0x70]+0x17c8 r8=[rsi+0x448]).
   289bb0 entry derefs UNGUARDED: [rdx]=0 @0x140289be7 (out holder), [r9+8] @0x140289c01,
   [r9] ptr @0x140289c1a -- no test between entry and either load; ded20 tests its
   [this+0x70]/[this+0x78] derefs (@0x1402ded71/83) but NEVER [this+0x68] (loaded
   straight to r9 @0x1402dee19, 0 test/cmp on +0x68 in ded20). Construction-safe:
   [this+0x68] = factory r9 = [rsp+0x90] -> ctor 2de9f0 @0x1402dea9b; all 3 factory
   callers pass lea'd fields ([rsi+0x238]x2 @0x1403ee845/985, [rsi+0x920] @0x1403fbe0a).
   Lookup 27e4b0 is LOAD-ON-DEMAND: hit (hash @0x14027e510-37) copies entry string +
   holder-assign 0x1408ecde0([rsi+0x10],&entry+0x10 @0x14027e617/6b1) -> common ret
   @0x14027e63e; miss (count==0 @0x14027e4ea or probe exhausted @0x14027e541-46):
   ring insert 0x1408d1f50(&lib+0x2f70) @0x14027e550, name+len copies, a9940 load
   (rcx=&entry+0x10, rdx=homed r8 @[rsp+0xa0]=entry+0x18, r8b=5, r9=&name) @0x14027e5ac,
   string copies, holder-assign, same common ret -- NO miss-return exists; a9940
   returns void (no rax test after either call; a9940 ..0x1401a9a07 ret @0x1401a9a06).
   a9550 load failure still yields a live holder (valid=0 byte +0x10 @0x1401a983a,
   holder chain [*.holder] non-null) -> 289bb0's gate @0x140289c41-4d ([[rbp-0x18]]
   tests) PASSES on failed loads; only a null out-holder cell fails it.
   Embed chain: ded20 rbp = broadcast rdx homed @0x1402ded41 -> 289bb0 r8 (rsi) ->
   27e4b0 r8 = [rsi+8] lea @0x140289c27 -> homed [rsp+0xa0] -> a9940 rdx -> rsi in a9940
   -> a9550 rdx @0x1401a99dd -> r12 @0x1401a957a -> WAV decoder 193960 @0x1401a97ab
   (r12 never derefed in a9550/a9940). Broadcast r9 (app+0x17c8 embeds) lands in ded20
   rsi -> 289bb0 rcx (mgr) -- NOT the r8 chain above. Post-ac300 gate (3 legs
   @0x140289c8d-ae): [out] null / [[out]] null / [[[*out]]] 0 -> skip pitch/filter/aux
   (already played); ac300 always assigns [rsi+0x18] out-holder @0x1401ac469-7a so the
   gate fails only on source-id-0 slots (failed-gen path, session745). Gate-fail
   epilogue @0x140289d86 releases lookup copy (0x1408d9470 @d92) + name string
   (0x1409b6ac0 @da1) -- no leak on any leg. See session798_out.txt. */

/* session799: playlist-Lua tile handler template (get/setTileInventory) --
   same Lua shim shape as set_audio_mood_handler 0x1405a6790, NOT audio playback.
   setTileInventory 0x1405a58e0 (725b): arg0 (idx0 via 097910 edx=0xfff0b9d7,
   type-nibble [rax+8]&0xf: 2->ptr, 7->ptr+0x28, else 0) -> rdi (self userdata);
   arg-count==6 gate; idx1 struct via 1e5910([rsp+0x60]); idx2/idx3 int (tag 0x13:
   direct [rax] or be590 convert, cmove 0 on fail) -> r14/rsi; idx4 double
   (tag 0x3: direct movsd or be490) -> xmm7 float; idx5 double -> xmm6 float;
   idx6 int -> rdx; vslot: rcx=[rdi+8], rax=[rcx], r10=[rax+0x2a0], call r10
   (rdx=&[rsp+0x60], r8d=r14d, r9d=esi, [rsp+0x20]=xmm7, [rsp+0x28]=xmm6,
   [rsp+0x30]=edx, [rsp+0x38]=[rdi]+0x280). Ret 0.
   getTileInventory 0x1405a5bc0 (555b): same arg0; arg-count==1 gate; idx1
   struct via 1e5910([rbp-0x39]); 5 out slots pre-zeroed [rbp-0x59..-0x49];
   vslot rcx=[rdi+8], rax=[rcx], call [rax+0x298] (rdx=&arg, r8=&out0,
   r9=&out1, [rsp+0x20]=&out2, +0x28=&out3, +0x30=&out4); pushes out0 int,
   out1 int, out2 float, out3 float, out4 int as tags 0x13/0x13/0x3/0x3/0x13
   by direct [rbx+0x10] writes (+0x10 each). Ret 5.
   vslot census: [rax+0x298] indirect calls = 6 exe-wide (this + 3 in
   0x1404acb7b..0x1404ad005 + 1 in 0x1404c0af0..0x1404c1539 + 1 in
   0x140594680..0x140596449); [rax+0x2a0] load = 1 (setTileInventory only).
   Zero OpenAL/ac300/aa310/mood-global refs in either body. Owner class of
   the +0x298/+0x2a0 vtable is NOT pinned here (vehicle-world users at
   0x1404acb7b/0x1404c0af0 suggest non-audio; do not name from D). */

/* session800: aa310 refill BYTE_OFFSET + a9c40 poolB ring (pins, no layout change).
   Refill (aa310 @0x1401aaf60..ab319): BYTE_OFFSET (0x1026) read @aaf86 -> r12d @aaf9a;
   r12d arithmetic @ab192 (sub tile_len) / @ab19d (zero) is register-only, never stored
   to chan fields; [rsp+0x34] holds the 0x1aeaa0+r12d target @ab198 (also Unqueue
   out-slot @aafcd). Queue leg @ab2bd/ab2f0 appends (LOOPING=0 + QueueBuffers) with NO
   seek -- aa310 has exactly ONE 0x1026 mention (the read). Contrast create ab5e0
   @ab97e: alSourcei(BYTE_OFFSET, r14d) where r14d = arg [rbp+0x60] after tile-walk
   clamp @ab77b-79f. So mid-stream tile switches carry position by queue continuity;
   playlist switches (create) seek explicitly. Stream chan +0x38/+0x2c bookkeeping
   unchanged (see audio_stream_channel); do not add achan+0x58 residual field.
   PoolB (a9c40): logical body 0x1401a9c40..ret@0x1401a9fa0 despite .pdata split row
   c40..c52. Ring hdr at poolB+0x30 {base, modulo +0x38, baseidx +0x3c, count +0x40}
   is READ (gates @a9ce9/eff, div @a9d17) and ERASED (8d8ed0 @a9efa) only -- zero
   header stores in body; sole caller ac120 @ac275 (poolB=mgr+0x3d8 @ac264). No push
   writer found in a9c40/ac120/abbd0; count==0 skip @a9ce9 is the steady state
   (session27 dead-feeder negative stands, strengthened). See session800_out.txt. */

/* session801: refill prefetch window arithmetic (closes session800/fix#340(i) debt).
   Trigger (aa310 @0x1401ab176-188): eax = tile_len - BYTE_OFFSET (u32, wraps when
   offset>tile_len -> huge -> jae skip); queue iff eax < 0x1aeaa0 (1764000 B).
   Cumulative target [rsp+0x34] = 0x1aeaa0 + (offset - tile_len) @ab195-198 (mod 2^32);
   back-edge @ab300-313 re-queues while next_tile_len < target. Loop advance @ab1a0-1b1.
   Shipped tiles (61, XML re-census session801_out.txt == session585): main 47x2646000
   (15.0s@44.1k) trigger offset>882000B (5.0s before end, 10.0s lead); mood 3x2116800
   (12.0s) trigger >352800B; space 9x2880000 (15.0s@48k) trigger >1116000B (5.8125s
   before end, 9.1875s lead -- byte-const rate-locked at 44.1k, benign); tails 188996B
   (1.07s) and 576000B (3.0s@48k) are < window -> immediate next-tile queue.
   No layout change; do NOT propose a rate-scaled window const -- the 48k lead
   shortfall (0.8125s) is inaudible vs the 5.8s margin. See session801_out.txt. */

/* session802: REVERB param-image tail (buf+0x34..+0x6c) -- closes session429 finding 6.
   Re-init copy (dll 0x180009b90 @0x180009bec..c28): 6x movups + movsd + dword =
   buf[0..0x6c] -> obj+4..+0x6c verbatim; zero-fill arm @0x180009c40 zeroes the same
   0x68 B -- every builder tail byte lands in the live effect object.
   Setter coverage (REVERB param vt @0x1800f6ab0: slot0 int 0x180040bc0, slot1
   intp 0x180040c10, slot2 f32 0x180040c60, slot3 f32p 0x180040f10->jmp slot2,
   slot4 getter 0x180040f20): f32 arms store buf+0x00..+0x2c ONLY (12 stores,
   session802 census); params outside 1..12 -> cmp $0xb/ja 0x180040ebd -> err
   0xa002; HFLIMIT (param 13) -> byte+0x30 via int/getter arms only. NO arm
   touches buf+0x31..+0x6c -- exe alEffectf writes (abaf0) cannot reach the tail.
   Builder tail (REVERB vt+0x10 @0x180042e60): +0x31 word0/+0x33 byte0 (pad),
   +0x34=1.0, +0x38 qword 1.0/0.0, +0x40/+0x48 qword 0, +0x50 dword 0,
   +0x54/+0x58=0.25/0.25, +0x5c/+0x60=0.25/0.25, +0x64=5000.0, +0x68=250.0.
   Process-state ctor 0x180041280 twins the same shape on the STATE obj
   (+0x38/+0x3c=1.0, +0x40=0.95, +0x44=0.62, +0x48=0.95, +0x4c=5000.0,
   +0x50 qword 250.0) -- same 5000.0/250.0 pair, different base (state, not
   param image); the param-image tail has no process-state-store consumer
   found (prep reads only [rsi+0x24]=rate, obj[+0x28] image-relative).
   DISTORTION (0x18003b5d0) + EQUALIZER (0x18003cf80) builders zero-fill
   buf+0x14/+0x28..+0x68 -- REVERB is the only effect with tail defaults.
   Template statics @0x18012a218/1d8/1e8 are runtime-mutated .data garbage,
   NEVER defaults (session429 finding 1 stands). See session802_out.txt. */

/* session803: REVERB process-loop trace -- discharges fix #342 reopen condition.
   Dispatch (state vt @0x1800f6ce8, pefile): slot0 0x180041540, slot1 prep
   0x180042360, slot2 0x180044510, slot3 process-dispatcher 0x1800436a0.
   Backend vt @0x1800f7380 slot1 0x180042300 allocs 0x3930 B + jmp state ctor
   0x180041280 -- the state obj is a SEPARATE 0x3930-B allocation; the param
   image (obj+4, 0x68 B) is never passed to prep/process (prep reads [rdx+0xc]
   rate + [rsi+0x24] from its OWN args; dispatcher has no param-image arg).
   Prep latch: [state+0x870]=1 @0x1800425b8 (prep tail); dispatcher cmp
   [rsi+0x870],0 @0x18004386a (r12b=0): !=0 (prep-pending) -> 42730+42f20 then
   [state+0x870]=0 @0x180043c0c (one-shot); ==0 -> 42b60+433d0 every block.
   Process 0x180042f20 (.pdata exact ..0x1800433c6, sole call @0x1800439d7
   rcx=rsi state, rdx=r13, r8=rdi delay-line, xmm3=float(r12), [rsp+0x20]=
   xmm7 scale 1/(2*count)): reads state+0x138/0x1f0/0x1f4/0x510/0x514/0x618/
   0x890 + delay lines via rdi (%rdi,%rcx,1) @0x180043199/a3/bd; ZERO accesses
   at param-image tail displacements on any non-frame base (census in
   session803_out.txt (c)). Tail callees 47560 (rcx=coeffs/rdx=ring/r8=dst),
   43c40 (rcx=state+0x618 block), 41c70 (rcx=&[rsp+0x20] coeff block) + import
   thunk 0x18006dba4 (memmove) take no param image. Conclusion locked:
   param-image tail buf+0x34..+0x6c is builder-seeded dead state, copied at
   re-init, never read by prep/process on any dumped path. Do NOT re-open
   without a live trace showing a computed-base reader. See session803_out.txt. */

/* session804: DIST/EQ effect twins + exe effect-type constants (slot1 EQ / slot2 DIST).
   Exe instantiation (session804_out.txt (A)): device init 0x1401abbd0 makes 3x
   aba70 calls = alEffecti(0x8001, type) sole exe sites (IAT alEffecti
   0x140a977f0 n=1 @0x1401abaa1; alEffectf 0x140a97828 n=1 @0x1401abb12 in abaf0).
   Types are r12-relative: r12d=4 @0x1401abc95, poolC loop dec-to-zero @0x1401abe8d
   (sub r12,1 / jne), then edx=r12+1 (slot0 mgr+0x550 @0x1401abe9a), r12+12
   (slot1 mgr+0x564 @0x1401abedf), r12+3 (slot2 mgr+0x570 @0x1401abef0) with
   r12==0 => types 1 / 12 / 3.
   Dll factory @0x1800743d0 (stride 0x10, {int type; fn* factory}) walked by
   re-init 0x180009b90 (cmp @0x180009bc7, call *0x8(%rax) @0x180009c38):
     type 1 -> 0x180041c00 -> tpl 0x18012a218 vt 0x1800f7380 (REVERB backend)
     type 12 -> 0x18003cd30 -> tpl 0x18012a1e8 vt 0x1800f6530 (EQ backend)
     type 3 -> 0x18003b470 -> tpl 0x18012a1d8 vt 0x1800f6090 (DIST backend)
   Backend vt slot0=0x180038100 (shared), slot1=alloc, slot2=builder,
   slot3=param-vt getter:
     REVERB 0x1800f7380: alloc 0x180042300 (0x3930, tail-jmp ctor 0x180041280),
       builder 0x180042e60, getter 0x180042f10, param vt @0x1800f6ab0
     EQ 0x1800f6530: alloc 0x18003cdb0 (0x1f20, direct ctor), builder
       0x18003cf80, getter 0x18003cff0 -> param vt @0x1800f62a0
     DIST 0x1800f6090: alloc 0x18003b4e0 (0x20a0, direct ctor), builder
       0x18003b5d0, getter 0x18003b620 -> param vt @0x1800f5ed0
   TRAP: names table @0x1800744e0 (stride 0x18) rows type->name DISAGREE with
   builders (e.g. type1 'autowah', type3 'distortion' coincidentally, type12
   'equalizer' coincidentally); do NOT cite it for exe types -- factory path above
   is the ground truth (re-init walks @0x1800743d0, not @0x1800744e0).
   State vts (vt store in alloc body):
     DIST @0x1800f5f18: slot0 0x18003b430 (scalar-deleting dtor, free 0x20a0),
       slot1 0x18003b5c0 (zeroes [state+0x60/+0x7c] only, ret 1),
       slot2 prep 0x18003bc90 (492B .pdata ..0x18003be18; r9->r14 param image,
       reads [r14+0x4/+0x8/+0xc/+0x10] only), slot3 process 0x18003b630
       (legs 0x18003b664/0x18003bbd0; ZERO (%r14) reads, 2x47560 @0xb864/ba34,
       tail-jmp 0x180047660 @0x18003bc7e). Alloc size 0x20a0 @0x18003b4e6.
     EQ @0x1800f62e8: slot0 0x18003ccf0 (dtor, free 0x1f20),
       slot1 0x18003cee0 (walks state+0x20 band array to +0xf20, 0xf0 stride,
       calls 0x18003cda0 per 0x1c sub-band), slot2 prep 0x18003d180
       (779B ..0x18003d48b; r9->rbx param image, reads [rbx+0x0..0x24]),
       slot3 process 0x18003d000 (legs 0x18003d03f/0x18003d164; ZERO (%rbx)
       reads, 4x47560 @0xd0af/c4/d9/ef + 1 indirect @0x18012a048 @0xd120).
       Alloc size 0x1f20 @0x18003cdb6.
   Latch asymmetry: REVERB prep sets [state+0x870]=1 @0x1800425b8 (dispatcher
   one-shot, session803); DIST/EQ slot2 preps have ZERO 0x870 refs and their
   slot1s have no [state+0x870] write -- whole-dll [reg+0x870] refs = 6
   (REVERB cluster + lea rsp + two others @0x18004148e/0x180044a32 in reverb
   neighborhood only). DIST/EQ process bodies run unconditionally per block
   (no dispatcher split); their zero-tail param images are likewise dead state
   (prep reads params into state; process reads state only). See session804_out.txt. */

/* session805 (2026-12-10): process-tail helpers shared by REVERB/DIST/EQ --
   the level sessions803/804 left at head-only signature evidence. All
   execute against STATE/coeff/ring pointers; NONE receives a param image.
   - 0x180047560 coeff-update leaf (.pdata 0x180047560..0x18004765b, ret
     @04765a): rcx=16-float coeff block, rdx=&{ring-begin,ring-end}, r8=dst
     idx; ZERO callees; 17 sites (DIST x2 / EQ x4 / REVERB x6 / 3ecf0 x1 /
     58020 x4).
   - 0x180047660 process tail (.pdata ..0x180047950, 184 insns): rcx=state,
     edx=count, xmm2/xmm3 scaled; callees 6dbf8/6dbe/6dc04 + legs 478ad/8c3/
     8cb only; 6 sites (DIST tail-jmp @03bc7e, 3bbd0 tail-jmp, 2b4a0 x2,
     2e740 jmp, 3c7f0 call = EQ setter owner, 3efb0 call).
   - 0x18003bbd0 (.pdata ..0x18003bc83, 44 insns): prep shared helper,
     DIST prep @03bd5f/9f + EQ prep @03d229/256 (rcx=state subobj, edx=band
     idx, stack params); tail-jmps 047660 @03bc7e.
   - EQ indirect *0x18012a048: cell in .data (0x180126000) = runtime pair
     0x18005aa50 / 0x18005bf20 selected by bit0 of [0x18012f950] at ctx setup
     @0x18002dc06-cd1d (sole writer); 20 call *cell sites whole-dll. EQ call
     @0x18003d120 passes stack band + state+0x70/+0xb0, r14 count -- no image.
   - DIST prep 0x18003bc90 verified whole-body (%r14): exactly [r14+0x4]
     mulss @03bde4, [r14+0x8] @03bd24, [r14+0xc] @03bd64, [r14+0x10] @03bd6e
     + pre-copy (%r9) @03bcb9 -- session804 read set confirmed (the +0x0
     param is read via r9 before mov r9->r14 @03bcbe; tail +0x14.. dead).
   - 43c40/41c70 heads (.pdata 0x180043c40..0x180043cdc / 0x180041c70..
     0x180041ca0): rcx=state-block ([rcx]/[rcx+0x10]/[rcx+0x20..]) / rcx=
     coeff-struct ([rcx]/[rcx+8]), NO param ptr; heads recorded, bodies
     NOT dumped (shared helpers, see session805_out.txt (F)).
   See session805_out.txt / PROGRESS session805. */

/* session806 (2026-12-10): closes the session805 step-(d) head-only items --
   EQ twin + REVERB helpers whole bodies (session806_out.txt (A)(B) +
   session806b_out.txt). Logical extents are .pdata-FRAGMENTED (do NOT cite
   first-row ends as function ends):
   - 0x18005bf20 band-process ALT (ret @0x18005c36e): [rsp+0xc0]=count,
     rcx=band r10, rdx coeff-pair; 305 insns, 0 callees. Pair-select via
     cell [0x18012a048] bit0 of [0x18012f950] (5aa50 182insn vs 5bf20 305insn
     -- different bodies, not clones).
   - 0x180043c40 REVERB state-block helper (ret @0x180044172, 313insn,
     sole callee 0x18006b9f0 @0x18004415b; callers @0x180042917/@0x18004330c).
   - 0x180041c70 coeff-ring helper (ret @0x180041e06, 99insn, 0 callees;
     .pdata ..0x180041ca0 is head fragment only; callers x4).
   - 0x1401bbc00 re-verified raw (60 insns, ret @0x1401bbd3e): session450
     body-closed claim reconfirmed (7 guarded frees 0x1409b6ac0); 3rd caller
     @0x1407ac947 owner 0x1407ac920. See session806_out.txt (C). */

/* session807 (2026-12-10): game-to-logic play_sound_global event class
   (NEW angle; server64.exe imports no OpenAL64.dll -- session807 (E)).
   RTTI: TD 0x140ccdb80 (.?AUc_event_game_to_logic_play_sound_global@@),
   COL 0x140bcb770, vtable 0x140b7be78 (slot0 dtor 0x140695e70 free 0x10,
   slot1 0x14037ed70 returns 29). Creator: alloc 0x10 in mega 0x1406b1c37,
   [+8]=1 (default) / 9 (r9d==0xc), enqueue 0x140236ed0. Wire type 0x1d.
   Client dispatch 0x140860b2a (inside mega 0x14085f6a0): copies
   [rax+0x1c]/[rax+0x24] to stack, then 0x14077ba30(rcx=[r13+0xce190]+0x38,
   rdx=r15, r8=&[r13+0xce600], r9d=word[r12+0x10], stack {[r12+0x14],
   [r12+0x18], &stackpair, cvttss2si([r12+0x28]), [r12+0x2c]}). Queue-entry
   shape (>=0x30 reads) does NOT match the 0x10 event payload -- entry is a
   queue wrapper; payload identity UNRESOLVED, do not claim the sound
   reaches OpenAL through this arm without tracing 0x14077ba30's play call.
   Neighbors 0x1c->0x14077b790, 0x1e(float)->0x14077bca0, 0x1f->0x14077bb40
   same family (do not merge without per-arm reads). See session807_out.txt. */

/* session808 (2026-12-10): play_sound_global dispatch terminus traced.
   0x14077ba30 (type 0x1d) + siblings b790(0x1c)/bca0(0x1e)/bb40(0x1f) +
   producer b430(0x1b): shared ring scan over [rcx]+0x4cb0(arr)/4cb8(mod)/
   4cbc(base)/4cc0(count), gate [entry+0x10]==5, byte[entry]==0,
   id=[rsp+0x60] vs [entry+4], aux idx=[rsp+0x68] < [obj+0x10].
   Common legs: 12B {double,int} from [rsp+0x70] -> 0x1404aca40(voxel,
   &12B,...) @bae3/b83e/bf7/bd3e/b516 -> null-checked vcall
   ([vt+0x1a0]/[+0xc0]/[+0x108]/[+0x130]/[+0x70]) -> GENERIC FIELD WRITES
   only. ZERO OpenAL IAT refs in all 9 logical bodies (b430/b790..ba24/
   ba30/bb40/bca0/aca40/8e15a0/236ed0; session808e independent rescan).
   0x1404aca40 .pdata ..0x1404acb11; sole callee 0x1408e15a0 (296b logical
   to ret @0x1408e16cb, self-recursive @0x1408e1692, 0 callees outside
   self, 0 IAT). vcall slots are heavily shared (0x1a0:40, 0xc0:98,
   0x108:22, 0x130:115, 0x70:46 whole-text sites) -> generic object
   getters, NOT audio. Dispatcher queue entry (session808d/e): r12 =
   0x1408af670(ring) peek {arr,mod+8,base+c,count+0x10}; wire type =
   dword[r12+8] @0x14085f7e7; entry >=0x30 (reads to +0x2c) wraps the
   0x10 event payload; word[r12+0x10] passed as r9d to apply fns is the
   payload [+8]=1/9 word widened by wrapper offset -- exact byte map
   still owner-lane (netcode), D records AL terminus = NONE.
   play_sound_global (type 0x1d) therefore does NOT reach OpenAL in this
   exe through 0x14085f6a0: its apply is a voxel-component field write.
   Do NOT re-cite as a sound path; reopen only if vcall +0x1a0 owner
   class is proven to be an audio object (no evidence this session).
   See session808_out.txt/_b/_c/_d/_e. */

/* session809: pool slot ctor/dtor quartet (0x1401bc330/360/3a0/3e0 dtors +
   0x1408ec9c0/eca00/ebb0/ecc90 ctors). All four ctors byte-identical shape
   (56B): [slot+0]=0, [slot+4]=1.0f, [slot+8]=0, [slot+0x10]=0, [slot+0x18]=0,
   byte[slot+0x20]=0.
   All four dtors: call FIELD_RELEASE(slot+0x18) then jmp 0x1408d9470(slot+8):
     poolA 0x1401ad270 : dec/free-8B-obj/free-0x10, no alDeleteBuffers
     poolB 0x1408d91d0 : nested 0x1408d9470 + free-0x30 + free-0x10
     poolC 0x1408d8cf0 : 0x1408d4d90 + 0x1408d8e40 + free-0x58 + free-0x10
     poolD 0x1408eca40(edx=0): 0x1408d8d70 x2 + free-0x70 + free-0x10
   Shared tail 0x1408d9470: dec [holder+8]; if 0: alDeleteBuffers(1,[rdi])
   @0x1408d94b1 + flush, valid=0, free 0x14 wrapper, free 0x10 holder. */

/* session810 (2026-12-10): OpenAL Soft config surface (the knobs the exe never sets).
   dll 0x180000000 base. Getter 0x180069d00 = getenv wrapper (IAT getenv 0x180072560):
   out mm_string {flag+0, ptr+8, len+0x10, cap+0x18}; 12 callers whole-dll.
   Config init 0x180026bd0 (4621b, sole caller 0x180020ea2): env LOGLEVEL ->
   [0x180129dd0] clamp<=4; LOGFILE -> _wfopen(path,'w') [0x18012b450]; then ini
   0x180030500 (SHGetSpecialFolderPathW CSIDL 0x1a=26 + '\alsoft.ini'); then env
   __ALSOFT_SUSPEND_CONTEXT ('ignore' -> [0x180129dd4]), TRAP_ERROR/AL/ALC trio
   ([0x18012b3ee]/[0x18012b430]), DRIVERS (isspace-split backend names),
   ALSOFT_DEFAULT_REVERB (ini-fallback 'default-reverb' -> [0x18012b470]).
   SPOOF_VERSION lazy @0x18001c5e0 ([0x18012b3f8] flag + [0x18012b400] slot,
   default '1.20.1' @0x1800766b8); HALF_ANGLE_CONES/REVERSE_Z ctx-local floats
   (0.5 / -1.0 true values, no global). alcSuspendContext @0x18001d060 gates on
   [0x180129dd4]==0 -> no-op (shipped default). Exe: 0 ALSOFT strings, 0 .ini,
   SetEnvironmentVariableW x2 CRT only (owners 0x1409cf018/0x1409d54b0),
   RegGetValueA x6 OS-version probing (SOFTWARE\Microsoft\Windows NT\
   CurrentVersion ProductName/Major/Minor/Build, owner 0x14027a810) -- exe never
   configures OpenAL. Shipped alsoft.ini absent (rglob 0). See session810d_out.txt. */


// ---- session811: ALSOFT HALF_ANGLE_CONES / REVERSE_Z sinks (corrects session810 "ctx-local" gloss) ----
// Both init fns persist their float to one .data global; each global has exactly 2 rip-refs (writer+reader):
//   audio_openal_half_angle_cones_init 0x180001110 (..0x180001281): sink [0x18012b8e8] store @0x18000126c;
//     default 1.0f [0x1800731d0], armed 0.5f [0x18007d6c4] (env 'true' or strtol==1).
//     Sole reader @0x180029eb9 mulss (cone solid-angle: gate [r13+0x14] vs 360.0 [0x180076188], rad2deg
//     57.29578 [0x1800f4a04] @0x180029ec1). Shipped default (env unset) = 1.0 (full-angle cones).
//   audio_openal_reverse_z_init 0x180001840 (..0x1800019b1): sink [0x18012b8ec] store @0x18000199c;
//     default 1.0f, armed -1.0f [0x1800f4a30]. Sole reader @0x18002a99e mulss %xmm15 -> xmm3 arg
//     @0x18002a9d0 into source-param builder 0x18002b4a0 @0x18002a9f3.
// Invocation is table-driven only: 0 direct call/jmp xrefs; exactly 1 abs qword each in the fn-ptr array
// @0x180072860 (+0x0 half_angle) / @0x180072868 (+0x8 reverse_z). Exe has zero ALSOFT surface (session810/811).

/* session812 (2026-12-10): voice-ring drain-to-empty zeroing (aa310).
   packet_ring (+0x00: mod+8,count+0x10) is consumed in aa310's drain
   @0x1401aa87f-8f6: on count->0 with mod!=0 it frees arr and stores
   [chan+0x18]=0,[chan+0x20]=0 @0x1401aa8d8/dc (r13=0). packet_ring2
   (+0x18: mod+0x20,count+0x28) is the SAME header family; its cells are
   released in cleanup @0x1401aa420-445 via 0x1408d8d70. Do NOT assume
   count>0 => modulo>0 across frames for either ring after a drain:
   modulo==0 is a reachable steady state for ring@+0x18 (and for
   ring@+0x00 if a generic pop/resize-zero path runs -- none found in
   aa310 itself). Writers that (re)establish modulo>0.0x20: grow
   0x1408e2260 via aa090 @0x1401aa0fe (ring@+0x00), aa310 inserts
   @0x1401aaaa3/@0x1401aad90 (ring@+0x18 data rings -- NOTE these grow
   [rbx+0x18], rbx=voice chan in that leg), aa200 hash insert
   @0x1401aa2bf (hash vec, not chan rings). See PROGRESS-D session812. */

/* session813 (2026-12-10): raw-fill input tuple (audio_buffer_obj).
   audio_buffer_set_pcm / audio_buffer_fill_raw_pcm 0x1401a9890 stores the
   caller size/rate VERBATIM: [obj+0x0c]=size @0x1401a98e1, [obj+0x08]=rate
   @0x1401a98e5 (+ stack arg [rsp+0x20]=rate @0x1401a98e9 for alBufferData).
   frames [obj+0x04]=size>>1 (odd trailing byte dropped). Format hardcoded
   MONO16 (0x1101) @0x1401a98dc -- stereo/multi-ch content reaching this fn
   plays interleaved-as-mono (fix #88). valid byte [obj+0x10]: written 1
   @0x1401a98f3 BEFORE the USED alGetError test @0x1401a98f8; error tail
   (alDeleteBuffers @0x1401a990a) rewrites it 0 @0x1401a9916, so a rejected
   fill reads invalid afterwards -- but default is 1, so any reader that
   runs between the two stores (single-threaded here) would see valid.
   Voice producer contract (mega 0x14085f6a0): size = Steam
   DecompressVoice out-len [rbp-0x40] (zero-init @0x14085fd1a, written by
   the callee at [rsp+0x28]=&len; retry arm result==4 re-fetches at
   @0x14085fd63, success requires result==0 @0x14085fdb5, else bail to
   @0x14086016f before any upload); rate = [event+0x30] forwarded verbatim
   @0x1408600bb -- no zero test on either in aa090/a9890/command chain
   between decompress-success and alBufferData. See PROGRESS-D session813. */

/* session814 (2026-12-10): float-divide zero/NaN dispositions (gain/attenuation cluster).
   audio_positional_channels_update 0x14028bdd0 pitch leg: divss @0x14028bf24 =
   (float)[chan+0x3c] / (float)freq, freq = [holder+8] via [rdx+0x10] chain
   @0x14028bef4-bf05, else fallback r13d=0 @0x14028bf0b (xor @0x14028bdef) ->
   0.0f denominator -> +/-inf/NaN -> alSourcef(AL_PITCH=0x1003) @0x14028bf30
   with NO clamp/finite test. Float div never traps (no #DE); outcome is
   dll-side AL_PITCH handling of inf/NaN (dll gate NOT read this session).
   play_positional_sound_from_library_entry 0x140290020 ratio pair:
   @0x140290240 ([rdx+0x48]/[rdx+0x4c]) clamp-guarded (comiss vs xmm6 @0x140290244,
   NaN -> fallback @0x140290249); @0x140290644 ([rcx+0x48]/[rcx+0x4c]) UNclamped.
   Integer emitter-ring divs: 290020 head @0x14029009b count-gated @0x140290081-8e
   (session263 stands); 290c10 @0x140290c94/@0x140290d5d and 290e40 @0x140290eb8
   divide by [ring+0x28] with only a [emitter+0x68]!=0 test -- see PROGRESS session814. */

/* session815 (2026-12-10): never-written OpenAL params -- dll birth + mixer consumption.
   Exe census (session815_out.txt, ALL ASSERTS PASS, 96 checks): alSourcef writes
   exactly {0x1003,0x100a,0x1020,0x1021,0x1023} (+1 far GAIN @0x1401ab9e0 context-
   verified); alSourcei {0x202,0x1007,0x1009,0x1026,0x20005}; alSource3f {0x1004}
   only; alSource3i {0x20006} only; alGetSourcei {0x1009,0x1010,0x1016,0x1026};
   alEffectf single site 0x1401abb12 (edx=ebx caller param). NEVER written as a
   mov-imm to edx/r8d/r9d/ecx: 0x1008,0x100b,0x100c,0x100d MIN_GAIN,0x100e MAX_GAIN,
   0x1011-0x1015,0x1017,0x1018 VELOCITY-int,0x1019/0x101a CONE_INNER/OUTER,0x101b,
   0x101c CONE_OUTER_GAIN,0x101d,0x1022,0x20001,0x20002,0x20007-0x2000b,0x20004
   (0 hits each). Three mov-imm hits are FALSE FRIENDS, raw-pinned: 0x1005 @0x1401c4fcd
   + 0x1006 @0x1401c4fa4 feed WS2_32 setsockopt (IAT 0x140a97ab8, call @0x1401c4fb3) --
   a network scalar-conversion arg, NOT AL_VELOCITY; 0x1024 @0x1401ccdf5 (r9d) feeds
   dbghelp MiniDumpWriteDump (IAT 0x140a97b88, call @0x1401cce03), NOT AL_SAMPLE_OFFSET.
   Enum values from dll name table (@0x18007a108 CONE_INNER_ANGLE ...): 0x1005=
   DIRECTION 0x1006=VELOCITY 0x100d=MIN_GAIN 0x100e=MAX_GAIN 0x101c=CONE_OUTER_GAIN
   0x1018=no enum name (float-setter jt has no 0x1018 arm -- VELOCITY is 0x1006-f).
   Dll source birth (0x180010a10, session815 asserts): [src+0x00]=gain?? see
   session797 (pitch +0x04 qword 1.0 @0x180010ad8, gain +0x00=1.0 movl @0x180010ac2-shape
   -- session815 re-pinned: +0x0c min-gain=0 (%ebp @0x180010adf), +0x10 max-gain=1.0
   @0x180010ae2, +0x14=360.0, +0x18=360.0 (cone angles, [0x180076188]=360.0),
   +0x1c=1.0 (REFERENCE_DISTANCE), +0x20=FLT_MAX (MAX_DISTANCE), +0x24=1.0
   ROLLOFF, +0x54=-1.0, +0x68=0xd002 (src distance model), +0x6c=[0x18012a360]=1
   (doppler factor global, int 1), +0x74=2, +0x88=1.0, +0x8c=0.5236 (+30deg),
   +0x90=-0.5236, +0x94=0, +0xa0=5000.0, +0xa8=250.0. Ctx birth SOS=343.3
   (0x43aba666 @0x18002198f -> [ctx+0xfc]). Mixer 0x180029480 consumption:
   cone gate cmp [rdi+0x130] @0x180029612; doppler sqrt-ratio divss @0x18002964f
   gated by listener-speed comiss @0x180029624 (dormant: listener velocity
   birth-zero, exe writes no AL_VELOCITY anywhere, alSpeedOfSound unimported);
   [src+0x14]/[src+0x18] 360-cells have 1 ref each in the window (no semantic
   cone-angle read); distance arms 0xd002 @0x18002a1f4 / 0xd003 @0x180029f08 and
   gain clamp @0x18002a459 stand (sessions796/797). AlSourcef-inner jt arms:
   0x1001 direct (360-bound ->[+0x14] @0x180013635), 0x100d->0x180013849,
   0x100e->0x18001388c, 0x1022->0x1800138cf; int-inner 0x1018 -> invalid 0xa002
   arm @0x1800141d6. Conclusion: no new D fix -- cone/velocity/min-max-gain/
   doppler are permanently at dll birth in the shipped build; do NOT propose
   writing them as bug fixes (features). See PROGRESS-D session815. */

/* ---- session816 (worker D, 2026-12-10): dll mixer sibling cone chunk + AL_PITCH arm ----
   Cone consumption (session815 scoped negative CLOSED): the mixer span past the
   0x180029480 stub is .pdata-chunked: 0x1800294d9 / 0x180029e6e / 0x180029ee0 /
   0x18002a381 / 0x18002a49d ... Inner-angle test chunk 0x180029e6e: gated by
   [rsp+0x64] cb-flag (seta @0x180029b86 on listener-position dot, tested
   @0x180029e54) -> load [src+0x14] inner @0x180029e6e; if 360<=inner skip
   (comiss 360,xmm0 @0x180029e7c); else dot(dir,-pos) -> acosf (thunk 0x18006dbe6
   = acosf import slot 0x180072650) @0x180029eb0, angle_deg = acos*2*57.29578
   [0x1800f4a04] (+neg -0.0 [0x1800f4a70]) @0x180029eb5-ec1; >inner ja outer.
   Outer chunk 0x18002a381 (.pdata ..0x18002a49d): load [src+0x18] @0x18002a381;
   angle<=outer jbe @0x18002a396 keeps 1.0 path; else lerp min..max
   @0x18002a398-bd; flag loops [src+0x78/79/7a] @0x18002a3c2/d2/414; tail clamp
   [src+0xc]/[src+0x10] @0x18002a459/45f, *[src+0x98] @0x18002a48b, imm
   0x447a0000=1000.0 soft-cap @0x18002a49d. Shipped births inner=outer=360
   (ctor @0x180010a85/8c) => angle (<=180deg) never exceeds inner/outer =>
   cone identity always. NO new D fix (360deg omni is shipped-correct).
   Doppler thunk CORRECTION: 0x18006dbda = log10f (import slot 0x180072620),
   NOT sqrtf (sqrtf = 0x18006dc04 -> slot 0x180072680); session815 "sqrt" gloss
   for @0x18002962a-657 is wrong -- ratio is log10(1000)/log10(speed)-dormant.
   AL_PITCH arm @0x180013686 (in setf-inner 0x180013550..0x18001418a): comiss
   0,xmm1 @0x1800136d0 / jb reject -> 0xa003 @0x1800140dc-e3; NaN/inf(sign0)
   unordered => jb taken => REJECTED, old pitch preserved; +inf comiss ordered
   passes (0<inf) and STORES inf @0x1800136d9 -- split verdict: NaN rejected,
   +inf accepted. Session814 bdd0 pitch-inf (1/0=+inf) therefore STORES inf
   dll-side (sampler fate unread); NaN-form would reject. Pitch birth [src+0]
   =1.0f @0x180010a93. See PROGRESS-D session816. */

/* ---- session817 (worker D, 2026-12-10): dll sampler fate of a stored pitch ----
   Closes session816's scoped negative ("sampler-side fate of +inf NOT dumped").
   [src+0] (AL_PITCH, birth 1.0f @0x180010a93) is loaded in the mixer span at
   movss xmm4,[src+0x0] @0x18002a80a (chunk 0x18002a49d..0x18002a842). Gate:
   xmm5=[src+0x88]*[ctx+0xa8] @0x18002a7f0/f9; comiss %xmm7(0),%xmm5 @0x18002a819
   (xmm7=0: xorps @0x18002993e, no other xmm7-def in span -- asserted) -> jbe
   0x18002a8dd skips the airwall block entirely on shipped births, keeping
   xmm4=[src+0]. Only on xmm5>0 does the despatialization chunk 0x18002a842
   (..0x18002a918) replace xmm4: arm1 xmm4=xmm7=0 @0x18002a8b6 (behind
   threshold [ctx+0xac] in xmm1 @0x18002a896), arm2 xmm4=[0x18007d6ec]=+inf
   @0x18002a8c0, arm3 interp divss @0x18002a8d5 * xmm4 @0x18002a8d9 -- i.e. the
   chunk can MANUFACTURE 0 / +inf effective pitch regardless of [src+0].
   Step chain (chunk 0x18002a918..0x18002aa39, NEW symbol
   audio_dll_mixer_pitch_step): ratio=(float)[voice+0x2dc]/(float)[dev+0xc]
   @0x18002a8f4-907; xmm4*=ratio @0x18002a90b; comiss 255.0,xmm4 @0x18002a90f:
   above -> step 0xff000 (255*4096.0) @0x18002a918; below -> xmm4*=
   4096.0 [0x1800f4a14], edx=max(cvtss2si(xmm4),1) @0x18002a91f-935; store
   [voice+0x2f4] @0x18002a935; refresh 0x18002d180 @0x18002a946 then
   0x18002b4a0 @0x18002a9f3. VERDICTS (asserted in session817.py): stored +inf
   (exe bdd0 fallback 1/0 @0x14028bf24 -> AL_PITCH @0x14028bf30) => xmm4=+inf
   >255 => step=0xff000 max-rate garbage, NO trap/crash (float ops never trap;
   cvtss2si is skipped on the above arm). Stored 0.0 (dll accepts; exe
   numerator 0) => step=1 crawl. NaN => comiss unordered jbe -> below ->
   cvtss2si NaN = 0x80000000 step, but NaN is setter-REJECTED @0x1800136d0/d3
   so unreachable via alSourcef. 1.0 @48k/44.1k => 4458. Twin direct-mode
   clamp @0x18002b315/31e (chunk 0x18002b230) re-pinned address-only.
   SYMBOLS correction: the session816 line for 0x180013550 ("+inf REJECTED")
   contradicts session816's own PROGRESS finding 2/TYPES split; session817
   refinement (last-wins) supersedes it: +inf STORES, NaN REJECTS. */

/* ---- session818 (worker D, 2026-12-10): voice+0x2f4 step consumer trace ----
   Closes session817 step-(d) debt #1 (step consumer inside 0x18002b4a0).
   0x18002b4a0 audio_dll_mixer_resample_prepare (.pdata ..0x18002d17c, 0x1cdc):
   fmt dispatch by [voice+0x2d8] byte (cmp 8/ja @b606; jt @0x18002d158
   idx0..6 -> b618/b815/b85c/b874/b888/b8a0/b8b8, idx7/8 -> b623 fallthrough;
   arms set coeff ptr [rbp-0x40] + xmm7 + byte [rsp+0x40]); seeding loop
   @b62b (imul 0x16d0/channel, [voice+0x4c0] array, memset 0x18006dbaa 0x410
   @b69c); per-channel blocks @b78a+ via 0x180054310/0x1800546e0/0x180047950/
   0x18004ea70/0x180047660. NEGATIVE (census-proved): ZERO [voice+0x2f4] refs
   in body -- step is NOT read here. Callers=2: step chain @a9f3, direct @b46f.
   0x18002b230 audio_dll_mixer_direct_mode (.pdata ..0x18002b492): recomputes
   step independently (ratio [voice+0x2dc]/[ctx+0xc] @b2f4-30d, *([src+0])
   @b311, 255-clamp @b315) and stores [voice+0x2f4] @b33b; then 2d180 @b34b,
   call 2b4a0 @b46f. Each owner computes+stores its own step.
   0x18002d180 audio_dll_resampler_select (..0x18002d2a4): quality->fnptr
   (jt @0x18002d288 [0]=2d274 [1]=2d1d7 [2]=2d212 [3]=2d250 [4]=2d224
   [5]=2d250 [6]=2d224; 3..4 pre-call 0x1800292f0 tables 0x1800cd720/
   0x1800f47b0; >6 -> 0x18005acd0). Returns ptr in rax, stored [voice+0x2f8].
   Callers=3 (@a946 step, @b34b direct, @36084 third path [rdi+0x18]).
   [voice+0x2f4] whole-dll census = 8 refs (6 stores, 2 reads):
   stores @a935 (step chain), @b33b (direct), @b192 (0x18002ad01 fn,
   [rbx+0x34] copy from src-ish obj), @28537 (0x180028280 fn, [rdi+0x284]),
   @230a4 (0x18002308e fn, esi=0), @524b7 (indexed snapshot copy);
   reads @fb71 (copy fn 0x18000f8e0, src->dst +0x2ec shift) and @58fa1
   (sole semantic reader, fn 0x180058f40, sole caller @0x18002d458).
   0x180058f40 gate: edx=[voice+0x2f4]; cmp $1,edx @58fcd jae full @58ff5;
   edx==0: arg2(r12d)==2 -> [voice+0xc]=0 tail-ret @58fdc-fe4 else jmp @59e9b
   (un-dumped). Full path resampler select: edx==0x1000 && edi==0 ->
   0x18005b140 @59052 else [voice+0x2f8] @5905f. Step verdicts (ratio-
   dependent boundary, session817 pitch-250 gloss CORRECTED): pitch 250
   @1.0 ratio -> below-arm 1024000 (250*4096), @48k ratio -> clamp 0xff000;
   pitch 256 @1.0 -> clamp. Stored 0 -> step 1 -> 58f40 FULL path (crawl
   downstream, not gated by step value). See PROGRESS-D session818 +
   session818_out.txt (30/30 PASS). */

/* ===== session819: 58f40 step==0 tail + caller owner + zero-store liveness (dll) =====
 * 0x180059e9b..0x180059eac is a TRUE .pdata entry (0x11 bytes) but NOT a function:
 *   add rsp,0x388; pop r15; pop r13; pop r12; pop rdi; pop rbx; pop rbp; ret
 * It is the SHARED epilogue of audio_dll_voice_state_update (0x180058f40 logical fn:
 * .pdata chunks 58f40..58ffc + 58ffc..5900f + 5900f..59d37, monotonic fallthrough).
 *   - step==0 && arg2!=2: jne @58fd6 -> @59e9b writes NOTHING to the voice (bare ret).
 *     Sole ref to 59e9b in whole dump = that jne.
 *   - step==0 && arg2==2: xor eax / [rbp-0x30]=0 @58fde / [voice+0xc]=0 @58fe1, then
 *     its OWN inline epilogue @58fe4..58ff4 (same pops, ret @58ff4).
 *   - full path exit @59e8b restores rsi/r14 from stack then FALLS INTO @59e9b.
 * SO: session818's "un-dumped tail @59e9b" is DISCHARGED -- there is no hidden work.
 * Caller owner (session818 left @2d458 owner unnamed): ONE logical fn head-pinned at
 *   0x18002d360 (prologue mov r11,rsp; [r11+8]=rcx; push rbp; sub 0x80). .pdata chunk
 *   2d36f..2d475 is an unwind split, NOT a function boundary. Sole caller @0x18002dde6.
 *   Call args @2d458: rcx=voice(rbx), edx=[voice+0xc] @2d448, r8=app(rbp), r9d=r13d
 *   (caller's saved edx). So 58f40 arg2 IS [voice+0xc]: the gate tests the voice's own
 *   +0xc field, and the arg2==2 arm zeroes that same field (self-clearing state).
 * Zero-store writer (session818 "liveness unproven"): logical fn head 0x180023020
 *   (chunk 2308e is a split). esi zeroed @2304e; sole esi-def in window 2304e..230a4
 *   (mov esi->ecx @23053 and cmpxchg operand @23062 are reads); [voice+0x2f4]=0 @230a4.
 *   Direct caller @0x18002605b => reachable. Step chain writes max(...,1) so it can
 *   NEVER mint step==0; a voice at the 58f40 gate with step==0 is init-not-recomputed.
 * Names minted session819: 59e9b label (not fn), 2d360 fn, 23020 fn, REFINED 58f40.
 */


/* ===== session820: edc0 raw-arm writer census (fix #230 writer leg discharged) =====
 * edc0 ring: header {arr@+0, mod@+8, base@+0xc, count@+0x10} via [rsi]; entries
 * 0x30-stride: {+0x00 decoded-name ptr, +0x08 len, +0x10 source ptr (cb460 base in
 * 27e6e0), +0x18 offset, +0x20 gated ptr}. Gate @0x14031ee20-36: r9=[rsi] array base,
 * rax=idx*6, rdx=[r9+rax*8+0x20] = entry+0x20; 5-byte prefix compare vs ".ogg\0"
 * @0x140b87228, rcx=r12=0 start. PASS only then -> 27e6e0 MISS decode tuple
 * (cb460(rcx=[rbp], edx=[rbp+8], ...) @0x14027e7f9; size=ch*frames*2 imul @e808;
 * a9890 MONO16 @0x1401a9890). 27e6e0 HIT path @0x14027e8ed: name+holder copy only,
 * ZERO cb460/a9890 (session820_out V5) -- hit never re-uploads.
 * Writer census (all three store forms, whole-text session619):
 *   direct `mov [base+idx*8+0x20],reg`: 29 exe-wide, owners all non-def-lane
 *     (0x140108f00x6, 0x140109930x5, ...); lea+store: 0; add-0x20+store: 0 def-lane
 *     of 11 total. NO writer stores text to a def-lane 0x30-ring entry+0x20.
 * Postinit arg7 [rsp+0x28] (the ring header edc0 rsi): 0 or stack-temp at all 5
 *   caller sites (@0x140318020 lea rax,[rsp+0x78]; @0x1403182d8 rbp=0; @0x14086e395
 *   r14=0; @0x14087650a/714 r15) -- no-site passes a populated ring. Raw-arm entry
 *   set EMPTY for shipped defs; session523 #230 conclusion stands.
 * Postinit switch arms: 13x a860 (hash-resolve helper, HIT 0x1402cd680 / MISS
 *   0x1402cdd40) + 1x ab90 extras block; edc0 tail @0x14031ec74 shared all arms.
 *   Def-ring destructors: 0x1408cae00 mm_ring_clear_38 on def+0x240 (0x38 stride,
 *   destroys [entry+0x20] via 0x1408f1400) -- a DIFFERENT ring from edc0's 0x30.
 * Names minted session820: 0x14031a860, 0x14031ab90, 0x1408cae00, REFINED edc0.
 */

/* ===== session821: a860 resolver legs dd40/d680 -- NOT audio (fix #360 follow-up) =====
 * 0x14031a860 vehicle_definition_audio_name_resolve (REFINED session821): HIT
 *   (je 0x14031a961 after test eax @0x14031a8d7 on hash-hit) -> 0x1402cd680
 *   (rcx=[rsp+0x78], rdx=&[entry+0x10], r8=[rsp+0x90]) @0x14031a976; MISS
 *   (map null @0x14031a891 / empty @0x14031a89a / loop-exit @0x14031a8e3) ->
 *   verbatim mm_string copy of [r14] name ([rsp+0x20]) + 0x1402cdd40
 *   (rcx=[rsp+0x20] stack temp src, rdx=[rsp+0x88], r8=[rsp+0x90],
 *    r9=&[rsp+0x20]) @0x14031a944. ZERO audio callees in a860.
 * 0x1402cdd40 vehicle_definition_subobj_load_named_blob (E/I/J names retained;
 *   D mints no name): 212B/62 insns .pdata ..0x1402cde14. Copies name r9 into
 *   stack temp (17ca10 @0x1402cdd8c/9a1120 @0x1402cdda1); typed load
 *   0x140183600(rcx=manager rbx, dl=5 byte @0x1402cddb1, r8=&[rsp+0x28],
 *   r9=&[rsp+0x38]) @0x1402cddb6; test al,al @0x1402cddbb jne 0x1402cddd0 =
 *   FAIL-SKIP (no apply); success -> 0x1402cd680(rcx=subobj rbp, rdx=&[rsp+0x38],
 *   r8=arg3 rsi) @0x1402cddca. Tail frees ctx buf ([rsp+0x38] via 9b6ac0) +
 *   name temp ([rdi] via 9b6ac0). Callees {17ca10,9a1120,183600,cd680,9b6ac0x2}
 *   -- ZERO audio. dl=5 is the MESH blob type (183600 head movzx r15d,dl
 *   @0x140183622) -- the .mesh/manager typed-loader key, not an audio id.
 * 0x1402cd680 embedded_struct_a0_apply_blob (E/I/J retained): 1723B mesh
 *   parser (reset 2cd5c0, [sub]=1/[sub+0x28]=arg3, magic 4B skip loop
 *   @0x1402cd6d1-e4 + u16 version skip @0x1402cd6ed-fd, GPU upload
 *   20ff20/8f74b0) -- ZERO audio callees. Census exactly 2 direct sites
 *   {@0x1402cddca inside dd40, @0x14031a976 a860-hit}.
 * dd40 census (session821_out): 40 sites / 5 owners {a860x1 rcx=[rsp+0x20]
 *   stack temp; 0x14031b0e0x5 rcx=def+0x1430/14d0/1570/1610/16b0;
 *   0x14031b420x27 rcx=def+0x1848..+0x2888 (0xa0 stride); 0x14031be20x5
 *   rcx=def+0x2948..+0x2bc8; 0x14031e330x2 rcx=def+0x580/620}. All 39 non-a860
 *   sites lea rcx,[rdi+0x....] embedded def subobjects. Verdict: mesh/subobj
 *   resolve only; a860's 'audio' naming is session820 lane carry-over -- do
 *   not cite a860/dd40/d680 in the audio queue. Raw pins: dl5=b2 05,
 *   test/jne=84c07511, E8 rel32 to dd40/d680 verified (session821).
 */

/* session822 (fix #362): postinit 0x14031e330 arg7 provenance -- ALL 5 sites pass NULL.
 * e330 (0x14031e330..0x14031edbc): arg7 = stack slot [rsp+0x28] at entry, homed
 *   r15=[rbp+0x7f] @0x14031e371; forwarded verbatim: [rsp+0x28]=r15 x13 (a860 mesh
 *   arms -- ZERO audio, session821) + r9=r15 x12 (incl edc0 tail @0x14031ec68 --
 *   edc0's ring-header arg). Census (session822_out 25/25 PASS; raw 4533ff/4533f6/
 *   4c897c242844887c):
 *   0x140317f30 @0x140318020: arg7=&[rsp+0x78] (lea rax @18005); [rsp+0x78] zeroed
 *     via r13: xor r13d,r13d @f70 (sole r13 def pre-site), mov [rsp+0x78],r13 @f92
 *     (sole store to that slot pre-site; later lea r9,[rsp+0x78] @fa6 is a READ use).
 *   0x140318220 @0x1403182d8: arg7=rbp; xor ebp,ebp @266 (sole def; [rsp+0x30] temp
 *     is a DIFFERENT slot -- also zeroed @268 but arg passes rbp itself, not &temp).
 *   0x14086e2f0 @0x14086e395: arg7=r14; xor r14d,r14d @32a sole pre-site def (6 r14
 *     refs pre-site, all reads/stores of the zero); lea r14 @5b2 is POST-site.
 *   0x140875e90 @0x14087650a/@0x140876714: arg7=r15; xor r15d,r15d @ecb (raw 4533ff).
 *     Whole-body r15 defs = xor @ecb + inc r15d @67f1 (loop @67a0, sole ref = jb back
 *     @67fb -- unreachable before either site). r15 callee-saved (push @e9e/pop @9d5)
 *     so intervening calls (reset 318310 @4e6, vcall @66ec) preserve zero. Dispatch:
 *     dec r9d/cmp 0x19/ja @ed3-eda, jt @0x1408769e4 (26 arms): arm2->0x1408764dc
 *     (site 650a), arm16->0x1408766d8 (fallthrough site 6714) -- pefile-decoded.
 * Consequence: edc0's ring-header value is NULL at every shipped postinit entry --
 * raw MONO16 arm (edc0->a9890, fix #230) unreachable by THREE independent legs:
 * (1) arg7 NULL here, (2) entry+0x20 no-writer census (session820), (3) a860 mesh-only
 * (session821). Owner-lane names stand (J/I/K); D mints no competing name.
 */

/* session823 (fix #363): bulk preload 0x14027e980 ungated re-entry audit
 * (.pdata 0x14027e980..0x140288f2b exact; whole-body opcode census over
 * session619_text.txt: lea 3036 / mov 2534 / call 2025 / nop 1518 / ret 1 /
 * ZERO conditional branches -- no entered-flag/count gate/early-out exists):
 *   - Every invocation re-runs all 506 blocks (17b4a0 + 27e4b0 + 289030 +
 *     288f80 each; 2025 call lines = 506x4 + prologue probe). Raw head:
 *     488d8dd00e0000 @0x14027e9b4, 4883c308 (add rbx,8) @0x14027e9c1.
 *   - Callers exactly 2 (game 0x1405e7b8a / menu 0x1405f5c78); holder-init
 *     0x1402897b0 exactly 2 (scene ctor 0x1405e6ddc / menu wrapper ctor
 *     0x1408995d9) -- fresh map per holder, count [holder+0x2f80]=0 at bulk
 *     entry; cross-holder hits impossible (session85 map identity stands).
 *   - Same-holder re-entry (menu v16 via setter slot2 @0x140897497, session190
 *     finding 1) HITS in 27e4b0: probe je @0x14027e537 -> hit block
 *     @0x14027e652 copies cached entry; the ONLY a9940 decode in 27e4b0 is the
 *     miss @0x14027e5ac (after 8d1f50 cell alloc; count inc [rbx+0x10]
 *     @0x1408d1f88). So re-entry cost = 506x(probe+copy+assign), ZERO decode.
 *   - Assign hazard: 289030 (0x140289030..0x140289081) has NO duplicate test:
 *     allocs+memcpys name, holder-assigns 8ecde0 unconditionally. First entry
 *     slots are null (clean); re-entry overwrites live slots in place --
 *     old name string leaks; holder assign releases old pointee (8ecde0
 *     contract). Recorded as hazard, NOT claimed live corruption.
 *   - Dup idx5 sfx_gen_interact x2 stays inside the 506 (session81).
 * Fixes #84/#85 premise unchanged in shape; re-entry precondition for #84(ii)
 * is now exact: add an entered-flag in each init (or skip bulk when
 * [holder+0x2f80]!=0) -- do NOT merge holders. Owner-lane names (J/I/K inits)
 * stand; D mints no competing name.
 */


/* ---- session824 (worker-D): [voice+0xc] state machine + airwall triple ---- */
/* Evidence: worker-D/session824_out.txt (41/41 PASS). dll base 0x180000000.
   [voice+0xc] (0xbb40-stride voice objects; array base via ctx vt offset):
     0 = idle (audio_dll_voice_array_state_update @0x18002d448 skips; 58f40 arg2==0 gate)
     1 = claimed (plain store $1 @0x18001156e in build fn 0x180010fb9..0x18001159e;
                  CAS expected value eax=1 at 0x1800101cb/183dc/19296/19697)
     2 = active (CAS desired ecx/ebx/esi/edi=2 at those 4 sites; plain $2 @0x180059e29
                  r11=[rbp+0x2c0] full-path demote; init CAS 2->0 @0x180023062)
   Writers: lock cmpxchg @0x1800101cb (fn 0x180010080), @0x1800183dc (fn 0x180018160,
     imul $0xbb40 voice lookup + [voice+8] gen cmp, ebx=2 @0x180018370),
     @0x180019296 (fn 0x180019000, esi=2 @0x1800191fa), @0x180019697 (fn 0x1800193d0,
     edi=2 @0x1800195ca), @0x180023062 (fn 0x180023020, eax=2/esi=0 xor @0x18002304e);
     plain @0x180058fe1 (0, step==0&&arg2==2), @0x180059d3b (r14d=0 xor @0x180059baf),
     @0x180059e29 ($2), @0x18001156e ($1). FALSE FRIENDS (do not merge): param-block
     [rsi+0xc]=$1 headers @0x180023ab9/@0x180023c28 ([rsi]=0x1000,[+8]=0x1001);
     [rdi+0xc] div reads @0x180023c61/@0x180023d7c; $0xac44/+0xc int fields elsewhere.
   Airwall triple (mixer centre fn 0x180029480 family; gate @0x18002a7f0/7f9/896):
     [src+0x88] air-absorption factor f32 in [0,1]: setter token 0xC000 in
       audio_dll_source_setf_inner @0x180013550 (clamp comiss 0/1.0 @0x180013ee7/ef8,
       store @0x180013f01, refresh 0x180015bd0); getter @0x1800124a5 in
       audio_dll_source_getf_inner @0x180011e80; default 1.0f @0x180010b01.
     [ctx+0xa8] air multiplier f32: default 250.0f @0x180010b6c (paired [+0xa0]=5000.0f
       @0x180010b58 in same defaults fn 0x180010a10). NOT the [r8+0x238]+0xa8 int
       generation field (cmp sites @0x1800295a6/@0x18002b2b2 -- different object).
     [ctx+0xac] air threshold f32: NO ctx-side writer found in dll census this session;
       =0 comes from movups-zero ctor blocks @0x180002f49 (rdi obj) / @0x18002833a
       (rbx obj) -- src-shaped objects, do NOT cite as ctx+0xac birth. Airwall gate:
       xmm5=[src+0x88]*[ctx+0xa8] @0x18002a7f0/7f9; threshold xmm1=[ctx+0xac] @0x18002a896;
       arms @0x18002a842 (0 / +inf / interp divss @0x18002a8d5). Shipped births: 1.0*250=250
       > threshold(0) -> interp arm live in principle (live register fate unproven -- same
       bound as session817; do not claim the product is measured live). */

/* ---- session825 (worker-D): emitter+0x68 publish invariant + [chan+0x48]/[chan+0x4c] ---- */
/* Evidence: worker-D/session825_out.txt (54 PASS, 0 FAIL after 3 script-bug corrections
   recorded in PROGRESS). exe base 0x140000000.
   [chan+0x48] (audio_positional_channel, 0x70 alloc in b2e0): playback-progress counter,
     birth 0 @0x14028b3e9 (edi=0, sole edi def xor @0x14028b30c; sole DWORD writer in
     0x14028a000-0x140292000 band except env-ctor false friend [rsi+0x48]=0.66f
     @0x14028daf8 owner 0x14028da40 -- do NOT merge). Never advanced in dumped update
     path (b5c0 compares only: cmp [chan+0x48],[chan+0x4c] @0x14028b690).
   [chan+0x4c]: buffer total frames, birth = [[entry+0x10]]+4 @0x14028b404 (null->0):
     buffer_obj+4 = size>>1 (mono16) a9890 @0x1401a98d8/@0x1401a98d0; sibling +8 = freq
     (@0x14028b3ae -> [chan+0x3c] numerator). Ratio readers: 290020 slot-A @0x140290240
     (clamp vs 1.0, NaN->fallback @0x140290249), slot-B @0x140290644 (vs [r13+0x4c] entry
     threshold @0x1402906b0; null-chain keeps xmm8=2.0 [0x140bb4698] @0x1402904eb),
     2911f0 @0x1402915e9 (vs [rsp+0x108]=10.0). Shipped ratio = 0/frames = 0.0 (frames>0);
     frames==0 -> inf/NaN into blend weights (no trap; #128/#103 family, no new fix).
   [emitter+0x68]: library-ring ptr. Ctor zero @0x14028fc38. Publishers: shape-A
     0x1403384f0 (count=[x+0x250]-gated, slot=((base+i)%[x+0x248])*0x38+[x+0x240]
     @0x1403385a7-b3, stores @0x1403385ba/be); shape-B 0x1403fcbc0 x2 (name search,
     hit @0x1403fd093, miss/empty=NULL @0x1403fccdf). Inner ring header
     {arr+0x20,mod+0x28,base+0x2c,count+0x30} installed by 903730 (grow 8e2470
     @0x14090387a, zero @0x1409038ba-be, 28fa80 @0x1409038ca -> 8fdac0 @0x14028fba0).
     Invariant: published => modulo>0 (grow sets it); count==0 reachable but safe
     (290020 gates on count @0x140290081; 290c10/e40 entry null-tests exit). fd10 has
     ZERO +0x68 refs (0x14028fd10..0x14028fe61). => 290c10/e40 #DE statically unreachable.
*/

/* session826: listener publication + settings-volume sole readers.
   Listener block (mega 7425a0, owner 0x1407425a0..0x1407495f3): r15=rcx @0x140742625,
   r12=[rbp+0x908] @0x14074263a. Ticket lock [r12+0x848] (ticket++ @0x140748391,
   serving++ @0x1407484a5). Float cache [r12+0x800/804/808] written @0x1407483ca/d9/e3,
   ZERO reads inside mega (write-only in-fn). 2x 0x140175690 normalize @3f1/3fa;
   4 signmask flips (mask [0x140bb6380]=0x80000000 @404; @40c/429/439/456);
   alListener3f @748470 + alListenerfv @748482; ZERO alGetError; NO dirty-check.
   Settings gains: [game+0x1460] master (mute [game+0x15d8]), scales
   [+0xbacc0]@793547 / [+0xbacc4]@7935a5 / [+0xbb3c0]@793602 sole readers (n=1 whole-text). */

/* ---- session827 (worker-D): fix #315 dll-half verify (aux-send gainhf consume) ---- */
/* Evidence: worker-D/session827_out.txt (29 PASS / 0 FAIL after 2 script-bug corrections
   recorded in PROGRESS: ad80 edx-load window 8->16; a610 r12 sole-write xor @0x14028a64d).
   exe base 0x140000000, dll base 0x180000000.
   Exe spills (Intel dump): ad80 @0x14028af14: mov [rsp+0x20],edx @0x14028af06, edx=[mgr+0x55c]
     @0x14028aee9 (filter-id INT) -> send gainhf bits = int-as-f32 (id=2 -> 2.8e-45; id-dependent,
     NOT 2.0f). af80 @0x14028b056: mov [rsp+0x20],ecx @0x14028b040, ecx=[mgr+0x55c] @0x14028b03a
     -> int-as-f32 (~1e-41..1e-45). a610 @0x14028a72f/@a89b: mov [rsp+0x20],r12d @a722/@a88e,
     sole r12 write xor r12d,r12d @0x14028a64d -> bits 0 (0.0f exactly). ab50 @0x14028acff same
     filter-id spill family (session747 census stands; gloss REFINED here).
   Dll setter 0x180014630 (.pdata ..0x180015834), 0x20006 arm @0x180015289: record =
     [src+0xb0] + slot*0x20 (stride: add $0x20,%rcx @0x180015b20 in 15940 copy);
     fields +8/+c/+10/+14 = filter +4/+8/+c/+10 (movs @0x1800154e2-fb) or defaults
     {1.0,1.0,5000.0@0x459c4000,1.0} @0x1800154bc-d1; +0x18 = filter+0x14 @0x1800154fe (v1!=0)
     or [0x180076180]=250.0f @0x1800154d8 (v1==0) -> store @0x180015504.
   Filter arm (setter 0x180013550): gainhf bound [0,360.0 [0x180076188]] comiss @0x18001361b/62c,
     store [obj+0x14] @0x180013635, refresh call 0x180015bd0 @0x18001363d;
     refresh copies rec fields verbatim to src+0x4c.. @0x180013ddb-e01 -- NO clamp on gainhf.
     Exe spills bypass the 360 bound (arg2 path, no filter-setter call).
   Clone helper 0x180015940 callers=4 (@0x180011076/155ab/158f7/15c08): copies send array
     rec+0xc.. via ups/shuf @0x180015b10-48 (gainhf rides) -- clone-time copy, not per-block.
   Fix #315 disposition: dll consume VERIFIED (record+store+copy+refresh, no clamp);
     exe patch still needs [rsp+0x20]=intended-gainhf (f32 bits of the intended factor),
     verify-first stands (live wet/dry measure still the gate). */

/* session828 (fix #368 doc): exe-side velocity/cone inertness now param-census proven.
   exe alSourcef (n=29, IAT 0x140a977f8): params ONLY {0x100a GAIN x18, 0x1003 PITCH x5
   @0x140289976/b0a/d1d/a35c/bf30, 0x1020 REF_DIST x2, 0x1021 ROLLOFF x2, 0x1023 MAX_DIST x2};
   alSourcei (n=36, IAT 0x140a97800): {0x1009 BUFFER x14, 0x1007 LOOPING x5, 0x20005 DIRECT x8,
   0x202 RELATIVE x2, 0x1026 x2, 0x1 x5}; alListener3f n=1 0x1004, alListenerfv n=1 0x100f.
   NO 0x1001/0x1002 cone, NO 0x1004/0x1005/0x1006 position/direction/velocity writes via either
   setter, NO 0x1018 velocity-int. Detector note: naive imm-scan false-positives are setsockopt
   (WS2_32 IAT 0x140a97ab8, r8d=0x1005/0x1006 @0x1401c4fcd/4fa4) + [reg+0x1001/2] fields + CRT adds.
   dll mixer 0x180029480 (.pdata stub ..0x1800294d9): doppler arm @0x180029612-657 gated by
   [src+0x130]!=0 (birth 0 via xor ecx @0x180002ed3 -> [rdi+0x130]=al) AND comiss [0x1800731d0]=1.0
   vs [src+0x134] (birth 1.0 @0x180002f9b) -> jbe skip; ratio never taken on shipped births.
   ctx defaults: [ctx+0xfc]=343.3f bits 0x43aba666 @0x18002198f, [ctx+0xf4]=1.0f (alDopplerFactor
   @0x18001af52, unimported), [ctx+0x284]=1.0 @0x180021aa5. src velocity triplet [src+0x120/124/128]
   birth 0. Proof script: worker-D/session828.py -> session828_out.txt (0 FAIL). */

/* ---- session829 (worker-D): dll AL_PITCH setter validation (fix #354(i) dll-half close) ---- */
/* Evidence: worker-D/session829_out.txt (20 PASS / 0 FAIL after 2 script-bug corrections
   recorded in PROGRESS). dll base 0x180000000. Setter inner 0x180013550..0x18001418a;
   param 0x1003 jt row -> 0x180013686 (session815): count gate n in {1,6} @13694-69e;
   validate @136c9-d3: movss xmm1,[rcx]; xorps xmm0; comiss xmm0,xmm1; jb 0x1800140dc
   (LOWER BOUND ONLY: value<0.0 or unordered(NaN) -> CF=1 -> reject; NO upper comiss in
   store window 136d9-136e8: movss %xmm1,(%rdi)=[src+0] @136d9 + refresh 0x180015bd0 @136e3).
   Contrast: cone-inner 0x1001 arm @13717/71f HAS upper comiss vs [0x180076188]=360.0;
   0x1022 arm @138fd/905 HAS upper comiss vs [0x1800731d0]=1.0; gain 0x100a @1376b [src+4],
   maxdist 0x1023 @137ae [src+0x20], refdist/min-gain/class arms @13780/806/849/88c are
   lower-only (no upper comiss). Reject path @0x1800140dc: lea r8,[0x180075d98] ("Valu..." @.,
   bits 0x756c6156='Valu'), edx=0xa003, call logerr 0x18000b2c0 @140eb, xor al @140f0,
   ret @14109 -- [src+0] UNTOUCHED on reject (previous pitch persists). +Inf passes comiss
   (Inf>0, CF=0) -> stored to [src+0]; consumer steps: pitch load @0x18002a80a (session817)
   then ratio/clamp @2a907/90f -> step 0xff000 (255-clamp). Finite>255 also stores (huge-pitch
   clamp, not reject). Export wrapper 0x18001a130..0x18001a2c2 spills xmm2 @1a133, valpair
   lea r9 @1a21d, calls inner @1a22b. FMK/NON-FMK note: exe bdd0 divss@14028bf24 by r8d
   (=[holder+8] @bf05 or r13d=0 @bf0b) with NO clamp/test before alSourcef(0x1003) @bf30 --
   pitch-numer>0 & freq=0 -> +Inf -> STORED (silent wrong, dll steps at max 0xff000 = ultrafast
   chipmunk playback, no crash); numer==0 & freq==0 -> NaN -> dll REJECTED (pitch unchanged,
   log spam only); numer<0 & freq==0 -> -Inf -> rejected like NaN. Fix #354(i) exe-side guard
   remains the remedy (skip/clamp the divss when freq==0); dll side is coherent, no dll change. */

/* ---- session830 (worker-D): dll AL_GAIN setter validation + consumer clamp (fix #96 dll-half close) ---- */
/* Evidence: worker-D/session830_out.txt (32 PASS / 0 FAIL after 1 script-bug correction
   recorded in PROGRESS). dll base 0x180000000. Setter inner 0x180013550..0x18001418a;
   param 0x100a jt row -> gain arm @0x18001373d: count gate n in {1,6} @1374b-755 (je/jne
   0x1800136a0 count-miss); validate @1375b-765: movss xmm1,[rcx]; xorps xmm0; comiss xmm0,xmm1;
   jb 0x1800140dc (LOWER BOUND ONLY: value<0.0 or unordered(NaN) -> CF=1 -> reject; NO upper
   comiss -- asserted zero in store window 1376b-137b). Store movss %xmm1,0x4(%rdi)=[src+4]
   @1376b + refresh 0x180015bd0 @13776 (identical shape to pitch arm @136d9/e3, session829).
   +Inf passes (CF=0) -> stored to [src+4] verbatim; finite>1 stored (no 1.0 cap at setter).
   Reject path @0x1800140dc: lea r8,[0x180075d98] ("Valu.."), edx=0xa003, call logerr
   0x18000b2c0 @140eb, xor al @140f0, ret @14109 -- [src+4] UNTOUCHED on reject (previous
   gain persists; same shared reject as pitch). Sibling arms same fn: 0x1001 cone-inner
   @13717/71f HAS upper comiss vs [0x180076188]=360.0; 0x1022 @138fd/905 HAS upper comiss
   vs [0x1800731d0]=1.0; lower-only: maxdist [src+0x20] @137ae, ref [src+0x24] @137f1,
   [src+0x1c] @13834, mingain [src+0xc] @13877, maxgain [src+0x10] @138ba. Consumer (dll):
   (a) distance-mutation loop in fn 0x18002a49d..0x18002a842: mulss [src+4] @0x18002a7d4 +
   store back [src+4] @0x18002a7d9, guarded by minss clamps @0x18002a7a5/2a7d0 (finite
   soft-cap; minss passes NaN second-operand) -- the stored [src+4] is REWRITTEN per block.
   (b) gain clamp in fn 0x18002b230..0x18002b492: xmm2=[src+0xc] @0x18002b366, maxss
   [src+4] @0x18002b36b, minss vs [src+0x10] @0x18002b379, mulss [src+0x98] @0x18002b381,
   hi-cap comiss vs xmm4=[0x180076a3c]=1000.0 @0x18002b350/38d (store 1000.0bits 0x447a0000
   @0x18002b392 on over; under-cap stores xmm0 @0x18002b39c). So: setter stores anything
   >=0/+Inf; per-block clamp folds finite values into [[src+0xc],[src+0x10]] and caps the
   pre-helper product at 1000; +Inf gain -> clamp minss passes 1000-cap?? NO: minss vs
   [src+0x10] finite bounds it (Inf minss finite = finite), so +Inf gain becomes [src+0x10]
   (maxgain, birth 1.0) -- LOUD but bounded, no NaN/Inf reaches the sample loop from a
   stored +Inf gain. NaN gain is REJECTED at this setter (never stored). Exe inputs:
   bdd0 @0x14028bdd0: c390 @0x14028be95 -> mulss [mgr+0xe4] @0x14028be9a (NO clamp) ->
   cache [slot+4] @0x14028bebc -> mulss [holder+0x10] @0x14028bec5 -> alSourcef(0x100a,xmm2)
   @0x14028bed3; c390 @0x14028c390 clamps factor to [0,1] @c43e-4d, mulss [chan+0x38] @c450,
   second clamp [0,1] @c455-470 (comiss/ja -- NaN unordered falls THROUGH both clamps, so
   c390 CAN return NaN when denom [chan+0x34]-[chan+0x30]==0 and numerator==0 @c432; NaN
   then hits this dll reject -> previous gain persists, NO crash, log spam only). Finite
   c390 output is in [0,1]*[chan+0x38] unclamped above 1 if [chan+0x38]>1 (gain_scale
   writer verbatim, session230) -- dll setter accepts it, consumer clamp bounds it.
   [mgr+0xe4] writers: case-28 [game+0x1404] int @0x1407934ba (embed +0x1320 -> mgr+0xe4),
   game e4 verbatim @0x1407934ba, menu e4=0 (session97) -- menu path multiplies gain to 0.
   Case-28 non-positional GAIN sites multiply [game+0x1460] ([r12+0x10] float @0x1407934f1)
   by per-holder scales with mute-byte [game+0x15d8] zeroing @0x14079352c-53d -- same
   lower-only dll arm, mute is the only 0-guarantee. Fix #96 exe-side guard (c390 denom
   eps/clamp, session814 finding 4) remains the remedy; dll side is coherent. */

/* ---- session831: vorbis small-reader caller census + triad re-pin ---- */
/* Stream struct (0x770B, stack in cb460 via 0x1409a0e90) -- audio-relevant fields:
   +0x00 rate dword (c7940 writes, cb460 reads *rsi @cb57c)
   +0x04 channels dword (c7940 writes 1..16, cb460 reads *r14 @cb574)
   +0x30 file-callback obj (getc 0x1409b0538 / seek 0x1409b3360+3700) -- null => memory arm
   +0x38 file pos base, +0x40 cursor ptr, +0x48 file base, +0x50 end ptr
   +0x5c window byte (nibbles -> +0xa8/+0xac), +0x5dc page seq, +0x5e0 page len segs,
   +0x5e4 segment table ptr, +0x6e3 page flags, +0x6e4 first-byte buf, +0x6e5 cont flag,
   +0x6e8 packet idx (-1 = none), +0x6ec packet-state, +0x6f0 seg counter,
   +0x6f4 bit accumulator, +0x6f8 bit count (-1 = EOF), +0x700/+0x704 page tail fields,
   +0x764 triad scratch, +0x768 sample delta, +0x98 EOF flag (=1), +0x9c err code.
   Helpers: c2680 read32le (LE, 4 guarded), c2f00 read32be (BE, 4x read_byte),
   c2830 skip (unclamped +=n, EOF-detect only), c2ab0 ogg-sync (4 sites!),
   c2e70 read_byte (packet byte, [0x6e4] refill via c2db0), c2f90 read_bits (80 sites).
   Triad: c66a0 packet-header (bool, err 0x23), c68b0 window/decode-block (bool, single ret),
   c7440 overlap-add (SAMPLE DELTA, not bool). c7730 gate = c66a0 && c68b0, c7440 ret discarded.
   Owners minted session831: c2890 page-header, c2bb0 packet-open, c2f00 read32be.
   CONFLICTS arbitration (session831): D identity (vorbis) confirmed; G luaZ_* names
   for c2680/c2e70/c2f90 are stale (G self-corrected c2830/c2ab0/triad to vorbis_* sess130-131).
*/

/* ---- session832: vorbis packet-chain closure (read32be callers + c27b0/c2c20/c2db0 owners) ---- */
/* Helpers closed here (evid. worker-D/session832_out.txt, whole-exe census session619 dump):
   c27b0 read_bytes (119b): bounded bulk-read into dst, ret 1/0, EOF flag [stream+0x98]=1;
     SOLE caller c2890 @c29de (segment table -> [stream+0x5e4], len [stream+0x5e0], err 0xa).
   c2c20 packet_open_inline (386b, TRUE .pdata entry): inline-OggS variant of c2bb0 used by
     decode path; SOLE caller c66a0 @c66d3. Inline capture (cmp 0x4f/0x67/0x53) + c2890 @c2d60
     + cont-flag err 0x20, tail-jmp c2bb0 @c2d9d. Correction to session831 framing: NOT a
     fragment -- a real entry; and c2890's sole caller is c2c20, NOT c2db0 (session831
     window note wrong; census-decided).
   c2db0 packet_next (178b): segment feeder over [stream+0x5e4] table; callers 3 (c7940 x2
     @c7d52/@c7fb3 drain-loop + c2e70 read_byte refill @c2e8b). Writes [stream+0x6e4] first
     byte @c2e4c; [stream+0x6ec]/[+0x6f0] packet-state; err 0x20 on cont-flag.
   c2f00 read32be (137b): callers 3, ALL in c7940 comment-header block @c7dc8/@c7e59/@c7ed3
     (vendor-len / comment-count->[stream+0x20] / per-comment len) = Vorbis comment header
     BE32 reader (contrast c2680 LE page fields). Zero lea refs for all four (direct calls only).
*/

/* ==== session833 (2026-12-10): thread census + task-queue negative ==== */
/* device-mgr ctor owns a spawned task queue at mgr+0xa8; worker = 17d660 (queue) */
struct audio_device_mgr_queue_fields { /* mgr+0xa8 = thread_task_queue (0xf0B, ctor 17d220); name str 0x140b8698c; ring {arr+0x18,cap+0x20,head+0x24,count+0x28}; stop byte +0xd8; name ptr +0xe0; mutex +0x38, cond +0x88/+0x90 */ };
/* thread-start surfaces (exe-wide, session833 census): 17ccc0 thunk = 2 calls + 1 tail-jmp;
   _beginthreadex thunk 0x1409b771c = 2 sites (@17cd1c, @17d313); CreateThread IAT = 4 sites
   (@1cc4e8 helper-supervisor, @1ccae2/@1ccb7a audio-helper, CRT @9b7788). CRT proc 956750
   dispatches [thunk+8] (17ce20 or 17d660). alcMakeContextCurrent sites = 2 exe-wide. */

/* ==== session834 (2026-12-10): dynamic-load surface -- NO second audio backend in exe ==== */
/* Loader census (session619 dump, session834_out.txt 92/92): LoadLibraryA x12
   (opengl32/winmm/user32/dinput8/xinput1_1/dwmapi/shcore/ntdll/OSMesa/'Kernel32.DLL'
   + 2 GLFW-table-driven libEGL/GLES @8d575/@8de68), LoadLibraryExA x1 (@0ac450 CRT,
   rcx=r14 caller-supplied), LoadLibraryExW x4 (CRT lang, 0x800 SYSTEM32),
   GetProcAddress x101, FreeLibrary x22. All 28 loader owners have ZERO audio-IAT
   sites (census). GetProcAddress bands: egl/gles-gl 17 (@8d464 dispatch generic +
   @8d5e1.. literals), wgl 7, win32-init-input 17 (incl. timeGetTime via winmm
   @9146b -- SOLE winmm resolution; 'winmm.dll' bytes x2 only), osmesa 7,
   crt-sync 42 (SleepConditionVariableCS@95c6e0 .. CreateThreadpoolWork@964839),
   misc 7 (SetThreadDescription-via-kernel32 @17cb38, GetThreadDescription @1cda9c,
   RtlGetVersion @1d02e1, wine_get_unix_file_name @27b638, Toolhelp x3 @83a638+,
   CRT generic @9a4d5f rdx=r13 arg), other-early 2 (@0ac529 CRT generic rdx=rbp
   arg + @17cb38 counted in misc-adjacent), crt-late 2 (CorExitProcess @9b4ebb via
   wide 'mscoree.dll' @ab43a0 + @9c3f4c CRT generic rdx=r13).
   Generic dispatchers (never bind literals): gl_loader_dispatch @8d440
   (rcx=[drv+0x2a0], rdx=arg), CRT @0ac529 (rcx=rsi loaded module, rdx=rbp arg),
   @9a4d5f/@9c3f4c (rcx=rbx loaded, rdx=r13 arg) -- window scans near these are
   UNSOUND as contracts; classify by handle provenance, not by nearby string.
   Binary census (exe): alSourcePlay x1 / alcOpenDevice x1 (import names only),
   alGetProcAddress/alcGetProcAddress/alIsExtensionPresent/alcIsExtensionPresent/
   ALC_EXT/_SOFT/dsound/DirectSound/XAudio/xaudio/waveOut/waveIn = 0 each.
   Exe import DLLs (11): KERNEL32 174, USER32 65, GDI32 10, COMDLG32 1, ADVAPI32 1,
   SHELL32 8, WS2_32 23, OpenAL64 32, steam_api64 11, dbghelp 6, OPENGL32 42.
   Delay imports: none (both binaries). Exe has NO static WINMM/dsound/XAudio import.
   DLL side (OpenAL64.dll, 167 exports incl. alcGetProcAddress/alGetProcAddress +
   al/alcIsExtensionPresent -- never resolved by exe): imports WINMM 17 (waveOut*/
   waveIn* full set) + KERNEL32 45/USER32 1/SHELL32 1/ole32 7/CRT; backend names
   'wasapi'@180079aa0/'dsound'@180079aa8/'winmm'@180079ab0/'mmdevapi'@18007c870 +
   'dsound.dll'@18010e6f0 + WinMMBackendFactory RTTI -- the ONLY dynamic audio
   backend selection in the shipped set lives inside the dll (WASAPI preferred,
   DSound/WinMM fallbacks), invisible to and unselectable from the exe. */

/* ==== session835 (2026-12-10): OpenAL Gen/Delete lifecycle completeness ==== */
/* Complete exe object lifecycle (session619 dump, session835_out.txt 35/35 PASS):
   Gen census (IAT->sites, owner): alGenSources 4 in device_init abbd0
   (@abd18 poolA x24 loop, @abd82 poolB x1, @abdc8 poolC x2, @abe38 poolD x4
   = 31 gens), alGenBuffers 2 (@a9588 in a9550, @a98bf in a9890),
   alGenEffects 1 (@aba89 in aba70), alGenAuxiliaryEffectSlots 1 (@abab5 in
   aba70), alGenFilters 1 (@abebb in abbd0 -> mgr+0x55c). alc: Open 1
   (@abc79)/Create 1 (@abca8)/MakeCurrent 2 (@abcbc install, @ac0a0 NULL).
   Delete census: alDeleteSources 4 ALL in teardown abf80 (@ac018 x24 loop
   ecx=1 rdx=mgr+0x18+k*0x28, @ac038 poolB ecx=esi+1=1 rdx=[r14+0x3e0],
   @ac058 x2, @ac088 x4; each +alGetError) then MakeCurrent(NULL) @ac0a0 /
   DestroyContext @ac0aa / CloseDevice @ac0b3. alDeleteBuffers 7: used-error
   arms a9550 @a982e + a9890 @a990a (delete+valid=0), refcount-zero paths
   a9a37-frag @a9a52 / 8d93b0-tail @8d942c / 8d9470 @8d94b1 (all
   `cmp BYTE [wrapper+0x10],0; je skip-delete` then sized-free 0x14+0x10),
   shared assign-tails ecd74 @ecd8f + ece19 @ece34.
   ERROR-HANDLING TABLE: every Gen except alGenFilters is followed within 5
   insns by alGetError -- but the flush result is DISCARDED everywhere except
   the two BufferData-error arms (a9550 @a981c test @a9822; a9890 @a98f8 test
   @a98fe). Gen failure (id stays 0/stale) is never branched on: sources go
   live with id 0 (init @abd18.. continues unconditionally), effects/aux with
   id 0 feeding alEffecti/alAuxiliaryEffectSloti, filter with NO flush at all
   (@abebb -> alFilteri @abed2 untested). alcOpenDevice/alcCreateContext
   results stored untested (@abc7f/@abcae) -- session708 pin stands, re-verified.
   NEVER-DELETED SET: alDeleteEffects/alDeleteFilters/alDeleteAuxiliaryEffectSlots
   are absent from the 32 imports AND byte-absent from the exe (0 hits each,
   session835) -- the 3 EFX effects+aux slots+1 shared filter generated in
   abbd0/aba70 are freed only implicitly by alcDestroyContext in teardown
   abf80 @ac0aa (sole teardown ref = tail-jmp @89c61a, 0 direct callers).
   Pre-existing leak (fix #6/#375(i) stands): a9550 suffix-miss exit @a9856
   returns without alDeleteBuffers; valid==0 then suppresses the delete in
   every refcount-zero release -- one leaked AL buffer id per failed load.
   a9890 (raw fill) has NO suffix-miss path: Gen @a98bf -> BufferData @a98ed
   -> valid=1 @a98f3 -> used-error delete @a990a only. Do NOT cite "effects/
   filter deleted at shutdown" -- they are context-destroyed, never deleted. */

/* session836: indirect-playback (rand-pitch) completeness. The 49-owner IAT
   census (session835 re-verified: 289 sites, 128 alGetError) is owner-complete
   for DIRECT OpenAL -- every IAT owner already sits in PROGRESS/SYMBOLS/TYPES.
   The residual playback surface is INDIRECT: callers of 0x140289870 (40 E8
   sites exe-wide). Exactly 12 are rand-pitch-idiom adjacent (call 0x1409b379c
   rand; &0x7fff; cvtdq2ps; divss [0x140bb4d94]=32767.0; mulss; addss; store
   [rsp+0x28] pitch_stack; call 289870), in 8 owners: 0x140765ca0 x2 (wide
   family), 0x1407c2b80 x3, 0x1407c4720 x2, 0x1407ca7c0 x1 (319b tick-sound fn,
   sole caller 0x1407c2b80 @0x1407c3282, 0 qword refs), 0x140802c00 x1,
   0x140804d20 x1, 0x140824490 x1, 0x14084f550 x1. Pitch families (pefile
   consts): narrow rand01*0.2+0.9 -> [0.9,1.1] (x10); wide rand01*0.3+1.6 ->
   [1.6,1.9] (x2, both in 0x140765ca0). Consumer 289870 clamps pitch_stack to
   [0,4.0] (maxss @289960 / minss [0x140bb4908] @289964) before
   alSourcef(AL_PITCH=0x1003) @289976 -- rand pitches are inside by
   construction; the clamp only bites non-rand (direct float) callers.
   NaN caveat: maxss/minss are unordered-transparent to NaN, so a NaN
   pitch_stack would pass through -- unreachable via the rand idiom (bounded
   numerator/const), recorded for the #103 family only. ca7c0 also holds an
   UNDEFINED-BOUND integer div: idx = ([r9+0x74]+r8d) div [r9+0x70]
   @7ca7f8 with no zero test -- content-table divisor, #DE-shape if zero,
   owner-lane (vehicle-editor content), NOT a D-lane fix. Do NOT cite the
   editor big-switch owners (7c4720/824490, A/I-settled) as unnamed audio. */

/* ===== session837 (2026-12-10): NAME-COVERAGE audit of the audio ranges =====
   .pdata enumeration of 0x1401a9000..0x1401b2000 (146 fns, 97 not in
   SYMBOLS-D), 0x140289000..0x140291000 (81 fns, 14 not in SYMBOLS-D),
   0x14027e000..0x14027f000 (4 fns, 1 not in SYMBOLS-D). Every sampled
   no-symbol entry is a PROVEN non-audio function or a lintel stub:
   - 0x1401a8ea0 base slot0 dtor of vt 0x140b560a8 (COL 0x140bf6d40,
     TD .?AUevent@mm_physics_scene@@): stamp + sized-free 8, 0 calls,
     0 OpenAL. Siblings pinned by TD: 1a9040 (cone_twist/fixed create
     constraint events), 1a9220 (event_set_impulse_threshold),
     1a92b0 (event_set_activate_threshold), 1a9340
     (event_set_object_rope_node_link_data; dual-vec dtor, 2 frees via
     0x1409b6ac0), 1a9190/91c0/91f0/93c0 (plain sized-free dtors
     0x90/0x28/0x30/0x110). All 0 direct callers, 0 OpenAL.
   - 0x1401ae120 (984b): GL texture upload (glGenTextures @ae144,
     glBindTexture @ae15c, glTexParameteri @ae16f, glTexImage2D arm);
     caller @ae56b owns 1ae530. 0 OpenAL.
   - 0x14027e330 (326b): GL viewport setup (glViewport @e368,
     glDisable @e384, glDepthMask @e38c); sole qword @0xb151b8. 0 OpenAL.
   - Lintel stubs DO NOT SYMBOL AS ENTRIES: 0x14028b290 (self .pdata row,
     sole ref = jb loopback @28b2c6 inside the 28b233 scan fn) and
     0x14028c06c (self row, 0 insn refs, between bfd0 and c390). Same trap
     class as 0x14028ff44 (session814). Do NOT mint entries for them.
   CONCLUSION: the 49-owner IAT census (session835) is owner-complete
   from the .pdata side too -- no undispositioned audio function remains
   hiding in the audio ranges. Audit asserted 39/39
   (worker-D/session837_coverage.py -> session837_out.txt). */

/* session838: editor ring-header family + lintel fragment pin.
   ca7c0 [r9+0x70] zero-divisor audit: the {+0x68 table,+0x70 divisor,+0x74 base,+0x78 count}
   header (reached via [[editor+0xa0]+0xe8]) is read with a count-gate BEFORE every integer div
   in all five readers (ca7c0 jae @0x1407ca7e9, 804d20 jae @0x140804d44, 7c4720 loop-je @0x1407c7483,
   ca180 je @0x1407ca1d3 on the +0xe0 sibling layout {+0x60,+0x68,+0x6c,+0x70}, 6a2380 explicit
   cmp/jbe @0x1406a2f09/0e). Unsigned jae with idx>=0 subsumes the empty-ring case, so the div
   executes only when count>=1. No builder found that sets count>0 with divisor==0. */
typedef struct audio_editor_ring_header {
    void *table68;       /* +0x68 qword cell-ptr table ([table+rem*8]) */
    uint32_t divisor70;  /* +0x70 unsigned div divisor */
    uint32_t base74;     /* +0x74 added to idx before div */
    uint32_t count78;    /* +0x78 reader gate (idx<count) + empty test */
} audio_editor_ring_header;
/* 0x14028b233: .pdata row 93b, 0 callers -- fall-through tail of remove_channel 0x14028b210,
   NOT a callable entry (label only; do NOT mint as function). */

/* session839: sound-id -> file-name map for the 765ca0 creature-pain arms + ca7c0 editor tick.
   Grid: bulk preload (0x14027e980) copies each name into cell k at [holder+k*0x18] via 0x140289030
   (holder = embed+0x20); 0x140289870(rcx=embed, r8d=id) reads cell id (entry=(id+2)*0x18).
   id -> file: 1 = audio/misc/sfx_hud_examine_2.ogg (ca7c0 tail, pitch [0.9,1.1]);
   54 = audio/fx2/stormworks_injury_01.ogg, 55 = injury_02, 56 = injury_03 (765ca0 branch2, pitch [1.6,1.9]);
   500..503 = audio/fx6/pain_airshortage_1..4.ogg (765ca0 branch1, pitch [1.6,1.9], gain 0.8).
   Tortoise alerts are ids 493..499 (alert_01@493/+0x2e38) -- NOT played by 765ca0. */

/* session840: novelty-gate closure record (no new D-lane code finding).
   (1) Shipped WAV = 0: rom/audio ext hist {.ogg 881, .xml 5, .txt 1, .wav 0} (session840_verify 18/18 PASS).
   The .wav arm in 0x1401a9550 is gated by strstr-style search (0x14099f958 @0x1401a9749 vs ".wav" @0x140b87284,
   sole text ref @0x1401a973f) -- unreachable on shipped data; 0x140193960 RIFF parser + helpers 0x140193d50/0x140193f20
   (no .pdata rows, inline helpers -- SYMBOLS lines exist since session287) stay mod-facing only; fixes #88/#122/#165 context stands.
   (2) Music tile data_size re-verified: all 61 tiles (5 XMLs) frames*ch*2 == data_size exactly (ffprobe duration*rate);
   odd sizes are fading tails (main_theme_11 188996=1.071s, mood_*_12 2116800=12.0s, space_theme_09 576000=3.0s @48k) -- session94 finding stands, fix #25 mod-robustness only.
   (3) Lightning rebuild block (0x1402c88f0 %5 sin/cos + [+0x2f8..310] intensities): census = zero readers outside fn+ctor+play-reset
   (stores @0x1402c8956-6e rebuild, @0x1402c8a3e-66 last-tick 90000.0f override, decay [+0x310]*=0.85 @0x1402c8a77) -- dead stores in this build; do NOT cite them as audio or render inputs without a reader dump. */

/* ---- session841 (validator-semantics hygiene; see PROGRESS-D 2026-12-10 session841) ----
   symbols.py (PhysicsWorks/scripts/symbols.py + progress.py) validates against
   stormworks64.exe ONLY: function must be in exe .text AND chain-owner==entry
   (UNW_FLAG_CHAININFO followed); label/data must be in exe image. Consequences:
   - 0x1800* OpenAL64.dll addresses can NEVER pass (outside exe .text/image as
     any kind) -- the 31 effective D dll lines + 59e9b label are research record
     only, dropped by the validator by design. Do NOT kind-flip them to chase
     REJECTED.txt (label still fails: outside image). Real fix = multi-image
     validator support (fix #381, human/repo-lane) or a documented waiver.
   - 0x14050afbd: raw .pdata begin YES, chain-owner 0x14050aae0 -> label only.
   - 0x14050b330: chain-owner self -> true function entry (new, undumped body).
   All 31 dll addrs verified true dll .pdata begins in dll .text (session841).
*/

/* ---- session842 (fix-#109 precondition audit; see PROGRESS-D 2026-12-10 session842) ----
   Whole-binary alGetError liveness (session842_final.py, ALL PASS): 128 IAT sites =
   112 dead (eax overwritten before any read on every successor path) + 4 USED-relevant
   guards/liveouts to KEEP + 4 tail-jmps + 8 liveout/conservative. True USED guards:
   @0x1401a981c (a9550) and @0x1401a98f8 (a9890) -- test eax,eax at +1, delete-buffer
   on error. aa310 bucket (30 sites in 0x1401aa310..0x1401ab5d7): 28 dead + 2 liveout
   (caller discards return) = all 30 deletable, bytes FF15 disp32 (6B) each, NOP6.
   Fix #109 precondition (per-fn audit before deleting) SATISFIED for aa310; other
   buckets (abbd0 15, ab5e0 9, a9c40-poolB 10) still need their own walks -- recorded
   in fix #382. Do NOT delete the 2 guards or en-masse without the same walk.
*/

/* ---- session843 (fix-#109 remainder closure + error-flag semantics proof; see PROGRESS-D 2026-12-10 session843) ----
   Whole-binary alGetError liveness RE-RUN (session843.py, ALL PASS; xor-zero forms = DEFINE):
   113 dead + 3 USED-classified (2 true guards @0x1401a981c/@98f8 + 1 FP xor-al @0x1401aba26
   whose xor is a DEFINE) + 8 liveout + 4 tailjmp = 128.
   NEW NOP6 spec (FF 15 6B): abbd0 15/15 dead, ab5e0 8 dead + @aba0a FP-deletable = 9,
   a9cf2-owner 6/6 dead (incl. @a9e22 FP fixed). OWNER WARNING: 0x1401a9c40 has NO .pdata row;
   0x1401a9cf2 is the chain owner (raw==chain verified); do NOT mint 0x1401a9c40 as entry.
   Liveout CALLERS all discard (first post-call insn never tests eax before redefine):
   @a9f61 (a9f40 tail, sole caller ac120 @ac275 discards via aa310 call), @289ead (x3 callers),
   @55b553 (x2 callers), @5641a4 (x1 caller); @a9550/@a9890 liveouts same (a9940 @99e2 nop,
   aa090 @aa15b pops, 27e6e0 @27e832 test rbp). Tailjmp x4: sole callers all discard
   (@ac469 lea, @8600b6 mov, @abe9f/@ee4/@ef5 stores, @83dbb4 movss) -- patch = jmp-over/ret
   (REX.W jmp 7B, NOT FF15). KEEP ONLY: @981c + @98f8 guards.
   Error-flag semantics (dll, session601 dump): alGetError @0x18000b540 xchg [ctx+0xe8],0
   @0x18000b5df (atomic read-and-clear); setter @0x18000b2c0 lock cmpxchg-preserves-first
   @0x18000b46b (pending flag NEVER overwritten). Hence guards read exactly their own
   preceding alBufferData (a9550 ogg @96f7/wav @97fc; a9890 @98ed); head flushes can only
   clear, never taint. Deleting the 112+ dead flushes CANNOT change guard outcomes.
   Fix #382 EXTENDED to full 124-call spec (fix #383); #30/#43 specs untouched.
*/

/* session843 CORRECTION (same session; the a9cf2-owner sentence above is superseded by this block):
   0x1401a9c40 DOES have a self-owned .pdata row (0x1401a9c40..0x1401a9c52, unwind 0xc0f0b8, flags 0,
   chain-self). The poolB update spans 4 rows (a9c40/a9c52/a9cf2/a9f20) + a9f40 poll tail. Flush sites
   attach to the a9cf2 ROW (raw containment) -- "owner" in the block above means row, not chain-owner.
   The earlier "NO .pdata row / do NOT mint 0x1401a9c40" sentence is WITHDRAWN (scout error: rows are
   split at sub-function boundaries, so a naive owner() lookup for the entry returned the flush row).
   All 6 dead verdicts + NOP6 spec stand. Existing 0x1401a9c40 SYMBOLS lines stay valid. session843_fix.py.
*/

/* session844 (settings volume-default disphase; fixes #15/#19 REFINED, see PROGRESS-D.md session844):
   settings struct audio fields (owner 0x1402782f0, rcx=rbx=settings):
     +0x04 muted_sfx (bool getter 0x140192ce0, default 0) @0x14027837f
     +0x05 muted_music (bool getter, default 0) @0x14027839a
     +0x14 volume_master  key volume_master @0x140b50cf8  default 0.0f (xmm7)  [+0x14]=1.0f at reset 0x140278840 @0x1402788a2
     +0x18 volume_sounds  key volume_sounds @0x140b50bb0 default 0.0f (xmm7)  reset @0x1402788a9
     +0x1c volume_environment key volume_environment @0x140b50d38 default 0.0f  reset @0x1402788b0
     +0x20 volume_music   key volume_music @0x140b50d18 default 0.0f           reset @0x140278894
     +0x24 volume_voice   key volume_voice @0x140b50d90 default 1.0f (xmm6=[0x140bb434c]) reset @0x14027889b
   Chain: 0x140278050 reset(278840) @0x140278168 -> fd210(read dl=0) @0x1402781a9 -> [hit] 2782f0 / [miss] ret.
   Fresh profile (no save_data): loader SKIPPED -> volumes stay 1.0 (NOT silent). Partial profile
   (save_data present, volume_* key absent): getter stores 0.0 verbatim @0x1408f3ebc -> stomps 1.0;
   no post-load volume clamp in 278050 (clamps only +34/38/3c@[60,110], +40 exact{60,120,180}).
   Write path 0x140277eb0 (dl=1) re-saves stomped 0.0s verbatim -- partial silence made permanent.
   Fix spec (#384 refines #15/#19): defaults 0.0f -> 1.0f at @0x1402783b9/3d5/3f1/40d (use xmm6 not xmm7)
   OR getter-side preserve-on-miss; human decides. session844.py ALL PASS.
*/

/* session845 (settings loader full inventory; extends session844 #384; see PROGRESS-D.md session845):
   Loader 0x1402782f0 loads 31 fields via 5 getter families. ALL scalar getters store the passed
   default VERBATIM on read-miss; write-mode inserts only when [out]!=default (ucomiss/cmp/byte-cmp).
   Getter families (.pdata verified session845.py):
     int      0x1408f36c0 (miss @0x1408f3793/9a; fmt %lld [0x140ae2d18]) -- flags, hud_pinned_data_labels, FOVs(70), editor slots (0)
     float    0x1408f3de0 (miss @0x1408f3ebc/c5; fmt %f [0x140ae2218]) -- mouse_sens(0.0), mouse_aspect(1.0), vols, physics(0.0)
     s-int    0x1408f3920 (miss @0x1408f39f3/fa; movsxd write) -- language_file_store (def 1)
     bool     0x140192ce0 (miss @0x140192dcc/d1; 'true' [0x140ae221c]) -- muted x2 (0), hud_pinned x4 (1/1/0/1), tutorial/video/autosave(0), mouse_smoothing(1), wildlife(1)
     string   0x140190a90 (miss copies default mm_string @0x140190bc4; empty default) -- resume_save_name, issue_id, language_file_name
     hardcoded 0x14093dbd0 (miss stores 0 @0x14093dcb4/b6; NO param) -- third_person_camera_mode (+0xd0)
     subobj   fd3c0/fd570/fd750 (miss = bare ret, subobj UNTOUCHED) -- editor_preferences(+0x70)/keybindings(135x0x58)/default_appearance(+0xd4)
   DIVERGENT fields (loader-default != ctor/reset default; partial-save stomp targets beyond vols):
     mouse_sensitivity +0x2c: loader 0.0f (xmm7 @0x140278343) vs ctor/reset 0.1f (0x3e4ccccd @0x140277d8b/@0x140278867)
     flags +0x0: loader int 0 (r12d @0x140278323) vs reset bit2-set (or eax,4 @0x140278862); ctor 0 agrees with loader
     physics_timestep +0x40: loader 0.0f float-get (xmm7 @0x14027870d) -> post-load exact-match {60,120,180}
       else int-0 bits (@0x140278223-249,:mov [rdi+0x40],r13d where r13d=0); ctor QWORD 0x46 overlaps +0x40 as int-70 bits (not live)
     hud_pinned_data_labels +0x8: loader/ctor/reset all 1 -- AGREES (control)
     FOVs +34/38/3c: loader int 70 / ctor+reset 0x46 -- AGREES (int getters, NOT floats)
   Post-load (278050 @0x1402781db-24d) clamps ONLY FOVs to [60,110] (cmova/cmovb, r8d=0x3c edx=0x6e) + physics + data_version
   retry loop (cmp eax,4 ja @0x1402781b1; version 2/3 arms reset+save @0x1402781cb/d6; inc @0x140278255 until >=5).
   NO clamp on volumes/mouse -- session844 #384 premise generalizes to mouse_sensitivity (same getter, same fix-point).
   Fix #385 (documentation + refine #384): preserve-on-miss getter-side ONE-STORE fix covers all 31 fields;
   per-field default-bump would need N sites. Reopen gates in PROGRESS session845.
*/

/* session846 (fix #385 precondition audit; see PROGRESS-D.md session846):
   The 5 XML scalar getters are SHARED library routines, not settings-local:
     int   0x1408f36c0: 258 E8 sites / 129 owners (settings 2782f0: 8)
     float 0x1408f3de0: 451 E8 sites / 131 owners (settings 2782f0: 8)
     sint  0x1408f3920: 198 E8 sites /  41 owners (settings 2782f0: 1)
     bool  0x140192ce0: 263 E8 sites / 115 owners (settings 2782f0: 11)
     str   0x140190a90:  90 E8 sites /  32 owners (settings 2782f0: 3)
   RELIANCE PROVEN (3 families; miss-stores-default is the contract):
     vec2f xchg 0x140190dc0: list-present path stores nothing to [r15] pre-call
       (@0x140190eb6 x3 incl @fad/@fcf); no-list sibling @0x140190e7d pre-stores.
     0x1401d13d0: dest [rbp+0x10] fresh stack slot (1 pre-call ref = lea r9).
     load_from_node 0x140318e30: 52 float sites, e.g. @0x140319063 dest def+0x2b0 def 0.0f.
   => Fix #385 getter-side preserve-on-miss WITHDRAWN. Fix #386 = caller-side
   default bumps in 2782f0 only (volumes/mouse/flags). Subobj helpers fd3c0/
   fd570/fd750 + hardcoded 93dbd0 per session845 (untouched by this finding).
*/

/* session847: settings save-path dirty-skip + partial-save reachability (fixes #384/#385/#386 gate).
   Write arm (cfg [rcx+0x498]!=0): float 0x1408f3de0 ucomiss vs default, je skip insert; bool 0x140192ce0 cmp je skip;
   int 0x1408f36c0 cmp je skip; NaN (jp) inserts. Serializer 0x14093c3b0 walks inserted nodes only -> omitted keys stay absent.
   Load dispatcher 0x140278050: reset 278840 always first (@0x140278168); missing-file save-only @0x14027829f;
   v2 or-flags+inc-retry (no reset/save); v<2 inc-retry; v3/4 reset+save (volumes 1.0); parse-fail reset+save.
   Consequence: partial save_data (save_data present, volume key absent) is STABLE across restarts:
   read miss stamps default 0.0, write omits eq-value, next load re-stamps 0.0. Fix #386 caller-side bumps
   in 2782f0 ONLY (volumes 0->1.0, mouse_sens 0->0.1 @0x140278343, flags 0->4 @0x140278323) remain the shape;
   getter preserve-on-miss still contraindicated (448 owners, session846). Fresh-profile silence REFUTED (session844). */

/* session848: Vorbis comment packet is parsed-then-discarded on every .ogg load.
   Shipped corpus (881 files, pure-python strict Ogg walk + ffprobe 881/881 clean):
   packet#1 identical everywhere: type3 'vorbis', vendor_len=44
   'Xiph.Org libVorbis I 20150105 (snowman x4)', count=1, 'ENCODER=mm4' (11B),
   framing 0x01; total 75B. Loop-named subset (93) has NO LOOPSTART/LOOPEND either --
   looping is AL_LOOPING-driven (sessions164+), not tag-driven.
   Decoder c7940 stores vendor->[state+0x18], count->[state+0x20], ptrs->[state+0x28];
   refs inside c7940: +0x18 x4, +0x20 x3 (count cmps), +0x28 x6 (fills); zero readers
   outside (cb460 reads rate [state+0]/channels [state+4] only). Arena need for shipped
   files = round8(44+8)+round8(8)+round8(11+8) = 88B; overflow -> err 3
   (@0x1400c9f70/74), vendor-gate @0x1400c7df4, array @0x1400c7e8e, per-comment
   @0x1400c7f01 (NULLs ptr @0x1400c7f20). Lengths are LE (c2f00 shl8/add @0x1400c2f58).
   Cost per load: ~71 byte-reads (c2e70) + 3 arenas + copies; bulk preload decodes
   ~800 files => ~57k helper calls startup-only. Fix #388 = perf verify-first skip. */

/* session849: OpenAL Soft version audit (shipped 1.20.1 vs upstream 1.21..1.25.2).
   Shipped: OpenAL64.dll 1244672B sha256 7d477990da8e03afc7ab0058b65f5ac686a00ff3f89c30b5029469f280f3147c,
   FileVersion 1.20.1, PE timestamp 1589187156 (2020-05-11), 167 exports.
   Upstream Win64 soft_oal.dll (rename -> OpenAL64.dll; DO NOT use router/):
     1.23.1 2212352B sha256 4e2d830d2a3aa85bf17033aa50745e7c1a8bb11ae350fe14fedd2a1292a6e0e8, 176 exports, imports msvcrt only.
     1.25.2 3834368B sha256 3963b06e319180700be0bcc0d027336664bb3a4975876b4a5442f10746fab5b4, 176 exports (FileVersion string 1.25.1, upstream zip quirk), imports msvcrt+AVRT.
   Both export-supersets of shipped (167); exe's 32 imports present in all three;
   +9 exports in new builds (SOFT buffer-callback/ptr/layers + aux slot play/stop), 0 removed.
   Exe aux-send census: param AL_AUXILIARY_SEND (0x20006) x8, send-index r9d=0 at 8/8
   (owners 0x140289870/289a10/289bb0/28a2b0/28a610/28ad80/28af80) -- 1.21.0 MAX_SENDS 16->6 is safe.
   Relevant upstream fixes for exe paths (ChangeLog 1.25.2): 1.21.0 effect-slot-delete crash +
   WASAPI unopenable-device poisons all + async mixer; 1.25.0 looping-source memory issue +
   reverb-switch noise. Exe never fetches extension fn-ptrs (0 raw alGetProcAddress hits) --
   a swap changes dll internals only. Fix #389 = dll swap verify-first (see PROGRESS-D session849).
*/

// session850: send-index exact pin + zero-length voice packet path.
// Exe aux-send (alSource3i param 0x20006) index arg r9d == 0 at 8/8 sites:
// 0x1402899a3, 0x140289b38, 0x140289d4b, 0x14028a38a, 0x14028a72f,
// 0x14028a89b, 0x14028af14, 0x14028b056 (each: xor r9d,r9d within 7 insns
// before call; mov edx,0x20006 within 3). Upgrades session849 >=7 claim.
// Zero-length voice packet: aa090 @0x1401aa156(size=[rbp-0x40] Steam len,
// rate=[r12+0x30]) -> a9890 @0x1401a9890: frames=0, valid=1 @f3.
// Dll alBufferData inner @0x1800070a0: size gate is signed <0 only
// (test r15d; jns fallthrough @0x18000715e-61) so size==0 + freq>=1
// uploads through helper @0x180006660; no size==0 rejection pin.

// ---- session851: server64.exe audio-registration twin + chime client-only ----
// Server (separate link, SHA 4b20ceed...) imports NO OpenAL64.dll (8 dlls:
// KERNEL32/USER32/COMDLG32/SHELL32/WS2_32/steam_api64/dbghelp/OPENGL32);
// raw bytes: OpenAL=0, alSource=0, vorbis=0, \x01vorbis=0. Yet it carries
// 537 .ogg strings, ALL lea-referenced (541 refs, 0 unrefd) -- every one
// inside its bulk-registration twin.
// Server bulk: fn 0x1401a1e30..0x1401ac3d5 (42405B, sole caller
// 0x1404ef610 @0x1404ef688, rcx=[r12+0x20] holder): 506 straight-line
// blocks, callees exactly {0x1400ce420 x506 (string-init), 0x1401a1c90
// x506 (lookup), 0x1400ce7e0 x506 (publish), 0x14016db90 x506 (dtor),
// 0x1407ed900 x1 (alloca-probe at head)}. Name VALUES: 506 refs / 505
// distinct -- set-identical to client bulk 0x14027e980 (dup
// sfx_gen_interact x2 rides both). Server lookup 0x1401a1c90..0x1401a1e23
// (403B, 119 insns): hash probe (ring [rcx+0x1fa0], div %r12d
// @0x1401a1cf4, len-gate cmp [rdi+8], memcmp-analog 0x140818930
// @0x1401a1d11) then string-copy miss arm (0x1406ebc90 alloc +
// 0x1400cf850 grow + 0x1408180f0 copy @0x1401a1d56) -- callees
// {cf850x3, 8180f0x3, 82b3b8x2, 818930x1, 6ebc90x1}, ZERO IAT calls in
// body: no file read, no decode, no upload. Client twin 0x14027e4b0
// (554B) differs only by the miss leg 0x1401a9940 (decode+alBufferData).
// Consequence: server startup pays name-hash+copy x506, NEVER the
// ~505-file decode OpenAL upload the client pays (fix #84 scope stays
// client-only); no server-side audio perf/bug surface exists to audit.
// Client-only string: audio/misc/chime.ogg (stereo 44.1k, on disk) --
// sole exe-string absent from server; sole client lea-ref in fn
// 0x140839b20..0x14083a103 @0x140839bab -> 0x1401a9940 @0x140839bd3;
// 0 direct callers (vtable slot; CONFLICTS.md C-vs-H row stands).

// ---- session852 (WAV-arm + cb460 return discipline; fixes #88/#122 consolidated spec) ----
// 193960 WAV parser (0x140193960..0x140193d4f, single ret @0x140193d4e):
//   al=0 success (@0x140193d04 xor al,al) / al=1 FAIL (@0x140193d35 mov al,1) -- INVERTED vs
//   183600 (al=1 success). Gates (all -> fail tail): RIFF/WAVE magic @0x140193a1f-69 (->0x140193d08),
//   fmt==1 @0x140193bbb, ch in {1,2} ((ch-1)<=1 unsigned) @0x140193bc9-cd, rate [22000,49000]
//   (lea eax,[rdx-0x55f0]; cmp eax,0x6978; ja fail) @0x140193bd2-d8, bits==16 @0x140193bdf.
//   Out struct (r14=rcx): chan->[r14+0xc] @0x140193be6, rate->[r14+0x10] @0x140193bea (post-gate
//   only), size->[r14+8] @0x140193c7b (data chunk). Fail paths write NEITHER chan nor rate.
// a9550 wav arm (call 193960 @0x1401a97b2): al NEVER tested (next @0x1401a97b7 reads size).
//   Out block zero-init first: qword [rbp+0x1f]=0 @0x1401a9768 (size+chan), [rbp+0x27]=0 @0x1401a976c
//   (freq). => every 193960 fail uploads size=0/chan=0/freq=0 MONO16 (chan 0: eax=-1 jne @0x1401a97cf
//   skips frames store @0x1401a97e7) -> dll freq<1 reject (session830) -> USED guard @0x1401a981c
//   deletes + valid=0. Bounded waste (Gen+Data+Delete), NOT a crash. Fix #122 test shape:
//   test al,al; je ok; jmp guard-delete tail (valid stays 0, buffer deleted).
// a9550 ogg arm contrast: 183600 al TESTED @0x1401a9649 (jne @0x1401a96ff); cb460 return UNCHECKED
//   @0x1401a966b (imul chan*frames*2 @0x1401a9677). cb460 (0x1400cb460): success frames=ebp
//   @0x1400cb62a; -1 @0x1400cb687 (null @0x1400cb499 / header fail @0x1400cb4ef, BEFORE out writes);
//   -2 @0x1400cb676 (alloc fail @0x1400cb58b/5e1, AFTER out writes chan [r14] @0x1400cb574 /
//   rate [rsi] @0x1400cb57e post-c7730 @0x1400cb565). Fix #88(i): test eax<0 (sign) before BOTH
//   imuls (@0x1401a9677, @0x14027e808); -1 leaves chan/freq stale, -2 leaves valid chan/rate.
// 27e6e0 raw arm: cb460 @0x14027e7f9 unchecked; chan read [rsp+0xa0] @0x14027e7fe == wrapper-ptr
//   slot @0x14027e79a until cb460 overwrites -- on -1, size = ptr_low * (-1) * 2 (garbage) still
//   fed to a9890 (rate [rsp+0x34] stale); a9890 USED guard @0x1401a98f8 deletes. a9890 signature
//   (obj,pcm,size,freq) has NO channels/format param: MONO16 @0x1401a98dc + frames=size>>1
//   @0x1401a98d0 unconditional -- stereo edc0 sound = double-length half-pitch (fix #88(ii)).
// Shipped scope: 0 .wav under game/ (session852 census) => wav-arm fail shape is mod-only;
//   all 881 shipped .ogg are 1-2ch (session793) => >2ch ogg fallthrough (@0x1401a96c3 jne
//   @0x1401a96df) is mod-only. Session163 rate gloss [22050,49050] SUPERSEDED by [22000,49000].


// ---- session853 (a9550 exit-path heap obligations; fix #392 bail targets byte-exact) ----
// a9550 ogg-arm heap (all via 0x1409b6ac0 sized-free unless noted):
//   [rbp-0x19] filebuf {ptr @-0x19, size @-0x11} -- 183600 OUT (r9=&[rbp-0x19] @0x1401a9635);
//     freed on success @0x1401a969a (RCX=[rbp-0x19], then zeroes size) and on 183600-fail
//     @96ff @0x1401a970e (conditional on size!=0).
//   [rbp-0x9] path-copy {ptr @-9} -- freed on success @0x1401a96af and on fail @0x1401a9723.
//   [rbp+0x7] path HOLDER -- STACK struct (zero @0x1401a9608, &passed @0x1401a9639); its
//     internal ptr is the [rbp-0x9] buffer, never separately freed. [rbp+0x17] pcm ptr zero-init.
//   Merge @0x1401a9729: test rbx; nonzero -> free(rcx=rbx) via 0x1409aa8a4 then zero slots.
//     rbx: 183600-fail leg = 0 (defs @0x1401a95b9=0 only; success @9662 file-size is AFTER
//     the @9649 test, unreachable on fail); success legs rbx=[rbp+0x17] pcm (@96ed/@97f2).
//   => #392(i) TRAP: a cb460-fail bail jumping to @96ff then FALLING THROUGH to @9729
//     would free rbx==FILE-SIZE ([rbp-0x11] @0x1401a9662) as a heap pointer. Correct bail:
//     duplicate the two @96ff frees, then jmp 0x1401a9817 (valid=1+guard) -- WAIT: on
//     cb460-fail the buffer was never uploaded; valid must stay 0. Correct: duplicate frees,
//     then jmp to the @9856-style tail (free [rsi] name) WITHOUT alBufferData and WITHOUT
//     setting valid. Reviewer: the @9817 path sets valid=1 -- do NOT use it for cb460-fail.
// 193960 internal (a9550-facing): head frees OLD out [rcx] @0x140193994; fail tail @d08 frees
//   [rbp-0x30] filebuf @0x140193d17 + [rsi] path @0x140193d2c; success tail frees [rsi] path too.
//   => on EVERY return a9550 owns no path heap; #392(iii) bail = delete Gen buffer + fall to
//      name-free tail only.
// cb460 internal: [r12] pcm_out written ONLY @0x1400cb60f (success). -2 (@654): free work
//   @657 (9aa8a4) + stream c9ff0 @65f (+9aa8a4 @671 if [rbx+0x80]==0). -1 (@67d): stream
//   c9ff0 @682 only. Callers own NOTHING on -1/-2; pcm slots stay caller-init 0.
// 82dd0: 9 b6ac0 frees, all temps; out holder never freed inside. 183600 frees its own temp
//   buffer after 182d10 on both arms (@0x140183712/@0x1401837aa) -- caller owns only out.
// 183600 jt (RVA 0x1838c0): 0,1,5->armA @36d5; 2,3->armB @376d; 4->clear @37e4 (al=0 no-read).
//   al=0 only clear-xor @382d + success movzx @3764; al=1 @3876 (fail/>5). >5 -> @3831 -> al=1.
// 27e6e0 miss: wrapper 0x14 published in cell @0x14027e7bc BEFORE cb460; pcm [rsp+38]=0,
//   size [rsp+40]=0. #392(ii) bail: skip a9890, fall through to @84a name-copy/publish (invalid
//   entry stays cached like a library miss) -- frees NOTHING (wrapper is cell-owned).
// Gen leak: on @96ff/@9856 exits the @0x1401a9588 buffer id is never alDeleteBuffers'd
//   (valid=0, wrapper release skips delete) -- this is fix #375(i)/#314, NOT #392; do not fold.


// ---- session854 (map callbacks + UI deleting dtors + chunk rows; NEW entries/labels) ----
// audio_library_entry (0x18 = map elem size from music-holder ctor @0x140289838 edx=0x18):
//   +0x00 wrapper ptr (buffer_obj 0x14) -- freed by entry_dtor via 0x1409b6ac0 @0x140288fa4
//   +0x08 size dword -- zeroed by entry_dtor @0x140288fab (session853: name ptr slot? NOT
//     re-derived here; ctor only zeroes [+0]/[+8]) ; +0x10 holder_field {wrapper*,ref}
//     -- ctor: 0x14017b550 default-mm_string @0x140288f5b then [entry+0x10]=0 @0x140288f6a;
//     dtor: 0x1408d9470(&entry+0x10) @0x140288f96 (alDeleteBuffers-on-zero @0x1408d94b1).
//   Map is constructed by 0x14095c9f8(rcx=holder+0x20, edx=0x18, r8d=0x1fa=506 buckets,
//     r9=entry_ctor, [rsp+20]=entry_dtor) @0x140289825-846 and destroyed by
//     0x140289f40 (rv: 0x14095c928 same args @0x140289f69) -- closes the session7 map note.
// two-word holder-elem (0x10): {+0 wrapper*, +8 refcount}; ctor 0x14028a530 zeroes both;
//   used by audio_emitter_ctor 0x14028fbc0 vecs @+0/+0x20/+0x40 (edx=0x10, r8d=2 -> 2 buckets,
//   elem-dtor 0x14028c490) and 0x1403380b0 @+0x678 (r8d=4 -> 4 buckets). Same shape as
//   0x14028c480 holder_field_zero_ctor (single-qword sibling).
// c_ui_channel_bar (sizeof 0x90, sized-free edx=0x90 in 0x14028c750) + profiler (0xe8):
//   scalar deleting dtors share base-destroy 0x1401e0530 ([this]=0x140b93570 @0x1401e0579,
//   frees [this+0x30] string via 0x14089da60 @0x1401e0553) + flags&1 sized-free
//   (0x14095c65c). Vtables: channel_bar @0x140b7b438 (COL 0x140bd7e80, TD rva 0xccfcb0),
//   profiler @0x140ba87f8 (COL 0x140bd9a40, TD rva 0xce54e0); slot0=deleting-dtor, slot1=
//   build_children (0x14028c4d0 / 0x14028c820, already named in SYMBOLS-D).
// Chunk rows (DO NOT mint as functions; lines in SYMBOLS-D are kind=label):
//   0x14028b290 = tail of remove_channel (0x14028b210): hash-scan erase chunk.
//   0x14028c06c = tail of attenuation_calc (0x14028bfd0): competitor scan chunk.
//   0x14028ff49 = mid chunk of emitter positional-play (entry 0x14028ff10): index/fade chunk
//     (calls 0x140290020 play_positional_sound_from_library_entry @0x14028ffde).


// ---- session855 (lifecycle byte-audit re-verify + row-split pins; REFINED/labels only) ----
// audio_device_init 0x1401abbd0 (.pdata ..0x1401abf76, int3 pad @abf76):
//   lock released @0x1401abc67 BEFORE alcOpenDevice @0x1401abc79; NO handle
//   test in windows @abc79..abca8 (device) or @abca8..abcbc (context);
//   MAX_AUX out [rsp+0x30] dead (0 post-query mentions); GenFilters@abebb ->
//   Filteri@abed2 NO flush between. Static IAT text counts (4 GenSources loop
//   sites / 15 alGetError) are NOT dynamic counts (31 gens via loops).
// audio_device_teardown 0x1401abf80 (.pdata ..0x1401ac118, pad @ac118):
//   ZERO [mgr]/[mgr+8] stores (stale handles dangle); no flush after final
//   MakeCurrent/Destroy/Close tail @ac0a0..ac0c7.
// audio_effect_slot_init 0x1401aba70 (.pdata ..0x1401abae3): flush after EVERY
//   Gen/Effect/Aux call incl. tail-jmp alGetError @0x1401abadc -- contrast
//   with the unflushed GenFilters pair in device-init (per-site discipline).
// audio_env_layer_update 0x14028d410 row split: head ..d439 / main d439..d7c7 /
//   epilogue d7c7..d7d8 (ret @d7d7). Row starts d439/d7c7 are chunks (0 sites),
//   NOT entries; head jne @d427 -> epilogue. NOTE: lock-fail int3 @d87d/d914
//   are in subchannel_set_gain 0x14028d7e0 (..d966), not d410.
// Emitter positional-play (entry 0x14028ff10) chunks: pre ff44..ff49 (5b) /
//   mid ff49 (s854) / tail fff1..90013 (2nd play call @fffe) / epilogue
//   90013..90019 (ret @90018). All labels, 0 sites each.


/* ===== session856: positional update scan-order + hash/ring erase semantics =====
   .pdata: 0x14028b5c0..0x14028bdc1 (2049b) positional update; 0x14028b210 remove_channel
   (single-slot vtable @0x140b7cf98, abs64 sole); 0x1408d1dd0 ring erase (NEW mint).
   Phase order in b5c0: a610 routing -> bfd0 loop (count re-read/iter @b63e) -> 16-slot
   kill scan (exact-0 kill @b665 + vcall remove @b69b) -> top-K insertion (div @b708,
   cap 0x10) -> 16x16 pointer-match eligibility (@b7cd..b957) -> ineligible stop
   @b960 -> c1b0 plays @bcb6 -> bdd0 @bcd8.
   Erase fn 8d1dd0: slot=(head+idx)%cap div @1de6; 8ec420 destroy(slot,0) @1df9;
   shift-compact movups cells @1e32-37; count-- @1e48; free-if-empty @1e57 / shrink-half.
   remove_channel hash scan: div @b298, bucket*0x10, cmp [cell],chan @b2ae -> erase
   @b2b9; post-erase jmp skips inc (swap-remove order; count re-read @b2c2/jb).
   a610 lock: acquire @a65f ticket @a677 release @a6a7 BEFORE scans; loop1 bound
   CACHED r15d=[rsi+0x110] @a6b7 (8-byte cells [rsi+0x100]); loop2 same shape.
   c390 flags: +0x130 source gameobj+0x4930 (zero-write only @7d3e6c, fn 0x1407d3570);
   +0x131 source [char+0x274] live (set-1 @769d60, clear @769ffd/53de48, zero @4d32f9).
   [0x140bb4908]=4.0f, [0x140bb413c]=0.5f, [0x140bb434c]=1.0f (pefile session856b).
   Env subchannel byte+0xc: 1 imm-write (start @28a133), 0 imm-clear in env TU
   (stop clears via word @28a1f1) -- fix #17 premise narrowed, see PROGRESS session856. */
typedef struct audio_positional_hash_ring {
    void *buckets;            /* +0x00 [mgr+0x10] */
    uint32_t cap;             /* +0x08 [mgr+0x18] divisor (pow2 NOT required) */
    uint32_t pad0c;           /* +0x0c */
    uint32_t head;            /* +0x1c [mgr+0x1c] ring head */
    uint32_t count;           /* +0x20 [mgr+0x20] */
} audio_positional_hash_ring;

/* session858: aux-slot/send param semantics (hypothesis 1b killed) */
/* alAuxiliaryEffectSloti(aux_objid ecx, param edx, effect_objid r8d):
   param 1 = AL_EFFECTSLOT_EFFECT (dll arm 0x180004746: effect-id lookup +
   install via 0x180003190); param 3 = AL_EFFECTSLOT_GAIN (jump table tail
   0x1800046cd: r15d==0/1 bool -> byte [auxobj+4]); param 0x10000 =
   AL_EFFECTSLOT_AUXILIARY_SEND_AUTO bool (never used by exe).
   dll enum strings: AL_EFFECTSLOT_EFFECT @fileoff 0x7ae88,
   AL_EFFECTSLOT_GAIN @0x7aea0, AL_EFFECTSLOT_AUXILIARY_SEND_AUTO @0x7aeb8.
   Per-aux-slot object holds ONE effect pointer (no indexed effect array):
   each [mgr+0x550/+0x564/+0x570] aux slot object takes its own effect. */
typedef struct pw_aux_slot_obj {
    /* +0x00 */ uint32_t obj_id;            /* OpenAL aux slot object id */
    /* +0x04 */ uint8_t  gain_auto_bool;     /* AL_EFFECTSLOT_GAIN bool */
    /* ... effect pointer installed by dll setter (internal) ... */
} pw_aux_slot_obj;
/* alSource3i(src ecx, 0x20006 edx, v1 r8d, v2 r9d, v3 [rsp+0x20]):
   v1 = aux slot obj id, v2 = send INDEX (0..MAX_AUX_SENDS-1, exe always 0),
   v3 = filter obj id (0 = NULL -> dll default coeffs).
   dll 0x20006 case @0x180015289: needs 3-int vector; slot lookup
   (0x180013460) error-if-missing; index bounds vs [ctx+0xb0] MaxAuxSlots
   (error string "Invalid send %u" @fileoff 0x75290, "Effect slot auxiliary
   send auto out of range" @0x72398); filter coeffs copied into
   AuxSend[index] cell stride 0x20 at [src+0xb0] base:
   cell+0x00 slotobj ptr, +0x08/+0x0c/+0x10/+0x14/+0x18 filter coeff copies.
   alSourcei(src, 0x20005, v1): v1 = aux slot obj id -> src direct filter
   coeffs at [src+0x98..0xa8] (dll @0x180014f8f arm); v1=0 -> defaults. */
typedef struct pw_aux_send_cell {
    /* +0x00 */ void    *slot_obj;          /* aux slot object ptr */
    /* +0x08 */ float    f0;                /* copied filter params */
    /* +0x0c */ float    f1;
    /* +0x10 */ float    f2;
    /* +0x14 */ float    f3;
    /* +0x18 */ float    f4;                /* send gain coeff */
} pw_aux_send_cell; /* stride 0x20 */

/* ===== session859: dll getter inner + int-setter arm bodies + distance trio =====
   .pdata: getter-inner 0x180012cd0..0x180013408 (alGetSourcei export 0x180017300);
   seti-core 0x180014630..0x180015834; float-inner 0x180013550..0x18001418a;
   int-inner 0x180014190..0x18001462c. Enum strings (dll .rdata, session859 scan):
   AL_BUFFERS_QUEUED @0x18007aff0, AL_BUFFERS_PROCESSED @0x18007b008,
   AL_BYTE_OFFSET @0x18007ae50, AL_SEC_OFFSET @0x18007ae28, AL_SAMPLE_OFFSET @0x18007ae38,
   AL_STREAMING @0x18007ae80, AL_DIRECT_FILTER @0x18007aee8, AL_SOURCE_TYPE @0x18007ae60.
   Byte-jt tables (pefile): float @0x180014158->tgt @0x18001410c (16);
   int @0x1800145dc->@0x1800145c0 (16); setter-core @0x1800157e8->@0x1800157c4 (8 valid);
   getter @0x1800133d8->@0x1800133ac (11 valid). Float consts: [0x180076188]=360.0,
   [0x1800731d0]=1.0, [0x180076168]=10.0, [0x180076180]=250.0 (pefile bit-checked).
   Distance trio (exe voice writes only): MAX [src+0x20] lower-only @0x180013780;
   ROLLOFF [src+0x24] lower-only @0x1800137c3; REF [src+0x1c] lower-only @0x180013806
   (count 1|6 -> comiss 0 jb reject @0x1800140dc 0xa003 -> store -> refresh 0x180015bd0;
   +Inf stores, no ceiling). 0x1022 [src+0x08] range [0,1.0] @0x1800138cf (exe never writes;
   NOT the offset cell). OFFSET family 0x1024/25/26: float arm @0x180013923 / int arm
   @0x180014acb store [src+0xd0]=param-id + [src+0xc8]=double(seconds/bytes/samples).
   Getter: 0x1010 STATE @0x180012e49 side-effect promote [src+0xd8] 0x1012->0x1014 via
   0x180011e10 when mixer says done; 0x1015 PROCESSED @0x180012e9e counts [src+0xe0]
   chain (exe never reads); 0x1016 QUEUED @0x180012ee6 counts streamed buffers up to
   [state+0x2c8] (exe refill gate reads this, never 0x1015). */
typedef struct pw_dll_src_geti_state {
    /* +0xd4 */ uint32_t src_type;        /* 0x1028 STATIC / 0x1029?/0x1030 STREAMING (0x1027 get) */
    /* +0xd8 */ uint32_t state;           /* 0x1010 get; 0x1011/12/14 lifecycle */
    /* +0xc8 */ double   offs_value;      /* 0x1024/25/26 set/get (float-cvt arm) */
    /* +0xd0 */ uint32_t offs_param;      /* last offset param id written */
    /* +0xe0 */ void    *queue_head;      /* buffer-node chain (0x1015/0x1016 counts) */
} pw_dll_src_geti_state;


/* session860: dll getf-inner param->cell map + 11e10 cursor-refresh leaf + alGetError TLS error cell.
   getf-inner 0x180011e80 (.pdata ..0x18001274a): byte-jt @0x180012718 idx=param-0x1002,
   cmp 0x31 ja ->0xa002 @0x180011ecf; count!=1&&!=6 (or triplet!=3&&!=6) -> err 0xb2c0.
   src cells (r10=src): +0x00 GAIN(0x1003), +0x04 PITCH(0x100a), +0x08 0x1022,
   +0x0c 0x100d, +0x10 0x100e, +0x14 CONE_INNER(0x1001), +0x18 CONE_OUTER(0x1002),
   +0x1c REF(0x1020), +0x20 MAX(0x1023), +0x24 ROLL(0x1021), +0x28/2c/30 POS(0x1004),
   +0x34/38/3c VEL(0x1006), +0x40/44/48 DIR(0x1005), +0x4c.. 6f(0x100f),
   +0x7c 0x20009, +0x80 0x20007?, +0x84 0x20008, +0x88 0xc000, +0x8c/90 pair(0x1030),
   +0x94 0x1031, +0xc8 offs double(0x1024/25/26). INT-group {0x1007,0x1010,0x1015,
   0x1016,0x1027,0x1033}+0x202 delegate to geti-inner 0x180012cd0 @0x18001258a (cvtdq2pd).
   11e10 leaf (NO .pdata): slot=[src+0xec], count=([state+0x198]-[state+0x190])/47936
   (magic 0x2bbfbe60626f6c59 sar13 -- exact, NOT /48000); slot>=count or tag mismatch
   -> [src+0xec]=0xffffffff return 0; hit -> return 1. Entry stride 0xbb40=48000.
   alGetError: pending error at [ctx+0xe8], xchg read-and-clear @0x18000b5df. */
typedef struct pw_dll_src_getf_cells {
    /* +0x00 */ float gain;          /* 0x1003 AL_GAIN */
    /* +0x04 */ float pitch;         /* 0x100a */
    /* +0x08 */ float air_absorp;    /* 0x1022 [0,1] session859 */
    /* +0x0c */ float f_100d;
    /* +0x10 */ float f_100e;
    /* +0x14 */ float cone_inner;    /* 0x1001, 360 birth */
    /* +0x18 */ float cone_outer;    /* 0x1002 */
    /* +0x1c */ float ref_dist;      /* 0x1020 */
    /* +0x20 */ float max_dist;      /* 0x1023 */
    /* +0x24 */ float rolloff;       /* 0x1021 */
    /* +0x28 */ float pos3[3];       /* 0x1004 POSITION */
    /* +0x34 */ float vel3[3];       /* 0x1006 VELOCITY */
    /* +0x40 */ float dir3[3];       /* 0x1005 DIRECTION */
    /* +0x4c */ float sixf[6];       /* 0x100f, count-6 only */
    /* +0x7c */ float pf_20009;
    /* +0x84 */ float pf_20008;
    /* +0x88 */ float pf_c000;
    /* +0x8c */ float pair1030[2];   /* 0x1030 */
    /* +0x94 */ float f_1031;
    /* +0xc8 */ double offs_value;   /* 0x1024/25/26 shared (getf arm @0x18001212a) */
    /* +0xec */ uint32_t cursor_slot;/* 0x180011e10 validated slot; 0xffffffff=stale */
    /* +0xf0 */ uint32_t cursor_tag; /* entry+8 tag compare */
} pw_dll_src_getf_cells;
typedef struct pw_dll_state_cursor {
    /* +0x190 */ void *cursor_base;  /* entries stride 0xbb40=48000 */
    /* +0x198 */ void *cursor_end;   /* count=(end-base)/47936 in 11e10 */
    /* +0xe8 */ uint32_t *pending_error; /* alGetError xchg cell ([ctx+0xe8]) -- ctx-relative note */
} pw_dll_state_cursor;


/* session861: dll export wrapper layer (all true .pdata entries, pefile-asserted;
   validator rejects these as exe-outside-.text -- permanent in-file records, session860 finding 5).
   Wrapper shape (session862 head dumps): anchor 0x1800237a0 (TLS ctx fetch+refcount) ->
   handle-table lookup ((id-1) shr 6 / bt / imul stride) -> inner dispatch -> unlock x2/free.
   Exceptions: alBufferData @0x180007000 is THIN (11 insns -> 0x1800070a0, flags=0);
   alSourcePause @0x180018130 / alSourceRewind @0x180018fd0 are 20-insn thins -> *v forms;
   alSourcePlay/alSourceStop (session860) likewise thins -> *v.
   Inners: setf 0x180013550 (alSourcef/alSource3f x3), seti-core 0x180014630 (alSourcei/alSource3i x3),
   geti 0x180012cd0 (alGetSourcei), aux-bind 0x180003190 (alAuxiliaryEffectSloti param==1). */
struct pw_dll_export_wrappers_session861 {
    /* offsets are dll VAs (image base 0x180000000), not struct fields */
    uint64_t alSourcef;          /* 0x18001a130 */
    uint64_t alSourcei;          /* 0x18001a480 */
    uint64_t alSource3f;         /* 0x180017ba0 */
    uint64_t alSource3i;         /* 0x180017d80 */
    uint64_t alGetSourcei;       /* 0x180017300 */
    uint64_t alListener3f;       /* 0x18000e920 arm stores ctx+0x250/254/258 */
    uint64_t alListenerfv;       /* 0x18000ef30 arm stores ctx+0x268..0x27c */
    uint64_t alDistanceModel;    /* 0x18001add0 lea -0xd001 test */
    uint64_t alEffectf;          /* 0x18000a1d0 */
    uint64_t alEffecti;          /* 0x18000a460 */
    uint64_t alFilterf;          /* 0x18000d100 */
    uint64_t alFilteri;          /* 0x18000d390 */
    uint64_t alAuxiliaryEffectSloti; /* 0x180004390 biggest wrapper (499 insns) */
    uint64_t alDeleteBuffers;    /* 0x180007f80 */
    uint64_t alDeleteSources;    /* 0x180015e60 -> voice-release 0x180010080 */
    uint64_t alGenBuffers;       /* 0x180008420 no-ctx: out unwritten */
    uint64_t alGenSources;       /* 0x180016050 no-ctx: out unwritten */
    uint64_t alBufferData_thin;  /* 0x180007000 -> 0x1800070a0 */
    uint64_t alGenEffects;       /* 0x18000a780 */
    uint64_t alGenFilters;       /* 0x18000d660 */
    uint64_t alGenAuxiliaryEffectSlots; /* 0x180004f10 */
    uint64_t alc_five;           /* OpenDevice 0x18001d430, CreateContext 0x18001c730, MakeCurrent 0x18001cda0, DestroyContext 0x18001d120, CloseDevice 0x18001de20, GetIntegerv 0x18001e990 */
    uint64_t alSourcePause_thin; /* 0x180018130 -> 0x180018160 (NOT exe-imported) */
    uint64_t alSourceRewind_thin;/* 0x180018fd0 -> 0x180019000 (NOT exe-imported) */
    uint64_t voice_step0_bare_ret_label; /* 0x180059e9b bytes 4881c488030000415f415d415c5f5b5dc3 -- LABEL only */
};

/* session863 (2026-12-10): #30/#43 patch bytes + housing verdict (proposals only, NOT applied).
   #30 target 0x1402895e0..0x1402897a7: fade @289640 f30f117940 488b4550 488b08 c6415401;
   overwrite slot @289650 4489655c (4B); epilogue @28977f. Cavecode 25B:
   41 83 ff 04 72 0e 48 8d 4d 50 e8 <rel32 8d8cf0> e9 <rel32 28977f> | skip: e9 <rel32 289654>.
   #43 target 0x1401ab5e0..0x1401aba4d: call 93c5c0 @ab70f e8ac0e7900, nop @ab714 (90, 1B only);
   div @ab833 f77128 (rcx=[[[rsi]]]); epilogue @aba26 32c0 (NOT aba11). Cavecode 34B:
   84 c0 74 <r8> 488b06 488b08 83792800 74 <r8> e9 <rel32 ab715> | bail: 488bce e8 <rel32 8d8cf0> e9 <rel32 aba26>.
   Housing: longest fn-tail cc pad binary-wide 20B @1409dcec2; near-target 9B / 3+12+13B.
   Both need an appended >=25B/>=34B cave; rel32s MUST be recomputed for the chosen cave VA
   (illustrative values in session863_patch_out.txt assume in-function cave VAs -- DO NOT copy).
   Encodings round-trip verified (session863_patch.py). */

/* session864 (2026-12-10): shipped crash.dmp + asset integrity (documentation only).
   crash.dmp (149253B, 2026-05-31): MDMP 8 streams; Exception tid1272 code c0000005
   addr 0x14074dba7 (mid-insn in shipped bytes; owner .pdata 0x14074c470..0x14074e016),
   info[1]=-1; dump exe ts 0x69f06d34 size 0xd89000 != shipped ts 0x6b0b0b98 sizeOfImage
   0xd8f000 (build mismatch -- VAs approximate); OpenAL64 ts 0x5eb91254 matches shipped.
   Fault window = scene-object staging (guards [r14+0x494]/[rbx+0x2408]/[rbx+0x2100] chain,
   lea rdx=[rcx+0x1680], stores [rbp-0x78]=0x100/[rbp-0x74]=0xc0, [rsp+0x50]=rax..., call
   0x14074e020 @0x14074dbe1); NO OpenAL call in window; fault-thread stack: 0 OpenAL returns.
   Do NOT cite as #30/#43 evidence. Custom stream 0xfff0 undecoded (Steam-private).
   Assets: rom/audio 887 files (881 ogg + 5 xml + attributes.txt), 0 zero-byte, 0 bad-head,
   channels 786 stereo/95 mono (vorbis id+11), tiles 61/61 exist; data_size PCM bytes
   (2646000=15.0s@44.1k stereo16 arithmetic; space 2880000 -- rate not re-run this session).
   SHA-256 manifest: worker-D/session863c_manifest.txt. */
struct pw_crashdump_session864 {
    uint64_t fault_owner_begin;   /* 0x14074c470 */
    uint64_t fault_owner_end;     /* 0x14074e016 */
    uint64_t fault_addr_recorded; /* 0x14074dba7 = byte+1 of mov [rsp+0x50],rax @0x14074dba6 */
    uint32_t dump_exe_ts;         /* 0x69f06d34 != shipped 0x6b0b0b98 */
    uint32_t openal_ts_match;     /* 0x5eb91254 == shipped dll */
    uint32_t ogg_stereo;          /* 786 */
    uint32_t ogg_mono;            /* 95 */
};

/* session865 (2026-12-10): shipped DATA side -- request completeness + sfx_layer shapes.
   Regex census over rom/data/**/*.xml (session865c.py; strict XML parsers FAIL on
   hundreds of shipped tiles -- bare numeric attrs, e.g. <transform 30="-2.17".../> --
   the game cfg parser is lenient by construction; do NOT re-run ET on rom/data).
   A (data-XML names) = 198 distinct / 536 sfx_layer refs (846 audio/ occ. total);
   B (rom/audio files) = 881; A-B = EMPTY (no shipped request lacks a file).
   Layers: 436 in 223 files. Empty slots: start 101 / loop 182 / end 277.
   Absent attrs: start 76 / loop 31 / end 105. Distinct: start 79 / loop 89 / end 30.
   sfx_gain: 1.0 x180, 1 x123, absent x99, 0.5 x12, 0.6 x9, 200 x9 (liquid_rocket*), ...
   Engine (standing pins, not re-dumped): loader 0x14028fa80 -> [desc+0x00/0x18/0x30]
   mm_strings @0x14028f8b9/f915/f97b; getter 0x1408f3de0 default-verbatim on miss.
   Exe-string presence (31/206) is a MEANINGLESS proxy -- resolution is via 0x14027e4b0.
   Imports: exe OpenAL 32 (all in dll 167 exports); steam 11 (no voice API);
   exe winmm.dll x2 log-string only; no wasapi/dsound/xaudio/capture in exe. */

/* session866 (2026-12-10): redundant-setter audit -- NO shipped dirty-check exists.
   Strict test (session866.py): comiss/ucomiss with a [reg+0x4] operand within
   28 insns before the call. alSourcef 29/29 NO-CMP (GAIN 0x100a x19, PITCH
   0x1003 x5 @289976/289b0a/289d1d/28a35c/28bf30, trio 0x1020/21/23 x6);
   alSource3f 6/6 NO-CMP (all POSITION 0x1004). [slot+4] (gain cache, ctor 1.0f):
   written at every gain site, read NOWHERE as a gain (21 raw [reg+0x4] reads in
   audio ranges all hand-classified: 3 pool vec3 loads @1a9c72/1a9d3e/1aa5d3 +
   18 emitter-struct fields). Flush pairing: 24 gain sites + flush, 5 pitch sites
   flushless (session843 deletability stands). Fixes #4/#32/#57/#91/#93 verify-first
   gates UNCHANGED (bit-exact + NaN-not-equal); this is the completeness premise. */

/* session867 (2026-12-10) WAV-arm reachability + exe-embedded .ogg literal census
 * (closes the "is the WAV arm ever shipped-reachable" question session790/821-class
 *  left as prose; census script worker-D/session867.py -> session867_out.txt,
 *  TOTAL FAILS=0; no new fix minted -- fix #122 (193960 return ignored @0x1401a97b2)
 *  is now proven mod-only exposure):
 *   - exe ".wav\0" literal count = 1 @0x140b87284 (fileoff 0xb85a84), sole xref
 *     lea @0x1401a973f inside 0x1401a9550 (verified on session619_text.txt).
 *   - 0 .wav files anywhere under game/; 0 data-XML .wav refs (846 .ogg refs).
 *   - exe-embedded distinct .ogg literals = 537; ALL resolve to disk files
 *     (embedded-minus-disk = EMPTY). 344 disk files have no embedded literal
 *     (pattern-generated: footsteps *_00..08, creature zombie_*, hand-rolled
 *     mixes -- reached via code/data, not literals).
 *   - no .mp3/.flac/opus/wma strings or files anywhere (prod formats: .ogg only).
 * Do NOT re-census the embedded .ogg literal set; re-run session867.py instead.
 */

/* ===== session868 (2026-12-10 19:42 UTC): OggS page CRC census =====
   Strict sequential OggS walk of all 881 shipped .ogg (rom/audio/**):
   18,930 pages, 0 bad CRCs (Ogg CRC-32 poly 0x04c11db7, CRC field zeroed),
   0 seq breaks (contiguous from 0), 0 granule decreases, 0 serial changes,
   BOS x881 (first page only), EOS x881 (at EOF only), 0 trailing bytes,
   corpus stream SHA-256 2075cb3b0580472d174930a28d66f438a4d06b7c1dbbdf163e3cec5a59b2e62e.
   Page types: 17168 plain, 881 BOS(0x02), 881 EOS(0x04), 0 continued(0x01).
   Exe side: audio_vorbis_page_header_read 0x1400c2890 never reads/verifies
   the stored page CRC -- shipped cleanliness is encoder-side only.
   Method/durable: worker-D/session868.py -> session868_out.txt (TOTAL FAILS=0).
*/

/* ===== session869 (2026-12-10 19:43 UTC): packet-lacing / page-geometry census =====
   Strict packet reassembly walk of all 881 shipped .ogg (rom/audio/**):
   241,678 packets = 2643 headers (pkt0 30B x881, pkt1 75B x881, pkt2 3683B
   stereo x786 / 3547B mono x95) + 239,035 audio (min 1B, max 1079B at
   fx4/white_noise.ogg pkt138, mean 300.9B, 0 zero-length). Page geometry:
   nseg max 63 (table bound 255), page body max 5143B, 181,420 seg==255 lace
   entries ALL in-page continues, 0 CONT-flag pages, 0 page-spanning packets,
   0 empty-segtable pages, 0 anomalies (CONT == prev-page-last-seg-255 iff).
   Exe fit: audio_vorbis_packet_next 0x1400c2db0 segment feeder indexes
   [stream+0x5e4]+idx bounded by [stream+0x5e0] per-page -- shipped pages
   never exercise the cross-page arm; 0x1400c77f0 packet-snapshot check is
   a true .pdata entry (0x1400c77f0..0x1400c7938) with 0 call sites in dump.
   Method/durable: worker-D/session869.py -> session869_out.txt (TOTAL FAILS=0).
*/

/* Session870 (2026-12-10): shipped-audio reference census -- bulk vs exe-string vs data-corpus.
   Join over all 881 rom/audio/**/*.ogg (session788 bulk table + exe byte search +
   rom xml/txt/lua basename corpus; worker-D/session870.py -> session870_out.txt, TOTAL FAILS=0):
     (bulk,exe,corpus) = {(T,T,F):475, (T,T,T):30, (F,F,T):237, (F,T,F):30, (F,T,T):2, (F,F,F):107}
   - Bulk preload 0x14027e980: 506 entries / 505 unique; sole duplicate name
     audio/ui/sfx_gen_interact.ogg (slots holder+0x00 idx0 and holder+0x90 idx5).
     All 505 bulk names appear as full-path strings in the exe.
   - Corpus-only 237: named by data XML (sfx_data audio_filename_* attrs, session865
     shape) but absent as full paths from the exe -- loaded on demand by name.
   - Exe-only 30: stormworks_crash_large/small 01-04, stormworks_door_open_02/03,
     whistle, lightning_close/far/mid 01-06, chime -- hard-coded in exe tables,
     not in bulk table nor data corpus (thunder/splash fragments in exe are
     shaders/notifications, not audio paths).
   - 881/881 files SHA-256-unique: 0 byte-identical duplicates; no dedup saving.
   - No 'audio/...%...' format-construction strings in exe (0 hits): the 107
     below are not reachable via printf-style name building either.
   - Unreferenced-by-name 107 files: full path absent from exe AND basename absent
     from every rom xml/txt/lua AND (spot-checked) absent grep -a over rom/ incl.
     .mesh/.phys binaries: 11,774,751 B on disk, 78,387,420 B granule PCM
     (final granulepos * ch * 2; e.g. fx4/horror_ambience_1 6.07MB PCM,
     fx2/lappingwater_loop 5.21MB, fx3/boathittingwater_loop 5.29MB; wet
     footsteps x10, zombie_idle_06/07, thunder 01-05, swimstroke 01-07,
     propulsion loops, legacy fx/fx3 engine/ductedfan sets, sfx_gen_navigate,
     sfx_hud_pause). Reachability via save-embedded strings / workshop mods /
     future content packs NOT excluded -- recorded as name-unreferenced only.
   Method/durable: worker-D/session870.py -> session870_out.txt (TOTAL FAILS=0).
*/

/* session872: networked play-sfx trio + equip request (recv/apply in mega 0x14085f6a0) */
struct audio_net_play_sfx_event_0x48 { /* type 163 (0xa3), vt 0x140b9f360, alloc 0x48 */
    void *vfptr;              /* +0x00 */
    uint64_t type_id;         /* +0x08 = 163 */
    int32_t sound_id;         /* +0x10 */
    float pos[3];             /* +0x18 vec3 (12B) */
    float pitch;              /* +0x30 (creator xmm6 arg; handler stack [rsp+0x20]) */
    float f34;                /* +0x34 (handler [rsp+0x28]) */
    float f38;                /* +0x38 (handler [rsp+0x30]) */
    float f3c;                /* +0x3c (handler [rsp+0x38]) */
    float f40;                /* +0x40 (handler [rsp+0x40]) */
    /* serializer 0x140226190 also reads handler-side [rax+0x30..0x40] floats;
       b2e0 stack mapping in handler @0x140865b36-6b: byte50=1, byte48=0 */
};
struct audio_net_play_equipment_sfx_event_0x38 { /* type 41 (0x29), vt 0x140b93350, alloc 0x38 */
    void *vfptr;              /* +0x00 */
    uint64_t type_id;         /* +0x08 = 41 */
    int32_t id10;             /* +0x10 */
    int32_t id14;             /* +0x14 */
    char name[0x10];          /* +0x18 mm_string-ish via 0x1401889c0 (17b430 ctor in recv block) */
    uint8_t flag28;           /* +0x28 bool (==1) */
    int32_t f2c;              /* +0x2c */
    int32_t f30;              /* +0x30 */
    /* handler @0x1408647b1: discards string build, reads +0x28 byte, +0x2c/+0x30 floats -> 783690 */
};
struct audio_net_play_creature_sfx_event_0x18 { /* type 172 (0xac), vt 0x140b66310, alloc 0x18 */
    void *vfptr;              /* +0x00 */
    uint64_t type_id;         /* +0x08 = 172 */
    int32_t sound_id;         /* +0x10 */
    uint8_t type_byte;        /* +0x14 (edi/r8b at creator) */
    uint8_t sub_byte;         /* +0x15 (esi/r9b at creator) */
    /* handler @0x140865e2c: id -> 0x140546e20 lookup; type_byte 0/1/2 arms -> 0x140290c10/0x140290e40 via 0x140783690-class plays */
};
struct audio_net_req_play_equipment_sfx_event { /* client->server request, vt 0x140b63648, same serializer 0x140225310 */
    void *vfptr;              /* +0x00 */
    uint64_t type_id;         /* +0x08 (req type id not dumped -- creator stamps differ) */
    int32_t id10;             /* +0x10 */
    int32_t id14;             /* +0x14 */
    char name[0x10];          /* +0x18 */
    uint8_t flag28;           /* +0x28 */
    float f2c;                /* +0x2c = 1.0f at both traced creators @0x14076a93e/@0x140773b7e */
    float f30;                /* +0x30 = 1.0f at both traced creators */
};

/* session873: play_sfx field names CLOSED (sender emit census + handler map).
   Creator 0x140230d30 frame math (raw): xmm3 -> +0x30 (dist_min), caller
   [rsp+0x20] -> +0x34 (dist_max), [rsp+0x24] -> +0x38 (gain),
   [rsp+0x28] -> +0x3c (pitch), [rsp+0x2c] -> +0x40 (field40).
   Handler @0x140865b36-6b forwards in that order to 0x14028b2e0 stack args.
   Senders (12 sites / 5 owners, session873_out.txt): id families 0x88+mod3
   (0x14041384d/0x140530898/0x14076f479: xmm3=2.0 [0x140bb4698] or owner-var;
   stack {30/15,1,rnd,0.8/0.5}), 0x96 broadcast (0x140452580 x4: xmm3=5.0
   [0x140bb4960] or owner-var; stack {30.0 [0x140bb4b98],1,1,1}),
   0x8e/0x90 rand (0x14075ac10 x5: xmm3=50.0 [0x140bb4bc8]; stack {500.0
   [0x140bb4cb8],1,0.5,1}). All finite constants -- no unclamped send-side
   NaN/inf source found; handler side still forwards verbatim (fix #96 class).
   f34/f38/f3c/f40 in audio_net_play_sfx_event_0x48 above = dist_max/gain/
   pitch/field40 respectively. */

/* session874: play_sfx/creature recv factories + library leaf + mega jt extent.
   Leaf 0x140288f30 (12B, no .pdata): base + id*0x18, NO bounds check.
   Callers (8, all rcx=[r13+0x138a8]): type163 @865b25 (net id),
   type172 @865f2b/@86600b/@8660ea (count-gated table ids),
   type180 @8666cd/@8668e0/@8669d2/@866bd2 (rand16+0x8b x3, 0x6e x1).
   Factories: 8f9ab0 (0x48, type 0xa3, vt 0x140b9f360) / 8f9dc0 (0x18,
   type 0xac, vt 0x140b66310); recv cases 22b0b4/22b174 delegate 1:1.
   Mega jt RVA 0x8682bc: dispatch cmp ecx,0xc3 @0x14085f7ec (196 entries,
   idx0..195, idx195 -> 0x1408681ed type196; idx196 = 0xCCCCCCCC pad).
   Duplicates: 0x85f978 <- types 8/91/154 (no-op tail), 0x864ef0 <- 130/131.
   Type180 handler block 0x1408662a5 (label, inside mega): sub-dispatch
   on [r12+0x20] {0,2,3} -> leaf plays, 1 -> state clear. */
struct audio_library_entry_0x18 { /* leaf stride 0x18 */
    void *buffer_obj;   /* +0x00 (ctor 0x140288f40 zero) */
    uint64_t field08;   /* +0x08 (ctor zero; size-or-name per session854) */
    void *holder;       /* +0x10 (mm_string holder, 0x14017b550) */
};

/* session875: type180 = c_server_to_client_event_hook_fish (RTTI TD RVA 0xccdc88
   '.?AUc_server_to_client_event_hook_fish@@', COL 0x140bf0320, vt 0x140ba4b90).
   Factory 0x1408fa5b0 (true .pdata ..0x1408fa63b, sole caller recv @22b321);
   creator 0x1402315e0 (true .pdata ..0x14023171f, 3 callers @519a41/@519ade/@85e484);
   serializer 0x1402287d0 (NO .pdata row, val-risk; streams 5 dwords then
   tail 0x140188b50 0x40B blob). Handler mega block @0x1408662a5 reads
   +0x10 via 0x140547050, +0x14/+0x18 via 0x140546e20, +0x1c via 0x140590370,
   sub-dispatches on +0x20 {0,2,3 play / 1 state-clear}. CONFLICTS rows
   pre-exist for all three (A/E/F/I) -- D lines align, no arbitration. */
struct audio_net_hook_fish_event_0x68 { /* type 180 (0xb4), vt 0x140ba4b90, alloc 0x68 */
    void *vfptr;              /* +0x00 */
    uint64_t type_id;         /* +0x08 = 180 */
    int32_t id10;             /* +0x10 (handler 0x140547050 lookup key) */
    int32_t id14;             /* +0x14 (0x140546e20) */
    int32_t id18;             /* +0x18 (0x140546e20) */
    int32_t id1c;             /* +0x1c (0x140590370) */
    int32_t sub_dispatch20;   /* +0x20 (0/2/3 play, 1 clear) */
    float blob[16];           /* +0x24..0x63 (0x40B; 1.0f defaults at +0x24/+0x38/+0x4c/+0x60) */
};

/* session876: alBufferData frame provenance CLOSED (session240 UNPROVEN discharged).
   Entry rsp=R: args rcx=buffer edx=format r8=data r9d=size [R+0x28]=freq.
   Wrapper 0x180007000 (alBufferData export RVA 0x7000, NO .pdata row):
     sub 0x48 -> rsp=R-0x48; mov 0x70(rsp),eax @0x180007015 (=R+0x28 freq);
     mov eax,0x20(rsp) (stores freq at R-0x28 = 70a0 5th-arg slot);
     movl $0,0x28(rsp) @0x18000700d zeroes R-0x20 (=70a0 [rsp+0xb8] slot);
     call 0x1800070a0 @0x18000701d (sole caller).
   Inner 0x1800070a0 (NO .pdata row): mov rsp,rax; push r12/r14/r15; sub 0x70
     -> rsp=R-0xd8. [rsp+0xb0]=R-0x28=FREQ (gate cmp $1,%r8d @0x180007189:
     freq<1 -> 0xa003 reject @0x180007199; freq==0 REJECTED).
     [rsp+0xb8]=R-0x20=wrapper-zeroed (and $0xfffffff0 / and 7 cmp 4 gates
     @0x1800071b8/1dc are VACUOUS on this entry path -- do not cite as freq gates).
   Stage -> helper 0x180006660 @0x18000728d (sole caller): [rsp+0x20]=chan-count
     byte, [rsp+0x28]=chan-select byte, [rsp+0x30]=data, [rsp+0x38]=r11d=freq
     (stores @0x18000726b-282, from format-table bytes @0x180007232-24c).
   Helper 0x180006660 (NO .pdata row): entry rsp=R-0xe0; frame rsp=R-0x198.
     [rsp+0xe0]=chan-count @0x180006693, [rsp+0xe8]=chan-select @0x180006718,
     [rsp+0xf8]=freq @0x18000674e (test $3 alignment only, never a zero gate);
     size div/remainder + overflow gates @0x1800068a2/68cf-68d6 (0xa003/0xa004).
   Exe sites (IAT 0x140a97790, all [rsp+0x20]=freq before call):
     OGG 0x1401a96f7 ([rbp+0x67] via cb460 rate @0x1401a9686-89, stored @96df-96e6);
     WAV 0x1401a97fc ([rbp+0x27] via 193960 @97b2, stored @97e7-97ee);
     voice/raw 0x1401a98ed (caller r9d->ebx @98a5, stored @98e9).
   USED-guard clears on ANY dll error (wav @0x1401a981c-83a via alGetError;
   voice @0x1401a98f8-9916) -- freq==0 now proven dll-rejected, so guard
   deletes rate-0 voices as before; no premise change.
*/

/* session877 (2026-12-10): hook_fish blob +0x24 downstream (closes session875 boundary).
   Handler mega block 0x1408662a5..0x140866c5c (label inside 0x14085f6a0..0x1408685cc):
   five-dword resolve (session875) -> [rbx]+0xa0 vcall world-pos chain
   (r14 @0x14086631d, rbx @0x14086633b/36a/384, each null/0 -> abort 0x14085f96c).
   Sub-dispatch on [ev+0x20]: 0 -> arm0 @0x140866350; 2 -> arm2 @0x140866737;
   1 -> arm1 @0x14086694a (0x140543fc0 detach, [r15+0x1e8]=-1, no audio);
   3 -> arm3 @0x140866973; else abort.
   ARM0 blob path (the ONLY blob read in the block -- census: 1x lea [r12+0x24]):
     rdx=[r12+0x24] @0x1408663f4 -> rcx=&stack [rbp+0x13f0] -> 0x140179f20
     (16 floats [rdx]..[rdx+0x3c] widened to 16 doubles [rcx]..[rcx+0x78]).
     Tail: rax=[a9a0-obj]+0x60 via 0x140178880 @0x14086640c -> 0x140175e80
     adds vec3 [+0x60..0x77] into [rbp+0x13f0] in place @0x14086641b
     (blob[0..2] += worldpos). Then holder-byte fork @0x140866446
     (cmp BYTE [0x140cef64f],0):
       cef64f==0: ring push A 0x1401a6b20 (rcx=r13+0x18590, rdx=[r15+0xc8],
         r8=&[rbp+0x13f0]) @0x140866435; then push B 0x1401a6d30 same args
         @0x140866468 (both seed 0x90 objects; vt 0x140b83d30 vs 0x140b674d8).
       cef64f!=0: 0x140178730 copies vec4 [rbp+0x13f0] -> [r15+0x108]
         (16 qwords) @0x1408664f5-fc, no push.
     Pre-push datum loop @0x1408663be-d8: entry [rax+0x24] vs [ev+0x18] equality
     je 0x140866472 selects rbx=[rbp-0x48] offsets ([rax+0x268] holder) for the
     @0x1408664e4/4dd push pair; mismatch falls to @0x1408663f4 blob path above.
   ARM2 (no blob read): vecs built from consts ([0x140bb3ec0]=0.05,
     [rbp+0x20]=0x3cf5c28f, [rbp+0x24]=0x3dcccccd) -> 0x140308d30 @0x1408668a6;
     queue 0x1401a7320 @0x1408667b0; leaf rand16+0x8b @0x1408668da -> b2e0/c490.
   ARM3: main leaf const 0x6e @0x1408669cd -> b2e0 @0x140866a26 + c490, then
     iff [r15+0x29c] > 0.5f ([0x140bb413c]) a second splash: 0x140308d30
     @0x140866b3a, queue @0x140866b99, leaf rand16+0x8b @0x140866bd2.
   Per-arm audio: b2e0 x4 (arms 0/2/3/3splash), c490 x4, leaf x4, queue x3
     (arms 0/2/3splash; arm3 main has none), tree-build 0x140308d30 x3
     (arms 0/2/3splash). Gated by [rbx]+0xa0 null tests + [rax+0x258]==0
     (arm0) / [rax+0x268]!=0 (arm2) / ==r15 pairs (arm3).
   Helpers pinned: 0x140179f20 convert (no .pdata row), 0x140175e80 vec3-add
     (no row), 0x140175e60 vec3-copy (no row, x3 in block), 0x140178880
     +0x60 accessor (no row), 0x1401a6b20/0x1401a6d30 pushers (true rows).
   No new fix minted: blob consumption is by-design (world-pos offset);
   arms 2/3 never read the blob -- do not cite a blob-read bug.
*/

/* session878 (2026-12-10): type163 play_sfx library-index bounds CLOSED (receiver side).
   Handler block @0x140865aff..0x140865b8e (label inside mega 0x14085f6a0..0x1408685cc):
     movss xmm6..xmm10 = [rax+0x40/3c/38/34/30] (field40/pitch/gain/distmax/distmin floats)
     edx = [rax+0x10] (u32 id, serializer @0x14022619c) -> call 0x140288f30 @0x140865b25
     NO cmp/test/clamp between head and call (16-insn window raw-verified).
     leaf: movsxd rax,edx; lea rdx,[rax+rax*2]; lea rax,[rcx+rdx*8]; ret (12B, NO .pdata row).
     rcx = [r13+0x138a8] library base. Extent: 506 bulk entries stride 0x18 = 0x2f70 bytes
     (bulk dests holder+0x00..+0x2ec8 stride 0x18, last copy @0x140288f0e session81/872).
     Valid ids shipped: senders emit 0x96, rand16+0x88, mod3+0x88, +0x8e/+0x90 variants
     (136..150) -- all in-range. Network id is int32 verbatim: id>=506 or id<0 (movsxd)
     computes base+id*0x18 outside the array; b2e0 copies it via 0x140288fc0
     (string alloc from [src+8] len @0x140288fe3 + memcpy + holder assign @0x140289013)
     with freq/frames reads null-gated @0x14028b39d/@0x14028b3ec but NO valid/entry gate.
     Contrast creature type172 arms: count-gated via 0x140141270 ([rcx+0x8] count).
   Fix #417 = receiver clamp to [0,505] (verify-first; server-side emit census is F-lane). */

/* session880 (fix #417 discharge): sound-library holder extent + holder identity.
   Holder = vol_state+0x20 embedded in scene root. Game: scene at game+0x120c0
   (v16 calls audio_scene_init_tail 0x1405e7b20 rcx=[r14+0x120c0] @0x14084b5bf);
   vol_state = scene+0x17c8 = game+0x13888; holder = vol+0x20 = scene+0x17e8
   = game+0x138a8 == leaf base (mega/v16 lea rcx,[r13/r14+0x138a8]).
   Holder layout: fixed array[506] of 0x18 entries at +0x00..+0x2f58 (506*0x18=
   0x2f70), then hash header at +0x2f70 {+0x00 buckets ptr, +0x08 modulus,
   +0x0c base, +0x10 count} (probe offsets [rcx+0x2f70/78/7c/80] with rcx=holder
   in 0x14027e4b0 @27e4e3..503); active-channel counter at +0x2f88 holder-
   relative (= vol+0x2fa8, zeroed [rsi+0x2fa8] @5e7b9a). Map ctor
   0x14095c9f8(holder+0x20, keysize 0x18, buckets 0x1fa=506, hash 0x140288f40,
   elem-dtor 0x140288f80) @28981c; zeroes at +0x2f70/78/80 holder-relative.
   Array writer: bulk preload 0x14027e980 ONLY (289030 sole-caller census=506,
   zero outside); runtime get-or-create (27e4b0/27e6e0) writes HEAP hash cells
   via 0x1408d1f50 grow-alloc, never holder slots. Count field [holder+0x2f80]
   is hash occupancy (grows past 506) -- NOT the array bound; clamp literal
   is 506. Leaf 0x140288f30 (12B, no .pdata row): base+sign-ext(id)*0x18.
   Receivers: type163 unclamped (fix #417); creature x3 count-gated;
   hook_fish x4 const/rand-bounded (see session880 PROGRESS). */

/* session881 (2026-12-10): 289870 rcx dual-use RESOLVED -- rcx is ALWAYS vol_state (embed),
   the (id+2)*0x18 index is bulk-cell-exact. Context: session880 finding 2 left open whether
   289870's rcx (v16 sites pass [r14+0x13888]=game+0x13888 vol_state) indexes vol+0x10+id*0x18
   vs positional mgrs. This session (session881.py -> session881_out.txt, TOTAL FAILS=0):
   - 289870 entry: movsxd rax,r8d @0x14028989c; add rax,2 @989f; lea rax,[rax+rax*2] @98a3;
     lea rdx,[rcx+rax*8] @98a7 (pefile bytes 4963c04883c002488d044048...). Then rcx=[rcx+8]
     @98bc -> ac300(rcx=device, rdx=&cell). Lock rbx=[rbx+8]+0x580 @98e6-ea (rbx=saved rcx @9888).
   - ac300 recv: rdi=rcx+0x580 @0x1401ac329; rsi=rbp+0x18 pools @ac3cf; Stop ecx=[rsi] @ac3d7;
     assign dst=[rsi+8] src=r14(entry) 0x1408ecde0 @ac3e5-ec; buffer r8d=[[entry]] @ac3f7-407.
     So entry+0x10 = holder word; with rcx=embed, entry=&cell(id)+0x10 (cell(k)=holder+k*0x18,
     holder=embed+0x20) and [entry+0x10] is cell(id)'s holder -- id plays bulk cell id EXACTLY.
     The +2 entries (0x30) = embed->holder descent. 506-bound: embed+2cnt.. last cell id505 end
     = embed+0x2fa0; hash header at holder+0x2f70 = embed+0x2f90 (game+0x16818). NOT passed
     holder-direct anywhere (census below); do NOT cite 289870 rcx as positional-mgr.
   - Device word [vol+8]: game 0x1405e7b20 @5e7b96 ([rsi+8]=rbx, rsi=app+0x17c8 @5e7b7c);
     menu 0x1405f5c40 @5f5c8b ([r14+8]=&[rbp+0x2c8], r14=app+0xb6ae8 @5f5c56, holder rcx=[r14+0x20]
     @5f5c63). Bulk callers both rcx=vol+0x20 (holder) -- 289870's rcx=vol (embed) is the -0x20 twin.
   - 40 direct callers histogram (last-rcx-def within 12 insns, session881_out.txt):
     embed-direct x4: 765ca0 [rbx+0x17c8] x2 (@1407677ca/7843, rbx=[rsi] game @76775b),
     v16 [r14+0x13888] (@140850b05, r14=rcx game @84f582), case-28 [r15]+0x17c8 (@1407936e2,
     rcx=[r15];add 0x17c8 @7936bc-bf);
     stack-vol x1: 563f40 [rsp+0x100] @1405640d1 (sole caller 0x1405ebd20 @5ec5a8 passes
     [r13+0x17c8] @5ec56b->[rsp+0x40] -> callee [rsp+0x100], +0xC0 map session472 stands);
     pooled x35: ptr-cells [reg+0x2120] x19 (7f6c10 x15 + 802xxx/804d20 immediates, rcx=[rsi+0x2120]
     @7f80f2 etc.; pooled-cell writer [rcx+0x2120]=[rbp+0x850] @0x1407ccad7 owner 0x1407cca80),
     rbx-family x13 (7c2b80/7c4720/ca7c0/7f4420/802c00b/804d20b/824490: rbx=[..+0x74c8]/[rdi+0x2120]/
     [r14+0xb86f0] pooled vol* -- sole +0x74c8 writer [rcx+0x74c8]=r9 @0x1407baac5),
     ring [rbx+8] x2 (55a880 @55b235/b431, pooled per sessions571/790);
     subobj x1: 289fb0 [rcx+0x10] @140289ffb (rcx=desc, +0x10=pooled embed*; 28d120 init
     [rcx+0x70]=r8 @28d19b same word at +0x90/b0/d0/f0/110; sole caller 28d7e0 @28d829, census=1).
   - v16 twin check (same base family): 27e4b0 rcx=[r14+0x138a8] holder @14084c4d9 (r14=rcx game
     @84b125) vs 289870 rcx=[r14+0x13888] vol @850b05 -- holder=+0x20 steps, consistent.
   No new fix: grid uniformity confirms #417/#419 literal-506 (id>=506 reads into hash header
   from embed+0x30+506*0x18=embed+0x2fa0 > embed+0x2f90 header -- off-by-506-cells exact).
   Session880 note discharged. Do NOT re-census 289870 rcx shapes. */



/* session882: shipped-dll version-resource identity + alcGetIntegerv liveness + Ogg CRC corpus.
   VA exe 0x140000000 / dll 0x180000000. All asserted in session882.py (TOTAL FAILS=0).
   Dll version resource (pefile VS_FIXEDFILEINFO + StringFileInfo, raw):
     Signature 0xFEEF04BD; FileVersionMS=0x00010014 FileVersionLS=0x00010000 (1.20.1.0);
     ProductVersion identical; FileType=2 (DLL) [recorded via FFI asserts];
     CompanyName="" FileDescription="Main implementation library" FileVersion="1.20.1"
     InternalName="OpenAL32.dll" OriginalFilename="OpenAL32.dll" ProductName="OpenAL Soft"
     ProductVersion="1.20.1" LegalCopyright="GNU LGPL - Version 2, June 1991";
     manifest (type 24): asInvoker, uiAccess=false.
   InternalName/OpenAL32.dll = the upstream soft_oal build name BEFORE the game-folder
   rename to OpenAL64.dll (exe import name). Do NOT cite the shipped file as a
   router build (exports=167 incl. alcPassthrough? no -- direct soft_oal exports;
   session849 superset census stands).
   alcGetIntegerv (exe IAT 0x140a97830): sole call site whole-text @0x1401abcdf in
   owner 0x1401abbd0..0x1401abf76; result dword at [rsp+0x30] (lea @0x1401abccd)
   has ZERO post-call refs inside the owner (.pdata-bounded scan) -- dead query
   restated at slot precision (extends sessions27/64 prose "never used").
   Ogg page CRCs: exe computes the standard table (poly 0x04c11db7 imm @0x1400c8017,
   table @0x140cfdce0 in c7940) but never compares a stored page CRC -- CRC
   validity of the shipped corpus (18930 pages, 881 files, 0 bad) is therefore
   corpus hygiene, NOT a decode gate. A modded .ogg with bad page CRCs still
   decodes if packets are well-formed (c2ab0 sync walk only). */

/* --- session883: IAT census + REJECTED residue state (mensuration, no new struct) ---
   OpenAL IAT census (exe .text, objdump_text.txt 2854067 lines + raw FF15/FF25
   rel32 scan, session883.py asserts agree exactly): 289 call/jmp sites over the
   32 OpenAL64.dll imports; ZERO dead imports; ZERO non-call IAT refs.
   Per-import (total/call/jmp): alDistanceModel 2/2/0 @0x1405e7bb2,0x1405f5c9f;
   alcOpenDevice 1; alSourcePlay 4; alFilterf 2; alGetSourcei 10;
   alAuxiliaryEffectSloti 4; alDeleteSources 4; alGenEffects 1 @0x1401aba89;
   alFilteri 1 @0x1401abed2; alBufferData 3; alListenerfv 1 @0x140748482;
   alDeleteBuffers 7; alSource3f 6; alGetError 128 (124 call + 4 jmp);
   alcMakeContextCurrent 2; alGenSources 4; alSourceStop 19;
   alcDestroyContext 1 @0x1401ac0aa; alSourceUnqueueBuffers 2;
   alGenAuxiliaryEffectSlots 1 @0x1401abab5; alSource3i 8; alEffecti 1
   @0x1401abaa1; alSourcef 29; alSourcei 36; alListener3f 1 @0x140748470;
   alcCloseDevice 1 @0x1401ac0b3; alSourceQueueBuffers 4; alGenBuffers 2;
   alEffectf 1 @0x1401abb12; alcGetIntegerv 1 @0x1401abcdf;
   alcCreateContext 1 @0x1401abca8; alGenFilters 1 @0x1401abebb.
   REJECTED.txt SYMBOLS-D residue (48 rows): 41 dll-outside-.text + 1
   outside-image (0x180059e9b, in-file record only) + 6 inside-function rows
   over 4 addresses. Last-line state at session883: 0x1405f5c54 label (closed,
   no .pdata row), 0x14086063c label (closed, no .pdata row), 0x14050afbd
   label (closed session841; raw row 0x14050afbd..0x14050b1cd merged by
   validator into 0x14050aae0), 0x1401a9cf2 label (CLOSED this session;
   raw row 0x1401a9cf2..0x1401a9f20 merged into logical fn 0x1401a9c40
   ..0x1401a9c52; do not mint). .pdata bounds pefile-asserted in
   session883.py. No fix minted from the census (documentation only). */
/*
 * session884 (fix #424): whole-exe import surface + ogg-string xref census.
 * exe SHA-256 d854d69835917fc538e1a47216679729d26550ac96f94fead69109d8480c86e0.
 * Whole-exe imports: 373 entries / 11 DLLs (KERNEL32 174, USER32 65, OPENGL32 42,
 *   OpenAL64 32, WS2_32 23, steam_api64 11, GDI32 10, SHELL32 8, dbghelp 6,
 *   ADVAPI32 1, COMDLG32 1). Delay-load dir RVA/size = 0/0 (no delay imports).
 * Single-pass FF15/FF25 census over .text (5628 IAT sites): ZERO dead imports
 *   in ANY dll (per-dll zero=0). OpenAL cross-check vs session883: identical
 *   (289 sites; alGetError 128 = 124 call + 4 jmp).
 * Dynamic surface: GetProcAddress x102, LoadLibraryA x12 / ExA x1 / ExW x4,
 *   FreeLibrary x22, GetModuleHandleA x2 / W x13 / ExW x2, wglGetProcAddress
 *   x2730. No audio dll/proc is dynamically resolved; the only audio sink is
 *   the static OpenAL64 imports. No winmm/dsound/xaudio2/mmdevapi import dir.
 * .ogg/.wav path strings (len>5): 537 strings, 540 rip-relative lea sites,
 *   537/537 referenced, 0 unreferenced. Owners: bulk 0x14027e980 x506,
 *   lightning 0x1402c81f0 x18, door 0x14049b1f0 x10, singletons
 *   0x14084b0d0 x2 / 0x140839b20 / 0x1403e79c0 / 0x1403ed870 / 0x1403f0a30.
 *   Restates session2667/session631 sweep exactly; 344 shipped oggs remain
 *   def-resource/computed-name only (session89), not dead strings.
 * server64.exe (SHA 4b20ceed5eaaead84c62f69145bc53d5c225205d829f2db8f7731e5365105186):
 *   260 imports / 8 dll dirs, NO OpenAL/winmm/dsound import, delay dir empty,
 *   zero al*/alc* strings, ~599 'ogg' + 541 'audio/' substrings (name table).
 *   Import-surface half only -- server string-REF census is session851 (#391).
 *   NOTE: 'OpenAL slot imm64 hits = 0' is a raw-full-file count of the 8-byte
 *   LE slot VAs; the IAT entries themselves store pointee (dll) addresses, not
 *   their own VAs, so 0 is expected and carries no meaning - do not cite.
 */

/* --- session885 (2026-12-10): shipped OpenAL64.dll export-table internals.
   All 167 exports are .pdata-exact begins (167/167, 0 aliases); AddressOfNames
   sorted; AddressOfNameOrdinals[i]==ordinal-1; ordinals contiguous 1..167;
   0 ordinal-only, 0 forwarders; exe has 0 ordinal imports whole-binary.
   A dll-swap applier binds by name only (fix #389) -- no ordinal coupling. --- */

/* session886: shipped OpenAL64.dll import-side (dll->system) census + exe resource negative.
   dll: 241 imports / 14 dirs (KERNEL32 x45, MSVCP140 x83, VCRUNTIME140 x14, WINMM x17,
   ole32 x7, SHELL32 x1, USER32 x1, api-ms-win-crt-{runtime x15,stdio x14,string x5,math x27,
   convert x4,heap x5,environment x3}); delay-load dir empty; 0 ordinal-only.
   Objump-verified FF: sites: 1022 indirect rip-rel (923 call + 99 jmp; +REX-prefixed
   jmp thunks) -- 240/241 imports have >=1 site; sole 0-site = MSVCP140 ?id@ctype data
   import (not callable, expected). All 17 wave* live (waveInAddBuffer x2, others x1;
   waveOutWrite sole site 0x18005e621, waveOutOpen 0x18005ec57, waveInOpen 0x18005e83e) and
   all 7 ole32 live (CoCreateInstance x4, CoInitializeEx x5, CoUninitialize x9 incl jmp,
   CoTaskMemFree x8, PropVariantClear x4, CoInitialize x3, StringFromCLSID x1).
   Raw byte scan = 1053 (incl 3 overlapping-decode false positives at 0x180007e7c/
   0x180009167/0x18006c35f) -- cite objdump 1022. Non-import indirect targets (10):
   0x180072800 (x11), 0x18012a040/48/50, 0x18012a350/358, 0x18012fae8/f0/f8/0x18012fb00
   (resolved function-pointer cells in .data, not IAT).
   Exe .rsrc types = {3 icons x5,14 GLFW_ICON,24 manifest 381B asInvoker}: NO type-16
   VS_VERSIONINFO (FileVersion/VS_VERSION_INFO 0 hits utf16+ascii in image). Dll DOES
   carry type-16 (732B, lang 1033): FileVersion/ProductVersion 1.20.1, InternalName/
   OriginalFilename OpenAL32.dll, ProductName "OpenAL Soft", FFI filever/prodver
   1.20.1.0 -- restates session882 dll version pin from the resource directory.
   REJECTED.txt UNCHANGED since 18:49 UTC (stale by 3 sessions): still 48 SYMBOLS-D rows
   incl. 0x1401a9cf2 x2 (lines 62-63) -- label at SYMBOLS line 1355 supersedes; next
   validator run discharges. 0x1800* rows = 42 (dll-class, by design). */

/* ===== session887 (2026-12-10): PE-header / debug-directory / Rich-header census (exe+dll+server) =====
   Novelty audit: PROGRESS-D hits before this session -- CodeView/RSDS/Stormworks.pdb/server.pdb/Rich/DanS/
   AmdPowerXpress/NvOptimus/GuardCF/LOAD_CONFIG/SecurityCookie all 0; VS_VERSIONINFO 5 (dll-side only, sessions882/886).
   Machine-readable pin only; no new bug/perf fix. Full table: session887_out.txt (TOTAL FAILS=0).
   EXE stormworks64.exe (13960192B, sha d854d698...86e0):
     FILE_HEADER Machine=0x8664 TDS=0x6b0b0b98=1795885976 (2026-11-28T17:12:56Z) NumSecs=7 PtrSym=0 NumSym=0 SizeOpt=240 Chars=0x0022
     OPT PE32+ linker 14.29 SizeOfCode=11097088 SizeOfInitData=3098624 EntryRVA=0x95cfa8 ImageBase=0x140000000
       SectAlign=0x1000 FileAlign=0x200 OS=6.0 ImgVer=0.0 SubsysVer=6.0 SizeOfImage=0xd8f000 SizeOfHeaders=0x400
       CheckSum=0x00000000 Subsystem=2(GUI) DllChars=0x8160 (HIGH_ENTROPY_VA|DYNAMIC_BASE|NX_COMPAT|TERMINAL_SERVER_AWARE)
       Stack 0x100000/0x1000 Heap 0x100000/0x1000 LoaderFlags=0 NumRva=16
     Dirs present: EXP 0xcb6030/0x84 IMP 0xcb60b4/0xf0 RSRC 0xd6f000/0x83c0 EXC 0xd20000/0x4d958 REL 0xd78000/0x16554
       DBG 0xbb96a0/0x70 TLS 0xbb9880/0x28 LOADCFG 0xbb9710/0x138 IAT 0xa97000/0xc00; SECURITY/BOUND/DELAY/ARCH/GLOBALPTR all 0/0
     DEBUG (4 rows, every TDS == header TDS 0x6b0b0b98):
       type2 CodeView RSDS size125 RVA 0xbf82a8 ptr 0xbf6aa8 guid ced32d2b-b911-46e6-8975-f7d3ec061699 age1
         pdb='D:\geometacouk_v2_service\service\work\ci\win32\stormworks\code\build_win\x64\Release\Stormworks.pdb'
       type12 VC_FEATURE size20 dwords [0,593,592,0,382] (0x17e)
       type13 GCTL size1024 ver-dword 0x1000 (POGO section table: .text$di/.text$mn/.text$mn$00/.text$x/.text$yd/.idata$5/.00cfg/.CRT$XCA...)
       type14 EMPTY size0 RVA0 ptr0
     TLS: Start 0x140bf8770 End 0x140bf877c Index 0x140ce62f0 CallbacksVA 0x140a97da8 ZeroFill0 Chars 0x00300000; array == [0] (NO TLS callbacks)
     LOAD_CONFIG size 0x138: SecurityCookie 0x140cb9010 GuardCFCheck 0x140a97c00 GuardCFDispatch 0x140a97c10
       GuardXFGCheck 0x140a97c08 GuardXFGDispatch 0x140a97c18 GuardXFGTableDispatch 0x140a97c20
       CastGuardOsDeterminedFailureMode 0x140ce62e8 VolatileMetadataPointer 0x140bf7d04 GuardFlags 0x100
     EXPORT (2 funcs/2 names, TDS 0xffffffff): dllname 'Stormworks.exe' Base1
       [1] AmdPowerXpressRequestHighPerformance RVA 0xcbcef4 (VA 0x140cbcef4, in .data) dword==1
       [2] NvOptimusEnablement              RVA 0xcbcef0 (VA 0x140cbcef0, in .data) dword==1
       -- classic GPU-preference toggle data exports: presence+dword1 is the signal; the VALUE is loaded by the
          driver, never called. Do NOT treat as functions. (.data [0xcb9000,0xcb9000+0x66820))
     SECURITY dir4 0/0 (unsigned); CheckSum 0; overlay None; trailing after last section 0 bytes
     RICH key 0x6d04cec7 checksum 0x6d04... (1829031623 dec) 17 prodid pairs (see session887_out.txt):
       0x0103784b/32 0x0105784b/228 0x0104784b/40 0x00e09eb5/1 0x010175b8/2 0x01016b74/2 0x00fd6f66/1
       0x01057552/95 0x01047552/19 0x01037552/12 0x0101784b/19 0x00010000/430 0x010875ca/210 0x010075ca/1
       0x00ff75ca/1 0x00970000/1 0x010275ca/1 (build_lo dominant 0x784b=30795 + 0x7552=30034 + 0x75ca=30154)
   DLL OpenAL64.dll (1244672B, sha 7d477990...147c):
     FILE_HEADER TDS=0x5eb91254=1589187156 (2020-05-11T08:52:36Z) Chars 0x2022
     OPT linker 14.20 SizeOfCode=462848 SizeOfInitData=801280 EntryRVA=0x6c868 Subsystem=3(CUI) DllChars=0x0160
       (HIGH_ENTROPY_VA|DYNAMIC_BASE|NX_COMPAT -- NO TERMINAL_SERVER_AWARE, unlike exe/server 0x8160)
       CheckSum 0; SECURITY/BOUND/DELAY 0/0; overlay None
     DEBUG (1 row only): type13 GCTL size960 (NO CodeView row => no PDB path/GUID in shipped dll; do not cite a dll PDB)
     TLS: CallbacksVA 0x180072938 array == [0x18006c468, 0x18006c1b0, 0] (CRT thread-exit machinery, session755 -- restated loader-side)
     LOAD_CONFIG size 0x108: SecurityCookie 0x18012a3d8 GuardCFCheck 0x1800727f8 GuardCFDispatch 0x180072800 (=session886 resolver-stub cell) GuardFlags 0x100
     RICH key 0x692fb818 checksum 1764735000 12 prodid pairs, dominant build 0x6b74=27508 (older VS2019 toolset -- consistent with 2020 TDS)
   SERVER server64.exe (11572736B):
     FILE_HEADER TDS=0x6b0b0094=1795883156 (2820s before exe TDS -- same build wave) Chars 0x0022
     OPT linker 14.29 EntryRVA=0x7ed76c SizeOfImage=0xb46000 Subsystem=3(CUI) DllChars=0x8160 CheckSum 0 unsigned
     DEBUG (4 rows {2,12,13,14}, TDS all == header): type2 guid b00260a9-d9ab-4f98-ac80-2b345d5c3570 age2
       pdb='C:\Users\Admin\Documents\Code\stormworks_geometa\.claude\worktrees\release_host_report\code\build_win\x64\Release_server\server.pdb'
       type12 dwords [0,518,517,0,378]; type13 GCTL 1024B; type14 empty
     TLS array == [0] (no callbacks); LOAD_CONFIG size 0x138 GuardFlags 0x100 SecurityCookie 0x140a86ab0
     EXPORT same 2 GPU toggles (NvOptimus RVA 0xa8a9b0 / AmdPower RVA 0xa8a9b4, in server .data 0xa85000+0x5a470)
     RICH key 0x3d23f6c8, 17 pairs -- prodid set identical to exe except build_lo +1 on the two big counters
       (0x0105784b count 227 vs exe 228; 0x00010000 count 386 vs exe 430): same toolchain wave, server built minutes earlier.
   Cross-pins: all three CheckSum==0 + SECURITY empty (unsigned; any Authenticode claim is false); no overlay/trailing bytes
     in any file; BOUND/DELAY dirs empty in all three (no bound/delay imports -- restates session884 loader surface loader-side);
     PDB paths leak CI/dev-machine layout (info leak only, no D-lane action; do not cite either PDB as present on disk -- neither ships).
     Harness note: session887.py's two trailing "PDB path literal present: False" lines are MY literal bug (path bytes in both files
     verified by direct slice compare; session887_out DEBUG rows carry the correct decoded paths -- cite those, not the False lines).
*/

/* session888 companion PE census (game/ read-only; pefile verified) */
struct pw_companion_pe_header { /* exe/dll/server re-verified vs session887; companions below */
  uint32_t time_date_stamp; /* exe 0x6b0b0b98 server 0x6b0b0094 dll 0x5eb91254 (session887) */
  uint16_t size_of_image_note; /* placeholder widths; see session888_out.txt for exact fields */
};
/* steam_api64.dll: base 0x13b400000 entry 0x13b4099b0 sizeImage 0x4d000 checksum 0x4d627
   imports KERNEL32 x87 ADVAPI32 x3 SHELL32 x1 (91 total); exports 1069 (SteamInternal_ContextInit @0x13b408750,
   SteamAPI_Init @0x13b407910, 7 *Voice* exports incl. ISteamUser Decompress/GetVoice/GetAvailableVoice/
   GetVoiceOptimalSampleRate/Start/StopRecording + SetInGameVoiceSpeaking);
   TLS CallbacksVA 0x13b428370 = [0,0,0x13b41b078,0x13b425e4c,0x13b412478,0]; debug rows {2 RSDS steam_api64.pdb,12,13};
   RSRC types {<name>,16}; overlay 11624B; delay/bound 0 */
/* steamclient64.dll: base 0x138000000 entry 0x138da32cc sizeImage 0x1618000 checksum 0x15c6920
   imports 763/21 dirs incl. WINMM x17 (waveInOpen/Close/Message, waveOutOpen/Close/Message/GetDevCapsW,
   mixer*, timeBegin/EndPeriod) + ole32 x7 + tier0 x156 + vstdlib x131; exports 40 (0 audio-named);
   TLS cbs [0x138da3510,0,0,0x138dd41bc,0x138de4748,0x138dc2b4c] @0x138f6f008;
   debug {2 steamclient64.pdb,12,13}; overlay 23248B */
/* tier0_s64.dll: base 0x13f000000 entry 0x13f0200a0 size403816 sha b6628c6e...; imports 194/5 dirs;
   exports 533 (0 audio/voice/sound-named); TLS cbs [0,0,0x13f033688,0x13f03f188,0x13f026ec4,0] @0x13f041748;
   debug {2 tier0_s64.pdb,12,13}; overlay 11624B; RSRC {<name>,5,16} */
/* vstdlib_s64.dll: base 0x13f600000 entry 0x13f629f60 size707944 sha d6b8ee3e...; imports 130/3 dirs (tier0 x46);
   exports 271 (0 audio-named); TLS cbs [0,0,0x13f63da60,0x13f645dd0,0x13f63d958,0] @0x13f647548;
   debug {2 vstdlib_s64.pdb,12,13}; overlay 11624B; RSRC {<name>,16} */
/* sdk/mesh_compiler.com (32-bit console, base 0x400000 entry 0x43c69e, sha f70ba6c7...): imports 129/5 dirs
   (assimp-vc120-mt x7 C++ mangled Importer, KERNEL32 x109, USER32 x10, OPENGL32 x1, WS2_32 x2); exports 2 GPU toggles;
   debug {2 E:\mm4\...\mesh_compiler.pdb,12,13,14-empty}; RSRC {24}; overlay 0; TLS cbs (4B) [0,0,0x463318,0x478e4f,0x45e69a,0...] @0x480288 */
/* sdk/texture_compiler.com (32-bit, entry 0x439cd5, sha d3ba0f1d...): imports 122/4 dirs (NO assimp);
   exports 2 GPU toggles; debug {2 texture_compiler.pdb,12,13,14-empty}; RSRC {24}; TLS cbs [0,0,0x460235,0x4764ef,0x45bdba,0...] @0x47e268 */
/* sdk/component_mod_compiler.com (32-bit, entry 0x40f0b2, sha 9239b931...): imports 89/3 dirs; NO exports dir;
   debug {2 component_mod_compiler.pdb,12,13,14-empty}; RSRC {24}; TLS cbs [0,0,0x41c245,0x42d86f,0x414ba1,0...] @0x4311dc */
/* sdk/assimp-vc120-mt.dll (32-bit, base 0x10000000 entry 0x102566fc, sha 4008418d...): imports KERNEL32 x86 only (1 dir);
   exports 595; NO TLS dir, NO debug rows; LOADCFG size 0x48 GuardFlags 0; RSRC {24}; overlay 0 */
/* exe (session888 re-verify): imports 373/11 dirs incl. OpenAL64 x32 + steam_api64 x11 (SteamAPI_Init, ContextInit,
   RunCallbacks, Register/Unregister, GetHSteamUser, CreateInterface, FindOrCreateUserInterface) -- NO tier0/vstdlib
   direct import (steamclient pulls them); server imports 260/8 dirs incl. steam_api64 x10 (GameServer variants), NO OpenAL */
/* rom/audio census (session888): 887 files, 76,188,377 B; ext .ogg 881 .xml 5 .txt 1; per-top creature 351,
   fx4 121, fx2 91, fx5 93, fx3 56, fx 56, music 66 (61 tiles+5 xml), footsteps 20, fx6 14, ui 8, misc 7, elevator 3, root 1 (attributes.txt) */
/* logs/config (session888): logs/*.txt are Steam-client logs (systemaudiomanager.txt 260B two lines
   "Initialized system audio manager: default" 2026-12-09 only); config/config.vdf 4123B (no audio keys);
   appcache/ empty walk; game/log.txt 0B. sdk/data/game_constants.xml: 0 audio keys (physics only). */

/* session889 (worker-D, 2026-12-10): PE header-flag + manifest pins + SYMBOLS-D whole-file audit.
   exe/server: FileChars 0x0022 (EXECUTABLE_IMAGE|LARGE_ADDRESS_AWARE; RELOCS_STRIPPED clear, DEBUG_STRIPPED clear),
     DllChars 0x8160 (HIGH_ENTROPY_VA|DYNAMIC_BASE|NX|TERMINAL_SERVER_AWARE; CFG 0x4000 clear, NO_SEH clear),
     CheckSum 0x0, SECURITY dir empty, reloc dir exe RVA 0xd78000 size 0x16554 / server RVA 0xb33000 size 0x1294c.
   dll: FileChars 0x2022 (+DLL), DllChars 0x0160 (HIGH_ENTROPY_VA|DYNAMIC_BASE|NX; TERMINAL_SERVER clear),
     CheckSum 0x0, SECURITY empty, reloc RVA 0x138000 size 0xba8. LOAD_CONFIG GuardFlags 0x100 all three
     (exe SecurityCookie 0x140cb9010 GuardCFDispatch 0x140a97c10; dll 0x18012a3d8 / 0x180072800; server 0x140a86ab0).
   Manifest (RT 24, 381B) BYTE-IDENTICAL in all three: sha256 4bb79dcea0a901f7d9eac5aa05728ae92acb42e0cb22e5dd14134f4421a3d8df;
     exe id1 RVA 0xd77240 (VA 0x140d77240), server id1 RVA 0xb32060 (VA 0x140b32060), dll id2 RVA 0x137380 (VA 0x180137380);
     content = requestedExecutionLevel asInvoker uiAccess=false ONLY (no supportedOS/longPathAware/dpiAware).
   Export-dir headers: exe RVA 0xcb6030 size 0x84 base1 funcs2 names2; server RVA 0xa82910 size 0x80 base1 funcs2 names2;
     dll RVA 0x121dc0 size 0x1144 base1 funcs167 names167.
   SYMBOLS-D audit (session889): 1371 rows (1280 function/68 label/23 data), 692 distinct addrs, 0 malformed,
     0 default names, 0 exact dup lines; effective (last-line-wins): exe function ENTRY 511 / GAP 28 / INSIDE 0;
     dll function ENTRY 71 / GAP 1 (0x180011e10) / INSIDE 0; exe label ENTRY 13/GAP 20/INSIDE 21; dll label ENTRY 1/GAP 1/INSIDE 1;
     other-image (steam_api/tier0) 4 rows. GAP-function full list in session889_out.txt. rom/ walk: 12615 files,
     ext .mesh 3653 .xml 3242 .phys 1999 .bin 1840 .ogg 881 .anim 658 ...; rom/data 5071 files; audio-ext 881 all .ogg, 0 outside rom/audio. */

/* session890 (worker-D, 2026-12-10): dll 167-export partition -- 32 imported by exe / 135 dormant.
   exe OpenAL64 import dir = 32 names (session890_out.txt full IAT list); dll exports all 32; remaining
   135 exports are true .pdata entries (all 167 export VAs in dll .pdata) but unreachable from the exe:
   (a) no import, (b) no GetProcAddress resolution (102 GPA sites walked: 97 resolved to literal
   non-OpenAL names -- EGL/wgl/DPI/Input/CRT -- 5 unresolved are generic register-name wrappers
   0x14008d464/0x1400908d3/0x1400ac529/0x1409a4d5f/0x1409c3f4c), (c) zero image bytes of any dormant
   name+NUL in exe AND server64 (alcGetProcAddress/alGetProcAddress/alSourcePlayv/alSourceStopv absent;
   controls GetProcAddress/OpenAL64.dll/alListenerfv present; 'OpenAL64.dll' count==1 = import-descriptor name).
   Dormant families (counts): *SOFT extension 35, alcCapture 5, alc loopback/render 3, alc non-SOFT 11,
   alIs* predicate 5, alEnable/alDisable/alIsEnabled 3, global getters 9, doppler/speed setters 3,
   listener getters+non-imported listener 10 (alGetListener* 6 + alListenerf/3i/i/iv 4), buffer
   getter/setter 12, effect/filter/aux getter+vector 18, source getter/double 5, source vector 2,
   source pause/rewind/vec 6, OTHER 8 (alDeleteAuxiliaryEffectSlots/alDeleteEffects/alDeleteFilters/
   alEffectfv/alGetProcAddress/alGetString/alIsExtensionPresent/alsoft_get_version). Full VA table:
   session890_out.txt; GPA walk: session890_gpa_out.txt (methods session890_scout.py/session890_gpa.py/
   session890.py). SYMBOLS: 3 family-anchor lines appended (alcCaptureOpenDevice 0x18001ea90,
   alGetBufferf 0x180008af0, alEnable 0x18001b1c0); 10 dormant already had VA lines pre-session890,
   22 had a name mention; remaining dormant get no line (dll VAs reject against exe image per
   sessions860/886 precedent -- in-file record only). server64: 260 imports / 8 dirs, zero OpenAL. */

/* session891 (2026-12-10): the 5 register-name GetProcAddress wrappers fully traced --
   module provenance EGL/WGL/opengl32/CRT-api-ms/lua-loadlib, NEVER OpenAL64.dll or any
   al*/alc* name. Closes the sole formal residual of session890 finding 2b.
   exe sha d854d698... dll 7d477990... server64 4b20ceed... (session891.py, TOTAL FAILS=0).
   IAT: GetProcAddress 0x140a97500, TlsGetValue 0x140a97498, FreeLibrary 0x140a97508,
   LoadLibraryExW 0x140a97410, GetLastError 0x140a974f0, LoadLibraryA 0x140a97518,
   LoadLibraryExA 0x140a970b0, TlsSetValue 0x140a974c8 (all KERNEL32, pefile-asserted).
   Exe PE delay-import dir EMPTY -- CRT resolvers below are manual, not PE delay-load.
   Wrapper 1 (EGL): entry 0x14008d440..0x14008d484 (.pdata). Body: rbx=rcx(name);
   rcx=[TlsGetValue([0x140cee510])+0x2a0] EGL module handle; if nz GPA(rcx,rdx=rbx)
   @0x14008d464; NULL/miss -> jmp [0x140cef590] fallback (eglGetProcAddress slot).
   Sole install @0x14008dee9: installer 0x14008da50..0x14008df1c stores
   {+0x240:0x14008d2e0, +0x248:0x14008d390, +0x250:0x14008d3e0, +0x258:0x14008d3f0,
    +0x260:0x14008d440, +0x268:0x14008d490} gated [rsi+0x2a0]!=0 @0x14008de87.
   [rsi+0x2a0] provenance: LoadLibraryA @0x14008de68 over {.rdata 0x140ac0360
   'libEGL.dll', 0x140ac0370 'EGL.dll'} (+GLES family @0x140ac06c0..6f0). 0 direct
   callers; 4 slot callers in fn 0x14008c880 with literal rcx names
   {glGetIntegerv@0x140abfb08, glGetString@0x140abfb18, glGetStringi@0x140abfc88,
    glClear@0x140abfd18} @0x14008c907/@0x14008c91b/@0x14008ca2d/@0x14008cbba.
   Wrapper 2 (WGL): entry 0x1400908b0..0x1400908e0 (.pdata). Body: rbx=rcx(name);
   rax=call [0x140cef460] (wglGetProcAddress ptr); if nz ret-never-GPA-path
   @0x1400908da (note: returns rax from the call -- live wglGetProcAddress result);
   if zero: rcx=[0x140cef448] (opengl32.dll handle, LoadLibraryA
   'opengl32.dll'@0x140ae0f28 in installer 0x140090910..0x140090abf @0x14009094e),
   rdx=rbx, jmp GPA @0x1400908d3. Sole install @0x1400913b6 (installer stores
   +0x240..+0x268 incl +0x260=0x1400908b0). 0 direct callers.
   Wrapper 3 (Lua): entry 0x1400ac390..0x1400ac574 (.pdata) = luaL_loadlib body:
   r14=rdx(modname), rbp=r8(funcname), rdi=rcx(L); module table branch on
   [L+0x8]&0xf (2/7) -> rsi=[rax](+0x28 if 7) else LoadLibraryExA(r14,0,0)
   @0x1400ac450; if [rbp]=='*' (0x2a) @0x1400ac50e fake 1/1 C-fn entry, else
   GPA(rcx=rsi, rdx=rbp) @0x1400ac529 -> slot type 0x16 @0x1400ac54d.
   3 callers @0x1400ac5c2/@1400accf7/@0x1400acd20; fmt 'luaopen_%s'@0x140ae3278.
   Wrapper 4 (CRT small): entry 0x1409a4c50..0x1409a4d9e (.pdata):
   int32 crt_delayload_resolve_small(int id/*ecx->edi*/, const char* name/*rdx->r13*/,
     const uint32_t* mods/*r8->rbp*/, const uint32_t* mods_end/*r9->r12*/);
   result cache [base+id*8+0xceca78] @0x1409a4c82 (-1 sentinel r14, NULL=unresolved),
   handle cache [base+idx*8+0xceca60] @0x1409a4ca9, LoadLibraryExW(name_tbl[idx],0,0x800)
   over @0x140ab3258 = {api-ms-win-core-fibers-l1-1-1, api-ms-win-core-synch-l1-2-0,
   kernel32}; on GetLastError==0x57 (ERROR_MOD_NOT_FOUND) retries with 'api-ms-'
   wide prefix @0x140ab3308 via 0x1409c13ec @0x1409a4cfc; xchg-install handle,
   FreeLibrary(old) @0x1409a4d53, GPA @0x1409a4d5f -> cache slot. 5 callers; names
   FlsAlloc/FlsFree/FlsGetValue/FlsSetValue/InitializeCriticalSectionEx.
   Wrapper 5 (CRT large): entry 0x1409c3dc4..0x1409c3f80 (.pdata):
   void* crt_delayload_resolve_large(int id/*ecx->r15d*/, const char* name/*rdx->r13*/,
     const uint32_t* mods/*r8->rbp*/, const uint32_t* mods_end/*r9->r12*/);
   result cache [base+id*8+0xced400] COOKIE-ENCRYPTED (xor SecurityCookie@0x140cb9010 +
   ror by cookie&0x3f) @0x1409c3e00..e13; handle cache [base+idx*8+0xced350] @0x1409c3e35;
   module table @0x140ab74c0 = 21 wide names {api-ms-win-core-datetime-l1-1-1,
   file-l1-2-4, file-l1-2-2, localization-l1-2-1, localization-obsolete-l1-2-0,
   processthreads-l1-1-2, string-l1-1-0, synch-l1-2-0, sysinfo-l1-2-1, winrt-l1-1-0,
   xstate-l2-1-0, rtcore-ntuser-window-l1-1-0, security-systemfunctions-l1-1-0,
   ext-ms-win-ntuser-dialogbox-l1-1-0, ext-ms-win-ntuser-windowstation-l1-1-0,
   advapi32, kernel32, kernelbase, ntdll, api-ms-win-appmodel-runtime-l1-1-2, user32};
   fallback prefixes 'api-ms-'@0x140ab3308 / 'ext-ms-'@0x140ab7a08 on 0x57 via 0x1409c13ec;
   GPA @0x1409c3f4c -> cookie-encrypted cache store @0x1409c3f76. 28 callers; names
   AreFileApisANSI/EnumSystemLocalesEx/GetDateFormatEx/GetTempPath2W/GetTimeFormatEx/
   GetUserDefaultLocaleName/IsValidLocaleName/LCIDToLocaleName/LocaleNameToLCID/
   RoInitialize/RoUninitialize/AppPolicyGetProcessTerminationMethod/
   AppPolicyGetThreadInitializationType (strings @0x140ab7a20..0x140ab7ba0).
   Image-byte backstop (session891.py): 'OpenAL64.dll' count==1 (import-descriptor
   name only), 'OpenAL'==1, 'openal'/'OpenAL32.dll'==0 -- no LoadLibrary/GPA module
   literal for OpenAL exists in the exe image. Do NOT cite any wrapper above as an
   OpenAL-resolution path; do NOT re-derive module provenance (session891.py rerunnable).
*/

/* session892 (2026-12-10): CONFLICTS arbitration for the 7 core-audio D-name drifts
   (154-row core census: 73 thread-suffix-only identity-equivalent, 81 substantive
   rivals all reconfirmed, 7 drifts re-settled -- session892.py TOTAL FAILS=0).
   Settled current names (SYMBOLS-D last-line-wins, +7 RE-SETTLE lines):
   0x1400c7940 audio_vorbis_stream_open (was incidental session882 tail
   audio_vorbis_stream_decode_setup); 0x1401ac300 audio_poolA_play (was incidental
   session881 tail audio_pool_grab_and_play); 0x14027e980 audio_bulk_preload (was
   session880 tail audio_bulk_preload_library_entries, I-rival then identity-equal);
   0x140289fb0 audio_env_subchannel_start (was incidental session881 tail
   audio_env_subchannel_play); 0x14028a610 audio_positional_routing_update (was
   session858 tail audio_positional_apply_send_routing); 0x14028ab50
   audio_apply_underwater_eq_preset KEPT (CONFLICTS-D c_audio_positional_manager::
   aux_slot1_eq_preset corrected -- no RTTI claim); 0x14028ad80
   audio_channel_apply_lowpass_filter KEPT (CONFLICTS-D audio_positional_preplay_
   aux_send corrected -- same fn, lowpass apply is the preplay aux send).
   All 7 are true .pdata BEGIN entries, 0 REJECTED rows, 0 overrides rows
   (session892.py, sha d854d698...c86e0 re-verified). Reopen only on new
   RTTI/vtable evidence for ab50/ad80 or a consolidation ruling.
*/

/* session893 (2026-12-10): CONFLICTS-drift remainder -- consolidated 3-row set.
   Full-binary D-named conflict census (session893b/session893.py, 2756 conflict rows,
   347 D-named): literal last-vs-D-name drift = exactly 3 rows. Two are the session892
   CORRECTED-WAY rows (already re-settled last session, CONFLICTS.md still stale):
     0x14028ab50: SYMBOLS-D last audio_apply_underwater_eq_preset vs CONFLICTS-D c_audio_positional_manager::aux_slot1_eq_preset
     0x14028ad80: SYMBOLS-D last audio_channel_apply_lowpass_filter vs CONFLICTS-D audio_positional_preplay_aux_send
   One is NEW (outside session892's 7 core ranges, hence missed by the 154-row census):
     0x14085f6a0 (.pdata 0x14085f6a0..0x1408685cc): SYMBOLS-D last (11x) network_event_ring_dispatcher
       vs CONFLICTS-D audio_mood_event_apply_handler_in_mega (1x, L866 one-off).
   Session893 RE-SETTLE line appended (SYMBOLS-D 1388->1389 ^0x lines): 0x14085f6a0 name
   network_event_ring_dispatcher (majority, re-settle-of-record; L1346 session880 already
   restored it). No behavior change; mood case175 content claim (clamp @0x140860646,
   store @0x140860657) stands as interior-block fact, retired only as the mega name.
   Do NOT re-census unless CONFLICTS.md regenerates. */

/* session894: validator-freshness gate (fix #433 reopen condition verified NOT triggered):
   CONFLICTS.md 354445B mtime 2026-12-10T18:49:13.213431Z, REJECTED.txt 73903B same mtime,
   overrides.txt 2502B mtime 2026-12-08T21:16:15Z -- all byte-identical to session893 inheritance.
   Drift recount (session893 method): 347 D-named of 2756 rows, drift=3 unchanged:
     0x14028ab50 audio_apply_underwater_eq_preset vs CONFLICTS-D c_audio_positional_manager::aux_slot1_eq_preset (0 REJECTED rows, 0 overrides)
     0x14028ad80 audio_channel_apply_lowpass_filter vs CONFLICTS-D audio_positional_preplay_aux_send (0/0)
     0x14085f6a0 network_event_ring_dispatcher vs CONFLICTS-D audio_mood_event_apply_handler_in_mega (1 REJECTED row = interior 86063c only, 0 overrides)
   SYMBOLS-D 1389 ^0x lines (no appends this session). Reopen only when CONFLICTS/REJECTED mtimes move. */

/* session895 (2026-12-10): gate verification only -- no new angle, no SYMBOLS appends.
   Validator state unchanged since session894 (CONFLICTS.md 354445B mtime 2026-12-10T18:49:13.213Z,
   REJECTED.txt 73903B same-minute mtime, overrides.txt 2502B mtime 2026-12-08T21:16:15Z);
   drift recount = same 3 rows (347 D-named of 2756):
     0x14028ab50 audio_apply_underwater_eq_preset vs CONFLICTS-D c_audio_positional_manager::aux_slot1_eq_preset
     0x14028ad80 audio_channel_apply_lowpass_filter vs CONFLICTS-D audio_positional_preplay_aux_send
     0x14085f6a0 network_event_ring_dispatcher vs CONFLICTS-D audio_mood_event_apply_handler_in_mega
   SYMBOLS-D 1389 ^0x lines (unchanged). Fresh-symptom scout (session895_scout.py):
   game tree 14786 files, audio extensions {.ogg:881} only; crash.dmp 149253B SHA-256
   5c29bde2adb9dbd99b76d46a18c0ecf0bbdb8a88c4433aa4c31a55aa378fb350 (MDMP, 8 streams)
   byte-identical to the session864-parsed dump; game/log.txt 0 bytes;
   logs/systemaudiomanager.txt is Steam-platform boilerplate (not engine audio).
   Next fix number #434 deliberately NOT minted. Reopen only when CONFLICTS/REJECTED
   mtimes move past 2026-12-10T18:49:13Z, or a human prioritizes a live/owner item. */

/* session896 (2026-12-10 21:42 UTC): gated validator re-check + music-playlist
   XML<->disk<->decoded-PCM strict-walk join (session896.py/out.txt, TOTAL FAILS=0;
   1 in-session path fix: initial join used GAME+fn instead of GAME/rom/fn -> 61
   false missing-file FAILs, corrected before any finding was drawn).
   Validator: CONFLICTS.md 354445B / REJECTED.txt 73903B mtimes still
   2026-12-10T18:49:13Z -- no regen since sessions893-895; 3-row drift set
   unchanged (0x14028ab50/0x14028ad80/0x14085f6a0). Music playlists:
   main_theme 12 + mood_high/low/mid 13ea + space_theme 10 = 61 tiles; every
   file_name exists on disk, no duplicates, no orphan .ogg under
   rom/audio/music/; strict Ogg walk (CRC+serial+EOF-exact, pkt0 ch/rate,
   final granule): PCM bytes (granule*ch*2) == XML data_size for 61/61
   (re-proves sessions94/585/840/848 by independent strict method).
   Next fix number #434 deliberately NOT minted (verification only; no new
   evidence class). Reopen only when CONFLICTS/REJECTED mtimes move past
   2026-12-10T18:49:13Z, a new dump/symptom appears, or a human prioritizes
   a live/owner item. */

/* session897 (2026-12-10 21:44 UTC): gated validator re-check only -- no new
   angle, no SYMBOLS appends (session897.py/out.txt, TOTAL FAILS=0).
   Validator state unchanged for the fourth consecutive session (sessions893-896
   inheritance): CONFLICTS.md 354445B mtime 2026-12-10T18:49:13.213431Z,
   REJECTED.txt 73903B mtime 2026-12-10T18:49:13.162431Z, overrides.txt 2502B
   mtime 2026-12-08T21:16:15Z. Drift oracle reproduces verbatim:
     0x14028ab50 audio_apply_underwater_eq_preset vs CONFLICTS-D c_audio_positional_manager::aux_slot1_eq_preset
     0x14028ad80 audio_channel_apply_lowpass_filter vs CONFLICTS-D audio_positional_preplay_aux_send
     0x14085f6a0 network_event_ring_dispatcher vs CONFLICTS-D audio_mood_event_apply_handler_in_mega
   crash.dmp 149253B SHA-256 5c29bde2adb9dbd99b76d46a18c0ecf0bbdb8a88c4433aa4c31a55aa378fb350
   (unchanged since session864 parse). SYMBOLS-D 1389 ^0x lines (no appends).
   Next fix number #434 deliberately NOT minted (verification only; no new
   evidence class). Reopen only when CONFLICTS/REJECTED mtimes move past
   2026-12-10T18:49:13Z, a new dump/symptom appears, or a human prioritizes
   a live/owner item. */

/* session898 (2026-12-10 21:45 UTC): gated validator re-check only -- no new
   angle, no SYMBOLS appends (session898.py/out.txt, TOTAL FAILS=0).
   Validator state unchanged for the fifth consecutive session (sessions893-897
   inheritance): CONFLICTS.md 354445B mtime 2026-12-10T18:49:13.213431Z,
   REJECTED.txt 73903B mtime 2026-12-10T18:49:13.162431Z, overrides.txt 2502B
   mtime 2026-12-08T21:16:15Z. Drift oracle reproduces verbatim:
     0x14028ab50 audio_apply_underwater_eq_preset vs CONFLICTS-D c_audio_positional_manager::aux_slot1_eq_preset
     0x14028ad80 audio_channel_apply_lowpass_filter vs CONFLICTS-D audio_positional_preplay_aux_send
     0x14085f6a0 network_event_ring_dispatcher vs CONFLICTS-D audio_mood_event_apply_handler_in_mega
   crash.dmp 149253B SHA-256 5c29bde2adb9dbd99b76d46a18c0ecf0bbdb8a88c4433aa4c31a55aa378fb350
   (unchanged since session864 parse). SYMBOLS-D 1389 ^0x lines (no appends).
   Next fix number #434 deliberately NOT minted (verification only; no new
   evidence class). Reopen only when CONFLICTS/REJECTED mtimes move past
   2026-12-10T18:49:13Z, a new dump/symptom appears, or a human prioritizes
   a live/owner item. */

/* session899 (2026-12-10 21:47 UTC): validator-regeneration gated re-check
   only -- no new angle, no SYMBOLS appends (session899.py/out.txt,
   TOTAL FAILS=0). Trigger fired: CONFLICTS.md 366213B mtime
   2026-12-10T21:45:38.238265Z + REJECTED.txt 79262B mtime
   2026-12-10T21:45:38.178265Z (first regen past the 18:49:13Z state
   sessions893-898 inherited); overrides.txt 2502B mtime
   2026-12-08T21:16:15Z unchanged. All 3 session893 drift rows RESOLVED
   (CONFLICTS-D == SYMBOLS-D last, stale names gone from rows):
     0x14028ab50 audio_apply_underwater_eq_preset (was c_audio_positional_manager::aux_slot1_eq_preset)
     0x14028ad80 audio_channel_apply_lowpass_filter (was audio_positional_preplay_aux_send)
     0x14085f6a0 network_event_ring_dispatcher (was audio_mood_event_apply_handler_in_mega)
   Full literal drift recount (2822 conflict rows, 378 D-named): 0 drifts
   (session893 census was 2756/347 with 3 drifts). Interior 0x14086063c
   row clean (D label == SYMBOLS-D last; REJECTED 1 interior row stands;
   0 overrides rows for all 4 VAs). crash.dmp 149253B SHA-256
   5c29bde2adb9dbd99b76d46a18c0ecf0bbdb8a88c4433aa4c31a55aa378fb350
   (unchanged since session864 parse). SYMBOLS-D 1389 ^0x lines (no
   appends). Next fix number #434 deliberately NOT minted (verification
   only; no new evidence class). Reopen only when CONFLICTS/REJECTED
   mtimes move past 2026-12-10T21:45:38Z with new D rows, a new
   dump/symptom appears, or a human prioritizes a live/owner item. */

/* session900 (2026-12-10 21:48 UTC): gated validator re-check only -- no new
   angle, no SYMBOLS appends (session900.py/out.txt, TOTAL FAILS=0).
   Validator state unchanged since session899: CONFLICTS.md 366213B mtime
   2026-12-10T21:45:38.238265Z, REJECTED.txt 79262B mtime
   2026-12-10T21:45:38.178265Z, overrides.txt 2502B mtime
   2026-12-08T21:16:15Z. All 3 session893 drift rows still RESOLVED
   (CONFLICTS-D == SYMBOLS-D last, stale names gone from rows):
     0x14028ab50 audio_apply_underwater_eq_preset (was c_audio_positional_manager::aux_slot1_eq_preset)
     0x14028ad80 audio_channel_apply_lowpass_filter (was audio_positional_preplay_aux_send)
     0x14085f6a0 network_event_ring_dispatcher (was audio_mood_event_apply_handler_in_mega)
   Full literal drift recount (2822 conflict rows, 378 D-named): 0 drifts
   (session899 fired-clean stands verbatim). Interior 0x14086063c row
   clean (D label == SYMBOLS-D last; REJECTED 1 interior row stands;
   0 overrides rows for all 4 VAs). crash.dmp 149253B SHA-256
   5c29bde2adb9dbd99b76d46a18c0ecf0bbdb8a88c4433aa4c31a55aa378fb350
   (unchanged since session864 parse). SYMBOLS-D 1389 ^0x lines (no
   appends). Next fix number #434 deliberately NOT minted (verification
   only; no new evidence class). Reopen only when CONFLICTS/REJECTED
   mtimes move past 2026-12-10T21:45:38Z with new D rows, a new
   dump/symptom appears, or a human prioritizes a live/owner item. */

/* session901 (2026-12-10 21:49 UTC): gated validator re-check only -- no new
   angle, no SYMBOLS appends (session901.py/out.txt, TOTAL FAILS=0).
   Validator state unchanged since session899/900: CONFLICTS.md 366213B mtime
   2026-12-10T21:45:38.238265Z, REJECTED.txt 79262B mtime
   2026-12-10T21:45:38.178265Z, overrides.txt 2502B mtime
   2026-12-08T21:16:15Z. All 3 session893 drift rows still RESOLVED
   (CONFLICTS-D == SYMBOLS-D last, stale names gone from rows):
     0x14028ab50 audio_apply_underwater_eq_preset (was c_audio_positional_manager::aux_slot1_eq_preset)
     0x14028ad80 audio_channel_apply_lowpass_filter (was audio_positional_preplay_aux_send)
     0x14085f6a0 network_event_ring_dispatcher (was audio_mood_event_apply_handler_in_mega)
   Full literal drift recount (2822 conflict rows, 378 D-named): 0 drifts
   (session899 fired-clean stands verbatim). Interior 0x14086063c row
   clean (D label == SYMBOLS-D last; REJECTED 1 interior row stands;
   0 overrides rows for all 4 VAs). crash.dmp 149253B SHA-256
   5c29bde2adb9dbd99b76d46a18c0ecf0bbdb8a88c4433aa4c31a55aa378fb350
   (unchanged since session864 parse). SYMBOLS-D 1389 ^0x lines (no
   appends). Next fix number #434 deliberately NOT minted (verification
   only; no new evidence class). Reopen only when CONFLICTS/REJECTED
   mtimes move past 2026-12-10T21:45:38Z with new D rows, a new
   dump/symptom appears, or a human prioritizes a live/owner item. */

/* session902 (2026-12-10 21:52 UTC): byte-exact apply specs for fixes #30/#43
   (refines sessions58/863; methods session902.py/902b.py drafts superseded by
   session902c.py -> session902c_out.txt, TOTAL FAILS=0). CORRECTIONS to drafts:
   (a) no .text raw/virtual slack exists (rawsz==rounded VS, file slack 0,
   .rdata VA == page-end(.text VS)): stubs CANNOT live in .text; new '.dcode'
   section at EOF (VA 0x140d8f000, rawptr=EOF 0xd50400, VS=rawsz=0x200,
   NumberOfSections 7->8, SizeOfImage 0xd8f000->0xd90000, 8th hdr @0x358 fits
   168B slack). Existing sections move nowhere -> .pdata/.reloc (RVA-based,
   44846 entries, 0 into stub RVAs) untouched; security dir empty; checksum 0.
   (b) #30 entry needs the 8B window @28964c (jmp Rel5 + 3 nop): fade-flag byte
   store c6 41 54 01 is replayed FIRST in stub (aa310 needs it even on bail),
   jb covers lea+call+jmp(14B, rel8 0x0e); counter-clear 44 89 65 5c sits AFTER
   bail target so bail skips it. Entry bytes e9 af 59 b0 00 90 90 90.
   (c) #43 entry is 5B @ab714 (e9 27 39 be 00): stub replays the
   mov rcx,[rbp-0x30]/test/je(+5)/call 0x1409b6ac0 block verbatim on BOTH
   paths (final stubs 33B @0x140d8f000 / 50B @0x140d8f040 in session902c_out).
   (d) #43 failure-mode only: load-success-with-zero-tiles (al==1, [chan+0x28]==0)
   still reaches div @ab833; optional +12B modulo extension of the stub normal
   path is documented in session902c, NOT folded into the base spec.
   PROPOSED only -- nothing under game/ modified. */

/* session903 (2026-12-10 21:58 UTC): fold session902's documented-optional
   +12B zero-tile extension into fix #43 (methods session903.py ->
   session903_out.txt, TOTAL FAILS=0). Extended #43 stub (62B @0x140d8f040,
   in .dcode page, entry jmp e9 27 39 be 00 @ab714 unchanged):
   84 c0 / 74 1f (je bail @+35) / replay-NORMAL free block / NEW:
   48 8b 06 48 8b 08 83 79 28 00 74 05 (mov rax,[rsi]; mov rcx,[rax];
   cmp [rcx+0x28],0; je bail) / e9 c0 c6 41 ff (jmp 0x1401ab723) /
   bail: free replay / mov rcx,rsi / call 0x1408d8cf0 / jmp 0x1401aba26.
   Covers load-success-with-zero-tiles ([chan+0x28]==0 -> #DE at div
   @0x1401ab833) in addition to load failure. No new fault class: the
   deref pattern is the original code's own ([rcx+0x38/40/44/48/4c/55]
   stores @ab729-ab76a all deref [[rsi]] the same way). Resume-loop div
   @ab78a needs no guard (count-gated @ab777 jbe). PROPOSED only. */

/* session918 (2026-12-10 22:20 UTC): [r8+0x14] sender-field writer census for
   fix #190 (voice pitch idiv @0x14085ffac). TOTAL FAILS=0 (session918.py).
   Relay2 ev+0x48 = xmm12(1000.0f [0x140bb4ce4], single dest @0x14085f797,
   0 dests in 0x140856000..0x14085684c) - [r8+0x14] @0x140856812, stored
   [rsp+0x30] @0x14085682a, creator 0x14022bbe0 -> [ev+0x48]. Relays 1/3
   ev+0x48 = xmm4 = 0.0 (real writes: @0x140856550 head-loop + @0x14085666a
   post-loop, re-zeroed before relay3 @0x1408568ce; session918 window bug
   (0x140856550 < 0x14085f600) initially hid them, corrected). [r8+0x14]
   writer: player-shaped ctor 0x14023f880 zeroes [rcx+0x10]=0 @0x14023f89b
   (+0x14 inside the [rcx+0x10] qword store @0x14023f89b..9f); NO other
   [reg+0x14] heap store with a player-object receiver exists in mega
   0x14085f000..0x140868000 or TU 0x14023f000..0x140240000 (sole hit
   [rbp+0x10] stack @0x140865bf3); no +0x18/1c/20 float-field stores in mega
   (0 hits -- speaker pos/range fields are net-deserialized, F-lane).
   So honest ev+0x48 in {0.0} U {1000.0 - [r8+0x14]}; ctor-default gives
   ev+0x48=1000.0 -> edi=3838976.. safe. #DE bands need [r8+0x14] ~
   914.73/880.60/897.67/... (every 34.13 step) or NaN/inf sender float.
   Fix #190 premise NARROWED, not discharged (computed-base/net writer
   outside census = F-lane sender emit, still open). PROPOSED only. */

/* session919 (2026-12-10 22:28 UTC): CORRECT session918 [r8+0x14] object
   identity. Relay2 [r8+0x14] object is the cd030 holder inner (0x30 POD,
   light-tick copied @0x14086c7aa-81c: [rcx+0x10] DWORD init 0 @c7c7, [rcx+0x14]
   BYTE init 1 @c7ca, copy [+0x10] DWORD @c7f9 / [+0x14] BYTE @c802 from
   cd048 pointee r12; cleanup frees inner edx=0x30 @0x14086c980 + wrapper
   edx=0x10 @0x14086c98d, [rcx+0x28] bool @0x14086c8d3). NOT ctor 0x14023f880
   (0x1a8 player record, spawn alloc @0x14023f955) -- session918 cited the
   wrong ctor; conclusion (no in-exe float writer) survives via
   session393-400 chain (SYMBOLS-D line 611) + this session's zero censuses:
   ZERO movss [reg+0x14] in mega 0x140855e20..0x14085e91c and in cleanup
   owner 0x14086a4c0..0x14086cf9a; ZERO stores to cd030-family header fields
   whole-text. Polymorphic 0x30 message family (inner ctors 0x14021ee60
   type 0x1b vt 0x140b01550 / 0x14021f380 type 0xf vt 0x140b899d0 /
   0x14021f470 type 0x11 vt 0x140b7c8e8; deser slot0 0x14021ee90 shared /
   0x14021f4a0; verbatim [r8/r9+0x14] DWORD @0x14021eedd/@0x14021f4f8) is a
   DIFFERENT family -- do not cite as relay2 writer. cd048 inner (0x20,
   alloc ecx=0x20 @0x14086c4d6, [rsi+0x18] dist2 movss @0x14086c55f) deser
   vt 0x140b4b478 slot0 0x140221470 bulks [r8+0x10]..[r8+0x27] (24B) from
   wire -- upper bytes of holder +0x14 originate there; honesty bound rests
   on session393-400 upstream byte semantics, not byte copy alone. #190
   premise REFINED (byte-valued honest field; bands need malformed wire
   DWORD, not honest float). PROPOSED only. */

/* session920 (2026-12-10 22:34 UTC): close session919 finding-3 deferral --
   0x30 message family +0x14 hygiene. RTTI (pefile COL->TD): vt 0x140b01550
   c_server_to_client_event_set_vehicle_button_float_input type 0x1b; vt
   0x140b899d0 c_server_to_client_event_attach_character_to_ladder type 0x0f;
   vt 0x140b7c8e8 c_server_to_client_event_attach_to_handle type 0x11. CORRECTION
   to session919: deser 0x14021ee90 is shared by FOUR vts (0x140af12b8 type 0x1d
   hopper, A, 0x140b0f818 type 0x1c tank, B) -- B's slot0 IS 0x14021ee90; the
   dedicated body 0x14021f3b0 belongs to vt 0x140b924b0 type 0x10
   detach_character_from_ladder (sole .rdata qword hit). C deser 0x14021f4a0
   (sole hit vt C). Field maps (mode byte [ctx+0x14], remaining-length guards
   only): A/B-shared 21ee90: +0x10 WORD, +0x14/+0x18/+0x1c/+0x20/+0x24/+0x28/
   +0x2c DWORDs in order; type0x10 21f3b0: +0x10 WORD, +0x14 DWORD, then
   12B block +0x18 QWORD/+0x20 DWORD; C 21f4a0: +0x10 WORD, +0x14..+0x24
   DWORDs, then BYTE bools +0x29/+0x2a/+0x28 (sete-normalized). Factory
   0x140228c00..0x14022b6d4 (recv mega, slot0-call @0x140228db7 then ring-push
   @0x140228df3) + sender-side inline ctors 0x14022c540 (A) fill from callers;
   mega creators @0x140856e99/705f/71bf (alloc 0x30, ctor, push 0x1408b8fa0).
   Dispatch: mega JT RVA 0x8682bc idx type-1: 0x1b->0x140860a4c, 0x0f->
   0x140860cf1, 0x11->0x140860d96. Handler +0x14 use: A (0x14077b430):
   [rbp+0x68] idx r14d (cmp/jae bounds + div [r8+8] ring mod), [rbp+0x60]
   esi key cmp [rdx+4]/[rax+178], [rbp+0x78] float movss-> [+0x4c8/+0x4cc]
   (that float is mega [r12+0x28], NOT +0x14); B (0x14077c490..77c830 chain):
   ebx=r9d=[r12+0x14] cmp-key [rdx+0x98]==ebx only; C (0x14077c970): r14d=r9d
   stores [r8+0x498]/[r8+0x480] + cmp [rdx+4]==r14d. ALL handler int-divs are
   ring mods ([r10+0x4cb8], [r8+8], ebp, [rdi+0x64c0], [rbx+0x1e0], [rcx+8]) --
   ZERO +0x14-derived divisors, ZERO float reads of +0x14. No #190-style
   hazard in this family; +0x14 is an integer id/index/key in all three.
   PROPOSED only. */

/* session921 (2026-12-10 22:40 UTC): complete the 21ee90 shared-deser family.
   Session920 cleared types 0x1b/0x0f/0x11 handlers; the other two vtables
   sharing deser 0x14021ee90 (qword census: {0x140af12b8, 0x140b01550,
   0x140b0f818, 0x140b899d0}) were named but not dispatched. RTTI (pefile
   COL->TD): vt 0x140b0f818 c_server_to_client_event_set_vehicle_tank_level
   type 0x1c; vt 0x140af12b8 c_server_to_client_event_set_vehicle_hopper_level
   type 0x1d -- both slot0 == 0x14021ee90 (shared A/B body, same field map:
   +0x10 WORD, +0x14..+0x2c DWORDs, remaining-length guards only).
   Dispatch: mega JT RVA 0x8682bc idx=type-1, entries ABSOLUTE RVAs (u32;
   session920 method -- a rel32-from-slot read is wrong, separated by 0x51):
   0x1c->case 0x140860abb->handler 0x14077b790 (c_event_ring_apply_a,
   SYMBOLS-D session808); 0x1d->case 0x140860b2a->handler 0x14077ba30
   (c_event_play_sound_ring_apply, SYMBOLS-D session808). Neighbours NOT in
   this family: 0x1e->0x140860bf9->0x14077bca0 (c_event_ring_apply_c),
   0x1f->0x140860b97->0x14077bb40 (c_event_ring_apply_b).
   Mega case setup (both): [r12+0x14] DWORD -> [rsp+0x20] (handler
   [rsp+0x68] index), WORD [r12+0x10] -> r9d vehicle id (NOT +0x14),
   [r12+0x18] -> [rsp+0x28] (handler [rsp+0x60] search key), [r12+0x28] ->
   [rsp+0x38] (handler [rsp+0x78]): 1c as FLOAT (movss; handler xmm1
   comiss-clamped >=0, min vs [rdx+0x5a0], 13-slot accumulator
   [rdx+0x5a4..0x5d4]); 1d as cvttss2si int (@0x140860b40; handler eax
   positive-int cmovg min vs [rdx] count @0x14077bb25) -- contrast 0x1f,
   which passes +0x28 as a raw DWORD @0x140860bbf.
   Handler div censuses (2 sites each, ALL ring mods): 1c 0x14077b790..
   0x14077b9bb: div [r9+0x4cb8] @0x14077b7bb + div [rcx+0x8] @0x14077b82c;
   1d 0x14077ba30..0x14077bb38: div [r9+0x4cb8] @0x14077ba65 + div [rcx+0x8]
   @0x14077bad1. +0x14 use in both: edx=[rsp+0x68] bounds-checked
   (cmp edx,eax / jae exit) int index; ZERO +0x14-derived divisors, ZERO
   movss from the +0x14 slot. The 21ee90 family (types 0x0f, 0x1b, 0x1c, 0x1d)
   is now fully tabled: +0x14 is an integer id/index/key in every
   member. No #190-style hazard; this family must not be cited for relay2
   (cd030 holder family -- session919/920 discipline stands). PROPOSED only. */

/* session922 (2026-12-10 22:40 UTC): gated no-trigger re-stat only
   (sessions905-921 method; session922.py -> session922_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session921 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session921's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session923 (2026-12-10): gated no-trigger re-stat only
   (sessions905-922 method; session923.py -> session923_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session922 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session922's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session924 (2026-12-10): gated no-trigger re-stat only
   (sessions905-923 method; session924.py -> session924_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session923 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session923's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session925 (2026-12-10): gated no-trigger re-stat only
   (sessions905-924 method; session925.py -> session925_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session924 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session924's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session926 (2026-12-10): gated no-trigger re-stat only
   (sessions905-925 method; session926.py -> session926_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session925 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session925's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session927 (2026-12-10): gated no-trigger re-stat only
   (sessions905-926 method; session927.py -> session927_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session926 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session926's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session928 (2026-12-10): gated no-trigger re-stat only
   (sessions905-927 method; session928.py -> session928_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session927 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session927's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session929 (2026-12-10): gated no-trigger re-stat only
   (sessions905-928 method; session929.py -> session929_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session928 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session928's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session930 (2026-12-10): gated no-trigger re-stat only
   (sessions905-929 method; session930.py -> session930_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session929 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session929's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session931 (2026-12-10): gated no-trigger re-stat only
   (sessions905-930 method; session931.py -> session931_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session930 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session930's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session932 (2026-12-10): gated no-trigger re-stat only
   (sessions905-931 method; session932.py -> session932_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session931 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session931's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session933 (2026-12-10): gated no-trigger re-stat only
   (sessions905-932 method; session933.py -> session933_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session932 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session932's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session934 (2026-12-10): gated no-trigger re-stat only
   (sessions906-933 method; session934.py -> session934_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session933 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session933's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session935 (2026-12-10): gated no-trigger re-stat only
   (sessions907-934 method; session935.py -> session935_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session934 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session934's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session936 (2026-12-10): gated no-trigger re-stat only
   (sessions908-935 method; session936.py -> session936_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session935 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session935's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session937 (2026-12-10): gated no-trigger re-stat only
   (sessions908-936 method; session937.py -> session937_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session936 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session936's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session938 (2026-12-10): gated no-trigger re-stat only
   (sessions908-937 method; session938.py -> session938_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session937 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session937's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session939 (2026-12-10): gated no-trigger re-stat only
   (sessions908-938 method; session939.py -> session939_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session938 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session938's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session940 (2026-12-10): gated no-trigger re-stat only
   (sessions908-939 method; session940.py -> session940_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session939 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session939's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session941 (2026-12-10): gated no-trigger re-stat only
   (sessions908-940 method; session941.py -> session941_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session940 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session940's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session942 (2026-12-10): gated no-trigger re-stat only
   (sessions908-941 method; session942.py -> session942_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session941 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session941's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session943 (2026-12-10): gated no-trigger re-stat only
   (sessions908-942 method; session943.py -> session943_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session942 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session942's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session944 (2026-12-10): gated no-trigger re-stat only
   (sessions908-943 method; session944.py -> session944_out.txt, TOTAL
   FAILS=0). NO new evidence: CONFLICTS.md 366213B @2026-12-10T21:45:38Z
   SHA-256 59130bd9...572ce, REJECTED.txt 79262B @21:45:38Z SHA-256
   50fa46b5...5499b, overrides.txt 2502B @2026-12-08T21:16:15Z SHA-256
   62e3ac9d...fd8c7, SYMBOLS-D SHA-256 428ab67d...ff12 -- all byte-identical
   to the session943 baselines. Exe SHA-256 d854d698...c86e0, OpenAL64.dll
   7d477990...147c, crash.dmp 149253B 5c29bde2...a8350 unchanged; stat-only
   walk: 0 files under game/ newer than the gate. Session943's step-(c)
   gated re-check therefore correctly did NOT run. No fix number minted
   (next free remains #434). PROPOSED only. */

/* session945 (2026-12-10): NEW angle -- WAV data-chunk declared-size
   handling in 0x140193960 (session287/367g pinned the two unclamped
   SKIPS + clamped copy; this session pins what the copy leaves
   uncorrected). Fresh dumps session945_a9550wav.txt (a9550 WAV arm
   @0x1401a9700-9900) + session945_alloc.txt (0x1409b6adc); chain check
   session945.py -> session945_out.txt, TOTAL FAILS=0 (1 harness
   citation fix: [r14+0x8] refs are 4 = 2 stores + 2 reloads, not 2).

   Data arm: [out+8]=declared r9d @0x140193c7b happens BEFORE the
   alloc @0x140193ca3 (ecx=r9d, edx=0x10) and is NEVER rewritten after
   the clamped copy (cmp eax,ebx; ja no-copy @0x140193cb7-b9; memcpy
   0x1409a1120 @0x140193ccd with r8=min(declared,remaining)). So when
   declared > remaining, [out+8] (caller size [rbp+0x1f] ->
   [obj+0xc] @0x1401a97bb, frames=size>>1 / >>2 @0x1401a97d6-e3,
   alBufferData @0x1401a97fc) claims the FULL declared length while
   only `remaining` bytes were copied into the declared-size alloc.
   The tail past the copy (incl. the last partial frame) is whatever
   the allocator returned -- uninitialized heap bytes uploaded as PCM.
   Caller backstop is only the dll remainder/overflow gates + USED
   alGetError guard (sessions246/247) + a9550 ignores parser al
   (no test between call @0x1401a97b2 and size read @0x1401a97b7,
   re-verified fresh this session). Alloc wrapper 0x1409b6adc:
   pow2(edx) gate @0x1409b6af4, size==0 -> errno 0x16 + abort-dispatch
   0x1409b74c0 (size-0 data chunk = process abort, not empty upload).
   Proposed fix #434 (verify-first): after the clamped copy, store
   the copied length back to [out+8] (min(declared,remaining)); or
   fail-return al=1 when declared>remaining. See PROGRESS-D session945.
   NO shipped trigger (0 .wav under game/, session867). */

/* session946 (2026-12-10): WAV fmt-output provenance in 0x140193960.
   Prior audits (163/287/367g/852/853) pinned the fmt gates and the data
   clamp; session945 pinned data-size provenance. Nobody checked where
   [out+0xc] (channels) / [out+0x10] (sample rate) come from, whether a
   data chunk can upload before any fmt chunk vouched for them, or what
   a fmt chunk declared <16 bytes does to the cursor.
   All VAs exe base 0x140000000; evidence worker-D/session946_out.txt
   (TOTAL FAILS=0, 19 PASS; detail-string regex typo fixed in-session
   and re-run clean before any finding was drawn -- assertions used the
   correctly escaped patterns throughout).
   (a) [out+0xc]/[out+0x10] each have exactly ONE writer in the whole
       fn body (@0x140193be6 chan=ecx, @0x140193bea rate=edx), reached
       only after all four gates pass in order: audioFormat==1 @bbb,
       channels-1<=1 (movsx ecx @bc2; lea/cmp/ja @bc6-cd), rate
       [0x55f0, 0x55f0+0x6978]=[22050,49050] @bd2-dd, bits==16 @bdf-e4.
       Gate failure -> fail tail @193c3e (free filebuf, al=1) which does
       NOT clear the stores (they were never reached).
   (b) Head zero-init @999/@99c covers [out] and [out+8] ONLY -- never
       +0xc/+0x10. The fmt arm's _success_ path falls through via
       jmp @bf3 to the loop gate @c1c; the _data_ arm ('d','a','t','a'
       @bf5/c01/c07, je @c0a -> @c7b) has NO fmt precondition test at
       all. A .wav with data before fmt (valid chunk order in RIFF)
       -- or no fmt at all -- therefore copies PCM and returns SUCCESS
       (al=0 @d04) with channels/rate never written. Caller a9550
       zeroed its stack slots @1a9768/6c, so chan=0/freq=0: the
       @1a97cf jne skips the frames store (obj [r14+4] keeps its prior
       wrapper value), format stays MONO16, alBufferData(freq=0) is
       dll-rejected (0xa003, session830) and the USED alGetError guard
       deletes the buffer + valid=0. Backstopped, but by the dll, not
       the parser -- same class as session945's [out+8] dishonesty.
   (c) fmt declared size <16: skip is lea edx,[r9-0x10] @b9e, then
       test edx,edx @ba9 -- a declared size of 4 yields edx=0xfffffff4
       (nonzero, skip RUNS with a huge advance). NO cmp r9d,0x10; jb
       fail exists anywhere in the body (session946 check). The fmt
       STRUCT is safe: 193f20 is remainder-bounded (cmp eax,2 @f2c
       before each word) over a zero-init dst @9b0/9b4, so truncated
       fields read 0 and every gate rejects 0. Only the CURSOR
       over-advances -- a third unclamped skip site beside #165's two
       (@b9e now, @c0c, plus the header reads' bulk step @b02 is
       bounded by cmp ebx,4 @afd/b5b). Shipped trigger: zero (0 .wav
       ship, session867); mod-content class, same as #165/#434.
   (d) No change to any other pin: fix #122 (caller ignores al),
       #165 (two skips), #434 (data-size honesty) all stand; this adds
       the fmt-side provenance + the third skip site (fix #435). */

/* session947 block (2026-12-10 23:2x UTC): loop-head bound + [out+0x14]
   census in audio_wav_parse_and_load 0x140193960. Fresh dump
   worker-D/session947_193960_full.txt (365 lines @0x140193960..0x140193e00)
   + checks worker-D/session947.py (23/23 PASS).
   (a) Loop head CLOSED as bounded -- no 4-byte-gate defect: entry gate
       @0x140193a72 `cmp ebx,8; jb ->c28` + re-arm gate @0x140193c1c
       `cmp ebx,8; jae ->aa0` (SOLE jae->aa0 in body, count==1). The
       iteration is entered ONLY with ebx>=8. Inside, the read arm
       @aa0 decrements ebx at most 4 times (four tag bytes, each
       guarded `cmp ebx,1; jb ->afd`) before the dword guard @afd
       `cmp ebx,4; jb ->b71`. The jb target @b71 SKIPS the
       `mov (%rdi),%r9d` @b02 entirely, so a sub-4 remainder never
       reaches the dword read. Arithmetic: entered ebx>=8, minus <=4
       => ebx@afd >= 4 always => the @b02 read has its 4 bytes. The
       jb->b71 stale-r9d path is unreachable from a clean entry; the
       session287 "needs >=8B for tag+size" gloss is EXACT.
   (b) [out+0x14] VERIFIED absent (closes session946's open item):
       whole-body refs = 0 (controls: [out+0xc]/[out+0x10] == 1 each,
       [out+0x8] == 4). Head zeroes [r14] @999 (4d 89 3e) + [r14+8]
       @99c (45 89 7e 08) ONLY. The byte the sub-readers test as
       [rdx+0x14] (`cmp BYTE PTR [rdx+0x14],0` @0x140193d50 etc.,
       read-vs-write select) is therefore CALLER-supplied stack
       garbage on this path: a9550's out struct lives at rbp+0x17,
       its zero-stores @0x1401a9764/68/6c cover base+0x00..0x13, and
       the +0x14 slot (rbp+0x2b) is NEVER stored (0 refs in caller
       dump). It is read-mode today only because surrounding frame
       bytes happen to be 0 -- no contract guarantees it. This
       refines (does not change) #165/#434/#435: write-arm reachability
       still 0 on the shipped caller, now with the exact reason.
   (c) CORRECTION to session946 step-(e)/#435(ii) recorded in PROGRESS:
       #165's ORIGINAL spec already covers the @b9e fmt skip (incl.
       fmt-size-0 / JUNK-0xfffffff8 shapes, session367 refinement);
       #435(ii) duplicates it -- only #435(i) (fmt precondition) and
       this session's mode-byte datum are new. */

/* session948 block (2026-12-10 23:18 UTC): RIFF padding + multi-chunk +
   mode-byte identity in audio_wav_parse_and_load 0x140193960. Fresh dump
   worker-D/session947_193960_full.txt (365 lines) + checks
   worker-D/session948.py (27/27 PASS).
   (a) RIFF/WAVE magic IS verified (8 cmpb @a1f..a69: R,I,F,F,W,A,V,E,
       jne->@d08 tail x8 + 1 load-fail jne->@d08 = 9 total). The RIFF
       SIZE dword ([rbp-0x10] seeded @a0b from 193d50's 4th field) is
       used as remaining-count WITHOUT validation against the actual
       file length -- a lying RIFF size oversizes ebx, bounded only by
       the guards + fix #165's missing clamps.
   (b) RIFF odd-chunk PADDING is NEVER skipped (NEW robustness datum,
       extends fix #165): both skip sites advance by EXACTLY the
       declared size -- fmt skip `add %rax,%rdi` @baf/`sub %edx,%ebx`
       @bb6 (edx=r9-0x10), unknown skip `add %rax,%rdi` @c0f/`sub
       %r9d,%ebx` @c16. Census: `and $~1`/`fffffffe` = 0 hits, no +1
       pad add anywhere in the body. An odd-sized chunk before fmt/data
       (legal RIFF: word-aligned chunks carry 1 pad byte) leaves rdi
       ON the pad byte; the next iteration reads [pad][t0][t1][t2] as
       the tag (match fails) and [t3][sz..] as the size (garbage), then
       the unclamped skip walks off-buffer -- the fix #165 regime via
       a 1-byte slip instead of a lying size. Odd DATA as last chunk
       is harmless (data arm exits, pad never read). Shipped trigger:
       zero (0 .wav ship, session867); mod-content class. Fix #436
       mints the pad-skip guard (fold into #165's clamp at apply time:
       advance (size+1) when size odd, clamped vs ebx).
   (c) Multi-chunk semantics (first-wins/last-wins asymmetry):
       fmt arm falls through `jmp @bf3 ->c1c` (loops via the sole
       jae->aa0) -- a second fmt chunk OVERWRITES [out+0xc]/[out+0x10]
       (last-fmt-before-data wins; single writer each, loop-recurrent).
       Data arm copies then frees + `xor al,al` @d04 + ret -- EXITS, no
       jae->aa0 / jmp->c1c in the @c7b..@d04 window (first-data wins;
       later data chunks never reached). Well-formed files unaffected.
   (d) MODE-BYTE IDENTITY CORRECTION (refines session947 (b) above --
       session947's census fact stands, its consequence was wrong):
       sub-readers 193d50/193f20 test [rdx+0x14], but BOTH call sites
       pass rdx=&[rbp-0x20] CURSOR (`lea -0x20(%rbp),%rdx` @a12 before
       `call 193d50` @a1a; @b91 before `call 193f20` @b99). Cursor+0x14
       == [rbp-0xc], whose SOLE whole-body writer is `movb $0x0,-0xc
       (%rbp)` @a0e (1 store). So the mode byte is 193960's OWN stack
       cursor byte, guaranteed 0 (read-mode) BY CONSTRUCTION every
       call -- NOT caller-stack garbage. [out+0x14] (r14) is a
       different +0x14, never written/read in-fn (refs==0 re-verified),
       and never seen by the readers (r14 != rdx at both call sites).
       Whole-text direct-call census: 193d50 = 1 site (193960 only),
       193f20 = 1 site (193960 only) -- cursor byte is the only mode
       source in the binary for these readers; write arms stay dead
       because 193960 stores 0 @a0e itself. Do NOT cite session947 (b)'s
       "uninitialized mode byte" gloss; cite this correction. */

/* --- session949: a9940 mode-byte census (183600/182dd0 dispatch) --- */
/* audio_buffer_load_from_string_with_flag mode arg (r8b->dil->r15b):
   0 = NO a9940 caller (183600 armA prepends system/ @0x140b85160 in 182dd0)
   1 = splash preload only @0x140839bc6 (182dd0 rom/ @0x140b85140, no mount search)
   2/3 = identity copy in 182dd0 @0x1401830e0; NO a9940 caller
   4 = 183600 clear arm @0x1401837e4 ret al=0; NO a9940 caller (182dd0 mode4 falls to default join)
   5 = 20/22 a9940 sites incl stream chan+0x3c dword=5 @0x1401ab67f read @0x1401ab2a6;
       182dd0: rom/ prefix + mount loop (singleton 182900 {base+0,step+8,off+0xc,count+0x10},
       index div [entry+8] @0x140182f40 -- step==0 would #DE, no zero-guard seen).
   >5 = ret al=1 @0x140183831. Audio lane never exercises 0/2/3/4 arms.
   a9550: al!=0 -> skip cb460 @0x1401a96ff; al==0 -> cb460 raw-ogg decode @0x1401a966b. */

/* session954: vfs mount-ring singleton capacity invariant -- CLOSES session949 candidate.
   Singleton @0x140cfed30 (lazy getter 0x140182900, atexit 0x140a95940 lea-only reset):
     +0x00 base ptr (0x140cfed30, 38 refs), +0x08 capacity (0x140cfed38, 21 refs),
     +0x0c origin (0x140cfed3c, 6 reads / 0 stores -- stays 0; only writer is grow
       zeroing [rdi+0xc] @0x1408e1556), +0x10 count (0x140cfed40, 24 refs).
   Cap writes: 14 direct stores, ALL zero (10x imm 0x0 + 4x zero-reg rax/rbp in the
   182900/182970 lazy-init blocks). The ONLY nonzero cap writer in the binary is the
   generic ring-grow tail `mov %esi,0x8(%rdi)` @0x1408e1579 in 0x1408e14a0 (newcap arg).
   For THIS singleton it is called only from inserter 0x140182970 @0x140182afc with
   newcap = max(2*cap, 0x20) @0x140182aeb-f2 (floor 0x20; cmovb pattern). Hence
   invariant cap >= count holds by construction and cap==0 iff count==0.
   Div-by-cap sites, ALL behind the invariant: 182970 dedup @0x140182a5c
   (edi<count gate @1829f8-fe), insert @0x140182b1b (post-grow), 182dd0 mode-5
   @0x140182f40 (count==0 early-out @182f1d-21), inlined consumers @0x14046ecb0 /
   @0x14046fc54 / @0x1408373c0 / @0x140852b2c (count<cap jae guards; miss paths exit
   to other vecs/logging, never insert into this singleton). => no #DE reachable;
   session949's unguarded-div candidate is CLOSED, do NOT mint a div-guard fix (#437
   remains next-free). Note grow helper itself would store newcap==0 (@0x1408e1583
   free path) -- reachable only via a caller passing 0; no singleton caller does. */

/* --- session955: cb460 return contract + 183600/182dd0 out-slot census --- */
/* cb460 (0x1400cb460..0x1400cb68e): success = eax=ebp(signed frame count,
   xor-init @cb4b1, add @cb5c3); 0-frame file returns 0 (success-shaped).
   fail -1 @cb687 (null data je @cb499; header-open je @cb4ed), fail -2
   @cb676 (alloc-fail after partial free). [r14] channels @cb574 + [rsi]
   rate @cb57e published pre-decode; [r12] pcm stored ONCE @cb60f success
   only; failure tails leave ALL caller out-slots untouched.
   Callers==2 both unchecked: a9550 @a966b, 27e6e0 @e7f9 (imul next).
   a9550 OGG-arm outs zero-init ([rbp-0x19]=0 @a95f9, [rbp-0x11]=0
   @a95fd) => fail uploads size=0/freq=0 MONO16 -> dll freq<1 reject ->
   USED guard @a981c deletes (no crash, wasted Gen+Data+Delete).
   27e6e0 MISS outs NOT zero-init: [+a0] aliases wrapper ptr (stored
   @e79a), [+34] rate never stored pre-call, [+38] pcm zeroed @e7c8;
   fail => size=ch*0xFFFFFFFE*2 unsigned wrap (voice sibling 1aa090 is
   gated: indirect-call retry cmp eax,4 @fd5e/b0 + test jne-bail @fdb5).
   183600 (0x140183600): 13 callers, 11 immediate test al, 2 menu delayed
   (@83be63/@83c070, harmless lea/mov); imm5 x7, imm3 x2 (steam_api paths),
   forwarded x4. 182dd0 modes: 0 system/, 1 rom/, 2/3 identity @1830e0,
   5 rom/+mount (session949), >=6 default join. a9890 callers==2
   (1aa090 voice gated, 27e6e0 unchecked) -- fix #88 narrowed to the
   27e6e0 arm only for the cb460 half; a9550 arm is dll-backstopped. */
/* session956 (2026-12-10): a9550/a9890 exit-field matrix. a9550 exits diverge on
   wrapper publication: no-suffix @9856 valid stays 0 + leak (gen id never deleted);
   183600-fail fallback @96ff..973a valid=1 w/ wrapper-zero {frames,freq,size} (no
   alBufferData, no field stores -- empty buffer deleted later by holder-release
   @9a52 since valid==1); WAV fmt-reject valid=1 w/ zeroed outs after dll freq<1
   reject @180007189 -> USED @981c deletes (wasted Gen+Data+Delete);
   alBufferData-err valid=0 w/ freq/size stores KEPT @96e2/@97ea.
   a9890: freq/size stored @98e5/@98e1 pre-upload, valid=1 @98f3 pre-check @98fe.
   193960 sole caller=a9550 @a97b2, return discarded; entry zeros [out]/[out+8]
   @3999/399c, success al=0 @d04, fail al=1 @d35. bdd0 freq==0 via fallback:
   holder-chain live [chan+0x10]->wrapper, [rcx+8]=0 @bf05, divss @bf24 -> +inf/NaN. */
/* session957 (2026-12-11): consumer-side audit of session956 fallback-valid.
   a9940 zero-init CONFIRMED: alloc 0x14 @a9969, xor ebp @9973, [rax]=rbp @9975,
   [rax+8]=rbp @9978, byte[rax+0x10]=bpl @997c, d93b0 @9986, a9550 @99dd; no
   post-a9550 valid test (ret @a9a06 unconditional). So wrapper enters a9550 as
   {0,0,0,0,0}; gen @9588 writes [r14]; fallback @96ff..973a stores none of
   +4/8/c then je @972c->9817 valid=1 (empty gen buffer, freq=0). NO-suffix exit
   @9856: je @9751/@975c, block has NO [r14+0x10] store (valid stays 0).
   Consumer gates (3 acquire sites read buffer id [rax] with NULL-only tests,
   NO +0x10 valid test -- session957 zero-hit census): ac300 poolA
   test@ac3fa/402 je->40c xor-fallback, r8d=[rax] @ac407, alSourcei(0x1009)
   @ac416, active=1 @ac422; d9070 poolB test@d90fb/103 je->910d, r8d=[rax]
   @d9108, alSourcei @d9118, active=1 @d9124; ab5e0 queue test@ab943/94b
   je->956 (ebx=0), ecx=[rax] @ab950, queue IAT 97818 @ab968. CONSEQUENCE:
   fallback-valid wrapper ACQUIRES (no valid gate) -- empty buffer bound,
   slot active; bdd0 freq read [rcx+8] @bf05 then divss/xmm0 @bf24 hits freq==0
   live. bdd0 default r8d=r13d @bf0b with r13d CONSTANT 0 (xor @bdef sole writer;
   other refs push/store/pop only; ebp is loop counter @bf87-inc/cmp-0x10).
   Releases DO gate on valid (cmp [.rbx/rdi+0x10],0 je-skip-delete + IAT 97a0 in
   a9a10/d9470/ecd40/d93b0-null/ecde0-null) -- correct, asymmetry is acquire-side.
   aa310 queue sites @aaa52/@aad39/@ab2f0 re-read nothing (buffer pre-queued by
   caller; AL_BUFFER poll @aa7a5 present) -- s8 pin stands. */
/* session958 (2026-12-11): deleted-id publication on USED-guard error tails.
   a9550 tail 981c..983f: rdx=r14 @9826, ecx=1 @9829, alDeleteBuffers @982e,
   flush @9834, valid=0 [r14+0x10] @983a -- NO [r14] store. a9890 tail
   98f8..991b: rdx=r14 @9902 (ecx=1 @9905 assumed; census: delete @990a),
   flush @9910, valid=0 @9916 -- NO [r14] store. Whole-body [r14] census
   (session958.py): a9550 reads @96f4/97f9 only; a9890 read @98cb only; id
   arrives solely via dll out-param (alGenBuffers rdx=obj @9588/@98bf). So a
   guard-deleted buffer keeps its (now-deleted) id in wrapper+0 with valid=0.
   Dll AL_BUFFER arm @0x18001485b (jump-table byte2, pefile session958):
   value r10d=[(%r14)] @1800148c5; 0 -> je 180014946 (r14=0, detach call
   180011e10 @18001494f, playing->stopped @180014959-65); nonzero -> lookup
   0x180013410 @1800148d3 ((id-1)shr6/bt, miss xor eax @180013457); miss ->
   err 0xa003 @1800148ea + jmp epilogue 180015702 (source UNCHANGED);
   hit+flags ok @18001490d-16 -> bind (refcount lock xadd @1800149c1).
   ac300 sequencing: alSourceStop @ac3d9 BEFORE alSourcei(0x1009) @ac416 --
   a rejected rebind leaves the victim's buffer attached to a STOPPED source
   (replay on Play), id 0 detaches (silence). Queue sites @aaa52/@aad39 use
   the same 0->id pre-load shape (mov edx,1 over [rsp+0x34]/[rbp-0x79] slots
   @aaa46/aad2e) -- deleted id there is lookup-dropped the same way.
   Fix #437 (zero [obj] in both tails) is the one-store producer closure;
   #87/#88 consumer guards then bind id 0 -> detach (silence) instead of
   reject-keep-buffer. */

/* session959: dll alSourceQueueBuffers per-element fate (closes session958 finding-3 gloss) */
struct audio_dll_queue_node { /* 0x18 bytes, alloc via 0x180069760 @0x180018c58 */
    void *next;            /* +0x00 tick/next link (0 on fresh node) */
    int32_t sec_end;       /* +0x08 end-of-buffer second (0 on id0 node) */
    void *buffer;          /* +0x10 buffer entry ptr (0 on id0 node) */
};
/* Fate matrix for one Queue element (n==1 at all 4 exe sites, edx=1):
   id==0        -> node appended with buffer=0, NO error (silent node).
   id!=0, miss  -> err 0xa001 @0x180076048, whole batch rolled back, queue unchanged.
   id!=0, hit   -> node appended, refcount lock xadd @0x180018cbc, state 0x1029 on success.
   Wrong-src    -> err 0xa001 'Invalid source ID' @0x180075f98 @0x180018eb1 (pre-loop lookup). */

/* session960: dll alSourceUnqueueBuffers pop semantics for a buffer==0 node (closes session959's untested queue-node assumption) */
struct audio_dll_unqueue_pop { /* pop walk @0x180019a20, exe export @0x180019790 */
    void *head_next;       /* [src+0xe0] head unlink: (%rax)=rcx @0x180019a2c, 0xe0(%rsi)=rcx @0x180019a2f */
    void *buffer;          /* [node+0x10]=rdx @0x180019a3b; 0 -> zero-arm writes 0 to caller @(r14) @0x180019a58 */
    int32_t buffer_id;     /* nonzero: [buffer+0x58] @0x180019a47 -> *(r14); refcount lock xadd @0x54(buffer) @0x180019a4c */
};
/* alGetSourcei (export @0x180017300 -> inner @0x180012cd0 @0x1800173e3) jump-table params (pefile-decoded):
   0x1009 BUFFER idx2 @0x180012df6 | 0x1015 QUEUED idx6 @0x180012e9e (counts ALL nodes incl buffer==0; exe reads it 0x)
   0x1016 PROCESSED idx7 @180012ee6 (needs [src+0x65]==0 + state 0x1029; counts nodes before in-progress (11e10()->[+0x2c8]))
   0x1026 POSITION idx3 @0x1800131f6 (call 0x180011e80 @0x180013237; exe reads it 4x incl aa310 @aaf86 -> r12d) */

/* session961: dll mixer playback consumption of a buffer==0 queue node (closes session960 finding-4 open note) */
struct audio_dll_voice_snapshot { /* per-voice 0x180058f40 head: rcx=voice stride 0xbb40 in device array */
    int32_t byte_off_lo;   /* +0x2c0 -> r10d @0x180058f6b (saved [%rsp+0x54]) */
    int32_t byte_off_hi;   /* +0x2c4 -> edi @0x180058f75 (saved [%rsp+0x44]) */
    void *in_progress;     /* +0x2c8 -> r15 @0x180058f7e, [-0x68(%rbp)] @0x180058fc0 = mixer START node */
    void *next_hint;       /* +0x2d0 -> [%rsp+0x78] @0x180058f9a */
};
/* Mixer chunk (pdata 0x18005900f..0x180059d37, inside per-voice fn 0x180058f40):
   gate @0x1800595da: test r15,r15 (NODE) -> jne consume @0x18005960f / else silence-fill memset @0x1800595df..60a (no [r15+0x10] read).
   non-looping @0x180059665: rbx=node; loop @690: rcx=[rbx+0x10] @699, test @69d je @749 ADVANCE-SKIP (rbx=[rbx], r10d=0 @741);
     resample 0x180058640 @6e7 only after [rcx+0x20] @6a6 + [rcx+0x25] @6b2 nonzero reads. => silent node skipped, inaudible.
   looping @0x18005960f: byte[rsp+0x40]!=0 -> call helper 0x180058400 @658 rcx=node:
     helper: cmpq $0,(%rdx) @416 (OUT pair), r12=[rcx+0x10] @41a, deref [r12+0x38] @42e/[r12+0x3c] @433, NO r12-null test (120-line census);
     null-out arm @59a: [r12+0x20] @5ab + resample @5e9. => looping+silent-node DEREFS null buffer (latent fault shape; requires looping voice).
   tail @0x180059c4a: [r15+0x10]->[rax+0x3c]/[rax+0x38] gated only on node!=0 @c2e/test.
   11e10 @0x180011e10: cached-voice validator (idx [src+0xec], gen [src+0xf0], stride 0xbb40); never reads [src+0xe0].
   Call chain: alcProcessContext 0x18001cf00 / alcRenderSamplesSOFT 0x18001fe20 -> 0x18002dc60 (7 callers) -> 0x18002d360 (sole @0x18002dde6)
     -> 0x180058f40 (sole @0x18002d458). Fix #437 queue-leg: non-loop safe-skip; looping latent null-deref -- do not cite silent-node as safe for looping. */

/* session962 (loop-gate census, extends session961 dll mixer block):
   Dll voice flag word at [voice+0x318]: bit0 = AL_LOOPING state, snapshotted once per render
   pass at mixer head 0x180058f88 (movzbl [rcx+0x318] -> and $1 @0x180058f8f -> [rsp+0x40]
   @0x180058f96); sole writer of [rsp+0x40] in fn (census over session961 chunks: 1 store,
   2 readers cmpb @0x18005960f arm-select / @0x180059c33 tail). Other bits of same word:
   bit1 set by orl $2 @0x180059d16 (mixer tail) + orl $2 read-modify @0x180023083; bit2
   and $0xfffffffb clear @0x1800230d0 (stop path); bit3 testb $8 @0x1800590a0 (pan/copy mode);
   bit4 orl $0x10 @0x18002c4e8/0x18002c644. Voice-init writes word = 2*byte + (static?1:0)
   @0x180011157..0x18001117f (r15b from source-validity test @0x1800110ee). Exe writes the flag
   ONLY via alSourcei(AL_LOOPING=0x1007): 7 sites (see session962 finding 1); all 4 queue heads
   write 0. Conditional-1 writers exist only on bind paths (poolA helper, poolB) which never queue.
*/

/* session963 (dll-flag bottoming, CORRECTS session962 [voice+0x318] gloss):
   [voice+0x318] bit0 = static-source flag set ONCE at voice-init 0x180010a10
   (cmpl $0x1028,[voice+0xd4] @0x18001116f -> or $1 @0x18001117c); bit1 = 2*validity-byte
   (@0x180011157, r15b from @0x1800110ee). Real AL_LOOPING = source byte [voice+0x65]:
   setter 0x180014630 loop arm @0x180014794 (jump-table byte@0x1800157e8/dword@0x1800157c4,
   param 0x1007->idx1) validates <=1 then mov %al,0x65(%rsi) @0x1800147ff + [voice+0x2d0]
   mirror @0x180014832; getter arm @0x180012da7 reads [voice+0x65] @0x180012dec.
   alSourcei 0x18001a480 -> setter 0x180014630 @0x18001a57a. 0x1800244f0 = device init
   (callers 0x18001c820/0x1800205aa only); its 0x1007 arm collects to stack shadow only.
   +0x318 census: 7 dword stores (180011168/17f voice-init; 1800230ab bit1-set reload;
   1800233db bit2-clear reload and $0xfffffffb; 18002b79d bits3-4 clear $0xffffffe7;
   18002c0c2/2f1 reloads) + 6 orl ($2/$4/$8/$10) + 2 movups clones @0x18000fbbc/0x180026aa9
   ([dst+0x310]<-[src+0x318] dword, [dst+0x318]<-[src+0x320] vec: verbatim copy).
   Mixer: flag==0 -> JE 0x180059665 non-loop (@0x18005961e); !=0 -> helper 0x180058400 @0x180059658.
   Wake 0x180015bd0 touches [voice+0xe8] only; snapshot 0x180015940 copies [src+0x64] not 0x65.
   [voice+0x65] consumers: voice-init cmp @0x18001107b, play-gate @0x1800119c0, @0x180019895.
   Session962 TYPES gloss ("bit0 = AL_LOOPING state") SUPERSEDED by this block; session962
   exe census (4 Queue heads LOOPING=0) + #437 conclusion RE-AFFIRMED.
*/

/* session964 (state-field closure; extends session963 [voice+0x318]/[voice+0x65] block):
   Voice state field [voice+0xd8] (dword): dll getter 0x180012cd0 STATE arm @0x180012e49
   calls validator 0x180011e10 first (@0x180012e6d); on validator-miss with
   [voice+0xd8]==0x1012 (PLAYING) it LATCHES 0x1014 (STOPPED) @0x180012e84 and returns
   the CURRENT field @0x180012e8f/96. Exe polls it 6x (all alGetSourcei 0x1010):
   poolA @0x1401ac204, poolB @0x1401a9f4b, poolC @0x1401ab4dd, poolD @0x1401ab54d --
   each cmp 0x1012, je keep, fall-through detaches (BUFFER->0 + release) so a
   dll-latched STOPPED is consumed exactly once; @0x1402dedb5 mailboxes playing-bool
   (sete al @0x1402dedd0); @0x14028c312 (in 0x14028c1b0) DISCARDS the result (slot
   pre-filled ebp @0x14028c309, never compared after). [voice+0xd8] stores dll-wide:
   21 sites (voice-init/write-ctx + play/stop/pause/rewind arms + getter latch).
   AL_BUFFER getter arm @0x180012e10: static gate ([voice+0xd4]==0x1028), walk
   [voice+0xe0]->[node+0x10], null-test BOTH -> zero arm @0x180012e3e writes 0;
   nonzero -> buffer id [buffer+0x58] @0x180012e32. Exe reads it ONCE (@0x1401aa79e,
   poolC/D cleanup match-check) -- a silent node yields a DEFINED 0 there.
   Exe alGetSourcei surface is CLOSED: {0x1009 x1, 0x1010 x6, 0x1016 x1, 0x1026 x2}
   (whole-text census, session964_exefull.txt); 0x1015 (QUEUED) never touched;
   0x100a (GAIN) write-only 17x via alSourcef. #437 citation unchanged (session962
   queue closure + session963 flag identity + session958 bind leg).
*/

/* session965 (dll side of fix #80; extends session963/964 dll-call blocks):
   Device-init NULL tolerance in OpenAL64.dll (exe base 0x140000000, dll base
   0x180000000). Exe audio_device_init 0x1401abbd0: alcOpenDevice(NULL) result
   stored [mgr] @0x1401abc7f untested; alcCreateContext([mgr],{0x20003,4,0})
   result stored [mgr+8] untested; alcMakeContextCurrent([mgr+8]) unchecked;
   alcGetIntegerv(dev,0x20003,&n@rsp+0x30,1) n pre-zeroed (r13d) but NEVER read.
   Dll entry points (export RVAs): alcOpenDevice 0x18001d430 (idx160),
   alcCreateContext 0x18001c730 (142), alcMakeContextCurrent 0x18001cda0 (159),
   alcGetIntegerv 0x18001e990 (151), alcDestroyContext 0x18001d120 (143),
   alcCloseDevice 0x18001de20 (141), alGenSources 0x180016050 (idx41),
   alGetError 0x18000b540 (idx62). NULL/failed-handle behavior per entry:
   - alcOpenDevice: no backend (global 0x18012b438==0 @0x18001d4b9) -> latch
     0xa004 (ALC_OUT_OF_MEMORY), return NULL (xor eax @0x18001dd95).
   - alcCreateContext: device lookup 0x1800263e0 miss -> out=0; NULL dev /
     type!=1 / flag-clear -> je 0x18001cc67; fail arm latches 0xa001
     (ALC_INVALID_DEVICE), refcount release null-guarded (test rdi @0x18001ccc4),
     returns NULL (xor eax @0x18001cd0c).
   - alcMakeContextCurrent: NULL ctx -> je 0x18001ce60 (0xffffffff); lookup
     miss (0x1800262f0 out=0 @0x180026398) -> latch 0xa002 (ALC_INVALID_CONTEXT),
     xor al (FALSE) @0x18001ce59; success returns TRUE @0x18001cee9.
   - alcGetIntegerv: delivers 0 ints + latches 0xa004 on bad handle/count;
     exe slot pre-zeroed so any (dead) readback is defined 0.
   - alGenSources: no current ctx (helper 0x1800237a0 -> NULL global
     0x18012b548) -> silent jmp 0x180016420, out ids untouched (exe gen'd
     sources stay 0 -> all later setters no-op match nothing).
   - alGetError: no ctx -> returns 0xa004 @0x18000b5d6 (exe flushes discard).
   - alcDestroyContext/alcCloseDevice: binary-search miss arms
     (je 0x18001d283 / jle 0x18001deb6); NULL handle = miss.
   Exe shutdown fn 0x1401abf80: makeCurrent(NULL) @0x1401ac0a0, destroy
   [mgr+8] @0x1401ac0aa, close [mgr] @0x1401ac0b3 -- all dll-safe.
   CONCLUSION for fix #80: downgrade from "no sound, no error (possible
   worst case)" to silent-no-audio only; NO crash possible on the NULL path.
   Optional exe-side early-out remains valid but low priority; #30/#43 top.
*/

/* session966 (dll side of the EFX/filter unchecked-id chain; extends
   session965 device-init block). Exe chain (all unchecked):
   audio_effect_slot_init 0x1401aba70: alGenEffects(1,&[slot+4]) @0x1401aba89
   -> alEffecti([slot+4],0x8001,[slot+8]) @0x1401abaa1; alGenAuxiliary-
   EffectSlots(1,&[slot+0]) @0x1401abab5 -> alAuxiliaryEffectSloti
   ([slot+0],1,[slot+4]) @0x1401abacc (tail-jmp flush @0x1401abadc).
   audio_effect_set_param_f 0x1401abaf0: alEffectf([slot+4],param,val)
   @0x1401abb12. audio_device_init 0x1401abbd0: alGenFilters(1,&[mgr+0x55c])
   @0x1401abebb -> alFilteri([mgr+0x55c],0x8001,1) @0x1401abed2 (NO flush
   between -- session255 stands). Per-frame: alFilterf([mgr+0x55c],2,v)
   @0x14028aeb1/@0x14028b017; rebinds alAuxiliaryEffectSloti([mgr+0x550/
   564/570],1,[mgr+0x554/568/574]) @0x14028aacb/@0x14028acff/@0x14028a858.
   Dll entry points (export RVAs) and id-0/no-ctx behavior:
   - alGenEffects 0x18000a780: ctx-get 0x1800237a0 NULL -> jmp 0x18000ab0e
     (epilogue ret, out unwritten; ctx test @0x18000a7b6).
   - alGenFilters 0x18000d660: ctx test @0x18000d696 -> jmp 0x18000d9f2.
   - alGenAuxiliaryEffectSlots 0x180004f10: ctx test @0x180004f46 ->
     jmp 0x1800053cc.
   - alEffecti 0x18000a460 / alEffectf 0x18000a1d0 / alFilteri 0x18000d390 /
     alFilterf 0x18000d100: id bitmap bound (id-1>>6 vs count): id-0 ->
     r8d=0xffffffff, rdx huge -> jae miss (@0x18000a4e6/@0x18000a25f/
     @0x18000d419/@0x18000d18f) -> latch 0xa001 via 0x18000b2c0, no deref.
   - alAuxiliaryEffectSloti 0x180004390: aux-id bound jae @0x180004441 ->
     0xa001 @0x18000498c; param1 effect-id-0 is LEGAL clear: je 0x18000484b
     @0x1800047ba -> install 0x180003190 @0x180004856 (r8==0 -> esi=0;
     [slot+0x10]==0 je detach 0x1800033b8; returns 0 @0x180003451).
   - Source-inner DIRECT_FILTER (0x180014630 arm @0x180015001): id-0 ->
     unity defaults [voice+0x98..]=1.0/1.0/5000.0 @0x180015041-5a;
     nonzero miss -> 0xa003 @0x18001501e, old coeffs kept.
   - Source-inner AUX_SEND (arm @0x180015289 via 0x20006 dispatch
     @0x1800150e7): filter-id-0 ([rbx+8]==0) -> defaults
     1.0/1.0/5000.0 @0x1800154bc-ca; nonzero miss -> 0xa003
     @0x180015464 BEFORE any send-slot write (slots [voice+0xb0]+idx*0x20
     untouched -- old send survives).
   Ctor-zero fact (CORRECTS session737 paraphrase): mgr ctor 0x1401bbdd0
   zeroes [mgr+0x550]=0 @0x1401bbefc, [+0x558]=0 @0x1401bbf03, [+0x564]=0
   @0x1401bbf09, [+0x56c]=0 @0x1401bbf10 (QWORD), [+0x574]=0 @0x1401bbf17
   (QWORD, also covers [+0x578]); [+0x55c] filter id has ZERO mentions in
   the ctor body and [+0x560] is written only by init @0x1401abea4. Mgr is
   a STACK object (lea rcx,[rbp-0x40] @0x14089c2a3 in WinMain 0x14089bf90;
   0xaf00 stack probe @0x14089bfa6; no memset found in the ctor window),
   so on a failed-context run [mgr+0x55c] holds prior stack contents --
   but every consumer above miss-rejects any garbage id, so the worst case
   is still defined silence. CONCLUSION: the EFX/filter half of a failed
   init inherits session965's downgrade; no new fix needed.
*/

/* session967 (nonzero/garbage effect-id path of alAuxiliaryEffectSloti
   param 1 + exe effect-id store census; extends session966 EFX block).
   Session966 traced only effect-id-0 into install helper 0x180003190.
   The nonzero path (alAuxiliaryEffectSloti 0x180004390, param dispatch
   ecx=esi-1 -> param1 arm @0x180004746):
   - id==0: je 0x1800047b4 (xor r8,r8 null effect ptr) -- never looked up.
   - id!=0: bitmap bound ((id-1)>>6 vs (end-begin)>>4, jae @0x180004795)
     and free-bit test (bt @0x1800047a4, jb @0x1800047a8) both fall to the
     SAME null-ptr arm 0x1800047b4; live id -> ptr = base+(bit<<7)
     @0x1800047aa-ae. Gate @0x1800047b7-ba/c0-c3: id==0 or ptr!=0 ->
     install @0x18000484b; the else reject (0xa003 @0x1800047d3) is
     unreachable -- ptr==0 after the tests implies id==0.
   Install helper 0x180003190 nonzero path:
   - same-id early-out: cmp esi,[slot+0x10] @0x1800031cc, je 0x1800033b8
     detach-copy tail (params refresh only, no mixer rebind).
   - effect-type lookup 0x180009f00(esi) @0x1800031d7: linear scan of
     static table 0x1800743d0..0x1800744d0 (16B entries {id,pad,fn-pair});
     entry0 id==0 getter pair 0x180068f40 -- id-0 is a REAL table entry,
     lookup(0) hits it (never the NULL arm); garbage nonzero id -> NULL
     -> return 0xa002 @0x180003203, slot untouched.
   - getter vcall [rax+8] @0x180003210; NULL object -> 0xa005 @0x1800032bd.
   - live: [slot+0x10]=id @0x18000333f, params [rdi+4..+0x6c] ->
     [rbx+0x14..+0x7c], [rbx+0x7c]=[rdi+0x6c], [rbx+0x80]=object
     @0x180003392; return 0 @0x180003451.
   Exe side (CORRECTS session966 ctor gloss): aba70 stores the REQUESTED
   type [slot+8]=edx @0x1401aba7a BEFORE alGenEffects @0x1401aba89, then
   alEffecti([slot+4],0x8001,[slot+8]) @0x1401abaa1 / alEffectf reads
   [slot+4] -- the type dword is the request, never a gen result.
   Mgr ctor covering stores (QWORD zeros): [mgr+0x550]=0 @0x1401bbefc
   covers effect-id dword +0x554; [mgr+0x564]=0 @0x1401bbf09 covers
   +0x568; [mgr+0x574]=0 @0x1401bbf17 own store (also covers +0x578).
   Exe store census over init 0x1401abbd0..0x1401abf65 + a9a0 + ab50:
   ZERO stores to [+0x554]/[+0x568]/[+0x574]; exactly one read each (the
   rebind Sloti calls @0x14028aacb/@0x14028acff/@0x14028a858). The three
   ids are written ONLY by dll gens (init via aba70 types: slot@+0x550
   type 1 @0x1401abe9a -> id +0x554; slot@+0x564 type 0xc @0x1401abedf ->
   id +0x568; slot@+0x570 via aba70 -> id +0x574 -- verify type arg at
   @0x1401abef5 window if a future worker needs it). Offset-collision
   hits elsewhere in the exe (+0x568 at 0x1401affe9 zero-sweep, +0x554/
   +0x568/+0x574 in unrelated structs) are NOT the audio mgr.
   Teardown: exe imports NO alDeleteEffects/alDeleteFilters/
   alDeleteAuxiliaryEffectSlots (pefile IAT census; alDeleteSources
   @0x140a97778 + alDeleteBuffers @0x140a977a0 present). Dll
   alDeleteEffects 0x180009f30: id-0 skipped @0x180009ff6, invalid id ->
   whole-call 0xa001 abort @0x18000a051 (transactional); phase2 null
   re-check @0x18000a129 makes double-delete safe -- cited for the fix
   spec, not a live bug (3 effects + 3 aux + 1 filter per run).
   Gate: validator regenerated mid-session @00:43:29Z (CONFLICTS
   daf6de5a... 382005B, REJECTED 6ceaddfe... 79371B); gated re-check:
   D-rows 378->379, oracle rows 0x14028ab50/0x14028ad80 still resolve,
   EFX rows 0x1401aba70/0x1401bbdd0 unchanged -- no drift.
   CONCLUSION: a garbage/zero effect id on any rebind is a defined no-op
   (old binding kept or clean detach); clearing-onto-a-bound-slot is
   unreachable from the exe. No new fix minted.
*/

/* session968 (dll side of the LAST unbottomed exe OpenAL imports:
   alListener3f/alListenerfv/alDistanceModel; extends sessions965-967).
   Exe (verbatim): alListener3f(0x1004 POSITION, xmm8,xmm6,xmm7) @0x140748470
   (regs copied to arg regs @0x140748461-467); alListenerfv(0x100f ORIENTATION,
   rbp+0x7d0) @0x140748482; orientation array [rbp+0x7d0..0x7e4] = at/up triples
   with x/z negated via xorps signmask [0x140bb6380] @0x14074840c/429/439/456.
   alDistanceModel(0xd003) @0x1405e7bb2 (owner c_scene::audio_scene_init_tail
   0x1405e7b20..0x1405e80c9) + @0x1405f5c9f (menu init tail 0x1405f5c40..).
   Dll entry points (export RVAs):
   - alListener3f 0x18000e920: ctx-get 0x1800237a0 NULL -> jmp epilogue
     0x18000eb5f (silent no-op). Param dispatch (param-0x1004): 0 POSITION
     -> 0x18000ea8e, 2 VELOCITY(0x1006) -> 0x18000e9b6, 0x100a GAIN arm in
     tail @0x18000ee19..28. Each arm _fdtest-gates ALL floats (IAT
     0x180072608 api-ms-win-crt-math _fdtest, jg reject) BEFORE stores:
     POSITION [ctx+0x250/254/258] @0x18000eadd-e0ee, VELOCITY
     [ctx+0x25c/260/264] @0x18000e9f9-a0a, GAIN [ctx+0x280] @0x18000ee28.
     Unknown param -> 0xa002 'Invalid listener 3-float property'
     @0x180075518; rejects latch 0xa003 (position @0x1800754d8 / velocity
     @0x1800754f8 / gain @0x180075470) -- transactional, old values kept.
   - alListenerfv 0x18000ef30: values==NULL -> locked arm. Fast paths
     (ctx get inside callee): 0x1004/0x1006 read [vals+0/+4/+8] elementwise
     @0x18000ef7c-86 -> call alListener3f @0x18000ef8a (3-float _fdtest
     re-applies); 0x100a GAIN -> alListenerf 0x18000ece0 @0x18000ef6e.
     Locked arm @0x18000ef94: no-ctx -> silent jmp 0x18000f1af BEFORE any
     latch; NULL values -> 0xa003 'NULL pointer' @0x1800741a8; unknown ->
     0xa002 @0x180075568. ORIENTATION (0x100f): 6x _fdtest @0x18000f05b/
     080/0a5/0c4/0e3/102 (jg -> 0x18000f1bd), reads [vals+0..+0x14] in
     order, stores int copies [ctx+0x268..0x27c] @0x18000f113..140 ONLY
     after all 6 pass; reject -> 0xa003 'Listener orientation out of
     range' @0x180075540.
   - alDistanceModel 0x18001add0: no-ctx -> silent jmp 0x18001aec2.
     (model-0xd001)<=5 OR model==0 -> store [ctx+0xec] @0x18001ae49;
     other -> latch 0xa003 'Distance model 0x%04x out of range'
     @0x1800769b0, field untouched.
   CONCLUSION: the listener/distance surface is defined behavior on every
   input the exe can produce (finite normalized triples in-window; NaN/inf
   rejected transactionally; no-ctx silent). No new fix minted; #112
   dirty-check premise unchanged. Gate: CONFLICTS daf6de5a... 382005B /
   REJECTED 6ceaddfe... 79371B @mtime 2026-12-11T00:43:29Z byte-identical
   to session967 re-baseline (asserted in session968.py; no re-count run).
*/

/* session969 (2026-12-11): dll transport/vector/delete surface closed
   (alSourcePlayv 0x180018520 / alSourceStopv 0x1800193d0 / alSource3f
   0x180017ba0 / alDeleteBuffers 0x180007f80 + helpers 0x180010e60 /
   0x1800134b0; exe IAT census re-run raw). Method: session969.py
   (TOTAL FAILS=0, 48 PASS). Gate: CONFLICTS daf6de5a... 382005B /
   REJECTED 6ceaddfe... 79371B @mtime 2026-12-11T00:43:29Z byte-identical
   to session967 re-baseline (asserted in session969.py; no re-count).

   Shared v-body head (Playv/Stopv): ctx-get 0x1800237a0 NULL -> jmp epilogue
   (silent, [ctx+0x28] lock never taken); n<0 -> 0xa003 'Playing/Stopping %d
   sources' (@0x180075fb0/0x180075fe0); n==0 -> refcount-release epilogue only;
   resolution walk under [ctx+0x28] lock (@0x180018614/@0x1800194b7); ANY miss
   -> null staging slot + single 0xa001 'Invalid source ID %u' @0x180075f98 +
   ABORT (atomic: all-valid or nothing; earlier valid ids untouched).
   Wrappers: alSourcePlay @0x1800184f0 / alSourceStop @0x1800193a0 are
   ecx=1 thins into the v-bodies (@0x18001850b/@0x1800193bb).

   Playv flag dispatch: byte [mgr+0x240+4] (r13=[ctx+0x240], test @0x180018725):
   !=0 -> static arm @0x1800187e7 (free-slot pre-count over [ctx+0x190..0x198]
   stride 0xbb40, free=[v+0xc]==0&&[v+8]==0; grow via magic-div 0x2bbfbe60626f6c59
   when needed>free (jbe @0x180018838 skips); per-voice helper 0x180010e60);
   ==0 -> immediate arm @0x180018732: [v+0xd0]=0,[v+0xc8]=0,state=0x1014
   @0x180018753/75a/761, bracketed by backend vcalls 0x38/0x40.
   Helper 0x180010e60 (.pdata ..0x180010fb9): [v+0xe0] queue-head walk;
   headless -> PLAYING(0x1012) reaped to 0x1014 @0x180010ec1 + offsets zeroed;
   validator 0x180011e10 miss + PLAYING -> 0x1014 @0x180010f44; PAUSED(0x1011)
   -> PLAYING store @0x180010f79 + event 0x1800134b0; PLAYING -> quarantine
   [voice+0x2c8/2d0]=0,[voice+0xc]=2 @0x180010f8c-a5.

   Stopv tail per voice: revalidate [v+0xec] idx bound + [v+0xf0]==voice[+8]
   @0x180019616-636; fail -> [v+0xec]=-1 @0x18001963f, PLAYING->0x1014 reap
   @0x180019658; found -> [voice+0x2c8/2d0]=0,[voice+8]=0, cmpxchg generation
   word 1->2 @0x18001966e-697; state PAUSED(0x1011)/STOPPED(0x1014) skip store,
   else -> 0x1014 + event helper @0x1800196bf/6da; unconditional [v+0xd0/c8]=0
   @0x1800196df/e6. Event helper 0x1800134b0 (.pdata ..0x1800134d3):
   [ctx+0x1d0] bit0 clear -> plain ret @0x18001353f (no alloc/log common path).

   alSource3f @0x180017ba0 (.pdata ..0x180017d78): no-ctx @0x180017bf5 silent
   (locks [ctx+0x108] @0x180017c09 + [ctx+0x28] @0x180017c27 untaken, released
   reverse @0x180017ce6/cf2); arglist packing {xmm7(arg2), xmm6(arg3),
   stack-arg(arg4)} @0x180017c7f/85/8b -> setf-inner 0x180013550 @0x180017cc7;
   id-miss (incl. negative id) -> 0xa001 only (no 0xa003 arm in 3f).

   alDeleteBuffers @0x180007f80 (.pdata ..0x180008276): no-ctx silent
   @0x180007fbc; n<0 -> 0xa003 'Deleting %d buffers' @0x180073c50; n==0 ->
   refcount only; PRE-PASS: id==0 skipped silently @0x180008050; invalid ->
   0xa001 'Invalid buffer ID %u' @0x180073c18 + ABORT whole call; in-use
   [buf+0x54]!=0 -> 0xa004 'Deleting in-use buffer %u' @0x180073c30 + ABORT
   (later valid ids stay allocated; exactly one latch per code). FREE PASS:
   free([buf+0]) via 0x180069750 @0x1800081c6, zero [buf+0/+8/+0x10], bts
   free-bit @0x1800081ee; second walk skips dead ids (@0x18000815b) =
   double-delete no-op.

   Exe IAT census (FF15 raw scan, session969.py): alSourcePlay=4
   (@0x1401a9af8/a9e1c/aaed9/aba04), alSourceStop=19, alSource3f=6,
   alDeleteBuffers=7. Consequences for #437: converting USED-tail deleted-id
   to id-0 changes DeleteBuffers leg from silent no-op to silent no-op
   (pre-pass skips id0) -- queue-leg rows (sessions959-961) unchanged.
   No fix minted; #437 citation gains this session's delete-leg row. */

/* session970: dll-side alBufferData/alGenBuffers acceptance closure.
   Wrapper 0x180007000 copies caller 5th arg (freq) [rsp+0x70] -> [rsp+0x20]
   and hardcodes flags [rsp+0x28]=0. Inner 0x1800070a0 reads: size r15d (r9d),
   format edi, data r12, id r14d; ctx [rsp+0x50]; freq [rsp+0xb0]
   (caller [rsp+0x28] after 3 pushes+sub 0x70), flags [rsp+0xb8].
   Gates: size signed<0 -> 0xa003 Negative storage size @0x180073c68;
   freq signed<1 -> 0xa003 Invalid sample rate @0x180073c88;
   flags !=0 bits -> 0xa003 Invalid storage flags @0x180073ca0 /
   bit2-set -> 0xa003 Declaring persistently mapped @0x180073cc0 (trivial pass);
   format table 46 x 8B @0x180073a70: 0x1101->{chan0,bits1}, 0x1103->{chan1,bits1}.
   Helper 0x180006660 (.pdata ..0x18000669c): [buf+0x54]!=0 -> 0xa004
   Modifying storage for in-use buffer @0x1800738d8; size % frame_bytes !=0 ->
   0xa003 Data size %d is not a multiple of frame size @0x1800739b0.
   Frame bytes = chan_count(chansel) * sample_bytes(bitdepth); for the exe
   tuples frame = 2 (mono) / 4 (stereo), so gate passes trivially.
   alGenBuffers 0x180008420 (.pdata ..0x18000877d): no-ctx -> silent epilogue,
   out array NEVER written; n<0 -> 0xa003 Generating %d buffers @0x180073be0;
   n==0 -> refcount epilogue; alloc failure -> 0xa005 Failed to allocate
   %d buffer%s @0x180073bf8, out array untouched; n==1 fast path writes one id
   from pool-next [rax+0x58]. Exe gen-fail leaves [obj+0]=0 by birth-zero. */

/* session971: dll source-setter surface (alSourcef/alSourcei/alSource3i wrappers +
   float/int inner setters). Wrappers share: ctx-anchor @call 0x1800237a0 NULL ->
   jmp epilogue silent BEFORE locks; [ctx+0x108] lock @call 0x18006b56f + [ctx+0x28]
   lock, lookup (id-1 shr6 / bt / imul 0xf8), miss -> ONE 0xa001 'Invalid source ID %u'
   @0x180075f98 (no deref, no 0xa003); hit builds a 16B range obj {&vals[0], &vals[0]+4}
   (alSourcef: val spill [rax+0x18] xmm2 @0x18001a133 -> float setter 0x180013550;
   alSourcei: r8d spill -> int setter 0x180014630; alSource3i: {r8d,r9d,stack5} ->
   int setter, begin=&[rsp+0x70] end=&[rsp+0x7c]); unlock reverse + refcount xadd.
   Float setter 0x180013550 (.pdata ..0x18001418a): head cmp 0x1001 (OFFSET-ish [cell+0x14],
   [0,360.0] @0x180076188 both jb -> 0xa003) / cmp 0x202 (CONE-rel?) -> via float-setter
   cvtt-trunc to int; else 0xa002 'Invalid source float property 0x%04x' @0x180075df0.
   Jump table byte @0x180014158 / idx @0x18001410c (lea eax,[r8-0x1002] cmp 0x31):
   0x1002 REF->[cell+0x18? @0x1800136ed bounded 360], 0x1003 PITCH->[cell+0] @0x180013686
   sign-only comiss (NaN->CF jb reject @0x1800140dc, +inf stores), 0x1004 POS3f->pos,
   0x1005 VEL3f, 0x1006 CONEv, 0x100a GAIN->[cell+4] @0x18001373d sign-only,
   0x100d MIN->[cell+0xc], 0x100e MAX->[cell+0x10] (both sign-only; exe never writes),
   0x100f CONEANG [0,360], 0x1015/0x1016->[int cvtt] @0x180013e14, 0x1020->[cell+0x1c],
   0x1021->[cell+0x24], 0x1022->[cell+8] [0,1.0] @0x1800731d0, 0x1023->[cell+0x20],
   0x1024/25/26 BITRATE->[v+0xd0]/[v+0xc8] + playing hook @0x180013923, 0x1030->[cell+0x94]
   _fdtest, 0x1031 divert. Read-only 0x1201/0x1203 -> 0xa004. Range reject tail
   0xa003 'Value out of range' @0x180075d98 (cell unchanged). _fdtest (IAT 0x180072608)
   only in vector/_fdtest arms (18x); single-float arms sign-comiss only.
   Int setter 0x180014630 (.pdata ..0x180015834): head cmp 0x1003 / cmp 0x1001 / cmp 0x202
   RELATIVE->[cell+0x64] bool (val<=1 else 0xa003, count 1/6 else 0xa002);
   jump byte @0x1800157e8 / idx @0x1800157c4 (lea eax,[r8-0x1004] cmp 0x2f):
   0x1004/05/06 POS3i->[cell+0x28/2c/30 or cvtdq->float setter], 0x1007 LOOP->[voice+0x65]
   @0x180014794 (val<=1; playing/paused copies queue head [v+0x2d0]), 0x1009 BUFFER->@
   0x18001485b (id0 -> detached silent node [v+0xd4]=0x1030/[v+0xe0]=0; id!=0 lookup
   0x180013410 miss -> 0xa003 'Invalid buffer ID %u' @0x180073c18 target KEPT; flags
   [buf+0x48]==0||bit2 -> 0xa004 'Setting non-persistently mapped buffer %u' @0x180075e18;
   PLAYING/PAUSED -> 0xa004 'Setting buffer on playing or paused source %u' @0x180075e48;
   validator-miss+PLAYING reap [v+0xd8]=0x1014; detached build allocs node, +0x54 ref++),
   0x1010 STATE-readonly -> 0xa004, 0x1024/25/26 OFFSET->[v+0xd0]/[v+0xc8] (val<0 -> 0xa003,
   playing hook), 0x20005 DIRECT_FILTER-> cell+0x98 defaults (filter lookup 0x180013460,
   miss -> 0xa003 'Invalid filter ID %u' @0x180075258, cell KEPT; 0 -> unity 1.0/1.0/5000/1.0/250),
   0x20006 AUX_SEND_FILTER subtable @0x180015818: case0 @0x180015289 (aux lookup,
   send-index jb -> 0xa003 'Invalid send %u' @0x180075e90, filter defaults/copied,
   gainhdr arglist[2]->[send+0x18] @0x180015504 NO bound check; cases 4/5/6 -> byte stores
   [voice+0x78/79/7a], cases 1-3 -> cvtdq2ps->float setter @0x180015655 forward).
   Invalid tail 0xa002 'Invalid source integer property 0x%04x' @0x180075ea0.
   Exe census (session971.py over session964_exefull.txt): alSourcef 29 = GAIN 17 / PITCH 5 /
   0x1020x2 / 0x1021x2 / 0x1023x2 / None 1 (merged-epilogue @0x1401ab9e0, session462);
   alSourcei 36 = BUFFER 14 / LOOPING 7 / RELATIVE 5 / DIRECT 8 / OFFSET 2;
   alSource3i 8 = AUX_SEND 8 (all send index 0). Never written: 0x100d/0x100e/0x1008/0x100b/
   0x1010-write/0x1011-14/0x1015/0x1017-1f/0x1030-33/0x1201/0x1203 as param immediates. */

/* session972: dll alDeleteSources 0x180015e60 (.pdata ..0x18001604a) + helper
   0x180010080 (.pdata ..0x180010244) + teardown helper 0x18000ffb0 (unwind-split
   ffb0..ffc9/ffc9..10007/10007..10075). Wrapper: ctx-get 0x1800237a0 @0x180015e88
   NULL -> jmp epilogue @0x18001601d silent BEFORE locks; n=movsxd ecx; n<0 ->
   0xa003 'Deleting %d sources' @0x180075f80 via 0x18000b2c0 @0x180015eb3 (array
   never deref); ONE lock [ctx+0x28] @0x180015ef7 (call 0x18006b56f). Walk over
   [begin..begin+4n): ctx tables [ctx+8] (bitmap words) / [ctx+0x10] (end);
   per id: (id-1) shr6 word idx, and 3f bit; cmp bound jae / bt free-bit jb /
   cell ptr imul 0xf8 add [word+8] je-null -- ANY miss (incl id0: 0-1=0xffffffff
   -> shr6 huge -> jae, NO id0 test) -> ONE 0xa001 'Invalid source ID %u'
   @0x180075f98 @0x180015f88, unlock + return, NOTHING freed (transactional,
   2 latch sites total). n==0: lea end==begin je @0x180015fcd -> helper no-op.
   All-valid: call helper 0x180010080 @0x180015fdd under lock (rcx=&[rsp+0x28]
   dummy saved [rsp+8], rdx=ids begin, r8=ids end, r9=&ctxslot where
   [rdi]=ctx). Helper per id: reloads [ctx+8]/[+0x10]; miss (bound/free-bit/
   null-cell) -> skip-next @0x180010212 (no latch -- double-delete safe at this
   layer); gen=[cell+0xf0] (ebp-1 word/bit for free); state=[cell+0xd8];
   if (state-0x1012)<=1 (PLAYING/PAUSED): backend=[ [ctx+0x240]+0x6af0 ] vlc
   [rax+0x38] lock @0x180010151 .. voice=[ctx+0x190]+idx*0xbb40 (idx via magic
   imul 0x2bbfbe60626f6c59 sar13); validate [voice+8]==[cell+0xf0] else
   [cell+0xec]=-1 @0x1800101dd; hit: [voice+0x2c8]=[voice+0x2d0]=0,
   [voice+8]=0, lock cmpxchg [voice+0xc]<-2 @0x1800101cb (cmovne keep),
   [rax+0x40] unlock @0x1800101ed. Then ffb0(cell): drain queue head
   [cell+0xe0] nodes {+0 next, +0x10 buf}: buf!=NULL -> lock xadd [buf+0x54]-1
   @0x18000ffee, free node 0x180069750; [cell+0xe0]=0; sends [cell+0xb0..+0xb8]
   stride 0x20: obj=[slot] !=NULL -> lock xadd [obj+0x8c]-1 @0x180010030,
   [slot]=0; free array, [+0xb0/+0xb8/+0xc0]=0. Free pass: bts bitmap
   @0x180010206, dec [ctx+0x20] @0x18001020e. Empty range je @0x180010229;
   tail stores rdi(ctx) to *[rsp+0x70]saved-rcx @0x180010224.
   Siblings: alDeleteFilters 0x18000ce60 id0 SKIPS (test r9d @0x18000cf23
   je next); alDeleteAuxiliaryEffectSlots 0x180004c20 n<=0 early refcount-out
   (jg @0x180004c85), walk NO id0 skip, in-use [slotobj+0x8c]!=0 -> 0xa004
   'Deleting in-use effect slot %u' @0x180072f20 abort phase1, miss -> 0xa001
   'Invalid effect slot ID %u' @0x180072f00. Exe teardown 0x1401abf80: 31x
   alDeleteSources(1,&slot)+alGetError flush (24 @[mgr+0x18] stride 0x28,
   1 @+0x3e0, 2 @+0x428, 4 @+0x480), ids NEVER nulled -- failed-gen
   (id0) or double-shutdown deletes are wrapper aborts (silent no-op). */

/* session973: dll alGetSourcei wrapper + inner no-write tails + exe prefill contract.
   Wrapper 0x180017300 (.pdata ..0x180017460), ONE lock [ctx+0x28] @0x180017340
   (setters take [ctx+0x108]+[ctx+0x28], session971 -- getter is the cheap half).
   No-ctx (anchor 0x1800237a0 NULL @0x18001732b) -> jmp 0x180017439 epilogue,
   out slot untouched, NO latch (silent). Lookup (id-1 shr6/and3f over
   [ctx+8]/[ctx+0x10], bound jae @0x18001737f / free-bit jb @0x180017392 /
   cell imul 0xf8 + null je @0x1800173a2) -> miss arm @0x1800173ea: ONE 0xa001
   'Invalid source ID %u' @0x180075f98 (r9d=esi), unlock, ret -- out written
   NOWHERE (id0 computes 0xffffffff -> jae; garbage/deleted likewise).
   Valid id + out==NULL -> 0xa003 'NULL pointer' @0x1800741a8 @0x1800173a9,
   jmp unlock 0x1800173ff, no deref. Hit: range {[rsp+0x30]=out,
   [rsp+0x38]=out+4} @0x1800173bc-c5 (movaps copy), inner call
   0x180012cd0 @0x1800173e3 (rcx=cell r10, rdx=ctx, r8d=param r14d, r9=&range).
   Exactly 2 latch sites in wrapper (a003 NULL + a001 miss). Void return
   (eax never set as result; epilogue @0x180017439..ret).
   Inner 0x180012cd0 (.pdata ..0x180013408) jump table (byte @0x1800133d8 /
   dword @0x1800133ac, pefile-decoded session973): 0x1009->0x180012df6,
   0x1010->0x180012e49, 0x1015->0x180012e9e, 0x1016->0x180012ee6,
   0x1026->0x1800131f6. NO-WRITE tails (caller prefill survives): count!=1&&!=6
   -> shared latch block 0x180012dc1 (0xa002 'Property 0x%04x expects %d
   value(s), got %zu' @0x180075d68, [rsp+0x28]=count spill only) -> xor al,
   jmp 0x180013392; invalid param @0x18001326c -> 0xa002 'Invalid source
   integer property 0x%04x' @0x180075ea0, no store; 0x1026 validator
   0x180011e80 fail je 0x18001323e -> tail, no store. WRITERS (overwrite):
   STATE [voice+0xd8] @0x180012e96 (+lazy reap 0x1014 @0x180012e84, session964);
   BUFFER buf-id @0x180012e36 or defined 0 @0x180012e41 (session964);
   PROCESSED gate-fail ([voice+0x65]!=0 or [voice+0xd4]!=0x1029) writes 0
   @0x180012f70; 0x1026 success cvttsd2si @0x180013249 (session960).
   Exe contract (10 sites, all prefill 0 -- session973.py): poolA
   [rsp+0x70]=r15d @0x1401ac1fa (r15d=0 xor @0x1401ac143); poolB imm0
   @0x1401a9f50; poolC/D [rbp+0x67]=r13d @0x1401ab4d5/@0x1401ab545 (r13d=0 xor
   @0x1401aa65c chain; @0x1401aa533 QWORD load re-xored @0x1401aa59f);
   dead poll [rsp+0x68]=ebp @0x14028c309 (ebp=0 xor @0x14028c226, dead read
   session964/#130); dedxx imm0 @0x1402deda8; BUFFER [rsp+0x30]=r13d
   @0x1401aa794; drain [rsp+0x38]=r13d @0x1401aaf9f + refill
   [rsp+0x34]=r13d @0x1401aaf7c (r13d=0 xor @0x1401aaf36); resume
   [rsp+0xe0]=r12d @0x1402896b1 (r12d=0 xor @0x14028961e). Consequence: every
   no-ctx/id-miss/count-fail read is DEFINED 0 -- STATE 0!=0x1012 detach arm,
   PROCESSED 0 drain-skip, 0x1026 +0 resume offset; never stack garbage. */

/* session975: session974-(b) ring/enum/flag closure (delegated audit).
   Voice hash (mgr+0x520 = poolC[0x420]+0x100): inserter = aa200 via
   computed base add rdi,0x100 @0x1401aa29b (lea+0x520 census audio=0,
   lea+0x408 audio=1 @0x1401bd170 non-insert). aa200: grow 8e2260
   @aa2bf, count++ [rdi+0x10] @aa2cd, div r8d @aa2d9, bucket publish
   eca40 @aa2f8. Ctor zero @0x1401bbedb {[rbx+0x100],[rbx+0x108]=0,
   [rbx+0x110]=0} (rbx=mgr+0x420). Consumer aa310: count [rcx+0x110]
   test @aa360 je @aa36a skip BEFORE div @aa38d -- empty hash safe.
   PoolB ring (mgr+0x408 = poolB[0x3d8]+0x30): ctor zero lea [rbx+0x30]
   @bbe58 {[rax]=0 @be63,[rax+8]=0 @be66,[rax+0x10]=0 @be6a}; dtor lea
   [rbx+0x30] @bfab -> clear 8d8fc0 @bfaf. Consumer a9c40: cmp count
   [rsi+0x40] @ce9 jbe tail @cec; div [rsi+0x38] @d17 INSIDE loop
   (count!=0 only) -- empty poolB cannot #DE. Inserter search stays
   negative (session27/800 stand; computed-base memcpy NOT excluded).
   +0x35c (game state next-idx): imm writers =4 @85183e (rsi=rcx),
   =3 @860273 (r13=game, id check @860263-271); mediator 84e2b0:
   [35c]==[358] early-ret @2d3-d9, div (base+[35c])%[340] @336,
   [358]=[35c] @36d -- consumer only. Whole-text [reg+0x35c] mov
   census n=31 (rest other structs/floats; session975_census.txt).
   +0x131 (positional dist-scale): sole store [r13+0x1451] @5ec1ce;
   CORRECTION of session657 gloss: fallback path xor eax @5ec1c5
   FEEDS the load movzx [rax+0x274] @5ec1c7 (absolute 0x274 AV on
   void chain) -- guards @1aa/@1af/@1c0 converge there, live path
   jne @1c3 loads valid obj. Companion +0x130 copy [rcx+0x1450]
   @7467b9 src [rcx+0x4930] @7467b2; embed +0x1320 @7467c2 same-fn.
   Voice create: aa200 alloc 0x70 @aa225/[+0x50]=15000 @aa267/holder
   0x10 @aa27d; ac6a0 sole caller @ac73b (lea [r14+0x420] @ac731,
   unlock @ac727 BEFORE create); ac6a0 callers =2 mega sites;
   [player+0x78] eca40 @85f166/@601ed; upload carrier r14=[rbp-0x68]
   @86000b. */

/* session976 (2026-12-11): Lua setAudioMood -> type-0xaf event -> mega receiver chain pin.
   Handler 0x1405a6790: argcount gate ==2 @0x1405a6843; arg1->r15d player @6880 (WORD cmp
   + 0xffff wildcard @6912-920); arg2->r13 @68b3 UNCLAMPED [ev+0x10]=r13d @694a; type
   [ev+8]=0xaf @6933; ring publish @698e. Dispatch mega 0x14085f6a0: pop @85f7db, type
   [rax+8] dec/bound 0xc3 @85f7ea-7f2, jump table RVA 0x8682bc @85f802 (idx174 -> 0x86063c,
   pefile-verified). Receiver @6063c: unsigned clamp [ev+0x10] to [0,4] in place via
   0x1408f6920 @60646; mgr=[game+0x138a0] @6064b; [mgr+0xa0]=clamped @60657; [mgr+0x84]=edi
   @60664 with edi==0 here (xor @85f755 pre-loop only; loop-back @85f99f -> 85f7ad skips it,
   but no case leaves edi!=0 into the 0xaf arm). Mood 0 passes clamp -> [mgr+0xa0]=0 ->
   0x140289280 -> playlist_id 5 (fix #24 site). */

/* session977 (2026-12-11): #438 twin-chain live proof -- ebd20 dist-scale chains.
   Sole caller owner(0x1407462cb) = 0x1407425a0, rcx=rbx=[r15] @0x14074625b.
   Chain A (guarded): rax=[r13+0xbb9f8] @0x1405ec0c1; test rax je 0x1405ec1ed
   @0x1405ec0d5-d8; [rax]!=4 jne 1ed @0x1405ec0de-e1; [rax+0x90]==0 je 1ed
   @0x1405ec0f1; [[rax+0x90]]==0 je 1ed @0x1405ec0fd. Live only: vcall [rax+0x130]
   @0x1405ec124, stores [r13+0xbba90/a98/aa0] @0x1405ec14a/153/15c.
   Chain B (twin): rcx=[r13+0xbb9f8] @0x1405ec165; live: [rdx+0x28c] ->
   [r13+0xbbaa8] @0x1405ec18a-190 then jmp 1ac; fallthrough block:
   mov eax,ds:0x28c @0x1405ec199 -> [r13+0xbbaa8] @0x1405ec1a0 (absolute read twin).
   +0x131: xor eax @0x1405ec1c5 -> movzx [rax+0x274] @0x1405ec1c7 ->
   [r13+0x1451] @0x1405ec1ce. Body extents: ebd20 .pdata ..0x1405ef214,
   +0x1451 refs==1 (store), +0x1450 refs==0 in body. Root writers (4 QWORD
   stores whole-text): @0x1405e759c owner 0x1405e6940, @0x1405e7b6c owner
   0x1405e7b20, @0x1405f284b owner 0x1405f2778, @0x1405f2cd2 owner 0x1405f2950.
   Companion +0x130 copy @0x1407467b9 owner 7425a0 (ebd20 caller fn). */

/* session978 (2026-12-11): #24/#28ii patch-safety stress-test (PROGRESS-D session978).
   #24 (0x1402895e0, .pdata ..0x1402897a7): insert AFTER byte[chan+0x54]=1 @0x14028964c,
   BEFORE [mgr+0x5c]=0 @0x140289650. For playlist_id>=4: rcx=&[mgr+0x50]; call 0x1408d8cf0
   (dec refcount @8d8d0a; free 0x58 chan @8d8d47 + 0x10 holder only at refcount 0; *field=0
   @8d8d59); jmp epilogue @0x14028977f. Slot ref from link 0x1408d8b90 @0x1401ab908 ->
   tail 0x1408ecb20 inc [holder+8] @8ecb9d keeps the fading chan alive; aa310 state-2
   a9fd0 @0x1401ab3dc frees at fade completion. Supersedes line826 'after @289650' gloss.
   #28ii (0x1401ab5e0, ..0x1401aba4d; sole caller 0x1401ac4f0 @ac61d, eax ignored):
   loader 0x14093c5c0 exits xor al,al @93c691 (fail) / mov al,1 @93c6e3 (ok); caller
   discards it (nop @ab714). History count++ @ab7e3 precedes unsafe div [rcx+0x28]
   @ab833. Session974 'jump to @ab919' UNSAFE: rdi set only @ab89c (inside skipped
   block), tail reads ecx=[rdi] @ab921. Correct: test al right after @ab70f; on fail,
   release the birth-0 holder chan (8d8c30 alloc 0x10 refcount 0 @8d8c5c, 0x58 chan)
   and ret; ac4f0 pre-zeroes *out @ac584 so its rax=r14 return is a clean NULL holder.
   2895e0 consumes that rax as holder ptr @289765 -> assign 8d8b90 @28976c (NULL leg =
   plain release). */

/* session979 (2026-12-11): #28ii empty-vec arm closure (PROGRESS-D session979).
   Loader return contract: 0x14093c5c0 returns al=1 @0x14093c6e3 even when
   0x14094d260 plain-rets (no audio_tile @0x140b50300) or 0x1409596f0 finds
   zero tile children (epilogue @0x140959b90, grow 0x1408e1930 @0x14095983c
   never called, cap [vec+0x8] stays 0). Ctor zeroes [chan+0x28]=0 @0x1401ab64c
   (rcx=chan+0x20); ab5e0 body has zero [reg+0x28] stores -- sole writer is
   grow 0x1408e1930 [hdr+8]=esi (session270 line506). Empty-vec => modulo 0 =>
   unconditional div [rcx+0x28] @0x1401ab833 #DEs when byte_offset!=0 (skip-loop
   jbe @0x1401ab77f flows into history-append). Session978 al-test bail covers
   only load-FAILURE; correct #28ii guard also tests [chan+0x30]==0 /
   [chan+0x28]==0 after @0x1401ab70f, releases birth-0 holder, exits via
   @0x1401aba26 BEFORE history-append @0x1401ab7b5 and slot-link @0x1401ab908.
   Why pre-link: aa310 streaming tail @0x1401ab134 (ecx=[chan+0x30]) divides by
   ecx @0x1401ab143 and by [chan+0x28] @0x1401ab16b/@0x1401ab1c9 with no count
   gate -- a linked empty channel #DEs on first update tick. Release is safe:
   a9fd0 -> 0x1408d4d90(chan+0x20) @0x1401aa029, destroy count-gated jbe
   @0x1408d4dae. Strings: tiles @0x140ba4b20, tile @0x140b93d84,
   file_name @0x140b5dbd8, data_size @0x140b52988, audio_tile @0x140b50300. */

/* session980 (2026-12-11): #24 null-holder + playlist_id census closure (PROGRESS-D session980).
   2895e0 insertion window @28964c..289650 is reached via TWO entries: holder-present
   (fade byte[chan+0x54]=1 @28964c) and holder-null (rax=[mgr+0x50] test @289633,
   je 289650 @289636 skips fade). At the window r15d=playlist_id (movsxd @289607),
   rbp=mgr, r12d=0. Release callee 8d8cf0 is NULL-safe: rax=[rcx] @8d8d02 / test
   @8d8d05 / je ret @8d8d08 fires BEFORE dec [rax+8] @8d8d0a, so the #24 guard on a
   boot-time NULL [mgr+0x50] (mood=0 first call, nothing playing) is a no-op release,
   never a fault. Playlist_id space (289280 mood switch): mood0 je @289307 -> 289542
   r8d=5; mood1 -> 289530 r8d=0; mood2 -> 2894b5 r8d=1; mood3 -> 2893f0 r8d=2;
   mood4 fallthrough -> r8d=3 @2893a8; mood>4 default jne @28932b -> 289542 r8d=5.
   2895e0 direct callers == 3 whole-text (@2893b9/@28947e/@289560, all imm r8d);
   sole r8d=5 store @28954a. Hence r15d>=4 <=> id5 'none' sentinel, exhaustive. Tail
   after shared call @289560: [mgr+0x88..]->[mgr+0x68..] copy @289565-583 + [mgr+0x80]=
   [mgr+0xa0]. Theme strings re-verified pefile: file_name @0x140b5dbd8,
   data_size @0x140b52988, tile @0x140b93d84, tiles @0x140ba4b20,
   audio_tile @0x140b50300 (all exact). */

/* session981 (2026-12-11): #24/#28ii implementation pins (PROGRESS-D session981).
   #24 (2895e0): rbp=mgr @28960d (never rewritten before @289650), r15d=playlist_id
   @289607; 8d8cf0 takes rcx=&field (slot+0x18 @bc3ad). [mgr+0x5c] is elapsed timer:
   reset 0 (r12d) @28961e/@289650, inc @289292, zero @2892f1, consumed vs
   0x78/0x258 thresholds @28937e/@28943e/@2894b7 -- #24 jmp-epilogue must store
   [rbp+0x5c]=0 first. #28ii (ab5e0): loader al @ab70f dead by @ab75d; chan=[[rsi]]
   (rsi=[rbp+0x80] @ab617); bail = test al/[chan+0x30] immediately after @ab70f,
   lea rcx,[rsi] call 8d8cf0 (birth-0 holder @8d8c5c, 0x58 chan @ab61e), free
   [rbp-0x30]+[rbp-0x50] strings, ret via @aba26 before history-append @ab7b5. */

/* session982 (2026-12-11): #24 closed ledger + #28ii *out ownership (PROGRESS-D session982).
   2895e0: playing_id [mgr+0x4c]=r15d @28961a, [mgr+0x60]=0 @289621, byte[mgr+0x58]=1
   @28962b all precede insertion point @28964c; skipped @289650..28977a holds no
   [rbp+0x4c]/[rbp+0x60] store -- session981 [+0x5c]=0 is the only state addition.
   Caller 289280 post-call copy @289565-583 ([mgr+0x88..]->[mgr+0x68..], [mgr+0x80]=
   [mgr+0xa0]) runs after ret, unaffected by the jmp-epilogue.
   ac4f0 (0x1401ac4f0): r14=out @ac511, *r14=0 @ac584, call ab5e0 @ac61d, ret rax=r14
   @ac66f; post-call tail @ac622..ac68d never derefs/frees *r14 (ticket re-acquire
   @ac630 + [rsi] temp free @ac666 only) -- holder published by *r14 writes inside
   ab5e0; ticket released @ac577 pre-call, so #28ii bail is ticket-free like the
   straight-line path. */

/* ---- session983: #28ii bail lifecycle (extends session981 block) ----
 * Holder refcount at bail == 1, not 0: 8d8c30 birth-0 [rax+8]=0 @8d8c5c,
 * then tail-jmp 8ecb20 stores holder into [rcx] and INCs [rbx+8] @8ecb9d.
 * Bail release 8d8cf0(&[rsi]): dec 1->0, frees chan 0x58 (vec legs
 * 8d4d90/8d8e40 count-gated @8d4dab/@8d8e56, empty-tail [rbx+0xc]=0
 * @8d4dfc/@8d8eb5) + holder 0x10, nulls *rsi. Sole-owner exact free;
 * slot INC (refcount 2) happens only post-div @ab908 via 8d8b90->8ecb20.
 * String ledger corrections vs sessions979/981: [rbp-0x50] is freed by the
 * loader 93c5c0 on BOTH exits (fail @93c680-68d / ok @93c6d2-df, rdi arg)
 * -- bail must NOT free it (double-free). [rbp-0x30] free @ab715-71e
 * required when bail precedes @ab723. Bail must also replicate the [r15]
 * free @aba11-1e (sole success-tail exit to epilogue @aba26) or leak.
 */

/* session984 (2026-12-11): standing caveats closed/narrowed (PROGRESS-D session984).
   +0x131 reader: whole-text [reg+0x1451] == 1 (ebd20 store @0x1405ec1ce only).
   Embed reader audio_positional_gain_calc 0x14028c390 (rdi=rcx positional mgr =
   gameobj+0x1320): [rdi+0x130] cmp @0x14028c3f5 / je @0x14028c40b / mulss 4.0f
   [0x140bb4908] @0x14028c40d; [rdi+0x131] cmp @0x14028c411 / je @0x14028c418 /
   mulss @0x14028c41a -- both scale sqrt-dist before (dmax-dist)/(dmax-dmin)
   divss @0x14028c432. Sibling +0x130 writer @0x1407467b9 ([rcx+0x4930]->[rcx+0x1450],
   embed add rcx,0x1320 @0x1407467c2). Other [reg+0x131] refs: zero-init @0x140266b1d,
   unrelated cmp @0x1403c1fa1 (rax=[r15+0x398]).
   Voice-upload tail: entry lookup 0x14023f660 @0x14085fdc6 null-bail @0x14085fdd1;
   carrier [rbp-0x68]=lea[rax+0x78] @0x14085fdd7/db; holder test @0x14085fddf/e5,
   chan cmp @0x14085fdeb/ef -- tail @0x1408600d0-d3 post-gate; callees aa1b0/aa090/aa180
   re-guard (aa1b7/1bf/1c8, aa0b4/0bd, aa183/18b). No fix.
   PoolB ring (poolB+0x30 = mgr+0x408): base [rsi+0x30] @0x1401a9d1a, modulo [rsi+0x38]
   div @0x1401a9d17, base-idx [rsi+0x3c] @0x1401a9d10, count [rsi+0x40] guard
   cmp @0x1401a9ce9 jbe @0x1401a9cec; consumer stores ZERO to +0x30..0x40 (erase
   0x1408d8ed0 @0x1401a9efa only); ctor zero @0x1401bbe58-6a, dtor 0x1408d8fc0
   @0x1401bbfaf; grow 0x1408e2260 modulo store @0x1408e2337 (93 audio callers, none
   on mgr+0x408). Computed-base memcpy inserter still NOT excluded (narrowed form).
 */

/* ---- session985: remaining fix-recipe premises closed (PROGRESS-D session985) ----
 * Sole-caller census (whole-text, session964_exefull.txt): call/jmp to
 * 0x1401ab5e0 == 1 (@0x1401ac61d, ac4f0 only; sole non-call ref is the entry
 * def itself -- no indirect/vtable caller). 0x1402895e0 == 3 direct callers
 * (@2893b9/@28947e/@289560). The ac4f0 *out contract therefore governs every
 * #28ii bail delivery path.
 * Bail register preservation: 8d8cf0 saves rbx @8d8cf0, rsi @8d8cf5, pushes
 * rdi @8d8cfa, restores @8d8d60/65/6e; body @8d8cf0..8d8d6f names no
 * r15/rbp/r14/r12/r13 (next fn begins @8d8d70 -- census window matters).
 * 9b6ac0 is test/and/mov/call/ret only (null-rcx no-op @9b6ac7).
 * Host (ab5e0) live regs at bail: r15=r9 @ab60e, rsi (register) from
 * [rbp+0x80] @ab617 -- slot reused @ab628/ab7fc but register preserved;
 * rbp frame, r14=0, r13=poolC rcx @ab614 all live through the loader call.
 * #24 epilogue identity: saved-rbx slot [rsp+0xd8] @28977f ==
 * [rsp+0x10] @2895e0 + 7 pushes (0x38) + sub rsp,0x90; the guard's
 * jmp-epilogue reuses the shipped je @289614 early-ret path verbatim.
 */

/* ---- session986: insertion-window dominance census (PROGRESS-D session986) ----
 * 2895e0 (#24): branches landing on @289650 == exactly {@289636 je, @28963e je}
 * (both holder-null arms, skipping any guard placed at @28964c..289650);
 * epilogue @28977f landings == {@289614 je}; zero landings inside the window.
 * r15d sole pre-window writer movsxd r15,r8d @289607; r12d sole xor @28961e.
 * Downstream of @289650 the theme copy is reached unconditionally (resume-sum
 * je @28965f/@289668/@289670/@289676 -> @2896db skips only the offset loop;
 * rbx=2*r15d, len @2896fa / src @289716 / call @289720 fire on both arms).
 * => #24 guard must dominate both entries (cmp r15d,4 before the holder-null
 * je @289636, or duplicated at @289650), NOT sit solely after @28964c.
 * ab5e0 (#28ii): zero branch insns in [entry..@ab71c), zero whole-text
 * landings in [entry..@ab70f] (sole ref: call @ac61d to entry); first branch
 * @ab71c je @ab723. rsi writes == {@ab617 load, @aba4a pop}; r15 writes ==
 * {@ab60e copy, @aba41 pop}; 16 downstream [rsi] derefs. Bail placement after
 * @ab70f therefore dominates the loader call with rsi/r15 live. Recipe v3
 * unchanged; #24 corrected on this single placement point only.
 */

/* ---- session987: #24 placement v4 -- session986 dominating placement is DEFECTIVE (PROGRESS-D session987) ----
 * 2895e0 fade setup (holder-present fall-through only): movss [chan+0x40]=xmm7
 * @289640, mov BYTE[chan+0x54]=1 @28964c. Both null je arms (@289636 holder-null,
 * @28963e chan-null) land on the convergence @289650 (mov [rbp+0x5c],r12d) --
 * i.e. @289650 is reached AFTER fade on the present arm and WITHOUT fade (by
 * design, nothing to fade) on the null arms. aa310 consumer: state=[chan+0x50]
 * @ab31d; state1 @ab3e6 cmp BYTE[chan+0x54],0 -> je @ab4b0 no-op (keeps playing);
 * nonzero + [+0x40]>0 -> state=2 @ab3fb (state0 twin @ab44d/@ab453); state2 @ab33a
 * fades [+0x44] then stops/releases @ab39d-3dc. Ctor: state=1 @ab658, WORD
 * [+0x54]=0 @ab65f. Census: ZERO byte[+0x54]=1 stores in aa310..ab5e0 body.
 * Caller 289280 writer: [+0x40]=20.0f @2892be + BYTE[+0x54]=1 @2892cc, gated
 * prev-mood [mgr+0x80]==1 @2892a8-ab -- rescues session986 placement ONLY for
 * prev-mood==1; mood0-from-{2,3,4}/direct id5 orphan under that placement.
 * Theme copy downstream of @650 is unconditional on all arms (resume je
 * @28965f/668/670/676 -> @2896db rejoins before len @2896fa/src @289716/call
 * @289720; zero branches skip it). CORRECT #24 v4: guard AT @289650 convergence
 * (cmp r15d,4; [rbp+0x5c]=0; 8d8cf0(&[rbp+0x50]); jmp @28977f), preserving fade.
 * Do NOT apply session986 'before @289636' placement. SESSION987.py 23 PASS.
 */

/* ---- session988: #24 v4 fade-termination premise closed (PROGRESS-D session988) ----
 * id5 fade duration = xmm3 of caller = [0x140bb4b24]=15.0f @289542 (sole id5
 * entry: shared-tail call @289560, r8d=5 @28954a; other calls r8d=3 @2893a8 /
 * r8d=2 @28946d). 2895e0: xmm7=xmm3 @289604; [chan+0x40]=xmm7 @289640.
 * aa310: xmm8=0.0f @aa500; state1 @ab3e6 cmp BYTE[+0x54],0 -> je @ab4b0;
 * flag!=0 + [+0x40]>0 (@ab3f0/@ab3f5 comiss) -> state=2 @ab3fb -> divss @ab33e
 * (dt from ac120: div 1e9 @bb4e44, minss 1.0 @ac1df) -> 0 -> stop @ab39d/a9fd0
 * @ab3dc. [+0x40]<=0 -> immediate stop @ab407/a9fd0 @ab442. Both terminate;
 * state2 div-by-[+0x40] safe (reachable only via >0 gate). Guard @289650
 * precedes resume gate @289657-65f + re-tests @289661-676. INSERT guard
 * at/after @289650; do NOT overwrite flag store @28964c. Pe floats: id5 15.0,
 * 30.0/5.0/10.0 others, 1.0, 1e9. SESSION988.py 16 PASS.
 */

/* ---- session989: #28ii count-vs-modulo equivalence closed (PROGRESS-D session989) ----
 * Tile vec = chan+0x20: {base +0x00, modulo +0x08 (=chan+0x28), baseIdx +0x0c,
 * count +0x10 (=chan+0x30)}. Ctor: xor r14d @ab62f; `[rcx+0x8]=r14` @ab64c
 * (qword: modulo+baseIdx) and `[rcx+0x10]=r14d` @ab650 (count) -- both 0.
 * ab5e0 body: zero non-stack stores to +0x28/+0x30. Grow 0x1408e1930 stores
 * `[rdi+0x8]=esi` on both exits (@e1a18/@e1a34); zero-arg path @e1a22 frees
 * base, sets [rdi]=0, stores esi=0 -- still consistent (count stays 0).
 * 9596f0 push @959814-860: ecx=count @959822, r8d=modulo @959825, jne
 * @95982c skips grow iff count!=modulo; grow arg edx=max(2*mod,0x20)
 * @95982e-835; call @95983c; inc ecx @959848; `[rsi+0x10]=ecx` @95984a.
 * Hence count==0 <=> modulo==0 at the #28ii bail point; testing either
 * field alone suffices (v3 recipe tests count). SESSION989b.py 13 PASS.
 */

/* ---- session990: #24 release safe on chan-null arm; refcount ledger (PROGRESS-D session990) ----
 * 8d8cf0 (@1408d8cf0): rax=[rcx] @8d8d02, test @8d8d05, je @8d8d60 @8d8d08 (holder-NULL
 * bare ret). dec [rax+8] @8d8d0a; cmp [rbx+8],0 @8d8d10 / jne @8d8d59 @8d8d14 (refcount!=0:
 * skip frees, field-null @8d8d59). Refcount==0: test rbx @8d8d16/je @8d8d19; rdi=[rbx]
 * @8d8d1b; test rdi @8d8d23 / je @8d8d4c @8d8d26 (CHAN-NULL: skip 8d4d90 @8d8d31, 8d8e40
 * @8d8d3a, 0x58 free @8d8d3f-47); free 0x10 holder @8d8d4c-54; [rsi]=0 @8d8d59.
 * Assign 8ecb20: [field]=rbx @8ecb9a, inc [rbx+8] @8ecb9d -- one INC per field
 * assignment; birth 8d8c30: alloc 0x10 @8d8c4a, [rax]=chan @8d8c59, [rax+8]=0 @8d8c5c,
 * jmp 8ecb20 @8d8c78. Wrapper 8d8b90: rdx=[rdx] @8d8ba2, test @8d8ba5/je @8d8bbe @8d8ba8
 * (null-source plain release, dec @8d8bc6 holder-null-guarded @8d8bc1-4), else jmp 8ecb20
 * @8d8bb9. Mgr field thus always holds exactly one INC'd ref; guard drops it exactly.
 */

/* ---- session991: #24/#28ii register-liveness + loader free re-pin (PROGRESS-D session991) ----
 * 2895e0 [entry,289650): rbp sole write mov rbp,rcx @28960d (mgr); r15 sole write
 * movsxd r15,r8d @289607 (playlist_id); r12 sole write xor r12d,r12d @28961e (push
 * @2895e8 is a save). Guard cmp r15d,4 + lea rcx,[rbp+0x50] at @289650 are therefore
 * register-exact on all three entries. Epilogue @28977f: rbx=[rsp+0xd8], xmm6 @787,
 * xmm7 @78f, add rsp,0x90, pops r15..rbp, ret @7a6.
 * ab5e0 [entry,aba26): rsi sole @ab617 ([rbp+0x80]), r15 sole @ab60e (r9 filename),
 * r13 sole @ab614 (rcx poolC), rbp sole @ab5fa (rsp); r14 xor @ab62f.
 * Loader 93c5c0 objdump session991_93c5c0.txt: rdi=r8 @c5e1; [rdi] freed @c688 (fail,
 * xor al @c691) and @c6da (ok, mov al,1 @c6e3) -- bail must not free [rbp-0x50].
 * session991.py + session991b.py TOTAL FAILS=0.
 */

/* ---- session992: #24/#28ii literal-splice implementability (PROGRESS-D session992) ----
 * #28ii bail-test point is the shipped nop @ab714: loader writes %al exactly
 * once per exit (xor @93c691 fail / mov $1,%al @93c6e3 ok); caller window
 * [ab70f,ab723) defines no eax/al; NO %al write in [ab714,ab75d); first
 * non-chain %eax def is movzbl @ab75d (loop byte); zero conditional branches
 * in [ab714,ab71c) (sole test = [rbp-0x30] @ab719) -- splice at @ab714 is
 * flag-dead-safe. Count-test deref [[rsi]+0x30] adds no new unchecked shape:
 * shipped mov (%rsi),%rax @ab66f/679/686 already derefs unguarded pre-bail,
 * sole test in [ab66a,ab777) is @ab719, shipped count read @ab777 via
 * @ab771/774. #24: r12 writes in [2895e0,289650) = push @2895e8 + xor
 * @28961e only (r12d==0 at convergence); flag store @28964c immediately
 * precedes timer store @289650 (no insn between) -- INSERT, do not overwrite.
 * session992b.py TOTAL FAILS=0, 11 PASS (session992.py first-pass needle
 * bugs against AT&T text fixed; data verified by sed ranges).
 */

/* session993: [mgr+0x80] prev-mood provenance at the 289280 pre-fade gate.
 * Load order: eax=[rcx+0x80] @28929a BEFORE cmp [rcx+0xa0],eax @2892a0;
 * equal-mood je @2892d4 @2892a6 skips gate; ZERO [+0x80] stores in head
 * [289280,2892d4); receiver @860657 writes [mgr+0xa0] only (no +0x80
 * store in [86063c,86066a)). Pre-fade fires iff prev mood==1 (cmp eax,1
 * @2892a8) + live holder/chan (@2892b1-bc): 20.0f @2892be + flag @2892cc.
 * [mgr+0x80] update @289583 is post-call (after @289560). Arm durations
 * (pefile): id5 15.0f @bb4b24, id3/id2 10.0f @bb4ad4, id0 0.0f, resume
 * 10.0f/5.0f. session993.py TOTAL FAILS=0, 18 PASS. No new fix.
 */

/* ---- session994: 2895e0 resume-div safety (PROGRESS-D session994) ----
 * Resume loop @289650-6db: flag [rsp+0xf0] @289657 -> je @2896db;
 * holder/chan tests @289661-676 ([rax+0x18] vs rsi=0); played [rax+0x38]
 * @289678 -> test @28967b -> je skip-loop @28967d; divisor r10d=[rax+0x28]
 * @28967f; div r10d @289695; trip r9d=played; idx=(baseIdx+played)%modulo;
 * esi += byte_len [r11+idx*0x18+0x10] @28969c. NO test of r10d pre-div.
 * Safety (creator invariant, not a 2895e0 guard): played is incremented
 * ONLY (a) creator skip loop @ab7a2 after div [r8+0x28] @ab78a inside
 * count-guarded loop @ab777-7b3, (b) aa310 advance @ab145/@ab153 in the
 * linked-chan block (modulo divs @ab16b/@ab1c9, same frozen vec).
 * Tile modulo [rdi+0x28] stores in aa310 == 0 (census); [rbx+0x28] @aa8c4/
 * aaab1/aad9e = voice ring (rbx @aa86f). Grow 8e1930: [rdi+0x8]=esi both
 * exits (@e1a18/@e1a34); zero-arg path frees base, [rdi]=0, esi=0, count
 * stays 0. Empty chan: played==0 forever -> je @28967d skips loop.
 * Resume flag [rsp+0x28]=1 only mood-1 arm @289530 (others 0 @2893a3/
 * 289468/289550). session994.py TOTAL FAILS=0, 24 PASS. No new fix.
 */

/* ---- session995: lane div EDX census + history-ring invariant (PROGRESS-D session995) ----
 * 32-bit `div r/m32` faults on divisor==0 OR quotient>0xFFFFFFFF. Sessions
 * 989/994 closed divisor==0 for the tile ring. This session closes EDX:
 * every streaming-lane div does `xor edx,edx` 1-2 insns before (list in
 * SYMBOLS-D session995 line), no call in between, loop back-edges reseed
 * (resume @2896a8->@289690). Quotient = EAX/divisor <= 0xFFFFFFFF always
 * fits. Numerators: counts/indices/baseIdx+played; @ab143 EAX=r13+1 with
 * r13 = history-ring id loaded [r9+r8*8] @ab04d (arbitrary 32-bit) --
 * still fits divisor>=1 with EDX=0.
 * History ring @chan+0x00 (elem 0x10): ctor zero @ab632/635/639; grow
 * 8e14a0 stores [rdi+8]=esi both exits (@e1579, @e1595 zero-arg);
 * appends @ab237/@ab7e1 grow-if-full max(2*mod,0x20) else count++;
 * erase @ab0fe count--, (0,0)-arm no-op @ab107-11a, shrink edx=mod>>1
 * @ab11f-125 gated count<mod>>1 && mod>0x20. Invariant count>0=>mod>0
 * for both rings. Other 44 aa310 divs (voice/pool rings) NOT in scope.
 * session995.py 32 PASS + session995b.py 20 PASS (1 needle fix: 'shr edx,1').
 * No new fix.
 */

/* ---- session996: aa310 non-lane div audit (PROGRESS-D session996) ----
 * 44 divs beyond session995's 15 lane divs, all EDX==0 + divisor>0 on a
 * live ring. Outer hash (mgr+0x100): {base@+0x0, mod@+0x8, baseIdx@+0xc,
 * count@+0x10}, mirror count [mgr+0x110]; entry test @aa360 skips loop-A
 * when empty. Voice chan (from aa200): ring0 @+0x00, ring1 @+0x18 embed
 * {base@+0x18, mod@+0x20, baseIdx@+0x24, count@+0x28}. Publish sites
 * @aaabd/@aadaa grow-if-full (max(2*mod,0x20) via 8e2260) + reload mod
 * before div. Socket edge @aaee7: sole incoming jb @aa9c7 (r14+4<count)
 * after xor @aa9be; fallthrough @aa9cd same EDX. Grow 8e2260 stores
 * modulo both exits (@e2337/@e2353), never count. Clear 8d8d70 guarded.
 * session996.py TOTAL FAILS=0, 34 PASS. No new fix.
 */

/* ---- session997: D-lane non-aa310 div audit (PROGRESS-D session997) ----
 * 19 integer divs outside aa310/ab5e0/2895e0, all EDX==0 + divisor>0 on a
 * live ring. Publish idiom (aa090 @aa118, aa200 @aa2d9, ac7e0 @ac844,
 * a49d0 @a4c6b, a6b20 @a6c1e, a6d30 @a6dee, a7810 @a788f, a8670 @a8709):
 * grow-if-full cmp count,mod / jne skip / grow max(2*mod,floor) via
 * 8e2260 / reload count+mod / inc+store / (base-1+cnt) xor edx / div mod.
 * PoolB a9c40: xor @a9d13 at loop head, guard cmp [rsi+0x40] @a9ce9.
 * Erase/clear helpers 8d8ed0 (4 divs), 8d8fc0, 8d8d70, 8d88d0: xor before
 * each div, count-guarded loops. Profiler ac8c0/ac940: unguarded in-body,
 * caller-gated (14/15 sites after ac7e0 init, session997 T3/T4).
 * Acca0 64-bit div r8 @acded gated r8>0x3b9aca00 (@acdd6/@acddd).
 * session997.py TOTAL FAILS=0, 74 PASS. No new fix.
 */

/* ===== session998: range-wide EDX/divisor closure (extends session997) =====
 * 0x1401ad4a0 (mm_resource_texture::set_texture_data_copy): ring embed at
 *   [rdi+0x10] = {base +0x00, mod +0x08, baseIdx +0x0c, count +0x10} relative,
 *   i.e. absolute +0x10/+0x18/+0x1c/+0x20. Publish: grow-if-full
 *   (cmp count,mod @ad5f6 / jne @ad619), grow arg max(2*mod,0x20) @ad5fb-606
 *   via 8e2260 @ad60d (rcx=rdi+0x10), reload @ad612/615, inc/store @ad619-61b,
 *   numerator ([rdi+0x1c]-1)+count @ad61e-623, xor edx,edx @ad625, div r8d
 *   @ad627. EDX==0 immediate; divisor >=0x20 after first push. 12 callers.
 * Range census (0x1401a0000..0x1401c1000): 245 intdivs, 122 owners.
 *   Named/audited (15): a49d0 a6b20 a6d30 a7810 a8670 a9cf2(row of a9c40)
 *   aa090 aa200 aa310 ab5e0 ac7e0 ac8c0 ac940 acca0 ad4a0.
 *   Unnamed (107): EDX==0 at every div by the unbounded backward walk
 *   (session998c.py); 100 owners cleared within 4 insns, 7 flagged owners
 *   (a0203,a0830,a0960,a0a20,a0ae0,a3c75,ba70f) clear at 5-9 insns back
 *   with no intervening call/edx-write (session998b.py windows).
 *   Cross-block @aaee7: sole incoming jb @aa9c7 after xor @aa9be.
 * Divisor half NOT audited for the 107 unnamed owners (no guard claim);
 *   many are low-address utility leaves (0 direct callers: tail-jmp/vtable
 *   reached or dead) -- recorded as EDX-only closure, not safety proof.
 */

/* ===== session998: range-wide EDX/divisor closure (extends session997) =====
 * 0x1401ad4a0 (mm_resource_texture::set_texture_data_copy): ring embed at
 *   [rdi+0x10] = {base +0x00, mod +0x08, baseIdx +0x0c, count +0x10} relative,
 *   i.e. absolute +0x10/+0x18/+0x1c/+0x20. Publish: grow-if-full
 *   (cmp count,mod @ad5f6 / jne @ad619), grow arg max(2*mod,0x20) @ad5fb-606
 *   via 8e2260 @ad60d (rcx=rdi+0x10), reload @ad612/615, inc/store @ad619-61b,
 *   numerator ([rdi+0x1c]-1)+count @ad61e-623, xor edx,edx @ad625, div r8d
 *   @ad627. EDX==0 immediate; divisor >=0x20 after first push. 12 callers.
 * Range census (0x1401a0000..0x1401c1000): 245 intdivs, 122 owners.
 *   Named/audited (15): a49d0 a6b20 a6d30 a7810 a8670 a9cf2(row of a9c40)
 *   aa090 aa200 aa310 ab5e0 ac7e0 ac8c0 ac940 acca0 ad4a0.
 *   Unnamed (107): EDX==0 at every div by the unbounded backward walk
 *   (session998c.py); 100 owners cleared within 4 insns, 7 flagged owners
 *   (a0203,a0830,a0960,a0a20,a0ae0,a3c75,ba70f) clear at 5-9 insns back
 *   with no intervening call/edx-write (session998b.py windows).
 *   Cross-block @aaee7: sole incoming jb @aa9c7 after xor @aa9be.
 * Divisor half NOT audited for the 107 unnamed owners (no guard claim);
 *   many are low-address utility leaves (0 direct callers: tail-jmp/vtable
 *   reached or dead) -- recorded as EDX-only closure, not safety proof.
 */

/* session999: idiv gap + 0x1401c1000..0x1401c2000 tail (extends session998 block).
 * Fresh Intel+raw dump session999_exefull_intelraw.txt (2,701,442 insns):
 *   whole-.text idiv=173 (74 owners, none in 0x1401a0000..0x1401c2000),
 *   unsigned div=13612, FP divs=4364. D-range [1a0000,1c1000): idiv=0,
 *   div=245, divss/divsd=78. Wide [1a0000,1c2000): idiv=0, div=250,
 *   divss/divsd=127 (49 more tail; IEEE FP div by zero -> inf/NaN, never #DE).
 *   => no signed-div #DE (divisor==0 / INT_MIN/-1) exists in the D lane.
 * Tail owner 0x1401c1d10 (.pdata ..0x1401c2032), local ring at [rsp+0x30]:
 *   base [rsp+0x30], modulo esi=[rsp+0x38], baseIdx r14d=[rsp+0x3c],
 *   count ebx=[rsp+0x40]; element 24B {x,y,z doubles} (rcx=rdx+rdx*2,
 *   [rdi+rcx*8+{0,8,0x10}]); grow 0x1408e1930(rcx=&ring, edx=max(2*mod,0x20));
 *   divs: [r14-1]+ebx @1eaa, r14d @1ed7, [r14-1]+ebx @1f21, r14d @1f65,
 *   [r14+1] @1f86 -- each xor edx,edx 1-2 insns prior (no call between);
 *   head gate [rbp+0x78]==0 -> @1fe7 skips all; cleanup test esi @1fc8.
 * Method warning superseding session964-era boundary claims: the no-raw
 *   session964_exefull.txt cannot prove insn boundaries (0x1401ac124 is
 *   mid-insn in `mov [rax+0x10],rbx` @0x1401ac123; address census there
 *   still matched: 245 div addrs identical old vs new).
 */

/* session1000 (2026-12-11): EDX-classifier completeness pin (PROGRESS-D session1000).
 * The session998/999 range-wide EDX==0 closure used is_zeroing = xor edx,edx /
 * mov edx,0 and writes_edx = fixed list (mov|movzx|movsxd|xor|add|sub|inc|dec|
 * lea|pop|imul|and|or|shl|shr|sar|rol|ror) + (edx|rdx). Complete classifier =
 * any insn whose first operand is edx/rdx/dl/dx/edl, plus implicit cdq/cqo/mul.
 * Census in [0x1401a0000,0x1401c2000): 161 writes the old regex missed =
 *   113 conditional: cmovb x103, cmovae x3, cmovge x2, cmovle/cmovg/cmovne x1,
 *     sete dl @0x1401b0bd3, seta dl @0x1401b7be3 (111 cmov* edx-dest total);
 *   48 unconditional: 19 full-width (cvttss2si edx,xmm4 x11 in 0x1401b5c00
 *     @b6016..b6a24, cvttss2si edx,xmm7/xmm0 @0x1401b7194/b7a42, movabs rdx,imm64
 *     @0x1401a3879, sbb edx,ecx @0x1401bcd70, xchg edx,ecx @0x1401bcd9c,
 *     adc edx,[rdx*1+0x19181716] @0x1401bce5e, pop rdx @0x1401bcf67) +
 *     29 partial dl/dx (mov dl,imm x14 incl mov dl,0x4 x11 in 0x1401b5c00,
 *     add dx,ax x5, xor/and/add dl x8, outs dx @0x1401bcd2c);
 *   implicit: cdq x6 (@0x1401b5dbd/dd0/e2c/9654, @0x1401bd5b5/bd5ca; cqo x0),
 *     mul x1 (@0x1401abb28 owner 0x1401abaf0). (`push rdx` @0x1401bcf5f reads
 *     edx -- dest-regex over-count, harmless.)
 * Re-walk result: 249/250 divs nearest EDX effect = zeroing; @aaee7 sole
 *   cross-block via jb @aa9c7 after xor @aa9be. NONE of the 48 unconditional
 *   sites nor any cmov/setcc/cdq/mul/pop-edx site lies inside any xor..div
 *   window; every site's same-owner next div re-zeroes EDX after it (0 exc.);
 *   0 same-owner branch targets in any window interior; no div's nearest
 *   effect is a div (EDX=remainder never feeds a div). Method note for future
 *   sessions: audit scripts must use the complete classifier, not the
 *   session998 mnemonic list, whenever an EDX==0 claim is load-bearing.
 */

/* session1001 (2026-12-11): patch-implementability pin (PROGRESS-D session1001).
 * Stolen whole-instruction prefixes (boundaries from session999_exefull_intelraw.txt):
 *  #24 @289650: mov [rbp+0x5c],r12d (4B @289650) + mov esi,r12d (3B @289654) = 7B >= 5B
 *   rel32 detour, return @289657 (cmp BYTE [rsp+0xf0],r12b). refs(289654)=0;
 *   refs(289650)=2 (the shipped je arms @289636/@28963e land on the detour).
 *  #28ii @ab714: nop (1B) + mov rcx,[rbp-0x30] (4B @ab715) = 5B exact, return @ab719
 *   (test rcx,rcx). refs(ab714)=refs(ab715)=0, refs(ab719)=0 (fall-through only).
 * Assembled fragment sizes (GNU as, intel syntax): #24 cave 24B rel8-jb (cmp 4, jb 2,
 *  mov 4, lea 4, call 5, jmp 5) / 28B rel32-jb (4+6+4+4+5+5); #28ii test 22B rel8
 *  (test 2, je 2, mov 3, mov 3, cmp 4, je 2, mov 4, jmp 2) / 33B rel32; #28ii bail
 *  body 44B rel8 / 55B rel32 (mov 4, test 3, je 2/6, call 5, lea 3, call 5, mov 3,
 *  test 3, je 2/6, call 5, mov [r15+8],0 7, jmp 2/5).
 * CC-pad census (.text, session999 dump): 8766 runs; LONGEST 20B @0x1409dcec2, then
 *  19B @0x1409db483, 17B @0x1401903df, 16B tier (@0x1409dcee6, @0x1409a17b6, ...).
 *  No single pad fits any rel32 form; nearest to #24: 16B @0x140289ba0, 15B
 *  @0x140289081 (both < 24B). Nearest >=12B to #28ii: 12B @0x1401aba64 (ab5e0 tail),
 *  13B @0x1401abae3, 12B @0x1401ac2f4, 14B @0x1401ac7c2 (all < 22B).
 * CORRECTION to session992 gloss: "splice at @ab714" cannot mean in-place at the nop;
 *  it is a 5B detour stealing [ab714,ab719) with stolen-insn replay, plus a 2nd cave
 *  for the bail body (or the 2B `jbe @ab7b5`->jmp-bail variant + bail cave).
 */

/* session1002 (2026-12-11): cave-allocation closure correcting session1001 sizes.
 * #24 true cave fragment (assembler-verified, far targets): cmp r15d,4 (4B) +
 *  jb cont (6B rel32 / 2B rel8) + mov [rbp+0x5c],r12d (4B) + lea rcx,[rbp+0x50]
 *  (4B) + call 0x1408d8cf0 (5B) + jmp epi (5B rel32) + cont: mov esi,r12d (3B,
 *  replay of stolen @289654) + jmp back (5B rel32) = 36B rel32-jb / 32B rel8-jb.
 *  Session1001's 24B/28B omitted the cont replay path (+8B).
 * Free-space census (.text, session999 dump; session1002.py/1002b/1002c/1002d):
 *  pad runs (cc + single-byte nop, address spans): 49,008 runs, MAX 20B
 *   @0x1409dcec2 (then 19B @0x1409db483, 17B @0x1401903df, 16B tier); top-12 all
 *   have ZERO interior branch refs. Single-byte NOP runs alone: max 2B.
 *  .pdata-tail mixed pads (last-real-insn-end..owner-end): only 15 >=8B,
 *   max 14B @0x1404f29c2. .text section-tail slack: 14B.
 *  Inter-span gaps are reachable non-.pdata code, NOT slack: largest
 *   14006B @0x14041b44a (156 branch refs into it), 13342B @0x1402257e2
 *   (890 refs); nearest-to-splice gap spans contain only 14B pad @0x14028a542
 *   (span 46B, next owner 0x14028a570 is code) and 12B pad @0x1401aa174
 *   (span 60B, next owner 0x1401aa1b0 = code), both zero-ref.
 *  @0x1401aba64 12B pad = tail slack of trampoline owner 0x1401aba50..aba64
 *   (ends jmp 0x1408eca40), between ab5e0 (.pdata ..0x1401aba4d) and owner
 *   0x1401aba70; zero refs. Nearest >=12B pads: #24 splice -> 12B @289274
 *   (dist 0x3dc), 16B @289ba0, 15B @289081; #28ii splice -> 12B @aba64
 *   (0x350), 13B @abae3, 12B @ac2f4.
 *  CONSEQUENCE: no single existing run fits #24 (32/36B), #28ii test (22/33B)
 *   or bail body (44/55B). Chained-pad usable = sum(sizes) - 5B*(n-1) rel32
 *   inter-pad jmps: #24 rel8-jb (32B) fits 16+15+12-10 = 33B via the three
 *   nearest runs; #28ii bail (44B rel8) needs >=4 chained runs.
 */

/* session1003: #24 chained-cave reachability + #28ii fragment-shrink pins.
 * Evidence: session1003_asm.s/.o (32B frag, cont@+0x18), session1003_asm2.s/.o
 * (25B rel8 test frag), session1003_asm3.s/.o (27B shrink bail),
 * session1003_93c5c0.txt / _94d260.txt / _9596f0.txt (objdump windows),
 * pefile .text pad scan (this session, inline), branch-ref census on
 * session999_exefull_intelraw.txt (0 refs for all named pads).
 *
 * #24: session1002's "16+15+12-10=33B usable" counts only inter-pad links
 * (2x5B) but omits the detour-out jmp, the ret jmp back to @289657 and the
 * jmp to epilogue @28977f (all 5B rel32 -- pads are 0x3dc..0x81f apart,
 * far beyond rel8 +/-127). Corrected: usable = SUM - 5*(n_pads+2);
 * 16+15+12-25 = 18B << 32B fragment. Valid concrete layout needs a 4th
 * pad (or created space): head pad @289ba0(16B) = 2B short jmp to @289081;
 * @289081(15B) holds cmp4/jb2/mov4/lea4 = 14B; 5B jmp link to @289274;
 * @289274(12B) would need call5+jmp5+replay3 = 13B (1B OVER) -- add
 * 12B pad @0x14028a524 as the 4th link. The jb->cont branch is rel8
 * (+0x12 from +4) and stays so in any layout where cont follows taken
 * arm contiguously within one pad.
 *
 * #28ii test fragment: 25B rel8 / 33B rel32 (test2 je2 mov3 mov3 cmp4 je2
 * mov4 jmp5). Session1001 S7's 22B used a local-layout rel8 exit jmp --
 * same trap session1002 caught for #24 (S6). 
 *
 * #28ii bail shrink (NEW): jump to the shipped [r15] free block
 * @aba11 instead of replicating it. Shipped bytes @aba11..aba26:
 *   aba11: mov rcx,[r15]        3B (49 8b 0f)
 *   aba14: test rcx,rcx         3B (48 85 c9)
 *   aba17: je 0x1401aba26       2B (74 0d)
 *   aba19: call 0x1409b6ac0     5B (e8 ...)
 *   aba1e: mov [r15+8],0        7B (49 c7 47 08 00 00 00 00)
 *   aba26: xor al,al            epilogue (sole branch into it @aba17)
 * Shrink bail = freed-[rbp-0x30] leg + lea rcx,[rsi] + call 8d8cf0 +
 * jmp @aba11 = 27B (24B if final jmp rel8-eligible, 31B all-rel32) vs
 * session1001 full-replication 44B/55B. Cave budget drops: test 25B +
 * shrink 27B = 52B rel8-form total (was 22+44 = 66B).
 *
 * Pads verified pure cc runs (16B@289ba0, 15B@289081, 12B@289274) with
 * ZERO branch/data refs (whole-text census this session). Loader
 * contract re-pinned on independent objdump: [rbp-0x50] freed inside
 * 93c5c0 both exits (@93c688 fail / @93c6da ok), al=0 @93c691, al=1
 * @93c6e3; ![rdi] zeroed both paths. Chain 93c680->94d260 @93c6a4 ->
 * 9596f0 @94d3f2 re-verified. NO recipe logic change; sizing/placement
 * corrections only.
 */

/* session1004: #24 chained-layout correction (supersedes session1002/1003 arithmetic).
 * Head 2B short jmp @289ba0->@289081 impossible: disp8 = -0xb21 (-2849).
 * All inter-pad links rel32 (5B): ba0-081 0xb1f, 081-274 0x1f3, splice-head 0x550,
 * 274-epi 0x50b, 274-ret 0x3e3. jb->cont rel8 needs 27B contiguous (>20B max pad)
 * -> rel32 jb, fragment 36B (not 32B). Pad-need = 36+5*(n-1): n=3 43B<46B OVER 3B,
 * n=4 (+12B @28a524=55B) >=51B FITS. Formulas sum-5*(n+2) (1003) and sum-5*(n-1)
 * usable-vs-32B (1002) both superseded. Bail je d1 rel8 retained (span <=10B),
 * bail 27B stands (not 31B). refs(@aba11)==0, refs(@aba26)==1 (je @aba17);
 * refs(@289654)==refs(@ab715)==0; pads @289ba0/@289081/@289274/@28a524 zero
 * interior refs. Test frag far size 33B (je-bail rel32 to separate cave).
 */

/* session1005: chained-cave LAYOUTS (supersedes session1004 total-bytes arithmetic).
 * Method: pefile .text cc-run census (8814 runs >=8B, max 20B) + EXHAUSTIVE
 * split-point search over ordered pad chains with PER-SEGMENT byte feasibility
 * (items + 5B rel32 link <= pad len) + true-VA branch displacement checks +
 * GNU-as assembly at true relative distances. Key correction: session1004's
 * "55B >= 51B FITS" for the 36B jbRel32 fragment in pads
 * @289ba0(16)/@289081(15)/@289274(12)/@28a524(12) is aggregate-only -- NO
 * per-segment split exists in any pad order (session1005d D1). All 36
 * byte-feasible jbRel8 splits onto those pads have jb->cont disp
 * [-5284,-2354], rel8-unencodable (D2). Valid concrete layouts:
 *  #24 jbRel8 (32B), 4 pads, cuts(1,3,5):
 *    @1402897a7(9B):  cmp + link        = 9  (exact)
 *    @140289fa2(14B): jb(-124) + mov + link = 11
 *    @140289ba0(16B): lea + call + link = 14
 *    @140289f23(13B): jmp-epi + replay + jmp-back = 13 (exact)
 *    jb encodes 72 84 (assembler-verified at true distances, s1005e).
 *  #24 jbRel32 variant: same, seg2 pad @140289081(15B) holds jb6+mov4+link5=15.
 *  #28ii test (33B far): pads ab5d7(9)=test+link7, aba64(12)=je+link11,
 *    ac8b1(15)=mov+mov+cmp+link15, ace30(16)=je+mov+jmp15; cuts(1,2,5).
 *  #28ii bail (27B jeRel8): DISJOINT pads abae3(13)=mov+test+link12,
 *    ac7c2(14)=je-d1+call+link12, ac7d5(11)=lea+link8, abf75(11)=call+jmp10;
 *    cuts(2,4,5); je-d1 disp +17 encodes 74 11 (assembler-verified).
 * All 11 pads: ZERO interior branch refs (137,697-target census, s1005d/e).
 * Global max pad 20B @0x1409dcec2 fits NO fragment alone (min 27B) but is a
 * valid chain member anywhere (all inter-pad distances rel32-legal).
 * No recipe LOGIC change: #24 v4 @289650 convergence INSERT, #28ii v3 test
 * @ab714 + shrink bail jmp @aba11, never free [rbp-0x50] (loader-owned).
 */

/* session1006 block: pad-safety + displacement audit for session1005 concrete cave layouts.
   Ground truth: pefile .text/.pdata/.reloc + session999_exefull_intelraw.txt boundaries.
   All 13 pads maximal pure-CC at claimed lengths; D4 zero interior tokens; F1/F2 zero
   qword-VA/.reloc pointers; F3 only hits are 12 .pdata EndAddress fields.
   Ownership map (prev owner -> pad):
     #24 seg1 @2897a7 gap (prev 2895e0 End) | seg2 @289fa2 gap (289f80 End) | seg3 @289ba0
     inside 289a10..289ba1 (End==start+1) | seg4 @289f23 inside 289de0..289f24 (End==+1)
     alt seg2 @289081 gap (289030 End)
     test1 @ab5d7 gap (aa310 End) | test2 @aba64 gap (aba50 End) | test3 @ac8b1 gap (ac7e0 End)
     test4 @ace30 inside acca0..ace31 (End==+1)
     bail1 @abae3 gap (aba70 End) | bail2 @ac7c2 + bail3 @ac7d5 same gap (ac7b0 End..ac7e0 next)
     bail4 @abf75 inside abbd0..abf76 (End==+1)
   Fallthrough terminators (byte before pad): ret x4 (@2897a6/@289fa1/@ab5d6/@ac8b0),
   jmp x3 (@aba5f/@ac7bd/@ac7d0), exc-stub call 0x14095ef7c x4 (@289b9b/@289f1e/@ace2b/@abf70;
   CRT invalid-param handler: every path calls fatal helper then int3, never ret),
   tail-jmp [rip] FF25 x1 (@abadc; also a `mov rdi` pop before it).
   Displacements (true-VA single recomputation, session1006 E1-E13): #24 jb=-124 (72 84);
   bail je-d1=+17 (74 11, GNU-as session1006_asm verified); all detours/links/epi/back/aba11
   rel32-legal. Seg-need vs runlen tables pass (144 checks, TOTAL FAILS=0).
   Stolen-span bytes: [289650,289657)=44 89 65 5c 41 8b f4; [ab714,ab719)=90 48 8b 4d d0.
*/

/* session1007 block: byte-exact patch emission for #24 + #28ii (session1007b.py, TOTAL FAILS=0).
   #24 CORRECTION: session1005/1006 fragment order [cmp,jb,timer,lea,call,jmp,esi,jmpback]
   executes the timer store ONLY on the not-taken arm -- taken arm (id<4) jumps to cont
   (esi-replay+jmp-back) skipping [rbp+0x5c]=0. Wait -- jb taken means id<4 (real
   playlist, SKIP guard): the REAL playlist path then also skips the timer store it
   needs (session981/v4: timer reset on every switch). So session1005's bytes break
   BOTH v4 requirements on opposite arms. Variant-c (this session) duplicates the
   store: item2 (guard arm) + item6 (cont arm, replay-exact 4489655c).
   #24 36B rel8 layout cuts(2,4,6): @289f23 cmp48? no: cmp(4B)+jb(2B)+link(5B)=11<=13 |
   @289ba0 timer(4B)+lea(4B)+link(5B)=13<=16 | @289081 call(5B)+jmpEpi(5B)+link(5B)=15==15
   EXACT | @289fa2 timer(4B)+replay(3B)+jmpBack(5B)=12<=14. jb @289f27 -> @289fa2 disp +121
   (72 79). Item VAs: f23,f27,ba0,ba4,081,086,fa2,fa6,fa9. Splice @289650 e9ce080000 9090.
   #28ii 9 records cuts(1,2,5)/(2,4,5) as session1006; splice @ab714 e9befeffff.
   Artifact: worker-D/session1007_patch.{bin,txt}; verify: session1007b.py (Capstone
   re-decode per segment + GNU-as 11 probes + bin round-trip 339B/14 recs).
   seq' alternative (timer before jb, 32B, 26 layouts incl. cuts(2,3,5) on
   @289ba0/@289fa2/@289081/@289f23 disp -124) kept as fallback -- variant-c preferred
   (v4-exact guard-arm store). DO NOT APPLY session1005 ordering.
*/

/* session1008: patch-artifact integrity + crash.dmp triage.
   session1007_patch.bin (339B, 14 recs) re-parsed: orig==exe at every VA,
   new-bytes sequential in .bin, spans disjoint, patched-image decode exact,
   splice targets @289f23/@ab5d7 rel32-exact; @28964c fade store + @289657
   resume gate unchanged post-apply. Human apply = mechanical copy.
   crash.dmp (149,253B, MDMP, 8 streams): EXC code 0xC0000005 (AV read),
   fault VA 0x14074dba7 in scene_traversal_context_build (0x14074c470,
   B/I/J render lane), info={0, 0xffffffff00000000}; ctx regs implausible
   (rsp garbage) + fault addr mid-insn in current exe (inside mov
   [rsp+0x50],rax @dba6) + mod0 size 0xd89000 != exe SizeOfImage 0xd8f000
   => stale/other build. NOT a #24/#28ii site (no 0xC0000094/music VA).
   Flagged to B lane in PROGRESS-D session1008; no audio fix minted. */

/* session1010: EDX-path closure + divisor-half idiom census (245 divs).
   EDX (session1009.py, 14 PASS): 244/245 divs linearly zeroed with ZERO
   branch landings in (zero,div]; sole blocked @aaee7 via jb @aa9c7 after
   xor @aa9be (cmp/lea only between), raw-byte verified. Quotient-overflow
   #DE impossible range-wide -- now per-path, not just linear.
   Divisor (session1009b/b2/c): fields +0x8 x153, +0x108 x25, +0x38 x13,
   +0x110 x12, +0x18 x9, +0x20 x7, +0x28 x5 (KNOWN ungated #28ii), +0x30 x3,
   +0x10 x4, others x1-2. Grow helpers (store [rdi+0x8]=esi, NO internal
   floor -- caller floors arg): 8e2260 (3060 sites), 8e1930 (145),
   8e14a0 (213), 8e5170 (80), + 8e7fa0 variant @bd3b1. Floors: imm 0x20
   (69 sites) or cmovb-reg (20, reg pinned 0x20-family at samples).
   Publish idiom: cmp count,modulo jne skip | grow(max(2*mod,floor)) |
   reload | count++ | div  -- fresh ring (count==mod==0) always grows.
   Reader idiom: cmp [embed+0x10],0 jbe exit before div (a2a40/b1880/
   bd300 samples byte-pinned). 95/153 +0x8 divs grow-paired in-owner;
   58 unpaired = reader-gated (spot-checked). Special fields carried:
   +0x28 tile vec = fix #28ii site; +0x108 poolC hash count-gated
   (aa310 @aa360); +0x38 poolB count-gated (a9c40 session975). */


/* session1011: per-div divisor closure of the 58 unpaired +0x8 divs (session1011c.py, TOTAL FAILS=0).
   Session1010's "reader-gated by SAMPLE" caveat is now walked per-div. Classes:
   PUB x6 (floored grow before div on reaching path; helpers store [rdi+8]=esi, E1-verified):
     a4374/a4784 via 0x1408e5280 @435a/476a (floor max(2mod,idx+0x20) cmovb r15d -- NOTE:
       r15d=idx+0x20 is NOT the constant 0x20; floor>=0x20 holds because idx>=0, and on a fresh
       ring count==mod==0 so grow arg = r15d>=0x20; thereafter mod>0 -- safe either way);
     ac844 via 0x1408e4060 @ac82a (floor imm 0x20); b9bac via 0x1408e13a0 @b9b8f (floor imm 0x20);
     bcfe7 via 0x1408e7fa0 @bcfcd; bd3ce via 8e7fa0 @bd3b1 (both floor imm 0x20 cmovb).
     Session1009c's helper set {8e2260,8e1930,8e14a0,8e5170} missed 8e5280/8e4060/8e13a0/8e7fa0,
     which is why these 6 + b18f5 (8e2260 @b18db, fragment b189d) read as "unpaired".
   RD x33 (count>0 proven on reaching path): a2a40 x12 (cmp [embed+0x10] jbe past-loop,
     per-embed VAs in session1011c_out.txt); a0203 x3 (test [rbx+0x140] @0233); a0301-tail x3
     (cmp r14d,[count-1] je @03b1 past all three -- count>=2); a41b0/a45c0 tails x3 each
     (mov r10d,[rbx+0x10]; sub 1; je past @4465/4875); aa3ea (cmp [rdi+0x10] jbe @aa3dc);
     b09e4 (cmp esi,[r13+0x10] je @09d6, loop head re-tests @0ad8); b1897 (cmp [rcx+0x10],0
     je ret @1886); b99b9 (cmp [r13+0x10],0 jbe @9991); b9bd8 (same publish leg as b9bac);
     bab9b (mov eax,[rdi+0x10] test je @bab86); bac9c (cmp [rdi+0x10],r8d jbe @bac11);
     bd336/bd387 (test [rax+0x10] je @bd320/371).
   PRE x17 (divisor field belongs to an embed whose COUNT field was proven nonzero by an
     entry test on the same embed -- count>0 => a floored publish happened => mod>0):
     a01d5 (test [rdx+0x118] @019a, embed rdx+0x108); a06cc x5 (test [rdx+0x130] @06b8,
     embed rdx+0x120); a58e0 x3 (test [rcx+0x148] @590f, embed rcx+0x138); aa310 x5
     (test [rcx+0x110] @aa360, embed rcx+0x100); a033c (cmp [rdi+0x30],0 @02f6 outer gate,
     fallthrough erase -- the +0x30 ring is live); b1960 (cmp [rcx+0x40],0 @b1924 in the PREV
     .pdata fragment @b1920 -- the guard fragment owns the entry, b193d is its continuation);
     ba73d (loop-exit count>=1: jb-loop @ba704 ran >=1 iter before fallthrough @ba70f).
   CALL x2 (unguarded bodies, caller-gated): ac8d9 (14 callers, all after ac7e0 count>=1,
     session997 T4 re-verified); ac96a (15 callers rcx=owner+0x1a0, session997 T4).
   ZERO unguarded. The ONLY demonstrated zero-divisor D-range path remains tile-vec +0x28 (#28ii).
   Fragmentation note: .pdata splits one logical function into adjacent fragments
   (a0180/a01aa/a01ee/a01f3/a0203/a02f6/a0301/a03c1/...); guards in an earlier fragment
   DO dominate divs in later fragments on the fallthrough path -- session1009c's per-fragment
   grow-pairing missed cross-fragment domination (PRE class). */

/* session1012: poolB-ring inserter closure (closes session984 narrowed caveat).
   Ring hdr (mgr=app+0x2c8): base mgr+0x408, mod +0x410, baseIdx +0x414, count +0x418
   == poolB_P(mgr+0x3d8)+0x30 {base+0x30, mod+0x38, baseIdx+0x3c, count+0x40} in a9c40.
   CONCLUSIVE negative, all forms tested (session1012.py, 48 PASS):
   - displacement: D-range [reg+0x408]==3 (bc02c load, bc038 store, bd170 lea);
     [reg+0x418]==0; [reg+0x410]==3 (bc024/bc03f + a1a09 movups other-struct).
   - bc010 (0x1401bc010..327) is app+0x908 destroyer (caller bea60 @bea75 rcx=app+0x908;
     its +0x408 == app+0x1310); 8 rings, frees via 9b6ac0, zero-only stores.
   - bd0d0 (0x1401bd0d0..1e9) is app+0x908 publish-by-kind (rbp=[rdx+0x908] @bd169),
     installed [rax+0x308] @bd6a4; the ONLY +0x408-computed grow call is bd198.
     Translating app+0x908 -> mgr+0x408 needs -0x500: absent in D-range.
   - device loads: D-range [reg+0x2c8]==2 (b1b26/b2090, sibling [rbx+0x2b8] obj);
     ac120 typed entries lea [obj+0x2c8] @289758/28a278 compute no +0x408.
   - grow helpers (8): audio censuses 93/2/6/3/2/1/2/2; [rbp+0x30] stack-local
     templates @a5cc8/@a5f04 are frame locals, not mgr arithmetic.
   - memcpy 0x1409a1120 audio x92: 0 with 0x408/0x3d8 in 5-insn pre-window;
     rep movs audio == 0.
   PoolB ring remains ctor-empty forever (bbe63-6a zero; a9c40 skip @a9ce9):
   legacy/dead. Do not treat as ever-populated. */

/* session1013: validator-freshness + exe-image-scope pins (no binary change).
   Generated artifacts (REJECTED.txt/CONFLICTS.md/symbols.txt, 2026-12-11 03:39 UTC)
   predate session1012 SYMBOLS-D lines 1506-1512; max D row in REJECTED.txt = line 1427.
   Merge is rank+source-order, NOT last-line-across-generations within a worker for the
   printed winner once a file is frozen: at 0x1401a9c40 the D candidate frozen at
   generation time was audio_poolB_update (early line, alphabetically-first worker at
   rank 1) -- session1012's audio_pool_single_source_update only takes effect on the
   NEXT regeneration. Same class at 0x1401aa310/0x1401ac120/0x1401ac7e0 (D early names
   in CONFLICTS.md rows; D last-lines differ: audio_streaming_pools_update /
   audio_device_update / profiler_ring_init) and 0x1402895e0 (B alphabetically-first
   wins over D/H audio_music_switch_playlist). Nothing to fix from D lane: names are
   already last-line-correct in SYMBOLS-D.txt; overrides.txt (hand-settled, priority 0)
   is the only lever and holds no audio rows (checked: 0 audio/2895e0/ab5e0 rows).
   DLL scope: symbols.py parse_line validates function lines with in_text(va) and
   data/label lines with in_image(va) against stormworks64.exe ONLY (progress.parse_pe
   fmap). All D 0x180... (OpenAL64.dll, base 0x180000000) and 0x13... (steam/tier0) lines
   therefore reject permanently by construction: 95 'outside .text' rows (77 distinct
   addrs) + 9 'outside the image' rows (7 distinct: 0x180000000/0x180059e9b/0x18005e621/
   0x180072800/0x180072938/0x13b428370/0x13f041748). Addresses verified correct in
   DLL-space by prior sessions (e.g. alGetError 0x18000b540 xchg-clear @0x18000b5df);
   do NOT retype kinds to appease the exe-only validator. Exe-image residue: 6 'inside'
   rows over 4 addrs (0x1401a9cf2, 0x14050afbd, 0x1405f5c54, 0x14086063c) all already
   label-typed at last SYMBOLS-D line (1355/1175/1032/1433) -- closed, do not re-mint
   as functions. containing() merge re-verified live (session1013.py PASS=17):
   containing(0x1401a9cf2)==0x1401a9c40, containing(0x1401a9c40)==self. */

/* session1014 (2026-12-11 04:xx UTC): independent CFG-walk of session1007 patch.
   Method differs from session1007b (emitter self-check) and session1008
   (txt-reparse + per-record decode): .bin/.txt treated as hypothesis only;
   patched image rebuilt from pefile raw bytes, then walked from each splice
   following real edges in the patched bytes.
   Results (session1014.py, TOTAL FAILS=0, 22 PASS):
   - .bin framing VA(u64)+len(u32)+new+CC-tail consumes 339B exactly, 14 recs;
     .bin new == .txt new for all 14; cave origs pure CC runs at claimed lens
     (@289f23:13 @289ba0:16 @289081:15 @289fa2:14 @ab5d7:9 @aba64:12
      @ac8b1:15 @ace30:16 @abae3:13 @ac7c2:14 @ac7d5:11 @abf75:11).
   - #24 walk: splice@289650 -> @289f23 cmp/jb -> taken @289fa2 (timer replay
     44 89 65 5c + esi replay 41 8b f4 + jmp @289657) | not-taken @289ba0
     (timer + lea) -> @289081 (call 8d8cf0 + jmp @28977f). Both terminators
     reached; both timer stores visited; no int3.
   - #28ii walk: splice@ab714 -> test chain reaches @ab719 (pass) and @abae3
     (bail, both je arms); bail -> @abf75 (call 8d8cf0) -> jmp @aba11 exactly;
     [rbp-0x30] freed via 9b6ac0, [rsi] released via 8d8cf0; no int3.
   - Terminators .pdata-owned: @28977f/@289657 in 2895e0..2897a7;
     @aba11/@ab719 in ab5e0..aba4d. Splice rel32 targets @289f23/@ab5d7
     recomputed; fade store @28964c + resume gate @289657 untouched.
   Closes the last apply-readiness premise: the artifact executes correctly
   as control flow, not merely as per-record decodable bytes. */

/* session1016: Lua entry surface + value-domain lemma.
 * Registry owner 0x14059c630..0x14059df16: 186 (name,handler) lea->store pairs.
 * Audio-family filter (audio|sound|speaker|mood) matches exactly one:
 *   'setAudioMood' @0x140b9df00, handler 0x1405a6790 (lea disp recomputed).
 * Component-side audio strings (input_audio/output_audio/speaker*/audio_data/
 * audio_gain/audio_reverb_gain/audio_base_pitch/mp_audio_switchbox) are
 * logic-node names with single lea refs -- not Lua entry points.
 * Value path: argcount==2 gate @0x1405a6843; arg1 cvttsd2si r15d @0x1405a6880;
 * arg2 cvttsd2si r13 @0x1405a68b3 -> mov [ev+0x10],r13d @0x1405a694a (type 0xaf);
 * receiver @0x14086063c clamps UNSIGNED to [0,4] via 0x1408f6920 before
 * [mgr+0xa0]. Lemma: post-clamp mood in [0,4] for every input double. */

/* session1017: component-side audio vocabulary dismissal (no new struct).
 * input_audio @0x140b6b598 / output_audio @0x140b6b600: sole lea refs
 *   @0x1409084a3 (owner chunk 0x14090849e..0x14090854b of E-logical
 *   0x140908480..0x1409086b1) and @0x1409086e3 (chunk 0x1409086de..0x14090878b
 *   of E-logical 0x1409086c0..0x1409088f1). Body: read-mode child walk
 *   [r8+0x30] step +0x58 (fallback 0x140cfe398), dispatch [rax+0x80]
 *   @0x14090852e/76e; write arm cmp [rcx+0x24],al -> 8ed140 alloc.
 *   Serialize sections (E s208 rows stand) -- NOT Lua/device entries.
 * speaker @0x140b81e40 (x4): owners 0x140463280 (B giant, via 0x140462930
 *   name-list append @0x140469046/70/9a), 0x1405c9650 (C HUD virtual_8 via
 *   0x140244900 icon ctor @0x1405c9d53, const 0.365f @0x140bb40ac),
 *   0x14061b210 (C toolshelf via 0x140263a20 button @0x14061b994, const
 *   -0.56f @0x140bb5034), 0x140877700 (E host via 0x1402a4550 @0x14087ec07).
 *   speaker_medium @0x140b81cf8 / speaker_large @0x140b81f88: sole refs in
 *   B giant @0x14046904e/78. All UI/name-build; zero playback callees.
 * mp_audio_switchbox @0x140b71e48: sole ref @0x140372d6c in
 *   0x1403726e0 (G name-table build, 17ca10/9a1120 string build; neighbours
 *   mp_lua_script @0x140b71e28 / mp_video_switchbox @0x140b71e10).
 * audio_gain @0x140b5f800 (x3) + audio_data @0x140b75a38 (x1): serialize
 *   getters already pinned (SYMBOLS-D lines 987/988/997/1000) -- no change.
 */

/* session1018: binary-wide Lua audio-entry census (no new struct).
 * 'setAudioMood' @0x140b9df00 lea refs == 3: registry @0x14059da4b (owner
 *   0x14059c630..0x14059df16; pair = name-store @da52 then handler-store
 *   @da60 with handler lea @0x14059da59 -> 0x1405a6790) + handler-local
 *   @0x1405a680c (arg-count reply build) / @0x1405a69cf (no-match reply).
 * Handler 0x1405a6790 (.pdata ..0x1405a6a31): ZERO direct call/jmp refs
 *   whole-text -- registered-only dispatch. Shape re-pinned: argcount gate
 *   cmp ecx,2 @0x1405a6843 / jne @0x1405a6a13; arg1 cvttsd2si r15d @6880;
 *   arg2 cvttsd2si r13 @68b3; WORD match [rdx+0x80]==r15w + 0xffff wildcard
 *   @6912-920; event alloc 0x18 @6927, [ev+8]=0xaf @6933, [ev+0x10]=r13d
 *   @694a, ring publish [rax+rdx*8]=rsi @698e.
 * 'set_audio_mood' @0x140b16f98 (1 ref @0x14023bca7, owner
 *   0x140237a90..0x14023c09d): memcpy 0x1409a1120 @0x14023bcb8 into
 *   [rdi+0x43d0] -- field-name deserialization, NOT a Lua registration.
 * Doc @0x140af3860 + usage @0x140af37b0 (refs @0x14065c7d1/@0x14065c82d,
 *   owner 0x14065ae70): help text. volume_sounds/audio%u/audio_logic_nodes
 *   owners re-pinned (2782f0/5684e0/91e850) -- serialize/settings shapes.
 * Binary-wide audio-family lea census: 38 non-asset strings, all UI/
 *   serialize/doc shapes; sole Lua entry is setAudioMood.
 * Shipped XML: 5 files, 61 tiles (12+13+13+13+10); data_size = decoded
 *   PCM size, != file size on all 61 (no load premise rides on it).
 * Triggers re-checked dormant: REJECTED d1e27729.. / CONFLICTS eb42a3c6..
 *   / symbols.txt c08d88bc.. (03:39:40Z generation); no game/ file newer.
 */
/*
 * session1019: FP-divisor provenance (127 FP divs in [0x1401a0000,0x1401c2000):
 * divss x125 + divsd x2 (@0x1401a19e8/@0x1401a3582), divps/divpd 0. Memory
 * divisors == 3; register divisors == 124 (boost/vol normalizers + xmm7-const
 * byte scale). No div->cvttss2si same-owner feed (<=8 insns census == 0).
 *
 * stream-channel fade fields (chan = [holder] from ab5e0/aa310 rdi):
 *   +0x40 float fade_step_divisor  (dt/divisor = per-tick fade delta)
 *     writers: ab5e0 movss [rcx+0x40],[rbp+0x68] @ab738 (creation);
 *              2895e0 movss [oldchan+0x40],xmm7 @289640 (mood switch)
 *     readers: aa310 divss @ab33e (fade-out) / @ab460 (fade-in);
 *              movss @ab3f0 (state-1 rearm compare vs xmm8=0.0)
 *   +0x44 float fade_position      clamp target [0,1] in aa310
 *   +0x48 float fade_gain_scale    create=[rbp+0x70]; mulss after clamp
 *   +0x50 uint32 fade_state        0=idle 1=fade-in 2=fade-out (aa310 switch)
 *   +0x54 uint8 fade_request       set by 2895e0 @28964c; consumed aa310
 *   +0x55 uint8 fade_done          cleared aa310 @ab447
 * music-mgr fade fields:
 *   +0x48 float fade_in_divisor_from_mgr  via 2895e0 xmm6 -> ac4f0 -> ab5e0
 *     writer: 289590 [rcx+0x48]=xmm2, sole caller @83dbb4 clamps xmm2
 *             to [0,1] (maxss 0 / minss 1.0f[0x140bb434c]) BEFORE the call
 * aa310 clamp constants at function head-of-fade-block:
 *   xmm8 = 0.0f (xorps @aa500), xmm9 = 1.0f (movss [0x140bb434c] @aa504),
 *   xmm10 = dt (movaps xmm10,xmm3 @aa353). Even inf/NaN step results are
 *   clamped: comiss unordered (NaN) -> CF=ZF=1 -> jb NOT taken ->
 *   constrained store ([chan+0x44]=0 fade-out / =1.0f fade-in) wins.
 * ac120 RIP-const div: divss xmm6,[0x140bb4e44]=1e9f @ac1d7 then
 *   minss xmm6,[0x140bb434c]=1.0f @ac1df (ns->s clamp).
 * c0d20 xmm7 divisors: movss xmm7,[const] with const in
 *   {255.0f @0x140bb4c74, 96.0f @0x140bb4c14, 0.2f @0x140bb3ff0}; 48 sites
 *   in owner 0x1401c0d20..0x1401c1c3d (byte->unit scale, divisor def
 *   <=16 insns before each div, session1019d).
 */
/*
 * session1020: register FP-divisor provenance remainder (124 reg divs in
 * [0x1401a0000,0x1401c2000) per-site classified by last in-owner write;
 * session1020.py + session1020c.py). The c0d20 xmm7 cluster (48 sites, 12
 * groups of 4 divss) has ONE provenance load movss xmm7,[0x140bb4c74]
 * (255.0f) @0x1401c12b6; groups 2-12 consume the callee-saved register
 * across calls (no xmm7 write @c12b6..last group). a7980/a7b20 xmm7
 * divisor = caller stack slot [rsp+0xa0] in callee frame (sub rsp,0x60)
 * = caller [rsp+0x28]; stores seen: 59/60 + 10/10 within 32 insns.
 * spline stem 0x1401b6fab div-by-(xmm4-xmm5) @b7026 guarded comiss/jbe.
 * b7139 div-by-xmm13 [r9+0xc] @b74fb/b7500: ucomiss only routes jp/jne
 * to alt path (mulss by xmm13); zero not tested on the div path.
 * b8e30/bd000 int-derived xmm0 divisors stored UNGUARDED (no cvtt).
 * b8760 (callee of b8cf9) owner 0x1401b8760..0x1401b8809: 0 FP divs.
 * a34dc tail: mulsd by [0x140bb52a0] (f32 0.0) before [rbx+0x80] stores.
 * RECORDED not closed: b96a0 int div [r13+0x8] @b99b9/@b9bd8 untested.
 */
/*
 * session1021: a7980/a7b20 arg-slot correction + a34dc f64 read correction
 * (session1021.py, TOTAL FAILS=0, 44 PASS). a7980 (0x1401a7980) frame:
 *   mov [rsp+0x10],rbx; mov [rsp+0x18],rsi; push rdi; sub rsp,0x60;
 *   movaps [rsp+0x50],xmm6; movaps [rsp+0x40],xmm7;
 *   xmm7 = movss [rsp+0xa0] @79b5  == caller [rsp+0x30] (arg7, DIVISOR for
 *   divss @79be/79c9/79d3); xmm6 = movss [rsp+0x98] @7a06 == caller
 *   [rsp+0x28] (arg6, 100.0f radius, consumed post-div in the
 *   comiss xmm2,xmm0/jbe @7a16-19 length clamp, then mulss x,xmm6 @7a2b-3f
 *   and mulss x,xmm7 @7a43-4b re-scale). Emitted command: 0x30 alloc
 *   @7a9c, vtable [0x140b560a8]/[0x140b8eb88] @7aa9-ab3, fields
 *   [r8]=vtbl, [r8+8]=rsi(rdx), [r8+0x10]=[rsp+0x20](xyz), [r8+0x18]=
 *   [rsp+0x28](z), [r8+0x1c]=[rdi](light pos), [r8+0x24]=[rdi+8],
 *   [r8+0x28]=byte[rsp+0x90]; tail jmp 0x1408f4750 @7b15.
 *   NaN self-heal: ucomiss xmmN,xmmN @7a61/7a73/7a85; setp al; cmp al,1;
 *   jne skip; mov dword [rsp+0x20/24/28],0 @7a6b/7a7d/7a8f.
 * a7b20 (0x1401a7b20): identical frame (extra [rsp+0x20]=rsi save); divisor
 *   [rsp+0xa0] @b5a = caller arg7. Census: a7980 60 calls (arg7 59/60,
 *   arg6 59/60 direct <=60-back movss stores; sole miss = computed-base
 *   @0x14033c915 owner 0x14033c790: rax=rsp, sub rsp,0x78, arg7=[rcx+0x1e0]
 *   field via [rax-0x48], arg6=100.0f via [rax-0x50]); a7b20 10/10 both.
 * a34dc (owner ..0x1401a368b ret / 0x1401a368c alt ret): divsd xmm3,xmm0
 *   @a3582, numerator xmm3 = movsd [0x140bb4640] @a357a (f64 1.0);
 *   divisor xmm0 = sqrtpd(ucomisd-split) @a3562-71; rescale mulsd xmm2,
 *   [0x140bb52a0] @a3639 = f64 -2.0 (bytes 00..00c0; f32 low half reads 0.0
 *   -- session1020 gloss WRONG, corrected); stores [rbx+0x80/88/90] movsd
 *   @a3664/a366c/a3674 gated by comissd 0,xmm2 @a3633 / jb @a3637.
 * b96a0 (0x1401b96a0, mov rax,rsp frame owner): [r13+0x8] refs in
 *   0x1401b9600..0x1401b9e00 == exactly the 2 divs @b99b9/@b9bd8 (info pin;
 *   owner not in audio lane -- carried, no walk without symptom).
 */

/* session1022 (2026-12-11): 5.0f/30.0f fade arms in 0x140289280 CLOSED
 * (session1022.py TOTAL FAILS=0, 61 PASS; dumps session1022_scout_out.txt).
 * Mood4 arm (entry je @289322, ecx==1): live iff [mgr+0x4c]!=5, holder+chan
 *   live, byte[chan+0x55]!=0, dword[chan+0x50] not in {0,2} (@289340-363);
 *   live -> xmm3=30.0f [0x140bb4b98] @289365, byte[chan+0x4c]=cl @28936d,
 *   jmp @2893a3 (eb31); dead (any je ->@289372) -> xmm3=5.0f [0x140bb4960]
 *   @289372, jmp @2893a3. Arg block @2893a3-b9: [rsp+0x28]=0, r8d=3,
 *   rdx=r9, [rsp+0x20]=1, rcx=rbx -> call 2895e0 @2893b9.
 * Mood3 arm (@2893f0, same gates): live xmm3=30.0f @289424,
 *   byte[chan+0x4c]=1 @28942c, jmp @289468 (eb36); dead xmm3=5.0f @289432,
 *   jmp @289468. Args r8d=2 -> call @28947e.
 * 289280 [mgr+0x5c] stores == {inc @289292, imm-0 @2892f1} ONLY (loads
 *   @28937e/43e/4b7 excluded). Timer zero for live switches is in 2895e0
 *   [rbp+0x5c]=r12d @289650.
 * 2895e0 frame: entry delta 8(ret)+0x38(7 pushes)+0x90(sub)=0xc8 ->
 *   callee [rsp+0xf0]=caller arg5 (resume byte @289657),
 *   [rsp+0xf8]=caller arg6 (freq [rsp+0xf8] @28972a movzx).
 * Consts pefile: [0x140bb4b98]=30.0f(0x41f00000), [0x140bb4960]=5.0f
 *   (0x40a00000), [0x140bb4ad4]=10.0f, [0x140bb4b24]=15.0f,
 *   [0x140bb434c]=1.0f, [0x140bb4c18]=100.0f.
 * Harness log: first runs failed on byte-column regex + self-match +
 *   downstream-load windows + previous-function tail (see PROGRESS s1022
 *   finding 4); classifier fixed to strip to text after last tab, rerun clean.
 */


/* session1023 (2026-12-11): a7980/a7b20 INF-rescale closure
 * (session1023.py TOTAL FAILS=0, 63 PASS; scout session1023_scout_out.txt).
 * Premise tested: session1021 heal zeroes only NaN; arg7==0/nonzero-vec
 *   gives +-INF/NaN post-div. Arm trace (a7980; a7b20 identical shape):
 *   divss trio @a79be/79c9/79d3 -> len2=+inf -> comiss xmm2,xmm0 @a7a16
 *   does NOT jbe (inf > radius^2) -> call 0x140175690 @a7a20 normalizes
 *   in place (inf/inf = NaN per component; NaN len -> its (1.0f,0,0)
 *   fallback @175707, [0x140bb434c]=1.0f) -> xmm6 re-scale
 *   @a7a2b/35/3f -> UNCONDITIONAL xmm7 re-scale @a7a43/47/4b (jbe
 *   @a7a19 lands AT @a7a43; no branch/call rescale..heal) -> heal x3
 *   @a7a61-97 -> cmd (0,0,0). Zero-vec arm: jbe skips normalize,
 *   rescale 0*0=0. So no +-INF/null/NaN reaches the 0x30 cmd or the
 *   ring publish (a7980 tail jmp 0x1408f4750 @a7b15; a7b20 inline
 *   div r8d @a7ce0 grow-gated, ret @a7d0a). 175690 pins: ucomiss
 *   0,len2 @1756da/ja fallback @1756dd/sqrtss @1756e2; comiss len,0
 *   @1756f3/jbe fallback @1756f6; divss trio @1756f8/fc/700; stores
 *   [rbx]/[rbx+4]/[rbx+8] @175716/71b/720. Missed caller 33c790 arg7
 *   interval (33c8e0..33c915): 11 insns, zero call/[rax-0x48]/
 *   [rsp+0x30] clobber; sole [rax-0x48] ref in owner == @33c8e0.
 * Harness log: 2 first-run FAILs (scout-window included len-square
 *   mulss @a7a12/@a7bb7; mnem() crash on empty-text insns) + 1 width
 *   constant (10 vs 11) -- all harness, rerun clean.
 */

/* ===== session1024: ring tail-div divisor closure (8e2260 exits + a7980/a7b20 tails) =====
   Premise closed: session1023's "grow-floored nonzero modulo" gloss for
   div r8d @0x1408f4797 (tail callee) / @0x1401a7ce0 (a7b20 inline) was
   asserted from a scout dump; session1023.py never loaded 8e2260/8f4750.
   session1024.py TOTAL FAILS=0, 44 PASS. No recipe change. */

/* --- 0x1408e2260 ring_vec_resize, logical body [0x1408e2260,0x1408e235d).
   .pdata head is a 21-byte fragment (..0x1408e2275); end pinned by
   ret @0x1408e235c + int3 pad. Ring layout: {arr+0x00, cap+0x08, base+0x0c, count+0x10}. */
struct pw_ring_vec_8b {            /* session1024, offsets in a ring header pointed to by rcx */
    void    *arr;                  /* +0x00 */
    uint32_t cap_modulo;           /* +0x08  the div r8d divisor in both tails */
    uint32_t base_idx;             /* +0x0c */
    uint32_t count;                /* +0x10 */
};
/* 8e2260 exits:
   - cmp edx,[rcx+0x8] @0x1408e226c / je 0x1408e2356 @8e226f : edx==cap, NO store.
   - test edx,edx @8e227a / je 0x1408e2341 @8e227c : edx==0 arm.
       mov rcx,[rcx] @8e2341; call 0x1409b6ac0 @8e2344 (free arr);
       mov [rdi],rbp(=0) @8e234b; mov [rdi+0x8],esi(=0) @8e2353; shared epilogue.
   - fresh arm: alloc edx*8 via 0x1409b6adc @8e228d; memcpy wrapped
     segments @8e22e2/@8e22f9 (split) or @8e230c (linear);
     mov [rdi+0xc],0 @8e2314; free old @8e231b; mov [rdi],rbp @8e232f;
     mov [rdi+0x8],esi @8e2337; ret @8e2340.
   Sole [rdi+0x8] stores in body == {@8e2337 fresh, @8e2353 zero-arm}.
   => cap==0 after 8e2260 iff called with edx==0 (or cap was already
      0 and edx==0==cap early-out). Sibling 0x1408e1930 (24B elem):
      same shape, stores @0x1408e1a18 fresh / @0x1408e1a34 zero-arm. */

/* --- tail callee 0x1408f4750 (a7980 tail-jmp target), ring at rcx */
   /* mov ecx,[rcx+0x10] @8f4760 (count); mov r8d,[rbx+0x8] @8f4763 (cap);
      cmp ecx,r8d @8f4767 / jne 0x1408f4789 @8f476a (SKIP-grow arm);
      lea edx,[r8+r8] @8f476c; mov eax,0x20 @8f4770; cmp edx,eax @8f4775;
      cmovb edx,eax @8f477a => edx=max(2cap,0x20)>=0x20;
      mov rcx,rbx @8f4777; call 0x1408e2260 @8f477d;
      mov ecx,[rbx+0x10] @8f4782; mov r8d,[rbx+0x8] @8f4785 (RELOAD);
      [merges at 8f4789] inc ecx @8f478c; ... xor edx,edx @8f4795;
      div r8d @8f4797; mov rax,[rbx] @8f479a; mov [rax+rdx*8],rdi @8f479a2... 
      Grow-arm divisor >=0x20 by 8e2260 exit map above. Skip-arm divisor
      is the pre-loaded cap; virgin ring (count==cap==0) takes grow arm. */

/* --- a7b20 inline tail, ring at [rdi+0x30], cap [rdi+0x38], count [rdi+0x40] */
   /* mov ecx,[rdi+0x40] @a7ca8; mov r8d,[rdi+0x38] @a7cab;
      cmp ecx,r8d @a7caf / jne @a7cd2 @a7cb2;
      lea edx,[r8+r8] @a7cb4; mov eax,0x20 @a7cb8; cmp edx,eax @a7cbd;
      cmovb edx,eax @a7cbf; lea rcx,[rdi+0x30] @a7cc2; call @a7cc6;
      mov ecx,[rdi+0x40] @a7ccb; mov r8d,[rdi+0x38] @a7cce (RELOAD);
      inc ecx @a7cd2; mov [rdi+0x40],ecx @a7cd4; ... div r8d @a7ce0.
      Identical grow-floor; load<cmp<div (session1024.py E6). */

/* --- grow-caller census (window classifier, NOT full edx dataflow):
   3060 direct call 0x1408e2260 sites whole-text. In audio range
   [0x1401a0000,0x1401c2000): 93 sites, ALL grow (lea edx,[r+r*1] +
   cmovb 0x20 within 8) or shrink (shr edx,1 + cmp 0x20 guard within
   12; 7 sites, edx=cap>>1>=16). Zero +0x408-window hits (poolB
   negative re-pinned J1). Explicit edx==0 callers of 8e2260 exist
   somewhere whole-text (teardowns) but never from the two audio
   tails (their edx=max(2cap,0x20)). */

/* --- 175690 ja-limb (explicit NON-claim, bounded downstream):
   ucomiss xmm0,xmm2 @1756da / ja @1756e8 @1756dd / sqrtss @1756e2 /
   jmp @1756f0 @1756e6. INF len2: ja NOT taken (CF=ZF=0) -> sqrtss
   (+inf)=+inf -> divss inf/inf=NaN. NaN/neg len2: ja taken ->
   call 0x1409db3e4 @1756eb; xmm0 return feeds comiss @1756f3 ->
   divss trio or (1,0,0) fallback @175707. Return DOMAIN of
   9db3e4 NOT pinned (CRT helper); bounded by a7980 rescale+heal
   (session1023). Do not cite "ja limb == (1,0,0)". */

/* session1025: generic ring header invariant + teardown exit table (body-closed).
   Header {qword arr+0x00, dword cap/mod+0x08, dword baseIdx+0x0c, dword count+0x10}
   (8B-elem family 8e2260/8f4750/8d8ed0/8d8fc0/8d8d70/8d2320/8ba040; 0x98-elem twin 8d88d0).
   Invariant: count==0 <=> cap==0 on every reachable state (virgin (0,0) -> first
   push takes grow arm edx=max(2cap,0x20); count>0 => cap>0). Writers:
     - push tails (8f4750/a7b20 voice-queue rings): grow-or-skip, count++ AFTER
       grow decision with cap>=0x20 on the grow arm; skip arm needs count!=cap.
     - resize 8e2260: cap stores ONLY @8e2337 (fresh, =edx) / @8e2353 (zero-arm,
       =0); count NEVER written (sole ref is LOAD @8e22bb). Explicit edx==0 is
       the sole desync constructor -- no in-range caller does it (93 callers:
       86 grow lea+cmovb, 7 shrink canonical guarded blocks, edx>=17).
     - erase 8d8ed0: count-- @8f63; zero arm free @8f74 + [base]=0 @8f7b +
       [cap]=0 @8f7e (dword pair); shrink @8f91-a1 guarded.
     - shift-erase 8ba040: same shape @ba097 / @ba09c-ad / @ba0b6-cb (tail-jmp).
     - pop-front 8d2320: count-- @d2358; zero arm @d2363-6d; shrink @d237f-92.
     - destroy 8d8d70 / 8d88d0: count-guard; nonzero-cap triple @8d8dd5-dc /
       @8d8931-38 (incl. qword [hdr+0x8]=0 covering cap+baseIdx lanes);
       zero-cap arm qword [hdr+0xc]=0 @8d8de1 / @8d893d (count lane stays 0).
     - clear-all 8d8fc0: leg1 pair @8d9017-28, unconditional qword [hdr+0xc]=0
       @8d902b (baseIdx+count), leg2 pair+count @8d9035-44, zero-state @8d9054.
   Audio positional rings: a7980 owner+0x30 (rbx=rcx @a799f, lea @a7af5 ->
   8f4750 tail-jmp @a7b15); a7b20 owner+0x30 (rdi=rcx @a7b44, refs @a7ca8-ce3).
   Zero-init obligation lives in owner ctors (not walked; symptom-gated).
   175690: ucomiss/ja @1756da-dd covers NEGATIVE len2 only (ja = CF=ZF=0);
   NaN len2 (ZF=PF=CF=1 unordered) falls through sqrtss -> comiss jbe -> (1,0,0).
   len2 is sum-of-squares => ja limb (9db3e4) unreachable from 175690.
   9db3e4 = CRT checked sqrtss: NaN->9d5a24, neg-nonzero->error leg (qNaN
   0xffc00000 @9db437 + reporter 9d58d4), salvage sqrtss @9db478.
*/

/* --- session1026: 175690 sqrtss dest + len2 domain; 175740 vec3_distance twin;
   a7b20 owner-ctor obligation (no in-owner header zero-init).
   175690: xorps xmm0 @1756df; sqrtss xmm0,xmm2 @1756e2 (dest = the comiss
   operand @1756f3; fall-through path sqrtss->jmp @1756e6->xorps xmm1
   @1756f0->comiss has ZERO xmm0 defs). ja limb (movaps @1756e8 + call 9db3e4
   @1756eb) converges @1756f0. NaN len2: sqrtss(NaN)=NaN in xmm0 ->
   comiss NaN,0 unordered -> jbe (1,0,0) @1756f6. +inf len2: sqrtss=+inf ->
   comiss not taken -> divss trio inf/inf=NaN components -> stored NaN
   (a7980 heal zeroes downstream). len2 emulation (f32 mulss/addss):
   finite/zero/-0/inf/NaN/huge(1e19^2)/denormal(1e-30) -> ja=False in all
   cases; sum-of-squares <0 impossible. Stores [rbx]/[+4]/[+8] @175716/71b/720.
   175740 vec3_distance (no .pdata row; entry after int3 @17573b-3f, ret
   @17577f, ja-jmp 9db3e4 @175783): self-squares @17575c/760/764; NO comiss
   gate -- NaN len returns NaN dist in xmm0 to callers @6dbb51/@856611.
   Harness log (no result rides on buggy versions): B26 linear-slice FAIL
   (slice included unreachable ja block -- CFG paths re-checked B26a-d PASS);
   C10 substring FAIL ('comiss' in 'ucomiss' @175773) -- mnemonic-exact
   recheck: comiss==[] ucomiss==[@175773].
   Owners (a7b20, 10 callers): rcx=owner whole (zero lea +0x30 backwalks);
   owner bodies have NO header zero-init at +0x30/+0x38/+0x3c/+0x40 -- hits
   are stack slots or element zeroing (@3a8ecb/@424e49/[rax+0x30] @355090
   fresh-alloc field stores @355079-0ca). Obligation sits in owner alloc/ctor
   callees (not walked; symptom-gated). TYPES-D unchanged otherwise. */

/* --- session1027: 175740 caller NaN split + @33c915 arg7 closure (no recipe change).
   @856611 (owner 0x140855e20 host dispatcher): dist/[rbx+0x10] -> cvtss2sd
   -> comisd (1.0-dist),0.0 ja-skip semantics: NaN -> ja NOT taken ->
   gain=xmm10=0.0 -> best-compare jbe skip. Self-neutralizing.
   @6dbb51 (owner 0x1406d695c mega dispatcher): ZERO comiss/ucomiss in
   (call,bb80]; dist-dist^2/xmm6 unfiltered -> mulss xmm6,(xmm7*xmm8) ->
   175510. NaN propagates at this site only. xmm6 divisor chain ends
   mulss xmm6,xmm7 @bb35 (xmm7=ret of 173ff0 @bb1c).
   @33c915 a7980: fragment 33c7e2..33c926; arg7=100.0f via
   movss [rax-0x50],xmm1 @33c8f1 (const [bb4c18] @33c8e9); byte arg
   [rsp+0x20] @33c911; callee [rsp+0xa0] load @a79b5 = PE [rsp+0x28].
   [rax-0x50]<->[rsp+0x28] alias NOT executed (H entry owns rax def).
   Twin extent: 175740..175788 comiss==0/ucomiss==1; .pdata gap both
   175740 and 175790 (tuple 175690/17573b/175820). Call census == 2. */

/* --- session1028: @33c915 arg reversal + 175510 verbatim store (no recipe change).
   Frame (both twins): [rsp+0x10]/[rsp+0x18] callee-saves at entry, push rdi,
   sub rsp,0x60 => callee[rsp+0xa0]=caller[rsp+0x30]=arg7 DIVISOR,
   callee[rsp+0x98]=caller[rsp+0x28]=arg6 RADIUS (a7b20 radius load @a7bab).
   Caller 33c790: rax=rsp @790, sub rsp,0x78 @793 (row begin 33c790; the
   33c7e2..33c926 .pdata row is a split tail of the same logical fn) =>
   [rax-0x50]=caller[rsp+0x28]=RADIUS=100.0f [bb4c18] @33c8e9/f1;
   [rax-0x48]=caller[rsp+0x30]=DIVISOR=[rcx+0x1e0] @33c8d5/e0.
   rax-write census [790,915]=={@790,@909}; zero calls (793,915); sole rsp
   mod == sub @793. Session1027's @33c915 'arg7=100.0' REVERSED: divisor is
   the field; (0,0,0) bound applies when field==0.0. Alias hedge closed.
   175510 vec3_store3 (gap fn, no .pdata row): [rcx]=xmm1/[rcx+4]=xmm2/
   [rcx+8]=xmm3, ret @175521, zero tests -- NO heal; NaN xmm6 via @bb91/94
   lands verbatim. Distinct const addrs: [bb4c18]=100.0f, [bb434c]=1.0f. */

/* --- session1029: @bb97 store provenance + consumer + divisor-zero arm (no recipe change).
   @bb97 (owner 0x1406d695c..0x1406dd2de): rcx=[rbp-0x50] (lea @bb8d, no def
   bb8d..bb97); xmm1=xmm2=xmm6 @bb94/bb91; xmm3=xmm14=1.0f @bb89 (load
   [bb434c]=1.0f @6d4ed4; no xmm14 def 6d4ed4..bb02 linear; callee-saved).
   Store (g,g,1.0) verbatim via 175510 -- z is NEVER NaN here. Consumers:
   gather 1772e0 @bba6 (rdx=rax @bb9c, rcx=[rbp+0x360]) diagonalizes verbatim;
   matvec 1773a0 @bbe4 (rcx=[rbp+0x2e0], rdx=[rbp+0x688], r8=[rbp+0x360])
   mulss/addss over it; copy 175530 @bbca verbatim. (bb97,bc7c] zero tests.
   Divisor arm: xmm6=(1-[r15+0x770]*0.5)*[r15+0x8e0]*0.25*expf(...) @bb1f-35
   (xmm12=0.5 [bb413c], xmm9=0.25 [bb403c], xmm14=1.0f); expf positive-finite
   for finite input (thunk 173ff0 -> 9da2b0); xmm6==0 iff a field factor is 0
   (or underflow). Then divss xmm1/xmm6 @bb5d = +inf/NaN, subss @bb61 =
   -inf/NaN, maxss(xmm11=0) @bb69 = 0 (MAXSS NaN->src2), mulss @bb80 = 0.
   Upstream gate: len2 via 175660 @baaa, comiss/jbe @baaf/bab3 skips chain.
   Pre-chain: maxss clamps @baeb/baf3, mulss [rbx+0x2c] @baf8, addss xmm14
   @bafd, expf @bb02 feeds xmm7 @bb1c. All callees gap fns (no .pdata). */

/* ==== session1030: @bb-chain owner seam + xmm dominance + divisor sign grid + consumer chain ==== */
/* Logical body = .pdata rows 0x1406d4de0..0x1406d695c + 0x1406d695c..0x1406dd2de (adjacent;
   @6d695c fall-through only: je @6d6956 taken-loop else spill @695c; 0 refs, 0 rets in tail).
   xmm14: 1 def @6d4ed4 movss [0x140bb434c]=1.0f; 0 bypass branches (src<load<tgt<=@bb89).
   xmm11: 3 defs -- xorps @6d5369 (row1), movss [rcx+0x75c] @6d9cbf (arm-B, use=movss [rsp+0x30] @6d9e9d),
          xorps @6d9ebe (arm-B exit -> jmp @6da17e). Arm-A (@9ed3 via je @6d9be5/jne @6d9bf3 on
          [r15+0x83b]/[r15+0x83c]): 0 defs. Arm-B never crosses @9ebe by branch. => xmm11==0 at @bb65.
   Divisor sign grid (dist>0): g=+0.0->clamp 0 | g=-0.0->+inf | g=+inf->dist | g=-inf->dist |
          g<0 finite->dist-q>dist unhealed | NaN->0. Store (g,g,1.0) @bb97.
   xmm6=-0.0 reachability: [r15+0x770]==2.0f (1-x==+0.0 via subss @bb23) & [r15+0x8e0]<0
          (mulss @bb27), OR negative product * expf-underflow +0.0 (@bb02 clamped input, @bb35).
   Consumer chain: 175510 store -> 1772e0 gather -> 176860([rbp+0x360] init @bb84) -> 1773a0 matvec
          @bbe4 -> 178190 copy9 -> [rbp+0x3a0] = 68b280 stack arg; [rbx+0x20..28]->[rbp-0x60] ->
          175690 normalize @bc0c -> 8f26c0 minss(expf,1.0) @bc18 -> [rbp-0x20] @bc21 ->
          1755b0 scale @bc2a -> [rbp+0x30] @bc47 = 68b280 r8; r9=[rbp-0x30] @bc43;
          rcx=[r13+0x1db0] @bc5e, rdx=[r13+0x2850] @bc53; call 68b280 @bc7c.
   68b280 GL reading: handles [rcx+0x30]/[rax+0x8], binds 0x8892/0x8893, types 0x1406/0x1403,
          tail-jmp .data dispatch slot @68b3ab (runtime-filled; statics near: glDrawElements
          @0x140a97658, glStencilMask @0x140a97720). Callee rows: 1773a0/68b280 row-covered;
          176860 row 0x140176860..0x1401768b9; 1755b0/177920/1778a0/178190/1751a0/175190/8f26c0 gap. */

/* --- session1031f: 1773a0 slot-map correction + rcx-reuse + xmm7/xmm8 provenance (no recipe change).
   1773a0 (row 0x1401773a0..0x140177653): [r8+*] reads == [rdx+*] reads == [rbx+*] stores ==
   {0,4,8,c,10,14,18,1c,20} INCL base forms [r8]@1773bd / [rdx]@17743f / [rbx]@1774ef
   (session1031.py D1-D3 FAILs were harness regex missing base forms; corrected here).
   ZERO branches, ret @177652, sole call 176860 @177482. rcx dest-writes == NONE (sole
   mention mov rbx,rcx @1773b0) => rcx at @177482 == caller out [rbp+0x2e0] (lea @bbdd);
   176860 identity-inits that buffer BEFORE the first [rbx] store @1774ef.
   Gather 1772e0: exactly 7 [rcx] stores (not 10): [rcx]=[rdx]@ec, qword+4=0@f0, dword+c=0@f4,
   [rcx+0x10]=[rdx+4]@f7, qword+0x14=0@fc, dword+0x1c=0@300, [rcx+0x20]=[rdx+8]@303.
   xmm7: ONE def @bb1c (expf ret), ZERO defs (bb9d,bc18] => bc15 fminf arg = expf(ret) clamped
   by xmm14=1.0 @bc11 (min(expf,1.0)); 1773a0/175690 save+restore xmm7 (callee-saved).
   xmm8: sole def movss xmm8,[0x140bb3de4]=0.0125f @ba7d, ZERO defs in chain; use mulss @bb7b.
   1778a0 is NOT a no-op: full identity on [rbp+0x3a0] @bbab/b2; its +0x30 row (0,0,0) copied to
   [rbp] via 177920+175530 @bbb7..bbca. Matvec args r8=[rbp+0x360] rdx=[rbp+0x688] rcx=[rbp+0x2e0]. */

/* session1032: 175740 second-caller + 855e20 xmm7 clamp + cd038 store census.
   @856611: rcx=[rbx+0x18] (lea @56606), rdx=[rbp+0x290] (lea @5660a); divss xmm0,[rbx+0x10]
   @56616; cvtss2sd @5661b; movaps xmm1,xmm9 @5661f (xmm9=1.0f64 [bb4640] @55f11);
   subsd xmm1,xmm0 @56623; comisd xmm1,xmm10 @56627; ja @5662c (xmm10=0.0 xorps @55f1a);
   movaps xmm1,xmm10 @5662e on NaN; cvtsd2ss xmm6,xmm1 @5664f (best update, NOT xmm7).
   xmm7 pre-loop clamp (owner 855e20..85e91c): entry movss xmm7,[bb5328]=-pi @55f54;
   movaps xmm7,xmm9 @5652a; subsd xmm7,xmm2 @5652e (xmm2=cvtps2pd(xmm1), xmm1=cvtsd2ss
   (176060 ret)/15.0 [bb4b24] @5651b-23); comisd xmm7,xmm10 @56532; ja @56537 -> ceil
   comisd xmm9,xmm7 @5653f / ja @56544 else movaps xmm7,xmm9 @56546; floor movaps xmm7,xmm10
   @56539. xmm7 defs before @56627 == [55f54,5652a,5652e,56539,56546] (P6b1).
   cd038 divisor: test ecx,ecx @56563 (ecx=[r15+0xcd040]) / je @56565 guards div @5657b;
   second div @566be unguarded in-owner (r14d checked @5669f/a8). Whole-text stores to
   +0xcd038/+0xcd03c/+0xcd040 == 0 each (P6d3). @bb97: rcx=[rbp-0x50] @bb8d; xmm3 chain
   defs [ba90,bb97) == 1 (@bb89 movaps xmm14); (bb97,bc18] zero comiss + zero xmm7 defs. */

/* session1034: cd038/cd03c/cd040 ring-triple closure (divisor premise; session1034.py TOTAL FAILS=0).
   855e20 (0x140855e20..0x14085e91c): r15 == entry rcx (sole def mov r15,rcx @140855ec0 in
   [855e20,@5657b]); divs @14085657b/@1408566be read [r15+0xcd038], dividend EAX=[cd03c]+idx
   (@56570/577 edi, @566b2/b9 r14d), EDX==0 (xor @56579/@566bc) => quotient fits.
   Guards: count [cd040] neighbours only (test @56563/je @56565; tail inc edi @566659,
   mov ecx,[cd040] @56665b, cmp edi,ecx @566662, jb @566664->@56570); div2 index-valid
   (cmp r14d,ecx jae @566a2 / cmp -1 je @566ac). cd038 NEVER tested.
   Twin divs in owner 0x14086a4c0..0x14086cf9a @14086c8ac/@14086c9b0 (xor edx @c8aa/c9ae;
   guard test [cd040] @c893/89a/89c je @c8e5; r15 re-based via lea [rbx+0xcdac8] @86ae2c /
   [r8+0xccfb0] @86b164 => embed base, NOT audio mgr+small). Whole-text: cd038 refs=4 (divs),
   cd03c=4, cd040=5; broad store-form refs +0xcd020..+0xcd048 == 0 (ctor/computed init unwalked).
   Second ring @86c209/@86c2cf div [r15+0xcd020] noted, unwalked (owner lane). No symptom; no fix. */


/* session1035: patched-image .pdata/EH coverage of #24/#28ii caves (session1035.py TOTAL FAILS=0, 16 PASS).
   Cave coverage (applied bytes): gap pads 0 bytes (@289081/@289fa2/@ab5d7/@aba64/@ac8b1/@abae3/@ac7c2/@ac7d5);
   inside-owner pads exactly 1 byte (row ends pad+1: @289f23 289de0..289f24, @289ba0 289a10..289ba1,
   @ace30 acca0..ace31, @abf75 abbd0..abf76). Cave-call returns @289086/@ac7c9/@abf7a: owner None.
   Owners 2895e0/ab5e0 + callee 8d8cf0: UNW_FLAG_EHANDLER(2) handler RVA 0x9a0900 (VA 1409a0900,
   row ..1409a09bf 191B, calls 99fe24/9a19b8/9a3804, no RaiseException ff15). Callee 9b6ac0 flags=0.
   Zero __CxxThrowException imports; zero RaiseException (ff15->[140a97200]) at depth<=2 from
   8d8cf0{8d4d90,8d8e40,95c65c}/9b6ac0{9aa8a4}. s1033 'jb 72 84' gloss corrected to 72 79 (+121). */

/* session1036: whole-text poolB closure (session1036.py+b/c/d.py; first pass
   FAIL P4a harness bisection expectation only, rerun clean; d.py first
   version hung on linear .pdata lookup -- killed, bisect rewrite clean).
   Censuses over session999_exefull_intelraw.txt (2,701,442 insns):
   [reg+0x408]=343, [reg+0x410]=420, [reg+0x418]=375(outside-D 372),
   lea+0x408=43, lea+0x3d8=34, lea+0x2c8(non-stack)=47,
   grow near408(14-insn window): 8e2260 10 (bd198 + 9 outside D),
   8e14a0 3 (all outside D), others 0. memcpy whole-text=14495, susp(12)=16.
   rep movs whole-text=15349 (CRT bodies, not sites).
   lea408->grow whole-text EXACTLY 2: bd170 (app+0x908) + 4ac302 (rsi-family).
   lea408->memcpy 3 sites @7cd7e1/805/838 = msvc-string idiom on [rbp+0x408]
   frame slot (17ca10 reserve + 9a1120), not a ring.
   Grow-near outside-D classified: @394abe div [rdi+0x3d8] + @394b9d div
   [rdi+0x408] (rdi-scalar ring, +0x10 shift vs poolB_P-base; base not mgr);
   @4a40e3/@4a4bd5 (0x40800000 float const, window coincidence);
   @4bf16e/@4c5b09 (rax=[rbx/rdi+0x408] LOAD then unrelated ring grow);
   @554e82 (mov ecx,0x408 = alloc size const; ring [rbp+0x8] frame local);
   @7057c4 (lea rax,[rip..] 0x140b0e3b8 vtable; ring [r15+0x30]);
   @4c1658 (rcx=[r14+0x18]); @4cf165 (rbx=[r12+0x3d8] other-obj ring);
   @815620 (mov edx,0x408 = free size const). NONE computes mgr+0x408.
   memcpy suspects (16): all msvc-string reserve(17ca10)+copy(9a1120) with
   dest = [obj+0x8] buffer or [rbp+0x3d0/400/408] frame string, OR frame copy
   @750bf0 (rcx=[rbp+0x350], r8=0x80). Zero ring-header bulk inserts.
   Stores whole-text to [reg+0x3d8] == 0. 0x500-translation heuristic (session1036
   P4a) returned 32 mixed lea/add/sub-0x500 sites near a 0x908/0x408 reference;
   those 32 are NOT established as mgr-feeders (loose proximity heuristic,
   see session1037 correction). Governing proof of "no mgr feeder" is the
   lea+0x408->grow whole-text census (session1036b: exactly 2 sites, both
   non-mgr: @bd170 app+0x908, @4ac302 rsi-family) + stores-to-[reg+0x3d8]==0.
   Verdict: poolB_P(mgr+0x3d8) ring header {base+0x408,mod+0x410,baseIdx+0x414,
   count+0x418} written ONLY by ctor zero (@bbe63/66/6a via [rbx+0x30]);
   a9c40 (sole caller ac120 @ac275) always takes count==0 skip. DEAD. */

/* session1039 (2026-12-11): #438 ASLR/.reloc premise CLOSED (session1039.py
   TOTAL FAILS=0, 12 PASS; pefile .reloc walk + raw bytes + .pdata).
   Premise: fix #438's fallbacks (mov eax,[ds:0x28c] @0x1405ec199 and the
   null-deref BYTE [rax+0x274] @0x1405ec1c7) were classified page-0 AVs from
   the objdump absolute operand alone; never checked whether the loader
   rebases them. The exe has DYNAMIC_BASE (DllChars 0x8160) at preferred
   ImageBase 0x140000000, so the question is binary, not gloss.
   Result: .reloc (RVA 0xd78000, size 0x16554) holds 44,846 entries
   (44,736 DIR64 type10 + 110 ABSOLUTE type0 padding); ZERO cover the
   disp32 field at RVA 0x5ec19c (insn +3) -- the byte pattern
   8b04258c020000 occurs exactly once whole-file (file off 0x5eb599) and
   no relocation page even contains 0x5ec19c. The absolute read is
   UNRELOCATED: under any load base a void chain-B faults at VA 0x28c.
   RVA 0x28c sits in no section (.text begins RVA 0x1000) -- it is the
   PE-header page, so there is no rebased-to-Base+0x28c benign-read
   alternative either. Both #438 sites sit in owner row
   0x1405ebd20..0x1405ef214 (BeginAddress 6208800 = 0x5ebd20).
   Live twin mov eax,[rdx+0x28c] @0x1405ec18a reads the +0x90 holder's
   pointee (guarded); chain-A void path still skips the stores
   (session977) so #438 stays LATENT/code-review only. NO recipe change,
   no new fix number. Recorded so no future session re-opens "maybe the
   loader rebases it". */
