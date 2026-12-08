/* Worker G types: Lua scripting (c_lua_script and helpers). Offsets from disasm 2026-12-08. */

struct storm_lua_str_entry16 {
  char* s;              /* +0x00 string buffer (owned) */
  uint32_t len;         /* +0x08 length (pw_msvc_string size field offset) */
  uint32_t reserved_0c; /* +0x0c unused in observed reads */
};

struct storm_lua_str_ring {
  storm_lua_str_entry16* buf; /* +0x00 */
  uint32_t capacity;          /* +0x08 ring capacity (divisor in loops; power-of-two not required, div used) */
  uint32_t head;              /* +0x0c */
  uint32_t count;             /* +0x10 */
};

struct storm_lua_arg_value {
  int32_t kind;               /* +0x00: 0=number(double@+0x88) 1=int64@+0x90 2=string@+0xa0 3=bool byte@+0xb0 4=int64@+0x98 5=matrix table (doubles@+0x08) */
  uint32_t reserved_04;       /* +0x04 */
  double matrix[16];          /* +0x08..+0x88 kind5 only; push_back inits diagonal-ish entries +0x08/+0x30/+0x58/+0x80 to 1.0 */
  double number;              /* +0x88 kind0 payload (overlaps matrix end) */
  int64_t int_at_90;          /* +0x90 kind1 payload */
  int64_t int_at_98;          /* +0x98 kind4 payload */
  /* +0xa0 pw_msvc_string (size 0x20), kind2 payload; its 3rd qword at +0xb0 overlaps kind3 bool byte */
  char* str_buf;              /* +0xa0 */
  uint64_t str_len;           /* +0xa8 */
  uint64_t str_cap_or_sso;    /* +0xb0: kind3 reads low byte here as bool */
};                            /* total 0xb8 (184) bytes */

struct storm_lua_arg_queue {
  storm_lua_arg_value* buf;   /* +0x00 */
  uint32_t capacity;          /* +0x08 */
  uint32_t head;              /* +0x0c */
  uint32_t count;             /* +0x10 */
};

struct storm_lua_script {
  void* vtable;               /* +0x00 c_lua_script_vtable 0x140b7c028 for base */
  void* lua_state;            /* +0x08 lua_State* (0 = closed) */
  storm_lua_str_ring msg_ring;/* +0x10 queued chat/error strings (16B entries) */
};                            /* size >= 0x28; derived classes add state fields after */

struct storm_str16 {          /* 16B string used by chat nodes + lua ring entries */
  char* buf;                  /* +0x00 */
  uint32_t len;               /* +0x08 byte length (memcpy count in 0x14022b6e0) */
  uint32_t cap;               /* +0x0c reserve capacity passed to 0x14017ca10 */
};                            /* total 0x10 */

struct storm_chat_message_node {
  /* CORRECTED 2026-12-08 22:47: strings are storm_str16 at +0x10/+0x20 (not
     pw_msvc_string 0x20). Evidence: alloc/init/copy in 0x14022b6e0 and
     construct in 0x140228d66; serialize slot0 0x14021dc30 exchanges both
     storm_str16 fields with the network stream via 0x1401889c0. */
  void* vtable;               /* +0x00 0x140b4d678 c_server_to_client_event_chat_message (1 slot: serialize) */
  uint64_t type_id;           /* +0x08 event type id, =1 for chat (set at alloc 0x14022b713) */
  storm_str16 text;           /* +0x10 copied from enqueue arg3 (r8) */
  storm_str16 sender;         /* +0x20 copied from enqueue arg2 (rdx) */
};                            /* total 0x30 */

struct storm_net_stream {
  /* Stream object used by 0x140228c00 / 0x1401889c0 (offsets observed). */
  void* pad_00;
  uint8_t* cursor;            /* +0x08 read/write cursor */
  uint32_t remaining;         /* +0x10 bytes remaining (decremented per u32/string) */
  uint8_t mode;               /* +0x14: 0=read, 1=write (0x140228c00 entry test cmp $1) */
};

struct storm_ptr_ring16 {     /* ring header at session+0x18 etc. (enqueue 0x14022b6e0 push) */
  void** buf;                 /* +0x00 */
  uint32_t capacity;          /* +0x08 */
  uint32_t tail;              /* +0x0c */
  uint32_t head;              /* +0x10 monotonic push counter; index=(tail-1+head)%cap stored at head-1 */
};                            /* total 0x14 */

struct storm_lua_script_ctx_scene {
  /* Subobject passed as rcx to 0x14032f0f0 (at c_scene_vehicle_component_lua+0x148).
     First 0x20 bytes are storm_lua_script (ring at +0x10). */
  storm_lua_script base;      /* +0x00 */
  uint8_t pad_20[0x48];       /* +0x20..+0x68 */
  int32_t state;              /* +0x68: 0=unresolved 2=onTick call failed 5=reset/clear pending */
  uint8_t dirty;              /* +0x6c: 0=needs broadcast pass, 1=broadcast done */
  uint8_t pad_6d[3];
  int32_t resolve_time_ms;    /* +0x70 time_ms_since_start at resolve attempt */
};

struct storm_lua_script_ctx_playlist {
  storm_lua_script base;      /* +0x00 */
  uint8_t pad_20[0x58];       /* +0x20..+0x78 */
  int32_t state;              /* +0x78: same state machine as scene ctx */
  uint8_t dirty;              /* +0x7c */
  uint8_t pad_7d[3];
  int32_t resolve_time_ms;    /* +0x80 */
};

struct storm_microprocessor_lua_script {
  /* c_microprocessor_lua_script (vtable 0x140b7a3b8, 4 slots). Own lua_State at +8
     in base storm_lua_script layout is NOT assumed here; observed fields: */
  void* vtable;               /* +0x00 */
  void* lua_state;            /* +0x08 closed via slot1 0x1402e71c0 */
  storm_lua_str_ring pool_ring;  /* +0x28: {ptr@+0x28,cap@+0x30,head@+0x34,count@+0x38} */
  void* child_buf;            /* +0x40 ring of child/script objects (ptr-sized entries) */
  uint32_t child_cap;         /* +0x48 */
  uint32_t child_head;        /* +0x4c */
  uint32_t child_count;       /* +0x50 */
  int32_t last_register_ms;   /* +0x58 time_ms stored on register in 0x1402e7250 */
};
