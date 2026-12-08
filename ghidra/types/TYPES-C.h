/* Worker C types: UI / menus / settings / input layouts recovered from stormworks64.exe
   (image base 0x140000000). Plain C, offsets in comments. Unknown spans are explicit
   padding so sizes/offsets stay honest. Evidence: r2 pdc/pdf in /root/stormworks-re/worker-C/. */

/* Keybinding action table entry, 0x58 bytes. Array base is
   [c_ui_main_menu_settings_view + 0xb8]; every scan in
   c_ui_main_menu_settings_view::key_target::virtual_160 (0x1406ef250) is hardcoded
   to at most 0x87 (135) entries, stride 0x58. */
struct c_ui_key_action_entry {
    int32_t field_00;        /* +0x00 compared against selected entry field_14 in scan at 0x1406ef311 */
    uint8_t field_04[0xc];   /* +0x04..0x0f unknown */
    int32_t index_10;        /* +0x10 own index: selected entry [sel+0x10] used as array index at 0x1406ef2d9 */
    int32_t category_14;     /* +0x14 == 9 selects the +0x28-only scan variant (0x1406ef2c1) */
    const char *name_18;     /* +0x18 action name, appended via 0x1409a1120 at 0x1406ef395 */
    int32_t name_len_20;     /* +0x20 length of name_18 */
    uint8_t field_24[4];     /* +0x24 unknown */
    int32_t bound_key_28;    /* +0x28 bound keycode; displaced duplicate cleared to 106 (0x6a) at 0x1406ef518 */
    uint8_t field_2c[4];     /* +0x2c unknown */
    int32_t bound_kind_30;   /* +0x30 written 9 on assign (0x1406ef533) and on duplicate-clear (0x1406ef51f) */
    uint8_t field_34[0x24];  /* +0x34..0x57 unknown; sizeof = 0x58 */
};

/* Settings view fields touched by the key-capture handler at 0x1406ef250.
   Only the evidenced offsets are named; everything before +0x58 is opaque here. */
struct c_ui_settings_key_ctx {
    uint8_t opaque_00[0x58];       /* +0x00..0x57; vptr at +0x00 (virtual_160 is vtable slot +0xa0) */
    void *callable_58;             /* +0x58 invoked as call [this+0x58] with rcx=arg2, rdx=[this+0x60] after a successful assign, 0x1406ef55c */
    void *callable_ctx_60;         /* +0x60 context passed to callable_58 */
    uint8_t opaque_68[8];          /* +0x68..0x6f */
    void *label_elem_70;           /* +0x70 text element set via 0x140246f00; colour 0xff0000dc applied at its +0x68 via 0x140246fd0 */
    void *label_elem_78;           /* +0x78 text element set via 0x140246f00 with language id 966 (duplicate-key path) */
    uint8_t opaque_80[8];          /* +0x80..0x87 */
    int32_t listening_88;          /* +0x88 capture-active flag; gate cmp [this+0x88],1 at 0x1406ef279, cleared on assign/cancel */
    uint8_t opaque_8c[4];          /* +0x8c..0x8f */
    void *selected_elem_90;        /* +0x90 selected key element; its +0x58 is the c_ui_key_action_entry*, its +0x6c byte is cleared on assign/cancel; nulled at 0x1406ef547 */
    int32_t last_key_98;           /* +0x98 last displayed bound keycode; != new-key guard at 0x1406ef340, set at 0x1406ef34d */
    uint8_t opaque_9c[0x1c];       /* +0x9c..0xb7 */
    struct c_ui_key_action_entry *key_table_b8; /* +0xb8 array base (r9 in 0x1406ef250); allocation site not yet found */
};

/* HUD stats element (c_ui_element_hud_stats). virtual_8 (0x1405c32e0) is build-only;
   virtual_24 (0x1405c39c0) is the per-frame update. Children vector at this+0x30
   (begin +0x30, count +0x38, capacity +0x40; growth max(count*2, 0x20) via 0x1408e2260). */
struct c_ui_element_hud_stats {
    uint8_t opaque_00[0x30];
    void **children_30;      /* +0x30 child element pointer array */
    int32_t child_count_38;  /* +0x38 */
    int32_t field_3c;        /* +0x3c used in growth index math in virtual_8 */
    int32_t child_cap_40;    /* +0x40 */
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
    void *text_container_30; /* +0x30 container passed to 0x1408f4750 together with the text element */
    uint8_t opaque_38[0x20]; /* +0x38..0x57 */
    void *waypoint_elem_58;  /* +0x58 0x90 alloc, element name "waypoint" (0x140aff2f0) */
    void *circle_elem_60;    /* +0x60 0x90 alloc, element name "circle" (0x140aff318) */
    void *playercircle_elem_68; /* +0x68 0x60 alloc, element name "playercircle" (0x140aff2b8) */
    void *text_elem_70;      /* +0x70 0xc8 alloc; its +0x20 points back to this */
    const char *text_78;     /* +0x78 text string pointer copied into text_elem_70 */
    int32_t text_len_80;     /* +0x80 text length */
    uint8_t opaque_84[0x38]; /* +0x84..0xbb */
    int32_t colour_bc;       /* +0xbc passed into child constructors */
    int32_t colour_c0;       /* +0xc0 passed into child constructors */
};

/* Main-menu application state (c_application_state_menu, at least 0xbdcf8 bytes).
   Only offsets evidenced by virtual_16/40/176 are named. */
struct c_application_state_menu_tail {
    uint8_t opaque_00[0xbd750];
    uint8_t menu_ctx_bd750[0x460]; /* +0xbd750 embedded context passed as arg2 to most UI calls in virtual_40/176 */
    void *ui_root_bdbb0;     /* +0xbdbb0 main menu UI root; children at +0x68/+0x78/+0x88/+0x90/+0xa0/+0xb0/+0xe0/+0xe8 */
    void *settings_root_bdbb8; /* +0xbdbb8 settings/audio root; slider chain via +0xc8 then +0x70/+0x78/+0x80/+0x88/+0x90 */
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
