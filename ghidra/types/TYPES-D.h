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
