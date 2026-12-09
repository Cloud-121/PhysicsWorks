# Worker J progress log (core entity/component storage: ring-array containers)

(Append dated entries below, oldest first. See GOAL.md for format and rules. Canonical
path per FOCUS.md is this file at repo root; worker-J/PROGRESS-J.md is a symlink to it.)

## 2026-12-08 23:04 UTC
- What I looked at: FOCUS.md, GOAL.md, game/stormworks64_rea_analysis.md, full PROGRESS-B.md
  (incl. B's 22:55 r2 session appended in parallel), SYMBOLS-B/G, TYPES-B/G. No REA/Ghidra
  (light worker by design). Fresh radare2 `aaa` runs only (4 invocations; scratch dumps in
  worker-J/scratch/pdf_*.txt, axt_*.txt, afl.json — 13,469 functions). Targets from B:
  probe helpers 0x140324a70/a50/a30/c80, string helpers 0x14017ca10/0x1409a1120/0x14017b4a0,
  insert 0x1401d6d70, modular_engine virtual_24 @ 0x140444080 (full pdf dumped, 9,020 lines),
  plus their neighbours (grow family 0x1408e12xx-0x1408e19xx, 0x140324850/f60/fa0,
  pd slices of force_emitter/lua/transmission_line virtual_24/576/8).

- Concrete findings:
  1. CORRECTION — there is NO key hash and NO open addressing in this "component hash
     table". The underlying container is a circular (ring) array, proven by its resize
     function `slot_array_resize_24` @ 0x1408e1930 (270 B, 145 call sites / 76 functions):
     fields are entries*@+0x00, capacity u32@+0x08, head u32@+0x0c, count u32@+0x10
     (struct is 0x18 B; +0x14 field unused by every function examined). Resize allocates
     newcap*24 B, memcpy's the wrapped segment [head, head+count) — one memcpy if
     head+count<=oldcap @0x1408e19e2, two memcpy's if it wraps @0x1408e199f-0x1408e19d6 —
     frees the old array, sets head=0 @0x1408e19f5 and capacity=newcap. So valid entries
     occupy a contiguous ring segment starting at `head`; "probing" is a bounded linear
     scan of that segment, slot=(head+i)%capacity, i<count, with an unsigned `div` by
     capacity on EVERY iteration (0x140324b14/0x140324ce4 in helpers; 90x `div ecx` in
     modular_engine). Worker G independently found the same ring layout
     {buf,cap@+8,head@+0xc,count@+0x10} (SYMBOLS-G line 65).
  2. Container header (0x18 B, embedded by value) and its instantiations in the vehicle
     body/owner object = `[component+0x58]` (setter evidence: force_emitter virtual_8
     @ 0x1403403f0 stores arg2->[rcx+0x58] and copies [arg2+0x85c]->[this+0x268]):
     - owner+0x78: 64-B entries. Lookup `component_table_find_slot` @ 0x140324a70
       (498 B, 372 call sites in 58 functions: 348 sites in `c_scene_vehicle_component_*.virtual_24`
       across 57 classes, 18 in virtual_8, rest wrappers/virtual_576; axt_140324a70.txt).
       Entry fields read: code u32@+0x2c (switch 0..5, jump table 0x140324c64),
       key_a u32@+0x30, key_b/type u32@+0x34. Match: entry+0x34==arg4 AND
       (arg4 not in {2,3,4} -> entry+0x30==arg3) AND (stack_flag!=0 && arg4 in {2,3} ->
       computed_code(entry+0x2c, owner byte+0x40 bits 1/2)==stack_arg6); arg2 = skip-nth-
       match countdown (@0x140324c0d-0x140324c12). Wrappers: 0x140324a30 (27 B, flag=0,
       code=0; 1 site), 0x140324a50 (29 B, skip=0, flag=1, code=caller arg; 4 sites).
       Sign-vector helpers 0x140324f60 (27 xrefs)/0x140324fa0 (97 xrefs, reads
       [owner+0x40]) compute (+/-1,+/-1,+/-1) from flag bits 0/1/2 — the same remap the
       switch in a70 applies, i.e. entry+0x2c is a direction/face code remapped by owner
       orientation flags (exact 6-case remap table not fully decoded; see Next step).
       Call pattern (verified in force_emitter v24 @0x140340410, lua v8 @0x14033a607,
       transmission_line v576 @0x1403280f0, modular_engine cases): caller loads
       owner=[this+0x58], calls a70(owner, skip, key_a, type, flag, code) once per needed
       slot and caches the returned entry pointer into component fields (e.g.
       force_emitter [this+0x168]/[this+0x188]; modular_engine +0x550/+0x530/...).
     - owner+0x90: 96-B entries. Lookup `component_table_find_by_name_pair` @ 0x140324c80
       (230 B, ONLY 10 call sites, all in modular_engine virtual_24): entry+0x40
       (len u32) == len(name_a str16) && memcmp(entry+0x38 ptr, name_a)==0
       (0x1409a1850, 198 B word-wise memcmp, 866 xrefs per B) && entry+0x50 == len(name_b)
       && memcmp(entry+0x48, name_b)==0 && entry+0x58 (type u32) == arg4. Entries'
       +0x00..0x37 prefix is never read by any examined function (open question).
     - owner+0xa8: 60-B entries (int3@+0x00, byte@+0x0c bit0). Only consumer found:
       `slot_array60_bounds_accumulate` @ 0x140324850 (467 B, 7 sites / 5 functions, all
       component-editor): same ring scan (entries [arg+0xa8], cap@+0xb0, head@+0xb4,
       count@+0xb8; imul slot*0x3c @0x1403248eb), accumulates entry int3s into owner
       bbox pairs at +0xc0..+0xec (second pair gated by entry byte+0x0c bit0).
     Containers stride 0x18 (+0x78 -> +0x90 -> +0xa8); a possible +0x60 container was NOT
     confirmed (no examined function reads owner+0x60 as a ring header; do not assume).
  3. Insert/append semantics (entry-24 instantiation, NOT the vehicle containers):
     `slot_array24_insert_string_int` @ 0x1401d6d70 (191 B, 404 call sites, ALL inside
     c_game_state_simulation.virtual_8 @ 0x1407a2e40): container at arg1+0x48; if
     count==capacity, resize to max(2*cap, 0x20) via 0x1408e1930; then count++ and
     slot=((head-1)+count)%capacity @0x1401d6db8-0x1401d6dc1 — i.e. plain append at the
     ring tail; key (arg2, stored @entry+0x10) is NEVER hashed and duplicates are NEVER
     checked before appending (no probe loop in the function). Entry (24 B) =
     {storm_str16 str@+0x00 (zeroed @0x1401d6dd6, reset via 0x14017b550, filled from
     arg3 str16: reserve to arg3.cap@+0x0c, memcpy len+1 @0x1401d6e06, len copied,
     arg3 buffer freed @0x1401d6e19 — move-like), int32 key@+0x10, pad@+0x14}.
     Same append formula inlined the same way in lua v8 @0x14033a650-0x14033a689
     (entry-32 variant: slot shl 5, grow via 0x1408e13a0) — inserts are usually inlined
     at call sites with a per-entry-size grow helper.
  4. Resize/grow family (all 255-270 B, identical logic: alloc(cap*T) via 0x1409b6adc,
     copy wrapped segment, free old via 0x1409b6ac0, head=0, capacity=new,
     0 frees and nulls): 0x1408e14a0 T=16 (shl 4), 0x1408e1930 T=24 (*3<<3, 145 sites/76 fns),
     0x1408e13a0 T=32 (shl 5, 112 xrefs), 0x1408e1820 T=36 (*9<<2), 0x1408e1290 T=40 (*5<<3).
     0x1408e15a0/0x1408e16d0 did NOT match this shape (different template; not decoded).
     No T=64/T=96/T=60 grow was identified this session (vehicle containers are probably
     bulk-filled at vehicle load; their grow may be inlined or in the unexamined
     0x1408e1a40/0x1408e1bb0/0x1408e1d20 neighbours — Next step).
  5. The game string type in these entries is NOT MSVC std::string: it is the 16-B
     `storm_str16` {char* buf@+0x00, u32 len@+0x08, u32 cap@+0x0c} (matches TYPES-G).
     Helpers: `pw_str_reserve` @ 0x14017ca10 (103 B, 13,748 xrefs: cap starts 0x20,
     doubles until >=needed, realloc 0x1409b6b5c / alloc 0x1409b6adc),
     `pw_str_assign_cstr` @ 0x14017b4a0 (116 B, 5,030 xrefs: strlen loop + reserve +
     memcpy 0x1409a1120), reset @ 0x14017b550 (97 B, 2,507 xrefs: ensure cap>=0x20
     alloc, buf[0]=0, len=0). 0x1409a1120 is CRT memcpy (1,626 B, 14,515 xrefs).
  6. Modular-engine duplication quantified per case (own count from pdf dump,
     agrees with B's 22:55 count): virtual_24 @ 0x140444080 has 90 inlined copies of the
     c80 ring scan (90 `div ecx`, 90 entry96 lea, 90 cmp [entry+0x58], 180 memcmp,
     180 reserve+memcpy string builds, 169 frees) vs 10 real c80 calls, 29 a70 calls,
     4 a50, 1 a30. Discriminator compares: type==0 via eax-after-memcmp 38x, imm 2 46x,
     imm 1 6x. Variant id = [owner+0x2cc0] u32 (29 cases). Per-case B-probes:
     case23=15, case18=10, case17=9, cases22/27=7, cases0/19/25=6, case1/4=5, rest 0-2;
     cases 11-16 use the c80 helper path (1-3 calls each) + 0x14017b4a0 string builds.
     47 distinct name literals (200 refs): crankshaft/cylinder/manifold/belt families
     (belt_a..belt_n) etc. Each manual probe heap-allocates BOTH temp strings
     (reserve+memcpy) and frees them after the scan — per invocation of virtual_24.
     NOTE on B's wording: B calls this an "open-addressing hash table keyed by name+type";
     per finding 1 the table is a ring array scanned linearly — keys only affect the
     comparisons, never the slot index. The perf conclusion is unchanged (worse: full
     O(count) scan + div per step, no hash shortcut to exploit).
  7. Who writes `head` (nonzero)? Only resize writes head=0 (@0x1408e19f5 and family);
     examined inserts/lookups never write head except via resize. Initial head for the
     vehicle containers (owner+0x78/+0x90) must be set by the vehicle loader/builder
     (not examined) or is always 0 in practice — if always 0, the div-mod per iteration
     is pure waste (slot==i until wrap) and a plain for-i loop is equivalent.
  8. Naming: aligned a70/c80/a30/a50 names with B's SYMBOLS-B.txt
     (component_table_find_slot / _find_by_name_pair / component_slot_find_default /
     _by_type) — same addresses, no new conflict; corrected only the evidence text
     (ring scan, not hash) in SYMBOLS-J.txt. Owner class RTTI name not recovered
     (strings shows .?AUc_scene_vehicle_component_base@@ and nested
     threaded_tick_task@c_scene_vehicle_body@@, but no plain c_scene_vehicle_body
     TypeDescriptor string found by `strings` grep) — referred to neutrally as "owner".

- Proposed fixes (not applied; for B/human, J lane is analysis only):
  - Modular-engine virtual_24: replace the 90 inlined c80 scans with calls to the
    existing helper @ 0x140324c80 (as B proposes), AND cache resolved entry pointers:
    variant id ([owner+0x2cc0]) and the containers change only on vehicle (re)build, so
    resolution can be memoised per component instead of re-scanning + allocating 2 temp
    strings per probe per call. Expected removal per call (worst case 23): 15 scans *
    (2 allocs + 2 memcpys + up-to-count_B div/mod steps + up-to-2 memcmps/step).
  - All ring scans (a70 @0x140324b14, c80 @0x140324ce4, 850 @0x1403248db, modular inlines):
    replace per-iteration `div` with wrap-once iteration (i from head, single
    `if slot==cap slot=0`) or power-of-two masking if capacities are rounded up at
    construction (insert grows by doubling/min 0x20, so cap is NOT guaranteed pow2 after
    a resize-to-arbitrary-capacity path — verify loader capacities before masking).
  - a70 calls (372 sites): most pass skip=0/type/key constants and re-scan from head per
    component; if virtual_24 runs per tick, caching (owner,type,key,code)->entry per
    component (as callers already cache the returned pointer in fields) and invalidating
    on container resize/head change removes the dominant repeat cost game-wide.
  - Do NOT "fix" by adding a key hash: insert appends in ring order and lookups rely on
    scan order + nth-match semantics (a70 arg2); a hash index must preserve
    first-match/nth-match ordering or callers' cached slots change meaning.

- Exact next step (J lane): (1) Find who fills owner containers +0x78 (T=64) and +0x90
  (T=96) at vehicle load — search for writes to [reg+0xa0] increase / memcpy of 96-B
  entries / storm_str16 assigns at +0x38/+0x48 followed by store [entry+0x58]; candidate
  area: vehicle_load_and_validate @ 0x1405ddc50 (B: decompile fails in Ghidra; use r2 pdf
  slices) and its callees. This also settles who sets head and whether caps are pow2.
  (2) Check grow neighbours 0x1408e1a40 (366 B), 0x1408e1bb0 (366 B), 0x1408e1d20 (1,030 B)
  for T=64/96/60 resize instantiations. (3) Decode a70's direction remap exactly
  (switch @0x140324b3b-0x140324be9 x owner byte+0x40 bits) using 0x140324fa0 as oracle.
  (4) Entry-B prefix +0x00..0x37 and entry-A prefix +0x00..0x2b layouts (readers
  elsewhere: grep pdf dumps of a70/a50 callers' subsequent field accesses).
  Scratch: worker-J/scratch/ (pdf_*, axt_*, pd_*, afl.json, dump*.r2). Symbols:
  symbols/SYMBOLS-J.txt; types: types/TYPES-J.h.

## 2026-12-08 23:13 UTC
- What I looked at: Prior J entry's next steps (1)-(4). Fresh radare2 `aaa` (1 invocation,
  scratch/dump5.r2): pdf of resize neighbours 0x1408e1a40/0x1408e1bb0/0x1408e1d20/
  0x1408e2260, switch-table bytes @0x140324c64, pdf of vehicle_load_and_validate
  @0x1405ddc50 (17,460 B, 4,402 lines dumped) + neighbour 0x1405dda10, axt for all.
  Re-read a70/f60/fa0 pdfs from prior session. Then ONE full objdump disassembly
  (scratch/objdump_intel.txt, 2.7M insns; deleted after use to save scratch space,
  catalog retained in scratch/resize_catalog.txt) grouped by afl.json ranges for:
  (a) resize-shape census, (b) T=64/96/60 resize call-site census + lea/mov-rcx origin
  tracing, (c) same-base triple-store scan for owner+0x78/0x90/0xa8 assignments,
  (d) entry-construction feature scan (+0x38/+0x48 str16 + store +0x58 + pw_str_assign).

- Concrete findings:
  1. a70 DIRECTION REMAP FULLY DECODED (prior next step 3). Switch table bytes
     @0x140324c64 (pxd verified): [0x324b97, 0x324b3b, 0x324b4c, 0x324b64,
     0x324b89, 0x324b90] = default/case0, case1..case5. Setup @0x140324aea-0x140324b07:
     F=[owner+0x40]; r14=F&2, r15=F&4, var_50h = 2*((~F)&1)-1 (bit0). Each case builds
     an axis pair (ecx,edx) in {-1,0,1}, negates ecx if bit1 set, edx if bit2 set,
     then maps to computed code. Resulting table (bit = the pair's own flag bit only;
     other bits ignored):
       entry code 0 (and >5/default @0x140324b97): bit0=0->0, bit0=1->1
       entry code 1 (@0x140324b3b):                 bit0=0->1, bit0=1->0
       entry code 2 (@0x140324b4c):                 bit1=0->2, bit1=1->3
       entry code 3 (@0x140324b64):                 bit1=0->3, bit1=1->2
       entry code 4 (@0x140324b89):                 bit2=0->4, bit2=1->5
       entry code 5 (@0x140324b90):                 bit2=0->5, bit2=1->4
     i.e. codes (0,1),(2,3),(4,5) are the +/- faces of axes 0,1,2; owner flip byte
     bit i swaps axis i's pair. Sign helpers are the same bits as signs:
     direction_signs_from_flag_byte @0x140324f60 / _from_owner_flags @0x140324fa0
     write out[i] = (F>>i &1) ? -1 : +1 (bit0: lea [rax*2-1] @0x140324f76 with
     rax=(~F)&1; bit1/bit2: cmova to -1 @0x140324f82/0x140324f8f). SYMBOLS-J corrected.
     Implication for B's caching fix: a cached (owner,type,key,code)->entry is only
     valid while [owner+0x40]'s relevant bit is unchanged; the computed-code check
     only runs when apply_code_check!=0 && type in {2,3} (a70 @0x140324a8e-0x140324a9e).
  2. Grow-neighbour check NEGATIVE, but full resize census found (prior next step 2):
     0x1408e1a40 (366 B) and 0x1408e1bb0 (366 B) are NOT resizes - they are UI dropdown
     prev/next selection helpers (only 2 sites each, in c_ui_element_dropdown_list_
     enum_e_logic_node_type_.virtual_160/184 @0x14089efxx/0x14089f0xx; the pair differ
     only in index math: 1a40 `eax=(cap-1)+slot` @0x1408e1a6d vs 1bb0 `eax=slot+1`);
     0x1408e1d20 (1,030 B) is the same UI dropdown's case-insensitive string search
     (lowercases A-Z @0x1408e1dd0, appends via pw_str_reserve 0x14017ca10; sites
     virtual_152 @0x14089eed6, virtual_160 @0x14089f0d4). Shape census over the whole
     binary (alloc 0x1409b6adc + >=2 memcpy 0x1409a1120 + free 0x1409b6ac0 + head=0
     store + cap@+8, <600 B) found 53 resize instantiations, all in 0x1408e1290..
     0x1408f1500 (full list scratch/resize_catalog.txt). Verified by reading the size
     arithmetic at the alloc call: T=64 @0x1408e3b40 (255 B, `shl rcx,6`
     @0x1408e3b69), T=96 @0x1408e5060 (266 B, `lea [rsi+rsi*2]`+`shl 5`
     @0x1408e5082), T=60 @0x1408e3f60 (247 B, `imul rcx,rsi,0x3c` @0x1408e3f82),
     T=8 @0x1408e2260 (253 B, 3,065 xrefs), T=56 @0x1408e2470 (247 B, `imul 0x38`),
     T=72 @0x1408e2360 (270 B), T=1 @0x1408eb5b0 (235 B, size passed unscaled),
     T=2 @0x1408ed3d0 (246 B, `add rcx,rcx`; 320 sites/12 funcs). Three computed
     values (T=952?/1504?/9776?) are unverified and probably misparsed - flagged in
     catalog, not symbolled.
  3. Vehicle owner-ring filler NOT found via resize - strong negative evidence
     (prior next step 1, partial). T=96 resize census: only 13 sites/12 funcs; the
     ring rcx is lea [reg+0x38] (x3), lea [reg+0x48] (x2), or a mov-reg whose traced
     definition is lea [rcx+0x48] @0x14030d1fc, lea [r13+0xe8] @0x1406254e5,
     lea [rdi+0x17e8] @0x140875bc5, a stack slot [rsp+0xa8] @0x1408fdbe4, or an arg
     passthrough - NEVER lea [owner+0x90]. T=64 census: 44 sites/25 funcs; lea offsets
     seen are +0x58 (0x1403be127/2d5, stack-local ring in 0x1403bc5e0), +0x28
     (0x1403c3355/3580), rsp/rbp locals, standalone ring objects (e.g. 9 sites in
     0x1405e3f80 on ring-in-rbx with float entry fields +0x1c..+0x3c - a different
     T=64 ring) - NEVER lea [owner+0x78]. T=60 census: 5 sites (editor 0x1408701d0
     stack ring @0x1408717e2, 0x14066fcb0, helpers 0x140675a50/0x1408caea0/0x1408caf70).
     vehicle_load_and_validate @0x1405ddc50 itself (sole caller 0x1405d8960
     @0x1405d9411) calls only T=8 x9, T=56 x4 (@0x1405ddf72/0x1405df9f9/0x1405dfe6c/
     0x1405e01fd), T=32 x1, T=4 x2; its +0x78/+0x90/+0xa8 accesses are stack locals
     ([rbp+0x78..] zeroed then T=8 ring ops @0x1405de492-0x1405de5c2) or unrelated
     structs. Its neighbour 0x1405dda10 (562 B, called 3x from 0x1405d9209 region)
     is a bbox-overlap merge over pointer rings (entries are ptrs, doubles at
     +0x80..+0xa8 compared @0x1405dda86-0x1405ddb12, removes via calls
     0x1405e36c0/0x1405e38e0, shrinks via T=8 resize 0x1408e2260) - not the filler.
     Same-base triple-store scan ([reg+0x90]+[reg+0x98]+[reg+0xa0] stores in one
     function) returned only struct-zeroing constructors; the one assign-adjacent hit
     0x14023e580 is a false positive (lea [rdi+0x78] is a storm_str16 field passed to
     pw_str_assign_cstr @0x14023e600, followed by zeroing +0x88..+0xb0). Feature scan
     top hit 0x14057da40 is build_tile_placement_table (worker E) - false positive.
     Conclusion: the vehicle named96/slots64 rings are most likely bulk-filled at
     load (exact-size alloc + direct entry stores, no resize call), or grown through
     a generic push helper with the ring pointer sourced from a table (embed offset
     never materialises at the resize site). Head/cap question (prior finding 7)
     remains open but is now tied to finding that bulk-fill code.
  4. A generic T=96 append helper exists but is heterogeneous: ring96_append_entry_init
     @0x1408bbf00 (139 B, 2 sites: 0x1404e7872 in 0x1404e7690 rcx=[rsp+0x58],
     0x1404e7df1 in 0x1404e7c70 rcx=r12) grows via T=96 resize to max(2*cap,0x20),
     appends at ((head-1)+newcount)%cap (div @0x1408bbf44), zeroes entry+0x00..0x1f,
     calls ctor 0x140176860(entry+0x20) - which calls 0x140175500 on three 12-B
     subobjects (stride 0xc) and sets [entry+0x20]=1.0f, [entry+0x30]=1.0f - then
     sets entry+0x44=-1, +0x48=0, +0x50=0, +0x58=0 and returns entry. That init does
     NOT match vehicle named96 entries (str16 buf/len at +0x38/+0x40 would be left
     uninitialised): T=96 is a generic size, rings of that size hold different
     structs in different subsystems. Do not cite 0x1408bbf00 as the vehicle filler.
     Similar caution for entry-prefix work: the T=64 ring in 0x1405e3f80 has float
     fields at entry+0x1c..+0x3c, also not the vehicle slot64 entry.
  5. Entry64 prefix (+0x00..0x2b) and entry96 prefix (+0x00..0x37) layouts still
     unknown (prior next step 4 NOT done): no examined reader touches them, and the
     two T=64/T=96 rings decoded this session are different structs (finding 4), so
     their prefixes must not be copied into TYPES-J. TYPES-J updated only for:
     flip_flags_40 byte with exact bit semantics, code_2c remap comment, resize
     catalog header. SYMBOLS-J: +12 lines (3 corrected + 9 new: T=64/96/60/8/56/72/
     1/2 resizes + ring96_append_entry_init).

- Proposed fixes (not applied; analysis lane only):
  - No new fix this session. The remap decode (finding 1) removes a correctness risk
    in B's proposed caching: cache keys for component_table_find_slot results must
    include [owner+0x40] (or equivalently the computed code) whenever
    apply_code_check=1 and type in {2,3}; for types 0/1/4 the key/check uses
    entry+0x30 instead and flip bits do not affect matching.

- Exact next step (J lane): (1) Bulk-fill hunt sharpened: search alloc (0x1409b6adc)
  call sites where the size argument is count*96 (`lea [r+r*2]`+`shl 5` or
  `imul 0x60`) or count*64 (`shl 6`) in the vehicle cluster 0x1405dxxxx-0x1405exxxx
  and 0x14048xxxx-0x14049xxxx (c_scene_vehicle_body threaded_tick_task @0x14049a1f0
  neighbourhood), then inspect following stores for [reg+0x90]/[reg+0x98]/[reg+0xa0]
  (named96) or [reg+0x78]/[reg+0x80]/[reg+0x88] (slots64) on one base - this settles
  head (expect 0) and whether caps are exact counts (not pow2). Also trace rcx
  origins at 0x1408bbf00's 2 call sites (r12 in 0x1404e7c70, [rsp+0x58] in
  0x1404e7690) in case a ring-pointer table feeds generic push helpers.
  (2) Entry prefixes: dump full pdf of one a70 caller with post-call field reads
  (e.g. force_emitter virtual_24 @0x140340410 region) and grep reads of
  [cached_entry+0x00..0x2b]; same for c80 callers in modular_engine cases 11-16
  for reads of [entry+0x00..0x37] (scratch/pdf_140444080_modeng_v24.txt already local).
  (3) Verify catalog's three unverified T values at 0x1408e3e50/0x1408efb30/
  0x1408f1500 alloc arithmetic if the catalog is ever symbolled wholesale.
  Scratch: worker-J/scratch/ (dump5.r2, pdf_1408e1a40/1bb0/1d20/2260, pdf_1405ddc50_
  vehicleload.txt, pdf_1405dda10.txt, pxd_140324c64_switch.txt, axt_1408e1*.txt,
  resize_catalog.txt). Symbols: symbols/SYMBOLS-J.txt; types: types/TYPES-J.h.

## 2026-12-08 23:17 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries, full PROGRESS-B.md (incl. 22:55/22:59/
  23:02/23:06/23:11 entries), SYMBOLS-J/TYPES-J, scratch pdfs (force/lua/transmission slices,
  140324320/610/d70/fe0). No REA/Ghidra (light worker). Method this session: targeted objdump
  (-M intel) slices + three streaming whole-binary objdump scans (2,701,442 insns; scripts
  scratch/scan_global.py, scan2.py, scan3.py; outputs global_scan1.txt, resize_sites2.txt,
  scan3.txt) grouped by afl.json functions (try-blocks/size>80k excluded). Targets: prior
  next steps (1) bulk-fill hunt in 0x1405dxxxx-0x1405exxxx + 0x14048xxxx-0x14049xxxx and
  ring96_append rcx origins, (2) entry64/96 prefixes via post-call reads, (3) catalog T values.

- Concrete findings:
  1. Catalog T values VERIFIED (prior next step 3): 0x1408e3e50 `imul rcx,rsi,0x3b8`
     @0x1408e3e72 => T=952; 0x1408efb30 `imul rcx,rsi,0x5e0` @0x1408efb52 => T=1504;
     0x1408f1500 `imul rcx,rsi,0x2630` @0x1408f1522 => T=9776 (scratch obj_T952/T1504/T9776.txt).
     Prior "unverified/misparse" flags removed; values were correct.
  2. ring96_append_entry_init @0x1408bbf00 traced: both call sites forward their OWN arg1
     unchanged (0x1404e7690: spill rcx->[rsp+0x58] @0x1404e76d5, reload @0x1404e786a;
     0x1404e7c70: mov r12,rcx @0x1404e7caa). Ring pointer is caller-supplied; neither caller
     computes lea [reg+0x90]. Not the vehicle filler (consistent with prior session).
  3. BULK-FILL HUNT — NEGATIVE with much stronger coverage (prior next step 1):
     (a) Whole-binary alloc lookback (10-insn window before every call to alloc 0x1409b6adc):
     only 6 sites compute size as count*64 (shl 6) or count*96 (lea [*2]+shl 5) or *0x40/*0x60
     imul — the resize helpers themselves (0x1408e3b40/0x1408e5060) plus three generic
     capacity-set helpers in 0x1408dxxxx (finding 4) and one unrelated site 0x140163d8f.
     Zero `imul .,0x60` allocs exist in the binary. (b) All 72 call sites of
     resize64/resize96/set64a/set64b/set96/append96 censused with 30-insn lookback
     (resize_sites2.txt): ZERO lea [reg+0x90]/[reg+0x78] origins. Embed offsets seen:
     +0x38/+0x48 (x5), +0xe8 (0x1406254e5, grow-if-full append), +0xf8/+0xc8 (0x14067xxxx
     set64a sites), +0x5d0 (0x140671014), +0x17e8/+0x1658/+0x17d0, stack locals, one global
     ring96 at 0x140d01018 (set96 call @0x140278e7b in 0x140278e40). (c) Vehicle-cluster
     slices (0x1405d0000-0x1405f0000, 0x140480000-0x1404b0000 dumped to obj_cluster_*.txt):
     every lea [reg+0x90]/[reg+0x78] examined is a different struct — T8/T56 rings embedded
     at +0x78 (e.g. grow @0x140480a74 via resize56 0x1408e2470; T8 sites @0x140493d0d/
     0x1404950dc), a storm_str16 at +0x90 (@0x1405e3d90 in 0x1405e3cf0), struct copy into
     [rdi+0x78] (@0x1405d0ff6). (d) Same-base triple-store candidates (scan_global) re-filtered:
     0x1405d9450's [rbx+0x78..0xa8] stores are ±DBL_MAX bbox sentinels (0x7fefffffffffffff/
     0xffefffffffffffff @0x1405da45a-0x1405da491) on a bounds struct, not ring headers;
     0x1405186e0/0x1407b6060 etc. are float/timer fields. (e) assign>=2 AND store[+0x58]
     functions: only 6 real hits (vehicle_editor v160, menu x2, character creator, 2 save
     views) — none a vehicle filler.
  4. NEW generic capacity-set helpers (0x1408dxxxx cluster), all heterogeneous entry types:
     slot_array96_setcap_str16_0 @0x1408d2170 (258B, 2 sites): if cap!=newcap free each old
     entry's [entry+0] buf, free array, alloc newcap*96, per entry pw_str_reset_empty(entry)
     (str16@+0x00) + call 0x1401d7b60 on 19 dwords at entry+0x10..+0x5b step 4.
     slot_array64_setcap_float_init @0x1408d1620 (166B, 8 sites): free array only, alloc
     newcap*64, per entry 1.0f-pattern init (qword 0x3f800000 @+0x00/+0x14/+0x28, dword
     @+0x3c; zeros elsewhere incl. +0x2c/+0x30/+0x34).
     slot_array64_setcap_str16_30 @0x1408d8970 (224B, 3 sites): free [entry+0x30] per old
     entry, alloc newcap*64, zero entry+0x00..0x2f, pw_str_reset_empty(entry+0x30).
     NONE matches vehicle slot64 {code@+0x2c,key@+0x30,type@+0x34} or named96
     {str16@+0x38/+0x48,type@+0x58} semantics — do not cite as vehicle fillers. T=64/T=96
     remain generic sizes with unrelated entry structs per subsystem.
  5. NEW owner ring found: owner+0x240 holds a 56-byte-entry ring found by single-name
     lookup `slot_array56_find_by_name` @0x1403252e0 (179B; ring {entries@[rcx+0x240],
     cap@+0x248, head@+0x24c, count@+0x250}; entry str16 name@+0x00 (buf/len@+8), slot via
     div by cap @0x140325334, memcmp 0x1409a1850). Only 4 call sites: indicator
     virtual_728 @0x1403e7eb6 and virtual_1072 @0x1403e8034 (rcx=[this+0x58] owner,
     rdx=component str16 @+0x350, gated by [owner+0xe78]==6), UNKNOWN @0x1403eea91,
     fcn.140783690 @0x140783775. Entry56 tail use in indicator @0x1403e7ed8-0x1403e7ef1:
     idx=[entry+0x2c] div [entry+0x28]; elem=[entry+0x20] array of 96B structs;
     [rbx+0x304]=dword [elems[idx]+0x50]. (Semantics of +0x20/+0x28/+0x2c are use-site
     observations only.) TYPES-J updated with pw_j_name_entry56 (prefix +0x10..0x1f still
     unknown). The OTHER 0x140325xxxx neighbour 0x1403253a0 (3502B) is a repeated
     pw_str_reserve/memcpy/free string builder — not a ring filler (obj_1403252e0.txt).
  6. OWNER CANDIDATE + HEAD QUESTION partially settled: fcn.14049a390 (1753B, vehicle-body
     cluster) zeroes exactly [rcx+0x78]=0,[rcx+0x80]=0 (qword: cap+head),[rcx+0x88]=0,
     [rcx+0x90]=0,[rcx+0x98]=0,[rcx+0xa0]=0,[rcx+0xa8]=0,[rcx+0xb0]=0,[rcx+0xb8]=0
     (@0x14049a85d-0x14049a892) plus [rcx+0x240]=0 (@0x14049a3d2) — i.e. all of
     slots64/named96/bounds60/named56 headers zeroed incl. HEADS=0. Its 3 callers alloc
     exactly 0x14f8 bytes first (factory 0x1404bd280: alloc @0x1404bd298, call @0x1404bd2ac,
     then appends obj ptr to a T8 ring and fills matrices at +0x288..+0x300; two more sites
     in an UNKNOWN big func @0x1404c73c7/@0x1404c76bd). Caveats: no vptr store exists in
     14049a390 or its callers (it first calls 0x1403aaf20 which inits a 1.0-double array at
     [rcx]) so owner-class identity is NOT proven — recorded as "0x14f8 object, body-cluster"
     only. Head writers: in the >=3-store candidate set, no nonzero store to +0x84/+0x9c/
     +0xb4 attributable to this object was found (hits are BYTE/imm stores in unrelated
     clusters, e.g. 0x1400c7xxx). Still consistent with: heads always 0, filler sets
     entries/cap/count directly. Caps pow2-or-exact remains UNSETTLED (no filler found).
  7. ENTRY PREFIXES — negative result for sampled callers (prior next step 2): taint-tracked
     (rax after a70/a50/a30/c80, propagated through mov/lea, callee-saved preserved;
     scratch/taint.py) post-call reads in force_emitter v24 (full 351B read: 5 a70 calls,
     results cached @+0x168/+0x188/+0x1a8/+0x1d0/+0x220, only null-test, ZERO entry reads),
     seat v24, engine v24, parachute v24 (cache @+0x158 only), lua v8 (first 0x790B:
     result->stack var, null-test only), and modular_engine v24 ALL 10 c80 calls (0 tainted
     accesses; results cached to component fields). So entry64 +0x00..0x2b and entry96
     +0x00..0x37 are NOT read by the finding virtuals themselves; reads (if any) go through
     cached component fields in other virtuals — taint must follow [this+cache] loads.
     Side observation: per-vehicle tick 0x14048d5b0 contains one *64-stride append
     @0x14048f267 (entry zeroed +0x00..0x2f, floats @+0x00/+0x20/+0x24/+0x28, ptr @+0x30)
     grown via resize64 @0x14048f23b — again the heterogeneous float-T64 ring, NOT
     vehicle slot64 (its +0x2c is a float, vehicle slot64 +0x2c is the dir code).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance implication stands and is slightly worse than previously
    stated: since NO code path in the binary grows vehicle slots64/named96 via the
    resize/set helpers (finding 3), capacities are fixed at bulk-fill time; if the
    filler allocates exact counts (next step below), the per-iteration `div` in
    a70/c80/modular inlines cannot be replaced by power-of-two masking without also
    changing the filler — but CAN be replaced by wrap-once iteration, and heads are
    0 from construction (finding 6) so slot==i until count wrap in practice.

- Exact next step (J lane): (1) Filler hunt, sharpened by elimination: vehicle rings are
  bulk-filled with direct stores (entries/cap/count) and NO resize/set helper and NO
  count*96/count*64 alloc arithmetic in window. Search for the WRITES to [reg+0xa0]
  (named96 count) with a non-increment source in functions that also write [reg+0x90]
  from an alloc/memcpy result — candidates: callees of vehicle_load_and_validate
  @0x1405ddc50 beyond its direct resize calls (virtual calls per body/component), and
  methods of the 0x14049xxxx body cluster other than tick (e.g. neighbours of ctor
  candidate 14049a390: 0x14049a2d0/0x14049aa70/0x14049b1f0). Also check UNKNOWN caller
  @0x1403eea91 of the ring56 finder and fcn.140783690 for the pattern of a sibling
  named96/slots64 store. (2) Entry prefixes via cache-field taint: take seat/engine
  cache offsets from v24 (seat: read obj_seat_v24.txt cache stores) and grep sibling
  virtuals of the same component for loads [this+cacheOff] followed by [reg+0x00..0x2b]
  reads. (3) Optional: recover owner class name via the vtable of threaded_tick_task
  @0x14049a1f0 (COL->TypeDescriptor walk like worker B's 23:02 session) to settle
  whether the 0x14f8 object @14049a390 is c_scene_vehicle_body.
  Scratch: worker-J/scratch/ (obj_force_v24, obj_T952/T1504/T9776, obj_ring96callers,
  obj_1403252e0, obj_14049a390, obj_1403aaf20, obj_1408d1620/2170/8970, obj_cluster_1405d/
  14048, obj_indicator, obj_modeng, obj_lua_v8, obj_seat_v24, obj_engine_v24,
  obj_parachute_v24, obj_14048d5b0, obj_1404c6, scan_global.py/scan2.py/scan3.py/taint.py,
  global_scan1.txt, resize_sites2.txt, scan3.txt, taint1.txt, taint_modeng.txt).
  Symbols: symbols/SYMBOLS-J.txt (+7 lines); types: types/TYPES-J.h (ring56 entry + owner note).

## 2026-12-08 23:21 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries (23:04/23:13/23:17), PROGRESS-B.md
  (22:55/22:59/23:02/23:06/23:11/23:17 entries), SYMBOLS-J/TYPES-J. No REA/Ghidra (light
  worker). Method: PE-level vtable/COL walks in python (scratch/vtables1.txt,
  vtables_full.txt, modeng_vtable.txt), objdump slices of the 0x14049xxxx cluster + ctor
  factory/neighbours + editor (scratch/obj_14049*.txt, obj_140875400_editorv96.txt,
  obj_1403050c0.txt, obj_140213e30_big.txt, obj_1406d30e0.txt), one whole-binary streaming
  objdump scan (scratch/scan_filler2.py -> scan_filler2.txt; 2,854,067 lines, per-function
  store/call features), and cache-field taint over seat/engine/modular_engine sibling
  virtuals (scratch/siblings/, siblings_modeng/, sibling_taint2.py -> sibling_taint_fixed.txt;
  two earlier buggy parser runs kept in sibling_taint*.txt — displacement-as-index regex bug,
  then PTR-strip bug, both fixed and re-run). Targets: prior next steps (1) bulk-fill hunt via
  [reg+0xa0] writes + 0x14049xxxx neighbours + ring56 UNKNOWN caller 0x1403eea91, (2) entry
  prefixes via cache-field taint, (3) owner class via threaded_tick_task vtable.

- Concrete findings:
  1. ENTRY64 PREFIX PARTIALLY SOLVED — int3 at +0x20 confirmed (prior next step 2).
     Engine virtual_512 @0x1403510d0 (slot 64 of c_scene_vehicle_component_engine vtable
     @0x140b79ef0): loads cached entries [this+0x3b0] @0x1403510d3, [this+0x178] @0x140351113,
     [this+0x158] @0x140351147 (the v24 a70 cache fields), re-checks [entry+0x34]==arg (r8d),
     then compares [entry+0x20]/[entry+0x24]/[entry+0x28] against the int3 at caller arg rdx
     ([rdx]/[rdx+4]/[rdx+8]) at 0x1403510e7-0x1403510f7, 0x140351127-0x140351137,
     0x14035115b-0x14035116b; on match writes this+0x3a0 += (r9b?+1:-1) (first cache) or
     this+0x170/+0x150 = (uint8)r9b zero-extended. So entry64+0x20 is an int3 key (position-like
     triple) immediately before code@+0x2c/key@+0x30/type@+0x34. Corroborated by the component
     editor: c_application_state_component_editor.virtual_96 @0x140875400 scans its OWN 64B ring
     at editor+0x17d0 (rsi=lea [rdi+0x17d0] @0x140875906; entry = [rsi] + (idx<<6) @0x14087592e-932),
     matches the same int3 at [entry+0x20/+0x24/+0x28] @0x140875939/943/94d against three ints,
     then DELETES the entry: free([entry+0x10]) @0x14087595c-965, qword-zero [entry+0x18]
     @0x14087596a, free([entry+0x00]) @0x14087596e-976, qword-zero [entry+0x08] @0x14087597b,
     then ring removal @0x140875982+. That is two str16-shaped fields (buf ptr freed; len+cap
     qword zeroed): candidate str16@+0x00 and str16@+0x10, packing exactly to int3@+0x20.
     CAVEAT: editor evidence is from the editor's own +0x17d0 ring (same 64B/int3 shape), not
     yet from an owner+0x78-array entry; TYPES-J records it as such. Entry64 +0x38..0x3f still
     unknown. Engine virtual_608 sibling 0x140351180 (slot 75) only null/counter-tests caches
     +0x3b0/+0x178/+0x158 and counters +0x3a0/+0x170/+0x150 — no entry deref.
  2. Seat/modular siblings: NO entry-prefix reads (negative, cache-taint). Seat vtable
     @0x140b0aa80 (COL 0x140bd6dd0, TD c_scene_vehicle_component_seat): all 61 distinct sibling
     virtuals dumped; zero mov-loads of the v24 cache fields (+0xf08/+0xf40/+0xde0/+0xe18/
     +0xe50/+0xf88/+0xfd0/+0x1690/+0x1038) and no [entry+<0x2c] deref. Seat virtual_536
     @0x140349330 only null-tests cache[0] of the +0x1a0/+0x360 arrays (cmp [rax],0
     @0x1403495d0 / cmp [r15+0xe18],0 @0x14034986b) and iterates them (add rax,0x38
     @0x140349851) passing indexes/stack buffers to helpers — entry contents not read.
     Modular_engine vtable @0x140ba9210 (COL 0x140beaf30): its 22 distinct siblings never
     mov-load the c80 caches (+0x338/+0x350/+0x368); virtual_1016 @0x1404429c0 instead
     REGISTERS &cache_slot pointers (lea r8,[rbp+0x338] @0x140442a50 etc, ~15 sites) into a
     T8 ring at [this+0x130] per variant case (switch on [owner+0x2cc0] @0x1404429fd) — no
     entry deref. One rejected false positive: engine virtual_856-path @0x14034f3dd loads
     [rbp+0x210] (rbp = frame ptr there, rdi = this) and tests [rax+4]&0xf — stack slot, not
     the engine+0x210 entry cache; not claimed.
  3. ENTRY96 PREFIX still unread: no examined consumer (modular v24 c80 callsites, modular
     siblings, editor) reads [entry96+0x00..0x37]. Structural hypothesis ONLY (untested):
     entry96+0x00..0x37 might mirror entry64 (str16,str16,int3@+0x20,code,key,type,pad = 0x38)
     before name_a@+0x38 — search editor/modeng for int3 compares at cached-entry+0x20 via
     c80 caches was negative this session (finding 2), so treat as open, not likely-by-analogy.
  4. OWNER CANDIDATE 0x14049a390 DISPROVEN (prior finding 6 caveat resolved negatively):
     (a) its factory 0x1404bd280 allocates exactly 0x14f8 @0x1404bd298 — smaller than the
     owner+0x2cc0 variant field modular_engine reads via [this+0x58]+0x2cc0
     (movsxd rax,[rbx+0x2cc0] @0x14044409f, rbx=[rcx+0x58] @0x14044409b); (b) the factory then
     stores a pointer at [rbx+0x250] @0x1404bd2f5, which would overwrite the named56 ring
     count at owner+0x250; (c) 14049a390's [rax+0x78..] zeroing block @0x14049a611 is on
     rax=rcx+0x220 (lea @0x14049a3b2), i.e. actual +0x298, in a matrix-initing ctor — a
     different 0x14f8 class (transform fields +0x288..+0x300 written by factory) that merely
     has zeroed fields at ring-like offsets. Neighbours: 0x14049aa70 (1585B) zeroes
     +0x78..+0xb0 as qwords but sets [rcx+0xb8]=1.0f (a ring count would be 0) and builds a
     0x3a-entry 12B array at +0x250 — also not the owner ctor; 0x14049b1f0 (1968B) touches no
     ring offsets; 0x14049a2d0 (191B) is a T8-ring find-or-insert by [elem+0x18]==key
     (allocs 0x20 entry, grow via resize8 0x1408e2260 @0x14049a352) — generic, not filler.
     threaded_tick_task vtable @0x140b4c7f0 has only 2 slots (dtor 0x1404bc720, tick
     0x14049a1f0) with COL->TD ".?AUthreaded_tick_task@c_scene_vehicle_body@@" @0x140cd8e08,
     and `strings` finds NO plain ".?AUc_scene_vehicle_body@@" TD in the binary — the owner
     class name remains unrecovered (owner is likely non-polymorphic or its TD is absent).
  5. BULK-FILLER still not found; variant-id setter also not found by disp32 stores.
     Whole-binary scan (scan_filler2.txt): only 10 functions touch [reg+0x2cc0] at all; the
     only two stores are false positives — [r14+0x2cc0]=0x82 in fcn.140213e30 @0x140218487
     (big init writing a table at 0x140b120c0 to a different large struct) and qword
     [rbx+0x2cc0]=rax in fcn.1406d30e0 @0x1406d35f8 (render cluster, pointer field). No
     dword store of a 0..28 variant exists as a disp32 store — the setter likely writes via a
     computed base+0x2cc0 or a bulk memcpy. Relaxed any-base triple-store candidates
     ({+0x90,+0x98,+0xa0} or {+0x78,+0x80,+0x88} stores + alloc/memcpy call in same function)
     number in the hundreds, dominated by [rsp+...]-relative stack slots and generic ctors —
     vehicle-cluster (0x14048-0x1404c, 0x1405d-0x1405e) candidates in scan_filler2.txt still
     need manual triage; none was confirmed as the filler this session. Two more resize96
     sites cleared as NOT vehicle named96: fcn.1403050c0 (ring at [r14+0x38], entry floats
     at +0x38/+0x48 via movss @0x140305875/99f, int at +0x58) and editor virtual_96 shrink
     site @0x140875d12 (ring ptr r14=[rdi+0x1800] @0x140875526, editor's own ring).
     UNKNOWN ring56 caller @0x1403eea91 lies in no <200k afl function (window dumped to
     scratch/obj_1403eeUNK_ring56caller.txt; not yet triaged).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance note strengthened: because editor code must linear-scan its 64B
    ring matching the int3 at +0x20 (0x140875939+), and engine virtual_512 re-checks
    type+int3 on cached entries per call, any future caching of entry64 pointers (B's lane)
    must key on (type@+0x34, int3@+0x20, code@+0x2c remapped by owner+0x40) — the int3 is a
    fourth key component not previously recorded.

- Exact next step (J lane): (1) Confirm entry64 str16s in owner context: search for
  pw_str_assign/pw_str_reserve calls whose rcx is lea [reg+0x00]/[reg+0x10] feeding a 64B
  stride (shl 6) entry — editor cluster 0x14087xxxx first (its +0x17d0 ring is built there),
  then owner filler candidates from scan_filler2.txt vehicle-cluster functions. A hit there
  doubles as the bulk-filler lead (whoever assigns str16s at entry+0x00/+0x10 also sets
  int3@+0x20/code/key/type). (2) Triage scan_filler2.txt candidates in 0x14048xxxx-0x1404cxxxx
  with non-stack bases and non-zero sources for the {+0x90,+0x98,+0xa0} triple. (3) Read
  window scratch/obj_1403eeUNK_ring56caller.txt around 0x1403eea91 for a sibling store
  pattern. (4) Entry96: grep editor cluster for a 96B-stride ring (lea [*2]+shl 5 / shl 5
  after lea [r+r*2]) whose entries are matched on str16@+0x38/+0x48 — its delete path would
  reveal whether +0x00..0x37 mirrors entry64.
  Scratch: worker-J/scratch/ (vtables1.txt, vtables_full.txt, modeng_vtable.txt,
  scan_filler2.py/txt, sibling_taint2.py, sibling_taint_fixed.txt, siblings/,
  siblings_modeng/, obj_14049a1f0_ticktask, obj_14049a2d0/aa70/b1f0/a390,
  obj_1404bd280_factory, obj_140875400_editorv96, obj_1403050c0, obj_140213e30_big,
  obj_1406d30e0, obj_1403eeUNK_ring56caller, obj_1404c73/76_ctorcall).
  Symbols: symbols/SYMBOLS-J.txt (+6 lines); types: types/TYPES-J.h (entry64 prefix).

## 2026-12-08 23:26 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries (23:04/23:13/23:17/23:21), PROGRESS-B.md
  tail, SYMBOLS-J/TYPES-J (no REJECTED/conflict lines for J). No REA/Ghidra (light worker).
  Fresh radare2 `aaa` started per FOCUS.md (scratch/r2_aaa_new.log; still running at write
  time, 3m14s CPU, scratch/afl_new.json not yet flushed — grouped objdump slices by the prior
  afl.json, 13,469 funcs, same binary). Method: three streaming whole-binary objdump scans
  (scratch/scan_entry.py -> scan_entry.txt: any-base store/load census; scan_entry2.py ->
  scan_entry2.txt: same-base DWORD-store sets + pw_str_* rcx-setup lookback + editor+0x1758
  refs; scan_int4.py -> scan_int4.txt: shl5 + cmp[+0xc] int4-consumer census, 18 hits) plus
  objdump slices. Targets: prior next steps (1) entry64 str16s in owner context, (2)
  scan_filler2 vehicle-cluster triage, (3) ring56 UNKNOWN window, (4) entry96 prefix.
  Steps (2)/(3) not reached — (1)/(4) solved via a new route (append/init/copy helpers),
  which also sharpened (2).

- Concrete findings:
  1. ENTRY64 STR16s CONFIRMED IN OWNER CONTEXT (prior next step 1, SOLVED; editor caveat
     from 23:21 finding 1 removed). `slot_entry64_init` @0x1402e4360 (145B): str16@+0x00 =
     "logic node" (len preset 0xa @0x1402e437c, pw_str_reserve 11, memcpy from 0x140b62788),
     str16@+0x10 = "" (0x140ae18ee), qwords +0x20/+0x28/+0x30 = 0, dword +0x38 = 0.
     `slot_entry64_copy` @0x140327b10 (162B) copies both str16s, int3@+0x20
     (movsd+dword @0x140327b7c-89), code@+0x2c/key@+0x30/type@+0x34/field@+0x38; +0x3c never
     written by init or copy. Owner-context proof: `component_slot64_clone_filtered`
     @0x14031f900 (229B) reads [owner+0x78] entries, cap+0x80, head+0x84, count+0x88
     (div @0x14031f946), selects [entry+0x30]==key(arg3) AND [entry+0x34] in {0,1,5,6,7}
     (@0x14031f957-96b: type<=1, or type-5<=2), then appends copies into a dest ring header
     (grow via resize64 to max(2cap,0x20) @0x14031f987, init+copy helpers). Its only callers
     are in fcn.140608530 @0x140608989/@0x1406089a4 (rcx=r14 owner, keys 1/0, dest = zeroed
     STACK ring headers [rbp-0x58]/[rbp-0x70]: entries/cap/head/count all 0). So slot64
     entries are built by init+field-writes then copied by copy; the editor inline append
     @0x1408758be (grow+init+int3 writes @0x1408758c3-ce) matches this pattern exactly.
  2. ENTRY96 PREFIX SOLVED (prior next step 4). `slot_array96_append_init` @0x1408cb0b0
     (249B): grow-if-full via resize96 to max(2cap,0x20), append at ((head-1)+newcount)%cap
     (div @0x1408cb0f9), init entry = int4 key4@+0x00 = 0, pad dword@+0x10 = 0, mat3x3@+0x14
     = IDENTITY (dword 1 at +0x14/+0x24/+0x34, zeros elsewhere), name_a@+0x38 = "",
     name_b@+0x48 = "", type@+0x58 = 0, word@+0x5c = 0. `slot_array96_clear_all`
     @0x1408cb010 (152B) frees ONLY the two string bufs (+ zeroes their len/cap qwords),
     then frees the array and zeroes entries/cap/count — the prefix holds no pointers.
     Editor virtual_96 case 0xa @0x140875b30-8c: scans its named96 ring matching the int4
     at [entry+0x0/+0x4/+0x8/+0xc] (cmp @0x140875b40-54 on indexed entry), else appends via
     cb0b0 and writes int4 (@0x140875b75-83), then calls `direction_matrix3x3_from_code`
     @0x1402fa430(key4[3], entry+0x14) — 320B, switch code 0..5 via axis helpers
     0x14017a5f0/0x14017a650 (60B each, not decoded), stores 9 dwords @0x1402fa532-551 (ends
     exactly at +0x38). So the "1s at +0x14/+0x24/+0x34" are the identity-matrix diagonal.
     Editor consumers: editor embeds an owner-like object at editor+0x1758 (slot64 ring at
     editor+0x17d0, named96 at +0x17e8 — both +0x78/+0x90 relative to it); cb0b0's only
     other caller is the coupling-list func @0x140904280 (ring ptr from [rsp+0x78]; list
     strings "couplings"/"coupling" @0x140b645d8/e8; then fill via 0x1402fa260, unsliced).
  3. BOUNDS60 shares the prefix byte pattern: `slot_array60_append_init` @0x1408caf70 (126B)
     inits +0x00..0x37 with the identical store sequence/values as cb0b0 (zeros + 1s at
     +0x14/+0x24, qword 1 at +0x34), slot*0x3c @0x1408cafb5; `slot_array60_get_by_index`
     @0x1408caff0 (21B) is (head+idx)%cap * 0x3c. Consistent with int3@+0x00 =
     key4[0..2] and flag@+0x0c bit0 = key4[3]&1, but only int3/flag are consumer-verified
     for bounds60 — recorded as hypothesis in TYPES-J, not asserted. This also explains the
     editor virtual_56/virtual_176 [rax+0x24]=1/[rax+0x2c]/[rax+0x34]=1 stores from last
     session's triage list: they are bounds60 appends (imul 0x3c @0x140871815 in v56;
     caf70 return value in v176 @0x140876519), NOT slot64 construction — do not re-triage.
  4. REAL VEHICLE OWNER FILLER still not found; negative evidence strengthened (prior next
     step 2 partially superseded). cb0b0 has exactly 2 callers (finding 2) — neither is a
     vehicle load path. slot_entry64_init has 11 call sites (grep): the clone helper, editor
     v96, fcn.140608530's inline clone loop @0x140608a47, one microprocessor func
     @0x14039227a, component virtuals @0x1403b72ed/@0x1403b73af/@0x14060942f, heap standalone
     entries @0x1407c6a88/@0x14090ca88/@0x14090cd95 — every ring-header origin traced is a
     reg/stack header or editor fake-owner, NONE is lea [owner+0x78]. Combined with prior
     sessions' zero lea[+0x78]/lea[+0x90] at all resize64/96 sites, the vehicle rings are
     still most consistent with bulk fill (exact-size alloc + direct entry stores/memcpy,
     heads 0). Cap question narrowed but not settled for vehicle rings: every OBSERVED
     grown ring starts from a zeroed header and grows to max(2cap,0x20) (32, 64, 128... —
     power-of-two from 32), including temp clone rings and editor fake-owner rings; if the
     vehicle filler uses the same grow rule, caps are pow2, but no vehicle-ring grow site
     has been observed, so do not assume it for the real owner.
  5. METHOD correction for future scans: entry addressing is often INDEXED
     ([rcx+rsi*1+0x20] @0x14087584e, [rax+r15*1+0xc] @0x140875b54), which plain
     base+disp scans (scan_entry/scan_entry2, and prior sessions' consumer searches)
     systematically miss. The int4 census (scan_int4) found 18 funcs with shl5+cmp[+0xc];
     spot-checked 0x14031edc0 (1104B, div10) is an unrelated 48B-stride ring matching a
     5-char string @0x140b87228 — discarded. Editor v96 remains the only verified
     int4@entry96 consumer; modular_engine/c80 never read key4/matrix (names+type only).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Cache-correctness note for B's lane: entry96 identity for FINDING is still
    (name_a, name_b, type@+0x58) — c80 and the 90 modular inlines never read key4/matrix,
    so name+type caching stays valid for those callers. But any cache/invalidation scheme
    touching entry CONTENTS must include key4@+0x00 (4-tuple) and key4[3]->mat3x3@+0x14,
    since the editor mutates them on append (case 0xa). Slot64 caching must still key on
    (type, int3@+0x20, code remapped by owner+0x40) per 23:21.
  - Perf note unchanged: a70/c80/modular scans still div per iteration; observed grown-ring
    caps are pow2 (min 0x20, doubling) but vehicle-ring caps remain unverified (finding 4),
    so masking remains unsafe to propose for the vehicle rings specifically.

- Exact next step (J lane): (1) Enumerate the 0x140327xxx helper cluster — fake-owner
  cleanup @0x1408846d0 (1641B, called on lea [editor+0x1758] from editor dtor
  @0x14089bdce) registers callback 0x140327a40 on subobjects at fake+0x2948/+0x1848, and
  slot_entry64_copy @0x140327b10 lives there; siblings are the best remaining bet for a T96
  copy/clone/int4-finder (analogues of 0x14031f900) that the real-owner filler would use.
  Slice 0x140327a40 + afl neighbours in 0x140327000-0x140328000. (2) Real-owner filler, via
  the now-known append pattern: search vehicle_load_and_validate @0x1405ddc50 callees for
  inline grow (cmp count,cap; resize96/64) with the ring header derived from a
  [component+0x58] owner load — include indexed-entry stores (+0x5c/mmovups) in the pattern,
  which prior plain-base scans would have missed. (3) When the background `aaa` finishes,
  diff scratch/afl_new.json vs afl.json for boundary drift around the helpers above before
  symboling wholesale. (4) Ring56 UNKNOWN window (obj_1403eeUNK_ring56caller.txt) still
  unread — deprioritized.
  Scratch: worker-J/scratch/ (scan_entry.py/txt, scan_entry2.py/txt, scan_int4.py/txt,
  r2_aaa_new.log; objdump slices inline in this entry, no new obj_ files).
  Symbols: symbols/SYMBOLS-J.txt (+8 lines); types: types/TYPES-J.h (entry64 confirmed,
  entry96 prefix decoded, bounds60 prefix note).

## 2026-12-08 23:28 UTC (addendum to 23:26 entry)
- The background fresh `aaa` completed after the 23:26 entry was written
  (scratch/afl_new.json, 6.0M). Diff vs prior scratch/afl.json: ZERO drift — identical
  13,469 function addresses, names and sizes; all 13 helpers symbolled/confirmed this
  session (0x1402e4360/0x140327b10/0x14031f900/0x1408cb0b0/0x1408cb010/0x1402fa430/
  0x1408caf70/0x1408caff0, finders 0x140324a70/c80, editor v96, plus next-step targets
  0x140327a40/0x1408846d0) match exactly. Prior next step (3) is therefore done: no
  boundary-drift correction needed before symboling wholesale; afl.json and
  afl_new.json are interchangeable for grouping.

## 2026-12-08 23:33 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries (23:04-23:28), PROGRESS-B.md tail
  (no new B entry since 23:22 affecting J lane), SYMBOLS-J/TYPES-J. No REA/Ghidra
  (light worker). Method: objdump slices of the 0x140327xxx cluster (18 funcs), the
  generic ring-API cluster 0x1408ca000-0x1408cc500, the definition ctor neighbour
  cluster 0x140317000-0x140319000, the XML sub-loaders 0x140903580-0x140904610 and
  entry fills 0x1402e4730/0x1402fa260/0x14028fa80/0x1402f8b30 (scratch/cluster327/,
  ~70 files), plus three streaming whole-binary objdump scans (scratch/scan_cb.py ->
  scan_cb.txt: 148 hits for generic ring-API helpers; inline scan for ctor/loader/
  entry-fill callers -> scan_ctor.txt; inline scan for 0x140903290/0x140318220
  callers). Targets per 23:26 next steps (1) 0x140327xxx helpers, (2) real-owner
  filler via append pattern. BOTH SOLVED (findings 1-2, 5).

- Concrete findings:
  1. THE OWNER OBJECT IS IDENTIFIED as the vehicle "definition" object: ctor/reset
     `vehicle_definition_ctor_reset` @0x140318310 (2837B) zeroes +0x00..0x38 incl flip
     byte [rcx+0x40]=0 @0x14031834b, clears rings at +0x48/+0x60 (0x1408cb370), +0x78
     (0x1408cb1c0), +0x90 (0x1408cb010), +0xa8 inline, +0x240 (0x1408cae00), zeroes
     bbox +0xc0.., then inits all fields to >=+0x2d08 (str16 @+0x2d00 ends 0x2d10;
     size >=0x2d10, no vptr store, C++ class name still unrecovered). 5 callers:
     0x1403176a0, 0x140317f30 (file loader), 0x140318220, editor virtual_16
     @0x14086e371 (rcx = lea [editor+0x1758]), editor virtual_176. The editor
     fake-owner is thus an embedded instance of this same class. Wrapper
     `vehicle_definition_init_with_flags` @0x140318220 = ctor + flip-byte set (byte
     from 0x140903430 stored [def+0x40] @0x1403182ba) + post-init 0x14031e330.
  2. THE FILLER IS XML: `vehicle_definition_element_load` @0x140903290 searches doc
     children for element "definition" (tag @0x140b0eda0), then
     `vehicle_definition_xml_load` @0x140318e30 (6700B, sole caller 903290) fills each
     ring via per-ring sub-loaders passing &def+ring as a stack arg: tooltip str16
     +0x2c0 (903580, tag "tooltip_properties" @0x140b0efc8) -> 0x140317110; SFX ring
     +0x240 (903730, serialize tag "sfx_data"); surfaces +0x48 ("surfaces"
     @0x140b645c8) and buoyancy surfaces +0x60 ("buoyancy_surfaces" @0x140b645b0)
     via 903ad0 x2; logic_nodes +0x78 (903f10: tags "logic_nodes" @0x140b0f058 /
     "logic_node" @0x140b0f030); couplings +0x90 (904280: "couplings"/"coupling");
     voxels +0xa8 (904610: "voxels" @0x140b64608 / "voxel" @0x140b64620). Then scalar
     fields: voxel_min/max doubles @+0xc0/+0xcc (tags @0x140b64638/628 via
     0x140191910), name str @+0x298, etc. Serialize mode is byte [doc+0x498]!=0 in
     every sub-loader (builds XML elements via 0x1408ed140 instead). Entry points:
     `vehicle_definition_load_file` @0x140317f30 (ctor @317f78 -> element_load
     @317ff5 -> 0x14031e330 @318020) and editor helper 0x140876d60. This settles
     23:04 finding 7: heads are ALWAYS 0 for definition rings (ctor clears zero
     them; appends never write head; resize sets head=0), and capacities grow
     0->32->64->... by max(2cap,0x20) at every loader append (inline in 903f10
     @904038 resize64, 903730 @90387a resize56, 903ad0 @903c2c resize8; via cb0b0/
     caf70 for 96/60) - i.e. pow2 >=32 whenever count>0. Remove helpers (finding 4)
     shrink cap/2 only when cap>0x20, preserving pow2. Caveat: editor-side inline
     delete in virtual_96 @0x140875982+ was not re-checked for shrink; that path
     mutates the editor's embedded copy, not a loaded in-sim definition.
  3. ENTRY64/96/60/56 XML FIELDS NAMED (tags verified by bytes): entry64 fill
     @0x1402e4730: label@+0x00, description@+0x10, position int3@+0x20,
     orientation@+0x2c, mode@+0x30 (reader 0x14093ff00, tag @0x140b62798),
     type@+0x34 (reader 0x14093f120, tag @0x140ae2564), flags@+0x38. So
     key_30="mode" int, field_38="flags" int. Entry96 fill @0x1402fa260: position
     int3@+0x00, orientation@+0x0c (= old key4[3], selects the matrix),
     alignment@+0x10 (old pad_10), coupling_type@+0x38 (name_a),
     coupling_name@+0x48 (name_b), type@+0x58 via 0x140940810 (tag inside callee,
     not decoded), alignment_required bool@+0x5c, allow_bipolar_alignment
     bool@+0x5d; tail calls direction_matrix3x3_from_code(orientation, entry+0x14)
     @0x1402fa409 in load mode - matrix interpretation now loader-verified, not
     just editor. Entry60 loader @0x140904610 fills: position, flags@+0xc,
     physics_shape@+0x10, physics_shape_rotation matrix@+0x14 (reader
     0x140192820, identity default - matrix now writer-verified for bounds60 too),
     buoy_pipes@+0x38 (renderer @0x14031fa10 tests bit i per face @0x14031fc51).
     Entry56 = SFX: sfx_name, sfx_range_inner@+0x10, sfx_range_outer@+0x14,
     sfx_priority@+0x18 (floats), sfx_is_underwater@+0x1c (bool), array_20 filled
     by 0x1408fdac0. Surface130 fill @0x1402f8b30: position, orientation@+0xc,
     fields +0x10/+0x38/+0x3c via 0x140940150/390/5d0, matrix subobject @+0x14 via
     0x1402fa0c0. TYPES-J updated for all of the above.
  4. GENERIC RING-API FAMILY COMPLETED (0x1408caxxx-cbxxx; per-T instantiation):
     clear_all: cb1c0 T64 (149B NEW), cb010 T96, cae00 T56 (141B NEW, calls
     0x1408f1400(entry+0x20)), cb370 T8-ptr130 (141B NEW, destroy 0x140884610 +
     sized-free 0x130). get_by_index: cb260 T64 (20B NEW), caff0 T60. remove_at:
     caea0 T60 (208B NEW), cb290 T8-ptr130 (215B NEW) - both shift wrap-aware with
     2 div/step, count--, free-if-empty, shrink-to-half rules above. append_init:
     cb0b0 T96, caf70 T60 (both known). No remove64/remove96 helper exists in the
     cluster (only clear/get/append) - 64/96 caps never shrink in observed paths.
     Other cluster members (cb440/cb4e0/cb5a0 ptr clears, cb640 res40-grow, cb740,
     cc1d0 res32-append, ca320-ca9d0 T8 appends with names) censused by call/stride
     shape only, not decoded - heterogeneous subsystems, do not assume owner semantics.
  5. 0x140327xxx CLUSTER ENUMERATED - NOT a T96 copy/clone/finder (23:26 next step 1
     answered negatively for its purpose, but found useful helpers):
     327a40 (208B) = embedded_struct_a0_clear_rings: clears rings at +0x40/+0x58/+0x70
     + ptr fields +0x08/+0x18 of the 0xa0 subobjects embedded in the definition
     (ctor resets 11 of them at +0x3a0..+0x16b0 step 0xa0 via counterpart
     0x1402cd5c0, 182B); editor cleanup @0x1408846d0 calls it 16x and passes it as
     callback to the reverse array-applicator 0x14095c928 (elem stride/count in
     edx/r8d: def+0x2948 x5, def+0x1848 x27, def+0x8a0 x3, stride 0xa0). 327060 =
     surfaces render over def+0x48 ptr ring (int3@elem+0, matrix@elem+0x14,
     dword@elem+0x3c), sole caller voxels_render @0x14031fa10 tail (which renders
     def+0xa8 voxels: position transform, +0xc flags byte colour, +0x38 buoy_pipes
     bits). 327c00 = gated T16 ptr-pair append (gate: 0x140296940 result byte+0x4a
     and r9b flag). 327ce0 = signed-permutation check for the int3x3 at arg+0x30
     (abs row/col sums ==1). 327430 = opcode remap table (in 9..66 -> out codes
     9..0x14 +1 / 0x23..0x28,0x37..0x3e +3 / default +2); 327bc0 = int predicate
     (x==0, x<=300, remainder shape with magic 0xCCCCCCCD); 327630 = direction-
     component selector over stack matrices; 327de0/327f60/328750 = transmission-
     line neighbours / string builder - none ring-clone related, none symbolled.
  6. OWNER LAYOUT EXTENDED (TYPES-J): rings at +0x48 (surfaces) and +0x60
     (buoyancy_surfaces) CONFIRMED in real definition context (ctor @318353/35c,
     loader @318e96/eb1, renderer 327060) - closing the 23:04 "+0x60 unconfirmed"
     note in the positive. Stride chain +0x48,+0x60,+0x78,+0x90,+0xa8 all 0x18.
     Tooltip str16 @+0x2c0 and variant dword @+0x2cc0 (zeroed in ctor as high half
     of qword @+0x2cbc) also recorded. Surface130 element layout added to TYPES-J
     (two 0x78 composite subobjects at +0x40/+0xb8 cleared by 0x140884610).

- Proposed fixes (not applied; analysis lane only):
  - No new fix; B's caching/masking questions now ANSWERABLE for XML-loaded
    definitions: heads==0 and caps are powers of two >=32 (when count>0) by
    construction (finding 2), so (a) wrap-once iteration is equivalent to the div
    form, and (b) power-of-two masking (slot & (cap-1)) is safe for definition
    slot64/named96/voxel rings loaded from XML - with the editor-delete caveat in
    finding 2. Cache keys unchanged from 23:21/23:26, plus: definition flip byte
    +0x40 is set once at init (0x140318220 path) - verify it cannot change after
    load before dropping it from cache keys (not checked this session).
  - Perf note: loaders append per XML child with a grow-check + div per entry
    (e.g. @0x140904052 in 903f10) - load-time only, not per-tick; no action.

- Exact next step (J lane): (1) Caller chain above 0x140317f30 / 0x1404715a0 /
  0x1408835xx (definition_init_with_flags callers) into vehicle_load_and_validate
  @0x1405ddc50 - confirm the in-sim definition is always XML-loaded+ctor-reset
  (vs editor-mutated copies reaching sim), which gates the masking caveat.
  (2) 0x14031e330 post-init (called by both definition init paths; bounds60_accum
  caller per scan_cb) - probably recomputes voxel bbox @+0xc0 from bounds60 ring;
  confirm and note any head/cap writes. (3) 0x140903430 (flip-byte lookup; loads a
  definition by name into a local) and 0x140940810 (entry96 type tag) - small
  slices if symbolled. (4) 0xa0 embedded struct identity (11+ instances in
  definition; rings at +0x40/+0x58/+0x70, subobj +0x28/+0x30 via 0x1408f75c0) -
  only if it intersects component dispatch; otherwise drop.
  Scratch: worker-J/scratch/cluster327/ (obj_140318310/318e30/318220/317f30,
  obj_140903290/3580/3730/3ad0/3f10/4280/4610/3430, obj_1402e4730/2fa260/28fa80/
  2f8b30/2cd5c0, obj_1408caxxx-cbxxx census, obj_140327060/430/630/a40/bc0/c00/ce0,
  obj_140884610/8846d0, obj_14031fa10, obj_14093ff00/93f120, obj_140876d60),
  scan_cb.py/txt, scan_ctor.txt.
  Symbols: symbols/SYMBOLS-J.txt (+28 lines); types: types/TYPES-J.h (owner rings
  +0x48/+0x60/tooltip, entry64/96/60/56 field names, surface130 added).

## 2026-12-09 00:56 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries (23:04-23:33), PROGRESS-B.md tail
  (no J-lane-affecting entry since 23:29), SYMBOLS-J/TYPES-J. Recovered an unwritten
  prior session's slices in scratch/session_20261209_0008/ (00:08-00:10, includes a
  whole-binary objdump objdump_all.txt, 2.7M insns) and verified/reused them; new
  slices in scratch/session_20261209_0053/ (34 files grouped by afl.json).
  No REA/Ghidra (light worker). Targets per 23:33 next steps (1) caller chain into
  vehicle_load_and_validate, (2) postinit 0x14031e330, (3) flip-byte lookup
  0x140903430 + entry96 type tag 0x140940810, (4) 0xa0 subobjects as they intersect
  postinit. Plus: editor-delete shrink check, flip-byte writer census, ring56
  UNKNOWN window triage.

- Concrete findings:
  1. FLIP BYTE SETTLED — it is the orientation index 0..7, written once before
     postinit, never mutated afterwards (23:33 caveat closed). Both orientation-set
     builders loop i=0..7 and pass i as a stack-arg BYTE: by-name builder
     @0x1404715a0 (mov BYTE [rsp+0x20],r12b @0x1404717e5, call 0x140318220
     @0x1404717f9) and by-file builder @0x140471a50 (r13b @0x140471b2f, call
     0x140317f30 @0x140471b40). Loaders store it verbatim: [def+0x40] @0x1403182ba
     (movzx from incoming arg5 [rsp+0xa0]=S+0x28) and @0x140318001 (movzx
     [rbp+0x4e0]=S+0x28). CORRECTION to SYMBOLS-J's 0x140318220 line: the stored
     byte is NOT 0x140903430's return (bool discarded). Writer census (whole-binary
     objdump scan, def-cluster functions): the ONLY [.+0x40] byte stores on a
     definition are ctor-reset 0 @0x14031834b (xor esi @0x140318327), @0x140318001,
     @0x1403182ba; all other hits are [rsp+0x40] locals or other structs. Editor
     callers pass 0 (virtual_176 @0x140876230/@0x140876487, then mov [rdi],rdi
     self-sibling @0x140876242) or a loop byte r14b (@0x14088357e inside
     fcn.140877700). Postinit/flip-apply only READ +0x40. Cache implication: flip
     is an immutable function of the definition pointer, so a cache keyed on the
     def pointer need not include it.
  2. ORIENTATION SETS + REGISTRY (23:33 next step 1 solved). Each named/file
     definition is loaded EIGHT times (loop cmp 8 @0x140471981/@0x140471c8e), once
     per flip combination; postinit pre-flips each copy's data (finding 3). Every
     copy gets all 8 sibling pointers written at def+0x00 (@0x1404719b2 /
     @0x140471ce0 movups loops; editor single def: [def]=def). Builders append
     each copy to registry T8 ring @+0xc8; wrappers 0x140471360 (by name) /
     0x1404714b0 (by file) append copy0 to registry ring @+0xf8, find-or-create a
     registry name entry in ring @+0x30 via 0x14046e640 (entry str16@+0x08,
     active@+0x44==1, id@+0x38 -> def+0x2e0), and set [def+0x270] by lowercased
     name-list match via 0x140470dd0 (T16 name ring at arg+0xf0; copies 1..7 forced
     [def+0x270]=0 in builders). Registry loads run at APPINIT, not per vehicle:
     sole chain is factory 0x14084b0d0 -> 0x1405e7b20 (rcx=app+0xbb670 @0x1405e7d99)
     -> 0x14046ea00 (scans "/data/definitions" @0x140b852a8 + component_mod_assets)
     -> 0x14046fb20 (scans "/data/components" @0x140b852e8, .bin) -> wrappers above.
     vehicle_load_and_validate @0x1405ddc50 does NOT call any of this (direct-call
     BFS: registry loaders absent within 4 levels / 696 funcs; component creation
     reaches defs via virtuals and registry finds - 0x14046e640 callers also
     include 0x140778740/0x140783450). Editor embedded def (editor+0x1758) is a
     SEPARATE object reset by 0x140318310 (editor virtual_16 @0x14086e371); editor
     edits cannot mutate in-sim registry defs (save->sim reload re-ctors), so
     in-sim definitions are always ctor+XML+postinit products.
  3. POSTINIT 0x14031e330 DECODED (23:33 next step 2). 2431B, 5 callers (both
     loaders + editor v16 @0x14086e395 + editor v176 x2). Head: replaces owned
     shape object at def+0xf0 (alloc 0xc0 via 0x140cc36d8, ctor 0x1400fa0f0 @0x14031e39a,
     old destroyed via vcall+0 arg=1); if def flags+0x2b8 & 0x400, replaces again
     with 0x80 alloc ctor 0x1400f7fc0 fed bbox-half doubles from +0x11c..0x130
     @0x14031ec12-43. Calls slot_array60_bounds_accumulate @0x14031e3c7. Then
     switches on def type@+0x2ac (XML "type", finding 5), 0..66 table @0x14031ecb0
     (types 3/15/23/26 fall straight to tail): per-type helpers 0x14031ab90 (type0),
     0x14031b360 (most types; itself just 3 ensure-by-name calls gated flip==0 +
     str len!=0 @0x14031b374-3fc), 0x14031b0e0/0x14031c0b0/0x14031b420/0x14031d4f0/
     0x14031be20/0x14031e0e0 single-type tails, interleaved with direct
     0x14031a860 calls pairing subobjs def+0x3a0/0x4e0/0x580/0x620/0x6c0 with name
     str16s def+0x760/770/780/790/7a0. Tail (@0x14031e963): sign matrix from flip
     byte to def+0x7b0..0x7f0 floats+parity byte; apply_flip_signs 0x140326230 per
     set bit (@0x14031ea0f/23/38); centre floats def+0x110/114/118 = mean of
     flag-bit0 voxel positions x0.25f (const @0x140bb403c) @0x14031ea60-eaf7;
     per-surface rebuild via 0x1402f9f70 for rings +0x48 (flag0) / +0x60 (flag1);
     named96 matrix recompute direction_matrix3x3_from_code(orientation@+0xc,
     entry+0x14) @0x14031eb96; tail-call 0x14031edc0. NO def ring-header writes
     anywhere in postinit or its switch helpers (spot-checked slices).
     apply_flip_signs @0x140326230 (1973B) mutates the copy in place: signs
     (arg?-1:+1), scales scalar fields (+0x340.., +0x800.., +0xda8.., +0xe44..),
     negates slot64 pos int3s and remaps code@+0x2c for type2/3 entries, negates
     T24 rings at +0xed8/+0xef0, swaps bbox min/max. (a70 still remaps code at
     lookup for types 2/3 - callers pass unflipped codes; both layers now documented.)
  4. HEAD/CAP INVARIANT NOW PROVEN for definition rings (closes 23:04 finding 7 +
     masking caveat): grow is always max(2cap,0x20) (loaders, append helpers,
     builders); shrink is cap/2 only when count<cap/2 && cap>0x20 (editor slot64
     delete @0x140875a10-20 verified this session: shift-left wrap-aware @0x140875990,
     count-- @0x1408759f4, free-to-empty @0x140875a00); clear frees to cap=0.
     Caps are therefore 0 or a power of two >=32 under every observed mutation.
     Heads: ctor/clear/resize write 0; no examined loader/postinit/flip-apply/
     delete path writes def ring heads (+0x54/+0x6c/+0x84/+0x9c/+0xb4/+0x24c) -
     heads are 0 for definition rings, so slot==index until count and masking
     (slot & (cap-1)) is safe for definition slot64/named96/voxel/surface rings
     whenever cap>0. Scope: definition rings only; generic rings elsewhere keep
     the div form until their head writers are censused.
  5. XML TAGS RESOLVED (23:33 next step 3): entry96 type reader 0x140940810 =
     tag "coupling_gender" @0x140b63198 (find child 0x1408da990 / attr-chain
     fallback, atoi64 0x1409b7964 -> dword @0x14094086c; %lld serialize). Same
     reader shape: 0x1409412a0 "category"->def+0x2a8, 0x1409414e0 "type"->def+0x2ac
     (both called from xml_load @0x14031902f/041, next to "name"->+0x298
     @0x14031900b and "mass"->+0x2b0), 0x140940150 "rotation"->surface130+0x10,
     0x140940390 "shape"->surface130+0x38, 0x1409405d0 "trans_type"->surface130+0x3c.
     0x140903430 = vehicle_definition_load_named_xml (330B): inits stack XML doc,
     copies name, calls 0x140190860 (load-by-name, mode 5 @0x1409034bb); on nonzero
     calls element_load(doc, struct16, doc, def) @0x14090351b, returns 1 else 0.
     Sole caller 0x140318220 (return discarded, finding 1).
  6. CTOR SPLIT CLARIFIED: 0x1403176a0 (2188B) is the full fresh-alloc ctor
     (all fields/str16s/a0-inits via 0x1402cd4d0/floats), ending with a
     0x140318310 reset call + [def+0x2ac]=0 @0x140317f13-18; 0x140318310 is the
     reset/reload ctor (clears rings, zeroes flip/scalars, re-inits defaults).
     Fresh defs pay reset up to 3x (3176a0 tail -> 318220/317f30 head) - harmless,
     load-time only. Definition object size is exactly 0x2d10 (allocs @0x140471740/
     @0x140471ac0), closing the ">=0x2d10" wording. a0 init (0x1402cd4d0) vs reset
     (0x1402cd5c0) symbolled; ensure-by-name 0x14031a860 searches a 48B-stride ring
     passed as a stack arg (subobj ring offset unresolved - next step).
  7. RING56 UNKNOWN CALLER TRIAGED (23:26 next step 4, deprioritized item done):
     @0x1403eea70 is a small consumer (owner=[this+0x58] @0x1403eea8d, name str16
     this+0x350, then idx=[entry+0x2c]/[entry+0x28] into entry+0x20 array exactly
     like indicator @0x1403e7ed8). No sibling named96/slots64 store; not a filler.

- Proposed fixes (not applied; analysis lane only):
  - B's masking question is now ANSWERABLE YES for definition rings: heads==0 and
    caps are powers of two >=32 (or 0 with count 0) by construction under grow,
    editor-delete shrink, and clear (finding 4). slot & (cap-1) plus plain index
    iteration replaces the per-step div in a70/c80/modular inlines for in-sim
    (and editor) definitions. Keep div (or a cap==0 guard) for generic non-def rings.
  - Caching: flip byte and entry contents are immutable after postinit for in-sim
    copies (writers censused, finding 1/3), and registry defs are preloaded once
    at app init (finding 2) - per-component cached entry pointers keyed on def ptr
    remain valid for the session; editor def is a distinct object whose contents
    mutate via editor ops, so editor-side caches still need invalidation on edit.
    Slot64 cache keys unchanged ((type@+0x34, int3@+0x20, code remapped by flip));
    named96 keys unchanged ((name_a, name_b, coupling_gender@+0x58)).
  - No new fix proposed this session.

- Exact next step (J lane): (1) Identify 0x14020fff0 (tail call of both builders,
  args edx=0x80/r8d=0x80/r9d=4/stack=&firstdef+0x278 @0x1404719f1/@0x140471d24) -
  possible writer of def+0x2cc0 variant (modular_engine switch key; writer still
  not found - only 2 false-positive disp32 stores binary-wide). (2) Resolve
  0x14031a860's ring stack-arg offset inside the a0 subobject (trace [rsp+0x98]
  through 0x14031b360/0x14031e330 call sites) and slice 0x1402cdd40/0x1402cd680 to
  name what ensure-by-name appends/merges. (3) Optional: postinit single-type
  alloc helpers (0x14031ab90 etc. + shape ctors 0x1400fa0f0/0x1400f7fc0) only if a
  def-ring write surfaces. (4) Editor fcn.140877700 r14b loop origin (87623d-style
  flip byte in editor preview builds) if editor defs are ever cached.
  Scratch: worker-J/scratch/session_20261209_0053/ (obj_1403176a0, obj_14031e330
  (0008), obj_140326230, obj_14031a860, obj_14031b360, obj_140318310, obj_140471360/
  4714b0/4715a0/471a50, obj_14046ea00/46fb20/46e640/470dd0/4709c0, obj_1405e7b20,
  obj_140903430 (0008), obj_140940810/9412a0/9414e0 (0008/0053), obj_1402cd4d0/2cd5c0,
  obj_1402f9f70, obj_140190570/190860/190790); whole-binary objdump_all.txt reused
  from session_20261209_0008/.
  Symbols: symbols/SYMBOLS-J.txt (+23 lines incl. 2 corrections); types:
  types/TYPES-J.h (sibling_defs_00, centre/flags/name/type fields, coupling_gender,
  surface tags, embedded_struct_a0, registry_name_entry).

## 2026-12-09 01:01 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries (23:04-00:56), PROGRESS-B.md tail
  (00:55 entry is Bullet/render, no J-lane impact), SYMBOLS-J/TYPES-J. No REA/Ghidra
  (light worker). Method: objdump slices grouped by scratch/afl.json (13,469 funcs;
  reused session_20261209_0008/objdump_all.txt whole-binary disassembly for lea/disp
  censuses — no fresh `aaa` this session, afl_new.json diff was zero last session) plus
  PE COL/TTD walks (pefile) for vtables in 0x14020fff0. New slices in
  scratch/session_20261209_0100/ (obj_14020fff0, obj_14031a860/b360/e330/ab90/etc,
  obj_1402cdd40/2cd680, obj_1403174e0, obj_140903110, obj_140183600, obj_1408ea180,
  obj_1408e5280, obj_1403176a0, obj_140318e30, obj_1401911f0, obj_140944*/945* readers,
  obj_win_140883300, obj_140877700). Targets per 00:56 next steps (1)-(4): ALL FOUR
  addressed; (1) variant writer and (2) ensure-by-name ring both solved.

- Concrete findings:
  1. VARIANT-ID WRITER SOLVED (00:56 next step 1): def+0x2cc0 (modular_engine
     switch key) is the XML int `engine_module_type` @0x140b66b00, written in
     vehicle_definition_xml_load @0x140318e30 by `lea r9,[rsi+0x2cc0]` @0x14031a6b2
     (rsi=def, @0x140318e65) + call xml_read_int_engine_module_type @0x140944af0
     @0x14031a6bf (566B reader, tag inside callee, atoi64 0x1409b7964 @0x140944b47).
     The write is indirect through the out-pointer, which is why every prior
     disp32-STORE scan for [reg+0x2cc0] missed it (the only def-cluster lea site;
     other +0x2cc0 leas are unrelated structs, e.g. pointer field @0x14023a236).
     Ctor default 0 via qword@[def+0x2cbc]=0 @0x140318d89 in vehicle_definition_
     ctor_reset. Full tail type-field family now mapped (all int readers 566B,
     same shape; fields in TYPES-J): rocket_type@+0x2ca8 (0x1409448b0, ctor=1
     @0x140318d78), engine_module_type@+0x2cc0 (0x140944af0), steam_component_
     type@+0x2cc4 (0x140944d30) — steam switch sampled: owner=[this+0x58]
     @0x14040f488 then movsxd [owner+0x2cc4], cmp 0xf — nuclear@+0x2cc8
     (0x140944f70), tool_type@+0x2ccc (0x1409451b0), radar_type@+0x2cd0
     (0x1409453f0), oil_component_type@+0x2cd4 (0x140945630),
     data_logger_component_type@+0x2cd8 (0x140945870), rudder_type@+0x2cdc
     (0x140945cf0), metadata_component_type@+0x2ce8 (0x140945ab0, ctor dword 0
     @0x140318d9e). Neighbour scalars in same tail: weapon block (+0x2c68..
     0x2ca4, +0x2938 weapon_type/0x1409441f0, +0x293c weapon_class/0x140944430,
     +0x2940 weapon_belt_type/0x140944670, +0x2944 weapon_ammo_capacity) is
     gated by cmp [def+0x2ac type],0x2c @0x14031a483 jne->rx_range @0x14031a5e2;
     radar_range/speed@+0x2cac/b0 (float reader 0x1408f3de0), rope_hook_offset
     float3@+0x2cb4 (xml_read_float3 0x1401911f0, 3x float-store @0x1401912b1/42f/
     451), piston_len/cam@+0x2ce0/e4, max_item_capacity@+0x2cec (default 0x10),
     lua_filename str16@+0x2cf0 (last xml_load read @0x14031a815), unnamed
     str16@+0x2d00 (ctor "" only).
  2. 0x14020fff0 IDENTIFIED — and it is NOT a variant writer (00:56 next step 1
     alternative closed negatively): `vehicle_definition_deferred_create_
     enqueue` (267B) is a lazy once-per-cell deferred-event enqueue. Args from
     both builders (@0x1404719f1/@0x140471d24): ring8=builder arg (r13/rsi,
     threaded unchanged from scan->wrapper args), ints (0x80,0x80,4,0 — r9d =
     [r8+4] with r8=0 after sibling-copy loop), stack arg6=&firstdef+0x278.
     Body: if *[cell]!=0 return @0x140210023; else [cell+8]=ring @0x140210029,
     alloc 0x10 object with final vptr 0x140ba4a68 = c_resource_object_target
     (COL->TD ".?AUc_resource_object_target@@" verified by pefile walk; first
     store 0x140b62cf8 is base c_resource_object_base), stored *[cell]=obj;
     alloc 0x20 event_create_object_target@c_resource_manager_deferred (final
     vptr 0x140b662d8, TD verified) with +8=target ptr, +0x10/+14/+18/+1c =
     the 4 int args; appends event ptr to ring8 (grow slot_array_resize_8
     @0x1402100b8, div append @0x1402100d2). Cell at def+0x278 is zeroed by the
     FULL ctor @0x140317922/929 ([+0x278]/[+0x280]=0) but NOT by ctor-reset
     0x140318310 (no store) — fresh defs enqueue exactly once; only copy0 of a
     set is enqueued (builders pass firstdef cell). Ring identity beyond
     "caller-supplied deferred queue threaded from app-init factory through
     0x14046ea00/0x14046fb20 -> wrappers -> builders" not resolved (out of lane).
  3. ENSURE-BY-NAME RING RESOLVED — prior "in-subobject offset" hypothesis was
     wrong (00:56 next step 2): vehicle_definition_subobj_ensure_by_name
     @0x14031a860 signature is (rcx=def [homed, unused], rdx=subobj_a0,
     r8=name str16, r9=manager, stack5, stack6=cache_ring48). Stack6 is the
     searched ring48 ([rsp+0x98] @0x14031a886; div @0x14031a8b6; entry48 =
     str16@+0x00 len@+8 + memcmp 0x1409a1850). Sources differ by loader:
     by-name 0x140318220 passes NULL (xor ebp @0x140318266 -> stack6 @0x1403182bd,
     cache always misses); by-file 0x140317f30 passes &stack ring48 at
     [rsp+0x78] (zeroed @0x140317f92, stack6 @0x14031800a), populated BEFORE xml
     load by vehicle_definition_populate_blob_ring48 @0x1403174e0 @0x140317fb6
     -> blob_ring48_load_or_write @0x140903110 (clear @0x14090313b, u16 count
     from stream, appends via NEW slot_array_resize_48 @0x1408e5280 T=48
     `lea [rsi+rsi*2]` shl4 @0x1408e52a2, inits str@0 + blob@+0x10 zero +
     str@+0x20, fills via 0x140941140) and destroyed after postinit by
     slot_array48_clear_all @0x1408ea180 @0x1403181d0 (frees bufs at entry
     +0/+0x10/+0x20). Hit path: embedded_struct_a0_apply_blob(subobj,
     entry+0x10, arg5) @0x14031a976. Miss path: temp name copy ->
     vehicle_definition_subobj_load_named_blob @0x1402cdd40 @0x14031a944, which
     calls named_blob_load_by_type_locked @0x140183600(manager, type=5, name,
     &out) and applies via apply_blob ONLY if return al==0 (@0x1402cddca;
     183600: mutex-locked, type>5/empty-name ->1, type4 ->0, types 0/1/2/3/5 ->
     path-build 0x140182dd0 + load 0x140182d10 bool, table @0x1401838c0 —
     polarity recorded as observed, semantics of 182d10 not decoded).
  4. SUBOBJ APPLY_BLOB @0x1402cd680 DECODED structurally (1723B): resets subobj
     (0x1402cd5c0), [sub+0x28]=arg3, byte[sub]=1; parses blob {buf,len} stream:
     chunk0 with size-tag 0x13 -> 28B-element array at sub+0x18 (per-elem 4
     colour bytes @+0xc..f remapped via sub+0x88 palette @0x1402cd7c0), u16
     array at sub+0x08 (count*2 alloc @0x1402cd885), temp-copy build via
     0x1408f74b0 @0x1402cd97a; then 128B-element section array (0x1408d7d30,
     stream fills @0x1402cda10+); final loop dispatches each section by word
     @sec+0x78 in {0,1,2} into the subobject's OWN T56 rings at +0x40/+0x58/
     +0x70 (grow slot_array_resize_56 @0x1402cdbb3/@0x1402cdc12/@0x1402cdc75,
     56B entry = word@0, word@2, qwords @+8..0x30 from sec+0x40..0x68). So a0
     subobjects are parsed-binary-asset containers (28B/2B/128B/56B sub-arrays);
     their identity beyond that is not asserted. Direct postinit calls to
     2cdd40 (subobjs def+0x580/0x620 @0x14031e8c7/938) bypass the ring48 search
     entirely — same miss path, no cache lookup.
  5. EDITOR FLIP-BYTE LOOP CORRECTED (00:56 next step 4): the r14b at
     0x14088357e is NOT a loop byte. Two gap functions (absent from afl.json,
     after int3 pads; lea-refd as callbacks @0x14087c1a4/@0x14087ca09/
     0x14087ca46) at 0x1408834f0 and twin 0x140883630 each: stack-allocate a
     definition at [rsp+0x50] (frame 0x2d70, ctor 0x1403176a0), call init_with_
     flags 0x140318220 with flip byte = r14b where r14d=xor 0 @0x14088353c/
     0x14088367c (constant 0), copy the stack def's +0x290 str16 len/buf to
     editor+0x1ac0 (twin A) or editor+0x1ad0 (twin B), then fake-owner cleanup
     0x1408846d0. Editor preview defs are therefore always orientation 0,
     consistent with 00:56 finding 1; stored-buffer destination is the only
     A/B difference found.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Cache/masking conclusions from 00:56 stand and are strengthened:
    every def+0x2ccx type int (finding 1) is written exactly once during
    xml_load (ctor default -> XML value) and never afterwards in any examined
    path, so per-component cached entry pointers keyed on the def pointer
    remain valid for the session; the variant ints are part of that immutable
    key material for modular_engine/steam/etc. dispatch.
  - Load-time note only: by-file definitions pay a full ring48 populate +
    per-subobj stream parse in postinit (findings 3-4) while by-name
    definitions always take the named-load miss path; both are load-time, not
    per-tick. No action proposed without load profiling.

- Exact next step (J lane): (1) Optional/low-priority: decode 0x140182d10
  return polarity (true=skip-apply in 2cdd40) only if subobj blob loading
  becomes perf-relevant; otherwise drop. (2) Deferred-event consumer: find
  who drains the ring8 that 0x14020fff0 appends to (threaded from app-init
  factory args through 0x14046ea00/0x14046fb20) and what the event fields
  (128,128,4,0) mean — only if it intersects component creation; variant
  question itself is closed. (3) def+0x2938..0x2947 weapon_type/class/belt/
  ammo_capacity fields sit just before the def+0x2948 a0-array — identify the
  containing sub-struct only if a consumer needs naming. (4) Broader FOCUS
  close-out candidates if continuing: surfaces130 composite subobjects
  (+0x40/+0xb8, builders 0x1402cfcb0/0x1402d50d0) identity, or a whole-binary
  census of ring-header (+0x00/+8/+0xc/+0x10) reuse beyond the definition
  (resize catalog of 53 exists; consumer census does not).
  Scratch: worker-J/scratch/session_20261209_0100/ (see What I looked at).
  Symbols: symbols/SYMBOLS-J.txt (+26 lines incl. 1 correction);
  types: types/TYPES-J.h (def tail +0x2c68..0x2d10, deferred cell +0x278,
  pw_j_blob_entry48, a0 ring correction).

## 2026-12-09 01:05 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (last entry 01:01), PROGRESS-B.md tail, SYMBOLS-J/TYPES-J. Recovered an interrupted prior cycle's slices in scratch/session_20261209_0102/ (8 objdump files; that cycle verified polarity/registry chain but crashed before writing progress). No REA/Ghidra (light worker). Reused session_20261209_0008/objdump_all.txt for address verification; no fresh `aaa` this cycle (afl.json diff was zero last session; helper addresses unchanged). Targets: prior 01:01 next steps (1) 0x140182d10 polarity, (2) deferred-event consumer/registry chain, plus FOCUS-level reuse summary.

- Concrete findings:
  1. FILE READ POLARITY SETTLED (01:01 next step 1, low-priority item): 0x140182d10 = file_read_all(path, out_str16): fopen mode "rb" @0x140ae21a8, size check, alloc+read into out, frees on mismatch; returns al=0 on success (path @0x140182dc4 sets al=0) and al=1 on fopen failure (0x140182dbd). This matches 0x1402cdd40's "apply blob only if return al==0" @0x1402cddca. Symbol added (SYMBOLS-J +1 line).
  2. APP-INIT REGISTRY CHAIN CONFIRMED (01:01 next step 2, structural): factory 0x14084b0d0 -> init 0x1405e7b20 (rcx=app+0xbb670 @0x1405e7d99) -> 0x14046ea00 (scans "/data/definitions" @0x140b852a8) -> 0x14046fb20 (scans "/data/components" @0x140b852e8, .bin) -> by-name/by-file builders 0x140471360/0x1404714b0, which call vehicle_definition_init_with_flags 0x140318220 (flip byte 0..7) and enqueue a deferred event via 0x14020fff0. Deferred-event ring8 is caller-supplied (threaded from factory args through 0x14046ea00/0x14046fb20 -> builders); its consumer (c_resource_manager deferred queue) is OUTSIDE the definition/ring focus and is not resolved this session. No in-sim vehicle_load_and_validate path touches registry loading (direct-call BFS negative from prior session), so registry defs are immutable for the session.
  3. RING-CONTAINER REUSE SUMMARY (FOCUS core question, compiled from existing catalog + prior sessions; no new binary work this cycle): resize instantiations = 53 distinct entry sizes (T in {1,2,4,8,12,16,20,24,28,32,36,40,48,56,60,64,72,76,80,88,96,104,112,128,136,144,152,160,168,176,184,200,216,224,232,240,248,256,272,280,288,312,344,352,368,384,408,464,512,624,952,1504,9776}), all in 0x1408e1290..0x1408f1500, same alloc+wrapped-memcpy+free+head=0 shape. Dominant counts: T=8 has 3065 call sites (events/tasks), T=2 has 320 sites/12 funcs, T=24 has 145 sites/76 funcs (vehicle slot64-adjacent? no — 24B is c_game_state_simulation ring), T=32 has 112 xrefs. Find helpers: component_table_find_slot @0x140324a70 (372 sites/58 funcs, 64B entries, owner+0x78), component_table_find_by_name_pair @0x140324c80 (10 sites, all modular_engine virtual_24, 96B entries, owner+0x90), slot_array56_find_by_name @0x1403252e0 (4 sites, owner+0x240). Generic ring API family (clear/get/append/remove) completed for T=64/96/60/56/8 and the 0x1408ca-cb cluster. Conclusion: the ring-array container is the universal collection primitive across the binary (events T=8, definitions T=64/96/60/56, vehicle components T=64/96, editor, UI dropdowns, blob loaders T=48, etc.); every observed grown ring has head==0 and pow2 caps (>=32 or 0), so div-per-iteration in finders can be replaced by wrap-once iteration / masking for in-sim definition rings (masking caveat from prior sessions still applies only to definition rings, not generic rings).
  4. No new function names this session beyond file_read_all (SYMBOLS-J +1). TYPES-J unchanged.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Reuse conclusion strengthens the existing perf notes: (a) modular_engine virtual_24's 90 inlined c80 scans are the dominant per-tick cost among ring consumers; (b) T=8 ring (3065 sites) is the next candidate for a reuse audit if per-tick work is suspected, but most T=8 sites are load/init-time or event queues, not hot loops — needs a caller-class census before any proposal.

- Exact next step (J lane): (1) Optional close-out items from 01:01 still open and low priority: surfaces130 composite subobjects identity (+0x40/+0xb8, builders 0x1402cfcb0/0x1402d50d0) and def+0x2938..0x2947 weapon_type/class/belt/ammo_capacity naming; tackle only if a consumer needs them. (2) Deferred-event consumer census is OUT of J lane (resource manager); leave to whoever owns it. (3) If continuing core-ring work, the highest-value remaining FOCUS item is a whole-binary census of ring-header *consumers* (functions reading {buf,cap,head,count} with head possibly nonzero) to settle whether any subsystem relies on nonzero head — this gates replacing div with masking globally rather than only for definition rings. Use the existing resize_sites2.txt + a fresh objdump scan grouped by afl.json; expect several hours of CPU. (4) Check REJECTED.txt for any J lines before next symboling batch.
  Scratch: worker-J/scratch/session_20261209_0102/ (8 slices), plus existing resize_catalog.txt/resize_sites2.txt/scan_*.txt.
  Symbols: symbols/SYMBOLS-J.txt (+1 line); types: types/TYPES-J.h (unchanged).

## 2026-12-09 01:12 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries (23:04-01:01), PROGRESS-B.md tail
  (render/physics entries, no J-lane change), SYMBOLS-J/TYPES-J. Recovered the unwritten
  01:02 session's slices (scratch/session_20261209_0102/: builders 0x1402cfcb0/0x1402d50d0,
  blob path builder 0x140182dd0, reader 0x140182d10, scan/factory chain) and verified them;
  new slices in scratch/session_20261209_0110/ (deferred event execute/dtor, target create
  chain, drain 0x1401a3bc0 + clear 0x14089da60, ring helpers 0x1408db190/1e0, 0x1408cfc60/d0,
  resize28 0x1408e96e0, template init 0x140083ef0/0x1402ceea0, mod-roots getter 0x140182900,
  windows for +0xbba08/+0xcdac8 refs). No REA/Ghidra (light worker); grouped by prior
  afl.json over the 0008 whole-binary objdump (no fresh `aaa` needed). Targets per 01:01
  next steps (1)-(4): ALL FOUR addressed; (2) deferred consumer Solved, (4) surface
  builders Solved, (1) blob polarity Solved, (3) weapon tail resolved (negative).

- Concrete findings:
  1. BLOB READ POLARITY (01:01 next step 1, SOLVED): `named_blob_read_file_all`
     @0x140182d10 is a plain whole-file reader: fopen(path,"rb" @0x140ae21a8) via
     0x1409afcac @0x140182d24; returns 1 on fopen failure (@0x140182dbd), else
     seek-end/tell, (re)alloc [out] to file size if [out+8]!=size (@0x140182d5f-88),
     fread via 0x1409b09a8 @0x140182d99, fclose, returns 0. So in
     vehicle_definition_subobj_load_named_blob @0x1402cdd40, `al==0` = SUCCESS
     -> apply_blob runs; al==1 = file missing -> skip. `named_blob_build_path_for_type`
     @0x140182dd0: type0 "system/"+name, type1 "rom/"+name, type2/3 name verbatim,
     type5 "rom/"+name then probes "rom/<modroot>/<name>" (fopen) for each entry of
     the global mod-roots T16 ring @0x140cfed30 (singleton getter 0x140182900, 112B,
     TLS-guarded), overwriting out on EVERY hit (last hit wins observed; no break);
     common tail normalizes '/'->'\\' via 0x14017bcd0 @0x1401832e6. Type4 never
     reaches the builder (183600 returns 0 early, no file read - prior session).
  2. DEFERRED-EVENT CONSUMER SOLVED (01:01 next step 2): the T8 ring that
     vehicle_definition_deferred_create_enqueue @0x14020fff0 appends to is threaded
     unchanged: factory 0x14084b0d0 (rcx=app+0x120c0) -> 0x1405e7b20 passes
     r9=lea [r13+0xbba08] @0x1405e7d7d (r13=app+0x120c0, i.e. app+0xcdac8; the
     physics wrapper embedded at app_sub+0xbb9d8 has its deferred ring at +0x30:
     5e7b20 zeroes [rcx+0xbb9f8] @0x1405e7b6c = wrapper+0x20 world ptr) ->
     0x14046ea00 (r9 homed rdi, forwarded) -> 0x14046fb20/0x140471360 ->
     builders 0x1404715a0/0x140471a50 (r9->rsi) -> 20fff0 rcx=rsi @0x140471d21.
     Drain: `physics_wrapper_step_and_drain_deferred` @0x1401a3bc0 (138B, callers
     0x1405f6bee, 0x14088a01b): byte [wrapper+0x1e8]=1; stepSimulation via
     [[wrapper+0x20]+0x60] with timeStep=1/60 double (0x140bb4390=0.0166666675),
     maxSubSteps=1000, fixed=1/180 double (0x140bb4308=0.00555555569) => ~3
     substeps/call steady-state (DIFFERS from B's adaptive 0x1405e6870 path:
     fixed 1/60 or 1/60/120/180 there - two distinct step callers exist, do not
     conflate); then per element of ring@wrapper+0x30 (entries+0x30/cap+0x38/
     head+0x3c/count+0x40) call [elem vtable+8](elem, wrapper) @0x1401a3c18;
     clear via slot_ptr_array_clear_all_dtors @0x14089da60 (vcall+0(elem,1) +
     free array + zero header); post-step 0x1401a3a10; byte+0x1e8=0.
     Event execute (target flavour) @0x14020f4e0: builds str16 "mm_resource_target"
     (0x140b0f350), calls resource_target_create_and_register @0x1401b2630
     (manager=wrapper arg, event ints, &name), stores result [target+8].
     1b2630: alloc 0x58, mm_resource_target_init @0x1401ade30 (width@[obj+0x2c]
     =max(w,1), height@[+0x30], name str16@+0x38), vptr 0x140b0b6e8,
     +0x4c=multisample, +0x54=flag, intrusive-append @0x1401ad130 to list at
     manager+0xc0 {head,tail,count} with node links prev@+0x10/next@+0x18/owner@+0x20.
     Event ints from builders are (128,128,4,0) = width,height,multisample,flag
     (args edx/r8d/r9d/stack5 @0x140471d10-1e; event fields @+0x10/+0x14/+0x18/+0x1c
     in 20fff0 @0x14021008c-9b). Target+8 release slot (virtual_8 @0x14020f170)
     calls 0x1408d7ef0(arg+0xc0, [target+8]) then zeroes. Event dtor
     @0x140210ea0: vptr reset to base 0x140bb02b0, sized-free 0x20 if flag&1.
     NOTE: 20fff0 has 15 call sites binary-wide (other subsystems pass their own
     manager rings); the drain pattern above is the physics-wrapper instance.
     An earlier false lead (mm_dev_ui_composite loop @0x1401d2690, ring@+0x28,
     rdx=slot remainder) was checked and rejected - not deferred drain.
  3. SURFACE SUBOBJECT BUILDERS SOLVED (01:01 next step 4): both 0x78 subobjects
     (elem+0x40 via builder @0x1402cfcb0 21501B flag0, elem+0xb8 via
     @0x1402d50d0 33967B flag1; same args from surface130_build_subobjects_
     from_position @0x1402fa07d/099: sub, shape=field_38, trans_type=field_3c,
     mat4x4, flag) share a skeleton: copy mat4x4 (16 dwords) to sub+0x30
     (@0x1402cfd10/@0x1402d5140), [sub+0x70]=shape (@0x1402cfd2d/@0x1402d5158),
     reset ring1@+0 and ring2@+0x18, load template entry from global .data table
     0x140cf4210+shape*0x70 (0x70B copied @0x1402cfdb0+; 9 entries +=0x70 to
     0x140cf4590, zero-init at static init @0x140083ef0 via zero-init
     @0x1402ceea0 - table is BSS, runtime-filled elsewhere, writer NOT found;
     template dword+0x60 tested 0->skip @0x1402d0235 / 3->first append block /
     else @0x1402cfef0 in 2cfcb0), then generate geometry:
     - ring1 @sub+0x00: T2 uint16 index ring (append slot_array_u16_append
       @0x1408db190 grow via resize_T2 0x1408ed3d0 max(2cap,0x20) div-append;
       get @0x1408db1e0). 2cfcb0 inlines appends (x102 resize sites, word store
       [rax+rdx*2] @0x1402cfe5b); 2d50d0 calls helper x60 + inline x165.
     - ring2 @sub+0x18: T28 vertex ring (resize28 NEW @0x1408e96e0 imul 0x1c;
       append_init @0x1408cfc60 zero-inits entry {qword0=0,dword8=0,dwordC=-1,
       qword10=0,dword18=0}; get @0x1408cfcd0 returns entries+slot*0x1c).
       Vertex field semantics NOT decoded (builder post-append writes unchecked).
     - trans_type is NOT stored in subobj (only [sub+0x70] scalar store in either
       builder); it selects a stack colour dword (0->0xffffffff, 1->0xff00a3ff,
       2->0xff808000, 3->0xffff6000, else 0xff000000) @0x1402d0cdd-0x1402d0d14.
       2d50d0 additionally transforms points via vec3_transform_point_mat4x4
       @0x1401784d0 (out=M*in+trans[0x30..38]) x51 and pack helper 0x1401763f0 x45.
     TYPES-J: pw_j_surface_subobj78 + pw_j_vertex_entry28 (init pattern only).
  4. WEAPON TAIL (01:01 next step 3): NO containing sub-struct boundary exists -
     def+0x2928..0x2947 are plain tail scalars immediately before the def+0x2948
     a0-array: camera_fov_min@+0x2928 (tag @0x140b66838, default 1.22f const
     0x140bb43cc @0x14031a3fe; ctor bits 0x3f9c28f6 @0x140318ccd),
     camera_fov_max@+0x292c (tag @0x140b66868, default 0.5f; ctor qword
     0x3f000000 @0x140318cdc), monitor_border@+0x2930 (tag @0x140b66858),
     monitor_inset@+0x2934 (tag @0x140b669b8), then the type==0x2c-gated ints
     weapon_type@+0x2938/class@+0x293c(ctor 1)/belt@+0x2940/ammo_capacity@+0x2944
     (tag "weapon_ammo_capacity" @0x140b66a08 via generic int reader 0x1408f36c0
     @0x14031a4df). TYPES-J pad split accordingly. (fov min default > max
     default as observed - record only, semantics unverified.)

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Deferred-drain note for B: events execute AFTER the physics step
    inside 0x1401a3bc0 (not mid-step), and the ring is cleared every drain
    (cap freed to 0 via 0x14089da60) - so the definition target event (128x128
    mm_resource_target) is created on the first wrapper step after registry load
    and its event object freed same drain; cost is one alloc+create per definition
    set at load, not per frame. No perf action implied.
  - Step-rate note (cross-lane, for B/human): 0x1401a3bc0 hardcodes fixed dt
    1/180 with timeStep 1/60 (~3 substeps/call) vs B's adaptive path in
    update_thread_task @0x1405e6870 (1/60 default). If both drive the same
    wrapper in different modes this is intentional-looking; flagged only so the
    two paths are not merged in reconstruction.

- Exact next step (J lane): (1) Shape template table writer: find who fills
  0x140cf4210+shape*0x70 entries at runtime (esp. dword+0x60) - search stores via
  computed base (global ptr written @0x140cf4208 sites @0x14008e5af/0x1401bd7a9)
  and consumers of get_by_index helpers 0x1408cfcd0/0x1408db1e0 (vertex/index
  readers in render) to name pw_j_vertex_entry28 fields. (2) Context of the two
  0x1401a3bc0 callers (@0x1405f6bee after call 0x1405e4b00 with rcx=rsi; @0x14088a01b
  with rcx=lea [rdi+0xb5688] editor-ish) to confirm which modes use the 1/180
  fixed path. (3) Whole-binary ring-header reuse census beyond the definition
  (resize catalog of 53 exists; consumer census does not) if time remains.
  Scratch: worker-J/scratch/session_20261209_0110/ (obj_140182900/182d10(0102)/
  182dd0(0102), obj_14020f4e0/210ea0/20f170, obj_1401b2630/1ade30/1ad130,
  obj_1401a3bc0/1a3a10, obj_14089da60, obj_1408db190/1e0, obj_1408cfc60/cd0,
  obj_1408e96e0, obj_1401784d0, obj_140083ef0, obj_1402ceea0,
  win_140083e00_tableinit.txt, win_1405e75aa/140726fa9/14074200c/140778b14/
  1408526bc/140861671.txt; builders reused from session_20261209_0102/).
  Symbols: symbols/SYMBOLS-J.txt (+19 lines); types: types/TYPES-J.h
  (surface_subobj78, vertex_entry28, deferred event/target structs, def tail
  camera/monitor/weapon fields).

## 2026-12-09 01:13 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries through the parallel 01:12 entry
  (which solved blob polarity, deferred drain @0x1401a3bc0, surface builders, weapon
  tail — not repeated here), SYMBOLS-J/TYPES-J as amended by that session. No REA/Ghidra
  (light worker). Method: objdump slices grouped by prior afl.json over the 0008
  whole-binary dump; new slices in scratch/session_20261209_0105/ (builders, helpers,
  upload chain, pop-front helpers). Targets: the 01:12 entry's leftover gaps —
  vertex28 fields (its next step 1), shape-table writer (its finding 3 "writer NOT
  found"), and head-writer census spot-checks for generic (non-definition) rings.

- Concrete findings:
  1. SHAPE TABLE WRITER FOUND — CORRECTS 01:12 finding 3: the static-init gap function
     @0x140083ef0 (ends ret @0x140085de8) fills ALL 67 records 0x140cf4210..0x140cf5ef0
     (stride 0x70; lea census scratch/session_20261209_0105/shape_records.txt, 67 unique
     rcx leas), not 9: ceea0 x9 (records 0-8), cf1c0 x42, cef60 x16 (call census over the
     full function body). The 01:12 slice obj_140083ef0.txt was truncated after the first
     9 calls. SYMBOLS-J correction line appended; TYPES-J subobj78 comment corrected.
     Record-builder helper semantics (ceea0/cef60/cf1c0 per-record differences) not decoded.
  2. VERTEX28 FIELDS DECODED (01:12 next step 1, solved): +0x00 pos float3 = output of
     vec3_transform_point_mat4x4 @0x1401784d0 copied to the entry obtained via
     slot_array28_get_by_index @0x1408cfcd0 (@0x1402db262-275 in builder 0x1402d50d0);
     +0x0c packed colour dword via pack_4bytes_to_dword @0x1401763f0 (4 byte args ->
     dword bytes 0..3, @0x1402dbe70-87; observed bytes 0x28,0x28,0x28,0xff);
     +0x10 normal float3 (movss xmm8/9/10 @0x1402dbe8b-97). 12+4+12=0x1c exactly.
     TYPES-J pw_j_vertex_entry28 comment updated (struct body unchanged).
  3. POP-FRONT HELPERS = first nonzero-head writers found for GENERIC rings (spot-check
     for the pending head census): slot_ptr_array_pop_front @0x1408d2320 advances
     head=(head==cap-1?0:head+1) (cmovne @0x1408d2351), count--, free-if-empty,
     shrink cap/2 when count<cap/2 && cap>0x20. Consumers: ring8_pop_execute_move
     @0x1401b1880 (execute head via [vtable+0x20], pop, append ptr to ring+0x18 — called
     in a loop on ring at manager+0x240 by @0x1401b1b60) and ring8_pop_execute_destroy
     @0x1401b1920 (gap function; execute [vtable+0x28], scalar-deleting dtor [vtable+0]
     arg=1, head advance @0x1401b198a, free/shrink; called by @0x1401b19f0 with
     rcx=manager+0x240, ring header at rcx+0x30). Scope note: definition rings still
     never write nonzero head (prior sessions); generic event rings DO — masking/div
     replacement remains definition-scoped, as recorded before.
  4. GEOM78 UPLOAD CHAIN (stored-surface consumer): geom78_build_temp_and_upload
     @0x1402dd9c0 builds a stack geom78 (builder selected by r9b: 0x1402d50d0 vs
     0x1402cfcb0 @0x1402dda72-83), enqueues a deferred geometry object via
     deferred_enqueue_create_geometry_lazy @0x14020ff20 (twin of 20fff0: 0x10 event,
     target ptr only, final vptrs 0x140b772e8/0x140b68cf8) when index count != 0,
     memcpy's index (count*2) and vertex (count*0x1c) buffers out (@0x1402ddacb/ee),
     uploads via 0x1408f74b0, frees temp rings. shape_library_upload_all_variants
     @0x1402ddc00 loops 67 shapes x 3 cell arrays (16B cells at obj+0x0/+0x430/+0x860,
     variant combos (0,0)/(1,0)/(0,1)). geom78_array_build_all_shapes @0x140471f90
     (sole caller editor virtual_16 @0x14086e47f) builds 67 geom78s at obj+0x80
     stride 0x78 + appends 0x130 surfaces to rings at obj+0x08/+0x68. So stored
     surface geom78s are consumed by memcpy+upload at library/editor build time,
     not by the definition preview renderer (0x140327060 verified not to read them).
  5. WEAPON CONSUMER spot-check (corroborates 01:12 finding 4): gap function
     @0x1404268b0 reads owner=[this+0x58], flags+0x2b8 bit 0x2000, weapon_type@+0x2938
     (values 0..5, cmp 3/4), weapon_class@+0x293c cmp 4 — flat def scalars, no sub-struct.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Head-writer finding (3) reinforces the existing scoping: wrap-once/
    masking replacement of the per-step div is safe for definition rings (heads 0,
    pow2 caps) but NOT for generic event rings, whose pop-front helpers advance head
    and shrink non-pow2-preserving? (shrink is cap/2, still pow2 from pow2 start, but
    head != 0 so slot==index is false) — any global div replacement must keep the
    (head+i)%cap form for generic rings.

- Exact next step (J lane): (1) The 01:10/01:12 parallel session's scan_head census
  (scratch/session_20261209_0110/scan_head.py/txt) is the pending whole-binary
  head-writer census — read its output next session and reconcile with finding 3
  before proposing any global masking. (2) Record builders ceea0/cef60/cf1c0
  differences only if shape generation becomes relevant (low priority).
  (3) 0x1401b1b60-family manager identity (mm_resource manager at +0x240 ring) only
  if a consumer needs naming. Scratch: worker-J/scratch/session_20261209_0105/
  (obj_1402cfcb0/2d50d0/2f9f70/2dd9c0/2ddc00, obj_1408e96e0/8db190/1e0/8cfc60/cd0,
  obj_1401784d0, obj_1401763f0, obj_14020ff20/20fff0 + event neighbours,
  obj_140182d10/dd0, obj_140471f90, shape_records.txt).
  Symbols: symbols/SYMBOLS-J.txt (+9 lines incl. 1 correction);
  types: types/TYPES-J.h (vertex28 fields, shape-table 67-record correction).

## 2026-12-09 01:15 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries (through parallel 01:12/01:13 entries,
  which solved surfaces130 builders, deferred drain, vertex28, and spot-found pop-front
  head writers), PROGRESS-B.md tail (no J-lane change), SYMBOLS-J (pop-front trio already
  at lines 152-154 from the parallel session), REJECTED.txt (none). No REA/Ghidra (light
  worker). Method: the pending whole-binary head census per 01:13 next step (1), run as
  three streaming scans over session_20261209_0008/objdump_all.txt grouped by afl.json —
  scan_head.py (loose cap/head/count triple), scan_head2.py (quadruple + forward div-by-cap
  trace), scan_head3.py (head-store source provenance) — plus direct objdump slices of the
  pop-front family and a caller grouping for 0x1408d2320. New files in
  scratch/session_20261209_0115_head/ (NOTE: dir session_20261209_0110 is shared with the
  parallel 01:12 session; scan_head*.py/py outputs there are mine, obj_* files there are
  theirs — distinct names, no collision).

- Concrete findings:
  1. LOOSE SCANS OVERCOUNT BADLY — do not cite their totals as a ring census. Triple scan:
     31,046 quadruples / 5,265 functions. Quadruple scan: 15,626 / 3,911 functions. Any
     struct with fields at X+8/X+0xc/X+0x10 on one base register matches, so these are
     upper bounds polluted by unrelated structs. Validation targets ARE present with the
     right quadruples (a70 @0x140324a70 rcx X=0x78, c80 rcx X=0x90, append96/60 rbx X=0x0,
     resize24 rdi X=0x0, modular_engine rbx X=0x90 with 90 divs, ring56 rcx X=0x240), but
     the forward div-by-cap trace is unreliable in both directions: it traces 0/2 divs for
     a70 and 0/90 for modular_engine (srcmap loses the loop-carried cap register), yet
     reports div_by_cap>0 in 2,004 functions (coincidental register reuse). Head-store
     classification over quadruples (reg_or_mem 1,548 / movss 1,418 / imm_nonzero 366 /
     imm0 91) is likewise dominated by false quadruples. Scratch: session_20261209_0110/
     scan_head.txt, scan_head2.txt.
  2. PROVENANCE SCAN (scan_head3.txt): 5,014 dword stores to [base+hd] in functions that
     also load [base+hd-4] and [base+hd+4] somewhere: ZERO 1,023 stores/524 funcs, IMM
     953/243, OTHER_MEM 1,623/465, UNKNOWN 922/280, SELF (derived from the head slot
     itself) 403/172, CAP 65/34, COUNT 25/17. Sampled SELF events are almost all NOT ring
     heads: stack-local counters (inc [rbp+0x34] style in bt* virtuals) and, in
     vehicle_load_and_validate @0x1405ddc50, inc/sub counters at [rbx+0x10]/[rbx+0x28] with
     NO nonzero store to any definition head offset (+0x84/+0x9c/+0xb4 family) — its
     [.+0xc] stores classify ZERO. Limitations recorded honestly: the scan is alias-blind
     (pop_front itself is MISSED: base switches rcx->rbx and count is touched by
     add [rbx+0x10],-1 not a load) and lea provenance is mis-tracked, so this scan cannot
     prove absence of other nonzero-head writers; buf_loaded+non-stack SELF still has 98
     unverified events. It does show no obvious definition-ring counterexample.
  3. VERIFIED NONZERO-HEAD WRITERS = generic T8 pop-front family only (direct slices,
     reconciling 01:13 finding 3): `slot_ptr_array_pop_front` @0x1408d2320 (133B):
     slot=head%cap (div @0x1408d233d), entry=[buf+slot*8] (ptr ring), head advance
     `(head==cap-1 ? 0 : head+1)` via lea cap-1/head+1 + cmovne @0x1408d2351, store
     @0x1408d2355, count-- (@0x1408d2358), free+zero buf/cap if empty, else shrink cap/2
     via resize8 when count<cap/2 && cap>0x20 (@0x1408d237f-92). Call-site census: 18
     sites in 11 afl functions + 1 gap site (fcn.140240640 x3 @0x1402406e7+, fcn.140240a70
     x3, fcn.1401aa310 x2, c_application_state_game.virtual_24 @0x14084c850 x2,
     ring8_pop_execute_move @0x1401b1880 @0x1401b18b6, fcn.1401b2e90, fcn.140266330).
     `ring8_pop_execute_destroy` @0x1401b1920 inlines the identical advance for the ring
     at [arg+0x30] (div @0x1401b1936, cmovne @0x1401b198a, store @0x1401b1991). Slices:
     scratch/session_20261209_0115_head/obj_popfront.txt, obj_ring8popmove.txt,
     obj_ring8popdestroy.txt; caller census in session text above.
  4. SCOPE SETTLED (reconciles 01:13 finding 3 with all prior J sessions): nonzero head
     exists in steady state ONLY for generic event rings drained by pop-front (T=8 in
     every verified instance). Definition rings (slot64/named96/voxels/surfaces/SFX)
     still have head==0 under every observed mutation (ctor/reset/resize/grow/editor
     delete/loaders/postinit; provenance scan found no def-offset counterexample).
     Generic pop-front caps stay pow2 (grow max(2cap,0x20), shrink cap/2) but head!=0,
     so slot==index is false there even though masking would compute the right slot
     VALUE ((head+i)&(cap-1) == (head+i)%cap for pow2 cap). What masking must NOT do
     is assume head==0 for generic rings.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Restated scoping for any div replacement: replace per-step `div` with
    wrap-once iteration everywhere (valid for any head), and with pow2 masking ONLY
    where head==0 is proven (definition rings). A global "div -> mask + drop head"
    rewrite would break pop-front event rings (finding 3) even though their caps are
    pow2 — keep the (head+i) term. This closes the masking caveat that has been
    carried since 23:04 finding 7: the gate is head==0, not cap, and it is
    definition-scoped.

- Exact next step (J lane): (1) Optional completeness: enumerate INLINED pop-front
  copies binary-wide (pattern: cmp head,cap-1 + cmovne + store [x+0xc] + add [x+0x10],-1
  within ~15 insns; one verified inline @0x1401b1920) — the only remaining way a
  nonzero-head writer could hide from the caller census. (2) Manager identity for the
  ring at manager+0x240 (01:13 next step 3) only if a consumer needs naming. (3)
  Otherwise the FOCUS core questions are closed: ring layout {buf,cap,head,count},
  NO key hash (linear scan), insert=append-at-tail, lookup/iterate=finders+loaders,
  head writers (0 everywhere except generic pop-front), cap invariant (0 or pow2>=32
  under grow/shrink/clear for every observed ring family). Scratch:
  worker-J/scratch/session_20261209_0115_head/ (scan_head3.py/txt, cmov_census.txt,
  obj_popfront.txt, obj_ring8popmove.txt, obj_ring8popdestroy.txt) and
  session_20261209_0110/scan_head.py/txt, scan_head2.py/txt.
  Symbols: symbols/SYMBOLS-J.txt (no new lines — pop-front trio already symbolled by
  the parallel 01:12/01:13 session at lines 152-154; my slices agree with those lines);
  types: types/TYPES-J.h (unchanged).

## 2026-12-09 01:21 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries (through 01:15), PROGRESS-B.md tail
  (01:15/01:16 physics entries, no J-lane change), SYMBOLS-J/TYPES-J, REJECTED.txt (only
  pre-existing B/K lines). No REA/Ghidra (light worker). Method: the pending inlined
  pop-front census (01:15 next step 1) as two streaming whole-binary scans over
  session_20261209_0008/objdump_all.txt (2,701,442 insns) — v1 scan_popfront.py
  (same-base buf/cap/head window + head-derived store + count-dec) and v2
  scan_popfront2.py (ANY cmov-to-store-src within 5 insns of a [base+0xc] store,
  plus paired-window stores with alias-expanded bases), all contexts in
  scratch/session_20261209_0116_popfront/scan_popfront*.txt, manually triaged per
  candidate. Plus objdump slices of the newly found outlined helpers. No fresh `aaa`
  (afl.json diff zero last session; all new symbol addresses verified in afl.json).

- Concrete findings:
  1. INLINED POP-FRONT CENSUS COMPLETE for the cmov form (01:15 next step 1): v2
     produced 362 candidate stores to [base+0xc] (48 cmov-triggered: 43 also
     paired-window + 5 cmov-only; 314 paired-window-only). Manual triage of all 48
     cmov stores gives 31 pop-advance stores in 28 functions + 10 prepend stores
     (finding 3) in 7 functions; the other 7 cmov stores are rejected non-ring
     fields (finding 5). The 314 paired-window-only stores contain no further
     pop/prepend: zero have a lea ±1 into the store source reg, zero are RMW
     stores outside the builder/cursor clusters (finding 4), and the 190 with a
     div-by-cap in window ALL have count_dec=False (they are post-append
     entry-field stores, spot-checked below). v1 alone missed sites whose count
     decrement is register-mediated before the head store (e.g. sub ebx,1
     @0x1402fbf34 before mov [rsi+0xc] @0x1402fbf37) and whose zero operand is a
     pre-zeroed register (mov ecx,r14d/r15d/ebp @0x1401ddb31 et al.) — v2's
     cmov-fingerprint trigger catches both forms.
  2. POP-ADVANCE SITES (head=(head==cap-1?0:head+1) cmovne, count--): outlined
     forms are slot_ptr_array_pop_front @0x1408d2320 (133B, returns elem; store
     @0x1408d2355 — v1 missed it via the rcx->rbx base switch, v2 alias expansion
     catches it), NEW advance-only twins slot_array136_advance_pop_front
     @0x1408bc1a0 (106B, 2 calls @0x14053f6da/@0x140768ef5; shrink tail-jmps
     resize136 @0x1408e4bf0) and slot_array8_advance_pop_front @0x1408d3e90
     (106B, 2 calls @0x14059f662/@0x14059f897; shrink tail resize8), and NEW
     pop-destroy @0x1408d3fa0 (138B: sized-free(head elem,0x10) @0x1408d3fc0 then
     advance @0x1408d3fdd; 2 calls @0x140868737/@0x14086abf4). Inlined sites:
     triplet fn 0x140189020/150/280 (@0x1401890b2/e2/311, T8, free-if-empty tail);
     known destroy inline @0x1401b1991; @0x1401ddb39 (T24: slot*3*8, frees
     [elem+0x8] then pops); @0x14023f105, @0x1406942e2, @0x140869368 (all T8);
     T56 pop-if cluster @0x1402fbf37/@0x1402fc8fa/@0x1402ffe9c (slot*0x38, test
     [elem+0x24] vs a key reg, jne skip, else pop); T40 @0x140301967 (slot*5*8,
     test [elem+0x24]); T72 @0x140304108 (slot*9*8, test [elem+0x28]);
     event-float triplet @0x1404ed37b/@0x1404eeb49/@0x1404f0098 (preceding writes
     of consumed element floats to [rdi..], gated [rbx+0x1668]>0xa, then pop);
     physics pair @0x14050f678/@0x14050f781 in fcn.14050ee70 (distance-squared
     comiss gates); serializer trim @0x1407436d5 (holder ring at +0xc88: after
     the QPC-delta append @0x14074369e-6ad, if count [holder+0xc98]>0x78 pop one
     oldest — the trim half of B's 01:15 segment-A ring); @0x140769089
     (comiss-gated); vehicle-editor destroy loop @0x1407f8154 (v96 @0x1407f6c10,
     loop@0x1407f813c); @0x14085ee09; tick T4 @0x14086d4f9 (dword entries
     [rax+rdx*4], gate [rsi+0xce3c8]>0x64); @0x14089d533 (destroy head elem:
     call 0x14089e050(elem+0x18) + sized-free 0x30, then pop); and three sites in
     try-func @0x14092a310 (@0x14092a3d5/4c6: T160 entries, pop when
     [slot(head)+0]==[slot(head+1)+0]; @0x14092a536: comiss time-based pop).
     Common tail everywhere: count-- (mem add -1, or reg sub/lea-1 stored to
     [.+0x10]); if count==0 free array and zero buf+cap ONLY (head retains its
     just-advanced stale value while cap==0 — e.g. @0x1408bc1d5-dc); else shrink
     to cap/2 via resize_T when count<cap/2 && cap>0x20.
  3. NEW HEAD-WRITER CLASS — PREPEND (head=(head==0?cap-1:head-1) via test+cmovne,
     count++): 10 stores. Outlined: NEW slot_array16_prepend_init_str16
     @0x1408dba30 (134B, 7 calls; grow resize16 @0x1408dba5b, slot=newhead%cap
     div @0x1408dba88, zero entry + pw_str_reset_empty(entry) @0x1408dbaa3,
     returns entry), NEW slot_ptr_array_prepend @0x14092d530 (118B, 17 calls;
     grow resize8, entries[newhead%cap]=value @0x14092d599, returns value),
     NEW slot_ptr_array_prepend_init @0x14094ac50 (103B, 9 calls; grow resize8,
     returns &entries[newhead%cap] @0x14094acad). Inlined: fcn.14057c410 x4
     (@0x14057c75e/7cc/842 on ring r13, @0x14057ca29 on ring [rbp+0x6f]-loaded
     rbx; T8 incl. a float2 entry), @0x140707db4 (ring at [rdi+0xb0], T4 entries
     [rax+rdx*4], grow resize4 @0x1408e7fa0; after prepend+store, if count>8
     count-- @0x140707dd0 — sliding keep-newest-8 window: tail elem simply falls
     out of [head,head+count)), @0x14074de9a and @0x1407dd8c2 (T8). Codegen
     quirk in all outlined prepends: divisor reg is set by a redundant cmovne
     (both branches = cap, e.g. @0x1408dba71) — harmless. Prepend coexists with
     the append formula ((head-1)+count)%cap: prepend moves the segment start
     back, appends still land at head+count-1 mod cap.
  4. CURSOR-BUFFER FAMILY (not a ring — explains most paired-window rejects):
     functions @0x1401cb7b0/0x1401cbaa0/0x1401cbbe0/0x1401cbc80/0x1401cbd70/
     0x1401cbe50/0x1401cbf70/0x1401cc130 and callers @0x1401cf9a0/0x1401cfda0/
     0x1401cffa0 operate on {char* buf@+0, cap@+8, cursor@+0xc, field@+0x10}
     text builders: append loop is lea eax,[cursor+1]; cmp eax,[buf+8]; jae
     exit; mov [buf+cursor],byte; cursor++ stored to [.+0xc]; loop until NUL
     (@0x1401cba60-85 canonical). Strings verified: "callstack" @0x140b906e8,
     escapes "\\"/"\\u00", ',' and '\n' literals; @0x1401cf9a0 writes '{'(0x7b)/
     '['(0x5b) and increments field@+0x10 (cmp 0x10 after). Cursor is monotonic,
     NEVER wraps; the remaining ~300 paired-window stores are this family plus
     surface-builder entry fields ([entry+0xc]=packed colour in vertex28
     builders @0x1402cfcb0/@0x1402d50d0, base=entry not header), post-append
     entry-field stores (spot-checked @0x140236cd5 GAP: [rcx+0xc] field of the
     just-appended T8 element; @0x14067149b: T88 entry+0xc init; @0x140487f93:
     fresh-object field stores; @0x140874c5b: surface entry+0xc), and struct-init
     field sequences (e.g. @0x140487f93 cluster, CRT @0x1409b65a0).
  5. REJECTED cmov CANDIDATES (not ring heads): grow-newcap stores
     [rsi+0xc]=ebx @0x1400afbde and [rbx+0xc]=edi @0x1400b040e (cmovl clamps;
     a {buf,?,cap@+0xc} vector struct, [buf]=newbuf right after); direction-code
     small ints [r14+0xc]=edx @0x140326f75 and twin [rdi+0xc] @0x140392cf6
     (values 1/2/4/5 bucketed from cmp -1/1, then call 0x140327630 selector);
     locale-facet packing @0x14016e262/26c (shr/test cmovs into [rbp+8/+0xc] and
     [rdi+8/+0xc]); clamp-to->=1 field @0x1402f6fbf (cmovb, float struct);
     @0x14043c34f (cmovb in solid_rocket virtual_856, loads(buf/cap/head) all
     False); sign-select -128 @0x14057e108 (cmovs). The one countdec-nocmov
     candidate (@0x1401cbc30) is a cursor-buffer append (finding 4).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Scope update to the standing div-replacement guidance: wrap-once
    iteration remains valid for every ring (prepend only changes head by -1,
    still handled by (head+i) term). Masking slot&(cap-1) remains safe ONLY
    where head==0 is proven (definition rings) or with the head term retained;
    generic rings additionally move head BACKWARD (prepend, finding 3), so any
    optimisation assuming monotonic head growth is invalid outside definition
    rings. Guard for cap==0 in any rewrite: pop free-if-empty leaves a stale
    nonzero head with cap=0/count=0 (finding 2), so slot math must not run
    when count==0 (current div code implicitly relies on callers not popping
    empty rings — advance-only helpers @0x1408bc1a0/@0x1408d3e90 do not even
    check count>0 before advancing; callers must guarantee it).
  - Definition-ring conclusion UNCHANGED: none of the 41 verified pop/prepend
    sites has a definition-ring base in its dumped context (bases are event/
    holder/surface-element/editor rings); heads==0 + pow2 caps for definition
    rings stand.

- Exact next step (J lane): FOCUS core questions are now closed, including the
  inlined pop-front census (01:15 item 1) and a new prepend class. Remaining
  items are all optional/out-of-lane: (1) manager identity for the ring at
  manager+0x240 (@0x1401b1b60 family, ring8_pop_execute_move/destroy consumers)
  only if a consumer needs naming; (2) cursor-buffer builder init/reset sites
  and the 0x1401cbxxx family's owner (callstack/JSON text build) only if text
  formatting becomes perf-relevant — call frequency not assessed; (3) record
  builders ceea0/cef60/cf1c0 differences (01:13 item 2, low priority).
  Scratch: worker-J/scratch/session_20261209_0116_popfront/ (scan_popfront.py/txt
  v1, scan_popfront2.py/txt v2, obj_advance1.txt @0x1408bc1a0, obj_advance2.txt
  @0x1408d3e90, obj_popdestroy.txt @0x1408d3fa0, obj_prepend16.txt @0x1408dba30,
  obj_prepend8a.txt @0x14092d530, obj_prepend8b.txt @0x14094ac50, obj_resize136.txt
  @0x1408e4bf0, obj_resize1408e7fa0.txt).
  Symbols: symbols/SYMBOLS-J.txt (+8 lines: 3 outlined pop helpers, 3 prepend
  helpers, resize136, resize4); types: types/TYPES-J.h (ring header: pop/prepend
  head writers + cursor-buffer non-ring note).

## 2026-12-09 01:27 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries (through 01:21), PROGRESS-B.md tail
  (01:20 modular-engine entry, no J-lane change), SYMBOLS-J/TYPES-J (no REJECTED lines for J;
  CONFLICTS has only generic resize-name rows). No REA/Ghidra (light worker). Method: objdump
  slices from session_20261209_0008/objdump_all.txt grouped by afl.json (new helper
  scratch/session_20261209_0122/slice.py; caller windows via scan_rcx.py -> scan_rcx.txt).
  Targets per 01:21 next steps (1) manager+0x240 ring identity, (3) record builders
  ceea0/cef60/cf1c0, plus 01:12 next step (2) context of the two 0x1401a3bc0 callers.
  ALL THREE addressed. (Session was interrupted by a server restart mid-work; all slices
  persisted, no completed work repeated.)

- Concrete findings:
  1. MANAGER+0x240 RING IDENTITY SOLVED (01:21 next step 1): the ring at manager+0x240 is
     one stage of a three-ring block inside a larger "resource manager" object (rcx in the
     0x1401bxxxx cluster; embedded at appstate+8 — lea [rsi+8] @0x14084de96/@0x14084e556
     game, lea [rdi+8] @0x140870131 component editor, lea [rdi+8] @0x14088a061 tile editor —
     or heap-pointed: mov rcx,[rsi+0x10] @0x1407d3e11 vehicle editor, mov rcx,[r12+8]
     @0x14066d0b3 profiler, mov rcx,[rdi+0x9a30]+8 @0x1408974a5; no plain RTTI
     TypeDescriptor string for this object exists in `strings` output, so the neutral name
     stands). Layout (TYPES-J pw_j_resource_manager, size >=0x2e8): six 0x60 blocks at
     +0x00/+0x60/+0xc0/+0x120/+0x180/+0x1e0, each = intrusive lists L0@+0x00 (incoming),
     L1@+0x18 (live), L2@+0x30 (retiring) + a T8 ring in the +0x48 gap slot; then at +0x240
     a THREE-RING block (0x48) replacing the lists: ring_incoming@+0x240,
     ring_live@+0x258, ring_retiring@+0x270; then a final 0x60 block at +0x288 (lists
     +0x288/+0x2a0/+0x2b8, gap ring@+0x2d0 freed in destroy-all @0x1401b3666-3687).
     Lifecycle functions (all slice-verified): advance_all_queues @0x1401b1b60 (1024B, 21
     calls: loop pop-execute-move on ring@+0x240 first — elem vcall+0x20(elem, manager,
     ctx) @0x1401b18ac, pop_front, append to ring@+0x258 — then per block move L0->L1 with
     elem vcall+8(elem,ctx)); pop_one_destroy @0x1401b19f0 (367B, 1 caller: ring_retiring
     pop-execute-destroy [elem+0x28] then dtor @0x1401b1950/1977, else ONE retiring-list
     elem [elem+0x10] + detach-destroy, order +0xf0,+0x30,+0x90,+0x150,+0x1b0,+0x210,+0x2b8);
     destroy_all_pending @0x1401b1f60 (358B, 2 calls: same drains looped to empty, does NOT
     touch gap rings); flush_blocks_c0_120_180_1e0 @0x1401b20d0 (1119B, 14 calls, usually
     paired right after advance at the same call sites e.g. @0x1407b0258/@0x1407b0265:
     drain L2 + move L0->L1 for blocks c0/120/180/1e0 only, then destroy gap rings
     @+0x228/+0x168/+0x1c8 via [elem+0x18] @0x1401b241e/247e/24de + free array, tail-jmp
     pop_one_destroy @0x1401b252a); destroy_all @0x1401b2e90 (2349B, 2 calls: clear
     ring@+0x240 via 0x14089da60, pop-move ring@+0x258 elems into ring@+0x270, free gap
     rings, destroy every list). Block->type mapping (partial, verified by append sites):
     +0xc0 = render targets (create helpers append there: 0x1401b2630 lea @0x1401b2657,
     0x1401b27c0 @0x1401b27de, 0x1401b2940 @0x1401b2967, 0x1401b2ad0 @0x1401b2af7; the last
     also called from deferred multisample-target event @0x14020f5e7); +0x00 = find-or-create
     cache (0x1401b1510 searches lists @+0x00/+0x18 by {int@+0x38, name@+0x40/len@+0x48,
     ints@+0x50/54/58}, refcount inc on hit @0x1401b16af, alloc 0x68 + append on miss;
     wrapper 0x1401b2530's 54 callers include deferred texture/atlas events @0x14020f278/
     312/3d4); +0x120 = create 0x1401b2c60 (alloc 0x40, appends @0x1401b2cf7, type unnamed);
     +0x180 = geometry (0x1401b2d10 appends @0x1401b2d92; caller deferred geometry event
     @0x14020f4cc); +0x1e0 = create 0x1401b16c0 objects (alloc 0x5b0 @0x1401b16d6, vptr
     0x140b14748) via wrapper 0x1401b2db0 (lea [mgr+0x1e0] @0x1401b2e45, 88 callers).
     Blocks +0x60/+0x288 types not named. CORRECTIONS: intrusive_list_append @0x1401ad130 is
     move-to-tail (unlinks node first @0x1401ad139-14e, no old-count dec; SYMBOLS-J corrected
     line appended), and ring8_pop_execute_move's vcall args are (elem, manager, ctx)
     (rdx homed @0x1401b188a, r8 passed through), not (elem, context) as previously recorded.
     Observed quirk, NOT claimed as a bug: flush @0x1401b20d0 gap-ring destroy zeroes
     buf/cap/head but leaves count stale (@0x1401b244c [rbx+0x234]=0 only; cap=0/count>0
     afterwards) — harmless iff those rings are never reused after a flush.
  2. SHAPE-RECORD BUILDERS DIFFERENCE SOLVED (01:21 next step 3): all three write the same
     0x70 record (nine 12B float3 groups + mode dword@+0x6c; TYPES-J
     pw_j_shape_template_record70). ceea0 @0x1402ceea0 (187B, records 0-8): zero-only.
     cef60 @0x1402cef60 (598B, 16 calls): 4 input vec3s stored at +0x00 (stack5), +0x0c (r8),
     +0x18 (r9), +0x24 (stack7) @0x1402cf003-56; group@+0x30 left zero; 3 computed vec3s via
     0x1402cf470 into +0x3c/+0x48/+0x54; dword@+0x6c=3 @0x1402cf087. cf1c0 @0x1402cf1c0 (673B,
     42 calls): 5 input vec3s (extra at +0x30 @0x1402cf2a5-b3), 4 computed into
     +0x3c/+0x48/+0x54/+0x60, no store to +0x6c (BSS 0). Computed-vec helper @0x1402cf470:
     head computes cross((q-p),(r-p)) componentwise @0x1402cf4e8-581 (p=r9,q=r8,r=stack6),
     normalize call @0x140175690, matrix helper @0x140177730, stores result vec3 to *out
     (rdx) @0x1402cfbb7-cde and returns out in rax (@0x1402cfb52) — builders read [rax..]
     directly. Builders pass float const @0x140bb4e8c = -0.004518f (pefile-verified). This
     is consistent with the prior finding that surface builders branch on template
     dword+0x60 (g8.x: 0 for cef60/ceea0 records, computed for cf1c0 records).
  3. 0x1401a3bc0 CALLER CONTEXT SOLVED (01:12 next step 2): BOTH callers of the fixed
     1/60 + 1/180 step-and-drain are non-gameplay modes, confirming it is not B's adaptive
     path. (a) Menu background world: sole caller chain menu.virtual_40 @0x14083eaa5 ->
     fcn.1405f6910 (923B; rcx=lea [menu+0x33e0] @0x14083ea6f homed rsi @0x1405f693d), which
     calls 0x1405e4b00 @0x1405f6be6 (large helper, 2 callers; WARNING afl.json lists it as
     3,488,683B — bogus merged boundary, entry verified by window only, do not slice by afl
     there), then physics_wrapper_step_and_drain_deferred @0x1401a3bc0 (rcx=rsi, the
     +0x33e0 subobject) @0x1405f6bee, then 0x1405470d0 @0x1405f6bfd. (b) Tile editor:
     c_application_state_tile_editor.virtual_40 passes rcx=lea [editor+0xb5688]
     @0x14088a014 (wrapper embedded there), then drains a ring at editor+0xb7ef0 with
     [elem+8] calls @0x14088a04b + clear @0x14089da60, then advances the resource manager
     (rcx=lea [editor+8], ctx=r15+8) @0x14088a061-65.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Audit note for the render/B lane (static observation only, needs runtime
    counts before any proposal): most 0x1401b20d0 call sites are paired immediately after
    0x1401b1b60 with the same manager (e.g. @0x1407b0258 then @0x1407b0265), so blocks
    c0/120/180/1e0 get their L0->L1 move + L2 counts scanned twice per call (second pass
    is a no-op when empty). Whether that matters depends on call frequency, not assessed.
  - The stale-count gap-ring destroy (finding 1) should be verified before anyone reuses
    pw_j_ring_array clear logic from 0x1401b20d0; the generic clear helpers zero count.

- Exact next step (J lane): (1) Gap-ring appenders: who appends to a block's +0x48 ring
  (e.g. manager+0x108/+0x168)? Search resize8-append sites with ring base lea [reg+0x48]
  relative offsets / [reg+0x108] etc. in the 0x1401bxxxx cluster — settles gap-ring
  semantics and whether flush-then-reuse can happen. (2) Name remaining block types
  (+0x60, +0x120 create 0x1401b2c60 alloc-0x40 vptr 0x140b0a120, +0x288) via COL/TD pefile
  walks of their element vptrs, as was done for deferred events. (3) Cursor-buffer
  family owner (01:21 next step 2) still open, low priority. (4) 0x1405e4b00 real
  boundary only if the menu tick becomes relevant.
  Scratch: worker-J/scratch/session_20261209_0122/ (slice.py, scan_rcx.py/txt,
  obj_1401ad130/1a0, obj_1401b1510/16c0/1880/1920/19f0/1b60/1f60/20d0/2530/2630/27c0/
  2940/2ad0/2c60/2d10/2db0/2e90, obj_1402ceea0/cef60/cf1c0/cf470,
  obj_1405f6910, obj_140889ee0 tile-editor v40, win_1405e4b00, win_14083eaa5 menu caller,
  win_14066d0b8/1401dd9f9/14084de9a/1408e0e4b caller windows).
  Symbols: symbols/SYMBOLS-J.txt (+13 lines incl. 2 corrections: 0x1401ad130 move
  semantics, 0x1401b1880 prototype); types: types/TYPES-J.h (pw_j_intrusive_list,
  pw_j_resource_queue_block60, pw_j_resource_manager, pw_j_shape_template_record70).

## 2026-12-09 02:06 UTC
- What I looked at this session: REJECTED.txt (only B/K rejections, none for J); re-verified gap-ring destroy paths in the resource manager (flush @0x1401b20d0 and destroy-all @0x1401b2e90) and confirmed all seven gap-ring offsets (+0x48,+0xa8,+0x108,+0x168,+0x1c8,+0x228,+0x2d0) are T8 pointer rings freed with [elem vtable+0x18] destroy in flush for the +0x1e0/+0x120/+0x180 blocks (and freed in destroy-all for all seven). Searched cluster resize_8 call sites: within 0x1401bxxxx resize_8 is used only by ring8_pop_execute_move (0x1401b1880, ring+0x18) and destroy-all's incoming->retiring move (0x1401b2e90); no inline append to any gap ring occurs in the examined cluster functions.
- Concrete findings: gap rings are retire/deferred-destroy queues for the seven block types; they are consumed (vcall+0x18 then array free) by flush (three blocks) and destroy-all (all seven), but their producers are outside the 0x1401bxxxx cluster — likely the block-type dtors/virtual_8 handlers that retire a resource push it onto its block's gap ring. This is consistent with flush leaving count stale (buf/cap/head zeroed, count untouched) because producers are assumed not to reuse a flushed manager. No new J symbol/type changes this session (no new evidence strong enough to rename); TYPES-J.h and SYMBOLS-J.txt unchanged.
- Proposed fixes (not applied; analysis lane only): none new. Prior audit notes stand: flush-then-reuse safety depends on the stale-count quirk; double scan of c0/120/180/1e0 blocks when flush is paired immediately after advance_all_queues.
- Exact next step (J lane, optional): (1) Locate gap-ring producers by scanning resize_8 callers whose preceding lea computes a manager+gap offset (0x48/0xa8/0x108/0x168/0x1c8/0x228/0x2d0) — likely in block-type vtables (0x140b0a120 for +0x120, etc.); (2) Name remaining block types (+0x60,+0x120,+0x288) via COL/TD pefile walks of their element vptrs as done for deferred events; (3) Cursor-buffer family owner (low priority). Core FOCUS questions remain closed; these are optional follow-ups.
- Scratch: worker-J/scratch/session_20261209_0206/ (this note only); reused worker-J/scratch/session_20261209_0122/ dumps.
## 2026-12-09 02:10 UTC
- What I looked at: FOCUS.md, GOAL.md, PROGRESS-J.md (through 02:06), PROGRESS-B.md tail, SYMBOLS-J/TYPES-J, REJECTED.txt (only B/K rejections). No REA/Ghidra (light worker). Reused session_20261209_0008/objdump_all.txt. Targets per 02:06 next steps: (1) gap-ring producer census (resize_8 callers whose preceding lea computes a manager+gap offset), (2) name remaining block types (+0x60,+0x120,+0x288) via COL/TD pefile walks. (3) cursor-buffer owner left as low priority.

- Concrete findings:
  1. GAP-RING PRODUCER CENSUS (whole-binary resize_8 @0x1408e2260 scan, 3060 calls, 15-insn lookback for lea [base+gap] with base not rsp/rbp): 35 calls in 30 functions had a gap-offset lea in window. Non-stack producers found for FIVE of the seven gap rings:
     - +0x108 (block +0xc0, render targets): 0x14018d8e0 (allocs 0x188 objects, two rings +0x108/+0x88), plus physics scene event_create_box/destroy_box/rope virtuals (0x14019f2a0/3e0/fea0) with +0x48/+0x108 leas, and several component virtuals.
     - +0x168 (block +0x120, mm_resource_buffer_index): c_scene_vehicle_component_inventory.virtual_960 @0x140398d00, c_scene_vehicle_component_steam.virtual_960 @0x14040e560 (+0x1c8), winch virtual_840 @0x1403e5fe0 (+0x48).
     - +0x228 (block +0x1e0, mm_resource_program): 0x1407c3a90, 0x1407e782c (GAP func), tile editor virtual_16 @0x140884d40 uses +0x2d0.
     - +0x2d0 (final block +0x288, mm_dev_ui_item_button_toggle): tile editor virtual_16 @0x140884d40 (allocs 0xa8 objects).
     Gap rings at +0x48 (block +0x00) and +0xa8 (block +0x60) have NO non-stack resize_8 producer in the whole binary -> consistent with block +0x00 being a find-or-create cache (no retire) and block +0x60 being unused. Producer list is evidence-backed but not exhaustive for inlined appends; however inline appends to gap rings were already ruled out for the 0x1401b cluster in the 02:06 session.
  2. BLOCK TYPE NAMES (COL/TD pefile walks, signature-1 COL, RVA-relative TD at COL+0x0c):
     - block +0xc0: mm_resource_target_base (vptr 0x140b127f0, size 0x58; create helpers 0x1401b2630/27c0/2940/2ad0).
     - block +0x120: mm_resource_buffer_index (vptr 0x140b0a120, size 0x40; create 0x1401b2c60).
     - block +0x180: mm_resource_geometry (vptr 0x140b16ac0, size 0x68; create 0x1401b2d10).
     - block +0x1e0: mm_resource_program (vptr 0x140b14748, size 0x5b0; create 0x1401b16c0 via wrapper 0x1401b2db0).
     - block +0x288 (final): mm_dev_ui_item_button_toggle (vptr 0x140b7c190, size 0xa8; ctor 0x1401d46e0, tile editor).
     - block +0x00: find-or-create cache entries (0x68, name-keyed, no RTTI vptr; 0x1401b1510).
     - block +0x60: no observed producer; appears unused/reserved in this build.
  3. Tile editor virtual_16 @0x140884d40 builds two 0xa8 objects (names from stack str16, ints 0x32/0x33) and appends both to the resource manager gap ring at manager+0x2d0 (block +0x288), growing via resize_8 to max(2cap,0x20); ring header rdi is manager+0x2d0. This is the only producer of the final block's gap ring found.

- Proposed fixes (not applied; analysis lane only): none new. Resource-manager audit notes stand (stale count on gap-ring destroy, double scan c0/120/180/1e0).

- Exact next step (J lane, optional): (1) cursor-buffer family owner (0x1401cbxxx text builders) only if text formatting becomes perf-relevant. (2) producer census for inlined appends to +0x48/+0xa8 gap rings if those blocks ever get used. Core FOCUS questions (ring layout, no hash, insert/lookup/iterate, entry layout/size, reuse across subsystems) remain closed.

- Scratch: worker-J/scratch/session_20261209_0210/ (scan_gap.py/txt, slice.py, colwalk.py, obj slices, scan for 0xa8 producers). Symbols: symbols/SYMBOLS-J.txt (+1 line: 0x1401d46e0). Types: types/TYPES-J.h (pw_j_resource_manager block-type comments updated).
EOF
cat /root/stormworks-re/worker-J/PROGRESS-J.md.append_tmp >> /root/stormworks-re/worker-J/PROGRESS-J.md
rm /root/stormworks-re/worker-J/PROGRESS-J.md.append_tmp
tail -5 /root/stormworks-re/worker-J/PROGRESS-J.md