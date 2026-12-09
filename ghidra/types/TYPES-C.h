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
   stored at settings_view+0xd0. The key-action table is EMBEDDED at +0xb0:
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
   element pointer and stores it at +0x58. */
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
    void *child_68;          /* +0x68 settings root ([menu+0xbdbb8] copied from here at 0x14083ab65) */
    void *child_70;          /* +0x70 fade target child ([child+0xc] written in virtual_24) */
    void *child_78;          /* +0x78 fade target child */
    uint8_t opaque_80[0x18]; /* +0x80..0x97 */
    void *child_98;          /* +0x98 fade target child */
    uint8_t opaque_a0[0x60]; /* +0xa0..0xff */
    void *child_100;         /* +0x100 fade target child */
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
