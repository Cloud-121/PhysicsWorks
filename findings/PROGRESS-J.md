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
## 2026-12-09 14:35 UTC
- What I looked at: FOCUS.md, GOAL.md, prior J entries (through 02:10, whose tail had
  leaked shell-heredoc residue lines after the 02:10 entry — left untouched, noted
  here only), PROGRESS-B.md tail (01:38 + 02:14 entries: slot-3 probes are
  creation-time, not per-tick; generic resize accepts explicit new_cap, definition
  rings excepted), SYMBOLS-J/TYPES-J, REJECTED.txt (only B/K lines). No REA/Ghidra
  (light worker); grouped slices by afl.json over session_20261209_0008/objdump_all.txt.
  New scratch: worker-J/scratch/session_20261209_1435/ (slice.py, scan_gap_inline.py/txt,
  obj_1401cb*/1401cf*/1401d0d90/14017d580/140398d00/1403e5fe0/140471f90).
  Targets per 02:10 next steps: (1) cursor-buffer family owner, (2) inlined producers
  for gap rings +0x48/+0xa8. Both addressed; (2) also triaged the 02:10 "producers".

- Concrete findings:
  1. CURSOR-BUFFER FAMILY OWNER SOLVED (02:10 next step 1): the 0x1401cbxxx helpers
     are the JSON serialiser for the worker-I crash report. Top builder
     @0x1401d0d90 (1044B, single caller = 17B thunk @0x1401d11b0 `sub rsp,0x28;
     call; jmp` — a crash/exception-context callable, tail-jmp preserved) builds
     {project:"stormworks" (0x140b91078), version:"v1.15.27" (0x140b90280),
     summary/location/steam_id/geometa.co.uk} into a stack pw_j_cursor_text_buffer
     (buf from TLS singleton getter 0x1401cc130 = lea 0x140d1c8d0; init
     [rsp+0x70]=rsi+0x21bd10, cap@+0x78=0x1000 @0x1401d0dd5-de1) then hands off via
     calls 0x140172fb0/0x1401c6780/0x1401d06e0/0x140932130. Members verified by
     bytes: cf9a0 = callstack array (keys id/is_crashing_thread/is_truncated/
     callstack/address/function_address/function_offset/is_reporter @0x140b881f8/
     0690/0710/06e8/03c0/0730/0798/0778; '"' 0x140b8e398), cfda0 = 16x
     append_json_member (0x1401cbe50) register dump, cffa0 = system block
     (system/processor_count/memory_total_mb/memory_available_mb/
     memory_load_percent/process_working_set_mb/process_private_mb/os_version
     @0x140b84688...f10). The three are called from the gap region after
     0x1401cf430 (@0x1401cf4b9 cfda0, @0x1401cf532 cf9a0, @0x1401cf6bd cffa0) —
     afl has no function there (merged into neighbours), entry verified by window.
     Cold-path diagnostic only: no ring invariant is involved (cursor monotonic,
     cap-checked, NUL-terminated — TYPES-J pw_j_cursor_text_buffer unchanged),
     no perf relevance. No new symbols appended (already named lines 182-187 by
     the earlier session); types unchanged for this family.

  2. GAP-RING PRODUCERS — INLINED CENSUS COMPLETE, 02:10 LIST PARTIALLY REJECTED:
     scan_gap_inline.py (1471 lea [reg+{0x48,0xa8,0x108,0x168,0x1c8,0x228,0x2d0}]
     hits, non-stack bases; 25-insn window for div / resize_8). Triage of every
     +0x48/+0xa8 candidate:
     (a) REJECTED key-arg leas: @0x14026637d, @0x1402e7287, @0x14059bcdb compute
     lea rcx,[rbx+0xa8] as the KEY struct (rdx=0) for lookup helper 0x14017d580
     (sets [key+0xb0]=1 @0x14017d59a, hashes key+0x38) — not a ring base; the
     ring being popped is rsi/r14 (+0x28/+0x40 subobject rings). @0x1401d5a9d
     lea rcx,[r15+0x48] is a UI context passed to 0x1401bb820, div is unrelated
     chart math. @0x140471e43 lea rdx,[rbx+0x48] is arg2 of 0x14046e800.
     (b) REJECTED foreign +0x48 rings (genuine inlined appends, wrong owner):
     @0x14019f2bb physics event_create_box.virtual_8 appends to [rdx+0x48]
     (rdx = physics scene, stores [this+8]-taken obj; resize8 @0x14019f2ea) —
     verified append, not a manager gap ring. @0x1401d2f64 (UI composite
     0x140b8a0e8, verified COL walk) appends to its OWN ring at subobj+0x48
     (rsi+0x48). @0x14047250e/+66e etc in geom78_array_build_all_shapes append
     0x130 surfaces to rings at obj+0x08/+0x68 (lea shown is definition-ring
     +0x48 of another object — obj is the shape-library, offsets +0x48/+0x60
     here are its surface rings, not manager blocks). @0x1403e608d winch
     virtual_840 appends to [arg2+0x48] (event/ctx ring pair +0x18/+0x30/
     +0x48 — verified inline append pattern, wrong owner).
     (c) REJECTED 02:10 component producers: inventory virtual_960
     @0x140398d00 (and the whole virtual_960 family @0x14034d6b5/0x140352d52/
     0x14039a3d5/...): lea rsi,[rdi+0x168] @0x140398d23 is a SUBOBJECT init —
     [rsi+0x10]=this @0x140398d36, byte[rsi+0x38]=0 — and the actual appends
     go to rings at this+0x100 (rbx @0x140398d2f, append @0x140398d62-7d
     storing rsi) and this+0xd0 (append @0x140398dbc-ce storing lea
     [rdi+0x1b0]). rdi here is the component (rcx+0xb8 passed to 0x1402f13e0
     @0x140398d17), NOT the resource manager. The +0x168/+0x1c8/+0x228 leas
     in scan_gap.txt are these subobject inits, not manager gap-ring appends.
     TYPES-J pw_j_resource_queue_block60 comment corrected accordingly.
     (d) CONFIRMED genuine (controls): +0x108 physics events (already in
     02:10: 0x14019f2a0/3e0/fea0) and the tile-editor +0x2d0 producer remain
     the only verified gap-ring appends. CONCLUSION: gap rings at +0x48
     (block+0x00 find-or-create cache) and +0xa8 (block+0x60 unused) have NO
     producer of any form (resize_8-window or inlined) — consistent with
     never being appended to in this build; flush/destroy-all freeing them
     is dead-code-shaped cleanup. The flush stale-count quirk (01:27) is
     therefore unreachable in practice for any future reuse unless a
     producer is added.

  3. B-LANE HANDOFF RECONCILIATION (no new J evidence; recorded so J's fix
     notes are not misread downstream): B 01:38/02:14 established component
     slot-3 (incl. modular_engine virtual_24 @0x140444080) runs at vehicle
     creation (vehicle_component_create_from_definition @0x1404605a0, its sole
     caller per B's census) — NOT per-tick. J entries 23:04/23:33/00:56 sized
     the probe cost "per invocation of virtual_24" without that caller
     restriction; the 01:05 entry's "dominant per-tick cost" wording is
     SUPERSEDED by B's evidence. The fix shapes are unchanged (string-view
     find / per-definition memo / div->mask for definition rings) but now
     size against vehicle-load counts (#components x #probes), not steady-
     state frames. J's ring invariants (heads==0, pow2 caps for definition
     rings) are unaffected. B 02:14 finding 2 (generic resize_8 accepts an
     explicit non-pow2 new_cap from 100+ callers; masking unsafe globally)
     agrees with J 01:15/01:21 scoping — no conflict.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Standing notes unchanged and now correctly scoped: definition-
    ring masking (cap pow2 by construction), modular-engine probes are a
    load-time cost (B 01:38/02:14). The gap-ring stale-count quirk is moot
    (finding 2d: no producers).

- Exact next step (J lane): FOCUS core questions are closed and both 02:10
  optional items are now done. Remaining items are all out-of-lane or
  low-value: (1) 0x1405e4b00 real boundary (menu tick) only if that path
  becomes relevant — afl lists it as a 3.4MB merged function, entry verified
  by window only; (2) record builders ceea0/cef60/cf1c0 per-record field
  differences only if shape generation becomes relevant; (3) manager
  identity for the ring at manager+0x240 is DONE (01:27). If continuing,
  the only FOCUS-adjacent work left is a whole-binary census of ring-header
  consumers beyond the definition (resize catalog of 53 exists; consumer
  census does not) to settle whether any subsystem relies on nonzero head
  outside the pop-front/prepend families already censused — expected
  outcome is confirmation of the 01:21 census.
  Scratch: worker-J/scratch/session_20261209_1435/ (slice.py, scan_gap_inline.py/
  txt, obj_1401cb5b0/1401cb7b0/1401cba40/1401cbaa0/1401cbbe0/1401cbc80/1401cbd70/
  1401cbe50/1401cbf70/1401cc130, obj_1401cf9a0/1401cfda0/1401cffa0,
  obj_1401d0d90, obj_14017d580, obj_140398d00, obj_1403e5fe0, obj_140471f90;
  windows @0x1401cf430-gap, @0x1401d11b0-thunk in entry text).
  Symbols: symbols/SYMBOLS-J.txt (unchanged — cursor family already named);
  types: types/TYPES-J.h (gap-ring producer comment corrected: virtual_960
  subobject-init rejection).

## 2026-12-09 14:42 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through the 14:35 entry; its
  tail had leftover shell-heredoc residue lines after the 02:10 entry — left untouched,
  noted only), PROGRESS-B.md tail (01:16-02:14 entries: slot-3 probes are creation-time,
  generic resize accepts explicit new_cap, definition rings excepted — no J-lane
  conflict), SYMBOLS-J/TYPES-J, REJECTED.txt (only B/K lines; no J rejection). No
  REA/Ghidra (light worker). Method: objdump slices grouped by scratch/afl.json over
  session_20261209_0008/objdump_all.txt (2,701,442 insns; no fresh `aaa` — afl_new.json
  diff was zero in prior sessions); two NEW whole-binary scans this session
  (scratch/session_20261209_1438/scan_consumers.py -> scan_consumers.txt and
  scan_consumers2.py -> scan_consumers2.txt) attempted the pending whole-binary
  ring-consumer census. Targets per 14:35 next steps: (1) 0x1405e4b00 real boundary,
  (2)/(3) whole-binary consumer census / nonzero-head reliance beyond pop-front/
  prepend families. (1) SOLVED; (2) attempted rigorously but the anchored-quadruple
  signature degenerates (finding 3) — the only verified head-writer census remains the
  cmov-fingerprint scan_popfront2 of 01:21. Do not cite the new scans' totals as a
  census.

- Concrete findings:
  1. 0x1405e4b00 REAL BOUNDARY SOLVED (14:35 next step 1): afl.json lists
     fcn.1405e4b00 as size 3,488,683 B (realsz 4,039, ninstrs 889, indegree 2) with
     maxaddr 0x14095c... — a bogus merge swallowing ~3.4 MB through the
     0x14095c65c-merged region. The real function is 0x1405e4b00..0x1405e5816
     (0xd16 B, 738 insns): prologue at 0x1405e4b00 (`mov rax,rsp` ... `sub rsp,0x1a8`
     @0x1405e4b22, frame rbp=rax-0xe8), epilogue pop r15..rbp @0x1405e580a-815 and
     tail-jmp 0x140291c70 @0x1405e5816, then a 5x int3 pad @0x1405e581b-1f before the
     next afl function 0x1405e5820 (2,101 B). First `ret` in the merged afl range is
     not until 0x1405e6054 (1,141 insns past entry) — inside the NEXT real function
     0x1405e6060 (1,657 B) — confirming the merge (do not slice by afl there). Exactly
     2 call sites binary-wide (grep of objdump_all.txt): menu fcn.1405f6910
     @0x1405f6be6 (rcx=rsi, the menu+0x33e0 subobject) immediately before
     physics_wrapper_step_and_drain_deferred @0x1405f6bee, and
     @0x1405ec52a (rcx threaded via r13-relative stack args: lea [r13+0xbb3a0]/
     [r13+0xbaef0]/[r13+0xbade8] stores @0x1405ec4fc-51b, call @0x1405ec52a, result
     dword read back from [r13+0xbaeb8] @0x1405ec52f). Both callers pass >=9 stack
     args (the [rsp+0x20..0x80] block); the callee homes rcx/rdx/r8/r9/r10-r15 into
     [rax+0x8..0x20] and [rax-0xe8..-0x58] (saved-XMM frame). Slice:
     scratch/session_20261209_1438/obj_1405e4b00_real.txt.
  2. MENU-HELPER BODY CHARACTERISED (no new ring invariant; confirms menu-scoping):
     float/geometry work calling helpers 0x140296940 (837-xref singleton getter),
     0x1405e4860 (669 B, 2 callers incl. this site @0x1405e4bfe),
     0x1405e5820 (@0x1405e4e24, 3 call sites binary-wide), 0x14022e670,
     0x14022f6a0, and 0x1405e6060 (@0x1405e573e, 6 call sites). Ring use inside is
     READ-ONLY for heads plus inlined APPENDS: (a) T24 append pair — grow-if-full
     via slot_array_resize_24 0x1408e1930 @0x1405e5183 (newcap=max(2cap,0x20) cmovb
     @0x1405e517a) and @0x1405e5332, append slot=((head-1)+count)%cap with div
     @0x1405e51aa (head from [rsp+0x74] r12d), 24-B entry stores @0x1405e51b1-bc;
     (b) T8 append — grow via slot_array_resize_8 @0x1405627 region
     (@0x1405e5627), append @0x1405e5638-48 (slot=((head[rbx+0x24]-1)+count)%cap,
     div r8d @0x1405e5641, ptr store [rax+rdx*8] @0x1405e5648); (c) reads of a
     definition-ring-shaped header at r13=[rbp+0x110]: head [r13+0x84] loaded
     @0x1405e4e3b, div by cap [r13+0x80] @0x1405e4e42, entry stride 0xa0
     (`lea rcx,[rdx+rdx*4]`+`shl 5` @0x1405e4e49-4d, [entry+0x44] read
     @0x1405e4e55) — i.e. an embedded a0 subobject (cf. 01:01 finding 4), not a
     definition slot64/named96 ring; and a second header at r13+0x08 with
     count@+0x18/head@+0x14/cap@+0x10 (div [r13+0x10] @0x1405e5108) — a 0x1d0-stride
     array (`imul rcx,rax,0x1d0` @0x1405e510e). Head stores in the whole slice: NONE
     to any of [+0x84]/[+0x14]/[+0x9c-relative] except the stack-ring zero store
     `mov DWORD PTR [rsp+0x74],0x0` @0x1405e5711 (temp-ring reset, cap/head both
     zeroed with the [rsp+0x68] qword @0x1405e5707). This function is a menu/
     background-world helper (its sole structured caller is the menu tick
     fcn.1405f6910), not a per-tick vehicle path — consistent with 01:27 finding 3.
  3. WHOLE-BINARY CONSUMER CENSUS ATTEMPTED — SIGNATURE DEGENERATES, TOTALS NOT
     CITABLE (14:35 next step 3): scan_consumers.py (same-reg quadruple
     buf@X/cap@X+8/head@X+c/count@X+0x10, cap+head loaded, no alias expansion)
     reported 13,791 candidates / 3,281 funcs, 1,533 div-by-cap events / 608 funcs,
     5,537 head stores. scan_consumers2.py (X anchored at buf+cap loads) reported
     13,048 candidates / 3,182 funcs, 1,516 div-by-cap / 602 funcs, 4,643 head
     stores. Both are dominated by the X-sliding-window degeneracy: any function
     loading four consecutive dwords [reg+d .. reg+d+0xc] anchors EVERY X in
     [d-0x10, d], producing ~13 phantom candidates per real ring (e.g. modular
     engine @0x140444080 correctly yields base=rbx X=0x90 with ndiv=90, but also a
     phantom base=rdi X=0x1 with ndiv=90 inherited from the same func-wide div
     count). Validation targets ARE present with correct anchors (a70
     base=rcx X=0x78, c80 base=rcx X=0x90, ring56 base=rcx X=0x240, append96
     base=rbx X=0, resize24/8 base=rdi X=0 with the imm0 head store), but the
     candidate/head-store totals are upper bounds polluted by unrelated structs
     (same failure mode recorded at 01:15 finding 1 for scan_head/scan_head2).
     Spot-checks of the top div-by-cap consumers confirm they are genuine generic
     append/iterate sites, NOT new head writers: fcn.140499390 (2,411 B, 60 traced
     divs) is an inlined ring-append with grow via slot_array_resize_48
     0x1408e5280 @0x1404993d5 (newcap max(2cap,0x20) cmovb @0x1404993ce), head only
     LOADED ([r14+0xc] @0x1404993e8), count incremented @0x1404993e4; its only
     [.+0xc] store is an entry-field `mov [rax+0xc],-1` @0x140499476. Steam
     virtual_1016 @0x14040b7d0 (11,653 B, 21 traced divs) repeatedly loads head
     ([r14+0xc]/[rbx+0xc]) and divides by cap ([r14+0x8]) with NO cmov-to-head
     store (its cmovs are all cmovb newcap clamps, e.g. @0x14040b83a) — an
     iterate/append consumer, consistent with the 01:21 census. CONCLUSION:
     this session found NO nonzero-head writer beyond the 01:21-verified families
     (pop-front advance incl. 3 outlined helpers + ~28 inlined sites, prepend
     incl. 3 outlined helpers + ~7 inlined sites); the definition-ring head==0 /
     pow2-cap invariant and the wrap-once-everywhere guidance stand unchanged.
     A definitive consumer census would need true dataflow (base-pointer
     provenance through calls), which the objdump line scans cannot provide —
     recorded as a method limit, not chased further.
  4. NO NEW SYMBOLS (pop-front/prepend helpers already symbolled; the only new
     name is the 0x1405e4b00 correction line appended to SYMBOLS-J.txt). TYPES-J.h
     unchanged (no new struct evidence; the 0x1d0-stride array behind
     [r13+0x08] in finding 2 is noted here only, not typed).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Standing guidance unchanged and now re-confirmed for the menu
    helper: inlined appends at @0x1405e51aa/@0x1405e5641 use the same
    ((head-1)+count)%cap div form; heads there are read, never written, so
    wrap-once iteration remains valid. Definition-ring masking (pow2 caps,
    head==0) is unaffected. B's load-time scoping of the modular probes stands;
    the menu helper runs once per menu tick (fcn.1405f6910 virtual_40 caller
    chain), not per vehicle.
  - Sizing note for B/human (static only): the two traced div-by-cap hotspots
    above (fcn.140499390 appends, steam virtual_1016 iterates) are generic-ring
    sites whose caps come from explicit new_cap (cf. B 02:14) — do NOT mask
    there; wrap-once only.

- Exact next step (J lane): FOCUS core questions are closed, including the
  0x1405e4b00 boundary (finding 1) and a third independent attempt at the
  whole-binary consumer census (finding 3, negative on method). Remaining items
  are all out-of-lane or cosmetic: (1) record builders ceea0/cef60/cf1c0
  per-record field differences only if shape generation becomes relevant;
  (2) manager identity already DONE (01:27); (3) a definitive nonzero-head
  census would require REA/Ghidra dataflow (out of J lane) — recommend the
  Ghidra workers confirm via xref on [.+0xc] stores if it ever gates a proposal.
  Scratch: worker-J/scratch/session_20261209_1438/ (slice.py-equivalent inline,
  obj_1405e4b00_real.txt (738 insns), win_1405e4b00_head.txt,
  scan_consumers.py/txt, scan_consumers2.py/txt, entry_append.txt).
  Symbols: symbols/SYMBOLS-J.txt (+1 correction line: 0x1405e4b00);
  types: types/TYPES-J.h (unchanged).

## 2026-12-09 14:44 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 14:42 entry; note its
  02:10-entry tail still contains leaked shell-heredoc residue lines from a prior session -
  left untouched, noted only), PROGRESS-B.md tail (01:15/01:16 entries: physics_timestep
  gate, holder+0xa68 toggle, thread-task helpers - no J-lane ring change), CONFLICTS.md
  (full audit, ~220 rows), overrides.txt, REJECTED.txt (only B/K lines; no J rejection),
  SYMBOLS-J.txt (186 lines), TYPES-J.h (439 lines). No REA/Ghidra (light worker).
  Method: objdump slices from session_20261209_0008/objdump_all.txt (2.7M insns, grouped
  by scratch/afl.json 13,469 funcs; no fresh `aaa` needed) + two validators
  (scratch/session_20261209_1443/validate_symbols.py, check_gap.py, slice_conflicts.py
  -> obj_*.txt). Targets per 14:42 next steps: (1) the deferred whole-binary nonzero-head
  question - already closed by the 01:21 cmov-fingerprint census (pointers reconciled,
  no rerun); (2) the J-lane share of CONFLICTS.md with fresh evidence; (3) a SYMBOLS-J
  address validation (14:35 next step 4 was still open).

- Concrete findings:
  1. SYMBOLS-J VALIDATION (per 14:35 next step 4, now done): 182/186 lines land exactly
     on afl.json function entries (verified address+size in afl). The 4 exceptions are
     all real gap-function entries that r2 `aaa` merged into oversized bogus neighbours,
     each verified by objdump prologue (scratch/session_20261209_1443/):
     0x1408834f0/0x140883630 (`editor_preview_load_definition_name_a/b`, lines 126-127):
     `rex push rbx; push rbp/rsi/rdi/r14; mov eax,0x2d70; call 0x1409d6c10` after 3x int3
     pads; they sit inside afl's fcn.140877700 (size 45,592 B, next real func
     0x140884610) - a merge, not a real containing function. 0x140083ef0
     (`shape_template_table_init`, lines 147/149, duplicate correction line): present
     in objdump_all.txt at line 106809 (`rex push rbp` prologue), absent from afl
     entirely (nearest afl funcs 0x14008c3f0/0x14008c400/0x14008c460 are thousands of
     bytes away) - r2 missed the entry; the stored correction line is correct. No
     SYMBOLS-J line is at a wrong address or mid-function; no REJECTED fix needed.
     The duplicate 0x140083ef0 line (147 vs 149) is harmless (last-wins), both agree.
  2. CONFLICT RE-VERIFICATION (fresh slices, 18 helpers; SYMBOLS-J +17 CONFLICT
     RE-VERIFY/correction lines appended this session, last-wins):
     (a) J WRONG-NAME CORRECTIONS BY OTHERS CONFIRMED CORRECT, J adopts: none - every
     checked J name holds. In particular B's 0x140318e30 adoption (vehicle_definition_
     xml_load over E's write_data) and B's 0x140903f10/0x140318310 adoptions in SYMBOLS-B
     lines 145-147 already align with J; no action.
     (b) C WRONG on 0x1408e2360 (`ring_grow_48byte_entries`): re-verified this session -
     `lea rcx,[rsi+rsi*8]` (9x cap) + `shl rcx,3` @0x1408e238b => T=72, NOT 48.
     J `slot_array_resize_72` stands; correction line appended (do not adopt C name).
     Call-site census also confirms C's 0x1408f1500 name is semantically identical to
     J's (0x2630=9776 decimal): only 2 sites binary-wide, in one gap function (grow
     @0x1401f738c max(2cap,0x20), shrink @0x1401f7404, append stride *0x2630 @0x1401f73ab,
     vcall+0x28 on the appended entry).
     (c) K WRONG on 0x1401b2530 (`deferred_task_queue_push`): body has NO deferred append -
     it triple-copies the name str16 (reserve+memcpy @0x1401b2567/259e), builds a stack
     key {type@-0x28, name@-0x20, ints@-0x10/-0x0c/-0x08}, calls find-or-create
     0x1401b1510 @0x1401b25e4, frees temps, returns result. K's own ADDENDUM (SYMBOLS-K
     line 100, session 6) already describes this correctly; the queued-push name should
     be dropped in adjudication. H's `texture_resource_load_by_name` agrees with J on
     semantics; J keeps `cached_texture_find_or_create`. For 0x1401b1510 itself: the
     miss path's final vptr is 0x140baddb8 (H/K cite it as the texture type; verified
     store @0x1401b1620 after the 0x140b5b2c8 base store @0x1401b1604) - all three names
     describe the same body, J keeps `block0_resource_find_or_create_by_key`.
     (d) H WRONG prototype on 0x1401b1880: H's `(ring, context)` is 2 args; the body is
     `(ring, manager=rdx homed r10 @0x1401b18a6, ctx=r8 passthrough)`, vcall
     [elem+0x20] @0x1401b18ac, pop via 0x1408d2320, grow+append to ring+0x18
     (resize8 @0x1401b18db, div @0x1401b18f5). The 01:27 correction line already says
     this; new re-verify line records H's prototype error explicitly.
     (e) GENERIC-vs-SPECIFIC pairs where both sentences are true but J's generic name
     is the safer adjudication (no body change): 0x1402e4360 J slot_entry64_init vs E
     microprocessor_placed_record_construct (11 call sites incl. microprocessor inline
     @0x14039227a AND definition loader @0x140904061 AND editor @0x1408758be - E's
     heap-0x58 records share the init, its inline is a 64B ring copy); 0x1408caf70 J
     slot_array60_append_init vs E hash_ring_append_3c_record (no hash in body; grow
     resize60 @0x1408caf96, div-append @0x1408cafb0, *0x3c @0x1408cafb5); 0x1401763f0
     J pack_4bytes_to_dword vs B pack4_bytes (22B body, 208 call sites - B counted only
     the 59 in scene_render_traversal; vertex28 colour @0x1402dbe80->[r10+0xc] verified);
     0x1408d2320 J generic vs D audio_ring_vec_pop_front (same cmovne advance body,
     used by resource-manager + network drains); 0x1408d3fa0 J vs F
     ring_queue_pop_front_free16 (F accurate, J generic); 0x14089da60 J/B/K all describe
     the same [vtable+0](elem,1) clear; 0x1408cb010/1c0/370 (J T-sized vs B descriptive);
     0x1408e2260 (J/H/B agree on body; B correct that explicit new_cap means pow2 is
     caller policy); 0x1408e7fa0 (466 sites; F's int_code is caller-specific).
     (f) Remaining J conflicts NOT re-sliced this session (no new evidence claimed):
     VFS/blob family 0x140182900/d10/dd0/183600 (J vs G vs K - J's lines already carry
     polarity/type detail G/K lack; left for adjudicator), 0x1401ad130/1a0 (J move-to-tail
     correction already line 173), manager family 0x1401b1b60/1f60/20d0/2e90/20ff20 (J
     bodies slice-verified in prior sessions), 0x14020ff20 J vs K.
  3. TYPES-J vertex28 EXPANDED (was raw uint8_t[0x1c]): pw_j_vertex_entry28 now typed
     {float pos_00[3], uint32 colour_0c, float normal_10[3]} from the already-verified
     01:12/01:13 evidence (vec3_transform_point_mat4x4 output via get_by_index
     0x1408cfcd0 @0x1402db262-275; packed colour via 0x1401763f0 @0x1402dbe70-87;
     normal movss @0x1402dbe8b-97) - cosmetic completion, no new binary work.
     No other TYPES-J change (resource-manager block64 comment already corrected at
     14:35; cursor buffer, blob48, shape record all stand).
  4. NONZERO-HEAD QUESTION REMAINS CLOSED (reconciliation only, no rerun): the 01:21
     cmov-fingerprint census (31 pop-advance stores in 28 funcs + 10 prepend stores in
     7 funcs, manually triaged) is still the only verified head-writer census; the
     14:42 quadruple scans degenerating is a method limit (alias-blind line scans),
     not counter-evidence. Definition rings (head==0, pow2 caps) vs generic pop/prepend
     rings (nonzero head, pow2 caps) scoping stands. A definitive census needs REA/Ghidra
     dataflow - out of J lane (see next step).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Adjudication recommendations for the human (evidence in finding 2):
    adopt J names for 0x1401b2530 (cached_texture_find_or_create over K's
    deferred_task_queue_push), 0x1401b1880 (J 3-arg prototype over H), 0x1408e2360
    (slot_array_resize_72 over C's wrong 48), 0x1408caf70/0x1402e4360/0x1408d2320
    (generic over E/D subsystem names); B's existing adoptions of J's definition-loader
    names (SYMBOLS-B lines 145-147) already settle 0x140318e30/0x140903f10/0x140318310.
  - Sizing unchanged: B's load-time scoping of modular probes stands; definition-ring
    masking (pow2, head==0) safe, generic rings wrap-once only.

- Exact next step (J lane): FOCUS core is closed. Remaining are adjudicator/human items,
  not J binary work: (1) HUMAN/ADJUDICATOR: settle the ~20 J rows in CONFLICTS.md using
  finding 2's evidence (J lines appended this session are the evidence record; overrides.txt
  is the mechanism). (2) GHIDRA WORKERS (A/B): a definitive nonzero-head consumer census
  via xref on [.+0xc] stores if it ever gates a proposal - out of J lane. (3) Optional
  cosmetic: expand remaining raw-byte TYPES-J structs only if a consumer needs them.
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1443/ (validate_symbols.py, check_gap.py,
  slice_conflicts.py, obj_1402e4360/1408caf70/1401763f0/1408d2320/1408d3fa0/1401b1880/
  1401b1920/1401b19f0/1401b1510/1401b2530/14089da60/1408cb010/1408cb1c0/1408cb370/
  1408e2260/1408e7fa0/1408f1500/1408e2360.txt).
  Symbols: symbols/SYMBOLS-J.txt (+18 lines: 17 CONFLICT RE-VERIFY + 1 CORRECTION);
  types: types/TYPES-J.h (pw_j_vertex_entry28 expanded).

## 2026-12-09 14:49 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 14:44 entry; FOCUS core
  questions were declared closed there with only adjudicator/human items left), PROGRESS-B.md
  tail incl. the parallel 14:43 entry (per-vehicle tick helper `vehicle_body_water_terrain_tick`
  @0x14048d5b0 with two per-vehicle pointer rings A/B and 14 DIV sites; its stated next steps
  were (1) find the per-tick component dispatcher, (2) Ring A/B construction + capacity policy),
  SYMBOLS-J.txt (186 lines, no J line in REJECTED.txt), TYPES-J.h (439 lines). No REA/Ghidra
  (light worker). Method: objdump slices grouped by scratch/afl.json (13,469 funcs) over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`); one targeted whole-binary scan
  (scratch/session_20261209_1446/scan_bodyrings.py -> scan_bodyrings.txt: functions touching
  subobj offsets {0x830,0x838,0x83c,0x840,0x848,0x850,0x854,0x858,0xab8,0xac0,0xac4} or the
  body-relative equivalents {+0x1568..}, manually triaged) plus a `[reg+0x18]` call census and
  a pefile COL walk. Targets per B 14:43 next steps (1)-(2) — BOTH SOLVED. (a) is the J-lane
  half; (b) closes B's per-tick dispatcher question from the ring side.

- Concrete findings:
  1. RING A/B CONSTRUCTION SOLVED (B 14:43 next step 2): both rings live in the subobject at
     vehicle_body+0x738 and are built ONLY by `vehicle_body_subobj_build_rings` @0x140489520
     (11,806 B, afl indegree 1; sole caller `vehicle_body_ctor_step` @0x1404aaa00 @0x1404aac40
     with rcx=lea [rdi+0x738] @0x1404aac32, r9=lea [rdi+0x3a8] @0x1404aac39; builder homes
     r15=rcx @0x140489593). Ring A (subobj+0x848): two append sites (lea r14=[r15+0x848]
     @0x140489a39 and lea rsi=[r15+0x848] @0x14048bfeb); each allocs 0x128 via 0x14095ca68,
     inits via `vehicle_body_ringA_elem_init128` @0x140492810 (zero qwords +0x00..0x60,
     20.0f @+0x74/+0x108/+0x10c etc.), then inline-append: grow-if-full via slot_array_resize_8
     0x1408e2260 @0x140489a80/@0x14048c02d to max(2cap,0x20) (cmovb @0x140489a7a), slot=
     ((head-1)+count)%cap with div @0x140489a9d/@0x14048c047, store [rax+rdx*8]=elem
     @0x140489aa3/@0x14048c04d. Ring B (subobj+0x830): one append site (lea r13=[r15+0x830]
     @0x14048ab51); alloc 0xb8, zero fields +0x00..0x58, call 0x140175500 x4 on 12B subobjects
     at elem+0x70 @0x14048abc0, grow resize8 @0x14048ac11, div-append @0x14048ac2e, store
     @0x14048ac35; the source ring is popped immediately after (count-- @0x14048ac4c,
     shrink via resize24 @0x14048ac7e when count<cap/2 && cap>0x20 — the standard rules).
     Heads are only LOADED ([ring+0xc]) at every append; no nonzero head store exists in the
     builder. Caps are therefore 0 or pow2>=32 by the same grow rule as definition rings
     (h=0 by construction: ctor zeroing + resize head=0); masking (slot&(cap-1)) plus hoisting
     the triple recompute is valid for these two rings — subject to the element-content caveat
     in finding 3. The remaining builder-head loop (lea [r15+0x848] loads @0x1404895b0-618,
     per-elem `slot_array128_field_clear8` @0x1408cea40 freeing 8 ptr slots) confirms Ring A
     elems own the 8-slot fields the tick later mutates.
  2. CLEAR/RESET SEMANTICS (completes the lifecycle): `vehicle_body_subobj_clear_rings`
     @0x1404bca00 (735 B, indegree 3) zeroes both headers and frees both arrays:
     Ring A lea [rbx+0x848] @0x1404bcb00, drain 0x1408c7c70, free [rdi] if cap!=0, then
     [rdi]=0/cap=0/head=0 @0x1404bcb1b-29; Ring B lea [rbx+0x830] @0x1404bcb2d, drain
     0x1408bdf20, same zeroing @0x1404bcb48-56; also clears rings at +0x860/+0x8a8/+0x920/
     +0x7c0 and frees the output ring array [sub+0xab8] if [sub+0xac0]!=0 @0x1404bca11-2c.
     Its destroy-path caller is `vehicle_body_destroy_subobj` @0x1404bce00 @0x1404bcff8-fff
     (rcx=lea [rbx+0x738]; the 0x14f8-object destructor family B already noted — the subobj
     ptr is embedded, not owned). `vehicle_body_subobj_reset` @0x14048ce90 (724 B, sole caller
     @0x1404bd74d rcx=lea [rbx+0x738] @0x1404bd6f2) rewrites transform floats at
     subobj+0x948/+0x958../+0x988/+0xa08 and frees ONLY the +0xab8 output array
     ([rbx+0xac0] test @0x14048d090, free, [rbx+0xac4]=0 qword @0x14048d0b3) — it does NOT
     touch Ring A/B headers, so a reset vehicle keeps its Ring A/B contents. No function in
     the scan writes either head nonzero; the only head stores are the clear zeros above.
  3. PER-TICK DISPATCHER QUESTION ANSWERED NEGATIVELY for slot-3, with one honest caveat
     (B 14:43 next step 1): `threaded_tick_task::run` @0x14049a1f0 (vtable @0x140b4c7f0,
     COL 0x140bd9680 -> TD ".?AUthreaded_tick_task@c_scene_vehicle_body@@" @0x140cd8e08,
     pefile-verified this session; slot0 0x1404bc720, slot1 0x14049a1f0, exactly 2 slots)
     calls only `vehicle_body_water_terrain_tick` @0x14048d5b0 plus, gated by byte
     [rbx+0xc0] @0x14049a269, `0x1402fd4e0` (@0x14049a28e, rcx=body+0x5d0) and
     `0x1402fbe90` (@0x14049a2c2, rcx=body+0x620). Neither conditional callee contains ANY
     indirect call (call census: only direct CRT/helper calls — 0x1402fd4e0: 0x1409b379c/
     0x140175500/0x1409d8b80 etc.; 0x1402fbe90: 0x1408e2470 resize56 x4 + CRT) and neither
     reaches a component vtable. 0x1402fbe90's first loop is a T56 pop-if drain of the ring
     at rcx+0 (head advance cmovne @0x1402fbf31, count-- @0x1402fbf34, free-if-empty/shrink)
     — a genuine generic-ring consumer, already in the 01:21 census family. A fresh
     whole-binary census of `call [reg+0x18]` (195 sites binary-wide; 12 in the vehicle range
     0x140300000-0x140600000) finds NO per-tick component slot-3 dispatcher: the 12 sites are
     (i) the factory sequence in `vehicle_component_create_from_definition` @0x1404605a0
     @0x1404610b9 (slot1 @0x1404610b0 -> slot3 @0x1404610b9 -> 0x140327de0 -> slot2
     @0x1404610d4 -> slot7 @0x1404610dd; 8 callers incl. editor 0x1407f8dc6/0x1407fb6ae —
     B's "creation-time only" stands), (ii) two creation-family twins
     `fcn.1404bab50` @0x1404bae6b / `fcn.1404bb330` @0x1404bb625 (same slot1-call_r10 ->
     slot3 -> 0x140327de0 shape, sole caller each in the @0x1404b06b6/@0x1404b06d3 creation
     dispatcher, gated on [rsi+0x20]==0/1 — a second creation path B's census may not have
     listed; still creation-time, not per-tick), (iii) lua-script init sites @0x140338636/
     0x14038ba0b/0x14038f2c9/0x1405d3577 (slot3 right after storing a callback ptr at
     [obj+0xc0] — component/script init, not tick), (iv) tile-definition virtuals
     @0x14056bf83/95 and lua spawnObject @0x1405a6b61 (B already classified). CONCLUSION:
     there is no per-tick slot-3 component dispatcher reachable from `run`; steady-state
     per-component work, if any, must come through a slot other than +0x18 or through direct
     ring iteration like the tick's own Ring A/B loops. The one indirect call found in the
     builder's callees (`[rax+0x120]` @0x140486e5c in `0x140486db0`, called from the builder
     head @0x140489636) is a builder-time query on a subobject vtable, not a tick dispatch —
     recorded so it is not mistaken for the missing dispatcher. CAVEAT: this census covers
     `[reg+0x18]` only; a per-tick call through a different slot (e.g. +0x10/+0x20 loaded via
     a computed vtable base) would not appear here — the negative is scoped to slot-3.
  4. TICK RING READS RE-VERIFIED (B 14:43 finding 2, independently): in
     `vehicle_body_water_terrain_tick` @0x14048d5b0 (rsi=rcx @0x14048d5db), Ring A slot is
     recomputed 6x per entry ((head+i)%cap div [rsi+0x850] @0x14048dde6/dea7/ded0/def9/df49/
     dffa) and Ring B 9x (gate loop @0x14048e14f/172/195 + tail @0x14048ebbb/f0d0/f117/
     f290/f2c1/f419); Ring B additionally zeroes [elem+0xa0]/[elem+0xa4] @0x14048e162/185
     before the [elem+0x58]->+0x7a gate @0x14048e1a6-1ae, and Ring A writes floats
     [elem+0x24]/[elem+0x28] @0x14048dec2/ee3 — i.e. element CONTENTS are per-tick scratch
     even though headers/caps are build-time constants. The tick never writes either header
     (no store to [rsi+0x838/83c/840/850/854/858] in the slice; the +0xab8 append @0x14048d918
     is the only ring-header write, count++ via the standard grow path).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. B's per-tick DIV-hoist proposal is now SAFE to scope precisely: Ring A/B
    caps are pow2>=32 (or 0) and heads==0 by construction (finding 1), so wrap-once
    iteration or `slot & (cap-1)` with the head term retained is valid in
    `vehicle_body_water_terrain_tick` — with a count==0 guard (tick already gates on
    counts @0x14048dda3/@0x14048e129). The win is the 6x/9x recompute per entry, not
    allocation. Element-content invalidation still applies: any caching of Ring A/B
    element pointers must not assume the float fields at +0x18..+0x28 are stable per tick.
  - Sizing unchanged: no per-tick slot-3 cost exists to remove (finding 3); the
    modular-engine probe cost remains vehicle-load-time. The two extra creation paths
    (finding 3ii) should be added to B's creation-site list for completeness when sizes
    are next quoted.

- Exact next step (J lane): FOCUS core remains closed; B 14:43 next steps (1)-(2) are now
  answered (finding 3 scoped negative; finding 1 construction). Remaining items are
  adjudicator/human (14:44 list stands) plus, only if the per-tick angle is pursued by
  B: (1) a `[reg+0x10]`/`[reg+0x20]` census in the threaded-tick entry chain to close the
  slot-3-only caveat in finding 3; (2) dynamic counts of `vehicle_body_water_terrain_tick`
  calls/sec vs vehicle count (Wine) — out of J lane. No further J sessions needed unless
  new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1446/ (slice.py, scan_bodyrings.py/txt,
  obj_14048d5b0/140489520/14048ce90/1404bca00/1404bce00/1404aaa00/1404bd460/1404be600/
  140492810/1408cea40/1404605a0/1402fbe90/1402fd4e0/140486db0/140488260/140488d20/
  14049a1f0/140311f10/140311c90.txt).
  Symbols: symbols/SYMBOLS-J.txt (+6 lines: tick, builder, reset, clear, elem-init,
  field-clear — all first-time names, no corrections to B's REA names);
  types: types/TYPES-J.h (pw_j_vehicle_body_tick_subobj appended).

## 2026-12-09 14:52 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 14:49; FOCUS core
  closed there with only the slot-3-only caveat + adjudicator items left), PROGRESS-B.md
  tail incl. the parallel 15:05 entry (per-component tree walkers dispatch_slot6/7/8 over
  3 rings at node+0x98/+0xb0/+0xc8, roots at owner+0x1c0, claimed vtable @0x140b90df0 /
  COL 0x140394840 unresolved; plus definition-tree flip/destroyer), REJECTED.txt (only
  B/K lines; no J rejection), SYMBOLS-J (212 lines), TYPES-J.h (471 lines). No
  REA/Ghidra (light worker). Method: objdump slices grouped by scratch/afl.json (13,469
  funcs) over session_20261209_0008/objdump_all.txt (no fresh `aaa`), pefile COL/TD walks,
  and one census scan (scratch/session_20261209_1450/scan_tree_census.py/txt: direct
  call/jmp sites to the 5 tree functions + all `call [reg+0x30/0x38/0x40]` in
  0x140200000-0x140700000 + lea [reg+0x258..0x290] refs). Targets per 14:49 next steps:
  (b) B 15:05 tree walkers verified from the ring side + owner class resolved, (a) the
  [reg+0x10]/[reg+0x20] slot-census caveat partially closed for the tree path.

- Concrete findings:
  1. CORRECTION to B 15:05 finding 3/4 — there is NO separate
     c_vehicle_component_tree vtable/COL. B's "vtable @0x140b90df0, COL ptr
     @0x140b90de8 = 0x140394840" is microprocessor vtable SLOT 120, not a vtable
     start: the microprocessor vtable is @0x140b90a28 (COL 0x140bcd928 ->
     TD ".?AUc_scene_vehicle_component_microprocessor@@" verified by pefile walk,
     sizeOfThis 55592; COL ptr qword at 0x140b90a20). Slot 120 (byte 960) =
     0x140394840 = microprocessor virtual_960 (1474B fn ptr, code bytes at that VA:
     `push rbx/push rbp/...` @0x140394840). Slot 121 (byte 968, VA 0x140b90df0)
     = 0x140395650 (B's slot6 root thunk), slot 134 (byte 1072, VA 0x140b90e58)
     = 0x140394e60 (B's slot7/8 root). B's "slot 13" numbering was relative to the
     wrong base. B's second DATA ref @0x140d365a8 is a .pdata unwind RVA pair
     (0x394e60/0x394e9d @0x140d365a8), not a vtable slot. The tree walkers
     themselves are real and correctly described by B; only the owner/vtable
     binding was wrong. Owner = the microprocessor component object; tree node
     at this+0x1c0 (roots add rcx,0x1c0 @0x140395650/@0x140394e6d).
  2. TREE WALKERS VERIFIED (objdump slices): dispatch_slot6 @0x14038f470 (218B)
     loops ring1 node+0x98 (cap+0xa0/head+0xa4/count+0xa8, div @0x14038f49a) and
     ring2 node+0xb0 (cap+0xb8/head+0xbc/count+0xc0, div @0x14038f4da) calling
     [elem vtable+0x30] @0x14038f4ae/4ee with NO args, then recurses ring3
     node+0xc8 (cap+0xd0/head+0xd4/count+0xd8, div @0x14038f521, self-call
     @0x14038f52b). Slot7 twin @0x14038f550 ([rax+0x38] @0x14038f58e/5ce) and
     slot8 twin @0x14038f630 ([rax+0x40](elem,ctx=r14,arg3=ebp) @0x14038f684/6c4)
     are byte-identical shape. Direct callers census: each walker has exactly
     2 refs (itself + its root; roots have ZERO direct callers) — roots are
     virtual-only. Sampled slot6/7/8 bodies on seat/modeng/micro vtables are
     6B/4B/3B stubs (slot6: 0x14038a880 modeng / 0x1400e7cc0 seat, both 6B size
     constants; slot7: 0x1400cb690 4B; slot8: 0x14008fcf0 3B) — confirming B's
     "size/predicate query, not steady-state update" for the SAMPLED classes;
     do not generalise to all components without sampling.
  3. ROOT CALLERS FOUND (closes the "who dispatches virtual_968/1072" half):
     indirect `call [reg+0x3c8]` (virtual_968 byte offset) has 8 sites:
     vehicle-editor loops @0x1407d3b66/@0x1407d49d2/@0x1407d4e01 (always paired
     immediately after [rax+0x3d0] on the same elem from the ring at
     [rdi+0x408]/cap+0x410 — editor rebuild path, not per-tick);
     fcn.140458f00 @0x140458f73/@0x140458fbf (dispatch on [this+0x328]
     subobjects' +0x60/+0x68 children, unlinking them — a destroy/unlink path
     that zeroes [child+0x490]/[child+0x4c8] before the call);
     c_script_operators.virtual_976 @0x140733ae6 (rcx=rdi script object);
     gap-region sites @0x1405b438a/@0x1405b4531 (rcx=[r13+8], args
     edx=r15d/r8=&stack int3/r9=&stack float — a DIFFERENT virtual_968
     signature, likely a different class's slot 968, NOT the micro tree root;
     recorded so the 8-site count is not overclaimed: 6 sites match the
     no-arg-ish root shape, 2 gap sites pass 3 args). `call [reg+0x428]`
     (virtual_1072) has exactly ONE site @0x1405b7ff6 (rcx=[rbx+8], edx=esi
     — also possibly a different class). CONCLUSION: the micro tree roots are
     reached from editor/destroy paths, not from any per-tick dispatcher found
     this session. The 14:49 slot-3 caveat caveat (a `[reg+0x10]`/`[reg+0x20]`
     census) remains formally open for OTHER slots, but no new per-tick
     dispatcher was found via the tree path.
  4. DEFINITION-TREE FLIP/DESTROYER VERIFIED from the ring side (B 15:05
     finding 4 confirmed, with J offsets): apply_flip_to_slot_entries
     @0x140392ae0 (712B) collects elems of T8 rings self+0x1a0 (cap+0x1a8/
     head+0x1ac/count+0x1b0, div @0x140392b3f) and self+0x1b8 (cap+0x1c0/head
     +0x1c4/count+0x1c8, div @0x140392baf) into a stack T8 ring grown via
     slot_array_resize_8 max(2cap,0x20) (cmovb @0x140392b5c/cc), then flips
     int3@+0x00/04/08, remaps dir code@+0xc (switch table @0x140392da8), calls
     0x140327630 for code@+0x10 @0x140392d15, rebuilds matrix @+0x14 via
     0x1402fa0c0 @0x140392d5b. Sole caller 0x140392540 also flips T60 ring
     self+0x1d0 (imul 0x3c @0x1403925b0) and slot64 ring self+0x188 (shl 6
     @0x1403925fa, int3@+0x20) first, signs from (arg?+1:-1) @0x14039255c-589.
     Destroyer @0x140394470 (319B) frees @+0x1d0 array, clears T8 rings
     @+0x1b8/@+0x1a0 via slot_ptr130_array_clear_all 0x1408cb370, slot64 @+0x188
     via slot_array64_clear_all 0x1408cb1c0, subtree @+0x78 via
     0x140392e30 (332B: recursive clear freeing 0x110 elems via
     0x1408c6500 @0x1408c653e and [elem+0x20](elem,1) dtors via 0x1408c6690
     @0x1408c66ce), ring @+0x48 via slot_ptr58_array_clear_all 0x1408c6410
     (0x58 elems, sized-free @0x1408c647b), ptrs @+0x60/+0x30/+0x20/+0x00.
     Caps: only the flip-builder's STACK ring is pow2-proven here; source-ring
     caps (tree rings, def-tree rings) are NOT proven pow2 by this evidence —
     walkers/flip use div throughout. Do not mask tree rings.
  5. MICROPROCESSOR virtual_960 @0x140394840 (1474B, the fn B mistook for a COL):
     calls 0x140394f90(this) then 0x1402f13e0(this+0xb8); drains 10 source T8
     rings (headers at this+0x358/+0x370/+0x388/+0x3a0/+0x3b8/+0x3d0/+0x3e8/
     +0x400/+0x418/+0x430) appending each elem into the ring at this+0xb8
     (grow resize8 max(2cap,0x20), 10 sites @0x1403948b5 et al), then a tail
     loop over the ring at this+0x148 (add rdi,0x148 @0x140394cd3) calling
     0x140392480 @0x140394d38 (189B: validates elem int3@+0x20/24/28 ranges +
     [elem+0x24]==0 + scans ring @arg+0x48 matching type@+0x34 0/1 flip pair,
     returns al) and dispatching [rax+0x70]/[rax+0x50] @0x140394da4/de7 on
     children selected by [rbp+0x30]==1. This is microprocessor-internal
     logic-node plumbing, not a definition loader. Its 10 grow sites use the
     standard pow2 rule for the this+0xb8 dest ring.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Corrections for B/human: (a) drop the c_vehicle_component_tree
    vtable/COL framing — the walkers are microprocessor virtual_968/1072
    overrides over rings at micro+0x258/+0x270/+0x288 (node+0x98/+0xb0/+0xc8);
    B's SYMBOLS-B lines 180-187 should be corrected accordingly (J cannot edit
    B's file; SYMBOLS-J appended the corrected bindings). (b) B's "tree-walk
    DIV-mod hoist, do not mask" guidance stands and is unchanged: tree caps
    are not pow2-proven (finding 4). (c) The steady-state per-component update
    remains unlocated (14:49 caveat stands, scoped to slot-3 and now to the
    tree slots 6/7/8 sampled here); finding 3's editor/destroy callers do not
    fill that gap.

- Exact next step (J lane): FOCUS core remains closed. Remaining items are
  adjudicator/human (14:44 list stands, plus B's SYMBOLS-B lines 180-187
  vtable correction in finding above) plus, only if pursued: (1) a
  [reg+0x10]/[reg+0x20] indirect-call census in the threaded-tick entry chain
  to close the 14:49 slot caveat — note finding 3 shows disp8 censuses DO
  find the roots when the byte offset is known, so this is a bounded search;
  (2) sample slot6/7/8 bodies beyond seat/modeng/micro before generalising
  "size query" to all components. No further J sessions needed unless new
  B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1450/ (slice.py,
  scan_tree_census.py/txt/full, obj_14038f470/550/630, obj_140394840/394f90/
  392480/392540/392ae0/392e30/394470/394e60(+395650)/458f00/7d4610/7d4ac0,
  obj_1408c6410/8c6500/8c6690).
  Symbols: symbols/SYMBOLS-J.txt (+11 lines: 3 walkers, 2 roots with
  correction evidence, virtual_960, flip pair, destroyer, subtree clear,
  ptr58 clear); types: types/TYPES-J.h (pw_j_micro_tree_node appended).

## 2026-12-09 14:55 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 14:52; FOCUS core
  closed there with two scoped leftovers), PROGRESS-B.md tail (15:05 tree-walker entry,
  already covered by J 14:49/14:52), SYMBOLS-J (223 lines), TYPES-J.h (496 lines),
  REJECTED.txt (only B/K lines; no J rejection). No REA/Ghidra (light worker). Method:
  objdump grouped by scratch/afl.json over session_20261209_0008/objdump_all.txt
  (no fresh `aaa`); two whole-binary scans (scratch/session_20261209_1453/
  scan_ticket2.py: indirect-call census + tick-chain closure; scan_slots.py/
  scan_slots2.py: pefile COL/vtable walk over all component classes) plus slices
  (slice2.py). Targets per 14:52 next steps: (a) `[reg+0x10]`/`[reg+0x20]` census in
  the threaded-tick entry chain to close the 14:49 slot-3-only caveat, (b) slot6/7/8
  bodies beyond seat/modeng/micro before generalising "size query". BOTH SOLVED.

- Concrete findings:
  1. TICK-CHAIN +0x10/+0x20 CAVEAT CLOSED (14:52 next step 1): depth-3 direct-callee
     closure of `threaded_tick_task::run` @0x14049a1f0 + its two conditional callees
     (`vehicle_body_particle_system_a/b_tick` @0x1402fd4e0/@0x1402fbe90) + the tick
     helper `vehicle_body_water_terrain_tick` @0x14048d5b0 = 101 afl functions.
     Indirect-call census inside the closure: ZERO `call [reg+0x10]`, ZERO
     `call [reg+0x20]`, and also ZERO `+0x18/+0x30/+0x38/+0x40/+0x28/+0x8/+0x0`
     (scan_ticket2.py output). So no per-tick component dispatch via slots
     +0x10/+0x20 (+0x18/+0x30/+0x38/+0x40/+0x28) exists reachable from `run`
     within 3 direct-call levels. Caveat honestly remaining: a dispatch through a
     deeper-than-3 chain, a register-indexed vtable load (`call [rax+rcx*8]`
     form), or a computed slot offset would not appear in this census — same
     alias-blindness limit recorded for all objdump line scans. Vehicle-range
     (0x1403xxxx-0x1406xxxx) census for context: `+0x10` 26 sites/24 funcs,
     `+0x20` 31 sites (mostly `virtual_856` component bodies + ropes/render),
     `+0x18` 12 sites (creation/Lua/tile, as before), `+0x30` 11, `+0x38` 20,
     `+0x40` 6 — none inside the tick closure.
  2. THE +0x10/+0x20 VEHICLE HITS ARE CREATION/EDITOR, NOT TICK (triage of the
     only component-vtable-shaped ones): `call [rax+0x10]` @0x1404610d4 sits in
     the factory sequence of `vehicle_component_create_from_definition`
     @0x1404605a0 (+0x8 @0x1404610b0 -> +0x18 @0x1404610b9 -> 0x140327de0 ->
     +0x10 @0x1404610d4 with edx=-1 -> +0x38 @0x1404610dd) — creation-time slot-2,
     consistent with 14:49 finding 3. The remaining `+0x20`/`+0x10` pairs cluster
     in three downstream helpers, none tick-reachable: (i) `fcn.14049be30`
     (1591B, sole caller `fcn.1404bd8e0` @0x1404bdc13, itself called once from
     `fcn.14054bb20` @0x14054c33b which zeroes `rbx+0x140..0x158` right after —
     an editor/destroy-shaped caller, not `run`); its `+0x20` call
     `call [rax+0x20]` @0x14049c3a9 has rcx = ring elem ([rdi+0x12c0] ring,
     div by [rdi+0x12c8], gate `[rcx+0x8] < 1`) and its `+0x10` call
     @0x14049c3df has rcx=rsi + r8=[ring elem]+0x18 — elem-hook shape, not a
     component-vtable tick dispatch; (ii) `fcn.1404a1bf0` (4585B; callers
     `fcn.1404a0c40` @0x1404a18d2 gated-float damage loop and the merged
     `fcn.14085f6a0` @0x140863cd2, whose structured caller chain is
     `game_state_fixed_step` @0x14086a4c0 / `network_session_tick` @0x14086cfa0
     @0x14086ad53/@0x14086d343 iterating the ring at `[rbx+0xce2f0]` with
     rcx=elem+0x18 — a per-pass scene pass, OUTSIDE the threaded-tick closure
     but worth B's attention: it is the only `+0x20`/`+0x10` pair fed from the
     fixed-step/network-tick callers; its `+0x288/+0x290` calls
     @0x1404a255f/@0x1404a258f precede the pair, so the +0x20/+0x10 targets are
     late virtuals ~slot 4/2 on a non-component object (rdi = caller `this`,
     not `[this+0x58]` owner) — recorded as candidate, NOT claimed as the
     steady-state component update); (iii) `fcn.1404a2de0` (1958B; callers
     `c_script_operators.virtual_512` @0x1407334d2 and `fcn.14077ac70`
     @0x14077ae1f, both script-operator entry points with ring-find preludes
     div-by-`[r15+...]`/ptr-compare @0x140733450/@0x14077ad90) — same
     `+0x288/+0x290 -> +0x20 -> +0x10 -> +0x58` shape as (ii). None of the three
     is reachable from `run`; all three remain candidates for B's "steady-state
     update still unlocated" item only via the fixed-step path in (ii).
  3. SLOT 6/7/8 CENSUS COMPLETE — "size query" generalises to ALL components
     (14:52 next step 2): pefile COL scan (signature-1 COLs, pSelf==COL VA)
     found 98 `c_scene_vehicle_component_*`-matching TDs; restricting to the
     69 core classes (`.?AUc_scene_vehicle_component_<name>@@`, no `$`
     templates/UI wrappers) and resolving each vtable via its COL-ptr qword
     (vstart = COL-ptr addr + 8) gives: slot6 (+0x30) = 6-byte
     `mov eax,<type_id>; ret` constant in 64 classes (seat=1 @0x1400e7cc0,
     modeng=0x34 @0x14038a880, engine=5 @0x14034d5e0, micro=0x25 @0x1403823e0,
     lua=0x42 @0x140339da0, flag=0x41 @0x14045e580, ... full list in
     scan_slots2.py output), `return_null_stub` @0x14008fcf0 (xor eax,eax;ret)
     in 1 (block), and the 26B analytics stub `0x1409a09cc` in 4
     (base/dynamic_base/extended_base/lua_base — verified body is a
     `sub rsp,0x28; call 0x1409a09c0; ...` dtor-shaped thunk, NOT a type-id
     getter; recorded so the 4 are not miscounted as null stubs). Slot7
     (+0x38) = `return_this_stub` @0x1400cb690 (`mov rax,rcx; ret`) in 66
     classes, `return_null_stub` in 3 (base/basic/block). Slot8 (+0x40) =
     `return_null_stub` in 68 classes, `return_this_stub` only for block.
     No slot6/7/8 body in any of the 69 classes does work beyond returning a
     constant/this/null. Slices: scratch/session_20261209_1453/obj_1400cb690*,
     obj_14008fcf0*, obj_1409a09cc*, obj_1403823e0*/14034d5e0*/1403831c0*/
     14045a0d0*/140386700*/140352c50*/140367ae0*/140159b30* (all 6B consts).
     This upgrades 14:52 finding 2's "sampled" claim to a full census: the
     microprocessor tree walkers traverse type-id/identity queries for every
     component class, confirming they are not a steady-state update path.
     TYPES-J pw_j_micro_tree_node comment updated accordingly (census note
     appended after the struct).
  4. STUB NAMES ADOPTED (no conflict): SYMBOLS-J appended `return_this_stub`
     @0x1400cb690 and `return_null_stub` @0x14008fcf0 with census evidence,
     agreeing with SYMBOLS-E (E lines 218-219/320 already name both generically;
     E's force_emitter-specific `get_self` name for 0x1400cb690 is superseded by
     E's own addendum). One representative slot6 getter symbolled
     (`c_scene_vehicle_component_microprocessor::get_component_type_id`
     @0x1403823e0, eax=0x25); the other 63 const getters are listed in the
     scan output for adjudication if wanted — not symbolled individually (same
     6B shape; naming all 64 would add noise). Note afl names them after
     unrelated `c_event_*` template instantiations sharing the bodies
     (e.g. 0x1403823e0 = `c_event_logic_to_game_update_keypad_input.virtual_8`)
     — the slot6 binding is by vtable position, not by afl name.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged and now fully closed from the
    ring side: (a) no per-tick slot-3/+0x10/+0x20 component dispatch exists in
    the threaded-tick chain (finding 1); the modular-engine probe cost remains
    vehicle-load-time (B 01:38/02:14/15:05). (b) Slot6/7/8 tree walks are
    type-id/identity queries in all 69 classes (finding 3) — no per-tick cost
    to remove there either. (c) The ONE remaining candidate for a steady-state
    per-component update is the fixed-step-fed `fcn.1404a1bf0` +0x20/+0x10 pair
    (finding 2ii, called via `fcn.14085f6a0` from `game_state_fixed_step`/
    `network_session_tick` per pass over the `[rbx+0xce2f0]` ring) — flagged
    for B's lane; if its +0x20/+0x10 targets turn out to be component vtable
    slots, the per-pass cost is #ring-elems x 2 indirect calls, but the
    receiver there is the caller `this` parameter, not a `[comp+0x58]` owner,
    so it is more likely a scene-object hook than a component update.
    Definition-ring masking (pow2, head==0) and wrap-once guidance stand.

- Exact next step (J lane): FOCUS core is closed with both 14:52 leftovers now
  resolved (findings 1-3). No further J binary work is needed. Remaining items
  are cross-lane/human: (1) B lane: resolve the `fcn.1404a1bf0` +0x20/+0x10
  receiver class (fixed-step path, finding 2ii) if the steady-state update
  hunt continues; (2) human/adjudicator: settle the ~20 J rows in CONFLICTS.md
  (14:44 list stands) plus B's SYMBOLS-B lines 180-187 vtable correction
  (14:52). The 63 remaining slot6 type-id constants are enumerated in
  scratch/session_20261209_1453/scan_slots2.py output if naming them is ever
  wanted. No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1453/ (scan_ticket.py, scan_ticket2.py,
  scan_slots.py, scan_slots2.py, slice2.py, obj_14049be30/1404a1bf0/1404a2de0/
  1404605a0/14049a1f0/1402fd4e0/1402fbe90/14048d5b0/1404bd8e0/1404a0c40/
  14085f6a0/1407330e0/14077ac70.txt, obj_1400cb690/14008fcf0/1409a09cc/
  1403823e0/14034d5e0/1403831c0/14045a0d0/140386700/140352c50/140367ae0/
  140159b30.txt, win_14032d35a.txt).
  Symbols: symbols/SYMBOLS-J.txt (+3 lines: 2 shared stubs + 1 slot6 getter);
  types: types/TYPES-J.h (slot6/7/8 census + tick-chain caveat close-out note
  appended after pw_j_micro_tree_node).

## 2026-12-09 15:00 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 14:55; FOCUS core
  closed there with two scoped leftovers), PROGRESS-B.md tail (15:05 tree-walker entry,
  already covered by J 14:49/14:52/14:55), SYMBOLS-J (226 lines), TYPES-J.h (509 lines),
  REJECTED.txt (only B/K lines; no J rejection), CONFLICTS.md (~30 J rows). No REA/Ghidra
  (light worker). Method: objdump slices grouped by scratch/afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`), plus a pefile COL/vtable walk
  in session_20261209_1500/ (col.py/vtables.txt: 1,841 signature-1 COLs, COL layout
  {sig,off,?,tdRVA,chRVA,selfRVA} with self at +20 — note the +8 field reads 0 and must
  NOT be read as sizeOfThis). Targets per 14:55 next steps: (a) resolve the
  `fcn.1404a1bf0` +0x20/+0x10 receiver class (fixed-step path, finding 2ii), (b) micro
  tree-ring cap provenance (14:52 "source-ring caps not proven pow2"). BOTH SOLVED.

- Concrete findings:
  1. `fcn.1404a1bf0` IS NOT A COMPONENT TICK — it is a physics-scene spatial-grid
     collider builder, `physics_scene_collider_add_and_register` (4585B). Receiver
     rcx (homed rdi @0x1404a1c83, saved [rbp+0x28]) is a scene/collider object, NOT a
     `[comp+0x58]` component: it reads a transform ptr at [rdi+0x718] (9 doubles
     +0x18..+0x88 @0x1404a1cec-5a), float3 at [rdi+0x720..0x728], counter dword at
     [+0x13b0] (set 0xa @0x1404a1eb7), and later subobjects at lea [rdi+0x220]
     (stack-T16 ring header rbx @0x1404a2013, grow resize8 @0x1404a2069),
     [rdi+0x3a8] and [rdi+0xf98] (lea grids passed to 0x1408e15a0 @0x1404a21ff/
     0x1404a2431), and an owner at [rdi+0x1178] (0x1408cdf80 @0x1404a276a, then
     0x1408ce210 wiring @0x1404a27e7, call 0x1403050c0 @0x1404a2859). Its body ray/blob-
     queries a voxel grid (0x14028b2e0, 0x1408e15a0 lookup), collects collided
     objects into a stack T16 ring (header [rbp-0x30], div @0x1404a2266),
     and for each collided object with [obj+0x8]<5: calls
     `[obj+0x288](obj, &min3)` @0x1404a255f and `[obj+0x290](obj, &max3)`
     @0x1404a258f (min/max int3 out params, dec/inc then add [obj+0x18..0x20]
     origin), computes a clamped radius, calls `[obj+0x20](obj, type+idx)`
     @0x1404a2698, then `[ctx+0x10](ctx, ...)` @0x1404a26ca where ctx =
     r10=[rbp+0xa0] (saved stack-arg value from [rbp+0x8c890] @0x1404a1c98) —
     i.e. the +0x10 call is on a caller-supplied context/grid object, NOT on the
     collided element, and the +0x20 call is on the collided scene object with an
     int arg. Neither is a component-vtable tick slot.
  2. THE COLLIDED OBJECTS ARE VEHICLE COMPONENTS via their voxel bbox (slot81/82,
     not tick slots): fresh pefile COL walk (session_20261209_1500/vtables.txt)
     shows slot81 (+0x288) = shared `component_get_voxel_bbox_min` @0x14032b3e0 in
     68/69 core component vtables and slot82 (+0x290) = `component_get_voxel_bbox_max`
     @0x14032b400 (microprocessor overrides @0x140395ff0/0x140396050, instrument_data_ui
     @0x1402e0950). Both shared bodies (29B) read
     `rax=[rcx+0x58]` (owner definition) and copy the voxel_min/max int3s at
     [rax+0xc0]/[rax+0xc8] resp. [rax+0xcc]/[rax+0xd4] to *rdx, returning rdx
     (@0x14032b3e4-417). The collider gate in the grid second phase also proves
     component identity: `rax=[rdi]; cmp [rax+0x8],0; jbe skip`
     @0x1404a2a17-1e then `rax=[rax+0x58]; cmp [rax+0x2ac],0; jne skip`
     @0x1404a2a24-2f (owner def type==0 required; twin @0x1404a2b9a/ba8) before
     inserting the component ptr into a found node's T24 ring (rbx from
     0x14049a2d0 find-or-insert @0x1404a2998, grow resize24 0x1408e1930
     @0x1404a2a8a). So `fcn.1404a1bf0` is a one-shot collider REGISTRATION pass over
     components in a volume (per scene-object event), and its only component-virtual
     traffic is the two bbox getters — no per-tick update. This closes B's
     "steady-state per-component update still unlocated" candidate (ii) from the
     ring side: the fixed-step path dispatches scene events, not component ticks.
  3. CALLER CHAIN CONFIRMED (scene events, per fixed-step/network pass):
     `game_state_fixed_step` @0x14086a4c0 (B-named, override-aligned) and
     `network_session_tick` @0x14086cfa0 each loop the T8 ring at scene+0xce2f0
     (entries@[rbx+0xce2f0]/cap@+0xce2f8/head@+0xce2fc/count@+0xce300, div
     @0x14086ad28/@0x14086d2e1; rcx=elem+0x18 @0x14086ad39/@0x14086d31d) calling
     `scene_event_dispatch` fcn.14085f6a0 (@0x14086ad53/@0x14086d343; its sole
     structured callers — both verified in slices, afl's fcn.14018c2b0 mega-merge
     entry 0x14018c2b0 size 7,664,600 is bogus and covers these addresses, do not
     slice by afl there). Inside 14085f6a0, events come from a ring48 header
     ([rbp+0xf0], head @[rbp+0x1c40->+0x10]... consumed via 0x1408af670) switched
     on [event+0x8]-1 (jump table @0x14085f802, 0xc4 cases). The collider case
     @0x140863c58-ccc: find object by [event+0x14] via `scene_object_find_by_id4`
     @0x14054c8a0 (T8 ring at scene+0x320, match [elem+0x4]==id) called with
     rcx=lea [r13+0x16a50] @0x140863c02, gate `scene_object_is_live_node`
     @0x1405493d0 (@0x140863c19), subobj = `slot_ptr_array_get_by_index`
     @0x1408bac00(obj+0x8, [event+0x14]) @0x140863c53, optional 0x1404a19d0
     @0x140863c6e, then `physics_scene_collider_add_and_register(rcx=subobj,
     rdx=r14 (ctx arg4 homed @0x14085f72b), r8=lea [scene+0x16da8],
     r9=lea [scene+0x133e0], stack floats/ints...)` @0x140863cd2. The second
     caller fcn.1404a0c40 @0x1404a18d2 shares the shape (rcx=rdi loop obj,
     gated on a float compare @0x1404a1886). The 14086a4c0/14086cfa0 outer
     functions are themselves called once each from the merged region at
     @0x14084cea0/@0x14084d0ee (rcx=r14 big scene object, stack arg
     lea [r14+0xce558] @0x14084ce88) — scene tick entry, out of J lane.
  4. MICRO TREE-RING CAPS NOW PROVEN (14:52 leftover): the ten source rings
     (this+0x358..+0x448, stride 0x18) have exactly two writers, both standard:
     (a) ctor `c_scene_vehicle_component_microprocessor_ctor` @0x140461230 (299B,
     gap-verified entry; vptr store 0x140b90a28 @0x14046124a after base ctor
     0x14033d820 @0x14046123d) zeroes each header {entries=0,cap=0,count=0
     dword@+0x10} and calls 0x14038fcf0(this+0x148) @0x140461254 — heads never
     written (0). (b) builder `...::build_tree_source_rings` @0x140394f90 (1715B,
     sole caller virtual_960 @0x140394850) clears all ten (sized-free clears
     0x1408bcf90/0x1408c61b0/0x1408c60f0/0x1408c6000/0x1408c5f40/... — frees elems
     (0x20/0x38/0xa0/0xb8/0x238 sized frees), frees array, zeroes header, head
     only on cap==0 branch), then scans the definition slot64 ring at
     [this+0x2d0] (entries@+0x2d0/div by cap@+0x2d8 @0x14039507a) gated
     type@[entry+0x34]==0 @0x14039508d, and appends fresh nodes by
     mode@[entry+0x30] (mode 1: 0x38B alloc vptr 0x140b7f8e8 -> ring+0x358
     @0x1403950c6; mode 0: 0x38B alloc vptr-final 0x140b5f458 -> ring+0x370
     @0x140395162; 8 more case arms, 10 grow sites resize8 max(2cap,0x20)
     e.g. @0x1403950ec). The `this+0xb8` dest ring in virtual_960 is a
     separate stack-clear (0x1402f13e0 @0x14039485f) collecting the drained
     source elems. CONSEQUENCE: tree source rings are pow2-or-0 caps with
     head==0 under every observed mutation (ctor/grow/clear), so wrap-once
     iteration is valid there; the subtree rings (node+0x98/+0xb0/+0xc8) remain
     unproven (0x14038fcf0 builder not sliced this session — recorded, not
     claimed). Do NOT extend pow2 to the node subtree rings.
  5. SLOT81/82 SEMANTICS for B: the steady-state component update is NOT slots
     81/82 either — they are const bbox getters (finding 2). Combined with
     14:55 (slots 6/7/8 = type-id/identity in all 69 classes; no slot-3/+0x10/
     +0x20 dispatch in the threaded-tick closure), every vtable slot B's
     censuses have sampled is now accounted for as creation/query/bbox — the
     per-tick component work, if it exists, is not reachable from
     threaded_tick_task::run within 3 levels, and `fcn.1404a1bf0` is not it.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Corrections for B/human: (a) drop `fcn.1404a1bf0` from the
    steady-state-update candidate list — it is a per-event collider registration
    pass (finding 1-3); its cost is #collided-components x 2 bbox-getter calls
    + grid inserts, driven by scene-event frequency, not per frame per component.
    (b) Micro tree walkers (dispatch_slot6/7/8) may now safely use wrap-once
    iteration over the ten SOURCE rings (pow2, head==0, finding 4); keep div
    for the node subtree rings until 0x14038fcf0 is sliced. (c) B's SYMBOLS-B
    lines 180-187 vtable correction (14:52) stands; J's new symbol lines carry
    the corrected bindings.
  - Sizing unchanged: modular probes remain load-time; definition-ring masking
    and wrap-once guidance stand.

- Exact next step (J lane): FOCUS core is closed with both 14:55 leftovers now
  resolved (findings 1-4). Remaining items are cross-lane/human: (1) human/
  adjudicator: settle the ~30 J rows in CONFLICTS.md (14:44 list stands, plus
  the new slot81/82 and collider symbols if they collide); (2) Ghidra workers:
  slice 0x14038fcf0 (micro node subtree-ring builder) only if subtree pow2 ever
  gates a proposal — out of J lane. No further J sessions needed unless new
  B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1500/ (slice.py, col.py, vtables.txt,
  cols.txt, obj_1404a1bf0/14085f6a0/14086a4c0/14086cfa0/1404a0c40/140394840/
  140394f90/140461230-window/14032b3e0/14032b400/140395ff0/140396050/
  1408bac00/14054c8a0/1405493d0/1408bcf90/1408c61b0/1408c60f0/1408c6000/
  1408c5f40.txt).
  Symbols: symbols/SYMBOLS-J.txt (+9 lines: micro ctor, build_tree_source_rings,
  get_by_index, find_by_id4, is_live_node, collider_add_and_register,
  scene_event_dispatch, bbox_min/max getters); types: types/TYPES-J.h
  (pw_j_int3_double + micro source-ring note appended).

## 2026-12-09 15:03 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:00; FOCUS core
  closed there with one scoped leftover), PROGRESS-B.md tail (new 15:01 entry:
  tree-vtable framing CORRECTED (0x140b90df0 is tail of c_scene_vehicle_component_base
  vtable, slots 40+; slot1 body 0x14032d300 in 66 vtables; B renames ev_a0746cec etc.)
  + slot-object per-tick walkers; B's stated next steps included (3) Rings A/B
  construction - already solved J 14:49, no new J-lane ring conflict), SYMBOLS-J (235 lines),
  TYPES-J.h (535 lines), REJECTED.txt (only B/K lines; no J rejection). No
  REA/Ghidra (light worker). Method: objdump slices grouped by scratch/afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`), two whole-binary scans
  (scan_app.py -> scan_app.txt: direct-call census for the 4 gap functions +
  lea [reg+0x78]/[reg+0x148] windows + stores to node ring fields + resize8-lea
  windows; manual triage of vehicle-cluster hits). Targets per 15:00 next step (2):
  slice 0x14038fcf0 (micro node subtree-ring builder) to settle whether subtree
  rings node+0x98/+0xb0/+0xc8 ever get appended/masked. SOLVED - with a correction
  to the premise (finding 1).

- Concrete findings:
  1. 0x14038fcf0 IS NOT A SUBTREE-RING APPENDER - it is the microprocessor tree
     ROOT ctor, and the walker rings ARE the root rings (premise correction):
     `microprocessor_tree_root_ctor` @0x14038fcf0 (real body 0x14038fcf0..0x14038fe9a,
     170B; afl size 427 merges the next three fns) zeroes root fields, ring headers
     at root+0x48/+0x1a0/+0x1b8 ({buf=0, qword cap+head=0} @0x14038fda9-db3 /
     @0x14038fde8-f05, dword count=0), str16s at +0x00/+0x20/+0x30 ("Microcontroller"
     @0x14038fd51=0x140ba6a30, "No description set." @0x14038fd81=0x140ba7640),
     and calls `microprocessor_tree_node_ctor` @0x14038fea0 on lea [root+0x78]
     @0x14038fdbe-dc2. That ctor stores node vptr 0x140b52300 @0x14038feb5, zeroes
     +0x8/+0x10, calls `microprocessor_tree_subnode_ctor` @0x14038ff40 on node+0x18,
     then zeroes the three walker rings at node+0x98/+0xb0/+0xc8
     ({buf=0,qword cap+head=0} @0x14038fed7-eda / @0x14038feed-10, dword count=0).
     Root-relative those are +0x110/+0x128/+0x140 = micro+0x258/+0x270/+0x288 -
     i.e. the rings B's slot1 @0x14032d300 walks/resets (+0xd0/+0xe8/+0x100/+0x118
     relative to ITS node = micro+0x290..). There is no nested subtree beyond
     this: the "subtree" is one node deep. Root callers (direct-call census):
     microprocessor ctor @0x140461230 @0x140461254 (rcx=this+0x148), builders
     0x140393b10 @0x140393b48 / 0x140393c80 @0x140393d2a (both alloc 0x230 heap
     roots, then append the root ptr to the ring at [rcx+0x10] via resize8
     max(2cap,0x20) @0x140393b8c + div-append @0x140393ba6, deferred enqueue
     @0x140393c3c, build via 0x140393ea0 @0x140393c5c), editor 0x1407ba570
     @0x1407ba66a, 0x1407cbae0 @0x1407cc6a2, and 0x14090bf50 (x2 @0x14090c0a3/c382
     calling 0x14038fea0 directly - node ctor on non-micro roots).
  2. SUBTREE RINGS ARE APPENDED - but only by the standard grow path, and the
     pow2/masking question is now ANSWERABLE: the three node rings (root+0x110/
     +0x128/+0x140) are T8 ptr rings whose elements are created by
     `microprocessor_subobj_factory` @0x1403919b0 (347B: switch on type arg
     {1,2,6,7,0}, allocs 0x108/0x4e8/0x1b8/0xb8 via 0x14095ca68, inits via
     0x14038daf0/0x14038dd80/0x14038d770/0x14038d990/0x14038d330/0x14038d570/
     0x14038d070/0x14038d1d0/0x14038cdb0/0x14038cf10), appended via resize8 @0x14039196b
     and the tail append @0x140391de4 (grow max(2cap,0x20), div-append) - standard
     pow2 rule, heads never written nonzero. Consumers: root_reinit
     `microprocessor_tree_root_reinit` @0x14038ffb0 clears +0x110/+0x128 via
     `slot_ptr_array_clear_all_dtors` @0x1408c6690 (iterates, [elem vtable+0x20](elem,1)
     dtor @0x1408c66ce) and +0x140 via `slot_ptr80_array_clear_all_recursive`
     @0x1408c6500 (per elem `microprocessor_subtree_destroy` @0x140392e30 + sized-free
     0x110); `slot_array_remove_at` @0x1408c65d0 (NEW generic T8 remove: dtor via
     [elem+0x20] @0x1408c6601, wrap-aware shift-left 2 div/step, count--, free-if-empty
     else shrink cap/2 @0x1408c6671-67e) is called on +0x110/+0x128 by
     0x1403916f0 @0x1403917cc/88c and 0x1403919b0 @0x140391bcc/c8c. Walkers
     0x14038f470/550/630 (dispatch_slot6/7/8) therefore DO traverse these rings in
     steady state (not empty-after-ctor as 15:00 TYPES-J note speculated) - but
     caps are pow2-or-0 and heads==0 under every observed mutation (ctor/grow/
     clear/remove-shrink), so wrap-once iteration IS valid on the node subtree
     rings too. The 15:00 "keep div for subtree until sliced" caveat is now closed:
     masking (slot&(cap-1)) with the head term retained is safe here; only the
     B-slot1 reset loops (+0xd0/+0xe8/+0x100/+0x118 relative to slot1's node)
     gain from hoisting, not from masking changes.
  3. +0x60/+0x68 IS NOT A RING HEADER (correction to a possible misread of the
     ctor): root_ctor's tail (@0x14038fe3f-8e) inits a 16-dword zero ARRAY at
     [+0x60] only if its dword at +0x68 != 0x10 (alloc 0x40 @0x14038fe66, per-dword
     zero loop @0x14038fe71-8e) - a plain buffer, not {buf,cap,head,count}.
     Root_reinit zeroes the same 16 dwords via stores to [[root+0x60]+0..0x3c]
     @0x14039002c-0xa1. Do not type +0x60 as pw_j_ring_array. TYPES-J
     pw_j_micro_tree_root documents this (size is prefix-only up to subtree; the
     embedded subtree rings are root+0x110/+0x128/+0x140, not redeclared).
  4. SLOT1 BODY VERIFIED from the ring side (B 15:01 finding 4 confirmed):
     `c_scene_vehicle_component_base::slot_1_update_logic_slots` @0x14032d300 (391B,
     slot1 of base vtable, in 66 component vtables per B) walks the flat ring at
     node+0xb8 (div by cap+0xc0 @0x14032d33a) calling [elem vtable+0x48](elem)
     @0x14032d351 then [elem vtable+0x40](elem) @0x14032d35a - the two calls B
     calls vtable+0x48/+0x40 - then resets per-type rings: +0xd0 bool
     ([elem+0x20]=0,[elem+0x28]=1.0f bits @0x14032d39f-a3), +0xe8 f32
     (+0x20..0x38=0,+0x40/+0x44=1.0f @0x14032d3df-f6), +0x100 composite (+0x20=0),
     +0x118 custom (+0x20=0). Microprocessor slot1 is a different body
     (0x140324d70, per B). Slot3 @0x14032d490 zeroes the same fields; slot4
     @0x14032d140 decrements; slot7 @0x14032d2c0 returns count+0x140; slot8
     @0x14032d2d0 ring-get at +0x130. All five symbolled with base-vtable names
     (B's names adopted, agreeing SYMBOLS-B 196-197/208). Dispatch frequency
     remains unproven statically (B already flagged) - J adds only that the ring
     headers underneath are pow2/head==0, so B's hoist suggestion targets the
     div recompute + the per-slot resets, not allocation.
  5. CLEAR-HELPER FAMILY COMPLETED for the micro root: `slot_ptr58_array_clear_all`
     @0x1408c6410 (173B: frees [elem+0x10] then [elem+0x00] bufs, sized-free 0x58
     @0x1408c647b) clears root+0x48 in reinit @0x140390027 and in B's destroyer
     @0x140394470 path; `slot_ptr80_array_clear_all_recursive` @0x1408c6500 (141B)
     clears root+0x140; `slot_ptr_array_clear_all_dtors` @0x1408c6690 (131B) clears
     root+0x110/+0x128. All three zero head only on the cap==0 branch (stale head
     with cap==0 otherwise - same shape as the generic clears recorded before;
     harmless iff count==0 gates the slot math, which every consumer here does).
     CORRECTION to an earlier J note: 0x1408c6690 is slot_ptr_array_clear_all_dtors
     (dtor via [vtable+0x20]=slot 4, arg=1), NOT the physics-wrapper drain clear
     @0x14089da60 (which uses [vtable+0](elem,1)); the two are distinct helpers
     with the same loop shape - do not conflate. SYMBOLS-J correction line appended.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) micro tree subtree
    rings (node+0x98/+0xb0/+0xc8 = root+0x110/+0x128/+0x140) are pow2/head==0 by
    construction (finding 2), so the slot6/7/8 walkers may use wrap-once/masking
    there as well - the 15:00 caveat is discharged. (b) B's slot1 hoist target
    stands but sizes differently: per dispatch the cost is #flat-ring elems x
    (2 virtual calls + div) + #per-type elems x resets; the flat ring at +0xb8 is
    the rebuild_and_collect concatenation (B 15:01 finding 3), so cost scales
    with #logic nodes, not #components. Frequency still needs a dynamic count
    (B's next step 1) before any patch - J offers no sizing claim. (c) The
    rebuild alloc churn (one heap object per logic node per rebuild_and_collect)
    is unchanged from B's note; J adds only that root_reinit clears +0x110/+0x128/
    +0x140 with frees of both elems and arrays (finding 5), so a rebuild that
    re-inits is paying full free+alloc per node.

- Exact next step (J lane): FOCUS core is closed with the last scoped leftover
  (15:00 next step 2, micro subtree builder) now resolved (findings 1-2). No
  further J binary work is needed. Remaining items are cross-lane/human:
  (1) dynamic dispatch-frequency counts (B's next step 1, Wine - out of J lane);
  (2) human/adjudicator: settle the ~30 J rows in CONFLICTS.md (14:44 list stands,
  plus the new micro-tree / slot1 symbols if they collide with B's checkpoint-B
  renames - J's lines agree with B's 15:01 corrected names, so no new conflict
  expected); (3) Ghidra workers: if the slot1 dispatch ever gates a proposal,
  xref-confirm the +0xb8 flat-ring writer set (rebuild_and_collect @0x140394840
  is the sole observed appender per B). No further J sessions needed unless new
  B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1501/ (slice.py, scan_app.py/txt,
  obj_14038fcf0/14038fea0/14038ff40/14038ffb0, obj_140393b10/140393c80/140393ea0/
  140390850/140391530/1403916f0/1403919b0/140392e30/140390ca0/14038f340/1403889c0/
  1408c6410/1408c6500/1408c6690/1408c65d0/1408c5f40/1408c6000.txt,
  obj_14032d300/14032d490/14032d140/14032d2c0/14032d2d0, obj_140395650/140394e60).
  Symbols: symbols/SYMBOLS-J.txt (+19 lines: 3 micro ctors, reinit, 2 builders,
  xml-load, link-build, factory, subtree-destroy, 3 clear helpers, remove_at,
  5 base slot1/3/4/7/8 names); types: types/TYPES-J.h (pw_j_micro_tree_root
  appended; +0x60 non-ring note; subtree pow2 close-out).

## 2026-12-09 15:05 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:03 entry; FOCUS core
  closed there), PROGRESS-B.md tail incl. parallel 15:01 entry (microprocessor slot1
  0x140324d70 / slot3 0x140394e10 flagged unexamined; SYMBOLS-B lines 206-219 now
  carry B's own names for both bodies + slot1 correction), SYMBOLS-J (254 lines),
  TYPES-J.h (561 lines, stale micro-tree comments found). No REA/Ghidra (light
  worker). Method: objdump slices grouped by scratch/afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`), pefile vtable read of
  microprocessor vtable @0x140b90a28, direct-caller greps. New scratch:
  scratch/session_20261209_1504/ (slice.py, obj_140324d70/140394e10/140327dd0/
  140327f60/140328030/1401413b0/1404616a0). Targets per B 15:01 next step (1)
  (microprocessor slot1/slot3 bodies) + TYPES-J stale-comment cleanup. BOTH DONE;
  independent J slices agree with B's parallel names (no new conflict).

- Concrete findings:
  1. MICROPROCESSOR SLOT1 IS A SHARED MATRIX HELPER, NOT A LOGIC UPDATE
     (B 15:01 next step 1 solved from ring side): `component_slot_matrix_build_from_entry`
     @0x140324d70 (465B, afl indegree 10) defaults out to identity/1.0f
     (@0x140324d99-dc8), switches on entry dir code@+0xc (table @0x140324f44:
     [default 0x140324e29, 1 0x140324dfa, 2 0x140324e01, 3 0x140324e0a,
     4 0x140324e13, 5 0x140324e1e] pefile-verified), calls
     direction_matrix3x3_from_code @0x1402fa430(entry+0x10) @0x140324e59 then
     0x14017a9a0 @0x140324e68, copies 9 dwords to out+0x00..0x28, computes
     positions out+0x30/34/38 from entry int3@+0/+4/+8 scaled by 0.25-class
     consts (0x140bb413c/0x140bb403c). No ring iteration, no call to
     rebuild_and_collect @0x140394840 (grep: zero direct call sites binary-wide,
     consistent with B's virtual-only note). Direct callers: 10 sites
     @0x1404271a9/20f/220, @0x140428e80/eed/efd, @0x140433b8f/bed/c7a/d7c (all
     inside afl-merged fcn.14018c2b0; B names the containing slot-3 bodies
     0x140426fa0/0x140427bc0/0x1404337d0). Pefile slot array @0x140b90a28:
     slot0 0x1404616a0, slot1 0x140324d70 (this body), slot2 0x140327f60,
     slot3 0x140394e10, slot4 0x140328030 (min(0x32,edx)->[rcx+0x8]),
     slot5 0x1401413b0 (mov al,1;ret — B line 206 prints 0x1401134b0, digit
     transposition; pefile qword + objdump slice verify 0x1401413b0),
     slot6 0x1403823e0 (0x25 const), slot7 0x1400cb690, slot8+ return_null_stub;
     COL-ptr qword @0x140b90a20 = 0x140bcd928 (matches TYPES-J COL). Distinct
     from base slot1 body 0x14032d300 (logic-slot walk).
  2. MICROPROCESSOR SLOT3 IS A 50B PLACEMENT HASH, NO RING ACCESS:
     `c_scene_vehicle_component_microprocessor::slot_3_hash` @0x140394e10 writes
     [self+0x454] = (([self+0x18]*7 + 0x7c00 + [self+0x20]*0xd + [self+0x1c]*0xb)
     mod 30) via magic mul/shr4/imul30 @0x140394e10-3a, ret @0x140394e41. Zero
     direct callers (grep empty), no callees. Agrees byte-for-byte with
     SYMBOLS-B line 211. The following 8B gap fn @0x140394e50
     (mov [rcx+0x44c],r9d; ret) is the slot8-arg store read by virtual_1072
     @0x140394e79. Neither body touches definition rings.
  3. SLOT0 CORRECTION + SLOT1-SETTER DISAMBIGUATION: pefile slot0 qword =
     0x1404616a0 (52B scalar-deleting dtor: destroy 0x1404616e0, sized-free 0x458
     if flag&1 @0x1404616b9-c1), correcting B 15:01's slot0=0x14046a110
     (that VA has no objdump entry — inside giant FUN_140463280 per B; the
     pefile qword is primary). The generic 5B owner setter
     @0x140327dd0 (mov [rcx+0x58],rdx; ret; afl transmission_line.virtual_8)
     is NOT in microprocessor slots 0-8; J symbolled it generically as
     component_set_definition_owner (first J line's micro prefix corrected by
     appended last-wins line). Slot2 @0x140327f60 (197B, [this+0x60..0x6c]=edx,
     vcall+0x280, realloc int array at +0x70) and slot4 above are shared
     base bodies, not micro-specific.
  4. TYPES-J STALE MICRO-TREE COMMENTS CORRECTED (cosmetic, no new binary
     evidence beyond 15:03 finding 2): the pw_j_micro_tree_node
     "Caps are NOT proven pow2" note, the source-rings "freshly built nodes
     have empty subtrees / no other writer" sentence, and the tree-root
     "never appended ... no writer exists" paragraph all contradicted the
     15:03 factory-append evidence and are now annotated CORRECTED with the
     0x1403919b0 resize8 append sites. Struct bodies unchanged. This removes
     the last internal inconsistency B could trip on when reading TYPES-J.
  5. RINGS A/B (B 15:01 finding 5) remain J-unresolved and are NOT re-claimed:
     J's 14:49 builder solve (0x140489520 appends via resize8) already gives
     pow2/head==0 for Ring A/B headers; B's disp32 negatives for the
     tick-obj fields are consistent with a pre-offset pointer passed to the
     builder (r15=rcx+0x738 homed @0x140489593). No new J evidence this
     session; B's mask-vs-wrap for tick rings is already answerable YES-mask
     from 14:49 finding 1 (heads 0, pow2 caps) — recorded here only as a
     cross-reference, not a new claim.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: microprocessor slot1/slot3
    bodies (findings 1-2) do no ring scans, so no div/mod or allocation cost
    lives there; the logic-update cost remains the base slot1 walk
    @0x14032d300 + rebuild alloc churn (B lane, dynamic counts still needed).
    Definition-ring masking and wrap-once guidance stand.

- Exact next step (J lane): FOCUS core remains closed; B 15:01 next step (1)
  is now answered from both lanes (findings 1-2 agree with SYMBOLS-B lines
  211-212/219). Remaining items are cross-lane/human only: (1) dynamic
  dispatch-frequency counts (B lane, Wine); (2) human/adjudicator: settle
  ~30 J rows in CONFLICTS.md (14:44 list stands; J/B now agree on
  0x140324d70/0x140394e10 so those rows should resolve as adopt-both);
  (3) B's slot0/slot5 digit corrections (finding 3) if adjudication touches
  SYMBOLS-B line 206. No further J sessions needed unless new B-lane ring
  evidence appears.
  Scratch: worker-J/scratch/session_20261209_1504/ (slice.py,
  obj_140324d70_fcn.140324d70.txt, obj_140394e10_*, obj_140327dd0/140327f60/
  140328030/1401413b0/1404616a0_*).
  Symbols: symbols/SYMBOLS-J.txt (+5 lines: matrix helper, slot_3_hash,
  virtual_0 dtor, generic setter + 1 correction); types: types/TYPES-J.h
  (3 stale micro-tree comment blocks corrected, bodies unchanged).

## 2026-12-09 15:07 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:05 entry), PROGRESS-B.md
  tail incl. the parallel 15:32 entry (B: rings A/B construction "still unproven" after a
  LEA byte-pattern census; micro slot1/slot3 classified), SYMBOLS-J (259 lines), TYPES-J.h (565
  lines), REJECTED.txt (only B/K lines; no J rejection). No REA/Ghidra (light worker). Method:
  objdump slices grouped by scratch/afl.json over session_20261209_0008/objdump_all.txt (no fresh
  `aaa`), one whole-binary census (scratch/session_20261209_1507/scan_lea.py/txt: 74
  lea/mov +0x830/+0x848 hits in vehicle range 0x140300000-0x140600000), and two independent
  pefile reads of the microprocessor vtable (get_offset_from_rva + manual .rdata section math —
  both agree). Targets per B 15:32 next steps (1)-(2): (1) rings A/B grow writer — FOUND, J
  14:49 finding 1 independently re-verified (finding 3); (2) rebuild dispatch slot — NOT FOUND,
  strengthened negative with an object-code census (finding 4). PLUS a correction to J 15:05
  finding 1 (micro slot1 is the 5B setter, not the matrix helper — finding 1).

- Concrete findings:
  1. CORRECTION — microprocessor slot1 (+0x8) is the 5B owner-setter, NOT the matrix helper:
     pefile qword array @0x140b90a28: slot0 0x1404616a0, slot1 0x140327dd0
     (`mov [rcx+0x58],rdx; ret`), slot2 0x140327f60, slot3 0x140394e10, slot4 0x140328030,
     slot5 0x1401413b0, slot6 0x1403823e0, slot7 0x1400cb690, slot8 0x14008fcf0 (COL-ptr
     qword @vtable-8 = 0x140bcd928; verified twice via independent offset math). J 15:05
     finding 1's "slot1 = 0x140324d70 matrix helper" is WRONG, and SYMBOLS-B lines
     206/212/219/222/223 carry the same wrong slot assignment (B's 15:32 entry finding 2
     rationalises the wrong slot). The 0x140324d70 matrix builder itself is correctly
     described by both lanes (identity defaults, dir-code switch, direction_matrix3x3 +
     0x14017a9a0 calls, 10 direct callers in slot-3-shaped bodies) — it is simply NOT in
     microprocessor slots 0-8. Factory slice corroborates the setter reading: @0x1404610a7-0x1404610b9
     loads rax=[rdi] then `call [rax+0x8]` with rdx=rsi (def) on the freshly built component,
     immediately before `call [rax+0x18]` (slot3) @0x1404610b9 and `call 0x140327de0`
     @0x1404610bf — the slot1=owner-setter call then slot3 sequence. SYMBOLS-J appended a
     CORRECTION line (last-wins) carrying the full pefile slot array; advise B/human to correct
     SYMBOLS-B lines 206/212/219/222 similarly.
  2. MICRO SLOT3 CONFIRMED IDENTICAL (no change, re-verified this session): 50B placement hash
     `*(int*)(self+0x454) = (([self+0x18]*7 + 0x7c00 + [self+0x20]*0xd + [self+0x1c]*0xb) mod 30)`
     @0x140394e10-0x140394e41; zero indirect calls, zero callees. Agrees with SYMBOLS-B line 211
     and J 15:05 finding 2. Neither slot1 (setter) nor slot3 (hash) calls rebuild_and_collect.
  3. RINGS A/B GROW WRITER FOUND — B 15:32 "unresolved" was a byte-pattern miss (B next step 1
     SOLVED; J 14:49 finding 1 stands): `vehicle_body_subobj_build_rings` @0x140489520
     (11,806 B) has exactly ONE binary-wide caller (`vehicle_body_ctor_step` @0x1404aaa00
     @0x1404aac40; rcx=lea [rdi+0x738] @0x1404aac32; builder homes r15=rcx @0x140489593).
     Ring A (tick+0x110 = body+0x848): append1 `lea r14,[r15+0x848]` @0x140489a39 — alloc 0x128
     via 0x14095ca68, init via 0x140492810 @0x140489a54, grow `call 0x1408e2260` (resize8,
     newcap=max(2cap,0x20) cmovb @0x140489a7a) @0x140489a80, div-append @0x140489a9d, store
     `[rax+rdx*8]=elem` @0x140489aa3; append2 `lea rsi,[r15+0x848]` @0x14048bfeb — same shape
     (grow @0x14048c02d, div @0x14048c047, store @0x14048c04d). Ring B (tick+0x98 = body+0x830):
     `lea r13,[r15+0x830]` @0x14048ab51 — alloc 0xb8, fields zeroed +0x00..0x58, 4x 12B subobj
     ctors 0x140175500 @elem+0x70 @0x14048abc0, grow resize8 @0x14048ac11, div-append
     @0x14048ac2e, store @0x14048ac35; then the source ring is popped (count-- @0x14048ac4c,
     shrink resize24 @0x14048ac7e when count<cap/2 && cap>0x20 — standard rules). B's LEA census
     searched only `48 8D ?? 30/48 08` (REX.W forms) — it misses `4D 8D AD 30 08 00 00`
     (lea r13,[r15+0x830]) and `4C 8D 36` (lea r14,[r15+0x848]). Head evidence: ctor
     `vehicle_body_tick_state_ctor` @0x14049aa70 zeroes ring B {buf@+0x98, cap+head@+0xa0}
     @0x14049aac3/ca and ring A {buf@+0x110, cap+head@+0x118} @0x14049ab17/1e (qword r14=0
     stores, header {buf,cap+head,count}); builder header-store grep for
     [r15+0x838/83c/840/848/850/854/858] returned ZERO stores (heads only loaded:
     @0x140489a93 [r14+0xc], @0x14048ac24 [r13+0xc]). Reset pair re-confirmed: clear
     @0x1404bca00 zeroes both headers head=0; reset @0x14048ce90 frees ONLY the +0xab8 output
     array and never touches Ring A/B headers. CONSEQUENCE: Ring A/B caps are 0-or-pow2>=32
     and heads==0 at construction and under every observed mutation — masking
     (slot&(cap-1)) with the head term retained is valid in `vehicle_body_water_terrain_tick`
     (B 15:01 next step 3 closed from the J side; B's 15:32 "masking still needs construction
     evidence" is superseded). Whole-binary census context: 74 lea/mov +0x830/+0x848 hits in
     vehicle range — only the three builder leas above are appends; the rest are tick reads,
     reset/clear leas (@0x14048280c/81c, @0x1404bcb00/2d), ctor lea pairs @0x14049ae19/33,
     and rbp-stack locals (scan_lea.txt).
  4. REBUILD DISPATCH SLOT STILL NOT FOUND (B next step 2, strengthened negative): binary-wide
     objdump grep for `140394840` returns exactly ONE line — its own entry label
     (`140394840: rex push rbx` @line 920029). No direct `call`, no jmp-tail anywhere in .text;
     pefile micro vtable slots contain no 0x140394840; the virtual_960 slice
     (`obj_140394840_method...txt`) contains zero `call 0x140394840`. Combined with B's Ghidra
     xref census (2 DATA qwords: 0x140b90de8 vtable-tail overlap + 0x140d3659c reloc),
     rebuild_and_collect is reachable only via a computed vtable I did not locate, or is dead
     code in this build. Do NOT treat it as per-tick. This closes B's "dispatcher hunt" from the
     ring side as far as static analysis can: slots 0-8 of the micro vtable are
     dtor/setter/alloc-array/hash/min-clamp/const-true/type-id/this/null; rebuild is absent.
  5. SYMBOLS-J CORRECTIONS APPENDED (last-wins): slot_1_set_definition CORRECTION line
     (finding 1, with full pefile slot array), vehicle_body_subobj_build_rings (new, finding 3
     evidence), vehicle_body_tick_state_ctor (adopt B 15:32 name + J head-zeroing evidence),
     c_vehicle_logic_slot_rebuild_and_collect re-confirmation (finding 4 census). TYPES-J.h
     unchanged (pw_j_vehicle_body_tick_subobj from 14:49 already records the +0x830/+0x848
     ring headers; no new struct evidence this session).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) Rings A/B masking is now SAFE
    (finding 3: pow2 caps, head==0 by construction) — B's DIV-hoist/mask proposal for
    `vehicle_body_water_terrain_tick` can proceed with masking; keep the (head+i) term and a
    count==0 guard (tick gates counts @0x14048dda3/@0x14048e129). (b) Rebuild alloc churn
    remains a load-time candidate only; with no located dispatcher it should not be quoted as
    per-tick until a dynamic count (B lane) proves otherwise. (c) SYMBOLS-B slot1 corrections
    (finding 1) are adjudication items for B/human — J cannot edit B's file.
  - Sizing unchanged: modular probes load-time; definition-ring masking stands.

- Exact next step (J lane): FOCUS core remains closed; B 15:32 next steps (1)-(2) are answered
  (findings 3-4). Remaining items are cross-lane/human only: (1) dynamic dispatch counts (B
  lane, Wine) if rebuild frequency ever gates a proposal; (2) human/adjudicator: settle ~30 J
  rows in CONFLICTS.md plus the SYMBOLS-B slot1 corrections in finding 1. No further J sessions
  needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1507/ (slice.py, scan_lea.py/txt,
  obj_140489520/14049aa70/1404605a0/140394840/140327de0/1404616e0/14049a390/140482710.txt,
  symbols_append.txt).
  Symbols: symbols/SYMBOLS-J.txt (+4 lines: 1 CORRECTION + 3 new/re-confirmed);
  types: types/TYPES-J.h (unchanged).


## 2026-12-09 15:09 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:07 entry; FOCUS core
  closed there), PROGRESS-B.md tail incl. new 15:32 + 15:44 entries (B re-opened two items
  J had closed: (a) Rings A/B grow writer called "still unresolved" via LEA byte-pattern
  census, (b) microprocessor slot1 = 0x140324d70 matrix helper / slot0 = 0x14046a110 inside
  giant, and rebuild dispatcher hunt), SYMBOLS-J (263 lines), TYPES-J.h (565 lines),
  REJECTED.txt (only B/K lines; no J rejection). No REA/Ghidra (light worker). Method:
  pefile qword read of microprocessor vtable @0x140b90a28 + COL-ptr @VT-8, objdump slices
  grouped by scratch/afl.json over session_20261209_0008/objdump_all.txt (no fresh `aaa`),
  targeted greps/windows for the builder appends, B's three LEA hits, and rebuild refs.
  New scratch: worker-J/scratch/session_20261209_1508/. Targets per B 15:32/15:44 next
  steps (1)-(2): BOTH answered from the J side — (1) is already solved (J 14:49, finding 2),
  (2) strengthened negative (finding 3), plus a correction to an earlier J line (finding 1).

- Concrete findings:
  1. CORRECTION — microprocessor slot1 (+0x8) is the 5B owner-setter 0x140327dd0, NOT the
     0x140324d70 matrix helper (J 15:05 finding 1 was wrong; B 15:32/15:44 carried the same
     wrong slot). Fresh pefile read @0x140b90a28 (COL-ptr qword @VT-8 = 0x140bcd928):
     slot0 0x1404616a0, slot1 0x140327dd0 (`mov [rcx+0x58],rdx; ret` @0x140327dd0-d4),
     slot2 0x140327f60, slot3(+0x18) 0x140394e10 (50B placement hash), slot4 0x140328030
     (`min(0x32,edx)->[rcx+8]`), slot5 0x1401413b0 (`mov al,1; ret`), slot6 0x1403823e0
     (0x25 const), slot7 0x1400cb690, slot8+ 0x14008fcf0. The 0x140324d70 body itself is
     correctly described by both lanes (identity defaults, dir-code switch, calls
     0x1402fa430 + 0x14017a9a0) — it is simply NOT in micro slots 0-8; its 10 direct callers
     @0x1404271a9/20f/220, @0x140428e80/eed/efd, @0x140433b8f/bed/c7a/d7c are inside other
     components' slot-3-shaped bodies. Factory slice corroborates the setter reading:
     @0x1404610b0 `call [rax+0x8]` with rdx=def runs immediately before slot3
     `call [rax+0x18]` @0x1404610b9 and `call 0x140327de0` @0x1404610bf. SYMBOLS-J +
     correction lines appended; advise B/human to fix SYMBOLS-B slot1 lines similarly
     (J cannot edit B's file). Slots 0/4/5 bodies sliced this session: slot0 0x1404616a0 is
     the 52B scalar-deleting dtor (calls destroy 0x1404616e0, sized-free 0x458), slot4/slot5
     above — none calls rebuild (finding 3).
  2. RINGS A/B GROW WRITER RE-CONFIRMED — B 15:32/15:44 "unresolved" was a byte-pattern miss
     (J 14:49 finding 1 stands verbatim). `vehicle_body_subobj_build_rings` @0x140489520 has
     exactly ONE direct caller binary-wide (`vehicle_body_ctor_step` @0x1404aaa00
     @0x1404aac40; rcx=lea [rdi+0x738] @0x1404aac32, r9=lea [rdi+0x3a8] @0x1404aac39;
     builder homes r15=rcx @0x140489593). tick+0x98 = body+0x830 (Ring B), tick+0x110 =
     body+0x848 (Ring A). Ring A append1: `lea r14,[r15+0x848]` @0x140489a39 — alloc 0x128
     via 0x14095ca68, init via 0x140492810 @0x140489a54, grow `call 0x1408e2260` (resize8,
     newcap=max(2cap,0x20) cmovb @0x140489a7a) @0x140489a80, div-append @0x140489a9d, store
     `[rax+rdx*8]=elem` @0x140489aa3. Append2: `lea rsi,[r15+0x848]` @0x14048bfeb — same
     shape (grow @0x14048c02d, div @0x14048c047, store @0x14048c04d). Ring B:
     `lea r13,[r15+0x830]` @0x14048ab51 — alloc 0xb8, fields zeroed +0x00..0x58, 4x 12B
     subobj ctors 0x140175500 @elem+0x70 @0x14048abc0, grow resize8 @0x14048ac11, div-append
     @0x14048ac2e, store @0x14048ac35; then the source ring is popped (count-- @0x14048ac4c,
     shrink resize24 @0x14048ac7e when count<cap/2 && cap>0x20 — standard rules). B's LEA
     census searched only `48 8D ?? 30/48 08` (REX.W forms) — it misses `4D 8D AD 30 08 00 00`
     (lea r13,[r15+0x830]) and `4C 8D 36` (lea r14,[r15+0x848]). Head evidence: ctor
     `vehicle_body_tick_state_ctor` @0x14049aa70 zeroes ring B {buf@+0x98, cap+head@+0xa0}
     @0x14049aac3/ca and ring A {buf@+0x110, cap+head@+0x118} @0x14049ab17/1e (qword r14=0
     stores, header {buf,cap+head,count}); builder header-store grep for
     [r15+0x838/83c/840/848/850/854/858] returned ZERO stores (heads only loaded:
     @0x140489a93 [r14+0xc], @0x14048ac24 [r13+0xc]). Reset pair re-confirmed: clear
     @0x1404bca00 zeroes both headers head=0; reset @0x14048ce90 frees ONLY the +0xab8 output
     array and never touches Ring A/B headers. CONSEQUENCE: Ring A/B caps are 0-or-pow2>=32
     and heads==0 at construction and under every observed mutation — masking
     (slot&(cap-1)) with the head term retained is valid in `vehicle_body_water_terrain_tick`
     (B 15:01 next step 3 closed from the J side; B 15:32/15:44 "masking still needs
     construction evidence" is superseded). B's three remaining LEA hits triaged as NOT
     rings: @0x14036b9f8 (lea rcx,[rdi+0x830] feeds pw_str_reserve 0x14017ca10 — a storm_str16
     buf at +0x830 of a different object), @0x140438283 (lea rax,[rsi+0x848] is a stack arg
     to XML helper 0x1409059d0 alongside +0x828/+0x868 siblings — struct fields, not a ring),
     @0x14043a574 (lea rbx,[rdi+0x848] then movss float3 stores to [rbx+0/+4/+8] — a vec3
     field, not a ring header).
  3. REBUILD DISPATCHER STILL NOT FOUND (B next step 2, strengthened negative): binary-wide
     objdump grep for `140394840` returns exactly ONE line — its own entry label
     (`140394840: rex push rbx`). No direct `call`, no jmp-tail anywhere in .text; pefile
     micro vtable slots contain no 0x140394840; the builder 0x140394f90 has exactly one
     direct caller @0x140394850 (inside rebuild head). Slots 0/4/5 bodies (finding 1) contain
     no call to rebuild; slot0's destroy callee 0x1404616e0 calls only sized-free clears.
     Combined with B's Ghidra xref census (2 DATA qwords: 0x140b90de8 vtable-tail overlap +
     0x140d3659c reloc), rebuild_and_collect is reachable only via a computed vtable not
     located, or is dead code in this build. Do NOT treat it as per-tick. This closes B's
     "dispatcher hunt" from the J side as far as static analysis can: micro slots 0-8 are
     dtor/setter/alloc-array/hash/min-clamp/const-true/type-id/this/null; rebuild is absent.
  4. SYMBOLS-J CORRECTIONS APPENDED (last-wins): slot_1_set_definition re-confirmation with
     full pefile slot array (finding 1), component_slot_matrix_build_from_entry prefix
     correction (finding 1), vehicle_body_subobj_build_rings re-confirmation (finding 2),
     c_vehicle_logic_slot_rebuild_and_collect re-confirmation (finding 3). TYPES-J.h
     unchanged (pw_j_vehicle_body_tick_subobj from 14:49 already records the +0x830/+0x848
     ring headers; no new struct evidence this session).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) Rings A/B masking is now SAFE
    (finding 2: pow2 caps, head==0 by construction) — B's DIV-hoist/mask proposal for
    `vehicle_body_water_terrain_tick` can proceed with masking; keep the (head+i) term and a
    count==0 guard (tick gates counts @0x14048dda3/@0x14048e129). (b) Rebuild alloc churn
    remains a load-time candidate only; with no located dispatcher it should not be quoted as
    per-tick until a dynamic count (B lane) proves otherwise. (c) SYMBOLS-B slot1 corrections
    (finding 1) are adjudication items for B/human — J cannot edit B's file.
  - Sizing unchanged: modular probes load-time; definition-ring masking stands.

- Exact next step (J lane): FOCUS core remains closed; B 15:32/15:44 next steps (1)-(2) are
  answered (findings 2-3). Remaining items are cross-lane/human only: (1) dynamic dispatch
  counts (B lane, Wine) if rebuild frequency ever gates a proposal; (2) human/adjudicator:
  settle ~30 J rows in CONFLICTS.md plus the SYMBOLS-B slot1 corrections in finding 1.
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1508/ (pefile_micro_vtable.txt,
  win_ringA_append1/2.txt, win_ringB_append.txt, win_14036b9f8_str16_notring.txt,
  win_140438283_xmlarg_notring.txt, win_14043a574_float3_notring.txt,
  obj_slot5_1401413b0.txt, obj_slot4_140328030.txt).
  Symbols: symbols/SYMBOLS-J.txt (+4 lines: 2 corrections + 2 re-confirmations);
  types: types/TYPES-J.h (unchanged).

## 2026-12-09 15:11 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:09 entry; FOCUS core
  closed there), PROGRESS-B.md tail incl. 15:32 + 15:44 entries (B re-opened two items J
  had closed: (a) Rings A/B grow writer "still unresolved / capacity unproven" via
  REX.W-only LEA byte census, (b) microprocessor slot1 = 0x140324d70 matrix helper /
  slot0 = 0x14046a110 "inside giant" / slot5 = 0x1401134b0 / slot6 = 0x14060cb90),
  SYMBOLS-J (267 lines), TYPES-J.h (565 lines), REJECTED.txt (only B/K lines; no J
  rejection). No REA/Ghidra (light worker). Method: fresh pefile qword read of the
  microprocessor vtable @0x140b90a28 + COL walk, whole-file qword census for B's four
  claimed slot values, objdump_all instruction-start checks, and direct objdump windows
  for the three Ring A/B append sites + factory slot1 call. New scratch:
  scratch/session_20261209_1511/ (pefile_micro_reverify.txt,
  ringAB_and_factory_windows.txt). Targets: adjudicate the J-vs-B contradictions from raw
  bytes. BOTH resolved in J's favour; B's slot values are impossible in this build.

- Concrete findings:
  1. MICROPROCESSOR SLOT1 VERDICT — J CORRECT, B's slot array IMPOSSIBLE (5th independent
     pefile read this session): vtable @0x140b90a28 (COL-ptr @VT-8 = 0x140bcd928 ->
     COL {sig=1, pTD RVA 0xccf708 -> ".?AUc_scene_vehicle_component_microprocessor@@"},
     pefile_get_offset_from_rva): slot0 0x1404616a0, slot1(+0x8) 0x140327dd0 (5B
     `mov [rcx+0x58],rdx; ret`), slot2 0x140327f60, slot3 0x140394e10 (50B hash), slot4
     0x140328030, slot5 0x1401413b0 (`mov al,1; ret`), slot6 0x1403823e0 (`mov eax,0x25;
     ret`), slot7 0x1400cb690, slot8+ 0x14008fcf0. B's competing values (SYMBOLS-B lines
     206/219/223: slot0=0x14046a110, slot1=0x140324d70, slot5=0x1401134b0, slot6=0x14060cb90)
     each have ZERO qword hits in the entire file — no vtable in this build contains any
     of them, so they cannot be slots of any vtable here. Three are not even instruction
     starts: 0x14046a110 follows `call 0x14017b4a0` @0x14046a10e (mid-instruction bytes),
     0x1401134b0 is mid-instruction after `movaps xmm1,xmm4` @0x1401134af, 0x14060cb90 is
     mid-instruction after `mov BYTE [rsi+0x104],1` @0x14060cb8f. 0x140324d70 IS a real
     function (`mov [rsp+8],rbx` prologue, 465B matrix builder) but with zero qword hits
     it is reached only by its 10 direct calls (@0x1404271a9/20f/220, @0x140428e80/eed/efd,
     @0x140433b8f/bed/c7a/d7c in other components' slot-3-shaped bodies) — never a vtable
     slot. B's later line 242 substitutes slot5 body 0x1401130e0 / slot6 body 0x14060cae0
     (both real instruction starts, neither a vtable qword either). Factory slice
     corroborates J: `call [rax+0x8]` @0x1404610b0 with rdx=rsi (def) immediately before
     slot3 `call [rax+0x18]` @0x1404610b9 and `call 0x140327de0`; slot1=owner-setter.
     J self-correction: SYMBOLS-J line 255 (15:05) and the parenthetical on line 259
     still carry the wrong "slot1=0x140324d70" clause; superseded by lines 260/264 and
     this session's appended re-confirmations (last-wins). B lines 206/212/219/222/223
     carry the same wrong assignment and should be corrected by B/human (J cannot edit
     B's file). Consequence: every B argument premised on "microprocessor slot1 is the
     matrix builder" (15:32 findings 1-2, 15:44 findings 1-2/5) is void; the matrix
     builder body description itself (both lanes agree) stands as a direct-call helper.
  2. RINGS A/B GROW WRITER RE-CONFIRMED FROM RAW OBJDUMP — B's negative was a byte-pattern
     miss (J 14:49 finding 1 stands verbatim): direct windows in objdump_all.txt
     (scratch/session_20261209_1511/ringAB_and_factory_windows.txt): Ring A
     `lea r14,[r15+0x848]` @0x140489a39 — alloc 0x128 via 0x14095ca68, init
     vehicle_body_ringA_elem_init128 @0x140492810 @0x140489a54, `cmp ecx,[r14+0x10]` /
     `cmp r8d,[r14+0x8]` grow-if-full, `lea edx,[r8+r8]` + `cmp edx,0x20` +
     `cmovb edx,eax` @0x140489a6e-7a (newcap=max(2cap,0x20)), `call 0x1408e2260` (resize8)
     @0x140489a80. Append2 `lea rsi,[r15+0x848]` @0x14048bfeb — same shape (grow
     @0x14048c02d). Ring B `lea r13,[r15+0x830]` @0x14048ab51 — alloc 0xb8, fields zeroed
     +0x00..0x58, grow resize8 @0x14048ac11. B's censuses searched only REX.W LEA encodings
     (`48 8D ?? 30/48 08`) which miss `4D 8D AD 30 08 00 00` (lea r13,[r15+0x830]) and
     `4C 8D 36` (lea r14,[r15+0x848]). Heads: ctor 0x14049aa70 zeroes both headers
     (qword cap+head = 0); builder stores no header field nonzero (heads only loaded).
     Caps are therefore 0-or-pow2>=32, masking with the head term retained is valid in
     vehicle_body_water_terrain_tick (B 15:01 step 3 closed from the J side; B 15:32/15:44
     "capacity still unproven" superseded). B's three remaining LEA hits re-triaged NOT
     rings (J 15:07/15:09 stand): @0x14036b9f8 feeds pw_str_reserve (str16 buf),
     @0x140438283 is an XML stack-arg lea, @0x14043a574 is a float3 field lea.
  3. REBUILD DISPATCHER STILL NOT FOUND (unchanged, both lanes agree): objdump grep for
     140394840 = only its own entry label; zero qword hits as a vtable slot anywhere;
     builder 0x140394f90 sole caller is rebuild head @0x140394850. With finding 1,
     microprocessor slots 0-6 contain no rebuild pointer (real slot array above). Do NOT
     treat rebuild_and_collect as per-tick until a dynamic count (B lane) proves otherwise.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) Rings A/B masking is SAFE
    (finding 2) — B's DIV-hoist/mask for vehicle_body_water_terrain_tick can proceed;
    keep (head+i) term + count==0 guard (gates @0x14048dda3/@0x14048e129). (b) Correct
    SYMBOLS-B lines 206/212/219/222/223/242 slot assignments to the pefile array in
    finding 1 (adjudication item; J lines appended this session are the evidence record).
    (c) Rebuild alloc churn remains a load-time candidate only; no located dispatcher.

- Exact next step (J lane): FOCUS core remains closed; B 15:32/15:44 items (1)-(2) are
  now adjudicated with file-wide evidence (findings 1-3): micro slot1 = 0x140327dd0
  setter, Rings A/B grow via builder 0x140489520 resize8 pow2. Remaining items are
  cross-lane/human only: (1) dynamic dispatch counts (B lane, Wine) if rebuild frequency
  ever gates a proposal; (2) human/adjudicator: settle ~30 J rows in CONFLICTS.md plus
  the SYMBOLS-B slot corrections in finding 1. No further J sessions needed unless new
  B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1511/ (pefile_micro_reverify.txt,
  ringAB_and_factory_windows.txt).
  Symbols: symbols/SYMBOLS-J.txt (+3 lines: slot1 re-confirmation, matrix-helper
  re-confirmation, Rings A/B builder re-confirmation); types: types/TYPES-J.h (unchanged).

## 2026-12-09 15:12 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:11 entry; FOCUS core
  closed there), PROGRESS-B.md tail incl. the parallel 16:25 entry (B independently FOUND the
  Ring A/B grower `vehicle_body_rings_grow_and_populate` @0x140489520, classified micro slots
  0/2/4/6, and closed mask-vs-wrap as pow2 — all convergent with J 14:49/14:52/15:00), SYMBOLS-J
  (270 lines), TYPES-J.h (565 lines), REJECTED.txt (only B/E/K lines; no J rejection),
  CONFLICTS.md (rows @0x140394840 and @0x1408e2360 checked). No REA/Ghidra (light worker).
  Method: objdump slices grouped by scratch/afl.json over session_20261209_0008/objdump_all.txt
  (no fresh `aaa`), a whole-binary disp32-store census for the Ring A/B header fields, and a
  SYMBOLS-J address re-validation (validate_symbols2.py, same method as 14:44). New scratch:
  scratch/session_20261209_1512/. Targets: (a) SYMBOLS-J validation for the ~84 lines added
  since 14:44 (14:35 next step 4 was re-opened implicitly by those additions), (b) B 16:25 next
  steps (1)-(2): verify the remaining Ring B grow site in the builder (its sample truncated at
  the zero-init loop) and check for any non-grow A/B cap writer; name the rings-populate parent
  chain `0x1404be600` (sole caller of `vehicle_body_ctor_step` @0x1404aaa00 per B). ALL SOLVED.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE (target a): 268 data lines; 264 land exactly on afl.json
     function entries (address+size verified), the 4 exceptions are the same previously
     prologue-verified gap functions (editor_preview twins @0x1408834f0/0x140883630, lines 128-129;
     shape_template_table_init @0x140083ef0, lines 149/151 — duplicate, both agree, last-wins
     harmless). No line is at a wrong address or mid-function; REJECTED.txt has no J line.
     33 duplicate addresses are all intentional last-wins correction/reinforcement lines (worst:
     @0x140327dd0 x5, @0x140489520 x4, @0x140394840 x3 with the 15:05 virtual_960 line superseded),
     every duplicate group agrees on a single final name. No symboling fixes needed.
  2. RING B GROW SITE VERIFIED (B 16:25 next step 1): in builder @0x140489520 the Ring B append
     @0x14048ac11 is byte-identical shape to both Ring A sites: count/cap loaded from [r13+0x10]/
     [r13+0x8] @0x14048abf2-f6 (r13 = lea [r15+0x830] @0x14048ab51), grow-if-full with
     `lea edx,[r8+r8]; cmp edx,0x20; cmovb edx,0x20` @0x14048abff-0c0b, `call 0x1408e2260`
     @0x14048ac11, then count++ store [r13+0x10] @0x14048ac20, head load [r13+0xc] @0x14048ac24,
     div-append @0x14048ac2e, store [rax+rdx*8] @0x14048ac35. Ring A append2 @0x14048c02d on
     rsi=[r15+0x848] shows the identical cmovb sequence @0x14048c01b-027. So all three A/B grow
     sites supply exactly max(2cap,0x20) — pow2-or-0 caps, heads only loaded (no head store in
     any of the three windows).
  3. NO NON-GROW CAP/HEAD WRITER FOR RINGS A/B (B 16:25 next step 1, second half): whole-binary
     census of every dword/qword STORE to [reg+0x838/+0x83c/+0x850/+0x854] (44 hits,
     scratch/session_20261209_1512/capw.txt): all are unrelated structs ([r14+0x838]/[rbx+0x850]
     float/pointer fields, [rbp+0x838] stack locals) or the definition-ctor fields at
     @0x140317b8c/0x1403186fb (rdi=definition, different object). Zero stores to the body+0x830/
     0x848-relative header fields exist anywhere. Inside the builder slice itself, header-field
     accesses are loads only (e.g. div by [r15+0x850] @0x1404895bb, head loads [r15+0x854]); the
     only header stores in the whole lifecycle remain ctor zeroing (cap+head qword=0) and the
     clear helper zeroing — both already recorded. CONCLUSION (concurs with B 16:25): Ring A/B
     caps are pow2-or-0 under EVERY observed mutation and heads==0; masking is safe in
     `vehicle_body_water_terrain_tick` with the (head+i) term retained and a count==0 guard.
     B's "verify before patching" precondition is now discharged from both lanes.
  4. RINGS-POPULATE PARENT CHAIN NAMED (B 16:25 next step 2): `vehicle_body_ctor_step`
     @0x1404aaa00 (sole caller of the builder) is called from exactly one site,
     `call 0x1404aaa00` @0x1404bebc4 inside `vehicle_body_load_populate` @0x1404be600 (2648 B).
     The populate function's sole direct caller is `call 0x1404be600` @0x140549482, which lives
     in `c_vehicle_local_thread_task_load::virtual_8` @0x1405493f0 (156 B, afl-verified entry;
     window: marshals [r10+0xb8..0xf0] fields + [rcx+0x110]/[rcx+0xd8]/[rcx+0xc8] leas into a
     0x78-byte frame, then calls populate, then ret @0x14054948b). So the Ring A/B populate runs
     inside a vehicle-load thread task's virtual_8 — load-time, not per-tick. Inside populate,
     the builder call sits late (@0x1404bebc4, insn 379 of 2648) after definition loads
     (0x1404714b0 by-file builder @0x1404be7c0) and string/blob setup (0x14017b550/0x14017ca10/
     0x1408d4cd0 calls) — consistent with per-vehicle-load construction, once per vehicle.
  5. CONFLICTS.md spot-check: @0x140394840 row (B rebuild_and_collect vs E dispatch_placed_records
     vs J older virtual_960) — J's last two lines already adopt B's name
     (c_vehicle_logic_slot_rebuild_and_collect), so the row should resolve adopt-J/B; @0x1408e2360
     row (C ring_grow_48byte_entries vs J slot_array_resize_72) — J's 14:44 correction line carries
     the `lea [rsi+rsi*8]`+`shl 3` evidence; no new J evidence this session, no change proposed.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. B's Ring A/B masking proposal (16:25) is now fully substantiated from the J side:
    all three grow sites supply max(2cap,0x20) exclusively (finding 2), no other cap/head writer
    exists (finding 3), and the populate path is load-time (finding 4), so the mask win at the
    11 tick DIV sites is a per-tick saving on a load-time-built structure — no frequency caveat
    beyond the existing count==0 guard. Record builders / cursor family unchanged.
  - SYMBOLS-J needs no corrections (finding 1); the 33 duplicate groups are intentional
    last-wins history, not errors.

- Exact next step (J lane): FOCUS core remains closed; B 16:25 next steps (1)-(2) are now
  answered from the J side (findings 2-4 concur with B). Remaining items are cross-lane/human
  only: (1) dynamic dispatch counts (B lane, Wine) if rebuild_and_collect frequency ever gates
  a proposal; (2) human/adjudicator: settle ~30 J rows in CONFLICTS.md (14:44 list stands, plus
  the @0x140394840 adopt-J/B row in finding 5). No further J sessions needed unless new B-lane
  ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1512/ (validate_symbols2.py, slice.py,
  obj_1404be600/140489520/14049aa70/1404bca00/14048ce90.txt, capw.txt, win around
  @0x140549482 in entry text).
  Symbols: symbols/SYMBOLS-J.txt (unchanged — validation found nothing to fix);
  types: types/TYPES-J.h (unchanged).

## 2026-12-09 15:14 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:12 entry; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail incl. the
  parallel 15:11 entry (B: Ring B grow verified, populate chain named to the virtual
  forwarder @0x1405493f0, vtable slot @0x140b0e638, COL qword at 0x140b0e768 unread;
  B next steps (1) decode that owner TD, (2) rebuild dispatcher crawl of slot bodies),
  SYMBOLS-J (270 lines), TYPES-J.h (565 lines), REJECTED.txt (only B/E/K lines; no J
  rejection). No REA/Ghidra (light worker). Method: pefile qword/COL walks + file-wide
  qword censuses (scratch/session_20261209_1514/pefile_checks.py) and an objdump_all
  indirect-call census for [+0x3c0] (census_plus0x3c0.txt). Targets per B 15:11 next
  steps (1)-(2): BOTH SOLVED. (1) corrects B's COL address (finding 1); (2) locates the
  dispatcher B had declared unlocated and corrects the "dead code" framing (finding 2).

- Concrete findings:
  1. LOAD-TASK OWNER TD RESOLVED (B 15:11 next step 1): `c_vehicle_local_thread_task_load`
     vtable @0x140b0e630 (COL-ptr @VT-8 = 0x140b0e628 -> COL 0x140be8220 -> TD
     ".?AUc_vehicle_local_thread_task_load@@" @0x140ce1ab0, self-RVA match). Slots:
     slot0 0x140549490 (scalar-deleting dtor: 0x1408bc6e0(this+0x110) @0x1405494b2,
     frees [this+0xd8]/[this+0xc8] if counts nonzero, 0x14017cf50 mm_thread_task dtor
     body @0x14054950a, sized-free 0x128 if flag&1 @0x140549515-1d -> object size 0x128),
     slot1(+0x8) 0x1405493f0 (the 156B forwarder into vehicle_world_finalize_and_populate_bodies
     @0x140549482; exactly one qword hit file-wide). CORRECTION to B 15:11: the "COL qword
     at vtable-8 0x140b0e768" is 0x14008fcf0, the shared return-null stub tail (6,386 qword
     hits binary-wide, this census) — not a COL. The real COL-ptr sits at VT-8 = 0x140b0e628,
     immediately before slot0. DISPATCH CLASSIFICATION: a 2-slot mm_thread_task (dtor+run)
     load task — load-shaped virtual dispatch, not a per-tick path; Rings A/B populate
     therefore runs on vehicle load (once per body), as J 15:12 finding 4 concluded.
  2. REBUILD DISPATCHER FOUND — slot120 (+0x3c0), creation/editor-dispatched (B 15:11 next
     step 2 SOLVED; supersedes J 15:07/15:09/15:11 "dead/unlocated" framing): file-wide qword
     census for 0x140394840 = exactly ONE hit, at 0x140b90de8 = microprocessor vtable
     @0x140b90a28 slot120 (+0x3c0). B's crawl covered slots 0-6 only; slot120 was never
     examined. Micro tail (pefile): slot118 0x14032d290, 119 0x14032d2a0, 120 THIS,
     121 0x140395650 (tree root), 122 0x14032d300 (base logic walk, finding 3),
     123 0x14008fce0, 124 0x14032d490, 125 0x14032d140, 126 0x14032d190,
     127 0x14008fce0, 128 0x14032d2c0, 129 0x14032d2d0.
     Dispatch census: 9 binary-wide `call [reg+0x3c0]` sites. Seven are the identical
     creation-time shape — get via [X+0x38], then [rax+0x3c0], then get again and
     [rax+0x3f8] (slot127): factory @0x1404610f4 (in vehicle_component_create_from_definition,
     immediately after the slot1-setter/slot3 sequence) + six editor sites
     @0x1407f8e4c/0x1407f9425/0x1407fb730/0x14080adaa/0x14080c72c/0x14080d6e4 (each preceded
     by 0x140391530(micro+0x148-root build) + 0x140394eb0 calls — editor rebuild path).
     The eighth site @0x14032d62a is inside base body 0x14032d590 (slot120 override in
     extended_base/fire/basic_dynamic/lua_base vtables; qword census 4 hits): after a
     "custom_name" string lookup (tag @0x140b694b0 via 0x1408f7410 @0x14032d5f9), gated on
     [rsi+0x24]==0, it calls [this+0x3c0](this) then [this+0x3f8](this) — self-dispatch of
     the derived slot120 from a shared base body. The ninth site @0x1405b239e passes
     edx=esi/r8=&str16 (args present — NOT the no-arg rebuild shape; likely a different
     class's slot120; recorded, not claimed as microprocessor rebuild).
     CONCLUSION: rebuild_and_collect is reachable ONLY through slot120 creation/editor
     dispatch (plus the base-body self-dispatch in 4 derived classes). It is neither dead
     code nor evidence of a per-tick slot1 walk. Per-rebuild heap-alloc churn (B's note)
     therefore sizes against vehicle-creation/editor-rebuild counts, not steady-state
     frames — unless a dynamic count (B lane) proves slot120 fires per tick elsewhere.
  3. SLOT122 (base logic walk) CENSUS: qword census for 0x14032d300 = 62 hits; 58 resolve
     to slot122 (+0x3d0) of named component vtables (incl. microprocessor @0x140b90df8) —
     the shared base body in all core component classes (J 15:03 finding 4 stands). 4 hits
     (@0x140af47d0/8660/e5c0/eeb8) did not resolve by walk-up and are NOT claimed. Dispatch
     frequency of slot122 remains a dynamic-count question (B lane); statically it is the
     per-component logic-slot walk over the +0xb8 flat ring, now confirmed as slot122 of
     every core vtable rather than a microprocessor-specific path.
  4. NO NEW RING INVARIANT: this session's findings concern dispatch/class identity only.
     The ring-layout/head/cap conclusions (definition rings head==0/pow2; generic pop/prepend
     nonzero-head; Rings A/B pow2/head==0) are unchanged. Slot120/122 bodies were not
     re-sliced for ring writes this session (out of scope) — no masking/wrap claim is made
     for slot120/122 internals beyond the previously verified rebuild/slot1 bodies.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) rebuild_and_collect alloc churn
    is creation/editor-time (finding 2: slot120 in factory + editor rebuild paths), so it
    should be sized against vehicle-load counts, not quoted as a per-tick cost — supersedes
    J 15:07/15:09/15:11 "no located dispatcher / load-time candidate only" wording and B's
    15:44/16:25 "dispatcher unlocated" item. (b) B's COL-ptr address for the load task should
    be corrected to 0x140b0e628/COL 0x140be8220 (finding 1). (c) Dynamic dispatch counts
    (slot120/slot122 calls/sec, water-tick A/B counts) remain B-lane Wine work if any of
    these ever gates a proposal.
  - Sizing unchanged: modular probes load-time; definition-ring masking (pow2, head==0) and
    wrap-once guidance stand; Rings A/B masking safe (B 15:11/J 15:12 concur).

- Exact next step (J lane): FOCUS core remains closed; B 15:11 next steps (1)-(2) are now
  answered from the J side (findings 1-2). Remaining items are cross-lane/human only:
  (1) dynamic dispatch counts (B lane, Wine) if slot120/slot122 frequency ever gates a
  proposal; (2) human/adjudicator: settle ~30 J rows in CONFLICTS.md plus the SYMBOLS-B
  slot/COL corrections in findings 1-2. No further J sessions needed unless new B-lane
  ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1514/ (pefile_checks.py,
  census_plus0x3c0.txt, slice.py).
  Symbols: symbols/SYMBOLS-J.txt (+5 lines: load-task virtual_1 + virtual_0, rebuild slot120
  re-confirmation with census, base slot120 entry, slot122 re-confirmation);
  types: types/TYPES-J.h (unchanged).

## 2026-12-09 15:16 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:14 entry; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail (15:11 entry:
  Ring B grow verified, populate chain to virtual forwarder @0x1405493f0; B next steps were
  (1) decode owner TD of vtable @0x140b0e638, (2) rebuild dispatcher crawl — both answered
  J 15:14), SYMBOLS-J (275 lines before this session), REJECTED.txt (only B/E/K lines; no J
  rejection). No REA/Ghidra (light worker). Method: fresh pefile qword/COL walks + file-wide
  qword censuses (scratch/session_20261209_1516/pefile_checks.py) and objdump_all windows
  for the 9th slot120 site + factory/base pairs. Targets: the three leftovers 15:14 recorded
  as unresolved: (a) 4 slot122 qwords "did not resolve by walk-up", (b) 9th `call [reg+0x3c0]`
  site @0x1405b239e "recorded, not claimed", (c) slot127 companion stub count. ALL THREE
  RESOLVED (findings 1-3); plus a stub-attribution correction (finding 3) and a SYMBOLS-J
  re-validation (finding 4).

- Concrete findings:
  1. SLOT122 CENSUS NOW COMPLETE — 62/62 resolved (15:14 leftover (a) closed). Fresh pefile
     file-wide qword census for 0x14032d300 = 62 hits (reproduced). Every hit resolves to
     slot122 (+0x3d0) of a named `c_scene_vehicle_component_*` vtable via COL-ptr walk
     (vtstart = hit-0x3d0; COL = qword @vtstart-8; sig==1; TD name contains
     `c_scene_vehicle_component_`). The 4 hits 15:14 left unresolved are ordinary slot122
     slots whose vtables have long tails (0x3d0 to slot122 defeated the earlier walk-up):
     @0x140af47d0 = magall (vt @0x140af4400, COL 0x140bd86f0), @0x140af8660 = wheel
     (vt @0x140af8290, COL 0x140bd9aa8), @0x140afe5c0 = weapon (vt @0x140afe1f0,
     COL 0x140bc3e30), @0x140afeeb8 = flag (vt @0x140afeae8, COL 0x140be86e8). Neighbour
     slots confirm the pattern (all four show the shared tail 0x14032d490/0x14032d140/
     0x14032d190 at slots 124/125/126; slot120 differs per class: magall 0x1403e0090,
     wheel 0x1403a7010, weapon 0x1404277b0, flag 0x14008fce0 stub). The CYA "4 unresolved
     (not claimed)" wording in J 15:14 finding 3 / SYMBOLS-J line 275 is superseded:
     slot122 (+0x3d0) = `c_scene_vehicle_component_base::slot_1_update_logic_slots`
     @0x14032d300 in all 62 resolved vtables. Scratch: session_20261209_1516/pefile_checks.py.
  2. 9TH SLOT120 SITE RESOLVED — Lua pressButton dispatch, NOT microprocessor rebuild
     (15:14 leftover (b) closed). The site @0x1405b239e lives in gap Lua C-function
     `lua_press_button_component_dispatch` @0x1405b2200..0x1405b2418 (NOT in afl.json;
     entry after int3 pad @0x1405b21f3-1ff; prologue @0x1405b220a-215 `push rbp/rdi/r14;
     mov rbp,rsp; sub rsp,0x40; mov rbx,rcx`). Body: reads Lua args via
     0x140097910 (edx=0xfff0b9d7 = arg index -65, @0x1405b221d); switch on
     ([rax+0x8]&0xf) {2: rdi=[rax], 7: rdi=[rax]+0x28, else rdi=0} @0x1405b2222-246
     resolves a component-ish receiver pointer rdi; resolves a string arg (tag 0x13 ->
     rsi=[rax] @0x1405b22c0, else via 0x1400be590 @0x1405b22cf with null fallback
     cmove rsi,r14=0 @0x1405b22da); when the resolved object's tag is 4
     (je @0x1405b233c/2358 path) it rebuilds a heap C-string "pressButton"
     (@0x140b9ec38, verified by pefile cstr) into the stack str16 at [rbp-0x20]
     (strlen loop @0x1405b2360-369, pw_str_reserve @0x1405b2373, memcpy @0x1405b2386).
     Dispatch: `rcx=[rdi+0x8]; if rcx!=0 { rax=[rcx]; r8=&[rbp-0x20];
     edx=esi (resolved string ptr); call [rax+0x3c0] }` @0x1405b238c-39e. This is a
     DIFFERENT slot120 signature (this, string_ptr, &str16) on the object at
     [rdi+0x8] — NOT the no-arg microprocessor rebuild (contrast the paired factory
     shape @0x1404610f4: [rax+0x38] get -> [rax+0x3c0](this) with NO edx/r8 args ->
     [rax+0x38] get -> [rax+0x3f8](this), and base @0x14032d62a: [rax+0x3c0](rbx=this)
     then [rax+0x3f8](rbx)). The ninth site therefore does NOT add a per-tick rebuild
     vector; it is a Lua-script "pressButton" entry point (same Lua family as E's
     c_lua_state_get_dial_impl @0x1405b45d0, which reads arg idx 0xfff0b9d7 via the SAME
     helper 0x140097910 and calls slot92 on [rsi+8]). Receiver class of [rdi+8] not
     resolved this session (rdi itself comes from a Lua userdata tag, no vtable
     provenance in the slice) — do not claim it as a component class. Calls 0x140174d60
     after (@0x1405b23a4), frees both temps, returns 0 (xor eax @0x1405b2404).
  3. STUB-COUNT CORRECTION (15:14 leftover (c)): micro slots 123 (+0x3e8) and 127 (+0x3f8)
     hold 0x14008fce0 = `ret` (bytes c20000; in-afl size 3) — E's shared_void_noop_stub,
     6,386 file-wide qword hits (this census), NOT to be confused with its neighbour
     0x14008fcf0 = `xor eax,eax; ret` (33c0c3) = return_null_stub, 5,293 hits. Earlier J
     lines (271/273) attributed "x6386" to 0x14008fcf0; that count belongs to 0x14008fce0.
     Names unchanged (J's return_null_stub @0x14008fcf0 line 225 and E's
     shared_void_noop_stub @0x14008fce0 both stand); SYMBOLS-J appended a correction line
     for 0x14008fce0. Rebuild slot120 qword census re-confirmed: 0x140394840 = exactly 1 hit
     (@0x140b90de8, micro slot120); 0x14032d590 (base slot120 body) = exactly 4 hits
     (extended_base/fire/basic_dynamic/lua_base, as 15:14). Dispatch census stands at
     9 sites: 7 creation/editor paired (no-arg), 1 base-body self-dispatch, 1 Lua
     pressButton (finding 2, different signature).
  4. SYMBOLS-J RE-VALIDATION (same method as 14:44/15:12): 273 data lines, 269 land exactly
     on afl.json entries (addr+size verified against the `addr` field — note afl.json uses
     `addr`/`size`, not `offset`); the 4 exceptions are the same prologue-verified gap
     functions (editor_preview twins lines 128-129, shape_template_table_init lines 149/151).
     34 duplicate-address groups (>1), max 5 (@0x140327dd0 slot1-setter history) — all
     intentional last-wins corrections/reinforcements. REJECTED.txt: no J line.
  5. NO NEW RING INVARIANT: findings concern dispatch/class identity and stub census only.
     The FOCUS ring conclusions (definition rings head==0/pow2; generic pop/prepend
     nonzero-head; Rings A/B pow2/head==0; micro tree rings pow2/head==0) are unchanged.
     Slot120/122 ring writes were not re-sliced this session.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) slot122 is now FULLY censused
    (62/62 named vtables) — if slot122 frequency ever gates a proposal, the static class
    set is closed; dynamic counts remain B-lane Wine work. (b) The Lua pressButton site
    (finding 2) must NOT be counted as a microprocessor-rebuild caller in any frequency
    sizing: it carries (string,&str16) args and dispatches on a Lua-resolved [rdi+8]
    object. (c) Stub correction (finding 3) only affects prose counts in J lines 271/273.
  - Sizing unchanged: modular probes load-time; definition-ring masking (pow2, head==0),
    wrap-once guidance, and Rings A/B masking stand.

- Exact next step (J lane): FOCUS core remains closed; all three 15:14 leftovers are now
  resolved (findings 1-3). Remaining items are cross-lane/human only: (1) dynamic dispatch
  counts (B lane, Wine) if slot120/slot122 frequency ever gates a proposal; (2) receiver
  class of the Lua pressButton [rdi+8] object only if the Lua lane needs it (out of J lane);
  (3) human/adjudicator: settle ~30 J rows in CONFLICTS.md plus the SYMBOLS-B slot/COL
  corrections in J 15:14 findings 1-2. No further J sessions needed unless new B-lane ring
  evidence appears.
  Scratch: worker-J/scratch/session_20261209_1516/ (pefile_checks.py (+ inline census
  scripts in entry text), obj_1405b2200.txt, obj_1404610a0_factory.txt,
  obj_14032d5b0_base120.txt, obj_1401413b0.txt).
  Symbols: symbols/SYMBOLS-J.txt (+3 lines: shared_void_noop_stub correction/count,
  slot122 62/62 re-confirmation, lua_press_button_component_dispatch);
  types: types/TYPES-J.h (unchanged).

## 2026-12-09 15:21 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:16 entry; FOCUS core
  closed there), PROGRESS-B.md tail incl. new 15:16 entry (load-task vtable owner solved,
  rebuild_and_collect direct-census negative / indirect dispatcher "still unlocated", load
  pipeline chain to enqueue/drain/alloc; B next steps (2) crawl for a rebuild slot body and
  (3) name 0x1405490e0 / 0x140549e00 / 0x14054a120), SYMBOLS-J (278 lines), TYPES-J.h,
  REJECTED.txt (only B/E/K lines; no J rejection), recovered slices in
  scratch/session_20261209_0130/ and session_20261209_0240/ (verified: tick/factory slices
  and xref lists 372 a70 / 145 resize24 / 44 resize64 / 13 resize96 / 5 resize60 /
  404 insert — all already covered by the 23:04-15:16 entries, nothing unwritten).
  No REA/Ghidra (light worker). Method: objdump slices grouped by scratch/afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`), fresh pefile qword/COL reads and
  file-wide qword censuses. New scratch: scratch/session_20261209_1519/. Targets per B
  15:16 next steps (2)-(3) from the ring side: BOTH SOLVED; the two lanes now agree on the
  rebuild dispatcher (finding 1).

- Concrete findings:
  1. REBUILD DISPATCHER RECONCILED — slot120 (+0x3c0), both lanes agree (B 15:16 step 2
     closed): fresh pefile re-read @0x140b90a28 gives slot118 0x14032d290, 119 0x14032d2a0,
     120 0x140394840 (rebuild_and_collect), 121 0x140395650, 122 0x14032d300, 123
     0x14008fce0, 124 0x14032d490, 125 0x14032d140, 126 0x14032d190, 127 0x14008fce0, 128
     0x14032d2c0, 129 0x14032d2d0; file-wide qword census for 0x140394840 = exactly 1 hit
     (@0x140b90de8 = slot120) and for 0x14032d300 = 62 hits (slot122 census unchanged).
     B 15:16's "indirect-only / dispatcher unlocated" and zero-direct-call census are both
     correct as far as they go, but B's own xref list already contains the dispatcher: the
     single DATA qword @0x140b90de8 IS microprocessor slot120 (B's crawl covered slots 0-6
     and slot9 only). Supersedes J 15:07/15:09/15:11 "dead/unlocated" framing (already
     corrected J 15:14) and B lines 242/264 "dispatcher unlocated". Dispatch remains the
     J 15:14 census: 7 creation/editor paired [reg+0x3c0] sites + base self-dispatch
     @0x14032d62a; the Lua pressButton @0x1405b239e site is a different signature (J 15:16).
     Slot9 dispatcher @0x14038f730 independently excluded: only direct call binary-wide is
     its own recursion @0x14038f7eb, zero qword hits (agrees with B 15:16 finding 3).
  2. VEHICLE LOAD-REQUEST RING VERIFIED FROM THE RING SIDE (first J slices for B's 15:16
     pipeline; names adopted, J adds ring fields/census): the request ring is a generic
     T8 ptr ring at owner+0x320 {entries@+0x320, cap@+0x328, head@+0x32c, count@+0x330}
     (B's "+800" is decimal 0x320). `vehicle_load_request_alloc` @0x1405499b0 (636B) allocs
     the 0x98 entry with final state [entry+0x10]=1 @0x140549bbd, grows via resize8
     max(2cap,0x20) cmovb @0x140549be2 / call @0x140549be8, appends slot=((head-1)+count)%cap
     div @0x140549c02, store @0x140549c08. `network_outgoing_enqueue_vehicle_load_task`
     @0x140549660 (834B) scans the same ring (div by [rcx+0x328] @0x1405496b4), matches
     [entry+0x4]==id @0x1405496c5, requires [entry+0x10]==1 @0x1405496d0 then sets =2
     @0x1405496da, builds the 0x128 task (final vptr 0x140b0e630 @0x14054982c; load-task
     vtable re-verified: COL-ptr @0x140b0e628 = 0x140be8220 -> TD name at +0x10 =
     ".?AUc_vehicle_local_thread_task_load@@" @0x140ce1ab0), destroys the previous task
     [entry+0x18] via [rax] @0x140549933, submits via lea [rdi+0x88]/call 0x14017d580
     @0x140549939-43. Exactly 3 direct call sites (@0x1405da3d5/@0x1405dcde6/@0x14086872b);
     zero qword hits for any of the three helpers (file census). `vehicle_load_request_drain`
     @0x140868620 (338B) polls a SECOND T8 ring at app+0xce320 {entries/cap+0xce328/
     head+0xce32c/count+0xce330} (div @0x140868668), dispatches [entry+0x8]==0xc to enqueue
     @0x14086872b and ==0xd to 0x14077dc80 @0x1408686bd, pops every entry via
     slot_ptr_array_pop_destroy @0x1408d3fa0 @0x140868737. Both rings are generic pop-front
     consumers: heads advance nonzero in steady state, caps pow2-or-0 — masking without the
     head term is unsafe there, wrap-once is valid (definition-ring scoping unchanged).
  3. VEHICLE XML ENTRY HELPER NAMED (B 15:16 step 3, one of three): `vehicle_xml_entry_
     load_save` @0x1405490e0 (739B) is the per-vehicle XML <-> struct load/save helper:
     mode dword [doc+0x20]==0 loads int [struct+0xc4] via 0x1408f36c0 (tag @0x140b881f8),
     str16 [struct+0x18] via 0x1408f7410 @0x1405491cc, float3 doubles [struct+0x28..0x38]
     via 0x140191470 @0x140549247, bool [struct+0xc0] via 0x140192ce0 @0x14054933c, matrix
     block [struct+0x40] via 0x1408ffe60 @0x140549308 (identity defaults @0x140549294-2ed);
     mode==1 consumes/writes the stream cursor ([doc+0x10]+0x8 ptr, remaining @0x10,
     write-flag @0x14). Exactly 4 call sites (@0x140917e4e/031/125/1d8), each immediately
     after a fresh-object T8 ring append (grow resize8 @0x140917e23, div-append
     @0x140917e3c, ctor 0x140556e80 ret in rbp) — a spawn-loop instantiation. The body
     writes entry fields only, no ring header. The remaining B candidates 0x140549e00 /
     0x14054a120 (state-4/5 handlers on the same +0x320 ring) were not sliced this session;
     no claim made for them.
  4. NO NEW RING INVARIANT beyond finding 2's generic-ring scoping: definition rings
     (head==0, pow2 caps), Rings A/B (pow2/head==0, J 14:49-15:12), micro tree rings
     (pow2/head==0, J 15:03) and the pop-front/prepend families (J 01:21) are unchanged.
     SYMBOLS-J validation for this session's 5 new lines: all 5 addresses are exact afl.json
     entries (549660/834B, 868620/338B, 5499b0/636B, 5490e0/739B, 394840 re-confirmation).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) rebuild_and_collect is now
    jointly settled as slot120 creation/editor-dispatched (finding 1) — B lines 242/264 and
    PROGRESS-B 15:16 "dispatcher unlocated" wording should be corrected to the slot120
    census; per-node alloc churn sizes against vehicle-creation/editor-rebuild counts, not
    per-tick (dynamic counts still B-lane Wine work if ever needed). (b) B's load-path
    main-thread cost proposal (sidecar builders doing file/MD5/deflate synchronously before
    enqueue) is unaffected by the ring evidence — the enqueue/drain rings themselves are
    O(count) peek/pop with three direct callers total; no ring-side win to add or remove.
  - Sizing unchanged: modular probes load-time; definition-ring masking (pow2, head==0),
    wrap-once guidance, and Rings A/B masking stand.

- Exact next step (J lane): FOCUS core remains closed; B 15:16 next steps (2)-(3) are now
  answered from the J side (findings 1 and 3). Remaining items are cross-lane/human only:
  (1) human/adjudicator: settle ~30 J rows in CONFLICTS.md — notably @0x140394840 (row 162:
  B/J name now identical, E's dispatch_placed_records is the only dissent; J's last line
  adopts B's name) plus the SYMBOLS-B slot1/COL corrections in J 15:14 findings 1-2;
  (2) dynamic dispatch counts (B lane, Wine) if slot120/slot122 frequency ever gates a
  proposal; (3) optional: name 0x140549e00/0x14054a120 load-state handlers only if the
  load pipeline is pursued by B/K. No further J sessions needed unless new B-lane ring
  evidence appears.
  Scratch: worker-J/scratch/session_20261209_1519/ (slice.py, symbols_append.txt; pefile
  qword/COL censuses and slices inline in entry text — 0x140549660/0x140868620/
  0x1405490e0/0x1405499b0 slices grouped by afl.json).
  Symbols: symbols/SYMBOLS-J.txt (+5 lines: 394840 slot120 re-confirmation, first J lines
  for 549660/868620/5499b0 adopting B's 15:16 names with ring evidence, new 5490e0 name);
  types: types/TYPES-J.h (unchanged).

## 2026-12-09 15:32 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:21; FOCUS core
  closed there), PROGRESS-B.md tail incl. 15:20 entry (B solved rebuild slot120; B next
  step (1) was "decode the load-manager vtable owning state4/state5 handlers (relocs
  0x140d3c80c/0x140d3c818)"), SYMBOLS-J (283 lines), SYMBOLS-B lines 278/280/281,
  REJECTED.txt (only B/E/K lines; no J rejection). No REA/Ghidra (light worker). Method:
  fresh pefile qword/RVA/COL censuses + .reloc/.pdata parse
  (scratch/session_20261209_1528/pefile_loadmgr.py, pefile2.py, pefile3.py) and objdump
  windows into scene_event_dispatch @0x14085f6a0 + jump-table read. Target: B 15:20
  next step (1) from the ring side. SOLVED — with a correction to its premise (finding 1).

- Concrete findings:
  1. THERE IS NO LOAD-MANAGER VTABLE — the state4/state5 handlers are DIRECTLY called
     from scene_event_dispatch cases 45/46, and the "relocs" are .pdata entries.
     File-wide censuses (pefile3_out.txt): qword hits for 0x140549e00 = 0,
     0x14054a120 = 0 (control 0x140394840 = 1 @0x140b90de8 slot120, as before); DIR64
     .reloc parse (44,736 entries) contains NEITHER; RVA-dword hits = exactly 1 each,
     inside .pdata (0x140d3c80c / 0x140d3c818) — those addresses B cited as reloc xrefs
     are the RUNTIME_FUNCTION Begin RVAs (0x549e00/0x54a120) with Ends
     0x14054a119/0x14054a300. The two functions have NO vtable slot anywhere (COL scan
     over .rdata, 0 hits for either). E8 census finds exactly ONE direct call to each:
     state4_to5 @0x140863123, state5_republish @0x140863155 — both inside
     `scene_event_dispatch` (fcn.14085f6a0, the 35,865 B event switch whose 2 callers are
     the serializer passes @0x14086ad53/@0x14086d343). Dispatch: event[+0x8]-1 indexes the
     jump table @0x1408682bc (0xc4 cases, @0x14085f802); case 45 (idx 44) -> block
     0x140863067 calls state4_to5, case 46 (idx 45) -> block 0x140863131 calls
     state5_republish (pefile table read, this session). B 15:20's "ZERO static callers /
     indirect-only" and "vtable-slot bodies" framing are superseded: zero qword hits
     means they were never in a vtable; the single E8 each was missed by xref-only
     censuses because the dispatcher is a jump-table case body, not a vcall.
  2. OWNER + ARG PROVENANCE (ring side): both handlers take rcx = scene+0x16a50, the
     embedded request-owner subobject whose +0x320/+0x328/+0x32c/+0x330 is the load
     ring (J 15:21 finding 2 rings at owner+0x320). State4 site: rcx=[rbp-0x28]+0x16a50
     @0x1408630b9-bd (rbp-0x28 = rcx homed @0x14085f743, the scene object), rdx(id)=
     [rbp-0x80] @0x14086311c, r8=[rbp-0x78], r9=[rbp-0x70], plus 11 stack args hoisted
     from scene fields @0x1408630c4-109 ([rsp+0x20..0x80]: scene+0x18590/…/+0x18960 etc.).
     State5 site: rcx=lea [r13+0x16a50] @0x140863144, edx=[r12+0x10] (event id)
     @0x140863150, r8=event+0x18, r9=lea [scene+0x18590], stack+0x20=lea [scene+0xcd730].
     Bodies re-verified by slice: state4 find [entry+0x4]==id then require
     [entry+0x10]==4 @0x140549e71, build 0x1404bf060 @0x140549f2f, set state 5 (B body
     stands); state5 require [entry+0x10]==5 @0x14054a17f. Dispatch frequency is thus the
     scene-event rate for types 45/46 (per serializer pass over queued events), NOT a
     vtable slot — no load-manager class exists to name; do NOT mint one.
  3. THIRD SIBLING FOUND (same family, unclaimed by B): `vehicle_load_request_state5_
     handler_b` @0x14054a300 (740 B) is direct-called ONCE @0x1408632b7 in the type-47
     case block (jump table idx 46 -> 0x14086315f; the call at 0x140863285+ is reached
     after the case's custom_name gate). rcx=lea [r13+0x16a50] @0x1408632b0,
     edx=[r12+0x10], r8=[r12+0x18], r9=lea [scene+0x18590], stack args incl.
     [[rdi-arg]+0x33c]. Body requires [entry+0x10]==5 @0x14054a365 (a second state-5
     variant, name-ctx publish via 0x14021cf70/0x1401f7050). Zero qword/DIR64 hits
     (same .pdata-only pattern). SYMBOLS-J new line appended.
  4. STATE-3 WRITER STILL NOT ISOLATED (honest leftover): no load of this session found
     a store of 3 to [entry+0x10] on the +0x320 ring (targeted grep empty); states
     observed: 1 alloc (J 15:21), 2 enqueue, 4 (required by state4_to5), 5 (required by
     both state-5 handlers). The 4-gate implies a 2->4 writer in the execute/finalize
     path (0x1405493f0 execute -> 0x1404be600 populate) not sliced this session — recorded
     as open, not claimed. No ring invariant changes: +0x320 ring remains a generic
     T8 pop-front ring (heads advance nonzero), definition-ring conclusions stand.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Corrections for B/human: (a) drop the "load-manager vtable / reloc
    indirect-only" framing for 0x140549e00/0x14054a120 — dispatch is scene_event
    types 45/46 direct calls (finding 1); B's SYMBOLS-B lines 280-281 "sole xref reloc"
    wording should be corrected to the §1 census (0 qword / 0 DIR64 / 1 E8 each, .pdata
    Begin RVA only). (b) Add the third sibling @0x14054a300 (type 47) to the state-5
    handler set when sizing load-event costs. (c) Rebuild slot120 (B 15:20) unaffected.
  - Sizing unchanged: modular probes load-time; definition-ring masking (pow2, head==0),
    wrap-once, Rings A/B masking stand.

- Exact next step (J lane): FOCUS core remains closed; B 15:20 next step (1) is now
  answered from the J side (findings 1-3). Remaining items are cross-lane/human only:
  (1) human/adjudicator: settle ~30 J rows in CONFLICTS.md plus the SYMBOLS-B lines
  280-281 reloc/vtable corrections above; (2) dynamic counts (B lane, Wine) if
  slot120/slot122/event-type-45/46/47 frequency ever gates a proposal; (3) optional:
  isolate the state 2->4 writer in the execute/populate path only if the load pipeline
  is pursued further. No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1528/ (pefile_loadmgr.py/out,
  pefile2.py/out, pefile3.py/out; objdump windows inline in entry text).
  Symbols: symbols/SYMBOLS-J.txt (+3 lines: state4/state5 verified with dispatcher
  evidence adopting B names, new state5_handler_b @0x14054a300 — all afl-exact);
  types: types/TYPES-J.h (unchanged).

## 2026-12-09 15:33 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through the 15:32 entry;
  FOCUS core closed there, one concrete leftover: the state 2->4 writer), PROGRESS-B.md
  tail (last entries 15:20 state handlers / rebuild slot120; also 15:16 load pipeline,
  16:25 rings A/B -- all already answered from the J side in prior entries),
  SYMBOLS-J (286 lines, REJECTED.txt: no J line), TYPES-J.h (565 lines). No REA/Ghidra
  (light worker). Method: objdump slices grouped by scratch/afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`); whole-binary imm-store
  census (scan_state.py), ring-context state census (scan_state2/3.py), reg-mediated
  read census (scan_state4.py). New scratch: worker-J/scratch/session_20261209_1530/
  (slice.py, win.py, scan_state*.py/txt, obj_*.txt, win_*.txt). Target: the 15:32
  next step (3) state 2->4 writer. SOLVED (finding 1), with two corrections to the
  prior framing (findings 2-3).

- Concrete findings:
  1. STATE 2->4 WRITER SOLVED (15:32 finding 4 closed): `vehicle_load_request_poll_
     task_done` @0x14054ba40 (210B, afl-exact fcn.14054ba40). It scans the load ring
     at rcx+0x320 {entries@+0x320/cap@+0x328/head@+0x32c/count@+0x330} (div by
     [rbp+0x328] @0x14054ba8a, entry=[rax+rdx*8] @0x14054ba97); for each entry it
     requires global DAT_140cef64f==0 (@0x14054ba9b, jne skip), `[entry+0x10]==2`
     (@0x14054baa4, jne skip), nonnull task [rdi+0x18] @0x14054baaa, and done via
     `thread_task_is_done_locked` @0x14017d0a0 (al!=0 @0x14054bab3; body: lock
     task+0x10, read [task+0x8], unlock, return !=0 @0x14017d0f1-f6/101). On pass:
     `[entry+0x10]=4` @0x14054bab7, saves id [entry+0x4] @0x14054babe, allocs 0x18
     evt (type 0x29 @[rax+0x8]=0x29 @0x14054bad0, vptr 0x140b66be0 @0x14054bad8,
     id @[rax+0x10] double-store @0x14054badb/df), enqueues via
     `network_event_queue_enqueue` @0x140236ed0 (rcx=[r14+0x340] @0x14054bae5-6b9,
     the generic mutex-locked T8 append: resize8 grow max(2cap,0x20) @0x140236f61-6e,
     slot div @0x140236f88, store @0x140236f8e). Exactly 3 direct callers binary-wide
     (@0x1405eea11 in fcn.1405ebd20 with rcx=rsi/rdx=r12; @0x1407b9e82 in
     c_game_state_spawning.virtual_48 @0x1407b9ce0 with rcx=[rsi+0x18]+0x4990
     @0x1407b9e6c-82; @0x14086afb2 in game_state_fixed_step @0x14086a4c0 with
     rcx=lea [rbx+0x16a50] @0x14086afab). So state 4 = "task done, awaiting
     scene_event type-45 finalize" -- written by the POLLER, not by the execute/
     populate tail (0x1405493f0 -> 0x1404be600 sliced this session: pure arg
     forwarder + populate loop, zero [.+0x10] state writes; its callees checked
     by census in finding 2).
  2. STATE 5 WRITER RE-CONFIRMED + state-3 WRITEERS FOUND (15:32 finding 4
     "targets 3" was a false negative -- the stores ARE imm stores, missed because
     the prior grep required the disp32 pattern on the WRONG base): whole-binary
     census of `mov DWORD PTR [reg+0x10],imm` (scan_state.txt): imm0=35, imm1=109,
     imm2=11, imm3=11, imm4=7, imm5=17, imm6=3. With ring(+0x320/328/32c/330)
     context in the prior 120 insns (scan_state3.txt) the ONLY load-ring-entry
     state writes are: ->1 alloc @0x140549bbd (@0x1405499b0), ->2 enqueue
     @0x1405496da (@0x140549660), ->4 poll @0x14054bab7 (@0x14054ba40, finding 1),
     ->5 finalize @0x14054a053 (@0x140549e00 tail: after 0x1404c7990 publish +
     buffer copy, `mov [rbx+0x10],0x5` then per-body 0x1404a5830 loop -- so
     "set state=5" in B's body stands, now with exact store address), and ->3
     TWICE in the sidecar builders: @0x1405da8c5 (fcn.1405d9450: gate
     [rsi+0x10]==5 @0x1405da82e + [rsi+0x46]==0, distance/size gates, store 3,
     then alloc 0xb0 + ring append) and @0x1405dd1da (fcn.1405dbe70: gate
     [rdi+0x10]==5 @0x1405dd0de + [rdi+0x8]!=0 + [[rdi+0x8]+0x10]>0 + bytes
     [rdi]==0/[rdi+0x46]==0, bbox-comisd gates, store 3, find-by-id +
     0x1405e38e0). Both are 5->3 RETRY/REQUEUE transitions on the SAME ring
     entries (rsi/rdi loaded from [rax+rdx*8] over the +0x320 ring, divs
     @0x1405da81c/@0x1405dd0cc). CORRECTION to 15:32 finding 4: "no store of 3
     to [entry+0x10] on the +0x320 ring (targeted grep empty)" is WRONG -- the
     two builder stores are exactly that. What remains true: NO consumer of
     state 3 exists in ring context -- zero `cmp [reg+0x10],0x3` with ring
     window (scan_state2/3), zero reg-mediated load+cmp-3 (scan_state4, 65
     `mov reg,[.+0x10]` ring reads but none tested ==3). So 3 is a dead-end
     marker (failure/retry park) as far as static dispatch goes; do not claim
     a 3->N writer. (The ->5 at @0x1407cbc30 in fcn.1407cbae0 and ->1/->0 hits
     in scan_state3 list are other structs sharing the window test, not
     load-ring entries -- not claimed.)
  3. ENTRY STRUCT COMPLETED (TYPES-J pw_j_vehicle_load_request_entry appended):
     alloc @0x1405499b0 slices show 0x98 entry fields: state_10 +0x10, id_04
     +0x04 (r12d @0x140549a78), body408_08 +0x08 (0x1404be240 @0x140549a91, old
     destroyed via 0x1408df050 @0x140549aa5), task_18 +0x18, str16 name_20
     +0x20 (swapped with enqueue arg @0x140549703-716, len mirror +0x28 tested
     @0x14054a00d), field_30 stack int @0x140549b49, flags_40 +0x40 (r13d),
     bytes +0x44/+0x45/+0x47/+0x48 stack args, +0x46 alloc-0 (builder gate),
     +0x49 alloc-1, str16 +0x58 ("" @0x140549a30 then caller copy
     @0x140549b71-b92), triples +0x78/+0x80/+0x88 (qword copies @0x140549b28-3b).
     Enqueue also swaps entry+0x20 str16 with the arg buffer (not a copy)
     @0x1405496ff-719. State-45 tail re-verified: destroys old task
     [rbx+0x18] via [rax] @0x140549f45, zeroes it @0x140549f47, then publishes
     via 0x1404c7990 and stores 5 @0x14054a053.
  4. EVENT QUEUE (for the poller's enqueue target): [arg2+0x340] is the generic
     network event queue headed by network_event_queue_enqueue @0x140236ed0
     (hundreds of sites binary-wide; B/A names adopted verbatim, first J lines
     appended with slice evidence). The 0x29-type event built by the poller is
     thus the "load task done" notification consumed downstream (scene_event
     type-45 path is the direct-call finalize; whether the 0x29 event IS
     type 45 is NOT claimed -- atype 0x29=41 decimal vs jump-table idx 44,
     bases differ; recorded as open).
  5. NO NEW RING INVARIANT: +0x320 ring remains generic T8 pop-front (heads
     advance nonzero via drain pops @0x140868737); definition-ring conclusions
     unchanged. SYMBOLS-J lines for this session's 3 new names are afl-exact
     (0x14054ba40/210B, 0x14017d0a0/119B, 0x140236ed0/289B) and adopt A/B's
     existing names for the two shared helpers (no conflict minted).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping: state transitions are O(ring-count) polls
    per serializer pass (3 pollers, incl. fixed_step @0x14086afb2 per pass over
    the +0x320 ring). The poll is cheap (one locked test per entry) and only
    fires the 0x18 evt alloc once per completed load; no action implied.
  - Corrective notes for B/human: (a) drop "state 3 writer not isolated /
    execute-tail 2->4" -- 2->4 is the poller (finding 1), 5->3 is the builders'
    retry park (finding 2); (b) B SYMBOLS-B lines 280-281 "zero static callers /
    reloc indirect dispatch" remain superseded by J 15:32 (direct E8 @0x140863123/
    155); (c) the atype-0x29 event vs scene_event type-45 relation is OPEN
    (finding 4) -- do not size them as the same event without a dispatcher read.
  - Sizing unchanged: modular probes load-time; definition-ring masking
    (pow2, head==0), wrap-once, Rings A/B masking stand.

- Exact next step (J lane): FOCUS core remains closed; the last 15:32 concrete
  leftover (state 2->4) is now solved (finding 1), and the state-3 premise is
  corrected (finding 2). Remaining items are cross-lane/human only: (1)
  human/adjudicator: settle ~30 J rows in CONFLICTS.md plus the SYMBOLS-B
  corrections above; (2) dynamic counts (B lane, Wine) if slot120/slot122/
  event-type-45/46/47/0x29 frequency ever gates a proposal; (3) optional:
  trace the atype-0x29 event consumer ([queue+0x340] drain) only if the load
  pipeline is pursued further -- out of J lane. No further J sessions needed
  unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1530/ (slice.py, win.py,
  scan_state.py/txt, scan_state2.py/txt, scan_state3.py/txt, scan_state4.py/txt,
  obj_entry/enqueue/handlers/poller/populate/alloc/eventq/state4_tail/
  1404bf060/1404c7990.txt, win_state4/win_state5/win_poll_callers.txt).
  Symbols: symbols/SYMBOLS-J.txt (+3 lines: vehicle_load_request_poll_task_done
  NEW, thread_task_is_done_locked (adopt A), network_event_queue_enqueue
  (adopt B)); types: types/TYPES-J.h (pw_j_vehicle_load_request_entry appended).

## 2026-12-09 15:35 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:33; FOCUS core
  closed there with one concrete leftover: trace the atype-0x29 poller event consumer),
  PROGRESS-B.md tail (15:20 rebuild slot120; NOTE B 15:01/15:32 micro slot1 claims are
  superseded by J 15:07-15:16 pefile reads -- no new B ring evidence since), SYMBOLS-J
  (289 lines), TYPES-J.h (565 lines), REJECTED.txt (no J line). No REA/Ghidra (light
  worker). Method: objdump slices grouped by scratch/afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`); pefile COL/qword censuses
  (1851 COLs), jump-table pefile reads, and three whole-binary scans
  (scratch/session_20261209_1535/scan_29.py/txt). Target per 15:33 next step (3):
  the atype-0x29 event consumer. SOLVED (findings 1-4), with a framing correction
  (finding 2): the event is NOT a scene_event_dispatch type -- it is a network
  client->server packet, and the numeric type 0x29 exists in TWO disjoint spaces.

- Concrete findings:
  1. POLLER EVENT IDENTIFIED + QUEUE MOVE FOUND (15:33 next step 3 closed): the
     0x18 event built by `vehicle_load_request_poll_task_done` @0x14054ba40
     (type store [rax+0x8]=0x29 qword @0x14054bad0, vptr 0x140b66be0 @0x14054bad8,
     id @[rax+0x10] double-store) is `c_client_to_server_request_get_vehicle_state`
     (COL @0x140b66bd8 = 0x140bd34a8 -> TD ".?AUc_client_to_server_request_
     get_vehicle_state@@" @0x140ccc3e0, pefile-verified; single slot0 0x14021de90).
     It is enqueued onto the ring at [arg2+0x340] @0x14054baec, then MOVED (package
     renamed: `network_build_outgoing_requests` @0x140868780, 3489B afl-exact,
     adopts A name) drains that ring (pop-front @0x140869340-392: head cmovne
     advance @0x140869365, count-- @0x14086936b, free-if-empty/shrink resize8)
     and RE-ENQUEUES each elem to the wire queue via
     `network_event_queue_enqueue` @0x140236ed0(rcx=r15,rdx=elem) @0x14086939d.
     Exactly 2 direct drain callers: game_state_fixed_step @0x14086a6d6
     (rcx=rbx scene, rdx=rdi owner, r8=&stack-dest [rbp+0xe0]) and
     network_session_tick @0x14086d156 (rcx=rsi, rdx=rbp, r8=[rax+0x18] from
     0x14023d950). So the consumer chain is poller -> [owner+0x340] ring ->
     868780 move -> wire queue; NO scene_event type-45 involvement.
  2. FRAMING CORRECTION — TWO 0x29s (supersedes 15:33 finding 4 "atype 0x29 vs
     type-45 relation OPEN"): the numeric packet type is direction-scoped.
     (a) CLIENT_TO_SERVER space, batch delegate `client_to_server_queue_serialize_
     batch` @0x140234dd0 (gap fn, NOT in afl; entry @0x140234dd0 after int3 pads,
     ret @0x140236d04, read table @0x140236d08, types 1..0x70 via `lea eax,[rdx-1];
     cmp eax,0x6f` @0x140234f1d): type 0x29 case @0x1402356f4 allocs 0x18, stores
     type 0x29, vptr 0x140b66be0 (get_vehicle_state -- THE SAME class/vptr as the
     poller event, byte-identical factory shape), id @+0x10, calls [obj slot0].
     (b) SERVER_TO_CLIENT space, delegate `server_to_client_queue_serialize_batch`
     @0x140228c00 (gap fn; table @0x14022b3c4, 0xc4 types): type 0x29 case
     @0x14022ad15 allocs 0x38, vptr 0x140b93350 =
     `c_server_to_client_event_play_equipment_sfx` (COL 0x140bd0600, pefile) --
     an unrelated class. CONCLUSION: poller atype 0x29 (41) is the
     CLIENT_TO_SERVER get_vehicle_state id (41st client->server request), and
     scene_event type 45 (jump-table idx 44 in fcn.14085f6a0) is a THIRD,
     unrelated numbering. The 15:33 "0x29=41 vs idx 44, bases differ" caution
     was correct; the relation is now resolved as "different spaces, no relation".
     Do NOT size the 0x29 packet and scene type-45 as the same event.
  3. SERIALIZE MECHANISM (both directions, stream struct {cursor@+8, rem@+0x10,
     mode@+0x14}): each delegate's write arm iterates its queue (div by
     cap@+8), writes [elem+0x8] type, then calls [elem vtable+0](elem,stream)
     (@0x140228c9d/cc1 incoming; @0x140234e73-c3 outgoing); the read arm reads
     type-1, bounds-checks, jump-table allocs the concrete packet, calls its
     slot0 to fill, appends to the queue (incoming via helper 0x1408f4750
     grow-resize8 T8 append; outgoing inline grow+div-append @0x140234fce-009 then
     jmp @0x140236cb1 loopback). get_vehicle_state slot0 0x14021de90 (56B) is the
     SHARED single-dword io in 38 packet vtables (file-wide qword census): reads
     or writes [packet+0x10] depending on mode byte [stream+0x14] (@0x14021de99).
     Zero direct callers binary-wide for 0x14021de90 (vtable-slot0 only; the 157
     `call [rax]` sites in the packet cluster are the two delegates' arms).
     Zero `cmp [reg+0x8],0x29` consumers exist -- dispatch is by vtable slot0 +
     stream type table, never by numeric compare. Entry points: outgoing slot0
     `c_network_message_client_to_server_request::virtual_0` @0x14023ca90 (word
     io then tail-jmp 0x140234dd0 @0x14023cac7, rcx=[self+0x18]); incoming slot0
     `c_network_message_server_to_client_update::virtual_0` @0x14023c1e0 (dword
     io then tail-jmp 0x140228c00 @0x14023c246). Both delegates have ZERO direct
     callers and ZERO qword hits (sole refs are those two tail-jmps).
  4. DEST-QUEUE SEMANTICS (ring side only): [arg2+0x340] and the 868780 dest are
     generic T8 ptr rings {entries/cap@+8/head@+0xc/count@+0x10} with nonzero-head
     pop-front semantics (finding 1) -- masking without the head term is unsafe
     there, wrap-once valid; definition-ring conclusions unchanged. The dest
     holder at fixed_step is a stack pair {[rbp+0xe0]=rsi,[rbp+0xe8]=rsi,
     count@+0xf0=[rbp+0xf0]} consumed immediately after the drain call
     (@0x14086a6db cmp [rbp+0xf0],0) -- recorded, owner class not named (out of
     lane; the network-tick arm takes [rax+0x18] from 0x14023d950 instead).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Sizing/scoping for B/human: (a) the poller's 0x29 event fires
    ONCE per completed vehicle load (state 2->4 transition, 3 pollers incl.
    fixed_step @0x14086afb2), moves [owner+0x340] -> wire once per serializer
    pass, and serializes as one dword on the wire via the batch delegate -- no
    per-tick cost to remove; do not quote it alongside scene_event type-45.
  - (b) B SYMBOLS-B lines 280-281 reloc/vtable wording remains superseded by J
    15:32 (direct E8 dispatchers); add the two-delegate type-space split
    (finding 2) to any load-pipeline writeup so the 0x29s are not conflated.
  - Sizing unchanged: modular probes load-time; definition-ring masking (pow2,
    head==0), wrap-once, Rings A/B masking stand.

- Exact next step (J lane): FOCUS core remains closed; the last 15:33 concrete
  leftover (atype-0x29 consumer) is now solved (findings 1-3). Remaining items
  are cross-lane/human only: (1) human/adjudicator: settle ~30 J rows in
  CONFLICTS.md plus the SYMBOLS-B corrections above; (2) dynamic counts (B lane,
  Wine) if slot120/slot122/event-type-45/46/47 frequency ever gates a proposal.
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1535/ (slice.py, scan_29.py/txt,
  obj_handlers2/drain/ser/slot0/jmp/out/tail.txt; COL/qword censuses inline).
  Symbols: symbols/SYMBOLS-J.txt (+6 lines: 868780 adopt-A, 228c00/234dd0 new
  delegates, 23ca90/23c1e0 slot0 first lines, 21de90 shared slot0);
  types: types/TYPES-J.h (pw_j_packet_stream + pw_j_client_to_server_
  get_vehicle_state appended).

## 2026-12-09 15:40 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:35; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail (15:20
  rebuild slot120 + state4/5 -- B 15:20 step (1) "load-manager vtable" is superseded
  by J 15:32 (direct E8 dispatchers, no vtable) and its 15:20 renames AGREE with J's
  slot120 analysis; no new B ring evidence since), SYMBOLS-J (293->300 lines),
  TYPES-J.h (638 lines), REJECTED.txt (B/E/K only, no J line), CONFLICTS.md (45 J rows).
  No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json
  (list form this time -- validate3.py) + pefile file-wide qword censuses + objdump_all
  gap-entry spot-checks (scratch/session_20261209_1540/). Targets per 15:35 next steps:
  (a) SYMBOLS-J validation for the ~17 lines added since the 15:16 check (still open),
  (b) CONFLICTS.md J-row spot-check with fresh evidence. BOTH DONE.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE (target a): 293 data lines (before this session's
     +5); 286 land exactly on afl.json function entries (address present in the
     13,469-entry list). The 7 misses are all previously prologue-verified gap
     functions merged into oversized bogus neighbours by r2 `aaa` (editor_preview
     twins @0x1408834f0/0x140883630 lines 128-129, shape_template_table_init
     @0x140083ef0 lines 149/151 duplicate). The 3 newest gap lines were re-verified
     this session against objdump_all.txt directly (gapcheck.txt): @0x1405b2200
     `mov [rsp+0x10],rbx` @L1437205 after int3 pad @0x1405b21f3-1ff;
     @0x140228c00 `rex push rbp` @L541894 after int3 @0x140228bff; @0x140234dd0
     `rex push rbp` @L556332. No SYMBOLS-J line is at a wrong address or
     mid-function; no REJECTED fix needed. 34 duplicate-address groups (max 5:
     @0x140327dd0 slot1-setter history, @0x140394840 rebuild history) are all
     intentional last-wins correction/reinforcement lines agreeing on one final name.
  2. QWORD CENSUSES REPRODUCED (validate3.txt): @0x140394840 rebuild = exactly 1 hit
     file-wide (@0x140b90de8 = micro vtable slot120 +0x3c0); @0x14032d300 slot122
     body = 62 hits; @0x14021de90 shared dword-io = 38 hits; @0x140327dd0 slot1
     setter = 67 hits; @0x140228c00/@0x140234dd0/@0x14054ba40/@0x140868780/@0x140549e00
     = 0 hits each (direct-call/tail-jmp only, as recorded); @0x14023ca90/@0x14023c1e0
     slot0 entries = 1 hit each (@0x140b8a558/@0x140b0f860, vtable slot0s). All agree
     with the 15:16/15:21/15:35 censuses. No new ring invariant.
  3. CONFLICTS.md ADJUDICATION INPUT 0x140394840 (row 162): B's 15:20 SYMBOLS-B line
     267 now names it `c_scene_vehicle_component_microprocessor::rebuild_logic_slots_
     and_collect` (slot120, receiver = logic-owner subobj at micro+0x148) and B's line
     268 corrects the vtable framing (slot120/121/127 of the single microprocessor
     vtable; the "tree vtable @0x140b90df0" is slot121, not a separate vtable) --
     AGREES with J 14:52/15:14/15:16. J ADOPTS B's microprocessor-level name
     (SYMBOLS-J correction line appended this session, last-wins); supersedes J's own
     generic `c_vehicle_logic_slot_rebuild_and_collect` lines (15:14/15:21). Remaining
     dissent on the row is only E's `dispatch_placed_records`; recommend B/J name in
     overrides (evidence: single qword hit = micro slot120, finding 2). The other
     ~44 J rows were not re-sliced this session (no new evidence claimed); the 14:44
     recommendations stand (J generic names over E/K/C specific-wrong ones: resize72
     over ring_grow_48byte_entries, cached_texture_find_or_create over
     deferred_task_queue_push, 3-arg pop-execute-move over H's 2-arg prototype).
  4. STALE STATE-3 NOTES CORRECTED (cosmetic, no new binary work): TYPES-J.h
     pw_j_vehicle_load_request_entry header still said "state 3 writer NOT located"
     and SYMBOLS-J line 287 (poller) ended "state 3 writer still unlocated" -- both
     superseded by PROGRESS-J 15:33 finding 2 (5->3 retry parks @0x1405da8c5/
     @0x1405dd1da, gates ==5, no consumer). TYPES-J.h comment corrected in place;
     SYMBOLS-J correction line appended for @0x14054ba40.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time; definition-
    ring masking (pow2, head==0), wrap-once, Rings A/B masking, micro tree-ring pow2
    all stand. Adjudication recommendations for the human: (a) settle row 162 with
    the B/J microprocessor slot120 name (finding 3); (b) the 14:44 J-row list stands
    (C's 48-byte name is arithmetically wrong: `lea rcx,[rsi+rsi*8]`+`shl 3` @0x1408e238b
    = T72; K's deferred_task_queue_push has no append in body; H's 2-arg prototype
    @0x1401b1880 drops the homed manager arg).

- Exact next step (J lane): FOCUS core remains closed; validation + conflict
  spot-check are now done (findings 1-3). Remaining items are cross-lane/human only:
  (1) human/adjudicator: enter the overrides for the ~45 J rows (14:44 list + finding
  3 row 162); (2) dynamic counts (B lane, Wine) if slot120/slot122/event-type-45/46/47
  frequency ever gates a proposal. No further J sessions needed unless new B-lane ring
  evidence appears.
  Scratch: worker-J/scratch/session_20261209_1540/ (validate2.py failed on afl list-vs-
  dict shape -- kept as the recorded error; validate3.py, validate3.txt, gapcheck.py/txt).
  Symbols: symbols/SYMBOLS-J.txt (+5 lines: poller correction, rebuild name adoption,
  2 batch-delegate re-confirmations, pressButton re-confirmation -- all justified by
  findings 1-2); types: types/TYPES-J.h (state-3 header note corrected, bodies unchanged).

## 2026-12-09 15:43 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:40; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail (last entry
  15:20 rebuild slot120; B 15:11/15:16/15:20 findings all already answered from the J side
  in 15:14-15:40 entries -- no new B ring evidence since 15:20), SYMBOLS-J (300 lines),
  TYPES-J.h, REJECTED.txt (B/E/K only, no J line). No REA/Ghidra (light worker).
  Method: SYMBOLS-J re-validation vs scratch/afl.json (same method as 14:44/15:12/15:16/15:40)
  plus objdump slices grouped by afl.json over session_20261209_0008/objdump_all.txt for the
  direction-matrix helper chain left undecoded since 23:26 (scratch/session_20261209_1542/:
  slice.py, obj_14017a5f0/14017a650/14017a9a0/140327630/1402fa430.txt) and pefile jump-table/
  XMM reads. Targets per 15:40 next steps: (a) SYMBOLS-J validation for lines added since the
  15:40 check, (b) the still-undecoded direction helpers (0x14017a5f0/0x14017a650 "60B each,
  not decoded" at 23:26; 0x140327630 "direction-component selector" at 01:21).
  BOTH DONE; no new ring invariant (findings concern matrix/code helpers only).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 298 data lines (before this session's 4 new lines);
     288 land exactly on afl.json function entries (address present in the 13,469-entry
     list). The 10 misses are duplicate lines for the 5 previously prologue-verified gap
     functions (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200, server_to_client batch @0x140228c00,
     client_to_server batch @0x140234dd0 -- the last three each x2 from the 15:35 +
     15:40 re-confirmation lines). No line is at a wrong address or mid-function; no
     REJECTED fix needed. 38 duplicate-address groups (max 6: @0x140394840 rebuild
     history) are all intentional last-wins correction/reinforcement lines agreeing on
     one final name (worst groups: @0x140394840 x6, @0x140327dd0 x5, @0x140489520 x4).
  2. AXIS-SIGN HELPERS DECODED (23:26 leftover closed): `direction_axis_sign_a`
     @0x14017a5f0 (60B, indegree 51) and `direction_axis_sign_b` @0x14017a650 (60B,
     indegree 47) share the MSVC signed-mod-4 prologue (`and ecx,0x80000003`, jge/dec/or/inc
     @0x14017a5f0-fd, idx=mod4+3 in 0..6) then jump tables @0x14017a62c / @0x14017a68c
     (pefile-re-read this session). a5f0 targets: idx0/2/4/6 -> 0x14017a61d (xor eax,eax),
     idx1/5 -> 0x14017a620 (eax=-1), idx3 -> 0x14017a626 (eax=+1); i.e. arg%4==0->+1,
     1->0, 2->-1, 3->0. a650 targets: idx0/4 -> 0x14017a67d (eax=+1), idx1/3/5 ->
     0x14017a689 (xor), idx2/6 -> 0x14017a683 (eax=-1); i.e. arg%4==1->+1, 3->-1, else 0.
     Sole consumer shape: direction_matrix3x3_from_code @0x1402fa430 calls the pair +
     negates (5 call sites binary-wide grep). Emulated full fa430 for codes 0..5 this
     session: code0 [[0,-1,0],[1,0,0],[0,0,1]], code1 [[0,1,0],[-1,0,0],[0,0,1]],
     code2 [[1,0,0],[0,-1,0],[0,0,-1]], code3==code4 [[1,0,0],[0,0,1],[0,-1,0]],
     code5 [[1,0,0],[0,0,-1],[0,1,0]] (row-major out[0..8] stores @0x1402fa532-551;
     fa430 switch chain @0x1402fa46b-486: code0 je, code1 sub1, code2 sub2, code3 sub1,
     code4 cmp1, code5 fallthrough cmp). NOTE code3 and code4 produce the same matrix
     under this emulation -- recorded as observed, not "fixed" (the two code paths at
     @0x1402fa4ad and @0x1402fa48c both call (5f0(1),650(1))).
  3. INT->FLOAT MATRIX CONVERTER NAMED: `int_mat3x3_to_float_mat_convert`
     @0x14017a9a0 (299B, 367 direct call sites binary-wide) converts 9 signed ints
     [rcx+0..0x20] to floats [rdx+0..0x20] (cvtsi2ss x9 @0x14017a9c1-3a, movss x9
     @0x14017aa5a-b8), interleaved with 3x calls to 0x140175500 on 12B subobjects at
     out+0/+0xc/+0x18 @0x14017aa40-50. Callers incl. component_slot_matrix_build_from_entry
     @0x140324e68 and surface build @0x1402fa002 (B/E usage agrees: B 15:xx "matrix
     multiply" wording in SYMBOLS-B:212 is loose -- the body is a type conversion, no
     multiply; E's "int-matrix build" is closer. No J name conflict before this line.)
  4. DIRECTION-CODE SELECTOR DECODED (01:21 leftover closed):
     `direction_code_select_from_matrix` @0x140327630 (1014B, indegree 2, exactly 2
     direct call sites: @0x140326f96 in fcn.140326d90 and @0x140392d15 in
     definition_tree_apply_flip_to_slot_entries; zero qword hits expected -- grep
     verified only the 2 call lines + entry label). Signature (ecx=code_in,
     edx=dir_code 0..5, r8d=type_code, r9=matrix_int3 ptr): jump table @0x140327a28
     (pefile re-read: [0x14032772b default, 0x1403276f3, 0x1403276fb, 0x140327705,
     0x14032770f, 0x14032771d]) sets a unit component triple (ecx/edx/r8d in {-1,0,1}),
     scaled by the matrix int3 ([r15]/[r15+4]/[r15+8] imuls @0x14032773d-74a). It then
     builds/compares four stack 4-dword mats at [rbp-0x40/-0x30/-0x20/-0x10] from const
     XMM blocks (pefile xmm reads: 0x140bb57e0=[3,2,1,0], 0x140bb58c0=[0,3,2,1],
     0x140bb58e0=[1,0,3,2], 0x140bb58f0=[2,1,0,3], 0x140bb5910=[1,0,2,3]) gated on
     type_code ranges (==6 / 0x15..0x1a / 0x7..0x8 / 0x1b..0x41 dispatch repeated at
     @0x140327766-785, @0x1403277f3-812, @0x1403278ff-91e, @0x1403279c7-9e6) and on
     [r15(+4)]==-1 sentinels (@0x1403277c5/78a4), finally returning the first dword of
     the selected stack mat via [rsi]/[r11]/[rbx]/[rdi]/[r14] paths
     (@0x14032784b/8bd/8c0/944/99d/9b6/9ff), stack-cookie checked (@0x140327a01 call
     0x14095c3a0). Caller @0x140326f75 stores the result chain: [r14+0xc]=edx (new dir
     code), then calls this with (ecx=[r14+0x10], r8d=[r14+0x38], r9=&stack_int3),
     stores eax->[rbp+0x58], maps via 0x140327430 into [r14+0x10] @0x140326fa6-fe5, then
     rebuilds matrix @[r14+0x14] via 0x1402fa0c0 @0x140326ff1. The selector's full
     truth table (which const block wins per (code_in,dir,type,gates)) was NOT
     enumerated -- the four gate repetitions make a hand table error-prone; recorded
     structurally. No ring header is touched (stack mats only).
  5. NO NEW RING INVARIANT: findings concern direction/matrix helpers only. Definition-
     ring (head==0, pow2), generic pop/prepend, Rings A/B, micro tree-ring conclusions
     stand unchanged. The 15:40 next steps (adjudicator rows, dynamic counts) are the
     only items left, and both are out of J lane.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time; definition-ring
    masking (pow2, head==0), wrap-once, Rings A/B masking stand. Direction helpers are
    O(1) (60B sign lookups, 1014B stack selector at 2 call sites, both load/flip-time
    shapes) -- no per-tick cost claim made for them.
  - Adjudication note for the human: SYMBOLS-B:212 calls 0x14017a9a0 a "matrix multiply";
    the slice-verified body (finding 3) is int->float conversion + 3 subobject inits.
    J's new line names it accordingly; B's wording should be corrected if that row is
    adjudicated.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and the
  direction-helper decode (findings 2-4) are now done. Remaining items are cross-lane/human
  only: (1) human/adjudicator: enter the overrides for the ~45 J rows (14:44 list + finding
  3 row 162) plus the SYMBOLS-B:212 wording fix above; (2) dynamic counts (B lane, Wine) if
  slot120/slot122/event-type-45/46/47 frequency ever gates a proposal. No further J sessions
  needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1542/ (slice.py,
  obj_14017a5f0/14017a650/14017a9a0/140327630/1402fa430.txt; pefile table/XMM reads inline).
  Symbols: symbols/SYMBOLS-J.txt (+4 lines: direction_axis_sign_a/b,
  int_mat3x3_to_float_mat_convert, direction_code_select_from_matrix);
  types: types/TYPES-J.h (unchanged -- no new struct evidence; mat3x3 comment at line 174
  already cites 0x1402fa430 correctly).

## 2026-12-09 15:45 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:43 entry; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail (last entry 15:20
  rebuild slot120; B 15:11/15:16/15:20 findings all already answered from the J side in
  15:14-15:43 entries -- no new B ring evidence since 15:20), SYMBOLS-J (304 lines),
  TYPES-J.h (640 lines), REJECTED.txt (B/E/K only, no J line). No REA/Ghidra (light
  worker). Method: SYMBOLS-J re-validation vs scratch/afl.json (list form,
  scratch/session_20261209_1545/validate4.py) + two whole-binary branch-form
  head-writer scans over session_20261209_0008/objdump_all.txt (scan_head_branch.py
  loose, scan_head_branch2.py tight dataflow) with manual triage of every tight hit.
  Targets per 15:43 next steps: (a) SYMBOLS-J validation for lines added since the
  15:40 check, (b) the 01:21 cmov-only scope limit: a branch-form pop
  (`if head==cap-1 head=0 else head++`) would have been missed by the cmov
  fingerprint -- census it. BOTH DONE.
 
- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE (target a): 302 data lines (before this session's
     +1 line); 292 land exactly on afl.json function entries (13,469-entry list).
     The 10 misses are duplicate lines for the 5 previously prologue-verified gap
     functions (editor_preview twins @0x1408834f0/0x140883630 lines 128-129,
     shape_template_table_init @0x140083ef0 lines 149/151, lua_press_button
     @0x1405b2200 lines 278/300, server_to_client batch @0x140228c00 lines
     291/298, client_to_server batch @0x140234dd0 lines 292/299 -- the last three
     each x2 from the 15:35 + 15:40 re-confirmation lines). The 4 lines added by
     the 15:43 session (301-304: direction_axis_sign_a/b, int_mat3x3_to_float_mat_convert,
     direction_code_select_from_matrix) are all afl-exact. No line is at a wrong
     address or mid-function; no REJECTED fix needed. 38 duplicate-address groups
     (max 6: @0x140394840 rebuild history) are all intentional last-wins lines.
     REJECTED.txt has zero SYMBOLS-J lines.
  2. BRANCH-FORM HEAD-WRITER CENSUS (target b, new): the 01:21 census required a
     `cmovne` to the store source. To close the branch-form hole I scanned every
     non-stack `mov [reg+0xc],reg` store (995 candidates) for a head-load-derived
     source (load [base+0xc] -> lea/inc/add/sub -> store) with NO cmov in a
     25-insn window. Tight result: 76 hits. Triage of all 76:
     (a) 34 imm0-with-cap+countdec = the 53-entry resize family itself
     (`mov [rdi+0xc],0x0` after the wrapped memcpy, e.g. resize8 @0x1408e2314) --
     head=0 reset, already known.
     (b) 6 reg-source STRONG hits are all the cursor-buffer family
     (@0x1401cbae5/21/7d @0x1401cbaa0, @0x1401cbc30, @0x1401cf9e1/b41) -- monotonic
     cursor stores, not heads (verified by slice @0x1401cbae5: `mov r9d,[rcx+0xc];
     inc r9d; mov [rcx+0xc],r9d`, NUL-bound loop).
     (c) WEAK reg hits are likewise cursor appends (@0x1401cbxxx, countdec=False),
     entry-field bit-twiddles (@0x140874acf: `mov [r9+0xc],eax` with or/and 1/2 on
     an entry loaded via div by [rcx+0x1808] -- editor bounds60 flag byte, not a
     header; @0x140882fe2: `bts r9d,[rdx+0xc]` entry+0xc), anon-field stores
     (@0x1400ba08f: `[r10+0xc]=edx` is a hash/checksum field with `[r10+0xa]=1`
     after), and the one genuine non-cursor struct below (finding 3).
     (d) Zero branch-form pop-advance or prepend stores exist. The 01:21 cmov
     census (31 pop + 10 prepend stores) is therefore COMPLETE, not just
     cmov-scoped: compiler emits cmov for this idiom everywhere it occurs, and
     no second codegen form hides a head writer.
  3. DATE-CLOCK STRUCT IDENTIFIED (the only non-cursor tight hit; slice-verified):
     `date_clock_advance_and_wrap` @0x1402b9070 (400B, afl-exact, 3 direct call
     sites @0x1405ec2f3/@0x1405f69ad/@0x1407420da). rcx = clock struct
     {scale@+0x0 imul step, accum@+0x4, ms@+0x8, days@+0xc, dow@+0x10, leap-flag
     byte@+0x14}: each call adds delta to accum, while ms > 3600*scale
     (scale from singleton 0x140296940) { days++ @0x1402b90d3; ms -= ... },
     then wraps dow by days-in-month (sub 31/30, or 29/30 by flag&3 bit0:
     `sbb edx,edx; add edx,0x1d` @0x1402b912f-31; thresholds 0x1f/0x1e).
     Copies +0x8/+0xc/+0x10/+0x14/+0x4 to out_view+0xa4/+0xa8/+0xac/+0xb0/+0xb4
     @0x1402b91c3-e1. Call site @0x1405ec2f3: rcx=lea [r13+0xbaeb8],
     r9=lea [r13+0xbba08] (scene subobj), then [r13+0xbb3e8] countdown with
     0x4650 reset -- a game clock tick. NOT a ring (no entries ptr, no cap, no
     div). SYMBOLS-J +1 line appended. No TYPES-J change (type not needed by
     any ring consumer; recorded here only).
  4. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (cmov-only, now proven complete), Rings A/B, micro tree rings, load-request
     rings all stand unchanged. The branch-census negative removes the last
     method-scope caveat on the 01:21 census.
 
- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time;
    definition-ring masking (pow2, head==0), wrap-once, Rings A/B masking stand.
    The head-writer set is now closed under both codegen forms (cmov 01:21 +
    branch this session), so any future div->mask proposal for definition rings
    needs no further head census. Generic rings keep (head+i) term.
  - Adjudication unchanged (15:44 list stands).
 
- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and
  the branch-form census (findings 2-3) are now done. Remaining items are
  cross-lane/human only: (1) human/adjudicator: enter the overrides for the ~45
  J rows (14:44 list + row 162) plus the SYMBOLS-B:212 wording fix; (2) dynamic
  counts (B lane, Wine) if slot120/slot122/event-type-45/46/47 frequency ever
  gates a proposal. No further J sessions needed unless new B-lane ring evidence
  appears.
  Scratch: worker-J/scratch/session_20261209_1545/ (validate4.py, scan_head_branch.py/txt,
  scan_head_branch2.py/txt, slice2.py).
  Symbols: symbols/SYMBOLS-J.txt (+1 line: date_clock_advance_and_wrap);
  types: types/TYPES-J.h (unchanged).

## 2026-12-09 15:46 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:45 entry; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail (15:20 rebuild
  slot120 is the last B entry; its load-manager-vtable step (1) is superseded by J 15:32 --
  no new B ring evidence since), SYMBOLS-J (305 lines incl. 2 non-data header lines; 303 data
  lines before this session), TYPES-J.h (565 lines), REJECTED.txt (B/E/K only, no J line),
  CONFLICTS data current to 15:45 (SYMBOLS-A..K all re-edited 15:20-15:45). No REA/Ghidra
  (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json (same method as
  14:44-15:45) + a cross-worker name-diff against every other SYMBOLS-*.txt +
  scratch/session_20261209_1546/ (validate5.txt, conflict_delta.txt, matrix_emu*.txt), and an
  independent re-derivation of direction_matrix3x3_from_code @0x1402fa430 (pefile RVA jump-
  table reads of 0x14017a5f0/0x14017a650 + literal simulation of the sub/je chain over the
  prior session's slices). Targets per 15:45 next steps: (a) SYMBOLS-J validation for the
  lines added since 15:40, (b) independent check of the 15:43 direction-matrix table (its
  code3==code4 claim was flagged in that entry as "recorded as observed" -- worth one
  re-check before anyone builds on it). (b) FOUND AN ERROR in the 15:43 entry (finding 2);
  corrected lines appended.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 303 data lines (before this session's +2 correction
     lines); 293 land exactly on afl.json function entries (13,469-entry list). The 10
     misses are duplicate lines for the 6 previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2,
     lua_press_button @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2 -- the last three each x2 from the 15:35 +
     15:40 re-confirmation lines; earlier entries called these "5", the distinct-address
     count is 6). No line is at a wrong address or mid-function; no
     REJECTED fix needed. 38 duplicate-address groups (max 6: @0x140394840 rebuild history)
     are all intentional last-wins lines agreeing on one final name (final names from
     validate5.txt). REJECTED.txt has zero SYMBOLS-J lines.
  2. CORRECTION of J 15:43 finding 2 -- the direction-matrix table is WRONG, codes 3 and 4
     differ. Independent emulation (scratch/session_20261209_1546/matrix_emu3.txt: pefile
     RVA-format jump-table reads @0x14017a62c/@0x14017a68c + literal sim of the cumulative
     sub/je chain @0x1402fa46b-486 over the 15:42 slices) gives six DISTINCT det=+1
     rotations: code0 [[0,-1,0],[1,0,0],[0,0,1]], code1 [[0,1,0],[-1,0,0],[0,0,1]],
     code2 IDENTITY, code3 [[1,0,0],[0,-1,0],[0,0,-1]], code4 [[1,0,0],[0,0,1],[0,-1,0]],
     code5 [[1,0,0],[0,0,-1],[0,1,0]]. The 15:43 entry's table (code2 180deg-X, code3==code4,
     code5 identity) came from treating the cumulative sub-chain as independent cases.
     METHOD NOTES on my own first two attempts (kept in scratch): (i) reading the tables as
     VA qwords was wrong -- entries are 32-bit RVA offsets from image base (lea rdx = base),
     and the two dwords pack into one qword on a qword read; (ii) the remainder is MSVC
     trunc-toward-zero (rem in -3..3, idx=rem+3), not euclidean -- for arg=-1 idx=2 not 6.
     Final values used by the fa430 blocks: f_a(-1)=0, f_a(1)=0, f_a(2)=-1; f_b(-1)=-1,
     f_b(1)=+1, f_b(2)=0. SYMBOLS-J lines 301/302 (euclidean prose) each got a last-wins
     CORRECTION line with the table contents + fa430 table; TYPES-J.h has no code table
     (mat3x3 comment @TYPES-J line 174 cites only the function, no values -- unchanged).
     Consequence: nothing in the ring lane depends on this table (no masking/ring claim
     used it), and the 15:43 entry's "observed, not fixed" code3==code4 note is superseded.
  3. CROSS-WORKER CONFLICT DELTA (conflict_delta.txt): name-diff of every other worker's
     SYMBOLS file against J's last-wins names on J's 253 addresses. All diffs are the rows
     already recorded in the 14:44/15:40 entries (generic-vs-specific pairs; A/F/I network
     names for 0x14085f6a0/0x140868620/0x140236ed0; B's older rebuild/builder names at
     SYMBOLS-B 242/244/247/264 vs J's adopted microprocessor names; K's deferred-task name).
     NO new semantic disagreement appeared in the 15:42-15:45 edits by A/D/E/F/G/H/K. The
     adjudicator still owns these rows; J proposes no change (evidence unchanged since 14:44).
  4. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (cmov+branch closed 15:45), Rings A/B, micro tree rings, load-request rings all stand
     unchanged. Findings here are validation + a matrix-table correction only.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time; definition-ring
    masking (pow2, head==0), wrap-once, Rings A/B masking stand.
  - Correction note for downstream readers (B/human): do NOT use the 15:43 direction-matrix
    table (code3==code4, code2/code5 values); use finding 2's table. SYMBOLS-B:212's
    "matrix multiply" wording for 0x14017a9a0 was already flagged at 15:43 -- unchanged.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1), matrix-table
  correction (finding 2) and conflict delta (finding 3) are now done. Remaining items are
  cross-lane/human only: (1) human/adjudicator: enter the overrides for the ~45 J rows
  (14:44 list + row 162) plus the SYMBOLS-B:212 wording fix; (2) dynamic counts (B lane,
  Wine) if slot120/slot122/event-type-45/46/47 frequency ever gates a proposal. No further
  J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1546/ (validate5.txt, conflict_delta.txt,
  matrix_emu.txt, matrix_emu2.txt, matrix_emu3.txt, fa430_check.py.out).
  Symbols: symbols/SYMBOLS-J.txt (+2 lines: 0x14017a5f0/0x14017a650 CORRECTIONs with the
  binary-read tables + fa430 six-rotation table);
  types: types/TYPES-J.h (unchanged -- no code table to fix).

## 2026-12-09 15:49 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through the 15:46 entry; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail (15:44 + 16:25 +
  15:11 entries: Rings A/B grow writer now FOUND by B as well, micro slot1 claimed 0x140324d70
  -- J 15:07-15:16 pefile reads already superseded that slot assignment; no NEW B ring evidence
  since 15:16/15:20/16:25), SYMBOLS-J (305 data lines), REJECTED.txt (B/E/K only, no J line),
  CONFLICTS data current to 15:45. No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation
  vs scratch/afl.json (same method as 14:44-15:46) + a full emulation of
  direction_code_select_from_matrix @0x140327630 (scratch/session_20261209_1549/: emu_327630.py,
  obj_140326d90/140392540/140392ae0/140327430.txt; the selector slice reused from
  session_20261209_1542/). Targets per 15:46 next steps: (a) SYMBOLS-J validation for the lines
  added since the 15:40 check, (b) the one still-undecoded direction helper (0x140327630's truth
  table, left structural at 15:43). BOTH DONE; no new ring invariant (findings concern the
  flip-time direction remap only).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 305 data lines (before this session's +1 line); 295 land
     exactly on afl.json function entries (13,469-entry list). The 10 misses are duplicate
     lines for the previously prologue-verified gap functions (editor_preview twins
     @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2, lua_press_button
     @0x1405b2200 x2, server_to_client batch @0x140228c00 x2, client_to_server batch
     @0x140234dd0 x2 -- the last three each x2 from the 15:35 + 15:40 re-confirmation lines).
     No line is at a wrong address or mid-function; REJECTED.txt has zero SYMBOLS-J lines.
     40 duplicate-address groups (max 6: @0x140394840 rebuild history) are all intentional
     last-wins lines. Binary sha256 unchanged (d854d698...86e0, verified this session).
  2. SELECTOR TRUTH TABLE ENUMERATED (15:43 leftover closed): `direction_code_select_from_
     matrix` @0x140327630 (1014B, exactly 2 direct callers @0x140326f96/@0x140392d15) takes
     (ecx=code_in, edx=dir_code, r8d=type_code, r9=&m[3]). From the slice: code_in picks a
     stack slot d (0/1/2/3 verbatim, else 0; chain @0x14032765f-0x1403276c0); dir_code builds a
     unit triple via jump table @0x140327a28 (pefile re-read: targets
     [0x14032772b,0x1403276f3,0x1403276fb,0x140327705,0x14032770f,0x14032771d]) = {(0,0,1),
     (0,0,-1),(0,1,0),(0,-1,0),(1,0,0),(-1,0,0)}, scaled by m (imuls @0x14032773d-74a); three
     stack arrays A/B/C init from const blocks C0=[3,2,1,0]@0x140bb57e0, C1=[0,3,2,1]@0x140bb58c0,
     C2=[1,0,3,2]@0x140bb58e0, C3=[2,1,0,3]@0x140bb58f0, C4=[1,0,2,3]@0x140bb5910 (all pefile-
     re-read), then two gate families (G2: type==6 or 0x15..0x1a; M: type 7..8 or 0x1b..0x42,
     repeated @0x140327766-785/7f3-812/8ff-91e/9c7-9e6) and three m-sign branches
     (m[0]==-1, else m[1]==-1, else) select which array supplies the return dword. Full
     emulation over (code_in -1..7) x (dir -1,0..5,9) x (type 16 values) x (m -2..2)^3 =
     105,000 combinations: every return in 0..3, 0 out-of-range (emu_327630.py). Branch tables
     for the caller-typical sign-triple domain are in the script output (each entry is the
     returned array [d0..d3] for code_in 0..3). The selector never reads/writes any ring header
     (stack arrays only; sole call-out is the cookie check @0x140327a08).
  3. CALLER CHAIN + POST-SELECTOR STORES (context for the two callers): both call sites pass
     the identical shape -- edx=[elem+0xc] just stored by the caller's own dir-remap switch,
     ecx=[elem+0x10], r8d=[elem+0x38], r9=&stack sign triple (@0x140326f8a-96 in
     fcn.140326d90; @0x140392d0a-15 in definition_tree_apply_flip_to_slot_entries -- the body
     itself is the flip loop over the two T8 rings at self+0x1a0/+0x1b8 with the @0x140392c5b
     dir switch, already recorded at 15:52/23:21). After the call, both callers inline the
     SAME consume: eax&3 (signed-adjust) -> [elem+0x10] = 0/1/2/3-mapped (@0x140326fad-fe5,
     @0x140392d1a-d51; for inputs 0..3 the mapping is the identity, 3 via lea eax,[rax+2]
     fallthrough), then rebuild the matrix @[elem+0x14] from the new [elem+0xc] via
     0x1402fa0c0 (@0x140326ff1/@0x140392d5b). fcn.140326d90 additionally remaps [r14+0x38]
     through the opcode-remap helper 0x140327430 (in 9..66 -> out codes, +1/+3 offsets,
     @0x140326fa6; full body sliced this session, consistent with the 01:21 note). No
     direction-matrix table (codes/values) is restated here -- the 15:46 corrected six-rotation
     table stands and is not reused.
  4. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend (cmov+branch
     closed 15:45), Rings A/B (pow2/head==0), micro tree rings, load-request rings all stand
     unchanged. Findings concern validation + flip-time direction helpers only.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time; definition-ring
    masking (pow2, head==0), wrap-once, Rings A/B masking stand. The selector runs at flip
    time (vehicle-load / definition-tree flip), O(1) stack work per element -- no per-tick
    cost claim made for it.
  - Adjudication unchanged (15:44 list + row 162 stand).

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and the selector
  truth-table decode (findings 2-3) are now done. Remaining items are cross-lane/human only:
  (1) human/adjudicator: enter the overrides for the ~45 J rows (14:44 list + row 162) plus the
  SYMBOLS-B:212 wording fix; (2) dynamic counts (B lane, Wine) if slot120/slot122/event-type-
  45/46/47 frequency ever gates a proposal. No further J sessions needed unless new B-lane ring
  evidence appears.
  Scratch: worker-J/scratch/session_20261209_1549/ (emu_327630.py,
  obj_140326d90/140392540/140392ae0/140327430.txt; selector slice reused from
  session_20261209_1542/obj_140327630_fcn.140327630.txt).
  Symbols: symbols/SYMBOLS-J.txt (+1 line: 0x140327630 truth-table re-confirmation);
  types: types/TYPES-J.h (unchanged -- no new struct evidence).

## 2026-12-09 15:51 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:49; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail (last entry
  15:20 rebuild slot120; B 15:44/16:25 findings already answered from J side in
  15:07-15:16 entries -- no new B ring evidence since), SYMBOLS-J (306 data lines before
  this session), TYPES-J.h (640 lines), REJECTED.txt (B/E/K only, no J line), CONFLICTS.md
  (262 rows; 53 rows touch J addresses by overlap count), overrides.txt (0 J overlap).
  No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json
  (scratch/session_20261209_1550/check_now.py -> check_now.txt) + objdump callee census
  of the editor giant (giant_callees.txt) + raw-byte resize verification
  (resize72_check.txt, caller_by_caller.txt). Targets per 15:49 next steps: (a) SYMBOLS-J
  validation for lines added since 15:40, (b) close the last J-lane leftovers reusable
  without new binary hypotheses. BOTH DONE; also triaged the two B 15:20 leftovers the
  J side can actually settle (C-notation conflict + editor-giant name).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 306 data lines (before this session's +2 lines);
     296 land exactly on afl.json function entries (13,469-entry list). The 10 misses are
     duplicate lines for the 6 previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630 lines 128-129,
     shape_template_table_init @0x140083ef0 lines 149/151, lua_press_button
     @0x1405b2200 lines 278/300, server_to_client batch @0x140228c00 lines 291/298,
     client_to_server batch @0x140234dd0 lines 292/299). No line is at a wrong address;
     REJECTED.txt has zero SYMBOLS-J lines. 41 duplicate groups (max 6: @0x140394840
     rebuild history) are intentional last-wins lines. After this session's +2 lines the
     count is 308 data lines with the same 10 gap misses (new lines are afl-exact:
     0x1408e2360 and 0x1407f6c10 both in afl.json) -- re-run confirms misses unchanged.
     Binary sha256 unchanged d854d698...86e0 (verified this session).
  2. RESIZE-72 VS C NAME SETTLED BY RAW BYTES (closes the C-row root cause, not just the
     name): @0x1408e2360 file bytes @0x1408e2382 = `48 8d 0c f6` (lea rcx,[rsi+rsi*8] =
     9*cap) + `48 c1 e1 03` (shl rcx,3) before alloc call @0x1408e238f => alloc =
     72*cap bytes DECIMAL. 72 decimal == 0x48 hex. C's `ring_grow_48byte_entries`
     (SYMBOLS-C:230) read the hex 0x48 as decimal-48 -- arithmetically wrong; J's
     `slot_array_resize_72` (decimal entry size) is correct and is kept. Callers confirm:
     13 direct call sites (objdump grep); appends use stride (slot*9)*8 = slot*72
     (e.g. `lea rdi,[rdx+rdx*8]` then `[rbx+rdi*8+0x44]` @0x1403032ca-300;
     `[rax+rdx*8+0x44]` @0x14033aded -- entry 0x48 B long). SYMBOLS-J appended a
     last-wins RE-VERIFIED line spelling the hex/dec equivalence explicitly so the
     adjudicator does not re-litigate notation. Sibling rows checked the same way this
     session (objdump): @0x1408e14a0 `shl rcx,4` @0x1408e14c9 => T=16 (J
     slot_array_resize_16 vs D audio_ring_vec_0x10_grow -- D's "0x10" is hex-16,
     semantically identical, generic J name preferred per 14:44);
     @0x1408f1500 `imul rcx,rsi,0x2630` @0x1408f1522 => T=9776 (C name identical
     semantics, J decimal kept). No new ring invariant.
  3. EDITOR GIANT @0x1407f6c10 NAMED (B 15:20 step 3 closed from J side): afl-exact
     16,584 B `method.c_game_state_vehicle_editor.virtual_96` (3,725 insns, indegree 0,
     298 calls to 90 distinct targets, scratch giant_callees.txt). G already named it
     (SYMBOLS-G:272, vtable 0x140b524f8 slot byte+0x60, sole qword @0x140b52558); J adopts
     that binding as its first J line (no conflict minted -- J previously had no line).
     Callee census confirms B's shape expectation: it IS the editor create/rebuild helper --
     two direct factory calls @0x1407f8dc6/@0x1407f939f (0x1404605a0), each followed by the
     paired sequence 0x140391530 (@0x1407f8e22/@0x1407f93fb) -> 0x140394eb0
     (@0x1407f8e2a/@0x1407f9403) -> [rax+0x38] get/test -> `call [rdx+0x3c0]`
     @0x1407f8e4c/@0x1407f9425 -> `call [rdx+0x3f8]` @0x1407f8e61/@0x1407f943a (the
     creation/editor slot120 census of J 15:14, now with the containing function named);
     plus resize8 x15, resize16-entry (0x1408e1290) x2, clear 0x14089da60 x6. B
     SYMBOLS-B:284 explicitly left it unnamed pending pseudocode -- J's adoption closes
     that note without requiring decompilation (vtable binding + callee shape suffice).
  4. B STALE SLOT LINES STILL PRESENT (adjudication input, no new J binary work):
     SYMBOLS-B lines 206/219/223 still carry slot0=0x14046a110 / slot1=0x140324d70 /
     slot5=0x1401134b0 / slot6=0x14060cb90, and line 242 repeats the "slots 0-6, rebuild
     unlocated" framing. B's own line 267/268 (15:20) already carries the corrected
     values (slot0 0x1404616a0, slot1 0x140327dd0, slot120 rebuild), so the file is
     self-contradictory by last-wins only if a reader stops early; the shared
     symbols.txt winner per CONFLICTS row 162 is still B's older
     `c_vehicle_logic_slot_rebuild_and_collect` (E/J dissent recorded). J's last-wins
     lines already carry the correct binding (slot120 + pefile array, 15:07-15:16);
     no J change needed beyond recording here that B lines 206/219/223/242 should be
     dropped by the adjudicator in favour of B 267/268 + J lines. Similarly B lines
     280/281 ("zero static callers, sole xref reloc -- indirect only") for
     0x140549e00/0x14054a120 remain superseded by J 15:32 (direct E8 @0x140863123/155,
     0 qword / 0 DIR64). J cannot edit B's file.
  5. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (cmov+branch closed 15:45), Rings A/B (pow2/head==0), micro tree rings,
     load-request rings all stand unchanged. Findings here are validation + two
     adjudication settlements only.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time; definition-ring
    masking (pow2, head==0), wrap-once, Rings A/B masking stand.
  - Adjudication recommendations for the human (evidence in findings 2-4): (a) settle
    @0x1408e2360 for J `slot_array_resize_72` -- C's name encodes hex 0x48 misread as
    decimal (finding 2, raw bytes + caller strides); (b) settle @0x140394840 row 162
    with the B/J microprocessor slot120 name (B 267 + J adopted line agree; E dissent
    only); (c) drop B lines 206/219/223/242 slot values and B 280/281 reloc wording
    per finding 4. The remaining ~50 J-touching CONFLICTS rows were not re-sliced this
    session; the 14:44 list stands.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and the
  two adjudication settlements (findings 2-3) are now done. Remaining items are
  cross-lane/human only: (1) human/adjudicator: enter the overrides for the ~53
  J-touching CONFLICTS rows (14:44 list + findings 2/4 above, incl. row 162);
  (2) dynamic counts (B lane, Wine) if slot120/slot122/event-type-45/46/47 frequency
  ever gates a proposal. No further J sessions needed unless new B-lane ring evidence
  appears.
  Scratch: worker-J/scratch/session_20261209_1550/ (check_now.py/txt,
  giant_callees.txt, resize72_check.txt, caller_by_caller.txt).
  Symbols: symbols/SYMBOLS-J.txt (+2 lines: 0x1408e2360 RE-VERIFIED with hex/dec note,
  0x1407f6c10 ADOPTED G name); types: types/TYPES-J.h (unchanged).

## 2026-12-09 15:54 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:51), PROGRESS-B.md tail (15:20 rebuild/slot120 + state4/5 renames, 16 renames; B next step (1) "load-manager vtable" superseded J 15:32, (2) dynamic counts out of lane, (3) editor giant G-named J 15:51), SYMBOLS-J (308 data lines), TYPES-J.h (640 lines), REJECTED.txt (B/E/K only, no J line), CONFLICTS data current to 15:52 (H/D/G/B edited 15:51-15:52), binary sha256 unchanged d854d698...86e0. No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json (13,469 entries) + objdump slices grouped by afl.json over session_20261209_0008/objdump_all.txt for the B-15:20 helpers J had named differently (scratch/session_20261209_1552/: obj_strings.txt = 0x14032d590/0x14032d700, obj_names2.txt = 0x140393b10/0x140393c80/0x140393ea0/0x140394eb0/0x1405490e0/0x140917cc0, obj_scan.txt = 0x140392f80/0x140394140) + pefile cstr reads. Targets per 15:51 next steps: (a) SYMBOLS-J validation for lines added since 15:40, (b) settle the B-15:20 name collisions from raw slices instead of prose. BOTH DONE; J adopts B's corrected names where slices confirm them (findings 1-5). No new ring invariant (findings concern naming/dispatch only); FOCUS core remains closed.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 308 data lines before this session's +10 correction/adoption lines; 298 land exactly on afl.json entries. The 10 misses are duplicate lines for the 6 previously prologue-verified gap functions (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch @0x140228c00 x2, client_to_server batch @0x140234dd0 x2). No line at a wrong address or mid-function; REJECTED.txt has zero SYMBOLS-J lines. 41 duplicate groups (max 6: @0x140394840 rebuild history) are intentional last-wins lines. This session's 10 new lines are all afl-exact (verified: 5490e0/32d590/32d700/393b10/393c80/393ea0/394eb0/38fcf0/85f6a0/54ba40 all present).
  2. B's 15:20 NAMES CONFIRMED CORRECT, J ADOPTS (slice-verified, SYMBOLS-J +7 lines in findings 2a-2g):
     (a) @0x1405490e0 `vehicle_group_entry_read_write_xml` (supersedes J `vehicle_xml_entry_load_save`): head reads tag "vehicles" @0x140b92498 via 0x1408fe900 @0x140549128; mode [doc+0x20]==0 loads int [entry+0xc4] tag "id" @0x140b881f8 (@0x14054915d), str16 [entry+0x18] tag "edit_grid_id" @0x140b924d8 (@0x1405491cc); exactly 4 call sites, all in @0x140917cc0 `vehicle_group_data_read_write_xml` (tag "vehicle_group_data" @0x140b925d0 / "group" @0x140b72e54 at @0x140917cec/d60 — pefile cstr verified). J's field-by-field body description stands; only the name was generic.
     (b) @0x14032d590 `component_custom_name_and_children_load` (supersedes J `slot_120_rebuild_entry`): 54 direct call sites binary-wide (objdump grep) — a shared per-component post-creation load helper, not a slot120-only entry. Body: "custom_name" @0x140b694b0 into [comp+0xa8] (@0x14032d5f9), gated [rsi+0x24]==0 self-dispatches [this+0x3c0]+[this+0x3f8] (@0x14032d62a/636), then [rsi+0x20]==0 calls @0x14032d700, ==1 loops the flat ring @comp+0xb8 (div [rbx+0xc0] @0x14032d6b8) calling [elem+0x80] @0x14032d6d5. J's slot120-census facts (4 vtables) stand.
     (c) @0x14032d700 `microprocessor_logic_slots_xml_transfer` (NEW J line, first J name): tag "logic_slots" @0x140b69630 verified; exactly 1 direct caller binary-wide (@0x14032d64f).
     (d) @0x140393b10 `microprocessor_logic_file_register` (supersedes J `microprocessor_create_by_name_and_append`): NO dedup scan (contrast twin); kind dword [entry+0x228]=4 @0x140393bda, stamp [entry+0x210] @0x140393bec, appends to ring at owner+0x10 (grow resize8 @0x140393b8c, div-append @0x140393ba6), deferred enqueue @0x140393c3c, tail-calls rebuild_notify with kind byte=0/dword=4 (@0x140393c41/46). Sole caller scan @0x140392f80 @0x1403932a3 (path tag "data/microprocessors/" @0x140b72f00).
     (e) @0x140393c80 `microprocessor_logic_csv_register` (NEW J line): dedup ring at owner+0x28 by len@+0x220/memcmp@+0x218 (@0x140393cd6/ce8); hit with newer stamp updates [entry+0x210] @0x140393e79 then tail-jmps notify (kind=1/dword=3); miss allocs with kind=3 @0x140393dc6. Sole caller refresh callback @0x1403943d9.
     (f) @0x140393ea0 `microprocessor_logic_rebuild_notify` (supersedes J `microprocessor_build_definition`): 3 direct call sites (both registers + hit tail-jmp); root_reinit first (@0x140393ed3), then kind==4 name-load via 0x1401f1900, 0x140183bc0 @0x140393fac, on success builds XML doc + tag "microprocessor" @0x140b1bc10 via 0x14090cee0 @0x1403940a3. Presence-hash/notify, not a definition builder.
     (g) @0x140394eb0 `microprocessor_logic_finalize_flags` (NEW J line): 7 direct call sites; calls 0x140391620/3921c0/3923e0 on self+0x148, walks ring at self+0x260 with [elem vtable+0](elem,1) @0x140394f2e, sets bytes +0x448/+0x449 by type mask.
  3. NAME-ONLY ADOPTIONS (body evidence unchanged, SYMBOLS-J last-wins): @0x14038fcf0 adopts B `c_vehicle_logic_slot_owner_ctor` over J `microprocessor_tree_root_ctor` (real body 170B, afl 427B merged — J 15:03 finding 1 stands); @0x14085f6a0 adopts B `c_application_state_game_packet_dispatch` over J `scene_event_dispatch` (both describe the same 0xc4-case jump-table switch; J 15:00 caller/collider evidence stands, B's case-0x2d/0x2e direct-call evidence at @0x140863123/155 corroborates J 15:32). POLLER clause corrected: @0x14054ba40 line's trailing "state 3 writer still unlocated" superseded by J 15:33 finding 2 (5->3 parks @0x1405da8c5/@0x1405dd1da); name/body unchanged.
  4. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend (cmov+branch closed 15:45), Rings A/B (pow2/head==0), micro tree rings, load-request rings all stand. The register rings at owner+0x10/+0x28 (findings 2d/2e) grow via resize8 max(2cap,0x20) with div-append — standard pow2, heads only loaded; no new head writer.
  5. B-LANE RECONCILIATION: B 15:20's 16 checkpoint renames are all consistent with J slices where J had prior lines; the remaining B next steps (dynamic counts, editor-giant pseudocode) are out of J lane. The stale SYMBOLS-B slot lines 206/219/223/242 and reloc wording 280/281 were already recorded superseded at J 15:51 finding 4 — no new J evidence this session, no change.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time; definition-ring masking (pow2, head==0), wrap-once, Rings A/B masking stand. The register/notify/save-load helpers above are load/init-time (scan @0x140392f80 sole caller scene_init per B; refresh callback per-file) — no per-tick claim made.
  - Adjudication updates for the human: (a) J now CONCURS with B on @0x1405490e0/0x14032d590/0x140393b10/0x140393ea0/0x14038fcf0/0x14085f6a0 (finding 2-3, last-wins lines appended) — those rows should resolve adopt-B/J, leaving only E/A/F/I dissents where recorded; (b) first J lines for @0x14032d700/@0x140393c80/@0x140394eb0 adopt B names — no J-vs-B conflict minted there; (c) 15:51 adjudication list otherwise stands (resize72 row, rebuild row 162, B stale slot lines).

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and the B-name reconciliation (findings 2-3) are now done. Remaining items are cross-lane/human only: (1) human/adjudicator: enter the overrides for the ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 + this session's concurrences); (2) dynamic counts (B lane, Wine) if slot120/slot122/event-type-45/46/47 frequency ever gates a proposal. No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1552/ (obj_strings.txt, obj_names2.txt, obj_scan.txt; SYMBOLS-J validation inline).
  Symbols: symbols/SYMBOLS-J.txt (+10 lines: 4 name supersessions (5490e0/32d590/393b10/393ea0), 3 first J lines adopting B names (32d700/393c80/394eb0), 2 name-only adoptions (38fcf0/85f6a0), 1 poller evidence correction (54ba40)); types: types/TYPES-J.h (unchanged — no new struct evidence; register-ring headers at owner+0x10/+0x28 noted in finding 4 only).

## 2026-12-09 15:55 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:54; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail incl. new
  16:35 entry (builder state order settled: enqueue require-1 never violated; editor
  giant FUN_1407f6c10 classified as vehicle-editor slot12 input/selection handler;
  B next steps: (1) dynamic packet 0x2d/0x2e frequency + holder occupancy, (2) static:
  vehicle-editor slot7 mode-9 pass tail FUN_1407beb70 9 DIV-mod sites), SYMBOLS-J
  (318 data lines), TYPES-J.h (640 lines), REJECTED.txt (B/E/K only, no J line), and
  the parallel 15:45-15:54 J sessions (validation/matrix/selector/concurrency notes).
  No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json
  (list form, same as 14:44-15:54) + objdump_all slices/windows for the slot7 wrapper
  @0x1407eb410 / mode-9 body @0x1407beb70 (scratch/session_20261209_1555/, census
  inline). Targets per B 16:35 next step (2) static half: classify the slot7 mode-9
  DIV sites from the ring side. SOLVED (finding 2); no new ring invariant.
  NOTE: two parallel J sessions ran in the 15:45-15:54 window (15:45/15:46/15:49/
  15:51/15:54 entries) -- all read and reconciled; no conflict with this session.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 318 data lines (before this session's +3 lines);
     308 land exactly on afl.json function entries (13,469-entry list). The 10 misses
     are duplicate lines for the 6 previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2). No line at a wrong
     address; REJECTED.txt has zero SYMBOLS-J lines. This session's +3 lines:
     @0x1407eb410 is afl-exact (addr present; minaddr=maxaddr span 109B -- afl size
     field 182541 is bogus merged metadata, real body ends int3 @0x1407eb47d);
     @0x1407beb70 is a true gap function (documented in its line). 41 duplicate
     groups (max 6: @0x140394840 rebuild history) remain intentional last-wins lines.
  2. SLOT7 MODE-9 PASS CLASSIFIED FROM THE RING SIDE (B 16:35 next step 2 static
     half closed; agrees SYMBOLS-B:56/58 + GHIDRA-B:92/97, adopted as first J lines):
     wrapper @0x1407eb410 (109B): `cmp [self+0xe7c],9` @0x1407eb41a; ==9 tail-jmps
     mode-9 pass with rcx=self+0x2760 @0x1407eb429-43a; else calls
     render_context_build_into_owned_slot @0x1407e0530 then tail-jmps the normal
     render pass @0x1407eb478. Mode-9 body @0x1407beb70 (gap fn, NOT in afl; entry
     after int3 pads @0x1407beb6c-6f, ret @0x1407c0d6b, int3 pad to next fn
     @0x1407c0d70; ~2,055 insns, 99 calls): GL setup (glViewport from
     [app+0x8f0/0x8f4], FUN_1401be190, glDisable 0xb71), gated on
     `[subobj+0x108]==0x13` @0x1407bebce (jne skips to @0x1407c0c8b tail), else
     read-only ring walks. DIV census: 32 sites (24x `div [cap]`, 8x `div r11d`
     where r11d=[r15+0x40] loaded @0x1407bee90/0x1407bf95f et al. -- same ring
     cap in a register). Every site is the `(head+idx)%cap` slot computation over
     headers {entries@[r13+0x228]/cap@[+0x230]/head@[+0x234],
     entries@[r15+0x38]/cap@[+0x40]/head@[+0x44],
     entries@[r15+0x20]/cap@[+0x28]/head@[+0x2c],
     entries@[r13+0x160]/cap@[+0x168]/head@[+0x16c],
     entries@[rdi+0x1a8] stride 0x98 @0x1407c0cab} (spot-checked windows:
     @0x1407bee6e, @0x1407bf3d8, @0x1407bf66b, @0x1407bf923, @0x1407c015e,
     @0x1407c0428, @0x1407c0556, @0x1407c0cab -- all add head then div by cap,
     load entries+slot*stride). ZERO stores to any head field ([.+0x234]/[.+0x44]/
     [. +0x2c]/[.+0x16c]/[.+0x1ac] census: the only [. +0x44] hits are stack locals
     [rsp+0x44]/[rbp+0x44]) and ZERO resize calls in the body -- a pure read-only
     consumer. B's "9 DIV-mod ring sites" count (pseudocode-level) and this
     session's objdump 32-site census describe the same body (B counted distinct
     pseudocode `%` expressions; objdump counts every emitted div incl. register
     forms). No new head writer; editor slot7 rings keep the (head+i) term.
  3. B 16:35 INTERFACE RECONCILED (no new J evidence beyond finding 2): B's
     builder-order settlement (enqueue sets state=2 immediately after require-1;
     builders' state-3 writes are 5->3 retry parks gated ==5) AGREES with J 15:33
     findings 1-2 (poller 2->4 @0x14054bab7, parks @0x1405da8c5/@0x1405dd1da);
     TYPES-B.h correction noted, TYPES-J.h already carries the park semantics.
     B's slot12 classification (FUN_1407f6c10 input/selection, O(n^2) dedup) agrees
     J 15:51 finding 3 (adopted G name; B's checkpoint rename
     c_game_state_vehicle_editor::slot_12_large_dispatch adopted in SYMBOLS-B:290).
     No J-vs-B conflict minted this session; J's +3 lines adopt B names where
     slices confirm them (same pattern as 15:54).
  4. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (cmov+branch closed 15:45), Rings A/B (pow2/head==0), micro tree rings,
     load-request rings all stand unchanged. Findings are validation + one
     read-only-consumer classification only.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time; definition-
    ring masking (pow2, head==0), wrap-once, Rings A/B masking stand. The slot7
    mode-9 DIVs are editor-render reads over editor-owned rings (heads never
    written here); any masking there would still need those rings' construction
    provenance (editor subobject rings at +0x2760, not censused) -- do NOT propose
    masking for them on this evidence. Editor-action-time only in any case (slot7
    render per editor frame, not sim tick).
  - Adjudication unchanged (14:44 list + row 162 + 15:51/15:54 concurrences stand;
    new lines adopt B names for @0x1407eb410/@0x1407beb70 where B/GHIDRA-B already
    agree -- those rows should resolve adopt-B/J if they ever conflict with D's
    slot7 render name, which agrees on body).

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and
  the slot7 mode-9 classification (finding 2, B 16:35 static next step) are now
  done. Remaining items are cross-lane/human only: (1) human/adjudicator: enter the
  overrides for the ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings
  2/4 + 15:54 concurrences); (2) dynamic counts (B lane, Wine) if slot120/slot122/
  event-type-45/46/47 frequency, holder+0xca0 occupancy, or vehicle-load wall time
  ever gates a proposal. No further J sessions needed unless new B-lane ring
  evidence appears.
  Scratch: worker-J/scratch/session_20261209_1555/ (census inline in entry text;
  objdump windows from scratch/session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+3 lines: 2 adopt-B first lines @0x1407eb410/
  @0x1407beb70 + 1 CORRECTION on the @0x1407eb410 line's afl parenthetical);
  types: types/TYPES-J.h (unchanged -- no new struct evidence; mode-9 ring headers
  at subobj+0x228/+0x38/+0x20/+0x160 noted in finding 2 only).

## 2026-12-09 15:56 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:55; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail (16:35
  entry: slot7 mode-9 DIV sites unclassified; B next step (2) static half was that
  classification), SYMBOLS-J (321 data lines before this session), TYPES-J.h (640
  lines), REJECTED.txt (B/E/K only, no J line). No REA/Ghidra (light worker).
  Method: objdump slices grouped by scratch/afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`), fresh div/lea censuses
  (scratch/session_20261209_1556/). Targets per 15:55 next steps: (a) SYMBOLS-J
  validation for lines added since the 15:54 check, (b) the 15:55 caveat "mode-9
  rings' construction provenance (editor subobject rings at +0x2760, not censused)
  -- do NOT propose masking there". BOTH DONE; (b) SOLVED in favour of masking
  (finding 2).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 321 data lines (before this session's +5 lines);
     310 land exactly on afl.json entries. The 11 misses are duplicate lines for the
     7 previously prologue-verified gap functions (editor_preview twins
     @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2,
     lua_press_button @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70 x1 -- the last
     was added at 15:55, first J count of it as a miss, prologue-verified then).
     No line at a wrong address; REJECTED.txt has zero SYMBOLS-J lines. This
     session's +5 lines are all afl-exact (0x1407ba570/1319B, 0x1403916f0/701B,
     0x140391b10/758B, 0x14038daf0/347B, 0x1408f4750/95B). Binary sha256 unchanged
     d854d698...86e0 (verified this session).
  2. MODE-9 RING PROVENANCE SOLVED -- the rings ARE the microprocessor tree root's
     rings, pow2/head==0 (15:55 caveat discharged): slot7 wrapper
     @0x1407eb410 passes rcx = self(editor)+0x2760 (add rcx,0x2760 @0x1407eb429,
     tail-jmp @0x1407eb43a); mode-9 homes r13=rcx @0x1407bebb2. The editor preview
     subobject ctor `vehicle_editor_preview_subobj_ctor` @0x1407ba570 (1319B,
     indegree 1; sole caller @0x1407cc88f rcx=lea [editor+0x2760]) zeroes subobj
     headers (+0x00..0x38 incl. str16 resets @+0x40 via 0x14017b550 x3), sets mode
     dwords [sub+0x108/+0x10c/+0x110]=1 (@0x1407ba642-658 -- the field mode-9 gates
     on ==0x13 @0x1407bebce), and calls root ctor 0x14038fcf0 on lea [sub+0x118]
     @0x1407ba66a. Mapping (root at sub+0x118; node at root+0x78):
     mode-9 ring at sub+0x160 = root+0x48 (entries@+0x160/cap@+0x168/head@+0x16c/
     count@+0x170, div @0x1407bf923); sub+0x228 = root+0x110 = node+0x98 ring1
     (cap@+0x230/head@+0x234/count@+0x238, divs @0x1407bee6e/@0x1407c015e);
     sub+0x240 = root+0x128 = node+0xb0 ring2 (cap@+0x248/head@+0x24c/count@+0x250,
     div @0x1407c02ae). Root ctor zeroes root+0x48 ({buf=0,qword cap+head=0}
     @0x14038fda9-db3) and node ctor 0x14038fea0 zeroes node rings
     ({buf=0,qword cap+head=0} @0x14038fed7-eda / eed-10 / eff-10) incl. ring3 at
     sub+0x258 (0 hits in mode-9 -- not walked there). Elements are ptrs to factory
     objs (0x1403919b0 family; per-type ctors e.g. 0x14038daf0/0x14038dd80 zero elem
     rings at elem+0x20 {entries@+0x20/cap@+0x28/head@+0x2c/count@+0x30} and
     elem+0x38 {entries@+0x38/cap@+0x40/head@+0x44/count@+0x48} incl. heads=0,
     @0x14038db1f-32). Appends: link/prune func `microprocessor_logic_link_and_prune`
     @0x1403916f0 (701B) grows the root+0x128 ring via resize8 max(2cap,0x20)
     (cmovb @0x140391965, call @0x14039196b) + div-append @0x140391985 (head only
     loaded [rsi+0xc] @0x140391977); generic append helper `slot_ptr_array_append_init`
     @0x1408f4750 (95B, indegree 1226) does the identical grow (cmovb @0x1408f477a) +
     div-append @0x1408f4797, used e.g. @0x1407bacef (rcx=lea [rdi+0x30] embedded ring
     header in editor init 0x1407baaa0). Removals: `microprocessor_logic_find_and_unlink`
     @0x140391b10 (758B) tail-shrinks cap/2 via resize8 @0x140391de4 when
     count<cap/2 && cap>0x20 (@0x140391dd3-de4, free-if-empty @0x140391dca);
     `slot_array_remove_at` @0x1408c65d0 (dtor [elem+0x20], wrap-aware shift-left,
     free-if-empty/shrink) is called on root+0x110 @0x140391bcc (lea [rsi+0x110]).
     Clears (root_reinit @0x14038ffb0 via 0x1408c6690/0x1408c6500) free elems+array
     and zero headers. ZERO nonzero-head stores in any of these slices (heads only
     loaded). CONSEQUENCE: mode-9 root/elem rings are pow2-or-0 caps with head==0
     under every observed mutation (ctor/grow/remove-shrink/clear) -- masking
     (slot&(cap-1)) with the head term retained is valid in the mode-9 pass, subject
     to the usual count==0 guard (mode-9 gates counts, e.g. cmp [r15+0x48],0
     @0x1407bf3ab / cmp [r13+0x170],0 @0x1407bf8f6). This supersedes the 15:55
     "do NOT propose masking there" caution.
  3. MODE-9 DIV CENSUS REPRODUCED (15:55 finding 2 stands): 32 div sites in
     @0x1407beb70 (24x div [cap], 8x div r11d where r11d=[elem+0x40] cap loaded
     @0x1407bee90 etc.), all (head+idx)%cap over the headers in finding 2 plus the
     app-ctx tail ring at [rdi+0x1a0] (div [rdi+0x1a8] @0x1407c0cab, stride 0x98,
     [rdi+0x218] store -- rdi=[rbp-0x40]=rdx app ctx, NOT the subobj; its provenance
     is the app object, not censused here, recorded so the 32-count is not
     overclaimed as subobj-only: 31 subobj/elem divs + 1 app-ctx div). Zero head
     stores / zero resize calls in mode-9 itself (read-only consumer, as 15:55).
     The 0x1407c9760 tail-jmp in editor init (subobj reset path) has 0 divs and 0
     resize8 in its 2333B extent (afl-exact) -- no additional writer there.
  4. NO OTHER NEW RING INVARIANT: definition rings (head==0, pow2), generic
     pop/prepend (cmov+branch closed 15:45), Rings A/B (pow2/head==0), micro tree
     rings (now including the editor-embedded root), load-request rings all stand
     unchanged. The mode-9 app-ctx tail ring (finding 3) is the only provenance
     left explicitly uncensused.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping update for B/human (supersedes 15:55 caution):
    slot7 mode-9 DIVs run over pow2/head==0 rings (finding 2), so wrap-once /
    masking is safe there on the same terms as definition rings; the win is
    editor-render only (mode==9 preview pass), not sim tick. Modular probes
    load-time; definition-ring masking, wrap-once, Rings A/B masking stand.
  - Sizing unchanged: mode-9 runs once per editor frame in mode 9; no frequency
    claim made without dynamic counts (B lane).

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and
  mode-9 provenance (findings 2-3) are now done. Remaining items are cross-lane/
  human only: (1) human/adjudicator: enter the overrides for the ~53 J-touching
  CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54 concurrences); (2) dynamic
  counts (B lane, Wine) if slot120/slot122/event-type-45/46/47 frequency, holder
  occupancy, or mode-9 editor-frame cost ever gates a proposal; (3) optional: app-ctx
  tail-ring provenance ([rdi+0x1a0] in mode-9) only if that pass is pursued. No
  further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1556/ (obj_1407ba570_real/14038fcf0_
  rootctor/14038fea0_nodector/1403916f0/140391b10/1403919b0_factory/14038daf0_
  elemctor/1408f4750_append8/1407eb410_wrapper/1407beb70.txt).
  Symbols: symbols/SYMBOLS-J.txt (+5 lines: preview subobj ctor, link_and_prune,
  find_and_unlink, elem_ctor_108, append_init);
  types: types/TYPES-J.h (pw_j_vehicle_editor_preview_subobj appended).

## 2026-12-09 16:02 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 15:56; FOCUS core
  closed there with one explicit leftover: the mode-9 app-ctx tail ring at
  [rdi+0x1a0]), PROGRESS-B.md tail (15:59: mode-9 caps pow2 by uniform idiom with
  subobj+0x160/+0x240 + timing-ring grow caveats; bullet step closed; ptr_ring_erase_at_index
  @0x14089d9a0 census), SYMBOLS-J (328 lines incl. header), TYPES-J.h (661 lines),
  REJECTED.txt (B/E/K only, no J line), binary sha256 unchanged d854d698...86e0
  (verified this session). No REA/Ghidra (light worker). Method: SYMBOLS-J
  re-validation vs scratch/afl.json (same list-form method as 14:44-15:56) +
  objdump_all windows over session_20261209_0008/objdump_all.txt (2.7M insns)
  for the app-ctx timing ring (scratch/session_20261209_1600/; slices inline).
  Targets per 15:56 next step (3): app-ctx tail-ring provenance ([rdi+0x1a0]
  in mode-9). SOLVED as far as the ring side can take it (findings 1-3); the one
  clause that stays open is named, not papered over (finding 3).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 326 data lines (before this session's +2 lines);
     315 land exactly on afl.json entries (13,469-entry list). The 11 misses are
     duplicate lines for the 7 previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630 lines 128-129,
     shape_template_table_init @0x140083ef0 x2, lua_press_button @0x1405b2200 x2,
     server_to_client batch @0x140228c00 x2, client_to_server batch @0x140234dd0 x2,
     mode9 pass @0x1407beb70 line 322). This session's +2 lines are afl-exact
     (@0x1401db170 642B, @0x1401ddbb0 1509B -- verified in afl). No line at a wrong
     address; REJECTED.txt has zero SYMBOLS-J lines.
  2. APP-CTX TAIL RING IDENTIFIED -- it is the app-level TIMING/PROFILER ring
     (0x98-stride entries), not a mode-9 subobject ring (15:56 leftover (3) closed):
     the mode-9 tail runs on BOTH entry paths (gate miss jne @0x1407bebd6 -> tail
     @0x1407c0c8b, and fall-through after the heavy body): `inc [rdi+0x298]`
     @0x1407c0c90 (depth counter, the ONLY `inc [.+0x298]` binary-wide), head
     eax=[rdi+0x1ac]+8, `div [rdi+0x1a8]` @0x1407c0cab, `imul r8,rcx,0x98`,
     entry ptr stored to the stack array [rdi+rcx*8+0x218] @0x1407c0cc5, then
     per-entry timestamp append capped at [entry+0x90]<8 (@0x1407c0ce3 inc
     [rax+0x90] @0x1407c0d47, mirror store @0x1407c0d31) and depth dec. rdi here
     is the slot7 rdx (app ctx: [rdx+0x8f0]/[rdx+0x8f4] viewport @0x1407beb93-9d,
     [rdi+0x298] frame counter inc'd @0x1407c0c90) threaded unchanged through
     wrapper @0x1407eb410 (rsi=rdx @0x1407eb421, restored @0x1407eb430 before the
     mode-9 tail-jmp @0x1407eb43a). Header = {entries@[app+0x1a0],
     cap@[app+0x1a8], head@[app+0x1ac], count@[app+0x1b0]} (count at +0x1b0 per
     drain cmp [rbx+0x1b0] @0x140742172; the +0x298 depth is a SEPARATE field,
     not the ring count -- do not conflate). Consumers slice-verified, all
     read-only over the header: timing_ring_collect_names @0x1401ddbb0
     (div @0x1401ddc5b, imul 0x98, copies [entry+0xc] len / [entry+0x8] mirror),
     timing_ring_fold_entries @0x1401db170 (3x div @0x1401db21c/275/2ac, diffs
     entry qwords +0x10/+0x18 vs [app+0x2a0] @0x1401db296/2cf; sole caller
     @0x1401dd8a8 rdx=rsi(app)), and fcn.1407adf10 @0x1407ae1b0 (imul 0x98,
     [entry+0x2a0]/[entry+0x2b8] pair in the same entry). Drain/clear shape at
     fcn.140741cf0 (stride 0x38 there -- a DIFFERENT ring instance sharing the
     +0x1a0 offsets; not claimed as the timing ring): free array, zero
     entries/cap/head/count @0x1407421d0-1de.
  3. PROVENANCE NEGATIVE, STATED PLAINLY (no masking claim for this ring): all 6
     resize152 (0x1408e4060) call sites were windowed this session
     (@0x1401ac82a/@0x14042df5e/@0x140670b1d/@0x140670c7d/@0x140675853/
     @0x1408bb7f6) -- NONE feeds lea [.+0x1a0] (bases are header pointers
     rbx/rdi/[rdi+0x18]/[rsi+0x540]-style, other objects). Zero stores to
     [reg+0x1ac] attach to this header in any slice (the 28 binary-wide
     [.+0x1ac] stores are other structs/floats; the drain zero above is the
     only header write shape seen). No ctor zeroing the {+0x1a0,+0x1a8,+0x1ac,
     +0x1b0} quadruple on the app object was located (69 DWORD stores to
     [+0x1a8] triaged as other structs). CONCLUSION REVERSED FROM B 15:59's
     uniform-idiom inference for F7: the timing ring's caps are NOT proven
     pow2 by this evidence -- mask only the 15:56-proven subobj/elem rings;
     keep div (or wrap-once) on the F7 timing DIV @0x1407c0cab until its
     grower is found. Heads are only LOADED by every verified consumer, so
     wrap-once remains valid there.
  4. ENTRY98 partial layout recorded in TYPES-J.h comment (name str16-ish
     @+0x00/+0x08/+0x0c, timestamp qwords @+0x10/+0x18..., count @+0x90 max 8).
     No other new struct; SYMBOLS-J +2 lines (the two timing consumers above,
     first J names; raw names are descriptive-generic, not class-bound).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping update for B/human (corrects B 15:59 finding 3's
    F7 clause): mode-9 masking stays UNBLOCKED for F1/F2/F3/F6 (15:56-proven
    subobj/elem rings), but F7 (timing ring @app+0x1a0, finding 3) must keep
    div/wrap-once -- its grower was not found and must not be assumed pow2.
    B 15:59 next step (2a) "grow-verify the timing ring @app+0x1a0" is now
    answered negatively from the J side (6 resize152 sites, none feeds it).
  - Sizing unchanged: modular probes load-time; definition-ring masking (pow2,
    head==0), wrap-once, Rings A/B masking, micro tree-ring pow2 stand.
  - Adjudication unchanged (14:44 list + row 162 + 15:51/15:54 concurrences stand).

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and
  the app-ctx timing-ring provenance (findings 2-3) are now done. Remaining items
  are cross-lane/human only: (1) human/adjudicator: enter the overrides for the
  ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54
  concurrences); (2) dynamic counts (B lane, Wine) if slot120/slot122/event-type-
  45/46/47 frequency, holder occupancy, or mode-9 editor-frame cost ever gates a
  proposal. No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1600/ (syms_append.txt; census windows
  inline in entry text over scratch/session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+2 lines: timing_ring_fold_entries,
  timing_ring_collect_names); types: types/TYPES-J.h (pw_j_timing_entry98
  comment appended -- no struct body, partial layout only).

## 2026-12-09 16:10 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:02; FOCUS core
  closed there with one explicit leftover: the F7 app timing ring grower),
  PROGRESS-B.md tail (16:00 mode-9 pow2 closure + dup-copy deprioritized; 16:06
  no-boundary residual closed + slot7 non-mode-9 classified + mode9 subobj ctor
  named; 16:08 create helpers + mirror lookup + mode8 gizmo + placement test),
  SYMBOLS-J (328 data lines before this session), TYPES-J.h (674 lines),
  REJECTED.txt (B/E/K only, no J line), binary sha256 unchanged. No REA/Ghidra
  (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json + objdump
  slices/windows over session_20261209_0008/objdump_all.txt (2.7M insns; no fresh
  `aaa`), scratch/session_20261209_1610/ (slice.py, check.py, obj_*). Targets per
  16:02 next step (3): F7 timing-ring provenance. SOLVED (finding 2) -- B's 16:00
  conclusion was right, its stated mechanism (resize8 census) was not; corrected
  with the actual grower, and B's 16:06/16:08 editor names adopted where slices
  confirm them (findings 3-4).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 328 data lines (before this session's +8 lines);
     317 land exactly on afl.json entries. The 11 misses are duplicate lines for the
     7 previously prologue-verified gap functions (editor_preview twins
     @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2,
     lua_press_button @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70). This session's
     +8 lines: 7 afl-exact (@0x1401ac7e0/209B, @0x140807ad0/5778B, @0x14080c5c0/3926B,
     @0x1407fc1c0/1015B, @0x1407ba4a0/204B, @0x14038e320/2955B, @0x1407ba570/1319B) +
     @0x1407e57d0 gap (prologue `rex push rbp` @0x1407e57d0 verified after a bad pad
     byte @0x1407e57cc; sole caller is the slot7 wrapper tail-jmp, 0 direct callers).
     No line at a wrong address; REJECTED.txt has zero SYMBOLS-J lines.
  2. F7 TIMING-RING GROWER FOUND -- CORRECTS J 16:02 finding 3's mechanism, AGREES
     with B 16:00's conclusion via a different route. The timing ring is a T152
     (0x98) ring, so its grower cannot be resize8 @0x1408e2260 (B's 16:00 census
     subject) -- it is `timing152_ring_append_init_batch` @0x1401ac7e0 (209B,
     indegree 4): loops edx=n times, grow-if-full via slot_array_resize_152
     @0x1408e4060 with newcap=max(2cap,0x20) (`lea edx,[r8+r8]` + `cmp 0x20` +
     `cmovb edx,r14d` r14d=0x20 @0x1401ac81c-27, call @0x1401ac82a), count++ store
     [rbx+0x10] @0x1401ac838, slot=((head-1)+count)%cap div @0x1401ac844, entry =
     entries+slot*0x98 @0x1401ac849, init str16@+0x00 (pw_str_reset_empty
     0x14017b550 @0x1401ac862, reserve 1 @0x1401ac873, memcpy "" @0x140ae18ee) +
     count dword [entry+0x90]=0 @0x1401ac88e. ALL FOUR call sites feed
     lea [reg+0x1a0]: gap @0x14027d58d (n=1, rcx=rbx=rdx+0x1a0), @0x140839af6
     (n=0), @0x1408497e2 (n=0xa), @0x14086e1e2 (n=3) -- each immediately followed
     by 0x1401aca10 (131B: lea [rcx+0x28] guard @0x1401aca24, drop-oldest cap
     check @0x1401aca68) -- i.e. append-batch then prune. This is exactly the
     lea-site the 16:02 negative missed: it searched resize152 calls for a lea
     [.+0x1a0] in a short window, but the helper takes the ring as a generic rcx
     (rbx=rcx @0x1401ac7f4) and the lea lives at the CALLER. The other resize152
     sites (@0x14042df57 leaf [rdi+0x18], @0x140670ad1/@0x140670c31 setcap-style
     next-pow2 grows feeding [rdi+0x420]/[rdi+0x540], helper @0x1408bb7d0) are
     other T152 rings, not the timing ring -- B's 16:00 "170 doubling + 17 halve
     + 32 residual" resize8 census says nothing about F7 either way. CONSEQUENCE:
     F7 caps are pow2-or-0 (grow max(2cap,0x20) from ctor-zero; no shrink writer
     observed for this ring -- the 0x1401aca10 prune does not shrink cap in its
     slice, mode-9 only reads). Masking (&(cap-1), head term retained) is valid
     on F7 on the same terms as F1/F2/F3/F6. J 16:02 finding 3's "must keep div"
     caution is SUPERSEDED, and B 16:00/16:06's "F7 proven" conclusion is now
     J-verified by the correct grower. TYPES-J pw_j_timing_entry98 comment
     corrected in place (grower NOT found -> SOLVED).
  3. B 16:06/16:08 EDITOR NAMES ADOPTED (slice-confirmed, SYMBOLS-J +6 lines +
     1 correction): vehicle_editor_create_from_selection_full @0x140807ad0 (5778B;
     2 direct callers @0x1407f55e1/@0x140800ca6 -- B cites slot9+slot20, J confirms
     the 2 E8s; head ad0 prologue + [rcx+0x1308/1300/12f8] anchor reads verified),
     vehicle_editor_create_component_and_place @0x14080c5c0 (3926B; sole direct
     caller @0x14080259c), vehicle_editor_mirror_target_lookup @0x1407fc1c0
     (1015B; mulss 0x140bb403c @0x1407fc25e x3-stacked snap verified; 3 call lines),
     vehicle_editor_slot7_render_pass @0x1407e57d0 (gap; glViewport @0x1407e5889,
     timing push 0x1401ac940(lea [app+0x1a0],7) @0x1407e58c6 -- the timing ring
     is pushed/popped by the NON-mode9 slot7 pass too, corroborating finding 2's
     app-level (not subobj) placement), vehicle_editor_entry_ring_append_with_cap
     @0x1407ba4a0 (tail re-verified: destroy-oldest @0x1407ba4cc, shrink cap/2
     @0x1407ba50e, grow cmovb @0x1407ba537, push div @0x1407ba554; 8 direct call
     sites objdump -- B cited 5 procedure_callers, no conflict), and
     microprocessor_logic_component_create @0x14038e320 (2955B; 5 direct callers).
     vehicle_editor_mode9_subobject_ctor @0x1407ba570 adopts B's name over J's
     vehicle_editor_preview_subobj_ctor (last-wins correction line; J's head-zeroing
     + root-ctor evidence at @0x1407ba5a1-623 re-verified this session).
  4. NO NEW RING INVARIANT beyond finding 2: definition rings (head==0, pow2),
     generic pop/prepend (cmov+branch closed 15:45), Rings A/B (pow2/head==0),
     micro tree rings, load-request rings, mode-9 subobj/elem rings, and now F7
     all stand with heads==0-or-loaded-only and pow2 caps under every observed
     mutation. B's 16:08 placement-test O(|A|*|B|) verdict (adopted names only,
     body not re-sliced) is editor-action-time and out of lane.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping update for B/human (supersedes J 16:02 caution):
    F7 joins F1/F2/F3/F6 -- all 32 mode-9 DIVs incl. F7 @0x1407c0cab may use
    wrap-once/masking (finding 2). Priority remains LOW (editor mode==9 preview
    pass). Modular probes load-time; definition-ring masking, wrap-once, Rings A/B
    masking stand. B's mode-9 + slot-7 mask proposal (16:06) is now J-verified on
    every ring it names; the 32-site resize8 residual B closed at 16:06 is moot for
    F7 (wrong resize -- F7 is T152), but the conclusion survives on finding 2.
  - Adjudication updates: J now CONCURS with B on @0x140807ad0/@0x14080c5c0/
    @0x1407fc1c0/@0x1407e57d0/@0x1407ba4a0/@0x14038e320/@0x1407ba570 (finding 3,
    last-wins lines appended) -- those rows should resolve adopt-B/J. The 14:44
    list + row 162 otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and
  the F7 grower (finding 2) are now done. Remaining items are cross-lane/human
  only: (1) human/adjudicator: enter the overrides for the ~53 J-touching
  CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10 concurrences);
  (2) dynamic counts (B lane, Wine) if slot120/slot122/event-type-45/46/47
  frequency, holder occupancy, or mode-9 editor-frame cost ever gates a proposal.
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1610/ (slice.py, check.py,
  obj_140807ad0/14080c5c0/1407fc1c0/1407ba570/14038e320/1407ba4a0.txt; resize152
  + timing windows inline in entry text over objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+8 lines: timing152 append helper NEW, 6 B-name
  adoptions, mode9 ctor correction); types: types/TYPES-J.h (pw_j_timing_entry98
  grower comment corrected, body unchanged).

## 2026-12-09 16:13 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:10; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail (16:00
  mode-9 pow2 closure, 16:06 no-boundary residual closed + slot7 non-mode-9
  classified, 16:08 create helpers + mirror lookup + mode8 gizmo + placement
  test, 16:11 mode-8 optional call + editor slot21/slot22 + placement O(|A|*|B|)
  test -- renames 0x1407f00b0/0x140813870/0x140813d60/0x14080ae40/0x140805230/
  0x1408e15a0), SYMBOLS-J (336 data lines before this session), TYPES-J.h,
  REJECTED.txt (B/E/K only, no J line), CONFLICTS.md header (15:01 snapshot).
  Binary sha256 d854d698...86e0 verified unchanged. No REA/Ghidra (light worker).
  Method: SYMBOLS-J re-validation vs scratch/afl.json (same list-form method as
  14:44-16:10) + objdump slices grouped by afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`), scratch/
  session_20261209_1613/ (check.py, slice.py, obj_*). Targets per 16:10 next
  step: "No further J sessions needed unless new B-lane ring evidence appears"
  -- B 16:11 IS new B-lane ring evidence (editor placement/mode-8 rings), so
  this session ring-verifies it and closes B 16:11's static next-step
  candidates (2a gadget submitter, 2b Phase-B gate) from the J side. DONE.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 336 data lines (before this session's +11
     lines); 324 land exactly on afl.json entries (13,469-entry list). The 12
     misses are duplicate lines for the 7 previously prologue-verified gap
     functions (editor_preview twins @0x1408834f0/0x140883630, shape_template_
     table_init @0x140083ef0 x2, lua_press_button @0x1405b2200 x2,
     server_to_client batch @0x140228c00 x2, client_to_server batch
     @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7 render pass @0x1407e57d0
     -- the last two counted written-lines not distinct functions; 324+12=336).
     No line at a wrong address; REJECTED.txt has zero SYMBOLS-J lines. B 16:11's
     6 renames are all afl-exact addresses (0x140813870 slot21 27B indegree 0,
     0x140813d60 slot22 45B indegree 0, 0x14080ae40 1825B indegree 2,
     0x140805230 4046B indegree 7, 0x1408e15a0 300B indegree 100; 0x1407f00b0 is
     a try-block afl parent with bogus merged size, real extent 1568B verified
     below). This session's +11 lines: 7 afl-exact + 0x1408e5170 (270B) +
     helpers @0x140810ab0 (446B indegree 20) / @0x14080b700 (715B indegree 3) /
     @0x14031f9f0 (25B indegree 1) / @0x140471180 (469B indegree 35).
  2. B 16:11 EDITOR NAMES SLICE-CONFIRMED, J ADOPTS (SYMBOLS-J +6 lines +
     1 NEW resize line + 4 NEW helper lines):
     (a) @0x1407f00b0 vehicle_editor_mode8_facing_gizmo_pass: J extent census
     over objdump_all confirms 1568B (entry @0x1407f00b0 to ret @0x1407f06cf,
     312 insns; afl entry is the try.131 merged parent). Single ring DIV in
     extent: div [rsi+0x13b8] @0x1407f0230 with head eax=[rsi+0x13bc] @0x1407f0214
     + idx r13d @0x1407f0227, entries r15=[rsi+0x13b0] @0x1407f021e, stride 0x18
     (lea r14,[rdx+rdx*2] @0x1407f0236). count compares at [rsi+0x13c0] @0x1407f016e/
     060a. Parent matrix *(editor+0x13c8) @0x1407f0107/0246. ZERO resize calls,
     head only loaded. Sole callee of interest gadget submitter @0x140810ab0
     @0x1407f0602 (finding 3). Read-only consumer of the editor+0x13b0 placement
     ring (finding 4).
     (b) @0x140813870 slot_21_is_ready (27B): cmp byte [rcx+0xe11],0 @0x140813870;
     mov rax,[rcx+0xe50] @0x140813879; cmp dword [rax],1 @0x140813880; ret 1 iff
     both. @0x140813d60 slot_22_set_transform_buffers (45B): movsd [rdx]->[rcx+0xfac]
     + dword [rdx+8]->[rcx+0xfb4] @0x140813d60-74; second buffer [r8]->[rcx+0xfb8]/
     [rcx+0xfc0] @0x140813d6f-86. Both zero callees, virtual slots only.
     (c) @0x14080ae40 vehicle_editor_placement_overlap_test (1825B): callees
     0x1409d9728 x11 (quantize), octree_cell_lookup 0x1408e15a0 x2 @0x14080b1ab/
     4d8, gate helpers 0x14031f9f0 @0x14080b1f3 + 0x140471180 @0x14080b227 (finding
     3). Zero div/resize in body; both phases early-out 1 on first octree hit.
     (d) @0x140805230 vehicle_editor_placement_rebuild_and_validate (4046B):
     frees editor+0x13b0 ring @0x140805270 (crt_aligned_free); overlap @0x14080540d;
     octree lookup/insert pairs @0x140805586/606 + @0x1408058c0/94d; gate
     @0x140805750; stack-ring appends finding 4. 33 calls total in J slice.
     (e) @0x1408e15a0 octree_cell_lookup (300B): *node==0->0 @0x1408e15b3;
     depth==1->*node @0x1408e15c8; half=depth/2 sar @0x1408e15eb; child bits
     (z>=mid?0x20:0)|(y>=mid?0x10:0)|(x>=mid?8:0) cmovge @0x1408e163c/43/5c +
     clamp-to-cell cmovl @0x1408e1672/7f/8a; recurse @0x1408e1692. Shared helper,
     not a ring: no head/cap fields. @0x1408e16d0 octree insert (334B, indegree 9)
     sliced for completeness, not symbolled this session.
  3. B 16:11 STATIC NEXT-STEP (2a)/(2b) CLASSIFIED FROM THE J SIDE:
     (2a) Gadget submitter @0x140810ab0 NEW J line vehicle_editor_gadget_submit
     (446B): add rcx,0x948 @0x140810b0a then call 0x140685010 @0x140810b17
     (rcx=editor+0x948 subobj); loops [r14] gadget list ([rcx+0x10] count
     @0x140810b26, 0x48-stride entries lea r8,[rax+rax*8] @0x140810b56, word gate
     [r9+r8*8+0x40] @0x140810b5a), calls 0x140179da0 @0x140810bbd per hit. Zero
     div/resize. Per-entry cost = one list scan + submit helper call; B's "x14
     sites in slot7_render_pass tail" count was not re-censused (out of lane) --
     indegree is 20 binary-wide (afl). Editor-action-time only.
     (2b) Phase-B gate @0x14080b700 NEW J line vehicle_editor_placement_phaseB_gate
     (715B, indegree 3): float3 transform from editor+0xcc0/+0xcc8/+0xcb8 doubles
     @0x14080b74d-66 scaled by 0x140bb4728 const, gated call [rax+0x288] @0x14080b7ce
     (shared slot81 bbox-min getter 0x14032b3e0 family) on [rdx] comp. Zero div/
     resize/direct calls in slice. The O(components) cost lives in the driver's
     caller loops, not inside this gate (one transform + 1 vcall per call).
     Phase-2 gate helpers named NEW: @0x14031f9f0 component_def_flags_test_40_80
     (25B: mov rax,[rcx+0x2b8] @0x14031f9f0; test al,0x40 ja @0x14031f9f9->ret1
     @0x14031fa06; test rax,0x80 ja @0x14031fa01->ret1; else ret0 @0x14031fa03) and
     @0x140471180 definition_ring_find_definition_by_name_ci (469B: ring at rcx+0xf8/0x100/0x104/0x108 div @0x1404711d5, names lowercased before memcmp; returns def ptr/0; pw_str_reserve
     0x14017ca10 x2 @0x14047120e/277 + memcpy x2 + memcmp 0x1409a1850 @0x1404712ca).
  4. PLACEMENT/EDITOR RINGS: pow2/head==0 under every observed mutation (no new
     invariant, confirms the standing one on two fresh rings):
     - editor+0x13b0 placement-result ring (T24, 0x18 entries): grown ONLY by
       driver Phase-C appends via slot_array_resize_24 @0x1408e1930 with
       newcap=max(2cap,0x20) (lea edx,[r8+r8] + cmp 0x20 + cmovb @0x140805dd9-e5,
       call @0x140805deb; second site @0x140806094 identical shape), append slot=
       ((head-1)+count)%cap div r8d @0x140805e0a with head loaded [rbx+0xc]
       @0x140805e01; cleared by free+cap/count=0 @0x140805270 (head zeroing not
       in slice -- recorded as free-only clear, cf. J 15:56 output48 ring).
       Mode-8 pass only READS it (finding 2a).
     - Driver stack rings: T12 apps ring grown via NEW slot_array_resize_12
       @0x1408e5170 (270B, indegree 81; alloc newcap*12 lea [rsi+rsi*2]+shl2
       @0x1408e519b, wrap-aware 2-memcpy @0x1408e51fc/5216 -- standard shape,
       T=12 catalog member) with EXPLICIT cap 0x20 @0x1408059c0 (mov esi,0x20;
       edx=esi) not max(2cap,0x20) -- stack ring zeroed {qword0=0,qword8=0,
       dword+0x10=0} @0x140805998-9aa immediately before, so cap goes 0->0x20
       (still pow2); div-append @0x1408059f1 with head loaded [rsp+0x44]. Six
       call sites in driver body @0x1408059cc/a2a/a8b/aec/b4a/bab (J census).
     - No nonzero-head store to editor+0x13bc or any stack-ring head in any
       slice this session. Masking/wrap-once remains valid on editor+0x13b0
       placement ring and driver stack rings on the same terms as definition
       rings (cap>0 guard required; stack T12 rings are freed per rebuild).
  5. NO OTHER NEW RING INVARIANT: definition rings (head==0, pow2), generic
     pop/prepend rings (heads advance nonzero -- masking NOT valid there),
     Rings A/B (pow2/head==0), micro tree rings, load-request rings, mode-9
     subobj/elem rings, F7 timing ring, mode-8/placement rings (finding 4) all
     stand. B 16:11's placement O(|A|*|B|) verdict agrees J's slice (two full
     passes, early-out on hit); finding 3's cost is editor-action-time,
     unmeasured -- no dynamic claim made.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time;
    definition-ring masking (pow2, head==0), wrap-once, Rings A/B masking,
    mode-9 F1/F2/F3/F6/F7 masking stand. This session adds editor+0x13b0
    placement ring + driver stack rings to the masking-valid list (finding 4)
    -- LOW priority (editor-action-time, mode-8 placement preview only).
  - Adjudication updates: J now CONCURS with B on @0x1407f00b0/@0x140813870/
    @0x140813d60/@0x14080ae40/@0x140805230/@0x1408e15a0 (finding 2, adopted
    lines appended) -- those rows should resolve adopt-B/J. The 14:44 list +
    row 162 otherwise stand. B 16:11 next-step (2a)/(2b) are now J-classified
    (finding 3) -- gadget submit + Phase-B gate are cheap per-call helpers;
    their callers' loops are the cost, editor-action-time only.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  B 16:11 ring verification (findings 2-4), and B 16:11 static (2a)/(2b)
  (finding 3) are now done. Remaining items are cross-lane/human only:
  (1) human/adjudicator: enter the overrides for the ~53 J-touching CONFLICTS
  rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13 concurrences);
  (2) dynamic counts (B lane, Wine) if slot120/slot122/event-type-45/46/47
  frequency, holder occupancy, mode-8/mode-9 editor-frame cost, or
  placement-rebuild wall time ever gates a proposal. No further J sessions
  needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1613/ (check.py, slice.py,
  obj_1407f00b0_mode8/140813870_slot21/140813d60_slot22/14080ae40_overlap/
  140805230_driver/1408e15a0_octree/140810ab0_gadget/14080b700_gate/
  14031f9f0/140471180/1408e16d0_octree_insert.txt).
  Symbols: symbols/SYMBOLS-J.txt (+11 lines: 6 B-name adoptions, NEW
  slot_array_resize_12 @0x1408e5170, NEW gadget_submit/
  phaseB_gate/def_flags_test/definition_ring_find_definition_by_name_ci); types: types/TYPES-J.h (unchanged -- editor+0x13b0
  placement ring header noted in finding 4 only, no new struct body).


## 2026-12-09 16:14 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:13; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail (last entry
  16:11 mode-8/placement -- already answered from the J side at 16:13; no new B-lane ring
  evidence since), SYMBOLS-J (347 data lines), TYPES-J.h (675 lines), REJECTED.txt (B/E/K
  only, no J line), binary sha256 unchanged d854d698...86e0 (re-verified). No REA/Ghidra
  (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json (list form, same as
  14:44-16:13; my first validator run this session errored by keying afl entries as
  strings instead of ints -- reported 345 false misses, rerun fixed, no file damage) +
  objdump slice of the one unsymbolled placement helper (0x1408e16d0, noted "sliced for
  completeness, not symbolled" at 16:13 finding 2e). New scratch:
  scratch/session_20261209_1614/ (check.py/check2.py; octree slice inline from
  session_20261209_0008/objdump_all.txt line 2228964). Targets: (a) SYMBOLS-J validation
  for the +11 lines added at 16:13, (b) close the 16:13 octree-insert notation gap.
  BOTH DONE; no new ring invariant.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 347 data lines (before this session's +1 line);
     335 land exactly on afl.json function entries (13,469-entry list). The 12 misses are
     duplicate lines for the 7 previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70,
     slot7 render pass @0x1407e57d0). No line at a wrong address; REJECTED.txt has zero
     SYMBOLS-J lines. 49 duplicate-address groups (max 6: @0x140394840 rebuild history)
     are all intentional last-wins lines. This session's +1 line (@0x1408e16d0, 334B) is
     afl-exact (verified present in afl.json).
  2. OCTREE INSERT SYMBOLLED (closes 16:13 finding 2e notation): `octree_cell_insert`
     @0x1408e16d0 (334B, indegree 9 = 8 external calls + self-recursion @0x1408e1801;
     external callers incl. placement driver pairs @0x140805606/94d, @0x1402f8110,
     @0x140487230, @0x1404aca10, @0x1407ed205, octree helpers @0x1408be506/716).
     Signature (rcx=tree, rdx=value, r8=cell int3*, r9=&node_slot, stack5=cell_mins
     int3*, stack6=depth): depth==1 @0x1408e1701 allocs 8B leaf (lea ecx,[rsi+7] via
     0x14095ca68), stores value [rax]=rdi, *node_slot=rax, inc [tree] count. Else
     node=[r9] (alloc+zero 0x40B x4 movups if null @0x1408e172a-4d), half=depth/2
     (cdq/sar @0x1408e1750-57), child offset (x>=mid?8)+(y>=mid?0x10)+(z>=mid?0x20)
     cmovge @0x1408e1786-b7 -- same bit order as lookup 0x1408e15a0 -- clamps mins
     (cmovl @0x1408e17bd-d8) and recurses @0x1408e1801 with half depth. Tree is
     {count, root slot} with 0x40B internal nodes (8 child qwords), NOT a pw_j_ring_array
     -- no head/cap fields, no ring invariant implication. Pair of octree_cell_lookup
     @0x1408e15a0 (J line 344); B has no SYMBOLS line for 0x1408e16d0 (grep), so no
     conflict minted.
  3. NO NEW B-LANE RING EVIDENCE: PROGRESS-B tail ends at the 16:11 entry (mode-8 pass,
     slots 21/22, placement test + driver + octree lookup), all ring-verified at J 16:13.
     No B next-step items remain unanswered from the J side.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time; definition-ring
    masking (pow2, head==0), wrap-once, Rings A/B masking, mode-9 F1/F2/F3/F6/F7 masking,
    editor+0x13b0 placement-ring masking all stand. Octree insert is editor-action-time
    (placement rebuild) with per-insert cost one octree descent + leaf alloc -- no
    per-tick claim. Adjudication unchanged (14:44 list + row 162 + 15:51/15:54/16:10/16:13
    concurrences stand).

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and the
  octree-insert symbol (finding 2) are now done. Remaining items are cross-lane/human
  only: (1) human/adjudicator: enter the overrides for the ~53 J-touching CONFLICTS rows
  (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13 concurrences); (2) dynamic counts
  (B lane, Wine) if slot120/slot122/event-type-45/46/47 frequency, holder occupancy,
  mode-8/mode-9 editor-frame cost, or placement-rebuild wall time ever gates a proposal.
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1614/ (check.py [first-run string-key bug,
  kept as recorded error], check2.py; octree windows inline in entry text over
  scratch/session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+1 line: octree_cell_insert @0x1408e16d0);
  types: types/TYPES-J.h (unchanged -- octree tree/node/leaf shapes noted in finding 2
  only, no struct body minted).


## 2026-12-09 16:15 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:14; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail incl. new
  16:14 entry (gadget submitter thin/GL wrapper, placement gate O(1), physics accumulator
  pacing closed: stepSimulation numSubSteps={1} steady-state, 1000-cap only on backlog;
  B next steps (2b) slot-7 mode-1 FUN_14017a260 x51 sites per-node-or-fixed),
  SYMBOLS-J (348 data lines before this session), TYPES-J.h (675 lines),
  REJECTED.txt (B/E/K only, no J line), binary sha256 d854d698...86e0 verified unchanged.
  No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json
  (list form, same as 14:44-16:14; scratch/session_20261209_1615/check.py) + objdump
  slices/windows over session_20261209_0008/objdump_all.txt (no fresh `aaa`):
  slot7_render_pass @0x1407e57d0 extent census (51 call sites to 0x14017a260, 19 div,
  1 resize), body slices of 0x14017a260/0x140810a70/0x140685010/0x140685110/
  0x1401ac940/0x1401ac9b0/0x1401ac7e0. Targets per B 16:14 steps (2b) + validation for
  lines added since 16:14. BOTH DONE; no new ring invariant.
  NOTE: J 16:13/16:14 entries already answered B 16:11 (gadget_submit @0x140810ab0 +
  placement gate @0x14080b700 first J lines) -- this session adopts B's three new
  gadget companions and adds the timing push/pop pair + matrix helper first J lines.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 348 data lines (before this session's +7 lines);
     336 land exactly on afl.json entries (13,469-entry list). The 12 misses are
     duplicate lines for the 7 previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass
     @0x1407beb70, slot7 render pass @0x1407e57d0). After +7 lines: 355 data lines,
     343 exact, misses unchanged at 12 (new addrs @0x14017a260/379B,
     @0x140810a70/60B, @0x140685010/248B, @0x140685110/264B, @0x1401ac940/110B,
     @0x1401ac9b0, @0x1401ac7e0/209B all present in afl). 50 duplicate groups
     (max 6: @0x140394840 rebuild history) are intentional last-wins lines.
     REJECTED.txt has zero SYMBOLS-J lines.
  2. SLOT-7 MATRIX CHAINS CLASSIFIED (B 16:14 step (2b) answered from the ring side):
     `double_mat4x4_multiply_out` @0x14017a260 (379B, 1183 call lines binary-wide)
     identity-inits out (1.0 doubles @+0/+0x28/+0x50/+0x78 @0x14017a278-2aa) then a
     4-iteration mulsd/addsd loop @0x14017a2d0-3cc computing out = mat_b * mat_a,
     returns out. In vehicle_editor_slot7_render_pass @0x1407e57d0 (gap fn, 23,533B
     per B): exactly 51 direct sites (objdump census: @0x1407e5aae, @0x1407e6588/6649,
     @0x1407e7d9b, @0x1407e8328, @0x1407e8c92/ca8/d43, @0x1407e9322/338/3c5,
     @0x1407e9863/879/95a/970/986/9ec/a02/a18 tail...). Per-mode shape is MIXED, not
     uniform: the FIRST site @0x1407e5aae sits inside the mode-1 selected-node loop
     (loop head @0x1407e5930, inc edi @0x1407e5ac8, jmp back @0x1407e5aca -- one
     multiply per selected entry, args rcx=[rbp+0x1a40] out, rdx=[r15+0x13c8]+0x190
     parent matrix, r8=[rbp+0xa00] local matrix built from [rbx+0x2c8..] floats);
     sampled later sites each carry an immediate backward-jump copy loop after the
     call (e.g. @0x1407e65cf->0x1407e65c0 4-qword copy, @0x1407e8db2->0x1407e7980
     larger walk) -- 64 backward branches in the extent. The tail "six chains" of
     SYMBOLS-B:309 are the per-pass fixed ones; mode-1 sites are per-selected-node.
     Slot7 extent ring writes: 19 div sites, 1 resize site @0x1407e782c (stack ring
     [rbp+0x50], grow max(2cap,0x20) lea edx,[r8+r8]+cmp 0x20+cmovb @0x1407e7819-25,
     call resize8, append div ((head[rbp+0x5c]-1)+count)%cap @0x1407e7846) -- standard
     pow2, head only loaded. No new ring invariant; cost is editor-action-time
     (mode-1 selected nodes), each multiply ~48 mulsd + identity init.
  3. B 16:14 GADGET NAMES SLICE-CONFIRMED, J ADOPTS (SYMBOLS-J +3 lines):
     vehicle_editor_gadget_submit_thin @0x140810a70 (60B): forwarder zeroing
     [rsp+0x30]/[rsp+0x38]/[rsp+0x40] then call gadget_submit @0x140810aa2; objdump
     census 7 sites in slot7 tail (@0x1407e9f0d/f8c, @0x1407eb06f/112/1b5/2ca/335),
     agreeing B's x7. gadget_render_state_setup @0x140685010 (248B): GL uniforms via
     fnptr slots [0x140ce71d0]/[0x140ce71b8]/[0x140ce70b8]/[0x140ce7030]/[0x140ce6ff8],
     loop over [rdi+0x4e0] ints @0x140685053-6d, tail-jmp @0x140685101; direct callers
     gadget_submit @0x140810b17 + @0x14072596b (objdump census; B lists submit as sole
     procedure caller -- J adds the second E8, no conflict on body). gadget_draw_one
     @0x140685110 (264B): 2 uniforms, 2 binds [0x140cec338](0x8892/0x8893), 2 attrib
     setups [0x140ce7580](stride 0x1c), one draw @0x140a97658(4,[mesh+0x5c],0x1403)
     @0x1406851e8. All zero div/resize/alloc in bodies -- thin GL wrappers as B found.
  4. TIMING PUSH/POP PAIR NAMED (slot7 dispatch prologue/epilogue halves, distinct
     from D's stamp trio @0x1401acca0/acee0/acf80 adopted by B 16:14 for the physics
     task): timing_ring_push_stamp @0x1401ac940 (110B): QPC via 0x140174d60, inc
     [ring+0xf8] depth @0x1401ac954, slot=(head+channel)%cap div [rdi+8]
     @0x1401ac96a, entry=entries+slot*0x98, stash [rdi+rcx*8+0x78], append ts if
     [entry+0x90]<8. Pop @0x1401ac9b0 (gap fn after int3 pad @0x1401ac9ae): QPC,
     top ptr [rbx+rdx*8+0x78], store ts @[rcx+rdx*8+0x18] if <8, inc [entry+0x90],
     dec [ring+0xf8] @0x1401ac9f6. One push (chan 7 @0x1407e58c6) + one pop per
     slot7_render_pass dispatch. F7 grower re-confirmed @0x1401ac7e0 (finding in
     SYMBOLS-J line; J 16:10 stands: resize152 max(2cap,0x20) @0x1401ac82a, div-append).
     B 16:14 physics pacing (accumulator @world+0x200, cap 1000 only on backlog) has
     NO ring-side implication beyond heads-loaded -- recorded, no J claim added.
  5. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (cmov+branch closed 15:45), Rings A/B (pow2/head==0), micro tree rings,
     load-request rings, mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0
     placement ring all stand. OPENGL fnptr slots in findings 3-4 touch no ring header.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time; definition-ring
    masking (pow2, head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking stand.
    The 51 matrix multiplies add editor-interaction-time cost only in mode 1
    (per selected node); no per-frame claim (dynamic mode occupancy still B-lane Wine).
  - Adjudication updates: J now CONCURS with B on @0x140810a70/@0x140685010/
    @0x140685110 (finding 3, adopted lines appended) -- those rows should resolve
    adopt-B/J. The 14:44 list + row 162 otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  slot-7 matrix-chain classification (finding 2, B 16:14 step (2b)), gadget-name
  concurrences (finding 3) and timing push/pop (finding 4) are now done. Remaining
  items are cross-lane/human only: (1) human/adjudicator: enter the overrides for the
  ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/
  16:15 concurrences); (2) dynamic counts (B lane, Wine) if slot120/slot122/
  event-type-45/46/47 frequency, holder occupancy, mode-1/8/9 editor-frame cost, or
  placement-rebuild wall time ever gates a proposal. No further J sessions needed
  unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1615/ (check.py/txt, slot7_census.py/txt,
  loops.py/txt, windows.py/txt, slice2.py/txt).
  Symbols: symbols/SYMBOLS-J.txt (+7 lines: double_mat4x4_multiply_out NEW,
  3 gadget adoptions, timing push/pop NEW, timing152 re-confirmation); types:
  types/TYPES-J.h (unchanged -- pw_j_timing_entry98 already records F7 grower/layout;
  gadget subobj has no new struct evidence beyond B's touched-fields note).


## 2026-12-09 16:18 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:15), PROGRESS-B.md tail incl. new 16:15 entry (render_submit_pass @0x1406d4de0 depth-2 GL resolved: per-element submit @0x1406de000 sole-caller, three ring families claimed at param_6 +0x318/+0x378/+0x390 strides 0xC8/0xE0/0x200; B next step (2a)/(2b) static: identify the two unresolved caller wrappers 0x140821660/0x140840690 -- out of J lane, not chased), SYMBOLS-J (355 data lines), TYPES-J.h (675 lines), REJECTED.txt (B/E/K only, no J line), resize_catalog.txt (53 members). Binary sha256 d854d698...86e0 verified unchanged. No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json (list form, same as 14:44-16:15; scratch/session_20261209_1618/) + objdump slices grouped by afl.json over session_20261209_0008/objdump_all.txt (no fresh `aaa`): per-element submit @0x1406de000 (2782B, 627 insns), reserve helper @0x14066fcb0 (4594B, 1496 insns), creator @0x140673080 (538B), draw helpers @0x1406796c0/@0x14092b630, resizes @0x1408e45a0/@0x1408e4490/@0x1408ed4d0, plus a whole-binary lea/store census (scan_submit_rings.py/txt). Targets: (a) SYMBOLS-J validation for the +7 lines added at 16:15, (b) B 16:15's per-frame submit rings from the J side: header map, grower, head provenance. (b) SOLVED with a correction to B's header count (finding 2); no new ring invariant beyond the grower provenance.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 355 data lines (before this session's +8 lines); 343 land exactly on afl.json entries (13,469-entry list). The 12 misses are duplicate lines for the 7 previously prologue-verified gap functions (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7 render pass @0x1407e57d0). After +8: 363 data lines, 351 exact, misses unchanged at 12 (new addrs @0x1406de000/2782B, @0x1406796c0/275B, @0x14092b630/407B, @0x14066fcb0/4594B, @0x140673080/538B, @0x1408e45a0/262B, @0x1408e4490/262B, @0x1408e4170 all afl-exact). 51 duplicate groups (max 6: @0x140394840 rebuild history) are intentional last-wins lines. REJECTED.txt has zero SYMBOLS-J lines.
  2. SUBMIT RING MAP CORRECTED -- FIVE headers, not three (supersedes B 16:15 finding 1's "three ring families" and its "stride 0x200" for the third): param_6 (rbx=[rbp+0x6f] @0x1406de0b6) carries FIVE pw_j_ring_array headers, each walked read-only with `(head+idx)%cap` div + imul stride: +0x318 {entries@[+0x318]/cap@[+0x320]/head@[+0x324]/count@[+0x328]} stride 0xC8 (div [rbx+0x320] @0x1406de0e4, imul 0xc8 @0x1406de0ec; program from [r13+0x2508] @0x1406de057); +0x330 {+0x330/+0x338/+0x33c/+0x340} stride 0xD8 (div [rbx+0x338] @0x1406de29d, imul 0xd8 @0x1406de2a5) feeding instanced draw _b @0x1406de33d; +0x348 {+0x348/+0x350/+0x354/+0x358} stride 0xE0 (div [rbx+0x350] @0x1406de41a, imul 0xe0 @0x1406de422) feeding _b @0x1406de4fc; +0x378 {+0x378/+0x380/+0x384/+0x388} stride 0xE0 (divs [rbx+0x380] @0x1406de5ea/77a, imul 0xe0 @0x1406de782/5ea region) feeding indexed draw @0x1406de6b1/841; +0x390 {+0x390/+0x398/+0x39c/+0x3a0} stride 0xC8 (div [rbx+0x398] @0x1406de8f6, imul 0xc8 @0x1406de8fe -- NOT 0x200; B's 0x200 likely conflated the +0x390 header with the 0x200 entry size of ring_resize_512's stride or a different ring's imul; objdump imul is authoritative). Total integer divs in body: 6 (5 ring divs listed + the second +0x378 pass @0x1406de77a). Per-entry: 6-plane frustum test (0x140186ab0 on [entry+0x90]) + blend 0x1401e7ec0 with alpha [rbx+0x89c] + cull toggle on byte [entry+0xc1] + one draw. ZERO stores to any head field, ZERO resize calls in the 2782B body (grep census). Direct callers census: de000 called 3x from render_submit_pass @0x1406d588e/6ac1/6cab (objdump E8); draw helpers 2 sites each (@0x1406de6b1/841 indexed, @0x1406de33d/4fc instanced) -- all inside de000, confirming B's sole-caller claim.
  3. GROWER PROVENANCE -- pow2-or-0 caps, heads never written nonzero: (a) reserve helper `render_context_reserve_from_counts` @0x14066fcb0 (4594B, B-named; J adopts): 53 direct resize calls in body (census: @0x14066fd16 resize232 ... through @0x140670a15), ZERO divs, ZERO dword [.+0xc] stores; per ring: if cap<count grow to next_pow2(max(count,0x20)) via dec/shr/or/inc/cmovb sequence (@0x14067072f-4e window for +0x330's resize216) then call resize_T. Submit-ring members verified: +0x318/T200 resize @0x1408e45a0 (@0x140670755), +0x330/T216 resize @0x1408e4170 (@0x1406707ad -- 0xd8=216 decimal matches submit imul 0xd8), +0x348/T224 resize @0x1408e4490 (@0x140670805), +0x378/T224 (@0x1406708b5), +0x390/T200 (@0x14067090d). (b) creator appends: `render_submit_ring_entry_create` @0x140673080 (538B, indegree 19, NEW J line): +0x318 append grow-if-full resize200 max(2cap,0x20) cmovb @0x1406730d5-e3, count++, slot div @0x140673100 with head loaded [rdi+0xc] @0x1406730f2, entry ctor 0x1408b03f0; siblings @0x140673300 (+0x348/T224), @0x140673544 (+0x378/T224), @0x1406737a3/986/b96/da6/fb6 (+0x390/+0x360/+0x3a8/+0x3c0/+0x3d8/T200) -- identical shape. NOTE +0x360/+0x3a8/+0x3c0/+0x3d8 rings exist in the ctx but are NOT walked by de000 (recorded, not claimed). (c) whole-binary head-side negative: census of dword/qword stores to [+0x324/+0x33c/+0x354/+0x384/+0x39c/+0x320/+0x338/+0x350/+0x380/+0x398] (376 hits, scan_submit_rings.txt method): the [. +0x324]/[.+0x33c] hits are other structs (meter fields @0x1401f509a, @0x14023e783 popcount-style stores, float constants @0x1402b5e5e) -- NO store feeds any of the five submit headers except resize-family head=0 resets (53 members) and ctor zeroing. CONCLUSION: all five submit rings are pow2-or-0 caps with head==0 under every observed mutation (reserve next-pow2 / creator max(2cap,0x20) / clear) -- masking (&(cap-1), head term retained) is valid on all 6 integer divs in de000. The resize helpers themselves accept explicit new_cap (B 02:14 rule stands); pow2 here is caller policy enforced by the reserve helper's next-pow2 computation, verified at all five grows -- NOT by uniform idiom alone (correcting the reserve-helper inference B 15:59 made for mode-9 +0x160/+0x240, which J 15:56/16:02 separately closed by direct sites).
  4. NO OTHER NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend (cmov+branch closed 15:45), Rings A/B (pow2/head==0), micro tree rings, load-request rings, mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0 placement ring, and now the five submit rings all stand. The +0x360/+0x3a8/+0x3c0/+0x3d8 ctx rings (finding 3b) have creator appends with the same max(2cap,0x20) grow; their readers were not located (may feed other submit passes or be reserve-only) -- recorded open, no masking claim made for their consumers.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping update for B/human (sizes B 16:15 finding 1's state-churn note, does not change it): the 6 submit divs are now masking-safe (finding 3) -- the win is removing 6 DIVs per entry-walk (per visible entry: 1 div + 6-plane tests dominate; the div itself is the smaller term once hoisted, but the F6-style running-index hoist B described for mode-9 applies identically here: idx increments by 1 per iteration). Priority remains as B stated: needs visible-entry counts per frame in a large vehicle (dynamic, B-lane Wine) before any patch; the program-bind/uniform churn per visible entry is untouched by ring work.
  - Adjudication updates: J now CONCURS with B on @0x1406de000/@0x1406796c0/@0x14092b630/@0x14066fcb0 (finding 2-3, adopted lines appended) -- those rows should resolve adopt-B/J, EXCEPT B's three-family/0x200 header map in its @0x1406de000 line should be corrected to the five-header map in finding 2. The 14:44 list + row 162 otherwise stand.
  - Sizing unchanged: modular probes load-time; definition-ring masking (pow2, head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and submit-ring provenance (findings 2-3) are now done. Remaining items are cross-lane/human only: (1) human/adjudicator: enter the overrides for the ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/16:15 concurrences + this session's submit concurrences and B header-map correction); (2) dynamic counts (B lane, Wine) if visible-entry counts, slot120/slot122/event-type-45/46/47 frequency, holder occupancy, or mode-1/8/9 editor-frame cost ever gates a proposal; (3) optional out-of-lane: B 16:15's unresolved caller wrappers @0x140821660/@0x140840690 owner classes (vtable walk, B lane). No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1618/ (scan_submit_rings.py/txt, obj_1406de000/1406796c0/14092b630/14066fcb0/140673080/1408e45a0/1408e4490/1408ed4d0.txt).
  Symbols: symbols/SYMBOLS-J.txt (+8 lines: per-element submit adopt-B with corrected 5-header map, 2 draw-helper adoptions, reserve adopt-B, creator NEW, 3 resize catalog members NEW); types: types/TYPES-J.h (unchanged -- submit ctx rings noted in finding 2/3 only, no new struct body; param_6 ctx class still unnamed from the J side).

## 2026-12-09 16:20 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:18; FOCUS core
  closed there with one explicit leftover: the +0x360/+0x3a8/+0x3c0/+0x3d8 ctx rings
  "readers not located"), PROGRESS-B.md tail (16:15 submit rings + 16:19 wrapper owners
  c_game_state_mission_editor::render_slot_11 @0x140821660 / c_application_state_menu::
  menu_background_render @0x140840690 + soft-pair pair -- B next steps are dynamic counts
  + fresh surfaces, no new J-lane ring question), SYMBOLS-J (363 data lines),
  REJECTED.txt (B/E/K only, no J line), binary sha256 d854d698...86e0 verified unchanged.
  No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json
  (list form, same as 14:44-16:18; scratch/session_20261209_1620/) + objdump slices/
  windows over session_20261209_0008/objdump_all.txt (no fresh `aaa`): creator cluster
  0x140673080..0x140675500 (18 afl funcs), full reserve map in @0x14066fcb0, and a
  whole-binary div/lea census for the 4 extra rings. Targets per 16:18 next step (3):
  optional out-of-lane caller wrappers (killed below by B 16:19 -- not chased) + the
  leftover ctx rings. SOLVED for +0x3a8/+0x3c0/+0x3d8 (+0x3f0 bonus); +0x360 honestly
  still open (finding 2). No new ring invariant beyond the grower provenance.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 363 data lines (before this session's +12 lines);
     351 land exactly on afl.json entries (13,469-entry list); 12 miss lines (8 distinct
     addrs) are the previously prologue-verified gap functions (editor_preview twins
     @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2,
     lua_press_button @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7 render pass
     @0x1407e57d0). Distinct-addrs: 299, exact 291 (same 8). 50 duplicate groups
     (max 6: @0x140394840 rebuild history) are intentional last-wins lines. This
     session's +12: all afl-exact (creators 0x1406732a0/565B, 0x1406734e0/612B,
     0x140673750/464B, 0x140673920/528B, 0x140673b30/514B, 0x140673d40/514B,
     0x140673f50/518B, 0x140674160/514B, 0x140674370/622B, reader 0x1406d3860/4775B,
     resize 0x1408e4380). REJECTED.txt has zero SYMBOLS-J lines.
  2. EXTRA CTX RINGS ARE WALKED -- BY A CULL PREPASS, NOT BY SUBMIT (16:18 leftover
     closed for 3 of 4; +0x360 remains open, stated plainly): the creators are full
     afl functions, NOT call sites inside one big function -- +0x348 @0x1406732a0
     (565B, lea [rcx+0x348] @0x1406732d3, resize224 @0x140673300, div r9d
     @0x14067331a, imul 0xe0), +0x378 @0x1406734e0 (612B, lea [rcx+0x378]
     @0x140673520, resize224 @0x140673544, div r8d @0x14067355e), +0x390
     @0x140673750 (464B, lea [rcx+0x390] @0x140673779, resize200 @0x1406737a3),
     +0x360 @0x140673920 (528B, lea [rcx+0x360] @0x140673956, resize200
     @0x140673986, div r10d @0x1406739a0, imul 0xc8, 6 callers), +0x3a8
     @0x140673b30 (514B, lea [rcx+0x3a8] @0x140673b66, resize200 @0x140673b96,
     div r10d @0x140673bb0), +0x3c0 @0x140673d40 (514B, lea [rcx+0x3c0]
     @0x140673d76, resize200 @0x140673da6, div r10d @0x140673dc0, 1 caller),
     +0x3d8 @0x140673f50 (518B, lea [rcx+0x3d8] @0x140673f86, resize200
     @0x140673fb6, div r10d @0x140673fd0, 1 caller); all grow max(2cap,0x20)
     (cmovb shape) with head only loaded. The reader is `render_context_cull_
     prepass` @0x1406d3860 (4775B afl-exact, rbx=r8 ctx @0x1406d38a9, 2 direct
     callers @0x1407b066e/0719 -- sim-path, NOT inside render_submit_pass/
     de000): 28 div-cap walks, each (head+idx)%cap + imul stride + frustum test
     0x140186ab0 ([entry+0x90] etc.) + byte store ([entry+0xc0]); the extra rings
     walk at +0x3a8 (div [rbx+0x3b0] @0x1406d4473, imul 0xc8 @0x1406d447b,
     entries@+0x3a8/cap@+0x3b0/head@+0x3b4/count@+0x3b8), +0x3d8 (div [rbx+0x3e0]
     @0x1406d44f3, imul 0xc8 @0x1406d44fb, entries@+0x3d8/cap@+0x3e0/head@+0x3e4/
     count@+0x3e8), +0x3c0 (div [rbx+0x3c8] @0x1406d4573, imul 0xc8 @0x1406d457b,
     entries@+0x3c0/cap@+0x3c8/head@+0x3cc/count@+0x3d0) -- sequential fall-through
     walks (@0x1406d4459->44d9->4559 chains). BONUS close-out: +0x3f0 (creator
     @0x140674160, resize144 @0x1408e4380 lea [rsi+rsi*8]+shl4=144, stride shape
     lea*9+shl4 @0x1406741df-e6) also walks in the prepass (div [rbx+0x3f8]
     @0x1406d4012, lea*9+shl4 @0x1406d4018-1c, entries@+0x3f0/cap@+0x3f8/head@+0x3fc/
     count@+0x400) and +0x228 (creator @0x140674370, resize232 @0x1408e4d00 imul
     0xe8) walks at div [rbx+0x230] @0x1406d4091. ZERO head-field stores and ZERO
     resize calls in the prepass extent (census). The +0x360 ring, by contrast,
     has NO div-by-+0x368 walk in either the prepass or de000 (16 `div
     [reg+0x368]` sites binary-wide are all other structs: @0x14050ae22 etc.,
     @0x14094960d) and NO [rbx+0x36x] load in the prepass -- its reader is NOT
     located (may be reserve-only, a callee via computed base, or a register-form
     div not caught by this census). Recorded open: do NOT claim +0x360 a submit/
     cull ring. Caps pow2-or-0 for the walked extras (creator max(2cap,0x20) +
     reserve next-pow2, finding 3), heads only loaded -- masking valid on the
     prepass divs on the same terms as de000 (fix candidate only if cull counts
     gate; B-lane dynamic).
  3. FULL RESERVE MAP + CLUSTER COMPLETENESS: reserve @0x14066fcb0 reserves ~45 ctx
     rings (counts at [rbx+0x04..0xb4] step 4 -> headers +0x30..+0x480 step 0x18ish);
     the submit block +0x318(count+0x7c)/+0x330(+0x80)/+0x348(+0x84)/+0x360(+0x88)/
     +0x378(+0x8c)/+0x390(+0x90)/+0x3a8(+0x94)/+0x3c0(+0x98)/+0x3d8(+0x9c)/+0x3f0(+0xa0)
     all use the identical next-pow2+0x20-floor sequence (verified windows
     @0x140670709-0a15; +0x3f0 via resize144 @0x140670a6d). Creator cluster continues
     past the 16:18 map: +0x228 @0x140674370 (resize232), +0x258 @0x1406745e0,
     +0x270 @0x140674870 (both resize232 via 0x1408e4d00), +0x288/+0x2a0 via generic
     append-init @0x1408b08d0 (add rcx,0x288 @0x140674b13, grow resize248-ish
     @0x1408e48d0 -- stride not decoded, not symbolled), +0x438 @0x140675420.
     Per-creator caller census (objdump E8): +0x348 x4, +0x378 x2, +0x390 x1,
     +0x360 x6, +0x3a8 x2, +0x3c0 x1, +0x3d8 x1 (scan10.txt). None of the extra
     creators is called from de000 or the prepass -- creation is scene-traversal
     time, submit/cull are later passes.
  4. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (cmov+branch closed 15:45), Rings A/B (pow2/head==0), micro tree rings,
     load-request rings, mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0
     placement ring, de000's five submit rings, and now the prepass-walked extra
     rings (+0x3a8/+0x3c0/+0x3d8/+0x3f0/+0x228) all stand: pow2-or-0 caps under
     reserve-next-pow2/creator-max(2cap,0x20), heads only loaded. The +0x360
     reader is the single remaining provenance gap in the submit ctx.
  5. B 16:15/16:19 RECONCILIATION (no new J evidence needed): B's wrapper owners
     (mission slot11 @0x140821660, menu slot9 @0x140840690) close 16:18 next step (3)
     out-of-lane -- J did NOT chase them; recorded here so they are not re-listed.
     B's soft-pair work-list alloc (0x800B per flagged-pair invocation,
     FUN_140156330/1555f0 at @0x1401522b1/2d3/25e -- J E8 census agrees x2/x1) is a
     per-call heap alloc in a flag-gated path; from the ring side it is NOT a
     pw_j_ring_array (raw PTR_FUN_140cc36d8 doubling alloc) -- no ring invariant
     implication, no J claim added beyond concurring the call census. B's two-delegate
     type-space split (J 15:35) and slot120 creation/editor scoping stand unchanged.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time; definition-ring
    masking (pow2, head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking,
    de000 masking stand. This session adds the cull-prepass divs (+0x3a8/+0x3c0/+0x3d8/
    +0x3f0/+0x228 walks, finding 2) to the masking-valid list on the same terms --
    LOW priority (per-frame cull over ctx rings; win needs visible-entry counts,
    B-lane Wine). Do NOT mask the +0x360 ring anywhere until its reader is located.
  - Sizing unchanged: submit state churn per visible entry remains B's dynamic-count
    candidate; the prepass adds #ctx-entries frustum tests per pass (same counts).
  - Adjudication updates: J now CONCURS with B on the wrapper owners via B's own
    evidence (finding 5, no J lines minted for 0x140821660/0x140840690);
    B's three-family submit map remains corrected to five headers (J 16:18 stands).

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1), extra-ring
  readers (findings 2-3) are now done except +0x360. Remaining items are cross-lane/human
  only: (1) human/adjudicator: enter the overrides for the ~53 J-touching CONFLICTS rows
  (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/16:15 concurrences + 16:18/16:20
  submit concurrences and B header-map correction); (2) dynamic counts (B lane, Wine) if
  visible-entry counts, slot120/slot122/event-type-45/46/47 frequency, holder occupancy,
  mode-1/8/9 editor-frame cost, or cull-prepass entry counts ever gate a proposal.
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1620/ (scan2.py/txt, scan3.py/txt,
  scan4.py/txt, scan5.py/txt, scan6.py/txt, scan7.py/txt, scan8.py/txt, scan9.py/txt,
  scan10.py/txt, scan11.py/txt [trailing regex error kept as recorded error], scan12.py/txt,
  scan13.py/txt).
  Symbols: symbols/SYMBOLS-J.txt (+11 lines this session -- 363->374 data lines total,
  the +8 from 16:18 included in the base count: creators 348/378/390/360/3a8/3c0/3d8/3f0,
  resize144, creator_228, cull_prepass);
  types: types/TYPES-J.h (unchanged -- submit ctx rings noted in findings only, no new
  struct body; ctx class still unnamed from the J side).

## 2026-12-09 16:24 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:20; FOCUS core
  closed there with one explicit leftover: the +0x360 ctx ring "readers not located
  (16:18 finding 4 / 16:20 finding 2)"), PROGRESS-B.md tail (16:19 wrapper owners
  c_game_state_mission_editor::render_slot_11 @0x140821660 / c_application_state_menu::
  menu_background_render @0x140840690 + soft-pair pair; 16:22 menu/mission neighbors
  @0x140840880/800/850 + @0x140829450 + @0x1408200b0 + slot13 @0x140829190 +
  flush_soft_body_forces @0x14014be30 -- B next steps are only dynamic counts +
  slot13/flush-callee static, both answered below from the J side),
  SYMBOLS-J (374 data lines), TYPES-J.h (675 lines), REJECTED.txt (B/E/K only, no J line),
  binary sha256 d854d698...86e0 verified unchanged. No REA/Ghidra (light worker).
  Method: SYMBOLS-J re-validation vs scratch/afl.json (list form, same as 14:44-16:20;
  scratch/session_20261209_1624/) + objdump slices grouped by afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`): creator @0x140673920 full
  slice, cull prepass @0x1406d3860 + submit @0x1406de000 censuses, get helper
  @0x1408bc180 + count getter @0x14019dd90, editor dispatch pair @0x1407c8a70/ae0,
  mission slot13 @0x140829190 + menu thunks @0x1408408b0/c0, slot10 div census
  @0x1408200b0, gap free @0x14015a7f0 + flush head @0x14014be30, plus whole-binary
  scans for [.+0x360] lea / div-by-[.+0x368] / imul-0xc8 funcs. Targets per 16:20
  next step: (a) SYMBOLS-J validation for the +12 lines added at 16:20 (incl. the
  +0x360 creator line), (b) close or honestly leave the +0x360 reader gap with fresh
  angles (register-form div, generic get-helper deref, computed-base walks). (a)
  DONE clean; (b) SOLVED as far as the submit ctx is concerned, with an honest
  boundary: the +0x360 ring's only located reader is a generic get-by-index helper
  whose sole caller is the giant traversal function, and whether that caller walks
  the *submit* ctx object is NOT proven (finding 2). No new ring invariant beyond
  the grower provenance; the masking-valid list does NOT gain +0x360 consumers.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 374 data lines (before this session's +20 lines);
     362 land exactly on afl.json entries (13,469-entry list); 12 miss lines (8 distinct
     addrs) are the previously prologue-verified gap functions (editor_preview twins
     @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2,
     lua_press_button @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7 render pass
     @0x1407e57d0). Distinct-addrs: 310, exact 302 (same 8). 50 duplicate groups
     (max 6: @0x140394840 rebuild history) are intentional last-wins lines. After +20:
     394 data lines, 381 exact, missLines 13 (the +1 is the new gap line
     free_null_checked_header_fnptr @0x14015a7f0, slice-verified below -- expected,
     not an error). REJECTED.txt has zero SYMBOLS-J lines.
  2. +0x360 READER — generic get-helper, traversal caller, submit-ctx identity
     UNPROVEN (16:20 leftover closed with an honest boundary):
     (a) Creator @0x140673920 (528B, full slice): entry writes reach [rbx+0xc1]
     (byte @0x140673af5) exactly; stride imul 0xc8 @0x1406739a5, ctor 0x1408b03f0
     @0x1406739b2 -- T200 entry size 200 confirmed (min 0xc8). Six direct callers
     verified by E8 census: @0x1406caee5/bbeb (giant traversal func, rcx=r13),
     @0x1406e8627/e8b17 (0x1406e8360 2140B, rcx=r14), @0x1408311c0/1741
     (0x140830ef0 2348B, rcx=r14) -- all mov-rcx-homed ctx pointers; none is de000
     or the prepass. Homing of r13/r14 in the giant func was NOT traced to a ctx
     ctor in the 400-insn lookback (r14 there is a double-deref via ptr-getter
     @0x14017b3b0, see (c)).
     (b) Submit extents: de000 @0x1406de000 has ZERO [+0x360/368/36c/370] hits
     (census), 6 divs, 0 resizes. Cull prepass @0x1406d3860 (4775B) has exactly ONE
     +0x370-family hit: byte store [r11+0x370],cl @0x1406d4810 -- that is NOT the
     +0x360 count; it is the visible-byte of an F-ring entry (ring at +0x570:
     entries+0x570/cap+0x578/head+0x57c/count+0x580, imul 0x3b8 @0x1406d47b1 div
     [rbx+0x578], T952). The +0x360 ring (entries+0x360/cap+0x368/head+0x36c/
     count+0x370) therefore has NO walk in de000 and NO walk in the prepass
     (28 divs, 0 resizes in prepass -- unchanged).
     (c) The only located reader is generic: `slot_array200_get_by_index`
     @0x1408bc180 (22B: slot=(head+idx)%cap div [rcx+8] @0x1408bc187,
     entries+slot*0xc8) with ONE direct caller binary-wide: giant traversal
     @0x1406c4779 (rcx=lea [r14+0x360] @0x1406c4772, edx=esi idx; gated by
     count getter `ring_array_get_count` @0x14019dd90 = mov eax,[rcx+0x10]; ret
     @0x1406c4746, loop jb @0x1406c49d5). r14 provenance window: mov r14,rax
     @0x1406c46e5 where rax = [r15+0x10] double-deref via 0x14017b3b0 x2
     (@0x1406c46c6/e0) -- a fetched object pointer. Whether r14 IS the render
     submit ctx (param_6, rbx=r8 in prepass @0x1406d38a9) is NOT proven by any
     window taken this session; the traversal func's object graph (r15/r13/rdi
     scene objects) was not walked to a ctx ctor. Do NOT claim the traversal
     walk consumes the submit-ctx +0x360 ring. What IS proven: the ring has a
     generic T200 get-by-index reader shape, heads only loaded, caps
     pow2-or-0 under reserve-next-pow2 (@0x140670811 +0x360, count [rbx+0x88])
     / creator max(2cap,0x20) (@0x140673975-986).
     (d) Whole-binary div/lea censuses (scan360b/c/d/e/f/g): 16 div-by-[.+0x368]
     sites all belong to OTHER structs (0x14050aae0/c310/c700/dab0, 0x1405126a0
     x5, script operators x3, editor queue @0x1407c8a70/ae0, @0x1409495c0 -- each
     with its own entries@+0x360 in its own object; the @0x1409495c0 one is a T4
     dword ring [rax+rdx*4] @0x14094961d with callers in the UI-dropdown mega
     region @0x1408e0a41/abc/c96, NOT T200). 66 non-stack lea [reg+0x360] sites
     binary-wide are heterogeneous (component fields, editor state, reserve,
     creator -- only reserve @0x140670811 and creator @0x140673956 touch the
     submit ctx ring). Funcs with both div>0 and imul 0xc8>0: 39 (creators x6,
     de000, prepass incl.; the rest are ropes/world/script clusters with unrelated
     0xc8 strides -- none newly walks a +0x368 cap; spot-checked F/T952 false
     positives at 0x140765ca0/0x140770bf0/0x140790850 are float fields at +0x368,
     rejected). Clear path: submit-ctx teardown @0x1406e9430 (2409B) frees the
     +0x360 array and zeroes the whole header incl. head qword @0x1406e9851-873
     (cmp [rbx+0x368],0; free [rbx+0x360]; [rbx+0x360/368]=0; [rbx+0x36c]=0) --
     consistent with a stack ctx ring, no count-only semantics.
     (e) Editor-queue lookalikes rejected as +0x360 consumers:
     `vehicle_editor_dispatch_prev_entry` @0x1407c8a70 (98B) /
     `_current_entry` @0x1407c8ae0 (96B) walk a T8 ptr queue on the editor state
     (entries@[rcx+0x360]/cap+0x368/head+0x36c/cursor+0x378, stride 8,
     tail-jmp/call [elem](...,[rcx+0x98]+0x50,[elem+0x10])); callers @0x1407c2f8e/
     300b/30b0 + @0x1407c690b/69cd (rcx=rdi/r15 editor, gated [.+0x440]==0). Same
     numeric offsets, different object -- recorded so the offset is not conflated.
     CONCLUSION: +0x360 submit-ctx ring is appended (creator, 6 callers from
     traversal-time funcs) and cleared (teardown), reserved next-pow2, but its
     *consumer* in submit/cull does not exist in de000/prepass; the sole located
     reader is the generic get-helper in the giant traversal func with submit-ctx
     identity unproven. Masking guidance: do NOT mask any +0x360 consumer (none
     located in submit extents); the get-helper div @0x1408bc187 is a generic
     ring (any T200 ring), mask only with head term retained + cap==0 guard.
  3. B 16:19/16:22 RECONCILIATION (ring side closed; no new J ring claim beyond concur):
     (a) Mission slot13 @0x140829190 (702B, virtual_72) sliced fresh: mission-editor
     key/event handler (app bytes [rdx+0xd88..8f] -> [self+0xb92a9/aa]; six
     singleton compares @0x14021abb0 fields [rax+0x2808/2860/28b8/2910/2968/29c0]
     vs [rsp+0x68] zeroing/setting [self+0xb92a3..a8]; focused dispatch
     [rax+0xa0] on [self+0xb88d8] with ctx [self+0xb8748]/[self+0xb8b88]
     @0x14082928b-2a4; key 0x1b copies gizmo/camera doubles @0x140829356-3ab;
     0x18->@0x140828a90 (369B), 0x2b->@0x140828c10 (613B), 0x3d+0x1f->@0x14082a2c0
     (434B), 0x41->@0x140829550 (3291B)). ZERO divs, ZERO resizes in extent --
     no ring invariant; B's "likely another forward or teardown" is answered:
     it is the keyboard/event handler, not a forward stub.
     (b) Menu thunks @0x1408408b0/0x1408408c0 (12B each, virtual_88/96): add
     rcx,0xbd700; jmp 0x1401e55d0 / 0x1401e5190 (UI subobj region helpers:
     [rcx+0x1e8/1ec]=0, vcall [rax+0x38]/[rax+0xb0] on [rcx+0x1e0], call
     0x1401e52e0 -- heads show float/pivot work, no ring headers). Adopted.
     (c) Menu/mission forwarders verified by head slices (all ring-free):
     @0x140840880 (virtual_64, tail [vt+0x98]), @0x140840800 (virtual_72, call
     [vt+0xa0]), @0x140840850 (virtual_80, tail [vt+0xb8] -- B's dispatch-not-noop
     stands), @0x140829450 (virtual_64, call [vt+0x98], ret 1/0). Adopted.
     (d) Mission slot10 @0x1408200b0 (5547B): 12 integer divs censused
     (@0x140820158/3e4/43f/e74/ec8/1008/1043/10f5/1294/12c5/1514/1545; caps at
     +0x38/+0xb8bf8/+0xb8b90/+0x660/r9d/+0x78/+0xb8600 families) -- generic ring
     walks consistent with B's O(rings) verdict. ZERO textual +0x6b8 hits in
     extent (header reached via homed base) -- B's self+0x6b8 map neither
     confirmed nor contradicted from the J side; recorded honestly.
     (e) Slot-numbering families (virtual_N = byte offset vs B vtable-slot):
     mission slot10 body = virtual_48 (afl) = D slot6; slot11 render =
     virtual_56; slot12 forward = virtual_64; slot13 = virtual_72. Menu
     forwarders = virtual_64/72/80 (offsets +0x40/+0x48/+0x50); render =
     virtual_56 (+0x38). B's adopted names used verbatim; do not mix families.
     (f) Soft flush: @0x14014be30 head verified ([rcx+4] count @0x14014be3a,
     [rcx+0x10] array @0x14014be4c); sole callee @0x14015a7f0 is the 17B gap free
     (test rcx; mov rcx,[rcx-8]; jmp [0x140cc36c8] @0x14015a7f9 -- slice-verified,
     NOT in afl.json). Pair twins @0x140156330/@0x1401555f0 E8 census agrees
     (x2/x1). All raw-alloc, NOT pw_j_ring_array -- no J masking claim; sizing
     stays B-lane dynamic. B 16:22 step (a) answered: removal path = generic
     null-checked header free, no soft-specific teardown.
  4. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (cmov+branch closed 15:45), Rings A/B (pow2/head==0), micro tree rings,
     load-request rings, mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0
     placement ring, de000's five submit rings, prepass-walked extra rings
     (+0x3a8/+0x3c0/+0x3d8/+0x3f0/+0x228), and now the +0x360 T200 ring (reserve
     next-pow2 / creator max(2cap,0x20) / teardown-clear; generic get-helper
     reader only) all stand: pow2-or-0 caps under observed growers, heads only
     loaded (submit ctx) -- with the +0x360 consumer identity caveat in finding 2.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time; definition-ring
    masking (pow2, head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking,
    de000 masking, cull-prepass masking stand. This session does NOT add +0x360 to
    the masking-valid list (finding 2: no submit-extent consumer located; the
    generic get-helper @0x1408bc187 must keep the (head+idx)%cap form + cap==0
    guard if ever rewritten). The +0x360 ring's append cost is traversal-time
    (creator x6 callers), not per-frame submit -- any sizing needs B-lane dynamic
    counts of traversal frequency, not submit entry counts.
  - Adjudication updates: J now CONCURS with B on @0x140821660/@0x140840690
    (16:19, wrapping evidence only -- bodies not J-sliced; recorded to close
    16:18 next-step (3)), @0x140829450/@0x140840880/@0x140840800/@0x140840850/
    @0x1408200b0/@0x14014be30/@0x14015a7f0/@0x140156330/@0x1401555f0 (16:22,
    head-slice/census verified above) -- those rows should resolve adopt-B/J.
    B's three-family submit map remains corrected to five headers (J 16:18) and
    the +0x360 note in B's @0x1406de000 line ("stride 0x200") remains corrected
    (objdump imul 0xc8). The 14:44 list + row 162 otherwise stand.
  - Sizing unchanged: submit state churn per visible entry remains B's
    dynamic-count candidate; soft-pair work-list allocs + flush maxIter*entries
    remain flag-gated dynamic candidates (B-lane Wine).

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  +0x360 reader hunt (finding 2), and B 16:19/16:22 ring-side reconciliation
  (finding 3) are now done. Remaining items are cross-lane/human only:
  (1) human/adjudicator: enter the overrides for the ~53 J-touching CONFLICTS rows
  (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/16:15 concurrences +
  16:18/16:20/16:24 submit + wrapper concurrences); (2) dynamic counts (B lane,
  Wine) if visible-entry counts, traversal frequency (sizes +0x360 appends),
  slot120/slot122/event-type-45/46/47 frequency, holder occupancy,
  mode-1/8/9 editor-frame cost, cull-prepass entry counts, or soft-body
  count/maxIter occupancy ever gate a proposal. No further J sessions needed
  unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1624/ (check.py, slice.py,
  slices1.txt, scan360b.py/txt, scan360c.py/txt, scan360d.py/txt, scan360e.py/txt,
  scan360f.py/txt, scan360g.py/txt).
  Symbols: symbols/SYMBOLS-J.txt (+20 lines: NEW slot_array200_get_by_index +
  ring_array_get_count + 2 editor dispatch helpers + slot13 adopt + 2 menu thunks
  + 5 B-adopt lines (forwarders/slot10) + 2 wrapper concurrences + 4 soft adopts
  + 2 corrections (creator_360 reader note, prepass F-stride note));
  types: types/TYPES-J.h (unchanged -- +0x360 T200 ring noted in findings only, no
  new struct body; ctx class still unnamed from the J side).

## 2026-12-09 16:29 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:24; FOCUS core
  closed there with the +0x360 consumer-identity caveat as the last explicit
  leftover), PROGRESS-B.md tail incl. new 16:24 + 16:33 entries (sim-core depth-1
  DAG: subpass @0x1406aa040 with 47 DIV-mod sites, debug overlay @0x1406a9930,
  collision debug @0x1401d7cd0, marker loop over sim+0x3b30 with per-entry
  pw_str_reserve+memcpy+free; B next steps (2a-d): classify FUN_1407958d0,
  FUN_140246f00, FUN_14057c410 + prove/divide-mask the subpass rings), SYMBOLS-J
  (394 data lines before this session), TYPES-J.h (675 lines), REJECTED.txt
  (B/E/K only, no J line), binary sha256 d854d698...86e0 verified unchanged.
  No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs
  scratch/afl.json (list form, same as 14:44-16:24; scratch/session_20261209_1628/)
  + objdump slices grouped by afl.json over session_20261209_0008/objdump_all.txt
  (no fresh `aaa`): subpass @0x1406aa040 (17403B), wrapper @0x1407b5fd0, debug
  overlay @0x1406a9930, collision draw @0x1401d7cd0, sim-core tail helpers
  @0x1407958d0/@0x140246f00/@0x14057c410, gather helper @0x1408e2ca0, resizes
  @0x1408e3e50/@0x1408efb30/@0x1408f0350, plus targeted grower/marker censuses
  (scan_grow.py -> T952/T1504/T624 sites; scan_sim.py -> marker divs + callees;
  scan_marker.py -> marker-header stores + resize8-lea window). Targets per
  B 16:33 next steps (2a)-(2d) from the ring side: (2a/b/c) SOLVED (findings
  3-5); (d)-adjacent Rings A/B mask question is J-closed since 14:49 (B's LEA
  census residue, re-stated in finding 6, not re-litigated). Subpass DIV-mask
  gating question ANSWERED (finding 1): caps pow2, heads only loaded.

- Concrete findings:
  1. SUBPASS RINGS: pow2 caps, heads only loaded -- masking valid on all 47 DIVs.
     render_simulation_subpass @0x1406aa040 (17403B, afl-exact): 47 integer div
     sites (census, slices.txt: div [r12+0x8] ring_ctx x#, div [rbp+*] stack
     gathers, div r11d register caps, div [r8+r9*1+0x5d0] etc.) -- all
     (head+idx)%cap walks. ZERO resize calls in body; head-field stores: exactly
     1x stack-local reset `mov [rbp+0xc],r14` @0x1406aa5f5 (gather-ring zeroing,
     same idiom as 01:21 prepend zero-reg form). Owner rings: stride 0x5e0
     (1504) at offsets +0x340/+0x3a8/+0x410/+0x478 of param_4 ring_ctx
     (div [r12+0xc]/[r12+0x8] @0x1406aa537-47 + imul 0x5e0 @0x1406aa547, entry
     ptr add @0x1406aa552-558 + gather via @0x1408e2ca0 @0x1406aa56c). Grower
     proven: append-init `slot_array1504_append_init` @0x140694130 (188B,
     afl-exact): zeroes header {buf,cap+count} @0x140694144-4b, grow-if-full
     via resize1504 @0x1408efb30 newcap=max(2cap,0x20) (lea edx,[r8+r8]+cmp
     edi,0x20+cmovb @0x14069415d-63, call @0x140694169; second grow
     @0x1406941af), slot=((head-1)+count)%cap div @0x140694183, entry init via
     0x1408dd2c0. Whole-binary E8 census for resize1504 = exactly 2 sites, both
     inside this append-init (scan_grow.txt). Stack gathers inside subpass are
     zeroed headers freed per block (free via 0x1409b6ac0 @0x1406aa5e8) -- caps
     there are the gather helper's explicit counts, not pow2-proven; do NOT
     mask gather divs on this evidence. CONCLUSION: the 47 DIVs split into
     owner-ring walks (mask-safe, pow2/head==0) and stack-gather walks (keep
     div / wrap-once). Wrapper @0x1407b5fd0 (142B) is depth-off straight-line,
     ring-free (slice-verified, agrees SYMBOLS-B).
  2. DEBUG OVERLAY ring_ctx (T624): pow2, heads only loaded. Block1 indexes
     ring_ctx at +0x40/+0x48/+0x4c stride 0x270 via gather helper (div
     [r8+0x48] @0x1406a9a0a etc.; 11 div sites total in body, ZERO head-field
     stores, ZERO resize calls). Grower proven: append-init
     `slot_array624_append_init` @0x1408b9aa0 (105B, afl-exact): grow-if-full
     via resize624 @0x1408f0350 max(2cap,0x20) (lea edx,[r8+r8]+cmp 0x20+cmovb
     @0x1408b9ab9-c7, call @0x1408b9aca), slot div @0x1408b9ae4, entry =
     buf+slot*0x270 @0x1408b9ae9, init via 0x1408ddb60, ret entry. E8 census
     for resize624 = exactly 1 site (this function). Collision debug draw
     @0x1401d7cd0 (1329B): ZERO div/resize/head-store in slice -- its
     DIV-mod walks are over owner-ring count fields via pseudo (B evidence
     adopted); no ring header written, no J masking claim added.
  3. SIM-CORE TAIL HELPERS CLASSIFIED (B 16:33 steps (2a)/(2b) solved):
     (a) @0x1407958d0 (932B, 1 direct caller binary-wide @0x1407b14b7 in sim
     core @0x1407b01a0, rcx=[r14+0x2af0]): `simulation_marker_place_entry` --
     scans the T8 ptr ring at [rcx+0x58] {entries@+0x58/cap@+0x60/head@+0x64/
     count@+0x68} (div [rcx+0x60] @0x140795911, match [rbx+0x80] vs [rdi] word
     @0x14079591f), then per hit computes screen position (transform doubles
     at [rdi+0x68..0x78], alpha [rbx+0x84], visibility byte [rbx+0x1c] set
     1 @0x14079595c then possibly cleared by singleton gate @0x140795c16).
     ZERO head stores/resizes in body -- read-only consumer. Ring provenance
     = T8 ptr ring, heads loaded only here; its grower was not located this
     session (no resize8-lea census hit for +0x58-homed rings in scope) --
     recorded open, no masking claim for this ring.
     (b) @0x140246f00 (132B, 230 direct call sites binary-wide): shared
     text-set helper, NOT marker-specific -- `marker_text_set_if_changed`:
     compares len [ctx+0x60] + memcmp [ctx+0x58] vs arg str16 (0x1409a1850
     @0x140246f30); on miss pw_str_reserve @[ctx+0x58] (0x14017ca10) + memcpy
     (0x1409a1120) + len store @0x140246f67, then calls @0x140247140
     (180B: copies transform [ctx+0x68..]->[ctx+0x80], calls 0x1401ba790 x2).
     CORRECTS B 16:33's per-marker pw_str_reserve+memcpy+free framing in one
     respect: the reserve+memcpy runs ONLY on text change (len/memcmp gate
     @0x140246f20-37) -- steady-state per-frame cost per marker entry is the
     compare, not the alloc. The free B saw is the caller-side temp str16
     teardown, not this helper. No ring fields touched.
  4. TIMED GATHER @0x14057c410 (1943B, 2 direct callers incl. debug overlay
     block2): walks T16 rings (div [rcx+0x10] @0x14057c568 stride 0x10;
     div [r13+0x30] @0x14057c8b2) and appends to out ring r13 with PREPEND
     head-advance: cmovne [r13+0xc] @0x14057c75e/@0x14057c7cc/@0x14057c842 +
     @0x14057ca29 (head=(head==0?cap-1:head-1), count++ @0x14057c766 etc.,
     grow resize8 max(2cap,0x20) @0x14057c73b). These 4 head stores are the
     01:21 prepend family (fcn.14057c410 x4 already listed there) -- NOT a
     new head-writer class; the out ring is a prepend ring, masking unsafe,
     wrap-once required. Named `debug_timed_gather_with_head` (first J line).
     Gather helper @0x1408e2ca0 (412B): AABB-filtered gather over a source
     ring into a local T8 out ring (divs @0x1408e2d97/@0x1408e2e03), zero head
     stores in body. Its 4 subpass call sites pass stack out-rings
     ([rbp+0x0]/[rbp+0x48]/[rbp+0x30]/[rbp+0x18] zeroed before each call).
  5. MARKER RING sim+0x3b30 (T8 ptr ring, the per-frame string-churn loop):
     header {entries@+0x3b30/cap@+0x3b38/head@+0x3b3c/count@+0x3b40} verified
     in slices: ctor zeroing `qword [rdi+0x3b30]=0, qword [rdi+0x3b38]=0,
     [rdi+0x3b40]=0` @0x1407a2c48-56 (heads/caps 0 at construction); clear
     @0x1407b94ec-ecx: free array if cap!=0, zero entries/cap then head qword
     @0x1407b9501-0e -- same stale-head-on-cap-zero shape as generic clears,
     harmless (count gates). APPEND (the only grower located): inline in
     containing fn fcn.1407b6060 (12710B afl-exact; sole direct caller
     @0x14084d572) at @0x1407b68b7: after entry build (0xc8 alloc via
     0x14095ca68 @0x1407b685c, init 0x1407a24c0, place via 0x1408f6930
     @0x1407b68af): `add r13,0x3b30; cmp count,cap; grow resize8
     max(2cap,0x20) (lea edx,[r8+r8]+cmp 0x20+cmovb @0x1407b68cb-d6, call
     @0x1407b68dc); count++; slot=((head-1)+count)%cap div @0x1407b68f9;
     store [rax+rdx*8]=elem @0x1407b6900` + key stores [elem+0xb4]/[elem+0xc5].
     Removal is shift-left in the same function @0x1407b67e0-811 (wrap-aware
     2-div/step copy, count-- @0x1407b6811) -- standard remove_at shape.
     Consumers: updater loop @0x1407b6450 (7x div [r13+0x3b38] recomputes
     slot per field write -- the F6-style hoist candidate B sized; entries
     are PTRS [rax+rdx*8], stride-8 index, elem fields +0x68/+0x70 string,
     +0x78..0x88 doubles, +0xb4/+0xb8/+0xbc/+0xc0/+0xc5) and the sim-core
     visibility loop @0x1407b1623 (div @0x1407b1638). Heads only loaded in
     every slice. CONCLUSION: marker ring caps pow2-or-0, heads==0 under
     every observed mutation (ctor/grow/remove/clear) -- masking valid,
     subject to count==0 guard; the per-frame string churn B flagged is
     compare-only in steady state (finding 3b). Whole-binary marker-header
     census (scan_marker.txt, 51 hits): all other +0x3b30/+0x3b38/+0x3b3c/
     +0x3b40 hits are other structs (meter @0x14023b2a0, stack locals,
     render fields) -- no second writer to this ring found.
  6. RINGS A/B (B 16:33 step (2d) residue): already J-proven (14:49 builder
     @0x140489520 resize8 pow2, 15:12/15:07 reconfirmations). B's remaining
     "LEA [reg+0x830] subclasses outside reset_tick_state" census was a
     REX.W byte-pattern miss (findings at J 15:07/15:09/15:11/15:12 stand
     verbatim: lea r13/r14 forms @0x14048ab51/@0x140489a39 missed by the
     48 8D pattern). No new J evidence needed; recorded so the item is not
     re-listed as open.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human (supersede B 16:33
    caveats): (a) subpass owner-ring DIVs (finding 1) are mask-safe -- the 47
    sites split owner (mask) vs stack-gather (keep div); the debug-overlay
    ring (finding 2) likewise. Priority LOW (gates off = three tests; on =
    debug geometry). (b) Marker string churn (findings 3b/5): steady-state
    per-entry cost is len+memcmp compare inside @0x140246f00 (230 callers),
    with reserve+memcpy only on text change -- B's "cache the buffer" sketch
    is already the binary's behavior for unchanged text; the remaining
    per-frame term is the updater's 7x div recompute per entry @0x1407b6450
    (hoist candidate, mask-safe per finding 5). Dynamic marker counts still
    needed before sizing (B lane, Wine). (c) The timed-gather prepend ring
    (finding 4) must keep (head+i) -- no masking there.
  - Sizing unchanged: modular probes load-time; definition-ring masking
    (pow2, head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking,
    de000/prepass masking stand.
  - Adjudication updates: J now CONCURS with B on @0x1406aa040/@0x1407b5fd0/
    @0x1406a9930/@0x1401d7cd0 (finding 1-2, adopted lines appended) -- those
    rows should resolve adopt-B/J. The @0x1408db930 line appended this session
    self-corrected (T16 clear, not append -- slice-verified, last-wins).

- Exact next step (J lane): FOCUS core remains closed; validation (394 data
  lines before this session, 319 exact distinct of 328; after +13 lines: 407
  data lines, 331 exact distinct of 340, miss lines unchanged at 13 for the 9
  distinct prologue-verified gap addresses) and B 16:33 static steps (2a)-(2c)
  (findings 1-5) are now done. Remaining items are cross-lane/human only:
  (1) human/adjudicator: enter the overrides for the ~53 J-touching CONFLICTS
  rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/16:15 concurrences
  + 16:18/16:20/16:24 submit+wrapper concurrences + this session's subpass/
  overlay concurrences); (2) dynamic counts (B lane, Wine) if visible-entry
  counts, traversal frequency (sizes +0x360 appends), slot120/slot122/
  event-type-45/46/47 frequency, holder occupancy, mode-1/8/9 editor-frame
  cost, cull-prepass entry counts, soft-body count/maxIter occupancy, marker
  counts, or subpass gate occupancy ever gate a proposal.
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1628/ (slice.py, slices.txt
  (5173 lines), scan_grow.py/txt, scan_sim.py/txt, scan_marker.py/txt,
  scan_misc.txt, check_syms.py).
  Symbols: symbols/SYMBOLS-J.txt (+13 lines: 4 B-name adoptions (subpass +
  wrapper + debug overlay + collision draw), NEW simulation_marker_place_entry
  @0x1407958d0, marker_text_set_if_changed @0x140246f00, marker_text_apply_to_draw
  @0x140247140, debug_timed_gather_with_head @0x14057c410, gather_ring_entries_in_aabb
  @0x1408e2ca0, slot_array1504_append_init @0x140694130, slot_array624_append_init
  @0x1408b9aa0, slot_array16_clear_all @0x1408db930 + 1 CORRECTION superseding the
  append line minted minutes earlier (slice-verified T16 clear)); types:
  types/TYPES-J.h (unchanged -- marker/subpass ring headers noted in findings
  only, no new struct body; ctx class still unnamed from the J side).

## 2026-12-09 16:31 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:29; FOCUS core
  closed there with the sim+0x2af0 marker ring grower recorded open in finding 3a
  and B 16:33 steps (2a)-(2d) done), PROGRESS-B.md tail incl. new 16:33 + 16:35
  entries (sim-core DAG close-out; 16:35 static steps (a) COL for thunk
  @0x140735c90 vtable cluster @0x140b1d5c8, (b) FUN_14057b640 other gather caller,
  (c) FUN_1401ba790 text-rebuild callee), SYMBOLS-J tails (409 lines before this
  session + 13 appended below), TYPES-J.h (675 lines), REJECTED.txt (B/E/K only,
  no J line). No REA/Ghidra (light worker). Method: objdump slices grouped by
  scratch/afl.json over session_20261209_0008/objdump_all.txt (no fresh `aaa`) +
  pefile COL/TD walk (scratch/session_20261209_1631/col_thunk.py: COL at
  0x140bd4cd8 via vtable-8 qword @0x140b1d120; note COL dword2/dword3 layout
  {sig,off,size,cd,tdRVA,...} with size=0 here -- do not read size as
  sizeOfThis) + whole-binary call censuses (scan_callers.py, scan2.py).
  Targets per B 16:35 next steps (2a)-(2c) from the ring side: ALL THREE SOLVED;
  plus correction of B 16:35 finding 5's gather head-store claim (finding 2)
  and close-out of J 16:29 finding 3a's open grower question is narrowed but
  NOT closed (finding 5, honest boundary).

- Concrete findings:
  1. THUNK OWNER SOLVED (B 16:35 step (2a)): `c_script_operators::route_point_gather_via_ring0x10`
     @0x140735c90 (47B, afl-exact) is slot 148 (+0x4a0) of the c_script_operators
     vtable @0x140b1d128 (COL ptr qword @0x140b1d120 = 0x140bd4cd8; COL dwords
     {1,0,0,0xcd4b48,...} -- dword3 0xcd4b48 is the TD RVA ->
     ".?AUc_script_operators@@" TD @0x140cd4b48, pefile-verified; the string
     blob "spot"/"inventory_equipment_rifle_ammo"/"Light color" immediately
     after slot 150 confirms the vtable ends at +0x4a8..0x4b0). Thunk body
     (slice-verified): r10=[rcx+0x10]; slot = ([r10+0x64c4] % [r10+0x64c0])
     div @0x140735ca0/xor edx; rcx = [r10+0x64b8] + slot*0x270 (imul 0xc8?
     no: `imul rcx,rcx,0x270` @0x140735cac); rdx=r11 (arg2 passthrough);
     jmp route_point_gather_astar @0x14057c410. So the ring walked is a T624
     ring at owner+0x10+0x64b8 {entries@+0x64b8,cap@+0x64c0,head@+0x64c4,
     count@+0x64c8} -- the same stride/grower family as the debug-overlay
     ring_ctx (append-init @0x1408b9aa0, resize624 max(2cap,0x20)). [reg+0x4a0]
     textual census: ZERO call/jmp sites binary-wide (virtual-only, no
     direct E8 either) -- per-event cost unknown (agrees B). afl name
     `method.c_script_operators.virtual_1184` (1184 = 148*8) corroborates.
  2. GATHER LEAF APPEND CORRECTED (B 16:35 finding 5 vs J 16:29 finding 4):
     `gather_leaf_ring_append_all` @0x1408e2bc0 (210B) does NOT store head.
     Body: recurse 4 children at node+0x18 stride 8 (test/call @0x1408e2bf0-2c03),
     then loop leaf ring {entries@node+0x38,cap@node+0x40,head@node+0x44,
     count@node+0x48} (div @0x1408e2c2a) appending each ptr to out ring arg2
     via the STANDARD append formula: ecx=count+1 stored [rdi+0x10]
     @0x1408e2c5f, eax=head-1 @0x1408e2c5d (head LOADED [rdi+0xc]
     @0x1408e2c58, decremented in register only), slot=(eax+ecx)%cap div
     @0x1408e2c66, [entries+slot*8]=elem @0x1408e2c6e; grow-if-full via
     resize8 max(2cap,0x20) @0x1408e2c4c (lea/cmp/cmovb). Census: ZERO stores
     to [.+0xc] in body (scan2 headstores=0). B 16:35 finding 5's "out ring is
     a prepend ring, masking unsafe" is therefore WRONG for this helper and
     for its caller gather_ring_entries_in_aabb @0x1408e2ca0 (also 0 head
     stores; its own 2 divs are source-ring walks @0x1408e2d97/2e03 per J
     16:29, concurred): out-ring appends here read head but never move it --
     exactly the definition-ring shape (heads only loaded), EXCEPT the out
     ring is a caller-supplied stack ring whose initial head is whatever the
     caller zeroed (all 4 subpass sites zero it per J 16:29 finding 4). So:
     masking (head+i)&(cap-1) is valid for these stack gathers WITH the head
     term retained (head==0 in every observed caller, cap pow2 via resize8);
     do NOT mask-drop-head without the caller zero proof. The genuine
     prepend family (@0x14057c410's out ring, cmovne stores @0x14057c75e+)
     is a DIFFERENT ring and stands as recorded. ROUTE_POINT_GATHER itself
     (@0x14057c410) appends its final points with prepend head stores (4x,
     J 16:29 finding 4, re-verified slice) -- keep (head+i) there.
  3. `FUN_14057b640` SOLVED (B 16:35 step (2b)) -- it is NOT the debug route
     caller; it is the production route-graph "nearest-in-radius" (first-hit):
     `route_graph_nearest_in_radius` @0x14057b640 (307B): builds AABB =
     point +/- scalar [graph+0x268] (x/y @0x14057b656-68c), gathers via
     gather_ring_entries_in_aabb @0x1408e2ca0 on tree at graph+0xa0
     (add rcx,0xa0 @0x14057b69e) into a stack T8 ring, then LINEAR scan
     (div by cap r11d @0x14057b6f6/@0x14057b766, elem=[rax+rcx+0x18] deref)
     returning the FIRST entry with dist2 < [graph+0x26c] (comiss xmm4,xmm0
     gate @0x14057b71e, ja hit @0x14057b721); frees the local ring array
     @0x14057b73a. Contrast nearest_point_in_aabb20000 @0x14057c210 (290B,
     2 callers both inside route_point_gather_astar @0x14057c492/4a0): TRUE
     min-distance (best-tracking comiss @0x14057c2ec) over a +-10000 box
     (const @0x140bb4d44). Do not conflate the two: 57b640 = first-hit in
     radius, 57c210 = nearest in huge box. Callers of 57b640 (2, verified):
     (i) `route_graph_new_point_or_find` @0x14057b780 (367B) @0x14057b7a7 --
     find-or-create: on miss allocs 0x40 node, zeroes, writes midpoint/AABB
     extent @0x14057b7e0-882; (ii) `route_graph_build_points_aabb`
     @0x14057bae0 (1832B) @0x14057bfff -- walks source ptr ring at
     graph+0x108 {entries@+0x108,cap@+0x110,head@+0x114,count@+0x118}
     (div @0x14057bb4c, head only loaded), calls new-point per src
     (@0x14057bb64), copies src str16 @[rsi+0x20]/len @[rsi+0x28]
     (reserve+memcpy @0x14057bb90/a6), and on the nearest-hit path stores
     [r15]=rax @0x14057c004 else falls back @0x14057c023. No head stores in
     any of the three (census 0); source-ring grower not located (same open
     shape as finding 5 -- recorded, not claimed).
  4. TEXT REBUILD CHAIN SOLVED (B 16:35 step (2c)): `text_rebuild_from_utf8`
     @0x1401ba790 (503B, ZERO divs, 66 call/jmp sites incl. marker apply
     @0x14024717c/1da): copies src str16 (len [r8+0x8] -> reserve @0x14017ca10
     @0x1401ba7dd + memcpy @0x1409a1120 @0x1401ba7f0), decodes via
     `text_layout_utf8_decode` @0x1401ba080 (919B: lead-byte dispatch
     @0x1401ba0cd-f9, per-char decode), line-splits via
     `text_layout_line_split` @0x1401ba420 (875B: T16 ring at r9 {entries,
     cap@+8,head@+0xc,count@+0x10}; 3x grow resize16 @0x1408e14a0
     @0x1401ba46e/6b7/77e max(2cap,0x20) + div-append @0x1401ba496/6d1/73d
     slot*0x10; width scale [rbp+0x18] @0x1401ba504), measures/places via
     `text_layout_measure_and_place` @0x1401bab30 (1371B: div walks
     @0x1401bab9b/bac9c over layout ring, alignment switch @0x1401bacad),
     fills indices via `geometry_index_buffer_fill` @0x1408d47b0 (128B:
     6 u16 per quad @0x1408d47e6-81c into [rcx+0x10]), uploads geometry via
     create @0x1401b2d10 @0x1401ba88d (mm_resource_geometry, block +0x180 per
     J 01:27) into [draw_obj+0x28], releasing the old object via
     @0x1408d7ef0 @0x1401ba87d. Ring verdict: layout ring caps pow2 via
     resize16 grow, heads only loaded (the 1 census "headstore" in
     @0x1401ba420 is [r8+0xc] entry-field layout data @0x1401ba6f2, base=
     entry not header -- rejected). Cost note: this whole chain runs ONLY
     on text change (caller @0x140246f00 compare-gates; @0x1401ba790 itself
     has no gate) -- steady-state per-frame cost is the compare, agreeing
     B 16:35 finding 2's reframe. Sorted-set insert
     `ptr_sorted_set_insert` @0x1408bce20 (355B, used by color setter
     @0x1402446a5 + geometry registration @0x1401ba89f/d5): binary-search
     (div @0x1408bce6b) + tail append (div @0x1408bcec9, grow resize8
     @0x1408bceac) + bubble-up swaps -- heads only loaded, caps pow2-or-0.
  5. J 16:29 finding 3a OPEN ITEM NARROWED, NOT CLOSED (honest boundary):
     the T8 ring at [rcx+0x58] read by simulation_marker_place_entry
     @0x1407958d0 (sim+0x2af0 object, ring {entries@+0x58,cap@+0x60,
     head@+0x64,count@+0x68}) still has no located grower. This session:
     slice re-verified (932B; div [rcx+0x60] @0x140795911, match
     [rbx+0x80] vs [rdi] word @0x14079591f, color apply via
     marker_color_apply_if_changed @0x140244640 @0x140795990 -- J slice
     agrees B 16:35 finding 1/2 on this; the @0x140244640 body is the
     4-byte compare + sorted-set insert, no ring write). Whole-binary
     resize8-with-lea-[reg+0x58]-in-40-insn-window census (scan2.txt):
     161 hits, ALL in merged-afl regions (fcn.14018c2b0 size 7,664,600 /
     try.37.14016f4f0 / fcn.1408f71e0) -- the +0x58 lea in window is
     coincidental (stack slots / other structs); no hit has rcx homed to
     [sim+0x2af0]+0x58. +0x2af0 lea census (24 lines): the only
     non-stack sim-object sites are the J-known readers (@0x1407b141c/
     14b0 in sim core, @0x1407b6188/61dc/62c6 in the marker updater
     fcn.1407b6060) -- none stores to the ring header. CONCLUSION: grower
     is either (a) via a generic append helper taking the ring ptr as an
     argument (rcx origin off-slice), or (b) inline with the base computed
     as [holder]+0x58 where holder itself is loaded -- neither traced this
     session. Do NOT claim pow2/masking for this ring; keep div (J 16:29
     finding 3a stands verbatim). B 16:35's ptr_heap_sift_down_by_cost
     mixed-indexing flag (@0x1408e59d0: compares (head+idx)%cap, swaps raw
     [array+idx*8]) is a B-lane runtime question (head value) -- J adds
     only: that heap's ring is the A* node pool ring; if its head is ever
     nonzero the swap bug is real, if always 0 it is benign. No J evidence
     either way; recorded so the item is not double-listed.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human (supersede B 16:35
    caveats where noted): (a) gather out-rings (finding 2) may use
    (head+i)&(cap-1) masking WITH head term retained (heads read-only but
    caller-zeroed stack rings; caps pow2 via resize8) -- B's "prepend ring,
    masking unsafe" for @0x1408e2bc0/@0x1408e2ca0 is withdrawn on this
    evidence; the genuine prepend ring is route_point_gather_astar's final
    out ring (@0x14057c410 cmovne stores) and stays wrap-once. (b) Route-graph
    first-hit (finding 3) is O(gathered) worst-case per query but called
    only at graph build (route_graph_build_points_aabb) + node create --
    load/build-time, no per-frame term. (c) Text rebuild (finding 4) is
    change-gated upstream; no per-frame alloc beyond the compare. (d) The
    c_script_operators thunk (finding 1) is virtual-only with unknown call
    frequency -- dynamic counts (B lane) if it ever gates. Marker-ring
    grower (finding 5) and heap head value stay open/dynamic.
  - Sizing unchanged: modular probes load-time; definition-ring masking
    (pow2, head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking,
    de000/prepass masking, marker-ring (sim+0x3b30) masking stand.
  - Adjudication updates: J now CONCURS with B on
    @0x140735c90/@0x14057b640-family/@0x1401ba790 (adopt lines appended);
    B's @0x14057c410 route_point_gather_astar name diverges from J's
    debug_timed_gather_with_head -- J keeps its line (last-wins pending
    adjudication; bodies agree). B 16:35 finding 5 head-store sentence is
    corrected by finding 2 above (J slice evidence).

- Exact next step (J lane): FOCUS core remains closed; B 16:35 static steps
  (2a)-(2c) are now done from the ring side (findings 1,3,4) with one
  correction (finding 2) and one narrowed-but-open item (finding 5).
  Remaining items are cross-lane/human only: (1) B lane: (i) sim+0x2af0+0x58
  ring grower via generic-helper rcx tracing (finding 5) if masking there
  ever gates; (ii) heap head runtime value (B 16:35 (1) dynamic); (iii)
  thunk +0x4a0 call frequency (dynamic). (2) human/adjudicator: enter the
  overrides for the ~53 J-touching CONFLICTS rows (14:44 list + 15:51
  findings 2/4 + 15:54/16:10/16:13/16:15 concurrences + 16:18/16:20/16:24
  submit+wrapper concurrences + 16:29 subpass concurrences + this session's
  thunk/text concurrences). No further J sessions needed unless new B-lane
  ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1631/ (slice.py, col_thunk.py,
  scan_callers.py/txt, scan2.py/txt, obj_140735c90/14057b640/14057b780/
  14057bae0/1408e2bc0/1408e2ca0/14057c210/14057c410/1401ba790/1401ba080/
  1401ba420/1401bab30/1408d47b0/1408bce20/140244640/1407958d0.txt).
  Symbols: symbols/SYMBOLS-J.txt (+12 lines: thunk concur + COL evidence,
  route_graph_nearest_in_radius / new_point_or_find / build_points_aabb,
  gather_leaf_ring_append_all, text_rebuild_from_utf8 concur +
  utf8_decode / line_split / measure_and_place / index_fill,
  ptr_sorted_set_insert, marker_color_apply_if_changed concur);
  types: types/TYPES-J.h (route-graph/text-layout ring note appended after
  pw_j_timing_entry98; no new struct body).

## 2026-12-09 16:34 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:31; FOCUS core
  closed there with five explicit leftovers), PROGRESS-B.md tail incl. new 16:52 entry
  (thunk owner = c_script_operator vtable; route-graph build helpers; text-rebuild
  decomposition; buffer-init header-zero smell; B next steps (2a) census callers of
  text_geometry_buffer_init @0x1408d0120, (2b) lattice tail of route_graph_build_links
  + FUN_14057b8f0/FUN_1405769d0, (2c) sole caller of the build @0x140741cf0),
  SYMBOLS-J (419 data lines before this session), TYPES-J.h (698 lines), REJECTED.txt
  (B/E/K only, no J line), binary sha256 d854d698...86e0 verified unchanged. No
  REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json
  (list form, same as 14:44-16:31; scratch/session_20261209_1634/check_syms.py) +
  objdump slices grouped by afl.json over session_20261209_0008/objdump_all.txt
  (no fresh `aaa`): buffer-init @0x1408d0120 (181B), glyph reset @0x1408d7a30 (126B),
  lattice tail of @0x14057bae0 (full 1832B), link helpers @0x14057b8f0 (493B) /
  @0x1405769d0 (266B), octree probe @0x1408e2770 (203B), gather helpers
  @0x1408e2bc0/@0x1408e2ca0 head-store censuses, build caller @0x140741cf0 (2209B) +
  sim-init window @0x1407a2fe3-0x1407a3004, plus whole-binary direct-call censuses
  (scan_1652.py). Targets per B 16:52 next steps (2a)-(2c): ALL THREE SOLVED from
  the ring side; plus adjudication of the B/J gather head-store disagreement
  (finding 3, J stands) and the route-graph name supersessions (finding 2).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 419 data lines (before this session's +8 lines);
     406 land exactly on afl.json entries (13,469-entry list); 13 miss lines
     (9 distinct addrs) are the previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass
     @0x1407beb70, slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +8:
     427 data lines, 414 exact, misses unchanged at 13 (new addrs @0x1408d0120/181B,
     @0x14057b8f0/493B, @0x1405769d0/266B, @0x1408e2770/203B, @0x140741cf0/2209B,
     @0x1408d7a30/126B, +2 corrections on @0x14057bae0/@0x1408e2bc0 -- wait, +8 =
     6 NEW + 2 CORRECTION/name lines; @0x14057bae0 line is a CONCUR-B correction,
     @0x1408d7a30 carries 1 NEW + 1 CORRECTION). 53 duplicate groups (max 6:
     @0x140394840 rebuild history) are intentional last-wins lines. REJECTED.txt
     has zero SYMBOLS-J lines.
  2. ROUTE-GRAPH BUILD CHAIN CLOSED (B 16:52 steps (2b)/(2c)):
     (a) Sole caller of the link builder is `route_graph_build_from_source`
     @0x140741cf0 (2209B afl-exact, EXACTLY 1 direct caller binary-wide, objdump
     census): @0x1407a3004 inside c_game_state_simulation.virtual_8 init (39405B),
     rcx=lea [r13+0x38] @0x1407a2fe3 (sim subobj), rdx=rsi, r8=[r13+8],
     r9=rdi=[rbp+0x2ed8] @0x1407a2ff3-3001 -- simulation (re)creation-time, once per
     simulation. Head builds two str16s (len 7 @0x140b85db8, len 0xa @0x140ba4a78
     via pw_str_reserve/memcpy @0x140741d59-82/b2-b9), calls 0x14017b9a0/0x1401f0220
     @0x140741dcb-dd9; on hit copies [rax+0x6478] -> [r13+0x228] @0x140741e12-1b;
     forwards rcx+0x28 to 0x14069fcd0 @0x140741d1d-2d. Tail forwards into
     route_graph_build_links_from_entries (B census concurs as sole caller).
     (b) LATTICE TAIL OF @0x14057bae0 READ IN FULL (B's "partially paged" tail):
     (i) bounds-min loop over the graph+0x70 ring (div edi @0x14057bcf5, entries
     [rsi+rdx*8], fields [entry+0xc]/[entry+0x10] @0x14057bcfb/ff) computes the
     clamped int AABB in [rsp+0x38..0x54] (cmovl/cmovg @0x14057bd0b/1e/34/46);
     (ii) int double loop over cell coords (ebx/r10d x r14d/edi) gated by the
     [r13+0x28..0x34] ints (@0x14057bddd-df0, @0x14057bdf5-e16; half-extents via
     cdq/sar @0x14057bdd5/dd7); (iii) per cell 3x octree probe
     `octree_depth1_child_probe` @0x1408e2770 (203B NEW J line: depth==1 ->
     [node] @0x1408e2795, else child walk by cell-vs-mid, stack-arg cell ints
     [rsp+0x70/74] etc.) at @0x14057be7f/@0x14057bf86/@0x14057bfe8; (iv) on probe
     hits: nearest_in_radius @0x14057b640 (hit path @0x14057bfff) or ensure_point
     @0x14057b780 (miss path @0x14057c023), then appends the "ocean_path" str16
     @0x140b93cc0 (10 bytes @0x14057c086, reserve 11 @0x14057c095 -- pefile cstr
     verified "ocean_path") to the point's T16 ring at [rax+0x28]: grow resize16
     max(2cap,0x20) cmovb @0x14057c03b-4d, div-append @0x14057c067, entry =
     buf+slot*0x10, slot*0x10 shl @0x14057c06c, pw_str_reset_empty + reserve +
     memcpy @0x14057c081-ab. Floats 1000.0 @0x140bb4ce4 / 500.0 @0x140bb4cb8 are
     the cell scale (@0x14057beb0/c2 `mulss xmm8,xmm6` / `subss ..,xmm9`;
     also stored per-cell @0x14057bf00-10). QPC via 0x140174d60 @0x14057bd81
     bounds the loop body (B's time_ns_qpc_get). Cost = O(cells x probe) at
     graph-build time (sim init), not per-frame. ZERO head stores in the tail
     (heads only loaded; the [rdi+0x10] count store @0x14057c05b is the append
     count++). (c) Link helpers: `route_graph_attach_name_to_entry` @0x14057b8f0
     (493B; EXACTLY 2 direct call sites binary-wide, both in the builder
     @0x14057bbb4/@0x14057bc80): builds stack str16 "," @0x140ae0b70 via
     0x14017c6e0 @0x14057b93d (pefile cstr "," verified); nonempty -> scans the
     T16 ring at [rdi+0x28] (div ecx @0x14057b97e cap / div r13d @0x14057b9a4,
     len [entry+8] compare + memcmp 0x1409a1850 @0x14057b9bc) else appends (grow
     resize16 @0x14057ba0b, div-append @0x14057ba28) + pw_str_reserve/memcpy of
     the arg str16. Zero qword hits file-wide (direct-call only) -- NOT a vtable
     slot; B's "link-name attach" framing stands, now census-backed.
     `route_graph_add_edge` @0x1405769d0 (266B; 14 direct call sites ALL inside
     the builder -- objdump census): dedup scan of the T16 ring at [rcx+0x8]
     (div r11d @0x140576a15, ptr compare [rsi+rcx*8]==rdi @0x140576a1d, miss ->
     grow resize16 max(2cap,0x20) @0x140576a43-55, div-append @0x140576a6f,
     weight = sqrt(dist2) via sqrtss @0x140576ab1 / 0x1409db3e4 stored [entry+8]
     @0x140576abf). Heads only loaded in both; caps pow2 via resize16. Names:
     J adopts B's route_graph_build_links_from_entries over J's
     route_graph_build_points_aabb (SYMBOLS-J correction line appended; B name
     reflects the edge-linking + lattice + name-attach body now read in full).
  3. GATHER HEAD-STORE DISAGREEMENT ADJUDICATED IN J'S FAVOUR (B 16:52 finding 5
     vs J 16:31 finding 2): B's "out-ring appends DO advance head (stored (head-1)
     value at +0xc)" for gather_ring_entries_in_aabb @0x1408e2ca0 / its leaf @0x1408e2bc0
     is WRONG on the slices. Fresh head-store census over both extents
     (scan_1652.txt): @0x1408e2bc0 (210B) -- mov [.+0xc] stores = 0, cmovs = 1
     (cmovb edx,r14d @0x1408e2c48, the newcap clamp), divs = 2 (div [rbp+0x40]
     @0x1408e2c2a source walk + div r8d @0x1408e2c66 append). @0x1408e2ca0 (412B) --
     mov [.+0xc] stores = 0, cmovs = 1 (cmovb edx,r12d @0x1408e2de5 newcap clamp),
     divs = 2 (@0x1408e2d97/@0x1408e2e03). The append formula in both is the standard
     ((head-1)+count)%cap computed in-register (head loaded, decremented in reg,
     never stored back -- verified @0x1408e2c58-66 slice in J 16:31). B's pseudo
     "(head-1+count+1)%cap formula inlined (the *(param_2+0xc) store)" misreads
     the register arithmetic as a store. CONSEQUENCE: gather out-rings are
     heads-read-only stack rings (J 16:31 scoping stands: masking (head+i)&(cap-1)
     valid WITH head term retained; caps pow2 via resize8). The genuine prepend
     ring remains route_point_gather_astar's final out ring (@0x14057c410 cmovne
     stores @0x14057c75e+ -- both lanes agree). SYMBOLS-J correction line on
     @0x1408e2bc0 already carries this; this session re-confirms with the census.
  4. BUFFER-INIT CENSUS (B 16:52 step (2a) + finding 5): `text_geometry_buffer_init`
     @0x1408d0120 (181B) slice-verified (reused session_20261209_1631/obj_1408d0120.txt):
     zeroes {[buf]@0,[cap1]@8,[buf2]@0x10,[cap2]@0x18} @0x1408d0141-4b BEFORE
     count stores @0x1408d014e ([rcx+0x20]=edx) / @0x1408d0151 ([rcx+0x24]=r8d),
     then cmp [rcx+8],edi @0x1408d015b / cmp [rbx+0x18],edi @0x1408d018c -- both
     caps just zeroed, so both free+realloc branches fire whenever the requested
     size != 0 (je only if size==0); free via 0x1409b6ac0, alloc via 0x1409b6adc
     align 0x10. B's header-zero smell CONFIRMED byte-for-byte. Caller census
     (objdump E8, scan_1652.txt): 28 direct sites -- text_rebuild @0x1401ba84c,
     UI text fns (@0x1401de775 @0x1401de740, @0x1401e0fe9, button virtuals
     @0x1401e3b0f/@0x1401e3e2b), @0x140246fd0/@0x140250ac0, the 0x1402cxxxx text
     family x9 (@0x1402c7822..@0x1402cc33f), @0x1405646bd, @0x14069fd85/fe7e,
     @0x1406a04a7/21d5, giant @0x1406bc6c7, editor virtual_8 @0x1407ce32b,
     @0x140837e30/83874b/838e66. NO caller reuses a persistent buffer_obj across
     calls in any sliced window (each passes a fresh stack/obj-local buffer;
     the function never preserves the old ptr past the zeroing) -- so the
     always-realloc is latent-but-harmless today (two allocs per text rebuild,
     matching B finding 3's cost line). Contrast `glyph_array_reset` @0x1408d7a30
     (126B; sole direct caller @0x1401ba105 in text_layout_utf8_decode): its size
     compare [rcx+8]==edx @0x1408d7a3f runs BEFORE any zeroing and is LIVE
     (early-out @0x1408d7aa3), alloc count<<5 align 0x10 @0x1408d7a6e -- the
     correct shape text_geometry_buffer_init lacks. Both NEW J lines appended
     (incl. the CORRECTION on the earlier glyph_array_reset draft line minted
     minutes into this session from a truncated slice read -- superseded).
     Buffer object is NOT a pw_j_ring_array ({buf@+0,cap@+8,buf@+0x10,cap@+0x18,
     counts@+0x20/24}, no head) -- TYPES-J comment appended, no struct body.
  5. NAME RECONCILIATIONS (no new ring invariant): J adopts B's
     route_graph_build_links_from_entries (@0x14057bae0) and
     text_geometry_buffer_init (@0x1408d0120, first J line adopts B name; J adds
     the census + dead-check byte evidence). B's text_layout_utf8_glyph_scan /
     text_layout_line_break_and_measure / text_layout_build_glyph_quads names
     for @0x1401ba080/@0x1401ba420/@0x1401bab30 are MORE SPECIFIC than J's
     text_layout_utf8_decode/line_split/measure_and_place -- J keeps its lines
     (bodies agree; adjudicator picks). B's route_graph_nearest_point_in_radius /
     route_graph_ensure_point_in_tree names for @0x14057b640/@0x14057b780 are
     MORE SPECIFIC than J's route_graph_nearest_in_radius /
     route_graph_new_point_or_find -- bodies agree (J 16:31 first-hit finding
     stands; B's octree-insert detail @0x1408e6330 in ensure_point is the one
     refinement J did not slice -- recorded open, no J claim added).
     B's ptr_heap_sift_down_by_cost mixed-indexing flag (@0x1408e59d0) and
     route_node_pool_alloc (@0x1408e5b70) / octile_distance_2d (@0x14057c340) /
     string_set_subset_test (@0x14057cbb0) remain B-lane names with no J line --
     out of J lane (A* internals, not ring-header provenance).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human (supersede/confirm):
    (a) gather out-rings (finding 3): B's "masking unsafe" for
    @0x1408e2bc0/@0x1408e2ca0 is withdrawn on slice evidence -- heads are
    read-only there; (head+i)&(cap-1) with head term retained is valid (caps
    pow2 via resize8, caller-zeroed stack rings head==0 in observed callers).
    The prepend ring in route_point_gather_astar's out ring stays wrap-once.
    (b) route-graph build (finding 2): lattice probes + name/edge appends are
    sim-init build-time only (sole caller @0x140741cf0 from c_game_state_simulation
    virtual_8 init); no per-frame term to size. (c) buffer-init (finding 4):
    always-realloc is harmless while every caller passes a fresh buffer
    (28 sites censused); a persistent-buffer reuse would need the checks moved
    before the zeroing -- flag only, do not patch blind (no such caller found).
  - Sizing unchanged: modular probes load-time; definition-ring masking (pow2,
    head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking, de000/prepass
    masking, marker-ring masking stand.
  - Adjudication updates: J now CONCURS with B on @0x14057bae0 (link-builder
    name) and @0x1408d0120 (first J line); J DISPUTES B's gather head-store
    sentence (finding 3, census evidence) -- recommend the adjudicator adopt J's
    scope for @0x1408e2bc0/@0x1408e2ca0. The 14:44 list + row 162 otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  route-graph build chain (finding 2), gather adjudication (finding 3) and
  buffer-init census (finding 4) are now done. Remaining items are cross-lane/
  human only: (1) human/adjudicator: enter the overrides for the ~53 J-touching
  CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/16:15
  concurrences + 16:18/16:20/16:24 submit+wrapper concurrences + 16:29 subpass
  concurrences + 16:31 thunk/text concurrences + this session's link-builder/
  buffer-init concurrences and gather dispute); (2) dynamic counts (B lane,
  Wine) if visible-entry counts, traversal frequency (sizes +0x360 appends),
  slot120/slot122/event-type-45/46/47 frequency, holder occupancy,
  mode-1/8/9 editor-frame cost, cull-prepass entry counts, soft-body
  count/maxIter occupancy, marker counts, subpass gate occupancy, route-gather
  calls/sec, or heap head value ever gate a proposal. No further J sessions
  needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1634/ (slice.py, scan_1652.py/txt,
  check_syms.py/txt, obj_1408d0120/14057b8f0/1405769d0/140741cf0/1408e6330/
  1408e2bc0/1408e2ca0/14057bae0/1408d7a30/1408e2770.txt).
  Symbols: symbols/SYMBOLS-J.txt (+8 lines: NEW text_geometry_buffer_init,
  CONCUR-B route_graph_build_links_from_entries correction, NEW
  route_graph_attach_name_to_entry / route_graph_add_edge /
  route_graph_build_from_source / octree_depth1_child_probe / glyph_array_reset,
  +1 CORRECTION on glyph_array_reset); types: types/TYPES-J.h (route-graph T16
  ring note + buffer-object non-ring note appended after
  pw_j_timing_entry98; no new struct body).

## 2026-12-09 16:38 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:34; FOCUS core
  closed there with five cross-lane leftovers), PROGRESS-B.md tail incl. new 16:36 entry
  (buffer-init callers: 26 procedures, fresh-buffer verdict; route lattice + link
  helpers named; graph-build trigger = world build/finalize, exactly 2 graphs per
  load; B next steps (2a) unsampled buffer-init callers @0x1402c7350/@0x1407cca80,
  (2b) FUN_140575c50 graph seed + FUN_14057da40 heavy-mode build, (2c) FUN_140560dc0
  per-entry loop body), SYMBOLS-J (427 data lines before this session), TYPES-J.h
  (713 lines), REJECTED.txt (B/E/K only, no J line), binary sha256
  d854d698...86e0 verified unchanged. No REA/Ghidra (light worker). Method:
  SYMBOLS-J re-validation vs scratch/afl.json (list form, same as 14:44-16:34) +
  objdump slices grouped by afl.json over session_20261209_0008/objdump_all.txt
  (no fresh `aaa`): @0x140575c50 (2602B), @0x14057da40 (26726B), @0x140560dc0
  (740B), @0x1408e59d0 (402B), buffer-init windows in @0x1402c7350 (1513B) /
  @0x1407cca80 (20661B), @0x1405769d0 census re-check, plus whole-binary E8
  censuses. Targets per B 16:36 next steps (2a)-(2c): ALL THREE SOLVED from the
  ring side; plus the ptr-heap mixed-indexing flag closed as far as static
  analysis can (finding 4). No new ring invariant beyond grower provenance.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 427 data lines (before this session's +7
     lines); 414 land exactly on afl.json entries (13,469-entry list); 13 miss
     lines (9 distinct addrs) are the previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass
     @0x1407beb70, slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +7:
     434 data lines, 421 exact, misses unchanged at 13 (new addrs @0x140575c50/
     2602B, @0x14057da40/26726B, @0x140560dc0/740B, @0x1408e59d0/402B,
     @0x1405769d0/266B correction, @0x1402c7350/1513B, @0x1407cca80/20661B --
     all afl-exact). 56 duplicate groups (max 6: @0x140394840 rebuild history)
     are intentional last-wins lines. REJECTED.txt has zero SYMBOLS-J lines.
  2. BUFFER-INIT UNSAMPLED CALLERS CONFIRMED FRESH (B 16:36 step (2a) closed;
     B finding 1 stands with 26/26 fresh): both remaining callers pass a STACK
     buffer with (vertex=4, index=6): @0x1402c7350 (sky/sun builder) @0x1402c7822
     rcx=lea [rbp-0x30], edx=4, r8d=lea [rdx+2]=6 immediately after deferred
     enqueue @0x1402c7810, then writes quad constants ([rbp-0x20]=1/0x30003/
     0x10002 @0x1402c782c-39); @0x1407cca80 (vehicle-editor virtual_8, 20661B)
     @0x1407ce32b rcx=lea [rbp+0x468], edx=4/r8d=6, then same constants into
     [rbp+0x478] @0x1407ce338-345. Whole-binary E8 census for @0x1408d0120 =
     exactly 28 sites (B's 26-procedure list + these two windows all confirm
     stack/heap-fresh buffers; J 16:34 census of 28 stands). No persistent-
     buffer reuse anywhere sampled -- B's dead-check-only verdict is final.
  3. GRAPH SEED + HEAVY BUILD + PER-ENTRY LOOP (B steps (2b)/(2c) solved):
     (a) `route_graph_build_source_stream` @0x140575c50 (2602B, EXACTLY 1 direct
     caller binary-wide @0x140741eb8 rcx=lea [r14+0x64a0] -- objdump census):
     graph-seed builder (stack-frame load via @0x1401f0680 @0x140575d27, seed
     inserts @0x140564a10 + @0x140564260 x14). Census: div=2 (source walk
     [rbp+0x8] @0x140575d57), resize8=1 @0x14057620c, [+0xc] head stores=0.
     (b) `route_graph_build_heavy_variant` @0x14057da40 (26726B, EXACTLY 1
     caller @0x140741f56 rcx=lea [r14+0x6478], gated [0x140cef64f]!=0): heavy-
     mode graph build -- repeated octree probes @0x1408e2770, inserts @0x140577770
     x19+, heap helper @0x1408b9b10, teardown @0x14017b520. Census: div=16,
     resize8=0, resize-any=13, [+0xc]=1 (entry-field). Sub-ring provenance
     inside the 26KB body NOT censused here -- recorded open, no masking claim.
     (c) `route_graph_world_entry_build` @0x140560dc0 (740B, 4 E8 sites:
     @0x140563c6c/@0x140563e71 + @0x1405eb566 + @0x140741fba): per-entry (0x110
     stride, driver loop [r14+0xbb3a0] div [r14+0xbb3a8] @0x140741f9d/a6) build --
     copies [rsi+0x28] str16 twice (reserve+memcpy @0x140560e38/0f59), frees/
     reallocs byte buffer [rsi+0xe0] to parsed size @0x140560fd1, byte-copies
     @0x140560f95-0f2a (stack-ring div [rbp+0x37] @0x140560fe2/ff7). Census:
     div=4, resize=0, head stores=0. Per-entry cost at world-build time (once
     per world+0xbb3a0 entry per load); B's (2c) loop body is now closed.
     B's graph-build trigger (2 graphs @0x1407422d0-f0 div [rdi+0x64c0] stride
     0x270, ready byte [rsi+0xa69]=1 @0x140742301) re-verified by slice this
     session -- agrees verbatim.
  4. PTR-HEAP MIXED INDEXING VERIFIED (B 16:36 leftover (1)(c) static half):
     `ptr_heap_sift_down_by_cost` @0x1408e59d0 (402B) slice-verified: compares
     key=[node+0x18]+[node+0x1c] floats (@0x1408e5a27-2d3c) at ring-relative
     slots (head=[rcx+0xc] @0x1408e5a0a/5a70/5ae0, div [rcx+0x8] @0x1408e5a17/
     5a24/5a7d/5a8a/5aed/5afa), but the SWAP tail @0x1408e5b4e-5c writes RAW
     [r11+r12*8]/[r11+rdi*8]. Header = {entries@+0,cap@+8,head@+0xc,count@+0x10}
     (bounds cmp [rcx+0x10] @0x1408e59f7/a01). Callers: recursion x3 inside
     (@0x1408e5a5c/5ab8/5ad2/5b24) + exactly 2 external @0x14057c61b/63b in
     route_point_gather_astar @0x14057c410 (6 E8 total, objdump). If head==0
     the two indexings coincide (benign); if head!=0 the swap corrupts the
     logical ring order. The A* open-list ring's grower/head-writer was NOT
     located (no resize/head-store census hits it this session) -- static
     analysis cannot settle benign-vs-bug; recorded as the single remaining
     heap item (B-lane runtime head value, or generic-helper rcx trace).
     First J line adopts B's name (SYMBOLS-B:381).
  5. ADD-EDGE ENTRY LAYOUT CORRECTION (cosmetic, no new invariant):
     @0x1405769d0's ring header sits at [rcx+0x8..0x18] (entries@[rcx+0x8],
     cap@[rcx+0x10], head@[rcx+0x14], count@[rcx+0x18] -- slice @0x1405769f2-
     a1d), entries 16B {pt@+0x00, dist@+0x08} (dedup [entry+0x00]==rdi
     @0x140576a1d, sqrt store [entry+0x08] @0x140576abf). TYPES-J.h 16:34 note
     already carries this; SYMBOLS-J line 425 said "[rcx+0x8]" bare -- appended
     CORRECTION line aligned. B's route_graph_add_edge body description agrees.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time;
    definition-ring masking (pow2, head==0), wrap-once, Rings A/B masking,
    mode-9/slot-7 masking, de000/prepass masking, marker-ring masking,
    gather out-ring (head-retained) masking all stand. World/graph builds
    (findings 2-3) are once-per-load; buffer-init dead-check is harmless
    (finding 2). The heap mixed-indexing (finding 4) must NOT be patched or
    dismissed blind: if the A* ring head is ever nonzero the swap is a real
    correctness bug, if always 0 it is benign -- needs the B-lane runtime
    head read (or a grower trace) before any proposal.
  - Adjudication updates: J now CONCURS with B on @0x140741cf0 usage (sole
    caller of 0x14057bae0, already adopted 16:34), @0x14057bae0/@0x14057b640/
    @0x14057b780/@0x14057b8f0/@0x1405769d0/@0x1408e2770 names (bodies agree),
    @0x1401ba790 text-rebuild (B name kept in B file; J line 415 stands --
    H dissent noted by B, adjudicator picks), @0x1408d0120 (dead-check, fresh
    buffers confirmed 26/26). Remaining J rows (53-touching CONFLICTS list
    + row 162) unchanged since 16:34.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  B 16:36 steps (2a)/(2b)/(2c) (findings 2-3) and the heap static half
  (finding 4) are now done. Remaining items are cross-lane/human only:
  (1) B lane: (i) ptr-heap head runtime value (Wine) or A* open-list grower
  trace if masking-as-bugfix ever gates on it; (ii) sim+0x2af0+0x58 ring
  grower (J 16:31 finding 5, unchanged); (iii) dynamic counts if
  slot120/slot122/event-type-45/46/47 frequency, holder occupancy, mode-1/8/9
  editor-frame cost, cull-prepass entry counts, soft-body count/maxIter,
  marker counts, subpass gate occupancy, or route-gather calls/sec ever gate
  a proposal; (2) human/adjudicator: enter the overrides for the ~53
  J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/
  16:13/16:15 concurrences + 16:18/16:20/16:24 submit+wrapper concurrences +
  16:29 subpass concurrences + 16:31 thunk/text concurrences + 16:34
  link-builder/buffer-init concurrences + this session's 16:36 concurrences).
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1638/ (slice output inline;
  obj_140575c50/14057da40/140560dc0/1408e59d0/1402c7350/1407cca80/140741cf0/
  14057b8f0.txt; E8 censuses inline in entry text).
  Symbols: symbols/SYMBOLS-J.txt (+7 lines: 3 NEW (graph seed/heavy/world-entry),
  1 CONCUR-B (heap sift), 1 CORRECTION (add_edge layout), 2 NEW buffer-init
  windows (sky_sun/editor slot1)); types: types/TYPES-J.h (unchanged -- graph
  seed/heavy rings noted in findings only, no new struct body; add-edge layout
  already recorded at 16:34).

## 2026-12-09 16:43 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:38; FOCUS core
  closed there with five explicit leftovers), PROGRESS-B.md tail incl. 16:33/16:35/
  16:36 entries (sim-core DAG, marker loops, ptr-heap mixed-indexing flag; B 16:35
  steps (2a)-(2c) already answered J 16:31/16:34; B 16:36 buffer-init/route-graph
  answered J 16:38), SYMBOLS-J (434 data lines before this session), TYPES-J.h
  (713 lines), REJECTED.txt (B/E/K only, no J line), binary sha256
  d854d698...86e0 verified unchanged. No REA/Ghidra (light worker). Method:
  SYMBOLS-J re-validation vs scratch/afl.json (list form, same as 14:44-16:38;
  scratch/session_20261209_1640/) + objdump slices grouped by afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`): route_point_gather_astar
  @0x14057c410 (1943B), heap helpers @0x1408b9460 (554B) / @0x1408b9690 (208B) /
  class clears @0x1408e5390/@0x1408e5730, marker create @0x140795c80 (552B),
  holder ctors @0x140795840/@0x140796410, removers @0x14024c330/@0x1401dfc30,
  place entry @0x1407958d0 (932B), sim core @0x1407b01a0 window, marker updater
  @0x1407b6060 (12710B) windows, sim-init holder stores @0x1407a4204/423a.
  Targets per 16:38 next steps: (a) SYMBOLS-J validation for the +7 lines added
  since 16:34, (b) close the two statically-tractable leftovers recorded open:
  ptr-heap head value (16:31 finding 5 / 16:38 finding 4) and sim+0x2af0+0x58
  ring grower (16:29 finding 3a / 16:31 finding 5). BOTH SOLVED (findings 2-3);
  no new ring invariant beyond grower/head provenance.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 434 data lines (before this session's +4
     lines); 421 land exactly on afl.json entries (13,469-entry list); 13 miss
     lines (9 distinct addrs) are the previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass
     @0x1407beb70, slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +4:
     438 data lines, 425 exact, misses unchanged at 13 (new addrs @0x1408b9690/
     208B, @0x1408b9460/554B, @0x140795c80/552B, @0x140795840/139B -- all afl-exact).
     56 duplicate groups (max 6: @0x140394840 rebuild history) are intentional
     last-wins lines. REJECTED.txt has zero SYMBOLS-J lines.
  2. PTR-HEAP HEAD SETTLED STATICALLY: head==0 throughout the A* open list --
     the mixed indexing in ptr_heap_sift_down_by_cost @0x1408e59d0 is
     benign-latent, not a live bug (16:38 finding 4 closed from the J side).
     The heap ring {entries@+0,cap@+8,head@+0xc,count@+0x10} lives at [rsp+0x40]
     in route_point_gather_astar @0x14057c410: zeroed at entry
     (`[rsp+0x40]=0, [rsp+0x48]=0` @0x14057c484-489 -- entries/cap; count at
     [rsp+0x50] is [rbp-0x...] zeroed via r12=0 stores in the same block),
     heads only ever LOADED by every consumer, freed-empty at the tail
     (`cmp [rsp+0x48],0; free [rsp+0x40]; zero both` @0x14057cb24-3a).
     Push `ptr_heap_push_and_siftup` @0x1408b9690 (208B, NEW J line; exactly 2
     E8 sites, both rcx=lea [rsp+0x40] in gather @0x14057c51d/689): appends at
     logical tail ((head-1)+count)%cap (grow resize8 max(2cap,0x20) @0x1408b96c2,
     div @0x1408b96dc, head loaded [rdi+0xc] @0x1408b96ce -- never stored),
     then sift-up with div-compare + RAW swaps @0x1408b9737-48. Pop
     `ptr_heap_pop_and_sift_down` @0x1408b9460 (554B, NEW J line; exactly 2 E8
     sites @0x14057c527/6c2, same rcx): pops head slot (div @0x1408b9468-77),
     moves last elem in, count-- (free-if-empty + shrink cap/2 via resize8
     @0x1408b94e0-f0), sift-down div-compare + RAW swaps @0x1408b959c-ac et al.
     ZERO head-stores in both bodies (census). The sift-down helper itself
     (@0x1408e59d0, re-read this session: swaps RAW [r11+r12*8]/[r11+rdi*8]
     @0x1408e5b4e-5c, compares via (head+idx)%cap) is called 6x total
     (2 external in gather @0x14057c61b/63b + 4 recursive). CONSEQUENCE: with
     head==0 invariant, div-compare and raw-swap indexings coincide -- heap
     order is correct. The @0x1408e59d0 body is still wrong-shaped for a
     nonzero-head ring (raw swaps would corrupt logical order), but no
     nonzero-head caller exists: the ring is a per-call stack ring. Do NOT
     "fix" it to div-all without keeping head==0; masking guidance for the
     gather heap: (head+i)&(cap-1) with head==0 is valid, caps pow2 via
     resize8 grow/shrink (shrink is cap/edx from resize8 explicit -- pop
     passes newcap=cap/2 via `mov edx,ecx; shr edx,1` @0x1408b94e0-2, still
     pow2 from pow2 start). This discharges B 16:36 leftover (1)(c) static
     half and J 16:31 finding 5's heap clause; the runtime head read B
     proposed is unnecessary -- head==0 is proven statically for the only
     two push/pop caller sites.
  3. SIM+0x2AF0+0x58 RING GROWER FOUND (16:29 finding 3a / 16:31 finding 5
     closed): `simulation_marker_create_and_register` @0x140795c80 (552B, NEW
     J line; sole direct caller binary-wide @0x1407b6329 in marker updater
     fcn.1407b6060, rcx=[r13+0x2af0] holder -- objdump E8 census exactly 1).
     Body: allocs 0x88 entry (0x14095ca68), inits name str16 from arg
     (reserve+memcpy x2 @0x140795ce3/f8 and @0x140795da1/b6, freed after),
     vptr chain 0x140b93570->0x140babb70->0x140b92b70->0x140aea0d8, id word
     [entry+0x80]=di @0x140795dbc; appends the entry ptr to BOTH rings on the
     holder rbp: ring at +0x30 (grow resize8 max(2cap,0x20) @0x140795dfc,
     count++ [rbp+0x40], div-append with head loaded [rbp+0x3c] @0x140795e0d)
     and ring at +0x58 (grow resize8 @0x140795e59, count++ [rbp+0x68]
     @0x140795e67, div-append head loaded [rbp+0x64] @0x140795e6a). Holder
     identity: heap object (0x70 alloc) built by twin ctor
     `simulation_marker_holder_ctor` @0x140795840 (139B, NEW J line) which
     zeroes BOTH rings {+0x30: entries@+0x30/cap+head qword@+0x38/count@+0x40}
     and {+0x58: entries@+0x58/cap+head qword@+0x60/count@+0x68}
     @0x14079588f-896/@0x1407958bc-c4, stored [r13+0x2af0] @0x1407a4204 in sim
     init (alloc @0x1407a41df, ctor @0x1407a41f0, register via 0x1408f6930
     @0x1407a41ff). Sibling ctor @0x140796410 (138B, stored [r13+0x2af8]
     @0x1407a423a) zeroes ONLY the +0x30 ring -- a different holder class;
     do not conflate (the +0x2af8 holder's +0x58 ring is read via
     [r9+0x58] @0x1407b6297 in the updater's second arm, a THIRD ring instance
     whose grower was not located -- recorded open, no claim). Removal from
     the +0x58 ring is covered by two paths, both head-preserving:
     (i) inline shift-left in the updater @0x1407b61e8-267 (find by word
     [entry+0x80]==id @0x1407b61bf, swap-with-tail via div slots, count--,
     free-if-empty @0x1407b6242-255 / shrink cap/2 via resize8 @0x1407b6267);
     (ii) generic remover @0x14024c330 (299B, 3 E8 sites incl.
     @0x1407b62b5) -- same shift-left over {+0x58/+0x60/+0x64/+0x68}. The
     @0x1401dfc30 remover (350B, 34 E8 sites) walks the holder's OTHER ring
     at +0x30 ({entries@rcx+0x30/cap@+0x38/head@+0x3c/count@+0x40}) -- a
     different ring on the same holder; the updater's call @0x1407b61e3
     passes rcx=[r13+0x2af0] so it operates on +0x30, while the inline
     removal at @0x1407b6188 operates on +0x58 -- recorded so the two are
     not conflated. Reads of +0x58: place entry @0x1407958d0 (div
     [rcx+0x60] @0x140795911) and updater scan @0x1407b61b3-9. CONCLUSION:
     +0x58 ring caps are pow2-or-0 (grow max(2cap,0x20) from ctor-zero; shrink
     cap/2 in remover), heads only loaded (no head store in create/remover/
     updater slices; the only [.+0x64] stores in updater are other structs) --
     masking valid on the @0x1407958d0 scan div on the same terms as
     definition rings. J 16:29 finding 3a's "grower not located" and 16:31
     finding 5's "keep div" caution are SUPERSEDED for the sim+0x2af0 holder;
     the sim+0x2af8 holder's +0x58-equivalent ring (via [r9] in updater arm 2)
     remains unlocated -- do not generalize.
  4. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic
     pop/prepend (heads advance nonzero -- masking NOT valid there), Rings
     A/B (pow2/head==0), micro tree rings, load-request rings, mode-9
     subobj/elem rings, F7 timing ring, editor+0x13b0 placement ring, submit/
     prepass rings, marker ring sim+0x3b30, gather out-rings (head-retained),
     A* heap ring (finding 2) and marker-holder rings (finding 3) all stand.
     B 16:36's remaining items (dynamic counts: holder occupancy, slot120/122
     frequency, heap head runtime) are now statically closed for the heap
     (finding 2); the rest stay B-lane Wine work if they ever gate.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human (close two open items):
    (a) ptr-heap mixed indexing (finding 2) must NOT be patched as a bugfix --
    head==0 is invariant for the only caller (stack ring in
    route_point_gather_astar); the correct reconstruction note is
    "heap helpers assume head==0; sift-down compares are ring-relative but
    swaps are raw -- coinciding only because head never moves". If the heap
    ring were ever reused as a generic pop-front ring, both helpers would
    need the (head+idx) form in swaps. (b) Marker +0x58 ring masking
    (finding 3) is now valid on the same terms as definition rings; the
    per-frame O(N*M) place scan cost B flagged is unchanged in kind (scan
    over +0x58 ring per param_4 entry) -- masking removes the div only, not
    the scan. Sizing still needs dynamic marker counts (B lane).
  - Sizing unchanged: modular probes load-time; definition-ring masking
    (pow2, head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking,
    de000/prepass masking, marker-ring masking, gather out-ring
    (head-retained) masking stand.
  - Adjudication updates: J now CONCURS with B on the heap helper bodies
    (finding 2 -- B's mixed-indexing observation stands, J adds the head==0
    proof); J's finding-3 grower closes B 16:35 (2a)/(2b) residue on the
    sim+0x2af0 holder. The ~53 J-touching CONFLICTS rows (14:44 list + row
    162 + concurrences) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  heap head (finding 2) and marker grower (finding 3) are now done. Remaining
  items are cross-lane/human only: (1) human/adjudicator: enter the overrides
  for the ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 +
  15:54/16:10/16:13/16:15 concurrences + 16:18/16:20/16:24 submit+wrapper
  concurrences + 16:29 subpass concurrences + 16:31 thunk/text concurrences +
  16:34 link-builder/buffer-init concurrences + 16:36 concurrences + this
  session's heap/marker concurrences); (2) dynamic counts (B lane, Wine) if
  visible-entry counts, traversal frequency (sizes +0x360 appends),
  slot120/slot122/event-type-45/46/47 frequency, holder occupancy,
  mode-1/8/9 editor-frame cost, cull-prepass entry counts, soft-body
  count/maxIter occupancy, marker counts, subpass gate occupancy, or
  route-gather calls/sec ever gate a proposal; (3) optional: sim+0x2af8
  holder +0x58-equivalent ring grower (updater arm 2 via [r9]) only if
  marker masking there ever gates -- out of lane otherwise. No further J
  sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1640/ (slice.py, scan_heap.py
  [v1 census -- call/div substrings missed multi-space forms, superseded by
  inline E8 censuses in entry text], obj_14057c410/1407958d0/1407b01a0/
  1407b6060/140795c80/140795840/140796410/1407973f0/14024c330/1401dfc30/
  1408b9460/1408b9690/1408e59d0/1408e5b70/1401df6b0.txt, obj_1408e5390/
  1408e5730/1408e57b0/1408e5850/1408e54a0/1408e55e0/1408e5cd0/1408e5df0.txt
  [clear-class neighbour slices, heads-only-loaded confirms]).
  Symbols: symbols/SYMBOLS-J.txt (+4 lines: ptr_heap_push_and_siftup,
  ptr_heap_pop_and_sift_down, simulation_marker_create_and_register,
  simulation_marker_holder_ctor); types: types/TYPES-J.h (unchanged -- heap
  ring and marker-holder rings noted in findings only, no new struct body).

## 2026-12-09 16:51 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:43; FOCUS core
  closed there with five explicit leftovers), PROGRESS-B.md tail incl. new 16:40 +
  16:44 entries (loader ctors/dtors; collision-debug depth-1 callee classified
  debug-gated per-frame, gate bytes unidentified; B 16:44 next steps (1) identify
  the simulation_collision_debug_draw call-site gate in
  simulation_render_submit_core @0x1407b01a0, (2) cap census at the
  scene_render_traversal @0x1406be1b0 rotating_entry caller ring),
  SYMBOLS-J (438 data lines before this session), TYPES-J.h, REJECTED.txt
  (B/E/K only, no J line), binary sha256 d854d698...86e0 verified unchanged.
  No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs
  scratch/afl.json (list form, same as 14:44-16:43) + objdump slices grouped
  by afl.json over session_20261209_0008/objdump_all.txt (no fresh `aaa`):
  subholder ctor @0x140796410 (138B), subholder creator @0x1407968a0 (669B),
  generic marker ctor @0x140246ab0 (350B, indegree 408), removers
  @0x14024c330/@0x1401dfc30, place walker @0x140796b40 (2118B), collision draw
  @0x1401d7cd0 (1329B), rotating entry @0x1408b9b10 (24B), sim core
  @0x1407b01a0 (7335B) + updater @0x1407b6060 (12710B) windows, plus
  whole-binary E8 censuses. New scratch: scratch/session_20261209_1650/.
  Targets per 16:43 next step (3) + B 16:44 steps (1)-(2): ALL THREE SOLVED.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 438 data lines (before this session's +5
     lines); 425 land exactly on afl.json entries (13,469-entry list); 13 miss
     lines (9 distinct addrs) are the previously prologue-verified gap
     functions (editor_preview twins @0x1408834f0/0x140883630,
     shape_template_table_init @0x140083ef0 x2, lua_press_button
     @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70,
     slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +5: 443 data
     lines, 430 exact, misses unchanged at 13 (new addrs @0x140796410/138B,
     @0x1407968a0/669B, @0x140796b40/2118B, @0x1408b9b10/24B -- all afl-exact;
     @0x1401d7cd0 correction line re-affirms an existing exact addr).
     56 duplicate groups (max 6: @0x140394840 rebuild history) are intentional
     last-wins lines. REJECTED.txt has zero SYMBOLS-J lines.
  2. SIM+0x2AF8 HOLDER SOLVED (16:43 next step (3) closed; corrects J 16:42
     sibling-ctor note): the 0x80-alloc object stored [r13+0x2af8]
     @0x1407a423a (ctor @0x140796410, sole caller @0x1407a4226) has NO ring at
     +0x58 -- its +0x50 qword is zeroed and +0x58..0x68 are never written by
     its ctor (slice-verified: only the +0x30 ring {entries/cap+head/count}
     is zeroed). The "+0x58-equivalent ring" read in updater arm 2
     (@0x1407b6297: rax=[r9+0x58], div [r9+0x60], [entry+0x68] id compare)
     lives on the SUBHOLDER pointed to by [holder+0x78]: r9=[rax+0x78]
     where rax=[r13+0x2af8] @0x1407b626c. That subholder is built by the
     generic marker ctor `marker_entry_ctor` @0x140246ab0 (350B) and stored
     [r14+0x78]=rbx @0x14079603d in the gap builder (after append-init
     0x1408f4750 on lea [r14+0x30] @0x14079600e -- the +0x78 writer is that
     gap-builder store, NOT sim init). Its creator is
     `simulation_marker_subholder_create_and_register` @0x1407968a0 (669B,
     sole caller @0x1407b6393 rcx=[r13+0x2af8]): allocs 0x98 entry (id word
     [entry+0x68] @0x1407969f2 -- cf. [entry+0x80] on the 2af0 creator,
     different entry classes), appends to BOTH subholder rings -- +0x30
     (grow resize8 max(2cap,0x20) @0x140796a2c, div-append head loaded
     [rsi+0x3c] @0x140796a3d) and +0x58 (grow resize8 @0x140796a87-8b,
     div-append head loaded [rsi+0x64] @0x140796a9c, count++ [rsi+0x68]
     @0x140796a99), then float-accum tail ([rsi+0x70]+= [rsi+0x98] when
     count>1, vcall [rax+0xf0] @0x140796b07). Removal via generic remover
     @0x14024c330 (rcx=r9) @0x1407b62b5: shift-lefts the +0x58 ring (3 divs
     by [+0x60], count-- @0x14024c3f8, free-if-empty @0x14024c401-12 /
     shrink cap/2 @0x14024c41c-425), then tail-calls the +0x30 remover
     @0x1401dfc30. Place walker `simulation_marker_subholder_place_and_draw`
     @0x140796b40 (2118B, sole caller @0x1407b8f08) walks the +0x58 ring
     (slot div [r8+8] @0x140796cad) matched [entry+0x68]==[peer+0x80]
     @0x140796cf7. ZERO head stores in creator/remover/place slices (heads
     only loaded). CONCLUSION: subholder +0x58 ring caps are pow2-or-0
     (grow max(2cap,0x20) from ctor-zero in @0x140246ab0), heads==0 under
     every observed mutation -- masking valid on the arm-2 scan div
     @0x1407b6293 on the same terms as definition rings. SYMBOLS-J +3 lines
     (@0x140796410 CORRECTION to the 16:42 "zeroes only +0x30 (no +0x58 ring)"
     shorthand, @0x1407968a0 NEW, @0x140796b40 NEW).
  3. COLLISION-DEBUG GATE SOLVED (B 16:44 next step (1) closed): both call
     sites are debug-flag gated, NOT unconditional per-frame. (a) Sim-core
     site @0x1407b1148 in simulation_render_submit_core @0x1407b01a0:
     rbx=lea [r14+0x1b04] @0x1407b108f (r14=sim object), eax=[rbx];
     `test eax,0x80; ja enter` @0x1407b10bf-c4, else `test eax,0x2000; jbe
     skip` @0x1407b10c6-cb -- fires iff (flags&0x80)||(flags&0x2000);
     want_flag r8b=(flags&0x2000)!=0 via `seta r8b` @0x1407b113d, matching
     B's param_3 filter body reading. Preceded by the
     [r14+0x3b48]/[+0x3b4c]/[+0x3b50] early-out block @0x1407b106d-89.
     (b) Mission-editor site @0x1408243a1 in render_slot_11: gated BYTE
     [r13+0xb92ab]!=0 (`cmp` @0x14082433c, je skip), want_flag=true
     (`mov r8b,1` @0x140824398). Whole-binary E8 census for @0x1401d7cd0 =
     exactly 2 sites (these two). SYMBOLS-J correction line appended
     (supersedes the "no gate" implication of the 16:28 line; body evidence
     from J 16:28 / B 16:44 stands unchanged). No ring header in the draw
     body (3x gizmo + dist/vcall walk) -- no masking claim.
  4. ROTATING-ENTRY TRAVERSAL CENSUS (B 16:44 next step (2) closed):
     `tile_entry_array_rotating_entry` @0x1408b9b10 (24B, indegree 91) body
     entry=entries[((head+idx)%cap)]*0x270 (div [rcx+8] @0x1408b9b17).
     Whole-binary E8 census = 91 sites; exactly ONE lies in
     scene_render_traversal @0x1406be1b0 extent (realsz 61197):
     @0x1406c81b2, rcx=lea [r15+0x64b8] @0x1406c8189, edx=loop idx -- the
     ring is ring_ctx+0x64b8, a T624 ring (stride 0x270) whose grower is
     slot_array624_append_init @0x1408b9aa0 (J 16:29 finding 2: resize624
     max(2cap,0x20), heads only loaded). CONCLUSION: the per-frame traversal
     DIV is over a PROVEN pow2/head==0 ring -- masking ((head+idx)&(cap-1))
     is valid there (B's precondition discharged by the T624 grower, not by
     uniform idiom). The other 90 sites are route-graph/build +
     placement-table (load-time). First J line adopts B/E name verbatim
     (SYMBOLS-B 16:44 finding 3 / SYMBOLS-E:234 concur; no conflict minted).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) marker-arm-2
    scan div @0x1407b6293 and subholder place-walk divs are mask-safe
    (finding 2) -- the per-frame O(N) place-scan kind is unchanged, only the
    div term is removable; sizing still needs dynamic marker counts.
    (b) Collision-debug draw (finding 3) needs NO fix and NO gating work --
    both sites are already debug-flag gated; B's "if unconditional, candidate"
    branch does not trigger. (c) Traversal rotating-entry DIV (finding 4)
    joins the mask-valid list (one site @0x1406c81b2 over ring_ctx+0x64b8);
    the other 90 rotating-entry sites are load-time. Priority LOW in all
    cases (debug/editor-gated or single-site).
  - Sizing unchanged: modular probes load-time; definition-ring masking
    (pow2, head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking,
    de000/prepass masking, marker-ring masking, gather out-ring
    (head-retained) masking, submit-ctx masking stand.
  - Adjudication updates: J now CONCURS with B on @0x1401d7cd0 (gate
    evidence finding 3) and @0x1408b9b10 (name + traversal census finding 4);
    J's @0x140796410 correction supersedes its own 16:42 shorthand. The ~53
    J-touching CONFLICTS rows (14:44 list + row 162 + concurrences) stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  sim+0x2af8 subholder provenance (finding 2), collision gate (finding 3,
  B 16:44 step (1)) and rotating-entry traversal census (finding 4,
  B 16:44 step (2)) are now done. Remaining items are cross-lane/human only:
  (1) dynamic counts (B lane, Wine) if visible-entry counts, traversal
  frequency, slot120/slot122/event-type-45/46/47 frequency, holder occupancy,
  mode-1/8/9 editor-frame cost, cull-prepass entry counts, soft-body
  count/maxIter occupancy, marker counts, subpass gate occupancy,
  route-gather calls/sec, or heap head value ever gate a proposal;
  (2) human/adjudicator: enter the overrides for the ~53 J-touching
  CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/16:15
  concurrences + 16:18/16:20/16:24 submit+wrapper concurrences + 16:29
  subpass concurrences + 16:31 thunk/text concurrences + 16:34
  link-builder/buffer-init concurrences + 16:36/16:42/16:44 concurrences +
  this session's subholder/gate/rotating concurrences). No further J
  sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1650/ (slice.py,
  obj_140796410/1407968a0/140796b40/140246ab0/1401df6b0/14024c330/1401dfc30/
  1401d7cd0/1407b01a0/1408b9b10.txt; updater windows inline in entry text
  over scratch/session_20261209_1640/obj_1407b6060.txt + objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+5 lines: subholder ctor CORRECTION,
  subholder creator NEW, subholder place NEW, collision gate CORRECTION,
  rotating_entry CONFIRM-B first line); types: types/TYPES-J.h (unchanged --
  subholder rings noted in finding 2 only, no new struct body; the 2af8
  holder object layout (+0x30 ring, +0x50 zero, +0x78 subholder ptr) is
  slice-verified but partial fields -- recorded in finding 2, not typed).

## 2026-12-09 16:53 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:51 entry; FOCUS core
  closed there with five explicit leftovers, all cross-lane/human), PROGRESS-B.md tail
  incl. new 16:33/16:35/16:36/16:40/16:44 entries (B 16:44 items (1) collision gate +
  (2) rotating-entry census already closed by J 16:51 findings 3-4; B 16:44 finding 3
  "quadtree_range_collect ... DIV-mod prepend slot" + SYMBOLS-B:383 gather note
  "(head-1+count+1)%cap ... append-prepend head-advance" + "masking unsafe for out
  ring" were the one unclosed J-lane ring claim), SYMBOLS-J (443 lines before this
  session), TYPES-J.h (713 lines), REJECTED.txt (B/E/K only; no J line), binary
  sha256 d854d698...86e0 unchanged (verified by prior sessions; no fresh hash this
  session). No REA/Ghidra (light worker). Method: objdump slices grouped by
  scratch/afl.json (13,469 funcs) over session_20261209_0008/objdump_all.txt (no
  fresh `aaa`); whole-binary E8 census for @0x1408e2570; zeroing-window scans before
  all 10 external call sites. New scratch: scratch/session_20261209_1653/
  (win_1408e2570_collect.txt, win_audio_140559a20.txt). Targets: (a) SYMBOLS-J
  re-validation (+2 lines this session); (b) quadtree out-ring head provenance.
  BOTH SOLVED; (b) CORRECTS B's prepend/masking-unsafe claim.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 443 data lines (before this session's +2
     lines); 430 land exactly on afl.json entries (13,469-entry list); 13 miss
     lines (9 distinct addrs) are the previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass
     @0x1407beb70, slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +2:
     445 data lines, 432 exact, misses unchanged at 13 (new addrs @0x1408e2570/
     508B + @0x1408b9790/305B -- both afl-exact). REJECTED.txt has zero
     SYMBOLS-J lines. No symboling fixes needed.
  2. QUADTREE OUT-RING HEAD SETTLED — STANDARD APPEND, HEAD NEVER ADVANCES
     (corrects B SYMBOLS-B:383 + B 16:44 finding 3 "prepend" wording):
     `tile_grid_quadtree_range_collect` @0x1408e2570 (508B afl-exact) leaf
     append slice @0x1408e2603-2647: count=[r15+0x10] @0x1408e2603, cap=
     [r15+0x8] @0x1408e2607; grow-if-full `lea edx,[r8+r8]`/cmovb 0x20 +
     resize8 0x1408e2260 @0x1408e2624; then head LOADED [r15+0xc]
     @0x1408e2631, `dec eax; inc ecx; mov [r15+0x10],ecx` @0x1408e2637-39
     (count++ store, the ONLY [r15+..] store in the append), `add eax,ecx;
     div r8d` @0x1408e263d-41, store `[rax+rdx*8]=rbx` @0x1408e2647
     (rbx=[r10]=payload @0x1408e260b). ZERO stores to [r15+0xc] in the whole
     body (full-body census: only [r15+0x10] count store + loads). I.e. the
     slot formula is the standard ((head-1)+newcount)%cap append with head
     READ, exactly like gather_leaf_ring_append_all @0x1408e2bc0 (J 16:31
     correction already recorded the same shape there) -- NOT a prepend
     head-advance. B's "(head-1+count+1)%cap formula inlined" reading
     conflates the arithmetic term with a head store; there is no store.
     Caller census (E8, exactly 11 sites incl. self @0x1408e26ea): overlap
     query @0x1408b9865 + 8 audio emitters (@0x140559c4e/a2ab/a65e/c780/
     ccf7/d4a0/f6b1/fbde) + mode-a fill @0x1406a2799. Out-ring (rdx) origins:
     overlap query forwards its arg2 rdx unchanged (rsi=[rsp+0x98] homed
     @0x1408b9814, mov rdx,rsi @0x1408b9849) -- scatter stack outbuf, zeroing
     NOT sliced this session (no claim for that one ring). The other 9
     external sites ALL pass freshly-zeroed STACK rings sliced this session:
     audio @0x140559c4e (zero [rsp+0x40]=0/[rsp+0x48]=0/[rsp+0x50]=0
     @0x140559ba2-bb4; consumer walks (head+i)%cap div [rsp+0x48]
     @0x140559c90 with head [rsp+0x4c] loaded, frees array + zeroes
     @0x140559d15-3a), audio @0x14055a2ab (zero [rsp+0x60/68/70]
     @0x14055a1ec-fe), @0x14055a65e ([rsp+0x40/48] @0x14055a5b4-bd),
     @0x14055c780 ([rbp-0x71]=0/[rbp-0x69]=0 @0x14055c6bf-c7; rbp=rax-0x5f
     frame @0x14055c5a3), @0x14055ccf7 ([rsp+0x40/48/50]
     @0x14055cc1d-2f), @0x14055d4a0 ([rsp+0x68/70/78] @0x14055d3d2-e4),
     @0x14055f6b1 ([rsp+0x40/48/50] @0x14055f5f8-0a), @0x14055fbde
     ([rsp+0x50/58/60] @0x14055fb1a-2c), mode-a fill @0x1406a2799
     ([rsp+0x70]=r10/[rsp+0x78]=r10 with r10d=xor 0 @0x1406a26e0-e8,
     count dword [rbp-0x80]=0 @0x1406a26ed). CONCLUSION: quadtree out-ring
     caps are pow2-or-0 (grow max(2cap,0x20); resize8 explicit-newcap caveat
     does not apply -- every grow here supplies max(2cap,0x20)) and heads
     stay 0 under every observed mutation (ctor-zero + standard append,
     head never stored) -- masking ((head+i)&(cap-1), head term retained)
     IS valid on the collect div @0x1408e2641 and on the audio consumer
     divs, on the same terms as definition rings. B's "masking unsafe for
     out ring" (SYMBOLS-B:383) is SUPERSEDED for this ring family; the
     scatter outbuf via overlap query remains unverified (recorded, not
     claimed) -- if masking is ever applied there, slice its zeroing first.
     SYMBOLS-J +2 lines (collect ADOPT-E, overlap ADOPT-E).
  3. NO NEW RING INVARIANT beyond grower/head provenance: definition rings
     (head==0, pow2), generic pop/prepend (heads advance nonzero -- masking
     NOT valid there), Rings A/B, micro tree rings, load-request rings,
     mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0 placement ring,
     submit/prepass rings, marker rings, gather out-rings (head-retained),
     A* heap ring, marker-holder/subholder rings, traversal T624 ring
     (J 16:51 finding 4) and quadtree out-rings (finding 2) all stand.
     Collision-debug gate + rotating-entry census (B 16:44 steps (1)-(2))
     closed at J 16:51; heap head (B 16:36) closed at J 16:42/16:43. The
     remaining B items are dynamic counts (Wine) only.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) collect div
    @0x1408e2641 + audio consumer divs join the mask-valid list (finding 2:
    pow2 caps, head==0 stack rings) -- the per-emitter distance-query cost
    B/D lane noted is unchanged in kind (O(matches) pending walks); masking
    removes the div term only. Priority LOW (load-time placement + gated
    audio queries). (b) Correct SYMBOLS-B:383's prepend/masking-unsafe note
    for gather_ring_entries_in_aabb's out ring sentence + B 16:44 finding 3's
    "DIV-mod prepend slot" -- J's slices above are the evidence record
    (adjudication item; J cannot edit B's file). (c) Do NOT extend masking
    to the scatter outbuf (overlap-query caller) without slicing its
    zeroing -- recorded as the one unverified out-ring instance.
  - Sizing unchanged: modular probes load-time; definition-ring masking
    (pow2, head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking,
    de000/prepass masking, marker-ring masking, gather out-ring
    (head-retained) masking, submit-ctx masking, traversal T624 masking,
    subholder masking stand.
  - Adjudication updates: J now CONCURS with E on @0x1408e2570/@0x1408b9790
    names (first J lines this session, finding 2) and stands against B's
    prepend characterization there. The ~53 J-touching CONFLICTS rows
    (14:44 list + row 162 + concurrences through 16:51) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1)
  and quadtree out-ring provenance (finding 2) are now done. Remaining items
  are cross-lane/human only: (1) dynamic counts (B lane, Wine) if
  visible-entry counts, traversal frequency, slot120/slot122/event-type-
  45/46/47 frequency, holder occupancy, mode-1/8/9 editor-frame cost,
  cull-prepass entry counts, soft-body count/maxIter occupancy, marker
  counts, subpass gate occupancy, route-gather calls/sec, audio-emitter
  query rate, or heap head value ever gate a proposal; (2) human/adjudicator:
  enter the overrides for the ~53 J-touching CONFLICTS rows (14:44 list +
  15:51 findings 2/4 + 15:54/16:10/16:13/16:15 concurrences +
  16:18/16:20/16:24 submit+wrapper concurrences + 16:29 subpass concurrences
  + 16:31 thunk/text concurrences + 16:34 link-builder/buffer-init
  concurrences + 16:36/16:42/16:44/16:51 concurrences + this session's
  collect/overlap concurrences); (3) optional: scatter outbuf zeroing slice
  (overlap-query arg2 at 0x140577bc0) only if masking there ever gates --
  out of lane otherwise. No further J sessions needed unless new B-lane ring
  evidence appears.
  Scratch: worker-J/scratch/session_20261209_1653/ (win_1408e2570_collect.txt,
  win_audio_140559a20.txt; caller windows inline in entry text over
  session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+2 lines: tile_grid_quadtree_range_collect
  ADOPT-E, tile_grid_overlap_query ADOPT-E); types: types/TYPES-J.h
  (unchanged -- pw_j_ring_array covers the out-ring header; zeroing
  provenance recorded in finding 2 only, no new struct body).

## 2026-12-09 16:56 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:53; FOCUS core
  closed there with the scatter outbuf zeroing as the one optional leftover), PROGRESS-B.md
  tail incl. new 16:53 entry (collision gate settled; traversal rotating-entry cap
  "unproven, do not mask" -- divergence from J 16:51 noted in finding 3), SYMBOLS-J
  (445 data lines before this session), TYPES-J.h, REJECTED.txt (B/E/K only, no J line),
  binary sha256 d854d698...86e0 verified unchanged. No REA/Ghidra (light worker).
  Method: SYMBOLS-J re-validation vs scratch/afl.json (same list-form method as
  14:44-16:53) + objdump slices grouped by afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`): overlap query @0x1408b9790
  (305B), scatter @0x140577bc0 (773B), helper @0x140578030 (847B), tracks
  @0x140584a80 (15714B, overlap window), placement-top windows @0x14058042a/
  @0x140583a55, header-zero helper @0x14089d990 (16B), plus E8 censuses for the
  overlap query and the zero helper. New scratch: scratch/session_20261209_1655/.
  Target per 16:53 next step (3): scatter outbuf zeroing. SOLVED, and extended to
  every overlap caller (finding 2).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 445 data lines (before this session's +5 lines);
     432 land exactly on afl.json entries (13,469-entry list); 13 miss lines (9 distinct
     addrs) are the previously prologue-verified gap functions (editor_preview twins
     @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2,
     lua_press_button @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7 render pass
     @0x1407e57d0, free @0x14015a7f0). Distinct addrs 374, exact-distinct 365. 57
     duplicate groups (max 6: @0x140394840 rebuild history) are intentional last-wins
     lines. After +5: 450 data lines, 437 exact, misses unchanged at 13 (new addrs
     @0x14089d990/16B, @0x140577bc0/773B, @0x140578030/847B, @0x140584a80/15714B all
     afl-exact; @0x1408b9790 correction re-affirms an existing exact addr).
     REJECTED.txt has zero SYMBOLS-J lines.
  2. SCATTER OUTBUF ZEROING SOLVED -- ALL SIX OVERLAP OUT-RINGS ARE FRESHLY ZEROED
     (16:53 caveat discharged; masking now valid on the collect div for every
     overlap-fed ring): `tile_grid_overlap_query` @0x1408b9790 (305B) forwards its
     arg2 outbuf unchanged to collect (arg2 homed [rsp+0x98] @0x1408b9793, reload
     rsi @0x1408b9814, `mov rdx,rsi` @0x1408b9849, call @0x1408b9865; rcx=r13 table)
     and writes no header itself. E8 census binary-wide for the overlap query =
     exactly 6 sites (afl indegree 6 concurs): (a) scatter @0x140577d66:
     rdx=lea [rbp-0x19] @0x140577d5f, header zeroed {qword [rbp-0x19]=0,
     qword [rbp-0x11]=0, dword [rbp-0x9]=0} @0x140577d32-3a (rax=0); post-call
     count/cap tests + free-if-cap @0x140577d77-88 with head re-zero
     [rbp-0xd]=0 @0x140577d8f. (b) helper @0x140578030 x2: @0x14057821e
     rdx=lea [rbp-0x79] @0x140578217 zeroed @0x1405781da-e6 ([rbp-0x79]=rsi=0,
     [rbp-0x71]=0, [rbp-0x69]=esi); @0x140578285 rdx=lea [rbp-0x61] @0x14057827e
     zeroed @0x140578250-58 (xor eax @0x14057824e; [rbp-0x61/59]=rax,
     [rbp-0x51]=eax); both failure arms free+re-zero identically. (c) placement
     @0x14058042a: rcx=lea [rbp+0x478] @0x1405803a7 -> `call ring_header_zero16`
     @0x14089d990 @0x1405803ae (NEW J helper below), then rdx=lea [rbp+0x478]
     @0x140580420 -> overlap @0x14058042a. (d) placement2 @0x140583a55:
     rcx=lea [rbp+0x370] @0x1405839e1 -> zero16 @0x1405839e8, rdx=lea [rbp+0x370]
     @0x140583a4b -> overlap @0x140583a55. (e) tracks @0x14058858c:
     rdx=lea [rbp+0x108] @0x140588581 zeroed {qword [rbp+0x108]=r13,
     qword [rbp+0x110]=r13, dword [rbp+0x118]=r13d} @0x140588539-47 (xor r13d
     @0x140588536). NEW helper `ring_header_zero16` @0x14089d990 (16B, afl indegree
     30; E8 census exactly 30): xor eax,eax; [rcx]=0/[rcx+8]=0 (cap+head qword)/
     [rcx+0x10]=0 (count), ret rcx @0x14089d990-99f -- the generic pw_j_ring_array
     header reset behind sites (c)/(d). CONSEQUENCE: with collect's standard-append
     provenance (J 16:53 finding 2: grow resize8 max(2cap,0x20), head loaded never
     stored), every overlap-fed out-ring starts head==0/cap==0 and caps stay
     pow2-or-0 -- masking ((head+i)&(cap-1), head term retained) is valid on the
     collect div @0x1408e2641 for the scatter/helper/placement/tracks rings as
     well as the 9 audio/mode-a direct-collect rings. The 16:53 "slice its zeroing
     first" condition is now met for all 6 overlap sites; no unverified out-ring
     instance remains in this family.
  3. B 16:53 DIVERGENCE NOTED (no new J evidence this session; not papered over):
     B 16:53 finding 4 withholds masking on the traversal rotating-entry DIV
     @0x1406c81b2 (world+0x64b8 ring grower "not located", disp32 LEA census 0 hits),
     whereas J 16:51 finding 4 casts it as proven pow2 via the T624 grower
     slot_array624_append_init @0x1408b9aa0. J's claim rests on the T624 family
     (debug-overlay ring_ctx @0x1406a9930 + script thunk ring owner+0x10+0x64b8,
     J 16:29 finding 2 / 16:31 finding 1); whether that append-init is ever called
     with rcx = world+0x64b8 for the traversal ring specifically was not traced by
     either lane. Recorded as a live J-vs-B scoping disagreement: the deciding
     slice is an rcx trace of the resize624 append-init callers. B 16:53 next step
     (2a) is the same item from the B side. J makes no new claim here.
  4. NO OTHER NEW RING INVARIANT: definition rings (head==0, pow2), generic
     pop/prepend (heads advance nonzero -- masking NOT valid there), Rings A/B,
     micro tree rings, load-request rings, mode-9 subobj/elem rings, F7 timing
     ring, editor+0x13b0 placement ring, submit/prepass rings, marker rings,
     gather out-rings (head-retained), A* heap ring, marker-holder/subholder
     rings, traversal T624 ring (finding 3 caveat), collect/overlap out-rings
     (finding 2) all stand as recorded.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping update for B/human (closes 16:53): the collect
    div @0x1408e2641 joins the mask-valid list without caveat (finding 2: all 11
    collect callers -- incl. the 6 overlap-fed rings -- pass freshly-zeroed
    headers; caps pow2-or-0 via resize8 grow). The win is one DIV per appended/
    walked entry in load-time placement + gated audio queries -- LOW priority,
    unchanged in kind. Modular probes load-time; definition-ring masking (pow2,
    head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking, de000/prepass
    masking, marker-ring masking, gather out-ring (head-retained) masking,
    submit-ctx masking, subholder masking stand.
  - Traversal rotating-entry DIV (finding 3): do NOT mask on the T624 family
    inference alone if the human prefers B 16:53's withhold; wrap-once (running
    index) is safe on either reading. No J patch proposed either way.
  - Adjudication updates: J now CONCURS with E on @0x140577bc0/@0x140584a80 (first
    J lines this session, finding 2); @0x1408b9790 corrected (scatter caveat
    discharged). The ~53 J-touching CONFLICTS rows (14:44 list + row 162 +
    concurrences through 16:53) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and
  the scatter/overlap zeroing (finding 2) are now done. Remaining items are
  cross-lane/human only: (1) human/adjudicator: enter the overrides for the ~53
  J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/
  16:15 concurrences + 16:18/16:20/16:24 submit+wrapper concurrences + 16:29
  subpass concurrences + 16:31 thunk/text concurrences + 16:34 link-builder/
  buffer-init concurrences + 16:36/16:42/16:44/16:51 concurrences + 16:53
  collect/overlap concurrences + this session's scatter/tracks concurrences);
  (2) B lane: (i) resize624 append-init rcx trace to world+0x64b8 (finding 3,
  decides the traversal mask question; = B 16:53 step (2a)); (ii) dynamic counts
  (Wine) if visible-entry counts, traversal frequency, slot120/slot122/
  event-type-45/46/47 frequency, holder occupancy, mode-1/8/9 editor-frame cost,
  cull-prepass entry counts, soft-body count/maxIter occupancy, marker counts,
  subpass gate occupancy, route-gather calls/sec, or audio-emitter query rate
  ever gate a proposal. No further J sessions needed unless new B-lane ring
  evidence appears.
  Scratch: worker-J/scratch/session_20261209_1655/ (obj_140577bc0/140578030/
  140584a80/1408b9790.txt; placement/zero16 windows inline in entry text over
  session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+5 lines: overlap CORRECTION (scatter caveat
  discharged), NEW ring_header_zero16, ADOPT-E scatter_find_spot, NEW
  tile_grid_overlap_helper, ADOPT-E register_tracks_and_named_tiles); types:
  types/TYPES-J.h (unchanged -- pw_j_ring_array covers the out-ring header;
  zero16 provenance recorded in finding 2 only, no new struct body).

## 2026-12-09 16:58 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:56; FOCUS core
  closed there with the traversal T624 ring as the one live J-vs-B disagreement,
  finding 3), PROGRESS-B.md tail incl. 16:53 entry (traversal rotating-entry cap
  "unproven, do not mask", world+0x64b8 grower "not located", disp32 LEA census
  0 hits; next step (2a) = resize624 append-init rcx trace to world+0x64b8),
  SYMBOLS-J (450 data lines before this session), TYPES-J.h (unchanged this
  session), REJECTED.txt (B/E/K only, no J line), binary sha256
  d854d698...86e0 verified unchanged. No REA/Ghidra (light worker). Method:
  whole-binary E8 censuses + objdump slices grouped by scratch/afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`): append-init
  @0x1408b9aa0 (105B), resize624 @0x1408f0350 (262B), world ctor
  @0x1405e6940 (3321B), traversal @0x1406be1b0 windows, plus disp32 store/LEA
  censuses for +0x64b8/+0x64c0/+0x64c4/+0x64c8. New scratch:
  scratch/session_20261209_1658/ (trace624*.py, census_*.txt, win_*.txt,
  obj_*.txt, check.py). Target per 16:56 next step (2i) / B 16:53 step (2a):
  settle whether traversal ring_ctx+0x64b8 is grown by slot_array624_append_init.
  SOLVED -- J's 16:51 T624 inference is now direct evidence; B's withhold is
  superseded for this ring (finding 2).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 450 data lines (before this session's +2
     lines); 437 land exactly on afl.json entries (13,469-entry list); 13 miss
     lines (9 distinct addrs) are the previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass
     @0x1407beb70, slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +2:
     452 data lines, 439 exact, misses unchanged at 13 (new addrs
     @0x1408b9aa0 correction re-affirms an existing exact addr; @0x1405e6940/
     3321B is afl-exact). REJECTED.txt has zero SYMBOLS-J lines.
  2. TRAVERSAL T624 GROWER SETTLED -- B 16:53 (2a) done, J 16:56 finding 3
     resolved FOR J: slot_array624_append_init @0x1408b9aa0 (105B, afl-exact)
     has EXACTLY 2 call sites binary-wide (E8 census; jmp-tail mentions also 2),
     BOTH in world ctor `world_ctx_ctor_and_seed_tile_ring` @0x1405e6940
     (3321B, afl-exact) at @0x1405e70bb/@0x1405e70c7, both with
     rcx=lea [rdi+0x40] @0x1405e70b7/@0x1405e70c3 where
     rdi=lea [rsi+0x6478] @0x1405e6fef and rsi=rcx homed @0x1405e6959 (sole rsi
     write in the ctor before the seed -- census). I.e. rcx = world+0x64b8,
     EXACTLY the traversal ring (lea [r15+0x64b8] @0x1406c8189 ->
     rotating_entry @0x1408b9b10 @0x1406c81b2; B 16:53 finding 4). The ctor
     zeroes the header {[rdi+0x40]=0,[rdi+0x48]=0 (cap+head qword),[rdi+0x50]=0
     (count)} @0x1405e70ab-b3 (r14=0) immediately before the two appends, which
     seed 2 entries ([entry+0x28]=0x100 @0x1405e70e7, 0x60 @0x1407106, 0xc8
     @0x140711c). Append-init body (slice-verified): grow-if-full via
     resize624 @0x1408f0350 newcap=max(2cap,0x20) @0x1408b9ab9-ca (sole
     resize624 site binary-wide), count++ [rdi+0x10] @0x1408b9add, head LOADED
     [rdi+0xc] @0x1408b9ad6 (sole head line in body), slot div @0x1408b9ae4,
     entry=buf+slot*0x270, init via 0x1408ddb60. Resize624 body: alloc
     newcap*0x270 @0x1408f0372, wrapped memcpy (two segments @0x1408f03d8/f2 /
     one @0x1408f0405), free old, head=0 store [rdi+0xc] @0x1408f040d (sole
     head store), cap=newcap @0x1408f0430. World-object identity: ctor callers
     are exactly 2 (E8 census): fresh alloc ecx=0xbbbe0 @0x1405f4ca1 ->
     ctor @0x1405f4cb7 in fcn.1405f4c50, and app subobj
     lea rcx,[rdi+0x120c0] @0x14089971a -> ctor @0x140899721 in
     fcn.140899650. Traversal side: r15 reloaded from [rbp-0x78] (traversal
     arg2 rdx homed @0x1406be24c; last reload @0x1406c7e09 before the site;
     intervening calls are worker calls that preserve callee-saved r15).
     B's "disp32 LEA census 0 hits" is explained: the ring address is formed
     as lea [rdi+0x40] with rdi=world+0x6478, never lea [reg+0x64b8] at the
     grow site (the only direct lea [reg+0x64b8] binary-wide is the traversal
     site itself; 14 lea [reg+0x6478] sites total, listed in
     census_stores64b8.txt). CONCLUSION: the traversal ring's caps are
     pow2-or-0 (grow max(2cap,0x20) from ctor-zero) and heads stay 0 under
     every observed mutation (ctor-zero + standard append; sole head store is
     resize head=0) -- masking ((head+idx)&(cap-1), head term retained) IS
     valid on the traversal div inside rotating_entry @0x1408b9b17 for the
     @0x1406c81b2 site, on the same terms as definition rings. B 16:53's
     withhold (grower not located) is superseded by this rcx trace; J's
     16:51 finding 4 stands, now with direct grow-site evidence instead of
     T624-family inference. One honest scoping note: zero direct
     mov-stores to [reg+0x64b8/+0x64c0/+0x64c4] exist binary-wide (store
     census = 0, non-stack bases) and +0x64c8 (count) has 0 mentions at all --
     consistent with all writes going through the append-init/resize624
     header-relative paths above; a computed-base writer cannot be excluded
     by disp32 census alone, but the two append-init sites are the only
     resize624-feeding callers and they target this ring.
  3. NO OTHER NEW RING INVARIANT: definition rings (head==0, pow2), generic
     pop/prepend (heads advance nonzero -- masking NOT valid there), Rings A/B,
     micro tree rings, load-request rings, mode-9 subobj/elem rings, F7 timing
     ring, editor+0x13b0 placement ring, submit/prepass rings, marker rings,
     gather out-rings (head-retained), A* heap ring, marker-holder/subholder
     rings, collect/overlap out-rings all stand as recorded. The last
     recorded J-vs-B ring disagreement (traversal T624 mask) is closed by
     finding 2.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping FINAL for the traversal site (closes
    16:56 finding 3): the rotating_entry div @0x1408b9b17 at the single
    traversal site @0x1406c81b2 joins the mask-valid list without caveat
    (finding 2: pow2 caps, head==0). The win remains one DIV per visited
    entry in a flag-gated (flag_bit_test ctx,2 @0x1406c8156) debug/render
    walk -- LOW priority, unchanged in kind. Wrap-once is equally safe.
    Do NOT extend this verdict to other rotating_entry sites without their
    own grower evidence (the other 90 are load-time route-graph/
    placement-table; their rings' provenance was not re-traced this session).
  - Adjudication updates: J now CONCURS with B's traversal-ring identity
    (rcx=world+0x64b8) and stands on the corrected cap verdict; the J
    @0x1408b9aa0 line's "Feeders of debug-overlay ring_ctx" scope is
    superseded by the rcx-trace correction appended this session (both
    call sites feed world+0x64b8, which is also the debug-overlay/traversal
    ring family). The ~53 J-touching CONFLICTS rows (14:44 list + row 162 +
    concurrences through 16:56) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1)
  and the traversal T624 grower trace (finding 2) are now done. Remaining items
  are cross-lane/human only: (1) human/adjudicator: enter the overrides for the
  ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 +
  15:54/16:10/16:13/16:15 concurrences + 16:18/16:20/16:24 submit+wrapper
  concurrences + 16:29 subpass concurrences + 16:31 thunk/text concurrences +
  16:34 link-builder/buffer-init concurrences + 16:36/16:42/16:44/16:51
  concurrences + 16:53 collect/overlap concurrences + 16:55/16:56 scatter/
  tracks concurrences + this session's world-ctor line); (2) B lane: dynamic
  counts (Wine) if visible-entry counts, traversal frequency, slot120/slot122/
  event-type-45/46/47 frequency, holder occupancy, mode-1/8/9 editor-frame
  cost, cull-prepass entry counts, soft-body count/maxIter occupancy, marker
  counts, subpass gate occupancy, route-gather calls/sec, audio-emitter query
  rate, or heap head value ever gate a proposal. No further J sessions needed
  unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1658/ (trace624.py/b/c/d/e/f/g/h.py,
  check.py, census_disp64b8.txt, census_stores64b8.txt, win_append624.txt,
  win_traversal_site.txt, obj_1408b9aa0.txt, obj_1405e6940_full.txt,
  obj_append_caller_fn.txt).
  Symbols: symbols/SYMBOLS-J.txt (+2 lines: slot_array624_append_init RCX-TRACE
  CORRECTION, NEW world_ctx_ctor_and_seed_tile_ring); types: types/TYPES-J.h
  (unchanged -- pw_j_ring_array covers the T624 header; world-object size
  0xbbbe0 recorded in finding 2 only, no new struct body).

## 2026-12-09 17:05 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 16:58; FOCUS core
  closed there with the traversal T624 ring as the one live J-vs-B disagreement),
  PROGRESS-B.md new 16:57 entry (world+0x64b8 "HAS NO GROW WRITER AT ALL --
  masking question settled as unprovable-by-design", fixed 2-entry table; plus
  (2b) predicate @0x140575990 classified), SYMBOLS-J (452 data lines before this
  session), TYPES-J.h, REJECTED.txt (B/E/K only, no J line), binary sha256
  d854d698...86e0 verified unchanged. No REA/Ghidra (light worker). Method:
  raw-byte adjudication (pefile + capstone + .text E8 rel32 census) over the
  prior session's objdump windows -- no reliance on either lane's line scans:
  E8/E9 censuses for the two T624 helpers, capstone re-disassembly of
  append-init @0x1408b9aa0 / resize624 @0x1408f0350 / ctor @0x1405e6940 head,
  disp32 byte counts for 0x64b8/0x64c0/0x64c4/0x64c8/0x6478, SYMBOLS-J
  re-validation vs scratch/afl.json. New scratch: scratch/session_20261209_1705/
  (notes.txt). Target: settle the traversal grower question B 16:57 reopened.
  SOLVED FOR J -- B's negative is a census-scope miss (finding 2).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 452 data lines (before this session's +3
     lines); 439 land exactly on afl.json entries (13,469-entry list); 13 miss
     lines (9 distinct addrs) are the previously prologue-verified gap
     functions (editor_preview twins @0x1408834f0/0x140883630,
     shape_template_table_init @0x140083ef0 x2, lua_press_button @0x1405b2200
     x2, server_to_client batch @0x140228c00 x2, client_to_server batch
     @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7 render pass @0x1407e57d0,
     free @0x14015a7f0). After +3: 455 data lines, 442 exact, misses unchanged
     at 13 (new addrs @0x140575990 predicate is gap-verified below -- NOT in
     afl, its line is an expected miss; @0x1408b9aa0/@0x1405e6940 re-affirm
     existing exact addrs). REJECTED.txt has zero SYMBOLS-J lines.
  2. TRAVERSAL T624 GROWER RE-ADJUDICATED FROM RAW BYTES -- B 16:57 "no grow
     writer / fixed table / never mask" is WRONG; J 16:58 stands verbatim:
     (a) E8 census over .text (rel32 scan): slot_array624_append_init
     @0x1408b9aa0 has EXACTLY 2 call sites @0x1405e70bb/@0x1405e70c7 (0 E9,
     0 qword hits); resize624 @0x1408f0350 has EXACTLY 1 site @0x1408b9aca
     (inside append-init). (b) rcx provenance (capstone from ctor entry
     @0x1405e6940): rsi=rcx @0x1405e6959, r14d=0 (xor @0x1405e6978),
     rdi=lea [rsi+0x6478] @0x1405e6fef, header {[rdi+0x40]=0,[rdi+0x48]=0,
     [rdi+0x50]=0} @0x1405e70ab-b3, then rcx=lea [rdi+0x40] @0x1405e70b7/c3
     (bytes 48 8d 4f 40) -> the two appends seeding entries (+0x28=0x100/
     0x60, +0x30=0xc8 @0x1405e70e7/106/11c). 0x6478+0x40 = 0x64b8 -- exactly
     the traversal ring (lea rcx,[r15+0x64b8] @0x1406c8189 bytes
     49 8d 8f b8 64 00 00 -> rotating_entry @0x1408b9b10 @0x1406c81b2).
     (c) Append/resize bodies (capstone): append-init grow-if-full
     newcap=max(2cap,0x20) (lea edx,[r8+r8]+cmp 0x20+cmovb @0x1408b9ab9-c7)
     -> resize624; head LOADED [rdi+0xc] @0x1408b9ad6, decremented in
     register only (@0x1408b9adb), count++ store [rdi+0x10] @0x1408b9add,
     div r8d @0x1408b9ae4, slot*0x270. Resize624: alloc newcap*0x270
     (imul @0x1408f0372), wrapped memcpy (2-seg @0x1408f03d8/f2, 1-seg
     @0x1408f0405), free old, sole head store [rdi+0xc]=0 @0x1408f040d,
     cap store @0x1408f0430. (d) Why B missed it: B 16:57 censused (i)
     E8 sites to resize8 @0x1408e2260 (wrong resize -- this ring is T624,
     never T8) and (ii) disp32 byte hits for 0x64b8/0x64c0/0x64c4 (65/54/53
     hits reproduced this session; 0x64c8 count = 2 hits). The grow sites
     materialise disp 0x40 on a pre-offset rdi (world+0x6478), never
     [reg+0x64b8] -- invisible to both censuses, exactly the J 16:58
     explanation. CONSEQUENCE: traversal-ring caps are pow2-or-0 under
     every observed mutation (ctor-zero -> append-init max(2cap,0x20) ->
     resize624 head=0) and heads stay 0 -- masking ((head+idx)&(cap-1),
     head term retained) IS valid on the traversal div inside
     rotating_entry @0x1408b9b17 at @0x1406c81b2, on the same terms as
     definition rings. B 16:57's "fixed construction table, do not mask,
     do not re-open" is superseded; its consumer census (idx<2 loops,
     flag-gated, negligible per-frame cost) stands and is consistent --
     the ring has 2 entries at construction AND a doubling grower if
     more are ever appended (neither lane found a third appender; the
     two ctor seeds are the only append-init sites). SYMBOLS-J +2
     re-confirmation lines appended (@0x1408b9aa0, @0x1405e6940).
  3. PREDICATE @0x140575990 CONCURRED (B 16:57 step (2b) closed, one
     correction): raw bytes 83 39 01 0f 94 c0 c3 = `cmp [rcx],1; sete al;
     ret` (7B, then int3 pad) -- B's body description stands. E8 census =
     exactly 2 sites (0 E9): traversal @0x1406c8212 (B's site) PLUS
     @0x14085a19a (B listed the traversal as sole caller; the second site
     follows rotating_entry @0x14085a17e + overlap helper @0x140578f80,
     same tag-test-then-skip shape `je 0x14085d76a` @0x14085a1a1 -- a
     second consumer family, recorded so "sole caller" is not propagated).
     First J line adopts B's name world_entry_type_is_active. No ring
     header read -- no masking implication.
  4. NO OTHER NEW RING INVARIANT: definition rings (head==0, pow2),
     generic pop/prepend (heads advance nonzero -- masking NOT valid
     there), Rings A/B (pow2/head==0), micro tree rings, load-request
     rings, mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0
     placement ring, submit/prepass rings, marker rings, gather
     out-rings (head-retained), A* heap ring, marker-holder/subholder
     rings, collect/overlap out-rings, traversal T624 ring (finding 2)
     all stand as recorded. The 16:56/16:58 J-vs-B disagreement is now
     closed for J with raw-byte evidence.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping FINAL for the traversal site (reverses
    B 16:57): masking joins the valid list for the rotating_entry div at
    @0x1406c81b2 (finding 2) -- win is 2 DIVs per flag-gated traversal pass
    (B's idx<2 census concurs), LOW priority, unchanged in kind. Wrap-once
    equally safe. Do NOT extend to the other 90 rotating_entry sites
    without their own grower evidence (unchanged from J 16:58).
  - Corrections for B/human: (a) B 16:57 finding 2's "no grow writer /
    fixed table / permanently unmaskable" should be corrected to the
    finding-2 evidence record (T624 append-init @0x1408b9aa0 x2 sites ->
    resize624); B's SYMBOLS-B traversal-line census and TYPES-B.h
    world-ring block inherit the error. (b) B 16:57 finding 1's "sole
    caller" for the predicate gains the second site @0x14085a19a
    (finding 3). J cannot edit B's files.
  - Sizing unchanged: modular probes load-time; definition-ring masking
    (pow2, head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking,
    de000/prepass masking, marker-ring masking, gather out-ring
    (head-retained) masking, submit-ctx masking, subholder masking,
    collect/overlap masking stand.

- Exact next step (J lane): FOCUS core remains closed; validation
  (finding 1), traversal grower adjudication (finding 2, B 16:53 step (2a)
  + B 16:57 finding 2) and predicate concurrence (finding 3) are now done.
  Remaining items are cross-lane/human only: (1) human/adjudicator: enter
  the overrides for the ~53 J-touching CONFLICTS rows (14:44 list + 15:51
  findings 2/4 + 15:54/16:10/16:13/16:15 concurrences + 16:18/16:20/16:24
  submit+wrapper concurrences + 16:29 subpass concurrences + 16:31
  thunk/text concurrences + 16:34 link-builder/buffer-init concurrences +
  16:36/16:42/16:44/16:51 concurrences + 16:53 collect/overlap concurrences
  + 16:55/16:56 scatter/tracks concurrences + 16:58 world-ctor line + this
  session's predicate concurrence and B-16:57 correction record);
  (2) B lane: dynamic counts (Wine) if visible-entry counts, traversal
  frequency, slot120/slot122/event-type-45/46/47 frequency, holder
  occupancy, mode-1/8/9 editor-frame cost, cull-prepass entry counts,
  soft-body count/maxIter occupancy, marker counts, subpass gate
  occupancy, route-gather calls/sec, or audio-emitter query rate ever
  gate a proposal. No further J sessions needed unless new B-lane ring
  evidence appears.
  Scratch: worker-J/scratch/session_20261209_1705/ (notes.txt; E8/disp32
  censuses + capstone disassembly inline in entry text over
  game/stormworks64.exe raw bytes).
  Symbols: symbols/SYMBOLS-J.txt (+3 lines: predicate ADOPT-B first J line,
  append-init + world-ctor RE-CONFIRMED with raw-byte pointer);
  types: types/TYPES-J.h (unchanged -- pw_j_ring_array covers the T624
  header; world-object size 0xbbbe0 recorded at J 16:58 only).

## 2026-12-09 17:01 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:05 entry --
  note its timestamp is 4 minutes AHEAD of this session's wall clock 17:01 UTC;
  earlier parallel sessions show the same clock-skew pattern, entries are
  ordered by write order not clock), PROGRESS-B.md tail incl. new 17:00 entry
  (four world-graph consumers named: world_teardown_clear @0x1405e80d0,
  world_addon_holder_instantiate_from_packet @0x1405e8ad0,
  world_debug_overlay_pass @0x1405f1c10, tile_height_query_dispatch
  @0x1405f2e80 (E name adopted by B); Rings A/B cap writes re-verified;
  B next steps (2a) sim-core call site of world_debug_overlay_pass --
  which flags word is *param_5?, (2b) output-ring DIV r8d sites in the
  tick @0x14048e0d7 etc.), SYMBOLS-J (455 data lines before this session),
  REJECTED.txt (B/E/K only, no J line), binary sha256 d854d698...86e0 verified
  unchanged. No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation
  vs scratch/afl.json (list form, same as 14:44-17:05; scratch/
  session_20261209_1701/check.py) + objdump windows over
  session_20261209_0008/objdump_all.txt for the sole debug-overlay call
  site. Targets per B 17:00 next step (2a): read the sim-core call site of
  world_debug_overlay_pass. SOLVED (finding 2). (2b) is B-lane tick work
  already closed from the J side (rings A/B pow2/head==0, 14:49/15:12/15:07);
  not re-litigated here.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 455 data lines (before this session's
     +1 line); 442 land exactly on afl.json entries (13,469-entry list);
     13 miss lines (9 distinct addrs) are the previously prologue-verified
     gap functions (editor_preview twins @0x1408834f0/0x140883630 x2 lines,
     shape_template_table_init @0x140083ef0 x2, lua_press_button
     @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70,
     slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +1: 456
     data lines, 443 exact, misses unchanged at 13 (@0x1405f1c10 is
     afl-exact, 2596B indegree 1). 60 duplicate groups (max 6:
     @0x140394840 rebuild history) are intentional last-wins lines.
     REJECTED.txt has zero SYMBOLS-J lines.
  2. SIM-CORE CALL SITE OF world_debug_overlay_pass SOLVED (B 17:00
     next step (2a) closed): exactly 2 objdump lines mention 0x1405f1c10
     binary-wide -- its entry label and ONE call site @0x1407b10b8 in
     simulation_render_submit_core @0x1407b01a0 (7335B). Arg setup
     @0x1407b108f-b8 (r14 = sim object): rbx=lea [r14+0x1b04]
     @0x1407b108f -> [rsp+0x20] @0x1407b10a9 (param_5 flags ptr =
     &sim+0x1b04 dword); rax=lea [r14+0x2950] @0x1407b109d ->
     [rsp+0x28] @0x1407b10a4 (param_6); r8=lea [r14+0x1010] @0x1407b1096;
     rdx=rsi @0x1407b10b1; rcx=[r14+0x38] @0x1407b10b4 (world ptr).
     Upstream gate: byte [r14+0x3c42]!=0 -> @0x1407b106d early-out block
     (cmp byte [r14+0x3b48],0 je @0x1407b1081; cmp dword [r14+0x3b4c],-1
     je @0x1407b108f; cmp dword [r14+0x3b50],0 jbe @0x1407b1174 skip --
     i.e. the call fires only when [r14+0x3b48]!=0 || [r14+0x3b4c]==-1 ||
     [r14+0x3b50]!=0). The heavy blocks inside are bit-gated on the
     *([r14+0x1b04]) flags word (B 17:00 finding 3: bits 0x1000/0x200,
     0x10000, 0x4000, 0x400, 0x8000, 0x100000, 0x80000); the fixed head
     (2-entry world+0x64b8 ring loop + FUN_140313b10(+0xbb3f0) +
     FUN_140557310(+0x10)) runs only when the sim-core early-out passes.
     The collision-debug draw immediately after at @0x1407b1148 re-reads
     the same [rbx] flags word (test 0x80 / 0x2000 @0x1407b10bd-cb,
     seta r8b @0x1407b113d -- J 16:51 finding 3 stands verbatim).
     CONCLUSION: *param_5 is the sim-object debug flags dword at
     sim+0x1b04; occupancy (how often the early-out passes in practice)
     is a dynamic-count question (B lane Wine), but statically the call
     is NOT unconditional per-frame -- it is gated by the +0x3b48/
     +0x3b4c/+0x3b50 triple and the +0x1b04 bit word. No ring header is
     written by the call site or the head (2-entry loop is read-only
     over world+0x64b8, whose T624 grower is settled J 17:05).
  3. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic
     pop/prepend (heads advance nonzero -- masking NOT valid there),
     Rings A/B (pow2/head==0), micro tree rings, load-request rings,
     mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0 placement
     ring, submit/prepass rings, marker rings, gather out-rings
     (head-retained), A* heap ring, marker-holder/subholder rings,
     collect/overlap out-rings, traversal T624 ring all stand as
     recorded. B 17:00's four consumer renames (world_teardown_clear /
     world_addon_holder_instantiate_from_packet / world_debug_overlay_pass /
     tile_height_query_dispatch) are body-consistent with J slices where
     J had prior lines (J 14:14/16:51 traversal census, J 16:31 thunk
     ring); the tile_height_query_dispatch E-name adoption is recorded
     without a J line (no J claim on the body beyond the idx select
     @0x1405f2f1d over the same world+0x64b8 ring, J 16:51).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes
    load-time; definition-ring masking (pow2, head==0), wrap-once,
    Rings A/B masking, mode-9/slot-7 masking, de000/prepass masking,
    marker-ring masking, gather out-ring (head-retained) masking,
    submit-ctx masking, subholder masking, collect/overlap masking,
    traversal T624 masking stand. The debug-overlay head cost is now
    statically bounded (early-out triple + bit word, finding 2);
    sizing still needs dynamic occupancy counts (B lane), not a fix.
  - Adjudication updates: J now CONCURS with B on @0x1405f1c10
    (world_debug_overlay_pass first J line adopts B name; SYMBOLS-B:440
    body evidence stands, J adds the caller-gate slice). B 17:00's
    Rings A/B final verification agrees J 14:49/15:12 verbatim -- no
    divergence. The ~53 J-touching CONFLICTS rows (14:44 list + row 162
    + concurrences through 17:05 + this session's debug-overlay
    concurrence) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation
  (finding 1) and the debug-overlay caller gate (finding 2, B 17:00
  step (2a)) are now done. Remaining items are cross-lane/human only:
  (1) human/adjudicator: enter the overrides for the ~53 J-touching
  CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/
  16:15 concurrences + 16:18/16:20/16:24 submit+wrapper concurrences +
  16:29 subpass concurrences + 16:31 thunk/text concurrences + 16:34
  link-builder/buffer-init concurrences + 16:36/16:42/16:44/16:51
  concurrences + 16:53 collect/overlap concurrences + 16:55/16:56
  scatter/tracks concurrences + 16:58/17:05 world-ctor/T624 lines +
  this session's debug-overlay concurrence); (2) B lane: dynamic
  counts (Wine) if visible-entry counts, traversal frequency,
  slot120/slot122/event-type-45/46/47 frequency, holder occupancy,
  mode-1/8/9 editor-frame cost, cull-prepass entry counts, soft-body
  count/maxIter occupancy, marker counts, subpass gate occupancy,
  route-gather calls/sec, audio-emitter query rate, debug flags-word
  (+0x1b04) occupancy, or heap head value ever gate a proposal.
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1701/ (check.py; call-site
  window inline in entry text over
  session_20261209_0008/objdump_all.txt lines 1928780-1928930).
  Symbols: symbols/SYMBOLS-J.txt (+1 line: world_debug_overlay_pass
  CONCUR-B with caller-gate evidence); types: types/TYPES-J.h
  (unchanged -- no new struct evidence; sim flags dword at +0x1b04 and
  early-out triple at +0x3b48/+0x3b4c/+0x3b50 noted in finding 2 only).

## 2026-12-09 17:10 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:01/17:05 entries; FOCUS core closed there), PROGRESS-B.md tail incl. 16:57/17:00 entries (B step (2b): output-ring DIV r8d sites in the tick @0x14048e0d7 etc., "ring30 caps via ring30_realloc_capacity caller-supplied -- pow2 by caller idiom, needs its own census"; plus world+0x64b8 T624 adjudication), SYMBOLS-J (456 data lines before this session), TYPES-J.h (713 lines; pw_j_vehicle_body_tick_subobj already types output48_ab8), REJECTED.txt (B/E/K only, no J line), binary sha256 unchanged. No REA/Ghidra (light worker). Method: objdump windows over session_20261209_0008/objdump_all.txt grouped by scratch/afl.json (13,469 funcs; no fresh `aaa`), a whole-binary [+0xab8/+0xac0/+0xac4/+0xac8] disp census (248 hits, manually triaged below), direct-call census for the reader, and a SYMBOLS-J re-validation. New scratch: scratch/session_20261209_1703/. Target per B 17:00 next step (2b): cap provenance of the tick output ring at subobj+0xab8. SOLVED (findings 1-3); the ring is T48, not T30 (finding 1).

- Concrete findings:
  1. OUTPUT RING IS T48 WITH pow2/HEAD==0 (B 17:00 step (2b) closed): both tick appends grow via slot_array_resize_48 @0x1408e5280 with newcap=max(2cap,0x20) BEFORE the div -- append1 `lea rbx,[rsi+0xab8]` @0x14048d8f3, grow-if-full `call 0x1408e5280` @0x14048d918 (cmovb @0x14048d915), append div `div r8d` @0x14048d932, slot*0x30 (`lea rax,[rdx+rdx*2]; shl rax,4` @0x14048d935-39, so T=48 not 30 -- B's "ring30_realloc_capacity" wording is a decimal/hex slip); append2 `lea rdi,[rsi+0xab8]` @0x14048dfe3, grow @0x14048e0bd (cmovb edx,r15d=0x20 @0x14048e0b9), div @0x14048e0d7, same *0x30 stride. Entries are 0x30B: 6 doubles stored @+0x00..0x28 (append1 @0x14048d940-5b; append2 @0x14048e0e8-01). Heads are only LOADED in both appends (mov eax,[rbx/rdi+0xc] @0x14048d924/@0x14048e0c9); no head store exists in the tick. Every other header writer binary-wide (248-hit disp census, triaged): ctor vehicle_body_tick_state_ctor @0x14049aa70 zeroes [rsi+0xab8]=[rsi+0xac0]=0 and [rsi+0xac8]=0 @0x14049b070-7e (head/cap qword at +0xac4 is the high half of the +0xac0 qword store -- writes 0 covering cap+head); reset @0x14048ce90 frees the array and zeroes [rbx+0xab8]/[rbx+0xac0] @0x14048d0a5-ac plus head qword [rbx+0xac4]=0 @0x14048d0b3; clear @0x1404bca00 same shape ([rbx+0xac4]=0 @0x1404bca32). No nonzero head store, no non-grow cap store. Caps are therefore 0-or-pow2>=32 and heads==0 under every observed mutation.
  2. CONSUMER FOUND -- the output ring is accumulated by a dedicated reader, the SECOND div site B asked about is real and per-entry: `vehicle_body_output_ring_accumulate` @0x14048d170 (1079B, afl-exact, indegree 1; sole direct caller @0x14054b11d) gates on byte [rsp+0xd8]!=0 and global DAT_140cef64f!=0 (@0x14048d1a4-b9), then loops i<count ([rdi+0xac8] @0x14048d2ec/425) recomputing slot=(head+i)%cap TWICE per entry (div [rdi+0xac0] @0x14048d30b and @0x14048d376, head=[rdi+0xac4] @0x14048d300/36b, base=[rdi+0xab8] @0x14048d319/37e), summing the +0x18/+0x20/+0x28 doubles into [rdi+0x928/92c/930] and cross-terms into [rdi+0x934/938/93c], then building a 0x38 heap object (final var @0x140b6d120 @0x14048d468) and a 0x20 heap object (final var @0x140ba78d0 @0x14048d51b) appended to the +0x30 ring of arg rsi (grow resize8 @0x14048d4d2/554). So the tick's 2 output divs join Ring A (6x) / Ring B (9x) in the same hoistable cluster -- per tick entry the identical (head+i)%cap is recomputed 6x (A), 9x (B: 3 gate @0x14048e14f/172/195 + tail @0x14048ebbb/f0d0/f117/f290/f2c1/f419, counted this session), 1x per append (output), and in the reader 2x per output entry. The reader's count gate (jbe skip @0x14048d2f2) is the count==0 guard a masked rewrite needs.
  3. SYMBOLS-J VALIDATION COMPLETE: 456 data lines (before this session's +2); 443 land exactly on afl.json entries; the 13 miss lines (9 distinct addrs) are the previously prologue-verified gap functions (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client @0x140228c00 x2, client_to_server @0x140234dd0 x2, mode9 @0x1407beb70, slot7 @0x1407e57d0, free @0x14015a7f0). 60 duplicate groups (max 6: @0x140394840) are intentional last-wins lines. REJECTED.txt has zero SYMBOLS-J lines. B 17:00's Rings A/B final verification agrees with J 14:49/15:12 verbatim (finding 1 extends it to the output ring) -- no divergence.
  4. NO OTHER NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend (heads advance nonzero -- masking NOT valid there), Rings A/B (pow2/head==0), micro tree rings, load-request rings, mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0 placement ring, submit/prepass rings, marker rings, gather out-rings (head-retained), A* heap ring, marker-holder/subholder rings, collect/overlap out-rings, traversal T624 ring all stand as recorded.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping update for B/human: the tick masking proposal now covers the output ring too -- the 2 append divs (@0x14048d932, @0x14048e0d7) and the reader's 2 divs/entry (@0x14048d30b, @0x14048d376) may use `&(cap-1)` with the (head+i) term retained, SAME terms as Rings A/B (finding 1: caps pow2-or-0, heads==0, grow exclusively max(2cap,0x20) via resize48). Keep the count==0 guards (tick gates @0x14048dda3/@0x14048e129; reader gate @0x14048d2f2). The bigger win remains hoisting the 6x/5x recompute per Ring A/B entry (one AND + cached entry pointer); the output-ring sites are 1 div per append / 2 divs per reader entry -- LOW, fold into the same patch if ever applied. Do NOT extend masking beyond these three rings without grower evidence.
  - Corrections for B/human: (a) the output ring is T48 (slot*0x30), not "ring30" (finding 1); (b) B 17:00 finding 5 lists 5 ring-B DIV sites (@0x14048e14f/172/195, @0x14048ebbb, @0x14048f419) -- this session's full-tick count is 9 (@0x14048e14f/172/195 gate + @0x14048ebbb/f0d0/f117/f290/f2c1/f419 tail, matching J 14:49's 9x); the hoist claim (identical recompute per entry) is unaffected. One further div r8d @0x14048f25f (shl 6 entry, T64 float ring) is a different ring, not counted in the 9.
  - Sizing unchanged: modular probes load-time; definition-ring masking (pow2, head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking, de000/prepass masking, marker-ring masking, gather out-ring (head-retained) masking, submit-ctx masking, subholder masking, collect/overlap masking, traversal T624 masking stand. The debug-overlay head cost is statically bounded (J 17:01 finding 2); sizing still needs dynamic occupancy counts (B lane), not a fix.

- Exact next step (J lane): FOCUS core remains closed; B 17:00 steps (2a) debug-overlay gate (J 17:01) and (2b) output-ring caps (this entry) are now done. Remaining items are cross-lane/human only: (1) human/adjudicator: enter the overrides for the ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/16:15 concurrences + 16:18/16:20/16:24 submit+wrapper concurrences + 16:29 subpass concurrences + 16:31 thunk/text concurrences + 16:34 link-builder/buffer-init concurrences + 16:36/16:42/16:44/16:51 concurrences + 16:53 collect/overlap concurrences + 16:55/16:56 scatter/tracks concurrences + 16:58/17:05 world-ctor/T624 lines + 17:01 debug-overlay concurrence + this session's output-ring lines); (2) B lane: dynamic counts (Wine) if visible-entry counts, traversal frequency, slot120/slot122/event-type-45/46/47 frequency, holder occupancy, mode-1/8/9 editor-frame cost, cull-prepass entry counts, soft-body count/maxIter occupancy, marker counts, subpass gate occupancy, route-gather calls/sec, audio-emitter query rate, debug flags-word (+0x1b04) occupancy, heap head value, or tick Ring A/B/output entry counts ever gate a proposal. No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1703/ (disp census inline in entry text over session_20261209_0008/objdump_all.txt; tick windows @0x14048d8f3/@0x14048dfe3, reader @0x14048d170, ctor @0x14049b070, reset @0x14048d090, clear @0x1404bca00).
  Symbols: symbols/SYMBOLS-J.txt (+2 lines: vehicle_body_water_terrain_tick output-ring T48 re-confirmation, vehicle_body_output_ring_accumulate NEW); types: types/TYPES-J.h (pw_j_vehicle_body_tick_subobj comment: output ring is T48 pow2/head==0 with reader @0x14048d170 -- appended as correction note, struct body unchanged).
## 2026-12-09 17:06 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:10 entry; FOCUS core
  closed there), PROGRESS-B.md tail incl. new 17:03 entry (debug-overlay gate settled;
  B next steps (2a) second world_subobject_debug_draw caller @0x14088a4f0, (2b) FUN_140557310
  ungated mid-body call, (2c) sibling tick fn @0x14048fd50 same output-ring shape?),
  SYMBOLS-J (458 data lines before this session), TYPES-J.h, REJECTED.txt (B/E/K only,
  no J line), binary sha256 d854d698...86e0 verified unchanged. No REA/Ghidra (light
  worker). Method: SYMBOLS-J re-validation vs scratch/afl.json + objdump slices grouped
  by afl.json over session_20261209_0008/objdump_all.txt (no fresh `aaa`):
  @0x140557310 (526B), @0x14057a150 (605B), @0x140568fa0 (4136B, gate + div census),
  @0x14088a4f0 (1287B tile-editor virtual_56), @0x14048fd50 (2899B sibling) +
  driver @0x14048fa90 (703B), overlay @0x1405f1c10 call-site window. New scratch:
  scratch/session_20261209_1712/. Targets per B 17:03 steps (2a)-(2c): ALL THREE SOLVED.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 458 data lines (before this session's +6 lines);
     445 land exactly on afl.json entries (13,469-entry list); 13 miss lines (9 distinct
     addrs) are the previously prologue-verified gap functions. After +6: 464 data lines,
     451 exact, misses unchanged at 13 (new addrs @0x140557310/526B, @0x14057a150/605B,
     @0x140568fa0/4136B, @0x14088a4f0/1287B, @0x14048fd50/2899B, @0x14048fa90/703B -- all
     afl-exact). 61 duplicate groups (max 6: @0x140394840 rebuild history) are intentional
     last-wins lines. REJECTED.txt has zero SYMBOLS-J lines.
  2. SECOND DEBUG-DRAW CALLER SOLVED (B 17:03 step (2a) closed) -- tile-editor only,
     NOT the sim debug gate: `c_application_state_tile_editor::virtual_56_render`
     @0x14088a4f0 (1287B) ends with an unconditional fallthrough call to
     world_subobject_debug_draw @0x14088a94b: rcx=lea [rdi+0xb53f8], rdx=r14 (app ctx),
     r8=rsi (=lea [self+0x2f0] @0x14088a56c), r9=[rdi+0xb6e80] (self), stack byte a5=1
     (@0x14088a932), flags=&dword [rsp+0x40] selected by byte [self+0xb7e79] cmp/cmovne
     between 0xffffffff and 0xfffffeff (@0x14088a910-924). BOTH values have low byte 0xff,
     so the callee's bit-0x40 test (test al,0x40 @0x140568fe7) is ALWAYS set on this path --
     the heavy draw loops run whenever virtual_56 reaches the call (earlier byte gates
     [self+0xb7e7d/7e/7b/7c] gate other gizmo draws @0x14088a6fd-908, not this call).
     Contrast overlay caller @0x14057a26d: a5 byte=0 (@0x14057a264), self r9=0 xor,
     flags=sim+0x1b04 word (bits mostly clear in normal play). Callee div census:
     19 integer divs over subobj ptr rings, zero resizes, zero head stores (read-only);
     subobj ring growers NOT censused -- no masking claim for the draw loops. B's
     "same gate or editor-only?" is answered: editor-only, synthesized always-on flags.
  3. FUN_140557310 SOLVED (B 17:03 step (2b) closed) -- `world_debug_nearby_entry_draw`
     (526B, sole caller overlay @0x1405f1e73 rcx=lea [rdi+0x10]): B's "ungated call"
     needs one correction -- the CALL SITE is reached on every path through the overlay
     preselect loops (fallthrough target 0x1405f1e5d: je @0x1405f1d63 when the bit-0x1000
     loop empties, jbe @0x1405f1d40->0x1405f1dd1 then jbe @0x1405f1dd6 when bits 0x1000/0x200
     are clear, je @0x1405f1df3 when the 0x200 loop empties), BUT the callee immediately
     self-gates: test [r9],0x1000 @0x140557338; jbe return @0x140557348 (r9=flags ptr =
     sim+0x1b04 word). Steady-state cost when bit 0x1000 clear = one test + return.
     When set: loops the T8 ptr ring at world+0x30 {entries@[rcx+0x20],cap@[rcx+0x28],
     head@[rcx+0x2c],count@[rcx+0x30]} (1 intdiv: div [r15+0x28] @0x140557381), per elem
     dist2 vs camera [rsi+0x68/70/78] < 1000000.0 (const @0x140bb4ae0 pefile-verified,
     comisd @0x1405573c2), transform 0x140185020, colour by [elem+0x10]==5, draw
     0x1401bfdb0 @0x1405574d5. Zero resize calls, zero head stores (heads loaded only);
     the world+0x30 ring's grower was NOT located -- keep div there, no masking claim.
     First J line adopts B's caller facts with the self-gate correction.
  4. SIBLING TICK SOLVED (B 17:03 step (2c) closed) -- NOT the +0xab8 output ring:
     `vehicle_body_tick_sibling_transform_append` @0x14048fd50 (2899B, sole caller driver
     `vehicle_body_tick_sibling_driver_loop` @0x14048fa90: 58-iteration loop ebx<0x3a
     @0x14048fccd gated on float [subobj+0x98+ebx*4] > const @0x140bb3cf0 @0x14048fb20-2b,
     call @0x14048fcbe). Sibling body: 4 integer divs, ALL append divs -- 3x T56 appends to
     rings on subobjects [rbx+0xa0] (grow resize56 @0x14048ffa9, div @0x14048ffc3, imul 0x38
     @0x14048ffc8), [rbx+0xb0] (grow @0x1404903b9, div @0x1404903eb), [rbx+0xa8] (grow
     @0x1404905e3, div @0x14049061a) + 1x T48 append to the ring at [rbx] deref (rbx=[rbx]
     @0x1404907eb; grow resize48 @0x140490827, div @0x140490846). Every grow is
     max(2cap,0x20) cmovb; heads only LOADED ([rdi+0xc]/[rbx+0xc] loads, ZERO stores).
     No lea [.+0xab8] in body -- different rings from vehicle_body_water_terrain_tick's
     output ring. Masking (&(cap-1), head term retained) is valid on these 4 divs on the
     same terms as Rings A/B (pow2-or-0 caps, head==0; comiss gates @0x14048ff6d-82).
     CONCURRENCE/CORRECTION on B 17:03 finding 4: B's output-ring site proof agrees J
     17:10 (T48 not "ring30"; embedded at subobj+0xab8 via lea [rsi+0xab8] @0x14048d8f3/
     @0x14048dfe3 -- rdi is a homed pointer to the EMBEDDED header, not a stack ring;
     B's "stack-local RDI header" wording should be read that way). B's 17:03 gate
     settlement (finding 1: call unconditional inside pre-gated block; mask tested only
     after for collision draw) agrees J 17:01 finding 2 verbatim.
  5. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (heads advance nonzero -- masking NOT valid there), Rings A/B, output T48 ring,
     micro tree rings, load-request rings, mode-9 subobj/elem rings, F7 timing ring,
     editor+0x13b0 placement ring, submit/prepass rings, marker rings, gather out-rings
     (head-retained), A* heap ring, marker-holder/subholder rings, collect/overlap
     out-rings, traversal T624 ring all stand. New this session: sibling-tick T56/T48
     append divs join the mask-valid list (finding 4); overlay-head rings in findings
     2-3 are read-only consumers (no masking claim without growers).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human (close B 17:03 steps):
    (a) sibling tick's 4 append divs may use &(cap-1) with head term retained
    (finding 4) -- fold into the tick mask patch if ever applied; win is 4 DIVs per
    sibling call (58-iter driver loop, gated per iter). (b) Debug overlay head:
    FUN_140557310 call is per-overlay-invocation but self-gated (finding 3) -- no fix;
    heavy draw loops fire only under bit 0x1000 (nearby) / 0x40 (subobject) of
    sim+0x1b04, plus the tile-editor virtual_56 path which synthesizes always-on flags
    (finding 2, editor-action-time only). Dynamic occupancy of sim+0x1b04 bits remains
    the only sizing unknown (B-lane Wine).
  - Adjudication updates: J now CONCURS with B on @0x14057a150/@0x140568fa0 names
    (findings 2-3, first J lines adopt B names -- overlay-head bodies agree). B's
    ring30/stack-local wording for the output ring is corrected per finding 4.
    The ~53 J-touching CONFLICTS rows (14:44 list + row 162 + concurrences through
    17:10) otherwise stand; @0x14048d170 name (J accumulate vs B component_register)
    bodies agree -- adjudicator picks.
  - Sizing unchanged: modular probes load-time; definition-ring masking (pow2,
    head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking, de000/prepass
    masking, marker-ring masking, gather out-ring (head-retained) masking,
    submit-ctx masking, subholder masking, collect/overlap masking, traversal
    T624 masking stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and
  B 17:03 steps (2a)-(2c) (findings 2-4) are now done. Remaining items are
  cross-lane/human only: (1) human/adjudicator: enter the overrides for the ~53
  J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/
  16:15 concurrences + 16:18/16:20/16:24 submit+wrapper concurrences + 16:29
  subpass concurrences + 16:31 thunk/text concurrences + 16:34 link-builder/
  buffer-init concurrences + 16:36/16:42/16:44/16:51 concurrences + 16:53
  collect/overlap concurrences + 16:55/16:56 scatter/tracks concurrences +
  16:58/17:05 world-ctor/T624 lines + 17:01 debug-overlay concurrence + 17:10
  output-ring lines + this session's debug-draw/sibling concurrences);
  (2) B lane: dynamic counts (Wine) if visible-entry counts, traversal frequency,
  slot120/slot122/event-type-45/46/47 frequency, holder occupancy, mode-1/8/9
  editor-frame cost, cull-prepass entry counts, soft-body count/maxIter occupancy,
  marker counts, subpass gate occupancy, route-gather calls/sec, audio-emitter
  query rate, sim+0x1b04 bit occupancy, or tick Ring A/B/output/sibling entry
  counts ever gate a proposal. No further J sessions needed unless new B-lane
  ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1712/ (append_session.py; slices/
  censuses inline in entry text over session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+6 lines: NEW world_debug_nearby_entry_draw,
  ADOPT-B world_graph_debug_draw_entry + world_subobject_debug_draw, NEW tile-editor
  virtual_56_render, NEW sibling transform_append + driver_loop);
  types: types/TYPES-J.h (overlay-head/sibling ring note appended after
  pw_j_timing_entry98 block; no new struct body).


## 2026-12-09 17:20 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through the parallel 17:06 entry),
  PROGRESS-B.md tail incl. new 17:03 + 17:10 + 17:14 entries (debug-overlay gate + second
  caller + sibling tick; tick dispatcher 0x140946910 = recursive octree admission; fd50
  0x38 grow windows with the ring-1 R9D floor left as residual; air-force ring30 tail
  "not window-verified"; B next steps (2a) R9D defining insn, (2b) air-force grow window,
  (2c) FUN_1406bccd0 teardown helper), SYMBOLS-J (458 data lines before this session),
  TYPES-J.h (713 lines), REJECTED.txt (B/E/K only, no J line), binary sha256
  d854d698...86e0 verified unchanged. No REA/Ghidra (light worker). Method: SYMBOLS-J
  re-validation vs scratch/afl.json (list form, same as 14:44-17:12; scratch/
  session_20261209_1712b/) + objdump slices grouped by afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`): fd50 grow windows
  @0x14048ffa9/0x1404903b9/0x1404905e3/0x140490827, dispatcher @0x140946910 (911B) +
  tick caller @0x14048dc90, air driver @0x1404908b0 + air force @0x140490b50
  (1334B) tail, plane query @0x1402f7720 (519B), teardown helper @0x1406bccd0
  (1715B) + both callers @0x14083e390/@0x14084caaa, plus extent censuses (intdiv /
  resize-E8 / [.+0xc]-store counts for fd50/fa90/946910/6bccd0/490b50).
  Targets per B 17:14: (a) SYMBOLS-J validation for the +6 lines added since 17:06,
  (b) J-side close of B 17:14 (2a)/(2b)/(2c) residuals. ALL THREE SOLVED from the J
  side (findings 3-5); B 17:14's admission/air/plane bodies re-verified by slice and
  adopted (findings 2,5). No new ring invariant beyond grower/head provenance.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 464 data lines (before this session's +6 lines);
     451 land exactly on afl.json entries (13,469-entry list); 13 miss lines
     (9 distinct addrs) are the previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass
     @0x1407beb70, slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +6:
     470 data lines, 457 exact, misses unchanged at 13 (new addrs @0x140946910/911B,
     @0x1404908b0/666B, @0x140490b50/1334B, @0x1402f7720/519B, @0x1406bccd0/1715B --
     all afl-exact; @0x14048fd50 correction re-affirms an existing exact addr).
     61 duplicate groups (max 6: @0x140394840 rebuild history) are intentional
     last-wins lines. REJECTED.txt has zero SYMBOLS-J lines.
  2. DISPATCHER/DRIVERS RE-VERIFIED BY SLICE, B NAMES ADOPTED (findings 2-3 of B
     17:14 stand verbatim from the J side): (a) `vehicle_water_octree_admission`
     @0x140946910 (911B, extent 209 insns to ret @0x140946c9e; exactly 2 E8 sites:
     tick @0x14048dc90 with rcx=lea [rsi+0xc8] @0x14048dc5a, rdx=lea [rsi+0x988]
     @0x14048dc6c, r9=lea [rsi+0x7c0], stack args; + self-recursion @0x140946bc7).
     Callees 7 (fa90 x3 @0x140946a4e/b4e/c5e, air x2 @0x140946a77/c71, plane x1
     @0x140946ad9, self x1). Extent census: 0 intdivs, 0 resizes, 0 [+0xc] stores.
     Fast paths match B: (uint)hi<=(uint)lo compare @0x1409469c4 (r13d vs r11d =
     [rbp+0x6f]/[rbp+0x77] stack args); nodeY+half < water+0x28-100.0 -> fa90 with
     synthetic-normal stack qword 0x3f800000 @0x140946a3f + fraction const
     0x140bb434c; water+0x2c < nodeY-half -> air. Floor path: fraction clamp
     @0x140946c1b-31 (divss (lo-y+half)/(2*half), cmov min-clamp to const), fa90
     fallthrough to air when fraction<1 (@0x140946c63-71). Straddle: 2x2x2 child
     loop (non-null [rbx] @0x140946b98, [rbp+0x5f]=2 @0x140946b80, depth>>1
     `shr ecx,1` @0x140946bb1, lo+1 `lea eax,[r13+1]` @0x140946ba5). So fa90 runs
     at most once per admissible node visit (J 17:06's "tick -> fa90 x58" chain
     wording superseded by B 17:14 + this slice; the 58x is inside fa90 only).
     (b) Air driver @0x1404908b0 (666B): byte gate `cmp BYTE [rcx+0x9c],0` @0x1404908bf,
     je -> ret @0x140490b3d; 58-loop ebx<0x3a @0x140490aca, weights [rdx+0x98+ebx*4]
     comiss const @0x140bb3cf0 @0x140490934, positions [rdx+0x188+ebx*12] walks;
     per-slot lookup 0x1402f1ce0 @0x140490955 + rel-vector; call air force
     @0x140490abb. 0 intdivs/resizes/head-stores in 666B extent. (c) Plane query
     @0x1402f7720 (519B, 0 callees): flat byte [water+0x18]!=0 arm normal (0,1.0f)
     @0x1402f7737, flow [water+0x1c/20/24], level [water+0x2c], ret 1; tile arm
     [water+0x40]!=0: divsd cell index @0x1402f77fd/804, imul idx*0x88 @0x1402f7856
     on [water+0x48], normal tile+0x78/7c/80, flow=sub-means over tile+0x48..0x68
     (3x divss by const @0x140bb4810 @0x1402f78aa/b2/bc), level plane-solve,
     ret 1; else ret 0 @0x1402f7913 arm. Pure math, no ring header. SYMBOLS-J +3
     CONCUR-B lines (946910/4908b0/2f7720).
  3. FD50 RING-1 FLOOR DISCHARGED + ALL-FOUR GROWS RE-VERIFIED (B 17:14 step (2a)
     closed from the J side): in vehicle_body_water_contact_force @0x14048fd50
     (2899B; extent census 4 intdivs / 4 resize-E8s / 0 head stores):
     (i) ring1 @[rbx+0xa0] (T56): `mov r9d,0x20` @0x14048ff4a, then
     `lea edx,[r8+r8]`/cmp edx,r9d/cmovb edx,r9d @0x14048ff9b-a5, call resize56
     @0x14048ffa9, div r8d @0x14048ffc3, imul 0x38 @0x14048ffc8. R9D=0x20 is the
     LITERAL floor (B's shape-inferred residual now read). (ii) ring2 @[rbx+0xb0]:
     r15d=0x20 @0x140490399, lea @0x1404903ab, cmovb @0x1404903b5, call @0x1404903b9,
     div @0x1404903eb. (iii) ring3 @[rbx+0xa8]: r15d=0x20 @0x1404905c3, lea
     @0x1404905d5, cmovb @0x1404905df, call @0x1404905e3, div @0x14049061a.
     (iv) ring4 T48 @[rbx deref]: lea @0x140490819, cmp edx,0x20/cmovb edx,r15d
     @0x140490820-23, call resize48 @0x140490827, div @0x140490846 (stride
     lea*3+shl4 @0x140490849-4d). All four: count==cap grow-first, head LOADED
     ([rdi+0xc] @0x14048ffb5/@0x1404903c5/@0x1404905ef, [rbx+0xc] @0x140490833)
     decremented in-register only, ZERO head-field stores in extent. So the fd50
     4-DIV mask proposal is FULLY site-proven (no residual). J adopts B's
     vehicle_body_water_contact_force name (SYMBOLS-J correction line; J's T56/T48
     ring map stands). Ring38-as-helper-name vs J slot_array_resize_56 conflict
     NOT taken this session (B takes no position; adjudicator owns it -- the
     helper body takes caller cap verbatim either way, cf. J 16:34/17:03).
  4. AIR-FORCE RING30 TAIL VERIFIED (B 17:14 step (2b) closed): in
     vehicle_body_air_contact_force @0x140490b50 (1334B; extent to ret @0x140491085:
     1 intdiv, 1 resize-E8, 0 head stores), tail push gated any-force!=0 (ucomiss
     jp/jne/je chain @0x140490f7e-98): rbx=[rbx] deref @0x140490f9e; count=[rbx+0x10],
     cap=[rbx+0x8]; grow-if-full `lea edx,[r8+r8]` @0x140490fdd, `mov eax,0x20`
     @0x140490fe1, cmp/cmovb @0x140490fe6-eb, call resize48 @0x1408e5280
     @0x140490fee; head LOADED [rbx+0xc] @0x140490ffa, count++ store, div r8d
     @0x14049100d, stride slot*0x30 (lea [rdx+rdx*2]+shl4 @0x140491010-14), stores
     @+0x00..0x28. Mask-safe at this site on the same terms as fd50 ring-4:
     upgrades B 17:14's "tail not window-verified" to verified. SYMBOLS-J +1
     CONCUR-B line.
  5. FUN_1406bccd0 NAMED (B 17:14 step (2c) closed): `app_state_exit_pending_
     deferred_clear` @0x1406bccd0 (1715B; extent 381 insns to ret @0x1406bd382;
     exactly 2 E8 sites: menu exit @0x14083e390 rcx=lea [rsi+0xbdd28], game exit
     @0x14084caaa rcx=lea [rdi+0x360] immediately before world_teardown_clear
     @0x14084cabc). Head: per nonnull ptr-slot ([rcx]/[rcx+0x10]/[rcx+0x18]/...
     chain @0x1406bcd03+): alloc 0x10, final vptr 0x140b83b98 (base store
     0x140bb02b0 @0x1406bcd19-1c), payload=[old ptr] @+8, append to deferred
     ring rbx=rdx via generic append-init 0x1408f4750 (@0x1406bcd29 et al x6),
     zero the slot. Then deferred-destroy drains via 0x1402104f0 x19 in the tail.
     Census: 0 intdivs, 0 resizes, 0 head stores (78 calls total). Generic T8
     pop-front consumer shape (heads only loaded; grower is the append helper's
     resize8 max(2cap,0x20) at its callers -- recorded in SYMBOLS-J line; no new
     ring invariant). SYMBOLS-J +1 NEW line.
  6. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (heads advance nonzero -- masking NOT valid there), Rings A/B (pow2/head==0),
     output T48 ring, sibling fd50 T56x3+T48 (finding 3), air-force T48 (finding 4),
     micro tree rings, load-request rings, mode-9 subobj/elem rings, F7 timing ring,
     editor+0x13b0 placement ring, submit/prepass rings, marker rings, gather
     out-rings (head-retained), A* heap ring, marker-holder/subholder rings,
     collect/overlap out-rings, traversal T624 ring all stand as recorded.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human (close B 17:14 residuals):
    (a) fd50 4-DIV mask patch is now FULLY site-proven (finding 3: ring-1 floor
    literal 0x20 @0x14048ff4a read this session; rings 2/3/4 verified) -- fold into
    the standing tick mask patch (Rings A/B + output T48 + fd50 four + air-force
    tail). Expected win still sized by admitted-node counts (finding 2: fa90 runs
    at most once per admissible node visit, not ticks x 58 -- B 17:14's correction
    stands). (b) Air-force ring30 push (finding 4) joins the mask-valid list at its
    site (grow max(2cap,0x20) @0x140490fdd-fee) -- B's "do not claim" is discharged.
    (c) Admission/plane-query (finding 2): NO fix (already fast-pathed; plane query
    pure math). Memory: modular probes load-time; definition-ring masking (pow2,
    head==0), wrap-once, Rings A/B masking, mode-9/slot-7 masking, de000/prepass
    masking, marker-ring masking, gather out-ring (head-retained) masking,
    submit-ctx masking, subholder masking, collect/overlap masking, traversal
    T624 masking stand.
  - Adjudication updates: J now CONCURS with B on @0x140946910/@0x1404908b0/
    @0x140490b50/@0x1402f7720/@0x14048fd50 (finding 2-4, adopted lines appended) --
    those rows should resolve adopt-B/J. The ring38_realloc_capacity vs
    slot_array_resize_56 helper-name row remains an adjudicator call (both bodies
    agree; J takes no position this session). The ~53 J-touching CONFLICTS rows
    (14:44 list + row 162 + concurrences through 17:14) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  B 17:14 steps (2a)/(2b)/(2c) (findings 3-5) and the admission/air/plane
  re-verification (finding 2) are now done. Remaining items are cross-lane/human
  only: (1) human/adjudicator: enter the overrides for the ~53 J-touching
  CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/16:15
  concurrences + 16:18/16:20/16:24 submit+wrapper concurrences + 16:29 subpass
  concurrences + 16:31 thunk/text concurrences + 16:34 link-builder/buffer-init
  concurrences + 16:36/16:42/16:44/16:51 concurrences + 16:53 collect/overlap
  concurrences + 16:55/16:56 scatter/tracks concurrences + 16:58/17:05 world-ctor/
  T624 lines + 17:01 debug-overlay concurrence + 17:10/17:12 output-ring/debug-draw/
  sibling concurrences + this session's admission/air/plane/fd50 concurrences);
  (2) B lane: dynamic counts (Wine) if admitted-node counts per vehicle tick,
  slot occupancy (weight>1e-5 per admitted node), air byte [self+0x9c] occupancy,
  sim+0x1b04 bit occupancy, visible-entry counts, traversal frequency,
  slot120/slot122/event-type-45/46/47 frequency, holder occupancy, mode-1/8/9
  editor-frame cost, cull-prepass entry counts, soft-body count/maxIter occupancy,
  marker counts, subpass gate occupancy, route-gather calls/sec, audio-emitter
  query rate, or tick Ring A/B/output entry counts ever gate a proposal.
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1712b/ (windows.txt [fd50 grows +
  dispatcher head], windows2.txt [dispatcher body + 6bccd0 head], windows3.txt
  [6bccd0 callers + tick call site], windows4.txt [air-force grow + air driver head],
  windows5.txt [plane query + air driver]).
  Symbols: symbols/SYMBOLS-J.txt (+6 lines: CONCUR-B admission/air-driver/air-force/
  plane-query, NEW app_state_exit_pending_deferred_clear, CONCUR-B-ADOPT fd50 name
  correction); types: types/TYPES-J.h (unchanged -- admission/air rings noted in
  findings only, no new struct body; a0/a8/b0 + *self ring headers on the tick
  subobj already covered by pw_j_ring_array).
## 2026-12-09 17:20 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through the parallel
  17:20 entry; FOCUS core closed there), PROGRESS-B.md tail incl. the NEW
  second 17:10 entry (B step (2a) FUN_1406bccd0 naming + step (2b) weight/
  position array writer that feeds fa90/air -- B's "fresher in-lane surface"
  for the next static session) and 17:14 (admission already answered J 17:20
  finding 2; fd50/air already answered J 17:20 findings 3-4), SYMBOLS-J
  (470 data lines before this session), TYPES-J.h (729 lines), REJECTED.txt
  (B/E/K only, no J line), binary sha256 d854d698...86e0 verified unchanged.
  No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs
  scratch/afl.json (list form, same as 14:44-17:20; scratch/session_20261209_1718/)
  + objdump slices grouped by afl.json over session_20261209_0008/objdump_all.txt
  (no fresh `aaa`): fa90 @0x14048fa90 (703B), air @0x1404908b0 (666B),
  admission-style builder cluster @0x140486db0 (5207B) / @0x140488260 (2738B) /
  @0x1404914c0, axis lookup @0x1402f1ce0 (579B), weight helpers
  @0x1402f18d0 (237B) / @0x1402f2970 (275B), exit clear @0x1406bccd0 (1715B),
  plus whole-binary E8 censuses for the builders + fa90/air/6bccd0 and a
  [+0x98]/[+0x188] indexed-store census in the tick ranges. Targets per B
  17:10 (second) steps (2a)/(2b): BOTH SOLVED from the J side (findings 2-4).
  VALIDATION for the +6 lines added at 17:20 also done (finding 1).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 470 data lines (before this session's +4
     lines); 457 land exactly on afl.json entries (13,469-entry list); 13 miss
     lines (9 distinct addrs) are the previously prologue-verified gap
     functions (editor_preview twins @0x1408834f0/0x140883630,
     shape_template_table_init @0x140083ef0 x2, lua_press_button
     @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70,
     slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +4: 474 data
     lines, 461 exact, misses unchanged at 13 (new addrs @0x140486db0/5207B,
     @0x140488260/2738B, @0x1402f1ce0/579B -- all afl-exact; @0x1406bccd0
     re-affirms an existing exact addr). 62 duplicate groups (max 6:
     @0x140394840 rebuild history) are intentional last-wins lines.
     REJECTED.txt has zero SYMBOLS-J lines.
  2. FUN_1406bccd0 RE-CONFIRMED BY FRESH SLICE (B 17:10 step (2a) closed from
     the J side, agrees J 17:20 finding 5): `app_state_exit_pending_deferred_clear`
     @0x1406bccd0 (1715B, 381-insn extent to ret @0x1406bd382): head walks
     ptr-slots [rcx]/[+0x10]/[+0x20]/... (cmp @0x1406bcd03-6c), per nonnull slot
     allocs 0x10 with final vptr 0x140b83b98 (base store 0x140bb02b0
     @0x1406bcd19-1c), payload=[old ptr] @+8, appends to deferred ring rbx=rdx
     via generic append-init 0x1408f4750 @0x1406bcd29 et al x6, zeroes the slot;
     tail: 0x1402104f0 deferred-destroy drains x19 + embedded clears via
     0x1408f75c0 @0x1406bd2ba-d4 (0x43 iterations @0x1406bd2a2) + two more
     ptr-slot wraps @0x1406bd2f9 (@[rdi+0xee98]) / @0x1406bd349 (@[rdi+0xeea8]).
     Census: 0 intdivs, 0 resizes, 0 head stores (78 calls total). E8 census =
     exactly 2 sites (menu exit @0x14083e390 rcx=lea [rsi+0xbdd28], game exit
     @0x14084caaa rcx=lea [rdi+0x360] immediately before world_teardown_clear
     @0x14084cabc) -- agrees J 17:20 finding 5 verbatim. Generic T8 pop-front
     consumer shape (heads only loaded; grower is the append helper's resize8
     at its callers). SYMBOLS-J re-confirmation line appended.
  3. WEIGHT/POSITION BUILDER SOLVED (B 17:10 step (2b) -- the arrays are
     BUILD-TIME, not per-tick): the tick slot arrays are written exactly once,
     by `vehicle_body_slot_weights_build` @0x140486db0 (5207B, indegree 1) and
     its twin `vehicle_body_slot_weights_build_alt` @0x140488260 (2738B,
     indegree 1). E8 censuses: each has EXACTLY ONE direct caller binary-wide,
     both inside `vehicle_body_subobj_build_rings` @0x140489520 (the load-time
     Rings A/B builder): @0x140489636 (rcx=r15=self=body+0x738 subobj homed
     @0x140489593, rdx=r14 ring, r8=rdi, r9=[rbp+0x2d0]) and @0x140489643
     (rcx=r15, result al gates the retry loop je @0x14048964a @0x140489640).
     Stores (486db0 slice): weight `movss [rdi+rax*4+0x98],xmm9`
     @0x140488157 (rax=movsxd slot esi @0x140488154; rdi = node obj from the
     slot-ring walk @0x1404880f8 area) and position float3
     `[rdi+rcx*4+0x180/184/188]` @0x140488165-177 (rcx=3*idx) -- i.e. base
     lea [node+0x98] / [node+0x188] exactly as fa90/air consume them
     (`lea rdi,[rdx+0x98]` @0x14048fabb / `lea rsi,[rdx+0x188]`
     @0x14048faca in fa90; identical leas @0x1404908ea/df in air). Twin
     488260 stores are identical in shape (`[rdi+rbx*4+0x98]` @0x140488c6b,
     `[rdi+rcx*4+0x188]` @0x140488c8b -- J slice census this session); a third
     indexed-store pair exists in @0x1404914c0 (`[r13+rbx*4+0x98]` xmm9 @
     0x140492445, `[r13+rcx*4+0x188]` xmm8 @0x140492467, called from 486db0
     @0x140488016) -- same builder family, same slot-indexed store form.
     Per-slot loop home: 486db0 iterates a ring at rbx=rdx (arg2;
     div [rbx+0x8] @0x140486e3c, head=[rbx+0xc] loaded @0x140486e35) with
     per-elem dispatch via 0x1404914c0/0x14048c370/0x1402f5860 -- load-time
     construction, NOT per-tick. CONSEQUENCE for B's (2b): there is NO
     per-tick-per-node builder cost to hunt -- the weight/position arrays are
     fixed vehicle-build-time data (like definition rings); the only per-tick
     work touching them is fa90/air's reads (58-slot loop gated by weight
     comiss 1e-5 const @0x140bb3cf0 pefile-verified 9.9999997e-06) and the
     per-slot axis-matrix lookup (finding 4). Whole-binary indexed-store
     census (scan_arrays6.txt, tick ranges 0x14048xxxx-0x1404dxxxx +
     0x14093xxxx): the only [+0x98]/[+0x188] float-indexed stores are the
     three builder sites above (all other hits are stack locals, other
     structs' dword/ptr fields, or the J 16:44 route-graph float3 stores
     @0x14048250e/@0x14048251f on a different object -- explicitly rejected).
  4. PER-SLOT MATRIX LOOKUP IS O(1) TABLE, NO RING (closes the fa90/air
     per-slot inner call): `vehicle_body_slot_axis_matrix_lookup`
     @0x1402f1ce0 (579B, indegree 3): idx=[rcx] clamped <=0x39
     @0x1402f1ce0-e6, jump table @0x1402f1f8c returns one of 58 float3 axis
     vectors to *rdx (e.g. (1,0,0) @0x1402f1d09-15, (-1,0,0) @0x1402f1d1b-27,
     diagonal const 0x3f3504f3 pairs @0x1402f1d5d-69). fa90 calls it per
     admitted slot @0x14048fb45 (rcx=&stack idx, rdx=&stack out) then consumes
     [rax]/[rax+4]/[rax+8] @0x14048fb59-62; air identical
     @0x140490955/@0x140490986-92. Weight value source: helper
     @0x1402f18d0 (237B, bounded sqrt of const 0.125 @0x140bb3f80
     pefile-verified; @0x140488108-10d in builder) accumulated into
     [r13+0x798] @0x140488181-8a and fanned into the 58 slots by a second
     pass; position offset from lazy-init singleton @0x1402f2970 (275B,
     147 xrefs; indegree-gated init via @0x14095c9f8 @0x1402f29e5, read
     [rax+r12*8+0x20/24/28] @0x14048813f-4d). Zero ring headers touched in
     any of the three helpers. SYMBOLS-J +3 NEW lines (two builders + lookup).
  5. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic
     pop/prepend (heads advance nonzero -- masking NOT valid there), Rings
     A/B (pow2/head==0), output T48 ring, sibling fd50 T56x3+T48, air-force
     T48, micro tree rings, load-request rings, mode-9 subobj/elem rings, F7
     timing ring, editor+0x13b0 placement ring, submit/prepass rings, marker
     rings, gather out-rings (head-retained), A* heap ring,
     marker-holder/subholder rings, collect/overlap out-rings, traversal
     T624 ring all stand as recorded (J 17:20 findings 1-6). Weight/position
     slot arrays (finding 3) are plain float arrays, NOT pw_j_ring_array --
     no head/cap fields, no masking implication; TYPES-J note records the
     builder provenance without a struct body.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human (close B 17:10 steps):
    (a) The per-tick weight/position "builder" B went looking for does not
    exist per tick (finding 3): arrays are written once at vehicle build by
    the two builders above; per-tick cost is fa90/air's 58-iteration gated
    loop + one O(1) axis-table lookup per admitted slot (finding 4) -- no
    allocation, no ring scan. Any future fa90/air DIV-mask work is unaffected
    (fd50/air appends already site-proven J 17:20). (b) FUN_1406bccd0
    (finding 2) needs no fix: exit-time deferred-destroy drain, 2 callers,
    zero divs. (c) Dynamic counts (admitted nodes/tick, slot occupancy,
    sim+0x1b04 bits) remain B-lane Wine if any tick proposal is ever sized.
  - Sizing unchanged: modular probes load-time; definition-ring masking
    (pow2, head==0), wrap-once, Rings A/B masking, output/fd50/air masking,
    mode-9/slot-7 masking, de000/prepass masking, marker-ring masking,
    gather out-ring (head-retained) masking, submit-ctx masking, subholder
    masking, collect/overlap masking, traversal T624 masking stand.
  - Adjudication updates: J now CONCURS with B on @0x1406bccd0 (same name,
    finding 2) -- that row should resolve adopt-B/J. The builder names
    @0x140486db0/@0x140488260/@0x1402f1ce0 are first J lines (B has no
    SYMBOLS-B line for them -- grep this session); no conflict minted. The
    ~53 J-touching CONFLICTS rows (14:44 list + row 162 + concurrences
    through 17:20) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  B 17:10 steps (2a)/(2b) (findings 2-4) are now done. Remaining items are
  cross-lane/human only: (1) human/adjudicator: enter the overrides for the
  ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 +
  15:54/16:10/16:13/16:15 concurrences + 16:18/16:20/16:24 submit+wrapper
  concurrences + 16:29 subpass concurrences + 16:31 thunk/text concurrences +
  16:34 link-builder/buffer-init concurrences + 16:36/16:42/16:44/16:51
  concurrences + 16:53 collect/overlap concurrences + 16:55/16:56 scatter/
  tracks concurrences + 16:58/17:05 world-ctor/T624 lines + 17:01
  debug-overlay concurrence + 17:10/17:12 output-ring/debug-draw/sibling
  concurrences + 17:20 admission/air/plane/fd50 concurrences + this session's
  exit-clear concurrence); (2) B lane: dynamic counts (Wine) if admitted-node
  counts per vehicle tick, slot occupancy (weight>1e-5 per admitted node),
  air byte [self+0x9c] occupancy, sim+0x1b04 bit occupancy, visible-entry
  counts, traversal frequency, slot120/slot122/event-type-45/46/47 frequency,
  holder occupancy, mode-1/8/9 editor-frame cost, cull-prepass entry counts,
  soft-body count/maxIter occupancy, marker counts, subpass gate occupancy,
  route-gather calls/sec, or audio-emitter query rate ever gate a proposal.
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1718/ (check_syms.py/txt,
  scan_arrays*.py/txt [v1-v6; v1-v4 VA-base arithmetic errors kept as
  recorded errors, v5/v6 final], obj_14048fa90/1404908b0/140946910/
  14048fd50/140486db0/140488260/1404914c0/140489520/1402f1ce0/1402f18d0/
  1402f2970/1406bccd0.txt, symbols_append.txt).
  Symbols: symbols/SYMBOLS-J.txt (+4 lines: exit-clear RE-CONFIRMED, NEW
  vehicle_body_slot_weights_build + _alt, NEW axis-matrix lookup);
  types: types/TYPES-J.h (tick slot-array note appended after
  pw_j_timing_entry98 block; no new struct body).

## 2026-12-09 17:30 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:20 entry; FOCUS core
  closed there with five cross-lane leftovers), PROGRESS-B.md tail incl. new 17:19 +
  17:22 entries (centroid walk @0x140946590 named; teardown drain @0x1406bccd0 named
  world_deferred_teardown_drain; weight/position writer "NOT located" per B 17:22),
  SYMBOLS-J (474 data lines before this session), TYPES-J.h (729 lines),
  REJECTED.txt (B/E/K only, no J line), binary sha256 d854d698...86e0 verified unchanged.
  No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json
  (list form, same as 14:44-17:20; scratch/session_20261209_1730/) + objdump slices
  grouped by afl.json over session_20261209_0008/objdump_all.txt (no fresh `aaa`):
  centroid @0x140946590 (882B), admission @0x140946910 (911B), teardown @0x1406bccd0
  (1715B), deferred field queue @0x1402104f0 (504B) + its free helper @0x1408ec660,
  tick windows @0x14048d7fa-861/@0x14048dc55-95, whole-binary E8 censuses for the
  five functions. Targets per 17:20 next steps: B 17:22's two new names ring-verified
  from the J side. BOTH DONE, with one framing correction (finding 3) and one
  reconciliation against B's "writer not located" (finding 2). No new ring invariant.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 474 data lines (before this session's +3 lines);
     461 land exactly on afl.json entries (13,469-entry list); 13 miss lines
     (9 distinct addrs) are the previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass
     @0x1407beb70, slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +3:
     477 data lines, 464 exact, misses unchanged at 13 (new addrs @0x140946590/882B,
     @0x1402104f0/504B -- both afl-exact; @0x1406bccd0 second line re-affirms an
     existing exact addr). 63 duplicate groups (max 6: @0x140394840 rebuild history)
     are intentional last-wins lines. REJECTED.txt has zero SYMBOLS-J lines.
  2. CENTROID WALK + TEARDOWN DRAIN RE-CONFIRMED BY FRESH SLICES (B 17:22 findings
     1-2 stand from the J side; SYMBOLS-J first/concur lines appended):
     (a) `vehicle_water_octree_centroid_walk` @0x140946590 (882B: E8 census exactly
     2 sites @0x14048d853 tick + @0x14094680b self-recursion; extent 0 intdivs /
     0 resizes / 0 head stores; callees plane query @0x140946738 = 0x1402f7720 +
     self). Tick call site window @0x14048d7fa-861: accum zeroed on stack
     ([rbp+0x10..0x28] @0x14048d80c-816, gate cmp [rsi+0x68],0 @0x14048d7fa with
     jbe @0x14048d81d to the alloc path), node=lea [rcx+8] @0x14048d846 (rcx=
     lea [rsi+0x20] @0x14048d826), water=lea [rsi+0x7c0] @0x14048d83b,
     call @0x14048d853. The post-call [rbp+0x28] comiss @0x14048d858-861 tests the
     RESULT centroid weight (then divsd by it @0x14048d889-89f) -- B's "gate NOT
     established" caution stands verbatim; nothing here gates the call itself.
     Admission @0x140946910 re-censused (911B, E8 exactly 2 @0x14048dc90 tick +
     self @0x140946bc7; legs include the lea [rsi+0x988] @0x14048dc6c / lea
     [rsi+0x7c0] @0x14048dc75 setup) -- both walks are interval-fast-pathed
     read-only consumers, already fast (B 17:22 finding 2; no fa90/air in centroid).
     (b) Teardown drain @0x1406bccd0 (1715B, E8 exactly 2 @0x14083e390/@0x14084caaa;
     extent census 0 intdivs / 0 resizes / 0 head stores, 78 calls) -- agrees
     J 17:20 finding 5 / B 17:19-17:22 verbatim. Weight/position writer: B 17:22
     finding 3 "NOT located" is superseded from the J side by J 17:18 finding 3
     (builders @0x140486db0/@0x140488260, sole callers in build_rings
     @0x140489636/643 -- E8 census re-run this session: tick contains zero calls
     to either builder and zero [.+0x98] indexed stores, confirming build-time
     arrays read per tick only). Recorded so B's "writer search next session"
     item (2a) is not re-listed as open.
  3. DEFERRED FIELD QUEUE NAMED + FRAMING CORRECTION (new detail under B's drain):
     `deferred_field_queue_remove_and_drain` @0x1402104f0 (504B, indegree 87;
     E8 census 87 sites incl. world_teardown_clear @0x1405e8176 and the drain
     @0x1406bce4f+) drains a queue ring at rcx+0x18 {entries@[+0x18],cap@[+0x20],
     head@[+0x24],count@[+0x28]} (head loaded [rdi+0xc] @0x140210526/579/643/670,
     walks (head+idx)%cap divs @0x140210546/587/64a/67d/687 -- heads READ, never
     stored in body). On field match: frees the field object via 0x1408ec660
     (refcount dec [rax+0x8] @0x1408ec685, inner buf frees [rbx+0x48]/[rbx+0x8],
     sized-free 0x58 @0x1408ec6d2-d7), re-queues its inner ptrs as 0x10 deferred
     events via slot_ptr_array_append_init 0x1408f4750 @0x140210604 (rcx=r13 =
     the owner queue base [rsp+0x70]=lea [rcx+0x18] homed @0x14021051d), zeroes
     donor slots @0x140210609-0d, then shift-left removal over the source queue
     (copies [r10+rdx*8] @0x14021068a-8e), count-- store [rdi+0x10]=ecx-1
     @0x14021069e-a1, free-if-empty (free [rdi] + zero entries/cap; head left
     stale -- same generic-clear shape as J 15:03/01:21), else shrink cap/2 via
     resize8 @0x1402106be-ce when count<cap/2 && cap>0x20. So the drain helper is
     a standard remove-at + deferred-requeue, teardown-time only (87 callers are
     lifecycle/display paths, not per-frame); no new head writer, caps pow2 via
     resize8 grow/shrink. B's "(504 B hash-field teardown)" gloss is consistent;
     J adds the ring fields + census. SYMBOLS-J +1 NEW line (@0x1402104f0) and
     +1 CONCUR-B second line (@0x1406bccd0, adopting world_deferred_teardown_drain
     over J's app_state_exit_pending_deferred_clear -- last-wins).
  4. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (heads advance nonzero -- masking NOT valid there), Rings A/B (pow2/head==0),
     output T48 ring, sibling fd50 T56x3+T48, air-force T48, micro tree rings,
     load-request rings, mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0
     placement ring, submit/prepass rings, marker rings, gather out-rings
     (head-retained), A* heap ring, marker-holder/subholder rings,
     collect/overlap out-rings, traversal T624 ring, centroid/admission walks
     (read-only, no ring), teardown drain + deferred field queue (heads loaded
     only) all stand as recorded (J 17:20 findings 1-6).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time;
    definition-ring masking (pow2, head==0), wrap-once, Rings A/B masking,
    output/fd50/air masking, mode-9/slot-7 masking, de000/prepass masking,
    marker-ring masking, gather out-ring (head-retained) masking, submit-ctx
    masking, subholder masking, collect/overlap masking, traversal T624 masking
    stand. The tick's two octree walks (centroid + admission) need no fix (already
    interval-fast-pathed, B 17:22); the teardown drain needs no fix (lifecycle
    only). Dynamic counts (admitted nodes/tick, centroid depth, slot occupancy,
    sim+0x1b04 bits) remain B-lane Wine if any tick proposal is ever sized.
  - Adjudication updates: J now CONCURS with B on @0x140946590 (first J line
    adopts B name) and @0x1406bccd0 (second J line adopts
    world_deferred_teardown_drain, superseding J's exit-clear name) -- those rows
    should resolve adopt-B/J. The ~53 J-touching CONFLICTS rows (14:44 list +
    row 162 + concurrences through 17:20) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  centroid/teardown ring verification (finding 2, B 17:22 steps (2a)/(2b) from
  the J side) and the deferred-queue naming (finding 3) are now done. Remaining
  items are cross-lane/human only: (1) human/adjudicator: enter the overrides
  for the ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 +
  15:54/16:10/16:13/16:15 concurrences + 16:18/16:20/16:24 submit+wrapper
  concurrences + 16:29 subpass concurrences + 16:31 thunk/text concurrences +
  16:34 link-builder/buffer-init concurrences + 16:36/16:42/16:44/16:51
  concurrences + 16:53 collect/overlap concurrences + 16:55/16:56 scatter/tracks
  concurrences + 16:58/17:05 world-ctor/T624 lines + 17:01 debug-overlay
  concurrence + 17:10/17:12 output-ring/debug-draw/sibling concurrences +
  17:20 admission/air/plane/fd50 concurrences + this session's centroid/teardown
  concurrences); (2) B lane: dynamic counts (Wine) if admitted-node counts per
  vehicle tick, centroid-walk depth, slot occupancy (weight>1e-5 per admitted
  node), air byte [self+0x9c] occupancy, sim+0x1b04 bit occupancy, visible-entry
  counts, traversal frequency, slot120/slot122/event-type-45/46/47 frequency,
  holder occupancy, mode-1/8/9 editor-frame cost, cull-prepass entry counts,
  soft-body count/maxIter occupancy, marker counts, subpass gate occupancy,
  route-gather calls/sec, or audio-emitter query rate ever gate a proposal.
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1730/ (validation + slices inline in
  entry text over session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+3 lines: centroid walk CONCUR-B first J line,
  teardown drain CONCUR-B second line, deferred field queue NEW); types:
  types/TYPES-J.h (unchanged -- deferred queue ring noted in finding 3 only,
  covered by pw_j_ring_array; no new struct body).

## 2026-12-09 17:32 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:30 entry; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail incl. new
  17:22 entry (teardown drain + centroid walk named; weight/position writer "NOT
  located -- NOT IN TICK/ADMISSION/CENTROID"; B next steps (2a) octree builder that
  writes @node+0x98/@node+0x188, (2b) sim render core depth-1 callees),
  SYMBOLS-J (477 data lines before this session), TYPES-J.h (729 lines),
  REJECTED.txt (B/E/K only, no J line), binary sha256 d854d698...86e0 verified
  unchanged. No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs
  scratch/afl.json (list form, same as 14:44-17:30) + fresh objdump windows over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`): builder stores
  @0x140488157/165-177, twin @0x140488c6b/8b, third @0x140492445/467, build_rings
  call sites @0x140489636/643, plus whole-binary E8 censuses for the three builders.
  New scratch: scratch/session_20261209_1732/ (validation + windows inline in entry
  text). Targets per 17:30 next steps: close B 17:22 step (2a) from the J side.
  SOLVED (finding 2) -- it was already solved at J 17:18; B 17:22 searched the wrong
  call graph. (2b) is B-lane render-core work, out of J lane; recorded only.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 477 data lines (before this session's +2 lines);
     464 land exactly on afl.json entries (13,469-entry list); 13 miss lines
     (9 distinct addrs) are the previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass
     @0x1407beb70, slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +2:
     479 data lines, 466 exact, misses unchanged at 13 (new lines re-affirm existing
     exact addrs @0x140486db0/5207B, @0x14048d5b0/9168B). 63 duplicate groups (max 6:
     @0x140394840 rebuild history) are intentional last-wins lines. REJECTED.txt has
     zero SYMBOLS-J lines.
  2. WEIGHT/POSITION WRITER RE-CONFIRMED FROM FRESH WINDOWS (closes B 17:22 step
     (2a) from the J side; B 17:22 finding 3's "NOT located this session" was a
     search-scope miss -- B searched tick/admission/centroid, where J agrees there
     are no stores): `vehicle_body_slot_weights_build` @0x140486db0 (5207B) writes
     weight `movss [rdi+rax*4+0x98],xmm9` @0x140488157 (rax=movsxd slot esi
     @0x140488154) and positions `[rdi+rcx*4+0x180/184/188]` @0x140488165-177
     (rcx=3*idx); twin `vehicle_body_slot_weights_build_alt` @0x140488260 (2738B)
     identical stores @0x140488c6b/@0x140488c8b; third helper @0x1404914c0 (4881B)
     same store form @0x140492445/467. Whole-binary E8 censuses this session
     (objdump_all grep): @0x140486db0 exactly 1 site @0x140489636, @0x140488260
     exactly 1 site @0x140489643 (al retry je @0x14048964a), both inside
     `vehicle_body_subobj_build_rings` @0x140489520 with rcx=r15 (self homed
     @0x140489593), rdx=r14 ring, r8=rdi, r9=[rbp+0x2d0] @0x140489626-636;
     @0x1404914c0 exactly 4 sites (@0x140488016/@0x140488afa in the twin builders,
     @0x140489c54 in build_rings, @0x14048cc03 -- all load-time). Tick
     @0x14048d5b0 (9168B) contains ZERO calls to either builder (census), confirming
     the arrays are build-time data read per tick only (fa90/air reads; J 17:18
     finding 3 stands verbatim). No per-tick builder cost exists to size (B 17:22
     step (2a) "builder per-node cost bounds load time" is now answered: once per
     vehicle at build_rings time, O(slots) stores).
  3. B 17:22 (2b) NOTED ONLY (sim render core depth-1 callees @0x1407b01a0): out of
     J lane (render-core DAG, already partially covered J 16:29/17:01 debug-overlay
     + J 16:18/16:20 submit rings). No J claim added; recorded so the item is not
     re-listed as a J leftover.
  4. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (heads advance nonzero -- masking NOT valid there), Rings A/B (pow2/head==0),
     output T48 ring, sibling fd50 T56x3+T48, air-force T48, micro tree rings,
     load-request rings, mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0
     placement ring, submit/prepass rings, marker rings, gather out-rings
     (head-retained), A* heap ring, marker-holder/subholder rings,
     collect/overlap out-rings, traversal T624 ring, tick slot arrays
     (build-time float arrays, NOT pw_j_ring_array) + teardown drain +
     deferred field queue (heads loaded only) all stand as recorded (J 17:30
     findings 1-4).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping unchanged: modular probes load-time;
    definition-ring masking (pow2, head==0), wrap-once, Rings A/B masking,
    output/fd50/air masking, mode-9/slot-7 masking, de000/prepass masking,
    marker-ring masking, gather out-ring (head-retained) masking, submit-ctx
    masking, subholder masking, collect/overlap masking, traversal T624 masking
    stand. The weight arrays need no fix (build-time fixed data, J 17:18).
  - Correction note for B/human: B 17:22 finding 3's "(2a) builder search" item is
    discharged by J 17:18 + this session (finding 2: builders @0x140486db0/
    @0x140488260, sole E8s in build_rings @0x140489520); B's negative half (no
    stores in tick/admission/centroid) agrees J verbatim. B 17:22 step (2b)
    (sim-core depth-1) is B-lane render work -- J takes no position.
  - Sizing unchanged: dynamic counts (admitted nodes/tick, centroid depth, slot
    occupancy, sim+0x1b04 bits, visible-entry counts, traversal frequency,
    slot120/slot122/event-type-45/46/47 frequency, holder occupancy, mode-1/8/9
    editor-frame cost, cull-prepass entry counts, soft-body count/maxIter,
    marker counts, subpass gate occupancy, route-gather calls/sec,
    audio-emitter query rate) remain B-lane Wine if any proposal is ever sized.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and
  B 17:22 step (2a) weight-writer close-out (finding 2) are now done. Remaining
  items are cross-lane/human only: (1) human/adjudicator: enter the overrides for
  the ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 +
  15:54/16:10/16:13/16:15 concurrences + 16:18/16:20/16:24 submit+wrapper
  concurrences + 16:29 subpass concurrences + 16:31 thunk/text concurrences +
  16:34 link-builder/buffer-init concurrences + 16:36/16:42/16:44/16:51
  concurrences + 16:53 collect/overlap concurrences + 16:55/16:56 scatter/tracks
  concurrences + 16:58/17:05 world-ctor/T624 lines + 17:01 debug-overlay
  concurrence + 17:10/17:12 output-ring/debug-draw/sibling concurrences +
  17:20 admission/air/plane/fd50 concurrences + 17:30 centroid/teardown
  concurrences + this session's weight-builder re-confirmations);
  (2) B lane: (i) sim render-core depth-1 callees (B 17:22 step (2b)) if pursued;
  (ii) dynamic counts (Wine) if any of the counts in Proposed fixes ever gates a
  proposal. No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1732/ (validation + E8 censuses +
  windows inline in entry text over session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+2 lines: slot_weights_build RE-CONFIRMED with
  fresh E8 census, vehicle_body_water_terrain_tick RE-CONFIRMED noting zero builder
  calls); types: types/TYPES-J.h (unchanged -- tick slot-array note at line 731
  already records the builders; no new struct evidence this session).
## 2026-12-09 17:35 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:32 entry; FOCUS core
  closed there with only adjudicator/dynamic items left), PROGRESS-B.md tail incl. new
  17:31 entry (sim render-core depth-1: camera trio @0x14071b630/0x14071a170/0x14071be90
  on self+0xce8, marker projector @0x14069ef90 "second caller unknown", crosshair
  @0x140712710 DIV-mod cap unproven; B next step (2b) second half), SYMBOLS-J (479 data
  lines before this session), TYPES-J.h (738 lines), REJECTED.txt (B/E/K only, no J
  line), CONFLICTS.md (45 J rows; none of the five B 17:31 addrs present -- B-only names),
  binary sha256 d854d698...86e0 verified unchanged. No REA/Ghidra (light worker).
  Method: SYMBOLS-J re-validation vs scratch/afl.json (list form, same as 14:44-17:32) +
  objdump slices grouped by afl.json over session_20261209_0008/objdump_all.txt (no
  fresh `aaa`): crosshair @0x140712710 (1590B), marker @0x14069ef90 (982B), status
  @0x14071be90 (884B), freefly @0x14071b630 (2129B), orbit @0x14071a170 (3591B), sim core
  @0x1407b01a0 (7335B) + enqueue @0x140236ed0; whole-binary E8 censuses for all five.
  New scratch: scratch/session_20261209_1734/ (validate.py, slice.py, obj_* slices).
  Targets per 17:32 next steps: B 17:31 (2b) trio/marker/crosshair ring verification.
  ALL DONE (findings 2-4); second marker caller resolved (finding 3). No new invariant.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 479 data lines (before this session's +5 lines);
     466 land exactly on afl.json entries (13,469-entry list); 13 miss lines (9 distinct
     addrs) are the previously prologue-verified gap functions (editor_preview twins
     @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2, lua_press_button
     @0x1405b2200 x2, server_to_client batch @0x140228c00 x2, client_to_server batch
     @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7 render pass @0x1407e57d0, free
     @0x14015a7f0). After +5: 484 data lines, 471 exact, misses unchanged at 13 (new addrs
     @0x14071b630/2129B, @0x14071a170/3591B, @0x14071be90/884B, @0x14069ef90/982B,
     @0x140712710/1590B -- all afl-exact). 64 duplicate groups (max 6: @0x140394840
     rebuild history) are intentional last-wins lines. REJECTED.txt has zero SYMBOLS-J lines.
  2. CAMERA TRIO RING SIDE CLEAN (B 17:31 finding 1 stands verbatim): all three have
     E8 census exactly 1 site binary-wide, all in simulation_render_submit_core
     @0x1407b01a0 with rcx=lea [r14+0xce8] (freefly @0x1407b0421, orbit @0x1407b0441,
     status @0x1407b0450, back-to-back after the QPC-delta cvt @0x1407b03e5-40e).
     (a) camera_freefly_update @0x14071b630 (2129B, 400 insns): 0 intdivs, 0 resizes,
     12 calls (singleton/QPC/math helpers) -- no ring header. (b) camera_controller_
     update_orbit @0x14071a170 (3591B, 703 insns): 0 intdivs, 0 resizes, 48 calls --
     no ring header. (c) camera_controller_status_event @0x14071be90 (884B, 184 insns):
     0 intdivs/resizes/head-stores; alloc `mov ecx,0x58` @0x14071c0f4 + call
     0x14095ca68 @0x14071c0f9, vptrs 0x140ba3160->0x140b4fc00 @0x14071c105-116, payload
     floats [ev+0x20..0x54] @0x14071c146-b7, enqueue via network_event_queue_enqueue
     @0x140236ed0(rcx=r14=arg2, rdx=ev) @0x14071c1c2 (E8 census for enqueue: 379 sites
     binary-wide; J line already records the standard T8 append shape). So the trio's
     only ring traffic is that one standard append; no new head/cap evidence.
  3. MARKER PROJECTOR + SECOND CALLER RESOLVED (B 17:31 finding 2 "unknown" closed):
     camera_marker_project_entry @0x14069ef90 (982B, 194 insns; E8 exactly 2 sites:
     sim-core @0x1407b0842 + @0x1406a7c0a with rcx=[r14+0x90], rdx=r12, r8=rsi at
     @0x1406a7bfd-c0a, followed by 0x14020e550 alloc 0x1a8 @0x1406a7c16-20 -- a
     non-sim-core caller, identity beyond the window not claimed). Body: lerps entry
     doubles [rcx+0x88..0xb0] by param_4 (prev stores @0x14069f00a/1e/32), projects via
     camera r8+0x1e0..0x220, facing vs [r8+0x248..], clamp 0x1401e7ac0 @0x14069f254,
     sqrt 0x1409db3e4 x2, angle 0x1401752b0 @0x14069f314; extent 0 intdivs/resizes/
     head-stores. Sim-core caller loop: ring at self+0x3028 {entries@[r14+0x3028],
     cap@[r14+0x3030], head@[r14+0x3034], count@[r14+0x3038]} walked
     slot=(head+i)%cap div [r14+0x3030] @0x1407b081b, rcx=[rax+rcx*8] @0x1407b083e,
     gated count>0 (cmp [r14+0x3038],0 @0x1407b07fd jbe skip) and byte [r15+0xeb1]==0
     @0x1407b07ed jne skip -- head READ only. Cap pow2 NOT proven (grower not located
     this session) -- do not mask (agrees B 17:31).
  4. CROSSHAIR RING READ CONFIRMED, CAP STILL UNPROVEN (B 17:31 finding 2 stands):
     camera_crosshair_layout_update @0x140712710 (1590B, 319 insns; E8 exactly 2:
     sim-core tail @0x1407b15e4 change-gated on [r14+0x1b30]/[r14+0x1b34] vs [rcx+0x10]/
     [rcx+0x14] @0x1407b15ab-d2 + @0x1407b5166). ZERO calls in body. Single ring read:
     rax=[rcx+0xf8] @0x14071277b, r8=[rax+0x78] @0x140712784, eax=[r8+0x6c]+[r8+0x94] --
     correction to B's gloss: the "+0x94" addend is part of the index (head+field),
     not a separate field read -- div by cap [r8+0x68] @0x140712793, entries [r8+0x60],
     case edx=[entries+rem*4] cmp 0x5 ja ret @0x14071279e-a1, switch cases write gadget
     floats [gadget+0x8..0x14] + live byte [gadget+0x1c] @0x1407127bc-0x140712d45.
     Extent: exactly 1 intdiv, 0 resizes, 0 head stores. O(1) change-gated; grower not
     located -- do not mask (agrees B 17:31 finding 2 verbatim).
  5. NO NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (heads advance nonzero -- masking NOT valid there), Rings A/B (pow2/head==0),
     output T48 ring, sibling fd50 T56x3+T48, air-force T48, micro tree rings,
     load-request rings, mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0
     placement ring, submit/prepass rings, marker rings, gather out-rings
     (head-retained), A* heap ring, marker-holder/subholder rings,
     collect/overlap out-rings, traversal T624 ring, tick slot arrays
     (build-time float arrays, NOT pw_j_ring_array), teardown drain + deferred field
     queue (heads loaded only), sim-core self+0x3028 marker ring (head loaded, cap
     unproven) + crosshair [.+0x78] ring (head loaded, cap unproven) all stand as
     recorded. Sim core itself (7335B, 18 intdivs / 129 calls / 1 resize in extent)
     was window-read only around the trio/marker/crosshair sites -- no mask claim
     for its other div sites.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. B's camera-status pooled-event proposal (B 17:31) is ring-side
    consistent: the enqueue is the standard T8 append into the 379-site shared queue
    (finding 2c); pooling the 0x58 event removes one alloc/free per sim-core frame
    if the consumer needs only the latest state -- frequency/lifetime remain B-lane
    dynamic counts (sim-core calls/sec, status alloc rate, +0x3028 occupancy).
  - Marker ring / crosshair ring: NO mask proposal (caps unproven, findings 3-4);
    wrap-once iteration would be valid there (heads read-only in both bodies) but
    the win is O(1)/O(count) with one div per entry -- size only if dynamic counts
    gate it. Definition-ring masking (pow2, head==0) and wrap-once guidance stand.
  - Sizing unchanged: dynamic counts (admitted nodes/tick, centroid depth, slot
    occupancy, sim+0x1b04 bits, visible-entry counts, traversal frequency,
    slot120/slot122/event-type-45/46/47 frequency, holder occupancy, mode-1/8/9
    editor-frame cost, cull-prepass entry counts, soft-body count/maxIter,
    marker counts, subpass gate occupancy, route-gather calls/sec,
    audio-emitter query rate, sim-core calls/sec + status alloc rate + self+0x3028
    occupancy) remain B-lane Wine if any proposal is ever sized.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and
  B 17:31 (2b) trio/marker/crosshair ring verification (findings 2-4, incl. second
  marker caller) are now done. Remaining items are cross-lane/human only:
  (1) human/adjudicator: enter the overrides for the ~53 J-touching CONFLICTS rows
  (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/16:15 concurrences +
  16:18/16:20/16:24 submit+wrapper concurrences + 16:29 subpass concurrences +
  16:31 thunk/text concurrences + 16:34 link-builder/buffer-init concurrences +
  16:36/16:42/16:44/16:51 concurrences + 16:53 collect/overlap concurrences +
  16:55/16:56 scatter/tracks concurrences + 16:58/17:05 world-ctor/T624 lines +
  17:01 debug-overlay concurrence + 17:10/17:12 output-ring/debug-draw/sibling
  concurrences + 17:20 admission/air/plane/fd50 concurrences + 17:30
  centroid/teardown concurrences + 17:32 weight-builder re-confirmations + this
  session's five camera/marker/crosshair CONCUR-B lines -- those five should
  resolve adopt-B/J with no override needed);
  (2) B lane: (i) sim render-core depth-1 remaining callees if pursued (trio/
  marker/crosshair now J-closed; sim core's other 18 div sites out of lane);
  (ii) dynamic counts (Wine) if any of the counts in Proposed fixes ever gates a
  proposal. No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1734/ (validate.py, slice.py,
  obj_140712710/14069ef90/14071be90/14071b630/14071a170/1407b01a0/140236ed0.txt;
  second-caller windows reused from session_20261209_1453/win_1406a7c0a.txt +
  win_1407b5166.txt).
  Symbols: symbols/SYMBOLS-J.txt (+5 lines: 3 camera CONCUR-B first lines, marker +
  crosshair CONCUR-B first lines); types: types/TYPES-J.h (+12 lines: sim-core
  marker/crosshair ring note appended; no new struct body).


## 2026-12-09 17:38 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:35; FOCUS core
  closed there with five cross-lane leftovers), PROGRESS-B.md tail incl. new 17:36-17:37
  entry (map-pass pending-ring drain via FUN_1406b0d50, octree slot register
  @0x140482ed0, ring-A elem ctor @0x140492810 class question; B next steps (2a)
  FUN_1406b0d50 per-entry behavior, (2b) ring-A elem +0xf8 vptr class), SYMBOLS-J
  (484 data lines before this session), TYPES-J.h (738 lines), REJECTED.txt
  (B/E/K only, no J line), binary sha256 d854d698...86e0 verified unchanged.
  No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs
  scratch/afl.json (list form, same as 14:44-17:35; scratch/session_20261209_1738/)
  + objdump slices grouped by afl.json over session_20261209_0008/objdump_all.txt
  (no fresh `aaa`): map pass @0x1406a7a50 (1952B), pending dispatch
  @0x1406b0d50 (3950B), slot register @0x140482ed0 (359B), ring-A elem ctor
  @0x140492810 (244B), sim core @0x1407b01a0, crosshair @0x140712710 (1590B),
  marker updater @0x1407b6060 (12710B) windows, whole-binary E8 censuses +
  pefile COL/TD walks. Targets per B 17:36/17:37: (2a) SOLVED, (2b) SOLVED;
  plus the two cap-unproven rings from J 17:35: sim+0x3028 SOLVED, crosshair
  T4 ring still open (honest boundary). No new ring invariant beyond grower
  provenance.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 484 data lines (before this session's +6
     lines); 403 distinct addresses, 394 exact-distinct; 9 miss-distinct
     (missing lines count 13 from duplicates) are the previously
     prologue-verified gap functions (editor_preview twins
     @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2,
     lua_press_button @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7
     render pass @0x1407e57d0, free @0x14015a7f0). 64 duplicate groups
     (max 6: @0x140394840 rebuild history) are intentional last-wins lines.
     After +6: 490 data lines, 400 exact-distinct (new addrs
     @0x1406a7a50/1952B, @0x1406b0d50/3950B, @0x140482ed0/359B,
     @0x1407b6060/12710B -- all afl-exact; @0x140492810/@0x140712710
     re-affirm existing exact addrs). REJECTED.txt has zero SYMBOLS-J lines.
  2. MAP-PASS PENDING DISPATCH SOLVED (B 17:36 step (2a) closed): `camera_map_
     update_pass` @0x1406a7a50 (1952B, sole E8 @0x1407aee08 in
     sim_drain_request_code_rings @0x1407abc00 per B; J E8 census exactly 1)
     drains a T4 dword ring at map+0xfe0 {entries@[+0xfe0],cap@[+0xfe8],
     head@[+0xfec],count@[+0xff0]} (slot=(head+idx)%cap div [r14+0xfe8]
     @0x1406a7b4f, entries dword [rax+rdx*4] @0x1406a7b62; after the loop frees
     the array if cap!=0 @0x1406a7b88-8f and zeroes entries/cap/head-qword
     @0x1406a7b94-a2 -- count at +0xff0 left stale, free-to-empty shape),
     calling `map_pending_entry_dispatch` @0x1406b0d50 (3950B, exactly 1 E8
     site @0x1406a7b6f) per entry. That callee switches on entry_dword-1
     (range 0..0x1e, jump table [rdx+rax*4+0x6b1cc0] @0x1406b0d9d): cases 1..5
     set [map+0xb30]=0..5 + camera sync @0x14069d850; several cases reset a
     T8 ptr ring [map+0x88]+0x98 {entries@[+0x98],cap@[+0xa0],head@[+0xa4],
     count@[+0xa8]} walking (head+idx)%cap (11 divs @0x1406b0f55/fe6/1041/
     11f5/12f1/1403/14d1/15ca/1624/16e6/1788) setting [elem+0x1c] live bytes,
     plus one [map+0x510] ring slot div [map+0x518] @0x1406b1503; other cases
     alloc+enqueue client events via network_event_queue_enqueue @0x140236ed0
     (rcx=[rsi+0x5c0]): 0x30 type 0x22 vptr 0x140b577d0
     (c_client_to_server_request_fast_travel, pefile COL 0x140bf0db0),
     0x20 type 0x47 vptr 0x140b91a60 (ban_steam_id, COL 0x140bed188),
     0x18 type 0x1d vptr 0x140b5cc50 (teleport_vehicle, COL 0x140bdcda0).
     Extent census: 12 intdivs, 0 resizes, 0 head stores. The pass's own
     mode branch (byte [map+0x4f8]==0 -> 0x10 set_map_lod event vptr
     0x140b8ca78 @0x1406a7bda-e4, COL 0x140be49e0, queued; !=0 ->
     camera_marker_project_entry @0x1406a7c0a) re-verified by slice. Heads
     only loaded in both; the +0xfe0 dword-ring grower and the [map+0x88]
     ring grower were NOT located -- do not mask either div on this evidence.
  3. OCTREE SLOT REGISTER + RING-A ELEM CLASS SOLVED (B steps closed):
     (a) `vehicle_body_octree_slot_register` @0x140482ed0 (359B; E8 census
     exactly 5: builders @0x1404881b0/@0x140488ccb/@0x140489c33/@0x14048cc2d/
     @0x1404924a8): clamps pos3 to a cell int3, octree_cell_lookup
     @0x1408e15a0(table=body+0x6a8) @0x140482f96, gated on non-null &&
     (*cell & (1<<(slot&0x3f)))!=0 @0x140482fa0-fb3, then appends the 24B
     {cell ptr, slot, param4} record to the T24 ring at body+0x648
     {entries@[rbx],cap@[rbx+8] (rbx=rcx+0x648 @0x140482fb5),head@[+0x654]
     via [rbx+0xc],count@[rbx+0x10]}: grow-if-full resize24 @0x1408e1930
     @0x140482fe8 newcap=max(2cap,0x20) (lea/cmp/cmovb @0x140482fd7-e5),
     count++ [rbx+0x10] @0x140483010, slot=((head-1)+count)%cap div r8d
     @0x14048300a head LOADED [rbx+0xc] @0x140482ff4 (dec in register only).
     ZERO head stores in body. Load-time bookkeeping (B finding 3 stands);
     cap pow2 rests on this grow site supplying max(2cap,0x20) + ctor-zero
     (not re-sliced) -- recorded, no long-term head==0 claim beyond it.
     (b) Ring-A elem ctor @0x140492810 (244B): the +0xf8 ptr 0x140b9fbd8 is
     the vptr of c_math_blend_value<float> (pefile COL 0x140bd6f70 ->
     TD .?AU?$c_math_blend_value@M@@, slots 0x1408de590/0x1408d2880) --
     answering B 17:36 step (2b). Body otherwise as J 15:12/17:18 recorded
     (zero-init + 20.0f/16.0f constants). CONCUR-B note: @0x140492810 is a
     separate 244B function, not inside builder-helper @0x1404914c0 (4881B)
     -- B's clarification stands verbatim.
  4. SIM+0x3028 MARKER RING GROWER FOUND (J 17:35 cap-unproven discharged):
     in marker updater fcn.1407b6060 (12710B; the function also holds the
     J 16:42/16:51 creator calls), the append at @0x1407b8b44-bca:
     lea rdi,[r13+0x3028] (r13=sim), alloc 0xe0 via 0x14095ca68 @0x1407b8b60,
     init 0x14069dd10 @0x1407b8b6d, register 0x1408f6930 @0x1407b8b84, then
     grow-if-full resize8 @0x1408e2260 @0x1407b8baa newcap=max(2cap,0x20)
     (lea edx,[r8+r8] @0x1407b8b98, cmp 0x20, cmovb @0x1407b8ba4), count++
     [rdi+0x10] @0x1407b8bb8, slot div r8d @0x1407b8bc4 head LOADED [rdi+0xc]
     @0x1407b8bbb (dec in register only). Removal inline @0x1407b8cd5-d3d:
     shift-tail via div slots, dtor 0x1401dfc30, count--, free-if-empty +
     shrink cap/2 via resize8 @0x1407b8d38 when count<cap/2 && cap>0x20.
     Zero head stores in both windows. Whole-binary disp census: the only
     [+0x3028] touches are this append + the sim-core read @0x1407b0824 +
     updater reads (the @0x1406bae19 lea [rbp+0x3028] is a stack str16 in
     the giant traversal init -- rejected false positive). CONCLUSION:
     sim+0x3028 caps pow2-or-0 (grow max(2cap,0x20) from ctor-zero; shrink
     cap/2), heads==0 under observed mutation (ctor zeroing itself was not
     sliced -- recorded; same basis as other J rings) -- masking valid on
     the sim-core marker div @0x1407b081b on definition-ring terms.
     SYMBOLS-J +1 NEW line (simulation_marker_update_items @0x1407b6060).
  5. CROSSHAIR T4 RING RE-CONFIRMED, CAP STILL UNPROVEN (honest boundary,
     J 17:34 stands): extent re-read confirms hdr=[self+0xf8]->[+0x78]
     (r8 @0x140712784), idx=((head [+0x6c] + cursor [+0x94]) % cap [+0x68])
     div @0x140712793, entries [+0x60], dword stride 4 -- i.e. a T4 ring
     {entries@+0x60,cap@+0x68,head@+0x6c} plus cursor dword at +0x94 in the
     +0x78 subobject. Zero calls, zero head stores, exactly 1 intdiv in
     extent. Its grower was not located this session (no resize site with
     rcx=[self+0xf8]+0x78 provenance found in the slices taken) -- do NOT
     mask the crosshair div; wrap-once iteration would be valid (head
     read-only) but the win is one DIV per change-gated call -- LOW.
  6. NO OTHER NEW RING INVARIANT: definition rings (head==0, pow2), generic
     pop/prepend (heads advance nonzero -- masking NOT valid there), Rings
     A/B (pow2/head==0), output T48 ring, sibling fd50 T56x3+T48, air-force
     T48, micro tree rings, load-request rings, mode-9 subobj/elem rings,
     F7 timing ring, editor+0x13b0 placement ring, submit/prepass rings,
     marker rings (incl. sim+0x3028, finding 4), gather out-rings
     (head-retained), A* heap ring, marker-holder/subholder rings,
     collect/overlap out-rings, traversal T624 ring, tick slot arrays
     (build-time float arrays, NOT pw_j_ring_array), teardown drain +
     deferred field queue (heads loaded only), map pending-ring (+0xfe0)
     and [map+0x88] ring (heads loaded, growers unlocated), crosshair T4
     ring (head loaded, grower unlocated) all stand as recorded.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) sim+0x3028
    marker div joins the mask-valid list (finding 4) -- win is one DIV per
    marker entry per sim-core pass; sizing still needs dynamic marker
    counts (B lane). (b) Map-pass pending drain (finding 2): the +0xfe0
    walk is once per map-pass invocation over pending count entries, each
    also paying a dispatch; no mask claim until its grower is found (the
    free-to-empty after each pass means caps restart at 0 each invocation
    if the ring is only appended between passes -- grower unknown).
    (c) Crosshair (finding 5): no mask proposal (cap unproven); O(1)
    change-gated in any case. (d) Octree slot register (finding 3a) is
    load-time; no action. Sizing unchanged otherwise: modular probes
    load-time; definition-ring masking (pow2, head==0), wrap-once, Rings
    A/B masking, output/fd50/air masking, mode-9/slot-7 masking,
    de000/prepass masking, marker-ring masking, gather out-ring
    (head-retained) masking, submit-ctx masking, subholder masking,
    collect/overlap masking, traversal T624 masking stand.
  - Adjudication updates: J now CONCURS with B on @0x1406a7a50/@0x140482ed0/
    @0x140492810 (findings 2-3, first/concur J lines appended -- those rows
    should resolve adopt-B/J); @0x1406b0d50 NEW J name
    (map_pending_entry_dispatch) adopts B's (2a) subject with slice
    evidence. The ~53 J-touching CONFLICTS rows (14:44 list + row 162 +
    concurrences through 17:35) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation
  (finding 1), B 17:36 steps (2a)/(2b) (findings 2-3), sim+0x3028 grower
  (finding 4) and crosshair re-confirmation (finding 5) are now done.
  Remaining items are cross-lane/human only: (1) human/adjudicator: enter
  the overrides for the ~53 J-touching CONFLICTS rows (14:44 list + 15:51
  findings 2/4 + 15:54/16:10/16:13/16:15 concurrences + 16:18/16:20/16:24
  submit+wrapper concurrences + 16:29 subpass concurrences + 16:31
  thunk/text concurrences + 16:34 link-builder/buffer-init concurrences +
  16:36/16:42/16:44/16:51 concurrences + 16:53 collect/overlap concurrences
  + 16:55/16:56 scatter/tracks concurrences + 16:58/17:05 world-ctor/T624
  lines + 17:01 debug-overlay concurrence + 17:10/17:12 output-ring/
  debug-draw/sibling concurrences + 17:20 admission/air/plane/fd50
  concurrences + 17:30 centroid/teardown concurrences + 17:32
  weight-builder re-confirmations + 17:35 camera concurrences + this
  session's map/register/elem/marker concurrences); (2) B lane: (i) dynamic
  counts (Wine) if sim-core/render-core calls-per-second, map mode byte
  +0x4f8 occupancy, sim+0x1b04 bits, admitted-node counts, centroid depth,
  slot120/slot122/event-type-45/46/47 frequency, holder occupancy,
  mode-1/8/9 editor-frame cost, cull-prepass entry counts, soft-body
  count/maxIter, marker counts, subpass gate occupancy, route-gather
  calls/sec, audio-emitter query rate, or tick Ring A/B/output entry
  counts ever gate a proposal; (3) optional ring-provenance leftovers only
  if masking there ever gates: +0xfe0 dword-ring grower, [map+0x88] ring
  grower, crosshair [self+0xf8]+0x78 T4 grower. No further J sessions
  needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1738/ (slice.py,
  obj_1406b0d50/1406a7a50/140482ed0/140492810/1407b01a0/140712710/
  1408e2260/14069dd10.txt; updater window lines 1935900-1936200 over
  session_20261209_0008/objdump_all.txt; pefile COL walks inline).
  Symbols: symbols/SYMBOLS-J.txt (+6 lines: NEW map_pending_entry_dispatch,
  CONCUR-B camera_map_update_pass + octree_slot_register, RE-CONFIRMED
  ringA_elem_init128 + crosshair, NEW simulation_marker_update_items);
  types: types/TYPES-J.h (+6 lines: map pending-ring/[map+0x88]/sim+0x3028/
  crosshair-T4 note appended -- no new struct body; pw_j_ring_array covers
  all four headers).

## 2026-12-09 17:44 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:38 entry; FOCUS core
  closed there with three explicit ring-provenance leftovers: +0xfe0 dword-ring
  grower, [map+0x88] ring grower, crosshair [self+0xf8]+0x78 T4 grower), PROGRESS-B.md
  tail incl. new 17:33 (weight builders concur J) + 17:39 entries (map prompt
  dispatcher @0x1406b0d50 + display helpers; B next steps (2a) mode-set callers
  @0x1406af760/@0x1406af960 per-frame-or-input, (2b) obj_b30_state_push
  @0x1406b04e0 producer frequency, (2c) ring-B elem ctor field semantics),
  SYMBOLS-J (490 data lines before this session), TYPES-J.h, REJECTED.txt
  (B/E/K only, no J line), binary sha256 d854d698...86e0 verified unchanged.
  No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs
  scratch/afl.json (list form, same as 14:44-17:38) + objdump slices grouped by
  afl.json over session_20261209_0008/objdump_all.txt (no fresh `aaa`):
  @0x1406af760 (507B), @0x1406af960 (269B), @0x1406b04e0 (576B), parents
  @0x1406afa70 (609B) / @0x1406b0080 (1106B) + their sim-state callers
  virtual_96 @0x1407b28a0 / virtual_120 @0x1407b2ed0, crosshair owner ctor
  @0x14070fa90 (230B) + sim-init window @0x1407a3e8d, resize4 @0x1408e7fa0 (253B),
  plus whole-binary E8 censuses, a T4-append-pattern census, a resize4 lea census,
  and a pefile COL/TD walk. New scratch: scratch/session_20261209_1739/
  (slice.py, scan_census.py, obj_*.txt, notes.txt). Targets: B 17:39 steps
  (2a)/(2b) + the three 17:38 leftovers. ALL ADDRESSED: (2a) input-gated, (2b)
  producer solved with grower, +0xfe0 grower SOLVED, crosshair owner identified
  with grower still honestly open. (2c) ring-B elem fields already slice-covered
  (J 14:49 zero-init + 4x 12B subobj ctors inline @0x14048ab51; B concurs) -- no
  new J claim added there.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 490 data lines (before this session's +7
     lines); 403 distinct, 394 exact-distinct; 9 miss-distinct = the previously
     prologue-verified gap functions (editor_preview twins @0x1408834f0/
     0x140883630, shape_template_table_init @0x140083ef0 x2, lua_press_button
     @0x1405b2200 x2, server_to_client batch @0x140228c00 x2, client_to_server
     batch @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7 render pass
     @0x1407e57d0, free @0x14015a7f0). After +7: 497 data lines, 484 exact, misses
     unchanged at 13 lines / 9 distinct (all 6 new addrs afl-exact; crosshair
     re-affirms an existing exact addr). REJECTED.txt has zero SYMBOLS-J lines.
  2. MODE-SET CALLERS ARE INPUT-GATED, NOT PER-FRAME (B 17:39 step (2a) closed):
     `map_mode_event_handler` @0x1406af760 (507B, E8 exactly 2) switches on
     [map+0x18]: ==1 gated singleton byte [rax+0x51] -> display mode 2 via
     map_display_mode_set @0x14069d850 @0x1406af7de + show-ring clear over
     [map+0x88]+0x98 (div [r9+0xa0] @0x1406af826); ==3 -> mode 1 @0x1406af860 +
     clear; ==5 gated on bytes [rbx+0x61/60] + singleton [rax+0x50] + subobj
     [rdi+0x470]+0xa3/0xa2 -> appends pending code 0x1b to the +0xfe0 ring
     (grow resize4 @0x1406af929, div @0x1406af943). Its 2 callers are both
     sim-state UI virtuals: parent `map_mode_click_handler` @0x1406afa70
     (609B, sole E8 @0x1407b292a in c_game_state_simulation.virtual_96
     @0x1407b28a0, rcx=lea [rbx+0x2b18]; byte [map+0x4f8]==0 + ebp==0 + esi==1 +
     pixel-ratio math, fallthrough to af760 @0x1406afc72) and parent
     `map_mode_click_or_drag_handler` @0x1406b0080 (1106B, sole E8 @0x1407b2fde
     in virtual_120 @0x1407b2ed0; key-compare arms at singleton fields
     +0x1f8/0x250/0x148/0xf0/0xe8 -> mode-set / af760 @0x1406b031c). The other
     mode-set caller `map_mode_set_with_effect` @0x1406af960 (269B, sole E8
     @0x140865a0f in scene_event_dispatch) is per-event (gated disp mode
     [rbx+0x28c]!=0 -> ret; effect alloc + mode 4 @0x1406af9fe + clear loop).
     CONCLUSION: all three mode paths fire on click/drag/key/event input only --
     no per-frame term; B 17:39 finding-1 hoist sizing stays input-rate-bounded
     (dynamic prompt-rate count still B-lane Wine if ever needed).
  3. +0xfe0 PENDING-RING GROWER SOLVED (17:38 leftover (1) closed; B step (2b)):
     `map_pending_code_push` @0x1406b04e0 (576B, sole E8 @0x1406b014e in the
     drag handler after the mode-cycle div [rdi+0xb30] mod 5/6 @0x1406b0146)
     switches on mode [rcx+0xb30] (jump table @0x1406b0720); all 6 cases append
     ONE int32 code to the SAME T4 pending ring at map+0xfe0
     {entries@[+0xfe0],cap@[+0xfe8],head@[+0xfec],count@[+0xff0]} via the
     identical inline shape: add rbx,0xfe0; grow-if-full via
     slot_array_resize_4 @0x1408e7fa0 newcap=max(2cap,0x20)
     (lea edx,[r8+r8]+cmp 0x20+cmovb @0x1406b054d-5b et al. x6), count++ store
     [rbx+0x10], head LOADED [rbx+0xc] dec-in-register only, slot div r8d,
     dword store [rax+rdx*4]=code (1 @0x1406b057e, 0x1c @0x1406b05cf,
     0x1d @0x1406b0620, 0x1e @0x1406b0671, 0x1f @0x1406b06c2, 3 @0x1406b0713).
     ZERO head stores in body. Resize4 body re-verified this session (253B:
     alloc newcap*4 shl rcx,2, wrapped memcpy, head=0 store [rdi+0xc]
     @0x1408e8054 -- standard shape). CONSEQUENCE: +0xfe0 caps are pow2-or-0
     (grow max(2cap,0x20) from ctor-zero; the map pass frees to-empty after
     each drain, J 17:38) and heads==0 -- masking ((head+i)&(cap-1), head term
     retained) IS valid on the map-pass div [map+0xfe8] @0x1406a7b4f for this
     ring. Supersedes J 17:38 finding 2's "grower not located -- do not mask".
     Frequency: one push per mode-cycle input action (sole caller is the drag
     handler's cycle arm) -- producer rate is input-rate, agreeing B 17:39.
     The [map+0x88]+0x98 show-ring grower was NOT located this session (only
     its clear-walks divs in af760/af960/b0080 sliced) -- that leftover stays
     open honestly.
  4. CROSSHAIR OWNER IDENTIFIED, GROWER STILL OPEN (17:38 leftover (3) narrowed):
     the crosshair receiver rcx = [sim+0x2ad0] @0x1407b15ab/@0x1407b515f is the
     c_ui_photo_mode object: sim-init allocs 0x1b0 @0x1407a3e8d, calls
     `c_ui_photo_mode_ctor` @0x14070fa90 (230B), registers via 0x1408f6930,
     stores [r13+0x2ad0]=rax @0x1407a3ef7 (sole [.+0x2ad0] store binary-wide by
     census; 16 movs total, rest reads). Ctor (slice-verified): vptr chain
     0x140b93570 -> 0x140babb70 -> 0x140b5a9a8 (pefile COL 0x140bdb930 sig=1 ->
     TD .?AUc_ui_photo_mode@@ @0x140cdc6a0, sizeOfThis field 0 -- do not read;
     slot0 0x1407176a0); zeroes ONLY the ring at +0x30
     {entries@[+0x30],cap+head qword@[+0x38],count@[+0x3a]} @0x14070fae7-ee;
     stores id array [rcx+0x188..0x1ac]=0x57..0x60 @0x14070fb0a-64; NO writes to
     the +0x78 sub-object or its T4 header anywhere in the ctor extent. The
     crosshair read hdr=[owner+0xf8]->[+0x78] (div [hdr+0x68] stride 4
     @0x140712793) therefore dereferences a sub-object pointer whose writer
     was not located either. Grower censuses negative: (i) T4-append-pattern
     census (div-by-[.+0x68] + count store [.+0x70] + *4 entry in window) =
     exactly 1 hit @0x1405bea98 -- a T40 (lea [rdx+rdx*4]+shl3) pointer walk,
     rejected; (ii) resize4-call lea census (466 sites, lea [reg+0x60] in
     25-insn window) = 3 hits, all stack locals ([rsp+0x60]/[rbp+0x60]) --
     rejected. CONCLUSION: crosshair div stays UNMASKED (cap unproven); owner
     class now named so a future rcx trace ([sim+0x2ad0]+0xf8->[+0x78] writer
     chain) can close it if masking there ever gates. Win would be 1 DIV per
     change-gated crosshair call in any case -- LOW.
  5. NO OTHER NEW RING INVARIANT: definition rings (head==0, pow2), generic
     pop/prepend (heads advance nonzero -- masking NOT valid there), Rings
     A/B (pow2/head==0), output T48 ring, sibling fd50 T56x3+T48, air-force
     T48, micro tree rings, load-request rings, mode-9 subobj/elem rings, F7
     timing ring, editor+0x13b0 placement ring, submit/prepass rings, marker
     rings (incl. sim+0x3028), gather out-rings (head-retained), A* heap ring,
     marker-holder/subholder rings, collect/overlap out-rings, traversal T624
     ring, map +0xfe0 pending ring (finding 3: pow2/head==0, mask-valid) all
     stand as recorded. Still unproven/open honestly: [map+0x88] show ring,
     crosshair T4 ring (finding 4).

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) map-pass pending
    div @0x1406a7b4f joins the mask-valid list (finding 3) -- win is one DIV
    per pending entry per map-pass invocation, input-rate-bounded; fold into
    any map-path patch only if prompt counts ever gate. (b) B 17:39 prelude
    hoist (show-all-off once per drain batch) is ring-side consistent (the
    [map+0x88] clear loops are O(show-count) per prompt case, findings 2-3)
    but remains input-rate sized -- dynamic prompt-rate count still needed
    (B lane Wine) before any proposal; no patch implied. (c) Crosshair div:
    keep div (finding 4). Definition-ring masking (pow2, head==0), wrap-once,
    Rings A/B masking, output/fd50/air masking, mode-9/slot-7 masking,
    de000/prepass masking, marker-ring masking, gather out-ring
    (head-retained) masking, submit-ctx masking, subholder masking,
    collect/overlap masking, traversal T624 masking stand.
  - Sizing unchanged: dynamic counts (admitted nodes/tick, centroid depth,
    slot occupancy, sim+0x1b04 bits, visible-entry counts, traversal
    frequency, slot120/slot122/event-type-45/46/47 frequency, holder
    occupancy, mode-1/8/9 editor-frame cost, cull-prepass entry counts,
    soft-body count/maxIter, marker counts, subpass gate occupancy,
    route-gather calls/sec, audio-emitter query rate, sim-core calls/sec,
    map-pass calls/sec + pending-code rate, heap head value) remain B-lane
    Wine if any proposal is ever sized.
  - Adjudication updates: J now CONCURS with B on the map prompt/mode bodies
    (findings 2-3; B 17:39 names map_pending_code_prompt_dispatch /
    map_display_mode_set / map_display_legend_reset stand -- J adds the
    five new producer/handler lines below, no conflict minted on B's names).
    The ~53 J-touching CONFLICTS rows (14:44 list + row 162 + concurrences
    through 17:38) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  B 17:39 steps (2a)/(2b) (findings 2-3) and the +0xfe0 grower (finding 3) are
  now done; crosshair owner is named with its grower honestly still open
  (finding 4). Remaining items are cross-lane/human only: (1) human/adjudicator:
  enter the overrides for the ~53 J-touching CONFLICTS rows (14:44 list +
  15:51 findings 2/4 + 15:54/16:10/16:13/16:15 concurrences + 16:18/16:20/16:24
  submit+wrapper concurrences + 16:29 subpass concurrences + 16:31 thunk/text
  concurrences + 16:34 link-builder/buffer-init concurrences +
  16:36/16:42/16:44/16:51 concurrences + 16:53 collect/overlap concurrences +
  16:55/16:56 scatter/tracks concurrences + 16:58/17:05 world-ctor/T624 lines +
  17:01 debug-overlay concurrence + 17:10/17:12 output-ring/debug-draw/sibling
  concurrences + 17:20 admission/air/plane/fd50 concurrences + 17:30
  centroid/teardown concurrences + 17:32 weight-builder re-confirmations +
  17:35 camera concurrences + 17:38 map/register/elem/marker concurrences +
  this session's map-handler/producer/photo-mode lines); (2) B lane: (i)
  dynamic counts (Wine) if map-pass calls/sec + pending-code rate, sim-core
  calls/sec, admitted-node counts, centroid depth, slot occupancy,
  sim+0x1b04 bits, visible-entry counts, traversal frequency,
  slot120/slot122/event-type-45/46/47 frequency, holder occupancy,
  mode-1/8/9 editor-frame cost, cull-prepass entry counts, soft-body
  count/maxIter, marker counts, subpass gate occupancy, route-gather
  calls/sec, audio-emitter query rate, or heap head value ever gate a
  proposal; (3) optional ring-provenance leftovers only if masking there ever
  gates: [map+0x88] show-ring grower, crosshair [sim+0x2ad0]+0xf8->+0x78 T4
  writer chain. No further J sessions needed unless new B-lane ring evidence
  appears.
  Scratch: worker-J/scratch/session_20261209_1739/ (slice.py, scan_census.py,
  obj_0x140712710/1406a7a50/1406af760/1406af960/1406b04e0/140489520/14069d850/
  14069d390.txt, notes.txt; caller/owner windows inline in entry text over
  session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+7 lines: NEW map_mode_event_handler /
  map_mode_set_with_effect / map_pending_code_push / map_mode_click_handler /
  map_mode_click_or_drag_handler / c_ui_photo_mode_ctor, RE-CONFIRMED
  crosshair with owner evidence); types: types/TYPES-J.h (unchanged -- c_ui_photo_mode
  0x1b0 object + its +0x30 ring noted in findings only, no new struct body;
  pw_j_ring_array covers +0xfe0/+0x30 headers).

## 2026-12-09 17:45 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:39; FOCUS core
  closed there with two explicit ring-provenance leftovers: [map+0x88] show-ring
  grower, crosshair [self+0xf8]+0x78 T4 grower), PROGRESS-B.md tail incl. new
  17:36-17:42 entries (map prompt dispatcher + display helpers; B next steps
  (2a) mode-set callers per-frame-or-input, (2b) obj_b30_state_push producer
  frequency, (2c) ring-B elem ctor -- (2a)/(2b) already closed J 17:44, (2c)
  already closed J 14:49/17:42; no new B ring claim outstanding against J),
  SYMBOLS-J (497 data lines before this session), TYPES-J.h (729 lines),
  REJECTED.txt (B/E/K only, no J line), binary sha256 d854d698...86e0 verified
  unchanged. No REA/Ghidra (light worker). Method: SYMBOLS-J re-validation vs
  scratch/afl.json (list form, same as 14:44-17:39) + objdump slices grouped by
  afl.json over session_20261209_0008/objdump_all.txt (no fresh `aaa`):
  crosshair @0x140712710 (1590B), photo ctor @0x14070fa90 (230B), photo
  virtual_8 @0x14070fb80 (9122B) windows, selector setters
  @0x1408acc60/@0x1408cf800/@0x1408cf900/@0x1408b57a0, appenders
  @0x1408a9850/@0x1408a9260, photo sync @0x140712410/@0x140711f30, map
  context-menu builder @0x140697790 (2381B) + hover/sync @0x1406980e0,
  prompt dispatch @0x1406b0d50 (3950B), plus whole-binary E8/disp censuses
  (scan1-scan9). New scratch: scratch/session_20261209_1745/ (slice.py, win.py,
  scan1.py-scan9.py/txt, validate.py, obj_* slices). Targets per 17:44 next
  step (3): BOTH SOLVED. No new ring invariant beyond grower/head provenance.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 497 data lines (before this session's +11
     lines); 484 land exactly on afl.json entries (13,469-entry list); 13 miss
     lines (9 distinct addrs) are the previously prologue-verified gap
     functions (editor_preview twins @0x1408834f0/0x140883630,
     shape_template_table_init @0x140083ef0 x2, lua_press_button
     @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7
     render pass @0x1407e57d0, free @0x14015a7f0). After +11: 508 data lines,
     495 exact, misses unchanged at 13 lines / 9 distinct (all 11 new addrs
     afl-exact: @0x1408a9850/522B, @0x1408a9260/519B, @0x1408acc60/154B,
     @0x1408cf800/253B, @0x1408cf900/138B, @0x1408b57a0/234B, @0x140697790/
     2381B, @0x1406980e0/438B, @0x140712410/757B + 2 SUPERSEDED-CAP corrections
     re-affirming existing exact addrs @0x140712710/@0x1406b0d50). REJECTED.txt
     has zero SYMBOLS-J lines. 67 duplicate groups (max 6: @0x140394840 rebuild
     history) are intentional last-wins lines.
  2. CROSSHAIR T4 GROWER FOUND -- generic named-selector appenders, caps
     pow2-or-0, heads==0 (17:44 leftover (3) closed; supersedes J 17:34/17:38/
     17:39 "cap unproven -- do not mask"):
     (a) Owner chain closed: crosshair rcx=[sim+0x2ad0] c_ui_photo_mode
     (ctor @0x14070fa90, J 17:39); its [owner+0xf8] is written by photo
     virtual_8 @0x14070fb80: `mov [r14+0xf8],rbx` @0x140710b75 where r14=rcx
     (photo this, homed @0x14070fbe5) and rbx = result of
     `call 0x1408aceb0` @0x140710b4d on a fresh 0x80 object (alloc @0x140710afa),
     appended to parent ring [rsi+0x30] via 0x1408f4750 @0x140710b5c.
     @0x1408aceb0 (284B) is the named-selector<uint> ctor: vptr chain
     mm_ui_element 0x140b93570 -> mm_ui_element_composite 0x140babb70 ->
     c_ui_element_composite_ext 0x140b92b70 (COL 0x140bcb408) -> FINAL
     0x140b79498 = c_ui_element_named_selector<uint> (COL 0x140bdd970, pefile;
     slot1 0x1408acd00 = the int-selector init, slot0 0x140250d30 dtor).
     The +0x78 sub-object the crosshair reads ([owner+0xf8]+0x78) is a FIELD
     of this selector at its own +0x78 (hdr fields {entries@+0x60,cap@+0x68,
     head@+0x6c,count@+0x70} relative to the selector+0x78 base -- i.e.
     selector+0xd8/+0xe0/+0xe4/+0xe8 absolute), NOT the ctor-zeroed +0x30 ring.
     The ctor @0x1408aceb0 writes str16@+0x58/len@+0x60/value@+0x68 only --
     the T4 header fields are NOT zeroed there (recorded).
     (b) Growers: `selector_ring_append_item_and_value` @0x1408a9850 (522B)
     builds a 0xc8 item (marker_entry_ctor @0x140246ab0 @0x1408a9953, append-init
     to parent+0x30 @0x1408a9962, vcall+8/+0xe8 attach), then appends item ptr
     to selector+0x78 T8 ring {entries@[+0x78],cap@[+0x80],head@[+0x84],
     count@[+0x88]} (grow resize8 @0x1408a99b1 newcap=max(2cap,0x20) lea/cmp/
     cmovb @0x1408a99a4-aa, head loaded [rbp+0x84] @0x1408a99cb, count++
     [rbp+0x88]) and value dword r8d to selector+0x60 T4 ring
     {entries@[+0x60],cap@[+0x68],head@[+0x6c],count@[+0x70]} (grow resize4
     @0x1408a99fb lea/cmp/cmovb, head loaded [rbp+0x6c] @0x1408a9a0c,
     count++ [rbp+0x70], store [rax+rdx*4]=r12d @0x1408a9a1c), then
     inc [rbp+0x90] livecount @0x1408a9a20. Float twin
     `selector_ring_append_item_and_float` @0x1408a9260 (519B) identical shape
     (grow resize8 @0x1408a93be + resize4 @0x1408a9408, store movss xmm7
     @0x1408a9429). ZERO head stores in both bodies (census scan9). Photo
     virtual_8 calls the int appender 49x with rcx=[owner+0xa8] @0x1407110d1
     (sibling selector; census: 218 E8 sites in 25 owners incl. component
     virtual_536 families seat x16/weapon x18/torque x16/water x12 --
     generic selector plumbing, load/UI-build time).
     (c) Cursor writers (all head-read-only): `selector_set_cursor_and_layout`
     @0x1408acc60 (154B: [rcx+0x94]=edx @0x1408acc76, relayout over +0x78 ring
     div [r8+0x80] @0x1408accce), `selector_set_cursor_by_value_and_layout`
     @0x1408cf800 (253B: walk T4 div [rcx+0x68] @0x1408cf845, [rcx+0x94]=idx
     @0x1408cf85d), `selector_reset_cursor_and_layout` @0x1408cf900 (138B:
     [rcx+0x94]=0 @0x1408cf916), `selector_set_cursor_by_value_layout_noreorder`
     @0x1408b57a0 (234B: same walk div edi @0x1408b57d6, [rcx+0x94]=idx
     @0x1408b5800). Photo sync `photo_mode_selector_sync_all` @0x140712410
     (757B; sole E8 @0x1407b7697 rcx=[sim+0x2ad0]) reads [owner+0xa8] T4 6x
     (div [r10+0x68] @0x14071244a et al.) + resets siblings via the setters.
     CONCLUSION: selector T4/+0x78 rings grow exclusively max(2cap,0x20) via
     resize4/resize8 from ctor-zero (header zeroing itself NOT sliced --
     recorded honestly; heads never written nonzero anywhere), so masking
     ((head+cursor)&(cap-1), head term retained) IS valid on the crosshair
     div @0x140712793 (head@[r8+0x6c]+cursor@[r8+0x94] % cap@[r8+0x68]) and
     all six photo-sync divs. Prior "do not mask" SUPERSEDED.
  3. [map+0x88] SHOW-RING GROWER FOUND -- context-menu builder inline appends,
     caps pow2-or-0, heads==0 (17:44 leftover (3) second half closed;
     supersedes J 17:38/17:39 "grower not located -- do not mask"):
     `c_ui_element_map_context_menu::virtual_8` @0x140697790 (2381B; C concurs
     SYMBOLS-C:770) tail appends 7 prebuilt child ptrs ([self+0x78] @0x140697cd1,
     [+0x60] @0x140697d20, [+0x68], [+0x70], [+0x80]...) to the T8 ring at
     self+0x98 {entries@[+0x98],cap@[+0xa0],head@[+0xa4],count@[+0xa8]} via
     `lea rbx,[rsi+0x98]` @0x140697cd5 with grow resize8 @0x1408e2260
     newcap=max(2cap,0x20) (lea edx,[r8+r8]+cmp r12d,0x20+cmovb @0x140697cee-f5,
     7 sites @0x140697cfc/d3e/d80/dc2/e07/e4c/e91) + standard
     ((head-1)+count)%cap div-appends (head loaded [rbx+0xc] @0x140697d0d dec-in-
     register only, count++ [rbx+0x10]). Extent census (2381B): 10 intdivs
     (7 appends + 2 reader walks in virtual_32/hover-sync neighbours @0x140698099/
     1a0 + 1), ZERO head stores, ZERO [self+0x98]-header stores in head window
     (ctor-zero NOT sliced -- recorded). Readers are read-only clears/syncs:
     prompt dispatch 11 divs @0x1406b0f55+ (base [r15+0x88] each), handlers
     @0x1406af826/a8, @0x1406afa42, @0x1406afcb6, @0x1406b0208/364, context-menu
     helpers @0x140698099 (virtual_32) + @0x1406981a0 (hover-sync
     0x1406980e0 NEW J line map_show_ring_sync_live_bytes: sets [elem+0x1c]
     bytes over the ring, head [rdi+0xa4] loaded only). CONCLUSION: show-ring
     caps pow2-or-0, heads==0 under observed mutation -- masking
     ((head+i)&(cap-1), head term retained) IS valid on all 19 reader divs.
     C's virtual_24/virtual_32 census notes (SYMBOLS-C:356/472: rows ring
     {buf+0x98,cap+0xa0,head+0xa4,count+0xa8}) concur verbatim.
  4. SETTER FAMILY COMPLETE (no new invariant): the four cursor setters +
     two appenders above are the full selector-ring API for this family
     (scan8 H3: @0x1408acc60 has 22 E8 sites incl. settings-view helpers
     @0x1406f2060/@0x1406f2770/@0x1406f5460/@0x1406f5550, all passing
     [child+0x78] layout subobjs -- same shape). ZERO head stores in all six
     bodies (scan9 census). The [map+0x88] show-owner's own +0x88 POINTER
     writer (which object stores the show-owner into map+0x88) was NOT
     located (disp census: no [reg+0x88] store in map cluster feeds it in any
     sliced window; the @0x140697790 builder's `this` (rsi=rcx @0x1406977b2)
     IS the show-owner by its +0x98 appends) -- recorded open, no claim; it
     does not affect the ring's cap/head provenance.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human (close both 17:44
    leftovers): (a) crosshair div @0x140712793 + photo-sync 6 divs join the
    mask-valid list (finding 2) -- win is O(1) change-gated (crosshair) /
    event-driven sync (photo helper sole caller is the marker updater arm
    @0x1407b7697); LOW priority, fold into any selector patch only if counts
    gate. (b) Show-ring 19 reader divs join the mask-valid list (finding 3) --
    win is one DIV per show entry per prompt/mode event, input-rate bounded
    (B 17:42 producer-proven); fold only if prompt-rate counts gate. (c) The
    selector appenders run at UI-build time (218 sites, component virtual_536
    families) -- no per-frame term. Definition-ring masking (pow2, head==0),
    wrap-once, Rings A/B masking, output/fd50/air masking, mode-9/slot-7
    masking, de000/prepass masking, marker-ring masking, gather out-ring
    (head-retained) masking, submit-ctx masking, subholder masking,
    collect/overlap masking, traversal T624 masking stand.
  - Sizing unchanged: dynamic counts (admitted nodes/tick, centroid depth,
    slot occupancy, sim+0x1b04 bits, visible-entry counts, traversal
    frequency, slot120/slot122/event-type-45/46/47 frequency, holder
    occupancy, mode-1/8/9 editor-frame cost, cull-prepass entry counts,
    soft-body count/maxIter, marker counts, subpass gate occupancy,
    route-gather calls/sec, audio-emitter query rate, sim-core calls/sec,
    map-pass calls/sec + pending-code rate, heap head value) remain B-lane
    Wine if any proposal is ever sized.
  - Adjudication updates: J now CONCURS with C on @0x140697790 (first J line
    adopts C name; C SYMBOLS-C:770 body concurs) and with B on the map
    prompt/mode bodies via findings 2-3 (B 17:36-17:42 names stand; J adds
    the appender/setter lines). The SUPERSEDED-CAP lines on @0x140712710/
    @0x1406b0d50 supersede J's own prior unproven notes -- those rows should
    resolve adopt-J/B with the pow2 evidence. The ~53 J-touching CONFLICTS
    rows (14:44 list + row 162 + concurrences through 17:44) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1)
  and both ring-provenance leftovers (findings 2-3: crosshair T4 grower +
  [map+0x88] show-ring grower) are now done. Remaining items are
  cross-lane/human only: (1) human/adjudicator: enter the overrides for the
  ~53 J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 +
  15:54/16:10/16:13/16:15 concurrences + 16:18/16:20/16:24 submit+wrapper
  concurrences + 16:29 subpass concurrences + 16:31 thunk/text concurrences +
  16:34 link-builder/buffer-init concurrences + 16:36/16:42/16:44/16:51
  concurrences + 16:53 collect/overlap concurrences + 16:55/16:56 scatter/
  tracks concurrences + 16:58/17:05 world-ctor/T624 lines + 17:01
  debug-overlay concurrence + 17:10/17:12 output-ring/debug-draw/sibling
  concurrences + 17:20 admission/air/plane/fd50 concurrences + 17:30
  centroid/teardown concurrences + 17:32 weight-builder re-confirmations +
  17:35 camera concurrences + 17:38 map/register/elem/marker concurrences +
  17:44 map-handler/producer/photo-mode lines + this session's
  selector/show-ring concurrences); (2) B lane: (i) dynamic counts (Wine) if
  sim-core calls/sec, admitted-node counts, centroid depth, slot occupancy,
  sim+0x1b04 bits, visible-entry counts, traversal frequency,
  slot120/slot122/event-type-45/46/47 frequency, holder occupancy,
  mode-1/8/9 editor-frame cost, cull-prepass entry counts, soft-body
  count/maxIter, marker counts, subpass gate occupancy, route-gather
  calls/sec, audio-emitter query rate, map-pass calls/sec + pending-code
  rate, prompt rate, or heap head value ever gate a proposal; (3) optional:
  [map+0x88] pointer writer + selector header ctor-zero only if masking
  there ever gates -- out of lane otherwise. No further J sessions needed
  unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1745/ (slice.py, win.py,
  scan1.py/txt, scan2.py/txt, scan3.py/txt, scan4.py/txt, scan5.py/txt,
  scan6.py/txt, scan7.py/txt, scan8.py/txt, scan9.py/txt, validate.py,
  obj_0x140712710/14070fa90/1407176a0/1406b0d50/1406a7a50/14069d850/
  14069d390/1406af760/1406b04e0/1408aceb0/14070fb80/14024ec40/14020e550/
  1408acd00/1408c7760/140246ab0/1408f4750/140712410/140711f30/1408acc60/
  14070f090/14062c530/140697fc0/140697790/1406980e0/1408fade0/140250d30/
  14024ede0/1406f2060/1406f2770/1406f5460/1406f5550/1408cf900/1408b57a0/
  1408a9850/1408a9260/1408cf800.txt; pefile COL walks inline).
  Symbols: symbols/SYMBOLS-J.txt (+11 lines: 2 appender NEW, 4 setter/photo-sync
  NEW, map context-menu CONCUR-C + hover-sync NEW, 2 SUPERSEDED-CAP corrections
  on crosshair + prompt dispatch); types: types/TYPES-J.h (selector-ring +
  show-ring provenance note appended after pw_j_timing_entry98 block; no new
  struct body -- pw_j_ring_array covers both headers).


## 2026-12-09 17:53 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:45; FOCUS core
  closed there with two explicit ring-provenance leftovers: [map+0x88] pointer
  writer + selector header ctor-zero), PROGRESS-B.md tail incl. new 17:45 entry
  (map-mode 7/7 closed; ring-B tick surface 9 DIVs; B next steps (2a) embedded
  vec3-ring grow writer @elem+0x18, (2b) [elem+0x58] gateobj writer, (2c)
  scene_render_traversal per-entry body), SYMBOLS-J (508 data lines before this
  session), TYPES-J.h (792 lines), REJECTED.txt (B/E/K only, no J line), binary
  sha256 d854d698...86e0 verified unchanged. No REA/Ghidra (light worker).
  Method: SYMBOLS-J re-validation vs scratch/afl.json (same list-form method as
  14:44-17:45) + objdump slices grouped by afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`), pefile COL/qword walks,
  whole-binary disp censuses (scratch/session_20261209_1750/: slice.py,
  validate_pre.txt, obj_* slices, plan.txt; census windows inline in entry text).
  Targets: (a) both 17:45 leftovers, (b) B 17:45 (2a)/(2b)/(2c). ALL SOLVED or
  sharpened-negative (findings 2-5); no new ring invariant beyond provenance.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 508 data lines (before this session's +6
     lines); 495 land exactly on afl.json entries (13,469-entry list); 13 miss
     lines (9 distinct addrs) are the previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630, shape_template_table_init
     @0x140083ef0 x2, lua_press_button @0x1405b2200 x2, server_to_client batch
     @0x140228c00 x2, client_to_server batch @0x140234dd0 x2, mode9 pass
     @0x1407beb70, slot7 render pass @0x1407e57d0, free @0x14015a7f0). After +6:
     514 data lines, all 6 new addrs afl-exact (@0x1406a65a0/5295B,
     @0x1408aceb0/284B de-merged gap-adjacent entry present,
     @0x1404914c0/4881B, @0x14048d5b0/9168B, @0x140489520/11806B,
     @0x1406be1b0 present with bogus size field). REJECTED.txt has zero
     SYMBOLS-J lines. 67 duplicate groups (max 6: @0x140394840 rebuild history)
     are intentional last-wins lines.
  2. [map+0x88] POINTER WRITER FOUND + SHOW-RING CTOR-ZERO CLOSED (17:45
     leftover (3) first half solved): `map_object_build_context_menu_and_children`
     @0x1406a65a0 (5295B afl-exact; rsi=rcx map homed @0x1406a6618, r13=rdx disp
     object, rbx=r9) builds the show-owner inline: alloc 0xe0 @0x1406a7784,
     vptr chain 0x140b93570->0x140babb70->0x140b92b70->FINAL 0x140b85b98
     (pefile COL 0x140bc9c60 sig=1 -> TD ".?AUc_ui_element_map_context_menu@@";
     slot0 0x1406982a0, slot1(+0x8) 0x140697790 = the J 17:45 appender virtual_8,
     slot2 0x140242ce0) @0x1406a7799-818, then show-ring header zeroed inline:
     [rbx+0x98]=r12(0) @0x1406a781b / [rbx+0xa0]=0 @0x1406a7822 /
     [rbx+0xa8]=r12d @0x1406a782d (entries/cap+head-qword/count), append to the
     disp+0x30 ring, vcall+8, backlink [rbx+0x20]=disp, then
     `[rsi+0x88]=rbx` @0x1406a78d8 -- the store consumers deref as
     [map+0x88]+0x98 (prompt dispatch 11 divs @0x1406b0f55+, handlers, map pass
     byte [rax+0xdc] @0x1406a7ac0-7c7). The 7 rejected +0x88 candidates in the
     map cluster (mission-tooltip @0x140696808 "[r14+0x88]=rbx" in
     c_ui_element_mission_tooltip_content.virtual_8 @0x140696080 -- tooltip
     child fields +0x78/+0x80/+0x88 @0x140696633/773/808, strings
     "100m"/"distance"/"10m 8s"/"timer" verified; purchase/fast-travel views
     @0x14069a788/@0x14069ae9e -- same "[child+0x88]=rbx" UI-child shape on
     other bases) are NOT the map show-owner; do not conflate. CONCLUSION:
     show-owner is a heap 0xe0 c_ui_element_map_context_menu object built once
     per map object by 0x1406a65a0 with its +0x98 header zeroed at alloc --
     heads==0/pow2 basis now complete (ctor-zero was the only missing leg at
     17:45). No masking change (already mask-valid; basis strengthened).
  3. SELECTOR HEADER CTOR-ZERO ANSWERED NEGATIVELY (17:45 leftover (3) second
     half closed by negative): `c_ui_element_named_selector_uint_ctor`
     @0x1408aceb0 (284B; 16 E8 sites incl. photo v8 @0x140710b4d; qword census
     0 -- direct-call ctor) zeroes ONLY the +0x30 sub-ring {entries@[+0x30],
     cap+head qword@[+0x38], count@[+0x40]} @0x1408acf21-28 plus [this+0x50]=0
     @0x1408acf62. The selector T4 header does NOT exist as a zeroed header:
     [rdi+0x58]=rbp(0) @0x1408acf70 is the str16 buf, [rdi+0x60] is first
     qword-zeroed @0x1408acf74 then overwritten with the name length
     @0x1408acf7f (str16 len), [rdi+0x68]=stack-arg value @0x1408acfa8. The T8
     ring @+0x78 likewise has no header store in either the ctor or slot1 init
     @0x1408acd00 (428B: stores CHILD ptrs to FIELD slots [rbp+0x70]@
     0x1408ace16 / [rbp+0x78]@0x1408ace9a -- a different object's +0x78 base
     than the selector's own T8 header; recorded so the two +0x78s are not
     conflated). CONCLUSION: selector T4/+0x78 headers rely on alloc-zero
     (0x80 alloc @0x140710afa in photo v8; [owner+0xf8]/[owner+0xa8] sibling
     selectors) -- heads==0 rests on alloc-zero + no nonzero store (appenders
     @0x1408a9850/@0x1408a9260 load head only, census-proven at 17:45), NOT on
     ctor-zeroing. Masking on the crosshair div stands on that basis; do not
     cite a ctor-zero that does not exist.
  4. EMBEDDED VEC3 RING (B 17:45 (2a)): the tick div @0x14048eca2 is a T12 ring
     read -- eax=[rbx+0x24] head, cap [rbx+0x20], entries [rbx+0x18], stride 12
     (lea rdx,[rdx+rdx*2] @0x14048eca9, [rax+rdx*8+0x8] @0x14048ecad) feeding
     matrix lookup 0x1402f1ce0 @0x14048ecc1. Its header is zeroed inline by the
     Ring-B builder @0x14048ab7f-87 ([rax+0x18]=0/[rax+0x20]=0/[rax+0x28]=0 --
     count dword at +0x28). The matching PUSH pattern (stack-local T12 ring
     grown via slot_array_resize_12 @0x1408e5170 max(2cap,0x20), dedup scan,
     12B int3 appends [rbp-0x78] header) lives in slot-weight builder
     @0x1404914c0 (@0x1404915d3/@0x140492619; heads loaded only, ZERO head
     stores in both windows) -- J 17:32 store evidence for that helper stands.
     HONEST OPEN: no slice moved that stack ring's entries/cap/head/count into
     a Ring-B elem+0x18 header, and no elem-local T12 grow site was located
     (80 resize12 callers censused by lea origin: stack locals + unrelated
     +0x48/+0xcf8/+0x158 rings; none feeds lea [elem+0x18]). So @eca2 masking
     stays BLOCKED (cap provenance for the elem-local instances unproven;
     grow idiom alone does not prove it). The builder-side stack ring itself
     IS pow2/head==0 under observed mutation.
  5. GATEOBJ [elem+0x58] WRITER (B 17:45 (2b) SOLVED, with a static-defect
     observation): the only two [+0x58] stores in the builder extent are the
     inline zero @0x14048ab9f ([rax+0x58]=r8=0 at alloc) and
     `[rdi+0x58]=rcx` @0x14048ad47. Provenance on the fallthrough path to ad47:
     rdi=[rbp+0x40] (the 0xb8 Ring-B elem @0x14048abd2, unchanged abd2..ad47).
     CORRECTED in-session (missed branch, re-sliced before filing): ad47 has
     TWO entries. (Hit) match loop @0x14048acf0-ad42 finds a node whose
     +0x8/+0xc/+0x10/+0x14 equal r14/r12 keys -> je @0x14048ad36 ->
     0x14048b066 loads rcx=[rdx+rax*8] (the matched node ptr from the
     [r15+0x7a0] T0x18 ring) -> jmp 0x14048ad47: [elem+0x58]=matched node,
     [rcx+0x10]=rdi backlink valid. (Miss) loop exhausts -> fallthrough
     @0x14048ad44 rcx=r13 with r13d=0 (zeroed @0x14048ac61 free-if-empty /
     @0x14048ac83 shrink; lea value @0x14048ab51 dead by ad44 -- register
     census ab51..ad44 verified): [elem+0x58]=NULL and `[rcx+0x10]=rdi`
     @0x14048ad4b is a null+0x10 write shape ON THE MISS PATH. Tick gate
     [rcx+0x7a] @0x14048e1aa then derefs the matched node on hit, null on
     miss (static only -- dynamic miss reachability out of lane; recorded,
     NOT claimed as a live crash).
     Tick side: gate rcx=[r15+0x58] @0x14048e1a6, cmp BYTE [rcx+0x7a],0
     @0x14048e1aa, je skip @0x14048e1ae -- with gate NULL this derefs null
     unless a later writer fills [elem+0x58]; NO other [.+0x58] store on a
     Ring-B elem base was located (builder + tick extents censused). The
     [elem+0x48] node backlink @0x14048ac40 and its [rax+0x2c] refcount inc
     stand as before (distinct field -- do not conflate with +0x58).
  6. TRAVERSAL PER-ENTRY BODY (B 17:45 (2c), ring side only): scene_render_
     traversal @0x1406be1b0 (afl realsz 61197, 12394 insns; size field bogus
     merged -- do not slice by afl size) contains exactly 9 integer DIVs in
     its full extent (first-14000-line census = whole body; 0 resize calls):
     (i) @0x1406cda0d div [r15+0xb4d60] (ptr ring @r15+0xb4d58
     {entries@[+0xb4d58],cap@[+0xb4d60],head@[+0xb4d64],count@[+0xb4d68]}; r15=
     rbx=r8 ring_ctx @0x1406be242, homed @0x1406beb67); (ii) @0x1406cecab div
     [r15+0xb49b8] (T0x1d0 ring @+0xb49b0 {cap@+0xb49b8,head@+0xb49bc,
     count@+0xb49c0}, imul 0x1d0 @0x1406cecb4); (iii) @0x1406cecd3 div
     [r15+0xb49d0] (T8 ring @+0xb49c8 {cap@+0xb49d0,head@+0xb49d4}); (iv)
     @0x1406cedab div [r15+0xb4d28] (ptr ring @+0xb4d20 {cap@+0xb4d28,
     head@+0xb4d2c,count@+0xb4d30} -- r15 REBOUND to elem @0x1406cedb9); (v-viii)
     5x div [r15+0x8] @0x1406cede9/ef1/f1b/f55/f88 (elem-local T0x1d0 ring
     {entries@[elem+0x0],cap@[elem+0x8],head@[elem+0xc],count@[elem+0x10]}).
     ZERO head stores: each head disp (+0xb4d64/+0xb49bc/+0xb49d4/+0xb4d2c) has
     exactly ONE binary-wide reference -- the load read here. Read-only
     consumer; the 4 app rings' growers were NOT censused (no lea/grow located
     this session) -- do NOT mask these 9 on this evidence. This closes (2c)
     from the ring side: traversal writes no head; per-entry work beyond the
     predicate gate is B-lane profiling, not a head/cap question.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human: (a) show-ring basis
    complete (finding 2: alloc-zero at @0x1406a781b-2d + [map+0x88] store
    @0x1406a78d8) -- the 19 reader divs' masking precondition (pow2/head==0)
    now rests on construction evidence, not grow-site-only. (b) Selector
    masking basis CORRECTED (finding 3): cite alloc-zero, not ctor-zero; no
    masking change implied (heads still never written nonzero). (c) Tick
    @eca2 stays div (finding 4); the [elem+0x58] null-store shape (finding
    5) is a correctness observation for B/human to disposition -- J proposes
    no patch blind (dynamic reachability unknown). (d) Traversal 9 DIVs stay
    div until growers censused (finding 6); B's (2c) hoist candidate is
    unaffected (hoist needs no cap proof).
  - Sizing unchanged: dynamic counts (admitted nodes/tick, centroid depth,
    slot occupancy, sim+0x1b04 bits, visible-entry counts, traversal
    frequency, slot120/slot122/event-type-45/46/47 frequency, holder
    occupancy, mode-1/8/9 editor-frame cost, cull-prepass entry counts,
    soft-body count/maxIter, marker counts, subpass gate occupancy,
    route-gather calls/sec, audio-emitter query rate, sim-core calls/sec,
    map-pass calls/sec + pending-code rate, prompt rate, heap head value,
    ce600 queue occupancy, ring-B entry count) remain B-lane Wine if any
    proposal is ever sized.
  - Adjudication updates: J now CONCURS with B on the tick head-triple census
    (finding 4/5 header; B 17:45 finding 3 adopted in the re-confirmation
    line) and with C on the ctxmenu vtable identity (pefile TD this session;
    C SYMBOLS-C:770 already concurs on virtual_8 ownership). The ~53
    J-touching CONFLICTS rows (14:44 list + row 162 + concurrences through
    17:53) otherwise stand.

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  both 17:45 leftovers (findings 2-3) and B 17:45 (2a)/(2b)/(2c) (findings 4-6)
  are now done. Remaining items are cross-lane/human only: (1) human/
  adjudicator: enter the overrides for the ~53 J-touching CONFLICTS rows
  (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/16:15 concurrences +
  16:18/16:20/16:24 submit+wrapper concurrences + 16:29 subpass concurrences
  + 16:31 thunk/text concurrences + 16:34 link-builder/buffer-init
  concurrences + 16:36/16:42/16:44/16:51 concurrences + 16:53 collect/overlap
  concurrences + 16:55/16:56 scatter/tracks concurrences + 16:58/17:05
  world-ctor/T624 lines + 17:01 debug-overlay concurrence + 17:10/17:12
  output-ring/debug-draw/sibling concurrences + 17:20 admission/air/plane/
  fd50 concurrences + 17:30 centroid/teardown concurrences + 17:32
  weight-builder re-confirmations + 17:35 camera concurrences + 17:38
  map/register/elem/marker concurrences + 17:44 map-handler/producer/photo-
  mode lines + 17:45 selector/show-ring concurrences + this session's
  map-builder/selector-ctor/vec3/gate/traversal lines); (2) B lane: (i)
  dynamic counts (Wine) if any carried frequency ever gates a proposal; (ii)
  disposition of the [elem+0x58]=NULL builder shape (finding 5) if the tick
  path is pursued; (iii) guard-skip frequency for the tick head triple (B
  17:45 next step (1)). No further J sessions needed unless new B-lane ring
  evidence appears.
  Scratch: worker-J/scratch/session_20261209_1750/ (slice.py, validate_pre.txt,
  plan.txt; obj_0x1406a65a0/1408aceb0/1408acd00/140697790/140696080/140697410/
  1408fade0/140697fc0/140697f20/1406982a0/140489520/14048d5b0/1404914c0/
  1408e5170/1406be1b0/1403919b0/1402f1ce0/1407ba570/1401ac7e0.txt; pefile COL/
  qword censuses + disp censuses inline in entry text over
  session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+6 lines: map builder NEW, selector ctor NEW,
  vec3 builder RE-CONFIRMED, tick RE-CONFIRMED with B census, build_rings
  RE-CONFIRMED with gate-writer evidence, traversal RE-CONFIRMED with 9-DIV
  census); types: types/TYPES-J.h (17:53 addendum comment appended -- vec3 T12
  header + gate-null + selector-ctor-negative + show-owner alloc-zero; no new
  struct body).

## 2026-12-09 17:53 UTC (addendum to the 17:53 entry above)
- Correction/clarification to finding 4 (vec3 search scope) and finding 5
  (gate two-entry shape, already patched in place above): (a) Finding 5's
  gate store @0x14048ad47 has two entries -- hit (matched node, via
  0x14048b066) and miss (NULL) -- patched in place; the SYMBOLS-J line and
  TYPES-J addendum were patched to match. (b) Finding 4's vec3 census:
  the 80 resize12 callers contain ZERO lea [reg+0x18] rcx origins; the
  div-by-[.+0x20] + [+0x28]-count candidates triaged here are T0x38 readers
  (@0x1402ff4c9 stride lea [rcx+rcx*4]*8=40, @0x14030c63c imul 0x38) and
  the 0x14047f727-cluster readers -- none is an elem-local T12 appender.
  The elem-local grow writer for Ring-B [elem+0x18] therefore remains
  unlocated (finding 4 stands: do not mask @eca2). No other change.

## 2026-12-09 17:55 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:53 + addendum; FOCUS core
  closed there with five explicit leftovers), PROGRESS-B.md tail incl. new 17:53 entry
  (traversal push family fully named; B's stated static next step (2a): window-verify the
  four remaining push-site EDX idioms -- 0x140672270 / 0x1406745e0 / 0x140673080 /
  0x1406755a0), SYMBOLS-J (514 data lines before this session), TYPES-J.h, REJECTED.txt
  (B/E/K only, no J line), binary sha256 d854d698...86e0 verified unchanged. No REA/Ghidra
  (light worker). Method: SYMBOLS-J re-validation vs scratch/afl.json (list form, same as
  14:44-17:53; scratch/session_20261209_1755/) + objdump slices grouped by afl.json over
  session_20261209_0008/objdump_all.txt (no fresh `aaa`): push windows @0x140672270 /
  @0x1406745e0 / @0x1406755a0 / @0x140673080 grow idioms + extent censuses, whole-binary E8
  caller censuses for the four pushes. Target per B 17:53 step (2a) from the J side:
  ALL FOUR SOLVED -- each push supplies newcap=max(2cap,0x20) verbatim before its resize
  call (finding 2); no new ring invariant beyond grower provenance.

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 514 data lines (before this session's +7 lines);
     501 land exactly on afl.json entries (13,469-entry list); 13 miss lines (9 distinct
     addrs) are the previously prologue-verified gap functions (editor_preview twins
     @0x1408834f0/0x140883630, shape_template_table_init @0x140083ef0 x2, lua_press_button
     @0x1405b2200 x2, server_to_client batch @0x140228c00 x2, client_to_server batch
     @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7 render pass @0x1407e57d0, free
     @0x14015a7f0). After +7: 521 data lines, 13 miss lines / 9 distinct, all 6 new addrs
     afl-exact (0x140672270, 0x1406745e0, 0x1406755a0, 0x1408e4d00, 0x1408e58d0,
     0x1406d0460; @0x140673080 is a re-confirmation on an existing exact addr).
     REJECTED.txt has zero SYMBOLS-J lines.
  2. PUSH-SITE GROW IDIOMS ALL FOUR WINDOW-VERIFIED (B 17:53 step (2a) closed from the
     J side; B's "ONLY @0x140673920 proven" scoping superseded for the four named pushes):
     (a) render_ring_e8_push_element @0x140672270 (603B; 9 E8 @0x1406c934b/ae6c/bb6c/
     cc429/d06a2 traversal+batch, @0x1406e86c4/8adf, @0x14083126a/1709): header
     @ctx+0x1b0 (lea rdi,[rcx+0x1b0] @0x1406722a6, cap r10d=[rdi+8] @0x1406722ad,
     count ecx=[rdi+0x10]); grow-if-full cmp ecx,r10d @0x1406722c0, jne skip
     @0x1406722c3; lea edx,[r10+r10] @0x1406722c5; mov eax,0x20 @0x1406722c9; cmp
     edx,eax @0x1406722ce; mov rcx,rdi; cmovb edx,eax @0x1406722d3; call resize232
     0x1408e4d00 @0x1406722d6. slot=((head-1)+count)%cap: head LOADED [rdi+0xc]
     @0x1406722e2, dec in register only @0x1406722e7, div r10d @0x1406722f0; ZERO
     header stores in the 141-line extent (the one [+0xc] store @0x14067231d is an
     entry field [rbx+0xc]=r15d, base=entry). stride imul 0xe8 @0x1406722f5.
     (b) render_ring_e8_push_element_typed @0x1406745e0 (651B; 27 E8 incl. traversal
     @0x1406c24cf/281a/4d65/6430/6954 + batch @0x1406d05f0): header @ctx+0x258
     (lea rbx,[rcx+0x258] @0x140674616); identical idiom -- lea edx,[r10+r10]
     @0x140674635, mov eax,0x20 @0x140674639, cmp/cmovb @0x14067463e-43, call
     resize232 @0x140674646; div r10d @0x140674660, head loaded [rbx+0xc] dec-in-reg;
     ZERO header stores (extent [.+0xc] store @0x140674693 is entry field). dist2
     @entry+0xd8 (@0x14067454e-a9).
     (c) render_ring_quad85_push_element @0x1406755a0 (334B; 3 E8, traversal-only
     @0x1406c77eb/7883/79a4 -- B's sole-caller claim stands): header @ctx+0x450
     (lea rdi,[rcx+0x450] @0x1406755b4); lea edx,[r8+r8] @0x1406755d0, mov eax,0x20,
     cmp/cmovb @0x1406755d9-de, call resize128 0x1408e58d0 @0x1406755e1; div r8d
     @0x1406755fb, head loaded dec-in-reg; ZERO [+0xc] stores in extent. stride shl 7.
     (d) render_ring_c8_push_element @0x140673080 (538B; 19 E8 incl. traversal
     @0x1406c7cd9/8bf3/939d/aeab/ba92/bbae/cefd5 + batch @0x1406d072d/772/9fa/a37):
     lea edx,[r10+r10] @0x1406730d5, mov eax,0x20, cmp/cmovb @0x1406730e3, call
     resize200 0x1408e45a0 @0x1406730e6 -- re-quoted from fresh slice this session
     (SYMBOLS-J line 362 already carried it; B 17:53 left it unproven).
     CONSEQUENCE: all four push DIVs (@0x1406722f0, @0x140674660, @0x1406755fb,
     @0x140673100) join the mask-valid list on the standing terms (caps pow2-or-0 via
     max(2cap,0x20) grows from ctor/reserve-zero; heads only loaded; count++
     stores [rdi+0x10] only) -- B 17:53's "exactly @0x140673920 proven" now reads
     "all five push sites proven" (@0x140673920 was already quoted in B's entry).
     The remaining push-family members B listed but did not ask to verify
     (@0x140671b40 type-0 arm, @0x140674370 type-1, @0x140674870 type-3) were NOT
     windowed this session -- recorded open, no claim (callers: batch dispatch
     @0x1406d0460, whose own header is {array@+0x68,count@+0x70} stride 0x48).
     NOTE on dispatch target: B's type-2 arm is @0x1406745e0 (the typed e8) with
     header @ctx+0x258; J's slice confirms lea [rcx+0x258] @0x140674616 there.
  3. NO OTHER NEW RING INVARIANT: definition rings (head==0, pow2), generic pop/prepend
     (heads advance nonzero -- masking NOT valid there), Rings A/B (pow2/head==0),
     output T48 ring, sibling fd50 T56x3+T48, air-force T48, micro tree rings,
     load-request rings, mode-9 subobj/elem rings, F7 timing ring, editor+0x13b0
     placement ring, submit/prepass rings, marker rings, gather out-rings
     (head-retained), A* heap ring, marker-holder/subholder rings,
     collect/overlap out-rings, traversal T624 ring, tick slot arrays, teardown drain +
     deferred field queue, centroid/admission walks (read-only), map pending ring
     (pow2/head==0, J 17:44), crosshair/selector rings (mask-valid via alloc-zero basis,
     J 17:45), show-ring (alloc-zero complete, J 17:53), push-family ctx rings
     (finding 2) all stand as recorded. The vec3 T12 elem-local grower (@eca2,
     J 17:53 finding 4/addendum) and traversal app-ring growers (J 17:53 finding 6)
     remain honestly unlocated.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human (close B 17:53 step (2a)):
    (a) the four push DIVs join the mask-valid list (finding 2: each grow supplies
    max(2cap,0x20) at its own site; resize helpers take cap verbatim per B finding 3 --
    pow2 is this per-site idiom, now quoted at all five push sites). Win is one DIV per
    pushed child (plus the two 0x80 matrix copies B owns -- needed work, untouched);
    sizing still needs dynamic visible-child counts (B lane Wine).
    (b) B 17:53 finding 1's "realloc-capacity on pre-allocated context rings" reading
    stands; J adds only that the four unwindowed pushes are now windowed below.
  - Sizing unchanged: dynamic counts (visible-entry/child counts, traversal frequency,
    admitted-node counts, centroid depth, slot occupancy, sim+0x1b04 bits, holder
    occupancy, slot120/slot122/event-type-45/46/47 frequency, mode-1/8/9 editor-frame
    cost, cull-prepass entry counts, soft-body count/maxIter, marker counts, subpass
    gate occupancy, route-gather calls/sec, audio-emitter query rate, sim-core
    calls/sec, map-pass calls/sec + pending-code rate, prompt rate, heap head value)
    remain B-lane Wine if any proposal is ever sized.
  - Adjudication updates: J now CONCURS with B on @0x140672270/@0x1406745e0/
    @0x1406755a0/@0x1406d0460 (findings 2; first J lines adopt B names -- address for
    quad85 per B's @0x1406755a0, name written quad85 with J's stride-hex note).
    @0x140673080 re-confirmed with the grow window B left unproven. The ~53
    J-touching CONFLICTS rows (14:44 list + row 162 + concurrences through 17:53)
    otherwise stand; B's 17:53 renames of @0x140672700/72990/72c50/734e0 measure
    siblings were NOT sliced (no J position taken).

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1) and
  B 17:53 step (2a) push-EDX windows (finding 2) are now done. Remaining items are
  cross-lane/human only: (1) human/adjudicator: enter the overrides for the ~53
  J-touching CONFLICTS rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/
  16:15 concurrences + 16:18/16:20/16:24 submit+wrapper concurrences + 16:29 subpass
  concurrences + 16:31 thunk/text concurrences + 16:34 link-builder/buffer-init
  concurrences + 16:36/16:42/16:44/16:51 concurrences + 16:53 collect/overlap
  concurrences + 16:55/16:56 scatter/tracks concurrences + 16:58/17:05 world-ctor/T624
  lines + 17:01 debug-overlay concurrence + 17:10/17:12 output-ring/debug-draw/sibling
  concurrences + 17:20 admission/air/plane/fd50 concurrences + 17:30 centroid/teardown
  concurrences + 17:32 weight-builder re-confirmations + 17:35 camera concurrences +
  17:38 map/register/elem/marker concurrences + 17:44 map-handler/producer/photo-mode
  lines + 17:45 selector/show-ring concurrences + 17:53 map-builder/selector-ctor/
  vec3/gate/traversal lines + this session's four push-EDX concurrences);
  (2) B lane: (i) dynamic counts (Wine) if visible-child/entry counts, traversal
  frequency, admitted-node counts, centroid depth, slot occupancy, sim+0x1b04 bits,
  holder occupancy, slot120/slot122/event-type-45/46/47 frequency, mode-1/8/9
  editor-frame cost, cull-prepass entry counts, soft-body count/maxIter, marker counts,
  subpass gate occupancy, route-gather calls/sec, audio-emitter query rate, sim-core
  calls/sec, map-pass calls/sec + pending-code rate, prompt rate, or heap head value
  ever gate a proposal; (3) optional ring-provenance leftovers only if masking there
  ever gates: type-0/1/3 push arms @0x140671b40/@0x140674370/@0x140674870 grow
  windows, vec3 T12 elem-local grower (@eca2), traversal app-ring growers (J 17:53
  finding 6). No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1755/ (windows.py + windows.txt [initial
  census output incl. one recorded VA-key error], windows2.py + windows2.txt,
  inline E8 censuses; all slices over session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+7 lines: 3 push ADOPT-B first lines, c8
  RE-CONFIRMED, 2 resize catalog members NEW, batch dispatch ADOPT-B);
  types: types/TYPES-J.h (unchanged -- push ctx rings covered by pw_j_ring_array;
  no new struct body).

## 2026-12-09 18:01 UTC
- What I looked at: FOCUS.md, GOAL.md, full PROGRESS-J.md (through 17:55; FOCUS core
  closed there with three explicit ring-provenance leftovers), PROGRESS-B.md tail
  (17:53 + 17:54 entries: traversal push family fully named; B's 17:53 finding 3
  "only @0x140673920 proven" + superseded by B 17:54 window quotes -- J now closes
  the three arms B left unwindowed), SYMBOLS-J (521 data lines before this session),
  TYPES-J.h (814 lines), REJECTED.txt (B/E/K only, no J line), binary sha256
  d854d698...86e0 verified unchanged. No REA/Ghidra (light worker). Method:
  SYMBOLS-J re-validation vs scratch/afl.json (same list-form method as
  14:44-17:55; scratch/session_20261209_1800/validate.py) + objdump slices grouped
  by afl.json over session_20261209_0008/objdump_all.txt (no fresh `aaa`): push-arm
  extent censuses, whole-binary resize232/resize12 caller censuses, tick/builder
  windows, traversal disp censuses. Targets per 17:55 next step (3): ALL THREE
  leftovers addressed -- (a) type-0/1/3 push arms SOLVED (finding 2), (b) vec3 T12
  elem-local grower SOLVED with a stride correction (finding 3), (c) traversal
  app-ring growers SHARPENED-NEGATIVE with alloc-zero basis (finding 4). Plus the
  measure-sibling disposition (finding 2 tail).

- Concrete findings:
  1. SYMBOLS-J VALIDATION COMPLETE: 521 data lines (before this session's +11
     lines); 508 land exactly on afl.json entries (13,469-entry list); 13 miss
     lines (9 distinct addrs) are the previously prologue-verified gap functions
     (editor_preview twins @0x1408834f0/0x140883630,
     shape_template_table_init @0x140083ef0 x2, lua_press_button
     @0x1405b2200 x2, server_to_client batch @0x140228c00 x2,
     client_to_server batch @0x140234dd0 x2, mode9 pass @0x1407beb70, slot7
     render pass @0x1407e57d0, free @0x14015a7f0). After +11: 532 data lines,
     519 exact, misses unchanged at 13 lines / 9 distinct (all 11 new addrs
     afl-exact: @0x140671b40/639B, @0x140674870/621B, @0x140672700/645B,
     @0x140672990/691B, @0x140672c50/536B, @0x1408f10e0/262B, @0x1408d0570/208B,
     @0x140545b10/220B, @0x1405f3f60/149B + re-confirmations on existing exact
     @0x140674370/@0x14048d5b0). REJECTED.txt has zero SYMBOLS-J lines.
  2. TYPE-0/1/3 PUSH ARMS WINDOW-VERIFIED -- ENTIRE PUSH FAMILY NOW PROVEN (17:55
     leftover (a) closed; B 17:53 "exactly @0x140673920 proven" superseded for
     all eight pushes):
     (a) type-0 arm `render_submit_ring_entry_create_168` @0x140671b40 (639B;
     27 E8: traversal @0x1406c6225/659e/8a34/8bc2/95c8 + batch @0x1406d06f2 +
     0x1406e1xxx/0x1407dxxxx/0x1407exxxx/0x140830e04): header @ctx+0x168
     (lea rdi,[rcx+0x168] @0x140671b76); grow-if-full lea edx,[r10+r10]
     @0x140671b95, mov eax,0x20, cmp/cmovb @0x140671b9e-a3, call
     slot_array_resize_232 0x1408e4d00 @0x140671ba6; slot div r10d
     @0x140671bc0, head loaded [rdi+0xc] dec-in-reg only @0x140671bb2-bc;
     ZERO header stores (extent's [+0xc] store @0x140671bed is entry field
     [rbx+0xc]=r15d); stride imul 0xe8 @0x140671bc5, ctor 0x1408b0700.
     (b) type-1 arm @0x140674370 (622B; 17 E8 incl. traversal @0x1406caf5c/ba46
     + batch @0x1406d0647): header @ctx+0x228 (lea rbx,[rcx+0x228]
     @0x1406743a6); identical idiom (lea @0x1406743c5, mov eax,0x20,
     cmp/cmovb @0x1406743ce-d3, call @0x1406743d6); div r10d @0x1406743f0,
     head loaded dec-in-reg; ZERO header stores (extent store @0x140674423
     [rdi+0xc]=eax is entry field); stride imul 0xe8 @0x1406743f5.
     (c) type-3 arm `render_submit_ring_entry_create_270` @0x140674870 (621B;
     only 2 E8: batch @0x1406d058f + @0x140830d3f): header @ctx+0x270
     (lea rbx,[rcx+0x270] @0x1406748a0); identical idiom (lea edx,[r9+r9]
     @0x1406748bc, mov eax,0x20, cmp/cmovb @0x1406748c5-ca, call @0x1406748cd);
     div r9d @0x1406748e7, head loaded dec-in-reg; ZERO header stores (the
     [+0xc8] store @0x140674a51 is entry field); stride imul 0xe8
     @0x1406748ec, ctor 0x1408b0700.
     Extent censuses: each body has exactly ONE div (the push slot div) and
     exactly ONE resize call (the quoted grow). CONSEQUENCE: all eight push
     DIVs (@0x140671bc0 @+0x168, @0x1406722f0 @+0x1b0, @0x1406743f0 @+0x228,
     @0x140674660 @+0x258, @0x1406748e7 @+0x270, @0x140673100 @+0x318,
     @0x1406739a0 @+0x360, @0x1406755fb @+0x450) are mask-valid on the standing
     terms (caps pow2-or-0 via max(2cap,0x20) grows from ctor/reserve-zero;
     heads only loaded; count++ stores only). The two non-standard resize232
     sites binary-wide are BOTH pow2-preserving, not counterexamples:
     @0x1405712ec is a shrink (edx=cap>>1 @0x1405712de, gated
     count<cap/2 && cap>0x20 @0x1405712e0-e7 -- standard shrink, on a
     generic ring rbx) and @0x14066fd16 is a next-pow2 round-up
     (shr/or/inc/cmovb-0x20 @0x14066fcdc-0f in the setcap family @0x14066fcb0).
     The remaining 16 of 19 resize232 sites supply max(2cap,0x20) or the
     reserve next-pow2 (census3.txt). Measure siblings dispositioned (no
     mask claim, no grow window): @0x140672700 (645B, sole E8 @0x1406d0e5b in
     batch_count @0x1406d0c20; rcx+=0x1e0 @0x140672740 then call 0x1408b0660
     returning entry ptr), @0x140672990 (691B, sole E8 @0x1406d0ddc; rcx+=0x240
     @0x1406729cd), @0x140672c50 (536B, E8 @0x1406d0d63/@0x1406d101f;
     rcx+=0x1f8 @0x140672c93) -- all three are measure-path (count) helpers
     via 0x1408b0660, NOT pushes; extent heads show no grow/div. B's 17:53
     renames of these three were NOT sliced by J before; now dispositioned
     ring-side only (no position on B's checkpoint names beyond the
     measure-vs-push distinction).
  3. EMBEDDED VEC3 RING CORRECTED TO T24 AND GROWER FOUND -- @eca2 MASKING NOW
     VALID (17:55 leftover (b) closed; CORRECTION to J 17:53 finding 4/
     addendum "T12 / do not mask @eca2"):
     (a) STRIDE CORRECTION: the tick div @0x14048eca2 reads eax=[rbx+0x24]
     head, cap [rbx+0x20], entries [rbx+0x18], then lea rdx,[rdx+rdx*2]
     @0x14048eca9 + [rax+rdx*8+0x8] @0x14048ecad. slot*3*8 = slot*24 -- the
     +0x8 is the entry's int3[2]/colour field (read into ecx -> [rsp+0x50]
     -> matrix lookup 0x1402f1ce0 @0x14048ecc1), NOT a second component.
     The ring is T24, not T12. (The slot-weight builder's stack ring
     @0x1404914c0 [rbp-0x78] IS genuinely T12 -- lea [rdx+rdx*2] then
     [r15+rcx*4] @0x1404915f8, stride 12 -- a different ring; do not
     conflate. Its caller census: 4 sites @0x140488016/88afa/89c54/8cc03,
     none feeding a Ring-B elem header.)
     (b) GROWER FOUND in `vehicle_body_subobj_build_rings` @0x140489520,
     immediately after the Ring-B append (@0x14048ac35) and the source-ring
     pop/shrink (@0x14048ac4c-83): rbx = lea [elem+0x18] (saved
     [rbp-0x20] @0x14048ab77-7b at elem construction; header zeroed
     [rax+0x18]=0/[rax+0x20]=0/[rax+0x28]=0 @0x14048ab7f-87), then
     @0x14048ac86: ecx=[rbx+0x10] count, r8d=[rbx+0x8] cap, cmp/jne grow,
     lea edx,[r8+r8] @0x14048ac96, cmp edx,0x20, cmovb @0x14048ac9a-a2,
     call slot_array_resize_24 0x1408e1930 @0x14048aca8 (newcap=
     max(2cap,0x20)); count++ [rbx+0x10=elem+0x28] @0x14048acb6, slot
     div r8d @0x14048acc2 with head loaded [rbx+0xc=elem+0x24] dec-in-reg
     only @0x14048acb9-bc; 24B entry stores (movups [rax+rcx*8]
     @0x14048accc + movsd [rax+rcx*8+0x10] @0x14048acd0, rcx=slot*3).
     CONCLUSION: elem+0x18 caps are pow2-or-0 and heads==0 under every
     observed mutation (builder zero + grow; tick reads only) -- masking
     (slot&(cap-1), head term retained) IS valid on @eca2. The 17:53
     "embed-vs-move open / do not mask" is SUPERSEDED: the ring is
     embedded and grown in place; the stack T12 in @0x1404914c0 never
     moves into it (that function's stack ring is freed at its tail
     @0x140492766-79 before ret). TYPES-J 17:53 addendum corrected in
     place; SYMBOLS-J tick line re-confirmed with the correction.
  4. TRAVERSAL APP-RING GROWERS -- SHARPENED NEGATIVE, ALLOC-ZERO BASIS
     (17:55 leftover (c) partially closed; supersedes J 17:53 finding 6
     "growers NOT censused" with a complete census):
     The four ctx rings (r15=rbx=arg3 ctx, homed @0x1406beb67) --
     @+0xb4d58 {entries,cap@+0xb4d60,head@+0xb4d64,count@+0xb4d68} T8 ptr,
     @+0xb49b0 {cap@+0xb49b8,head@+0xb49bc,count@+0xb49c0} T0x1d0,
     @+0xb49c8 {cap@+0xb49d0,head@+0xb49d4} T8, @+0xb4d20
     {cap@+0xb4d28,head@+0xb4d2c,count@+0xb4d30} T8 ptr -- have exactly ONE
     binary-wide reference each (the traversal reader load/div/cmps at
     @0x1406cd9d0-ecf7) and ZERO stores binary-wide (disp census census6.txt
     section A). No lea [reg+0xb49b0]/[reg+0xb49c8]/[reg+0xb4d58] exists
     anywhere; lea [reg+0xb4d20] occurs only in the ctx ctor
     @0x1408994c3 (zeroing [rax]=0/[rax+8]=0/[rax+0x10]=0 @0x1408994da-e1)
     and the ctx dtor call @0x14089af59 (into drainer 0x1408d0570, see
     below). The ctx is a large embedded scene object (offsets to +0xb4xxx)
     whose ctor family (@0x140899440 + helpers 0x140545b10 pair-ring init
     on +0xb4d38, 0x1405f3f60 pair-ring clear in the dtor) zeroes headers
     at construction. CONCLUSION: heads==0 by alloc/ctor-zero (no nonzero
     store exists), but NO grow site was located -- caps could in principle
     be set by a computed-base writer invisible to disp censuses, so the
     9 traversal DIVs STAY div (do not mask on this evidence). This is
     stronger than 17:53 (which had not censused) but still not a masking
     proof: absence of disp32 stores + a bounds-checked reader
     (count vs cap, gated @0x1406cec8e/@0x1406ced80) is consistent with
     alloc-zero rings that are never grown in this build (empty at
     traversal time) OR grown via computed bases. Recorded honestly.
     Elem-local T0x1d0 ring {entries@[elem+0],cap@+8,head@+0xc,count@+0x10}
     (5 divs @0x1406cede9/ef1/f1b/f55/f88): its resize helper is
     slot_array_resize_464 @0x1408f10e0 (imul 0x1d0 @0x1408f1102, wrap-aware
     copies @0x1408f1137/15e/17b) -- explicit-cap (verbatim newcap), so pow2
     remains caller policy; no elem-local grow window sliced this session,
     no mask claim. New drainer line: `slot_ring_ptr_array_cleanup_elems`
     @0x1408d0570 (208B) drains the @+0xb4d20 ring (div @0x1408d0597,
     [elem+0x30] release via [vtable+0](...,1) @0x1408d05bc, array free +
     head zero @0x1408d05cc-da) -- clear-to-empty, head never written
     nonzero.

- Proposed fixes (not applied; analysis lane only):
  - No new fix. Performance scoping updates for B/human (close 17:55 step (3)):
    (a) push-family masking now covers all EIGHT pushes (finding 2) -- fold
    @0x140671bc0/@0x1406743f0/@0x1406748e7 into the standing push-mask patch
    alongside the five 17:55-proven DIVs; win is one DIV per pushed child,
    sized by dynamic visible-child counts (B lane Wine). The two 0x80 matrix
    copies per push are needed work, untouched.
    (b) tick @eca2 joins the tick masking patch (finding 3: T24 elem ring,
    pow2/head==0) -- supersedes J 17:53 "embedded @eca2 permanently
    excluded" carry (B 17:54 repeats that carry; B/human should update it).
    Keep the count==0 guard (tick gates on [rbx+0x28] count before @eca2
    via the [elem+0x48] backlink path -- static shape only).
    (c) traversal 9 DIVs stay div (finding 4) -- no change; if a computed-base
    grower is ever located via REA dataflow, re-evaluate.
  - Sizing unchanged: dynamic counts (visible-child/entry counts, traversal
    frequency, admitted-node counts, centroid depth, slot occupancy,
    sim+0x1b04 bits, holder occupancy, slot120/slot122/event-type-45/46/47
    frequency, mode-1/8/9 editor-frame cost, cull-prepass entry counts,
    soft-body count/maxIter, marker counts, subpass gate occupancy,
    route-gather calls/sec, audio-emitter query rate, sim-core calls/sec,
    map-pass calls/sec + pending-code rate, prompt rate, heap head value)
    remain B-lane Wine if any proposal is ever sized.
  - Adjudication updates: J now CONCURS with B on the push-family mask scope
    (finding 2 extends B 17:54 family-wide claim to the three arms B's
    windows had not quoted; first J lines for @0x140671b40/@0x140674870 adopt
    the render_submit_ring_entry_create_<ctxoff> naming of the existing J
    sibling chain @0x140673080/360/378/390 lines). @0x140674370 re-confirmed
    with its EDX window. The ~53 J-touching CONFLICTS rows (14:44 list +
    row 162 + concurrences through 17:55) otherwise stand; B's measure-sibling
    checkpoint names (@0x140672700/72990/72c50) are NOT adopted (J lines above
    record measure-vs-push only).

- Exact next step (J lane): FOCUS core remains closed; validation (finding 1),
  push arms (finding 2), vec3 grower (finding 3) and traversal census
  (finding 4) are now done. Remaining items are cross-lane/human only:
  (1) human/adjudicator: enter the overrides for the ~53 J-touching CONFLICTS
  rows (14:44 list + 15:51 findings 2/4 + 15:54/16:10/16:13/16:15
  concurrences + 16:18/16:20/16:24 submit+wrapper concurrences + 16:29 subpass
  concurrences + 16:31 thunk/text concurrences + 16:34 link-builder/
  buffer-init concurrences + 16:36/16:42/16:44/16:51 concurrences + 16:53
  collect/overlap concurrences + 16:55/16:56 scatter/tracks concurrences +
  16:58/17:05 world-ctor/T624 lines + 17:01 debug-overlay concurrence +
  17:10/17:12 output-ring/debug-draw/sibling concurrences + 17:20
  admission/air/plane/fd50 concurrences + 17:30 centroid/teardown
  concurrences + 17:32 weight-builder re-confirmations + 17:35 camera
  concurrences + 17:38 map/register/elem/marker concurrences + 17:44
  map-handler/producer/photo-mode lines + 17:45 selector/show-ring
  concurrences + 17:53 map-builder/selector-ctor/vec3/gate/traversal lines +
  17:55 four push-EDX concurrences + this session's three push-arm +
  vec3-correction lines); (2) B lane: (i) dynamic counts (Wine) if
  visible-child/entry counts, traversal frequency, admitted-node counts,
  centroid depth, slot occupancy, sim+0x1b04 bits, holder occupancy,
  slot120/slot122/event-type-45/46/47 frequency, mode-1/8/9 editor-frame
  cost, cull-prepass entry counts, soft-body count/maxIter, marker counts,
  subpass gate occupancy, route-gather calls/sec, audio-emitter query rate,
  sim-core calls/sec, map-pass calls/sec + pending-code rate, prompt rate,
  or heap head value ever gate a proposal; (ii) update the "embedded @eca2
  permanently excluded" carry in B's proposed-fix list per finding 3;
  (3) optional ring-provenance leftover only if masking there ever gates:
  traversal app-ring computed-base growers (REA dataflow, out of J lane).
  No further J sessions needed unless new B-lane ring evidence appears.
  Scratch: worker-J/scratch/session_20261209_1800/ (slice.py, validate.py,
  validate_pre.txt, census1.py/txt, census2.py/txt, census3.py/txt,
  census4.py/txt, census5.py/txt, census6.py/txt, windows.py/txt,
  windows2.py/txt, windows3.py/txt, wrap_pusharms.txt, symbols_append.txt;
  obj_0x140671b40/140674370/140674870/1406d0460/1406d0c20/14048d5b0/
  1404914c0/1408e5170/140489520/1406be1b0.txt; all slices over
  session_20261209_0008/objdump_all.txt).
  Symbols: symbols/SYMBOLS-J.txt (+11 lines: 2 push-arm NEW, type-1
  RE-CONFIRMED with EDX window, 3 measure-sibling NEW (no-mask-claim),
  resize464 NEW, cleanup-elems NEW, pair-ring init/clear NEW, tick
  RE-CONFIRMED with T24 correction); types: types/TYPES-J.h (17:53 addendum
  vec3 note CORRECTED to T24+grower in place; 18:01 addendum appended --
  traversal alloc-zero census + push-family-complete note; no new struct
  body).
