/* Worker C types: UI / menus / settings / input layouts recovered from stormworks64.exe
   (image base 0x140000000). Plain C, offsets in comments. Unknown spans are explicit
   padding so sizes/offsets stay honest. Evidence: r2 pdc/pdf in /root/stormworks-re/worker-C/. */

/* Keybinding action table entry, 0x58 bytes. Array base is
   [c_ui_main_menu_settings_view + 0xb8]; every scan in
   c_ui_main_menu_settings_view::key_target::virtual_160 (0x1406ef250) is hardcoded
   to at most 0x87 (135) entries, stride 0x58. */
struct c_ui_key_action_entry {
    const char *id_ptr_00;   /* +0x00 id string ("action_*"), set in table init 0x140213e30 (entry 0: "action_axis_ui_navigate_x" at 0x140b107b0) */
    int32_t id_len_08;       /* +0x08 id string length */
    uint8_t pad_0c[4];
    int32_t index_10;        /* +0x10 own index: selected entry [sel+0x10] used as array index at 0x1406ef2d9; init writes 0..134 in order */
    int32_t category_14;     /* +0x14 == 9 selects the +0x28-only scan variant (0x1406ef2c1); init categories seen: 1,2,6,7,8 */
    const char *name_18;     /* +0x18 display name (localised via 0x14020e550 in init), appended via 0x1409a1120 at 0x1406ef395 */
    int32_t name_len_20;     /* +0x20 length of name_18 */
    uint8_t field_24[4];     /* +0x24 unknown */
    int32_t bound_key_28;    /* +0x28 slot-A keyboard code; 106 (0x6a) = none. Handler160 assigns (0x1406ef52a) and clears duplicates to 106; handler176 (mouse/other-device) clears to 106. Per-entry ctor 0x140218880 (run for all 135 by bulk helper 0x14095c9f8 from init 0x140213e7f/8e) defaults live+default to 106/9 first; static init then overwrites (106 ui_*, 61 editor_spawn_vehicle); generated hotkeys 48..95 are never written at +0x28/+0x2c by their loop, so they keep ctor 106/9 = unassigned */
    int32_t default_key_2c;  /* +0x2c DEFAULT (reset value) of +0x28: reset loop in settings fn 0x1406fe940 (tab branch [this+0x60]==2) copies +0x2c->+0x28 for all 135 entries, then copies embedded table to global via 0x1406fee10. Init writes same value as live for static entries, 0 for generated hotkeys. Modified-check 0x1406f5870 compares live fields only, not defaults */
    int32_t bound_kind_30;   /* +0x30 slot-A kind/device code: 9 = keyboard (code in +0x28, handler160 writes 9 at 0x1406ef533); !=9 = other-device code stored HERE (handler176 writes input code at 0x1406ef933-area and +0x28=106; display 0x140213d20/0x140213c70 format via 0x140213550) */
    int32_t default_kind_34; /* +0x34 DEFAULT of +0x30 (reset loop 0x1406fe940 copies +0x34->+0x30) */
    int32_t bound2_key_38;   /* +0x38 slot-B code; 49 (0x31) = none. Handler168 (listening==2) assigns write at 0x1406efbc1, clears duplicates to 49 at 0x1406efbb3. Init: 49 for generated hotkeys (0x14021682d), 0/1/2/4 for some ui entries */
    int32_t default2_key_3c; /* +0x3c DEFAULT of +0x38 (reset loop copies +0x3c->+0x38) */
    int32_t bound2_kind_40;  /* +0x40 slot-B kind (-1 = none, handler168 duplicate-clear writes -1 at 0x1406efbb9; assign writes kind arg). For axis entries: source kind 0..7 paired with axis_code_48 (axis virtual_312 at 0x1406edb00 reads both <8) */
    int32_t default2_kind_44;/* +0x44 DEFAULT of +0x40 (reset loop copies +0x44->+0x40; init zeroes qword at +0x40 for generated hotkeys, setting live+default kind both 0) */
    int32_t axis_code_48;    /* +0x48 fallback/axis code: display helpers 0x140213da0/0x140213c70 use it (with kind +0x40, formatter 0x1402139b0) when slot-B code == 49 and this != -1; axis entries init 1. -1 = no axis binding */
    int32_t default_axis_4c; /* +0x4c DEFAULT of +0x48 (reset loop copies +0x4c->+0x48; init writes 1 for axis entry 1) */
    uint8_t flag_50;         /* +0x50 axis sign flag: when !=0, axis value is negated (const 0x140bb50b0 = -1.0f, verified by byte dump; session-6 correction of earlier scale reading) */
    uint8_t default_flag_51; /* +0x51 DEFAULT of +0x50 (reset loop copies byte +0x51->+0x50) */
    uint8_t is_axis_52;      /* +0x52 !=0 selects axis row class (alloc 0xa8, vtable 0x140b04f08) in row builder 0x1406ee440 */
    uint8_t has_second_slot_53; /* +0x53 !=0 shows slot-B label/bg/cross in key_action build 0x1406ecfd0 and refresh virtual_320 0x1406ed7d0 */
    uint8_t field_54[4];     /* +0x54..0x57 unknown */
};

/* Settings view fields touched by the key-capture handler at 0x1406ef250.
   Only the evidenced offsets are named; everything before +0x58 is opaque here. */
struct c_ui_settings_key_ctx {
    uint8_t opaque_00[0x58];       /* +0x00..0x57; vptr at +0x00 (virtual_160 is vtable slot +0xa0) */
    void *callable_58;             /* +0x58 invoked as call [this+0x58] with rcx=arg2, rdx=[this+0x60] after a successful assign, 0x1406ef55c; wired in settings build continuation 0x1406fd6b0 (tail: [kt+0x58]=0x1406fe680 refresh-all-rows) */
    void *callable_ctx_60;         /* +0x60 context passed to callable_58 */
    uint8_t opaque_68[8];          /* +0x68..0x6f */
    void *label_elem_70;           /* +0x70 text element set via 0x140246f00; colour 0xff0000dc applied at its +0x68 via 0x140246fd0 */
    void *label_elem_78;           /* +0x78 text element set via 0x140246f00 with language id 966 (duplicate-key path) */
    uint8_t opaque_80[8];          /* +0x80..0x87 */
    int32_t listening_88;          /* +0x88 capture mode (1=slotA, 2=slotB); gate cmp at 0x1406ef279, cleared on assign/cancel; SET by shared body 0x1406efc10 via bg thunks 0x1406fe1c0 (r8b=0) / 0x1406fe430 (r8b=1) wired to row bg callbacks in 0x1406fd6b0 */
    uint8_t opaque_8c[4];          /* +0x8c..0x8f */
    void *selected_elem_90;        /* +0x90 selected key element; its +0x58 is the c_ui_key_action_entry*, its +0x6c byte is cleared on assign/cancel; nulled at 0x1406ef547 */
    int32_t last_key_98;           /* +0x98 last slot-A keyboard code seen by handler160; init 106 in settings build (0x1406fd348); != new-key guard at 0x1406ef340 */
    int32_t last_other_code_9c;    /* +0x9c last other-device code seen by handler176 (compared != at 0x1406ef690-area line 48); init 9 in settings build */
    int32_t last_secondary_code_a0;/* +0xa0 last slot-B code seen by handler168 (compared !=, key_target168 line 32); init 49 (sentinel) */
    int32_t field_a4;              /* +0xa4 init -1 (qword write at 0x1406fd366 covers +0xa4/+0xa8); no handler read found yet */
    int32_t last_secondary_kind_a8;/* +0xa8 last slot-B kind seen by handler168 (written line 37 alongside +0xa0=r8d code); init -1 */
    float pulse_ac;                /* +0xac highlight pulse float (key_target virtual_24 0x1406ef180), init 0 */
    void *field_b0;                /* +0xb0 saved arg2 (key_target build 0x1406eec90); passed as rdx to label text setter 0x140246f00 in shared listening body 0x1406efc10 */
    struct c_ui_key_action_entry *key_table_b8; /* +0xb8 array base (r9 in 0x1406ef250); set at 0x1406fd2a2 in settings build = [settings+0xd0] (controls tab) + 0xb0 */
};

/* HUD stats element (c_ui_element_hud_stats). virtual_8 (0x1405c32e0) is build-only;
   virtual_24 (0x1405c39c0) is the per-frame update. Children ring container at this+0x30:
   buffer +0x30, capacity +0x38, head +0x3c, count +0x40 (corrected 2026-12-08: push helpers
   0x1408f4750/0x1408f6930 grow when count==capacity, new capacity max(cap*2,0x20) via
   0x1408e2260, slot = (head-1+new_count) % capacity). */
struct c_ui_element_hud_stats {
    uint8_t opaque_00[0x30];
    void **children_30;      /* +0x30 ring buffer pointer array */
    int32_t child_cap_38;    /* +0x38 ring capacity (divisor in slot math) */
    int32_t child_head_3c;   /* +0x3c ring head/start index */
    int32_t child_count_40;  /* +0x40 ring count */
    uint8_t opaque_44[0x44]; /* +0x44..0x87 */
    void *bar_cold_88;       /* +0x88 wrapper, colours 0xff27292a / 0xff0000dc (built last) */
    void *bar_b_90;          /* +0x90 wrapper, colours 0xff27292a / 0xffa36a36 */
    void *bar_c_98;          /* +0x98 wrapper, colours 0x00000000 / 0xfff0d2a0; on build its fraction-zero case sets timer to 60 */
    void *bar_cold_a0;       /* +0xa0 wrapper, colours 0xff27292a / 0xfff4f43c, label string "cold" (0x140ba0250) */
    void *field_a8;          /* +0xa8 first built child (0xc8 allocation in virtual_8) */
};

/* HUD stat bar wrapper as seen from virtual_24 (0x1405c39c0) and the virtual_8 fixup.
   The raw 0xc0-byte bar (ctor 0x1402510c0, vtable 0x140b5c678) carries colour_a at
   +0xa4, colour_b at +0xa0, 0 at +0xa8, fraction 1.0f at +0xac before wrapping;
   wrapper-visible fields below are the ones virtual_24 reads/writes. */
struct c_ui_hud_bar_wrapper {
    uint8_t opaque_00[0x90];
    void *inner_90;          /* +0x90 inner element; virtual_24 calls [inner vtbl +0x128] visibility and reads inner+0x60/+0xac */
    uint8_t opaque_98[0x10]; /* +0x98..0xa7; +0x98 is dereferenced as an object in virtual_24 (passed to 0x140244d90) */
    int32_t timer_a8;        /* +0xa8 seconds/countdown; set to 60 (0x3c) for bar_c on build */
    float fraction_ac;       /* +0xac 0.0..1.0 fill fraction; compared against 1.0f (0x140bb434c) in virtual_24 */
};

/* HUD marker element (c_ui_element_hud_marker), build at 0x14069de30. */
struct c_ui_element_hud_marker {
    uint8_t opaque_00[0x10];
    float scale_10;          /* +0x10 initialised to 0.1f (0x3d19999a); child sizes derive from it */
    uint8_t opaque_14[0x1c]; /* +0x14..0x2f */
    void **children_30;      /* +0x30 ring buffer (container passed to 0x1408f4750 for the text element) */
    int32_t child_cap_38;    /* +0x38 ring capacity; divisor in virtual_32 slot math at 0x14069f438 */
    int32_t child_head_3c;   /* +0x3c ring head; virtual_32 index = (head + i) % capacity */
    int32_t child_count_40;  /* +0x40 ring count; virtual_32 loop bound at 0x14069f3a8 */
    uint8_t opaque_44[0x14]; /* +0x44..0x57 */
    void *waypoint_elem_58;  /* +0x58 0x90 alloc, element name "waypoint" (0x140aff2f0) */
    void *circle_elem_60;    /* +0x60 0x90 alloc, element name "circle" (0x140aff318) */
    void *playercircle_elem_68; /* +0x68 0x60 alloc, element name "playercircle" (0x140aff2b8) */
    void *text_elem_70;      /* +0x70 0xc8 alloc; its +0x20 points back to this */
    const char *text_78;     /* +0x78 text string pointer copied into text_elem_70 */
    int32_t text_len_80;     /* +0x80 text length */
    uint8_t opaque_84[0x38]; /* +0x84..0xbb */
    int32_t colour_bc;       /* +0xbc passed into child constructors */
    int32_t colour_c0;       /* +0xc0 passed into child constructors */
    uint8_t opaque_c4[8];
    float field_cc;          /* +0xcc read as xmm6 in the playercircle branch of virtual_32 (0x14069f49c) */
};

/* Main-menu application state (c_application_state_menu, at least 0xbdcf8 bytes).
   Only offsets evidenced by virtual_16/40/176 are named. */
struct c_application_state_menu_tail {
    uint8_t opaque_00[0xbd750];
    uint8_t menu_ctx_bd750[0x460]; /* +0xbd750 embedded context passed as arg2 to most UI calls in virtual_40/176; its +0x190 (menu+0xbd8e0) is the focused element [navctx+0x1e0] loaded by virtual_72/virtual_64/virtual_80 for slot+0xa0/+0x98/+0xb8 dispatch (NOT the ui_root at +0xbdbb0) */
    void *ui_root_bdbb0;     /* +0xbdbb0 c_ui_main_menu_interface* (alloc 0x128 inline in virtual_16 at 0x14083aa3d, final vtable 0x140b9ecf8); parent +0x20 = menu+0xbd700 navctx */
    void *settings_root_bdbb8; /* +0xbdbb8 = [ui_root+0x68] child (store at 0x14083ab65); slider chain via +0xc8 then +0x70/+0x78/+0x80/+0x88/+0x90 */
    void *fade_elem_bdbc0;   /* +0xbdbc0 fade element A, colour set via vtbl+0xe0; +0x1c byte toggled by fade logic */
    void *fade_elem_bdbc8;   /* +0xbdbc8 fade element B, colour set via vtbl+0xf0 */
    uint8_t opaque_bdbd0[0x118]; /* +0xbdbd0..0xbdce7; last six doubles read at +0xbdcb8/+0xbdcc0/+0xbdcc8/+0xbdcd0/+0xbdcd8/+0xbdce0 in virtual_40 */
    int32_t frame_counter_bdce8; /* +0xbdce8 incremented once per virtual_40 call */
    int32_t fade_end_bdcec;  /* +0xbdcec fade denominator/end */
    int32_t fade_cur_bdcf0;  /* +0xbdcf0 fade numerator/current, incremented while < fade_end */
    int32_t fade_state_bdcf4; /* +0xbdcf4 fade state 0/1/2; virtual_176 event dispatch is gated on != 2 */
};

/* Steam async-operation objects polled by virtual_40 at this+0xbdc58/+0xbdc60/+0xbdc68/+0xbdc70.
   Each is 0x48 bytes, unregistered via SteamAPI_UnregisterCallResult(handle at +0x10) then freed. */
struct c_menu_steam_async_op {
    void *vtable_00;         /* +0x00 reset to 0x140b718c8 before free */
    uint8_t opaque_08[8];
    void *callresult_10;     /* +0x10 Steam call-result handle, passed to SteamAPI_UnregisterCallResult */
    uint8_t opaque_18[0x10]; /* +0x18..0x27 */
    uint8_t done_28;         /* +0x28 completion byte */
    uint8_t failed_29;       /* +0x29 failure byte */
    uint8_t opaque_2a[6];    /* +0x2a..0x2f */
    int32_t result_30;       /* +0x30 == 1 is success in all four poll blocks */
    uint8_t opaque_34[0x14]; /* +0x34..0x47; sizeof = 0x48 */
};

/* Six global flag bytes at 0x140cfe3a8..0x140cfe3ad: three pairs read as bitmask
   bits 1/2/4 in virtual_40 (0x14083e420 head), cleared in virtual_16 head (0x14083a7b0).
   Semantics of each pair not yet identified. */
struct c_menu_flag_bytes {
    uint8_t pair_a_3a8; /* +0x140cfe3a8 */
    uint8_t pair_a_3a9; /* +0x140cfe3a9 */
    uint8_t pair_b_3aa; /* +0x140cfe3aa */
    uint8_t pair_b_3ab; /* +0x140cfe3ab */
    uint8_t pair_c_3ac; /* +0x140cfe3ac */
    uint8_t pair_c_3ad; /* +0x140cfe3ad */
};

/* UI ring container embedded at element+0x30 (hud_stats, hud_marker, settings view,
   controls tab) and at menu-ctx queue object+0xc0. Push helpers 0x1408f4750
   (container, elem) and 0x1408f6930 (owner, ctx, elem) share the slot math:
   grow via 0x1408e2260 when count==capacity (new cap max(cap*2,0x20)), then
   slot = (head-1+new_count) % capacity. Clear helper 0x1408d3f20 frees each
   slot (head+i)%cap for i<count, then frees the buffer and zeroes cap/head/count. */
struct c_ui_ring_container {
    void **buffer_00;        /* +0x00 */
    int32_t capacity_08;     /* +0x08 */
    int32_t head_0c;         /* +0x0c */
    int32_t count_10;        /* +0x10 */
    uint8_t pad_14[4];
};

/* Controls tab object (c_ui_main_menu_settings_view::controls_tab), allocated
   0x2f18 bytes in settings build (0x1406fbd80) with final vtable 0x140b8b970,
   stored at settings_view+0xd0. +0xa0 is the keybinder wrapper element
   (build 0x1406eff90: wrapper+0x58/+0x60 = key_table_obj; rows caller
   0x1406f5550 reads [this+0xa0]+0x60 as the row-builder key_table arg) - the
   slot+0x138 dispatcher 0x1406fbc60 walks settings_root+0xd0 -> controls+0xa0
   -> wrapper+0x60 -> key_table_obj rows ring (CORRECTION 2026-12-09 16:10:
   the ring is the key-table rows ring, NOT load-view children; the mission/
   micro directory-enumeration giants are reached via editor pulses instead).
   The key-action table is EMBEDDED at +0xb0:
   135 entries * 0x58 = 0x2e68, +0xb0 + 0x2e68 = 0x2f18 exactly. Initialised by
   0x140213e30 (bulk per-entry ctor via 0x14095c9f8: lea r9=0x140218880 at 0x140213e7f, count 0x87 stride 0x58, call at 0x140213e8e; ctor defaults cat=5, 106/9, 49/49, kinds/axis -1, byte+0x53=1; then 87 static entries
   + generated "action_hotkey_%d" entries 48..95 + static entries 96..134). */
struct c_ui_controls_tab {
    uint8_t opaque_00[0xb0];
    struct c_ui_key_action_entry key_table_b0[135]; /* sizeof = 0x2f18 */
};

/* Main-menu pending-message queue entry, drained by 0x140846630 (called from
   virtual_40 at 0x14083e503). Tagged by type_08: 6 = status message (subtype
   int at +0x10, switch 0..9 at 0x140847310), 7 = create-task (word +0x14,
   int +0x1c, flags int +0x20 bits 1/2/4 -> flag bytes 0x140cfe3a8..ad,
   0x28-byte payload at +0x28 copied), 16 = staged mod file (digit string at
   +0x10 len +0x18 must be 1..4 digits, path at +0x20 len +0x28 2..200),
   17 = disconnect/fade (sets menu fade_state 2). Fields overlap by type. */
struct c_menu_net_queue_entry {
    uint8_t opaque_00[8];
    int32_t type_08;         /* +0x08 dispatch tag */
    uint8_t opaque_0c[4];
    void *field_10;          /* +0x10 subtype int (types 6/7) or digit-string ptr (type 16) */
    int32_t field_18;        /* +0x18 */
    int32_t field_1c;        /* +0x1c copied to ctx+0x3f4 for type 7 */
    int32_t field_20;        /* +0x20 flags (type 7) or path ptr high dword use (type 16 reads qword here) */
    uint8_t opaque_24[4];
    int32_t field_28;        /* +0x28 path length (type 16); payload follows for type 7 */
    uint8_t opaque_2c[4];
    void *field_30;          /* +0x30 passed to 0x14021cf70 for type 16 size readout */
    uint8_t flag_38;         /* +0x38 nonzero gates the type-16 staging path */
    uint8_t opaque_39[7];    /* sizeof = 0x40 */
};

/* Key-binding row element common prefix (key_action alloc 0xb0 vtable 0x140b6d818;
   key_action_axis alloc 0xa8 vtable 0x140b04f08; both built inline in row builder
   0x1406ee440 via base vtable chain 0x140b93570->0x140babb70->0x140b92b70->0x140b0b010).
   Children ring container at +0x30 (same layout as c_ui_ring_container fields shifted:
   buffer +0x30, capacity +0x38, head +0x3c, count +0x40). */
struct c_ui_key_row_common {
    uint8_t opaque_00[0x30];
    void **children_30;      /* +0x30 ring buffer */
    int32_t child_cap_38;    /* +0x38 */
    int32_t child_head_3c;   /* +0x3c */
    int32_t child_count_40;  /* +0x40 */
    uint8_t opaque_44[0x14]; /* +0x44..0x57 */
    struct c_ui_key_action_entry *entry_58; /* +0x58 table entry this row edits; written by builder at row+0x58 = table+idx*0x58, read by key_target handlers via selected row */
    uint8_t opaque_60[8];    /* +0x60 name label element (key_action); axis row +0x60 name label too */
    int32_t is_axis_68;      /* +0x68 builder writes 1 for axis rows, 0 for action rows */
    uint8_t capturing_6c;    /* +0x6c highlight/capturing byte: row virtual_24 (0x1406ed760) pulses counter+0x78 while set; capture handlers clear it on assign/cancel */
    uint8_t pad_6d[3];
    void *outline_70;        /* +0x70 outline element scaled by virtual_240 tail call */
    int32_t pulse_counter_78; /* +0x78 incremented per virtual_24 while capturing_6c set */
    float pulse_value_7c;    /* +0x7c pulse float stored by virtual_24 */
};

/* Key-table container element (vtable 0x140baca18, alloc 0x90 in keybinder build
   0x1406eff90; rows created by builder 0x1406ee440 called from controls-tab
   refresh 0x1406f5550 with table = controls_tab+0xb0). Two ring containers in
   addition to the generic children ring at +0x30: category headers at +0x60
   (buffer +0x60, cap +0x68, head +0x6c, count +0x70) and rows at +0x78
   (buffer +0x78, cap +0x80, head +0x84, count +0x88); virtual_240 (0x1406eeb30)
   scales both lists, virtual_264 (0x1406eebe0) finds a row in the +0x78 list by
   element pointer and stores it at +0x58. The +0x78 rows ring is the ring
   walked by dispatcher 0x1406fbc60 (call [row vtbl+0x138] per row, result
   discarded): action rows (vtable 0x140b6d818 slot+0x138 = noop 0x14008fce0)
   no-op there; axis rows (vtable 0x140b04f08 slot+0x138 = 0x1406edb00) run
   the axis-value anim update. Dispatcher chain from settings_root:
   +0xd0 controls_tab -> +0xa0 keybinder wrapper -> +0x60 this object.
   Reached per 16 ms fixed step from menu virtual_40 @0x14083ecb3 (gated
   byte[settings_root+0x1c]) and game virtual_48 @0x14084d43a. */
struct c_ui_key_table_obj {
    uint8_t opaque_00[0x30];
    void **children_30;      /* +0x30 generic children ring (rows also pushed here) */
    int32_t child_cap_38;
    int32_t child_head_3c;
    int32_t child_count_40;
    uint8_t opaque_44[0x14]; /* +0x44..0x57 */
    void *selected_row_58;   /* +0x58 set by virtual_264 (0x1406eebe0): called via handler chain when a row child button is activated (button slot+0x90 impls 0x14024aa20/0x14024b720 call [handler50 vtbl+0x108] with r8=this button; generic forwarders walk button->row->key_table, find-by-pointer matches the ROW in +0x78 ring and stores it here). Consumer not yet found - candidate for capture-start logic */
    void **headers_60;       /* +0x60 category header elements ring buffer */
    int32_t header_cap_68;
    int32_t header_head_6c;
    int32_t header_count_70;
    void **rows_78;          /* +0x78 row elements ring buffer */
    int32_t row_cap_80;
    int32_t row_head_84;
    int32_t row_count_88;
};

/* UI traversal context passed as arg3 through element virtual_24/virtual_32
   chains. This struct is EMBEDDED at navigation-ctx +0x50 (see
   c_ui_navigation_ctx below): arg3 = navctx+0x50 in the slot-call sites of
   0x1401e5190/0x1401e52e0 (rdx = rbx+0x50), which is why ctx+0x190 aliases
   navctx+0x1e0 (focused element) and ctx+0x188 aliases navctx+0x1d8.
   Fields as seen from key_target.virtual_24 (0x1406ef180: focused element
   set while listening) and hud_marker.virtual_32 (0x14069f370: draw target
   at +0xd8, collection ptr at +0xe0). The +0xa8/+0xe0 pointee layout
   (array first-dword at +0x468 stride 16, count dword at +0x4e0) matches
   c_ui_draw_batch below, zero-initialised by 0x1406e8bc0. */
struct c_ui_traversal_ctx {
    uint8_t opaque_00[0xa0];
    uint8_t draw_target_a0[8]; /* +0xa0 address (lea, not deref) passed as rcx to draw helpers 0x1401bb320/0x1401d18a0 in generic element draw 0x1401df950 */
    void *collection_a8;     /* +0xa8 generic draw 0x1401df950: pointee has dword array at +0x468 (stride 16, first dword per entry passed to [0x140cec600]) and count dword at +0x4e0 */
    uint8_t opaque_b0[0x28]; /* +0xb0..0xd7 */
    uint8_t draw_target_d8[8]; /* +0xd8 address (lea) passed as rcx to 0x1401bb820/0x1401d1b60 in hud_marker virtual_32 (0x14069f370) - second draw-target pair on same ctx */
    void *collection_e0;     /* +0xe0 hud_marker32 playercircle branch: same pointee layout as +0xa8 (array +0x468 stride 16, count +0x4e0, per-entry [0x140cec600] call, flush [0x140ce71d0] once) */
    uint8_t opaque_e8[0xa0]; /* +0xe8..0x187 */
    void *hover_elem_188;    /* +0x188 cleared by generic element cleanup slot+0x10 (0x140242ce0) when it equals this; set alongside highlight (writer not yet found) */
    void *highlight_elem_190; /* +0x190 set to key_target this while listening (key_target.virtual_24), cleared when it stops */
    uint8_t opaque_198;
    uint8_t highlight_flag_199; /* +0x199 set 1 alongside highlight_elem_190 */
    uint8_t pad_19a[6];
    void *modal_elem_1a0;    /* +0x1a0 (= navctx+0x1f0) modal dialog element: dialog pulse virtual_24 (0x14025bb30) stores this when byte+0x81 (shown) is set, clears when hidden and equal; button step 0x1401e4f40 forwards slot+0xa8 here before focused highlight_elem_190 */
};

/* c_application inner object (embedded at c_application+0x13d0, vtable
   0x140b18980, size 0x9a58 per scalar-deleting dtor virtual_112 at
   0x14089c570: sized delete edx=0x9a58). Owns six state-object pointers
   (+0x9a20..+0x9a48) destroyed via their virtual_0 deleting dtors in
   0x14089ce60 (except +0x9a38, a 0xf0-byte object freed via 0x14017d3c0 +
   sized delete). Selector +0x9a50 (init 4 in ctor 0x14089c3d0) picks the
   active pair in the virtual_0..104 forwarder stubs (slot S -> state
   slot S+64 on [this+0x9a20], or [this+0x9a30] when selector==3 in the
   virtual_40 stub 0x14089c9c0; other stubs use the same two fields with
   their own compare). State transition fn 0x14089cc00 switches on
   +0x9a50 (0..4), destroys/moves +0x9a28->+0x9a20 etc, calls state
   slot+0x18 then slot+0x20, and zeroes global qword 0x140cfe3b8.
   Per-frame setup fn 0x140897330 (glViewport/clear/swap) ensures
   +0x9a20 via own slot+0x80 getter (0x1408974f0) and +0x9a30 via slot+0x78
   getter (0x140897290), deleting previous occupants, then calls slot+8
   on both. Factory own slot+0x88 (0x1408978c0) creates states id 1..5. */
struct c_application_inner {
    uint8_t opaque_00[0x9a20];
    void *state_9a20;        /* +0x9a20 primary state object (menu or game, via getter slot+0x80) */
    void *state_9a28;        /* +0x9a28 pending/next state, moved into +0x9a20 by transition fn 0x14089cc00 */
    void *state_9a30;        /* +0x9a30 secondary state object (via getter slot+0x78), selected when +0x9a50==3 */
    void *aux_9a38;          /* +0x9a38 0xf0-byte aux object */
    void *state_9a40;        /* +0x9a40 extra state object, destroyed in transition cases selector 0/1 */
    void *state_9a48;        /* +0x9a48 extra state object, destroyed in transition cases selector 2 */
    int32_t state_selector_9a50; /* +0x9a50 init 4 */
    int32_t field_9a54;      /* +0x9a54 set from 0x140174e40() return in ctor; sizeof = 0x9a58 */
};

/* UI navigation context, embedded in c_application_state_menu at +0xbd700.
   Helpers: axis step 0x1401e4920 (deadzone: squared len vs 0.3 at
   0x140bb4530, 0.25 at 0x140bb4518; second component multiplied by -1.0f
   const 0x140bb50b0), button step 0x1401e4f40, other-device step
   0x1401e5190, mouse-focus step 0x1401e52e0, collect 0x1401e4500,
   query 0x1401e46a0. The traversal ctx seen by element virtuals is the
   embedded struct at +0x50 (c_ui_traversal_ctx above): ctx+0x188 =
   prev_focused_1d8, ctx+0x190 = focused_1e0, ctx+0x199 = byte at +0x1e9.
   Slot calls from the helpers pass rdx = this+0x50 (traversal ctx) and
   r8 = this+0x490 (second embedded event ctx, opaque here). */
struct c_ui_navigation_ctx {
    uint8_t opaque_00[0x10];
    float pos_x_10;          /* +0x10 accumulated cursor/nav position (negated *0.5f in 0x1401e4500/0x1401e46a0 walks) */
    float pos_y_14;          /* +0x14 */
    uint8_t opaque_18[0x38]; /* +0x18..0x4f */
    struct c_ui_traversal_ctx traversal_50; /* +0x50 embedded; sizeof 0x1a8 -> ends +0x1f8 (its modal_elem_1a0 field is at navctx+0x1f0) */
    uint8_t opaque_1f8[0x290]; /* +0x1f8..0x487 */
    uint8_t press_edge_488;  /* +0x488 edge byte: 1e4f40 sets to (press==1), 1e52e0 same pattern */
    uint8_t opaque_489[7];
    uint8_t event_ctx_490[0x10]; /* +0x490 lea target passed as r8 to focused-element slot calls (0x78/0x80/0x88/0x90/0xa8/0xb0) */
};

/* Main-menu UI root element (c_ui_main_menu_interface), alloc 0x128 inline
   in menu virtual_16 at 0x14083aa3d, final vtable 0x140b9ecf8 (build
   virtual_8 0x140704db0, pulse virtual_24 0x140706140). Inline ctor sets
   floats +0x10/+0x14=-1.0f, +0x18=4, word+0x1c=1, +0x28=1.0f, zeroed
   children ring at +0x30, word+0x48=0x0101, handler50+0x50=0, +0x58=0,
   byte+0x11c=1, +0x120=virtual_16 arg2. Pushed into navctx ring at
   menu+0xbd730, built via slot+8, parent [root+0x20]=menu+0xbd700.
   virtual_24 lerps floats +0x108..+0x118 toward targets chosen by dword
   +0x58 (0..5) and writes them (some minus consts) to dword+0xc of
   children at +0x68/+0x70/+0x78/+0x98/+0x100. Slot+0xa0 is the generic
   forwarder (no tree-walk override on this vtable); root's own handler_50
   is never set (build sets handler_50=root on its 18 children only), and
   keyboard dispatch does NOT route through root: menu virtual_72 loads
   the focused element [menu+0xbd8e0] (= navctx+0x1e0) directly. */
struct c_ui_main_menu_interface {
    uint8_t opaque_00[0x30];
    void **children_30;      /* +0x30 ring buffer */
    int32_t child_cap_38;
    int32_t child_head_3c;
    int32_t child_count_40;
    uint8_t opaque_44[4];
    uint16_t flags_48;       /* +0x48 init 0x0101 (bytes +0x48/+0x49 = 1/1) */
    int32_t field_4a;        /* +0x4a init 0 */
    void *handler_50;        /* +0x50 generic element handler ptr, init 0 */
    int32_t state_58;        /* +0x58 fade-state selector in virtual_24 (0..5 bitmask-like), init 0 */
    uint8_t opaque_5c[0xc];  /* +0x5c..0x67 */
    void *child_68;          /* +0x68 settings root ([menu+0xbdbb8] copied from here at 0x14083ab65); slot+0x128 via helper 0x1406fdb70 when view==1 in set_active_view */
    void *child_70;          /* +0x70 fade target child ([child+0xc] written in virtual_24); byte+0x5c = (view==0) in set_active_view */
    void *child_78;          /* +0x78 fade target child; slot+0x128 iff view==2 in set_active_view */
    void *child_80;          /* +0x80 slot+0x128 iff view==3 in set_active_view */
    void *child_88;          /* +0x88 slot+0x128 iff view==13 (0xd); state13 tail calls 0x1405fa570 on it */
    void *child_90;          /* +0x90 slot+0x128 iff view==14 (0xe); state15 tail calls 0x1406001a0 on it */
    void *child_98;          /* +0x98 load_game_view (vtable 0x140b81d10, alloc 0xa0 inline in root build @0x1407053f7, stored [r15+0x98] @0x1407054b8 via wrapper 0x1408fade0; byte+0x88 = (view==4) in set_active_view - NOTE: byte+0x88 is target+0x88 of load_game_view pulse (fade gate), NOT slot+0x128, so load_game_view virtual_296 fires ONLY when view==5 via the +0xa0 child path below) */
    void *child_a0;          /* +0xa0 slot+0x128 iff view==5; state5 tail calls 0x140264af0(rcx=[root+0xa0], rdx=[[[root+0x98]+0x98]+0xa0]) */
    void *child_a8;          /* +0xa8 slot+0x128 iff view==6; state6 tail: two empty-filter set-texts (0x140702740) on [[+0xa8]+0x88]/[+0x90] */
    void *child_b0;          /* +0xb0 slot+0x128 iff view==7 in set_active_view */
    void *child_b8;          /* +0xb8 slot+0x128 iff view==8 in set_active_view */
    void *child_c0;          /* +0xc0 slot+0x128 iff view==9 in set_active_view */
    void *child_c8;          /* +0xc8 slot+0x128 iff view==10 (0xa) in set_active_view */
    void *child_d0;          /* +0xd0 slot+0x128 iff view==16 (0x10) in set_active_view */
    void *child_d8;          /* +0xd8 slot+0x128 iff view==17 (0x11) in set_active_view */
    void *child_e0;          /* +0xe0 slot+0x128 iff view==11 (0xb) in set_active_view */
    void *child_e8;          /* +0xe8 slot+0x128 iff view==18 (0x12) in set_active_view */
    void *child_f0;          /* +0xf0 slot+0x128 iff view==14 (0xe), r8b=1 in set_active_view head */
    void *child_f8;          /* +0xf8 slot+0x128 iff view==12 (0xc) in set_active_view */
    void *pulse_counter_100; /* +0x100 pulse fade target child in virtual_24; byte+0x78 = (view==0) */
    float fade_108;          /* +0x108 lerped float A */
    float fade_10c;          /* +0x10c lerped float B */
    float fade_110;          /* +0x110 lerped float C */
    float fade_114;          /* +0x114 lerped float D */
    float fade_118;          /* +0x118 lerped float E */
    uint8_t byte_11c;        /* +0x11c init 1 */
    uint8_t pad_11d[3];
    void *ctx_120;           /* +0x120 virtual_16 arg2 stored at inline ctor; sizeof = 0x128 */
};

/* Draw-batch object pointed to by traversal-ctx +0xa8 (generic draw
   0x1401df950) and +0xe0 (hud_marker virtual_32). Zero-initialised (and
   float defaults set past +0x708) by 0x1406e8bc0, called on a stack temp
   from menu render virtual_56 (0x140840690) before 0x1406cd0b0; matching
   temp dtor is 0x1406e9430. Three read-only executors exist: pair A
   0x1401bb320 (draw-target = ctx+0xa0 lea, batch = [target+8]): begin
   call [0x140ce71d0](ecx=[batch+0x50]), per entry call [0x140ce6da0]
   (ecx=dword [batch+0x468+16*i]), tail-jmp [0x140ce71b8]; pair B
   0x1401bb820 (target = ctx+0xd8 lea) same loops, tail [0x140ce71b8]
   then jmp [0x140ce7030]; generic draw 0x1401df950 inlines the pair-A
   loop calling [0x140cec600] per entry + flush [0x140ce71d0] ecx=0.
   All loops use UNSIGNED count compare with NO clamp. Layout note:
   records at +0x468 stride 16 put entry 7's second qword at +0x4e0 (the
   count dword), so count <= 7 keeps entries and count disjoint. Writer
   search CLOSED (2026-12-09): whole-.text disp32 store census (89/88/c7,
   incl. SIB forms) finds writers of +0x468/+0x4e0 ONLY in batch ctor
   0x1406e8bc0 (zeroing) and temp dtor 0x1406e9430; lea-base()+0x468 sites
   are all unrelated objects. The fnptr globals are GL extension pointers
   loaded by wglGetProcAddress in 0x1409995e0: [0x140cec600]=
   glDisableVertexAttribArray, [0x140ce6da0]=glEnableVertexAttribArray,
   [0x140ce71d0]=glUseProgram, [0x140ce71b8]=glUniformMatrix4fv,
   [0x140ce7030]=glUniform1i - so records are vertex-attrib enable indices
   and every executor loop is dead while count stays 0 (ctor-initialised).
   Last field written by ctor is +0x980 qword; sizeof >= 0x988.
   Quad ring RESOLVED (2026-12-08): a SEPARATE ring at +0x558 (buffer,
   cap +0x560, head +0x564, count +0x568; entry stride 0x3c) is appended
   by 0x140675a50 and drained per quad by 0x140688730 from 0x1406e24b0;
   builder object (embedded at renderer+0x4e0 in 0x1406e24b0) holds the
   batch ptr at +0x08 and uniform ptrs with GL ids at [ptr+8] from +0x10
   to +0x98. 0x140688470 executes the records loop then sets up GL state. */
struct c_ui_draw_batch {
    uint8_t opaque_00[0x468];
    uint8_t records_468[0x78]; /* +0x468..0x4df: 16-byte records, first dword read per entry (0x1df950: ecx = dword [r14+rax*8+0x468], rax=2i) */
    int32_t count_4e0;         /* +0x4e0 loop bound in generic draw 0x1401df950 and hud_marker32; zeroed by 0x1406e8bc0 at 0x1406e8fb5 */
    uint8_t opaque_4e4[0x74]; /* +0x4e4..0x557 */
    void *quad_buffer_558;     /* +0x558 quad ring buffer (stride 0x3c); grown by 0x1408e3f60 via append 0x140675a50 */
    int32_t quad_cap_560;      /* +0x560 */
    int32_t quad_head_564;     /* +0x564 */
    int32_t quad_count_568;    /* +0x568 ring count */
    uint8_t opaque_56c[0x7c]; /* +0x56c..0x5e7 */
    uint8_t tail_5e8[0x20];    /* +0x5e8 32-byte tail subobject (ctor 0x1406e9350; 0x1406e19e0 copies 32B here from a stack arg) */
    uint8_t opaque_608[0x380]; /* +0x608..0x987; sizeof = 0x988 */
};

/* Simulation HUD keypad element pointed to by [sim+0x3c38]: alloc 0x108 in
   c_game_state_simulation.virtual_8 (ctor 0x140360bc0, final vtable
   0x140b616a8; slot+8 build 0x140360cc0 = c_ui_button_keypad_input, slot+0x128
   = visibility setter 0x140251420). Ctor zeroes word+0x80 (bytes +0x80/+0x81)
   and sets ids +0xf4=5/+0xf8=4/+0xfc=6, word+0x100=0x0101. Slot+0x128 impl
   0x140251420 stores its dl arg at +0x81 unconditionally (and clears +0x80 on
   change when r8b); sim virtual_32 calls it with edx=0 at 0x1407acb89. The
   keyboard poller 0x140947ad0 gates its hotkey loop (entries 48..95) on
   byte[elem+0x81]==0 (cmp at 0x140947e5b). */
struct c_ui_sim_keypad_elem {
    uint8_t opaque_00[0x80];
    uint8_t reset_80;        /* +0x80 cleared by 0x140251420 on visible-state change (r8b path) */
    uint8_t visible_prev_81; /* +0x81 last slot+0x128 dl arg; poller gate byte */
    uint8_t pad_82[0x72];    /* +0x82..0xf3 */
    int32_t id_f4;           /* +0xf4 init 5 */
    int32_t id_f8;           /* +0xf8 init 4 */
    int32_t id_fc;           /* +0xfc init 6 */
    uint16_t flags_100;      /* +0x100 init 0x0101 */
    uint8_t pad_102[6];      /* sizeof = 0x108 */
};

/* Settings-view panel fields (c_ui_main_menu_settings_view, build
   0x1406fbd80): key_target child stored at +0x78 (0x1406fd3e8); panel label
   element (alloc 0x70, final vtable 0x140b5cc68, colour dword+0x60=
   0xeb141616, byte+0x6c=0 at build) stored at +0x88 (0x1406fcc3d); panel
   element stored at +0xb0 (0x1406fd208) whose child button callback is
   0x1406fe6d0 (hide). Show/hide callbacks 0x1406fe6a0/0x1406fe6d0 (ctx =
   settings view this, stored at button+0xe0) toggle byte+0xb8, the +0x88
   element's bytes +0x6c/+0x1c, and [this+0xb0] visibility via slot+0x128
   (dl=1 shown / dl=0 hidden, r8=0). Neither callback writes key_target
   listening (+0x88 on the key_target object). */
struct c_ui_settings_view_panel_fields {
    uint8_t opaque_00[0x78];
    void *key_target_78;     /* +0x78 c_ui_main_menu_settings_view::key_target* */
    uint8_t opaque_80[8];
    void *panel_label_88;    /* +0x88 label element toggled by 0x1406fe6a0/6d0 */
    void *elem_90;           /* +0x90 mode-change toast element (alloc 0xe8 ctor 0x14025b1c0, lang 558/559), stored 0x1406fcce9: SHOWN by 0x1406feb80 (segmented value [this+0x60] 0..4 -> lang 564..568 text via 0x14025bda0 colour 0xffe6e6e6, byte+0xb8=1, slot+0x128 dl=1), HIDDEN by apply fn 0x1406fe940 tail (slot+0x128 dl=0) */
    void *unbind_msg_a_98;   /* +0x98 slot-A unbind-confirm message element (alloc 0xe8, ctor 0x14025b1c0, final vtable 0x140b18eb0, slot+0x128 = visibility setter 0x140251420): sub-buttons at +0xd0 (callback 0x1406fe1f0: entry+0x28=106/+0x30=9, row refresh slot+0x140, hide) and +0xd8 (callback 0x1406fe400: hide only); shown by cross-A callback 0x1406fe290 */
    void *unbind_msg_b_a0;   /* +0xa0 slot-B unbind-confirm message element (same ctor/vtable): sub-buttons +0xd0 (callback 0x1406fe460: entry+0x38=49 ONLY - kind +0x40 left stale, cf. per-entry ctor at 0x140218880 writing qword +0x40=-1) and +0xd8 (callback 0x1406fe650: hide only); shown by cross-B callback 0x1406fe4e0 */
    void *elem_a8;           /* +0xa8 third confirm-dialog element (same ctor/vtable 0x140b18eb0, lang 542/550), stored 0x1406fd036, ctor flags byte+0xe0=1/byte+0xe1=1 (both buttons built): d8-child callback 0x1406fe700 (40 B cancel-shape hide), d0-child gets only id copy [settings+0x134]->+0x90 and NO callback fn (point ctor zeroes it) - tick/confirm press is a no-op; DEAD confirmed 2026-12-09: wide scan (scan38 C: load disp32 0xa8 in 0x1406e0000-0x140720000 followed <=96B by call128 disp32) hits only fcn 0x1406f2060 @0x1406f2603 (tab's own child+0xa8), continuation @0x1406fdad2 (axis-row slot+0x128 setter) and 0x1406fe700 itself (hide); tab builds' [.+0xa8] loads are the tabs' own fields */
    void *panel_elem_b0;     /* +0xb0 element shown/hidden via slot+0x128 */
    uint8_t panel_shown_b8;  /* +0xb8 1 after 0x1406fe6a0, 0 after 0x1406fe6d0 */
    uint8_t pad_b9[7];
    void *gfx_tab_c0;        /* +0xc0 graphics_tab (vtable 0x140b4ce28; build 0x1406f0200, pulse 0x1406f18a0, scale 0x1406f19b0): mode-selector thunk 0x1406fdfd0 sets its byte+0x5a; apply fn 0x1406fe940 mode0 calls 0x1406f3d40 then 0x1406f2060 on it */
    void *audio_tab_c8;      /* +0xc8 audio_tab (vtable 0x140b758e8; build 0x1406f4070, pulse SHARED 0x1406f4720 with controls, scale 0x1406f47f0): selector 0x1406fe010; apply mode1 calls 0x1406f48e0 */
    void *controls_tab_d0;   /* +0xd0 controls_tab (vtable 0x140b8b978, alloc 0x2f18, key table embedded +0xb0): selector 0x1406fe050; apply mode2 resets defaults */
    void *general_tab_d8;    /* +0xd8 general_tab (vtable 0x140af3410; build 0x1406f5a70, pulse 0x1406f6820, scale 0x1406f68f0): selector 0x1406fe090; apply mode3 writes values defaults then 0x1406f6aa0 */
    void *language_tab_e0;   /* +0xe0 language_tab (vtable 0x140b1d6b0; build 0x1406f9840, pulse 0x1406fa110, scale 0x1406fa1f0): selector 0x1406fe0d0 sets mode dword+0x60=4; apply mode4 sets pending-language state on arg4 object */
    /* mode dword +0x60 (0..4) is written ONLY by the five selector thunks above (not afl starts: 0x1406fdfd0/fe010/fe050/fe090/fe0d0, each ~0x40 B: sets its tab's byte+0x5a=1, others 0, [this+0x60]=mode) - also the only writer shape missed by earlier C7-imm scans (imm in c7 dword store at thunk tail). sizeof = 0xe8 */
};

/* Input queues object embedded at frame_ctx+0x908 (ctor 0x140195560 from
   base ctor 0x1401bc440; reset 0x1401bc010; drained by 0x1409495c0).
   8 joystick slots stride 0x58 (presence byte +0x00 written by
   mm_platform_api v0 0x1401be480, axes/buttons by v16 0x1401be690);
   opaque region +0x2c0..+0x360 holds prev-mouse pair (+0x2c0/+0x2c4
   floats, cursor cb 0x1401bd000), held other-device bytes at +0x2c8
   (button cb 0x1401bd0d0 writes byte[queues+0x2c8+internal_code] for
   remapped mouse codes 0..7) and the
   5 axis-pair structs (stride 0x18 at +0x2d0 per ctor) - exact split
   unverified; 8 ring containers {buffer+0x00, cap+0x08, head+0x0c,
   count+0x10} stride 0x18 at +0x360..+0x408 (entry strides 4/8/8/8/
   8/12/8/8 in drain order Q1..Q8 - Q6 corrected 2026-12-09: drainer
   indexes [buf+idx*12], producer pushes 3 dwords; Q5/Q7/Q8 have NO
   producer found whole-.text (frame-offset lea census) and dispatch to
   noop vtable slots in menu+game states - likely dead legacy queues);
   axis-coalesce floats at +0x48c/
   +0x490 and int at +0x494 accumulated by cursor/scroll callbacks
   0x1401bd000/0x1401bd210. sizeof modelled 0x498 (last field end). */
/* Joystick slot in queues, stride 0x58 (8 slots). Presence byte +0x00
   written by mm_platform_api::virtual_0 (0x1401be480: poller mode 0 result,
   and byte+0x01 cleared to 0 whenever presence changes); byte+0x01 is the
   second gate byte required (both nonzero) by drainer Q5/Q6 dispatches and
   re-set per-slot by the Q6 fallback scan in drainer 0x1409495c0
   (byte[queues+1+k*0x58]=1). Axes floats +0x08[8] written by virtual_16
   (0x1401be690) from poller mode-1 axes (count capped 8, zero-filled when
   absent/failing). Previous-button bytes +0x28[48]: virtual_16 buttons
   phase (poller mode 2) compares each polled button byte vs the stored
   byte here, on change pushes {dev,code,pressed} stride-12 entries into
   Q6 ring (frame+0xcf8 = queues+0x3f0, grow 0x1408e5170) and stores the
   new byte - the Q6 PRODUCER (2026-12-09; frame+0xcf8 lea census whole
   .text = this single site 0x1401be8cf plus unrelated). 0x28+48 = 0x58. */
struct c_input_joy_slot {
    uint8_t present_00;        /* +0x00 device present */
    uint8_t ready_01;          /* +0x01 gate byte (cleared by presence poll on change; set by drainer fallback) */
    uint8_t pad_02[6];
    float axes_08[8];          /* +0x08 normalised axes (virtual_16 mode-1 copy) */
    uint8_t prev_buttons_28[48]; /* +0x28 previous polled button bytes (virtual_16 mode-2 compare/store) */
};

struct c_input_queues {
    struct c_input_joy_slot joy_slots[8];       /* +0x000..+0x2c0 */
    uint8_t opaque_2c0[0xa0];         /* +0x2c0..+0x360 prev-mouse/held/axis pairs */
    struct c_ui_ring_container ring_q1_360;  /* +0x360 stride-4 entries */
    struct c_ui_ring_container ring_q2_378;  /* +0x378 stride-8 (code,press) */
    struct c_ui_ring_container ring_q3_390;  /* +0x390 stride-8 */
    struct c_ui_ring_container ring_q5_3a8;  /* +0x3a8 stride-8 {dev,code} index-gated on joy-slot bytes [slot]/[slot+1] both nonzero -> inner slot+0x28 -> state slot+0x68 (NOOP in menu vtable 0x140b4da60 and game vtable 0x140b104a0). No producer found (frame+0xcb0 lea census: only unrelated owners) - likely dead queue */
    struct c_ui_ring_container ring_q7_3c0;  /* +0x3c0 stride-8 {a,b} -> inner slot+0x40 -> state slot+0x80 (NOOP in menu+game vtables; r9=queues+0x2d0 axis pairs). No producer found (frame+0xcc8 lea census: only unrelated) - likely dead */
    struct c_ui_ring_container ring_q8_3d8;  /* +0x3d8 stride-8 {a,b} -> inner slot+0x60 -> state slot+0xa0 (NOOP in menu+game vtables; r8=queues+0x350 mouse struct). No producer found (frame+0xce0 lea census: only unrelated) - likely dead */
    struct c_ui_ring_container ring_q6_3f0;  /* +0x3f0 entry stride 12 {dev,code,pressed01} (drainer: rdx=idx*3, [buf+rdx*4]) PRODUCER mm_platform_api::virtual_16 (0x1401be690) buttons phase, grow 0x1408e5170; -> inner slot+0x38 -> state slot+0x78 */
    struct c_ui_ring_container ring_q4_408;  /* +0x408 stride-8 */
    uint8_t held_key_420[0x6c];       /* +0x420..+0x48c held keyboard bytes indexed by internal code 0..104 (frame+0xd28): key callback 0x1401bc790 shared tail writes (action==1) at 0x1401bcc2f; codes are the 0x140212460 formatter domain, produced by the GLFW->internal translation at 0x1401bc7e4 (byte table 0x1401bce3c + dword table 0x1401bcc94, full map in worker-C/q2key_map.txt) */
    float axis_float_48c;             /* +0x48c cursor/scroll coalesce x */
    float axis_float_490;             /* +0x490 cursor/scroll coalesce y */
    int32_t axis_int_494;             /* +0x494 */
};                                    /* sizeof 0x498 */

/* Language source-ring entry, stride 0x48 (push helper grow 0x1408e2360,
   clear 0x1408aded0, slot math lea rcx,[rdx+rdx*8] + buf+rcx*8 at both).
   PRODUCER FOUND 2026-12-09: callback 0x1406fb2e0 (NOT an afl entry start -
   sits in the afl gap between builder 0x1406fa300 end and rebuild
   0x1406fb620; deliberately not in SYMBOLS-C.txt) pushes one entry per
   enumerated item when builder 0x1406fa300 registers the async enumeration
   via 0x1401f7560(this=tab+0x100, desc, callback=0x1406fb2e0, ctx=tab);
   Steam completion trampoline 0x1401f7320 (also not an afl start) builds a
   local stride-0x2630 ring (grow 0x1408f1500) from the call result and
   tail-calls [enum+0x00](local_ring, enum+0x08 ctx=tab) at its tail
   (pdc line ~193, paginating at count==50 via [enum+0x40]++ ->
   0x1401f7560 again). Callback gates each enum entry on Steam vcall +0x240
   result & 4, reads its name via vcall +0x248 into a 0x200 stack buffer,
   then pushes: grow when count==cap (newcap max(cap*2,32) via 0x1408e2360),
   slot=(head-1+newcount)/cap. Builder callers (e8 census): virtual_16
   @0x14083ab84, virtual_40 Steam-async success @0x14083f4ac, virtual_176
   case 60 @0x140841ec5 + one more case @0x140842452 - event-driven, not
   per-frame. No clear precedes the push, so entries accumulate until the
   pulse rebuild consumes+clears them (duplicate-append risk if builder
   runs twice while the tab is hidden - unverified at runtime). */
struct c_ui_language_source_entry {
    /* +0x00 MSVC string: enumerated name (callback temp built from the
       0x200 name buffer, strlen loop, then moved into the entry; temp left
       SSO-empty). Rebuild copies it out via 0x1408dcc90 and appends
       "/language.xml" / "/language.tsv" existence checks. */
    uint8_t name_str_00[0x20];
    int32_t field_20;          /* +0x20 written from callback stack dword var_30h (zero-inited); semantics unverified */
    uint8_t pad_24[4];
    uint16_t field_28;         /* +0x28 word written 0, then 0x100 (pdc) - unverified */
    uint8_t pad_2a[6];
    /* +0x30 second string buffer ptr + +0x38 length qword (the only
       directly-evidenced accesses): SSO-inited in push (0x14017b550 at
       entry+0x30), assigned from a temp built from the enum entry's
       string at enum_entry+0x18 (0x14017b4a0 temp); clear 0x1408aded0
       frees qword[entry+0x30] via 0x1409b6ac0 then zeroes qword+0x38. */
    void *field2_buf_30;
    uint64_t field_38;         /* +0x38 length qword: callback writes dword from temp var_60h (string length); zeroed by clear after free */
    void *enum_first_qword_40; /* +0x40 = enum entry first qword [r12] (id/handle-ish, semantics unverified); sizeof = 0x48 */
};

/* Async enumeration object embedded at language_tab+0x100 (size 0x68).
   Starter 0x1401f7560(this, desc, callback, ctx): copies desc string ring
   into +0x48 via descriptor copy 0x1401f7160(this+0x48, desc - entries
   stride 0x10 {string at +0, len dword at +8}, copy grows via 0x1408e14a0),
   stores callback/ctx at +0x00/+0x08, resolves a Steam handle into +0x38
   (-1 = none/done), registers SteamAPI_RegisterCallResult(+0x10 subobj,
   handle) with trampoline field +0x30 = 0x1401f7320 and self ptr +0x28.
   Builder uses the +0x38/+0x40 fields directly via tab offsets
   ([tab+0x138]!=-1 check + vcall+0x98 in builder, then sets handle=-1,
   page dword [tab+0x140]=1); callback tail clears byte[tab+0x70] when
   handle==-1 (enumeration finished). Trampoline paginates: call-result
   count==50 -> [this+0x40]++ and re-starts via 0x1401f7560. */
struct c_ui_language_enumeration {
    void *callback_00;         /* +0x00 = 0x1406fb2e0 (language push callback) */
    void *ctx_08;              /* +0x08 = language tab */
    uint8_t callresult_10[0x10]; /* +0x10 Steam call-result registration subobject */
    void *handle_20;           /* +0x20 Steam call handle (also stored at +0x38) */
    void *self_28;             /* +0x28 = enum object self ptr */
    void *handler_30;          /* +0x30 = 0x1401f7320 trampoline */
    void *handle_38;           /* +0x38 handle, -1 = none (tab+0x138) */
    int32_t page_40;           /* +0x40 page counter, init 1 by builder (tab+0x140), ++ per 50-result page in trampoline */
    uint8_t pad_44[4];
    /* +0x48 descriptor string ring (stride 0x10 entries), copied in by
       0x1401f7160; ring header {buf+0x48, cap+0x50, head+0x54, count+0x58} */
    void *desc_buf_48;
    int32_t desc_cap_50;
    int32_t desc_head_54;
    int32_t desc_count_58;
    uint8_t pad_5c[0xc];       /* sizeof = 0x68 */
};

/* Language tab element (alloc 0x168 in settings build, ctor 0x1406f9690,
   vtable 0x140b1d6b0; build 0x1406f9840, pulse 0x1406fa110, scale
   0x1406fa1f0, per-pulse rebuild 0x1406fb620). Only evidenced offsets
   named. flag_c4 is the permanent "extended tab" mode bit: set once from
   settings byte+0x80 (root build imm store 0x140705038 = 1) via ctor arg,
   NEVER cleared anywhere (scan42: settings-range +0xc5 accesses = 0,
   +0xc4 stores = ctor only). It gates extended-child creation in build,
   scale propagation to children +0x80/+0x88/+0x90/+0x98/+0xb8 in
   0x1406fa1f0, [settings+0x108] show in mode4 in 0x1406fd5c0, and the
   source-ring consumption in 0x1406fb620 - clearing it post-build would
   break scale/visibility of the already-built children, so any
   rebuild-once optimisation needs its own dirty byte (e.g. +0xc5). */
struct c_ui_language_tab {
    uint8_t opaque_00[0x60];
    void *child_60;            /* +0x60 scaled unconditionally in virtual_240 */
    void *child_68;            /* +0x68 scaled (0 when byte+0x70==0) */
    uint8_t byte_70;           /* +0x70 scale gate for child_68 */
    uint8_t pad_71[0x17];
    void *child_88;            /* +0x88 extended child (lang533, created iff flag_c4) */
    uint8_t opaque_90_pre[0x30]; /* +0x90..+0xbf children +0x90/+0x98/+0xa0/+0xa8/+0xb0 per scale/rebuild/build refs */
    float fade_target_c0;      /* +0xc0 pulse lerp target (0x1406fa110) */
    uint8_t flag_c4;           /* +0xc4 permanent extended-tab mode bit (above); +0xc5..+0xc7 unused padding (scan42 settings-range accesses: 0) */
    uint8_t pad_c5[3];
    int32_t ctor_arg_c8;       /* +0xc8 stack-arg dword from ctor caller (passed to per-language elem ctor 0x1406f8a90 in rebuild) */
    int32_t ctor_arg_cc;       /* +0xcc stack-arg dword from ctor caller (same) */
    void *ptr_d0;              /* +0xd0 passed by value into language_option_build_helper 0x1406f9320 struct in rebuild */
    uint8_t opaque_d8[0x10];   /* +0xd8..+0xe7 (+0xe0 dword read in rebuild) */
    /* source ring consumed ONCE by rebuild 0x1406fb620 then cleared via
       0x1408aded0 at its tail (entries stride 0x48, string at entry+0x30
       freed on clear); ctor zeroes buf/cap/count at 0x1406f97c5..d2;
       PRODUCER FOUND 2026-12-09: async enumeration callback 0x1406fb2e0
       pushes entries during builder 0x1406fa300 (see
       c_ui_language_source_entry above) - the lea-cached ring base
       (rbx=tab+0xe8 at 0x1406fb473, in the afl gap) is why disp32 censuses
       in the settings range missed it */
    void *src_entries_e8;      /* +0xe8 source entry buffer (stride 0x48) */
    int32_t src_cap_f0;        /* +0xf0 ring capacity (divisor) */
    int32_t src_head_f4;       /* +0xf4 ring head */
    int32_t src_count_f8;      /* +0xf8 ring count (loop bound in rebuild) */
    uint8_t pad_fc[4];
    struct c_ui_language_enumeration enumeration_100; /* +0x100 async enumeration object (sizeof 0x68 -> tab ends 0x168) */
};

/* Gamepad/joystick device slot, stride 0xa8 in global array 0x140ceda78
   (count dword 0x140ced670; slots also mirrored into queues joy_slots).
   Polled by mm_platform_api::virtual_0 (presence, mode 0) and virtual_16
   (fill, modes 1 then 2) via poll fn 0x140092f80; torn down by
   0x140092430 on disconnect. Slot object size 0xa8 (teardown memsets it).
   +0x88 != 0 selects the DirectInput-style COM device branch (vtable
   +0x48 GetDeviceState-sized 0x50 buffer, +0x38/+0xc8 acquire/release-ish,
   +0x40/+0x10 teardown slots); == 0 selects the XInput branch via fnptr
   global [0x140cef3b8](index=[slot+0x90], state buf) where
   ERROR_DEVICE_NOT_CONNECTED (1167) triggers teardown 0x140092430. */
struct c_gamepad_device_slot {
    int32_t present_00;        /* +0x00 nonzero = device present (callers cmp [slot],0 before polling) */
    uint8_t opaque_04[4];
    float *axes_08;            /* +0x08 normalised axis floats (XInput: LX,-LY,RX,-RY,LT,RT) */
    uint8_t opaque_10[8];
    uint8_t *buttons_18;       /* +0x18 per-button bytes */
    int32_t button_base_20;    /* +0x20 button index base for the dpad group (XInput buttons 10..13; DI type-3 packets) */
    uint8_t *raw_buttons_28;   /* +0x28 raw packed button bytes */
    int32_t field_30;          /* +0x30 used in virtual_16 button-count index math (edi = base_20 + field_30*4) */
    void *alloc_38;            /* +0x38 freed by teardown 0x140092430 */
    uint8_t opaque_40[0x38];   /* +0x40..+0x77 */
    void *descriptors_78;      /* +0x78 DI element descriptor array {offset,type} stride 8 */
    int32_t descriptor_count_80; /* +0x80 descriptor count */
    uint8_t opaque_84[4];
    void *di_device_88;        /* +0x88 DirectInput-style device COM ptr; 0 = XInput branch */
    int32_t xinput_index_90;   /* +0x90 XInput user index passed to [0x140cef3b8] */
    uint8_t opaque_94[0x14];   /* +0x94..+0xa7; sizeof = 0xa8 */
};

/* Debuff icon container child of hud_stats (build 0x1405c2ac0 zeroes
   +0x58..+0xa8, creates icons alloc 0xb0 (8 named alloc sites in build pdc; 11 qword slots zeroed) "fire"/"oxygen"/"cold"/
   "high_pressure"/"cold"/"heater"/"radiation"); pulse virtual_24
   (0x1405c3000) calls generic update then lerps each icon +0x8 float
   toward its ring index i. Ring at +0xb0 {buffer+0xb0, cap+0xb8,
   head+0xbc, count+0xc0}; scale virtual_240 (0x1405c3080) iterates a
   FIXED array this+0x58..+0xb0 step 8 (different storage than pulse ring). */
struct c_ui_hud_debuff_container {
    uint8_t opaque_00[0x58];
    void *icons_58[11];          /* +0x58..+0xaf fixed array (build zeroes qwords +0x58..+0xa8); scale iterates this+0x58..+0xb0 step 8 */
    void **ring_buf_b0;          /* +0xb0 pulse ring buffer */
    int32_t ring_cap_b8;         /* +0xb8 divisor in div at 0x1405c303e */
    int32_t ring_head_bc;        /* +0xbc head added to i before div */
    int32_t ring_count_c0;       /* +0xc0 loop bound */
};

/* HUD stat bar (build 0x1405c2270, base 0x1402511c0, children
   "main_ui_circle"). Pulse virtual_24 (0x1405c2750) decrements
   dword+0xa8 countdown after base pulse; virtual_304 (0x1405c26e0)
   forwards scale slot+0xf0 to children +0x88/+0x90 and +0x98 if nonnull. */
struct c_ui_hud_stat_bar {
    uint8_t opaque_00[0x88];
    void *child_88;              /* +0x88 scaled unconditionally in virtual_304 */
    void *child_90;              /* +0x90 scaled unconditionally */
    void *child_98;              /* +0x98 scaled if nonnull */
    uint8_t opaque_a0[8];
    int32_t countdown_a8;        /* +0xa8 decremented per pulse while nonzero */
};

/* Main-menu default view (pulse 0x140700310): byte+0x5c fade target,
   float+0x58 fade value, byte+0x68 clock/released gate (cmp at
   0x14070038d), text element ptr at +0xc0 whose MSVC string is at
   +0x58 with cached length dword at +0x60 (released branch compares
   len 24 then string 0x1409a1850 before assigning; clock branch
   assigns unconditionally via 0x140246f00). */
struct c_ui_main_menu_default_view {
    uint8_t opaque_00[0x58];
    float fade_58;               /* +0x58 */
    uint32_t fade_byte_5c;       /* +0x5c byte compared vs 0 */
    uint8_t opaque_60[8];
    uint32_t clock_gate_68;      /* +0x68 dword; byte cmp at 0x14070038d */
    uint8_t opaque_6c[0x54];
    void *text_elem_c0;          /* +0xc0 clock/label element; string at elem+0x58, len at elem+0x60 */
};

/* HUD debuff icon (alloc 0xb0, ctor 0x1405c2780 final vtable
   0x140af0e30; build virtual_8 0x1405c28a0, scale virtual_304
   0x1405c2a70). float+0x08 is the fade/position value written ONLY
   by container pulse 0x1405c3000 (lerp toward ring index i) and by
   ring insert in set-active 0x1405c30f0 (seed (count-1)*-0.14f);
   NO slot in debuff vtable 0x140af0e30 reads +0x08/+0x0c (pulse
   slot+0x18 = base 0x140251370) - generic update 0x1401df890 never
   touches +0x08 (only +0x10/+0x14 inherit). */
struct c_ui_hud_debuff_icon {
    uint8_t opaque_00[8];
    float fade_08;               /* +0x08 container-lerped value; unread by own slots */
    uint8_t opaque_0c[0xa4];
};

/* Env-mod selector / mods selector filtered-search view state
   (pulses 0x1405f8f10 env, 0x1405ff8d0 mods): dword+0x198/+0x19c
   (env) state pair, filtered string at +0x1a0 len+0x1a8, pending
   count +0x108 gates 0x1405fd380; mods uses +0x1a0/+0x1b0 pair
   analogously (pulse reads [[this+0x128]+0xa0] / [[this+0x180]+0x78]). */
struct c_ui_filtered_search_view {
    uint8_t opaque_00[0x108];
    int32_t pending_count_108;   /* +0x108 >0 gates tail callee (0x1405fd380 env) */
    uint8_t opaque_10c[0x8c];
    int32_t search_state_198;    /* +0x198 (env) */
    int32_t search_state_prev_19c; /* +0x19c */
    void *filtered_buf_1a0;      /* +0x1a0 filtered MSVC string buffer */
    int32_t filtered_len_1a8;    /* +0x1a8 */
};

/* File-grid search view (pulse 0x140254060): state pair
   +0x120/+0x124, filtered string +0x128 len+0x130, countdown
   dword+0xd0 decremented per pulse, source [[this+0x100]+0x78]. */
struct c_ui_file_grid_view {
    uint8_t opaque_00[0xd0];
    int32_t countdown_d0;        /* +0xd0 */
    uint8_t opaque_d4[0x4c];
    int32_t search_state_120;    /* +0x120 */
    int32_t search_state_prev_124; /* +0x124 */
    void *filtered_buf_128;      /* +0x128 */
    int32_t filtered_len_130;    /* +0x130 */
};

/* Script-tab (microprocessor/playlist editors) pulse state
   (0x140642870 / 0x14065ffc0 share the shape): base pulse
   0x140251370, fade timer float+0xc4 decaying by 1/60
   (0x140bb3e0c), colour bytes +0xc0..+0xc3, caret/position
   label +0xb0 (compare-gated assign), total label +0xb8
   (UNCONDITIONAL set via 0x140246f00 in both siblings). */
struct c_ui_script_tab {
    uint8_t opaque_00[0xb0];
    void *caret_label_b0;        /* +0xb0 */
    void *total_label_b8;        /* +0xb8 */
    uint8_t colour_c0[4];        /* +0xc0..+0xc3 */
    float fade_c4;               /* +0xc4 */
};

/* Vehicle-editor logic tooltip pulse state (0x140614cf0):
   cadence counters +0xc8 (0..0x77=120 pulses), +0xcc
   (0..8, skips state 2); label elems +0xb0/+0xb8 set
   unconditionally via 0x140246f00 when counter wraps. */
struct c_ui_logic_tool_tooltip {
    uint8_t opaque_00[0xa0];
    void *colour_elem_a0;        /* +0xa0 */
    void *colour_elem_a8;        /* +0xa8 */
    void *label_b0;              /* +0xb0 */
    void *label_b8;              /* +0xb8 */
    uint8_t opaque_c0[8];        /* +0xc0..+0xc7 */
    int32_t cadence_c8;          /* +0xc8 */
    int32_t cadence_cc;          /* +0xcc */
};

/* Map research view pulse state (0x140607080): progress bar
   child +0xc0 -> +0x68 (float+0x78 fraction), research points
   label +0xc0 -> +0x70 (string cache buf+0x58 len+0x60),
   progress obj +0xa0 -> +0x20 (target +0x40), hidden when
   target null (all three label blocks compare-gated). */
struct c_ui_map_research_view {
    uint8_t opaque_00[0x98];
    void *progress_obj_98;       /* +0x98 */
    void *research_obj_a0;       /* +0xa0 */
    uint8_t opaque_a8[0x18];     /* +0xa8..+0xbf */
    void *main_elem_c0;          /* +0xc0 */
};

/* Component hotbar slot pulse state (0x14060c0c0): anim floats
   +0xa0/+0xa4 and +0xd0/+0xd4 pairs, visible/dirty byte +0x104,
   pulse counter dword+0x100 (div 5.0f [0x140bb4960], x0.5f
   [0x140bb413c], x255.0f [0x140bb4c74] -> slot+0xf0 arg),
   item slot obj +0x78 (byte+0x88 state flips). */
struct c_ui_component_hotbar_slot {
    uint8_t opaque_00[0x78];
    void *item_slot_78;          /* +0x78 */
    uint8_t opaque_80[0x20];     /* +0x80..+0x9f */
    float anim_a0;               /* +0xa0 */
    float anim_a4;               /* +0xa4 */
    uint8_t opaque_a8[0x28];     /* +0xa8..+0xcf */
    float anim_d0;               /* +0xd0 */
    float anim_d4;               /* +0xd4 */
    uint8_t opaque_d8[0x28];     /* +0xd8..+0xff */
    uint32_t pulse_counter_100;  /* +0x100 */
    uint8_t visible_dirty_104;   /* +0x104 */
    uint8_t opaque_105[3];       /* +0x105..+0x107 (sizeof 0x108) */
};

/* Debug graphics profiler pulse state (0x14066d120): gated on
   byte+0x1c (shown); sample ring at +0x50 {buf+0x00,cap+0x08,
   head+0x0c,count+0x10} qword samples +0x18 / display ring
   +0x58; total label elem at +0x70 (string cache buf+0x78
   len+0x80, compare-gated assign, then unconditional colour
   set via 0x1401e0f70). Divisor 1e6 (0x140bb4ae0). */
struct c_ui_debug_profiler {
    uint8_t opaque_00[0x50];
    void *ring_50;               /* +0x50 sample container */
    uint8_t opaque_58[0x18];     /* includes display_ring ptr at +0x58 */
    void *total_label_70;        /* +0x70 (offset from 0x50+8+0x18=0x70) */
};

/* Mission-editor load-vehicle view pulse state (0x1406214a0):
   base pulse 0x140251370, then consumes source ring at +0xe8
   {buf+0xe8,cap+0xf0,head+0xf4,count+0xf8} stride 0x60 (entry+0x00
   name string, +0x20 install folder?, +0x40 timestamp?, +0x48 tags
   ring); ALWAYS clears ring via 0x1408b3140 at tail even when empty;
   relayout via 0x14024c770 + 0x140254b60 iff changed flag. */
struct c_ui_mission_load_vehicle_view {
    uint8_t opaque_00[0x98];
    void *container_98;          /* +0x98 (rows container +0xa0 -> row lookup 0x140254990, create 0x140253c00) */
    uint8_t opaque_a0[0x48];
    void *source_ring_buf_e8;    /* +0xe8 source ring buffer */
    int32_t source_ring_cap_f0;  /* +0xf0 */
    int32_t source_ring_head_f4; /* +0xf4 */
    int32_t source_ring_count_f8;/* +0xf8 */
};

/* Pause-menu interface pulse state (0x1407a1da0): fade float+0x120
   toward 1.0f when dword+0x58 != 0 else 0.0f (lerp *0.2f
   [0x140bb3ff0], own slot+0xf0); then if dword+0x58==9 sets timer
   dword+0x11c=300 (0x12c) else decrements when nonzero, scales
   child [this+0x68]+0x160 via slot+0xf0 with clamped*4.25f
   [0x140bb4920 lo]. */
struct c_ui_pause_menu_interface {
    uint8_t opaque_00[0x58];
    int32_t mode_58;             /* +0x58; 9 = timed state */
    uint8_t opaque_5c[0xc0];     /* +0x5c..+0x11b */
    int32_t timer_11c;           /* +0x11c countdown */
    float fade_120;              /* +0x120 */
};

/* Pause-menu main panel pulse state (0x1407a0e80): child fade
   via [this+0x168]+0x08 toward -0.05f/0.2f by byte+0x194, own
   fade float+0x190 toward 1.0f/0.0f by same byte, own slot+0xf0;
   followed by blob-identical generic update 0x1401df890. */
struct c_ui_pause_menu_main_panel {
    uint8_t opaque_00[0x168];
    void *fade_child_168;        /* +0x168 (float+0x08) */
    uint8_t opaque_170[0x20];    /* +0x170..+0x18f */
    float fade_190;              /* +0x190 */
    uint8_t fade_gate_194;       /* +0x194 */
    uint8_t opaque_195[7];
};

/* Driving-controls pulse state (0x1407181e0): generic update,
   rings +0x88/+0xb8 cleared via 0x1408d27c0, byte+0xf4 gate with
   counter dword+0xe8 vs 600 (0x258), anim floats +0xc8/+0xcc
   (0.1f [0x140bb3f50] epsilon, velocity pair +0xd0/+0xd4,
   prev pair +0xd8/+0xdc), slot+0x110 on self with +0x9c/+0x10,
   slot+0xf0 scale with trunc(+0xcc*255.0f [0x140bb4c74]). */
struct c_ui_driving_controls {
    uint8_t opaque_00[0x88];
    void *ring_88;               /* +0x88 cleared per pulse */
    uint8_t opaque_90[0x38];     /* +0x90..+0xc7 */
    float anim_c8;               /* +0xc8 cur */
    float anim_cc;               /* +0xcc target/source */
    int32_t velocity_d0;         /* +0xd0 */
    int32_t velocity_d4;         /* +0xd4 */
    float prev_d8;               /* +0xd8 */
    float prev_dc;               /* +0xdc */
    uint8_t opaque_e0[8];        /* +0xe0..+0xe7 */
    int32_t counter_e8;          /* +0xe8 vs 600 */
    uint8_t opaque_ec[8];
    uint8_t gate_f4;             /* +0xf4 */
    uint8_t opaque_f5[3];
};

/* Color-picker pulse state (0x1407078c0): generic update, reads
   3 slider values via 0x14024ea40 on [[this+0x80]+0x90],
   [[this+0x88]+0x90], [[this+0x90]+0x90] (+0.5f [0x140bb413c]
   bias then 0x1409d97d8 clamp), packs RGBA dword+0xc8, applies
   via 0x140706c30 to elems +0x60/+0x68/+0x70/+0x78, then
   compare-gated colour store on [this+0x98]+0x60. */
struct c_ui_color_picker {
    uint8_t opaque_00[0x60];
    void *swatch_60;             /* +0x60 */
    void *swatch_68;             /* +0x68 */
    void *swatch_70;             /* +0x70 */
    void *swatch_78;             /* +0x78 */
    void *slider_80;             /* +0x80 */
    void *slider_88;             /* +0x88 */
    void *slider_90;             /* +0x90 */
    void *colour_elem_98;        /* +0x98 (colour dword at +0x60) */
    uint8_t opaque_c0[0x28]; /* +0xa0..+0xc7 */
    uint32_t packed_colour_c8;   /* +0xc8 RGBA */
};

/* Component-chooser panel pulse state (0x140610af0): generic
   update 0x1401df890, lowercase+alnum-filter rebuild on
   [[this+0xa0]+0x78] text (ptr+0xb8/len+0xc0), cached filtered
   string at [this+0xb0]+0xb0 len+0xb8, state dword [this+0xb0]+0x58
   selects refresh loaders 0x14060e970/0xed20/f190/f6e0, relayout
   via 0x14024c770 when [this+0xb0]+0x14 changes vs [this+0xc8]. */
struct c_ui_component_chooser_panel {
    uint8_t opaque_00[0xa0];
    void *search_host_a0;        /* +0xa0 +0x78 sub-object */
    uint8_t opaque_a8[8];
    void *list_host_b0;          /* +0xb0 (+0x58 state, +0xb0 filtered, +0x14 count) */
    uint8_t opaque_b8[0x10];
    int32_t prev_count_c8;       /* +0xc8 last count */
};

/* Mission-editor load view pulse state (0x1406639e0): base pulse
   0x140251370, lowercase+alnum-filter rebuild on
   [[[this+0xe8]+0x78]] text (ptr+0xb8/len+0xc0), cached filtered
   string at [this+0xf0]+0x00 len+0xf8, state dword+0xcc selects
   container ([this+0x90]/[this+0x98]) +0xa0 relayout via
   0x140257fd0. */
struct c_ui_mission_load_view {
    uint8_t opaque_00[0xcc];
    int32_t mode_cc;             /* +0xcc (0/1/other container select) */
    uint8_t opaque_d0[0x18];
    void *search_host_e8;        /* +0xe8 -> +0x78 sub-object */
    void *filtered_host_f0;      /* +0xf0 (string +0x00, len +0x08) */
};

/* Vehicle-editor save-microprocessor pulse state (0x140636740) /
   mission-editor save pulse (0x140665920) - identical %llu-keyed
   save-list rebuild: base 0x140251370, source ring {buf+0xc0,
   cap+0xc8, head+0xcc, count+0xd0} stride 0x70 (mission: +0xb8/
   +0xc0/+0xc4/+0xc8), key qword+0x48 formatted "%llu" [0x140b12364]
   via 0x1400923b0, lookup 0x140258180 / create 0x140257a60 +
   fields +0xe0/+0x100/+0x110 strings (+0x30/+0x50/+0x60 srcs),
   ALWAYS clear via 0x1408b0d40 (34), relayout 0x14024c770 iff
   changed. Mission save uses +0x98 container analogously. */
struct c_ui_save_microprocessor_view {
    uint8_t opaque_00[0xb0];
    void *list_wrap_b0;          /* +0xb0 (+0x98 scroll, +0xa0 rows, +0xc8/+0xd0) */
    uint8_t opaque_b8[8];
    void *source_buf_c0;         /* +0xc0 */
    int32_t source_cap_c8;       /* +0xc8 */
    int32_t source_head_cc;      /* +0xcc */
    int32_t source_count_d0;     /* +0xd0 */
};

/* Save-microprocessor list_tab pulse state (0x140635c90): base pulse
   0x140251370, lowercase+alnum-filter rebuild (family of 6) on
   [[this+0xc0]+0x78] text (ptr+0xb8/len+0xc0), cached filtered string
   at this+0xc8 buf/len+0xd0 compare-gated (0x1409a1850); on change
   refresh 0x140257fd0 on container [this+0xa0], relayout 0x14024c770
   on [this+0x98], zero dword[[this+0x98]+0x78]. */
struct c_ui_save_microprocessor_list_tab {
    uint8_t opaque_00[0x98];
    void *container_98;          /* +0x98 (relayout host, dword+0x78 cleared) */
    void *rows_a0;               /* +0xa0 (refresh container for 0x140257fd0) */
    uint8_t opaque_a8[0x18];     /* +0xa8..+0xbf */
    void *search_host_c0;        /* +0xc0 -> +0x78 sub-object (text ptr+0xb8/len+0xc0) */
    void *filtered_buf_c8;       /* +0xc8 cached filtered string buffer */
    int32_t filtered_len_d0;     /* +0xd0 */
};

/* Workshop-chooser view pulse state (0x140629590): base pulse
   0x140251370, lowercase+alnum-filter rebuild on [[this+0xc0]+0x78]
   text, cached filtered string at this+0xc8 buf/len+0xd0
   compare-gated; on change calls 0x140629340(this, ctx, filtered). */
struct c_ui_workshop_chooser_view {
    uint8_t opaque_00[0xc0];
    void *search_host_c0;        /* +0xc0 -> +0x78 sub-object */
    void *filtered_buf_c8;       /* +0xc8 */
    int32_t filtered_len_d0;     /* +0xd0 */
};

/* Help-popup container pulse state (0x140265b50): generic update,
   then while count+0x88>0 walks ring {buf+0x78,cap+0x80,head+0x84,
   count+0x88}: per entry clear 0x1408d27c0(entry), anim pair
   +0x10/+0x14 (0.1f eps), 3x slot+8 hit tests on child+0x30 elems
   (+0x88/+0xb8/+0x58) gated byte[child+0xe8]==0; all-hit removes
   entry (shift, count--, free buf at 0 via 0x1409b6ac0, shrink via
   0x1408e2260), else accumulates float[entry+0x14]+0.01f. */
struct c_ui_help_popup_container {
    uint8_t opaque_00[0x78];
    void *ring_buf_78;           /* +0x78 */
    int32_t ring_cap_80;         /* +0x80 */
    int32_t ring_head_84;        /* +0x84 */
    int32_t ring_count_88;       /* +0x88 */
};

/* Pause-menu main panel scale state (0x1407a0f40, virtual_240):
   slot+0xf0 forwards (r8d=arg3 byte) unconditionally (no null tests)
   to children +0xa0..+0x140 step 8 (21 elems), then +0x148 tail-call,
   plus +0x150/+0x158/+0x170/+0x178/+0x180/+0x188. */
struct c_ui_pause_menu_main_panel_scale {
    uint8_t opaque_00[0xa0];
    void *child_a0;              /* +0xa0 */
    void *child_a8;              /* +0xa8 */
    void *child_b0;              /* +0xb0 */
    void *child_b8;              /* +0xb8 */
    void *child_c0;              /* +0xc0 */
    void *child_c8;              /* +0xc8 */
    void *child_d0;              /* +0xd0 */
    void *child_d8;              /* +0xd8 */
    void *child_e0;              /* +0xe0 */
    void *child_e8;              /* +0xe8 */
    void *child_f0;              /* +0xf0 */
    void *child_f8;              /* +0xf8 */
    void *child_100;             /* +0x100 */
    void *child_108;             /* +0x108 */
    void *child_110;             /* +0x110 */
    void *child_118;             /* +0x118 */
    void *child_120;             /* +0x120 */
    void *child_128;             /* +0x128 */
    void *child_130;             /* +0x130 */
    void *child_138;             /* +0x138 */
    void *child_140;             /* +0x140 */
    void *child_148;             /* +0x148 tail-call slot+0xf0 */
    void *child_150;             /* +0x150 */
    void *child_158;             /* +0x158 */
    uint8_t opaque_160[0x10];    /* +0x160..+0x16f not forwarded */
    void *child_170;             /* +0x170 */
    void *child_178;             /* +0x178 */
    void *child_180;             /* +0x180 */
    void *child_188;             /* +0x188 */
};

/* Incapacitated-menu pulse state (0x140699100): generic update;
   dword+0x74==0 gates slot+0x110 on [this+0x58] with floats
   0.84f [0x140bb4280]/0.14f [0x140bb3f94]; byte[elem_68+0x1c]=
   (dword+0x74!=0); slot+0x128 on elem_68 with r8b=byte[global+0x3c]
   (0x140296940()); lang1911/1912 (0x777/0x778 by same byte) copied
   into elem_68 text+0x88/len+0x90 every pulse; source text at
   [[elem_68+0x58]+0xb0] (ptr+0x58/len+0x60) compare-gated copy into
   same text + assign via 0x1402495f0 on change only. */
struct c_ui_element_incapacitated_menu {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 (slot+0x110 target) */
    uint8_t opaque_60[8];
    void *elem_68;               /* +0x68 (text buf+0x88, len+0x90) */
    uint8_t opaque_70[4];
    int32_t field_74;            /* +0x74 */
};

/* Component-dragged pulse state (0x14060d260): generic update,
   pos lerps +0x08/+0x0c toward targets +0x78/+0x7c (*0.3f
   [0x140bb4074]), rings +0x80/+0xb0 cleared via 0x1408d27c0,
   anim pairs (sel/vel + prev/disp) for x (+0x90/+0x94, vel +0x98,
   prev +0xa0, disp +0xa4) and y (+0xc0/+0xc4, vel +0xc8, prev +0xd0,
   disp +0xd4) with 0.1f [0x140bb3f50] epsilon + abs mask [0x140bb6310],
   gated by byte+0xe1 (target 1.0f vs 0.0f); slot+0x110 on child_68
   with pos*0.21f [0x140bb4008], slot+0xf0 trunc(sel_x*255.0f
   [0x140bb4c74]) on child_68/child_70. */
struct c_ui_component_dragged {
    uint8_t opaque_00[0x68];
    void *child_68;              /* +0x68 */
    void *child_70;              /* +0x70 */
    float target_x_78;           /* +0x78 */
    float target_y_7c;           /* +0x7c */
    void *ring_80;               /* +0x80 */
    uint8_t opaque_88[8];
    float sel_x_90;              /* +0x90 */
    float sel_x_vel_94;          /* +0x94 */
    float vel_x_98;              /* +0x98 */
    uint8_t opaque_9c[4];
    float vel_x_prev_a0;         /* +0xa0 */
    float vel_x_disp_a4;         /* +0xa4 */
    uint8_t opaque_a8[0x18];     /* +0xa8..+0xbf */
    float sel_y_c0;              /* +0xc0 */
    float sel_y_vel_c4;          /* +0xc4 */
    float vel_y_c8;              /* +0xc8 */
    uint8_t opaque_cc[4];
    float vel_y_prev_d0;         /* +0xd0 */
    float vel_y_disp_d4;         /* +0xd4 */
    uint8_t opaque_d8[9];        /* +0xd8..+0xe0 */
    uint8_t gate_e1;             /* +0xe1 (1.0f vs 0.0f target select) */
};

/* Microprocessor-design view pulse state (0x14063ef30): base pulse
   0x140251370, 0x140640020(this), 0x14063e4c0([this+0xb0],arg2,
   [this+0xb8]); scans ring at [[this+0xb0]+0x70] {buf+0x60,cap+0x68,
   head+0x6c,count+0x70} for byte+0xa0!=0 entries (clear byte, take
   ptr=[entry+0x90], match qword+0xd0 in ring at [this+0xa0]+0x90);
   on match dword[hit+0xd8]=30, dword[hit+0xdc]=1.0f, call
   0x14024ca40; one-shot (dword+0x88) slot+0x128 visibility flips on
   elems +0x98/+0xa0/+0xa8; marks ring at [this+0x90] byte+0x78=(i==0). */
struct c_ui_microprocessor_design_view {
    uint8_t opaque_00[0x88];
    int32_t state_88;            /* +0x88 (1 = shown) */
    uint8_t opaque_8c[4];
    void *ring_host_90;          /* +0x90 */
    void *elem_98;               /* +0x98 slot+0x128 dl=0 on activate */
    void *elem_a0;               /* +0xa0 slot+0x128 dl=1 on activate */
    void *elem_a8;               /* +0xa8 slot+0x128 dl=0 on activate */
    void *host_b0;               /* +0xb0 (+0x70 ring host) */
    void *elem_b8;               /* +0xb8 arg to 0x14063e4c0 */
};

/* Map-interface pulse state (0x14069d190): generic update;
   visibility bytes from global 0x140296940() (+8 -> NOT -> elem_220
   byte+0x1c; +0x31 -> elem_228/elem_90 byte+0x1c inverted); rings
   +0xd0/+0x100/+0x130/+0x160/+0x190/+0x1f0 cleared via 0x1408d27c0
   (+0x1c0 gated on globals 0x140cfe3ac&&0x140cfe3ad); 5+2 slot+0xf0
   scale forwards trunc(float*255.0f [0x140bb4c74]) on elems
   +0x98..+0xc8 (floats +0xe4+k*0x30); +0xc0 forward gated on same
   globals. */
struct c_ui_element_map_interface {
    uint8_t opaque_00[0x90];
    void *elem_90;               /* +0x90 byte+0x1c */
    void *scale_elem_98;         /* +0x98 (float+0xe4) */
    void *scale_elem_a0;         /* +0xa0 (float+0x114) */
    void *scale_elem_a8;         /* +0xa8 (float+0x144) */
    void *scale_elem_b0;         /* +0xb0 (float+0x174) */
    void *scale_elem_b8;         /* +0xb8 (float+0x1a4) */
    void *scale_elem_c0;         /* +0xc0 (float+0x1d4, gated) */
    void *scale_elem_c8;         /* +0xc8 (float+0x204) */
    uint8_t opaque_d0[0x14];     /* +0xd0..+0xe3 (ring at +0xd0) */
    float scale_f_e4;            /* +0xe4 */
    uint8_t opaque_e8[0x2c];
    float scale_f_114;           /* +0x114 */
    uint8_t opaque_118[0x2c];
    float scale_f_144;           /* +0x144 */
    uint8_t opaque_148[0x2c];
    float scale_f_174;          /* +0x174 */
    uint8_t opaque_178[0x2c];
    float scale_f_1a4;           /* +0x1a4 */
    uint8_t opaque_1a8[0x2c];
    float scale_f_1d4;           /* +0x1d4 (gated) */
    uint8_t opaque_1d8[0x2c];
    float scale_f_204;           /* +0x204 */
    uint8_t opaque_208[0x18];    /* +0x208..+0x21f */
    void *elem_220;              /* +0x220 byte+0x1c */
    void *elem_228;              /* +0x228 byte+0x1c */
};

/* Inventory-bar scale state (0x1405c7cb0, virtual_240):
   ebp = trunc((byte+0x219/255.0f)*(arg3byte/255.0f)*255.0f
   [0x140bb4c74]); byte+0x218=arg3byte; slot+0xf0 on child_58
   (gated byte+0x1c), child_60, child_78; loop 10 slots at +0x88
   step 8: slot+0xf0 each, nested (slot byte+0xf2 && [slot+0x90]
   byte+0x1c && [slot+0x68] byte+0x1c) slot+0xf0 on [slot+0x68] and
   [slot+0x90]+0x68 with factor trunc(byte+0x220/255*(ebp/255)*255);
   tail: if any nested fired, dword+0x224++ and byte+0x220 =
   trunc(((counter/100.0f [0x140bb4c18])+1.0f)*0.25f [0x140bb403c]
   *255.0f)+0x80 else dword+0x224=0; byte+0x1c=(ebp!=0). */
struct c_ui_element_inventory_bar {
    uint8_t opaque_00[0x58];
    void *child_58;              /* +0x58 */
    void *child_60;              /* +0x60 */
    uint8_t opaque_68[0x10];     /* +0x68..+0x77 */
    void *child_78;              /* +0x78 */
    uint8_t opaque_80[8];
    void *slot_88[10];           /* +0x88..+0xd7 (10 slots) */
    uint8_t opaque_d8[0x140];    /* +0xd8..+0x217 */
    uint8_t arg3_prev_218;       /* +0x218 */
    uint8_t field_219;           /* +0x219 */
    uint8_t opaque_21a[6];
    uint8_t pulse_byte_220;      /* +0x220 */
    uint8_t opaque_221[3];
    int32_t pulse_counter_224;   /* +0x224 */
};

/* Emote-wheel pulse state (0x140258b20): generic update; rings
   cleared at +0x1f8 (0x1408d27c0) and sub-elems +0xb0+k*0x28
   (+0xb0,+0xd8,+0x100,+0x128,+0x158,+0x180,+0x1a8,+0x1d0) via
   0x1408d5440; flag bytes at elem+0x12 (sub-elems +0xb0..+0x128)
   packed vs colour dword [elem_a0+0x4a] compare-gated; colour pack
   0x64ffffff/0x00ffffff by byte+0x22c -> 0x1401e6d50 on [this+0x150]
   (colour dword+0x178000 arg); self hide byte+0x1c=0 when
   word+0x13a==0; tail loop i<min(count+0x230,9): byte-compare colour
   vs [slot+0x68] *0x20c factor + 0x140246fd0 on change, pos floats
   [slot+8/+0xc] = ((i+0.5)*0.6981317f [0x140bb41f8]) trig
   (0x1409dac20/0x1409d8b80) *0.6f [0x140bb419c]. */
struct c_ui_emote_wheel {
    uint8_t opaque_00[0x58];
    void *slot_ptr_array_58;     /* +0x58 stride 8, count+0x230 */
    uint8_t opaque_60[0x40];     /* +0x60..+0x9f */
    void *colour_target_a0;      /* +0xa0 (dword+0x4a) */
    uint8_t opaque_a8[0x184];    /* +0xa8..+0x22b */
    uint8_t gate_22c;            /* +0x22c */
    uint8_t opaque_22d[3];
    int32_t slot_count_230;      /* +0x230 */
};

/* Save-list row (finder 0x140258180 / creator 0x140257a60 /
   refresh 0x140257fd0): key string +0xc0 len+0xc8 ("%llu" of entry
   qword+0x48 per save pulses), secondary dword+0x94 matched vs
   finder arg3, visibility/filter byte+0x120 set by refresh
   (0x140257d40 result), position floats +0x08/+0x0c written by
   refresh layout (origin from container+0x80 -> +0x14). */
struct c_ui_save_list_row {
    uint8_t opaque_00[0x94];
    int32_t field_94;            /* +0x94 */
    uint8_t opaque_98[0x28];     /* +0x98..+0xbf */
    void *key_str_c0;            /* +0xc0 (len +0xc8) */
    int32_t key_len_c8;          /* +0xc8 */
    uint8_t opaque_cc[0x54];     /* +0xcc..+0x11f */
    uint8_t visible_120;         /* +0x120 */
};

/* Mission tooltip pulse (0x1402483f0): anim runs while byte+0x70
   set; counter dword+0x84 drives t=counter/max(1.0f,dword+0x80*0.5f)
   [0x140bb413c=0.5f]; position float+0x74 / width float+0x90 from
   easing branches (byte+0x72/+0x73 endpoints, 0x140bb50b0=-1.0f,
   0x140bb4698=2.0f); mode dword+0x9c (0..3) picks offset source
   (+0x14/+0x10/0) into float+0x08/+0x0c; ends when counter>=duration
   dword+0x80. Children ring +0x30 {buf+0x30,cap+0x38,head+0x3c,
   count+0x40} pulsed in a tail generic copy (0x1401df890 shape). */
struct c_ui_element_mission_tooltip {
    uint8_t opaque_00[0x70];
    uint8_t anim_active_70;      /* +0x70 */
    uint8_t opaque_71;
    uint8_t ease_lo_72;          /* +0x72 */
    uint8_t ease_hi_73;          /* +0x73 */
    float pos_74;                /* +0x74 */
    float pos_tgt_78;            /* +0x78 */
    float pos_tgt2_7c;           /* +0x7c */
    int32_t duration_80;         /* +0x80 */
    int32_t counter_84;          /* +0x84 */
    uint8_t opaque_88[0x14];     /* +0x88..+0x9b */
    int32_t mode_9c;             /* +0x9c */
};

/* Editbox content pulse (0x1401e1250): byte+0x40 gate -> slot+0xe0
   draw-dispatch tail with r8=this+0xb8; if float+0x10 * 0.9499999f
   [0x140bb42e8] > float+0x80, per-line slot+0xe0 via ring getter
   0x14017bc40 in a capped loop with frees; caret-blink counter
   dword+0x34 (period 0x20 -> byte+0x38 flip); caret pos floats
   +0x3c/+0x48 via 0x1401e17f0; byte+0x59 timeout counter dword+0x54
   (period 0x1e). */
struct c_ui_element_editbox_content {
    uint8_t opaque_00[0x34];
    int32_t blink_counter_34;    /* +0x34 */
    uint8_t blink_38;            /* +0x38 */
    uint8_t opaque_39[3];
    float caret_x_3c;            /* +0x3c */
    uint8_t opaque_40[8];
    float caret_w_48;            /* +0x48 */
    uint8_t opaque_4c[8];
    int32_t timeout_counter_54;  /* +0x54 */
    uint8_t opaque_58;
    uint8_t timeout_59;          /* +0x59 */
};

/* Tab-button-group button pulse (0x14025a1e0): generic update;
   pressed byte [[this+0x60]+0x1e] -> colour 0xffb49140 gated on
   dword [this+0x68]+0x68 byte-compare chain, then text/colour swap
   helper on [this+0x68] (+0xa8 fields, 0x1401ba990/0x1408d0120,
   dual frees); else focused byte [[this+0x60]+0x1d] -> 0xff5678c0
   same gate. Children elems +0x60/+0x68. */
struct c_ui_element_tab_button {
    uint8_t opaque_00[0x60];
    void *child_60;              /* +0x60 */
    void *child_68;              /* +0x68 */
};

/* Language warning icon pulse (0x1406f7bd0): generic update;
   byte+0x80 set -> alpha byte from clock 0x140174e40 *
   0.0049999999f [0x140bb3dac] via 0x1409dac20, *0.5f, +0.5f,
   *255.0f [0x140bb4c74], alpha 0x3c base -> colour 0x??e2f4 with
   byte+0x3c high byte (word 0xe2f4 store in pdc) compared/stored
   on [[this+0x68]+0x58]; else 0xff3ce2f4. Focused byte
   [[this+0x58]+0x1d] && ptr [this+0x60] -> 0xff5678c0 same gate. */
struct c_ui_settings_warning_icon {
    uint8_t opaque_00[0x58];
    void *child_58;              /* +0x58 */
    void *child_60;              /* +0x60 */
    void *child_68;              /* +0x68 */
    uint8_t opaque_70[0x10];
    uint8_t gate_80;             /* +0x80 */
};

/* Checkbox pulse (0x14025cd20): generic update; anim floats on
   child [this+0x68] +0x10/+0x14 lerp ((byte+0x70 ? val*1.5f
   [0x140bb44b0] : 0) - cur) * 0.2f [0x140bb3ff0] + cur, applied
   via child slot+0x110; colour on [this+0x60]+0x58 byte-compare
   gated: checkbox [[this+0x58]+0x1e]&&byte+0x90 -> 0xff5678c0,
   [[this+0x58]+0x1d]&&byte+0x90 -> 0xffb49140, else 0xff4f5152. */
struct c_ui_element_checkbox {
    uint8_t opaque_00[0x58];
    void *child_58;              /* +0x58 */
    void *child_60;              /* +0x60 */
    void *child_68;              /* +0x68 */
    uint8_t checked_70;          /* +0x70 */
    uint8_t opaque_71[7];
};

/* Symmetry toolshelf pulse (0x140617270): generic update; dword
   +0x68 (0..3) + byte+0x74 pick targets from floats +0x10/+0x14
   (sign mask 0x140bb6380) lerped *0.2f [0x140bb3ff0] into
   +0x6c/+0x70; tail-jmp own slot+0x128. */
struct c_ui_symmetry_toolshelf {
    uint8_t opaque_00[0x68];
    int32_t state_68;            /* +0x68 */
    float anim_x_6c;             /* +0x6c */
    float anim_y_70;             /* +0x70 */
    uint8_t gate_74;             /* +0x74 */
    uint8_t opaque_75[3];
};

/* Highlight-arrow pulse (0x140249f70): generic update, then a
   FIXED 3-iteration loop (ebp=3): per counter rdi=this+0x78+i*4,
   clamps counter via cmove when == duration dword+0x88 (reset 0),
   slot+0xf0 trunc(255.0f [0x140bb4c74] * counter/duration) on elem
   [this+0x58+i*8], mode dword+0x8c 0..3 writes offset float
   (+0x10 width: mode1 cur-off / mode2 off-cur; +0x14 height:
   mode0/mode3) into child+8/+0xc. No null tests on elems. */
struct c_ui_element_highlight_arrow {
    uint8_t opaque_00[0x10];
    float width_10;              /* +0x10 */
    float height_14;             /* +0x14 */
    uint8_t opaque_18[0x40];     /* +0x18..+0x57 */
    void *elem_58;               /* +0x58 (array step 8) */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    uint8_t opaque_70[8];
    int32_t counter_78;          /* +0x78 (array step 4) */
    int32_t counter_7c;          /* +0x7c */
    int32_t counter_80;          /* +0x80 */
    int32_t counter_84;          /* +0x84 */
    int32_t duration_88;         /* +0x88 */
    int32_t mode_8c;             /* +0x8c */
};

/* Logic-node list-entry pulse (0x14063b620): base pulse 0x140251370,
   name lookup 0x1402f1630 by input kind (slot+0xa0 ring idx0),
   icon selector string "logic_input"/"logic_output" (0x140b1bca8/
   0x140b1bd28, byte-verified) via 0x14017b4a0, byte-compare colour
   dword+0x58 on [this+0x90] (label child, no setter); fade timer
   dword+0xd8/float+0xdc (0.1f [0x140bb3f50] decay), colour bytes
   from scales 150.0f/79.0f/47.0f [0x140bb4c4c/04/bbc] + offsets
   42/41/39 -> dword+0xa8 colour on [this+0x88]+0xa8 (bar-blend
   helper 0x1408d3930, gated 0x1408bce20). Zero snprintf. */
struct c_ui_logic_node_list_entry {
    uint8_t opaque_00[0x88];
    void *bar_88;                /* +0x88 */
    void *label_90;              /* +0x90 */
    uint8_t opaque_98[8];
    void *input_slot_a0;         /* +0xa0 */
    void *output_slot_a8;        /* +0xa8 */
    uint8_t opaque_b0[0x28];     /* +0xb0..+0xd7 */
    int32_t fade_timer_d8;       /* +0xd8 */
    float fade_dc;               /* +0xdc */
};

/* Editbox-adv pulse (0x140262660): generic update; [this+0x68]+0x14
   + 0.05f [0x140bb3ec0] -> [[this+0x70]+0x14], relayout 0x14024c770
   on [this+0x60] UNCONDITIONALLY; visibility sync elem+0xa8->+0xa0
   byte+0x1c; caret clamp block gated on dword+0x88 vs
   [[this+0x68]+0x1dc] (0.5f [0x140bb413c], 0.02f [0x140bb3e30]);
   tail-jmp own slot+0xf0 (r8b=0xff). No string calls. */
struct c_ui_element_editbox_adv {
    uint8_t opaque_00[0x60];
    void *container_60;          /* +0x60 */
    void *inner_68;              /* +0x68 */
    void *inner_70;              /* +0x70 */
    uint8_t opaque_78[0x10];     /* +0x78..+0x87 */
    int32_t caret_88;            /* +0x88 */
};

/* Drag-label pulse (0x140616e20): gated byte+0x60; counter
   dword+0x68 vs duration dword+0x64, byte endpoints +0x62/+0x63,
   ease-in quad vs ease-out cubic (-1.0f [0x140bb50b0], 2.0f
   [0x140bb4698]) -> alpha dword+0x70 (0.5f [0x140bb413c]), gated
   slot+0xf0 on [this+0x50] + colour helper 0x1401e0f70 on
   [this+0x58]; tail: slot+0x18 children walk (ring +0x30) +
   parent-pos inherit +0x48 (generic 0x1401df890 copy). */
struct c_ui_drag_label {
    uint8_t opaque_00[0x30];
    void *children_buf_30;       /* +0x30 */
    int32_t child_cap_38;        /* +0x38 */
    int32_t child_head_3c;       /* +0x3c */
    int32_t child_count_40;      /* +0x40 */
    uint8_t opaque_44[0x1c];     /* +0x44..+0x5f */
    uint8_t gate_60;             /* +0x60 */
    uint8_t opaque_61;
    uint8_t from_62;             /* +0x62 */
    uint8_t to_63;               /* +0x63 */
    int32_t duration_64;         /* +0x64 */
    int32_t counter_68;          /* +0x68 */
    uint8_t prev_6c;             /* +0x6c */
    uint8_t opaque_6d[3];
    int32_t alpha_70;            /* +0x70 */
};

/* Map sun/moon scale (0x1405c1c90): gated byte+0x1f4 != arg3 byte;
   writes arg3 to bytes +0x1eb/+0x1e7/+0x1e3/+0x1ef/+0x1f3, then for
   5 elems ([this+0x180/+0xf0/+0x138/+0xa8/+0x60]) copies colour
   dword [+0x1e8/+0x1e0/+0x1e4/+0x1ec/+0x1f0] into 4 dwords of
   [elem+0x30] (+0xc/+0x24/+0x3c/+0x54) + gated 0x1408bce20 relayout;
   byte+0x1c=(arg3!=0). Zero strings. */
struct c_ui_element_map_sun_moon {
    uint8_t opaque_00[0x60];
    void *elem_60;               /* +0x60 (one of 5 elems) */
    uint8_t opaque_68[0x40];     /* +0x68..+0xa7 */
    void *elem_a8;               /* +0xa8 */
    uint8_t opaque_b0[0x40];     /* +0xb0..+0xef */
    void *elem_f0;               /* +0xf0 */
    uint8_t opaque_f8[0x40];     /* +0xf8..+0x137 */
    void *elem_138;              /* +0x138 */
    uint8_t opaque_140[0x40];    /* +0x140..+0x17f */
    void *elem_180;              /* +0x180 */
    uint8_t opaque_188[0x58];    /* +0x188..+0x1df */
    int32_t colour_1e0;          /* +0x1e0 */
    int32_t colour_1e4;          /* +0x1e4 */
    int32_t colour_1e8;          /* +0x1e8 */
    int32_t colour_1ec;          /* +0x1ec */
    int32_t colour_1f0;          /* +0x1f0 */
    uint8_t shown_1f4;           /* +0x1f4 */
};

/* Point/rectangle button pulses (0x14024a730/0x14024b4a0): generic
   update; focused byte+0x1d && child elem [this+0x88]/[this+0x78]
   nonnull -> edge guard bytes +0xa1/+0xa2 (point) / +0x91/+0x92
   (rect): on enter sets guard, projects via 0x1401e03d0, shows
   child byte+0x1c=1, byte+0xa0=1 guarded, scale dword+0x9c clamp
   (-1..2) -> bytes +0x70=1, +0x71/+0x72 from child bytes, qword
   +0x80=-1, anim floats +0x74/+0x78 = clamped*0.1f [0x140bb3f50];
   on leave symmetric (byte+0xa0=0, anim float+0x7c only). Rect
   adds counter dword+0x8c++. Zero strings. Elem offsets: point
   child+0x88, rect child+0x78; guards shifted 0x10. */
struct c_ui_element_point_button_pulse {
    uint8_t opaque_00[0x88];
    void *child_88;              /* +0x88 */
    uint8_t opaque_90[0x11];     /* +0x90..+0xa0 */
    uint8_t focus_enter_a1;      /* +0xa1 */
    uint8_t focus_leave_a2;      /* +0xa2 */
    uint8_t opaque_a3;
};

/* Paint-button pulse (0x140617f40): generic update; clock
   0x140174e40/500.0f [0x140bb4cb8] -> sin via 0x1409dac20
   (3.1415927f [0x140bb4830]); byte+0x74 gated: per-channel
   colour lerp toward dword+0x68 (0.5f base [0x140bb413c]);
   byte-compare colour store on [[this+0x60]+0x60] (16-byte chain
   +0x60..+0x63), setter helper on change. Zero strings. */
struct c_ui_vehicle_editor_paint_button {
    uint8_t opaque_00[0x60];
    void *child_60;              /* +0x60 */
    int32_t target_colour_68;    /* +0x68 */
    uint8_t opaque_6c[8];
    uint8_t gate_74;             /* +0x74 */
    uint8_t opaque_75[3];
};

/* Chooser-panel scale (0x140610da0): unconditional slot+0xf0 on
   10 elems +0x58..+0xa8 step 8 (order +0x58,+0x60,+0x68,+0x70,
   +0x80,+0x88,+0x90,+0x98,+0xa0,+0xa8) then tail-jmp +0x78. */
struct c_ui_component_chooser_panel_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 (tail) */
    void *elem_80;               /* +0x80 */
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
    void *elem_a0;               /* +0xa0 */
    void *elem_a8;               /* +0xa8 */
};

/* Scroll-container virtual_248 (0x14024c590): gated on
   r8==[this+0xa8] (own elem) && r9d==0; float+0x78 scroll-offset
   damped toward float+0x74 target (1.0f [0x140bb434c] /
   1e-5f [0x140bb3cf0] clamp, -1.0f [0x140bb50b0] scale,
   0.1f [0x140bb3f50] factor), calls 0x1402469c0 on [this+0xa8];
   else scroll-decay branch; handler50 slot+0xf8 forward gated
   [this+0x50]!=0 && r9d!=0. Zero strings. */
struct c_ui_element_scroll_container_v248 {
    uint8_t opaque_00[0x50];
    void *handler_50;            /* +0x50 */
    uint8_t opaque_58[0x18];     /* +0x58..+0x6f */
    float pos_70;                /* +0x70 */
    float target_74;             /* +0x74 */
    float offset_78;             /* +0x78 */
    uint8_t opaque_7c[0x2c];     /* +0x7c..+0xa7 */
    void *elem_a8;               /* +0xa8 */
};

/* Collapsible section pulse (0x1402e3cb0): slider clear via
   0x1408d27c0(this+0x90); anim target byte+0xe0 (0.0f vs 1.0f
   [0x140bb434c]) vs float+0xa0, epsilon 0.1f [0x140bb3f50] + abs
   mask [0x140bb6310]; tail full-height accumulation over rows
   ring +0xc8 {buf+0xc8,cap+0xd0,head+0xd4,count+0xd8} step
   0.025f [0x140bb3e60], height float+0x14, visibility cl from
   byte+0xe0 on [this+0xc0]+0x1c; 0x140bb51c4=-1.5707964f =
   -pi/2 (cos easing factor). */
struct c_ui_properties_collapsible_section {
    uint8_t opaque_00[0x14];
    float height_14;             /* +0x14 */
    uint8_t opaque_18[0x88];     /* +0x18..+0x9f */
    float anim_a0;               /* +0xa0 */
    float anim_a4;               /* +0xa4 */
    float vel_a8;                /* +0xa8 */
    uint8_t opaque_ac[4];
    float disp_b0;               /* +0xb0 */
    float disp_b4;               /* +0xb4 */
    uint8_t opaque_b8[8];
    void *child_c0;              /* +0xc0 */
    void *rows_buf_c8;           /* +0xc8 */
    int32_t rows_cap_d0;         /* +0xd0 */
    int32_t rows_head_d4;        /* +0xd4 */
    int32_t row_count_d8;        /* +0xd8 */
    uint8_t opaque_dc[4];
    uint8_t expanded_e0;         /* +0xe0 */
};

/* Point-button scale (0x14024acb0): byte+0x80=arg3; factor =
   trunc((byte+0xa0?255:80)/255.0f [0x140bb4c74] * arg3/255 * 255);
   slot+0xf0(factor) on elems +0x58/+0x68/+0x60 unconditionally,
   +0x88 null-guarded with byte+0x80; arg3==0 -> word[this+0x1c]=0
   + guarded [child88+0xa0/+0x1c]=0, else byte+0x1c=1. Zero strings. */
struct c_ui_element_point_button_scale240 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    uint8_t opaque_70[0x10];     /* +0x70..+0x7f */
    uint8_t scale_byte_80;       /* +0x80 (= arg3 byte) */
    uint8_t opaque_81[7];
    void *elem_88;               /* +0x88 (null-guarded) */
    uint8_t opaque_90[0x10];     /* +0x90..+0x9f */
    uint8_t flag_a0;             /* +0xa0 (factor 255 vs 80) */
    uint8_t opaque_a1[7];
};

/* Server-list-entry scale (0x1407014d0): unconditional slot+0xf0
   (arg3 byte) on 10 elems +0x58..+0xa0 (order 58,68,70,78,80,88,
   90,98,a0 then tail 0x60); no null tests. Zero strings. */
struct c_ui_main_menu_multiplayer_server_list_entry {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 (tail) */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
    void *elem_a0;               /* +0xa0 */
};

/* Component-button pulse (0x14060dba0): generic update first;
   pos floats +0x08/+0x0c lerp toward targets +0x8c/+0x90 *0.2f
   [0x140bb3ff0]; hover byte [hover_src_58+0x40] synced into
   [anim_elem_68+0x98], on change anim target float+0x78 =
   (byte?1.0f [0x140bb434c]:0) with 0.1f [0x140bb3f50] eps/abs mask
   [0x140bb6310] velocity reset; tail-jmp [child_80 slot+0x128]
   (colour 0xff5678c0). Zero strings. */
struct c_ui_component_button_pulse {
    uint8_t opaque_00[8];
    float pos_x_08;              /* +0x08 */
    float pos_y_0c;              /* +0x0c */
    uint8_t opaque_10[0x48];     /* +0x10..+0x57 */
    void *hover_src_58;          /* +0x58 */
    uint8_t opaque_60[8];
    void *anim_elem_68;          /* +0x68 */
    uint8_t opaque_70[0x10];     /* +0x70..+0x7f */
    void *child_80;              /* +0x80 (tail slot+0x128) */
    uint8_t opaque_88[4];
    float target_x_8c;           /* +0x8c */
    float target_y_90;           /* +0x90 */
    uint8_t opaque_94[4];
};

/* Selector-enum scale (0x1408a9160): byte+0xa1=arg3; slot+0xf0 on
   +0xa8/+0xb0; factor trunc((byte+0xa0?255:80)/255 [0x140bb4c74]
   * arg3/255 * 255); rows ring loop count dword+0x88 over
   {buf+0x78,cap+0x80,head+0x84,count+0x88} slot+0xf0 each;
   byte+0x1c=(arg3!=0). Zero strings. */
struct c_ui_element_selector_enum_projectile_scale {
    uint8_t opaque_00[0x78];
    void *rows_buf_78;           /* +0x78 */
    int32_t rows_cap_80;         /* +0x80 */
    int32_t rows_head_84;        /* +0x84 */
    int32_t rows_count_88;       /* +0x88 */
    uint8_t opaque_8c[0x14];     /* +0x8c..+0x9f */
    uint8_t flag_a0;             /* +0xa0 (factor 255 vs 80) */
    uint8_t scale_a1;            /* +0xa1 (= arg3 byte) */
    uint8_t opaque_a2[6];
    void *elem_a8;               /* +0xa8 */
    void *elem_b0;               /* +0xb0 */
};

/* Default-view scale (0x1407009e0): slot+0xf0 on elem_60
   unconditionally; if byte+0x68==0 also elems +0x70..+0xa8 (9).
   Zero strings (clock gate byte+0x68 matches pulse 0x140700310). */
struct c_ui_main_menu_default_view_scale {
    uint8_t opaque_00[0x60];
    void *elem_60;               /* +0x60 */
    uint8_t opaque_68[8];
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
    void *elem_a0;               /* +0xa0 */
    void *elem_a8;               /* +0xa8 */
};

/* Paint-box pulse (0x140619620): generic update; anim float+0x70
   lerps *0.2f [0x140bb3ff0] toward ([child_58]+0x10 - 0.14f
   [0x140bb3f94], sign-flipped via mask [0x140bb6380] when gate
   byte+0x68==0 else 0) - [child_60]+0x08; writes [child_60]+0x08
   and [child_58]+0x08=anim-0.14f; swatch offsets: child_80+0x08 =
   ([child_60]+0x10-[child_80]+0x10)*0.5f [0x140bb413c]+anim,
   child_78 same with base [child_60]+0x08, child_88/90+0x08 =
   [child_60]+0x10+anim. Zero strings. */
struct c_ui_vehicle_editor_paint_box {
    uint8_t opaque_00[0x58];
    void *child_58;              /* +0x58 */
    void *child_60;              /* +0x60 */
    uint8_t gate_68;             /* +0x68 */
    uint8_t opaque_69[7];
    float anim_70;               /* +0x70 */
    uint8_t opaque_74[4];
    void *child_78;              /* +0x78 */
    void *child_80;              /* +0x80 */
    void *child_88;              /* +0x88 */
    void *child_90;              /* +0x90 */
};

/* Mission-tooltip-content scale (0x140696990): unconditional
   slot+0xf0(arg3 byte) on 9 elems +0x58..+0x98 (order 60,68,70,
   78,80,58,88,90,98); byte+0x1c=(arg3!=0). No null tests. */
struct c_ui_element_mission_tooltip_content_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
};

/* Load-game-view pulse (0x1406ea9c0): fade target byte+0x88
   (1.0f [0x140bb434c]/0.0f) lerped into float+0x84 *0.2f
   [0x140bb3ff0], own slot+0xf0 trunc(fade*255 [0x140bb4c74]);
   then position call 0x140255200 on [this+0x98] with packed
   floats from [this+0x68] (+0x10/+0x14/+0x74); tail-jmp generic
   update 0x1401df890 (raw pd @0x1406eaa8d). Zero strings. */
struct c_ui_main_menu_load_game_view {
    uint8_t opaque_00[0x68];
    void *elem_68;               /* +0x68 */
    uint8_t opaque_70[0x14];     /* +0x70..+0x83 */
    float fade_84;               /* +0x84 */
    uint8_t gate_88;             /* +0x88 */
    uint8_t opaque_89[0xf];      /* +0x89..+0x97 */
    void *elem_98;               /* +0x98 */
};

/* Location-thumbnail scale (0x140649aa0): unconditional slot+0xf0
   (arg3 byte) on 8 elems +0x58..+0x90 (order 58,60,68,70,88,78,
   80 then tail 0x90); no null tests. Zero strings. */
struct c_ui_location_thumbnail_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 (tail) */
};

/* New-game-view pulse (0x1406ecac0): base pulse 0x140251370;
   segmented index from ring sub-object [[this+0xa8]+0x78]
   ((head+next)/cap -> buffer[idx], idx 0 only in pdf); idx 0/1/2:
   dword+0x88=idx, setter 0x14089e8d0 on segmented elem, set-text
   0x140246f00 on label_elem_b0 with r8=&embedded text at
   this+0x140/+0x150/+0x160; idx>=3 no-op (no default). No string
   compare before the set - re-set per pulse in current mode. */
struct c_ui_main_menu_new_game_view {
    uint8_t opaque_00[0x88];
    int32_t mode_88;             /* +0x88 */
    uint8_t opaque_8c[0x1c];     /* +0x8c..+0xa7 */
    void *child_a8;              /* +0xa8 (segmented host) */
    void *label_elem_b0;         /* +0xb0 */
};

/* Scroll-container scale (0x14024c6a0): slot+0xf0(arg3) on elem_a0;
   factor on elem_a8 = (float+0x70 > float+0x14) ? arg3 : 0
   (comiss); slot+0xf0 on elem_80; rows ring loop count dword+0x68
   over {buf+0x58,cap+0x60,head+0x64,count+0x68} slot+0xf0 each;
   byte+0x1c=(arg3!=0). Zero strings. */
struct c_ui_element_scroll_container_scale240 {
    uint8_t opaque_00[0x14];
    float width_14;              /* +0x14 */
    uint8_t opaque_18[0x40];     /* +0x18..+0x57 */
    void *rows_buf_58;           /* +0x58 */
    int32_t rows_cap_60;         /* +0x60 */
    int32_t rows_head_64;        /* +0x64 */
    int32_t rows_count_68;       /* +0x68 */
    uint8_t opaque_6c[4];
    float threshold_70;          /* +0x70 */
    uint8_t opaque_74[0xc];      /* +0x74..+0x7f */
    void *elem_80;               /* +0x80 */
    uint8_t opaque_88[0x18];     /* +0x88..+0x9f */
    void *elem_a0;               /* +0xa0 */
    void *elem_a8;               /* +0xa8 */
};

/* Warning-button pulse (0x14064b460): generic update; clock
   0x140174e40 * 0.005f [0x140bb3dac] -> sin via 0x1409dac20;
   alpha = (gate byte+0x68 ? sin*0.5f [0x140bb413c]+0.5f : 1.0f
   [0x140bb434c]); per-channel bytes from alpha*-255.0f
   [0x140bb5450], byte-compare chain on [colour_elem_60]+0x58..
   +0x5b, single dword store on change. Zero strings. */
struct c_ui_mission_editor_warning_button {
    uint8_t opaque_00[0x60];
    void *colour_elem_60;        /* +0x60 */
    uint8_t gate_68;             /* +0x68 */
    uint8_t opaque_69[3];
};

/* Dropdown logic-node-type scale (0x14089e810): byte+0x90=arg3;
   slot+0xf0(arg3) on elems +0x58/+0x60/+0x70/+0x68/+0x80 in order,
   shared scale 0x140251490 on +0x98, tail-jmp slot+0xf0 on +0x78.
   No null tests. Zero strings. */
struct c_ui_element_dropdown_logic_node_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 (tail) */
    void *elem_80;               /* +0x80 */
    uint8_t opaque_88[8];
    uint8_t scale_90;            /* +0x90 (= arg3 byte) */
    uint8_t opaque_91[7];
    void *elem_98;               /* +0x98 (shared 0x140251490) */
};

/* Logic-tooltip-content scale (0x1406168c0): unconditional
   slot+0xf0(arg3) on 7 elems +0x58..+0x88 step 8 (order 58,60,68,
   70,78,80 then tail 0x88); no null tests. Zero strings. */
struct c_ui_vehicle_editor_logic_tooltip_content_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
    void *elem_88;               /* +0x88 (tail) */
};

/* Component-overview scale (0x140611530): unconditional slot+0xf0
   (arg3) on 7 elems (order 60,58,68,78,70,80 then tail 0x88);
   no null tests. Zero strings. */
struct c_ui_component_overview_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
    void *elem_88;               /* +0x88 (tail) */
};

/* Language-option scale (0x1406f9270): unconditional slot+0xf0 on
   +0x58/+0x60/+0x68/+0x70/+0x90; tail elem_78 factor = arg3 if
   dword+0xa8-1 != 0 else 0 (pdc: v=dword[a8]-1; if(!zf) r8d=0).
   No null tests. Zero strings. */
struct c_ui_language_option_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 (tail, gated factor) */
    uint8_t opaque_80[0x10];     /* +0x80..+0x8f */
    void *elem_90;               /* +0x90 */
    uint8_t opaque_98[0x10];     /* +0x98..+0xa7 */
    int32_t field_a8;            /* +0xa8 (gate for tail factor) */
};

/* Editbox-adv scale (0x1402627e0): slot+0xf0 on +0x78/+0x80/+0x60;
   tail elem_68 factor = arg3 if byte+0x58!=0 else
   trunc((arg3/255.0f [0x140bb4c74]) * 0.50196f [0x140bb4148] * 255.0f).
   No null tests. Zero strings. */
struct c_ui_element_editbox_adv_scale240 {
    uint8_t opaque_00[0x58];
    uint8_t flag_58;             /* +0x58 */
    uint8_t opaque_59[7];
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 (tail, gated factor) */
    uint8_t opaque_70[8];
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
};

/* Mod-listing scale (0x1405fe120): unconditional slot+0xf0 on
   +0x68/+0x60/+0x70/+0x58/+0x80, null-guarded +0x78;
   byte+0x1c=(arg3!=0). Zero strings. */
struct c_ui_mods_selector_mod_listing_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 (null-guarded) */
    void *elem_80;               /* +0x80 */
};

/* Playlist scale (0x1405f7510): unconditional slot+0xf0 on
   +0x70/+0x68/+0x78/+0x58/+0x80, null-guarded +0x60;
   byte+0x1c=(arg3!=0). Zero strings. */
struct c_ui_env_mod_selector_playlist_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 (null-guarded) */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
};

/* Component-button-container scale (0x14060e490): dual ring loops
   slot+0xf0(arg3) per entry: ring1 {buf+0x60,cap+0x68,head+0x6c,
   count+0x70} then ring2 {buf+0x78,cap+0x80,head+0x84,count+0x88};
   second loop passes rdx=-1 (pdc artifact vs ring1 rdx=r15). */
struct c_ui_component_button_container_scale {
    uint8_t opaque_00[0x60];
    void *ring1_buf_60;          /* +0x60 */
    int32_t ring1_cap_68;        /* +0x68 */
    int32_t ring1_head_6c;       /* +0x6c */
    int32_t ring1_count_70;      /* +0x70 */
    uint8_t opaque_74[4];
    void *ring2_buf_78;          /* +0x78 */
    int32_t ring2_cap_80;        /* +0x80 */
    int32_t ring2_head_84;       /* +0x84 */
    int32_t ring2_count_88;      /* +0x88 */
};

/* Notification scale (0x1405c03c0): unconditional slot+0xf0(arg3)
   on 6 elems +0x58/+0x68/+0x60/+0x70/+0x78/+0x80 (pdc order);
   byte+0x1c=(arg3!=0). No null tests. Zero strings. */
struct c_ui_element_notification_scale240 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
};

/* Research-button-container scale (0x140604b90): dual ring loops
   slot+0xf0(arg3) per entry: ring1 {buf+0x58,cap+0x60,head+0x64,
   count+0x68} then ring2 {buf+0x70,cap+0x78,head+0x7c,count+0x80}. */
struct c_ui_research_button_container_scale {
    uint8_t opaque_00[0x58];
    void *ring1_buf_58;          /* +0x58 */
    int32_t ring1_cap_60;        /* +0x60 */
    int32_t ring1_head_64;        /* +0x64 */
    int32_t ring1_count_68;      /* +0x68 */
    uint8_t opaque_6c[4];
    void *ring2_buf_70;          /* +0x70 */
    int32_t ring2_cap_78;        /* +0x78 */
    int32_t ring2_head_7c;       /* +0x7c */
    int32_t ring2_count_80;      /* +0x80 */
};

/* Hotbar-tooltip-content scale (0x14060bb90): unconditional
   slot+0xf0 on +0x58/+0x60/+0x80/+0x68/+0x70, null-guarded +0x78.
   No byte+0x1c write in pdc (guarded branch only). Zero strings. */
struct c_ui_hotbar_tooltip_content_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 (null-guarded) */
    void *elem_80;               /* +0x80 */
};

/* Component-highlight-hotbar pulse (0x14060a740): generic update;
   slider clear 0x1408d27c0(this+0x60); elem_58 slot+0xf0 with
   factor trunc((trunc(float+0x74*255 [0x140bb4c74])/255) *
   (byte+0x94/255) * 255); child+0xc = -(float+0x14) *
   (1.0f [0x140bb434c] - float+0x74) (sign mask 0x140bb6380).
   Zero strings. */
struct c_ui_component_highlight_hotbar {
    uint8_t opaque_00[0x14];
    float height_14;             /* +0x14 */
    uint8_t opaque_18[0x40];     /* +0x18..+0x57 */
    void *elem_58;               /* +0x58 */
    uint8_t opaque_60[0x14];     /* +0x60..+0x73 (clear target +0x60) */
    float anim_74;               /* +0x74 */
    uint8_t opaque_78[0x1c];     /* +0x78..+0x93 */
    uint8_t flag_94;             /* +0x94 (factor byte) */
    uint8_t opaque_95[3];
};

/* Logic-tool-tooltip scale (0x140615210): base 0x14025ce20, then
   unconditional slot+0xf0(arg3) on elems +0xa0..+0xc0; tail +0xc0.
   No null tests. Zero strings. */
struct c_ui_vehicle_editor_logic_tool_tooltip_scale {
    uint8_t opaque_00[0xa0];
    void *elem_a0;               /* +0xa0 */
    void *elem_a8;               /* +0xa8 */
    void *elem_b0;               /* +0xb0 */
    void *elem_b8;               /* +0xb8 */
    void *elem_c0;               /* +0xc0 (tail) */
};

/* Research-button scale (0x1406043c0): unconditional slot+0xf0 on
   +0x78/+0x70; if [this+0x58] nonnull: slot+0xf0 on +0x60 then +0x68,
   each factor zeroed unless dword [child58+0x44]==1. No byte+0x1c
   store. Zero strings. */
struct c_ui_map_research_button_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 (state gate ptr) */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
};

/* File-list-entry scale (0x140256ac0): unconditional slot+0xf0(arg3)
   on +0x58/+0x68/+0x70/+0x78; +0x60 factor zeroed when
   dword+0x88<=0 (unsigned cmovbe); byte+0x1c=(arg3!=0). */
struct c_ui_element_file_list_entry_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 (gated factor) */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    uint8_t opaque_80[8];
    int32_t field_88;            /* +0x88 (unsigned gate) */
};

/* File-list scale (0x140257ca0): rows ring loop {buf+0x58,cap+0x60,
   head+0x64,count+0x68}: slot+0xf0(arg3) only when row byte+0x120!=0;
   then slot+0xf0 on +0x80; byte+0x1c=(arg3!=0). Zero strings. */
struct c_ui_element_file_list_scale {
    uint8_t opaque_00[0x58];
    void *rows_buf_58;           /* +0x58 */
    int32_t rows_cap_60;         /* +0x60 */
    int32_t rows_head_64;        /* +0x64 */
    int32_t rows_count_68;       /* +0x68 */
    uint8_t opaque_6c[0x14];     /* +0x6c..+0x7f */
    void *elem_80;               /* +0x80 */
};

/* Pause-multiplayer-waiting scale (0x14079e290): unconditional
   slot+0xf0 on +0x58/+0x60; +0x68 factor zeroed when
   byte[elem68+0xa0]==0; +0x70 factor zeroed when byte+0x85==0;
   tail-jmp +0x70 slot+0xf0. Zero strings. */
struct c_ui_pause_menu_multiplayer_waiting_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 (child-gated factor) */
    void *elem_70;               /* +0x70 (tail, flag85-gated) */
    uint8_t opaque_78[0xd];
    uint8_t flag_85;             /* +0x85 (tail factor gate) */
};

/* Microprocessor-designer scale (0x14063e820): unconditional
   slot+0xf0 on +0x58/+0x60, shared 0x140251490 on +0x68, then
   +0x78/+0x80, tail +0x70. No null tests. Zero strings. */
struct c_ui_microprocessor_designer_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 (shared scale) */
    void *elem_70;               /* +0x70 (tail) */
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
};

/* Component-button scale (0x14060e340): if byte+0x88!=0 and
   0x140609830([this+0x58]) returns 0, factor kept; else factor=0.
   Then unconditional slot+0xf0 on +0x70/+0x78/+0x68, tail +0x60.
   Zero strings. */
struct c_ui_component_button_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 (query target) */
    void *elem_60;               /* +0x60 (tail) */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    uint8_t opaque_80[8];
    uint8_t flag_88;             /* +0x88 (gate byte) */
};

/* Scroll-container pulse (0x14024c1d0): generic update; damped
   float+0x74 toward float+0x78 ((+0x78-+0x74)*0.2f [0x140bb3ff0]
   +cur); if byte[[this+0xa8]+0x1e]!=0 snap to +0x78, else
   0x1402469c0 on [this+0xa8] (r8=arg2, float+0x14 passed); then
   -float+0x74 (sign mask) -> [this+0xa0]+0xc and [this+0x80]+0xc.
   Zero strings. */
struct c_ui_element_scroll_container_pulse {
    uint8_t opaque_00[0x14];
    float width_14;              /* +0x14 */
    uint8_t opaque_18[0x58];     /* +0x18..+0x6f */
    float damp_70;               /* +0x70 (passed to 0x1402469c0) */
    float scroll_74;             /* +0x74 (current) */
    float target_78;             /* +0x78 (target) */
    uint8_t opaque_7c[4];
    void *elem_80;               /* +0x80 */
    uint8_t opaque_88[0x18];     /* +0x88..+0x9f */
    void *elem_a0;               /* +0xa0 */
    void *elem_a8;               /* +0xa8 (pressed byte +0x1e) */
};

/* Map-tooltip-content scale (0x140697170): unconditional slot+0xf0
   on +0x58; +0x60/+0x68 factor zeroed when byte+0x70==0;
   byte+0x1c=(arg3!=0). Zero strings. */
struct c_ui_map_tooltip_content_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 (flag70-gated) */
    void *elem_68;               /* +0x68 (flag70-gated) */
    uint8_t flag_70;             /* +0x70 (factor gate) */
    uint8_t opaque_71[7];
};

/* Inventory-bar pulse (0x1405c7c20): generic update; slot index
   dword+0x214 into ptr array at this+0x80 (step 8); if elem+0xf0==0
   and elem+0xf1!=0 keep counters, else decrement dword+0x21c
   (floored at 0 via outer if); when dword+0x21c==0 decrement
   byte+0x219 (floored); tail-jmp own slot+0xf0 with
   r8d=byte+0x218. Zero strings. */
struct c_ui_element_inventory_bar_pulse {
    uint8_t opaque_00[0x80];
    void *slot_80[16];           /* +0x80..+0xff (index dword+0x214) */
    uint8_t opaque_100[0x114];   /* +0x100..+0x213 */
    int32_t slot_idx_214;        /* +0x214 */
    uint8_t scale_218;           /* +0x218 (tail-jmp factor byte) */
    uint8_t counter_219;         /* +0x219 */
    uint8_t opaque_21a[2];
    int32_t counter_21c;         /* +0x21c */
};

/* Map-context-menu pulse (0x140697f20): generic update; three
   dampers: pairs (+0xbc<->+0xc0), (+0xcc<->+0xd0), (+0xc4<->+0xc8)
   with factor float+0xd4 ((tgt-cur)*f+cur, cur stored to
   +0xbc/+0xcc/+0xc4 in pdc order); tail body: colour from
   trunc(float+0xbc*255.0f [0x140bb4c74]) byte-compare stored on
   [this+0x58]+0x58; rows ring loop {buf+0x98,cap+0xa0,head+0xa4,
   count+0xa8}: slot+0xf0(trunc(float+0xbc*255)) per entry.
   Zero strings. */
struct c_ui_element_map_context_menu_pulse {
    uint8_t opaque_00[0x58];
    void *colour_elem_58;        /* +0x58 */
    uint8_t opaque_60[0x38];     /* +0x60..+0x97 */
    void *rows_buf_98;           /* +0x98 */
    int32_t rows_cap_a0;         /* +0xa0 */
    int32_t rows_head_a4;        /* +0xa4 */
    int32_t rows_count_a8;       /* +0xa8 */
    uint8_t opaque_ac[0x10];     /* +0xac..+0xbb */
    float cur_bc;                /* +0xbc */
    float tgt_c0;                /* +0xc0 */
    float cur_c4;                /* +0xc4 (third damper cur) */
    float tgt_c8;                /* +0xc8 */
    float cur_cc;                /* +0xcc (second damper cur) */
    float tgt_d0;                /* +0xd0 */
    float factor_d4;             /* +0xd4 */
};

/* Rectangle-button-toggle scale (0x14024e220): null-guarded slot+0xf0
   on +0xd0/+0xd8; if arg3==0: byte+0x1c=0, ret; else byte+0x1c=1,
   byte+0x74=arg3, null-guarded slot+0xf0 on +0x78, tail-jmp own
   slot+0xf0(dword+0x94 selector -> +0x6c/+0x70/+0x68, factor
   trunc(byte+0x74/255.0f[0x140bb4c74]*alpha255...*(0xff)[])).
   NOTE: tail body reuses this+0x58 elem colour byte-compare (pdc
   second body at 0x14024bc56 shared rect-press shape). Zero
   snprintf in pdc head; tail is colour work only. */
struct c_ui_element_rectangle_button_toggle_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 (tail colour elem) */
    uint8_t opaque_60[8];
    int32_t colour_68;           /* +0x68 (tail colour src) */
    int32_t colour_6c;           /* +0x6c */
    int32_t colour_70;           /* +0x70 */
    uint8_t scale_74;            /* +0x74 (= arg3 byte) */
    void *elem_78;               /* +0x78 */
    uint8_t opaque_80[0x14];     /* +0x80..+0x93 */
    int32_t colour_mode_94;      /* +0x94 (tail selector) */
    uint8_t opaque_98[0x38];     /* +0x98..+0xcf */
    void *elem_d0;               /* +0xd0 */
    void *elem_d8;               /* +0xd8 */
};

/* Tab-button-group button scale (0x14025a2e0): slot+0xf0(arg3) on
   +0x60/+0x68/+0x70, on +0x58 with factor arg3 only when
   byte[[this+0x60]+0x1d]==0 (cmove) else 0. No null tests. */
struct c_ui_element_tab_button_group_button_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
};

/* Named-editbox pulse (0x140258880): generic 0x1401df890 first,
   then colour dword 0xffe6e6e6 / 0x80e6e6e6 (alpha byte = byte
   [[this+0x80]+0x70]!=0 ? 0xff : 0x80) byte-compare stored on
   [this+0x58]+0x68, setter 0x140246fd0 on change only. */
struct c_ui_element_named_editbox_pulse {
    uint8_t opaque_00[0x58];
    void *text_elem_58;          /* +0x58 (colour dword +0x68) */
    uint8_t opaque_60[0x20];     /* +0x60..+0x7f */
    void *flag_elem_80;          /* +0x80 (byte +0x70) */
};

/* Info-panel scale (0x1406135f0): unconditional slot+0xf0(arg3)
   on +0x58/+0x60/+0x68/+0x70, tail-jmp +0x78. No null tests. */
struct c_ui_component_chooser_info_panel_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
};

/* Tab-button-group scale (0x14025a690): slot+0xf0(arg3) on
   +0x70, then rows loop over ptr array {buf+0x58,cap+0x60,
   head+0x64,count+0x68}; byte+0x1c=(arg3!=0). */
struct c_ui_element_tab_button_group_scale {
    uint8_t opaque_00[0x58];
    void *rows_buf_58;           /* +0x58 */
    int32_t rows_cap_60;         /* +0x60 */
    int32_t rows_head_64;        /* +0x64 */
    int32_t rows_count_68;       /* +0x68 */
    uint8_t opaque_6c[4];
    void *elem_70;               /* +0x70 */
};

/* Pause-multiplayer-waiting pulse (0x14079e200): fade float+0x80
   toward byte+0x84 ? 1.0f [0x140bb434c] : 0.0f with 0.2f
   [0x140bb3ff0] damp, own slot+0xf0(trunc(fade*255.0f
   [0x140bb4c74])); tail is the shared generic children update
   0x1401df890 body (not this pulse's own code). */
struct c_ui_pause_menu_multiplayer_waiting_pulse {
    uint8_t opaque_00[0x80];
    float fade_80;               /* +0x80 */
    uint8_t shown_84;            /* +0x84 */
};

/* Save-game-dialog pulse (0x14079e9b0): same shape, fields +0x98
   fade / byte+0x9c shown. */
struct c_ui_element_save_game_dialog_pulse {
    uint8_t opaque_00[0x98];
    float fade_98;               /* +0x98 */
    uint8_t shown_9c;            /* +0x9c */
};

/* Component-properties-drawer pulse (0x1402e4270): generic
   0x1401df890 first; if byte+0x60!=0: float+0x78 damped toward
   0.0f (*0.2f [0x140bb3ff0]), stored +0x78 and to elem
   [this+0x70]+0x08; tail is the shared relayout body
   (0x14024c770 family) reached via the pdc tail-jmp target. */
struct c_ui_component_properties_drawer_pulse {
    uint8_t opaque_00[0x60];
    uint8_t shown_60;            /* +0x60 */
    uint8_t opaque_61[0xf];
    void *elem_70;               /* +0x70 */
    float fade_78;               /* +0x78 */
};

/* Percent-bar scale (0x14024cfb0): if arg3==0: byte+0x1c=0 ret;
   else byte+0x1c=1, slot+0xf0(arg3) on +0x58/+0x60, null-guarded
   +0x68. */
struct c_ui_element_percent_bar_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 (null-guarded) */
};

/* Text-icon scale (0x140249680): if arg3==0: byte+0x1c=0 ret;
   else byte+0x1c=1, slot+0xf0(arg3) on +0x58/+0x68, tail-jmp
   +0xb0. No null tests. */
struct c_ui_element_text_icon_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    uint8_t opaque_60[8];
    void *elem_68;               /* +0x68 */
    uint8_t opaque_70[0x40];     /* +0x70..+0xaf */
    void *elem_b0;               /* +0xb0 */
};

/* Name-plate scale (0x140795570): slot+0xf0(arg3) on +0x58/+0x68;
   +0x60 factor = trunc((arg3/255.0f)^2*255.0f) [0x140bb4c74]. */
struct c_ui_network_hud_name_plate_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
};

/* Research-icon scale (0x1405be810): unconditional slot+0xf0(arg3)
   on +0x58/+0x70; null-guarded +0x60/+0x68. */
struct c_ui_research_icon_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    uint8_t opaque_5c[4];        /* +0x5c..+0x5f */
    void *elem_60;               /* +0x60 (null-guarded) */
    void *elem_68;               /* +0x68 (null-guarded) */
    void *elem_70;               /* +0x70 */
    uint8_t tailpad_78[8];       /* sizeof rounds to 0x80 (ptr alignment) */
};

/* Component-highlight pulse (0x14060a440): generic 0x1401df890;
   slider clear 0x1408d27c0(this+0x68); elem_58 slot+0xf0 factor
   trunc((trunc(float+0x7c*255[0x140bb4c74])/255)*(byte+0x9c/255)*255).
   Distinct fields from c_ui_component_highlight_hotbar (+0x74/+0x94). */
struct c_ui_component_highlight_pulse {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    uint8_t opaque_60[0x1c];     /* +0x60..+0x7b */
    float factor_7c;             /* +0x7c */
    uint8_t opaque_80[0x1c];     /* +0x80..+0x9b (slider ring at +0x68) */
    uint8_t factor_9c;           /* +0x9c */
};

struct c_ui_research_icon_scale2 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 (null-guarded) */
    void *elem_68;               /* +0x68 (null-guarded) */
    void *elem_70;               /* +0x70 */
};

/* --- pulse56 batch (122..104 B) --- */
/* tutorial_popup_interface pulse 0x1407a2990: fade float+0xb0 -> 1.0f
   (*0.2f [0x140bb3ff0]), own slot+0xf0 trunc(fade*255.0f [0x140bb4c74]);
   byte+0x1c=1 unconditional; tail call is shared generic update
   0x1401df890 (pdc artifact, not own code). Pdf bbsum error - pdc only. */
struct c_ui_tutorial_popup_pulse {
    uint8_t opaque_00[0xb0];
    float fade_b0;               /* +0xb0 */
};
/* rogue_mode_end_screen pulse 0x1405ca6d0: generic 0x1401df890;
   float+0x84 += byte+0x80 ? +0.005555556f [0x140bb3db4] : -same,
   clamp 0..1 (minss 1.0f), own slot+0xf0 trunc(*255.0f) tail-jmp. */
struct c_ui_rogue_mode_end_screen_pulse {
    uint8_t opaque_00[0x80];
    uint8_t shown_80;            /* +0x80 */
    uint8_t opaque_81[3];
    float fade_84;               /* +0x84 */
};
/* rogue_mode_end_screen scale 0x1405cb0d0: unconditional slot+0xf0(arg3)
   on elems +0x58/+0x60/+0x68, tail +0x70; no null tests, no byte+0x1c. */
struct c_ui_rogue_mode_end_screen_scale {
    uint8_t opaque_00[0x58];
    void *elem_58; void *elem_60; void *elem_68; void *elem_70;
};
/* vehicle_component_data_table scale 0x140250fd0: rows ring
   {buf+0x60,cap+0x68,head+0x6c,count+0x70} slot+0xf0(arg3) per entry. */
struct c_ui_vehicle_component_data_table_scale {
    uint8_t opaque_00[0x60];
    void *rows_buf_60;           /* +0x60 */
    uint32_t rows_cap_68;        /* +0x68 */
    uint32_t rows_head_6c;       /* +0x6c */
    uint32_t rows_count_70;      /* +0x70 */
};
/* env_mod_selector playlist_list container scale 0x140256e30: rows ring
   {buf+0x58,cap+0x60,head+0x64,count+0x68} slot+0xf0(arg3) per entry. */
struct c_ui_playlist_list_container_scale {
    uint8_t opaque_00[0x58];
    void *rows_buf_58;           /* +0x58 */
    uint32_t rows_cap_60;        /* +0x60 */
    uint32_t rows_head_64;       /* +0x64 */
    uint32_t rows_count_68;      /* +0x68 */
    uint32_t pad_6c;             /* +0x6c tail pad */
};
/* location_selector location scale 0x1406472c0: unconditional slot+0xf0
   on +0x60/+0x68/+0x70, tail +0x78; no null tests. */
struct c_ui_location_elem_scale {
    uint8_t opaque_00[0x60];
    void *elem_60; void *elem_68; void *elem_70; void *elem_78;
};
/* active_research_panel scale 0x1406064e0: unconditional slot+0xf0 on
   +0x78 first, then +0x60/+0x68, tail +0x70; no null tests. */
struct c_ui_active_research_panel_scale {
    uint8_t opaque_00[0x60];
    void *elem_60; void *elem_68; void *elem_70_f703; void *elem_78;
};
/* trouser_style list_item scale 0x1408e0250: slot+0xf0 on +0x68/+0x70;
   +0x78 factor kept only when byte+0x84!=0 (cmove zero else), tail-jmp. */
struct c_ui_trouser_list_item_scale {
    uint8_t opaque_00[0x68];
    void *elem_68; void *elem_70; void *elem_78;
    uint8_t opaque_80[0x4];      /* +0x80..+0x83 */
    uint8_t flag_84;             /* +0x84 */
    uint8_t pad_85[7];           /* +0x85..+0x8b */
};
/* microprocessor (designer) scale 0x14063dca0: slot+0xf0 on +0x58;
   rows ring {buf+0x60,cap+0x68,head+0x6c,count+0x70} slot+0xf0 per entry. */
struct c_ui_designer_microprocessor_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *rows_buf_60;           /* +0x60 */
    uint32_t rows_cap_68;        /* +0x68 */
    uint32_t rows_head_6c;       /* +0x6c */
    uint32_t rows_count_70;      /* +0x70 */
};
/* microprocessor (designer) pulse 0x14063dc30: generic 0x1401df890;
   pos floats +0x10/+0x14 lerp toward targets +0x78/+0x7c *0.3f
   [0x140bb4074]; tail-jmp [elem_58 slot+0x110] (position setter). */
struct c_ui_designer_microprocessor_pulse {
    uint8_t opaque_00[0x10];
    float pos_x_10;              /* +0x10 */
    float pos_y_14;              /* +0x14 */
    uint8_t opaque_18[0x40];     /* +0x18..+0x57 */
    void *elem_58;               /* +0x58 */
    uint8_t opaque_60[0x18];     /* +0x60..+0x77 */
    float tgt_x_78;              /* +0x78 */
    float tgt_y_7c;              /* +0x7c */
};
/* tab_button_group pulse 0x14025a620: per-row float+0x14 damped toward
   this+0x14 (minus 0.02f [0x140bb3e30] when row byte+0x78==0) *0.2f
   [0x140bb3ff0]; rows ring {buf+0x58,cap+0x60,head+0x64,count+0x68};
   tail is shared generic update 0x1401df890 (pdc artifact). */
struct c_ui_element_tab_button_group_pulse {
    uint8_t opaque_00[0x14];
    float pos_y_14;              /* +0x14 */
    uint8_t opaque_18[0x40];     /* +0x18..+0x57 */
    void *rows_buf_58;           /* +0x58 */
    uint32_t rows_cap_60;        /* +0x60 */
    uint32_t rows_head_64;       /* +0x64 */
    uint32_t rows_count_68;      /* +0x68 */
};

/* --- pulse57 batch (104..90 B) --- */
/* file_list list_button scale 0x140257540: unconditional slot+0xf0(arg3)
   on elem_58; null-guarded slot+0xf0 on +0x60/+0x68 (test rcx,rcx). */
struct c_ui_file_list_button_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 (null-guarded) */
    void *elem_68;               /* +0x68 (null-guarded) */
};
/* workshop_chooser workshop_list_item scale 0x140628b70: unconditional
   slot+0xf0(arg3) on +0x58/+0x60; elem_68 factor kept only when
   byte+0xb0==0 (jne skip @0x140628bb1). */
struct c_ui_workshop_list_item_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 (gated byte+0xb0==0) */
    uint8_t opaque_70[0x40];     /* +0x70..+0xaf */
    uint8_t flag_b0;             /* +0xb0 */
};
/* community_links pulse 0x1406ff540: generic 0x1401df890 FIRST;
   float+0x7c damped toward byte+0x78?1.0f [0x140bb434c]:0.0f *0.2f
   [0x140bb3ff0]; own slot+0xf0 trunc(fade*255.0f [0x140bb4c74]) tail-jmp. */
struct c_ui_community_links_pulse {
    uint8_t opaque_00[0x78];
    uint8_t shown_78;            /* +0x78 */
    uint8_t opaque_79[3];
    float fade_7c;               /* +0x7c */
};
/* load_microprocessor tab pulse 0x140602760: base 0x140251370, then
   packs floats ([[this+0x98]+0x10], [this+0xa0]+0xc - [[this+0x98]+0x74]
   + [[this+0x98]+0x14]) into r8/r9 and tail-jmps 0x140255200 (shared
   hit-test/pos helper, 580 B, NOT own code - the long loop in the pdc is
   that helper's body). */
struct c_ui_load_microprocessor_tab_pulse {
    uint8_t opaque_00[0x98];
    void *elem_98;               /* +0x98 */
    void *elem_a0;               /* +0xa0 */
};
/* chat_box scale 0x14079f0a0: unconditional slot+0xf0(arg3) on
   +0x70/+0x60, tail-jmp +0x58; no null tests. */
struct c_ui_chat_box_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 (tail) */
    void *elem_60;               /* +0x60 */
    uint8_t opaque_68[8];
    void *elem_70;               /* +0x70 */
};
/* new_game_view settings_location scale 0x1406eb360: unconditional
   slot+0xf0(arg3) on +0x60/+0x68, tail-jmp +0x70; no null tests. */
struct c_ui_settings_location_scale {
    uint8_t opaque_00[0x60];
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 (tail) */
};
/* designer logic_node_button scale 0x14063da60: unconditional slot+0xf0
   (arg3) on +0x60/+0x70, tail-jmp +0x68; no null tests. */
struct c_ui_designer_logic_node_button_scale {
    uint8_t opaque_00[0x60];
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 (tail) */
    void *elem_70;               /* +0x70 */
};
/* text_icon_button scale 0x140259d80: unconditional slot+0xf0(arg3) on
   +0x58/+0x68, tail-jmp +0x60; no null tests. */
struct c_ui_text_icon_button_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 (tail) */
    void *elem_68;               /* +0x68 */
};
/* research_button pulse 0x140604360: generic 0x1401df890 FIRST;
   if byte+0xa8!=0: pos floats +0x08/+0x0c damped toward +0xa0/+0xa4
   ((tgt-cur)*0.2f [0x140bb3ff0]+cur). */
struct c_ui_research_button_pulse {
    uint8_t opaque_00[0x08];
    float pos_x_08;              /* +0x08 */
    float pos_y_0c;              /* +0x0c */
    uint8_t opaque_10[0x90];     /* +0x10..+0x9f */
    float tgt_x_a0;              /* +0xa0 */
    float tgt_y_a4;              /* +0xa4 */
    uint8_t shown_a8;            /* +0xa8 */
};
/* component_highlight_hotbar scale 0x14060a920: factor =
   trunc((trunc(float+0x74*255 [0x140bb4c74])/255)*(arg3/255)*255) into
   slot+0xf0 on elem_58 (init-style max-factor, cf. highlight pulse
   0x14060a740); byte+0x94=arg3 stored. Distinct from highlight scale. */
struct c_ui_component_highlight_hotbar_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    uint8_t opaque_60[0x14];     /* +0x60..+0x73 */
    float factor_74;             /* +0x74 */
    uint8_t opaque_78[0x1c];     /* +0x78..+0x93 */
    uint8_t scale_94;            /* +0x94 */
};
/* component_highlight scale 0x14060a5c0: same shape, fields
   float+0x7c / byte+0x9c (cf. highlight pulse fields). */
struct c_ui_component_highlight_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    uint8_t opaque_60[0x1c];     /* +0x60..+0x7b */
    float factor_7c;             /* +0x7c */
    uint8_t opaque_80[0x1c];     /* +0x80..+0x9b */
    uint8_t scale_9c;            /* +0x9c */
};
/* editbox scale 0x1402508f0: dword+0x6c=arg3; elem_78 byte+0x102 =
   trunc(((byte[elem78+0x68]?255:128)/255)*(arg3/255)*255), where the
   128/255 selection is cmovne on byte[elem78+0x68]!=0 (eax=0x80 default,
   r10d=0xff when set); byte+0x1c = (arg3!=0) via setne -- NOTE: the
   visibility byte tracks arg3, NOT the elem78+0x68 gate. */
struct c_ui_element_editbox_scale {
    uint8_t opaque_00[0x1c];
    uint8_t visible_1c;          /* +0x1c */
    uint8_t opaque_1d[0x4f];     /* +0x1d..+0x6b */
    uint32_t scale_6c;           /* +0x6c */
    uint8_t opaque_70[8];
    void *elem_78;               /* +0x78 (byte+0x68 gate, byte+0x102 out) */
};
/* mission-editor warning-button scale 0x14064b520: slot+0xf0(arg3) on
   elem_58 unconditional; elem_60 factor zeroed when byte+0x68==0
   (cmove @0x14064b556); tail-jmp. No null tests. */
struct c_ui_mission_editor_warning_button_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    uint8_t gate_68;             /* +0x68 */
};
/* save-new-file-dialog pulse 0x14062a660: base 0x140251370 first; if
   byte+0xd8!=0: traversal+0x190 = [[this+0x88]+0x78], slot+0x78 on it,
   byte+0xd8=0 (one-shot focus transfer). */
struct c_ui_save_new_file_dialog_pulse {
    uint8_t opaque_00[0x88];
    void *elem_88;               /* +0x88 ([[elem_88]+0x78]) */
    uint8_t opaque_90[0x48];     /* +0x90..+0xd7 */
    uint8_t pending_d8;          /* +0xd8 */
};
/* new-group-dialog pulse 0x140626920: same shape, flag byte+0xc8. */
struct c_ui_new_group_dialog_pulse {
    uint8_t opaque_00[0x88];
    void *elem_88;               /* +0x88 */
    uint8_t opaque_90[0x38];     /* +0x90..+0xc7 */
    uint8_t pending_c8;          /* +0xc8 */
};
/* named-editbox scale 0x140258910: slot+0xf0(arg3) on +0x58/+0x80;
   byte+0x1c=(arg3!=0) setne. No null tests. */
struct c_ui_named_editbox_scale {
    uint8_t opaque_00[0x1c];
    uint8_t visible_1c;          /* +0x1c */
    uint8_t opaque_1d[0x3b];     /* +0x1d..+0x57 */
    void *elem_58;               /* +0x58 */
    uint8_t opaque_60[0x20];     /* +0x60..+0x7f */
    void *elem_80;               /* +0x80 */
};
/* named-slider scale 0x14024eff0: slot+0xf0(arg3) on +0x58/+0x90;
   byte+0x1c=(arg3!=0). No null tests. */
struct c_ui_named_slider_scale {
    uint8_t opaque_00[0x1c];
    uint8_t visible_1c;          /* +0x1c */
    uint8_t opaque_1d[0x3b];     /* +0x1d..+0x57 */
    void *elem_58;               /* +0x58 */
    uint8_t opaque_60[0x30];     /* +0x60..+0x8f */
    void *elem_90;               /* +0x90 */
};
/* background pulse 0x140246700: if counter dword+0x64 != target
   dword+0x68 (unsigned): byte+0x6c!=0 -> counter++ toward target
   (0x140246711 inc); byte+0x6c==0 -> counter-- toward 0 (test edx
   + dec 0x140246719); store clamped counter; own slot+0xf0 with
   trunc((255.0f [0x140bb4c74]/target_dword+0x68)*counter). NOTE divss
   by dword+0x68 - zero target divides by zero (no guard seen). */
struct c_ui_element_background_pulse {
    uint8_t opaque_00[0x64];
    uint32_t counter_64;         /* +0x64 */
    uint32_t target_68;          /* +0x68 */
    uint8_t toward_6c;           /* +0x6c */
};
/* named-dropdown (clothing_mesh enum) scale 0x1408a6ce0:
   slot+0xf0(arg3) on +0x70/+0x78; byte+0x1c=(arg3!=0). No null tests. */
struct c_ui_named_dropdown_clothing_scale {
    uint8_t opaque_00[0x1c];
    uint8_t visible_1c;          /* +0x1c */
    uint8_t opaque_1d[0x53];     /* +0x1d..+0x6f */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
};
/* slider scale 0x14024e8e0: slot+0xf0(arg3) on +0x58/+0x60;
   byte+0x1c=(arg3!=0). No null tests. */
struct c_ui_slider_scale {
    uint8_t opaque_00[0x1c];
    uint8_t visible_1c;          /* +0x1c */
    uint8_t opaque_1d[0x3b];     /* +0x1d..+0x57 */
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
};
/* notification-icon scale 0x14024d260: same shape as slider scale
   (+0x58/+0x60 forwards, byte+0x1c=(arg3!=0)). */
struct c_ui_notification_icon_scale {
    uint8_t opaque_00[0x1c];
    uint8_t visible_1c;          /* +0x1c */
    uint8_t opaque_1d[0x3b];     /* +0x1d..+0x57 */
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
};
/* rectangle-button scale 0x14024b9b0: arg3==0 -> byte+0x1c=0 ret;
   else byte+0x1c=1, byte+0x74=arg3, null-guarded slot+0xf0 on +0x78,
   then [btn+0x94]-selector tail paint (colour bytes from
   +0x68/+0x6c/+0x70 scaled by byte+0x74/255.0f [0x140bb4c74],
   byte-compare stored on [elem+0x58]+0x58 and [[elem+0x60]+0xa8]).
   The tail body (@0x14024bbb0) is this scale's own tail-jmp target
   (same-function continuation), not a separate function. */
struct c_ui_rectangle_button_scale {
    uint8_t opaque_00[0x1c];
    uint8_t visible_1c;          /* +0x1c */
    uint8_t opaque_1d[0x3b];     /* +0x1d..+0x57 */
    void *elem_58;               /* +0x58 (colour holder 0x58) */
    void *elem_60;               /* +0x60 (colour holder 0xa8) */
    uint32_t colour_68;          /* +0x68 */
    uint32_t colour_6c;          /* +0x6c */
    uint32_t colour_70;          /* +0x70 */
    uint8_t scale_74;            /* +0x74 */
    uint8_t opaque_75[3];
    void *elem_78;               /* +0x78 (null-guarded forward) */
    uint8_t opaque_80[0x14];     /* +0x80..+0x93 */
    uint32_t selector_94;        /* +0x94 */
};
/* component-chooser pulse 0x1406139a0: own slot+0xf0(arg3) [NOT a
   scale - afl name virtual_24]; tail is shared generic update
   0x1401df890 (ring +0x30, pos inherit +0x48/+0x49). Own head: only
   [this+0x88] negated-byte read before the slot+0xf0 call, consumed
   by the callee. */
struct c_ui_component_chooser_pulse {
    uint8_t opaque_00[0x88];
    uint8_t flag_88;             /* +0x88 */
};
/* slider virtual_248 0x14024e890 (78 B ONLY): if r8 == [this+0x60]
   (focused handle): clamped pos float at [r8+0x08] clamped against
   [this+0x10]-[r8+0x10], stored back; this+0x74 = (1.0f
   [0x140bb434c] / ([this+0x10]-[r8+0x10])) * clamped. Falls off with
   jmp 0x14024eb10 (separate afl fn, 197 B: value getter +
   unconditional formatted set-text) - pdc's long tail after the jmp
   is the 0x14024eb10 body + further neighbours, NOT this function. */
struct c_ui_slider_v248 {
    uint8_t opaque_00[0x08];
    float pos_08;                /* +0x08 (handle elem) */
    uint8_t pad_0c[4];
    float end_10;                /* +0x10 */
};
/* component-chooser scale 0x1406139f0 (77 B): unconditional slot+0xf0(arg3)
   on +0x78, tail-jmp +0x80; no null tests. */
struct c_ui_component_chooser_scale {
    uint8_t opaque_00[0x78];
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 (tail forward) */
};
/* language-tab warning-icon scale 0x1406f7cc0 (74 B): slot+0xf0 on +0x68,
   tail-jmp +0x58; no null tests. */
struct c_ui_warning_icon_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 (tail forward) */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
};
/* map button push scale 0x140697740 (74 B): slot+0xf0 on +0x68,
   tail-jmp +0x70; no null tests. */
struct c_ui_map_button_push_scale {
    uint8_t opaque_00[0x68];
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 (tail forward) */
};
/* env-mod named-checkbox scale 0x14025d190 (74 B): slot+0xf0 on +0x60,
   tail-jmp +0x58; no null tests. */
struct c_ui_env_mod_named_checkbox_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 (tail forward) */
    void *elem_60;               /* +0x60 */
};
/* new-game settings-mods scale 0x14025b110 (74 B): slot+0xf0 on +0x58,
   tail-jmp +0x60; no null tests. */
struct c_ui_settings_mods_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 (tail forward) */
};
/* settings-location pulse 0x1406eb310 (70 B): generic 0x1401df890 first;
   if byte+0x7c!=0: elem_68 slot+0x18(pulse) with (arg2 traversal, arg3),
   byte+0x7c=0 one-shot. */
struct c_ui_settings_location_pulse {
    uint8_t opaque_00[0x68];
    void *elem_68;               /* +0x68 */
    uint8_t opaque_70[0xc];
    uint8_t pending_7c;          /* +0x7c */
};
/* symmetry tooltip scale 0x140615580 (69 B): base 0x14025ce20 first, then
   tail-jmp slot+0xf0 on +0xa0; single elem, no null test. */
struct c_ui_symmetry_tool_tooltip_scale {
    uint8_t opaque_00[0xa0];
    void *elem_a0;               /* +0xa0 (tail forward) */
};
/* symbol-editor scale 0x14063cb90 (68 B): slot+0xf0 on +0x58, then
   float+0xc4 = (float)arg3 / 255.0f [0x140bb4c74]. */
struct c_ui_symbol_editor_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    uint8_t opaque_60[0x64];
    float scale_f_c4;            /* +0xc4 */
};
/* hotbar-tooltip-content pulse 0x14060b5c0 (66 B): generic 0x1401df890
   first; if [this+0x78] nonnull: [this+0x78] slot+0x18 with (arg2, arg3). */
struct c_ui_hotbar_tooltip_content_pulse {
    uint8_t opaque_00[0x78];
    void *elem_78;               /* +0x78 (null-guarded pulse forward) */
};
/* hud-interface pulse 0x1405c9ee0 (65 B): generic 0x1401df890 first;
   if dword+0x90!=0: dword+0x90-- and return; else tail-jmp
   [this+0x88] slot+0x128(dl=0,r8=0) hide. */
struct c_ui_hud_interface_pulse {
    uint8_t opaque_00[0x88];
    void *elem_88;               /* +0x88 (tail hide target) */
    uint32_t counter_90;         /* +0x90 */
};
/* icon scale 0x140244d50 (64 B): if byte+0x90!=arg3: byte+0x90=arg3,
   slot+0xf0 on +0x58, byte+0x1c=(arg3!=0) setne. */
struct c_ui_element_icon_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    uint8_t opaque_60[0x30];
    uint8_t scale_90;            /* +0x90 */
};
/* button-keypad-input pulse 0x140361980 (59 B): base 0x140251370 first,
   then tail-jmp [this+0xc0] slot+0x128(dl=byte+0x101, rdx=arg2). */
struct c_ui_button_keypad_input_pulse {
    uint8_t opaque_00[0xc0];
    void *elem_c0;               /* +0xc0 (tail forward) */
    uint8_t opaque_c8[0x39];
    uint8_t flag_101;            /* +0x101 */
};

/* --- final pulse/scale sweep batch (Dec 2026, all <=55 B). Shapes only;
   handler50 is the shared generic element field at +0x50. --- */
/* editbox_adv_text pulse 0x14025fe70 (55 B): generic update first, then if
   byte+0x1db!=0: dword+0x1e8++ capped at 0x3c (60) via cmova. */
struct c_ui_editbox_adv_text_pulse {
    uint8_t opaque_00[0x1db];
    uint8_t flag_1db;            /* +0x1db */
    uint8_t pad_1dc[0xc];
    uint32_t counter_1e8;        /* +0x1e8 (capped 60) */
};
/* scrollbar scale 0x140246760 (49 B): unconditional slot+0xf0(arg3) on
   elem_58; byte+0x1c=(arg3!=0) setne. */
struct c_ui_element_scrollbar_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
};
/* mission-tooltip scale 0x140248860 (46 B @afl, tail at 0x140248f10 is own
   continuation): dword+0x8c=arg3-byte; if arg3==0: dword+0x84=dword+0x80,
   dword+0x90=0, byte+0x70=arg3. Tail: colour bytes from dword+0x88 scaled
   by (byte+0x90/255.0f [0x140bb4c74])*(byte+0x8c/255.0f)*255.0f, slot+0xf0 on
   elem_58, dword color stored at [elem_60]+0x30, null-guarded slot+0xf0 on
   elem_68, byte+0x1c=(dword+0x8c!=0). */
struct c_ui_element_mission_tooltip_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 (dword+0x30 color store) */
    void *elem_68;               /* +0x68 (null-guarded) */
    uint8_t opaque_70[0x10];
    uint32_t scale_src_80;       /* +0x80 */
    uint32_t scale_dst_84;       /* +0x84 */
    uint32_t colour_88;          /* +0x88 */
    uint8_t scale_8c;            /* +0x8c (arg3 byte stored) */
    uint8_t pad_8d[3];
    uint8_t alpha_90;            /* +0x90 */
};
/* dropdown chrome forwarder 0x14089e580 (39 B): if byte[[this+0x98]+0x81]==0:
   if handler50 (+0x50) nonnull, tail-jmp handler slot+0xf8 (248). Pure
   forwarder (raw pd verified). */
struct c_ui_element_dropdown_list_chrome {
    uint8_t opaque_00[0x50];
    void *handler50_50;          /* +0x50 (shared generic handler50 field) */
    uint8_t opaque_58[0x40];
    void *gate_98;               /* +0x98 (byte+0x81 gate pointee) */
};
/* microprocessor/vehicle editor interface pulses 0x140644cb0/0x14062f180
   (34 B each): generic update first, then dword[[this+elem]+0x0c] = 0x3e19999a
   (0.15f). micro: elem at +0x118; vehicle: elem at +0x168. */
struct c_ui_editor_interface_pulse {
    uint8_t opaque_00[0x118];
    void *elem_118;              /* +0x118 (micro) */
};
struct c_ui_vehicle_editor_interface_pulse {
    uint8_t opaque_00[0x168];
    void *elem_168;              /* +0x168 */
};
/* new-game settings_mods pulse 0x1406eb5b0 (30 B): generic update first;
   if byte+0x6c!=0: byte+0x6c=0 (one-shot clear). */
struct c_ui_settings_mods_pulse {
    uint8_t opaque_00[0x6c];
    uint8_t flag_6c;             /* +0x6c */
};
/* vehicle-editor settings-box pulse 0x14061e4e0 (27 B): generic update
   first; float+0x5c damped toward (byte+0x58?0.0f:0.14f [0x140bb3f94])
   minus [elem_60]+0x08, *0.2f [0x140bb3ff0]; value stored to
   [elem_60]+0x08, [elem_68]+0x08 = v-[elem_60]+0x10, [elem_70]+0x08 and
   [elem_78]+0x08 same. */
struct c_ui_vehicle_editor_settings_box_pulse {
    uint8_t opaque_00[0x58];
    uint8_t flag_58;             /* +0x58 */
    uint8_t pad_59[3];
    float anim_5c;               /* +0x5c */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
};
/* capsule-vertical scale 0x140244710 (26 B): if byte+0xac!=arg3:
   byte+0xac=arg3, byte+0x1c=(arg3!=0). No forwards. */
struct c_ui_element_capsule_vertical_scale {
    uint8_t opaque_00[0xac];
    uint8_t scale_ac;            /* +0xac */
};
/* capsule scale 0x140243e20 (26 B): same shape, byte+0xc4. */
struct c_ui_element_capsule_scale {
    uint8_t opaque_00[0xc4];
    uint8_t scale_c4;            /* +0xc4 */
};
/* settings-mods scale (new_game_view) sibling already in file; keybinder
   scale 0x1405bec50 (14 B): tail-jmp slot+0xf0 on elem_58, unconditional. */
struct c_ui_keybinder_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 (tail forward) */
};
/* pause-menu-interface scale 0x1406055a0 (14 B): tail-jmp slot+0xf0 on
   elem_68. unlock_group scale 0x140605040 (14 B): tail-jmp on elem_60. */
struct c_ui_pause_interface_scale {
    uint8_t opaque_00[0x68];
    void *elem_68;               /* +0x68 (tail forward) */
};
struct c_ui_unlock_group_scale {
    uint8_t opaque_00[0x60];
    void *elem_60;               /* +0x60 (tail forward) */
};
/* help-popup scale 0x140265710 (12 B @afl, tail at 0x1402658f0 is own
   continuation): byte+0x110=arg3; factor from float+0x9c*float+0x6c*255.0f
   [0x140bb4c74] and (byte+0x110/255.0f)*(that/255.0f)*255.0f; slot+0xf0 on
   elem_f8, call slot+0xf0 on elem_100, tail-jmp slot+0xf0 on elem_f0. */
struct c_ui_help_popup_scale {
    uint8_t opaque_00[0x6c];
    float factor_6c;             /* +0x6c */
    uint8_t opaque_70[0x2c];
    float factor_9c;             /* +0x9c */
    uint8_t opaque_a0[0x50];
    void *elem_f0;               /* +0xf0 (tail forward) */
    void *elem_f8;               /* +0xf8 */
    void *elem_100;              /* +0x100 */
    uint8_t pad_108[8];
    uint8_t scale_110;           /* +0x110 (arg3 byte) */
};
/* env-mod-selector-text scale 0x140246f90 (11 B): if byte+0x6c!=arg3:
   byte+0x6c=arg3. rotation-image scale 0x140249d40 (17 B): same at +0x88. */
struct c_ui_env_mod_selector_text_scale {
    uint8_t opaque_00[0x6c];
    uint8_t scale_6c;            /* +0x6c */
};
struct c_ui_element_rotation_image_scale {
    uint8_t opaque_00[0x88];
    uint8_t scale_88;            /* +0x88 */
};
/* empty scroll receiver scale 0x14024bd10 (10 B): byte+0x1c=(arg3!=0) only. */
struct c_ui_empty_scroll_receiver_scale {
    uint8_t opaque_00[0x1c];
    uint8_t visible_1c;          /* +0x1c */
};
/* custom-thumbnail-picker pulse 0x140602c30 (5 B @afl, body continues at
   0x1402513ac - SHARED BASE PULSE 0x140251370 body region, not own code):
   base pulse shape (generic update, float lerps +0x60/+0x64/+0x68 *0.2f
   [0x140bb3ff0] / 1.0f [0x140bb434c] by byte+0x81, tail scale paint at
   0x140251413). No own-body churn. radar-slider pulse 0x1402de6d0 (5 B @afl,
   body at 0x1401df890 - generic update) likewise. loading_icon pulse
   0x140251650 (23 B @afl): float+0x70 -= const [0x140bb3fa0], then generic
   update tail; no own churn. */
struct c_ui_element_loading_icon_pulse {
    uint8_t opaque_00[0x70];
    float anim_70;               /* +0x70 */
};
/* single-elem tail forwards (14-21 B, unconditional, no null tests):
   mission-editor-location-image 0x1406469c0: byte+0x2a8=arg3, tail elem_58.
   component-stock-indicator 0x14060ac60: null-guarded elem_58.
   grid 0x140247f80: byte+0x6c gate + byte+0x1c setne, no forwards.
   icon-rect 0x140245430: byte+0x5c gate + setne. circle 0x140243600:
   byte+0x64 gate + setne. */
struct c_ui_mission_location_image_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 (tail forward) */
    uint8_t opaque_60[0x248];
    uint8_t scale_2a8;           /* +0x2a8 */
};
struct c_ui_component_stock_indicator_scale {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 (null-guarded forward) */
};
struct c_ui_element_grid_scale {
    uint8_t opaque_00[0x6c];
    uint8_t scale_6c;            /* +0x6c */
};
struct c_ui_element_icon_rectangle_scale {
    uint8_t opaque_00[0x5c];
    uint8_t scale_5c;            /* +0x5c */
};
struct c_ui_element_circle_scale {
    uint8_t opaque_00[0x64];
    uint8_t scale_64;            /* +0x64 */
};
/* ---- virtual_32 draws (session sweep close-out) ----
   All draws are textured-quads via batch executors 0x1401bb320 (pair A,
   trav+0xa0) / 0x1401bb820 (pair B, trav+0xd8) + quad pushers
   0x1401bb3a0/0x1401bb8b0/0x1401d18a0/0x1401d1b60/0x1401d1cf0/0x1401bba60
   + matrix build 0x140178570, then generic children draw 0x1401df950 or
   the shared 0x1401df950 body. Zero string/format/lang calls in all 22. */
/* editbox_adv_text draw 0x140260100 (1,670 B): gate bytes +0x1db/+0x1d9/
   +0x1ec/+0x1ef (selection/sub-object visibility), caret field +0x1e8
   (<0x1e gate for the 0x1401bec10 quad), bg string ptr at +0xe0 (word
   len *float+0xc0*float+0xd8*0.5f line box), text ptr +0x158 queued via
   0x1401bb3a0, line ring {buf+0xe8,cap+0xf0,head+0xf4,count+0xf8}
   stride 0x30 walked per draw pushing glyph quads 0x1401bba60 per line.
   Icon draw 0x140244ba0 (420 B): gated [this+0x60]!=0, half-size box
   scaled 0.4f [0x140bb40d4], colour dword+0x88, alpha byte+0x90/255.0f.
   Toggle-icon draw via 0x140247980 (467 B, FOUR-way texture select:
   [this+0x68] if nonzero, else [this+0x70], else [[this+0x78]+8], else
   [this+0x60] - each null-tested in sequence), alpha byte+0x5c,
   colour dword+0x58; pushers 0x1401d1cf0 (inner-select path) /
   0x1401d1b60 (outer path). Both share pair-B begin/exec/flush. */
struct c_ui_element_editbox_adv_text_draw {
    uint8_t opaque_00[0xc0];
    float line_h_c0;             /* +0xc0 (line box scale) */
    uint8_t opaque_c4[0x14];
    float line_w_d8;             /* +0xd8 */
    void *str_e0;                /* +0xe0 string obj (word len) */
    uint8_t opaque_e8[0x10];
    void *lines_f8;              /* +0xf8 line ring buf (cap f0/head f4) */
};
/* mission location_image draw 0x1406464a0 (1,305 B): generic draw first,
   then 6 string slots at +0x68/+0xb0/+0xf8/+0x140/+0x188/+0x1d0 (each
   pair ptr+0x70/0x78-style null-tested), colour literals per slot,
   alpha byte+0x2a8. Screen is image-with-6-labels. */
struct c_ui_mission_location_image_draw {
    uint8_t opaque_00[0x68];
    void *slot_68;               /* +0x68 string ptr (slot A) */
    void *slot_70;               /* +0x70 (slot A len/ptr) */
    uint8_t opaque_78[0x38];
    void *slot_b0;               /* +0xb0 */
    uint8_t opaque_b8[0x40];
    void *slot_f8;               /* +0xf8 */
    uint8_t opaque_100[0x40];
    void *slot_140;              /* +0x140 */
    uint8_t opaque_148[0x40];
    void *slot_188;              /* +0x188 */
    uint8_t opaque_190[0x40];
    void *slot_1d0;              /* +0x1d0 */
    uint8_t opaque_1d8[0xd0];
    uint8_t alpha_2a8;           /* +0x2a8 */
};
/* scissor pair (mission_tooltip 0x1402485e0 216 B / highlight_arrow
   0x14024a210 203 B, byte-identical shape): own byte gate (+0xa1 for
   tooltip, none for arrow) -> if global scissor-on byte [0x140cc3274]
   set: glDisable(GL_SCISSOR_TEST 0xc11) once, clear byte, generic draw,
   then if a scissor rect is active (qword[0x140cefe28] buffer, dword
   count [0x140cefe38], idx [0x140cefe34]/cap [0x140cefe30]): glScissor
   + glEnable(0xc11); byte restored 1. Stack depth discipline shared
   with symmetry_toolshelf draw (0x140247c00 -> scissor_push_detach
   0x140242120 / scissor_pop 0x140242370, global ring cap-min-32 grow).
   Percent-bar draw 0x14024ce30 (220 B): child draws [this+0x58]/[this+0x60]
   via slot+0x20 unconditional, [this+0x68] null-guarded, fill factor
   float+0x78*float+0x10 via helper 0x140242120/0x140242370 framing. */
/* view_container draw 0x1402512d0 (125 B; NOT a stub): if byte+0x80==0
   call scale synchroniser 0x140251490(byte+0x75), then tail-jmp into the
   shared generic draw 0x1401df950 body (pdc tail is THAT body - the
   {buf+0x30,cap+0x38,head+0x3c,count+0x40} ring walk with byte+0x1c
   gate + 0x1401e03d0 projection). map_context_menu draw 0x140697fc0
   (62 B) and point_button draw 0x14024a890 (5 B jmp stub) likewise
   tail-jmp 0x1401df950 with only a position tweak for context-menu
   (byte+0xdd ? float+0xc4 : -float+0xc4 [0x140bb50b0=-1.0f] + float+0xcc). */
struct c_ui_element_view_container_draw {
    uint8_t opaque_00[0x64];
    float off_64;                /* +0x64 (draw offset add) */
    float off_68;                /* +0x68 */
    uint8_t opaque_6c[9];
    uint8_t scale_75;            /* +0x75 (to 0x140251490) */
    uint8_t opaque_76[10];
    uint8_t flag_80;             /* +0x80 (==0 enables the sync call) */
};
/* mission_editor_load_vehicle_view virtual_312 0x140621580 (15,203 B):
   slot+0x138 directory-enumeration refresh (see PROGRESS 15:32 session).
   Enumerates 5 local directories (data/vehicles/tmp, data/backups/vehicles,
   rom/data/preset_vehicles_advanced/, data/preset_vehicles_advanced/,
   data/preset_subassemblies/) - "xml" suffix, ".png" preview, "vehicle"
   row create - then registers ONE Steam async enumeration via
   0x1401f7560(this+0x100, desc, callback 0x140625360, ctx=this) and calls
   0x140254760 on [[this+0x90]+0xa0]/[[this+0x98]+0xa0] when r8b arg3 != 0.
   Dispatched per fixed step from menu virtual_40 via helper 0x1406fbc60
   (ring walk calling slot+0x138 on each row), NOT a build. Row create
   via 0x140253c00/lookup 0x140254990 reuses rows by name (session 16).
   No operator-new / no snprintf in body; string churn is per-entry
   path builds (126x 1409a1120 append sites in pdc). */
struct c_ui_mission_load_vehicle_view_312 {
    uint8_t opaque_00[0x90];
    void *container_90;          /* +0x90 (local-list container, +0xa0 rows) */
    void *container_98;          /* +0x98 (workshop-list container, +0xa0 rows) */
    uint8_t opaque_a0[0x20];
    void *registry_c0;           /* +0xc0 (dup-check registry for 0x1401f0680) */
    uint8_t opaque_c8[0x70];
    void *async_enum_138;        /* +0x138 enum handle (=-1 while pending) */
    uint32_t async_state_140;    /* +0x140 async state dword (1 after register) */
};
/* vehicle_editor_load_microprocessor_view virtual_312 0x1406325f0 (9,281 B):
   same slot+0x138 shape for microprocessors: local dirs
   data/microprocessors/tmp + data/backups/microprocessors (+3 listing
   blocks via 0x1408b3ed0), then ONE Steam async enumeration at tail
   (0x1401f7560(this+0xd8, desc, callback 0x140634b30, ctx=this),
   byte [[this+0x98]+0xd1]=1. Registration is last (line ~2222/2261)
   unlike mission's mid-function. */
struct c_ui_vehicle_load_microprocessor_view_312 {
    uint8_t opaque_00[0x90];
    void *container_90;          /* +0x90 (secondary container, +0xd1 flag byte at sub+0xd1) */
    uint8_t opaque_98[0x18];
    void *registry_b0;           /* +0xb0 (dup-check registry for 0x1401f0680) */
    uint8_t opaque_b8[0x20];
    void *async_enum_d8;         /* +0xd8 enum object base (0x1401f7560 rcx) */
    uint8_t opaque_e0[0x30];
    void *async_handle_110;      /* +0x110 enum handle (=-1 while pending) */
    uint32_t async_state_118;    /* +0x118 async state dword */
};
/* playlist_script_editor tabs virtual_8 (vehicles 0x1406555f0 18,562 B /
   callbacks 0x14064d540 12,585 B): straight-line build trees.
   Head: base ctor 0x1402511c0, dword[this+0x6c]=0, dword[this+0x70]=0xbe0f5c29
   (-0.14f), slot+0x128 hide, then per-entry: alloc 0xb0/0x80 field rows
   via 0x14095ca68 + ctor 0x14024bd20 + push 0x1408fade0, name strings
   ("Vehicles"/"Callback Functions" headers) via 0x14017ca10/0x1409a1120.
   ~75/45 operator-new sites, ZERO snprintf/format/lang calls (string
   literals are API doc strings). One-shot build cost only. */
struct c_ui_playlist_tab_build_head {
    uint8_t opaque_00[0x6c];
    uint32_t field_6c;           /* +0x6c (zeroed at build head) */
    float field_70;              /* +0x70 (0xbe0f5c29 = -0.14f) */
    uint8_t opaque_74[0x14];
    void *first_row_88;          /* +0x88 (first field row) */
};
/* set_group_dialog virtual_312 0x1406260e0 (200 B) / confirm_cancel_dialog
   virtual_312 0x140264d00 (172 B): identical first blocks - write child
   float+0xc from -0.265f [0x140bb4fc4]: [elem_a8]+0xc=0, [elem_b8]+0xc=
   -0.165f (imm 0xbe28f5c3), [elem_b0]+0xc=-0.265f, xmm0-=[elem_b0]+0x14;
   if [this+0xd8] nonnull: xmm0+=-0.05f [0x140bb4f00], [elem_d8]+0xc=xmm0,
   xmm0-=[elem_d8]+0x14. Set-group then: -0.05f [0x140bb3ec0]->[elem_f0]+0xc,
   -0.075f [0x140bb3f10]->[elem_c0]+0xc, -0.1f [0x140bb3f50]->[elem_d0]+0xc,
   +-0.025f [0x140bb4ecc]->[elem_c8]+0xc, -0.14f |x|->[this+0x14].
   Confirm: +-0.1f [0x140bb4f44]->[elem_c0]+0xc, +-0.025f->[elem_d0]+0xc,
   [elem_c8]+0xc, -0.14f |x|->[this+0x14]. Layout-only, zero file/string. */
struct c_ui_set_group_dialog_312 {
    uint8_t opaque_00[0x14];
    float total_14;              /* +0x14 |computed| stored at end */
    uint8_t opaque_18[0x90];
    void *elem_a8;               /* +0xa8 ([+0xc]=0) */
    void *elem_b0;               /* +0xb0 ([+0xc]=-0.265f, minus [+0x14]) */
    void *elem_b8;               /* +0xb8 ([+0xc]=-0.165f) */
    void *elem_c0;               /* +0xc0 (chain store) */
    void *elem_c8;               /* +0xc8 (chain store) */
    void *elem_d0;               /* +0xd0 (chain store) */
    void *elem_d8;               /* +0xd8 (null-tested; chain store) */
    uint8_t opaque_e0[0x10];
    void *elem_f0;               /* +0xf0 (set-group only; confirm lacks) */
};
/* symmetry_toolshelf virtual_312 0x1406173e0 (45 B @afl, shared in 5 vtables):
   [[this+0x60]+0x10] += 0.05f [0x140bb3ec0] -> [this+0x10]; tail-jmp
   [elem_58 slot+0x110] with r8=this, xmm3=[this+0x14]. Layout-only. */
struct c_ui_symmetry_toolshelf_312 {
    uint8_t opaque_00[0x10];
    float pos_10;                /* +0x10 (accumulated) */
    float pos_14;                /* +0x14 (xmm3 forward) */
    uint8_t opaque_18[0x40];
    void *elem_58;               /* +0x58 (slot+0x110 tail target) */
    void *elem_60;               /* +0x60 ([+0x10] += 0.05f) */
};
/* paint_slider_toolshelf virtual_312 0x140618b20 (279 B @afl): zero-start
   chain: [elem_80]+0xc=0, xmm6=-[elem_80]+0x14 -> [elem_a0]+0xc, calls
   [elem_a0 slot+0x128](rdx,r8,-1); then walks elem_88/90/98/78 with
   +0.025f [0x140bb3e60] and writes |accum| chain into [elem_78]+0x10/+0x14,
   [this+0x10]+0.1f/[this+0x14]+0.1f [0x140bb3f50]; tail-jmp [elem_58
   slot+0x110]. Layout-only, zero file/string. */
struct c_ui_paint_slider_toolshelf_312 {
    uint8_t opaque_00[0x10];
    float pos_10;                /* +0x10 (+=0.1f at end) */
    float pos_14;                /* +0x14 (+=0.1f at end) */
    uint8_t opaque_18[0x40];
    void *elem_58;               /* +0x58 (slot+0x110 tail target) */
    uint8_t opaque_60[0x18];
    void *elem_78;               /* +0x78 ([+0x10]/[+0x14] stores) */
    void *elem_80;               /* +0x80 ([+0xc]=0, minus [+0x14]) */
    void *elem_88;               /* +0x88 (chain store) */
    void *elem_90;               /* +0x90 (chain store) */
    void *elem_98;               /* +0x98 (chain store) */
    void *elem_a0;               /* +0xa0 (slot+0x128 call, [+0x10] read) */
};
/* virtual_296 slot+0x128 batch (session 2026-12-09 16:xx): slot is OVERLOADED
   per class - visibility setter (shared 0x140251420), value-formatter
   (properties vec3/rotation/slider/text_* below), layout tail (capsule),
   file-list refresh (load_game_view), audio gate (ded20). Vtable qword
   census: 296 impls sit with two noop 0x14008fce0 before, RTTI string after
   (except capsule_virtual where slot+0x130 0x1402446f0 follows). */
struct c_ui_properties_vec3_display_296 {
    uint8_t opaque_00[0x68];
    void *vec_68;              /* +0x68 float[3] source ([rax]/[rax+4]/[rax+8] formatted %.2f) */
    uint8_t opaque_70[0x8];
    void *label_78;            /* +0x78 set-text target (0x140246f00) */
};
struct c_ui_properties_rotation_display_296 {
    uint8_t opaque_00[0x68];
    void *src_68;              /* +0x68 ptr {+0,+4,+8,+0x18,+0x28 floats} (sin/cos helpers 0x1409d769c/7f8c) */
    uint8_t opaque_70[0x8];
    void *label_78;            /* +0x78 set-text target */
};
struct c_ui_properties_text_infix_296 {
    /* text_infix_expression 0x1402e1010 / _bool 0x1402e1770 share layout;
       bool uses parse helpers 0x1401ec1a0/260/d010 instead of 0x1401e8060/b2d0/8120 */
    uint8_t opaque_00[0x68];
    void *text_68;             /* +0x68 cached text str (len +0x70) */
    uint8_t opaque_70[0x18];
    void *label_88;            /* +0x88 status label (colour dword +0x68) */
    void *editbox_90;          /* +0x90 ([+0x78] sub {str+0xb8,len+0xc0}) */
    void *cache_98;            /* +0x98 cached string (compare 0x1409a1850 vs +0x98) */
    int32_t cache_len_a0;      /* +0xa0 */
    uint8_t opaque_a4[4];
};
struct c_ui_properties_text_float_296 {
    uint8_t opaque_00[0x68];
    void *value_68;            /* +0x68 formatted target */
    uint8_t opaque_70[0x18];
    void *editbox_88;          /* +0x88 ([+0x78] sub) */
};
struct c_ui_properties_slider_radar_296 {
    uint8_t opaque_00[0x68];
    void *out_68;              /* +0x68 float out */
    uint8_t opaque_70[0x8];
    void *slider_78;           /* +0x78 value getter 0x14024ea40 */
    void *out_80;              /* +0x80 float out (second) */
    uint8_t opaque_88[8];
    void *sub_90;              /* +0x90 {+0x68,+0x6c,+0x70,+0x74 floats} */
    uint8_t opaque_98[8];
    void *label_a0;            /* +0xa0 set-text target ("%.2fm") */
    float field_a8;            /* +0xa8 (scaled by 0.02f twice, divided) */
};
struct c_ui_main_menu_load_game_view_296 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 slot+0x128 target (tail) */
    uint8_t opaque_60[0x8];
    void *container_68;        /* +0x68 relayout container (0x14024c770) */
    void *registry_70;         /* +0x70 dup-check registry (0x1401f0680) */
    uint8_t opaque_78[0x20];
    void *container_98;        /* +0x98 row creator host (0x140253c00) */
};
/* capsule_vertical virtual_296 0x1402446c0 (341 B): if float+0x10 != arg
   xmm2: stores +0x10, +0xb0 = arg*0.5f [0x140bb413c], tail-jmp 0x140244780
   (merged neighbour; pdc tail past jmp is 0x140244780+0x1408bce binary-search
   body, NOT own code - raw pd verified) */
struct c_ui_element_capsule_vertical_296 {
    uint8_t opaque_00[0x10];
    float value_10;            /* +0x10 */
    float value_14;            /* +0x14 */
    uint8_t opaque_18[0x48];
    void *slotbuf_60;          /* +0x60 ([+0x30] draw slot) */
    uint8_t opaque_68[0x48];
    float half_b0;             /* +0xb0 (= value*0.5f) */
};
/* properties audio_play_once virtual_296 0x1402ded20 (393 B): gated
   byte+0xa0==0 && byte[[this+0x98]+0x1e]!=0; OpenAL alGetSourcei/
   alSourceStop via fnptr chain at [this+0xa8], then 0x140289bb0; tail
   byte+0xa0 = byte[[this+0x98]+0x1e]. Zero string/format. */
struct c_ui_properties_audio_play_once_296 {
    uint8_t opaque_00[0x68];
    void *elem_68;            /* +0x68 (passed as r9 to 0x140289bb0) */
    void *elem_70;            /* +0x70 (float* deref, default 1.0f) */
    void *elem_78;            /* +0x78 (float* deref) */
    uint8_t opaque_80[0x18];
    void *elem_98;            /* +0x98 ([+0x1e] gate byte) */
    uint8_t gate_a0;           /* +0xa0 (latched gate) */
    uint8_t opaque_a1[7];
    void *sound_a8;            /* +0xa8 fnptr chain */
};
/* paint_box (color_picker) virtual_296 0x140706d30 (504 B): layout only -
   per-row pos writes over ptr array [this+0x88] (count dword+0x98, x step
   dword+0x94 % dword+0x90 ring idx), then totals into [this+0xa8]+0x10/+0x14
   and [this+0x10]/[this+0x14]; 0x1409d8570 helper. Zero string/format. */
struct c_ui_color_picker_paint_box_296 {
    uint8_t opaque_00[0x10];
    float pos_10;              /* +0x10 (accumulated) */
    float pos_14;              /* +0x14 (accumulated) */
    uint8_t opaque_18[0x40];
    void *elem_58;             /* +0x58 ([+0x100] read gated) */
    void *elem_60;             /* +0x60 (reserved area passed to 0x14024d2c0 via this+0x58) */
    uint8_t opaque_68[0x14];
    int32_t field_7c;          /* +0x7c ([elem+0x68] copy) */
    void *elem_80;             /* +0x80 (saved ptr) */
    void *array_88;            /* +0x88 ptr array base */
    uint32_t cap_90;           /* +0x90 (divisor in ring math) */
    uint32_t head_94;          /* +0x94 */
    int32_t count_98;          /* +0x98 */
    float step_9c;             /* +0x9c (x step addend: xmm1 = [+0xa0]+[+0x9c] per pdc) */
    float base_a0;             /* +0xa0 */
    uint8_t opaque_a4[4];
    void *totals_a8;           /* +0xa8 ([+0x10]/[+0x14] writes) */
};
/* virtual_304 slot+0x130 batch (session 2026-12-09 16:xx): scale propagation
   slot (NOT a picker - picker semantics from session 10 were for axis-row
   virtual_304 0x1406edad0 only). All five impls forward slot+0xf0(arg3 byte)
   over fixed elem fields; dims noted per struct. */
struct c_ui_vehicle_editor_workshop_view_304 {
    /* 0x14062bff0 (524 B): 15 elems +0xd8..+0x128 + 3 ring loops
       {buf+0x130,cap+0x138,head+0x13c,count+0x140} / {+0x148..+0x158} / {+0x160..+0x170} */
    uint8_t opaque_00[0xd0];
    void *elem_d0;             /* +0xd0 (first fwd in pdc order after +0x128) */
    void *elem_d8;             /* +0xd8 */
    /* +0xe0..+0x128 step 8 (8 more, see pdc order d8,e0,e8,f0,f8,100,108,110,118,120,128) */
    uint8_t opaque_e0[0x50];
    void *ring1_buf_130;       /* +0x130 */
    uint32_t ring1_cap_138;    /* +0x138 */
    int32_t ring1_head_13c;    /* +0x13c */
    int32_t ring1_count_140;   /* +0x140 */
    uint8_t opaque_144[4];
    void *ring2_buf_148;       /* +0x148 */
    uint32_t ring2_cap_150;    /* +0x150 */
    uint32_t ring2_head_154;   /* +0x154 */
    int32_t ring2_count_158;   /* +0x158 */
    uint8_t opaque_15c[4];
    void *ring3_buf_160;       /* +0x160 */
    uint32_t ring3_cap_168;    /* +0x168 */
    uint32_t ring3_head_16c;   /* +0x16c */
    int32_t ring3_count_170;   /* +0x170 */
};
struct c_ui_map_purchase_view_304 {
    /* 0x14069a7f0 (375 B): 14 elems +0x88..+0xf0 step 8; elem_88 factor
       zeroed when byte+0xf8==0 */
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 (gated) */
    /* +0x90..+0xf0 step 8 */
    uint8_t opaque_90[0x68];
    uint8_t gate_f8;           /* +0xf8 */
};
struct c_ui_mods_selector_304 {
    /* 0x1405ff790 (309 B) / env_mod_selector 0x1405f8dd0 (SAME size/shape):
       elems +0x110/+0x118, +0x178..+0x190, +0x120, +0x128 (shared 0x140251490),
       +0x130 gated byte+0x160, +0x158/+0x150 null-guarded */
    uint8_t opaque_00[0x110];
    void *elem_110;            /* +0x110 */
    void *elem_118;            /* +0x118 */
    void *elem_120;            /* +0x120 */
    void *elem_128;            /* +0x128 (shared scale 0x140251490) */
    void *elem_130;            /* +0x130 (gated) */
    uint8_t opaque_138[0x18];
    void *elem_150;            /* +0x150 (guarded) */
    void *elem_158;            /* +0x158 (guarded) */
    uint8_t gate_160;          /* +0x160 */
    uint8_t opaque_161[0x17];
    void *elem_178;            /* +0x178 */
    /* +0x180, +0x188, +0x190 step 8 */
    uint8_t opaque_180[0x18];
};
struct c_ui_button_keypad_input_304 {
    /* 0x140361840 (305 B): elems +0x88/+0x90, +0xa0/+0x98 (swap order),
       +0xa8, +0xb0/+0xc0 gated byte+0x100, +0xd0, +0xb8, +0xc8 tail */
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 (gated) */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 (gated) */
    void *elem_c8;             /* +0xc8 (tail) */
    uint8_t opaque_d0[8];
    void *elem_d0;             /* +0xd0 */
};
/* playlist_script_editor virtual_304 0x1406615f0 (307 B @afl): own 307 B is
   scale fwd on +0xe8/+0xf0 then shared 0x140251490 on +0x88..+0xe0 step 8;
   pdc tail past line 70 is the NEXT function (0x140251490 body merged) -
   raw pd + pdf bbsum error pinned. */
struct c_ui_playlist_script_editor_304 {
    uint8_t opaque_00[0x88];
    /* +0x88..+0xe0 step 8 (shared scale), +0xe8, +0xf0 (slot+0xf0) */
    void *elem_88;             /* +0x88 (first shared-scale elem) */
    uint8_t opaque_90[0x60];
    void *elem_f0;             /* +0xf0 (second slot+0xf0, after +0xe8) */
};
/* virtual_48 slot+0x30 batch (session 2026-12-09 16:xx): hit-test/search
   slot. Own bodies are <=71 B heads; pdc tails on the three editbox/symmetry
   impls are the SHARED generic body 0x1401dfe60 (slot+0x38 walk: reverse
   children ring {buf+0x30,cap+0x38,head+0x3c,count+0x40}, project 0x1401e03d0,
   recurse slot+0x30) reached by tail-jmp (raw pd verified). */
struct c_ui_element_editbox_adv_48 {
    uint8_t opaque_00[0x10];
    float width_10;            /* +0x10 (hit-test bound; adv also sub 0.02f) */
    float height_14;           /* +0x14 */
    uint8_t opaque_18[0x18];
    /* children ring +0x30 {buf,cap+0x38,head+0x3c,count+0x40} in fallback */
    uint8_t opaque_30[0x38];
    void *content_68;          /* +0x68 (adv returns this on hit; adv_text returns this) */
};
struct c_ui_element_dropdown_list_logic_48 {
    /* 0x14089f140 (161 B): generic find 0x1401dfd90 first; on miss with
       byte[[this+0x98]+0x81]!=0 projects via 0x1401e03d0 and recurses
       [this+0x98] slot+0x30; returns child ptr or 0 */
    uint8_t opaque_00[0x10];
    float pos_10;              /* +0x10 */
    float pos_14;              /* +0x14 */
    uint8_t opaque_18[0x80];
    void *child_98;            /* +0x98 ([+0x81] gate) */
};
/* slot+0x128 dispatcher chain (session 2026-12-09 16:3x): fcn.140661730 is
   the playlist-script-editor tab-switch refresh (910 B): gated on
   rcx+0xf8 != r8 (selected-tab live-object ptr), stores the new ptr, then
   fires slot+0x128(dl=1, r8=0) on [+0x88] and slot+0x128(dl=0) on
   +0x90..+0xe0 step 8, segmented syncs at +0xe8/+0xf0, lang18 ("n") on
   [+0x88]+0xa0 label string via 0x140246f00-family, template text via
   0x14025feb0 into [[+0x88]+0x88]+0x68. Callers pass r8=r14+0xb8748 (this+0xb8748
   embedded tab object) or r8=0 early-return. e8 callers: 0x14082a2c0 (slot
   helper, 11 sites into 824490/829550/virtual_96/virtual_72), 0x140829550
   (mission-editor 829550, case 33), 0x140824490 (13,529 B editor switch,
   case 63). The 144 "call [reg+0x128]" sites in the afl past-end bucket
   0x140661730..0x140662e40 are this fn + repetitions of the same 12-elem
   fire loop at wider offsets (gap has no afl entries before 0x140662e40).
   Cadence is therefore tab-switch/event, NOT per-step: vec3/rotation/
   slider-radar label rebuilds (session 16:24 finding 1) fire only on
   selection/value change through this gate. */
struct c_ui_playlist_script_editor_refresh {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 (slot+0x128 dl=1 on show, 0 on hide) */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 */
    void *elem_c8;             /* +0xc8 */
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 */
    void *elem_e0;             /* +0xe0 */
    void *segmented_e8;        /* +0xe8 (segmented sync 1, head+0x64/cap+0x60) */
    void *segmented_f0;        /* +0xf0 (segmented sync 2) */
    void *last_tab_f8;         /* +0xf8 (gate ptr: cmp r8,[rcx+0xf8] @0x140661755) */
};
/* slot+0x128 (virtual_296) remaining batch: layout/value syncs, plus the
   string-copy family (text_string 0x1402e0820 / multiline 0x1402e0b00 /
   selector 0x140935a80: copy src text [[this+0x88]+0x78] str+0xb8/len+0xc0
   into temp, then into [this+0x68] string UNCONDITIONALLY, free temp - no
   0x1409a1850 compare; event-gated like vec3 above). */
struct c_ui_properties_text_string_296 {
    uint8_t opaque_00[0x68];
    void *str_68;              /* +0x68 (target string {ptr,len}) */
    uint8_t opaque_70[0x18];
    void *src_88;              /* +0x88 (source holder; +0x78 subobj) */
};
struct c_ui_properties_text_string_multiline_296 {
    uint8_t opaque_00[0x68];
    void *str_68;              /* +0x68 */
    uint8_t opaque_70[0x18];
    void *src_88;              /* +0x88 (+0x68 subobj, str+0x58/len+0x60) */
};
struct c_ui_properties_selector_string_296 {
    uint8_t opaque_00[0x68];
    void *str_68;              /* +0x68 */
    uint8_t opaque_70[0x18];
    void *src_88;              /* +0x88 (segmented ring +0x60/+0x68/+0x6c/+0x94) */
    void *tail_90;             /* +0x90 (optional notify target, slot+0x128) */
    void *ctx_98;              /* +0x98 */
};
struct c_ui_properties_slider_hue_296 {
    uint8_t opaque_00[0x68];
    void *color_68;            /* +0x68 (colour dword out) */
    uint8_t opaque_6c[0x14];
    float hue_84;              /* +0x84 */
    float sat_88;              /* +0x88 */
    uint8_t opaque_8c[0x0c];
    void *slider_98;           /* +0x98 (value via 0x14024ea40) */
    void *target_a0;           /* +0xa0 (colour bytes +0x60..+0x63 compare-gated) */
    uint8_t opaque_a8[0x10];
    float sv_b8;               /* +0xb8 (divider float) */
    float bc_bc;               /* +0xbc */
};
struct c_ui_properties_dropdown_vec3_296 {
    /* 0x140934610 (148 B): segmented selected triple vs [this+0x68] cache;
       on change copy + tail-jmp via [[this+0x90] slot+0x128](ctx+0x98) if nonnull */
    uint8_t opaque_00[0x68];
    void *cache_68;            /* +0x68 (3-dword vec3 cache) */
    uint8_t opaque_70[0x18];
    void *src_88;              /* +0x88 (segmented ring +0xa0) */
    void *notify_90;           /* +0x90 (optional) */
    void *ctx_98;              /* +0x98 */
};
struct c_ui_vehicle_editor_paint_box_296 {
    uint8_t opaque_00[0x14];
    float height_14;           /* +0x14 (out: last computed row bottom) */
    uint8_t opaque_18[0x40];
    void *rows_58;             /* +0x58 (ptr ring header {buf+0x60}) */
    uint8_t opaque_60[0x0c];
    uint32_t head_6c;          /* +0x6c */
    uint32_t count_70;         /* +0x70 */
    uint8_t opaque_74[0x08];
    float step_7c;             /* +0x7c */
    float origin_80;           /* +0x80 */
    uint8_t opaque_84[0x04];
    void *totals_88;           /* +0x88 ({+0x10,+0x14} outs) */
    uint32_t count_or_90;      /* +0x90 */
    uint32_t total_94;         /* +0x94 */
    uint32_t total_98;         /* +0x98 */
};
struct c_ui_element_grid_container_296 {
    uint8_t opaque_00[0x14];
    float height_14;           /* +0x14 */
    uint8_t opaque_18[0x40];
    void *rows_58;             /* +0x58 */
    uint32_t cap_60;           /* +0x60 */
    uint32_t head_64;          /* +0x64 (pdc / dword+0x60) */
    uint32_t count_68;         /* +0x68 */
    uint8_t opaque_6c[0x08];
    float col_74;              /* +0x74 */
    float origin_78;           /* +0x78 */
    uint32_t stride_7c;        /* +0x7c */
};
struct c_ui_element_capsule_296 {
    /* 0x140243dd0 (305 B @afl): own body is the position-setter shape at
       0x140243dd0/e80 (ucomiss vs xmm2/xmm3 -> maxss + store + jmp shared
       quad-tail 0x140243e80 writes 3 quads into [[this+0x60]+0x30] record);
       pdc tail past the jmp is that tail + 0x1408bce20 binary-search body */
    uint8_t opaque_00[0x10];
    float pos_10;              /* +0x10 */
    float pos_14;              /* +0x14 */
    uint8_t opaque_18[0x48];
    void *quad_60;             /* +0x60 ([+0x30] quad record ptr) */
    uint8_t opaque_68[0x54];
    float half_bc;             /* +0xbc (pos*0.5f) */
    uint8_t gate_c4;           /* +0xc4 (scale byte gate at 0x140243e20) */
};
/* slot+0x130 (virtual_304) remaining batch: all scale propagation (slot+0xf0
   arg3 byte over fixed elems, some null-guarded optionals, tail-jmp on last).
   No strings. */
struct c_ui_main_menu_new_game_view_304 {
    uint8_t opaque_00[0x90];
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    uint8_t opaque_a0[0x50];
    void *elem_f0;             /* +0xf0 */
    void *elem_f8;             /* +0xf8 */
    void *elem_100;            /* +0x100 */
    void *elem_108;            /* +0x108 (guarded) */
    void *elem_110;            /* +0x110 */
    void *elem_118;            /* +0x118 (guarded) */
    void *elem_120;            /* +0x120 */
    void *elem_128;            /* +0x128 (guarded) */
};
struct c_ui_main_menu_multiplayer_view_304 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 (shared scale) */
    void *elem_90;             /* +0x90 (shared scale) */
    void *elem_98;             /* +0x98 (shared scale) */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 (factor: dword+0xc0==0 ? arg3 : 0) */
    void *elem_b8;             /* +0xb8 (tail-jmp, same factor gate) */
    uint32_t gate_c0;          /* +0xc0 */
};
struct c_ui_element_confirm_cancel_dialog_304 {
    uint8_t opaque_00[0xa8];
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 */
    void *elem_c8;             /* +0xc8 */
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 (guarded) */
};
struct c_ui_element_set_group_dialog_304 {
    /* 0x140625f30 (223 B): same 7-elem shape as confirm twin (elems
       +0xa8..+0xd8, last tail-jmp @0x140626008) */
    uint8_t opaque_00[0xa8];
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 */
    void *elem_c8;             /* +0xc8 */
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 (guarded) */
};
struct c_ui_vehicle_editor_workshop_chooser_view_304 {
    /* 0x1406297b0 (235 B): same confirm/set-group 7-elem shape */
    uint8_t opaque_00[0xa8];
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 */
    void *elem_c8;             /* +0xc8 */
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 (guarded) */
};
struct c_ui_mission_editor_workshop_view_304 {
    /* 0x1406673a0 (241 B): slot+0xf0 x8 over elems incl. +0xa8.. tail-jmp */
    uint8_t opaque_00[0xa8];
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 */
    void *elem_c8;             /* +0xc8 */
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 */
};
struct c_ui_vehicle_editor_logic_node_list_entry_304 {
    uint8_t opaque_00[0xa8];
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 */
    void *elem_c8;             /* +0xc8 */
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 */
};
struct c_ui_vehicle_editor_microprocessor_workshop_view_304 {
    uint8_t opaque_00[0xa8];
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 */
    void *elem_c8;             /* +0xc8 */
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 */
};
/* slot+0x108 (virtual_264) batch: owner-event handlers. Dropdown/selector
   counter-gates fire slot+0x128 on hide/show children (byte+0x81 tip gate,
   counter dword+0x94 vs max dword+0x90) - event-driven, not per-step. */
struct c_ui_element_dropdown_logic_264 {
    uint8_t opaque_00[0x64];
    uint32_t c64;              /* +0x64 */
    uint8_t opaque_68[0x20];
    void *elem_88;             /* +0x88 (slot+0xf0 target, byte+0x6c cleared) */
    void *sub_90;              /* +0x90 (ring {buf+0x58,cap+0x60,head+0x64,count+0x68}) */
    void *dropdown_98;         /* +0x98 ([+0x81] gate byte, [+0x90] ring) */
    uint8_t opaque_a0[0x30];
    uint32_t sel_d0;           /* +0xd0 (selected index) */
};
struct c_ui_element_selector_enum_264 {
    uint8_t opaque_00[0x90];
    uint32_t max_90;           /* +0x90 */
    uint32_t count_94;         /* +0x94 */
    uint32_t sel_98;           /* +0x98 */
    uint8_t flag_a0;           /* +0xa0 */
    uint8_t opaque_a1[0x07];
    void *elem_a8;             /* +0xa8 (slot+0x128 on count change) */
    void *elem_b0;             /* +0xb0 (tail slot+0x128) */
};
struct c_ui_mods_selector_264 {
    /* 0x1405ff5e0 (423 B twin of env 0x1405f8c20): empty-filter set-text
       ("") via 0x140250a30 on [this+0x100] when owner matches, state
       dword+0x120 0/2 -> [this+0x100] relays + refresh 0x140255830-family */
    uint8_t opaque_00[0xa0];
    void *owner_a0;            /* +0xa0 (stored arg3) */
    uint8_t opaque_a8[0x68];
    void *elem_110;            /* +0x110 */
    void *elem_118;            /* +0x118 */
    uint32_t state_120;        /* +0x120 */
    uint32_t prev_124;         /* +0x124 */
};
struct c_ui_env_mod_selector_264 {
    uint8_t opaque_00[0xa0];
    void *owner_a0;            /* +0xa0 */
    uint8_t opaque_a8[0x68];
    void *elem_110;            /* +0x110 */
    void *elem_118;            /* +0x118 */
    uint32_t state_120;        /* +0x120 */
    uint32_t prev_124;         /* +0x124 */
};
struct c_ui_element_file_grid_264 {
    /* 0x140253f20: same owner-match empty-filter shape (elem +0x100 set-text,
       state dword+0x120) */
    uint8_t opaque_00[0xa0];
    void *owner_a0;            /* +0xa0 */
    uint8_t opaque_a8[0x58];
    void *elem_100;            /* +0x100 */
    void *elem_110;            /* +0x110 (owner compare) */
    void *elem_118;            /* +0x118 */
    uint32_t state_120;        /* +0x120 */
    uint32_t prev_124;         /* +0x124 */
};
struct c_ui_component_chooser_panel_264 {
    uint8_t opaque_00[0x50];
    void *parent_50;           /* +0x50 (optional slot+0x108 forward) */
    uint8_t opaque_58[0x28];
    void *c80_owner;           /* +0x80 (owner compare -> mode 0 store) */
    void *c88_owner;           /* +0x88 (-> mode 1) */
    void *c90_owner;           /* +0x90 (-> mode 2) */
    void *c98_owner;           /* +0x98 (-> mode 3) */
    uint8_t opaque_a0[0x10];
    void *chooser_b0;          /* +0xb0 ({+0x58 mode,+0x5c prev}) */
};
/* slot+0x110 (virtual_272) batch: position setters. Compare-gated ucomiss
   on floats +0x10/+0x14 vs xmm2/xmm3 (NaN-safe jp path taken), then forward
   slot+0x110 to children + write child pos floats. Zero strings. */
struct c_ui_help_popup_272 {
    uint8_t opaque_00[0x10];
    float pos_10;              /* +0x10 */
    float pos_14;              /* +0x14 */
    uint8_t opaque_18[0xd8];
    void *elem_f0;             /* +0xf0 */
    void *elem_f8;             /* +0xf8 (pdc tail fwd) */
    void *elem_100;            /* +0x100 */
    void *elem_108;            /* +0x108 */
    uint8_t opaque_110[0x04];
    float size_114;            /* +0x114 */
    float pad_118;             /* +0x118 */
};
struct c_ui_element_text_icon_272 {
    uint8_t opaque_00[0x10];
    float pos_10;              /* +0x10 */
    float pos_14;              /* +0x14 */
    uint8_t opaque_18[0x40];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    uint8_t opaque_70[0x38];
    float scale_a8;            /* +0xa8 */
    uint8_t opaque_ac[0x04];
    void *inner_b0;            /* +0xb0 */
};
struct c_ui_element_env_mod_selector_text_272 {
    uint8_t opaque_00[0x10];
    float pos_10;              /* +0x10 */
    float pos_14;              /* +0x14 */
    uint8_t opaque_18[0x40];
    void *elem_58;             /* +0x58 (also rcx+0x58 embedded child rect) */
    uint8_t opaque_60[0x08];
    uint32_t icon_68;          /* +0x68 */
    uint8_t opaque_6c[0x10];
    uint8_t flag_7c;           /* +0x7c */
    uint8_t opaque_7d[0x03];
    uint8_t opaque_80[0x14];
    float f70_94;              /* +0x94 (see pdc body: +0x70/+0x74/+0x78/+0x94 reads) */
    uint8_t opaque_98[0x18];
    uint32_t flag_b0;          /* +0xb0 */
    uint8_t flag_b4;           /* +0xb4 */
};
struct c_ui_element_scroll_container_272 {
    uint8_t opaque_00[0x10];
    float pos_10;              /* +0x10 */
    float pos_14;              /* +0x14 */
    uint8_t opaque_18[0x68];
    void *elem_80;             /* +0x80 */
    uint8_t opaque_88[0x18];
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
};
struct c_ui_element_percent_bar_272 {
    uint8_t opaque_00[0x10];
    float pos_10;              /* +0x10 */
    float pos_14;              /* +0x14 */
    uint8_t opaque_18[0x40];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 (guarded) */
};
struct c_ui_element_rounded_rectangle_272 {
    uint8_t opaque_00[0x10];
    float pos_10;              /* +0x10 */
    float pos_14;              /* +0x14 */
    uint8_t opaque_18[0x48];
    void *elem_60;             /* +0x60 */
    uint8_t opaque_68[0x48];
    float min_b0;              /* +0xb0 */
};
/* slot+0x10 (virtual_16) batch: cleanup/dtor helpers (generic 0x1401df7a0 +
   ctx+0x188/+0x190 self-clear + texture frees via 0x1408d7ef0 at
   [arg2+8]+0x120 for map_sun_moon/capsule, ring frees for editbox_adv_text). */
struct c_ui_element_map_sun_moon_16 {
    uint8_t opaque_00[0x60];
    void *tex_60;              /* +0x60 */
    void *tex_68;              /* +0x68 */
    uint8_t opaque_70[0x38];
    void *tex_a8;              /* +0xa8 */
    void *tex_b0;             /* +0xb0 */
    uint8_t opaque_b8[0x38];
    void *tex_f0;              /* +0xf0 */
    void *tex_f8;              /* +0xf8 */
    uint8_t opaque_100[0x38];
    void *tex_138;             /* +0x138 */
    void *tex_140;             /* +0x140 */
    uint8_t opaque_148[0x38];
    void *tex_180;             /* +0x180 */
    void *tex_188;             /* +0x188 */
};
struct c_ui_element_editbox_adv_text_16 {
    uint8_t opaque_00[0xe8];
    void *ring_buf_e8;         /* +0xe8 */
    uint32_t cap_f0;           /* +0xf0 */
    uint32_t head_f4;          /* +0xf4 */
    uint32_t count_f8;         /* +0xf8 */
    uint8_t opaque_fc[0x64];
    void *ptr_160;             /* +0x160 */
    void *ptr_168;             /* +0x168 */
};
struct c_ui_symbol_editor_16 {
    uint8_t opaque_00[0x78];
    void *ptr_78;              /* +0x78 */
    void *ptr_80;             /* +0x80 */
};
struct c_ui_element_capsule_16 {
    uint8_t opaque_00[0x60];
    void *tex_60;              /* +0x60 */
    void *tex_68;             /* +0x68 */
};
/* 16:35 batch (slot128 cadence + remaining slot sweep): dispatcher objects,
   properties flag/slider 296s, ring-find 264s, guarded position/cleanup
   setters, editbox/symbol carets, button press/focus handlers. */
struct c_ui_vehicle_editor_paint_selector_state_128 {
    uint8_t opaque_00[0x68];
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 (special bp/el gate in 66b900 head) */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 */
    void *elem_c8;             /* +0xc8 */
    void *selected_d0;         /* +0xd0 */
    void *elem_d8;             /* +0xd8 */
    void *elem_e0;             /* +0xe0 */
    void *elem_e8;             /* +0xe8 */
    void *elem_f0;             /* +0xf0 */
    void *elem_f8;             /* +0xf8 */
    void *elem_100;            /* +0x100 */
    void *elem_108;            /* +0x108 */
    void *elem_110;            /* +0x110 */
    void *elem_118;            /* +0x118 */
    void *elem_120;            /* +0x120 */
    void *elem_128;            /* +0x128 */
    void *elem_130;            /* +0x130 */
    void *elem_138;            /* +0x138 */
    void *elem_140;            /* +0x140 */
    void *elem_148;            /* +0x148 */
    uint32_t mode_150;         /* +0x150 (143? no: arg3 stored by 66b900) */
};
struct c_ui_properties_element_flag128_296 {
    uint8_t opaque_00[0x60];
    void *ring_buf_60;         /* +0x60 */
    uint32_t cap_68;           /* +0x68 */
    uint32_t head_6c;          /* +0x6c */
    uint32_t count_70;         /* +0x70 */
    uint32_t pad_74[3];
    void *gate_80;             /* +0x80 (byte+0x68/cap reads garbled; see pdc) */
    uint8_t opaque_88[4];
    void *masks_90;            /* +0x90 {q0@+0,q1@+8} */
};
struct c_ui_properties_element_slider_f32_296 {
    uint8_t opaque_00[0x68];
    void *value_68;            /* +0x68 {_str ptr, len+8, ...} */
    uint8_t opaque_70[0x20];
    float scale_90;            /* +0x90 */
    uint32_t pad_94[2];
    float limit_9c;            /* +0x9c */
    uint8_t opaque_a0[8];
    void *slider_a8;           /* +0xa8 */
};
struct c_ui_properties_element_slider_296 {
    uint8_t opaque_00[0x68];
    void *value_68;            /* +0x68 float* */
    uint8_t opaque_70[0x20];
    float scale_90;            /* +0x90 */
    uint32_t pad_94[2];
    float limit_9c;            /* +0x9c */
    uint8_t opaque_a0[8];
    void *slider_a8;           /* +0xa8 */
};
struct c_ui_element_point_button_296 {
    uint8_t opaque_00[0x80];
    uint8_t scale_80;          /* +0x80 */
    uint8_t opaque_81[0x1f];
    uint8_t state_a0;          /* +0xa0 */
    uint32_t pad_a4;           /* +0xa4 (pressed dword) */
};
struct c_ui_element_rectangle_button_toggle_296 {
    uint8_t opaque_00[0x74];
    uint8_t scale_74;          /* +0x74 */
    uint8_t opaque_75[0x1b];
    uint8_t state_90;          /* +0x90 */
    uint32_t pressed_94;       /* +0x94 */
};
struct c_ui_element_list_container_horizontal_296 {
    uint8_t opaque_00[0x58];
    void *buf_58;              /* +0x58 */
    uint32_t cap_60;           /* +0x60 */
    uint32_t head_64;          /* +0x64 */
    uint32_t count_68;         /* +0x68 */
    uint8_t opaque_6c[4];
    float stride_70;           /* +0x70 */
    float acc_78;              /* +0x78 (unused this fn?) */
};
struct c_ui_element_list_container_264 {
    uint8_t opaque_00[0x58];
    void *buf_58;              /* +0x58 */
    uint32_t cap_60;           /* +0x60 */
    uint32_t head_64;           /* +0x64 */
    uint32_t count_68;         /* +0x68 */
    uint8_t opaque_6c[4];
    void *sel_70;              /* +0x70 (playlist sel; 0x80 for env playlist container) */
};
struct c_ui_element_map_research_view_304 {
    uint8_t opaque_00[0xa8];
    void *e_a8; void *e_b0; void *e_b8; void *e_c0;
    void *e_c8; void *e_d0; void *e_d8; /* +0xa8..+0xd8 (7, tail-jmp last) */
};
struct c_ui_element_new_group_dialog_304 {
    uint8_t opaque_00[0x88];
    void *e_88; void *e_90; void *e_98; void *e_a0;
    void *e_a8; void *e_b0; void *e_b8; /* +0x88..+0xb8 (7, tail-jmp last) */
};
struct c_ui_playlist_script_editor_script_tab_304 {
    uint8_t opaque_00[0x88];
    void *e_88; void *e_90; void *e_98; void *e_a0;
    void *e_a8; void *e_b0; void *e_b8; /* assumed 7-elem; see pdc */
};
struct c_ui_mission_editor_load_vehicle_view_304 {
    uint8_t opaque_00[0x88];
    void *e_88; uint8_t opaque_90[8];
    void *e_98; uint8_t opaque_a0[8];
    void *e_a8; uint8_t opaque_b0[8];
    void *e_b8; /* +0x88/+0x98/+0xa8/+0xb8 slot+0xf0; +0x90/+0xa0/+0xa8 via 0x140251490 shared */
};
struct c_ui_element_rectangle_button_toggle_272 {
    uint8_t opaque_00[0x10];
    float pos_10; float pos_14;
    uint8_t opaque_18[0x40];
    void *elem_58; void *elem_60; /* +0x58/+0x60 (both null-guarded) */
};
struct c_ui_driving_controls_272 {
    uint8_t opaque_00[0x10];
    float pos_10; float pos_14;
    uint8_t opaque_18[0x60];
    void *elem_78;             /* +0x78 (unconditional forward) */
    void *elem_80;             /* +0x80 (pos-0.04/0.1 offsets) */
};
struct c_ui_element_icon_272 {
    uint8_t opaque_00[0x10];
    float pos_10; float pos_14;
    uint8_t opaque_18[0x40];
    void *elem_58;             /* +0x58 */
    uint8_t opaque_60[0x38];
    float derived_98;          /* +0x98 ((x - x*0.4)*0.5) */
};
struct c_ui_element_capsule_vertical_272 {
    uint8_t opaque_00[0x88];
    uint8_t scale_88;          /* +0x88 slot+0x128/0x130 forwarder (see pdc) */
};
struct c_ui_element_editbox_adv_text_272 {
    uint8_t opaque_00[0x60];
    void *content_60;          /* +0x60 (forward target) */
};
struct c_ui_element_capsule_272 {
    uint8_t opaque_00[0x10];
    float pos_10; float pos_14;
    uint8_t opaque_18[0x48];
    void *quad_60;             /* +0x60 {+0x30 record} */
};
struct c_ui_element_env_mod_selector_text_16 {
    uint8_t opaque_00[0xa8];
    void *tex_a8;              /* +0xa8 */
};
struct c_ui_element_progress_bar_16 {
    uint8_t opaque_00[0x60];
    void *tex_60;              /* +0x60 */
};
struct c_ui_element_image_16 {
    uint8_t opaque_00[0x60];
    void *tex_60;              /* +0x60 */
};
struct c_ui_element_grid_16 {
    uint8_t opaque_00[0x68];
    void *tex_68;              /* +0x68 */
};
struct c_ui_element_editbox_adv_text_192 {
    uint8_t opaque_00[0x10];
    float w_10; float h_14;
    uint8_t opaque_18[0x1b0];
    float scroll_1c8;
    uint32_t pad_1cc;
    float caret_x_1d0; float caret_y_1d4; /* +0x1d0/+0x1d4 */
    uint8_t dirty_1d8;         /* +0x1d8 */
    uint8_t dirty_1d9;         /* +0x1d9 */
    uint8_t opaque_1da[2];
    uint32_t caret_1dc;        /* +0x1dc */
    uint32_t caret_1e0;        /* +0x1e0 */
    float caret_f_1e4;
    uint32_t cap_1e8;          /* +0x1e8 (clamped 0x3c in pulse) */
};
struct c_ui_element_editbox_content_192 {
    uint8_t opaque_00[0x4c];
    float scroll_x_4c; float scroll_y_50;
    uint8_t opaque_54[0x14];
    uint8_t gate_68;           /* +0x68 */
    uint8_t opaque_69[5];
    uint8_t press_1e;          /* +0x1e */
    uint8_t opaque_711[8];
    float zoom_a8;             /* +0xa8 (adv twin; content uses +0x68) */
    uint8_t opaque_b0[0x68];
    void *content_118;         /* +0x118 */
};
struct c_ui_symbol_editor_192 {
    uint8_t opaque_00[0x80];
    void *content_80;          /* +0x80 (this+0x68 base in pdc advance twin) */
};
struct c_ui_element_editbox_content_104 {
    uint8_t opaque_00[0x64];
    uint32_t pending_64;       /* +0x64 */
    uint8_t gate_68;           /* +0x68 */
    uint8_t opaque_69[0x6f];
    uint32_t saved_d8;         /* +0xd8 */
};
struct c_ui_element_scrollbar_144 {
    uint8_t opaque_00[0x60];
    uint32_t id_60; uint32_t id_64; uint32_t ang_68; uint32_t ang_6c;
};
struct c_ui_element_editbox_adv_text_144 {
    uint8_t opaque_00[0x1d8];
    uint8_t dirty_1d8;         /* +0x1d8 */
};

/* editbox_content virtual_160 (0x14024f400, 727 B, vtable slot+0xa0):
   keyboard handler - modifiers via 0x14008f430 codes 0x155/0x159/0x157/
   0x15b on [frame+0xda0], then key dispatch on arg code (0x3d enter,
   0x5e, 0x18/0x19, 0x2d, 0x16) gated press==1; text at +0xb8
   (ptr+0x00/len+0x08), cursor +0x44, anchor +0x30, dirty +0x41/+0x58. */
struct c_ui_element_editbox_content_160 {
    uint8_t opaque_00[0x30];
    int32_t cursor_30;         /* +0x30 */
    uint8_t opaque_34[4];
    uint8_t dirty_38;          /* +0x38 */
    uint8_t opaque_39[2];
    uint8_t flag_41;           /* +0x41 (dirty latch) */
    uint8_t opaque_42[2];
    int32_t cursor_44;         /* +0x44 */
    uint8_t opaque_48[0x10];
    uint8_t flag_58;           /* +0x58 */
    uint8_t opaque_59[0x5f];
    void *text_buf_b8;         /* +0xb8 */
    int32_t text_len_c0;       /* +0xc0 */
};
/* editbox_content virtual_224 (0x14024fc20, 2506 B, vtable slot+0xe0):
   multi-line text rebuild - source via 0x1401e8060/0x1401eb2d0 modes
   (gated bytes +0x100/+0x101), per-word switch building "<0>"/"<1>"/
   "<2>"/"<3>" (0x140b1a20c..0x140b1a31c) segments, tail 0x1401ba790
   relayout + 0x1408d50b0. Event-shaped (paste/undo), not per-step. */
struct c_ui_element_editbox_content_224 {
    uint8_t opaque_00[0x100];
    uint8_t mode_100;          /* +0x100 */
    uint8_t mode_101;          /* +0x101 */
};
/* editbox_content virtual_184 (0x1401e1e80, 698 B, vtable slot+0xb8):
   cursor-move handler - keys B(0x42)/C(0x43)/?(0x3f) gated press==1
   on r9d; tail calls own slot+0xe0 (224) with r8=this+0xb8. */
struct c_ui_element_editbox_content_184 {
    uint8_t opaque_00[0x30];
    int32_t anchor_30;         /* +0x30 */
    uint8_t opaque_34[4];
    uint8_t caret_f_38;        /* +0x38 */
    uint8_t opaque_39[2];
    uint8_t flag_41;           /* +0x41 */
    uint8_t opaque_42[8];
    int32_t caret_44;          /* +0x44 */
    uint8_t opaque_48[0x10];
    uint8_t flag_58;           /* +0x58 */
    uint8_t opaque_59[0x5f];
    void *text_buf_b8;         /* +0xb8 */
    int32_t text_len_c0;       /* +0xc0 */
};
/* editbox_adv_text virtual_160 (0x140260c80, 1115 B, vtable slot+0xa0):
   keyboard handler - modifiers 0x155/0x159/0x157/0x15b, keys
   0x2b/0x18/0x2d; paste via 0x1401c3190 + per-char 0x140261dc0,
   sync 0x1402618e0 + caret metric 0x14025e670. Text +0x58. */
struct c_ui_element_editbox_adv_text_160 {
    uint8_t opaque_00[0x58];
    void *text_buf_58;         /* +0x58 */
    uint8_t opaque_60[8];
    int32_t len_68;            /* +0x68 */
    uint8_t opaque_6c[0x15c];
    float caret1_1c8; float dword_1cc; float caret_x_1d0; float caret_y_1d4;
    uint8_t dirty_1d8; uint8_t dirty_1d9;
    uint8_t opaque_1da[2];
    uint32_t caret_1dc;        /* +0x1dc */
    uint32_t caret_1e0;        /* +0x1e0 */
    float caret_f_1e4;
    int32_t cap_1e8;           /* +0x1e8 */
    uint8_t dirty_1ee;         /* +0x1ee */
    uint8_t opaque_1ef;
    uint8_t flag_1f0;          /* +0x1f0 (focus gate) */
};
/* tab_button_group virtual_200/208 (0x14025a9a0/0x14025ab50, 427 B each,
   vtable slots +0xc8/+0xd0): nav axis steppers (+/-1) - ring scan
   {buf+0x58,cap+0x60,head+0x64,count+0x68} for byte [row+0x78]!=0,
   renumber selected row byte+0x78, on change [arg2+0x188] slot call. */
struct c_ui_element_tab_button_group_nav {
    uint8_t opaque_00[0x58];
    void *rows_buf_58;         /* +0x58 */
    int32_t rows_cap_60;       /* +0x60 */
    int32_t rows_head_64;      /* +0x64 */
    int32_t rows_count_68;     /* +0x68 */
};
/* scroll_container virtual_256 (0x14024c860, 356 B, vtable slot+0x100):
   ring-find arg3 in {buf+0x58,cap+0x60,head+0x64,count+0x68} ->
   [this+0x88]=arg3, gated caret projection via 0x1401e03d0. */
struct c_ui_element_scroll_container_256 {
    uint8_t opaque_00[0x58];
    void *rows_buf_58;         /* +0x58 */
    int32_t rows_cap_60;       /* +0x60 */
    int32_t rows_head_64;      /* +0x64 */
    int32_t rows_count_68;     /* +0x68 */
    uint8_t opaque_6c[0x1c];
    void *sel_88;              /* +0x88 */
};
/* mission_tooltip virtual_40 (0x1402486c0, 216 B, vtable slot+0x28):
   scissor-pair draw - gate byte+0xa1, glDisable 0xc11, generic draw
   0x1401df950, glScissor restore (same shape as draw 0x1402485e0). */
struct c_ui_element_mission_tooltip_40 {
    uint8_t opaque_00[0xa1];
    uint8_t gate_a1;           /* +0xa1 */
};
/* dropdown list_box virtual_40 (0x1408e0610, 305 B, vtable slot+0x28):
   scissor-ring reset + generic draw 0x1401df950 + dispatch draw
   0x1401dfb20 + temp cleanup (0x140242a30/0x140242b00 restorers). */
struct c_ui_element_dropdown_listbox_40 {
    uint8_t opaque_00[8];
};
/* properties flag/selector syncs (virtual_296): ring idx byte from
   [[this+0x90]+0x60 ring] -> value at [this+0x68]; notify via
   [[this+0x90] slot+0x128] when nonnull. See SYMBOLS-C 16:35 lines. */
struct c_ui_properties_element_flag_296 {
    uint8_t opaque_00[0x68];
    void *value_68;            /* +0x68 (value ptr) */
    uint8_t opaque_70[0x20];
    void *notify_90;           /* +0x90 (slot+0x128 target, guarded) */
};
/* vehicle-editor state slot+0x138 dispatch context (0x1407d3570 pulse head):
   [editor+0x8a8] = vehicle/mission editor interface object (built by
   0x14062d8d0/0x14066a050); iface+0xa0 = load-microprocessor view child
   (slot+0x138 = 0x1406325f0), iface+0xa8 = sibling container. Pulse calls
   slot+0x138 unconditionally on iface+0xa0 at 0x1407d36a2. */
struct c_ui_vehicle_editor_dispatch_ctx {
    uint8_t opaque_00[0x8a8];
    void *iface_8a8;           /* +0x8a8 editor interface object */
};
/* editor interface children (vehicle iface 0x14062d8d0 build):
   +0xa0 = load view (ctor 0x140620be0 shared, pushed to children ring
   +0x30 and stored at +0xa0); +0xa8 = sibling panel. */
struct c_ui_vehicle_editor_iface_children {
    uint8_t opaque_00[0xa0];
    void *load_view_a0;        /* +0xa0 slot+0x138 enumeration target */
    void *panel_a8;            /* +0xa8 */
};
/* mission-editor state exit slot+0x18 dispatch context (0x14081fa70):
   [state+0xb8bc8] = interface object; iface+0x108 = load view child
   (slot+0x138 = 0x140621580 enumeration). Exit clears [r9+0xeed8] and
   [state+0xb92a0/a8/aa] after the refresh. See SYMBOLS-C 0x14081fa70. */
struct c_game_state_mission_editor_dispatch_ctx {
    uint8_t opaque_00[0xb8bc8];
    void *iface_b8bc8;         /* +0xb8bc8 editor interface object */
};
/* mission interface children (+0x108 load view): [[iface+0x108]+0x90/+0x98]
   sub-objects fed to refresh 0x140254620 before slot+0x138. */
struct c_ui_mission_editor_iface_children {
    uint8_t opaque_00[0x108];
    void *load_view_108;       /* +0x108 slot+0x138 enumeration target */
};
/* virtual_8 build heads sampled 2026-12-09 (build73): distinguishing
   child fields only; builds are one-shot slot+8 construction. */
struct c_ui_vehicle_editor_settings_box_symmetry_toolshelf_build {
    uint8_t opaque_00[0x60];
    void *child_60;            /* +0x60 */
    void *child_68;            /* +0x68 */
    uint8_t opaque_70[0x28];
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 (slider-style child) */
    uint8_t opaque_b0[8];
    void *elem_b8;             /* +0xb8 last created child */
};
struct c_ui_element_mission_tooltip_content_build {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
};
struct c_ui_main_menu_multiplayer_tab_join_server_list_entry_build {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    uint8_t opaque_a8[8];
    void *elem_b0;             /* +0xb0 */
};
struct c_ui_element_inventory_slot_build {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 first child */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 */
    void *elem_c8;             /* +0xc8 */
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 */
};
struct c_ui_color_picker_build {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    uint8_t opaque_b0[0x18];
    void *elem_c8;             /* +0xc8 */
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 */
    void *elem_e0;             /* +0xe0 */
};
struct c_ui_map_research_view_build {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
};
struct c_ui_network_debug_build {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    uint8_t opaque_88[0x10];
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
};
struct c_ui_element_map_context_menu_build {
    uint8_t opaque_00[0x98];
    void *rows_buf_98;         /* +0x98 rows ring buffer */
    int32_t rows_cap_a0;       /* +0xa0 */
    int32_t rows_head_a4;      /* +0xa4 */
    int32_t rows_count_a8;     /* +0xa8 */
    uint8_t opaque_ac[0x10];
    float fade_bc;             /* +0xbc colour factor src */
    int32_t field_c0;          /* +0xc0 */
    int32_t field_c8;          /* +0xc8 */
    int32_t field_d0;          /* +0xd0 */
};
struct c_ui_mods_selector_build {
    uint8_t opaque_00[0x110];
    void *elem_110;            /* +0x110 */
    void *elem_118;            /* +0x118 */
    void *elem_120;            /* +0x120 */
    void *elem_128;            /* +0x128 */
    void *elem_130;            /* +0x130 */
    void *elem_138;            /* +0x138 */
    uint8_t opaque_140[0x38];
    void *elem_178;            /* +0x178 */
    void *elem_180;            /* +0x180 */
    void *elem_188;            /* +0x188 */
    void *elem_190;            /* +0x190 */
};
struct c_ui_env_mod_selector_build {
    uint8_t opaque_00[0x110];
    void *elem_110;            /* +0x110 */
    void *elem_118;            /* +0x118 */
    void *elem_120;            /* +0x120 */
    void *elem_128;            /* +0x128 */
    void *elem_130;            /* +0x130 */
    void *elem_138;            /* +0x138 */
    uint8_t opaque_140[0x38];
    void *elem_178;            /* +0x178 */
    void *elem_180;            /* +0x180 */
    void *elem_188;            /* +0x188 */
    void *elem_190;            /* +0x190 */
};
struct c_ui_mission_editor_location_selector_build {
    uint8_t opaque_00[0x60];
    void *child_60;            /* +0x60 */
    uint8_t opaque_68[4];
    int32_t field_6c;          /* +0x6c */
    void *elem_70;             /* +0x70 */
    uint8_t opaque_78[0x10];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    uint8_t opaque_98[4];
    int32_t field_9c;          /* +0x9c */
    uint8_t opaque_a0[0x10];
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 */
    void *elem_c8;             /* +0xc8 */
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 */
    void *elem_e0;             /* +0xe0 */
    void *elem_e8;             /* +0xe8 */
};
struct c_ui_element_dropdown_list_int_build {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
    uint8_t opaque_90[8];
    void *elem_98;             /* +0x98 */
};
/* virtual_8 build heads sampled 2026-12-09 (build74): key-row builds extend
   c_ui_key_row_common (+0x58 entry, +0x60 name, +0x68 axis flag, +0x6c capture,
   +0x70 outline, +0x78/+0x7c pulse); only distinguishing elems listed. */
struct c_ui_key_action_row_build {
    uint8_t opaque_00[0x60];
    void *name_60;             /* +0x60 name label */
    uint8_t opaque_68[8];
    void *outline_70;          /* +0x70 outline (stored last in build) */
    uint8_t opaque_78[8];
    void *slot_a_text_80;      /* +0x80 slot-A text elem */
    void *bg_a_88;             /* +0x88 slot-A bg elem */
    void *cross_a_90;          /* +0x90 slot-A cross/unbind button ("action_cross") */
    void *slot_b_text_98;      /* +0x98 slot-B text (gated byte[entry+0x53]) */
    void *bg_b_a0;             /* +0xa0 slot-B bg elem */
    void *cross_b_a8;          /* +0xa8 slot-B cross button */
};
struct c_ui_key_action_axis_row_build {
    uint8_t opaque_00[0x60];
    void *name_60;             /* +0x60 name label */
    uint8_t opaque_68[8];
    void *elem_70;             /* +0x70 outline elem */
    uint8_t opaque_78[8];
    void *elem_80;             /* +0x80 (axis value sub-elem host, +0xa8/+0xb0 fields) */
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 (bar offset write target) */
    void *elem_98;             /* +0x98 (slot-B-axis text host [+0xd8/+0xe0]) */
    uint8_t opaque_a0[8];
    void *elem_a8;             /* +0xa8 (read as [r14+0xa0] host in build; see build74 axis pdc) */
};
struct c_ui_element_file_grid_build {
    uint8_t opaque_00[0x70];
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    uint8_t opaque_80[0x68];
    void *elem_e8;             /* +0xe8 */
    void *elem_f0;             /* +0xf0 */
    void *elem_f8;             /* +0xf8 */
    void *elem_100;            /* +0x100 */
    uint8_t opaque_108[8];
    void *elem_110;            /* +0x110 scrollbar host (+0x14) */
    void *elem_118;            /* +0x118 */
};
struct c_ui_properties_slider_radar_build {
    uint8_t opaque_00[0x70];
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 slider */
    uint8_t opaque_80[8];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 range sub-object host */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 value label */
};
struct c_ui_mission_editor_load_vehicle_view_build {
    uint8_t opaque_00[0x98];
    void *container_98;        /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *registry_c0;         /* +0xc0 dup-check registry */
};

/* Remove-group dialog build head (0x140626b90; ecx-imm allocs
   0xc8/0xc8/0x100, 6x child pushes 0x1408f4750, 2x label ctor). */
struct c_ui_element_remove_group_dialog_build {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
    void *elem_c0;             /* +0xc0 */
    uint8_t opaque_c8[8];
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 */
    void *elem_e0;             /* +0xe0 */
    void *elem_e8;             /* +0xe8 */
};

/* Location-thumbnail build head (0x140649390; ecx-imm 0x60/0x2b0 -
   the 0x2b0 is the largest single build alloc in the sampled tier). */
struct c_ui_location_thumbnail_build {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
};

/* File-list-entry build head (0x140256410). */
struct c_ui_element_file_list_entry_build {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
};

/* Language-option build head (0x1406f8bd0; 8 op-new, wrapper pushes). */
struct c_ui_language_option_build {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
};

/* Save-new-file dialog build head (0x140629fd0). */
struct c_ui_element_save_new_file_dialog_build {
    uint8_t opaque_00[0x80];
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
};

/* Emote-wheel build head (0x140258c60; 9-case lang-name switch,
   tail loop over [this+0x230] used-count). */
struct c_ui_emote_wheel_build {
    uint8_t opaque_00[0xa0];
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 (read as child array base in tail) */
    uint8_t opaque_b0[0x60];
    void *elem_110;            /* +0x110 */
    int32_t field_118;         /* +0x118 capacity/count used by tail loop */
    uint8_t opaque_11c[0x1c];
    void *elem_138;             /* +0x138 */
    uint8_t opaque_140[0xc8];
    void *ring_buf_208;        /* +0x208 used-slot ring buffer */
    int32_t ring_field_210;    /* +0x210 */
};

/* Build heads sampled 2026-12-09 (build76 tier, 1659-1527 B; store order
   from pdf this-reg derefs; zero fmt/settext/async in own bodies). */
struct c_ui_element_save_game_dialog_build76 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
};
struct c_ui_notification_research_icon_build76 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
};
struct c_ui_element_new_group_dialog_build76 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
};
struct c_ui_vehicle_editor_microprocessor_design_view_build76 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    uint8_t opaque_b0[8];
};
struct c_ui_playlist_script_editor_script_tab_build76 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
};
struct c_ui_microprocessor_editor_script_tab_build76 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
};
struct c_ui_mission_location_thumbnail_build76 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 (also +0x88 store source host in build) */
    void *elem_88;             /* +0x88 */
};
struct c_ui_vehicle_editor_save_microprocessor_view_build76 {
    uint8_t opaque_00[0x40];
    int32_t field_40;          /* +0x40 (ring container field, pdf store) */
    uint8_t opaque_44[0x44];
    void *elem_88;             /* +0x88 */
    uint8_t opaque_90[0x10];
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
};
struct c_ui_mission_editor_playlist_view_build76 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
};
struct c_ui_main_menu_multiplayer_view_build76 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    void *elem_b0;             /* +0xb0 */
    void *elem_b8;             /* +0xb8 */
};
struct c_ui_component_chooser_info_panel_build76 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
};
struct c_ui_driving_controls_build76 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
};

/* mm_ui_element_button_push (vtable 0x140b1dcf0): push-button element,
   layout fields from build 0x1401e2c50 + setters. Size >= 0x1b0. */
struct mm_ui_element_button_push_77 {
    uint8_t opaque_00[0x10];
    float pos_x_10;            /* +0x10 */
    float pos_y_14;            /* +0x14 */
    uint8_t opaque_18[0x30];
    uint8_t str_48[0x18];       /* +0x48 (image source, len +0x50) */
    float rect2_60;            /* +0x60 (tex rect2, draw pick) */
    float rect2_64;            /* +0x64 */
    float rect2_68;            /* +0x68 */
    uint8_t opaque_6c[0x88];
    uint32_t colour_f4;        /* +0xf4 */
    uint32_t colour_f8;        /* +0xf8 */
    uint32_t colour_fc;        /* +0xfc */
    uint8_t opaque_100[0x74];
    int32_t mode_174;          /* +0x174 (0/1/2 pressed state, draw pick) */
};
/* mm_ui_element_editbox (vtable 0x140b8b7d0): gamepad-text editbox.
   Slots: +0x08 draw 0x1401e13b0, +0x60 show-gamepad 0x1401e2280 (A pin),
   +0x68 virtual_128 0x1401e2320, +0xa8 virtual_192 0x1401e2430,
   +0xc8 virtual_224 0x1401e2830. Size >= 0xf0 (thunk adjust -0xf0). */
struct mm_ui_element_editbox_77 {
    uint8_t opaque_00[0x30];
    int32_t caret_30;          /* +0x30 */
    uint8_t opaque_34[0x0c];
    uint8_t visible_40;        /* +0x40 */
    uint8_t opaque_41[0x03];
    int32_t scroll_anchor_44;  /* +0x44 */
    uint8_t opaque_48[0x04];
    float scroll_4c;           /* +0x4c */
    float scroll_50;           /* +0x50 */
    uint8_t opaque_54[0x14];
    uint8_t active_68;         /* +0x68 */
    uint8_t opaque_69[0x4f];
    uint8_t text_b8[0x10];    /* +0xb8 (ptr +0xb8, len +0xc0) */
    uint8_t opaque_c8[0x04];
    int32_t text_len_cc;       /* +0xcc (cap for gamepad fetch) */
    int32_t cursor_d4;         /* +0xd4 (restored to +0x64 on virtual_128) */
};
/* mm_ui_element_image (vtable 0x140b54988): slot+0x08 build 0x1401e0820,
   slot+0x20 draw 0x1401e08f0. Texture ptr +0x58 freed by cleanup. */
struct mm_ui_element_image_77 {
    uint8_t opaque_00[0x10];
    float pos_x_10;            /* +0x10 */
    float pos_y_14;            /* +0x14 */
    uint8_t opaque_18[0x30];
    uint8_t str_48[0x10];       /* +0x48 (len +0x50) */
    void *tex_58;              /* +0x58 */
};
/* mm_ui_element_text (vtable 0x140b6efc0): slot+0x08 build 0x1401e0cf0,
   slot+0x20 draw 0x1401e0da0, slot+0x10 cleanup 0x1401e0d60. */
struct mm_ui_element_text_77 {
    uint8_t opaque_00[0x10];
    float pos_x_10;            /* +0x10 */
    float pos_y_14;            /* +0x14 */
    uint8_t opaque_18[0x18];
    float rect_30;             /* +0x30 */
    int32_t rect_34;           /* +0x34 (= dword +0x90) */
    float rect_38;             /* +0x38 */
    float rect_3c;             /* +0x3c */
    uint8_t opaque_40[0x08];
    uint8_t str_48[0x10];       /* +0x48 (ptr +0x48, len +0x50) */
    void *tex_58;              /* +0x58 (draw gate + cleanup) */
    uint8_t opaque_60[0x28];
    float field_88;            /* +0x88 */
    float field_8c;            /* +0x8c */
    int32_t field_90;          /* +0x90 */
};
/* virtual_8 build heads sampled 2026-12-09 (session 80): this-stores only,
   one-shot construction by slot+8 semantics. Offsets from pdc store order. */
struct c_ui_vehicle_editor_save_vehicle_view_build80 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
};
struct c_ui_component_hotbar_slot_build80 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    uint8_t opaque_60[0x08];
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    uint8_t opaque_80[0x08];
    void *elem_88;             /* +0x88 */
    uint8_t opaque_90[0x08];
    void *elem_98;             /* +0x98 */
};
struct c_ui_help_popup_build80 {
    uint8_t opaque_00[0xf0];
    void *elem_f0;             /* +0xf0 */
    void *elem_f8;             /* +0xf8 */
    void *elem_100;            /* +0x100 */
};
struct c_ui_main_menu_load_game_view_build80 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    uint8_t opaque_88[0x08];
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
};
struct c_ui_properties_text_infix_bool_build80 {
    uint8_t opaque_00[0x68];
    char str_68[0x10];         /* +0x68 (ptr +0x68, len +0x70) */
    void *label_78;            /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *label_88;            /* +0x88 */
    void *src_90;              /* +0x90 */
    uint8_t opaque_98[0x69];
    uint8_t flag_101;          /* +0x101 (bool twin offset +0x100) */
};
struct c_ui_main_menu_multiplayer_tab_host_build80 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
};
struct c_ui_main_menu_multiplayer_tab_join_build80 {
    uint8_t opaque_00[0xc0];
    void *elem_c0;             /* +0xc0 */
    void *elem_c8;             /* +0xc8 */
    void *elem_d0;             /* +0xd0 */
    void *elem_d8;             /* +0xd8 */
    void *elem_e0;             /* +0xe0 */
};
struct c_ui_element_inventory_bar_build80 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
    void *elem_80;             /* +0x80 */
    void *elem_88;             /* +0x88 */
    uint8_t opaque_90[0x184];
    int32_t selected_214;      /* +0x214 */
    uint8_t byte_218;          /* +0x218 (scale byte) */
    uint8_t flag_219;          /* +0x219 */
    uint8_t opaque_21a[0x02];
    int32_t counter_21c;       /* +0x21c */
};
struct c_ui_vehicle_editor_settings_box_build80 {
    uint8_t opaque_00[0x5c];
    float anim_5c;             /* +0x5c */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
};
struct c_ui_vehicle_editor_load_vehicle_tab_build80 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
};
struct c_ui_pause_menu_multiplayer_waiting_build80 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78 */
};
/* virtual_8 build heads sampled 2026-12-09 (session 81): this-stores only,
   one-shot construction by slot+8 semantics. Offsets from pdc store order. */
struct c_ui_main_menu_settings_location_build81 {
    uint8_t opaque_00[0x60];
    void *elem_60;             /* +0x60 */
    uint8_t opaque_68[0x00];
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
};
struct c_ui_workshop_list_item_build81 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    uint8_t opaque_68[0x00];
    void *elem_68;             /* +0x68 */
};
struct c_ui_component_button_build81 {
    uint8_t opaque_00[0x40];
    int32_t field_40;          /* +0x40 (two stores in build) */
    uint8_t opaque_44[0x1c];
    void *elem_60;             /* +0x60 */
    uint8_t opaque_68[0x08];
    void *elem_70;             /* +0x70, overwritten +0x78 */
    void *elem_78;             /* +0x78 */
};
struct c_ui_save_microprocessor_list_tab_build81 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
    uint8_t opaque_b0[0x10];
    void *elem_c0;             /* +0xc0 */
};
struct c_ui_save_microprocessor_tab_build81 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
};
struct c_ui_micro_selection_toolbar_build81 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
};
struct c_ui_network_player_list_build81 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    uint8_t opaque_68[0x08];
    void *elem_70;             /* +0x70 */
    void *elem_78;             /* +0x78, overwritten rax tail */
};
struct c_ui_element_rounded_rectangle_build81 {
    uint8_t opaque_00[0xa0];
    void *elem_a0;             /* +0xa0 (only this-store in body) */
    void *elem_a8;             /* +0xa8 (read in build tail) */
};
struct c_ui_mission_editor_save_view_build81 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    int32_t field_a8;          /* +0xa8 */
};
struct c_ui_element_text_icon_build81 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    uint8_t opaque_70[0x40];
    void *elem_b0;             /* +0xb0 */
};
struct c_ui_main_menu_community_links_build81 {
    uint8_t opaque_00[0x58];
    void *elem_58;             /* +0x58 */
    void *elem_60;             /* +0x60 */
    void *elem_68;             /* +0x68 */
    void *elem_70;             /* +0x70 */
};
struct c_ui_load_microprocessor_tab_build81 {
    uint8_t opaque_00[0x88];
    void *elem_88;             /* +0x88 */
    void *elem_90;             /* +0x90 */
    void *elem_98;             /* +0x98 */
    void *elem_a0;             /* +0xa0 */
    void *elem_a8;             /* +0xa8 */
};

/* Build-head structs for the 82-tier virtual_8 builds (this stores verified in
   build82 pdc; opaque gaps are unexamined prefix fields). */
struct c_ui_custom_thumbnail_picker_tab_build82 {
    uint8_t opaque_00[0x6c];
    int32_t field_6c;            /* +0x6c (playlist-head: 0) */
    float field_70;              /* +0x70 (0xbe0f5c29 = -0.14f) */
    uint8_t opaque_74[0x14];
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
    void *elem_a0;               /* +0xa0 */
    void *elem_a8;               /* +0xa8 */
};
struct c_ui_micro_component_toolbar_build82 {
    uint8_t opaque_00[0x6c];
    int32_t field_6c;            /* +0x6c */
    uint8_t opaque_70[3];
    uint8_t flag_74;             /* +0x74 (0) */
    uint8_t opaque_75[0x13];
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
    void *elem_a0;               /* +0xa0 */
};
struct c_ui_element_editbox_adv_build82 {
    uint8_t opaque_00[0x60];
    void *elem_60;               /* +0x60 (this-reg stores +0x60/+0x68/+0x70/+0x78/+0x80 in pdc reg form; verify offsets vs pdf) */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
};
struct c_ui_env_mod_playlist_list_build82 {
    uint8_t opaque_00[0x6c];
    int32_t field_6c;            /* +0x6c (-0.14f imm 0xbe0f5c29) */
    int32_t field_70;            /* +0x70 */
    uint8_t flag_74;             /* +0x74 (0) */
    uint8_t opaque_75[0x13];
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
    void *elem_a0;               /* +0xa0 */
    void *elem_a8;               /* +0xa8 */
};
struct c_ui_microprocessor_script_editor_build82 {
    uint8_t opaque_00[0x6c];
    int32_t field_6c;            /* +0x6c */
    int32_t field_70;            /* +0x70 */
    uint8_t opaque_74[0x14];
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
};
struct c_ui_mission_load_tab_build82 {
    uint8_t opaque_00[0x6c];
    int32_t field_6c;            /* +0x6c */
    int32_t field_70;            /* +0x70 (0xbd99999a) */
    uint8_t opaque_74[0x14];
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
};
struct c_ui_element_capsule_vertical_build82 {
    uint8_t opaque_00[0xa0];
    void *elem_a0;               /* +0xa0 (only this store in pdc; pdf bbsum error) */
};
struct c_ui_element_capsule_build82 {
    uint8_t opaque_00[0xa0];
    void *elem_a0;               /* +0xa0 (only this store in pdc; pdf bbsum error) */
};
struct c_ui_properties_slider_hue_build82 {
    uint8_t opaque_00[0x90];
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
    void *elem_a0;               /* +0xa0 */
    void *elem_a8;               /* +0xa8 */
};
struct c_ui_element_tab_button_group_button_build82 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    uint8_t opaque_60[8];
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
};

/* Build-head structs for the 83-tier virtual_8 builds (this stores verified in
   build83 pdc; opaque gaps are unexamined prefix fields). */
struct c_ui_mission_editor_toolbar_set_vehicle_parent_build83 {
    uint8_t opaque_00[0x6c];
    int32_t field_6c;            /* +0x6c */
    int32_t field_70;            /* +0x70 */
    uint8_t opaque_74[0x14];
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
};
struct c_ui_tutorial_popup_interface_build83 {
    uint8_t opaque_00[0x90];
    int32_t field_90;            /* +0x90 (dword read at build tail) */
    uint8_t opaque_94[4];
    void *elem_98;               /* +0x98 */
    uint8_t opaque_a0[8];
    void *elem_a8;               /* +0xa8 (icon) */
};
struct c_ui_element_progress_bar_build83 {
    uint8_t opaque_00[0x38];
    void *elem_38;               /* +0x38 */
    void *elem_40;               /* +0x40 */
    uint8_t opaque_48[0x30];
    void *elem_78;               /* +0x78 */
    uint8_t opaque_80[8];
    void *elem_88;               /* +0x88 */
    uint8_t opaque_90[0x18];
    void *elem_a8;               /* +0xa8 (texture) */
};
struct c_ui_map_research_active_panel_build83 {
    uint8_t opaque_00[0x60];
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
};
struct c_ui_mission_editor_load_tab_build83 {
    uint8_t opaque_00[0x6c];
    int32_t field_6c;            /* +0x6c */
    int32_t field_70;            /* +0x70 */
    uint8_t opaque_74[0x14];
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
    void *elem_a0;               /* +0xa0 */
    void *elem_a8;               /* +0xa8 */
};
struct c_ui_vehicle_component_data_entry_build83 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
};
struct c_ui_element_text_icon_button_build83 {
    uint8_t opaque_00[0x40];
    int32_t field_40;            /* +0x40 */
    uint8_t opaque_44[0x14];
    void *elem_58;               /* +0x58 */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
};
struct c_ui_properties_dropdown_list_int_build83 {
    uint8_t opaque_00[0x40];
    void *elem_40;               /* +0x40 */
    uint8_t opaque_48[0x38];
    void *elem_80;               /* +0x80 */
    void *elem_88;               /* +0x88 */
};
struct c_ui_mods_selector_mods_list_tab_build83 {
    uint8_t opaque_00[0x6c];
    int32_t field_6c;            /* +0x6c */
    int32_t field_70;            /* +0x70 */
    uint8_t opaque_74[0x14];
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
};
struct c_ui_env_mod_selector_playlist_tab_build83 {
    uint8_t opaque_00[0x6c];
    int32_t field_6c;            /* +0x6c */
    int32_t field_70;            /* +0x70 */
    uint8_t opaque_74[0x14];
    void *elem_88;               /* +0x88 */
    void *elem_90;               /* +0x90 */
    void *elem_98;               /* +0x98 */
};
struct c_ui_positional_channel_profiler_build83 {
    uint8_t opaque_00[0x40];
    void *elem_40;               /* +0x40 */
    uint8_t opaque_48[8];
    void *elem_50;               /* +0x50 */
    void *elem_58;               /* +0x58 */
};
/* Template build families (session 17:23): 804 B properties dropdown-lists
   share c_ui_properties_dropdown_list_int_build83 above (elem_40/80/88);
   788 B named-dropdown-lists and 677 B properties selectors share these two
   heads (this-store sets read from reps 0x1408a6d40 / 0x1408c5890). */
struct c_ui_element_named_dropdown_list_build84 {
    uint8_t opaque_00[0x58];
    void *str_58;                /* +0x58 name string ptr (slot text source) */
    int32_t len_60;              /* +0x60 */
    uint8_t opaque_64[4];
    void *str_68;                /* +0x68 */
    void *elem_70;               /* +0x70 built label child */
    void *elem_78;               /* +0x78 built dropdown child */
};
struct c_ui_properties_element_selector_build84 {
    uint8_t opaque_00[0x60];
    int32_t field_60;            /* +0x60 */
    uint8_t opaque_64[0xc];
    void *str_70;                /* +0x70 value string ptr */
    int32_t len_78;              /* +0x78 */
    void *elem_80;               /* +0x80 built label child */
    void *elem_88;               /* +0x88 built selector child */
};
/* Virtual_8 build heads tier 785-685 B (session 17:2x build85): this-store
   sets read from pdc. Named-selector 679 B family shares the last struct. */
struct c_ui_map_tooltip_content_build85 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built label child */
    void *elem_60;               /* +0x60 built label child */
    void *elem_68;               /* +0x68 built label child */
};
struct c_ui_element_scroll_container_build85 {
    uint8_t opaque_00[0x80];
    void *elem_80;               /* +0x80 built child */
    uint8_t opaque_88[0x18];
    void *elem_a0;               /* +0xa0 built child */
    void *elem_a8;               /* +0xa8 built child */
};
struct c_ui_element_dropdown_list_trouser_item_build85 {
    uint8_t opaque_00[0x58];
    void *str_58;                /* +0x58 name string ptr */
    int32_t len_60;              /* +0x60 */
    uint8_t opaque_64[4];
    void *field_68;             /* +0x68 */
    void *elem_70;              /* +0x70 built label child */
    void *elem_78;              /* +0x78 built outline child */
};
struct c_ui_main_menu_location_selector_build85 {
    uint8_t opaque_00[0x6c];
    int32_t field_6c;            /* +0x6c */
    uint8_t opaque_70[0x18];
    void *elem_88;               /* +0x88 built child */
    void *elem_90;               /* +0x90 built button child */
    uint8_t opaque_98[0x18];
    void *elem_b0;               /* +0xb0 built child */
    void *elem_b8;               /* +0xb8 built child */
};
struct c_ui_custom_thumbnail_picker_view_build85 {
    uint8_t opaque_00[0x10];
    float field_10;              /* +0x10 */
    float field_14;              /* +0x14 */
    uint8_t opaque_18[0x70];
    void *elem_88;               /* +0x88 built child */
    void *elem_90;               /* +0x90 built button child */
};
struct c_ui_map_research_research_button_build85 {
    uint8_t opaque_00[0x60];
    void *elem_60;               /* +0x60 built label child */
    void *elem_68;               /* +0x68 built label child */
    void *elem_70;               /* +0x70 built label child */
    void *elem_78;               /* +0x78 built button child */
};
struct c_ui_mods_selector_mods_list_build85 {
    uint8_t opaque_00[0x6c];
    int32_t field_6c;            /* +0x6c (-0.14f head) */
    int32_t field_70;            /* +0x70 */
    uint8_t opaque_74;           /* +0x74 visible byte */
    uint8_t opaque_75[0x13];
    void *elem_88;               /* +0x88 built tab child */
    void *elem_90;               /* +0x90 built tab child */
    void *elem_98;               /* +0x98 built tab child */
    int32_t field_a0;            /* +0xa0 */
};
struct c_ui_properties_element_text_label_build85 {
    uint8_t opaque_00[0x88];
    void *elem_88;               /* +0x88 built label child */
    void *elem_90;               /* +0x90 built label child */
};
struct c_ui_properties_element_text_string_build85 {
    uint8_t opaque_00[0x80];
    void *elem_80;               /* +0x80 built label child */
    void *elem_88;               /* +0x88 built input child */
};
struct c_ui_map_research_research_details_build85 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built label child */
    void *elem_60;               /* +0x60 built label child */
};
struct c_ui_element_chat_box_build85 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built label child */
    void *elem_60;               /* +0x60 built container child */
    uint8_t opaque_68[8];
    void *elem_70;               /* +0x70 built input child */
};
struct c_ui_element_named_selector_build85 {
    uint8_t opaque_00[0x58];
    void *str_58;                /* +0x58 name string ptr */
    int32_t len_60;              /* +0x60 */
    uint8_t opaque_64[4];
    int32_t field_68;            /* +0x68 seed value */
    uint8_t opaque_6c[4];
    void *elem_70;               /* +0x70 built label child */
    void *elem_78;               /* +0x78 built selector child */
};
struct c_ui_element_file_list_list_button_build86 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child */
    void *elem_60;               /* +0x60 built child */
    void *elem_68;               /* +0x68 built child */
};
struct c_ui_element_slider_build86 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child */
    void *elem_60;               /* +0x60 built child */
    uint8_t opaque_68[0x28];
    void *elem_90;               /* +0x90 built child */
    void *elem_98;               /* +0x98 built child */
};
struct c_ui_drag_label_build86 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child */
};
struct c_ui_element_selector_projectile_damage_build86 {
    uint8_t opaque_00[0xa8];
    void *elem_a8;               /* +0xa8 built selector child */
    void *elem_b0;               /* +0xb0 built label child */
};
struct c_ui_element_graphics_profiler_bar_build86 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built bar child */
    void *elem_60;               /* +0x60 built bar child */
    void *elem_68;               /* +0x68 built bar child */
};
struct c_ui_microprocessor_tab_logic_build86 {
    uint8_t opaque_00[0x88];
    void *elem_88;               /* +0x88 built child */
    void *elem_90;               /* +0x90 built child */
    void *elem_98;               /* +0x98 built child */
};
struct c_ui_component_chooser_build86 {
    uint8_t opaque_00[0x78];
    void *elem_78;               /* +0x78 built child */
    void *elem_80;               /* +0x80 built child */
    void *elem_88;               /* +0x88 built child (own store) */
};
struct c_ui_channel_bar_build86 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built bar child */
    void *elem_60;               /* +0x60 built bar child */
    void *elem_68;               /* +0x68 built bar child */
    void *elem_70;               /* +0x70 built bar child */
};
struct c_ui_microprocessor_logic_node_button_build86 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built button child */
    void *elem_60;               /* +0x60 built button child */
    void *elem_68;               /* +0x68 built button child */
    void *elem_70;               /* +0x70 built button child */
};
struct c_ui_component_hotbar_build86 {
    uint8_t opaque_00[0x10];
    float field_10;              /* +0x10 (neg step 0xbe0f5c29) */
    float field_14;              /* +0x14 (0x3e0f5c29) */
    uint8_t opaque_18[0x50];
    void *elem_68;               /* +0x68 slot-ring buffer (push target) */
    int32_t cap_70;              /* +0x70 ring capacity */
    int32_t head_74;             /* +0x74 ring head */
    int32_t count_78;            /* +0x78 ring count */
    uint8_t opaque_7c[0x74];
    void *elem_f0_context;       /* +0xf0 (unused in head; slot ctx) */
};
struct c_ui_mission_env_mod_section_build86 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child */
    void *elem_60;               /* +0x60 built container child */
    void *elem_68;               /* +0x68 built child */
};
struct c_ui_element_checkbox_build86 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built box child */
    void *elem_60;               /* +0x60 built label child */
    void *elem_68;               /* +0x68 built label child */
};
struct c_ui_vehicle_editor_measurements_build87 {
    uint8_t opaque_00[0x10];
    float field_10;              /* +0x10 (neg step base) */
    float field_14;              /* +0x14 */
    uint8_t opaque_18[0x70];
    void *elem_88;               /* +0x88 built child (own store) */
};
struct c_ui_element_editbox_adv_text_build87 {
    uint8_t opaque_00[0x160];
    void *elem_160;              /* +0x160 registry result (own head store) */
    void *elem_168;              /* +0x168 registry result (own head store) */
};
struct c_ui_color_button_build87 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child/picker store */
    void *elem_60;               /* +0x60 built child store */
};
struct c_ui_properties_text_float_build87 {
    uint8_t opaque_00[0x80];
    void *elem_80;               /* +0x80 built child (this=r15 store) */
    void *elem_88;               /* +0x88 built child (this=r15 store) */
};
struct c_ui_workshop_tag_button_build87 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
    void *elem_60;               /* +0x60 built child (this=rsi store) */
};
struct c_ui_properties_slider_display_f32_build87 {
    uint8_t opaque_00[0xa0];
    void *elem_a0;               /* +0xa0 built child (this=rbp store) */
    void *elem_a8;               /* +0xa8 built child (this=rbp store) */
};
struct c_ui_properties_slider_build87 {
    uint8_t opaque_00[0xa0];
    void *elem_a0;               /* +0xa0 built child (this=rbp store; twin of slider_display_f32) */
    void *elem_a8;               /* +0xa8 built child (this=rbp store) */
};
struct c_ui_element_chat_message_build87 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rbp store) */
    void *elem_60;               /* +0x60 built child (this=rbp store) */
};
struct c_ui_button_keypad_input_box_build87 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=r14 store) */
    void *elem_60;               /* +0x60 built child (this=r14 store) */
};
struct c_ui_notification_mission_reward_build87 {
    uint8_t opaque_00[0x10];
    float field_10;              /* +0x10 */
    uint8_t opaque_14[0x44];
    void *elem_58;               /* +0x58 first built child (wrapper store) */
    void *ring_buf_60;           /* +0x60 row ring buffer */
    int32_t ring_cap_68;         /* +0x68 ring capacity */
    int32_t ring_head_6c;        /* +0x6c ring head */
    int32_t ring_count_70;       /* +0x70 ring count (loop bound) */
};
struct c_ui_properties_micro_heading_build87 {
    uint8_t opaque_00[0x68];
    void *elem_68;               /* +0x68 built child (this=rdi store) */
    void *elem_70;               /* +0x70 built child (this=rdi store) */
};
struct c_ui_element_heading_build87 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rdi store) */
    void *elem_60;               /* +0x60 built child (this=rdi store) */
};
struct c_ui_multiplayer_joining_view_build88 {
    uint8_t opaque_00[0x10];
    float field_10;              /* +0x10 (2.5999999f store) */
    float field_14;              /* +0x14 (0.8999999f store) */
    uint8_t opaque_18[0x70];
    void *elem_88;               /* +0x88 built label child (this=rsi store) */
    void *elem_90;               /* +0x90 built button child (this=rsi store) */
};
struct c_ui_element_image_build88 {
    uint8_t opaque_00[0x60];
    void *elem_60;               /* +0x60 texture/result store (this=rdi store) */
};
struct c_ui_mission_toolbar_placing_object_build88 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
    void *elem_60;               /* +0x60 built child (this=rsi store) */
    void *elem_68;               /* +0x68 built child (this=rsi store) */
};
struct c_ui_mission_section_locations_build88 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
    void *elem_60;               /* +0x60 built child (this=rsi store) */
    void *elem_68;               /* +0x68 built child (this=rsi store) */
};
struct c_ui_element_named_slider_build88 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
    uint8_t opaque_60[0x30];
    void *elem_90;               /* +0x90 built child (this=rsi store) */
};
struct c_ui_properties_audio_play_once_build88 {
    uint8_t opaque_00[0x90];
    void *elem_90;               /* +0x90 built child (this=rbp store) */
    void *elem_98;               /* +0x98 built child (this=rbp store) */
};
struct c_ui_element_named_editbox_build88 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rbp store) */
    uint8_t opaque_60[0x20];
    void *elem_80;               /* +0x80 built child (this=rbp store) */
};
struct c_ui_warning_text_build88 {
    uint8_t opaque_00[0x88];
    void *elem_88;               /* +0x88 built child (this=rsi store) */
    void *elem_90;               /* +0x90 built child (this=rsi store) */
};
struct c_ui_new_game_settings_mods_build88 {
    uint8_t opaque_00[0x40];
    int32_t field_40;            /* +0x40 read in build (slider/segment value) */
    uint8_t opaque_44[0x14];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
    void *elem_60;               /* +0x60 built child (this=rsi store) */
};
struct c_ui_new_game_settings_env_mods_build88 {
    uint8_t opaque_00[0x40];
    int32_t field_40;            /* +0x40 read in build (slider/segment value) */
    uint8_t opaque_44[0x14];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
    void *elem_60;               /* +0x60 built child (this=rsi store) */
};
struct c_ui_vehicle_paint_button_build88 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built button child (this=rsi store) */
    void *elem_60;               /* +0x60 built child (this=rsi store) */
};
struct c_ui_research_complete_overview_build88 {
    uint8_t opaque_00[0x10];
    float field_10;              /* +0x10 */
    uint8_t opaque_14[0x44];
    void *elem_58;               /* +0x58 built child (this=rbp store) */
};
struct c_ui_color_picker_paint_button_build89 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
    void *elem_60;               /* +0x60 built ring child (this=rsi store) */
};
struct c_ui_element_map_button_push_build89 {
    uint8_t opaque_00[0x68];
    void *elem_68;               /* +0x68 built child (this=rdi store) */
    void *elem_70;               /* +0x70 built label child (this=rdi store) */
};
struct c_ui_dropdown_list_uint_build89 {
    uint8_t opaque_00[0x80];
    void *elem_80;               /* +0x80 built label child (this=rbp store) */
    void *elem_88;               /* +0x88 built list child (this=rbp store) */
};
struct c_ui_element_tab_button_group_build89 {
    uint8_t opaque_00[0x70];
    void *elem_70;               /* +0x70 built inline-ctor child (this=rdi store) */
    void *elem_78;               /* +0x78 built inline-ctor child via 0x1408fade0 (this=rdi store) */
};
struct c_ui_audio_env_sound_bar_build89 {
    uint8_t opaque_00[0x50];
    void *elem_50;               /* +0x50 built 0x38 child via 0x1408f6930 (this=rsi store) */
    void *elem_58;               /* +0x58 built 0x38 child via 0x1408f6930 (this=rsi store) */
    void *elem_60;               /* +0x60 built label child via 0x1408f6930 (this=rsi store) */
};
struct c_ui_properties_vec3_display_build89 {
    uint8_t opaque_00[0x70];
    void *elem_70;               /* +0x70 built child via 0x1408fade0 (this=rbp store) */
    void *elem_78;               /* +0x78 built label child (this=rbp store) */
};
struct c_ui_element_circle_build89 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 registry texture store (this=rbx store) */
    int32_t field_60;            /* +0x60 kind dword (zeroed when kind==2) */
    int32_t field_64;            /* +0x64 */
    float vec_68[4];             /* +0x68..+0x77 bounds floats from registry +0x14.. */
    uint8_t opaque_78[4];        /* +0x78 gap before mode dword */
    int32_t field_7c;            /* +0x7c mode dword (0/1/2 layout branches) */
};
struct c_ui_named_dropdown_list_uint_build89 {
    uint8_t opaque_00[0x70];
    void *elem_70;               /* +0x70 built label child (this=rbp store) */
    void *elem_78;               /* +0x78 built list child (this=rbp store) */
};
struct c_ui_component_stock_indicator_build89 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
};
struct c_ui_mission_warning_button_build89 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built button child via 0x140263820 (this=rsi store) */
    void *elem_60;               /* +0x60 built label child via 0x1408fade0 (this=rsi store) */
};
struct c_ui_selector_uint_build89 {
    uint8_t opaque_00[0x80];
    void *elem_80;               /* +0x80 built label child (this=rbp store) */
    void *elem_88;               /* +0x88 built selector child (this=rbp store) */
};
struct c_ui_text_string_multiline_build89 {
    uint8_t opaque_00[0x80];
    void *elem_80;               /* +0x80 built label child (this=rbp store) */
    void *elem_88;               /* +0x88 built editbox child via 0x1408fade0 (this=rbp store) */
};
struct c_ui_named_selector_uint_build90 {
    uint8_t opaque_00[0x58];
    void *str_58;                /* +0x58 name string ptr read (this=rbp) */
    int32_t len_60;              /* +0x60 name string len dword read */
    void *field_68;              /* +0x68 seed dword read for selector child */
    void *elem_70;               /* +0x70 built label child (this=rbp store) */
    void *elem_78;               /* +0x78 built selector child via 0x1408c7760 (this=rbp store) */
};
struct c_ui_element_point_button_toggle_build90 {
    uint8_t opaque_00[0x108];
    void *elem_108;              /* +0x108 built child (this=rdi store) */
    void *elem_110;              /* +0x110 built child (this=rdi store) */
    void *elem_118;              /* +0x118 built child (this=rdi store) */
    void *elem_120;              /* +0x120 built child (this=rdi store) */
};
struct c_ui_element_rectangle_button_toggle_build90 {
    uint8_t opaque_00[0xd0];
    void *elem_d0;               /* +0xd0 built child (this=rdi store) */
    void *elem_d8;               /* +0xd8 built child (this=rdi store) */
    void *elem_e0;               /* +0xe0 built child (this=rdi store) */
    void *elem_e8;               /* +0xe8 built child (this=rdi store) */
};
struct c_ui_element_map_coordinates_build90 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
};
struct c_ui_element_time_date_panel_build90 {
    uint8_t opaque_00[0x30];
    void *field_30;              /* +0x30 sub-object ref written in build head */
    void *field_38;              /* +0x38 */
    void *field_40;              /* +0x40 dword store site is this+0x40 qword */
    uint8_t opaque_48[0x10];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
    void *elem_60;               /* +0x60 built child (this=rsi store) */
};
struct c_ui_language_warning_icon_build90 {
    uint8_t opaque_00[0x30];
    int32_t field_30;            /* +0x30 dword field store site */
    uint8_t opaque_34[4];
    int32_t field_38;            /* +0x38 dword */
    uint8_t opaque_3c[4];
    int32_t field_40;            /* +0x40 dword */
    uint8_t opaque_44[0x14];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
    uint8_t opaque_60[8];
    void *elem_68;               /* +0x68 built child (this=rsi store) */
};
struct c_ui_element_notification_icon_build90 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built icon child (this=rbp store) */
    void *elem_60;               /* +0x60 built child (this=rbp store) */
};
struct c_ui_component_properties_drawer_build90 {
    uint8_t opaque_00[0x60];
    void *elem_60;               /* +0x60 built wrapper child (this=rdi store) */
    void *elem_68;               /* +0x68 built list child (this=rdi store) */
    void *elem_70;               /* +0x70 built child (this=rdi store) */
    void *elem_78;               /* +0x78 built child (this=rdi store) */
};
struct c_ui_properties_flag_build90 {
    uint8_t opaque_00[0x58];
    float float_58;              /* +0x58 float read (height/pos input, not a child store) */
    float float_5c;              /* +0x5c float read */
    int32_t field_60;            /* +0x60 dword read (string len input) */
    uint8_t opaque_64[0x14];
    void *field_78;              /* +0x78 source string ptr read */
    int32_t field_80;            /* +0x80 source string len dword read */
    uint8_t opaque_84[4];
    void *elem_88;               /* +0x88 built label child (this=rbp store) */
    void *elem_90;               /* +0x90 built toggle child (this=rbp store) */
};
struct c_ui_properties_selector_bool_build90 {
    uint8_t opaque_00[0x58];
    float float_58;              /* +0x58 float read */
    float float_5c;              /* +0x5c float read */
    int32_t field_60;            /* +0x60 dword read */
    uint8_t opaque_64[0xc];
    void *field_70;              /* +0x70 source string ptr read */
    int32_t field_78;            /* +0x78 source string len dword read */
    uint8_t opaque_7c[4];
    void *elem_80;               /* +0x80 built label child (this=rbp store) */
    void *elem_88;               /* +0x88 built selector child (this=rbp store) */
};
struct c_ui_named_selector_bool_build90 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built label child (this=rsi store) */
    void *elem_60;               /* +0x60 built child (this=rsi store) */
    void *elem_68;               /* +0x68 built child (this=rsi store) */
    void *elem_70;               /* +0x70 built child (this=rsi store) */
    void *elem_78;               /* +0x78 built selector child (this=rsi store) */
};
struct c_ui_properties_checkbox_build90 {
    uint8_t opaque_00[0x58];
    float float_58;              /* +0x58 float read */
    float float_5c;              /* +0x5c float read */
    int32_t field_60;            /* +0x60 dword read */
    uint8_t opaque_64[0xc];
    void *field_70;              /* +0x70 source string ptr read */
    int32_t field_78;            /* +0x78 source string len dword read */
    uint8_t opaque_7c[4];
    void *elem_80;               /* +0x80 built label child (this=rbp store) */
    void *elem_88;               /* +0x88 built checkbox toggle child (this=rbp store) */
};
struct c_ui_dropdown_list_face_lower_list_box_build91 {
    uint8_t opaque_00[0x88];
    void *elem_88;               /* +0x88 inline-ctor child (this=rdi store) */
    void *elem_90;               /* +0x90 wrapped child via 0x14024bd20 (this=rdi store) */
};
struct c_ui_mission_section_properties_build91 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 child via 0x14025add0 lang636 (this=rdi store) */
    void *elem_60;               /* +0x60 child via 0x140258520 lang620 (this=rdi store) */
};
struct c_ui_language_warning_text_build91 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 child via 0x1406f7940 (this=rsi store) */
    void *elem_60;               /* +0x60 label child via 0x140246ab0 this+0x68 string (this=rsi store) */
};
struct c_ui_element_file_list_build91 {
    uint8_t opaque_00[0x14];
    int32_t height_14;           /* +0x14 height copy dst ([elem_80+0x14]) */
    uint8_t opaque_18[0x68];
    void *elem_80;               /* +0x80 child via 0x140256d50 (this=rbx store) */
    uint8_t opaque_88[0x10];
    int32_t field_98;            /* +0x98 dword gate read (adds "new" entry) */
};
struct c_ui_env_mod_named_checkbox_build91 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 checkbox child via 0x14025ca10 (this=rsi store) */
    void *elem_60;               /* +0x60 label child via 0x140246ab0 this+0x68 string (this=rsi store) */
};
struct c_ui_main_menu_loading_screen_build91 {
    uint8_t opaque_00[0x88];
    void *elem_88;               /* +0x88 label child via 0x140246ab0 lang627 (this=rsi store) */
    void *elem_90;               /* +0x90 child via 0x140251580 (this=rsi store) */
};
struct c_ui_micro_designer_microprocessor_build91 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 icon child via 0x1402458e0 "microprocessor" (this=rdi store) */
    uint8_t opaque_60[0x18];
    float copy_78;               /* +0x78 float copy dst ([this+0x10]) */
    float copy_7c;               /* +0x7c float copy dst ([this+0x14]) */
};
struct c_ui_element_percent_bar_build91 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 circle child via 0x140243690 "main_ui_circle" field_70 (this=rsi store) */
    void *elem_60;               /* +0x60 circle child via 0x140243690 field_74 (this=rsi store) */
};
struct c_ui_tab_symbol_symbol_editor_build91 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 inline-ctor 0x70 child (this=rbx store; tail-jmp ends own body) */
    void *bitmap_60;             /* +0x60 aligned-alloc (0x1409b6adc) 16-dword bitmap buffer */
    int32_t bitmap_count_68;     /* +0x68 bitmap dword count (0x10) */
};
struct c_ui_component_dragged_build91 {
    uint8_t opaque_00[0x68];
    void *elem_68;               /* +0x68 child via 0x140247260 (this=rbx store via rsi+0x68) */
    void *elem_70;               /* +0x70 child via 0x140245030 empty string (this=rsi store) */
};
struct c_ui_symmetry_tool_tooltip_build91 {
    uint8_t opaque_00[0x90];
    float float_90;              /* +0x90 float read (label ctor arg) */
    float float_94;              /* +0x94 float read/write (adjusted +-0.0425/0.025 in build) */
    float float_98;              /* +0x98 float read (label ctor arg) */
    uint8_t opaque_9c[4];
    void *elem_a0;               /* +0xa0 label child via 0x140246ab0 lang414 (this=rsi store) */
};
struct c_ui_element_icon_build91 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 ring child via 0x1402431d0 (this=rdi store) */
    void *elem_60;               /* +0x60 registry texture slot (this=rdi store, gated) */
    uint8_t opaque_68[0x10];
    float bounds_78[4];          /* +0x78 bounds copy dst (registry +0x14 xmmword, gated) */
    uint8_t opaque_88[0x10];
    float field_98;              /* +0x98 float store dst ((1-0.4)*0.5*[this+0x10]) */
};
struct c_ui_properties_text_icon_button_build92 {
    uint8_t opaque_00[0x68];
    void *str_68;                /* +0x68 source string ptr read (2 pairs) */
    uint8_t opaque_70[8];
    void *str_78;                /* +0x78 source string ptr read (2 pairs) */
    int32_t len_80;              /* +0x80 source string len read */
    uint8_t opaque_84[4];
    int32_t len_88;              /* +0x88 source string len read */
    void *elem_90;               /* +0x90 built child (this=rbp store) */
};
struct c_ui_element_text_loading_icon_build92 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rsi store) */
    void *elem_60;               /* +0x60 built child (this=rsi store) */
};
struct c_ui_element_icon_rectangle_build92 {
    uint8_t opaque_00[0x60];
    uint8_t bounds_60[0x18];     /* +0x60 xmmword store dst (registry +0x14 copy, 16 B) + pad to +0x78 */
    void *str_78;                /* +0x78 source string ptr read */
    int32_t len_80;              /* +0x80 source string len read (dword) */
    uint8_t opaque_84[4];
    void *texslot_88;            /* +0x88 registry texture slot (this=rdi store, gated else 0) */
};
struct c_ui_element_editbox_build92 {
    uint8_t opaque_00[0x58];
    void *str_58;                /* +0x58 source string ptr read */
    int32_t len_60;              /* +0x60 source string len read */
    uint8_t opaque_64[4];
    void *content_68;            /* +0x68 content child ptr read/store dst */
    uint8_t opaque_70[0x8];
    void *elem_78;               /* +0x78 built child (this=rsi store) */
};
struct c_ui_element_hud_currency_display_build92 {
    uint8_t opaque_00[0x6c];
    float field_6c;              /* +0x6c qword store low dword ((this+0x6c)=0x3e0f5c29 -0.14f head) */
    uint8_t opaque_70[0x18];
    void *elem_88;               /* +0x88 "money" icon child via 0x140263d00 (this=rsi store) */
};
struct c_ui_properties_divider_build92 {
    uint8_t opaque_00[0x68];
    float field_68;              /* +0x68 float store ((this+0x68)=float from [this+0x10]*0.5f shape) */
};
struct c_ui_element_background_build92 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rdi store) */
    int32_t field_60;            /* +0x60 dword store dst */
    uint8_t opaque_64[0x8];
    int32_t field_6c;            /* +0x6c dword store dst (counter clamp) */
};
struct c_ui_element_env_mod_selector_text_build92 {
    uint8_t opaque_00[0x68];
    int32_t field_68;            /* +0x68 dword read (copied to +0xb0) */
    uint8_t opaque_6c[4];
    float float_70;              /* +0x70 float read (label ctor arg) */
    float float_74;              /* +0x74 float read (label ctor arg) */
    int32_t field_78;            /* +0x78 dword read (label ctor arg) */
    uint8_t byte_7c;             /* +0x7c byte gate read (second relayout) */
    uint8_t pad_7d[3];
    uint8_t sub_80[0x28];        /* +0x80 embedded sub-object (stores rel: float[+0]=[this+0x74], dword[+4]=[this+0x78], float[+8]=[this+0x10], float[+0xc]=[this+0x14], float[+0x18]=[this+0x70], ptr[+0x20]=registry slot; reads float[+0x14]=abs+0x94 in second pass -> [this+0x14]) */
    uint8_t opaque_a8[8];
    int32_t field_b0;            /* +0xb0 = dword[this+0x68] copy dst (this=rbx store) */
    uint8_t byte_b4;             /* +0xb4 byte store dst (0) */
    uint8_t pad_b5[3];
};
struct c_ui_mission_location_image_build92 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 built child (this=rdi store) */
    float bounds_60[4];          /* +0x60 xmmword store dst (registry +0x14 copy) */
};
struct c_ui_main_menu_settings_location_build92 {
    uint8_t opaque_00[0x88];
    void *elem_88;               /* +0x88 built child (this=rsi store) */
    void *elem_90;               /* +0x90 built child (this=rsi store) */
    void *elem_98;               /* +0x98 built child (this=rsi store) */
};
struct c_ui_element_editbox_content_build92 {
    uint8_t opaque_00[0x64];
    int32_t field_64;            /* +0x64 dword = [this+0xd4] copy dst (this=rbx store) */
    uint8_t opaque_68[0x8];
    int32_t field_70;            /* +0x70 = 0x3f19999a (0.6f) store dst (this=rbx store) */
    int32_t field_74;            /* +0x74 = 4 store dst (this=rbx store) */
    float float_78;              /* +0x78 float = [this+0x10] copy dst (this=rbx store) */
    float float_7c;              /* +0x7c float = [this+0x14] copy dst (this=rbx store) */
    uint8_t opaque_80[0x8];
    float float_88;              /* +0x88 float = [this+0xc8] copy dst (this=rbx store) */
    void *elem_90;               /* +0x90 registry slot (this=rbx store, gated) */
    uint8_t opaque_98[0xc];
    uint8_t opaque_a4;           /* +0xa4 pad byte */
    uint8_t pad_a5[3];
    int32_t field_a8;            /* +0xa8 = [this+0xd0] copy dst (dword store, this=rbx; writes at +0xa5 unaligned in asm, struct field aligned here) */
    uint8_t byte_ac;             /* +0xac byte = 0 store dst (this=rbx store; asm +0xa9) */
};
struct c_ui_help_popup_container_ring92 {
    uint8_t opaque_00[0x68];
    void *ring_buf_68;           /* +0x68 ring buffer ptr ([rcx+0x60] base = this+0x60; slots stride 0x38) */
    int32_t ring_cap_70;         /* +0x70 ring capacity (divisor in (head+i)/cap) */
    int32_t ring_head_74;        /* +0x74 ring head ([rbx+0x14] post-adj); count bound is +0x78 */
    int32_t ring_count_78;       /* +0x78 ring count (loop bound; cleared to 0 on the empty path) */
};
struct c_ui_element_set_group_dialog_build92 {
    uint8_t opaque_00[0xf0];
    void *elem_f0;                /* +0xf0 dropdown child (this=rsi store, 0x100 alloc via 0x1408d37c0) */
};
struct c_ui_element_rotation_image_build92 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 registry texture slot (this=rdi store) */
    float bounds_60[4];          /* +0x60 xmmword store dst (registry +0x14 copy) */
};

/* Dev-UI layout containers (mm_dev_ui_layout_column/row virtual_24, 18:57
   session): children ring at +0x28 {buf+0x28, cap+0x30, head+0x34,
   count+0x38} (div (head+i)/cap index), cursor fields +0x1c/+0x20/+0x40/+0x44
   (column writes child+0x10/+0x14/+0x18/+0x1c per entry; row writes
   +0x1c/+0x10/+0x14/+0x18 + running max into +0x20). Zero string/format. */
struct mm_dev_ui_layout_container_107 {
    uint8_t opaque_00[0x1c];
    int32_t field_1c;           /* +0x1c cursor/stride input */
    int32_t field_20;           /* +0x20 accumulating cursor (column) / running max (row) */
    void *ring_buf_28;          /* +0x28 children ring buffer */
    int32_t ring_cap_30;        /* +0x30 ring capacity (divisor) */
    int32_t ring_head_34;       /* +0x34 ring head (div numerator (head+i)) */
    int32_t ring_count_38;      /* +0x38 ring count (loop bound) */
    int32_t field_3c;           /* +0x3c ucomiss/cmp scratch */
    int32_t field_40;           /* +0x40 per-child step (row accumulates max) */
    int32_t field_44;           /* +0x44 per-child offset (column reads) */
};
/* Game-state settings-view alias (18:57): [game+0xce2e0] is stored once in
   game virtual_16 at 0x14084ba62 as [rbx+0xa8] where rbx=[game+0xce150];
   ce150 is the pause/game sub-object whose +0xa8 field raises the settings
   view. All 28 disp32 ce2e0 hits are loads (game virtual_16 x2, virtual_48
   x1 gate byte+0x1c + 0x1406fbc60 arg, tick-update x14 slider chains
   [[ce2e0]+0xc0]+0xf8/+0x100/+0x108 -> 0x14024ea40, request dispatch x4,
   pollers x6 with first-hit +0x78). No other store exists. The pointee is
   the same settings-view object menu reaches via [menu+0xbdbb8]=[root+0x68]. */
struct c_application_state_game_ce2e0_alias_107 {
    uint8_t opaque_00[0x78];
    void *field_78;             /* +0x78 poller first-load ([[ctx]+0x78] in 0x14092dc10 chain) */
    uint8_t opaque_80[0x40];
    void *settings_view_c0;     /* +0xc0 sub-object (tick-update slider chain head) */
};

/* Dev-ui graph build heads (19:0x session, worker-C 18:58): graph and
   section-chart builds share the +0x28 height / +0x30 sub-object / +0xb8
   axis-title / +0x100 series-buffer shape. Layered-2 is the two-series
   twin (series buffers at +0x100/+0x110 step 0x10, axis at +0xb8,
   count +0x130 = [this+0x1c]-0x28, row count hard-coded 2). */
struct c_ui_dev_graph_build_108 {
    uint8_t opaque_00[0x28];
    float height_28;            /* +0x28 height ([this+0x114] writes in graph build) */
    uint8_t opaque_2c[0x4];
    void *sub_30;               /* +0x30 sub-object (vertex buffer owner) */
    uint8_t opaque_38[0x80];
    void *axis_b8;              /* +0xb8 axis/title sub-object (0x1408d6980 callee) */
    uint8_t opaque_c0[0x40];
    void *series_a100;          /* +0x100 series buffer (layered: +0x100 and +0x110) */
    uint8_t opaque_a8[0x60];
    int32_t count_108;          /* +0x108 count (graph: [this+0x1c]-0x28; layered: +0x130) */
};
/* Dev editbox value strings (19:0x session): editbox build reads the value
   from this+0x78 (ptr) / +0x80 (len) and the caret index at +0x88; key
   handler slot+0xa0 (0x1401d3aa0) edits the len at +0x80 and pushes the
   caret onto the ring at +0x30 via 0x1408e7fa0. */
struct c_ui_dev_editbox_value_108 {
    uint8_t opaque_00[0x30];
    void *ring_30;              /* +0x30 caret ring {buf+0, cap+8, head+0xc, count+0x10} */
    uint8_t opaque_38[0x40];
    void *text_78;              /* +0x78 value string ptr */
    int32_t text_len_80;        /* +0x80 value string length (backspace decrements) */
    uint8_t opaque_84[0x4];
    int32_t caret_88;           /* +0x88 caret index pushed on enter */
};

/* Splash/menu state residue batch (2026-12-09 19:02 session): vtable
   slot+0x28 per-step updates and slot+0x38 renders for the splash state
   (vtable 0x140b6c900) plus the shared menu/splash slot+0x08 build.
   Splash fields read below are from virtual_40 0x14083a230 / virtual_56
   0x14083a410 / virtual_24 0x14083a110 own bodies (res108_* extracts). */
struct c_application_state_splash_fields_108 {
    uint8_t opaque_00[0x2f0];
    uint8_t navctx_2f0[0x150];   /* +0x2f0 navctx (0x1401e4100 called with this+0x2f0) */
    void *audio_440;             /* +0x440 unused pad marker */
    uint8_t opaque_448[0x5f0];
    double field_818;            /* +0x818 init -1.0 quad in virtual_16 (0xbff0000000000000) */
    uint8_t opaque_820[0x178];
    void *elem_a38;              /* +0xa38 audio/queue helper target field (virtual_16 0x140839b20) */
};
struct c_application_state_splash_fade_108 {
    uint8_t opaque_00[0xa40];
    uint8_t flag_a40;            /* +0xa40 one-shot audio update gate (cleared after 0x1401ac300) */
    uint8_t opaque_a41[0xaf];
    float fade_af0;              /* +0xaf0 += 0.008f [0x140bb3dc8] per virtual_40 step */
    uint8_t opaque_af4[0x4];
    void *elem_af8;              /* +0xaf8 byte+0x1c=1 + slot+0xf0 scale target */
    void *elem_b00;              /* +0xb00 same */
    void *elem_b08;              /* +0xb08 same */
    float clock_b10;             /* +0xb10 += 0.016f [0x140bb3e00] per step; 2.5/3.0 thresholds */
};
/* Splash-state texture rings freed by virtual_24 0x14083a110 (slot+0x18):
   two rings {buf+0xaa8/cap+0xab0/head+0xab4/count+0xab8} and
   {buf+0xac0/cap+0xac8/head+0xacc/count+0xad0}, single tex +0xad8,
   single tex +0xa98/+0xaa0; each freed via 0x1408d7ef0 with owner
   this+0x188, then tail-jmp base slot+0x20. */
struct c_application_state_splash_tex_108 {
    uint8_t opaque_00[0xa98];
    void *tex_a98;               /* +0xa98 */
    void *tex_aa0;               /* +0xaa0 */
    void *ring1_buf_aa8;         /* +0xaa8 */
    int32_t ring1_cap_ab0;       /* +0xab0 */
    int32_t ring1_head_ab4;      /* +0xab4 */
    int32_t ring1_count_ab8;     /* +0xab8 */
    void *ring2_buf_ac0;         /* +0xac0 */
    int32_t ring2_cap_ac8;       /* +0xac8 */
    int32_t ring2_head_acc;      /* +0xacc */
    int32_t ring2_count_ad0;     /* +0xad0 */
    void *tex_ad8;               /* +0xad8 */
};
/* Paint-slider toolshelf build/pulse fields (virtual_8 0x140618060 /
   virtual_24 0x1406187b0 / virtual_264 0x140618730 / virtual_304
   0x140618920 / virtual_296 0x140618ad0; existing _312 struct at line
   ~3064 carries slot+0x138 layout). This struct covers the row ring at
   +0xa0/+0xb0..+0xcc read by the 264/304 own bodies. */
struct paint_slider_toolshelf_fields_108 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 (slot+0x110 tail target in _312) */
    uint8_t opaque_60[0x8];
    float field_68;              /* +0x68 (304 mode chain read) */
    float field_6c;              /* +0x6c (pulse float store) */
    float field_70;              /* +0x70 (pulse float store) */
    uint8_t flag_74;             /* +0x74 (304 byte store / pulse gate) */
    uint8_t opaque_75[0x3];
    void *elem_78;               /* +0x78 (296 pos target) */
    uint8_t opaque_80[0x20];
    void *rows_a0;               /* +0xa0 rows container (build pushes children via 0x1408fade0) */
    uint8_t opaque_a8[0x8];
    void *rows_buf_b0;           /* +0xb0 rows ring buffer */
    int32_t rows_cap_b8;         /* +0xb8 */
    int32_t rows_head_bc;        /* +0xbc */
    int32_t rows_count_c0;       /* +0xc0 */
    uint8_t pad_c4[4];           /* +0xc4 gap before found pair (pdf stores +0xc8/+0xcc) */
    int32_t found_idx_c8;        /* +0xc8 (264: found elem+0x68 -> here) */
    int32_t found_idx_cc;        /* +0xcc (264: found elem+0x70 -> here) */
    uint8_t flag_d0;             /* +0xd0 (304 clear byte) */
};
/* Vehicle-editor rotation-labels UI (virtual_8 0x140725a20 3073 B /
   virtual_0 0x140726d60): label strings at +0xb0 (rotate_right) and
   +0xc0 (rotate_left), children +0x58..+0x90 built in the loop, two
   freed strings +0xb0/+0xc0 in the dtor. */
struct c_vehicle_editor_rotation_labels_ui_108 {
    uint8_t opaque_00[0x58];
    void *elem_58;               /* +0x58 container */
    void *elem_60;               /* +0x60 */
    void *elem_68;               /* +0x68 */
    void *elem_70;               /* +0x70 */
    void *elem_78;               /* +0x78 */
    void *elem_80;               /* +0x80 */
    void *elem_88;               /* +0x88 (keybind label via 0x140213c70 in build) */
    void *elem_90;               /* +0x90 */
    uint8_t opaque_98[0x18];
    const char *str_b0;          /* +0xb0 "rotate_right" 0x140ba6e68 */
    int32_t str_len_b8;          /* +0xb8 */
    const char *str_c0;         /* +0xc0 "rotate_left" 0x140b07150 */
    int32_t str_len_c8;          /* +0xc8 */
};

/* properties-element value objects (batch 111; value stored at +0x20/+0x28 in the wrappers,
   value text is built into the container's +0x68 string via 0x1401d3cc0) */
struct c_properties_element_base {
    uint64_t vtable_00;          /* +0x00 */
    uint8_t pad_08[0x18];        /* +0x08.. */
    uint64_t value_ptr_20;       /* +0x20 -> value object (dword at +0x00) */
    uint64_t value_ptr_28;       /* +0x28 -> second value object or NULL */
    uint8_t pad_30[0x10];        /* +0x30.. */
    uint64_t out_obj_40;         /* +0x40 set-text target for string-kind */
};

struct c_properties_element_string_value {
    int32_t field_00;            /* +0x00 element index/kind word */
    uint8_t pad_04[0x04];
    char *buf_08;                /* +0x08 string ptr */
    int32_t len_10;              /* +0x10 */
    uint8_t pad_14[0x78];        /* to +0x8c */
    uint8_t dirty_8c;            /* +0x8c value-dirty byte (0 = clean: formatter skips rebuild) */
    uint8_t pad_8d[0x03];
};

struct c_properties_element_f32_value {
    float value_00;              /* +0x00 */
    uint8_t pad_04[0x88];
    uint8_t dirty_8c;
    uint8_t pad_8d[0x03];
};

struct c_ui_properties_element_text_build {
    uint64_t vtable_00;
    uint64_t pad_08_18[3];
    uint64_t value_ptr_20;
    uint64_t value_ptr_28;
    uint8_t pad_30[0x08];
    uint64_t label_38;
    uint64_t out_40;
};

struct c_ui_properties_element_text_alt_build {
    uint64_t vtable_00;
    uint64_t pad_08_18[3];
    uint64_t value_ptr_20;
    uint64_t value_ptr_28;
    uint8_t pad_30[0x18];
    uint64_t target_48;
    uint8_t pad_50[0x08];
    uint64_t target_58;
    uint64_t target_60;
};

struct c_ui_properties_element_flag_build {
    uint64_t vtable_00;
    uint64_t pad_08_10[2];
    uint64_t source_18;
    int32_t bit_index_20;
    uint8_t pad_24[0x04];
    uint64_t source_28;
    uint64_t source_30;
    uint64_t mask_src_38;
    uint64_t out_mask_40;        /* +0x40 */
    uint64_t out_elem_48;
    int32_t selector_50;
    uint8_t pad_54[0x04];
    uint64_t src_58;
    uint64_t src_60;
    uint64_t src_68;
    uint64_t src_70;
    uint64_t src_78;
    uint64_t src_80;
    uint64_t src_88;
};

struct c_properties_element_container {
    uint64_t vtable_00;
    uint64_t str_ptr_08;         /* +0x08 child string vector head */
    int32_t count_10;            /* +0x10 */
    int32_t head_14;             /* +0x14 */
    int32_t cap_18;              /* +0x18 */
    uint8_t pad_1c[0x04];
    uint64_t next_20;            /* +0x20 */
};

/* toolshelf builds: value floats at +0x58/+0x5c feed the child ctor chain */
struct c_camera_toolshelf_build {
    uint64_t vtable_00;
    uint8_t pad_08[0x50];
    float f_58;
    float f_5c;
    uint64_t elem_60;
    uint64_t elem_68;
    uint64_t elem_70;
    uint64_t elem_78;
    uint64_t elem_80;
    uint64_t elem_88;
    uint64_t elem_90;
    uint64_t elem_98;
    uint64_t elem_a0;
    uint64_t elem_a8;
};

/* editor widget dtors: base 0x1401e0530 + sized-delete; sizes from sized-delete edx */
struct c_editor_widget_box_head {
    uint64_t vtable_00;
    uint64_t str_ptr_08;
    int32_t len_10;
    uint8_t pad_14[0x04];
    uint64_t head_18;
    uint64_t head_20;
};

/* microprocessor component property value objects (slider/toggle/number/text + output families; v40 serialise str fields, v104 label builds, v128 string copy-out, v80/v120 value syncs):
   slider object ~0xe8 (sized-delete edx=0xe8 in v32), toggle ~0xb0 (edx=0xb0), number ~0xa0 (edx=0xa0),
   output_number ~0xe8 (edx=0xe8), output_bool ~0xb0-members. Shared head fields below are the
   union of offsets read by the 36 bodies decompiled this session; families differ in which are live. */
struct c_microprocessor_component_property_head {
    uint64_t vtable_00;
    uint8_t pad_08[0x70];
    uint64_t str_78;          /* +0x78 name/min source string (ptr), len +0x80 */
    int32_t len_80;           /* +0x80 */
    int32_t len_84;           /* +0x84 */
    uint64_t str_88;          /* +0x88 (on-label / min / value str), len +0x90 */
    int32_t len_90;           /* +0x90 */
    float f_94;               /* +0x94 min (slider) / float pad */
    float f_98;               /* +0x98 min-value float (slider) / value dword (number) */
    uint64_t str_a0;          /* +0xa0 max / toggle byte +0xa8 alias region */
    uint64_t elem_a8;         /* +0xa8 toggle state byte / slider value byte region */
    float f_b0;               /* +0xb0 max float (slider) */
    float pad_b4;             /* +0xb4 pad to elem_b8 */
    uint64_t elem_b8;         /* +0xb8 rounding element */
    uint64_t elem_c0;         /* +0xc0 (gap) */
    uint64_t str_c8;          /* +0xc8 (slider rounding value ptr) */
    uint64_t str_d0;          /* +0xd0 (slider/toggle/text value str), len +0xd8/+0xdc */
    int32_t len_d8;           /* +0xd8 */
    int32_t len_dc;           /* +0xdc */
    float value_e0;           /* +0xe0 slider value float (clamped in v40) */
};
